// Host tests for RwBinMatrix (babinmtx.cpp). No device, no game
// process. Externals already reversed elsewhere (RwMatrix.cpp,
// RwBinary.cpp, stream/error TUs) are stubbed weak with recording
// fakes so this TU links standalone; strong definitions win at
// integration. No libc/libm/std::/new/delete/vtable stubs (the
// test itself may use the standard library).
#undef NDEBUG
#include "../source/game/Renderer/RwBinMatrix.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording fakes (weak: reversed in other TUs) -----------------
struct FakeStream {
    std::vector<uint8> in;
    size_t pos = 0;
    std::vector<uint8> out;
};
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}

static bool g_findOk = true;
static uint32 g_findLength = 0x34, g_findVersion = 0x36003;
static uint32 g_findType = 0;
static bool g_findVersionNull = false;
__attribute__((weak)) RwBool RwStreamFindChunk(RwStream*, uint32 type,
                                               uint32* length,
                                               uint32* version) {
    g_findType = type;
    g_findVersionNull = version == nullptr;
    if (!g_findOk)
        return 0;
    if (length)
        *length = g_findLength;
    if (version)
        *version = g_findVersion;
    return 1;
}
static std::vector<uint32> g_readLengths;
__attribute__((weak)) uint32 RwStreamRead(RwStream* stream,
                                          void* buffer,
                                          uint32 length) {
    g_readLengths.push_back(length);
    FakeStream& s = *reinterpret_cast<FakeStream*>(stream);
    size_t avail = s.in.size() - s.pos;
    size_t n = avail < length ? avail : length;
    std::memcpy(buffer, s.in.data() + s.pos, n);
    s.pos += n;
    return static_cast<uint32>(n);
}
static bool g_writeOk = true;
__attribute__((weak)) RwStream* RwStreamWrite(RwStream* stream,
                                              const void* buffer,
                                              uint32 length) {
    if (!g_writeOk)
        return nullptr;
    FakeStream& s = *reinterpret_cast<FakeStream*>(stream);
    const uint8* p = static_cast<const uint8*>(buffer);
    s.out.insert(s.out.end(), p, p + length);
    return stream;
}
static std::vector<uint32> g_skips;
__attribute__((weak)) RwStream* RwStreamSkip(RwStream* stream,
                                             uint32 length) {
    g_skips.push_back(length);
    return stream;
}
struct HeaderCall {
    int32 type, size;
    uint32 version, build;
};
static std::vector<HeaderCall> g_headers;
static int g_failHeaderAt = -1;
__attribute__((weak)) RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32 version,
    uint32 buildNum) {
    int idx = static_cast<int>(g_headers.size());
    g_headers.push_back({type, size, version, buildNum});
    return idx == g_failHeaderAt ? nullptr : stream;
}
static std::vector<uint32> g_memNative, g_memLE, g_memReal, g_memFloat;
__attribute__((weak)) void* RwMemNative32(void* mem, uint32 size) {
    g_memNative.push_back(size);
    return mem;
}
__attribute__((weak)) void* RwMemLittleEndian32(void* mem,
                                                 uint32 size) {
    g_memLE.push_back(size);
    return mem;
}
__attribute__((weak)) void* RwMemRealToFloat32(void* mem,
                                                uint32 size) {
    g_memReal.push_back(size);
    return mem;
}
__attribute__((weak)) void* RwMemFloat32ToReal(void* mem,
                                                uint32 size) {
    g_memFloat.push_back(size);
    return mem;
}
static std::vector<int32> g_rwerrorCodes;
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g_rwerrorCodes.push_back(code);
    return code;
}
struct ErrorStorage {
    int32 pluginID, errorCode;
};
static std::vector<ErrorStorage> g_errors;
__attribute__((weak)) void RwErrorSet(RwError* error) {
    g_errors.push_back(*reinterpret_cast<ErrorStorage*>(error));
}
struct OrthoCall {
    const RwMatrixTag* in;
    RwMatrixTag* out;
    uint32 outFlagsBefore;
};
static std::vector<OrthoCall> g_ortho;
__attribute__((weak)) RwMatrixTag* RwMatrixOrthoNormalize(
    RwMatrixTag* out, const RwMatrixTag* in) {
    g_ortho.push_back({in, out, out->flags});
    *out = *in;
    out->right.x += 100.0f; // marker: proves the copy was streamed
    return out;
}
static RwMatrixTag g_created;
static bool g_failCreate = false;
static int g_createCalls = 0;
__attribute__((weak)) RwMatrixTag* RwMatrixCreate() {
    ++g_createCalls;
    return g_failCreate ? nullptr : &g_created;
}

static void Reset() {
    g_findOk = true;
    g_findLength = 0x34;
    g_findVersion = 0x36003;
    g_writeOk = true;
    g_failHeaderAt = -1;
    g_failCreate = false;
    g_createCalls = 0;
    g_readLengths.clear();
    g_skips.clear();
    g_headers.clear();
    g_memNative.clear();
    g_memLE.clear();
    g_memReal.clear();
    g_memFloat.clear();
    g_rwerrorCodes.clear();
    g_errors.clear();
    g_ortho.clear();
}

static RwMatrixTag MakeMatrix(uint32 flags) {
    RwMatrixTag m{};
    m.right = {1, 2, 3};
    m.up = {4, 5, 6};
    m.at = {7, 8, 9};
    m.pos = {10, 11, 12};
    m.flags = flags;
    m.pad1 = 0xA1;
    m.pad2 = 0xA2;
    m.pad3 = 0xA3;
    return m;
}
static std::vector<uint8> ChunkBytes(int32 type) {
    rwStreamMatrix c{};
    c.right = {1, 2, 3};
    c.up = {4, 5, 6};
    c.at = {7, 8, 9};
    c.pos = {10, 11, 12};
    c.type = type;
    std::vector<uint8> b(0x34);
    std::memcpy(b.data(), &c, 0x34);
    return b;
}
static float OutFloat(const FakeStream& s, size_t off) {
    float f;
    std::memcpy(&f, s.out.data() + off, 4);
    return f;
}
static int32 OutInt(const FakeStream& s, size_t off) {
    int32 v;
    std::memcpy(&v, s.out.data() + off, 4);
    return v;
}

int main() {
    // GetSize: always 0x40, pointer ignored.
    CHECK(RwMatrixStreamGetSize(nullptr) == 0x40);
    RwMatrixTag m = MakeMatrix(0x20003);
    CHECK(RwMatrixStreamGetSize(&m) == 0x40);

    // Write, both low bits set: ortho-normalized copy streamed,
    // copy flags preset 0, headers 0x0D/0x40 then 1/0x34.
    Reset();
    FakeStream s;
    CHECK(RwMatrixStreamWrite(&m, AsStream(s)) == &m);
    CHECK(g_ortho.size() == 1 && g_ortho[0].in == &m &&
          g_ortho[0].out != &m && g_ortho[0].outFlagsBefore == 0);
    CHECK(g_headers.size() == 2 && g_headers[0].type == 0xD &&
          g_headers[0].size == 0x40 && g_headers[1].type == 1 &&
          g_headers[1].size == 0x34 &&
          g_headers[0].version == 0x36003 &&
          g_headers[0].build == 0xFFFF &&
          g_headers[1].version == 0x36003 &&
          g_headers[1].build == 0xFFFF);
    CHECK(s.out.size() == 0x34 && OutFloat(s, 0) == 101.0f &&
          OutFloat(s, 0xC) == 4.0f && OutFloat(s, 0x24) == 10.0f &&
          OutInt(s, 0x30) == 3);
    CHECK(g_memReal.size() == 4 && g_memLE.size() == 1 &&
          g_memLE[0] == 0x34 && g_errors.empty());

    // Write, one/no low bits: plain copy, type = flags & 3.
    for (uint32 flags : {1u, 2u, 0xFFFFFFFCu, 0x20000u}) {
        Reset();
        FakeStream s2;
        RwMatrixTag mm = MakeMatrix(flags);
        CHECK(RwMatrixStreamWrite(&mm, AsStream(s2)) == &mm);
        CHECK(g_ortho.empty() && s2.out.size() == 0x34 &&
              OutFloat(s2, 0) == 1.0f &&
              OutInt(s2, 0x30) == static_cast<int32>(flags & 3u));
    }

    // Write failures: header 1, header 2, payload.
    for (int failAt : {0, 1}) {
        Reset();
        g_failHeaderAt = failAt;
        FakeStream s3;
        CHECK(RwMatrixStreamWrite(&m, AsStream(s3)) == nullptr);
        CHECK(g_headers.size() == static_cast<size_t>(failAt + 1) &&
              s3.out.empty() && g_errors.size() == 1 &&
              g_errors[0].pluginID == 0 &&
              g_errors[0].errorCode ==
                  static_cast<int32>(0x8000001Cu));
    }
    Reset();
    g_writeOk = false;
    FakeStream s4;
    CHECK(RwMatrixStreamWrite(&m, AsStream(s4)) == nullptr);
    CHECK(g_errors.size() == 1 &&
          g_errors[0].errorCode == static_cast<int32>(0x8000001Cu));

    // ChunkInfoRead success with trailing chunk bytes to skip.
    Reset();
    g_findLength = 0x40;
    FakeStream s5;
    s5.in = ChunkBytes(0x20003);
    s5.in.resize(0x40, 0xEE);
    rwStreamMatrix chunk;
    std::memset(static_cast<void*>(&chunk), 0xEE, sizeof(chunk));
    int32 size = -7;
    CHECK(RwMatrixChunkInfoRead(AsStream(s5), &chunk, &size) ==
          &chunk);
    CHECK(g_findType == 1 && g_findVersionNull && size == 0x4C &&
          g_skips.size() == 1 && g_skips[0] == 0xC &&
          chunk.right.x == 1.0f && chunk.pos.z == 12.0f &&
          chunk.type == 0x20003);
    CHECK(g_memNative.size() == 1 && g_memNative[0] == 0x34 &&
          g_memFloat.size() == 4 && g_errors.empty());

    // ChunkInfoRead exact length: skip 0. Short chunk: skip
    // underflows (quirk), still succeeds on a full 0x34 read.
    Reset();
    FakeStream s6;
    s6.in = ChunkBytes(1);
    CHECK(RwMatrixChunkInfoRead(AsStream(s6), &chunk, &size) ==
          &chunk);
    CHECK(size == 0x40 && g_skips.size() == 1 && g_skips[0] == 0);
    Reset();
    g_findLength = 0x20;
    FakeStream s7;
    s7.in = ChunkBytes(2);
    CHECK(RwMatrixChunkInfoRead(AsStream(s7), &chunk, &size) ==
          &chunk);
    CHECK(size == 0x2C && g_skips.size() == 1 &&
          g_skips[0] == 0x20u - 0x34u);

    // ChunkInfoRead find failure: output/size untouched.
    Reset();
    g_findOk = false;
    FakeStream s8;
    std::memset(static_cast<void*>(&chunk), 0xEE, sizeof(chunk));
    size = -7;
    CHECK(RwMatrixChunkInfoRead(AsStream(s8), &chunk, &size) ==
          nullptr);
    CHECK(size == -7 && chunk.right.x != 0.0f &&
          g_errors.size() == 1 && g_errors[0].pluginID == 0 &&
          g_errors[0].errorCode == static_cast<int32>(0x8000001Au));

    // ChunkInfoRead short read: zeroed first, size untouched.
    Reset();
    FakeStream s9;
    s9.in = ChunkBytes(3);
    s9.in.resize(0x10);
    std::memset(static_cast<void*>(&chunk), 0xEE, sizeof(chunk));
    size = -7;
    CHECK(RwMatrixChunkInfoRead(AsStream(s9), &chunk, &size) ==
          nullptr);
    CHECK(size == -7 && chunk.at.x == 0.0f && chunk.type == 0 &&
          g_skips.empty() && g_errors.size() == 1 &&
          g_errors[0].errorCode == static_cast<int32>(0x8000001Au));

    // StreamRead type 3: in-place ortho, pads untouched.
    Reset();
    FakeStream s10;
    s10.in = ChunkBytes(3);
    RwMatrixTag dst = MakeMatrix(0xDEAD);
    CHECK(RwMatrixStreamRead(AsStream(s10), &dst) == &dst);
    CHECK(!g_findVersionNull && g_readLengths.size() == 1 &&
          g_readLengths[0] == 0x34 && g_ortho.size() == 1 &&
          g_ortho[0].in == &dst && g_ortho[0].out == &dst &&
          g_ortho[0].outFlagsBefore == 3 && dst.right.x == 101.0f &&
          dst.flags == 3 && dst.pad1 == 0xA1 && dst.pad2 == 0xA2 &&
          dst.pad3 == 0xA3 && g_createCalls == 0);

    // StreamRead other types: flags = type & 3, no ortho.
    for (int32 type : {0, 1, 2, 0x20001, -4}) {
        Reset();
        FakeStream s11;
        s11.in = ChunkBytes(type);
        RwMatrixTag d2 = MakeMatrix(0xDEAD);
        CHECK(RwMatrixStreamRead(AsStream(s11), &d2) == &d2);
        CHECK(g_ortho.empty() && d2.right.x == 1.0f &&
              d2.pos.z == 12.0f &&
              d2.flags == (static_cast<uint32>(type) & 3u) &&
              d2.pad1 == 0xA1);
    }

    // StreamRead version window boundaries.
    for (uint32 v : {0x34000u, 0x36000u, 0x36003u}) {
        Reset();
        g_findVersion = v;
        FakeStream s12;
        s12.in = ChunkBytes(1);
        RwMatrixTag d3 = MakeMatrix(0);
        CHECK(RwMatrixStreamRead(AsStream(s12), &d3) == &d3);
    }
    for (uint32 v : {0u, 0x33FFCu, 0x36004u, 0xFFFFFFFFu}) {
        Reset();
        g_findVersion = v;
        FakeStream s13;
        s13.in = ChunkBytes(1);
        RwMatrixTag d4 = MakeMatrix(0xDEAD);
        CHECK(RwMatrixStreamRead(AsStream(s13), &d4) == nullptr);
        CHECK(g_readLengths.empty() && d4.flags == 0xDEAD &&
              g_errors.size() == 1 &&
              g_errors[0].errorCode ==
                  static_cast<int32>(0x80000004u));
    }

    // StreamRead find failure / short read / length mismatch.
    Reset();
    g_findOk = false;
    FakeStream s14;
    RwMatrixTag d5 = MakeMatrix(0xDEAD);
    CHECK(RwMatrixStreamRead(AsStream(s14), &d5) == nullptr);
    CHECK(g_errors.size() == 1 &&
          g_errors[0].errorCode == static_cast<int32>(0x8000001Au) &&
          d5.flags == 0xDEAD);
    Reset();
    FakeStream s15;
    s15.in = ChunkBytes(1);
    s15.in.resize(0x10);
    CHECK(RwMatrixStreamRead(AsStream(s15), &d5) == nullptr);
    CHECK(g_errors.size() == 1 &&
          g_errors[0].errorCode == static_cast<int32>(0x8000001Au) &&
          d5.flags == 0xDEAD && g_ortho.empty());

    // StreamRead short chunk: tail of the record stays zero.
    Reset();
    g_findLength = 0x20;
    FakeStream s16;
    s16.in = ChunkBytes(3);
    s16.in.resize(0x20);
    RwMatrixTag d6 = MakeMatrix(0xDEAD);
    CHECK(RwMatrixStreamRead(AsStream(s16), &d6) == &d6);
    CHECK(g_readLengths[0] == 0x20 && d6.at.y == 8.0f && d6.at.z == 0.0f &&
          d6.pos.x == 0.0f && d6.flags == 0 && g_ortho.empty());

    // StreamRead nullptr matrix: created; create failure returns
    // nullptr with no error set here, chunk already consumed.
    Reset();
    g_created = MakeMatrix(0xDEAD);
    FakeStream s17;
    s17.in = ChunkBytes(1);
    CHECK(RwMatrixStreamRead(AsStream(s17), nullptr) == &g_created);
    CHECK(g_createCalls == 1 && g_created.flags == 1 &&
          g_created.pad1 == 0xA1);
    Reset();
    g_failCreate = true;
    FakeStream s18;
    s18.in = ChunkBytes(1);
    CHECK(RwMatrixStreamRead(AsStream(s18), nullptr) == nullptr);
    CHECK(g_createCalls == 1 && g_errors.empty() &&
          s18.pos == 0x34);

    if (failures == 0)
        std::printf("test_rw_bin_matrix: all checks passed\n");
    return failures ? 1 : 0;
}
