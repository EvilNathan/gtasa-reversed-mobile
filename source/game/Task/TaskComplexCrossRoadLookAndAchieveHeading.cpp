#include "TaskComplexCrossRoadLookAndAchieveHeading.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field: +0x630
// motion anim group (name INFERENSI from Peds/Ped.h).
// CreateFirstSubTask/CreateNextSubTask inline the
// CreateSubTask bodies in the original; calling it here is
// observably identical.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtAchieveHeadingCtor(void* self, float heading, float rate,
                           float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool looped)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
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
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexCrossRoadLookAndAchieveHeading;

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

Self::CTaskComplexCrossRoadLookAndAchieveHeading(
    int32 lookDirection, float heading)
    : m_iLookDirection(lookDirection), m_fHeading(heading) {}

Self::~CTaskComplexCrossRoadLookAndAchieveHeading() = default;

CTask* Self::Clone() const {
    return new Self(m_iLookDirection, m_fHeading);
}

int32 Self::GetTaskType() const { return 227; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Only priorities 1 and 2 forward to the subtask, which is
    // dereferenced unchecked (quirk, TERAMATI).
    if (priority == 1 || priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    if (type == 400) {
        void* task = ExtTaskNew(0x30);
        ExtRunAnimCtor(task, At<int32>(ped, 0x630), 4, 4.0f,
                       false);
        return static_cast<CTask*>(task);
    }
    if (type == 902) {
        void* task = ExtTaskNew(0x20);
        ExtAchieveHeadingCtor(task, m_fHeading,
                              headingChangeRateFrac,
                              headingTolerance);
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 902)
        return CreateSubTask(400, ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    return CreateSubTask(902, ped);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 227) {
        ExtClassSerializeError(227, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iLookDirection);
    SaveValue<float>(m_fHeading);
}

CTask* Self::CreateTask() {
    const int32 lookDirection = LoadValue<int32>();
    const float heading = LoadValue<float>();
    return new Self(lookDirection, heading);
}
