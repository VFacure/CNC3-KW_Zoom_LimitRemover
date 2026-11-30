#include <windows.h>
#include <stdio.h>
#include "../source/zoom.h"
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(void) {
    WCHAR path[32768]; CHECK(zlr_file_path(path,32768,L"Zoom_LimitRemover.ini"));
    CHECK(GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES);
    ZLRConfig c = zlr_config(); CHECK(c.minimum_factor == 0.5f && c.maximum_factor == 2);
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomInMultiplier",L"0.25",path));
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomOutMultiplier",L"4",path));
    c = zlr_config(); CHECK(c.minimum_factor == 0.25f && c.maximum_factor == 4);
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomInMultiplier",L"1e-100",path));
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomOutMultiplier",L"nan",path));
    c = zlr_config(); CHECK(c.minimum_factor == 0.5f && c.maximum_factor == 2);
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomInMultiplier",L"2",path));
    CHECK(WritePrivateProfileStringW(L"Zoom",L"ZoomOutMultiplier",L"0.5",path));
    c = zlr_config(); CHECK(c.minimum_factor == 0.5f && c.maximum_factor == 2);
    CHECK(DeleteFileW(path));
    puts("PASS: default and custom factors; malformed, nonfinite, underflow and shrinking-range values fall back to defaults.");
    return 0;
}
