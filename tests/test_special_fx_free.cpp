// Host tests for SpecialFxFree (reversed, not
// device-verified). Externals are stubbed here only, weak
// so a future strong definition wins (stub standard of
// this tree); the file-local streak geometry storage is
// defined here with the original _ZL asm labels declared
// in SpecialFxFree.h (SpecialFX.cpp still carries its own
// anonymous-namespace copy -- integration conflict noted
// in the header).

#include "../source/game/Renderer/SpecialFxFree.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                        \
    do {                                                   \
        if (!(cond)) {                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__,       \
                        __LINE__, #cond);                  \
            failures++;                                    \
        }                                                  \
    } while (0)

// ---- streak geometry storage (original _ZL symbols) ----
RxObjSpace3DVertex StreakVertices[4];
uint16 StreakIndexList[12];

// ---- stub state -----------------------------------------
static int g_littleTestCalls;
static int g_transformCalls;
static void* g_transformVertices;
static uint32 g_transformCount;
static void* g_transformMatrix;
static uint32 g_transformFlags;
static bool g_transformOk = true;
static int g_primitiveCalls;
static int32 g_primitiveType;
static uint16* g_primitiveIndices;
static int32 g_primitiveCount;
static int g_endCalls;
static int g_getModelInfoCalls;
static void* g_getModelInfoArg;
static void* g_modelInfoResult;
static int g_removeRefCalls;
static void* g_removeRefArg;
static int g_forAllAtomicsCalls;
static void* g_forAllClump;
static void* g_forAllCallback;
static void* g_forAllData;

// ---- weak function stubs --------------------------------
__attribute__((weak)) void stub_LittleTest()
    asm("_Z10LittleTestv");
__attribute__((weak)) void stub_LittleTest() {
    g_littleTestCalls++;
}

__attribute__((weak)) void* stub_RwIm3DTransform(
    void* vertices, uint32 count, void* matrix,
    uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
__attribute__((weak)) void* stub_RwIm3DTransform(
    void* vertices, uint32 count, void* matrix,
    uint32 flags) {
    g_transformCalls++;
    g_transformVertices = vertices;
    g_transformCount = count;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    return g_transformOk ? vertices : nullptr;
}

__attribute__((weak)) int32 stub_RwIm3DRenderIndexedPrimitive(
    int32 type, uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
__attribute__((weak)) int32 stub_RwIm3DRenderIndexedPrimitive(
    int32 type, uint16* indices, int32 count) {
    g_primitiveCalls++;
    g_primitiveType = type;
    g_primitiveIndices = indices;
    g_primitiveCount = count;
    return 0;
}

__attribute__((weak)) int32 stub_RwIm3DEnd()
    asm("_Z9RwIm3DEndv");
__attribute__((weak)) int32 stub_RwIm3DEnd() {
    g_endCalls++;
    return 0;
}

__attribute__((weak)) void* stub_GetModelInfo(void* atomic)
    asm("_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic");
__attribute__((weak)) void* stub_GetModelInfo(void* atomic) {
    g_getModelInfoCalls++;
    g_getModelInfoArg = atomic;
    return g_modelInfoResult;
}

__attribute__((weak)) void stub_RemoveRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
__attribute__((weak)) void stub_RemoveRef(void* modelInfo) {
    g_removeRefCalls++;
    g_removeRefArg = modelInfo;
}

__attribute__((weak)) void* stub_RpClumpForAllAtomics(
    void* clump, void* callback, void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
__attribute__((weak)) void* stub_RpClumpForAllAtomics(
    void* clump, void* callback, void* data) {
    g_forAllAtomicsCalls++;
    g_forAllClump = clump;
    g_forAllCallback = callback;
    g_forAllData = data;
    // Walk two fake atomics like the real iterator would,
    // so RemoveRefsForAtomic is exercised end to end.
    using Callback = RpAtomic* (*)(RpAtomic*, void*);
    auto cb = reinterpret_cast<Callback>(callback);
    cb(reinterpret_cast<RpAtomic*>(
           static_cast<uintptr_t>(0xA1)),
       data);
    return cb(reinterpret_cast<RpAtomic*>(
                  static_cast<uintptr_t>(0xA2)),
              data);
}

// ---- helpers --------------------------------------------
static uint8& byteAt(CRegisteredMotionBlurStreak& s,
                     int off) {
    return reinterpret_cast<uint8*>(&s)[off];
}

static void resetStubs() {
    g_littleTestCalls = 0;
    g_transformCalls = 0;
    g_transformVertices = nullptr;
    g_transformCount = 0;
    g_transformMatrix = reinterpret_cast<void*>(
        static_cast<uintptr_t>(0xDEAD));
    g_transformFlags = 0;
    g_transformOk = true;
    g_primitiveCalls = 0;
    g_primitiveType = -1;
    g_primitiveIndices = nullptr;
    g_primitiveCount = 0;
    g_endCalls = 0;
    g_getModelInfoCalls = 0;
    g_getModelInfoArg = nullptr;
    g_modelInfoResult = reinterpret_cast<void*>(
        static_cast<uintptr_t>(0xB0B));
    g_removeRefCalls = 0;
    g_removeRefArg = nullptr;
    g_forAllAtomicsCalls = 0;
    g_forAllClump = nullptr;
    g_forAllCallback = nullptr;
    g_forAllData = reinterpret_cast<void*>(
        static_cast<uintptr_t>(0xDEAD));
}

static CRegisteredMotionBlurStreak makeStreak() {
    CRegisteredMotionBlurStreak s{};
    s.id = 42;
    s.colour.r = 0x11;
    s.colour.g = 0x22;
    s.colour.b = 0x33;
    s.colour.a = 255;
    s.aPosition1[0] = CVector(1, 2, 3);
    s.aPosition1[1] = CVector(4, 5, 6);
    s.aPosition1[2] = CVector(7, 8, 9);
    s.aPosition2[0] = CVector(10, 11, 12);
    s.aPosition2[1] = CVector(13, 14, 15);
    s.aPosition2[2] = CVector(16, 17, 18);
    byteAt(s, 0x54) = 1;
    byteAt(s, 0x55) = 1;
    byteAt(s, 0x56) = 1;
    return s;
}

static bool vecEq(const CVector& v, float x, float y,
                  float z) {
    return v.x == x && v.y == y && v.z == z;
}

int main() {
    // Update: shifts both histories, ages bUpdated,
    // clears bUpdated[0]; id survives while a younger
    // byte was set.
    {
        auto s = makeStreak();
        s.Update();
        CHECK(s.id == 42);
        CHECK(vecEq(s.aPosition1[1], 1, 2, 3));
        CHECK(vecEq(s.aPosition1[2], 4, 5, 6));
        CHECK(vecEq(s.aPosition2[1], 10, 11, 12));
        CHECK(vecEq(s.aPosition2[2], 13, 14, 15));
        CHECK(byteAt(s, 0x54) == 0 && byteAt(s, 0x55) == 1 &&
              byteAt(s, 0x56) == 1);
    }

    // Update expiry: neither younger byte set -> id
    // cleared, but the shift/ageing still ran.
    {
        auto s = makeStreak();
        byteAt(s, 0x54) = 0;
        byteAt(s, 0x55) = 0;
        byteAt(s, 0x56) = 1;
        s.Update();
        CHECK(s.id == 0);
        CHECK(vecEq(s.aPosition1[2], 4, 5, 6));
        CHECK(byteAt(s, 0x55) == 0 && byteAt(s, 0x56) == 0);
    }

    // Update has no id check (quirk): a free streak is
    // shifted and aged too, raw bytes > 1 verbatim.
    {
        auto s = makeStreak();
        s.id = 0;
        byteAt(s, 0x54) = 0x80;
        byteAt(s, 0x55) = 0;
        byteAt(s, 0x56) = 0x7F;
        s.Update();
        CHECK(s.id == 0);
        CHECK(vecEq(s.aPosition1[1], 1, 2, 3));
        CHECK(byteAt(s, 0x54) == 0 &&
              byteAt(s, 0x55) == 0x80 &&
              byteAt(s, 0x56) == 0);
        // 0x80 alone keeps it "alive": id restored by hand
        // survives the next Update, then expires.
        s.id = 7;
        s.Update();
        CHECK(s.id == 7 && byteAt(s, 0x56) == 0x80);
        s.Update();
        CHECK(s.id == 0);
    }

    // Render, both segments: segment 1 is drawn last, so
    // StreakVertices hold its quad; alphas 56/28 at
    // colour.a = 255, rgb verbatim, normal/UV stale.
    {
        resetStubs();
        std::memset(static_cast<void*>(StreakVertices), 0xAB,
                    sizeof(StreakVertices));
        for (int i = 0; i < 12; i++)
            StreakIndexList[i] = static_cast<uint16>(i);
        auto s = makeStreak();
        s.Render();
        CHECK(g_littleTestCalls == 2);
        CHECK(g_transformCalls == 2);
        CHECK(g_transformVertices == StreakVertices);
        CHECK(g_transformCount == 4);
        CHECK(g_transformMatrix == nullptr);
        CHECK(g_transformFlags == 1);
        CHECK(g_primitiveCalls == 2);
        CHECK(g_primitiveType == 3);
        CHECK(g_primitiveIndices == StreakIndexList);
        CHECK(g_primitiveCount == 12);
        CHECK(g_endCalls == 2);
        const uint32 rgb = 0x00332211u;
        CHECK(StreakVertices[0].colour ==
              (rgb | (56u << 24)));
        CHECK(StreakVertices[1].colour ==
              (rgb | (56u << 24)));
        CHECK(StreakVertices[2].colour ==
              (rgb | (28u << 24)));
        CHECK(StreakVertices[3].colour ==
              (rgb | (28u << 24)));
        CHECK(vecEq(StreakVertices[0].pos, 4, 5, 6));
        CHECK(vecEq(StreakVertices[1].pos, 13, 14, 15));
        CHECK(vecEq(StreakVertices[2].pos, 7, 8, 9));
        CHECK(vecEq(StreakVertices[3].pos, 16, 17, 18));
        // Normal/UV untouched (0xAB stale bytes).
        uint32 stale;
        std::memcpy(&stale, &StreakVertices[0].normal.x, 4);
        CHECK(stale == 0xABABABABu);
        std::memcpy(&stale, &StreakVertices[3].v, 4);
        CHECK(stale == 0xABABABABu);
    }

    // Render, segment 0 only: alphas 85/56, quad is
    // history 0 -> 1. Segment 1 skipped because
    // bUpdated[2] == 0.
    {
        resetStubs();
        auto s = makeStreak();
        byteAt(s, 0x56) = 0;
        s.Render();
        CHECK(g_transformCalls == 1 && g_endCalls == 1);
        const uint32 rgb = 0x00332211u;
        CHECK(StreakVertices[0].colour ==
              (rgb | (85u << 24)));
        CHECK(StreakVertices[2].colour ==
              (rgb | (56u << 24)));
        CHECK(vecEq(StreakVertices[0].pos, 1, 2, 3));
        CHECK(vecEq(StreakVertices[3].pos, 13, 14, 15));
    }

    // Render gating: a zero younger byte kills segment 0
    // but segment 1 still draws with its own (stepped
    // down) fade; raw byte > 1 counts as updated.
    {
        resetStubs();
        auto s = makeStreak();
        byteAt(s, 0x54) = 0;
        byteAt(s, 0x55) = 0x80;
        s.Render();
        CHECK(g_transformCalls == 1);
        CHECK(StreakVertices[0].colour >> 24 == 56u);
        CHECK(vecEq(StreakVertices[0].pos, 4, 5, 6));
    }
    {
        resetStubs();
        auto s = makeStreak();
        byteAt(s, 0x55) = 0; // kills both segments
        s.Render();
        CHECK(g_littleTestCalls == 0);
        CHECK(g_transformCalls == 0);
        CHECK(g_primitiveCalls == 0 && g_endCalls == 0);
    }

    // Alpha arithmetic: integer /3 first, then float
    // /255 truncated. colour.a = 100, segment 0:
    // near (255/3*100)/255 = 33.33 -> 33,
    // far  (170/3*100)/255 = 56*100/255 = 21.96 -> 21.
    {
        resetStubs();
        auto s = makeStreak();
        s.colour.a = 100;
        byteAt(s, 0x56) = 0;
        s.Render();
        CHECK(StreakVertices[0].colour >> 24 == 33u);
        CHECK(StreakVertices[2].colour >> 24 == 21u);
        // colour.a = 0 still draws, alpha 0.
        resetStubs();
        s.colour.a = 0;
        s.Render();
        CHECK(g_transformCalls == 1);
        CHECK(StreakVertices[0].colour >> 24 == 0u);
    }

    // Null transform: LittleTest still ran, but no
    // primitive and no RwIm3DEnd (quirk), per segment.
    {
        resetStubs();
        g_transformOk = false;
        auto s = makeStreak();
        s.Render();
        CHECK(g_littleTestCalls == 2);
        CHECK(g_transformCalls == 2);
        CHECK(g_primitiveCalls == 0);
        CHECK(g_endCalls == 0);
    }

    // MarkerAtomicCB: stores and returns the atomic; a
    // second call overwrites (last wins).
    {
        void* data = nullptr;
        auto* a1 = reinterpret_cast<RpAtomic*>(
            static_cast<uintptr_t>(0x111));
        auto* a2 = reinterpret_cast<RpAtomic*>(
            static_cast<uintptr_t>(0x222));
        CHECK(MarkerAtomicCB(a1, &data) == a1);
        CHECK(data == a1);
        CHECK(MarkerAtomicCB(a2, &data) == a2);
        CHECK(data == a2);
        CHECK(MarkerAtomicCB(nullptr, &data) == nullptr);
        CHECK(data == nullptr);
    }

    // RemoveRefsCB: GetModelInfo(atomic) -> RemoveRef,
    // data ignored, atomic returned.
    {
        resetStubs();
        auto* atomic = reinterpret_cast<RpAtomic*>(
            static_cast<uintptr_t>(0x333));
        CHECK(RemoveRefsCB(atomic, nullptr) == atomic);
        CHECK(g_getModelInfoCalls == 1);
        CHECK(g_getModelInfoArg == atomic);
        CHECK(g_removeRefCalls == 1);
        CHECK(g_removeRefArg == g_modelInfoResult);
    }

    // RemoveRefsForAtomic: ForAllAtomics(clump,
    // RemoveRefsCB, nullptr); the stub walks two atomics,
    // each getting its model info removed.
    {
        resetStubs();
        auto* clump = reinterpret_cast<RpClump*>(
            static_cast<uintptr_t>(0x444));
        RemoveRefsForAtomic(clump);
        CHECK(g_forAllAtomicsCalls == 1);
        CHECK(g_forAllClump == clump);
        CHECK(g_forAllCallback ==
              reinterpret_cast<void*>(&RemoveRefsCB));
        CHECK(g_forAllData == nullptr);
        CHECK(g_getModelInfoCalls == 2);
        CHECK(g_removeRefCalls == 2);
    }

    if (failures == 0)
        std::printf("test_special_fx_free: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
