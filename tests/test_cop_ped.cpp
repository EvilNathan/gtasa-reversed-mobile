// Host tests for CCopPed (reversed, NOT verified on device).
// Already-reversed externals are stubbed weak (declared weak
// before their out-of-line definitions) so real definitions
// win at integration. No libc/std::/global new/delete, vtable
// or typeinfo stubs for CCopPed itself; the CPed typeinfo is a
// plain data definition needed because CopPed.cpp emits the
// CCopPed typeinfo (same pattern as tests/test_player_ped.cpp).
// vptr is never asserted.
#include "../source/game/Peds/CopPed.h"

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

#define WEAK __attribute__((weak))

// ---- recording state ----
static int cntModel, cntGive, cntDelayed, cntSetCurrent;
static int cntLockOn, cntSpeechInit, cntPedProcess;
static int cntWeaponUpdate, cntSay, cntRegister, cntCleanUp;
static int cntRemovePursuit, cntSetDecision, cntFlagDestroy;
static int cntLos;
static unsigned lastModel;
static int lastGiveType, lastDelayedType, lastSetCurrentType;
static unsigned lastGiveAmmo, lastDelayedAmmo;
static bool lastGiveFlag;
static void* lastLockOn;
static int lastSayId;
static int lastDecision;
static int defaultCopModel = 280;
static void* playerPed = nullptr;
alignas(16) static unsigned char wantedBuf[0x400];
static bool onScreen = false;
static CEntity* losHit = nullptr;
static float losPosZ = 0.0f;
static CVector camPos{1.0f, 2.0f, 3.0f};

static void resetCounts() {
    cntModel = cntGive = cntDelayed = cntSetCurrent = 0;
    cntLockOn = cntSpeechInit = cntPedProcess = 0;
    cntWeaponUpdate = cntSay = cntRegister = cntCleanUp = 0;
    cntRemovePursuit = cntSetDecision = cntFlagDestroy = 0;
    cntLos = 0;
    lastModel = 0;
    lastGiveType = lastDelayedType = lastSetCurrentType = -1;
    lastLockOn = reinterpret_cast<void*>(uintptr_t(1));
    lastSayId = -1;
    lastDecision = -1;
}

// ---- data stubs ----
extern "C" WEAK alignas(16) unsigned char stubTheCamera[0x1000]
    __asm__("TheCamera");
extern "C" WEAK alignas(16) unsigned char stubTheCamera[0x1000] = {};
extern "C" WEAK unsigned int stubTimeMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
extern "C" WEAK unsigned int stubTimeMs = 1000;
extern "C" WEAK unsigned int stubFrameCounter
    __asm__("_ZN6CTimer14m_FrameCounterE");
extern "C" WEAK unsigned int stubFrameCounter = 0;
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64]
    __asm__("_ZTI4CPed");
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPed[64] = {};

// ---- CPed base (reversed; weak stubs) ----
extern "C" WEAK void stub_CPedCtor(CPed*, unsigned)
    __asm__("_ZN4CPedC2Ej");
static void initFakePed(CPed* self) {
    std::memset(self, 0, sizeof(CPed));
    self->m_pPedIntelligence = static_cast<CPedIntelligence*>(
        std::calloc(1, sizeof(CPedIntelligence)));
    self->m_nHealth = 100.0f;
    self->m_nPedType = 6;
}
extern "C" WEAK void stub_CPedCtor(CPed* self, unsigned) {
    initFakePed(self);
}
extern "C" WEAK void stub_CPedCtor1(CPed*, unsigned)
    __asm__("_ZN4CPedC1Ej");
extern "C" WEAK void stub_CPedCtor1(CPed* self, unsigned) {
    initFakePed(self);
}
extern "C" WEAK void stub_CPedDtor(CPed*) __asm__("_ZN4CPedD2Ev");
extern "C" WEAK void stub_CPedDtor(CPed*) {}
extern "C" WEAK void stub_CPedDelete(void*)
    __asm__("_ZN4CPeddlEPv");
extern "C" WEAK void stub_CPedDelete(void*) {}
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned)
    __asm__("_ZN4CPed13SetModelIndexEj");
extern "C" WEAK void stub_SetModelIndex(CPed*, unsigned model) {
    cntModel++;
    lastModel = model;
}
extern "C" WEAK int stub_GiveWeapon(CPed*, int, unsigned, bool)
    __asm__("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
extern "C" WEAK int stub_GiveWeapon(CPed*, int type,
                                    unsigned ammo, bool flag) {
    cntGive++;
    lastGiveType = type;
    lastGiveAmmo = ammo;
    lastGiveFlag = flag;
    return 0;
}
extern "C" WEAK void stub_GiveDelayed(CPed*, int, unsigned)
    __asm__("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
extern "C" WEAK void stub_GiveDelayed(CPed*, int type,
                                      unsigned ammo) {
    cntDelayed++;
    lastDelayedType = type;
    lastDelayedAmmo = ammo;
}
extern "C" WEAK void stub_SetCurrent(CPed*, int)
    __asm__("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
extern "C" WEAK void stub_SetCurrent(CPed*, int type) {
    cntSetCurrent++;
    lastSetCurrentType = type;
}
extern "C" WEAK void stub_LockOn(CPed*, void*)
    __asm__("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
extern "C" WEAK void stub_LockOn(CPed*, void* target) {
    cntLockOn++;
    lastLockOn = target;
}
extern "C" WEAK short stub_Say(CPed*, unsigned short, unsigned,
                               float, unsigned char,
                               unsigned char, unsigned char)
    __asm__("_ZN4CPed3SayEtjfhhh");
extern "C" WEAK short stub_Say(CPed*, unsigned short id, unsigned,
                               float, unsigned char,
                               unsigned char, unsigned char) {
    cntSay++;
    lastSayId = id;
    return 0;
}
extern "C" WEAK bool stub_IsPlayer(const CPed*)
    __asm__("_ZNK4CPed8IsPlayerEv");
extern "C" WEAK bool stub_IsPlayer(const CPed* ped) {
    return ped == playerPed;
}
extern "C" WEAK void stub_PedProcess(CPed*)
    __asm__("_ZN4CPed14ProcessControlEv");
extern "C" WEAK void stub_PedProcess(CPed*) { cntPedProcess++; }
extern "C" WEAK void stub_FlagDestroy(CPed*)
    __asm__("_ZN4CPed30FlagToDestroyWhenNextProcessedEv");
extern "C" WEAK void stub_FlagDestroy(CPed*) { cntFlagDestroy++; }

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
extern "C" WEAK int stub_GetDefaultCopModel()
    __asm__("_ZN10CStreaming18GetDefaultCopModelEv");
extern "C" WEAK int stub_GetDefaultCopModel() {
    return defaultCopModel;
}
extern "C" WEAK void stub_SpeechInit(void*, void*)
    __asm__("_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity");
extern "C" WEAK void stub_SpeechInit(void*, void*) {
    cntSpeechInit++;
}
extern "C" WEAK void* stub_FindPlayerPed(int)
    __asm__("_Z13FindPlayerPedi");
extern "C" WEAK void* stub_FindPlayerPed(int) { return playerPed; }
extern "C" WEAK void* stub_FindPlayerWanted(int)
    __asm__("_Z16FindPlayerWantedi");
extern "C" WEAK void* stub_FindPlayerWanted(int) {
    return wantedBuf;
}
extern "C" WEAK void stub_RemovePursuit(void*, void*)
    __asm__("_ZN7CWanted16RemovePursuitCopEP7CCopPed");
extern "C" WEAK void stub_RemovePursuit(void*, void*) {
    cntRemovePursuit++;
}
extern "C" WEAK void stub_SetDecision(void*, int)
    __asm__("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
extern "C" WEAK void stub_SetDecision(void*, int type) {
    cntSetDecision++;
    lastDecision = type;
}
extern "C" WEAK void stub_WeaponUpdate(void*, void*)
    __asm__("_ZN7CWeapon6UpdateEP4CPed");
extern "C" WEAK void stub_WeaponUpdate(void*, void*) {
    cntWeaponUpdate++;
}
extern "C" WEAK bool stub_GetIsOnScreen(void*)
    __asm__("_ZN7CEntity13GetIsOnScreenEv");
extern "C" WEAK bool stub_GetIsOnScreen(void*) { return onScreen; }
extern "C" WEAK void stub_RegisterRef(void*, void**)
    __asm__("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" WEAK void stub_RegisterRef(void*, void**) {
    cntRegister++;
}
extern "C" WEAK void stub_CleanUpRef(void*, void**)
    __asm__("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" WEAK void stub_CleanUpRef(void*, void**) {
    cntCleanUp++;
}
extern "C" WEAK CVector* stub_GetGameCamPosition(void*)
    __asm__("_ZN7CCamera18GetGameCamPositionEv");
extern "C" WEAK CVector* stub_GetGameCamPosition(void*) {
    return &camPos;
}
extern "C" WEAK bool stub_ProcessLineOfSight(
    const CVector&, const CVector& pos, void*, CEntity*& hit,
    bool, bool, bool, bool, bool, bool, bool, bool)
    __asm__("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_"
            "R9CColPointRP7CEntitybbbbbbbb");
extern "C" WEAK bool stub_ProcessLineOfSight(
    const CVector&, const CVector& pos, void*, CEntity*& hit,
    bool, bool, bool, bool, bool, bool, bool, bool) {
    cntLos++;
    losPosZ = pos.z;
    hit = losHit;
    return hit != nullptr;
}

// Criminal ped on raw storage (CPed ctor stub initialises it).
struct FakePed {
    alignas(16) unsigned char buf[sizeof(CPed)];
    CPed* ped;
    FakePed(int32 pedType = 0) {
        ped = ::new (buf) CPed(0);
        ped->m_nPedType = pedType;
        ped->m_nHealth = 100.0f;
        ped->CharCreatedBy = 0;
    }
};

static void testCtor() {
    struct Case {
        eCopType type;
        unsigned model;
        int delayed;
        float armour;
        int accuracy;
        int shoot;
        bool defaultArm;
    };
    const Case cases[] = {
        {COPTYPE_NORMAL, 280, WEAPONTYPE_PISTOL, 0.0f, 60, 30,
         true},
        {COPTYPE_MOTORCYCLE, 284, WEAPONTYPE_PISTOL, 0.0f, 60,
         30, true},
        {COPTYPE_SWAT, 285, WEAPONTYPE_MICRO_UZI, 50.0f, 68, 70,
         false},
        {COPTYPE_HELI_SWAT, 285, WEAPONTYPE_MICRO_UZI, 50.0f,
         68, 70, false},
        {COPTYPE_FBI, 286, WEAPONTYPE_MP5, 100.0f, 76, 60,
         false},
        {COPTYPE_ARMY, 287, WEAPONTYPE_M4, 100.0f, 84, 80,
         false},
        // Quirk: MIAMIVICE passes its own type as model index.
        {COPTYPE_MIAMIVICE, 6, WEAPONTYPE_PISTOL, 0.0f, 60, 30,
         true},
        {COPTYPE_RURAL, 283, WEAPONTYPE_PISTOL, 0.0f, 60, 30,
         true},
        // Quirk: out-of-range type likewise.
        {static_cast<eCopType>(9), 9, WEAPONTYPE_PISTOL, 0.0f,
         60, 30, true},
    };
    for (const Case& c : cases) {
        resetCounts();
        alignas(16) unsigned char buf[sizeof(CCopPed)];
        CCopPed* cop = ::new (buf) CCopPed(c.type);
        CHECK(cop->m_CopType == c.type);
        CHECK(cntModel == 1 && lastModel == c.model);
        CHECK(cntDelayed == 1 && lastDelayedType == c.delayed);
        CHECK(lastDelayedAmmo == 1000);
        if (c.defaultArm) {
            CHECK(cntGive == 1);
            CHECK(lastGiveType == WEAPONTYPE_NIGHTSTICK);
            CHECK(lastGiveAmmo == 1000 && lastGiveFlag);
            CHECK(cntSetCurrent == 0);
            CHECK(cop->m_nCurrentWeapon == 0);
        } else {
            CHECK(cntGive == 0);
            CHECK(cntSetCurrent == 1);
            CHECK(lastSetCurrentType == c.delayed);
        }
        CHECK_F(cop->m_nArmour, c.armour);
        CHECK(cop->m_nShootingAccuracy == c.accuracy);
        CHECK(cop->m_nShootRate == c.shoot);
        CHECK(!cop->m_bRoadBlockCop);
        CHECK(!cop->m_bRemoveIfNonVisible);
        CHECK(cop->m_nStuckCounter == 0);
        CHECK(cop->m_nAttackTimer == 0);
        CHECK(cntLockOn == 1 && lastLockOn == nullptr);
        CHECK(cntSpeechInit == 1);
        unsigned char* intel = reinterpret_cast<unsigned char*>(
            cop->m_pPedIntelligence);
        CHECK(*reinterpret_cast<int32*>(intel + 0x170) == 8);
        CHECK_F(*reinterpret_cast<float*>(intel + 0x174), 60.0f);
        CHECK(cop->GetPartner() == nullptr);
        for (int i = 0; i < 5; i++)
            CHECK(cop->GetCriminalToKill(i) == nullptr);
        CHECK(!cop->IAmDriver());
        cop->SetIAmDriver(true);
        CHECK(cop->IAmDriver());
        cop->~CCopPed();
    }
}

static void testPartnerAndCriminals() {
    resetCounts();
    stubTimeMs = 5000;
    alignas(16) unsigned char bufA[sizeof(CCopPed)];
    alignas(16) unsigned char bufB[sizeof(CCopPed)];
    CCopPed* cop = ::new (bufA) CCopPed(COPTYPE_NORMAL);
    CCopPed* partner = ::new (bufB) CCopPed(COPTYPE_NORMAL);

    cop->SetPartner(partner);
    CHECK(cop->GetPartner() == partner);
    CHECK(cntRegister == 1 && cntCleanUp == 0);
    cop->SetPartner(nullptr);
    CHECK(cop->GetPartner() == nullptr);
    CHECK(cntCleanUp == 1);
    cop->SetPartner(partner);

    // Rejections.
    CHECK(cop->AddCriminalToKill(nullptr) == -1);
    FakePed player;
    playerPed = player.ped;
    CHECK(cop->AddCriminalToKill(player.ped) == -1);
    playerPed = nullptr;
    for (int32 t : {6, 18, 19, 24, 100}) {
        FakePed bad(t);
        CHECK(cop->AddCriminalToKill(bad.ped) == -1);
    }
    FakePed scripted;
    scripted.ped->CharCreatedBy = 2;
    CHECK(cop->AddCriminalToKill(scripted.ped) == -1);
    FakePed dead;
    dead.ped->m_nHealth = 0.0f;
    CHECK(cop->AddCriminalToKill(dead.ped) == -1);

    // Accepted, with vehicle side effects + partner recursion.
    FakePed crim;
    alignas(16) static unsigned char vehicle[0x700];
    std::memset(vehicle, 0, sizeof(vehicle));
    crim.ped->m_pMyVehicle =
        reinterpret_cast<CVehicle*>(vehicle);
    int regBefore = cntRegister;
    CHECK(cop->AddCriminalToKill(crim.ped) == 0);
    CHECK(cop->GetCriminalToKill(0) == crim.ped);
    CHECK(partner->GetCriminalToKill(0) == crim.ped);
    CHECK(cntRegister == regBefore + 2);
    CHECK(crim.ped->DontUseSmallerRemovalRange == 5000 + 300000);
    CHECK(crim.ped->m_nPedFlags.bCullExtraFarAway);
    CHECK(crim.ped->m_nPedFlags.bWantedByPolice);
    CHECK_F(crim.ped->fRemoveRangeMultiplier, 0.3f);
    CHECK(*reinterpret_cast<uint16*>(vehicle + 0x618) == 0xFF);
    CHECK((*reinterpret_cast<uint64*>(vehicle + 0x568) >> 38) &
          1);

    // Duplicate: same index, no new registration.
    regBefore = cntRegister;
    CHECK(cop->AddCriminalToKill(crim.ped) == 0);
    CHECK(cntRegister == regBefore);

    // Fill remaining slots; sixth criminal refused.
    FakePed others[5];
    for (int i = 0; i < 4; i++)
        CHECK(cop->AddCriminalToKill(others[i].ped) == i + 1);
    CHECK(cop->AddCriminalToKill(others[4].ped) == -1);

    // RemoveCriminalToKill ignores its criminal argument.
    int cleanBefore = cntCleanUp;
    cop->RemoveCriminalToKill(others[4].ped, 2);
    CHECK(cop->GetCriminalToKill(2) == nullptr);
    CHECK(cntCleanUp == cleanBefore + 1);
    cop->RemoveCriminalToKill(nullptr, 2); // empty: no-op
    CHECK(cntCleanUp == cleanBefore + 1);

    // Duplicate wins over the earlier empty slot (quirk).
    CHECK(cop->AddCriminalToKill(others[2].ped) == 3);
    CHECK(cop->GetCriminalToKill(2) == nullptr);

    // Dead slot occupant is cleaned up and the slot reused.
    others[0].ped->m_nHealth = -1.0f;
    cleanBefore = cntCleanUp;
    CHECK(cop->AddCriminalToKill(others[4].ped) == 1);
    // +2: the partner recursion cleans its own dead slot too.
    CHECK(cntCleanUp == cleanBefore + 2);

    // Clear: removal range reset, cull flag cleared, but
    // bWantedByPolice stays set (quirk).
    stubTimeMs = 9000;
    cop->ClearCriminalsToKill();
    for (int i = 0; i < 5; i++)
        CHECK(cop->GetCriminalToKill(i) == nullptr);
    CHECK(crim.ped->DontUseSmallerRemovalRange == 9000);
    CHECK(!crim.ped->m_nPedFlags.bCullExtraFarAway);
    CHECK(crim.ped->m_nPedFlags.bWantedByPolice);
    CHECK_F(crim.ped->fRemoveRangeMultiplier, 1.0f);

    partner->ClearCriminalsToKill();
    cop->~CCopPed();
    partner->~CCopPed();
}

static void testProcessControl() {
    resetCounts();
    std::memset(wantedBuf, 0, sizeof(wantedBuf));
    alignas(16) unsigned char buf[sizeof(CCopPed)];
    CCopPed* cop = ::new (buf) CCopPed(COPTYPE_NORMAL);
    cop->m_pPedIntelligence->m_iDecisionMakerType = 7;

    // Wanted level 0: no decision-maker change.
    cop->ProcessControl();
    CHECK(cntSetDecision == 0);
    CHECK(cntPedProcess == 1);
    CHECK(cntWeaponUpdate == 1);

    // Wanted level > 0 and type 7: switched to 1.
    *reinterpret_cast<int32*>(wantedBuf + 0x2C) = 3;
    cop->ProcessControl();
    CHECK(cntSetDecision == 1 && lastDecision == 1);
    cop->m_pPedIntelligence->m_iDecisionMakerType = 2;
    cop->ProcessControl();
    CHECK(cntSetDecision == 1);
    *reinterpret_cast<int32*>(wantedBuf + 0x2C) = 0;

    // Postponed / dead: weapon not updated.
    resetCounts();
    cop->m_nFlags.bWasPostponed = true;
    cop->ProcessControl();
    CHECK(cntPedProcess == 1 && cntWeaponUpdate == 0);
    cop->m_nFlags.bWasPostponed = false;
    cop->m_nPedState = PED_DEAD;
    cop->ProcessControl();
    CHECK(cntWeaponUpdate == 0);
    cop->m_nPedState = PED_NONE;

    // Dying: weapon updates, then early return before Say.
    FakePed target;
    cop->m_pEntLockOnTarget = target.ped;
    cop->m_nPedState = PED_DIE;
    cop->ProcessControl();
    CHECK(cntWeaponUpdate == 1 && cntSay == 0);
    cop->m_nPedState = PED_NONE;
    cop->ProcessControl();
    CHECK(cntSay == 1 && lastSayId == 220);
    cop->m_pEntLockOnTarget = nullptr;

    // Removal only when m_bRemoveIfNonVisible.
    resetCounts();
    onScreen = true;
    cop->ProcessControl();
    CHECK(cntFlagDestroy == 0);
    cop->m_bRemoveIfNonVisible = true;
    cop->ProcessControl();
    CHECK(cntFlagDestroy == 1);

    // Off-screen: frame gate, then line of sight.
    onScreen = false;
    cop->RandomSeed = 0;
    stubFrameCounter = 0; // (0+0)&31 != 17
    cop->ProcessControl();
    CHECK(cntLos == 0 && cntFlagDestroy == 1);
    stubFrameCounter = 17;
    losHit = nullptr; // clear sight: kept
    cop->ProcessControl();
    CHECK(cntLos == 1 && cntFlagDestroy == 1);
    CHECK_F(losPosZ, 0.7f); // cop z (0) + 0.7
    FakePed wall;
    losHit = wall.ped; // occluded: removed, bool ignored
    cop->ProcessControl();
    CHECK(cntLos == 2 && cntFlagDestroy == 2);
    losHit = nullptr;
    onScreen = false;
    cop->~CCopPed();
}

static void testDestructor() {
    resetCounts();
    alignas(16) unsigned char bufA[sizeof(CCopPed)];
    alignas(16) unsigned char bufB[sizeof(CCopPed)];
    CCopPed* cop = ::new (bufA) CCopPed(COPTYPE_NORMAL);
    CCopPed* partner = ::new (bufB) CCopPed(COPTYPE_NORMAL);
    cop->SetPartner(partner);
    FakePed crim;
    CHECK(cop->AddCriminalToKill(crim.ped) == 0);

    // No player ped: pursuit removal skipped, references
    // still cleaned up.
    playerPed = nullptr;
    int cleanBefore = cntCleanUp;
    cop->~CCopPed();
    CHECK(cntRemovePursuit == 0);
    CHECK(cntCleanUp == cleanBefore + 2); // partner + criminal

    // Player present: removed from pursuit.
    CCopPed* cop2 = ::new (bufA) CCopPed(COPTYPE_NORMAL);
    FakePed player;
    playerPed = player.ped;
    cop2->~CCopPed();
    CHECK(cntRemovePursuit == 1);
    playerPed = nullptr;
    partner->ClearCriminalsToKill();
    partner->~CCopPed();
}

int main() {
    testCtor();
    testPartnerAndCriminals();
    testProcessControl();
    testDestructor();
    if (failures == 0)
        std::printf("test_cop_ped: all checks passed\n");
    return failures ? 1 : 0;
}
