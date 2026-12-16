#include "TaskComplexGoToPointAndStandStillTimed.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped: +0x584 flag
// qword (bit 8 = in vehicle, INFERENSI from the 704
// leave-car branch, same as the base class), +0x18 matrix
// pointer; entity position at +0x08, or matrix + 0x30 when
// a matrix is present.

namespace {

extern "C" {
bool ExtIsTemporaryEvent(const void* event)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
// Returns bool in this build (TERAMATI: ControlSubTask
// tests w0); may rewrite the target z in place.
bool ExtFindZCoorForPed(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
extern int32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

using Self = CTaskComplexGoToPointAndStandStillTimed;
using Tail = CTaskComplexGoToPointAndStandStillTimedTail;

Tail& TailOf(Self* self) {
    return *reinterpret_cast<Tail*>(self);
}
const Tail& TailOf(const Self* self) {
    return *reinterpret_cast<const Tail*>(self);
}

// Raw virtual call by vtable slot (GetTaskType 5,
// MakeAbortable 7), so the MakeAbortable result can be
// masked to bit 0 exactly like the original.
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(
        const_cast<void*>(obj), 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// CTaskTimer::Stop inlined (TERAMATI): no already-stopped
// check, duration becomes the remaining time (32-bit wrap).
void StopTimerNow(CTaskTimer& timer) {
    timer.m_bIsStopped = 1;
    timer.m_iDuration = static_cast<int32>(
        static_cast<uint32>(timer.m_iStartTime) +
        static_cast<uint32>(timer.m_iDuration) -
        static_cast<uint32>(timerMs));
}

} // namespace

const int32 Self::ms_iTime = 20000;

Self::CTaskComplexGoToPointAndStandStillTimed(
    int32 moveState, const CVector& target,
    float targetRadius, float slowDownDistance, int32 time)
    : CTaskComplexGoToPointAndStandStill(
          moveState, target, targetRadius, slowDownDistance,
          false, false) {
    // The original flag-byte mask 0xE4 also clears bits 3/4
    // (trackingEntity/wasSuccessful); the base header's
    // bitfield assignments preserve them, so clear here to
    // match (TERAMATI). Bits 2 and 5..7 keep whatever the
    // base ctor/allocation left (quirk).
    m_bTrackingEntity = false;
    m_bWasSuccessful = false;
    Tail& tail = TailOf(this);
    tail.m_iTime = time;
    // Timer start/duration/active/stopped start 0; the pad
    // bytes at 0x42..0x47 stay uninitialised (quirk).
    tail.m_timer.m_iStartTime = 0;
    tail.m_timer.m_iDuration = 0;
    tail.m_timer.m_bIsActive = 0;
    tail.m_timer.m_bIsStopped = 0;
}

Self::~CTaskComplexGoToPointAndStandStillTimed() = default;

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vTarget, m_fTargetRadius,
                    m_fSlowDownDistance, TailOf(this).m_iTime);
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // m_pSubTask is dereferenced even when null (quirk,
    // TERAMATI).
    const bool aborted =
        CallSlot<int32>(m_pSubTask, 7, ped, priority, event) &
        1;
    CTaskTimer& timer = TailOf(this).m_timer;
    if (priority == 1 && aborted &&
        (!event || !ExtIsTemporaryEvent(event)) &&
        timer.m_bIsActive)
        StopTimerNow(timer);
    return aborted;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    Tail& tail = TailOf(this);
    if (tail.m_iTime >= 0) {
        // CTaskTimer::Start inlined; the stopped flag is
        // not cleared (quirk, TERAMATI).
        tail.m_timer.m_bIsActive = 1;
        tail.m_timer.m_iStartTime = timerMs;
        tail.m_timer.m_iDuration = tail.m_iTime;
    }
    m_bNewTarget = false;
    return CreateSubTask(
        (At<uint64>(ped, 0x584) & 0x100) ? 704 : 900, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTaskTimer& timer = TailOf(this).m_timer;
    if (timer.m_bIsActive) {
        if (timer.m_bIsStopped) {
            // Resume inlined (TERAMATI): duration already
            // holds the remaining time from Stop.
            timer.m_bIsStopped = 0;
            timer.m_iStartTime = timerMs;
        }
        // Out-of-time is an unsigned comparison (TERAMATI):
        // expired when start+duration <= now.
        const uint32 expiry =
            static_cast<uint32>(timer.m_iStartTime) +
            static_cast<uint32>(timer.m_iDuration);
        if (expiry <= static_cast<uint32>(timerMs) &&
            CallSlot<int32>(m_pSubTask, 5) != 203 &&
            ExtFindZCoorForPed(&m_vTarget)) {
            // Snap the ped onto the (possibly z-adjusted)
            // target, then still run the base control.
            void* matrix = At<void*>(ped, 0x18);
            CVector& pos = matrix
                               ? At<CVector>(matrix, 0x30)
                               : At<CVector>(ped, 0x8);
            pos = m_vTarget;
        }
    }
    return CTaskComplexGoToPointAndStandStill::ControlSubTask(
        ped);
}

void Self::StopTimer(const CEvent* event) {
    // No null check on the event (quirk, TERAMATI).
    if (ExtIsTemporaryEvent(event))
        return;
    CTaskTimer& timer = TailOf(this).m_timer;
    if (timer.m_bIsActive)
        StopTimerNow(timer);
}
