// Tests for chunk L48_zlib (source/library/zlib/L48ZlibInf.*).
// Platform zlib is used only to *produce* raw deflate streams and
// to satisfy compress/uncompress's deflateInit_/inflateInit_
// dependencies; all inflate-side decoding under test is L48 code.
#include "../source/library/zlib/L48ZlibInf.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

// Platform zlib entry points used only as a stream producer /
// cross-check (declared here instead of <zlib.h>, whose z_stream
// type would clash with L48's identical-layout ZStream).
extern "C" {
int deflateInit2_(void* strm, int level, int method, int window_bits,
                  int mem_level, int strategy, const char* version,
                  int stream_size);
unsigned long deflateBound(void* strm, unsigned long source_len);
unsigned long adler32(unsigned long adler, const unsigned char* buf,
                      unsigned int len);
unsigned long crc32(unsigned long crc, const unsigned char* buf,
                    unsigned int len);
const char* zlibVersion();
}

namespace z = gtasa::lib::zlib113;

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_failures++;                                               \
        }                                                               \
    } while (0)

static void* test_alloc(void*, z::uInt items, z::uInt size) {
    return std::calloc(items, size);
}
static void test_free(void*, void* p) { std::free(p); }

// Raw deflate (wbits=-15) via platform zlib.
static std::vector<unsigned char> raw_deflate(
    const std::vector<unsigned char>& in, int level, int strategy = 0) {
    z::ZStream strm{};
    deflateInit2_(&strm, level, 8 /*Z_DEFLATED*/, -15, 8, strategy,
                  zlibVersion(), static_cast<int>(sizeof(strm)));
    std::vector<unsigned char> out(deflateBound(&strm, in.size()) + 64);
    strm.next_in = in.data();
    strm.avail_in = static_cast<z::uInt>(in.size());
    strm.next_out = out.data();
    strm.avail_out = static_cast<z::uInt>(out.size());
    int r = deflate(&strm, 4 /*Z_FINISH*/);
    CHECK(r == 1 /*Z_STREAM_END*/);
    out.resize(strm.total_out);
    deflateEnd(&strm);
    return out;
}

// Decode a raw deflate stream through L48 inflate_blocks, feeding
// input and draining output in the given chunk sizes.
static std::vector<unsigned char> blocks_decode(
    const std::vector<unsigned char>& in, size_t in_chunk,
    size_t out_chunk, z::CheckFn checkfn = nullptr,
    z::uLong* check_out = nullptr, int window = 32768) {
    z::ZStream strm{};
    strm.zalloc = test_alloc;
    strm.zfree = test_free;
    auto* s = z::inflate_blocks_new(&strm, checkfn, window);
    CHECK(s != nullptr);
    std::vector<unsigned char> out;
    std::vector<unsigned char> buf(out_chunk);
    size_t pos = 0;
    int r = z::kZOk;
    for (int guard = 0; guard < 1000000; guard++) {
        if (strm.avail_in == 0 && pos < in.size()) {
            size_t n = in.size() - pos;
            if (n > in_chunk) n = in_chunk;
            strm.next_in = in.data() + pos;
            strm.avail_in = static_cast<z::uInt>(n);
            pos += n;
        }
        strm.next_out = buf.data();
        strm.avail_out = static_cast<z::uInt>(buf.size());
        const z::uLong before = strm.total_out;
        r = z::inflate_blocks(s, &strm, r);
        out.insert(out.end(), buf.data(),
                   buf.data() + (strm.total_out - before));
        if (r == z::kZStreamEnd) break;
        CHECK(r == z::kZOk);
        if (r != z::kZOk) break;
        if (pos >= in.size() && strm.avail_in == 0 &&
            strm.total_out == before) {
            CHECK(false && "decoder stalled");
            break;
        }
    }
    CHECK(r == z::kZStreamEnd);
    if (check_out != nullptr) {
        z::uLong c = 0;
        z::inflate_blocks_reset(s, &strm, &c);
        *check_out = c;
        CHECK(s->mode == 0);
    }
    CHECK(z::inflate_blocks_free(s, &strm) == 0);
    return out;
}

static std::vector<unsigned char> pattern(size_t n, int kind) {
    std::vector<unsigned char> v(n);
    unsigned x = 12345;
    for (size_t i = 0; i < n; i++) {
        x = x * 1103515245 + 12345;
        switch (kind) {
        case 0: v[i] = static_cast<unsigned char>(x >> 16); break;
        case 1: v[i] = static_cast<unsigned char>("abcd"[i % 4]); break;
        case 2: v[i] = static_cast<unsigned char>(i % 251); break;
        default: v[i] = static_cast<unsigned char>((x >> 24) & 3); break;
        }
    }
    return v;
}

int main() {
    // zutil
    CHECK(std::strcmp(z::zlibVersion(), "1.1.3") == 0);
    CHECK(std::strcmp(z::zError(2), "need dictionary") == 0);
    CHECK(std::strcmp(z::zError(1), "stream end") == 0);
    CHECK(std::strcmp(z::zError(0), "") == 0);
    CHECK(std::strcmp(z::zError(-3), "data error") == 0);
    CHECK(std::strcmp(z::zError(-6), "incompatible version") == 0);
    void* mem = z::zcalloc(nullptr, 4, 8);
    CHECK(mem != nullptr);
    CHECK(static_cast<unsigned char*>(mem)[31] == 0);
    z::zcfree(nullptr, mem);

    // adler32 / crc32 known vectors + null behaviour
    const auto* hello =
        reinterpret_cast<const z::Byte*>("hello world");
    CHECK(z::adler32(1, hello, 11) == 0x1a0b045dUL);
    CHECK(z::adler32(0, nullptr, 0) == 1);
    CHECK(z::adler32(1, hello, 0) == 1);
    const auto* digits = reinterpret_cast<const z::Byte*>("123456789");
    CHECK(z::crc32(0, digits, 9) == 0xcbf43926UL);
    CHECK(z::crc32(123, nullptr, 0) == 0);
    CHECK(z::get_crc_table()[1] == 0x77073096UL);
    CHECK(z::get_crc_table()[255] == 0x2d02ef8dUL);
    // incremental == one-shot, cross-check with platform
    auto big = pattern(100000, 0);
    z::uLong a = z::adler32(1, big.data(), 50000);
    a = z::adler32(a, big.data() + 50000, 50000);
    CHECK(a == ::adler32(1, big.data(), big.size()));
    z::uLong c = z::crc32(0, big.data(), 50000);
    c = z::crc32(c, big.data() + 50000, 50000);
    CHECK(c == ::crc32(0, big.data(), big.size()));

    // compress / compress2 / uncompress via platform deflate/inflate
    {
        auto in = pattern(5000, 1);
        std::vector<unsigned char> comp(in.size() + 1024);
        z::uLong comp_len = comp.size();
        CHECK(z::compress2(comp.data(), &comp_len, in.data(),
                           in.size(), 9) == 0);
        std::vector<unsigned char> back(in.size());
        z::uLong back_len = back.size();
        CHECK(z::uncompress(back.data(), &back_len, comp.data(),
                            comp_len) == 0);
        CHECK(back_len == in.size() && back == in);
        comp_len = comp.size();
        CHECK(z::compress(comp.data(), &comp_len, in.data(),
                          in.size()) == 0);
        // length that does not fit uInt -> Z_BUF_ERROR
        z::uLong huge = 0x100000000UL;
        CHECK(z::compress(comp.data(), &huge, in.data(), in.size()) ==
              z::kZBufError);
        z::uLong small = 4;
        CHECK(z::uncompress(back.data(), &small, comp.data(),
                            comp_len) == z::kZBufError);
    }

    // inflate_blocks: stored / fixed / dynamic / fast paths,
    // one-shot and chunked both ways.
    struct Case {
        std::vector<unsigned char> data;
        int level;
        int strategy;
    };
    std::vector<Case> cases = {
        {{}, 6, 0},
        {{'x'}, 6, 0},
        {pattern(100, 2), 0, 0},        // stored
        {pattern(70000, 0), 0, 0},      // stored, multi-block
        {pattern(300, 1), 6, 4 /*Z_FIXED*/},  // fixed trees
        {pattern(5000, 3), 9, 0},       // dynamic trees
        {pattern(200000, 1), 9, 0},     // long matches, fast path
        {pattern(200000, 0), 1, 0},     // incompressible-ish
        {pattern(100000, 2), 6, 0},
    };
    for (const auto& cs : cases) {
        auto comp = raw_deflate(cs.data, cs.level, cs.strategy);
        CHECK(blocks_decode(comp, comp.size() + 1, cs.data.size() + 64) ==
              cs.data);
        CHECK(blocks_decode(comp, 1, 1) == cs.data);
        CHECK(blocks_decode(comp, 7, 13) == cs.data);
        CHECK(blocks_decode(comp, 4096, 258) == cs.data);
    }

    // checkfn (adler) runs over output; reset reports the check.
    {
        auto data = pattern(50000, 3);
        auto comp = raw_deflate(data, 9);
        z::uLong check = 0;
        auto out = blocks_decode(
            comp, 1024, 1024,
            [](z::uLong adler, const z::Byte* buf, z::uInt len) {
                return z::adler32(adler, buf, len);
            },
            &check);
        CHECK(out == data);
        CHECK(check == z::adler32(1, data.data(), data.size()));
    }

    // Small window wrap-around.
    {
        auto data = pattern(5000, 1);
        auto comp = raw_deflate(data, 9);
        CHECK(blocks_decode(comp, 64, 64, nullptr, nullptr, 512) ==
              data);
    }

    // Dictionary preset + sync point + corrupt stream.
    {
        z::ZStream strm{};
        strm.zalloc = test_alloc;
        strm.zfree = test_free;
        auto* s = z::inflate_blocks_new(&strm, nullptr, 32768);
        CHECK(s != nullptr);
        CHECK(z::inflate_blocks_sync_point(s) == 0);
        const unsigned char dict[] = "hello hello hello ";
        z::inflate_set_dictionary(s, dict, sizeof(dict) - 1);
        CHECK(s->read == s->window + sizeof(dict) - 1);
        CHECK(s->write == s->read);
        // invalid block type (BTYPE=3, BFINAL=1 -> bits 111)
        unsigned char bad = 0x07;
        strm.next_in = &bad;
        strm.avail_in = 1;
        unsigned char obuf[16];
        strm.next_out = obuf;
        strm.avail_out = sizeof(obuf);
        int r = z::inflate_blocks(s, &strm, 0);
        CHECK(r == z::kZDataError);
        CHECK(std::strcmp(strm.msg, "invalid block type") == 0);
        CHECK(s->mode == 9);
        // BAD mode keeps returning data error
        CHECK(z::inflate_blocks(s, &strm, 0) == z::kZDataError);
        z::inflate_blocks_reset(s, &strm, nullptr);
        CHECK(s->mode == 0);
        CHECK(z::inflate_blocks_free(s, &strm) == 0);
    }

    // huft_build / trees error paths.
    {
        z::ZStream strm{};
        strm.zalloc = test_alloc;
        strm.zfree = test_free;
        std::vector<z::Huft> hp(1440);
        // all-zero lengths: empty tree, bb = 0
        z::uInt lens[19] = {0};
        z::uInt bb = 7;
        z::Huft* tb = nullptr;
        CHECK(z::inflate_trees_bits(lens, &bb, &tb, hp.data(),
                                    &strm) == z::kZDataError);
        CHECK(std::strcmp(strm.msg,
                          "incomplete dynamic bit lengths tree") == 0);
        // oversubscribed: three 1-bit codes
        lens[0] = lens[1] = lens[2] = 1;
        bb = 7;
        CHECK(z::inflate_trees_bits(lens, &bb, &tb, hp.data(),
                                    &strm) == z::kZDataError);
        CHECK(std::strcmp(strm.msg,
                          "oversubscribed dynamic bit lengths tree") ==
              0);
        // valid complete code: lengths 1,2,3,3
        std::memset(lens, 0, sizeof(lens));
        lens[0] = 1; lens[1] = 2; lens[2] = 3; lens[3] = 3;
        bb = 7;
        CHECK(z::inflate_trees_bits(lens, &bb, &tb, hp.data(),
                                    &strm) == 0);
        CHECK(tb == hp.data());
        // fixed trees
        z::uInt bl = 0, bd = 0;
        z::Huft *tl = nullptr, *td = nullptr;
        CHECK(z::inflate_trees_fixed(&bl, &bd, &tl, &td) == 0);
        CHECK(bl == 9 && bd == 5 && tl != nullptr && td != nullptr);
        // dynamic: no literal lengths at all -> incomplete
        z::uInt c[288] = {0};
        bl = 9; bd = 6;
        CHECK(z::inflate_trees_dynamic(257, 1, c, &bl, &bd, &tl, &td,
                                       hp.data(), &strm) ==
              z::kZDataError);
        CHECK(std::strcmp(strm.msg,
                          "incomplete literal/length tree") == 0);
    }

    // inflate_flush directly: wrap copy + checkfn + buf-error lift.
    {
        z::ZStream strm{};
        strm.zalloc = test_alloc;
        strm.zfree = test_free;
        auto* s = z::inflate_blocks_new(
            &strm,
            [](z::uLong adler, const z::Byte* buf, z::uInt len) {
                return z::adler32(adler, buf, len);
            },
            16);
        CHECK(s != nullptr);
        std::memcpy(s->window, "0123456789abcdef", 16);
        s->read = s->window + 12;
        s->write = s->window + 4;  // 8 bytes pending across wrap
        unsigned char obuf[16] = {0};
        strm.next_out = obuf;
        strm.avail_out = sizeof(obuf);
        int r = z::inflate_flush(s, &strm, z::kZBufError);
        CHECK(r == z::kZOk);
        CHECK(strm.total_out == 8);
        CHECK(std::memcmp(obuf, "cdef0123", 8) == 0);
        CHECK(s->check ==
              z::adler32(1, reinterpret_cast<const z::Byte*>("cdef0123"),
                         8));
        CHECK(z::inflate_blocks_free(s, &strm) == 0);
    }

    if (g_failures == 0) std::printf("all L48 zlib tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
