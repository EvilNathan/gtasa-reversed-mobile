#include "PedDamageResponseCalculator.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CPedDamageResponseCalculator reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x443B58..0x444628. Status: reversed, NOT yet verified on
// device.
//
// Quirks preserved (TERAMATI):
//  - ComputeDamageResponse early-outs on m_bDamageCalculated
//    without touching anything else; the invincible-debug check
//    happens after the response is already marked calculated /
//    affects-ped, so that response stays "calculated" with zero
//    damage.
//  - AccountForPedArmour is inlined into ComputeDamageResponse
//    in the original; the call below is the same body.
//  - The group-response CEventDamage is constructed on the stack
//    (inlined ctor/dtor in the original, same field values:
//    damageTime 0, hitDir 0, witnessedInVehicle = ped bInVehicle
//    then forced true by the ctor quirk).
//  - The final CPedGroupMembership::IsMember result is discarded,
//    and the player group is read via a fresh FindPlayerPed(-1),
//    not via m_pInflictor.
//  - ComputeWillKillPed with the bulletproof cheat active on the
//    player and weapon < 47 returns before writing healthLost /
//    killed (armour already accounted by the caller).
//  - The "intro1" script check scales raw damage by 0.77 in both
//    ComputeWillKillPed and AdjustPedDamage.
//  - ComputeWillForceDeath re-reads bNoCriticalHits after the
//    entry check already returned on it (dead unless IsPlayer
//    mutates it); the stealth-kill path calls GetTaskFighting()
//    up to three times and consumes rand() in the original order
//    (odd first rand returns true immediately, otherwise a second
//    rand()&7 must be 0).
//  - AdjustPedDamage's super-punch path jumps over its ped null
//    check (the ped was already dereferenced for health anyway).
//  - Weapon tests keep the original signed/unsigned comparison
//    mix and bit masks; bool externals are tested by bit 0 only,
//    CLocalisation::KillPeds by its low byte.
//
// CPed/CEntity/etc. stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals,
// like the other reversed classes. Field-name comments are
// INFERENSI (from the canonical headers) unless they are DWARF
// members of this class.

namespace ext {

// ---- External globals (original addresses in comments) ----
extern char g_Players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 g_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern uint32 g_TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 g_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern char* g_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
extern char g_PedGroups[] asm("_ZN10CPedGroups9ms_groupsE"); // stride 0x4A0
extern uint8 g_bDebugPlayerInvincible
    asm("_ZN10CPlayerPed22bDebugPlayerInvincibleE");

// ---- External functions (asm-labelled, original mangled names) ----
void* CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* CPlayerPed__AnnoyPlayerPed(void*, bool)
    asm("_ZN10CPlayerPed14AnnoyPlayerPedEb");
void* CEntity__RegisterReference(const void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CPlayerPed__MakeGroupRespondToPlayerTakingDamage(void*, const void*)
    asm("_ZN10CPlayerPed36MakeGroupRespondToPlayerTakingDamageERK12CEventDamage");
void* CPedGroupMembership__IsMember(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
void* CPedGroups__AreInSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
void* CPedIntelligence__AreFriends(const void*, const void*, const void*)
    asm("_ZN16CPedIntelligence10AreFriendsERK4CPedS2_");
void* CPed__Say(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
void* CLocalisation__KillPeds() asm("_ZN13CLocalisation8KillPedsEv");
void* CPedIntelligence__GetTaskFighting(const void*)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");

} // namespace ext

namespace {

template <typename T>
T& field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// Bool externals are tested by bit 0 of the return register.
bool bit0(void* p) { return (reinterpret_cast<uintptr_t>(p) & 1) != 0; }
bool isPlayer(const void* ped) { return bit0(ext::CPed__IsPlayer(ped)); }

// CEntity type tag: low 3 bits of byte 0x5A (3 = ped).
bool isPedEntity(const void* entity) {
    return (field<uint8>(entity, 0x5A) & 7) == 3;
}

// CPed fields (DWARF offsets).
float& pedHealth(void* ped) { return field<float>(ped, 0x6AC); }
float& pedArmour(void* ped) { return field<float>(ped, 0x6B4); }
bool pedInVehicle(const void* ped) { // CPedFlags bInVehicle, bit 8
    return (field<uint8>(ped, 0x585) & 1) != 0;
}
bool pedNoCriticalHits(const void* ped) { // word1 bit 12
    return (field<uint8>(ped, 0x589) & 0x10) != 0;
}

// CWorld::Players[PlayerInFocus] field (CPlayerInfo, stride 0x1D8).
template <typename T>
T& playerInfoField(int offset) {
    return field<T>(ext::g_Players + ext::g_PlayerInFocus * 0x1D8, offset);
}

bool intro1ScriptActive() {
    return ext::g_pActiveScripts &&
           std::strcmp(ext::g_pActiveScripts + 0x10, "intro1") == 0;
}

// Cheat indices (CCheat::eCheat, canonical Cheat.h).
constexpr int kCheatBulletproof = 69; // 0x45
constexpr int kCheatSuperPunch = 75;  // 0x4B

// Super-punch weapon mask, bits {14, 46, 48, 49} (TERAMATI).
bool superPunchWeapon(int32 weapon) {
    return static_cast<uint32>(weapon) <= 0x2Eu &&
           ((uint64{1} << weapon) & 0x0003400000004000ull) != 0;
}

} // namespace

float CPedDamageResponseCalculator::ms_fStealthKillDamage = 5555.55f;

CPedDamageResponseCalculator::CPedDamageResponseCalculator(
    const CEntity* inflictor, float rawDamage, eWeaponType weaponUsed,
    ePedPieceTypes hitZone, bool jumpedOutOfMovingCar)
    : m_pInflictor(inflictor), m_fRawDamage(rawDamage), m_eHitZone(hitZone),
      m_eWeaponUsed(weaponUsed),
      m_bJumpedOutOfMovingCar(jumpedOutOfMovingCar) {}

CPedDamageResponseCalculator::~CPedDamageResponseCalculator() = default;

void CPedDamageResponseCalculator::ComputeDamageResponse(
    CPed* ped, CPedDamageResponse& response, bool speak) {
    if (response.m_bDamageCalculated)
        return;
    response.m_fHealthLost = 0.0f;
    response.m_fArmourLost = 0.0f;
    response.m_bKilled = false;
    response.m_bInstantKill = false;
    response.m_bDamageCalculated = true;
    response.m_bAffectsPed = true;
    if (isPlayer(ped) && ext::g_bDebugPlayerInvincible)
        return;

    AccountForPedDamageStats(ped, response);
    AccountForPedArmour(ped, response); // inlined in the original
    ComputeWillKillPed(ped, response, speak);

    if (m_pInflictor &&
        (m_pInflictor == ext::FindPlayerPed(-1) ||
         m_pInflictor == ext::FindPlayerVehicle(-1, false)) &&
        static_cast<const void*>(m_pInflictor) != ped &&
        response.m_fHealthLost + response.m_fArmourLost > 3.0f)
        playerInfoField<int32>(0x17C) += 1; // HavocCaused

    if (ext::FindPlayerPed(-1) == ped)
        ext::CPlayerPed__AnnoyPlayerPed(ext::FindPlayerPed(-1), false);

    if (isPlayer(ped) && m_pInflictor && isPedEntity(m_pInflictor)) {
        CEventDamage event(const_cast<CEntity*>(m_pInflictor), 0,
                           m_eWeaponUsed, m_eHitZone, 0, false,
                           pedInVehicle(ped));
        ext::CPlayerPed__MakeGroupRespondToPlayerTakingDamage(ped, &event);
    }

    if (response.m_fHealthLost + response.m_fArmourLost <= 0.0f)
        return;

    if (!isPlayer(ped) && static_cast<uint32>(m_eWeaponUsed) <= 9u &&
        ((1u << m_eWeaponUsed) & 0x310u) != 0) // knife/bat/katana/chainsaw
        field<uint8>(ped, 0x8FF) = 200;         // BleedingFrames

    if (ext::FindPlayerPed(-1) == ped)
        playerInfoField<uint32>(0x120) = ext::g_TimerMs; // LastTimeEnergyLost

    field<int8>(ped, 0x93C) = static_cast<int8>(m_eWeaponUsed);
    if (!m_pInflictor)
        return;
    field<const CEntity*>(ped, 0x940) = m_pInflictor; // pLastDamageEntity
    ext::CEntity__RegisterReference(
        m_pInflictor, &field<const CEntity*>(ped, 0x940));
    field<uint32>(ped, 0x948) = ext::g_TimerMs; // LastDamagedTime

    if (!isPedEntity(m_pInflictor) || !isPlayer(m_pInflictor))
        return;
    const void* playerData =
        field<const void*>(ext::FindPlayerPed(-1), 0x540);
    const int32 group = field<int32>(playerData, 0x4C); // m_PlayerGroup
    ext::CPedGroupMembership__IsMember(
        ext::g_PedGroups + group * 0x4A0 + 0x10, ped); // result discarded
}

void CPedDamageResponseCalculator::AccountForPedDamageStats(
    CPed* ped, CPedDamageResponse& /*response*/) {
    const float rawOrig = m_fRawDamage;
    const float mult =
        isPlayer(ped)
            ? 0.33f
            : field<float>(field<const void*>(ped, 0x728), 0x2C);
    m_fRawDamage = mult * m_fRawDamage; // m_pPedStats->m_fDefendMult

    bool scaleDown = false;
    if (m_pInflictor && isPedEntity(m_pInflictor) && isPlayer(m_pInflictor)) {
        if (!bit0(ext::CPedGroups__AreInSameGroup(ped, m_pInflictor)))
            return;
        if (m_eWeaponUsed == 37 || m_eWeaponUsed == 51 || // flamethrower/explosion
            rawOrig == ms_fStealthKillDamage)
            return;
        scaleDown = true;
    } else {
        if (ped && isPlayer(ped) && m_pInflictor &&
            isPedEntity(m_pInflictor) &&
            bit0(ext::CPedIntelligence__AreFriends(
                field<const void*>(ped, 0x538), ped, m_pInflictor)))
            scaleDown = true;
        else if (m_pInflictor && isPedEntity(m_pInflictor) &&
                 field<uint8>(ped, 0x548) == 2 && // CharCreatedBy
                 isPlayer(ped) && m_eWeaponUsed != 37 &&
                 m_eWeaponUsed != 51)
            scaleDown = true;
    }
    if (scaleDown)
        m_fRawDamage = std::fmin(m_fRawDamage * 0.1f, 12.5f);
}

void CPedDamageResponseCalculator::AccountForPedArmour(
    CPed* ped, CPedDamageResponse& response) {
    if (pedArmour(ped) == 0.0f)
        return;
    // Drowning (53) / fall (54) bypass armour.
    if (static_cast<uint32>(m_eWeaponUsed - 0x35) < 2u)
        return;
    if (ext::FindPlayerPed(-1) == ped)
        playerInfoField<uint32>(0x124) = ext::g_TimerMs; // LastTimeArmourLost
    if (m_fRawDamage > pedArmour(ped)) {
        m_fRawDamage -= pedArmour(ped);
        response.m_fArmourLost = pedArmour(ped);
        pedArmour(ped) = 0.0f;
    } else {
        response.m_fArmourLost = m_fRawDamage;
        pedArmour(ped) -= m_fRawDamage;
        m_fRawDamage = 0.0f;
    }
}

void CPedDamageResponseCalculator::ComputeWillKillPed(
    CPed* ped, CPedDamageResponse& response, bool speak) {
    const float healthOrig = pedHealth(ped);
    if (ext::g_CheatsActive[kCheatBulletproof] && isPlayer(ped) &&
        m_eWeaponUsed < 47)
        return;

    response.m_bInstantKill = ComputeWillForceDeath(ped, response);
    if (ext::g_CheatsActive[kCheatSuperPunch] &&
        superPunchWeapon(m_eWeaponUsed))
        m_fRawDamage = pedHealth(ped);

    if (ext::FindPlayerPed(-1) == ped && intro1ScriptActive())
        m_fRawDamage *= 0.77f;

    if (response.m_bInstantKill) {
        response.m_bKilled = true;
        response.m_fHealthLost = pedHealth(ped);
        pedHealth(ped) = 0.0f;
        return;
    }

    if (m_eWeaponUsed == 54 && m_bJumpedOutOfMovingCar) { // fall
        response.m_bKilled = false;
        pedHealth(ped) = std::fmax(pedHealth(ped) - m_fRawDamage, 5.0f);
        response.m_fHealthLost = healthOrig - pedHealth(ped);
        if (speak)
            ext::CPed__Say(ped, 345, 0, 1.0f, 0, 0, 0);
        return;
    }

    if (pedHealth(ped) - m_fRawDamage < 1.0f) {
        response.m_bKilled = true;
        response.m_fHealthLost = pedHealth(ped);
        pedHealth(ped) = 0.0f;
        return;
    }
    response.m_bKilled = false;
    response.m_fHealthLost = m_fRawDamage;
    pedHealth(ped) -= m_fRawDamage;
    if (!speak)
        return;
    if (m_eWeaponUsed == 53) { // drowning
        ext::CPed__Say(ped, 357, 0, 1.0f, 0, 0, 0);
        return;
    }
    ext::FindPlayerPed(-1); // result unused (TERAMATI)
    if (m_fRawDamage < 5.0f && pedHealth(ped) > 10.0f)
        ext::CPed__Say(ped, 345, 0, 1.0f, 0, 0, 0);
    else
        ext::CPed__Say(ped, 344, 0, 1.0f, 0, 0, 0);
}

bool CPedDamageResponseCalculator::IsBleedingWeapon(CPed* ped) {
    if (isPlayer(ped))
        return false;
    const uint32 idx = static_cast<uint32>(m_eWeaponUsed - 4);
    if (idx > 5u)
        return false;
    return ((0x31u >> idx) & 1u) != 0; // knife / katana / chainsaw
}

void CPedDamageResponseCalculator::AdjustPedDamage(CPed* ped) {
    if (ext::g_CheatsActive[kCheatSuperPunch] &&
        superPunchWeapon(m_eWeaponUsed))
        m_fRawDamage = pedHealth(ped);
    else if (!ped)
        return;
    if (ext::FindPlayerPed(-1) == ped && intro1ScriptActive())
        m_fRawDamage *= 0.77f;
}

bool CPedDamageResponseCalculator::ComputeWillForceDeath(
    CPed* ped, CPedDamageResponse& /*response*/) {
    if (pedNoCriticalHits(ped))
        return false;
    if (static_cast<uint32>(m_eWeaponUsed) > 0x34u)
        return false;

    // Firearms: bits {22..34, 38, 52}.
    if (((uint64{1} << m_eWeaponUsed) & 0x00100047FFC00000ull) != 0) {
        int32 v;
        if (isPlayer(ped) || pedNoCriticalHits(ped))
            v = 1;
        else if (static_cast<uint32>(m_eWeaponUsed - 0x21) < 2u)
            v = 0; // country rifle / sniper rifle
        else
            v = std::rand() & 7;

        if (pedInVehicle(ped) && field<const void*>(ped, 0x708) &&
            !isPlayer(ped) && !pedNoCriticalHits(ped))
            return m_eHitZone == 9; // headshot

        if (!isPlayer(ped) && m_pInflictor && isPedEntity(m_pInflictor) &&
            isPlayer(m_pInflictor)) {
            const void* playerData =
                field<const void*>(m_pInflictor, 0x540);
            if (field<int32>(playerData, 0x8C) == 5 || v == 0)
                return m_eHitZone == 9;
            if ((field<uint16>(playerData, 0x48) & 8) == 0)
                return false;
            return m_eHitZone == 9;
        }
        if (v == 0)
            return m_eHitZone == 9;
        return false;
    }

    // Explosives: bits {16, 35, 36, 39, 51}.
    if (((uint64{1} << m_eWeaponUsed) & 0x0008009800010000ull) != 0) {
        if ((reinterpret_cast<uintptr_t>(ext::CLocalisation__KillPeds()) &
             0xFF) == 0)
            return false;
        if (isPlayer(ped) || pedInVehicle(ped))
            return false;
        return m_fRawDamage + 1.0f > pedHealth(ped);
    }

    if (m_eWeaponUsed != 8) // katana: stealth kill
        return false;
    if (!m_pInflictor || !isPedEntity(m_pInflictor) ||
        !isPlayer(m_pInflictor))
        return false;
    const void* intelligence = field<const void*>(m_pInflictor, 0x538);
    if (!ext::CPedIntelligence__GetTaskFighting(intelligence))
        return false;
    const void* task = ext::CPedIntelligence__GetTaskFighting(intelligence);
    if (field<uint8>(task, 0x38) != 11)
        return false;
    task = ext::CPedIntelligence__GetTaskFighting(intelligence);
    if (field<uint8>(task, 0x39) == 2 && (std::rand() & 1) != 0)
        return true;
    return (std::rand() & 7) == 0;
}
