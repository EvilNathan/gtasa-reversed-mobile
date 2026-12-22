#include "L07Jpeg.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// L07 jpeg reimplementation; see L07Jpeg.h for status/labels.
//
// shortcut: INPUT_BYTE/INPUT_2BYTES below update src fields on
// every byte (upstream macro semantics); the original compiler
// cached next_input_byte/bytes_in_buffer in registers and only
// stored them back on success paths, so on a suspension return
// the original src state is stale where this version is current.
// Upgrade when a suspension-faithful test exists.

// ---- externals (other chunks, addresses TERAMATI) ----------------
// jpeg_natural_order @0x75AD40 (zigzag order table, GOT reloc).
extern const int32 jpeg_natural_order[64];
// JMEMSYS.C / JMEMNOBS.C equivalents (other jpeg chunks).
void* jpeg_get_small(jpeg_common_struct* cinfo,
                     std::size_t sizeofobject);   // 0x57376C
void jpeg_free_small(jpeg_common_struct* cinfo, void* object,
                     std::size_t sizeofobject);   // 0x573774
void* jpeg_get_large(jpeg_common_struct* cinfo,
                     std::size_t sizeofobject);   // 0x57377C
void jpeg_free_large(jpeg_common_struct* cinfo, void* object,
                     std::size_t sizeofobject);   // 0x573784
long jpeg_mem_available(jpeg_common_struct* cinfo,
                        long min_bytes_needed,
                        long max_bytes_needed,
                        long already_allocated);  // 0x57378C
void jpeg_open_backing_store(jpeg_common_struct* cinfo,
                             backing_store_info* info,
                             long total_bytes_needed); // 0x573794
long jpeg_mem_init(jpeg_common_struct* cinfo);    // 0x5737AC
void jpeg_mem_term(jpeg_common_struct* cinfo);    // 0x5737B4
void jzero_far(void* target, std::size_t bytestozero); // 0x57404C
// JCAPIMIN/JDAPIMIN/JCAPIstd etc. (other jpeg chunks).
jpeg_error_mgr* jpeg_std_error(jpeg_error_mgr* err); // 0x571A30
void jpeg_CreateCompress(jpeg_compress_struct* cinfo, int32 version,
                         std::size_t structsize);    // 0x5628DC
void jpeg_destroy_compress(jpeg_compress_struct* cinfo); // 0x5629D0
void jpeg_finish_compress(jpeg_compress_struct* cinfo);  // 0x562A6C
void jpeg_start_compress(jpeg_compress_struct* cinfo,
                         uint8 write_all_tables);    // 0x562DA8
uint32 jpeg_write_scanlines(jpeg_compress_struct* cinfo,
                            uint8** scanlines,
                            uint32 num_lines);       // 0x562E60
void jpeg_set_defaults(jpeg_compress_struct* cinfo); // 0x5695A8
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct* cinfo); // 0x569218
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct* cinfo);   // 0x569240
void jpeg_CreateDecompress(jpeg_decompress_struct* cinfo,
                           int32 version,
                           std::size_t structsize);  // 0x56B194
void jpeg_destroy_decompress(jpeg_decompress_struct* cinfo); // 0x56B294
int32 jpeg_read_header(jpeg_decompress_struct* cinfo,
                       uint8 require_image);         // 0x56B29C
uint8 jpeg_start_decompress(jpeg_decompress_struct* cinfo); // 0x56B750
uint32 jpeg_read_scanlines(jpeg_decompress_struct* cinfo,
                           uint8** scanlines,
                           uint32 num_lines);        // 0x56B88C
uint8 jpeg_finish_decompress(jpeg_decompress_struct* cinfo); // 0x56B660
// RenderWare / game (other TUs).
RwImage* RsGrabScreen(RwCamera* camera);             // 0x5D55C8
void RwImageDestroy(RwImage* image);                 // 0x270A50
uint8* RwRasterLock(RwRaster* raster, uint8 level,
                    int32 lock_mode);                // 0x272F18
void RwRasterUnlock(RwRaster* raster);               // 0x272954
struct RwRGBA;
uint32 RwRGBAToPixel(RwRGBA* rgba, int32 format);    // 0x271F94
// Gallery globals (jpeg.cpp / FrontEnd, addresses TERAMATI).
extern char** g_tmp_buffer;      // 0xC55B90
extern int32 g_tmp_buffer_size;  // 0xC55B98
extern int32 g_tmp_buffer_offset;// 0xC55B9C
extern uint8* pDst;              // 0xC55BA0
extern char FrontEndMenuManager[]; // 0xC1DE40, buffer ptr at +0x60

namespace {

// Error/trace emission: msg_code (and msg_parm) stored, then the
// error_mgr slot is called unconditionally (TERAMATI). If
// error_exit returns, execution continues on the fall-through
// path exactly as in the original.
template <typename Cinfo>
void ErrExit(Cinfo* cinfo, int32 code) {
    cinfo->err->msg_code = code;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename Cinfo>
void ErrExit1(Cinfo* cinfo, int32 code, int32 parm) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = parm;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename Cinfo>
void ErrExit2(Cinfo* cinfo, int32 code, int32 p0, int32 p1) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p0;
    cinfo->err->msg_parm.i[1] = p1;
    cinfo->err->error_exit(
        reinterpret_cast<jpeg_common_struct*>(cinfo));
}
template <typename Cinfo>
void TraceMs(Cinfo* cinfo, int32 level, int32 code) {
    cinfo->err->msg_code = code;
    cinfo->err->emit_message(
        reinterpret_cast<jpeg_common_struct*>(cinfo), level);
}
template <typename Cinfo>
void TraceMs1(Cinfo* cinfo, int32 level, int32 code, int32 p0) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p0;
    cinfo->err->emit_message(
        reinterpret_cast<jpeg_common_struct*>(cinfo), level);
}
template <typename Cinfo>
void TraceMs2(Cinfo* cinfo, int32 level, int32 code, int32 p0,
              int32 p1) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p0;
    cinfo->err->msg_parm.i[1] = p1;
    cinfo->err->emit_message(
        reinterpret_cast<jpeg_common_struct*>(cinfo), level);
}
template <typename Cinfo>
void TraceMs3(Cinfo* cinfo, int32 level, int32 code, int32 p0,
              int32 p1, int32 p2) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p0;
    cinfo->err->msg_parm.i[1] = p1;
    cinfo->err->msg_parm.i[2] = p2;
    cinfo->err->emit_message(
        reinterpret_cast<jpeg_common_struct*>(cinfo), level);
}
template <typename Cinfo>
void TraceMs4(Cinfo* cinfo, int32 level, int32 code, int32 p0,
              int32 p1, int32 p2, int32 p3) {
    cinfo->err->msg_code = code;
    cinfo->err->msg_parm.i[0] = p0;
    cinfo->err->msg_parm.i[1] = p1;
    cinfo->err->msg_parm.i[2] = p2;
    cinfo->err->msg_parm.i[3] = p3;
    cinfo->err->emit_message(
        reinterpret_cast<jpeg_common_struct*>(cinfo), level);
}

// emit_byte macro (JCMARKER.C): JERR_FILE_WRITE = 24.
inline void EmitByte(jpeg_compress_struct* cinfo, int32 val) {
    jpeg_destination_mgr* dest = cinfo->dest;
    *dest->next_output_byte++ = static_cast<uint8>(val);
    if (--dest->free_in_buffer == 0) {
        if (!dest->empty_output_buffer(cinfo))
            ErrExit(cinfo, 24);
    }
}
inline void Emit2Bytes(jpeg_compress_struct* cinfo, int32 val) {
    EmitByte(cinfo, (val >> 8) & 0xFF);
    EmitByte(cinfo, val & 0xFF);
}

// INPUT_BYTE macro (JDMARKER.C): FALSE on suspension.
inline bool InputByte(jpeg_decompress_struct* cinfo, int32& out) {
    jpeg_source_mgr* src = cinfo->src;
    if (src->bytes_in_buffer == 0) {
        if (!src->fill_input_buffer(cinfo))
            return false;
    }
    src->bytes_in_buffer--;
    out = *src->next_input_byte++;
    return true;
}
inline bool Input2Bytes(jpeg_decompress_struct* cinfo, int32& out) {
    int32 hi, lo;
    if (!InputByte(cinfo, hi) || !InputByte(cinfo, lo))
        return false;
    out = (hi << 8) + lo;
    return true;
}

} // namespace

// =================================================================
// JCMARKER.C
// =================================================================


static void write_marker_header(jpeg_compress_struct* cinfo, int32 marker,
                         uint32 datalen); // 0x5679C0
static void write_marker_byte(jpeg_compress_struct* cinfo,
                       int32 val);        // 0x567B7C
static int32 emit_dqt(jpeg_compress_struct* cinfo, int32 index); // 0x567BF4
static void emit_sof(jpeg_compress_struct* cinfo,
              JPEG_MARKER code);          // 0x567F1C
static void emit_dht(jpeg_compress_struct* cinfo, int32 index,
              uint8 is_ac);               // 0x56842C

// write_file_header 0x5661B4: SOI, JFIF APP0, Adobe APP14.
static void write_file_header(jpeg_compress_struct* cinfo) {
    my_marker_writer* marker =
        reinterpret_cast<my_marker_writer*>(cinfo->marker);
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_SOI);
    marker->restart_interval = 0;
    if (cinfo->write_JFIF_header) {
        EmitByte(cinfo, 0xFF);
        EmitByte(cinfo, M_APP0);
        Emit2Bytes(cinfo, 16); // length
        EmitByte(cinfo, 'J');
        EmitByte(cinfo, 'F');
        EmitByte(cinfo, 'I');
        EmitByte(cinfo, 'F');
        EmitByte(cinfo, 0);
        EmitByte(cinfo, cinfo->JFIF_major_version);
        EmitByte(cinfo, cinfo->JFIF_minor_version);
        EmitByte(cinfo, cinfo->density_unit);
        Emit2Bytes(cinfo, cinfo->X_density);
        Emit2Bytes(cinfo, cinfo->Y_density);
        EmitByte(cinfo, 0); // thumbnail width
        EmitByte(cinfo, 0); // thumbnail height
    }
    if (cinfo->write_Adobe_marker) {
        EmitByte(cinfo, 0xFF);
        EmitByte(cinfo, M_APP14);
        Emit2Bytes(cinfo, 14); // length
        EmitByte(cinfo, 'A');
        EmitByte(cinfo, 'd');
        EmitByte(cinfo, 'o');
        EmitByte(cinfo, 'b');
        EmitByte(cinfo, 'e');
        Emit2Bytes(cinfo, 100); // version
        Emit2Bytes(cinfo, 0);   // flags0
        Emit2Bytes(cinfo, 0);   // flags1
        // transform: YCCK -> 2, YCbCr -> 1, else 0 (TERAMATI).
        EmitByte(cinfo, cinfo->jpeg_color_space == JCS_YCCK ? 2
                        : cinfo->jpeg_color_space == JCS_YCBCR ? 1
                                                                : 0);
    }
}

// write_frame_header 0x566E68: DQTs, then SOF selection.
static void write_frame_header(jpeg_compress_struct* cinfo) {
    int32 prec = 0;
    for (int32 ci = 0; ci < cinfo->num_components; ci++)
        prec += emit_dqt(cinfo,
                         cinfo->comp_info[ci].quant_tbl_no);
    if (cinfo->arith_code) {
        emit_sof(cinfo, M_SOF9);
        return;
    }
    if (cinfo->progressive_mode) {
        emit_sof(cinfo, M_SOF2);
        return;
    }
    // Check for a non-baseline specification.
    bool is_baseline = true;
    if (cinfo->data_precision != 8)
        is_baseline = false;
    else {
        for (int32 ci = 0; ci < cinfo->num_components; ci++) {
            jpeg_component_info* comp = &cinfo->comp_info[ci];
            if (comp->dc_tbl_no > 1 || comp->ac_tbl_no > 1)
                is_baseline = false;
        }
    }
    if (prec && is_baseline)
        TraceMs(cinfo, 0, 75); // JWRN_16BIT_TABLES (level 0)
    emit_sof(cinfo, is_baseline ? M_SOF0 : M_SOF1);
}

// write_scan_header 0x566FA8: DHTs, DRI, SOS.
static void write_scan_header(jpeg_compress_struct* cinfo) {
    my_marker_writer* marker =
        reinterpret_cast<my_marker_writer*>(cinfo->marker);
    if (!cinfo->arith_code) {
        for (int32 ci = 0; ci < cinfo->comps_in_scan; ci++) {
            jpeg_component_info* comp = cinfo->cur_comp_info[ci];
            if (!cinfo->progressive_mode) {
                emit_dht(cinfo, comp->dc_tbl_no, 0);
                emit_dht(cinfo, comp->ac_tbl_no, 1);
            } else if (cinfo->Ss != 0) {
                emit_dht(cinfo, comp->ac_tbl_no, 1);
            } else if (cinfo->Ah == 0) {
                emit_dht(cinfo, comp->dc_tbl_no, 0);
            }
        }
    }
    // Emit DRI if required.
    if (cinfo->restart_interval != marker->restart_interval) {
        EmitByte(cinfo, 0xFF);
        EmitByte(cinfo, M_DRI);
        Emit2Bytes(cinfo, 4); // length
        Emit2Bytes(cinfo,
                   static_cast<int32>(cinfo->restart_interval));
        marker->restart_interval = cinfo->restart_interval;
    }
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_SOS);
    Emit2Bytes(cinfo, 2 * cinfo->comps_in_scan + 6); // length
    EmitByte(cinfo, cinfo->comps_in_scan);
    for (int32 ci = 0; ci < cinfo->comps_in_scan; ci++) {
        jpeg_component_info* comp = cinfo->cur_comp_info[ci];
        int32 td = comp->dc_tbl_no;
        int32 ta = comp->ac_tbl_no;
        if (cinfo->progressive_mode) {
            if (cinfo->Ss != 0) {
                td = 0;
            } else if (cinfo->Ah != 0) {
                // TERAMATI quirk: ta zeroed, td kept only for
                // arithmetic coding; Ss==0,Ah==0 keeps both.
                ta = 0;
                if (!cinfo->arith_code)
                    td = 0;
            }
        }
        EmitByte(cinfo, comp->component_id);
        EmitByte(cinfo, (td << 4) + ta);
    }
    EmitByte(cinfo, cinfo->Ss);
    EmitByte(cinfo, cinfo->Se);
    EmitByte(cinfo, (cinfo->Ah << 4) + cinfo->Al);
}

// write_file_trailer 0x567650: EOI.
static void write_file_trailer(jpeg_compress_struct* cinfo) {
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_EOI);
}

// write_tables_only 0x567724: SOI, all DQT/DHT, EOI.
static void write_tables_only(jpeg_compress_struct* cinfo) {
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_SOI);
    for (int32 i = 0; i < 4; i++) {
        if (cinfo->quant_tbl_ptrs[i] != nullptr)
            emit_dqt(cinfo, i);
    }
    if (!cinfo->arith_code) {
        for (int32 i = 0; i < 4; i++) {
            if (cinfo->dc_huff_tbl_ptrs[i] != nullptr)
                emit_dht(cinfo, i, 0);
            if (cinfo->ac_huff_tbl_ptrs[i] != nullptr)
                emit_dht(cinfo, i, 1);
        }
    }
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_EOI);
}

// write_marker_header 0x5679C0. JERR_BAD_LENGTH = 11 (no parm).
static void write_marker_header(jpeg_compress_struct* cinfo, int32 marker,
                         uint32 datalen) {
    if (datalen >= 0xFFFE)
        ErrExit(cinfo, 11);
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, marker);
    Emit2Bytes(cinfo, static_cast<int32>(datalen + 2));
}

// write_marker_byte 0x567B7C.
static void write_marker_byte(jpeg_compress_struct* cinfo, int32 val) {
    EmitByte(cinfo, val);
}

// emit_dqt 0x567BF4: returns prec (0 = 8-bit, 1 = 16-bit),
// computed before the sent_table check (TERAMATI).
static int32 emit_dqt(jpeg_compress_struct* cinfo, int32 index) {
    JQUANT_TBL* qtbl = cinfo->quant_tbl_ptrs[index];
    if (qtbl == nullptr)
        ErrExit1(cinfo, 52, index); // JERR_NO_QUANT_TABLE
    int32 prec = 0;
    for (int32 i = 0; i < 64; i++) {
        if (qtbl->quantval[i] > 0xFF)
            prec = 1;
    }
    if (!qtbl->sent_table) {
        EmitByte(cinfo, 0xFF);
        EmitByte(cinfo, M_DQT);
        Emit2Bytes(cinfo, prec ? 0x83 : 0x43); // length
        EmitByte(cinfo, index + (prec << 4));
        for (int32 i = 0; i < 64; i++) {
            int32 qval = qtbl->quantval[jpeg_natural_order[i]];
            if (prec)
                EmitByte(cinfo, qval >> 8);
            EmitByte(cinfo, qval);
        }
        qtbl->sent_table = 1;
    }
    return prec;
}

// emit_sof 0x567F1C. JERR_IMAGE_TOO_BIG = 41, parm 0xFFFF.
static void emit_sof(jpeg_compress_struct* cinfo, JPEG_MARKER code) {
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, code);
    Emit2Bytes(cinfo, 3 * cinfo->num_components + 8); // length
    if (cinfo->image_height > 0xFFFF ||
        cinfo->image_width > 0xFFFF)
        ErrExit1(cinfo, 41, 0xFFFF);
    EmitByte(cinfo, cinfo->data_precision);
    Emit2Bytes(cinfo, static_cast<int32>(cinfo->image_height));
    Emit2Bytes(cinfo, static_cast<int32>(cinfo->image_width));
    EmitByte(cinfo, cinfo->num_components);
    for (int32 ci = 0; ci < cinfo->num_components; ci++) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        EmitByte(cinfo, comp->component_id);
        EmitByte(cinfo, (comp->h_samp_factor << 4) +
                            comp->v_samp_factor);
        EmitByte(cinfo, comp->quant_tbl_no);
    }
}

// emit_dht 0x56842C. JERR_NO_HUFF_TABLE = 50.
static void emit_dht(jpeg_compress_struct* cinfo, int32 index,
              uint8 is_ac) {
    JHUFF_TBL* htbl = is_ac ? cinfo->ac_huff_tbl_ptrs[index]
                            : cinfo->dc_huff_tbl_ptrs[index];
    if (htbl == nullptr)
        ErrExit1(cinfo, 50, index + (is_ac ? 0x10 : 0));
    if (htbl->sent_table)
        return;
    EmitByte(cinfo, 0xFF);
    EmitByte(cinfo, M_DHT);
    int32 length = 0;
    for (int32 i = 1; i <= 16; i++)
        length += htbl->bits[i];
    Emit2Bytes(cinfo, length + 0x13); // length
    EmitByte(cinfo, index + (is_ac ? 0x10 : 0));
    for (int32 i = 1; i <= 16; i++)
        EmitByte(cinfo, htbl->bits[i]);
    for (int32 i = 0; i < length; i++)
        EmitByte(cinfo, htbl->huffval[i]);
    htbl->sent_table = 1;
}


// jinit_marker_writer 0x566128: pool JPOOL_IMAGE (1), size 0x40.
void jinit_marker_writer(jpeg_compress_struct* cinfo) {
    my_marker_writer* marker = reinterpret_cast<my_marker_writer*>(
        cinfo->mem->alloc_small(
            reinterpret_cast<jpeg_common_struct*>(cinfo), 1,
            sizeof(my_marker_writer)));
    cinfo->marker = &marker->pub;
    marker->pub.write_file_header = write_file_header;
    marker->pub.write_frame_header = write_frame_header;
    marker->pub.write_scan_header = write_scan_header;
    marker->pub.write_file_trailer = write_file_trailer;
    marker->pub.write_tables_only = write_tables_only;
    marker->pub.write_marker_header = write_marker_header;
    marker->pub.write_marker_byte = write_marker_byte;
    marker->restart_interval = 0;
}

// =================================================================
// JDMARKER.C
// =================================================================


static uint8 next_marker(jpeg_decompress_struct* cinfo);   // 0x56E9EC
static void reset_marker_reader(jpeg_decompress_struct* cinfo); // 0x56EBCC
static int32 read_markers(jpeg_decompress_struct* cinfo);   // 0x56EBEC
static uint8 read_restart_marker(jpeg_decompress_struct* cinfo); // 0x56F9B4
static uint8 skip_variable(jpeg_decompress_struct* cinfo);  // 0x56FA70
static uint8 get_interesting_appn(jpeg_decompress_struct* cinfo); // 0x56FB6C
static uint8 get_sof(jpeg_decompress_struct* cinfo, uint8 is_prog,
              uint8 is_arith);                       // 0x570074

// next_marker 0x56E9EC: scan to next marker, set unread_marker.
// JWRN_HIT_MARKER = 116 (WARNMS2, level -1).
static __attribute__((used, noinline)) uint8 next_marker(
    jpeg_decompress_struct* cinfo) { // exact _ZL11next_marker... symbol; used/noinline stops inlining it away
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    int32 c;
    for (;;) {
        if (!InputByte(cinfo, c))
            return 0;
        if (c != 0xFF) {
            marker->pub.discarded_bytes++;
            continue;
        }
        do {
            if (!InputByte(cinfo, c))
                return 0;
        } while (c == 0xFF);
        if (c == 0) { // FF/00: stuffed zero, discard both
            marker->pub.discarded_bytes += 2;
            continue;
        }
        break;
    }
    if (marker->pub.discarded_bytes != 0) {
        TraceMs2(cinfo, -1, 116, marker->pub.discarded_bytes, c);
        marker->pub.discarded_bytes = 0;
    }
    cinfo->unread_marker = c;
    return 1;
}

// reset_marker_reader 0x56EBCC.
static void reset_marker_reader(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    cinfo->comp_info = nullptr;
    cinfo->input_scan_number = 0;
    cinfo->unread_marker = 0;
    marker->pub.saw_SOI = 0;
    marker->pub.saw_SOF = 0;
    marker->pub.discarded_bytes = 0;
    marker->cur_marker = nullptr;
}

// read_restart_marker 0x56F9B4. JTRC_RST = 98 (level 3).
static uint8 read_restart_marker(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    if (cinfo->unread_marker == 0) {
        if (!next_marker(cinfo))
            return 0;
    }
    if (cinfo->unread_marker ==
        M_RST0 + marker->pub.next_restart_num) {
        TraceMs1(cinfo, 3, 98, marker->pub.next_restart_num);
        cinfo->unread_marker = 0;
    } else {
        if (!cinfo->src->resync_to_restart(
                cinfo, marker->pub.next_restart_num))
            return 0;
    }
    marker->pub.next_restart_num =
        (marker->pub.next_restart_num + 1) & 7;
    return 1;
}

// skip_variable 0x56FA70. JTRC_MISC_MARKER = 91 (level 1).
static uint8 skip_variable(jpeg_decompress_struct* cinfo) {
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    TraceMs2(cinfo, 1, 91, cinfo->unread_marker, length - 2);
    if (length >= 3)
        cinfo->src->skip_input_data(cinfo, length - 2);
    return 1;
}

// get_interesting_appn 0x56FB6C: JFIF APP0 / Adobe APP14.
static uint8 get_interesting_appn(jpeg_decompress_struct* cinfo) {
    uint8 b[14];
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    int32 toread = length - 2;
    if (toread < 0)
        toread = 0;
    if (length > 15)
        toread = 14;
    for (int32 i = 0; i < toread; i++) {
        int32 c;
        if (!InputByte(cinfo, c))
            return 0;
        b[i] = static_cast<uint8>(c);
    }
    if (cinfo->unread_marker == M_APP0) {
        if (toread >= 14 && b[0] == 'J' && b[1] == 'F' &&
            b[2] == 'I' && b[3] == 'F' && b[4] == 0) {
            cinfo->saw_JFIF_marker = 1;
            cinfo->JFIF_major_version = b[5];
            cinfo->JFIF_minor_version = b[6];
            cinfo->density_unit = b[7];
            cinfo->X_density = (b[8] << 8) + b[9];
            cinfo->Y_density = (b[10] << 8) + b[11];
            if (cinfo->JFIF_major_version != 1)
                TraceMs2(cinfo, -1, 119, cinfo->JFIF_major_version,
                         cinfo->JFIF_minor_version); // JWRN_JFIF_VERSION
            // JTRC_JFIF = 87 (level 1), 5 parms.
            cinfo->err->msg_code = 87;
            cinfo->err->msg_parm.i[0] = cinfo->JFIF_major_version;
            cinfo->err->msg_parm.i[1] = cinfo->JFIF_minor_version;
            cinfo->err->msg_parm.i[2] = cinfo->X_density;
            cinfo->err->msg_parm.i[3] = cinfo->Y_density;
            cinfo->err->msg_parm.i[4] = cinfo->density_unit;
            cinfo->err->emit_message(
                reinterpret_cast<jpeg_common_struct*>(cinfo), 1);
            if (b[12] != 0 || b[13] != 0)
                TraceMs2(cinfo, 1, 90, b[12], b[13]);
            if (length - 16 != 3 * b[12] * b[13])
                TraceMs1(cinfo, 1, 88, length - 16);
        } else if (toread >= 6 && b[0] == 'J' && b[1] == 'F' &&
                   b[2] == 'X' && b[3] == 'X' && b[4] == 0) {
            // JFXX extension; codes TERAMATI.
            switch (b[5]) {
            case 0x10: TraceMs1(cinfo, 1, 108, length - 2); break;
            case 0x11: TraceMs1(cinfo, 1, 109, length - 2); break;
            case 0x13: TraceMs1(cinfo, 1, 110, length - 2); break;
            default:
                TraceMs2(cinfo, 1, 89, b[5], length - 2);
                break;
            }
        } else {
            TraceMs1(cinfo, 1, 77, length - 2); // JTRC_APP0
        }
    } else if (cinfo->unread_marker == M_APP14) {
        if (toread >= 12 && b[0] == 'A' && b[1] == 'd' &&
            b[2] == 'o' && b[3] == 'b' && b[4] == 'e') {
            // JTRC_ADOBE = 76 (level 1): version words + transform.
            cinfo->err->msg_code = 76;
            cinfo->err->msg_parm.i[0] = (b[5] << 8) + b[6];
            cinfo->err->msg_parm.i[1] = (b[7] << 8) + b[8];
            cinfo->err->msg_parm.i[2] = (b[9] << 8) + b[10];
            cinfo->err->msg_parm.i[3] = b[11];
            cinfo->err->emit_message(
                reinterpret_cast<jpeg_common_struct*>(cinfo), 1);
            cinfo->saw_Adobe_marker = 1;
            cinfo->Adobe_transform = b[11];
        } else {
            TraceMs1(cinfo, 1, 78, length - 2); // JTRC_APP14
        }
    } else {
        // JERR_UNKNOWN_MARKER = 68.
        ErrExit1(cinfo, 68, cinfo->unread_marker);
    }
    int32 skip = (length - 2) - toread;
    if (skip >= 1)
        cinfo->src->skip_input_data(cinfo, skip);
    return 1;
}

// get_sof 0x570074.
static uint8 get_sof(jpeg_decompress_struct* cinfo, uint8 is_prog,
              uint8 is_arith) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    cinfo->progressive_mode = is_prog;
    cinfo->arith_code = is_arith;
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    int32 c;
    if (!InputByte(cinfo, c))
        return 0;
    cinfo->data_precision = c;
    int32 height, width;
    if (!Input2Bytes(cinfo, height))
        return 0;
    cinfo->image_height = static_cast<uint32>(height);
    if (!Input2Bytes(cinfo, width))
        return 0;
    cinfo->image_width = static_cast<uint32>(width);
    // Peek at num_components without consuming it yet in the
    // original; net effect identical here.
    if (!InputByte(cinfo, c))
        return 0;
    cinfo->num_components = c;
    // JTRC_SOF = 100 (level 1), 4 parms.
    TraceMs4(cinfo, 1, 100, cinfo->unread_marker,
             static_cast<int32>(cinfo->image_width),
             static_cast<int32>(cinfo->image_height),
             cinfo->num_components);
    if (marker->pub.saw_SOF)
        ErrExit(cinfo, 58); // JERR_SOF_DUPLICATE
    if (cinfo->image_height == 0 || cinfo->image_width == 0 ||
        cinfo->num_components <= 0)
        ErrExit(cinfo, 32); // JERR_EMPTY_IMAGE
    length -= 8;
    if (length != cinfo->num_components * 3)
        ErrExit(cinfo, 11); // JERR_BAD_LENGTH
    if (cinfo->comp_info == nullptr) {
        cinfo->comp_info =
            reinterpret_cast<jpeg_component_info*>(
                cinfo->mem->alloc_small(
                    reinterpret_cast<jpeg_common_struct*>(cinfo),
                    1, cinfo->num_components *
                           sizeof(jpeg_component_info)));
    }
    for (int32 ci = 0; ci < cinfo->num_components; ci++) {
        jpeg_component_info* comp = &cinfo->comp_info[ci];
        comp->component_index = ci;
        if (!InputByte(cinfo, c))
            return 0;
        comp->component_id = c;
        if (!InputByte(cinfo, c))
            return 0;
        comp->h_samp_factor = (c >> 4) & 15;
        comp->v_samp_factor = c & 15;
        if (!InputByte(cinfo, c))
            return 0;
        comp->quant_tbl_no = c;
        // JTRC_SOF_COMPONENT = 101 (level 1).
        TraceMs4(cinfo, 1, 101, comp->component_id,
                 comp->h_samp_factor, comp->v_samp_factor,
                 comp->quant_tbl_no);
    }
    marker->pub.saw_SOF = 1;
    return 1;
}

// get_soi inlined in read_markers at 0x56EC9C.
static void get_soi(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    TraceMs(cinfo, 1, 102); // JTRC_SOI
    if (marker->pub.saw_SOI)
        ErrExit(cinfo, 61); // JERR_SOI_DUPLICATE
    for (int32 i = 0; i < 16; i++) {
        cinfo->arith_dc_L[i] = 0;
        cinfo->arith_dc_U[i] = 1;
        cinfo->arith_ac_K[i] = 5;
    }
    cinfo->restart_interval = 0;
    cinfo->jpeg_color_space = JCS_UNKNOWN;
    cinfo->CCIR601_sampling = 0;
    cinfo->saw_JFIF_marker = 0;
    cinfo->JFIF_major_version = 1;
    cinfo->JFIF_minor_version = 1;
    cinfo->density_unit = 0;
    cinfo->X_density = 1;
    cinfo->Y_density = 1;
    cinfo->saw_Adobe_marker = 0;
    cinfo->Adobe_transform = 0;
    marker->pub.saw_SOI = 1;
}

// get_dht inlined in read_markers at 0x56F36C.
static uint8 get_dht(jpeg_decompress_struct* cinfo) {
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    length -= 2;
    for (;;) {
        if (length < 17)
            break;
        int32 index;
        if (!InputByte(cinfo, index))
            return 0;
        TraceMs1(cinfo, 1, 80, index); // JTRC_DHT
        uint8 bits[17];
        bits[0] = 0;
        int32 count = 0;
        for (int32 i = 1; i <= 16; i++) {
            int32 c;
            if (!InputByte(cinfo, c))
                return 0;
            bits[i] = static_cast<uint8>(c);
            count += c;
        }
        // JTRC_HUFFBITS = 86 (level 2), twice.
        cinfo->err->msg_code = 86;
        for (int32 i = 0; i < 8; i++)
            cinfo->err->msg_parm.i[i] = bits[i + 1];
        cinfo->err->emit_message(
            reinterpret_cast<jpeg_common_struct*>(cinfo), 2);
        cinfo->err->msg_code = 86;
        for (int32 i = 0; i < 8; i++)
            cinfo->err->msg_parm.i[i] = bits[i + 9];
        cinfo->err->emit_message(
            reinterpret_cast<jpeg_common_struct*>(cinfo), 2);
        length -= 1 + 16;
        if (count > 256 || length < count)
            ErrExit(cinfo, 8); // JERR_BAD_HUFF_TABLE
        uint8 huffval[256];
        for (int32 i = 0; i < count; i++) {
            int32 c;
            if (!InputByte(cinfo, c))
                return 0;
            huffval[i] = static_cast<uint8>(c);
        }
        bool is_ac = (index & 0x10) != 0;
        if (is_ac)
            index -= 0x10;
        if (index >= 4)
            ErrExit1(cinfo, 30, index); // JERR_DHT_INDEX
        JHUFF_TBL** htblptr = is_ac
            ? &cinfo->ac_huff_tbl_ptrs[index]
            : &cinfo->dc_huff_tbl_ptrs[index];
        // Batch65 TERAMATI disasm 0x56f5f4: cbnz melewati
        // alloc bila slot sudah terisi; tabel lama dipakai
        // ulang (bits/huffval ditimpa), bukan alloc baru.
        if (*htblptr == nullptr)
            *htblptr = jpeg_alloc_huff_table(
                reinterpret_cast<jpeg_common_struct*>(cinfo));
        std::memcpy((*htblptr)->bits, bits, sizeof(bits));
        std::memcpy((*htblptr)->huffval, huffval, 256);
        length -= count;
        if (length <= 16)
            break;
    }
    if (length != 0)
        ErrExit(cinfo, 11); // JERR_BAD_LENGTH
    return 1;
}

// get_dqt inlined in read_markers at 0x56ED98.
static uint8 get_dqt(jpeg_decompress_struct* cinfo) {
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    length -= 2;
    while (length >= 1) {
        int32 c;
        if (!InputByte(cinfo, c))
            return 0;
        int32 index = c & 0x0F;
        int32 prec = (c >> 4) & 0x0F;
        TraceMs2(cinfo, 1, 81, index, prec); // JTRC_DQT
        if (index >= 4)
            ErrExit1(cinfo, 31, index); // JERR_DQT_INDEX
        if (cinfo->quant_tbl_ptrs[index] == nullptr) {
            cinfo->quant_tbl_ptrs[index] = jpeg_alloc_quant_table(
                reinterpret_cast<jpeg_common_struct*>(cinfo));
        }
        JQUANT_TBL* qtbl = cinfo->quant_tbl_ptrs[index];
        for (int32 i = 0; i < 64; i++) {
            int32 qval;
            if (prec) {
                if (!Input2Bytes(cinfo, qval))
                    return 0;
            } else {
                if (!InputByte(cinfo, qval))
                    return 0;
            }
            qtbl->quantval[jpeg_natural_order[i]] =
                static_cast<uint16>(qval);
        }
        if (cinfo->err->trace_level > 1) {
            for (int32 i = 0; i < 64; i += 8) {
                // JTRC_QUANTVALS = 93 (level 2), 8 parms.
                cinfo->err->msg_code = 93;
                for (int32 j = 0; j < 8; j++)
                    cinfo->err->msg_parm.i[j] =
                        qtbl->quantval[i + j];
                cinfo->err->emit_message(
                    reinterpret_cast<jpeg_common_struct*>(cinfo),
                    2);
            }
        }
        length -= prec ? 129 : 65;
    }
    if (length != 0)
        ErrExit(cinfo, 11); // JERR_BAD_LENGTH
    return 1;
}

// get_dri inlined in read_markers at 0x56F028.
static uint8 get_dri(jpeg_decompress_struct* cinfo) {
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    if (length != 4)
        ErrExit(cinfo, 11); // JERR_BAD_LENGTH
    int32 interval;
    if (!Input2Bytes(cinfo, interval))
        return 0;
    TraceMs1(cinfo, 1, 82, interval); // JTRC_DRI
    cinfo->restart_interval = static_cast<uint32>(interval);
    return 1;
}

// get_sos inlined in read_markers at 0x56F668.
static uint8 get_sos(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    if (!marker->pub.saw_SOF)
        ErrExit(cinfo, 62); // JERR_SOS_NO_SOF
    int32 length;
    if (!Input2Bytes(cinfo, length))
        return 0;
    int32 c;
    if (!InputByte(cinfo, c))
        return 0;
    TraceMs1(cinfo, 1, 103, c); // JTRC_SOS
    if (c < 1 || c > 4 || length != 2 * c + 6)
        ErrExit(cinfo, 11); // JERR_BAD_LENGTH
    cinfo->comps_in_scan = c;
    for (int32 ci = 0; ci < cinfo->comps_in_scan; ci++) {
        int32 id;
        if (!InputByte(cinfo, id))
            return 0;
        int32 tbl;
        if (!InputByte(cinfo, tbl))
            return 0;
        jpeg_component_info* comp = nullptr;
        for (int32 i = 0; i < cinfo->num_components; i++) {
            if (cinfo->comp_info[i].component_id == id) {
                comp = &cinfo->comp_info[i];
                break;
            }
        }
        if (comp == nullptr)
            ErrExit1(cinfo, 5, id); // JERR_BAD_COMPONENT_ID
        cinfo->cur_comp_info[ci] = comp;
        comp->dc_tbl_no = (tbl >> 4) & 15;
        comp->ac_tbl_no = tbl & 15;
        TraceMs3(cinfo, 1, 104, id, comp->dc_tbl_no,
                 comp->ac_tbl_no); // JTRC_SOS_COMPONENT
    }
    int32 Ss, Se, AhAl;
    if (!InputByte(cinfo, Ss) || !InputByte(cinfo, Se) ||
        !InputByte(cinfo, AhAl))
        return 0;
    cinfo->Ss = Ss;
    cinfo->Se = Se;
    cinfo->Ah = (AhAl >> 4) & 15;
    cinfo->Al = AhAl & 15;
    TraceMs4(cinfo, 1, 105, cinfo->Ss, cinfo->Se, cinfo->Ah,
             cinfo->Al); // JTRC_SOS_PARAMS
    marker->pub.next_restart_num = 0;
    cinfo->input_scan_number++;
    return 1;
}

// read_markers 0x56EBEC: returns 1 = reached SOS, 2 = reached
// EOI, 0 = suspended. Switch mapping from the jump table at
// 0x75A8B0 (TERAMATI).
static int32 read_markers(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    for (;;) {
        if (cinfo->unread_marker == 0) {
            if (marker->pub.saw_SOI) {
                if (!next_marker(cinfo))
                    return 0;
            } else {
                // First marker must be SOI, read directly.
                int32 c1, c2;
                if (!InputByte(cinfo, c1) ||
                    !InputByte(cinfo, c2))
                    return 0;
                if (c1 != 0xFF || c2 != M_SOI)
                    ErrExit2(cinfo, 53, c1, c2); // JERR_NO_SOI
                cinfo->unread_marker = c2;
            }
        }
        switch (cinfo->unread_marker) {
        case M_SOI:
            get_soi(cinfo);
            break;
        case M_SOF0:
        case M_SOF1:
            if (!get_sof(cinfo, 0, 0))
                return 0;
            break;
        case M_SOF2:
            if (!get_sof(cinfo, 1, 0))
                return 0;
            break;
        case M_SOF9:
            if (!get_sof(cinfo, 0, 1))
                return 0;
            break;
        case M_SOF10:
            if (!get_sof(cinfo, 1, 1))
                return 0;
            break;
        case M_SOF3:
        case M_SOF5:
        case M_SOF6:
        case M_SOF7:
        case M_SOF11:
        case M_SOF13:
        case M_SOF14:
        case M_SOF15:
            ErrExit1(cinfo, 60, cinfo->unread_marker);
            break;
        case M_DHT:
            if (!get_dht(cinfo))
                return 0;
            break;
        case M_DQT:
            if (!get_dqt(cinfo))
                return 0;
            break;
        case M_DRI:
            if (!get_dri(cinfo))
                return 0;
            break;
        case M_SOS:
            if (!get_sos(cinfo))
                return 0;
            cinfo->unread_marker = 0;
            return 1; // JPEG_REACHED_SOS
        case M_EOI:
            TraceMs(cinfo, 1, 85); // JTRC_EOI
            cinfo->unread_marker = 0;
            return 2; // JPEG_REACHED_EOI
        case M_DAC:
        case M_DNL:
            // TERAMATI: skipped, no arithmetic-table parsing.
            if (!skip_variable(cinfo))
                return 0;
            break;
        case M_TEM:
        case M_RST0:
        case M_RST1:
        case M_RST2:
        case M_RST3:
        case M_RST4:
        case M_RST5:
        case M_RST6:
        case M_RST7:
            TraceMs1(cinfo, 1, 92, cinfo->unread_marker);
            break;
        case M_COM:
            if (!marker->process_COM(cinfo))
                return 0;
            break;
        default:
            if (cinfo->unread_marker >= M_APP0 &&
                cinfo->unread_marker <= M_APP15) {
                if (!marker->process_APPn[cinfo->unread_marker -
                                          M_APP0](cinfo))
                    return 0;
            } else {
                ErrExit1(cinfo, 68, cinfo->unread_marker);
            }
            break;
        }
        cinfo->unread_marker = 0;
    }
}


// jpeg_resync_to_restart 0x56E880. JWRN_MUST_RESYNC = 121
// (level -1), JTRC_RECOVERY_ACTION = 97 (level 4).
uint8 jpeg_resync_to_restart(jpeg_decompress_struct* cinfo,
                             int32 desired) {
    TraceMs2(cinfo, -1, 121, cinfo->unread_marker, desired);
    for (;;) {
        int32 action;
        int32 marker = cinfo->unread_marker;
        if (marker < M_SOF0) {
            action = 2; // ignore it
        } else if ((marker & ~7) != M_RST0) {
            action = 3; // give up
        } else if (marker == M_RST0 + ((desired + 1) & 7) ||
                   marker == M_RST0 + ((desired + 2) & 7)) {
            action = 3; // TERAMATI table, see header
        } else if (marker == M_RST0 + ((desired - 2) & 7) ||
                   marker == M_RST0 + ((desired - 1) & 7)) {
            action = 2;
        } else {
            action = 1; // eat it and continue
        }
        TraceMs2(cinfo, 4, 97, marker, action);
        switch (action) {
        case 1:
            cinfo->unread_marker = 0;
            return 1;
        case 2:
            if (!next_marker(cinfo))
                return 0;
            break;
        default: // 3
            return 1;
        }
    }
}

// jinit_marker_reader 0x56EB0C: pool JPOOL_PERMANENT (0),
// size 0x108.
void jinit_marker_reader(jpeg_decompress_struct* cinfo) {
    my_marker_reader* marker = reinterpret_cast<my_marker_reader*>(
        cinfo->mem->alloc_small(
            reinterpret_cast<jpeg_common_struct*>(cinfo), 0,
            sizeof(my_marker_reader)));
    cinfo->marker = &marker->pub;
    marker->pub.reset_marker_reader = reset_marker_reader;
    marker->pub.read_markers = read_markers;
    marker->pub.read_restart_marker = read_restart_marker;
    marker->process_COM = skip_variable;
    for (int32 i = 0; i < 16; i++)
        marker->process_APPn[i] = skip_variable;
    marker->process_APPn[0] = get_interesting_appn;
    marker->process_APPn[14] = get_interesting_appn;
    marker->length_limit_COM = 0;
    for (int32 i = 0; i < 16; i++)
        marker->length_limit_APPn[i] = 0;
    reset_marker_reader(cinfo);
}

// jpeg_set_marker_processor 0x570024. JERR_UNKNOWN_MARKER = 68.
void jpeg_set_marker_processor(
    jpeg_decompress_struct* cinfo, int32 marker_code,
    uint8 (*routine)(jpeg_decompress_struct* cinfo)) {
    my_marker_reader* marker =
        reinterpret_cast<my_marker_reader*>(cinfo->marker);
    if (marker_code == M_COM) {
        marker->process_COM = routine;
    } else if ((marker_code & ~0x0F) == M_APP0) {
        marker->process_APPn[marker_code - M_APP0] = routine;
    } else {
        ErrExit1(cinfo, 68, marker_code);
    }
}

// =================================================================
// JMEMMGR.C
// =================================================================


constexpr int32 NUM_POOLS = 2;
constexpr long MAX_ALLOC_CHUNK = 1000000000L;
// Size limits TERAMATI: alloc_small rejects > MAX-24,
// alloc_large/alloc_sarray reject >= MAX-23.
constexpr std::size_t ALLOC_SMALL_MAX = 999999976;
constexpr std::size_t ALLOC_LARGE_MAX = 999999977;
// Pool slop tables at 0x75AD20 / 0x75AD30 (TERAMATI values).
constexpr long first_pool_slop[NUM_POOLS] = {1600, 16000};
constexpr long extra_pool_slop[NUM_POOLS] = {0, 5000};

inline std::size_t AlignSize(std::size_t size) {
    return (size + 7) & ~std::size_t(7);
}
inline my_memory_mgr* Mem(jpeg_common_struct* cinfo) {
    return reinterpret_cast<my_memory_mgr*>(cinfo->mem);
}
inline void CheckPool(jpeg_common_struct* cinfo, int32 pool_id) {
    if (static_cast<uint32>(pool_id) >= NUM_POOLS)
        ErrExit1(cinfo, 14, pool_id); // JERR_BAD_POOL_ID
}

// alloc_small 0x572300.
static void* alloc_small(jpeg_common_struct* cinfo, int32 pool_id,
                  std::size_t sizeofobject) {
    my_memory_mgr* mem = Mem(cinfo);
    if (sizeofobject > ALLOC_SMALL_MAX)
        ErrExit1(cinfo, 54, 1); // JERR_OUT_OF_MEMORY
    sizeofobject = AlignSize(sizeofobject);
    CheckPool(cinfo, pool_id);
    // Search the pool list for a chunk with enough space.
    pool_hdr* hdr = mem->small_list[pool_id];
    pool_hdr* prev = nullptr;
    while (hdr != nullptr && hdr->bytes_left < sizeofobject) {
        prev = hdr;
        hdr = hdr->next;
    }
    if (hdr == nullptr) {
        // Need a new pool chunk.
        std::size_t minsize = sizeof(pool_hdr) + sizeofobject;
        std::size_t slop = static_cast<std::size_t>(
            prev == nullptr ? first_pool_slop[pool_id]
                            : extra_pool_slop[pool_id]);
        if (slop > ALLOC_SMALL_MAX - sizeofobject)
            slop = ALLOC_SMALL_MAX - sizeofobject;
        void* chunk;
        for (;;) {
            chunk = jpeg_get_small(cinfo, minsize + slop);
            if (chunk != nullptr)
                break;
            if (slop <= 99)
                ErrExit1(cinfo, 54, 2); // JERR_OUT_OF_MEMORY
            slop /= 2;
        }
        mem->total_space_allocated +=
            static_cast<long>(minsize + slop);
        hdr = reinterpret_cast<pool_hdr*>(chunk);
        hdr->next = nullptr;
        hdr->bytes_used = 0;
        hdr->bytes_left = slop + sizeofobject;
        if (prev == nullptr)
            mem->small_list[pool_id] = hdr;
        else
            prev->next = hdr;
    }
    void* result = reinterpret_cast<uint8*>(hdr) +
                   sizeof(pool_hdr) + hdr->bytes_used;
    hdr->bytes_used += sizeofobject;
    hdr->bytes_left -= sizeofobject;
    return result;
}

// alloc_large 0x5724C0.
static void* alloc_large(jpeg_common_struct* cinfo, int32 pool_id,
                  std::size_t sizeofobject) {
    my_memory_mgr* mem = Mem(cinfo);
    if (sizeofobject >= ALLOC_LARGE_MAX)
        ErrExit1(cinfo, 54, 3); // JERR_OUT_OF_MEMORY
    sizeofobject = AlignSize(sizeofobject);
    CheckPool(cinfo, pool_id);
    std::size_t minsize = sizeof(pool_hdr) + sizeofobject;
    void* chunk = jpeg_get_large(cinfo, minsize);
    if (chunk == nullptr)
        ErrExit1(cinfo, 54, 4); // JERR_OUT_OF_MEMORY
    mem->total_space_allocated += static_cast<long>(minsize);
    pool_hdr* hdr = reinterpret_cast<pool_hdr*>(chunk);
    hdr->next = mem->large_list[pool_id];
    hdr->bytes_used = sizeofobject;
    hdr->bytes_left = 0;
    mem->large_list[pool_id] = hdr;
    return reinterpret_cast<uint8*>(hdr) + sizeof(pool_hdr);
}

// alloc_sarray 0x5725D8.
static uint8** alloc_sarray(jpeg_common_struct* cinfo, int32 pool_id,
                     uint32 samplesperrow, uint32 numrows) {
    my_memory_mgr* mem = Mem(cinfo);
    if (samplesperrow >= ALLOC_LARGE_MAX)
        ErrExit(cinfo, 70); // JERR_WIDTH_OVERFLOW
    // arm64 udiv by zero yields 0 (TERAMATI behavior preserved).
    uint32 rowsperchunk = samplesperrow == 0
        ? 0
        : static_cast<uint32>(ALLOC_SMALL_MAX / samplesperrow);
    if (rowsperchunk > numrows)
        rowsperchunk = numrows;
    mem->last_rowsperchunk = rowsperchunk;
    uint8** result = reinterpret_cast<uint8**>(alloc_small(
        cinfo, pool_id, numrows * sizeof(uint8*)));
    uint32 currow = 0;
    while (currow < numrows) {
        uint32 thischunkrows = rowsperchunk;
        if (thischunkrows > numrows - currow)
            thischunkrows = numrows - currow;
        uint8* workspace = reinterpret_cast<uint8*>(alloc_large(
            cinfo, pool_id,
            static_cast<std::size_t>(thischunkrows) *
                samplesperrow));
        for (uint32 i = 0; i < thischunkrows; i++) {
            result[currow + i] = workspace;
            workspace += samplesperrow;
        }
        currow += thischunkrows;
        rowsperchunk = thischunkrows;
    }
    return result;
}

// alloc_barray 0x5726F4.
static JBLOCK* alloc_barray(jpeg_common_struct* cinfo, int32 pool_id,
                     uint32 blocksperrow, uint32 numrows) {
    my_memory_mgr* mem = Mem(cinfo);
    if (blocksperrow >= 7812500)
        ErrExit(cinfo, 70); // JERR_WIDTH_OVERFLOW
    std::size_t rowsize =
        static_cast<std::size_t>(blocksperrow) * sizeof(JBLOCK);
    uint32 rowsperchunk = rowsize == 0
        ? 0
        : static_cast<uint32>(ALLOC_SMALL_MAX / rowsize);
    if (rowsperchunk > numrows)
        rowsperchunk = numrows;
    mem->last_rowsperchunk = rowsperchunk;
    JBLOCK* result = reinterpret_cast<JBLOCK*>(alloc_small(
        cinfo, pool_id, numrows * sizeof(JBLOCK*)));
    uint32 currow = 0;
    while (currow < numrows) {
        uint32 thischunkrows = rowsperchunk;
        if (thischunkrows > numrows - currow)
            thischunkrows = numrows - currow;
        JBLOCK* workspace = reinterpret_cast<JBLOCK*>(alloc_large(
            cinfo, pool_id,
            static_cast<std::size_t>(thischunkrows) * rowsize));
        for (uint32 i = 0; i < thischunkrows; i++) {
            reinterpret_cast<JBLOCK**>(result)[currow + i] =
                workspace;
            workspace += blocksperrow;
        }
        currow += thischunkrows;
        rowsperchunk = thischunkrows;
    }
    return result;
}

// request_virt_sarray 0x572814.
static jvirt_sarray_control* request_virt_sarray(
    jpeg_common_struct* cinfo, int32 pool_id, uint8 pre_zero,
    uint32 samplesperrow, uint32 numrows, uint32 maxaccess) {
    my_memory_mgr* mem = Mem(cinfo);
    if (pool_id != 1)
        ErrExit1(cinfo, 14, pool_id); // JERR_BAD_POOL_ID
    jvirt_sarray_control* result =
        reinterpret_cast<jvirt_sarray_control*>(
            alloc_small(cinfo, pool_id,
                        sizeof(jvirt_sarray_control)));
    result->mem_buffer = nullptr;
    result->rows_in_array = numrows;
    result->samplesperrow = samplesperrow;
    result->maxaccess = maxaccess;
    result->pre_zero = pre_zero;
    result->b_s_open = 0;
    result->next = mem->virt_sarray_list;
    mem->virt_sarray_list = result;
    return result;
}

// request_virt_barray 0x5728BC.
static jvirt_barray_control* request_virt_barray(
    jpeg_common_struct* cinfo, int32 pool_id, uint8 pre_zero,
    uint32 blocksperrow, uint32 numrows, uint32 maxaccess) {
    my_memory_mgr* mem = Mem(cinfo);
    if (pool_id != 1)
        ErrExit1(cinfo, 14, pool_id); // JERR_BAD_POOL_ID
    jvirt_barray_control* result =
        reinterpret_cast<jvirt_barray_control*>(
            alloc_small(cinfo, pool_id,
                        sizeof(jvirt_barray_control)));
    result->mem_buffer = nullptr;
    result->rows_in_array = numrows;
    result->blocksperrow = blocksperrow;
    result->maxaccess = maxaccess;
    result->pre_zero = pre_zero;
    result->b_s_open = 0;
    result->next = mem->virt_barray_list;
    mem->virt_barray_list = result;
    return result;
}

// realize_virt_arrays 0x572964.
static void realize_virt_arrays(jpeg_common_struct* cinfo) {
    my_memory_mgr* mem = Mem(cinfo);
    long space_per_minheight = 0;
    long total_min_space = 0;
    for (jvirt_sarray_control* sptr = mem->virt_sarray_list;
         sptr != nullptr; sptr = sptr->next) {
        if (sptr->mem_buffer == nullptr) {
            space_per_minheight +=
                static_cast<long>(sptr->samplesperrow) *
                sptr->maxaccess;
            total_min_space +=
                static_cast<long>(sptr->samplesperrow) *
                sptr->rows_in_array;
        }
    }
    for (jvirt_barray_control* bptr = mem->virt_barray_list;
         bptr != nullptr; bptr = bptr->next) {
        if (bptr->mem_buffer == nullptr) {
            space_per_minheight +=
                static_cast<long>(bptr->blocksperrow) *
                bptr->maxaccess * sizeof(JBLOCK);
            total_min_space +=
                static_cast<long>(bptr->blocksperrow) *
                bptr->rows_in_array * sizeof(JBLOCK);
        }
    }
    if (space_per_minheight < 1)
        return; // nothing to realize
    long avail = jpeg_mem_available(cinfo, space_per_minheight,
                                    total_min_space,
                                    mem->total_space_allocated);
    long max_minheights;
    if (avail >= total_min_space) {
        max_minheights = ALLOC_SMALL_MAX + 24; // TERAMATI
    } else {
        long quotient = avail / space_per_minheight;
        max_minheights = quotient > 1 ? quotient + 1 : 1;
    }
    for (jvirt_sarray_control* sptr = mem->virt_sarray_list;
         sptr != nullptr; sptr = sptr->next) {
        if (sptr->mem_buffer != nullptr)
            continue;
        if ((sptr->rows_in_array - 1) / sptr->maxaccess <
            static_cast<uint32>(max_minheights)) {
            sptr->rows_in_mem = sptr->rows_in_array;
        } else {
            sptr->rows_in_mem = static_cast<uint32>(
                max_minheights * sptr->maxaccess);
            jpeg_open_backing_store(
                cinfo, &sptr->b_s_info,
                static_cast<long>(sptr->samplesperrow) *
                    sptr->rows_in_array);
            sptr->b_s_open = 1;
        }
        sptr->mem_buffer = alloc_sarray(cinfo, 1,
                                        sptr->samplesperrow,
                                        sptr->rows_in_mem);
        sptr->rowsperchunk = mem->last_rowsperchunk;
        sptr->cur_start_row = 0;
        sptr->first_undef_row = 0;
        sptr->dirty = 0;
    }
    for (jvirt_barray_control* bptr = mem->virt_barray_list;
         bptr != nullptr; bptr = bptr->next) {
        if (bptr->mem_buffer != nullptr)
            continue;
        if ((bptr->rows_in_array - 1) / bptr->maxaccess <
            static_cast<uint32>(max_minheights)) {
            bptr->rows_in_mem = bptr->rows_in_array;
        } else {
            bptr->rows_in_mem = static_cast<uint32>(
                max_minheights * bptr->maxaccess);
            jpeg_open_backing_store(
                cinfo, &bptr->b_s_info,
                static_cast<long>(bptr->blocksperrow) *
                    bptr->rows_in_array * sizeof(JBLOCK));
            bptr->b_s_open = 1;
        }
        bptr->mem_buffer = alloc_barray(cinfo, 1,
                                        bptr->blocksperrow,
                                        bptr->rows_in_mem);
        bptr->rowsperchunk = mem->last_rowsperchunk;
        bptr->cur_start_row = 0;
        bptr->first_undef_row = 0;
        bptr->dirty = 0;
    }
}

// Shared access_virt_* logic (0x572EE8 / 0x573258 are mirror
// images; rowsize = samplesperrow or blocksperrow*128).
template <typename Control, typename RowPtr>
RowPtr* access_virt(jpeg_common_struct* cinfo, Control* ptr,
                   uint32 start_row, uint32 num_rows,
                   uint8 writable, std::size_t rowsize) {
    uint32 end_row = start_row + num_rows;
    if (end_row > ptr->rows_in_array ||
        num_rows > ptr->maxaccess || ptr->maxaccess == 0)
        ErrExit(cinfo, 22); // JERR_BAD_VIRTUAL_ACCESS
    if (ptr->cur_start_row > start_row ||
        end_row > ptr->cur_start_row + ptr->rows_in_mem) {
        // Need to reload the buffer.
        if (!ptr->b_s_open)
            ErrExit(cinfo, 69); // JERR_VIRTUAL_BUG
        if (ptr->dirty) {
            // Write out the dirty buffer in rowsperchunk chunks.
            long rows_to_write = ptr->rows_in_mem;
            long undef = static_cast<long>(ptr->first_undef_row) -
                         ptr->cur_start_row;
            if (rows_to_write > undef)
                rows_to_write = undef;
            long in_array = static_cast<long>(ptr->rows_in_array) -
                            ptr->cur_start_row;
            if (rows_to_write > in_array)
                rows_to_write = in_array;
            long chunk = ptr->rowsperchunk;
            if (chunk > rows_to_write)
                chunk = rows_to_write;
            long file_offset =
                static_cast<long>(ptr->cur_start_row) *
                static_cast<long>(rowsize);
            for (long done = 0; chunk > 0;) {
                ptr->b_s_info.write_backing_store(
                    cinfo, &ptr->b_s_info,
                    reinterpret_cast<RowPtr*>(ptr->mem_buffer)[done],
                    file_offset,
                    chunk * static_cast<long>(rowsize));
                done += chunk;
                file_offset += chunk * static_cast<long>(rowsize);
                if (done >= rows_to_write)
                    break;
                chunk = ptr->rowsperchunk;
                if (chunk > rows_to_write - done)
                    chunk = rows_to_write - done;
                undef = static_cast<long>(ptr->first_undef_row) -
                        (ptr->cur_start_row + done);
                if (chunk > undef)
                    chunk = undef;
                in_array = static_cast<long>(ptr->rows_in_array) -
                           (ptr->cur_start_row + done);
                if (chunk > in_array)
                    chunk = in_array;
            }
            ptr->dirty = 0;
        }
        if (ptr->cur_start_row < start_row) {
            ptr->cur_start_row = start_row;
        } else {
            long new_start = static_cast<long>(end_row) -
                             ptr->rows_in_mem;
            ptr->cur_start_row =
                new_start > 0 ? static_cast<uint32>(new_start) : 0;
        }
        if (ptr->rows_in_mem > 0) {
            long rows_to_read = ptr->rows_in_mem;
            if (rows_to_read > ptr->rowsperchunk)
                rows_to_read = ptr->rowsperchunk;
            long undef = static_cast<long>(ptr->first_undef_row) -
                         ptr->cur_start_row;
            if (rows_to_read > undef)
                rows_to_read = undef;
            long in_array = static_cast<long>(ptr->rows_in_array) -
                            ptr->cur_start_row;
            if (rows_to_read > in_array)
                rows_to_read = in_array;
            long chunk = rows_to_read;
            long file_offset =
                static_cast<long>(ptr->cur_start_row) *
                static_cast<long>(rowsize);
            for (long done = 0; chunk > 0;) {
                ptr->b_s_info.read_backing_store(
                    cinfo, &ptr->b_s_info,
                    reinterpret_cast<RowPtr*>(ptr->mem_buffer)[done],
                    file_offset,
                    chunk * static_cast<long>(rowsize));
                done += chunk;
                file_offset += chunk * static_cast<long>(rowsize);
                if (done >= ptr->rows_in_mem)
                    break;
                chunk = ptr->rowsperchunk;
                long remain = static_cast<long>(ptr->rows_in_mem) -
                              done;
                if (chunk > remain)
                    chunk = remain;
                undef = static_cast<long>(ptr->first_undef_row) -
                        (ptr->cur_start_row + done);
                if (chunk > undef)
                    chunk = undef;
                in_array = static_cast<long>(ptr->rows_in_array) -
                           (ptr->cur_start_row + done);
                if (chunk > in_array)
                    chunk = in_array;
            }
        }
    }
    // first_undef_row / pre_zero handling (TERAMATI).
    if (ptr->first_undef_row < end_row) {
        uint32 undef_start = ptr->first_undef_row;
        bool defined_now = false;
        if (undef_start < start_row) {
            if (!writable)
                ErrExit(cinfo, 22); // JERR_BAD_VIRTUAL_ACCESS
            undef_start = start_row;
            ptr->first_undef_row = end_row;
            defined_now = true;
        } else if (writable) {
            ptr->first_undef_row = end_row;
            defined_now = true;
        }
        if (ptr->pre_zero) {
            for (uint32 row = undef_start - ptr->cur_start_row;
                 row < end_row - ptr->cur_start_row; row++) {
                jzero_far(
                    reinterpret_cast<RowPtr*>(ptr->mem_buffer)[row],
                    rowsize);
            }
        } else if (!defined_now) {
            ErrExit(cinfo, 22); // JERR_BAD_VIRTUAL_ACCESS
        }
    }
    if (writable)
        ptr->dirty = 1;
    return reinterpret_cast<RowPtr*>(ptr->mem_buffer) +
           (start_row - ptr->cur_start_row);
}

// access_virt_sarray 0x572EE8.
static uint8** access_virt_sarray(jpeg_common_struct* cinfo,
                           jvirt_sarray_control* ptr,
                           uint32 start_row, uint32 num_rows,
                           uint8 writable) {
    return access_virt<jvirt_sarray_control, uint8*>(
        cinfo, ptr, start_row, num_rows, writable,
        ptr->samplesperrow);
}

// access_virt_barray 0x573258.
static JBLOCK* access_virt_barray(jpeg_common_struct* cinfo,
                           jvirt_barray_control* ptr,
                           uint32 start_row, uint32 num_rows,
                           uint8 writable) {
    return reinterpret_cast<JBLOCK*>(
        access_virt<jvirt_barray_control, JBLOCK*>(
            cinfo, ptr, start_row, num_rows, writable,
            static_cast<std::size_t>(ptr->blocksperrow) *
                sizeof(JBLOCK)));
}

// free_pool 0x5735D4.
static void free_pool(jpeg_common_struct* cinfo, int32 pool_id) {
    my_memory_mgr* mem = Mem(cinfo);
    CheckPool(cinfo, pool_id);
    if (pool_id == 1) {
        for (jvirt_sarray_control* sptr = mem->virt_sarray_list;
             sptr != nullptr; sptr = sptr->next) {
            if (sptr->b_s_open) {
                sptr->b_s_open = 0;
                sptr->b_s_info.close_backing_store(
                    cinfo, &sptr->b_s_info);
            }
        }
        mem->virt_sarray_list = nullptr;
        for (jvirt_barray_control* bptr = mem->virt_barray_list;
             bptr != nullptr; bptr = bptr->next) {
            if (bptr->b_s_open) {
                bptr->b_s_open = 0;
                bptr->b_s_info.close_backing_store(
                    cinfo, &bptr->b_s_info);
            }
        }
        mem->virt_barray_list = nullptr;
    }
    pool_hdr* hdr = mem->large_list[pool_id];
    mem->large_list[pool_id] = nullptr;
    while (hdr != nullptr) {
        pool_hdr* next = hdr->next;
        std::size_t size =
            hdr->bytes_used + hdr->bytes_left + sizeof(pool_hdr);
        jpeg_free_large(cinfo, hdr, size);
        mem->total_space_allocated -= static_cast<long>(size);
        hdr = next;
    }
    hdr = mem->small_list[pool_id];
    mem->small_list[pool_id] = nullptr;
    while (hdr != nullptr) {
        pool_hdr* next = hdr->next;
        std::size_t size =
            hdr->bytes_used + hdr->bytes_left + sizeof(pool_hdr);
        jpeg_free_small(cinfo, hdr, size);
        mem->total_space_allocated -= static_cast<long>(size);
        hdr = next;
    }
}

// self_destruct 0x573724.
static void self_destruct(jpeg_common_struct* cinfo) {
    free_pool(cinfo, 1);
    free_pool(cinfo, 0);
    jpeg_free_small(cinfo, cinfo->mem, sizeof(my_memory_mgr));
    cinfo->mem = nullptr;
    jpeg_mem_term(cinfo);
}


// jinit_memory_mgr 0x572180.
void jinit_memory_mgr(jpeg_common_struct* cinfo) {
    cinfo->mem = nullptr;
    long max_to_use = jpeg_mem_init(cinfo);
    my_memory_mgr* mem = reinterpret_cast<my_memory_mgr*>(
        jpeg_get_small(cinfo, sizeof(my_memory_mgr)));
    if (mem == nullptr) {
        jpeg_mem_term(cinfo);
        ErrExit1(cinfo, 54, 0); // JERR_OUT_OF_MEMORY
    }
    mem->pub.alloc_small = alloc_small;
    mem->pub.alloc_large = alloc_large;
    mem->pub.alloc_sarray = alloc_sarray;
    mem->pub.alloc_barray = alloc_barray;
    mem->pub.request_virt_sarray = request_virt_sarray;
    mem->pub.request_virt_barray = request_virt_barray;
    mem->pub.realize_virt_arrays = realize_virt_arrays;
    mem->pub.access_virt_sarray = access_virt_sarray;
    mem->pub.access_virt_barray = access_virt_barray;
    mem->pub.free_pool = free_pool;
    mem->pub.self_destruct = self_destruct;
    mem->pub.max_memory_to_use = max_to_use;
    mem->pub.max_alloc_chunk = MAX_ALLOC_CHUNK;
    mem->small_list[0] = nullptr;
    mem->small_list[1] = nullptr;
    mem->large_list[0] = nullptr;
    mem->large_list[1] = nullptr;
    mem->virt_sarray_list = nullptr;
    mem->virt_barray_list = nullptr;
    mem->total_space_allocated = sizeof(my_memory_mgr);
    // last_rowsperchunk is not initialized here (TERAMATI).
    cinfo->mem = &mem->pub;
    // JPEGMEM environment override, "%ld%c" (TERAMATI strings).
    const char* env = std::getenv("JPEGMEM");
    if (env != nullptr) {
        long val;
        char ch = 'x';
        if (std::sscanf(env, "%ld%c", &val, &ch) >= 1) {
            if ((ch | 0x20) == 'm')
                val *= 1000;
            val *= 1000;
            mem->pub.max_memory_to_use = val;
        }
    }
}

// =================================================================
// jpeg.cpp (gallery screenshot wrappers)
// =================================================================


// Static staging buffer, 0x32000 bytes at 0xC55BA8 (TERAMATI;
// symbol name jpegBuffer from DWARF label arithmetic).
static uint8 jpegBuffer[0x32000];
// File handle global right after jpegBuffer at 0xC87BB0
// (name BELUM TERBUKTI).
static uint64 jpegFileHandle;
// Input offset global at 0xC87BA8 (name BELUM TERBUKTI).
static int32 jpegBufferOffset;
// Scanline staging buffer gJPegScanline at 0xC87BC0, size
// 0xA00 (TERAMATI via symbol table; JPegDecompressToRaster
// reads up to +0x100+0x7FC+2).
static uint8 jpegScanlineBuffer[0xA00];

static char* GalleryBuffer() {
    // *(char**)(FrontEndMenuManager + 0x60) (TERAMATI offset,
    // field name BELUM TERBUKTI).
    return *reinterpret_cast<char**>(FrontEndMenuManager + 0x60);
}


// InitSource 0x5737B8 / TermSource 0x5737BC: empty.
void InitSource(jpeg_decompress_struct* /*cinfo*/) {}
void TermSource(jpeg_decompress_struct* /*cinfo*/) {}

// BufferInitDestination 0x5737C0.
void BufferInitDestination(jpeg_compress_struct* cinfo) {
    cinfo->dest->next_output_byte = jpegBuffer;
    cinfo->dest->free_in_buffer = sizeof(jpegBuffer);
}

// BufferEmptyOutputBuffer 0x5737E4.
uint8 BufferEmptyOutputBuffer(jpeg_compress_struct* cinfo) {
    if (static_cast<uint32>(g_tmp_buffer_offset +
                            sizeof(jpegBuffer)) <
        static_cast<uint32>(g_tmp_buffer_size)) {
        std::memcpy(*g_tmp_buffer + g_tmp_buffer_offset,
                    jpegBuffer, sizeof(jpegBuffer));
        g_tmp_buffer_offset += sizeof(jpegBuffer);
    }
    cinfo->dest->next_output_byte = jpegBuffer;
    cinfo->dest->free_in_buffer = sizeof(jpegBuffer);
    return 1;
}

// BufferTermDestination 0x573880. Quirk: offset advances by the
// full buffer size even for a partial final chunk (TERAMATI).
void BufferTermDestination(jpeg_compress_struct* cinfo) {
    std::size_t datacount =
        cinfo->dest->next_output_byte - jpegBuffer;
    if (static_cast<uint32>(g_tmp_buffer_offset + datacount) <
        static_cast<uint32>(g_tmp_buffer_size)) {
        std::memcpy(*g_tmp_buffer + g_tmp_buffer_offset,
                    jpegBuffer, datacount);
        g_tmp_buffer_offset += sizeof(jpegBuffer);
    }
}

// JPegCompressScreenToBuffer 0x573900.
void JPegCompressScreenToBuffer(RwCamera* camera, char** buffer,
                                uint32* size) {
    g_tmp_buffer = buffer;
    g_tmp_buffer_size = static_cast<int32>(*size);
    g_tmp_buffer_offset = 0;
    jpeg_destination_mgr dest;
    dest.init_destination = BufferInitDestination;
    dest.empty_output_buffer = BufferEmptyOutputBuffer;
    dest.term_destination = BufferTermDestination;
    JPegCompressScreen(camera, dest);
    *size = static_cast<uint32>(g_tmp_buffer_offset);
}

// JPegCompressScreen 0x573980.
void JPegCompressScreen(RwCamera* camera,
                        jpeg_destination_mgr& dest) {
    RwImage* image = RsGrabScreen(camera);
    jpeg_error_mgr jerr;
    jpeg_compress_struct cinfo;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_CreateCompress(&cinfo, 62, sizeof(cinfo));
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    cinfo.image_width = static_cast<uint32>(image->width);
    cinfo.image_height = static_cast<uint32>(image->height);
    cinfo.input_components = 4;
    cinfo.dest = &dest;
    cinfo.dct_method = JDCT_FLOAT;
    jpeg_start_compress(&cinfo, 1);
    // Row offset is (4 * line) * width bytes (TERAMATI quirk:
    // the counter advances by 4 per scanline).
    int32 counter = 0;
    while (cinfo.next_scanline < cinfo.image_height) {
        uint8* row = image->cpPixels +
                     counter * static_cast<int32>(cinfo.image_width);
        if (jpeg_write_scanlines(&cinfo, &row, 1) != 1)
            break;
        counter += 4;
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    if (image != nullptr)
        RwImageDestroy(image);
}

// BufferFillInputBuffer 0x573AA4.
uint8 BufferFillInputBuffer(jpeg_decompress_struct* cinfo) {
    std::memcpy(jpegBuffer, GalleryBuffer() + jpegBufferOffset,
                sizeof(jpegBuffer));
    cinfo->src->next_input_byte = jpegBuffer;
    cinfo->src->bytes_in_buffer = sizeof(jpegBuffer);
    jpegBufferOffset += sizeof(jpegBuffer);
    return 1;
}

// BufferSkipInputData 0x573B24: empty.
void BufferSkipInputData(jpeg_decompress_struct* /*cinfo*/,
                         long /*num_bytes*/) {}

// JPegDecompressToVramFromBuffer 0x573B28. Quirk: the buffer
// argument is only null-checked; data comes from
// FrontEndMenuManager+0x60, and bytes_in_buffer is left
// uninitialized in the source manager (TERAMATI).
int32 JPegDecompressToVramFromBuffer(RwRaster* raster,
                                     char** buffer) {
    if (buffer == nullptr)
        return 0;
    std::memcpy(jpegBuffer, GalleryBuffer(), sizeof(jpegBuffer));
    jpegBufferOffset = 0;
    jpeg_source_mgr src;
    src.next_input_byte = jpegBuffer;
    // src.bytes_in_buffer tidak diinisialisasi orig (stack
    // garbage, TERAMATI). Batch65: nilai 0 membuat
    // jpeg_read_header memanggil BufferFillInputBuffer
    // (memcpy 0x32000 ekstra yang tak ada di orig, yang
    // garbage-nya cukup besar). Seluruh jpegBuffer baru
    // saja di-memcpy, jadi ukuran penuh adalah model
    // deterministik yang setia ke jalur teramati orig.
    // shortcut: bytes_in_buffer=sizeof(jpegBuffer) ganti
    // uninitialized, upgrade bila pemanggil bergantung
    // nilai garbage persis.
    src.bytes_in_buffer = sizeof(jpegBuffer);
    src.init_source = InitSource;
    src.fill_input_buffer = BufferFillInputBuffer;
    src.skip_input_data = BufferSkipInputData;
    src.resync_to_restart = jpeg_resync_to_restart;
    src.term_source = TermSource;
    JPegDecompressToRaster(raster, src);
    return 1;
}

// JPegDecompressToRaster 0x573BCC. Quirks: fixed 512 pixels per
// scanline, read at scanline buffer + 0x100 + 4*i (TERAMATI).
int32 JPegDecompressToRaster(RwRaster* raster,
                             jpeg_source_mgr& src) {
    jpeg_error_mgr jerr;
    jpeg_decompress_struct cinfo;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_CreateDecompress(&cinfo, 62, sizeof(cinfo));
    cinfo.src = &src;
    if (jpeg_read_header(&cinfo, 1) != 1) {
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }
    cinfo.dct_method = JDCT_FLOAT;
    if (!jpeg_start_decompress(&cinfo)) {
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }
    pDst = RwRasterLock(raster, 0, 1);
    int32 result = 0;
    bool finished = false;
    while (cinfo.output_scanline < cinfo.output_height) {
        uint8* row = jpegScanlineBuffer;
        if (jpeg_read_scanlines(&cinfo, &row, 1) != 1)
            break;
        for (int32 i = 0; i < 0x800; i += 4) {
            CRGBA rgba(jpegScanlineBuffer[i + 0x100],
                       jpegScanlineBuffer[i + 0x101],
                       jpegScanlineBuffer[i + 0x102], 0xFF);
            int32 format =
                reinterpret_cast<uint8*>(raster)[0x2E] << 8;
            *reinterpret_cast<uint32*>(pDst) =
                RwRGBAToPixel(reinterpret_cast<RwRGBA*>(&rgba), format);
            pDst += 4;
        }
        if (cinfo.output_scanline >= cinfo.output_height) {
            finished = true;
            break;
        }
    }
    RwRasterUnlock(raster);
    pDst = nullptr;
    if (finished) {
        jpeg_finish_decompress(&cinfo);
        result = 1;
    }
    jpeg_destroy_decompress(&cinfo);
    return result;
}

// HDFillInputBuffer 0x573D68.
uint8 HDFillInputBuffer(jpeg_decompress_struct* cinfo) {
    int32 bytes = CFileMgr::Read_old(
        jpegFileHandle, reinterpret_cast<char*>(jpegBuffer),
        sizeof(jpegBuffer));
    if (bytes < 1)
        return 0;
    cinfo->src->next_input_byte = jpegBuffer;
    cinfo->src->bytes_in_buffer = static_cast<std::size_t>(bytes);
    return 1;
}

// HDSkipInputData 0x573DD0: Seek(handle, num_bytes, SEEK_CUR=1).
void HDSkipInputData(jpeg_decompress_struct* /*cinfo*/,
                     long num_bytes) {
    CFileMgr::Seek(jpegFileHandle, num_bytes, 1);
}

// InitDestination 0x573DE0: same body as BufferInitDestination.
void InitDestination(jpeg_compress_struct* cinfo) {
    cinfo->dest->next_output_byte = jpegBuffer;
    cinfo->dest->free_in_buffer = sizeof(jpegBuffer);
}

// HDEmptyOutputBuffer 0x573E04.
uint8 HDEmptyOutputBuffer(jpeg_compress_struct* cinfo) {
    CFileMgr::Write(jpegFileHandle,
                    reinterpret_cast<char*>(jpegBuffer),
                    sizeof(jpegBuffer));
    cinfo->dest->next_output_byte = jpegBuffer;
    cinfo->dest->free_in_buffer = sizeof(jpegBuffer);
    return 1;
}

// HDTermDestination 0x573E68. Quirk: byte count computed from
// 32-bit-truncated pointers (TERAMATI).
void HDTermDestination(jpeg_compress_struct* cinfo) {
    int32 datacount = static_cast<int32>(
        reinterpret_cast<uintptr_t>(
            cinfo->dest->next_output_byte) -
        reinterpret_cast<uintptr_t>(jpegBuffer));
    if (datacount >= 1) {
        CFileMgr::Write(jpegFileHandle,
                        reinterpret_cast<char*>(jpegBuffer),
                        datacount);
    }
}

// JPegCompressScreenToFile 0x573E9C.
void JPegCompressScreenToFile(RwCamera* camera,
                              const char* filename) {
    jpegFileHandle = CFileMgr::OpenFile(filename, "wb");
    if (jpegFileHandle != 0) {
        jpeg_destination_mgr dest;
        dest.init_destination = InitDestination;
        dest.empty_output_buffer = HDEmptyOutputBuffer;
        dest.term_destination = HDTermDestination;
        JPegCompressScreen(camera, dest);
        CFileMgr::CloseFile(jpegFileHandle);
    }
}

// CopyCameraRasterScanlineToTexture 0x573F14: converts pixels
// [start, end) of the scanline buffer into pDst.
int32 CopyCameraRasterScanlineToTexture(RwRaster* raster,
                                        int32 /*unused*/,
                                        uint32 start, uint32 end) {
    for (uint32 i = start; i < end; i++) {
        CRGBA rgba(jpegScanlineBuffer[4 * i],
                   jpegScanlineBuffer[4 * i + 1],
                   jpegScanlineBuffer[4 * i + 2], 0xFF);
        int32 format = reinterpret_cast<uint8*>(raster)[0x2E] << 8;
        *reinterpret_cast<uint32*>(pDst) =
            RwRGBAToPixel(reinterpret_cast<RwRGBA*>(&rgba), format);
        pDst += 4;
    }
    return 1;
}

// ---- audit storage rev tak terdefinisi (undefined-only arsip rev,
// 636 objek global symtab asli; sisa sesudah wave32/33) ----
// Definisi storage 5 simbol yang sebelumnya hanya extern di
// semua TU: referensi rev mengikat objek libGTASA.so asli dan
// rev_<nama> adapter tidak ada. Ukuran/alamat/init persis
// symtab+.data/.rodata asli (TERAMATI dari ELF target); .bss
// nol. Objek .data berrelokasi pointer diisi string literal /
// alamat callback yang sama dengan target relokasi aslinya.
// Storage byte (bukan tipe canonical) agar layout header tidak
// berubah; alignas(16) >= alignment alamat asli mana pun.
// g_tmp_buffer 0xc55b90 B 8 B (adapter)
alignas(16) unsigned char revstor_259_g_tmp_buffer[8] asm("g_tmp_buffer");
// g_tmp_buffer_offset 0xc55b9c B 4 B (adapter)
alignas(16) unsigned char revstor_260_g_tmp_buffer_offset[4] asm("g_tmp_buffer_offset");
// g_tmp_buffer_size 0xc55b98 B 4 B (adapter)
alignas(16) unsigned char revstor_261_g_tmp_buffer_size[4] asm("g_tmp_buffer_size");
// jpeg_natural_order 0x75ad40 R 320 B (source-only)
alignas(16) char revstor_290_jpeg_natural_order[320] asm("jpeg_natural_order") =
    "\000\000\000\000\001\000\000\000\010\000\000\000\020\000\000\000\011\000\000\000\002\000\000\000\003\000\000\000\012\000\000\000\021\000\000\000\030\000\000\000 \000\000\000\031\000\000\000"
    "\022\000\000\000\013\000\000\000\004\000\000\000\005\000\000\000\014\000\000\000\023\000\000\000\032\000\000\000!\000\000\000(\000\000\0000\000\000\000)\000\000\000\"\000\000\000"
    "\033\000\000\000\024\000\000\000\015\000\000\000\006\000\000\000\007\000\000\000\016\000\000\000\025\000\000\000\034\000\000\000#\000\000\000*\000\000\0001\000\000\0008\000\000\000"
    "9\000\000\0002\000\000\000+\000\000\000$\000\000\000\035\000\000\000\026\000\000\000\017\000\000\000\027\000\000\000\036\000\000\000%\000\000\000,\000\000\0003\000\000\000"
    ":\000\000\000;\000\000\0004\000\000\000-\000\000\000&\000\000\000\037\000\000\000'\000\000\000.\000\000\0005\000\000\000<\000\000\000=\000\000\0006\000\000\000"
    "/\000\000\0007\000\000\000>\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000"
    "?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?\000\000\000?";
// pDst 0xc55ba0 B 8 B (source-only)
alignas(16) unsigned char revstor_308_pDst[8] asm("pDst");
