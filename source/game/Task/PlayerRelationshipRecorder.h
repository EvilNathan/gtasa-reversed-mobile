#pragma once

#include "../../core/Types.h"

// CPlayerRelationshipRecorder + CPlayerRelationshipRecord —
// original in Task/PlayerRelationships.cpp (DWARF decl
// Task/PlayerRelationships.h:6 record, :20 recorder). All 10
// ledger symbols (8 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in PlayerRelationshipRecorder.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, 0x5D6BB4..0x5D7334). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks TERAMATI, preserved as-is:
// - AddRelationship only ever writes slot 0, and only when
//   slot 0 is already occupied; with slot 0 empty it does
//   nothing, so a recorded relationship is silently lost
//   (and RecordRelationshipWithPlayer clearing the ped from
//   slot 0 first guarantees that loss). Slots 1..15 are
//   never written by any function here.
// - Clear/Get match on pointer equality with no null check,
//   so a nullptr ped matches the first empty slot (Get then
//   returns that slot's stale m_iType).
// - RecordRelationshipWithPlayer dereferences ped+0x538
//   (CPed::m_pPedIntelligence, Peds/Ped.h) with no null
//   check on ped or the intelligence pointer, asks
//   IsKillPedTask, then IsFollowPedTask, then IsKillPedTask
//   again on the same task, and only reads the second bool
//   out-parameter of each call (all bools pre-zeroed).
//   Type 3 for the first two hits, type 7 for the second
//   kill hit; what 3/7 mean is BELUM TERBUKTI.
// - Flush (also the ctor/dtor body, inlined) zeroes only
//   m_pPed and m_iType per record; record padding bytes
//   +0x09..+0x0F are left untouched.
//
// Integration conflicts: none known. CPed is forward-declared
// only; the .cpp reaches m_pPedIntelligence by raw offset and
// CTaskManager/CTaskCategories via asm labels, so no other
// header is pulled in. PedIntelligence.cpp currently reaches
// GetPlayerRelationshipRecorder/Clear/Record via its own asm
// labels (same mangled names); dedupe to this header when
// integrating.

class CPed;

// CPlayerRelationshipRecord (PlayerRelationships.h:6, size
// 0x10, DWARF). No methods in DWARF.
class CPlayerRelationshipRecord {
public:
    const CPed* m_pPed; // 0x00
    uint8 m_iType;      // 0x08
    // 0x09..0x0F padding
};
VALIDATE_SIZE(CPlayerRelationshipRecord, 0x10);
VALIDATE_OFFSET(CPlayerRelationshipRecord, m_pPed, 0x0);
VALIDATE_OFFSET(CPlayerRelationshipRecord, m_iType, 0x8);

class CPlayerRelationshipRecorder {
public:
    enum { MAX_PLAYER_RELATIONSHIPS = 16 }; // DWARF :24

    ~CPlayerRelationshipRecorder(); // 0x5D6D6C (D1/D2)
    // Clears any existing record for ped, then classifies
    // ped's active task (see quirks above) and AddRelationship
    // type 3 or 7 when a category check hits.
    void RecordRelationshipWithPlayer(const CPed* ped); // 0x5D70E0
    // First matching slot's m_iType, else 0.
    uint8 GetRelationshipWithPlayer(const CPed* ped) const; // 0x5D6F90
    // Zeroes the first matching slot only.
    void ClearRelationshipWithPlayer(const CPed* ped); // 0x5D6DF0
    // Zeroes m_pPed/m_iType of all 16 records.
    void Flush(); // 0x5D6CE8

    // Private in DWARF (no DW_AT_accessibility); public here
    // so VALIDATE_OFFSET can name it, as elsewhere in tree.
    CPlayerRelationshipRecord
        m_records[MAX_PLAYER_RELATIONSHIPS]; // 0x00

private:
    // Private in DWARF (no DW_AT_accessibility, unlike the
    // public methods above); the friend grant for the
    // singleton accessor is INFERENSI from that + its body.
    friend CPlayerRelationshipRecorder*
    GetPlayerRelationshipRecorder();
    CPlayerRelationshipRecorder(); // 0x5D6C64 (C1/C2), = Flush

    // Slot-0-only, occupied-only write (see quirks above);
    // type is truncated to uint8.
    void AddRelationship(const CPed* ped,
                         const int type); // 0x5D6F7C
};
VALIDATE_SIZE(CPlayerRelationshipRecorder, 0x100);
VALIDATE_OFFSET(CPlayerRelationshipRecorder, m_records, 0x0);

// Lazy singleton: static pRecorder (0xC9C350), allocated with
// operator new(0x100) + ctor on first call, never freed.
CPlayerRelationshipRecorder* GetPlayerRelationshipRecorder(); // 0x5D6BB4
