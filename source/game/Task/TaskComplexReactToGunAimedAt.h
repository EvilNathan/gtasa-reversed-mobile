#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexReactToGunAimedAt — original in
// Task/TaskThreatResponse.cpp (DWARF decl
// Task/TaskThreatResponse.h:66, size 0x30). All 12 ledger
// symbols reimplemented in TaskComplexReactToGunAimedAt.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 601. Subtask flow (CreateNextSubTask on the
// finished subtask's type, CreateSubTask builds them):
// 202 pause -> 902 achieve heading (or 704 leave car when
// ped+0x708 is set and ped byte +0x585 bit0 is clear);
// 704 -> 902; 902 -> 412 cower when the byte at
// [ped+0x728]+0x30 has bit7 set, else Say(114) then 413
// hands up; 412 -> Say(115) then 911 smart flee; 413 -> 912
// wander standard (starts m_timer, 10000 ms); 911/912 ->
// 1302, which CreateSubTask maps to nullptr; anything else
// -> nullptr. CreateFirstSubTask is the 202 pause inline
// (duration 0, or 1000 + rand-scaled 1000 when ped+0x708 is
// set and +0x585 bit0 is set). ControlSubTask: no aggressor
// -> nullptr; a 912 subtask whose timer has expired (timer
// active, unsigned start+duration <= now; a stopped timer
// is restarted first, quirk) is made abortable with
// priority 1 and dropped (nullptr) when that succeeds;
// otherwise the subtask is returned as-is. Serialize writes
// the task type, then the aggressor pool ref (or -1), and
// calls ClassSerializeError(601, type) when a re-read
// GetTaskType() != 601 (quirk: GetTaskType is called up to
// three times, all virtual).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU); CTask/CPed/CEntity forward declarations come from
//   TaskAttack.h via it.
// - CreateTask() is declared in DWARF (TaskThreatResponse.h:90)
//   but has no symbol in the locked build (inlined/dead,
//   TERAMATI); declared only, no body.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. Inline-built subtasks (202 pause, 412 cower, 413
//   hands up, 912 wander standard) get their vtable pointers
//   from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.

class CTaskComplexReactToGunAimedAt : public CTaskComplex {
public:
    // Registers a reference on the aggressor when non-null;
    // m_timer starts zeroed (inactive, not stopped).
    explicit CTaskComplexReactToGunAimedAt(CPed* aggressorPed);
    // 0x6658D4 (C1/C2)
    ~CTaskComplexReactToGunAimedAt() override; // 0x66592C/D0 0x66596C

    CTask* Clone() const override;      // 0x666CEC
    int32 GetTaskType() const override; // 0x666D4C, returns 601
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6659B4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x665E10
    CTask* ControlSubTask(CPed* ped) override;     // 0x665E9C
    void Serialize() override;                     // 0x666D54

    // DWARF-declared, no symbol in the locked build.
    static CTask* CreateTask();

public: // protected in the original (DWARF order)
    CPed* m_pAggressorPed; // 0x18
    CTaskTimer m_timer;    // 0x20
    uint8 m_pad2C[4];      // 0x2C

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x665ADC
};
VALIDATE_SIZE(CTaskComplexReactToGunAimedAt, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexReactToGunAimedAt, m_pAggressorPed,
                0x18);
VALIDATE_OFFSET(CTaskComplexReactToGunAimedAt, m_timer, 0x20);
#pragma GCC diagnostic pop
