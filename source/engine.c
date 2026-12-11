#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "zoom.h"

/* A range counts as readable when every memory region it spans is committed and readable. A running
   game's sections are not one region each: written .data pages turn from copy-on-write into private
   pages, and other hook DLLs re-protect code pages, so a section is many regions with mixed protections. */
int zlr_memory(const void *address, SIZE_T size, int write) {
    if (!address) return 0;
    uintptr_t at = (uintptr_t)address, end = at + size;
    if (end < at) return 0;
    do {
        MEMORY_BASIC_INFORMATION m;
        if (VirtualQuery((const void *)at, &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT) return 0;
        if ((m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return 0;
        if (write && !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY |
                                   PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return 0;
        uintptr_t next = (uintptr_t)m.BaseAddress + m.RegionSize;
        if (next <= at) return 0;
        at = next;
    } while (at < end);
    return 1;
}

/* Find the camera code by its instructions, not by a file digest, a PE timestamp or a fixed
   address: every Kane's Wrath build (1.0 to 1.2, and the 2025 update, 1.3) places the same setter at a different
   addresses. Every match must be unique and pass the structural checks below, or nothing binds. */
typedef struct { BYTE *start; SIZE_T size; } Range;

static int section(BYTE *base, IMAGE_NT_HEADERS32 *nt, const char *name, Range *out) {
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        if (strncmp((const char *)s[i].Name, name, IMAGE_SIZEOF_SHORT_NAME)) continue;
        SIZE_T size = s[i].Misc.VirtualSize ? s[i].Misc.VirtualSize : s[i].SizeOfRawData;
        if (s[i].VirtualAddress + size > nt->OptionalHeader.SizeOfImage) return 0;
        out->start = base + s[i].VirtualAddress; out->size = size;
        return zlr_memory(out->start, size, 0);
    }
    return 0;
}

static int inside(const Range *r, const void *p, SIZE_T n) {
    return (const BYTE *)p >= r->start && n <= r->size &&
           (SIZE_T)((const BYTE *)p - r->start) <= r->size - n;
}

/* 0x100 in a mask byte position means "any byte". */
static int match(const BYTE *at, const unsigned short *pattern, SIZE_T n) {
    for (SIZE_T i = 0; i < n; i++) if (pattern[i] < 0x100 && at[i] != pattern[i]) return 0;
    return 1;
}

#define ANY 0x100
static const unsigned short setter_head[] = {
    0xa1,ANY,ANY,ANY,ANY, 0x53,0x33,0xdb,0x38,0x98,0xcc,0,0,0,0x56,0x8b,0xf1};
static const BYTE clamp[] = {
    0x57,0x8d,0xbe,0xb8,0x24,0,0,0x8b,0x07,0x8b,0xcf,0xff,0x10,
    0xd9,0x46,0x40,0xd9,0xc9,0xdf,0xf1,0xdd,0xd8,0x76,0x09,
    0x8b,0x07,0x8b,0xcf,0xff,0x10,0xd9,0x5e,0x40,
    0x8b,0x07,0x8b,0xcf,0xff,0x50,0x04,0xd9,0x46,0x40,
    0xdf,0xf1,0xdd,0xd8,0x76,0x0a,0x8b,0x07,0x8b,0xcf,0xff,0x50,0x04,0xd9,0x5e,0x40,0x5f
};
static const BYTE get_min[] = {0xd9,0x41,0x04,0xc3};
static const BYTE get_max[] = {0xd9,0x41,0x08,0xc3};
#define SETTER_SIZE 0x102
#define CLAMP_AT 0x95
#define VIEW_SLOT 0x110
static Range bound_text, bound_rdata;
static uintptr_t bound_delta;

/* `delta` turns an absolute address stored in the image into a pointer: 0 in the game, where
   the engine is loaded at its preferred base; the image's offset when a test maps the file. */
int zlr_bind_image(BYTE *base, void **setter, uintptr_t *attributes_vtable) {
    /* The NT headers may sit anywhere in the first 64 KiB: the SecuROM-wrapped retail builds put
       them past 0xd00, the unwrapped ones at 0x120. */
    if (!zlr_memory(base, sizeof(IMAGE_DOS_HEADER), 0)) return 0;
    IMAGE_DOS_HEADER *dos = (void *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 64 || dos->e_lfanew > 0x10000) return 0;
    IMAGE_NT_HEADERS32 *nt = (void *)(base + dos->e_lfanew);
    if (!zlr_memory(nt, sizeof(*nt), 0) ||
        !zlr_memory(IMAGE_FIRST_SECTION(nt), nt->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER), 0)) return 0;
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return 0;
    uintptr_t delta = (uintptr_t)base - nt->OptionalHeader.ImageBase;
    Range text, rdata, data;
    if (!section(base, nt, ".text", &text) || !section(base, nt, ".rdata", &rdata) ||
        !section(base, nt, ".data", &data)) return 0;

    /* The setter: its head and its clamp of the height against the attribute limits. */
    BYTE *fn = NULL;
    for (BYTE *p = text.start; p + SETTER_SIZE <= text.start + text.size; p++) {
        if (*p != 0xa1 || !match(p, setter_head, sizeof(setter_head) / sizeof(*setter_head)) ||
            memcmp(p + CLAMP_AT, clamp, sizeof(clamp))) continue;
        if (fn) return 0; /* ambiguous */
        fn = p;
    }
    if (!fn) return 0;
    uintptr_t global;
    memcpy(&global, fn + 1, 4);
    if (!inside(&data, (BYTE *)(global + delta), 4)) return 0;
    int32_t displacement;
    memcpy(&displacement, fn + 0xf8, 4);
    if (fn[0xf7] != 0xe8 || !inside(&text, fn + 0xfc + displacement, 1) ||
        fn[0xfc] != 0x5e || fn[0xfd] != 0x5b || fn[0xfe] != 0xc2) return 0;

    /* The camera's vtable holds the setter; the attribute object's vtable starts with the
       minimum and maximum getters. Both live in .rdata. The SecuROM-wrapped retail builds keep the
       getters encrypted on disk until the game starts, so when no single table is found here the
       hook confirms the table on the live camera instead (zlr_attribute_table), with the same check. */
    uintptr_t want = (uintptr_t)fn - delta, *vt = NULL;
    int in_view = 0, tables = 0;
    for (uintptr_t *p = (uintptr_t *)rdata.start; (BYTE *)(p + 2) <= rdata.start + rdata.size; p++) {
        if (*p == want && (BYTE *)p - VIEW_SLOT >= rdata.start) in_view = 1;
        BYTE *a = (BYTE *)(p[0] + delta), *b = (BYTE *)(p[1] + delta);
        if (!inside(&text, a, sizeof(get_min)) || !inside(&text, b, sizeof(get_max)) ||
            memcmp(a, get_min, sizeof(get_min)) || memcmp(b, get_max, sizeof(get_max))) continue;
        tables++;
        vt = p;
    }
    if (!in_view) return 0;
    bound_text = text; bound_rdata = rdata; bound_delta = delta;
    *setter = fn;
    *attributes_vtable = tables == 1 ? (uintptr_t)vt - delta : 0;
    return 1;
}

/* A camera limit table, as the live camera holds it: in .rdata, its first two slots the minimum and
   maximum getters. Valid after a successful bind; the getters are read now, decrypted. */
int zlr_attribute_table(uintptr_t vtable) {
    uintptr_t *slots = (uintptr_t *)vtable;
    if (!bound_rdata.start || !inside(&bound_rdata, slots, 2 * sizeof(*slots)) ||
        !zlr_memory(slots, 2 * sizeof(*slots), 0)) return 0;
    BYTE *a = (BYTE *)(slots[0] + bound_delta), *b = (BYTE *)(slots[1] + bound_delta);
    return inside(&bound_text, a, sizeof(get_min)) && inside(&bound_text, b, sizeof(get_max)) &&
           zlr_memory(a, sizeof(get_min), 0) && zlr_memory(b, sizeof(get_max), 0) &&
           !memcmp(a, get_min, sizeof(get_min)) && !memcmp(b, get_max, sizeof(get_max));
}

int zlr_bind(void **setter, uintptr_t *attributes_vtable) {
    return zlr_bind_image((BYTE *)GetModuleHandleW(NULL), setter, attributes_vtable);
}
