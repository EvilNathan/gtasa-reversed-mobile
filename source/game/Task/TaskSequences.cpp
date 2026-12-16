#include "TaskSequences.h"

#include "../Core/GenericGameStorage.h" // _Save/_LoadDataFromWorkBuffer
#include "../Scripts/TheScripts.h"      // ScriptSequenceTaskArray

#include <cstdlib>
#include <cstring>

// See header. All addresses/offsets TERAMATI from the arm64
// disassembly of the locked build. Externals: malloc/memcpy/free
// (libc), CGenericGameStorage::_SaveDataToWorkBuffer (0x575490) /
// _LoadDataFromWorkBuffer (0x575588), CTask::CreateTask
// (0x577A3C), CTaskComplexSequence::Flush (0x5F4DC8) and the
// CTaskComplexSequence ctor/dtor for the static array, plus the
// CTheScripts::ScriptSequenceTaskArray data (0x9FFE42). Virtual
// calls on subtasks go through the vtable slots the original
// used: D0 delete (slot 1), GetTaskType (slot 5), Serialize
// (slot 8).

// CTask::CreateTask is declared in Task/Task.h, which cannot be
// included here (its CTask redefines the TaskAttack.h copy this
// TU gets via TaskComplexSequence.h), so reach it by asm label.
// It reads the task type id (and payload) from the save work
// buffer itself; Load() below has already consumed the separate
// type int Save() wrote before Serialize() wrote its own copy.
// (File scope, not an anonymous namespace: an asm-labelled
// declaration there gets internal linkage and never binds.)
extern CTask* CTask_CreateTask() asm("_ZN5CTask10CreateTaskEv");

bool CTaskSequences::ms_bIsOpened[64];                   // 0xC9CB50
CTaskComplexSequence CTaskSequences::ms_taskSequence[64]; // 0xC9CB90
int32 CTaskSequences::ms_iActiveSequence = -1;            // 0x88CD98

// 0x5F5154
void CTaskSequences::Save() {
    // Quirk (TERAMATI): the script-sequence array is copied to a
    // fresh malloc(0x100) block and saved from there, and every
    // subtask type int likewise goes through its own
    // malloc(4)/free pair instead of a stack variable. A failed
    // malloc is dereferenced unchecked, exactly like the
    // original.
    void* scriptSequences = std::malloc(0x100);
    std::memcpy(scriptSequences, CTheScripts::ScriptSequenceTaskArray,
                0x100);
    CGenericGameStorage::_SaveDataToWorkBuffer(scriptSequences, 0x100);
    std::free(scriptSequences);

    CGenericGameStorage::_SaveDataToWorkBuffer(ms_bIsOpened, 0x40);

    for (CTaskComplexSequence& sequence : ms_taskSequence) {
        for (CTask* task : sequence.m_tasks) {
            if (task) {
                const int32 type = task->GetTaskType(); // slot 5
                void* buffer = std::malloc(4);
                *static_cast<int32*>(buffer) = type;
                CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 4);
                std::free(buffer);
                task->Serialize(); // slot 8
            } else {
                void* buffer = std::malloc(4);
                *static_cast<int32*>(buffer) = -1;
                CGenericGameStorage::_SaveDataToWorkBuffer(buffer, 4);
                std::free(buffer);
            }
        }
    }
}

// 0x5F5268
void CTaskSequences::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        CTheScripts::ScriptSequenceTaskArray, 0x100);
    CGenericGameStorage::_LoadDataFromWorkBuffer(ms_bIsOpened, 0x40);

    for (CTaskComplexSequence& sequence : ms_taskSequence) {
        for (CTask*& slot : sequence.m_tasks) {
            int32 type = 0;
            CGenericGameStorage::_LoadDataFromWorkBuffer(&type, 4);
            if (type == -1)
                continue; // empty slot: old subtask kept (quirk)
            CTask* task = CTask_CreateTask();
            if (!task)
                continue; // old subtask kept (quirk)
            if (slot)
                delete slot; // vtable D0 (slot 1)
            slot = task;
        }
    }
}

// 0x5F5320
void CTaskSequences::Init() {
    ms_iActiveSequence = -1;
    for (int32 i = 0; i < 64; ++i) {
        ms_bIsOpened[i] = false;
        ms_taskSequence[i].Flush();
    }
}

// 0x5F5380. Identical to Init except ms_iActiveSequence is not
// reset (quirk, TERAMATI).
void CTaskSequences::CleanUpForShutdown() {
    for (int32 i = 0; i < 64; ++i) {
        ms_bIsOpened[i] = false;
        ms_taskSequence[i].Flush();
    }
}

// 0x5F53D0
int32 CTaskSequences::GetAvailableSlot(uint8 bIsMission) {
    const int32 first = bIsMission ? 32 : 0;
    const int32 last = bIsMission ? 64 : 32;
    for (int32 i = first; i < last; ++i) {
        if (!ms_bIsOpened[i] && !ms_taskSequence[i].m_tasks[0])
            return i;
    }
    return -1;
}
