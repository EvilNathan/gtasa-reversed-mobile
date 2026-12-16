#pragma once

#include "PlayerInfo.h" // CPlayerPedData (canonical, full layout)

// CPlayerPedData method bodies — originals in Core/player.cpp,
// 0x4F10CC..0x4F1364. All 7 ledger CPlayerPedData rows
// (5 distinct bodies; C1/C2 ctor share 0x4F10CC, D1/D2 dtor
// share 0x4F125C) are reimplemented in PlayerPedData.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The class layout is NOT redefined here: Core/PlayerInfo.h
// already defines CPlayerPedData (player.h:48, size 0xD8, full
// DWARF layout with VALIDATE_SIZE/OFFSET pins) and this header
// only reuses/pins that definition. PlayerInfo.h declares no
// CPlayerPedData methods, however, so the bodies cannot be
// written as member definitions without editing that header;
// they are defined in PlayerPedData.cpp as asm-labelled free
// functions carrying the exact original mangled names, taking
// the object as first argument. At integration, add the five
// method declarations to the class in PlayerInfo.h (or move
// the class definition into this header and have PlayerInfo.h
// include it) and convert the definitions to member form —
// the emitted symbols do not change.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h carries a second, partial CPlayerPedData
//   (named head, opaque tail from 0x50, m_flags word instead
//   of the named bitfields); it cannot be included together
//   with PlayerInfo.h/this header. PlayerPed.cpp carries a
//   third copy as local struct PlayerDataFull, whose comment
//   on +0xC4 is wrong: DWARF bit_offset/size (LOSTime
//   offset 1 size 31, LOS offset 0 size 1 in a uint32) put
//   m_LastHSMissileLOSTime at bits 0..30 and
//   m_bLastHSMissileLOS at bit 31 (TERAMATI), as PlayerInfo.h
//   has it, not bit 0.
// - Core/World.cpp carries a local minimal CPlayerPedData
//   (DeAllocateData declaration only) and Core/World.h an
//   opaque 0xD8 byte block; tests/collision_stubs.cpp,
//   tests/test_world.cpp and tests/test_player_ped.cpp carry
//   weak stubs for DeAllocateData/AllocateData/
//   SetInitialState — the strong definitions in
//   PlayerPedData.cpp win over the weak stubs.
// - PlayerPed.cpp and World.cpp reach AllocateData/
//   SetInitialState/DeAllocateData through asm labels / the
//   local declaration; they can call through this header at
//   dedupe.
//
// Layout pins beyond PlayerInfo.h's (all TERAMATI, DWARF
// player.h:48..146): no vtable, no base.
VALIDATE_SIZE(CPlayerPedData, 0xD8);
VALIDATE_OFFSET(CPlayerPedData, m_pClothes, 0x08);
VALIDATE_OFFSET(CPlayerPedData, m_ArrestingOfficer, 0x10);
VALIDATE_OFFSET(CPlayerPedData, m_vecFightMovement, 0x18);
VALIDATE_OFFSET(CPlayerPedData, m_moveBlendRatio, 0x20);
VALIDATE_OFFSET(CPlayerPedData, m_fSprintControlCounter, 0x28);
VALIDATE_OFFSET(CPlayerPedData, m_nChosenWeapon, 0x2C);
VALIDATE_OFFSET(CPlayerPedData, m_nCarDangerCounter, 0x2D);
VALIDATE_OFFSET(CPlayerPedData, m_nStandStillTimer, 0x30);
VALIDATE_OFFSET(CPlayerPedData, m_nHitAnimDelayTimer, 0x34);
VALIDATE_OFFSET(CPlayerPedData, m_fAttackButtonCounter, 0x38);
VALIDATE_OFFSET(CPlayerPedData, m_PlayerGroup, 0x4C);
VALIDATE_OFFSET(CPlayerPedData, m_AdrenalineEndTime, 0x50);
VALIDATE_OFFSET(CPlayerPedData, m_nDrunkenness, 0x54);
VALIDATE_OFFSET(CPlayerPedData, m_bFadeDrunkenness, 0x55);
VALIDATE_OFFSET(CPlayerPedData, m_nDrugLevel, 0x56);
VALIDATE_OFFSET(CPlayerPedData, m_nScriptLimitToGangSize, 0x57);
VALIDATE_OFFSET(CPlayerPedData, m_MeleeWeaponAnimReferenced, 0x5C);
VALIDATE_OFFSET(CPlayerPedData, m_MeleeWeaponAnimReferencedExtra, 0x60);
VALIDATE_OFFSET(CPlayerPedData, m_fFPSMoveHeading, 0x64);
VALIDATE_OFFSET(CPlayerPedData, m_fLookPitch, 0x68);
VALIDATE_OFFSET(CPlayerPedData, m_fSkateBoardSpeed, 0x6C);
VALIDATE_OFFSET(CPlayerPedData, m_fSkateBoardLean, 0x70);
VALIDATE_OFFSET(CPlayerPedData, m_pSpecialAtomic, 0x78);
VALIDATE_OFFSET(CPlayerPedData, m_fGunSpinSpeed, 0x80);
VALIDATE_OFFSET(CPlayerPedData, m_fGunSpinAngle, 0x84);
VALIDATE_OFFSET(CPlayerPedData, m_LastTimeFiring, 0x88);
VALIDATE_OFFSET(CPlayerPedData, m_nTargetBone, 0x8C);
VALIDATE_OFFSET(CPlayerPedData, m_busFaresCollected, 0x9C);
VALIDATE_OFFSET(CPlayerPedData, m_bPlayerSprintDisabled, 0xA0);
VALIDATE_OFFSET(CPlayerPedData, m_bDontAllowWeaponChange, 0xA1);
VALIDATE_OFFSET(CPlayerPedData, m_bForceInteriorLighting, 0xA2);
VALIDATE_OFFSET(CPlayerPedData, m_DPadDownPressedInMilliseconds, 0xA4);
VALIDATE_OFFSET(CPlayerPedData, m_DPadUpPressedInMilliseconds, 0xA6);
VALIDATE_OFFSET(CPlayerPedData, m_wetness, 0xA8);
VALIDATE_OFFSET(CPlayerPedData, m_playersGangActive, 0xA9);
VALIDATE_OFFSET(CPlayerPedData, m_waterCoverPerc, 0xAA);
VALIDATE_OFFSET(CPlayerPedData, m_waterHeight, 0xAC);
VALIDATE_OFFSET(CPlayerPedData, m_FireHSMissilePressedTime, 0xB0);
VALIDATE_OFFSET(CPlayerPedData, m_nModelIndexOfLastBuildingShot, 0xC0);
VALIDATE_OFFSET(CPlayerPedData, m_pCurrentProstitutePed, 0xC8);

// Ledger symbols, in address order. Free-function form for the
// reason above; `self` is the original `this`.
void CPlayerPedDataCtor(CPlayerPedData* self)
    asm("_ZN14CPlayerPedDataC1Ev"); // 0x4F10CC (C1)
void CPlayerPedDataCtor2(CPlayerPedData* self)
    asm("_ZN14CPlayerPedDataC2Ev"); // 0x4F10CC (C2)
void CPlayerPedDataSetInitialState(CPlayerPedData* self)
    asm("_ZN14CPlayerPedData15SetInitialStateEv"); // 0x4F119C
void CPlayerPedDataDtor(CPlayerPedData* self)
    asm("_ZN14CPlayerPedDataD1Ev"); // 0x4F125C (D1)
void CPlayerPedDataDtor2(CPlayerPedData* self)
    asm("_ZN14CPlayerPedDataD2Ev"); // 0x4F125C (D2)
void CPlayerPedDataAllocateData(CPlayerPedData* self)
    asm("_ZN14CPlayerPedData12AllocateDataEv"); // 0x4F12A4
void CPlayerPedDataDeAllocateData(CPlayerPedData* self)
    asm("_ZN14CPlayerPedData14DeAllocateDataEv"); // 0x4F131C
