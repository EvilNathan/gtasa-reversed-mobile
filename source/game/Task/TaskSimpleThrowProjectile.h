#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskAttack.h"     // CTask, CTaskSimple

// CTaskSimpleThrowProjectile — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:507, size 0x38). All 12
// ledger rows (C1/C2 and D1/D2 share bodies) reimplemented in
// TaskSimpleThrowProjectile.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1018. Two-stage throw: StartAnim blends anim 228
// (blend 16.0) while m_bStartThrowFinished is false; once the
// finish callback flips that flag, StartAnim blends 229 or
// 230 (blend 1000.0) depending on target distance (squared
// distance > 100.0 forces 230), button release and weapon
// type 39. ProcessPed fires the ped's current weapon when the
// 229/230 association's current time crosses the weapon-info
// threshold at +0x48 (229) / +0x54 (230) within one frame
// step (+0x40), charging the player throw by the held-button
// time capped at 0x215 ms (x50/1000 into player-data +0x38).
//
// Quirks kept (TERAMATI): MakeAbortable always returns true;
// priority 2 kills the anim (blend float +0x34 = -1000.0) but
// does NOT set m_bIsFinished, while the event-9 path sets it
// and uses -4.0; the destructor kills the anim callback
// without touching the blend float; ProcessPed overwrites
// m_vecTargetPos from the target entity before the zero
// check, so a target at the origin fires with a null target
// position; ControlThrow returns true only when already
// finished, false otherwise.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (already
//   reversed); CVector from Core/Vector.h. The original decl
//   lives in Task/TaskAttack.h alongside CTaskSimpleFight;
//   this class is split into its own header here.
// - CPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted) and externals via asm
//   labels with the original mangled names. Serialize is not
//   overridden (inherits CTask::Serialize, vtable slot 8).

class CPed;
class CEntity;
class CEvent;
class CAnimBlendAssociation;

class CTaskSimpleThrowProjectile : public CTaskSimple {
public:
    bool m_bIsFinished;         // 0x10
    bool m_bStartThrowFinished; // 0x11
    bool m_bButtonReleased;     // 0x12
    uint8 m_pad13[5];           // 0x13, untouched by the ctor
    CAnimBlendAssociation* m_pAnim;     // 0x18
    CEntity* m_pTargetEntity;          // 0x20
    CVector m_vecTargetPos;            // 0x28
    int32 m_nButtonCounter;            // 0x34

    // Registers the target reference (if any) before reading
    // the timer into m_nButtonCounter (order TERAMATI).
    CTaskSimpleThrowProjectile(CEntity* target,
                               CVector targetPos); // 0x5E0E48
    ~CTaskSimpleThrowProjectile() override; // 0x5E0ED0/D0 0x5E0F2C

    CTask* Clone() const override;      // 0x5EE428
    int32 GetTaskType() const override; // 0x5EE4B0, returns 1018
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E0F90
    bool ProcessPed(CPed* ped) override;              // 0x5E104C

    // Returns true only if already finished; otherwise
    // applies the button-release edge (counter becomes
    // timer-counter), retargets (register/unregister) and
    // copies *targetPos when given. Parameter names
    // INFERENSI (DWARF carries types only).
    bool ControlThrow(bool buttonReleased, CEntity* target,
                      CVector* targetPos); // 0x5E1408
    void StartAnim(CPed* ped);             // 0x5E1294
    // First finish sets m_bStartThrowFinished, second sets
    // m_bIsFinished; both clear m_pAnim. The association
    // argument is ignored (TERAMATI).
    static void FinishAnimThrowProjectileCB(
        CAnimBlendAssociation* anim, void* data); // 0x5E14C0
};
VALIDATE_SIZE(CTaskSimpleThrowProjectile, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_bStartThrowFinished,
                0x11);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_bButtonReleased,
                0x12);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_pTargetEntity, 0x20);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_vecTargetPos, 0x28);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_nButtonCounter, 0x34);
#pragma GCC diagnostic pop
