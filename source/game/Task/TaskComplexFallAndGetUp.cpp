#include "TaskComplexFallAndGetUp.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x54C ped state int (63 = PED_ARRESTED, name from Peds/Ped.h),
// +0x58C flags byte (bit 6 tested; field name BELUM TERBUKTI).
// Inline subtask layouts (their ctors inlined here, byte-equal
// to CTaskSimpleFall 0x644000 / CTaskSimpleGetUp 0x6438AC):
// Fall 0x30: byte +0x10 = 0 (bytes +0x11..0x13 untouched),
// animID +0x14, animGroup +0x18, ptr +0x20 = 0, downTime at
// both +0x28 and +0x2C. GetUp 0x20: int16 +0x10 = 0, ptr
// +0x18 = 0.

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
// tests link with these null instead of stubbing vtables.
extern char vtFall[] asm("_ZTV15CTaskSimpleFall")
    __attribute__((weak));
extern char vtGetUp[] asm("_ZTV16CTaskSimpleGetUp")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexFallAndGetUp;

// Inline CTaskSimpleFall(m_animID, m_animGroup, m_iDownTime).
CTask* MakeFall(const Self* self) {
    void* task = ExtTaskNew(0x30);
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = 0;
    At<int32>(task, 0x14) = self->m_animID;
    At<int32>(task, 0x18) = self->m_animGroup;
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0) = vtFall + 0x10;
    At<int32>(task, 0x28) = self->m_iDownTime;
    At<int32>(task, 0x2C) = self->m_iDownTime;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleGetUp().
CTask* MakeGetUp() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x10) = 0;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtGetUp + 0x10;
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

Self::CTaskComplexFallAndGetUp(AnimationId animID,
                               AssocGroupId animGroup,
                               int32 downTime)
    : m_animID(animID), m_animGroup(animGroup),
      m_iDownTime(downTime) {}

Self::CTaskComplexFallAndGetUp(int32 fallDir, int32 downTime)
    : m_animGroup(static_cast<AssocGroupId>(0)),
      m_iDownTime(downTime) {
    // m_animID deliberately not initialised when fallDir > 3
    // unsigned (quirk, TERAMATI).
    if (static_cast<uint32>(fallDir) <= 3)
        m_animID = static_cast<AnimationId>(fallDir + 24);
}

Self::~CTaskComplexFallAndGetUp() {}

CTask* Self::Clone() const {
    return new Self(m_animID, m_animGroup, m_iDownTime);
}

int32 Self::GetTaskType() const { return 208; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    if (At<int32>(ped, 0x54C) == 63) // PED_ARRESTED
        return false;
    if (At<uint8>(ped, 0x58C) & 0x40)
        return false;
    if (priority == 1)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    if (m_pSubTask->GetTaskType() == 207)
        return false;
    m_iDownTime = 0;
    m_pSubTask->MakeAbortable(ped, priority, event);
    // Result discarded: always false on this path (quirk,
    // TERAMATI).
    return false;
}

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // No null check on the subtask (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 207)
        return MakeGetUp();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return MakeFall(this);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type) {
    if (type == 205)
        return MakeGetUp();
    if (type == 207)
        return MakeFall(this);
    return nullptr;
}

void Self::SetDownTime(int32 downTime) {
    m_iDownTime = downTime;
    // No null check on the subtask (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 207) {
        At<int32>(m_pSubTask, 0x28) = m_iDownTime;
        At<int32>(m_pSubTask, 0x2C) = m_iDownTime;
    }
}

bool Self::IsFalling() const {
    return m_pSubTask && m_pSubTask->GetTaskType() == 207;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 208) {
        ExtClassSerializeError(208, GetTaskType());
        return;
    }
    SaveValue<int32>(m_animID);
    SaveValue<int32>(m_animGroup);
    SaveValue<int32>(m_iDownTime);
}

CTask* Self::CreateTask() {
    const int32 animID = LoadValue<int32>();
    const int32 animGroup = LoadValue<int32>();
    const int32 downTime = LoadValue<int32>();
    return new Self(static_cast<AnimationId>(animID),
                    static_cast<AssocGroupId>(animGroup), downTime);
}
