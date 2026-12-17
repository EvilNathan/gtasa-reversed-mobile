// Host tests for SkinMBRMatFx (skinmbrmatfx.cpp). No
// device, no game process. Externals already reversed in
// other TUs (SkinMBR.cpp, EffectPipesMBR.cpp, RpMatFx.cpp,
// RwClump.cpp) get weak recording fakes so the real
// definitions win when linked; _rpSkinGlobals (defined in
// SkinMBR.cpp) gets a weak definition for standalone runs.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/SkinMBRMatFx.h"

#include <cstdint>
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

// ---- weak state + recording fakes (reversed elsewhere) ----
__attribute__((weak)) SkinGlobals _rpSkinGlobals
    asm("_rpSkinGlobals");

static int g_createCalls;
static RpSkinType g_createType[4];
static void* g_createRenderCB[4];
static RxPipeline* g_createResult[4]; // per call index

__attribute__((weak)) RxPipeline* _rpSkinOpenGLPipelineCreate(
    RpSkinType type,
    void (*renderCB)(RwResEntry*, void*, uint8, uint32)) {
    if (g_createCalls < 4) {
        g_createType[g_createCalls] = type;
        g_createRenderCB[g_createCalls] =
            reinterpret_cast<void*>(renderCB);
    }
    RxPipeline* result =
        g_createCalls < 4 ? g_createResult[g_createCalls] : nullptr;
    g_createCalls++;
    return result;
}

static int g_renderCBCalls;
__attribute__((weak)) void _rpMatFXOpenGLAllInOneRenderCB(
    RwResEntry*, void*, const uint8, const RwUInt32) {
    g_renderCBCalls++;
}

static int g_offsetCalls;
static uint32 g_offsetPluginID;
static int32 g_offsetResult;
__attribute__((weak)) int32 RpAtomicGetPluginOffset(
    uint32 pluginID) {
    g_offsetCalls++;
    g_offsetPluginID = pluginID;
    return g_offsetResult;
}

static int g_queryCalls;
static RpAtomic* g_queryAtomic;
static RwBool g_queryResult;
__attribute__((weak)) RwBool RpMatFXAtomicQueryEffects(
    RpAtomic* atomic) {
    g_queryCalls++;
    g_queryAtomic = atomic;
    return g_queryResult;
}

// ---- fixtures ----
static RxPipeline* Pipe(uintptr_t v) {
    return reinterpret_cast<RxPipeline*>(v);
}
static RxPipeline*& Slot(int32 i) {
    return _rpSkinGlobals.platform.pipelines[i];
}

alignas(16) static unsigned char g_atomicBuf[0xA8];
static RpAtomic* Atomic() {
    return reinterpret_cast<RpAtomic*>(g_atomicBuf);
}
static RxPipeline*& AtomicPipeline() {
    return *reinterpret_cast<RxPipeline**>(g_atomicBuf + 0xA0);
}

static void Reset() {
    std::memset(&_rpSkinGlobals, 0, sizeof(_rpSkinGlobals));
    std::memset(g_atomicBuf, 0xAB, sizeof(g_atomicBuf));
    g_createCalls = 0;
    g_renderCBCalls = 0;
    g_offsetCalls = 0;
    g_queryCalls = 0;
    g_offsetResult = -1;
    g_queryResult = 0;
    for (int i = 0; i < 4; i++)
        g_createResult[i] = nullptr;
}

// ---- _rpSkinPipelinesCreate ----
static void TestCreate() {
    Reset();
    // Stale slots must be zeroed/overwritten, never kept.
    for (int i = 0; i < 4; i++)
        Slot(i) = Pipe(0x1000 + i);
    g_createResult[0] = Pipe(0x2000);
    g_createResult[1] = Pipe(0x2001);
    CHECK(_rpSkinPipelinesCreate(0) == 1);
    CHECK(g_createCalls == 2);
    CHECK(g_createType[0] == rpSKINTYPEGENERIC);
    CHECK(g_createRenderCB[0] == nullptr);
    CHECK(g_createType[1] == rpSKINTYPEMATFX);
    CHECK(g_createRenderCB[1] == reinterpret_cast<void*>(
                                     &_rpMatFXOpenGLAllInOneRenderCB));
    CHECK(Slot(0) == Pipe(0x2000));
    CHECK(Slot(1) == Pipe(0x2001));
    CHECK(Slot(2) == nullptr); // zeroed, never filled
    CHECK(Slot(3) == nullptr);
    CHECK(g_renderCBCalls == 0); // only passed, not called

    // flags is ignored: any value, same behaviour.
    Reset();
    g_createResult[0] = Pipe(0x2000);
    g_createResult[1] = Pipe(0x2001);
    CHECK(_rpSkinPipelinesCreate(0xFFFFFFFFu) == 1);
    CHECK(g_createCalls == 2);
    CHECK(Slot(0) == Pipe(0x2000));
    CHECK(Slot(1) == Pipe(0x2001));

    // Creation failure: nulls are stored, return stays 1,
    // and the second creation still runs.
    Reset();
    for (int i = 0; i < 4; i++)
        Slot(i) = Pipe(0x1000 + i);
    CHECK(_rpSkinPipelinesCreate(7) == 1);
    CHECK(g_createCalls == 2);
    CHECK(Slot(0) == nullptr);
    CHECK(Slot(1) == nullptr);
    CHECK(Slot(2) == nullptr);
    CHECK(Slot(3) == nullptr);

    Reset();
    g_createResult[1] = Pipe(0x2001); // generic fails only
    CHECK(_rpSkinPipelinesCreate(0) == 1);
    CHECK(Slot(0) == nullptr);
    CHECK(Slot(1) == Pipe(0x2001));
}

// ---- _rpSkinPipelinesAttach ----
static void SetupAttach() {
    Reset();
    for (int i = 0; i < 4; i++)
        Slot(i) = Pipe(0x3000 + i);
    AtomicPipeline() = Pipe(0x9999);
}

static void TestAttachDirect() {
    // Generic / MatFX attach directly: no plugin or
    // effects query, whatever those would have said.
    SetupAttach();
    g_offsetResult = -1;
    g_queryResult = 0;
    CHECK(_rpSkinPipelinesAttach(Atomic(), rpSKINTYPEGENERIC) ==
          Atomic());
    CHECK(AtomicPipeline() == Pipe(0x3000));
    CHECK(g_offsetCalls == 0);
    CHECK(g_queryCalls == 0);

    SetupAttach();
    g_offsetResult = -1;
    g_queryResult = 0;
    CHECK(_rpSkinPipelinesAttach(Atomic(), rpSKINTYPEMATFX) ==
          Atomic());
    CHECK(AtomicPipeline() == Pipe(0x3001));
    CHECK(g_offsetCalls == 0);
    CHECK(g_queryCalls == 0);

    // A null slot is written through as null.
    SetupAttach();
    Slot(0) = nullptr;
    CHECK(_rpSkinPipelinesAttach(Atomic(), rpSKINTYPEGENERIC) ==
          Atomic());
    CHECK(AtomicPipeline() == nullptr);
}

static void TestAttachFallback() {
    // Every other type: MatFX only when the MatFX atomic
    // plugin offset is >= 1 and effects are enabled.
    const RpSkinType others[] = {
        rpNASKINTYPE, rpSKINTYPETOON,
        static_cast<RpSkinType>(99),
        static_cast<RpSkinType>(-1),
        rpSKINTYPEFORCEENUMSIZEINT,
    };
    for (RpSkinType type : others) {
        SetupAttach();
        g_offsetResult = 0xA8; // plugin present
        g_queryResult = 1;
        CHECK(_rpSkinPipelinesAttach(Atomic(), type) == Atomic());
        CHECK(AtomicPipeline() == Pipe(0x3001));
        CHECK(g_offsetCalls == 1);
        CHECK(g_offsetPluginID == 0x120);
        CHECK(g_queryCalls == 1);
        CHECK(g_queryAtomic == Atomic());

        SetupAttach();
        g_offsetResult = 0xA8;
        g_queryResult = 0; // no effects
        CHECK(_rpSkinPipelinesAttach(Atomic(), type) == Atomic());
        CHECK(AtomicPipeline() == Pipe(0x3000));
        CHECK(g_queryCalls == 1);

        // Offset 0 falls back too (signed >= 1, not != -1)
        // and the query is short-circuited.
        SetupAttach();
        g_offsetResult = 0;
        g_queryResult = 1;
        CHECK(_rpSkinPipelinesAttach(Atomic(), type) == Atomic());
        CHECK(AtomicPipeline() == Pipe(0x3000));
        CHECK(g_offsetCalls == 1);
        CHECK(g_queryCalls == 0);

        SetupAttach();
        g_offsetResult = -1; // plugin absent
        g_queryResult = 1;
        CHECK(_rpSkinPipelinesAttach(Atomic(), type) == Atomic());
        CHECK(AtomicPipeline() == Pipe(0x3000));
        CHECK(g_queryCalls == 0);
    }

    // Boundary: offset exactly 1 passes; any nonzero query
    // result (not just 1) selects MatFX.
    SetupAttach();
    g_offsetResult = 1;
    g_queryResult = -1;
    CHECK(_rpSkinPipelinesAttach(Atomic(), rpSKINTYPETOON) ==
          Atomic());
    CHECK(AtomicPipeline() == Pipe(0x3001));
    CHECK(g_queryCalls == 1);
}

int main() {
    TestCreate();
    TestAttachDirect();
    TestAttachFallback();
    if (failures) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
