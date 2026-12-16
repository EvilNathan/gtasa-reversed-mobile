// Host tests for CCivilianPed (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak
// (declared weak before their out-of-line definitions) so real
// definitions win at integration. No libc/std::/global
// new/delete, CCivilianPed vtable or typeinfo stubs; the CPed
// typeinfo is a plain weak data definition needed because
// CivilianPed.cpp emits the CCivilianPed typeinfo (same
// pattern as tests/test_emergency_ped.cpp). vptr is never
// asserted.
#include "../source/game/Peds/CivilianPed.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

#define WEAK __attribute__((weak))

// ---- recording state ----
// Call-order log: C=CPed ctor, M=SetModelIndex, S=speech init,
// P=CPed::ProcessControl, W=weapon update, D=CPed dtor,
// X=CPed::operator delete.
static char seq[64];
static int seqLen;
static void logCall(char c) {
    if (seqLen < 63) {
        seq[seqLen++] = c;
        seq[seqLen] = '\0';
    }
}
static int cntPedCtor, cntPedDtor, cntPedDelete, cntModel;
static int cntSpeechInit, cntPedProcess, cntWeaponUpdate;
static unsigned lastPedType, lastModel;
static void* lastSpeechSelf;
static void* lastSpeechEntity;
static void* lastWeaponPtr;
static void* lastWeaponPed;
// Side effects applied by the CPed::ProcessControl stub, to
// probe which fields ProcessControl reads before/after the
// base call. -1 / hookStateSet=false means leave unchanged.
static CCivilianPed* hookPed = nullptr;
static int hookCharCreatedBy = -1;
static int hookPostponed = -1;
static bool hookStateSet = false;
static ePedState hookState = PED_NONE;

static void resetCounts() {
    seqLen = 0;
    seq[0] = '\0';
    cntPedCtor = cntPedDtor = cntPedDelete = cntModel = 0;
    cntSpeechInit = cntPedProcess = cntWeaponUpdate = 0;
    lastPedType = lastModel = 0;
    lastSpeechSelf = lastSpeechEntity = nullptr;
    lastWeaponPtr = lastWeaponPed = nullptr;
    hookPed = nullptr;
    hookCharCreatedBy = hookPostponed = -1;
    hookStateSet = false;
}

// ---- data stub ----
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64]
    __asm__("_ZTI4CPed");
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64] = {};

// ---- CPed base (reversed; weak stubs) ----
extern "C" WEAK void stub_CPedCtor(CPed*, unsigned)
    __asm__("_ZN4CPedC2Ej");
extern "C" WEAK void stub_CPedCtor(CPed* self, unsigned pedType) {
    logCall('C');
    cntPedCtor++;
    lastPedType = pedType;
    std::memset(self, 0, sizeof(CPed));
}
extern "C" WEAK void stub_CPedDtor(CPed*) __asm__("_ZN4CPedD2Ev");
extern "C" WEAK void stub_CPedDtor(CPed*) {
    logCall('D');
    cntPedDtor++;
}
extern "C" WEAK void stub_CPedDelete(void*)
    __asm__("_ZN4CPeddlEPv");
extern "C" WEAK void stub_CPedDelete(void*) {
    logCall('X');
    cntPedDelete++;
}
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned)
    __asm__("_ZN4CPed13SetModelIndexEj");
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned model) {
    logCall('M');
    cntModel++;
    lastModel = model;
}
extern "C" WEAK void stub_PedProcess(CPed*)
    __asm__("_ZN4CPed14ProcessControlEv");
extern "C" WEAK void stub_PedProcess(CPed*) {
    logCall('P');
    cntPedProcess++;
    if (hookPed) {
        if (hookCharCreatedBy >= 0)
            hookPed->CharCreatedBy =
                static_cast<uint8>(hookCharCreatedBy);
        if (hookPostponed >= 0)
            hookPed->m_nFlags.bWasPostponed = hookPostponed;
        if (hookStateSet)
            hookPed->m_nPedState = hookState;
    }
}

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
    logCall('S');
    cntSpeechInit++;
    lastSpeechSelf = self;
    lastSpeechEntity = entity;
}
extern "C" WEAK void stub_WeaponUpdate(void*, void*)
    __asm__("_ZN7CWeapon6UpdateEP4CPed");
extern "C" WEAK void stub_WeaponUpdate(void* weapon, void* ped) {
    logCall('W');
    cntWeaponUpdate++;
    lastWeaponPtr = weapon;
    lastWeaponPed = ped;
}

// Raw storage so the CPed ctor stub controls initialisation.
struct FakeCivilianPed {
    alignas(16) unsigned char buf[sizeof(CCivilianPed)];
    CCivilianPed* ped;
    FakeCivilianPed(ePedType pedType, uint32 model) {
        ped = ::new (buf) CCivilianPed(pedType, model);
    }
    ~FakeCivilianPed() { ped->~CCivilianPed(); }
};

int main() {
    CHECK(sizeof(CCivilianPed) == 0x988);

    // ---- ctor: CPed(type), SetModelIndex(model), speech init,
    // in that order.
    resetCounts();
    {
        FakeCivilianPed f(static_cast<ePedType>(7), 274);
        CHECK(std::strcmp(seq, "CMS") == 0);
        CHECK(cntPedCtor == 1);
        CHECK(lastPedType == 7);
        CHECK(cntModel == 1);
        CHECK(lastModel == 274);
        CHECK(cntSpeechInit == 1);
        CHECK(lastSpeechSelf ==
              static_cast<void*>(&f.ped->m_PedSpeechAudioEntity));
        CHECK(lastSpeechEntity == static_cast<void*>(f.ped));
    }
    // Explicit dtor forwards to CPed's, no operator delete.
    CHECK(std::strcmp(seq, "CMSD") == 0);
    CHECK(cntPedDtor == 1);
    CHECK(cntPedDelete == 0);

    // Deleting through a CPed* runs the deleting destructor:
    // CPed dtor, then the inherited CPed::operator delete.
    resetCounts();
    {
        alignas(16) unsigned char buf[sizeof(CCivilianPed)];
        CPed* base = ::new (buf)
            CCivilianPed(static_cast<ePedType>(4), 100);
        resetCounts();
        delete base;
        CHECK(std::strcmp(seq, "DX") == 0);
        CHECK(cntPedDtor == 1);
        CHECK(cntPedDelete == 1);
    }

    // ---- ProcessControl ----
    resetCounts();
    {
        FakeCivilianPed f(static_cast<ePedType>(4), 100);
        CCivilianPed* p = f.ped;
        p->m_nCurrentWeapon = 2;
        p->m_nPedState = PED_IDLE;

        // Normal: base once, weapon exactly once (not twice),
        // slot 2, ped argument is `this`.
        resetCounts();
        p->ProcessControl();
        CHECK(std::strcmp(seq, "PW") == 0);
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 1);
        CHECK(lastWeaponPtr ==
              static_cast<void*>(&p->m_WeaponSlots[2]));
        CHECK(lastWeaponPed == static_cast<void*>(p));

        // CharCreatedBy == 3: nothing runs at all, not even
        // CPed::ProcessControl.
        resetCounts();
        p->CharCreatedBy = 3;
        p->ProcessControl();
        CHECK(seq[0] == '\0');
        CHECK(cntPedProcess == 0);
        CHECK(cntWeaponUpdate == 0);

        // Every other CharCreatedBy value runs normally.
        const uint8 createdBy[] = {0, 1, 2, 4, 255};
        for (uint8 v : createdBy) {
            resetCounts();
            p->CharCreatedBy = v;
            p->ProcessControl();
            CHECK(cntPedProcess == 1);
            CHECK(cntWeaponUpdate == 1);
        }
        p->CharCreatedBy = 1;

        // CharCreatedBy is read before the base call: the base
        // setting it to 3 does not suppress the weapon update.
        resetCounts();
        hookPed = p;
        hookCharCreatedBy = 3;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 1);
        p->CharCreatedBy = 1;

        // bWasPostponed: base still runs, weapon skipped.
        resetCounts();
        p->m_nFlags.bWasPostponed = 1;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);

        // Postponed is read after the base call: the base
        // clearing it lets the weapon update run, and the base
        // setting it suppresses it.
        resetCounts();
        hookPed = p;
        hookPostponed = 0;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);
        resetCounts();
        hookPed = p;
        hookPostponed = 1;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);
        p->m_nFlags.bWasPostponed = 0;

        // PED_DEAD: base runs, no weapon update. PED_DIE and
        // PED_NONE still get exactly one.
        resetCounts();
        p->m_nPedState = PED_DEAD;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);
        resetCounts();
        p->m_nPedState = PED_DIE;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);
        resetCounts();
        p->m_nPedState = PED_NONE;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);

        // State is read after the base call: the base reviving
        // a dead ped lets the weapon run; the base killing an
        // idle ped suppresses it.
        resetCounts();
        p->m_nPedState = PED_DEAD;
        hookPed = p;
        hookStateSet = true;
        hookState = PED_IDLE;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);
        resetCounts();
        hookPed = p;
        hookStateSet = true;
        hookState = PED_DEAD;
        p->ProcessControl();
        CHECK(cntPedProcess == 1);
        CHECK(cntWeaponUpdate == 0);
        p->m_nPedState = PED_IDLE;

        // Weapon slot index is unchecked: first and last slots,
        // and a negative int8 index sign-extends to the slot
        // before m_WeaponSlots (pointer only recorded).
        resetCounts();
        p->m_nCurrentWeapon = 0;
        p->ProcessControl();
        CHECK(lastWeaponPtr ==
              static_cast<void*>(&p->m_WeaponSlots[0]));
        resetCounts();
        p->m_nCurrentWeapon = 12;
        p->ProcessControl();
        CHECK(lastWeaponPtr ==
              static_cast<void*>(&p->m_WeaponSlots[12]));
        resetCounts();
        p->m_nCurrentWeapon = -1;
        p->ProcessControl();
        CHECK(cntWeaponUpdate == 1);
        CHECK(lastWeaponPtr ==
              static_cast<void*>(
                  reinterpret_cast<unsigned char*>(p) + 0x730 -
                  sizeof(CWeapon)));
        p->m_nCurrentWeapon = 2;
    }

    if (failures == 0)
        std::printf("test_civilian_ped: all checks passed\n");
    return failures ? 1 : 0;
}
