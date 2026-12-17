// Host tests for L08_jpeg (source/library/jpeg/L08Jpeg.cpp).
// Externals stubbed here only, with original mangled names.
// Reversed != verified: these pin disassembly behaviour.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "library/jpeg/L08Jpeg.h"

namespace {
int g_destroy_calls = 0;
int g_abort_calls = 0;
int g_marker_writer_calls = 0;

void ThrowError(j_common_ptr cinfo) {
    throw cinfo->err->msg_code;
}
void* FakeAllocSmall(j_common_ptr, int, std::size_t size) {
    return std::calloc(1, size);
}
JSAMPARRAY FakeAllocSarray(j_common_ptr, int, JDIMENSION cols,
                           JDIMENSION rows) {
    JSAMPARRAY a = (JSAMPARRAY)std::calloc(rows, sizeof(JSAMPLE*));
    for (JDIMENSION i = 0; i < rows; i++)
        a[i] = (JSAMPLE*)std::calloc(cols, 1);
    return a;
}
jpeg_memory_mgr g_mem = {};
jpeg_error_mgr g_err = {};

void SetupErr(jpeg_error_mgr& err) {
    std::memset(&err, 0, sizeof(err));
    err.error_exit = ThrowError;
    err.emit_message = [](j_common_ptr, int) {};
    err.reset_error_mgr = [](j_common_ptr) {};
}
}  // namespace

// ---- external stubs (original mangling) ----
void jpeg_destroy(jpeg_common_struct*) { g_destroy_calls++; }
void jpeg_abort(jpeg_common_struct*) { g_abort_calls++; }
void jinit_memory_mgr(jpeg_common_struct* cinfo) {
    g_mem.alloc_small = FakeAllocSmall;
    g_mem.alloc_sarray = FakeAllocSarray;
    cinfo->mem = &g_mem;
}
void jinit_marker_writer(jpeg_compress_struct* cinfo) {
    g_marker_writer_calls++;
    static jpeg_marker_writer writer = {};
    writer.write_tables_only = [](j_compress_ptr) {};
    cinfo->marker = &writer;
}
void jinit_marker_reader(jpeg_decompress_struct*) {}
void jinit_input_controller(jpeg_decompress_struct* cinfo) {
    static jpeg_input_controller ctl = {};
    ctl.consume_input = [](j_decompress_ptr) { return 1; };
    ctl.reset_input_controller = [](j_decompress_ptr) {};
    cinfo->inputctl = &ctl;
}
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct*) {
    return (JQUANT_TBL*)std::calloc(1, sizeof(JQUANT_TBL));
}
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct*) {
    return (JHUFF_TBL*)std::calloc(1, sizeof(JHUFF_TBL));
}
void jcopy_sample_rows(JSAMPARRAY in, int srow, JSAMPARRAY out, int drow,
                       int num_rows, JDIMENSION num_cols) {
    for (int i = 0; i < num_rows; i++)
        std::memcpy(out[drow + i], in[srow + i], num_cols);
}
long jround_up(long a, long b) { return ((a + b - 1) / b) * b; }
extern "C" const int jpeg_natural_order[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

namespace {
jpeg_compress_struct MakeCompress() {
    jpeg_compress_struct cinfo = {};
    SetupErr(g_err);
    cinfo.err = &g_err;
    jpeg_CreateCompress(&cinfo, 62, sizeof(cinfo));
    return cinfo;
}
}  // namespace

int main() {
    // CreateCompress error paths.
    {
        jpeg_compress_struct cinfo = {};
        SetupErr(g_err);
        cinfo.err = &g_err;
        bool threw = false;
        try {
            jpeg_CreateCompress(&cinfo, 61, sizeof(cinfo));
        } catch (int code) {
            threw = code == 12 && g_err.msg_parm.i[0] == 62 &&
                    g_err.msg_parm.i[1] == 61;
        }
        assert(threw);
        threw = false;
        try {
            jpeg_CreateCompress(&cinfo, 62, 4);
        } catch (int code) {
            threw = code == 21;
        }
        assert(threw);
    }
    // Defaults + colorspace + quality.
    jpeg_compress_struct cinfo = MakeCompress();
    assert(cinfo.global_state == 100 && !cinfo.is_decompressor);
    assert(cinfo.input_gamma == 1.0);
    cinfo.image_width = 2;
    cinfo.image_height = 1;
    cinfo.input_components = 4;  // RGBA quirk
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    assert(cinfo.jpeg_color_space == JCS_YCbCr);
    assert(cinfo.num_components == 3);
    assert(cinfo.comp_info[0].h_samp_factor == 2);
    assert(cinfo.comp_info[1].quant_tbl_no == 1);
    assert(cinfo.quant_tbl_ptrs[0]->quantval[0] == 8);  // 16*50%
    assert(cinfo.dc_huff_tbl_ptrs[0]->bits[3] == 5);
    assert(cinfo.ac_huff_tbl_ptrs[0]->bits[16] == 125);
    assert(cinfo.arith_dc_U[0] == 1 && cinfo.arith_ac_K[0] == 5);
    assert(cinfo.JFIF_major_version == 1 && cinfo.X_density == 1);
    assert(jpeg_quality_scaling(0) == 5000);
    assert(jpeg_quality_scaling(25) == 200);
    assert(jpeg_quality_scaling(50) == 100);
    assert(jpeg_quality_scaling(75) == 50);
    assert(jpeg_quality_scaling(100) == 0);
    jpeg_set_quality(&cinfo, 100, 1);
    assert(cinfo.quant_tbl_ptrs[0]->quantval[0] == 1);
    jpeg_set_quality(&cinfo, 1, 1);
    assert(cinfo.quant_tbl_ptrs[0]->quantval[0] == 255);
    jpeg_suppress_tables(&cinfo, 1);
    assert(cinfo.quant_tbl_ptrs[0]->sent_table == 1);
    assert(cinfo.ac_huff_tbl_ptrs[1]->sent_table == 1);
    jpeg_suppress_tables(&cinfo, 0);

    // RGBA -> YCbCr conversion (red, green).
    jinit_color_converter(&cinfo);
    cinfo.cconvert->start_pass(&cinfo);
    {
        unsigned char inrow[8] = {255, 0, 0, 99, 0, 255, 0, 99};
        JSAMPLE* inrows[1] = {inrow};
        unsigned char o0[2] = {}, o1[2] = {}, o2[2] = {};
        JSAMPLE* r0[1] = {o0};
        JSAMPLE* r1[1] = {o1};
        JSAMPLE* r2[1] = {o2};
        JSAMPARRAY out[3] = {r0, r1, r2};
        cinfo.cconvert->color_convert(&cinfo, inrows, out, 0, 1);
        assert(o0[0] == 76 && o1[0] == 85 && o2[0] == 255);
        assert(o0[1] == 150 && o1[1] == 44 && o2[1] == 21);
    }
    // RGB input with 3 components must error (quirk).
    {
        jpeg_compress_struct c2 = MakeCompress();
        c2.input_components = 3;
        c2.in_color_space = JCS_RGB;
        c2.jpeg_color_space = JCS_YCbCr;
        c2.num_components = 3;
        bool threw = false;
        try {
            jinit_color_converter(&c2);
        } catch (int code) {
            threw = code == 9;
        }
        assert(threw);
    }
    // Huffman derived table + encode one MCU + finish.
    {
        jpeg_set_quality(&cinfo, 75, 1);
        jinit_huff_encoder(&cinfo);
        cinfo.comps_in_scan = 1;
        cinfo.cur_comp_info[0] = &cinfo.comp_info[0];
        cinfo.blocks_in_MCU = 1;
        cinfo.MCU_membership[0] = 0;
        cinfo.restart_interval = 0;
        unsigned char buf[256] = {};
        jpeg_destination_mgr dest = {};
        dest.next_output_byte = buf;
        dest.free_in_buffer = sizeof(buf);
        dest.empty_output_buffer = [](j_compress_ptr) {
            return (boolean)0;
        };
        cinfo.dest = &dest;
        cinfo.entropy->start_pass(&cinfo, 0);
        short block[64] = {};
        block[0] = 8;
        block[1] = 3;
        JBLOCKROW rows[1] = {(JBLOCKROW)block};
        assert(cinfo.entropy->encode_mcu(&cinfo, rows) == 1);
        cinfo.entropy->finish_pass(&cinfo);
        std::size_t used = sizeof(buf) - dest.free_in_buffer;
        assert(used >= 1 && used < 16);
        // Gather + optimal table generation.
        cinfo.entropy->start_pass(&cinfo, 1);
        assert(cinfo.entropy->encode_mcu(&cinfo, rows) == 1);
        cinfo.entropy->finish_pass(&cinfo);
        int total = 0;
        for (int i = 1; i <= 16; i++)
            total += cinfo.dc_huff_tbl_ptrs[0]->bits[i];
        assert(total >= 1);
    }
    // gen_optimal_table direct.
    {
        JHUFF_TBL tbl = {};
        long freq[257] = {};
        freq[0] = 100;
        freq[1] = 50;
        freq[2] = 25;
        jpeg_gen_optimal_table(&cinfo, &tbl, freq);
        int total = 0;
        for (int i = 1; i <= 16; i++)
            total += tbl.bits[i];
        assert(total == 3);
        assert(tbl.huffval[0] == 0);
    }
    // Marker writing + write_tables + finish_compress.
    {
        static unsigned char seen[16];
        static int seen_len;
        seen_len = 0;
        jpeg_marker_writer marker = {};
        marker.write_marker_header = [](j_compress_ptr, int m,
                                        unsigned int len) {
            seen[seen_len++] = (unsigned char)m;
            seen[seen_len++] = (unsigned char)len;
        };
        marker.write_marker_byte = [](j_compress_ptr, int v) {
            seen[seen_len++] = (unsigned char)v;
        };
        marker.write_file_trailer = [](j_compress_ptr) {};
        cinfo.marker = &marker;
        cinfo.global_state = 101;
        cinfo.next_scanline = 0;
        const unsigned char data[3] = {1, 2, 3};
        jpeg_write_marker(&cinfo, 0xE0, data, 3);
        jpeg_write_m_header(&cinfo, 0xE1, 2);
        jpeg_write_m_byte(&cinfo, 9);
        assert(seen_len == 8 && seen[0] == 0xE0 && seen[4] == 3);
        jpeg_comp_master master = {};
        master.finish_pass = [](j_compress_ptr) {};
        cinfo.master = &master;
        jpeg_destination_mgr dest = {};
        dest.term_destination = [](j_compress_ptr) {};
        dest.init_destination = [](j_compress_ptr) {};
        cinfo.dest = &dest;
        cinfo.next_scanline = cinfo.image_height;
        int aborts = g_abort_calls;
        jpeg_finish_compress(&cinfo);
        assert(g_abort_calls == aborts + 1);
        jpeg_compress_struct c3 = MakeCompress();
        c3.dest = &dest;
        jpeg_write_tables(&c3);
        assert(g_marker_writer_calls >= 1);
        jpeg_destroy_compress(&c3);
        jpeg_abort_compress(&c3);
        assert(g_destroy_calls >= 1);
    }
    // Decompress side.
    {
        jpeg_decompress_struct dinfo = {};
        SetupErr(g_err);
        dinfo.err = &g_err;
        jpeg_CreateDecompress(&dinfo, 62, sizeof(dinfo));
        assert(dinfo.global_state == 200 && dinfo.is_decompressor);
        jpeg_component_info comps[3] = {};
        comps[0].component_id = 1;
        comps[1].component_id = 2;
        comps[2].component_id = 3;
        dinfo.comp_info = comps;
        dinfo.num_components = 3;
        dinfo.saw_JFIF_marker = 1;
        jpeg_source_mgr src = {};
        src.init_source = [](j_decompress_ptr) {};
        src.term_source = [](j_decompress_ptr) {};
        dinfo.src = &src;
        assert(jpeg_read_header(&dinfo, 1) == 1);
        assert(dinfo.global_state == 202);
        assert(dinfo.jpeg_color_space == JCS_YCbCr);
        assert(dinfo.out_color_space == JCS_RGB);
        assert(dinfo.do_fancy_upsampling == 1);
        assert(dinfo.desired_number_of_colors == 256);
        assert(jpeg_consume_input(&dinfo) == 1);
        assert(jpeg_input_complete(&dinfo) == 0);
        assert(jpeg_has_multiple_scans(&dinfo) == 0);
        dinfo.inputctl->eoi_reached = 1;
        dinfo.global_state = 210;
        assert(jpeg_finish_decompress(&dinfo) == 1);
        jpeg_destroy_decompress(&dinfo);
        jpeg_abort_decompress(&dinfo);
    }
    // Upsampler: h2v2 fancy via sep_upsample.
    {
        jpeg_decompress_struct dinfo = {};
        SetupErr(g_err);
        dinfo.err = &g_err;
        jpeg_CreateDecompress(&dinfo, 62, sizeof(dinfo));
        jpeg_component_info comp = {};
        comp.component_index = 0;
        comp.h_samp_factor = 1;
        comp.v_samp_factor = 1;
        comp.DCT_scaled_size = 8;
        comp.downsampled_width = 2;
        comp.component_needed = 1;
        dinfo.comp_info = &comp;
        dinfo.num_components = 1;
        dinfo.max_h_samp_factor = 2;
        dinfo.max_v_samp_factor = 2;
        dinfo.min_DCT_scaled_size = 8;
        dinfo.do_fancy_upsampling = 1;
        dinfo.output_width = 4;
        dinfo.output_height = 2;
        jinit_upsampler(&dinfo);
        assert(dinfo.upsample->need_context_rows == 1);
        dinfo.upsample->start_pass(&dinfo);
        // Input with context rows: [-1]=row0, [0]=row1, [1]=row2.
        unsigned char r0[2] = {100, 100};
        unsigned char r1[2] = {100, 100};
        unsigned char r2[2] = {100, 100};
        JSAMPLE* inrows[3] = {r0, r1, r2};
        JSAMPARRAY in[1] = {inrows + 1};
        unsigned char outbuf[2][4] = {};
        JSAMPLE* outrows[2] = {outbuf[0], outbuf[1]};
        static JSAMPIMAGE seen_image;
        static JDIMENSION seen_row;
        jpeg_color_deconverter cc = {};
        cc.color_convert = [](j_decompress_ptr, JSAMPIMAGE img,
                              JDIMENSION row, JSAMPARRAY out, int n) {
            seen_image = img;
            seen_row = row;
            for (int i = 0; i < n; i++)
                std::memcpy(out[i], img[0][row + i], 4);
        };
        dinfo.cconvert = &cc;
        JDIMENSION in_ctr = 0, out_ctr = 0;
        dinfo.upsample->upsample(&dinfo, in, &in_ctr, 1, outrows,
                                 &out_ctr, 2);
        assert(out_ctr == 2 && in_ctr == 1);
        assert(outbuf[0][0] == 100 && outbuf[1][3] == 100);
        (void)seen_image;
        (void)seen_row;
    }
    std::printf("test_lib_l08_jpeg: all ok\n");
    return 0;
}
