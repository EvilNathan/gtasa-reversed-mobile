#pragma once

#include "../../core/Types.h"

#include <cstddef>

// L13_libpng: pngget.c getters (65 functions, 0x2915A8..0x292670)
// of the bundled libpng (DWARF path RWMBR/SDK/tool/png/lpng1012/
// pngget.c; the code itself is the later 1.6-style pngget, e.g.
// png_get_eXIf_1 / png_color_info valid bits, TERAMATI in the
// disassembly of libGTASA.so SHA-256 ab39a4ce...073355).
// Status: reversed, NOT verified on device.
// Claims TERAMATI (disassembly/DWARF/relocations) unless marked
// INFERENSI (field names from upstream libpng, offsets TERAMATI)
// or BELUM TERBUKTI.
//
// Integration note: png_struct_def/png_info_def/png_color here
// duplicate the partial definitions in game/Renderer/RtPng.h
// (same size/offsets); do not include both headers in one TU.
// RtPng.cpp declares png_get_IHDR/png_get_PLTE/png_get_tRNS as
// returning void; the originals return png_uint_32 (TERAMATI,
// w0 = PNG_INFO_* bit). C linkage makes the mangling identical;
// the definitions here use the true return type. png_get_valid
// matches RtPng.cpp exactly.
//
// Quirks preserved (TERAMATI, details in the .cpp):
// - png_get_io_state / png_get_io_chunk_type dereference
//   png_ptr with NO null check.
// - png_get_PLTE dereferences num_palette and png_get_eXIf_1
//   dereferences num_exif with no null check (the other output
//   pointer is checked). png_get_sCAL{,_fixed,_s} check no
//   output pointer at all.
// - png_get_gAMA{,_fixed} / png_get_cHRM{,_XYZ}{,_fixed} test
//   bits 0/1 of the u16 at info+0x7E (color_info valid,
//   INFERENSI name), not info->valid at +0x08. (png_set_cHRM
//   ORs 0x10 into that same u16; semantics BELUM TERBUKTI.)
// - png_get_pixel_aspect_ratio / png_get_{x,y}_offset_inches
//   return float (s0), not double.
// - png_get_{x,y}_offset_inches_fixed tail-calls
//   png_muldiv_warn even for null png/info (offset 0).
// - png_get_pHYs{,_dpi} return 0 when all three outputs are
//   null, PNG_INFO_pHYs (0x80) otherwise (when valid).
// - png_get_tRNS can store trans_color yet return 0 (palette
//   image, trans_alpha and num_trans both null).

struct png_color { // png.h, DWARF size 0x03
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
};
VALIDATE_SIZE(png_color, 0x3);

struct png_color_16 { // png.h, size 0x0A (INFERENSI names)
    uint16 index; // 0x00
    uint16 red;   // 0x02
    uint16 green; // 0x04
    uint16 blue;  // 0x06
    uint16 gray;  // 0x08
};
VALIDATE_SIZE(png_color_16, 0xA);

struct png_color_8 { // png.h sig_bit, size 0x05
    uint8 gray;
    uint8 red;
    uint8 green;
    uint8 blue;
    uint8 alpha;
};
VALIDATE_SIZE(png_color_8, 0x5);

struct png_time { // png.h, 7 bytes used, padded to 8 in info
    uint16 year;
    uint8 month;
    uint8 day;
    uint8 hour;
    uint8 minute;
    uint8 second;
};

struct png_text;
struct png_sPLT_t;
struct png_unknown_chunk;

// pnginfo.h:55 png_info_def, DWARF size 0x168. Member names
// INFERENSI (upstream libpng 1.6 pnginfo.h); every offset below
// is TERAMATI from a load/store in this chunk (or RtPng).
struct png_info_def {
    uint32 width;  // 0x00
    uint32 height; // 0x04
    uint32 valid;  // 0x08 PNG_INFO_* bits
    uint8 pad0C[0x4];
    std::size_t rowbytes;   // 0x10
    png_color* palette;     // 0x18
    uint16 num_palette;     // 0x20
    uint16 num_trans;       // 0x22
    uint8 bit_depth;        // 0x24
    uint8 color_type;       // 0x25
    uint8 compression_type; // 0x26
    uint8 filter_type;      // 0x27
    uint8 interlace_type;   // 0x28
    uint8 channels;         // 0x29
    uint8 pixel_depth;      // 0x2A (INFERENSI, untouched here)
    uint8 spare_byte;       // 0x2B (INFERENSI, untouched here)
    uint8 signature[8];     // 0x2C
    int32 gamma_fixed;      // 0x34 color_info begins (INFERENSI)
    int32 x_red;            // 0x38
    int32 y_red;            // 0x3C
    int32 x_green;          // 0x40
    int32 y_green;          // 0x44
    int32 x_blue;           // 0x48
    int32 y_blue;           // 0x4C
    int32 x_white;          // 0x50
    int32 y_white;          // 0x54
    int32 red_X;            // 0x58
    int32 red_Y;            // 0x5C
    int32 red_Z;            // 0x60
    int32 green_X;          // 0x64
    int32 green_Y;          // 0x68
    int32 green_Z;          // 0x6C
    int32 blue_X;           // 0x70
    int32 blue_Y;           // 0x74
    int32 blue_Z;           // 0x78
    uint16 rendering_intent; // 0x7C (sRGB intent, u16 load)
    uint16 color_valid;      // 0x7E bit0 gAMA, bit1 cHRM
    char* iccp_name;         // 0x80
    uint8* iccp_profile;     // 0x88
    uint8 pad90[0x4];
    int32 num_text;          // 0x94
    uint8 pad98[0x8];
    png_text* text;          // 0xA0
    png_time mod_time;       // 0xA8 (7 bytes + tail pad)
    png_color_8 sig_bit;     // 0xB0
    uint8 padB5[0x3];
    uint8* trans_alpha;      // 0xB8
    png_color_16 trans_color; // 0xC0
    png_color_16 background;  // 0xCA
    int32 x_offset;          // 0xD4
    int32 y_offset;          // 0xD8
    uint8 offset_unit_type;  // 0xDC
    uint8 padDD[0x3];
    uint32 x_pixels_per_unit; // 0xE0
    uint32 y_pixels_per_unit; // 0xE4
    uint8 phys_unit_type;     // 0xE8
    uint8 padE9[0x3];
    uint32 num_exif;          // 0xEC (INFERENSI name)
    uint8* exif;              // 0xF0
    uint8 padF8[0x8];
    uint16* hist;             // 0x100
    char* pcal_purpose;       // 0x108
    int32 pcal_X0;            // 0x110
    int32 pcal_X1;            // 0x114
    char* pcal_units;         // 0x118
    char** pcal_params;       // 0x120
    uint8 pcal_type;          // 0x128
    uint8 pcal_nparams;       // 0x129
    uint8 pad12A[0x6];
    png_unknown_chunk* unknown_chunks; // 0x130
    int32 unknown_chunks_num;          // 0x138
    uint8 pad13C[0x4];
    png_sPLT_t* splt_palettes; // 0x140
    int32 splt_palettes_num;   // 0x148
    uint8 scal_unit;           // 0x14C
    uint8 pad14D[0x3];
    char* scal_width;          // 0x150
    char* scal_height;         // 0x158
    uint8** row_pointers;      // 0x160
};
VALIDATE_SIZE(png_info_def, 0x168);
VALIDATE_OFFSET(png_info_def, valid, 0x08);
VALIDATE_OFFSET(png_info_def, rowbytes, 0x10);
VALIDATE_OFFSET(png_info_def, palette, 0x18);
VALIDATE_OFFSET(png_info_def, signature, 0x2C);
VALIDATE_OFFSET(png_info_def, gamma_fixed, 0x34);
VALIDATE_OFFSET(png_info_def, x_white, 0x50);
VALIDATE_OFFSET(png_info_def, red_X, 0x58);
VALIDATE_OFFSET(png_info_def, rendering_intent, 0x7C);
VALIDATE_OFFSET(png_info_def, iccp_name, 0x80);
VALIDATE_OFFSET(png_info_def, num_text, 0x94);
VALIDATE_OFFSET(png_info_def, text, 0xA0);
VALIDATE_OFFSET(png_info_def, mod_time, 0xA8);
VALIDATE_OFFSET(png_info_def, sig_bit, 0xB0);
VALIDATE_OFFSET(png_info_def, trans_alpha, 0xB8);
VALIDATE_OFFSET(png_info_def, trans_color, 0xC0);
VALIDATE_OFFSET(png_info_def, background, 0xCA);
VALIDATE_OFFSET(png_info_def, x_offset, 0xD4);
VALIDATE_OFFSET(png_info_def, x_pixels_per_unit, 0xE0);
VALIDATE_OFFSET(png_info_def, num_exif, 0xEC);
VALIDATE_OFFSET(png_info_def, exif, 0xF0);
VALIDATE_OFFSET(png_info_def, hist, 0x100);
VALIDATE_OFFSET(png_info_def, pcal_purpose, 0x108);
VALIDATE_OFFSET(png_info_def, unknown_chunks, 0x130);
VALIDATE_OFFSET(png_info_def, splt_palettes, 0x140);
VALIDATE_OFFSET(png_info_def, scal_width, 0x150);
VALIDATE_OFFSET(png_info_def, row_pointers, 0x160);

// pngstruct.h:143 png_struct_def, DWARF size 0x520. Only the
// members this chunk (and RtPng io_ptr) touches are named;
// names INFERENSI, offsets TERAMATI.
struct png_struct_def {
    uint8 pad000[0x140];
    void* io_ptr; // 0x140 (RtPng)
    uint8 pad148[0x165 - 0x148];
    uint8 mode_byte_165; // 0x165 bit7 selects buffer size field
    uint8 pad166[0x1F0 - 0x166];
    uint32 buffer_size_1F0; // 0x1F0 (mode bit clear)
    uint8 pad1F4[0x250 - 0x1F4];
    uint32 io_chunk_type; // 0x250
    uint8 pad254[0x294 - 0x254];
    int32 palette_max; // 0x294 (INFERENSI name)
    uint8 pad298[0x3E8 - 0x298];
    void* user_chunk_ptr; // 0x3E8
    uint8 pad3F0[0x408 - 0x3F0];
    uint8 rgb_to_gray_status; // 0x408
    uint8 pad409[0x454 - 0x409];
    uint32 user_width_max;   // 0x454
    uint32 user_height_max;  // 0x458
    uint32 chunk_cache_max;  // 0x45C
    std::size_t chunk_malloc_max; // 0x460
    uint8 pad468[0x4A0 - 0x468];
    uint32 buffer_size_4A0; // 0x4A0 (mode bit set)
    uint32 io_state;        // 0x4A4
    uint8 pad4A8[0x520 - 0x4A8];
};
VALIDATE_SIZE(png_struct_def, 0x520);
VALIDATE_OFFSET(png_struct_def, io_ptr, 0x140);
VALIDATE_OFFSET(png_struct_def, mode_byte_165, 0x165);
VALIDATE_OFFSET(png_struct_def, buffer_size_1F0, 0x1F0);
VALIDATE_OFFSET(png_struct_def, io_chunk_type, 0x250);
VALIDATE_OFFSET(png_struct_def, palette_max, 0x294);
VALIDATE_OFFSET(png_struct_def, user_chunk_ptr, 0x3E8);
VALIDATE_OFFSET(png_struct_def, rgb_to_gray_status, 0x408);
VALIDATE_OFFSET(png_struct_def, user_width_max, 0x454);
VALIDATE_OFFSET(png_struct_def, chunk_malloc_max, 0x460);
VALIDATE_OFFSET(png_struct_def, buffer_size_4A0, 0x4A0);
VALIDATE_OFFSET(png_struct_def, io_state, 0x4A4);

// ---- pngget.c API (C linkage, addresses TERAMATI) ---------------
extern "C" {
uint32 png_get_valid(png_struct_def* png_ptr, png_info_def* info_ptr,
                     uint32 flag); // 0x2915A8
std::size_t png_get_rowbytes(png_struct_def* png_ptr,
                             png_info_def* info_ptr); // 0x2915C4
uint8** png_get_rows(png_struct_def* png_ptr,
                     png_info_def* info_ptr); // 0x2915DC
uint32 png_get_image_width(png_struct_def* png_ptr,
                           png_info_def* info_ptr); // 0x2915F4
uint32 png_get_image_height(png_struct_def* png_ptr,
                            png_info_def* info_ptr); // 0x29160C
int32 png_get_bit_depth(png_struct_def* png_ptr,
                        png_info_def* info_ptr); // 0x291624
int32 png_get_color_type(png_struct_def* png_ptr,
                         png_info_def* info_ptr); // 0x29163C
int32 png_get_filter_type(png_struct_def* png_ptr,
                          png_info_def* info_ptr); // 0x291654
int32 png_get_interlace_type(png_struct_def* png_ptr,
                             png_info_def* info_ptr); // 0x29166C
int32 png_get_compression_type(png_struct_def* png_ptr,
                               png_info_def* info_ptr); // 0x291684
uint32 png_get_x_pixels_per_meter(png_struct_def* png_ptr,
                                  png_info_def* info_ptr); // 0x29169C
uint32 png_get_y_pixels_per_meter(png_struct_def* png_ptr,
                                  png_info_def* info_ptr); // 0x2916D8
uint32 png_get_pixels_per_meter(png_struct_def* png_ptr,
                                png_info_def* info_ptr); // 0x291714
float png_get_pixel_aspect_ratio(png_struct_def* png_ptr,
                                 png_info_def* info_ptr); // 0x291744
int32 png_get_pixel_aspect_ratio_fixed(png_struct_def* png_ptr,
                                       png_info_def* info_ptr); // 0x291774
int32 png_get_x_offset_microns(png_struct_def* png_ptr,
                               png_info_def* info_ptr); // 0x2917D4
int32 png_get_y_offset_microns(png_struct_def* png_ptr,
                               png_info_def* info_ptr); // 0x291810
int32 png_get_x_offset_pixels(png_struct_def* png_ptr,
                              png_info_def* info_ptr); // 0x29184C
int32 png_get_y_offset_pixels(png_struct_def* png_ptr,
                              png_info_def* info_ptr); // 0x291884
uint32 png_get_pixels_per_inch(png_struct_def* png_ptr,
                               png_info_def* info_ptr); // 0x2918BC
uint32 png_get_x_pixels_per_inch(png_struct_def* png_ptr,
                                 png_info_def* info_ptr); // 0x29192C
uint32 png_get_y_pixels_per_inch(png_struct_def* png_ptr,
                                 png_info_def* info_ptr); // 0x291990
int32 png_get_x_offset_inches_fixed(png_struct_def* png_ptr,
                                    png_info_def* info_ptr); // 0x2919F4
int32 png_get_y_offset_inches_fixed(png_struct_def* png_ptr,
                                    png_info_def* info_ptr); // 0x291A30
float png_get_x_offset_inches(png_struct_def* png_ptr,
                              png_info_def* info_ptr); // 0x291A6C
float png_get_y_offset_inches(png_struct_def* png_ptr,
                              png_info_def* info_ptr); // 0x291AAC
uint32 png_get_pHYs_dpi(png_struct_def* png_ptr, png_info_def* info_ptr,
                        uint32* res_x, uint32* res_y,
                        int32* unit_type); // 0x291AEC
int32 png_get_channels(png_struct_def* png_ptr,
                       png_info_def* info_ptr); // 0x291B9C
uint8* png_get_signature(png_struct_def* png_ptr,
                         png_info_def* info_ptr); // 0x291BB4
uint32 png_get_bKGD(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color_16** background); // 0x291BC8
uint32 png_get_cHRM(png_struct_def* png_ptr, png_info_def* info_ptr,
                    double* white_x, double* white_y, double* red_x,
                    double* red_y, double* green_x, double* green_y,
                    double* blue_x, double* blue_y); // 0x291BF8
uint32 png_get_cHRM_XYZ(png_struct_def* png_ptr, png_info_def* info_ptr,
                        double* red_X, double* red_Y, double* red_Z,
                        double* green_X, double* green_Y, double* green_Z,
                        double* blue_X, double* blue_Y,
                        double* blue_Z); // 0x291D28
uint32 png_get_cHRM_XYZ_fixed(png_struct_def* png_ptr,
                              png_info_def* info_ptr, int32* red_X,
                              int32* red_Y, int32* red_Z, int32* green_X,
                              int32* green_Y, int32* green_Z,
                              int32* blue_X, int32* blue_Y,
                              int32* blue_Z); // 0x291E7C
uint32 png_get_cHRM_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* white_x, int32* white_y, int32* red_x,
                          int32* red_y, int32* green_x, int32* green_y,
                          int32* blue_x, int32* blue_y); // 0x291F1C
uint32 png_get_gAMA_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* file_gamma); // 0x291FAC
uint32 png_get_gAMA(png_struct_def* png_ptr, png_info_def* info_ptr,
                    double* file_gamma); // 0x291FDC
uint32 png_get_sRGB(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* file_sRGB_intent); // 0x292020
uint32 png_get_iCCP(png_struct_def* png_ptr, png_info_def* info_ptr,
                    char** name, int32* compression_type, uint8** profile,
                    uint32* proflen); // 0x292050
int32 png_get_sPLT(png_struct_def* png_ptr, png_info_def* info_ptr,
                   png_sPLT_t** entries); // 0x2920A4
uint32 png_get_eXIf(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint8** exif); // 0x2920C8
uint32 png_get_eXIf_1(png_struct_def* png_ptr, png_info_def* info_ptr,
                      uint32* num_exif, uint8** exif); // 0x2920E8
uint32 png_get_hIST(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint16** hist); // 0x292120
uint32 png_get_IHDR(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint32* width, uint32* height, int32* bit_depth,
                    int32* color_type, int32* interlace_type,
                    int32* compression_type,
                    int32* filter_type); // 0x292150
uint32 png_get_oFFs(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* offset_x, int32* offset_y,
                    int32* unit_type); // 0x2921E8
uint32 png_get_pCAL(png_struct_def* png_ptr, png_info_def* info_ptr,
                    char** purpose, int32* X0, int32* X1, int32* type,
                    int32* nparams, char** units,
                    char*** params); // 0x292230
uint32 png_get_sCAL_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* unit, int32* width,
                          int32* height); // 0x2922AC
uint32 png_get_sCAL(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* unit, double* width, double* height); // 0x29233C
uint32 png_get_sCAL_s(png_struct_def* png_ptr, png_info_def* info_ptr,
                      int32* unit, char** width, char** height); // 0x2923AC
uint32 png_get_pHYs(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint32* res_x, uint32* res_y,
                    int32* unit_type); // 0x2923EC
uint32 png_get_PLTE(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color** palette, int32* num_palette); // 0x29244C
uint32 png_get_sBIT(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color_8** sig_bit); // 0x292484
int32 png_get_text(png_struct_def* png_ptr, png_info_def* info_ptr,
                   png_text** text_ptr, int32* num_text); // 0x2924B4
uint32 png_get_tIME(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_time** mod_time); // 0x2924F8
uint32 png_get_tRNS(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint8** trans_alpha, int32* num_trans,
                    png_color_16** trans_color); // 0x292528
int32 png_get_unknown_chunks(png_struct_def* png_ptr,
                             png_info_def* info_ptr,
                             png_unknown_chunk** unknowns); // 0x2925BC
int32 png_get_rgb_to_gray_status(png_struct_def* png_ptr); // 0x2925E0
void* png_get_user_chunk_ptr(png_struct_def* png_ptr); // 0x2925EC
std::size_t png_get_compression_buffer_size(
    png_struct_def* png_ptr); // 0x2925F8
uint32 png_get_user_width_max(png_struct_def* png_ptr); // 0x292618
uint32 png_get_user_height_max(png_struct_def* png_ptr); // 0x292624
uint32 png_get_chunk_cache_max(png_struct_def* png_ptr); // 0x292630
std::size_t png_get_chunk_malloc_max(png_struct_def* png_ptr); // 0x29263C
uint32 png_get_io_state(png_struct_def* png_ptr); // 0x292648
uint32 png_get_io_chunk_type(png_struct_def* png_ptr); // 0x292650
int32 png_get_palette_max(png_struct_def* png_ptr,
                          png_info_def* info_ptr); // 0x292658
} // extern "C"
