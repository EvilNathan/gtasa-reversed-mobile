// Host tests for ClumpLoadFree (RwStuff/ClumpLoad.cpp).
// No device, no game process. Every external is already
// reversed elsewhere, so the recording fakes are weak: this TU
// links standalone with ClumpLoadFree.cpp, and the strong
// definitions win at integration.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>

#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Renderer/ClumpLoadFree.h"

// Declared locally in ClumpLoadFree.cpp (see its header).
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- scripted stream ----------------------------------------------
struct ChunkStep {
    uint32 type;
    RwBool result;
    uint32 length;
};
struct ReadStep {
    std::vector<uint8> bytes;
    int32 ret; // -1 = full length
};
static std::deque<ChunkStep> g_chunks;
static std::deque<ReadStep> g_reads;
static std::deque<RpGeometry*> g_geometries; // nullptr = fail
static int g_findCalls = 0, g_readCalls = 0, g_skipCalls = 0;
static uint32 g_lastSkip = 0;
static bool g_scriptError = false;

static void PushChunk(uint32 type, RwBool result = 1,
                      uint32 length = 0) {
    g_chunks.push_back({type, result, length});
}
template <typename T> static void PushRead(const T& value) {
    ReadStep step;
    step.bytes.resize(sizeof(T));
    std::memcpy(step.bytes.data(), &value, sizeof(T));
    step.ret = -1;
    g_reads.push_back(step);
}

// ---- recording state ----------------------------------------------
static int g_clumpCreate = 0, g_clumpDestroy = 0, g_addAtomic = 0;
static int g_atomicCreate = 0, g_atomicDestroy = 0;
static int g_setFrame = 0, g_setGeometry = 0;
static int g_geomRead = 0, g_geomDestroy = 0;
static int g_frameRead = 0, g_frameDeinit = 0;
static int32 g_frameDeinitCount = -1;
static int g_malloc = 0, g_free = 0, g_freeNull = 0;
static bool g_clumpCreateFail = false, g_atomicCreateFail = false;
static bool g_frameReadFail = false, g_mallocFail = false;
static RpClump* g_lastClump = nullptr;
static RpAtomic* g_lastAtomic = nullptr;
static RwFrame* g_lastSetFrame = nullptr;
static RpGeometry* g_lastSetGeometry = nullptr;
static uint32 g_lastSetGeometryFlags = 0xFFFFFFFF;
static std::vector<RpAtomic*> g_addedAtomics;

static RwFrame g_frameStorage[4];
static RwFrame* g_frames[4] = {&g_frameStorage[0], &g_frameStorage[1],
                               &g_frameStorage[2], &g_frameStorage[3]};
static int32 g_numFrames = 2;

static RpGeometry* NewGeometry() {
    return static_cast<RpGeometry*>(std::calloc(1, sizeof(RpGeometry)));
}

// ---- weak fakes -----------------------------------------------------
WEAK RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32* length,
                              uint32* version) {
    ++g_findCalls;
    if (g_chunks.empty() || g_chunks.front().type != type) {
        g_scriptError = true;
        return 0;
    }
    ChunkStep step = g_chunks.front();
    g_chunks.pop_front();
    if (length)
        *length = step.length;
    if (version)
        *version = 0x36003;
    return step.result;
}
WEAK uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    ++g_readCalls;
    if (g_reads.empty()) {
        g_scriptError = true;
        return 0;
    }
    ReadStep step = g_reads.front();
    g_reads.pop_front();
    uint32 n = length < step.bytes.size()
                   ? length
                   : static_cast<uint32>(step.bytes.size());
    std::memcpy(buffer, step.bytes.data(), n);
    return step.ret < 0 ? length : static_cast<uint32>(step.ret);
}
WEAK RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    ++g_skipCalls;
    g_lastSkip = offset;
    return stream;
}
WEAK rwFrameList* _rwFrameListStreamRead(RwStream*,
                                         rwFrameList* frameList) {
    ++g_frameRead;
    if (g_frameReadFail)
        return nullptr;
    frameList->frames = g_frames;
    frameList->numFrames = g_numFrames;
    return frameList;
}
WEAK rwFrameList* _rwFrameListDeinitialize(rwFrameList* frameList) {
    ++g_frameDeinit;
    g_frameDeinitCount = frameList->numFrames;
    if (frameList->numFrames != 0)
        frameList->frames = nullptr; // keeps numFrames, like the real one
    return frameList;
}
WEAK RpClump* RpClumpCreate() {
    ++g_clumpCreate;
    if (g_clumpCreateFail)
        return nullptr;
    g_lastClump =
        static_cast<RpClump*>(std::calloc(1, sizeof(RpClump)));
    return g_lastClump;
}
WEAK RwBool RpClumpDestroy(RpClump*) {
    ++g_clumpDestroy;
    return 1;
}
WEAK RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic) {
    ++g_addAtomic;
    g_addedAtomics.push_back(atomic);
    return clump;
}
WEAK RpAtomic* RpAtomicCreate() {
    ++g_atomicCreate;
    if (g_atomicCreateFail)
        return nullptr;
    g_lastAtomic =
        static_cast<RpAtomic*>(std::calloc(1, sizeof(RpAtomic)));
    return g_lastAtomic;
}
WEAK RwBool RpAtomicDestroy(RpAtomic*) {
    ++g_atomicDestroy;
    return 1;
}
WEAK RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    ++g_setFrame;
    g_lastSetFrame = frame;
    return atomic;
}
WEAK RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                                   RpGeometry* geometry, uint32 flags) {
    ++g_setGeometry;
    g_lastSetGeometry = geometry;
    g_lastSetGeometryFlags = flags;
    return atomic;
}
WEAK RpGeometry* RpGeometryStreamRead(RwStream*) {
    ++g_geomRead;
    if (g_geometries.empty()) {
        g_scriptError = true;
        return nullptr;
    }
    RpGeometry* geometry = g_geometries.front();
    g_geometries.pop_front();
    return geometry;
}
WEAK RwBool RpGeometryDestroy(RpGeometry*) {
    ++g_geomDestroy;
    return 1;
}
WEAK void* CMemoryMgr::Malloc(unsigned long size) {
    ++g_malloc;
    if (g_mallocFail)
        return nullptr;
    return std::malloc(size);
}
WEAK void CMemoryMgr::Free(void* ptr) {
    ++g_free;
    if (!ptr)
        ++g_freeNull;
    std::free(ptr);
}

// ---- helpers --------------------------------------------------------
struct FakeStream {
    uint8 pad[0x10];
    uint32 word; // +0x10, saved/diffed by Read1/Read2
};
static FakeStream g_streamStorage;
static RwStream* Stream() {
    return reinterpret_cast<RwStream*>(&g_streamStorage);
}

static void Reset() {
    RpClumpGtaCancelStream(); // clear split-load globals
    g_chunks.clear();
    g_reads.clear();
    g_geometries.clear();
    g_findCalls = g_readCalls = g_skipCalls = 0;
    g_lastSkip = 0;
    g_scriptError = false;
    g_clumpCreate = g_clumpDestroy = g_addAtomic = 0;
    g_atomicCreate = g_atomicDestroy = 0;
    g_setFrame = g_setGeometry = 0;
    g_geomRead = g_geomDestroy = 0;
    g_frameRead = g_frameDeinit = 0;
    g_frameDeinitCount = -1;
    g_malloc = g_free = g_freeNull = 0;
    g_clumpCreateFail = g_atomicCreateFail = false;
    g_frameReadFail = g_mallocFail = false;
    g_lastClump = nullptr;
    g_lastAtomic = nullptr;
    g_lastSetFrame = nullptr;
    g_lastSetGeometry = nullptr;
    g_lastSetGeometryFlags = 0xFFFFFFFF;
    g_addedAtomics.clear();
    g_numFrames = 2;
    g_streamStorage.word = 0;
}

// Header + frame list + geometry list prologue shared by the
// whole-clump and split reads.
static void PushPrologue(int32 numAtomics, int32 numGeoms) {
    PushChunk(1, 1, 12);
    RpClumpChunkInfo info = {numAtomics, 5, 7}; // lights/cameras ignored
    PushRead(info);
    PushChunk(0xE);
    PushChunk(0x1A);
    PushChunk(1, 1, 4);
    PushRead(numGeoms);
}
static void PushGeometry(RpGeometry* geometry) {
    PushChunk(0xF);
    g_geometries.push_back(geometry);
}
static void PushAtomic(int32 frameIndex, int32 geometryIndex,
                       int32 flags) {
    PushChunk(0x14);
    PushChunk(1, 1, 12);
    rpAtomicChunkInfo info = {frameIndex, geometryIndex, flags};
    PushRead(info);
}

int main() {
    // Stub: always true, nothing touched.
    Reset();
    CHECK(RpClumpStreamReadAtomics(nullptr, nullptr));
    CHECK(g_findCalls == 0 && g_readCalls == 0);

    // Whole-clump happy path.
    Reset();
    PushPrologue(2, 2);
    RpGeometry* geom0 = NewGeometry();
    RpGeometry* geom1 = NewGeometry();
    PushGeometry(geom0);
    PushGeometry(geom1);
    PushAtomic(1, 0, 0x1AB);
    PushAtomic(0, 1, 0x04);
    RpClump* clump = RpClumpGtaStreamRead(Stream());
    CHECK(clump != nullptr && clump == g_lastClump);
    CHECK(!g_scriptError && g_chunks.empty() && g_reads.empty());
    CHECK(clump->object.parent == &g_frameStorage[0]);
    CHECK(g_addAtomic == 2 && g_addedAtomics.size() == 2);
    CHECK(g_addedAtomics[0]->pad00[2] == 0xAB); // flags byte truncated
    CHECK(g_addedAtomics[1]->pad00[2] == 0x04);
    CHECK(g_setFrame == 2 && g_lastSetFrame == &g_frameStorage[0]);
    CHECK(g_setGeometry == 2 && g_lastSetGeometry == geom1);
    CHECK(g_lastSetGeometryFlags == 0);
    CHECK(g_geomDestroy == 2 && g_free == 1 && g_freeNull == 0);
    CHECK(g_frameDeinit == 1 && g_clumpDestroy == 0);
    CHECK(g_atomicDestroy == 0);

    // Frame-list chunk failure leaks the clump (quirk).
    Reset();
    PushChunk(1, 1, 12);
    RpClumpChunkInfo info = {1, 0, 0};
    PushRead(info);
    PushChunk(0xE, 0);
    CHECK(RpClumpGtaStreamRead(Stream()) == nullptr);
    CHECK(g_clumpCreate == 1 && g_clumpDestroy == 0);
    CHECK(g_frameRead == 0 && g_frameDeinit == 0);

    // Geometry failure leaks array + geometries already read.
    Reset();
    PushPrologue(1, 2);
    PushGeometry(NewGeometry());
    PushGeometry(nullptr);
    CHECK(RpClumpGtaStreamRead(Stream()) == nullptr);
    CHECK(g_geomDestroy == 0 && g_free == 0);
    CHECK(g_frameDeinit == 1 && g_clumpDestroy == 1);

    // Atomic chunk failure destroys geometries and the clump.
    Reset();
    PushPrologue(1, 1);
    PushGeometry(NewGeometry());
    PushChunk(0x14, 0);
    CHECK(RpClumpGtaStreamRead(Stream()) == nullptr);
    CHECK(g_geomDestroy == 1 && g_free == 1);
    CHECK(g_frameDeinit == 1 && g_clumpDestroy == 1);
    CHECK(g_addAtomic == 0);

    // Empty geometry list: atomic reads its geometry inline and
    // destroys it after SetGeometry; numFrames 0 skips SetFrame.
    Reset();
    g_numFrames = 0;
    PushPrologue(1, 0);
    RpGeometry* inlineGeom = NewGeometry();
    PushAtomic(0, 0, 0x02);
    PushGeometry(inlineGeom);
    clump = RpClumpGtaStreamRead(Stream());
    CHECK(clump != nullptr);
    CHECK(g_setFrame == 0);
    CHECK(g_setGeometry == 1 && g_lastSetGeometry == inlineGeom);
    CHECK(g_geomDestroy == 1 && g_free == 0); // numGeoms 0: no free
    CHECK(g_atomicDestroy == 0 && g_addAtomic == 1);

    // Inline geometry failure destroys the atomic.
    Reset();
    PushPrologue(1, 0);
    PushAtomic(0, 0, 0);
    PushGeometry(nullptr);
    CHECK(RpClumpGtaStreamRead(Stream()) == nullptr);
    CHECK(g_atomicDestroy == 1 && g_clumpDestroy == 1);

    // Negative geometry count: null array, loading proceeds,
    // cleanup frees nullptr without destroying (quirk).
    Reset();
    PushPrologue(0, -3);
    clump = RpClumpGtaStreamRead(Stream());
    CHECK(clump != nullptr);
    CHECK(g_malloc == 0 && g_geomRead == 0);
    CHECK(g_geomDestroy == 0 && g_free == 1 && g_freeNull == 1);

    // Split load: Read1 takes numGeoms/2, Read2 the rest.
    Reset();
    g_streamStorage.word = 1000;
    PushPrologue(1, 5);
    for (int i = 0; i < 2; i++)
        PushGeometry(NewGeometry());
    CHECK(RpClumpGtaStreamRead1(Stream()));
    CHECK(g_geomRead == 2 && g_clumpCreate == 0);
    CHECK(g_frameDeinit == 0 && g_geomDestroy == 0);
    g_streamStorage.word = 400; // rewound between phases
    for (int i = 0; i < 3; i++)
        PushGeometry(NewGeometry());
    PushAtomic(1, 4, 0x08);
    clump = RpClumpGtaStreamRead2(Stream());
    CHECK(clump != nullptr && !g_scriptError);
    CHECK(g_skipCalls == 1 && g_lastSkip == 600);
    CHECK(g_geomRead == 5 && g_addAtomic == 1);
    CHECK(g_geomDestroy == 5 && g_free == 1);
    CHECK(g_frameDeinit == 1 && g_clumpDestroy == 0);

    // Read1 with one geometry reads none (1/2 == 0).
    Reset();
    PushPrologue(0, 1);
    CHECK(RpClumpGtaStreamRead1(Stream()));
    CHECK(g_geomRead == 0);
    PushGeometry(NewGeometry());
    CHECK(RpClumpGtaStreamRead2(Stream()) != nullptr);
    CHECK(g_geomRead == 1 && g_geomDestroy == 1);

    // Read1 geometry failure: frame list deinitialized, the
    // geometry already read stays for CancelStream.
    Reset();
    PushPrologue(1, 4);
    PushGeometry(NewGeometry());
    PushGeometry(nullptr);
    CHECK(!RpClumpGtaStreamRead1(Stream()));
    CHECK(g_frameDeinit == 1 && g_geomDestroy == 0 && g_free == 0);
    RpClumpGtaCancelStream();
    CHECK(g_geomDestroy == 1 && g_free == 1); // null slots skipped
    CHECK(g_frameDeinit == 2);
    RpClumpGtaCancelStream(); // counts already zeroed
    CHECK(g_geomDestroy == 1 && g_free == 1);
    CHECK(g_frameDeinitCount == 0); // CancelStream zeroed numFrames

    // Read2 clump-create failure touches no globals; Cancel
    // still cleans the pending split load up.
    Reset();
    PushPrologue(1, 2);
    PushGeometry(NewGeometry());
    CHECK(RpClumpGtaStreamRead1(Stream()));
    g_clumpCreateFail = true;
    CHECK(RpClumpGtaStreamRead2(Stream()) == nullptr);
    CHECK(g_skipCalls == 0 && g_geomRead == 1 && g_geomDestroy == 0);
    RpClumpGtaCancelStream();
    CHECK(g_geomDestroy == 1 && g_free == 1 && g_frameDeinit == 1);

    // Read2 remaining-geometry failure cleans everything up.
    Reset();
    PushPrologue(1, 3);
    PushGeometry(NewGeometry());
    CHECK(RpClumpGtaStreamRead1(Stream()));
    PushGeometry(NewGeometry());
    PushGeometry(nullptr);
    CHECK(RpClumpGtaStreamRead2(Stream()) == nullptr);
    CHECK(g_geomDestroy == 2 && g_free == 1);
    CHECK(g_frameDeinit == 1 && g_clumpDestroy == 1);

    if (failures == 0)
        std::printf("test_clump_load_free: all checks passed\n");
    return failures ? 1 : 0;
}
