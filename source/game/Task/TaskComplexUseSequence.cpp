#include "TaskComplexUseSequence.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly of the locked build. Externals reached by asm
// label with their original mangled names: the 64-entry
// CTaskSequences::ms_taskSequence array (0xC9CB90), the
// save/load work-buffer helpers and UseDataFence (same pattern
// as TaskComplexFollowNodeRoute.cpp). CTaskComplex base
// ctor/dtor and CTask::operator new/delete are declared in
// TaskAttack.h/TaskComplexFollowNodeRoute.h. Virtual calls on
// subtasks/event go through the slots the original used:
// Clone 2, GetTaskType 5, MakeAbortable 7, event GetEventType
// 2 (byte offset 0x10 in the event vtable).

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// CTaskComplexSequence[64], stride 0x70 (TERAMATI).
extern CTaskComplexSequence msTaskSequence[64]
    asm("_ZN14CTaskSequences15ms_taskSequenceE");
} // extern "C"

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

// Drop one reference on ms_taskSequence[id]; when the last
// reference goes and the sequence may be emptied, clear the
// flag first, then Flush() it (order TERAMATI). No bounds or
// id == -1 check here — callers differ on that (quirk).
void ReleaseSequence(int32 id) {
    CTaskComplexSequence& seq = msTaskSequence[id];
    if (--seq.m_iRefCount == 0 && seq.m_bCanBeEmptied) {
        seq.m_bCanBeEmptied = false;
        seq.Flush();
    }
}

} // namespace

CTaskComplexUseSequence::CTaskComplexUseSequence(int32 id)
    : m_id(id), m_iProgress1(0), m_iProgress2(-1),
      m_iRepeatProgress(0) {
    // No m_id == -1 check (quirk, TERAMATI).
    ++msTaskSequence[m_id].m_iRefCount;
}

CTaskComplexUseSequence::~CTaskComplexUseSequence() {
    if (m_id != -1)
        ReleaseSequence(m_id);
}

CTask* CTaskComplexUseSequence::Clone() const {
    auto* clone = new CTaskComplexUseSequence(m_id);
    clone->m_iProgress1 = m_iProgress1;
    clone->m_iProgress2 = m_iProgress2;
    // m_iRepeatProgress stays at the ctor's 0 (quirk, TERAMATI).
    return clone;
}

int32 CTaskComplexUseSequence::GetTaskType() const { return 275; }

bool CTaskComplexUseSequence::MakeAbortable(CPed* ped,
                                            int32 priority,
                                            const CEvent* event) {
    const bool result = m_pSubTask->MakeAbortable(ped, priority,
                                                  event);
    if (event && result) {
        // Event vtable slot 2 = GetEventType (TERAMATI offset).
        using GetEventTypeFn = int32 (*)(const CEvent*);
        const auto* vtable =
            *reinterpret_cast<GetEventTypeFn* const*>(event);
        const uint8* bytes =
            reinterpret_cast<const uint8*>(event);
        // Type 9 = CEventDamage (INFERENSI); the two flag bytes
        // at +0x48/+0x0D are read raw like the original.
        if (vtable[2](event) == 9 && bytes[0x48] && bytes[0x0D]) {
            ReleaseSequence(m_id); // no -1 check (quirk)
            m_id = -1;
        }
    }
    return result;
}

CTask* CTaskComplexUseSequence::CreateNextSubTask(CPed* /*ped*/) {
    if (m_id == -1)
        return nullptr;
    CTaskComplexSequence& seq = msTaskSequence[m_id];
    const int32 repeatMode = seq.m_iRepeatMode;
    ++m_iProgress1;
    if (repeatMode == CTaskComplexSequence::REPEAT_NOT) {
        if (m_iProgress1 == CTaskComplexSequence::MAX_SEQUENCE_SIZE)
            return nullptr;
        CTask* task = seq.m_tasks[m_iProgress1];
        return task ? task->Clone() : nullptr;
    }
    if (m_iProgress1 == CTaskComplexSequence::MAX_SEQUENCE_SIZE ||
        !seq.m_tasks[m_iProgress1]) {
        m_iProgress1 = 0;
        ++m_iRepeatProgress;
    }
    if (repeatMode != CTaskComplexSequence::REPEAT_FOREVER &&
        m_iRepeatProgress == repeatMode)
        return nullptr;
    // No null check on the cloned slot (quirk, TERAMATI).
    return seq.m_tasks[m_iProgress1]->Clone();
}

CTask* CTaskComplexUseSequence::CreateFirstSubTask(CPed* /*ped*/) {
    if (m_id == -1)
        return nullptr;
    CTask* prototype =
        msTaskSequence[m_id].m_tasks[m_iProgress1];
    if (!prototype)
        return nullptr;
    CTask* task = prototype->Clone();
    if (task && m_iProgress2 != -1 && task->GetTaskType() == 275) {
        // Nested use-sequence inherits m_iProgress2 as its
        // progress1 and starts with no progress2 of its own.
        auto* nested = static_cast<CTaskComplexUseSequence*>(task);
        nested->m_iProgress1 = m_iProgress2;
        nested->m_iProgress2 = -1;
    }
    return task;
}

CTask* CTaskComplexUseSequence::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

void CTaskComplexUseSequence::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 275) {
        ExtClassSerializeError(275, GetTaskType());
        return;
    }
    SaveValue<int32>(m_id);
    SaveValue<int32>(m_iProgress1);
    SaveValue<int32>(m_iProgress2);
    // m_iRepeatProgress is not saved (quirk, TERAMATI).
}

CTask* CTaskComplexUseSequence::CreateTask() {
    const int32 id = LoadValue<int32>();
    const int32 progress1 = LoadValue<int32>();
    const int32 progress2 = LoadValue<int32>();
    auto* task = new CTaskComplexUseSequence(id);
    task->m_iProgress1 = progress1;
    task->m_iProgress2 = progress2;
    return task;
}
