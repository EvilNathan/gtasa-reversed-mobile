// CCopPed reimplementation from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals whose headers cannot be included with
// Ped.h (stand-in CPed/CPhysical definitions) are asm-label
// free functions / variables carrying the original mangled
// name (original address in the trailing comment), the same
// pattern as PlayerPed.cpp.

#include "CopPed.h"

#include <cstdint>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// CStreaming::GetDefaultCopModel() 0x399684
EXT(int32, ExtGetDefaultCopModel,
    "_ZN10CStreaming18GetDefaultCopModelEv", ());
// CAEPedSpeechAudioEntity::Initialise(CEntity*)
EXT(void, ExtSpeechInitialise,
    "_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*));
// FindPlayerPed(int) 0x4EFAE0 / FindPlayerWanted(int) 0x4F0454
EXT(CPed*, ExtFindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(void*, ExtFindPlayerWanted, "_Z16FindPlayerWantedi", (int32));
// CWanted::RemovePursuitCop(CCopPed*) 0x506A80
EXT(void, ExtWantedRemovePursuitCop,
    "_ZN7CWanted16RemovePursuitCopEP7CCopPed", (void*, CCopPed*));
// CPedIntelligence::SetPedDecisionMakerType(int)
EXT(void, ExtSetPedDecisionMakerType,
    "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi",
    (void*, int32));
// CWeapon::Update(CPed*)
EXT(void, ExtWeaponUpdate, "_ZN7CWeapon6UpdateEP4CPed",
    (CWeapon*, CPed*));
// CCamera::GetGameCamPosition() 0x4B9D7C, TheCamera @ 0xBBA8D0
EXT(CVector*, ExtGetGameCamPosition,
    "_ZN7CCamera18GetGameCamPositionEv", (void*));
EXTV(unsigned char, ExtTheCamera[], "TheCamera");
// CWorld::ProcessLineOfSight(const CVector&, const CVector&,
// CColPoint&, CEntity*&, bool x8)
EXT(bool, ExtProcessLineOfSight,
    "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
    "RP7CEntitybbbbbbbb",
    (const CVector&, const CVector&, void*, CEntity*&, bool,
     bool, bool, bool, bool, bool, bool, bool));
// CTimer statics (Timer.h names TERAMATI)
EXTV(uint32, ExtTimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint32, ExtFrameCounter, "_ZN6CTimer14m_FrameCounterE");

// 0x594024
CCopPed::CCopPed(eCopType copType) : CPed(6) {
    m_CopType = copType;

    float armour;
    uint8 shootRate;
    uint8 accuracy;
    switch (copType) {
    case COPTYPE_SWAT:
    case COPTYPE_HELI_SWAT:
        SetModelIndex(285);
        GiveDelayedWeapon(WEAPONTYPE_MICRO_UZI, 1000);
        SetCurrentWeapon(WEAPONTYPE_MICRO_UZI);
        armour = 50.0f;
        accuracy = 68;
        shootRate = 70;
        break;
    case COPTYPE_FBI:
        SetModelIndex(286);
        GiveDelayedWeapon(WEAPONTYPE_MP5, 1000);
        SetCurrentWeapon(WEAPONTYPE_MP5);
        armour = 100.0f;
        accuracy = 76;
        shootRate = 60;
        break;
    case COPTYPE_ARMY:
        SetModelIndex(287);
        GiveDelayedWeapon(WEAPONTYPE_M4, 1000);
        SetCurrentWeapon(WEAPONTYPE_M4);
        armour = 100.0f;
        accuracy = 84;
        shootRate = 80;
        break;
    case COPTYPE_NORMAL:
    case COPTYPE_MOTORCYCLE:
    case COPTYPE_RURAL:
    default: {
        // Quirk (TERAMATI): COPTYPE_MIAMIVICE and any
        // out-of-range type share the default arm, which passes
        // the cop type itself as the model index. NORMAL uses
        // CStreaming::GetDefaultCopModel() instead.
        uint32 model;
        if (copType == COPTYPE_NORMAL)
            model = static_cast<uint32>(ExtGetDefaultCopModel());
        else if (copType == COPTYPE_MOTORCYCLE)
            model = 284;
        else if (copType == COPTYPE_RURAL)
            model = 283;
        else
            model = static_cast<uint32>(copType);
        SetModelIndex(model);
        GiveWeapon(WEAPONTYPE_NIGHTSTICK, 1000, true);
        GiveDelayedWeapon(WEAPONTYPE_PISTOL, 1000);
        m_nCurrentWeapon = 0;
        armour = 0.0f;
        accuracy = 60;
        shootRate = 30;
        break;
    }
    }

    m_nArmour = armour;
    m_nShootRate = shootRate;
    m_nShootingAccuracy = accuracy;
    m_bRoadBlockCop = false;
    m_bRemoveIfNonVisible = false;
    m_nAttackTimer = 0;
    m_nStuckCounter = 0;
    SetWeaponLockOnTarget(nullptr);
    ExtSpeechInitialise(&m_PedSpeechAudioEntity, this);
    // CPedIntelligence +0x170/+0x174 (PedIntelligence.h names
    // m_iMaxNumFriendsToInform / m_fMaxInformFriendDistance,
    // TERAMATI; Ped.h's stand-in keeps that tail opaque).
    unsigned char* intel =
        reinterpret_cast<unsigned char*>(m_pPedIntelligence);
    *reinterpret_cast<int32*>(intel + 0x170) = 8;
    *reinterpret_cast<float*>(intel + 0x174) = 60.0f;
    m_pPartner = nullptr;
    for (CPed*& criminal : m_aCriminalsImAfter)
        criminal = nullptr;
    m_bIAmDriver = false;
}

// 0x5941E8 (D0 0x5943F8 compiler-generated)
CCopPed::~CCopPed() {
    if (ExtFindPlayerPed(-1))
        ExtWantedRemovePursuitCop(ExtFindPlayerWanted(-1), this);
    if (m_pPartner)
        m_pPartner->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pPartner));
    ClearCriminalsToKill();
}

// 0x59424C
void CCopPed::ClearCriminalsToKill() {
    for (CPed*& criminal : m_aCriminalsImAfter) {
        if (!criminal)
            continue;
        criminal->DontUseSmallerRemovalRange =
            ExtTimeInMilliseconds;
        criminal->m_nPedFlags.bCullExtraFarAway = false;
        criminal->fRemoveRangeMultiplier = 1.0f;
        criminal->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&criminal));
        criminal = nullptr;
    }
}

// 0x594464
void CCopPed::ProcessControl() {
    // CWanted +0x2C is m_WantedLevel (Wanted.h, TERAMATI).
    void* wanted = ExtFindPlayerWanted(-1);
    if (*reinterpret_cast<int32*>(
            static_cast<unsigned char*>(wanted) + 0x2C) != 0 &&
        m_pPedIntelligence->m_iDecisionMakerType == 7) {
        ExtSetPedDecisionMakerType(m_pPedIntelligence, 1);
    }

    CPed::ProcessControl();

    if (m_nFlags.bWasPostponed)
        return;
    if (m_nPedState == PED_DEAD)
        return;
    ExtWeaponUpdate(GetWeapon(), this);
    if (m_nPedState == PED_DIE)
        return;
    if (m_pEntLockOnTarget) {
        // Speech id 220; its name is BELUM TERBUKTI.
        Say(220, 0, 1.0f, 0, 0, 0);
    }
    if (!m_bRemoveIfNonVisible)
        return;
    if (GetIsOnScreen()) {
        FlagToDestroyWhenNextProcessed();
        return;
    }
    if (((ExtFrameCounter + RandomSeed) & 0x1F) != 0x11)
        return;
    CVector* camPos = ExtGetGameCamPosition(ExtTheCamera);
    CVector pos = GetPosition();
    pos.z += 0.7f;
    // CColPoint is only written by the callee; the original
    // passes a stack slot and never reads it back.
    alignas(16) unsigned char colPoint[0x40];
    CEntity* hitEntity = nullptr;
    // Quirk (TERAMATI): the bool result is ignored; removal
    // happens when the line of sight hit an entity (occluded).
    ExtProcessLineOfSight(*camPos, pos, colPoint, hitEntity,
                          true, false, false, false, false,
                          false, false, false);
    if (hitEntity)
        FlagToDestroyWhenNextProcessed();
}

// 0x5945F8
void CCopPed::SetPartner(CCopPed* partner) {
    if (m_pPartner)
        m_pPartner->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pPartner));
    m_pPartner = partner;
    if (partner)
        partner->RegisterReference(
            reinterpret_cast<CEntity**>(&m_pPartner));
}

// 0x594648
int32 CCopPed::AddCriminalToKill(CPed* criminal) {
    if (!criminal || criminal->IsPlayer())
        return -1;
    int32 pedType = criminal->m_nPedType;
    // Ped types 6, 18, 19 are refused (mask 0xC0040 TERAMATI;
    // the type names are BELUM TERBUKTI here).
    if (static_cast<uint32>(pedType) <= 19 &&
        ((1u << pedType) & 0xC0040u) != 0)
        return -1;
    if (pedType > 23)
        return -1;
    if (criminal->CharCreatedBy == 2)
        return -1;

    for (CPed*& slot : m_aCriminalsImAfter) {
        if (slot && !(slot->m_nHealth > 0.0f)) {
            slot->CleanUpOldReference(
                reinterpret_cast<CEntity**>(&slot));
            slot = nullptr;
        }
    }
    if (!(criminal->m_nHealth > 0.0f))
        return -1;

    // Duplicate anywhere wins over an earlier empty slot
    // (TERAMATI from the unrolled search): the whole list is
    // scanned for the criminal before adding.
    int32 firstEmpty = -1;
    for (int32 i = 0; i < 5; i++) {
        if (m_aCriminalsImAfter[i] == criminal)
            return i;
        if (!m_aCriminalsImAfter[i] && firstEmpty == -1)
            firstEmpty = i;
    }
    if (firstEmpty == -1)
        return -1;

    m_aCriminalsImAfter[firstEmpty] = criminal;
    criminal->RegisterReference(reinterpret_cast<CEntity**>(
        &m_aCriminalsImAfter[firstEmpty]));
    criminal->DontUseSmallerRemovalRange =
        ExtTimeInMilliseconds + 300000;
    criminal->m_nPedFlags.bCullExtraFarAway = true;
    criminal->m_nPedFlags.bWantedByPolice = true;
    criminal->fRemoveRangeMultiplier = 0.3f;
    if (criminal->m_pMyVehicle) {
        // CVehicle fields at +0x618 (uint16) and +0x568
        // (bit 38); names BELUM TERBUKTI.
        unsigned char* vehicle = reinterpret_cast<unsigned char*>(
            criminal->m_pMyVehicle);
        *reinterpret_cast<uint16*>(vehicle + 0x618) = 0xFF;
        *reinterpret_cast<uint64*>(vehicle + 0x568) |=
            uint64(1) << 38;
    }
    if (m_pPartner)
        m_pPartner->AddCriminalToKill(criminal);
    return firstEmpty;
}

// 0x5948E8
void CCopPed::RemoveCriminalToKill(CPed* /*criminal*/,
                                   int32 index) {
    CPed*& slot = m_aCriminalsImAfter[index];
    if (slot) {
        slot->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&slot));
        slot = nullptr;
    }
}
