#pragma once

// L14_libpng chunk: 50 functions from libpng pngrutil.c (assignment
// gtasa-lib-work/assign/L14_libpng.txt), reversed from libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
//
// TERAMATI: DWARF path claims RWMBR/SDK/tool/png/lpng1012/pngrutil.c but the
// code is libpng 1.6.x (png_colorspace_*, png_icc_*, chunk cache, short
// png_chunk_error reason strings). Upstream used only as logic reference;
// behaviour follows the disassembly, quirks included.
// TERAMATI: all 50 functions use C linkage (mangled name == plain name).
// BELUM TERBUKTI: nothing here is device-verified; status is `reversed` max.
//
// NOTE for the integrator: types carry an L14 prefix so this header can sit
// next to the other libpng chunk headers (L12/L13/L15...) without clashing;
// layouts are the full DWARF layouts of png_struct_def/png_info_def.

#include <cstddef>

#include "../../core/Types.h"

// ---------------------------------------------------------------------------
// Small value types (DWARF layouts).
// ---------------------------------------------------------------------------

struct L14PngColor { // png_color, 3 bytes
    uint8 red;
    uint8 green;
    uint8 blue;
};
VALIDATE_SIZE(L14PngColor, 0x3);

struct L14PngColor8 { // png_color_8, 5 bytes
    uint8 red;
    uint8 green;
    uint8 blue;
    uint8 gray;
    uint8 alpha;
};
VALIDATE_SIZE(L14PngColor8, 0x5);

struct L14PngColor16 { // png_color_16, 10 bytes
    uint16 index;
    uint16 red;
    uint16 green;
    uint16 blue;
    uint16 gray;
};
VALIDATE_SIZE(L14PngColor16, 0xA);

struct L14PngTime { // png_time, 8 bytes
    uint16 year;
    uint8 month;
    uint8 day;
    uint8 hour;
    uint8 minute;
    uint8 second;
};
VALIDATE_SIZE(L14PngTime, 0x8);

struct L14PngText { // png_text, 0x38 bytes
    int32 compression; // 0x00
    uint8 pad04[4];
    const char* key; // 0x08
    const char* text; // 0x10
    std::size_t text_length; // 0x18
    std::size_t itxt_length; // 0x20
    const char* lang; // 0x28
    const char* lang_key; // 0x30
};
VALIDATE_SIZE(L14PngText, 0x38);

struct L14PngSPLTEntry { // png_sPLT_entry, 10 bytes
    uint16 red;
    uint16 green;
    uint16 blue;
    uint16 alpha;
    uint16 frequency;
};
VALIDATE_SIZE(L14PngSPLTEntry, 0xA);

struct L14PngSPLT { // png_sPLT_t, 0x20 bytes
    char* name; // 0x00
    uint8 depth; // 0x08
    uint8 pad09[7];
    L14PngSPLTEntry* entries; // 0x10
    int32 nentries; // 0x18
    uint8 pad1c[4];
};
VALIDATE_SIZE(L14PngSPLT, 0x20);

struct L14PngRowInfo { // png_row_info, 0x18 bytes
    uint32 width; // 0x00
    uint8 pad04[4];
    std::size_t rowbytes; // 0x08
    uint8 color_type; // 0x10
    uint8 bit_depth; // 0x11
    uint8 channels; // 0x12
    uint8 pixel_depth; // 0x13
    uint8 pad14[4];
};
VALIDATE_SIZE(L14PngRowInfo, 0x18);
VALIDATE_OFFSET(L14PngRowInfo, pixel_depth, 0x13);

struct L14ZStream { // z_stream, 0x70 bytes
    const uint8* next_in; // 0x00
    uint32 avail_in; // 0x08
    uint8 pad0c[4];
    std::size_t total_in; // 0x10
    uint8* next_out; // 0x18
    uint32 avail_out; // 0x20
    uint8 pad24[4];
    std::size_t total_out; // 0x28
    char* msg; // 0x30
    void* state; // 0x38
    void* zalloc; // 0x40
    void* zfree; // 0x48
    void* opaque; // 0x50
    int32 data_type; // 0x58
    uint8 pad5c[4];
    std::size_t adler; // 0x60
    std::size_t reserved; // 0x68
};
VALIDATE_SIZE(L14ZStream, 0x70);
VALIDATE_OFFSET(L14ZStream, msg, 0x30);

struct L14PngUnknownChunk { // png_unknown_chunk, 0x20 bytes
    char name[5]; // 0x00
    uint8 pad05[3];
    uint8* data; // 0x08
    std::size_t size; // 0x10
    uint8 location; // 0x18
    uint8 pad19[7];
};
VALIDATE_SIZE(L14PngUnknownChunk, 0x20);

struct L14PngColorspace { // png_colorspace, 0x4c bytes
    int32 gamma; // 0x00 (png_fixed_point)
    int32 end_points_xy[8]; // 0x04 (png_xy: red,green,blue,white x/y)
    int32 end_points_XYZ[9]; // 0x24
    uint16 rendering_intent; // 0x48
    uint16 flags; // 0x4a
};
VALIDATE_SIZE(L14PngColorspace, 0x4c);
VALIDATE_OFFSET(L14PngColorspace, flags, 0x4a);

// ---------------------------------------------------------------------------
// png_struct_def (DWARF size 0x520). Only members this chunk touches are
// named; the rest is padding at the DWARF offsets.
// ---------------------------------------------------------------------------

struct L14PngStruct {
    uint8 pad000[0x160];
    uint8 user_transform_depth; // 0x160
    uint8 user_transform_channels; // 0x161
    uint8 pad162[2];
    uint32 mode; // 0x164
    uint32 flags; // 0x168
    uint32 transformations; // 0x16c
    uint32 zowner; // 0x170
    uint8 pad174[4];
    L14ZStream zstream; // 0x178
    uint8 pad1e8[0x230 - 0x1e8];
    uint32 width; // 0x230
    uint32 height; // 0x234
    uint32 num_rows; // 0x238
    uint32 usr_width; // 0x23c
    std::size_t rowbytes; // 0x240
    uint32 iwidth; // 0x248
    uint32 row_number; // 0x24c
    uint32 chunk_name; // 0x250
    uint8 pad254[4];
    uint8* prev_row; // 0x258
    uint8* row_buf; // 0x260
    uint8* try_row; // 0x268
    uint8* tst_row; // 0x270
    std::size_t info_rowbytes; // 0x278
    uint32 idat_size; // 0x280
    uint32 crc; // 0x284
    L14PngColor* palette; // 0x288
    uint16 num_palette; // 0x290
    uint8 pad292[2];
    int32 num_palette_max; // 0x294
    uint16 num_trans; // 0x298
    uint8 compression; // 0x29a
    uint8 filter; // 0x29b
    uint8 interlaced; // 0x29c
    uint8 pass; // 0x29d
    uint8 do_filter; // 0x29e
    uint8 color_type; // 0x29f
    uint8 bit_depth; // 0x2a0
    uint8 usr_bit_depth; // 0x2a1
    uint8 pixel_depth; // 0x2a2
    uint8 channels; // 0x2a3
    uint8 usr_channels; // 0x2a4
    uint8 sig_bytes; // 0x2a5
    uint8 maximum_pixel_depth; // 0x2a6
    uint8 transformed_pixel_depth; // 0x2a7
    uint16 filler; // 0x2a8
    uint8 pad2aa[6];
    L14PngColor16 background; // 0x2b0
    uint8 pad2ba[0x310 - 0x2ba];
    L14PngColor8 sig_bit; // 0x310
    L14PngColor8 shift; // 0x315
    uint8 pad31a[6];
    uint8* trans_alpha; // 0x320
    L14PngColor16 trans_color; // 0x328
    uint8 pad332[0x3e4 - 0x332];
    uint32 free_me; // 0x3e4
    uint8 pad3e8[8]; // user_chunk_ptr 0x3e8
    int32 (*read_user_chunk_fn)(L14PngStruct*, L14PngUnknownChunk*); // 0x3f0
    int32 unknown_default; // 0x3f8
    uint32 num_chunk_list; // 0x3fc
    uint8* chunk_list; // 0x400
    uint8 pad408[0xc]; // rgb_to_gray_* / mng_features_permitted
    uint8 filter_type; // 0x414
    uint8 pad415[0x430 - 0x415];
    uint8* big_row_buf; // 0x430
    uint8 pad438[0x450 - 0x438];
    uint8 compression_type; // 0x450
    uint8 pad451[3];
    uint32 user_width_max; // 0x454
    uint32 user_height_max; // 0x458
    uint32 user_chunk_cache_max; // 0x45c
    uint8 pad460[0]; // (alignment)
    std::size_t user_chunk_malloc_max; // 0x460
    L14PngUnknownChunk unknown_chunk; // 0x468
    std::size_t old_big_row_buf_size; // 0x488
    uint8* read_buffer; // 0x490
    std::size_t read_buffer_size; // 0x498
    uint32 IDAT_read_size; // 0x4a0
    uint32 io_state; // 0x4a4
    uint8* big_prev_row; // 0x4a8
    void (*read_filter[4])(L14PngRowInfo*, uint8*, const uint8*); // 0x4b0
    L14PngColorspace colorspace; // 0x4d0
    uint8 pad51c[4];
};
VALIDATE_SIZE(L14PngStruct, 0x520);
VALIDATE_OFFSET(L14PngStruct, mode, 0x164);
VALIDATE_OFFSET(L14PngStruct, zstream, 0x178);
VALIDATE_OFFSET(L14PngStruct, width, 0x230);
VALIDATE_OFFSET(L14PngStruct, rowbytes, 0x240);
VALIDATE_OFFSET(L14PngStruct, chunk_name, 0x250);
VALIDATE_OFFSET(L14PngStruct, num_trans, 0x298);
VALIDATE_OFFSET(L14PngStruct, color_type, 0x29f);
VALIDATE_OFFSET(L14PngStruct, sig_bit, 0x310);
VALIDATE_OFFSET(L14PngStruct, trans_color, 0x328);
VALIDATE_OFFSET(L14PngStruct, read_user_chunk_fn, 0x3f0);
VALIDATE_OFFSET(L14PngStruct, big_row_buf, 0x430);
VALIDATE_OFFSET(L14PngStruct, user_chunk_cache_max, 0x45c);
VALIDATE_OFFSET(L14PngStruct, unknown_chunk, 0x468);
VALIDATE_OFFSET(L14PngStruct, read_buffer, 0x490);
VALIDATE_OFFSET(L14PngStruct, read_filter, 0x4b0);
VALIDATE_OFFSET(L14PngStruct, colorspace, 0x4d0);

// ---------------------------------------------------------------------------
// png_info_def (DWARF size 0x168).
// ---------------------------------------------------------------------------

struct L14PngInfo {
    uint32 width; // 0x00
    uint32 height; // 0x04
    uint32 valid; // 0x08
    uint8 pad0c[4];
    std::size_t rowbytes; // 0x10
    L14PngColor* palette; // 0x18
    uint16 num_palette; // 0x20
    uint16 num_trans; // 0x22
    uint8 bit_depth; // 0x24
    uint8 color_type; // 0x25
    uint8 compression_type; // 0x26
    uint8 filter_type; // 0x27
    uint8 interlace_type; // 0x28
    uint8 channels; // 0x29
    uint8 pixel_depth; // 0x2a
    uint8 spare_byte; // 0x2b
    uint8 signature[8]; // 0x2c
    L14PngColorspace colorspace; // 0x34
    char* iccp_name; // 0x80
    uint8* iccp_profile; // 0x88
    uint32 iccp_proflen; // 0x90
    int32 num_text; // 0x94
    int32 max_text; // 0x98
    uint8 pad9c[4];
    L14PngText* text; // 0xa0
    L14PngTime mod_time; // 0xa8
    L14PngColor8 sig_bit; // 0xb0
    uint8 padb5[3];
    uint8* trans_alpha; // 0xb8
    L14PngColor16 trans_color; // 0xc0
    L14PngColor16 background; // 0xca
    uint8 padd4[0]; // (alignment)
    int32 x_offset; // 0xd4
    int32 y_offset; // 0xd8
    uint8 offset_unit_type; // 0xdc
    uint8 padde[3];
    uint32 x_pixels_per_unit; // 0xe0
    uint32 y_pixels_per_unit; // 0xe4
    uint8 phys_unit_type; // 0xe8
    uint8 pade9[3];
    int32 num_exif; // 0xec
    uint8* exif; // 0xf0
    uint8* eXIf_buf; // 0xf8
    uint16* hist; // 0x100
    char* pcal_purpose; // 0x108
    int32 pcal_X0; // 0x110
    int32 pcal_X1; // 0x114
    char* pcal_units; // 0x118
    char** pcal_params; // 0x120
    uint8 pcal_type; // 0x128
    uint8 pcal_nparams; // 0x129
    uint8 pad12a[2];
    uint32 free_me; // 0x12c
    L14PngUnknownChunk* unknown_chunks; // 0x130
    int32 unknown_chunks_num; // 0x138
    uint8 pad13c[4];
    L14PngSPLT* splt_palettes; // 0x140
    int32 splt_palettes_num; // 0x148
    uint8 scal_unit; // 0x14c
    uint8 pad14d[3];
    char* scal_s_width; // 0x150
    char* scal_s_height; // 0x158
    uint8** row_pointers; // 0x160
};
VALIDATE_SIZE(L14PngInfo, 0x168);
VALIDATE_OFFSET(L14PngInfo, valid, 0x8);
VALIDATE_OFFSET(L14PngInfo, signature, 0x2c);
VALIDATE_OFFSET(L14PngInfo, colorspace, 0x34);
VALIDATE_OFFSET(L14PngInfo, iccp_name, 0x80);
VALIDATE_OFFSET(L14PngInfo, mod_time, 0xa8);
VALIDATE_OFFSET(L14PngInfo, background, 0xca);
VALIDATE_OFFSET(L14PngInfo, x_offset, 0xd4);
VALIDATE_OFFSET(L14PngInfo, eXIf_buf, 0xf8);
VALIDATE_OFFSET(L14PngInfo, free_me, 0x12c);
VALIDATE_OFFSET(L14PngInfo, row_pointers, 0x160);

// ---------------------------------------------------------------------------
// Externals (other libpng/zlib chunks). Signatures INFERENSI from call sites.
// TERAMATI: png_error/png_chunk_error never return in the original
// (definitions in L18PngRead.cpp: png_error 0x290434 ends in png_longjmp,
// png_chunk_error 0x290e48 ends in png_error); callers here fall through
// or `return` only as unreachable guard. Host tests stub them throwing.
// ---------------------------------------------------------------------------

extern "C" {

[[noreturn]] void png_error(L14PngStruct* png_ptr, const char* message);
[[noreturn]] void png_chunk_error(L14PngStruct* png_ptr, const char* message);
void png_chunk_benign_error(L14PngStruct* png_ptr, const char* message);
void png_chunk_warning(L14PngStruct* png_ptr, const char* message);
void png_warning(L14PngStruct* png_ptr, const char* message);
void png_app_warning(L14PngStruct* png_ptr, const char* message);
void png_read_data(L14PngStruct* png_ptr, uint8* data, std::size_t length);
void png_calculate_crc(L14PngStruct* png_ptr, const uint8* data,
                       std::size_t length);
void png_reset_crc(L14PngStruct* png_ptr);
int png_sig_cmp(const uint8* sig, std::size_t start, std::size_t num_to_check);
void* png_malloc_base(L14PngStruct* png_ptr, std::size_t size);
void* png_malloc(L14PngStruct* png_ptr, std::size_t size);
void* png_malloc_warn(L14PngStruct* png_ptr, std::size_t size);
void* png_calloc(L14PngStruct* png_ptr, std::size_t size);
void png_free(L14PngStruct* png_ptr, void* ptr);
void png_free_data(L14PngStruct* png_ptr, L14PngInfo* info_ptr, uint32 mask,
                   int num);
int png_zstream_error(L14PngStruct* png_ptr, int ret);
char* png_safecat(char* buffer, std::size_t bufsize, std::size_t pos,
                  const char* string);
int png_check_fp_number(const char* string, std::size_t size, int* statep,
                        std::size_t* whereami);
void png_init_read_transformations(L14PngStruct* png_ptr);

void png_colorspace_sync(L14PngStruct* png_ptr, L14PngInfo* info_ptr);
void png_colorspace_set_gamma(L14PngStruct* png_ptr,
                              L14PngColorspace* colorspace, int32 gamma);
void png_colorspace_set_sRGB(L14PngStruct* png_ptr,
                             L14PngColorspace* colorspace, int intent);
void png_colorspace_set_chromaticities(L14PngStruct* png_ptr,
                                       L14PngColorspace* colorspace,
                                       const int32* xy, int from_cHRM);
int png_icc_check_length(L14PngStruct* png_ptr, L14PngColorspace* colorspace,
                         const char* name, uint32 profile_length);
int png_icc_check_header(L14PngStruct* png_ptr, L14PngColorspace* colorspace,
                         const char* name, uint32 profile_length,
                         const uint8* profile, int color_type);
int png_icc_check_tag_table(L14PngStruct* png_ptr,
                            L14PngColorspace* colorspace, const char* name,
                            uint32 profile_length, const uint8* profile);
void png_icc_set_sRGB(L14PngStruct* png_ptr, L14PngColorspace* colorspace,
                      const uint8* profile, std::size_t profile_length);

void png_set_IHDR(L14PngStruct* png_ptr, L14PngInfo* info_ptr, uint32 width,
                  uint32 height, int bit_depth, int color_type,
                  int interlace_type, int compression_type, int filter_type);
void png_set_PLTE(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const L14PngColor* palette, int num_palette);
void png_set_sBIT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const L14PngColor8* sig_bit);
void png_set_tRNS(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const uint8* trans_alpha, int num_trans,
                  const L14PngColor16* trans_color);
void png_set_bKGD(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const L14PngColor16* background);
void png_set_hIST(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const uint16* hist);
void png_set_pHYs(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  uint32 res_x, uint32 res_y, int unit_type);
void png_set_oFFs(L14PngStruct* png_ptr, L14PngInfo* info_ptr, int32 offset_x,
                  int32 offset_y, int unit_type);
void png_set_pCAL(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const char* purpose, int32 X0, int32 X1, int type,
                  int nparams, const char* units, char** params);
void png_set_sCAL_s(L14PngStruct* png_ptr, L14PngInfo* info_ptr, int unit,
                    const char* width, const char* height);
void png_set_tIME(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const L14PngTime* mod_time);
int png_set_text_2(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                   const L14PngText* text_ptr, int num_text);
void png_set_sPLT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                  const L14PngSPLT* palette, int num_palette);
void png_set_eXIf_1(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                    int32 num_exif, uint8* exif);
void png_set_unknown_chunks(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                            const L14PngUnknownChunk* unknowns, int num);

int inflate(L14ZStream* strm, int flush);
int inflateReset(L14ZStream* strm);
int inflateInit_(L14ZStream* strm, const char* version, int stream_size);

// ---------------------------------------------------------------------------
// The 50 functions of this chunk (assignment order).
// ---------------------------------------------------------------------------

uint32 png_get_uint_31(L14PngStruct* png_ptr, const uint8* buf);
uint32 png_get_uint_32(const uint8* buf);
int32 png_get_int_32(const uint8* buf);
uint16 png_get_uint_16(const uint8* buf);
void png_read_sig(L14PngStruct* png_ptr, L14PngInfo* info_ptr);
uint32 png_read_chunk_header(L14PngStruct* png_ptr);
void png_check_chunk_name(L14PngStruct* png_ptr, uint32 chunk_name);
void png_check_chunk_length(L14PngStruct* png_ptr, uint32 length);
void png_crc_read(L14PngStruct* png_ptr, uint8* buf, uint32 length);
int png_crc_finish(L14PngStruct* png_ptr, uint32 skip);
int png_crc_error(L14PngStruct* png_ptr);
void png_handle_IHDR(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_PLTE(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_IEND(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_gAMA(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_sBIT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_cHRM(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_sRGB(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_iCCP(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
int png_inflate_claim(L14PngStruct* png_ptr, uint32 owner);
int png_inflate_read(L14PngStruct* png_ptr, uint8* read_buffer,
                     uint32* chunk_bytes, uint8* next_out,
                     std::size_t* out_size, int finish);
void png_handle_sPLT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_tRNS(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_bKGD(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_eXIf(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_hIST(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_pHYs(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_oFFs(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_pCAL(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_sCAL(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_tIME(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_tEXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_zTXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
int png_decompress_chunk(L14PngStruct* png_ptr, uint32 chunklength,
                         std::size_t prefix_size, std::size_t* newlength);
void png_handle_iTXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length);
void png_handle_unknown(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                        uint32 length, int keep);
int png_cache_unknown_chunk(L14PngStruct* png_ptr, uint32 length);
void png_combine_row(L14PngStruct* png_ptr, uint8* dp, int display);
void png_do_read_interlace(L14PngRowInfo* row_info, uint8* row, int pass,
                           uint32 transformations);
void png_read_filter_row(L14PngStruct* png_ptr, L14PngRowInfo* row_info,
                         uint8* row, const uint8* prev_row, int filter);
void png_read_IDAT_data(L14PngStruct* png_ptr, uint8* output,
                        std::size_t avail_out);
void png_read_finish_IDAT(L14PngStruct* png_ptr);
void png_read_finish_row(L14PngStruct* png_ptr);
void png_read_start_row(L14PngStruct* png_ptr);
int png_inflate(L14PngStruct* png_ptr, uint32 owner, const uint8* input,
                std::size_t* input_size, uint8* output,
                std::size_t* output_size);
void png_read_filter_row_sub(L14PngRowInfo* row_info, uint8* row,
                             const uint8* prev_row);
void png_read_filter_row_up(L14PngRowInfo* row_info, uint8* row,
                            const uint8* prev_row);
void png_read_filter_row_avg(L14PngRowInfo* row_info, uint8* row,
                             const uint8* prev_row);
void png_read_filter_row_paeth_1byte_pixel(L14PngRowInfo* row_info,
                                           uint8* row,
                                           const uint8* prev_row);
void png_read_filter_row_paeth_multibyte_pixel(L14PngRowInfo* row_info,
                                               uint8* row,
                                               const uint8* prev_row);

} // extern "C"
