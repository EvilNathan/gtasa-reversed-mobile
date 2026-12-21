#include "L10Jpeg.h"

#include <cstdio>
#include <cstring>

// Asm-label declarations below bind the anonymous-namespace
// bodies to their original file-static (_ZL...) ledger symbols;
// without them the _GLOBAL__N_1 mangling never matches the ledger.
// See L10Jpeg.h for status/labels/quirks. Error codes and
// global_state values below are TERAMATI immediates; upstream
// names (JERR_*/CSTATE_*/DSTATE_*) in comments are INFERENSI.

namespace {
constexpr int32 JPOOL_PERMANENT = 0;
constexpr int32 JPOOL_IMAGE = 1;
constexpr int32 DCTSIZE = 8;

template <typename T>
void Errexit(T* cinfo, int32 code) {
    cinfo->err->msg_code = code;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename T>
void Errexit1(T* cinfo, int32 code, int32 p1) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p1;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename T>
void Errexit2(T* cinfo, int32 code, int32 p1, int32 p2) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p1;
    cinfo->err->msg_parm.i[1] = p2;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename T>
void* AllocSmall(T* cinfo, int32 pool, std::size_t size) {
    return cinfo->mem->alloc_small(
        reinterpret_cast<jpeg_common_struct*>(cinfo), pool, size);
}
} // namespace

// ---- externals (other TUs, mangling/addresses TERAMATI) ----
void jpeg_suppress_tables(jpeg_compress_struct*, boolean); // 0x5629D8
void jinit_compress_master(jpeg_compress_struct*); // 0x565E0C
void jpeg_fdct_float(float*); // 0x571C68
void jinit_c_master_control(jpeg_compress_struct*, boolean); // 0x5687CC
void jinit_marker_writer(jpeg_compress_struct*); // 0x566128
void jinit_huff_encoder(jpeg_compress_struct*); // 0x564D90
void jpeg_set_defaults(jpeg_compress_struct*); // 0x5695A8
void jpeg_set_colorspace(jpeg_compress_struct*,
                         J_COLOR_SPACE); // 0x569AE4
void jinit_inverse_dct(jpeg_decompress_struct*); // 0x56C964
void jinit_upsampler(jpeg_decompress_struct*); // 0x570C90
void jinit_color_deconverter(jpeg_decompress_struct*); // 0x56C2E0
void jinit_d_post_controller(jpeg_decompress_struct*,
                             boolean); // 0x570AB8
void jinit_huff_decoder(jpeg_decompress_struct*); // 0x56D23C

namespace {
// __sFILE is the DWARF name for libc FILE (INFERENSI: same
// object); cast at the libc boundary.
std::FILE* AsFile(__sFILE* f) {
    return reinterpret_cast<std::FILE*>(f);
}
} // namespace

// ================= JUTILS.C =================
long jdiv_round_up(long a, long b) { // 0x573FBC
    return (a + b - 1) / b;
}
long jround_up(long a, long b) { // 0x573FCC
    return jdiv_round_up(a, b) * b;
}
void jcopy_sample_rows(JSAMPARRAY input_array, int32 source_row,
                       JSAMPARRAY output_array, int32 dest_row,
                       int32 num_rows, JDIMENSION num_cols) { // 0x573FE0
    for (int32 i = 0; i < num_rows; ++i)
        std::memcpy(output_array[dest_row + i],
                    input_array[source_row + i], num_cols);
}
void jcopy_block_row(JBLOCKROW input_row, JBLOCKROW output_row,
                     JDIMENSION num_blocks) { // 0x574034
    std::memcpy(output_row, input_row,
                num_blocks * sizeof(JBLOCK));
}
void jzero_far(void* target, std::size_t bytestozero) { // 0x57404C
    std::memset(target, 0, bytestozero);
}

// ================= JCOMAPI.C =================
void jpeg_abort(jpeg_common_struct* cinfo) { // 0x56918C
    if (cinfo->mem)
        cinfo->mem->free_pool(cinfo, JPOOL_IMAGE);
    if (cinfo->is_decompressor) {
        auto* dinfo =
            reinterpret_cast<jpeg_decompress_struct*>(cinfo);
        dinfo->global_state = 200; // DSTATE_START
        dinfo->marker_list = nullptr;
    } else {
        cinfo->global_state = 100; // CSTATE_START
    }
}
void jpeg_destroy(jpeg_common_struct* cinfo) { // 0x5691E0
    if (cinfo->mem)
        cinfo->mem->self_destruct(cinfo);
    cinfo->mem = nullptr;
    cinfo->global_state = 0;
}
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct* cinfo) { // 0x569218
    auto* tbl = static_cast<JQUANT_TBL*>(
        AllocSmall(cinfo, JPOOL_PERMANENT, sizeof(JQUANT_TBL)));
    tbl->sent_table = FALSE;
    return tbl;
}
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct* cinfo) { // 0x569240
    auto* tbl = static_cast<JHUFF_TBL*>(
        AllocSmall(cinfo, JPOOL_PERMANENT, sizeof(JHUFF_TBL)));
    tbl->sent_table = FALSE;
    return tbl;
}

// ================= JCAPISTD.C =================
void jpeg_start_compress(jpeg_compress_struct* cinfo,
                         boolean write_all_tables) { // 0x562DA8
    if (cinfo->global_state != 100)
        Errexit1(cinfo, 20, cinfo->global_state); // JERR_BAD_STATE
    if (write_all_tables)
        jpeg_suppress_tables(cinfo, FALSE);
    cinfo->err->reset_error_mgr(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
    cinfo->dest->init_destination(cinfo);
    jinit_compress_master(cinfo);
    cinfo->master->prepare_for_pass(cinfo);
    cinfo->next_scanline = 0;
    cinfo->global_state = cinfo->raw_data_in ? 102 : 101;
}

JDIMENSION jpeg_write_scanlines(jpeg_compress_struct* cinfo,
                                JSAMPARRAY scanlines,
                                JDIMENSION num_lines) { // 0x562E60
    if (cinfo->global_state != 101)
        Errexit1(cinfo, 20, cinfo->global_state);
    if (cinfo->next_scanline >= cinfo->image_height) {
        cinfo->err->msg_code = 123; // JWRN_TOO_MUCH_DATA
        cinfo->err->emit_message(
            reinterpret_cast<jpeg_common_struct*>(cinfo), -1);
        return 0;
    }
    if (cinfo->progress) {
        cinfo->progress->pass_counter = cinfo->next_scanline;
        cinfo->progress->pass_limit = cinfo->image_height;
        cinfo->progress->progress_monitor(
            reinterpret_cast<jpeg_common_struct*>(cinfo));
    }
    if (cinfo->master->call_pass_startup) {
        cinfo->master->pass_startup(cinfo);
        cinfo->master->call_pass_startup = FALSE;
    }
    JDIMENSION row_ctr = 0;
    JDIMENSION lines_left = cinfo->image_height -
                            cinfo->next_scanline;
    if (num_lines > lines_left)
        num_lines = lines_left;
    cinfo->main->process_data(cinfo, scanlines, &row_ctr,
                              num_lines);
    cinfo->next_scanline += row_ctr;
    return row_ctr;
}

JDIMENSION jpeg_write_raw_data(jpeg_compress_struct* cinfo,
                               JSAMPIMAGE data,
                               JDIMENSION num_lines) { // 0x562F74
    if (cinfo->global_state != 102)
        Errexit1(cinfo, 20, cinfo->global_state);
    if (cinfo->next_scanline >= cinfo->image_height) {
        cinfo->err->msg_code = 123;
        cinfo->err->emit_message(
            reinterpret_cast<jpeg_common_struct*>(cinfo), -1);
        return 0;
    }
    if (cinfo->progress) {
        cinfo->progress->pass_counter = cinfo->next_scanline;
        cinfo->progress->pass_limit = cinfo->image_height;
        cinfo->progress->progress_monitor(
            reinterpret_cast<jpeg_common_struct*>(cinfo));
    }
    if (cinfo->master->call_pass_startup) {
        cinfo->master->pass_startup(cinfo);
        cinfo->master->call_pass_startup = FALSE;
    }
    JDIMENSION lines_per_iMCU_row =
        static_cast<JDIMENSION>(cinfo->max_v_samp_factor *
                                DCTSIZE);
    if (num_lines < lines_per_iMCU_row)
        Errexit(cinfo, 23); // JERR_BUFFER_SIZE
    if (!cinfo->coef->compress_data(cinfo, data))
        return 0;
    cinfo->next_scanline += lines_per_iMCU_row;
    return lines_per_iMCU_row;
}

// ================= JCDCTMGR.C =================
namespace {
struct my_fdct_mgr {
    jpeg_forward_dct pub;      // 0
    void (*do_dct)(int32*);    // 16 (unused, float-only build)
    int32* divisors[4];        // 24 (unused)
    void (*do_float_dct)(float*); // 56
    float* float_divisors[4];  // 64
};
VALIDATE_SIZE(my_fdct_mgr, 96);
VALIDATE_OFFSET(my_fdct_mgr, do_float_dct, 56);
VALIDATE_OFFSET(my_fdct_mgr, float_divisors, 64);

// AAN scale factors, TERAMATI doubles at 0x75A380.
const double kAanscale[8] = {
    1.0, 1.387039845, 1.306562965, 1.175875602,
    1.0, 0.785694958, 0.541196100, 0.275899379,
};

void start_pass_fdctmgr(jpeg_compress_struct*) asm("_ZL18start_pass_fdctmgrP20jpeg_compress_struct");
void start_pass_fdctmgr(jpeg_compress_struct* cinfo) { // 0x5643A8
    auto* fdct = reinterpret_cast<my_fdct_mgr*>(cinfo->fdct);
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        JQUANT_TBL* qtbl = nullptr;
        if (compptr->quant_tbl_no >= 0 &&
            compptr->quant_tbl_no < 4)
            qtbl = cinfo->quant_tbl_ptrs[compptr->quant_tbl_no];
        if (!qtbl)
            Errexit1(cinfo, 52, compptr->quant_tbl_no);
        if (cinfo->dct_method != JDCT_FLOAT)
            Errexit(cinfo, 48); // JERR_NOT_COMPILED
        if (!fdct->float_divisors[compptr->quant_tbl_no])
            fdct->float_divisors[compptr->quant_tbl_no] =
                static_cast<float*>(AllocSmall(
                    cinfo, JPOOL_IMAGE, 64 * sizeof(float)));
        float* fdtbl =
            fdct->float_divisors[compptr->quant_tbl_no];
        int32 i = 0;
        for (int32 v = 0; v < DCTSIZE; ++v)
            for (int32 u = 0; u < DCTSIZE; ++u, ++i)
                fdtbl[i] = static_cast<float>(
                    1.0 / (static_cast<double>(qtbl->quantval[i]) *
                           kAanscale[u] * kAanscale[v] * 8.0));
    }
}

void forward_DCT_float(jpeg_compress_struct*, jpeg_component_info*,
                       JSAMPARRAY, JBLOCKROW, JDIMENSION,
                       JDIMENSION, JDIMENSION)
    asm("_ZL17forward_DCT_floatP20jpeg_compress_structP19jpeg_component_infoPPhPA64_sjjj");
void forward_DCT_float(jpeg_compress_struct* cinfo,
                       jpeg_component_info* compptr,
                       JSAMPARRAY sample_data,
                       JBLOCKROW coef_blocks,
                       JDIMENSION start_row, JDIMENSION start_col,
                       JDIMENSION num_blocks) { // 0x564628
    auto* fdct = reinterpret_cast<my_fdct_mgr*>(cinfo->fdct);
    const float* fdtbl =
        fdct->float_divisors[compptr->quant_tbl_no];
    float workspace[64];
    for (JDIMENSION blkn = 0; blkn < num_blocks; ++blkn) {
        for (int32 v = 0; v < DCTSIZE; ++v) {
            JSAMPROW row = sample_data[start_row + v] + start_col;
            for (int32 u = 0; u < DCTSIZE; ++u)
                workspace[v * DCTSIZE + u] =
                    static_cast<float>(row[u] - 128);
        }
        fdct->do_float_dct(workspace);
        // Quantize/descale; rounding via +16384.0f bias then
        // truncation is TERAMATI (0x46800000 constant).
        for (int32 i = 0; i < 64; ++i) {
            float temp = workspace[i] * fdtbl[i];
            // Bias sign must flip with temp: the old form
            // subtracted 16384 unconditionally, wrapping every
            // negative coefficient by -32768 in int16 (TERAMATI
            // host repro: DC -313 became 32455, JERR_BAD_DCT_COEF
            // on every encode; r19 wave15jpg msg_code=6).
            coef_blocks[blkn][i] = static_cast<JCOEF>(
                temp >= 0.0f
                    ? static_cast<int32>(temp + 16384.5f) - 16384
                    : static_cast<int32>(temp - 16384.5f) + 16384);
        }
        start_col += DCTSIZE;
    }
}
} // namespace

void jinit_forward_dct(jpeg_compress_struct* cinfo) { // 0x564310
    auto* fdct = static_cast<my_fdct_mgr*>(
        AllocSmall(cinfo, JPOOL_IMAGE, sizeof(my_fdct_mgr)));
    cinfo->fdct = &fdct->pub;
    fdct->pub.start_pass = start_pass_fdctmgr;
    if (cinfo->dct_method == JDCT_FLOAT) {
        fdct->pub.forward_DCT = forward_DCT_float;
        fdct->do_float_dct = jpeg_fdct_float;
    } else {
        Errexit(cinfo, 48); // integer/fast DCT not compiled
    }
    for (int32 i = 0; i < 4; ++i) {
        fdct->divisors[i] = nullptr;
        fdct->float_divisors[i] = nullptr;
    }
}

// ================= JCMAINCT.C =================
namespace {
struct my_c_main_controller {
    jpeg_c_main_controller pub; // 0
    JDIMENSION cur_iMCU_row;    // 16
    JDIMENSION rowgroup_ctr;    // 20
    boolean suspended;          // 24
    J_BUF_MODE pass_mode;       // 28
    JSAMPARRAY buffer[4];       // 32
};
VALIDATE_SIZE(my_c_main_controller, 64);

void process_data_simple_main(jpeg_compress_struct*, JSAMPARRAY,
                              JDIMENSION*, JDIMENSION)
    asm("_ZL24process_data_simple_mainP20jpeg_compress_structPPhPjj");
void process_data_simple_main(jpeg_compress_struct* cinfo,
                              JSAMPARRAY input_buf,
                              JDIMENSION* in_row_ctr,
                              JDIMENSION in_rows_avail) { // 0x566020
    auto* main = reinterpret_cast<my_c_main_controller*>(
        cinfo->main);
    while (main->cur_iMCU_row < cinfo->total_iMCU_rows) {
        if (main->rowgroup_ctr < 8) {
            cinfo->prep->pre_process_data(
                cinfo, input_buf, in_row_ctr, in_rows_avail,
                main->buffer, &main->rowgroup_ctr, 8);
            if (main->rowgroup_ctr < 8)
                break;
        }
        if (!cinfo->coef->compress_data(cinfo, main->buffer)) {
            if (!main->suspended) {
                // Roll back the rowgroup just consumed.
                (*in_row_ctr)--;
                main->suspended = TRUE;
            }
            break;
        }
        if (main->suspended) {
            (*in_row_ctr)++;
            main->suspended = FALSE;
        }
        main->rowgroup_ctr = 0;
        main->cur_iMCU_row++;
    }
}

void start_pass_main(jpeg_compress_struct*, J_BUF_MODE)
    asm("_ZL15start_pass_mainP20jpeg_compress_struct10J_BUF_MODE");
void start_pass_main(jpeg_compress_struct* cinfo,
                     J_BUF_MODE pass_mode) { // 0x565FD8
    if (cinfo->raw_data_in)
        return; // main controller unused for raw input
    auto* main = reinterpret_cast<my_c_main_controller*>(
        cinfo->main);
    main->suspended = FALSE;
    main->cur_iMCU_row = 0;
    main->rowgroup_ctr = 0;
    main->pass_mode = pass_mode;
    if (pass_mode != JBUF_PASS_THRU)
        Errexit(cinfo, 4); // JERR_BAD_BUFFER_MODE
    main->pub.process_data = process_data_simple_main;
}
} // namespace

void jinit_c_main_controller(jpeg_compress_struct* cinfo,
                             boolean need_full_buffer) { // 0x565EF8
    auto* main = static_cast<my_c_main_controller*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_c_main_controller)));
    cinfo->main = &main->pub;
    main->pub.start_pass = start_pass_main;
    if (cinfo->raw_data_in)
        return;
    if (need_full_buffer)
        Errexit(cinfo, 4);
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        main->buffer[ci] = cinfo->mem->alloc_sarray(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            JPOOL_IMAGE,
            compptr->width_in_blocks * DCTSIZE,
            static_cast<JDIMENSION>(compptr->v_samp_factor *
                                    DCTSIZE));
    }
}

// ================= JCPREPCT.C =================
namespace {
struct my_c_prep_controller {
    jpeg_c_prep_controller pub; // 0
    JSAMPARRAY color_buf[4];    // 16
    JDIMENSION rows_to_go;      // 48
    int32 next_buf_row;         // 52
};
VALIDATE_SIZE(my_c_prep_controller, 56);

void expand_bottom_edge(JSAMPARRAY output_data,
                        JDIMENSION num_cols, JDIMENSION output_rows,
                        JDIMENSION num_rows) {
    for (JDIMENSION i = num_rows; i < output_rows; ++i)
        jcopy_sample_rows(output_data, static_cast<int32>(num_rows) - 1,
                          output_data, static_cast<int32>(i), 1,
                          num_cols);
}

// Non-context-rows variant only (TERAMATI: jinit rejects
// need_context_rows with error 48, so no context path here).
void pre_process_data(jpeg_compress_struct*, JSAMPARRAY,
                      JDIMENSION*, JDIMENSION, JSAMPIMAGE,
                      JDIMENSION*, JDIMENSION)
    asm("_ZL16pre_process_dataP20jpeg_compress_structPPhPjjPS2_S3_j");
void pre_process_data(jpeg_compress_struct* cinfo,
                      JSAMPARRAY input_buf,
                      JDIMENSION* in_row_ctr,
                      JDIMENSION in_rows_avail,
                      JSAMPIMAGE output_buf,
                      JDIMENSION* out_row_ctr,
                      JDIMENSION out_rows_avail) { // 0x569FCC
    auto* prep = reinterpret_cast<my_c_prep_controller*>(
        cinfo->prep);
    // TERAMATI disasm 0x569FCC: numrows = max_v_samp_factor
    // ([cinfo+0x12c]) langsung, BUKAN *DCTSIZE; out_row_ctr
    // naik 1 per panggilan downsample (add #1 @0x56A150).
    JDIMENSION numrows =
        static_cast<JDIMENSION>(cinfo->max_v_samp_factor);
    while (*in_row_ctr < in_rows_avail &&
           *out_row_ctr < out_rows_avail) {
        JDIMENSION in_rows = in_rows_avail - *in_row_ctr;
        JDIMENSION out_rows = numrows -
            static_cast<JDIMENSION>(prep->next_buf_row);
        if (in_rows > out_rows)
            in_rows = out_rows;
        cinfo->cconvert->color_convert(
            cinfo, input_buf + *in_row_ctr, prep->color_buf,
            static_cast<JDIMENSION>(prep->next_buf_row),
            static_cast<int32>(in_rows));
        *in_row_ctr += in_rows;
        prep->next_buf_row += static_cast<int32>(in_rows);
        prep->rows_to_go -= in_rows;
        if (prep->rows_to_go == 0 &&
            prep->next_buf_row < static_cast<int32>(numrows)) {
            // Expand bottom edge to fill the iMCU row.
            for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
                jpeg_component_info* compptr =
                    &cinfo->comp_info[ci];
                (void)compptr; // dummy nol-codegen
                // TERAMATI disasm: lebar expand = image_width
                // ([cinfo+0x30]), bukan width_in_blocks*...
                expand_bottom_edge(
                    prep->color_buf[ci], cinfo->image_width,
                    numrows,
                    static_cast<JDIMENSION>(prep->next_buf_row));
            }
            prep->next_buf_row = static_cast<int32>(numrows);
        }
        if (prep->next_buf_row == static_cast<int32>(numrows)) {
            cinfo->downsample->downsample(
                cinfo, prep->color_buf, 0, output_buf,
                *out_row_ctr);
            *out_row_ctr += 1;
            prep->next_buf_row = 0;
        }
    }
}

void start_pass_prep(jpeg_compress_struct*, J_BUF_MODE)
    asm("_ZL15start_pass_prepP20jpeg_compress_struct10J_BUF_MODE");
void start_pass_prep(jpeg_compress_struct* cinfo,
                     J_BUF_MODE pass_mode) { // 0x569F84
    auto* prep = reinterpret_cast<my_c_prep_controller*>(
        cinfo->prep);
    if (pass_mode != JBUF_PASS_THRU)
        Errexit(cinfo, 4);
    prep->rows_to_go = cinfo->image_height;
    prep->next_buf_row = 0;
}
} // namespace

void jinit_c_prep_controller(jpeg_compress_struct* cinfo,
                             boolean need_full_buffer) { // 0x569E70
    if (need_full_buffer)
        Errexit(cinfo, 4);
    auto* prep = static_cast<my_c_prep_controller*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_c_prep_controller)));
    cinfo->prep = &prep->pub;
    prep->pub.start_pass = start_pass_prep;
    if (cinfo->downsample->need_context_rows)
        Errexit(cinfo, 48); // context rows not compiled
    prep->pub.pre_process_data = pre_process_data;
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        // TERAMATI disasm 0x569E70: lebar =
        // width_in_blocks*max_h*8/h_samp_factor, tinggi =
        // max_v_samp_factor (w3=[cinfo+0x12c]).
        prep->color_buf[ci] = cinfo->mem->alloc_sarray(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            JPOOL_IMAGE,
            compptr->width_in_blocks *
                    static_cast<JDIMENSION>(
                        cinfo->max_h_samp_factor) *
                    DCTSIZE /
                static_cast<JDIMENSION>(compptr->h_samp_factor),
            static_cast<JDIMENSION>(cinfo->max_v_samp_factor));
    }
}

// ================= JCTRANS.C =================
namespace {
struct my_c_coef_controller {
    jpeg_c_coef_controller pub; // 0
    JDIMENSION iMCU_row_num;    // 16
    JDIMENSION mcu_ctr;         // 20
    int32 MCU_vert_offset;      // 24
    int32 MCU_rows_per_iMCU_row; // 28
    jvirt_barray_control** whole_image; // 32
    JBLOCKROW dummy_buffer[10]; // 40
};
VALIDATE_SIZE(my_c_coef_controller, 120);

int32 coef_mcu_rows_per_iMCU_row(jpeg_compress_struct* cinfo,
                                 my_c_coef_controller* coef) {
    if (cinfo->comps_in_scan > 1)
        return 1;
    jpeg_component_info* compptr = cinfo->cur_comp_info[0];
    if (coef->iMCU_row_num < cinfo->total_iMCU_rows - 1)
        return compptr->v_samp_factor;
    return compptr->last_row_height;
}

void start_pass_coef(jpeg_compress_struct* cinfo,
                     J_BUF_MODE pass_mode) { // 0x56ADC8
    auto* coef = reinterpret_cast<my_c_coef_controller*>(
        cinfo->coef);
    if (pass_mode != JBUF_CRANK_DEST)
        Errexit(cinfo, 4);
    coef->iMCU_row_num = 0;
    coef->MCU_rows_per_iMCU_row =
        coef_mcu_rows_per_iMCU_row(cinfo, coef);
    coef->mcu_ctr = 0;
    coef->MCU_vert_offset = 0;
}

// Edge handling via last_col_width/last_row_height and dummy
// blocks carrying only the previous block's DC coefficient
// (TERAMATI); index algebra INFERENSI from disassembly.
boolean compress_output(jpeg_compress_struct* cinfo,
                        JSAMPIMAGE input_buf) { // 0x56AE54
    (void)input_buf;
    auto* coef = reinterpret_cast<my_c_coef_controller*>(
        cinfo->coef);
    JBLOCKARRAY buffer[4];
    for (int32 ci = 0; ci < cinfo->comps_in_scan; ++ci) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        buffer[ci] = cinfo->mem->access_virt_barray(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            coef->whole_image[compptr->component_index],
            coef->iMCU_row_num *
                static_cast<JDIMENSION>(compptr->v_samp_factor),
            static_cast<JDIMENSION>(compptr->v_samp_factor),
            FALSE);
    }
    for (; coef->MCU_vert_offset <
               coef->MCU_rows_per_iMCU_row;
         coef->MCU_vert_offset++) {
        for (; coef->mcu_ctr < cinfo->MCUs_per_row;
             coef->mcu_ctr++) {
            JBLOCKROW MCU_buffer[10];
            int32 blkn = 0;
            for (int32 ci = 0; ci < cinfo->comps_in_scan; ++ci) {
                jpeg_component_info* compptr =
                    cinfo->cur_comp_info[ci];
                JDIMENSION start_col =
                    coef->mcu_ctr *
                    static_cast<JDIMENSION>(compptr->MCU_width);
                int32 xlim =
                    (coef->mcu_ctr < cinfo->MCUs_per_row - 1)
                        ? compptr->MCU_width
                        : compptr->last_col_width;
                // batch61 (lane A/B batch60 wave30): dummy
                // baris hanya di iMCU row terakhir; orig
                // scen0 (iMCU 1/3, last_row_height=1)
                // meneruskan blok asli baris ke-2, bukan
                // dummy. Pola sama y_ok jdcoefct di file
                // ini (input_iMCU_row < last_iMCU_row).
                int32 ylim =
                    (coef->iMCU_row_num <
                         cinfo->total_iMCU_rows - 1 ||
                     coef->MCU_vert_offset <
                         coef->MCU_rows_per_iMCU_row - 1)
                        ? compptr->MCU_height
                        : compptr->last_row_height;
                for (int32 yindex = 0;
                     yindex < compptr->MCU_height; ++yindex) {
                    JBLOCKROW buffer_ptr =
                        buffer[ci][yindex +
                                   coef->MCU_vert_offset] +
                        start_col;
                    for (int32 xindex = 0;
                         xindex < compptr->MCU_width; ++xindex) {
                        if (xindex < xlim && yindex < ylim) {
                            MCU_buffer[blkn++] = buffer_ptr++;
                        } else {
                            MCU_buffer[blkn] =
                                coef->dummy_buffer[blkn];
                            // Only DC replicated (TERAMATI
                            // single ldrh/strh); AC stay zero
                            // from jzero_far at init.
                            coef->dummy_buffer[blkn][0][0] =
                                MCU_buffer[blkn - 1][0][0];
                            blkn++;
                        }
                    }
                }
            }
            if (!cinfo->entropy->encode_mcu(cinfo, MCU_buffer))
                return FALSE;
        }
        coef->mcu_ctr = 0;
    }
    coef->iMCU_row_num++;
    // batch61 (lane A/B batch60 wave30 scen2, iMCU
    // terakhir): orig tetap reset ctr/vert + hitung
    // ulang rows (2 field coef beda: vert 0 vs 2,
    // rows last_row_height vs lama), pola NextIMcuRow
    // L09. Reset tanpa syarat.
    coef->MCU_rows_per_iMCU_row =
        coef_mcu_rows_per_iMCU_row(cinfo, coef);
    coef->mcu_ctr = 0;
    coef->MCU_vert_offset = 0;
    return TRUE;
}
} // namespace

void jpeg_write_coefficients(jpeg_compress_struct* cinfo,
                             jvirt_barray_control** coef_arrays) { // 0x56A93C
    if (cinfo->global_state != 100)
        Errexit1(cinfo, 20, cinfo->global_state);
    jpeg_suppress_tables(cinfo, FALSE);
    cinfo->err->reset_error_mgr(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
    cinfo->dest->init_destination(cinfo);
    cinfo->input_components = 1; // dummy value (TERAMATI)
    jinit_c_master_control(cinfo, TRUE);
    if (cinfo->arith_code)
        Errexit(cinfo, 1); // JERR_ARITH_NOTIMPL
    if (cinfo->progressive_mode)
        Errexit(cinfo, 48); // progressive encoder not compiled
    jinit_huff_encoder(cinfo);
    // jinit_c_coef_controller (trans variant) inlined here.
    auto* coef = static_cast<my_c_coef_controller*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_c_coef_controller)));
    cinfo->coef = &coef->pub;
    coef->pub.start_pass = start_pass_coef;
    coef->pub.compress_data = compress_output;
    coef->whole_image = coef_arrays;
    auto* dummy = static_cast<JBLOCK*>(
        cinfo->mem->alloc_large(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            JPOOL_IMAGE, 10 * sizeof(JBLOCK)));
    jzero_far(dummy, 10 * sizeof(JBLOCK));
    for (int32 i = 0; i < 10; ++i)
        coef->dummy_buffer[i] = &dummy[i];
    jinit_marker_writer(cinfo);
    cinfo->mem->realize_virt_arrays(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
    cinfo->marker->write_file_header(cinfo);
    cinfo->next_scanline = 0;
    cinfo->global_state = 103; // CSTATE_WRCOEFS
}

void jpeg_copy_critical_parameters(
    jpeg_decompress_struct* srcinfo,
    jpeg_compress_struct* dstinfo) { // 0x56AAF4
    if (dstinfo->global_state != 100)
        Errexit1(dstinfo, 20, dstinfo->global_state);
    dstinfo->image_width = srcinfo->image_width;
    dstinfo->image_height = srcinfo->image_height;
    dstinfo->input_components = srcinfo->num_components;
    dstinfo->in_color_space = srcinfo->jpeg_color_space;
    jpeg_set_defaults(dstinfo);
    jpeg_set_colorspace(dstinfo, srcinfo->jpeg_color_space);
    dstinfo->data_precision = srcinfo->data_precision;
    dstinfo->CCIR601_sampling = srcinfo->CCIR601_sampling;
    for (int32 i = 0; i < 4; ++i) {
        if (srcinfo->quant_tbl_ptrs[i]) {
            if (!dstinfo->quant_tbl_ptrs[i])
                dstinfo->quant_tbl_ptrs[i] =
                    jpeg_alloc_quant_table(
                        reinterpret_cast<jpeg_common_struct*>(
                            dstinfo));
            std::memcpy(dstinfo->quant_tbl_ptrs[i]->quantval,
                        srcinfo->quant_tbl_ptrs[i]->quantval,
                        64 * sizeof(UINT16));
            dstinfo->quant_tbl_ptrs[i]->sent_table = FALSE;
        }
    }
    dstinfo->num_components = srcinfo->num_components;
    if (dstinfo->num_components < 1 ||
        dstinfo->num_components > 4)
        Errexit2(dstinfo, 26, dstinfo->num_components, 4);
    for (int32 ci = 0; ci < dstinfo->num_components; ++ci) {
        jpeg_component_info* incomp = &srcinfo->comp_info[ci];
        jpeg_component_info* outcomp = &dstinfo->comp_info[ci];
        outcomp->component_id = incomp->component_id;
        outcomp->h_samp_factor = incomp->h_samp_factor;
        outcomp->v_samp_factor = incomp->v_samp_factor;
        outcomp->quant_tbl_no = incomp->quant_tbl_no;
        if (outcomp->quant_tbl_no < 0 ||
            outcomp->quant_tbl_no >= 4 ||
            !srcinfo->quant_tbl_ptrs[outcomp->quant_tbl_no])
            Errexit1(dstinfo, 52, outcomp->quant_tbl_no);
        if (incomp->quant_table) {
            // Verify quant table matches (TERAMATI loop).
            const UINT16* a = incomp->quant_table->quantval;
            const UINT16* b =
                srcinfo->quant_tbl_ptrs[outcomp->quant_tbl_no]
                    ->quantval;
            for (int32 i = 0; i < 64; ++i)
                if (a[i] != b[i])
                    Errexit1(dstinfo, 44,
                             outcomp->quant_tbl_no);
        }
    }
    if (srcinfo->saw_JFIF_marker) {
        if (srcinfo->JFIF_major_version == 1) {
            dstinfo->write_JFIF_header = TRUE;
            dstinfo->JFIF_major_version =
                srcinfo->JFIF_major_version;
            dstinfo->JFIF_minor_version =
                srcinfo->JFIF_minor_version;
        }
        dstinfo->density_unit = srcinfo->density_unit;
        dstinfo->X_density = srcinfo->X_density;
        dstinfo->Y_density = srcinfo->Y_density;
    }
}

// ================= JDATADST.C =================
namespace {
struct my_destination_mgr {
    jpeg_destination_mgr pub; // 0
    __sFILE* outfile;         // 40
    JOCTET* buffer;           // 48
};
VALIDATE_SIZE(my_destination_mgr, 56);
constexpr std::size_t kOutputBufSize = 4096; // TERAMATI

void init_destination(jpeg_compress_struct*) asm("_ZL16init_destinationP20jpeg_compress_struct");
void init_destination(jpeg_compress_struct* cinfo) { // 0x56BAF8
    auto* dest = reinterpret_cast<my_destination_mgr*>(cinfo->dest);
    dest->buffer = static_cast<JOCTET*>(
        AllocSmall(cinfo, JPOOL_IMAGE, kOutputBufSize));
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = kOutputBufSize;
}

boolean empty_output_buffer(jpeg_compress_struct*)
    asm("_ZL19empty_output_bufferP20jpeg_compress_struct");
boolean empty_output_buffer(jpeg_compress_struct* cinfo) { // 0x56BB34
    auto* dest = reinterpret_cast<my_destination_mgr*>(cinfo->dest);
    if (std::fwrite(dest->buffer, 1, kOutputBufSize, AsFile(dest->outfile)) !=
        kOutputBufSize)
        Errexit(cinfo, 37); // JERR_FILE_WRITE
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = kOutputBufSize;
    return TRUE;
}

void term_destination(jpeg_compress_struct*) asm("_ZL16term_destinationP20jpeg_compress_struct");
void term_destination(jpeg_compress_struct* cinfo) { // 0x56BB98
    auto* dest = reinterpret_cast<my_destination_mgr*>(cinfo->dest);
    std::size_t datacount = kOutputBufSize - dest->pub.free_in_buffer;
    if (datacount > 0) {
        if (std::fwrite(dest->buffer, 1, datacount, AsFile(dest->outfile)) !=
            datacount)
            Errexit(cinfo, 37);
    }
    std::fflush(AsFile(dest->outfile));
    if (std::ferror(AsFile(dest->outfile)))
        Errexit(cinfo, 37);
}
} // namespace

void jpeg_stdio_dest(jpeg_compress_struct* cinfo,
                     __sFILE* outfile) { // 0x56BA94
    if (!cinfo->dest)
        cinfo->dest = static_cast<jpeg_destination_mgr*>(
            AllocSmall(cinfo, JPOOL_PERMANENT,
                       sizeof(my_destination_mgr)));
    auto* dest = reinterpret_cast<my_destination_mgr*>(cinfo->dest);
    dest->pub.init_destination = init_destination;
    dest->pub.empty_output_buffer = empty_output_buffer;
    dest->pub.term_destination = term_destination;
    dest->outfile = outfile;
}

// ================= JDCOEFCT.C =================
namespace {
struct my_d_coef_controller {
    jpeg_d_coef_controller pub; // 0
    JDIMENSION MCU_ctr;         // 40
    int32 MCU_vert_offset;      // 44
    int32 MCU_rows_per_iMCU_row; // 48
    JBLOCKROW MCU_buffer[10];   // 56
};
VALIDATE_SIZE(my_d_coef_controller, 136);

int32 d_coef_mcu_rows(jpeg_decompress_struct* cinfo) {
    if (cinfo->comps_in_scan > 1)
        return 1;
    jpeg_component_info* compptr = cinfo->cur_comp_info[0];
    if (cinfo->input_iMCU_row == cinfo->total_iMCU_rows - 1)
        return compptr->last_row_height;
    return compptr->v_samp_factor;
}
} // namespace

namespace l10_jdcoefct {
static void start_input_pass(jpeg_decompress_struct* cinfo) { // 0x56BFAC
    auto* coef = reinterpret_cast<my_d_coef_controller*>(
        cinfo->coef);
    cinfo->input_iMCU_row = 0;
    coef->MCU_rows_per_iMCU_row = d_coef_mcu_rows(cinfo);
    coef->MCU_ctr = 0;
    coef->MCU_vert_offset = 0;
}
} // namespace l10_jdcoefct

namespace {
void start_output_pass(jpeg_decompress_struct*)
    asm("_ZL17start_output_passP22jpeg_decompress_struct");
void start_output_pass(jpeg_decompress_struct* cinfo) { // 0x56BFF0
    cinfo->output_iMCU_row = 0;
}
int32 dummy_consume_data(jpeg_decompress_struct*)
    asm("_ZL18dummy_consume_dataP22jpeg_decompress_struct");
int32 dummy_consume_data(jpeg_decompress_struct*) { // 0x56BFF8
    return 0; // JPEG_SUSPENDED
}

// Return codes TERAMATI: 0 suspended, 3 row completed,
// 4 scan completed.
int32 decompress_onepass(jpeg_decompress_struct*, JSAMPIMAGE)
    asm("_ZL18decompress_onepassP22jpeg_decompress_structPPPh");
int32 decompress_onepass(jpeg_decompress_struct* cinfo,
                         JSAMPIMAGE output_buf) { // 0x56C000
    auto* coef = reinterpret_cast<my_d_coef_controller*>(
        cinfo->coef);
    JDIMENSION last_iMCU_row = cinfo->total_iMCU_rows - 1;
    if (cinfo->input_iMCU_row > last_iMCU_row)
        goto row_done;
    {
        JDIMENSION last_MCU_col = cinfo->MCUs_per_row - 1;
        for (; coef->MCU_vert_offset <
                   coef->MCU_rows_per_iMCU_row;
             coef->MCU_vert_offset++) {
            for (; coef->MCU_ctr <= last_MCU_col;
                 coef->MCU_ctr++) {
                jzero_far(coef->MCU_buffer[0],
                          static_cast<std::size_t>(
                              cinfo->blocks_in_MCU) *
                              sizeof(JBLOCK));
                if (!cinfo->entropy->decode_mcu(
                        cinfo, coef->MCU_buffer)) {
                    // Suspend: state already in coef fields.
                    return 0;
                }
                int32 blkn = 0;
                for (int32 ci = 0; ci < cinfo->comps_in_scan;
                     ++ci) {
                    jpeg_component_info* compptr =
                        cinfo->cur_comp_info[ci];
                    if (!compptr->component_needed) {
                        blkn += compptr->MCU_blocks;
                        continue;
                    }
                    int32 xlim =
                        (coef->MCU_ctr < last_MCU_col)
                            ? compptr->MCU_width
                            : compptr->last_col_width;
                    for (int32 yindex = 0;
                         yindex < compptr->MCU_height;
                         ++yindex) {
                        boolean y_ok =
                            cinfo->input_iMCU_row <
                                last_iMCU_row ||
                            (coef->MCU_vert_offset + yindex <
                             compptr->last_row_height);
                        if (xlim >= 1 && y_ok) {
                            int32 output_col =
                                static_cast<int32>(coef->MCU_ctr) *
                                compptr->MCU_sample_width;
                            JSAMPARRAY output_ptr =
                                output_buf[compptr
                                               ->component_index] +
                                yindex * compptr->DCT_scaled_size;
                            for (int32 xindex = 0; xindex < xlim;
                                 ++xindex) {
                                cinfo->idct->inverse_DCT
                                    [compptr->component_index](
                                        cinfo, compptr,
                                        coef->MCU_buffer[blkn + xindex][0],
                                        output_ptr,
                                        static_cast<JDIMENSION>(
                                            output_col));
                                output_col +=
                                    compptr->DCT_scaled_size;
                            }
                        }
                        blkn += compptr->MCU_width;
                    }
                }
            }
            coef->MCU_ctr = 0;
        }
        coef->MCU_vert_offset = 0;
    }
row_done:
    cinfo->input_iMCU_row++;
    cinfo->output_iMCU_row++;
    if (cinfo->input_iMCU_row < cinfo->total_iMCU_rows) {
        coef->MCU_rows_per_iMCU_row = d_coef_mcu_rows(cinfo);
        coef->MCU_ctr = 0;
        coef->MCU_vert_offset = 0;
        return 3; // JPEG_ROW_COMPLETED
    }
    cinfo->inputctl->finish_input_pass(cinfo);
    return 4; // JPEG_SCAN_COMPLETED
}
} // namespace

void jinit_d_coef_controller(jpeg_decompress_struct* cinfo,
                             boolean need_full_buffer) { // 0x56BEAC
    auto* coef = static_cast<my_d_coef_controller*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_d_coef_controller)));
    cinfo->coef = &coef->pub;
    coef->pub.start_input_pass = l10_jdcoefct::start_input_pass;
    coef->pub.start_output_pass = start_output_pass;
    if (need_full_buffer)
        Errexit(cinfo, 48); // full-buffer mode not compiled
    auto* buffer = static_cast<JBLOCK*>(
        cinfo->mem->alloc_large(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            JPOOL_IMAGE, 10 * sizeof(JBLOCK)));
    for (int32 i = 0; i < 10; ++i)
        coef->MCU_buffer[i] = &buffer[i];
    coef->pub.consume_data = dummy_consume_data;
    coef->pub.decompress_data = decompress_onepass;
    // coef_arrays left unset (TERAMATI: no store to +32).
}

// ================= JDINPUT.C =================
namespace {
struct my_input_controller {
    jpeg_input_controller pub; // 0
    boolean inheaders;         // 40
};
VALIDATE_SIZE(my_input_controller, 48);

// initial_setup inlined into consume_markers (TERAMATI).
void initial_setup(jpeg_decompress_struct* cinfo) {
    // Parm is the constant 0xFFDC in both branches (quirk).
    if (cinfo->image_height > 0xFFDC ||
        cinfo->image_width > 0xFFDD)
        Errexit1(cinfo, 41, 0xFFDC); // JERR_IMAGE_TOO_BIG
    if (cinfo->data_precision != 8)
        Errexit1(cinfo, 15, cinfo->data_precision);
    if (cinfo->num_components < 1 ||
        cinfo->num_components > 4)
        Errexit2(cinfo, 26, cinfo->num_components, 4);
    cinfo->max_h_samp_factor = 1;
    cinfo->max_v_samp_factor = 1;
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        if (compptr->h_samp_factor < 1 ||
            compptr->h_samp_factor > 4 ||
            compptr->v_samp_factor < 1 ||
            compptr->v_samp_factor > 4)
            Errexit(cinfo, 18); // JERR_BAD_SAMPLING
        if (compptr->h_samp_factor > cinfo->max_h_samp_factor)
            cinfo->max_h_samp_factor = compptr->h_samp_factor;
        if (compptr->v_samp_factor > cinfo->max_v_samp_factor)
            cinfo->max_v_samp_factor = compptr->v_samp_factor;
    }
    cinfo->min_DCT_scaled_size = DCTSIZE;
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        compptr->DCT_scaled_size = DCTSIZE;
        compptr->width_in_blocks = static_cast<JDIMENSION>(
            jdiv_round_up(
                static_cast<long>(cinfo->image_width) *
                    compptr->h_samp_factor,
                static_cast<long>(cinfo->max_h_samp_factor) *
                    DCTSIZE));
        compptr->height_in_blocks = static_cast<JDIMENSION>(
            jdiv_round_up(
                static_cast<long>(cinfo->image_height) *
                    compptr->v_samp_factor,
                static_cast<long>(cinfo->max_v_samp_factor) *
                    DCTSIZE));
        compptr->downsampled_width = static_cast<JDIMENSION>(
            jdiv_round_up(
                static_cast<long>(cinfo->image_width) *
                    compptr->h_samp_factor,
                cinfo->max_h_samp_factor));
        compptr->downsampled_height = static_cast<JDIMENSION>(
            jdiv_round_up(
                static_cast<long>(cinfo->image_height) *
                    compptr->v_samp_factor,
                cinfo->max_v_samp_factor));
        compptr->component_needed = TRUE;
        compptr->quant_table = nullptr;
        compptr->dct_table = nullptr;
    }
    cinfo->total_iMCU_rows = static_cast<JDIMENSION>(
        jdiv_round_up(cinfo->image_height,
                      static_cast<long>(cinfo->max_v_samp_factor) *
                          DCTSIZE));
}

// per_scan_setup inlined into start_input_pass (TERAMATI).
void per_scan_setup(jpeg_decompress_struct* cinfo) {
    if (cinfo->comps_in_scan == 1) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[0];
        cinfo->MCUs_per_row = compptr->width_in_blocks;
        cinfo->MCU_rows_in_scan = compptr->height_in_blocks;
        compptr->MCU_width = 1;
        compptr->MCU_height = 1;
        compptr->MCU_blocks = 1;
        compptr->MCU_sample_width = compptr->DCT_scaled_size;
        compptr->last_col_width = 1;
        int32 tmp = static_cast<int32>(
            compptr->height_in_blocks %
            static_cast<JDIMENSION>(compptr->v_samp_factor));
        compptr->last_row_height =
            tmp ? tmp : compptr->v_samp_factor;
        cinfo->blocks_in_MCU = 1;
        cinfo->MCU_membership[0] = 0;
        return;
    }
    if (cinfo->comps_in_scan < 1 || cinfo->comps_in_scan > 4)
        Errexit2(cinfo, 26, cinfo->comps_in_scan, 4);
    cinfo->MCUs_per_row = static_cast<JDIMENSION>(jdiv_round_up(
        cinfo->image_width,
        static_cast<long>(cinfo->max_h_samp_factor) * DCTSIZE));
    cinfo->MCU_rows_in_scan =
        static_cast<JDIMENSION>(jdiv_round_up(
            cinfo->image_height,
            static_cast<long>(cinfo->max_v_samp_factor) *
                DCTSIZE));
    cinfo->blocks_in_MCU = 0;
    for (int32 ci = 0; ci < cinfo->comps_in_scan; ++ci) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        compptr->MCU_width = compptr->h_samp_factor;
        compptr->MCU_height = compptr->v_samp_factor;
        compptr->MCU_blocks =
            compptr->MCU_width * compptr->MCU_height;
        compptr->MCU_sample_width =
            compptr->MCU_width * compptr->DCT_scaled_size;
        int32 tmp = static_cast<int32>(
            compptr->width_in_blocks %
            static_cast<JDIMENSION>(compptr->h_samp_factor));
        compptr->last_col_width =
            tmp ? tmp : compptr->h_samp_factor;
        tmp = static_cast<int32>(
            compptr->height_in_blocks %
            static_cast<JDIMENSION>(compptr->v_samp_factor));
        compptr->last_row_height =
            tmp ? tmp : compptr->v_samp_factor;
        if (cinfo->blocks_in_MCU + compptr->MCU_blocks > 10)
            Errexit(cinfo, 13); // JERR_BAD_MCU_SIZE
        for (int32 i = 0; i < compptr->MCU_blocks; ++i)
            cinfo->MCU_membership[cinfo->blocks_in_MCU++] = ci;
    }
}
} // namespace

namespace l10_jdinput {
static void start_input_pass(jpeg_decompress_struct*)
    asm("_ZL16start_input_passP22jpeg_decompress_struct");
static void start_input_pass(jpeg_decompress_struct* cinfo) { // 0x56DC7C
    per_scan_setup(cinfo);
    for (int32 ci = 0; ci < cinfo->comps_in_scan; ++ci) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        if (!compptr->quant_table) {
            if (compptr->quant_tbl_no < 0 ||
                compptr->quant_tbl_no >= 4 ||
                !cinfo->quant_tbl_ptrs[compptr->quant_tbl_no])
                Errexit1(cinfo, 52, compptr->quant_tbl_no);
            compptr->quant_table = static_cast<JQUANT_TBL*>(
                AllocSmall(cinfo, JPOOL_IMAGE,
                           sizeof(JQUANT_TBL)));
            std::memcpy(compptr->quant_table,
                        cinfo->quant_tbl_ptrs
                            [compptr->quant_tbl_no],
                        sizeof(JQUANT_TBL));
        }
    }
    cinfo->entropy->start_pass(cinfo);
    cinfo->coef->start_input_pass(cinfo);
    cinfo->inputctl->consume_input = cinfo->coef->consume_data;
}
} // namespace l10_jdinput

namespace {
// Return codes TERAMATI: 0 suspended, 1 SOS, 2 EOI.
int32 consume_markers(jpeg_decompress_struct*) asm("_ZL15consume_markersP22jpeg_decompress_struct");
int32 consume_markers(jpeg_decompress_struct* cinfo) { // 0x56D8DC
    auto* inputctl = reinterpret_cast<my_input_controller*>(
        cinfo->inputctl);
    if (inputctl->pub.eoi_reached)
        return 2;
    int32 val = cinfo->marker->read_markers(cinfo);
    if (val == 2) { // EOI
        inputctl->pub.eoi_reached = TRUE;
        if (inputctl->inheaders) {
            if (cinfo->marker->saw_SOF)
                Errexit(cinfo, 59); // JERR_EOI_EXPECTED
            return 2;
        }
        if (cinfo->input_iMCU_row > cinfo->total_iMCU_rows)
            cinfo->input_iMCU_row = cinfo->total_iMCU_rows;
        return 2;
    }
    if (val != 1) // suspended
        return val;
    // SOS
    if (inputctl->inheaders) {
        initial_setup(cinfo);
        inputctl->pub.has_multiple_scans =
            (cinfo->comps_in_scan < cinfo->num_components)
                ? TRUE
                : cinfo->progressive_mode;
        inputctl->inheaders = FALSE;
        return 1;
    }
    if (!inputctl->pub.has_multiple_scans)
        Errexit(cinfo, 35); // JERR_MISSING_SOF
    l10_jdinput::start_input_pass(cinfo);
    return 1;
}

void reset_input_controller(jpeg_decompress_struct*)
    asm("_ZL22reset_input_controllerP22jpeg_decompress_struct");
void reset_input_controller(jpeg_decompress_struct* cinfo) { // 0x56DC24
    auto* inputctl = reinterpret_cast<my_input_controller*>(
        cinfo->inputctl);
    inputctl->pub.consume_input = consume_markers;
    inputctl->pub.has_multiple_scans = FALSE;
    inputctl->pub.eoi_reached = FALSE;
    inputctl->inheaders = TRUE;
    cinfo->err->reset_error_mgr(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
    cinfo->marker->reset_marker_reader(cinfo);
    cinfo->coef_bits = nullptr;
}

void finish_input_pass(jpeg_decompress_struct*)
    asm("_ZL17finish_input_passP22jpeg_decompress_struct");
void finish_input_pass(jpeg_decompress_struct* cinfo) { // 0x56DEFC
    cinfo->inputctl->consume_input = consume_markers;
}
} // namespace

void jinit_input_controller(jpeg_decompress_struct* cinfo) { // 0x56D868
    // Batch56: pool PERMANENT, bukan IMAGE. TERAMATI
    // disasm 0x56d87c-0x56d888 alloc_small(cinfo, w1=0,
    // 0x30) + batch55 jpeg raster0 log @2 orig
    // src.init_source vs rev malloc(16072) (chunk pool
    // IMAGE pertama: hdr+48+slop 16000).
    auto* inputctl = static_cast<my_input_controller*>(
        AllocSmall(cinfo, JPOOL_PERMANENT,
                   sizeof(my_input_controller)));
    cinfo->inputctl = &inputctl->pub;
    inputctl->pub.consume_input = consume_markers;
    inputctl->pub.reset_input_controller =
        reset_input_controller;
    inputctl->pub.start_input_pass = l10_jdinput::start_input_pass;
    inputctl->pub.finish_input_pass = finish_input_pass;
    inputctl->pub.has_multiple_scans = FALSE;
    inputctl->pub.eoi_reached = FALSE;
    inputctl->inheaders = TRUE;
}

// ================= JDMAINCT.C =================
namespace {
struct my_d_main_controller {
    jpeg_d_main_controller pub; // 0
    JSAMPARRAY buffer[4];       // 16
    boolean buffer_full;        // 48
    JDIMENSION rowgroup_ctr;    // 52
    JSAMPIMAGE xbuffer[2];      // 56
    int32 whichptr;             // 72
    int32 context_state;        // 76
    JDIMENSION rowgroups_avail; // 80
    JDIMENSION iMCU_row_ctr;    // 84
};
VALIDATE_SIZE(my_d_main_controller, 88);

int32 rgroup_of(jpeg_decompress_struct* cinfo,
                jpeg_component_info* compptr) {
    return compptr->v_samp_factor * compptr->DCT_scaled_size /
           cinfo->min_DCT_scaled_size;
}

// Pointer setup inlined into start_pass_main (TERAMATI loop
// bounds; index algebra INFERENSI). Buffer rows allocated
// rgroup*(min_DCT_scaled_size+2) in jinit (TERAMATI).
void set_xbuffer_pointers(jpeg_decompress_struct* cinfo) {
    auto* main = reinterpret_cast<my_d_main_controller*>(
        cinfo->main);
    int32 min_dct = cinfo->min_DCT_scaled_size;
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        int32 rgroup = rgroup_of(cinfo, compptr);
        for (int32 i = 0; i < rgroup * (min_dct + 2); ++i)
            main->xbuffer[0][ci][i] = main->xbuffer[1][ci][i] =
                main->buffer[ci][i];
        for (int32 i = 0; i < 2 * rgroup; ++i) {
            main->xbuffer[1][ci][rgroup * (min_dct - 2) + i] =
                main->buffer[ci][rgroup * min_dct + i];
            main->xbuffer[0][ci][rgroup * min_dct + i] =
                main->buffer[ci][rgroup * (min_dct - 2) + i];
        }
        for (int32 i = 0; i < rgroup; ++i) {
            // Top context rows alias the first rows themselves
            // (jcopy duplicate in process_data_context_main is
            // then a self-copy). Aliasing every context row to
            // buffer[0] made that copy overwrite Y row 0 with
            // row 1 for rgroup=2 (TERAMATI host: decode row 0
            // off by ~+17, r19 decompress maxDiff=20).
            // xbuffer[1] top rows were left uninitialised.
            main->xbuffer[0][ci][-rgroup + i] =
                main->buffer[ci][i];
            main->xbuffer[1][ci][-rgroup + i] =
                main->buffer[ci][rgroup * (min_dct - 2) + i];
        }
    }
}

void process_data_simple_main(jpeg_decompress_struct*, JSAMPARRAY,
                              JDIMENSION*, JDIMENSION)
    asm("_ZL24process_data_simple_mainP22jpeg_decompress_structPPhPjj");
void process_data_simple_main(jpeg_decompress_struct* cinfo,
                              JSAMPARRAY output_buf,
                              JDIMENSION* out_row_ctr,
                              JDIMENSION out_rows_avail) { // 0x56E7C8
    auto* main = reinterpret_cast<my_d_main_controller*>(
        cinfo->main);
    JDIMENSION rowgroups_avail = static_cast<JDIMENSION>(
        cinfo->min_DCT_scaled_size);
    while (main->iMCU_row_ctr < cinfo->total_iMCU_rows) {
        if (!main->buffer_full) {
            int32 val = cinfo->coef->decompress_data(
                cinfo, main->buffer);
            if (val == 0) // suspended
                return;
            main->buffer_full = TRUE;
            main->rowgroup_ctr = 0;
        }
        JDIMENSION out_rows = out_rows_avail - *out_row_ctr;
        if (out_rows > rowgroups_avail - main->rowgroup_ctr)
            out_rows = rowgroups_avail - main->rowgroup_ctr;
        cinfo->post->post_process_data(
            cinfo, main->buffer, &main->rowgroup_ctr,
            rowgroups_avail, output_buf, out_row_ctr,
            out_rows_avail);
        if (main->rowgroup_ctr >= rowgroups_avail) {
            main->buffer_full = FALSE;
            main->iMCU_row_ctr++;
        }
        if (*out_row_ctr >= out_rows_avail)
            return;
    }
}

// Context-row variant; state machine follows upstream
// (INFERENSI where disassembly only confirms constants).
void process_data_context_main(jpeg_decompress_struct*, JSAMPARRAY,
                               JDIMENSION*, JDIMENSION)
    asm("_ZL25process_data_context_mainP22jpeg_decompress_structPPhPjj");
void process_data_context_main(jpeg_decompress_struct* cinfo,
                               JSAMPARRAY output_buf,
                               JDIMENSION* out_row_ctr,
                               JDIMENSION out_rows_avail) { // 0x56E4A4
    auto* main = reinterpret_cast<my_d_main_controller*>(
        cinfo->main);
    JDIMENSION rowgroups_avail = static_cast<JDIMENSION>(
        cinfo->min_DCT_scaled_size);
    while (main->iMCU_row_ctr < cinfo->total_iMCU_rows) {
        if (!main->buffer_full) {
            int32 val = cinfo->coef->decompress_data(
                cinfo, main->xbuffer[main->whichptr]);
            if (val == 0)
                return;
            main->buffer_full = TRUE;
            main->rowgroup_ctr = 0;
            if (main->context_state == 0) {
                // First iMCU row: duplicate top row context.
                for (int32 ci = 0;
                     ci < cinfo->num_components; ++ci) {
                    jpeg_component_info* compptr =
                        &cinfo->comp_info[ci];
                    int32 rgroup = rgroup_of(cinfo, compptr);
                    jcopy_sample_rows(
                        main->xbuffer[main->whichptr][ci], 0,
                        main->xbuffer[main->whichptr][ci],
                        -rgroup, rgroup,
                        compptr->width_in_blocks *
                            static_cast<JDIMENSION>(
                                compptr->DCT_scaled_size));
                }
                main->context_state = 1;
            }
        }
        JDIMENSION out_rows = out_rows_avail - *out_row_ctr;
        if (out_rows > rowgroups_avail - main->rowgroup_ctr)
            out_rows = rowgroups_avail - main->rowgroup_ctr;
        cinfo->post->post_process_data(
            cinfo, main->xbuffer[main->whichptr],
            &main->rowgroup_ctr, rowgroups_avail, output_buf,
            out_row_ctr, out_rows_avail);
        if (main->rowgroup_ctr >= rowgroups_avail) {
            main->buffer_full = FALSE;
            main->iMCU_row_ctr++;
            main->whichptr ^= 1;
            if (main->iMCU_row_ctr >= cinfo->total_iMCU_rows)
                main->context_state = 2;
        }
        if (*out_row_ctr >= out_rows_avail)
            return;
    }
}

void start_pass_main(jpeg_decompress_struct*, J_BUF_MODE)
    asm("_ZL15start_pass_mainP22jpeg_decompress_struct10J_BUF_MODE");
void start_pass_main(jpeg_decompress_struct* cinfo,
                     J_BUF_MODE pass_mode) { // 0x56E0F8
    if (pass_mode != JBUF_PASS_THRU)
        Errexit(cinfo, 4);
    auto* main = reinterpret_cast<my_d_main_controller*>(
        cinfo->main);
    if (cinfo->upsample->need_context_rows) {
        main->pub.process_data = process_data_context_main;
        set_xbuffer_pointers(cinfo);
        main->whichptr = 0;
        main->context_state = 0;
        main->rowgroups_avail = 0;
    } else {
        main->pub.process_data = process_data_simple_main;
    }
    main->buffer_full = FALSE;
    main->rowgroup_ctr = 0;
    main->iMCU_row_ctr = 0;
}
} // namespace

void jinit_d_main_controller(jpeg_decompress_struct* cinfo,
                             boolean need_full_buffer) { // 0x56DF10
    auto* main = static_cast<my_d_main_controller*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_d_main_controller)));
    cinfo->main = &main->pub;
    main->pub.start_pass = start_pass_main;
    if (need_full_buffer)
        Errexit(cinfo, 4);
    boolean need_context = cinfo->upsample->need_context_rows;
    int32 min_dct = cinfo->min_DCT_scaled_size;
    if (need_context) {
        if (min_dct <= 1)
            Errexit(cinfo, 47); // JERR_NOTIMPL (TERAMATI code)
        auto* xbuf = static_cast<JSAMPIMAGE>(AllocSmall(
            cinfo, JPOOL_IMAGE,
            static_cast<std::size_t>(cinfo->num_components) *
                2 * sizeof(JSAMPARRAY)));
        main->xbuffer[0] = xbuf;
        main->xbuffer[1] = xbuf + cinfo->num_components;
        for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
            jpeg_component_info* compptr = &cinfo->comp_info[ci];
            int32 rgroup = rgroup_of(cinfo, compptr);
            auto* rows = static_cast<JSAMPARRAY>(AllocSmall(
                cinfo, JPOOL_IMAGE,
                static_cast<std::size_t>(2 * rgroup *
                                         (min_dct + 4)) *
                    sizeof(JSAMPROW)));
            main->xbuffer[0][ci] = rows + rgroup;
            main->xbuffer[1][ci] =
                rows + rgroup + rgroup * (min_dct + 4);
        }
    }
    // Rows: rgroup*(min_dct + (need_context ? 2 : 0)) TERAMATI.
    int32 row_factor = min_dct + (need_context ? 2 : 0);
    for (int32 ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        int32 rgroup = rgroup_of(cinfo, compptr);
        main->buffer[ci] = cinfo->mem->alloc_sarray(
            reinterpret_cast<jpeg_common_struct*>(cinfo),
            JPOOL_IMAGE,
            compptr->width_in_blocks *
                static_cast<JDIMENSION>(compptr->DCT_scaled_size),
            static_cast<JDIMENSION>(rgroup * row_factor));
    }
}

// ================= JDMASTER.C =================
namespace {
struct my_decomp_master {
    jpeg_decomp_master pub;     // 0
    int32 pass_number;          // 24
    boolean using_merged_upsample; // 28
    jpeg_color_quantizer* quantizer_1pass; // 32
    jpeg_color_quantizer* quantizer_2pass; // 40
};
VALIDATE_SIZE(my_decomp_master, 48);

// Table TERAMATI at 0x75ACB0: RGB reports 4 components.
const int32 kOutComponents[5] = {1, 4, 3, 4, 4};

void calc_output_dimensions(jpeg_decompress_struct* cinfo) {
    cinfo->output_width = cinfo->image_width;
    cinfo->output_height = cinfo->image_height;
    int32 idx = static_cast<int32>(cinfo->out_color_space) - 1;
    cinfo->out_color_components =
        (idx >= 0 && idx < 5) ? kOutComponents[idx]
                              : cinfo->num_components;
    cinfo->rec_outbuf_height = 1;
    // Quirk TERAMATI: +1 when not quantizing.
    cinfo->output_components = cinfo->quantize_colors
        ? 1
        : cinfo->out_color_components + 1;
}

void prepare_range_limit_table(jpeg_decompress_struct* cinfo) {
    // Sizes/offsets TERAMATI (alloc 0x580, limit at +0x100).
    auto* table = static_cast<JSAMPLE*>(
        AllocSmall(cinfo, JPOOL_IMAGE, 1408));
    std::memset(table, 0, 256);
    for (int32 i = 0; i < 256; ++i)
        table[256 + i] = static_cast<JSAMPLE>(i);
    std::memset(table + 512, 0xFF, 384);
    std::memset(table + 896, 0, 384);
    std::memcpy(table + 1280, table + 256, 128);
    cinfo->sample_range_limit = table + 256;
}

void prepare_for_output_pass(jpeg_decompress_struct*)
    asm("_ZL23prepare_for_output_passP22jpeg_decompress_struct");
void prepare_for_output_pass(jpeg_decompress_struct* cinfo) { // 0x5708C0
    auto* master = reinterpret_cast<my_decomp_master*>(
        cinfo->master);
    const boolean was_dummy = master->pub.is_dummy_pass;
    if (was_dummy) {
        // TERAMATI 0x5708c0: sesudah Errexit(48) badan asli langsung ke
        // blok progress (0x5709b4) dan return; start_pass idct/coef/
        // cconvert/upsample/cquantize/post/main TIDAK dijalankan.
        Errexit(cinfo, 48); // dummy/quantize pass not compiled
    } else if (cinfo->quantize_colors && !cinfo->colormap) {
        if (cinfo->two_pass_quantize &&
            cinfo->enable_2pass_quant) {
            cinfo->cquantize = master->quantizer_2pass;
            master->pub.is_dummy_pass = TRUE;
        } else if (cinfo->enable_1pass_quant) {
            cinfo->cquantize = master->quantizer_1pass;
        } else {
            Errexit(cinfo, 46); // JERR_NO_QUANT_TABLE
        }
    }
    if (!was_dummy) {
    cinfo->idct->start_pass(cinfo);
    cinfo->coef->start_output_pass(cinfo);
    if (!cinfo->raw_data_out) {
        if (!master->using_merged_upsample)
            cinfo->cconvert->start_pass(cinfo);
        cinfo->upsample->start_pass(cinfo);
        if (cinfo->quantize_colors)
            cinfo->cquantize->start_pass(
                cinfo, master->pub.is_dummy_pass);
        cinfo->post->start_pass(
            cinfo, master->pub.is_dummy_pass
                       ? static_cast<J_BUF_MODE>(3)
                       : JBUF_PASS_THRU);
        cinfo->main->start_pass(cinfo, JBUF_PASS_THRU);
    }
    }
    if (cinfo->progress) {
        cinfo->progress->completed_passes = master->pass_number;
        cinfo->progress->total_passes = master->pass_number +
            (master->pub.is_dummy_pass ? 2 : 1);
        if (cinfo->buffered_image &&
            !cinfo->inputctl->eoi_reached)
            cinfo->progress->total_passes +=
                cinfo->enable_2pass_quant ? 2 : 1;
    }
}

void finish_output_pass(jpeg_decompress_struct*)
    asm("_ZL18finish_output_passP22jpeg_decompress_struct");
void finish_output_pass(jpeg_decompress_struct* cinfo) { // 0x570A7C
    auto* master = reinterpret_cast<my_decomp_master*>(
        cinfo->master);
    if (cinfo->quantize_colors)
        cinfo->cquantize->color_quantize(cinfo, nullptr,
                                         nullptr, 0);
    master->pass_number++;
}
} // namespace

void jpeg_calc_output_dimensions(
    jpeg_decompress_struct* cinfo) { // 0x570418
    if (cinfo->global_state != 202)
        Errexit1(cinfo, 20, cinfo->global_state);
    calc_output_dimensions(cinfo);
}

void jinit_master_decompress(jpeg_decompress_struct* cinfo) { // 0x5704AC
    auto* master = static_cast<my_decomp_master*>(
        AllocSmall(cinfo, JPOOL_IMAGE,
                   sizeof(my_decomp_master)));
    cinfo->master = &master->pub;
    master->pub.prepare_for_output_pass =
        prepare_for_output_pass;
    master->pub.finish_output_pass = finish_output_pass;
    master->pub.is_dummy_pass = FALSE;
    if (cinfo->global_state != 202)
        Errexit1(cinfo, 20, cinfo->global_state);
    calc_output_dimensions(cinfo);
    prepare_range_limit_table(cinfo);
    if (static_cast<long>(cinfo->output_width) *
            cinfo->output_components >
        0x7FFFFFFFL)
        Errexit(cinfo, 70); // JERR_WIDTH_OVERFLOW
    master->pass_number = 0;
    master->using_merged_upsample = FALSE;
    if (cinfo->quantize_colors) {
        if (!cinfo->buffered_image) {
            cinfo->enable_1pass_quant = FALSE;
            cinfo->enable_external_quant = FALSE;
            cinfo->enable_2pass_quant = FALSE;
        }
        if (cinfo->raw_data_out)
            Errexit(cinfo, 47);
        if (cinfo->out_color_components == 3) {
            if (cinfo->colormap) {
                cinfo->enable_external_quant = TRUE;
            } else if (cinfo->two_pass_quantize) {
                cinfo->enable_2pass_quant = TRUE;
            } else {
                cinfo->enable_1pass_quant = TRUE;
            }
        } else {
            cinfo->enable_1pass_quant = TRUE;
            cinfo->colormap = nullptr;
        }
        // Quantizers not compiled in this build (TERAMATI).
        Errexit(cinfo, 48);
    }
    cinfo->enable_1pass_quant = FALSE;
    cinfo->enable_external_quant = FALSE;
    cinfo->enable_2pass_quant = FALSE;
    if (!cinfo->raw_data_out) {
        if (master->using_merged_upsample)
            Errexit(cinfo, 48);
        jinit_color_deconverter(cinfo);
        jinit_upsampler(cinfo);
        jinit_d_post_controller(cinfo,
                                cinfo->enable_2pass_quant);
    }
    jinit_inverse_dct(cinfo);
    if (cinfo->arith_code)
        Errexit(cinfo, 1);
    if (cinfo->progressive_mode)
        Errexit(cinfo, 48);
    jinit_huff_decoder(cinfo);
    boolean need_full_buffer =
        cinfo->inputctl->has_multiple_scans
            ? TRUE
            : static_cast<boolean>(cinfo->buffered_image != 0);
    jinit_d_coef_controller(cinfo, need_full_buffer);
    if (!cinfo->raw_data_out)
        jinit_d_main_controller(cinfo, FALSE);
    cinfo->mem->realize_virt_arrays(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
    cinfo->inputctl->start_input_pass(cinfo);
}
