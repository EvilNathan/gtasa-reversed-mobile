#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexInvestigateDisturbance — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:1941, size
// 0x30). All 11 ledger symbols reimplemented in
// TaskComplexInvestigateDisturbance.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the binary/
// DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 935. Flow (TERAMATI): CreateFirstSubTask may
// make the ped say a phrase based on the current event
// (types 62/63, rand fraction vs 0.2), then either looks
// at m_vTargetPos via IK (dot of normalised direction to
// the target with the ped matrix vector at +0x10 below
// 0.707) or ducks secondary for 5000 ms, and returns a
// turn-to-face task (920, inline). After 920 it seeks the
// source entity (907, inline FixedPos seek) or, with no
// source entity, goes to m_vTargetPos and stands still
// (903, inline). After 903/907 it runs an anim (400,
// group from ped +0x630, anim 4); after 400 it says 206
// and scratches its head (inline RunAnim with the
// ScratchHead vtable); any other subtask type finishes
// (nullptr). ControlSubTask just returns the subtask and
// MakeAbortable forwards to it (true when none). No
// Serialize/CreateTask override (vtable keeps
// CTask::Serialize, TERAMATI) and no statics.
//
// Quirks kept (TERAMATI): CreateNextSubTask dereferences
// m_pSubTask unchecked; CreateFirstSubTask calls the
// event's type getter a second time when the first answer
// is not 62, and dereferences the ped matrix unchecked
// for the dot product even though the position read just
// before null-checks it. The inline 903 construction
// compares the target/slow-down distance against
// uninitialised allocation contents (radius not compared,
// so it can stay uninitialised) and clears flag bits
// 0,1,3,4 before the compare. The inline 920 in entity
// mode leaves its target vector uninitialised.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU. CTask/CEntity/CPed come from
//   TaskAttack.h via it.
// - Events/EventHandler.cpp reaches the ctor through an
//   asm-label extern; point it at this header.
//   tests/collision_stubs.cpp and
//   tests/test_event_handler.cpp carry weak stubs of the
//   ctor that this definition supersedes.
// - CPed/CEntity are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline subtasks
//   (903/907/920/ScratchHead) get their vtable pointers
//   from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.

class CTaskComplexInvestigateDisturbance : public CTaskComplex {
public:
    // Registers a reference on sourceEntity when non-null.
    CTaskComplexInvestigateDisturbance(
        const CVector& targetPos, CEntity* sourceEntity);
    // 0x63D8D8 (C1/C2)
    // Cleans up the source entity reference.
    ~CTaskComplexInvestigateDisturbance() override;
    // 0x63D948 (D1/D2) / D0 0x63D988

    CTask* Clone() const override;      // 0x64050C
    int32 GetTaskType() const override; // 0x64057C, returns 935
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63D9D0
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63D9EC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x63DC30
    CTask* ControlSubTask(CPed* ped) override;        // 0x63DE8C

public: // private in the original (DWARF)
    CVector m_vTargetPos;     // 0x18
    CEntity* m_pSourceEntity; // 0x28
};
VALIDATE_SIZE(CTaskComplexInvestigateDisturbance, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexInvestigateDisturbance,
                m_vTargetPos, 0x18);
VALIDATE_OFFSET(CTaskComplexInvestigateDisturbance,
                m_pSourceEntity, 0x28);
#pragma GCC diagnostic pop
