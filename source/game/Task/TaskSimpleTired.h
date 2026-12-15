#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer; CTask/
                                        // CTaskSimple via
                                        // TaskAttack.h

// CTaskSimpleTired — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:840, size 0x28). All 11 ledger symbols
// reimplemented in TaskSimpleTired.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 219. Quirks kept (TERAMATI): the ctor leaves the
// CTaskTimer padding at 0x1E..0x1F untouched; MakeAbortable
// ignores priority and event, always returns true, does not
// clear m_pAnim and sets no finish callback — it only writes
// blend delta -4.0f when the clump's current association for
// anim 10 is exactly m_pAnim; ProcessPed with no anim starts
// it and still runs the timer check in the same call, so a
// duration <= 0 expires immediately.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskTimer comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskSimpleCarDrive.h must not be
//   included in the same TU); CTask/CTaskSimple from
//   TaskAttack.h. Task.h is not included in this TU (its CTask
//   redefinition conflicts with TaskAttack.h).
// - DWARF declares a static CreateTask (TaskBasic.h:866) but
//   the locked build has no such symbol (BELUM TERBUKTI where
//   it was inlined; presumably the CTask::CreateTask factory),
//   so it is neither declared nor defined here — defining it
//   would add a symbol the ledger does not have.
// - CPed/CEvent/CAnimBlendAssociation are forward-declared
//   only; the .cpp reaches their fields by raw offset (each
//   offset noted). Externals are reached via asm labels with
//   the original mangled names.

class CTaskSimpleTired : public CTaskSimple {
public:
    int32 m_iDuration;              // 0x10
    CTaskTimer m_timer;             // 0x14
    CAnimBlendAssociation* m_pAnim; // 0x20

    explicit CTaskSimpleTired(int32 duration);
    // 0x5F1504 (C1/C2)
    ~CTaskSimpleTired() override; // 0x5F1548 / D0 0x5F154C

    CTask* Clone() const override;      // 0x5FB10C
    int32 GetTaskType() const override; // 0x5FB160, returns 219
    // Always true (TERAMATI); see header quirk note.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F1730
    bool ProcessPed(CPed* ped) override;              // 0x5F1570
    void Serialize() override;                        // 0x5FB168

    // SetMoveState(1) (PEDMOVE_STILL, name INFERENSI from
    // Peds/Ped.h), ped vtable slot 24 (SetMoveAnim, name
    // INFERENSI from Peds/Ped.h), timer restarts from now with
    // m_iDuration, then blends anim 10 (ANIM_STD_IDLE_TIRED,
    // name INFERENSI from Animation/AnimManager.h) at delta
    // 4.0f: group 76 (ANIM_PLAYER_FAT_TIRED_PED) only when
    // ped is FindPlayerPed(-1) and the default player motion
    // group is 55 (ANIM_PLAYER_FAT_PED), group 0 otherwise
    // (names INFERENSI, values TERAMATI).
    void StartAnim(CPed* ped); // 0x5F1694
};
VALIDATE_SIZE(CTaskSimpleTired, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleTired, m_iDuration, 0x10);
VALIDATE_OFFSET(CTaskSimpleTired, m_timer, 0x14);
VALIDATE_OFFSET(CTaskSimpleTired, m_pAnim, 0x20);
#pragma GCC diagnostic pop
