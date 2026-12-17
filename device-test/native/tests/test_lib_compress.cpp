// Differential A/B: LIBRARY zlib 1.1.3 + libpng + jpeg pure helpers.
//
// Signatures/layouts copied from source/library/{zlib,libpng,jpeg}
// headers; symbol names exactly as ledger/functions-arm64.csv (zlib and
// libpng are plain C symbols, jpeg is C++-mangled). No source headers
// are included: every ABI type below is a local adapter.
//
// NOTE (documented in L47Zlib.h): the reversed deflate/inflate public
// API delegates to platform zlib, so compressed BYTES may legitimately
// differ from the original 1.1.3 output. These cases therefore never
// memcmp compressed output across sides; instead they cross-roundtrip
// (orig compress -> rev uncompress and rev compress -> orig
// uncompress) and compare return codes, lengths and decompressed data.
#include "../framework.h"
#include <cstdlib>
#include <vector>

namespace {

using u8 = std::uint8_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i32 = std::int32_t;
using i16 = std::int16_t;

// ---- zlib (L47Zlib.h / L48ZlibInf.h) ---------------------------------
// z_stream_s, 0x70 bytes, LP64 offsets TERAMATI in L48ZlibInf.h.
struct ZStream {
    const u8* next_in;   // 0x00
    u32 avail_in;        // 0x08
    u32 pad0c;
    u64 total_in;        // 0x10
    u8* next_out;        // 0x18
    u32 avail_out;       // 0x20
    u32 pad24;
    u64 total_out;       // 0x28
    const char* msg;     // 0x30
    void* state;         // 0x38
    void* (*zalloc)(void*, u32, u32);  // 0x40
    void (*zfree)(void*, void*);       // 0x48
    void* opaque;        // 0x50
    i32 data_type;       // 0x58
    u32 pad5c;
    u64 adler;           // 0x60
    u64 reserved;        // 0x68
};
static_assert(sizeof(ZStream) == 0x70, "z_stream_s size");
static_assert(offsetof(ZStream, avail_in) == 0x08, "offset");
static_assert(offsetof(ZStream, total_in) == 0x10, "offset");
static_assert(offsetof(ZStream, next_out) == 0x18, "offset");
static_assert(offsetof(ZStream, avail_out) == 0x20, "offset");
static_assert(offsetof(ZStream, total_out) == 0x28, "offset");
static_assert(offsetof(ZStream, msg) == 0x30, "offset");
static_assert(offsetof(ZStream, zalloc) == 0x40, "offset");
static_assert(offsetof(ZStream, zfree) == 0x48, "offset");
static_assert(offsetof(ZStream, opaque) == 0x50, "offset");
static_assert(offsetof(ZStream, adler) == 0x60, "offset");

using CrcFn = u64 (*)(u64, const u8*, u32);  // crc32 / adler32
using GetCrcTableFn = const u64* (*)();
using CompressFn = int (*)(u8*, u64*, const u8*, u64);
using Compress2Fn = int (*)(u8*, u64*, const u8*, u64, int);
using UncompressFn = int (*)(u8*, u64*, const u8*, u64);
using ZlibVersionFn = const char* (*)();
using ZErrorFn = const char* (*)(int);
using DeflateInitFn = int (*)(ZStream*, int, const char*, int);
using InflateInitFn = int (*)(ZStream*, const char*, int);
using ZStreamFn = int (*)(ZStream*, int);   // deflate / inflate
using ZEndFn = int (*)(ZStream*);           // deflateEnd / inflateEnd

constexpr int kZOk = 0;
constexpr int kZStreamEnd = 1;
constexpr int kZFinish = 4;

// ---- libpng (L12Png.h) ------------------------------------------------
// png_struct_def is 0x520 bytes; crc (uint32) at 0x284 (TERAMATI).
constexpr size_t kPngStructSize = 0x520;
constexpr size_t kPngCrcOffset = 0x284;
using PngSigCmpFn = i32 (*)(const u8*, size_t, size_t);
using PngResetCrcFn = void (*)(void*);
using PngCalcCrcFn = void (*)(void*, const u8*, size_t);
using PngCheckFpStringFn = i32 (*)(const char*, size_t);
using PngCheckFpNumberFn = i32 (*)(const char*, size_t, i32*, size_t*);
using PngMuldivFn = i32 (*)(i32*, i32, i32, i32);
using PngAccessVersionFn = u32 (*)();
using PngSafecatFn = size_t (*)(char*, size_t, size_t, const char*);

// ---- jpeg (L08/L09/L10/L11Jpeg.h, C++ linkage in the original) --------
// JHUFF_TBL: bits[17]@0x00, huffval[256]@0x11, sent_table@0x111, 0x112.
struct JHuffTbl {
    u8 bits[17];
    u8 huffval[256];
    u8 sent_table;
};
static_assert(sizeof(JHuffTbl) == 0x112, "JHUFF_TBL size");
// c_derived_tbl 0x500: ehufco[256]@0, ehufsi[256]@0x400.
struct CDerivedTbl {
    u32 ehufco[256];
    char ehufsi[256];
};
static_assert(sizeof(CDerivedTbl) == 0x500, "c_derived_tbl size");
// d_derived_tbl 0x598: maxcode[18], valoffset[18], pub@0x90,
// look_nbits[256]@0x98, look_sym[256]@0x498.
struct DDerivedTbl {
    i32 maxcode[18];
    i32 valoffset[18];
    JHuffTbl* pub;
    i32 look_nbits[256];
    u8 look_sym[256];
};
static_assert(sizeof(DDerivedTbl) == 0x598, "d_derived_tbl size");
static_assert(offsetof(DDerivedTbl, pub) == 0x90, "offset");
static_assert(offsetof(DDerivedTbl, look_nbits) == 0x98, "offset");
static_assert(offsetof(DDerivedTbl, look_sym) == 0x498, "offset");

using JdivRoundUpFn = long (*)(long, long);
using JpegQualityScalingFn = int (*)(int);
using JpegFdctFloatFn = void (*)(float*);
using JpegIdctFloatFn = void (*)(void*, void*, i16*, u8**, u32);
using JpegMakeCDerivedFn = void (*)(void*, u8, int, CDerivedTbl**);
using JpegMakeDDerivedFn = void (*)(void*, u8, int, DDerivedTbl**);
using JpegStdErrorFn = void* (*)(void*);

// Fake jpeg cinfo: err@0x00, mem@0x08 in both compress (0x1F8) and
// decompress (0x258) structs; dc/ac_huff_tbl_ptrs at 0x80/0xA0
// (compress) and 0xD8/0xF8 (decompress); sample_range_limit@0x188
// (decompress). Only the slots the tested helpers touch are filled.
struct FakeErr {
    void (*error_exit)(void*);
    u8 pad[0xA8 - 8];
};
struct FakeMem {
    void* (*alloc_small)(void*, int, size_t);  // 0x00
    u8 pad[0x68 - 8];
};
void FakeErrorExit(void*) { std::abort(); }  // valid inputs never hit it
void* FakeAllocSmall(void*, int, size_t n) { return std::malloc(n); }

struct FakeCinfo {
    u8 bytes[0x258];
    FakeErr err;
    FakeMem mem;
    FakeCinfo() {
        std::memset(bytes, 0, sizeof bytes);
        std::memset(&err, 0, sizeof err);
        std::memset(&mem, 0, sizeof mem);
        err.error_exit = &FakeErrorExit;
        mem.alloc_small = &FakeAllocSmall;
        *reinterpret_cast<void**>(bytes + 0x00) = &err;
        *reinterpret_cast<void**>(bytes + 0x08) = &mem;
    }
    void setPtr(size_t off, void* p) {
        *reinterpret_cast<void**>(bytes + off) = p;
    }
};

// Standard JPEG Annex K DC luminance table (valid Huffman input).
JHuffTbl MakeStdDcLumTbl() {
    JHuffTbl t{};
    const u8 bits[17] = {0, 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
    const u8 vals[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    std::memcpy(t.bits, bits, sizeof bits);
    std::memcpy(t.huffval, vals, sizeof vals);
    t.sent_table = 0;
    return t;
}
// Standard AC luminance table (162 symbols).
JHuffTbl MakeStdAcLumTbl() {
    JHuffTbl t{};
    const u8 bits[17] = {0, 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d};
    static const u8 vals[162] = {
        0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,0x41,0x06,
        0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,
        0x23,0x42,0xb1,0xc1,0x15,0x52,0xd1,0xf0,0x24,0x33,0x62,0x72,
        0x82,0x09,0x0a,0x16,0x17,0x18,0x19,0x1a,0x25,0x26,0x27,0x28,
        0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,
        0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,
        0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,
        0x76,0x77,0x78,0x79,0x7a,0x83,0x84,0x85,0x86,0x87,0x88,0x89,
        0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,
        0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,
        0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,
        0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe1,0xe2,
        0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,0xf3,0xf4,
        0xf5,0xf6,0xf7,0xf8,0xf9,0xfa};
    std::memcpy(t.bits, bits, sizeof bits);
    std::memcpy(t.huffval, vals, sizeof vals);
    t.sent_table = 0;
    return t;
}

// Shared payload sets: empty, 1 byte, patterns, random 64 KiB.
std::vector<std::vector<u8>> Payloads(dt::Ctx& c) {
    std::vector<std::vector<u8>> out;
    out.emplace_back();                       // empty
    out.push_back({0x00});                    // 1 byte
    out.push_back({0xFF});
    out.emplace_back(64, 0x00);               // zeros
    out.emplace_back(4096, 'A');              // run
    std::vector<u8> pat(8192);
    for (size_t i = 0; i < pat.size(); ++i) pat[i] = u8(i * 31 + (i >> 3));
    out.push_back(pat);                       // pattern
    std::vector<u8> rnd(65536);
    for (auto& b : rnd) b = u8(c.irand(0, 255));
    out.push_back(rnd);                       // random 64 KiB
    std::vector<u8> mix(65536);
    for (size_t i = 0; i < mix.size(); ++i)
        mix[i] = (i / 251) % 3 == 0 ? u8(c.irand(0, 255)) : u8(i & 0x3F);
    out.push_back(mix);                       // compressible 64 KiB
    return out;
}

bool StrEq(dt::Ctx& c, const char* a, const char* b, const char* what) {
    bool ok = (a == b) || (a && b && std::strcmp(a, b) == 0);
    if (!ok) {
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s (orig=%s rev=%s)", what,
                      a ? a : "(null)", b ? b : "(null)");
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
    return ok;
}

} // namespace

DT_TEST(lib, zlib_checksums,
        "crc32", "adler32", "get_crc_table", "zlibVersion", "zError") {
    CrcFn oCrc, rCrc, oAdl, rAdl;
    GetCrcTableFn oTbl, rTbl;
    ZlibVersionFn oVer, rVer;
    ZErrorFn oErr, rErr;
    if (!c.pair("crc32", oCrc, rCrc)) return;
    if (!c.pair("adler32", oAdl, rAdl)) return;
    if (!c.pair("get_crc_table", oTbl, rTbl)) return;
    if (!c.pair("zlibVersion", oVer, rVer)) return;
    if (!c.pair("zError", oErr, rErr)) return;

    const u64* ot = oTbl();
    const u64* rt = rTbl();
    c.check(ot != nullptr && rt != nullptr, "get_crc_table non-null");
    if (ot && rt) c.expectMem(ot, rt, 256 * sizeof(u64), "get_crc_table[256]");

    StrEq(c, oVer(), rVer(), "zlibVersion");
    // zError indexes a 10-entry table by (2 - err) with NO bounds
    // check in the original (0x2b6828), so only err -7..2 is in-domain.
    for (int e = -7; e <= 2; ++e) StrEq(c, oErr(e), rErr(e), "zError code");

    const u64 inits[] = {0, 1, 0xFFFFFFFFull, 0x12345678ull,
                         0xFFFFFFFFFFFFFFFFull};
    for (const auto& data : Payloads(c)) {
        for (u64 init : inits) {
            const u8* p = data.empty() ? nullptr : data.data();
            c.expectEq(oCrc(init, p, u32(data.size())),
                       rCrc(init, p, u32(data.size())), "crc32 one-shot");
            c.expectEq(oAdl(init, p, u32(data.size())),
                       rAdl(init, p, u32(data.size())), "adler32 one-shot");
            // Chained in uneven chunks must agree step by step too.
            u64 oc = init, rc = init, oa = init, ra = init;
            size_t pos = 0;
            while (pos < data.size()) {
                size_t n = data.size() - pos;
                if (n > 997) n = 997;
                oc = oCrc(oc, data.data() + pos, u32(n));
                rc = rCrc(rc, data.data() + pos, u32(n));
                oa = oAdl(oa, data.data() + pos, u32(n));
                ra = rAdl(ra, data.data() + pos, u32(n));
                pos += n;
            }
            c.expectEq(oc, rc, "crc32 chained");
            c.expectEq(oa, ra, "adler32 chained");
        }
    }
    // Known-answer sanity (both sides, catches a shared misread).
    const u8* digits = reinterpret_cast<const u8*>("123456789");
    c.expectEq(oCrc(0, digits, 9), u64(0xCBF43926), "crc32 KAT orig");
    c.expectEq(rCrc(0, digits, 9), u64(0xCBF43926), "crc32 KAT rev");
    const u8* wiki = reinterpret_cast<const u8*>("Wikipedia");
    c.expectEq(oAdl(1, wiki, 9), u64(0x11E60398), "adler32 KAT orig");
    c.expectEq(rAdl(1, wiki, 9), u64(0x11E60398), "adler32 KAT rev");
}

DT_TEST(lib, zlib_compress_roundtrip,
        "compress", "compress2", "uncompress") {
    CompressFn oComp, rComp;
    Compress2Fn oComp2, rComp2;
    UncompressFn oUnc, rUnc;
    if (!c.pair("compress", oComp, rComp)) return;
    if (!c.pair("compress2", oComp2, rComp2)) return;
    if (!c.pair("uncompress", oUnc, rUnc)) return;

    const int levels[] = {-1, 0, 1, 6, 9};
    for (const auto& data : Payloads(c)) {
        const u8* src = data.empty() ? reinterpret_cast<const u8*>("")
                                     : data.data();
        const size_t cap = data.size() + data.size() / 10 + 1024;
        for (int level : levels) {
            // compress2 on each side, uncompress on the OTHER side.
            for (int dir = 0; dir < 2; ++dir) {
                Compress2Fn comp = dir ? rComp2 : oComp2;
                UncompressFn unc = dir ? oUnc : rUnc;
                std::vector<u8> packed(cap, 0xA5);
                u64 packedLen = cap;
                int rc = comp(packed.data(), &packedLen, src,
                              data.size(), level);
                c.expectEq(rc, kZOk, "compress2 ret");
                if (rc != kZOk) continue;
                c.check(packedLen > 0 && packedLen <= cap,
                        "compress2 packedLen sane");
                std::vector<u8> back(data.size() + 16, 0x5A);
                u64 backLen = data.size();
                int urc = unc(back.data(), &backLen, packed.data(),
                              packedLen);
                c.expectEq(urc, kZOk, "cross uncompress ret");
                c.expectEq(backLen, u64(data.size()),
                           "cross uncompress len");
                if (!data.empty())
                    c.expectMem(back.data(), data.data(), data.size(),
                                "cross roundtrip data");
            }
        }
        // Plain compress() (default level), cross both ways.
        for (int dir = 0; dir < 2; ++dir) {
            CompressFn comp = dir ? rComp : oComp;
            UncompressFn unc = dir ? oUnc : rUnc;
            std::vector<u8> packed(cap, 0xA5);
            u64 packedLen = cap;
            int rc = comp(packed.data(), &packedLen, src, data.size());
            c.expectEq(rc, kZOk, "compress ret");
            if (rc != kZOk) continue;
            std::vector<u8> back(data.size() + 16, 0x5A);
            u64 backLen = data.size();
            c.expectEq(unc(back.data(), &backLen, packed.data(), packedLen),
                       kZOk, "compress cross uncompress ret");
            c.expectEq(backLen, u64(data.size()), "compress cross len");
            if (!data.empty())
                c.expectMem(back.data(), data.data(), data.size(),
                            "compress cross data");
        }
        if (data.size() < 64) continue;
        // Error paths must agree: truncated stream, corrupt Adler,
        // too-small destination.
        std::vector<u8> packed(cap, 0);
        u64 packedLen = cap;
        if (oComp(packed.data(), &packedLen, src, data.size()) != kZOk)
            continue;
        std::vector<u8> back(data.size(), 0);
        u64 bl1 = data.size(), bl2 = data.size();
        int e1 = oUnc(back.data(), &bl1, packed.data(), packedLen / 2);
        int e2 = rUnc(back.data(), &bl2, packed.data(), packedLen / 2);
        c.expectEq(e1, e2, "uncompress truncated ret agrees");
        c.check(e1 != kZOk, "uncompress truncated fails");
        std::vector<u8> corrupt = packed;
        corrupt[packedLen - 1] ^= 0xFF;  // Adler-32 tail
        bl1 = bl2 = data.size();
        e1 = oUnc(back.data(), &bl1, corrupt.data(), packedLen);
        e2 = rUnc(back.data(), &bl2, corrupt.data(), packedLen);
        c.expectEq(e1, e2, "uncompress corrupt-adler ret agrees");
        c.check(e1 != kZOk, "uncompress corrupt-adler fails");
        bl1 = bl2 = data.size() / 2;
        e1 = oUnc(back.data(), &bl1, packed.data(), packedLen);
        e2 = rUnc(back.data(), &bl2, packed.data(), packedLen);
        c.expectEq(e1, e2, "uncompress small-dest ret agrees");
        c.check(e1 != kZOk, "uncompress small-dest fails");
    }
}

DT_TEST(lib, zlib_stream_deflate_inflate,
        "deflateInit_", "deflate", "deflateEnd",
        "inflateInit_", "inflate", "inflateEnd", "zlibVersion") {
    DeflateInitFn oDInit, rDInit;
    InflateInitFn oIInit, rIInit;
    ZStreamFn oDef, rDef, oInf, rInf;
    ZEndFn oDEnd, rDEnd, oIEnd, rIEnd;
    ZlibVersionFn oVer, rVer;
    if (!c.pair("deflateInit_", oDInit, rDInit)) return;
    if (!c.pair("inflateInit_", oIInit, rIInit)) return;
    if (!c.pair("deflate", oDef, rDef)) return;
    if (!c.pair("inflate", oInf, rInf)) return;
    if (!c.pair("deflateEnd", oDEnd, rDEnd)) return;
    if (!c.pair("inflateEnd", oIEnd, rIEnd)) return;
    if (!c.pair("zlibVersion", oVer, rVer)) return;

    struct Side {
        DeflateInitFn dInit; ZStreamFn def; ZEndFn dEnd;
        InflateInitFn iInit; ZStreamFn inf; ZEndFn iEnd;
        const char* ver;
    };
    const Side sides[2] = {
        {oDInit, oDef, oDEnd, oIInit, oInf, oIEnd, oVer()},
        {rDInit, rDef, rDEnd, rIInit, rInf, rIEnd, rVer()},
    };
    const int levels[] = {0, 1, 6, 9, -1};

    for (const auto& data : Payloads(c)) {
        for (int level : levels) {
            for (int dir = 0; dir < 2; ++dir) {
                const Side& enc = sides[dir];
                const Side& dec = sides[dir ^ 1];
                // Encode with one side, feeding/draining in small
                // chunks so avail_in/avail_out accounting is exercised.
                std::vector<u8> packed;
                {
                    ZStream zs{};
                    int rc = enc.dInit(&zs, level, enc.ver,
                                       int(sizeof(ZStream)));
                    c.expectEq(rc, kZOk, "deflateInit_ ret");
                    if (rc != kZOk) continue;
                    size_t pos = 0;
                    u8 chunk[13];
                    int guard = 0;
                    // Refill next_in only once avail_in is drained:
                    // overwriting it discards unconsumed input and
                    // truncates the stream (adapter bug, was Z_BUF_ERROR).
                    do {
                        if (zs.avail_in == 0 && pos < data.size()) {
                            size_t n = data.size() - pos;
                            if (n > 7) n = 7;
                            zs.next_in = data.data() + pos;
                            zs.avail_in = u32(n);
                            pos += n;
                        }
                        if (data.empty() && zs.next_in == nullptr)
                            zs.next_in = chunk;
                        const int flush =
                            pos >= data.size() ? kZFinish : 0;
                        zs.next_out = chunk;
                        zs.avail_out = sizeof chunk;
                        rc = enc.def(&zs, flush);
                        packed.insert(packed.end(), chunk,
                                      chunk + (sizeof chunk -
                                               zs.avail_out));
                    } while (rc == kZOk && ++guard < 1000000);
                    c.expectEq(rc, kZStreamEnd, "deflate stream end");
                    c.expectEq(zs.total_in, u64(data.size()),
                               "deflate total_in");
                    c.expectEq(zs.total_out, u64(packed.size()),
                               "deflate total_out");
                    c.expectEq(enc.dEnd(&zs), kZOk, "deflateEnd ret");
                    if (rc != kZStreamEnd) continue;
                }
                // Decode with the other side, same small chunks.
                {
                    ZStream zs{};
                    int rc = dec.iInit(&zs, dec.ver, int(sizeof(ZStream)));
                    c.expectEq(rc, kZOk, "inflateInit_ ret");
                    if (rc != kZOk) continue;
                    std::vector<u8> back;
                    size_t pos = 0;
                    u8 chunk[11];
                    int guard = 0;
                    do {
                        if (zs.avail_in == 0 && pos < packed.size()) {
                            size_t n = packed.size() - pos;
                            if (n > 5) n = 5;
                            zs.next_in = packed.data() + pos;
                            zs.avail_in = u32(n);
                            pos += n;
                        }
                        zs.next_out = chunk;
                        zs.avail_out = sizeof chunk;
                        rc = dec.inf(&zs, 0);
                        back.insert(back.end(), chunk,
                                    chunk + (sizeof chunk -
                                             zs.avail_out));
                    } while (rc == kZOk && ++guard < 1000000);
                    c.expectEq(rc, kZStreamEnd, "inflate stream end");
                    c.expectEq(zs.total_out, u64(data.size()),
                               "inflate total_out");
                    c.expectEq(dec.iEnd(&zs), kZOk, "inflateEnd ret");
                    c.expectEq(back.size(), data.size(), "stream len");
                    if (!data.empty() && back.size() == data.size())
                        c.expectMem(back.data(), data.data(), data.size(),
                                    "stream cross data");
                }
            }
        }
    }
    // Bad stream_size / version must be rejected identically.
    for (int dir = 0; dir < 2; ++dir) {
        ZStream a{}, b{};
        int ra = sides[0].dInit(&a, 6, sides[0].ver, 8);
        int rb = sides[1].dInit(&b, 6, sides[1].ver, 8);
        c.expectEq(ra, rb, "deflateInit_ bad size agrees");
        c.check(ra != kZOk, "deflateInit_ bad size fails");
        if (ra == kZOk) sides[0].dEnd(&a);
        if (rb == kZOk) sides[1].dEnd(&b);
        ZStream d{}, e{};
        ra = sides[0].iInit(&d, "9.9.9", int(sizeof(ZStream)));
        rb = sides[1].iInit(&e, "9.9.9", int(sizeof(ZStream)));
        c.expectEq(ra, rb, "inflateInit_ bad version agrees");
        c.check(ra != kZOk, "inflateInit_ bad version fails");
        if (ra == kZOk) sides[0].iEnd(&d);
        if (rb == kZOk) sides[1].iEnd(&e);
        break;
    }
}

DT_TEST(lib, png_crc_chunk_helpers,
        "png_sig_cmp", "png_reset_crc", "png_calculate_crc",
        "png_check_fp_string", "png_check_fp_number", "png_muldiv",
        "png_access_version_number", "png_safecat") {
    PngSigCmpFn oSig, rSig;
    PngResetCrcFn oReset, rReset;
    PngCalcCrcFn oCalc, rCalc;
    PngCheckFpStringFn oFpStr, rFpStr;
    PngCheckFpNumberFn oFpNum, rFpNum;
    PngMuldivFn oMul, rMul;
    PngAccessVersionFn oVer, rVer;
    PngSafecatFn oCat, rCat;
    if (!c.pair("png_sig_cmp", oSig, rSig)) return;
    if (!c.pair("png_reset_crc", oReset, rReset)) return;
    if (!c.pair("png_calculate_crc", oCalc, rCalc)) return;
    if (!c.pair("png_check_fp_string", oFpStr, rFpStr)) return;
    if (!c.pair("png_check_fp_number", oFpNum, rFpNum)) return;
    if (!c.pair("png_muldiv", oMul, rMul)) return;
    if (!c.pair("png_access_version_number", oVer, rVer)) return;
    if (!c.pair("png_safecat", oCat, rCat)) return;

    c.expectEq(oVer(), rVer(), "png_access_version_number");

    // Signature compare: exact, prefixes, offsets, corruptions, random.
    const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    for (size_t start = 0; start < 8; ++start)
        for (size_t n = 0; n + start <= 8; ++n)
            c.expectEq(oSig(sig, start, n), rSig(sig, start, n),
                       "png_sig_cmp exact");
    for (int i = 0; i < 500; ++i) {
        u8 buf[16];
        for (auto& b : buf) b = u8(c.irand(0, 255));
        if (i % 3 == 0) std::memcpy(buf, sig, 8);
        size_t start = size_t(c.irand(0, 8));
        size_t n = size_t(c.irand(0, int(8 - start)));
        c.expectEq(oSig(buf, start, n), rSig(buf, start, n),
                   "png_sig_cmp random");
    }

    // CRC state in a zeroed fake png_struct: reset + calculate over
    // chunk-name-like and payload data, whole struct compared (any
    // stray write outside crc@0x284 shows up).
    std::vector<u8> a(kPngStructSize), b(kPngStructSize);
    auto pngCrc = [&](u8* s) {
        return *reinterpret_cast<u32*>(s + kPngCrcOffset);
    };
    for (const auto& data : Payloads(c)) {
        std::fill(a.begin(), a.end(), 0);
        std::fill(b.begin(), b.end(), 0);
        oReset(a.data());
        rReset(b.data());
        c.expectMem(a.data(), b.data(), kPngStructSize, "png_reset_crc");
        const u8* p = data.empty() ? sig : data.data();
        // Two calls: chunk name then payload, like real chunk reading.
        oCalc(a.data(), reinterpret_cast<const u8*>("IHDR"), 4);
        rCalc(b.data(), reinterpret_cast<const u8*>("IHDR"), 4);
        oCalc(a.data(), p, data.size());
        rCalc(b.data(), p, data.size());
        c.expectEq(pngCrc(a.data()), pngCrc(b.data()),
                   "png_calculate_crc value");
        c.expectMem(a.data(), b.data(), kPngStructSize,
                    "png_calculate_crc struct");
        // Reset again mid-stream and recalculate from scratch.
        oReset(a.data());
        rReset(b.data());
        oCalc(a.data(), p, data.size());
        rCalc(b.data(), p, data.size());
        c.expectMem(a.data(), b.data(), kPngStructSize,
                    "png crc reset+recalc");
    }

    // Floating-point string validation (pure).
    const char* fps[] = {"", "0", "1", "-1", "+1.5", "3.14159", "1e10",
                         "1E-10", ".5", "5.", "-.5e+2", "abc", "1a",
                         "1.2.3", "e10", "--1", " 1", "1 ", "inf",
                         "NaN", "0x10", "1e", "1e+", ".", "-", "+",
                         "12345678901234567890", "1e999", "0.000001"};
    for (const char* s : fps) {
        size_t n = std::strlen(s);
        c.expectEq(oFpStr(s, n), rFpStr(s, n), "png_check_fp_string");
        i32 st1 = 0, st2 = 0;
        size_t w1 = 0, w2 = 0;
        i32 r1 = oFpNum(s, n, &st1, &w1);
        i32 r2 = rFpNum(s, n, &st2, &w2);
        c.expectEq(r1, r2, "png_check_fp_number ret");
        c.expectEq(st1, st2, "png_check_fp_number state");
        c.expectEq(w1, w2, "png_check_fp_number where");
        // Truncated lengths too.
        if (n > 1) {
            c.expectEq(oFpStr(s, n - 1), rFpStr(s, n - 1),
                       "png_check_fp_string trunc");
            st1 = st2 = 0; w1 = w2 = 0;
            c.expectEq(oFpNum(s, n - 1, &st1, &w1),
                       rFpNum(s, n - 1, &st2, &w2),
                       "png_check_fp_number trunc");
            c.expectEq(st1, st2, "png_check_fp_number trunc state");
            c.expectEq(w1, w2, "png_check_fp_number trunc where");
        }
    }

    // png_muldiv: overflow-aware (a*b)/c with rounding; c==0 included
    // only if both sides agree it is handled (it returns failure).
    const i32 triples[][3] = {
        {0, 0, 1}, {1, 1, 1}, {100, 100, 3}, {-100, 100, 3},
        {100, -100, 3}, {-100, -100, 3}, {100, 100, -3},
        {2147483647, 2, 3}, {-2147483647 - 1, 2, 3},
        {1000000, 1000000, 7}, {5, 5, 0}, {0, 5, 0},
        {1, 1, 2147483647}, {2147483647, 2147483647, 2147483647},
    };
    for (auto& t : triples) {
        i32 res1 = 0x12345678, res2 = 0x12345678;
        i32 r1 = oMul(&res1, t[0], t[1], t[2]);
        i32 r2 = rMul(&res2, t[0], t[1], t[2]);
        c.expectEq(r1, r2, "png_muldiv ret");
        c.expectEq(res1, res2, "png_muldiv res");
    }
    for (int i = 0; i < 2000; ++i) {
        i32 x = c.irand(-100000000, 100000000);
        i32 y = c.irand(-100000, 100000);
        i32 z = c.irand(-100000, 100000);
        if (z == 0) z = 1;
        i32 res1 = 0, res2 = 0;
        c.expectEq(oMul(&res1, x, y, z), rMul(&res2, x, y, z),
                   "png_muldiv random ret");
        c.expectEq(res1, res2, "png_muldiv random res");
    }

    // png_safecat: bounded append, truncation, pos past end.
    struct CatCase { size_t bufsize; size_t pos; const char* add; };
    const CatCase cats[] = {
        {16, 0, "hello"}, {16, 5, " world"}, {8, 0, "0123456789"},
        {8, 7, "xyz"}, {8, 8, "xyz"}, {8, 20, "xyz"}, {1, 0, "a"},
        {0, 0, "a"}, {16, 0, ""}, {4, 2, "abcdef"},
    };
    for (const auto& cc : cats) {
        char buf1[32], buf2[32];
        std::memset(buf1, 'Q', sizeof buf1);
        std::memset(buf2, 'Q', sizeof buf2);
        if (cc.pos < sizeof buf1) buf1[cc.pos < 16 ? cc.pos : 15] = 0;
        std::memcpy(buf2, buf1, sizeof buf2);
        size_t r1 = oCat(buf1, cc.bufsize, cc.pos, cc.add);
        size_t r2 = rCat(buf2, cc.bufsize, cc.pos, cc.add);
        c.expectEq(r1, r2, "png_safecat ret");
        c.expectMem(buf1, buf2, sizeof buf1, "png_safecat buffer");
    }
}

DT_TEST(lib, jpeg_huffman_dct_helpers,
        "_Z13jdiv_round_upll", "_Z20jpeg_quality_scalingi",
        "_Z15jpeg_fdct_floatPf",
        "_Z15jpeg_idct_floatP22jpeg_decompress_struct"
        "P19jpeg_component_infoPsPPhj",
        "_Z23jpeg_make_c_derived_tblP20jpeg_compress_structhi"
        "PP13c_derived_tbl",
        "_Z23jpeg_make_d_derived_tblP22jpeg_decompress_structhi"
        "PP13d_derived_tbl",
        "_Z14jpeg_std_errorP14jpeg_error_mgr") {
    JdivRoundUpFn oDiv, rDiv;
    JpegQualityScalingFn oQual, rQual;
    JpegFdctFloatFn oFdct, rFdct;
    JpegIdctFloatFn oIdct, rIdct;
    JpegMakeCDerivedFn oCMake, rCMake;
    JpegMakeDDerivedFn oDmake, rDmake;
    JpegStdErrorFn oStdErr, rStdErr;
    if (!c.pair("_Z13jdiv_round_upll", oDiv, rDiv)) return;
    if (!c.pair("_Z20jpeg_quality_scalingi", oQual, rQual)) return;
    if (!c.pair("_Z15jpeg_fdct_floatPf", oFdct, rFdct)) return;
    if (!c.pair("_Z15jpeg_idct_floatP22jpeg_decompress_struct"
                "P19jpeg_component_infoPsPPhj", oIdct, rIdct)) return;
    if (!c.pair("_Z23jpeg_make_c_derived_tblP20jpeg_compress_structhi"
                "PP13c_derived_tbl", oCMake, rCMake)) return;
    if (!c.pair("_Z23jpeg_make_d_derived_tblP22jpeg_decompress_structhi"
                "PP13d_derived_tbl", oDmake, rDmake)) return;
    if (!c.pair("_Z14jpeg_std_errorP14jpeg_error_mgr", oStdErr, rStdErr))
        return;

    const long divs[][2] = {{0, 1}, {1, 1}, {7, 2}, {8, 2}, {100, 8},
                            {65535, 8}, {1920, 16}, {1, 1000000},
                            {1000000000L, 3}, {5, 5}, {6, 5}};
    for (auto& d : divs)
        c.expectEq(oDiv(d[0], d[1]), rDiv(d[0], d[1]), "jdiv_round_up");
    for (int i = 0; i < 1000; ++i) {
        long x = c.irand(0, 100000000);
        long y = c.irand(1, 100000);
        c.expectEq(oDiv(x, y), rDiv(x, y), "jdiv_round_up random");
    }
    for (int q = -10; q <= 110; ++q)
        c.expectEq(oQual(q), rQual(q), "jpeg_quality_scaling");

    // jpeg_std_error: function/table pointers legitimately differ
    // between the two libraries; compare the scalar fields and that
    // every slot is filled on both sides.
    {
        alignas(8) u8 e1[0xA8], e2[0xA8];
        std::memset(e1, 0xA5, sizeof e1);
        std::memset(e2, 0xA5, sizeof e2);
        void* p1 = oStdErr(e1);
        void* p2 = rStdErr(e2);
        c.check(p1 == e1 && p2 == e2, "jpeg_std_error returns arg");
        for (size_t off = 0; off < 0x28; off += 8)
            c.check(*reinterpret_cast<void**>(e1 + off) != nullptr &&
                    *reinterpret_cast<void**>(e2 + off) != nullptr,
                    "jpeg_std_error fn slots filled");
        c.expectMem(e1 + 0x28, e2 + 0x28, 0x88 - 0x28,
                    "jpeg_std_error msg fields");
        c.expectMem(e1 + 0x90, e2 + 0x90, 4, "jpeg_std_error last msg");
        c.expectMem(e1 + 0xA0, e2 + 0xA0, 8, "jpeg_std_error addon");
    }

    // Forward DCT on one 8x8 float block (in place, stateless).
    for (int trial = 0; trial < 300; ++trial) {
        float a[64], b[64];
        for (int i = 0; i < 64; ++i) {
            float v;
            if (trial == 0) v = 0.f;
            else if (trial == 1) v = 128.f;
            else if (trial == 2) v = float(i - 32);
            else v = c.frand(-512.f, 512.f);
            a[i] = b[i] = v;
        }
        oFdct(a);
        rFdct(b);
        c.expectMem(a, b, sizeof a, "jpeg_fdct_float block");
    }

    // Inverse DCT: fake decompress cinfo (sample_range_limit@0x188)
    // and component (dct_table@0x58, 64 floats). Identical range-limit
    // table on both sides; output rows compared byte-exact.
    {
        static u8 rangeLimit[0x80 + 0x400];
        for (int i = 0; i < 0x400; ++i) {
            int v = i - 0x80;  // idx space after the +0x80 bias
            rangeLimit[0x80 + i] = u8(v < 0 ? 0 : v > 255 ? 255 : v);
        }
        for (int trial = 0; trial < 300; ++trial) {
            float dct[64];
            i16 coef[64];
            for (int i = 0; i < 64; ++i) {
                dct[i] = trial == 0 ? 1.f : c.frand(0.01f, 4.f);
                coef[i] = trial == 0 ? i16(0)
                        : trial == 1 ? i16(i == 0 ? 512 : 0)
                        : i16(c.irand(-256, 256));
            }
            u8 out1[8][16], out2[8][16];
            std::memset(out1, 0xA5, sizeof out1);
            std::memset(out2, 0xA5, sizeof out2);
            u8* rows1[8];
            u8* rows2[8];
            for (int i = 0; i < 8; ++i) {
                rows1[i] = out1[i];
                rows2[i] = out2[i];
            }
            alignas(8) u8 comp[0x60];
            std::memset(comp, 0, sizeof comp);
            *reinterpret_cast<float**>(comp + 0x58) = dct;
            FakeCinfo ci1, ci2;
            ci1.setPtr(0x188, rangeLimit);
            ci2.setPtr(0x188, rangeLimit);
            oIdct(ci1.bytes, comp, coef, rows1, 3);
            rIdct(ci2.bytes, comp, coef, rows2, 3);
            c.expectMem(out1, out2, sizeof out1, "jpeg_idct_float rows");
        }
    }

    // Huffman derived tables from the standard Annex K tables, DC and
    // AC, encoder and decoder sides. alloc_small is our malloc wrapper
    // on both sides, so the only pointer in the result (d pub) is
    // normalised before the memcmp and checked separately.
    const JHuffTbl tbls[2] = {MakeStdDcLumTbl(), MakeStdAcLumTbl()};
    for (int isDC = 0; isDC <= 1; ++isDC) {
        JHuffTbl t1 = tbls[isDC ? 0 : 1];
        JHuffTbl t2 = tbls[isDC ? 0 : 1];
        {
            FakeCinfo ci1, ci2;
            ci1.setPtr(isDC ? 0x80 : 0xA0, &t1);  // compress dc/ac
            ci2.setPtr(isDC ? 0x80 : 0xA0, &t2);
            CDerivedTbl* d1 = nullptr;
            CDerivedTbl* d2 = nullptr;
            oCMake(ci1.bytes, u8(isDC), 0, &d1);
            rCMake(ci2.bytes, u8(isDC), 0, &d2);
            c.check(d1 != nullptr && d2 != nullptr,
                    "jpeg_make_c_derived_tbl alloc");
            if (d1 && d2)
                c.expectMem(d1, d2, sizeof(CDerivedTbl),
                            "jpeg_make_c_derived_tbl table");
            std::free(d1);
            std::free(d2);
        }
        {
            FakeCinfo ci1, ci2;
            ci1.setPtr(isDC ? 0xD8 : 0xF8, &t1);  // decompress dc/ac
            ci2.setPtr(isDC ? 0xD8 : 0xF8, &t2);
            DDerivedTbl* d1 = nullptr;
            DDerivedTbl* d2 = nullptr;
            oDmake(ci1.bytes, u8(isDC), 0, &d1);
            rDmake(ci2.bytes, u8(isDC), 0, &d2);
            c.check(d1 != nullptr && d2 != nullptr,
                    "jpeg_make_d_derived_tbl alloc");
            if (d1 && d2) {
                c.check(d1->pub == &t1 && d2->pub == &t2,
                        "jpeg_make_d_derived_tbl pub");
                d1->pub = nullptr;
                d2->pub = nullptr;
                c.expectMem(d1, d2, sizeof(DDerivedTbl),
                            "jpeg_make_d_derived_tbl table");
            }
            std::free(d1);
            std::free(d2);
        }
        c.expectMem(&t1, &t2, sizeof(JHuffTbl),
                    "huff source table untouched");
    }
}
