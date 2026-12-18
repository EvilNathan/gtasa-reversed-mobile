// Host test for L07 jpeg (reversed, not device-verified).
// Externals (other jpeg/game TUs) are stubbed here; error_mgr
// slots record msg_code/level and error_exit throws so error
// paths from the disassembly can be checked.

#include "../source/library/jpeg/L07Jpeg.h"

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

// ---- error recording -------------------------------------------------
struct TestError {
    int32 code;
};
static std::vector<int32> g_msgs;
static std::vector<int32> g_levels;
static void FakeErrorExit(jpeg_common_struct* cinfo) {
    throw TestError{cinfo->err->msg_code};
}
static void FakeEmitMessage(jpeg_common_struct* cinfo, int32 level) {
    g_msgs.push_back(cinfo->err->msg_code);
    g_levels.push_back(level);
}
static jpeg_error_mgr g_err;
static void InitErr() {
    std::memset(&g_err, 0, sizeof(g_err));
    g_err.error_exit = FakeErrorExit;
    g_err.emit_message = FakeEmitMessage;
    g_msgs.clear();
    g_levels.clear();
}
static bool SawMsg(int32 code) {
    for (int32 m : g_msgs)
        if (m == code)
            return true;
    return false;
}

// ---- externals -------------------------------------------------------
int32 jpeg_natural_order[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};
char** g_tmp_buffer;
int32 g_tmp_buffer_size;
int32 g_tmp_buffer_offset;
uint8* pDst;
char FrontEndMenuManager[0x100];

static long g_mem_available = 1000000000L;
static int32 g_open_backing_calls;
static std::vector<uint8> g_backing;
static void FakeReadBacking(jpeg_common_struct*,
                            backing_store_struct*, void* buf,
                            long offset, long count) {
    std::memcpy(buf, g_backing.data() + offset,
                static_cast<std::size_t>(count));
}
static void FakeWriteBacking(jpeg_common_struct*,
                             backing_store_struct*, void* buf,
                             long offset, long count) {
    std::memcpy(g_backing.data() + offset, buf,
                static_cast<std::size_t>(count));
}
static int32 g_close_backing_calls;
static void FakeCloseBacking(jpeg_common_struct*,
                             backing_store_struct*) {
    g_close_backing_calls++;
}
void* jpeg_get_small(jpeg_common_struct*, std::size_t n) {
    return std::malloc(n);
}
void jpeg_free_small(jpeg_common_struct*, void* p, std::size_t) {
    std::free(p);
}
void* jpeg_get_large(jpeg_common_struct*, std::size_t n) {
    return std::malloc(n);
}
void jpeg_free_large(jpeg_common_struct*, void* p, std::size_t) {
    std::free(p);
}
long jpeg_mem_available(jpeg_common_struct*, long, long, long) {
    return g_mem_available;
}
void jpeg_open_backing_store(jpeg_common_struct*,
                             backing_store_info* info,
                             long total) {
    g_open_backing_calls++;
    g_backing.assign(static_cast<std::size_t>(total), 0);
    info->read_backing_store = FakeReadBacking;
    info->write_backing_store = FakeWriteBacking;
    info->close_backing_store = FakeCloseBacking;
}
long jpeg_mem_init(jpeg_common_struct*) { return 123456; }
void jpeg_mem_term(jpeg_common_struct*) {}
void jzero_far(void* p, std::size_t n) { std::memset(p, 0, n); }
JQUANT_TBL* jpeg_alloc_quant_table(jpeg_common_struct*) {
    auto* t = static_cast<JQUANT_TBL*>(std::calloc(1, sizeof(JQUANT_TBL)));
    return t;
}
static int32 g_huff_allocs;
JHUFF_TBL* jpeg_alloc_huff_table(jpeg_common_struct*) {
    g_huff_allocs++;
    return static_cast<JHUFF_TBL*>(std::calloc(1, sizeof(JHUFF_TBL)));
}
jpeg_error_mgr* jpeg_std_error(jpeg_error_mgr* err) {
    *err = g_err;
    return err;
}

// jpeg.cpp stubs.
static RwImage g_image;
static std::vector<uint8> g_pixels;
static std::vector<std::string> g_log;
RwImage* RsGrabScreen(RwCamera*) {
    g_log.push_back("grab");
    return &g_image;
}
void RwImageDestroy(RwImage*) { g_log.push_back("imgdestroy"); }
static std::vector<uint8> g_raster_mem(0x10000);
uint8* RwRasterLock(RwRaster*, uint8, int32) {
    g_log.push_back("lock");
    return g_raster_mem.data();
}
void RwRasterUnlock(RwRaster*) { g_log.push_back("unlock"); }
CRGBA::CRGBA(uint8 red, uint8 green, uint8 blue, uint8 alpha)
    : r(red), g(green), b(blue), a(alpha) {}
struct RwRGBA { uint8 r, g, b, a; };
uint32 RwRGBAToPixel(RwRGBA* rgba, int32 format) {
    return (static_cast<uint32>(format) << 24) |
           (rgba->r << 16) | (rgba->g << 8) | rgba->b;
}
void jpeg_CreateCompress(jpeg_compress_struct* cinfo, int32 version,
                         std::size_t structsize) {
    CHECK(version == 62);
    CHECK(structsize == sizeof(jpeg_compress_struct));
    jpeg_error_mgr* err = cinfo->err;
    std::memset(cinfo, 0, sizeof(*cinfo));
    cinfo->err = err;
    g_log.push_back("create_c");
}
void jpeg_destroy_compress(jpeg_compress_struct*) {
    g_log.push_back("destroy_c");
}
void jpeg_finish_compress(jpeg_compress_struct* cinfo) {
    g_log.push_back("finish_c");
    cinfo->dest->term_destination(cinfo);
}
void jpeg_start_compress(jpeg_compress_struct* cinfo, uint8) {
    g_log.push_back("start_c");
    cinfo->dest->init_destination(cinfo);
    // Emit some bytes through the destination manager.
    for (int i = 0; i < 10; i++) {
        *cinfo->dest->next_output_byte++ = static_cast<uint8>(i);
        if (--cinfo->dest->free_in_buffer == 0)
            cinfo->dest->empty_output_buffer(cinfo);
    }
}
uint32 jpeg_write_scanlines(jpeg_compress_struct* cinfo, uint8**,
                            uint32 num_lines) {
    cinfo->next_scanline += num_lines;
    return num_lines;
}
void jpeg_set_defaults(jpeg_compress_struct* cinfo) {
    g_log.push_back("defaults");
    CHECK(cinfo->in_color_space == JCS_RGB);
}
void jpeg_CreateDecompress(jpeg_decompress_struct* cinfo,
                           int32 version, std::size_t structsize) {
    CHECK(version == 62);
    CHECK(structsize == sizeof(jpeg_decompress_struct));
    jpeg_error_mgr* err = cinfo->err;
    std::memset(cinfo, 0, sizeof(*cinfo));
    cinfo->err = err;
    g_log.push_back("create_d");
}
void jpeg_destroy_decompress(jpeg_decompress_struct*) {
    g_log.push_back("destroy_d");
}
static int32 g_read_header_result = 1;
int32 jpeg_read_header(jpeg_decompress_struct*, uint8) {
    g_log.push_back("read_header");
    return g_read_header_result;
}
uint8 jpeg_start_decompress(jpeg_decompress_struct* cinfo) {
    g_log.push_back("start_d");
    cinfo->output_height = 2;
    cinfo->output_scanline = 0;
    return 1;
}
uint32 jpeg_read_scanlines(jpeg_decompress_struct* cinfo,
                           uint8** scanlines, uint32 num_lines) {
    for (int i = 0; i < 0x800; i++)
        (*scanlines)[i] = static_cast<uint8>(i & 0xFF);
    cinfo->output_scanline += num_lines;
    return num_lines;
}
uint8 jpeg_finish_decompress(jpeg_decompress_struct*) {
    g_log.push_back("finish_d");
    return 1;
}

// CFileMgr fake.
static std::vector<uint8> g_file;
static uint64 g_file_pos;
uint64 CFileMgr::OpenFile(const char*, const char* mode) {
    CHECK(std::strcmp(mode, "wb") == 0);
    g_file.clear();
    g_file_pos = 0;
    return 42;
}
int32 CFileMgr::Read_old(uint64, char* buf, int32 len) {
    std::size_t avail = g_file.size() - g_file_pos;
    if (avail == 0)
        return 0;
    if (static_cast<std::size_t>(len) > avail)
        len = static_cast<int32>(avail);
    std::memcpy(buf, g_file.data() + g_file_pos, len);
    g_file_pos += len;
    return len;
}
int32 CFileMgr::Write(uint64, char* buf, int32 len) {
    g_file.insert(g_file.end(), buf, buf + len);
    return len;
}
int32 CFileMgr::Seek(uint64, long offset, int32 whence) {
    CHECK(whence == 1);
    g_file_pos += offset;
    return 0;
}
int32 CFileMgr::CloseFile(uint64) { return 0; }

// ---- helpers ---------------------------------------------------------
static jpeg_common_struct MakeCommon() {
    jpeg_common_struct cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    cinfo.err = &g_err;
    jinit_memory_mgr(&cinfo);
    return cinfo;
}

static void TestMemoryMgr() {
    InitErr();
    jpeg_common_struct cinfo = MakeCommon();
    my_memory_mgr* mem =
        reinterpret_cast<my_memory_mgr*>(cinfo.mem);
    CHECK(mem->pub.max_memory_to_use == 123456);
    CHECK(mem->pub.max_alloc_chunk == 1000000000L);
    CHECK(mem->total_space_allocated == 0xA8);
    void* a = mem->pub.alloc_small(&cinfo, 1, 100);
    void* b = mem->pub.alloc_small(&cinfo, 1, 100);
    CHECK(a != nullptr && b != nullptr && a != b);
    void* big = mem->pub.alloc_large(&cinfo, 1, 5000);
    CHECK(big != nullptr);
    uint8** sarr = mem->pub.alloc_sarray(&cinfo, 1, 10, 5);
    sarr[4][9] = 77;
    CHECK(sarr[4][9] == 77);
    CHECK(mem->last_rowsperchunk == 5);
    JBLOCK* barr = mem->pub.alloc_barray(&cinfo, 1, 2, 3);
    reinterpret_cast<JBLOCK**>(barr)[2][1].coef[63] = -5;
    CHECK(reinterpret_cast<JBLOCK**>(barr)[2][1].coef[63] == -5);
    // Bad pool id -> error 14.
    bool threw = false;
    try {
        mem->pub.alloc_small(&cinfo, 2, 10);
    } catch (TestError& e) {
        threw = e.code == 14;
    }
    CHECK(threw);
    // Virtual array fully in memory.
    jvirt_sarray_control* virt = mem->pub.request_virt_sarray(
        &cinfo, 1, 1, 4, 10, 3);
    mem->pub.realize_virt_arrays(&cinfo);
    CHECK(virt->rows_in_mem == 10);
    CHECK(!virt->b_s_open);
    uint8** rows =
        mem->pub.access_virt_sarray(&cinfo, virt, 0, 3, 1);
    CHECK(rows[0][0] == 0); // pre_zero
    rows[0][0] = 9;
    CHECK(virt->dirty);
    mem->pub.free_pool(&cinfo, 1);
    CHECK(mem->virt_sarray_list == nullptr);
    mem->pub.self_destruct(&cinfo);
    CHECK(cinfo.mem == nullptr);
}

static void TestVirtBackingStore() {
    InitErr();
    jpeg_common_struct cinfo = MakeCommon();
    my_memory_mgr* mem =
        reinterpret_cast<my_memory_mgr*>(cinfo.mem);
    g_mem_available = 0; // force backing store
    g_open_backing_calls = 0;
    g_close_backing_calls = 0;
    jvirt_sarray_control* virt = mem->pub.request_virt_sarray(
        &cinfo, 1, 0, 4, 100, 10);
    mem->pub.realize_virt_arrays(&cinfo);
    CHECK(g_open_backing_calls == 1);
    CHECK(virt->b_s_open);
    CHECK(virt->rows_in_mem == 10); // max_minheights=1
    uint8** rows =
        mem->pub.access_virt_sarray(&cinfo, virt, 0, 10, 1);
    for (int i = 0; i < 10; i++)
        rows[i][0] = static_cast<uint8>(i + 1);
    // Move window: dirty buffer written to backing store.
    rows = mem->pub.access_virt_sarray(&cinfo, virt, 50, 10, 1);
    for (int i = 0; i < 10; i++)
        rows[i][0] = static_cast<uint8>(100 + i);
    // Back to start: values read back from backing store.
    rows = mem->pub.access_virt_sarray(&cinfo, virt, 0, 10, 0);
    for (int i = 0; i < 10; i++)
        CHECK(rows[i][0] == i + 1);
    mem->pub.free_pool(&cinfo, 1);
    CHECK(g_close_backing_calls == 1);
    mem->pub.self_destruct(&cinfo);
    g_mem_available = 1000000000L;
}

struct DestBuf {
    std::vector<uint8> data;
    jpeg_destination_mgr mgr;
    uint8 chunk[64];
};
static void DestInit(jpeg_compress_struct* cinfo) {
    auto* d = reinterpret_cast<DestBuf*>(cinfo->client_data);
    d->mgr.next_output_byte = d->chunk;
    d->mgr.free_in_buffer = sizeof(d->chunk);
}
static uint8 DestEmpty(jpeg_compress_struct* cinfo) {
    auto* d = reinterpret_cast<DestBuf*>(cinfo->client_data);
    d->data.insert(d->data.end(), d->chunk,
                   d->chunk + sizeof(d->chunk));
    d->mgr.next_output_byte = d->chunk;
    d->mgr.free_in_buffer = sizeof(d->chunk);
    return 1;
}
static void DestFlush(jpeg_compress_struct* cinfo) {
    auto* d = reinterpret_cast<DestBuf*>(cinfo->client_data);
    std::size_t n = d->mgr.next_output_byte - d->chunk;
    d->data.insert(d->data.end(), d->chunk, d->chunk + n);
}

static void TestMarkerWriter() {
    InitErr();
    jpeg_compress_struct cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    cinfo.err = &g_err;
    jinit_memory_mgr(reinterpret_cast<jpeg_common_struct*>(&cinfo));
    DestBuf dest;
    cinfo.client_data = &dest;
    dest.mgr.init_destination = DestInit;
    dest.mgr.empty_output_buffer = DestEmpty;
    dest.mgr.term_destination = DestFlush;
    cinfo.dest = &dest.mgr;
    DestInit(&cinfo);
    jinit_marker_writer(&cinfo);
    cinfo.write_JFIF_header = 1;
    cinfo.JFIF_major_version = 1;
    cinfo.JFIF_minor_version = 1;
    cinfo.density_unit = 1;
    cinfo.X_density = 72;
    cinfo.Y_density = 72;
    cinfo.write_Adobe_marker = 1;
    cinfo.jpeg_color_space = JCS_YCBCR;
    cinfo.marker->write_file_header(&cinfo);
    DestFlush(&cinfo);
    const uint8 want_head[] = {
        0xFF, 0xD8,                         // SOI
        0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0,
        1, 1, 1, 0, 72, 0, 72, 0, 0,       // JFIF APP0
        0xFF, 0xEE, 0x00, 0x0E, 'A', 'd', 'o', 'b', 'e',
        0, 100, 0, 0, 0, 0, 1,             // Adobe APP14
    };
    CHECK(dest.data.size() == sizeof(want_head));
    CHECK(std::memcmp(dest.data.data(), want_head,
                      sizeof(want_head)) == 0);
    // Frame + scan headers with one component.
    dest.data.clear();
    DestInit(&cinfo);
    jpeg_component_info comp;
    std::memset(&comp, 0, sizeof(comp));
    comp.component_id = 1;
    comp.h_samp_factor = 2;
    comp.v_samp_factor = 1;
    comp.quant_tbl_no = 0;
    comp.dc_tbl_no = 0;
    comp.ac_tbl_no = 0;
    cinfo.comp_info = &comp;
    cinfo.num_components = 1;
    cinfo.image_width = 16;
    cinfo.image_height = 8;
    cinfo.data_precision = 8;
    JQUANT_TBL qtbl;
    std::memset(&qtbl, 0, sizeof(qtbl));
    for (int i = 0; i < 64; i++)
        qtbl.quantval[i] = static_cast<uint16>(i + 1);
    cinfo.quant_tbl_ptrs[0] = &qtbl;
    JHUFF_TBL htbl;
    std::memset(&htbl, 0, sizeof(htbl));
    htbl.bits[1] = 2;
    htbl.huffval[0] = 0;
    htbl.huffval[1] = 1;
    cinfo.dc_huff_tbl_ptrs[0] = &htbl;
    cinfo.ac_huff_tbl_ptrs[0] = &htbl;
    cinfo.marker->write_frame_header(&cinfo);
    CHECK(qtbl.sent_table == 1);
    cinfo.comps_in_scan = 1;
    cinfo.cur_comp_info[0] = &comp;
    cinfo.restart_interval = 4;
    cinfo.marker->write_scan_header(&cinfo);
    cinfo.marker->write_file_trailer(&cinfo);
    DestFlush(&cinfo);
    // DQT FF DB 00 43 00, zigzag first values 1,2,9,17...
    CHECK(dest.data[0] == 0xFF && dest.data[1] == 0xDB);
    CHECK(dest.data[2] == 0 && dest.data[3] == 0x43);
    CHECK(dest.data[4] == 0);
    CHECK(dest.data[5] == 1 && dest.data[6] == 2 &&
          dest.data[7] == 9 && dest.data[8] == 17);
    // SOF0 after DQT (2+2+1+64 = 69 bytes).
    CHECK(dest.data[69] == 0xFF && dest.data[70] == 0xC0);
    CHECK(dest.data[73] == 8);            // precision
    CHECK(dest.data[74] == 0 && dest.data[75] == 8);  // height
    CHECK(dest.data[76] == 0 && dest.data[77] == 16); // width
    CHECK(dest.data[78] == 1);            // components
    CHECK(dest.data[79] == 1 && dest.data[80] == 0x21 &&
          dest.data[81] == 0);
    // DHT (dc; ac shares table so sent_table suppresses second),
    // DRI, SOS, EOI at the tail.
    std::size_t n = dest.data.size();
    CHECK(dest.data[n - 2] == 0xFF && dest.data[n - 1] == 0xD9);
    bool saw_dht = false, saw_dri = false, saw_sos = false;
    for (std::size_t i = 0; i + 1 < n; i++) {
        if (dest.data[i] == 0xFF && dest.data[i + 1] == 0xC4)
            saw_dht = true;
        if (dest.data[i] == 0xFF && dest.data[i + 1] == 0xDD)
            saw_dri = true;
        if (dest.data[i] == 0xFF && dest.data[i + 1] == 0xDA)
            saw_sos = true;
    }
    CHECK(saw_dht && saw_dri && saw_sos);
    // write_marker_header with oversize datalen -> error 11.
    bool threw = false;
    try {
        cinfo.marker->write_marker_header(&cinfo, M_COM, 0xFFFE);
    } catch (TestError& e) {
        threw = e.code == 11;
    }
    CHECK(threw);
    // write_tables_only: SOI ... EOI, tables already sent.
    dest.data.clear();
    DestInit(&cinfo);
    cinfo.marker->write_tables_only(&cinfo);
    DestFlush(&cinfo);
    CHECK(dest.data.size() == 4);
    CHECK(dest.data[0] == 0xFF && dest.data[1] == 0xD8 &&
          dest.data[2] == 0xFF && dest.data[3] == 0xD9);
    cinfo.mem->self_destruct(
        reinterpret_cast<jpeg_common_struct*>(&cinfo));
}

struct SrcBuf {
    std::vector<uint8> data;
    std::size_t pos;
    jpeg_source_mgr mgr;
};
static uint8 SrcFill(jpeg_decompress_struct*) { return 0; }
static void SrcSkip(jpeg_decompress_struct* cinfo, long num) {
    auto* s = reinterpret_cast<SrcBuf*>(cinfo->client_data);
    // Advance within the already-buffered data.
    s->mgr.next_input_byte += num;
    s->mgr.bytes_in_buffer -= static_cast<std::size_t>(num);
}
static void SetupSrc(jpeg_decompress_struct& cinfo, SrcBuf& src,
                     const std::vector<uint8>& data) {
    src.data = data;
    src.mgr.next_input_byte = src.data.data();
    src.mgr.bytes_in_buffer = src.data.size();
    src.mgr.init_source = InitSource;
    src.mgr.fill_input_buffer = SrcFill;
    src.mgr.skip_input_data = SrcSkip;
    src.mgr.resync_to_restart = jpeg_resync_to_restart;
    src.mgr.term_source = TermSource;
    cinfo.src = &src.mgr;
    cinfo.client_data = &src;
}

static void TestMarkerReader() {
    InitErr();
    jpeg_decompress_struct cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    cinfo.err = &g_err;
    jinit_memory_mgr(reinterpret_cast<jpeg_common_struct*>(&cinfo));
    jinit_marker_reader(&cinfo);
    std::vector<uint8> stream = {
        0xFF, 0xD8,                                     // SOI
        0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0,  // APP0
        1, 1, 1, 0, 72, 0, 72, 0, 0,
        0xFF, 0xFE, 0x00, 0x05, 'a', 'b', 'c',          // COM
        0xFF, 0xDB, 0x00, 0x43, 0x00,                   // DQT
    };
    for (int i = 0; i < 64; i++)
        stream.push_back(static_cast<uint8>(i + 1));
    std::vector<uint8> tail = {
        0xFF, 0xC0, 0x00, 0x0B, 8, 0, 8, 0, 16, 1, 1, 0x21, 0,
        0xFF, 0xC4, 0x00, 0x14, 0x00,                   // DHT dc0
        1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0xFF, 0xDD, 0x00, 0x04, 0x00, 0x04,             // DRI 4
        0xFF, 0xDA, 0x00, 0x08, 1, 1, 0x00, 0, 63, 0,   // SOS
    };
    stream.insert(stream.end(), tail.begin(), tail.end());
    SrcBuf src;
    SetupSrc(cinfo, src, stream);
    g_huff_allocs = 0;
    int32 result = cinfo.marker->read_markers(&cinfo);
    CHECK(result == 1); // reached SOS
    CHECK(cinfo.saw_JFIF_marker == 1);
    CHECK(cinfo.X_density == 72);
    CHECK(cinfo.image_width == 16 && cinfo.image_height == 8);
    CHECK(cinfo.num_components == 1);
    CHECK(cinfo.comp_info[0].h_samp_factor == 2);
    CHECK(cinfo.restart_interval == 4);
    CHECK(cinfo.comps_in_scan == 1);
    CHECK(cinfo.Ss == 0 && cinfo.Se == 63);
    CHECK(g_huff_allocs == 1);
    CHECK(SawMsg(102)); // SOI trace
    CHECK(SawMsg(87));  // JFIF trace
    // EOI.
    std::vector<uint8> eoi = {0xFF, 0xD9};
    SetupSrc(cinfo, src, eoi);
    CHECK(cinfo.marker->read_markers(&cinfo) == 2);
    // Bad first marker -> error 53.
    cinfo.marker->reset_marker_reader(&cinfo);
    std::vector<uint8> bad = {0x00, 0x11};
    SetupSrc(cinfo, src, bad);
    bool threw = false;
    try {
        cinfo.marker->read_markers(&cinfo);
    } catch (TestError& e) {
        threw = e.code == 53;
    }
    CHECK(threw);
    // set_marker_processor: APPn ok, other -> error 68.
    jpeg_set_marker_processor(&cinfo, M_APP2, nullptr);
    threw = false;
    try {
        jpeg_set_marker_processor(&cinfo, M_SOF0, nullptr);
    } catch (TestError& e) {
        threw = e.code == 68;
    }
    CHECK(threw);
    // Resync: RST(desired-1) is ignored, then RST(desired)
    // is eaten.
    cinfo.unread_marker = M_RST7;
    std::vector<uint8> rst = {0xFF, 0xD0};
    SetupSrc(cinfo, src, rst);
    CHECK(jpeg_resync_to_restart(&cinfo, 0) == 1);
    CHECK(cinfo.unread_marker == 0);
    cinfo.mem->self_destruct(
        reinterpret_cast<jpeg_common_struct*>(&cinfo));
}

static void TestJpegCpp() {
    InitErr();
    g_log.clear();
    std::memset(&g_image, 0, sizeof(g_image));
    g_pixels.assign(4 * 4 * 4, 0xAB);
    g_image.width = 4;
    g_image.height = 2;
    g_image.cpPixels = g_pixels.data();
    // Compress to buffer.
    std::vector<char> out(1024, 0);
    char* out_ptr = out.data();
    uint32 size = static_cast<uint32>(out.size());
    JPegCompressScreenToBuffer(nullptr, &out_ptr, &size);
    // Quirk: 10 partial bytes copied, but offset advances by
    // the full 0x32000 staging buffer size.
    CHECK(size == 0x32000);
    CHECK(out[0] == 0 && out[9] == 9);
    // Compress to file.
    JPegCompressScreenToFile(nullptr, "test.jpg");
    CHECK(g_file.size() == 10);
    CHECK(g_file[0] == 0 && g_file[9] == 9);
    // Decompress to raster (stubbed scanlines).
    g_log.clear();
    jpeg_source_mgr src;
    std::memset(&src, 0, sizeof(src));
    uint8 raster[0x30];
    std::memset(raster, 0, sizeof(raster));
    raster[0x2E] = 1;
    CHECK(JPegDecompressToRaster(
              reinterpret_cast<RwRaster*>(raster), src) == 1);
    CHECK(pDst == nullptr);
    // Pixel at scanline+0x100: bytes 0,1,2 -> format 0x100.
    uint32 px;
    std::memcpy(&px, g_raster_mem.data(), 4);
    CHECK(px == ((0x100u << 24) | (0u << 16) | (1u << 8) | 2u));
    // Copy scanline helper.
    pDst = g_raster_mem.data();
    CHECK(CopyCameraRasterScanlineToTexture(
              reinterpret_cast<RwRaster*>(raster), 0, 0, 2) == 1);
    std::memcpy(&px, g_raster_mem.data(), 4);
    CHECK(px == ((0x100u << 24) | (0u << 16) | (1u << 8) | 2u));
    // VramFromBuffer null check + gallery buffer path.
    CHECK(JPegDecompressToVramFromBuffer(
              reinterpret_cast<RwRaster*>(raster), nullptr) == 0);
    static std::vector<char> gallery(0x32000, 0x5A);
    *reinterpret_cast<char**>(FrontEndMenuManager + 0x60) =
        gallery.data();
    char* dummy = gallery.data();
    CHECK(JPegDecompressToVramFromBuffer(
              reinterpret_cast<RwRaster*>(raster), &dummy) == 1);
    // HD fill/skip.
    g_file.assign(100, 0x11);
    g_file_pos = 0;
    jpeg_decompress_struct cinfo;
    std::memset(&cinfo, 0, sizeof(cinfo));
    jpeg_source_mgr src2;
    std::memset(&src2, 0, sizeof(src2));
    cinfo.src = &src2;
    // jpegFileHandle is file-local; set via ToFile path is not
    // possible here, so HDFill reads from handle 42 fake file
    // regardless (stub ignores handle).
    CHECK(HDFillInputBuffer(&cinfo) == 1);
    CHECK(src2.bytes_in_buffer == 100);
    HDSkipInputData(&cinfo, 10);
    CHECK(g_file_pos == 110);
}

int main() {
    TestMemoryMgr();
    TestVirtBackingStore();
    TestMarkerWriter();
    TestMarkerReader();
    TestJpegCpp();
    if (failures == 0)
        std::printf("ALL OK\n");
    else
        std::printf("%d FAILURES\n", failures);
    return failures ? 1 : 0;
}
