#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexLeaveAnyCar — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1011, size 0x20). All 8 ledger
// symbols reimplemented in TaskComplexLeaveAnyCar.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 714. The ctor (const int, const bool,
// const bool; DWARF TaskCar.h:1015) and the dtor (:1025)
// have no out-of-line ledger symbol: the ctor is inlined at
// every call site in the binary and only the weak deleting
// destructor D0 (0x609AB8) is emitted, with vtable slot 0
// pointing straight at CTaskComplexD2 (TERAMATI), so both
// are defined inline/defaulted here. Clone, GetTaskType,
// Serialize and CreateTask are weak in the original
// (header-defined there, INFERENSI); CreateNextSubTask,
// CreateFirstSubTask and ControlSubTask are strong.
// CreateNextSubTask always returns nullptr (finished) and
// ControlSubTask returns m_pSubTask unchanged; both ignore
// the ped (quirks, TERAMATI). CreateFirstSubTask returns an
// inline-constructed CTaskComplexLeaveCar (0x50, door 0,
// die-anim blend delta 4.0 instead of the LeaveCar ctor
// default 0) when the ped has a vehicle (ped+0x708) and
// its in-vehicle bit (ped+0x585 bit 0, name INFERENSI) is
// set, else an inline-constructed CTaskSimpleNone (0x10).
// There is no MakeAbortable override (not in the
// ledger/DWARF), so the CTaskComplex slot is inherited
// (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed is forward-declared only; the .cpp reaches ped
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. Task.cpp reaches CreateTask through an asm
//   label and tests/collision_stubs.cpp carries weak inert
//   stubs of CreateTask and the vtable; point them at this
//   header / drop the stubs at dedupe. The inline-
//   constructed LeaveCar/SimpleNone subtasks get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;

class CTaskComplexLeaveAnyCar : public CTaskComplex {
public:
    CTaskComplexLeaveAnyCar(const int32 delayTime,
                            const bool sensibleLeaveCar,
                            const bool forcePedOut)
        : m_iDelayTime(delayTime),
          m_bSensibleLeaveCar(sensibleLeaveCar),
          m_bForcePedOut(forcePedOut) {}
    ~CTaskComplexLeaveAnyCar() override = default;
    // D0 0x609AB8 (weak; no D1/D2 symbol, TERAMATI)

    // Inline ctor with the stored fields; the two bool
    // bytes are copied as a halfword, so values > 1 survive
    // (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x609ADC
    int32 GetTaskType() const override; // 0x609B34, returns 714
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x603D8C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x603D94
    CTask* ControlSubTask(CPed* ped) override;     // 0x603E60
    void Serialize() override;                     // 0x609B3C

    // Load order is delay, sensible, force — the same as
    // Serialize (TERAMATI); the loaded bool bytes are
    // stored raw, so values > 1 survive (quirk, TERAMATI).
    static CTask* CreateTask(); // 0x587880

public: // protected in the original (DWARF decl order)
    int32 m_iDelayTime;       // 0x18
    bool m_bSensibleLeaveCar; // 0x1C
    bool m_bForcePedOut;      // 0x1D
};
VALIDATE_SIZE(CTaskComplexLeaveAnyCar, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_pSubTask, 0x10);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_iDelayTime, 0x18);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_bSensibleLeaveCar,
                0x1C);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_bForcePedOut, 0x1D);
#pragma GCC diagnostic pop
