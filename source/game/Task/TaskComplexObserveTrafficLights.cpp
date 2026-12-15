#include "TaskComplexObserveTrafficLights.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Inline
// CTaskSimpleStandStill subtask (size 0x28, DWARF
// Task/TaskBasic.h:315): CTaskSimple base, m_iDuration
// 0x10, m_timer 0x14, m_bForever 0x20, m_bTillStopped
// 0x21, m_fIdleBlendDelta 0x24; timer pad bytes
// 0x1E..0x1F and 0x22..0x23 are left untouched (quirk).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool loop)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
// Return type INFERENSI (uint8 in the reversed
// TrafficLights header); the original masks w0 with 0xFF,
// preserved by declaring int32 and masking explicitly.
int32 ExtLightForPeds() asm("_ZN14CTrafficLights12LightForPedsEv");
int ExtRand() asm("rand");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration;
// host tests link with this null instead of stubbing the
// vtable.
extern char vtStandStill[]
    asm("_ZTV21CTaskSimpleStandStill") __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexObserveTrafficLights;

} // namespace

Self::CTaskComplexObserveTrafficLights() {
    // CTaskTimer default state; its pad bytes (0x22..0x23)
    // and the class tail pad (0x24..0x27) stay untouched.
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskComplexObserveTrafficLights() {}

CTask* Self::Clone() const {
    // Fresh timer: m_timer is not copied (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 224; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // GetTaskType is called once for the 203 test and
    // again for the 400 test (TERAMATI).
    if (!m_pSubTask || m_pSubTask->GetTaskType() == 203) {
        void* task = ExtTaskNew(0x30);
        // Ped anim group at +0x630, read after the
        // allocation and dereferenced unchecked (quirk).
        const int32 group = At<int32>(ped, 0x630);
        ExtRunAnimCtor(task, group, 4, 4.0f, false);
        return static_cast<CTask*>(task);
    }
    if (m_pSubTask->GetTaskType() == 400) {
        // 3000 + trunc((rand() & 0xFFFF) / 65536 * 2000),
        // float ops in the original order (constants at
        // 0x71354C / 0x74483C, TERAMATI).
        float scaled = static_cast<float>(ExtRand() & 0xFFFF);
        scaled = scaled * 1.52587890625e-05f;
        scaled = scaled * 2000.0f;
        const int32 duration = static_cast<int32>(scaled) + 3000;
        void* task = ExtTaskNew(0x28);
        ExtTaskSimpleCtor(task);
        At<int32>(task, 0x10) = duration;   // m_iDuration
        At<int16>(task, 0x1C) = 0; // timer active/stopped
        At<void*>(task, 0) = vtStandStill + 0x10;
        At<uint64>(task, 0x14) = 0; // timer start/duration
        At<int16>(task, 0x20) = 0;  // m_bForever/m_bTillStopped
        At<float>(task, 0x24) = 8.0f; // m_fIdleBlendDelta
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Tail jump through vtable slot 10 in the original:
    // virtual dispatch, not a direct call (TERAMATI).
    return CreateNextSubTask(ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if ((ExtLightForPeds() & 0xFF) != 0)
        return m_pSubTask;
    // Green for peds: subtask dereferenced unchecked
    // (quirk); only bit 0 of its answer is tested.
    if (m_pSubTask->MakeAbortable(ped, 0, nullptr))
        return nullptr;
    return m_pSubTask;
}

void Self::Serialize() {
    // Only the task type is written; m_timer is not
    // serialised (quirk, TERAMATI). GetTaskType is called
    // again for the check and a third time on the error
    // path (TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = GetTaskType();
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 224)
        ExtClassSerializeError(224, GetTaskType());
}
