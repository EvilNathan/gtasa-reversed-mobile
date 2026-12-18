#include "L08Jpeg.h"

#include <cstring>

// L08_jpeg reimplementation; see L08Jpeg.h for status/labels/quirks.
// Error exits follow the original ERREXIT pattern: set
// err->msg_code (+msg_parm.i[]) then call err->error_exit, which is
// assumed not to return (if it does, execution continues as in the
// original).

// ---- externals (other TUs, mangling/addresses TERAMATI) ----------
void jpeg_destroy(jpeg_common_struct* cinfo);        // 0x5691E0
void jpeg_abort(jpeg_common_struct* cinfo);          // 0x56918C
void jinit_memory_mgr(jpeg_common_struct* cinfo);    // 0x572180
void jinit_marker_writer(jpeg_compress_struct* cinfo);   // 0x566128
void jinit_marker_reader(jpeg_decompress_struct* cinfo); // 0x56EB0C
void jinit_input_controller(jpeg_decompress_struct* cinfo); // 0x56D868
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct* cinfo); // 0x569218
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct* cinfo);   // 0x569240
void jcopy_sample_rows(JSAMPARRAY input_array, int source_row,
                       JSAMPARRAY output_array, int dest_row,
                       int num_rows, JDIMENSION num_cols);    // 0x573FE0
long jround_up(long a, long b);                              // 0x573FCC
extern "C" const int jpeg_natural_order[64];                 // 0x75AD40

namespace {
// State codes (TERAMATI immediates).
constexpr int CSTATE_START = 100;
constexpr int CSTATE_SCANNING = 101;
constexpr int CSTATE_RAW_OK = 102;
constexpr int CSTATE_WRCOEFS = 103;
constexpr int DSTATE_START = 200;
constexpr int DSTATE_INHEADER = 201;
constexpr int DSTATE_READY = 202;
constexpr int DSTATE_BUFPOST = 210;  // state 209 errors in consume
// jpeg_consume_input return codes.
constexpr int JPEG_SUSPENDED = 0;
constexpr int JPEG_HEADER_OK = 1;
constexpr int JPEG_HEADER_TABLES_ONLY = 2;

template <typename T>
void Errexit(T* cinfo, int code) {
    cinfo->err->msg_code = code;
    cinfo->err->error_exit(reinterpret_cast<j_common_ptr>(cinfo));
}
template <typename T>
void Errexit1(T* cinfo, int code, int p1) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p1;
    cinfo->err->error_exit(reinterpret_cast<j_common_ptr>(cinfo));
}
template <typename T>
void Errexit2(T* cinfo, int code, int p1, int p2) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p1;
    cinfo->err->msg_parm.i[1] = p2;
    cinfo->err->error_exit(reinterpret_cast<j_common_ptr>(cinfo));
}
// JERR_BAD_STATE (20) with the state as parm.
template <typename T>
void BadState(T* cinfo) {
    Errexit1(cinfo, 20, cinfo->global_state);
}
}  // namespace

// ================= Jcapimin.c =====================================
void jpeg_CreateCompress(jpeg_compress_struct* cinfo, int version,
                         unsigned long structsize) {  // 0x5628DC
    cinfo->mem = nullptr;
    if (version != 62)
        Errexit2(cinfo, 12, 62, version);  // JERR_BAD_LIB_VERSION
    if (structsize != sizeof(jpeg_compress_struct))
        Errexit2(cinfo, 21, (int)sizeof(jpeg_compress_struct),
                 (int)structsize);  // JERR_BAD_STRUCT_SIZE
    jpeg_error_mgr* err = cinfo->err;
    void* client_data = cinfo->client_data;
    std::memset((char*)cinfo + 8, 0, sizeof(*cinfo) - 8);
    cinfo->err = err;
    cinfo->client_data = client_data;
    cinfo->is_decompressor = 0;
    jinit_memory_mgr(reinterpret_cast<j_common_ptr>(cinfo));
    // comp_info .. ac_huff_tbl_ptrs (0x58..0xC0) zeroed again.
    std::memset(&cinfo->comp_info, 0, 0x68);
    cinfo->progress = nullptr;
    cinfo->dest = nullptr;
    cinfo->script_space = nullptr;
    cinfo->input_gamma = 1.0;
    cinfo->global_state = CSTATE_START;
}

void jpeg_destroy_compress(jpeg_compress_struct* cinfo) {  // 0x5629D0
    jpeg_destroy(reinterpret_cast<jpeg_common_struct*>(cinfo));
}
void jpeg_abort_compress(jpeg_compress_struct* cinfo) {  // 0x5629D4
    jpeg_abort(reinterpret_cast<jpeg_common_struct*>(cinfo));
}

void jpeg_suppress_tables(jpeg_compress_struct* cinfo,
                          boolean suppress) {  // 0x5629D8
    for (int i = 0; i < 4; i++)
        if (cinfo->quant_tbl_ptrs[i])
            cinfo->quant_tbl_ptrs[i]->sent_table = suppress;
    for (int i = 0; i < 4; i++) {
        if (cinfo->dc_huff_tbl_ptrs[i])
            cinfo->dc_huff_tbl_ptrs[i]->sent_table = suppress;
        if (cinfo->ac_huff_tbl_ptrs[i])
            cinfo->ac_huff_tbl_ptrs[i]->sent_table = suppress;
    }
}

void jpeg_finish_compress(jpeg_compress_struct* cinfo) {  // 0x562A6C
    if (cinfo->global_state == CSTATE_SCANNING ||
        cinfo->global_state == CSTATE_RAW_OK) {
        if (cinfo->next_scanline < cinfo->image_height)
            Errexit(cinfo, 67);  // JERR_TOO_LITTLE_DATA
        cinfo->master->finish_pass(cinfo);
    } else if (cinfo->global_state == CSTATE_WRCOEFS) {
        // coef controller must finish the current pass first unless
        // this is the last pass (master+0x19).
        while (!cinfo->master->is_last_pass) {
            cinfo->master->prepare_for_pass(cinfo);
            for (JDIMENSION row = 0; row < cinfo->total_iMCU_rows;
                 row++) {
                if (cinfo->progress) {
                    cinfo->progress->pass_counter = (long)row;
                    cinfo->progress->pass_limit =
                        (long)cinfo->total_iMCU_rows;
                    cinfo->progress->progress_monitor(
                        reinterpret_cast<j_common_ptr>(cinfo));
                }
                if (!cinfo->coef->compress_data(cinfo, nullptr))
                    Errexit(cinfo, 24);  // JERR_CANT_SUSPEND
            }
            cinfo->master->finish_pass(cinfo);
        }
    } else {
        BadState(cinfo);
    }
    cinfo->marker->write_file_trailer(cinfo);
    cinfo->dest->term_destination(cinfo);
    jpeg_abort(reinterpret_cast<jpeg_common_struct*>(cinfo));
}

void jpeg_write_marker(jpeg_compress_struct* cinfo, int marker,
                       const JOCTET* dataptr,
                       unsigned int datalen) {  // 0x562BE0
    if (cinfo->next_scanline != 0 ||
        (cinfo->global_state - CSTATE_SCANNING) > 2)
        BadState(cinfo);
    cinfo->marker->write_marker_header(cinfo, marker, datalen);
    while (datalen-- > 0)
        cinfo->marker->write_marker_byte(cinfo, *dataptr++);
}

void jpeg_write_m_header(jpeg_compress_struct* cinfo, int marker,
                         unsigned int datalen) {  // 0x562C88
    if (cinfo->next_scanline != 0 ||
        (cinfo->global_state - CSTATE_SCANNING) > 2)
        BadState(cinfo);
    cinfo->marker->write_marker_header(cinfo, marker, datalen);
}

void jpeg_write_m_byte(jpeg_compress_struct* cinfo, int val) {  // 0x562D08
    cinfo->marker->write_marker_byte(cinfo, val);
}

void jpeg_write_tables(jpeg_compress_struct* cinfo) {  // 0x562D14
    if (cinfo->global_state != CSTATE_START)
        BadState(cinfo);
    cinfo->err->reset_error_mgr(reinterpret_cast<j_common_ptr>(cinfo));
    cinfo->dest->init_destination(cinfo);
    jinit_marker_writer(cinfo);
    cinfo->marker->write_tables_only(cinfo);
    cinfo->dest->term_destination(cinfo);
}

// ================= JCCOLOR.C ======================================
// Private object (alloc 0x18 TERAMATI): pub + rgb_ycc_tab.
struct my_color_converter {
    jpeg_color_converter pub;  // 0x00
    int* rgb_ycc_tab;          // 0x10
};
VALIDATE_SIZE(my_color_converter, 0x18);

void null_method(jpeg_compress_struct*) {}  // 0x563D8C

void grayscale_convert(jpeg_compress_struct* cinfo,
                              JSAMPARRAY input_buf,
                              JSAMPIMAGE output_buf, JDIMENSION output_row,
                              int num_rows) {  // 0x563D90
    for (int row = 0; row < num_rows; row++) {
        const JSAMPLE* inptr = input_buf[row];
        JSAMPLE* outptr = output_buf[0][output_row + row];
        for (JDIMENSION col = 0; col < cinfo->image_width; col++) {
            *outptr++ = *inptr;
            inptr += cinfo->input_components;
        }
    }
}

void rgb_ycc_start(jpeg_compress_struct* cinfo) {  // 0x563DEC
    my_color_converter* cconvert =
        reinterpret_cast<my_color_converter*>(cinfo->cconvert);
    cconvert->rgb_ycc_tab = static_cast<int*>(cinfo->mem->alloc_small(
        reinterpret_cast<j_common_ptr>(cinfo), 1, 0x2000));
    int* tab = cconvert->rgb_ycc_tab;
    // Fixed-point constants TERAMATI from the disassembly
    // (differ by 1-3 from textbook FIX() rounding).
    for (int i = 0; i < 256; i++) {
        tab[i] = 19595 * i;                 // R -> Y
        tab[0x100 + i] = 38470 * i;         // G -> Y
        tab[0x200 + i] = 7471 * i + 0x8000; // B -> Y (+ rounding)
        tab[0x300 + i] = -11059 * i;        // R -> Cb
        tab[0x400 + i] = -21709 * i;        // G -> Cb
        tab[0x500 + i] = (i << 15) + 0x807fff;  // B -> Cb / R -> Cr
        tab[0x600 + i] = -27439 * i;        // G -> Cr
        tab[0x700 + i] = -5329 * i;         // B -> Cr
    }
}

void rgb_gray_convert(jpeg_compress_struct* cinfo,
                             JSAMPARRAY input_buf, JSAMPIMAGE output_buf,
                             JDIMENSION output_row,
                             int num_rows) {  // 0x563FEC
    int* tab = reinterpret_cast<my_color_converter*>(cinfo->cconvert)
                   ->rgb_ycc_tab;
    for (int row = 0; row < num_rows; row++) {
        const JSAMPLE* inptr = input_buf[row];
        JSAMPLE* outptr = output_buf[0][output_row + row];
        for (JDIMENSION col = 0; col < cinfo->image_width; col++) {
            int r = inptr[0], g = inptr[1], b = inptr[2];
            inptr += 4;  // RGBA stride (quirk)
            *outptr++ = (JSAMPLE)((tab[r] + tab[0x100 + g] +
                                   tab[0x200 + b]) >>
                                  16);
        }
    }
}

void null_convert(jpeg_compress_struct* cinfo, JSAMPARRAY input_buf,
                         JSAMPIMAGE output_buf, JDIMENSION output_row,
                         int num_rows) {  // 0x564074
    for (int row = 0; row < num_rows; row++) {
        for (int ci = 0; ci < cinfo->num_components; ci++) {
            const JSAMPLE* inptr = input_buf[row] + ci;
            JSAMPLE* outptr = output_buf[ci][output_row + row];
            for (JDIMENSION col = 0; col < cinfo->image_width; col++) {
                *outptr++ = *inptr;
                inptr += cinfo->num_components;
            }
        }
    }
}

void rgb_ycc_convert(jpeg_compress_struct* cinfo,
                            JSAMPARRAY input_buf, JSAMPIMAGE output_buf,
                            JDIMENSION output_row,
                            int num_rows) {  // 0x5640E8
    int* tab = reinterpret_cast<my_color_converter*>(cinfo->cconvert)
                   ->rgb_ycc_tab;
    for (int row = 0; row < num_rows; row++) {
        const JSAMPLE* inptr = input_buf[row];
        JSAMPLE* out0 = output_buf[0][output_row + row];
        JSAMPLE* out1 = output_buf[1][output_row + row];
        JSAMPLE* out2 = output_buf[2][output_row + row];
        for (JDIMENSION col = 0; col < cinfo->image_width; col++) {
            int r = inptr[0], g = inptr[1], b = inptr[2];
            inptr += 4;  // RGBA stride (quirk)
            *out0++ = (JSAMPLE)((tab[r] + tab[0x100 + g] +
                                 tab[0x200 + b]) >>
                                16);
            *out1++ = (JSAMPLE)((tab[0x300 + r] + tab[0x400 + g] +
                                 tab[0x500 + b]) >>
                                16);
            *out2++ = (JSAMPLE)((tab[0x500 + r] + tab[0x600 + g] +
                                 tab[0x700 + b]) >>
                                16);
        }
    }
}

void cmyk_ycck_convert(jpeg_compress_struct* cinfo,
                              JSAMPARRAY input_buf, JSAMPIMAGE output_buf,
                              JDIMENSION output_row,
                              int num_rows) {  // 0x5641D8
    int* tab = reinterpret_cast<my_color_converter*>(cinfo->cconvert)
                   ->rgb_ycc_tab;
    for (int row = 0; row < num_rows; row++) {
        const JSAMPLE* inptr = input_buf[row];
        JSAMPLE* out0 = output_buf[0][output_row + row];
        JSAMPLE* out1 = output_buf[1][output_row + row];
        JSAMPLE* out2 = output_buf[2][output_row + row];
        JSAMPLE* out3 = output_buf[3][output_row + row];
        for (JDIMENSION col = 0; col < cinfo->image_width; col++) {
            int r = 255 - inptr[0], g = 255 - inptr[1],
                b = 255 - inptr[2];
            *out3++ = inptr[3];
            inptr += 4;
            *out0++ = (JSAMPLE)((tab[r] + tab[0x100 + g] +
                                 tab[0x200 + b]) >>
                                16);
            *out1++ = (JSAMPLE)((tab[0x300 + r] + tab[0x400 + g] +
                                 tab[0x500 + b]) >>
                                16);
            *out2++ = (JSAMPLE)((tab[0x500 + r] + tab[0x600 + g] +
                                 tab[0x700 + b]) >>
                                16);
        }
    }
}

void jinit_color_converter(jpeg_compress_struct* cinfo) {  // 0x563AD4
    my_color_converter* cconvert =
        static_cast<my_color_converter*>(cinfo->mem->alloc_small(
            reinterpret_cast<j_common_ptr>(cinfo), 1,
            sizeof(my_color_converter)));
    cinfo->cconvert = &cconvert->pub;
    cconvert->pub.start_pass = null_method;
    // Input-component sanity (JERR_BAD_IN_COLORSPACE=9). RGB wants
    // 4 components here (quirk, matches RGBA stride above).
    switch (cinfo->in_color_space) {
    case JCS_GRAYSCALE:
        if (cinfo->input_components != 1)
            Errexit(cinfo, 9);
        break;
    case JCS_RGB:
    case JCS_CMYK:
    case JCS_YCCK:
        if (cinfo->input_components != 4)
            Errexit(cinfo, 9);
        break;
    case JCS_YCbCr:
        if (cinfo->input_components != 3)
            Errexit(cinfo, 9);
        break;
    default:
        if (cinfo->input_components <= 0)
            Errexit(cinfo, 9);
        break;
    }
    switch (cinfo->jpeg_color_space) {
    case JCS_GRAYSCALE:
        if (cinfo->num_components != 1)
            Errexit(cinfo, 10);  // JERR_BAD_J_COLORSPACE
        if (cinfo->in_color_space == JCS_YCbCr ||
            cinfo->in_color_space == JCS_RGB) {
            cconvert->pub.start_pass = rgb_ycc_start;
            cconvert->pub.color_convert = rgb_gray_convert;
        } else if (cinfo->in_color_space == JCS_GRAYSCALE) {
            cconvert->pub.color_convert = grayscale_convert;
        } else {
            Errexit(cinfo, 27);  // JERR_CONVERSION_NOTIMPL
        }
        break;
    case JCS_RGB:
        if (cinfo->num_components != 3)
            Errexit(cinfo, 10);
        // TERAMATI: always not-implemented, even RGB->RGB.
        Errexit(cinfo, 27);
        break;
    case JCS_YCbCr:
        if (cinfo->num_components != 3)
            Errexit(cinfo, 10);
        if (cinfo->in_color_space == JCS_YCbCr) {
            cconvert->pub.color_convert = null_convert;
        } else if (cinfo->in_color_space == JCS_RGB) {
            cconvert->pub.start_pass = rgb_ycc_start;
            cconvert->pub.color_convert = rgb_ycc_convert;
        } else {
            Errexit(cinfo, 27);
        }
        break;
    case JCS_CMYK:
        if (cinfo->num_components != 4)
            Errexit(cinfo, 10);
        if (cinfo->in_color_space == JCS_CMYK)
            cconvert->pub.color_convert = null_convert;
        else
            Errexit(cinfo, 27);
        break;
    case JCS_YCCK:
        if (cinfo->num_components != 4)
            Errexit(cinfo, 10);
        if (cinfo->in_color_space == JCS_YCCK) {
            cconvert->pub.color_convert = null_convert;
        } else if (cinfo->in_color_space == JCS_CMYK) {
            cconvert->pub.start_pass = rgb_ycc_start;
            cconvert->pub.color_convert = cmyk_ycck_convert;
        } else {
            Errexit(cinfo, 27);
        }
        break;
    default:
        if (cinfo->in_color_space == cinfo->jpeg_color_space &&
            cinfo->num_components == cinfo->input_components)
            cconvert->pub.color_convert = null_convert;
        else
            Errexit(cinfo, 27);
        break;
    }
}

// ================= JCHUFF.C =======================================
// Private object (alloc 0xB8, offsets TERAMATI).
struct huff_entropy_encoder {
    jpeg_entropy_encoder pub;          // 0x00
    unsigned int put_buffer;           // 0x18
    int put_bits;                      // 0x1c
    int last_dc_val[4];                // 0x20
    int restarts_to_go;                // 0x30
    int next_restart_num;              // 0x34
    c_derived_tbl* dc_derived_tbls[4]; // 0x38
    c_derived_tbl* ac_derived_tbls[4]; // 0x58
    long* dc_count_ptrs[4];            // 0x78
    long* ac_count_ptrs[4];            // 0x98
};
VALIDATE_SIZE(huff_entropy_encoder, 0xb8);
VALIDATE_OFFSET(huff_entropy_encoder, dc_derived_tbls, 0x38);
VALIDATE_OFFSET(huff_entropy_encoder, ac_count_ptrs, 0x98);

void jpeg_make_c_derived_tbl(jpeg_compress_struct* cinfo, boolean isDC,
                             int tblno,
                             c_derived_tbl** pdtbl) {  // 0x564834
    if ((unsigned int)tblno >= 4)
        Errexit1(cinfo, 50, tblno);  // JERR_NO_HUFF_TABLE
    JHUFF_TBL* htbl = isDC ? cinfo->dc_huff_tbl_ptrs[tblno]
                           : cinfo->ac_huff_tbl_ptrs[tblno];
    if (!htbl)
        Errexit1(cinfo, 50, tblno);
    if (!*pdtbl)
        *pdtbl = static_cast<c_derived_tbl*>(cinfo->mem->alloc_small(
            reinterpret_cast<j_common_ptr>(cinfo), 1,
            sizeof(c_derived_tbl)));
    c_derived_tbl* dtbl = *pdtbl;
    // Figure C.1: make table of Huffman code lengths.
    unsigned char huffsize[257];
    int p = 0;
    for (int l = 1; l <= 16; l++) {
        if (p + htbl->bits[l] > 256)
            Errexit(cinfo, 8);  // JERR_BAD_HUFF_TABLE
        for (int i = 0; i < htbl->bits[l]; i++)
            huffsize[p++] = (unsigned char)l;
    }
    huffsize[p] = 0;
    int lastp = p;
    // Figure C.2: generate codes.
    unsigned int huffcode[257];
    if (huffsize[0]) {
        unsigned int code = 0;
        int si = huffsize[0];
        p = 0;
        while (huffsize[p]) {
            while (huffsize[p] == si) {
                huffcode[p++] = code;
                code++;
            }
            if (code >= (unsigned int)(1 << si))
                Errexit(cinfo, 8);
            code <<= 1;
            si++;
        }
    }
    std::memset(dtbl->ehufsi, 0, sizeof(dtbl->ehufsi));
    int maxsymbol = isDC ? 15 : 255;
    for (p = 0; p < lastp; p++) {
        int symbol = htbl->huffval[p];
        if (symbol > maxsymbol || dtbl->ehufsi[symbol])
            Errexit(cinfo, 8);
        dtbl->ehufco[symbol] = huffcode[p];
        dtbl->ehufsi[symbol] = (char)huffsize[p];
    }
}

void jpeg_gen_optimal_table(jpeg_compress_struct* cinfo, JHUFF_TBL* htbl,
                            long* freq) {  // 0x564AB8
    // Annex K.2: generate optimal Huffman table from frequencies;
    // freq[256] is a pseudo-symbol with count 1.
    freq[256] = 1;
    int codesize[257];
    int others[257];
    std::memset(codesize, 0, sizeof(codesize));
    std::memset(others, -1, sizeof(others));
    for (;;) {
        long c1 = 1000000000L;
        int v1 = -1;
        for (int i = 0; i <= 256; i++) {
            if (freq[i] && freq[i] <= c1) {
                c1 = freq[i];
                v1 = i;
            }
        }
        long c2 = 1000000000L;
        int v2 = -1;
        for (int i = 0; i <= 256; i++) {
            if (freq[i] && freq[i] <= c2 && i != v1) {
                c2 = freq[i];
                v2 = i;
            }
        }
        if (v2 < 0)
            break;  // done, v1 is the last symbol
        freq[v1] += freq[v2];
        freq[v2] = 0;
        codesize[v1]++;
        while (others[v1] >= 0) {
            v1 = others[v1];
            codesize[v1]++;
        }
        others[v1] = v2;
        codesize[v2]++;
        while (others[v2] >= 0) {
            v2 = others[v2];
            codesize[v2]++;
        }
    }
    int bits[33];
    std::memset(bits, 0, sizeof(bits));
    for (int i = 0; i <= 256; i++) {
        if (codesize[i]) {
            if (codesize[i] > 32)
                Errexit(cinfo, 39);  // JERR_HUFF_MISSING_CODE
            bits[codesize[i]]++;
        }
    }
    // Limit code lengths to 16 (Annex K.2 adjustment).
    for (int l = 32; l > 16; l--) {
        while (bits[l] > 0) {
            int j = l - 2;
            while (bits[j] == 0)
                j--;
            bits[l] -= 2;
            bits[l - 1]++;
            bits[j + 1] += 2;
            bits[j]--;
        }
    }
    // Remove the pseudo-symbol: decrement the longest used length.
    int l = 16;
    while (bits[l] == 0)
        l--;
    bits[l]--;
    for (int i = 0; i <= 16; i++)
        htbl->bits[i] = (UINT8)bits[i];
    int p = 0;
    for (l = 1; l <= 32; l++) {
        for (int i = 0; i <= 255; i++) {
            if (codesize[i] == l)
                htbl->huffval[p++] = (UINT8)i;
        }
    }
    htbl->sent_table = 0;
}

namespace {
// Bit-output state kept in locals during encode_mcu_huff /
// finish_pass_huff (original LOAD_STATE/SAVE_STATE pattern).
struct HuffBitState {
    JOCTET* next_output_byte;
    std::size_t free_in_buffer;
    unsigned int put_buffer;
    int put_bits;
};
// Emit one byte; returns false on suspension (empty_output_buffer
// returned FALSE). Caller must not save state then (quirk).
bool EmitByte(jpeg_compress_struct* cinfo, HuffBitState& st, int val) {
    *st.next_output_byte++ = (JOCTET)val;
    if (--st.free_in_buffer == 0) {
        if (!cinfo->dest->empty_output_buffer(cinfo))
            return false;
        st.next_output_byte = cinfo->dest->next_output_byte;
        st.free_in_buffer = cinfo->dest->free_in_buffer;
    }
    return true;
}
// emit_bits(): code/size from a derived table entry.
bool EmitBits(jpeg_compress_struct* cinfo, HuffBitState& st,
              unsigned int code, int size) {
    if (size == 0)
        Errexit(cinfo, 40);  // JERR_HUFF_MISSING_CODE
    unsigned int put_buffer = code;
    put_buffer &= (unsigned int)((1 << size) - 1);
    int put_bits = st.put_bits + size;
    put_buffer <<= 24 - put_bits;
    put_buffer |= st.put_buffer;
    while (put_bits >= 8) {
        // Mask: after the <<=8 below, the already-emitted byte
        // sits above bit 24, so an unmasked >>16 yields c > 255
        // and the 0xFF stuffing check never fires (TERAMATI host
        // repro: unstuffed FF in scan data, decoder desync).
        int c = (int)((put_buffer >> 16) & 0xFF);
        if (!EmitByte(cinfo, st, c))
            return false;
        if (c == 0xFF) {
            if (!EmitByte(cinfo, st, 0))
                return false;
        }
        put_buffer <<= 8;
        put_bits -= 8;
    }
    st.put_buffer = put_buffer & 0xFFFFFF;
    st.put_bits = put_bits;
    return true;
}
// flush_bits() used at restart/finish.
bool FlushBits(jpeg_compress_struct* cinfo, HuffBitState& st) {
    if (st.put_bits > 0) {
        // Original: put_buffer |= 0x7F << (17 - put_bits) in the
        // 24-bit-aligned representation (pad with ones).
        unsigned int put_buffer =
            st.put_buffer |
            (unsigned int)(0x7F << (17 - st.put_bits));
        int put_bits = st.put_bits + 15;
        while (put_bits > 15) {
            int c = (int)((put_buffer >> 16) & 0xFF);
            if (!EmitByte(cinfo, st, c))
                return false;
            if (c == 0xFF) {
                if (!EmitByte(cinfo, st, 0))
                    return false;
            }
            put_buffer <<= 8;
            put_bits -= 8;
        }
        st.put_buffer = 0;
        st.put_bits = 0;
    }
    return true;
}
int HuffSize(int temp) {  // temp != 0, already abs()
    int nbits = 1;
    while (temp >>= 1)
        nbits++;
    return nbits;
}
}  // namespace

static boolean encode_mcu_gather(jpeg_compress_struct* cinfo,
                                 JBLOCKROW* MCU_data) {  // 0x564FA0
    huff_entropy_encoder* entropy =
        reinterpret_cast<huff_entropy_encoder*>(cinfo->entropy);
    if (cinfo->restart_interval) {
        if (entropy->restarts_to_go == 0) {
            for (int ci = 0; ci < cinfo->comps_in_scan; ci++)
                entropy->last_dc_val[ci] = 0;
            entropy->restarts_to_go = (int)cinfo->restart_interval;
        }
        entropy->restarts_to_go--;
    }
    for (int blkn = 0; blkn < cinfo->blocks_in_MCU; blkn++) {
        int ci = cinfo->MCU_membership[blkn];
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        long* dc_counts = entropy->dc_count_ptrs[compptr->dc_tbl_no];
        long* ac_counts = entropy->ac_count_ptrs[compptr->ac_tbl_no];
        short* block = MCU_data[blkn][0];
        int temp = block[0] - entropy->last_dc_val[ci];
        entropy->last_dc_val[ci] = block[0];
        if (temp < 0)
            temp = -temp;
        int nbits = temp ? HuffSize(temp) : 0;
        if (nbits > 11)
            Errexit(cinfo, 6);  // JERR_BAD_DCT_COEF
        dc_counts[nbits]++;
        int r = 0;
        for (int k = 1; k < 64; k++) {
            if ((temp = block[jpeg_natural_order[k]]) == 0) {
                r++;
            } else {
                while (r > 15) {
                    ac_counts[0xF0]++;
                    r -= 16;
                }
                if (temp < 0)
                    temp = -temp;
                nbits = HuffSize(temp);
                if (nbits > 10)
                    Errexit(cinfo, 6);
                ac_counts[(r << 4) + nbits]++;
                r = 0;
            }
        }
        if (r > 0)
            ac_counts[0]++;
    }
    return 1;
}

static void finish_pass_gather(jpeg_compress_struct* cinfo) {  // 0x5651DC
    huff_entropy_encoder* entropy =
        reinterpret_cast<huff_entropy_encoder*>(cinfo->entropy);
    boolean dc_done[4] = {0, 0, 0, 0};
    boolean ac_done[4] = {0, 0, 0, 0};
    for (int ci = 0; ci < cinfo->comps_in_scan; ci++) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        if (!dc_done[compptr->dc_tbl_no]) {
            if (!cinfo->dc_huff_tbl_ptrs[compptr->dc_tbl_no])
                cinfo->dc_huff_tbl_ptrs[compptr->dc_tbl_no] =
                    jpeg_alloc_huff_table(
                        reinterpret_cast<j_common_ptr>(cinfo));
            jpeg_gen_optimal_table(
                cinfo, cinfo->dc_huff_tbl_ptrs[compptr->dc_tbl_no],
                entropy->dc_count_ptrs[compptr->dc_tbl_no]);
            dc_done[compptr->dc_tbl_no] = 1;
        }
        if (!ac_done[compptr->ac_tbl_no]) {
            if (!cinfo->ac_huff_tbl_ptrs[compptr->ac_tbl_no])
                cinfo->ac_huff_tbl_ptrs[compptr->ac_tbl_no] =
                    jpeg_alloc_huff_table(
                        reinterpret_cast<j_common_ptr>(cinfo));
            jpeg_gen_optimal_table(
                cinfo, cinfo->ac_huff_tbl_ptrs[compptr->ac_tbl_no],
                entropy->ac_count_ptrs[compptr->ac_tbl_no]);
            ac_done[compptr->ac_tbl_no] = 1;
        }
    }
}

static boolean encode_mcu_huff(jpeg_compress_struct* cinfo,
                               JBLOCKROW* MCU_data) {  // 0x5652D4
    huff_entropy_encoder* entropy =
        reinterpret_cast<huff_entropy_encoder*>(cinfo->entropy);
    HuffBitState st{cinfo->dest->next_output_byte,
                    cinfo->dest->free_in_buffer, entropy->put_buffer,
                    entropy->put_bits};
    int last_dc_val[4];
    for (int i = 0; i < 4; i++)
        last_dc_val[i] = entropy->last_dc_val[i];
    if (cinfo->restart_interval && entropy->restarts_to_go == 0) {
        if (!FlushBits(cinfo, st))
            return 0;  // no state save (quirk)
        if (!EmitByte(cinfo, st, 0xFF))
            return 0;
        if (!EmitByte(cinfo, st, 0xD0 + entropy->next_restart_num))
            return 0;
        for (int ci = 0; ci < cinfo->comps_in_scan; ci++)
            last_dc_val[ci] = 0;
        st.put_buffer = 0;
        st.put_bits = 0;
    }
    for (int blkn = 0; blkn < cinfo->blocks_in_MCU; blkn++) {
        int ci = cinfo->MCU_membership[blkn];
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        c_derived_tbl* dctbl =
            entropy->dc_derived_tbls[compptr->dc_tbl_no];
        c_derived_tbl* actbl =
            entropy->ac_derived_tbls[compptr->ac_tbl_no];
        short* block = MCU_data[blkn][0];
        int temp = block[0] - last_dc_val[ci];
        last_dc_val[ci] = block[0];
        int temp2 = temp;
        if (temp < 0) {
            temp = -temp;
            temp2--;
        }
        int nbits = temp ? HuffSize(temp) : 0;
        if (nbits > 11)
            Errexit(cinfo, 6);
        if (!EmitBits(cinfo, st, dctbl->ehufco[nbits],
                      dctbl->ehufsi[nbits]))
            return 0;
        if (nbits &&
            !EmitBits(cinfo, st, (unsigned int)temp2, nbits))
            return 0;
        int r = 0;
        for (int k = 1; k < 64; k++) {
            if ((temp = block[jpeg_natural_order[k]]) == 0) {
                r++;
            } else {
                while (r > 15) {
                    if (!EmitBits(cinfo, st, actbl->ehufco[0xF0],
                                  actbl->ehufsi[0xF0]))
                        return 0;
                    r -= 16;
                }
                temp2 = temp;
                if (temp < 0) {
                    temp = -temp;
                    temp2--;
                }
                nbits = HuffSize(temp);
                if (nbits > 10)
                    Errexit(cinfo, 6);
                int symbol = (r << 4) + nbits;
                if (!EmitBits(cinfo, st, actbl->ehufco[symbol],
                              actbl->ehufsi[symbol]))
                    return 0;
                if (!EmitBits(cinfo, st, (unsigned int)temp2, nbits))
                    return 0;
                r = 0;
            }
        }
        if (r > 0) {
            if (!EmitBits(cinfo, st, actbl->ehufco[0], actbl->ehufsi[0]))
                return 0;
        }
    }
    cinfo->dest->next_output_byte = st.next_output_byte;
    cinfo->dest->free_in_buffer = st.free_in_buffer;
    entropy->put_buffer = st.put_buffer;
    entropy->put_bits = st.put_bits;
    for (int i = 0; i < 4; i++)
        entropy->last_dc_val[i] = last_dc_val[i];
    if (cinfo->restart_interval) {
        if (entropy->restarts_to_go == 0) {
            entropy->next_restart_num =
                (entropy->next_restart_num + 1) & 7;
            entropy->restarts_to_go = (int)cinfo->restart_interval;
        }
        entropy->restarts_to_go--;
    }
    return 1;
}

static void finish_pass_huff(jpeg_compress_struct* cinfo) {  // 0x565CD4
    huff_entropy_encoder* entropy =
        reinterpret_cast<huff_entropy_encoder*>(cinfo->entropy);
    HuffBitState st{cinfo->dest->next_output_byte,
                    cinfo->dest->free_in_buffer, entropy->put_buffer,
                    entropy->put_bits};
    if (!FlushBits(cinfo, st))
        Errexit(cinfo, 24);  // JERR_CANT_SUSPEND
    cinfo->dest->next_output_byte = st.next_output_byte;
    cinfo->dest->free_in_buffer = st.free_in_buffer;
    entropy->put_buffer = 0;
    entropy->put_bits = 0;
}

static void start_pass_huff(jpeg_compress_struct* cinfo,
                            boolean gather_statistics) {  // 0x564DF4
    huff_entropy_encoder* entropy =
        reinterpret_cast<huff_entropy_encoder*>(cinfo->entropy);
    entropy->pub.encode_mcu =
        gather_statistics ? encode_mcu_gather : encode_mcu_huff;
    entropy->pub.finish_pass =
        gather_statistics ? finish_pass_gather : finish_pass_huff;
    for (int ci = 0; ci < cinfo->comps_in_scan; ci++) {
        jpeg_component_info* compptr = cinfo->cur_comp_info[ci];
        if (gather_statistics) {
            if ((unsigned int)compptr->dc_tbl_no >= 4)
                Errexit1(cinfo, 50, compptr->dc_tbl_no);
            if ((unsigned int)compptr->ac_tbl_no >= 4)
                Errexit1(cinfo, 50, compptr->ac_tbl_no);
            if (!entropy->dc_count_ptrs[compptr->dc_tbl_no])
                entropy->dc_count_ptrs[compptr->dc_tbl_no] =
                    static_cast<long*>(cinfo->mem->alloc_small(
                        reinterpret_cast<j_common_ptr>(cinfo), 1,
                        257 * sizeof(long)));
            std::memset(entropy->dc_count_ptrs[compptr->dc_tbl_no], 0,
                        257 * sizeof(long));
            if (!entropy->ac_count_ptrs[compptr->ac_tbl_no])
                entropy->ac_count_ptrs[compptr->ac_tbl_no] =
                    static_cast<long*>(cinfo->mem->alloc_small(
                        reinterpret_cast<j_common_ptr>(cinfo), 1,
                        257 * sizeof(long)));
            std::memset(entropy->ac_count_ptrs[compptr->ac_tbl_no], 0,
                        257 * sizeof(long));
        } else {
            jpeg_make_c_derived_tbl(
                cinfo, 1, compptr->dc_tbl_no,
                &entropy->dc_derived_tbls[compptr->dc_tbl_no]);
            jpeg_make_c_derived_tbl(
                cinfo, 0, compptr->ac_tbl_no,
                &entropy->ac_derived_tbls[compptr->ac_tbl_no]);
        }
        entropy->last_dc_val[ci] = 0;
    }
    entropy->put_buffer = 0;
    entropy->put_bits = 0;
    entropy->restarts_to_go = (int)cinfo->restart_interval;
    entropy->next_restart_num = 0;
}

void jinit_huff_encoder(jpeg_compress_struct* cinfo) {  // 0x564D90
    huff_entropy_encoder* entropy =
        static_cast<huff_entropy_encoder*>(cinfo->mem->alloc_small(
            reinterpret_cast<j_common_ptr>(cinfo), 1,
            sizeof(huff_entropy_encoder)));
    cinfo->entropy = &entropy->pub;
    entropy->pub.start_pass = start_pass_huff;
    // Derived/count pointers (0x38..0xB8) zeroed; pub encode/finish
    // and put_buffer/last_dc/restarts left as allocated (quirk:
    // start_pass_huff initializes them).
    std::memset(entropy->dc_derived_tbls, 0,
                sizeof(huff_entropy_encoder) -
                    offsetof(huff_entropy_encoder, dc_derived_tbls));
}

// ================= JCPARAM.C ======================================
void jpeg_add_quant_table(jpeg_compress_struct* cinfo, int which_tbl,
                          const unsigned int* basic_table,
                          int scale_factor,
                          boolean force_baseline) {  // 0x569268
    if (cinfo->global_state != CSTATE_START)
        BadState(cinfo);
    if ((unsigned int)which_tbl >= 4)
        Errexit1(cinfo, 31, which_tbl);  // JERR_QUANT_TABLES
    if (!cinfo->quant_tbl_ptrs[which_tbl])
        cinfo->quant_tbl_ptrs[which_tbl] = jpeg_alloc_quant_table(
            reinterpret_cast<j_common_ptr>(cinfo));
    JQUANT_TBL* tbl = cinfo->quant_tbl_ptrs[which_tbl];
    for (int i = 0; i < 64; i++) {
        long temp = ((long)basic_table[i] * scale_factor + 50L) / 100L;
        if (temp <= 0)
            temp = 1;
        if (temp > 32767L)
            temp = 32767L;
        if (force_baseline && temp > 255L)
            temp = 255L;
        tbl->quantval[i] = (UINT16)temp;
    }
    tbl->sent_table = 0;
}

namespace {
// Annex K.1 example tables (values TERAMATI at 0x75A420/0x75A520).
const unsigned int std_luminance_quant_tbl[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55,
    14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
    18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113,
    92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100,
    103, 99};
const unsigned int std_chrominance_quant_tbl[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};
}  // namespace

void jpeg_set_linear_quality(jpeg_compress_struct* cinfo, int scale_factor,
                             boolean force_baseline) {  // 0x569390
    // Original inlines jpeg_add_quant_table for tables 0 and 1.
    jpeg_add_quant_table(cinfo, 0, std_luminance_quant_tbl, scale_factor,
                         force_baseline);
    jpeg_add_quant_table(cinfo, 1, std_chrominance_quant_tbl,
                         scale_factor, force_baseline);
}

int jpeg_quality_scaling(int quality) {  // 0x569540
    if (quality <= 0)
        quality = 1;
    if (quality > 100)
        quality = 100;
    if (quality < 50)
        quality = 5000 / quality;
    else
        quality = 200 - quality * 2;
    return quality;
}

void jpeg_set_quality(jpeg_compress_struct* cinfo, int quality,
                      boolean force_baseline) {  // 0x569574
    // Original inlines jpeg_quality_scaling.
    jpeg_set_linear_quality(cinfo, jpeg_quality_scaling(quality),
                            force_baseline);
}

static void add_huff_table(jpeg_compress_struct* cinfo, JHUFF_TBL** tblptr,
                           const UINT8* bits,
                           const UINT8* val) {  // 0x569DB4
    if (!*tblptr)
        *tblptr = jpeg_alloc_huff_table(
            reinterpret_cast<j_common_ptr>(cinfo));
    JHUFF_TBL* tbl = *tblptr;
    std::memcpy(tbl->bits, bits, sizeof(tbl->bits));
    int nsymbols = 0;
    for (int i = 1; i <= 16; i++)
        nsymbols += bits[i];
    if (nsymbols < 1 || nsymbols > 256)
        Errexit(cinfo, 8);  // JERR_BAD_HUFF_TABLE
    std::memcpy(tbl->huffval, val, (std::size_t)nsymbols);
    tbl->sent_table = 0;
}

namespace {
// Annex K.3.3 example Huffman tables (TERAMATI at 0x75A620..).
const UINT8 std_dc_luminance_bits[17] = {0, 0, 1, 5, 1, 1, 1, 1, 1,
                                         1, 0, 0, 0, 0, 0, 0, 0};
const UINT8 std_dc_luminance_val[12] = {0, 1, 2, 3, 4, 5,
                                        6, 7, 8, 9, 10, 11};
const UINT8 std_dc_chrominance_bits[17] = {0, 0, 3, 1, 1, 1, 1, 1, 1,
                                           1, 1, 1, 0, 0, 0, 0, 0};
const UINT8 std_dc_chrominance_val[12] = {0, 1, 2, 3, 4, 5,
                                          6, 7, 8, 9, 10, 11};
const UINT8 std_ac_luminance_bits[17] = {0, 0, 2, 1, 3, 3, 2, 4, 3,
                                         5, 5, 4, 4, 0, 0, 1, 125};
const UINT8 std_ac_luminance_val[162] = {
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41,
    0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91,
    0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24,
    0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a,
    0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38,
    0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53,
    0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66,
    0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
    0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93,
    0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5,
    0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7,
    0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9,
    0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1,
    0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2,
    0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa};
const UINT8 std_ac_chrominance_bits[17] = {0, 0, 2, 1, 2, 4, 4, 3, 4,
                                           7, 5, 4, 4, 0, 1, 2, 119};
const UINT8 std_ac_chrominance_val[162] = {
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12,
    0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14,
    0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15,
    0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17,
    0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37,
    0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a,
    0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65,
    0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
    0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a,
    0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3,
    0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5,
    0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
    0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9,
    0xda, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2,
    0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa};
}  // namespace

void jpeg_set_defaults(jpeg_compress_struct* cinfo) {  // 0x5695A8
    if (cinfo->global_state != CSTATE_START)
        BadState(cinfo);
    if (!cinfo->comp_info)
        cinfo->comp_info =
            static_cast<jpeg_component_info*>(cinfo->mem->alloc_small(
                reinterpret_cast<j_common_ptr>(cinfo), 0,
                4 * sizeof(jpeg_component_info)));
    cinfo->data_precision = 8;
    jpeg_set_linear_quality(cinfo, 50, 1);
    add_huff_table(cinfo, &cinfo->dc_huff_tbl_ptrs[0],
                   std_dc_luminance_bits, std_dc_luminance_val);
    add_huff_table(cinfo, &cinfo->ac_huff_tbl_ptrs[0],
                   std_ac_luminance_bits, std_ac_luminance_val);
    add_huff_table(cinfo, &cinfo->dc_huff_tbl_ptrs[1],
                   std_dc_chrominance_bits, std_dc_chrominance_val);
    add_huff_table(cinfo, &cinfo->ac_huff_tbl_ptrs[1],
                   std_ac_chrominance_bits, std_ac_chrominance_val);
    std::memset(cinfo->arith_dc_L, 0, sizeof(cinfo->arith_dc_L));
    std::memset(cinfo->arith_dc_U, 1, sizeof(cinfo->arith_dc_U));
    std::memset(cinfo->arith_ac_K, 5, sizeof(cinfo->arith_ac_K));
    cinfo->num_scans = 0;
    cinfo->scan_info = nullptr;
    cinfo->raw_data_in = 0;
    cinfo->arith_code = 0;
    // TERAMATI: optimize_coding = (data_precision > 8), dead here
    // because data_precision was just set to 8.
    cinfo->optimize_coding = cinfo->data_precision > 8;
    cinfo->CCIR601_sampling = 0;
    cinfo->smoothing_factor = 0;
    cinfo->dct_method = JDCT_ISLOW;
    cinfo->restart_interval = 0;
    cinfo->restart_in_rows = 0;
    cinfo->JFIF_major_version = 1;
    cinfo->JFIF_minor_version = 1;
    cinfo->density_unit = 0;
    cinfo->X_density = 1;
    cinfo->Y_density = 1;
    jpeg_default_colorspace(cinfo);
}

namespace {
// Component defaults; component_index is NOT written (quirk).
void SetComponent(jpeg_component_info* comp, int id, int h, int v,
                  int quant, int dc, int ac) {
    comp->component_id = id;
    comp->h_samp_factor = h;
    comp->v_samp_factor = v;
    comp->quant_tbl_no = quant;
    comp->dc_tbl_no = dc;
    comp->ac_tbl_no = ac;
}
}  // namespace

void jpeg_set_colorspace(jpeg_compress_struct* cinfo,
                         J_COLOR_SPACE colorspace) {  // 0x569AE4
    if (cinfo->global_state != CSTATE_START)
        BadState(cinfo);
    cinfo->jpeg_color_space = colorspace;
    cinfo->write_JFIF_header = 0;
    cinfo->write_Adobe_marker = 0;
    switch (colorspace) {
    case JCS_GRAYSCALE:
        cinfo->write_JFIF_header = 1;
        cinfo->num_components = 1;
        SetComponent(&cinfo->comp_info[0], 1, 1, 1, 0, 0, 0);
        break;
    case JCS_RGB:
        cinfo->write_Adobe_marker = 1;
        cinfo->num_components = 3;
        SetComponent(&cinfo->comp_info[0], 'R', 1, 1, 0, 0, 0);
        SetComponent(&cinfo->comp_info[1], 'G', 1, 1, 0, 0, 0);
        SetComponent(&cinfo->comp_info[2], 'B', 1, 1, 0, 0, 0);
        break;
    case JCS_YCbCr:
        cinfo->write_JFIF_header = 1;
        cinfo->num_components = 3;
        SetComponent(&cinfo->comp_info[0], 1, 2, 2, 0, 0, 0);
        SetComponent(&cinfo->comp_info[1], 2, 1, 1, 1, 1, 1);
        SetComponent(&cinfo->comp_info[2], 3, 1, 1, 1, 1, 1);
        break;
    case JCS_CMYK:
        cinfo->write_Adobe_marker = 1;
        cinfo->num_components = 4;
        SetComponent(&cinfo->comp_info[0], 'C', 1, 1, 0, 0, 0);
        SetComponent(&cinfo->comp_info[1], 'M', 1, 1, 0, 0, 0);
        SetComponent(&cinfo->comp_info[2], 'Y', 1, 1, 0, 0, 0);
        SetComponent(&cinfo->comp_info[3], 'K', 1, 1, 0, 0, 0);
        break;
    case JCS_YCCK:
        cinfo->write_Adobe_marker = 1;
        cinfo->num_components = 4;
        SetComponent(&cinfo->comp_info[0], 1, 2, 2, 0, 0, 0);
        SetComponent(&cinfo->comp_info[1], 2, 1, 1, 1, 1, 1);
        SetComponent(&cinfo->comp_info[2], 3, 1, 1, 1, 1, 1);
        SetComponent(&cinfo->comp_info[3], 4, 1, 1, 1, 1, 1);
        break;
    case JCS_UNKNOWN:
        cinfo->num_components = cinfo->input_components;
        if (cinfo->num_components < 1 || cinfo->num_components > 4)
            Errexit2(cinfo, 26, cinfo->num_components, 4);
        for (int i = 0; i < cinfo->num_components; i++)
            SetComponent(&cinfo->comp_info[i], i, 1, 1, 0, 0, 0);
        break;
    default:
        Errexit(cinfo, 10);  // JERR_BAD_J_COLORSPACE
        break;
    }
}

void jpeg_default_colorspace(jpeg_compress_struct* cinfo) {  // 0x569784
    // Original inlines jpeg_set_colorspace per case.
    switch (cinfo->in_color_space) {
    case JCS_GRAYSCALE:
        jpeg_set_colorspace(cinfo, JCS_GRAYSCALE);
        break;
    case JCS_RGB:
    case JCS_YCbCr:
        jpeg_set_colorspace(cinfo, JCS_YCbCr);
        break;
    case JCS_CMYK:
        jpeg_set_colorspace(cinfo, JCS_CMYK);
        break;
    case JCS_YCCK:
        jpeg_set_colorspace(cinfo, JCS_YCCK);
        break;
    case JCS_UNKNOWN:
        jpeg_set_colorspace(cinfo, JCS_UNKNOWN);
        break;
    default:
        Errexit(cinfo, 9);  // JERR_BAD_IN_COLORSPACE
        break;
    }
}

// ================= Jdapimin.c =====================================
void jpeg_CreateDecompress(jpeg_decompress_struct* cinfo, int version,
                           unsigned long structsize) {  // 0x56B194
    cinfo->mem = nullptr;
    if (version != 62)
        Errexit2(cinfo, 12, 62, version);
    if (structsize != sizeof(jpeg_decompress_struct))
        Errexit2(cinfo, 21, (int)sizeof(jpeg_decompress_struct),
                 (int)structsize);
    jpeg_error_mgr* err = cinfo->err;
    void* client_data = cinfo->client_data;
    std::memset((char*)cinfo + 8, 0, sizeof(*cinfo) - 8);
    cinfo->err = err;
    cinfo->client_data = client_data;
    cinfo->is_decompressor = 1;
    jinit_memory_mgr(reinterpret_cast<j_common_ptr>(cinfo));
    // quant/huff table pointers (0xB8..0x118) zeroed again.
    std::memset(cinfo->quant_tbl_ptrs, 0, 0x60);
    cinfo->progress = nullptr;
    cinfo->src = nullptr;
    cinfo->marker_list = nullptr;
    jinit_marker_reader(cinfo);
    jinit_input_controller(cinfo);
    cinfo->global_state = DSTATE_START;
}

void jpeg_destroy_decompress(jpeg_decompress_struct* cinfo) {  // 0x56B294
    jpeg_destroy(reinterpret_cast<jpeg_common_struct*>(cinfo));
}
void jpeg_abort_decompress(jpeg_decompress_struct* cinfo) {  // 0x56B298
    jpeg_abort(reinterpret_cast<jpeg_common_struct*>(cinfo));
}

int jpeg_read_header(jpeg_decompress_struct* cinfo,
                     boolean require_image) {  // 0x56B29C
    if ((cinfo->global_state & ~1) != DSTATE_START)
        BadState(cinfo);
    int retcode = jpeg_consume_input(cinfo);
    if (retcode == JPEG_HEADER_TABLES_ONLY) {
        if (require_image)
            Errexit(cinfo, 51);  // JERR_NO_IMAGE
        jpeg_abort(reinterpret_cast<jpeg_common_struct*>(cinfo));
        return JPEG_HEADER_TABLES_ONLY;
    }
    return retcode;
}

namespace {
// Default output colorspace etc. after header (inlined in the
// original jpeg_consume_input, DSTATE_INHEADER case).
void DefaultDecompressParms(jpeg_decompress_struct* cinfo) {
    switch (cinfo->num_components) {
    case 1:
        cinfo->jpeg_color_space = JCS_GRAYSCALE;
        cinfo->out_color_space = JCS_GRAYSCALE;
        break;
    case 3:
        if (cinfo->saw_JFIF_marker) {
            cinfo->jpeg_color_space = JCS_YCbCr;
            cinfo->out_color_space = JCS_RGB;
        } else if (cinfo->saw_Adobe_marker) {
            switch (cinfo->Adobe_transform) {
            case 0:
                cinfo->jpeg_color_space = JCS_RGB;
                cinfo->out_color_space = JCS_RGB;
                break;
            case 1:
                cinfo->jpeg_color_space = JCS_YCbCr;
                cinfo->out_color_space = JCS_RGB;
                break;
            default:
                cinfo->err->msg_code = 114;  // JWRN_ADOBE_XFORM
                cinfo->err->msg_parm.i[0] = cinfo->Adobe_transform;
                cinfo->err->emit_message(
                    reinterpret_cast<j_common_ptr>(cinfo), -1);
                cinfo->jpeg_color_space = JCS_YCbCr;
                cinfo->out_color_space = JCS_RGB;
                break;
            }
        } else {
            // Guess from component IDs.
            int cid0 = cinfo->comp_info[0].component_id;
            int cid1 = cinfo->comp_info[1].component_id;
            int cid2 = cinfo->comp_info[2].component_id;
            if (cid0 == 1 && cid1 == 2 && cid2 == 3) {
                cinfo->jpeg_color_space = JCS_YCbCr;
                cinfo->out_color_space = JCS_RGB;
            } else if (cid0 == 'R' && cid1 == 'G' && cid2 == 'B') {
                cinfo->jpeg_color_space = JCS_RGB;
                cinfo->out_color_space = JCS_RGB;
            } else {
                cinfo->err->msg_code = 111;  // JWRN_NOT_SEQUENTIAL
                cinfo->err->msg_parm.i[0] = cid0;
                cinfo->err->msg_parm.i[1] = cid1;
                cinfo->err->msg_parm.i[2] = cid2;
                cinfo->err->emit_message(
                    reinterpret_cast<j_common_ptr>(cinfo), 1);
                cinfo->jpeg_color_space = JCS_YCbCr;
                cinfo->out_color_space = JCS_RGB;
            }
        }
        break;
    case 4:
        if (cinfo->saw_Adobe_marker) {
            switch (cinfo->Adobe_transform) {
            case 0:
                cinfo->jpeg_color_space = JCS_CMYK;
                cinfo->out_color_space = JCS_CMYK;
                break;
            case 2:
                cinfo->jpeg_color_space = JCS_YCCK;
                cinfo->out_color_space = JCS_CMYK;
                break;
            default:
                cinfo->err->msg_code = 114;
                cinfo->err->msg_parm.i[0] = cinfo->Adobe_transform;
                cinfo->err->emit_message(
                    reinterpret_cast<j_common_ptr>(cinfo), -1);
                cinfo->jpeg_color_space = JCS_YCCK;
                cinfo->out_color_space = JCS_CMYK;
                break;
            }
        } else {
            cinfo->jpeg_color_space = JCS_CMYK;
            cinfo->out_color_space = JCS_CMYK;
        }
        break;
    default:
        cinfo->jpeg_color_space = JCS_UNKNOWN;
        cinfo->out_color_space = JCS_UNKNOWN;
        break;
    }
    cinfo->scale_num = 1;
    cinfo->scale_denom = 1;
    cinfo->output_gamma = 1.0;
    cinfo->buffered_image = 0;
    cinfo->raw_data_out = 0;
    cinfo->dct_method = JDCT_ISLOW;
    cinfo->do_fancy_upsampling = 1;
    cinfo->do_block_smoothing = 1;
    cinfo->quantize_colors = 0;
    cinfo->dither_mode = JDITHER_FS;
    cinfo->two_pass_quantize = 0;
    cinfo->desired_number_of_colors = 256;
    cinfo->enable_1pass_quant = 0;
    cinfo->enable_external_quant = 0;
    cinfo->enable_2pass_quant = 0;
    cinfo->colormap = nullptr;
}
}  // namespace

int jpeg_consume_input(jpeg_decompress_struct* cinfo) {  // 0x56B33C
    switch (cinfo->global_state) {
    case DSTATE_START:
        cinfo->inputctl->reset_input_controller(cinfo);
        cinfo->src->init_source(cinfo);
        cinfo->global_state = DSTATE_INHEADER;
        [[fallthrough]];
    case DSTATE_INHEADER: {
        int retcode = cinfo->inputctl->consume_input(cinfo);
        if (retcode != JPEG_HEADER_OK)
            return retcode;
        DefaultDecompressParms(cinfo);
        cinfo->global_state = DSTATE_READY;
        return JPEG_HEADER_OK;
    }
    case DSTATE_READY:
        return JPEG_HEADER_OK;
    case 203:  // DSTATE_PRELOAD
    case 204:  // DSTATE_PRESCAN
    case 205:  // DSTATE_SCANNING
    case 206:  // DSTATE_RAW_OK
    case 207:  // DSTATE_BUFIMAGE (name INFERENSI)
    case 208:  // DSTATE_BUFPOST (name INFERENSI)
    case DSTATE_BUFPOST:
        return cinfo->inputctl->consume_input(cinfo);
    default:
        BadState(cinfo);
        return JPEG_SUSPENDED;
    }
}

boolean jpeg_input_complete(jpeg_decompress_struct* cinfo) {  // 0x56B5A8
    if ((unsigned int)(cinfo->global_state - DSTATE_START) >= 11)
        BadState(cinfo);
    return cinfo->inputctl->eoi_reached;
}

boolean jpeg_has_multiple_scans(
    jpeg_decompress_struct* cinfo) {  // 0x56B604
    if ((unsigned int)(cinfo->global_state - DSTATE_READY) >= 9)
        BadState(cinfo);
    return cinfo->inputctl->has_multiple_scans;
}

boolean jpeg_finish_decompress(jpeg_decompress_struct* cinfo) {  // 0x56B660
    if ((cinfo->global_state == 205 || cinfo->global_state == 206) &&
        !cinfo->buffered_image) {
        if (cinfo->output_scanline < cinfo->output_height)
            Errexit(cinfo, 67);  // JERR_TOO_LITTLE_DATA
        cinfo->master->finish_output_pass(cinfo);
    } else if (cinfo->global_state == 207) {
        cinfo->global_state = DSTATE_BUFPOST;
    } else if (cinfo->global_state != DSTATE_BUFPOST) {
        BadState(cinfo);
    }
    while (!cinfo->inputctl->eoi_reached) {
        if (cinfo->inputctl->consume_input(cinfo) == JPEG_SUSPENDED)
            return 0;
    }
    cinfo->src->term_source(cinfo);
    jpeg_abort(reinterpret_cast<jpeg_common_struct*>(cinfo));
    return 1;
}

// ================= JDSAMPLE.C =====================================
// Private object (alloc 0x78, offsets TERAMATI; MAX_COMPONENTS=4).
struct my_upsampler {
    jpeg_upsampler pub;       // 0x00
    JSAMPARRAY color_buf[4];  // 0x18
    void (*methods[4])(jpeg_decompress_struct*, jpeg_component_info*,
                       JSAMPARRAY, JSAMPARRAY*);  // 0x38
    int next_row_out;         // 0x58
    JDIMENSION rows_to_go;    // 0x5c
    int row_expand[4];        // 0x60 (name INFERENSI: v_samp_factor *
                              // DCT_scaled_size / min_DCT_scaled_size)
    UINT8 h_expand[4];        // 0x70
    UINT8 v_expand[4];        // 0x74
};
VALIDATE_SIZE(my_upsampler, 0x78);
VALIDATE_OFFSET(my_upsampler, methods, 0x38);
VALIDATE_OFFSET(my_upsampler, next_row_out, 0x58);

void start_pass_upsample(jpeg_decompress_struct* cinfo) {  // 0x570EFC
    my_upsampler* upsample =
        reinterpret_cast<my_upsampler*>(cinfo->upsample);
    upsample->next_row_out = cinfo->max_v_samp_factor;
    upsample->rows_to_go = cinfo->output_height;
}

static void sep_upsample(jpeg_decompress_struct* cinfo,
                         JSAMPIMAGE input_data,
                         JDIMENSION* in_row_group_ctr,
                         JDIMENSION in_row_groups_avail,
                         JSAMPARRAY output_data,
                         JDIMENSION* out_row_ctr,
                         JDIMENSION out_rows_avail) {  // 0x570F14
    my_upsampler* upsample =
        reinterpret_cast<my_upsampler*>(cinfo->upsample);
    (void)in_row_groups_avail;
    if (upsample->next_row_out >= cinfo->max_v_samp_factor) {
        for (int ci = 0; ci < cinfo->num_components; ci++) {
            jpeg_component_info* compptr = &cinfo->comp_info[ci];
            upsample->methods[ci](
                cinfo, compptr,
                input_data[ci] +
                    upsample->row_expand[ci] * (*in_row_group_ctr),
                &upsample->color_buf[ci]);
        }
        upsample->next_row_out = 0;
    }
    JDIMENSION num_rows = cinfo->max_v_samp_factor -
                          (JDIMENSION)upsample->next_row_out;
    if (num_rows > upsample->rows_to_go)
        num_rows = upsample->rows_to_go;
    if (num_rows > out_rows_avail - *out_row_ctr)
        num_rows = out_rows_avail - *out_row_ctr;
    cinfo->cconvert->color_convert(cinfo, upsample->color_buf,
                                   upsample->next_row_out,
                                   output_data + *out_row_ctr,
                                   (int)num_rows);
    *out_row_ctr += num_rows;
    upsample->rows_to_go -= num_rows;
    upsample->next_row_out += (int)num_rows;
    if (upsample->next_row_out >= cinfo->max_v_samp_factor)
        (*in_row_group_ctr)++;
}

void noop_upsample(jpeg_decompress_struct*,
                          jpeg_component_info*, JSAMPARRAY,
                          JSAMPARRAY* output_data_ptr) {  // 0x571064
    *output_data_ptr = nullptr;
}

void fullsize_upsample(jpeg_decompress_struct*,
                              jpeg_component_info*,
                              JSAMPARRAY input_data,
                              JSAMPARRAY* output_data_ptr) {  // 0x57106C
    *output_data_ptr = input_data;
}

void h2v1_fancy_upsample(jpeg_decompress_struct* cinfo,
                                jpeg_component_info* compptr,
                                JSAMPARRAY input_data,
                                JSAMPARRAY* output_data_ptr) {  // 0x571074
    JSAMPARRAY output_data = *output_data_ptr;
    for (int inrow = 0; inrow < cinfo->max_v_samp_factor; inrow++) {
        JSAMPLE* inptr = input_data[inrow];
        JSAMPLE* outptr = output_data[inrow];
        *outptr++ = inptr[0];
        int colsum = inptr[0] * 3 + inptr[1];
        *outptr++ = (JSAMPLE)((colsum + 2) >> 2);
        for (JDIMENSION col = compptr->downsampled_width - 2; col > 0;
             col--) {
            inptr++;
            colsum = inptr[0] * 3 + inptr[-1];
            *outptr++ = (JSAMPLE)((colsum + 1) >> 2);
            colsum = inptr[0] * 3 + inptr[1];
            *outptr++ = (JSAMPLE)((colsum + 2) >> 2);
        }
        inptr++;
        colsum = inptr[0] * 3 + inptr[-1];
        *outptr++ = (JSAMPLE)((colsum + 1) >> 2);
        *outptr++ = inptr[0];
    }
}

void h2v1_upsample(jpeg_decompress_struct* cinfo,
                          jpeg_component_info* compptr,
                          JSAMPARRAY input_data,
                          JSAMPARRAY* output_data_ptr) {  // 0x57124C
    // TERAMATI disasm (triase r6): pasangan ditulis sampai
    // outptr mencapai output_width (bukan downsampled_width
    // pasangan + ekstra ganjil); lebar ganjil menulis 1 byte
    // melewati output_width.
    (void)compptr;
    JSAMPARRAY output_data = *output_data_ptr;
    for (int inrow = 0; inrow < cinfo->max_v_samp_factor; inrow++) {
        JSAMPLE* inptr = input_data[inrow];
        JSAMPLE* outptr = output_data[inrow];
        JSAMPLE* outend = outptr + cinfo->output_width;
        while (outptr < outend) {
            *outptr++ = *inptr;
            *outptr++ = *inptr++;
        }
    }
}

void h2v2_fancy_upsample(jpeg_decompress_struct* cinfo,
                                jpeg_component_info* compptr,
                                JSAMPARRAY input_data,
                                JSAMPARRAY* output_data_ptr) {  // 0x57134C
    JSAMPARRAY output_data = *output_data_ptr;
    for (int inrow = 0, outrow = 0;
         outrow < cinfo->max_v_samp_factor; inrow++, outrow += 2) {
        for (int v = 0; v < 2; v++) {
            // inrowgroup rows: input_data[inrow-1], [inrow],
            // [inrow+1] are context rows supplied by the caller.
            JSAMPLE* inptr0 = input_data[inrow + (v ? 1 : -1)];
            JSAMPLE* inptr1 = input_data[inrow];
            JSAMPLE* outptr = output_data[outrow + v];
            int colsum;
            // First column.
            colsum = inptr1[0] * 3 + inptr0[0];
            colsum = colsum * 4 + 8;
            *outptr++ = (JSAMPLE)(colsum >> 4);
            colsum = inptr1[0] * 3 + inptr0[0];
            colsum = colsum * 3 + (inptr1[1] * 3 + inptr0[1]) + 7;
            *outptr++ = (JSAMPLE)(colsum >> 4);
            for (JDIMENSION col = compptr->downsampled_width - 2;
                 col > 0; col--) {
                inptr0++;
                inptr1++;
                int thiscolsum = inptr1[0] * 3 + inptr0[0];
                int nextcolsum = inptr1[1] * 3 + inptr0[1];
                colsum = thiscolsum * 3 +
                         (inptr1[-1] * 3 + inptr0[-1]) + 8;
                *outptr++ = (JSAMPLE)(colsum >> 4);
                colsum = thiscolsum * 3 + nextcolsum + 7;
                *outptr++ = (JSAMPLE)(colsum >> 4);
            }
            inptr0++;
            inptr1++;
            colsum = inptr1[0] * 3 + inptr0[0];
            colsum = colsum * 3 + (inptr1[-1] * 3 + inptr0[-1]) + 8;
            *outptr++ = (JSAMPLE)(colsum >> 4);
            colsum = inptr1[0] * 3 + inptr0[0];
            colsum = colsum * 4 + 7;
            *outptr++ = (JSAMPLE)(colsum >> 4);
        }
    }
}

void h2v2_upsample(jpeg_decompress_struct* cinfo,
                          jpeg_component_info* compptr,
                          JSAMPARRAY input_data,
                          JSAMPARRAY* output_data_ptr) {  // 0x57157C
    // TERAMATI disasm (triase r6): seperti h2v1, batasnya
    // output_width, bukan downsampled_width. INFERENSI dari
    // A/B r8 (lebar ganjil 33): baris kedua hanya terisi
    // output_width byte pertama (kolom 33 baris-1 orig tetap
    // sentinel, baris-0 kolom 33 tertulis) -- baris-1 adalah
    // salinan output_width byte dari baris-0, bukan pasangan
    // per sampel.
    (void)compptr;
    JSAMPARRAY output_data = *output_data_ptr;
    for (int inrow = 0, outrow = 0;
         outrow < cinfo->max_v_samp_factor; inrow++, outrow += 2) {
        JSAMPLE* inptr = input_data[inrow];
        JSAMPLE* outptr0 = output_data[outrow];
        JSAMPLE* outend = outptr0 + cinfo->output_width;
        while (outptr0 < outend) {
            *outptr0++ = *inptr;
            *outptr0++ = *inptr++;
        }
        std::memcpy(output_data[outrow + 1], output_data[outrow],
                    cinfo->output_width);
    }
}

void int_upsample(jpeg_decompress_struct* cinfo,
                         jpeg_component_info* compptr,
                         JSAMPARRAY input_data,
                         JSAMPARRAY* output_data_ptr) {  // 0x5716D4
    // TERAMATI disasm (triase r6): memset h_expand per sampel
    // sampai outptr mencapai output_width (bukan output_width
    // sampel); salin baris v_expand-1 selebar output_width.
    my_upsampler* upsample =
        reinterpret_cast<my_upsampler*>(cinfo->upsample);
    int h_expand = upsample->h_expand[compptr->component_index];
    int v_expand = upsample->v_expand[compptr->component_index];
    JSAMPARRAY output_data = *output_data_ptr;
    for (int inrow = 0, outrow = 0;
         outrow < cinfo->max_v_samp_factor;
         inrow++, outrow += v_expand) {
        JSAMPLE* inptr = input_data[inrow];
        JSAMPLE* outptr = output_data[outrow];
        JSAMPLE* outend = outptr + cinfo->output_width;
        while (outptr < outend) {
            std::memset(outptr, *inptr++, (std::size_t)h_expand);
            outptr += h_expand;
        }
        if (v_expand > 1)
            jcopy_sample_rows(output_data, outrow, output_data,
                              outrow + 1, v_expand - 1,
                              cinfo->output_width);
    }
}

void jinit_upsampler(jpeg_decompress_struct* cinfo) {  // 0x570C90
    my_upsampler* upsample = static_cast<my_upsampler*>(
        cinfo->mem->alloc_small(reinterpret_cast<j_common_ptr>(cinfo), 1,
                                sizeof(my_upsampler)));
    cinfo->upsample = &upsample->pub;
    upsample->pub.start_pass = start_pass_upsample;
    upsample->pub.upsample = sep_upsample;
    upsample->pub.need_context_rows = 0;
    if (cinfo->CCIR601_sampling)
        Errexit(cinfo, 25);  // JERR_CCIR601_NOTIMPL
    boolean do_fancy = cinfo->do_fancy_upsampling &&
                       cinfo->min_DCT_scaled_size > 1;
    for (int ci = 0; ci < cinfo->num_components; ci++) {
        jpeg_component_info* compptr = &cinfo->comp_info[ci];
        int h_expand = (compptr->DCT_scaled_size *
                        compptr->h_samp_factor) /
                       cinfo->min_DCT_scaled_size;
        int v_expand = (compptr->DCT_scaled_size *
                        compptr->v_samp_factor) /
                       cinfo->min_DCT_scaled_size;
        upsample->row_expand[ci] = v_expand;
        if (!compptr->component_needed) {
            upsample->methods[ci] = noop_upsample;
        } else if (h_expand == cinfo->max_h_samp_factor &&
                   v_expand == cinfo->max_v_samp_factor) {
            upsample->methods[ci] = fullsize_upsample;
            continue;  // no color_buf allocation
        } else if (h_expand * 2 == cinfo->max_h_samp_factor &&
                   v_expand == cinfo->max_v_samp_factor) {
            // h2v1: fancy only if DCT_scaled_size > 2 (TERAMATI
            // unsigned compare against 2).
            upsample->methods[ci] =
                (do_fancy && (unsigned int)compptr->DCT_scaled_size > 2)
                    ? h2v1_fancy_upsample
                    : h2v1_upsample;
        } else if (h_expand * 2 == cinfo->max_h_samp_factor &&
                   v_expand * 2 == cinfo->max_v_samp_factor) {
            if (do_fancy && compptr->DCT_scaled_size >= 3) {
                upsample->methods[ci] = h2v2_fancy_upsample;
                upsample->pub.need_context_rows = 1;
            } else {
                upsample->methods[ci] = h2v2_upsample;
            }
        } else if (cinfo->max_h_samp_factor % h_expand == 0 &&
                   cinfo->max_v_samp_factor % v_expand == 0) {
            upsample->methods[ci] = int_upsample;
            upsample->h_expand[ci] =
                (UINT8)(cinfo->max_h_samp_factor / h_expand);
            upsample->v_expand[ci] =
                (UINT8)(cinfo->max_v_samp_factor / v_expand);
        } else {
            Errexit(cinfo, 38);  // JERR_FRACT_SAMPLE_NOTIMPL
        }
        upsample->color_buf[ci] = cinfo->mem->alloc_sarray(
            reinterpret_cast<j_common_ptr>(cinfo), 1,
            (JDIMENSION)jround_up((long)cinfo->output_width,
                                  (long)cinfo->max_h_samp_factor),
            (JDIMENSION)cinfo->max_v_samp_factor);
    }
}
