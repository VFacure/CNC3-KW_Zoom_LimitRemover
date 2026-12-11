#include <windows.h>
#include "zoom.h"
#include "executable_guard.h"

static LONG state;
DWORD WINAPI ZLR_Initialize(void *reserved) {
    (void)reserved;
    if (InterlockedCompareExchange(&state, 1, 0)) return (DWORD)state;
    if (!zlr_executable_verified()) { state = 3; return 3; }
    zlr_log("Zoom Limit Remover KW 1.2.0 initializing (PID %lu); no executable hash requirement", GetCurrentProcessId());
    void *setter; uintptr_t attributes;
    if (!zlr_bind(&setter, &attributes)) {
        zlr_log("Camera code not found in this engine build (Kane's Wrath 1.0 to 1.3 are supported); zoom is unchanged and audio forwarding stays active");
        state = 3; return 3;
    }
    HMODULE pinned;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           (LPCWSTR)(void *)&ZLR_Initialize, &pinned)) { state = 4; return 4; }
    ZLRConfig config = zlr_config();
    if (!zlr_install(setter, attributes, config)) { zlr_log("Camera hook installation failed"); state = 4; return 4; }
    zlr_log("Camera zoom hook installed at %p; zoom-in factor %.3f, zoom-out factor %.3f%s", setter, config.minimum_factor, config.maximum_factor,
            attributes ? "" : "; the camera limit table is confirmed on the live camera");
    state = 2;
    return 2;
}
DWORD WINAPI ZLR_Status(void *reserved) { (void)reserved; return (DWORD)state; }
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}
