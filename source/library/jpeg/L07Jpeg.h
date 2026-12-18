#pragma once

#include "../../core/Types.h"

#include <cstddef>

// L07 jpeg — reimplementation of the 51 libjpeg functions of
// chunk L07_jpeg (jpeg/jpeg.cpp, jpeg/JMEMMGR.C, jpeg/JCMARKER.C,
// jpeg/JDMARKER.C) from the arm64 disassembly + DWARF of
// libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355,
// the build named in the assignment; docs/TARGET.md still locks
// the older 12527bfd... build — integration decision pending).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/DWARF/relocations/jump table) unless marked
// INFERENSI / BELUM TERBUKTI. Upstream IJG libjpeg (v8/v9-style:
// my_memory_mgr small_list/large_list, backing-store function
// pointers, saved-marker fields in my_marker_reader) is only a
// logic/name reference; every quirk below is from the binary.
//
//   JCMARKER.C: jinit_marker_writer 0x566128, write_file_header
//     0x5661B4, write_frame_header 0x566E68, write_scan_header
//     0x566FA8, write_file_trailer 0x567650, write_tables_only
//     0x567724, write_marker_header 0x5679C0, write_marker_byte
//     0x567B7C, emit_dqt 0x567BF4, emit_sof 0x567F1C,
//     emit_dht 0x56842C
//   JDMARKER.C: jpeg_resync_to_restart 0x56E880, next_marker
//     0x56E9EC, jinit_marker_reader 0x56EB0C,
//     reset_marker_reader 0x56EBCC, read_markers 0x56EBEC,
//     read_restart_marker 0x56F9B4, skip_variable 0x56FA70,
//     get_interesting_appn 0x56FB6C, jpeg_set_marker_processor
//     0x570024, get_sof 0x570074
//   JMEMMGR.C: jinit_memory_mgr 0x572180, alloc_small 0x572300,
//     alloc_large 0x5724C0, alloc_sarray 0x5725D8, alloc_barray
//     0x5726F4, request_virt_sarray 0x572814,
//     request_virt_barray 0x5728BC, realize_virt_arrays
//     0x572964, access_virt_sarray 0x572EE8, access_virt_barray
//     0x573258, free_pool 0x5735D4, self_destruct 0x573724
//   jpeg.cpp: InitSource 0x5737B8, TermSource 0x5737BC,
//     BufferInitDestination 0x5737C0, BufferEmptyOutputBuffer
//     0x5737E4, BufferTermDestination 0x573880,
//     JPegCompressScreenToBuffer 0x573900, JPegCompressScreen
//     0x573980, BufferFillInputBuffer 0x573AA4,
//     BufferSkipInputData 0x573B24,
//     JPegDecompressToVramFromBuffer 0x573B28,
//     JPegDecompressToRaster 0x573BCC, HDFillInputBuffer
//     0x573D68, HDSkipInputData 0x573DD0, InitDestination
//     0x573DE0, HDEmptyOutputBuffer 0x573E04, HDTermDestination
//     0x573E68, JPegCompressScreenToFile 0x573E9C,
//     CopyCameraRasterScanlineToTexture 0x573F14
//
// shortcut: the jpeg_* structs below are local DWARF-layout
// mirrors; other jpeg chunks (L08-L11) define their own mirrors
// of the same names — merge into one canonical header at
// integration time. Field names are DWARF TERAMATI where the
// DWARF member list was read (compress/decompress/common/error/
// memory/marker/dest/source/component/virt controls), INFERENSI
// from upstream for my_* extension fields.
//
// Quirks preserved (TERAMATI, details in L07Jpeg.cpp):
// - emit_message is called unconditionally for TRACEMS/WARNMS
//   (level passed as 2nd arg); only the get_dqt quant-value dump
//   checks err->trace_level > 1 first.
// - write_scan_header SOS td/ta: progressive Ss==0,Ah==0 keeps
//   BOTH dc and ac table numbers; Ss==0,Ah!=0 zeroes ta and
//   keeps td only when arith_code.
// - jpeg_resync_to_restart action table: RST(desired+1/+2) ->
//   give up (3), RST(desired-2/-1) -> ignore (2), other RST ->
//   eat (1); any other marker >= M_SOF0 -> give up.
// - read_markers: DAC and DNL are skipped like unknown variable
//   markers (no get_dac); get_dht always allocates a fresh
//   JHUFF_TBL, leaking the previous one; SOF3/5/6/7/11/13/14/15
//   are ERREXIT 60.
// - realize_virt_arrays max_minheights = avail/space_per_minheight
//   + 1 when that quotient is > 1 (else 1), and 1000000000 when
//   avail >= total_min_space.
// - jpeg.cpp gallery paths use a fixed 0x32000-byte static
//   jpegBuffer and globals g_tmp_buffer/g_tmp_buffer_size/
//   g_tmp_buffer_offset/pDst; BufferTermDestination advances
//   g_tmp_buffer_offset by the full 0x32000 even for a partial
//   final chunk; JPegDecompressToVramFromBuffer ignores its
//   buffer argument except for the null check and reads from
//   FrontEndMenuManager+0x60; JPegDecompressToRaster converts a
//   fixed 512 pixels per scanline read at scanline+0x100.

struct jpeg_common_struct;
struct jpeg_compress_struct;
struct jpeg_decompress_struct;
struct jpeg_component_info;
struct jpeg_saved_marker;
struct RwCamera;
// CFileMgr static methods used by jpeg.cpp (addresses in .cpp).
struct CFileMgr {
    static uint64 OpenFile(const char* filename, const char* mode);
    static int32 Read_old(uint64 file, char* buf, int32 len)
        asm("_ZN8CFileMgr8Read_oldEyPci");
    static int32 Write(uint64 file, char* buf, int32 len)
        asm("_ZN8CFileMgr5WriteEyPci");
    static int32 Seek(uint64 file, long offset, int32 whence)
        asm("_ZN8CFileMgr4SeekEyii");
    static int32 CloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
};
struct RwRaster;

// JPEG_MARKER (DWARF enumeration TERAMATI).
enum JPEG_MARKER : int32 {
    M_SOF0 = 0xC0, M_SOF1 = 0xC1, M_SOF2 = 0xC2, M_SOF3 = 0xC3,
    M_SOF5 = 0xC5, M_SOF6 = 0xC6, M_SOF7 = 0xC7, M_JPG = 0xC8,
    M_SOF9 = 0xC9, M_SOF10 = 0xCA, M_SOF11 = 0xCB, M_DHT = 0xC4,
    M_SOF13 = 0xCD, M_SOF14 = 0xCE, M_SOF15 = 0xCF,
    M_DAC = 0xCC, M_RST0 = 0xD0, M_RST1 = 0xD1, M_RST2 = 0xD2,
    M_RST3 = 0xD3, M_RST4 = 0xD4, M_RST5 = 0xD5, M_RST6 = 0xD6,
    M_RST7 = 0xD7, M_SOI = 0xD8, M_EOI = 0xD9, M_SOS = 0xDA,
    M_DQT = 0xDB, M_DNL = 0xDC, M_DRI = 0xDD, M_DHP = 0xDE,
    M_EXP = 0xDF, M_APP0 = 0xE0, M_APP1 = 0xE1, M_APP2 = 0xE2,
    M_APP3 = 0xE3, M_APP4 = 0xE4, M_APP5 = 0xE5, M_APP6 = 0xE6,
    M_APP7 = 0xE7, M_APP8 = 0xE8, M_APP9 = 0xE9, M_APP10 = 0xEA,
    M_APP11 = 0xEB, M_APP12 = 0xEC, M_APP13 = 0xED,
    M_APP14 = 0xEE, M_APP15 = 0xEF, M_JPG0 = 0xF0,
    M_JPG13 = 0xFD, M_COM = 0xFE, M_TEM = 0x01, M_ERROR = 0x100,
};

// J_COLOR_SPACE values compared in write_file_header (3, 5) and
// stored by JPegCompressScreen (2); names INFERENSI upstream.
enum J_COLOR_SPACE : int32 {
    JCS_UNKNOWN = 0, JCS_GRAYSCALE = 1, JCS_RGB = 2,
    JCS_YCBCR = 3, JCS_CMYK = 4, JCS_YCCK = 5,
};

// J_DCT_METHOD; value 2 stored by the jpeg.cpp wrappers,
// name INFERENSI upstream.
enum J_DCT_METHOD : int32 {
    JDCT_ISLOW = 0, JDCT_IFAST = 1, JDCT_FLOAT = 2,
};

// jpeg_error_mgr (DWARF size 0xA8, members TERAMATI).
struct jpeg_error_mgr {
    void (*error_exit)(jpeg_common_struct* cinfo);            // 0x00
    void (*emit_message)(jpeg_common_struct* cinfo,
                         int32 msg_level);                    // 0x08
    void (*output_message)(jpeg_common_struct* cinfo);        // 0x10
    void (*format_message)(jpeg_common_struct* cinfo,
                           char* buffer);                     // 0x18
    void (*reset_error_mgr)(jpeg_common_struct* cinfo);       // 0x20
    int32 msg_code;                                           // 0x28
    union {                                                   // 0x2C
        int32 i[8];
        char s[80];
    } msg_parm;
    int32 trace_level;                                        // 0x7C
    int64 num_warnings;                                       // 0x80
    const char* const* jpeg_message_table;                    // 0x88
    int32 last_jpeg_message;                                  // 0x90
    uint8 pad94[4];
    const char* const* addon_message_table;                   // 0x98
    int32 first_addon_message;                                // 0xA0
    int32 last_addon_message;                                 // 0xA4
};
VALIDATE_SIZE(jpeg_error_mgr, 0xA8);
VALIDATE_OFFSET(jpeg_error_mgr, msg_code, 0x28);
VALIDATE_OFFSET(jpeg_error_mgr, trace_level, 0x7C);
VALIDATE_OFFSET(jpeg_error_mgr, num_warnings, 0x80);

// JQUANT_TBL (DWARF size 0x82, members TERAMATI).
struct JQUANT_TBL {
    uint16 quantval[64]; // 0x00
    uint8 sent_table;    // 0x80
};
VALIDATE_SIZE(JQUANT_TBL, 0x82);
VALIDATE_OFFSET(JQUANT_TBL, sent_table, 0x80);

// JHUFF_TBL (DWARF size 0x112, members TERAMATI).
struct JHUFF_TBL {
    uint8 bits[17];     // 0x00
    uint8 huffval[256]; // 0x11
    uint8 sent_table;   // 0x111
};
VALIDATE_SIZE(JHUFF_TBL, 0x112);
VALIDATE_OFFSET(JHUFF_TBL, huffval, 0x11);
VALIDATE_OFFSET(JHUFF_TBL, sent_table, 0x111);

// jpeg_component_info (DWARF size 0x60, members TERAMATI).
struct jpeg_component_info {
    int32 component_id;       // 0x00
    int32 component_index;    // 0x04
    int32 h_samp_factor;      // 0x08
    int32 v_samp_factor;      // 0x0C
    int32 quant_tbl_no;       // 0x10
    int32 dc_tbl_no;          // 0x14
    int32 ac_tbl_no;          // 0x18
    uint32 width_in_blocks;   // 0x1C
    uint32 height_in_blocks;  // 0x20
    int32 DCT_scaled_size;    // 0x24
    uint32 downsampled_width; // 0x28
    uint32 downsampled_height;// 0x2C
    uint8 component_needed;   // 0x30
    uint8 pad31[3];
    int32 MCU_width;          // 0x34
    int32 MCU_height;         // 0x38
    int32 MCU_blocks;        // 0x3C
    int32 MCU_sample_width;   // 0x40
    int32 last_col_width;     // 0x44
    int32 last_row_height;    // 0x48
    uint8 pad4C[4];
    JQUANT_TBL* quant_table;  // 0x50
    void* dct_table;          // 0x58
};
VALIDATE_SIZE(jpeg_component_info, 0x60);
VALIDATE_OFFSET(jpeg_component_info, quant_tbl_no, 0x10);
VALIDATE_OFFSET(jpeg_component_info, quant_table, 0x50);

// jpeg_scan_info layout INFERENSI upstream (only the pointer in
// jpeg_compress_struct is touched by this chunk).
struct jpeg_scan_info {
    int32 comps_in_scan;
    int32 component_index[4];
    int32 Ss, Se, Ah, Al;
};
VALIDATE_SIZE(jpeg_scan_info, 0x24);

struct jpeg_progress_mgr; // incomplete here
struct jpeg_comp_master;
struct jpeg_c_main_controller;
struct jpeg_c_prep_controller;
struct jpeg_c_coef_controller;
struct jpeg_marker_writer;
struct jpeg_color_converter;
struct jpeg_downsampler;
struct jpeg_forward_dct;
struct jpeg_entropy_encoder;
struct jpeg_d_main_controller;
struct jpeg_d_coef_controller;
struct jpeg_d_post_controller;
struct jpeg_input_controller;
struct jpeg_marker_reader;
struct jpeg_entropy_decoder;
struct jpeg_inverse_dct;
struct jpeg_upsampler;
struct jpeg_color_deconverter;
struct jpeg_color_quantizer;

// jpeg_destination_mgr (DWARF size 0x28, members TERAMATI).
struct jpeg_destination_mgr {
    uint8* next_output_byte; // 0x00
    std::size_t free_in_buffer; // 0x08
    void (*init_destination)(jpeg_compress_struct* cinfo);    // 0x10
    uint8 (*empty_output_buffer)(jpeg_compress_struct* cinfo);// 0x18
    void (*term_destination)(jpeg_compress_struct* cinfo);    // 0x20
};
VALIDATE_SIZE(jpeg_destination_mgr, 0x28);
VALIDATE_OFFSET(jpeg_destination_mgr, empty_output_buffer, 0x18);

// jpeg_source_mgr (DWARF size 0x38, members TERAMATI).
struct jpeg_source_mgr {
    const uint8* next_input_byte; // 0x00
    std::size_t bytes_in_buffer;  // 0x08
    void (*init_source)(jpeg_decompress_struct* cinfo);       // 0x10
    uint8 (*fill_input_buffer)(jpeg_decompress_struct* cinfo);// 0x18
    void (*skip_input_data)(jpeg_decompress_struct* cinfo,
                            long num_bytes);                  // 0x20
    uint8 (*resync_to_restart)(jpeg_decompress_struct* cinfo,
                               int32 desired);                // 0x28
    void (*term_source)(jpeg_decompress_struct* cinfo);       // 0x30
};
VALIDATE_SIZE(jpeg_source_mgr, 0x38);
VALIDATE_OFFSET(jpeg_source_mgr, resync_to_restart, 0x28);

// backing_store_struct (DWARF size 0x60, members TERAMATI;
// temp_name is char[64] by size arithmetic).
struct backing_store_struct {
    void (*read_backing_store)(jpeg_common_struct* cinfo,
                               backing_store_struct* info,
                               void* buffer_address,
                               long file_offset,
                               long byte_count);   // 0x00
    void (*write_backing_store)(jpeg_common_struct* cinfo,
                                backing_store_struct* info,
                                void* buffer_address,
                                long file_offset,
                                long byte_count);  // 0x08
    void (*close_backing_store)(jpeg_common_struct* cinfo,
                                backing_store_struct* info); // 0x10
    void* temp_file;  // 0x18 (FILE*, INFERENSI)
    char temp_name[64]; // 0x20
};
VALIDATE_SIZE(backing_store_struct, 0x60);
VALIDATE_OFFSET(backing_store_struct, temp_file, 0x18);
VALIDATE_OFFSET(backing_store_struct, temp_name, 0x20);
using backing_store_info = backing_store_struct;

// JBLOCK: one 8x8 block of JCOEF (int16); row size 128 bytes
// TERAMATI from alloc_barray/realize shifts.
struct JBLOCK {
    int16 coef[64];
};
VALIDATE_SIZE(JBLOCK, 128);

// jvirt_sarray_control (DWARF size 0x90, members TERAMATI).
struct jvirt_sarray_control {
    uint8** mem_buffer;      // 0x00
    uint32 rows_in_array;    // 0x08
    uint32 samplesperrow;    // 0x0C
    uint32 maxaccess;        // 0x10
    uint32 rows_in_mem;      // 0x14
    uint32 rowsperchunk;     // 0x18
    uint32 cur_start_row;    // 0x1C
    uint32 first_undef_row;  // 0x20
    uint8 pre_zero;          // 0x24
    uint8 dirty;             // 0x25
    uint8 b_s_open;          // 0x26
    uint8 pad27;
    jvirt_sarray_control* next; // 0x28
    backing_store_info b_s_info; // 0x30
};
VALIDATE_SIZE(jvirt_sarray_control, 0x90);
VALIDATE_OFFSET(jvirt_sarray_control, b_s_info, 0x30);

// jvirt_barray_control (DWARF size 0x90, members TERAMATI).
struct jvirt_barray_control {
    JBLOCK* mem_buffer;      // 0x00 (JBLOCKARRAY)
    uint32 rows_in_array;    // 0x08
    uint32 blocksperrow;     // 0x0C
    uint32 maxaccess;        // 0x10
    uint32 rows_in_mem;      // 0x14
    uint32 rowsperchunk;     // 0x18
    uint32 cur_start_row;    // 0x1C
    uint32 first_undef_row;  // 0x20
    uint8 pre_zero;          // 0x24
    uint8 dirty;             // 0x25
    uint8 b_s_open;          // 0x26
    uint8 pad27;
    jvirt_barray_control* next; // 0x28
    backing_store_info b_s_info; // 0x30
};
VALIDATE_SIZE(jvirt_barray_control, 0x90);
VALIDATE_OFFSET(jvirt_barray_control, b_s_info, 0x30);

// jpeg_memory_mgr (DWARF size 0x68, members TERAMATI).
struct jpeg_memory_mgr {
    void* (*alloc_small)(jpeg_common_struct* cinfo, int32 pool_id,
                         std::size_t sizeofobject);          // 0x00
    void* (*alloc_large)(jpeg_common_struct* cinfo, int32 pool_id,
                         std::size_t sizeofobject);          // 0x08
    uint8** (*alloc_sarray)(jpeg_common_struct* cinfo,
                            int32 pool_id, uint32 samplesperrow,
                            uint32 numrows);                 // 0x10
    JBLOCK* (*alloc_barray)(jpeg_common_struct* cinfo,
                            int32 pool_id, uint32 blocksperrow,
                            uint32 numrows);                 // 0x18
    jvirt_sarray_control* (*request_virt_sarray)(
        jpeg_common_struct* cinfo, int32 pool_id, uint8 pre_zero,
        uint32 samplesperrow, uint32 numrows,
        uint32 maxaccess);                                   // 0x20
    jvirt_barray_control* (*request_virt_barray)(
        jpeg_common_struct* cinfo, int32 pool_id, uint8 pre_zero,
        uint32 blocksperrow, uint32 numrows,
        uint32 maxaccess);                                   // 0x28
    void (*realize_virt_arrays)(jpeg_common_struct* cinfo);  // 0x30
    uint8** (*access_virt_sarray)(jpeg_common_struct* cinfo,
                                  jvirt_sarray_control* ptr,
                                  uint32 start_row,
                                  uint32 num_rows,
                                  uint8 writable);           // 0x38
    JBLOCK* (*access_virt_barray)(jpeg_common_struct* cinfo,
                                  jvirt_barray_control* ptr,
                                  uint32 start_row,
                                  uint32 num_rows,
                                  uint8 writable);           // 0x40
    void (*free_pool)(jpeg_common_struct* cinfo,
                      int32 pool_id);                        // 0x48
    void (*self_destruct)(jpeg_common_struct* cinfo);        // 0x50
    long max_memory_to_use;                                  // 0x58
    long max_alloc_chunk;                                    // 0x60
};
VALIDATE_SIZE(jpeg_memory_mgr, 0x68);
VALIDATE_OFFSET(jpeg_memory_mgr, max_memory_to_use, 0x58);
VALIDATE_OFFSET(jpeg_memory_mgr, max_alloc_chunk, 0x60);

// jpeg_common_struct (DWARF size 0x28, members TERAMATI).
struct jpeg_common_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    uint8 is_decompressor;     // 0x20
    uint8 pad21[3];
    int32 global_state;        // 0x24
};
VALIDATE_SIZE(jpeg_common_struct, 0x28);
VALIDATE_OFFSET(jpeg_common_struct, global_state, 0x24);

// jpeg_compress_struct (DWARF size 0x1F8, members TERAMATI).
struct jpeg_compress_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    uint8 is_decompressor;     // 0x20
    uint8 pad21[3];
    int32 global_state;        // 0x24
    jpeg_destination_mgr* dest; // 0x28
    uint32 image_width;        // 0x30
    uint32 image_height;       // 0x34
    int32 input_components;    // 0x38
    J_COLOR_SPACE in_color_space; // 0x3C
    double input_gamma;        // 0x40
    int32 data_precision;      // 0x48
    int32 num_components;      // 0x4C
    J_COLOR_SPACE jpeg_color_space; // 0x50
    uint8 pad54[4];
    jpeg_component_info* comp_info; // 0x58
    JQUANT_TBL* quant_tbl_ptrs[4];  // 0x60
    JHUFF_TBL* dc_huff_tbl_ptrs[4]; // 0x80
    JHUFF_TBL* ac_huff_tbl_ptrs[4]; // 0xA0
    uint8 arith_dc_L[16];      // 0xC0
    uint8 arith_dc_U[16];      // 0xD0
    uint8 arith_ac_K[16];      // 0xE0
    int32 num_scans;           // 0xF0
    uint8 padF4[4];
    const jpeg_scan_info* scan_info; // 0xF8
    uint8 raw_data_in;         // 0x100
    uint8 arith_code;          // 0x101
    uint8 optimize_coding;     // 0x102
    uint8 CCIR601_sampling;    // 0x103
    int32 smoothing_factor;    // 0x104
    J_DCT_METHOD dct_method;   // 0x108
    uint32 restart_interval;   // 0x10C
    int32 restart_in_rows;     // 0x110
    uint8 write_JFIF_header;   // 0x114
    uint8 JFIF_major_version;  // 0x115
    uint8 JFIF_minor_version;  // 0x116
    uint8 density_unit;        // 0x117
    uint16 X_density;          // 0x118
    uint16 Y_density;          // 0x11A
    uint8 write_Adobe_marker;  // 0x11C
    uint8 pad11D[3];
    uint32 next_scanline;      // 0x120
    uint8 progressive_mode;    // 0x124
    uint8 pad125[3];
    int32 max_h_samp_factor;   // 0x128
    int32 max_v_samp_factor;   // 0x12C
    uint32 total_iMCU_rows;    // 0x130
    int32 comps_in_scan;       // 0x134
    jpeg_component_info* cur_comp_info[4]; // 0x138
    uint32 MCUs_per_row;       // 0x158
    uint32 MCU_rows_in_scan;   // 0x15C
    int32 blocks_in_MCU;       // 0x160
    int32 MCU_membership[10];  // 0x164
    int32 Ss;                  // 0x18C
    int32 Se;                  // 0x190
    int32 Ah;                  // 0x194
    int32 Al;                  // 0x198
    uint8 pad19C[4];
    jpeg_comp_master* master;  // 0x1A0
    jpeg_c_main_controller* main; // 0x1A8
    jpeg_c_prep_controller* prep; // 0x1B0
    jpeg_c_coef_controller* coef; // 0x1B8
    jpeg_marker_writer* marker;   // 0x1C0
    jpeg_color_converter* cconvert; // 0x1C8
    jpeg_downsampler* downsample;   // 0x1D0
    jpeg_forward_dct* fdct;         // 0x1D8
    jpeg_entropy_encoder* entropy;  // 0x1E0
    jpeg_scan_info* script_space;   // 0x1E8
    int32 script_space_size;        // 0x1F0
    uint8 pad1F4[4];
};
VALIDATE_SIZE(jpeg_compress_struct, 0x1F8);
VALIDATE_OFFSET(jpeg_compress_struct, dest, 0x28);
VALIDATE_OFFSET(jpeg_compress_struct, comp_info, 0x58);
VALIDATE_OFFSET(jpeg_compress_struct, quant_tbl_ptrs, 0x60);
VALIDATE_OFFSET(jpeg_compress_struct, marker, 0x1C0);

// jpeg_decompress_struct (DWARF size 0x258, members TERAMATI).
struct jpeg_decompress_struct {
    jpeg_error_mgr* err;       // 0x00
    jpeg_memory_mgr* mem;      // 0x08
    jpeg_progress_mgr* progress; // 0x10
    void* client_data;         // 0x18
    uint8 is_decompressor;     // 0x20
    uint8 pad21[3];
    int32 global_state;        // 0x24
    jpeg_source_mgr* src;      // 0x28
    uint32 image_width;        // 0x30
    uint32 image_height;       // 0x34
    int32 num_components;      // 0x38
    J_COLOR_SPACE jpeg_color_space; // 0x3C
    J_COLOR_SPACE out_color_space;  // 0x40
    uint32 scale_num;          // 0x44
    uint32 scale_denom;        // 0x48
    uint8 pad4C[4];
    double output_gamma;       // 0x50
    uint8 buffered_image;      // 0x58
    uint8 raw_data_out;        // 0x59
    uint8 pad5A[2];
    J_DCT_METHOD dct_method;   // 0x5C
    uint8 do_fancy_upsampling; // 0x60
    uint8 do_block_smoothing;  // 0x61
    uint8 quantize_colors;     // 0x62
    uint8 pad63;
    int32 dither_mode;         // 0x64
    uint8 two_pass_quantize;   // 0x68
    uint8 pad69[3];
    int32 desired_number_of_colors; // 0x6C
    uint8 enable_1pass_quant;  // 0x70
    uint8 enable_external_quant; // 0x71
    uint8 enable_2pass_quant;  // 0x72
    uint8 pad73;
    uint32 output_width;       // 0x74
    uint32 output_height;      // 0x78
    int32 out_color_components; // 0x7C
    int32 output_components;   // 0x80
    int32 rec_outbuf_height;   // 0x84
    int32 actual_number_of_colors; // 0x88
    uint8 pad8C[4];
    uint8** colormap;          // 0x90
    uint32 output_scanline;    // 0x98
    int32 input_scan_number;   // 0x9C
    uint32 input_iMCU_row;     // 0xA0
    int32 output_scan_number;  // 0xA4
    uint32 output_iMCU_row;    // 0xA8
    uint8 padAC[4];
    int32* coef_bits;          // 0xB0
    JQUANT_TBL* quant_tbl_ptrs[4];  // 0xB8
    JHUFF_TBL* dc_huff_tbl_ptrs[4]; // 0xD8
    JHUFF_TBL* ac_huff_tbl_ptrs[4]; // 0xF8
    int32 data_precision;      // 0x118
    uint8 pad11C[4];
    jpeg_component_info* comp_info; // 0x120
    uint8 progressive_mode;    // 0x128
    uint8 arith_code;          // 0x129
    uint8 arith_dc_L[16];      // 0x12A
    uint8 arith_dc_U[16];      // 0x13A
    uint8 arith_ac_K[16];      // 0x14A
    uint8 pad15A[2];
    uint32 restart_interval;   // 0x15C
    uint8 saw_JFIF_marker;     // 0x160
    uint8 JFIF_major_version;  // 0x161
    uint8 JFIF_minor_version;  // 0x162
    uint8 density_unit;        // 0x163
    uint16 X_density;          // 0x164
    uint16 Y_density;          // 0x166
    uint8 saw_Adobe_marker;    // 0x168
    uint8 Adobe_transform;     // 0x169
    uint8 CCIR601_sampling;    // 0x16A
    uint8 pad16B[5];
    jpeg_saved_marker* marker_list; // 0x170
    int32 max_h_samp_factor;   // 0x178
    int32 max_v_samp_factor;   // 0x17C
    int32 min_DCT_scaled_size; // 0x180
    uint32 total_iMCU_rows;    // 0x184
    uint8* sample_range_limit; // 0x188
    int32 comps_in_scan;       // 0x190
    uint8 pad194[4];
    jpeg_component_info* cur_comp_info[4]; // 0x198
    uint32 MCUs_per_row;       // 0x1B8
    uint32 MCU_rows_in_scan;   // 0x1BC
    int32 blocks_in_MCU;       // 0x1C0
    int32 MCU_membership[10];  // 0x1C4
    int32 Ss;                  // 0x1EC
    int32 Se;                  // 0x1F0
    int32 Ah;                  // 0x1F4
    int32 Al;                  // 0x1F8
    int32 unread_marker;       // 0x1FC
    jpeg_comp_master* master;  // 0x200
    jpeg_d_main_controller* main; // 0x208
    jpeg_d_coef_controller* coef; // 0x210
    jpeg_d_post_controller* post; // 0x218
    jpeg_input_controller* inputctl; // 0x220
    jpeg_marker_reader* marker;   // 0x228
    jpeg_entropy_decoder* entropy; // 0x230
    jpeg_inverse_dct* idct;        // 0x238
    jpeg_upsampler* upsample;      // 0x240
    jpeg_color_deconverter* cconvert; // 0x248
    jpeg_color_quantizer* cquantize;  // 0x250
};
VALIDATE_SIZE(jpeg_decompress_struct, 0x258);
VALIDATE_OFFSET(jpeg_decompress_struct, src, 0x28);
VALIDATE_OFFSET(jpeg_decompress_struct, comp_info, 0x120);
VALIDATE_OFFSET(jpeg_decompress_struct, unread_marker, 0x1FC);
VALIDATE_OFFSET(jpeg_decompress_struct, marker, 0x228);

// jpeg_marker_writer (DWARF size 0x38, members TERAMATI).
struct jpeg_marker_writer {
    void (*write_file_header)(jpeg_compress_struct* cinfo);   // 0x00
    void (*write_frame_header)(jpeg_compress_struct* cinfo);  // 0x08
    void (*write_scan_header)(jpeg_compress_struct* cinfo);   // 0x10
    void (*write_file_trailer)(jpeg_compress_struct* cinfo);  // 0x18
    void (*write_tables_only)(jpeg_compress_struct* cinfo);   // 0x20
    void (*write_marker_header)(jpeg_compress_struct* cinfo,
                                int32 marker,
                                uint32 datalen);              // 0x28
    void (*write_marker_byte)(jpeg_compress_struct* cinfo,
                              int32 val);                     // 0x30
};
VALIDATE_SIZE(jpeg_marker_writer, 0x38);

// my_marker_writer (JCMARKER.C): alloc size 0x40 TERAMATI,
// restart_interval at 0x38 (name INFERENSI).
struct my_marker_writer {
    jpeg_marker_writer pub;   // 0x00
    uint32 restart_interval;  // 0x38
    uint8 pad3C[4];
};
VALIDATE_SIZE(my_marker_writer, 0x40);
VALIDATE_OFFSET(my_marker_writer, restart_interval, 0x38);

// jpeg_marker_reader (DWARF size 0x28, members TERAMATI;
// discarded_bytes is accessed as int32 in next_marker).
struct jpeg_marker_reader {
    void (*reset_marker_reader)(jpeg_decompress_struct* cinfo); // 0x00
    int32 (*read_markers)(jpeg_decompress_struct* cinfo);       // 0x08
    uint8 (*read_restart_marker)(jpeg_decompress_struct* cinfo);// 0x10
    uint8 saw_SOI;          // 0x18
    uint8 saw_SOF;          // 0x19
    uint8 pad1A[2];
    int32 next_restart_num; // 0x1C
    int32 discarded_bytes;  // 0x20
    uint8 pad24[4];
};
VALIDATE_SIZE(jpeg_marker_reader, 0x28);
VALIDATE_OFFSET(jpeg_marker_reader, discarded_bytes, 0x20);

// my_marker_reader (JDMARKER.C): alloc size 0x108 TERAMATI;
// extension field names INFERENSI upstream, offsets TERAMATI
// from jinit_marker_reader/jpeg_set_marker_processor.
struct my_marker_reader {
    jpeg_marker_reader pub; // 0x00
    uint8 (*process_COM)(jpeg_decompress_struct* cinfo);      // 0x28
    uint8 (*process_APPn[16])(jpeg_decompress_struct* cinfo); // 0x30
    uint32 length_limit_COM;      // 0xB0
    uint32 length_limit_APPn[16]; // 0xB4
    jpeg_saved_marker* cur_marker; // 0xF8
    uint32 bytes_read;             // 0x100
    uint8 pad104[4];
};
VALIDATE_SIZE(my_marker_reader, 0x108);
VALIDATE_OFFSET(my_marker_reader, process_APPn, 0x30);
VALIDATE_OFFSET(my_marker_reader, cur_marker, 0xF8);

// pool_hdr (JMEMMGR.C): header size 0x18 TERAMATI from
// alloc_small/alloc_large/free_pool arithmetic.
struct pool_hdr {
    pool_hdr* next;       // 0x00
    std::size_t bytes_used; // 0x08
    std::size_t bytes_left; // 0x10
};
VALIDATE_SIZE(pool_hdr, 0x18);

// my_memory_mgr (JMEMMGR.C): DWARF size 0xA8, members TERAMATI.
struct my_memory_mgr {
    jpeg_memory_mgr pub;        // 0x00
    pool_hdr* small_list[2];    // 0x68
    pool_hdr* large_list[2];    // 0x78
    jvirt_sarray_control* virt_sarray_list; // 0x88
    jvirt_barray_control* virt_barray_list; // 0x90
    long total_space_allocated; // 0x98
    uint32 last_rowsperchunk;   // 0xA0
    uint8 padA4[4];
};
VALIDATE_SIZE(my_memory_mgr, 0xA8);
VALIDATE_OFFSET(my_memory_mgr, small_list, 0x68);
VALIDATE_OFFSET(my_memory_mgr, total_space_allocated, 0x98);

// RwImage mirror (only fields JPegCompressScreen touches;
// layout matches source/game/Renderer/RwTexture.h DWARF).
struct RwImage {
    int32 flags;     // 0x00
    int32 width;     // 0x04
    int32 height;    // 0x08
    int32 depth;     // 0x0C
    int32 stride;    // 0x10
    uint8 pad14[4];
    uint8* cpPixels; // 0x18
    void* palette;   // 0x20
};
VALIDATE_SIZE(RwImage, 0x28);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);

// CRGBA mirror for the ctor call in JPegDecompressToRaster /
// CopyCameraRasterScanlineToTexture (4 bytes, INFERENSI).
struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 red, uint8 green, uint8 blue, uint8 alpha);
};
VALIDATE_SIZE(CRGBA, 4);

// ---- JCMARKER.C / JDMARKER.C / JMEMMGR.C API --------------------
void jinit_marker_writer(jpeg_compress_struct* cinfo); // 0x566128
uint8 jpeg_resync_to_restart(jpeg_decompress_struct* cinfo,
                             int32 desired);           // 0x56E880
void jinit_marker_reader(jpeg_decompress_struct* cinfo); // 0x56EB0C
void jpeg_set_marker_processor(
    jpeg_decompress_struct* cinfo, int32 marker,
    uint8 (*routine)(jpeg_decompress_struct* cinfo));  // 0x570024
void jinit_memory_mgr(jpeg_common_struct* cinfo);      // 0x572180

// ---- jpeg.cpp API ------------------------------------------------
void InitSource(jpeg_decompress_struct* cinfo);        // 0x5737B8
void TermSource(jpeg_decompress_struct* cinfo);        // 0x5737BC
void BufferInitDestination(jpeg_compress_struct* cinfo); // 0x5737C0
uint8 BufferEmptyOutputBuffer(jpeg_compress_struct* cinfo); // 0x5737E4
void BufferTermDestination(jpeg_compress_struct* cinfo); // 0x573880
void JPegCompressScreenToBuffer(RwCamera* camera, char** buffer,
                                uint32* size);         // 0x573900
void JPegCompressScreen(RwCamera* camera,
                        jpeg_destination_mgr& dest);   // 0x573980
uint8 BufferFillInputBuffer(jpeg_decompress_struct* cinfo); // 0x573AA4
void BufferSkipInputData(jpeg_decompress_struct* cinfo,
                         long num_bytes);              // 0x573B24
int32 JPegDecompressToVramFromBuffer(RwRaster* raster,
                                     char** buffer);   // 0x573B28
int32 JPegDecompressToRaster(RwRaster* raster,
                             jpeg_source_mgr& src);    // 0x573BCC
uint8 HDFillInputBuffer(jpeg_decompress_struct* cinfo); // 0x573D68
void HDSkipInputData(jpeg_decompress_struct* cinfo,
                     long num_bytes);                  // 0x573DD0
void InitDestination(jpeg_compress_struct* cinfo);     // 0x573DE0
uint8 HDEmptyOutputBuffer(jpeg_compress_struct* cinfo); // 0x573E04
void HDTermDestination(jpeg_compress_struct* cinfo);   // 0x573E68
void JPegCompressScreenToFile(RwCamera* camera,
                              const char* filename);   // 0x573E9C
int32 CopyCameraRasterScanlineToTexture(RwRaster* raster,
                                        int32 unused,
                                        uint32 start,
                                        uint32 end);   // 0x573F14
