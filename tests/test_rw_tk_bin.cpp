// Host tests for RwTkBin (batkbin.cpp). No device, no game
// process. Externals already reversed elsewhere (RwBinary /
// RwStreamFree TUs) are stubbed weak at the front,
// out-of-line, as scripted recording fakes; _rwerror /
// RwErrorSet (baerr.cpp, not yet reversed) are strong
// recording stubs.
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

#include "../source/game/Renderer/RwTkBin.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- scripted fake stream -------------------------------------
struct FakeStream {
    int dummy;
};
static FakeStream g_fake;
static RwStream* Stream() {
    return reinterpret_cast<RwStream*>(&g_fake);
}

// FindChunk script/result.
static bool g_findOk = true;
static uint32 g_findLength = 0;
static uint32 g_findVersion = 0x36003;
static uint32 g_findType = 0;
static bool g_findWantedVersion = false;
// ReadChunkHeader script: queue of (type, length); fail flag.
static std::vector<std::pair<uint32, uint32>> g_headers;
static size_t g_headerPos = 0;
static bool g_headerFail = false;
// Skip recording.
static std::vector<uint32> g_skips;
static bool g_skipFail = false;
// WriteVersionedChunkHeader recording: (type, size, version,
// buildNum); fail on the Nth call (1-based, 0 = never).
struct WrittenHeader {
    int32 type, size;
    uint32 version, buildNum;
};
static std::vector<WrittenHeader> g_written;
static int g_writeHeaderFailAt = 0;

// ---- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) RwBool RwStreamFindChunk(RwStream* stream,
                                                uint32 type,
                                                uint32* length,
                                                uint32* version) {
    CHECK(stream == Stream());
    g_findType = type;
    g_findWantedVersion = version != nullptr;
    if (!g_findOk)
        return 0;
    if (length)
        *length = g_findLength;
    if (version)
        *version = g_findVersion;
    return 1;
}
__attribute__((weak)) RwBool _rwStreamReadChunkHeader(
    RwStream* stream, uint32* type, uint32* length, uint32* version,
    uint32* buildNum) {
    CHECK(stream == Stream());
    CHECK(version == nullptr && buildNum == nullptr);
    if (g_headerFail || g_headerPos >= g_headers.size())
        return 0;
    if (type)
        *type = g_headers[g_headerPos].first;
    if (length)
        *length = g_headers[g_headerPos].second;
    ++g_headerPos;
    return 1;
}
__attribute__((weak)) RwStream* RwStreamSkip(RwStream* stream,
                                              uint32 offset) {
    CHECK(stream == Stream());
    g_skips.push_back(offset);
    return g_skipFail ? nullptr : stream;
}
__attribute__((weak)) RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32 version,
    uint32 buildNum) {
    CHECK(stream == Stream());
    g_written.push_back({type, size, version, buildNum});
    if (g_writeHeaderFailAt ==
        static_cast<int>(g_written.size()))
        return nullptr;
    return stream;
}

// ---- strong stubs: baerr.cpp not yet reversed -----------------
static int32 g_lastErrorCodeArg = 0;
static RwError g_lastError = {-1, -1};
static int g_errorSetCalls = 0;
int32 _rwerror(int32 code, ...) {
    g_lastErrorCodeArg = code;
    return code ^ 0x5A5A;
}
void RwErrorSet(RwError* error) {
    g_lastError = *error;
    ++g_errorSetCalls;
}

// ---- recording plugin callbacks -------------------------------
struct Call {
    char kind; // r/w/g/a/t (rights)
    int32 a, b;
    uint32 extra;
};
static std::vector<Call> g_calls;
static bool g_readFail = false;
static bool g_writeFail = false;
static int32 g_alwaysFailOffset = -1;
static int32 g_rightsResult = 1;
static int32 g_getSizeByOffset[8] = {0};
static int g_getSizeCalls = 0;
static bool g_getSizeGrow = false; // second call returns +100

static RwStream* ReadCB(RwStream* stream, int32 length, void*,
                        int32 offset, int32 size) {
    g_calls.push_back({'r', length, offset, 0});
    CHECK(size == 8);
    return g_readFail ? nullptr : stream;
}
static RwStream* WriteCB(RwStream* stream, int32 length,
                         const void*, int32 offset, int32 size) {
    g_calls.push_back({'w', length, offset, 0});
    CHECK(size == 8);
    return g_writeFail ? nullptr : stream;
}
static int32 GetSizeCB(const void*, int32 offset, int32 size) {
    ++g_getSizeCalls;
    g_calls.push_back({'g', offset, size, 0});
    int32 base = (offset >= 0 && offset < 8)
                     ? g_getSizeByOffset[offset]
                     : 0;
    if (g_getSizeGrow && g_getSizeCalls > 1)
        base += 100;
    return base;
}
static int32 AlwaysCB(void*, int32 offset, int32 size) {
    g_calls.push_back({'a', offset, size, 0});
    return offset == g_alwaysFailOffset ? 0 : 1;
}
static int32 RightsCB(void*, int32 offset, int32 size,
                      uint32 extra) {
    g_calls.push_back({'t', offset, size, extra});
    return g_rightsResult;
}

// ---- registry fixture: two entries, offsets 0 and 4 -----------
static RwPluginRegEntry g_e1, g_e2;
static RwPluginRegistry g_reg;
static void ResetRegistry() {
    std::memset(&g_e1, 0, sizeof(g_e1));
    std::memset(&g_e2, 0, sizeof(g_e2));
    g_e1.offset = 0;
    g_e1.size = 8;
    g_e1.pluginID = 0x1111;
    g_e1.nextRegEntry = &g_e2;
    g_e2.offset = 4;
    g_e2.size = 8;
    g_e2.pluginID = 0x2222;
    g_e2.prevRegEntry = &g_e1;
    g_reg = {16, 16, 0, 0, &g_e1, &g_e2};
    g_calls.clear();
    g_headers.clear();
    g_headerPos = 0;
    g_skips.clear();
    g_written.clear();
    g_findOk = true;
    g_findLength = 0;
    g_findVersion = 0x36003;
    g_headerFail = g_skipFail = g_readFail = g_writeFail = false;
    g_writeHeaderFailAt = 0;
    g_alwaysFailOffset = -1;
    g_rightsResult = 1;
    g_getSizeCalls = 0;
    g_getSizeGrow = false;
    std::memset(g_getSizeByOffset, 0, sizeof(g_getSizeByOffset));
    ChunkError = 0;
}
static char g_object[64] = {};

int main() {
    // ---- Add* : attach to existing entry, offset / -1 -------
    ResetRegistry();
    CHECK(_rwPluginRegistryAddPluginStream(&g_reg, 0x2222, ReadCB,
                                           WriteCB, GetSizeCB) == 4);
    CHECK(g_e2.readCB == ReadCB && g_e2.writeCB == WriteCB &&
          g_e2.getSizeCB == GetSizeCB);
    CHECK(g_e1.readCB == nullptr);
    CHECK(_rwPluginRegistryAddPluginStream(&g_reg, 0x9999, ReadCB,
                                           WriteCB, GetSizeCB) == -1);
    CHECK(_rwPluginRegistryAddPlgnStrmlwysCB(&g_reg, 0x1111,
                                             AlwaysCB) == 0);
    CHECK(g_e1.alwaysCB == AlwaysCB);
    CHECK(_rwPluginRegistryAddPlgnStrmlwysCB(&g_reg, 0x9999,
                                             AlwaysCB) == -1);
    CHECK(_rwPluginRegistryAddPlgnStrmRightsCB(&g_reg, 0x2222,
                                               RightsCB) == 4);
    CHECK(g_e2.rightsCB == RightsCB);
    CHECK(_rwPluginRegistryAddPlgnStrmRightsCB(&g_reg, 0x9999,
                                               RightsCB) == -1);
    // Overwrite with nullptr is unconditional (quirk).
    CHECK(_rwPluginRegistryAddPlgnStrmlwysCB(&g_reg, 0x1111,
                                             nullptr) == 0);
    CHECK(g_e1.alwaysCB == nullptr);
    // Empty registry: -1.
    RwPluginRegistry empty = {0, 0, 0, 0, nullptr, nullptr};
    CHECK(_rwPluginRegistryAddPluginStream(&empty, 1, ReadCB, WriteCB,
                                           GetSizeCB) == -1);

    // ---- GetSize ---------------------------------------------
    ResetRegistry();
    CHECK(_rwPluginRegistryGetSize(&g_reg, g_object) == 0);
    g_e1.getSizeCB = GetSizeCB;
    g_e2.getSizeCB = GetSizeCB;
    g_getSizeByOffset[0] = 20;
    g_getSizeByOffset[4] = 0; // < 1: contributes nothing
    CHECK(_rwPluginRegistryGetSize(&g_reg, g_object) == 32);
    g_getSizeByOffset[4] = -5; // negative: nothing
    CHECK(_rwPluginRegistryGetSize(&g_reg, g_object) == 32);
    g_getSizeByOffset[4] = 1;
    CHECK(_rwPluginRegistryGetSize(&g_reg, g_object) == 45);
    CHECK(_rwPluginRegistryGetSize(&empty, g_object) == 0);

    // ---- InvokeRights ----------------------------------------
    ResetRegistry();
    CHECK(_rwPluginRegistryInvokeRights(&g_reg, 0x1111, g_object,
                                        7) == nullptr); // no CB
    g_e1.rightsCB = RightsCB;
    CHECK(_rwPluginRegistryInvokeRights(&g_reg, 0x1111, g_object,
                                        7) == &g_reg);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 't' &&
          g_calls[0].a == 0 && g_calls[0].b == 8 &&
          g_calls[0].extra == 7);
    g_rightsResult = 0;
    CHECK(_rwPluginRegistryInvokeRights(&g_reg, 0x1111, g_object,
                                        7) == nullptr);
    CHECK(_rwPluginRegistryInvokeRights(&g_reg, 0x9999, g_object,
                                        7) == nullptr);

    // ---- ReadDataChunks: happy path --------------------------
    // Extension payload: [0x1111 len 20][unknown len 8]
    // [0x2222 (no readCB) len 4] = 32+20+16 = 68... headers
    // included: (12+20)+(12+8)+(12+4) = 68.
    ResetRegistry();
    g_e1.readCB = ReadCB;
    g_e1.alwaysCB = AlwaysCB;
    g_e2.alwaysCB = AlwaysCB;
    g_findLength = 68;
    g_headers = {{0x1111, 20}, {0x7777, 8}, {0x2222, 4}};
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == &g_reg);
    CHECK(g_findType == 3 && g_findWantedVersion);
    CHECK(g_skips.size() == 2 && g_skips[0] == 8 &&
          g_skips[1] == 4);
    CHECK(g_calls.size() == 3);
    CHECK(g_calls[0].kind == 'r' && g_calls[0].a == 20 &&
          g_calls[0].b == 0);
    CHECK(g_calls[1].kind == 'a' && g_calls[1].a == 0);
    CHECK(g_calls[2].kind == 'a' && g_calls[2].a == 4);
    CHECK(ChunkError == 0);

    // Zero-length extension: alwaysCBs still run.
    ResetRegistry();
    g_e1.alwaysCB = AlwaysCB;
    g_findLength = 0;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == &g_reg);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 'a');

    // Missing type-3 chunk: ChunkError = 1, no RwError.
    ResetRegistry();
    g_e1.alwaysCB = AlwaysCB;
    g_findOk = false;
    int errorsBefore = g_errorSetCalls;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(ChunkError == 1);
    CHECK(g_errorSetCalls == errorsBefore);
    CHECK(g_calls.empty());

    // Version range: ((v - 0x34000) >> 2) <= 0x800 unsigned.
    ResetRegistry();
    g_findLength = 0;
    g_findVersion = 0x34000 + 0x2003; // last accepted
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == &g_reg);
    g_findVersion = 0x34000 + 0x2004; // first rejected above
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(g_errorSetCalls == errorsBefore + 1);
    CHECK(g_lastErrorCodeArg == static_cast<int32>(0x80000004));
    CHECK(g_lastError.pluginID == 0);
    CHECK(g_lastError.errorCode ==
          (static_cast<int32>(0x80000004) ^ 0x5A5A));
    g_findVersion = 0x33FFFF; // below range: wraps, rejected
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(ChunkError == 0); // version failure leaves it alone

    // Header read failure / readCB failure / skip failure:
    // nullptr, alwaysCBs never run, ChunkError untouched.
    ResetRegistry();
    g_e1.readCB = ReadCB;
    g_e1.alwaysCB = AlwaysCB;
    g_findLength = 32;
    g_headerFail = true;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(g_calls.empty());
    ResetRegistry();
    g_e1.readCB = ReadCB;
    g_e1.alwaysCB = AlwaysCB;
    g_findLength = 32;
    g_headers = {{0x1111, 20}};
    g_readFail = true;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == 'r');
    ResetRegistry();
    g_e1.alwaysCB = AlwaysCB;
    g_findLength = 20;
    g_headers = {{0x7777, 8}};
    g_skipFail = true;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(g_calls.empty());
    CHECK(ChunkError == 0);

    // alwaysCB failure stops the pass.
    ResetRegistry();
    g_e1.alwaysCB = AlwaysCB;
    g_e2.alwaysCB = AlwaysCB;
    g_alwaysFailOffset = 0;
    g_findLength = 0;
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == nullptr);
    CHECK(g_calls.size() == 1);

    // Overshoot wraps the uint32 counter (quirk): length 12,
    // one chunk of 4 -> remaining 0xFFFFFFFC, loop reads the
    // next header instead of stopping.
    ResetRegistry();
    g_findLength = 12;
    g_headers = {{0x7777, 4}, {0x7777, 0xFFFFFFF0u}};
    CHECK(_rwPluginRegistryReadDataChunks(&g_reg, Stream(),
                                          g_object) == &g_reg);
    CHECK(g_headerPos == 2);
    CHECK(g_skips.size() == 2 && g_skips[1] == 0xFFFFFFF0u);

    // ---- WriteDataChunks -------------------------------------
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_e2.getSizeCB = GetSizeCB; // no writeCB: counts, no write
    g_getSizeByOffset[0] = 20;
    g_getSizeByOffset[4] = 8;
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == &g_reg);
    CHECK(g_written.size() == 2);
    CHECK(g_written[0].type == 3 && g_written[0].size == 52 &&
          g_written[0].version == 0x36003 &&
          g_written[0].buildNum == 0xFFFF);
    CHECK(g_written[1].type == 0x1111 && g_written[1].size == 20);
    // getSizeCB: both entries for sizing, e1 again to write.
    CHECK(g_getSizeCalls == 3);
    CHECK(g_calls.back().kind == 'w' && g_calls.back().a == 20);

    // Size < 1 at write time: header only, no sub-chunk.
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_getSizeByOffset[0] = 0;
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == &g_reg);
    CHECK(g_written.size() == 1 && g_written[0].size == 0);

    // Changing getSizeCB desyncs outer/inner sizes (quirk).
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_getSizeByOffset[0] = 20;
    g_getSizeGrow = true;
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == &g_reg);
    CHECK(g_written[0].size == 32);  // first result + 12
    CHECK(g_written[1].size == 120); // second result

    // Header/write failures return nullptr.
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_getSizeByOffset[0] = 20;
    g_writeHeaderFailAt = 1; // outer header
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == nullptr);
    CHECK(g_calls.size() == 1); // sizing only
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_getSizeByOffset[0] = 20;
    g_writeHeaderFailAt = 2; // inner header
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == nullptr);
    ResetRegistry();
    g_e1.getSizeCB = GetSizeCB;
    g_e1.writeCB = WriteCB;
    g_getSizeByOffset[0] = 20;
    g_writeFail = true;
    CHECK(_rwPluginRegistryWriteDataChunks(&g_reg, Stream(),
                                           g_object) == nullptr);
    // Empty registry still writes the type-3 header (size 0).
    ResetRegistry();
    CHECK(_rwPluginRegistryWriteDataChunks(&empty, Stream(),
                                           g_object) == &empty);
    CHECK(g_written.size() == 1 && g_written[0].type == 3 &&
          g_written[0].size == 0);

    // ---- SkipDataChunks --------------------------------------
    ResetRegistry();
    g_findLength = 44; // (12+20)+(12+0)
    g_headers = {{0x1111, 20}, {0x2222, 0}};
    CHECK(_rwPluginRegistrySkipDataChunks(&g_reg, Stream()) ==
          &g_reg);
    CHECK(g_findType == 3 && !g_findWantedVersion);
    CHECK(g_skips.size() == 2 && g_skips[0] == 20 &&
          g_skips[1] == 0);
    ResetRegistry();
    g_findLength = 0;
    CHECK(_rwPluginRegistrySkipDataChunks(&g_reg, Stream()) ==
          &g_reg);
    CHECK(g_skips.empty());
    // Missing chunk: nullptr and ChunkError NOT set (quirk).
    ResetRegistry();
    g_findOk = false;
    CHECK(_rwPluginRegistrySkipDataChunks(&g_reg, Stream()) ==
          nullptr);
    CHECK(ChunkError == 0);
    ResetRegistry();
    g_findLength = 32;
    g_headerFail = true;
    CHECK(_rwPluginRegistrySkipDataChunks(&g_reg, Stream()) ==
          nullptr);
    ResetRegistry();
    g_findLength = 32;
    g_headers = {{0x1111, 20}};
    g_skipFail = true;
    CHECK(_rwPluginRegistrySkipDataChunks(&g_reg, Stream()) ==
          nullptr);

    if (failures == 0)
        std::printf("test_rw_tk_bin: all checks passed\n");
    return failures ? 1 : 0;
}
