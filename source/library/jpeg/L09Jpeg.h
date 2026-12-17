#pragma once

// L09_jpeg: libjpeg (IJG-style, RenderWare fork) chunk --
// JMEMNOBS.C, JCSAMPLE.C, JDCOLOR.C, JDHUFF.C, JERROR.C,
// JCCOEFCT.C, JCMASTER.C, JDATASRC.C (49 functions).
// Status: reversed (host tests only; NOT verified on device).
//
// Layouts/offsets/sizes TERAMATI from DWARF + disassembly of
// libGTASA.so (SHA-256 ab39a4ce...); upstream libjpeg used only
// as logic/name reference (INFERENSI where noted). Fork quirks
// preserved: RGB output is 4 bytes/pixel, the error message
// table is trimmed to {"No errors"}, MAX_COMPONENTS == 4 for
// per-component arrays (but the coef workspace has 10 blocks).

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "core/Types.h"

using boolean = unsigned char; // mangling 'h' TERAMATI
using JDIMENSION = unsigned int;
using JSAMPLE = unsigned char;
using JSAMPROW = JSAMPLE*;
using JSAMPARRAY = JSAMPROW*;
using JSAMPIMAGE = JSAMPARRAY*;
using JCOEF = short;
using JBLOCK = JCOEF[64];
using JBLOCKROW = JBLOCK*;
using JBLOCKARRAY = JBLOCKROW*;
using jvirt_barray_ptr = void*; // opaque (jmemmgr TU)
using jvirt_sarray_ptr = void*;

constexpr int DCTSIZE = 8;
constexpr int DCTSIZE2 = 64;
constexpr int NUM_QUANT_TBLS = 4;
constexpr int NUM_HUFF_TBLS = 4;
constexpr int NUM_ARITH_TBLS = 16;
constexpr int MAX_COMPONENTS = 4; // TERAMATI array sizes
constexpr int MAX_COMPS_IN_SCAN = 4;
constexpr int MAX_SAMP_FACTOR = 4;
constexpr int C_MAX_BLOCKS_IN_MCU = 10;
constexpr int D_MAX_BLOCKS_IN_MCU = 10;

enum J_COLOR_SPACE {
    JCS_UNKNOWN = 0,
    JCS_GRAYSCALE = 1,
    JCS_RGB = 2,
    JCS_YCbCr = 3,
    JCS_CMYK = 4,
    JCS_YCCK = 5,
};
enum J_DCT_METHOD { JDCT_ISLOW = 0, JDCT_IFAST = 1, JDCT_FLOAT = 2 };
enum J_DITHER_MODE {
    JDITHER_NONE = 0,
    JDITHER_ORDERED = 1,
    JDITHER_FS = 2,
};
enum J_BUF_MODE {
    JBUF_PASS_THRU = 0,
    JBUF_SAVE_SOURCE = 1,
    JBUF_CRANK_DEST = 2,
    JBUF_SAVE_AND_PASS = 3,
};

struct __sFILE; // mangling P7__sFILE TERAMATI
struct jpeg_compress_struct;
struct jpeg_decompress_struct;
struct jpeg_common_struct;
struct jpeg_component_info;
struct backing_store_struct;
using j_common_ptr = jpeg_common_struct*;
using j_compress_ptr = jpeg_compress_struct*;
using j_decompress_ptr = jpeg_decompress_struct*;
using backing_store_ptr = backing_store_struct*;

struct jpeg_error_mgr {
    void (*error_exit)(j_common_ptr);              // 0x00
    void (*emit_message)(j_common_ptr, int);       // 0x08
    void (*output_message)(j_common_ptr);          // 0x10
    void (*format_message)(j_common_ptr, char*);   // 0x18
    void (*reset_error_mgr)(j_common_ptr);         // 0x20
    int msg_code;                                  // 0x28
    union {
        int i[8];
        char s[80];
    } msg_parm;                                    // 0x2c
    int trace_level;                               // 0x7c
    long num_warnings;                             // 0x80
    const char* const* jpeg_message_table;         // 0x88
    int last_jpeg_message;                         // 0x90
    const char* const* addon_message_table;        // 0x98
    int first_addon_message;                       // 0xa0
    int last_addon_message;                        // 0xa4
};
VALIDATE_SIZE(jpeg_error_mgr, 0xa8);
VALIDATE_OFFSET(jpeg_error_mgr, msg_code, 0x28);
VALIDATE_OFFSET(jpeg_error_mgr, trace_level, 0x7c);
VALIDATE_OFFSET(jpeg_error_mgr, num_warnings, 0x80);
VALIDATE_OFFSET(jpeg_error_mgr, jpeg_message_table, 0x88);

struct jpeg_memory_mgr {
    void* (*alloc_small)(j_common_ptr, int, std::size_t); // 0x00
    void* (*alloc_large)(j_common_ptr, int, std::size_t); // 0x08
    JSAMPARRAY (*alloc_sarray)(j_common_ptr, int, JDIMENSION,
                               JDIMENSION);               // 0x10
    JBLOCKARRAY (*alloc_barray)(j_common_ptr, int, JDIMENSION,
                                JDIMENSION);              // 0x18
    jvirt_sarray_ptr (*request_virt_sarray)(j_common_ptr, int,
                                            boolean, JDIMENSION,
                                            JDIMENSION,
                                            JDIMENSION);  // 0x20
    jvirt_barray_ptr (*request_virt_barray)(j_common_ptr, int,
                                            boolean, JDIMENSION,
                                            JDIMENSION,
                                            JDIMENSION);  // 0x28
    void (*realize_virt_arrays)(j_common_ptr);            // 0x30
    JSAMPARRAY (*access_virt_sarray)(j_common_ptr,
                                     jvirt_sarray_ptr, JDIMENSION,
                                     JDIMENSION, boolean); // 0x38
    JBLOCKARRAY (*access_virt_barray)(j_common_ptr,
                                      jvirt_barray_ptr, JDIMENSION,
                                      JDIMENSION, boolean); // 0x40
    void (*free_pool)(j_common_ptr, int);                 // 0x48
    void (*self_destruct)(j_common_ptr);                  // 0x50
    long max_memory_to_use;                               // 0x58
    long max_alloc_chunk;                                 // 0x60
};
VALIDATE_OFFSET(jpeg_memory_mgr, request_virt_barray, 0x28);
VALIDATE_OFFSET(jpeg_memory_mgr, access_virt_barray, 0x40);

struct jpeg_progress_mgr {
    void (*progress_monitor)(j_common_ptr); // 0x00
    long pass_counter;                      // 0x08
    long pass_limit;                        // 0x10
    int completed_passes;                   // 0x18
    int total_passes;                       // 0x1c
};

struct jpeg_destination_mgr {
    JSAMPROW next_output_byte; // 0x00
    std::size_t free_in_buffer; // 0x08
    void (*init_destination)(j_compress_ptr);          // 0x10
    boolean (*empty_output_buffer)(j_compress_ptr);    // 0x18
    void (*term_destination)(j_compress_ptr);          // 0x20
};

struct jpeg_source_mgr {
    const JSAMPLE* next_input_byte; // 0x00
    std::size_t bytes_in_buffer;    // 0x08
    void (*init_source)(j_decompress_ptr);             // 0x10
    boolean (*fill_input_buffer)(j_decompress_ptr);    // 0x18
    void (*skip_input_data)(j_decompress_ptr, long);   // 0x20
    boolean (*resync_to_restart)(j_decompress_ptr, int); // 0x28
    void (*term_source)(j_decompress_ptr);             // 0x30
};

struct JQUANT_TBL {
    uint16 quantval[DCTSIZE2]; // 0x00
    boolean sent_table;        // 0x80
};
struct JHUFF_TBL {
    uint8 bits[17];       // 0x00
    uint8 huffval[256];   // 0x11
    boolean sent_table;   // 0x111
};
VALIDATE_OFFSET(JHUFF_TBL, huffval, 0x11);

struct jpeg_scan_info {
    int comps_in_scan;                    // 0x00
    int component_index[MAX_COMPS_IN_SCAN]; // 0x04
    int Ss;                               // 0x14
    int Se;                               // 0x18
    int Ah;                               // 0x1c
    int Al;                               // 0x20
};
VALIDATE_SIZE(jpeg_scan_info, 0x24);

struct jpeg_component_info {
    int component_id;          // 0x00
    int component_index;       // 0x04
    int h_samp_factor;         // 0x08
    int v_samp_factor;         // 0x0c
    int quant_tbl_no;          // 0x10
    int dc_tbl_no;             // 0x14
    int ac_tbl_no;             // 0x18
    JDIMENSION width_in_blocks;  // 0x1c
    JDIMENSION height_in_blocks; // 0x20
    int DCT_scaled_size;       // 0x24
    JDIMENSION downsampled_width;  // 0x28
    JDIMENSION downsampled_height; // 0x2c
    boolean component_needed;  // 0x30
    int MCU_width;             // 0x34
    int MCU_height;            // 0x38
    int MCU_blocks;            // 0x3c
    int MCU_sample_width;      // 0x40
    int last_col_width;        // 0x44
    int last_row_height;       // 0x48
    JQUANT_TBL* quant_table;   // 0x50
    void* dct_table;           // 0x58
};
VALIDATE_SIZE(jpeg_component_info, 0x60);
VALIDATE_OFFSET(jpeg_component_info, width_in_blocks, 0x1c);
VALIDATE_OFFSET(jpeg_component_info, MCU_width, 0x34);
VALIDATE_OFFSET(jpeg_component_info, last_col_width, 0x44);

// ---- controller public structs (vtable-like method tables) ----
struct jpeg_comp_master {
    void (*prepare_for_pass)(j_compress_ptr); // 0x00
    void (*pass_startup)(j_compress_ptr);     // 0x08
    void (*finish_pass)(j_compress_ptr);      // 0x10
};
struct jpeg_c_main_controller {
    void (*start_pass)(j_compress_ptr, J_BUF_MODE);
    void (*process_data)(j_compress_ptr, JSAMPARRAY*, JDIMENSION*,
                         JDIMENSION);
};
struct jpeg_c_prep_controller {
    void (*start_pass)(j_compress_ptr, boolean);
    void (*pre_process_data)(j_compress_ptr, JSAMPARRAY, JDIMENSION*,
                             JDIMENSION, JSAMPIMAGE, JDIMENSION,
                             JDIMENSION);
};
struct jpeg_c_coef_controller {
    void (*start_pass)(j_compress_ptr, J_BUF_MODE);   // 0x00
    boolean (*compress_data)(j_compress_ptr, JSAMPIMAGE); // 0x08
};
struct jpeg_marker_writer {
    void (*write_file_header)(j_compress_ptr);  // 0x00
    void (*write_frame_header)(j_compress_ptr); // 0x08
    void (*write_scan_header)(j_compress_ptr);  // 0x10
    void (*write_file_trailer)(j_compress_ptr); // 0x18
    void (*write_tables_only)(j_compress_ptr);  // 0x20
    void (*write_marker_header)(j_compress_ptr, int, unsigned int);
    void (*write_marker_byte)(j_compress_ptr, int);
};
struct jpeg_color_converter {
    void (*start_pass)(j_compress_ptr);
    void (*color_convert)(j_compress_ptr, JSAMPARRAY, JSAMPIMAGE,
                          JDIMENSION, int);
};
struct jpeg_downsampler {
    void (*start_pass)(j_compress_ptr); // 0x00
    void (*downsample)(j_compress_ptr, JSAMPIMAGE, JDIMENSION,
                       JSAMPIMAGE, JDIMENSION); // 0x08
};
struct jpeg_forward_dct {
    void (*start_pass)(j_compress_ptr); // 0x00
    void (*forward_DCT)(j_compress_ptr, jpeg_component_info*,
                        JSAMPARRAY, JBLOCKROW, JDIMENSION,
                        JDIMENSION, JDIMENSION); // 0x08
};
struct jpeg_entropy_encoder {
    void (*start_pass)(j_compress_ptr, boolean);    // 0x00
    boolean (*encode_mcu)(j_compress_ptr, JBLOCKARRAY); // 0x08
    void (*finish_pass)(j_compress_ptr);            // 0x10
};

struct jpeg_decomp_master {
    void (*prepare_for_output_pass)(j_decompress_ptr);
    void (*finish_output_pass)(j_decompress_ptr);
    void (*reset_output_state)(j_decompress_ptr);
};
struct jpeg_d_main_controller {
    void (*start_pass)(j_decompress_ptr, J_BUF_MODE);
    void (*process_data)(j_decompress_ptr, JSAMPARRAY, JDIMENSION*,
                         JDIMENSION);
};
struct jpeg_d_coef_controller {
    void (*start_input_pass)(j_decompress_ptr);
    int (*consume_data)(j_decompress_ptr);
    void (*start_output_pass)(j_decompress_ptr);
    JDIMENSION (*decompress_data)(j_decompress_ptr, JSAMPIMAGE);
};
struct jpeg_d_post_controller {
    void (*start_pass)(j_decompress_ptr, J_BUF_MODE);
    void (*post_process_data)(j_decompress_ptr, JSAMPIMAGE,
                              JDIMENSION*, JDIMENSION, JSAMPARRAY,
                              JDIMENSION*, JDIMENSION);
};
struct jpeg_input_controller {
    int (*consume_input)(j_decompress_ptr);
    void (*reset_input_controller)(j_decompress_ptr);
    void (*start_input_pass)(j_decompress_ptr);
    void (*finish_input_pass)(j_decompress_ptr);
    boolean (*has_multiple_scans)(j_decompress_ptr);
};
struct jpeg_marker_reader {
    void (*reset_marker_reader)(j_decompress_ptr);   // 0x00
    int (*read_markers)(j_decompress_ptr);           // 0x08
    boolean (*read_restart_marker)(j_decompress_ptr); // 0x10
    void (*skip_variable)(j_decompress_ptr);         // 0x18
    int discarded_bytes;                             // 0x20
};
struct jpeg_entropy_decoder {
    void (*start_pass)(j_decompress_ptr);              // 0x00
    boolean (*decode_mcu)(j_decompress_ptr, JBLOCKARRAY); // 0x08
};
struct jpeg_inverse_dct {
    void (*start_pass)(j_decompress_ptr);
    void (*inverse_DCT)(j_decompress_ptr, jpeg_component_info*,
                        JCOEF*, JSAMPARRAY, JDIMENSION);
};
struct jpeg_upsampler {
    void (*start_pass)(j_decompress_ptr);
    void (*upsample)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION*,
                     JDIMENSION, JSAMPIMAGE, JDIMENSION*, JDIMENSION);
};
struct jpeg_color_deconverter {
    void (*start_pass)(j_decompress_ptr); // 0x00
    void (*color_convert)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION,
                          JSAMPARRAY, int); // 0x08
};
struct jpeg_color_quantizer {
    void (*start_pass)(j_decompress_ptr, boolean);
    void (*color_quantize)(j_decompress_ptr, JSAMPARRAY, JSAMPARRAY,
                           int);
    void (*finish_pass)(j_decompress_ptr);
};
struct jpeg_saved_marker_struct {
    jpeg_saved_marker_struct* next;
    uint8 marker;
    unsigned int original_length;
    unsigned int data_length;
    uint8* data;
};
using jpeg_saved_marker_ptr = jpeg_saved_marker_struct*;

// Common prefix shared by compress/decompress (DWARF TERAMATI).
struct jpeg_common_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    boolean is_decompressor;   // 0x20
    int global_state;          // 0x24
};

struct jpeg_compress_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    boolean is_decompressor;   // 0x20
    int global_state;          // 0x24
    jpeg_destination_mgr* dest; // 0x28
    JDIMENSION image_width;    // 0x30
    JDIMENSION image_height;   // 0x34
    int input_components;      // 0x38
    J_COLOR_SPACE in_color_space; // 0x3c
    double input_gamma;        // 0x40
    int data_precision;        // 0x48
    int num_components;        // 0x4c
    J_COLOR_SPACE jpeg_color_space; // 0x50
    jpeg_component_info* comp_info; // 0x58
    JQUANT_TBL* quant_tbl_ptrs[NUM_QUANT_TBLS]; // 0x60
    JHUFF_TBL* dc_huff_tbl_ptrs[NUM_HUFF_TBLS]; // 0x80
    JHUFF_TBL* ac_huff_tbl_ptrs[NUM_HUFF_TBLS]; // 0xa0
    uint8 arith_dc_L[NUM_ARITH_TBLS]; // 0xc0
    uint8 arith_dc_U[NUM_ARITH_TBLS]; // 0xd0
    uint8 arith_ac_K[NUM_ARITH_TBLS]; // 0xe0
    int num_scans;             // 0xf0
    const jpeg_scan_info* scan_info; // 0xf8
    boolean raw_data_in;       // 0x100
    boolean arith_code;        // 0x101
    boolean optimize_coding;   // 0x102
    boolean CCIR601_sampling;  // 0x103
    int smoothing_factor;      // 0x104
    J_DCT_METHOD dct_method;   // 0x108
    unsigned int restart_interval; // 0x10c
    int restart_in_rows;       // 0x110
    boolean write_JFIF_header; // 0x114
    uint8 JFIF_major_version;  // 0x115
    uint8 JFIF_minor_version;  // 0x116
    uint8 density_unit;        // 0x117
    uint16 X_density;          // 0x118
    uint16 Y_density;          // 0x11a
    boolean write_Adobe_marker; // 0x11c
    JDIMENSION next_scanline;  // 0x120
    boolean progressive_mode;  // 0x124
    int max_h_samp_factor;     // 0x128
    int max_v_samp_factor;     // 0x12c
    JDIMENSION total_iMCU_rows; // 0x130
    int comps_in_scan;         // 0x134
    jpeg_component_info* cur_comp_info[MAX_COMPS_IN_SCAN]; // 0x138
    JDIMENSION MCUs_per_row;   // 0x158
    JDIMENSION MCU_rows_in_scan; // 0x15c
    int blocks_in_MCU;         // 0x160
    int MCU_membership[C_MAX_BLOCKS_IN_MCU]; // 0x164
    int Ss;                    // 0x18c
    int Se;                    // 0x190
    int Ah;                    // 0x194
    int Al;                    // 0x198
    jpeg_comp_master* master;  // 0x1a0
    jpeg_c_main_controller* main; // 0x1a8
    jpeg_c_prep_controller* prep; // 0x1b0
    jpeg_c_coef_controller* coef; // 0x1b8
    jpeg_marker_writer* marker; // 0x1c0
    jpeg_color_converter* cconvert; // 0x1c8
    jpeg_downsampler* downsample; // 0x1d0
    jpeg_forward_dct* fdct;    // 0x1d8
    jpeg_entropy_encoder* entropy; // 0x1e0
    jpeg_scan_info* script_space; // 0x1e8
    int script_space_size;     // 0x1f0
};
VALIDATE_SIZE(jpeg_compress_struct, 0x1f8);
VALIDATE_OFFSET(jpeg_compress_struct, comp_info, 0x58);
VALIDATE_OFFSET(jpeg_compress_struct, coef, 0x1b8);
VALIDATE_OFFSET(jpeg_compress_struct, Ss, 0x18c);

struct jpeg_decompress_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    boolean is_decompressor;   // 0x20
    int global_state;          // 0x24
    jpeg_source_mgr* src;      // 0x28
    JDIMENSION image_width;    // 0x30
    JDIMENSION image_height;   // 0x34
    int num_components;        // 0x38
    J_COLOR_SPACE jpeg_color_space; // 0x3c
    J_COLOR_SPACE out_color_space;  // 0x40
    unsigned int scale_num;    // 0x44
    unsigned int scale_denom;  // 0x48
    double output_gamma;       // 0x50
    boolean buffered_image;    // 0x58
    boolean raw_data_out;      // 0x59
    J_DCT_METHOD dct_method;   // 0x5c
    boolean do_fancy_upsampling; // 0x60
    boolean do_block_smoothing;  // 0x61
    boolean quantize_colors;   // 0x62
    J_DITHER_MODE dither_mode; // 0x64
    boolean two_pass_quantize; // 0x68
    int desired_number_of_colors; // 0x6c
    boolean enable_1pass_quant; // 0x70
    boolean enable_external_quant; // 0x71
    boolean enable_2pass_quant; // 0x72
    JDIMENSION output_width;   // 0x74
    JDIMENSION output_height;  // 0x78
    int out_color_components;  // 0x7c
    int output_components;     // 0x80
    int rec_outbuf_height;     // 0x84
    int actual_number_of_colors; // 0x88
    JSAMPARRAY colormap;       // 0x90
    JDIMENSION output_scanline; // 0x98
    int input_scan_number;     // 0x9c
    JDIMENSION input_iMCU_row; // 0xa0
    int output_scan_number;    // 0xa4
    JDIMENSION output_iMCU_row; // 0xa8
    int (*coef_bits)[DCTSIZE2]; // 0xb0
    JQUANT_TBL* quant_tbl_ptrs[NUM_QUANT_TBLS]; // 0xb8
    JHUFF_TBL* dc_huff_tbl_ptrs[NUM_HUFF_TBLS]; // 0xd8
    JHUFF_TBL* ac_huff_tbl_ptrs[NUM_HUFF_TBLS]; // 0xf8
    int data_precision;        // 0x118
    jpeg_component_info* comp_info; // 0x120
    boolean progressive_mode;  // 0x128
    boolean arith_code;        // 0x129
    uint8 arith_dc_L[NUM_ARITH_TBLS]; // 0x12a
    uint8 arith_dc_U[NUM_ARITH_TBLS]; // 0x13a
    uint8 arith_ac_K[NUM_ARITH_TBLS]; // 0x14a
    unsigned int restart_interval; // 0x15c
    boolean saw_JFIF_marker;   // 0x160
    uint8 JFIF_major_version;  // 0x161
    uint8 JFIF_minor_version;  // 0x162
    uint8 density_unit;        // 0x163
    uint16 X_density;          // 0x164
    uint16 Y_density;          // 0x166
    boolean saw_Adobe_marker;  // 0x168
    uint8 Adobe_transform;     // 0x169
    boolean CCIR601_sampling;  // 0x16a
    jpeg_saved_marker_ptr marker_list; // 0x170
    int max_h_samp_factor;     // 0x178
    int max_v_samp_factor;     // 0x17c
    int min_DCT_scaled_size;   // 0x180
    JDIMENSION total_iMCU_rows; // 0x184
    JSAMPLE* sample_range_limit; // 0x188
    int comps_in_scan;         // 0x190
    jpeg_component_info* cur_comp_info[MAX_COMPS_IN_SCAN]; // 0x198
    JDIMENSION MCUs_per_row;   // 0x1b8
    JDIMENSION MCU_rows_in_scan; // 0x1bc
    int blocks_in_MCU;         // 0x1c0
    int MCU_membership[D_MAX_BLOCKS_IN_MCU]; // 0x1c4
    int Ss;                    // 0x1ec
    int Se;                    // 0x1f0
    int Ah;                    // 0x1f4
    int Al;                    // 0x1f8
    int unread_marker;         // 0x1fc
    jpeg_decomp_master* master; // 0x200
    jpeg_d_main_controller* main; // 0x208
    jpeg_d_coef_controller* coef; // 0x210
    jpeg_d_post_controller* post; // 0x218
    jpeg_input_controller* inputctl; // 0x220
    jpeg_marker_reader* marker; // 0x228
    jpeg_entropy_decoder* entropy; // 0x230
    jpeg_inverse_dct* idct;    // 0x238
    jpeg_upsampler* upsample;  // 0x240
    jpeg_color_deconverter* cconvert; // 0x248
    jpeg_color_quantizer* cquantize; // 0x250
};
VALIDATE_SIZE(jpeg_decompress_struct, 0x258);
VALIDATE_OFFSET(jpeg_decompress_struct, comp_info, 0x120);
VALIDATE_OFFSET(jpeg_decompress_struct, entropy, 0x230);
VALIDATE_OFFSET(jpeg_decompress_struct, Ss, 0x1ec);

struct backing_store_struct {
    void (*read_backing_store)(j_common_ptr, backing_store_ptr, void*,
                               long, long);   // 0x00
    void (*write_backing_store)(j_common_ptr, backing_store_ptr,
                                void*, long, long); // 0x08
    void (*close_backing_store)(j_common_ptr, backing_store_ptr); // 0x10
    __sFILE* temp_file;  // 0x18
    char temp_name[64];    // 0x20
};
VALIDATE_SIZE(backing_store_struct, 0x60);

// ---- private controller structs (alloc sizes TERAMATI) ----
struct my_c_coef_controller {
    jpeg_c_coef_controller pub;   // 0x00
    JDIMENSION iMCU_row_num;      // 0x10
    JDIMENSION mcu_ctr;           // 0x14
    int MCU_vert_offset;          // 0x18
    int MCU_rows_per_iMCU_row;    // 0x1c
    JBLOCKROW buffer[C_MAX_BLOCKS_IN_MCU]; // 0x20 (10 workspace)
    jvirt_barray_ptr whole_image[MAX_COMPONENTS]; // 0x70
};
VALIDATE_SIZE(my_c_coef_controller, 0x90);
VALIDATE_OFFSET(my_c_coef_controller, buffer, 0x20);
VALIDATE_OFFSET(my_c_coef_controller, whole_image, 0x70);

struct my_master_control {
    jpeg_comp_master pub;    // 0x00
    boolean call_pass_startup; // 0x18
    boolean is_last_pass;    // 0x19
    char pad_[6];            // 0x1a
    int pass_type;           // 0x20
    int pass_number;         // 0x24
    int total_passes;        // 0x28
    int scan_number;         // 0x2c
};
VALIDATE_SIZE(my_master_control, 0x30);
VALIDATE_OFFSET(my_master_control, pass_type, 0x20);
VALIDATE_OFFSET(my_master_control, pass_number, 0x24);

using downsample_method_ptr = void (*)(j_compress_ptr,
                                       jpeg_component_info*,
                                       JSAMPARRAY, JSAMPARRAY);
struct my_downsampler {
    jpeg_downsampler pub;     // 0x00
    boolean need_expand;      // 0x10
    downsample_method_ptr methods[MAX_COMPONENTS]; // 0x18
};
VALIDATE_SIZE(my_downsampler, 0x38);
VALIDATE_OFFSET(my_downsampler, methods, 0x18);

struct my_color_deconverter {
    jpeg_color_deconverter pub; // 0x00
    int* Cr_r_tab;              // 0x10
    int* Cb_b_tab;              // 0x18
    int* Cr_g_tab;              // 0x20
    int* Cb_g_tab;              // 0x28
};
VALIDATE_SIZE(my_color_deconverter, 0x30);

struct d_derived_tbl {
    int maxcode[18];      // 0x000
    int valoffset[18];    // 0x048 (pub at 0x090; index 17 written)
    JHUFF_TBL* pub;       // 0x090
    int look_nbits[256];  // 0x098
    uint8 look_sym[256];  // 0x498
};
VALIDATE_SIZE(d_derived_tbl, 0x598);
VALIDATE_OFFSET(d_derived_tbl, pub, 0x90);
VALIDATE_OFFSET(d_derived_tbl, look_nbits, 0x98);
VALIDATE_OFFSET(d_derived_tbl, look_sym, 0x498);

struct bitread_working_state {
    const JSAMPLE* next_input_byte; // 0x00
    std::size_t bytes_in_buffer;    // 0x08
    int get_buffer;                 // 0x10
    int bits_left;                  // 0x14
    j_decompress_ptr cinfo;         // 0x18
};
VALIDATE_SIZE(bitread_working_state, 0x20);

struct my_huff_decoder {
    jpeg_entropy_decoder pub;   // 0x00
    boolean insufficient_data;  // 0x10
    char pad_[7];               // 0x11
    int bit_buffer;             // 0x18
    int bits_left;              // 0x1c
    int last_dc_val[MAX_COMPS_IN_SCAN]; // 0x20
    int restarts_to_go;         // 0x30
    d_derived_tbl* dc_derived_tbls[NUM_HUFF_TBLS]; // 0x38
    d_derived_tbl* ac_derived_tbls[NUM_HUFF_TBLS]; // 0x58
    d_derived_tbl* dc_cur_tbls[D_MAX_BLOCKS_IN_MCU]; // 0x78
    d_derived_tbl* ac_cur_tbls[D_MAX_BLOCKS_IN_MCU]; // 0xc8
    boolean needed[D_MAX_BLOCKS_IN_MCU];    // 0x118
    boolean corrected[D_MAX_BLOCKS_IN_MCU]; // 0x122
};
VALIDATE_SIZE(my_huff_decoder, 0x130);
VALIDATE_OFFSET(my_huff_decoder, dc_derived_tbls, 0x38);
VALIDATE_OFFSET(my_huff_decoder, dc_cur_tbls, 0x78);
VALIDATE_OFFSET(my_huff_decoder, needed, 0x118);
VALIDATE_OFFSET(my_huff_decoder, corrected, 0x122);

struct my_src_mgr {
    jpeg_source_mgr pub;    // 0x00
    __sFILE* infile;      // 0x38
    JSAMPROW buffer;        // 0x40
    boolean start_of_file;  // 0x48
};
VALIDATE_SIZE(my_src_mgr, 0x50);
VALIDATE_OFFSET(my_src_mgr, infile, 0x38);
VALIDATE_OFFSET(my_src_mgr, buffer, 0x40);

// ---- the 49 assigned functions (addresses TERAMATI) ----
// Non-static (external linkage in the original):
void jinit_c_coef_controller(jpeg_compress_struct*, boolean); // 0x5630A4
void jinit_c_master_control(jpeg_compress_struct*, boolean);  // 0x5687CC
void jinit_downsampler(jpeg_compress_struct*);                // 0x56A234
void jpeg_stdio_src(jpeg_decompress_struct*, __sFILE*);       // 0x56BC4C
void jinit_color_deconverter(jpeg_decompress_struct*);        // 0x56C2E0
void jpeg_make_d_derived_tbl(jpeg_decompress_struct*, boolean, int,
                             d_derived_tbl**);                // 0x56CC64
boolean jpeg_fill_bit_buffer(bitread_working_state*, int, int,
                             int);                            // 0x56CFAC
int jpeg_huff_decode(bitread_working_state*, int, int,
                     d_derived_tbl*, int);                    // 0x56D110
void jinit_huff_decoder(jpeg_decompress_struct*);             // 0x56D23C
jpeg_error_mgr* jpeg_std_error(jpeg_error_mgr*);              // 0x571A30
void* jpeg_get_small(jpeg_common_struct*, std::size_t);       // 0x57376C
void jpeg_free_small(jpeg_common_struct*, void*, std::size_t); // 0x573774
void* jpeg_get_large(jpeg_common_struct*, std::size_t);       // 0x57377C
void jpeg_free_large(jpeg_common_struct*, void*, std::size_t); // 0x573784
long jpeg_mem_available(jpeg_common_struct*, long, long,
                        long);                                // 0x57378C
void jpeg_open_backing_store(jpeg_common_struct*,
                             backing_store_struct*, long);    // 0x573794
long jpeg_mem_init(jpeg_common_struct*);                      // 0x5737AC
void jpeg_mem_term(jpeg_common_struct*);                      // 0x5737B4

// File-static in the original (_ZL mangling); declared static
// here so the implementation TU's definitions keep internal
// linkage. Host tests reach them through the method tables.
#ifdef L09_JPEG_IMPLEMENTATION
static void start_pass_coef(jpeg_compress_struct*, J_BUF_MODE); // 0x5631E4
static boolean compress_data(jpeg_compress_struct*, JSAMPIMAGE); // 0x563300
static boolean compress_first_pass(jpeg_compress_struct*,
                                   JSAMPIMAGE);               // 0x5635F4
static boolean compress_output(jpeg_compress_struct*,
                               JSAMPIMAGE);                   // 0x5638E0
static void prepare_for_pass(jpeg_compress_struct*);          // 0x568B68
static void pass_startup(jpeg_compress_struct*);              // 0x568F00
static void finish_pass_master(jpeg_compress_struct*);        // 0x568F3C
static void per_scan_setup(jpeg_compress_struct*);            // 0x568FC8
static void start_pass_downsample(jpeg_compress_struct*);     // 0x56A3C8
static void sep_downsample(jpeg_compress_struct*, JSAMPIMAGE,
                           JDIMENSION, JSAMPIMAGE,
                           JDIMENSION);                       // 0x56A3CC
static void fullsize_downsample(jpeg_compress_struct*,
                                jpeg_component_info*, JSAMPARRAY,
                                JSAMPARRAY);                  // 0x56A46C
static void h2v1_downsample(jpeg_compress_struct*,
                            jpeg_component_info*, JSAMPARRAY,
                            JSAMPARRAY);                      // 0x56A51C
static void h2v2_downsample(jpeg_compress_struct*,
                            jpeg_component_info*, JSAMPARRAY,
                            JSAMPARRAY);                      // 0x56A624
static void int_downsample(jpeg_compress_struct*,
                           jpeg_component_info*, JSAMPARRAY,
                           JSAMPARRAY);                       // 0x56A74C
static void init_source(jpeg_decompress_struct*);             // 0x56BCF4
static boolean fill_input_buffer(jpeg_decompress_struct*);    // 0x56BD04
static void skip_input_data(jpeg_decompress_struct*, long);   // 0x56BDAC
static void term_source(jpeg_decompress_struct*);             // 0x56BEA8
static void start_pass_dcolor(jpeg_decompress_struct*);       // 0x56C6C4
static void grayscale_convert(jpeg_decompress_struct*, JSAMPIMAGE,
                              JDIMENSION, JSAMPARRAY,
                              int);                           // 0x56C6C8
static void ycc_rgb_convert(jpeg_decompress_struct*, JSAMPIMAGE,
                            JDIMENSION, JSAMPARRAY, int);     // 0x56C6E4
static void gray_rgb_convert(jpeg_decompress_struct*, JSAMPIMAGE,
                             JDIMENSION, JSAMPARRAY,
                             int);                            // 0x56C7B0
static void null_convert(jpeg_decompress_struct*, JSAMPIMAGE,
                         JDIMENSION, JSAMPARRAY, int);        // 0x56C814
static void ycck_cmyk_convert(jpeg_decompress_struct*, JSAMPIMAGE,
                              JDIMENSION, JSAMPARRAY,
                              int);                           // 0x56C888
static void start_pass_huff_decoder(jpeg_decompress_struct*); // 0x56D298
static boolean decode_mcu(jpeg_decompress_struct*,
                          JBLOCKARRAY);                       // 0x56D418
static void error_exit(jpeg_common_struct*);                  // 0x571A88
static void emit_message(jpeg_common_struct*, int);           // 0x571AB4
static void output_message(jpeg_common_struct*);              // 0x571B18
static void format_message(jpeg_common_struct*, char*);       // 0x571B84
static void reset_error_mgr(jpeg_common_struct*);             // 0x571C54
#endif // L09_JPEG_IMPLEMENTATION
