// AEMP3BankLoaderFree — see AEMP3BankLoaderFree.h.
// Reimplemented from the arm64 disassembly at
// 0x337648..0x3379A4. Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked.

#include "AEMP3BankLoaderFree.h"

// --- Externals (original mangled names; not reversed
// here) ---
void OS_MutexObtain(void* mutex);   // 0x31B5A0
void OS_MutexRelease(void* mutex);  // 0x31B5B4
void OS_SemaphorePost(void* sem);   // 0x321EFC
void OS_SemaphoreWait(void* sem);   // 0x321F00
void OS_ThreadSleep(int ms);        // 0x31FE08

// LoadTask::Load (0x3388E0, reversed in HUD/LoadTask.cpp);
// AEMP3BankLoader.h declares no LoadTask methods, so the
// call goes through the same asm-label pattern as
// HUD/LoadTask.h. Dedupe when the canonical header gains
// the member declaration.
void LoadTask_Load(LoadTask* self)
    asm("_ZN8LoadTask4LoadEv");

// TU global (DWARF AEMP3BankLoader.cpp:266, 0x85DCE8);
// .data initial value 1 (TERAMATI).
int SkipBankLoader = 1;

// 0x337648. Bare `ret`: no byte is swapped.
template <>
void SwapEndianness<WaveHeader>(WaveHeader*) {}

// 0x33764C. Append under the mutex, post after releasing
// it (TERAMATI ordering; the post is a tail call).
void AddLoaderTask(LoadTask* task) {
    OS_MutexObtain(loaderMutex);
    loaderTasks.Add(task);
    OS_MutexRelease(loaderMutex);
    OS_SemaphorePost(loaderSemaphore);
}

// 0x337728. slot is deliberately unused (quirk, see
// header); a queued whole-bank task (soundId == -1)
// covers any single-sound query.
bool HasLoadTask(ZIPFile* zip, int bank, int sound,
                 int /*slot*/) {
    OS_MutexObtain(loaderMutex);
    bool found = false;
    for (uint32 i = 0; i < loaderTasks.numEntries; ++i) {
        LoadTask* task = loaderTasks.dataPtr[i];
        if (task->fromZIP == zip && task->bankId == bank &&
            (task->soundId == -1 || task->soundId == sound)) {
            found = true;
            break;
        }
    }
    OS_MutexRelease(loaderMutex);
    return found;
}

// 0x3377D8. See header for the loop contract and quirks
// (unchecked loaderTasks[0], SkipBankLoader 1 -> 2 after
// the first task, kill checks at four points).
uint32 BankLoadingThread(void* arg) {
    CAEMP3BankLoader* loader =
        static_cast<CAEMP3BankLoader*>(arg);
    while (!killLoaderThread) {
        while (SkipBankLoader == 2) {
            OS_ThreadSleep(10000);
            if (killLoaderThread)
                return 0;
        }
        OS_SemaphoreWait(loaderSemaphore);
        if (killLoaderThread)
            return 0;
        OS_MutexObtain(loaderMutex);
        LoadTask* task = loaderTasks.dataPtr[0];
        OS_MutexRelease(loaderMutex);
        loader->bankIsLoading = true;
        LoadTask_Load(task);
        loader->bankIsLoading = false;
        OS_MutexObtain(loaderMutex);
        loaderTasks.Remove(0);
        finishedTasks.Add(task);
        OS_MutexRelease(loaderMutex);
        if (SkipBankLoader == 1)
            SkipBankLoader = 2;
    }
    return 0;
}
