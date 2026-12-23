#pragma once
#include <stdint.h>
#include <stddef.h>

// Only the prefix used by the legacy Windows x64 image-format interface.
// The host owns the record and file. Never allocate a host record in the plug-in.
// CS6 uses four-byte packing even though handles are eight bytes on Win64.
#pragma pack(push, 4)
typedef struct {
    int32_t serial;
    void *abort_callback, *progress_callback;
    int32_t budget, fork_sizes[4];
    void *file, *resources, *spec;
    int16_t mode, height, width, bits, channels;
    int32_t dpi_x, dpi_y;
    uint8_t palettes[3][256];
    void *pixels;
    int16_t top, left, bottom, right;
    int16_t first_channel, last_channel, pixel_stride;
    int32_t row_stride, channel_stride;
} Format;
#pragma pack(pop)

_Static_assert(sizeof(void *) == 8, "Requires x64");
_Static_assert(offsetof(Format, file) == 40, "Unexpected file handle offset");
_Static_assert(offsetof(Format, pixels) == 852, "Unexpected pixel pointer offset");
_Static_assert(offsetof(Format, row_stride) == 876, "Unexpected row stride offset");

enum { ABOUT = 0, PREPARE = 1, START = 2, CONTINUE_READ = 3, FINISH = 4, FILTER_FILE = 17 };
enum { OK = 0, BAD_ARGUMENT = -30500, CANNOT_READ = -30501, NO_MEMORY = -108 };
typedef void (*Entry)(int16_t, Format *, intptr_t *, int16_t *);
