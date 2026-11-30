#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <wchar.h>
#include <math.h>
#include <stdlib.h>
#include "zoom.h"

int zlr_file_path(WCHAR *path, SIZE_T count, const WCHAR *name) {
    HMODULE module = NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)(void *)&zlr_file_path, &module)) return 0;
    DWORD length = GetModuleFileNameW(module, path, (DWORD)count);
    if (!length || length >= count) return 0;
    while (length && path[length - 1] != L'\\') length--;
    if (!length || wcslen(name) >= count - length) return 0;
    wcscpy(path + length, name);
    return 1;
}

static float factor(const WCHAR *path, const WCHAR *name, float fallback, int minimum) {
    WCHAR text[64], *end;
    if (!GetPrivateProfileStringW(L"Zoom", name, L"", text, 64, path)) return fallback;
    double n = wcstod(text, &end);
    while (*end == L' ' || *end == L'\t') end++;
    if (*end || !isfinite(n) || n <= 0 || (minimum ? n > 1 : n < 1) ||
        !isfinite((float)n) || (float)n <= 0) return fallback;
    return (float)n;
}

ZLRConfig zlr_config(void) {
    ZLRConfig config = {0.5f, 2.0f};
    WCHAR path[32768];
    if (zlr_file_path(path, 32768, L"Zoom_LimitRemover.ini")) {
        config.minimum_factor = factor(path, L"ZoomInMultiplier", 0.5f, 1);
        config.maximum_factor = factor(path, L"ZoomOutMultiplier", 2.0f, 0);
    }
    return config;
}

void zlr_log(const char *format, ...) {
    WCHAR path[32768];
    if (!zlr_file_path(path, 32768, L"Zoom_LimitRemover.log")) return;
    char text[1024];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(text, sizeof(text) - 3, format, args);
    va_end(args);
    if (length < 0) return;
    if (length > (int)sizeof(text) - 3) length = sizeof(text) - 3;
    text[length++] = '\r'; text[length++] = '\n';
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written;
        WriteFile(file, text, (DWORD)length, &written, NULL);
        CloseHandle(file);
    }
}
