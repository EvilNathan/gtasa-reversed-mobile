// Host tests for P2RenderState (p2renderstate.cpp). No
// device, no game process. Engine block, _rwerror /
// RwErrorSet, RwRenderStateGet and the CRGBA ctor get
// strong recording fakes; no libc/libm/std:: stubs.
#undef NDEBUG
#include "../source/game/Renderer/P2RenderState.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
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

// ---- engine block + fakes ----
alignas(16) static unsigned char g_engine[0x800];
void* RwEngineInstance = g_engine;
int32 _rxPipelineGlobalsOffset = 0x400;

static RwGlobals* Engine() {
    return reinterpret_cast<RwGlobals*>(g_engine);
}
static RxRenderStateVector* Default() {
    return reinterpret_cast<RxRenderStateVector*>(g_engine +
                                                  0x408);
}

static int32 g_errorCodes[16];
static uint64 g_errorSize;
static int g_numRwError;
static RwError g_lastError;
static int g_numErrorSet;
static uint64 g_mallocSize;
static int g_numMallocs;
static bool g_failMalloc;
static void* g_freed;
static int g_numFreed;
static int g_ctorArgs[4];
static int g_numCtor;

// Scripted RwRenderStateGet: per-state value written and
// return code; call order recorded.
static uint64 g_getValue[32];
static RwBool g_getReturn[32];
static int g_getOrder[32];
static int g_numGets;

int32 _rwerror(int32 code, ...) {
    if (g_numRwError < 16)
        g_errorCodes[g_numRwError] = code;
    g_numRwError++;
    if (code == static_cast<int32>(0x80000013u)) {
        va_list ap;
        va_start(ap, code);
        g_errorSize = va_arg(ap, uint64);
        va_end(ap);
    }
    return 0x1234;
}
void RwErrorSet(RwError* error) {
    g_lastError = *error;
    g_numErrorSet++;
}
RwBool RwRenderStateGet(RwRenderState state, void* value) {
    g_getOrder[g_numGets++] = static_cast<int>(state);
    if (state == rwRENDERSTATETEXTURERASTER)
        *static_cast<void**>(value) =
            reinterpret_cast<void*>(g_getValue[state]);
    else
        *static_cast<uint32*>(value) =
            static_cast<uint32>(g_getValue[state]);
    return g_getReturn[state];
}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {
    g_ctorArgs[0] = r_;
    g_ctorArgs[1] = g_;
    g_ctorArgs[2] = b_;
    g_ctorArgs[3] = a_;
    g_numCtor++;
}
static void* FakeMalloc(unsigned long size) {
    g_mallocSize = size;
    g_numMallocs++;
    if (g_failMalloc)
        return nullptr;
    void* mem = std::malloc(size);
    std::memset(mem, 0xAB, size);
    return mem;
}
static void FakeFree(void* mem) {
    g_freed = mem;
    g_numFreed++;
    std::free(mem);
}

static void Reset(int32 engineStatus) {
    std::memset(g_engine, 0, sizeof(g_engine));
    Engine()->engineStatus = engineStatus;
    Engine()->memoryFuncs.rwmalloc = &FakeMalloc;
    Engine()->memoryFuncs.rwfree = &FakeFree;
    g_numRwError = 0;
    g_numErrorSet = 0;
    g_errorSize = 0;
    g_numMallocs = 0;
    g_failMalloc = false;
    g_freed = nullptr;
    g_numFreed = 0;
    g_numCtor = 0;
    g_numGets = 0;
    std::memset(g_getValue, 0, sizeof(g_getValue));
    for (int i = 0; i < 32; i++)
        g_getReturn[i] = 1;
}
static void FillSentinel(RxRenderStateVector* v, uint32 base) {
    uint32* words = reinterpret_cast<uint32*>(v);
    for (int i = 0; i < 12; i++)
        words[i] = base + i;
}
static bool IsSentinel(const RxRenderStateVector* v,
                       uint32 base) {
    const uint32* words =
        reinterpret_cast<const uint32*>(v);
    for (int i = 0; i < 12; i++)
        if (words[i] != base + static_cast<uint32>(i))
            return false;
    return true;
}
static uint32 Word(const void* p) {
    uint32 w;
    std::memcpy(&w, p, 4);
    return w;
}

int main() {
    RxRenderStateVector other;

    // ---- engine not started (status 2) ----
    Reset(2);
    CHECK(RxRenderStateVectorGetDefaultRenderStateVector() ==
          nullptr);
    CHECK(g_numRwError == 1 &&
          g_errorCodes[0] ==
              static_cast<int32>(0x80000018u));
    CHECK(g_lastError.pluginID == 0 &&
          g_lastError.errorCode == 0x1234);
    CHECK(RxRenderStateVectorCreate(0) == nullptr);
    CHECK(RxRenderStateVectorCreate(1) == nullptr);
    CHECK(g_numMallocs == 0); // gated before allocating
    CHECK(g_numRwError == 3);
    // Null check wins over the status gate.
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              nullptr) == nullptr);
    CHECK(g_errorCodes[3] ==
          static_cast<int32>(0x80000016u));
    // Non-default pointer: error, untouched.
    FillSentinel(&other, 0x1000);
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              &other) == nullptr);
    CHECK(g_errorCodes[4] ==
          static_cast<int32>(0x80000018u));
    CHECK(IsSentinel(&other, 0x1000));
    CHECK(g_numCtor == 0);
    // The default vector itself is initialised.
    FillSentinel(Default(), 0x2000);
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              Default()) == Default());
    CHECK(g_numCtor == 1);
    CHECK(g_ctorArgs[0] == 255 && g_ctorArgs[1] == 255 &&
          g_ctorArgs[2] == 255 && g_ctorArgs[3] == 255);
    CHECK(Default()->Flags == 7);
    CHECK(Default()->ShadeMode == rwSHADEMODEGOURAUD);
    CHECK(Default()->SrcBlend == rwBLENDSRCALPHA);
    CHECK(Default()->DestBlend == rwBLENDINVSRCALPHA);
    CHECK(Default()->TextureRaster == nullptr);
    CHECK(Default()->AddressModeU == rwTEXTUREADDRESSWRAP);
    CHECK(Default()->AddressModeV == rwTEXTUREADDRESSWRAP);
    CHECK(Default()->FilterMode == rwFILTERLINEAR);
    CHECK(Word(&Default()->BorderColor) == 0xFFFFFFFFu);
    CHECK(Default()->FogType == rwFOGTYPENAFOGTYPE);
    CHECK(Word(&Default()->FogColor) == 0xFFFFFFFFu);

    // ---- engine started (status 3) ----
    Reset(3);
    FillSentinel(Default(), 0x3000);
    CHECK(RxRenderStateVectorGetDefaultRenderStateVector() ==
          Default());
    CHECK(g_numRwError == 0);
    FillSentinel(&other, 0x4000);
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              &other) == &other);
    CHECK(std::memcmp(&other, Default(), 0x30) == 0);
    CHECK(g_numCtor == 0); // copy path, no OpaqueWhite
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              Default()) == Default());
    CHECK(IsSentinel(Default(), 0x3000)); // self-copy
    CHECK(RxRenderStateVectorSetDefaultRenderStateVector(
              nullptr) == nullptr);
    CHECK(g_errorCodes[0] ==
          static_cast<int32>(0x80000016u));

    // Create(0): alloc 0x30, copy of the default.
    RxRenderStateVector* created =
        RxRenderStateVectorCreate(0);
    CHECK(created != nullptr && created != Default());
    CHECK(g_mallocSize == 0x30 && g_numMallocs == 1);
    CHECK(std::memcmp(created, Default(), 0x30) == 0);
    CHECK(g_numGets == 0);
    RxRenderStateVectorDestroy(created);
    CHECK(g_numFreed == 1 && g_freed == created);
    // Destroy(null): error, no free, no status gate.
    RxRenderStateVectorDestroy(nullptr);
    CHECK(g_numFreed == 1);
    CHECK(g_errorCodes[1] ==
          static_cast<int32>(0x80000016u));
    Engine()->engineStatus = 0;
    FillSentinel(&other, 0x5000);
    // (Destroy of a heap block while not started: use a
    // fresh malloc'd block so FakeFree stays valid.)
    RxRenderStateVector* raw = static_cast<RxRenderStateVector*>(
        std::malloc(sizeof(RxRenderStateVector)));
    RxRenderStateVectorDestroy(raw);
    CHECK(g_freed == raw);
    Engine()->engineStatus = 3;

    // Alloc failure: 0x80000013 with size vararg 0x30.
    Reset(3);
    g_failMalloc = true;
    CHECK(RxRenderStateVectorCreate(0) == nullptr);
    CHECK(g_numRwError == 1 &&
          g_errorCodes[0] ==
              static_cast<int32>(0x80000013u));
    CHECK(g_errorSize == 0x30);
    CHECK(g_lastError.pluginID == 0 &&
          g_lastError.errorCode == 0x1234);

    // ---- LoadDriverState ----
    Reset(3);
    CHECK(RxRenderStateVectorLoadDriverState(nullptr) ==
          nullptr);
    CHECK(g_errorCodes[0] ==
          static_cast<int32>(0x80000016u));
    CHECK(g_numGets == 0);
    // Script: perspective+zwrite+vertexAlpha on, ztest off;
    // flag Gets return 0 but still write flag (return
    // ignored for flag states, TERAMATI).
    g_getValue[5] = 1;
    g_getValue[6] = 0;
    g_getValue[8] = 1;
    g_getValue[12] = 1;
    g_getReturn[5] = g_getReturn[6] = 0;
    g_getReturn[8] = g_getReturn[12] = 0;
    g_getValue[7] = rwSHADEMODEFLAT;
    g_getValue[10] = rwBLENDONE;
    g_getValue[11] = rwBLENDZERO;
    g_getValue[1] = 0x12345000;
    g_getValue[2] = rwTEXTUREADDRESSCLAMP;
    g_getValue[9] = rwFILTERNEAREST;
    g_getValue[13] = 0xAABBCCDD;
    g_getValue[16] = rwFOGTYPEEXPONENTIAL;
    g_getValue[15] = 0x11223344;
    FillSentinel(&other, 0x6000);
    CHECK(RxRenderStateVectorLoadDriverState(&other) ==
          &other);
    const int wantOrder[] = {5, 6, 8, 12, 7, 10, 11,
                             1, 2, 9, 13, 16, 15};
    CHECK(g_numGets == 13);
    CHECK(std::memcmp(g_getOrder, wantOrder,
                      sizeof(wantOrder)) == 0);
    CHECK(other.Flags == (1 | 4 | 8)); // fog flag never set
    CHECK(other.ShadeMode == rwSHADEMODEFLAT);
    CHECK(other.SrcBlend == rwBLENDONE);
    CHECK(other.DestBlend == rwBLENDZERO);
    CHECK(other.TextureRaster ==
          reinterpret_cast<RwRaster*>(0x12345000));
    CHECK(other.AddressModeU == rwTEXTUREADDRESSCLAMP);
    CHECK(other.AddressModeV == rwTEXTUREADDRESSCLAMP);
    CHECK(other.FilterMode == rwFILTERNEAREST);
    CHECK(Word(&other.BorderColor) == 0xAABBCCDDu);
    CHECK(other.FogType == rwFOGTYPEEXPONENTIAL);
    CHECK(Word(&other.FogColor) == 0x11223344u);

    // Address Get fails: U still written, V untouched.
    Reset(3);
    g_getValue[2] = rwTEXTUREADDRESSMIRROR;
    g_getReturn[2] = 0;
    FillSentinel(&other, 0x7000);
    uint32 vBefore = Word(&other.AddressModeV);
    RxRenderStateVectorLoadDriverState(&other);
    CHECK(other.AddressModeU == rwTEXTUREADDRESSMIRROR);
    CHECK(Word(&other.AddressModeV) == vBefore);
    CHECK(other.Flags == 0);

    // Create(current != 0): driver state, not the default.
    Reset(3);
    FillSentinel(Default(), 0x3000);
    g_getValue[6] = 1;
    g_getValue[7] = rwSHADEMODEGOURAUD;
    created = RxRenderStateVectorCreate(2);
    CHECK(created != nullptr);
    CHECK(g_numGets == 13);
    CHECK(created->Flags == rxRENDERSTATEFLAG_ZTESTENABLE);
    CHECK(created->ShadeMode == rwSHADEMODEGOURAUD);
    RxRenderStateVectorDestroy(created);
    CHECK(g_freed == created);

    if (failures == 0)
        std::printf("test_p2_render_state: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
