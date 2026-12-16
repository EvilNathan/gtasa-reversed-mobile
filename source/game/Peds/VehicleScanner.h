#pragma once

#include "EntityScanner.h" // CEntityScanner (canonical base)

// CVehicleScanner -- original decl Peds/PedIntelligence.h:125
// (DWARF, size 0x98), bodies in Peds/PedIntelligence.cpp. Both
// ledger rows are reimplemented in VehicleScanner.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Public CEntityScanner subclass with no members of its own
// (DWARF: single public inheritance at +0x00, byte size 0x98);
// it lives inside CPedIntelligence at +0x180. The vtable
// (_ZTV15CVehicleScanner @ 0x8330B8) has the single inherited
// ScanForEntitiesInRange slot -- this class overrides nothing
// (TERAMATI from the vtable relocations), and the destructor
// stays non-virtual through the base (quirk, see
// EntityScanner.h).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PedIntelligence.h carries this scanner as an opaque 0x98
//   byte block and PedIntelligence.cpp inlines its ctor field
//   writes (memset +0x8..+0x97, timer period 16, vptr) and
//   reaches ScanForVehiclesInRange / the vtable through asm
//   externals; replace with this header when integrating.
// - Task/TaskComplexWander.cpp, TaskComplexGoToPointAnyMeans
//   .cpp, TaskComplexFleeAnyMeans.cpp and
//   TaskComplexEnterAnyCarAsDriver.cpp reach
//   GetClosestVehicleInRange through asm externals on a raw
//   scanner pointer; replace with this header.
// - The DWARF inline-only ctor (decl line 134) and dtor (139)
//   emitted no ledger symbol and are not declared here; the
//   implicit ones reproduce the inlined field writes seen in
//   CPedIntelligence's ctor (INFERENSI). Their exact bodies
//   are BELUM TERBUKTI from this batch.
// - ms_fRadius (decl line 132, static const float) has no
//   symbol anywhere in the locked build (TERAMATI, nm), so it
//   is declared but deliberately not defined here; its value
//   is BELUM TERBUKTI. Defining it would invent a symbol the
//   original does not export.

class CVehicle;

class CVehicleScanner : public CEntityScanner {
public:
    static const float ms_fRadius; // decl only, see above

    // 0x5B6564. Dead ped: returns at once, stale results kept
    // (quirk TERAMATI). Ped in a vehicle (m_pMyVehicle set and
    // ped flags byte +0x585 bit0): no sector scan unless
    // CharCreatedBy (+0x548) == 2 (mission char, INFERENSI
    // name), and m_pClosestEntity is then forcibly replaced
    // with the ped's own vehicle (old reference cleaned up,
    // new one registered) -- even right after a scan just
    // computed a closest vehicle (quirk TERAMATI). Otherwise
    // tail-calls ScanForEntitiesInRange(VEHICLE_SCAN, ped)
    // non-virtually (TERAMATI: direct branch, no vtable).
    void ScanForVehiclesInRange(const CPed& ped);

    // 0x5B6600. Plain m_pClosestEntity load, reinterpreted as
    // CVehicle* with no type check (TERAMATI).
    CVehicle* GetClosestVehicleInRange() const;
};

VALIDATE_SIZE(CVehicleScanner, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CVehicleScanner, m_timer, 0x8);
VALIDATE_OFFSET(CVehicleScanner, m_entities, 0x10);
VALIDATE_OFFSET(CVehicleScanner, m_pClosestEntity, 0x90);
#pragma GCC diagnostic pop
