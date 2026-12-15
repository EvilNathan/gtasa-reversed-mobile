#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd
#include "TaskComplexFollowNodeRoute.h" // task family layouts;
                                        // do not also include
                                        // TaskManager.h in one TU

// CTaskSimpleBeHit — original in Task/TaskAttack.cpp (DWARF
// decl Task/TaskAttack.h:682, size 0x38). All 11 ledger
// symbols reimplemented in TaskSimpleBeHit.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 1008. The ctor seeds m_nAnimId with 191
// (0xBF) and m_nAnimGroup with 0; StartAnim only picks a hit
// anim while m_nAnimId is still 191, so a cloned task that
// already picked one (Clone copies m_nAnimId/m_nAnimGroup/
// m_bAnimAdded, but not m_bIsFinished/m_pAnim — quirk,
// TERAMATI) reuses it. Anim choice (TERAMATI): with no
// direction (m_nDirn == 0) a fighting attacker (combo >= 4,
// current move <= 2, neither bound checked on the other side)
// gives anim 219 + move in that combo's anim group; otherwise
// hit zone 3 gives anim 32, directions 1/2/3 give 33/34/35,
// and any other direction gives 37 when m_nHitPower > 5 else
// 32. The first StartAnim blends the anim in (delta 8.0,
// current time reset to 0, no null check on the blend result
// — quirk) and sets m_bAnimAdded; later calls look the anim
// up on the clump and finish the task when it is gone.
// AnimAdded is declared in DWARF (TaskAttack.h:705) but has
// no out-of-line symbol in the locked build (inlined); the
// inline body below is INFERENSI from its parameter types and
// the three fields Clone copies.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (via
//   TaskComplexFollowNodeRoute.h); CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there. The .cpp
//   reaches their fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names. Including this header also brings in
//   CTaskComplex/CTaskTimer/CPointRoute from
//   TaskComplexFollowNodeRoute.h — do not include
//   PedGeometryAnalyser.h (its own CPointRoute) or
//   TaskManager.h in the same TU.
// - ePedPieceTypes is forward-declared here (same form as
//   Events/EventDamage.h and Weapons/Weapon.h; the full enum
//   is not reversed yet, values BELUM TERBUKTI beyond the
//   comparisons in the .cpp).
// - Events/EventHandler.cpp and Task/TaskComplexReactToAttack
//   .cpp still build this task through local asm-label
//   declarations / its vtable; they can include this header
//   at dedupe.

enum ePedPieceTypes : int32;

class CTaskSimpleBeHit : public CTaskSimple {
public:
    CPed* m_pAttacker;          // 0x10
    bool m_bIsFinished;         // 0x18
    bool m_bAnimAdded;          // 0x19
    // 0x1A..0x1B padding (untouched by the ctor, TERAMATI)
    AnimationId m_nAnimId;      // 0x1C, seeded 191
    AssocGroupId m_nAnimGroup;  // 0x20, seeded 0
    const ePedPieceTypes m_eHitZone; // 0x24
    int32 m_nHitPower;          // 0x28
    int32 m_nDirn;              // 0x2C
    CAnimBlendAssociation* m_pAnim; // 0x30

    // Registers a reference on attacker when non-null. The
    // DWARF parameter order is (pAttacker, eHitZone, nDir,
    // nHitPower) — note nDir is stored after m_nHitPower.
    CTaskSimpleBeHit(CPed* attacker, ePedPieceTypes hitZone,
                     int32 dir, int32 hitPower); // 0x5E25D8
    ~CTaskSimpleBeHit() override; // 0x5E2664 / D0 0x5E26C8

    CTask* Clone() const override;      // 0x5EE7D0
    int32 GetTaskType() const override; // 0x5EE868, returns 1008
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E2734
    bool ProcessPed(CPed* ped) override;              // 0x5E2930

    // No out-of-line symbol in the locked build (inlined);
    // body INFERENSI, see header comment.
    void AnimAdded(AnimationId animId, AssocGroupId animGroup,
                   bool animAdded) {
        m_nAnimId = animId;
        m_nAnimGroup = animGroup;
        m_bAnimAdded = animAdded;
    }

    // Finish callback: clears m_pAnim and finishes the task.
    // The anim argument is not read (TERAMATI).
    static void FinishAnimBeHitCB(CAnimBlendAssociation* anim,
                                  void* data); // 0x5E27D0
    void StartAnim(CPed* ped);                 // 0x5E27E0
};
VALIDATE_SIZE(CTaskSimpleBeHit, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleBeHit, m_pAttacker, 0x10);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_bIsFinished, 0x18);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_bAnimAdded, 0x19);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_nAnimId, 0x1C);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_nAnimGroup, 0x20);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_eHitZone, 0x24);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_nHitPower, 0x28);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_nDirn, 0x2C);
VALIDATE_OFFSET(CTaskSimpleBeHit, m_pAnim, 0x30);
#pragma GCC diagnostic pop
