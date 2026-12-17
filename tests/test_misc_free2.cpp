// Host tests for MiscFree2 (6 ledger free functions,
// reversed, not device-verified). Weak stubs for externals
// reversed in other TUs (RQVertexState::Apply,
// RenderQueue::Process/Flush, OS_MutexObtain/Release,
// _rwerror/RwErrorSet, al*); OALBase's destructor is defined
// strong here (base of the trash-can test objects). No
// libc/std::/vtable stubs, no vptr assertions.
#include "../source/game/Renderer/MiscFree2.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- storage for externals defined in other TUs ----
RenderQueue* renderQueue;
RQVertexState* RQVertexState::curState;
void* trashMutex = reinterpret_cast<void*>(0x1234);
OSArray<OALBase*> OALBase::trashCan;
uint32 OALBase::livingCount;
OSArray<OALSource*> OALSource::activeSources;
CBuildingPool* CPools::ms_pBuildingPool;

// ---- weak stubs ----
static int g_applyCalls;
static RQVertexState* g_applyArg;
__attribute__((weak)) void
RQVertexState::Apply(RQVertexState* state) {
    ++g_applyCalls;
    g_applyArg = state;
    curState = state;
}
static int g_processCalls, g_flushCalls;
static bool g_changedAtProcess;
__attribute__((weak)) bool RenderQueue::Process() {
    ++g_processCalls;
    g_changedAtProcess = bufferChanged;
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() { ++g_flushCalls; }
static int g_obtainCalls, g_releaseCalls;
static void* g_lastMutex;
__attribute__((weak)) void OS_MutexObtain(void* mutex) {
    ++g_obtainCalls;
    g_lastMutex = mutex;
}
__attribute__((weak)) void OS_MutexRelease(void* mutex) {
    ++g_releaseCalls;
    g_lastMutex = mutex;
}
static int32 g_rwerrorCode, g_errorPlugin, g_errorCode;
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g_rwerrorCode = code;
    return code;
}
__attribute__((weak)) RwError* RwErrorSet(RwError* error) {
    g_errorPlugin = error->pluginID;
    g_errorCode = error->errorCode;
    return error;
}
static int32 g_processed;
static int g_getCalls, g_unqueueCalls, g_queueCalls;
static uint32 g_lastSource, g_queuedBuffer;
__attribute__((weak)) void alGetSourcei(uint32 source, int32 param,
                                        int32* value) {
    ++g_getCalls;
    g_lastSource = source;
    CHECK(param == 0x1016); // AL_BUFFERS_PROCESSED
    *value = g_processed;
}
__attribute__((weak)) void
alSourceUnqueueBuffers(uint32 source, int32 count,
                       uint32* buffers) {
    ++g_unqueueCalls;
    CHECK(source == g_lastSource && count == 1);
    *buffers = 777; // discarded by the original
}
__attribute__((weak)) void
alSourceQueueBuffers(uint32 source, int32 count,
                     const uint32* buffers) {
    ++g_queueCalls;
    CHECK(source == g_lastSource && count == 1);
    g_queuedBuffer = *buffers;
}

// Base destructor, strong (see header note).
OALBase::~OALBase() {}

namespace {

struct TestTarget : RQRenderTarget {
    TestTarget(RQTargetColorType c)
        : RQRenderTarget(c, TDT_None) {}
};

void TestGetES2AndRx() {
    TestTarget rgb565(TCT_RGB_565), rgba(TCT_RGBA_8888),
        other(static_cast<RQTargetColorType>(7));
    CHECK(GetES2TargetFormat(&rgb565) == TF_RGB_565);
    CHECK(GetES2TargetFormat(&rgba) == TF_RGBA_8888);
    CHECK(GetES2TargetFormat(&other) == TF_RGBA_8888);
    CHECK(_rxNotAFunction17(0) == 0);
    CHECK(_rxNotAFunction17(3) == 9);
    CHECK(_rxNotAFunction17(-4) == 16);
    CHECK(_rxNotAFunction17(65536) == 0); // int32 wraparound
}

alignas(16) char g_queueStorage[0x430];
char g_queueBuf[0x2000];
RenderQueue* Queue() {
    return reinterpret_cast<RenderQueue*>(g_queueStorage);
}
void ResetQueue(bool multiThread, bool useMutex,
                std::ptrdiff_t endOffset) {
    std::memset(g_queueStorage, 0, sizeof(g_queueStorage));
    std::memset(g_queueBuf, 0, sizeof(g_queueBuf));
    RenderQueue* q = Queue();
    q->multiThread = multiThread;
    q->useMutex = useMutex;
    q->commandMutex = reinterpret_cast<void*>(0x5678);
    q->queueStart = g_queueBuf;
    q->queueEnd = g_queueBuf + endOffset;
    q->mainPointer = g_queueBuf;
    q->mainWorkPointer = g_queueBuf;
    renderQueue = q;
    g_processCalls = g_flushCalls = 0;
    g_obtainCalls = g_releaseCalls = 0;
}
const RQVertexBufferDescription& Desc(const char* bytes) {
    return *reinterpret_cast<const RQVertexBufferDescription*>(
        bytes);
}

void TestRQSetDescription() {
    char desc[0x8C];
    std::memset(desc, 0, sizeof(desc));
    desc[4] = 0x2A;
    // Initial state quirk: bufferChanged starts true and the
    // cache is zeroed, so an all-zero description still
    // enqueues on the first call.
    CHECK(bufferChanged == true);
    std::memset(cachedDescription, 0, 0x8C);
    char zero[0x8C] = {};
    ResetQueue(false, false, 0x2000);
    RQVertexState::curState = nullptr;
    g_applyCalls = 0;
    RQSetDescription(Desc(zero));
    CHECK(g_applyCalls == 0); // no current state
    CHECK(g_processCalls == 1 && g_flushCalls == 0);
    CHECK(g_changedAtProcess == true); // cleared only after
    CHECK(bufferChanged == false);
    CHECK(Queue()->curQueueingCommand == rqSetVertexDescription);
    int32 word;
    std::memcpy(&word, g_queueBuf, 4);
    CHECK(word == 13);
    std::memcpy(&word, g_queueBuf + 4, 4);
    CHECK(word == 1); // bufferChanged word
    CHECK(std::memcmp(g_queueBuf + 8, zero, 0x8C) == 0);
    CHECK(Queue()->mainPointer == g_queueBuf + 8 + 0x8C);
    CHECK(Queue()->mainWorkPointer == Queue()->mainPointer);

    // Unchanged + not changed: no enqueue, no Process.
    ResetQueue(false, false, 0x2000);
    RQSetDescription(Desc(zero));
    CHECK(g_processCalls == 0);
    CHECK(Queue()->mainWorkPointer == g_queueBuf);

    // Changed description with a current state: Apply(nullptr)
    // first, cache updated, mutex taken, multiThread skips
    // Process, near-full queue Flushes.
    alignas(8) char stateStorage[8] = {};
    RQVertexState::curState =
        reinterpret_cast<RQVertexState*>(stateStorage);
    ResetQueue(true, true, 8 + 0x8C + 0x100);
    RQSetDescription(Desc(desc));
    CHECK(g_applyCalls == 1 && g_applyArg == nullptr);
    CHECK(std::memcmp(cachedDescription, desc, 0x8C) == 0);
    CHECK(g_obtainCalls == 1 && g_releaseCalls == 1);
    CHECK(g_lastMutex == reinterpret_cast<void*>(0x5678));
    CHECK(g_processCalls == 0); // multiThread
    CHECK(g_flushCalls == 1);   // mainPointer + 0x400 > queueEnd
    std::memcpy(&word, g_queueBuf + 4, 4);
    CHECK(word == 0); // bufferChanged was clear
    CHECK(std::memcmp(g_queueBuf + 8, desc, 0x8C) == 0);

    // Same description but bufferChanged set: enqueues again.
    bufferChanged = true;
    ResetQueue(false, false, 0x2000);
    RQSetDescription(Desc(desc));
    CHECK(g_processCalls == 1);
    std::memcpy(&word, g_queueBuf + 4, 4);
    CHECK(word == 1);
    CHECK(bufferChanged == false);
}

void TestBMP() {
    RwRGBA palette[16];
    for (int i = 0; i < 16; ++i)
        palette[i] = RwRGBA{uint8(i), uint8(i + 16),
                            uint8(i + 32), uint8(200)};
    uint8 pixels[64];
    RwImage image{};
    image.width = 5;
    image.stride = 32;
    image.cpPixels = pixels;
    image.palette = palette;

    // 1 -> 8, row y=1.
    image.depth = 8;
    std::memset(pixels, 0xEE, sizeof(pixels));
    uint8 span1[] = {0xB0}; // 10110...
    CHECK(BMPImageSetSpan(&image, 1, span1, 1, 0) == 1);
    const uint8 want1[] = {1, 0, 1, 1, 0};
    CHECK(std::memcmp(pixels + 32, want1, 5) == 0);
    CHECK(pixels[0] == 0xEE);

    // 4 -> 32 through palette.
    image.depth = 32;
    uint8 span4[] = {0x12, 0x30, 0xF0};
    CHECK(BMPImageSetSpan(&image, 0, span4, 4, 0) == 1);
    RwRGBA* rgba = reinterpret_cast<RwRGBA*>(pixels);
    CHECK(rgba[0].r == 1 && rgba[1].r == 2 && rgba[2].r == 3 &&
          rgba[3].r == 0 && rgba[4].r == 15);
    CHECK(rgba[4].a == 200); // palette alpha kept

    // 8 -> 8 memcpy.
    image.depth = 8;
    uint8 span8[] = {9, 8, 7, 6, 5};
    CHECK(BMPImageSetSpan(&image, 0, span8, 8, 0) == 1);
    CHECK(std::memcmp(pixels, span8, 5) == 0);

    // 15 -> 32 (555) and 16 -> 32 (565), alpha forced.
    image.depth = 32;
    image.width = 1;
    uint8 span15[] = {0xFF, 0x7F}; // 0x7FFF
    CHECK(BMPImageSetSpan(&image, 0, span15, 15, 0) == 1);
    CHECK(rgba[0].r == 0xF8 && rgba[0].g == 0xF8 &&
          rgba[0].b == 0xF8 && rgba[0].a == 0xFF);
    uint8 span16[] = {0xE0, 0x07}; // 0x07E0 green
    CHECK(BMPImageSetSpan(&image, 0, span16, 16, 0) == 1);
    CHECK(rgba[0].r == 0 && rgba[0].g == 0xFC &&
          rgba[0].b == 0 && rgba[0].a == 0xFF);

    // 24 -> 32 both byte orders; 32 -> 32 alpha forced.
    uint8 span24[] = {10, 20, 30};
    CHECK(BMPImageSetSpan(&image, 0, span24, 24, 0) == 1);
    CHECK(rgba[0].r == 30 && rgba[0].g == 20 && rgba[0].b == 10);
    CHECK(BMPImageSetSpan(&image, 0, span24, 24, 1) == 1);
    CHECK(rgba[0].r == 10 && rgba[0].g == 20 && rgba[0].b == 30);
    uint8 span32[] = {1, 2, 3, 4};
    CHECK(BMPImageSetSpan(&image, 0, span32, 32, 0) == 1);
    CHECK(rgba[0].r == 1 && rgba[0].g == 2 && rgba[0].b == 3 &&
          rgba[0].a == 0xFF);

    // Unsupported pair: error reported, returns 0.
    image.depth = 8;
    CHECK(BMPImageSetSpan(&image, 0, span32, 32, 0) == 0);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000008u));
    CHECK(g_errorPlugin == 0);
    CHECK(g_errorCode == static_cast<int32>(0x80000008u));
}

int g_deleted[8];
struct TrashObj : OALBase {
    int id;
    explicit TrashObj(int id_) : id(id_) {}
    ~TrashObj() override { g_deleted[id]++; }
};

void TestOALService() {
    // Trash drain: delete slot 0, swap-remove last into it.
    OALBase* trash[4] = {new TrashObj(0), new TrashObj(1),
                         nullptr, new TrashObj(3)};
    OALBase::trashCan = OSArray<OALBase*>{};
    OALBase::trashCan.numAlloced = 4;
    OALBase::trashCan.numEntries = 4;
    OALBase::trashCan.dataPtr = trash;
    g_obtainCalls = g_releaseCalls = 0;

    // Active sources in raw storage (no ctor/vtable needed:
    // OALService only reads/writes fields).
    alignas(16) char srcStorage[3][0x40] = {};
    alignas(16) char bufStorage[0x18] = {};
    OALBuffer* buffer =
        reinterpret_cast<OALBuffer*>(bufStorage);
    buffer->bufferId = 4242;
    OALSource* sources[3];
    for (int i = 0; i < 3; ++i) {
        sources[i] =
            reinterpret_cast<OALSource*>(srcStorage[i]);
        sources[i]->sourceId = 100 + i;
        sources[i]->curState = 9;
        sources[i]->oalBuffer = buffer;
    }
    sources[0]->type = OST_Static;
    sources[1]->type = OST_Preloop;
    sources[2]->type = OST_Streaming;
    OALSource::activeSources = OSArray<OALSource*>{};
    OALSource::activeSources.numAlloced = 3;
    OALSource::activeSources.numEntries = 3;
    OALSource::activeSources.dataPtr = sources;

    g_processed = 2;
    g_getCalls = g_unqueueCalls = g_queueCalls = 0;
    OALService();
    CHECK(g_obtainCalls == 1 && g_releaseCalls == 1);
    CHECK(g_lastMutex == trashMutex);
    CHECK(OALBase::trashCan.numEntries == 0);
    CHECK(g_deleted[0] == 1 && g_deleted[1] == 1 &&
          g_deleted[3] == 1);
    for (int i = 0; i < 3; ++i)
        CHECK(sources[i]->curState == 0);
    CHECK(g_getCalls == 1 && g_lastSource == 101);
    CHECK(g_unqueueCalls == 2 && g_queueCalls == 2);
    CHECK(g_queuedBuffer == 4242); // &oalBuffer->bufferId

    // processed == 0: no unqueue/queue.
    g_processed = 0;
    g_unqueueCalls = g_queueCalls = 0;
    sources[1]->curState = 5;
    OALService();
    CHECK(g_unqueueCalls == 0 && g_queueCalls == 0);
    CHECK(sources[1]->curState == 0);
    CHECK(OALBase::trashCan.numEntries == 0);
    // Stack arrays: keep the OSArray destructors from freeing.
    OALBase::trashCan.dataPtr = nullptr;
    OALBase::trashCan.numAlloced = 0;
    OALSource::activeSources.dataPtr = nullptr;
    OALSource::activeSources.numEntries = 0;
    OALSource::activeSources.numAlloced = 0;
}

void TestIsBuilding() {
    alignas(16) char storage[0x60 * 6];
    char* base = storage + 0x60;
    uint8 flags[4] = {0x00, 0x80, 0x7F, 0x00};
    CBuildingPool pool{};
    pool.m_aStorage =
        reinterpret_cast<CBuilding*>(base);
    pool.m_aFlags = flags;
    pool.m_nSize = 4;
    CPools::ms_pBuildingPool = &pool;
    auto at = [&](std::ptrdiff_t off) {
        return reinterpret_cast<CBuilding*>(base + off);
    };
    CHECK(!IsBuildingPointerValid(nullptr));
    CHECK(IsBuildingPointerValid(at(0)));
    CHECK(IsBuildingPointerValid(at(31)));  // window quirk
    CHECK(!IsBuildingPointerValid(at(32))); // past window
    CHECK(!IsBuildingPointerValid(at(0x60)));     // free flag
    CHECK(IsBuildingPointerValid(at(0x60 * 2)));  // flag 0x7F
    CHECK(IsBuildingPointerValid(at(0x60 * 3 + 16)));
    CHECK(!IsBuildingPointerValid(at(0x60 * 4))); // index==size
    CHECK(!IsBuildingPointerValid(at(-0x60)));    // before pool
}

} // namespace

int main() {
    TestGetES2AndRx();
    TestRQSetDescription();
    TestBMP();
    TestOALService();
    TestIsBuilding();
    if (failures == 0)
        std::printf("test_misc_free2: all checks passed\n");
    return failures ? 1 : 0;
}
