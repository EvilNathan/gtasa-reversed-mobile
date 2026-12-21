// L18_libpng: pngread.c + pngerror.c (libpng 1.6.34, TERAMATI dari
// string "1.6.34" di png_image_read_init) reversed dari libGTASA.so
// arm64 SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Status: reversed (belum verified di perangkat).
// Layout struct dari DWARF (png_struct_def 0x520, png_info_def 0x168,
// png_control 0x30) dan akses offset disassembly (png_image 0x68,
// png_image_display 0x50). Hanya field yang dipakai chunk ini yang
// diberi nama; sisanya padding eksplisit agar offset persis.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

using png_byte = std::uint8_t;
using png_uint_16 = std::uint16_t;
using png_uint_32 = std::uint32_t;
using png_int_32 = std::int32_t;
using png_fixed_point = std::int32_t;
using png_size_t = std::size_t;

struct png_struct_def;
struct png_info_def;
struct png_image_def;
struct png_control;
struct png_image_display;

using png_structp = png_struct_def*;
using png_const_structp = const png_struct_def*;
using png_infop = png_info_def*;
using png_const_infop = const png_info_def*;
using png_imagep = png_image_def*;
using png_bytep = png_byte*;
using png_const_bytep = const png_byte*;
using png_charp = char*;
using png_const_charp = const char*;
using png_voidp = void*;
using png_const_voidp = const void*;

using png_error_ptr = void (*)(png_structp, png_const_charp);
using png_rw_ptr = void (*)(png_structp, png_bytep, png_size_t);
using png_longjmp_ptr = void (*)(void*, int);
using png_read_status_ptr = void (*)(png_structp, png_uint_32, int);
using png_malloc_ptr = png_voidp (*)(png_structp, png_size_t);
using png_free_ptr = void (*)(png_structp, png_voidp);

struct png_color {
    png_byte red, green, blue;
};
using png_colorp = png_color*;
using png_const_colorp = const png_color*;

struct png_color_16 {
    png_byte index;
    png_byte pad_;
    png_uint_16 red, green, blue, gray;
};
using png_color_16p = png_color_16*;

struct png_color_8 {
    png_byte red, green, blue, gray, alpha;
};
using png_const_color_16p = const png_color_16*;
using png_const_color_8p = const png_color_8*;

// png_colorspace (DWARF): gamma +0, end_points_xy +4 (0x20),
// end_points_XYZ +0x24 (0x24), rendering_intent +0x48, flags +0x4a.
struct png_colorspace {
    png_fixed_point gamma;          // +0x00
    char end_points_[0x44];         // +0x04
    png_uint_16 rendering_intent;   // +0x48
    png_uint_16 flags;              // +0x4a
};
static_assert(sizeof(png_colorspace) == 0x4c, "png_colorspace size");
static_assert(offsetof(png_colorspace, flags) == 0x4a, "flags offset");

// png_struct_def, size 0x520 (DWARF). Offset TERAMATI/DWARF.
struct png_struct_def {
    char jmp_buf_local[0x100];              // +0x000
    png_longjmp_ptr longjmp_fn;             // +0x100
    void* jmp_buf_ptr;                      // +0x108
    png_size_t jmp_buf_size;                // +0x110
    png_error_ptr error_fn;                 // +0x118
    png_error_ptr warning_fn;               // +0x120
    png_voidp error_ptr;                    // +0x128
    png_rw_ptr write_data_fn;               // +0x130
    png_rw_ptr read_data_fn;                // +0x138
    png_voidp io_ptr;                       // +0x140
    char pad_148_[0x1c];                    // +0x148
    png_uint_32 mode;                       // +0x164
    png_uint_32 flags;                      // +0x168
    png_uint_32 transformations;            // +0x16c
    char pad_170_[0xc0];                    // +0x170 (zowner/zstream/...)
    png_uint_32 width;                      // +0x230
    png_uint_32 height;                     // +0x234
    png_uint_32 num_rows;                   // +0x238
    png_uint_32 usr_width;                  // +0x23c
    png_size_t rowbytes;                    // +0x240
    png_uint_32 iwidth;                     // +0x248
    png_uint_32 row_number;                 // +0x24c
    png_uint_32 chunk_name;                 // +0x250
    char pad_254_[4];
    png_bytep prev_row;                     // +0x258
    png_bytep row_buf;                      // +0x260
    char pad_268_[0x18];                    // +0x268
    png_uint_32 idat_size;                  // +0x280
    png_uint_32 crc;                        // +0x284
    png_colorp palette;                     // +0x288
    png_uint_16 num_palette;                // +0x290
    char pad_292_[2];
    png_int_32 num_palette_max;             // +0x294
    png_uint_16 num_trans;                  // +0x298
    png_byte compression;                   // +0x29a
    png_byte filter;                        // +0x29b
    png_byte interlaced;                    // +0x29c
    png_byte pass;                          // +0x29d
    png_byte do_filter;                     // +0x29e
    png_byte color_type;                    // +0x29f
    png_byte bit_depth;                     // +0x2a0
    png_byte usr_bit_depth;                 // +0x2a1
    png_byte pixel_depth;                   // +0x2a2
    png_byte channels;                      // +0x2a3
    png_byte usr_channels;                  // +0x2a4
    png_byte sig_bytes;                     // +0x2a5
    png_byte maximum_pixel_depth;           // +0x2a6
    png_byte transformed_pixel_depth;       // +0x2a7
    char pad_2a8_[0x34];                    // +0x2a8
    png_fixed_point screen_gamma;           // +0x2dc
    char pad_2e0_[0x40];                    // +0x2e0
    png_bytep trans_alpha;                  // +0x320
    png_color_16 trans_color;               // +0x328
    char pad_332_[6];
    png_read_status_ptr read_row_fn;        // +0x338
    char pad_340_[0x28];                    // +0x340
    png_bytep save_buffer;                  // +0x368
    char pad_370_[0x74];                    // +0x370
    png_uint_32 free_me;                    // +0x3e4
    char pad_3e8_[0x28];                    // +0x3e8
    png_uint_32 mng_features_permitted;     // +0x410
    png_byte filter_type;                   // +0x414
    char pad_415_[3];
    png_voidp mem_ptr;                      // +0x418
    png_malloc_ptr malloc_fn;               // +0x420
    png_free_ptr free_fn;                   // +0x428
    png_bytep big_row_buf;                  // +0x430
    char pad_438_[0x38];                    // +0x438
    png_bytep unknown_chunk_data;           // +0x470 (unknown_chunk.data)
    char pad_478_[0x18];                    // +0x478
    png_bytep read_buffer;                  // +0x490
    png_size_t read_buffer_size;            // +0x498
    std::uint32_t IDAT_read_size;           // +0x4a0
    png_uint_32 io_state;                   // +0x4a4
    png_bytep big_prev_row;                 // +0x4a8
    char pad_4b0_[0x20];                    // +0x4b0 read_filter[4]
    png_colorspace colorspace;              // +0x4d0
    char pad_51c_[4];
};
static_assert(sizeof(png_struct_def) == 0x520, "png_struct_def size");
static_assert(offsetof(png_struct_def, mode) == 0x164, "mode");
static_assert(offsetof(png_struct_def, chunk_name) == 0x250, "chunk_name");
static_assert(offsetof(png_struct_def, color_type) == 0x29f, "color_type");
static_assert(offsetof(png_struct_def, colorspace) == 0x4d0, "colorspace");

// png_info_def, size 0x168 (DWARF).
struct png_info_def {
    png_uint_32 width;                      // +0x00
    png_uint_32 height;                     // +0x04
    png_uint_32 valid;                      // +0x08
    char pad_0c_[4];
    png_size_t rowbytes;                    // +0x10
    png_colorp palette;                     // +0x18
    png_uint_16 num_palette;                // +0x20
    png_uint_16 num_trans;                  // +0x22
    png_byte bit_depth;                     // +0x24
    png_byte color_type;                    // +0x25
    png_byte compression_type;              // +0x26
    png_byte filter_type;                   // +0x27
    png_byte interlace_type;                // +0x28
    png_byte channels;                      // +0x29
    png_byte pixel_depth;                   // +0x2a
    png_byte spare_byte;                    // +0x2b
    png_byte signature[8];                  // +0x2c
    png_colorspace colorspace;              // +0x34
    char pad_80_[0x30];                     // +0x80
    png_color_8 sig_bit;                    // +0xb0
    char pad_b5_[3];
    png_bytep trans_alpha;                  // +0xb8
    png_color_16 trans_color;               // +0xc0
    png_color_16 background;                // +0xca
    char pad_d4_[0x58];                     // +0xd4
    png_uint_32 free_me;                    // +0x12c
    char pad_130_[0x30];                    // +0x130
    png_byte** row_pointers;                // +0x160
};
static_assert(sizeof(png_info_def) == 0x168, "png_info_def size");
static_assert(offsetof(png_info_def, row_pointers) == 0x160, "row_pointers");

// png_control, size 0x30 (DWARF pngpriv.h).
struct png_control {
    png_structp png_ptr;                    // +0x00
    png_infop info_ptr;                     // +0x08
    png_voidp error_buf;                    // +0x10
    png_const_bytep memory;                 // +0x18
    png_size_t size;                        // +0x20
    unsigned int for_write : 1;             // +0x28 bit0
    unsigned int owned_file : 1;            // +0x28 bit1
    unsigned int pad_bits_ : 30;
    char pad_2c_[4];
};
static_assert(sizeof(png_control) == 0x30, "png_control size");

// png_image: layout TERAMATI dari akses (opaque +0, version +8,
// size 0x68 dari memset di png_image_read_init). Beda dari png.h
// publik upstream (version dulu) -- INFERENSI: definisi lokal
// menaruh opaque pertama; offset mengikuti binary.
struct png_image_def {
    png_control* opaque;                    // +0x00
    png_uint_32 version;                    // +0x08
    png_uint_32 width;                      // +0x0c
    png_uint_32 height;                     // +0x10
    png_uint_32 format;                     // +0x14
    png_uint_32 flags;                      // +0x18
    png_uint_32 colormap_entries;           // +0x1c
    png_uint_32 warning_or_error;           // +0x20
    char message[64];                       // +0x24
};
static_assert(sizeof(png_image_def) == 0x68, "png_image size");
static_assert(offsetof(png_image_def, message) == 0x24, "message");

// png_image_display (internal, size 0x50 dari memset finish_read).
struct png_image_display {
    png_imagep image;                       // +0x00
    png_voidp buffer;                       // +0x08
    png_int_32 row_stride;                  // +0x10
    char pad_14_[4];
    png_voidp colormap;                     // +0x18
    png_const_colorp background;            // +0x20
    png_bytep row_buf;                      // +0x28
    png_bytep first_row;                    // +0x30
    std::int64_t row_step;                  // +0x38
    png_int_32 encoding;                    // +0x40
    png_fixed_point gamma;                  // +0x44
    png_int_32 processing;                  // +0x48
    char pad_4c_[4];
};
static_assert(sizeof(png_image_display) == 0x50, "display size");

// png_row_info (stack di png_read_row): width +0, rowbytes +8,
// color_type +0x10, bit_depth +0x11, channels +0x12, pixel_depth +0x13.
struct png_row_info {
    png_uint_32 width;
    char pad_04_[4];
    png_size_t rowbytes;
    png_byte color_type;
    png_byte bit_depth;
    png_byte channels;
    png_byte pixel_depth;
    char pad_14_[4];
};

// ---- callee eksternal (chunk lain), alamat TERAMATI dari PLT ----
extern "C" {
png_structp png_create_png_struct(png_const_charp, png_voidp, png_error_ptr,
                                  png_error_ptr, png_voidp, png_malloc_ptr,
                                  png_free_ptr);        // 0x28b9c8
void png_destroy_png_struct(png_structp);               // 0x292670
png_infop png_create_info_struct(png_const_structp);    // 0x28bb34
void png_destroy_info_struct(png_const_structp, png_infop*); // 0x28bb7c
void png_free_data(png_const_structp, png_infop, png_uint_32, int); // 0x28bbe4
void png_zfree(png_structp, png_voidp);                 // 0x28b7e8
int png_chunk_unknown_handling(png_const_structp, png_uint_32); // 0x28c4bc
png_fixed_point png_reciprocal(png_fixed_point);        // 0x28f078
int png_gamma_significant(png_fixed_point);             // 0x28f0b8
png_uint_16 png_gamma_16bit_correct(unsigned int, png_fixed_point); // 0x28f184
void png_destroy_gamma_table(png_structp);              // 0x28f284
int png_image_error(png_imagep, png_const_charp);       // 0x290070
void png_image_free(png_imagep);                        // 0x28ff74
png_size_t png_get_rowbytes(png_const_structp, png_const_infop); // 0x2915c4
png_byte png_get_channels(png_const_structp, png_const_infop);   // 0x291b9c
png_voidp png_malloc(png_const_structp, png_size_t);    // 0x2927b0
void png_free(png_const_structp, png_voidp);            // 0x292708
png_voidp png_malloc_warn(png_const_structp, png_size_t); // 0x2929c8
int png_muldiv(png_int_32*, png_int_32, png_int_32, png_int_32); // 0x28e2b8
void png_set_read_fn(png_structp, png_voidp, png_rw_ptr); // 0x298f54
void png_set_alpha_mode_fixed(png_structp, int, png_fixed_point); // 0x299294
void png_set_background_fixed(png_structp, png_const_color_16p, int, int, png_fixed_point); // 0x29907c
void png_set_scale_16(png_structp);                     // 0x299204
void png_set_strip_16(png_structp);                     // 0x299234
void png_set_strip_alpha(png_structp);                  // 0x299264
void png_set_expand(png_structp);                       // 0x29a004
void png_set_tRNS_to_alpha(png_structp);                // 0x29a0a4
void png_set_expand_16(png_structp);                    // 0x29a0dc
void png_set_gray_to_rgb(png_structp);                  // 0x29a114
void png_set_rgb_to_gray_fixed(png_structp, int, png_fixed_point, png_fixed_point); // 0x29a148
void png_read_transform_info(png_structp, png_infop);   // 0x29ae1c
void png_do_read_transformations(png_structp, png_row_info*); // 0x29b050
void png_read_sig(png_structp, png_infop);              // 0x29de54
png_uint_32 png_read_chunk_header(png_structp);         // 0x29df18
int png_crc_finish(png_structp, png_uint_32);           // 0x29e2b8
void png_handle_IHDR(png_structp, png_infop, png_uint_32); // 0x29e480
void png_handle_PLTE(png_structp, png_infop, png_uint_32); // 0x29e608
void png_handle_IEND(png_structp, png_infop, png_uint_32); // 0x29e844
void png_handle_gAMA(png_structp, png_infop, png_uint_32); // 0x29e8b4
void png_handle_sBIT(png_structp, png_infop, png_uint_32); // 0x29e994
void png_handle_cHRM(png_structp, png_infop, png_uint_32); // 0x29eb50
void png_handle_sRGB(png_structp, png_infop, png_uint_32); // 0x29edd4
void png_handle_iCCP(png_structp, png_infop, png_uint_32); // 0x29eed4
void png_handle_tRNS(png_structp, png_infop, png_uint_32); // 0x29f910
void png_handle_bKGD(png_structp, png_infop, png_uint_32); // 0x29fb3c
void png_handle_hIST(png_structp, png_infop, png_uint_32); // 0x29feb0
void png_handle_eXIf(png_structp, png_infop, png_uint_32); // 0x29fd18
void png_handle_pHYs(png_structp, png_infop, png_uint_32); // 0x29ffe4
void png_handle_oFFs(png_structp, png_infop, png_uint_32); // 0x2a0100
void png_handle_pCAL(png_structp, png_infop, png_uint_32); // 0x2a0270
void png_handle_sCAL(png_structp, png_infop, png_uint_32); // 0x2a0590
void png_handle_tIME(png_structp, png_infop, png_uint_32); // 0x2a07f0
void png_handle_tEXt(png_structp, png_infop, png_uint_32); // 0x2a0900
void png_handle_zTXt(png_structp, png_infop, png_uint_32); // 0x2a0ac0
void png_handle_iTXt(png_structp, png_infop, png_uint_32); // 0x2a0f40
void png_handle_unknown(png_structp, png_infop, png_uint_32, int); // 0x2a1274
void png_handle_sPLT(png_structp, png_infop, png_uint_32); // 0x29f634
void png_combine_row(png_const_structp, png_bytep, int); // 0x2a154c
void png_do_read_interlace(png_row_info*, png_bytep, int); // 0x2a1bc4
void png_read_filter_row(png_structp, png_row_info*, png_bytep, png_const_bytep, int); // 0x2a1f78, arg5=filter (w4)
void png_read_IDAT_data(png_structp, png_bytep, png_size_t); // 0x2a1ff8
void png_read_finish_IDAT(png_structp);                 // 0x2a2250
void png_read_finish_row(png_structp);                  // 0x2a22d8
void png_read_start_row(png_structp);                   // 0x2a2448
void png_set_bgr(png_structp);                          // 0x2a4e60
void png_set_swap(png_structp);                         // 0x2a4e74
void png_set_packing(png_structp);                      // 0x2a4e94
void png_set_packswap(png_structp);                     // 0x2a4ebc
void png_set_shift(png_structp, png_const_color_8p);    // 0x2a4edc
void png_set_benign_errors(png_structp, int);           // 0x2a4cd8
void png_set_keep_unknown_chunks(png_structp, int, png_const_bytep, int); // 0x2a4994
int png_set_interlace_handling(png_structp);            // 0x2a4f04
void png_set_add_alpha(png_structp, unsigned int, int); // 0x2a4fb8
void png_set_swap_alpha(png_structp);                   // 0x2a5074
void png_set_invert_alpha(png_structp);                 // 0x2a5088
void png_set_invert_mono(png_structp);                  // 0x2a509c
int inflateEnd(void*);                                  // 0x2b36c0
// Tabel sRGB (data, alamat TERAMATI dari GOT)
extern const png_uint_16 png_sRGB_table[256];           // 0x7149a4
extern const png_uint_16 png_sRGB_base[512];            // 0x714ba4
extern const png_byte png_sRGB_delta[512];              // 0x714fa4
}  // extern "C"


// ---- 54 fungsi chunk L18 (nama C persis mangled) ----
extern "C" {
// pngerror.c
[[noreturn]] void png_error(png_const_structp, png_const_charp);        // 0x290434
png_size_t png_safecat(png_charp, png_size_t, png_size_t, png_const_charp); // 0x2904a4
png_charp png_format_number(png_charp, png_charp, int, long);           // 0x2904f0
void png_warning(png_const_structp, png_const_charp);                   // 0x290610
void png_warning_parameter(char (*parameters)[32], int, png_const_charp); // 0x2907fc
void png_warning_parameter_unsigned(char (*parameters)[32], int, int, unsigned long); // 0x29085c
void png_warning_parameter_signed(char (*parameters)[32], int, int, int); // 0x290a10
void png_formatted_warning(png_const_structp, char (*parameters)[32], png_const_charp); // 0x290be8
void png_benign_error(png_const_structp, png_const_charp);              // 0x290d1c
void png_chunk_warning(png_const_structp, png_const_charp);             // 0x290dd0
[[noreturn]] void png_chunk_error(png_const_structp, png_const_charp);  // 0x290e48
void png_app_warning(png_const_structp, png_const_charp);               // 0x290e88
void png_app_error(png_const_structp, png_const_charp);                 // 0x290ea0
void png_format_buffer(png_const_structp, png_charp, png_const_charp);  // 0x290eb8
void png_chunk_benign_error(png_const_structp, png_const_charp);        // 0x291094
void png_chunk_report(png_const_structp, png_const_charp, int);         // 0x291114
[[noreturn]] void png_fixed_error(png_const_structp, png_const_charp);  // 0x2911d0
void* png_set_longjmp_fn(png_structp, png_longjmp_ptr, png_size_t);     // 0x291238
void png_free_jmpbuf(png_structp);                                      // 0x2912f4
[[noreturn]] void png_longjmp(png_const_structp, int);                  // 0x291370
void png_set_error_fn(png_structp, png_voidp, png_error_ptr, png_error_ptr); // 0x291394
png_voidp png_get_error_ptr(png_const_structp);                         // 0x2913a4
[[noreturn]] void png_safe_error(png_structp, png_const_charp);         // 0x2913b0
void png_safe_warning(png_structp, png_const_charp);                    // 0x2914a4
int png_safe_execute(png_imagep, int (*)(png_voidp), png_voidp);        // 0x291508
// pngread.c
png_structp png_create_read_struct(png_const_charp, png_voidp, png_error_ptr, png_error_ptr); // 0x2943c4
png_structp png_create_read_struct_2(png_const_charp, png_voidp, png_error_ptr, png_error_ptr, png_voidp, png_malloc_ptr, png_free_ptr); // 0x294424
void png_read_info(png_structp, png_infop);                             // 0x294478
void png_read_update_info(png_structp, png_infop);                      // 0x294930
void png_start_read_image(png_structp);                                 // 0x294990
void png_read_row(png_structp, png_bytep, png_bytep);                   // 0x2949b0
void png_read_rows(png_structp, png_byte**, png_byte**, png_uint_32);   // 0x294d9c
void png_read_image(png_structp, png_byte**);                           // 0x294e3c
void png_read_end(png_structp, png_infop);                              // 0x294f38
void png_destroy_read_struct(png_structp*, png_infop*, png_infop*);     // 0x2954ec
void png_set_read_status_fn(png_structp, png_read_status_ptr);          // 0x295624
void png_read_png(png_structp, png_infop, int, png_voidp);              // 0x295630
int png_image_begin_read_from_stdio(png_imagep, std::FILE*);            // 0x295894
int png_image_read_init(png_imagep);                                    // 0x295924
int png_image_read_header(png_voidp);                                   // 0x295a80
int png_image_begin_read_from_file(png_imagep, png_const_charp);        // 0x295b78
int png_image_begin_read_from_memory(png_imagep, png_const_voidp, png_size_t); // 0x295c4c
void png_image_memory_read(png_structp, png_bytep, png_size_t);         // 0x295d18
int png_image_finish_read(png_imagep, png_const_colorp, png_voidp, png_int_32, png_voidp); // 0x295d94
int png_image_read_colormap(png_voidp);                                 // 0x295f54
int png_image_read_colormapped(png_voidp);                              // 0x2971d4
int png_image_read_direct(png_voidp);                                   // 0x29743c
void png_create_colormap_entry(png_image_display*, int, unsigned int, unsigned int, unsigned int, unsigned int, int); // 0x297988
int make_ga_colormap(png_image_display*);                               // 0x297eec
int make_rgb_colormap(png_image_display*);                              // 0x298058
unsigned int decode_gamma(png_image_display*, unsigned int, int);       // 0x298188
int png_image_read_and_map(png_voidp);                                  // 0x2982a8
int png_image_read_composite(png_voidp);                                // 0x298660
int png_image_read_background(png_voidp);                               // 0x2988e0
}  // extern "C"
