// Host tests for DataBlockCb (datblkcb.cpp). No device, no
// game process. Already-reversed externals (dgGGlobals from
// BaIntoGl.cpp, _rwerror/RwErrorSet from RwErrorFree.cpp) get
// weak recording stubs up front so this TU links standalone;
// allocation is faked through dgGGlobals.memFuncs with
// failure injection. The fake rwfree only records (never
// frees) so Destroy's field clearing stays observable.
#undef NDEBUG
#include "../source/game/Renderer/DataBlockCb.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            ++n;
    return n;
}

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) RwRwDeviceGlobals dgGGlobals = {};
static int32 g_lastErrorCode = 0;
static unsigned long g_lastErrorArg = 0;
static RwError g_lastErrorSet = {-1, -1};
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    // The TU always passes one size_t argument; read it the
    // way the variadic original would receive it.
    __builtin_va_list ap;
    __builtin_va_start(ap, code);
    g_lastErrorArg = __builtin_va_arg(ap, unsigned long);
    __builtin_va_end(ap);
    g_lastErrorCode = code;
    return code;
}
__attribute__((weak)) RwError* RwErrorSet(RwError* code) {
    g_lastErrorSet = *code;
    Log("RwErrorSet");
    return code;
}

// ---- fake memory functions ---------------------------------------
static bool g_failNextAlloc = false;
static void* FakeMalloc(unsigned long size) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "malloc %lu", size);
    Log(buf);
    if (g_failNextAlloc) {
        g_failNextAlloc = false;
        return nullptr;
    }
    return std::malloc(size ? size : 1);
}
static void FakeFree(void* ptr) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "free %p", ptr);
    Log(buf); // record only, see header note
}
static void* FakeRealloc(void* ptr, unsigned long size) {
    char buf[80];
    std::snprintf(buf, sizeof(buf), "realloc %p %lu", ptr, size);
    Log(buf);
    if (g_failNextAlloc) {
        g_failNextAlloc = false;
        return nullptr;
    }
    return std::realloc(ptr, size ? size : 1);
}
static void* FakeCalloc(unsigned long n, unsigned long size) {
    Log("calloc");
    return std::calloc(n ? n : 1, size ? size : 1);
}
static RwMemoryFunctions g_memFuncs = {FakeMalloc, FakeFree,
                                       FakeRealloc, FakeCalloc};

// ---- callbacks ----------------------------------------------------
static std::vector<int> g_recalled;
static void RecordCb(void* payload) {
    g_recalled.push_back(static_cast<uint8*>(payload)[0]);
}
static RwDataBlockMgr* g_swapMgr = nullptr;
static uint8* g_swapBlocks = nullptr;
static void SwapCb(void* payload) {
    g_recalled.push_back(static_cast<uint8*>(payload)[0]);
    g_swapMgr->dataBlocks = g_swapBlocks; // quirk probe
}

static void CheckAllocError(unsigned long byteSize) {
    CHECK(g_lastErrorCode == static_cast<int32>(0x80000013u));
    CHECK(g_lastErrorArg == byteSize);
    CHECK(g_lastErrorSet.pluginID == 0);
    CHECK(g_lastErrorSet.errorCode ==
          static_cast<int32>(0x80000013u));
}

int main() {
    dgGGlobals.memFuncs = &g_memFuncs;
    dgGGlobals.curCamera = nullptr;

    // Create: zeroed 0x28 mgr via rwmalloc.
    g_log.clear();
    RwDataBlockMgr* mgr = _rwDataBlockMgrCreate();
    CHECK(mgr != nullptr);
    CHECK(g_log.size() == 1 && g_log[0] == "malloc 40");
    CHECK(mgr->dataBlocks == nullptr && mgr->dataBlocksSize == 0);
    CHECK(mgr->dataBlocksLevel == 0 &&
          mgr->dataBlockOffsets == nullptr);
    CHECK(mgr->dataBlockOffsetSize == 0 &&
          mgr->numDataBlockEntries == 0);
    CHECK(mgr->sampleNum == 0 && mgr->peakLevel == 0);

    // Create failure: error 0x80000013/0x28, nullptr.
    g_failNextAlloc = true;
    CHECK(_rwDataBlockMgrCreate() == nullptr);
    CheckAllocError(0x28);

    // CreateBlock sizing: aligned = (size + 15) & ~7.
    // size 1 -> 16, payload at arena+8, offset 0 recorded.
    g_log.clear();
    uint8* p0 = static_cast<uint8*>(
        _rwDataBlockMgrCreateBlock(mgr, 1, RecordCb));
    CHECK(p0 == mgr->dataBlocks + 8);
    CHECK(mgr->dataBlocksSize == 16 && mgr->dataBlocksLevel == 16);
    CHECK(mgr->dataBlockOffsetSize == 5 &&
          mgr->numDataBlockEntries == 1);
    CHECK(mgr->dataBlockOffsets[0] == 0);
    CHECK(*reinterpret_cast<void (**)(void*)>(mgr->dataBlocks) ==
          RecordCb);
    // Exact-fit arena growth via realloc: 16 + 16 = 32.
    uint8* p1 = static_cast<uint8*>(
        _rwDataBlockMgrCreateBlock(mgr, 1, RecordCb)); // aligned 16
    CHECK(p1 == mgr->dataBlocks + 16 + 8);
    CHECK(mgr->dataBlocksSize == 32 && mgr->dataBlocksLevel == 32);
    CHECK(mgr->dataBlockOffsets[1] == 16);
    _rwDataBlockMgrCreateBlock(mgr, 8, RecordCb); // aligned 16
    _rwDataBlockMgrCreateBlock(mgr, 9, RecordCb); // aligned 24
    CHECK(mgr->dataBlocksLevel == 32 + 16 + 24);
    CHECK(LogCount("realloc") == 3); // arena only, offsets fit

    // Offsets grow by exactly 5 entries: 6th block reallocs
    // the offsets array to (5 + 5) * 4 = 40 bytes.
    _rwDataBlockMgrCreateBlock(mgr, 1, RecordCb);
    _rwDataBlockMgrCreateBlock(mgr, 1, RecordCb);
    // Payload ids via offsets (arena may have moved).
    for (uint32 i = 0; i < 6; ++i)
        mgr->dataBlocks[mgr->dataBlockOffsets[i] + 8] =
            static_cast<uint8>(10 + i);
    CHECK(mgr->numDataBlockEntries == 6);
    CHECK(mgr->dataBlockOffsetSize == 10);
    bool sawOffsetsRealloc = false;
    for (auto& e : g_log)
        if (e.rfind("realloc", 0) == 0 &&
            e.size() > 3 && e.substr(e.size() - 3) == " 40")
            sawOffsetsRealloc = true;
    CHECK(sawOffsetsRealloc);

    // Recall FIFO forward, LIFO/NADIR/garbage reverse; clears
    // nothing and returns the mgr.
    g_recalled.clear();
    CHECK(_rwDataBlockMgrRecallBlocks(mgr, rwDIRFIFO) == mgr);
    CHECK((g_recalled == std::vector<int>{10, 11, 12, 13, 14, 15}));
    CHECK(mgr->numDataBlockEntries == 6);
    g_recalled.clear();
    CHECK(_rwDataBlockMgrRecallBlocks(mgr, rwDIRLIFO) == mgr);
    CHECK((g_recalled == std::vector<int>{15, 14, 13, 12, 11, 10}));
    g_recalled.clear();
    _rwDataBlockMgrRecallBlocks(mgr, rwDIRNADIR);
    CHECK((g_recalled == std::vector<int>{15, 14, 13, 12, 11, 10}));
    g_recalled.clear();
    _rwDataBlockMgrRecallBlocks(mgr, static_cast<RwRecallDirection>(99));
    CHECK((g_recalled == std::vector<int>{15, 14, 13, 12, 11, 10}));

    // EmptyBlocks: resets level/count, sampleNum advances,
    // peak tracks the level, no shrink before the 64th call.
    uint32 levelBefore = mgr->dataBlocksLevel;
    uint32 sizeBefore = mgr->dataBlocksSize;
    CHECK(_rwDataBlockMgrEmptyBlocks(mgr) == mgr);
    CHECK(mgr->dataBlocksLevel == 0 && mgr->numDataBlockEntries == 0);
    CHECK(mgr->sampleNum == 1 && mgr->peakLevel == levelBefore);
    CHECK(mgr->dataBlocksSize == sizeBefore);
    // Recall with no entries: no callbacks, either direction.
    g_recalled.clear();
    _rwDataBlockMgrRecallBlocks(mgr, rwDIRFIFO);
    _rwDataBlockMgrRecallBlocks(mgr, rwDIRLIFO);
    CHECK(g_recalled.empty());
    // Arena reuse after Empty: same base, offset 0 again.
    uint8* base = mgr->dataBlocks;
    uint8* q = static_cast<uint8*>(
        _rwDataBlockMgrCreateBlock(mgr, 0, nullptr)); // size 0 -> 8
    CHECK(q == base + 8);
    CHECK(mgr->dataBlocksLevel == 8);
    CHECK(*reinterpret_cast<void (**)(void*)>(base) == nullptr);
    CHECK(mgr->dataBlockOffsets[0] == 0);

    // Destroy: frees arena, offsets, mgr in order; returns 1;
    // clears size/offset fields but not level/sample/peak.
    uint32* offsetsPtr = mgr->dataBlockOffsets;
    g_log.clear();
    CHECK(_rwDataBlockMgrDestroy(mgr) == 1);
    CHECK(g_log.size() == 3);
    char expect[64];
    std::snprintf(expect, sizeof(expect), "free %p",
                  static_cast<void*>(base));
    CHECK(g_log[0] == expect);
    std::snprintf(expect, sizeof(expect), "free %p",
                  static_cast<void*>(offsetsPtr));
    CHECK(g_log[1] == expect);
    std::snprintf(expect, sizeof(expect), "free %p",
                  static_cast<void*>(mgr));
    CHECK(g_log[2] == expect);
    CHECK(mgr->dataBlocks == nullptr && mgr->dataBlocksSize == 0);
    CHECK(mgr->dataBlockOffsets == nullptr);
    CHECK(mgr->dataBlockOffsetSize == 0 &&
          mgr->numDataBlockEntries == 0);
    CHECK(mgr->dataBlocksLevel == 8); // quirk: not cleared
    CHECK(mgr->sampleNum == 1 && mgr->peakLevel == levelBefore);

    // Destroy of a fresh mgr: only the mgr itself is freed.
    mgr = _rwDataBlockMgrCreate();
    g_log.clear();
    CHECK(_rwDataBlockMgrDestroy(mgr) == 1);
    CHECK(g_log.size() == 1);

    // CreateBlock arena malloc failure: mgr untouched.
    mgr = _rwDataBlockMgrCreate();
    g_failNextAlloc = true;
    CHECK(_rwDataBlockMgrCreateBlock(mgr, 24, RecordCb) == nullptr);
    CheckAllocError(32); // aligned (24 + 15) & ~7 = 32
    CHECK(mgr->dataBlocks == nullptr && mgr->dataBlocksSize == 0);
    CHECK(mgr->dataBlocksLevel == 0 &&
          mgr->numDataBlockEntries == 0);

    // Offsets malloc failure after arena growth: arena growth
    // stays committed, level/count do not advance.
    // First make the arena big enough via a block, then reset
    // the offsets state by hand.
    CHECK(_rwDataBlockMgrCreateBlock(mgr, 24, RecordCb) != nullptr);
    uint32 committedSize = mgr->dataBlocksSize;
    std::free(mgr->dataBlockOffsets);
    mgr->dataBlockOffsets = nullptr;
    mgr->dataBlockOffsetSize = 0;
    mgr->numDataBlockEntries = 0;
    mgr->dataBlocksLevel = 0;
    g_failNextAlloc = true; // offsets malloc (5 * 4 = 20)
    CHECK(_rwDataBlockMgrCreateBlock(mgr, 0, RecordCb) == nullptr);
    CheckAllocError(20);
    CHECK(mgr->dataBlocksSize == committedSize);
    CHECK(mgr->dataBlocksLevel == 0 &&
          mgr->numDataBlockEntries == 0);
    CHECK(mgr->dataBlockOffsets == nullptr);
    _rwDataBlockMgrDestroy(mgr);

    // Wrapping size: (0xFFFFFFF1 + 15) & ~7 == 0, so the
    // block consumes nothing and level does not advance.
    mgr = _rwDataBlockMgrCreate();
    uint8* arena = static_cast<uint8*>(std::malloc(64));
    mgr->dataBlocks = arena;
    mgr->dataBlocksSize = 0; // need 0 is not > 0: no growth
    void* wrapped =
        _rwDataBlockMgrCreateBlock(mgr, 0xFFFFFFF1u, RecordCb);
    CHECK(wrapped == arena + 8);
    CHECK(mgr->dataBlocksLevel == 0 &&
          mgr->numDataBlockEntries == 1);
    CHECK(mgr->dataBlockOffsets[0] == 0);
    _rwDataBlockMgrDestroy(mgr);

    // Recall reloads dataBlocks per iteration: a callback
    // swapping the arena affects later callbacks.
    mgr = _rwDataBlockMgrCreate();
    uint8* first = static_cast<uint8*>(std::malloc(64));
    uint8* second = static_cast<uint8*>(std::malloc(64));
    uint32 offs[2] = {0, 16};
    auto plant = [](uint8* buf, uint32 off, void (*cb)(void*),
                    uint8 id) {
        *reinterpret_cast<void (**)(void*)>(buf + off) = cb;
        buf[off + 8] = id;
    };
    plant(first, 0, SwapCb, 21);
    plant(first, 16, RecordCb, 22);
    plant(second, 16, RecordCb, 23);
    mgr->dataBlocks = first;
    mgr->dataBlockOffsets = offs;
    mgr->numDataBlockEntries = 2;
    g_swapMgr = mgr;
    g_swapBlocks = second;
    g_recalled.clear();
    _rwDataBlockMgrRecallBlocks(mgr, rwDIRFIFO);
    CHECK((g_recalled == std::vector<int>{21, 23}));
    mgr->dataBlockOffsets = nullptr; // stack array, keep Destroy out
    mgr->dataBlocks = nullptr;
    _rwDataBlockMgrDestroy(mgr);
    std::free(first);
    std::free(second);

    // EmptyBlocks shrink on the 64th call: capacity 1000,
    // peak 100 -> realloc down to exactly 100.
    mgr = _rwDataBlockMgrCreate();
    mgr->dataBlocks = static_cast<uint8*>(std::malloc(1000));
    mgr->dataBlocksSize = 1000;
    mgr->dataBlocksLevel = 100;
    mgr->numDataBlockEntries = 3;
    mgr->sampleNum = 62;
    _rwDataBlockMgrEmptyBlocks(mgr); // sample 63, peak 100
    CHECK(mgr->sampleNum == 63 && mgr->peakLevel == 100);
    CHECK(mgr->dataBlocksSize == 1000);
    mgr->dataBlocksLevel = 50; // peak stays 100
    g_log.clear();
    _rwDataBlockMgrEmptyBlocks(mgr); // sample wraps: shrink
    CHECK(mgr->sampleNum == 0 && mgr->peakLevel == 0);
    CHECK(mgr->dataBlocksSize == 100);
    CHECK(mgr->dataBlocksLevel == 0 &&
          mgr->numDataBlockEntries == 0);
    CHECK(LogCount("realloc") == 1);

    // Threshold equality: size == peak + peak/2, no shrink,
    // but peak is still reset.
    mgr->dataBlocksSize = 150;
    mgr->dataBlocksLevel = 100;
    mgr->sampleNum = 63;
    g_log.clear();
    _rwDataBlockMgrEmptyBlocks(mgr);
    CHECK(mgr->dataBlocksSize == 150 && mgr->peakLevel == 0);
    CHECK(LogCount("realloc") == 0 && LogCount("free") == 0);

    // Failed shrink realloc: silent, buffer/size kept, peak
    // and level/count still reset, no error reported.
    uint8* keepBlocks = mgr->dataBlocks;
    mgr->dataBlocksSize = 1000;
    mgr->dataBlocksLevel = 100;
    mgr->numDataBlockEntries = 2;
    mgr->sampleNum = 63;
    g_failNextAlloc = true;
    g_log.clear();
    _rwDataBlockMgrEmptyBlocks(mgr);
    CHECK(mgr->dataBlocks == keepBlocks);
    CHECK(mgr->dataBlocksSize == 1000);
    CHECK(mgr->peakLevel == 0 && mgr->dataBlocksLevel == 0);
    CHECK(mgr->numDataBlockEntries == 0);
    CHECK(LogCount("RwErrorSet") == 0);

    // Peak 0 on the 64th call with capacity > 0: arena freed
    // outright, size 0.
    mgr->dataBlocksLevel = 0;
    mgr->sampleNum = 63;
    g_log.clear();
    _rwDataBlockMgrEmptyBlocks(mgr);
    CHECK(mgr->dataBlocks == nullptr && mgr->dataBlocksSize == 0);
    CHECK(LogCount("free") == 1);
    _rwDataBlockMgrDestroy(mgr);

    if (failures == 0)
        std::printf("test_data_block_cb: all checks passed\n");
    return failures ? 1 : 0;
}
