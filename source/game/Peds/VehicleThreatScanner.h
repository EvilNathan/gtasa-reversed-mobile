#pragma once

#include "../../core/Types.h"

// CVehicleThreatScanner -- original decl
// Peds/PedIntelligence.h:719 (DWARF, byte_size 0x01), body in
// Peds/PedIntelligence.cpp. The single ledger row is
// reimplemented in VehicleThreatScanner.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// The class is empty (DWARF: no data members, no statics, no
// vtable or typeinfo symbol in nm -- only the scan below
// exists). No instance appears in the reversed CEventScanner
// (0x130) or CPedIntelligence (0x440) layouts, no direct `bl`
// caller and no relocation references the scan in the locked
// build (TERAMATI); where an instance was meant to live, and
// whether anything ever called it, is BELUM TERBUKTI.
//
// CVehicleThreats is forward-declared only: it has no
// canonical header in this repo yet and the scan never reads
// it. Its DWARF layout (decl PedIntelligence.h:659, size
// 0x10, int m_threats[4] at +0x00, TERAMATI) belongs to its
// own reversal; do not define it here or the two will clash
// when integrating. CPed / CEntity / CEventGroup are likewise
// forward-declared, as in the other scanner headers.
//
// The DWARF inline-only ctor (decl line 723) and dtor (724)
// emitted no ledger symbol and are not declared here (as in
// PedPotentialCollisionScanner.h); their exact bodies are
// BELUM TERBUKTI, INFERENSI empty for an empty class.

class CPed;
class CVehicleThreats;
class CEntity;
class CEventGroup;

class CVehicleThreatScanner {
public:
    // 0x5B91A8, const, 4 bytes: a bare `ret` (TERAMATI).
    // Quirk TERAMATI: every argument is ignored -- `this`,
    // ped, threats, the entity array, the count and the event
    // group are never read or written, so null/dangling
    // arguments are harmless and no vehicle-threat event is
    // ever queued by this build, whatever the threats say.
    // (The DWARF formal for the count is `const int`; the
    // mangling is the same `i`.)
    void ScanForVehicleThreatEvents(const CPed& ped,
                                    const CVehicleThreats& threats,
                                    CEntity** entities, int count,
                                    CEventGroup* eventGroup) const;
};

// Empty class: size is the only layout fact to pin; there is
// no member for VALIDATE_OFFSET.
VALIDATE_SIZE(CVehicleThreatScanner, 0x1);
