// CPlayerPed reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals not yet reversed are asm-label free
// functions / variables carrying the original mangled name
// (original address in the trailing comment), so placeholder
// classes in other repo headers cannot collide with them.
// Fields of not-yet-reversed classes (CVehicle, CTask, CCamera,
// CPad, ...) are reached by raw offset with the offset noted;
// their names are BELUM TERBUKTI unless DWARF names them.
//
// Complex control flow (SetRealMoveAnim, ProcessControl,
// targeting) is transcribed with goto labels mirroring the
// disassembly block structure; that is deliberate, to keep
// quirk-for-quirk equivalence auditable against the listing.

#include "PlayerPed.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- CPlayerPedData full layout (player.h:48, size 0xD8,
// DWARF). Ped.h carries a partial copy; this local struct is
// the dedupe candidate. Flag bits at +0x48: DWARF bit_offset
// 0x1F..0x13 = LSB bits 0..12 in declaration order.
struct PlayerDataFull {
    void* m_Wanted;              // 0x00 CWanted*
    void* m_pClothes;            // 0x08
    void* m_ArrestingOfficer;    // 0x10
    CVector2D m_vecFightMovement; // 0x18
    float m_moveBlendRatio;      // 0x20
    float m_fSprintEnergy;       // 0x24
    float m_fSprintControlCounter; // 0x28
    int8 m_nChosenWeapon;        // 0x2C
    uint8 m_nCarDangerCounter;   // 0x2D
    uint8 pad2E[2];
    int32 m_nStandStillTimer;    // 0x30
    uint32 m_nHitAnimDelayTimer; // 0x34
    float m_fAttackButtonCounter; // 0x38
    uint8 pad3C[4];
    void* m_pDangerCar;          // 0x40 CAutomobile*
    uint32 m_flags;              // 0x48 (bits below)
    int32 m_PlayerGroup;         // 0x4C
    uint32 m_AdrenalineEndTime;  // 0x50
    uint8 m_nDrunkenness;        // 0x54
    uint8 m_bFadeDrunkenness;    // 0x55 Bool8
    uint8 m_nDrugLevel;          // 0x56
    uint8 m_nScriptLimitToGangSize; // 0x57
    float m_fBreath;             // 0x58
    int32 m_MeleeWeaponAnimReferenced;      // 0x5C AssocGroupId
    int32 m_MeleeWeaponAnimReferencedExtra; // 0x60
    float m_fFPSMoveHeading;     // 0x64
    float m_fLookPitch;          // 0x68
    float m_fSkateBoardSpeed;    // 0x6C
    float m_fSkateBoardLean;     // 0x70
    uint8 pad74[4];
    void* m_pSpecialAtomic;      // 0x78
    float m_fGunSpinSpeed;       // 0x80
    float m_fGunSpinAngle;       // 0x84
    uint32 m_LastTimeFiring;     // 0x88
    uint32 m_nTargetBone;        // 0x8C
    CVector m_vecTargetBoneOffset; // 0x90
    uint32 m_busFaresCollected;  // 0x9C
    bool m_bPlayerSprintDisabled;  // 0xA0
    bool m_bDontAllowWeaponChange; // 0xA1
    bool m_bForceInteriorLighting; // 0xA2
    uint8 padA3;
    uint16 m_DPadDownPressedInMilliseconds; // 0xA4
    uint16 m_DPadUpPressedInMilliseconds;   // 0xA6
    int8 m_wetness;              // 0xA8
    uint8 m_playersGangActive;   // 0xA9 bool8
    uint8 m_waterCoverPerc;      // 0xAA
    uint8 padAB;
    float m_waterHeight;         // 0xAC
    uint32 m_FireHSMissilePressedTime; // 0xB0
    uint8 padB4[4];
    CEntity* m_LastHSMissileTarget;    // 0xB8
    int32 m_nModelIndexOfLastBuildingShot; // 0xC0
    uint32 m_LastHSMissileLOSTimeAndFlag;  // 0xC4: bit0 =
                                           // m_bLastHSMissileLOS,
                                           // rest = time (DWARF
                                           // bitfields)
    CPed* m_pCurrentProstitutePed;  // 0xC8
    CPed* m_pLastProstituteShagged; // 0xD0
};
VALIDATE_SIZE(PlayerDataFull, 0xD8);
VALIDATE_OFFSET(PlayerDataFull, m_moveBlendRatio, 0x20);
VALIDATE_OFFSET(PlayerDataFull, m_flags, 0x48);
VALIDATE_OFFSET(PlayerDataFull, m_fBreath, 0x58);
VALIDATE_OFFSET(PlayerDataFull, m_LastHSMissileTarget, 0xB8);

enum PlayerDataFlag : uint32 {
    PDF_StoppedMoving = 1u << 0,
    PDF_Adrenaline = 1u << 1,
    PDF_HaveTargetSelected = 1u << 2,
    PDF_FreeAiming = 1u << 3,
    PDF_CanBeDamaged = 1u << 4,
    PDF_AllMeleeAttackPtsBlocked = 1u << 5,
    PDF_JustBeenSnacking = 1u << 6,
    PDF_RequireHandleBreath = 1u << 7,
    PDF_GroupStuffDisabled = 1u << 8,
    PDF_GroupAlwaysFollow = 1u << 9,
    PDF_GroupNeverFollow = 1u << 10,
    PDF_InVehicleDontAllowWeaponChange = 1u << 11,
    PDF_RenderWeapon = 1u << 12,
};

// CWanted partial (Wanted.h:70, size 0x3A0, DWARF).
struct WantedPartial {
    int32 m_nWantedLevel;            // 0x00
    int32 m_nWantedLevelBeforeParole; // 0x04
    uint32 m_LastTimeWantedDecreased; // 0x08
    uint32 m_LastTimeWantedLevelChanged; // 0x0C
    uint32 m_TimeOfParole;           // 0x10
    float m_fMultiplier;             // 0x14
    uint8 m_nCopsInPursuit;          // 0x18
    uint8 m_nMaxCopsInPursuit;       // 0x19
    uint8 m_nMaxCopCarsInPursuit;    // 0x1A
    uint8 m_nCopsBeatingSuspect;     // 0x1B
    uint16 m_nChanceOnRoadBlock;     // 0x1C
    uint8 m_flags1E; // 0x1E bitfields: bit0 PoliceBackOff,
                     // bit1 PoliceBackOffGarage, bit2
                     // EverybodyBackOff, bit3 swat, bit4 fbi,
                     // bit5 army (DWARF bit_offset 7..2)
    uint8 pad1F;
    uint32 current_chase_time;       // 0x20
    uint32 current_chase_time_counter; // 0x24
    uint8 m_bTimeCounting;           // 0x28 bool8
    uint8 pad29[3];
    int32 m_WantedLevel;             // 0x2C eWantedLevel
    int32 m_WantedLevelBeforeParole; // 0x30
    uint8 bytes[0x3A0 - 0x34];
};
VALIDATE_SIZE(WantedPartial, 0x3A0);
VALIDATE_OFFSET(WantedPartial, m_WantedLevel, 0x2C);

// Raw-offset field access for not-yet-reversed classes.
template <typename T>
static T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
static const T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// Position the way the original inlines GetPosition().
static CVector posOf(const CEntity* e) {
    return e->m_pMat ? CVector(e->m_pMat->tx, e->m_pMat->ty,
                               e->m_pMat->tz)
                     : e->m_transform.m_translate;
}

static PlayerDataFull* dataOf(CPed* ped) {
    return reinterpret_cast<PlayerDataFull*>(ped->m_pPlayerData);
}

static CVector operator-(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

// CWorld::Players, stride 0x1D8 (CPlayerInfo size, DWARF).
EXTV(uint8, ext_Players[], "_ZN6CWorld7PlayersE"); // 0xBDC738
static uint8* playerInfoRaw(int32 index) {
    return ext_Players + index * 0x1D8;
}
static CPlayerPed* playerPedRaw(int32 index) {
    return *reinterpret_cast<CPlayerPed**>(playerInfoRaw(index));
}

// ---- external functions (mangled name = asm label) ----
EXT(void, ext_PlayerDataAllocate,
    "_ZN14CPlayerPedData12AllocateDataEv", (void*)); // 0x4F12A4
EXT(void, ext_PlayerDataSetInitialState,
    "_ZN14CPlayerPedData15SetInitialStateEv", (void*)); // 0x4F119C
EXT(int32, ext_GetAnimationBlockIndex,
    "_ZN12CAnimManager22GetAnimationBlockIndexEPKc",
    (const char*));
EXT(int32, ext_PedGroupsAddGroup, "_ZN10CPedGroups8AddGroupEv",
    ());
EXT(void, ext_GroupIntelligenceSetDefaultTaskAllocatorType,
    "_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi",
    (void*, int32));
EXT(void, ext_GroupMembershipSetLeader,
    "_ZN19CPedGroupMembership9SetLeaderEP4CPed", (void*, CPed*));
EXT(void, ext_PedGroupProcess, "_ZN9CPedGroup7ProcessEv",
    (void*));
EXT(float, ext_GetFatAndMuscleModifier,
    "_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities",
    (int32));
EXT(void, ext_PedSpeechInitialise,
    "_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*)); // 0x474... (see Ped.cpp)
EXT(void, ext_ClearDrunkBlur, "_ZN6CMBlur14ClearDrunkBlurEv", ());
EXTV(float, ext_TimeScale, "_ZN6CTimer13ms_fTimeScaleE");
EXT(void, ext_FireExtinguish, "_ZN5CFire10ExtinguishEv", (void*));
EXT(void, ext_FlushIntelligence,
    "_ZN16CPedIntelligence17FlushIntelligenceEv", (void*));
EXT(void, ext_RpAnimBlendClumpRemoveAllAssociations,
    "_Z37RpAnimBlendClumpRemoveAllAssociationsP7RpClump",
    (RpClump*));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void, ext_TaskSimplePlayerOnFootCtor,
    "_ZN23CTaskSimplePlayerOnFootC1Ev", (void*));
EXT(void, ext_TaskManagerSetTask,
    "_ZN12CTaskManager7SetTaskEP5CTaskib",
    (void*, void*, int32, bool));
EXT(void, ext_TaskComplexFacialCtor,
    "_ZN18CTaskComplexFacialC1Ev", (void*));
EXT(void, ext_TaskManagerSetTaskSecondary,
    "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
    (void*, void*, int32));
EXTV(void*, ext_ms_aAnimAssocGroups,
     "_ZN12CAnimManager19ms_aAnimAssocGroupsE");
EXTV(void*, ext_ms_aAnimBlocks, "_ZN12CAnimManager14ms_aAnimBlocksE");
EXT(void, ext_RemoveAnimBlockRef,
    "_ZN12CAnimManager18RemoveAnimBlockRefEi", (int32));
EXT(void, ext_PedGroupsRemoveGroup,
    "_ZN10CPedGroups11RemoveGroupEi", (int32));
EXT(void, ext_MatrixSetRotate, "_ZN7CMatrix9SetRotateEfff",
    (CMatrix*, float, float, float));
EXT(void, ext_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (CEntity*));
EXT(void, ext_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity",
    (CEntity*));
EXT(CAnimBlendAssociation*, ext_GetAssociation,
    "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj",
    (RpClump*, uint32));
EXT(void, ext_AssocSetCurrentTime,
    "_ZN21CAnimBlendAssociation14SetCurrentTimeEf",
    (CAnimBlendAssociation*, float));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(bool, ext_GetForceCameraBehindPlayer,
    "_ZN4CPad26GetForceCameraBehindPlayerEv", (void*));
EXT(float, ext_AimWeaponLeftRight,
    "_ZN4CPad18AimWeaponLeftRightEP4CPedPb",
    (void*, CPed*, bool*));
EXTV(uint8, ext_TheCamera[], "TheCamera");
EXT(CAnimBlendAssociation*, ext_BlendAnimation,
    "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf",
    (RpClump*, int32, int32, float));
EXT(CAnimBlendAssociation*, ext_AddAnimation,
    "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
    (RpClump*, int32, int32));
EXT(void*, ext_GetTaskFighting,
    "_ZNK16CPedIntelligence15GetTaskFightingEv", (const void*));
EXT(void*, ext_GetTaskUseGun,
    "_ZNK16CPedIntelligence13GetTaskUseGunEv", (const void*));
EXT(void*, ext_GetTaskDuck, "_ZNK16CPedIntelligence11GetTaskDuckEb",
    (const void*, bool));
EXT(void*, ext_GetTaskThrow,
    "_ZNK16CPedIntelligence12GetTaskThrowEv", (const void*));
EXT(void*, ext_GetTaskJetPack,
    "_ZNK16CPedIntelligence14GetTaskJetPackEv", (const void*));
EXT(CEntity*, ext_TestSphereAgainstWorld,
    "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
    (CVector, float, CEntity*, bool, bool, bool, bool, bool,
     bool));
EXTV(uint32, ext_TimeMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint8, ext_CheatsActive[], "_ZN6CCheat15m_aCheatsActiveE");
EXT(void, ext_UpdateStatsWhenSprinting,
    "_ZN6CStats24UpdateStatsWhenSprintingEv", ());
EXT(void, ext_UpdateStatsWhenRunning,
    "_ZN6CStats22UpdateStatsWhenRunningEv", ());
EXTV(float, ext_PLAYER_SPRINT_THRESHOLD, "PLAYER_SPRINT_THRESHOLD");
EXTV(float, ext_PLAYER_SPRINT_SET[], "PLAYER_SPRINT_SET");
EXT(void, ext_AssocSetDeleteCallback,
    "_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_",
    (CAnimBlendAssociation*, void*, void*));
EXTV(void*, ext_RestoreHeadingRateCB,
     "_ZN4CPed20RestoreHeadingRateCBEP21CAnimBlendAssociationPv");
EXT(int32, ext_GetDefaultPlayerMotionGroup,
    "_ZN8CClothes27GetDefaultPlayerMotionGroupEv", ());

// Delete an association through its vtable slot 1 (D0), the way
// the original inlines `delete assoc`.
static void deleteAssoc(CAnimBlendAssociation* assoc) {
    void** vtable = *reinterpret_cast<void***>(assoc);
    reinterpret_cast<void (*)(CAnimBlendAssociation*)>(vtable[1])(
        assoc);
}

// Camera mode of the active cam: TheCamera + activeCamIndex
// (byte +0x5F) * 0x228 (CCam size) + 0x186 (uint16 mode).
// Offsets TERAMATI; field names BELUM TERBUKTI.
static uint16 cameraMode() {
    uint8 index = ext_TheCamera[0x5F];
    return field<uint16>(ext_TheCamera + index * 0x228, 0x186);
}

bool CPlayerPed::bDebugPlayerInfo = false;
bool CPlayerPed::bDebugPlayerInvincible = false; // 0xC8DCE8
bool CPlayerPed::bDebugTargetting = false;       // 0xC8DCE9
bool CPlayerPed::bDebugTapToTarget = false;      // 0xC8DCEA
bool CPlayerPed::bSwipeTargetHeads = false;      // 0xC8DCEB
bool CPlayerPed::bHasDisplayedPlayerQuitEnterCarHelpText =
    false; // 0xC8DCEC

// 0x5C0BAC
CPlayerPed::CPlayerPed(int32 playerId, bool groupCreated)
    : CPed(0) {
    // m_pPlayerData points into CWorld::Players[playerId] + 8
    // (the embedded CPlayerPedData), not heap-owned.
    m_pPlayerData = reinterpret_cast<CPlayerPedData*>(
        playerInfoRaw(playerId) + 8);
    ext_PlayerDataAllocate(m_pPlayerData);
    SetModelIndex(0); // virtual slot 6
    SetInitialState(groupCreated);
    SetWeaponLockOnTarget(nullptr);
    SetPedState(PED_IDLE);
    ext_GetAnimationBlockIndex("playidles"); // result discarded
    if (!groupCreated) {
        PlayerDataFull* data = dataOf(this);
        data->m_PlayerGroup = ext_PedGroupsAddGroup();
        uint8* groups = nullptr;
        // CPedGroups::ms_groups, stride 0x4A0 (CPedGroup size).
        extern uint8 ext_ms_groups[]
            __asm__("_ZN10CPedGroups9ms_groupsE");
        groups = ext_ms_groups;
        uint8* group = groups + data->m_PlayerGroup * 0x4A0;
        ext_GroupIntelligenceSetDefaultTaskAllocatorType(
            group + 0x60, 5);
        group[0x498] = 1; // field name BELUM TERBUKTI
        ext_GroupMembershipSetLeader(group + 0x10, this);
        ext_PedGroupProcess(group);
        data->m_flags &= ~PDF_GroupStuffDisabled;
        data->m_flags &= ~PDF_GroupAlwaysFollow;
        data->m_flags &= ~PDF_GroupNeverFollow;
    }
    float health = ext_GetFatAndMuscleModifier(9);
    m_nMaxHealth = health;
    m_nHealth = health;
    // +0x8FD: m_nExtraMeleeCombo=15, m_nExtraMeleeComboFlags=15
    // (single 0x0F0F halfword store, TERAMATI).
    m_nExtraMeleeCombo = 15;
    m_nExtraMeleeComboFlags = 15;
    m_pMouseLockOnRecruitPed = nullptr;
    m_iMouseLockOnRecruitTimer = 0;
    ext_PedSpeechInitialise(&m_PedSpeechAudioEntity, this);
    // Intelligence +0x170: int32 2, +0x174: float 30.0 (single
    // 64-bit store, TERAMATI; names BELUM TERBUKTI).
    field<int32>(m_pPedIntelligence, 0x170) = 2;
    field<float>(m_pPedIntelligence, 0x174) = 30.0f;
}

// 0x5C0D50
void CPlayerPed::SetInitialState(bool groupCreated) {
    ext_ClearDrunkBlur();
    ext_TimeScale = 1.0f;
    // CEntity flags bit0 (bUsesCollision) and CPhysical flags
    // bit1 (bDoGravity): whole-word ORs in the original.
    field<uint64>(this, 0x28) |= 1;
    field<uint32>(this, 0x64) |= 2;
    ClearAimFlag();
    ClearLookFlag();
    m_nPedFlags.bRenderPedInCar = 1; // word0 bit13 (0x2000)
    if (m_pFire)
        ext_FireExtinguish(m_pFire);
    SetPedState(PED_IDLE);
    SetMoveState(PEDMOVE_STILL);
    // Pair masks TERAMATI: w1 &= ~0x04000000 (bCanBeShotInVehicle),
    // w2 &= ~0x42 (bDontRender, bIsBeingArrested) then
    // w2 |= 0x04000000 (bCanExitCar), w3 &= 0xFBFF
    // (clear bDruggedUp, w3 bit10).
    {
        uint32* words =
            reinterpret_cast<uint32*>(&m_nPedFlags);
        words[1] &= ~0x04000000u;
        words[2] = (words[2] & ~0x42u) | 0x04000000u;
        words[3] &= 0xFBFFu;
    }
    ext_FlushIntelligence(m_pPedIntelligence);
    ext_RpAnimBlendClumpRemoveAllAssociations(
        reinterpret_cast<RpClump*>(m_pRwObject));
    {
        void* task = ext_TaskNew(0x48);
        ext_TaskSimplePlayerOnFootCtor(task);
        ext_TaskManagerSetTask(
            reinterpret_cast<uint8*>(m_pPedIntelligence) + 8,
            task, 4, false);
    }
    m_motionAnimGroup = static_cast<AssocGroupId>(0x36);
    m_nPedFlags.bIsPedDieAnimPlaying = 0; // w0 bit20 clear
    if (m_pPlayerData)
        dataOf(this)->m_flags &= ~PDF_Adrenaline;
    SetRealMoveAnim();
    m_pPedStats->m_nTemper = 0x32;
    if (m_pAttachToEntity && !(field<uint64>(this, 0x28) & 1))
        field<uint64>(this, 0x28) |= 1;
    // Quirk TERAMATI: the attach pointer is then cleared
    // unconditionally, and m_nOriginalWeaponAmmo zeroed.
    m_pAttachToEntity = nullptr;
    m_nOriginalWeaponAmmo = 0;
    {
        void* task = ext_TaskNew(0x30);
        ext_TaskComplexFacialCtor(task);
        ext_TaskManagerSetTaskSecondary(
            reinterpret_cast<uint8*>(m_pPedIntelligence) + 8,
            task, 3);
    }
    if (!groupCreated)
        TellGroupToStartFollowingPlayer(true, false, true);
    if (m_pPlayerData)
        ext_PlayerDataSetInitialState(m_pPlayerData);
}

// 0x5C0EFC (D1/D2; D0 at 0x5C0FB0 adds CPed::operator delete)
CPlayerPed::~CPlayerPed() {
    PlayerDataFull* data = dataOf(this);
    // Release melee anim block refs (AssocGroupId at +0x5C/+0x60
    // converted to a block index through the assoc-group table:
    // (ms_aAnimAssocGroups[group].field0 - ms_aAnimBlocks) >> 5;
    // entry stride 0x20, TERAMATI).
    for (int i = 0; i < 2; i++) {
        int32& ref = i == 0 ? data->m_MeleeWeaponAnimReferenced
                             : data->m_MeleeWeaponAnimReferencedExtra;
        if (ref != 0) {
            uint8* groups =
                static_cast<uint8*>(ext_ms_aAnimAssocGroups);
            void* entryField0 =
                field<void*>(groups + ref * 0x20, 0);
            int32 block = static_cast<int32>(
                (static_cast<uint8*>(entryField0) -
                 static_cast<uint8*>(ext_ms_aAnimBlocks)) >>
                5);
            ext_RemoveAnimBlockRef(block);
            ref = 0;
        }
    }
    ext_PedGroupsRemoveGroup(data->m_PlayerGroup);
    // ~CPed runs as the base destructor.
}

// 0x5C0FD4
void CPlayerPed::SetupPlayerPed(int32 playerId) {
    void* memory = CPed::operator new(sizeof(CPlayerPed), 0);
    CPlayerPed* ped = ::new (memory) CPlayerPed(playerId, false);
    *reinterpret_cast<CPlayerPed**>(playerInfoRaw(playerId)) =
        ped;
    if (playerId == 1) {
        ped->m_nPedType = 1;
        ped = playerPedRaw(playerId);
    }
    if (ped->m_pMat) {
        CVector saved(ped->m_pMat->tx, ped->m_pMat->ty,
                      ped->m_pMat->tz);
        ext_MatrixSetRotate(ped->m_pMat, 0.0f, 0.0f, 0.0f);
        ped->m_pMat->tx += saved.x;
        ped->m_pMat->ty += saved.y;
        ped->m_pMat->tz += saved.z;
    } else {
        // +0x14: m_transform.m_heading = 0 (word store).
        ped->m_transform.m_heading = 0.0f;
    }
    ext_WorldAdd(playerPedRaw(playerId));
    playerPedRaw(playerId)->m_nShootingAccuracy = 100; // +0x8DE
    playerInfoRaw(playerId)[0x118] = 0; // name BELUM TERBUKTI
}

// 0x5C10B4
void CPlayerPed::RemovePlayerPed(int32 playerId) {
    uint8* info = playerInfoRaw(playerId);
    CPlayerPed* ped = *reinterpret_cast<CPlayerPed**>(info);
    if (!ped)
        return;
    if (ped->m_pMyVehicle &&
        field<CPed*>(ped->m_pMyVehicle, 0x5A0) == ped) {
        // Vehicle +0x5A byte: keep low 3 bits, set bits 3,4
        // (0x18); +0x608 int32 = 0; +0x60C float = 0.1f.
        // Names BELUM TERBUKTI.
        uint8& flags = field<uint8>(ped->m_pMyVehicle, 0x5A);
        flags = static_cast<uint8>((flags & 7) | 0x18);
        field<int32>(ped->m_pMyVehicle, 0x608) = 0;
        field<float>(ped->m_pMyVehicle, 0x60C) = 0.1f;
        ped = *reinterpret_cast<CPlayerPed**>(info);
    }
    ext_WorldRemove(ped);
    ped = *reinterpret_cast<CPlayerPed**>(info);
    if (ped) {
        // Virtual slot 1 (D0 deleting destructor).
        void** vtable = *reinterpret_cast<void***>(ped);
        reinterpret_cast<void (*)(CPlayerPed*)>(vtable[1])(ped);
    }
    *reinterpret_cast<CPlayerPed**>(info) = nullptr;
}

// 0x5C1140
void CPlayerPed::DeactivatePlayerPed(int32 playerId) {
    ext_WorldRemove(playerPedRaw(playerId));
}

// 0x5C1158
void CPlayerPed::ReactivatePlayerPed(int32 playerId) {
    ext_WorldAdd(playerPedRaw(playerId));
}

// 0x5C1170. Association ids are AnimationId values in the
// motion group (0 idle, 1 walk, 2 run, 3 turn, 5, 6/7 sprint
// variants, 10, 137/138 strafe; names INFERENSI). Assoc field
// offsets: +0x28 hierarchy (total time at hierarchy+0x18),
// +0x30 blendAmount, +0x34 blendDelta, +0x38 currentTime,
// +0x3C speed, +0x40 timeStep, +0x46 flags.
void CPlayerPed::SetRealMoveAnim() {
    RpClump* clump = reinterpret_cast<RpClump*>(m_pRwObject);
    CAnimBlendAssociation* a0 = ext_GetAssociation(clump, 0);
    CAnimBlendAssociation* a1 = ext_GetAssociation(clump, 1);
    CAnimBlendAssociation* a2 = ext_GetAssociation(clump, 2);
    CAnimBlendAssociation* a5 = ext_GetAssociation(clump, 5);
    CAnimBlendAssociation* a3 = ext_GetAssociation(clump, 3);
    CAnimBlendAssociation* a6 = ext_GetAssociation(clump, 6);
    CAnimBlendAssociation* a7 = ext_GetAssociation(clump, 7);
    CAnimBlendAssociation* a137 = ext_GetAssociation(clump, 137);
    CAnimBlendAssociation* a138 = ext_GetAssociation(clump, 138);
    CAnimBlendAssociation* a10 = ext_GetAssociation(clump, 10);
    CAnimBlendAssociation* r28 = a0;
    CAnimBlendAssociation* v21 = a5;
    CAnimBlendAssociation* x22 = a7;
    bool flag24 = false;
    PlayerDataFull* data = dataOf(this);

    if (m_nPedFlags.bResetWalkAnims) {
        if (a0)
            ext_AssocSetCurrentTime(a0, 0.0f);
        if (a1)
            ext_AssocSetCurrentTime(a1, 0.0f);
        if (a2)
            ext_AssocSetCurrentTime(a2, 0.0f);
        m_nPedFlags.bResetWalkAnims = 0;
    }
    if (a6 && (a6->m_bitsFlag & 1)) {
        SetMoveState(PEDMOVE_RUN);
        if (!(a6->m_bitsFlag & 1))
            goto maybeFlag;
        goto tail;
    }
    if (a7 && (a7->m_bitsFlag & 1)) {
        SetMoveState(PEDMOVE_RUN);
        if (!a6 || (a6->m_bitsFlag & 1))
            goto tail;
    maybeFlag:
        if (a6->m_fCurrentTime <
            field<float>(a6->m_pAnimBlendHierarchy, 0x18))
            a6->m_bitsFlag |= 1;
        goto tail;
    }
    if (a6 && a6->m_fBlendDelta >= 0.0f) {
        x22 = a6;
        goto blendOut;
    }
    if (a7 && a7->m_fBlendDelta >= 0.0f) {
        if (a6)
            x22 = a6;
        goto blendOut;
    }
    if (a2)
        goto walk;
    if (data->m_moveBlendRatio != 0.0f)
        goto walk;
    {
        void* pad = m_nPedType == 1 ? ext_GetPad(1)
                    : m_nPedType != 0 ? nullptr
                                      : ext_GetPad(0);
        if (!(ext_GetForceCameraBehindPlayer(pad) & 1))
            goto idle;
        void* pad2 = m_nPedType == 1 ? ext_GetPad(1)
                     : m_nPedType != 0 ? nullptr
                                       : ext_GetPad(0);
        float aim = ext_AimWeaponLeftRight(pad2, nullptr, nullptr);
        if (aim == 0.0f || cameraMode() != 4)
            goto idle;
        void* pad3 = m_nPedType == 1 ? ext_GetPad(1)
                     : m_nPedType != 0 ? nullptr
                                       : ext_GetPad(0);
        float aim2 =
            ext_AimWeaponLeftRight(pad3, nullptr, nullptr);
        CAnimBlendAssociation* strafe;
        if (aim2 < 0.0f) {
            if (!a137 || a137->m_fBlendDelta < 0.0f ||
                (a137->m_fBlendDelta == 0.0f &&
                 a137->m_fBlendAmount < 1.0f))
                a137 = ext_BlendAnimation(clump, 0, 137, 16.0f);
            strafe = a137;
        } else {
            if (!a138 || a138->m_fBlendDelta < 0.0f ||
                (a138->m_fBlendDelta == 0.0f &&
                 a138->m_fBlendAmount < 1.0f))
                a138 = ext_BlendAnimation(clump, 0, 138, 16.0f);
            strafe = a138;
        }
        void* pad4 = m_nPedType == 1 ? ext_GetPad(1)
                     : m_nPedType != 0 ? nullptr
                                       : ext_GetPad(0);
        float aim3 =
            ext_AimWeaponLeftRight(pad4, nullptr, nullptr);
        strafe->m_fSpeed = std::fabs(aim3) * 0.0078125f;
        if (a3 && a3->m_fBlendAmount <= 0.01f)
            deleteAssoc(a3);
        goto idle2;
    }
idle:
    if (!a3)
        a3 = ext_BlendAnimation(clump, m_motionAnimGroup, 3, 4.0f);
idle2:
    if (data->m_fSprintEnergy < 0.0f &&
        !ext_GetTaskFighting(m_pPedIntelligence) &&
        !ext_GetTaskUseGun(m_pPedIntelligence) &&
        !ext_GetTaskDuck(m_pPedIntelligence, true) &&
        !ext_GetTaskThrow(m_pPedIntelligence) &&
        !ext_GetTaskJetPack(m_pPedIntelligence) &&
        !ext_TestSphereAgainstWorld(posOf(this), 0.5f, this, true,
                                    false, false, false, false,
                                    false)) {
        if (!a10) {
            int32 group =
                ext_GetDefaultPlayerMotionGroup() == 0x37 ? 0x4C
                                                          : 0;
            CAnimBlendAssociation* assoc =
                ext_BlendAnimation(clump, group, 10, 4.0f);
            assoc->m_bitsFlag |= 1;
        }
        goto setStill;
    }
    if (a10 && a10->m_fBlendAmount > 0.0f &&
        a10->m_fBlendDelta >= 0.0f) {
        a10->m_fBlendDelta = -2.0f;
        a10->m_bitsFlag &= ~1u;
    }
setStill:
    SetMoveState(PEDMOVE_STILL);
    a2 = nullptr;
    goto tail;

walk:
    if (!a3)
        goto delRun;
    if (!v21) {
        v21 = ext_AddAnimation(clump, m_motionAnimGroup, 5);
    } else {
        v21->m_fBlendAmount = 1.0f;
        v21->m_fBlendDelta = 0.0f;
    }
    if (r28)
        ext_AssocSetCurrentTime(r28, 0.0f);
    if (a1)
        ext_AssocSetCurrentTime(a1, 0.0f);
    deleteAssoc(a3);
    if (a10)
        a10->m_fBlendDelta = -1.0f;
    if (a2)
        deleteAssoc(a2);
    SetMoveState(PEDMOVE_WALK);
    a2 = nullptr;
delRun:
    if (a6) {
        deleteAssoc(a6);
        RestoreHeadingRate();
    }
    if (a7) {
        deleteAssoc(a7);
        RestoreHeadingRate();
    }
    if (a137)
        deleteAssoc(a137);
    if (a138)
        deleteAssoc(a138);
    if (!r28) {
        r28 = ext_AddAnimation(clump, m_motionAnimGroup, 0);
        r28->m_fBlendAmount = 0.0f;
        if (!a1)
            goto makeRun1;
        goto checkRun;
    }
    if (!a1) {
    makeRun1:
        a1 = ext_AddAnimation(clump, m_motionAnimGroup, 1);
        a1->m_fBlendAmount = 0.0f;
        if (!v21)
            goto noRun;
        goto checkRun2;
    }
checkRun:
    if (!v21)
        goto noRun;
checkRun2:
    if (!(v21->m_bitsFlag & 1) ||
        v21->m_fCurrentTime + v21->m_fTimeStep >=
            field<float>(v21->m_pAnimBlendHierarchy, 0x18)) {
        deleteAssoc(v21);
        r28->m_bitsFlag |= 1;
        a1->m_bitsFlag |= 1;
        goto noRun;
    }
    flag24 = true;
    if (m_eMoveState == PEDMOVE_SPRINT)
        SetMoveState(PEDMOVE_STILL);
    if (a2)
        goto sprintCheck;
    goto after;
noRun:
    flag24 = false;
    v21 = nullptr;
    if (!a2)
        goto after;
sprintCheck:
    if (m_eMoveState == PEDMOVE_SPRINT &&
        data->m_moveBlendRatio < 0.4f)
        goto after;
    if (a2->m_fBlendAmount == 0.0f) {
        a2->m_bitsFlag |= 4;
        a2->m_fBlendDelta = -1000.0f;
        goto moveStateByRatio;
    }
    if (a2->m_fBlendAmount >= 0.8f || a2->m_fBlendDelta >= 0.0f) {
        if (data->m_moveBlendRatio < 0.4f) {
            float t = a2->m_fCurrentTime /
                      field<float>(a2->m_pAnimBlendHierarchy, 0x18);
            CAnimBlendAssociation* added = ext_AddAnimation(
                clump, 0, t < 0.5f ? 6 : 7);
            added->m_fBlendAmount = 1.0f;
            ext_AssocSetDeleteCallback(
                added, ext_RestoreHeadingRateCB, this);
            m_fHeadingChangeRate = 0.0f;
            a2->m_bitsFlag |= 4;
            a2->m_fBlendDelta = -1000.0f;
            r28->m_bitsFlag &= ~1u;
            a1->m_bitsFlag &= ~1u;
            r28->m_fBlendAmount = 0.0f;
            a1->m_fBlendAmount = 0.0f;
            r28->m_fBlendDelta = 0.0f;
            a1->m_fBlendDelta = 0.0f;
            goto moveStateByRatio;
        }
        if (a2->m_fBlendDelta < 0.0f)
            goto moveStateByRatio;
        a2->m_bitsFlag |= 4;
        a2->m_fBlendDelta = -4.0f;
        a1->m_fBlendDelta = 1.0f;
        goto moveStateByRatio;
    }
    if (data->m_moveBlendRatio >= 1.0f)
        goto moveStateByRatio;
    a2->m_fBlendDelta = -0.5f;
    a1->m_fBlendDelta = 8.0f;
moveStateByRatio:
    SetMoveState(data->m_moveBlendRatio > 1.0f ? PEDMOVE_RUN
                                               : PEDMOVE_WALK);
    goto tail;
after:
    if (flag24) {
        r28->m_bitsFlag &= ~1u;
        a1->m_bitsFlag &= ~1u;
        r28->m_fBlendAmount = 0.0f;
        a1->m_fBlendAmount = 0.0f;
        goto tail;
    }
    if (m_eMoveState == PEDMOVE_SPRINT) {
        if (!a2) {
            if (a1->m_fBlendAmount < 1.0f) {
                if (r28->m_fBlendAmount == 0.0f &&
                    a1->m_fBlendAmount == 0.0f)
                    r28->m_fBlendAmount = 1.0f;
                if (a1->m_fBlendDelta <= 0.0f)
                    a1 = ext_BlendAnimation(
                        clump, m_motionAnimGroup, 1, 4.0f);
                data->m_moveBlendRatio = a1->m_fBlendDelta + 1.0f;
                a2 = nullptr;
                goto tail;
            }
            a2 = ext_BlendAnimation(clump, m_motionAnimGroup, 2,
                                    2.0f);
            if (a2)
                ext_UpdateStatsWhenSprinting();
            goto tail;
        }
        if (a2->m_fBlendDelta < 0.0f) {
            a2->m_fBlendDelta = 2.0f;
            a1->m_fBlendDelta = -2.0f;
        }
        ext_UpdateStatsWhenSprinting();
        goto tail;
    }
    if (data->m_moveBlendRatio >= 1.0f) {
        if (data->m_moveBlendRatio >= 2.0f) {
            r28->m_fBlendAmount = 0.0f;
            a1->m_fBlendAmount = 1.0f;
            r28->m_fBlendDelta = 0.0f;
            a1->m_fBlendDelta = 0.0f;
            SetMoveState(PEDMOVE_RUN);
            ext_UpdateStatsWhenRunning();
            goto tail;
        }
        r28->m_fBlendAmount = 2.0f - data->m_moveBlendRatio;
        a1->m_fBlendAmount = data->m_moveBlendRatio - 1.0f;
        r28->m_fBlendDelta = 0.0f;
        a1->m_fBlendDelta = 0.0f;
        SetMoveState(PEDMOVE_RUN);
        goto tail;
    }
    r28->m_fBlendAmount = 1.0f;
    a1->m_fBlendAmount = 0.0f;
    r28->m_fBlendDelta = 0.0f;
    a1->m_fBlendDelta = 0.0f;
    SetMoveState(PEDMOVE_WALK);
    goto tail;
blendOut:
    x22->m_bitsFlag |= 4;
    x22->m_fBlendAmount = 1.0f;
    x22->m_fBlendDelta = -8.0f;
    RestoreHeadingRate();
    if (!a3)
        a3 = ext_BlendAnimation(clump, m_motionAnimGroup, 3, 8.0f);
    a3->m_fBlendAmount = 0.0f;
    a3->m_fBlendDelta = 8.0f;
    goto tail;
tail:
    if (data->m_flags & PDF_Adrenaline) {
        if (ext_TimeMs > data->m_AdrenalineEndTime &&
            !ext_CheatsActive[0x4F]) {
            data->m_flags &= ~PDF_Adrenaline;
            ext_TimeScale = 1.0f;
            if (v21)
                v21->m_fSpeed = 1.0f;
            if (r28)
                r28->m_fSpeed = 1.0f;
            if (a1)
                a1->m_fSpeed = 1.0f;
            if (!a2)
                return;
            a2->m_fSpeed = 1.0f;
        } else {
            ext_TimeScale = 0.33333334f;
            if (v21)
                v21->m_fSpeed = 2.0f;
            if (r28)
                r28->m_fSpeed = 2.0f;
            if (a1)
                a1->m_fSpeed = 2.0f;
            if (!a2)
                return;
            a2->m_fSpeed = 2.0f;
        }
    }
    if (!a2)
        return;
    if (cameraMode() == 15) {
        a2->m_fSpeed = 0.7f;
        return;
    }
    {
        float counter = data->m_fSprintControlCounter;
        float threshold = ext_PLAYER_SPRINT_THRESHOLD;
        float speed;
        if (counter > threshold) {
            speed = std::max(counter / threshold - 1.0f, 0.0f) *
                        ext_PLAYER_SPRINT_SET[7] +
                    1.0f;
        } else {
            speed = counter > 0.0f ? 1.0f : 0.0f;
        }
        a2->m_fSpeed = std::max(speed, 1.0f);
    }
}

// CPedGroups::ms_groups, stride 0x4A0 (CPedGroup size,
// TERAMATI). Membership at +0x10, intelligence at +0x60.
EXTV(uint8, ext_ms_groups[], "_ZN10CPedGroups9ms_groupsE");
static uint8* groupOf(CPlayerPed* ped) {
    return ext_ms_groups + dataOf(ped)->m_PlayerGroup * 0x4A0;
}
EXT(int32, ext_CountMembersExcludingLeader,
    "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
    (const void*));
EXT(void, ext_EventPlayerCommandToGroupCtor,
    "_ZN26CEventPlayerCommandToGroupC2EiP4CPed",
    (void*, int32, CPed*));
EXTV(void*, ext_vtable_EventPlayerCommandToGroupAttack[],
     "_ZTV32CEventPlayerCommandToGroupAttack");
EXTV(void*, ext_vtable_EventPlayerCommandToGroupGather[],
     "_ZTV32CEventPlayerCommandToGroupGather");
EXT(void, ext_EventEditableResponseComputeResponseTaskType,
    "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup",
    (void*, void*));
EXT(bool, ext_EventEditableResponseWillRespond,
    "_ZNK22CEventEditableResponse11WillRespondEv", (const void*));
EXT(void*, ext_EventNew, "_ZN6CEventnwEm", (std::size_t));
EXT(void, ext_EventGroupEventCtor,
    "_ZN16CEventGroupEventC1EP4CPedP6CEvent",
    (void*, CPed*, void*));
EXT(void, ext_GroupIntelligenceAddEvent,
    "_ZN21CPedGroupIntelligence8AddEventER6CEvent",
    (void*, void*));
EXT(void, ext_EventGroupEventDtor, "_ZN16CEventGroupEventD1Ev",
    (void*));
EXT(void, ext_EventPlayerCommandToGroupDtor,
    "_ZN26CEventPlayerCommandToGroupD1Ev", (void*));
EXT(float, ext_FindDistanceToFurthestMember,
    "_ZN9CPedGroup28FindDistanceToFurthestMemberEv", (void*));

// 0x5C1D34. a = follow (INFERENSI), b = say something,
// c = skip member-count check.
void CPlayerPed::TellGroupToStartFollowingPlayer(bool a, bool b,
                                                 bool c) {
    PlayerDataFull* data = dataOf(this);
    if ((data->m_flags & PDF_GroupAlwaysFollow) && !a)
        return;
    if ((data->m_flags & PDF_GroupNeverFollow) && a)
        return;
    if (!c &&
        ext_CountMembersExcludingLeader(groupOf(this) + 0x10) ==
            0)
        return;
    uint8* group = groupOf(this);
    group[8] = a ? 1 : 0; // field name BELUM TERBUKTI
    ext_GroupIntelligenceSetDefaultTaskAllocatorType(group + 0x60,
                                                     5);
    if (a) {
        alignas(16) uint8 event[0x20];
        ext_EventPlayerCommandToGroupCtor(event, 0, nullptr);
        // Derived vtable installed by hand in the original
        // (Attack flavour for the stack probe event).
        *reinterpret_cast<void**>(event) =
            ext_vtable_EventPlayerCommandToGroupAttack + 2;
        ext_EventEditableResponseComputeResponseTaskType(
            event, groupOf(this));
        if (ext_EventEditableResponseWillRespond(event)) {
            void* gather = ext_EventNew(0x20);
            ext_EventPlayerCommandToGroupCtor(gather, 2, nullptr);
            *reinterpret_cast<void**>(gather) =
                ext_vtable_EventPlayerCommandToGroupGather + 2;
            // Response task type halfword copied at +0xE.
            field<uint16>(gather, 0xE) =
                field<uint16>(event, 0xE);
            alignas(16) uint8 groupEvent[0x20];
            ext_EventGroupEventCtor(groupEvent, this, gather);
            ext_GroupIntelligenceAddEvent(groupOf(this) + 0x60,
                                          groupEvent);
            ext_EventGroupEventDtor(groupEvent);
        }
        ext_EventPlayerCommandToGroupDtor(event);
    }
    if (!b)
        return;
    int32 members =
        ext_CountMembersExcludingLeader(groupOf(this) + 0x10);
    if (members < 1)
        return;
    float distance =
        ext_FindDistanceToFurthestMember(groupOf(this));
    uint16 speech;
    if (a) {
        if (members == 1)
            speech = distance < 3.0f ? 0x9C
                     : distance < 10.0f ? 0x9A
                                        : 0x98;
        else
            speech = distance < 3.0f ? 0x9B
                     : distance < 10.0f ? 0x99
                                        : 0x97;
    } else {
        speech = members == 1 ? 0xA0 : 0x9F;
    }
    Say(speech, 0, 1.0f, 0, 0, 0);
}

// 0x5C1F9C. Quirk: ped types other than 0/1 get nullptr.
CPad* CPlayerPed::GetPadFromPlayer() {
    if (m_nPedType == 1)
        return static_cast<CPad*>(ext_GetPad(1));
    if (m_nPedType != 0)
        return nullptr;
    return static_cast<CPad*>(ext_GetPad(0));
}

EXTV(uint8, ext_GameState, "_ZN10CGameLogic9GameStateE");
EXT(bool, ext_IsCoopGameGoingOn,
    "_ZN10CGameLogic17IsCoopGameGoingOnEv", ());
EXT(void*, ext_GetTaskSecondary,
    "_ZNK12CTaskManager16GetTaskSecondaryEi", (const void*, int32));
EXT(void*, ext_EventGroupGetEventOfType,
    "_ZNK11CEventGroup14GetEventOfTypeEi", (const void*, int32));

// 0x5C1FC4
uint8 CPlayerPed::CanPlayerStartMission() {
    if (ext_GameState != 0)
        return 0;
    if (ext_IsCoopGameGoingOn())
        return 0;
    if (!IsPedInControl() && m_nPedState != PED_DRIVING)
        return 0;
    uint8* intelligence =
        reinterpret_cast<uint8*>(m_pPedIntelligence);
    // Task manager slots at intelligence+0x8/+0x18/+0x20
    // (TERAMATI; slot names BELUM TERBUKTI).
    if (field<void*>(intelligence, 0x8))
        return 0;
    if (!field<void*>(intelligence, 0x18))
        goto secondary;
    {
        void* task = field<void*>(intelligence, 0x20);
        if (task) {
            void** vtable = *reinterpret_cast<void***>(task);
            int32 type = reinterpret_cast<int32 (*)(void*)>(
                vtable[5])(task);
            if (type != 0x2C5)
                return 0;
            intelligence =
                reinterpret_cast<uint8*>(m_pPedIntelligence);
        }
    }
secondary:
    if (ext_GetTaskSecondary(intelligence + 8, 0))
        return 0;
    if (!IsAlive())
        return 0;
    return ext_EventGroupGetEventOfType(
               reinterpret_cast<uint8*>(m_pPedIntelligence) +
                   0xC8,
               0x20) == nullptr
               ? 1
               : 0;
}

EXTV(int32, ext_currentInstanceIndex,
     "_ZN4CHID20currentInstanceIndexE");
EXT(void, ext_WeaponStaticUpdate, "_ZN7CWeapon12StaticUpdateEv",
    ());
EXT(CVehicle*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool));
EXT(void, ext_SetDrunkBlur, "_ZN6CMBlur12SetDrunkBlurEf", (float));
EXT(void, ext_WantedUpdate, "_ZN7CWanted6UpdateEv", (void*));
EXT(void*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8));
EXT(bool, ext_PadGetWeapon, "_ZN4CPad9GetWeaponEP4CPedb",
    (void*, CPed*, bool));
EXT(void, ext_WeaponAudioAddEvent,
    "_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi", (void*, int32));
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (CEntity*, CEntity**));
EXTV(CVehicle*, ext_m_pTappedGasTankVehicle,
     "_ZN8CVehicle23m_pTappedGasTankVehicleE");
EXT(CVector, ext_GetGasTankPosition,
    "_ZN8CVehicle18GetGasTankPositionEv", (CVehicle*));
EXT(float, ext_GetTargetHeadRange,
    "_ZN11CWeaponInfo18GetTargetHeadRangeEv", (void*));
EXTV(float, ext_TimeStep, "_ZN6CTimer12ms_fTimeStepE");
EXT(void, ext_MarkTarget,
    "_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh",
    (int32, CVector, uint8, uint8, uint8, uint8, float, uint8));
EXT(void, ext_WeaponUpdate, "_ZN7CWeapon6UpdateEP4CPed",
    (CWeapon*, CPed*));
EXT(void, ext_ClearPlayerWeaponMode,
    "_ZN7CCamera21ClearPlayerWeaponModeEv", (void*));
EXT(void, ext_ClearCrossHair, "_ZN14CWeaponEffects14ClearCrossHairEi",
    (int32));
EXT(bool, ext_WeaponJustDown, "_ZN4CPad14WeaponJustDownEP4CPedbb",
    (void*, CPed*, bool, bool));
EXT(bool, ext_Using1stPersonWeaponMode,
    "_ZN7CCamera24Using1stPersonWeaponModeEv", (void*));
EXT(void*, ext_GetTaskSwim, "_ZNK16CPedIntelligence11GetTaskSwimEv",
    (const void*));
EXTV(uint8, ext_AudioEngine[], "AudioEngine");
EXT(void, ext_ReportFrontendAudioEvent,
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (void*, int32, float, float));
EXT(int32, ext_FindPlayerSlotWithPedPointer,
    "_ZN6CWorld28FindPlayerSlotWithPedPointerEPv", (void*));
EXT(float, ext_LimitRadianAngle, "_ZN8CGeneral16LimitRadianAngleEf",
    (float));
EXT(bool, ext_PadGetTarget, "_ZN4CPad9GetTargetEb", (void*, bool));
EXT(void, ext_RegisterVehicleOfInterest,
    "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle",
    (CVehicle*));
EXT(bool, ext_GetWaterLevel,
    "_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector",
    (float, float, float, float*, bool, CVector*));
EXTV(uint32, ext_FrameCounter, "_ZN6CTimer14m_FrameCounterE");
EXT(float, ext_FindDistanceToNearestMember,
    "_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed",
    (void*, CPed**));
EXTV(int32, ext_currArea, "_ZN5CGame8currAreaE");
EXT(CPed*, ext_GetMember, "_ZNK19CPedGroupMembership9GetMemberEi",
    (const void*, int32));
EXT(float, ext_GetLightingTotal,
    "_ZNK9CPhysical16GetLightingTotalEv", (const CPhysical*));
EXT(bool, ext_WeAreInInteriorTransition,
    "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv", ());
EXT(CPed*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(bool, ext_GetUsingParachute,
    "_ZNK16CPedIntelligence17GetUsingParachuteEv", (const void*));
EXT(bool, ext_IsLockOnMode, "_ZN14MobileSettings12IsLockOnModeEv",
    ());
EXT(int32, ext_GetInputType, "_ZN4CHID12GetInputTypeEv", ());
EXT(bool, ext_WeaponUsesTargetingButton,
    "_ZN4CPad25WeaponUsesTargetingButtonEv", ());
EXT(void*, ext_GetTaskHold, "_ZNK16CPedIntelligence11GetTaskHoldEb",
    (const void*, bool));
EXTV(int32, ext_PlayerControlsCrane,
     "_ZN6CRopes19PlayerControlsCraneE");
EXT(bool, ext_TouchIsReleased,
    "_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
    (int32, void*, int32));

// 0x5C2088
void CPlayerPed::ProcessControl() {
    ext_GetPad(0); // result discarded (TERAMATI)
    int32 savedInstance = ext_currentInstanceIndex;
    ext_currentInstanceIndex =
        playerPedRaw(1) == this ? 1 : 0;
    void* pad0 = ext_GetPad(0);
    PlayerDataFull* data = dataOf(this);
    ext_WeaponStaticUpdate();
    if (data->m_nCarDangerCounter == 0 ||
        --data->m_nCarDangerCounter == 0)
        data->m_pDangerCar = nullptr;
    if (bDebugPlayerInvincible &&
        ext_FindPlayerVehicle(-1, false)) {
        CVehicle* vehicle = ext_FindPlayerVehicle(-1, false);
        field<uint64>(vehicle, 0x568) &= ~0x200000ull;
    }
    if (data->m_bFadeDrunkenness) {
        if (data->m_nDrunkenness <= 1) {
            data->m_nDrunkenness = 0;
            ext_ClearDrunkBlur();
            data->m_bFadeDrunkenness = 0;
        } else {
            data->m_nDrunkenness--;
        }
    }
    if (data->m_nDrunkenness)
        ext_SetDrunkBlur(data->m_nDrunkenness / 255.0f);
    if (data->m_flags & PDF_RequireHandleBreath)
        HandlePlayerBreath(false, 1.0f);
    data->m_flags |= PDF_RequireHandleBreath;
    CPed::ProcessControl();
    m_nPedFlags.bCheckColAboveHead = 1;
    if (m_nFlags.bWasPostponed)
        goto end;
    {
        void* pad = m_nPedType == 1 ? ext_GetPad(1)
                    : m_nPedType != 0 ? nullptr
                                      : ext_GetPad(0);
        ext_WantedUpdate(data ? data->m_Wanted : nullptr);
        PruneReferences();
        // Gun-spin (SPAS12, type 38) handling.
        if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN) {
            void* info = ext_GetWeaponInfo(
                WEAPONTYPE_SPAS12_SHOTGUN, 1);
            void* task = ext_GetTaskUseGun(m_pPedIntelligence);
            void* spin = task ? field<void*>(task, 0x40) : nullptr;
            if (spin &&
                field<float>(spin, 0x38) -
                        field<float>(spin, 0x40) <
                    field<float>(info, 0x44)) {
                if (data->m_fGunSpinSpeed < 0.45f) {
                    data->m_fGunSpinSpeed +=
                        ext_TimeStep * 0.025f;
                    if (data->m_fGunSpinSpeed > 0.45f)
                        data->m_fGunSpinSpeed = 0.45f;
                }
                if (ext_PadGetWeapon(pad, this, true) &&
                    GetWeapon()->m_nAmmoInClip >= 1 &&
                    field<float>(spin, 0x38) >=
                        field<float>(info, 0x40)) {
                    ext_WeaponAudioAddEvent(
                        &m_PedWeaponAudioEntity, 0x96);
                    goto targetMark;
                }
                ext_WeaponAudioAddEvent(&m_PedWeaponAudioEntity,
                                        0x97);
                goto targetMark;
            }
            if (data->m_fGunSpinSpeed > 0.0f) {
                data->m_fGunSpinSpeed += ext_TimeStep * -0.003f;
                if (data->m_fGunSpinSpeed < 0.0f)
                    data->m_fGunSpinSpeed = 0.0f;
            }
        }
    targetMark:
        if (m_pEntLockOnTarget) {
            CEntity* target = m_pEntLockOnTarget;
            if (m_pMouseLockOnRecruitPed) {
                ext_CleanUpOldReference(
                    m_pMouseLockOnRecruitPed,
                    reinterpret_cast<CEntity**>(
                        &m_pMouseLockOnRecruitPed));
                target = m_pEntLockOnTarget;
                m_pMouseLockOnRecruitPed = nullptr;
            }
            CVector vec(0.0f, 0.0f, 0.0f);
            float ratio = 1.0f;
            int32 type = target->m_info.nType;
            if (type == 2) { // vehicle
                ratio = field<float>(target, 0x634) / 1000.0f;
                if (target ==
                    reinterpret_cast<CEntity*>(
                        ext_m_pTappedGasTankVehicle)) {
                    vec = ext_GetGasTankPosition(
                        reinterpret_cast<CVehicle*>(target));
                } else {
                    CVector speed(
                        field<float>(target, 0x68) +
                            field<float>(target, 0x74),
                        field<float>(target, 0x6C) +
                            field<float>(target, 0x78),
                        field<float>(target, 0x70) +
                            field<float>(target, 0x7C));
                    CVector pos = posOf(target);
                    vec = CVector(
                        pos.x + speed.x * ext_TimeStep,
                        pos.y + speed.y * ext_TimeStep,
                        pos.z + speed.z * ext_TimeStep);
                }
            } else if (type == 4) { // object
                ratio = field<float>(target, 0x1B8) / 1000.0f;
                CVector pos = posOf(target);
                vec = CVector(
                    pos.x + field<float>(target, 0x68) *
                                ext_TimeStep,
                    pos.y + field<float>(target, 0x6C) *
                                ext_TimeStep,
                    pos.z + field<float>(target, 0x70) *
                                ext_TimeStep);
            } else if (type == 3) { // ped
                CPed* targetPed = static_cast<CPed*>(target);
                void* info = ext_GetWeaponInfo(
                    GetWeapon()->m_eWeaponType, GetWeaponSkill());
                ratio = targetPed->m_nHealth /
                        targetPed->m_nMaxHealth;
                float range = ext_GetTargetHeadRange(info);
                bool head = false;
                if (targetPed->IsAlive()) {
                    void* info2 = ext_GetWeaponInfo(
                        GetWeapon()->m_eWeaponType, 1);
                    if (field<int32>(info2, 0) == 1) {
                        CVector d = posOf(target);
                        CVector p = posOf(this);
                        float distSq =
                            (d.x - p.x) * (d.x - p.x) +
                            (d.y - p.y) * (d.y - p.y) +
                            (d.z - p.z) * (d.z - p.z);
                        head = distSq < range * range;
                    }
                }
                bool swipe = head || bSwipeTargetHeads;
                data->m_nTargetBone = swipe ? 5 : 3;
                data->m_vecTargetBoneOffset.x =
                    swipe ? 0.05f : 0.2f;
                vec = data->m_vecTargetBoneOffset;
                targetPed->GetTransformedBonePosition(
                    reinterpret_cast<RwV3d&>(vec),
                    data->m_nTargetBone, false);
                if (ratio > 0.0f &&
                    !targetPed->m_nPedFlags.bInVehicle &&
                    targetPed->m_eMoveState != PEDMOVE_STILL) {
                    vec.x += targetPed->m_vecMoveSpeed.x *
                             ext_TimeStep;
                    vec.y += targetPed->m_vecMoveSpeed.y *
                             ext_TimeStep;
                    vec.z += targetPed->m_vecMoveSpeed.z *
                             ext_TimeStep;
                } else if (targetPed->m_nPedFlags.bInVehicle &&
                           targetPed->m_pMyVehicle) {
                    CVehicle* veh = targetPed->m_pMyVehicle;
                    vec.x += (field<float>(veh, 0x68) +
                              field<float>(veh, 0x74)) *
                             ext_TimeStep;
                    vec.y += (field<float>(veh, 0x6C) +
                              field<float>(veh, 0x78)) *
                             ext_TimeStep;
                    vec.z += (field<float>(veh, 0x70) +
                              field<float>(veh, 0x7C)) *
                             ext_TimeStep;
                }
            } else {
                vec = posOf(target);
            }
            uint8 r = 0, g = 0;
            if (ratio > 0.0f) {
                float t = std::min(ratio, 1.0f);
                r = static_cast<uint8>(
                    static_cast<int32>((1.0f - t) * 255.0f));
                g = static_cast<uint8>(
                    static_cast<int32>(t * 255.0f));
            }
            CVector p = posOf(this);
            float dist = std::sqrt((vec.x - p.x) * (vec.x - p.x) +
                                   (vec.y - p.y) * (vec.y - p.y) +
                                   (vec.z - p.z) * (vec.z - p.z));
            ext_MarkTarget(m_nPedType, vec, r, g, 0, 255,
                           dist / -50.0f + 1.0f, 0);
        }
        // Sprint energy regeneration.
        if (m_eMoveState == PEDMOVE_NONE) {
            if (!(m_nPedFlags.bWasStanding && m_pMyVehicle &&
                  field<int32>(m_pMyVehicle, 0x738) == 10) &&
                data->m_fSprintEnergy <
                    ext_GetFatAndMuscleModifier(7))
                data->m_fSprintEnergy += ext_TimeStep * 0.5f;
        } else if (m_eMoveState == PEDMOVE_RUN) {
            if (data->m_fSprintEnergy <
                ext_GetFatAndMuscleModifier(7))
                data->m_fSprintEnergy +=
                    ext_TimeStep * 0.3f * 0.5f;
        } else if (m_eMoveState != PEDMOVE_SPRINT) {
            if (data->m_fSprintEnergy <
                ext_GetFatAndMuscleModifier(7))
                data->m_fSprintEnergy += ext_TimeStep * 0.5f;
        }
        ext_WeaponUpdate(GetWeapon(), this);
        if (m_nPedState == PED_DIE || m_nPedState == PED_DEAD) {
            if (static_cast<uint32>(m_nPedType) > 1)
                goto end;
            SetWeaponLockOnTarget(nullptr);
            ext_ClearPlayerWeaponMode(ext_TheCamera);
            ext_ClearCrossHair(m_nPedType);
            goto end;
        }
        if (!pad) {
            ProcessAnimGroups();
            goto look;
        }
        if (ext_WeaponJustDown(pad, this, true, false)) {
            eWeaponType type = GetWeapon()->m_eWeaponType;
            bool skip =
                ext_Using1stPersonWeaponMode(ext_TheCamera) &&
                GetWeapon()->m_eState != WEAPONSTATE_OUT_OF_AMMO;
            if (!skip && !ext_GetTaskSwim(m_pPedIntelligence)) {
                if (type == WEAPONTYPE_PARACHUTE)
                    ext_ReportFrontendAudioEvent(ext_AudioEngine,
                                                 0x29, 0.0f,
                                                 1.0f);
                else if (static_cast<uint32>(type - 35) <= 1)
                    ext_ReportFrontendAudioEvent(ext_AudioEngine,
                                                 0x2A, 0.0f,
                                                 1.0f);
            }
        }
        if (IsPedShootable() && m_nPedState != PED_AI_CONTROL &&
            !field<void*>(playerInfoRaw(
                              ext_FindPlayerSlotWithPedPointer(
                                  this)),
                          0xE0))
            ProcessWeaponSwitch(static_cast<CPad*>(pad));
        ProcessAnimGroups();
    look:
        {
            uint8 camIndex = ext_TheCamera[0x5F];
            uint8* cam = ext_TheCamera + camIndex * 0x228;
            if (field<uint16>(cam, 0x186) == 4 &&
                field<int32>(cam, 0x198) == 0) {
                m_nLookTimer = 0;
                float angle = ext_LimitRadianAngle(std::atan2(
                    -field<float>(cam, 0x2E0),
                    field<float>(cam, 0x2E4)));
                if (m_nPedState == PED_ATTACK) {
                    ClearLookFlag();
                } else {
                    float diff =
                        std::fabs(angle - m_fCurrentHeading);
                    if (diff <= 0.52359879f ||
                        diff >= 5.7595868f) {
                        ClearLookFlag();
                    } else {
                        if (diff > 2.617994f &&
                            diff < 3.6651917f) {
                            float a1 = ext_LimitRadianAngle(
                                m_fCurrentHeading - 2.617994f);
                            float a2 = ext_LimitRadianAngle(
                                m_fCurrentHeading + 2.617994f);
                            if (m_fLookHeading != 999999.0f &&
                                !m_nPedFlags.bIsDucking)
                                angle =
                                    std::fabs(a1 - m_fLookHeading) <
                                            std::fabs(a2 -
                                                      m_fLookHeading)
                                        ? a1
                                        : a2;
                        }
                        SetLookFlag(angle, true, false);
                        SetLookTimer(static_cast<uint32>(
                            static_cast<uint32>(ext_TimeStep /
                                                50.0f * 1000.0f) *
                            5.0f));
                    }
                }
            }
        }
        if (m_eMoveState == PEDMOVE_SPRINT &&
            m_nPedFlags.bIsLooking) {
            ClearLookFlag();
            SetLookTimer(250);
        }
        {
            float speed2d = std::sqrt(
                m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                m_vecMoveSpeed.y * m_vecMoveSpeed.y);
            if (speed2d >= 0.1f) {
                data->m_nStandStillTimer = 0;
                data->m_flags &= ~PDF_StoppedMoving;
            } else if (data->m_nStandStillTimer == 0) {
                data->m_nStandStillTimer = ext_TimeMs + 500;
            } else if (ext_TimeMs >
                       static_cast<uint32>(
                           data->m_nStandStillTimer)) {
                data->m_flags |= PDF_StoppedMoving;
            }
        }
        if (data->m_bDontAllowWeaponChange && IsPlayer() &&
            !ext_PadGetTarget(pad0, false))
            data->m_bDontAllowWeaponChange = false;
        if (m_nPedState == PED_SNIPER_MODE ||
            GetWeapon()->m_eState == WEAPONSTATE_FIRING)
            data->m_LastTimeFiring = ext_TimeMs;
        ProcessGroupBehaviour(static_cast<CPad*>(pad));
        if (m_nPedFlags.bInVehicle) {
            ext_RegisterVehicleOfInterest(m_pMyVehicle);
            if (!m_nFlags.bIsVisible)
                goto updateRpHAnim;
            goto padCheck;
        }
        if (m_nFlags.bIsVisible)
            goto padCheck;
    updateRpHAnim:
        UpdateRpHAnim();
        if (!m_nPedFlags.bInVehicle)
            goto waterCheck;
    padCheck:
        if (field<uint16>(pad0, 0x12) != 0 &&
            field<uint16>(pad0, 0x42) == 0) {
            data->m_playersGangActive = 0;
            if (!m_nPhysicalFlags.bIsInWater) {
                data->m_waterCoverPerc = 0;
                goto frameCheck;
            }
            goto water;
        }
        if (field<uint16>(pad0, 0x10) == 0 ||
            field<uint16>(pad0, 0x40) != 0)
            goto waterCheck;
        data->m_playersGangActive = 1;
        if (!m_nPhysicalFlags.bIsInWater) {
            data->m_waterCoverPerc = 0;
            goto frameCheck;
        }
        goto water;
    waterCheck:
        if (!m_nPhysicalFlags.bIsInWater) {
            data->m_waterCoverPerc = 0;
            goto frameCheck;
        }
    water:
        {
            CVector pos = posOf(this);
            if (!ext_GetWaterLevel(pos.x, pos.y, pos.z + 1.5f,
                                   &data->m_waterHeight, true,
                                   nullptr)) {
                m_nPhysicalFlags.bIsInWater = 0;
                goto frameCheck;
            }
            float bottom =
                pos.z + field<float>(&GetColModel(), 0x8);
            float top =
                pos.z + field<float>(&GetColModel(), 0x14);
            if (data->m_waterHeight >= top)
                data->m_waterCoverPerc = 100;
            else if (data->m_waterHeight <= bottom)
                data->m_waterCoverPerc = 0;
            else
                data->m_waterCoverPerc = static_cast<uint8>(
                    static_cast<int32>(
                        (data->m_waterHeight - bottom) /
                        (top - bottom) * 100.0f));
        }
    frameCheck:
        if ((ext_FrameCounter & 0x7F) == 0 &&
            !ext_FindPlayerVehicle(-1, false)) {
            uint8* group = groupOf(this);
            if (group[8] != 0) {
                int32 members = ext_CountMembersExcludingLeader(
                    group + 0x10);
                if (members >= 1 &&
                    ext_FindDistanceToNearestMember(groupOf(this),
                                                    nullptr) >
                        20.0f &&
                    ext_FindDistanceToNearestMember(groupOf(this),
                                                    nullptr) <
                        100.0f &&
                    ext_currArea == 0) {
                    Say(members == 1 ? 0x9E : 0x9D, 0, 1.0f, 0, 0,
                        0);
                    for (int32 i = 0; i < 7; i++) {
                        CPed* member = ext_GetMember(
                            groupOf(this) + 0x10, i);
                        if (member &&
                            std::rand() * 4.6566129e-10f < 0.5f)
                            member->Say(
                                0x5C,
                                static_cast<uint32>(
                                    static_cast<int32>(
                                        (std::rand() & 0xFFFF) *
                                        1.52587890625e-05f *
                                        1500.0f) +
                                    3000),
                                1.0f, 0, 0, 0);
                    }
                }
            }
        }
        if (!m_nPedFlags.bInVehicle &&
            ext_GetLightingTotal(this) <= 0.05f &&
            !ext_WeAreInInteriorTransition())
            Say(0x152, 0, 1.0f, 0, 0, 0);
        if (ext_FindPlayerPed(-1) &&
            ext_GetUsingParachute(
                ext_FindPlayerPed(-1)->m_pPedIntelligence))
            goto end;
        if (!ext_IsLockOnMode() && ext_GetInputType() != 1)
            goto end;
        if (ext_WeaponUsesTargetingButton())
            goto end;
        if (ext_Using1stPersonWeaponMode(ext_TheCamera))
            goto end;
        if (m_nPedState == PED_DRIVING)
            goto end;
        if (ext_GetTaskHold(m_pPedIntelligence, false))
            goto end;
        if (ext_GetTaskSwim(m_pPedIntelligence))
            goto end;
        if (ext_PlayerControlsCrane)
            goto end;
        if (field<int32>(ext_GetWeaponInfo(
                             GetWeapon()->m_eWeaponType, 1),
                         0) == 0)
            goto end;
        if (!ext_TouchIsReleased(1, nullptr, -1))
            goto end;
        data->m_flags &= ~PDF_FreeAiming;
        SetWeaponLockOnTarget(nullptr);
        ext_ClearCrossHair(m_nPedType);
    }
end:
    ext_currentInstanceIndex = savedInstance;
}

EXT(void, ext_GenerateDamageEvent,
    "_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi",
    (CPed*, CEntity*, eWeaponType, int32, int32, int32));

// 0x5C3010
void CPlayerPed::HandlePlayerBreath(bool decrease, float mult) {
    PlayerDataFull* data = dataOf(this);
    if (!ext_CheatsActive[0x46] && decrease) {
        // Byte +0x58A bit4 TERAMATI; Ped.h CPedFlags places
        // bIsDrowning one bit lower (integration conflict).
        if (data->m_fBreath > 0.0f &&
            (field<uint8>(this, 0x58A) & 0x10)) {
            data->m_fBreath =
                std::max(data->m_fBreath - ext_TimeStep * mult,
                         0.0f);
        } else {
            ext_GenerateDamageEvent(
                this, this, WEAPONTYPE_DROWNING,
                static_cast<int32>(ext_TimeStep * mult * 3.0f), 3,
                0);
        }
    } else if (IsAlive() &&
               data->m_fBreath < ext_GetFatAndMuscleModifier(8)) {
        data->m_fBreath += 2.0f * mult * ext_TimeStep;
    }
    data->m_flags &= ~PDF_RequireHandleBreath;
}

// 0x5C310C
void CPlayerPed::Clear3rdPersonMouseTarget() {
    if (m_pMouseLockOnRecruitPed) {
        ext_CleanUpOldReference(
            m_pMouseLockOnRecruitPed,
            reinterpret_cast<CEntity**>(&m_pMouseLockOnRecruitPed));
        m_pMouseLockOnRecruitPed = nullptr;
    }
}

EXTV(uint8, ext_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");

// 0x5C3140
bool CPlayerPed::HandleSprintEnergy(bool sprint, float amount) {
    PlayerDataFull* data = dataOf(this);
    if (sprint) {
        // Players[PlayerInFocus] + 0x188 byte (name BELUM
        // TERBUKTI): infinite sprint when set.
        if (playerInfoRaw(ext_PlayerInFocus)[0x188])
            return true;
        if (amount == 0.0f)
            return true;
        if (data->m_flags & PDF_Adrenaline)
            return true;
        if (data->m_fSprintEnergy <= -150.0f)
            return false;
        data->m_fSprintEnergy =
            std::max(data->m_fSprintEnergy - ext_TimeStep * amount,
                     -150.0f);
        return true;
    }
    if (data->m_fSprintEnergy < ext_GetFatAndMuscleModifier(7))
        data->m_fSprintEnergy += ext_TimeStep * amount * 0.5f;
    return false;
}

// 0x5C3228
void CPlayerPed::ClearWeaponTarget() {
    if (static_cast<uint32>(m_nPedType) > 1)
        return;
    SetWeaponLockOnTarget(nullptr);
    ext_ClearPlayerWeaponMode(ext_TheCamera);
    ext_ClearCrossHair(m_nPedType);
}

EXT(bool, ext_FrenzyOnGoing, "_ZN7CDarkel13FrenzyOnGoingEv", ());
EXT(bool, ext_CycleWeaponRightJustDown,
    "_ZN4CPad24CycleWeaponRightJustDownEv", (void*));
EXT(bool, ext_CycleWeaponLeftJustDown,
    "_ZN4CPad23CycleWeaponLeftJustDownEv", (void*));
EXT(bool, ext_HasWeaponAmmoToBeUsed,
    "_ZN7CWeapon21HasWeaponAmmoToBeUsedEv", (CWeapon*));
EXT(bool, ext_CanBeUsedFor2Player,
    "_ZN7CWeapon19CanBeUsedFor2PlayerEv", (CWeapon*));

// 0x5C3278. Camera-mode bit masks TERAMATI; mode names BELUM
// TERBUKTI. TheCamera+0x80C is a uint16 weapon-mode field.
void CPlayerPed::ProcessWeaponSwitch(CPad* pad) {
    PlayerDataFull* data = dataOf(this);
    auto camMode80C = []() {
        return field<uint16>(ext_TheCamera, 0x80C);
    };
    auto modeInMask = [](uint16 mode, uint64 mask, uint16 limit) {
        return mode <= limit && ((mask >> mode) & 1) != 0;
    };
    // Skip adjustments shared by both cycle directions: in
    // certain camera modes, weapon types 33/34 are stepped
    // over with +1 (both directions, quirk TERAMATI) and
    // types {3,4,19,20,35,36} with the cycle direction.
    auto camSkipAdjust = [&](int32 direction) {
        if (!modeInMask(cameraMode(), 0x47000000000000ull, 0x36))
            return;
        eWeaponType type =
            m_WeaponSlots[data->m_nChosenWeapon].m_eWeaponType;
        if (static_cast<uint32>(type - 33) <= 1) {
            data->m_nChosenWeapon++;
            type =
                m_WeaponSlots[data->m_nChosenWeapon].m_eWeaponType;
        }
        if (type <= 0x24 &&
            ((0x0018001800180018ull >> type) & 1))
            data->m_nChosenWeapon = static_cast<int8>(
                data->m_nChosenWeapon + direction);
    };

    if (ext_FrenzyOnGoing() || m_pAttachToEntity)
        goto chosenCheck;
    if (m_pEntLockOnTarget || (data->m_flags & PDF_FreeAiming) ||
        (data->m_flags & PDF_InVehicleDontAllowWeaponChange) ||
        data->m_bDontAllowWeaponChange ||
        ext_GetTaskJetPack(m_pPedIntelligence))
        goto tailCheck;
    if (ext_CycleWeaponRightJustDown(pad)) {
        if (modeInMask(camMode80C(), 0x0018458400000180ull, 0x34))
            goto tailCheck;
        data->m_nChosenWeapon =
            static_cast<int8>(m_nCurrentWeapon + 1);
        for (;;) {
            camSkipAdjust(+1);
            if (data->m_nChosenWeapon >= 13) {
                data->m_nChosenWeapon = 0;
                break;
            }
            CWeapon* weapon =
                &m_WeaponSlots[data->m_nChosenWeapon];
            if (weapon->m_eWeaponType == WEAPONTYPE_UNARMED ||
                !ext_HasWeaponAmmoToBeUsed(weapon) ||
                (ext_IsCoopGameGoingOn() &&
                 !ext_CanBeUsedFor2Player(weapon))) {
                data->m_nChosenWeapon++;
                continue;
            }
            break;
        }
        goto done;
    }
    if (ext_CycleWeaponLeftJustDown(pad)) {
        if (modeInMask(camMode80C(), 0x0008400400000180ull, 0x33))
            goto tailCheck;
        data->m_nChosenWeapon =
            static_cast<int8>(m_nCurrentWeapon - 1);
        for (;;) {
            camSkipAdjust(-1);
            if (data->m_nChosenWeapon < 0)
                data->m_nChosenWeapon = 12;
            if (data->m_nChosenWeapon == 0)
                break;
            CWeapon* weapon =
                &m_WeaponSlots[data->m_nChosenWeapon];
            if (weapon->m_eWeaponType == WEAPONTYPE_UNARMED ||
                !ext_HasWeaponAmmoToBeUsed(weapon) ||
                (ext_IsCoopGameGoingOn() &&
                 !ext_CanBeUsedFor2Player(weapon))) {
                data->m_nChosenWeapon--;
                continue;
            }
            break;
        }
        goto done;
    }
    goto tailCheck;
done : {
    CPed* player = ext_FindPlayerPed(-1);
    if (static_cast<uint32>(player->m_nPedType) <= 1) {
        player->SetWeaponLockOnTarget(nullptr);
        ext_ClearPlayerWeaponMode(ext_TheCamera);
        ext_ClearCrossHair(player->m_nPedType);
    }
    dataOf(ext_FindPlayerPed(-1))->m_flags &= ~PDF_FreeAiming;
}
tailCheck:
    if (field<int32>(ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                       1),
                     0) == 0)
        goto chosenCheck;
    if (GetWeapon()->m_nAmmoInClip > 0)
        goto chosenCheck;
    if (ext_PadGetWeapon(pad, this, true) &&
        GetWeapon()->m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN)
        goto chosenCheck;
    if (modeInMask(camMode80C(), 0x0008000400000180ull, 0x33))
        return;
    // Auto-switch away from an empty weapon.
    if (GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR &&
        m_WeaponSlots[8].m_eWeaponType ==
            WEAPONTYPE_REMOTE_SATCHEL_CHARGE) {
        data->m_nChosenWeapon = 1;
    } else if (ext_GetTaskJetPack(m_pPedIntelligence)) {
        if (m_WeaponSlots[2].m_eWeaponType == WEAPONTYPE_UNARMED)
            return;
        if (m_WeaponSlots[2].m_nAmmoTotal <= 0)
            return;
        data->m_nChosenWeapon = 2;
    } else if (m_WeaponSlots[5].m_eWeaponType !=
               WEAPONTYPE_UNARMED) {
        data->m_nChosenWeapon = 5;
    } else if (m_WeaponSlots[4].m_eWeaponType !=
               WEAPONTYPE_UNARMED) {
        data->m_nChosenWeapon = 4;
    } else if (m_WeaponSlots[3].m_eWeaponType !=
               WEAPONTYPE_UNARMED) {
        data->m_nChosenWeapon = 3;
    } else {
        data->m_nChosenWeapon =
            static_cast<int8>(m_nCurrentWeapon - 1);
    }
    for (;;) {
        if (data->m_nChosenWeapon < 0) {
            data->m_nChosenWeapon = 0;
            break;
        }
        if (data->m_nChosenWeapon == 5 &&
            m_WeaponSlots[5].m_eWeaponType ==
                static_cast<eWeaponType>(5))
            break;
        if (m_WeaponSlots[data->m_nChosenWeapon].m_nAmmoInClip < 1 ||
            static_cast<uint8>(data->m_nChosenWeapon - 16) <= 2) {
            data->m_nChosenWeapon--;
            continue;
        }
        break;
    }
chosenCheck:
    if (data->m_nChosenWeapon == m_nCurrentWeapon)
        return;
    {
        void* task = ext_GetTaskUseGun(m_pPedIntelligence);
        if (task && field<uint8>(task, 0x18) == 4 &&
            field<void*>(task, 0x40))
            return;
    }
    RemoveWeaponAnims(m_nCurrentWeapon, -1000.0f);
    if (data->m_nChosenWeapon == -1)
        return;
    MakeChangesForNewWeapon(
        m_WeaponSlots[data->m_nChosenWeapon].m_eWeaponType);
}

EXT(bool, ext_Using3rdPersonMouseCam,
    "_ZN4CCam22Using3rdPersonMouseCamEv", (void*));
EXT(bool, ext_CanStrafeOrMouseControl,
    "_ZN4CPed23CanStrafeOrMouseControlEv", (const CPed*));
EXT(void*, ext_GetClumpModelInfo,
    "_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump",
    (void*));
EXT(int32, ext_GetDefaultPlayerMotionGroup,
    "_ZN8CClothes27GetDefaultPlayerMotionGroupEv", ());
EXT(void*, ext_GetAnimAssociation,
    "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId",
    (int32, int32));
EXT(void*, ext_AddAnimation,
    "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
    (void*, int32, int32));
EXT(bool, ext_GetIsWearingBalaclava,
    "_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv", (void*));
EXTV(void*, ext_ms_modelInfoPtrs[],
     "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(char*, ext_ComboData, "_ZN16CTaskSimpleFight12m_aComboDataE");
EXT(const char*, ext_GetAnimBlockName,
    "_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId", (int32));
EXT(void*, ext_GetAnimationBlock,
    "_ZN12CAnimManager17GetAnimationBlockEPKc", (const char*));
EXT(void, ext_AddAnimBlockRef, "_ZN12CAnimManager15AddAnimBlockRefEi",
    (int32));
EXT(void, ext_RemoveAnimBlockRef,
    "_ZN12CAnimManager18RemoveAnimBlockRefEi", (int32));
EXT(void, ext_RequestModel, "_ZN10CStreaming12RequestModelEii",
    (int32, int32));

// 0x5C37E0. Motion-group ids are raw (names BELUM TERBUKTI).
void CPlayerPed::ProcessAnimGroups() {
    PlayerDataFull* data = dataOf(this);
    int32 group = m_motionAnimGroup;
    float heading = data->m_fFPSMoveHeading;
    int32 newGroup;
    if (heading > -0.87266463f && heading < 0.87266463f)
        goto normal;
    if (!ext_Using3rdPersonMouseCam(
            reinterpret_cast<char*>(ext_TheCamera) +
            ext_TheCamera[0x5F] * 0x228 + 0x178) ||
        !ext_CanStrafeOrMouseControl(this))
        goto normal;
    if (group != 0x36)
        goto defaultAdjust;
mouseCheck:
    if (m_nPedType != 1 ||
        field<int32>(ext_ms_modelInfoPtrs[m_nModelIndex], 0x50) ==
            0x36) {
        group = 0x36;
        goto defaultAdjust;
    }
    newGroup =
        field<int32>(ext_ms_modelInfoPtrs[m_nModelIndex], 0x50);
    goto applyGroup;
normal:
    if (!m_pWeaponClump) {
        group = 0;
    } else {
        void* modelInfo = ext_GetClumpModelInfo(m_pWeaponClump);
        if (modelInfo) {
            // CBaseModelInfo virtual slot 5: model type byte.
            auto getType = reinterpret_cast<uint8 (*)(void*)>(
                (*reinterpret_cast<void***>(modelInfo))[5]);
            if ((getType(modelInfo) & 0xFF) != 4) {
                group = 0;
            } else {
                group = field<int32>(modelInfo, 0x50);
                if (static_cast<uint32>(group - 0x23) < 2) {
                    group = 0x39;
                    goto defaultAdjust;
                }
            }
        }
    }
    if (ext_GetTaskJetPack(m_pPedIntelligence)) {
        newGroup = 0x46;
        goto applyGroup;
    }
    if (static_cast<uint32>(group - 5) < 3) {
        group = 0x3F;
        goto defaultAdjust;
    }
    if (group > 0x26)
        goto balaclava;
    if ((0x000000060CA00000ull >> group) & 1) {
        group = 0x3C;
        goto defaultAdjust;
    }
    if ((0x0000000600000200ull >> group) & 1) {
        group = 0x42;
        goto defaultAdjust;
    }
balaclava:
    if (ext_GetIsWearingBalaclava(data->m_pClothes)) {
        newGroup = 0x45;
        goto applyGroup;
    }
    goto mouseCheck;
defaultAdjust:
    newGroup = group + ext_GetDefaultPlayerMotionGroup() - 0x36;
applyGroup:
    if (m_motionAnimGroup != newGroup) {
        static const int32 kAnimIds[5] = {0, 1, 2, 3, 5};
        m_motionAnimGroup = static_cast<AssocGroupId>(newGroup);
        for (int32 animId : kAnimIds) {
            void* assoc = ext_GetAssociation(reinterpret_cast<RpClump*>(m_pRwObject), animId);
            if (!assoc)
                continue;
            void* def = ext_GetAnimAssociation(newGroup, animId);
            if (field<int32>(field<void*>(assoc, 0x28), 0) ==
                field<int32>(field<void*>(def, 0x18), 0))
                continue;
            void* added = ext_AddAnimation(reinterpret_cast<RpClump*>(m_pRwObject), newGroup,
                                           animId);
            field<float>(added, 0x34) = field<float>(assoc, 0x34);
            field<float>(added, 0x30) = field<float>(assoc, 0x30);
            field<float>(assoc, 0x34) = -1000.0f;
            field<uint16>(assoc, 0x46) |= 4;
        }
    }
    // Melee anim block references (+0x5C primary, +0x60 extra).
    {
        void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                       GetWeaponSkill());
        bool w21 = false, w22 = false, w23 = false;
        auto removeRef = [&](int32 offset) {
            int32 ref = field<int32>(data, offset);
            if (!ref)
                return;
            char* block = field<char*>(static_cast<char*>(ext_ms_aAnimAssocGroups) +
                                           ref * 0x20,
                                       0);
            ext_RemoveAnimBlockRef(
                static_cast<int32>((block - static_cast<char*>(ext_ms_aAnimBlocks)) >>
                                   5));
            field<int32>(data, offset) = 0;
        };
        // Returns true when the block is loaded (ref set if it
        // was empty); false when streaming was requested.
        auto ensureRef = [&](int32 offset, int32 animGroup) {
            char* block = field<char*>(static_cast<char*>(ext_ms_aAnimAssocGroups) +
                                           animGroup * 0x20,
                                       0);
            if (!block)
                block = static_cast<char*>(ext_GetAnimationBlock(
                    ext_GetAnimBlockName(animGroup)));
            int32 blockIndex = static_cast<int32>(
                (block - static_cast<char*>(ext_ms_aAnimBlocks)) >> 5);
            if (static_cast<uint8>(block[0x10]) != 1) {
                ext_RequestModel(blockIndex + 0x63E7, 8);
                return false;
            }
            if (!field<int32>(data, offset)) {
                ext_AddAnimBlockRef(blockIndex);
                field<int32>(data, offset) = animGroup;
            }
            return true;
        };
        if (field<int32>(info, 0) != 0 ||
            (field<uint8>(this, 0x585) & 1)) {
            w22 = true;
            goto removePrimary;
        }
        {
            int32 combo = field<int8>(info, 0x6E);
            if (combo == 4) {
                w21 = data->m_MeleeWeaponAnimReferenced != 0;
            } else {
                int32 animGroup = field<int32>(
                    ext_ComboData + combo * 0x88 - 0x220, 0);
                if (animGroup == data->m_MeleeWeaponAnimReferenced) {
                    w21 = false;
                } else {
                    w21 = data->m_MeleeWeaponAnimReferenced != 0;
                    ensureRef(0x5C, animGroup);
                }
            }
        }
        if (m_nExtraMeleeCombo == 4) {
            w23 = w21;
            if (data->m_MeleeWeaponAnimReferencedExtra == 0) {
                w22 = false;
                if (w23)
                    goto removePrimary;
                goto meleeDone;
            }
            if (!w21)
                goto removeExtra;
            w22 = true;
            goto removePrimary;
        }
        {
            int32 animGroup = field<int32>(
                ext_ComboData + m_nExtraMeleeCombo * 0x88 - 0x220,
                0);
            w23 = w21;
            if (animGroup == data->m_MeleeWeaponAnimReferencedExtra) {
                w22 = false;
                if (w23)
                    goto removePrimary;
                goto meleeDone;
            }
            w22 = data->m_MeleeWeaponAnimReferencedExtra != 0;
            if (ensureRef(0x60, animGroup) &&
                data->m_MeleeWeaponAnimReferencedExtra != 0 &&
                !w22) {
                // Ref was just set by ensureRef; original jumps
                // to the w22 check with w22 still false.
                goto meleeDone;
            }
            if (w21)
                goto removePrimary;
            goto meleeDone;
        }
    removePrimary:
        removeRef(0x5C);
        if (w22)
            goto removeExtra;
        goto meleeDone;
    removeExtra:
        removeRef(0x60);
    meleeDone:;
    }
}

EXT(int32, ext_GetInputType, "_ZN4CHID12GetInputTypeEv", ());
EXT(int32, ext_CountMembersExcludingLeader,
    "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
    (void*));
EXT(CPed*, ext_GetMember,
    "_ZNK19CPedGroupMembership9GetMemberEi", (void*, int32));
EXT(bool, ext_GetGroupControlForward,
    "_ZN4CPad22GetGroupControlForwardEbb", (CPad*, bool, bool));
EXT(bool, ext_GetGroupControlBack, "_ZN4CPad19GetGroupControlBackEbb",
    (CPad*, bool, bool));
EXT(bool, ext_GroupControlForwardJustDown,
    "_ZN4CPad27GroupControlForwardJustDownEb", (CPad*, bool));
EXT(bool, ext_GroupControlBackJustDown,
    "_ZN4CPad24GroupControlBackJustDownEb", (CPad*, bool));
EXTV(float, ext_TimeStepNonClipped,
     "_ZN6CTimer22ms_fTimeStepNonClippedE");
EXTV(void*, ext_ms_pPedPool, "_ZN6CPools11ms_pPedPoolE");
EXT(uint32, ext_GetPedFlag, "_ZN8CPedType10GetPedFlagEi", (int32));
EXT(void, ext_SetAsAcquaintance,
    "_ZN13CAcquaintance17SetAsAcquaintanceEij", (void*, int32,
                                                  uint32));
EXT(void, ext_ClearAsAcquaintance,
    "_ZN13CAcquaintance19ClearAsAcquaintanceEij", (void*, int32,
                                                    uint32));

// 0x5C3C70
void CPlayerPed::ProcessGroupBehaviour(CPad* pad) {
    PlayerDataFull* data = dataOf(this);
    CEntity* target = m_pEntLockOnTarget;
    if (!target)
        target = m_pEntMagnetizeTarget;
    if (!target && ext_GetInputType() == 2)
        target = m_pMouseLockOnRecruitPed;
    int32 members =
        ext_CountMembersExcludingLeader(groupOf(this) + 0x10);
    bool hasGangMember = false;
    bool targetInGroup = false;
    if (!ext_FindPlayerVehicle(-1, false) && members >= 1) {
        for (int32 i = 0; i < members; i++) {
            CPed* member =
                ext_GetMember(groupOf(this) + 0x10, i);
            if (member && member == target)
                targetInGroup = true;
            if (member && member->m_nPedType == 8)
                hasGangMember = true;
        }
    }
    bool noTargetWithMembers = members > 0 && !target;
    auto holdMs = []() {
        return static_cast<uint32>(ext_TimeStepNonClipped / 50.0f *
                                   1000.0f);
    };
    // Forward (recruit / follow).
    if (!ext_FindPlayerVehicle(-1, false) &&
        noTargetWithMembers) {
        if (ext_GetGroupControlForward(pad, hasGangMember, true)) {
            data->m_DPadUpPressedInMilliseconds = static_cast<uint16>(
                data->m_DPadUpPressedInMilliseconds + holdMs());
            if (data->m_DPadUpPressedInMilliseconds == 0x4B0 &&
                !(data->m_flags & PDF_GroupStuffDisabled))
                DisbandPlayerGroup();
            goto back;
        }
    } else if (target &&
               (field<uint8>(target, 0x5A) & 7) == 3 &&
               (field<int32>(target, 0x720) == 8 ||
                ext_CheatsActive[0x54] || ext_CheatsActive[0x55] ||
                ext_CheatsActive[0x56])) {
        if (!targetInGroup &&
            ext_GetGroupControlForward(pad, true, false) &&
            !(data->m_flags & PDF_GroupStuffDisabled))
            MakeThisPedJoinOurGroup(
                static_cast<CPed*>(target));
        data->m_DPadUpPressedInMilliseconds = 0;
    } else if (noTargetWithMembers &&
               ext_GroupControlForwardJustDown(pad,
                                               hasGangMember)) {
        TellGroupToStartFollowingPlayer(true, true, false);
        data->m_DPadUpPressedInMilliseconds = 0;
    }
back:
    // Back (disband / stay).
    if (!(data->m_flags & PDF_GroupStuffDisabled)) {
        if (!ext_FindPlayerVehicle(-1, false) &&
            noTargetWithMembers) {
            if (ext_GetGroupControlBack(pad, hasGangMember,
                                        true)) {
                data->m_DPadDownPressedInMilliseconds = static_cast<uint16>(
                    data->m_DPadDownPressedInMilliseconds + holdMs());
                if (data->m_DPadDownPressedInMilliseconds >= 0x4B0)
                    DisbandPlayerGroup();
                goto pool;
            }
        } else if (target &&
                   (field<uint8>(target, 0x5A) & 7) == 3 &&
                   field<int32>(target, 0x720) == 8) {
            if (!targetInGroup &&
                ext_GetGroupControlBack(pad, true, false) &&
                static_cast<uint32>(m_nPedType) <= 1)
                ClearWeaponTarget();
            data->m_DPadDownPressedInMilliseconds = 0;
        } else if (noTargetWithMembers &&
                   ext_GroupControlBackJustDown(pad,
                                                hasGangMember)) {
            TellGroupToStartFollowingPlayer(false, true, false);
            data->m_DPadDownPressedInMilliseconds = 0;
        }
    }
pool:
    if ((ext_FrameCounter & 0x1F) == 6) {
        char* pool = static_cast<char*>(ext_ms_pPedPool);
        int32 count = field<int32>(pool, 0x10);
        int8* flags = field<int8*>(pool, 0x8);
        char* objects = field<char*>(pool, 0x0);
        for (int32 i = count - 1; i >= 0; i--) {
            if (flags[i] < 0)
                continue;
            CPed* ped =
                reinterpret_cast<CPed*>(objects + i * 0x9C8);
            if (!ped || ped->m_nPedType != 8)
                continue;
            int32 wantedLevel = field<int32>(
                dataOf(ext_FindPlayerPed(-1))->m_Wanted, 0x2C);
            uint32 flag = ext_GetPedFlag(6);
            if (wantedLevel >= 1)
                ext_SetAsAcquaintance(
                    reinterpret_cast<char*>(ped) + 0x63C, 4, flag);
            else
                ext_ClearAsAcquaintance(
                    reinterpret_cast<char*>(ped) + 0x63C, 4, flag);
        }
    }
}

EXT(float, ext_GetLightingTotal,
    "_ZNK9CPhysical16GetLightingTotalEv", (const void*));

// 0x5C40B8
bool CPlayerPed::IsHidden() const {
    if (field<uint8>(this, 0x585) & 1)
        return false;
    return ext_GetLightingTotal(this) <= 0.05f;
}

// 0x5C40EC (same re-apply loop as ProcessAnimGroups)
void CPlayerPed::ReApplyMoveAnims() {
    static const int32 kAnimIds[5] = {0, 1, 2, 3, 5};
    for (int32 animId : kAnimIds) {
        void* assoc = ext_GetAssociation(reinterpret_cast<RpClump*>(m_pRwObject), animId);
        if (!assoc)
            continue;
        void* def = ext_GetAnimAssociation(m_motionAnimGroup, animId);
        if (field<int32>(field<void*>(assoc, 0x28), 0) ==
            field<int32>(field<void*>(def, 0x18), 0))
            continue;
        void* added =
            ext_AddAnimation(reinterpret_cast<RpClump*>(m_pRwObject), m_motionAnimGroup, animId);
        field<float>(added, 0x34) = field<float>(assoc, 0x34);
        field<float>(added, 0x30) = field<float>(assoc, 0x30);
        field<float>(assoc, 0x34) = -1000.0f;
        field<uint16>(assoc, 0x46) |= 4;
    }
}

EXTV(float, ext_SprintThreshold, "PLAYER_SPRINT_THRESHOLD");
EXTV(float, ext_SprintSet, "PLAYER_SPRINT_SET");

// 0x5C41A0. PLAYER_SPRINT_SET stride 0x20, factor at +0x1C.
float CPlayerPed::GetButtonSprintResults(eSprintType type) {
    float counter = dataOf(this)->m_fSprintControlCounter;
    if (counter > ext_SprintThreshold) {
        float factor = (&ext_SprintSet)[type * 8 + 7];
        return std::max(counter / ext_SprintThreshold - 1.0f,
                        0.0f) *
                   factor +
               1.0f;
    }
    return counter > 0.0f ? 1.0f : 0.0f;
}

EXT(int32, ext_GetWeaponSkillType,
    "_ZN4CPed14GetWeaponSkillE11eWeaponType", (CPed*, eWeaponType));

// 0x5C4204. The pad lookup result is unused (quirk TERAMATI:
// pedType other than 0/1 skips it entirely).
bool CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType type,
                                         bool always) {
    if (m_nPedType == 0)
        ext_GetPad(0);
    else if (m_nPedType == 1)
        ext_GetPad(1);
    int32 slot = field<int32>(
        ext_GetWeaponInfo(type, 1), 0x14);
    eWeaponType current = m_WeaponSlots[slot].m_eWeaponType;
    if (current == type || current == WEAPONTYPE_UNARMED)
        return true;
    if (always)
        return true;
    if (ext_GetTaskJetPack(m_pPedIntelligence) &&
        slot == m_nCurrentWeapon) {
        void* info = ext_GetWeaponInfo(
            current, static_cast<int8>(
                         ext_GetWeaponSkillType(this, current)));
        if (field<uint8>(info, 0x18) & 2) {
            info = ext_GetWeaponInfo(
                current,
                static_cast<int8>(
                    ext_GetWeaponSkillType(this, current)));
            if (field<uint8>(info, 0x18) & 2)
                return false;
        }
    }
    if ((m_nPedState == PED_DRIVING ||
         m_nPedState == PED_ENTER_CAR) &&
        slot == m_nCurrentWeapon)
        return false;
    return true;
}

// 0x5C4310
void CPlayerPed::ProcessPlayerWeapon(CPad*) {}

// 0x5C4314
void CPlayerPed::MakeChangesForNewWeapon(int32 slot) {
    if (slot == -1)
        return;
    MakeChangesForNewWeapon(m_WeaponSlots[slot].m_eWeaponType);
}

// 0x5C4330
void CPlayerPed::PickWeaponAllowedFor2Player() {
    PlayerDataFull* data = dataOf(this);
    if (!ext_CanBeUsedFor2Player(
            &m_WeaponSlots[data->m_nChosenWeapon]))
        data->m_nChosenWeapon = 0;
}

EXT(void, ext_SetNewPlayerWeaponMode,
    "_ZN7CCamera22SetNewPlayerWeaponModeEsss", (void*, int16,
                                                int16, int16));

// 0x5C436C (pad unused)
void CPlayerPed::UpdateCameraWeaponModes(CPad*) {
    switch (GetWeapon()->m_eWeaponType) {
    case WEAPONTYPE_MICRO_UZI:
        ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x22, 0, 0);
        break;
    case WEAPONTYPE_M4:
        ext_SetNewPlayerWeaponMode(ext_TheCamera, 7, 0, 0);
        break;
    case WEAPONTYPE_SNIPERRIFLE:
        ext_SetNewPlayerWeaponMode(ext_TheCamera, 8, 0, 0);
        break;
    case WEAPONTYPE_ROCKETLAUNCHER:
        ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x33, 0, 0);
        break;
    case WEAPONTYPE_CAMERA:
        ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x2E, 0, 0);
        break;
    default:
        ext_ClearPlayerWeaponMode(ext_TheCamera);
        break;
    }
}

EXT(void, ext_StopWeaponEffect, "_ZN7CWeapon16StopWeaponEffectEv",
    (CWeapon*));
EXT(void, ext_SetCurrentWeapon,
    "_ZN4CPed16SetCurrentWeaponE11eWeaponType", (CPed*,
                                                eWeaponType));

// 0x5C43FC
void CPlayerPed::MakeChangesForNewWeapon(eWeaponType type) {
    PlayerDataFull* data = dataOf(this);
    ext_StopWeaponEffect(GetWeapon());
    if (m_nPedState == PED_ANSWER_MOBILE)
        ext_ClearPlayerWeaponMode(ext_TheCamera);
    ext_SetCurrentWeapon(this, type);
    data->m_nChosenWeapon = m_nCurrentWeapon;
    data->m_fAttackButtonCounter = 0;
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    int32 clipSize = field<int16>(info, 0x20);
    CWeapon* weapon = GetWeapon();
    weapon->m_nAmmoInClip =
        weapon->m_nAmmoTotal < clipSize ? weapon->m_nAmmoTotal
                                        : clipSize;
    uint32 infoFlags = field<uint32>(info, 0x18);
    if (!(infoFlags & 1) &&
        static_cast<uint32>(m_nPedType) <= 1) {
        SetWeaponLockOnTarget(nullptr);
        ext_ClearPlayerWeaponMode(ext_TheCamera);
        ext_ClearCrossHair(m_nPedType);
        infoFlags = field<uint32>(info, 0x18);
    }
    if (!(infoFlags & 8))
        data->m_flags &= ~PDF_FreeAiming;
    void* assoc = ext_GetAssociation(reinterpret_cast<RpClump*>(m_pRwObject), 0xE0);
    if (assoc)
        field<uint16>(assoc, 0x46) |= 9;
    ext_ClearPlayerWeaponMode(ext_TheCamera);
}

// 0x5C4528
float CPlayerPed::GetWeaponRadiusOnScreen() {
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    if (field<int32>(info, 0) == 0)
        return 0.0f;
    float radius = 0.5f / field<float>(info, 0x38);
    if (static_cast<uint32>(GetWeapon()->m_eWeaponType - 25) >=
        3) {
        float scale =
            std::min(15.0f / field<float>(info, 0x8), 1.0f);
        radius *= scale;
        float grown =
            dataOf(this)->m_fAttackButtonCounter * 0.5f * radius +
            radius;
        radius = (field<uint8>(this, 0x587) & 4)
                     ? grown
                     : grown * 0.5f;
    }
    return std::max(radius, 0.2f);
}

// 0x5C45CC
bool CPlayerPed::PedCanBeTargettedVehicleWise(CPed*) {
    return true;
}

EXT(void, ext_GetBonePosition,
    "_ZN4CPed15GetBonePositionER5RwV3djb", (CPed*, CVector&,
                                             uint32, bool));
EXT(bool, ext_ProcessLineOfSight,
    "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
    (const CVector&, const CVector&, void*, CEntity*&, bool, bool,
     bool, bool, bool, bool, bool, bool));

// 0x5C45D4 (file-local helper, not a ledger row)
static bool LOSBlockedBetweenPeds(CEntity* from, CEntity* to) {
    CVector start(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f);
    if ((field<uint8>(from, 0x5A) & 7) == 3) {
        ext_GetBonePosition(static_cast<CPed*>(from), start, 4,
                            false);
        if (field<uint8>(from, 0x587) & 4)
            start.z += 0.35f;
    } else {
        start = posOf(from);
    }
    if ((field<uint8>(to, 0x5A) & 7) == 3)
        ext_GetBonePosition(static_cast<CPed*>(to), end, 4,
                            false);
    else
        end = posOf(to);
    alignas(8) char colPoint[0x40] = {};
    CEntity* hit = nullptr;
    bool blocked = ext_ProcessLineOfSight(
        start, end, colPoint, hit, true, false, false, true,
        false, false, true, false);
    return blocked && hit != to;
}

EXT(void, ext_FindObjectsInRange,
    "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
    (const CVector&, float, bool, int16*, int16, CEntity**, bool,
     bool, bool, bool, bool));
EXT(bool, ext_IsTag, "_ZN11CTagManager5IsTagEPK7CEntity",
    (const CEntity*));
EXT(int32, ext_GetTagAlpha, "_ZN11CTagManager8GetAlphaEP7CEntity",
    (CEntity*));

// 0x5C470C
CEntity* CPlayerPed::FindSprayableBuilding() {
    CVector centre = posOf(this);
    // Forward vector from matrix row at +0x10 (TERAMATI);
    // without a matrix the loads read the simple transform
    // area (quirk preserved via raw reads).
    char* matrix = field<char*>(this, 0x18);
    CVector forward(field<float>(matrix, 0x10),
                    field<float>(matrix, 0x14),
                    field<float>(matrix, 0x18));
    centre.x += forward.x * 8.0f;
    centre.y += forward.y * 8.0f;
    centre.z += forward.z * 8.0f;
    CEntity* objects[15] = {};
    int16 count = 0;
    ext_FindObjectsInRange(centre, 8.0f, false, &count, 15,
                           objects, true, false, false, false,
                           false);
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    float rangeSq = field<float>(info, 0x4);
    rangeSq *= rangeSq;
    CEntity* best = nullptr;
    float bestAngle = 6.2831855f;
    for (int32 i = 0; i < count; i++) {
        CEntity* object = objects[i];
        if (!ext_IsTag(object))
            continue;
        if (((~ext_GetTagAlpha(object)) & 0xFF) == 0)
            continue;
        CVector delta = posOf(object) - posOf(this);
        float distSq = delta.x * delta.x + delta.y * delta.y +
                       delta.z * delta.z;
        if (distSq >= rangeSq)
            continue;
        float angle = std::atan2(-delta.x, delta.y);
        float heading;
        if (matrix)
            heading = std::atan2(-forward.x, forward.y);
        else
            heading = field<float>(this, 0x14);
        float diff = angle - heading;
        if (diff < -3.1415927f) {
            diff += 6.2831855f;
            if (diff >= bestAngle)
                continue;
        } else {
            if (diff > 3.1415927f)
                diff -= 6.2831855f;
            if (diff >= bestAngle)
                continue;
        }
        bestAngle = diff;
        best = object;
    }
    if (best && LOSBlockedBetweenPeds(this, best))
        return nullptr;
    return best;
}

EXT(bool, ext_IsFreeAimMode, "_ZN14MobileSettings13IsFreeAimModeEv",
    ());
EXT(bool, ext_UseFreeAimMagnetize, "_ZN4CPed19UseFreeAimMagnetizeEv",
    (CPed*));
EXT(float, ext_TargetWeaponRangeMultiplier,
    "_ZN7CWeapon27TargetWeaponRangeMultiplierEP7CEntityS1_",
    (CEntity*, CEntity*));
EXT(float, ext_GetATanOfXY, "_ZN8CGeneral11GetATanOfXYEff",
    (float, float));
EXT(float, ext_LimitRadianAngle, "_ZN8CGeneral16LimitRadianAngleEf",
    (float));
EXT(bool, ext_AreInSameGroup,
    "_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_",
    (const CPed*, const CPed*));
EXTV(uint8, ext_bPlayersCannotTargetEachother,
     "_ZN10CGameLogic29bPlayersCannotTargetEachotherE");
EXTV(void*, ext_ms_pObjectPool, "_ZN6CPools14ms_pObjectPoolE");
EXTV(void*, ext_ms_pVehiclePool, "_ZN6CPools15ms_pVehiclePoolE");
EXT(bool, ext_ObjectCanBeTargetted, "_ZN7CObject14CanBeTargettedEv",
    (void*));

// Pool walk helper mirroring the inlined CPool iteration
// (reverse order, sign-bit flag = free slot, TERAMATI).
template <typename F>
static void forEachPoolReverse(void* pool, int32 stride, F&& fn) {
    char* p = static_cast<char*>(pool);
    int32 count = field<int32>(p, 0x10);
    int8* flags = field<int8*>(p, 0x8);
    char* objects = field<char*>(p, 0x0);
    for (int32 i = count - 1; i >= 0; i--) {
        if (flags[i] < 0)
            continue;
        char* item = objects + i * stride;
        if (!item)
            continue;
        fn(item);
    }
}

// Shared "too high above target" gate (TERAMATI in
// FindWeaponLockOnTarget pools and CanIKReachThisTarget):
// weapon-info flags byte +0x18 bit1 bypasses; otherwise
// playerZ - targetZ must not exceed the 2D distance.
static bool targetTooFarBelow(CPlayerPed* self, CVector targetPos,
                              eWeaponType type) {
    void* info = ext_GetWeaponInfo(
        type, static_cast<int8>(ext_GetWeaponSkillType(self, type)));
    if (field<uint8>(info, 0x18) & 2)
        return false;
    CVector pos = posOf(self);
    float dx = targetPos.x - pos.x;
    float dy = targetPos.y - pos.y;
    float dist2d = std::sqrt(dx * dx + dy * dy);
    return pos.z - targetPos.z > dist2d;
}

// 0x5C494C
bool CPlayerPed::FindWeaponLockOnTarget() {
    if (ext_IsFreeAimMode() && !ext_UseFreeAimMagnetize(this) &&
        ext_GetInputType() != 1)
        return false;
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    CEntity* current = ext_UseFreeAimMagnetize(this)
                           ? m_pEntMagnetizeTarget
                           : m_pEntLockOnTarget;
    if (current) {
        CVector targetPos = posOf(current);
        CVector pos = posOf(this);
        bool deadPed =
            (field<uint8>(current, 0x5A) & 7) == 3 &&
            (field<int32>(current, 0x54C) & ~1) == 0x36;
        float range = field<float>(info, 0x4) *
                      ext_TargetWeaponRangeMultiplier(current,
                                                      this);
        float dx = targetPos.x - pos.x;
        float dy = targetPos.y - pos.y;
        if (!deadPed && std::sqrt(dx * dx + dy * dy) <= range)
            return true;
        SetWeaponLockOnTarget(nullptr);
        return FindWeaponLockOnTarget(); // tail recursion TERAMATI
    }
    if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SPRAYCAN) {
        CEntity* building = FindSprayableBuilding();
        if (!building)
            return false;
        SetWeaponLockOnTarget(building);
        dataOf(this)->m_bDontAllowWeaponChange = true;
        return true;
    }
    float camAngle = ext_LimitRadianAngle(ext_GetATanOfXY(
        field<float>(ext_TheCamera, 0x980),
        field<float>(ext_TheCamera, 0x984)));
    char* matrix = field<char*>(this, 0x18);
    float pedAngle = ext_LimitRadianAngle(ext_GetATanOfXY(
        field<float>(matrix, 0x10), field<float>(matrix, 0x14)));
    CEntity* best = nullptr;
    float bestPriority = 0.0f;
    auto evaluate = [&](CEntity* entity, float range) {
        EvaluateTarget(entity, &best, &bestPriority, range,
                       camAngle, true);
        EvaluateTarget(entity, &best, &bestPriority, range,
                       pedAngle, false);
    };
    forEachPoolReverse(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        if (ped == this)
            return;
        if ((ped->m_nPedState & ~1) == 0x36)
            return;
        if (field<uint8>(ped, 0x58B) & 0x10)
            return;
        if (ext_AreInSameGroup(ped, this))
            return;
        if (targetTooFarBelow(this, posOf(ped),
                              GetWeapon()->m_eWeaponType))
            return;
        if (ped->m_nPedType == 0 || ped->m_nPedType == 1) {
            if (ext_bPlayersCannotTargetEachother)
                return;
        }
        float range = field<float>(info, 0x4) *
                      ext_TargetWeaponRangeMultiplier(ped, this);
        if (GetWeapon()->m_eWeaponType ==
            WEAPONTYPE_EXTINGUISHER)
            range = 5.0f;
        evaluate(ped, range);
    });
    forEachPoolReverse(ext_ms_pObjectPool, 0x220, [&](char* item) {
        if (!ext_ObjectCanBeTargetted(item))
            return;
        if (field<uint8>(item, 0x1A4) & 0x40)
            return;
        if (!field<void*>(item, 0x20))
            return;
        CEntity* object = reinterpret_cast<CEntity*>(item);
        if (targetTooFarBelow(this, posOf(object),
                              GetWeapon()->m_eWeaponType))
            return;
        float range = field<float>(info, 0x4) *
                      ext_TargetWeaponRangeMultiplier(object,
                                                      this);
        evaluate(object, range);
    });
    if (ext_IsCoopGameGoingOn()) {
        forEachPoolReverse(ext_ms_pVehiclePool, 0xC68,
                           [&](char* item) {
            if (field<uint8>(item, 0x67) & 0x20)
                return;
            if (field<int32>(item, 0x738) == 10)
                return;
            CEntity* vehicle = reinterpret_cast<CEntity*>(item);
            if (targetTooFarBelow(this, posOf(vehicle),
                                  GetWeapon()->m_eWeaponType))
                return;
            float range = field<float>(info, 0x4) *
                          ext_TargetWeaponRangeMultiplier(vehicle,
                                                          this);
            evaluate(vehicle, range);
        });
    }
    if (best) {
        dataOf(this)->m_bDontAllowWeaponChange = true;
        SetWeaponLockOnTarget(best);
    }
    return best != nullptr;
}

// 0x5C4F90 (bool arg unused)
bool CPlayerPed::CanIKReachThisTarget(CVector pos, CWeapon* weapon,
                                      bool) {
    return !targetTooFarBelow(this, pos, weapon->m_eWeaponType);
}

EXT(bool, ext_CalcScreenCoors,
    "_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb",
    (const CVector&, CVector*, float*, float*, bool, bool));

// 0x5C5020
void CPlayerPed::EvaluateTarget(CEntity* target,
                                CEntity** outTarget,
                                float* outPriority,
                                float maxDistance,
                                float compensation, bool arg) {
    CVector delta = posOf(target) - posOf(this);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);
    if (dist > maxDistance)
        return;
    if (arg) {
        CVector screen(0.0f, 0.0f, 0.0f);
        CVector targetPos = posOf(target);
        if (!ext_CalcScreenCoors(targetPos, &screen, nullptr,
                                 nullptr, true, true))
            return;
    }
    if (DoesTargetHaveToBeBroken(target, GetWeapon()))
        return;
    float angle = ext_LimitRadianAngle(
        ext_GetATanOfXY(delta.x, delta.y));
    float score =
        std::max(std::fabs(angle - compensation) * -0.78539819f +
                     1.0f,
                 0.0f);
    if (dist > 1.0f)
        score *= 1.0f / std::sqrt(std::sqrt(dist));
    score *= FindTargetPriority(target);
    if (score <= *outPriority)
        return;
    if (LOSBlockedBetweenPeds(this, target))
        return;
    *outTarget = target;
    *outPriority = score;
}

EXTV(uint8, ext_RsGlobal[], "RsGlobal");
EXT(void, ext_FontSetFontStyle, "_ZN5CFont12SetFontStyleEh",
    (uint8));
EXT(void, ext_FontSetBackground, "_ZN5CFont13SetBackgroundEhh",
    (uint8, uint8));
EXT(void, ext_FontSetScale, "_ZN5CFont8SetScaleEf", (float));
EXT(void, ext_FontSetOrientation, "_ZN5CFont14SetOrientationEh",
    (uint8));
EXT(void, ext_FontSetCentreSize, "_ZN5CFont13SetCentreSizeEf",
    (float));
EXT(void, ext_FontSetProportional, "_ZN5CFont15SetProportionalEh",
    (uint8));
EXT(void, ext_RGBAConstruct, "_ZN5CRGBAC1Ehhhh",
    (void*, uint8, uint8, uint8, uint8));
EXT(void, ext_FontSetColor, "_ZN5CFont8SetColorE5CRGBA", (void*));
EXT(void, ext_FontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
    (void*));
EXT(void, ext_FontSetEdge, "_ZN5CFont7SetEdgeEa", (int8));
EXT(void, ext_GetHeadAndFootPositions,
    "_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b",
    (CPed*, CVector&, CVector&, bool));
EXT(const char*, ext_GetPedStateString,
    "_ZN4CPed17GetPedStateStringEv", (CPed*));
EXT(void, ext_AsciiToGxtChar, "_Z14AsciiToGxtCharPKcPt",
    (const char*, uint16*));
EXT(void, ext_FontPrintString, "_ZN5CFont11PrintStringEffPt",
    (float, float, uint16*));
EXT(void, ext_DrawBarChart,
    "_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_",
    (float, float, uint16, uint8, float, int8, uint8, uint8,
     void*, void*));

// 0x5C51B0. Debug overlay; RsGlobal +0x8/+0xC are the screen
// width/height ints (names BELUM TERBUKTI).
void CPlayerPed::DisplayTargettingDebug() {
    ext_FontSetFontStyle(1);
    ext_FontSetBackground(0, 0);
    float screenH =
        static_cast<float>(field<int32>(ext_RsGlobal, 0xC));
    float screenW =
        static_cast<float>(field<int32>(ext_RsGlobal, 0x8));
    ext_FontSetScale(screenH / 448.0f);
    ext_FontSetOrientation(0);
    ext_FontSetCentreSize(screenW / 640.0f * 640.0f);
    ext_FontSetProportional(1);
    alignas(4) uint8 white[4], black[4];
    ext_RGBAConstruct(white, 255, 255, 255, 255);
    ext_FontSetColor(white);
    ext_RGBAConstruct(black, 0, 0, 0, 255);
    ext_FontSetDropColor(black);
    ext_FontSetEdge(0);
    auto printState = [&](CPed* ped, CVector& headScreen,
                          CVector& footScreen) {
        uint16 text[128];
        ext_AsciiToGxtChar(ext_GetPedStateString(ped), text);
        ext_FontPrintString((headScreen.x + footScreen.x) * 0.5f,
                            headScreen.y, text);
    };
    CVector head(0, 0, 0), foot(0, 0, 0), headScreen(0, 0, 0),
        footScreen(0, 0, 0);
    ext_GetHeadAndFootPositions(this, head, foot, true);
    if (ext_CalcScreenCoors(head, &headScreen, nullptr, nullptr,
                            true, true) &&
        ext_CalcScreenCoors(foot, &footScreen, nullptr, nullptr,
                            true, true))
        printState(this, headScreen, footScreen);
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    float camAngle = ext_LimitRadianAngle(ext_GetATanOfXY(
        field<float>(ext_TheCamera, 0x980),
        field<float>(ext_TheCamera, 0x984)));
    char* matrix = field<char*>(this, 0x18);
    float pedAngle = ext_LimitRadianAngle(ext_GetATanOfXY(
        field<float>(matrix, 0x10), field<float>(matrix, 0x14)));
    forEachPoolReverse(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        if (ped == this)
            return;
        if ((ped->m_nPedState & ~1) == 0x36)
            return;
        if (field<uint8>(ped, 0x58B) & 0x10)
            return;
        if (ext_AreInSameGroup(ped, this))
            return;
        if (targetTooFarBelow(this, posOf(ped),
                              GetWeapon()->m_eWeaponType))
            return;
        if ((ped->m_nPedType == 0 || ped->m_nPedType == 1) &&
            ext_bPlayersCannotTargetEachother)
            return;
        ext_GetHeadAndFootPositions(ped, head, foot, true);
        if (!ext_CalcScreenCoors(head, &headScreen, nullptr,
                                 nullptr, true, true))
            return;
        if (!ext_CalcScreenCoors(foot, &footScreen, nullptr,
                                 nullptr, true, true))
            return;
        headScreen.x = std::clamp(headScreen.x, 0.0f, screenW);
        footScreen.x = std::clamp(footScreen.x, 0.0f, screenW);
        headScreen.y = std::clamp(headScreen.y, 0.0f, screenH);
        footScreen.y = std::clamp(footScreen.y, 0.0f, screenH);
        float range = field<float>(info, 0x4) *
                      ext_TargetWeaponRangeMultiplier(ped, this);
        CVector delta = posOf(ped) - posOf(this);
        float dist = std::sqrt(delta.x * delta.x +
                               delta.y * delta.y +
                               delta.z * delta.z);
        if (dist >= range)
            return;
        {
            uint16 text[128];
            ext_AsciiToGxtChar(ext_GetPedStateString(ped), text);
        }
        ext_FontSetScale(screenH / 448.0f * 0.7f);
        float distFactor = 1.0f / std::sqrt(std::sqrt(dist));
        float angle = ext_LimitRadianAngle(
            ext_GetATanOfXY(delta.x, delta.y));
        float scores[2];
        for (int32 i = 0; i < 2; i++) {
            float compensation = i == 0 ? camAngle : pedAngle;
            float score = std::max(
                std::fabs(angle - compensation) * -0.78539819f +
                    1.0f,
                0.0f);
            if (dist > 1.0f)
                score *= distFactor;
            scores[i] = score;
            alignas(4) uint8 colour[4], shadow[4] = {};
            if (i == 0)
                ext_RGBAConstruct(colour, 255, 0, 0, 255);
            else
                ext_RGBAConstruct(colour, 0, 255, 0, 255);
            ext_RGBAConstruct(shadow, 0, 0, 0, 0);
            float barY = headScreen.y +
                         (footScreen.y - headScreen.y) * 0.1f *
                             static_cast<float>(i);
            ext_DrawBarChart(
                headScreen.x, barY - 1.0f,
                static_cast<uint16>(footScreen.x - headScreen.x),
                static_cast<uint8>(
                    (footScreen.y - headScreen.y) * 0.1f),
                score * 100.0f, 0, 0, 0, colour, shadow);
        }
        auto bar = [&](float yFrac, float value,
                       uint8 r, uint8 g, uint8 b) {
            alignas(4) uint8 colour[4], shadow[4];
            ext_RGBAConstruct(colour, r, g, b, 255);
            ext_RGBAConstruct(shadow, 0, 0, 0, 0);
            float barY = headScreen.y +
                         (footScreen.y - headScreen.y) * yFrac;
            ext_DrawBarChart(
                headScreen.x, barY - 1.0f,
                static_cast<uint16>(footScreen.x - headScreen.x),
                static_cast<uint8>(
                    (footScreen.y - headScreen.y) * 0.1f),
                value, 0, 0, 0, colour, shadow);
        };
        bar(0.2f, FindTargetPriority(ped) * 100.0f, 0, 0, 255);
        if (LOSBlockedBetweenPeds(this, ped)) {
            bar(0.3f, 100.0f, 255, 0, 0);
        } else {
            float best = scores[0] <= scores[1] ? scores[1]
                                                : scores[0];
            bar(0.3f, best * FindTargetPriority(ped) * 300.0f,
                255, 255, 255);
        }
    });
}

EXT(void*, ext_FindActiveTaskByType,
    "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
    (const void*, int32));

// 0x5C597C
float CPlayerPed::FindTargetPriority(CEntity* entity) {
    uint32 type = field<uint8>(entity, 0x5A) & 7;
    if (type == 2)
        return 0.03f;
    if (type == 4) {
        if ((field<uint8>(entity, 0x1A0) | 4) == 6)
            return 0.1f;
        return 0.03f;
    }
    if (type != 3)
        return 0.1f;
    CPed* ped = static_cast<CPed*>(entity);
    float priority = field<uint8>(ped, 0x548) == 2 ? 0.25f : 0.1f;
    if (ped->m_nPedType == 8)
        priority = 0.06f;
    if (field<uint8>(ped, 0x585) & 1) {
        void* vehicle = field<void*>(ped, 0x708);
        if (vehicle && field<int32>(vehicle, 0x738) == 6)
            priority = 0.01f;
        else
            priority = 0.03f;
    }
    bool sameGroup = ext_AreInSameGroup(this, ped);
    void* intelligence = ped->m_pPedIntelligence;
    if (ext_FindActiveTaskByType(
            static_cast<char*>(intelligence) + 8, 1000)) {
        priority = 0.8f;
    } else {
        if (sameGroup)
            priority = 0.0f;
        if (ext_FindActiveTaskByType(
                static_cast<char*>(intelligence) + 8, 0x44D))
            priority = 0.8f;
    }
    if (field<uint8>(ped, 0x58B) & 0x20)
        return 1.0f;
    return priority;
}

// 0x5C5AA0
void CPlayerPed::RotatePlayerToTrackTarget() {}

// 0x5C5AA4
bool CPlayerPed::MovementDisabledBecauseOfTargeting() {
    return false;
}

EXT(void*, ext_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
    (const CPed*));
EXT(void*, ext_EventNew, "_ZN6CEventnwEm", (std::size_t));
EXT(void, ext_EventGunAimedAtCtor, "_ZN16CEventGunAimedAtC1EP4CPed",
    (void*, CPed*));
EXT(void, ext_EventGunAimedAtDtor, "_ZN16CEventGunAimedAtD1Ev",
    (void*));
EXT(void, ext_EventGroupEventCtor,
    "_ZN16CEventGroupEventC1EP4CPedP6CEvent", (void*, CPed*, void*));
EXT(void, ext_EventGroupEventDtor, "_ZN16CEventGroupEventD1Ev",
    (void*));
EXT(void, ext_GroupIntelligenceAddEvent,
    "_ZN21CPedGroupIntelligence8AddEventER6CEvent", (void*, void*));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));

// 0x5C5AAC. Quirks TERAMATI: the ped-forward angle is computed
// and discarded; object/vehicle range multipliers receive the
// last ped-pool item (or nullptr) instead of the candidate.
bool CPlayerPed::FindNextWeaponLockOnTarget(CEntity* target,
                                            bool arg) {
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    float weaponRange = field<float>(info, 0x4);
    CEntity* best = nullptr;
    float bestScore = -10000.0f;
    char* matrix = field<char*>(this, 0x18);
    ext_GetATanOfXY(field<float>(matrix, 0x10),
                    field<float>(matrix, 0x14)); // discarded
    float angle;
    if (target) {
        CVector delta = posOf(target) -
                        posOf(reinterpret_cast<CEntity*>(
                            ext_TheCamera));
        angle = ext_GetATanOfXY(delta.x, delta.y);
    } else {
        angle = ext_GetATanOfXY(field<float>(ext_TheCamera, 0x980),
                                field<float>(ext_TheCamera, 0x984));
    }
    CEntity* lastPedItem = nullptr;
    forEachPoolReverse(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        lastPedItem = ped;
        if (ped == this || ped == target)
            return;
        if ((ped->m_nPedState & ~1) == 0x36)
            return;
        if (field<uint8>(ped, 0x58B) & 0x10)
            return;
        if (ext_AreInSameGroup(ped, this))
            return;
        if ((ped->m_nPedType == 0 || ped->m_nPedType == 1) &&
            ext_bPlayersCannotTargetEachother)
            return;
        if (LOSBlockedBetweenPeds(this, ped))
            return;
        if (targetTooFarBelow(this, posOf(ped),
                              GetWeapon()->m_eWeaponType))
            return;
        float range = weaponRange *
                      ext_TargetWeaponRangeMultiplier(ped, this);
        EvaluateNeighbouringTarget(ped, &best, &bestScore, range,
                                   angle, arg);
    });
    forEachPoolReverse(ext_ms_pObjectPool, 0x220, [&](char* item) {
        if (!ext_ObjectCanBeTargetted(item))
            return;
        if (field<uint8>(item, 0x1A4) & 0x40)
            return;
        if (!field<void*>(item, 0x20))
            return;
        CEntity* object = reinterpret_cast<CEntity*>(item);
        if (targetTooFarBelow(this, posOf(object),
                              GetWeapon()->m_eWeaponType))
            return;
        float range = weaponRange * ext_TargetWeaponRangeMultiplier(
                                        lastPedItem, this);
        EvaluateNeighbouringTarget(object, &best, &bestScore,
                                   range, angle, arg);
    });
    if (ext_IsCoopGameGoingOn()) {
        forEachPoolReverse(ext_ms_pVehiclePool, 0xC68,
                           [&](char* item) {
            if (field<uint8>(item, 0x67) & 0x20)
                return;
            if (field<int32>(item, 0x738) == 10)
                return;
            CEntity* vehicle = reinterpret_cast<CEntity*>(item);
            if (targetTooFarBelow(this, posOf(vehicle),
                                  GetWeapon()->m_eWeaponType))
                return;
            float range =
                weaponRange * ext_TargetWeaponRangeMultiplier(
                                  lastPedItem, this);
            EvaluateNeighbouringTarget(vehicle, &best, &bestScore,
                                       range, angle, arg);
        });
    }
    if (!best)
        return false;
    if ((field<uint8>(best, 0x5A) & 7) == 3 &&
        field<int32>(ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                       1),
                     0) != 0) {
        CPed* ped = static_cast<CPed*>(best);
        void* group = ext_GetPedsGroup(ped);
        if (!group) {
            alignas(8) char event[0x20];
            ext_EventGunAimedAtCtor(event, this);
            ext_EventGroupAdd(
                reinterpret_cast<char*>(ped->m_pPedIntelligence) + 0xC8,
                event, false);
            ext_EventGunAimedAtDtor(event);
        } else if (!ext_AreInSameGroup(ped, this)) {
            void* event = ext_EventNew(0x20);
            ext_EventGunAimedAtCtor(event, this);
            alignas(8) char groupEvent[0x20];
            ext_EventGroupEventCtor(groupEvent, ped, event);
            ext_GroupIntelligenceAddEvent(
                static_cast<char*>(group) + 0x60, groupEvent);
            ext_EventGroupEventDtor(groupEvent);
        }
    }
    SetWeaponLockOnTarget(best);
    dataOf(this)->m_bDontAllowWeaponChange = true;
    return true;
}

// 0x5C602C
void CPlayerPed::EvaluateNeighbouringTarget(CEntity* target,
                                            CEntity** outTarget,
                                            float* outScore,
                                            float maxDistance,
                                            float compensation,
                                            bool arg) {
    CVector delta = posOf(target) - posOf(this);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);
    if (dist > maxDistance)
        return;
    if (DoesTargetHaveToBeBroken(target, GetWeapon()))
        return;
    CVector camDelta = posOf(target) -
                       posOf(reinterpret_cast<CEntity*>(
                           ext_TheCamera));
    float diff = ext_GetATanOfXY(camDelta.x, camDelta.y) -
                 compensation;
    while (diff > 3.1415927f)
        diff -= 6.2831855f;
    while (diff < -3.1415927f)
        diff += 6.2831855f;
    if (std::fabs(diff) >= 0.87266463f)
        return;
    float score;
    if (arg)
        score = diff > 0.0f ? -std::fabs(diff) : -100000.0f;
    else
        score = diff >= 0.0f ? -100000.0f : -std::fabs(diff);
    if (score <= *outScore)
        return;
    *outTarget = target;
    *outScore = score;
}

EXT(CVector, ext_GetGasTankPosition,
    "_ZN8CVehicle18GetGasTankPositionEv", (void*));
EXT(void, ext_SetTappedGasTankVehicle,
    "_ZN8CVehicle23SetTappedGasTankVehicleEP7CEntity", (CEntity*));
EXTV(uint8, ext_AudioEngine[], "AudioEngine");
EXT(void, ext_ReportFrontendAudioEvent,
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (void*, int32, float, float));

// 0x5C623C. Forward pool order (TERAMATI, unlike the reverse
// walks above).
template <typename F>
static void forEachPoolForward(void* pool, int32 stride, F&& fn) {
    char* p = static_cast<char*>(pool);
    int32 count = field<int32>(p, 0x10);
    int8* flags = field<int8*>(p, 0x8);
    char* objects = field<char*>(p, 0x0);
    for (int32 i = 0; i < count; i++) {
        if (flags[i] < 0)
            continue;
        char* item = objects + i * stride;
        if (!item)
            continue;
        fn(item);
    }
}

void CPlayerPed::HandleTapToTarget(float tapX, float tapY,
                                   bool previewOnly) {
    float screenW =
        static_cast<float>(field<int32>(ext_RsGlobal, 0x8));
    float screenH =
        static_cast<float>(field<int32>(ext_RsGlobal, 0xC));
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    int32 infoType = field<int32>(info, 0);
    float range = field<float>(ext_GetWeaponInfo(
                                   GetWeapon()->m_eWeaponType,
                                   static_cast<int8>(
                                       ext_GetWeaponSkillType(
                                           this,
                                           GetWeapon()
                                               ->m_eWeaponType))),
                               0x4);
    CEntity* best = nullptr;
    float bestScore = 0.0f;
    bool swipeHeads = false;
    auto tapScore = [&](float centreX, float centreY, float z,
                        float dist2d) {
        float dx = tapX - centreX;
        float dy = tapY - centreY;
        float screenDist =
            std::sqrt(dx * dx + dy * dy + z * z) /
            (screenW * 0.04f);
        float score = 0.65f - std::min(screenDist, 1.0f) * 0.65f;
        score += (1.0f - std::min(dist2d / 20.0f, 1.0f)) * 0.35f;
        return score;
    };
    forEachPoolForward(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        if (ped == this)
            return;
        if (field<uint8>(ped, 0x58B) & 0x10)
            return;
        int32 state = ped->m_nPedState;
        if (static_cast<uint32>(state - 0x36) < 2)
            return;
        if (static_cast<uint32>(state - 0x32) <= 1) {
            void* vehicle = field<void*>(ped, 0x708);
            if (!vehicle)
                return;
            if (static_cast<uint32>(
                    field<int32>(vehicle, 0x738) - 9) > 1)
                return;
        }
        if (infoType == 0 && ped->m_nPedType != 8 &&
            GetWeapon()->m_eWeaponType != WEAPONTYPE_KATANA &&
            GetWeapon()->m_eWeaponType != WEAPONTYPE_KNIFE)
            return;
        CVector delta = posOf(ped) - posOf(this);
        float dist2d =
            std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (dist2d > range)
            return;
        CVector head(0, 0, 0), foot(0, 0, 0), headScreen(0, 0, 0),
            footScreen(0, 0, 0);
        ext_GetHeadAndFootPositions(ped, head, foot, true);
        if (!ext_CalcScreenCoors(head, &headScreen, nullptr,
                                 nullptr, true, true))
            return;
        if (!ext_CalcScreenCoors(foot, &footScreen, nullptr,
                                 nullptr, true, true))
            return;
        float half = (state == 0x32 ? screenH * 0.125f
                                    : screenW * 0.05f) *
                     0.5f;
        if (footScreen.y + half <= tapY ||
            footScreen.x + half <= tapX ||
            headScreen.x - half >= tapX ||
            headScreen.y - half >= tapY)
            return;
        float centreX = ((headScreen.x - half) +
                         (footScreen.x + half)) *
                        0.5f;
        float centreY = ((headScreen.y - half) +
                         (footScreen.y + half)) *
                        0.5f;
        float z = (footScreen.z + headScreen.z) * 0.5f;
        float score = tapScore(centreX, centreY, z, dist2d);
        if (score >= bestScore) {
            float ratio = (tapY - footScreen.y) /
                          (headScreen.y - footScreen.y);
            if (ratio > 0.66f)
                swipeHeads = true;
            best = ped;
            bestScore = score;
        }
    });
    if (infoType != 0 ||
        GetWeapon()->m_eWeaponType == WEAPONTYPE_KATANA) {
        forEachPoolForward(ext_ms_pObjectPool, 0x220,
                           [&](char* item) {
            if (!ext_ObjectCanBeTargetted(item))
                return;
            if (field<uint8>(item, 0x1A4) & 0x40)
                return;
            if (!field<void*>(item, 0x20))
                return;
            CEntity* object = reinterpret_cast<CEntity*>(item);
            if (targetTooFarBelow(this, posOf(object),
                                  GetWeapon()->m_eWeaponType))
                return;
            CVector delta = posOf(object) - posOf(this);
            float dist2d =
                std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (dist2d > range)
                return;
            CVector screen(0, 0, 0);
            CVector objectPos = posOf(object);
            if (!ext_CalcScreenCoors(objectPos, &screen, nullptr,
                                     nullptr, true, true))
                return;
            float half = screenH * 0.125f * 0.5f;
            if (screen.y + half <= tapY ||
                screen.x + half <= tapX ||
                screen.x - half >= tapX ||
                screen.y - half >= tapY)
                return;
            float score = tapScore(screen.x, screen.y, screen.z,
                                   dist2d);
            if (score > bestScore) {
                best = object;
                bestScore = score;
            }
        });
    }
    if (infoType != 0) {
        forEachPoolForward(ext_ms_pVehiclePool, 0xC68,
                           [&](char* item) {
            CVector gasPos = ext_GetGasTankPosition(item);
            CVector vehiclePos =
                posOf(reinterpret_cast<CEntity*>(item));
            if (gasPos.x == vehiclePos.x &&
                gasPos.y == vehiclePos.y &&
                gasPos.z == vehiclePos.z)
                return;
            if (!(field<uint8>(item, 0x56A) & 0x20))
                return;
            if (field<float>(item, 0x634) <= 0.0f)
                return;
            if (targetTooFarBelow(this, gasPos,
                                  GetWeapon()->m_eWeaponType))
                return;
            CVector delta = gasPos - posOf(this);
            float dist2d =
                std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (dist2d > range)
                return;
            CVector screen(0, 0, 0);
            if (!ext_CalcScreenCoors(gasPos, &screen, nullptr,
                                     nullptr, true, true))
                return;
            float half = screenH * 0.04f * 0.5f;
            if (screen.y + half <= tapY ||
                screen.x + half <= tapX ||
                screen.x - half >= tapX ||
                screen.y - half >= tapY)
                return;
            float score = tapScore(screen.x, screen.y, screen.z,
                                   dist2d);
            if (score > bestScore) {
                best = reinterpret_cast<CEntity*>(item);
                bestScore = score;
            }
        });
    }
    if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SPRAYCAN) {
        CEntity* building = FindSprayableBuilding();
        if (building)
            best = building;
    }
    if (previewOnly)
        return;
    if (best) {
        ext_SetTappedGasTankVehicle(
            (field<uint8>(best, 0x5A) & 7) == 2 ? best : nullptr);
        if (best != m_pEntLockOnTarget) {
            dataOf(this)->m_bDontAllowWeaponChange = true;
            SetWeaponLockOnTarget(best);
            ext_ReportFrontendAudioEvent(ext_AudioEngine, 0x21,
                                         0.0f, 1.0f);
            bSwipeTargetHeads = swipeHeads;
            return;
        }
    } else {
        ext_SetTappedGasTankVehicle(nullptr);
    }
    if (static_cast<uint32>(m_nPedType) <= 1) {
        SetWeaponLockOnTarget(nullptr);
        ext_ClearPlayerWeaponMode(ext_TheCamera);
        ext_ClearCrossHair(m_nPedType);
    }
}

EXT(bool, ext_PadGetBlock, "_ZN4CPad8GetBlockEv", (void*));

// 0x5C6BE0
void CPlayerPed::HandleMeleeTargeting() {
    void* pad = ext_GetPad(0);
    if (field<uint16>(pad, 0x110))
        return;
    if (ext_FindActiveTaskByType(
            reinterpret_cast<char*>(m_pPedIntelligence) + 8, 0x133))
        return;
    eWeaponType type = GetWeapon()->m_eWeaponType;
    void* info = ext_GetWeaponInfo(type, GetWeaponSkill());
    if (type != WEAPONTYPE_UNARMED && (type | 8) == 0x2B)
        return;
    if (field<int32>(info, 0) == 1)
        return;
    if (ext_PadGetBlock(ext_GetPad(0)))
        return;
    CPed* best = nullptr;
    float bestDist = 3.4028235e38f;
    forEachPoolForward(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        if (ped == this)
            return;
        if (field<uint8>(ped, 0x58B) & 0x10)
            return;
        int32 state = ped->m_nPedState;
        if (state <= 0x37 &&
            ((0x00CC000000000000ull >> state) & 1))
            return;
        CVector delta = posOf(ped) - posOf(this);
        float dist =
            std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (dist <= 10.0f && dist < bestDist) {
            bestDist = dist;
            best = ped;
        }
    });
    if (!best || best == m_pEntLockOnTarget ||
        best == m_pEntMagnetizeTarget)
        return;
    dataOf(this)->m_bDontAllowWeaponChange = true;
    SetWeaponLockOnTarget(best);
}

// 0x5C6D9C
bool CPlayerPed::DoesTargetHaveToBeBroken(CEntity* target,
                                          CWeapon* weapon) {
    if (!(field<uint8>(target, 0x28) & 0x80))
        return true;
    float multiplier =
        ext_TargetWeaponRangeMultiplier(target, this);
    CVector delta = posOf(target) - posOf(this);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);
    void* info = ext_GetWeaponInfo(
        weapon->m_eWeaponType,
        static_cast<int8>(
            ext_GetWeaponSkillType(this, weapon->m_eWeaponType)));
    if (dist > multiplier * field<float>(info, 0x4))
        return true;
    if (weapon->m_eWeaponType == WEAPONTYPE_SPRAYCAN &&
        (field<uint8>(target, 0x5A) & 7) == 1 && ext_IsTag(target) &&
        ((~ext_GetTagAlpha(target)) & 0xFF) == 0)
        return true;
    return targetTooFarBelow(this, posOf(target),
                             weapon->m_eWeaponType);
}

EXT(void, ext_Find3rdPersonCamTargetVector,
    "_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_",
    (void*, float, CVector, CVector&, CVector&));
EXTV(CEntity*, ext_pIgnoreEntity, "_ZN6CWorld13pIgnoreEntityE");
EXTV(uint8, ext_bIncludeBikers, "_ZN6CWorld14bIncludeBikersE");
EXT(void, ext_ResetLineTestOptions,
    "_ZN6CWorld20ResetLineTestOptionsEv", ());
EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(bool, ext_IsInSeeingRange,
    "_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector",
    (const void*, const CVector&));
EXT(void, ext_PedSay, "_ZN4CPed3SayEtjfhhh",
    (CPed*, uint16, uint32, float, uint8, uint8, uint8));

// 0x5C6F1C
void CPlayerPed::Compute3rdPersonMouseTarget(bool melee) {
    CPed* target = nullptr;
    if (ext_GetInputType() == 2) {
        void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                       GetWeaponSkill());
        float range = field<float>(info, 0x4);
        CVector start(0, 0, 0), end(0, 0, 0);
        if (melee) {
            ext_Find3rdPersonCamTargetVector(ext_TheCamera, range,
                                             posOf(this), start,
                                             end);
        } else {
            char* cam = reinterpret_cast<char*>(ext_TheCamera) +
                        ext_TheCamera[0x5F] * 0x228;
            CVector dir(field<float>(cam, 0x2E0),
                        field<float>(cam, 0x2E4),
                        field<float>(cam, 0x2E8));
            start = CVector(field<float>(cam, 0x2EC),
                            field<float>(cam, 0x2F0),
                            field<float>(cam, 0x2F4));
            CVector pos = posOf(this);
            float dot = (start.x - pos.x) * dir.x +
                        (start.y - pos.y) * dir.y +
                        (start.z - pos.z) * dir.z;
            if (dot < 0.0f) {
                start.x -= dir.x * dot;
                start.y -= dir.y * dot;
                start.z -= dir.z * dot;
            }
            end = CVector(start.x + dir.x * range,
                          start.y + dir.y * range,
                          start.z + dir.z * range);
        }
        alignas(8) char colPoint[0x40] = {};
        CEntity* hit = nullptr;
        ext_pIgnoreEntity = this;
        ext_bIncludeBikers = 1;
        bool blocked = ext_ProcessLineOfSight(
            start, end, colPoint, hit, false, false, true, false,
            false, false, false, false);
        if (blocked && hit != this && static_cast<CPed*>(hit)->IsAlive())
            target = static_cast<CPed*>(hit);
        ext_ResetLineTestOptions();
    }
    if (!target) {
        if (m_pMouseLockOnRecruitPed &&
            m_iMouseLockOnRecruitTimer <
                static_cast<int32>(ext_TimeMs))
            m_pMouseLockOnRecruitPed = nullptr; // no cleanup (quirk)
        return;
    }
    if (target != m_pMouseLockOnRecruitPed) {
        if (m_pMouseLockOnRecruitPed)
            ext_CleanUpOldReference(
                m_pMouseLockOnRecruitPed,
                reinterpret_cast<CEntity**>(
                    &m_pMouseLockOnRecruitPed));
        m_pMouseLockOnRecruitPed = target;
        ext_RegisterReference(
            target, reinterpret_cast<CEntity**>(
                        &m_pMouseLockOnRecruitPed));
    }
    m_iMouseLockOnRecruitTimer =
        static_cast<int32>(ext_TimeMs) + 1000;
    if (field<int32>(ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                       1),
                     0) == 0)
        return;
    void* info = ext_GetWeaponInfo(GetWeapon()->m_eWeaponType,
                                   GetWeaponSkill());
    if (!(field<uint8>(info, 0x18) & 1))
        return;
    CVector pos = posOf(this);
    if (!ext_IsInSeeingRange(target->m_pPedIntelligence, pos))
        return;
    char* intelligence =
        reinterpret_cast<char*>(target->m_pPedIntelligence);
    void* task = field<void*>(intelligence, 0x8);
    if (!task)
        task = field<void*>(intelligence, 0x10);
    if (!task)
        task = field<void*>(intelligence, 0x18);
    if (task) {
        auto getType = reinterpret_cast<int32 (*)(void*)>(
            (*reinterpret_cast<void***>(task))[5]);
        if (getType(task) == 0x259)
            return;
    }
    if (GetWeapon()->m_eWeaponType != WEAPONTYPE_DILDO1)
        ext_PedSay(this, 0xB0, 0, 1.0f, 0, 0, 0);
    void* group = ext_GetPedsGroup(target);
    if (!group) {
        alignas(8) char event[0x20];
        ext_EventGunAimedAtCtor(event, this);
        ext_EventGroupAdd(intelligence + 0xC8, event, false);
        ext_EventGunAimedAtDtor(event);
        return;
    }
    if (ext_AreInSameGroup(target, this))
        return;
    void* event = ext_EventNew(0x20);
    ext_EventGunAimedAtCtor(event, this);
    alignas(8) char groupEvent[0x20];
    ext_EventGroupEventCtor(groupEvent, target, event);
    ext_GroupIntelligenceAddEvent(static_cast<char*>(group) + 0x60,
                                  groupEvent);
    ext_EventGroupEventDtor(groupEvent);
}

EXT(void, ext_RwRenderStateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
    (int32, void*));
EXTV(uint8, ext_TempVertexBuffer[], "TempVertexBuffer");
EXTV(uint16, ext_TempBufferRenderIndexList[],
     "TempBufferRenderIndexList");
EXT(void*, ext_RwIm3DTransform,
    "_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
    (void*, uint32, void*, uint32));
EXT(void, ext_RwIm3DRenderIndexedPrimitive,
    "_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
    (int32, uint16*, int32));
EXT(void, ext_RwIm3DEnd, "_Z9RwIm3DEndv", ());
EXT(void, ext_VectorNormalise, "_ZN7CVector9NormaliseEv",
    (CVector*));

// 0x5C7284
void CPlayerPed::DrawTriangleForMouseRecruitPed() const {
    CPed* recruit = m_pMouseLockOnRecruitPed;
    if (!recruit)
        return;
    auto setState = [](int32 state, intptr_t value) {
        ext_RwRenderStateSet(state,
                             reinterpret_cast<void*>(value));
    };
    setState(8, 0);
    setState(6, 1);
    setState(10, 5);
    setState(11, 6);
    setState(12, 1);
    setState(1, 0);
    setState(29, 8);
    float ratio = std::min(field<float>(recruit, 0x6AC) /
                               field<float>(recruit, 0x6B0),
                           1.0f);
    int32 red = 0, green = 0, blue = 0;
    if (ratio > 0.0f) {
        red = static_cast<int32>((1.0f - ratio) * 255.0f);
        green = static_cast<int32>(ratio * 255.0f);
    }
    CVector delta = posOf(recruit) - posOf(this);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                           delta.z * delta.z);
    float scale = std::min(std::max(dist - 10.0f, 0.0f) * 0.02f,
                           1.0f) *
                      0.825f +
                  0.175f;
    char* camMatrix = field<char*>(ext_TheCamera, 0x18);
    CVector right(0, 0, 0);
    if (camMatrix) {
        right = CVector(field<float>(camMatrix, 0x0),
                        field<float>(camMatrix, 0x4),
                        field<float>(camMatrix, 0x8));
    } else {
        float heading = field<float>(ext_TheCamera, 0x14);
        right = CVector(std::cos(heading), std::sin(heading),
                        0.0f);
    }
    CVector centre = posOf(recruit);
    centre.z += 1.0f;
    CVector offset(right.x * scale, right.y * scale,
                   right.z * scale);
    CVector vertices[3];
    if (recruit->m_nPedType == 7) {
        vertices[0] = CVector(centre.x - offset.x,
                              centre.y - offset.y,
                              centre.z - offset.z + scale);
        vertices[1] = CVector(centre.x + offset.x,
                              centre.y + offset.y,
                              centre.z + offset.z + scale);
        vertices[2] = CVector(centre.x, centre.y,
                              centre.z + offset.z + scale);
    } else {
        vertices[0] = CVector(centre.x + offset.x,
                              centre.y + offset.y,
                              centre.z + offset.z);
        vertices[1] = CVector(centre.x - offset.x,
                              centre.y - offset.y,
                              centre.z - offset.z);
        vertices[2] = CVector(centre.x, centre.y,
                              centre.z + scale);
    }
    CVector camPos = posOf(
        reinterpret_cast<const CEntity*>(ext_TheCamera));
    for (CVector& vertex : vertices) {
        CVector toCam(camPos.x - vertex.x, camPos.y - vertex.y,
                      camPos.z - vertex.z);
        ext_VectorNormalise(&toCam);
        vertex.x += toCam.x;
        vertex.y += toCam.y;
        vertex.z += toCam.z;
    }
    uint32 colour = static_cast<uint32>(red) |
                    (static_cast<uint32>(green) << 8) |
                    (static_cast<uint32>(blue) << 16);
    ext_TempBufferRenderIndexList[0] = 0;
    ext_TempBufferRenderIndexList[1] = 1;
    ext_TempBufferRenderIndexList[2] = 2;
    for (int32 i = 0; i < 3; i++) {
        char* vertex = reinterpret_cast<char*>(
                           ext_TempVertexBuffer) +
                       i * 0x24;
        field<float>(vertex, 0x0) = vertices[i].x;
        field<float>(vertex, 0x4) = vertices[i].y;
        field<float>(vertex, 0x8) = vertices[i].z;
        field<uint32>(vertex, 0x18) =
            i == 0 ? colour | 0xFF000000u : colour;
    }
    if (ext_RwIm3DTransform(ext_TempVertexBuffer, 3, nullptr,
                            0x18)) {
        ext_RwIm3DRenderIndexedPrimitive(
            3, ext_TempBufferRenderIndexList, 3);
        ext_RwIm3DEnd();
    }
    setState(1, 0);
    setState(8, 1);
    setState(6, 1);
    setState(10, 5);
    setState(11, 6);
    setState(12, 0);
    setState(29, 5);
}

EXT(void, ext_WantedSetWantedLevel, "_ZN7CWanted14SetWantedLevelEi",
    (void*, int32));
EXT(void, ext_WantedSetWantedLevelNoDrop,
    "_ZN7CWanted20SetWantedLevelNoDropEi", (void*, int32));
EXT(void, ext_WantedCheatWantedLevel,
    "_ZN7CWanted16CheatWantedLevelEi", (void*, int32));

// 0x5C76C0
void CPlayerPed::Busted() {
    field<int32>(dataOf(this)->m_Wanted, 0) = 0;
}

// 0x5C76D0 (null data passes nullptr wanted, quirk TERAMATI)
void CPlayerPed::SetWantedLevel(int32 level) {
    ext_WantedSetWantedLevel(
        m_pPlayerData ? dataOf(this)->m_Wanted : nullptr, level);
}

// 0x5C76E8
void CPlayerPed::SetWantedLevelNoDrop(int32 level) {
    ext_WantedSetWantedLevelNoDrop(
        m_pPlayerData ? dataOf(this)->m_Wanted : nullptr, level);
}

// 0x5C7700
void CPlayerPed::CheatWantedLevel(int32 level) {
    ext_WantedCheatWantedLevel(
        m_pPlayerData ? dataOf(this)->m_Wanted : nullptr, level);
}

EXTV(int32, ext_SmartFleeCheckPeriod,
     "_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
EXTV(float, ext_SmartFleeThreshold,
     "_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
EXT(bool, ext_IsMember, "_ZNK19CPedGroupMembership8IsMemberEPK4CPed",
    (const void*, const CPed*));
EXT(bool, ext_GetIsOnScreen, "_ZN7CEntity13GetIsOnScreenEv",
    (CEntity*));
EXT(void*, ext_FindTaskByType,
    "_ZNK16CPedIntelligence14FindTaskByTypeEi", (const void*, int32));
EXT(void*, ext_GetEventOfType, "_ZNK11CEventGroup14GetEventOfTypeEi",
    (const void*, int32));
EXT(void, ext_SmartFleeCtor,
    "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
    (void*, CEntity*, bool, float, int32, int32, float));
EXT(void, ext_EventScriptCommandCtor,
    "_ZN19CEventScriptCommandC1EiP5CTaskb",
    (void*, int32, void*, bool));
EXT(void, ext_EventScriptCommandDtor,
    "_ZN19CEventScriptCommandD1Ev", (void*));
EXT(void, ext_PossiblyRemoveVehicle,
    "_ZN8CCarCtrl21PossiblyRemoveVehicleEP8CVehicle", (void*));

// 0x5C7718
void CPlayerPed::KeepAreaAroundPlayerClear() {
    char* intelligence = reinterpret_cast<char*>(m_pPedIntelligence);
    for (int32 i = 0; i < 16; i++) {
        CPed* ped = field<CPed*>(intelligence, 0x228 + i * 8);
        if (!ped)
            continue;
        if (field<uint8>(ped, 0x548) != 1)
            continue;
        if (field<uint8>(ped, 0x585) & 1)
            continue;
        if (!ped->IsAlive())
            continue;
        if (ext_IsMember(ext_ms_groups + 0x10, ped))
            continue;
        if (!ext_GetIsOnScreen(ped) ||
            (field<uint8>(ped, 0x590) & 0x10)) {
            auto fn = reinterpret_cast<void (*)(CPed*)>(
                (*reinterpret_cast<void***>(ped))[22]);
            fn(ped);
            continue;
        }
        void* task = ext_FindTaskByType(ped->m_pPedIntelligence,
                                        0x38F);
        if (task && field<void*>(task, 0x18) == this)
            continue;
        void* event = ext_GetEventOfType(
            reinterpret_cast<char*>(ped->m_pPedIntelligence) + 0xC8,
            0x20);
        if (event) {
            void* inner = field<void*>(event, 0x18);
            if (inner) {
                auto getType = reinterpret_cast<int32 (*)(void*)>(
                    (*reinterpret_cast<void***>(inner))[5]);
                if (getType(inner) == 0x38F)
                    continue;
            }
        }
        void* flee = ext_TaskNew(0x50);
        ext_SmartFleeCtor(flee, this, false, 1000.0f, 100000,
                          ext_SmartFleeCheckPeriod,
                          ext_SmartFleeThreshold);
        field<int32>(flee, 0x40) = 4;
        alignas(8) char scriptEvent[0x28];
        ext_EventScriptCommandCtor(scriptEvent, 3, flee, false);
        ext_EventGroupAdd(
            reinterpret_cast<char*>(ped->m_pPedIntelligence) + 0xC8,
            scriptEvent, false);
        ext_EventScriptCommandDtor(scriptEvent);
    }
    CEntity* centreEntity = this;
    if ((field<uint8>(this, 0x585) & 1) &&
        field<void*>(this, 0x708))
        centreEntity = field<CEntity*>(this, 0x708);
    CVector centre = posOf(centreEntity);
    centre.z = posOf(this).z;
    CEntity* objects[6] = {};
    int16 count = 0;
    ext_FindObjectsInRange(centre, 15.0f, true, &count, 6, objects,
                           false, true, false, false, false);
    for (int32 i = 0; i < count; i++) {
        CEntity* vehicle = objects[i];
        if (field<uint8>(vehicle, 0x610) == 2)
            continue;
        uint32 status = field<uint8>(vehicle, 0x5A) >> 3;
        if (status == 0 || status == 9)
            continue;
        CVector delta = posOf(vehicle) - centre;
        float distSq = delta.x * delta.x + delta.y * delta.y +
                       delta.z * delta.z;
        int32 timeout;
        if (distSq > 25.0f) {
            field<uint8>(vehicle, 0x4EB) = 1;
            timeout = 5000;
        } else {
            char* matrix = field<char*>(vehicle, 0x18);
            float dot = (centre.y - posOf(vehicle).y) *
                            field<float>(matrix, 0x14) +
                        (centre.x - posOf(vehicle).x) *
                            field<float>(matrix, 0x10);
            field<uint8>(vehicle, 0x4EB) = dot > 0.0f ? 3 : 9;
            timeout = 2000;
        }
        field<uint32>(vehicle, 0x4EC) = ext_TimeMs + timeout;
        ext_PossiblyRemoveVehicle(vehicle);
    }
}

// 0x5C7A2C
CPlayerInfo* CPlayerPed::GetPlayerInfoForThisPlayerPed() {
    if (playerPedRaw(0) == this)
        return reinterpret_cast<CPlayerInfo*>(playerInfoRaw(0));
    if (playerPedRaw(1) == this)
        return reinterpret_cast<CPlayerInfo*>(playerInfoRaw(1));
    return nullptr;
}

// 0x5C7A58
void CPlayerPed::DoStuffToGoOnFire() {
    if (m_nPedState == PED_ANSWER_MOBILE)
        ext_ClearPlayerWeaponMode(ext_TheCamera);
}

// 0x5C7A74. Ped-stats byte +0x25 (name BELUM TERBUKTI).
void CPlayerPed::AnnoyPlayerPed(bool arg) {
    char* stats = field<char*>(this, 0x728);
    int8 value = field<int8>(stats, 0x25);
    if (value <= 0x33) {
        field<int8>(stats, 0x25) = value + 1;
    } else if (value > 0x36) {
        if (arg)
            field<int8>(stats, 0x25) = 0x2F;
    } else if (arg) {
        field<int8>(stats, 0x25) = value + 1;
    }
}

// 0x5C7AA8 (flag itself is not cleared, quirk TERAMATI)
void CPlayerPed::ClearAdrenaline() {
    PlayerDataFull* data = dataOf(this);
    if ((data->m_flags & PDF_Adrenaline) &&
        data->m_AdrenalineEndTime != 0) {
        data->m_AdrenalineEndTime = 0;
        ext_TimeScale = 1.0f;
    }
}

// 0x5C7AD4
void CPlayerPed::SetPlayerMoveBlendRatio(CVector* point) {
    PlayerDataFull* data = dataOf(this);
    if (point) {
        CVector pos = posOf(this);
        float dx = point->x - pos.x;
        float dy = point->y - pos.y;
        data->m_moveBlendRatio =
            2.0f * std::sqrt(dx * dx + dy * dy);
        if (data->m_moveBlendRatio > 2.0f)
            data->m_moveBlendRatio = 2.0f;
    } else {
        static const float kRatios[4] = {1.0f, 0.0f, 1.8f, 2.5f};
        uint32 index =
            static_cast<uint32>(field<int32>(this, 0x550) - 4);
        data->m_moveBlendRatio =
            index <= 3 ? kRatios[index] : 0.0f;
    }
    SetRealMoveAnim();
}

EXT(CVector, ext_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32));
EXT(bool, ext_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const CPed*));
EXT(float, ext_DistToLine, "_ZN10CCollision10DistToLineEPK7CVectorS2_S2_",
    (const CVector*, const CVector*, const CVector*));

// 0x5C7B60
CPed* CPlayerPed::FindPedToAttack() {
    CVector playerPos = ext_FindPlayerCoors(-1);
    CVector lineEnd(playerPos.x + field<float>(ext_TheCamera, 0x980) *
                                     100.0f,
                    playerPos.y + field<float>(ext_TheCamera, 0x984) *
                                      100.0f,
                    0.0f);
    playerPos.z = 0.0f;
    CPed* best = nullptr;
    float bestScore = 99999.898f;
    forEachPoolReverse(ext_ms_pPedPool, 0x9C8, [&](char* item) {
        CPed* ped = reinterpret_cast<CPed*>(item);
        if (ext_IsPlayer(ped) || !ped->IsAlive())
            return;
        if (ext_IsMember(groupOf(this) + 0x10, ped))
            return;
        if (ped->m_nPedType == 8)
            return;
        CVector pedPos = posOf(ped);
        pedPos.z = 0.0f;
        float score = ext_DistToLine(&playerPos, &lineEnd, &pedPos);
        float dx = pedPos.x - playerPos.x;
        float dy = pedPos.y - playerPos.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist > 20.0f)
            score += (dist - 20.0f) * 0.2f;
        if (static_cast<uint32>(ped->m_nPedType - 7) <= 9)
            score = std::max(score * 0.5f - 2.0f, 0.0f);
        if (score < bestScore) {
            bestScore = score;
            best = ped;
        }
    });
    return best;
}

EXT(void, ext_RemoveAllFollowers,
    "_ZN19CPedGroupMembership18RemoveAllFollowersEb",
    (void*, bool));

// 0x5C7D6C
void CPlayerPed::DisbandPlayerGroup() {
    int32 members =
        ext_CountMembersExcludingLeader(groupOf(this) + 0x10);
    if (members >= 1)
        ext_PedSay(this, members == 1 ? 0x96 : 0x95, 0, 1.0f, 0,
                   0, 0);
    ext_RemoveAllFollowers(groupOf(this) + 0x10, true);
}

EXT(void, ext_SetCJMood, "_ZN23CAEPedSpeechAudioEntity9SetCJMoodEsjsss",
    (int16, uint32, int16, int16, int16));
EXT(int32, ext_FindMaxNumberOfGroupMembers,
    "_ZN6CStats27FindMaxNumberOfGroupMembersEv", ());
EXT(float, ext_GetStatValue, "_ZN6CStats12GetStatValueEt", (uint16));
EXT(void, ext_RemoveMember, "_ZN19CPedGroupMembership12RemoveMemberEP4CPed",
    (void*, CPed*));
EXT(void, ext_TaskComplexBeInGroupCtor,
    "_ZN21CTaskComplexBeInGroupC1Eib", (void*, int32, bool));
EXT(void, ext_AddFollower, "_ZN19CPedGroupMembership11AddFollowerEP4CPed",
    (void*, CPed*));
EXT(void, ext_GiveWeaponWhenJoiningGang,
    "_ZN4CPed25GiveWeaponWhenJoiningGangEv", (CPed*));
EXT(void, ext_EventCtor, "_ZN6CEventC2Ev", (void*));
EXT(void, ext_EventDtor, "_ZN6CEventD1Ev", (void*));
EXTV(void*, ext_EventNewGangMemberVtable,
     "_ZTV19CEventNewGangMember");
EXTV(void*, ext_EventDontJoinPlayerGroupVtable,
     "_ZTV25CEventDontJoinPlayerGroup");
EXT(void, ext_IncrementStat, "_ZN6CStats13IncrementStatEtf",
    (uint16, float));
EXT(void, ext_DisplayScriptStatUpdateMessage,
    "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf",
    (uint8, uint32, float));
EXTV(uint8, ext_gaGangColoursR[], "gaGangColoursR");
EXTV(uint8, ext_gaGangColoursG[], "gaGangColoursG");
EXTV(uint8, ext_gaGangColoursB[], "gaGangColoursB");
EXT(int32, ext_RadarSetEntityBlip,
    "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc",
    (int32, int32, uint32, int32, char*));
EXT(void, ext_RadarChangeBlipScale, "_ZN6CRadar15ChangeBlipScaleEii",
    (int32, int32));
EXT(void, ext_RadarChangeBlipColour,
    "_ZN6CRadar16ChangeBlipColourEij", (int32, uint32));
EXT(void, ext_RadarSetBlipFriendly, "_ZN6CRadar15SetBlipFriendlyEih",
    (int32, uint8));
EXTV(float, ext_ms_fPlayerGroupMaxSeparation,
     "_ZN19CPedGroupMembership28ms_fPlayerGroupMaxSeparationE");

// 0x5C7E00
void CPlayerPed::MakeThisPedJoinOurGroup(CPed* ped) {
    if (field<uint8>(ped, 0x591) & 4) {
        ext_PedSay(this, 0x52, 0, 1.0f, 0, 0, 0);
        return;
    }
    if (ext_FindActiveTaskByType(
            reinterpret_cast<char*>(ped->m_pPedIntelligence) + 8, 1000))
        return;
    auto cheatGang = []() {
        return ext_CheatsActive[0x54] || ext_CheatsActive[0x55] ||
               ext_CheatsActive[0x56];
    };
    if (ped->m_nPedType != 8 && !cheatGang())
        return;
    if (ext_IsMember(groupOf(this) + 0x10, ped))
        return;
    ext_SetCJMood(-1, 10000, 1, -1, -1);
    ext_PedSay(this, 0x7F, 0, 1.0f, 1, 0, 0);
    int32 maxMembers = ext_FindMaxNumberOfGroupMembers();
    uint8 gangLimit = dataOf(this)->m_nScriptLimitToGangSize;
    if (ext_GetStatValue(0xB5) == 1.0f) {
        maxMembers = 0;
    } else {
        if (maxMembers >= gangLimit)
            maxMembers = gangLimit;
        if (ext_GetStatValue(0xB5) == 2.0f)
            maxMembers = 0;
    }
    bool canJoin;
    if (cheatGang() &&
        ext_CountMembersExcludingLeader(groupOf(this) + 0x10) < 7)
        canJoin = true;
    else
        canJoin = ext_CountMembersExcludingLeader(
                      groupOf(this) + 0x10) < maxMembers &&
                  ext_CountMembersExcludingLeader(
                      groupOf(this) + 0x10) < maxMembers;
    if (!canJoin) {
        ext_PedSay(ped, 0x7D, 2500, 1.0f, 1, 0, 0);
        alignas(8) char event[0x18];
        ext_EventCtor(event);
        field<void*>(event, 0) =
            static_cast<char*>(ext_EventDontJoinPlayerGroupVtable) +
            0x10;
        field<CPed*>(event, 0x10) = this;
        ext_RegisterReference(
            this, reinterpret_cast<CEntity**>(
                      static_cast<char*>(event) + 0x10));
        ext_EventGroupAdd(
            reinterpret_cast<char*>(ped->m_pPedIntelligence) + 0xC8,
            event, false);
        if (field<void*>(event, 0x10))
            ext_CleanUpOldReference(
                field<CEntity*>(event, 0x10),
                reinterpret_cast<CEntity**>(
                    static_cast<char*>(event) + 0x10));
        field<void*>(event, 0) =
            static_cast<char*>(ext_EventDontJoinPlayerGroupVtable) +
            0x10;
        ext_EventDtor(event);
        return;
    }
    void* oldGroup = ext_GetPedsGroup(ped);
    if (oldGroup)
        ext_RemoveMember(static_cast<char*>(oldGroup) + 0x10, ped);
    void* task = ext_TaskNew(0x48);
    ext_TaskComplexBeInGroupCtor(
        task, dataOf(ext_FindPlayerPed(-1))->m_PlayerGroup, false);
    alignas(8) char scriptEvent[0x28];
    ext_EventScriptCommandCtor(scriptEvent, 3, task, false);
    ext_EventGroupAdd(
        reinterpret_cast<char*>(ped->m_pPedIntelligence) + 0xC8,
        scriptEvent, false);
    ext_AddFollower(groupOf(this) + 0x10, ped);
    ext_PedGroupProcess(groupOf(this));
    ext_GiveWeaponWhenJoiningGang(ped);
    void* event = ext_EventNew(0x18);
    ext_EventCtor(event);
    field<void*>(event, 0) =
        static_cast<char*>(ext_EventNewGangMemberVtable) + 0x10;
    field<CPed*>(event, 0x10) = ped;
    ext_RegisterReference(
        ped, reinterpret_cast<CEntity**>(
                 static_cast<char*>(event) + 0x10));
    alignas(8) char groupEvent[0x20];
    ext_EventGroupEventCtor(groupEvent, this, event);
    ext_GroupIntelligenceAddEvent(groupOf(this) + 0x60, groupEvent);
    field<uint64>(ped, 0x584) &= ~0x0010000000000000ull;
    ext_IncrementStat(0xEE, 1.0f);
    ext_DisplayScriptStatUpdateMessage(1, 0x150, 1.0f);
    // Pool index via the original magic-multiply division.
    char* pool = static_cast<char*>(ext_ms_pPedPool);
    int32 poolIndex = static_cast<int32>(
        (reinterpret_cast<char*>(ped) - field<char*>(pool, 0)) /
        0x9C8);
    uint32 colour = 0xFFu |
                    (static_cast<uint32>(ext_gaGangColoursB[1])
                     << 8) |
                    (static_cast<uint32>(ext_gaGangColoursG[1])
                     << 16) |
                    (static_cast<uint32>(ext_gaGangColoursR[1])
                     << 24);
    char blipName[] = "CODEPLR";
    int32 blip = ext_RadarSetEntityBlip(2, poolIndex, colour, 2,
                                        blipName);
    ext_RadarChangeBlipScale(blip, 2);
    ext_RadarChangeBlipColour(blip, colour);
    ext_RadarSetBlipFriendly(blip, 1);
    field<uint64>(ped, 0x58C) |= 0x2000;
    field<float>(groupOf(this), 0x58) =
        ext_ms_fPlayerGroupMaxSeparation;
    ext_PedSay(ped, 0x7E, 2500, 1.0f, 1, 0, 0);
    ext_EventGroupEventDtor(groupEvent);
    ext_EventScriptCommandDtor(scriptEvent);
}

// 0x5C82BC
void CPlayerPed::ForceGroupToAlwaysFollow(bool enable) {
    PlayerDataFull* data = dataOf(this);
    if (enable) {
        data->m_flags |= PDF_GroupAlwaysFollow;
        TellGroupToStartFollowingPlayer(true, false, true);
    } else {
        data->m_flags &= ~PDF_GroupAlwaysFollow;
    }
}

// 0x5C82F0
void CPlayerPed::ForceGroupToNeverFollow(bool enable) {
    PlayerDataFull* data = dataOf(this);
    if (!enable) {
        data->m_flags &= ~PDF_GroupNeverFollow;
        return;
    }
    data->m_flags |= PDF_GroupNeverFollow;
    if (data->m_flags & PDF_GroupAlwaysFollow)
        return;
    groupOf(this)[8] = 0;
    ext_GroupIntelligenceSetDefaultTaskAllocatorType(
        groupOf(this) + 0x60, 5);
}

// 0x5C8354 (tail-branch to PlayerWantsToAttack, TERAMATI)
void CPlayerPed::PlayerHasJustAttackedSomeone() {
    PlayerWantsToAttack();
}

EXT(void, ext_ReportAllBarScriptTasksFinished,
    "_ZN21CPedGroupIntelligence31ReportAllBarScriptTasksFinishedEv",
    (void*));
EXT(void, ext_PlayerGaveCommandAttack,
    "_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_",
    (void*, CPed*, CPed*));

// 0x5C8358
void CPlayerPed::PlayerWantsToAttack() {
    if (ext_CountMembersExcludingLeader(groupOf(this) + 0x10) < 1)
        return;
    if (!groupOf(this)[8])
        return;
    ext_ReportAllBarScriptTasksFinished(groupOf(this) + 0x60);
    CEntity* target = m_pEntLockOnTarget;
    if (!target && ext_GetInputType() == 2)
        target = m_pMouseLockOnRecruitPed;
    if (target) {
        if ((field<uint8>(target, 0x5A) & 7) == 3)
            goto attack;
        if (ext_IsTag(target))
            return;
        if ((field<uint8>(target, 0x5A) & 7) == 4 &&
            ext_ObjectCanBeTargetted(target))
            return;
    }
    target = FindPedToAttack();
attack:
    if (!target)
        return;
    ext_PlayerGaveCommandAttack(groupOf(this), this,
                                static_cast<CPed*>(target));
}

// 0x5C8464
void CPlayerPed::MakeGroupRespondToPlayerTakingDamage(
    const CEventDamage& event) {
    if (!field<void*>(&event, 0x18))
        return;
    if (ext_CountMembersExcludingLeader(groupOf(this) + 0x10) < 1)
        return;
    if (!groupOf(this)[8])
        return;
    auto clone = reinterpret_cast<void* (*)(const void*)>(
        reinterpret_cast<void* const*>(*reinterpret_cast<void* const*>(&event))[5]);
    alignas(8) char groupEvent[0x20];
    ext_EventGroupEventCtor(groupEvent, this, clone(&event));
    ext_GroupIntelligenceAddEvent(groupOf(this) + 0x60, groupEvent);
    ext_EventGroupEventDtor(groupEvent);
}

EXTV(uint8, ext_abTempNeverLeavesGroup[],
     "abTempNeverLeavesGroup");

// 0x5C8524
void CPlayerPed::MakePlayerGroupDisappear() {
    for (int32 i = 0; i < 7; i++) {
        CPed* member = ext_GetMember(groupOf(this) + 0x10, i);
        if (!member || field<uint8>(member, 0x548) == 2)
            continue;
        field<uint64>(member, 0x28) &= ~0x82ull;
        uint64 flags = field<uint64>(member, 0x58C);
        ext_abTempNeverLeavesGroup[i] =
            static_cast<uint8>((flags >> 14) & 1);
        field<uint64>(member, 0x58C) = flags | 0x4000;
    }
}

// 0x5C85D4
void CPlayerPed::MakePlayerGroupReappear() {
    for (int32 i = 0; i < 7; i++) {
        CPed* member = ext_GetMember(groupOf(this) + 0x10, i);
        if (!member || field<uint8>(member, 0x548) == 2)
            continue;
        uint64 entityFlags = field<uint64>(member, 0x28);
        field<uint64>(member, 0x28) = entityFlags | 0x80;
        if (!(field<uint64>(member, 0x584) & 0x100))
            field<uint64>(member, 0x28) = entityFlags | 0x81;
        uint64 flags = field<uint64>(member, 0x58C);
        flags = (flags & ~0x4000ull) |
                (static_cast<uint64>(ext_abTempNeverLeavesGroup[i])
                 << 14);
        field<uint64>(member, 0x58C) = flags;
    }
}

// 0x5C868C
void CPlayerPed::ResetSprintEnergy() {
    dataOf(this)->m_fSprintEnergy =
        ext_GetFatAndMuscleModifier(7);
}

EXT(bool, ext_SprintJustDown, "_ZN4CPad14SprintJustDownEv",
    (void*));
EXT(bool, ext_PadGetSprint, "_ZN4CPad9GetSprintEi", (void*, int32));
EXT(int16, ext_GetPedWalkLeftRight,
    "_ZN4CPad19GetPedWalkLeftRightEv", (void*));
EXT(int16, ext_GetPedWalkUpDown, "_ZN4CPad16GetPedWalkUpDownEv",
    (void*));
EXTV(float, ext_TimeStep, "_ZN6CTimer12ms_fTimeStepE");

// 0x5C86B8. PLAYER_SPRINT_SET entry stride 0x20; fields
// +0x00/+0x04/+0x08/+0x0C/+0x10/+0x14/+0x18/+0x1C (names BELUM
// TERBUKTI).
float CPlayerPed::ControlButtonSprint(eSprintType type) {
    PlayerDataFull* data = dataOf(this);
    if (!data)
        return 0.0f;
    void* pad = nullptr;
    if (m_nPedType == 0)
        pad = ext_GetPad(0);
    else if (m_nPedType == 1)
        pad = ext_GetPad(1);
    const float* set = &ext_PLAYER_SPRINT_SET[type * 8];
    bool pressed = false;
    if (data->m_bPlayerSprintDisabled ||
        (data->m_fSprintControlCounter <= 0.0f &&
         data->m_fSprintEnergy <= 0.0f)) {
        goto decay;
    } else if (ext_SprintJustDown(pad)) {
        data->m_fSprintControlCounter =
            std::min(set[4], data->m_fSprintControlCounter + set[0]);
        pressed = true;
    } else if (ext_PadGetSprint(pad, type)) {
        data->m_fSprintControlCounter =
            std::max(data->m_fSprintControlCounter -
                         set[1] * ext_TimeStep,
                     1.0f);
        pressed = true;
    } else {
        pressed = true; // decay path below sets pressed=false
        goto decay;
    }
    goto evaluate;
decay:
    pressed = false;
    if (data->m_fSprintControlCounter > 0.0f)
        data->m_fSprintControlCounter =
            std::max(data->m_fSprintControlCounter -
                         set[2] * ext_TimeStep,
                     0.0f);
evaluate:
    float ratio;
    float drain;
    if (data->m_fSprintControlCounter > set[3]) {
        ratio = data->m_fSprintControlCounter / set[3];
        drain = set[6];
    } else if (data->m_fSprintControlCounter <= 0.0f) {
        ratio = 0.0f;
        drain = 1.0f;
    } else if (pressed) {
        ratio = 1.0f;
        drain = set[5];
    } else {
        ratio = 1.0f;
        drain = 1.0f;
    }
    if (!ext_FindPlayerVehicle(-1, false)) {
        if (ext_GetPedWalkLeftRight(pad) == 0 &&
            ext_GetPedWalkUpDown(pad) == 0)
            return 0.0f;
    }
    if (ratio <= 0.0f)
        return 0.0f;
    if (!playerInfoRaw(ext_PlayerInFocus)[0x188] &&
        drain != 0.0f && !(data->m_flags & PDF_Adrenaline)) {
        if (data->m_fSprintEnergy <= -150.0f) {
            data->m_fSprintControlCounter = 0.0f;
            return 0.0f;
        }
        data->m_fSprintEnergy =
            std::max(data->m_fSprintEnergy - drain * ext_TimeStep,
                     -150.0f);
    }
    return std::max(ratio - 1.0f, 0.0f) * set[7] + 1.0f;
}

// 0x5C895C
void CPlayerPed::ResetPlayerBreath() {
    PlayerDataFull* data = dataOf(this);
    data->m_fBreath = ext_GetFatAndMuscleModifier(8);
    data->m_flags &= ~PDF_RequireHandleBreath;
}

EXT(void, ext_PedClothesDescCtor, "_ZN15CPedClothesDescC1Ev",
    (void*));
EXT(void, ext_PedSaveStructureConstruct,
    "_ZN17CPedSaveStructure9ConstructEP4CPed", (void*, CPed*));
EXT(void, ext_PedSaveStructureExtract,
    "_ZN17CPedSaveStructure7ExtractEP4CPed", (void*, CPed*));
EXT(void, ext_SaveDataToWorkBuffer,
    "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32));
EXT(void, ext_LoadDataFromWorkBuffer,
    "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32));

// 0x577390. Buffer layout TERAMATI: clothes desc (0x78) at +8
// with wanted level int at +0, wanted byte +0x2C at +4, chosen
// weapon at +0x80, wanted multiplier at +0x84; ped save
// structure 0x1A4 at +0x88. The malloc/memcpy/free dance around
// each _SaveDataToWorkBuffer is the inlined SaveData helper.
bool CPlayerPed::Save() {
    alignas(8) uint8 buffer[0x88 + 0x1A4];
    ext_PedClothesDescCtor(buffer + 8);
    PlayerDataFull* data = dataOf(this);
    field<int32>(buffer, 0) =
        field<int32>(data->m_Wanted, 0);
    field<uint8>(buffer, 4) =
        field<uint8>(data->m_Wanted, 0x2C);
    std::memcpy(buffer + 8, data->m_pClothes, 0x78);
    field<uint8>(buffer, 0x80) =
        static_cast<uint8>(data->m_nChosenWeapon);
    field<float>(buffer, 0x84) =
        field<float>(data->m_Wanted, 0x14);
    ext_PedSaveStructureConstruct(buffer + 0x88, this);
    auto saveBlock = [](const void* src, int32 size) {
        void* copy = std::malloc(size);
        std::memcpy(copy, src, size);
        ext_SaveDataToWorkBuffer(copy, size);
        std::free(copy);
    };
    int32 size = 0x1A4;
    saveBlock(&size, 4);
    saveBlock(buffer + 0x88, 0x1A4);
    size = 0x88;
    saveBlock(&size, 4);
    saveBlock(buffer, 0x88);
    return true;
}

// 0x5774B8
bool CPlayerPed::Load() {
    alignas(8) uint8 buffer[0x88 + 0x1A4];
    ext_PedClothesDescCtor(buffer + 8);
    int32 size = 0;
    ext_LoadDataFromWorkBuffer(&size, 4);
    ext_LoadDataFromWorkBuffer(buffer + 0x88, 0x1A4);
    ext_PedSaveStructureExtract(buffer + 0x88, this);
    ext_LoadDataFromWorkBuffer(buffer + 0x88, 4);
    ext_LoadDataFromWorkBuffer(buffer, 0x88);
    PlayerDataFull* data = dataOf(this);
    field<int32>(data->m_Wanted, 0) = field<int32>(buffer, 0);
    field<int32>(data->m_Wanted, 0x2C) =
        field<uint8>(buffer, 4);
    std::memcpy(data->m_pClothes, buffer + 8, 0x78);
    data->m_nChosenWeapon =
        static_cast<int8>(field<uint8>(buffer, 0x80));
    field<float>(data->m_Wanted, 0x14) =
        field<float>(buffer, 0x84);
    return true;
}

// 0x5C9C18 (weak in the original; empty)
__attribute__((weak)) void CPlayerPed::SetMoveAnim() {}
