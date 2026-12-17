// Host tests for the Audio/AEMP3BankLoader.cpp free
// functions (AEMP3BankLoaderFree, reversed, not
// device-verified). Weak stub for the already-reversed
// LoadTask::Load; strong stubs for the not-yet-reversed
// OSWrapper externals; weak storage for the TU globals
// owned by AEMP3BankLoader.cpp. No libc/std::
// new/delete/vtable/typeinfo stubs.
//
// Build: g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//   tests/test_ae_mp3_bank_loader_free.cpp
//   source/game/Audio/AEMP3BankLoaderFree.cpp
//   -o /tmp/test_ae_mp3_bank_loader_free

#undef NDEBUG
#include "../source/game/Audio/AEMP3BankLoaderFree.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- stub state ----
static std::string log_;
static int mutexObtain, mutexRelease, semPost, semWait;
static int sleepCalls, sleepMs;
static int loadCalls;
static LoadTask* loaded[8];
static bool bankLoadingDuringLoad[8];
static char loaderBuf[0x50]; // CAEMP3BankLoader, raw
static int mutexSentinel, semSentinel;
// Scripted stub actions.
static int killOnWait;      // SemaphoreWait sets kill
static int killOnSleepCall; // 1-based, 0 = never
static int skipAfterSleeps; // Sleep sets SkipBankLoader
static int skipValueAfterSleeps;
static int killOnLoadCall;  // 1-based, 0 = never
static int skipOnLoad;      // Load sets SkipBankLoader
static int skipValueOnLoad;
static LoadTask* addOnLoad; // Load appends to loaderTasks

// ---- TU globals (owned by AEMP3BankLoader.cpp) ----
__attribute__((weak)) OSArray<LoadTask*> loaderTasks;
__attribute__((weak)) OSArray<LoadTask*> finishedTasks;
__attribute__((weak)) void* loaderMutex;
__attribute__((weak)) void* loaderSemaphore;
__attribute__((weak)) bool killLoaderThread;

// ---- strong stubs: OSWrapper externals ----
void OS_MutexObtain(void* mutex) {
    CHECK(mutex == &mutexSentinel);
    mutexObtain++;
    log_ += "obtain;";
}
void OS_MutexRelease(void* mutex) {
    CHECK(mutex == &mutexSentinel);
    mutexRelease++;
    log_ += "release;";
}
void OS_SemaphorePost(void* sem) {
    CHECK(sem == &semSentinel);
    semPost++;
    log_ += "post;";
}
void OS_SemaphoreWait(void* sem) {
    CHECK(sem == &semSentinel);
    semWait++;
    log_ += "wait;";
    if (killOnWait)
        killLoaderThread = true;
}
void OS_ThreadSleep(int ms) {
    sleepCalls++;
    sleepMs = ms;
    log_ += "sleep;";
    if (killOnSleepCall == sleepCalls)
        killLoaderThread = true;
    if (skipAfterSleeps == sleepCalls)
        SkipBankLoader = skipValueAfterSleeps;
}

// ---- weak stub: LoadTask::Load (already reversed) ----
void LoadTask_Load(LoadTask* self)
    asm("_ZN8LoadTask4LoadEv");
__attribute__((weak)) void LoadTask_Load(LoadTask* self) {
    log_ += "load;";
    if (loadCalls < 8) {
        loaded[loadCalls] = self;
        bankLoadingDuringLoad[loadCalls] =
            loaderBuf[0x29] != 0;
    }
    loadCalls++;
    if (addOnLoad) {
        loaderTasks.Add(addOnLoad);
        addOnLoad = nullptr;
    }
    if (skipOnLoad)
        SkipBankLoader = skipValueOnLoad;
    if (killOnLoadCall == loadCalls)
        killLoaderThread = true;
}

static void Reset() {
    loaderTasks.numEntries = 0;
    finishedTasks.numEntries = 0;
    loaderMutex = &mutexSentinel;
    loaderSemaphore = &semSentinel;
    killLoaderThread = false;
    SkipBankLoader = 0;
    std::memset(loaderBuf, 0, sizeof(loaderBuf));
    log_.clear();
    mutexObtain = mutexRelease = semPost = semWait = 0;
    sleepCalls = sleepMs = loadCalls = 0;
    killOnWait = killOnSleepCall = skipAfterSleeps = 0;
    killOnLoadCall = skipOnLoad = 0;
    addOnLoad = nullptr;
}

static LoadTask MakeTask(ZIPFile* zip, int bank, int sound,
                         int slot) {
    LoadTask task{};
    task.fromZIP = zip;
    task.bankId = bank;
    task.soundId = sound;
    task.intoSlotId = slot;
    return task;
}

int main() {
    // .data initial value, before any test mutates it.
    CHECK(SkipBankLoader == 1);

    // SwapEndianness<WaveHeader>: bare ret, bytes and
    // null untouched.
    unsigned char header[0x2C];
    for (int i = 0; i < 0x2C; ++i)
        header[i] = static_cast<unsigned char>(i * 7 + 1);
    unsigned char before[0x2C];
    std::memcpy(before, header, sizeof(header));
    SwapEndianness<WaveHeader>(
        reinterpret_cast<WaveHeader*>(header));
    SwapEndianness<WaveHeader>(nullptr);
    CHECK(std::memcmp(header, before, sizeof(header)) == 0);

    ZIPFile* zipA = reinterpret_cast<ZIPFile*>(0x1000);
    ZIPFile* zipB = reinterpret_cast<ZIPFile*>(0x2000);
    LoadTask t1 = MakeTask(zipA, 3, 5, 1);
    LoadTask t2 = MakeTask(zipA, 3, -1, 2);
    LoadTask t3 = MakeTask(zipB, 4, 0, 3);

    // AddLoaderTask: obtain -> append -> release -> post,
    // OSArray growth 4*(n+1)/3+3.
    Reset();
    AddLoaderTask(&t1);
    CHECK(log_ == "obtain;release;post;");
    CHECK(loaderTasks.numEntries == 1 &&
          loaderTasks.dataPtr[0] == &t1);
    CHECK(loaderTasks.numAlloced == 4);
    AddLoaderTask(&t2);
    AddLoaderTask(&t3);
    AddLoaderTask(&t1);
    CHECK(loaderTasks.numAlloced == 4);
    AddLoaderTask(&t2); // 5th: 4*5/3+3 = 9
    CHECK(loaderTasks.numAlloced == 9);
    CHECK(mutexObtain == 5 && mutexRelease == 5 &&
          semPost == 5);

    // HasLoadTask: exact, whole-bank cover, mismatches,
    // slot ignored (quirk), mutex taken even when empty.
    Reset();
    CHECK(!HasLoadTask(zipA, 3, 5, 1));
    CHECK(mutexObtain == 1 && mutexRelease == 1);
    loaderTasks.Add(&t1);
    loaderTasks.Add(&t2);
    loaderTasks.Add(&t3);
    CHECK(HasLoadTask(zipA, 3, 5, 1));
    CHECK(HasLoadTask(zipA, 3, 5, 99)); // slot ignored
    CHECK(HasLoadTask(zipA, 3, 7, 0));  // t2 soundId -1
    CHECK(HasLoadTask(zipB, 4, 0, 3));
    CHECK(!HasLoadTask(zipB, 4, 1, 3));
    CHECK(!HasLoadTask(zipB, 3, 5, 1));
    CHECK(!HasLoadTask(zipA, 4, 5, 1));
    CHECK(!HasLoadTask(nullptr, 3, 5, 1));

    // Thread: kill already set -> immediate 0, no wait.
    Reset();
    killLoaderThread = true;
    SkipBankLoader = 2;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(semWait == 0 && sleepCalls == 0 && loadCalls == 0);

    // Thread: SkipBankLoader == 2 sleeps 10000 ms until
    // reset externally; then waits (kill on wait stops).
    Reset();
    SkipBankLoader = 2;
    skipAfterSleeps = 2;
    skipValueAfterSleeps = 0;
    killOnWait = 1;
    loaderTasks.Add(&t1);
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(sleepCalls == 2 && sleepMs == 10000);
    CHECK(semWait == 1 && loadCalls == 0);
    CHECK(loaderTasks.numEntries == 1);

    // Thread: kill during the SkipBankLoader sleep.
    Reset();
    SkipBankLoader = 2;
    killOnSleepCall = 1;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(sleepCalls == 1 && semWait == 0);

    // Thread: two tasks, SkipBankLoader 0 stays 0;
    // bankIsLoading true only during Load; finished in
    // order; kill during second Load still finishes it.
    Reset();
    loaderTasks.Add(&t1);
    loaderTasks.Add(&t2);
    killOnLoadCall = 2;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(loadCalls == 2 && loaded[0] == &t1 &&
          loaded[1] == &t2);
    CHECK(bankLoadingDuringLoad[0] &&
          bankLoadingDuringLoad[1]);
    CHECK(loaderBuf[0x29] == 0);
    CHECK(loaderTasks.numEntries == 0);
    CHECK(finishedTasks.numEntries == 2 &&
          finishedTasks.dataPtr[0] == &t1 &&
          finishedTasks.dataPtr[1] == &t2);
    CHECK(SkipBankLoader == 0 && semWait == 2);
    CHECK(log_ ==
          "wait;obtain;release;load;obtain;release;"
          "wait;obtain;release;load;obtain;release;");

    // Thread: SkipBankLoader 1 -> 2 after exactly one
    // task, then the sleep loop (kill ends it); the
    // second queued task never loads.
    Reset();
    SkipBankLoader = 1;
    loaderTasks.Add(&t1);
    loaderTasks.Add(&t2);
    killOnSleepCall = 1;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(loadCalls == 1 && loaded[0] == &t1);
    CHECK(SkipBankLoader == 2 && sleepCalls == 1);
    CHECK(loaderTasks.numEntries == 1 &&
          loaderTasks.dataPtr[0] == &t2);
    CHECK(finishedTasks.numEntries == 1 &&
          finishedTasks.dataPtr[0] == &t1);

    // Thread: SkipBankLoader changed by Load to a value
    // other than 1 is left alone (only 1 -> 2).
    Reset();
    SkipBankLoader = 1;
    skipOnLoad = 1;
    skipValueOnLoad = 5;
    loaderTasks.Add(&t1);
    killOnLoadCall = 1;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(SkipBankLoader == 5 && sleepCalls == 0);

    // Thread: task appended during Load survives the
    // Remove(0) shift, order preserved.
    Reset();
    loaderTasks.Add(&t1);
    loaderTasks.Add(&t2);
    addOnLoad = &t3;
    killOnLoadCall = 2;
    CHECK(BankLoadingThread(loaderBuf) == 0);
    CHECK(loadCalls == 2);
    CHECK(loaderTasks.numEntries == 1 &&
          loaderTasks.dataPtr[0] == &t3);
    CHECK(finishedTasks.numEntries == 2 &&
          finishedTasks.dataPtr[0] == &t1 &&
          finishedTasks.dataPtr[1] == &t2);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures != 0;
}
