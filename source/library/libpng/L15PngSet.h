#pragma once

// L15_libpng: pngset.c setters (41 functions, 0x2A2F4C..0x2A4D04)
// from libGTASA.so (SHA-256 ab39a4ce...). The directory says
// lpng1012 but the code is a modern libpng (png_colorspace,
// png_fixed_point, eXIf_1): TERAMATI from disassembly + DWARF
// layouts of png_struct_def (0x520) / png_info_def (0x168).
// Status: reversed, not verified (no device test).
//
// Only the fields these setters touch are named in png_struct_def;
// the rest is padding pinned to the DWARF offsets. png_info_def is
// laid out in full. Types live in a namespace so sibling library
// chunks can define their own views without ODR clashes; the
// exported functions keep their exact C names.

#include <cstddef>
#include <cstdint>

#include "core/Types.h"

namespace L15Png {

using png_byte = uint8;
using png_uint_16 = uint16;
using png_uint_32 = uint32;
using png_int_32 = int32;
using png_fixed_point = int32;
using png_size_t = std::size_t;

struct png_color {
    png_byte red, green, blue;
};
VALIDATE_SIZE(png_color, 3);

struct png_color_16 {
    png_uint_16 index, red, green, blue, gray;
};
VALIDATE_SIZE(png_color_16, 10);

struct png_color_8 {
    png_byte red, green, blue, gray, alpha;
};
VALIDATE_SIZE(png_color_8, 5);

struct png_time {
    png_uint_16 year;
    png_byte month, day, hour, minute, second;
    png_byte pad; // copied as part of the 8-byte block (TERAMATI)
};
VALIDATE_SIZE(png_time, 8);

struct png_text {
    int32 compression;      // 0x00
    char pad0[4];
    char* key;              // 0x08
    char* text;             // 0x10
    png_size_t text_length; // 0x18
    png_size_t itxt_length; // 0x20
    char* lang;             // 0x28
    char* lang_key;         // 0x30
};
VALIDATE_SIZE(png_text, 0x38);
VALIDATE_OFFSET(png_text, lang_key, 0x30);

struct png_sPLT_entry {
    png_uint_16 red, green, blue, alpha, frequency;
};
VALIDATE_SIZE(png_sPLT_entry, 10);

struct png_sPLT_t {
    char* name;             // 0x00
    png_byte depth;         // 0x08
    char pad0[7];
    png_sPLT_entry* entries; // 0x10
    int32 nentries;         // 0x18
    char pad1[4];
};
VALIDATE_SIZE(png_sPLT_t, 0x20);

struct png_unknown_chunk {
    png_byte name[5];       // 0x00
    char pad0[3];
    png_byte* data;         // 0x08
    png_size_t size;        // 0x10
    png_byte location;      // 0x18
    char pad1[7];
};
VALIDATE_SIZE(png_unknown_chunk, 0x20);

// Opaque here: only the trailing flags halfword is touched by
// these setters (info+0x7e == colorspace+0x4a, TERAMATI).
struct png_colorspace {
    char pad[0x4a];
    png_uint_16 flags;      // 0x4a
};
VALIDATE_SIZE(png_colorspace, 0x4c);
VALIDATE_OFFSET(png_colorspace, flags, 0x4a);

struct png_info_def {
    png_uint_32 width;              // 0x00
    png_uint_32 height;             // 0x04
    png_uint_32 valid;              // 0x08
    char pad0[4];
    png_size_t rowbytes;            // 0x10
    png_color* palette;             // 0x18
    png_uint_16 num_palette;        // 0x20
    png_uint_16 num_trans;          // 0x22
    png_byte bit_depth;             // 0x24
    png_byte color_type;            // 0x25
    png_byte compression_type;      // 0x26
    png_byte filter_type;           // 0x27
    png_byte interlace_type;        // 0x28
    png_byte channels;              // 0x29
    png_byte pixel_depth;           // 0x2a
    png_byte spare_byte;            // 0x2b
    png_byte signature[8];          // 0x2c
    png_colorspace colorspace;      // 0x34
    char* iccp_name;                // 0x80
    png_byte* iccp_profile;         // 0x88
    png_uint_32 iccp_proflen;       // 0x90
    int32 num_text;                 // 0x94
    int32 max_text;                 // 0x98
    char pad1[4];
    png_text* text;                 // 0xa0
    png_time mod_time;              // 0xa8
    png_color_8 sig_bit;            // 0xb0
    char pad2[3];
    png_byte* trans_alpha;          // 0xb8
    png_color_16 trans_color;       // 0xc0
    png_color_16 background;        // 0xca
    png_int_32 x_offset;            // 0xd4
    png_int_32 y_offset;            // 0xd8
    png_byte offset_unit_type;      // 0xdc
    char pad3[3];
    png_uint_32 x_pixels_per_unit;  // 0xe0
    png_uint_32 y_pixels_per_unit;  // 0xe4
    png_byte phys_unit_type;        // 0xe8
    char pad4[3];
    int32 num_exif;                 // 0xec
    png_byte* exif;                 // 0xf0
    png_byte* eXIf_buf;             // 0xf8
    png_uint_16* hist;              // 0x100
    char* pcal_purpose;             // 0x108
    png_int_32 pcal_X0;             // 0x110
    png_int_32 pcal_X1;             // 0x114
    char* pcal_units;               // 0x118
    char** pcal_params;             // 0x120
    png_byte pcal_type;             // 0x128
    png_byte pcal_nparams;          // 0x129
    char pad5[2];
    png_uint_32 free_me;            // 0x12c
    png_unknown_chunk* unknown_chunks; // 0x130
    int32 unknown_chunks_num;       // 0x138
    char pad6[4];
    png_sPLT_t* splt_palettes;      // 0x140
    int32 splt_palettes_num;        // 0x148
    png_byte scal_unit;             // 0x14c
    char pad7[3];
    char* scal_s_width;             // 0x150
    char* scal_s_height;            // 0x158
    png_byte** row_pointers;        // 0x160
};
VALIDATE_SIZE(png_info_def, 0x168);
VALIDATE_OFFSET(png_info_def, colorspace, 0x34);
VALIDATE_OFFSET(png_info_def, background, 0xca);
VALIDATE_OFFSET(png_info_def, free_me, 0x12c);
VALIDATE_OFFSET(png_info_def, row_pointers, 0x160);

using png_user_chunk_ptr = int32 (*)(void*, void*);

struct png_struct_def {
    char pad0[0x164];
    png_uint_32 mode;               // 0x164
    png_uint_32 flags;              // 0x168
    char pad1[4];                   // transformations 0x16c
    png_uint_32 zowner;             // 0x170
    char pad2[0x1e8 - 0x174];
    void* zbuffer_list;             // 0x1e8
    png_uint_32 zbuffer_size;       // 0x1f0
    char pad3[0x288 - 0x1f4];
    png_color* palette;             // 0x288
    png_uint_16 num_palette;        // 0x290
    char pad4[2];
    int32 num_palette_max;          // 0x294
    char pad5[0x320 - 0x298];
    png_byte* trans_alpha;          // 0x320
    char pad6[0x3e8 - 0x328];
    void* user_chunk_ptr;           // 0x3e8
    png_user_chunk_ptr read_user_chunk_fn; // 0x3f0
    int32 unknown_default;          // 0x3f8
    uint32 num_chunk_list;          // 0x3fc
    png_byte* chunk_list;           // 0x400 (5-byte entries)
    char pad7[0x410 - 0x408];
    png_uint_32 mng_features_permitted; // 0x410
    char pad8[0x454 - 0x414];
    png_uint_32 user_width_max;     // 0x454
    png_uint_32 user_height_max;    // 0x458
    png_uint_32 user_chunk_cache_max; // 0x45c
    png_size_t user_chunk_malloc_max; // 0x460
    char pad9[0x4a0 - 0x468];
    png_uint_32 IDAT_read_size;     // 0x4a0
    char pad10[0x520 - 0x4a4];      // incl. colorspace at 0x4d0
};
VALIDATE_SIZE(png_struct_def, 0x520);
VALIDATE_OFFSET(png_struct_def, mode, 0x164);
VALIDATE_OFFSET(png_struct_def, palette, 0x288);
VALIDATE_OFFSET(png_struct_def, chunk_list, 0x400);
VALIDATE_OFFSET(png_struct_def, user_chunk_malloc_max, 0x460);

} // namespace L15Png

extern "C" {

// --- the 41 reversed functions (exact names/addresses in .cpp) --
void png_set_bKGD(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_color_16*);
void png_set_cHRM_fixed(L15Png::png_struct_def*, L15Png::png_info_def*,
                        L15Png::png_fixed_point, L15Png::png_fixed_point,
                        L15Png::png_fixed_point, L15Png::png_fixed_point,
                        L15Png::png_fixed_point, L15Png::png_fixed_point,
                        L15Png::png_fixed_point, L15Png::png_fixed_point);
void png_set_cHRM_XYZ_fixed(L15Png::png_struct_def*, L15Png::png_info_def*,
                            L15Png::png_fixed_point, L15Png::png_fixed_point,
                            L15Png::png_fixed_point, L15Png::png_fixed_point,
                            L15Png::png_fixed_point, L15Png::png_fixed_point,
                            L15Png::png_fixed_point, L15Png::png_fixed_point,
                            L15Png::png_fixed_point);
void png_set_cHRM(L15Png::png_struct_def*, L15Png::png_info_def*, double,
                  double, double, double, double, double, double, double);
void png_set_cHRM_XYZ(L15Png::png_struct_def*, L15Png::png_info_def*, double,
                      double, double, double, double, double, double, double,
                      double);
void png_set_eXIf(L15Png::png_struct_def*, L15Png::png_info_def*, int32,
                  L15Png::png_byte*);
void png_set_eXIf_1(L15Png::png_struct_def*, L15Png::png_info_def*, int32,
                    L15Png::png_byte*);
void png_set_gAMA_fixed(L15Png::png_struct_def*, L15Png::png_info_def*,
                        L15Png::png_fixed_point);
void png_set_gAMA(L15Png::png_struct_def*, L15Png::png_info_def*, double);
void png_set_hIST(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_uint_16*);
void png_set_IHDR(L15Png::png_struct_def*, L15Png::png_info_def*,
                  L15Png::png_uint_32, L15Png::png_uint_32, int32, int32,
                  int32, int32, int32);
void png_set_oFFs(L15Png::png_struct_def*, L15Png::png_info_def*,
                  L15Png::png_int_32, L15Png::png_int_32, int32);
void png_set_pCAL(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const char*, L15Png::png_int_32, L15Png::png_int_32, int32,
                  int32, const char*, char**);
void png_set_sCAL_s(L15Png::png_struct_def*, L15Png::png_info_def*, int32,
                    const char*, const char*);
void png_set_sCAL(L15Png::png_struct_def*, L15Png::png_info_def*, int32,
                  double, double);
void png_set_sCAL_fixed(L15Png::png_struct_def*, L15Png::png_info_def*, int32,
                        L15Png::png_fixed_point, L15Png::png_fixed_point);
void png_set_pHYs(L15Png::png_struct_def*, L15Png::png_info_def*,
                  L15Png::png_uint_32, L15Png::png_uint_32, int32);
void png_set_PLTE(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_color*, int32);
void png_set_sBIT(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_color_8*);
void png_set_sRGB(L15Png::png_struct_def*, L15Png::png_info_def*, int32);
void png_set_sRGB_gAMA_and_cHRM(L15Png::png_struct_def*, L15Png::png_info_def*,
                                int32);
void png_set_iCCP(L15Png::png_struct_def*, L15Png::png_info_def*, const char*,
                  int32, const L15Png::png_byte*, L15Png::png_uint_32);
void png_set_text(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_text*, int32);
int32 png_set_text_2(L15Png::png_struct_def*, L15Png::png_info_def*,
                     const L15Png::png_text*, int32);
void png_set_tIME(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_time*);
void png_set_tRNS(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_byte*, int32,
                  const L15Png::png_color_16*);
void png_set_sPLT(L15Png::png_struct_def*, L15Png::png_info_def*,
                  const L15Png::png_sPLT_t*, int32);
void png_set_unknown_chunks(L15Png::png_struct_def*, L15Png::png_info_def*,
                            const L15Png::png_unknown_chunk*, int32);
void png_set_unknown_chunk_location(L15Png::png_struct_def*,
                                    L15Png::png_info_def*, int32, int32);
L15Png::png_uint_32 png_permit_mng_features(L15Png::png_struct_def*,
                                            L15Png::png_uint_32);
void png_set_keep_unknown_chunks(L15Png::png_struct_def*, int32,
                                 const L15Png::png_byte*, int32);
void png_set_read_user_chunk_fn(L15Png::png_struct_def*, void*,
                                L15Png::png_user_chunk_ptr);
void png_set_rows(L15Png::png_struct_def*, L15Png::png_info_def*,
                  L15Png::png_byte**);
void png_set_compression_buffer_size(L15Png::png_struct_def*, std::size_t);
void png_set_invalid(L15Png::png_struct_def*, L15Png::png_info_def*,
                     L15Png::png_uint_32);
void png_set_user_limits(L15Png::png_struct_def*, L15Png::png_uint_32,
                         L15Png::png_uint_32);
void png_set_chunk_cache_max(L15Png::png_struct_def*, L15Png::png_uint_32);
void png_set_chunk_malloc_max(L15Png::png_struct_def*, std::size_t);
void png_set_benign_errors(L15Png::png_struct_def*, int32);
void png_set_check_for_invalid_index(L15Png::png_struct_def*, int32);
int32 png_check_keyword(L15Png::png_struct_def*, const char*, char*);

// --- externals (other chunks; stubbed in the host test) ---------
// Signatures INFERENSI from call sites in this chunk.
int32 png_colorspace_set_chromaticities(L15Png::png_struct_def*,
                                        L15Png::png_colorspace*,
                                        const L15Png::png_fixed_point*,
                                        int32);
int32 png_colorspace_set_endpoints(L15Png::png_struct_def*,
                                   L15Png::png_colorspace*,
                                   const L15Png::png_fixed_point*, int32);
void png_colorspace_set_gamma(L15Png::png_struct_def*,
                              L15Png::png_colorspace*,
                              L15Png::png_fixed_point);
int32 png_colorspace_set_sRGB(L15Png::png_struct_def*,
                              L15Png::png_colorspace*, int32);
int32 png_colorspace_set_ICC(L15Png::png_struct_def*,
                             L15Png::png_colorspace*, const char*,
                             L15Png::png_uint_32, const L15Png::png_byte*,
                             int32);
void png_colorspace_sync_info(L15Png::png_struct_def*, L15Png::png_info_def*);
L15Png::png_fixed_point png_fixed(L15Png::png_struct_def*, const char*,
                                  double);
void png_check_IHDR(L15Png::png_struct_def*, L15Png::png_uint_32,
                    L15Png::png_uint_32, int32, int32, int32, int32, int32);
void png_free(L15Png::png_struct_def*, void*);
void* png_malloc_warn(L15Png::png_struct_def*, std::size_t);
void* png_malloc(L15Png::png_struct_def*, std::size_t);
void* png_calloc(L15Png::png_struct_def*, std::size_t);
void* png_malloc_base(L15Png::png_struct_def*, std::size_t);
void* png_malloc_array(L15Png::png_struct_def*, int32, int32);
void* png_realloc_array(L15Png::png_struct_def*, void*, int32, int32, int32);
void png_free_data(L15Png::png_struct_def*, L15Png::png_info_def*,
                   L15Png::png_uint_32, int32);
void png_free_buffer_list(L15Png::png_struct_def*, void**);
void png_warning(L15Png::png_struct_def*, const char*);
// TERAMATI: callers fall through into the next block, so the
// original assumes png_error never returns.
[[noreturn]] void png_error(L15Png::png_struct_def*, const char*);
void png_app_error(L15Png::png_struct_def*, const char*);
void png_app_warning(L15Png::png_struct_def*, const char*);
void png_benign_error(L15Png::png_struct_def*, const char*);
void png_chunk_report(L15Png::png_struct_def*, const char*, int32);
int32 png_check_fp_string(const char*, std::size_t);
void png_ascii_from_fp(L15Png::png_struct_def*, char*, std::size_t, int32,
                       double);
void png_ascii_from_fixed(L15Png::png_struct_def*, char*, std::size_t,
                          L15Png::png_fixed_point);
void png_warning_parameter(char*, int32, const char*);
void png_warning_parameter_signed(char*, int32, int32, int32);
void png_formatted_warning(L15Png::png_struct_def*, char*, const char*);

} // extern "C"
