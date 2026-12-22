#define L09_JPEG_IMPLEMENTATION
#include "L09Jpeg.h"

#include <cstdlib>
#include <cstring>

// L09_jpeg reimplementation; see L09Jpeg.h for status/labels.
// Error exits use the original numeric msg_codes (TERAMATI);
// the message table itself is trimmed to {"No errors"}.

// ---- externals (other TUs, mangling TERAMATI) -----------------
long jdiv_round_up(long a, long b);   // 0x573FBC
long jround_up(long a, long b);       // 0x573FCC
void jcopy_sample_rows(JSAMPARRAY input_data, int source_row,
                       JSAMPARRAY output_data, int dest_row,
                       int num_rows, JDIMENSION num_cols); // 0x573FE0
void jzero_far(void* target, std::size_t bytestozero);     // 0x57404C
void jpeg_destroy(jpeg_common_struct* cinfo);              // 0x5691E0
boolean jpeg_resync_to_restart(jpeg_decompress_struct* cinfo,
                               int desired);               // 0x56E880
extern const int jpeg_natural_order[DCTSIZE2 + 16];        // 0x75AD40

namespace {
// ERREXIT / ERREXIT1 / ERREXIT2 / TRACEMS equivalents: the
// original stores msg_code (+parms) then calls err->error_exit
// (or emit_message for trace). It never returns in practice,
// but the code after it is kept, as in the original.
[[noreturn]] void ErrExit(j_common_ptr cinfo, int code) {
    cinfo->err->msg_code = code;
    (*cinfo->err->error_exit)(cinfo);
    std::abort(); // shortcut: error_exit is noreturn upstream
}
[[noreturn]] void ErrExit1(j_common_ptr cinfo, int code, int p1) {
    cinfo->err->msg_parm.i[0] = p1;
    ErrExit(cinfo, code);
}
[[noreturn]] void ErrExit2(j_common_ptr cinfo, int code, int p1,
                           int p2) {
    cinfo->err->msg_parm.i[0] = p1;
    cinfo->err->msg_parm.i[1] = p2;
    ErrExit(cinfo, code);
}
void TraceMs1(j_common_ptr cinfo, int level, int code, int p1) {
    if (cinfo->err->trace_level >= level) {
        cinfo->err->msg_parm.i[0] = p1;
        cinfo->err->msg_code = code;
        (*cinfo->err->emit_message)(cinfo, level);
    }
}
constexpr boolean TRUE = 1;
constexpr boolean FALSE = 0;
constexpr int JPOOL_PERMANENT = 0;
constexpr int JPOOL_IMAGE = 1;
} // namespace

// ================= JERROR.C ===================================
// Message table trimmed to a single entry (TERAMATI: table at
// 0x831210 has one relocation, to "No errors" at 0x75ACE8, and
// last_jpeg_message is set to 1 with table[1] == NULL).
static const char* const jpeg_std_message_table[] = {
    "No errors",
};

static void error_exit(jpeg_common_struct* cinfo) { // 0x571A88
    (*cinfo->err->output_message)(cinfo);
    jpeg_destroy(cinfo);
    std::exit(1);
}

static void emit_message(jpeg_common_struct* cinfo,
                         int msg_level) { // 0x571AB4
    jpeg_error_mgr* err = cinfo->err;
    if (msg_level < 0) {
        // Warning: print only first few, count all.
        if (err->num_warnings == 0 || err->trace_level >= 3)
            (*err->output_message)(cinfo);
        err->num_warnings++;
    } else {
        if (err->trace_level >= msg_level)
            (*err->output_message)(cinfo);
    }
}

static void output_message(jpeg_common_struct* cinfo) { // 0x571B18
    char buffer[200]; // JMSG_LENGTH_MAX (INFERENSI size)
    (*cinfo->err->format_message)(cinfo, buffer);
    std::fprintf(stderr, "%s\n", buffer);
}

static void format_message(jpeg_common_struct* cinfo,
                           char* buffer) { // 0x571B84
    jpeg_error_mgr* err = cinfo->err;
    int msg_code = err->msg_code;
    const char* msgtext = nullptr;
    if (msg_code > 0 && msg_code <= err->last_jpeg_message) {
        msgtext = err->jpeg_message_table[msg_code];
    } else if (err->addon_message_table != nullptr &&
               msg_code >= err->first_addon_message &&
               msg_code <= err->last_addon_message) {
        msgtext = err->addon_message_table[msg_code -
                                           err->first_addon_message];
    }
    if (msgtext == nullptr) {
        err->msg_parm.i[0] = msg_code;
        msgtext = err->jpeg_message_table[0];
    }
    // Original scans for "%s" to decide the sprintf form.
    bool is_string = false;
    for (const char* p = msgtext; *p; ++p) {
        if (*p == '%') {
            is_string = (p[1] == 's');
            break;
        }
    }
    if (is_string)
        std::sprintf(buffer, msgtext, err->msg_parm.s);
    else
        std::sprintf(buffer, msgtext, err->msg_parm.i[0],
                     err->msg_parm.i[1], err->msg_parm.i[2],
                     err->msg_parm.i[3], err->msg_parm.i[4],
                     err->msg_parm.i[5], err->msg_parm.i[6],
                     err->msg_parm.i[7]);
}

static void reset_error_mgr(jpeg_common_struct* cinfo) { // 0x571C54
    cinfo->err->num_warnings = 0;
    cinfo->err->msg_code = 0;
}

jpeg_error_mgr* jpeg_std_error(jpeg_error_mgr* err) { // 0x571A30
    err->error_exit = error_exit;
    err->emit_message = emit_message;
    err->output_message = output_message;
    err->format_message = format_message;
    err->reset_error_mgr = reset_error_mgr;
    err->trace_level = 0;
    err->num_warnings = 0;
    err->msg_code = 0;
    err->jpeg_message_table = jpeg_std_message_table;
    err->last_jpeg_message = 1; // quirk: table[1] is NULL/absent
    err->addon_message_table = nullptr;
    err->first_addon_message = 0;
    err->last_addon_message = 0;
    return err;
}

// ================= JMEMNOBS.C =================================
// No-backing-store memory system: plain malloc/free (TERAMATI
// tail branches to PLT malloc/free).
void* jpeg_get_small(jpeg_common_struct*, std::size_t sizeofobject) {
    return std::malloc(sizeofobject); // 0x57376C
}
void jpeg_free_small(jpeg_common_struct*, void* object,
                     std::size_t) { // 0x573774
    std::free(object);
}
void* jpeg_get_large(jpeg_common_struct*, std::size_t sizeofobject) {
    return std::malloc(sizeofobject); // 0x57377C
}
void jpeg_free_large(jpeg_common_struct*, void* object,
                     std::size_t) { // 0x573784
    std::free(object);
}
long jpeg_mem_available(jpeg_common_struct*, long,
                        long max_bytes_needed, long) { // 0x57378C
    return max_bytes_needed;
}
void jpeg_open_backing_store(jpeg_common_struct* cinfo,
                             backing_store_struct*,
                             long) { // 0x573794
    ErrExit(cinfo, 49); // JERR_NO_BACKING_STORE (0x31 TERAMATI)
}
long jpeg_mem_init(jpeg_common_struct*) { // 0x5737AC
    return 0; // max_memory_to_use: 0 = unlimited
}
void jpeg_mem_term(jpeg_common_struct*) { // 0x5737B4
}

// ================= JDATASRC.C =================================
namespace {
constexpr std::size_t INPUT_BUF_SIZE = 4096; // TERAMATI
} // namespace

static void init_source(jpeg_decompress_struct* cinfo) { // 0x56BCF4
    auto* src = reinterpret_cast<my_src_mgr*>(cinfo->src);
    src->start_of_file = TRUE;
}

static boolean fill_input_buffer(jpeg_decompress_struct* cinfo) {
    // 0x56BD04
    auto* src = reinterpret_cast<my_src_mgr*>(cinfo->src);
    std::size_t nbytes = std::fread(
        src->buffer, 1, INPUT_BUF_SIZE,
        reinterpret_cast<std::FILE*>(src->infile));
    if (nbytes == 0) {
        if (src->start_of_file)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 42); // JERR_INPUT_EMPTY (0x2a)
        TraceMs1(reinterpret_cast<j_common_ptr>(cinfo), -1, 120, 0);
        // Insert a fake EOI marker.
        src->buffer[0] = static_cast<JSAMPLE>(0xFF);
        src->buffer[1] = static_cast<JSAMPLE>(0xD9); // JPEG_EOI
        nbytes = 2;
    }
    src->pub.next_input_byte = src->buffer;
    src->pub.bytes_in_buffer = nbytes;
    src->start_of_file = FALSE;
    return TRUE;
}

static void skip_input_data(jpeg_decompress_struct* cinfo,
                            long num_bytes) { // 0x56BDAC
    auto* src = reinterpret_cast<my_src_mgr*>(cinfo->src);
    if (num_bytes <= 0)
        return;
    while (num_bytes > static_cast<long>(src->pub.bytes_in_buffer)) {
        num_bytes -= static_cast<long>(src->pub.bytes_in_buffer);
        // fill_input_buffer inlined in the original (TERAMATI);
        // calling it here is behaviour-identical.
        fill_input_buffer(cinfo);
    }
    src->pub.next_input_byte += static_cast<std::size_t>(num_bytes);
    src->pub.bytes_in_buffer -= static_cast<std::size_t>(num_bytes);
}

static void term_source(jpeg_decompress_struct*) { // 0x56BEA8
}

void jpeg_stdio_src(jpeg_decompress_struct* cinfo,
                    __sFILE* infile) { // 0x56BC4C
    my_src_mgr* src;
    if (cinfo->src == nullptr) {
        src = static_cast<my_src_mgr*>((*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_PERMANENT,
            sizeof(my_src_mgr)));
        cinfo->src = &src->pub;
        src->buffer = static_cast<JSAMPROW>((*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_PERMANENT,
            INPUT_BUF_SIZE * sizeof(JSAMPLE)));
    }
    src = reinterpret_cast<my_src_mgr*>(cinfo->src);
    src->pub.init_source = init_source;
    src->pub.fill_input_buffer = fill_input_buffer;
    src->pub.skip_input_data = skip_input_data;
    src->pub.resync_to_restart = jpeg_resync_to_restart;
    src->pub.term_source = term_source;
    src->infile = infile;
    src->pub.bytes_in_buffer = 0;
    src->pub.next_input_byte = nullptr;
}

// ================= JCSAMPLE.C =================================
void start_pass_downsample(jpeg_compress_struct*) { // 0x56A3C8
}

void sep_downsample(jpeg_compress_struct* cinfo,
                           JSAMPIMAGE input_data, JDIMENSION in_row,
                           JSAMPIMAGE output_data,
                           JDIMENSION out_row) { // 0x56A3CC
    auto* downsample =
        reinterpret_cast<my_downsampler*>(cinfo->downsample);
    for (int ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        // TERAMATI disasm 0x56A3CC (triase host-suite): method
        // dipanggil SEKALI per komponen; x2=input[ci]+in_row,
        // x3=output[ci]+out_row*v_samp_factor. Loop DCTSIZE
        // r19 menyimpang (kompensasi prep controller yg salah,
        // lihat L10 pre_process_data) dan SEGV di test unit
        // yg menyediakan max_v baris sesuai kontrak asli.
        (*downsample->methods[ci])(
            cinfo, comp, input_data[ci] + in_row,
            output_data[ci] + out_row * comp->v_samp_factor);
    }
}

// TERAMATI disasm 0x56A46C..0x56A938 (triase r6): fork ini
// meng-expand tepi kanan (memset sampel terakhir) dan menulis
// width_in_blocks*8 kolom, BUKAN downsampled_width; baris keluar
// = comp->v_samp_factor.  Bias pembulatan h2v1 bergantian 0,1
// dan h2v2 bergantian 1,2 per kolom (dither).
namespace {
void expand_right_edge(JSAMPARRAY rows, int num_rows,
                       JDIMENSION image_width, int target_width) {
    if (num_rows < 1) return;
    if (target_width - (int)image_width < 1) return;
    for (int i = 0; i < num_rows; ++i)
        std::memset(rows[i] + image_width, rows[i][image_width - 1],
                    (std::size_t)(target_width - (int)image_width));
}
} // namespace

void fullsize_downsample(jpeg_compress_struct* cinfo,
                                jpeg_component_info* comp,
                                JSAMPARRAY input_data,
                                JSAMPARRAY output_data) { // 0x56A46C
    jcopy_sample_rows(input_data, 0, output_data, 0,
                      cinfo->max_v_samp_factor, cinfo->image_width);
    expand_right_edge(output_data, cinfo->max_v_samp_factor,
                      cinfo->image_width,
                      (int)comp->width_in_blocks * 8);
}

void h2v1_downsample(jpeg_compress_struct* cinfo,
                            jpeg_component_info* comp,
                            JSAMPARRAY input_data,
                            JSAMPARRAY output_data) { // 0x56A51C
    expand_right_edge(input_data, cinfo->max_v_samp_factor,
                      cinfo->image_width,
                      (int)comp->width_in_blocks * 16);
    int cols = (int)comp->width_in_blocks * 8;
    for (int outrow = 0; outrow < comp->v_samp_factor; ++outrow) {
        JSAMPROW inptr = input_data[outrow];
        JSAMPROW outptr = output_data[outrow];
        int bias = 0;
        for (int col = 0; col < cols; ++col) {
            *outptr++ = static_cast<JSAMPLE>(
                (bias + inptr[0] + inptr[1]) >> 1);
            inptr += 2;
            bias ^= 1;
        }
    }
}

void h2v2_downsample(jpeg_compress_struct* cinfo,
                            jpeg_component_info* comp,
                            JSAMPARRAY input_data,
                            JSAMPARRAY output_data) { // 0x56A624
    expand_right_edge(input_data, cinfo->max_v_samp_factor,
                      cinfo->image_width,
                      (int)comp->width_in_blocks * 16);
    int cols = (int)comp->width_in_blocks * 8;
    for (int outrow = 0; outrow < comp->v_samp_factor; ++outrow) {
        JSAMPROW inptr0 = input_data[outrow * 2];
        JSAMPROW inptr1 = input_data[outrow * 2 + 1];
        JSAMPROW outptr = output_data[outrow];
        int bias = 1;
        for (int col = 0; col < cols; ++col) {
            *outptr++ = static_cast<JSAMPLE>(
                (bias + inptr0[0] + inptr0[1] + inptr1[0] +
                 inptr1[1]) >>
                2);
            inptr0 += 2;
            inptr1 += 2;
            bias ^= 3;
        }
    }
}

void int_downsample(jpeg_compress_struct* cinfo,
                           jpeg_component_info* comp,
                           JSAMPARRAY input_data,
                           JSAMPARRAY output_data) { // 0x56A74C
    int h_expand = comp->h_samp_factor
                       ? cinfo->max_h_samp_factor / comp->h_samp_factor
                       : 0;
    int v_expand = comp->v_samp_factor
                       ? cinfo->max_v_samp_factor / comp->v_samp_factor
                       : 0;
    expand_right_edge(input_data, cinfo->max_v_samp_factor,
                      cinfo->image_width,
                      h_expand * (int)comp->width_in_blocks * 8);
    int cols = (int)comp->width_in_blocks * 8;
    for (int outrow = 0; outrow < comp->v_samp_factor; ++outrow) {
        JSAMPROW outptr = output_data[outrow];
        for (int col = 0; col < cols; ++col) {
            int thiscolsum = 0;
            for (int v = 0; v < v_expand; ++v) {
                JSAMPROW inptr =
                    input_data[outrow * v_expand + v] + col * h_expand;
                for (int h = 0; h < h_expand; ++h)
                    thiscolsum += *inptr++;
            }
            int prod = h_expand * v_expand;
            *outptr++ = static_cast<JSAMPLE>(
                prod ? (thiscolsum + prod / 2) / prod : 0);
        }
    }
}

void jinit_downsampler(jpeg_compress_struct* cinfo) { // 0x56A234
    auto* downsample = static_cast<my_downsampler*>(
        (*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(my_downsampler)));
    cinfo->downsample = &downsample->pub;
    downsample->pub.start_pass = start_pass_downsample;
    downsample->pub.downsample = sep_downsample;
    downsample->need_expand = FALSE;
    if (cinfo->CCIR601_sampling)
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 25);
    for (int ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        if (comp->h_samp_factor == cinfo->max_h_samp_factor &&
            comp->v_samp_factor == cinfo->max_v_samp_factor) {
            downsample->methods[ci] = fullsize_downsample;
        } else if (comp->h_samp_factor * 2 ==
                       cinfo->max_h_samp_factor &&
                   comp->v_samp_factor == cinfo->max_v_samp_factor) {
            downsample->methods[ci] = h2v1_downsample;
        } else if (comp->h_samp_factor * 2 ==
                       cinfo->max_h_samp_factor &&
                   comp->v_samp_factor * 2 ==
                       cinfo->max_v_samp_factor) {
            downsample->methods[ci] = h2v2_downsample;
        } else if ((cinfo->max_h_samp_factor % comp->h_samp_factor) ==
                       0 &&
                   (cinfo->max_v_samp_factor % comp->v_samp_factor) ==
                       0) {
            downsample->methods[ci] = int_downsample;
        } else {
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 38);
        }
    }
}

// ================= JDCOLOR.C ==================================
// Fork quirk (TERAMATI): RGB output is 4 bytes/pixel (the 4th
// byte is left untouched) and out_color_components == 4.
void start_pass_dcolor(jpeg_decompress_struct*) { // 0x56C6C4
}

void grayscale_convert(jpeg_decompress_struct* cinfo,
                              JSAMPIMAGE input_buf, JDIMENSION input_row,
                              JSAMPARRAY output_buf,
                              int num_rows) { // 0x56C6C8
    jcopy_sample_rows(input_buf[0], static_cast<int>(input_row),
                      output_buf, 0, num_rows, cinfo->output_width);
}

void ycc_rgb_convert(jpeg_decompress_struct* cinfo,
                            JSAMPIMAGE input_buf, JDIMENSION input_row,
                            JSAMPARRAY output_buf,
                            int num_rows) { // 0x56C6E4
    auto* cconvert =
        reinterpret_cast<my_color_deconverter*>(cinfo->cconvert);
    const JSAMPLE* range_limit = cinfo->sample_range_limit;
    const int* Cr_r_tab = cconvert->Cr_r_tab;
    const int* Cb_b_tab = cconvert->Cb_b_tab;
    const int* Cr_g_tab = cconvert->Cr_g_tab;
    const int* Cb_g_tab = cconvert->Cb_g_tab;
    for (int row = 0; row < num_rows; ++row) {
        JSAMPROW in_y = input_buf[0][input_row + row];
        JSAMPROW in_cb = input_buf[1][input_row + row];
        JSAMPROW in_cr = input_buf[2][input_row + row];
        JSAMPROW outptr = output_buf[row];
        for (JDIMENSION col = 0; col < cinfo->output_width; ++col) {
            int y = in_y[col];
            int cb = in_cb[col];
            int cr = in_cr[col];
            outptr[0] = range_limit[y + Cr_r_tab[cr]];
            outptr[1] = range_limit[y + ((Cb_g_tab[cb] + Cr_g_tab[cr]) >>
                                         16)];
            outptr[2] = range_limit[y + Cb_b_tab[cb]];
            outptr += 4; // quirk: RGBA stride, alpha untouched
        }
    }
}

void gray_rgb_convert(jpeg_decompress_struct* cinfo,
                             JSAMPIMAGE input_buf, JDIMENSION input_row,
                             JSAMPARRAY output_buf,
                             int num_rows) { // 0x56C7B0
    for (int row = 0; row < num_rows; ++row) {
        JSAMPROW inptr = input_buf[0][input_row + row];
        JSAMPROW outptr = output_buf[row];
        for (JDIMENSION col = 0; col < cinfo->output_width; ++col) {
            JSAMPLE gray = inptr[col];
            outptr[0] = gray;
            outptr[1] = gray;
            outptr[2] = gray;
            outptr += 4; // quirk: RGBA stride
        }
    }
}

void null_convert(jpeg_decompress_struct* cinfo,
                         JSAMPIMAGE input_buf, JDIMENSION input_row,
                         JSAMPARRAY output_buf,
                         int num_rows) { // 0x56C814
    int num_components = cinfo->num_components;
    for (int row = 0; row < num_rows; ++row) {
        for (int ci = 0; ci < num_components; ++ci) {
            JSAMPROW inptr = input_buf[ci][input_row + row];
            JSAMPROW outptr = output_buf[row] + ci;
            for (JDIMENSION col = 0; col < cinfo->output_width;
                 ++col) {
                *outptr = inptr[col];
                outptr += num_components;
            }
        }
    }
}

void ycck_cmyk_convert(jpeg_decompress_struct* cinfo,
                              JSAMPIMAGE input_buf, JDIMENSION input_row,
                              JSAMPARRAY output_buf,
                              int num_rows) { // 0x56C888
    auto* cconvert =
        reinterpret_cast<my_color_deconverter*>(cinfo->cconvert);
    const JSAMPLE* range_limit = cinfo->sample_range_limit;
    const int* Cr_r_tab = cconvert->Cr_r_tab;
    const int* Cb_b_tab = cconvert->Cb_b_tab;
    const int* Cr_g_tab = cconvert->Cr_g_tab;
    const int* Cb_g_tab = cconvert->Cb_g_tab;
    for (int row = 0; row < num_rows; ++row) {
        JSAMPROW in_y = input_buf[0][input_row + row];
        JSAMPROW in_cb = input_buf[1][input_row + row];
        JSAMPROW in_cr = input_buf[2][input_row + row];
        JSAMPROW in_k = input_buf[3][input_row + row];
        JSAMPROW outptr = output_buf[row];
        for (JDIMENSION col = 0; col < cinfo->output_width; ++col) {
            int y = 255 - in_y[col];
            int cb = in_cb[col];
            int cr = in_cr[col];
            outptr[0] = range_limit[y - Cr_r_tab[cr]];
            outptr[1] = range_limit[y - ((Cb_g_tab[cb] + Cr_g_tab[cr]) >>
                                         16)];
            outptr[2] = range_limit[y - Cb_b_tab[cb]];
            outptr[3] = in_k[col];
            outptr += 4;
        }
    }
}

namespace {
// Fixed-point YCC->RGB tables, SCALEBITS 16 (constants TERAMATI:
// steps 0x166e9, 0x1c5a2, -0xb6d2, -0x581a; Cr_r/Cb_b stored
// pre-shifted, Cr_g/Cb_g stored full fixed-point).
void BuildYccRgbTables(jpeg_decompress_struct* cinfo,
                       my_color_deconverter* cconvert) {
    cconvert->Cr_r_tab = static_cast<int*>((*cinfo->mem->alloc_small)(
        reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
        256 * sizeof(int)));
    cconvert->Cb_b_tab = static_cast<int*>((*cinfo->mem->alloc_small)(
        reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
        256 * sizeof(int)));
    cconvert->Cr_g_tab = static_cast<int*>((*cinfo->mem->alloc_small)(
        reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
        256 * sizeof(int)));
    cconvert->Cb_g_tab = static_cast<int*>((*cinfo->mem->alloc_small)(
        reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
        256 * sizeof(int)));
    for (int i = 0, x = -128; i < 256; ++i, ++x) {
        cconvert->Cr_r_tab[i] = (91881 * x) >> 16;   // FIX(1.40200)
        cconvert->Cb_b_tab[i] = (116130 * x) >> 16;  // FIX(1.77200)
        cconvert->Cr_g_tab[i] = -46802 * x;          // -FIX(0.71414)
        cconvert->Cb_g_tab[i] = -22554 * x + 32768;  // -FIX(0.34414)+ONE_HALF
    }
}
} // namespace

void jinit_color_deconverter(jpeg_decompress_struct* cinfo) {
    // 0x56C2E0
    auto* cconvert = static_cast<my_color_deconverter*>(
        (*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(my_color_deconverter)));
    cinfo->cconvert = &cconvert->pub;
    cconvert->pub.start_pass = start_pass_dcolor;
    // Verify num_components matches jpeg_color_space.
    switch (cinfo->jpeg_color_space) {
    case JCS_GRAYSCALE:
        if (cinfo->num_components != 1)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 10);
        break;
    case JCS_RGB:
    case JCS_YCbCr:
        if (cinfo->num_components != 3)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 10);
        break;
    case JCS_CMYK:
    case JCS_YCCK:
        if (cinfo->num_components != 4)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 10);
        break;
    default:
        if (cinfo->num_components < 1)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 10);
        break;
    }
    switch (cinfo->out_color_space) {
    case JCS_GRAYSCALE:
        cinfo->out_color_components = 1;
        if (cinfo->jpeg_color_space == JCS_YCbCr ||
            cinfo->jpeg_color_space == JCS_GRAYSCALE) {
            cconvert->pub.color_convert = grayscale_convert;
            for (int ci = 1; ci < cinfo->num_components; ++ci)
                cinfo->comp_info[ci].component_needed = FALSE;
        } else {
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 27);
        }
        break;
    case JCS_RGB:
        cinfo->out_color_components = 4; // quirk (RGBA)
        if (cinfo->jpeg_color_space == JCS_YCbCr) {
            cconvert->pub.color_convert = ycc_rgb_convert;
            BuildYccRgbTables(cinfo, cconvert);
        } else if (cinfo->jpeg_color_space == JCS_GRAYSCALE) {
            cconvert->pub.color_convert = gray_rgb_convert;
        } else {
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 27);
        }
        break;
    case JCS_CMYK:
        cinfo->out_color_components = 4;
        if (cinfo->jpeg_color_space == JCS_YCCK) {
            cconvert->pub.color_convert = ycck_cmyk_convert;
            BuildYccRgbTables(cinfo, cconvert);
        } else if (cinfo->jpeg_color_space == JCS_CMYK) {
            cconvert->pub.color_convert = null_convert;
        } else {
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 27);
        }
        break;
    default:
        if (cinfo->out_color_space == cinfo->jpeg_color_space) {
            cconvert->pub.color_convert = null_convert;
            cinfo->out_color_components = cinfo->num_components;
        } else {
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 27);
        }
        break;
    }
    if (cinfo->quantize_colors)
        cinfo->output_components = 1;
    else
        cinfo->output_components = cinfo->out_color_components;
}

// ================= JDHUFF.C ===================================
void jpeg_make_d_derived_tbl(jpeg_decompress_struct* cinfo,
                             boolean is_dc, int tblno,
                             d_derived_tbl** pdtbl) { // 0x56CC64
    JHUFF_TBL* htbl;
    if (static_cast<unsigned int>(tblno) >= NUM_HUFF_TBLS)
        ErrExit1(reinterpret_cast<j_common_ptr>(cinfo), 50, tblno);
    htbl = is_dc ? cinfo->dc_huff_tbl_ptrs[tblno]
                 : cinfo->ac_huff_tbl_ptrs[tblno];
    if (htbl == nullptr)
        ErrExit1(reinterpret_cast<j_common_ptr>(cinfo), 50, tblno);
    if (*pdtbl == nullptr)
        *pdtbl = static_cast<d_derived_tbl*>((*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(d_derived_tbl)));
    d_derived_tbl* dtbl = *pdtbl;
    dtbl->pub = htbl;

    // Figure C.1: make table of Huffman code lengths.
    uint8 huffsize[257];
    int p = 0;
    for (int l = 1; l <= 16; ++l) {
        int i = htbl->bits[l];
        if (p + i > 256)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 8);
        while (i--)
            huffsize[p++] = static_cast<uint8>(l);
    }
    huffsize[p] = 0;
    int lastp = p;

    // Figure C.2: generate the codes themselves.
    int huffcode[257];
    int code = 0;
    int si = huffsize[0];
    p = 0;
    while (huffsize[p]) {
        while (static_cast<int>(huffsize[p]) == si) {
            huffcode[p++] = code;
            code++;
        }
        if (code >= (1 << si))
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 8);
        code <<= 1;
        si++;
    }

    // Figure F.15: generate decoding tables.
    p = 0;
    for (int l = 1; l <= 16; ++l) {
        if (htbl->bits[l]) {
            dtbl->valoffset[l] = p - huffcode[p];
            p += htbl->bits[l];
            dtbl->maxcode[l] = huffcode[p - 1];
        } else {
            dtbl->maxcode[l] = -1;
        }
    }
    dtbl->valoffset[17] = 0;
    dtbl->maxcode[17] = 0xFFFFF;

    // Lookahead tables (HUFF_LOOKAHEAD == 8, TERAMATI).
    for (int i = 0; i < 256; ++i) {
        dtbl->look_nbits[i] = 0;
        dtbl->look_sym[i] = 0;
    }
    p = 0;
    for (int l = 1; l <= 8; ++l) {
        for (int i = 1; i <= htbl->bits[l]; ++i, ++p) {
            int lookbits = huffcode[p] << (8 - l);
            for (int ctr = 1 << (8 - l); ctr > 0; --ctr) {
                dtbl->look_nbits[lookbits] = l;
                dtbl->look_sym[lookbits] = htbl->huffval[p];
                lookbits++;
            }
        }
    }
    (void)lastp;
}

// Fill bit buffer; returns FALSE if suspension required.
// get_buffer/bits_left passed by value, stored back on success
// (signature TERAMATI).
boolean jpeg_fill_bit_buffer(bitread_working_state* state,
                             int get_buffer, int bits_left,
                             int nbits) { // 0x56CFAC
    jpeg_decompress_struct* cinfo = state->cinfo;
    const JSAMPLE* next_input_byte = state->next_input_byte;
    std::size_t bytes_in_buffer = state->bytes_in_buffer;
    auto* entropy =
        reinterpret_cast<my_huff_decoder*>(cinfo->entropy);

    if (cinfo->unread_marker != 0) {
        if (bits_left < nbits) {
            if (!entropy->insufficient_data) {
                TraceMs1(reinterpret_cast<j_common_ptr>(cinfo), -1,
                         117, 0);
                entropy->insufficient_data = TRUE;
            }
            // Pad with zero bits (get_buffer << (25 - bits_left)).
            get_buffer <<= (25 - bits_left);
            bits_left = 25;
        }
        state->next_input_byte = next_input_byte;
        state->bytes_in_buffer = bytes_in_buffer;
        state->get_buffer = get_buffer;
        state->bits_left = bits_left;
        return TRUE;
    }

    while (bits_left <= 24) {
        if (bytes_in_buffer == 0) {
            if (!(*cinfo->src->fill_input_buffer)(cinfo))
                return FALSE;
            next_input_byte = cinfo->src->next_input_byte;
            bytes_in_buffer = cinfo->src->bytes_in_buffer;
        }
        int c = *next_input_byte++;
        bytes_in_buffer--;
        if (c == 0xFF) {
            // Skip padding 0xFF bytes, then check for stuffed 0.
            do {
                if (bytes_in_buffer == 0) {
                    if (!(*cinfo->src->fill_input_buffer)(cinfo))
                        return FALSE;
                    next_input_byte = cinfo->src->next_input_byte;
                    bytes_in_buffer = cinfo->src->bytes_in_buffer;
                }
                c = *next_input_byte++;
                bytes_in_buffer--;
            } while (c == 0xFF);
            if (c == 0) {
                c = 0xFF; // stuffed zero: data byte 0xFF
            } else {
                // Found a marker: save it and pad as above.
                cinfo->unread_marker = c;
                if (bits_left < nbits) {
                    if (!entropy->insufficient_data) {
                        TraceMs1(reinterpret_cast<j_common_ptr>(cinfo),
                                 -1, 117, 0);
                        entropy->insufficient_data = TRUE;
                    }
                    get_buffer <<= (25 - bits_left);
                    bits_left = 25;
                }
                state->next_input_byte = next_input_byte;
                state->bytes_in_buffer = bytes_in_buffer;
                state->get_buffer = get_buffer;
                state->bits_left = bits_left;
                return TRUE;
            }
        }
        get_buffer = (get_buffer << 8) | c;
        bits_left += 8;
    }
    state->next_input_byte = next_input_byte;
    state->bytes_in_buffer = bytes_in_buffer;
    state->get_buffer = get_buffer;
    state->bits_left = bits_left;
    return TRUE;
}

int jpeg_huff_decode(bitread_working_state* state, int get_buffer,
                     int bits_left, d_derived_tbl* htbl,
                     int min_bits) { // 0x56D110
    if (bits_left < min_bits) {
        if (!jpeg_fill_bit_buffer(state, get_buffer, bits_left,
                                  min_bits))
            return -1;
        get_buffer = state->get_buffer;
        bits_left = state->bits_left;
    }
    int l = min_bits;
    bits_left -= l;
    int code = (get_buffer >> bits_left) & ((1 << l) - 1);
    while (code > htbl->maxcode[l]) {
        if (bits_left == 0) {
            if (!jpeg_fill_bit_buffer(state, get_buffer, bits_left,
                                      1))
                return -1;
            get_buffer = state->get_buffer;
            bits_left = state->bits_left;
        }
        bits_left--;
        code = (code << 1) | ((get_buffer >> bits_left) & 1);
        l++;
    }
    state->get_buffer = get_buffer;
    state->bits_left = bits_left;
    if (l > 16) {
        TraceMs1(reinterpret_cast<j_common_ptr>(state->cinfo), -1, 118,
                 0);
        return 0;
    }
    return htbl->pub->huffval[code + htbl->valoffset[l]];
}

static void start_pass_huff_decoder(jpeg_decompress_struct* cinfo) {
    // 0x56D298
    auto* entropy =
        reinterpret_cast<my_huff_decoder*>(cinfo->entropy);
    if (cinfo->Ss != 0 || cinfo->Se != DCTSIZE2 - 1 || cinfo->Ah != 0 ||
        cinfo->Al != 0)
        // Batch65 TERAMATI disasm 0x56d2d8: code 122 =
        // JWRN_NOT_SEQUENTIAL, emit_message(-1) lalu LANJUT
        // ke loop derived table, bukan error_exit.
        TraceMs1(reinterpret_cast<j_common_ptr>(cinfo), -1, 122, 0);
    for (int ci = 0; ci < cinfo->comps_in_scan; ++ci) {
        jpeg_component_info* comp = cinfo->cur_comp_info[ci];
        jpeg_make_d_derived_tbl(cinfo, TRUE, comp->dc_tbl_no,
                                &entropy->dc_derived_tbls[comp->dc_tbl_no]);
        jpeg_make_d_derived_tbl(cinfo, FALSE, comp->ac_tbl_no,
                                &entropy->ac_derived_tbls[comp->ac_tbl_no]);
        entropy->last_dc_val[ci] = 0;
    }
    for (int blkn = 0; blkn < cinfo->blocks_in_MCU; ++blkn) {
        jpeg_component_info* comp =
            cinfo->cur_comp_info[cinfo->MCU_membership[blkn]];
        entropy->dc_cur_tbls[blkn] =
            entropy->dc_derived_tbls[comp->dc_tbl_no];
        entropy->ac_cur_tbls[blkn] =
            entropy->ac_derived_tbls[comp->ac_tbl_no];
        if (comp->component_needed) {
            entropy->needed[blkn] = TRUE;
            entropy->corrected[blkn] =
                comp->DCT_scaled_size > 1 ? TRUE : FALSE;
        } else {
            entropy->needed[blkn] = FALSE;
            entropy->corrected[blkn] = FALSE;
        }
    }
    entropy->bit_buffer = 0;
    entropy->bits_left = 0;
    entropy->insufficient_data = FALSE;
    entropy->restarts_to_go = static_cast<int>(cinfo->restart_interval);
}

namespace {
// HUFF_DECODE + GET_BITS inlined in the original.
inline int HuffDecode(bitread_working_state* state, int& get_buffer,
                      int& bits_left, d_derived_tbl* htbl) {
    if (bits_left < 8) {
        if (!jpeg_fill_bit_buffer(state, get_buffer, bits_left, 0))
            return -1;
        get_buffer = state->get_buffer;
        bits_left = state->bits_left;
        if (bits_left < 8) {
            int s = jpeg_huff_decode(state, get_buffer, bits_left,
                                     htbl, 1);
            get_buffer = state->get_buffer;
            bits_left = state->bits_left;
            return s;
        }
    }
    int look = (get_buffer >> (bits_left - 8)) & 0xFF;
    int nb = htbl->look_nbits[look];
    if (nb != 0) {
        bits_left -= nb;
        return htbl->look_sym[look];
    }
    int s = jpeg_huff_decode(state, get_buffer, bits_left, htbl, 9);
    get_buffer = state->get_buffer;
    bits_left = state->bits_left;
    return s;
}
inline int GetBits(bitread_working_state* state, int& get_buffer,
                   int& bits_left, int nbits) {
    if (bits_left < nbits) {
        if (!jpeg_fill_bit_buffer(state, get_buffer, bits_left, nbits))
            return -1;
        get_buffer = state->get_buffer;
        bits_left = state->bits_left;
    }
    bits_left -= nbits;
    return (get_buffer >> bits_left) & ((1 << nbits) - 1);
}
inline int HuffExtend(int x, int s) {
    // m1 = 1<<(s-1), m2 = (-1<<s)+1 (tables at 0x75A830 TERAMATI)
    return x >= (1 << (s - 1)) ? x : x + ((-1 << s) + 1);
}
} // namespace

static boolean decode_mcu(jpeg_decompress_struct* cinfo,
                          JBLOCKARRAY MCU_data) { // 0x56D418
    auto* entropy =
        reinterpret_cast<my_huff_decoder*>(cinfo->entropy);
    if (cinfo->restart_interval != 0) {
        if (entropy->restarts_to_go == 0) {
            // Discard fractional bits, process restart marker.
            cinfo->marker->discarded_bytes += entropy->bits_left / 8;
            entropy->bits_left = 0;
            if (!(*cinfo->marker->read_restart_marker)(cinfo))
                return FALSE;
            for (int ci = 0; ci < cinfo->comps_in_scan; ++ci)
                entropy->last_dc_val[ci] = 0;
            entropy->restarts_to_go =
                static_cast<int>(cinfo->restart_interval);
            if (cinfo->unread_marker == 0)
                entropy->insufficient_data = FALSE;
        }
    }
    if (entropy->insufficient_data) {
        entropy->restarts_to_go--;
        return TRUE; // MCU_data left as-is (zeroed by caller)
    }

    bitread_working_state state;
    state.next_input_byte = cinfo->src->next_input_byte;
    state.bytes_in_buffer = cinfo->src->bytes_in_buffer;
    state.cinfo = cinfo;
    int get_buffer = entropy->bit_buffer;
    int bits_left = entropy->bits_left;
    int last_dc_val[MAX_COMPS_IN_SCAN];
    for (int i = 0; i < MAX_COMPS_IN_SCAN; ++i)
        last_dc_val[i] = entropy->last_dc_val[i];

    for (int blkn = 0; blkn < cinfo->blocks_in_MCU; ++blkn) {
        JCOEF* block = MCU_data[blkn][0];
        d_derived_tbl* dctbl = entropy->dc_cur_tbls[blkn];
        d_derived_tbl* actbl = entropy->ac_cur_tbls[blkn];
        int ci = cinfo->MCU_membership[blkn];

        int s = HuffDecode(&state, get_buffer, bits_left, dctbl);
        if (s < 0)
            return FALSE;
        if (s != 0) {
            int r = GetBits(&state, get_buffer, bits_left, s);
            if (r < 0)
                return FALSE;
            s = HuffExtend(r, s);
        }
        last_dc_val[ci] += s;
        block[0] = static_cast<JCOEF>(last_dc_val[ci]);

        if (entropy->needed[blkn]) {
            if (entropy->corrected[blkn]) {
                int k = 1;
                while (k < DCTSIZE2) {
                    s = HuffDecode(&state, get_buffer, bits_left, actbl);
                    if (s < 0)
                        return FALSE;
                    int r = s >> 4;
                    s &= 15;
                    if (s != 0) {
                        k += r;
                        int v = GetBits(&state, get_buffer, bits_left, s);
                        if (v < 0)
                            return FALSE;
                        block[jpeg_natural_order[k]] =
                            static_cast<JCOEF>(HuffExtend(v, s));
                    } else {
                        if (r != 15)
                            break;
                        k += 16;
                    }
                    k++;
                }
            } else {
                int k = 1;
                while (k < DCTSIZE2) {
                    s = HuffDecode(&state, get_buffer, bits_left, actbl);
                    if (s < 0)
                        return FALSE;
                    int r = s >> 4;
                    s &= 15;
                    if (s != 0) {
                        k += r;
                        if (bits_left < s &&
                            !jpeg_fill_bit_buffer(&state, get_buffer,
                                                  bits_left, s))
                            return FALSE;
                        get_buffer = state.get_buffer;
                        bits_left = state.bits_left;
                        bits_left -= s; // discard coefficient bits
                    } else {
                        if (r != 15)
                            break;
                        k += 16;
                    }
                    k++;
                }
            }
        } else {
            int k = 1;
            while (k < DCTSIZE2) {
                s = HuffDecode(&state, get_buffer, bits_left, actbl);
                if (s < 0)
                    return FALSE;
                int r = s >> 4;
                s &= 15;
                if (s != 0) {
                    k += r;
                    if (bits_left < s &&
                        !jpeg_fill_bit_buffer(&state, get_buffer,
                                              bits_left, s))
                        return FALSE;
                    get_buffer = state.get_buffer;
                    bits_left = state.bits_left;
                    bits_left -= s;
                } else {
                    if (r != 15)
                        break;
                    k += 16;
                }
                k++;
            }
        }
    }

    cinfo->src->next_input_byte = state.next_input_byte;
    cinfo->src->bytes_in_buffer = state.bytes_in_buffer;
    entropy->bit_buffer = get_buffer;
    entropy->bits_left = bits_left;
    for (int i = 0; i < MAX_COMPS_IN_SCAN; ++i)
        entropy->last_dc_val[i] = last_dc_val[i];
    entropy->restarts_to_go--;
    return TRUE;
}

void jinit_huff_decoder(jpeg_decompress_struct* cinfo) { // 0x56D23C
    auto* entropy = static_cast<my_huff_decoder*>(
        (*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(my_huff_decoder)));
    cinfo->entropy = &entropy->pub;
    entropy->pub.start_pass = start_pass_huff_decoder;
    entropy->pub.decode_mcu = decode_mcu;
    for (int i = 0; i < NUM_HUFF_TBLS; ++i) {
        entropy->dc_derived_tbls[i] = nullptr;
        entropy->ac_derived_tbls[i] = nullptr;
    }
}

// ================= JCCOEFCT.C =================================
namespace {
// Dummy DCT block used for padding (upstream: static JBLOCK).
JBLOCK dummy_block; // zero-initialised
} // namespace

namespace {
// Recompute MCU_rows_per_iMCU_row for the next iMCU row and
// reset counters (tail of compress_data/compress_output,
// TERAMATI; also the start_pass_coef computation).
void NextIMcuRow(jpeg_compress_struct* cinfo,
                 my_c_coef_controller* coef) {
    if (cinfo->comps_in_scan > 1) {
        coef->MCU_rows_per_iMCU_row = 1;
    } else {
        jpeg_component_info* comp = cinfo->cur_comp_info[0];
        if (coef->iMCU_row_num < cinfo->total_iMCU_rows - 1)
            coef->MCU_rows_per_iMCU_row = comp->v_samp_factor;
        else
            coef->MCU_rows_per_iMCU_row = comp->last_row_height;
    }
    coef->mcu_ctr = 0;
    coef->MCU_vert_offset = 0;
}
} // namespace

static boolean compress_data(jpeg_compress_struct* cinfo,
                             JSAMPIMAGE input_buf) { // 0x563300
    auto* coef = reinterpret_cast<my_c_coef_controller*>(cinfo->coef);
    while (coef->MCU_vert_offset < coef->MCU_rows_per_iMCU_row) {
        for (JDIMENSION mcu_col = coef->mcu_ctr;
             mcu_col <= cinfo->MCUs_per_row - 1; ++mcu_col) {
            int blkn = 0;
            for (int ci = 0; ci < cinfo->comps_in_scan; ++ci) {
                jpeg_component_info* comp = cinfo->cur_comp_info[ci];
                int blksperrow = (mcu_col < cinfo->MCUs_per_row - 1)
                                     ? comp->MCU_width
                                     : comp->last_col_width;
                for (int yindex = 0; yindex < comp->MCU_height;
                     ++yindex) {
                    if (coef->iMCU_row_num < cinfo->total_iMCU_rows - 1 ||
                        coef->MCU_vert_offset + yindex <
                            comp->last_row_height) {
                        (*cinfo->fdct->forward_DCT)(
                            cinfo, comp, input_buf[comp->component_index],
                            coef->buffer[blkn],
                            static_cast<JDIMENSION>(coef->MCU_vert_offset *
                                                   DCTSIZE),
                            mcu_col * comp->MCU_sample_width,
                            static_cast<JDIMENSION>(blksperrow));
                        if (blksperrow < comp->MCU_width) {
                            // Pad right edge by duplicating last block.
                            jzero_far(coef->buffer[blkn + blksperrow],
                                      (comp->MCU_width - blksperrow) *
                                          sizeof(JBLOCK));
                            for (int xindex = blksperrow;
                                 xindex < comp->MCU_width; ++xindex)
                                coef->buffer[blkn + xindex][0][0] =
                                    coef->buffer[blkn + blksperrow - 1][0][0];
                        }
                    } else {
                        // Pad bottom edge with dummy blocks.
                        jzero_far(coef->buffer[blkn],
                                  comp->MCU_width * sizeof(JBLOCK));
                        for (int xindex = 0; xindex < comp->MCU_width;
                             ++xindex)
                            coef->buffer[blkn + xindex][0][0] = dummy_block[0];
                    }
                    blkn += comp->MCU_width;
                }
            }
            if (!(*cinfo->entropy->encode_mcu)(cinfo, coef->buffer)) {
                coef->mcu_ctr = mcu_col;
                return FALSE;
            }
        }
        coef->mcu_ctr = 0;
        coef->MCU_vert_offset++;
    }
    coef->iMCU_row_num++;
    NextIMcuRow(cinfo, coef);
    return TRUE;
}

static boolean compress_first_pass(jpeg_compress_struct* cinfo,
                                   JSAMPIMAGE input_buf) { // 0x5635F4
    auto* coef = reinterpret_cast<my_c_coef_controller*>(cinfo->coef);
    // Per-component whole-row FDCT (TERAMATI; differs from the
    // classic MCU-loop version), then tail into compress_output.
    for (int ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        JBLOCKARRAY buffer = (*cinfo->mem->access_virt_barray)(
            reinterpret_cast<j_common_ptr>(cinfo),
            coef->whole_image[ci],
            coef->iMCU_row_num * comp->v_samp_factor,
            static_cast<JDIMENSION>(comp->v_samp_factor), TRUE);
        int rows;
        if (coef->iMCU_row_num < cinfo->total_iMCU_rows - 1) {
            rows = comp->v_samp_factor;
        } else {
            rows = static_cast<int>(comp->height_in_blocks %
                                    comp->v_samp_factor);
            if (rows == 0)
                rows = comp->v_samp_factor;
        }
        int rem = static_cast<int>(comp->width_in_blocks %
                                   comp->h_samp_factor);
        int pad_cols = rem > 0 ? comp->h_samp_factor - rem : 0;
        for (int y = 0; y < rows; ++y) {
            (*cinfo->fdct->forward_DCT)(
                cinfo, comp, input_buf[ci], buffer[y],
                static_cast<JDIMENSION>(y * DCTSIZE), 0,
                comp->width_in_blocks);
            if (pad_cols > 0) {
                jzero_far(buffer[y] + comp->width_in_blocks,
                          pad_cols * sizeof(JBLOCK));
                JCOEF dc = buffer[y][comp->width_in_blocks - 1][0];
                for (int x = 0; x < pad_cols; ++x)
                    buffer[y][comp->width_in_blocks + x][0] = dc;
            }
        }
        if (coef->iMCU_row_num == cinfo->total_iMCU_rows - 1 &&
            rows < comp->v_samp_factor) {
            int total_cols =
                static_cast<int>(comp->width_in_blocks) + pad_cols;
            for (int y = rows; y < comp->v_samp_factor; ++y) {
                jzero_far(buffer[y], total_cols * sizeof(JBLOCK));
                for (int x = 0; x < total_cols; ++x) {
                    int src = ((x / comp->h_samp_factor) + 1) *
                                  comp->h_samp_factor -
                              1;
                    buffer[y][x][0] = buffer[rows - 1][src][0];
                }
            }
        }
    }
    return compress_output(cinfo, input_buf);
}

static boolean compress_output(jpeg_compress_struct* cinfo,
                               JSAMPIMAGE) { // 0x5638E0
    auto* coef = reinterpret_cast<my_c_coef_controller*>(cinfo->coef);
    // batch62 (lane A/B batch61 wave30 jccoefct scen2,
    // rowsPer=2): log orig 20 vs rev 24, selisih tepat
    // satu access_virt_barray (4 lane log); akses buffer
    // di-hoist keluar loop vert, pola varian trans L10.
    JBLOCKARRAY buffer[MAX_COMPS_IN_SCAN];
    for (int ci = 0; ci < cinfo->comps_in_scan; ++ci) {
        jpeg_component_info* comp = cinfo->cur_comp_info[ci];
        buffer[ci] = (*cinfo->mem->access_virt_barray)(
            reinterpret_cast<j_common_ptr>(cinfo),
            coef->whole_image[comp->component_index],
            coef->iMCU_row_num * comp->v_samp_factor,
            static_cast<JDIMENSION>(comp->v_samp_factor), FALSE);
    }
    while (coef->MCU_vert_offset < coef->MCU_rows_per_iMCU_row) {
        for (JDIMENSION mcu_col = coef->mcu_ctr;
             mcu_col <= cinfo->MCUs_per_row - 1; ++mcu_col) {
            int blkn = 0;
            for (int ci = 0; ci < cinfo->comps_in_scan; ++ci) {
                jpeg_component_info* comp = cinfo->cur_comp_info[ci];
                for (int yindex = 0; yindex < comp->MCU_height;
                     ++yindex) {
                    JBLOCKROW thisblockrow =
                        buffer[ci][coef->MCU_vert_offset + yindex];
                    for (int xindex = 0; xindex < comp->MCU_width;
                         ++xindex)
                        coef->buffer[blkn++] =
                            thisblockrow + mcu_col * comp->MCU_width +
                            xindex;
                }
            }
            if (!(*cinfo->entropy->encode_mcu)(cinfo, coef->buffer)) {
                coef->mcu_ctr = mcu_col;
                return FALSE;
            }
        }
        coef->mcu_ctr = 0;
        coef->MCU_vert_offset++;
    }
    coef->iMCU_row_num++;
    NextIMcuRow(cinfo, coef);
    return TRUE;
}

static void start_pass_coef(jpeg_compress_struct* cinfo,
                            J_BUF_MODE pass_mode) { // 0x5631E4
    auto* coef = reinterpret_cast<my_c_coef_controller*>(cinfo->coef);
    coef->iMCU_row_num = 0;
    if (cinfo->comps_in_scan > 1) {
        coef->MCU_rows_per_iMCU_row = 1;
    } else {
        jpeg_component_info* comp = cinfo->cur_comp_info[0];
        if (coef->iMCU_row_num < cinfo->total_iMCU_rows - 1)
            coef->MCU_rows_per_iMCU_row = comp->v_samp_factor;
        else
            coef->MCU_rows_per_iMCU_row = comp->last_row_height;
    }
    coef->mcu_ctr = 0;
    coef->MCU_vert_offset = 0;
    switch (pass_mode) {
    case JBUF_PASS_THRU:
        if (coef->whole_image[0] != nullptr)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 4);
        coef->pub.compress_data = compress_data;
        break;
    case JBUF_SAVE_AND_PASS:
        if (coef->whole_image[0] == nullptr)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 4);
        coef->pub.compress_data = compress_first_pass;
        break;
    case JBUF_CRANK_DEST:
        if (coef->whole_image[0] == nullptr)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 4);
        coef->pub.compress_data = compress_output;
        break;
    default:
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 4);
        break;
    }
}

void jinit_c_coef_controller(jpeg_compress_struct* cinfo,
                             boolean need_full_buffer) { // 0x5630A4
    auto* coef = static_cast<my_c_coef_controller*>(
        (*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(my_c_coef_controller)));
    cinfo->coef = &coef->pub;
    coef->pub.start_pass = start_pass_coef;
    if (need_full_buffer) {
        for (int ci = 0; ci < cinfo->num_components; ++ci) {
            jpeg_component_info* comp = &cinfo->comp_info[ci];
            coef->whole_image[ci] =
                (*cinfo->mem->request_virt_barray)(
                    reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
                    FALSE,
                    static_cast<JDIMENSION>(jround_up(
                        comp->width_in_blocks, comp->h_samp_factor)),
                    static_cast<JDIMENSION>(jround_up(
                        comp->height_in_blocks, comp->v_samp_factor)),
                    static_cast<JDIMENSION>(comp->v_samp_factor));
        }
    } else {
        // Batch65 TERAMATI disasm 0x563168: vtable mem+0x8 =
        // alloc_large (bukan alloc_small +0x0), ukuran
        // 10*sizeof(JBLOCK)=1280 -> malloc 1304 di orig.
        coef->buffer[0] = static_cast<JBLOCKROW>(
            (*cinfo->mem->alloc_large)(
                reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
                C_MAX_BLOCKS_IN_MCU * sizeof(JBLOCK)));
        for (int i = 1; i < C_MAX_BLOCKS_IN_MCU; ++i)
            coef->buffer[i] = coef->buffer[0] + i;
        coef->whole_image[0] = nullptr;
    }
}

// ================= JCMASTER.C =================================
namespace {
void SetupScan(jpeg_compress_struct* cinfo) {
    // Inline in prepare_for_pass (TERAMATI): single scan with
    // all components, Ss=0 Se=63 Ah=Al=0.
    if (cinfo->num_components > MAX_COMPS_IN_SCAN)
        ErrExit2(reinterpret_cast<j_common_ptr>(cinfo), 26,
                 cinfo->num_components, MAX_COMPS_IN_SCAN);
    cinfo->comps_in_scan = cinfo->num_components;
    for (int i = 0; i < cinfo->num_components; ++i)
        cinfo->cur_comp_info[i] = &cinfo->comp_info[i];
    cinfo->Ss = 0;
    cinfo->Se = DCTSIZE2 - 1;
    cinfo->Ah = 0;
    cinfo->Al = 0;
}
} // namespace

static void per_scan_setup(jpeg_compress_struct* cinfo) { // 0x568FC8
    if (cinfo->comps_in_scan == 1) {
        jpeg_component_info* comp = cinfo->cur_comp_info[0];
        cinfo->MCUs_per_row = comp->width_in_blocks;
        cinfo->MCU_rows_in_scan = comp->height_in_blocks;
        comp->MCU_width = 1;
        comp->MCU_height = 1;
        comp->MCU_blocks = 1;
        comp->MCU_sample_width = DCTSIZE;
        comp->last_col_width = 1;
        int rem = static_cast<int>(comp->height_in_blocks %
                                   comp->v_samp_factor);
        comp->last_row_height = rem == 0 ? comp->v_samp_factor : rem;
        cinfo->blocks_in_MCU = 1;
        cinfo->MCU_membership[0] = 0;
    } else {
        if (cinfo->comps_in_scan > MAX_COMPS_IN_SCAN)
            ErrExit2(reinterpret_cast<j_common_ptr>(cinfo), 26,
                     cinfo->comps_in_scan, MAX_COMPS_IN_SCAN);
        cinfo->MCUs_per_row = static_cast<JDIMENSION>(jdiv_round_up(
            cinfo->image_width,
            static_cast<long>(cinfo->max_h_samp_factor) * DCTSIZE));
        cinfo->MCU_rows_in_scan = static_cast<JDIMENSION>(jdiv_round_up(
            cinfo->image_height,
            static_cast<long>(cinfo->max_v_samp_factor) * DCTSIZE));
        cinfo->blocks_in_MCU = 0;
        for (int ci = 0; ci < cinfo->comps_in_scan; ++ci) {
            jpeg_component_info* comp = cinfo->cur_comp_info[ci];
            comp->MCU_width = comp->h_samp_factor;
            comp->MCU_height = comp->v_samp_factor;
            comp->MCU_blocks = comp->MCU_width * comp->MCU_height;
            comp->MCU_sample_width = comp->MCU_width * DCTSIZE;
            int rem = static_cast<int>(comp->width_in_blocks %
                                       comp->h_samp_factor);
            comp->last_col_width =
                rem == 0 ? comp->h_samp_factor : rem;
            rem = static_cast<int>(comp->height_in_blocks %
                                   comp->v_samp_factor);
            comp->last_row_height =
                rem == 0 ? comp->v_samp_factor : rem;
            if (cinfo->blocks_in_MCU + comp->MCU_blocks >
                C_MAX_BLOCKS_IN_MCU)
                ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 13);
            for (int i = 0; i < comp->MCU_blocks; ++i)
                cinfo->MCU_membership[cinfo->blocks_in_MCU++] = ci;
        }
    }
    if (cinfo->restart_in_rows > 0) {
        long interval = static_cast<long>(cinfo->MCUs_per_row) *
                        cinfo->restart_in_rows;
        if (interval > 65535L)
            interval = 65535L;
        cinfo->restart_interval = static_cast<unsigned int>(interval);
    }
}

static void prepare_for_pass(jpeg_compress_struct* cinfo) { // 0x568B68
    auto* master =
        reinterpret_cast<my_master_control*>(cinfo->master);
    switch (master->pass_type) {
    case 0: { // initial pass: crank through raw data
        SetupScan(cinfo);
        per_scan_setup(cinfo);
        if (!cinfo->raw_data_in) {
            (*cinfo->cconvert->start_pass)(cinfo);
            (*cinfo->downsample->start_pass)(cinfo);
            (*cinfo->prep->start_pass)(cinfo, FALSE);
        }
        (*cinfo->fdct->start_pass)(cinfo);
        (*cinfo->entropy->start_pass)(cinfo, cinfo->optimize_coding);
        (*cinfo->coef->start_pass)(
            cinfo, master->total_passes > 1 ? JBUF_SAVE_AND_PASS
                                            : JBUF_PASS_THRU);
        (*cinfo->main->start_pass)(cinfo, JBUF_PASS_THRU);
        master->call_pass_startup = cinfo->optimize_coding ? FALSE : TRUE;
        break;
    }
    case 1: { // Huffman optimization pass
        SetupScan(cinfo);
        per_scan_setup(cinfo);
        if (cinfo->Ss != 0 || cinfo->Ah != 0 || cinfo->arith_code) {
            (*cinfo->entropy->start_pass)(cinfo, TRUE);
            (*cinfo->coef->start_pass)(cinfo, JBUF_CRANK_DEST);
        } else {
            master->pass_type = 2;
            master->pass_number++;
            // fall through to output pass setup
            goto output_pass;
        }
        master->call_pass_startup = FALSE;
        break;
    }
    case 2: // output pass
    output_pass:
        if (!cinfo->optimize_coding) {
            SetupScan(cinfo);
            per_scan_setup(cinfo);
        }
        (*cinfo->entropy->start_pass)(cinfo, FALSE);
        (*cinfo->coef->start_pass)(cinfo, JBUF_CRANK_DEST);
        if (master->scan_number == 0)
            (*cinfo->marker->write_frame_header)(cinfo);
        else
            (*cinfo->marker->write_scan_header)(cinfo);
        master->call_pass_startup = FALSE;
        break;
    default:
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 48);
        break;
    }
    master->is_last_pass =
        master->pass_number == master->total_passes - 1 ? TRUE : FALSE;
    if (cinfo->progress != nullptr) {
        cinfo->progress->completed_passes = master->pass_number;
        cinfo->progress->total_passes = master->total_passes;
    }
}

static void pass_startup(jpeg_compress_struct* cinfo) { // 0x568F00
    auto* master =
        reinterpret_cast<my_master_control*>(cinfo->master);
    master->call_pass_startup = FALSE;
    (*cinfo->marker->write_frame_header)(cinfo);
    (*cinfo->marker->write_scan_header)(cinfo);
}

static void finish_pass_master(jpeg_compress_struct* cinfo) {
    // 0x568F3C
    auto* master =
        reinterpret_cast<my_master_control*>(cinfo->master);
    (*cinfo->entropy->finish_pass)(cinfo);
    switch (master->pass_type) {
    case 0:
        master->pass_type = 2;
        if (!cinfo->optimize_coding)
            master->scan_number++;
        break;
    case 1:
        master->pass_type = 2;
        break;
    case 2:
        if (cinfo->optimize_coding)
            master->pass_type = 1;
        master->scan_number++;
        break;
    default:
        break;
    }
    master->pass_number++;
}

void jinit_c_master_control(jpeg_compress_struct* cinfo,
                            boolean transcode_only) { // 0x5687CC
    auto* master = static_cast<my_master_control*>(
        (*cinfo->mem->alloc_small)(
            reinterpret_cast<j_common_ptr>(cinfo), JPOOL_IMAGE,
            sizeof(my_master_control)));
    cinfo->master = &master->pub;
    master->pub.prepare_for_pass = prepare_for_pass;
    master->pub.pass_startup = pass_startup;
    master->pub.finish_pass = finish_pass_master;
    master->is_last_pass = FALSE;

    // Sanity checks (msg_codes TERAMATI).
    if (cinfo->image_height <= 0 || cinfo->image_width <= 0 ||
        cinfo->input_components <= 0 || cinfo->num_components <= 0)
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 32);
    if (cinfo->image_height > 65500L)
        ErrExit1(reinterpret_cast<j_common_ptr>(cinfo), 41, 65500);
    if (cinfo->image_width > 65500L)
        ErrExit1(reinterpret_cast<j_common_ptr>(cinfo), 41, 65500);
    if (static_cast<long>(cinfo->input_components) *
            static_cast<long>(cinfo->image_width) >
        0xFFFFFFFFL)
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 70);
    if (cinfo->data_precision != 8)
        ErrExit1(reinterpret_cast<j_common_ptr>(cinfo), 15,
                 cinfo->data_precision);
    if (cinfo->num_components > MAX_COMPONENTS)
        ErrExit2(reinterpret_cast<j_common_ptr>(cinfo), 26,
                 cinfo->num_components, MAX_COMPONENTS);

    cinfo->max_h_samp_factor = 1;
    cinfo->max_v_samp_factor = 1;
    for (int ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        if (comp->h_samp_factor <= 0 ||
            comp->h_samp_factor > MAX_SAMP_FACTOR ||
            comp->v_samp_factor <= 0 ||
            comp->v_samp_factor > MAX_SAMP_FACTOR)
            ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 18);
        if (comp->h_samp_factor > cinfo->max_h_samp_factor)
            cinfo->max_h_samp_factor = comp->h_samp_factor;
        if (comp->v_samp_factor > cinfo->max_v_samp_factor)
            cinfo->max_v_samp_factor = comp->v_samp_factor;
    }
    for (int ci = 0; ci < cinfo->num_components; ++ci) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        comp->component_index = ci;
        comp->DCT_scaled_size = DCTSIZE;
        comp->width_in_blocks = static_cast<JDIMENSION>(jdiv_round_up(
            static_cast<long>(comp->h_samp_factor) * cinfo->image_width,
            static_cast<long>(cinfo->max_h_samp_factor) * DCTSIZE));
        comp->height_in_blocks = static_cast<JDIMENSION>(jdiv_round_up(
            static_cast<long>(comp->v_samp_factor) * cinfo->image_height,
            static_cast<long>(cinfo->max_v_samp_factor) * DCTSIZE));
        comp->downsampled_width = static_cast<JDIMENSION>(jdiv_round_up(
            static_cast<long>(comp->h_samp_factor) * cinfo->image_width,
            cinfo->max_h_samp_factor));
        comp->downsampled_height = static_cast<JDIMENSION>(jdiv_round_up(
            static_cast<long>(comp->v_samp_factor) * cinfo->image_height,
            cinfo->max_v_samp_factor));
        comp->component_needed = TRUE;
    }
    cinfo->total_iMCU_rows = static_cast<JDIMENSION>(jdiv_round_up(
        cinfo->image_height,
        static_cast<long>(cinfo->max_v_samp_factor) * DCTSIZE));

    if (cinfo->scan_info != nullptr) {
        // Progressive/scripted scans are not supported by this
        // fork (TERAMATI: unconditional error 48).
        ErrExit(reinterpret_cast<j_common_ptr>(cinfo), 48);
    }
    cinfo->progressive_mode = FALSE;
    cinfo->num_scans = 1;

    if (transcode_only) {
        master->pass_type = cinfo->optimize_coding ? 1 : 2;
    } else {
        master->pass_type = 0;
    }
    master->pass_number = 0;
    master->scan_number = 0;
    master->total_passes = cinfo->num_scans;
    if (cinfo->optimize_coding)
        master->total_passes *= 2;
}
