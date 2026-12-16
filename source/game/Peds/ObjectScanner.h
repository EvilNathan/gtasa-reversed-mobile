#pragma once

#include "EntityScanner.h" // CEntityScanner (canonical base)

// CObjectScanner -- original decl Peds/PedIntelligence.h:171
// (DWARF, size 0x98, containing type CEntityScanner), bodies in
// Peds/PedIntelligence.cpp. Both ledger rows are reimplemented
// in ObjectScanner.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Derived from CEntityScanner with no extra members (size
// stays 0x98) and no virtual override: the original vtable
// (0x832F70) has the single inherited slot pointing at
// CEntityScanner::ScanForEntitiesInRange (TERAMATI via its
// relocation). The DWARF inline-only ctor (decl line 178)
// emitted no ledger symbol, so the implicit ctor/dtor here
// (base ctor/dtor only) match; whether the original declared
// an explicit dtor or further inline members between decl
// lines 179-184 is BELUM TERBUKTI from this batch.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedIntelligence.h carries no CObjectScanner member (only
//   the vehicle/ped scanners as opaque 0x98 blocks); where a
//   CObjectScanner instance lives in the original (the DWARF
//   inlined ctor call at PedIntelligence.cpp:1498 suggests a
//   local/temporary, INFERENSI) is BELUM TERBUKTI here.
// - CPed/CObject are forward-declared only; Ped.h cannot be
//   included alongside EntityScanner.h (stand-in
//   CPedIntelligence, see EntityScanner.h), so the .cpp
//   reaches ped fields by raw offset (each offset noted
//   there) and CPed::IsAlive through an asm-labelled external
//   with the original mangled name.

class CObject;

class CObjectScanner : public CEntityScanner {
public:
    // 0x5B6654 (decl line 185). Skips the scan when the ped
    // is in its vehicle (m_pMyVehicle non-null AND the
    // bInVehicle flag bit set; either one alone does not
    // skip, quirk TERAMATI) or when CPed::IsAlive reports
    // dead; otherwise tail-calls the base scan directly
    // (not through the vtable, TERAMATI) with OBJECT_SCAN.
    void ScanForObjectsInRange(const CPed& ped);

    // 0x5B66A8 (decl line 186, DWARF return type CObject*).
    // Plain load of the inherited m_pClosestEntity (+0x90).
    CObject* GetClosestObjectInRange() const;
};

VALIDATE_SIZE(CObjectScanner, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CObjectScanner, m_timer, 0x8);
VALIDATE_OFFSET(CObjectScanner, m_entities, 0x10);
VALIDATE_OFFSET(CObjectScanner, m_pClosestEntity, 0x90);
#pragma GCC diagnostic pop
