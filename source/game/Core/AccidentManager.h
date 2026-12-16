#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CAccident + CAccidentManager — original in Core/accident.cpp
// (DWARF decl Core/accident.h:17 / :45, sizes 0x10 / 0x100).
// All 10 ledger rows for Core/accident.cpp (8 unique symbols;
// ctor/dtor C1/C2 and D1/D2 share bodies) are reimplemented in
// AccidentManager.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...), 0x49E900..
// 0x49EEE8. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/TaskComplexMedicTreatInjuredPed.h defines a minimal
//   CAccident with the same layout, Vehicles/CarCtrl.cpp a local
//   stand-in CAccident/CAccidentManager/GetAccidentManager, and
//   Peds/Ped.h only forward-declares CAccident. This header is
//   the canonical definition; do not include a second one in
//   the same TU.
// - tests/collision_stubs.cpp weak-stubs GetAccidentManager,
//   ReportAccident, ComputeNoOfFreeAccidents and both
//   GetNearestFreeAccident variants; the strong definitions in
//   AccidentManager.cpp win at link time.

class CPed;

// CAccident (accident.h:17, size 0x10, DWARF). The DWARF also
// declares CAccident(), CAccident(CPed*) and ~CAccident()
// (accident.h:21/27/33) but no out-of-line symbols exist in the
// binary (inlined only, no ledger rows); the implicit
// equivalents from the member initialisers below reproduce the
// observed zeroing, padding bytes untouched (TERAMATI).
class CAccident {
public:
    CPed* m_pInjuredPed = nullptr; // 0x00
    bool m_bBeingDealtWith = false; // 0x08
    bool m_bHealed = false;         // 0x09
    uint8 m_pad0A[6];               // 0x0A, never written

    // True only when an injured ped is present, nobody is
    // dealing with it, it is not healed, and the ped is not in
    // water (physical flag bit 8 at ped+0x64, TERAMATI; flag
    // name from Core/Physical.h). A null ped is NOT free.
    bool IsFree() const; // 0x49E900
};
VALIDATE_SIZE(CAccident, 0x10);
VALIDATE_OFFSET(CAccident, m_pInjuredPed, 0x0);
VALIDATE_OFFSET(CAccident, m_bBeingDealtWith, 0x8);
VALIDATE_OFFSET(CAccident, m_bHealed, 0x9);

class CAccidentManager {
public:
    enum { MAX_NUM_ACCIDENTS = 16 }; // accident.h:49, DWARF

    // Zeroes every slot's ped pointer and both bools; the
    // padding bytes of each slot are left as-is (TERAMATI).
    CAccidentManager();  // 0x49E9F0
    ~CAccidentManager(); // 0x49EA74, empty

    // Ignored unless the ped's CharCreatedBy (ped+0x548) is not
    // 2 and its bAllowMedicsToReviveMe flag (ped flags word at
    // ped+0x584, bit 31) is set. Also ignored when the ped is
    // already in any slot (checked across all 16, even past an
    // empty slot) or no slot is empty. Otherwise the first
    // empty slot takes the ped, both bools are cleared, and
    // CEntity::RegisterReference(&slot.m_pInjuredPed) is called
    // on the ped so the slot nulls itself if the ped dies
    // (TERAMATI; flag/field names from Peds/Ped.h).
    void ReportAccident(CPed* ped); // 0x49EA78

    // Count of slots for which IsFree() holds (inlined there).
    int32 ComputeNoOfFreeAccidents() const; // 0x49EC80

    // Nearest IsFree() slot by squared distance to pos (ped
    // position from its matrix at ped+0x18, translation +0x30,
    // else the simple transform at ped+0x08; TERAMATI). The
    // running best starts at FLT_MAX and only a strictly
    // smaller distance replaces it, so ties keep the earlier
    // slot and a NaN distance never wins. When the bool is
    // true, peds with bRemoveHead set (ped flags bit 15) are
    // skipped (TERAMATI; the parameter's original name is not
    // in DWARF, BELUM TERBUKTI).
    CAccident* GetNearestFreeAccident(const CVector& pos,
                                      bool bSkipRemoveHead);
    // 0x49ECF0
    // As above, additionally skipping the given slot (a null
    // except-pointer skips nothing).
    CAccident* GetNearestFreeAccidentExceptThisOne(
        const CVector& pos, CAccident* accident,
        bool bSkipRemoveHead); // 0x49EDB8

    CAccident m_accidents[MAX_NUM_ACCIDENTS]; // 0x00, DWARF
};
VALIDATE_SIZE(CAccidentManager, 0x100);
VALIDATE_OFFSET(CAccidentManager, m_accidents, 0x0);

// Lazily heap-allocates the singleton (operator new 0x100,
// ctor inlined in the original) and returns it on every later
// call. It is never freed and no destructor is registered
// (TERAMATI).
CAccidentManager* GetAccidentManager(); // 0x49E940
