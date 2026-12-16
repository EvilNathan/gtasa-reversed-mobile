#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask / CTaskSimple

// CTaskSimpleWaitForBus — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1981, size 0x18). All 10
// ledger rows (C1/C2, D1/D2, D0, ProcessPed, Clone,
// GetTaskType, MakeAbortable, Serialize) reimplemented in
// TaskSimpleWaitForBus.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 238 (0xEE). ProcessPed scans the ped's vehicle
// scanner (15 sensed vehicles) for the first bus that is
// slow enough and has room: bIsBus set, squared move speed
// below ms_fBoardBusThresholdSpeed^2 (0.005^2, folded to
// the 2.5e-05 rodata constant at 0x75EF9C in the original),
// and m_nMaxPassengers - 1 > m_nNumPassengers. On a match
// it stores the bus in m_pBus and returns true (task
// finished; CTaskComplexWaitForBus then boards it); with
// no match it returns false and keeps waiting.
//
// Quirks kept (TERAMATI): the capacity test is
// maxPassengers-1 > numPassengers, so a bus with exactly
// one free seat is rejected (and maxPassengers==0 wraps
// the subtraction to -1 in int arithmetic, also rejected);
// a failed scan leaves any stale m_pBus untouched; Clone
// resets m_pBus to nullptr via the ctor instead of copying
// it; Serialize saves only the task type, never m_pBus;
// MakeAbortable always returns true, ignoring all args;
// ped and its intelligence pointer are dereferenced
// without null checks in ProcessPed. A NaN speed passes
// the threshold test (fcmp/b.ge is false for NaN).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (the
//   identical copies elsewhere must not be included in the
//   same TU).
// - Task.cpp constructs this class through an asm-label
//   extern ctor; that resolves to the definition here.
// - TaskComplexWaitForBus.cpp builds this class inline
//   with a weak extern vtable; that still resolves, now to
//   the vtable defined here.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset.

class CPed;
class CVehicle;

class CTaskSimpleWaitForBus : public CTaskSimple {
public:
    // DWARF TaskBasic.h:1988, public const float, 0x75F0D0,
    // value 0.005f (TERAMATI from .rodata).
    static const float ms_fBoardBusThresholdSpeed;

    CTaskSimpleWaitForBus();            // 0x5F4BA8 (C1/C2)
    ~CTaskSimpleWaitForBus() override;  // 0x5F4BDC / D0
                                        // 0x5F4BE0

    CTask* Clone() const override;      // 0x5FC1C4
    int32 GetTaskType() const override; // 0x5FC204, 238
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x5FC20C
    void Serialize() override;          // 0x5FC214
    bool ProcessPed(CPed* ped) override; // 0x5F4C04

public: // private in the original (INFERENSI: the DWARF
        // member carries no accessibility attribute);
        // public here for the host tests.
    CVehicle* m_pBus; // 0x10
};
VALIDATE_SIZE(CTaskSimpleWaitForBus, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitForBus, m_pBus, 0x10);
#pragma GCC diagnostic pop
