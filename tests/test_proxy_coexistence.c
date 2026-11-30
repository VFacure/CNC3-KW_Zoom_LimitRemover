#define DIRECTSOUND_VERSION 0x0900
#include <windows.h>
#include <dsound.h>
#include <unknwn.h>
#include <stdio.h>
#include <string.h>

typedef DWORD (WINAPI *State)(void *);
typedef HRESULT (WINAPI *CreateSound)(LPCGUID, LPDIRECTSOUND *, LPUNKNOWN);
typedef HRESULT (WINAPI *CreateInput)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
static BOOL CALLBACK count_audio(LPGUID id, LPCWSTR description, LPCWSTR module, LPVOID context) {
    (void)id; (void)description; (void)module; (*(unsigned *)context)++; return TRUE;
}
int main(int argc, char **argv) {
    CHECK(argc == 2 || argc == 3);
    HMODULE zoom = LoadLibraryA(argv[1]); CHECK(zoom);
    HMODULE input_proxy = argc == 3 ? LoadLibraryA(argv[2]) : NULL;
    if (argc == 3) CHECK(input_proxy);
    const char *names[] = {"DirectSoundCreate","DirectSoundEnumerateA","DirectSoundEnumerateW",
        "DllCanUnloadNow","DllGetClassObject","DirectSoundCaptureCreate","DirectSoundCaptureEnumerateA",
        "DirectSoundCaptureEnumerateW","GetDeviceID","DirectSoundFullDuplexCreate","DirectSoundCreate8","DirectSoundCaptureCreate8"};
    for (unsigned i = 0; i < 12; i++)
        CHECK(GetProcAddress(zoom,names[i]) == GetProcAddress(zoom,MAKEINTRESOURCEA(i+1)));
    WCHAR path[MAX_PATH]; UINT n = GetSystemDirectoryW(path, MAX_PATH); CHECK(n && n < MAX_PATH-12);
    memcpy(path+n,L"\\dsound.dll",12*sizeof(WCHAR));
    HMODULE system = LoadLibraryExW(path,NULL,LOAD_LIBRARY_SEARCH_SYSTEM32); CHECK(system != NULL);
    typedef HRESULT (WINAPI *Enumerate)(LPDSENUMCALLBACKW,LPVOID);
    Enumerate a = (Enumerate)(void *)GetProcAddress(zoom,"DirectSoundEnumerateW");
    Enumerate b = (Enumerate)(void *)GetProcAddress(system,"DirectSoundEnumerateW");
    unsigned ca = 0, cb = 0; CHECK(a(count_audio,&ca) == b(count_audio,&cb) && ca == cb);
    CreateSound create = (CreateSound)(void *)GetProcAddress(zoom,"DirectSoundCreate");
    CreateSound real = (CreateSound)(void *)GetProcAddress(system,"DirectSoundCreate");
    LPDIRECTSOUND x = NULL, y = NULL;
    HRESULT hr1 = create(NULL,&x,NULL), hr2 = real(NULL,&y,NULL);
    CHECK(hr1 == hr2); if (SUCCEEDED(hr1)) CHECK(x && y);
    if (x) x->lpVtbl->Release(x); if (y) y->lpVtbl->Release(y);
    State zoom_state = (State)(void *)GetProcAddress(zoom,"ZLR_Status");
    CHECK(zoom_state && zoom_state(NULL) == 3);
    if (input_proxy) {
    CreateInput input_create = (CreateInput)(void *)GetProcAddress(input_proxy,"DirectInput8Create"); CHECK(input_create != NULL);
    const IID iid = {0xbf798030,0x483a,0x4da2,{0xaa,0x99,0x5d,0x64,0xed,0x36,0x97,0x00}};
    void *input = NULL;
    CHECK(SUCCEEDED(input_create(GetModuleHandleW(NULL),0x0800,&iid,&input,NULL)) && input);
    ((IUnknown *)input)->lpVtbl->Release((IUnknown *)input);
    CHECK(FreeLibrary(input_proxy));
    }
    CHECK(FreeLibrary(zoom));
    puts("PASS: DirectSound exports and ordinals, system audio forwarding, unrelated-host rejection and optional DirectInput proxy coexistence. No audio playback, capture or game launch.");
    return 0;
}
