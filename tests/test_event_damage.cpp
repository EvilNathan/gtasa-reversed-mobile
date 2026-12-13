// Host test for CEventDamage (reversed, not verified).
#include "../source/game/Events/EventDamage.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Strong stubs only in this test for externals that are not yet
// reversed; symbols already reversed elsewhere get weak stubs
// (attribute in front) so the real definitions win when linked
// together. No libc/libm/std::/new/delete/vtable/typeinfo stubs:
// base-class vtables/typeinfo come from defining the base member
// functions below, like the other reversed-class tests.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- stub state --------------------------------------------------
struct State {
    int registerRef = 0, cleanUpRef = 0, isPlayer = 0, isAlive = 1;
    void* playerPed = nullptr;
    void* playerWanted = reinterpret_cast<void*>(0x1234);
    int dontCare = 0;
    int crime = -1;
    const void* crimePos = nullptr;
    void* crimePed = nullptr;
    int crimeDontCare = -1;
    int weaponInfoFire = 0;
    int16 weaponInfoDamage = 0;
    char weaponInfoBuf[64] = {};
    int sameGroup = 0;
    void* activeTask = nullptr;
    void* simplestTask = nullptr;
    void* findTask = nullptr;
    float canSee = 1.0f;
    void* jetPack = nullptr;
    void* fightTask = nullptr;
    void* useGunTask = nullptr;
    int canBeDamaged = 1;
    float moveForce[3] = {0, 0, 0};
    int moveForceCalls = 0;
    float fatMuscle = 1.0f;
    void* animAssoc = nullptr;
    int removePart = -1, removeDir = -1;
    float boneZ = 100.0f;
    void* groupMembers[8] = {};
    void* currentEvent = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

struct Vec3 {
    float x, y, z;
};

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) { ++S.registerRef; return nullptr; }
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) { ++S.cleanUpRef; return nullptr; }
extern "C" __attribute__((weak)) void* stub_is_player(void*) asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void* p) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(
        S.playerPed ? p == S.playerPed : S.isPlayer));
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*) asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) { return reinterpret_cast<void*>(static_cast<uintptr_t>(S.isAlive)); }
extern "C" __attribute__((weak)) void* stub_register_crime(void*, int, const Vec3*, void*, bool) asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
extern "C" __attribute__((weak)) void* stub_register_crime(void*, int crime, const Vec3* pos, void* ped, bool dontCare) {
    S.crime = crime; S.crimePos = pos; S.crimePed = ped;
    S.crimeDontCare = dontCare; return nullptr;
}
extern "C" __attribute__((weak)) float stub_can_see(void*, void*, bool) asm("_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb");
extern "C" __attribute__((weak)) float stub_can_see(void*, void*, bool) { return S.canSee; }
extern "C" __attribute__((weak)) void* stub_jetpack(void*) asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
extern "C" __attribute__((weak)) void* stub_jetpack(void*) { return S.jetPack; }
extern "C" __attribute__((weak)) void* stub_fighting(void*) asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
extern "C" __attribute__((weak)) void* stub_fighting(void*) { return S.fightTask; }
extern "C" __attribute__((weak)) void* stub_use_gun(void*) asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
extern "C" __attribute__((weak)) void* stub_use_gun(void*) { return S.useGunTask; }
extern "C" __attribute__((weak)) void* stub_can_damage(void*, int, void*) asm("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh");
extern "C" __attribute__((weak)) void* stub_can_damage(void*, int, void*) { return reinterpret_cast<void*>(static_cast<uintptr_t>(S.canBeDamaged)); }
extern "C" __attribute__((weak)) void* stub_move_force(void*, Vec3) asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
extern "C" __attribute__((weak)) void* stub_move_force(void*, Vec3 v) {
    S.moveForce[0] = v.x; S.moveForce[1] = v.y; S.moveForce[2] = v.z;
    ++S.moveForceCalls; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_normalise(Vec3*) asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void* stub_normalise(Vec3* v) {
    float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0) { v->x /= len; v->y /= len; v->z /= len; }
    return nullptr;
}
extern "C" __attribute__((weak)) float stub_fat_muscle(int) asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
extern "C" __attribute__((weak)) float stub_fat_muscle(int) { return S.fatMuscle; }
extern "C" __attribute__((weak)) void* stub_anim_assoc(void*, unsigned) asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
extern "C" __attribute__((weak)) void* stub_anim_assoc(void*, unsigned) { return S.animAssoc; }
extern "C" __attribute__((weak)) void* stub_remove_part(void*, int, unsigned char) asm("_ZN4CPed14RemoveBodyPartEia");
extern "C" __attribute__((weak)) void* stub_remove_part(void*, int part, unsigned char dir) {
    S.removePart = part; S.removeDir = dir; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_bone_pos(void*, Vec3*, unsigned, bool) asm("_ZN4CPed15GetBonePositionER5RwV3djb");
extern "C" __attribute__((weak)) void* stub_bone_pos(void*, Vec3* v, unsigned, bool) {
    v->x = 0; v->y = 0; v->z = S.boneZ; return nullptr;
}
extern "C" __attribute__((weak)) void* stub_current_event(void*) asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_current_event(void*) { return S.currentEvent; }

// Weak storage for globals defined in other reversed TUs.
__attribute__((weak)) alignas(16) char stub_players[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 stub_player_in_focus asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) float stub_threshold asm("_ZN23CPedAcquaintanceScanner23ms_fThresholdDotProductE");
__attribute__((weak)) alignas(16) char stub_combo[0x88 * 8] asm("_ZN16CTaskSimpleFight12m_aComboDataE");
__attribute__((weak)) uint8 stub_cheats[256] asm("_ZN6CCheat15m_aCheatsActiveE");
__attribute__((weak)) uint32 stub_timer asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int) { return S.playerPed; }
extern "C" void* stub_find_player_wanted(int) asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_player_wanted(int) { return S.playerWanted; }
extern "C" void* stub_dont_care(int) asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
extern "C" void* stub_dont_care(int) { return reinterpret_cast<void*>(static_cast<uintptr_t>(S.dontCare)); }
extern "C" void* stub_weapon_info(int, signed char) asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_weapon_info(int, signed char) {
    std::memset(S.weaponInfoBuf, 0, sizeof(S.weaponInfoBuf));
    *reinterpret_cast<int*>(S.weaponInfoBuf) = S.weaponInfoFire;
    *reinterpret_cast<int16*>(S.weaponInfoBuf + 0x22) = S.weaponInfoDamage;
    return S.weaponInfoBuf;
}
extern "C" void* stub_same_group(void*, void*) asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" void* stub_same_group(void*, void*) { return reinterpret_cast<void*>(static_cast<uintptr_t>(S.sameGroup)); }
extern "C" void* stub_active_task(void*) asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" void* stub_active_task(void*) { return S.activeTask; }
extern "C" void* stub_find_task(void*, int) asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" void* stub_find_task(void*, int) { return S.findTask; }
extern "C" void* stub_simplest_task(void*) asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" void* stub_simplest_task(void*) { return S.simplestTask; }
extern "C" void* stub_get_member(void*, int) asm("_ZNK19CPedGroupMembership9GetMemberEi");
extern "C" void* stub_get_member(void*, int i) { return S.groupMembers[i]; }

// Base classes: bodies are not reversed in this batch. Defining
// them here (strong, test-only) provides their vtables/typeinfo.
// The ctor field values mimic the original base ctors (TERAMATI).
CEvent::CEvent() : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
CEvent::~CEvent() = default;
void* CEvent::operator new(std::size_t size) {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
int32 CEvent::GetEventType() const { return -1; }
int32 CEvent::GetEventPriority() const { return 0; }
int32 CEvent::GetLifeTime() const { return 0; }
CEvent* CEvent::Clone() const { return nullptr; }
bool CEvent::AffectsPed(CPed*) const { return false; }
bool CEvent::AffectsPedGroup(CPedGroup*) const { return false; }
bool CEvent::IsCriminalEvent() const { return false; }
void CEvent::ReportCriminalEvent(CPed*) const {}
bool CEvent::HasEditableResponse() const { return false; }
CEntity* CEvent::GetSourceEntity() const { return nullptr; }
bool CEvent::TakesPriorityOver(const CEvent&) const { return false; }
float CEvent::GetLocalSoundLevel() const { return 0.0f; }
bool CEvent::DoInformVehicleOccupants(CPed*) const { return false; }
bool CEvent::IsValid(CPed*) const { return true; }
bool CEvent::CanBeInterruptedBySameEvent() const { return false; }

CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
CEventEditableResponse::~CEventEditableResponse() = default;
CEvent* CEventEditableResponse::Clone() const { return nullptr; }
bool CEventEditableResponse::HasEditableResponse() const { return true; }
CEvent* CEventEditableResponse::CloneEditable() const { return nullptr; }

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static void setEntityType(void* e, int type) { at<uint8>(e, 0x5A) = type; }
static void setPos(void* e, float x, float y, float z) {
    at<void*>(e, 0x18) = nullptr;
    at<float>(e, 0x8) = x; at<float>(e, 0xC) = y; at<float>(e, 0x10) = z;
}

// Fake task with vtable slots 5 (type) and 7 (make abortable).
static int32 fakeTaskTypeValue = 0;
static bool fakeAbortable = true;
static int32 fakeGetTaskType(void*) { return fakeTaskTypeValue; }
static bool fakeMakeAbortable(void*, void*, bool, const void*) {
    return fakeAbortable;
}
static void* fakeTask(int32 type) {
    static void* vtbl[16] = {};
    vtbl[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    vtbl[7] = reinterpret_cast<void*>(&fakeMakeAbortable);
    char* task = fakeObj(0x100);
    at<void*>(task, 0) = vtbl;
    fakeTaskTypeValue = type;
    return task;
}

static CEventDamage makeEvent(void* inflictor, int weapon, int hitZone = 3,
                              int hitDir = 0) {
    return CEventDamage(static_cast<CEntity*>(inflictor), 1234,
                        static_cast<eWeaponType>(weapon),
                        static_cast<ePedPieceTypes>(hitZone),
                        static_cast<uint8>(hitDir), false, false);
}

int main() {
    stub_threshold = 0.5f;
    char* inflictor = fakeObj();
    setEntityType(inflictor, 3);
    setPos(inflictor, 10, 0, 0);
    char* ped = fakeObj();
    setEntityType(ped, 3);
    setPos(ped, 0, 0, 0);
    at<void*>(ped, 0x538) = fakeObj(0x200); // intelligence
    at<float>(ped, 0x6AC) = 100.0f;

    // Ctor / dtor / accessors.
    {
        S = State{};
        CEventDamage e = makeEvent(inflictor, 22, 9, 2);
        CHECK(e.m_pInflictor == reinterpret_cast<CEntity*>(inflictor));
        CHECK(e.m_nDamageTime == 1234);
        CHECK(e.m_eWeaponUsed == 22 && e.m_eHitZone == 9);
        CHECK(e.m_iPedHitDir == 2);
        CHECK(e.m_bWitnessedInVehicle); // forced true (quirk)
        CHECK(!e.m_bFallDown && !e.m_bAnimAdded && !e.m_bStealthMode);
        CHECK(e.m_nAnimGroup == 0 && e.m_nAnimId == 191);
        CHECK(Near(e.m_fAnimBlendSpeed, 8.0f));
        CHECK(Near(e.m_fAnimPlaySpeed, 1.0f));
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1 && e.m_iAccumulatedTime == 0);
        CHECK(S.registerRef == 1);
        CHECK(e.GetEventType() == 9 && e.GetEventPriority() == 65);
        CHECK(e.GetLifeTime() == 0 && Near(e.GetLocalSoundLevel(), 55));
        CHECK(e.CanBeInterruptedBySameEvent());
        CHECK(e.HasEditableResponse());
    }
    CHECK(S.cleanUpRef == 1);

    // Copy / From / operator= / CloneEditable.
    {
        S = State{};
        CEventDamage e = makeEvent(inflictor, 30, 5, 1);
        e.m_bStealthMode = true;
        e.m_pedDamageResponse.m_fHealthLost = 12.5f;
        CEventDamage copy(e);
        CHECK(copy.m_eWeaponUsed == 30 && copy.m_bStealthMode);
        CHECK(Near(copy.m_pedDamageResponse.m_fHealthLost, 12.5f));
        CHECK(S.registerRef == 2);
        CEventDamage assigned = makeEvent(nullptr, 0);
        int cleanBefore = S.cleanUpRef;
        assigned = e; // no cleanup of old reference (quirk)
        CHECK(S.cleanUpRef == cleanBefore);
        CHECK(assigned.m_pInflictor == e.m_pInflictor);
        CEvent* clone = e.CloneEditable();
        CHECK(clone && S.eventNewCalls == 1);
        auto* cloneDamage = static_cast<CEventDamage*>(clone);
        CHECK(cloneDamage->m_nAnimId == e.m_nAnimId);
        CHECK(cloneDamage->m_bStealthMode);
        delete clone;
        CHECK(S.eventDeleteCalls == 1);
        CHECK(e.IsSameEventForAI(&copy));
        copy.m_eWeaponUsed = static_cast<eWeaponType>(31);
        CHECK(!e.IsSameEventForAI(&copy));
    }

    // GetSourceEntity / IsCriminalEvent / Report / DoInform.
    {
        S = State{};
        char* vehicle = fakeObj();
        setEntityType(vehicle, 2);
        setPos(vehicle, 1, 2, 3);
        at<void*>(vehicle, 0x5A0) = ped;
        CEventDamage e = makeEvent(vehicle, 22);
        CHECK(e.GetSourceEntity() == reinterpret_cast<CEntity*>(ped));
        CHECK(e.DoInformVehicleOccupants(
            reinterpret_cast<CPed*>(ped)));
        S.playerPed = ped;
        CHECK(e.IsCriminalEvent());
        at<int32>(ped, 0x720) = 6; // cop ped type
        S.dontCare = 1;
        e.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == 5 && S.crimeDontCare == 1);
        CHECK(S.crimePos == vehicle + 0x8);
        CEventDamage melee = makeEvent(vehicle, 4);
        melee.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == 3);
        CEventDamage car = makeEvent(vehicle, 50);
        car.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == 11);
        CEventDamage drown = makeEvent(vehicle, 53);
        CHECK(!drown.DoInformVehicleOccupants(
            reinterpret_cast<CPed*>(ped)));
        S.crime = -1;
        drown.ReportCriminalEvent(reinterpret_cast<CPed*>(ped));
        CHECK(S.crime == -1);
        CEventDamage none = makeEvent(nullptr, 22);
        CHECK(!none.IsCriminalEvent());
        CHECK(!none.DoInformVehicleOccupants(
            reinterpret_cast<CPed*>(ped)));
    }

    // AffectsPed.
    {
        S = State{};
        CEventDamage e = makeEvent(inflictor, 22);
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        e.m_pedDamageResponse.m_bDamageCalculated = true;
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped))); // quirk
        e.m_pedDamageResponse.m_bAffectsPed = true;
        S.isAlive = 0;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S.isAlive = 1;
        S.sameGroup = 1;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S.sameGroup = 0;
        CEventDamage fall = makeEvent(inflictor, 54);
        CHECK(fall.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S.jetPack = ped;
        CHECK(!fall.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S.jetPack = nullptr;
        S.canBeDamaged = 0;
        CHECK(!fall.AffectsPed(reinterpret_cast<CPed*>(ped)));
    }

    // AffectsPedGroup.
    {
        S = State{};
        char* group = fakeObj(0x100);
        CEventDamage silenced = makeEvent(inflictor, 23);
        CHECK(!silenced.AffectsPedGroup(
            reinterpret_cast<CPedGroup*>(group)));
        CEventDamage none = makeEvent(nullptr, 22);
        CHECK(none.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        CEventDamage e = makeEvent(inflictor, 22);
        CHECK(e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        S.activeTask = fakeTask(0x403);
        CHECK(!e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        char* member = fakeObj();
        setEntityType(member, 3);
        setPos(member, 0, 0, 0);
        at<void*>(member, 0x538) = fakeObj(0x200);
        char* matrix = fakeObj(0x100);
        at<float>(matrix, 0x10) = 1.0f; // forward +x, inflictor at +x
        at<void*>(member, 0x18) = matrix;
        S.groupMembers[0] = member;
        CHECK(e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
        S.canSee = 0.0f;
        CHECK(!e.AffectsPedGroup(reinterpret_cast<CPedGroup*>(group)));
    }

    // TakesPriorityOver.
    {
        S = State{};
        CEventDamage e = makeEvent(inflictor, 22);
        CEventDamage other = makeEvent(inflictor, 22);
        CHECK(e.TakesPriorityOver(other)); // equal priority
        char* otherInflictor = fakeObj();
        setEntityType(otherInflictor, 3);
        CEventDamage other2 = makeEvent(otherInflictor, 22);
        CHECK(e.TakesPriorityOver(other2)); // different source
        CEvent plain;
        CHECK(e.TakesPriorityOver(plain)); // 65 >= 0
    }

    // ProcessDamage / ComputeBodyPartToRemove / ComputeHeadShot.
    {
        S = State{};
        CEventDamage melee = makeEvent(inflictor, 4, 9, 1);
        melee.ProcessDamage(reinterpret_cast<CPed*>(ped));
        CHECK(S.removePart == -1); // not instant kill
        melee.m_pedDamageResponse.m_bInstantKill = true;
        melee.ProcessDamage(reinterpret_cast<CPed*>(ped));
        CHECK(S.removePart == 2 && S.removeDir == 1);
        bool head = false;
        melee.ComputeHeadShot(head);
        CHECK(head);
        CEventDamage gun = makeEvent(inflictor, 24, 7, 0);
        gun.m_pedDamageResponse.m_bInstantKill = true;
        int32 part = -1;
        gun.ComputeBodyPartToRemove(part);
        CHECK(part == 7);
        gun.ComputeHeadShot(head);
        CHECK(!head); // hitzone != 9
        gun.m_eHitZone = static_cast<ePedPieceTypes>(9);
        gun.ComputeHeadShot(head);
        CHECK(head);
        std::srand(42);
        CEventDamage boom = makeEvent(inflictor, 51);
        boom.m_pedDamageResponse.m_bInstantKill = true;
        boom.ComputeBodyPartToRemove(part);
        CHECK(part == 3 || part == 8 || part == 2 || part == 4 ||
              part == 7);
    }

    // ComputeDeathAnim.
    {
        S = State{};
        S.boneZ = 100.0f;
        CEventDamage melee = makeEvent(inflictor, 2, 3, 1);
        melee.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(melee.m_nAnimId == 25); // hitDir 1 + 24
        CHECK(S.moveForceCalls == 1);
        CHECK(Near(S.moveForce[0], -7.5f)); // -5 * 1.5, dx = 1
        CHECK(Near(S.moveForce[2], 5.0f));
        CEventDamage gun = makeEvent(inflictor, 30, 3, 2);
        gun.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(gun.m_nAnimId == 26);
        gun.m_pedDamageResponse.m_bInstantKill = true;
        gun.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(gun.m_nAnimId == 15);
        CEventDamage drown = makeEvent(inflictor, 53);
        drown.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(drown.m_nAnimId == 140);
        CEventDamage fall = makeEvent(inflictor, 54);
        fall.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(fall.m_nAnimId == 17);
        // Fight combo path.
        char* fight = fakeObj(0x100);
        at<int8>(fight, 0x38) = 4;
        at<int8>(fight, 0x39) = 1;
        S.fightTask = fight;
        *reinterpret_cast<int32*>(stub_combo) = 77;
        *reinterpret_cast<uint16*>(stub_combo + 0x84) = 0x20;
        CEventDamage combo = makeEvent(inflictor, 22, 3, 0);
        combo.ComputeDeathAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(combo.m_nAnimGroup == 77 && combo.m_nAnimId == 220);
        CHECK(Near(combo.m_fAnimBlendSpeed, 16.0f));
    }

    // ComputeDamageAnim.
    {
        S = State{};
        S.boneZ = 100.0f;
        S.playerPed = ped;
        at<void*>(ped, 0x540) = fakeObj(0x100);
        stub_timer = 100000;
        CEventDamage gun = makeEvent(inflictor, 24, 3, 1);
        gun.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(gun.m_nAnimId == 29); // hitDir + 28
        CHECK(Near(gun.m_fAnimBlendSpeed, 8.0f));
        S.playerPed = nullptr;
        CEventDamage torso = makeEvent(inflictor, 22, 3, 2);
        torso.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(torso.m_nAnimId == 183); // hitzone 3, hitDir 2 table
        CEventDamage arm = makeEvent(inflictor, 22, 5, 1);
        arm.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(arm.m_nAnimId == 173);
        // Early-out: ped flag byte 0x585 bit0 + object at 0x708.
        at<uint8>(ped, 0x585) = 1;
        at<void*>(ped, 0x708) = ped;
        S.weaponInfoFire = 1;
        S.weaponInfoDamage = 10;
        CEventDamage early = makeEvent(inflictor, 22);
        early.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(early.m_nAnimId == 191 && !early.m_bFallDown);
        S.weaponInfoDamage = 60;
        CEventDamage early2 = makeEvent(inflictor, 22);
        early2.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), false);
        CHECK(early2.m_nAnimId == 191 && early2.m_bFallDown);
        at<uint8>(ped, 0x585) = 0;
        at<void*>(ped, 0x708) = nullptr;
        // Abort-active-task failure resets to anim 12.
        S.activeTask = fakeTask(100);
        fakeAbortable = false;
        CEventDamage abort = makeEvent(inflictor, 24, 3, 1);
        abort.ComputeDamageAnim(reinterpret_cast<CPed*>(ped), true);
        CHECK(abort.m_nAnimId == 12 && abort.m_nAnimGroup == 0);
        fakeAbortable = true;
    }

    if (failures == 0)
        std::printf("test_event_damage: all checks passed\n");
    return failures ? 1 : 0;
}
