// Host tests for L14_libpng (pngrutil.c, 50 functions). Externals from
// other libpng/zlib chunks are stubbed here only, with their original
// (C linkage) names. Reversed != verified: these pin disassembly
// behaviour, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "library/libpng/L14PngRutil.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

// Stub state
std::vector<uint8> g_input;
std::size_t g_input_pos = 0;
struct PngError {
    std::string message;
};
std::string g_last_benign;
std::string g_last_warning;
int g_set_ihdr_calls = 0;
int g_set_text_calls = 0;
L14PngText g_last_text{};
int g_set_unknown_calls = 0;
int g_colorspace_sync_calls = 0;
int32 g_gamma = 0;
bool g_malloc_fail = false;

void Feed(const std::vector<uint8>& bytes) {
    g_input = bytes;
    g_input_pos = 0;
}

struct Fixture {
    L14PngStruct png{};
    L14PngInfo info{};
    Fixture() {
        png.mode = 1; // IHDR seen
        png.user_chunk_malloc_max = 0; // unlimited-ish
        png.IDAT_read_size = 1024;
    }
    ~Fixture() {
        std::free(png.read_buffer);
        std::free(png.big_row_buf);
        std::free(png.big_prev_row);
        std::free(png.unknown_chunk.data);
    }
};

uint32 Name(const char* n) {
    return (uint32(uint8(n[0])) << 24) | (uint32(uint8(n[1])) << 16) |
           (uint32(uint8(n[2])) << 8) | uint32(uint8(n[3]));
}
} // namespace

extern "C" {

[[noreturn]] void png_error(L14PngStruct*, const char* m) {
    throw PngError{m ? m : ""};
}
[[noreturn]] void png_chunk_error(L14PngStruct*, const char* m) {
    throw PngError{m ? m : ""};
}
void png_chunk_benign_error(L14PngStruct*, const char* m) {
    g_last_benign = m ? m : "";
}
void png_chunk_warning(L14PngStruct*, const char* m) {
    g_last_warning = m ? m : "";
}
void png_warning(L14PngStruct*, const char* m) { g_last_warning = m ? m : ""; }
void png_app_warning(L14PngStruct*, const char* m) {
    g_last_warning = m ? m : "";
}
void png_read_data(L14PngStruct*, uint8* data, std::size_t length) {
    for (std::size_t i = 0; i < length; ++i)
        data[i] = g_input_pos < g_input.size() ? g_input[g_input_pos++] : 0;
}
void png_calculate_crc(L14PngStruct* p, const uint8* data, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        p->crc = p->crc * 31 + data[i];
}
void png_reset_crc(L14PngStruct* p) { p->crc = 0; }
int png_sig_cmp(const uint8* sig, std::size_t start, std::size_t num) {
    static const uint8 kSig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    for (std::size_t i = 0; i < num && start + i < 8; ++i)
        if (sig[start + i] != kSig[start + i])
            return 1;
    return 0;
}
void* png_malloc_base(L14PngStruct*, std::size_t n) {
    return g_malloc_fail ? nullptr : std::malloc(n ? n : 1);
}
void* png_malloc(L14PngStruct*, std::size_t n) { return std::malloc(n ? n : 1); }
void* png_malloc_warn(L14PngStruct*, std::size_t n) {
    return g_malloc_fail ? nullptr : std::malloc(n ? n : 1);
}
void* png_calloc(L14PngStruct*, std::size_t n) { return std::calloc(1, n ? n : 1); }
void png_free(L14PngStruct*, void* p) { std::free(p); }
void png_free_data(L14PngStruct*, L14PngInfo*, uint32, int) {}
int png_zstream_error(L14PngStruct* p, int ret) {
    if (ret != 0 && ret != 1)
        p->zstream.msg = const_cast<char*>("zlib error");
    return ret;
}
char* png_safecat(char* buffer, std::size_t bufsize, std::size_t pos,
                  const char* string) {
    std::snprintf(buffer + pos, bufsize - pos, "%s", string);
    return buffer;
}
int png_check_fp_number(const char* string, std::size_t size, int* statep,
                        std::size_t* whereami) {
    std::size_t i = *whereami;
    bool any = false;
    bool nonzero = false;
    while (i < size && ((string[i] >= '0' && string[i] <= '9') ||
                        string[i] == '.')) {
        if (string[i] >= '1' && string[i] <= '9')
            nonzero = true;
        any = true;
        ++i;
    }
    *whereami = i;
    *statep = nonzero ? 0x108 : 0x100;
    return any ? 1 : 0;
}
void png_init_read_transformations(L14PngStruct*) {}
void png_colorspace_sync(L14PngStruct*, L14PngInfo*) {
    ++g_colorspace_sync_calls;
}
void png_colorspace_set_gamma(L14PngStruct*, L14PngColorspace*, int32 g) {
    g_gamma = g;
}
void png_colorspace_set_sRGB(L14PngStruct*, L14PngColorspace*, int) {}
void png_colorspace_set_chromaticities(L14PngStruct*, L14PngColorspace*,
                                       const int32*, int) {}
int png_icc_check_length(L14PngStruct*, L14PngColorspace*, const char*,
                         uint32) {
    return 1;
}
int png_icc_check_header(L14PngStruct*, L14PngColorspace*, const char*, uint32,
                         const uint8*, int) {
    return 1;
}
int png_icc_check_tag_table(L14PngStruct*, L14PngColorspace*, const char*,
                            uint32, const uint8*) {
    return 1;
}
void png_icc_set_sRGB(L14PngStruct*, L14PngColorspace*, const uint8*,
                      std::size_t) {}
void png_set_IHDR(L14PngStruct*, L14PngInfo*, uint32, uint32, int, int, int,
                  int, int) {
    ++g_set_ihdr_calls;
}
void png_set_PLTE(L14PngStruct*, L14PngInfo*, const L14PngColor*, int) {}
void png_set_sBIT(L14PngStruct*, L14PngInfo*, const L14PngColor8*) {}
void png_set_tRNS(L14PngStruct*, L14PngInfo*, const uint8*, int,
                  const L14PngColor16*) {}
void png_set_bKGD(L14PngStruct*, L14PngInfo*, const L14PngColor16*) {}
void png_set_hIST(L14PngStruct*, L14PngInfo*, const uint16*) {}
void png_set_pHYs(L14PngStruct*, L14PngInfo*, uint32, uint32, int) {}
void png_set_oFFs(L14PngStruct*, L14PngInfo*, int32, int32, int) {}
void png_set_pCAL(L14PngStruct*, L14PngInfo*, const char*, int32, int32, int,
                  int, const char*, char**) {}
void png_set_sCAL_s(L14PngStruct*, L14PngInfo*, int, const char*,
                    const char*) {}
void png_set_tIME(L14PngStruct*, L14PngInfo*, const L14PngTime*) {}
int png_set_text_2(L14PngStruct*, L14PngInfo*, const L14PngText* t, int) {
    ++g_set_text_calls;
    g_last_text = *t;
    return 0;
}
void png_set_sPLT(L14PngStruct*, L14PngInfo*, const L14PngSPLT*, int) {}
void png_set_eXIf_1(L14PngStruct*, L14PngInfo*, int32, uint8*) {}
void png_set_unknown_chunks(L14PngStruct*, L14PngInfo*,
                            const L14PngUnknownChunk*, int) {
    ++g_set_unknown_calls;
}
int inflate(L14ZStream* strm, int) {
    const uint32 n = strm->avail_in < strm->avail_out ? strm->avail_in
                                                       : strm->avail_out;
    std::memcpy(strm->next_out, strm->next_in, n);
    strm->next_in += n;
    strm->next_out += n;
    strm->avail_in -= n;
    strm->avail_out -= n;
    strm->total_out += n;
    return strm->avail_in == 0 ? 1 : 0;
}
int inflateReset(L14ZStream*) { return 0; }
int inflateInit_(L14ZStream*, const char*, int) { return 0; }

} // extern "C"

int main() {
    // Integer readers, including the get_int_32 sign-magnitude quirk.
    {
        const uint8 b[4] = {0x12, 0x34, 0x56, 0x78};
        CHECK(png_get_uint_32(b) == 0x12345678u);
        CHECK(png_get_uint_16(b) == 0x1234);
        const uint8 neg[4] = {0xff, 0xff, 0xff, 0xff};
        CHECK(png_get_int_32(neg) == -1);
        const uint8 minv[4] = {0x80, 0, 0, 0};
        CHECK(png_get_int_32(minv) == 0); // quirk, not INT32_MIN
        Fixture f;
        bool threw = false;
        try {
            png_get_uint_31(&f.png, minv);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "PNG unsigned integer out of range");
        }
        CHECK(threw);
    }
    // Chunk name / length checks.
    {
        Fixture f;
        bool threw = false;
        try {
            png_check_chunk_name(&f.png, Name("IHDR"));
        } catch (const PngError&) {
            threw = true;
        }
        CHECK(!threw);
        try {
            png_check_chunk_name(&f.png, Name("I1DR"));
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "invalid chunk type");
        }
        CHECK(threw);
        f.png.user_chunk_malloc_max = 10;
        threw = false;
        try {
            png_check_chunk_length(&f.png, 11);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "chunk data is too large");
        }
        CHECK(threw);
    }
    // CRC error/finish with stub crc = rolling hash.
    {
        Fixture f;
        f.png.chunk_name = Name("tEXt"); // ancillary
        f.png.flags = 0;
        f.png.crc = 0x01020304;
        Feed({1, 2, 3, 4});
        CHECK(png_crc_error(&f.png) == 0);
        Feed({9, 9, 9, 9});
        CHECK(png_crc_error(&f.png) == 1);
        f.png.flags = 0x300; // ancillary CRC not needed
        Feed({9, 9, 9, 9});
        CHECK(png_crc_error(&f.png) == 0);
    }
    // Signature.
    {
        Fixture f;
        f.png.sig_bytes = 0;
        Feed({137, 80, 78, 71, 13, 10, 26, 10});
        png_read_sig(&f.png, &f.info);
        CHECK(f.png.sig_bytes == 8);
        CHECK((f.png.mode & 0x1000) != 0);
        Fixture g;
        g.png.sig_bytes = 0;
        Feed({1, 2, 3, 4, 5, 6, 7, 8});
        bool threw = false;
        try {
            png_read_sig(&g.png, &g.info);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "Not a PNG file");
        }
        CHECK(threw);
    }
    // IHDR handler.
    {
        Fixture f;
        f.png.mode = 0;
        std::vector<uint8> ihdr = {0, 0, 0, 16, 0, 0, 0, 8, 8, 2, 0, 0, 0};
        ihdr.insert(ihdr.end(), {0, 0, 0, 0}); // CRC bytes (flags: skip)
        f.png.flags = 0x800; // critical CRC not needed
        Feed(ihdr);
        g_set_ihdr_calls = 0;
        png_handle_IHDR(&f.png, &f.info, 13);
        CHECK(f.png.width == 16 && f.png.height == 8);
        CHECK(f.png.channels == 3 && f.png.pixel_depth == 24);
        CHECK(f.png.rowbytes == 48);
        CHECK(g_set_ihdr_calls == 1);
        bool threw = false;
        try {
            png_handle_IHDR(&f.png, &f.info, 13);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "out of place");
        }
        CHECK(threw);
    }
    // gAMA.
    {
        Fixture f;
        f.png.flags = 0x300;
        f.png.chunk_name = Name("gAMA");
        Feed({0, 0, 0xaf, 0xc8, 0, 0, 0, 0}); // gamma 45000 + crc
        png_handle_gAMA(&f.png, &f.info, 4);
        CHECK(g_gamma == 45000);
    }
    // tEXt + chunk cache gate.
    {
        Fixture f;
        f.png.flags = 0x300;
        f.png.chunk_name = Name("tEXt");
        const char chunk[] = "Title\0Hello";
        std::vector<uint8> bytes(chunk, chunk + 11);
        bytes.insert(bytes.end(), {0, 0, 0, 0});
        Feed(bytes);
        g_set_text_calls = 0;
        png_handle_tEXt(&f.png, &f.info, 11);
        CHECK(g_set_text_calls == 1);
        CHECK(g_last_text.compression == -1);
        CHECK(std::string(g_last_text.key) == "Title");
        CHECK(std::string(g_last_text.text) == "Hello");
        // cache == 1: silently skipped
        Fixture g;
        g.png.user_chunk_cache_max = 1;
        g.png.flags = 0x300;
        g.png.chunk_name = Name("tEXt");
        Feed(bytes);
        g_set_text_calls = 0;
        png_handle_tEXt(&g.png, &g.info, 11);
        CHECK(g_set_text_calls == 0);
    }
    // Unknown chunk keep quirk: ALWAYS(3) cached but not saved,
    // IF_SAFE(2) ancillary saved.
    {
        Fixture f;
        f.png.chunk_name = Name("vpAg");
        f.png.flags = 0x300;
        Feed({'a', 'b', 0, 0, 0, 0});
        g_set_unknown_calls = 0;
        png_handle_unknown(&f.png, &f.info, 2, 3);
        CHECK(g_set_unknown_calls == 0);
        Fixture g;
        g.png.chunk_name = Name("vpAg");
        g.png.flags = 0x300;
        Feed({'a', 'b', 0, 0, 0, 0});
        png_handle_unknown(&g.png, &g.info, 2, 2);
        CHECK(g_set_unknown_calls == 1);
    }
    // Filters.
    {
        L14PngRowInfo ri{};
        ri.pixel_depth = 8;
        ri.rowbytes = 4;
        uint8 row[4] = {10, 1, 1, 1};
        const uint8 prev[4] = {5, 5, 5, 5};
        png_read_filter_row_sub(&ri, row, prev);
        CHECK(row[0] == 10 && row[1] == 11 && row[3] == 13);
        uint8 row2[4] = {1, 2, 3, 4};
        png_read_filter_row_up(&ri, row2, prev);
        CHECK(row2[0] == 6 && row2[3] == 9);
        uint8 row3[4] = {0, 0, 0, 0};
        png_read_filter_row_avg(&ri, row3, prev);
        CHECK(row3[0] == 2 && row3[1] == 3); // 5>>1, (2+5)>>1
        uint8 row4[4] = {0, 0, 0, 0};
        png_read_filter_row_paeth_1byte_pixel(&ri, row4, prev);
        CHECK(row4[0] == 5 && row4[1] == 5 && row4[3] == 5);
        ri.pixel_depth = 24;
        uint8 row5[6] = {0, 0, 0, 0, 0, 0};
        const uint8 prev5[6] = {1, 2, 3, 4, 5, 6};
        ri.rowbytes = 6;
        png_read_filter_row_paeth_multibyte_pixel(&ri, row5, prev5);
        CHECK(row5[0] == 1 && row5[3] == 4 && row5[5] == 6);
    }
    // read_filter_row dispatch + lazy init.
    {
        Fixture f;
        f.png.pixel_depth = 8;
        L14PngRowInfo ri{};
        ri.pixel_depth = 8;
        ri.rowbytes = 2;
        uint8 row[2] = {1, 1};
        const uint8 prev[2] = {10, 20};
        png_read_filter_row(&f.png, &ri, row, prev, 2); // up
        CHECK(row[0] == 11 && row[1] == 21);
        CHECK(f.png.read_filter[3] == png_read_filter_row_paeth_1byte_pixel);
        png_read_filter_row(&f.png, &ri, row, prev, 0); // invalid: no-op
        CHECK(row[0] == 11);
    }
    // combine_row plain copy + interlace mask path.
    {
        Fixture f;
        f.png.transformed_pixel_depth = 8;
        f.png.width = 4;
        uint8 rowbuf[5] = {0, 1, 2, 3, 4};
        f.png.row_buf = rowbuf;
        uint8 dp[4] = {0, 0, 0, 0};
        png_combine_row(&f.png, dp, 0);
        CHECK(dp[0] == 1 && dp[3] == 4);
        // interlaced pass 0, display=0: row_mask[0][2][0]=0x0f per byte
        f.png.interlaced = 1;
        f.png.transformations = 2;
        f.png.pass = 0;
        f.png.transformed_pixel_depth = 4;
        f.png.width = 8;
        uint8 rowbuf2[5] = {0, 0xab, 0xcd, 0xef, 0x12};
        f.png.row_buf = rowbuf2;
        uint8 dp2[4] = {0xff, 0xff, 0xff, 0xff};
        png_combine_row(&f.png, dp2, 0);
        CHECK(dp2[0] == 0xfb); // low nibble from sp, high kept
    }
    // do_read_interlace expansion.
    {
        L14PngRowInfo ri{};
        ri.width = 2;
        ri.pixel_depth = 8;
        uint8 row[16] = {7, 9};
        png_do_read_interlace(&ri, row, 0, 0); // inc 8
        CHECK(ri.width == 16);
        CHECK(row[0] == 7 && row[7] == 7 && row[8] == 9 && row[15] == 9);
        L14PngRowInfo ri1{};
        ri1.width = 2;
        ri1.pixel_depth = 1;
        uint8 row1[2] = {0x80, 0}; // pixels 1,0
        png_do_read_interlace(&ri1, row1, 6, 0); // inc 1
        CHECK(ri1.width == 2 && row1[0] == 0x80);
    }
    // inflate claim/read with stub inflate (identity copy).
    {
        Fixture f;
        f.png.chunk_name = Name("zTXt");
        CHECK(png_inflate_claim(&f.png, Name("zTXt")) == 0);
        Feed({'h', 'i', 0, 0, 0, 0});
        uint8 readbuf[1024];
        uint8 out[8] = {};
        uint32 chunk_bytes = 2;
        std::size_t out_size = 2;
        const int ret =
            png_inflate_read(&f.png, readbuf, &chunk_bytes, out, &out_size, 1);
        CHECK(ret == 1);
        CHECK(out[0] == 'h' && out[1] == 'i');
        CHECK(chunk_bytes == 0);
    }
    // start_row allocates buffers and claims IDAT; finish_row advances pass.
    {
        Fixture f;
        f.png.width = 16;
        f.png.height = 16;
        f.png.pixel_depth = 24;
        f.png.bit_depth = 8;
        f.png.color_type = 2;
        f.png.rowbytes = 48;
        png_read_start_row(&f.png);
        CHECK(f.png.big_row_buf != nullptr);
        CHECK(f.png.zowner == Name("IDAT"));
        CHECK((f.png.flags & 0x40) != 0);
        f.png.interlaced = 1;
        f.png.transformations = 0;
        f.png.pass = 0;
        f.png.num_rows = 2;
        f.png.row_number = 1;
        png_read_finish_row(&f.png);
        CHECK(f.png.pass == 1);
        CHECK(f.png.num_rows == 2); // (16-1+8-0)/8 = 2
        CHECK(f.png.iwidth == 2);   // (16-1+8-4)/8 = 2
    }
    // IDAT data through stub inflate.
    {
        Fixture f;
        f.png.chunk_name = Name("IDAT");
        f.png.idat_size = 3;
        f.png.flags = 0;
        Feed({'x', 'y', 'z'});
        uint8 out[3] = {};
        png_read_IDAT_data(&f.png, out, 3);
        CHECK(out[0] == 'x' && out[2] == 'z');
        CHECK((f.png.mode & 8) != 0);
    }

    if (g_failures == 0)
        std::printf("test_lib_l14_libpng: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
