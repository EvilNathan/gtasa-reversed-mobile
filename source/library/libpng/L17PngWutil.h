// L17PngWutil.h -- chunk L17_libpng: 37 fungsi pngwutil.c
// (RWMBR/SDK/tool/png/lpng1012/pngwutil.c menurut DWARF; isi sebenarnya
// keluarga libpng 1.6: pngstruct.h/pnginfo.h, png_write_eXIf, png_text_compress,
// png_deflate_claim, png_image_size ada di binary).
//
// Sumber kebenaran: disassembly libGTASA.so arm64
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// + layout DWARF png_struct_def (0x520) / png_info_def (0x168).
// Upstream libpng hanya referensi logika; quirk diambil dari disassembly.
// Label: TERAMATI = langsung dari instruksi/offset DWARF,
//        INFERENSI = nama konstanta/makna yang disimpulkan,
//        BELUM TERBUKTI = belum terverifikasi di perangkat. Status maks: reversed.
#pragma once

#include <cstddef>
#include <cstdint>

#include "../../core/Types.h"  // VALIDATE_SIZE / VALIDATE_OFFSET

namespace gtasa::library::libpng_l17 {

struct png_color { std::uint8_t red, green, blue; };
struct png_color_8 { std::uint8_t red, green, blue, gray, alpha; };
// DWARF: index@0, red@2, green@4, blue@6, gray@8, ukuran 0x0a.
struct png_color_16 {
    std::uint8_t index;
    std::uint8_t pad0;
    std::uint16_t red, green, blue, gray;
};
struct png_time {
    std::uint16_t year;
    std::uint8_t month, day, hour, minute, second;
    std::uint8_t pad0;
};
struct png_sPLT_entry {
    std::uint16_t red, green, blue, alpha, frequency;
};
struct png_sPLT_t {
    const char* name;          // 0x00
    std::uint8_t depth;        // 0x08
    std::uint8_t pad0[7];
    png_sPLT_entry* entries;   // 0x10
    std::int32_t nentries;     // 0x18
    std::int32_t pad1;
};
struct png_text {
    int compression;           // 0x00
    std::uint8_t pad0[4];
    const char* key;           // 0x08
    const char* text;          // 0x10
    std::size_t text_length;   // 0x18
    std::size_t itxt_length;   // 0x20
    const char* lang;          // 0x28
    const char* lang_key;      // 0x30
};
// png_xy: red/green/blue/white x,y (fixed point), DWARF png_colorspace 0x4c.
struct png_xy {
    std::int32_t redx, redy, greenx, greeny, bluex, bluey, whitex, whitey;
};
struct png_XYZ {
    std::int32_t red_X, red_Y, red_Z, green_X, green_Y, green_Z,
        blue_X, blue_Y, blue_Z;
};
struct png_colorspace {
    std::int32_t gamma;              // 0x00
    png_xy end_points_xy;            // 0x04
    png_XYZ end_points_XYZ;          // 0x24
    std::uint16_t rendering_intent;  // 0x48
    std::uint16_t flags;             // 0x4a
};
struct png_compression_buffer {
    png_compression_buffer* next;  // 0x00
    std::uint8_t output[1];        // 0x08 (fleksibel di alokasi asli)
};
// Keadaan png_text_compress, TERAMATI dari offset akses:
// input@0, input_size@8, output_size@0x10 (u32), output@0x14 (buffer pertama 1024).
struct png_compression_state {
    const std::uint8_t* input;
    std::size_t input_size;
    std::uint32_t output_size;
    std::uint8_t output[1024];
};
struct z_stream {
    const std::uint8_t* next_in;   // 0x00
    std::uint32_t avail_in;        // 0x08
    std::uint32_t pad0;
    std::uint64_t total_in;        // 0x10
    std::uint8_t* next_out;        // 0x18
    std::uint32_t avail_out;       // 0x20
    std::uint32_t pad1;
    std::uint64_t total_out;       // 0x28
    const char* msg;               // 0x30
    void* state;                   // 0x38
    void* zalloc;                  // 0x40
    void* zfree;                   // 0x48
    void* opaque;                  // 0x50
    int data_type;                 // 0x58
    std::uint32_t pad2;
    std::uint64_t adler;           // 0x60
    std::uint64_t reserved;        // 0x68
};
struct png_row_info {
    std::uint32_t width;       // 0x00
    std::uint32_t pad0;
    std::size_t rowbytes;      // 0x08
    std::uint8_t color_type;   // 0x10
    std::uint8_t bit_depth;    // 0x11
    std::uint8_t channels;     // 0x12
    std::uint8_t pixel_depth;  // 0x13
    std::uint8_t pad1[4];
};

// png_struct_def, offset persis DWARF (ukuran 0x520).
struct png_struct {
    std::uint8_t jmp_buf_local[0x100];        // 0x000
    void* longjmp_fn;                         // 0x100
    void* jmp_buf_ptr;                        // 0x108
    std::size_t jmp_buf_size;                 // 0x110
    void* error_fn;                           // 0x118
    void* warning_fn;                         // 0x120
    void* error_ptr;                          // 0x128
    void* write_data_fn;                      // 0x130
    void* read_data_fn;                       // 0x138
    void* io_ptr;                             // 0x140
    void* read_user_transform_fn;             // 0x148
    void* write_user_transform_fn;            // 0x150
    void* user_transform_ptr;                 // 0x158
    std::uint8_t user_transform_depth;        // 0x160
    std::uint8_t user_transform_channels;     // 0x161
    std::uint8_t pad160[2];
    std::uint32_t mode;                       // 0x164
    std::uint32_t flags;                      // 0x168
    std::uint32_t transformations;            // 0x16c
    std::uint32_t zowner;                     // 0x170
    std::uint32_t pad170;
    z_stream zstream;                         // 0x178
    png_compression_buffer* zbuffer_list;     // 0x1e8
    std::uint32_t zbuffer_size;               // 0x1f0
    std::int32_t zlib_level;                  // 0x1f4
    std::int32_t zlib_method;                 // 0x1f8
    std::int32_t zlib_window_bits;            // 0x1fc
    std::int32_t zlib_mem_level;              // 0x200
    std::int32_t zlib_strategy;               // 0x204
    std::int32_t zlib_text_level;             // 0x208
    std::int32_t zlib_text_method;            // 0x20c
    std::int32_t zlib_text_window_bits;       // 0x210
    std::int32_t zlib_text_mem_level;         // 0x214
    std::int32_t zlib_text_strategy;          // 0x218
    std::int32_t zlib_set_level;              // 0x21c
    std::int32_t zlib_set_method;             // 0x220
    std::int32_t zlib_set_window_bits;        // 0x224
    std::int32_t zlib_set_mem_level;          // 0x228
    std::int32_t zlib_set_strategy;           // 0x22c
    std::uint32_t width;                      // 0x230
    std::uint32_t height;                     // 0x234
    std::uint32_t num_rows;                   // 0x238
    std::uint32_t usr_width;                  // 0x23c
    std::size_t rowbytes;                     // 0x240
    std::uint32_t iwidth;                     // 0x248
    std::uint32_t row_number;                 // 0x24c
    std::uint32_t chunk_name;                 // 0x250
    std::uint32_t pad250;
    std::uint8_t* prev_row;                   // 0x258
    std::uint8_t* row_buf;                    // 0x260
    std::uint8_t* try_row;                    // 0x268
    std::uint8_t* tst_row;                    // 0x270
    std::size_t info_rowbytes;                // 0x278
    std::uint32_t idat_size;                  // 0x280
    std::uint32_t crc;                        // 0x284
    png_color* palette;                       // 0x288
    std::uint16_t num_palette;                // 0x290
    std::uint16_t pad290;
    std::int32_t num_palette_max;             // 0x294
    std::uint16_t num_trans;                  // 0x298
    std::uint8_t compression;                 // 0x29a
    std::uint8_t filter;                      // 0x29b
    std::uint8_t interlaced;                  // 0x29c
    std::uint8_t pass;                        // 0x29d
    std::uint8_t do_filter;                   // 0x29e
    std::uint8_t color_type;                  // 0x29f
    std::uint8_t bit_depth;                   // 0x2a0
    std::uint8_t usr_bit_depth;               // 0x2a1
    std::uint8_t pixel_depth;                 // 0x2a2
    std::uint8_t channels;                    // 0x2a3
    std::uint8_t usr_channels;                // 0x2a4
    std::uint8_t sig_bytes;                   // 0x2a5
    std::uint8_t maximum_pixel_depth;         // 0x2a6
    std::uint8_t transformed_pixel_depth;     // 0x2a7
    std::uint16_t filler;                     // 0x2a8
    std::uint8_t background_gamma_type;       // 0x2aa
    std::uint8_t pad2aa;
    std::int32_t background_gamma;            // 0x2ac
    png_color_16 background;                  // 0x2b0
    png_color_16 background_1;                // 0x2ba
    std::uint8_t pad2c4[4];
    void* output_flush_fn;                    // 0x2c8
    std::uint32_t flush_dist;                 // 0x2d0
    std::uint32_t flush_rows;                 // 0x2d4
    std::int32_t gamma_shift;                 // 0x2d8
    std::int32_t screen_gamma;                // 0x2dc
    std::uint8_t* gamma_table;                // 0x2e0
    std::uint16_t** gamma_16_table;           // 0x2e8
    std::uint8_t* gamma_from_1;               // 0x2f0
    std::uint8_t* gamma_to_1;                 // 0x2f8
    std::uint16_t** gamma_16_from_1;          // 0x300
    std::uint16_t** gamma_16_to_1;            // 0x308
    png_color_8 sig_bit;                      // 0x310
    png_color_8 shift;                        // 0x315
    std::uint8_t pad31a[6];
    std::uint8_t* trans_alpha;                // 0x320
    png_color_16 trans_color;                 // 0x328
    std::uint8_t pad332[6];
    void* read_row_fn;                        // 0x338
    void* write_row_fn;                       // 0x340
    void* info_fn;                            // 0x348
    void* row_fn;                             // 0x350
    void* end_fn;                             // 0x358
    std::uint8_t* save_buffer_ptr;            // 0x360
    std::uint8_t* save_buffer;                // 0x368
    std::uint8_t* current_buffer_ptr;         // 0x370
    std::uint8_t* current_buffer;             // 0x378
    std::uint32_t push_length;                // 0x380
    std::uint32_t skip_length;                // 0x384
    std::size_t save_buffer_size;             // 0x388
    std::size_t save_buffer_max;              // 0x390
    std::size_t buffer_size;                  // 0x398
    std::size_t current_buffer_size;          // 0x3a0
    std::int32_t process_mode;                // 0x3a8
    std::int32_t cur_palette;                 // 0x3ac
    std::uint8_t* palette_lookup;             // 0x3b0
    std::uint8_t* quantize_index;             // 0x3b8
    std::uint32_t options;                    // 0x3c0
    char time_buffer[29];                     // 0x3c4
    std::uint8_t pad3e1[3];
    std::uint32_t free_me;                    // 0x3e4
    void* user_chunk_ptr;                     // 0x3e8
    void* read_user_chunk_fn;                 // 0x3f0
    std::int32_t unknown_default;             // 0x3f8
    std::uint32_t num_chunk_list;             // 0x3fc
    std::uint8_t* chunk_list;                 // 0x400
    std::uint8_t rgb_to_gray_status;          // 0x408
    std::uint8_t rgb_to_gray_coefficients_set;// 0x409
    std::uint16_t rgb_to_gray_red_coeff;      // 0x40a
    std::uint16_t rgb_to_gray_green_coeff;    // 0x40c
    std::uint8_t pad40e[2];
    std::uint32_t mng_features_permitted;     // 0x410
    std::uint8_t filter_type;                 // 0x414
    std::uint8_t pad414[3];
    void* mem_ptr;                            // 0x418
    void* malloc_fn;                          // 0x420
    void* free_fn;                            // 0x428
    std::uint8_t* big_row_buf;                // 0x430
    std::uint8_t* quantize_sort;              // 0x438
    std::uint8_t* index_to_palette;            // 0x440
    std::uint8_t* palette_to_index;            // 0x448
    std::uint8_t compression_type;            // 0x450
    std::uint8_t pad450[3];
    std::uint32_t user_width_max;             // 0x454
    std::uint32_t user_height_max;            // 0x458
    std::uint32_t user_chunk_cache_max;       // 0x45c
    std::size_t user_chunk_malloc_max;        // 0x460
    std::uint8_t unknown_chunk[0x20];         // 0x468
    std::size_t old_big_row_buf_size;         // 0x488
    std::uint8_t* read_buffer;                // 0x490
    std::size_t read_buffer_size;             // 0x498
    std::uint32_t IDAT_read_size;             // 0x4a0
    std::uint32_t io_state;                   // 0x4a4
    std::uint8_t* big_prev_row;               // 0x4a8
    void* read_filter[4];                     // 0x4b0
    png_colorspace colorspace;                // 0x4d0
    std::uint8_t pad51c[4];
};

// png_info_def, offset persis DWARF (ukuran 0x168).
struct png_info {
    std::uint32_t width;              // 0x00
    std::uint32_t height;             // 0x04
    std::uint32_t valid;              // 0x08
    std::uint32_t pad08;
    std::size_t rowbytes;             // 0x10
    png_color* palette;               // 0x18
    std::uint16_t num_palette;        // 0x20
    std::uint16_t num_trans;          // 0x22
    std::uint8_t bit_depth;           // 0x24
    std::uint8_t color_type;          // 0x25
    std::uint8_t compression_type;    // 0x26
    std::uint8_t filter_type;         // 0x27
    std::uint8_t interlace_type;      // 0x28
    std::uint8_t channels;            // 0x29
    std::uint8_t pixel_depth;         // 0x2a
    std::uint8_t spare_byte;          // 0x2b
    std::uint8_t signature[8];        // 0x2c
    png_colorspace colorspace;        // 0x34
    const char* iccp_name;            // 0x80
    std::uint8_t* iccp_profile;       // 0x88
    std::uint32_t iccp_proflen;       // 0x90
    std::int32_t num_text;            // 0x94
    std::int32_t max_text;            // 0x98
    std::uint32_t pad98;
    png_text* text;                   // 0xa0
    png_time mod_time;                // 0xa8
    png_color_8 sig_bit;              // 0xb0
    std::uint8_t padb5[3];
    std::uint8_t* trans_alpha;        // 0xb8
    png_color_16 trans_color;         // 0xc0
    png_color_16 background;          // 0xca
    std::int32_t x_offset;            // 0xd4
    std::int32_t y_offset;            // 0xd8
    std::uint8_t offset_unit_type;    // 0xdc
    std::uint8_t paddc[3];
    std::uint32_t x_pixels_per_unit;  // 0xe0
    std::uint32_t y_pixels_per_unit;  // 0xe4
    std::uint8_t phys_unit_type;      // 0xe8
    std::uint8_t pade8[3];
    std::int32_t num_exif;            // 0xec
    std::uint8_t* exif;               // 0xf0
    std::uint8_t* eXIf_buf;           // 0xf8
    std::uint16_t* hist;              // 0x100
    const char* pcal_purpose;         // 0x108
    std::int32_t pcal_X0;             // 0x110
    std::int32_t pcal_X1;             // 0x114
    const char* pcal_units;           // 0x118
    char** pcal_params;               // 0x120
    std::uint8_t pcal_type;           // 0x128
    std::uint8_t pcal_nparams;        // 0x129
    std::uint8_t pad129[2];
    std::uint32_t free_me;            // 0x12c
    void* unknown_chunks;             // 0x130
    std::int32_t unknown_chunks_num;  // 0x138
    std::uint32_t pad138;
    png_sPLT_t* splt_palettes;        // 0x140
    std::int32_t splt_palettes_num;   // 0x148
    std::uint8_t scal_unit;           // 0x14c
    std::uint8_t pad14c[3];
    const char* scal_s_width;         // 0x150
    const char* scal_s_height;        // 0x158
    std::uint8_t** row_pointers;      // 0x160
};

VALIDATE_SIZE(png_struct, 0x520);
VALIDATE_OFFSET(png_struct, mode, 0x164);
VALIDATE_OFFSET(png_struct, zstream, 0x178);
VALIDATE_OFFSET(png_struct, zbuffer_list, 0x1e8);
VALIDATE_OFFSET(png_struct, width, 0x230);
VALIDATE_OFFSET(png_struct, rowbytes, 0x240);
VALIDATE_OFFSET(png_struct, chunk_name, 0x250);
VALIDATE_OFFSET(png_struct, crc, 0x284);
VALIDATE_OFFSET(png_struct, do_filter, 0x29e);
VALIDATE_OFFSET(png_struct, sig_bytes, 0x2a5);
VALIDATE_OFFSET(png_struct, flush_rows, 0x2d4);
VALIDATE_OFFSET(png_struct, mng_features_permitted, 0x410);
VALIDATE_OFFSET(png_struct, io_state, 0x4a4);
VALIDATE_OFFSET(png_struct, colorspace, 0x4d0);
VALIDATE_SIZE(png_info, 0x168);
VALIDATE_OFFSET(png_info, colorspace, 0x34);
VALIDATE_OFFSET(png_info, row_pointers, 0x160);
VALIDATE_SIZE(z_stream, 0x70);
VALIDATE_SIZE(png_colorspace, 0x4c);
VALIDATE_SIZE(png_row_info, 0x18);

}  // namespace gtasa::library::libpng_l17

using gtasa::library::libpng_l17::png_color;
using gtasa::library::libpng_l17::png_color_16;
using gtasa::library::libpng_l17::png_color_8;
using gtasa::library::libpng_l17::png_compression_buffer;
using gtasa::library::libpng_l17::png_compression_state;
using gtasa::library::libpng_l17::png_row_info;
using gtasa::library::libpng_l17::png_sPLT_t;
using gtasa::library::libpng_l17::png_struct;
using gtasa::library::libpng_l17::png_time;
using gtasa::library::libpng_l17::png_xy;

// 37 fungsi chunk L17, nama persis simbol asli (extern "C").
extern "C" {
void png_save_uint_32(std::uint8_t* buf, std::uint32_t i);              // 0x2A8870
void png_save_uint_16(std::uint8_t* buf, std::uint32_t i);              // 0x2A8890
void png_write_sig(png_struct* png_ptr);                                 // 0x2A88A0
void png_write_chunk_start(png_struct* png_ptr, const std::uint8_t* chunk_name,
                           std::uint32_t length);                        // 0x2A8908
void png_write_chunk_data(png_struct* png_ptr, const std::uint8_t* data,
                          std::size_t length);                           // 0x2A89E8
void png_write_chunk_end(png_struct* png_ptr);                           // 0x2A8A4C
void png_write_chunk(png_struct* png_ptr, const std::uint8_t* chunk_name,
                     const std::uint8_t* data, std::size_t size);        // 0x2A8A9C
void png_free_buffer_list(png_struct* png_ptr,
                          png_compression_buffer** list);                // 0x2A8C04
void png_write_IHDR(png_struct* png_ptr, std::uint32_t width,
                    std::uint32_t height, int bit_depth, int color_type,
                    int compression_type, int filter_type,
                    int interlace_type);                                 // 0x2A8C44
void png_write_PLTE(png_struct* png_ptr, const png_color* palette,
                    int num_pal);                                        // 0x2A8FD4
void png_compress_IDAT(png_struct* png_ptr, const std::uint8_t* input_data,
                       std::size_t input_size, int finish);              // 0x2A91AC
int png_deflate_claim(png_struct* png_ptr, std::uint32_t owner,
                      std::size_t input_size);                           // 0x2A96DC
std::size_t png_image_size(png_struct* png_ptr);                         // 0x2A9954
void png_write_IEND(png_struct* png_ptr);                                // 0x2A9A64
void png_write_gAMA_fixed(png_struct* png_ptr, std::int32_t gamma);      // 0x2A9B48
void png_write_sRGB(png_struct* png_ptr, int intent);                    // 0x2A9C68
void png_write_iCCP(png_struct* png_ptr, const char* name,
                    const std::uint8_t* profile,
                    std::uint32_t proflen);                              // 0x2A9D8C
int png_text_compress(png_struct* png_ptr, std::uint32_t owner,
                      png_compression_state* state,
                      std::uint32_t prefix_len);                         // 0x2AA030
void png_write_sPLT(png_struct* png_ptr, const png_sPLT_t* splt);        // 0x2AA270
void png_write_sBIT(png_struct* png_ptr, const png_color_8* sig_bit,
                    int color_type);                                     // 0x2AA514
void png_write_cHRM_fixed(png_struct* png_ptr, const png_xy* xy);        // 0x2AA6F4
void png_write_tRNS(png_struct* png_ptr, const std::uint8_t* trans_alpha,
                    const png_color_16* trans_color, int num_trans,
                    int color_type);                                     // 0x2AA860
void png_write_bKGD(png_struct* png_ptr, const png_color_16* background,
                    int color_type);                                     // 0x2AAB44
void png_write_eXIf(png_struct* png_ptr, const std::uint8_t* exif,
                    int num_exif);                                       // 0x2AADEC
void png_write_hIST(png_struct* png_ptr, const std::uint16_t* hist,
                    int num_hist);                                       // 0x2AAF40
void png_write_tEXt(png_struct* png_ptr, const char* key,
                    const char* text);                                   // 0x2AB0B0
void png_write_zTXt(png_struct* png_ptr, const char* key, const char* text,
                    int compression);                                    // 0x2AB274
void png_write_iTXt(png_struct* png_ptr, int compression, const char* key,
                    const char* lang, const char* lang_key,
                    const char* text);                                   // 0x2AB4E4
void png_write_oFFs(png_struct* png_ptr, std::int32_t x_offset,
                    std::int32_t y_offset, int unit_type);               // 0x2AB890
void png_write_pCAL(png_struct* png_ptr, const char* purpose,
                    std::int32_t X0, std::int32_t X1, int type, int nparams,
                    const char* units, char** params);                   // 0x2AB9E0
void png_write_sCAL_s(png_struct* png_ptr, int unit,
                      const char* width, const char* height);            // 0x2ABCF4
void png_write_pHYs(png_struct* png_ptr, std::uint32_t x_pixels_per_unit,
                    std::uint32_t y_pixels_per_unit, int unit_type);     // 0x2ABE98
void png_write_tIME(png_struct* png_ptr, const png_time* mod_time);      // 0x2AC004
void png_write_start_row(png_struct* png_ptr);                           // 0x2AC17C
void png_write_finish_row(png_struct* png_ptr);                          // 0x2AC2D4
void png_do_write_interlace(png_row_info* row_info, std::uint8_t* row,
                            int pass);                                   // 0x2AC3FC
void png_write_find_filter(png_struct* png_ptr,
                           png_row_info* row_info);                      // 0x2AC6C8
}
