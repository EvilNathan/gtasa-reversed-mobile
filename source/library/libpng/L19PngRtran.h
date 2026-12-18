#pragma once

// L19_libpng: pngrtran.c + pngtrans.c (libpng in RWMBR/SDK/tool/png/lpng1012)
// Reimplemented from arm64 disassembly of libGTASA.so
// (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Struct layouts/offsets from DWARF (png_struct_def 0x520 bytes,
// png_info_def 0x168, png_row_info_struct 0x18, png_color_struct 3,
// png_color_16_struct 10, png_color_8_struct 5, png_colorspace 0x4c).
// Status: reversed, NOT verified on device.

#include <cstddef>
#include <cstdint>

#include "../../core/Types.h"

namespace l19 {

struct Color {
    uint8_t red, green, blue;
};
struct Color16 {
    uint16_t index, red, green, blue, gray;
};
struct Color8 {
    uint8_t red, green, blue, gray, alpha;
};
struct RowInfo {
    uint32_t width;          // 0x00
    uint32_t pad_04;
    std::size_t rowbytes;    // 0x08
    uint8_t color_type;      // 0x10
    uint8_t bit_depth;       // 0x11
    uint8_t channels;        // 0x12
    uint8_t pixel_depth;     // 0x13
    uint8_t pad_14[4];
};
struct Colorspace {
    int32_t gamma;           // 0x00
    uint8_t pad_04[0x44];
    uint16_t rendering_intent; // 0x48
    uint16_t flags;            // 0x4a
};
struct Info {
    uint32_t width;          // 0x00
    uint32_t height;         // 0x04
    uint32_t valid;          // 0x08
    uint32_t pad_0c;
    std::size_t rowbytes;    // 0x10
    Color* palette;          // 0x18
    uint16_t num_palette;    // 0x20
    uint16_t num_trans;      // 0x22
    uint8_t bit_depth;       // 0x24
    uint8_t color_type;      // 0x25
    uint8_t compression_type; // 0x26
    uint8_t filter_type;     // 0x27
    uint8_t interlace_type;  // 0x28
    uint8_t channels;        // 0x29
    uint8_t pixel_depth;     // 0x2a
    uint8_t spare_byte;      // 0x2b
    uint8_t signature[8];    // 0x2c
    Colorspace colorspace;   // 0x34
    uint8_t pad_80[0x4a];    // 0x80..0xca
    Color16 background;      // 0xca
    uint8_t pad_d4[0x8c];    // 0xd4..0x160
    uint8_t** row_pointers;  // 0x160
};

struct Png;
using UserTransformFn = void (*)(Png*, RowInfo*, uint8_t*);

struct Png {
    uint8_t pad_000[0x148];
    UserTransformFn read_user_transform_fn; // 0x148
    uint8_t pad_150[0x8];                   // write_user_transform_fn
    void* user_transform_ptr;               // 0x158
    uint8_t user_transform_depth;           // 0x160
    uint8_t user_transform_channels;        // 0x161
    uint8_t pad_162[2];
    uint32_t mode;                          // 0x164
    uint32_t flags;                         // 0x168
    uint32_t transformations;               // 0x16c
    uint8_t pad_170[0xc0];                  // 0x170..0x230
    uint32_t width;                         // 0x230
    uint8_t pad_234[0x14];                  // height,num_rows,usr_width,rowbytes
    uint32_t iwidth;                        // 0x248
    uint32_t row_number;                    // 0x24c
    uint8_t pad_250[0x10];
    uint8_t* row_buf;                       // 0x260
    uint8_t pad_268[0x10];                  // try_row,tst_row
    std::size_t info_rowbytes;              // 0x278
    uint8_t pad_280[8];                     // idat_size,crc
    Color* palette;                         // 0x288
    uint16_t num_palette;                   // 0x290
    uint8_t pad_292[2];
    int32_t num_palette_max;                // 0x294
    uint16_t num_trans;                     // 0x298
    uint8_t compression;                    // 0x29a
    uint8_t filter;                         // 0x29b
    uint8_t interlaced;                     // 0x29c
    uint8_t pass;                           // 0x29d
    uint8_t do_filter;                      // 0x29e
    uint8_t color_type;                     // 0x29f
    uint8_t bit_depth;                      // 0x2a0
    uint8_t usr_bit_depth;                  // 0x2a1
    uint8_t pixel_depth;                    // 0x2a2
    uint8_t channels;                       // 0x2a3
    uint8_t usr_channels;                   // 0x2a4
    uint8_t pad_2a5[3];
    uint16_t filler;                        // 0x2a8
    uint8_t background_gamma_type;          // 0x2aa
    uint8_t pad_2ab;
    int32_t background_gamma;               // 0x2ac
    Color16 background;                     // 0x2b0
    Color16 background_1;                   // 0x2ba
    uint8_t pad_2c4[0x14];                  // output_flush_fn,flush_dist,flush_rows
    int32_t gamma_shift;                    // 0x2d8
    int32_t screen_gamma;                   // 0x2dc
    uint8_t* gamma_table;                   // 0x2e0
    uint16_t** gamma_16_table;              // 0x2e8
    uint8_t* gamma_from_1;                  // 0x2f0
    uint8_t* gamma_to_1;                    // 0x2f8
    uint16_t** gamma_16_from_1;             // 0x300
    uint16_t** gamma_16_to_1;               // 0x308
    Color8 sig_bit;                         // 0x310
    Color8 shift;                           // 0x315
    uint8_t pad_31a[6];
    uint8_t* trans_alpha;                   // 0x320
    Color16 trans_color;                    // 0x328
    uint8_t pad_332[0x7e];                  // 0x332..0x3b0
    uint8_t* palette_lookup;                // 0x3b0
    uint8_t* quantize_index;                // 0x3b8
    uint8_t pad_3c0[0x48];                  // 0x3c0..0x408
    uint8_t rgb_to_gray_status;             // 0x408
    uint8_t rgb_to_gray_coefficients_set;   // 0x409
    uint16_t rgb_to_gray_red_coeff;         // 0x40a
    uint16_t rgb_to_gray_green_coeff;       // 0x40c
    uint8_t pad_40e[0x2a];                  // 0x40e..0x438
    uint8_t* quantize_sort;                 // 0x438
    uint8_t* index_to_palette;              // 0x440
    uint8_t* palette_to_index;              // 0x448
    uint8_t pad_450[0x80];                  // 0x450..0x4d0
    Colorspace colorspace;                  // 0x4d0
};

VALIDATE_SIZE(Color, 3);
VALIDATE_SIZE(Color16, 10);
VALIDATE_SIZE(Color8, 5);
VALIDATE_SIZE(RowInfo, 0x18);
VALIDATE_OFFSET(RowInfo, rowbytes, 0x8);
VALIDATE_OFFSET(RowInfo, color_type, 0x10);
VALIDATE_SIZE(Colorspace, 0x4c);
VALIDATE_SIZE(Info, 0x168);
VALIDATE_OFFSET(Info, colorspace, 0x34);
VALIDATE_OFFSET(Info, background, 0xca);
VALIDATE_SIZE(Png, 0x520);
VALIDATE_OFFSET(Png, transformations, 0x16c);
VALIDATE_OFFSET(Png, row_buf, 0x260);
VALIDATE_OFFSET(Png, palette, 0x288);
VALIDATE_OFFSET(Png, background, 0x2b0);
VALIDATE_OFFSET(Png, gamma_table, 0x2e0);
VALIDATE_OFFSET(Png, trans_alpha, 0x320);
VALIDATE_OFFSET(Png, palette_lookup, 0x3b0);
VALIDATE_OFFSET(Png, quantize_sort, 0x438);
VALIDATE_OFFSET(Png, colorspace, 0x4d0);

} // namespace l19

// Externals (other libpng chunks / libc); declared, not defined here.
extern "C" {
void png_warning(l19::Png*, const char*);
// TERAMATI: callers fall through into the next block, so the
// original assumes png_error never returns (longjmp/abort).
[[noreturn]] void png_error(l19::Png*, const char*);
void png_app_warning(l19::Png*, const char*);
void png_app_error(l19::Png*, const char*);
int32_t png_fixed(l19::Png*, double, const char*);
void png_fixed_error(l19::Png*, const char*);
int32_t png_reciprocal(int32_t);
int32_t png_reciprocal2(int32_t, int32_t);
int32_t png_gamma_significant(int32_t);
int32_t png_muldiv(int32_t*, int32_t, int32_t, int32_t);
void png_colorspace_set_rgb_coefficients(l19::Png*);
void png_build_gamma_table(l19::Png*, int);
int32_t png_gamma_correct(l19::Png*, int, int32_t);
int32_t png_gamma_8bit_correct(int, int32_t);
void* png_malloc(l19::Png*, std::size_t);
void* png_calloc(l19::Png*, std::size_t);
void* png_malloc_warn(l19::Png*, std::size_t);
void png_free(l19::Png*, void*);

// The 46 functions of chunk L19 (C symbols, as in the target).
void png_set_crc_action(l19::Png*, int, int);
void png_set_background_fixed(l19::Png*, const l19::Color16*, int, int, int32_t);
void png_set_background(l19::Png*, const l19::Color16*, int, int, double);
void png_set_scale_16(l19::Png*);
void png_set_strip_16(l19::Png*);
void png_set_strip_alpha(l19::Png*);
void png_set_alpha_mode_fixed(l19::Png*, int, int32_t);
void png_set_alpha_mode(l19::Png*, int, double);
void png_set_quantize(l19::Png*, l19::Color*, int, int, const uint16_t*, int);
void png_set_gamma_fixed(l19::Png*, int32_t, int32_t);
void png_set_gamma(l19::Png*, double, double);
void png_set_expand(l19::Png*);
void png_set_palette_to_rgb(l19::Png*);
void png_set_expand_gray_1_2_4_to_8(l19::Png*);
void png_set_tRNS_to_alpha(l19::Png*);
void png_set_expand_16(l19::Png*);
void png_set_gray_to_rgb(l19::Png*);
void png_set_rgb_to_gray_fixed(l19::Png*, int, int32_t, int32_t);
void png_set_rgb_to_gray(l19::Png*, int, double, double);
void png_set_read_user_transform_fn(l19::Png*, l19::UserTransformFn);
void png_init_read_transformations(l19::Png*);
void png_read_transform_info(l19::Png*, l19::Info*);
void png_do_read_transformations(l19::Png*, l19::RowInfo*);
void png_do_expand(l19::RowInfo*, uint8_t*, const l19::Color16*);
void png_do_gray_to_rgb(l19::RowInfo*, uint8_t*);
void png_set_bgr(l19::Png*);
void png_set_swap(l19::Png*);
void png_set_packing(l19::Png*);
void png_set_packswap(l19::Png*);
void png_set_shift(l19::Png*, const l19::Color8*);
int png_set_interlace_handling(l19::Png*);
void png_set_filler(l19::Png*, uint32_t, int);
void png_set_add_alpha(l19::Png*, uint32_t, int);
void png_set_swap_alpha(l19::Png*);
void png_set_invert_alpha(l19::Png*);
void png_set_invert_mono(l19::Png*);
void png_do_invert(l19::RowInfo*, uint8_t*);
void png_do_swap(l19::RowInfo*, uint8_t*);
void png_do_packswap(l19::RowInfo*, uint8_t*);
void png_do_strip_channel(l19::RowInfo*, uint8_t*, int);
void png_do_bgr(l19::RowInfo*, uint8_t*);
void png_do_check_palette_indexes(l19::Png*, l19::RowInfo*);
void png_set_user_transform_info(l19::Png*, void*, int, int);
void* png_get_user_transform_ptr(l19::Png*);
int32_t png_get_current_row_number(l19::Png*);
int32_t png_get_current_pass_number(l19::Png*);
}
