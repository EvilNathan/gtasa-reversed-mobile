#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexPassObject — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:678, size 0x48). All 12
// ledger symbols reimplemented in
// TaskComplexPassObject.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1211. Two peds pass a held entity: m_pPed is
// the other ped, m_isPasser says whether this ped gives
// (non-zero) or receives (zero). CreateFirstSubTask fails
// (nullptr, after aborting the IK arm point) when there
// is no other ped, when either ped is the player, or
// when the peds are more than 1.5 units apart
// (distSq > 2.25); otherwise it records the held entity
// of the passer, starts a 1000 ms timer, sets
// m_targetPos and faces the other ped (subtask alloc
// 0x38, CTaskComplexTurnToFaceEntityOrCoord). Once the
// timer runs out, the receiver's ControlSubTask drops
// the entity from the other ped's hold task (type 307)
// and takes it as a secondary hold task (slot 4); the
// passer just finishes. CreateNextSubTask after a
// type-920 subtask points the arm at m_targetPos and
// stands still (999999 ms); anything else aborts the IK
// point and finishes. MakeAbortable ignores priority
// and event, aborts the IK point and always returns
// true. No Serialize override (inherited, TERAMATI from
// the DWARF class DIE).
//
// Quirks kept (TERAMATI): the ctor leaves m_targetPos
// and m_pEntity untouched; the dtor never cleans up
// m_pEntity's reference; m_pEntity is assigned and
// registered before the distance check, so a failed
// CreateFirstSubTask still keeps it (and a repeated
// call overwrites it without cleaning the old one);
// m_targetPos is the other ped's position plus half the
// other-minus-this difference, i.e. beyond the other
// ped, not the midpoint; starting the timer does not
// clear m_bIsStopped; the out-of-time test is unsigned
// and the distance test takes the close branch for NaN
// (b.le); subtask/ped/task-manager pointers are
// dereferenced unchecked where noted in the .cpp.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical copy in
//   TaskManager.h must not be included in the same TU).
// - CPed/CEntity are forward-declared only (via
//   TaskAttack.h); the .cpp reaches ped fields by raw
//   offset and other externals via asm labels with the
//   original mangled names.

class CTaskComplexPassObject : public CTaskComplex {
public:
    // Registers m_pPed as a reference when non-null;
    // m_targetPos/m_pEntity are left untouched (quirk).
    CTaskComplexPassObject(CPed* ped, uint8 isPasser);
    // 0x62F1F0 (C1/C2)
    ~CTaskComplexPassObject() override;
    // 0x62F25C (D1/D2) / D0 0x62F29C

    CTask* Clone() const override;      // 0x631350
    int32 GetTaskType() const override; // 0x6313C0, 1211
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62F2E4
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62F390
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62F468
    CTask* ControlSubTask(CPed* ped) override;     // 0x62F5E4

    // Aborts arm 0's IK point for ped when pointing.
    void AbortIK(CPed* ped); // 0x62F338

public: // protected/private in the original (BELUM TERBUKTI)
    CPed* m_pPed;     // 0x18
    uint8 m_isPasser; // 0x20, bool8
    // Anonymous union: the repo CVector zero-initialises,
    // the original leaves m_targetPos untouched in the
    // ctor (quirk above), so it may not be defaulted.
    union { CVector m_targetPos; }; // 0x24
    CTaskTimer m_timer;             // 0x30
    CEntity* m_pEntity;             // 0x40
};
VALIDATE_SIZE(CTaskComplexPassObject, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPassObject, m_pPed, 0x18);
VALIDATE_OFFSET(CTaskComplexPassObject, m_isPasser, 0x20);
VALIDATE_OFFSET(CTaskComplexPassObject, m_targetPos, 0x24);
VALIDATE_OFFSET(CTaskComplexPassObject, m_timer, 0x30);
VALIDATE_OFFSET(CTaskComplexPassObject, m_pEntity, 0x40);
#pragma GCC diagnostic pop
