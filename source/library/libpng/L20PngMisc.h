#pragma once

#include "../../core/Types.h"

#include <cstddef>

// libpng 1.0.12 (RWMBR/SDK/tool/png/lpng1012) chunk L20_libpng:
// pngmem.c + pngpread.c + pngrio.c + pngwio.c + pngwtran.c (40 fungsi).
// Direimplementasi dari disassembly arm64 libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// (0x292670..0x2943c4, 0x298EE0..0x298FA8, 0x2A5930..0x2A5A10,
// 0x2A7EA4..0x2A8870). Status: reversed, BELUM verified di perangkat.
// Klaim TERAMATI dari disassembly/DWARF kecuali ditandai INFERENSI.
// Upstream libpng 1.0.12 hanya referensi logika/nama.
//
// Layout png_struct_def (DWARF byte_size 0x520) dipin di offset yang
// benar-benar diakses chunk ini; sisanya padding opaque. Nama field
// mengikuti pngstruct.h upstream (INFERENSI nama, TERAMATI offset).

struct L20PngStruct;
struct L20PngInfo;
struct L20PngRowInfo;

using L20PngMallocFn = void* (*)(L20PngStruct*, std::size_t);
using L20PngFreeFn = void (*)(L20PngStruct*, void*);
using L20PngRwFn = void (*)(L20PngStruct*, unsigned char*, std::size_t);
using L20PngFlushFn = void (*)(L20PngStruct*);
using L20PngInfoFn = void (*)(L20PngStruct*, L20PngInfo*);
using L20PngRowFn = void (*)(L20PngStruct*, unsigned char*, uint32, int);
using L20PngUserTransformFn = void (*)(L20PngStruct*, L20PngRowInfo*,
                                       unsigned char*);

// z_stream zlib (offset TERAMATI: next_in +0, avail_in +8,
// next_out +0x18, avail_out +0x20 relatif zstream di 0x178).
struct L20ZStream {
    unsigned char* next_in;   // 0x178
    uint32 avail_in;          // 0x180
    uint32 pad_184;
    std::size_t total_in;     // 0x188
    unsigned char* next_out;  // 0x190
    uint32 avail_out;         // 0x198
    uint32 pad_19c;
    std::size_t total_out;    // 0x1a0
    unsigned char opaque[0x40]; // msg/state/zalloc/... s.d. 0x1e8
};

struct L20PngStruct {
    unsigned char pad_000[0x130];
    L20PngRwFn write_data_fn;          // 0x130
    L20PngRwFn read_data_fn;           // 0x138
    void* io_ptr;                      // 0x140
    void* pad_148;                     // read_user_transform_fn (INFERENSI)
    L20PngUserTransformFn write_user_transform_fn; // 0x150
    unsigned char pad_158[0x164 - 0x158];
    uint32 mode;                       // 0x164
    uint32 flags;                      // 0x168 (bit 0x8 = zstream ended)
    uint32 transformations;            // 0x16c
    uint32 field_170;                  // 0x170 (di-nol-kan pasca-IDAT; nama BELUM TERBUKTI)
    uint32 pad_174;
    L20ZStream zstream;                // 0x178
    unsigned char pad_1e8[0x230 - 0x1e8];
    uint32 width;                      // 0x230
    uint32 height;                     // 0x234
    uint32 num_rows;                   // 0x238
    uint32 pad_23c;
    std::size_t rowbytes;              // 0x240
    uint32 iwidth;                     // 0x248
    uint32 row_number;                 // 0x24c
    uint32 chunk_name;                 // 0x250
    uint32 pad_254;
    unsigned char* prev_row;           // 0x258
    unsigned char* row_buf;            // 0x260
    unsigned char pad_268[0x280 - 0x268];
    uint32 idat_size;                  // 0x280
    unsigned char pad_284[0x29c - 0x284];
    uint8 interlaced;                  // 0x29c
    uint8 pass;                        // 0x29d
    uint8 pad_29e;
    uint8 color_type;                  // 0x29f
    uint8 bit_depth;                   // 0x2a0
    uint8 pad_2a1;
    uint8 pixel_depth;                 // 0x2a2
    uint8 channels;                    // 0x2a3
    uint8 pad_2a4;
    uint8 sig_bytes;                   // 0x2a5
    uint8 max_pixel_depth;             // 0x2a6
    uint8 transformed_pixel_depth;     // 0x2a7
    unsigned char pad_2a8[0x2c8 - 0x2a8];
    L20PngFlushFn output_flush_fn;     // 0x2c8
    unsigned char pad_2d0[0x315 - 0x2d0];
    uint8 sig_bit_red;                 // 0x315
    uint8 sig_bit_green;               // 0x316
    uint8 sig_bit_blue;                // 0x317
    uint8 sig_bit_gray;                // 0x318
    uint8 sig_bit_alpha;               // 0x319
    unsigned char pad_31a[0x348 - 0x31a];
    L20PngInfoFn info_fn;              // 0x348
    L20PngRowFn row_fn;                // 0x350
    L20PngInfoFn end_fn;               // 0x358
    unsigned char* save_buffer_ptr;    // 0x360
    unsigned char* save_buffer;        // 0x368
    unsigned char* buffer;             // 0x370
    unsigned char* buffer_ptr;         // 0x378 (hanya ditulis, INFERENSI nama)
    uint32 chunk_size;                 // 0x380
    uint32 pad_384;
    std::size_t save_buffer_size;      // 0x388
    std::size_t save_buffer_max;       // 0x390
    std::size_t buffer_size;           // 0x398
    std::size_t current_buffer_size;   // 0x3a0
    int process_mode;                  // 0x3a8
    unsigned char pad_3ac[0x418 - 0x3ac];
    void* mem_ptr;                     // 0x418
    L20PngMallocFn malloc_fn;          // 0x420
    L20PngFreeFn free_fn;              // 0x428
    unsigned char pad_430[0x520 - 0x430];
};

VALIDATE_SIZE(L20PngStruct, 0x520);
VALIDATE_OFFSET(L20PngStruct, write_data_fn, 0x130);
VALIDATE_OFFSET(L20PngStruct, io_ptr, 0x140);
VALIDATE_OFFSET(L20PngStruct, mode, 0x164);
VALIDATE_OFFSET(L20PngStruct, transformations, 0x16c);
VALIDATE_OFFSET(L20PngStruct, zstream, 0x178);
VALIDATE_OFFSET(L20PngStruct, width, 0x230);
VALIDATE_OFFSET(L20PngStruct, rowbytes, 0x240);
VALIDATE_OFFSET(L20PngStruct, row_number, 0x24c);
VALIDATE_OFFSET(L20PngStruct, chunk_name, 0x250);
VALIDATE_OFFSET(L20PngStruct, prev_row, 0x258);
VALIDATE_OFFSET(L20PngStruct, idat_size, 0x280);
VALIDATE_OFFSET(L20PngStruct, interlaced, 0x29c);
VALIDATE_OFFSET(L20PngStruct, sig_bytes, 0x2a5);
VALIDATE_OFFSET(L20PngStruct, output_flush_fn, 0x2c8);
VALIDATE_OFFSET(L20PngStruct, sig_bit_red, 0x315);
VALIDATE_OFFSET(L20PngStruct, info_fn, 0x348);
VALIDATE_OFFSET(L20PngStruct, save_buffer_ptr, 0x360);
VALIDATE_OFFSET(L20PngStruct, chunk_size, 0x380);
VALIDATE_OFFSET(L20PngStruct, save_buffer_size, 0x388);
VALIDATE_OFFSET(L20PngStruct, process_mode, 0x3a8);
VALIDATE_OFFSET(L20PngStruct, mem_ptr, 0x418);
VALIDATE_OFFSET(L20PngStruct, free_fn, 0x428);

// png_info: hanya signature di +0x2c yang diakses chunk ini (TERAMATI).
struct L20PngInfo {
    unsigned char pad_000[0x2c];
    unsigned char signature[8]; // 0x2c
};

// png_row_info (offset TERAMATI dari stack frame png_push_process_row
// dan akses png_do_write_transformations).
struct L20PngRowInfo {
    uint32 width;      // 0x00
    uint32 pad_04;
    std::size_t rowbytes; // 0x08
    uint8 color_type;  // 0x10
    uint8 bit_depth;   // 0x11
    uint8 channels;    // 0x12
    uint8 pixel_depth; // 0x13
};
VALIDATE_SIZE(L20PngRowInfo, 0x18);
VALIDATE_OFFSET(L20PngRowInfo, rowbytes, 0x08);
VALIDATE_OFFSET(L20PngRowInfo, color_type, 0x10);

extern "C" {

// pngmem.c
void png_destroy_png_struct(L20PngStruct* png_ptr);
void png_free(L20PngStruct* png_ptr, void* ptr);
void* png_calloc(L20PngStruct* png_ptr, std::size_t size);
void* png_malloc(L20PngStruct* png_ptr, std::size_t size);
void* png_malloc_base(L20PngStruct* png_ptr, std::size_t size);
void* png_malloc_array(L20PngStruct* png_ptr, int elements,
                       std::size_t element_size);
void* png_realloc_array(L20PngStruct* png_ptr, void* old_ptr,
                        int old_elements, int add_elements,
                        std::size_t element_size);
void* png_malloc_default(L20PngStruct* png_ptr, std::size_t size);
void* png_malloc_warn(L20PngStruct* png_ptr, std::size_t size);
void png_free_default(L20PngStruct* png_ptr, void* ptr);
void png_set_mem_fn(L20PngStruct* png_ptr, void* mem_ptr,
                    L20PngMallocFn malloc_fn, L20PngFreeFn free_fn);
void* png_get_mem_ptr(L20PngStruct* png_ptr);

// pngpread.c
void png_process_data(L20PngStruct* png_ptr, L20PngInfo* info_ptr,
                      unsigned char* buffer, std::size_t buffer_size);
void png_push_restore_buffer(L20PngStruct* png_ptr, unsigned char* buffer,
                             std::size_t buffer_size);
void png_process_some_data(L20PngStruct* png_ptr, L20PngInfo* info_ptr);
std::size_t png_process_data_pause(L20PngStruct* png_ptr, int save);
void png_push_save_buffer(L20PngStruct* png_ptr);
int png_process_data_skip(L20PngStruct* png_ptr);
void png_push_read_sig(L20PngStruct* png_ptr, L20PngInfo* info_ptr);
void png_push_read_chunk(L20PngStruct* png_ptr, L20PngInfo* info_ptr);
void png_push_read_IDAT(L20PngStruct* png_ptr);
void png_push_fill_buffer(L20PngStruct* png_ptr, unsigned char* buffer,
                          std::size_t length);
void png_push_have_end(L20PngStruct* png_ptr, L20PngInfo* info_ptr);
void png_push_have_info(L20PngStruct* png_ptr, L20PngInfo* info_ptr);
void png_process_IDAT_data(L20PngStruct* png_ptr, unsigned char* buffer,
                           std::size_t buffer_length);
void png_push_process_row(L20PngStruct* png_ptr);
void png_push_have_row(L20PngStruct* png_ptr, unsigned char* row);
void png_read_push_finish_row(L20PngStruct* png_ptr);
void png_progressive_combine_row(L20PngStruct* png_ptr,
                                 unsigned char* old_row,
                                 unsigned char* new_row);
void png_set_progressive_read_fn(L20PngStruct* png_ptr,
                                 void* progressive_ptr,
                                 L20PngInfoFn info_fn, L20PngRowFn row_fn,
                                 L20PngInfoFn end_fn);
void* png_get_progressive_ptr(L20PngStruct* png_ptr);

// pngrio.c
void png_read_data(L20PngStruct* png_ptr, unsigned char* data,
                   std::size_t length);
void png_default_read_data(L20PngStruct* png_ptr, unsigned char* data,
                           std::size_t length);
void png_set_read_fn(L20PngStruct* png_ptr, void* io_ptr,
                     L20PngRwFn read_data_fn);

// pngwio.c
void png_write_data(L20PngStruct* png_ptr, unsigned char* data,
                    std::size_t length);
void png_default_write_data(L20PngStruct* png_ptr, unsigned char* data,
                            std::size_t length);
void png_flush(L20PngStruct* png_ptr);
void png_default_flush(L20PngStruct* png_ptr);
void png_set_write_fn(L20PngStruct* png_ptr, void* io_ptr,
                      L20PngRwFn write_data_fn, L20PngFlushFn output_flush_fn);

// pngwtran.c
void png_do_write_transformations(L20PngStruct* png_ptr,
                                  L20PngRowInfo* row_info);

// ---- eksternal (chunk lain / libc / zlib), stub di tes saja ----
[[noreturn]] void png_error(L20PngStruct* png_ptr, const char* message);
void png_warning(L20PngStruct* png_ptr, const char* message);
void png_benign_error(L20PngStruct* png_ptr, const char* message);
void png_app_warning(L20PngStruct* png_ptr, const char* message);
void png_free_jmpbuf(L20PngStruct* png_ptr);
int png_sig_cmp(unsigned char* sig, std::size_t start,
                std::size_t num_to_check);
uint32 png_get_uint_31(L20PngStruct* png_ptr, unsigned char* buf);
void png_reset_crc(L20PngStruct* png_ptr);
void png_crc_read(L20PngStruct* png_ptr, unsigned char* buf,
                  std::size_t length);
void png_calculate_crc(L20PngStruct* png_ptr, unsigned char* ptr,
                       std::size_t length);
int png_crc_finish(L20PngStruct* png_ptr, uint32 skip);
void png_check_chunk_name(L20PngStruct* png_ptr, uint32 chunk_name);
void png_check_chunk_length(L20PngStruct* png_ptr, uint32 length);
int png_chunk_unknown_handling(L20PngStruct* png_ptr, uint32 chunk_name);
void png_handle_unknown(L20PngStruct* png_ptr, L20PngInfo* info_ptr,
                        uint32 length, int keep);
void png_read_filter_row(L20PngStruct* png_ptr, L20PngRowInfo* row_info,
                         unsigned char* row, unsigned char* prev_row,
                         int filter);
void png_do_read_transformations(L20PngStruct* png_ptr,
                                 L20PngRowInfo* row_info);
void png_do_read_interlace(L20PngRowInfo* row_info, unsigned char* row,
                           int pass);
void png_combine_row(L20PngStruct* png_ptr, unsigned char* old_row,
                     unsigned char* new_row, int do_display);
int inflate(L20ZStream* strm, int flush);
void png_do_strip_channel(L20PngRowInfo* row_info, unsigned char* row,
                          int at_start);
void png_do_packswap(L20PngRowInfo* row_info, unsigned char* row);
void png_do_swap(L20PngRowInfo* row_info, unsigned char* row);
void png_do_bgr(L20PngRowInfo* row_info, unsigned char* row);
void png_do_invert(L20PngRowInfo* row_info, unsigned char* row);

// handler chunk (pngrutil.c, chunk lain)
#define L20_DECLARE_HANDLER(name)                                          \
    void name(L20PngStruct* png_ptr, L20PngInfo* info_ptr, uint32 length)
L20_DECLARE_HANDLER(png_handle_IHDR);
L20_DECLARE_HANDLER(png_handle_IEND);
L20_DECLARE_HANDLER(png_handle_PLTE);
L20_DECLARE_HANDLER(png_handle_gAMA);
L20_DECLARE_HANDLER(png_handle_cHRM);
L20_DECLARE_HANDLER(png_handle_sBIT);
L20_DECLARE_HANDLER(png_handle_sRGB);
L20_DECLARE_HANDLER(png_handle_iCCP);
L20_DECLARE_HANDLER(png_handle_tEXt);
L20_DECLARE_HANDLER(png_handle_pHYs);
L20_DECLARE_HANDLER(png_handle_oFFs);
L20_DECLARE_HANDLER(png_handle_pCAL);
L20_DECLARE_HANDLER(png_handle_zTXt);
L20_DECLARE_HANDLER(png_handle_hIST);
L20_DECLARE_HANDLER(png_handle_sCAL);
L20_DECLARE_HANDLER(png_handle_sPLT);
L20_DECLARE_HANDLER(png_handle_tIME);
L20_DECLARE_HANDLER(png_handle_tRNS);
L20_DECLARE_HANDLER(png_handle_bKGD);
L20_DECLARE_HANDLER(png_handle_iTXt);
#undef L20_DECLARE_HANDLER

} // extern "C"
