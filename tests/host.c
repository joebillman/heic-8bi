#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "../src/format.h"

#define REQUIRE(expr) do { if (!(expr)) { \
    fprintf(stderr,"Failure at line %d: %s (result %d, Windows %lu)\n", \
        __LINE__, #expr, result, GetLastError()); return 1; } } while (0)

// Run from the repository root. Exercise the actual exported entry point.
int wmain(int argc, wchar_t **argv) {
    int16_t result = 0;
    REQUIRE(argc == 3 || argc == 5);
    HMODULE module = LoadLibraryW(L"build\\Plug-ins\\HEIC.8bi");
    REQUIRE(module);
    HRSRC info = FindResourceW(module, MAKEINTRESOURCEW(16000), L"PiPL");
    REQUIRE(info);
    HGLOBAL resource = LoadResource(module, info);
    REQUIRE(resource);
    const BYTE *data = LockResource(resource);
    REQUIRE(data);
    BOOL extensions = FALSE;
    DWORD size = SizeofResource(module, info);
    for (DWORD i = 0; i + 24 <= size; ++i) {
        if (!memcmp(data+i, "MIB8xEdR", 8) && !memcmp(data+i+16, "HEICHEIF", 8))
            extensions = TRUE;
    }
    REQUIRE(extensions);
    Entry entry = (Entry)(void *)GetProcAddress(module, "PluginMain");
    REQUIRE(entry);
    Format r = {0};
    intptr_t state = 0;
    r.file = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, NULL,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    REQUIRE(r.file != INVALID_HANDLE_VALUE);
    BOOL valid = !wcscmp(argv[2], L"ok");
    BOOL reject = !wcscmp(argv[2], L"reject");
    REQUIRE(valid || reject || !wcscmp(argv[2], L"corrupt"));
    for (int run = 0; run < 3; ++run) {
        REQUIRE(SetFilePointer(r.file, 2, NULL, FILE_BEGIN) == 2);
        entry(FILTER_FILE, &r, &state, &result);
        REQUIRE(result == (reject ? CANNOT_READ : OK));
        REQUIRE(SetFilePointer(r.file, 0, NULL, FILE_CURRENT) == 2);
        entry(PREPARE, &r, &state, &result);
        REQUIRE(result == OK);
        entry(START, &r, &state, &result);
        REQUIRE(SetFilePointer(r.file, 0, NULL, FILE_CURRENT) == 2);
        if (valid) {
            REQUIRE(result == OK && r.pixels && state);
            REQUIRE(r.mode == 3 && r.bits == 8 && r.channels == 3);
            REQUIRE(r.width > 0 && r.height > 0);
            REQUIRE(r.right == r.width && r.bottom == r.height && !r.left && !r.top);
            REQUIRE(r.pixel_stride == 3 && r.row_stride == 3*r.width && r.channel_stride == 1);
            if (argc == 5) REQUIRE(r.width == _wtoi(argv[3]) && r.height == _wtoi(argv[4]));
            BYTE *rgb = r.pixels;
            BOOL varied = FALSE;
            for (int i = 3; i < r.row_stride * r.height; i += 3) {
                if (memcmp(rgb+i, rgb, 3)) { varied = TRUE; break; }
            }
            REQUIRE(varied);
            size_t mid = (r.height/2)*r.row_stride + 3*(r.width/2);
            printf("%dx%d, center RGB %u %u %u\n",r.width,r.height,rgb[mid],rgb[mid+1],rgb[mid+2]);
            if (run != 1) {
                entry(CONTINUE_READ, &r, &state, &result);
                REQUIRE(result == OK && !r.pixels);
            }
        } else REQUIRE(result == CANNOT_READ && !r.pixels && !state);
        entry(FINISH, &r, &state, &result);
        REQUIRE(result == OK && !state && !r.pixels);
    }
    REQUIRE(CloseHandle(r.file));
    REQUIRE(FreeLibrary(module));
    puts("PASS");
    return 0;
}
