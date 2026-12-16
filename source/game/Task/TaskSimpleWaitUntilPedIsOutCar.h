#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask/CTaskSimple/CPed/CEvent fwd,
                        // CVector

// CTaskSimpleWaitUntilPedIsOutCar — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1655, size 0x28, public base
// CTaskSimple). All 9 ledger rows (C1/C2, D1/D2, D0,
// ProcessPed, Clone, GetTaskType, MakeAbortable)
// reimplemented in TaskSimpleWaitUntilPedIsOutCar.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 829 (0x33D). The ctor stores the target ped,
// sets m_bFirstTime and copies m_vDir, registering a
// reference to the target. ProcessPed finishes (true) at
// once with no target ped; on the first call with a target
// it clears m_bFirstTime, runs a temporary
// CTaskSimpleStandStill(0, false, false, 8.0f) on the ped
// (result discarded, quirk) and writes the ped's desired
// heading (+0x6C8, name INFERENSI from siblings) from
// m_vDir.x/y; every call then returns whether the target
// is out of a vehicle (flag byte +0x585 bit 0 clear,
// bInVehicle INFERENSI from siblings). MakeAbortable
// always returns true. No Serialize override (DWARF).
//
// Quirks kept (TERAMATI): the temporary StandStill
// ProcessPed result is discarded, so it cannot finish
// this task; m_bFirstTime is cleared before those calls;
// Clone re-runs the ctor with the same target/m_vDir, so
// m_bFirstTime is reset to true and a second reference is
// registered; the ped argument is only dereferenced on
// the first call (a null ped is then written through
// +0x6C8), while the target ped is dereferenced on every
// call whenever it is set.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the
//   identical copies elsewhere must not be included in
//   the same TU.
// - TaskComplexEnterCar.cpp and TaskComplexArrestPed.cpp
//   construct this class through asm-label extern ctors
//   (allocating 0x28); those resolve to the definition
//   here. tests/collision_stubs.cpp carries a weak inert
//   stub for the ctor that this definition overrides.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset and the CEntity/CGeneral helpers
//   by asm label.

class CTaskSimpleWaitUntilPedIsOutCar : public CTaskSimple {
public:
    CTaskSimpleWaitUntilPedIsOutCar(
        CPed* targetPed, const CVector& vDir); // 0x615F7C
    ~CTaskSimpleWaitUntilPedIsOutCar() override;
                          // 0x615FF4 / D0 0x616034

    CTask* Clone() const override;      // 0x61739C
    int32 GetTaskType() const override; // 0x617414, 829
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x61741C
    bool ProcessPed(CPed* ped) override; // 0x61607C

public: // protected in the original (DWARF access not
        // shown for members); public here for the host
        // tests, matching sibling headers.
    CPed* m_pTargetPed; // 0x10
    bool m_bFirstTime;  // 0x18
    // 0x19..0x1B padding (untouched by the ctor, TERAMATI)
    CVector m_vDir;     // 0x1C
};
VALIDATE_SIZE(CTaskSimpleWaitUntilPedIsOutCar, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar,
                m_pTargetPed, 0x10);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar,
                m_bFirstTime, 0x18);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar, m_vDir,
                0x1C);
#pragma GCC diagnostic pop
