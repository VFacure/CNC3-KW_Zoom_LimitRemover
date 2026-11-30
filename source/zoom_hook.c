#include <windows.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "zoom.h"
#include "../tools/minhook/include/MinHook.h"

typedef void (__thiscall *ZoomSetter)(void *, float);
static ZoomSetter original_setter;
static uintptr_t expected_attributes;
static ZLRConfig settings;
static __thread unsigned depth;
static LONG logged;

static void __fastcall zoom_setter(void *self, void *unused, float height) {
    (void)unused;
    BYTE *attributes = (BYTE *)self + 0x24b8;
    if (depth || !zlr_memory(self, 0x24c4, 0) ||
        !zlr_memory(attributes + 4, 8, 1) ||
        *(uintptr_t *)attributes != expected_attributes ||
        !*((BYTE *)self + 0x44) || !isfinite(height)) {
        original_setter(self, height);
        return;
    }
    float old[2], wider[2];
    memcpy(old, attributes + 4, sizeof(old));
    wider[0] = old[0] * settings.minimum_factor;
    wider[1] = old[1] * settings.maximum_factor;
    if (!isfinite(old[0]) || !isfinite(old[1]) || old[0] < 0 || old[1] <= old[0] ||
        !isfinite(wider[0]) || !isfinite(wider[1]) || wider[0] < 0 || wider[1] <= wider[0]) {
        original_setter(self, height);
        return;
    }
    depth++;
    memcpy(attributes + 4, wider, sizeof(wider));
    original_setter(self, height);
    /* A nested engine refresh owns any limits it changed itself. */
    if (!memcmp(attributes + 4, wider, sizeof(wider)))
        memcpy(attributes + 4, old, sizeof(old));
    depth--;
    if (!InterlockedCompareExchange(&logged, 1, 0))
        zlr_log("Camera limits %.3f..%.3f expanded to %.3f..%.3f; request %.3f",
                old[0], old[1], wider[0], wider[1], height);
}

int zlr_install(void *setter, uintptr_t attributes_vtable, ZLRConfig config) {
    if (!isfinite(config.minimum_factor) || !isfinite(config.maximum_factor) ||
        config.minimum_factor <= 0 || config.minimum_factor > 1 || config.maximum_factor < 1) return 0;
    settings = config;
    expected_attributes = attributes_vtable;
    MH_STATUS status = MH_Initialize();
    if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) return 0;
    status = MH_CreateHook(setter, (void *)&zoom_setter, (void **)&original_setter);
    if (status != MH_OK) return 0;
    if (MH_EnableHook(setter) != MH_OK) {
        MH_RemoveHook(setter);
        return 0;
    }
    return 1;
}
