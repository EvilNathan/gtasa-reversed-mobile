#include "TaskComplexUseScriptedBrain.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Event access: vtable
// slot 2 is GetEventType (32 = CEventScriptCommand, whose
// m_pTask sits at +0x18; both cross-checked against the
// already-reversed EventScriptCommand.h). Inline
// CTaskSimplePause: size 0x20, +0x10..0x17 = 0, +0x18/+0x19
// = 0, duration +0x1C = 2000 (field names INFERENSI); bytes
// +0x1A..0x1B untouched. No subtask null checks anywhere
// (quirk, TERAMATI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable,
// so the pause vtable pointer reads as 0x10 there.
extern char vtSimplePause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
} // extern "C"

// CScriptedBrainTaskStoreEntry (DWARF TaskBasic.h:3361,
// size 0x18) and CScriptedBrainTaskStore::ms_entries[48]
// (TaskBasic.h:3407, 0xC9E790). Layout only; the store's own
// methods are not reversed here and were inlined at the use
// sites in this class (TERAMATI).
struct StoreEntry {
    void* m_pPed;   // 0x00
    char m_name[8]; // 0x08
    CTask* m_pTask; // 0x10
};
VALIDATE_SIZE(StoreEntry, 0x18);
VALIDATE_OFFSET(StoreEntry, m_pPed, 0x0);
VALIDATE_OFFSET(StoreEntry, m_name, 0x8);
VALIDATE_OFFSET(StoreEntry, m_pTask, 0x10);

extern "C" {
extern StoreEntry storeEntries[48]
    asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

constexpr int32 kTaskType = 1800;
constexpr int32 kFinishedSubTaskType = 1801;
constexpr int32 kPauseDuration = 2000;
constexpr int32 kScriptCommandEventType = 32;
constexpr int32 kAbortScriptTaskType = 233;

// Inlined CScriptedBrainTaskStore::Clear(CTask*): only the
// first entry holding task is cleared, and the task is
// deleted (vtable slot 1) only when found in the store — a
// task that is not stored is left alive (quirk, TERAMATI).
// The entry's ped reference is cleaned up after the delete.
void ClearStoredTask(CTask* task) {
    if (!task)
        return;
    for (StoreEntry& entry : storeEntries) {
        if (entry.m_pTask != task)
            continue;
        delete task;
        entry.m_pTask = nullptr;
        if (entry.m_pPed) {
            ExtCleanUpOldReference(entry.m_pPed, &entry.m_pPed);
            entry.m_pPed = nullptr;
        }
        return;
    }
}

// Inlined CScriptedBrainTaskStore::GetTask(const CPed*):
// the first entry for ped wins, even when its task is null
// (TERAMATI); nullptr also when no entry matches.
CTask* GetStoredTask(const CPed* ped) {
    for (const StoreEntry& entry : storeEntries) {
        if (entry.m_pPed == ped)
            return entry.m_pTask;
    }
    return nullptr;
}

CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<uint64>(task, 0x10) = 0;
    At<int32>(task, 0x1C) = kPauseDuration;
    At<void*>(task, 0) = vtSimplePause + 0x10;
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

} // namespace

using Self = CTaskComplexUseScriptedBrain;

Self::CTaskComplexUseScriptedBrain(const char* name)
    : m_bIsAborting(false), m_pTaskBeingPerformed(nullptr) {
    std::strcpy(m_name, name);
}

Self::~CTaskComplexUseScriptedBrain() {
    // A performed task missing from the store is not deleted,
    // only forgotten (quirk, TERAMATI).
    ClearStoredTask(m_pTaskBeingPerformed);
    m_pTaskBeingPerformed = nullptr;
}

CTask* Self::Clone() const { return new Self(m_name); }

int32 Self::GetTaskType() const { return kTaskType; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (event) {
        const void* const* vtable = At<const void* const*>(event, 0);
        const auto getEventType = reinterpret_cast<int32 (*)(
            const void*)>(const_cast<void*>(vtable[2]));
        if (getEventType(event) == kScriptCommandEventType) {
            CTask* task = At<CTask*>(event, 0x18);
            if (task && task->GetTaskType() == kAbortScriptTaskType) {
                m_bIsAborting = true;
                return false;
            }
        }
    }
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    ClearStoredTask(m_pTaskBeingPerformed);
    m_pTaskBeingPerformed = nullptr;
    if (m_pSubTask->GetTaskType() == kFinishedSubTaskType)
        return nullptr;
    m_pTaskBeingPerformed = GetStoredTask(ped);
    if (m_pTaskBeingPerformed)
        return m_pTaskBeingPerformed->Clone();
    return MakePause();
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Any previous m_pTaskBeingPerformed is overwritten
    // without being cleared (quirk, TERAMATI).
    m_pTaskBeingPerformed = GetStoredTask(ped);
    if (m_pTaskBeingPerformed)
        return m_pTaskBeingPerformed->Clone();
    return MakePause();
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* task = GetStoredTask(ped);
    if (task != m_pTaskBeingPerformed) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            m_pTaskBeingPerformed = task;
            if (task)
                return task->Clone();
            return nullptr;
        }
        return m_pSubTask;
    }
    return m_pSubTask;
}

void Self::Serialize() {
    // GetTaskType goes through the vtable on every call
    // (TERAMATI): once for the saved value, once for the
    // check, and a third time for the error report. The name
    // is saved in place, all 8 bytes, no malloc copy.
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != kTaskType) {
        ExtClassSerializeError(kTaskType, GetTaskType());
        return;
    }
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(m_name, 8);
}
