#include "TaskSimplePause.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Externals reached:
// CTask::operator new (Clone's 0x20 allocation),
// CTaskSimple C2 (inlined ctor's base call in Clone),
// CTaskSimple D2 + CTask::operator delete (deleting D0),
// CTimer::m_snTimeInMilliseconds (uint32 at 0xBDC558),
// UseDataFence, AddDataFence,
// CGenericGameStorage::_SaveDataToWorkBuffer,
// ClassSerializeError, and libc malloc/free (Serialize's
// save buffer).

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// One serialized int32: optional explicit data fence, then a
// malloc'd 4-byte buffer handed to the work buffer and freed
// (TERAMATI). The malloc result is not null-checked before
// the store (quirk kept).
void WriteInt32(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

using Self = CTaskSimplePause;

} // namespace

Self::~CTaskSimplePause() = default;

CTask* Self::Clone() const {
    // Only m_iPauseTime is copied; the timer is reset by the
    // inlined ctor (quirk, TERAMATI).
    return new Self(m_iPauseTime);
}

int32 Self::GetTaskType() const { return 202; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    // Priority is not consulted (unlike StandStill): every
    // call re-arms the timer to (now, -1, active) and
    // returns true. m_bIsStopped is deliberately not
    // cleared (quirk, TERAMATI).
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime =
        static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = -1;
    return true;
}

void Self::Serialize() {
    // GetTaskType is called virtually before the first
    // fence, again for the 202 check, and a third time for
    // the error report (TERAMATI: vtable slot 5 at each
    // site). The type is written even when it is not 202;
    // m_iPauseTime only when it is (quirk kept).
    WriteInt32(GetTaskType());
    if (GetTaskType() == 202) {
        WriteInt32(m_iPauseTime);
    } else {
        ExtClassSerializeError(202, GetTaskType());
    }
}

bool Self::ProcessPed(CPed* /*ped*/) {
    // First run arms the timer with m_iPauseTime.
    // m_bIsStopped is NOT cleared here (quirk, TERAMATI): a
    // stopped-but-inactive timer is armed and then
    // immediately takes the stopped path below, restarting
    // the clock so the full pause must elapse again.
    uint32 start;
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        start = timeInMilliseconds;
        m_timer.m_iStartTime = static_cast<int32>(start);
        m_timer.m_iDuration = m_iPauseTime;
    } else {
        start = static_cast<uint32>(m_timer.m_iStartTime);
    }
    if (m_timer.m_bIsStopped) {
        // Stopped: clear the flag and restart from now
        // (TERAMATI arithmetic; the CTaskTimer method name
        // for this is INFERENSI).
        m_timer.m_bIsStopped = 0;
        start = timeInMilliseconds;
        m_timer.m_iStartTime = static_cast<int32>(start);
    }
    // Unsigned out-of-time comparison (TERAMATI: cset ls),
    // so wraparound of start+duration counts as elapsed;
    // after MakeAbortable (duration -1) this is start-1
    // <= now and finishes immediately.
    return static_cast<uint32>(m_timer.m_iDuration) + start <=
           timeInMilliseconds;
}
