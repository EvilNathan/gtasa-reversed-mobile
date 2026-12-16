#pragma once

#include "../../core/Types.h"

// CEntityScanner -- original decl Peds/PedIntelligence.h:81
// (DWARF, size 0x98), bodies in Peds/PedIntelligence.cpp. All 6
// ledger rows (4 unique bodies; C1/C2 ctor and D1/D2 dtor share
// bodies) are reimplemented in EntityScanner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Base of CPedScanner / CVehicleScanner (both 0x98, inside
// CPedIntelligence at +0x218 / +0x180; their ScanForPedsInRange
// / ScanForVehiclesInRange tail-call ScanForEntitiesInRange
// with PED_SCAN / VEHICLE_SCAN, TERAMATI). The scan walks the
// CWorld repeat sectors overlapped by the ped's sense range
// (max of hearing/seeing), dedupes by scan code, and keeps the
// 16 nearest entities sorted by squared distance, registering
// a reference on each kept slot and on m_pClosestEntity.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTickCounter below is layout-only (DWARF Task/TaskTimer.h:
//   112, size 0x8); no canonical header defines it yet. Its
//   inline-only methods (ctor/dtor/SetPeriod/Tick/GetPeriod/
//   SetCount, DWARF) emitted no ledger symbol and are not
//   declared; Tick's exact return semantics are BELUM TERBUKTI
//   (only its inlined form in ScanForEntitiesInRange is
//   TERAMATI). Delete this stand-in when TaskTimer is reversed.
// - CPed/CEntity are forward-declared only; Ped.h cannot be
//   included (stand-in CPedIntelligence), so the .cpp includes
//   Core/World.h (canonical CWorld/CRepeatSector/CEntity) and
//   reaches ped/intelligence fields by raw offset (each offset
//   noted there). Core/Physical.h carries duplicate
//   CWorld/CRepeatSector definitions; do not include it in the
//   same TU.
// - PedIntelligence.h carries the derived scanners as opaque
//   0x98 byte blocks and PedIntelligence.cpp inlines this
//   class's dtor body (clearScannerRefs) and reaches
//   ScanForEntitiesInRange / the vtable through asm externals;
//   replace with this header when integrating.
// - The DWARF inline-only GetEntitiesInRange (decl line 104),
//   GetTimer (106) and GetClosestEntity (111) emitted no
//   ledger symbol and are not declared here; their exact
//   bodies are BELUM TERBUKTI from this batch (INFERENSI:
//   return m_entities / &m_timer / m_pClosestEntity).
// - DWARF marks m_timer/m_entities/m_pClosestEntity,
//   ScanForEntitiesInRange, GetClosestEntity and Clear
//   protected; everything is public here for the host tests.
//   Access does not affect ABI/mangling. The destructor is
//   non-virtual in the original (vtable 0x832888 has the
//   single ScanForEntitiesInRange slot, TERAMATI) -- quirk
//   preserved.

class CPed;
class CEntity;

// Layout-only stand-in, see above.
class CTickCounter {
public:
    int32 m_iCount;  // 0x00
    int32 m_iPeriod; // 0x04
};
VALIDATE_SIZE(CTickCounter, 0x8);
VALIDATE_OFFSET(CTickCounter, m_iCount, 0x0);
VALIDATE_OFFSET(CTickCounter, m_iPeriod, 0x4);

class CEntityScanner {
public:
    // DWARF decl lines 87-99 (unnamed enums, public).
    enum {
        VEHICLE_SCAN = 0,
        PED_SCAN = 1,
        OBJECT_SCAN = 2,
    };
    enum { MAX_NUM_ENTITIES = 16 };

    // 0x75D744, .rodata (const int, DWARF decl line 99).
    static const int32 ms_iScanPeriod; // 16

    CTickCounter m_timer;               // 0x08
    CEntity* m_entities[MAX_NUM_ENTITIES]; // 0x10
    CEntity* m_pClosestEntity;          // 0x90

    CEntityScanner();  // 0x5B5D2C C1/C2
    ~CEntityScanner(); // 0x5BC800 D1/D2, non-virtual (quirk)

    // 0x5B5D70. CleanUpOldReference + null on every entity
    // slot and m_pClosestEntity; m_timer is untouched.
    void Clear();

    // 0x5B5DD4, the only vtable slot. Timer-gated (see .cpp):
    // a scan runs only when the old m_timer.m_iCount is 0, and
    // the count then never returns to 0 on its own (quirk
    // TERAMATI; who resets it externally is BELUM TERBUKTI).
    virtual void ScanForEntitiesInRange(const int32 scanType,
                                        const CPed& ped);
};

VALIDATE_SIZE(CEntityScanner, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntityScanner, m_timer, 0x8);
VALIDATE_OFFSET(CEntityScanner, m_entities, 0x10);
VALIDATE_OFFSET(CEntityScanner, m_pClosestEntity, 0x90);
#pragma GCC diagnostic pop
