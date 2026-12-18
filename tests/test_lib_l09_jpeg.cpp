// Host tests for L09_jpeg (source/library/jpeg/L09Jpeg.cpp).
// Externals from other TUs are stubbed here only.
// Reversed != verified: these pin disassembly behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>

#include "library/jpeg/L09Jpeg.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

// ---- memory manager stub ----
void* AllocSmall(j_common_ptr, int, std::size_t size) {
    void* p = std::calloc(1, size);
    return p;
}
JBLOCKARRAY RequestVirtBarray(j_common_ptr, int, boolean,
                              JDIMENSION width, JDIMENSION height,
                              JDIMENSION) {
    auto** rows = static_cast<JBLOCKROW*>(
        std::calloc(height, sizeof(JBLOCKROW)));
    for (JDIMENSION i = 0; i < height; ++i)
        rows[i] = static_cast<JBLOCKROW>(
            std::calloc(width, sizeof(JBLOCK)));
    return rows;
}
JBLOCKARRAY AccessVirtBarray(j_common_ptr, jvirt_barray_ptr virt,
                             JDIMENSION start, JDIMENSION, boolean) {
    return static_cast<JBLOCKARRAY>(virt) + start;
}
jpeg_memory_mgr g_mem{};
jpeg_error_mgr g_err{};
int g_error_code = -1;
struct ErrThrow {};
void ThrowingErrorExit(j_common_ptr cinfo) {
    g_error_code = cinfo->err->msg_code;
    throw ErrThrow{};
}
void InitCommon(jpeg_common_struct* c) {
    std::memset(&g_mem, 0, sizeof(g_mem));
    g_mem.alloc_small = AllocSmall;
    g_mem.request_virt_barray =
        reinterpret_cast<decltype(g_mem.request_virt_barray)>(
            RequestVirtBarray);
    g_mem.access_virt_barray = AccessVirtBarray;
    jpeg_std_error(&g_err);
    c->err = &g_err;
    c->mem = &g_mem;
}
} // namespace

// ---- externals (other TUs) ----
long jdiv_round_up(long a, long b) { return (a + b - 1) / b; }
long jround_up(long a, long b) { return ((a + b - 1) / b) * b; }
void jcopy_sample_rows(JSAMPARRAY input_data, int source_row,
                       JSAMPARRAY output_data, int dest_row,
                       int num_rows, JDIMENSION num_cols) {
    for (int i = 0; i < num_rows; ++i)
        std::memcpy(output_data[dest_row + i],
                    input_data[source_row + i], num_cols);
}
void jzero_far(void* target, std::size_t n) { std::memset(target, 0, n); }
void jpeg_destroy(jpeg_common_struct*) {}
boolean jpeg_resync_to_restart(jpeg_decompress_struct*, int) {
    return 1;
}
extern const int jpeg_natural_order[DCTSIZE2 + 16] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
};

namespace {
void TestErrorAndMem() {
    jpeg_common_struct c{};
    InitCommon(&c);
    CHECK(g_err.last_jpeg_message == 1);
    char buf[200];
    g_err.msg_code = 42;
    g_err.format_message(&c, buf);
    CHECK(std::strcmp(buf, "No errors") == 0); // trimmed table
    CHECK(g_err.msg_parm.i[0] == 42);
    g_err.msg_code = 0;
    g_err.format_message(&c, buf);
    CHECK(std::strcmp(buf, "No errors") == 0);
    // emit_message: warnings counted, trace gating.
    g_err.trace_level = 0;
    g_err.emit_message(&c, -1);
    CHECK(g_err.num_warnings == 1);
    g_err.emit_message(&c, -1);
    CHECK(g_err.num_warnings == 2);
    g_err.reset_error_mgr(&c);
    CHECK(g_err.num_warnings == 0 && g_err.msg_code == 0);
    // output_message (prints "No errors" to stderr; harmless).
    g_err.output_message(&c);
    // error_exit: child process must exit(1).
    pid_t pid = fork();
    if (pid == 0) {
        std::freopen("/dev/null", "w", stderr);
        g_err.error_exit(&c);
        _exit(3);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 1);

    void* p = jpeg_get_small(&c, 64);
    CHECK(p != nullptr);
    jpeg_free_small(&c, p, 64);
    p = jpeg_get_large(&c, 64);
    CHECK(p != nullptr);
    jpeg_free_large(&c, p, 64);
    CHECK(jpeg_mem_available(&c, 1, 12345, 9) == 12345);
    CHECK(jpeg_mem_init(&c) == 0);
    jpeg_mem_term(&c);
    backing_store_struct bs{};
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        jpeg_open_backing_store(&c, &bs, 100);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 49);
    jpeg_std_error(&g_err);
}

void TestStdioSrc() {
    jpeg_decompress_struct d{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d));
    std::FILE* f = std::tmpfile();
    CHECK(f != nullptr);
    const char* data = "hello jpeg world";
    std::fwrite(data, 1, 16, f);
    std::rewind(f);
    jpeg_stdio_src(&d, reinterpret_cast<__sFILE*>(f));
    CHECK(d.src != nullptr && d.src->bytes_in_buffer == 0);
    d.src->init_source(&d);
    CHECK(d.src->fill_input_buffer(&d) == 1);
    CHECK(d.src->bytes_in_buffer == 16);
    CHECK(d.src->next_input_byte[0] == 'h');
    d.src->skip_input_data(&d, 6);
    CHECK(d.src->next_input_byte[0] == 'j');
    d.src->skip_input_data(&d, 100); // past EOF: fake EOI inserted
    CHECK(d.src->bytes_in_buffer == 0 ||
          d.src->next_input_byte != nullptr);
    d.src->term_source(&d);
    // Empty file at start_of_file -> error 42.
    std::FILE* f2 = std::tmpfile();
    jpeg_decompress_struct d2{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d2));
    jpeg_stdio_src(&d2, reinterpret_cast<__sFILE*>(f2));
    d2.src->init_source(&d2);
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        d2.src->fill_input_buffer(&d2);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 42);
    jpeg_std_error(&g_err);
    std::fclose(f);
    std::fclose(f2);
}

void TestDownsampler() {
    jpeg_compress_struct c{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c));
    jpeg_component_info comps[3]{};
    c.comp_info = comps;
    c.num_components = 3;
    c.image_width = 5;
    c.max_h_samp_factor = 2;
    c.max_v_samp_factor = 2;
    comps[0].h_samp_factor = 2;
    comps[0].v_samp_factor = 2;
    comps[0].downsampled_width = 5;
    comps[1].h_samp_factor = 1;
    comps[1].v_samp_factor = 1;
    comps[1].downsampled_width = 3;
    comps[2].h_samp_factor = 1;
    comps[2].v_samp_factor = 2;
    comps[2].downsampled_width = 3;
    // Fork ini menulis width_in_blocks*8 kolom (disasm
    // 0x56A46C.., triase r6), bukan downsampled_width; tanpa
    // width_in_blocks cols=0 dan expand tepi kanan menulis
    // keluar buffer input sempit.
    comps[0].width_in_blocks = 1;
    comps[1].width_in_blocks = 1;
    comps[2].width_in_blocks = 1;
    jinit_downsampler(&c);
    c.downsample->start_pass(&c);
    // Input rows.
    // Baris input selebar width_in_blocks*16: expand tepi
    // kanan h2v1/h2v2 memset sampai lebar itu.
    JSAMPLE in0[2][16] = {{10, 20, 30, 40, 50},
                          {11, 21, 31, 41, 51}};
    JSAMPLE in1[2][16] = {{0, 10, 20, 30, 40, 50},
                          {10, 20, 30, 40, 50, 60}};
    JSAMPLE in2[2][16] = {{0, 10, 20, 30, 40}, {0}};
    JSAMPROW rows0[2] = {in0[0], in0[1]};
    JSAMPROW rows1[2] = {in1[0], in1[1]};
    JSAMPROW rows2[2] = {in2[0], in2[1]};
    JSAMPARRAY in[3] = {rows0, rows1, rows2};
    JSAMPLE out0[2][8]{}, out1[1][8]{}, out2[2][8]{};
    JSAMPROW orows0[2] = {out0[0], out0[1]};
    JSAMPROW orows1[1] = {out1[0]};
    JSAMPROW orows2[2] = {out2[0], out2[1]};
    JSAMPARRAY out[3] = {orows0, orows1, orows2};
    c.downsample->downsample(&c, in, 0, out, 0);
    CHECK(out0[0][0] == 10 && out0[1][4] == 51); // fullsize copy
    // h2v2 bias dither 1,2,1: (1+0+10+10+20)>>2 = 10;
    // expand tepi (image_width=5) menimpa sampel ke-6 dgn
    // sampel terakhir: kolom2 (1+40+40+50+50)>>2 = 45
    CHECK(out1[0][0] == 10);
    CHECK(out1[0][2] == 45);
    // h2v1: (0+10+1)>>1 = 5; odd last = 40
    CHECK(out2[0][0] == 5);
    CHECK(out2[0][2] == 40);
    // int_downsample via 3x? use max 4/2 comp 1x1 -> int (h2v2
    // would win); force max_h=3,max_v=1 comp 1x1.
    jpeg_compress_struct c2{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c2));
    jpeg_component_info comp{};
    comp.h_samp_factor = 1;
    comp.v_samp_factor = 1;
    comp.downsampled_width = 2;
    comp.width_in_blocks = 1; // cols=8, expand ke 3*8=24
    c2.comp_info = &comp;
    c2.num_components = 1;
    c2.image_width = 6;
    c2.max_h_samp_factor = 3;
    c2.max_v_samp_factor = 1;
    jinit_downsampler(&c2);
    JSAMPLE inr[1][24] = {{0, 30, 60, 90, 120, 150}};
    JSAMPROW irows[1] = {inr[0]};
    JSAMPARRAY inb[1] = {irows};
    JSAMPLE outr[1][8]{};
    JSAMPROW orow[1] = {outr[0]};
    JSAMPARRAY outb[1] = {orow};
    c2.downsample->downsample(&c2, inb, 0, outb, 0);
    CHECK(outr[0][0] == 30 && outr[0][1] == 120);
    // CCIR601 -> error 25.
    c2.CCIR601_sampling = 1;
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        jinit_downsampler(&c2);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 25);
    jpeg_std_error(&g_err);
}

JSAMPLE g_range_buf[1024];
JSAMPLE* RangeLimit() {
    for (int i = 0; i < 1024; ++i) {
        int v = i - 256;
        g_range_buf[i] = static_cast<JSAMPLE>(v < 0 ? 0 : v > 255 ? 255 : v);
    }
    return g_range_buf + 256;
}

void TestColorDeconverter() {
    jpeg_decompress_struct d{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d));
    jpeg_component_info comps[4]{};
    d.comp_info = comps;
    d.num_components = 3;
    d.jpeg_color_space = JCS_YCbCr;
    d.out_color_space = JCS_RGB;
    d.output_width = 2;
    d.sample_range_limit = RangeLimit();
    jinit_color_deconverter(&d);
    CHECK(d.out_color_components == 4); // RGBA quirk
    CHECK(d.output_components == 4);
    d.cconvert->start_pass(&d);
    JSAMPLE y[2] = {128, 255}, cb[2] = {128, 128}, cr[2] = {128, 128};
    JSAMPROW ry[1] = {y}, rcb[1] = {cb}, rcr[1] = {cr};
    JSAMPARRAY in[3] = {ry, rcb, rcr};
    JSAMPLE out[8];
    std::memset(out, 0xAB, sizeof(out));
    JSAMPROW rout[1] = {out};
    d.cconvert->color_convert(&d, in, 0, rout, 1);
    CHECK(out[0] == 128 && out[1] == 128 && out[2] == 128);
    CHECK(out[3] == 0xAB); // alpha untouched
    CHECK(out[4] == 255 && out[5] == 255 && out[6] == 255);

    // Gray -> RGB.
    jpeg_decompress_struct d2{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d2));
    d2.comp_info = comps;
    d2.num_components = 1;
    d2.jpeg_color_space = JCS_GRAYSCALE;
    d2.out_color_space = JCS_RGB;
    d2.output_width = 1;
    jinit_color_deconverter(&d2);
    JSAMPLE g[1] = {77};
    JSAMPROW rg[1] = {g};
    JSAMPARRAY ing[1] = {rg};
    JSAMPLE outg[4] = {0, 0, 0, 0xAB};
    JSAMPROW routg[1] = {outg};
    d2.cconvert->color_convert(&d2, ing, 0, routg, 1);
    CHECK(outg[0] == 77 && outg[1] == 77 && outg[2] == 77 &&
          outg[3] == 0xAB);

    // YCbCr -> grayscale: component_needed cleared for chroma.
    jpeg_decompress_struct d3{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d3));
    comps[1].component_needed = 1;
    comps[2].component_needed = 1;
    d3.comp_info = comps;
    d3.num_components = 3;
    d3.jpeg_color_space = JCS_YCbCr;
    d3.out_color_space = JCS_GRAYSCALE;
    d3.output_width = 2;
    jinit_color_deconverter(&d3);
    CHECK(d3.out_color_components == 1);
    CHECK(comps[1].component_needed == 0 &&
          comps[2].component_needed == 0);
    JSAMPLE out3[2]{};
    JSAMPROW rout3[1] = {out3};
    d3.cconvert->color_convert(&d3, in, 0, rout3, 1);
    CHECK(out3[0] == 128 && out3[1] == 255);

    // Null convert (CMYK -> CMYK) and YCCK -> CMYK.
    jpeg_decompress_struct d4{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d4));
    d4.comp_info = comps;
    d4.num_components = 4;
    d4.jpeg_color_space = JCS_CMYK;
    d4.out_color_space = JCS_CMYK;
    d4.output_width = 1;
    jinit_color_deconverter(&d4);
    JSAMPLE c0[1] = {1}, c1[1] = {2}, c2v[1] = {3}, c3[1] = {4};
    JSAMPROW r0[1] = {c0}, r1[1] = {c1}, r2[1] = {c2v}, r3[1] = {c3};
    JSAMPARRAY in4[4] = {r0, r1, r2, r3};
    JSAMPLE out4[4]{};
    JSAMPROW rout4[1] = {out4};
    d4.cconvert->color_convert(&d4, in4, 0, rout4, 1);
    CHECK(out4[0] == 1 && out4[1] == 2 && out4[2] == 3 && out4[3] == 4);

    jpeg_decompress_struct d5{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d5));
    d5.comp_info = comps;
    d5.num_components = 4;
    d5.jpeg_color_space = JCS_YCCK;
    d5.out_color_space = JCS_CMYK;
    d5.output_width = 1;
    d5.sample_range_limit = RangeLimit();
    jinit_color_deconverter(&d5);
    JSAMPLE yy[1] = {128}, cbv[1] = {128}, crv[1] = {128}, kv[1] = {9};
    JSAMPROW ry5[1] = {yy}, rcb5[1] = {cbv}, rcr5[1] = {crv},
             rk5[1] = {kv};
    JSAMPARRAY in5[4] = {ry5, rcb5, rcr5, rk5};
    JSAMPLE out5[4]{};
    JSAMPROW rout5[1] = {out5};
    d5.cconvert->color_convert(&d5, in5, 0, rout5, 1);
    CHECK(out5[0] == 127 && out5[1] == 127 && out5[2] == 127 &&
          out5[3] == 9);
}

void TestHuff() {
    jpeg_decompress_struct d{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d));
    JHUFF_TBL dc{}, ac{};
    dc.bits[2] = 2; // codes 00 -> 0, 01 -> 1
    dc.huffval[0] = 0;
    dc.huffval[1] = 1;
    ac.bits[1] = 1; // code 0 -> EOB
    ac.huffval[0] = 0x00;
    d.dc_huff_tbl_ptrs[0] = &dc;
    d.ac_huff_tbl_ptrs[0] = &ac;
    d_derived_tbl* dtbl = nullptr;
    jpeg_make_d_derived_tbl(&d, 1, 0, &dtbl);
    CHECK(dtbl != nullptr && dtbl->pub == &dc);
    CHECK(dtbl->maxcode[2] == 1 && dtbl->maxcode[1] == -1);
    CHECK(dtbl->look_nbits[0] == 2 && dtbl->look_sym[0] == 0);
    CHECK(dtbl->look_nbits[0x40] == 2 && dtbl->look_sym[0x40] == 1);
    // Bad table index -> error 50.
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        jpeg_make_d_derived_tbl(&d, 1, 7, &dtbl);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 50);
    jpeg_std_error(&g_err);

    // decode_mcu over crafted bitstream 0x0C,0x00,...
    jpeg_component_info comp{};
    comp.dc_tbl_no = 0;
    comp.ac_tbl_no = 0;
    comp.component_needed = 1;
    comp.DCT_scaled_size = 8;
    d.comp_info = &comp;
    d.comps_in_scan = 1;
    d.cur_comp_info[0] = &comp;
    d.blocks_in_MCU = 1;
    d.MCU_membership[0] = 0;
    d.Ss = 0;
    d.Se = 63;
    d.restart_interval = 0;
    // Source stub via stdio.
    std::FILE* f = std::tmpfile();
    JSAMPLE bytes[4] = {0x0C, 0x00, 0x00, 0x00};
    std::fwrite(bytes, 1, 4, f);
    std::rewind(f);
    jpeg_stdio_src(&d, reinterpret_cast<__sFILE*>(f));
    d.src->init_source(&d);
    jinit_huff_decoder(&d);
    d.entropy->start_pass(&d);
    JBLOCK block{};
    JBLOCKROW brow = &block;
    JBLOCKARRAY mcu = &brow;
    CHECK(d.entropy->decode_mcu(&d, mcu) == 1);
    CHECK(block[0] == 0);
    std::memset(block, 0, sizeof(block));
    CHECK(d.entropy->decode_mcu(&d, mcu) == 1);
    CHECK(block[0] == 1); // DC diff +1 accumulated
    std::fclose(f);

    // fill_bit_buffer / huff_decode directly.
    jpeg_decompress_struct d2{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&d2));
    d2.dc_huff_tbl_ptrs[0] = &dc;
    std::FILE* f2 = std::tmpfile();
    JSAMPLE b2[2] = {0x40, 0x00}; // 01......
    std::fwrite(b2, 1, 2, f2);
    std::rewind(f2);
    jpeg_stdio_src(&d2, reinterpret_cast<__sFILE*>(f2));
    d2.src->init_source(&d2);
    jinit_huff_decoder(&d2);
    bitread_working_state state{};
    state.next_input_byte = nullptr;
    state.bytes_in_buffer = 0;
    state.cinfo = &d2;
    CHECK(jpeg_fill_bit_buffer(&state, 0, 0, 8) == 1);
    CHECK(state.bits_left >= 8);
    int s = jpeg_huff_decode(&state, state.get_buffer,
                             state.bits_left, dtbl, 2);
    CHECK(s == 1);
    std::fclose(f2);
}

// ---- coef / master stubs ----
int g_encode_calls = 0;
int g_encode_fail_once = 0;
boolean EncodeMcu(jpeg_compress_struct*, JBLOCKARRAY buffer) {
    ++g_encode_calls;
    if (g_encode_fail_once) {
        g_encode_fail_once = 0;
        return 0;
    }
    CHECK(buffer[0] != nullptr);
    return 1;
}
void ForwardDct(jpeg_compress_struct*, jpeg_component_info*,
                JSAMPARRAY, JBLOCKROW out, JDIMENSION start_row,
                JDIMENSION start_col, JDIMENSION num_blocks) {
    for (JDIMENSION i = 0; i < num_blocks; ++i) {
        std::memset(out[i], 0, sizeof(JBLOCK));
        out[i][0] = static_cast<JCOEF>(start_row + start_col + i + 1);
    }
}
void NoopC(jpeg_compress_struct*) {}
void NoopCBool(jpeg_compress_struct*, boolean) {}

void TestCoef() {
    jpeg_compress_struct c{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c));
    jpeg_component_info comp{};
    comp.component_index = 0;
    comp.h_samp_factor = 1;
    comp.v_samp_factor = 1;
    comp.width_in_blocks = 2;
    comp.height_in_blocks = 1;
    comp.MCU_width = 1;
    comp.MCU_height = 1;
    comp.MCU_blocks = 1;
    comp.MCU_sample_width = 8;
    comp.last_col_width = 1;
    comp.last_row_height = 1;
    c.comp_info = &comp;
    c.num_components = 1;
    c.comps_in_scan = 1;
    c.cur_comp_info[0] = &comp;
    c.MCUs_per_row = 2;
    c.total_iMCU_rows = 1;
    jpeg_forward_dct fdct{};
    fdct.start_pass = NoopC;
    fdct.forward_DCT = ForwardDct;
    c.fdct = &fdct;
    jpeg_entropy_encoder entropy{};
    entropy.start_pass = NoopCBool;
    entropy.encode_mcu = EncodeMcu;
    entropy.finish_pass = NoopC;
    c.entropy = &entropy;

    jinit_c_coef_controller(&c, 0);
    auto* coef = reinterpret_cast<my_c_coef_controller*>(c.coef);
    CHECK(coef->whole_image[0] == nullptr);
    CHECK(coef->buffer[1] == coef->buffer[0] + 1);
    c.coef->start_pass(&c, JBUF_PASS_THRU);
    CHECK(coef->MCU_rows_per_iMCU_row == 1);
    JSAMPLE row[16]{};
    JSAMPROW rows[1] = {row};
    JSAMPARRAY in[1] = {rows};
    g_encode_calls = 0;
    CHECK(c.coef->compress_data(&c, in) == 1);
    CHECK(g_encode_calls == 2);
    CHECK(coef->iMCU_row_num == 1);

    // Full-buffer: first pass + output.
    jpeg_compress_struct c2 = c;
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c2));
    c2.fdct = &fdct;
    c2.entropy = &entropy;
    jinit_c_coef_controller(&c2, 1);
    auto* coef2 = reinterpret_cast<my_c_coef_controller*>(c2.coef);
    CHECK(coef2->whole_image[0] != nullptr);
    c2.coef->start_pass(&c2, JBUF_SAVE_AND_PASS);
    g_encode_calls = 0;
    CHECK(c2.coef->compress_data(&c2, in) == 1); // first+output
    CHECK(g_encode_calls == 2);
    // Output-only pass on a fresh controller state.
    coef2->iMCU_row_num = 0;
    c2.coef->start_pass(&c2, JBUF_CRANK_DEST);
    g_encode_calls = 0;
    g_encode_fail_once = 1;
    CHECK(c2.coef->compress_data(&c2, in) == 0); // suspension
    CHECK(c2.coef->compress_data(&c2, in) == 1);
    CHECK(g_encode_calls == 3);
    // Bad mode -> error 4.
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        c2.coef->start_pass(&c2, JBUF_SAVE_SOURCE);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 4);
    jpeg_std_error(&g_err);
}

int g_calls[16];
void Mark(int i) { g_calls[i]++; }
void MFrame(jpeg_compress_struct*) { Mark(0); }
void MScan(jpeg_compress_struct*) { Mark(1); }
void CCStart(jpeg_compress_struct*) { Mark(2); }
void DSStart(jpeg_compress_struct*) { Mark(3); }
void PrepStart(jpeg_compress_struct*, boolean) { Mark(4); }
void FdctStart(jpeg_compress_struct*) { Mark(5); }
void EntStart(jpeg_compress_struct*, boolean) { Mark(6); }
void EntFinish(jpeg_compress_struct*) { Mark(7); }
void CoefStart(jpeg_compress_struct*, J_BUF_MODE) { Mark(8); }
void MainStart(jpeg_compress_struct*, J_BUF_MODE) { Mark(9); }

void TestMaster() {
    jpeg_compress_struct c{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c));
    jpeg_component_info comps[3]{};
    for (int i = 0; i < 3; ++i) {
        comps[i].h_samp_factor = i == 0 ? 2 : 1;
        comps[i].v_samp_factor = i == 0 ? 2 : 1;
    }
    c.comp_info = comps;
    c.num_components = 3;
    c.input_components = 3;
    c.image_width = 17;
    c.image_height = 9;
    c.data_precision = 8;
    jpeg_marker_writer marker{};
    marker.write_frame_header = MFrame;
    marker.write_scan_header = MScan;
    c.marker = &marker;
    jpeg_color_converter cconvert{};
    cconvert.start_pass = CCStart;
    c.cconvert = &cconvert;
    jpeg_downsampler downsample{};
    downsample.start_pass = DSStart;
    c.downsample = &downsample;
    jpeg_c_prep_controller prep{};
    prep.start_pass = PrepStart;
    c.prep = &prep;
    jpeg_forward_dct fdct{};
    fdct.start_pass = FdctStart;
    c.fdct = &fdct;
    jpeg_entropy_encoder entropy{};
    entropy.start_pass = EntStart;
    entropy.finish_pass = EntFinish;
    c.entropy = &entropy;
    jpeg_c_coef_controller coef{};
    coef.start_pass = CoefStart;
    c.coef = &coef;
    jpeg_c_main_controller mainctl{};
    mainctl.start_pass = MainStart;
    c.main = &mainctl;
    jpeg_progress_mgr progress{};
    c.progress = &progress;
    std::memset(g_calls, 0, sizeof(g_calls));

    jinit_c_master_control(&c, 0);
    auto* master = reinterpret_cast<my_master_control*>(c.master);
    CHECK(c.max_h_samp_factor == 2 && c.max_v_samp_factor == 2);
    CHECK(comps[0].width_in_blocks == 3); // ceil(2*17/16)
    CHECK(comps[1].width_in_blocks == 2); // ceil(17/16)
    CHECK(c.total_iMCU_rows == 1);
    CHECK(master->pass_type == 0 && master->total_passes == 1);
    c.master->prepare_for_pass(&c);
    CHECK(c.comps_in_scan == 3 && c.Ss == 0 && c.Se == 63);
    CHECK(c.MCUs_per_row == 2); // ceil(17/16)
    CHECK(c.blocks_in_MCU == 6);
    CHECK(master->call_pass_startup == 1);
    CHECK(master->is_last_pass == 1);
    CHECK(progress.total_passes == 1);
    CHECK(g_calls[2] == 1 && g_calls[3] == 1 && g_calls[4] == 1 &&
          g_calls[5] == 1 && g_calls[6] == 1 && g_calls[8] == 1 &&
          g_calls[9] == 1);
    c.master->pass_startup(&c);
    CHECK(master->call_pass_startup == 0);
    CHECK(g_calls[0] == 1 && g_calls[1] == 1);
    c.master->finish_pass(&c);
    CHECK(g_calls[7] == 1);
    CHECK(master->pass_type == 2 && master->pass_number == 1 &&
          master->scan_number == 1);
    // Output pass (scan_number != 0 -> scan header).
    c.master->prepare_for_pass(&c);
    CHECK(g_calls[1] == 2);
    // restart_in_rows -> restart_interval via per_scan_setup.
    c.restart_in_rows = 2;
    c.optimize_coding = 0;
    master->pass_type = 2;
    c.master->prepare_for_pass(&c);
    CHECK(c.restart_interval == 4); // MCUs_per_row(2) * 2
    // Bad dimensions -> error 32.
    jpeg_compress_struct c2{};
    InitCommon(reinterpret_cast<jpeg_common_struct*>(&c2));
    c2.comp_info = comps;
    c2.num_components = 3;
    c2.input_components = 3;
    c2.image_width = 0;
    c2.image_height = 9;
    c2.data_precision = 8;
    g_err.error_exit = ThrowingErrorExit;
    bool threw = false;
    try {
        jinit_c_master_control(&c2, 0);
    } catch (ErrThrow&) {
        threw = true;
    }
    CHECK(threw && g_error_code == 32);
    jpeg_std_error(&g_err);
}
} // namespace

int main() {
    TestErrorAndMem();
    TestStdioSrc();
    TestDownsampler();
    TestColorDeconverter();
    TestHuff();
    TestCoef();
    TestMaster();
    if (g_failures == 0)
        std::printf("test_lib_l09_jpeg: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
