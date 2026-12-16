#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
#include "TaskComplexGoToPointAndStandStill.h" // base class

// CTaskComplexGoToPointAndStandStillTimed — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:479, size
// 0x48). All 10 ledger symbols reimplemented in
// TaskComplexGoToPointAndStandStillTimed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., verified before starting). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type stays 903 from the base class (vtable slot 5 is
// the base GetTaskType, TERAMATI from the vtable relocations
// at 0x8390B8); Serialize and CreateNextSubTask are likewise
// inherited. Own overrides: Clone, StopTimer, MakeAbortable,
// CreateFirstSubTask, ControlSubTask. ms_iTime is 20000
// (TERAMATI at 0x760A24).
//
// Quirks kept (TERAMATI): the ctor forwards
// mustOverShootTarget=false/stopExactly=false to the base and
// the flag byte mask (0xE4) also clears the trackingEntity
// and wasSuccessful bits while keeping newTarget and bits
// 5..7 as the allocation contained them (the base header's
// bitfield assignments would preserve bits 3/4, so the .cpp
// clears them explicitly); CreateFirstSubTask starts the
// timer only when m_iTime >= 0 and does not clear the
// stopped flag; StopTimer passes the event to
// CEventHandler::IsTemporaryEvent without a null check
// (MakeAbortable does check); stopping an already-stopped
// timer recomputes the remaining duration again; on expiry
// ControlSubTask snaps the ped onto the target (after
// CPedPlacement::FindZCoorForPed possibly rewrites the
// target z in place) unless the subtask is already 203
// stand-still, and still tail-calls the base ControlSubTask;
// MakeAbortable/ControlSubTask dereference m_pSubTask even
// when null; Clone goes through the ctor, so the timer is
// reset and tracking/wasSuccessful are dropped.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexGoToPointAndStandStill.h declares an explicit
//   m_pad31[7], so its non-virtual size is 0x38 and m_iTime
//   cannot be a real member here without landing at 0x38
//   instead of the original 0x34 (which reuses the base tail
//   padding). The own members are reached through the overlay
//   layout below; dedupe: drop m_pad31 from the base header
//   and declare m_iTime/m_timer normally.
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU. CTask/CTaskSimple come from TaskAttack.h via it.
// - CPed/CEvent are forward-declared only (via the base
//   header); the .cpp reaches ped fields by raw offset (each
//   offset noted) and other externals via asm labels with
//   the original mangled names.

class CPed;
class CEvent;

// Overlay of the own members (see conflict note above);
// validates the DWARF offsets.
struct CTaskComplexGoToPointAndStandStillTimedTail {
    uint8 m_pad00[0x34];
    int32 m_iTime;      // 0x34
    CTaskTimer m_timer; // 0x38
    uint8 m_pad44[4];   // 0x44
};
VALIDATE_SIZE(CTaskComplexGoToPointAndStandStillTimedTail,
              0x48);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStillTimedTail,
                m_iTime, 0x34);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStillTimedTail,
                m_timer, 0x38);

class CTaskComplexGoToPointAndStandStillTimed
    : public CTaskComplexGoToPointAndStandStill {
public:
    static const int32 ms_iTime; // 0x760A24, 20000

    CTaskComplexGoToPointAndStandStillTimed(
        int32 moveState, const CVector& target,
        float targetRadius, float slowDownDistance,
        int32 time); // 0x632AA0 (C1/C2)
    ~CTaskComplexGoToPointAndStandStillTimed() override;
    // 0x63E10C / D0 0x632B7C

    // Inline ctor with the stored fields; the timer resets
    // (TERAMATI). Weak in the original (inlined from
    // TaskGoTo.h:490), strong here.
    CTask* Clone() const override; // 0x63F0B4
    // Forwards to the subtask (slot 7, no null check,
    // quirk) and returns its result masked to bit 0. When
    // the priority is 1, the subtask aborted, the event is
    // null or not temporary and the timer is active, the
    // timer is stopped (already-stopped not checked, quirk).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x632BA0
    // Starts the timer when m_iTime >= 0 (stopped flag not
    // cleared, quirk), clears newTarget and creates 704
    // leave-car in a vehicle (ped +0x584 bit 8) else 900
    // go-to-point via the base CreateSubTask.
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x632C2C
    // Resumes a stopped timer, and on expiry (unsigned
    // start+duration <= now) teleports the ped to the
    // target unless the subtask type is 203; always ends in
    // the base ControlSubTask.
    CTask* ControlSubTask(CPed* ped) override; // 0x632C80
    // Stops the timer like MakeAbortable, unless the event
    // is temporary. The event is passed to IsTemporaryEvent
    // without a null check (quirk, TERAMATI).
    void StopTimer(const CEvent* event) override; // 0x632D48

public: // protected in the original (DWARF)
    // int32 m_iTime;      // 0x34, overlay above
    // CTaskTimer m_timer; // 0x38, overlay above
    uint8 m_pad38[0x10]; // 0x38..0x47 (timer + tail pad)
};
VALIDATE_SIZE(CTaskComplexGoToPointAndStandStillTimed, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStillTimed,
                m_pad38, 0x38);
#pragma GCC diagnostic pop
