// Host tests for RwBinary (babinary.cpp). No device, no game
// process. The not-yet-reversed externals (bastream.cpp
// RwStreamRead/Write/Skip, baerr.cpp _rwerror/RwErrorSet) get
// strong recording fakes with the original mangled names.
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Renderer/RwBinary.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- strong fakes: not yet reversed ------------------------------
static std::vector<uint8> g_in;
static size_t g_inPos = 0;
static std::vector<uint8> g_out;
static std::vector<uint32> g_writeSizes;
static bool g_writeFail = false;
static bool g_skipFail = false;
static uint32 g_readCap = 0xFFFFFFFFu; // max bytes per read
static int32 g_errPlugin = -99, g_errCode = 0, g_errCount = 0;

uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    uint32 avail = static_cast<uint32>(g_in.size() - g_inPos);
    uint32 n = length < avail ? length : avail;
    if (n > g_readCap)
        n = g_readCap;
    std::memcpy(buffer, g_in.data() + g_inPos, n);
    g_inPos += n;
    return n;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    g_writeSizes.push_back(length);
    if (g_writeFail)
        return nullptr;
    const uint8* p = static_cast<const uint8*>(buffer);
    g_out.insert(g_out.end(), p, p + length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    if (g_skipFail)
        return nullptr;
    g_inPos += length;
    if (g_inPos > g_in.size())
        g_inPos = g_in.size();
    return stream;
}
int32 _rwerror(int32 code, ...) { return code; }
void RwErrorSet(RwError* error) {
    g_errPlugin = error->pluginID;
    g_errCode = error->errorCode;
    ++g_errCount;
}

static RwStream* const kStream =
    reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1000));

static void Reset() {
    g_in.clear();
    g_inPos = 0;
    g_out.clear();
    g_writeSizes.clear();
    g_writeFail = g_skipFail = false;
    g_readCap = 0xFFFFFFFFu;
    g_errPlugin = -99;
    g_errCode = 0;
    g_errCount = 0;
}
static void Push32(uint32 v) {
    uint8 b[4];
    std::memcpy(b, &v, 4);
    g_in.insert(g_in.end(), b, b + 4);
}
static void PushHeader(uint32 type, uint32 length, uint32 libraryID) {
    Push32(type);
    Push32(length);
    Push32(libraryID);
}
// libraryID for version 0x36003, build 0xFFFF (as written by
// _rwStreamWriteVersionedChunkHeader, checked below).
static uint32 LibID(uint32 version, uint32 build) {
    return ((0x40000000u + (version << 14)) & 0xFFC00000u) |
           ((version & 0x3Fu) << 16) | (build & 0xFFFFu);
}

int main() {
    // RwMem*: bare ret, identity even for nullptr.
    int32 buf[2] = {0x11223344, -5};
    CHECK(RwMemNative32(buf, 8) == buf);
    CHECK(RwMemLittleEndian32(buf, 8) == buf);
    CHECK(RwMemLittleEndian16(buf, 8) == buf);
    CHECK(RwMemNative16(buf, 8) == buf);
    CHECK(RwMemRealToFloat32(buf, 8) == buf);
    CHECK(RwMemFloat32ToReal(buf, 8) == buf);
    CHECK(RwMemNative32(nullptr, 0) == nullptr);
    CHECK(buf[0] == 0x11223344 && buf[1] == -5);

    // WriteVersionedChunkHeader + ReadChunkHeader round trip.
    Reset();
    CHECK(_rwStreamWriteVersionedChunkHeader(kStream, 0x10, 0x40,
                                             0x36003, 0xFFFF) ==
          kStream);
    CHECK(g_out.size() == 12);
    uint32 words[3];
    std::memcpy(words, g_out.data(), 12);
    CHECK(words[0] == 0x10 && words[1] == 0x40);
    CHECK(words[2] == LibID(0x36003, 0xFFFF));
    g_in = g_out;
    uint32 type = 0, length = 0, version = 0, build = 0;
    CHECK(_rwStreamReadChunkHeader(kStream, &type, &length, &version,
                                   &build) == 1);
    CHECK(type == 0x10 && length == 0x40);
    CHECK(version == 0x36003 && build == 0xFFFF);
    // Null out-pointers are skipped.
    Reset();
    PushHeader(7, 9, LibID(0x34000, 3));
    CHECK(_rwStreamReadChunkHeader(kStream, nullptr, nullptr,
                                   nullptr, nullptr) == 1);
    // Old format: libraryID < 0x10000 -> version = raw << 8.
    Reset();
    PushHeader(7, 9, 0x1234);
    CHECK(_rwStreamReadChunkHeader(kStream, &type, &length, &version,
                                   &build) == 1);
    CHECK(version == 0x123400 && build == 0);
    // Short read: error {1, 0x8000001A}, outs untouched.
    Reset();
    Push32(7);
    type = length = version = build = 0xDEAD;
    CHECK(_rwStreamReadChunkHeader(kStream, &type, &length, &version,
                                   &build) == 0);
    CHECK(type == 0xDEAD && version == 0xDEAD);
    CHECK(g_errCount == 1 && g_errPlugin == 1);
    CHECK(g_errCode == static_cast<int32>(0x8000001Au));
    // Write failure propagates.
    Reset();
    g_writeFail = true;
    CHECK(_rwStreamWriteVersionedChunkHeader(kStream, 1, 2, 0x36003,
                                             0) == nullptr);

    // FindChunk: skip non-matching small types, cap version.
    Reset();
    PushHeader(1, 4, LibID(0x36003, 0));
    Push32(0xAAAA);
    PushHeader(0x10, 0x20, LibID(0x37000, 0)); // > cap
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 1);
    CHECK(length == 0x20 && version == 0x36003);
    // Type 0x2B is skippable despite being > 0x14.
    Reset();
    PushHeader(0x2B, 4, LibID(0x36003, 0));
    Push32(0);
    PushHeader(0x10, 8, LibID(0x35000, 0));
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 1);
    CHECK(length == 8 && version == 0x35000);
    // Wanted type itself > 0x14 is found, not aborted.
    Reset();
    PushHeader(0x2C, 8, LibID(0x36003, 0));
    CHECK(RwStreamFindChunk(kStream, 0x2C, &length, &version) == 1);
    // Unknown type > 0x14 aborts silently (no skip, no error).
    Reset();
    PushHeader(0x30, 4, LibID(0x36003, 0));
    Push32(0);
    PushHeader(0x10, 8, LibID(0x36003, 0));
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 0);
    CHECK(g_errCount == 0 && g_inPos == 12);
    // Failed skip: silent 0.
    Reset();
    PushHeader(1, 4, LibID(0x36003, 0));
    g_skipFail = true;
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 0);
    CHECK(g_errCount == 0);
    // Too-old version on the found chunk: error {0, 0x80000004}.
    Reset();
    PushHeader(0x10, 8, LibID(0x33000, 0));
    length = version = 0xDEAD;
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 0);
    CHECK(length == 0xDEAD && version == 0xDEAD);
    CHECK(g_errCount == 1 && g_errPlugin == 0);
    CHECK(g_errCode == static_cast<int32>(0x80000004u));
    // Short header: error {1, 0x8000001A}.
    Reset();
    CHECK(RwStreamFindChunk(kStream, 0x10, &length, &version) == 0);
    CHECK(g_errCount == 1 && g_errPlugin == 1);
    CHECK(g_errCode == static_cast<int32>(0x8000001Au));
    // Null outs on success.
    Reset();
    PushHeader(0x10, 8, LibID(0x36003, 0));
    CHECK(RwStreamFindChunk(kStream, 0x10, nullptr, nullptr) == 1);

    // WriteReal: 0x100-byte pieces, 0 length, failure.
    Reset();
    std::vector<float> reals(0x100, 1.5f); // 0x400 bytes
    CHECK(RwStreamWriteReal(kStream, reals.data(), 0x400) == kStream);
    CHECK(g_writeSizes.size() == 4);
    CHECK(g_writeSizes[0] == 0x100 && g_writeSizes[3] == 0x100);
    CHECK(g_out.size() == 0x400);
    Reset();
    CHECK(RwStreamWriteReal(kStream, reals.data(), 0) == kStream);
    CHECK(g_writeSizes.empty());
    Reset();
    g_writeFail = true;
    CHECK(RwStreamWriteReal(kStream, reals.data(), 8) == nullptr);

    // WriteInt32/16: result ignored, stream always returned.
    Reset();
    int32 ints[2] = {11, 22};
    CHECK(RwStreamWriteInt32(kStream, ints, 8) == kStream);
    CHECK(g_out.size() == 8);
    g_writeFail = true;
    CHECK(RwStreamWriteInt32(kStream, ints, 8) == kStream);
    int16 shorts[2] = {3, 4};
    CHECK(RwStreamWriteInt16(kStream, shorts, 4) == kStream);

    // Readers: short read passes, zero read errors {0, ...1A}.
    Reset();
    Push32(0x11223344);
    int32 got = 0;
    g_readCap = 2; // short read of 2 of 4 bytes
    CHECK(RwStreamReadInt32(kStream, &got, 4) == kStream);
    Reset();
    CHECK(RwStreamReadInt32(kStream, &got, 4) == nullptr);
    CHECK(g_errCount == 1 && g_errPlugin == 0);
    CHECK(g_errCode == static_cast<int32>(0x8000001Au));
    Reset();
    Push32(0x3F800000);
    float f = 0;
    CHECK(RwStreamReadReal(kStream, &f, 4) == kStream && f == 1.0f);
    Reset();
    int16 s = 0;
    CHECK(RwStreamReadInt16(kStream, &s, 2) == nullptr);
    Reset();
    Push32(0x00070005);
    CHECK(RwStreamReadInt16(kStream, &s, 2) == kStream && s == 5);

    // ReadChunkHeaderInfo: fields + isComplex table.
    Reset();
    PushHeader(0x10, 0x40, LibID(0x36003, 0x1234));
    RwChunkHeaderInfo info{};
    CHECK(RwStreamReadChunkHeaderInfo(kStream, &info) == kStream);
    CHECK(info.type == 0x10 && info.length == 0x40);
    CHECK(info.version == 0x36003 && info.buildNum == 0x1234);
    CHECK(info.isComplex == 1); // type 0x10 -> table[0xB]
    Reset();
    PushHeader(0x0C, 0, LibID(0x36003, 0));
    CHECK(RwStreamReadChunkHeaderInfo(kStream, &info) == kStream);
    CHECK(info.isComplex == 0); // type 0x0C -> table[7]
    Reset();
    PushHeader(0x1A, 0, LibID(0x36003, 0));
    CHECK(RwStreamReadChunkHeaderInfo(kStream, &info) == kStream);
    CHECK(info.isComplex == 1); // last table entry
    Reset();
    PushHeader(0x2B, 0, 0x1234); // out of table, old format
    CHECK(RwStreamReadChunkHeaderInfo(kStream, &info) == kStream);
    CHECK(info.isComplex == 0 && info.version == 0x123400);
    CHECK(info.buildNum == 0);
    Reset();
    info.type = 0xDEAD;
    CHECK(RwStreamReadChunkHeaderInfo(kStream, &info) == nullptr);
    CHECK(info.type == 0xDEAD);
    CHECK(g_errCount == 1 && g_errPlugin == 1);

    if (failures == 0)
        std::printf("test_rw_binary: all checks passed\n");
    return failures ? 1 : 0;
}
