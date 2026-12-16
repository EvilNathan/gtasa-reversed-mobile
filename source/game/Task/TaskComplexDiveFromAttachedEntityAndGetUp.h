#pragma once

#include "../../core/Types.h"
#include "TaskComplexEvasiveDiveAndGetUp.h" // base class;
    // CTaskComplex via TaskComplexFollowNodeRoute.h and
    // CTask/CVehicle/CVector via TaskAttack.h

// CTaskComplexDiveFromAttachedEntityAndGetUp — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:827, size 0x38, public base
// CTaskComplexEvasiveDiveAndGetUp, no members of its own).
// All 7 ledger symbols reimplemented in
// TaskComplexDiveFromAttachedEntityAndGetUp.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 513 (0x201). The ctor (TaskCollisionResponse.h:
// 831, const int; parameter name BELUM TERBUKTI, called
// unconsciousTime here after the base field it feeds) and
// dtor (:835) have no out-of-line ledger symbol: the ctor
// is inlined at every call site in the binary (Clone
// inlines the whole chain) and only the weak deleting
// destructor D0 (0x6202A8) is emitted, with vtable slot 0
// pointing straight at the base D2 (TERAMATI), so both are
// defined inline/defaulted here. The ctor builds the base
// with (nullptr, unconsciousTime, zero dive dir, true), so
// m_pTargetVehicle is always null and
// m_bAchieveHeadingFirst always true unless mutated later
// (quirk, TERAMATI). Clone likewise re-runs the ctor with
// only m_iUnconsciousTime carried over — vehicle, dive dir
// and the heading flag reset instead of copying (quirk,
// TERAMATI). Serialize saves only the type and
// m_iUnconsciousTime, so the rest resets on load too.
//
// CreateFirstSubTask computes m_vDiveDir (TERAMATI): with
// an attached entity (ped +0x150 m_pAttachToEntity) it is
// the entity dir for CPedGeometryAnalyser::
// ComputeEntityHitSide, except that for hit sides 0/2 on a
// type-2 entity (m_info.nType at +0x5A; 2 = vehicle,
// INFERENSI from Core/Entity.h) moving along the dive dir
// (dot of m_vecMoveSpeed at +0x68 with the dir > 0) the
// dir is replaced by entity dir 1 or 3, whichever side's
// bounding-box plane (planes 1 vs 3 at the ped position)
// is nearer. Without an attached entity the dive dir is
// the ped matrix up vector (+0x10 of m_pMat at ped +0x18,
// dereferenced without a null check, quirk). Whenever the
// ped is still attached afterwards,
// m_fAttachHeadingLimit (ped +0x95C) is set to 2*pi. The
// first subtask is then the base CreateSubTask(902) when
// m_bAchieveHeadingFirst, else 503. CreateNextSubTask
// detaches the ped (CPed::DettachPedFromEntity, sic) when
// the subtask is 902, then chains 902 -> 503 -> 202 ->
// 205 -> 1302 (finished; the base CreateSubTask returns
// nullptr for it), turning the ped heading by -pi/2 on
// the 202 -> 205 step. GetTaskType is asked twice and the
// subtask is dereferenced without a null check (quirks,
// TERAMATI).
//
// CreateTask is declared in DWARF
// (TaskCollisionResponse.h:857) but has no out-of-line
// symbol in the locked build — its body is inlined into
// CTask::CreateTask (case 513 reads one int32 and
// constructs this class, TERAMATI in Task.cpp) — so it is
// declared only, keeping the 7 ledger symbols exact.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - The base class comes from
//   TaskComplexEvasiveDiveAndGetUp.h (CTaskComplex from
//   TaskComplexFollowNodeRoute.h; the identical copy in
//   TaskManager.h must not be included in the same TU).
// - EventHandler.cpp and Task.cpp still construct this
//   class inline (base ctor + vtable pointer swap) and
//   tests/collision_stubs.cpp carries a weak inert stub
//   of the vtable; those resolve to / are replaced by the
//   definitions here at dedupe.
// - CPed/CEntity are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names.

class CPed;

class CTaskComplexDiveFromAttachedEntityAndGetUp
    : public CTaskComplexEvasiveDiveAndGetUp {
public:
    explicit CTaskComplexDiveFromAttachedEntityAndGetUp(
        int32 unconsciousTime)
        : CTaskComplexEvasiveDiveAndGetUp(
              nullptr, unconsciousTime, CVector(0.0f, 0.0f, 0.0f),
              true) {} // inlined in the original (no symbol)
    ~CTaskComplexDiveFromAttachedEntityAndGetUp() override =
        default; // D0 0x6202A8 (weak; no D1/D2, TERAMATI)

    CTask* Clone() const override;      // 0x6202F0
    int32 GetTaskType() const override; // 0x62034C, 513
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61FD4C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61FE10
    CTask* ControlSubTask(CPed* ped) override;     // 0x61FFC0
    void Serialize() override;                     // 0x620354

    // Declared in DWARF, no out-of-line symbol (see above).
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskComplexDiveFromAttachedEntityAndGetUp, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited layout (base offsets, TERAMATI): no own members.
VALIDATE_OFFSET(CTaskComplexDiveFromAttachedEntityAndGetUp,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexDiveFromAttachedEntityAndGetUp,
                m_iUnconsciousTime, 0x20);
VALIDATE_OFFSET(CTaskComplexDiveFromAttachedEntityAndGetUp,
                m_vDiveDir, 0x24);
VALIDATE_OFFSET(CTaskComplexDiveFromAttachedEntityAndGetUp,
                m_bAchieveHeadingFirst, 0x30);
#pragma GCC diagnostic pop
