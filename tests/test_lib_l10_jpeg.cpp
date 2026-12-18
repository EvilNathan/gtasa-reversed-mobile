// Host tests for L10_jpeg chunk (source/library/jpeg/).
// Externals from other TUs are stubbed here only.
#include "../source/library/jpeg/L10Jpeg.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// ---- external stubs ----
static int g_suppress = 0, g_compress_master = 0;
void jpeg_suppress_tables(jpeg_compress_struct*, boolean) {
    ++g_suppress;
}
void jinit_compress_master(jpeg_compress_struct*) {
    ++g_compress_master;
}
void jpeg_fdct_float(float* data) { // identity stand-in
    for (int i = 0; i < 64; ++i)
        data[i] *= 8.0f;
}
static int g_c_master = 0, g_marker_writer = 0, g_huff_enc = 0;
void jinit_c_master_control(jpeg_compress_struct*, boolean) {
    ++g_c_master;
}
void jinit_marker_writer(jpeg_compress_struct*) {
    ++g_marker_writer;
}
void jinit_huff_encoder(jpeg_compress_struct*) { ++g_huff_enc; }
static int g_set_defaults = 0, g_set_colorspace = 0;
void jpeg_set_defaults(jpeg_compress_struct* c) {
    ++g_set_defaults;
    c->comp_info = static_cast<jpeg_component_info*>(
        std::calloc(4, sizeof(jpeg_component_info)));
}
void jpeg_set_colorspace(jpeg_compress_struct*, J_COLOR_SPACE) {
    ++g_set_colorspace;
}
static int g_idct = 0, g_upsampler = 0, g_cdeconv = 0, g_post = 0,
           g_huff_dec = 0;
void jinit_inverse_dct(jpeg_decompress_struct* d) {
    ++g_idct;
    d->idct = static_cast<jpeg_inverse_dct*>(
        std::calloc(1, sizeof(jpeg_inverse_dct)));
    d->idct->start_pass = [](jpeg_decompress_struct*) {};
}
void jinit_upsampler(jpeg_decompress_struct* d) {
    ++g_upsampler;
    d->upsample = static_cast<jpeg_upsampler*>(
        std::calloc(1, sizeof(jpeg_upsampler)));
    d->upsample->start_pass = [](jpeg_decompress_struct*) {};
}
void jinit_color_deconverter(jpeg_decompress_struct* d) {
    ++g_cdeconv;
    d->cconvert = static_cast<jpeg_color_deconverter*>(
        std::calloc(1, sizeof(jpeg_color_deconverter)));
    d->cconvert->start_pass = [](jpeg_decompress_struct*) {};
}
void jinit_d_post_controller(jpeg_decompress_struct* d, boolean) {
    ++g_post;
    d->post = static_cast<jpeg_d_post_controller*>(
        std::calloc(1, sizeof(jpeg_d_post_controller)));
    d->post->start_pass = [](jpeg_decompress_struct*, J_BUF_MODE) {};
}
void jinit_huff_decoder(jpeg_decompress_struct*) { ++g_huff_dec; }

// ---- fake error/memory managers ----
static int g_last_error = 0;
static void FakeErrorExit(jpeg_common_struct* c) {
    g_last_error = c->err->msg_code;
    throw g_last_error;
}
static std::vector<void*> g_allocs;
static void* FakeAlloc(jpeg_common_struct*, int32, std::size_t n) {
    void* p = std::calloc(1, n);
    g_allocs.push_back(p);
    return p;
}
static JSAMPARRAY FakeAllocSarray(jpeg_common_struct*, int32,
                                  JDIMENSION cols, JDIMENSION rows) {
    auto* arr = static_cast<JSAMPARRAY>(
        FakeAlloc(nullptr, 0, rows * sizeof(JSAMPROW)));
    for (JDIMENSION i = 0; i < rows; ++i)
        arr[i] = static_cast<JSAMPROW>(FakeAlloc(nullptr, 0, cols));
    return arr;
}
static void FakeFreePool(jpeg_common_struct*, int32) {}
static void FakeSelfDestruct(jpeg_common_struct*) {}
static void FakeRealize(jpeg_common_struct*) {}
static JBLOCKARRAY FakeAccessBarray(jpeg_common_struct*,
                                    jvirt_barray_control* ctl,
                                    JDIMENSION, JDIMENSION, boolean) {
    return ctl->mem_buffer;
}

static jpeg_error_mgr g_err;
static jpeg_memory_mgr g_mem;
static void SetupManagers(jpeg_common_struct* c) {
    std::memset(&g_err, 0, sizeof(g_err));
    std::memset(&g_mem, 0, sizeof(g_mem));
    g_err.error_exit = FakeErrorExit;
    g_err.emit_message = [](jpeg_common_struct*, int32) {};
    g_err.reset_error_mgr = [](jpeg_common_struct*) {};
    g_mem.alloc_small = FakeAlloc;
    g_mem.alloc_large = FakeAlloc;
    g_mem.alloc_sarray = FakeAllocSarray;
    g_mem.free_pool = FakeFreePool;
    g_mem.self_destruct = FakeSelfDestruct;
    g_mem.realize_virt_arrays = FakeRealize;
    g_mem.access_virt_barray = FakeAccessBarray;
    c->err = &g_err;
    c->mem = &g_mem;
}

int main() {
    // JUTILS
    CHECK(jdiv_round_up(17, 8) == 3);
    CHECK(jdiv_round_up(16, 8) == 2);
    CHECK(jround_up(17, 8) == 24);
    unsigned char r0[4] = {1, 2, 3, 4}, r1[4] = {};
    JSAMPROW in_rows[1] = {r0}, out_rows[1] = {r1};
    jcopy_sample_rows(in_rows, 0, out_rows, 0, 1, 4);
    CHECK(r1[3] == 4);
    JBLOCK blk_in[1] = {}, blk_out[1] = {};
    blk_in[0][63] = 7;
    jcopy_block_row(blk_in, blk_out, 1);
    CHECK(blk_out[0][63] == 7);
    jzero_far(blk_out, sizeof(blk_out));
    CHECK(blk_out[0][63] == 0);

    // JCOMAPI + alloc tables
    jpeg_compress_struct cinfo{};
    SetupManagers(reinterpret_cast<jpeg_common_struct*>(&cinfo));
    JQUANT_TBL* qt = jpeg_alloc_quant_table(
        reinterpret_cast<jpeg_common_struct*>(&cinfo));
    CHECK(qt && qt->sent_table == FALSE);
    JHUFF_TBL* ht = jpeg_alloc_huff_table(
        reinterpret_cast<jpeg_common_struct*>(&cinfo));
    CHECK(ht && ht->sent_table == FALSE);
    cinfo.global_state = 101;
    jpeg_abort(reinterpret_cast<jpeg_common_struct*>(&cinfo));
    CHECK(cinfo.global_state == 100);

    // JDATADST via tmpfile
    std::FILE* fp = std::tmpfile();
    CHECK(fp != nullptr);
    jpeg_stdio_dest(&cinfo, reinterpret_cast<__sFILE*>(fp));
    cinfo.dest->init_destination(&cinfo);
    std::memset(cinfo.dest->next_output_byte, 'A', 100);
    cinfo.dest->next_output_byte += 100;
    cinfo.dest->free_in_buffer -= 100;
    cinfo.dest->term_destination(&cinfo);
    std::rewind(fp);
    char buf[128] = {};
    CHECK(std::fread(buf, 1, 100, fp) == 100 && buf[99] == 'A');
    std::fclose(fp);

    // JCDCTMGR float-only + forward DCT
    cinfo.num_components = 1;
    cinfo.comp_info = static_cast<jpeg_component_info*>(
        std::calloc(1, sizeof(jpeg_component_info)));
    cinfo.comp_info[0].quant_tbl_no = 0;
    for (int i = 0; i < 64; ++i)
        qt->quantval[i] = 1;
    cinfo.quant_tbl_ptrs[0] = qt;
    cinfo.dct_method = JDCT_FLOAT;
    jinit_forward_dct(&cinfo);
    cinfo.fdct->start_pass(&cinfo);
    unsigned char sample_row[8];
    std::memset(sample_row, 128 + 16, 8);
    JSAMPROW srows[8];
    for (auto& r : srows)
        r = sample_row;
    JBLOCK coef[1] = {};
    cinfo.fdct->forward_DCT(&cinfo, &cinfo.comp_info[0], srows,
                            coef, 0, 0, 1);
    // workspace 16, stub fdct x8 = 128, divisor 1/(1*1*1*8):
    // temp = 16 -> quantized 16.
    CHECK(coef[0][0] == 16);
    cinfo.dct_method = JDCT_ISLOW;
    bool threw = false;
    try {
        jinit_forward_dct(&cinfo);
    } catch (int code) {
        threw = code == 48;
    }
    CHECK(threw);
    cinfo.dct_method = JDCT_FLOAT;

    // JCAPISTD start/write scanlines with fake controllers
    jpeg_comp_master master{};
    master.prepare_for_pass = [](jpeg_compress_struct*) {};
    cinfo.master = &master;
    cinfo.global_state = 100;
    cinfo.raw_data_in = FALSE;
    cinfo.image_height = 8;
    cinfo.next_scanline = 0;
    jpeg_start_compress(&cinfo, TRUE);
    CHECK(g_suppress == 1 && g_compress_master == 1);
    CHECK(cinfo.global_state == 101);
    jpeg_c_main_controller cmain{};
    cmain.process_data = [](jpeg_compress_struct*, JSAMPARRAY,
                            JDIMENSION* ctr, JDIMENSION avail) {
        *ctr = avail;
    };
    cinfo.main = &cmain;
    CHECK(jpeg_write_scanlines(&cinfo, srows, 8) == 8);
    CHECK(cinfo.next_scanline == 8);
    CHECK(jpeg_write_scanlines(&cinfo, srows, 1) == 0); // too much

    // JCMAINCT/JCPREPCT init + start_pass
    cinfo.raw_data_in = FALSE;
    cinfo.comp_info[0].width_in_blocks = 2;
    cinfo.comp_info[0].h_samp_factor = 1; // jinit_c_prep membagi lebar dgn ini (disasm 0x569F4C)
    cinfo.comp_info[0].v_samp_factor = 1;
    cinfo.max_h_samp_factor = 1;
    cinfo.max_v_samp_factor = 1;
    jinit_c_main_controller(&cinfo, FALSE);
    cinfo.main->start_pass(&cinfo, JBUF_PASS_THRU);
    jpeg_downsampler down{};
    down.need_context_rows = FALSE;
    cinfo.downsample = &down;
    jinit_c_prep_controller(&cinfo, FALSE);
    cinfo.prep->start_pass(&cinfo, JBUF_PASS_THRU);
    down.need_context_rows = TRUE;
    threw = false;
    try {
        jinit_c_prep_controller(&cinfo, FALSE);
    } catch (int code) {
        threw = code == 48;
    }
    CHECK(threw);
    down.need_context_rows = FALSE;

    // JCTRANS write_coefficients + compress_output via coef
    cinfo.global_state = 100;
    cinfo.arith_code = FALSE;
    cinfo.progressive_mode = FALSE;
    jpeg_marker_writer marker{};
    marker.write_file_header = [](jpeg_compress_struct*) {};
    // jinit_marker_writer stub does not set cinfo->marker;
    // pre-set it (real init would allocate).
    cinfo.marker = &marker;
    jvirt_barray_control ctl{};
    JBLOCK coef_block[1] = {};
    coef_block[0][0] = 42;
    JBLOCKROW coef_rows[1] = {coef_block};
    ctl.mem_buffer = coef_rows;
    jvirt_barray_control* coef_arrays[1] = {&ctl};
    jpeg_write_coefficients(&cinfo, coef_arrays);
    CHECK(cinfo.global_state == 103);
    CHECK(g_c_master == 1 && g_huff_enc == 1);
    cinfo.comps_in_scan = 1;
    cinfo.cur_comp_info[0] = &cinfo.comp_info[0];
    cinfo.comp_info[0].component_index = 0;
    cinfo.comp_info[0].v_samp_factor = 1;
    cinfo.comp_info[0].MCU_width = 1;
    cinfo.comp_info[0].MCU_height = 1;
    cinfo.comp_info[0].last_col_width = 1;
    cinfo.comp_info[0].last_row_height = 1;
    cinfo.MCUs_per_row = 1;
    cinfo.total_iMCU_rows = 1;
    jpeg_entropy_encoder entropy{};
    static JCOEF seen_dc = 0;
    entropy.encode_mcu = [](jpeg_compress_struct*,
                            JBLOCKROW* mcu) {
        seen_dc = mcu[0][0][0];
        return static_cast<boolean>(TRUE);
    };
    cinfo.entropy = &entropy;
    cinfo.coef->start_pass(&cinfo, JBUF_CRANK_DEST);
    CHECK(cinfo.coef->compress_data(&cinfo, nullptr) == TRUE);
    CHECK(seen_dc == 42);

    // copy_critical_parameters
    jpeg_decompress_struct dinfo{};
    SetupManagers(reinterpret_cast<jpeg_common_struct*>(&dinfo));
    dinfo.image_width = 16;
    dinfo.image_height = 16;
    dinfo.num_components = 1;
    dinfo.jpeg_color_space = JCS_GRAYSCALE;
    dinfo.data_precision = 8;
    dinfo.comp_info = static_cast<jpeg_component_info*>(
        std::calloc(1, sizeof(jpeg_component_info)));
    dinfo.comp_info[0].component_id = 1;
    dinfo.comp_info[0].h_samp_factor = 1;
    dinfo.comp_info[0].v_samp_factor = 1;
    dinfo.comp_info[0].quant_tbl_no = 0;
    dinfo.quant_tbl_ptrs[0] = qt;
    jpeg_compress_struct dst{};
    SetupManagers(reinterpret_cast<jpeg_common_struct*>(&dst));
    dst.global_state = 100;
    jpeg_copy_critical_parameters(&dinfo, &dst);
    CHECK(g_set_defaults == 1 && g_set_colorspace == 1);
    CHECK(dst.image_width == 16 && dst.num_components == 1);
    CHECK(dst.comp_info[0].component_id == 1);
    CHECK(dst.quant_tbl_ptrs[0] != nullptr);

    // JDMASTER calc dimensions quirk
    dinfo.global_state = 202;
    dinfo.out_color_space = JCS_RGB;
    dinfo.quantize_colors = FALSE;
    jpeg_calc_output_dimensions(&dinfo);
    CHECK(dinfo.output_width == 16);
    CHECK(dinfo.out_color_components == 4); // RGB quirk
    CHECK(dinfo.output_components == 5);    // +1 quirk
    CHECK(dinfo.rec_outbuf_height == 1);

    // JDINPUT consume_markers SOS -> initial_setup
    dinfo.comp_info[0].h_samp_factor = 1;
    dinfo.comp_info[0].v_samp_factor = 1;
    dinfo.comps_in_scan = 1;
    dinfo.cur_comp_info[0] = &dinfo.comp_info[0];
    jpeg_marker_reader mreader{};
    static int marker_val = 1;
    mreader.read_markers = [](jpeg_decompress_struct*) {
        return marker_val;
    };
    mreader.reset_marker_reader = [](jpeg_decompress_struct*) {};
    dinfo.marker = &mreader;
    jinit_input_controller(&dinfo);
    CHECK(dinfo.inputctl->consume_input(&dinfo) == 1);
    CHECK(dinfo.max_h_samp_factor == 1);
    CHECK(dinfo.comp_info[0].width_in_blocks == 2);
    CHECK(dinfo.total_iMCU_rows == 2);
    marker_val = 2; // EOI
    CHECK(dinfo.inputctl->consume_input(&dinfo) == 2);
    CHECK(dinfo.inputctl->eoi_reached == TRUE);
    dinfo.inputctl->reset_input_controller(&dinfo);
    CHECK(dinfo.inputctl->eoi_reached == FALSE);

    // JDCOEFCT onepass
    dinfo.input_iMCU_row = 0;
    dinfo.total_iMCU_rows = 1;
    dinfo.MCUs_per_row = 1;
    dinfo.blocks_in_MCU = 1;
    dinfo.comps_in_scan = 1;
    dinfo.comp_info[0].component_needed = TRUE;
    dinfo.comp_info[0].component_index = 0;
    dinfo.comp_info[0].MCU_width = 1;
    dinfo.comp_info[0].MCU_height = 1;
    dinfo.comp_info[0].MCU_blocks = 1;
    dinfo.comp_info[0].MCU_sample_width = 8;
    dinfo.comp_info[0].last_col_width = 1;
    dinfo.comp_info[0].last_row_height = 1;
    dinfo.comp_info[0].DCT_scaled_size = 8;
    dinfo.comp_info[0].v_samp_factor = 1;
    jpeg_entropy_decoder decoder{};
    decoder.decode_mcu = [](jpeg_decompress_struct*,
                            JBLOCKROW* mcu) {
        mcu[0][0][0] = 9;
        return static_cast<boolean>(TRUE);
    };
    dinfo.entropy = &decoder;
    jinit_inverse_dct(&dinfo);
    static JCOEF idct_dc = 0;
    dinfo.idct->inverse_DCT[0] = [](jpeg_decompress_struct*,
                                    jpeg_component_info*,
                                    JCOEF* coef, JSAMPARRAY,
                                    JDIMENSION) {
        idct_dc = coef[0];
    };
    jinit_d_coef_controller(&dinfo, FALSE);
    dinfo.coef->start_input_pass(&dinfo);
    dinfo.coef->start_output_pass(&dinfo);
    unsigned char out_row[8] = {};
    JSAMPROW out_comp[1] = {out_row};
    JSAMPARRAY out_image[1] = {out_comp};
    CHECK(dinfo.coef->decompress_data(&dinfo, out_image) == 4);
    CHECK(idct_dc == 9);
    threw = false;
    try {
        jinit_d_coef_controller(&dinfo, TRUE);
    } catch (int code) {
        threw = code == 48;
    }
    CHECK(threw);

    // JDMAINCT simple
    dinfo.min_DCT_scaled_size = 8;
    dinfo.num_components = 1;
    dinfo.comp_info[0].width_in_blocks = 1;
    jpeg_upsampler up{};
    up.need_context_rows = FALSE;
    up.start_pass = [](jpeg_decompress_struct*) {};
    dinfo.upsample = &up;
    jinit_d_main_controller(&dinfo, FALSE);
    dinfo.main->start_pass(&dinfo, JBUF_PASS_THRU);

    // JDMASTER jinit_master_decompress (raw to skip post/main)
    jpeg_decompress_struct d2{};
    SetupManagers(reinterpret_cast<jpeg_common_struct*>(&d2));
    d2.global_state = 202;
    d2.image_width = 8;
    d2.image_height = 8;
    d2.num_components = 1;
    d2.out_color_space = JCS_GRAYSCALE;
    d2.raw_data_out = TRUE;
    d2.comp_info = static_cast<jpeg_component_info*>(
        std::calloc(1, sizeof(jpeg_component_info)));
    d2.comp_info[0].h_samp_factor = 1;
    d2.comp_info[0].v_samp_factor = 1;
    d2.comp_info[0].quant_tbl_no = 0;
    d2.quant_tbl_ptrs[0] = qt;
    d2.comps_in_scan = 1;
    d2.cur_comp_info[0] = &d2.comp_info[0];
    d2.marker = &mreader;
    d2.entropy = &decoder;
    decoder.start_pass = [](jpeg_decompress_struct*) {};
    jinit_input_controller(&d2);
    jinit_master_decompress(&d2);
    CHECK(g_idct >= 2 && g_huff_dec == 1);
    CHECK(d2.sample_range_limit != nullptr);
    CHECK(d2.sample_range_limit[0] == 0);
    CHECK(d2.sample_range_limit[255] == 255);
    CHECK(d2.sample_range_limit[256] == 255);
    CHECK(d2.sample_range_limit[-1] == 0);
    d2.master->prepare_for_output_pass(&d2);
    d2.master->finish_output_pass(&d2);

    // prepare_for_output_pass dummy pass (TERAMATI 0x5708c0): sesudah
    // Errexit(48) yang kembali, badan asli hanya mengupdate progress;
    // start_pass idct/coef/main tidak dijalankan.
    {
        static int idct_calls = 0;
        jpeg_progress_mgr prog{};
        d2.progress = &prog;
        d2.master->is_dummy_pass = TRUE;
        d2.idct->start_pass = [](jpeg_decompress_struct*) {
            ++idct_calls;
        };
        g_err.error_exit = [](jpeg_common_struct* c) {
            g_last_error = c->err->msg_code; // kembali, tidak throw
        };
        d2.master->prepare_for_output_pass(&d2);
        CHECK(g_last_error == 48);
        CHECK(idct_calls == 0);
        CHECK(prog.completed_passes == 1); // pass_number sesudah finish
        CHECK(prog.total_passes == 3);     // pass_number + 2 (dummy)
        d2.progress = nullptr;
        d2.master->is_dummy_pass = FALSE;
        g_err.error_exit = FakeErrorExit;
    }

    // jpeg_destroy
    jpeg_destroy(reinterpret_cast<jpeg_common_struct*>(&d2));
    CHECK(d2.mem == nullptr && d2.global_state == 0);

    if (g_failures == 0)
        std::printf("test_lib_l10_jpeg: all checks passed\n");
    return g_failures ? 1 : 0;
}
