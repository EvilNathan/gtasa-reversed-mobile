#pragma once

// L12_libpng chunk: 65 functions from libpng's png.c (assignment
// gtasa-lib-work/assign/L12_libpng.txt), reversed from libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
//
// TERAMATI: despite the DWARF path claiming lpng1012, the embedded code is
// libpng 1.6.34 (version string "1.6.34", copyright 29 Sep 2017, colorspace
// and png_image APIs present). Upstream 1.6.34 was used only as a logic/name
// reference; every behaviour below follows the disassembly, quirks included.
// TERAMATI: all 65 functions use C linkage (mangled name == plain name).
// BELUM TERBUKTI: nothing here is device-verified; status is `reversed` max.
//
// NOTE for the integrator: source/game/Renderer/RtPng.h defines its own
// png_struct_def/png_info_def. The definitions here are the full DWARF
// layouts and will clash if both headers are included in one TU; reconcile
// by keeping one definition. Signatures overlapping RtPng.cpp's externs
// (png_create_info_struct, png_error, ...) match those declarations.

#include <csetjmp>
#include <cstddef>
#include <cstdio>

#include "../../core/Types.h"

// ---------------------------------------------------------------------------
// Small value types. Layouts: INFERENSI (standard libpng 1.6), with member
// offsets confirmed against the disassembly where noted.
// ---------------------------------------------------------------------------

struct png_color { // 3 bytes
    uint8 red;
    uint8 green;
    uint8 blue;
};
VALIDATE_SIZE(png_color, 0x3);

struct png_color_16 { // 10 bytes
    uint16 index;
    uint16 red;
    uint16 green;
    uint16 blue;
    uint16 gray;
};
VALIDATE_SIZE(png_color_16, 0xA);

struct png_color_8 { // 5 bytes
    uint8 red;
    uint8 green;
    uint8 blue;
    uint8 gray;
    uint8 alpha;
};
VALIDATE_SIZE(png_color_8, 0x5);

struct png_time { // 8 bytes
    uint16 year;
    uint8 month;
    uint8 day;
    uint8 hour;
    uint8 minute;
    uint8 second;
};
VALIDATE_SIZE(png_time, 0x8);

struct png_text { // 0x38 bytes; key at +8 TERAMATI (png_free_data)
    int32 compression;
    char* key;
    char* text;
    size_t text_length;
    size_t itxt_length;
    char* lang;
    char* lang_key;
};
VALIDATE_SIZE(png_text, 0x38);
VALIDATE_OFFSET(png_text, key, 0x8);

struct png_unknown_chunk { // 0x20 bytes; data at +8 TERAMATI
    uint8 name[5];
    uint8 pad[3];
    uint8* data;
    size_t size;
    uint8 location;
    uint8 pad2[7];
};
VALIDATE_SIZE(png_unknown_chunk, 0x20);
VALIDATE_OFFSET(png_unknown_chunk, data, 0x8);

struct png_sPLT_entry { // 10 bytes
    uint16 red;
    uint16 green;
    uint16 blue;
    uint16 alpha;
    uint16 frequency;
};
VALIDATE_SIZE(png_sPLT_entry, 0xA);

struct png_sPLT_t { // 0x20 bytes; name/entries TERAMATI (png_free_data)
    char* name;
    uint8 depth;
    uint8 pad[7];
    png_sPLT_entry* entries;
    int32 nentries;
    int32 pad2;
};
VALIDATE_SIZE(png_sPLT_t, 0x20);
VALIDATE_OFFSET(png_sPLT_t, entries, 0x10);

// Fixed-point (1/100000) chromaticities. Field order TERAMATI from the
// embedded sRGB table.
struct png_xy {
    int32 x_red;
    int32 y_red;
    int32 x_green;
    int32 y_green;
    int32 x_blue;
    int32 y_blue;
    int32 x_white;
    int32 y_white;
};
VALIDATE_SIZE(png_xy, 0x20);

struct png_XYZ {
    int32 red_X;
    int32 red_Y;
    int32 red_Z;
    int32 green_X;
    int32 green_Y;
    int32 green_Z;
    int32 blue_X;
    int32 blue_Y;
    int32 blue_Z;
};
VALIDATE_SIZE(png_XYZ, 0x24);

// Colorspace state, 0x4c bytes (DWARF TERAMATI). Flag bits TERAMATI as
// values; names INFERENSI: 0x0001 have-gamma, 0x0002 have-endpoints,
// 0x0004 have-intent, 0x0008 gamma-from-gAMA, 0x0020 sRGB-set,
// 0x0040 endpoints-match-sRGB, 0x0080 sRGB-valid-for-sync, 0x8000 invalid.
struct png_colorspace {
    int32 gamma; // fixed point
    png_xy end_points_xy;
    png_XYZ end_points_XYZ;
    uint16 rendering_intent;
    uint16 flags;
};
VALIDATE_SIZE(png_colorspace, 0x4C);
VALIDATE_OFFSET(png_colorspace, end_points_xy, 0x4);
VALIDATE_OFFSET(png_colorspace, end_points_XYZ, 0x24);
VALIDATE_OFFSET(png_colorspace, flags, 0x4A);

// zlib z_stream as embedded in png_struct_def (0x70 bytes, INFERENSI layout,
// zalloc/zfree/opaque/msg offsets TERAMATI).
struct png_zstream {
    const uint8* next_in;
    uint32 avail_in;
    uint32 pad0;
    uint64 total_in;
    uint8* next_out;
    uint32 avail_out;
    uint32 pad1;
    uint64 total_out;
    char* msg;
    void* state;
    void* (*zalloc)(void*, uint32, uint32);
    void (*zfree)(void*, void*);
    void* opaque;
    int32 data_type;
    uint32 pad2;
    uint64 adler;
    uint64 reserved;
};
VALIDATE_SIZE(png_zstream, 0x70);
VALIDATE_OFFSET(png_zstream, msg, 0x30);
VALIDATE_OFFSET(png_zstream, zalloc, 0x40);
VALIDATE_OFFSET(png_zstream, opaque, 0x50);

struct png_struct_def;
struct png_info_def;

using png_error_ptr = void*;
using png_error_fn = void (*)(png_struct_def*, const char*);
using png_rw_ptr = void (*)(png_struct_def*, uint8*, size_t);
using png_flush_ptr = void (*)(png_struct_def*);
using png_read_status_ptr = void (*)(png_struct_def*, uint32, int32);
using png_write_status_ptr = void (*)(png_struct_def*, uint32, int32);
using png_progressive_info_ptr = void (*)(png_struct_def*, png_info_def*);
using png_progressive_row_ptr = void (*)(png_struct_def*, uint8*, uint32, int32);
using png_progressive_end_ptr = void (*)(png_struct_def*, png_info_def*);
using png_user_transform_ptr = void (*)(png_struct_def*, void*, uint8*);
using png_user_chunk_ptr = int32 (*)(png_struct_def*, void*);
using png_malloc_ptr = void* (*)(png_struct_def*, size_t);
using png_free_ptr = void (*)(png_struct_def*, void*);
using png_longjmp_ptr = void (*)(std::jmp_buf, int);

// png_struct_def, 0x520 bytes. Offsets DWARF TERAMATI.
struct png_struct_def {
    uint8 jmp_buf_local[0x100];            // 0x000
    png_longjmp_ptr longjmp_fn;            // 0x100
    std::jmp_buf* jmp_buf_ptr;             // 0x108
    size_t jmp_buf_size;                   // 0x110
    png_error_fn error_fn;                 // 0x118
    png_error_fn warning_fn;               // 0x120
    void* error_ptr;                       // 0x128
    png_rw_ptr write_data_fn;              // 0x130
    png_rw_ptr read_data_fn;               // 0x138
    void* io_ptr;                          // 0x140
    png_user_transform_ptr read_user_transform_fn;  // 0x148
    png_user_transform_ptr write_user_transform_fn; // 0x150
    void* user_transform_ptr;              // 0x158
    uint8 user_transform_depth;            // 0x160
    uint8 user_transform_channels;         // 0x161
    uint8 pad162[2];
    uint32 mode;                           // 0x164
    uint32 flags;                          // 0x168
    uint32 transformations;                // 0x16C
    uint32 zowner;                         // 0x170
    uint32 pad174;
    png_zstream zstream;                   // 0x178
    void* zbuffer_list;                    // 0x1E8
    uint32 zbuffer_size;                   // 0x1F0 (u32: zlib_level follows at 0x1F4)
    int32 zlib_level;                      // 0x1F4
    int32 zlib_method;
    int32 zlib_window_bits;
    int32 zlib_mem_level;
    int32 zlib_strategy;
    int32 zlib_text_level;
    int32 zlib_text_method;
    int32 zlib_text_window_bits;
    int32 zlib_text_mem_level;
    int32 zlib_text_strategy;
    int32 zlib_set_level;
    int32 zlib_set_method;
    int32 zlib_set_window_bits;
    int32 zlib_set_mem_level;
    int32 zlib_set_strategy;               // 0x22C
    uint32 width;                          // 0x230
    uint32 height;                         // 0x234
    uint32 num_rows;                       // 0x238
    uint32 usr_width;                      // 0x23C
    size_t rowbytes;                       // 0x240
    uint32 iwidth;                         // 0x248
    uint32 row_number;                     // 0x24C
    uint8 chunk_name[4];                   // 0x250
    uint8 pad254[4];
    uint8* prev_row;                       // 0x258
    uint8* row_buf;                        // 0x260
    uint8* try_row;                       // 0x268
    uint8* tst_row;                        // 0x270
    size_t info_rowbytes;                  // 0x278
    uint32 idat_size;                      // 0x280
    uint32 crc;                            // 0x284
    png_color* palette;                    // 0x288
    uint16 num_palette;                    // 0x290
    uint16 pad292;
    int32 num_palette_max;                 // 0x294
    uint16 num_trans;                      // 0x298
    uint8 compression;                     // 0x29A
    uint8 filter;                          // 0x29B
    uint8 interlaced;                      // 0x29C
    uint8 pass;                            // 0x29D
    uint8 do_filter;                       // 0x29E
    uint8 color_type;                      // 0x29F
    uint8 bit_depth;                       // 0x2A0
    uint8 usr_bit_depth;                   // 0x2A1
    uint8 pixel_depth;                     // 0x2A2
    uint8 channels;                        // 0x2A3
    uint8 usr_channels;                    // 0x2A4
    uint8 sig_bytes;                       // 0x2A5
    uint8 maximum_pixel_depth;             // 0x2A6
    uint8 transformed_pixel_depth;         // 0x2A7
    uint16 filler;                         // 0x2A8
    uint8 background_gamma_type;           // 0x2AA
    uint8 pad2ab;
    int32 background_gamma;                // 0x2AC
    png_color_16 background;               // 0x2B0
    png_color_16 background_1;             // 0x2BA
    uint8 pad2c4[4];
    png_flush_ptr output_flush_fn;         // 0x2C8
    uint32 flush_dist;                     // 0x2D0
    uint32 flush_rows;                     // 0x2D4
    int32 gamma_shift;                     // 0x2D8
    int32 screen_gamma;                    // 0x2DC
    uint8* gamma_table;                    // 0x2E0
    uint16** gamma_16_table;               // 0x2E8
    uint8* gamma_from_1;                   // 0x2F0
    uint8* gamma_to_1;                     // 0x2F8
    uint16** gamma_16_from_1;              // 0x300
    uint16** gamma_16_to_1;                // 0x308
    png_color_8 sig_bit;                   // 0x310
    png_color_8 shift;                     // 0x315
    uint8 pad31a[6];
    uint8* trans_alpha;                    // 0x320
    png_color_16* trans_color;             // 0x328
    uint8 pad330[8];
    png_read_status_ptr read_row_fn;       // 0x338
    png_write_status_ptr write_row_fn;     // 0x340
    png_progressive_info_ptr info_fn;      // 0x348
    png_progressive_row_ptr row_fn;        // 0x350
    png_progressive_end_ptr end_fn;        // 0x358
    uint8* save_buffer_ptr;                // 0x360
    uint8* save_buffer;                    // 0x368
    uint8* current_buffer_ptr;             // 0x370
    uint8* current_buffer;                 // 0x378
    size_t push_length;                    // 0x380
    size_t skip_length;                    // 0x384
    size_t save_buffer_size;               // 0x388
    uint32 save_buffer_max;                // 0x390 (u32 pair, INFERENSI)
    uint32 buffer_size;                    // 0x394
    size_t current_buffer_size;            // 0x398
    int32 process_mode;                    // 0x3A0
    int32 cur_palette;                     // 0x3A4
    uint8* palette_lookup;                 // 0x3A8
    uint8* quantize_index;                 // 0x3B0
    uint32 options;                        // 0x3C0
    char time_buffer[29];                  // 0x3C4
    uint8 pad3e1[3];
    uint32 free_me;                        // 0x3E4
    void* user_chunk_ptr;                  // 0x3E8
    png_user_chunk_ptr read_user_chunk_fn; // 0x3F0
    int32 unknown_default;                 // 0x3F8
    int32 num_chunk_list;                  // 0x3FC
    uint8* chunk_list;                     // 0x400
    uint8 rgb_to_gray_status;              // 0x408
    uint8 rgb_to_gray_coefficients_set;    // 0x409
    uint16 rgb_to_gray_red_coeff;          // 0x40A
    uint16 rgb_to_gray_green_coeff;        // 0x40C
    uint8 pad40e[2];
    uint32 mng_features_permitted;         // 0x410
    uint8 filter_type;                     // 0x414
    uint8 pad415[3];
    void* mem_ptr;                         // 0x418
    png_malloc_ptr malloc_fn;              // 0x420
    png_free_ptr free_fn;                  // 0x428
    uint8* big_row_buf;                    // 0x430
    uint8* quantize_sort;                  // 0x438
    int32* index_to_palette;               // 0x440
    uint8* palette_to_index;               // 0x448
    uint8 compression_type;                // 0x450
    uint8 pad451[3];
    uint32 user_width_max;                 // 0x454
    uint32 user_height_max;                // 0x458
    uint32 user_chunk_cache_max;           // 0x45C
    uint64 user_chunk_malloc_max;          // 0x460
    png_unknown_chunk unknown_chunk;       // 0x468
    size_t old_big_row_buf_size;           // 0x488
    uint8* read_buffer;                    // 0x490
    size_t read_buffer_size;               // 0x498
    uint32 IDAT_read_size;                 // 0x4A0
    uint32 io_state;                       // 0x4A4
    uint8* big_prev_row;                   // 0x4A8
    void* read_filter[4];                  // 0x4B0
    png_colorspace colorspace;             // 0x4D0
    uint8 pad51c[4];
};
VALIDATE_SIZE(png_struct_def, 0x520);
VALIDATE_OFFSET(png_struct_def, longjmp_fn, 0x100);
VALIDATE_OFFSET(png_struct_def, io_ptr, 0x140);
VALIDATE_OFFSET(png_struct_def, mode, 0x164);
VALIDATE_OFFSET(png_struct_def, transformations, 0x16C);
VALIDATE_OFFSET(png_struct_def, zstream, 0x178);
VALIDATE_OFFSET(png_struct_def, chunk_name, 0x250);
VALIDATE_OFFSET(png_struct_def, crc, 0x284);
VALIDATE_OFFSET(png_struct_def, sig_bytes, 0x2A5);
VALIDATE_OFFSET(png_struct_def, gamma_shift, 0x2D8);
VALIDATE_OFFSET(png_struct_def, gamma_table, 0x2E0);
VALIDATE_OFFSET(png_struct_def, sig_bit, 0x310);
VALIDATE_OFFSET(png_struct_def, options, 0x3C0);
VALIDATE_OFFSET(png_struct_def, time_buffer, 0x3C4);
VALIDATE_OFFSET(png_struct_def, free_me, 0x3E4);
VALIDATE_OFFSET(png_struct_def, chunk_list, 0x400);
VALIDATE_OFFSET(png_struct_def, rgb_to_gray_red_coeff, 0x40A);
VALIDATE_OFFSET(png_struct_def, user_chunk_malloc_max, 0x460);
VALIDATE_OFFSET(png_struct_def, colorspace, 0x4D0);

// png_info_def, 0x168 bytes. Offsets DWARF TERAMATI.
struct png_info_def {
    uint32 width;                          // 0x00
    uint32 height;                         // 0x04
    uint32 valid;                          // 0x08
    uint32 pad0c;
    size_t rowbytes;                       // 0x10
    png_color* palette;                    // 0x18
    uint16 num_palette;                    // 0x20
    uint16 num_trans;                      // 0x22
    uint8 bit_depth;                       // 0x24
    uint8 color_type;                      // 0x25
    uint8 compression_type;                // 0x26
    uint8 filter_type;                     // 0x27
    uint8 interlace_type;                  // 0x28
    uint8 channels;                        // 0x29
    uint8 pixel_depth;                     // 0x2A
    uint8 spare;                           // 0x2B
    uint8 signature[8];                    // 0x2C
    png_colorspace colorspace;             // 0x34
    char* iccp_name;                       // 0x80
    uint8* iccp_profile;                   // 0x88
    uint32 iccp_proflen;                   // 0x90
    int32 num_text;                        // 0x94
    int32 max_text;                        // 0x98
    uint32 pad9c;
    png_text* text;                        // 0xA0
    png_time mod_time;                     // 0xA8
    png_color_8 sig_bit;                   // 0xB0
    uint8 padb5[3];
    uint8* trans_alpha;                    // 0xB8
    png_color_16* trans_color;             // 0xC0
    uint8 pad_c8[2];
    png_color_16 background;               // 0xCA
    int32 x_offset;                        // 0xD4
    int32 y_offset;                        // 0xD8
    uint8 offset_unit_type;                // 0xDC
    uint8 pad_dd[3];
    int32 x_pixels_per_unit;               // 0xE0
    int32 y_pixels_per_unit;               // 0xE4
    uint8 phys_unit_type;                  // 0xE8
    uint8 pad_e9[3];
    uint32 num_exif;                       // 0xEC
    uint8* exif;                           // 0xF0
    uint8* eXIf_buf;                       // 0xF8
    uint16* hist;                          // 0x100
    char* pcal_purpose;                    // 0x108
    int32 pcal_X0;                         // 0x110
    int32 pcal_X1;                         // 0x114
    char* pcal_units;                      // 0x118
    char** pcal_params;                    // 0x120
    uint8 pcal_type;                       // 0x128
    uint8 pcal_nparams;                    // 0x129
    uint8 pad12a[2];
    uint32 free_me;                        // 0x12C
    png_unknown_chunk* unknown_chunks;     // 0x130
    int32 unknown_chunks_num;              // 0x138
    int32 pad13c;
    png_sPLT_t* splt_palettes;             // 0x140
    int32 splt_palettes_num;               // 0x148
    uint8 scal_unit;                       // 0x14C
    uint8 pad14d[3];
    char* scal_s_width;                    // 0x150
    char* scal_s_height;                   // 0x158
    uint8** row_pointers;                  // 0x160
};
VALIDATE_SIZE(png_info_def, 0x168);
VALIDATE_OFFSET(png_info_def, valid, 0x8);
VALIDATE_OFFSET(png_info_def, palette, 0x18);
VALIDATE_OFFSET(png_info_def, colorspace, 0x34);
VALIDATE_OFFSET(png_info_def, iccp_name, 0x80);
VALIDATE_OFFSET(png_info_def, text, 0xA0);
VALIDATE_OFFSET(png_info_def, trans_alpha, 0xB8);
VALIDATE_OFFSET(png_info_def, hist, 0x100);
VALIDATE_OFFSET(png_info_def, free_me, 0x12C);
VALIDATE_OFFSET(png_info_def, unknown_chunks, 0x130);
VALIDATE_OFFSET(png_info_def, row_pointers, 0x160);

// png_image / png_control: offsets TERAMATI from png_image_free{,_function}
// and png_image_error (opaque +0, error_buf +0x10, for_write bit0 and
// owned_file bit1 at +0x28, warning_or_error +0x20, message +0x24).
struct png_control {
    png_struct_def* png_ptr;   // 0x00
    png_info_def* info_ptr;    // 0x08
    uint8* error_buf;          // 0x10
    void* memory;              // 0x18
    size_t size;               // 0x20
    uint32 flags;              // 0x28: bit0 for_write, bit1 owned_file
    uint32 pad2c;
};
VALIDATE_SIZE(png_control, 0x30);

struct png_image {
    png_control* opaque;       // 0x00
    uint32 version;            // 0x08
    uint32 width;              // 0x0C
    uint32 height;             // 0x10
    uint32 format;             // 0x14
    uint32 flags;              // 0x18
    uint32 colormap_entries;   // 0x1C
    uint32 warning_or_error;   // 0x20
    char message[64];          // 0x24
};
VALIDATE_OFFSET(png_image, warning_or_error, 0x20);
VALIDATE_OFFSET(png_image, message, 0x24);

// ---------------------------------------------------------------------------
// Callee from other chunks / libc / zlib (extern; original addresses where
// known from the disassembly PLT targets).
// ---------------------------------------------------------------------------
extern "C" {
// TERAMATI: callers fall through into the next block, so the
// original assumes png_error never returns (longjmp/abort).
[[noreturn]] void png_error(png_struct_def* png_ptr, const char* msg); // 0x290434
void png_warning(png_struct_def* png_ptr, const char* msg);      // 0x223EE0
void png_benign_error(png_struct_def* png_ptr, const char* msg);
void png_chunk_report(png_struct_def* png_ptr, const char* msg, int32 level);
void* png_malloc(png_struct_def* png_ptr, size_t size);          // 0x21B8E0
void* png_malloc_warn(png_struct_def* png_ptr, size_t size);
void* png_malloc_base(png_struct_def* png_ptr, size_t size);
void* png_calloc(png_struct_def* png_ptr, size_t size);          // 0x227040
void png_free(png_struct_def* png_ptr, void* ptr);               // 0x22CD20
void png_set_error_fn(png_struct_def* png_ptr, void* error_ptr,
                      png_error_fn error_fn, png_error_fn warning_fn);
void png_set_mem_fn(png_struct_def* png_ptr, void* mem_ptr,
                    png_malloc_ptr malloc_fn, png_free_ptr free_fn);
size_t png_safecat(char* buffer, size_t buffer_size, size_t pos,
                   const char* string);                          // 0x222B70
const char* png_format_number(char* start, char* end, int32 format,
                              int32 number);
[[noreturn]] void png_fixed_error();
int32 png_safe_execute(png_image* image, int32 (*function)(png_image*),
                       png_image* arg);                          // 0x22DB70
void png_destroy_read_struct(png_struct_def** png_ptr_ptr,
                             png_info_def** info_ptr_ptr,
                             png_info_def** end_info_ptr_ptr);   // 0x21D450
void png_destroy_write_struct(png_struct_def** png_ptr_ptr,
                              png_info_def** info_ptr_ptr);      // 0x21EB20
void png_save_uint_32(uint8* buf, uint32 i);
// zlib
uint64 crc32(uint64 crc, const uint8* buf, uint32 len);
uint64 adler32(uint64 adler, const uint8* buf, uint32 len);
int32 inflateReset(png_zstream* strm);
} // extern "C"

// ---------------------------------------------------------------------------
// The 65 functions of this chunk (C linkage, original addresses noted).
// ---------------------------------------------------------------------------
extern "C" {
void png_set_sig_bytes(png_struct_def* png_ptr, int32 num_bytes); // 0x28B724
int32 png_sig_cmp(const uint8* sig, size_t start, size_t num_to_check); // 0x28B750
void* png_zalloc(void* png_ptr, uint32 items, uint32 size);       // 0x28B7A4
void png_zfree(void* png_ptr, void* ptr);                         // 0x28B7E8
void png_reset_crc(png_struct_def* png_ptr);                      // 0x28B7EC
void png_calculate_crc(png_struct_def* png_ptr, const uint8* ptr,
                       size_t length);                            // 0x28B81C
int32 png_user_version_check(png_struct_def* png_ptr,
                             const char* user_png_ver);           // 0x28B89C
png_struct_def* png_create_png_struct(const char* user_png_ver,
                                      void* error_ptr,
                                      png_error_fn error_fn,
                                      png_error_fn warning_fn,
                                      void* mem_ptr,
                                      png_malloc_ptr malloc_fn,
                                      png_free_ptr free_fn);      // 0x28B9C8
png_info_def* png_create_info_struct(png_struct_def* png_ptr);    // 0x28BB34
void png_destroy_info_struct(png_struct_def* png_ptr,
                             png_info_def** info_ptr_ptr);        // 0x28BB7C
void png_free_data(png_struct_def* png_ptr, png_info_def* info_ptr,
                   uint32 free_mask, int32 num);                  // 0x28BBE4
void png_info_init_3(png_info_def** info_ptr_ptr, size_t png_info_struct_size); // 0x28C028
void png_data_freer(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32 freer, uint32 mask);                    // 0x28C084
void* png_get_io_ptr(png_struct_def* png_ptr);                    // 0x28C0CC
void png_init_io(png_struct_def* png_ptr, void* fp);              // 0x28C0D8
void png_save_int_32(uint8* buf, int32 i);                        // 0x28C0E4
// TERAMATI disasm 0x28C0E8: hanya dua argumen (buffer, ptime);
// tidak ada png_ptr. Wrapper 0x28C314 memanggilnya dengan
// x0=png_ptr+0x3C4 (time_buffer), x1=ptime apa adanya.
int32 png_convert_to_rfc1123_buffer(char* buffer,
                                    const png_time* ptime);       // 0x28C0E8
const char* png_convert_to_rfc1123(png_struct_def* png_ptr,
                                   const png_time* ptime);        // 0x28C314
const char* png_get_copyright(png_struct_def* png_ptr);           // 0x28C35C
const char* png_get_libpng_ver(png_struct_def* png_ptr);          // 0x28C368
const char* png_get_header_ver(png_struct_def* png_ptr);          // 0x28C374
const char* png_get_header_version(png_struct_def* png_ptr);      // 0x28C380
void png_build_grayscale_palette(int32 bit_depth, png_color* palette); // 0x28C38C
int32 png_handle_as_unknown(png_struct_def* png_ptr,
                            const uint8* chunk_name);             // 0x28C468
int32 png_chunk_unknown_handling(png_struct_def* png_ptr,
                                 uint32 chunk_name);              // 0x28C4BC
int32 png_reset_zstream(png_struct_def* png_ptr);                 // 0x28C530
uint32 png_access_version_number();                               // 0x28C544
void png_zstream_error(png_struct_def* png_ptr, int32 err);       // 0x28C54C
void png_colorspace_set_gamma(png_struct_def* png_ptr,
                              png_colorspace* colorspace,
                              int32 gamma);                       // 0x28C588
void png_colorspace_sync_info(png_struct_def* png_ptr,
                              png_info_def* info_ptr);            // 0x28C6B4
void png_colorspace_sync(png_struct_def* png_ptr,
                         png_info_def* info_ptr);                 // 0x28C714
int32 png_colorspace_set_chromaticities(png_struct_def* png_ptr,
                                        png_colorspace* colorspace,
                                        const png_xy* xy,
                                        int32 check);             // 0x28C7B4
int32 png_colorspace_check_xy(png_XYZ* XYZ, const png_xy* xy);    // 0x28C8F4
int32 png_colorspace_set_endpoints(png_struct_def* png_ptr,
                                   png_colorspace* colorspace,
                                   const png_XYZ* XYZ,
                                   int32 check);                  // 0x28CFF8
int32 png_colorspace_set_sRGB(png_struct_def* png_ptr,
                              png_colorspace* colorspace,
                              int32 intent);                      // 0x28D4B8
void png_icc_profile_error(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           int64 value, const char* errmsg);      // 0x28D664
int32 png_colorspace_endpoints_match(const png_xy* xy1, const png_xy* xy2,
                                     int32 delta);                // 0x28D8E0
int32 png_icc_check_length(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           uint32 length);                        // 0x28D9F0
int32 png_icc_check_header(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           uint32 length, const uint8* profile,
                           int32 color_type);                     // 0x28DA54
int32 png_icc_check_tag_table(png_struct_def* png_ptr,
                              png_colorspace* colorspace, const char* name,
                              uint32 length, const uint8* profile); // 0x28DD60
void png_icc_set_sRGB(png_struct_def* png_ptr, png_colorspace* colorspace,
                      const uint8* profile, uint32 adler);        // 0x28DE58
int32 png_colorspace_set_ICC(png_struct_def* png_ptr,
                             png_colorspace* colorspace, const char* name,
                             uint32 length, const uint8* profile,
                             int32 color_type);                   // 0x28E020
void png_colorspace_set_rgb_coefficients(png_struct_def* png_ptr); // 0x28E0E0
int32 png_muldiv(int32* res, int32 a, int32 b, int32 c);          // 0x28E2B8
void png_check_IHDR(png_struct_def* png_ptr, uint32 width, uint32 height,
                    int32 bit_depth, int32 color_type, int32 interlace_type,
                    int32 compression_type, int32 filter_type);   // 0x28E330
int32 png_check_fp_number(const char* string, size_t size, int32* statep,
                          size_t* wherep);                        // 0x28E57C
int32 png_check_fp_string(const char* string, size_t size);       // 0x28E698
void png_ascii_from_fp(png_struct_def* png_ptr, char* ascii, size_t size,
                       double fp, uint32 precision);              // 0x28E6F8
void png_ascii_from_fixed(png_struct_def* png_ptr, char* ascii, size_t size,
                          int32 fixed);                           // 0x28ED70
int32 png_fixed(double fp);                                       // 0x28EFB0
int32 png_muldiv_warn(png_struct_def* png_ptr, int32 a, int32 b,
                      int32 c);                                   // 0x28EFF8
int32 png_reciprocal(int32 a);                                    // 0x28F078
int32 png_gamma_significant(int32 gamma);                         // 0x28F0B8
int32 png_reciprocal2(int32 a, int32 b);                          // 0x28F0D4
int32 png_gamma_8bit_correct(int32 value, int32 gamma);           // 0x28F130
int32 png_gamma_16bit_correct(int32 value, int32 gamma);          // 0x28F184
int32 png_gamma_correct(png_struct_def* png_ptr, int32 value,
                        int32 gamma);                             // 0x28F1DC
void png_destroy_gamma_table(png_struct_def* png_ptr);            // 0x28F284
void png_build_gamma_table(png_struct_def* png_ptr, int32 bit_depth); // 0x28F3D0
void png_build_16bit_table(png_struct_def* png_ptr, uint16*** table,
                           int32 gamma_shift, int32 gamma);       // 0x28FC98
int32 png_set_option(png_struct_def* png_ptr, int32 option,
                     int32 onoff);                                // 0x28FF24
void png_image_free(png_image* image);                            // 0x28FF74
int32 png_image_free_function(png_image* image);                  // 0x28FFBC
int32 png_image_error(png_image* image, const char* message);     // 0x290070
int32 png_xy_from_XYZ(png_xy* xy, const png_XYZ* XYZ);            // 0x2900E0
} // extern "C"
