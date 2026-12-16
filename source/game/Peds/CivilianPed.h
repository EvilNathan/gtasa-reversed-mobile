#pragma once

#include "Ped.h" // CPed (size 0x988)

// CCivilianPed — original in Peds/CivilianPed.cpp (DWARF decl
// CivilianPed.h:41, size 0x988, i.e. exactly CPed's size: the
// class adds no data members, TERAMATI). All 6 ledger
// CCivilianPed rows (4 unique addresses; C1/C2 ctor and D1/D2
// dtor share bodies, D0 deleting dtor 0x593FA0 is
// compiler-generated from ~CCivilianPed + the inherited
// CPed::operator delete) are reimplemented in CivilianPed.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF /
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV12CCivilianPed @ 0x831B98 (address point +0x10):
// CPed's 27 slots with only the destructor (slots 0/1, DWARF
// vtable_elem_location 0) and ProcessControl (slot 11) overridden
// (relocations TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ePedType is only forward-declared below: its full DWARF
//   definition lives in Peds/PedType.h, which cannot be included
//   with Ped.h (both define CAcquaintance; see PedType.h note).
// - Core/GangWars.cpp and Peds/Population.cpp carry local
//   stand-in CCivilianPed definitions (same ctor signature,
//   size 0x988); Core/Pools.cpp and Control/RoadBlocks.cpp call
//   the ctor through asm-labelled externals. All four must
//   dedupe against this header.

enum ePedType : int32; // full enum in Peds/PedType.h:42

class CCivilianPed : public CPed {
public:
    // C1/C2 0x593F54. Parameter names TERAMATI from DWARF
    // (CivilianPed.cpp:19); PedType is passed on to CPed(uint32).
    CCivilianPed(ePedType PedType, uint32 PedModelIndex);
    ~CCivilianPed() override; // D1/D2 0x593F9C, D0 0x593FA0

    void ProcessControl() override; // 0x593FC4
};

VALIDATE_SIZE(CCivilianPed, 0x988);
// No own members; pin the inherited offsets this class touches
// (already validated for CPed in Ped.h, repeated here so the
// derived layout is checked as used).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CCivilianPed, m_nFlags, 0x28);
VALIDATE_OFFSET(CCivilianPed, m_PedSpeechAudioEntity, 0x340);
VALIDATE_OFFSET(CCivilianPed, CharCreatedBy, 0x548);
VALIDATE_OFFSET(CCivilianPed, m_nPedState, 0x54C);
VALIDATE_OFFSET(CCivilianPed, m_WeaponSlots, 0x730);
VALIDATE_OFFSET(CCivilianPed, m_nCurrentWeapon, 0x8DC);
#pragma GCC diagnostic pop
