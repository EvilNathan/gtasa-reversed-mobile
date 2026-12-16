#pragma once

#include "EntityScanner.h" // CEntityScanner (canonical base)

// CPedScanner -- original decl Peds/PedIntelligence.h:163
// (DWARF), bodies in Peds/PedIntelligence.cpp. Both ledger
// rows are reimplemented in PedScanner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/nm/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout: no members of its own; size 0x98 == CEntityScanner
// (TERAMATI: CPedIntelligence carries it at +0x218..+0x2AF,
// and GetClosestPedInRange reads the inherited
// m_pClosestEntity at +0x90). The vtable (_ZTV11CPedScanner
// at 0x8330D0) has the single inherited slot pointing at
// CEntityScanner::ScanForEntitiesInRange (relocation
// TERAMATI) -- no override. There is no ctor/dtor ledger
// symbol (nm TERAMATI: only the two functions below plus
// the vtable), so ctor/dtor stay implicit/inline here,
// exactly as the original (CPedIntelligence's ctor inlines
// the base memset + vptr store, TERAMATI there).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedIntelligence.h carries this scanner as an opaque
//   0x98 byte block and PedIntelligence.cpp reaches the
//   vtable through an asm external; replace with this
//   header when integrating.
// - Core/Cheat.cpp, Task/TaskComplexWander.cpp and
//   Task/TaskSimpleSitIdle.cpp carry local stand-in
//   declarations / asm externals for GetClosestPedInRange;
//   replace with this header when integrating.
// - CPed is forward-declared only (via EntityScanner.h);
//   Ped.h cannot be included alongside the stand-in
//   CPedIntelligence it carries, so PedScanner.cpp reaches
//   CPed::IsAlive through an asm-labelled external.

class CPedScanner : public CEntityScanner {
public:
    // 0x5B6608. Dead ped (CPed::IsAlive bit 0 clear, tbz
    // TERAMATI): returns without scanning. Otherwise a
    // direct (non-virtual, qualified) tail call to
    // CEntityScanner::ScanForEntitiesInRange(PED_SCAN, ped)
    // -- quirk TERAMATI, preserved in the .cpp.
    void ScanForPedsInRange(const CPed& ped);

    // 0x5B664C. ldr x0, [x0, #0x90]; ret -- returns the
    // inherited m_pClosestEntity reinterpreted as CPed*,
    // no null/type check (quirk TERAMATI).
    CPed* GetClosestPedInRange() const;
};

VALIDATE_SIZE(CPedScanner, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPedScanner, m_timer, 0x8);
VALIDATE_OFFSET(CPedScanner, m_entities, 0x10);
VALIDATE_OFFSET(CPedScanner, m_pClosestEntity, 0x90);
#pragma GCC diagnostic pop
