// Host tests for CdStreamOsw (eecdstream_osw.cpp free
// functions; reversed, not device-verified).
//
// Stub policy: all OS_*/Texdb externals are unreversed, so
// strong inert recording stubs. No libc/libm/std::/new/
// delete/vtable stubbed. CdStreamThread never returns; the
// OS_SemaphoreWait stub throws to break out of it.

#undef NDEBUG
#include <cassert>

#include "../source/game/Core/CdStreamOsw.h"

#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// --- Recording stub state ---
static std::string log_;
static void Log(const char* s) { log_ += s; log_ += ';'; }
static int semCreateCount, mutexCreateCount;
static bool mutexCreateFails, semCreateFailsAtCd;
static void* semHandles[16];
static void* mutexHandles[16];
static int semStorage[16], mutexStorage[16], threadStorage;
static void* launchedFunc;
static void* launchedParam;
static uint32 launchedStack;
static std::string launchedName;
static int32 launchedField, launchedPriority;
static bool threadLaunchFails;
static int startTexdbCount, stopTexdbCount;
static int semWaitBudget; // -1 = never throw
struct BreakThread {};
static void* lastWait, *lastPost;
static int postCdCount;
static void* fileHandles[8];
static int fileStorage[8];
static bool fileOpenFails;
static OSFileDataArea lastOpenArea;
static OSFileAccessType lastOpenAccess;
static std::string lastOpenName;
static int32 fileSizeResult, fileReadResult;
static void* lastSetPosFile, *lastReadFile, *lastReadBuf;
static int32 lastSetPos, lastReadSize;
static int fileCloseCount;

OSSemaphore OS_SemaphoreCreate() {
    Log("semCreate");
    if (semCreateFailsAtCd && semCreateCount >= 2)
        return nullptr;
    void* h = &semStorage[semCreateCount];
    semHandles[semCreateCount++] = h;
    return h;
}
void OS_SemaphoreDelete(OSSemaphore s) {
    Log(s == cdSemaphore ? "semDeleteCd" : "semDelete");
}
void OS_SemaphoreWait(OSSemaphore s) {
    Log(s == cdSemaphore ? "waitCd" : "waitSem");
    lastWait = s;
    if (s == cdSemaphore && semWaitBudget == 0)
        throw BreakThread{};
    if (s == cdSemaphore && semWaitBudget > 0)
        semWaitBudget--;
}
void OS_SemaphorePost(OSSemaphore s) {
    Log(s == cdSemaphore ? "postCd" : "postOther");
    lastPost = s;
    if (s == cdSemaphore)
        postCdCount++;
}
OSMutex OS_MutexCreate(const char* name) {
    Log("mutexCreate");
    CHECK(name == nullptr);
    if (mutexCreateFails)
        return nullptr;
    void* h = &mutexStorage[mutexCreateCount];
    mutexHandles[mutexCreateCount++] = h;
    return h;
}
void OS_MutexDelete(OSMutex) { Log("mutexDelete"); }
void OS_MutexObtain(OSMutex) { Log("obtain"); }
void OS_MutexRelease(OSMutex) { Log("release"); }
OSThreadHandle OS_ThreadLaunch(uint32 (*func)(void*),
                               void* param, uint32 stackSize,
                               const char* name, int32 field,
                               OSThreadPriority priority) {
    Log("launch");
    launchedFunc = reinterpret_cast<void*>(func);
    launchedParam = param;
    launchedStack = stackSize;
    launchedName = name;
    launchedField = field;
    launchedPriority = priority;
    return threadLaunchFails ? nullptr
                             : static_cast<void*>(&threadStorage);
}
void OS_ThreadClose(OSThreadHandle t) {
    Log("threadClose");
    CHECK(t == &threadStorage);
}
OSFileError OS_FileOpen(OSFileDataArea area, OSFile* file,
                        const char* filename,
                        OSFileAccessType access) {
    Log("fileOpen");
    lastOpenArea = area;
    lastOpenAccess = access;
    lastOpenName = filename;
    static int next;
    *file = fileOpenFails ? nullptr
                          : static_cast<void*>(&fileStorage[next]);
    fileHandles[next] = *file;
    next = (next + 1) % 8;
    return fileOpenFails ? OSFE_FileNotFound : OSFE_NoError;
}
int32 OS_FileClose(OSFile) {
    Log("fileClose");
    fileCloseCount++;
    return 0;
}
int32 OS_FileSize(OSFile f) {
    Log("fileSize");
    CHECK(f == fileHandles[0]);
    return fileSizeResult;
}
int32 OS_FileSetPosition(OSFile f, int32 pos) {
    Log("setPos");
    lastSetPosFile = f;
    lastSetPos = pos;
    return 0;
}
int32 OS_FileRead(OSFile f, void* buf, int32 size) {
    Log("fileRead");
    lastReadFile = f;
    lastReadBuf = buf;
    lastReadSize = size;
    if (buf && size > 0)
        std::memset(buf, 0x5A, 4);
    return fileReadResult;
}
void StartTexdbThread() { Log("startTexdb"); startTexdbCount++; }
void StopTexdbThread() { Log("stopTexdb"); stopTexdbCount++; }

static bool Contains(const char* s) {
    return log_.find(s) != std::string::npos;
}

int main() {
    semWaitBudget = -1;

    // Queue primitives, incl. wraparound and empty.
    {
        int32 mem[3] = {};
        Queue q{mem, 0, 0, 3, 0};
        CHECK(GetFirstInQueue(&q) == -1);
        RemoveFirstInQueue(&q);
        CHECK(q.first == 0);
        AddToQueue(&q, 7);
        AddToQueue(&q, 8);
        CHECK(GetFirstInQueue(&q) == 7);
        RemoveFirstInQueue(&q);
        CHECK(GetFirstInQueue(&q) == 8);
        AddToQueue(&q, 9);
        CHECK(q.last == 0 && mem[2] == 9); // last wraps
        RemoveFirstInQueue(&q);
        CHECK(GetFirstInQueue(&q) == 9);
    }

    CdStreamSuspend();
    CdStreamResume();

    // Init: 2 channels, thread launched at OSTP_MAX.
    std::strcpy(gCdImageNames[0], "stale");
    CdStreamInit(2);
    CHECK(semCreateCount == 3); // 2 channels + cdSemaphore
    CHECK(mutexCreateCount == 2);
    CHECK(cdSemaphore == semHandles[2]);
    CHECK(launchedFunc ==
          reinterpret_cast<void*>(&CdStreamThread));
    CHECK(launchedParam == nullptr && launchedStack == 3);
    CHECK(launchedName == "CdStream" && launchedField == 0);
    CHECK(launchedPriority == OSTP_MAX);
    CHECK(startTexdbCount == 1);
    CHECK(gCdImageNames[0][0] == '\0');

    // Open/close/size; bUseHardDrive ignored (quirk).
    int img0 = CdStreamOpen("gta3.img", true);
    CHECK(img0 == 0);
    CHECK(lastOpenArea == OSFDA_Storage);
    CHECK(lastOpenAccess == OSFAT_Read);
    CHECK(std::strcmp(gCdImageNames[0], "gta3.img") == 0);
    int img1 = CdStreamOpen("gta_int.img");
    CHECK(img1 == (1 << 24));
    fileSizeResult = 123456;
    CHECK(GetGTA3ImgSize() == 123456);
    fileOpenFails = true;
    CHECK(CdStreamOpen("missing.img") == 0);
    fileOpenFails = false;
    CHECK(CdStreamOpen("anim.img") == (2 << 24)); // slot reused
    CHECK(CdStreamClose(2 << 24));
    CHECK(fileCloseCount == 1 && gCdImageNames[2][0] == '\0');
    CHECK(!CdStreamClose(2 << 24)); // already empty
    CHECK(fileCloseCount == 1);

    // Read queueing + status/sync/remove on pending request.
    char buf[8192];
    postCdCount = 0;
    CHECK(CdStreamRead(0, buf, (1u << 24) | 10, 4) == 1);
    CHECK(CdStreamGetLastPosn() ==
          static_cast<int>((1u << 24) + 14));
    CHECK(postCdCount == 1);
    CHECK(CdStreamGetStatus(0) == 0xFA); // size pending
    // Rejected while busy, but lastPosnRead still written.
    CHECK(CdStreamRead(0, buf, 99, 1) == 0);
    CHECK(CdStreamGetLastPosn() == 100);
    log_.clear();
    CHECK(CdStreamSync(0) == 0); // waits on channel semaphore
    CHECK(Contains("obtain;release;waitSem;"));
    CHECK(lastWait == semHandles[0]);
    // Sync cleared loading but size still pending: status FA,
    // and a fresh read is still rejected on size.
    CHECK(CdStreamGetStatus(0) == 0xFA);

    // Thread services the queued read, then blocks again.
    fileReadResult = 0;
    semWaitBudget = 1;
    log_.clear();
    try {
        CdStreamThread(nullptr);
        CHECK(false); // never returns
    } catch (const BreakThread&) {
    }
    CHECK(Contains("waitCd;setPos;fileRead;obtain;"));
    // Rejected read above overwrote hImgFile with image 0.
    CHECK(lastSetPosFile == fileHandles[0]);
    CHECK(lastSetPos == (10 << 11));
    CHECK(lastReadFile == fileHandles[0]);
    CHECK(lastReadBuf == buf && lastReadSize == (4 << 11));
    CHECK(buf[0] == 0x5A);
    // Quirk: posts the channel mutex, not cdSemaphore; sync
    // was set by CdStreamSync, so semaphore posted too.
    CHECK(Contains("postOther;postOther;"));
    CHECK(lastPost == mutexHandles[0]);
    CHECK(CdStreamGetStatus(0) == 0); // done, no error

    // Failed read: error 0xFE, reported once by GetStatus.
    CHECK(CdStreamRead(1, buf, (1u << 24) | 3, 2) == 1);
    fileReadResult = 1;
    semWaitBudget = 1;
    try {
        CdStreamThread(nullptr);
    } catch (const BreakThread&) {
    }
    CHECK(CdStreamGetStatus(1) == 0xFE);
    CHECK(CdStreamGetStatus(1) == 0); // cleared on report

    // Thread with pre-set error skips the file read.
    CHECK(CdStreamRead(1, buf, (1u << 24) | 3, 2) == 1);
    fileReadResult = 1;
    semWaitBudget = 1;
    try {
        CdStreamThread(nullptr);
    } catch (const BreakThread&) {
    } // error = 0xFE again
    CHECK(CdStreamRead(1, buf, (1u << 24) | 5, 1) == 1);
    // (Thread error branch is unreachable via this API since
    // CdStreamRead clears error; not exercised here.)
    semWaitBudget = 1;
    log_.clear();
    try {
        CdStreamThread(nullptr);
    } catch (const BreakThread&) {
    }
    CHECK(CdStreamGetStatus(1) == 0xFE);

    // RemoveImages: pending channel waits, idle does not.
    CHECK(CdStreamRead(0, buf, 7, 3) == 1);
    log_.clear();
    CdStreamRemoveImages();
    CHECK(Contains("obtain;release;waitSem;"));
    CHECK(Contains("obtain;release;")); // idle channel 1
    CHECK(CdStreamGetStatus(0) == 0xFA); // size untouched

    // Shutdown order.
    log_.clear();
    CdStreamShutdown();
    CHECK(log_.rfind("semDeleteCd;threadClose;stopTexdb;", 0) ==
          0);
    CHECK(stopTexdbCount == 1);
    CHECK(Contains("semDelete;mutexDelete;semDelete;"
                   "mutexDelete;"));

    // InitThread failure paths (fresh init each time).
    mutexCreateFails = true;
    semCreateCount = mutexCreateCount = 0;
    CdStreamInit(1);
    CHECK(startTexdbCount == 1); // not reached again
    mutexCreateFails = false;
    semCreateFailsAtCd = true;
    semCreateCount = mutexCreateCount = 0;
    CdStreamInit(2);
    CHECK(cdSemaphore == nullptr);
    CHECK(startTexdbCount == 1);
    semCreateFailsAtCd = false;
    threadLaunchFails = true;
    semCreateCount = mutexCreateCount = 0;
    CdStreamInit(1);
    CHECK(startTexdbCount == 1);
    threadLaunchFails = false;

    if (failures == 0)
        std::printf("test_cd_stream_osw: all checks passed\n");
    return failures ? 1 : 0;
}
