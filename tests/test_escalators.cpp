// Host tests for CEscalators (reversed, not device-verified).
// Externals are stubbed here only, weak and out-of-line up
// front so a future strong definition wins: CEscalator::
// {Update,SwitchOff,AddThisOne} are not yet reversed,
// CWorld::Remove and CMatrix::~CMatrix are reversed in
// their own TUs.

#include "../source/game/Buildings/Escalators.h"

#include <cstddef>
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
static int g_updateIdx[32];
static int g_updateCount;
static int g_switchOffIdx[32];
static int g_switchOffCount;
static bool g_switchOffSetsUsed; // Init second-pass quirk probe
static int g_addThisOneIdx;
static int g_addThisOneCount;
static const CVector* g_addPoints[4];
static bool g_addGoingDown;
static void* g_addOwner;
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

// ---- weak function stubs (out-of-line, up front) ----------------------
__attribute__((weak)) void stub_escalatorUpdate(void* self)
    asm("_ZN10CEscalator6UpdateEv");
__attribute__((weak)) void stub_escalatorUpdate(void* self) {
    g_updateIdx[g_updateCount++] = static_cast<int>(
        static_cast<CEscalator*>(self) - CEscalators::aArray);
}

__attribute__((weak)) void stub_escalatorSwitchOff(void* self)
    asm("_ZN10CEscalator9SwitchOffEv");
__attribute__((weak)) void stub_escalatorSwitchOff(void* self) {
    CEscalator* esc = static_cast<CEscalator*>(self);
    g_switchOffIdx[g_switchOffCount++] =
        static_cast<int>(esc - CEscalators::aArray);
    if (g_switchOffSetsUsed && esc == &CEscalators::aArray[5])
        esc->bUsed = true;
}

__attribute__((weak)) void stub_escalatorAddThisOne(
    void* self, const CVector* p1, const CVector* p2,
    const CVector* p3, const CVector* p4, bool goingDown,
    void* owner)
    asm("_ZN10CEscalator10AddThisOneERK7CVectorS2_S2_S2_bP7CEntity");
__attribute__((weak)) void stub_escalatorAddThisOne(
    void* self, const CVector* p1, const CVector* p2,
    const CVector* p3, const CVector* p4, bool goingDown,
    void* owner) {
    g_addThisOneIdx = static_cast<int>(
        static_cast<CEscalator*>(self) - CEscalators::aArray);
    g_addThisOneCount++;
    g_addPoints[0] = p1;
    g_addPoints[1] = p2;
    g_addPoints[2] = p3;
    g_addPoints[3] = p4;
    g_addGoingDown = goingDown;
    g_addOwner = owner;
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
    g_updateCount = 0;
    g_switchOffCount = 0;
    g_switchOffSetsUsed = false;
    g_addThisOneIdx = -1;
    g_addThisOneCount = 0;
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
    // Layout (compile-time VALIDATE_* in MovingThings.h;
    // re-checked here at runtime).
    CHECK(sizeof(CEscalators) == 0x1);
    CHECK(sizeof(CEscalator) == 0x208);
    CHECK(offsetof(CEscalator, bUsed) == 0x80);
    CHECK(offsetof(CEscalator, bActive) == 0x81);
    CHECK(offsetof(CEscalator, pSteps) == 0xB8);

    // Update: gated on bUsed only (bActive alone skipped),
    // in index order including the last entry.
    resetState();
    CEscalators::aArray[0].bUsed = true;
    CEscalators::aArray[2].bActive = true; // not used: skipped
    CEscalators::aArray[5].bUsed = true;
    CEscalators::aArray[31].bUsed = true;
    CEscalators::Update();
    CHECK(g_updateCount == 3);
    CHECK(g_updateIdx[0] == 0 && g_updateIdx[1] == 5 &&
          g_updateIdx[2] == 31);

    // AddOne: first unused entry, arguments forwarded as-is.
    resetState();
    CEscalators::aArray[0].bUsed = true;
    CVector p1(1, 2, 3), p2(4, 5, 6), p3(7, 8, 9), p4(10, 11, 12);
    CEntity* owner = reinterpret_cast<CEntity*>(&g_steps[0]);
    CEscalators::AddOne(p1, p2, p3, p4, true, owner);
    CHECK(g_addThisOneCount == 1);
    CHECK(g_addThisOneIdx == 1);
    CHECK(g_addPoints[0] == &p1 && g_addPoints[1] == &p2 &&
          g_addPoints[2] == &p3 && g_addPoints[3] == &p4);
    CHECK(g_addGoingDown == true);
    CHECK(g_addOwner == owner);

    // AddOne: only the last entry free still finds it;
    // all 32 used is a silent no-op.
    resetState();
    for (auto& esc : CEscalators::aArray)
        esc.bUsed = true;
    CEscalators::aArray[31].bUsed = false;
    CEscalators::AddOne(p1, p2, p3, p4, false, nullptr);
    CHECK(g_addThisOneCount == 1 && g_addThisOneIdx == 31);
    CHECK(g_addGoingDown == false && g_addOwner == nullptr);
    CEscalators::aArray[31].bUsed = true;
    CEscalators::AddOne(p1, p2, p3, p4, false, nullptr);
    CHECK(g_addThisOneCount == 1); // unchanged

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
    CEscalators::Shutdown();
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
    CHECK(g_switchOffCount == 0); // Shutdown never SwitchOffs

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
    CEscalators::Shutdown();
    CHECK(g_removeCount == 1 && g_removeIds[0] == 40);
    CHECK(g_dtorCount == 0);
    CHECK(escA.pSteps[0] == nullptr);
    CHECK(deletingEscalator == false);

    // Shutdown bound quirk: counts re-read after each delete,
    // so shrinking them mid-loop stops early; a null slot
    // does not re-read (stale bound keeps the loop going).
    resetState();
    CEscalator& escB = CEscalators::aArray[0];
    escB.bActive = true;
    escB.NumNormalStepsNeeded = 3;
    escB.pSteps[0] = fakeStep(0, 50);
    escB.pSteps[1] = fakeStep(1, 51);
    escB.pSteps[2] = fakeStep(2, 52);
    g_removeMode = 2; // Remove sets NumNormalStepsNeeded = 1
    g_removeEscalator = &escB;
    CEscalators::Shutdown();
    CHECK(g_removeCount == 1 && g_removeIds[0] == 50);
    CHECK(escB.pSteps[1] != nullptr && escB.pSteps[2] != nullptr);
    CHECK(escB.bActive == false);

    // Init: Shutdown pass first (steps deleted, bUsed/bActive
    // cleared), then SwitchOff on all 32 in order; the
    // second pass does not clear bUsed again (quirk probe:
    // SwitchOff setting bUsed survives Init).
    resetState();
    CEscalator& escI = CEscalators::aArray[0];
    escI.bUsed = true;
    escI.bActive = true;
    escI.NumNormalStepsNeeded = 1;
    escI.pSteps[0] = fakeStep(0, 60);
    CEscalators::aArray[7].bUsed = true;
    g_switchOffSetsUsed = true;
    CEscalators::Init();
    CHECK(g_removeCount == 1 && g_removeIds[0] == 60);
    CHECK(g_dtorCount == 1 && g_dtorIds[0] == 60);
    CHECK(escI.pSteps[0] == nullptr);
    CHECK(g_switchOffCount == 32);
    for (int i = 0; i < 32; i++)
        CHECK(g_switchOffIdx[i] == i);
    for (auto& esc : CEscalators::aArray)
        CHECK(esc.bActive == false);
    CHECK(CEscalators::aArray[0].bUsed == false);
    CHECK(CEscalators::aArray[7].bUsed == false);
    CHECK(CEscalators::aArray[5].bUsed == true); // not re-cleared

    if (failures == 0)
        std::printf("test_escalators: all checks passed\n");
    return failures ? 1 : 0;
}
