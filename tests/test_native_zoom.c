#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../source/zoom.h"
#include "../tools/minhook/include/MinHook.h"

int zlr_bind_image(BYTE *, void **, uintptr_t *);
typedef void (__thiscall *Setter)(void *, float);
static Setter entry;
static BYTE controls[256];
static BYTE *control_pointer = controls;
static int updates, nested, refresh;
static float __thiscall minimum(void *self) { return *(float *)((BYTE *)self + 4); }
static float __thiscall maximum(void *self) { return *(float *)((BYTE *)self + 8); }
static void __thiscall update(void *self) {
    updates++;
    if (nested) { nested = 0; entry(self, 2000); }
    if (refresh) {
        refresh = 0;
        *(float *)((BYTE *)self + 0x24bc) = 140;
        *(float *)((BYTE *)self + 0x24c0) = 500;
    }
}
void zlr_log(const char *format, ...) {
    va_list args; va_start(args, format); vprintf(format, args); putchar('\n'); va_end(args);
}
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    CHECK(argc == 2);
    FILE *file = fopen(argv[1], "rb"); CHECK(file != NULL);
    CHECK(fseek(file, 0, SEEK_END) == 0);
    long length = ftell(file); CHECK(length > 4096);
    rewind(file);
    BYTE *raw = malloc((size_t)length); CHECK(raw != NULL);
    CHECK(fread(raw, 1, (size_t)length, file) == (size_t)length); fclose(file);
    IMAGE_DOS_HEADER *dos = (void *)raw; CHECK(dos->e_magic == IMAGE_DOS_SIGNATURE);
    IMAGE_NT_HEADERS32 *nt = (void *)(raw + dos->e_lfanew);
    CHECK(nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386);
    SIZE_T image_size = nt->OptionalHeader.SizeOfImage; CHECK(image_size >= 0x400000);
    BYTE *image = VirtualAlloc(NULL, image_size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); CHECK(image != NULL);
    memcpy(image, raw, nt->OptionalHeader.SizeOfHeaders);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    for (unsigned n = 0; n < nt->FileHeader.NumberOfSections; n++) {
        CHECK(section[n].PointerToRawData + section[n].SizeOfRawData <= (unsigned long)length);
        CHECK(section[n].VirtualAddress + section[n].SizeOfRawData <= image_size);
        memcpy(image + section[n].VirtualAddress, raw + section[n].PointerToRawData, section[n].SizeOfRawData);
    }
    free(raw);

    /* The image is mapped where the test can put it and never relocated: the binder finds the
       sites by their instructions and follows stored addresses relative to the preferred base. */
    void *resolved; uintptr_t resolved_attributes;
    CHECK(zlr_bind_image(image, &resolved, &resolved_attributes));
    BYTE *native = resolved;
    IMAGE_NT_HEADERS32 *headers = (void *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    uintptr_t setter_rva = (uintptr_t)(native - image);
    uintptr_t attributes_rva = resolved_attributes - headers->OptionalHeader.ImageBase;
    DWORD stamp = headers->FileHeader.TimeDateStamp;
    printf("%s: build stamp %08lx, camera setter at RVA %#lx, attribute vtable at RVA %#lx\n",
           argv[1], (unsigned long)stamp, (unsigned long)setter_rva, (unsigned long)attributes_rva);
    /* Known builds: Kane's Wrath 1.2 (2012) and the 2025 update (1.3). */
    if (stamp == 0x501830d8) CHECK(setter_rva == 0x9b5d5 && attributes_rva == 0x61b334);
    if (stamp == 0x67b64c7c) CHECK(setter_rva == 0x3e71f3 && attributes_rva == 0x6a5f8c);
    IMAGE_NT_HEADERS32 *mapped_nt = (void *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    mapped_nt->FileHeader.Characteristics |= IMAGE_FILE_LARGE_ADDRESS_AWARE;
    mapped_nt->FileHeader.TimeDateStamp ^= 0x12345678;
    mapped_nt->OptionalHeader.CheckSum ^= 0xabcdef;
    CHECK(zlr_bind_image(image, &resolved, &resolved_attributes));
    native[5] ^= 1;
    CHECK(!zlr_bind_image(image, &resolved, &resolved_attributes));
    native[5] ^= 1;

    /* Exercise the real engine setter bytes in this test process only. Replace its
       settings pointer and its rendering-update call with local test fixtures. */
    BYTE *code = VirtualAlloc(NULL, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); CHECK(code != NULL);
    memcpy(code, native, 0x102);
    *(uintptr_t *)(code + 1) = (uintptr_t)&control_pointer;
    *(uint32_t *)(code + 0xf8) = (uint32_t)(uintptr_t)&update - (uint32_t)(uintptr_t)(code + 0xfc);
    FlushInstructionCache(GetCurrentProcess(), code, 0x102);
    entry = (Setter)(void *)code;
    /* A second copy of the setter in the code section makes the match ambiguous: refuse. */
    BYTE *spare = native > image + 0x2000 ? native - 0x1000 : native + 0x1000;
    BYTE saved[0x102]; memcpy(saved, spare, sizeof(saved)); memcpy(spare, native, sizeof(saved));
    CHECK(!zlr_bind_image(image, &resolved, &resolved_attributes));
    memcpy(spare, saved, sizeof(saved));
    CHECK(zlr_bind_image(image, &resolved, &resolved_attributes) && resolved == native);
    BYTE *view = calloc(1, 0x2500); CHECK(view != NULL);
    uintptr_t table[] = {(uintptr_t)&minimum, (uintptr_t)&maximum};
    *(uintptr_t *)(view + 0x24b8) = (uintptr_t)table;
    float *lo = (void *)(view + 0x24bc), *hi = (void *)(view + 0x24c0), *height = (void *)(view + 0x40);
    *lo = 130; *hi = 425; *height = 425; view[0x44] = 1;
    entry(view, 800); CHECK(*height == 425 && updates == 1);
    ZLRConfig config = {0.5f, 2.0f};
    CHECK(zlr_install((void *)entry, (uintptr_t)table, config));
    entry(view, 800); CHECK(*height == 800 && *lo == 130 && *hi == 425);
    for (int i = 0; i < 20; i++) { entry(view, 2000); CHECK(*height == 850 && *hi == 425); }
    entry(view, 1); CHECK(*height == 65 && *lo == 130);
    *lo = 200; *hi = 1200;
    entry(view, 2500); CHECK(*height == 2400 && *hi == 1200);
    entry(view, 1); CHECK(*height == 100 && *lo == 200);
    *(unsigned *)(view + 0x2350) = 1; *height = 300;
    entry(view, 2000); CHECK(*height == 300 && *lo == 200 && *hi == 1200);
    *(unsigned *)(view + 0x2350) = 0;
    *lo = 130; *hi = 425;
    nested = 1; entry(view, 800); CHECK(*height == 850 && *lo == 130 && *hi == 425);
    refresh = 1; entry(view, 800); CHECK(*lo == 140 && *hi == 500);
    uintptr_t other_table[] = {(uintptr_t)&minimum, (uintptr_t)&maximum};
    *(uintptr_t *)(view + 0x24b8) = (uintptr_t)other_table;
    entry(view, 2000); CHECK(*height == 500);
    CHECK(MH_DisableHook((void *)entry) == MH_OK);
    CHECK(MH_RemoveHook((void *)entry) == MH_OK);
    CHECK(MH_Uninitialize() == MH_OK);
    VirtualFree(code, 0, MEM_RELEASE); VirtualFree(image, 0, MEM_RELEASE); free(view);
    puts("PASS: actual engine setter, expanded bounds, native locks, map-specific limits, restoration, no compounding, nested calls, refresh ownership; LAA/header changes accepted and wrong instructions refused. No game launched.");
    return 0;
}
