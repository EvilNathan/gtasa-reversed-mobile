// Host tests for CMovingThings (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs and not-yet-reversed sibling functions alike get
// weak out-of-line stubs so a future strong definition wins.

#include "../source/game/Renderer/MovingThings.h"

#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stub state -------------------------------------------------------
static char g_seq[256];
static int g_seqLen;
static void seq(char c) {
    g_seq[g_seqLen++] = c;
    g_seq[g_seqLen] = '\0';
}
static int g_escalatorUpdateIdx[32];
static int g_escalatorUpdateCount;
static int g_removeIds[64];
static bool g_removeDeletingFlag[64];
static int g_removeCount;
static int g_dtorIds[64];
static bool g_dtorDeletingFlag[64];
static int g_dtorCount;

// Fake step object: vptr + id. The deleting destructor is
// vtable slot 1, exactly where Shutdown calls it.
struct FakeStep {
    void** vptr;
    int id;
};
static void fakeDeletingDtor(void* self) {
    FakeStep* step = static_cast<FakeStep*>(self);
    g_dtorIds[g_dtorCount] = step->id;
    g_dtorDeletingFlag[g_dtorCount] = deletingEscalator;
    g_dtorCount++;
}
static void* g_fakeVtable[2] = {nullptr,
                                reinterpret_cast<void*>(
                                    &fakeDeletingDtor)};
static FakeStep g_steps[64];
static CObject* fakeStep(int slot, int id) {
    g_steps[slot].vptr = g_fakeVtable;
    g_steps[slot].id = id;
    return reinterpret_cast<CObject*>(&g_steps[slot]);
}

// Remove() side-effect modes for the reload quirks.
static int g_removeMode; // 0 plain, 1 null the slot, 2 shrink counts
static CEscalator* g_removeEscalator;
static int g_removeSlot;

// ---- weak function stubs ----------------------------------------------
__attribute__((weak)) void stub_pointLightsInit()
    asm("_ZN12CPointLights4InitEv");
__attribute__((weak)) void stub_pointLightsInit() { seq('P'); }

__attribute__((weak)) void stub_escalatorsInit()
    asm("_ZN11CEscalators4InitEv");
__attribute__((weak)) void stub_escalatorsInit() { seq('E'); }

__attribute__((weak)) void stub_planeTrailsUpdate()
    asm("_ZN12CPlaneTrails6UpdateEv");
__attribute__((weak)) void stub_planeTrailsUpdate() { seq('T'); }

__attribute__((weak)) void stub_planeTrailsRender()
    asm("_ZN12CPlaneTrails6RenderEv");
__attribute__((weak)) void stub_planeTrailsRender() { seq('R'); }

__attribute__((weak)) void stub_escalatorUpdate(void* self)
    asm("_ZN10CEscalator6UpdateEv");
__attribute__((weak)) void stub_escalatorUpdate(void* self) {
    seq('U');
    g_escalatorUpdateIdx[g_escalatorUpdateCount++] = static_cast<int>(
        static_cast<CEscalator*>(self) - CEscalators::aArray);
}

__attribute__((weak)) void stub_worldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void stub_worldRemove(void* entity) {
    FakeStep* step = static_cast<FakeStep*>(entity);
    g_removeIds[g_removeCount] = step->id;
    g_removeDeletingFlag[g_removeCount] = deletingEscalator;
    g_removeCount++;
    if (g_removeMode == 1 && g_removeEscalator)
        g_removeEscalator->pSteps[g_removeSlot] = nullptr;
    if (g_removeMode == 2 && g_removeEscalator)
        g_removeEscalator->NumNormalStepsNeeded = 1;
}

// CMatrix dtor (reversed in Maths/Matrix.cpp): weak inert so
// the static aArray destruction links host-side.
__attribute__((weak)) void stub_matrixDtor(void*)
    asm("_ZN7CMatrixD1Ev");
__attribute__((weak)) void stub_matrixDtor(void*) {}
__attribute__((weak)) void stub_matrixDtor2(void*)
    asm("_ZN7CMatrixD2Ev");
__attribute__((weak)) void stub_matrixDtor2(void*) {}

// ---- helpers ----------------------------------------------------------
static void resetState() {
    g_seqLen = 0;
    g_seq[0] = '\0';
    g_escalatorUpdateCount = 0;
    g_removeCount = 0;
    g_dtorCount = 0;
    g_removeMode = 0;
    g_removeEscalator = nullptr;
    deletingEscalator = false;
    for (auto& esc : CEscalators::aArray) {
        esc.bUsed = false;
        esc.bActive = false;
        esc.bGoingDown = false;
        esc.NumNormalStepsNeeded = 0;
        esc.NumBiggerStepsNeeded1 = 0;
        esc.NumBiggerStepsNeeded2 = 0;
        for (auto& step : esc.pSteps)
            step = nullptr;
    }
}

int main() {
    // Init: zeroes aTimeWhenAdded only, order P then E.
    resetState();
    for (auto& trail : CPlaneTrails::aArray) {
        for (auto& p : trail.aPoints)
            p = CVector(1.0f, 2.0f, 3.0f);
        for (auto& t : trail.aTimeWhenAdded)
            t = 0xDEADBEEF;
    }
    CMovingThings::Init();
    CHECK(std::strcmp(g_seq, "PE") == 0);
    for (auto& trail : CPlaneTrails::aArray) {
        for (auto& t : trail.aTimeWhenAdded)
            CHECK(t == 0);
        for (auto& p : trail.aPoints) // stale (quirk)
            CHECK(p.x == 1.0f && p.y == 2.0f && p.z == 3.0f);
    }

    // Update: plane trails first, escalators gated on bUsed
    // (bActive alone does not update).
    resetState();
    CEscalators::aArray[0].bUsed = true;
    CEscalators::aArray[2].bActive = true; // not used: skipped
    CEscalators::aArray[5].bUsed = true;
    CEscalators::aArray[31].bUsed = true;
    CMovingThings::Update();
    CHECK(std::strcmp(g_seq, "TUUU") == 0);
    CHECK(g_escalatorUpdateCount == 3);
    CHECK(g_escalatorUpdateIdx[0] == 0);
    CHECK(g_escalatorUpdateIdx[1] == 5);
    CHECK(g_escalatorUpdateIdx[2] == 31);

    // Render_BeforeClouds delegates, Render does nothing.
    resetState();
    CMovingThings::Render_BeforeClouds();
    CHECK(std::strcmp(g_seq, "R") == 0);
    CMovingThings::Render();
    CHECK(std::strcmp(g_seq, "R") == 0);

    // Shutdown: active entry deletes count-bounded steps
    // (null slot skipped), inactive entry untouched, bUsed
    // cleared everywhere, bActive cleared where it was set.
    resetState();
    CEscalator& esc0 = CEscalators::aArray[0];
    esc0.bUsed = true;
    esc0.bActive = true;
    esc0.NumNormalStepsNeeded = 2;
    esc0.NumBiggerStepsNeeded1 = 1;
    esc0.NumBiggerStepsNeeded2 = 1; // bound 4
    esc0.pSteps[0] = fakeStep(0, 10);
    esc0.pSteps[1] = nullptr;
    esc0.pSteps[2] = fakeStep(2, 12);
    esc0.pSteps[3] = fakeStep(3, 13);
    esc0.pSteps[4] = fakeStep(4, 14); // past bound: kept
    CEscalator& esc1 = CEscalators::aArray[1];
    esc1.bUsed = true;
    esc1.bActive = false;
    esc1.NumNormalStepsNeeded = 1;
    esc1.pSteps[0] = fakeStep(5, 20); // kept
    CEscalator& esc2 = CEscalators::aArray[2];
    esc2.bUsed = true;
    esc2.bActive = true; // zero counts: just deactivated
    CEscalator& esc3 = CEscalators::aArray[3];
    esc3.bActive = true;
    esc3.NumNormalStepsNeeded = -2; // negative bound
    esc3.pSteps[0] = fakeStep(6, 30); // kept
    CMovingThings::Shutdown();
    CHECK(g_removeCount == 3);
    CHECK(g_removeIds[0] == 10 && g_removeIds[1] == 12 &&
          g_removeIds[2] == 13);
    CHECK(g_dtorCount == 3);
    CHECK(g_dtorIds[0] == 10 && g_dtorIds[1] == 12 &&
          g_dtorIds[2] == 13);
    for (int i = 0; i < 3; i++) {
        CHECK(g_removeDeletingFlag[i] == false);
        CHECK(g_dtorDeletingFlag[i] == true);
    }
    CHECK(deletingEscalator == false);
    CHECK(esc0.pSteps[0] == nullptr && esc0.pSteps[2] == nullptr &&
          esc0.pSteps[3] == nullptr);
    CHECK(esc0.pSteps[4] != nullptr);
    CHECK(esc1.pSteps[0] != nullptr);
    CHECK(esc3.pSteps[0] != nullptr);
    for (auto& esc : CEscalators::aArray) {
        CHECK(esc.bUsed == false);
        CHECK(esc.bActive == false);
    }

    // Shutdown reload quirk: CWorld::Remove nulling the slot
    // suppresses the destructor call (flag still toggled).
    resetState();
    CEscalator& escA = CEscalators::aArray[0];
    escA.bActive = true;
    escA.NumNormalStepsNeeded = 1;
    escA.pSteps[0] = fakeStep(0, 40);
    g_removeMode = 1;
    g_removeEscalator = &escA;
    g_removeSlot = 0;
    CMovingThings::Shutdown();
    CHECK(g_removeCount == 1 && g_removeIds[0] == 40);
    CHECK(g_dtorCount == 0);
    CHECK(escA.pSteps[0] == nullptr);
    CHECK(deletingEscalator == false);

    // Shutdown bound quirk: counts re-read after each delete,
    // so shrinking them mid-loop stops early.
    resetState();
    CEscalator& escB = CEscalators::aArray[0];
    escB.bActive = true;
    escB.NumNormalStepsNeeded = 3;
    escB.pSteps[0] = fakeStep(0, 50);
    escB.pSteps[1] = fakeStep(1, 51);
    escB.pSteps[2] = fakeStep(2, 52);
    g_removeMode = 2; // Remove sets NumNormalStepsNeeded = 1
    g_removeEscalator = &escB;
    CMovingThings::Shutdown();
    CHECK(g_removeCount == 1 && g_removeIds[0] == 50);
    CHECK(g_dtorCount == 1 && g_dtorIds[0] == 50);
    CHECK(escB.pSteps[1] != nullptr && escB.pSteps[2] != nullptr);
    CHECK(escB.bActive == false);

    if (failures == 0)
        std::printf("test_moving_things: all checks passed\n");
    return failures ? 1 : 0;
}
