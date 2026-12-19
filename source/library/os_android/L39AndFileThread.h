// L39_os_android: OSWrapper ANDFile.cpp + ANDThread.cpp (50 functions).
// Reversed from libGTASA.so (SHA-256 ab39a4ce...) disassembly/DWARF.
// Status: reversed, NOT verified on device.
//
// Layouts below are pinned to the observed arm64 offsets. Host builds
// (no Android SDK) use the same declarations; JNI/AAsset/NvFOpen and
// friends are externals stubbed only in the host test.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <pthread.h>
#include <semaphore.h>

#include "core/Types.h"

// DWARF: typedefs (decl OSFile.h lines 18/24/40). Enumerator names are
// INFERENSI from behaviour; values are TERAMATI.
typedef enum {
    OSFDA_Game = 0,    // INFERENSI: read from game/APK area
    OSFDA_User = 1,    // TERAMATI: ==1 selects StorageRootBuffer path
} OSFileDataArea;

typedef enum {
    OSFAT_Read = 0,       // TERAMATI: NvFOpen path
    OSFAT_Write = 1,      // TERAMATI: fopen "wb"
    OSFAT_ReadWrite = 2,  // TERAMATI: fopen "rb+", fallback "wb+"
    OSFAT_AsyncRead = 3,  // TERAMATI: NvFOpen + async list when type 1
} OSFileAccessType;

typedef enum {
    OSFArchive_None = 0,  // BELUM TERBUKTI: values not observed in chunk
} OSFileArchive;

enum OSThreadPriority {
    OSTP_Low = 0,     // TERAMATI: sched priority min
    OSTP_Normal = 1,  // TERAMATI: min + 2/3 range
    OSTP_High = 2,    // TERAMATI: min + 4/5 range
    OSTP_Max = 3,     // TERAMATI: sched priority max
};

// Result of NvFOpen (external). TERAMATI: +0x00 type (1 = FILE*,
// otherwise AAsset*), +0x08 handle.
struct NvFile {
    int32_t type;
    void* handle;
};

// DWARF: AndroidFile byte_size 0x38, ANDFile.cpp:43. Member offsets
// TERAMATI from disassembly; names INFERENSI.
class AndroidFile {
public:
    NvFile* nv;              // +0x00
    FILE* fp;                // +0x08
    bool async;              // +0x10
    bool createdEmpty;       // +0x11 set on "wb+" fallback, cleared on write
    char pad12[6];           // +0x12
    void* asyncBuffer;       // +0x18 pending async read destination
    int32_t asyncRemaining;  // +0x20 bytes still to read into asyncBuffer
    int32_t pad24;           // +0x24 (never observed touched)
    AndroidFile* nextAsync;  // +0x28 async list link
    int32_t subSize;         // +0x30 sub-file length, -1 = whole file
    int32_t subOffset;       // +0x34 sub-file base offset

    static AndroidFile* firstAsyncFile;

    AndroidFile();
    int UpdateRead(int amount);  // _ZN11AndroidFile10UpdateReadEi
    int AsyncFlush();            // _ZN11AndroidFile10AsyncFlushEv
};
VALIDATE_SIZE(AndroidFile, 0x38);
VALIDATE_OFFSET(AndroidFile, asyncBuffer, 0x18);
VALIDATE_OFFSET(AndroidFile, nextAsync, 0x28);
VALIDATE_OFFSET(AndroidFile, subSize, 0x30);

// DWARF: ANDThreadData byte_size 0x18, ANDThread.cpp:19.
struct ANDThreadData {
    unsigned (*fn)(void*);  // +0x00, null on the main thread
    void* arg;              // +0x08
    void* value;            // +0x10 OS_ThreadSetValue slot
    static void Destroy(void* p);  // _ZN13ANDThreadData7DestroyEPv
};
VALIDATE_SIZE(ANDThreadData, 0x18);

// OS_ThreadLaunch handle, malloc(0x70) TERAMATI.
struct ANDThreadHandle {
    char name[0x20];         // +0x00 strcpy'd thread name
    ANDThreadData* data;     // +0x20
    pthread_t tid;           // +0x28
    pthread_attr_t attr;     // +0x30 (56 bytes bionic/glibc)
    uint8_t done;            // +0x68 set (with running cleared) at exit
    uint8_t running;         // +0x69 set before fn runs
    int32_t affinityIndex;   // +0x6c OS_ThreadLaunch arg2, 0 = none
};
VALIDATE_OFFSET(ANDThreadHandle, data, 0x20);
VALIDATE_OFFSET(ANDThreadHandle, tid, 0x28);
VALIDATE_OFFSET(ANDThreadHandle, attr, 0x30);
VALIDATE_OFFSET(ANDThreadHandle, done, 0x68);
VALIDATE_OFFSET(ANDThreadHandle, affinityIndex, 0x6c);

// OS_MutexCreate block, operator new(0x30) TERAMATI: mutex at +0,
// attr at +0x28 (bionic pthread_mutex_t is 40 bytes).
struct ANDMutex {
    pthread_mutex_t mutex;       // +0x00
    pthread_mutexattr_t attr;    // +0x28
};
VALIDATE_OFFSET(ANDMutex, attr, 0x28);

// ---- globals (defined in the .cpp; names TERAMATI from relocations) ----
extern void* fileMutex;                 // ANDMutex* for async file list
extern char* BasePath;                  // strdup'd path offset, may be null
extern char StorageRootBuffer[512];     // user storage root; defined in L30NvMisc.cpp (symtab 512 B at 0x8B46A8)
extern int MaxAsyncReadMultiply;
extern pthread_key_t ANDThreadStorageKey;
extern bool ANDThread_Initted;
extern void* s_DeleteFile;              // jmethodID
extern void* s_FileRename;              // jmethodID
extern void* s_event_globalThiz;        // jobject

// ---- externals outside this chunk (stubbed in host test only) ----
NvFile* NvFOpen(const char* base, const char* name, bool userArea, bool a4);

struct ZIPFileEntry {  // 16-byte entries TERAMATI
    int32_t offset;
    int32_t size;
    char pad[8];
};
class ZIPFile {
public:
    char pad0[0x10];
    ZIPFileEntry* entries;  // +0x10
    char name[1];           // +0x18 archive file name
    static int FindFromStorage(const char* name, ZIPFile** out);
};

const char* AND_FileGetArchiveName(OSFileArchive archive);
void* NVThreadSpawnProc(void* spawn) asm("_ZL17NVThreadSpawnProcPv"); // static in original 0x332040

// Minimal JNI surface, offsets TERAMATI: NewStringUTF vtable+0x538
// (index 167), DeleteLocalRef vtable+0xb8 (index 23).
struct _jobject;
struct _jmethodID;
class _JNIEnv {
public:
    void* vtable;
    unsigned char CallBooleanMethod(_jobject* obj, _jmethodID* method, ...);
    _jobject* NewStringUTF(const char* s) {
        using Fn = _jobject* (*)(_JNIEnv*, const char*);
        return reinterpret_cast<Fn*>(
            reinterpret_cast<char*>(vtable) + 0x538)[0](this, s);
    }
    void DeleteLocalRef(_jobject* obj) {
        using Fn = void (*)(_JNIEnv*, _jobject*);
        reinterpret_cast<Fn*>(
            reinterpret_cast<char*>(vtable) + 0xb8)[0](this, obj);
    }
};
_JNIEnv* NVThreadGetCurrentJNIEnv();

extern "C" {
// Android asset API (libandroid), declared locally: no SDK needed.
int AAsset_read(void* asset, void* buf, size_t count);
long AAsset_seek(void* asset, long offset, int whence);
long AAsset_getLength(void* asset);
long AAsset_getRemainingLength(void* asset);
void AAsset_close(void* asset);
}

// ---- the 50 chunk functions ----
void OS_FileSetAsyncReadMultiple(int multiple);
void AND_FileInitialize();
void* OS_MutexCreate(const char* name);
void AND_FileCleanup();
void OS_MutexDelete(void* mutex);
void AsyncFileLock();
void OS_MutexObtain(void* mutex);
void AsyncFileUnlock();
void OS_MutexRelease(void* mutex);
void AND_FileUpdate(double dt);
void OS_SetFilePathOffset(const char* path);
const char* OS_FileGetArchiveName(OSFileArchive archive);
bool OS_FileFromApk(void** handle);
int OS_FileOpen(OSFileDataArea area, void** out, const char* name,
                OSFileAccessType access);
void OS_FileSubHandle(void* handle, int offset, int size);
int OS_FileSetPosition(void* handle, int pos);
int OS_FileClose(void* handle);
int OS_FileRead(void* handle, void* buf, int size);
int OS_FileWrite(void* handle, const void* buf, int size);
int OS_FileDelete(OSFileDataArea area, const char* name);
int OS_FileSize(void* handle);
int OS_FileGetPosition(void* handle);
int OS_FileGetState(void* handle);
int OS_FileFlush(void* handle);
int OS_FileRename(OSFileDataArea area, const char* from, const char* to,
                  bool overwrite);
void OS_FileSetNoBackup(const char* name);
long OS_FileGetDate(OSFileDataArea area, const char* name);
int OS_FileCreateDirectory(OSFileDataArea area, const char* name);
char** OS_FileListUserFiles();

void AND_ThreadInitialize();
void AND_ThreadCleanup();
void AND_CurrentThreadAffinityMask(const char* name, int index);
void* ANDRunThread(void* handle);
void* OS_ThreadLaunch(unsigned (*fn)(void*), void* arg, unsigned affinity,
                      const char* name, int unused, OSThreadPriority prio);
void OS_ThreadSetValue(void* value);
void* OS_ThreadGetValue();
void OS_ThreadSetStackSize(unsigned size);
bool OS_ThreadIsRunning(void* handle);
int OS_ThreadWait(void* handle);
void OS_ThreadClose(void* handle);
bool AND_ThreadOnMain();
void* OS_SemaphoreCreate();
void OS_SemaphoreDelete(void* sem);
void OS_SemaphorePost(void* sem);
void OS_SemaphoreWait(void* sem);
int OS_SemaphoreTryWait(void* sem);
int OS_SemaphoreGet(void* sem);
