#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunTimedAnim.h" // CTaskSimpleRunTimedAnim base

// CTaskSimpleLookAbout — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:419, size 0x40, no members of
// its own). All 4 ledger symbols reimplemented in
// TaskSimpleLookAbout.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Inline subclass of CTaskSimpleRunTimedAnim (TERAMATI): the
// only ctor is inline in the original (DWARF C2Ei,
// DW_INL_inlined, no out-of-line symbol, not in the ledger)
// and forwards (group 0, anim 9, blend 4.0f, blend-out -4.0f,
// duration, type 422, "LookAbout", hold=false) to the long
// base ctor; Clone() is that same construction inlined, so
// it carries over ONLY m_iDuration — a mutated group/anim/
// blend/task type/hold flag all reset (quirk). GetTaskType,
// ProcessPed and MakeAbortable are inherited (vtable slots
// 5/9/7 = RunTimedAnim/RunTimedAnim/CTaskSimpleAnim,
// TERAMATI); IsInterruptable is a new virtual at slot 11
// (the base vtable ends at SetPedPosition, slot 10) and
// always returns false, ignoring the ped. Serialize saves
// GetTaskType() and, only if that is 422, m_iDuration;
// otherwise ClassSerializeError(422, GetTaskType()) — note
// this differs from the base Serialize, which saves
// group/anim/blends instead (TERAMATI). The destructor is
// implicit in the original (vtable D1 slot = CTaskSimpleAnim
// D2, only the deleting D0 0x425188 exists, calling
// CTaskSimpleAnim D2 + CTask::operator delete), so none is
// declared here either.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task.cpp, TaskAllocatorKillOnFoot/KillThreatsBasic/
//   KillThreatsDriveby, TaskComplexKillPedGroupOnFoot and
//   TaskComplexWalkRoundBuildingAttempt still build this
//   task inline via the base long ctor + a weak vtable
//   reference (_ZTV20CTaskSimpleLookAbout); point them at
//   this header (new CTaskSimpleLookAbout(duration)) when
//   integrating. Their test vtable storages then collide
//   with the real vtable emitted here and must go.

class CTaskSimpleLookAbout : public CTaskSimpleRunTimedAnim {
public:
    // Inline in the original (see header comment); the
    // parameter name is INFERENSI (it lands in m_iDuration).
    explicit CTaskSimpleLookAbout(int32 duration)
        : CTaskSimpleRunTimedAnim(
              static_cast<AssocGroupId>(0),
              static_cast<AnimationId>(9), 4.0f, -4.0f, duration,
              422, "LookAbout", false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x425188, D1 slot inherited from CTaskSimpleAnim.

    // Only m_iDuration survives the clone (quirk, TERAMATI).
    CTask* Clone() const override; // 0x4251AC
    void Serialize() override;     // 0x425210
    // New virtual (slot 11); always false. 0x4252E4
    virtual bool IsInterruptable(const CPed* ped) const;
};
VALIDATE_SIZE(CTaskSimpleLookAbout, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout pinned in the base header.
VALIDATE_OFFSET(CTaskSimpleLookAbout, m_iDuration, 0x2C);
VALIDATE_OFFSET(CTaskSimpleLookAbout, m_iTaskType, 0x3C);
#pragma GCC diagnostic pop
