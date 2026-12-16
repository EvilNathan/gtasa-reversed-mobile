#include "CdStreamOsw.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

// eecdstream_osw.cpp — CD image streaming channels on top of
// the OS_File/OS thread platform layer. Reversed from the
// arm64 disassembly/DWARF of the locked target; status
// reversed, NOT verified. Quirks kept as-is (TERAMATI):
// - CdStreamThread ends each request with
//   OS_SemaphorePost(info.mutex), not OS_MutexRelease and
//   not a post of cdSemaphore.
// - CdStreamRead writes lastPosnRead and info.hImgFile
//   before the busy checks, so a rejected read still
//   overwrites both.
// - CdStreamOpen ignores bUseHardDrive and the OS_FileOpen
//   error, always opens OSFDA_Storage/OSFAT_Read, and has
//   no full-table check: with all 32 slots busy it writes
//   slot 32 out of bounds and returns 32 << 24.
// - CdStreamRemoveImages only reads info.error (discarded
//   load), it does not clear it.
// - CdStreamShutdown clears info.semaphore after deleting
//   it but leaves the deleted info.mutex pointer in place.
// - CdStreamInitThread launches the thread at OSTP_MAX.
// - Return values of CdStreamInitThread/CdStreamShutdown/
//   CdStreamRemoveImages are leftover registers in the
//   original (INFERENSI); the values returned here are the
//   closest reconstruction, BELUM TERBUKTI as a contract.

// --- External functions (unreversed; mangling TERAMATI) ---
OSSemaphore OS_SemaphoreCreate();
void OS_SemaphoreDelete(OSSemaphore semaphore);
void OS_SemaphoreWait(OSSemaphore semaphore);
void OS_SemaphorePost(OSSemaphore semaphore);
OSMutex OS_MutexCreate(const char* name);
void OS_MutexDelete(OSMutex mutex);
void OS_MutexObtain(OSMutex mutex);
void OS_MutexRelease(OSMutex mutex);
OSThreadHandle OS_ThreadLaunch(uint32 (*func)(void*),
                               void* param, uint32 stackSize,
                               const char* name, int32 field,
                               OSThreadPriority priority);
void OS_ThreadClose(OSThreadHandle thread);
OSFileError OS_FileOpen(OSFileDataArea area, OSFile* file,
                        const char* filename,
                        OSFileAccessType access);
int32 OS_FileClose(OSFile file);
int32 OS_FileSize(OSFile file);
int32 OS_FileSetPosition(OSFile file, int32 pos);
int32 OS_FileRead(OSFile file, void* buffer, int32 size);
void StartTexdbThread(); // 0x285128, empty in target
void StopTexdbThread();  // 0x28512C, empty in target

// --- Globals (TERAMATI addresses/sizes) ---
char gCdImageNames[32][64]; // 0x8EA208
OSSemaphore cdSemaphore;    // 0x8EAA08
static int gNumChannels;    // 0x8EAA10
static CdStreamReadInfo* gpReadInfo; // 0x8EAA18
static Queue gChannelRequestQ;       // 0x8EAA20
static OSThreadHandle cdThread;      // 0x8EAA38
static OSFile gImgHandleArray[32];   // 0x8EAA40
// gNumImages (DWARF decl only, no location; optimized out,
// never referenced by this TU — BELUM TERBUKTI it exists).
static int lastPosnRead; // 0x8EAB40

int CdStreamInitThread() { // 0x38A900
    for (int i = 0; i < gNumChannels; i++) {
        gpReadInfo[i].semaphore = OS_SemaphoreCreate();
        gpReadInfo[i].mutex = OS_MutexCreate(nullptr);
        if (!gpReadInfo[i].mutex)
            return 0;
        if (!gpReadInfo[i].semaphore)
            // Leftover w0 = mutex pointer truncated (TERAMATI).
            return static_cast<int>(reinterpret_cast<intptr_t>(
                gpReadInfo[i].mutex));
    }
    gChannelRequestQ.pMem = static_cast<int32*>(
        std::malloc((gNumChannels + 1) * sizeof(int32)));
    std::memset(gChannelRequestQ.pMem, 0,
                (gNumChannels + 1) * sizeof(int32));
    gChannelRequestQ.first = 0;
    gChannelRequestQ.last = 0;
    gChannelRequestQ.size = gNumChannels + 1;
    cdSemaphore = OS_SemaphoreCreate();
    if (!cdSemaphore)
        return 0;
    cdThread = OS_ThreadLaunch(&CdStreamThread, nullptr, 3,
                               "CdStream", 0, OSTP_MAX);
    if (!cdThread)
        return 0;
    StartTexdbThread();
    // Leftover w0 = cdThread truncated (INFERENSI).
    return static_cast<int>(
        reinterpret_cast<intptr_t>(cdThread));
}

uint32 CdStreamThread(void* /*data*/) { // 0x38AA00
    for (;;) {
        OS_SemaphoreWait(cdSemaphore);
        int cid = GetFirstInQueue(&gChannelRequestQ);
        CdStreamReadInfo& info = gpReadInfo[cid];
        info.loading = 1;
        if (info.error != 0) {
            RemoveFirstInQueue(&gChannelRequestQ);
        } else {
            OS_FileSetPosition(
                info.hImgFile,
                static_cast<int32>(info.posn << 11));
            int32 rtn = OS_FileRead(
                info.hImgFile, info.pBuffer,
                static_cast<int32>(info.size << 11));
            info.error = rtn == 0 ? 0 : 0xFE;
            RemoveFirstInQueue(&gChannelRequestQ);
        }
        OS_MutexObtain(info.mutex);
        info.size = 0;
        if (info.sync)
            OS_SemaphorePost(info.semaphore);
        info.loading = 0;
        // Quirk: posts the mutex, not cdSemaphore (TERAMATI).
        OS_SemaphorePost(info.mutex);
    }
}

void CdStreamInit(int numChannels) { // 0x38AB1C
    std::memset(gImgHandleArray, 0, sizeof(gImgHandleArray));
    for (int i = 0; i < 32; i++)
        gCdImageNames[i][0] = '\0';
    gNumChannels = numChannels;
    gpReadInfo = static_cast<CdStreamReadInfo*>(
        std::malloc(numChannels * sizeof(CdStreamReadInfo)));
    std::memset(gpReadInfo, 0,
                numChannels * sizeof(CdStreamReadInfo));
    CdStreamInitThread();
}

int32 GetGTA3ImgSize() { // 0x38AC00
    return OS_FileSize(gImgHandleArray[0]);
}

int32 CdStreamShutdown() { // 0x38AC0C
    std::free(gChannelRequestQ.pMem);
    OS_SemaphoreDelete(cdSemaphore);
    OS_ThreadClose(cdThread);
    StopTexdbThread();
    for (int i = 0; i < gNumChannels; i++) {
        OS_SemaphoreDelete(gpReadInfo[i].semaphore);
        OS_MutexDelete(gpReadInfo[i].mutex);
        gpReadInfo[i].semaphore = nullptr;
        // mutex pointer deliberately left dangling (TERAMATI).
    }
    std::free(gpReadInfo);
    return 0; // leftover register in original (BELUM TERBUKTI)
}

int CdStreamRead(int cid, void* pBuffer, uint32 posn,
                 uint32 size) { // 0x38ACB8
    CdStreamReadInfo& info = gpReadInfo[cid];
    // Side effects happen before the busy checks (TERAMATI).
    lastPosnRead = static_cast<int>(size + posn);
    info.hImgFile = gImgHandleArray[posn >> 24];
    if (info.size != 0)
        return 0;
    if (info.loading)
        return 0;
    info.error = 0;
    info.posn = posn & 0xFFFFFF;
    info.size = size;
    info.pBuffer = pBuffer;
    info.sync = 0;
    AddToQueue(&gChannelRequestQ, cid);
    OS_SemaphorePost(cdSemaphore);
    return 1;
}

void AddToQueue(Queue* queue, int value) { // 0x38AD80
    queue->pMem[queue->last] = value;
    queue->last = (queue->last + 1) % queue->size;
}

int CdStreamGetStatus(int cid) { // 0x38ADA4
    CdStreamReadInfo& info = gpReadInfo[cid];
    if (info.loading)
        return 0xFF;
    if (info.size != 0)
        return 0xFA;
    if (info.error != 0) {
        int error = info.error;
        info.error = 0;
        return error;
    }
    return 0;
}

int CdStreamGetLastPosn() { // 0x38AE04
    return lastPosnRead;
}

int CdStreamSync(int cid) { // 0x38AE10
    CdStreamReadInfo& info = gpReadInfo[cid];
    OS_MutexObtain(info.mutex);
    if (info.size != 0) {
        info.sync = 1;
        OS_MutexRelease(info.mutex);
        OS_SemaphoreWait(info.semaphore);
        info.loading = 0;
    } else {
        info.loading = 0;
        OS_MutexRelease(info.mutex);
    }
    return info.error;
}

int GetFirstInQueue(Queue* queue) { // 0x38AEA0
    if (queue->first == queue->last)
        return -1;
    return queue->pMem[queue->first];
}

void RemoveFirstInQueue(Queue* queue) { // 0x38AEC4
    if (queue->first != queue->last)
        queue->first = (queue->first + 1) % queue->size;
}

int CdStreamRemoveImages() { // 0x38AEE8
    for (int i = 0; i < gNumChannels; i++) {
        CdStreamReadInfo& info = gpReadInfo[i];
        OS_MutexObtain(info.mutex);
        if (info.size != 0) {
            info.sync = 1;
            OS_MutexRelease(info.mutex);
            OS_SemaphoreWait(info.semaphore);
            info.loading = 0;
        } else {
            info.loading = 0;
            OS_MutexRelease(info.mutex);
        }
        // Discarded load in the original; error NOT cleared.
        (void)info.error;
    }
    return 0; // leftover register in original (BELUM TERBUKTI)
}

void CdStreamSuspend() {} // 0x38AF94
void CdStreamResume() {}  // 0x38AF98

int CdStreamOpen(const char* pFilename,
                 bool /*bUseHardDrive*/) { // 0x38AF9C
    int i = 0;
    while (gImgHandleArray[i]) {
        i++;
        if (i > 31)
            break; // slot 32: OOB write below (TERAMATI quirk)
    }
    OS_FileOpen(OSFDA_Storage, &gImgHandleArray[i], pFilename,
                OSFAT_Read);
    if (gImgHandleArray[i]) {
        std::strcpy(gCdImageNames[i], pFilename);
        return i << 24;
    }
    return 0;
}

bool CdStreamClose(int32 image) { // 0x38B030
    int i = image >> 24;
    if (gImgHandleArray[i]) {
        OS_FileClose(gImgHandleArray[i]);
        gImgHandleArray[i] = nullptr;
        gCdImageNames[i][0] = '\0';
        return true;
    }
    return false;
}
