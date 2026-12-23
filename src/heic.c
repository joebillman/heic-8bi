#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <wincodec.h>
#include <string.h>
#include "format.h"

enum { MAX_INPUT = 256 * 1024 * 1024, MAX_PIXELS = 100000000, MAX_SIDE = 30000 };

// Require a still-image file type. In particular, don't let WIC dispatch a
// renamed JPEG, movie or AVIF to an unrelated codec.
static BOOL heif_header(const BYTE *p, DWORD n) {
    if (n < 16 || memcmp(p + 4, "ftyp", 4)) return FALSE;
    DWORD size = (DWORD)p[0]<<24 | (DWORD)p[1]<<16 | (DWORD)p[2]<<8 | p[3];
    if (size < 16 || size > n || size % 4) return FALSE;
    BOOL still = FALSE;
    for (DWORD i = 8; i < size; i += 4) {
        if (i == 12) continue;
        if (!memcmp(p+i,"avif",4) || !memcmp(p+i,"avis",4)) return FALSE;
        if (!memcmp(p+i,"heic",4) || !memcmp(p+i,"heix",4) ||
            !memcmp(p+i,"mif1",4) || !memcmp(p+i,"hevc",4) ||
            !memcmp(p+i,"hevx",4)) still = TRUE;
    }
    return still;
}

// Preserve Photoshop's seek position even when rejecting a file.
static int16_t read_file(HANDLE f, BYTE **output, DWORD *length) {
    LARGE_INTEGER size, old, zero = {0};
    if (!GetFileSizeEx(f, &size) || size.QuadPart < 16 || size.QuadPart > MAX_INPUT ||
        !SetFilePointerEx(f, zero, &old, FILE_CURRENT) ||
        !SetFilePointerEx(f, zero, NULL, FILE_BEGIN)) return CANNOT_READ;
    BYTE head[4096];
    DWORD n = size.LowPart < sizeof head ? size.LowPart : sizeof head;
    DWORD got;
    int16_t status = CANNOT_READ;
    if (ReadFile(f, head, n, &got, NULL) && got == n && heif_header(head,n)) {
        if (!output) status = OK;
        else {
            *length = size.LowPart;
            *output = HeapAlloc(GetProcessHeap(), 0, *length);
            if (!*output) status = NO_MEMORY;
            else {
                memcpy(*output, head, n);
                if (n == *length || (ReadFile(f, *output+n, *length-n, &got, NULL) &&
                                     got == *length-n)) status = OK;
            }
        }
    }
    if (!SetFilePointerEx(f, old, NULL, FILE_BEGIN)) return CANNOT_READ;
    return status;
}

#define CHECK(call) do { hr = (call); if (FAILED(hr)) goto cleanup; } while (0)
#define RELEASE(ptr) do { if (ptr) (ptr)->lpVtbl->Release(ptr); } while (0)

static int16_t decode(Format *r, intptr_t *state) {
    BYTE *input = NULL, *rgb = NULL;
    DWORD length = 0;
    int16_t status = read_file(r->file, &input, &length);
    if (status != OK) {
        if (input) HeapFree(GetProcessHeap(), 0, input);
        return status;
    }

    IWICImagingFactory *factory = NULL;
    IWICStream *stream = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *converter = NULL;
    UINT width, height;
    HRESULT init = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    HRESULT hr = init;
    status = CANNOT_READ;
    if (FAILED(init) && init != RPC_E_CHANGED_MODE) goto cleanup;
    CHECK(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                           &IID_IWICImagingFactory, (void **)&factory));
    CHECK(IWICImagingFactory_CreateStream(factory, &stream));
    CHECK(IWICStream_InitializeFromMemory(stream, input, length));
    CHECK(IWICImagingFactory_CreateDecoderFromStream(factory, (IStream *)stream,
            NULL, WICDecodeMetadataCacheOnDemand, &decoder));
    GUID container;
    CHECK(IWICBitmapDecoder_GetContainerFormat(decoder, &container));
    if (!IsEqualGUID(&container, &GUID_ContainerFormatHeif)) goto cleanup;
    CHECK(IWICBitmapDecoder_GetFrame(decoder, 0, &frame));
    CHECK(IWICBitmapFrameDecode_GetSize(frame, &width, &height));
    if (!width || !height || width > MAX_SIDE || height > MAX_SIDE ||
        width * height > MAX_PIXELS) goto cleanup;
    CHECK(IWICImagingFactory_CreateFormatConverter(factory, &converter));
    CHECK(IWICFormatConverter_Initialize(converter, (IWICBitmapSource *)frame,
          &GUID_WICPixelFormat24bppRGB, WICBitmapDitherTypeNone,
          NULL, 0, WICBitmapPaletteTypeCustom));
    UINT bytes = width * height * 3;
    rgb = HeapAlloc(GetProcessHeap(), 0, bytes);
    if (!rgb) { status = NO_MEMORY; goto cleanup; }
    CHECK(IWICFormatConverter_CopyPixels(converter, NULL, width * 3, bytes, rgb));

    r->mode = 3;
    r->width = r->right = (int16_t)width;
    r->height = r->bottom = (int16_t)height;
    r->bits = 8;
    r->channels = 3;
    r->dpi_x = r->dpi_y = 72 << 16;
    r->left = r->top = r->first_channel = 0;
    r->last_channel = 2;
    r->channel_stride = 1;
    r->pixel_stride = 3;
    r->row_stride = (int32_t)width * 3;
    *state = (intptr_t)rgb;
    r->pixels = rgb;
    status = OK;

cleanup:
    if (status && rgb) HeapFree(GetProcessHeap(), 0, rgb);
    RELEASE(converter);
    RELEASE(frame);
    RELEASE(decoder);
    RELEASE(stream);
    RELEASE(factory);
    if (SUCCEEDED(init)) CoUninitialize();
    HeapFree(GetProcessHeap(), 0, input);
    return hr == E_OUTOFMEMORY ? NO_MEMORY : status;
}

// Keep only the decoded buffer across calls. Photoshop consumes it between
// Start and Continue, and can call Finish directly after a cancelled import.
__declspec(dllexport) void PluginMain(int16_t selector, Format *r,
                                    intptr_t *state, int16_t *result) {
    if (!result) return;
    *result = OK;
    if (selector == ABOUT) {
        MessageBoxW(NULL, L"heic-8bi 0.1.0\nRead-only HEIC / HEIF importer using Windows Imaging Component.",
                    L"HEIC / HEIF", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!r || !state) { *result = BAD_ARGUMENT; return; }
    switch (selector) {
    case FILTER_FILE: *result = read_file(r->file, NULL, NULL); break;
    case PREPARE: *state = 0; break;
    case START:
        *state = 0;
        r->pixels = NULL;
        *result = decode(r, state);
        break;
    case CONTINUE_READ:
    case FINISH:
        r->pixels = NULL;
        if (*state) HeapFree(GetProcessHeap(), 0, (void *)*state);
        *state = 0;
        break;
    default: *result = BAD_ARGUMENT;
    }
}
