// Host tests for Ropes.cpp (CRopes, 11 ledger symbols).
// CRope::Update/Render/CreateHookObjectForRope are not yet
// reversed (separate ledger class, no weak stub in
// collision_stubs.cpp), so their recording stubs here are
// strong; when CRope lands they must become weak. Externals
// that are already reversed (CWorld::Remove,
// CEntity::RegisterReference, CTimer::m_snTimeInMilliseconds,
// CModelInfo::ms_modelInfoPtrs) get weak stubs so the real
// definitions win when linked against the whole library.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Ropes.h"

#define WEAK __attribute__((weak))

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// --- Recording stubs for the not-yet-reversed CRope methods ---
static CRope* updateCalls[16];
static int updateCount = 0;
static CRope* renderCalls[16];
static int renderCount = 0;
static CRope* hookCalls[16];
static int hookCount = 0;

void CRope::Update() {
    if (updateCount < 16)
        updateCalls[updateCount] = this;
    ++updateCount;
}
void CRope::Render() {
    if (renderCount < 16)
        renderCalls[renderCount] = this;
    ++renderCount;
}
void CRope::CreateHookObjectForRope() {
    if (hookCount < 16)
        hookCalls[hookCount] = this;
    ++hookCount;
}

// --- Weak stubs for already-reversed externals ---
static void* worldRemoveArg = nullptr;
static int worldRemoveCount = 0;
WEAK void stub_WorldRemove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK void stub_WorldRemove(void* entity) {
    worldRemoveArg = entity;
    ++worldRemoveCount;
}

static void* registerRefThis = nullptr;
static void* registerRefArg = nullptr;
static int registerRefCount = 0;
WEAK void stub_RegisterReference(void* self, void* ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_RegisterReference(void* self, void* ref) {
    registerRefThis = self;
    registerRefArg = ref;
    ++registerRefCount;
}

alignas(16) WEAK char stub_timer[16]
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");

alignas(16) WEAK char stub_modelInfoPtrs[20000 * 8]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// --- Fake entity/physical/hook storage (raw offsets) ---
alignas(16) static char fakePhysical[0x400];
alignas(16) static char fakeHook[0x400];
alignas(16) static char fakeEntity[0x100];
alignas(16) static char fakeModelInfo[0x100];
alignas(16) static char fakeColModel[0x100];

static int hookDeleteCount = 0;
static void* hookDeleteThis = nullptr;
static int hookRemoveCount = 0;
static void fakeHookDtor(void* self) {
    hookDeleteThis = self;
    ++hookDeleteCount;
}
static void fakeHookRemove(void*) { ++hookRemoveCount; }
static void fakeNoop(void*) {}
// Vtable slots: 0 ~D1, 1 ~D0 (deleting), 4 Remove.
static void* fakeHookVtable[8] = {
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeHookDtor),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeHookRemove),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
    reinterpret_cast<void*>(&fakeNoop),
};

static void Reset() {
    std::memset(CRopes::aRopes, 0, sizeof(CRopes::aRopes));
    CRopes::PlayerControlsCrane = 0;
    updateCount = renderCount = hookCount = 0;
    worldRemoveCount = 0;
    worldRemoveArg = nullptr;
    registerRefCount = 0;
    registerRefThis = registerRefArg = nullptr;
    hookDeleteCount = hookRemoveCount = 0;
    hookDeleteThis = nullptr;
    std::memset(fakePhysical, 0, sizeof(fakePhysical));
    std::memset(fakeHook, 0, sizeof(fakeHook));
    std::memset(fakeEntity, 0, sizeof(fakeEntity));
    timerMs = 100000;
}

int main() {
    // CreateRopeForSwatPed first: the static counter starts
    // at 0 in a fresh process, so IDs are 100, 101, ...
    Reset();
    int32 swatId = CRopes::CreateRopeForSwatPed(
        CVector(1.0f, 2.0f, 3.0f));
    CHECK(swatId == 100);
    CHECK(CRopes::FindRope(100) == 0);
    CHECK(CRopes::aRopes[0].RopeType == 8);
    CHECK(CRopes::aRopes[0].FixedAtNode == 0);
    CHECK(CRopes::aRopes[0].TimeToBeKeptAliveTill == 104000);
    CHECK_NEAR(CRopes::aRopes[0].m_RopeLength, 68.0f);
    CHECK(hookCount == 1);
    CHECK(CRopes::CreateRopeForSwatPed(CVector(0, 0, 0)) == 101);
    // Full table: RegisterRope fails with 0, but the quirk
    // still returns the would-be ID and advances the counter.
    for (int i = 2; i < 8; ++i) {
        CRopes::aRopes[i].RopeType = 1;
        CRopes::aRopes[i].ID = 9000 + i;
    }
    CHECK(CRopes::CreateRopeForSwatPed(CVector(0, 0, 0)) == 102);
    CHECK(CRopes::FindRope(102) == -1);
    CRopes::aRopes[7].RopeType = 0;
    CHECK(CRopes::CreateRopeForSwatPed(CVector(0, 0, 0)) == 103);

    // Init zeroes RopeType + PlayerControlsCrane only.
    Reset();
    CRopes::aRopes[3].RopeType = 5;
    CRopes::aRopes[3].ID = 4242;
    CRopes::PlayerControlsCrane = 7;
    CRopes::Init();
    CHECK(CRopes::aRopes[3].RopeType == 0);
    CHECK(CRopes::aRopes[3].ID == 4242);
    CHECK(CRopes::PlayerControlsCrane == 0);

    // Update/Render visit active slots in order.
    Reset();
    CRopes::aRopes[1].RopeType = 1;
    CRopes::aRopes[4].RopeType = 8;
    CRopes::aRopes[7].RopeType = 3;
    CRopes::Update();
    CHECK(updateCount == 3);
    CHECK(updateCalls[0] == &CRopes::aRopes[1]);
    CHECK(updateCalls[1] == &CRopes::aRopes[4]);
    CHECK(updateCalls[2] == &CRopes::aRopes[7]);
    CRopes::Render();
    CHECK(renderCount == 3);
    CHECK(renderCalls[2] == &CRopes::aRopes[7]);

    // RegisterRope new slot, type 8: zigzag layout.
    Reset();
    CRopes::aRopes[0].bWeightInRope = 1;
    int32 result = CRopes::RegisterRope(
        555, 8, CVector(10.0f, 20.0f, 30.0f), true, 2, true,
        nullptr, 5000);
    CHECK(result == 1);
    CRope& rope = CRopes::aRopes[0];
    CHECK(rope.ID == 555);
    CHECK(rope.RopeType == 8);
    CHECK(rope.FixedAtNode == 2);
    CHECK(rope.bUpdatedThisFrame == 1);
    CHECK(rope.bWeightInRope == 0);
    CHECK(rope.bSitOnGround == 1);
    CHECK_NEAR(rope.GroundHeight, 0.0f);
    CHECK_NEAR(rope.m_RopeLength, 68.0f);
    CHECK_NEAR(rope.m_SegmentLength, 68.0f / 31.0f);
    CHECK_NEAR(rope.m_fWinchHeight, 0.5f);
    CHECK(rope.TimeToBeKeptAliveTill == 105000);
    CHECK(rope.pConnectedTo == nullptr);
    CHECK(rope.m_pWinchHookObject == nullptr);
    CHECK(rope.m_pWinchCarriedObject == nullptr);
    const float seg8 = 68.0f / 31.0f;
    CHECK_NEAR(rope.aCoors[0].x, 10.0f);
    CHECK_NEAR(rope.aCoors[1].x, 10.0f + seg8);
    CHECK_NEAR(rope.aCoors[2].x, 10.0f);
    CHECK_NEAR(rope.aCoors[3].x, 10.0f + seg8);
    CHECK_NEAR(rope.aCoors[31].x, 10.0f + seg8);
    CHECK_NEAR(rope.aCoors[31].y, 20.0f);
    CHECK_NEAR(rope.aCoors[31].z, 30.0f);
    CHECK_NEAR(rope.aSpeeds[31].x, 0.0f);
    CHECK(hookCount == 1 && hookCalls[0] == &rope);
    CHECK(registerRefCount == 0);

    // Type 4: hangs straight down, node speeds untouched.
    Reset();
    CRopes::aRopes[0].aSpeeds[5] = CVector(9.0f, 9.0f, 9.0f);
    CHECK(CRopes::RegisterRope(556, 4, CVector(1, 2, 100), false,
                                0, false, nullptr, 5000) == 1);
    CHECK_NEAR(rope.m_RopeLength, 50.0f);
    CHECK_NEAR(rope.m_SegmentLength, 50.0f / 31.0f);
    CHECK(rope.TimeToBeKeptAliveTill == 0);
    CHECK_NEAR(rope.aCoors[1].z, 100.0f - 50.0f / 31.0f);
    CHECK_NEAR(rope.aCoors[31].z, 50.0f);
    CHECK_NEAR(rope.aCoors[31].x, 1.0f);
    CHECK_NEAR(rope.aSpeeds[5].x, 9.0f);

    // Types 3/5/1 lengths and layouts; type truncates to uint8.
    Reset();
    CHECK(CRopes::RegisterRope(1, 3, CVector(0, 0, 0), false, 0,
                                false, nullptr, 0) == 1);
    CHECK_NEAR(CRopes::aRopes[0].m_RopeLength, 10.0f);
    CHECK_NEAR(CRopes::aRopes[0].aCoors[1].x, 10.0f / 31.0f);
    CHECK(CRopes::RegisterRope(2, 5, CVector(0, 0, 68), false, 0,
                                false, nullptr, 0) == 1);
    CHECK_NEAR(CRopes::aRopes[1].m_RopeLength, 68.0f);
    CHECK_NEAR(CRopes::aRopes[1].aCoors[31].z, 0.0f);
    CHECK(CRopes::RegisterRope(3, 1, CVector(0, 0, 0), false, 0,
                                false, nullptr, 0) == 1);
    CHECK_NEAR(CRopes::aRopes[2].m_RopeLength, 20.0f);
    CHECK(CRopes::RegisterRope(4, 0x108, CVector(0, 0, 0), false,
                                0, false, nullptr, 0) == 1);
    CHECK(CRopes::aRopes[3].RopeType == 8);
    // Type 0 registers but is immediately inactive.
    CHECK(CRopes::RegisterRope(5, 0, CVector(0, 0, 0), false, 0,
                                false, nullptr, 0) == 1);
    CHECK(CRopes::FindRope(5) == -1);

    // Existing ID: only nodes 0..FixedAtNode reset.
    Reset();
    CHECK(CRopes::RegisterRope(777, 4, CVector(0, 0, 50), true, 0,
                                false, nullptr, 1000) == 1);
    rope.aCoors[3] = CVector(7.0f, 8.0f, 9.0f);
    hookCount = 0;
    CHECK(CRopes::RegisterRope(777, 8, CVector(5, 6, 7), false, 2,
                                true, nullptr, 0) == 1);
    CHECK(rope.RopeType == 4);
    CHECK_NEAR(rope.m_RopeLength, 50.0f);
    CHECK(rope.TimeToBeKeptAliveTill == 101000);
    CHECK(rope.FixedAtNode == 2);
    for (int i = 0; i <= 2; ++i) {
        CHECK_NEAR(rope.aCoors[i].x, 5.0f);
        CHECK_NEAR(rope.aCoors[i].z, 7.0f);
        CHECK_NEAR(rope.aSpeeds[i].x, 0.0f);
    }
    CHECK_NEAR(rope.aCoors[3].x, 7.0f);
    CHECK(hookCount == 1);

    // Full table: new ID fails, existing ID still resets.
    for (int i = 1; i < 8; ++i) {
        CRopes::aRopes[i].RopeType = 1;
        CRopes::aRopes[i].ID = 1000 + i;
    }
    hookCount = 0;
    CHECK(CRopes::RegisterRope(31337, 8, CVector(0, 0, 0), false,
                                0, false, nullptr, 0) == 0);
    CHECK(hookCount == 0);
    CHECK(CRopes::RegisterRope(1003, 8, CVector(0, 0, 0), false,
                                0, false, nullptr, 0) == 1);

    // Connected vehicle: winch height 0.9 + RegisterReference.
    Reset();
    fakePhysical[0x5A] = 2; // entity type vehicle
    CPhysical* physical =
        reinterpret_cast<CPhysical*>(fakePhysical);
    CHECK(CRopes::RegisterRope(888, 8, CVector(0, 0, 0), false, 0,
                                false, physical, 0) == 1);
    CHECK_NEAR(rope.m_fWinchHeight, 0.9f);
    CHECK(rope.pConnectedTo == physical);
    CHECK(registerRefCount == 1);
    CHECK(registerRefThis == fakePhysical);
    CHECK(registerRefArg == &rope.pConnectedTo);
    Reset();
    fakePhysical[0x5A] = 4; // entity type object
    CHECK(CRopes::RegisterRope(889, 8, CVector(0, 0, 0), false, 0,
                                false, physical, 0) == 1);
    CHECK_NEAR(rope.m_fWinchHeight, 0.5f);

    // FindRope / SetSpeedOfTopNode / FindCoorsAlongRope and
    // the uint32-id zero-extension quirk.
    Reset();
    const u_native bigId = (static_cast<u_native>(1) << 32) | 42;
    CRopes::aRopes[2].RopeType = 8;
    CRopes::aRopes[2].ID = bigId;
    CHECK(CRopes::FindRope(bigId) == 2);
    CHECK(CRopes::FindRope(42) == -1);
    CRopes::SetSpeedOfTopNode(42, CVector(1, 2, 3));
    CHECK_NEAR(CRopes::aRopes[2].aSpeeds[0].x, 0.0f);
    CVector outCoors(9, 9, 9), outSpeed(9, 9, 9);
    CHECK(!CRopes::FindCoorsAlongRope(42, 0.5f, &outCoors,
                                      &outSpeed));
    CHECK_NEAR(outCoors.x, 9.0f);

    CRopes::aRopes[2].ID = 42;
    CRopes::SetSpeedOfTopNode(42, CVector(1, 2, 3));
    CHECK_NEAR(CRopes::aRopes[2].aSpeeds[0].y, 2.0f);
    for (int i = 0; i < 32; ++i) {
        CRopes::aRopes[2].aCoors[i] =
            CVector(static_cast<float>(i), 0.0f, 100.0f - i);
        CRopes::aRopes[2].aSpeeds[i] =
            CVector(static_cast<float>(i * 10), 0.0f, 0.0f);
    }
    CHECK(CRopes::FindCoorsAlongRope(42, 0.0f, &outCoors,
                                     &outSpeed));
    CHECK_NEAR(outCoors.x, 0.0f);
    CHECK_NEAR(outSpeed.x, 10.0f); // aSpeeds[1], not [0]
    CHECK(CRopes::FindCoorsAlongRope(42, 0.5f, &outCoors,
                                     &outSpeed));
    CHECK_NEAR(outCoors.x, 15.5f);
    CHECK_NEAR(outSpeed.x, 160.0f);
    CHECK(CRopes::FindCoorsAlongRope(42, 5.0f, &outCoors, nullptr));
    CHECK_NEAR(outCoors.x, 30.969f); // clamped to 0.999 * 31
    CHECK(CRopes::FindCoorsAlongRope(42, -1.0f, &outCoors, nullptr));
    CHECK_NEAR(outCoors.x, 0.0f);
    CHECK(CRopes::FindCoorsAlongRope(42, NAN, &outCoors, nullptr));
    CHECK_NEAR(outCoors.x, 0.0f);

    // IsCarriedByRope: null, active match, inactive ignored.
    Reset();
    CHECK(!CRopes::IsCarriedByRope(nullptr));
    CRopes::aRopes[0].m_pWinchCarriedObject = physical;
    CHECK(!CRopes::IsCarriedByRope(physical));
    CRopes::aRopes[0].RopeType = 8;
    CHECK(CRopes::IsCarriedByRope(physical));

    // FindPickUpHeight: col model bounding box max z.
    Reset();
    std::memset(fakeModelInfo, 0, sizeof(fakeModelInfo));
    std::memset(fakeColModel, 0, sizeof(fakeColModel));
    *reinterpret_cast<void**>(fakeModelInfo + 0x30) = fakeColModel;
    *reinterpret_cast<float*>(fakeColModel + 0x14) = 3.25f;
    modelInfoPtrs[123] = fakeModelInfo;
    *reinterpret_cast<int16*>(fakeEntity + 0x32) = 123;
    CHECK_NEAR(CRopes::FindPickUpHeight(
                   reinterpret_cast<CEntity*>(fakeEntity)),
               3.25f);

    // Shutdown: carried+hook, inactive-with-hook, hook only.
    Reset();
    *reinterpret_cast<void**>(fakeHook) = fakeHookVtable;
    uint32& carriedFlags =
        *reinterpret_cast<uint32*>(fakePhysical + 0x64);
    carriedFlags = 0xFFFFFFFFu;
    CRopes::aRopes[0].RopeType = 8;
    CRopes::aRopes[0].m_pWinchCarriedObject = physical;
    CRopes::aRopes[0].m_pWinchHookObject =
        reinterpret_cast<CObject*>(fakeHook);
    CRopes::aRopes[1].RopeType = 0; // inactive: hook untouched
    CRopes::aRopes[1].m_pWinchHookObject =
        reinterpret_cast<CObject*>(fakeHook);
    CRopes::aRopes[2].RopeType = 4; // hook only
    CRopes::aRopes[2].m_pWinchHookObject =
        reinterpret_cast<CObject*>(fakeHook);
    CRopes::aRopes[2].m_WinchDisabled = 17;
    CRopes::aRopes[3].RopeType = 1; // neither
    CRopes::Shutdown();
    CHECK(CRopes::aRopes[0].RopeType == 0);
    CHECK(carriedFlags == (0xFFFFFFFFu & ~0x82000000u));
    CHECK((*reinterpret_cast<uint64*>(fakeHook + 0x28)) & 1u);
    CHECK(CRopes::aRopes[0].m_pWinchCarriedObject == nullptr);
    CHECK(CRopes::aRopes[0].m_WinchDisabled == 60);
    CHECK(CRopes::aRopes[0].m_pWinchHookObject == nullptr);
    CHECK(CRopes::aRopes[1].m_pWinchHookObject ==
          reinterpret_cast<CObject*>(fakeHook));
    CHECK(CRopes::aRopes[2].RopeType == 0);
    CHECK(CRopes::aRopes[2].m_pWinchHookObject == nullptr);
    CHECK(CRopes::aRopes[2].m_WinchDisabled == 17);
    CHECK(CRopes::aRopes[3].RopeType == 0);
    CHECK(hookDeleteCount == 2);
    CHECK(hookDeleteThis == fakeHook);
    // Either the weak CWorld::Remove stub or (when linked
    // against the real CWorld) the hook's virtual Remove ran.
    CHECK(worldRemoveCount + hookRemoveCount == 2);

    if (failures == 0)
        std::printf("test_ropes: all checks passed\n");
    return failures ? 1 : 0;
}
