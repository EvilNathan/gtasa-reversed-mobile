#include "RtPng.h"

#include <csetjmp>
#include <cstddef>

// rtpng.cpp reimplementation; see RtPng.h for status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
// bastream.cpp (signatures from RwStreamFree.h).
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* pData); // 0x280E44
RwBool RwStreamClose(RwStream* stream, void* pData); // 0x280D24
uint32 RwStreamRead(RwStream* stream, void* buffer,
                    uint32 length); // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length); // 0x280A84
// baerr.cpp.
int32 _rwerror(int32 code, ...);   // 0x27D308
void RwErrorSet(RwError* error);   // 0x27D274
// RwImageCreate/RwImageDestroy/RwImageFreePixels/
// RwImageAllocatePixels are declared in RwImage.h.

// libpng (C linkage, PLT targets TERAMATI via relocations).
extern "C" {
using png_malloc_ptr = void* (*)(png_struct_def*, std::size_t);
using png_free_ptr = void (*)(png_struct_def*, void*);
using png_rw_ptr = void (*)(png_struct_def*, uint8*, std::size_t);
using png_flush_ptr = void (*)(png_struct_def*);
using png_longjmp_ptr = void (*)(jmp_buf, int);

png_struct_def* png_create_write_struct_2(
    const char* user_png_ver, void* error_ptr, void* error_fn,
    void* warning_fn, void* mem_ptr, png_malloc_ptr malloc_fn,
    png_free_ptr free_fn); // 0x2A61C4
png_struct_def* png_create_read_struct_2(
    const char* user_png_ver, void* error_ptr, void* error_fn,
    void* warning_fn, void* mem_ptr, png_malloc_ptr malloc_fn,
    png_free_ptr free_fn); // 0x294424
png_info_def* png_create_info_struct(png_struct_def* png_ptr); // 0x28BB34
jmp_buf* png_set_longjmp_fn(png_struct_def* png_ptr,
                            png_longjmp_ptr longjmp_fn,
                            std::size_t jmp_buf_size); // 0x291238
void png_destroy_write_struct(png_struct_def** png_ptr_ptr,
                              png_info_def** info_ptr_ptr); // 0x2A66B4
void png_destroy_read_struct(png_struct_def** png_ptr_ptr,
                             png_info_def** info_ptr_ptr,
                             png_info_def** end_info_ptr_ptr); // 0x2954EC
void png_set_write_fn(png_struct_def* png_ptr, void* io_ptr,
                      png_rw_ptr write_data_fn,
                      png_flush_ptr output_flush_fn); // 0x2A59C4
void png_set_read_fn(png_struct_def* png_ptr, void* io_ptr,
                     png_rw_ptr read_data_fn); // 0x298F54
void png_set_IHDR(png_struct_def* png_ptr, png_info_def* info_ptr,
                  uint32 width, uint32 height, int32 bit_depth,
                  int32 color_type, int32 interlace_type,
                  int32 compression_type,
                  int32 filter_type); // 0x2A3600
void png_get_IHDR(png_struct_def* png_ptr, png_info_def* info_ptr,
                  uint32* width, uint32* height, int32* bit_depth,
                  int32* color_type, int32* interlace_type,
                  int32* compression_type,
                  int32* filter_type); // 0x292150
void png_set_PLTE(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_color* palette, int32 num_palette); // 0x2A3CC4
void png_get_PLTE(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_color** palette, int32* num_palette); // 0x29244C
void png_set_tRNS(png_struct_def* png_ptr, png_info_def* info_ptr,
                  uint8* trans_alpha, int32 num_trans,
                  png_color_16* trans_color); // 0x2A4408
void png_get_tRNS(png_struct_def* png_ptr, png_info_def* info_ptr,
                  uint8** trans_alpha, int32* num_trans,
                  png_color_16** trans_color); // 0x292528
uint32 png_get_valid(png_struct_def* png_ptr,
                     png_info_def* info_ptr, uint32 flag); // 0x2915A8
void png_write_info(png_struct_def* png_ptr,
                    png_info_def* info_ptr); // 0x2A5C20
void png_set_packing(png_struct_def* png_ptr); // 0x2A4E94
void png_write_image(png_struct_def* png_ptr,
                     uint8** row_pointers); // 0x2A65CC
void png_write_end(png_struct_def* png_ptr,
                   png_info_def* info_ptr); // 0x2A5F20
void png_read_info(png_struct_def* png_ptr,
                   png_info_def* info_ptr); // 0x294478
void png_read_image(png_struct_def* png_ptr,
                    uint8** row_pointers); // 0x294E3C
void png_read_end(png_struct_def* png_ptr,
                  png_info_def* info_ptr); // 0x294F38
void png_set_strip_16(png_struct_def* png_ptr); // 0x299234
void png_set_expand_gray_1_2_4_to_8(png_struct_def* png_ptr); // 0x29A074
void png_set_filler(png_struct_def* png_ptr, uint32 filler,
                    int32 flags); // 0x2A4F34
void png_set_gray_to_rgb(png_struct_def* png_ptr); // 0x29A114
// TERAMATI: png_error never returns (longjmp; definition
// L18PngRead.cpp, same 0x290434 as libpng declarations).
[[noreturn]] void png_error(png_struct_def* png_ptr,
                            const char* error_message); // 0x290434
}

// Engine memoryFuncs slots (TERAMATI offsets, same pattern as
// RwImage.cpp).
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);
static void* EngineMalloc(uint64 size) {
    return EngineFn<MallocFn>(0x248)(size);
}
static void EngineFree(void* ptr) {
    EngineFn<FreeFn>(0x250)(ptr);
}

// ---- file-local helpers (internal linkage TERAMATI) --------------
static void* PNGMalloc(png_struct_def* /*png_ptr*/,
                       std::size_t size) { // 0x2AD874
    return EngineMalloc(size);
}
static void PNGFree(png_struct_def* /*png_ptr*/,
                    void* ptr) { // 0x2AD88C
    EngineFree(ptr);
}
static void PNGWrite(png_struct_def* png_ptr, uint8* data,
                     std::size_t length) { // 0x2AD8A4
    if (png_ptr->io_ptr)
        RwStreamWrite(static_cast<RwStream*>(png_ptr->io_ptr), data,
                      static_cast<uint32>(length));
    else
        png_error(png_ptr, nullptr);
}
static void PNGFlush(png_struct_def* /*png_ptr*/) { // 0x2AD8C4
}
static void PNGRead(png_struct_def* png_ptr, uint8* data,
                    std::size_t length) { // 0x2ADD5C
    if (png_ptr->io_ptr)
        RwStreamRead(static_cast<RwStream*>(png_ptr->io_ptr), data,
                     static_cast<uint32>(length));
    else
        png_error(png_ptr, nullptr);
}

RwImage* RtPNGImageWrite(RwImage* image, const char* imageName) {
    // Null imageName returns the image unchanged (quirk).
    if (!image || !imageName)
        return image;
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMWRITE, imageName);
    if (!stream)
        return nullptr;
    int32 bit_depth = 0;
    int32 color_type = 0;
    RwRGBA* imagePal = nullptr;
    uint8** rowPointers = nullptr;
    png_info_def* info_ptr = nullptr;
    png_struct_def* png_ptr = png_create_write_struct_2(
        "1.6.34", nullptr, nullptr, nullptr, nullptr, PNGMalloc,
        PNGFree);
    if (!png_ptr) {
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr ||
        setjmp(*png_set_longjmp_fn(png_ptr, longjmp, 0x100))) {
        // info_ptr leaks here (destroy gets a null info
        // pointer), as do palette/trans below (quirk).
        RwStreamClose(stream, nullptr);
        png_destroy_write_struct(&png_ptr, nullptr);
        return nullptr;
    }
    png_set_write_fn(png_ptr, stream, PNGWrite, PNGFlush);
    int32 width = image->width;
    int32 depth = image->depth;
    int32 height = image->height;
    if (depth == 4) {
        bit_depth = 4;
        color_type = 3; // PNG_COLOR_TYPE_PALETTE
        imagePal = image->palette;
    } else if (depth == 8) {
        bit_depth = 8;
        color_type = 3;
        imagePal = image->palette;
    } else if (depth == 32) {
        bit_depth = 8;
        color_type = 6; // PNG_COLOR_TYPE_RGB_ALPHA
        imagePal = nullptr;
    }
    // Other depths keep bit_depth/color_type 0 (quirk).
    png_set_IHDR(png_ptr, info_ptr, static_cast<uint32>(width),
                 static_cast<uint32>(height), bit_depth, color_type,
                 0, 0, 0);
    png_color* palette = nullptr;
    uint8* trans = nullptr;
    if (color_type == 3) {
        int32 count = 1 << depth;
        palette = static_cast<png_color*>(
            EngineMalloc(static_cast<uint64>(count * 3)));
        trans = static_cast<uint8*>(
            EngineMalloc(static_cast<uint64>(count)));
        // No null checks on palette/trans/imagePal (quirk);
        // the depth != 31 guard is the original's (dead here).
        if (depth != 31) {
            for (int32 i = 0; i < count; ++i) {
                palette[i].red = imagePal[i].r;
                palette[i].green = imagePal[i].g;
                palette[i].blue = imagePal[i].b;
                trans[i] = imagePal[i].a;
            }
        }
        png_set_PLTE(png_ptr, info_ptr, palette, count);
        png_set_tRNS(png_ptr, info_ptr, trans, count, nullptr);
    }
    png_write_info(png_ptr, info_ptr);
    png_set_packing(png_ptr);
    uint8* imagePixels = image->cpPixels;
    int32 imageStride = image->stride;
    rowPointers = static_cast<uint8**>(EngineMalloc(
        static_cast<uint64>(static_cast<int64>(height) << 3)));
    if (!rowPointers) {
        // palette/trans/info_ptr leak on this path (quirk).
        png_destroy_write_struct(&png_ptr, nullptr);
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    for (int32 i = 0; i < height; ++i)
        rowPointers[i] = imagePixels +
                         static_cast<uint32>(i * imageStride);
    png_write_image(png_ptr, rowPointers);
    png_write_end(png_ptr, info_ptr);
    if (palette) {
        EngineFree(palette);
        EngineFree(trans);
    }
    EngineFree(rowPointers);
    png_destroy_write_struct(&png_ptr, &info_ptr);
    RwStreamClose(stream, nullptr);
    return image;
}

RwImage* RtPNGImageRead(const char* imageName) {
    if (!imageName) {
        RwError error;
        error.pluginID = 0;
        error.errorCode =
            _rwerror(static_cast<int32>(0x80000016));
        RwErrorSet(&error);
        return nullptr;
    }
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMREAD, imageName);
    if (!stream)
        return nullptr;
    // volatile: assigned after setjmp, read on the longjmp
    // path (the original keeps it in a stack slot).
    uint8* volatile* rowPointers = nullptr;
    png_info_def* info_ptr = nullptr;
    png_struct_def* png_ptr = png_create_read_struct_2(
        "1.6.34", nullptr, nullptr, nullptr, nullptr, PNGMalloc,
        PNGFree);
    if (!png_ptr) {
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) {
        RwStreamClose(stream, nullptr);
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);
        return nullptr;
    }
    if (setjmp(*png_set_longjmp_fn(png_ptr, longjmp, 0x100))) {
        // The image (if already created) leaks here (quirk).
        if (rowPointers) {
            EngineFree(const_cast<uint8**>(rowPointers));
            rowPointers = nullptr;
        }
        RwStreamClose(stream, nullptr);
        png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
        png_ptr = nullptr;
        info_ptr = nullptr;
        return nullptr;
    }
    png_set_read_fn(png_ptr, stream, PNGRead);
    png_read_info(png_ptr, info_ptr);
    int32 width = 0;
    int32 height = 0;
    int32 bit_depth = 0;
    int32 color_type = 0;
    int32 interlace_type = 0;
    png_get_IHDR(png_ptr, info_ptr,
                 reinterpret_cast<uint32*>(&width),
                 reinterpret_cast<uint32*>(&height), &bit_depth,
                 &color_type, &interlace_type, nullptr, nullptr);
    png_set_strip_16(png_ptr);
    int32 depth = 0;
    switch (color_type) {
    case 0: // PNG_COLOR_TYPE_GRAY
        depth = 8;
        if (bit_depth <= 7)
            png_set_expand_gray_1_2_4_to_8(png_ptr);
        break;
    case 2: // PNG_COLOR_TYPE_RGB
        depth = 32;
        png_set_filler(png_ptr, 0xFF, 1); // PNG_FILLER_AFTER
        break;
    case 3: // PNG_COLOR_TYPE_PALETTE
        depth = 8;
        if (bit_depth <= 7) {
            png_set_packing(png_ptr);
            depth = 4;
        }
        break;
    case 4: // PNG_COLOR_TYPE_GRAY_ALPHA
        depth = 32;
        png_set_gray_to_rgb(png_ptr);
        break;
    case 6: // PNG_COLOR_TYPE_RGB_ALPHA
        depth = 32;
        break;
    default:
        break; // depth stays 0 (quirk)
    }
    RwImage* image = RwImageCreate(width, height, depth);
    if (!image) {
        // png_ptr/info_ptr leak on this path (quirk).
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    if (!RwImageAllocatePixels(image)) {
        RwImageDestroy(image);
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    uint8* imagePixels = image->cpPixels;
    RwRGBA* imagePallette = image->palette;
    int32 imageStride = image->stride;
    rowPointers = static_cast<uint8**>(EngineMalloc(
        static_cast<uint64>(static_cast<int64>(height) << 3)));
    if (!rowPointers) {
        RwImageFreePixels(image);
        RwImageDestroy(image);
        RwStreamClose(stream, nullptr);
        return nullptr;
    }
    for (int32 i = 0; i < height; ++i)
        rowPointers[i] = imagePixels +
                         static_cast<uint32>(i * imageStride);
    if ((depth == 4 || depth == 8) && imagePallette) {
        if (depth != 31) { // dead guard, as in the original
            for (int32 i = 0; i < (1 << depth); ++i) {
                imagePallette[i].r = 0;
                imagePallette[i].g = 0;
                imagePallette[i].b = 0;
                imagePallette[i].a = 0xFF;
            }
        }
        if (png_get_valid(png_ptr, info_ptr, 0x08)) { // PNG_INFO_PLTE
            png_color* palette = nullptr;
            int32 num_palette = 0;
            png_get_PLTE(png_ptr, info_ptr, &palette, &num_palette);
            for (int32 i = 0; i < num_palette; ++i) {
                imagePallette[i].r = palette[i].red;
                imagePallette[i].g = palette[i].green;
                imagePallette[i].b = palette[i].blue;
            }
        }
        if (png_get_valid(png_ptr, info_ptr, 0x10)) { // PNG_INFO_tRNS
            uint8* trans = nullptr;
            int32 num_trans = 0;
            png_color_16* trans_values = nullptr;
            png_get_tRNS(png_ptr, info_ptr, &trans, &num_trans,
                         &trans_values);
            for (int32 i = 0; i < num_trans; ++i)
                imagePallette[i].a = trans[i];
        }
    }
    png_read_image(png_ptr, const_cast<uint8**>(rowPointers));
    png_read_end(png_ptr, info_ptr);
    png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
    png_ptr = nullptr;
    info_ptr = nullptr;
    EngineFree(const_cast<uint8**>(rowPointers));
    rowPointers = nullptr;
    RwStreamClose(stream, nullptr);
    return image;
}
