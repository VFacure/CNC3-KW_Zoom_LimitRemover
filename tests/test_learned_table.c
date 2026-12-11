/* The camera limit table confirmed on the live camera, for builds whose getters cannot be read at load
   (the SecuROM-wrapped retail builds decrypt them when the game starts). The engine file is mapped as an
   image at its own base, never run: the test calls a copy of the engine's camera setter, which calls the
   engine's own getters through the engine's own table.
   usage: test_learned_table.exe <engine file>  (link at a base other than 0x400000)
   Windows maps its own start-up files and heaps into low memory, often over the engine's base, before main
   runs. So the test starts a suspended copy of itself, reserves the engine's range in it, and that copy
   releases the range and maps the engine there before anything else can take it. */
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
static BYTE controls[256];
static BYTE *control_pointer = controls;
static int updates;
static float __thiscall minimum(void *self) { return *(float *)((BYTE *)self + 4); }
static float __thiscall maximum(void *self) { return *(float *)((BYTE *)self + 8); }
static void __thiscall update(void *self) { (void)self; updates++; }
void zlr_log(const char *format, ...) {
    va_list args; va_start(args, format); vprintf(format, args); putchar('\n'); va_end(args);
}
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

/* The engine file's preferred base and size, read from its headers (e_lfanew may be up to 0x10000). */
static int engine_range(const char *file, uintptr_t *base, SIZE_T *size) {
    static BYTE head[0x11000];
    FILE *f = fopen(file, "rb"); if (!f) return 0;
    size_t got = fread(head, 1, sizeof head, f); fclose(f);
    if (got < sizeof(IMAGE_DOS_HEADER)) return 0;
    LONG at = ((IMAGE_DOS_HEADER *)head)->e_lfanew;
    if (at <= 0 || (size_t)at + sizeof(IMAGE_NT_HEADERS32) > got) return 0;
    IMAGE_NT_HEADERS32 *nt = (void *)(head + at);
    *base = nt->OptionalHeader.ImageBase; *size = nt->OptionalHeader.SizeOfImage;
    return nt->Signature == IMAGE_NT_SIGNATURE;
}

/* Runs this test again as a child with the engine's range reserved before the child starts. */
static int run_in_clean_child(const char *file) {
    uintptr_t base; SIZE_T size;
    CHECK(engine_range(file, &base, &size));
    WCHAR self[MAX_PATH], line[2 * MAX_PATH + 32], wfile[MAX_PATH];
    CHECK(GetModuleFileNameW(NULL, self, MAX_PATH) > 0);
    CHECK(MultiByteToWideChar(CP_UTF8, 0, file, -1, wfile, MAX_PATH) > 0);
    _snwprintf(line, sizeof line / sizeof *line, L"\"%ls\" \"%ls\" --child", self, wfile);
    for (int attempt = 0; attempt < 20; attempt++) {
        STARTUPINFOW start; PROCESS_INFORMATION child;
        memset(&start, 0, sizeof start); start.cb = sizeof start;
        start.dwFlags = STARTF_USESTDHANDLES;
        start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        start.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        start.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        CHECK(CreateProcessW(self, line, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &start, &child));
        if (!VirtualAllocEx(child.hProcess, (void *)base, size, MEM_RESERVE, PAGE_NOACCESS)) {
            TerminateProcess(child.hProcess, 1); WaitForSingleObject(child.hProcess, INFINITE);
            CloseHandle(child.hThread); CloseHandle(child.hProcess);
            continue;                                   /* its stack or image sits there: start another */
        }
        ResumeThread(child.hThread);
        WaitForSingleObject(child.hProcess, INFINITE);
        DWORD code = 1; GetExitCodeProcess(child.hProcess, &code);
        CloseHandle(child.hThread); CloseHandle(child.hProcess);
        return (int)code;
    }
    printf("FAIL: the engine's range %p..+%lx was never free in a new process\n", (void *)base, (unsigned long)size);
    return 1;
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    CHECK(argc == 2 || (argc == 3 && strcmp(argv[2], "--child") == 0));
    if (argc == 2) return run_in_clean_child(argv[1]);
    {   uintptr_t base; SIZE_T size;                    /* the parent's reservation, released just before mapping */
        CHECK(engine_range(argv[1], &base, &size));
        CHECK(VirtualFree((void *)base, 0, MEM_RELEASE)); }
    WCHAR path[MAX_PATH]; CHECK(MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, path, MAX_PATH) > 0);
    BYTE *image = (BYTE *)LoadLibraryExW(path, NULL, DONT_RESOLVE_DLL_REFERENCES); CHECK(image != NULL);
    IMAGE_NT_HEADERS32 *nt = (void *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    CHECK((uintptr_t)image == nt->OptionalHeader.ImageBase); /* the engine's own addresses work as stored */
    void *native; uintptr_t table;
    CHECK(zlr_bind_image(image, &native, &table) && table != 0);

    /* A copy of the engine setter with its settings pointer and rendering-update call replaced. */
    BYTE *code = VirtualAlloc(NULL, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); CHECK(code != NULL);
    memcpy(code, native, 0x102);
    *(uintptr_t *)(code + 1) = (uintptr_t)&control_pointer;
    *(uint32_t *)(code + 0xf8) = (uint32_t)(uintptr_t)&update - (uint32_t)(uintptr_t)(code + 0xfc);
    FlushInstructionCache(GetCurrentProcess(), code, 0x102);
    Setter entry = (Setter)(void *)code;

    BYTE *view = calloc(1, 0x2500); CHECK(view != NULL);
    uintptr_t foreign[] = {(uintptr_t)&minimum, (uintptr_t)&maximum};
    float *lo = (void *)(view + 0x24bc), *hi = (void *)(view + 0x24c0), *height = (void *)(view + 0x40);
    *lo = 130; *hi = 425; *height = 425; view[0x44] = 1;
    CHECK(!zlr_attribute_table((uintptr_t)foreign) && zlr_attribute_table(table));

    /* Installed with no table known, as on an encrypted build. */
    ZLRConfig config = {0.5f, 2.0f};
    CHECK(zlr_install((void *)entry, 0, config));
    *(uintptr_t *)(view + 0x24b8) = (uintptr_t)foreign;   /* never adopted */
    entry(view, 800); CHECK(*height == 425 && updates == 1);
    *(uintptr_t *)(view + 0x24b8) = table;                /* the engine's own: confirmed and widened */
    entry(view, 800); CHECK(*height == 800 && *lo == 130 && *hi == 425);
    entry(view, 2000); CHECK(*height == 850 && *hi == 425);
    entry(view, 1); CHECK(*height == 65 && *lo == 130);
    *(uintptr_t *)(view + 0x24b8) = (uintptr_t)foreign;   /* once adopted, another table is left alone */
    entry(view, 2000); CHECK(*height == 425);
    CHECK(MH_DisableHook((void *)entry) == MH_OK);
    CHECK(MH_RemoveHook((void *)entry) == MH_OK);
    CHECK(MH_Uninitialize() == MH_OK);
    VirtualFree(code, 0, MEM_RELEASE); free(view); FreeLibrary((HMODULE)image);
    printf("PASS: %s: with no table known at load, the engine's own limit table is confirmed on the live camera and a foreign one never is.\n", argv[1]);
    return 0;
}
