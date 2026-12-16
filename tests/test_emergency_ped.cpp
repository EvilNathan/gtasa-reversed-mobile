// Host tests for CEmergencyPed (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak
// (declared weak before their out-of-line definitions) so real
// definitions win at integration. No libc/std::/global
// new/delete, CEmergencyPed vtable or typeinfo stubs; the CPed
// typeinfo is a plain weak data definition needed because
// EmergencyPed.cpp emits the CEmergencyPed typeinfo (same
// pattern as tests/test_cop_ped.cpp). vptr is never asserted.
#include "../source/game/Peds/EmergencyPed.h"

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

#define WEAK __attribute__((weak))

// ---- recording state ----
static int cntPedCtor, cntPedDtor, cntPedDelete, cntModel;
static int cntSpeechInit, cntPedProcess, cntWeaponUpdate;
static unsigned lastPedType, lastModel;
static void* lastSpeechSelf;
static void* lastSpeechEntity;
static void* weaponPtrs[4];
static void* weaponPeds[4];
// Side effects applied by the weapon-update stub on call N
// (1-based; 0 = never), to probe ProcessControl's re-reads.
static CEmergencyPed* hookPed = nullptr;
static int hookOnCall = 0;
static ePedState hookState = PED_NONE;
static int hookWeaponIndex = -100; // -100 = leave unchanged

static void resetCounts() {
    cntPedCtor = cntPedDtor = cntPedDelete = cntModel = 0;
    cntSpeechInit = cntPedProcess = cntWeaponUpdate = 0;
    lastPedType = lastModel = 0;
    lastSpeechSelf = lastSpeechEntity = nullptr;
    hookPed = nullptr;
    hookOnCall = 0;
    hookWeaponIndex = -100;
}

// ---- data stub ----
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64]
    __asm__("_ZTI4CPed");
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64] = {};

// ---- CPed base (reversed; weak stubs) ----
extern "C" WEAK void stub_CPedCtor(CPed*, unsigned)
    __asm__("_ZN4CPedC2Ej");
extern "C" WEAK void stub_CPedCtor(CPed* self, unsigned pedType) {
    cntPedCtor++;
    lastPedType = pedType;
    std::memset(self, 0, sizeof(CPed));
}
extern "C" WEAK void stub_CPedCtor1(CPed*, unsigned)
    __asm__("_ZN4CPedC1Ej");
extern "C" WEAK void stub_CPedCtor1(CPed* self, unsigned pedType) {
    stub_CPedCtor(self, pedType);
}
extern "C" WEAK void stub_CPedDtor(CPed*) __asm__("_ZN4CPedD2Ev");
extern "C" WEAK void stub_CPedDtor(CPed*) { cntPedDtor++; }
extern "C" WEAK void stub_CPedDelete(void*)
    __asm__("_ZN4CPeddlEPv");
extern "C" WEAK void stub_CPedDelete(void*) { cntPedDelete++; }
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned)
    __asm__("_ZN4CPed13SetModelIndexEj");
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned model) {
    cntModel++;
    lastModel = model;
}
extern "C" WEAK void stub_PedProcess(CPed*)
    __asm__("_ZN4CPed14ProcessControlEv");
extern "C" WEAK void stub_PedProcess(CPed*) { cntPedProcess++; }

// Remaining CPed/CPhysical/CEntity vtable slots: inert weak
// stubs, never called by these tests.
#define INERT(name, mangled) \
    extern "C" WEAK void* name() __asm__(mangled); \
    extern "C" WEAK void* name() { return nullptr; }
INERT(stub_SetMoveAnim, "_ZN4CPed11SetMoveAnimEv")
INERT(stub_SetupLighting, "_ZN4CPed13SetupLightingEv")
INERT(stub_DeleteRwObject, "_ZN4CPed14DeleteRwObjectEv")
INERT(stub_RemoveLighting, "_ZN4CPed14RemoveLightingEb")
INERT(stub_ProcessEntityCollision,
      "_ZN4CPed22ProcessEntityCollisionEP7CEntityP9CColPoint")
INERT(stub_SpecialPre,
      "_ZN4CPed30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_")
INERT(stub_SpecialCalc,
      "_ZN4CPed31SpecialEntityCalcCollisionStepsERbS0_")
INERT(stub_PedSave, "_ZN4CPed4SaveEv")
INERT(stub_PedLoad, "_ZN4CPed4LoadEv")
INERT(stub_PedRender, "_ZN4CPed6RenderEv")
INERT(stub_Teleport, "_ZN4CPed8TeleportE7CVectorh")
INERT(stub_PreRender, "_ZN4CPed9PreRenderEv")
INERT(stub_FlagDestroy, "_ZN4CPed30FlagToDestroyWhenNextProcessedEv")
INERT(stub_SetIsStatic, "_ZN7CEntity11SetIsStaticEb")
INERT(stub_CreateRwObject, "_ZN7CEntity14CreateRwObjectEv")
INERT(stub_SetModelIndexNoCreate,
      "_ZN7CEntity21SetModelIndexNoCreateEj")
INERT(stub_EntityAdd, "_ZN7CEntity3AddERK5CRect")
INERT(stub_PhysProcessShift, "_ZN9CPhysical12ProcessShiftEv")
INERT(stub_TestCollision, "_ZN9CPhysical13TestCollisionEb")
INERT(stub_ProcessCollision, "_ZN9CPhysical16ProcessCollisionEv")
INERT(stub_PhysAdd, "_ZN9CPhysical3AddEv")
INERT(stub_PhysRemove, "_ZN9CPhysical6RemoveEv")
INERT(stub_GetBoundRect, "_ZNK9CPhysical12GetBoundRectEv")
#undef INERT

// ---- other reversed externals (weak stubs) ----
extern "C" WEAK void stub_SpeechInit(void*, void*)
    __asm__("_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity");
extern "C" WEAK void stub_SpeechInit(void* self, void* entity) {
    cntSpeechInit++;
    lastSpeechSelf = self;
    lastSpeechEntity = entity;
}
extern "C" WEAK void stub_WeaponUpdate(void*, void*)
    __asm__("_ZN7CWeapon6UpdateEP4CPed");
extern "C" WEAK void stub_WeaponUpdate(void* weapon, void* ped) {
    if (cntWeaponUpdate < 4) {
        weaponPtrs[cntWeaponUpdate] = weapon;
        weaponPeds[cntWeaponUpdate] = ped;
    }
    cntWeaponUpdate++;
    if (hookPed && cntWeaponUpdate == hookOnCall) {
        hookPed->m_nPedState = hookState;
        if (hookWeaponIndex != -100)
            hookPed->m_nCurrentWeapon =
                static_cast<int8>(hookWeaponIndex);
    }
}

// Raw storage so the CPed ctor stub controls initialisation.
struct FakeEmergencyPed {
    alignas(16) unsigned char buf[sizeof(CEmergencyPed)];
    CEmergencyPed* ped;
    FakeEmergencyPed(uint32 pedType, uint32 model) {
        ped = ::new (buf) CEmergencyPed(pedType, model);
    }
    ~FakeEmergencyPed() { ped->~CEmergencyPed(); }
};

int main() {
    // ---- ctor: CPed(type), SetModelIndex(model), speech init
    resetCounts();
    {
        FakeEmergencyPed f(7, 274);
        CHECK(cntPedCtor == 1);
        CHECK(lastPedType == 7);
        CHECK(cntModel == 1);
        CHECK(lastModel == 274);
        CHECK(cntSpeechInit == 1);
        CHECK(lastSpeechSelf ==
              static_cast<void*>(&f.ped->m_PedSpeechAudioEntity));
        CHECK(lastSpeechEntity == static_cast<void*>(f.ped));
        CHECK(sizeof(CEmergencyPed) == 0x988);
    }
    // Implicit dtor forwards to CPed's, no operator delete.
    CHECK(cntPedDtor == 1);
    CHECK(cntPedDelete == 0);

    // ---- ProcessControl ----
    resetCounts();
    {
        FakeEmergencyPed f(7, 274);
        CEmergencyPed* p = f.ped;
        p->m_nCurrentWeapon = 2;

        // Normal state: weapon updated twice, null ped arg,
        // CPed::ProcessControl first (counted once).
        resetCounts();
        p->m_nPedState = PED_IDLE;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 2);
        CHECK(weaponPtrs[0] ==
              static_cast<void*>(&p->m_WeaponSlots[2]));
        CHECK(weaponPtrs[1] == weaponPtrs[0]);
        CHECK(weaponPeds[0] == nullptr);
        CHECK(weaponPeds[1] == nullptr);

        // PED_DEAD: no weapon update at all.
        resetCounts();
        p->m_nPedState = PED_DEAD;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);

        // PED_DIE: exactly one update.
        resetCounts();
        p->m_nPedState = PED_DIE;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);

        // bWasPostponed: base still runs, weapon skipped even
        // in a normal state.
        resetCounts();
        p->m_nPedState = PED_IDLE;
        p->m_nFlags.bWasPostponed = 1;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);
        p->m_nFlags.bWasPostponed = 0;

        // State becomes PED_DIE during first update: second
        // update suppressed (state is re-read).
        resetCounts();
        p->m_nPedState = PED_IDLE;
        hookPed = p;
        hookOnCall = 1;
        hookState = PED_DIE;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);

        // State becomes PED_DEAD during first update: second
        // update still happens (check is != PED_DIE only).
        resetCounts();
        p->m_nPedState = PED_IDLE;
        hookPed = p;
        hookOnCall = 1;
        hookState = PED_DEAD;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 2);

        // Weapon index changed during first update: second
        // update uses the recomputed slot.
        resetCounts();
        p->m_nPedState = PED_IDLE;
        p->m_nCurrentWeapon = 1;
        hookPed = p;
        hookOnCall = 1;
        hookState = PED_IDLE;
        hookWeaponIndex = 3;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 2);
        CHECK(weaponPtrs[0] ==
              static_cast<void*>(&p->m_WeaponSlots[1]));
        CHECK(weaponPtrs[1] ==
              static_cast<void*>(&p->m_WeaponSlots[3]));
        p->m_nCurrentWeapon = 2;
    }

    // ---- InRange ----
    resetCounts();
    {
        FakeEmergencyPed f(7, 274);
        CEmergencyPed* p = f.ped;

        // No vehicle: always in range, ped never dereferenced.
        p->m_pMyVehicle = nullptr;
        CHECK(p->InRange(nullptr));

        // Fake vehicle: CEntity-sized raw storage; position in
        // the simple transform, no matrix.
        alignas(16) unsigned char vehBuf[sizeof(CEntity)];
        std::memset(vehBuf, 0, sizeof(vehBuf));
        CEntity* veh = reinterpret_cast<CEntity*>(vehBuf);
        veh->m_transform.m_translate = CVector(0.0f, 0.0f, 0.0f);
        veh->m_pMat = nullptr;
        p->m_pMyVehicle =
            reinterpret_cast<CVehicle*>(vehBuf);

        // Other ped at distance exactly 30: in range
        // (inclusive bound).
        alignas(16) unsigned char otherBuf[sizeof(CPed)];
        std::memset(otherBuf, 0, sizeof(otherBuf));
        CPed* other = reinterpret_cast<CPed*>(otherBuf);
        other->m_transform.m_translate =
            CVector(30.0f, 0.0f, 0.0f);
        other->m_pMat = nullptr;
        CHECK(p->InRange(other));

        // Just past 30 (3D): out of range.
        other->m_transform.m_translate =
            CVector(18.0f, 24.0f, 0.1f); // ~30.00017
        CHECK(!p->InRange(other));

        // 18-24-0 triangle is exactly 30: in range.
        other->m_transform.m_translate =
            CVector(18.0f, 24.0f, 0.0f);
        CHECK(p->InRange(other));

        // Matrix translation wins over simple transform for
        // the vehicle; simple transform for the ped.
        alignas(16) unsigned char matBuf[sizeof(CMatrix)];
        std::memset(matBuf, 0, sizeof(matBuf));
        CMatrix* mat = reinterpret_cast<CMatrix*>(matBuf);
        mat->tx = 100.0f;
        mat->ty = 0.0f;
        mat->tz = 0.0f;
        veh->m_pMat = mat;
        other->m_transform.m_translate =
            CVector(0.0f, 0.0f, 0.0f);
        CHECK(!p->InRange(other)); // 100 away via matrix
        other->m_transform.m_translate =
            CVector(85.0f, 0.0f, 0.0f);
        CHECK(p->InRange(other)); // 15 away via matrix
        veh->m_pMat = nullptr;

        // NaN distance counts as in range (fcmp/b.le quirk).
        other->m_transform.m_translate = CVector(
            std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f);
        CHECK(p->InRange(other));
    }

    if (failures == 0)
        std::printf("test_emergency_ped: all checks passed\n");
    return failures ? 1 : 0;
}
