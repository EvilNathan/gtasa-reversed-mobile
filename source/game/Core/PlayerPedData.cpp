// CPlayerPedData bodies from the arm64 disassembly of the
// locked target build (see PlayerPedData.h for the symbol
// list and why these are asm-labelled free functions rather
// than member definitions). Status: reversed, NOT verified
// on device. Claims TERAMATI unless marked otherwise.
//
// External calls, all resolved through the PLT relocations of
// the locked build (TERAMATI):
// - CStats::GetFatAndMuscleModifier (0x4FF82C), abilities
//   7 = STAT_MODIFIER_SPRINT_ENERGY, 8 =
//   STAT_MODIFIER_BREATH_UNDERWATER (Stats.h enum, DWARF).
// - CWanted::Initialise (0x504D58),
//   CPedClothesDesc::CPedClothesDesc (0x5409FC),
//   CPedClothesDesc::Initialise (0x540A08).
// - CAEPoliceScannerAudioEntity::~CAEPoliceScannerAudioEntity
//   D1 (0x4799C8) on the entity embedded at CWanted+0x308,
//   and its vtable _ZTV27CAEPoliceScannerAudioEntity
//   (0x82F6E0, address point +0x10) stored at CWanted+0x308
//   by AllocateData. Wanted.h's opaque scanner definition
//   conflicts with Audio/AEPoliceScannerAudioEntity.h, so
//   both are reached by asm label here; the vtable reference
//   is weak so host tests link without the audio TU (it
//   resolves to the real vtable when that TU is linked).
// - operator new (0x3A0 / 0x78 bytes), memset, operator
//   delete. There is no CWanted or CPedClothesDesc destructor
//   call in either teardown body (TERAMATI): CWanted has no
//   dtor symbol in the ledger and CPedClothesDesc none
//   either; only the embedded scanner is destroyed.

#include "PlayerPedData.h"

#include <cstddef>
#include <cstring>
#include <new>

#include "../Peds/PedClothesDesc.h" // CPedClothesDesc (0x78)
#include "Stats.h"                  // CStats, eStatModAbilities
#include "Wanted.h"                 // CWanted (0x3A0)

void ScannerDtor(void* scanner)
    asm("_ZN27CAEPoliceScannerAudioEntityD1Ev"); // 0x4799C8
__attribute__((weak)) extern char kScannerVtable[]
    asm("_ZTV27CAEPoliceScannerAudioEntity"); // 0x82F6E0

namespace {

// The flag word at +0x48 is read/written as a uint16 by the
// original (ldrh/strh, TERAMATI); the upper half of the
// bitfield container at +0x4A is never touched.
uint16 ReadFlags(const CPlayerPedData* self) {
    uint16 flags;
    std::memcpy(&flags,
                reinterpret_cast<const char*>(self) + 0x48,
                sizeof(flags));
    return flags;
}
void WriteFlags(CPlayerPedData* self, uint16 flags) {
    std::memcpy(reinterpret_cast<char*>(self) + 0x48, &flags,
                sizeof(flags));
}

// Shared flag transform of ctor and SetInitialState
// (TERAMATI): flags = ((flags & 0xE7A0) | 0x1010), then after
// the breath stat is read, flags &= ~0x80. Net effect: bits
// 5 (bAllMeleeAttackPtsBlocked), 8 (m_GroupStuffDisabled),
// 9 (m_GroupAlwaysFollow), 10 (m_GroupNeverFollow) and the
// unnamed bits 13..15 are PRESERVED from whatever was in
// memory before; bits 4 (bCanBeDamaged) and 12
// (m_bRenderWeapon) are set; bits 0,1,2,3,6,7,11 are
// cleared. Quirk kept: neither body zeroes the flag word.
uint16 TransformFlags(uint16 flags) {
    return static_cast<uint16>((flags & 0xE7A0) | 0x1010);
}
void ClearRequireHandleBreath(CPlayerPedData* self) {
    WriteFlags(self,
               static_cast<uint16>(ReadFlags(self) & ~0x80));
}

// Tail shared by ctor and SetInitialState (TERAMATI):
// sprint/breath energy come from the fat/muscle stat
// modifiers, in this order, with the sprint control counter
// zeroed between the two calls.
void ReadEnergyStats(CPlayerPedData* self) {
    self->m_fSprintEnergy = CStats::GetFatAndMuscleModifier(
        STAT_MODIFIER_SPRINT_ENERGY); // ability 7
    self->m_fSprintControlCounter = 0.0f;
    self->m_fBreath = CStats::GetFatAndMuscleModifier(
        STAT_MODIFIER_BREATH_UNDERWATER); // ability 8
    ClearRequireHandleBreath(self);
}

// Missile-target tail shared by both bodies (TERAMATI):
// no target, no building shot, LOS flag set with time 0
// (the +0xC4 word is stored as 0x80000000).
void ResetMissileTarget(CPlayerPedData* self) {
    self->m_LastHSMissileTarget = nullptr;
    self->m_nModelIndexOfLastBuildingShot = -1;
    self->m_LastHSMissileLOSTime = 0;
    self->m_bLastHSMissileLOS = 1;
}

void CtorImpl(CPlayerPedData* self) {
    const uint16 flags = TransformFlags(ReadFlags(self));
    self->m_nScriptLimitToGangSize = 99; // 0x63
    self->m_playersGangActive = 1;
    self->m_MeleeWeaponAnimReferenced = 0;
    self->m_MeleeWeaponAnimReferencedExtra = 0;
    self->m_fFPSMoveHeading = 0.0f;
    self->m_fLookPitch = 0.0f;
    self->m_fSkateBoardSpeed = 0.0f;
    self->m_nChosenWeapon = 0;
    self->m_nCarDangerCounter = 0;
    self->m_nStandStillTimer = 0;
    self->m_moveBlendRatio = 0.0f;
    self->m_pDangerCar = nullptr;
    self->m_nHitAnimDelayTimer = 0;
    self->m_fAttackButtonCounter = 0.0f;
    self->m_nDrugLevel = 0;
    self->m_nDrunkenness = 0;
    self->m_bFadeDrunkenness = 0;
    self->m_AdrenalineEndTime = 0;
    self->m_DPadDownPressedInMilliseconds = 0;
    self->m_DPadUpPressedInMilliseconds = 0;
    self->m_bForceInteriorLighting = false;
    self->m_bPlayerSprintDisabled = false;
    self->m_bDontAllowWeaponChange = false;
    self->m_Wanted = nullptr;
    self->m_pClothes = nullptr;
    self->m_ArrestingOfficer = nullptr;
    self->m_vecFightMovement.x = 0.0f;
    self->m_vecFightMovement.y = 0.0f;
    self->m_fGunSpinSpeed = 0.0f;
    self->m_fGunSpinAngle = 0.0f;
    self->m_LastTimeFiring = 0;
    self->m_nTargetBone = 0;
    self->m_vecTargetBoneOffset.x = 0.0f;
    self->m_vecTargetBoneOffset.y = 0.0f;
    self->m_vecTargetBoneOffset.z = 0.0f;
    self->m_busFaresCollected = 0;
    WriteFlags(self, flags);
    self->m_wetness = 0;
    ReadEnergyStats(self);
    self->m_pCurrentProstitutePed = nullptr;
    self->m_pLastProstituteShagged = nullptr;
    self->m_pSpecialAtomic = nullptr;
    self->m_FireHSMissilePressedTime = 0;
    ResetMissileTarget(self);
    // Untouched by the ctor (TERAMATI, quirks kept):
    // m_PlayerGroup (+0x4C), m_fSkateBoardLean (+0x70),
    // m_waterCoverPerc (+0xAA), m_waterHeight (+0xAC), the
    // preserved flag bits above, and all padding.
}

void SetInitialStateImpl(CPlayerPedData* self) {
    const uint16 flags = TransformFlags(ReadFlags(self));
    self->m_nDrugLevel = 0;
    self->m_nScriptLimitToGangSize = 99; // 0x63, same store
    self->m_playersGangActive = 1;
    self->m_nChosenWeapon = 0;
    self->m_nCarDangerCounter = 0;
    self->m_nStandStillTimer = 0;
    self->m_moveBlendRatio = 0.0f;
    self->m_pDangerCar = nullptr;
    self->m_nHitAnimDelayTimer = 0;
    self->m_fAttackButtonCounter = 0.0f;
    self->m_nDrunkenness = 0;
    self->m_bFadeDrunkenness = 0;
    self->m_AdrenalineEndTime = 0;
    self->m_fFPSMoveHeading = 0.0f;
    self->m_fLookPitch = 0.0f;
    self->m_fSkateBoardSpeed = 0.0f;
    self->m_bPlayerSprintDisabled = false;
    self->m_bDontAllowWeaponChange = false;
    self->m_bForceInteriorLighting = false;
    self->m_DPadDownPressedInMilliseconds = 0;
    self->m_DPadUpPressedInMilliseconds = 0;
    self->m_ArrestingOfficer = nullptr;
    self->m_vecFightMovement.x = 0.0f;
    self->m_vecFightMovement.y = 0.0f;
    self->m_fGunSpinSpeed = 0.0f;
    self->m_fGunSpinAngle = 0.0f;
    self->m_LastTimeFiring = 0;
    self->m_nTargetBone = 0;
    self->m_vecTargetBoneOffset.x = 0.0f;
    self->m_vecTargetBoneOffset.y = 0.0f;
    self->m_vecTargetBoneOffset.z = 0.0f;
    self->m_busFaresCollected = 0;
    WriteFlags(self, flags);
    self->m_wetness = 0;
    ReadEnergyStats(self);
    self->m_FireHSMissilePressedTime = 0;
    self->m_pCurrentProstitutePed = nullptr;
    self->m_pLastProstituteShagged = nullptr;
    ResetMissileTarget(self);
    // Untouched by SetInitialState (TERAMATI, quirks kept):
    // m_Wanted and m_pClothes (the allocations survive a
    // reset — unlike the ctor, which nulls them),
    // m_PlayerGroup, both melee-anim references (+0x5C/+0x60,
    // zeroed only by the ctor), m_fSkateBoardLean,
    // m_pSpecialAtomic (nulled only by the ctor),
    // m_waterCoverPerc, m_waterHeight, preserved flag bits,
    // and all padding.
}

void DestroyWanted(CWanted* wanted) {
    ScannerDtor(reinterpret_cast<char*>(wanted) + 0x308);
    ::operator delete(wanted);
}

void DtorImpl(CPlayerPedData* self) {
    if (self->m_Wanted) {
        DestroyWanted(self->m_Wanted);
        self->m_Wanted = nullptr;
    }
    if (self->m_pClothes) {
        ::operator delete(self->m_pClothes);
        self->m_pClothes = nullptr;
    }
}

} // namespace

void CPlayerPedDataCtor(CPlayerPedData* self) { CtorImpl(self); }
void CPlayerPedDataCtor2(CPlayerPedData* self) { CtorImpl(self); }

void CPlayerPedDataSetInitialState(CPlayerPedData* self) {
    SetInitialStateImpl(self);
}

void CPlayerPedDataDtor(CPlayerPedData* self) { DtorImpl(self); }
void CPlayerPedDataDtor2(CPlayerPedData* self) { DtorImpl(self); }

void CPlayerPedDataAllocateData(CPlayerPedData* self) {
    if (!self->m_Wanted) {
        // Inlined CWanted construction (TERAMATI): raw
        // 0x3A0-byte allocation, fully zeroed, then the
        // embedded scanner's vptr (vtable + 0x10) stored at
        // +0x308. Nothing else is initialised here;
        // Initialise() below does the rest. A pre-existing
        // m_Wanted is NOT re-zeroed (quirk kept).
        void* raw = ::operator new(sizeof(CWanted));
        std::memset(raw, 0, sizeof(CWanted));
        void* vptr = kScannerVtable + 0x10;
        std::memcpy(static_cast<char*>(raw) + 0x308, &vptr,
                    sizeof(vptr));
        self->m_Wanted = static_cast<CWanted*>(raw);
    }
    self->m_Wanted->Initialise();
    if (!self->m_pClothes)
        self->m_pClothes = new CPedClothesDesc;
    // Tail call in the original; runs whether the clothes
    // desc was just allocated or already existed (TERAMATI).
    self->m_pClothes->Initialise();
}

void CPlayerPedDataDeAllocateData(CPlayerPedData* self) {
    if (self->m_Wanted)
        DestroyWanted(self->m_Wanted);
    // Both pointers are nulled unconditionally here, even
    // when they were already null (TERAMATI; the dtor only
    // nulls inside its non-null branches — same end state).
    self->m_Wanted = nullptr;
    if (self->m_pClothes)
        ::operator delete(self->m_pClothes);
    self->m_pClothes = nullptr;
}
