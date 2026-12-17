// Host test for L11 jpeg (reversed, not device-verified).
// Externals (other jpeg TUs) are stubbed here and log their call
// order; controller/memory/error slots are filled with recording
// fakes so state transitions, error codes and quirks from the
// disassembly can be checked.

#include "../source/library/jpeg/L11Jpeg.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const char* s) { g_log.push_back(s); }
static bool LogEq(std::vector<std::string> want) { return g_log == want; }

// ---- externals ------------------------------------------------------
void jinit_c_master_control(jpeg_compress_struct*, unsigned char) {
    Log("c_master");
}
void jinit_color_converter(jpeg_compress_struct*) { Log("cconvert"); }
void jinit_downsampler(jpeg_compress_struct*) { Log("downsample"); }
void jinit_c_prep_controller(jpeg_compress_struct*, unsigned char) {
    Log("c_prep");
}
void jinit_forward_dct(jpeg_compress_struct*) { Log("fdct_init"); }
void jinit_huff_encoder(jpeg_compress_struct*) { Log("huff_enc"); }
static int g_coef_need_full = -1;
void jinit_c_coef_controller(jpeg_compress_struct*, unsigned char f) {
    g_coef_need_full = f;
    Log("c_coef");
}
void jinit_c_main_controller(jpeg_compress_struct*, unsigned char) {
    Log("c_main");
}
void jinit_marker_writer(jpeg_compress_struct*) { Log("marker_w"); }
void jinit_master_decompress(jpeg_decompress_struct*) { Log("master_d"); }
void jinit_d_coef_controller(jpeg_decompress_struct*, unsigned char f) {
    g_coef_need_full = f;
    Log("d_coef");
}
void jinit_huff_decoder(jpeg_decompress_struct*) { Log("huff_dec"); }

// ---- fakes ----------------------------------------------------------
static jpeg_error_mgr g_err;
static jpeg_memory_mgr g_mem;
static jpeg_progress_mgr g_progress;
static int g_error_calls;
static void FakeErrorExit(jpeg_decompress_struct*) {
    g_error_calls++;
    Log("error_exit");
}
static int g_emit_level = 99;
static void FakeEmit(jpeg_decompress_struct*, int32 level) {
    g_emit_level = level;
    Log("emit");
}
static void* FakeAllocSmall(jpeg_decompress_struct*, int32, uint64 n) {
    void* p = std::calloc(1, n);
    Log("alloc_small");
    return p;
}
static unsigned char** FakeAllocSarray(jpeg_decompress_struct*, int32,
                                       uint32 w, uint32 rows) {
    auto** a = static_cast<unsigned char**>(
        std::calloc(rows, sizeof(unsigned char*)));
    for (uint32 i = 0; i < rows; i++)
        a[i] = static_cast<unsigned char*>(std::calloc(w, 1));
    Log("alloc_sarray");
    return a;
}
static void FakeRealize(jpeg_decompress_struct*) { Log("realize"); }
static unsigned char** g_virt_result;
static unsigned char** FakeAccessVirt(jpeg_decompress_struct*, void*,
                                      uint32, uint32, uint8) {
    Log("access_virt");
    return g_virt_result;
}
static void FakeProgress(jpeg_decompress_struct*) { Log("progress"); }

static void ResetCommon(jpeg_error_mgr** err, jpeg_memory_mgr** mem,
                        jpeg_progress_mgr** prog) {
    std::memset(&g_err, 0, sizeof(g_err));
    std::memset(&g_mem, 0, sizeof(g_mem));
    std::memset(&g_progress, 0, sizeof(g_progress));
    g_err.error_exit = FakeErrorExit;
    g_err.emit_message = FakeEmit;
    g_mem.alloc_small = FakeAllocSmall;
    g_mem.alloc_sarray = FakeAllocSarray;
    g_mem.realize_virt_arrays = FakeRealize;
    g_mem.access_virt_sarray = FakeAccessVirt;
    g_progress.progress_monitor = FakeProgress;
    *err = &g_err;
    *mem = &g_mem;
    *prog = &g_progress;
    g_log.clear();
    g_error_calls = 0;
    g_coef_need_full = -1;
}

static jpeg_c_master_control g_cmaster;
static void FakeCMasterStart(jpeg_compress_struct*, J_BUF_MODE m) {
    CHECK(m == JBUF_PASS_THRU);
    Log("cmaster_start");
}
static jpeg_decomp_master g_dmaster;
static void FakeDMasterStart(jpeg_decompress_struct*, J_BUF_MODE) {
    Log("dmaster_start");
}
static jpeg_input_controller g_inputctl;
static std::vector<int32> g_consume_seq;
static int32 FakeConsume(jpeg_decompress_struct*) {
    Log("consume");
    int32 r = g_consume_seq.empty() ? 2 : g_consume_seq.front();
    if (!g_consume_seq.empty())
        g_consume_seq.erase(g_consume_seq.begin());
    return r;
}
static void FakeStartInputPass(jpeg_decompress_struct*) {
    Log("start_input");
}
static jpeg_d_main_controller g_mainctl;
static uint32 g_process_rows;
static void FakeProcess(jpeg_decompress_struct*, unsigned char**,
                        uint32* ctr, uint32) {
    *ctr = g_process_rows;
    Log("process");
}
static jpeg_d_coef_controller g_coefctl;
static uint8 g_decompress_ret;
static void* g_coef_arrays[2];
static uint8 FakeDecompressData(jpeg_decompress_struct*,
                                unsigned char***) {
    Log("decompress_data");
    return g_decompress_ret;
}

static void SetupDecompress(jpeg_decompress_struct* c) {
    std::memset(c, 0, sizeof(*c));
    ResetCommon(&c->err, &c->mem, &c->progress);
    std::memset(&g_dmaster, 0, sizeof(g_dmaster));
    std::memset(&g_inputctl, 0, sizeof(g_inputctl));
    std::memset(&g_mainctl, 0, sizeof(g_mainctl));
    std::memset(&g_coefctl, 0, sizeof(g_coefctl));
    g_dmaster.start_pass = FakeDMasterStart;
    g_inputctl.consume_input = FakeConsume;
    g_inputctl.start_input_pass = FakeStartInputPass;
    g_mainctl.process_data = FakeProcess;
    g_coefctl.decompress_data = FakeDecompressData;
    g_coefctl.coef_arrays = g_coef_arrays;
    c->master = &g_dmaster;
    c->inputctl = &g_inputctl;
    c->main = &g_mainctl;
    c->coef = &g_coefctl;
}

int main() {
    // ---- jinit_compress_master: normal + raw + arith paths
    {
        jpeg_compress_struct c;
        std::memset(&c, 0, sizeof(c));
        ResetCommon(&c.err, &c.mem, &c.progress);
        std::memset(&g_cmaster, 0, sizeof(g_cmaster));
        g_cmaster.start_pass = FakeCMasterStart;
        c.master = &g_cmaster;
        c.num_components = 3;
        jinit_compress_master(&c);
        CHECK(LogEq({"c_master", "cconvert", "downsample", "c_prep",
                     "fdct_init", "huff_enc", "c_coef", "c_main",
                     "marker_w", "realize", "cmaster_start"}));
        CHECK(g_coef_need_full == 1); // num_components > 1

        g_log.clear();
        c.raw_data_in = 1;
        c.num_components = 1;
        c.optimize_coding = 0;
        c.arith_code = 1;
        jinit_compress_master(&c);
        CHECK(LogEq({"c_master", "fdct_init", "error_exit", "c_coef",
                     "c_main", "marker_w", "realize", "cmaster_start"}));
        CHECK(g_err.msg_code == 1);
        CHECK(g_coef_need_full == 0);
    }

    // ---- jpeg_start_decompress
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        c.global_state = 202;
        c.input_scan_number = 5;
        CHECK(jpeg_start_decompress(&c) == 1);
        CHECK(c.global_state == 205);
        CHECK(c.output_scan_number == 5);
        CHECK(LogEq({"master_d", "dmaster_start"}));

        SetupDecompress(&c);
        c.global_state = 202;
        c.buffered_image = 1;
        CHECK(jpeg_start_decompress(&c) == 1);
        CHECK(c.global_state == 207);

        SetupDecompress(&c);
        c.global_state = 203;
        c.raw_data_out = 1;
        g_inputctl.has_multiple_scans = 1;
        CHECK(jpeg_start_decompress(&c) == 1);
        CHECK(g_err.msg_code == 48); // multiple scans rejected
        CHECK(c.global_state == 206);

        SetupDecompress(&c);
        c.global_state = 999;
        jpeg_start_decompress(&c);
        CHECK(g_err.msg_code == 20);
        CHECK(g_err.msg_parm == 999);
    }

    // ---- jpeg_read_scanlines / raw_data
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        c.global_state = 205;
        c.output_height = 10;
        c.output_scanline = 3;
        g_process_rows = 4;
        unsigned char* rows[4] = {};
        CHECK(jpeg_read_scanlines(&c, rows, 4) == 4);
        CHECK(c.output_scanline == 7);
        CHECK(g_progress.pass_counter == 3);
        CHECK(g_progress.pass_limit == 10);

        c.output_scanline = 10;
        CHECK(jpeg_read_scanlines(&c, rows, 4) == 0);
        CHECK(g_err.msg_code == 123);
        CHECK(g_emit_level == -1);

        SetupDecompress(&c);
        c.global_state = 206;
        c.output_height = 100;
        c.max_v_samp_factor = 2;
        c.min_DCT_scaled_size = 8;
        g_decompress_ret = 1;
        unsigned char** data = nullptr;
        CHECK(jpeg_read_raw_data(&c, &data, 16) == 16);
        CHECK(c.output_scanline == 16);
        g_decompress_ret = 0;
        CHECK(jpeg_read_raw_data(&c, &data, 8) == 0);
        CHECK(g_err.msg_code == 23); // max_lines < 16, continues
    }

    // ---- jinit_inverse_dct + start_pass (via controller slot)
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        jpeg_component_info comps[2];
        std::memset(comps, 0, sizeof(comps));
        uint16 quant[64];
        for (int i = 0; i < 64; i++)
            quant[i] = 16;
        comps[0].data_precision = 8;
        comps[0].component_needed = 1;
        comps[0].quant_table = quant;
        comps[1].data_precision = 8;
        comps[1].component_needed = 0;
        c.comp_info = comps;
        c.num_components = 2;
        c.dct_method = 2;
        jinit_inverse_dct(&c);
        CHECK(c.idct != nullptr);
        CHECK(c.idct->cur_method[0] == -1);
        CHECK(comps[0].dct_table != nullptr);
        c.idct->start_pass(&c);
        CHECK(c.idct->idct[0] == jpeg_idct_float);
        CHECK(c.idct->cur_method[0] == 2);
        // dct_table[0] = 16*1*1, [1] = 16*1*1.387039845
        CHECK(std::fabs(comps[0].dct_table[0] - 16.0f) < 1e-4);
        CHECK(std::fabs(comps[0].dct_table[1] - 16.0f * 1.387039845f) <
              1e-3);
        // second run: cur_method already 2, table untouched
        comps[0].dct_table[0] = -1.0f;
        c.idct->start_pass(&c);
        CHECK(comps[0].dct_table[0] == -1.0f);
        // non-float method: error 48
        c.dct_method = 0;
        c.idct->cur_method[0] = -1;
        c.idct->start_pass(&c);
        CHECK(g_err.msg_code == 48);
    }

    // ---- jinit_d_post_controller + start_pass_dpost + 1pass
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        c.quantize_colors = 1;
        c.max_v_samp_factor = 2;
        c.output_width = 8;
        c.output_components = 3;
        jinit_d_post_controller(&c, 0);
        CHECK(c.post->strip_height == 2); // quirk: max_v, not rows
        CHECK(c.post->buffer != nullptr);

        static jpeg_upsampler up;
        static jpeg_color_quantizer quantizer;
        std::memset(&up, 0, sizeof(up));
        std::memset(&quantizer, 0, sizeof(quantizer));
        static uint32 up_rows_seen, quant_rows_seen;
        up.upsample = [](jpeg_decompress_struct*, unsigned char***,
                         uint32*, uint32, unsigned char**, uint32* ctr,
                         uint32 max_rows) {
            up_rows_seen = max_rows;
            *ctr = max_rows; // produce all requested
            Log("upsample");
        };
        quantizer.color_quantize = [](jpeg_decompress_struct*,
                                      unsigned char**, unsigned char**,
                                      uint32 n) {
            quant_rows_seen = n;
            Log("quantize");
        };
        c.upsample = &up;
        c.cquantize = &quantizer;
        c.post->next_row = 7;
        c.post->start_pass(&c, JBUF_PASS_THRU);
        CHECK(c.post->next_row == 0);
        unsigned char* out_rows[8] = {};
        uint32 in_ctr = 0, out_ctr = 1;
        // max_rows-out_ctr = 7 > strip_height 2 -> num_rows = 2
        c.post->post_process_data(&c, nullptr, &in_ctr, 1, out_rows,
                                  &out_ctr, 8);
        CHECK(up_rows_seen == 2);
        CHECK(quant_rows_seen == 2);
        CHECK(out_ctr == 3);

        // need_full_buffer + quantize -> error 4
        SetupDecompress(&c);
        c.quantize_colors = 1;
        jinit_d_post_controller(&c, 1);
        CHECK(g_err.msg_code == 4);
        // pass_mode != thru -> error 4, next_row still zeroed
        c.post->next_row = 9;
        c.post->start_pass(&c, JBUF_SAVE_AND_PASS);
        CHECK(g_err.msg_code == 4);
        CHECK(c.post->next_row == 0);
        // non-quantize: post_process = upsample directly
        c.quantize_colors = 0;
        c.upsample = &up;
        c.post->start_pass(&c, JBUF_PASS_THRU);
        CHECK(c.post->post_process_data == up.upsample);
    }

    // ---- jpeg_read_coefficients
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        c.global_state = 202;
        c.num_components = 3;
        c.total_iMCU_rows = 10;
        g_consume_seq = {1, 1, 2};
        CHECK(jpeg_read_coefficients(&c) == g_coef_arrays);
        CHECK(c.global_state == 209 + 1);
        CHECK(c.buffered_image == 1);
        CHECK(g_coef_need_full == 1);
        CHECK(g_progress.total_passes == 1);
        CHECK(g_progress.pass_counter == 2);
        CHECK(LogEq({"huff_dec", "d_coef", "realize", "start_input",
                     "progress", "consume", "progress", "consume",
                     "progress", "consume"}));
        // already done + buffered -> arrays again, no consume
        g_log.clear();
        CHECK(jpeg_read_coefficients(&c) == g_coef_arrays);
        CHECK(g_log.empty());
        // suspended -> NULL
        SetupDecompress(&c);
        c.global_state = 209;
        g_consume_seq = {0};
        CHECK(jpeg_read_coefficients(&c) == nullptr);
        // arith -> error 1, still proceeds (returning error_exit)
        SetupDecompress(&c);
        c.global_state = 202;
        c.arith_code = 1;
        g_consume_seq = {2};
        jpeg_read_coefficients(&c);
        CHECK(g_err.msg_code == 1);
    }

    // ---- jpeg_fdct_float: constant block -> only DC
    {
        float data[64];
        for (int i = 0; i < 64; i++)
            data[i] = 8.0f;
        jpeg_fdct_float(data);
        CHECK(std::fabs(data[0] - 512.0f) < 0.01f); // 8 * 64
        for (int i = 1; i < 64; i++)
            CHECK(std::fabs(data[i]) < 0.01f);
    }

    // ---- jpeg_idct_float: DC-only block
    {
        jpeg_decompress_struct c;
        SetupDecompress(&c);
        // range_limit[k] = clamp(k,0,255) in this test's table;
        // sample_range_limit points 0x80 before the used window.
        static unsigned char table[0x80 + 1024];
        for (int i = 0; i < 1024; i++)
            table[0x80 + i] =
                static_cast<unsigned char>(i > 255 ? 255 : i);
        c.sample_range_limit = table;
        jpeg_component_info comp;
        std::memset(&comp, 0, sizeof(comp));
        float dct_table[64];
        for (int i = 0; i < 64; i++)
            dct_table[i] = 1.0f;
        comp.dct_table = dct_table;
        int16 coef[64] = {};
        coef[0] = 100; // workspace[0][0]=100, rest 0; row pass
                       // -> 100 everywhere, idx=(100+4)>>3=13
        unsigned char outbuf[8][8];
        unsigned char* out_rows[8];
        for (int i = 0; i < 8; i++) {
            std::memset(outbuf[i], 0, 8);
            out_rows[i] = outbuf[i];
        }
        jpeg_idct_float(&c, &comp, coef, out_rows, 0);
        for (int i = 0; i < 8; i++)
            for (int j = 0; j < 8; j++)
                CHECK(outbuf[i][j] == 13);
        // zero block -> 0
        coef[0] = 0;
        jpeg_idct_float(&c, &comp, coef, out_rows, 0);
        CHECK(outbuf[0][0] == 0 && outbuf[7][7] == 0);
        coef[0] = 64; // row pass -> 64, idx=(64+4)>>3=8
        jpeg_idct_float(&c, &comp, coef, out_rows, 0);
        CHECK(outbuf[3][3] == 8);
        // Single vertical frequency u=1 with AAN-scaled table:
        // out[x] = 100*aan[1]*sqrt(2)*cos((2x+1)pi/16) in every
        // column; x=0 -> 138.7 -> idx 17, x=7 -> -138.7 -> idx
        // wraps to the clamped end of this test's table (255).
        const float aan[8] = {1.0f, 1.387039845f, 1.306562965f,
                              1.175875602f, 1.0f, 0.785694958f,
                              0.541196100f, 0.275899379f};
        for (int r = 0; r < 8; r++)
            for (int col = 0; col < 8; col++)
                dct_table[r * 8 + col] = aan[r] * aan[col];
        std::memset(coef, 0, sizeof(coef));
        coef[8] = 100;
        jpeg_idct_float(&c, &comp, coef, out_rows, 0);
        CHECK(outbuf[0][0] == 17);
        CHECK(outbuf[0][7] == 17);
        CHECK(outbuf[7][0] == 255);
    }

    if (failures == 0)
        std::printf("test_lib_l11_jpeg: all checks passed\n");
    return failures ? 1 : 0;
}
