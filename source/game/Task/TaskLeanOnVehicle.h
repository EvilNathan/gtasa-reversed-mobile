#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer; CTask/CTaskSimple via TaskAttack.h

// CTaskLeanOnVehicle — original in Task/TaskGangs.cpp (DWARF
// decl Task/TaskGangs.h:619, size 0x40; kept in its own file
// here per harness brief). All 10 ledger symbols (ctor C1/C2,
// dtor D0/D1/D2, Clone, MakeAbortable, ProcessPed,
// FinishAnimCB, GetTaskType) reimplemented in
// TaskLeanOnVehicle.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1217 (0x4C1). Simple task: the ped leans on a
// vehicle playing the ANIM_GANG_PED (52) carlean anims
// 303 (in) / 304 (loop) / 305 (out) — ids TERAMATI,
// names INFERENSI from Animation/AnimManager.h. With
// m_doInstantly the in-anim is skipped and the loop starts
// directly; m_duration >= 0 arms m_taskTimer for the loop,
// expiry (or an abort request) blends to the out-anim.
// ProcessPed pins ped+0x180 (m_pNOCollisionVehicle,
// INFERENSI from Peds/Ped.h) to m_pEntity every call and
// clears it when finished/aborted.
//
// Quirks kept (TERAMATI): ctor/Clone leave the pad bytes
// (0x1D..0x1F, timer pad, 0x3B..0x3F) uninitialised; Clone
// carries only entity/duration/doInstantly; MakeAbortable
// only honours priority 2 (anything else just sets
// m_taskAborting and returns false, event ignored);
// ProcessPed with no anim and m_prevAnimId 304/305 returns
// false forever (nothing restarts it); the timer expiry
// compare is unsigned; FinishAnimCB sets m_taskFinished for
// the out-anim even when not aborting, and for the in-anim
// only while aborting.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and CTaskTimer
//   from TaskComplexFollowNodeRoute.h; do not include
//   TaskManager.h (its own CTaskComplex copy) in the same TU.
// - CPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names.
// - TaskGoToVehicleAndLean.cpp inline-constructs this class
//   and references its vtable through a weak extern; point
//   it at this header/ctor when integrating.

class CPed;
class CEntity;
class CEvent;
class CAnimBlendAssociation;

class CTaskLeanOnVehicle : public CTaskSimple {
public:
    // Registers the entity reference only when non-null;
    // m_pAnim=nullptr, m_prevAnimId=-1, timer zeroed,
    // finished/aborting/aborted false (TERAMATI).
    CTaskLeanOnVehicle(CEntity* entity, int32 duration,
                       uint8 doInstantly); // 0x62ED8C (C1/C2)
    // Cleans up the entity reference, then puts the anim on
    // the default delete callback (both only when set,
    // TERAMATI; m_pAnim is not nulled).
    ~CTaskLeanOnVehicle() override; // 0x62EE14 / D0 0x62EE6C

    CTask* Clone() const override;       // 0x62EECC
    int32 GetTaskType() const override;  // 0x631348, 1217
    // Priority 2: blend the anim out instantly
    // (blendDelta -1000), mark aborted, clear the ped's
    // vehicle slot, return true. Otherwise set
    // m_taskAborting and return false (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62EF58
    bool ProcessPed(CPed* ped) override;              // 0x62EFC4

    // Records m_prevAnimId, marks finished on the out-anim
    // (or the in-anim while aborting), clears m_pAnim
    // (TERAMATI).
    static void FinishAnimCB(CAnimBlendAssociation* anim,
                             void* data); // 0x62F1A4

public: // protected in the original (DWARF)
    CEntity* m_pEntity;              // 0x10
    int32 m_duration;                // 0x18
    bool m_doInstantly;              // 0x1C (bool8)
    uint8 m_pad1D[3];                // 0x1D
    CAnimBlendAssociation* m_pAnim;  // 0x20
    int32 m_prevAnimId;              // 0x28 (AnimationId)
    CTaskTimer m_taskTimer;          // 0x2C
    bool m_taskFinished;             // 0x38 (bool8)
    bool m_taskAborting;             // 0x39 (bool8)
    bool m_taskAborted;              // 0x3A (bool8)
    uint8 m_pad3B[5];                // 0x3B
};
VALIDATE_SIZE(CTaskLeanOnVehicle, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_pEntity, 0x10);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_duration, 0x18);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_doInstantly, 0x1C);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_pAnim, 0x20);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_prevAnimId, 0x28);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_taskTimer, 0x2C);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_taskFinished, 0x38);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_taskAborting, 0x39);
VALIDATE_OFFSET(CTaskLeanOnVehicle, m_taskAborted, 0x3A);
#pragma GCC diagnostic pop
