#include "EventDamage.h"

#include <cstdlib>

// CEventDamage reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x444628..0x44632C and
// 0x44CDBC..0x44CDE8. Status: reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Ctor forces m_bWitnessedInVehicle = true after registering the
//    inflictor reference, whatever the constructor argument was;
//    bits 5..7 of byte 0x2D are left as-is (uninitialised in a
//    fresh object) by the ctor, copy ctor and From.
//  - From/operator= overwrite m_pInflictor without cleaning up the
//    old reference first.
//  - CloneEditable re-copies m_nAnimId/m_bStealthMode after the
//    copy constructor already did (via From).
//  - AffectsPed returns true when m_bDamageCalculated is set and
//    m_bAffectsPed is clear; the cached-response shortcut is not
//    the plain "return m_bAffectsPed" it looks like. Semantics
//    BELUM TERBUKTI, byte behaviour kept exact.
//  - ComputeDeathAnim/ComputeDamageAnim dereference the ped matrix
//    (and, in the damage force tail, the inflictor) without null
//    checks, and the 2D force normalisation only resets dx to 1
//    when the length is zero, leaving dy raw.
//  - Weapon/hitzone switches keep the original signed/unsigned
//    comparison mix; out-of-range hit dirs index anim ids raw
//    (hitDir + constant) exactly as the original does.
//
// CPed/CEntity/etc. stay opaque; fields are reached by DWARF offset
// and functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI unless
// they are DWARF members of CEventDamage itself.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External globals (original addresses in comments) ----
extern char g_Players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 g_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern float g_ThresholdDotProduct
    asm("_ZN23CPedAcquaintanceScanner23ms_fThresholdDotProductE");
extern char g_ComboData[] asm("_ZN16CTaskSimpleFight12m_aComboDataE");
extern uint8 g_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern uint32 g_TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv");
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* CPedType__PoliceDontCare(int32)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
void* CWanted__RegisterCrime(void*, int32, const Vec3*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
void* CWeaponInfo__GetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* CPedGroups__AreInSameGroup(void*, void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void* CTaskManager__GetActiveTask(void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* CTaskManager__FindActiveTaskByType(void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* CTaskManager__GetSimplestActiveTask(void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
float CPedIntelligence__CanSeeEntityWithLights(void*, void*, bool)
    asm("_ZNK16CPedIntelligence22CanSeeEntityWithLightsEPK7CEntityb");
void* CPedIntelligence__GetTaskJetPack(void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* CPedIntelligence__GetTaskFighting(void*)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* CPedIntelligence__GetTaskUseGun(void*)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void* CPhysical__CanPhysicalBeDamaged(void*, int32, void*)
    asm("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh");
void* CPhysical__ApplyMoveForce(void*, Vec3)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void* CVector__Normalise(Vec3*) asm("_ZN7CVector9NormaliseEv");
float CStats__GetFatAndMuscleModifier(int32)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void* RpAnimBlendClumpGetFirstAssociation(void*, uint32)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
void* CPed__RemoveBodyPart(void*, int32, uint8)
    asm("_ZN4CPed14RemoveBodyPartEia");
void* CPed__GetBonePosition(void*, Vec3*, uint32, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void* CPedGroupMembership__GetMember(void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* CEventHandlerHistory__GetCurrentEvent(void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");

} // namespace ext

namespace {

using ext::Vec3;

template <typename T>
T& field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

// CEntity type tag: low 3 bits of byte 0x5A (2 = vehicle, 3 = ped,
// 4 = object; TERAMATI usage).
int entityType(const void* entity) {
    return field<uint8>(entity, 0x5A) & 7;
}

// CPlaceable position: matrix translation at +0x30 when a matrix is
// present ([entity+0x18]), else the inline position at +0x08.
const Vec3* entityPos(const void* entity) {
    const char* matrix = field<const char*>(entity, 0x18);
    const char* base = static_cast<const char*>(entity);
    return reinterpret_cast<const Vec3*>(matrix ? matrix + 0x30
                                                : base + 0x8);
}

template <typename R, typename... Args>
R vcall(void* obj, int slot, Args... args) {
    using Fn = R (*)(void*, Args...);
    void** vtbl = field<void**>(obj, 0);
    return reinterpret_cast<Fn>(vtbl[slot])(obj, args...);
}

// Task vtable slot 5 = GetTaskType, slot 7 = MakeAbortable
// (TERAMATI call sites).
int32 taskType(void* task) {
    return vcall<int32>(task, 5);
}
bool taskMakeAbortable(void* task, CPed* ped, const CEventDamage* event) {
    return vcall<bool>(task, 7, static_cast<void*>(ped), true,
                       static_cast<const void*>(event));
}

// Weapon bit masks (TERAMATI immediates). The original bounds the
// weapon with an unsigned compare before shifting.
bool weaponInMask(int32 weapon, uint32 limit, uint64 mask) {
    return static_cast<uint32>(weapon) <= limit &&
           ((mask >> weapon) & 1) != 0;
}
// Weapons 0..15 and 46.
constexpr uint64 kMaskMelee = 0x000040000000FFFFULL;
// Weapons 24,25,26,27,30,31,33,34,38.
constexpr uint64 kMaskBodyPart = (1ULL << 24) | (1ULL << 25) |
                                 (1ULL << 26) | (1ULL << 27) |
                                 (1ULL << 30) | (1ULL << 31) |
                                 (1ULL << 33) | (1ULL << 34) |
                                 (1ULL << 38);
// Weapons 16,35,36,51.
constexpr uint64 kMaskExplosive = (1ULL << 16) | (1ULL << 35) |
                                  (1ULL << 36) | (1ULL << 51);
// Weapons 22..34, 38, 52 (headshot, limit 52).
constexpr uint64 kMaskHeadShot = 0x0010004000000000ULL |
                                 (0x1FFFULL << 22);
// Weapons 0,1,14,46 (limit 46).
constexpr uint64 kMaskCheat = 0x0000400000004003ULL;

// Hitzone 5..9 -> body part (TERAMATI rodata table 0x7449E0).
constexpr int32 kBodyPartForHitZone[5] = {3, 4, 7, 8, 2};
// Random body part table (TERAMATI rodata 0x7449B8).
constexpr int32 kRandomBodyPart[5] = {3, 8, 2, 4, 7};

int32 randomBodyPart() {
    float f = static_cast<float>(std::rand() & 0xFFFF) *
              (1.0f / 65536.0f) * 5.0f;
    return kRandomBodyPart[static_cast<int32>(f)];
}

// Shared tail of ComputeDeathAnim/ComputeDamageAnim: apply the 2D
// knockback force away from the inflictor. `force` is already
// signed by the caller (death: -5 * multiplier, damage: -s8).
// The ped matrix/inflictor dereferences are unchecked in the
// original; dx alone is reset when the length is zero.
void applyDamageForce(CPed* ped, CEntity* inflictor, float force) {
    const Vec3* from = entityPos(inflictor);
    const Vec3* to = entityPos(ped);
    float dx = from->x - to->x;
    float dy = from->y - to->y;
    float len2 = dx * dx + dy * dy;
    if (len2 > 0.0f) {
        float inv = 1.0f / __builtin_sqrtf(len2);
        dx *= inv;
        dy *= inv;
    } else {
        dx = 1.0f;
    }
    field<uint64>(ped, 0x584) &= ~uint64(3);
    ext::CPhysical__ApplyMoveForce(ped, Vec3{force * dx, force * dy,
                                             5.0f});
}

} // namespace

CEventDamage::CEventDamage(CEntity* inflictor, uint32 damageTime,
                           eWeaponType weaponUsed,
                           ePedPieceTypes hitZone, uint8 pedHitDir,
                           bool jumpedOutOfMovingCar,
                           bool witnessedInVehicle) {
    m_pInflictor = inflictor;
    m_nDamageTime = damageTime;
    m_eWeaponUsed = weaponUsed;
    m_eHitZone = hitZone;
    m_iPedHitDir = pedHitDir;
    m_bJumpedOutOfMovingCar = jumpedOutOfMovingCar;
    m_bFallDown = false;
    m_bAnimAdded = false;
    m_bWitnessedInVehicle = witnessedInVehicle;
    m_bStealthMode = false;
    m_nAnimGroup = static_cast<AssocGroupId>(0);
    m_nAnimId = static_cast<AnimationId>(191); // ANIM_STD_NUM sentinel
    m_fAnimBlendSpeed = 8.0f;
    m_fAnimPlaySpeed = 1.0f;
    m_pedDamageResponse = CPedDamageResponse{};
    if (m_pInflictor)
        ext::CEntity__RegisterReference(m_pInflictor, &m_pInflictor);
    m_bWitnessedInVehicle = true; // quirk: unconditional
}

CEventDamage::CEventDamage(const CEventDamage& other) {
    m_pedDamageResponse = CPedDamageResponse{};
    From(other);
}

CEventDamage::~CEventDamage() {
    if (m_pInflictor)
        ext::CEntity__CleanUpOldReference(m_pInflictor, &m_pInflictor);
}

void CEventDamage::From(const CEventDamage& other) {
    // Quirk: the old inflictor reference is not cleaned up.
    m_pInflictor = other.m_pInflictor;
    if (m_pInflictor)
        ext::CEntity__RegisterReference(m_pInflictor, &m_pInflictor);
    m_nDamageTime = other.m_nDamageTime;
    m_eWeaponUsed = other.m_eWeaponUsed;
    m_eHitZone = other.m_eHitZone;
    m_iPedHitDir = other.m_iPedHitDir;
    m_bJumpedOutOfMovingCar = other.m_bJumpedOutOfMovingCar;
    m_pedDamageResponse = other.m_pedDamageResponse;
    m_nAnimGroup = other.m_nAnimGroup;
    m_nAnimId = other.m_nAnimId;
    m_fAnimBlendSpeed = other.m_fAnimBlendSpeed;
    m_fAnimPlaySpeed = other.m_fAnimPlaySpeed;
    m_bAnimAdded = other.m_bAnimAdded;
    m_bFallDown = other.m_bFallDown;
    m_bWitnessedInVehicle = other.m_bWitnessedInVehicle;
    m_bStealthMode = other.m_bStealthMode;
}

CEventDamage& CEventDamage::operator=(const CEventDamage& other) {
    From(other);
    return *this;
}

CEvent* CEventDamage::CloneEditable() const {
    CEventDamage* clone = new CEventDamage(*this);
    // Quirk: redundant re-copy, already done by From above.
    clone->m_nAnimId = m_nAnimId;
    clone->m_bStealthMode = m_bStealthMode;
    return clone;
}

int32 CEventDamage::GetEventType() const {
    return 9;
}

int32 CEventDamage::GetEventPriority() const {
    return 65;
}

int32 CEventDamage::GetLifeTime() const {
    return 0;
}

float CEventDamage::GetLocalSoundLevel() const {
    return 55.0f;
}

bool CEventDamage::CanBeInterruptedBySameEvent() const {
    return true;
}

CEntity* CEventDamage::GetSourceEntity() const {
    CEntity* inflictor = m_pInflictor;
    if (inflictor && entityType(inflictor) == 2) {
        // Vehicle driver at +0x5A0 (INFERENSI name).
        CEntity* driver = field<CEntity*>(inflictor, 0x5A0);
        if (driver)
            return driver;
    }
    return inflictor;
}

bool CEventDamage::IsCriminalEvent() const {
    CEntity* inflictor = m_pInflictor;
    if (!inflictor)
        return false;
    if (entityType(inflictor) == 3 && truthy(ext::CPed__IsPlayer(inflictor)))
        return true;
    if (entityType(inflictor) == 2) {
        void* driver = field<void*>(inflictor, 0x5A0);
        return driver == ext::FindPlayerPed(-1);
    }
    return false;
}

void CEventDamage::ReportCriminalEvent(CPed* ped) const {
    if (!IsCriminalEvent())
        return;
    if (!m_pInflictor)
        return;
    int32 pedType = field<int32>(ped, 0x720);
    bool dontCare =
        truthy(ext::CPedType__PoliceDontCare(pedType));
    int32 weapon = m_eWeaponUsed;
    int32 crime;
    if (weapon <= 9)
        crime = pedType == 6 ? 3 : 2;
    else if (weapon <= 41)
        crime = pedType == 6 ? 5 : 4;
    else if (static_cast<uint32>(weapon - 49) <= 1)
        crime = pedType == 6 ? 11 : 10;
    else
        return;
    ext::CWanted__RegisterCrime(ext::FindPlayerWanted(-1), crime,
                                entityPos(m_pInflictor), ped,
                                dontCare);
}

bool CEventDamage::DoInformVehicleOccupants(CPed* /*ped*/) const {
    if (!GetSourceEntity())
        return false;
    return m_eWeaponUsed != 53; // WEAPONTYPE_DROWNING
}

bool CEventDamage::IsSameEventForAI(CEventDamage* other) {
    return m_pInflictor == other->m_pInflictor &&
           m_eWeaponUsed == other->m_eWeaponUsed;
}

bool CEventDamage::AffectsPed(CPed* ped) const {
    // Cached-response shortcut, byte-exact (see header quirk note).
    if (m_pedDamageResponse.m_bDamageCalculated &&
        !m_pedDamageResponse.m_bAffectsPed)
        return true;
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    if (ext::FindPlayerPed(-1) == ped) {
        void* playerData = field<void*>(ped, 0x540);
        if (!(field<uint8>(playerData, 0x48) & 0x10))
            return false;
    }
    if (m_eWeaponUsed == 53 && !(field<uint8>(ped, 0x58A) & 0x10))
        return false;
    if (ext::FindPlayerPed(-1) == ped) {
        CEntity* inflictor = m_pInflictor;
        if (inflictor && entityType(inflictor) == 3 &&
            field<int32>(inflictor, 0x720) == 8 && m_eWeaponUsed >= 16) {
            void* task = ext::CTaskManager__FindActiveTaskByType(
                static_cast<char*>(field<void*>(inflictor, 0x538)) + 8,
                1000);
            if (!task)
                return false;
            if (field<void*>(task, 0x20) != ped)
                return false;
        }
    }
    if (ext::FindPlayerPed(-1) == ped) {
        char* playerInfo = ext::g_Players +
                           ext::g_PlayerInFocus * 0x1D8;
        if (field<uint8>(playerInfo, 0x18A) &&
            (m_eWeaponUsed == 18 || m_eWeaponUsed == 37))
            return false;
    }
    if (field<uint8>(ped, 0x66) & 0x40) {
        if (GetSourceEntity() != ext::FindPlayerPed(-1) &&
            m_eWeaponUsed != 51 && m_eWeaponUsed != 53 &&
            field<float>(ped, 0x6AC) > 0.0f)
            return false;
    }
    if (field<uint8>(ped, 0x590) & 1) {
        void* weaponInfo =
            ext::CWeaponInfo__GetWeaponInfo(m_eWeaponUsed, 1);
        if (field<int32>(weaponInfo, 0) == 1 &&
            static_cast<uint32>(m_eHitZone - 3) < 2)
            return false;
    }
    if (!m_bWitnessedFirstHand) {
        CEntity* inflictor = m_pInflictor;
        if (m_eWeaponUsed == 23) {
            if (!inflictor || entityType(inflictor) != 3 ||
                !m_bWitnessedInVehicle ||
                !(field<uint8>(ped, 0x585) & 1))
                return false;
            goto inflictorPedCheck;
        }
        if (!inflictor)
            goto physicalCheck;
    inflictorPedCheck:
        if (entityType(inflictor) == 3) {
            void* intelligence = field<void*>(inflictor, 0x538);
            void* active =
                ext::CTaskManager__GetActiveTask(
                    static_cast<char*>(intelligence) + 8);
            if (active) {
                void* active2 = ext::CTaskManager__GetActiveTask(
                    static_cast<char*>(intelligence) + 8);
                if (taskType(active2) == 0x403) {
                    const Vec3* from = entityPos(inflictor);
                    const Vec3* to = entityPos(ped);
                    Vec3 diff{from->x - to->x, from->y - to->y,
                              from->z - to->z};
                    ext::CVector__Normalise(&diff);
                    float see = ext::CPedIntelligence__CanSeeEntityWithLights(
                        field<void*>(ped, 0x538), inflictor, false);
                    if (see <= 0.0f)
                        return false;
                    // Ped matrix forward row, unchecked (quirk).
                    const float* fwd = reinterpret_cast<const float*>(
                        field<const char*>(ped, 0x18) + 0x10);
                    float dot = fwd[0] * diff.x + fwd[1] * diff.y +
                                fwd[2] * diff.z;
                    if (dot < ext::g_ThresholdDotProduct)
                        return false;
                }
            }
        }
    }
    {
        CEntity* inflictor = m_pInflictor;
        if (inflictor && entityType(inflictor) == 3 &&
            !truthy(ext::CPed__IsPlayer(inflictor)) &&
            truthy(ext::CPedGroups__AreInSameGroup(ped, inflictor)) &&
            m_eWeaponUsed != 51)
            return false;
    }
physicalCheck:
    bool canBeDamaged = truthy(ext::CPhysical__CanPhysicalBeDamaged(
        ped, m_eWeaponUsed, nullptr));
    if (m_eWeaponUsed != 54) // WEAPONTYPE_FALL
        return canBeDamaged;
    if (field<uint8>(ped, 0x66) & 0x10)
        return false;
    if (field<void*>(ped, 0x150))
        return false;
    if (field<float>(ped, 0x6AC) <= 0.0f)
        return canBeDamaged;
    return canBeDamaged &&
           !ext::CPedIntelligence__GetTaskJetPack(
               field<void*>(ped, 0x538));
}

bool CEventDamage::AffectsPedGroup(CPedGroup* group) const {
    if (m_eWeaponUsed == 23) // WEAPONTYPE_PISTOL_SILENCED
        return false;
    CEntity* inflictor = m_pInflictor;
    if (!inflictor || entityType(inflictor) != 3)
        return true;
    void* intelligence = field<void*>(inflictor, 0x538);
    if (!ext::CTaskManager__GetActiveTask(
            static_cast<char*>(intelligence) + 8))
        return true;
    void* active = ext::CTaskManager__GetActiveTask(
        static_cast<char*>(intelligence) + 8);
    if (taskType(active) != 0x403)
        return true;
    for (int32 i = 0; i < 8; ++i) {
        void* member = ext::CPedGroupMembership__GetMember(
            reinterpret_cast<char*>(group) + 0x10, i);
        if (!member)
            continue;
        const Vec3* from = entityPos(inflictor);
        const Vec3* to = entityPos(member);
        Vec3 diff{from->x - to->x, from->y - to->y, from->z - to->z};
        ext::CVector__Normalise(&diff);
        float see = ext::CPedIntelligence__CanSeeEntityWithLights(
            field<void*>(member, 0x538), inflictor, false);
        if (see <= 0.0f)
            continue;
        const float* fwd = reinterpret_cast<const float*>(
            field<const char*>(member, 0x18) + 0x10);
        float dot = fwd[0] * diff.x + fwd[1] * diff.y + fwd[2] * diff.z;
        if (dot > ext::g_ThresholdDotProduct)
            return true;
    }
    return false;
}

bool CEventDamage::TakesPriorityOver(const CEvent& other) const {
    int32 otherType = other.GetEventType();
    if ((otherType == 66 || otherType == 58 || otherType == 8) &&
        m_pedDamageResponse.m_bKilled && m_bWitnessedFirstHand)
        return true;
    CEntity* inflictor = m_pInflictor;
    if (inflictor && entityType(inflictor) == 3 &&
        truthy(ext::CPed__IsPlayer(inflictor))) {
        if (otherType == 9) {
            if (other.GetSourceEntity() != inflictor)
                return true;
            if (m_pedDamageResponse.m_bKilled && m_bWitnessedFirstHand)
                return true;
        }
    } else if (otherType == 9) {
        if (GetSourceEntity() != other.GetSourceEntity())
            return true;
    }
    return GetEventPriority() >= other.GetEventPriority();
}

void CEventDamage::ProcessDamage(CPed* ped) const {
    int32 weapon = m_eWeaponUsed;
    int32 bodyPart;
    if (weaponInMask(weapon, 51, kMaskMelee)) {
        if (!m_pedDamageResponse.m_bInstantKill)
            return;
        bodyPart = 2;
    } else if (weaponInMask(weapon, 51, kMaskBodyPart)) {
        if (!m_pedDamageResponse.m_bInstantKill)
            return;
        if (static_cast<uint32>(m_eHitZone - 5) >= 5)
            return;
        bodyPart = kBodyPartForHitZone[m_eHitZone - 5];
    } else if (weaponInMask(weapon, 51, kMaskExplosive)) {
        if (!m_pedDamageResponse.m_bInstantKill)
            return;
        bodyPart = randomBodyPart();
    } else {
        return;
    }
    ext::CPed__RemoveBodyPart(ped, bodyPart, m_iPedHitDir);
}

void CEventDamage::ComputeBodyPartToRemove(int32& bodyPart) const {
    bodyPart = 0;
    int32 weapon = m_eWeaponUsed;
    if (weaponInMask(weapon, 51, kMaskMelee)) {
        if (m_pedDamageResponse.m_bInstantKill)
            bodyPart = 2;
    } else if (weaponInMask(weapon, 51, kMaskBodyPart)) {
        if (m_pedDamageResponse.m_bInstantKill &&
            static_cast<uint32>(m_eHitZone - 5) <= 4)
            bodyPart = kBodyPartForHitZone[m_eHitZone - 5];
    } else if (weaponInMask(weapon, 51, kMaskExplosive)) {
        if (m_pedDamageResponse.m_bInstantKill)
            bodyPart = randomBodyPart();
    }
}

void CEventDamage::ComputeHeadShot(bool& headShot) const {
    headShot = false;
    int32 weapon = m_eWeaponUsed;
    if (weaponInMask(weapon, 52, kMaskMelee)) {
        if (m_pedDamageResponse.m_bInstantKill)
            headShot = true;
    } else if (weaponInMask(weapon, 52, kMaskHeadShot)) {
        if (m_pedDamageResponse.m_bInstantKill && m_eHitZone == 9)
            headShot = true;
    }
}

void CEventDamage::ComputeDeathAnim(CPed* ped, bool abortActiveTask) {
    m_nAnimGroup = static_cast<AssocGroupId>(0);
    m_nAnimId = static_cast<AnimationId>(15);
    m_fAnimBlendSpeed = 4.0f;
    m_fAnimPlaySpeed = 1.0f;
    if (field<uint8>(ped, 0x585) & 1) {
        m_nAnimId = static_cast<AnimationId>(191);
        return;
    }
    void* intelligence = field<void*>(ped, 0x538);
    if (abortActiveTask &&
        ext::CTaskManager__GetActiveTask(
            static_cast<char*>(intelligence) + 8)) {
        void* active = ext::CTaskManager__GetActiveTask(
            static_cast<char*>(intelligence) + 8);
        if (!taskMakeAbortable(active, ped, this)) {
            m_nAnimId = static_cast<AnimationId>(191);
            return;
        }
    }
    int32 weapon = m_eWeaponUsed;
    if (weapon == 53) {
        m_nAnimId = static_cast<AnimationId>(140);
        return;
    }
    if ((field<uint8>(ped, 0x65) & 1) &&
        !(field<uint8>(ped, 0x584) & 1)) {
        m_nAnimId = static_cast<AnimationId>(140);
        return;
    }
    void* fightTask = nullptr;
    if (m_pInflictor && entityType(m_pInflictor) == 3)
        fightTask = ext::CPedIntelligence__GetTaskFighting(
            field<void*>(m_pInflictor, 0x538));
    Vec3 bone{0.0f, 0.0f, 0.0f};
    ext::CPed__GetBonePosition(ped, &bone, 5, false);
    if (bone.z < entityPos(ped)->z + -0.2f) {
        void* simplest = ext::CTaskManager__GetSimplestActiveTask(
            static_cast<char*>(intelligence) + 8);
        if (simplest) {
            // Orig re-reads simplest before each type check
            // (0x445648/0x445658/0x445678, TERAMATI).
            simplest = ext::CTaskManager__GetSimplestActiveTask(
                static_cast<char*>(intelligence) + 8);
            int32 type = taskType(simplest);
            if (type != 207) {
                simplest = ext::CTaskManager__GetSimplestActiveTask(
                    static_cast<char*>(intelligence) + 8);
                type = taskType(simplest);
            }
            if (type == 207 || type == 205) {
                m_bFallDown = true;
                m_nAnimId = static_cast<AnimationId>(
                    ext::RpAnimBlendClumpGetFirstAssociation(
                        field<void*>(ped, 0x20), 0x800)
                        ? 39
                        : 36);
                return;
            }
        }
    }
    float force = 0.0f;
    int32 hitDir = m_iPedHitDir;
    bool instantKill = m_pedDamageResponse.m_bInstantKill;
    if (fightTask && hitDir == 0) {
        int32 a = field<int8>(fightTask, 0x38);
        int32 b = field<int8>(fightTask, 0x39);
        if (b <= 2 && a >= 4) {
            char* combo = ext::g_ComboData + (a - 4) * 0x88;
            if (field<uint16>(combo, 0x84) & (0x10u << (b & 31))) {
                m_nAnimGroup =
                    static_cast<AssocGroupId>(field<int32>(combo, 0));
                m_nAnimId = static_cast<AnimationId>(b + 219);
                m_fAnimBlendSpeed = 16.0f;
                force = 1.0f;
                goto tail;
            }
        }
    }
    if (static_cast<uint32>(weapon) <= 54) {
        auto meleeAnim = [&](float f) {
            force = f;
            if (instantKill) {
                force = 0.0f;
                m_nAnimId = static_cast<AnimationId>(19);
            } else if (static_cast<uint32>(hitDir) <= 3) {
                m_nAnimId = static_cast<AnimationId>(24 + hitDir);
            }
            if (m_pInflictor && entityType(m_pInflictor) == 3) {
                void* playerData = field<void*>(m_pInflictor, 0x540);
                if (playerData) {
                    if (field<uint8>(playerData, 0x48) & 2)
                        force *= 5.0f;
                    else
                        force *=
                            ext::CStats__GetFatAndMuscleModifier(4);
                }
            }
        };
        auto gunAnim = [&](float f) {
            if (instantKill) {
                m_nAnimId = static_cast<AnimationId>(15);
            } else {
                force = f;
                if (static_cast<uint32>(hitDir) <= 3)
                    m_nAnimId = static_cast<AnimationId>(24 + hitDir);
            }
        };
        switch (weapon) {
        case 0: case 1: case 3: case 9: case 46:
            meleeAnim(0.5f);
            break;
        case 2: case 5: case 6: case 7: case 8: case 10:
            meleeAnim(1.5f);
            break;
        case 4: case 11: case 12: case 13: case 14: case 15:
            meleeAnim(0.0f);
            break;
        case 16: case 35: case 36: case 39: case 51:
            if (static_cast<uint32>(hitDir) <= 3)
                m_nAnimId = static_cast<AnimationId>(24 + hitDir);
            break;
        case 17: case 18: case 37: case 41: case 42:
        case 22: case 23: case 28: case 29: case 32: case 33:
        case 52:
            m_nAnimId = static_cast<AnimationId>(15);
            break;
        case 30: case 31:
            gunAnim(0.5f);
            break;
        case 24:
            gunAnim(1.0f);
            break;
        case 25: case 26: case 27: case 38:
            gunAnim(2.0f);
            break;
        case 49: case 50:
            if (static_cast<uint32>(hitDir) <= 3) {
                int32 animId;
                switch (hitDir) {
                case 0:
                    animId = m_eHitZone == 5 ? 22
                             : m_eHitZone == 6 ? 23 : 26;
                    break;
                case 1:
                    animId = 25;
                    break;
                case 2:
                    animId = m_eHitZone == 5 ? 22
                             : m_eHitZone == 6 ? 23 : 24;
                    break;
                default:
                    animId = 27;
                    break;
                }
                m_nAnimId = static_cast<AnimationId>(animId);
            }
            break;
        case 53: // unreachable: handled above, kept for parity
            m_nAnimId = static_cast<AnimationId>(140);
            break;
        case 54:
            m_nAnimId = static_cast<AnimationId>(17);
            break;
        default:
            break;
        }
    }
tail:
    if (ext::g_CheatsActive[0x4B] &&
        weaponInMask(weapon, 46, kMaskCheat))
        force *= 20.0f;
    if (force <= 0.0f || !m_pInflictor)
        return;
    applyDamageForce(ped, m_pInflictor, force * -5.0f);
}

void CEventDamage::ComputeDamageAnim(CPed* ped, bool abortActiveTask) {
    int32 weapon = m_eWeaponUsed;
    if ((field<uint64>(ped, 0x584) & 0x100) &&
        field<void*>(ped, 0x708)) {
        void* weaponInfo = ext::CWeaponInfo__GetWeaponInfo(weapon, 1);
        bool checkDamage = field<int32>(weaponInfo, 0) != 0 ||
                           weaponInMask(weapon, 46, kMaskCheat);
        if (!checkDamage || field<int16>(weaponInfo, 0x22) >= 0x33)
            m_bFallDown = true;
        m_nAnimId = static_cast<AnimationId>(191);
        return;
    }
    int32 pedField550 = field<int32>(ped, 0x550);
    bool heavyWeapon = (weapon == 24 || weapon == 25 || weapon == 26 ||
                        weapon == 27 || weapon == 33) &&
                       !(field<uint64>(ped, 0x58C) & 0x400000000ULL);
    float statMod = 1.0f;
    void* fightTask = nullptr;
    void* useGunTask = nullptr;
    if (m_pInflictor && entityType(m_pInflictor) == 3) {
        void* inflictorIntel = field<void*>(m_pInflictor, 0x538);
        fightTask = ext::CPedIntelligence__GetTaskFighting(inflictorIntel);
        if (!fightTask)
            useGunTask =
                ext::CPedIntelligence__GetTaskUseGun(inflictorIntel);
        void* playerData = field<void*>(m_pInflictor, 0x540);
        if (playerData) {
            if (field<uint8>(playerData, 0x48) & 2)
                statMod = 2.0f;
            else
                statMod = ext::CStats__GetFatAndMuscleModifier(4) *
                              0.5f +
                          0.5f;
        }
    }
    void* intelligence = field<void*>(ped, 0x538);
    Vec3 bone{0.0f, 0.0f, 0.0f};
    ext::CPed__GetBonePosition(ped, &bone, 5, false);
    void* simplest = ext::CTaskManager__GetSimplestActiveTask(
        static_cast<char*>(intelligence) + 8);
    float force = 0.0f;
    bool done = false;
    int32 hitDir = m_iPedHitDir;
    if (bone.z < entityPos(ped)->z) {
        bool isPlayer = truthy(ext::CPed__IsPlayer(ped));
        if (simplest && !isPlayer) {
            int32 type = taskType(simplest);
            if (type != 207)
                type = taskType(simplest);
            if (type == 207 || type == 205) {
                m_bFallDown = true;
                m_nAnimId = static_cast<AnimationId>(
                    ext::RpAnimBlendClumpGetFirstAssociation(
                        field<void*>(ped, 0x20), 0x800)
                        ? 39
                        : 36);
                goto animSelect;
            }
        }
    }
    if (m_eHitZone == 3) {
        int32 fallCheck = 0;
        if (useGunTask && field<uint8>(useGunTask, 0x18) == 5) {
            done = hitDir != 0;
            fallCheck = done && !truthy(ext::CPed__IsPlayer(ped));
        } else if (heavyWeapon) {
            done = true;
            fallCheck = !truthy(ext::CPed__IsPlayer(ped));
        }
        bool pedFlags = (field<uint64>(ped, 0x584) & 0x4000000ULL) ||
                        (field<uint64>(ped, 0x58C) & 0x400000000ULL);
        if (!pedFlags && !field<void*>(ped, 0x150) && fallCheck &&
            m_pInflictor) {
            force = 5.0f;
            m_bFallDown = true;
            goto animSelect;
        }
        if (weapon <= 8 && field<float>(ped, 0x6AC) < 15.0f) {
            force = statMod * 5.0f;
            m_bFallDown = true;
            goto animSelect;
        }
        if (weapon == 54 && m_pInflictor &&
            entityType(m_pInflictor) == 4) {
            m_bFallDown = true;
            goto animSelect;
        }
        if (fightTask && field<uint8>(fightTask, 0x39) == 4 &&
            !truthy(ext::CPed__IsPlayer(ped)) &&
            field<int32>(ped, 0x550) >= 5)
            m_bFallDown = true;
    }
animSelect:
    if (m_bFallDown) {
        done = false;
        if (fightTask && hitDir == 0) {
            int32 a = field<int8>(fightTask, 0x38);
            int32 b = field<int8>(fightTask, 0x39);
            int32 idx = a < 4 ? 0 : a - 4;
            uint16 comboFlags = field<uint16>(
                ext::g_ComboData + idx * 0x88, 0x84);
            if (comboFlags & (0x10u << (b & 31))) {
                hitDir = 0;
                goto notFallDown;
            }
            if (b <= 2 && (comboFlags & (0x1000u << (b & 31)))) {
                hitDir = 0;
                goto notFallDown;
            }
        }
        goto finish;
    }
notFallDown:
    m_bFallDown = false;
    if (fightTask && hitDir == 0) {
        int32 a = field<int8>(fightTask, 0x38);
        int32 b = field<int8>(fightTask, 0x39);
        if (a >= 4 && b <= 2) {
            char* combo = ext::g_ComboData + (a - 4) * 0x88;
            m_nAnimGroup =
                static_cast<AssocGroupId>(field<int32>(combo, 0));
            m_nAnimId = static_cast<AnimationId>(b + 219);
            m_fAnimBlendSpeed = 16.0f;
            if (field<uint16>(combo, 0x84) & (0x10u << (b & 31)))
                m_bFallDown = true;
            done = true;
            goto finish;
        }
    }
    if (useGunTask && hitDir == 0 &&
        field<uint8>(useGunTask, 0x18) == 5) {
        m_nAnimGroup =
            static_cast<AssocGroupId>(field<int32>(ext::g_ComboData, 0));
        m_nAnimId = static_cast<AnimationId>(220);
        m_fAnimBlendSpeed = 16.0f;
        done = true;
        goto finish;
    }
    if (static_cast<uint32>(weapon - 22) <= 11) {
        if (heavyWeapon && !truthy(ext::CPed__IsPlayer(ped)))
            goto playerTimer;
        if (!truthy(ext::CPed__IsPlayer(ped))) {
            if (pedField550 > 1)
                goto gunAnim;
            goto pedFlagsCheck;
        }
        if (pedField550 > 1 || heavyWeapon)
            goto gunAnim;
    pedFlagsCheck:
        if (!((field<uint64>(ped, 0x584) & 0x4000000ULL) ||
              (field<uint64>(ped, 0x58C) & 0x400000000ULL)))
            goto playerTimer;
    gunAnim:
        m_nAnimGroup = static_cast<AssocGroupId>(0);
        m_nAnimId = static_cast<AnimationId>(hitDir + 28);
        m_fAnimBlendSpeed = 8.0f;
        if (truthy(ext::CPed__IsPlayer(ped))) {
            void* playerData = field<void*>(ped, 0x540);
            if (ext::g_TimerMs > field<uint32>(playerData, 0x34) &&
                field<int32>(ped, 0x54C) != 50) {
                float add = weapon == 31 ? 2500.0f : 1500.0f;
                field<uint32>(playerData, 0x34) = static_cast<uint32>(
                    add + static_cast<float>(ext::g_TimerMs));
            } else {
                m_nAnimId = static_cast<AnimationId>(191);
            }
        }
        done = true;
        goto finish;
    }
playerTimer:
    if (truthy(ext::CPed__IsPlayer(ped)) && weapon >= 22) {
        void* playerData = field<void*>(ped, 0x540);
        if (ext::g_TimerMs > field<uint32>(playerData, 0x34)) {
            if (field<int32>(ped, 0x54C) != 50) {
                field<uint32>(playerData, 0x34) = static_cast<uint32>(
                    2500.0f + static_cast<float>(ext::g_TimerMs));
                goto weaponAnim;
            }
        }
        m_nAnimId = static_cast<AnimationId>(191);
        done = true;
        goto finish;
    }
weaponAnim:
    if (static_cast<uint32>(weapon - 22) > 25) {
        m_nAnimId = static_cast<AnimationId>(hitDir + 32);
        if (hitDir == 2) {
            if (weapon <= 15)
                m_nAnimId = static_cast<AnimationId>(40);
        } else if (hitDir == 0 &&
                   m_pedDamageResponse.m_fHealthLost +
                           m_pedDamageResponse.m_fArmourLost >
                       20.0f) {
            m_nAnimId = static_cast<AnimationId>(37);
        }
        done = true;
        goto finish;
    }
    {
        int32 currentAnim = -1;
        void* current = ext::CEventHandlerHistory__GetCurrentEvent(
            static_cast<char*>(intelligence) + 0x70);
        if (current && vcall<int32>(current, 2) == 9)
            currentAnim = field<int32>(current, 0x34);
        if (static_cast<uint32>(m_eHitZone - 3) > 5) {
            m_nAnimId = static_cast<AnimationId>(hitDir + 32);
            done = true;
            goto finish;
        }
        auto randomAnim = [&](int32 base) {
            done = true;
            do {
                float f = static_cast<float>(std::rand() & 0xFFFF) *
                          (1.0f / 65536.0f) * 3.0f;
                m_nAnimId =
                    static_cast<AnimationId>(base + static_cast<int32>(f));
            } while (m_nAnimId == currentAnim);
        };
        switch (m_eHitZone) {
        case 3:
        case 4: {
            static constexpr int32 kHitDirAnim[4] = {184, 185, 183,
                                                     186};
            if (static_cast<uint32>(static_cast<int8>(hitDir)) < 4)
                m_nAnimId =
                    static_cast<AnimationId>(kHitDirAnim[hitDir]);
            done = true;
            while (m_nAnimId == currentAnim) {
                float f = static_cast<float>(std::rand() & 0xFFFF) *
                          (1.0f / 65536.0f);
                m_nAnimId = static_cast<AnimationId>(
                    183 + static_cast<int32>(f * 4.0f));
            }
            break;
        }
        case 5:
            m_nAnimId = static_cast<AnimationId>(
                hitDir == 2 ? 171 : hitDir == 1 ? 173 : 172);
            if (m_nAnimId == currentAnim)
                randomAnim(171);
            else
                done = true;
            break;
        case 6:
            m_nAnimId = static_cast<AnimationId>(
                hitDir == 2 ? 174 : hitDir == 3 ? 176 : 175);
            if (m_nAnimId == currentAnim)
                randomAnim(174);
            else
                done = true;
            break;
        case 7:
            m_nAnimId = static_cast<AnimationId>(
                hitDir == 2 ? 177 : hitDir == 1 ? 179 : 178);
            if (m_nAnimId == currentAnim)
                randomAnim(177);
            else
                done = true;
            break;
        default: // 8
            m_nAnimId = static_cast<AnimationId>(
                hitDir == 2 ? 180 : hitDir == 3 ? 182 : 181);
            if (m_nAnimId == currentAnim)
                randomAnim(180);
            else
                done = true;
            break;
        }
    }
finish:
    if (abortActiveTask &&
        ext::CTaskManager__GetActiveTask(
            static_cast<char*>(intelligence) + 8)) {
        void* active = ext::CTaskManager__GetActiveTask(
            static_cast<char*>(intelligence) + 8);
        if (!taskMakeAbortable(active, ped, this)) {
            m_nAnimGroup = static_cast<AssocGroupId>(0);
            // Orig stores 0xC000000000 at +0x30: group 0,
            // anim 0xC0=192 (0x445F80, TERAMATI).
            m_nAnimId = static_cast<AnimationId>(192);
            m_bFallDown = false;
        }
    }
    if (done || !m_bFallDown)
        return;
    m_nAnimId = static_cast<AnimationId>(hitDir + 24);
    if (force <= 0.0f)
        return;
    // Inflictor dereference unchecked in the original (quirk).
    applyDamageForce(ped, m_pInflictor, -force);
}
