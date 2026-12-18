#pragma once
// L16_libpng: pngwrite.c, 40 functions. Status: reversed (host tests only,
// not verified on device).
// Source of truth: libGTASA.so arm64 SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// TERAMATI: DWARF path says lpng1012/pngwrite.c but the embedded version
// string passed by png_image_write_init is "1.6.34" and png_image_* /
// eXIf / sCAL_s exist, so this is libpng 1.6.34 logic in an old directory.
// Offsets below are TERAMATI from disassembly; field names that could not
// be read from DWARF children are INFERENSI from 1.6.34 semantics matching
// those offsets. png_struct_def size 0x520 and png_info_def size 0x168
// are TERAMATI from DWARF byte_size.
// shortcut: png_sRGB_base/delta and all chunk writers are externals from
// other chunks, upgrade when those chunks land and the tables are defined
// in-tree (the conversion formula itself is implemented here).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>

#include "../../core/Types.h"

struct png_struct_def;
struct png_info_def;
using png_structp = png_struct_def*;
using png_infop = png_info_def*;
using png_const_charp = const char*;
using png_bytep = uint8*;
using png_const_bytep = const uint8*;
using png_voidp = void*;
using png_rw_ptr = void (*)(png_structp, png_bytep, std::size_t);
using png_flush_ptr = void (*)(png_structp);
using png_write_status_ptr = void (*)(png_structp, uint32, int);
using png_user_transform_ptr = void (*)(png_structp, void*, png_bytep);
using png_error_ptr = void (*)(png_structp, png_const_charp);

// png_row_info as built on the stack in png_write_row (TERAMATI offsets).
struct png_row_info {
    uint32 width;       // 0x00, from png_struct+0x23c
    uint32 pad_04;
    std::size_t rowbytes; // 0x08
    uint8 color_type;   // 0x10, png_struct+0x29f
    uint8 bit_depth;    // 0x11, png_struct+0x2a1
    uint8 channels;     // 0x12, png_struct+0x2a4
    uint8 pixel_depth;  // 0x13, bit_depth*channels
};
VALIDATE_SIZE(png_row_info, 0x18);
VALIDATE_OFFSET(png_row_info, rowbytes, 0x08);
VALIDATE_OFFSET(png_row_info, color_type, 0x10);

struct png_time {
    uint16 year;
    uint8 month, day, hour, minute, second;
};
VALIDATE_SIZE(png_time, 0x08);

struct png_color_16 {
    uint8 index;
    uint16 red, green, blue, gray;
};

// Entry sizes TERAMATI from loop strides: text 0x38, unknown/sPLT 0x20.
struct png_text {
    int32 compression;      // 0x00
    uint32 pad_04;
    png_const_charp key;    // 0x08
    png_const_charp text;   // 0x10
    std::size_t text_length;  // 0x18
    std::size_t itxt_length;  // 0x20
    png_const_charp lang;     // 0x28
    png_const_charp lang_key; // 0x30
};
VALIDATE_SIZE(png_text, 0x38);

struct png_unknown_chunk {
    uint8 name[4];        // 0x00
    uint32 pad_04;
    png_bytep data;       // 0x08
    std::size_t size;     // 0x10
    uint8 location;       // 0x18
    uint8 pad_19[7];
};
VALIDATE_SIZE(png_unknown_chunk, 0x20);
VALIDATE_OFFSET(png_unknown_chunk, location, 0x18);

struct png_info_def {
    uint32 width;         // 0x00
    uint32 height;        // 0x04
    uint32 valid;         // 0x08
    uint32 pad_0c;
    std::size_t rowbytes; // 0x10
    png_voidp palette;    // 0x18
    uint16 num_palette;   // 0x20
    uint16 num_trans;     // 0x22
    uint8 bit_depth;      // 0x24
    uint8 color_type;     // 0x25
    uint8 compression_type; // 0x26
    uint8 filter_type;    // 0x27
    uint8 interlace_type; // 0x28
    uint8 pad_29[0x34 - 0x29];
    int32 gamma_fixed;    // 0x34 (INFERENSI name)
    uint8 chrm[0x7c - 0x38]; // 0x38 cHRM fixed-point block
    uint16 field_7c;      // 0x7c sRGB rendering intent arg (INFERENSI)
    uint16 field_7e;      // 0x7e color-space flags (INFERENSI)
    png_const_charp icc_name;    // 0x80
    png_const_bytep icc_profile; // 0x88
    uint32 pad_90;
    int32 num_text;       // 0x94
    uint32 pad_98;
    png_text* text;       // 0xa0 (0x98..0x9f unused here)
    png_time mod_time;    // 0xa8
    uint8 sig_bit[8];     // 0xb0 (only first bytes used)
    png_bytep trans_alpha; // 0xb8
    uint8 trans_color[10];    // 0xc0 png_color_16 (10 bytes, unaligned next)
    uint8 background[10];     // 0xca png_color_16
    int32 x_offset;       // 0xd4
    int32 y_offset;       // 0xd8
    uint8 offset_unit;    // 0xdc
    uint8 pad_dd[3];
    uint32 x_pixels_per_unit; // 0xe0
    uint32 y_pixels_per_unit; // 0xe4
    uint8 pixel_unit;     // 0xe8
    uint8 pad_e9[3];
    uint32 num_exif;      // 0xec (INFERENSI name)
    png_bytep exif;       // 0xf0
    uint64 pad_f8;
    uint16* hist;         // 0x100
    png_const_charp pcal_purpose; // 0x108
    int32 pcal_x0;        // 0x110
    int32 pcal_x1;        // 0x114
    png_const_charp* pcal_params; // 0x118
    png_const_charp pcal_units;   // 0x120
    uint8 pcal_type;      // 0x128
    uint8 pcal_nparams;   // 0x129
    uint8 pad_12a[6];
    png_unknown_chunk* unknown_chunks; // 0x130
    int32 num_unknown_chunks;          // 0x138
    uint32 pad_13c;
    png_voidp splt_palettes; // 0x140
    int32 num_splt;          // 0x148
    uint8 scal_unit;         // 0x14c
    uint8 pad_14d[3];
    png_const_charp scal_width;  // 0x150
    png_const_charp scal_height; // 0x158
    png_bytep* row_pointers;     // 0x160
};
VALIDATE_SIZE(png_info_def, 0x168);
VALIDATE_OFFSET(png_info_def, valid, 0x08);
VALIDATE_OFFSET(png_info_def, palette, 0x18);
VALIDATE_OFFSET(png_info_def, bit_depth, 0x24);
VALIDATE_OFFSET(png_info_def, gamma_fixed, 0x34);
VALIDATE_OFFSET(png_info_def, field_7e, 0x7e);
VALIDATE_OFFSET(png_info_def, num_text, 0x94);
VALIDATE_OFFSET(png_info_def, text, 0xa0);
VALIDATE_OFFSET(png_info_def, trans_alpha, 0xb8);
VALIDATE_OFFSET(png_info_def, background, 0xca);
VALIDATE_OFFSET(png_info_def, unknown_chunks, 0x130);
VALIDATE_OFFSET(png_info_def, row_pointers, 0x160);

struct png_struct_def {
    uint8 pad_000[0x140];
    png_voidp io_ptr;                 // 0x140
    uint64 pad_148;
    png_user_transform_ptr user_transform_fn; // 0x150
    uint8 pad_158[0x164 - 0x158];
    uint32 mode;                      // 0x164
    uint32 flags;                     // 0x168
    uint32 transformations;           // 0x16c
    uint8 pad_170[8];
    uint8 zstream[0x1e8 - 0x178];     // 0x178 deflate stream (opaque)
    png_voidp buffer_list;            // 0x1e8
    uint32 zbuffer_size;              // 0x1f0
    int32 compression_level;          // 0x1f4
    int32 compression_method;         // 0x1f8
    int32 compression_window_bits;    // 0x1fc
    int32 compression_mem_level;      // 0x200
    int32 compression_strategy;       // 0x204
    int32 text_compression_level;     // 0x208
    int32 text_compression_method;    // 0x20c
    int32 text_compression_window_bits; // 0x210
    int32 text_compression_mem_level;   // 0x214
    int32 text_compression_strategy;    // 0x218
    uint8 pad_21c[0x230 - 0x21c];
    uint32 width;                     // 0x230
    uint32 height;                    // 0x234
    uint32 num_rows;                  // 0x238 (INFERENSI name)
    uint32 usr_width;                 // 0x23c
    uint8 pad_240[0x24c - 0x240];
    uint32 row_number;                // 0x24c
    uint8 pad_250[8];
    png_bytep prev_row;               // 0x258
    png_bytep row_buf;                // 0x260
    png_bytep filtered_row;           // 0x268 (INFERENSI name)
    png_bytep filtered_row2;          // 0x270 (INFERENSI name)
    uint8 pad_278[0x290 - 0x278];
    uint16 num_palette;               // 0x290
    uint16 pad_292;
    int32 palette_index_max;          // 0x294 (INFERENSI name)
    uint8 pad_298[4];
    uint8 interlace_type;             // 0x29c
    uint8 pass;                       // 0x29d
    uint8 do_filter;                  // 0x29e
    uint8 color_type;                 // 0x29f
    uint8 compression_type;           // 0x2a0 (INFERENSI)
    uint8 bit_depth;                  // 0x2a1
    uint8 pixel_depth;                // 0x2a2 (INFERENSI)
    uint8 pad_2a3;
    uint8 channels;                   // 0x2a4
    uint8 pad_2a5[2];
    uint8 usr_pixel_depth;            // 0x2a7 (INFERENSI)
    uint8 pad_2a8[0x2d0 - 0x2a8];
    int32 flush_rows;                 // 0x2d0
    int32 field_2d4;                  // 0x2d4 cleared by png_write_flush
    uint8 pad_2d8[0x340 - 0x2d8];
    png_write_status_ptr write_status_fn; // 0x340
    uint8 pad_348[0x3f8 - 0x348];
    int32 unknown_chunk_handling;     // 0x3f8 (INFERENSI name)
    uint32 pad_3fc;
    png_voidp field_400;              // 0x400 freed by destroy
    uint8 pad_408[8];
    uint32 mng_features;              // 0x410
    uint8 filter_type;                // 0x414
    uint8 pad_415[0x520 - 0x415];
};
VALIDATE_SIZE(png_struct_def, 0x520);
VALIDATE_OFFSET(png_struct_def, io_ptr, 0x140);
VALIDATE_OFFSET(png_struct_def, mode, 0x164);
VALIDATE_OFFSET(png_struct_def, transformations, 0x16c);
VALIDATE_OFFSET(png_struct_def, zstream, 0x178);
VALIDATE_OFFSET(png_struct_def, compression_level, 0x1f4);
VALIDATE_OFFSET(png_struct_def, text_compression_strategy, 0x218);
VALIDATE_OFFSET(png_struct_def, width, 0x230);
VALIDATE_OFFSET(png_struct_def, row_number, 0x24c);
VALIDATE_OFFSET(png_struct_def, row_buf, 0x260);
VALIDATE_OFFSET(png_struct_def, do_filter, 0x29e);
VALIDATE_OFFSET(png_struct_def, flush_rows, 0x2d0);
VALIDATE_OFFSET(png_struct_def, write_status_fn, 0x340);
VALIDATE_OFFSET(png_struct_def, mng_features, 0x410);

// png_image simplified API. Size 0x68 INFERENSI (upstream layout);
// offsets used here are TERAMATI.
struct png_image_control {
    png_structp png_ptr; // 0x00
    png_infop info_ptr;  // 0x08
    uint8 pad_10[0x28 - 0x10];
    uint8 for_write;     // 0x28, set to 1 by png_image_write_init
    uint8 pad_29[7];
};
VALIDATE_SIZE(png_image_control, 0x30);

struct png_image {
    png_image_control* opaque; // 0x00
    uint32 version;            // 0x08, must be 1
    uint32 width;              // 0x0c
    uint32 height;             // 0x10
    uint32 format;             // 0x14
    uint32 flags;              // 0x18
    uint32 colormap_entries;   // 0x1c
    uint32 warning_or_error;   // 0x20 (INFERENSI)
    char message[64];          // 0x24 (INFERENSI)
};
VALIDATE_OFFSET(png_image, format, 0x14);
VALIDATE_OFFSET(png_image, colormap_entries, 0x1c);

// Internal control block built by png_image_write_to_* (size 0x58 TERAMATI
// from the stack frame / memset length in png_image_write_to_stdio).
struct png_image_write_control {
    png_image* image;          // 0x00
    png_const_bytep buffer;    // 0x08
    int32 row_stride;          // 0x10
    uint32 pad_14;
    png_const_bytep colormap;  // 0x18
    int32 convert_to_8bit;     // 0x20
    uint32 pad_24;
    png_const_bytep first_row; // 0x28
    int64 row_step;            // 0x30
    png_bytep row_buf;         // 0x38
    png_bytep memory;          // 0x40
    std::size_t memory_bytes;  // 0x48
    std::size_t output_bytes;  // 0x50
};
VALIDATE_SIZE(png_image_write_control, 0x58);
VALIDATE_OFFSET(png_image_write_control, first_row, 0x28);
VALIDATE_OFFSET(png_image_write_control, memory, 0x40);

// ---- externals (other chunks / libc / zlib); stubbed in the test only ----
extern "C" {
void png_write_sig(png_structp);
void png_warning(png_structp, png_const_charp);
void png_app_warning(png_structp, png_const_charp);
void png_app_error(png_structp, png_const_charp);
void png_benign_error(png_structp, png_const_charp);
[[noreturn]] void png_error(png_structp, png_const_charp);
int png_image_error(png_image*, png_const_charp);
void png_write_IHDR(png_structp, uint32, uint32, int, int, int, int, int);
void png_write_gAMA_fixed(png_structp, int32);
void png_write_sRGB(png_structp, int);
void png_write_iCCP(png_structp, png_const_charp, png_const_bytep);
void png_write_sBIT(png_structp, png_const_bytep, int);
void png_write_cHRM_fixed(png_structp, const uint8*);
int png_handle_as_unknown(png_structp, png_unknown_chunk*);
void png_write_chunk(png_structp, png_unknown_chunk*, png_const_bytep,
                     std::size_t);
void png_write_PLTE(png_structp, png_voidp, uint32);
void png_write_tRNS(png_structp, png_bytep, uint32, png_color_16*, int);
void png_write_bKGD(png_structp, png_color_16*, int);
void png_write_eXIf(png_structp, png_bytep, uint32);
void png_write_hIST(png_structp, uint16*, uint32);
void png_write_oFFs(png_structp, int32, int32, int);
void png_write_pCAL(png_structp, png_const_charp, int32, int32, int, int,
                    png_const_charp*, png_const_charp);
void png_write_sCAL_s(png_structp, int, png_const_charp, png_const_charp);
void png_write_pHYs(png_structp, uint32, uint32, int);
void png_write_tIME(png_structp, png_time*);
void png_write_sPLT(png_structp, png_voidp);
void png_write_iTXt(png_structp, int, png_const_charp, png_const_charp,
                    png_const_charp, png_const_charp);
void png_write_zTXt(png_structp, png_const_charp, png_const_charp, int);
void png_write_tEXt(png_structp, png_const_charp, png_const_charp, int);
void png_write_IEND(png_structp);
png_structp png_create_png_struct(png_const_charp, png_voidp, png_error_ptr,
                                  png_error_ptr, png_voidp, png_voidp,
                                  png_voidp);
void png_set_write_fn(png_structp, png_voidp, png_rw_ptr, png_flush_ptr);
void png_write_start_row(png_structp);
void png_do_write_interlace(png_row_info*, png_bytep);
void png_do_write_transformations(png_structp, png_row_info*);
void png_do_check_palette_indexes(png_structp, png_row_info*);
void png_write_find_filter(png_structp, png_row_info*);
void png_write_finish_row(png_structp);
void png_compress_IDAT(png_structp, png_const_bytep, std::size_t, int);
void png_flush(png_structp);
void png_destroy_info_struct(png_structp, png_infop*);
int deflateEnd(void*);
void png_free_buffer_list(png_structp, png_voidp*);
void png_free(png_structp, png_voidp);
void png_destroy_png_struct(png_structp); // struct*, not ** (r19: &local corrupted stack)
png_voidp png_malloc(png_structp, std::size_t);
png_voidp png_malloc_warn(png_structp, std::size_t);
void png_set_invert_mono(png_structp);
void png_set_shift(png_structp, const uint8*);
void png_set_packing(png_structp);
void png_set_swap_alpha(png_structp);
void png_set_filler(png_structp, uint32, int);
void png_set_bgr(png_structp);
void png_set_swap(png_structp);
void png_set_packswap(png_structp);
void png_set_invert_alpha(png_structp);
int png_set_interlace_handling(png_structp);
int png_safe_execute(png_image*, int (*)(png_voidp), png_voidp);
void png_image_free(png_image*);
png_infop png_create_info_struct(png_structp);
void png_set_benign_errors(png_structp, int);
void png_set_IHDR(png_structp, png_infop, uint32, uint32, int, int, int, int,
                  int);
void png_set_gAMA_fixed(png_structp, png_infop, int32);
void png_set_cHRM_fixed(png_structp, png_infop, int32, int32, int32, int32,
                        int32, int32, int32, int32);
void png_set_PLTE(png_structp, png_infop, png_voidp, int);
void png_set_tRNS(png_structp, png_infop, png_bytep, int, png_color_16*);
void png_set_sRGB(png_structp, png_infop, int);
std::size_t png_get_rowbytes(png_structp, png_infop);
void png_safe_error(png_structp, png_const_charp);
void png_safe_warning(png_structp, png_const_charp);
extern const uint16 png_sRGB_base[512];
extern const uint8 png_sRGB_delta[512];
} // extern "C"

// ---- the 40 assigned functions (mangled names are the plain C names) ----
extern "C" {
void png_write_info_before_PLTE(png_structp, png_infop);   // 0x2A5A10
void write_unknown_chunks(png_structp, png_infop, int);    // 0x2A5B60
void png_write_info(png_structp, png_infop);               // 0x2A5C20
void png_write_end(png_structp, png_infop);                // 0x2A5F20
void png_convert_from_struct_tm(png_time*, const std::tm*); // 0x2A60B0
void png_convert_from_time_t(png_time*, std::time_t);      // 0x2A60EC
png_structp png_create_write_struct(png_const_charp, png_voidp,
                                    png_error_ptr, png_error_ptr); // 0x2A614C
png_structp png_create_write_struct_2(png_const_charp, png_voidp,
                                      png_error_ptr, png_error_ptr,
                                      png_voidp, png_voidp,
                                      png_voidp);          // 0x2A61C4
void png_write_rows(png_structp, png_bytep*, uint32);      // 0x2A6230
void png_write_row(png_structp, png_const_bytep);          // 0x2A6278
void png_write_image(png_structp, png_bytep*);             // 0x2A65CC
void png_set_flush(png_structp, int);                      // 0x2A664C
void png_write_flush(png_structp);                         // 0x2A665C
void png_destroy_write_struct(png_structp*, png_infop*);   // 0x2A66B4
void png_set_filter(png_structp, int, int);                // 0x2A6768
void png_set_filter_heuristics(png_structp, int, int, const double*,
                               const double*);             // 0x2A6910
void png_set_filter_heuristics_fixed(png_structp, int, int, const int32*,
                                     const int32*);        // 0x2A6914
void png_set_compression_level(png_structp, int);          // 0x2A6918
void png_set_compression_mem_level(png_structp, int);      // 0x2A6924
void png_set_compression_strategy(png_structp, int);       // 0x2A6930
void png_set_compression_window_bits(png_structp, int);    // 0x2A6948
void png_set_compression_method(png_structp, int);         // 0x2A69A8
void png_set_text_compression_level(png_structp, int);     // 0x2A69E8
void png_set_text_compression_mem_level(png_structp, int); // 0x2A69F4
void png_set_text_compression_strategy(png_structp, int);  // 0x2A6A00
void png_set_text_compression_window_bits(png_structp, int); // 0x2A6A0C
void png_set_text_compression_method(png_structp, int);    // 0x2A6A6C
void png_set_write_status_fn(png_structp, png_write_status_ptr); // 0x2A6AAC
void png_set_write_user_transform_fn(png_structp,
                                     png_user_transform_ptr); // 0x2A6AB8
void png_write_png(png_structp, png_infop, int, png_voidp);   // 0x2A6AD0
int png_image_write_to_memory(png_image*, void*, std::size_t*, int,
                              const void*, int32, const void*); // 0x2A6C7C
int png_image_write_init(png_image*);                      // 0x2A6DA8
int png_image_write_memory(png_voidp);                     // 0x2A6EC8
int png_image_write_to_stdio(png_image*, std::FILE*, int, const void*,
                             int32, const void*);          // 0x2A6F0C
int png_image_write_main(png_voidp);                       // 0x2A7000
int png_image_write_to_file(png_image*, const char*, int, const void*,
                            int32, const void*);           // 0x2A791C
void image_memory_write(png_structp, png_bytep, std::size_t); // 0x2A7A64
void image_memory_flush(png_structp);                      // 0x2A7AC0
int png_write_image_16bit(png_voidp);                      // 0x2A7AC4
int png_write_image_8bit(png_voidp);                       // 0x2A7C38
} // extern "C"
