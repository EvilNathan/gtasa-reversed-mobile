// Host tests for L39_os_android (ANDFile.cpp + ANDThread.cpp).
// Externals outside the chunk (NvFOpen, ZIPFile, JNI, AAsset,
// NVThread*) are stubbed here only. Reversed != verified: these pin
// the disassembly behaviour, not device behaviour.
#undef NDEBUG
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <vector>

#include "library/os_android/L39AndFileThread.h"

// StorageRootBuffer is defined by L30NvMisc.cpp in the full
// library (char[512], symtab size TERAMATI); this standalone
// test compiles L39 alone, so it provides the storage itself.
char StorageRootBuffer[512] = {};

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

std::string g_root;

// ---- fake AAsset ----
struct FakeAsset {
    std::vector<char> data;
    long pos = 0;
};

// ---- NvFOpen stub control ----
enum NvMode { NV_NULL, NV_FILE, NV_ASSET };
NvMode g_nvMode = NV_NULL;
std::string g_nvFilePath;    // real file for NV_FILE
std::string g_nvAssetData;   // contents for NV_ASSET
int g_nvCalls = 0;
std::string g_nvLastBase, g_nvLastName;
bool g_nvLastUser = false;
int g_nvFailCount = 0;

}  // namespace

NvFile* NvFOpen(const char* base, const char* name, bool userArea, bool) {
    ++g_nvCalls;
    g_nvLastBase = base ? base : "(null)";
    g_nvLastName = name;
    g_nvLastUser = userArea;
    if (g_nvFailCount > 0) {
        --g_nvFailCount;
        return nullptr;
    }
    if (g_nvMode == NV_NULL)
        return nullptr;
    auto* nv = static_cast<NvFile*>(malloc(sizeof(NvFile)));
    if (g_nvMode == NV_FILE) {
        nv->type = 1;
        nv->handle = fopen(g_nvFilePath.c_str(), "rb");
        if (!nv->handle) {
            free(nv);
            return nullptr;
        }
    } else {
        nv->type = 2;
        auto* asset = new FakeAsset();
        asset->data.assign(g_nvAssetData.begin(), g_nvAssetData.end());
        nv->handle = asset;
    }
    return nv;
}

extern "C" {
int AAsset_read(void* p, void* buf, size_t count) {
    auto* a = static_cast<FakeAsset*>(p);
    long avail = static_cast<long>(a->data.size()) - a->pos;
    long n = static_cast<long>(count) < avail ? static_cast<long>(count)
                                               : avail;
    if (n < 0)
        n = 0;
    memcpy(buf, a->data.data() + a->pos, n);
    a->pos += n;
    return static_cast<int>(n);
}
long AAsset_seek(void* p, long offset, int whence) {
    auto* a = static_cast<FakeAsset*>(p);
    long base = whence == SEEK_SET ? 0
                : whence == SEEK_CUR ? a->pos
                                     : static_cast<long>(a->data.size());
    long np = base + offset;
    if (np < 0)
        return -1;
    a->pos = np;
    return np;
}
long AAsset_getLength(void* p) {
    return static_cast<long>(static_cast<FakeAsset*>(p)->data.size());
}
long AAsset_getRemainingLength(void* p) {
    auto* a = static_cast<FakeAsset*>(p);
    return static_cast<long>(a->data.size()) - a->pos;
}
void AAsset_close(void* p) { delete static_cast<FakeAsset*>(p); }
}

// ---- ZIPFile stub ----
namespace {
int g_zipIndex = -1;
alignas(8) char g_zipStorage[256] = {};
ZIPFileEntry g_zipEntries[2] = {};
}  // namespace
int ZIPFile::FindFromStorage(const char*, ZIPFile** out) {
    if (g_zipIndex < 0)
        return -1;
    auto* zip = reinterpret_cast<ZIPFile*>(g_zipStorage);
    zip->entries = g_zipEntries;
    strcpy(zip->name, "archive.zip");
    *out = zip;
    return g_zipIndex;
}

const char* AND_FileGetArchiveName(OSFileArchive) { return "archive-name"; }

// ---- NVThreadSpawnProc stub ----
void* NVThreadSpawnProc(void* spawnPtr) asm("_ZL17NVThreadSpawnProcPv");
void* NVThreadSpawnProc(void* spawnPtr) {
    struct Spawn {
        void* handle;
        void* (*entry)(void*);
        char name[0x20];
    };
    auto* spawn = static_cast<Spawn*>(spawnPtr);
    void* rc = spawn->entry(spawn->handle);
    free(spawn);
    return rc;
}

// ---- JNI stub ----
namespace {
void* g_vtable[0x540 / 8] = {};
_JNIEnv g_env;
int g_jniNewString = 0, g_jniDeleteRef = 0, g_jniCall = 0;
void* g_jniLastMethod = nullptr;
std::string g_jniArg1, g_jniArg2;
unsigned char g_jniResult = 1;

_jobject* FakeNewStringUTF(_JNIEnv*, const char* s) {
    ++g_jniNewString;
    return reinterpret_cast<_jobject*>(strdup(s));
}
void FakeDeleteLocalRef(_JNIEnv*, _jobject* obj) {
    ++g_jniDeleteRef;
    free(obj);
}
}  // namespace

unsigned char _JNIEnv::CallBooleanMethod(_jobject*, _jmethodID* method,
                                         ...) {
    ++g_jniCall;
    g_jniLastMethod = method;
    va_list ap;
    va_start(ap, method);
    const char* a1 = va_arg(ap, const char*);
    g_jniArg1 = a1 ? a1 : "";
    if (method == reinterpret_cast<_jmethodID*>(s_FileRename)) {
        const char* a2 = va_arg(ap, const char*);
        g_jniArg2 = a2 ? a2 : "";
    }
    va_end(ap);
    return g_jniResult;
}

_JNIEnv* NVThreadGetCurrentJNIEnv() { return &g_env; }

namespace {

unsigned ThreadFn(void* arg) {
    auto* seen = static_cast<int*>(arg);
    *seen = 42;
    OS_ThreadSetValue(arg);
    return 7;
}

void WriteRealFile(const std::string& path, const std::string& data) {
    FILE* f = fopen(path.c_str(), "wb");
    fwrite(data.data(), 1, data.size(), f);
    fclose(f);
}

}  // namespace

int main() {
    char tmpl[] = "/tmp/l39testXXXXXX";
    g_root = mkdtemp(tmpl);
    strcpy(StorageRootBuffer, g_root.c_str());
    g_vtable[0x538 / 8] = reinterpret_cast<void*>(&FakeNewStringUTF);
    g_vtable[0xb8 / 8] = reinterpret_cast<void*>(&FakeDeleteLocalRef);
    g_env.vtable = g_vtable;
    s_DeleteFile = reinterpret_cast<void*>(0xD1);
    s_FileRename = reinterpret_cast<void*>(0xD2);
    s_event_globalThiz = reinterpret_cast<void*>(0xD3);

    // Mutexes (recursive TERAMATI).
    void* mutex = OS_MutexCreate("ignored");
    CHECK(mutex != nullptr);
    OS_MutexObtain(mutex);
    OS_MutexObtain(mutex);  // recursive: must not deadlock
    OS_MutexRelease(mutex);
    OS_MutexRelease(mutex);
    OS_MutexDelete(mutex);
    OS_MutexDelete(nullptr);

    AND_FileInitialize();
    AsyncFileLock();
    AsyncFileLock();
    AsyncFileUnlock();
    AsyncFileUnlock();

    OS_FileSetAsyncReadMultiple(3);
    CHECK(MaxAsyncReadMultiply == 3);
    OS_SetFilePathOffset("base/");
    CHECK(strcmp(BasePath, "base/") == 0);
    CHECK(strcmp(OS_FileGetArchiveName(OSFArchive_None), "archive-name") ==
          0);

    // User-area write/read round trip.
    void* handle = nullptr;
    CHECK(OS_FileOpen(OSFDA_User, &handle, "save.dat", OSFAT_Write) == 0);
    CHECK(handle != nullptr);
    CHECK(OS_FileWrite(handle, "hello world", 11) == 0);
    CHECK(OS_FileSize(handle) == 11);
    CHECK(OS_FileGetPosition(handle) == 11);
    CHECK(OS_FileSetPosition(handle, 6) == 0);
    CHECK(OS_FileClose(handle) == 0);
    CHECK(OS_FileClose(nullptr) == 1);

    CHECK(OS_FileOpen(OSFDA_User, &handle, "save.dat", OSFAT_ReadWrite) ==
          0);
    char buf[64] = {};
    CHECK(OS_FileRead(handle, buf, 5) == 0);
    CHECK(memcmp(buf, "hello", 5) == 0);
    CHECK(OS_FileRead(handle, buf, 100) == 2);  // EOF short read
    CHECK(OS_FileFlush(handle) == 0);
    CHECK(OS_FileGetState(handle) == 0);
    CHECK(OS_FileClose(handle) == 0);

    // ReadWrite on missing file creates it, size reports 0 until write.
    CHECK(OS_FileOpen(OSFDA_User, &handle, "new.dat", OSFAT_ReadWrite) ==
          0);
    CHECK(OS_FileSize(handle) == 0);
    CHECK(OS_FileWrite(handle, "xy", 2) == 0);
    CHECK(OS_FileSize(handle) == 2);
    CHECK(OS_FileClose(handle) == 0);

    CHECK(OS_FileGetDate(OSFDA_User, "save.dat") > 0);
    CHECK(OS_FileGetDate(OSFDA_User, "missing.dat") == 0);
    CHECK(OS_FileCreateDirectory(OSFDA_User, "whatever") == 0);
    OS_FileSetNoBackup("save.dat");

    // ListUserFiles: fs_* and dotfiles filtered.
    WriteRealFile(g_root + "/base/fs_hidden", "x");
    WriteRealFile(g_root + "/base/.dot", "x");
    char** list = OS_FileListUserFiles();
    bool sawSave = false, sawFs = false, sawDot = false;
    for (int i = 0; list[i]; ++i) {
        sawSave |= strcmp(list[i], "save.dat") == 0;
        sawFs |= strcmp(list[i], "fs_hidden") == 0;
        sawDot |= strcmp(list[i], ".dot") == 0;
    }
    CHECK(sawSave && !sawFs && !sawDot);
    free(list);

    // JNI delete/rename.
    g_jniResult = 0;
    CHECK(OS_FileDelete(OSFDA_User, "save.dat") == 0);  // always 0
    CHECK(g_jniLastMethod == s_DeleteFile);
    CHECK(g_jniArg1 == "save.dat");
    CHECK(OS_FileRename(OSFDA_User, "a.dat", "b.dat", true) == 3);
    CHECK(g_jniLastMethod == s_FileRename);
    CHECK(g_jniArg1 == "a.dat" && g_jniArg2 == "b.dat");
    g_jniResult = 1;
    CHECK(OS_FileRename(OSFDA_User, "a.dat", "b.dat", false) == 0);
    CHECK(g_jniNewString == 5 && g_jniDeleteRef == 5);

    // Game-area read through NvFOpen asset.
    g_nvMode = NV_ASSET;
    g_nvAssetData = "asset-bytes";
    g_nvCalls = 0;
    CHECK(OS_FileOpen(OSFDA_Game, &handle, ".\\tex\\a.txd", OSFAT_Read) ==
          0);
    CHECK(g_nvCalls == 1);
    // Batch52: nama relatif Game/Read TIDAK memanggil
    // NvFOpen(nullptr,...) dulu; langsung BasePath +
    // path+prefixLen (".\" stripped, backslash -> '/').
    CHECK(g_nvLastBase == "base/");
    CHECK(g_nvLastName == "tex/a.txd");
    CHECK(OS_FileFromApk(&handle));
    CHECK(OS_FileSize(handle) == 11);
    memset(buf, 0, sizeof(buf));
    CHECK(OS_FileRead(handle, buf, 5) == 0);
    CHECK(memcmp(buf, "asset", 5) == 0);
    CHECK(OS_FileGetPosition(handle) == 5);
    CHECK(OS_FileSetPosition(handle, 0) == 0);
    CHECK(OS_FileRead(handle, buf, 100) == 2);  // clamped + EOF
    CHECK(OS_FileClose(handle) == 0);

    // Sub-handle: subOffset awal 0 (batch53), jadi = offset.
    std::string bigPath = g_root + "/big.bin";
    std::string big(100, 'a');
    for (int i = 0; i < 100; ++i)
        big[i] = static_cast<char>('A' + (i % 26));
    WriteRealFile(bigPath, big);
    g_nvMode = NV_FILE;
    g_nvFilePath = bigPath;
    CHECK(OS_FileOpen(OSFDA_Game, &handle, "big.bin", OSFAT_Read) == 0);
    // QUIRK orig 0x31B7A8: low32 pointer nv != 1, bukan
    // nv->type -- nv type=1 pun true (batch37).
    CHECK(OS_FileFromApk(&handle));
    OS_FileSubHandle(handle, 10, 5);
    auto* sub = static_cast<AndroidFile*>(handle);
    CHECK(sub->subSize == 5);
    CHECK(sub->subOffset == 10);  // batch53: awal 0 + offset 10
    CHECK(OS_FileSize(handle) == 5);
    CHECK(OS_FileSetPosition(handle, 0) == 0);
    CHECK(OS_FileGetPosition(handle) == 0);
    memset(buf, 0, sizeof(buf));
    CHECK(OS_FileRead(handle, buf, 10) == 2);  // clamped to subSize
    CHECK(memcmp(buf, big.data() + 10, 5) == 0);
    CHECK(OS_FileClose(handle) == 0);

    // Async read: list membership, partial UpdateRead, FileUpdate.
    CHECK(OS_FileOpen(OSFDA_Game, &handle, "big.bin", OSFAT_AsyncRead) ==
          0);
    CHECK(AndroidFile::firstAsyncFile == handle);
    CHECK(OS_FileGetState(handle) == 4);  // no pending buffer
    char asyncBuf[100] = {};
    CHECK(OS_FileRead(handle, asyncBuf, 40) == 0);
    CHECK(OS_FileGetState(handle) == 0);  // pending
    auto* af = static_cast<AndroidFile*>(handle);
    CHECK(af->UpdateRead(15) == 0);       // partial
    CHECK(af->asyncRemaining == 25);
    CHECK(memcmp(asyncBuf, big.data(), 15) == 0);
    AND_FileUpdate(0.016);                // budget >= 5120: finishes
    CHECK(OS_FileGetState(handle) == 4);
    CHECK(memcmp(asyncBuf, big.data(), 40) == 0);
    // Queue another and flush synchronously.
    CHECK(OS_FileRead(handle, asyncBuf, 10) == 0);
    CHECK(OS_FileFlush(handle) == 0);
    CHECK(memcmp(asyncBuf, big.data() + 40, 10) == 0);
    CHECK(OS_FileClose(handle) == 0);
    CHECK(AndroidFile::firstAsyncFile == nullptr);

    // ZIP fallback when NvFOpen fails for the outer name.
    g_nvMode = NV_FILE;
    g_nvFilePath = bigPath;
    // Batch52: nama relatif hanya 1 panggilan NvFOpen outer;
    // gagalkan itu saja, pembukaan archive lalu sukses.
    g_nvFailCount = 1;
    g_zipIndex = 0;
    g_zipEntries[0] = {20, 8, {}};
    CHECK(OS_FileOpen(OSFDA_Game, &handle, "inside.bin", OSFAT_Read) == 0);
    sub = static_cast<AndroidFile*>(handle);
    CHECK(sub->subSize == 8);
    CHECK(sub->subOffset == 20);  // batch53: awal 0 + entry offset 20
    CHECK(OS_FileSize(handle) == 8);
    CHECK(OS_FileClose(handle) == 0);
    g_zipIndex = -1;

    // Open failure: no NvFOpen, no ZIP.
    g_nvMode = NV_NULL;
    handle = reinterpret_cast<void*>(0x1);
    CHECK(OS_FileOpen(OSFDA_Game, &handle, "nope.bin", OSFAT_Read) == 1);
    CHECK(handle == nullptr);
    CHECK(OS_FileOpen(OSFDA_Game, &handle, "nope.bin",
                      static_cast<OSFileAccessType>(9)) == 1);
    CHECK(handle == nullptr);

    // Threads.
    AND_ThreadInitialize();
    CHECK(AND_ThreadOnMain());
    int marker = 0;
    OS_ThreadSetValue(&marker);
    CHECK(OS_ThreadGetValue() == &marker);
    OS_ThreadSetStackSize(12345);  // no-op
    int seen = 0;
    void* thread = OS_ThreadLaunch(&ThreadFn, &seen, 0, "Worker", 0,
                                   OSTP_Normal);
    CHECK(thread != nullptr);
    CHECK(OS_ThreadWait(thread) == 0);
    CHECK(seen == 42);
    CHECK(!OS_ThreadIsRunning(thread));
    OS_ThreadClose(thread);
    // Null name + other priorities.
    for (int p = 0; p <= 3; ++p) {
        seen = 0;
        thread = OS_ThreadLaunch(&ThreadFn, &seen, 0, nullptr, 0,
                                 static_cast<OSThreadPriority>(p));
        CHECK(OS_ThreadWait(thread) == 0);
        CHECK(seen == 42);
        OS_ThreadClose(thread);
    }
    CHECK(!OS_ThreadIsRunning(nullptr));
    CHECK(OS_ThreadWait(nullptr) == 0);
    ANDThreadData::Destroy(nullptr);
    AND_CurrentThreadAffinityMask("ignored", 1);  // must not crash
    // Restore affinity to all CPUs after the call above.
    unsigned long all = ~0UL;
    syscall(203 /*x86_64 sched_setaffinity, host only*/, 0, sizeof(all),
            &all);
    AND_ThreadCleanup();

    // Semaphores.
    void* sem = OS_SemaphoreCreate();
    CHECK(OS_SemaphoreGet(sem) == 0);
    CHECK(OS_SemaphoreTryWait(sem) == 0);  // would block
    OS_SemaphorePost(sem);
    CHECK(OS_SemaphoreGet(sem) == 1);
    CHECK(OS_SemaphoreTryWait(sem) == 1);  // acquired
    OS_SemaphorePost(sem);
    OS_SemaphoreWait(sem);
    CHECK(OS_SemaphoreGet(sem) == 0);
    OS_SemaphoreDelete(sem);
    free(sem);  // original leaks the block; test frees it

    AND_FileCleanup();
    CHECK(fileMutex == nullptr);

    if (g_failures == 0)
        std::printf("ALL PASS\n");
    return g_failures ? 1 : 0;
}
