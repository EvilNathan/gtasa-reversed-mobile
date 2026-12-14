#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexLeaveCarAndWander — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1113, size 0x30). All 13 ledger
// symbols reimplemented in TaskComplexLeaveCarAndWander.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 707. Subtask types created/seen here: 200 none
// (CTaskSimpleNone, inline), 704 leave car (inline); any
// other type yields nullptr. CreateFirstSubTask picks 704
// when the ped flag bit at +0x584 (bit 8, in-vehicle
// INFERENSI) is set, else 200. CreateNextSubTask always
// returns nullptr: for subtask 704 or 200 it installs a
// wander task in slot 4 of the ped's task manager, unless
// slot 4 already holds a type-912 (wander) task. No
// MakeAbortable override in the original (DWARF): the
// CTaskComplex one is inherited.
//
// Quirks kept (TERAMATI): Clone copies the sensible byte
// raw, so a poked value > 1 survives (the ctor masks it);
// the inline 704 subtask likewise gets the raw sensible
// byte, force-get-out clear, and m_fDieAnimBlendDelta 4.0
// (the CTaskComplexLeaveCar ctor default is 0); CreateTask
// loads the two ints in the opposite order to Serialize,
// so door/delay swap on a round trip; CreateNextSubTask
// dereferences m_pSubTask with no null check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be included
//   in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The 704 subtask uses the reversed
//   CTaskComplexLeaveCar header; CTaskSimpleNone has none,
//   so it is built inline with a weak vtable reference.
// - Vehicles/Train.h carries a stand-in declaration of this
//   class and Events/EventHandler.cpp reaches the ctor
//   through an asm label; tests/collision_stubs.cpp carries
//   a weak inert stub of the ctor. Point them at this
//   header / drop the stub at dedupe.

class CPed;
class CVehicle;

class CTaskComplexLeaveCarAndWander : public CTaskComplex {
public:
    // The bool is masked to one bit; the pad bytes at
    // 0x29..0x2F stay uninitialised (quirk, TERAMATI). The
    // vehicle reference is registered only when non-null.
    CTaskComplexLeaveCarAndWander(CVehicle* vehicle,
                                  int32 targetDoor,
                                  int32 delayTime,
                                  bool sensibleLeaveCar);
    // 0x603E68 (C1/C2)
    ~CTaskComplexLeaveCarAndWander() override;
    // 0x603EE4 / D0 0x603F24

    // Copies vehicle/door/delay and the sensible byte raw
    // (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x60B3EC
    int32 GetTaskType() const override; // 0x60B464, returns 707
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x603F6C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6040C4
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x6040E0
    void Serialize() override;                 // 0x60B46C

    // Load order in the original is vehicle ref, delay, door,
    // sensible — door/delay are swapped relative to
    // Serialize (quirk, TERAMATI).
    static CTask* CreateTask(); // 0x5873A0

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle;  // 0x18
    int32 m_iTargetDoor;         // 0x20
    int32 m_iDelayTime;          // 0x24
    bool m_bSensibleLeaveCar;    // 0x28
    uint8 m_pad29[7];            // 0x29, untouched

    // Const in the original; no ped argument (TERAMATI).
    CTask* CreateSubTask(int32 type) const; // 0x603FEC
};
VALIDATE_SIZE(CTaskComplexLeaveCarAndWander, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander, m_pTargetVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander, m_iTargetDoor,
                0x20);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander, m_iDelayTime,
                0x24);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander,
                m_bSensibleLeaveCar, 0x28);
#pragma GCC diagnostic pop
