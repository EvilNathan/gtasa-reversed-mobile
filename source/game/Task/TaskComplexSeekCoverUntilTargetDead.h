#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexSeekCoverUntilTargetDead — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:1509, size
// 0x30). All 14 ledger rows (11 unique addresses; C1/C2 and
// D1/D2 alias) reimplemented in
// TaskComplexSeekCoverUntilTargetDead.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1034. Two modes selected by the sign of m_iGroupId
// (TERAMATI): >= 0 the target is the first living leader/member
// of CPedGroups::ms_groups[m_iGroupId]; < 0 the target is
// m_pTargetPed itself. CreateFirstSubTask builds a sequence:
// seek the cover ped (inline CTaskComplexSeekEntity<
// CEntitySeekPosCalculatorRadiusAngleOffset>, move state 6),
// turn to face the target, stand still 2000 ms. CreateNext-
// SubTask finishes (nullptr) when the subtask type is 203 and
// otherwise re-runs CreateFirstSubTask through the vtable.
//
// Quirks kept (TERAMATI): Clone picks the CPed ctor for ANY
// negative group id and never copies m_pCoverPed; CreateFirst-
// SubTask registers references only when BOTH target and cover
// ped exist (a lone one is stored unregistered, yet the dtor
// still cleans it up); ControlSubTask refills a dead/null cover
// ped from GetTargetPed(), not GetCoverPed(ped), so the "cover"
// can become the target (and the rebuilt sequence can turn to
// face a null m_pTargetPed in group mode); GetCoverPed ignores
// `this`, checks the weapon before IsAlive, and has no distance
// limit; GetTargetPed does no group-id bounds check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU). Cover.h (CCover) is not used: the cover here is a
//   ped, no cover point is ever touched (TERAMATI).
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline SeekEntity subtask gets its vtable pointers from
//   weak extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CTaskComplexSeekCoverUntilTargetDead
    : public CTaskComplex {
public:
    // Group mode: m_pTargetPed/m_pCoverPed start null and no
    // reference is registered.
    CTaskComplexSeekCoverUntilTargetDead(
        int32 groupId); // 0x5ED468 (C1/C2)
    // Ped mode: m_iGroupId = -1; registers a reference on
    // targetPed when non-null.
    CTaskComplexSeekCoverUntilTargetDead(
        CPed* targetPed); // 0x5ED4A4 (C1/C2)
    ~CTaskComplexSeekCoverUntilTargetDead() override;
    // 0x5ED500 (D1/D2) / D0 0x5ED550

    CTask* Clone() const override; // 0x5EF544
    int32 GetTaskType() const override; // 0x5EF5E4, returns 1034
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5ED5A8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5ED600
    CTask* ControlSubTask(CPed* ped) override;     // 0x5EDA54

    // Group mode: first living of leader, then members 0..6;
    // ped mode: m_pTargetPed when alive. Else nullptr.
    CPed* GetTargetPed() const; // 0x5ED8A4
    // Nearest living non-melee member (slots 0..7) of ped's
    // group, excluding ped itself; nullptr when ped has no
    // group or nobody qualifies. `this` is unused (TERAMATI).
    CPed* GetCoverPed(CPed* ped) const; // 0x5ED7A8

    // Declared in DWARF (TaskAttack.h:1548) but has no symbol
    // in the locked build and is not called by any function
    // here; body BELUM TERBUKTI, declared only.
    void SetPedCoverPoint(CPed* ped, CPed* coverPed,
                          CVector& pos) const;

public: // protected in the original (DWARF)
    int32 m_iGroupId;     // 0x18
    uint8 m_pad1C[4];     // 0x1C, untouched by both ctors
    CPed* m_pTargetPed;   // 0x20
    CPed* m_pCoverPed;    // 0x28
};
VALIDATE_SIZE(CTaskComplexSeekCoverUntilTargetDead, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSeekCoverUntilTargetDead,
                m_iGroupId, 0x18);
VALIDATE_OFFSET(CTaskComplexSeekCoverUntilTargetDead,
                m_pTargetPed, 0x20);
VALIDATE_OFFSET(CTaskComplexSeekCoverUntilTargetDead,
                m_pCoverPed, 0x28);
#pragma GCC diagnostic pop
