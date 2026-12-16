#pragma once

#include "Ped.h" // CPed (size 0x988)

// CEmergencyPed — original in Peds/EmergencyPed.cpp (DWARF decl
// EmergencyPed.h:39, size 0x988, i.e. exactly CPed's size: the
// class adds no data members, TERAMATI). All 5 ledger
// CEmergencyPed rows (4 unique addresses; C1/C2 ctor share a
// body, D0 deleting dtor 0x594AA4 is compiler-generated) are
// reimplemented in EmergencyPed.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// No destructor is declared (DWARF decl lines 44 ctor / 47
// ProcessControl / 48 InRange leave no room for one, and the
// binary has no CEmergencyPed D1/D2 symbol): the implicit
// destructor's deleting form D0 @ 0x594AA4 (weak) calls
// CPed::~CPed then the inherited CPed::operator delete
// (TERAMATI). Vtable _ZTV13CEmergencyPed @ 0x831E30 (address
// point +0x10): CPed's 27 slots with only the deleting
// destructor (slot 1) and ProcessControl (slot 11) overridden;
// slot 0 points straight at CPed::~CPed (D2) (relocations
// TERAMATI). InRange is non-virtual (no vtable slot).

class CEmergencyPed : public CPed {
public:
    // 0x594974. Parameter names BELUM TERBUKTI; roles TERAMATI
    // from the calls: first goes to CPed(uint32), second to
    // SetModelIndex(uint32).
    CEmergencyPed(uint32 pedType, uint32 modelIndex);

    void ProcessControl() override; // 0x5949BC
    bool InRange(CPed* ped);        // 0x594A2C
};

VALIDATE_SIZE(CEmergencyPed, 0x988);
