#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "zoom.h"

int zlr_memory(const void *address, SIZE_T size, int write) {
    MEMORY_BASIC_INFORMATION m;
    if (!address || VirtualQuery(address, &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT)
        return 0;
    if (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return 0;
    SIZE_T offset = (uintptr_t)address - (uintptr_t)m.BaseAddress;
    if (offset > m.RegionSize || size > m.RegionSize - offset) return 0;
    if (write && !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY |
                               PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return 0;
    return 1;
}

/* Match the instructions and object layout being used, not a file digest or PE timestamp. */
int zlr_bind_image(BYTE *base, void **setter, uintptr_t *attributes_vtable) {
    if (!zlr_memory(base, 4096, 0)) return 0;
    IMAGE_DOS_HEADER *dos = (void *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 64 || dos->e_lfanew > 2048) return 0;
    IMAGE_NT_HEADERS32 *nt = (void *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt->OptionalHeader.SizeOfImage < 0x806124) return 0;

    BYTE *fn = base + 0x9b5d5;
    static const BYTE prefix[] = {0x53,0x33,0xdb,0x38,0x98,0xcc,0,0,0,0x56,0x8b,0xf1};
    static const BYTE clamp[] = {
        0x57,0x8d,0xbe,0xb8,0x24,0,0,0x8b,0x07,0x8b,0xcf,0xff,0x10,
        0xd9,0x46,0x40,0xd9,0xc9,0xdf,0xf1,0xdd,0xd8,0x76,0x09,
        0x8b,0x07,0x8b,0xcf,0xff,0x10,0xd9,0x5e,0x40,
        0x8b,0x07,0x8b,0xcf,0xff,0x50,0x04,0xd9,0x46,0x40,
        0xdf,0xf1,0xdd,0xd8,0x76,0x0a,0x8b,0x07,0x8b,0xcf,0xff,0x50,0x04,0xd9,0x5e,0x40,0x5f
    };
    static const BYTE get_min[] = {0xd9,0x41,0x04,0xc3};
    static const BYTE get_max[] = {0xd9,0x41,0x08,0xc3};
    uintptr_t global;
    if (!zlr_memory(fn, 0x100, 0) || fn[0] != 0xa1) return 0;
    memcpy(&global, fn + 1, 4);
    if (global != (uintptr_t)(base + 0x806120) || memcmp(fn + 5, prefix, sizeof(prefix)) ||
        memcmp(fn + 0x95, clamp, sizeof(clamp))) return 0;
    uintptr_t *vt = (void *)(base + 0x61b334);
    if (!zlr_memory(vt, 8, 0) || vt[0] != (uintptr_t)(base + 0x2bc456) ||
        vt[1] != (uintptr_t)(base + 0x2be25b)) return 0;
    if (memcmp((void *)vt[0], get_min, sizeof(get_min)) ||
        memcmp((void *)vt[1], get_max, sizeof(get_max))) return 0;
    if (*(uintptr_t *)(base + 0x61d2fc + 0x110) != (uintptr_t)fn) return 0;
    int32_t displacement;
    memcpy(&displacement, fn + 0xf8, 4);
    if (fn[0xf7] != 0xe8 || fn + 0xfc + displacement != base + 0x9a2e9 ||
        fn[0xfc] != 0x5e || fn[0xfd] != 0x5b || fn[0xfe] != 0xc2) return 0;
    *setter = fn;
    *attributes_vtable = (uintptr_t)vt;
    return 1;
}

int zlr_bind(void **setter, uintptr_t *attributes_vtable) {
    return zlr_bind_image((BYTE *)GetModuleHandleW(NULL), setter, attributes_vtable);
}
