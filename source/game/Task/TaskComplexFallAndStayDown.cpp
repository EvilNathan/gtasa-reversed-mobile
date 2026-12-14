#include "TaskComplexFallAndStayDown.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Inline subtask layout
// (its ctor inlined here): CTaskSimpleFall 0x30: byte +0x10 = 0
// (bytes +0x11..0x13 and +0x1C..0x1F untouched), animID +0x14,
// animGroup +0x18, ptr +0x20 = 0, down-time 99999999 at both
// +0x28 and +0x2C (single 64-bit store 0x05F5E0FF05F5E0FF).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtFall[] asm("_ZTV15CTaskSimpleFall")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

using Self = CTaskComplexFallAndStayDown;

// Inline CTaskSimpleFall(m_animID, m_animGroup, 99999999).
CTask* MakeFall(const Self* self) {
    void* task = ExtTaskNew(0x30);
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = 0;
    At<int32>(task, 0x14) = self->m_animID;
    At<int32>(task, 0x18) = self->m_animGroup;
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0) = vtFall + 0x10;
    At<int32>(task, 0x28) = 99999999;
    At<int32>(task, 0x2C) = 99999999;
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

Self::CTaskComplexFallAndStayDown(AnimationId animID,
                                  AssocGroupId animGroup)
    : m_animID(animID), m_animGroup(animGroup) {}

Self::CTaskComplexFallAndStayDown(int32 fallDir)
    : m_animGroup(static_cast<AssocGroupId>(0)) {
    // m_animID deliberately not initialised when fallDir > 3
    // unsigned (quirk, TERAMATI).
    if (static_cast<uint32>(fallDir) <= 3)
        m_animID = static_cast<AnimationId>(fallDir + 24);
}

Self::~CTaskComplexFallAndStayDown() {}

CTask* Self::Clone() const {
    return new Self(m_animID, m_animGroup);
}

int32 Self::GetTaskType() const { return 209; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // No null check on the subtask and no ped-state checks
    // (unlike CTaskComplexFallAndGetUp; TERAMATI).
    if (priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    if (m_pSubTask->GetTaskType() == 207)
        return false;
    if (priority == 1)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    m_pSubTask->MakeAbortable(ped, priority, event);
    // Result discarded: always false on this path (quirk,
    // TERAMATI).
    return false;
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // GetTaskType() result discarded; always nullptr, and no
    // null check on the subtask (quirk, TERAMATI).
    m_pSubTask->GetTaskType();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return MakeFall(this);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type) {
    if (type == 207)
        return MakeFall(this);
    return nullptr;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 209) {
        ExtClassSerializeError(209, GetTaskType());
        return;
    }
    SaveValue<int32>(m_animID);
    SaveValue<int32>(m_animGroup);
}

CTask* Self::CreateTask() {
    const int32 animID = LoadValue<int32>();
    const int32 animGroup = LoadValue<int32>();
    return new Self(static_cast<AnimationId>(animID),
                    static_cast<AssocGroupId>(animGroup));
}
