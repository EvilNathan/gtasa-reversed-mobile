#pragma once

#include "../../core/Types.h"

#include <cstddef>

// L08_jpeg — libjpeg (IJG v6b, JPEG_LIB_VERSION 62 TERAMATI) chunk:
// Jcapimin.c, JCCOLOR.C, JCHUFF.C, JCPARAM.C, Jdapimin.c, JDSAMPLE.C.
// 51 functions reimplemented in L08Jpeg.cpp from arm64 disassembly +
// DWARF of libGTASA.so SHA-256 ab39a4ce...073355 (assignment target).
// Status: reversed, NOT verified on device.
// Claims TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Upstream libjpeg-6b used only as
// logic/name reference; quirks below are from the disassembly:
//  - JCS_RGB input requires input_components == 4 and the RGB
//    converters stride 4 bytes/pixel (RGBA, alpha ignored).
//  - jpeg_set_colorspace/default never write component_index.
//  - encode_mcu_huff returns FALSE on output suspension WITHOUT
//    saving local state back (dest/entropy/last_dc unchanged).

using boolean = unsigned char;
using JSAMPLE = unsigned char;
using JOCTET = unsigned char;
using UINT8 = unsigned char;
using UINT16 = unsigned short;
using JDIMENSION = unsigned int;
using JSAMPARRAY = JSAMPLE**;
using JSAMPIMAGE = JSAMPARRAY*;
using JBLOCK = short[64];
using JBLOCKROW = JBLOCK*;
using JBLOCKARRAY = JBLOCKROW*;

enum J_COLOR_SPACE {
    JCS_UNKNOWN = 0,
    JCS_GRAYSCALE = 1,
    JCS_RGB = 2,
    JCS_YCbCr = 3,
    JCS_CMYK = 4,
    JCS_YCCK = 5
};
enum J_DCT_METHOD { JDCT_ISLOW = 0, JDCT_IFAST = 1, JDCT_FLOAT = 2 };
enum J_DITHER_MODE { JDITHER_NONE = 0, JDITHER_ORDERED = 1, JDITHER_FS = 2 };

struct jpeg_common_struct;
struct jpeg_compress_struct;
struct jpeg_decompress_struct;
using j_common_ptr = jpeg_common_struct*;
using j_compress_ptr = jpeg_compress_struct*;
using j_decompress_ptr = jpeg_decompress_struct*;

struct jpeg_error_mgr {
    void (*error_exit)(j_common_ptr);                    // 0x00
    void (*emit_message)(j_common_ptr, int);             // 0x08
    void (*output_message)(j_common_ptr);                // 0x10
    void (*format_message)(j_common_ptr, char*);         // 0x18
    void (*reset_error_mgr)(j_common_ptr);               // 0x20
    int msg_code;                                        // 0x28
    union {
        int i[8];
        char s[80];
    } msg_parm;                                          // 0x2c
    int trace_level;                                     // 0x7c
    long num_warnings;                                   // 0x80
    const char* const* jpeg_message_table;               // 0x88
    int last_jpeg_message;                               // 0x90
    const char* const* addon_message_table;              // 0x98
    int first_addon_message;                             // 0xa0
    int last_addon_message;                              // 0xa4
};
VALIDATE_SIZE(jpeg_error_mgr, 0xa8);
VALIDATE_OFFSET(jpeg_error_mgr, msg_code, 0x28);
VALIDATE_OFFSET(jpeg_error_mgr, trace_level, 0x7c);

struct jvirt_sarray_control;
struct jvirt_barray_control;
using jvirt_sarray_ptr = jvirt_sarray_control*;
using jvirt_barray_ptr = jvirt_barray_control*;

struct jpeg_memory_mgr {
    void* (*alloc_small)(j_common_ptr, int, std::size_t);        // 0x00
    void* (*alloc_large)(j_common_ptr, int, std::size_t);        // 0x08
    JSAMPARRAY (*alloc_sarray)(j_common_ptr, int, JDIMENSION,
                               JDIMENSION);                      // 0x10
    JBLOCKARRAY (*alloc_barray)(j_common_ptr, int, JDIMENSION,
                                JDIMENSION);                     // 0x18
    jvirt_sarray_ptr (*request_virt_sarray)(j_common_ptr, int, boolean,
                                            JDIMENSION, JDIMENSION,
                                            JDIMENSION);         // 0x20
    jvirt_barray_ptr (*request_virt_barray)(j_common_ptr, int, boolean,
                                            JDIMENSION, JDIMENSION,
                                            JDIMENSION);         // 0x28
    void (*realize_virt_arrays)(j_common_ptr);                   // 0x30
    JSAMPARRAY (*access_virt_sarray)(j_common_ptr, jvirt_sarray_ptr,
                                     JDIMENSION, JDIMENSION,
                                     boolean);                   // 0x38
    JBLOCKARRAY (*access_virt_barray)(j_common_ptr, jvirt_barray_ptr,
                                      JDIMENSION, JDIMENSION,
                                      boolean);                  // 0x40
    void (*free_pool)(j_common_ptr, int);                        // 0x48
    void (*self_destruct)(j_common_ptr);                         // 0x50
    long max_memory_to_use;                                      // 0x58
    long max_alloc_chunk;                                        // 0x60
};
VALIDATE_SIZE(jpeg_memory_mgr, 0x68);

struct jpeg_progress_mgr {
    void (*progress_monitor)(j_common_ptr);  // 0x00
    long pass_counter;                       // 0x08
    long pass_limit;                         // 0x10
    int completed_passes;                    // 0x18
    int total_passes;                        // 0x1c
};
VALIDATE_SIZE(jpeg_progress_mgr, 0x20);

struct JQUANT_TBL {
    UINT16 quantval[64];  // 0x00
    boolean sent_table;   // 0x80
};
VALIDATE_SIZE(JQUANT_TBL, 0x82);

struct JHUFF_TBL {
    UINT8 bits[17];       // 0x00
    UINT8 huffval[256];   // 0x11
    boolean sent_table;   // 0x111
};
VALIDATE_SIZE(JHUFF_TBL, 0x112);
VALIDATE_OFFSET(JHUFF_TBL, sent_table, 0x111);

struct jpeg_component_info {
    int component_id;              // 0x00
    int component_index;           // 0x04
    int h_samp_factor;             // 0x08
    int v_samp_factor;             // 0x0c
    int quant_tbl_no;              // 0x10
    int dc_tbl_no;                 // 0x14
    int ac_tbl_no;                 // 0x18
    JDIMENSION width_in_blocks;    // 0x1c
    JDIMENSION height_in_blocks;   // 0x20
    int DCT_scaled_size;           // 0x24
    JDIMENSION downsampled_width;  // 0x28
    JDIMENSION downsampled_height; // 0x2c
    boolean component_needed;      // 0x30
    int MCU_width;                 // 0x34
    int MCU_height;                // 0x38
    int MCU_blocks;                // 0x3c
    int MCU_sample_width;          // 0x40
    int last_col_width;            // 0x44
    int last_row_height;           // 0x48
    JQUANT_TBL* quant_table;       // 0x50
    void* dct_table;               // 0x58
};
VALIDATE_SIZE(jpeg_component_info, 0x60);
VALIDATE_OFFSET(jpeg_component_info, quant_table, 0x50);

struct jpeg_scan_info {
    int comps_in_scan;
    int component_index[4];
    int Ss, Se, Ah, Al;
};
struct jpeg_saved_marker_struct;
using jpeg_saved_marker_ptr = jpeg_saved_marker_struct*;

// Controller structs: only the slots this chunk calls (DWARF sizes
// for the public parts; private tails in L08Jpeg.cpp).
struct jpeg_comp_master {
    void (*prepare_for_pass)(j_compress_ptr);  // 0x00
    void (*pass_startup)(j_compress_ptr);      // 0x08 (INFERENSI name)
    void (*finish_pass)(j_compress_ptr);       // 0x10
    boolean pass_type;                         // 0x18 (INFERENSI)
    boolean is_last_pass;                      // 0x19
};
struct jpeg_c_main_controller {
    void (*start_pass)(j_compress_ptr, int);
    void (*process_data)(j_compress_ptr, JSAMPARRAY, JDIMENSION*,
                         JDIMENSION);
};
struct jpeg_c_prep_controller {
    void (*start_pass)(j_compress_ptr, int);
    void (*pre_process_data)(j_compress_ptr, JSAMPARRAY, JDIMENSION*,
                             JDIMENSION, JSAMPIMAGE, JDIMENSION*,
                             JDIMENSION);
};
struct jpeg_c_coef_controller {
    void (*start_pass)(j_compress_ptr, int);
    boolean (*compress_data)(j_compress_ptr, JSAMPIMAGE);  // 0x08
};
struct jpeg_marker_writer {
    void (*write_file_header)(j_compress_ptr);             // 0x00
    void (*write_frame_header)(j_compress_ptr);            // 0x08
    void (*write_scan_header)(j_compress_ptr);             // 0x10
    void (*write_file_trailer)(j_compress_ptr);            // 0x18
    void (*write_tables_only)(j_compress_ptr);             // 0x20
    void (*write_marker_header)(j_compress_ptr, int,
                                unsigned int);             // 0x28
    void (*write_marker_byte)(j_compress_ptr, int);        // 0x30
};
VALIDATE_SIZE(jpeg_marker_writer, 0x38);
struct jpeg_color_converter {
    void (*start_pass)(j_compress_ptr);                    // 0x00
    void (*color_convert)(j_compress_ptr, JSAMPARRAY, JSAMPIMAGE,
                          JDIMENSION, int);                // 0x08
};
VALIDATE_SIZE(jpeg_color_converter, 0x10);
struct jpeg_downsampler {
    void (*start_pass)(j_compress_ptr);
    void (*downsample)(j_compress_ptr, JSAMPIMAGE, JDIMENSION,
                       JSAMPIMAGE, JDIMENSION);
};
struct jpeg_forward_dct {
    void (*start_pass)(j_compress_ptr);
    void (*forward_DCT)(j_compress_ptr, jpeg_component_info*, JSAMPARRAY,
                        JBLOCKROW, JDIMENSION, JDIMENSION, JDIMENSION);
};
struct jpeg_entropy_encoder {
    void (*start_pass)(j_compress_ptr, boolean);           // 0x00
    boolean (*encode_mcu)(j_compress_ptr, JBLOCKROW*);     // 0x08
    void (*finish_pass)(j_compress_ptr);                   // 0x10
};
VALIDATE_SIZE(jpeg_entropy_encoder, 0x18);

struct jpeg_destination_mgr {
    JOCTET* next_output_byte;                              // 0x00
    std::size_t free_in_buffer;                            // 0x08
    void (*init_destination)(j_compress_ptr);              // 0x10
    boolean (*empty_output_buffer)(j_compress_ptr);        // 0x18
    void (*term_destination)(j_compress_ptr);              // 0x20
};
VALIDATE_SIZE(jpeg_destination_mgr, 0x28);

struct jpeg_compress_struct {
    jpeg_error_mgr* err;                    // 0x00
    jpeg_memory_mgr* mem;                   // 0x08
    jpeg_progress_mgr* progress;            // 0x10
    void* client_data;                      // 0x18
    boolean is_decompressor;                // 0x20
    int global_state;                       // 0x24
    jpeg_destination_mgr* dest;             // 0x28
    JDIMENSION image_width;                 // 0x30
    JDIMENSION image_height;                // 0x34
    int input_components;                   // 0x38
    J_COLOR_SPACE in_color_space;           // 0x3c
    double input_gamma;                     // 0x40
    int data_precision;                     // 0x48
    int num_components;                     // 0x4c
    J_COLOR_SPACE jpeg_color_space;         // 0x50
    jpeg_component_info* comp_info;         // 0x58
    JQUANT_TBL* quant_tbl_ptrs[4];          // 0x60
    JHUFF_TBL* dc_huff_tbl_ptrs[4];         // 0x80
    JHUFF_TBL* ac_huff_tbl_ptrs[4];         // 0xa0
    UINT8 arith_dc_L[16];                   // 0xc0
    UINT8 arith_dc_U[16];                   // 0xd0
    UINT8 arith_ac_K[16];                   // 0xe0
    int num_scans;                          // 0xf0
    const jpeg_scan_info* scan_info;        // 0xf8
    boolean raw_data_in;                    // 0x100
    boolean arith_code;                     // 0x101
    boolean optimize_coding;                // 0x102
    boolean CCIR601_sampling;               // 0x103
    int smoothing_factor;                   // 0x104
    J_DCT_METHOD dct_method;                // 0x108
    unsigned int restart_interval;          // 0x10c
    int restart_in_rows;                    // 0x110
    boolean write_JFIF_header;              // 0x114
    UINT8 JFIF_major_version;               // 0x115
    UINT8 JFIF_minor_version;               // 0x116
    UINT8 density_unit;                     // 0x117
    UINT16 X_density;                       // 0x118
    UINT16 Y_density;                       // 0x11a
    boolean write_Adobe_marker;             // 0x11c
    JDIMENSION next_scanline;               // 0x120
    boolean progressive_mode;               // 0x124
    int max_h_samp_factor;                  // 0x128
    int max_v_samp_factor;                  // 0x12c
    JDIMENSION total_iMCU_rows;             // 0x130
    int comps_in_scan;                      // 0x134
    jpeg_component_info* cur_comp_info[4];  // 0x138
    JDIMENSION MCUs_per_row;                // 0x158
    JDIMENSION MCU_rows_in_scan;            // 0x15c
    int blocks_in_MCU;                      // 0x160
    int MCU_membership[10];                 // 0x164
    int Ss;                                 // 0x18c
    int Se;                                 // 0x190
    int Ah;                                 // 0x194
    int Al;                                 // 0x198
    jpeg_comp_master* master;               // 0x1a0
    jpeg_c_main_controller* main;           // 0x1a8
    jpeg_c_prep_controller* prep;           // 0x1b0
    jpeg_c_coef_controller* coef;           // 0x1b8
    jpeg_marker_writer* marker;             // 0x1c0
    jpeg_color_converter* cconvert;         // 0x1c8
    jpeg_downsampler* downsample;           // 0x1d0
    jpeg_forward_dct* fdct;                 // 0x1d8
    jpeg_entropy_encoder* entropy;          // 0x1e0
    jpeg_scan_info* script_space;           // 0x1e8
    int script_space_size;                  // 0x1f0
};
VALIDATE_SIZE(jpeg_compress_struct, 0x1f8);
VALIDATE_OFFSET(jpeg_compress_struct, comp_info, 0x58);
VALIDATE_OFFSET(jpeg_compress_struct, entropy, 0x1e0);

struct jpeg_decomp_master {
    void (*prepare_for_output_pass)(j_decompress_ptr);  // 0x00
    void (*finish_output_pass)(j_decompress_ptr);       // 0x08
};
struct jpeg_d_main_controller {
    void (*start_pass)(j_decompress_ptr, int);
    void (*process_data)(j_decompress_ptr, JSAMPARRAY, JDIMENSION*,
                         JDIMENSION);
};
struct jpeg_d_coef_controller {
    void (*start_input_pass)(j_decompress_ptr);
    int (*consume_data)(j_decompress_ptr);
    void (*start_output_pass)(j_decompress_ptr);
    int (*decompress_data)(j_decompress_ptr, JSAMPIMAGE);
};
struct jpeg_d_post_controller {
    void (*start_pass)(j_decompress_ptr, int);
    void (*post_process_data)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION*,
                              JDIMENSION, JSAMPARRAY, JDIMENSION*,
                              JDIMENSION);
};
struct jpeg_input_controller {
    int (*consume_input)(j_decompress_ptr);             // 0x00
    void (*reset_input_controller)(j_decompress_ptr);   // 0x08
    void (*start_input_pass)(j_decompress_ptr);         // 0x10
    void (*finish_input_pass)(j_decompress_ptr);        // 0x18
    boolean has_multiple_scans;                         // 0x20
    boolean eoi_reached;                                // 0x21
};
VALIDATE_SIZE(jpeg_input_controller, 0x28);
struct jpeg_marker_reader {
    void (*reset_marker_reader)(j_decompress_ptr);
    int (*read_markers)(j_decompress_ptr);
    void (*save_marker)(j_decompress_ptr, int, unsigned int);
};
struct jpeg_entropy_decoder {
    void (*start_pass)(j_decompress_ptr);
    boolean (*decode_mcu)(j_decompress_ptr, JBLOCKROW*);
};
struct jpeg_inverse_dct {
    void (*start_pass)(j_decompress_ptr);
    void (*inverse_DCT)(j_decompress_ptr, jpeg_component_info*,
                        short*, JSAMPARRAY, JDIMENSION);
};
struct jpeg_upsampler {
    void (*start_pass)(j_decompress_ptr);               // 0x00
    void (*upsample)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION*,
                     JDIMENSION, JSAMPARRAY, JDIMENSION*,
                     JDIMENSION);                       // 0x08
    boolean need_context_rows;                          // 0x10
};
VALIDATE_SIZE(jpeg_upsampler, 0x18);
struct jpeg_color_deconverter {
    void (*start_pass)(j_decompress_ptr);
    void (*color_convert)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION,
                          JSAMPARRAY, int);
};
struct jpeg_color_quantizer {
    void (*start_pass)(j_decompress_ptr, boolean);
    void (*color_quantize)(j_decompress_ptr, JSAMPARRAY, JSAMPARRAY,
                           int);
    void (*finish_pass)(j_decompress_ptr);
    void (*new_color_map)(j_decompress_ptr);
};

struct jpeg_source_mgr {
    const JOCTET* next_input_byte;                      // 0x00
    std::size_t bytes_in_buffer;                        // 0x08
    void (*init_source)(j_decompress_ptr);              // 0x10
    boolean (*fill_input_buffer)(j_decompress_ptr);     // 0x18
    void (*skip_input_data)(j_decompress_ptr, long);    // 0x20
    boolean (*resync_to_restart)(j_decompress_ptr, int);// 0x28
    void (*term_source)(j_decompress_ptr);              // 0x30
};
VALIDATE_SIZE(jpeg_source_mgr, 0x38);

struct jpeg_decompress_struct {
    jpeg_error_mgr* err;                    // 0x00
    jpeg_memory_mgr* mem;                   // 0x08
    jpeg_progress_mgr* progress;            // 0x10
    void* client_data;                      // 0x18
    boolean is_decompressor;                // 0x20
    int global_state;                       // 0x24
    jpeg_source_mgr* src;                   // 0x28
    JDIMENSION image_width;                 // 0x30
    JDIMENSION image_height;                // 0x34
    int num_components;                     // 0x38
    J_COLOR_SPACE jpeg_color_space;         // 0x3c
    J_COLOR_SPACE out_color_space;          // 0x40
    unsigned int scale_num;                 // 0x44
    unsigned int scale_denom;               // 0x48
    double output_gamma;                    // 0x50
    boolean buffered_image;                 // 0x58
    boolean raw_data_out;                   // 0x59
    J_DCT_METHOD dct_method;                // 0x5c
    boolean do_fancy_upsampling;            // 0x60
    boolean do_block_smoothing;             // 0x61
    boolean quantize_colors;                // 0x62
    J_DITHER_MODE dither_mode;              // 0x64
    boolean two_pass_quantize;              // 0x68
    int desired_number_of_colors;           // 0x6c
    boolean enable_1pass_quant;             // 0x70
    boolean enable_external_quant;          // 0x71
    boolean enable_2pass_quant;             // 0x72
    JDIMENSION output_width;                // 0x74
    JDIMENSION output_height;               // 0x78
    int out_color_components;               // 0x7c
    int output_components;                  // 0x80
    int rec_outbuf_height;                  // 0x84
    int actual_number_of_colors;            // 0x88
    JSAMPARRAY colormap;                    // 0x90
    JDIMENSION output_scanline;             // 0x98
    int input_scan_number;                  // 0x9c
    JDIMENSION input_iMCU_row;              // 0xa0
    int output_scan_number;                 // 0xa4
    JDIMENSION output_iMCU_row;             // 0xa8
    int (*coef_bits)[64];                   // 0xb0
    JQUANT_TBL* quant_tbl_ptrs[4];          // 0xb8
    JHUFF_TBL* dc_huff_tbl_ptrs[4];         // 0xd8
    JHUFF_TBL* ac_huff_tbl_ptrs[4];         // 0xf8
    int data_precision;                     // 0x118
    jpeg_component_info* comp_info;         // 0x120
    boolean progressive_mode;               // 0x128
    boolean arith_code;                     // 0x129
    UINT8 arith_dc_L[16];                   // 0x12a
    UINT8 arith_dc_U[16];                   // 0x13a
    UINT8 arith_ac_K[16];                   // 0x14a
    unsigned int restart_interval;          // 0x15c
    boolean saw_JFIF_marker;                // 0x160
    UINT8 JFIF_major_version;               // 0x161
    UINT8 JFIF_minor_version;               // 0x162
    UINT8 density_unit;                     // 0x163
    UINT16 X_density;                       // 0x164
    UINT16 Y_density;                       // 0x166
    boolean saw_Adobe_marker;               // 0x168
    UINT8 Adobe_transform;                  // 0x169
    boolean CCIR601_sampling;               // 0x16a
    jpeg_saved_marker_ptr marker_list;      // 0x170
    int max_h_samp_factor;                  // 0x178
    int max_v_samp_factor;                  // 0x17c
    int min_DCT_scaled_size;                // 0x180
    JDIMENSION total_iMCU_rows;             // 0x184
    JSAMPLE* sample_range_limit;            // 0x188
    int comps_in_scan;                      // 0x190
    jpeg_component_info* cur_comp_info[4];  // 0x198
    JDIMENSION MCUs_per_row;                // 0x1b8
    JDIMENSION MCU_rows_in_scan;            // 0x1bc
    int blocks_in_MCU;                      // 0x1c0
    int MCU_membership[10];                 // 0x1c4
    int Ss;                                 // 0x1ec
    int Se;                                 // 0x1f0
    int Ah;                                 // 0x1f4
    int Al;                                 // 0x1f8
    int unread_marker;                      // 0x1fc
    jpeg_decomp_master* master;             // 0x200
    jpeg_d_main_controller* main;           // 0x208
    jpeg_d_coef_controller* coef;           // 0x210
    jpeg_d_post_controller* post;           // 0x218
    jpeg_input_controller* inputctl;        // 0x220
    jpeg_marker_reader* marker;             // 0x228
    jpeg_entropy_decoder* entropy;          // 0x230
    jpeg_inverse_dct* idct;                 // 0x238
    jpeg_upsampler* upsample;               // 0x240
    jpeg_color_deconverter* cconvert;       // 0x248
    jpeg_color_quantizer* cquantize;        // 0x250
};
VALIDATE_SIZE(jpeg_decompress_struct, 0x258);
VALIDATE_OFFSET(jpeg_decompress_struct, comp_info, 0x120);
VALIDATE_OFFSET(jpeg_decompress_struct, upsample, 0x240);

// Common prefix shared by compress/decompress (INFERENSI layout =
// first 0x28 bytes of both, DWARF-identical).
struct jpeg_common_struct {
    jpeg_error_mgr* err;
    jpeg_memory_mgr* mem;
    jpeg_progress_mgr* progress;
    void* client_data;
    boolean is_decompressor;
    int global_state;
};

struct c_derived_tbl {
    unsigned int ehufco[256];  // 0x00
    char ehufsi[256];          // 0x400
};
VALIDATE_SIZE(c_derived_tbl, 0x500);

// ---- public functions of this chunk (addresses TERAMATI) ----
void jpeg_CreateCompress(jpeg_compress_struct* cinfo, int version,
                         unsigned long structsize);        // 0x5628DC
void jpeg_destroy_compress(jpeg_compress_struct* cinfo);   // 0x5629D0
void jpeg_abort_compress(jpeg_compress_struct* cinfo);     // 0x5629D4
void jpeg_suppress_tables(jpeg_compress_struct* cinfo,
                          boolean suppress);               // 0x5629D8
void jpeg_finish_compress(jpeg_compress_struct* cinfo);    // 0x562A6C
void jpeg_write_marker(jpeg_compress_struct* cinfo, int marker,
                       const JOCTET* dataptr,
                       unsigned int datalen);              // 0x562BE0
void jpeg_write_m_header(jpeg_compress_struct* cinfo, int marker,
                         unsigned int datalen);            // 0x562C88
void jpeg_write_m_byte(jpeg_compress_struct* cinfo,
                       int val);                           // 0x562D08
void jpeg_write_tables(jpeg_compress_struct* cinfo);       // 0x562D14

void jinit_color_converter(jpeg_compress_struct* cinfo);   // 0x563AD4

void jpeg_make_c_derived_tbl(jpeg_compress_struct* cinfo, boolean isDC,
                             int tblno,
                             c_derived_tbl** pdtbl);       // 0x564834
void jpeg_gen_optimal_table(jpeg_compress_struct* cinfo, JHUFF_TBL* htbl,
                            long* freq);                   // 0x564AB8
void jinit_huff_encoder(jpeg_compress_struct* cinfo);      // 0x564D90

void jpeg_add_quant_table(jpeg_compress_struct* cinfo, int which_tbl,
                          const unsigned int* basic_table,
                          int scale_factor,
                          boolean force_baseline);         // 0x569268
void jpeg_set_linear_quality(jpeg_compress_struct* cinfo, int scale_factor,
                             boolean force_baseline);      // 0x569390
int jpeg_quality_scaling(int quality);                     // 0x569540
void jpeg_set_quality(jpeg_compress_struct* cinfo, int quality,
                      boolean force_baseline);             // 0x569574
void jpeg_set_defaults(jpeg_compress_struct* cinfo);       // 0x5695A8
void jpeg_default_colorspace(jpeg_compress_struct* cinfo); // 0x569784
void jpeg_set_colorspace(jpeg_compress_struct* cinfo,
                         J_COLOR_SPACE colorspace);        // 0x569AE4

void jpeg_CreateDecompress(jpeg_decompress_struct* cinfo, int version,
                           unsigned long structsize);      // 0x56B194
void jpeg_destroy_decompress(jpeg_decompress_struct* cinfo);// 0x56B294
void jpeg_abort_decompress(jpeg_decompress_struct* cinfo);  // 0x56B298
int jpeg_read_header(jpeg_decompress_struct* cinfo,
                     boolean require_image);               // 0x56B29C
int jpeg_consume_input(jpeg_decompress_struct* cinfo);     // 0x56B33C
boolean jpeg_input_complete(jpeg_decompress_struct* cinfo); // 0x56B5A8
boolean jpeg_has_multiple_scans(jpeg_decompress_struct* cinfo); // 0x56B604
boolean jpeg_finish_decompress(jpeg_decompress_struct* cinfo);  // 0x56B660

void jinit_upsampler(jpeg_decompress_struct* cinfo);       // 0x570C90
