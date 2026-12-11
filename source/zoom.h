#ifndef ZLR_ZOOM_H
#define ZLR_ZOOM_H
#include <windows.h>
#include <stdint.h>
typedef struct { float minimum_factor, maximum_factor; } ZLRConfig;
int zlr_memory(const void *address, SIZE_T size, int write);
int zlr_bind(void **setter, uintptr_t *attributes_vtable);
int zlr_attribute_table(uintptr_t vtable);
int zlr_install(void *setter, uintptr_t attributes_vtable, ZLRConfig config);
void zlr_log(const char *format, ...);
ZLRConfig zlr_config(void);
int zlr_file_path(WCHAR *path, SIZE_T count, const WCHAR *name);
DWORD WINAPI ZLR_Initialize(void *reserved);
#endif
