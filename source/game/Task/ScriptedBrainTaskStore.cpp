#include "ScriptedBrainTaskStore.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Task deletion is the
// deleting destructor, vtable slot 1 (vtable +0x08), i.e.
// `delete task`. The ped reference is registered/cleaned up
// through CEntity methods on the ped (PLT targets resolved
// from the jump-slot relocations: RegisterReference
// 0x4F3B58, CleanUpOldReference 0x4F3E0C). m_name is never
// read or written by any of the 4 symbols (TERAMATI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
} // extern "C"

using Entry = CScriptedBrainTaskStoreEntry;

} // namespace

Entry CScriptedBrainTaskStore::ms_entries
    [MAX_SCRIPTED_BRAIN_STORE_SIZE];

void CScriptedBrainTaskStore::Clear(CTask* task) {
    for (Entry& entry : ms_entries) {
        if (entry.m_pTask == task) {
            if (entry.m_pTask)
                delete entry.m_pTask;
            // m_pPed re-read after the delete, which may
            // have mutated the entry (quirk, TERAMATI).
            CPed* ped = entry.m_pPed;
            entry.m_pTask = nullptr;
            if (ped) {
                ExtCleanUpOldReference(
                    ped,
                    reinterpret_cast<void**>(&entry.m_pPed));
                entry.m_pPed = nullptr;
            }
            return;
        }
    }
}

void CScriptedBrainTaskStore::Clear(CPed* pedArg) {
    for (Entry& entry : ms_entries) {
        if (entry.m_pPed == pedArg) {
            if (entry.m_pTask)
                delete entry.m_pTask;
            // m_pPed re-read after the delete, which may
            // have mutated the entry (quirk, TERAMATI).
            CPed* ped = entry.m_pPed;
            entry.m_pTask = nullptr;
            if (ped) {
                ExtCleanUpOldReference(
                    ped,
                    reinterpret_cast<void**>(&entry.m_pPed));
                entry.m_pPed = nullptr;
            }
            return;
        }
    }
}

CTask* CScriptedBrainTaskStore::SetTask(CPed* ped,
                                        CTask* task) {
    int32 firstFree = -1;
    for (int32 i = 0; i < MAX_SCRIPTED_BRAIN_STORE_SIZE; ++i) {
        Entry& entry = ms_entries[i];
        if (entry.m_pPed == ped) {
            if (entry.m_pTask)
                delete entry.m_pTask;
            entry.m_pTask = task;
            return task;
        }
        if (!entry.m_pPed && firstFree == -1)
            firstFree = i;
    }
    if (firstFree == -1) {
        if (task)
            delete task;
        return nullptr;
    }
    Entry& entry = ms_entries[firstFree];
    entry.m_pPed = ped;
    ExtRegisterReference(
        ped, reinterpret_cast<void**>(&entry.m_pPed));
    // Old task is read after registering (TERAMATI), so a
    // stale task in a free entry is deleted here.
    if (entry.m_pTask)
        delete entry.m_pTask;
    entry.m_pTask = task;
    return task;
}

CTask* CScriptedBrainTaskStore::GetTask(const CPed* ped) {
    for (const Entry& entry : ms_entries) {
        if (entry.m_pPed == ped)
            return entry.m_pTask;
    }
    return nullptr;
}
