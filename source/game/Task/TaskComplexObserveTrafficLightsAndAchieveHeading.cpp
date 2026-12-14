#include "TaskComplexObserveTrafficLightsAndAchieveHeading.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Inline
// CTaskComplexObserveTrafficLights subtask (size 0x28, its
// ctor at 0x5F2654): CTaskComplex base, +0x18 pointer = 0,
// +0x20 int16 = 0, bytes 0x22..0x27 untouched (field names
// BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtAchieveHeadingCtor(void* self, float heading, float rate,
                           float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtObserveTrafficLights[]
    asm("_ZTV32CTaskComplexObserveTrafficLights")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexObserveTrafficLightsAndAchieveHeading;

CTask* MakeAchieveHeading(float heading) {
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, headingChangeRateFrac,
                          headingTolerance);
    return static_cast<CTask*>(task);
}

CTask* MakeObserveTrafficLights() {
    void* task = ExtTaskNew(0x28);
    ExtTaskComplexCtor(task);
    At<int16>(task, 0x20) = 0;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtObserveTrafficLights + 0x10;
    return static_cast<CTask*>(task);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

Self::CTaskComplexObserveTrafficLightsAndAchieveHeading(
    int32 time, float heading) {
    m_iTime = time;
    m_fHeading = heading;
}

Self::~CTaskComplexObserveTrafficLightsAndAchieveHeading() {}

CTask* Self::Clone() const {
    return new Self(m_iTime, m_fHeading);
}

int32 Self::GetTaskType() const { return 225; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Only priorities 1..2 reach the subtask, which is
    // dereferenced unchecked (quirk, TERAMATI).
    if (static_cast<uint32>(priority - 1) > 1)
        return false;
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateSubTask(int32 type) const {
    if (type == 224)
        return MakeObserveTrafficLights();
    if (type == 902)
        return MakeAchieveHeading(m_fHeading);
    return nullptr;
}

CTask* Self::CreateNextSubTask(CPed*) {
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 902)
        return MakeObserveTrafficLights();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed*) {
    return MakeAchieveHeading(m_fHeading);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 225) {
        ExtClassSerializeError(225, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iTime);
    SaveValue<float>(m_fHeading);
}

CTask* Self::CreateTask() {
    const int32 time = LoadValue<int32>();
    const float heading = LoadValue<float>();
    return new Self(time, heading);
}
