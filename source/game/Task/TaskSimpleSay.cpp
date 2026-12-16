#include "TaskSimpleSay.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed::Say takes the say
// id truncated to uint16 (m_iSayID is int32; the truncation is
// in the callee's parameter type, TERAMATI from the mangling
// _ZN4CPed3SayEtjfhhh) and its int16 return is ignored.

namespace {

extern "C" {
int16 ExtSay(void* ped, uint16 sayID, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// One serialized int32: optional explicit data fence, then a
// malloc'd 4-byte buffer handed to the work buffer and freed
// (TERAMATI). The malloc result is not null-checked before the
// store (quirk kept). _SaveDataToWorkBuffer's own fence/return
// handling is inside that function (INFERENSI from
// Core/GenericGameStorage.cpp); its result is ignored here.
void WriteInt32(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
}

// The explicit 2-byte fence CreateTask reads before each int32,
// with UseDataFence cleared for the read and the saved byte
// restored afterwards (TERAMATI). The fence bytes themselves
// are discarded; whether they are validated anywhere is BELUM
// TERBUKTI (not in this function).
void ReadFence() {
    if (useDataFence) {
        uint8 saved = useDataFence;
        uint16 fence = 0;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = saved;
    }
}

using Self = CTaskSimpleSay;

} // namespace

Self::~CTaskSimpleSay() = default;

CTask* Self::Clone() const {
    // Id/duration copied, timer reset by the inlined ctor
    // (quirk, TERAMATI).
    return new Self(m_iSayID, m_iSayDuration);
}

int32 Self::GetTaskType() const { return 301; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    return true;
}

void Self::Serialize() {
    // GetTaskType is called virtually before the first fence,
    // again for the 301 check, and a third time for the error
    // report (TERAMATI). The type is written even when it is
    // not 301; id/duration only when it is (quirk kept).
    WriteInt32(GetTaskType());
    if (GetTaskType() == 301) {
        WriteInt32(m_iSayID);
        WriteInt32(m_iSayDuration);
    } else {
        ExtClassSerializeError(301, GetTaskType());
    }
}

bool Self::ProcessPed(CPed* ped) {
    // First run arms the timer. m_bIsStopped is NOT cleared
    // here (quirk, TERAMATI): a stopped-but-inactive timer is
    // re-armed and then immediately takes the stopped path
    // below, restarting the clock after Say.
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
        m_timer.m_iDuration = m_iSayDuration;
    }
    ExtSay(ped, static_cast<uint16>(m_iSayID), 0, 1.0f, 0, 0, 0);
    // The active flag is re-read after Say (TERAMATI), so a Say
    // that deactivates the timer makes this return false even
    // if the duration has elapsed (quirk kept).
    if (!m_timer.m_bIsActive)
        return false;
    uint32 now = timeInMilliseconds;
    uint32 start;
    if (m_timer.m_bIsStopped) {
        // Stopped: clear the flag and restart from now, so the
        // full duration must elapse again (TERAMATI arithmetic;
        // the CTaskTimer method name for this is INFERENSI).
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = static_cast<int32>(now);
        start = now;
    } else {
        start = static_cast<uint32>(m_timer.m_iStartTime);
    }
    // Unsigned out-of-time comparison (TERAMATI: cset ls), so
    // wraparound of start+duration counts as elapsed.
    return static_cast<uint32>(m_timer.m_iDuration) + start <= now;
}

CTask* Self::CreateTask() {
    // Fence + int32 twice: m_iSayID first, then m_iSayDuration,
    // the same order Serialize wrote them (TERAMATI). The task
    // type int32 was already consumed by the caller (INFERENSI
    // from the dispatch in Task.cpp).
    int32 sayID = 0;
    int32 sayDuration = 0;
    ReadFence();
    ExtLoadData(&sayID, static_cast<int32>(sizeof(int32)));
    ReadFence();
    ExtLoadData(&sayDuration, static_cast<int32>(sizeof(int32)));
    return new Self(sayID, sayDuration);
}
