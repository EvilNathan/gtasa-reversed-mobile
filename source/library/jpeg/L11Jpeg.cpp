#include "L11Jpeg.h"

#include <cstring>

// L11 jpeg reimplementation; see L11Jpeg.h for status/labels.
// Error exits: msg_code (and msg_parm where the original stores
// it) are written, then err->error_exit(cinfo) is called; if it
// returns, execution continues exactly where the original
// fall-through goes (TERAMATI in every function below).

// ---- externals (other jpeg TUs, PLT targets TERAMATI) -------------
void jinit_c_master_control(jpeg_compress_struct* cinfo,
                            unsigned char pass_thru); // 0x5687CC
void jinit_color_converter(jpeg_compress_struct* cinfo); // 0x563AD4
void jinit_downsampler(jpeg_compress_struct* cinfo);     // 0x56A234
void jinit_c_prep_controller(jpeg_compress_struct* cinfo,
                             unsigned char pass_thru); // 0x569E70
void jinit_forward_dct(jpeg_compress_struct* cinfo);   // 0x564310
void jinit_huff_encoder(jpeg_compress_struct* cinfo);  // 0x564D90
void jinit_c_coef_controller(jpeg_compress_struct* cinfo,
                             unsigned char need_full_buffer); // 0x5630A4
void jinit_c_main_controller(jpeg_compress_struct* cinfo,
                             unsigned char pass_thru); // 0x565EF8
void jinit_marker_writer(jpeg_compress_struct* cinfo); // 0x566128
void jinit_master_decompress(jpeg_decompress_struct* cinfo); // 0x5704AC
void jinit_d_coef_controller(jpeg_decompress_struct* cinfo,
                             unsigned char need_full_buffer); // 0x56BEAC
void jinit_huff_decoder(jpeg_decompress_struct* cinfo); // 0x56D23C

namespace {

// ERREXIT with no parameter (msg_parm untouched, TERAMATI).
template <typename Cinfo>
void ErrExit(Cinfo* cinfo, int32 msg_code) {
    cinfo->err->msg_code = msg_code;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_decompress_struct*>(cinfo));
}
// ERREXIT1: msg_parm stored before the call (TERAMATI).
template <typename Cinfo>
void ErrExit1(Cinfo* cinfo, int32 msg_code, int32 parm) {
    cinfo->err->msg_code = msg_code;
    cinfo->err->msg_parm = parm;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_decompress_struct*>(cinfo));
}

} // namespace

// ---- JCINIT.C ------------------------------------------------------
// 0x565E0C. Quirk TERAMATI: the tail call to master->start_pass
// leaves x1 holding the function pointer itself instead of
// JBUF_PASS_THRU (0); the callee evidently ignores it. We pass
// JBUF_PASS_THRU explicitly (shortcut: garbage register not
// reproduced).
void jinit_compress_master(jpeg_compress_struct* cinfo) {
    jinit_c_master_control(cinfo, 0);
    if (!cinfo->raw_data_in) {
        jinit_color_converter(cinfo);
        jinit_downsampler(cinfo);
        jinit_c_prep_controller(cinfo, 0);
    }
    jinit_forward_dct(cinfo);
    if (cinfo->arith_code)
        ErrExit(cinfo, 1); // arithmetic coding not compiled
    else if (cinfo->progressive_mode)
        ErrExit(cinfo, 48); // not compiled (INFERENSI field name)
    else
        jinit_huff_encoder(cinfo);
    jinit_c_coef_controller(
        cinfo, (cinfo->num_components > 1 || cinfo->optimize_coding)
                   ? 1
                   : 0);
    jinit_c_main_controller(cinfo, 0);
    jinit_marker_writer(cinfo);
    cinfo->mem->realize_virt_arrays(
        reinterpret_cast<jpeg_decompress_struct*>(cinfo));
    cinfo->master->start_pass(cinfo, JBUF_PASS_THRU);
}

// ---- JDAPISTD.C ----------------------------------------------------
// 0x56B750. Trimmed vs upstream (TERAMATI): has_multiple_scans
// raises error 48 instead of pre-consuming the input, and after
// master->start_pass a set master->byte_10 raises error 48 in a
// loop (error_exit normally never returns).
int32 jpeg_start_decompress(jpeg_decompress_struct* cinfo) {
    switch (cinfo->global_state) {
    case 202: // DSTATE_READY
        jinit_master_decompress(cinfo);
        if (cinfo->buffered_image) {
            cinfo->global_state = 207; // DSTATE_BUFIMAGE
            return 1;
        }
        cinfo->global_state = 203; // DSTATE_PRELOAD
        [[fallthrough]];
    case 203: // DSTATE_PRELOAD
        if (cinfo->inputctl->has_multiple_scans)
            ErrExit(cinfo, 48);
        cinfo->output_scan_number = cinfo->input_scan_number;
        [[fallthrough]];
    case 204: // DSTATE_PRESCAN
        if (cinfo->global_state != 204) {
            // x1 garbage in the original, as in JCINIT above.
            cinfo->master->start_pass(cinfo, JBUF_PASS_THRU);
            cinfo->output_scanline = 0;
            cinfo->global_state = 204;
        }
        while (cinfo->master->byte_10)
            ErrExit(cinfo, 48);
        cinfo->global_state = cinfo->raw_data_out ? 206 : 205;
        return 1;
    default:
        ErrExit1(cinfo, 20, cinfo->global_state); // bad state
        // Fall-through of the original after a returning
        // error_exit: prescan/scan sequence above.
        if (cinfo->global_state != 204) {
            cinfo->master->start_pass(cinfo, JBUF_PASS_THRU);
            cinfo->output_scanline = 0;
            cinfo->global_state = 204;
        }
        while (cinfo->master->byte_10)
            ErrExit(cinfo, 48);
        cinfo->global_state = cinfo->raw_data_out ? 206 : 205;
        return 1;
    }
}

// Shared progress update of read_scanlines/read_raw_data
// (TERAMATI store order: counter, then limit, then monitor).
static void UpdateProgress(jpeg_decompress_struct* cinfo) {
    if (cinfo->progress) {
        cinfo->progress->pass_counter = cinfo->output_scanline;
        cinfo->progress->pass_limit = cinfo->output_height;
        cinfo->progress->progress_monitor(cinfo);
    }
}

// 0x56B88C.
uint32 jpeg_read_scanlines(jpeg_decompress_struct* cinfo,
                           unsigned char** scanlines, uint32 max_lines) {
    if (cinfo->global_state != 205) // DSTATE_SCAN_OK
        ErrExit1(cinfo, 20, cinfo->global_state);
    if (cinfo->output_scanline >= cinfo->output_height) {
        ErrExit(cinfo, 123); // too much data, then warn + return 0
        cinfo->err->emit_message(cinfo, -1);
        return 0;
    }
    UpdateProgress(cinfo);
    uint32 row_ctr = 0;
    cinfo->main->process_data(cinfo, scanlines, &row_ctr, max_lines);
    cinfo->output_scanline += row_ctr;
    return row_ctr;
}

// 0x56B97C.
uint32 jpeg_read_raw_data(jpeg_decompress_struct* cinfo,
                          unsigned char*** data, uint32 max_lines) {
    if (cinfo->global_state != 206) // DSTATE_RAW_OK
        ErrExit1(cinfo, 20, cinfo->global_state);
    if (cinfo->output_scanline >= cinfo->output_height) {
        ErrExit(cinfo, 123);
        cinfo->err->emit_message(cinfo, -1);
        return 0;
    }
    UpdateProgress(cinfo);
    const uint32 lines_per_iMCU_row =
        static_cast<uint32>(cinfo->max_v_samp_factor *
                            cinfo->min_DCT_scaled_size);
    if (max_lines < lines_per_iMCU_row)
        ErrExit(cinfo, 23); // buffer too small; continues anyway
    if (cinfo->coef->decompress_data(cinfo, data)) {
        cinfo->output_scanline += lines_per_iMCU_row;
        return lines_per_iMCU_row;
    }
    return 0;
}

// ---- JDDCTMGR.C ----------------------------------------------------
// 0x56CA10 start_pass (static). Only JDCT_FLOAT (2) is compiled
// in; anything else (or data_precision != 8) raises an error and
// leaves the previous component's method/function in place —
// method/fn are NOT reset per component (quirk TERAMATI).
static void start_pass(jpeg_decompress_struct* cinfo) {
    // AAN row scale factors (double table at 0x75A7F0, TERAMATI).
    static const double kAanScale[8] = {
        1.0, 1.387039845, 1.306562965, 1.175875602,
        1.0, 0.785694958, 0.541196100, 0.275899379,
    };
    int32 method = 0;
    void (*fn)(jpeg_decompress_struct*, jpeg_component_info*, int16*,
               unsigned char**, uint32) = nullptr;
    for (int32 i = 0; i < cinfo->num_components; i++) {
        jpeg_component_info* comp = &cinfo->comp_info[i];
        if (comp->data_precision != 8)
            ErrExit1(cinfo, 7, comp->data_precision);
        else if (cinfo->dct_method != 2)
            ErrExit(cinfo, 48); // only float IDCT compiled
        else {
            method = 2;
            fn = jpeg_idct_float;
        }
        cinfo->idct->idct[i] = fn;
        if (!comp->component_needed)
            continue;
        if (cinfo->idct->cur_method[i] == method)
            continue;
        if (!comp->quant_table)
            continue; // cur_method deliberately not updated
        cinfo->idct->cur_method[i] = method;
        if (method != 2) {
            ErrExit(cinfo, 48);
            continue;
        }
        // dct_table[row*8+col] = quant * aan[row] * aan[col],
        // computed in double, stored float (TERAMATI); quant
        // entries are read as unsigned 16-bit.
        for (int32 row = 0; row < 8; row++)
            for (int32 col = 0; col < 8; col++)
                comp->dct_table[row * 8 + col] =
                    static_cast<float>(comp->quant_table[row * 8 + col] *
                                       kAanScale[row] * kAanScale[col]);
    }
}

// 0x56C964.
void jinit_inverse_dct(jpeg_decompress_struct* cinfo) {
    auto* idct = static_cast<jpeg_inverse_dct*>(
        cinfo->mem->alloc_small(cinfo, 1, sizeof(jpeg_inverse_dct)));
    cinfo->idct = idct;
    idct->start_pass = start_pass;
    for (int32 i = 0; i < cinfo->num_components; i++) {
        float* table = static_cast<float*>(
            cinfo->mem->alloc_small(cinfo, 1, 0x100));
        cinfo->comp_info[i].dct_table = table;
        std::memset(table, 0, 0x100);
        idct->cur_method[i] = -1;
    }
}

// ---- JDPOSTCT.C ----------------------------------------------------
// 0x570BFC post_process_1pass (static): upsample into the strip
// buffer, then quantize from it. num_rows is the unsigned
// min(max_rows - *out_row_ctr, strip_height) (TERAMATI csel).
static void post_process_1pass(jpeg_decompress_struct* cinfo,
                               unsigned char*** input_buf,
                               uint32* in_row_group_ctr,
                               uint32 in_row_groups_avail,
                               unsigned char** output_buf,
                               uint32* out_row_ctr, uint32 max_rows) {
    jpeg_d_post_controller* post = cinfo->post;
    uint32 num_rows = max_rows - *out_row_ctr;
    if (num_rows > post->strip_height)
        num_rows = post->strip_height;
    cinfo->upsample->upsample(cinfo, input_buf, in_row_group_ctr,
                              in_row_groups_avail, post->buffer,
                              &num_rows, num_rows);
    cinfo->cquantize->color_quantize(cinfo, post->buffer,
                                     output_buf + *out_row_ctr,
                                     num_rows);
    *out_row_ctr += num_rows;
}

// 0x570B70 start_pass_dpost (static). Only JBUF_PASS_THRU;
// 2-pass quantize is not compiled (error 4, TERAMATI).
static void start_pass_dpost(jpeg_decompress_struct* cinfo,
                             J_BUF_MODE pass_mode) {
    jpeg_d_post_controller* post = cinfo->post;
    if (pass_mode != JBUF_PASS_THRU) {
        ErrExit(cinfo, 4);
    } else if (cinfo->quantize_colors) {
        post->post_process_data = post_process_1pass;
        if (!post->buffer)
            post->buffer = cinfo->mem->access_virt_sarray(
                cinfo, post->whole_image, 0, post->strip_height, 1);
    } else {
        post->post_process_data = cinfo->upsample->upsample;
    }
    post->next_row = 0;
}

// 0x570AB8. Quirk TERAMATI: strip_height = max_v_samp_factor
// (field 0x17C), not rec_outbuf_height as upstream; the strip
// buffer gets that many rows. need_full_buffer with quantize
// raises error 4 (2-pass not compiled).
void jinit_d_post_controller(jpeg_decompress_struct* cinfo,
                             unsigned char need_full_buffer) {
    auto* post = static_cast<jpeg_d_post_controller*>(
        cinfo->mem->alloc_small(cinfo, 1,
                                sizeof(jpeg_d_post_controller)));
    cinfo->post = post;
    post->start_pass = start_pass_dpost;
    post->whole_image = nullptr;
    post->buffer = nullptr;
    if (cinfo->quantize_colors) {
        post->strip_height =
            static_cast<uint32>(cinfo->max_v_samp_factor);
        if (need_full_buffer)
            ErrExit(cinfo, 4);
        else
            post->buffer = cinfo->mem->alloc_sarray(
                cinfo, 1,
                cinfo->output_width * cinfo->output_components,
                post->strip_height);
    }
}

// ---- JDTRANS.C -----------------------------------------------------
// 0x57183C. consume_input return codes TERAMATI: 0 suspended
// (return NULL), 1/3 progress tick, 2 reached EOI. Quirk
// TERAMATI: on pass_limit rollover only pass_limit grows by
// total_iMCU_rows; completed_passes is never incremented here
// (upstream increments it).
void** jpeg_read_coefficients(jpeg_decompress_struct* cinfo) {
    switch (cinfo->global_state) {
    case 202: { // DSTATE_READY
        cinfo->buffered_image = 1;
        if (cinfo->arith_code)
            ErrExit(cinfo, 1);
        else if (cinfo->progressive_mode)
            ErrExit(cinfo, 48);
        else
            jinit_huff_decoder(cinfo);
        jinit_d_coef_controller(cinfo, 1);
        cinfo->mem->realize_virt_arrays(cinfo);
        cinfo->inputctl->start_input_pass(cinfo);
        if (cinfo->progress) {
            int32 total_passes;
            if (cinfo->progressive_mode)
                total_passes = cinfo->num_components * 3 + 2;
            else if (cinfo->inputctl->has_multiple_scans)
                total_passes = cinfo->num_components;
            else
                total_passes = 1;
            cinfo->progress->pass_counter = 0;
            cinfo->progress->pass_limit =
                static_cast<int64>(cinfo->total_iMCU_rows) *
                total_passes;
            cinfo->progress->completed_passes = 0;
            cinfo->progress->total_passes = total_passes;
        }
        cinfo->global_state = 209;
        break;
    }
    case 209: // already reading coefficients
        break;
    case 207: // DSTATE_BUFIMAGE
    case 210: // coefficients already read
        if (cinfo->buffered_image)
            return cinfo->coef->coef_arrays;
        ErrExit1(cinfo, 20, cinfo->global_state);
        return nullptr;
    default:
        ErrExit1(cinfo, 20, cinfo->global_state);
        return nullptr;
    }
    for (;;) {
        if (cinfo->progress)
            cinfo->progress->progress_monitor(cinfo);
        const int32 retcode = cinfo->inputctl->consume_input(cinfo);
        if (retcode == 0) // JPEG_SUSPENDED
            return nullptr;
        if (retcode == 2) { // JPEG_REACHED_EOI
            cinfo->global_state = 210;
            if (cinfo->buffered_image)
                return cinfo->coef->coef_arrays;
            ErrExit1(cinfo, 20, cinfo->global_state);
            return nullptr;
        }
        if (retcode == 1 || retcode == 3) {
            if (cinfo->progress) {
                if (++cinfo->progress->pass_counter >=
                    cinfo->progress->pass_limit)
                    cinfo->progress->pass_limit +=
                        cinfo->total_iMCU_rows;
            }
        }
    }
}

// ---- JFDCTFLT.C ----------------------------------------------------
// 0x571C68 jpeg_fdct_float: Loeffler float FDCT, rows then
// columns, in place. Constants TERAMATI (float32 in .rodata):
// 0.707106769, 0.382683426, 0.541196108, 1.306563020.
void jpeg_fdct_float(float* data) {
    for (int32 pass = 0; pass < 2; pass++) {
        const int32 stride = pass == 0 ? 1 : 8;
        for (int32 i = 0; i < 8; i++) {
            float* d = data + (pass == 0 ? i * 8 : i);
            const float tmp0 = d[0 * stride] + d[7 * stride];
            const float tmp7 = d[0 * stride] - d[7 * stride];
            const float tmp1 = d[1 * stride] + d[6 * stride];
            const float tmp6 = d[1 * stride] - d[6 * stride];
            const float tmp2 = d[2 * stride] + d[5 * stride];
            const float tmp5 = d[2 * stride] - d[5 * stride];
            const float tmp3 = d[3 * stride] + d[4 * stride];
            const float tmp4 = d[3 * stride] - d[4 * stride];
            const float tmp10 = tmp0 + tmp3;
            const float tmp13 = tmp0 - tmp3;
            const float tmp11 = tmp1 + tmp2;
            const float tmp12 = tmp1 - tmp2;
            d[0 * stride] = tmp10 + tmp11;
            d[4 * stride] = tmp10 - tmp11;
            const float z1 = (tmp12 + tmp13) * 0.707106769f;
            d[2 * stride] = tmp13 + z1;
            d[6 * stride] = tmp13 - z1;
            // Odd part, register-derived from the disassembly
            // (A=tmp7, B=tmp6, C=tmp5, D=tmp4 in upstream names).
            const float s7 = tmp5 + tmp4;
            const float s16 = (tmp6 + tmp5) * 0.707106769f;
            const float s4 = tmp7 + tmp6;
            const float s17 = (s7 - s4) * 0.382683426f;
            const float s19 = tmp7 + s16;
            const float s5 = tmp7 - s16;
            const float o7 = s7 * 0.541196108f + s17;
            const float o4 = s4 * 1.306563020f + s17;
            d[1 * stride] = s19 + o4;
            d[7 * stride] = s19 - o4;
            d[5 * stride] = s5 + o7;
            d[3 * stride] = s5 - o7;
        }
    }
}

// ---- JIDCTFLT.C ----------------------------------------------------
// 0x571E24 jpeg_idct_float: float IDCT with DC-only column
// shortcut. Constants TERAMATI (float32): 1.414213538,
// 1.847759008, 1.082392216, -2.613126040. Both passes use the
// exact sign convention of the disassembly (derived register by
// register; it differs in intermediate signs from upstream
// jidctflt but is the same transform). Output conversion
// TERAMATI: idx = ((int32)value + 4) >> 3 & 0x3FF (fcvtzs
// truncation first), byte = sample_range_limit[0x80 + idx].
namespace {
// One 8-point inverse pass, in[0..7] -> out[0..7].
void IdctPass(const float in[8], float out[8]) {
    const float e0 = in[0] + in[4];
    const float e1 = in[0] - in[4];
    const float e2 = in[2] + in[6];
    const float e3 = in[2] - in[6];
    const float o0 = in[3] + in[5];
    const float o1 = in[5] - in[3];
    const float o2 = in[1] + in[7];
    const float o3 = in[1] - in[7];
    const float a = e0 + e2;
    const float b = e0 - e2;
    const float c = o0 + o2;
    const float d = o2 - o0;
    // Batch59: semantik FNMSUB AArch64 = Rn*Rm-Ra
    // (terverifikasi clang --target=aarch64:
    // fmaf(a,b,-c) -> fnmsub), BUKAN Ra-Rn*Rm seperti
    // dibaca batch58. TERAMATI disasm jpeg_idct_float
    // 0x571f90 fnmsub s6,e3,c,e2 -> f=e3*c-e2;
    // 0x571fb8 fnmsub s16,o3,1.082392216,z5 ->
    // j=o3*1.082392216-z5; 0x571fc8 fnmsub s6,d,c,k ->
    // l=d*c-k (row pass 0x5720ac/0x572134/0x5720f8 sama).
    // Batch58 raster0 scanbytes justru menjauh dari orig
    // (R+3,G-1,B-6 per piksel vs PIL/orig), konsisten
    // tanda f/j/l terbalik.
    const float f = e3 * 1.414213538f - e2; // fnmsub
    const float g = e1 + f;
    const float h = e1 - f;
    const float z5 = (o1 + o3) * 1.847759008f;
    const float i = o1 * -2.613126040f + z5;
    const float j = o3 * 1.082392216f - z5; // fnmsub
    const float k = i - c;
    const float l = d * 1.414213538f - k; // fnmsub
    const float m = j + l;
    out[0] = a + c;
    out[7] = a - c;
    out[1] = g + k;
    out[6] = g - k;
    out[2] = h + l;
    out[5] = h - l;
    out[3] = b - m;
    out[4] = b + m;
}
} // namespace

void jpeg_idct_float(jpeg_decompress_struct* cinfo,
                     jpeg_component_info* compptr, int16* coef_block,
                     unsigned char** output_buf, uint32 output_col) {
    const float* dct_table = compptr->dct_table;
    const unsigned char* range_limit = cinfo->sample_range_limit + 0x80;
    float workspace[64];

    // Column pass (dequantize + inverse), DC-only shortcut when
    // all AC coefficients in the column are zero (TERAMATI).
    for (int32 col = 0; col < 8; col++) {
        float in[8], out[8];
        bool dc_only = true;
        for (int32 row = 1; row < 8; row++)
            if (coef_block[row * 8 + col] != 0)
                dc_only = false;
        if (dc_only) {
            const float dc = dct_table[col] * coef_block[col];
            for (int32 row = 0; row < 8; row++)
                workspace[row * 8 + col] = dc;
            continue;
        }
        for (int32 row = 0; row < 8; row++)
            in[row] = dct_table[row * 8 + col] *
                      coef_block[row * 8 + col];
        IdctPass(in, out);
        for (int32 row = 0; row < 8; row++)
            workspace[row * 8 + col] = out[row];
    }

    // Row pass with range limiting.
    for (int32 row = 0; row < 8; row++) {
        float out[8];
        IdctPass(workspace + row * 8, out);
        for (int32 col = 0; col < 8; col++) {
            const int32 idx =
                (static_cast<int32>(out[col]) + 4) >> 3 & 0x3FF;
            output_buf[row][output_col + col] = range_limit[idx];
        }
    }
}
