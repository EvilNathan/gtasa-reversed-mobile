#pragma once

#include "../../core/Types.h"

#include <cstddef>

// L11 jpeg — reimplementation of the 12 remaining libjpeg functions
// of chunk L11_jpeg (JDAPISTD.C, JDPOSTCT.C, JDDCTMGR.C, JCINIT.C,
// JDTRANS.C, JFDCTFLT.C, JIDCTFLT.C) from the arm64 disassembly +
// DWARF of libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/DWARF/relocations) unless marked INFERENSI /
// BELUM TERBUKTI. Upstream IJG libjpeg is only a logic/name
// reference; this build is trimmed (TERAMATI): float DCT only,
// no arithmetic coding, no progressive mode, no 2-pass quantize,
// multiple scans rejected.
//
//   jinit_compress_master   0x565E0C (236 B) JCINIT.C
//   jpeg_start_decompress   0x56B750 (316 B) JDAPISTD.C
//   jpeg_read_scanlines     0x56B88C (240 B) JDAPISTD.C
//   jpeg_read_raw_data      0x56B97C (280 B) JDAPISTD.C
//   jinit_inverse_dct       0x56C964 (172 B) JDDCTMGR.C
//   start_pass (static)     0x56CA10 (596 B) JDDCTMGR.C
//   jinit_d_post_controller 0x570AB8 (184 B) JDPOSTCT.C
//   start_pass_dpost (st.)  0x570B70 (140 B) JDPOSTCT.C
//   post_process_1pass(st.) 0x570BFC (148 B) JDPOSTCT.C
//   jpeg_read_coefficients  0x57183C (500 B) JDTRANS.C
//   jpeg_fdct_float         0x571C68 (444 B) JFDCTFLT.C
//   jpeg_idct_float         0x571E24 (860 B) JIDCTFLT.C
//
// shortcut: the jpeg_* structs below are local offset-faithful
// mirrors (only fields these 12 functions touch are named, the
// rest is padding); other jpeg chunks (L07-L10) will define their
// own mirrors of the same names — merge into one canonical header
// at integration time. Struct sizes are DWARF TERAMATI
// (compress 0x1F8, decompress 0x258, error_mgr 0xA8,
// memory_mgr 0x68, progress_mgr 0x20); component_info stride
// 0x60 and controller sizes are TERAMATI from allocation sizes /
// pointer arithmetic. Field names are INFERENSI from upstream
// unless the offset use is unambiguous.

struct jpeg_compress_struct;
struct jpeg_decompress_struct;
struct jpeg_component_info;

// J_BUF_MODE (mangling TERAMATI in start_pass_dpost).
enum J_BUF_MODE : int32 {
    JBUF_PASS_THRU = 0,
    JBUF_SAVE_AND_PASS = 1,
    JBUF_CRANK_DEST = 2,
    JBUF_SAVE_SOURCE = 3,
};

// jpeg_error_mgr (DWARF size 0xA8). error_exit is called after
// msg_code/msg_parm are stored; it normally longjmps away, but
// every caller here continues on the fall-through path if it
// returns (TERAMATI), and so does this reimplementation.
struct jpeg_error_mgr {
    void (*error_exit)(jpeg_decompress_struct* cinfo); // 0x00
    void (*emit_message)(jpeg_decompress_struct* cinfo,
                         int32 msg_level);             // 0x08
    uint8 pad10[0x28 - 0x10];
    int32 msg_code; // 0x28
    int32 msg_parm; // 0x2C (msg_parm.i[0] upstream)
    uint8 pad30[0xA8 - 0x30];
};
VALIDATE_SIZE(jpeg_error_mgr, 0xA8);
VALIDATE_OFFSET(jpeg_error_mgr, msg_code, 0x28);

// jpeg_memory_mgr (DWARF size 0x68); slot offsets TERAMATI.
struct jpeg_memory_mgr {
    void* (*alloc_small)(jpeg_decompress_struct* cinfo, int32 pool_id,
                         uint64 sizeofobject); // 0x00
    void* pad08;
    unsigned char** (*alloc_sarray)(jpeg_decompress_struct* cinfo,
                                    int32 pool_id, uint32 samplesperrow,
                                    uint32 numrows); // 0x10
    uint8 pad18[0x30 - 0x18];
    void (*realize_virt_arrays)(jpeg_decompress_struct* cinfo); // 0x30
    unsigned char** (*access_virt_sarray)(jpeg_decompress_struct* cinfo,
                                          void* ptr, uint32 start_row,
                                          uint32 num_rows,
                                          uint8 writable); // 0x38
    uint8 pad40[0x68 - 0x40];
};
VALIDATE_SIZE(jpeg_memory_mgr, 0x68);
VALIDATE_OFFSET(jpeg_memory_mgr, alloc_sarray, 0x10);
VALIDATE_OFFSET(jpeg_memory_mgr, realize_virt_arrays, 0x30);
VALIDATE_OFFSET(jpeg_memory_mgr, access_virt_sarray, 0x38);

// jpeg_progress_mgr (DWARF size 0x20).
struct jpeg_progress_mgr {
    void (*progress_monitor)(jpeg_decompress_struct* cinfo); // 0x00
    int64 pass_counter;                                      // 0x08
    int64 pass_limit;                                        // 0x10
    int32 completed_passes;                                  // 0x18
    int32 total_passes;                                      // 0x1C
};
VALIDATE_SIZE(jpeg_progress_mgr, 0x20);

// jpeg_component_info (stride 0x60 TERAMATI).
struct jpeg_component_info {
    uint8 pad00[0x24];
    int32 data_precision; // 0x24 (cmp #8, else error 7; INFERENSI)
    uint8 pad28[0x30 - 0x28];
    uint8 component_needed; // 0x30
    uint8 pad31[0x50 - 0x31];
    uint16* quant_table; // 0x50 (64 entries, read as uint16)
    float* dct_table;    // 0x58 (64 floats, 0x100 bytes)
};
VALIDATE_SIZE(jpeg_component_info, 0x60);
VALIDATE_OFFSET(jpeg_component_info, quant_table, 0x50);
VALIDATE_OFFSET(jpeg_component_info, dct_table, 0x58);

// Controller structs (only slots these functions touch).
struct jpeg_c_master_control {
    void (*start_pass)(jpeg_compress_struct* cinfo,
                       J_BUF_MODE pass_mode); // 0x00
};
struct jpeg_decomp_master {
    void (*start_pass)(jpeg_decompress_struct* cinfo,
                       J_BUF_MODE pass_mode); // 0x00
    uint8 pad08[0x10 - 0x08];
    // 0x10: while this byte is set, jpeg_start_decompress raises
    // error 48 in a loop (TERAMATI). Upstream name BELUM TERBUKTI
    // (no such check upstream; trimmed-build guard).
    uint8 byte_10;
};
struct jpeg_d_main_controller {
    void* start_pass; // 0x00
    void (*process_data)(jpeg_decompress_struct* cinfo,
                         unsigned char** output_buf,
                         uint32* out_row_ctr,
                         uint32 out_rows_avail); // 0x08
};
struct jpeg_d_coef_controller {
    uint8 pad00[0x18];
    uint8 (*decompress_data)(jpeg_decompress_struct* cinfo,
                             unsigned char*** output_buf); // 0x18
    void** coef_arrays;                                    // 0x20
};
struct jpeg_d_post_controller {
    void (*start_pass)(jpeg_decompress_struct* cinfo,
                       J_BUF_MODE pass_mode); // 0x00
    void (*post_process_data)(jpeg_decompress_struct* cinfo,
                              unsigned char*** input_buf,
                              uint32* in_row_group_ctr,
                              uint32 in_row_groups_avail,
                              unsigned char** output_buf,
                              uint32* out_row_ctr,
                              uint32 max_rows); // 0x08
    void* whole_image;                          // 0x10
    unsigned char** buffer;                     // 0x18
    uint32 strip_height;                        // 0x20
    uint32 next_row;                            // 0x24
    uint8 pad28[0x30 - 0x28];
};
VALIDATE_SIZE(jpeg_d_post_controller, 0x30); // alloc size TERAMATI
struct jpeg_input_controller {
    int32 (*consume_input)(jpeg_decompress_struct* cinfo); // 0x00
    void* reset_input_controller;                          // 0x08
    void (*start_input_pass)(jpeg_decompress_struct* cinfo); // 0x10
    void* finish_input_pass;                               // 0x18
    uint8 has_multiple_scans;                              // 0x20
};
struct jpeg_inverse_dct {
    void (*start_pass)(jpeg_decompress_struct* cinfo); // 0x00
    // 4 components max (alloc 0x38 = 8 + 4*8 + 4*4, TERAMATI).
    void (*idct[4])(jpeg_decompress_struct* cinfo,
                    jpeg_component_info* compptr, int16* coef_block,
                    unsigned char** output_buf,
                    uint32 output_col); // 0x08
    int32 cur_method[4];                // 0x28
};
VALIDATE_SIZE(jpeg_inverse_dct, 0x38);
struct jpeg_upsampler {
    void* start_pass; // 0x00
    void (*upsample)(jpeg_decompress_struct* cinfo,
                     unsigned char*** input_buf,
                     uint32* in_row_group_ctr,
                     uint32 in_row_groups_avail,
                     unsigned char** output_buf,
                     uint32* out_row_ctr, uint32 max_rows); // 0x08
};
struct jpeg_color_quantizer {
    void* start_pass; // 0x00
    void (*color_quantize)(jpeg_decompress_struct* cinfo,
                           unsigned char** input_buf,
                           unsigned char** output_buf,
                           uint32 num_rows); // 0x08
};

// jpeg_compress_struct (DWARF size 0x1F8).
struct jpeg_compress_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    uint8 pad18[0xF0 - 0x18];
    int32 num_components; // 0xF0
    uint8 padF4[0x100 - 0xF4];
    uint8 raw_data_in;    // 0x100
    uint8 arith_code;     // 0x101 (error 1 if set)
    uint8 optimize_coding; // 0x102
    uint8 pad103[0x124 - 0x103];
    // 0x124: error 48 if set. INFERENSI progressive_mode (the
    // decompress twin at 0x128 also drives the total_passes
    // formula in jpeg_read_coefficients).
    uint8 progressive_mode;
    uint8 pad125[0x1C0 - 0x125];
    jpeg_c_master_control* master; // 0x1C0
    uint8 pad1C8[0x1F8 - 0x1C8];
};
VALIDATE_SIZE(jpeg_compress_struct, 0x1F8);
VALIDATE_OFFSET(jpeg_compress_struct, master, 0x1C0);

// jpeg_decompress_struct (DWARF size 0x258). global_state values
// TERAMATI: 202 ready, 203 preload, 204 prescan, 205 scan-ok,
// 206 raw-ok, 207 buffered-image, 209 reading coefficients,
// 210 coefficients done.
struct jpeg_decompress_struct {
    jpeg_error_mgr* err;         // 0x00
    jpeg_memory_mgr* mem;        // 0x08
    jpeg_progress_mgr* progress; // 0x10
    uint8 pad18[0x24 - 0x18];
    int32 global_state; // 0x24
    uint8 pad28[0x38 - 0x28];
    int32 num_components; // 0x38
    uint8 pad3C[0x58 - 0x3C];
    uint8 buffered_image; // 0x58
    uint8 raw_data_out;   // 0x59
    uint8 pad5A[0x5C - 0x5A];
    int32 dct_method; // 0x5C (only 2 = float accepted)
    uint8 pad60[0x62 - 0x60];
    uint8 quantize_colors; // 0x62
    uint8 pad63[0x74 - 0x63];
    uint32 output_width;      // 0x74
    uint32 output_height;     // 0x78
    uint32 output_components; // 0x7C
    uint8 pad80[0x98 - 0x80];
    uint32 output_scanline;   // 0x98
    int32 input_scan_number;  // 0x9C
    uint8 padA0[0xA4 - 0xA0];
    int32 output_scan_number; // 0xA4
    uint8 padA8[0x120 - 0xA8];
    jpeg_component_info* comp_info; // 0x120
    uint8 pad128_[0x128 - 0x128];
    uint8 progressive_mode; // 0x128 (error 48; INFERENSI, see above)
    uint8 arith_code;       // 0x129 (error 1 if set)
    uint8 pad12A[0x17C - 0x12A];
    // 0x17C/0x180: INFERENSI max_v_samp_factor /
    // min_DCT_scaled_size (upstream field sequence, and
    // jpeg_read_raw_data multiplies them for lines_per_iMCU_row).
    // Quirk TERAMATI: jinit_d_post_controller also uses 0x17C
    // directly as strip_height / buffer row count, where
    // upstream uses rec_outbuf_height.
    int32 max_v_samp_factor;   // 0x17C
    int32 min_DCT_scaled_size; // 0x180
    int32 total_iMCU_rows;     // 0x184
    unsigned char* sample_range_limit; // 0x188
    uint8 pad190[0x200 - 0x190];
    jpeg_decomp_master* master;          // 0x200
    jpeg_d_main_controller* main;        // 0x208
    jpeg_d_coef_controller* coef;        // 0x210
    jpeg_d_post_controller* post;        // 0x218
    jpeg_input_controller* inputctl;     // 0x220
    void* marker;                        // 0x228
    void* entropy;                       // 0x230
    jpeg_inverse_dct* idct;              // 0x238
    jpeg_upsampler* upsample;            // 0x240
    void* cconvert;                      // 0x248
    jpeg_color_quantizer* cquantize;     // 0x250
};
VALIDATE_SIZE(jpeg_decompress_struct, 0x258);
VALIDATE_OFFSET(jpeg_decompress_struct, global_state, 0x24);
VALIDATE_OFFSET(jpeg_decompress_struct, comp_info, 0x120);
VALIDATE_OFFSET(jpeg_decompress_struct, master, 0x200);
VALIDATE_OFFSET(jpeg_decompress_struct, cquantize, 0x250);

// The 9 externally visible functions of this chunk (the 3 static
// ones keep internal linkage in L11Jpeg.cpp, TERAMATI mangling).
void jinit_compress_master(jpeg_compress_struct* cinfo);
int32 jpeg_start_decompress(jpeg_decompress_struct* cinfo);
uint32 jpeg_read_scanlines(jpeg_decompress_struct* cinfo,
                           unsigned char** scanlines, uint32 max_lines);
uint32 jpeg_read_raw_data(jpeg_decompress_struct* cinfo,
                          unsigned char*** data, uint32 max_lines);
void jinit_inverse_dct(jpeg_decompress_struct* cinfo);
void jinit_d_post_controller(jpeg_decompress_struct* cinfo,
                             unsigned char need_full_buffer);
void** jpeg_read_coefficients(jpeg_decompress_struct* cinfo);
void jpeg_fdct_float(float* data);
void jpeg_idct_float(jpeg_decompress_struct* cinfo,
                     jpeg_component_info* compptr, int16* coef_block,
                     unsigned char** output_buf, uint32 output_col);
