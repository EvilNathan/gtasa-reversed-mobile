#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander, CTaskTimer
                               // (via TaskComplexFollowNodeRoute.h)

// CTaskComplexWanderMedic — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1277, size 0x38). All 4 ledger
// symbols reimplemented in TaskComplexWanderMedic.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Wander type 2 (WANDER_TYPE_MEDIC); task type stays 912 from
// CTaskComplexWander. Direct subclass of CTaskComplexWander
// with no own members (size stays 0x38, TERAMATI DWARF +
// Clone allocation) and no own statics (TERAMATI nm). The
// ctor (int32, uint8, bool) is inlined at every call site in
// the locked build (no ledger symbol, DWARF C2Eihb inlined),
// so it is inline here too. ScanForStuff is empty (a bare
// ret, TERAMATI) — medics never scan while wandering.
// Quirks kept: Clone does not copy the nodes or the target
// radius (reset to ms_fTargetRadius, read from the static,
// not a literal); the ctor leaves node indices and the high
// flag nibble as whatever the allocation contained (via the
// Wander base ctor).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexWander.cpp and TaskComplexMedicTreatInjuredPed
//   .cpp construct this class inline with a weak extern
//   reference to its vtable; replace those with this header
//   at dedupe.
// - The original has no out-of-line D1/D2 (only the weak D0
//   at 0x625030; the vtable D1 slot points at the empty
//   CTaskComplexWander D2, TERAMATI vtable relocations); the
//   defaulted destructor here also emits weak D1/D2, as with
//   TaskComplexWanderCriminal/Standard/Prostitute.

class CPed;

class CTaskComplexWanderMedic : public CTaskComplexWander {
public:
    // Inlined everywhere in the original (TaskGoTo.h:1281):
    // wander base with radius ms_fTargetRadius, nothing else.
    // Sensibly is passed through, not hardcoded (TERAMATI:
    // Clone's inlined ctor feeds it the m_bWanderSensibly
    // bit).
    CTaskComplexWanderMedic(int32 moveState, uint8 dir,
                            bool sensibly)
        : CTaskComplexWander(moveState, dir, sensibly,
                             ms_fTargetRadius) {}
    ~CTaskComplexWanderMedic() override; // D0 0x625030

    CTask* Clone() const override;        // 0x625054
    int32 GetWanderType() const override; // 0x6250B8, 2
    void ScanForStuff(CPed* ped) override; // 0x6250C0, empty
};
VALIDATE_SIZE(CTaskComplexWanderMedic, 0x38);
