#include "TaskComplexFacial.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPed: +0x20 clump
// pointer passed to RpAnimBlendClumpGetAssociation (field
// name INFERENSI). Inline CTaskSimpleFacial layout (its ctor
// inlined at every creation site): size 0x28, m_timer start/
// duration +0x10/+0x14 = 0, m_timer active/stopped bytes
// +0x18/+0x19 = 0, m_type +0x1C, m_duration +0x20; bytes
// +0x1A..0x1B and +0x24..0x27 untouched. Inline
// CTaskSimplePause: size 0x20, +0x10..0x17 = 0, +0x18/+0x19
// = 0, duration +0x1C = 5000 (field names INFERENSI); bytes
// +0x1A..0x1B untouched. Neither subtask null-checks
// m_pSubTask before virtual calls (quirk, TERAMATI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
uint8 ExtPedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
uint8 ExtPedIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables,
// so the subtask vtable pointers read as 0x10 there.
extern char vtSimpleFacial[] asm("_ZTV17CTaskSimpleFacial")
    __attribute__((weak));
extern char vtSimplePause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

constexpr int32 kPauseDuration = 5000;
constexpr int32 kSimpleFacialType = 303;

CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<uint64>(task, 0x10) = 0;
    At<int32>(task, 0x1C) = kPauseDuration;
    At<void*>(task, 0) = vtSimplePause + 0x10;
    return static_cast<CTask*>(task);
}

CTask* MakeFacial(int32 type, int32 duration) {
    void* task = ExtTaskNew(0x28);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<uint64>(task, 0x10) = 0;
    At<int32>(task, 0x1C) = type;
    At<int32>(task, 0x20) = duration;
    At<void*>(task, 0) = vtSimpleFacial + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

using Self = CTaskComplexFacial;

Self::CTaskComplexFacial() {
    m_request = -1;
    m_request2 = -1;
    // (rand() & 0xFFFF) * 2^-16 * 100, truncated; chews when
    // strictly greater than 70 (TERAMATI constants 0x71354C /
    // 0x738F6C). m_requestTime/m_request2Time untouched.
    m_chews = static_cast<int32>(
                  static_cast<float>(std::rand() & 0xFFFF) *
                  1.52587890625e-05f * 100.0f) > 70
                  ? 1
                  : 0;
    m_talkingLastFrame = 0;
    m_stopAll = 0;
}

Self::~CTaskComplexFacial() = default;

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 305; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!ExtPedIsAlive(ped) &&
        m_pSubTask->MakeAbortable(ped, 2, nullptr))
        return MakePause();
    if (m_request2 != -1) {
        const int32 type = m_request2;
        m_request2 = -1;
        return MakeFacial(type, m_request2Time);
    }
    if (m_pSubTask->GetTaskType() == kSimpleFacialType ||
        !m_chews)
        return MakePause();
    return MakeFacial(8, kPauseDuration);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (ExtPedIsPlayer(ped))
        m_chews = 0;
    return MakePause();
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!ExtPedIsAlive(ped) &&
        m_pSubTask->MakeAbortable(ped, 2, nullptr))
        return MakePause();
    if (m_stopAll &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        m_talkingLastFrame = 0;
        m_stopAll = 0;
        return MakePause();
    }
    void* clump = At<void*>(ped, 0x20);
    if (ExtGetAssociation(clump, 12)) {
        // Talking (INFERENSI): drop any queued request2 and,
        // unless association 160 is already playing, switch
        // to facial type 7 with duration 0. m_request is
        // deliberately not cleared here (quirk, TERAMATI).
        const bool has160 = ExtGetAssociation(clump, 160) !=
                            nullptr;
        m_request2 = -1;
        m_talkingLastFrame = 1;
        if (has160)
            return m_pSubTask;
        return MakeFacial(7, 0);
    }
    if (m_talkingLastFrame &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        m_talkingLastFrame = 0;
        return MakePause();
    }
    if (m_request == -1)
        return m_pSubTask;
    if (m_pSubTask->GetTaskType() == kSimpleFacialType &&
        At<int32>(m_pSubTask, 0x1C) == m_request) {
        // Same facial type already running: restart its timer
        // in place instead of creating a new subtask. Only
        // the timer active byte is set; the stopped byte at
        // +0x19 is left as-is (quirk, TERAMATI).
        At<uint8>(m_pSubTask, 0x18) = 1;
        At<int32>(m_pSubTask, 0x10) = timerMs;
        At<int32>(m_pSubTask, 0x14) = m_requestTime;
        m_request = -1;
        return m_pSubTask;
    }
    const int32 type = m_request;
    m_request = -1;
    return MakeFacial(type, m_requestTime);
}

void Self::SetRequest(int32 request, int32 requestTime,
                      int32 request2, int32 request2Time) {
    m_request = request;
    m_requestTime = requestTime;
    m_request2 = request2;
    m_request2Time = request2Time;
}

void Self::StopAll() {
    if (m_pSubTask->GetTaskType() == kSimpleFacialType)
        m_stopAll = 1;
}

void Self::Serialize() {
    // Only the task type is saved; GetTaskType is called
    // through the vtable each time (TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = GetTaskType();
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 305)
        ExtClassSerializeError(305, GetTaskType());
}
