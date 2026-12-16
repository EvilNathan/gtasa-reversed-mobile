#include "TaskSimpleWaitForPizza.h"

#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise.
// Externals are reached via asm labels with the original
// mangled names.

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

using Self = CTaskSimpleWaitForPizza;

} // namespace

const int32 Self::ms_iPizzaWaitTime = 2000;

Self::CTaskSimpleWaitForPizza() {
    // Only 0x10..0x19 are zeroed; the tail padding is
    // left as whatever the allocation contained (quirk,
    // TERAMATI).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskSimpleWaitForPizza() = default;

CTask* Self::Clone() const {
    // Inlined ctor in the original: the timer is reset,
    // not copied (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 239; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true;
}

bool Self::ProcessPed(CPed*) {
    // Inlined CTaskTimer::Start + IsOutOfTime (TERAMATI).
    // Start does not clear m_bIsStopped (quirk), so an
    // inactive-but-stopped timer falls into the stopped
    // branch right after being armed.
    if (!m_timer.m_bIsActive) {
        m_timer.m_iStartTime = timerMs;
        m_timer.m_iDuration = ms_iPizzaWaitTime;
        m_timer.m_bIsActive = 1;
    }
    if (m_timer.m_bIsStopped) {
        // A stopped timer resumes from now; the original
        // reads the clock once and uses that same value
        // as the new start and for the deadline compare.
        const int32 now = timerMs;
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = now;
        return static_cast<uint32>(now) +
                   static_cast<uint32>(m_timer.m_iDuration) <=
               static_cast<uint32>(now);
    }
    // Unsigned deadline compare (quirk): zero/negative
    // durations finish at once, the deadline wraps.
    return static_cast<uint32>(m_timer.m_iStartTime) +
               static_cast<uint32>(m_timer.m_iDuration) <=
           static_cast<uint32>(timerMs);
}

void Self::Serialize() {
    // Only the task type is saved; the timer is not
    // (quirk). GetTaskType is called again for the check,
    // and a third time on the error path (TERAMATI).
    const int32 taskType = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = taskType;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 239)
        ExtClassSerializeError(239, GetTaskType());
}
