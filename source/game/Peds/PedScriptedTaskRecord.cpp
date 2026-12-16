#include "PedScriptedTaskRecord.h"

#include "Ped.h" // canonical CPed (m_pPedIntelligence +0x538)

#include <cstddef>
#include <cstdlib>
#include <cstring>

// Bodies from the arm64 disassembly (see header). Status:
// reversed, NOT verified on device. Externals carry their
// original mangled names via asm labels; the canonical headers
// for several of them cannot be included together here
// (Events/EventScriptCommand.h duplicates CTask, Peds/Ped.h
// carries a stand-in CPedIntelligence, ...), so fields are
// reached by DWARF offset: CPedIntelligence task manager +0x08
// (primary slots at +0x08..+0x28), event group +0xC8;
// CPedGroup intelligence +0x60; CEventScriptCommand task +0x18.

extern bool ext_HasEvent(const void* eventGroup, const void* event)
    asm("_ZNK11CEventGroup8HasEventEPK6CEvent"); // 0x440D18
extern CTask* ext_GetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
extern bool ext_HasTaskSecondary(const void* taskManager,
                                 const CTask* task)
    asm("_ZNK12CTaskManager16HasTaskSecondaryEPK5CTask"); // 0x64E6E0
extern void* ext_GetPedsGroup(const CPed* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed"); // 0x5AE408
extern CTask* ext_GetTaskScriptCommand(const void* intelligence,
                                       CPed* ped)
    asm("_ZNK21CPedGroupIntelligence20GetTaskScriptCommandEP4CPed"); // 0x5AD844
extern CTask* ext_ScriptedBrainGetTask(const CPed* ped)
    asm("_ZN23CScriptedBrainTaskStore7GetTaskEPK4CPed"); // 0x5F955C
extern int32 ext_GetPedRef(CPed* ped)
    asm("_ZN6CPools9GetPedRefEP4CPed"); // 0x4F2340
extern CPed* ext_GetPed(int32 ref) asm("_ZN6CPools6GetPedEi"); // 0x4F2378
extern void ext_SaveDataToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi"); // 0x575490
extern void ext_LoadDataFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi"); // 0x575588
extern void ext_EventScriptCommandCtor(void* event,
                                       int32 scriptCommand,
                                       CTask* task, bool force)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb"); // 0x449974
extern void ext_EventScriptCommandDtor(void* event)
    asm("_ZN19CEventScriptCommandD1Ev"); // 0x4499A0
extern uint8 ext_UseDataFence asm("UseDataFence"); // 0xC88608
extern int32 ext_currentSaveFenceCount
    asm("currentSaveFenceCount");                  // 0xC88610
extern uint16 ext_DataFence asm("DataFence");      // 0x88BDBE

CPedScriptedTaskRecordData
    CPedScriptedTaskRecord::ms_scriptedTasks[128];

namespace {

constexpr int32 kNumRecords = 128;

// Save helpers, inlined in the original (TERAMATI, same shape
// as Core/Pools.cpp): every value is heap-copied through
// malloc/free, and a data fence (uint16)(count + DataFence)
// precedes it when UseDataFence is set, with fence handling
// suppressed inside the fence write itself.
void SaveBlock(const void* data, int32 size) {
    void* copy = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(copy, data, static_cast<std::size_t>(size));
    ext_SaveDataToWorkBuffer(copy, size);
    std::free(copy);
}

void SaveFence() {
    uint8 useFence = ext_UseDataFence;
    if (!useFence)
        return;
    uint16 value = static_cast<uint16>(ext_currentSaveFenceCount +
                                       ext_DataFence);
    ext_currentSaveFenceCount += 1;
    ext_UseDataFence = 0;
    SaveBlock(&value, 2);
    ext_UseDataFence = useFence;
}

void SaveValue(int32 value) {
    SaveFence();
    SaveBlock(&value, 4);
}

void LoadFence() {
    uint8 useFence = ext_UseDataFence;
    if (!useFence)
        return;
    uint16 value;
    ext_UseDataFence = 0;
    ext_LoadDataFromWorkBuffer(&value, 2);
    ext_UseDataFence = useFence;
}

int32 LoadValue() {
    LoadFence();
    int32 value;
    ext_LoadDataFromWorkBuffer(&value, 4);
    return value;
}

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

} // namespace

// 0x57B57C — per record: vacant (event/task/ped all null)
// writes only -1; otherwise script command, status, ped ref
// (-1 when no ped) and the event type (-1 when no event),
// serializing the event's task when the type is 32. The
// record's own task pointer is never written (quirk TERAMATI);
// the event task is dereferenced without a null check.
void CPedScriptedTaskRecord::Save() {
    for (auto& record : ms_scriptedTasks) {
        if (!record.m_pEvent && !record.m_pTask && !record.m_pPed) {
            SaveValue(-1);
            continue;
        }
        SaveValue(record.m_iScriptCommand);
        SaveValue(record.m_iStatus);
        SaveValue(record.m_pPed ? ext_GetPedRef(record.m_pPed) : -1);
        if (!record.m_pEvent) {
            SaveValue(-1);
            continue;
        }
        // Virtual slot 2 = GetEventType (TERAMATI slot, name
        // from Events/Event.h).
        using GetEventType = int32 (*)(const void*);
        auto* vtable = At<GetEventType*>(record.m_pEvent, 0);
        const int32 eventType = vtable[2](record.m_pEvent);
        SaveValue(eventType);
        if (eventType == 32)
            At<CTask*>(record.m_pEvent, 0x18)->Serialize();
    }
}

// 0x57C4E4 — every record is flushed first. A -1 script
// command leaves it vacant; otherwise status and ped are
// restored (ped NOT reference-registered, quirk TERAMATI) and
// a type-32 event is constructed on the stack from
// CTask::CreateTask() with script command 3 and immediately
// destroyed, never stored in the record (quirk TERAMATI).
void CPedScriptedTaskRecord::Load() {
    for (auto& record : ms_scriptedTasks) {
        record.Flush();
        const int32 scriptCommand = LoadValue();
        if (scriptCommand == -1)
            continue;
        record.m_iScriptCommand = scriptCommand;
        record.m_iStatus = LoadValue();
        const int32 pedRef = LoadValue();
        record.m_pPed = pedRef == -1 ? nullptr : ext_GetPed(pedRef);
        if (LoadValue() == 32) {
            CTask* task = CTask::CreateTask();
            alignas(8) uint8 event[0x28]; // sizeof CEventScriptCommand
            ext_EventScriptCommandCtor(event, 3, task, false);
            ext_EventScriptCommandDtor(event);
        }
    }
}

// 0x5BFFD0
int32 CPedScriptedTaskRecord::GetVacantSlot() {
    for (int32 i = 0; i < kNumRecords; ++i) {
        const auto& record = ms_scriptedTasks[i];
        if (!record.m_pEvent && !record.m_pTask && !record.m_pPed)
            return i;
    }
    return -1;
}

// 0x5C0018
CPedScriptedTaskRecordData*
CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(
    CEventScriptCommand* event) {
    for (auto& record : ms_scriptedTasks)
        if (record.m_pEvent == event)
            return &record;
    return nullptr;
}

// 0x5C004C
CPedScriptedTaskRecordData*
CPedScriptedTaskRecord::GetRecordAssociatedWithTask(CTask* task) {
    for (auto& record : ms_scriptedTasks)
        if (record.m_pTask == task)
            return &record;
    return nullptr;
}

// 0x5C0080 — vacant records are skipped; a record with no ped
// is flushed. Event records get status 0 and survive only
// while the ped's event group still has the event. Task
// records: group (4) and attractor (5) tasks survive only
// while their store still returns the same task; other tasks
// get status 1 when active, 2 when in another primary slot,
// 6 when secondary, and are flushed otherwise. The primary
// scan is the original's unrolled quirk (TERAMATI): slot 1 is
// only compared when slot 0 is empty, slot 2 only when slots
// 0 and 1 are both empty; slots 3 and 4 are always compared.
// A ped with neither event nor task is left untouched.
void CPedScriptedTaskRecord::Process() {
    for (auto& record : ms_scriptedTasks) {
        if (!record.m_pEvent && !record.m_pTask && !record.m_pPed)
            continue;
        CPed* ped = record.m_pPed;
        if (!ped) {
            record.Flush();
            continue;
        }
        if (record.m_pEvent) {
            record.m_iStatus = 0;
            void* eventGroup =
                static_cast<char*>(static_cast<void*>(
                    ped->m_pPedIntelligence)) +
                0xC8;
            if (!ext_HasEvent(eventGroup, record.m_pEvent))
                record.Flush();
            continue;
        }
        CTask* task = record.m_pTask;
        if (!task)
            continue;
        if (record.m_iStatus == 4) {
            void* group = ext_GetPedsGroup(ped);
            if (!group ||
                ext_GetTaskScriptCommand(
                    static_cast<char*>(group) + 0x60, ped) != task)
                record.Flush();
            continue;
        }
        if (record.m_iStatus == 5) {
            if (ext_ScriptedBrainGetTask(ped) != task)
                record.Flush();
            continue;
        }
        void* intelligence = ped->m_pPedIntelligence;
        void* taskManager = static_cast<char*>(intelligence) + 0x8;
        if (ext_GetActiveTask(taskManager) == task) {
            record.m_iStatus = 1;
            continue;
        }
        auto* primary = reinterpret_cast<CTask**>(taskManager);
        bool found;
        if (primary[0])
            found = primary[0] == task;
        else if (primary[1])
            found = primary[1] == task;
        else
            found = primary[2] == task;
        if (!found)
            found = primary[3] == task || primary[4] == task;
        if (found)
            record.m_iStatus = 2;
        else if (ext_HasTaskSecondary(taskManager, task))
            record.m_iStatus = 6;
        else
            record.Flush();
    }
}

// 0x5C0204
int32 CPedScriptedTaskRecord::GetStatus(const CPed* ped,
                                        int32 scriptCommand) {
    for (const auto& record : ms_scriptedTasks) {
        if (scriptCommand != -1 &&
            record.m_iScriptCommand != scriptCommand)
            continue;
        if (record.m_pPed == ped)
            return record.m_iStatus;
    }
    return -1;
}

// 0x5C0254
bool CPedScriptedTaskRecord::GetStatus(const CPed* ped) {
    for (const auto& record : ms_scriptedTasks)
        if (record.m_pPed == ped)
            return true;
    return false;
}
