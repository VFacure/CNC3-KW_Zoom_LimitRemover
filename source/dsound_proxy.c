#define DIRECTSOUND_VERSION 0x0900
#include <windows.h>
#include <dsound.h>
#include <unknwn.h>
#include <string.h>
#include "zoom.h"

static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static HMODULE system_dsound;
static FARPROC functions[12];
static BOOL CALLBACK load_system(PINIT_ONCE init, PVOID parameter, PVOID *context) {
    (void)init; (void)parameter; (void)context;
    WCHAR path[MAX_PATH];
    UINT length = GetSystemDirectoryW(path, MAX_PATH);
    if (!length || length >= MAX_PATH - 12) return FALSE;
    memcpy(path + length, L"\\dsound.dll", 12 * sizeof(WCHAR));
    system_dsound = LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!system_dsound) return FALSE;
    const char *names[] = {
        "DirectSoundCreate", "DirectSoundEnumerateA", "DirectSoundEnumerateW",
        "DllCanUnloadNow", "DllGetClassObject", "DirectSoundCaptureCreate",
        "DirectSoundCaptureEnumerateA", "DirectSoundCaptureEnumerateW", "GetDeviceID",
        "DirectSoundFullDuplexCreate", "DirectSoundCreate8", "DirectSoundCaptureCreate8"
    };
    for (unsigned i = 0; i < 12; i++) {
        functions[i] = GetProcAddress(system_dsound, names[i]);
        if (!functions[i]) return FALSE;
    }
    return TRUE;
}
static FARPROC resolve(unsigned index) {
    if (!InitOnceExecuteOnce(&once, load_system, NULL, NULL)) return NULL;
    return functions[index];
}
static void initialize(void) {
    DWORD error = GetLastError();
    ZLR_Initialize(NULL);
    SetLastError(error);
}

HRESULT WINAPI DirectSoundCreate(LPCGUID id, LPDIRECTSOUND *out, LPUNKNOWN outer) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID, LPDIRECTSOUND *, LPUNKNOWN);
    Fn fn = (Fn)(void *)resolve(0);
    if (!fn) { if (out) *out = NULL; return E_FAIL; }
    HRESULT hr = fn(id, out, outer);
    initialize();
    return hr;
}
HRESULT WINAPI DirectSoundCreate8(LPCGUID id, LPDIRECTSOUND8 *out, LPUNKNOWN outer) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID, LPDIRECTSOUND8 *, LPUNKNOWN);
    Fn fn = (Fn)(void *)resolve(10);
    if (!fn) { if (out) *out = NULL; return E_FAIL; }
    HRESULT hr = fn(id, out, outer);
    initialize();
    return hr;
}
HRESULT WINAPI DirectSoundEnumerateA(LPDSENUMCALLBACKA callback, LPVOID context) {
    typedef HRESULT (WINAPI *Fn)(LPDSENUMCALLBACKA, LPVOID);
    Fn fn = (Fn)(void *)resolve(1); return fn ? fn(callback, context) : E_FAIL;
}
HRESULT WINAPI DirectSoundEnumerateW(LPDSENUMCALLBACKW callback, LPVOID context) {
    typedef HRESULT (WINAPI *Fn)(LPDSENUMCALLBACKW, LPVOID);
    Fn fn = (Fn)(void *)resolve(2); return fn ? fn(callback, context) : E_FAIL;
}
HRESULT WINAPI DllCanUnloadNow(void) {
    typedef HRESULT (WINAPI *Fn)(void); Fn fn = (Fn)(void *)resolve(3); return fn ? fn() : S_FALSE;
}
HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID iid, LPVOID *out) {
    typedef HRESULT (WINAPI *Fn)(REFCLSID, REFIID, LPVOID *);
    Fn fn = (Fn)(void *)resolve(4);
    if (!fn) { if (out) *out = NULL; return CLASS_E_CLASSNOTAVAILABLE; }
    return fn(clsid, iid, out);
}
HRESULT WINAPI DirectSoundCaptureCreate(LPCGUID id, LPDIRECTSOUNDCAPTURE *out, LPUNKNOWN outer) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID, LPDIRECTSOUNDCAPTURE *, LPUNKNOWN);
    Fn fn = (Fn)(void *)resolve(5);
    if (!fn) { if (out) *out = NULL; return E_FAIL; } return fn(id, out, outer);
}
HRESULT WINAPI DirectSoundCaptureEnumerateA(LPDSENUMCALLBACKA callback, LPVOID context) {
    typedef HRESULT (WINAPI *Fn)(LPDSENUMCALLBACKA, LPVOID);
    Fn fn = (Fn)(void *)resolve(6); return fn ? fn(callback, context) : E_FAIL;
}
HRESULT WINAPI DirectSoundCaptureEnumerateW(LPDSENUMCALLBACKW callback, LPVOID context) {
    typedef HRESULT (WINAPI *Fn)(LPDSENUMCALLBACKW, LPVOID);
    Fn fn = (Fn)(void *)resolve(7); return fn ? fn(callback, context) : E_FAIL;
}
HRESULT WINAPI GetDeviceID(LPCGUID source, LPGUID destination) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID, LPGUID);
    Fn fn = (Fn)(void *)resolve(8); return fn ? fn(source, destination) : E_FAIL;
}
HRESULT WINAPI DirectSoundFullDuplexCreate(LPCGUID capture, LPCGUID render,
    LPCDSCBUFFERDESC capture_desc, LPCDSBUFFERDESC render_desc, HWND window, DWORD level,
    LPDIRECTSOUNDFULLDUPLEX *duplex, LPDIRECTSOUNDCAPTUREBUFFER8 *capture_buffer,
    LPDIRECTSOUNDBUFFER8 *render_buffer, LPUNKNOWN outer) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID,LPCGUID,LPCDSCBUFFERDESC,LPCDSBUFFERDESC,HWND,DWORD,
        LPDIRECTSOUNDFULLDUPLEX *,LPDIRECTSOUNDCAPTUREBUFFER8 *,LPDIRECTSOUNDBUFFER8 *,LPUNKNOWN);
    Fn fn = (Fn)(void *)resolve(9);
    if (!fn) return E_FAIL;
    return fn(capture,render,capture_desc,render_desc,window,level,duplex,capture_buffer,render_buffer,outer);
}
HRESULT WINAPI DirectSoundCaptureCreate8(LPCGUID id, LPDIRECTSOUNDCAPTURE8 *out, LPUNKNOWN outer) {
    typedef HRESULT (WINAPI *Fn)(LPCGUID, LPDIRECTSOUNDCAPTURE8 *, LPUNKNOWN);
    Fn fn = (Fn)(void *)resolve(11);
    if (!fn) { if (out) *out = NULL; return E_FAIL; } return fn(id, out, outer);
}
