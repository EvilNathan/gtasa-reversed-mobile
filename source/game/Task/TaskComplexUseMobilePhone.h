#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer;
                                        // CTask via TaskAttack.h

// CTaskComplexUseMobilePhone — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:3057, size 0x30). All 14 ledger
// symbols reimplemented in TaskComplexUseMobilePhone.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1600. Subtask types (TERAMATI): 1602 "PhoneIn"
// (anim 145) first, then 1601 "PhoneChat" (anim 147), then
// 1603 "PhoneOut" (anim 146), all CTaskSimpleRunAnim group 0,
// blend 4.0, flag false; 202 pause (inline CTaskSimplePause,
// 1000 ms) while aborting. Phone weapon model 330; the stored
// weapon int at ped+0x8D0 is set to 55 while the phone is out
// (names of 330/55 BELUM TERBUKTI). CreateTask is declared in
// DWARF (TaskBasic.h:3087) but has no symbol in the locked
// build and no ledger row, so it is not declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask from TaskAttack.h.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline CTaskSimplePause and the stack
//   CTaskSimpleStandStill get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.

class CPed;
class CEvent;

class CTaskComplexUseMobilePhone : public CTaskComplex {
public:
    // m_timer and both bools zeroed; padding 0x2A..0x2F
    // untouched (TERAMATI).
    CTaskComplexUseMobilePhone(int32 duration);
    // 0x5F83E8 (C1/C2)
    ~CTaskComplexUseMobilePhone() override; // 0x5F842C / D0 0x5F8430

    CTask* Clone() const override;      // 0x5FCE2C
    int32 GetTaskType() const override; // 0x5FCE80, returns 1600
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F849C
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F8650
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F87E0
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F88F0
    void Serialize() override;                     // 0x5FCE88

    // Sets m_bQuit and tail-dispatches virtually to
    // MakeAbortable(ped, 0, nullptr); a second call is a no-op
    // (TERAMATI). Non-virtual in the original (DWARF).
    void Stop(CPed* ped); // 0x5F8628
    // Does not read `this` (TERAMATI).
    void RemovePhoneModel(CPed* ped); // 0x5F8454

public: // protected in the original (DWARF)
    int32 m_iDuration;  // 0x18
    CTaskTimer m_timer; // 0x1C
    bool m_bIsAborting; // 0x28
    bool m_bQuit;       // 0x29
    uint8 m_pad2A[6];   // 0x2A
};
VALIDATE_SIZE(CTaskComplexUseMobilePhone, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseMobilePhone, m_iDuration, 0x18);
VALIDATE_OFFSET(CTaskComplexUseMobilePhone, m_timer, 0x1C);
VALIDATE_OFFSET(CTaskComplexUseMobilePhone, m_bIsAborting, 0x28);
VALIDATE_OFFSET(CTaskComplexUseMobilePhone, m_bQuit, 0x29);
#pragma GCC diagnostic pop
