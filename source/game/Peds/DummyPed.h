#pragma once

#include "../Core/Dummy.h" // CDummy (size 0x60)

// CDummyPed — original in Peds/DummyPed.h (DWARF decl
// DummyPed.h:14, size 0x68) and Peds/DummyPed.cpp (ctor
// DummyPed.cpp:15). All 5 ledger CDummyPed rows (3 unique
// bodies; C1/C2 ctor and D1/D2 dtor share bodies, D0 is the
// deleting dtor) are reimplemented in DummyPed.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Relation to CDummy (TERAMATI): CDummyPed derives publicly
// from CDummy (DWARF inheritance at +0x00), NOT from CPed —
// it is a bare dummy entity (type 5, set by CDummy's ctor)
// carrying only a ped type and an occupation tag. It adds no
// virtuals: vtable _ZTV9CDummyPed @ 0x831D68 (size 0xC8,
// address point +0x10) is the plain CEntity vtable (23 slots)
// with only slots 0/1 replaced by CDummyPed D2/D0; slots
// 2..22 are the CEntity implementations unchanged
// (relocations TERAMATI). No typeinfo symbol exists in the
// target (RTTI off, TERAMATI).
//
// Layout (DWARF, TERAMATI): m_nPedType (ePedType, decl
// DummyPed.h:17) sits at +0x5C, inside CDummy/CEntity's tail
// padding (m_info ends at +0x5B); m_nPedOccupation (uint32,
// decl DummyPed.h:18) at +0x60; sizeof 0x68. Neither member
// is initialised by the ctor (quirk TERAMATI, see
// DummyPed.cpp) — both hold whatever the storage contained
// until a setter runs.
//
// Allocation is inherited from CDummy: operator new/delete
// are CDummy's dummy-pool pair (D0 tail-calls
// CDummy::operator delete, TERAMATI) and the pool stride is
// sizeof(CDummy) == 0x60, smaller than sizeof(CDummyPed) ==
// 0x68, so a pool-allocated CDummyPed's m_nPedOccupation at
// +0x60 would overlap the next slot (INFERENSI from the two
// sizes; whether the original ever pool-allocates this class
// is BELUM TERBUKTI — no direct BL caller of the ctor was
// found in the target, so construction sites are BELUM
// TERBUKTI).
//
// ePedType is only forward-declared here (fixed underlying
// type, as in Population.h/PopCycle.h); the full enum is
// canonical in Peds/PedType.h, which is not included because
// it also defines CAcquaintance and would clash with Ped.h's
// stand-in until integration dedupes them.

enum ePedType : int32; // full enum in Peds/PedType.h

class CDummyPed : public CDummy {
public:
    ePedType m_nPedType;      // +0x5C (in base tail padding)
    uint32 m_nPedOccupation;  // +0x60

    CDummyPed();           // C1/C2 0x59491C: CDummy() only
    ~CDummyPed() override; // D1/D2 0x59494C (tail to CDummy
                           // D2), D0 0x594950 (+ CDummy pool
                           // free via inherited operator
                           // delete)

    // Inline accessors: declared in DWARF DummyPed.h:24-28
    // with no symbol in the binary (inlined in the original,
    // TERAMATI). Bodies INFERENSI from the declarations —
    // plain member load/store, nothing else is possible at
    // these sizes, but the exact original text is BELUM
    // TERBUKTI.
    void SetPedType(ePedType pedType) { m_nPedType = pedType; }
    ePedType GetPedType() { return m_nPedType; }
    void SetPedOccupation(uint32 occupation) {
        m_nPedOccupation = occupation;
    }
    uint32 GetPedOccupation() { return m_nPedOccupation; }
};

VALIDATE_SIZE(CDummyPed, 0x68);
VALIDATE_OFFSET(CDummyPed, m_nPedType, 0x5C);
VALIDATE_OFFSET(CDummyPed, m_nPedOccupation, 0x60);
