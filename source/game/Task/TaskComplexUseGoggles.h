#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask

// CTaskComplexUseGoggles — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:3110, size 0x18, no members of
// its own). All 12 ledger symbols reimplemented in
// TaskComplexUseGoggles.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1604 (0x644). CreateFirstSubTask builds a
// CTaskSimpleRunAnim (alloc 0x30, group 32, anim 224, blend
// 4.0; group/anim names BELUM TERBUKTI) of type 1605
// "GogglesOn" when ped+0x660 (m_pGogglesClump, Ped.h) is null,
// else type 1606 "GogglesOff". CreateNextSubTask then applies
// the change (PutOnGoggles + weapon-audio event 145, or
// TakeOffGoggles) and always returns nullptr.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTask come from TaskComplexFollowNodeRoute.h
//   (which also defines CTaskTimer/CPointRoute); do not
//   include another header defining them in one TU.
// - CPed/CEvent are forward-declared only (via TaskAttack.h);
//   the .cpp reaches ped fields by raw offset (each noted)
//   and other externals via asm labels with the original
//   mangled names.

class CTaskComplexUseGoggles : public CTaskComplex {
public:
    CTaskComplexUseGoggles();            // 0x5F8AC4 (C1/C2)
    ~CTaskComplexUseGoggles() override;  // 0x5F8AF4 / D0 0x5F8AF8

    CTask* Clone() const override;     // 0x5FCF5C (weak in orig)
    int32 GetTaskType() const override; // 0x5FCF98, returns 1604
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F8B1C
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F8B2C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F8B8C
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F8C08
    void Serialize() override; // 0x5FCFA0 (weak in orig)
};
VALIDATE_SIZE(CTaskComplexUseGoggles, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseGoggles, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
