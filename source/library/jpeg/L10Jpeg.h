#pragma once

#include "../../core/Types.h"

#include <cstddef>

// L10_jpeg chunk: 47 libjpeg functions (JDCOEFCT/JDINPUT/JUTILS/
// JCOMAPI/JCTRANS/JDATADST/JDMAINCT/JDMASTER/JCAPISTD/JCDCTMGR/
// JCMAINCT/JCPREPCT) reimplemented from the arm64 disassembly +
// DWARF of libGTASA.so (SHA-256 ab39a4ce...73355, assignment
// L10_jpeg). Status: reversed, NOT verified on device.
// Claims TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Upstream IJG libjpeg used only as
// logic/name reference; this build is a stripped variant:
// - only JDCT_FLOAT forward DCT; other dct_method -> error 48
//   (TERAMATI jinit_forward_dct/start_pass_fdctmgr).
// - arithmetic coding -> error 1, progressive -> error 48
//   (TERAMATI jpeg_write_coefficients/jinit_master_decompress).
// - full-buffer coefficient controllers -> error 48
//   (TERAMATI jinit_d_coef_controller); quantizers likewise.
// - downsampler context rows -> error 48 (jinit_c_prep_controller).
// - jpeg_calc_output_dimensions does no scaling and reports
//   RGB as 4 output components, output_components =
//   quantize ? 1 : out_color_components + 1 (TERAMATI).
// Integration note: jpeg_* type/function names are the real
// DWARF names and will collide with sibling jpeg chunks at
// integration time; coordinator to dedupe (do not rename here,
// mangling must stay exact).

using boolean = unsigned char; // DWARF: unsigned char<1>
constexpr boolean FALSE = 0;
constexpr boolean TRUE = 1;
using JDIMENSION = unsigned int;
using JSAMPLE = unsigned char;
using JOCTET = unsigned char;
using UINT8 = unsigned char;
using UINT16 = unsigned short;
using JCOEF = short;
using JSAMPROW = JSAMPLE*;
using JSAMPARRAY = JSAMPROW*;
using JSAMPIMAGE = JSAMPARRAY*;
using JBLOCK = JCOEF[64];
using JBLOCKROW = JBLOCK*;
using JBLOCKARRAY = JBLOCKROW*;

enum J_COLOR_SPACE : int32 {
    JCS_UNKNOWN = 0, JCS_GRAYSCALE = 1, JCS_RGB = 2,
    JCS_YCbCr = 3, JCS_CMYK = 4, JCS_YCCK = 5,
};
// JDCT_FLOAT=2 TERAMATI; 0/1 INFERENSI (upstream order).
enum J_DCT_METHOD : int32 {
    JDCT_ISLOW = 0, JDCT_IFAST = 1, JDCT_FLOAT = 2,
};
enum J_DITHER_MODE : int32 {
    JDITHER_NONE = 0, JDITHER_ORDERED = 1, JDITHER_FS = 2,
};
// PASS_THRU=0 and CRANK_DEST=2 TERAMATI; 1 INFERENSI.
enum J_BUF_MODE : int32 {
    JBUF_PASS_THRU = 0, JBUF_SAVE_AND_PASS = 1, JBUF_CRANK_DEST = 2,
};

struct jpeg_compress_struct;
struct jpeg_decompress_struct;
struct jpeg_common_struct;
struct __sFILE; // libc FILE (DWARF name, mangling P7__sFILE)

struct jpeg_error_mgr {
    void (*error_exit)(jpeg_common_struct*);
    void (*emit_message)(jpeg_common_struct*, int32);
    void (*output_message)(jpeg_common_struct*);
    void (*format_message)(jpeg_common_struct*, char*);
    void (*reset_error_mgr)(jpeg_common_struct*);
    int32 msg_code;                       // 40
    union { int32 i[8]; char s[80]; } msg_parm; // 44, size 80
    int32 trace_level;                    // 124
    long num_warnings;                    // 128
    const char* const* jpeg_message_table; // 136
    int32 last_jpeg_message;              // 144
    const char* const* addon_message_table; // 152
    int32 first_addon_message;            // 160
    int32 last_addon_message;             // 164
};
VALIDATE_SIZE(jpeg_error_mgr, 168);
VALIDATE_OFFSET(jpeg_error_mgr, msg_code, 40);
VALIDATE_OFFSET(jpeg_error_mgr, msg_parm, 44);
VALIDATE_OFFSET(jpeg_error_mgr, trace_level, 124);

struct jpeg_progress_mgr {
    void (*progress_monitor)(jpeg_common_struct*);
    long pass_counter;
    long pass_limit;
    int32 completed_passes;
    int32 total_passes;
};
VALIDATE_SIZE(jpeg_progress_mgr, 32);

struct jvirt_sarray_control;
struct jvirt_barray_control;
struct jpeg_memory_mgr {
    void* (*alloc_small)(jpeg_common_struct*, int32, std::size_t);
    void* (*alloc_large)(jpeg_common_struct*, int32, std::size_t);
    JSAMPARRAY (*alloc_sarray)(jpeg_common_struct*, int32,
                               JDIMENSION, JDIMENSION);
    JBLOCKARRAY (*alloc_barray)(jpeg_common_struct*, int32,
                                JDIMENSION, JDIMENSION);
    jvirt_sarray_control* (*request_virt_sarray)(
        jpeg_common_struct*, int32, boolean, JDIMENSION,
        JDIMENSION, JDIMENSION);
    jvirt_barray_control* (*request_virt_barray)(
        jpeg_common_struct*, int32, boolean, JDIMENSION,
        JDIMENSION, JDIMENSION);
    void (*realize_virt_arrays)(jpeg_common_struct*);
    JSAMPARRAY (*access_virt_sarray)(jpeg_common_struct*,
        jvirt_sarray_control*, JDIMENSION, JDIMENSION, boolean);
    JBLOCKARRAY (*access_virt_barray)(jpeg_common_struct*,
        jvirt_barray_control*, JDIMENSION, JDIMENSION, boolean);
    void (*free_pool)(jpeg_common_struct*, int32);
    void (*self_destruct)(jpeg_common_struct*);
    long max_memory_to_use;   // 88
    long max_alloc_chunk;     // 96
};
VALIDATE_SIZE(jpeg_memory_mgr, 104);
VALIDATE_OFFSET(jpeg_memory_mgr, max_memory_to_use, 88);

struct jpeg_common_struct {
    jpeg_error_mgr* err;
    jpeg_memory_mgr* mem;
    jpeg_progress_mgr* progress;
    void* client_data;
    boolean is_decompressor; // 32
    int32 global_state;      // 36
};
VALIDATE_SIZE(jpeg_common_struct, 40);
VALIDATE_OFFSET(jpeg_common_struct, global_state, 36);

struct JQUANT_TBL {
    UINT16 quantval[64];
    boolean sent_table; // 128
};
VALIDATE_SIZE(JQUANT_TBL, 130);
VALIDATE_OFFSET(JQUANT_TBL, sent_table, 128);

struct JHUFF_TBL {
    UINT8 bits[17];
    UINT8 huffval[256];
    boolean sent_table; // 273
};
VALIDATE_SIZE(JHUFF_TBL, 274);
VALIDATE_OFFSET(JHUFF_TBL, sent_table, 273);

struct jpeg_component_info {
    int32 component_id;      // 0
    int32 component_index;   // 4
    int32 h_samp_factor;     // 8
    int32 v_samp_factor;     // 12
    int32 quant_tbl_no;      // 16
    int32 dc_tbl_no;         // 20
    int32 ac_tbl_no;         // 24
    JDIMENSION width_in_blocks;  // 28
    JDIMENSION height_in_blocks; // 32
    int32 DCT_scaled_size;   // 36
    JDIMENSION downsampled_width;  // 40
    JDIMENSION downsampled_height; // 44
    boolean component_needed; // 48
    int32 MCU_width;         // 52
    int32 MCU_height;        // 56
    int32 MCU_blocks;        // 60
    int32 MCU_sample_width;  // 64
    int32 last_col_width;    // 68
    int32 last_row_height;   // 72
    JQUANT_TBL* quant_table; // 80
    void* dct_table;         // 88
};
VALIDATE_SIZE(jpeg_component_info, 96);
VALIDATE_OFFSET(jpeg_component_info, width_in_blocks, 28);
VALIDATE_OFFSET(jpeg_component_info, quant_table, 80);

struct jpeg_scan_info {
    int32 comps_in_scan;
    int32 component_index[4];
    int32 Ss, Se, Ah, Al;
};
// Size 40 INFERENSI (upstream); not read in this chunk.

struct jpeg_destination_mgr {
    JOCTET* next_output_byte;
    std::size_t free_in_buffer;
    void (*init_destination)(jpeg_compress_struct*);
    boolean (*empty_output_buffer)(jpeg_compress_struct*);
    void (*term_destination)(jpeg_compress_struct*);
};
VALIDATE_SIZE(jpeg_destination_mgr, 40);

struct jpeg_source_mgr {
    const JOCTET* next_input_byte;
    std::size_t bytes_in_buffer;
    void (*init_source)(jpeg_decompress_struct*);
    boolean (*fill_input_buffer)(jpeg_decompress_struct*);
    void (*skip_input_data)(jpeg_decompress_struct*, long);
    boolean (*resync_to_restart)(jpeg_decompress_struct*, int32);
    void (*term_source)(jpeg_decompress_struct*);
};
VALIDATE_SIZE(jpeg_source_mgr, 56);

struct jpeg_marker_struct {
    jpeg_marker_struct* next;
    UINT8 marker;
    unsigned int original_length;
    unsigned int data_length;
    JOCTET* data;
};
// Layout INFERENSI (upstream); only pointer used here.

struct jpeg_comp_master {
    void (*prepare_for_pass)(jpeg_compress_struct*);
    void (*pass_startup)(jpeg_compress_struct*);
    void (*finish_pass)(jpeg_compress_struct*);
    boolean call_pass_startup; // 24
    boolean is_last_pass;      // 25
};
VALIDATE_SIZE(jpeg_comp_master, 32);

struct jpeg_c_main_controller {
    void (*start_pass)(jpeg_compress_struct*, J_BUF_MODE);
    void (*process_data)(jpeg_compress_struct*, JSAMPARRAY,
                         JDIMENSION*, JDIMENSION);
};
VALIDATE_SIZE(jpeg_c_main_controller, 16);

struct jpeg_c_prep_controller {
    void (*start_pass)(jpeg_compress_struct*, J_BUF_MODE);
    void (*pre_process_data)(jpeg_compress_struct*, JSAMPARRAY,
        JDIMENSION*, JDIMENSION, JSAMPIMAGE, JDIMENSION*,
        JDIMENSION);
};
VALIDATE_SIZE(jpeg_c_prep_controller, 16);

struct jpeg_c_coef_controller {
    void (*start_pass)(jpeg_compress_struct*, J_BUF_MODE);
    boolean (*compress_data)(jpeg_compress_struct*, JSAMPIMAGE);
};
VALIDATE_SIZE(jpeg_c_coef_controller, 16);

struct jpeg_marker_writer {
    void (*write_file_header)(jpeg_compress_struct*);
    void (*write_frame_header)(jpeg_compress_struct*);
    void (*write_scan_header)(jpeg_compress_struct*);
    void (*write_file_trailer)(jpeg_compress_struct*);
    void (*write_tables_only)(jpeg_compress_struct*);
    void (*write_marker_header)(jpeg_compress_struct*, int32,
                                unsigned int);
    void (*write_marker_byte)(jpeg_compress_struct*, int32);
};
VALIDATE_SIZE(jpeg_marker_writer, 56);

struct jpeg_color_converter {
    void (*start_pass)(jpeg_compress_struct*);
    void (*color_convert)(jpeg_compress_struct*, JSAMPARRAY,
                          JSAMPIMAGE, JDIMENSION, int32);
};
VALIDATE_SIZE(jpeg_color_converter, 16);

struct jpeg_downsampler {
    void (*start_pass)(jpeg_compress_struct*);
    void (*downsample)(jpeg_compress_struct*, JSAMPIMAGE,
                       JDIMENSION, JSAMPIMAGE, JDIMENSION);
    boolean need_context_rows; // 16
};
VALIDATE_SIZE(jpeg_downsampler, 24);

struct jpeg_forward_dct {
    void (*start_pass)(jpeg_compress_struct*);
    void (*forward_DCT)(jpeg_compress_struct*,
        jpeg_component_info*, JSAMPARRAY, JBLOCKROW, JDIMENSION,
        JDIMENSION, JDIMENSION);
};
VALIDATE_SIZE(jpeg_forward_dct, 16);

struct jpeg_entropy_encoder {
    void (*start_pass)(jpeg_compress_struct*, boolean);
    boolean (*encode_mcu)(jpeg_compress_struct*, JBLOCKROW*);
    void (*finish_pass)(jpeg_compress_struct*);
};
VALIDATE_SIZE(jpeg_entropy_encoder, 24);

struct jpeg_decomp_master {
    void (*prepare_for_output_pass)(jpeg_decompress_struct*);
    void (*finish_output_pass)(jpeg_decompress_struct*);
    boolean is_dummy_pass; // 16
};
VALIDATE_SIZE(jpeg_decomp_master, 24);

struct jpeg_d_main_controller {
    void (*start_pass)(jpeg_decompress_struct*, J_BUF_MODE);
    void (*process_data)(jpeg_decompress_struct*, JSAMPARRAY,
                         JDIMENSION*, JDIMENSION);
};
VALIDATE_SIZE(jpeg_d_main_controller, 16);

struct jpeg_d_coef_controller {
    void (*start_input_pass)(jpeg_decompress_struct*);
    int32 (*consume_data)(jpeg_decompress_struct*);
    void (*start_output_pass)(jpeg_decompress_struct*);
    int32 (*decompress_data)(jpeg_decompress_struct*, JSAMPIMAGE);
    jvirt_barray_control** coef_arrays; // 32
};
VALIDATE_SIZE(jpeg_d_coef_controller, 40);

struct jpeg_d_post_controller {
    void (*start_pass)(jpeg_decompress_struct*, J_BUF_MODE);
    void (*post_process_data)(jpeg_decompress_struct*,
        JSAMPIMAGE, JDIMENSION*, JDIMENSION, JSAMPARRAY,
        JDIMENSION*, JDIMENSION);
};
VALIDATE_SIZE(jpeg_d_post_controller, 16);

struct jpeg_input_controller {
    int32 (*consume_input)(jpeg_decompress_struct*);
    void (*reset_input_controller)(jpeg_decompress_struct*);
    void (*start_input_pass)(jpeg_decompress_struct*);
    void (*finish_input_pass)(jpeg_decompress_struct*);
    boolean has_multiple_scans; // 32
    boolean eoi_reached;        // 33
};
VALIDATE_SIZE(jpeg_input_controller, 40);

struct jpeg_marker_reader {
    void (*reset_marker_reader)(jpeg_decompress_struct*);
    int32 (*read_markers)(jpeg_decompress_struct*);
    boolean (*read_restart_marker)(jpeg_decompress_struct*);
    boolean saw_SOI; // 24
    boolean saw_SOF; // 25
    int32 next_restart_num; // 28
    unsigned int discarded_bytes; // 32
};
VALIDATE_SIZE(jpeg_marker_reader, 40);

struct jpeg_entropy_decoder {
    void (*start_pass)(jpeg_decompress_struct*);
    boolean (*decode_mcu)(jpeg_decompress_struct*, JBLOCKROW*);
    boolean insufficient_data; // 16
};
VALIDATE_SIZE(jpeg_entropy_decoder, 24);

struct jpeg_inverse_dct {
    void (*start_pass)(jpeg_decompress_struct*);
    void (*inverse_DCT[4])(jpeg_decompress_struct*,
        jpeg_component_info*, JCOEF*, JSAMPARRAY, JDIMENSION);
};
VALIDATE_SIZE(jpeg_inverse_dct, 40);

struct jpeg_upsampler {
    void (*start_pass)(jpeg_decompress_struct*);
    void (*upsample)(jpeg_decompress_struct*, JSAMPIMAGE,
        JDIMENSION*, JDIMENSION, JSAMPARRAY, JDIMENSION*,
        JDIMENSION);
    boolean need_context_rows; // 16
};
VALIDATE_SIZE(jpeg_upsampler, 24);

struct jpeg_color_deconverter {
    void (*start_pass)(jpeg_decompress_struct*);
    void (*color_convert)(jpeg_decompress_struct*, JSAMPIMAGE,
                          JDIMENSION, JSAMPARRAY, int32);
};
VALIDATE_SIZE(jpeg_color_deconverter, 16);

struct jpeg_color_quantizer {
    void (*start_pass)(jpeg_decompress_struct*, boolean);
    void (*color_quantize)(jpeg_decompress_struct*, JSAMPARRAY,
                           JSAMPARRAY, int32);
    JSAMPARRAY new_colormap;
    int32 actual_number_of_colors;
};
// Size INFERENSI; only pointer used here.

struct jvirt_barray_control {
    JBLOCKARRAY mem_buffer;    // 0
    JDIMENSION rows_in_array;  // 8
    JDIMENSION blocksperrow;   // 12
    JDIMENSION maxaccess;      // 16
    JDIMENSION rows_in_mem;    // 20
    JDIMENSION rowsperchunk;   // 24
    JDIMENSION cur_start_row;  // 28
    JDIMENSION first_undef_row; // 32
    boolean pre_zero;          // 36
    boolean dirty;             // 37
    boolean b_s_open;          // 38
    jvirt_barray_control* next; // 40
    char b_s_info[96];         // 48
};
VALIDATE_SIZE(jvirt_barray_control, 144);
VALIDATE_OFFSET(jvirt_barray_control, next, 40);

struct jpeg_compress_struct {
    jpeg_error_mgr* err;               // 0
    jpeg_memory_mgr* mem;              // 8
    jpeg_progress_mgr* progress;       // 16
    void* client_data;                 // 24
    boolean is_decompressor;           // 32
    int32 global_state;                // 36
    jpeg_destination_mgr* dest;        // 40
    JDIMENSION image_width;            // 48
    JDIMENSION image_height;           // 52
    int32 input_components;            // 56
    J_COLOR_SPACE in_color_space;      // 60
    double input_gamma;                // 64
    int32 data_precision;              // 72
    int32 num_components;              // 76
    J_COLOR_SPACE jpeg_color_space;    // 80
    jpeg_component_info* comp_info;    // 88
    JQUANT_TBL* quant_tbl_ptrs[4];     // 96
    JHUFF_TBL* dc_huff_tbl_ptrs[4];    // 128
    JHUFF_TBL* ac_huff_tbl_ptrs[4];    // 160
    UINT8 arith_dc_L[16];              // 192
    UINT8 arith_dc_U[16];              // 208
    UINT8 arith_ac_K[16];              // 224
    int32 num_scans;                   // 240
    const jpeg_scan_info* scan_info;   // 248
    boolean raw_data_in;               // 256
    boolean arith_code;                // 257
    boolean optimize_coding;           // 258
    boolean CCIR601_sampling;          // 259
    int32 smoothing_factor;            // 260
    J_DCT_METHOD dct_method;           // 264
    unsigned int restart_interval;     // 268
    int32 restart_in_rows;             // 272
    boolean write_JFIF_header;         // 276
    UINT8 JFIF_major_version;          // 277
    UINT8 JFIF_minor_version;          // 278
    UINT8 density_unit;                // 279
    UINT16 X_density;                  // 280
    UINT16 Y_density;                  // 282
    boolean write_Adobe_marker;        // 284
    JDIMENSION next_scanline;          // 288
    boolean progressive_mode;          // 292
    int32 max_h_samp_factor;           // 296
    int32 max_v_samp_factor;           // 300
    JDIMENSION total_iMCU_rows;        // 304
    int32 comps_in_scan;               // 308
    jpeg_component_info* cur_comp_info[4]; // 312
    JDIMENSION MCUs_per_row;           // 344
    JDIMENSION MCU_rows_in_scan;      // 348
    int32 blocks_in_MCU;               // 352
    int32 MCU_membership[10];          // 356
    int32 Ss;                          // 396
    int32 Se;                          // 400
    int32 Ah;                          // 404
    int32 Al;                          // 408
    jpeg_comp_master* master;          // 416
    jpeg_c_main_controller* main;      // 424
    jpeg_c_prep_controller* prep;      // 432
    jpeg_c_coef_controller* coef;      // 440
    jpeg_marker_writer* marker;        // 448
    jpeg_color_converter* cconvert;    // 456
    jpeg_downsampler* downsample;      // 464
    jpeg_forward_dct* fdct;            // 472
    jpeg_entropy_encoder* entropy;     // 480
    jpeg_scan_info* script_space;      // 488
    int32 script_space_size;           // 496
};
VALIDATE_SIZE(jpeg_compress_struct, 504);
VALIDATE_OFFSET(jpeg_compress_struct, dest, 40);
VALIDATE_OFFSET(jpeg_compress_struct, comp_info, 88);
VALIDATE_OFFSET(jpeg_compress_struct, next_scanline, 288);
VALIDATE_OFFSET(jpeg_compress_struct, master, 416);
VALIDATE_OFFSET(jpeg_compress_struct, fdct, 472);

struct jpeg_decompress_struct {
    jpeg_error_mgr* err;               // 0
    jpeg_memory_mgr* mem;              // 8
    jpeg_progress_mgr* progress;       // 16
    void* client_data;                 // 24
    boolean is_decompressor;           // 32
    int32 global_state;                // 36
    jpeg_source_mgr* src;              // 40
    JDIMENSION image_width;            // 48
    JDIMENSION image_height;           // 52
    int32 num_components;              // 56
    J_COLOR_SPACE jpeg_color_space;    // 60
    J_COLOR_SPACE out_color_space;     // 64
    unsigned int scale_num;            // 68
    unsigned int scale_denom;          // 72
    double output_gamma;               // 80
    boolean buffered_image;            // 88
    boolean raw_data_out;              // 89
    J_DCT_METHOD dct_method;           // 92
    boolean do_fancy_upsampling;       // 96
    boolean do_block_smoothing;        // 97
    boolean quantize_colors;           // 98
    J_DITHER_MODE dither_mode;          // 100
    boolean two_pass_quantize;         // 104
    int32 desired_number_of_colors;    // 108
    boolean enable_1pass_quant;        // 112
    boolean enable_external_quant;     // 113
    boolean enable_2pass_quant;        // 114
    JDIMENSION output_width;           // 116
    JDIMENSION output_height;          // 120
    int32 out_color_components;        // 124
    int32 output_components;           // 128
    int32 rec_outbuf_height;           // 132
    int32 actual_number_of_colors;     // 136
    JSAMPARRAY colormap;               // 144
    JDIMENSION output_scanline;        // 152
    int32 input_scan_number;           // 156
    JDIMENSION input_iMCU_row;         // 160
    int32 output_scan_number;          // 164
    JDIMENSION output_iMCU_row;        // 168
    int32 (*coef_bits)[64];            // 176
    JQUANT_TBL* quant_tbl_ptrs[4];     // 184
    JHUFF_TBL* dc_huff_tbl_ptrs[4];    // 216
    JHUFF_TBL* ac_huff_tbl_ptrs[4];    // 248
    int32 data_precision;              // 280
    jpeg_component_info* comp_info;    // 288
    boolean progressive_mode;           // 296
    boolean arith_code;                // 297
    UINT8 arith_dc_L[16];              // 298
    UINT8 arith_dc_U[16];              // 314
    UINT8 arith_ac_K[16];              // 330
    unsigned int restart_interval;     // 348
    boolean saw_JFIF_marker;           // 352
    UINT8 JFIF_major_version;          // 353
    UINT8 JFIF_minor_version;          // 354
    UINT8 density_unit;                // 355
    UINT16 X_density;                  // 356
    UINT16 Y_density;                  // 358
    boolean saw_Adobe_marker;          // 360
    UINT8 Adobe_transform;             // 361
    boolean CCIR601_sampling;          // 362
    jpeg_marker_struct* marker_list;   // 368
    int32 max_h_samp_factor;           // 376
    int32 max_v_samp_factor;           // 380
    int32 min_DCT_scaled_size;         // 384
    JDIMENSION total_iMCU_rows;        // 388
    JSAMPLE* sample_range_limit;       // 392
    int32 comps_in_scan;               // 400
    jpeg_component_info* cur_comp_info[4]; // 408
    JDIMENSION MCUs_per_row;           // 440
    JDIMENSION MCU_rows_in_scan;      // 444
    int32 blocks_in_MCU;               // 448
    int32 MCU_membership[10];          // 452
    int32 Ss;                          // 492
    int32 Se;                          // 496
    int32 Ah;                          // 500
    int32 Al;                          // 504
    int32 unread_marker;               // 508
    jpeg_decomp_master* master;        // 512
    jpeg_d_main_controller* main;      // 520
    jpeg_d_coef_controller* coef;      // 528
    jpeg_d_post_controller* post;      // 536
    jpeg_input_controller* inputctl;   // 544
    jpeg_marker_reader* marker;        // 552
    jpeg_entropy_decoder* entropy;     // 560
    jpeg_inverse_dct* idct;            // 568
    jpeg_upsampler* upsample;          // 576
    jpeg_color_deconverter* cconvert;  // 584
    jpeg_color_quantizer* cquantize;   // 592
};
VALIDATE_SIZE(jpeg_decompress_struct, 600);
VALIDATE_OFFSET(jpeg_decompress_struct, src, 40);
VALIDATE_OFFSET(jpeg_decompress_struct, output_width, 116);
VALIDATE_OFFSET(jpeg_decompress_struct, comp_info, 288);
VALIDATE_OFFSET(jpeg_decompress_struct, master, 512);
VALIDATE_OFFSET(jpeg_decompress_struct, cquantize, 592);

// ---- the 47 assignment functions (public ones; file-local
// ones keep internal linkage in L10Jpeg.cpp) ----
void jpeg_start_compress(jpeg_compress_struct*, boolean); // 0x562DA8
JDIMENSION jpeg_write_scanlines(jpeg_compress_struct*,
                                JSAMPARRAY, JDIMENSION); // 0x562E60
JDIMENSION jpeg_write_raw_data(jpeg_compress_struct*,
                               JSAMPIMAGE, JDIMENSION); // 0x562F74
void jinit_forward_dct(jpeg_compress_struct*); // 0x564310
void jinit_c_main_controller(jpeg_compress_struct*,
                             boolean); // 0x565EF8
void jpeg_abort(jpeg_common_struct*); // 0x56918C
void jpeg_destroy(jpeg_common_struct*); // 0x5691E0
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct*); // 0x569218
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct*); // 0x569240
void jinit_c_prep_controller(jpeg_compress_struct*,
                             boolean); // 0x569E70
void jpeg_write_coefficients(jpeg_compress_struct*,
                             jvirt_barray_control**); // 0x56A93C
void jpeg_copy_critical_parameters(jpeg_decompress_struct*,
                                   jpeg_compress_struct*); // 0x56AAF4
void jpeg_stdio_dest(jpeg_compress_struct*, __sFILE*); // 0x56BA94
void jinit_d_coef_controller(jpeg_decompress_struct*,
                             boolean); // 0x56BEAC
void jinit_input_controller(jpeg_decompress_struct*); // 0x56D868
void jinit_d_main_controller(jpeg_decompress_struct*,
                             boolean); // 0x56DF10
void jpeg_calc_output_dimensions(jpeg_decompress_struct*); // 0x570418
void jinit_master_decompress(jpeg_decompress_struct*); // 0x5704AC
long jdiv_round_up(long, long); // 0x573FBC
long jround_up(long, long); // 0x573FCC
void jcopy_sample_rows(JSAMPARRAY, int32, JSAMPARRAY, int32,
                       int32, JDIMENSION); // 0x573FE0
void jcopy_block_row(JBLOCKROW, JBLOCKROW, JDIMENSION); // 0x574034
void jzero_far(void*, std::size_t); // 0x57404C
