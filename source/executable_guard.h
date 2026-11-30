#ifndef ZLR_EXECUTABLE_GUARD_H
#define ZLR_EXECUTABLE_GUARD_H
#include <windows.h>
int zlr_executable_identity_supported(const WCHAR *path,const BYTE *headers,SIZE_T available);
int zlr_executable_verified(void);
#endif
