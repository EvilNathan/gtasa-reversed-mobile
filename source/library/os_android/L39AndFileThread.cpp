// L39_os_android implementations. See header for provenance.
// Behaviour (including quirks) follows the disassembly; deliberate
// host shortcuts are commented as such.
#include "library/os_android/L39AndFileThread.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <sched.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

void* fileMutex = nullptr;
char* BasePath = nullptr;
// StorageRootBuffer: extern only (declared in the header).
// Sole definition is L30NvMisc.cpp char[512] -- symtab size
// 512 at 0x8B46A8 TERAMATI (batch30 dedupe; this TU used to
// define a divergent char[1024]).
int MaxAsyncReadMultiply = 0;
pthread_key_t ANDThreadStorageKey = 0;
bool ANDThread_Initted = false;
void* s_DeleteFile = nullptr;
void* s_FileRename = nullptr;
void* s_event_globalThiz = nullptr;
AndroidFile* AndroidFile::firstAsyncFile = nullptr;

namespace {

// PTHREAD_MUTEX_RECURSIVE == 1 on bionic (TERAMATI settype(1)); the
// async list lock is re-entered (AND_FileUpdate -> UpdateRead).
ANDMutex* MakeRecursiveMutex() {
    auto* m = static_cast<ANDMutex*>(operator new(0x30));
    pthread_mutexattr_init(&m->attr);
    pthread_mutexattr_settype(&m->attr, 1);
    pthread_mutex_init(&m->mutex, &m->attr);
    return m;
}

void DestroyMutexBlock(void* p) {
    auto* m = static_cast<ANDMutex*>(p);
    pthread_mutex_destroy(&m->mutex);
    pthread_mutexattr_destroy(&m->attr);
    operator delete(m);
}

// Shared async-list unlink (OS_FileClose / OS_FileOpen failure path).
// Caller must not hold fileMutex. Original dereferences
// firstAsyncFile without a null check; the guard here is a host
// shortcut that only changes the crash case.
void UnlinkAsyncFile(AndroidFile* file) {
    pthread_mutex_lock(static_cast<pthread_mutex_t*>(fileMutex));
    AndroidFile** link = &AndroidFile::firstAsyncFile;
    while (*link && *link != file)
        link = &(*link)->nextAsync;
    if (*link == file)
        *link = file->nextAsync;
    file->nextAsync = nullptr;
    pthread_mutex_unlock(static_cast<pthread_mutex_t*>(fileMutex));
}

// AAsset read clamped to remaining length (TERAMATI in OS_FileRead,
// UpdateRead, AsyncFlush; original computes remaining via
// getRemainingLength() - getLength() + getLength()).
int AssetReadClamped(void* asset, void* buf, int want) {
    long remaining = AAsset_getRemainingLength(asset);
    long n = want < remaining ? want : remaining;
    return AAsset_read(asset, buf, static_cast<size_t>(n));
}

long AssetPosition(void* asset) {
    return AAsset_getLength(asset) - AAsset_getRemainingLength(asset);
}

// Inline affinity selection shared by AND_CurrentThreadAffinityMask
// and ANDRunThread. Syscall numbers TERAMATI arm64: 123 get, 122 set;
// host shortcut uses SYS_sched_* (same semantics).
void ApplyAffinityIndex(int index) {
    int mask = 3;
    syscall(SYS_sched_getaffinity, gettid(), 4, &mask);
    if (mask == 1)
        return;
    int cpu = -1;
    do {
        int bit = 1 << (cpu + 1);
        bool clear = (mask & bit) == 0;
        --index;
        cpu = clear ? 1 : cpu + 1;  // csinc TERAMATI
    } while (index != 0);
    if (cpu > 15)
        return;
    mask = 1 << cpu;
    syscall(SYS_sched_setaffinity, gettid(), 4, &mask);
}

}  // namespace

AndroidFile::AndroidFile()
    : nv(nullptr), fp(nullptr), async(false), createdEmpty(false),
      asyncBuffer(nullptr), asyncRemaining(0),  // +0x20 not init'd in
                                                // original; host shortcut
      // Batch53: subOffset awal 0 (TERAMATI batch52
      // OS_FileOpen 0 subOffset orig=0 rev=-1); subSize -1
      // tetap. OS_FileSubHandle/zip += offset kini tepat.
      pad24(0), nextAsync(nullptr), subSize(-1), subOffset(0) {}

// ---------------------------------------------------------------- file

void OS_FileSetAsyncReadMultiple(int multiple) {
    MaxAsyncReadMultiply = multiple;
}

void AND_FileInitialize() {
    fileMutex = MakeRecursiveMutex();
}

void* OS_MutexCreate(const char* /*name*/) {  // name ignored TERAMATI
    return MakeRecursiveMutex();
}

void AND_FileCleanup() {
    if (fileMutex)
        DestroyMutexBlock(fileMutex);
    fileMutex = nullptr;
}

void OS_MutexDelete(void* mutex) {
    if (mutex)
        DestroyMutexBlock(mutex);
}

void AsyncFileLock() {
    pthread_mutex_lock(static_cast<pthread_mutex_t*>(fileMutex));
}

void OS_MutexObtain(void* mutex) {
    pthread_mutex_lock(static_cast<pthread_mutex_t*>(mutex));
}

void AsyncFileUnlock() {
    pthread_mutex_unlock(static_cast<pthread_mutex_t*>(fileMutex));
}

void OS_MutexRelease(void* mutex) {
    pthread_mutex_unlock(static_cast<pthread_mutex_t*>(mutex));
}

void AND_FileUpdate(double dt) {
    AsyncFileLock();
    double budget = std::max(dt, 0.1);  // constants TERAMATI
    if (budget > 0.0 && AndroidFile::firstAsyncFile) {
        // (int)(budget * 768.0 * 1024) via fcvtzs #10 TERAMATI
        int scaled = static_cast<int>(budget * 768.0 * 1024.0);
        int amount = std::max(MaxAsyncReadMultiply * scaled, 0x1400);
        for (AndroidFile* f = AndroidFile::firstAsyncFile; f;
             f = f->nextAsync)
            f->UpdateRead(amount);
    }
    AsyncFileUnlock();
}

void OS_SetFilePathOffset(const char* path) {
    if (BasePath)
        free(BasePath);
    BasePath = strdup(path);
}

const char* OS_FileGetArchiveName(OSFileArchive archive) {
    return AND_FileGetArchiveName(archive);  // tail branch TERAMATI
}

bool OS_FileFromApk(void** handle) {
    auto* file = static_cast<AndroidFile*>(*handle);
    // QUIRK TERAMATI disasm orig 0x31B7A8 (20 B): ldr x8,[x0];
    // ldr w8,[x8]; cmp w8,#1 -- yang dibandingkan low32
    // pointer nv di AndroidFile+0, BUKAN nv->type (satu deref
    // lebih sedikit dari NvFIsApkFile 0x31B7BC). nv=nullptr
    // (fp langsung) -> true, nv!=nullptr -> hampir selalu
    // true. Rev lama file->nv->type crash signal 11 pada
    // handle fp-langsung (oswrapper_file_tmpfile batch37).
    return static_cast<uint32_t>(
               reinterpret_cast<uintptr_t>(file->nv)) != 1;
}

int OS_FileOpen(OSFileDataArea area, void** out, const char* name,
                OSFileAccessType access) {
    // userArea: storage path + mkdir. TERAMATI.
    bool userArea = (area == OSFDA_User) ||
                    (static_cast<unsigned>(access - 1) < 2);
    auto* file = new AndroidFile();

    if (strncmp(name, ".\\", 2) == 0)
        name += 2;
    if (strncmp(name, "./", 2) == 0)
        name += 2;
    if (!BasePath)
        BasePath = strdup("");

    size_t nameLen = strlen(name);
    size_t baseLen = strlen(BasePath);
    size_t rootLen = strlen(StorageRootBuffer);
    char* path = static_cast<char*>(malloc(nameLen + baseLen + rootLen + 10));
    size_t prefixLen;
    if (userArea) {
        sprintf(path, "%s/%s", StorageRootBuffer, BasePath);
        mkdir(path, 0x1ff);
        prefixLen = rootLen + baseLen + 1;
    } else {
        strcpy(path, BasePath);
        prefixLen = baseLen;
    }
    strcat(path, name);
    // Trim trailing spaces. Original has no lower-bound check.
    char* end = path + strlen(path);
    while (end > path && end[-1] == ' ')
        *--end = '\0';
    for (char* p = strchr(path, '\\'); p; p = strchr(path, '\\'))
        *p = '/';

    switch (access) {
    case OSFAT_Write:
        file->fp = fopen(path, "wb");
        break;
    case OSFAT_ReadWrite:
        file->fp = fopen(path, "rb+");
        if (!file->fp) {
            file->fp = fopen(path, "wb+");
            file->createdEmpty = true;
        }
        break;
    case OSFAT_Read:
    case OSFAT_AsyncRead:
        // TERAMATI disasm orig 0x31b7cc batch52: panggilan
        // pertama NvFOpen(nullptr,...) hanya bila
        // !userArea && name[0]=='/'. Kondisi lama
        // (userArea || name[0]!='/') persis terbalik dan
        // membuat Game/Read relatif sukses di jalur storage
        // polos sebelum panggilan BasePath+asset sempat jalan.
        if (!userArea && name[0] == '/') {
            file->nv = NvFOpen(nullptr, name, false, true);
            if (file->nv)
                break;
        }
        file->nv = NvFOpen(BasePath, path + prefixLen, userArea, true);
        break;
    default:
        break;  // access > 3 opens nothing TERAMATI
    }
    free(path);

    if (!userArea && !file->nv) {
        // Fall back to a file inside a storage ZIP archive.
        ZIPFile* zip = nullptr;
        int index = ZIPFile::FindFromStorage(name, &zip);
        if (index != -1) {
            void* sub = nullptr;
            for (int tries = 20; tries > 0; --tries) {
                if (OS_FileOpen(OSFDA_Game, &sub, zip->name, access) == 0)
                    break;
                usleep(30);
            }
            ZIPFileEntry& entry = zip->entries[index];
            OS_FileSetPosition(sub, entry.offset);
            auto* subFile = static_cast<AndroidFile*>(sub);
            subFile->subSize = entry.size;
            subFile->subOffset += entry.offset;
            if (sub) {
                *out = sub;
                // Original leaks `file` on this path TERAMATI.
                return 0;
            }
        }
    }

    if (access == OSFAT_AsyncRead && file->nv && file->nv->type == 1) {
        AsyncFileLock();
        file->async = true;
        file->nextAsync = AndroidFile::firstAsyncFile;
        AndroidFile::firstAsyncFile = file;
        AsyncFileUnlock();
    }
    if (file->nv || file->fp) {
        *out = file;
        return 0;
    }
    *out = nullptr;
    if (file->async) {
        if (file->asyncBuffer)
            file->AsyncFlush();
        UnlinkAsyncFile(file);
    }
    delete file;
    return 1;
}

void OS_FileSubHandle(void* handle, int offset, int size) {
    auto* file = static_cast<AndroidFile*>(handle);
    OS_FileSetPosition(handle, offset);
    file->subSize = size;
    file->subOffset += offset;  // fresh handle (awal 0): = offset
}

int OS_FileSetPosition(void* handle, int pos) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (file->fp)
        return fseek(file->fp, pos, SEEK_SET) != 0 ? 3 : 0;
    if (!file->nv)
        return 3;
    if (file->async && file->asyncBuffer)
        file->AsyncFlush();
    long target = pos;
    if (file->subSize >= 0)
        target = static_cast<long>(file->subOffset) + pos;
    long rc;
    if (file->nv->type == 1)
        rc = fseek(static_cast<FILE*>(file->nv->handle), target, SEEK_SET);
    else
        rc = AAsset_seek(file->nv->handle, target, SEEK_SET) == -1 ? -1 : 0;
    return rc != 0 ? 3 : 0;
}

int OS_FileClose(void* handle) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (!file)
        return 1;
    if (file->async)
        file->AsyncFlush();
    if (file->fp) {
        fclose(file->fp);
    } else if (file->nv) {
        if (file->nv->type == 1)
            fclose(static_cast<FILE*>(file->nv->handle));
        else
            AAsset_close(file->nv->handle);
        free(file->nv);
    }
    if (file->async) {
        if (file->asyncBuffer)
            file->AsyncFlush();
        UnlinkAsyncFile(file);
    }
    delete file;
    return 0;
}

int OS_FileRead(void* handle, void* buf, int size) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (size == 0)
        return 0;
    if (file->async) {
        if (file->asyncBuffer)
            file->AsyncFlush();
        file->asyncBuffer = buf;
        file->asyncRemaining = size;
        return 0;
    }
    if (file->subSize >= 0) {
        long pos = file->nv->type == 1
                       ? ftell(static_cast<FILE*>(file->nv->handle))
                       : AssetPosition(file->nv->handle);
        int rel = static_cast<int>(pos) - file->subOffset;
        if (rel + size > file->subSize) {
            int avail = file->subSize - rel;
            if (avail < 1)
                return 2;
            if (file->nv->type == 1)
                fread(buf, 1, avail, static_cast<FILE*>(file->nv->handle));
            else
                AssetReadClamped(file->nv->handle, buf, avail);
            return 2;  // short read at sub-file end TERAMATI
        }
    }
    long got;
    if (file->nv && file->nv->type != 1) {
        got = AssetReadClamped(file->nv->handle, buf, size);
    } else {
        FILE* fp = file->nv ? static_cast<FILE*>(file->nv->handle)
                             : file->fp;
        got = static_cast<long>(fread(buf, 1, size, fp));
    }
    if (got == size)
        return 0;
    bool eof;
    if (file->nv && file->nv->type == 1)
        eof = feof(static_cast<FILE*>(file->nv->handle)) != 0;
    else if (file->nv)
        eof = AssetPosition(file->nv->handle) >=
              AAsset_getLength(file->nv->handle);
    else
        eof = file->fp && feof(file->fp) != 0;
    return eof ? 2 : 3;
}

int OS_FileWrite(void* handle, const void* buf, int size) {
    auto* file = static_cast<AndroidFile*>(handle);
    size_t written = fwrite(buf, 1, size, file->fp);
    file->createdEmpty = false;
    return static_cast<int>(written) == size ? 0 : 3;
}

int OS_FileDelete(OSFileDataArea /*area*/, const char* name) {
    // Area ignored, Java result discarded, always 0. TERAMATI.
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jobject* jname = env->NewStringUTF(name);
    env->CallBooleanMethod(
        reinterpret_cast<_jobject*>(s_event_globalThiz),
        reinterpret_cast<_jmethodID*>(s_DeleteFile), jname);
    env->DeleteLocalRef(jname);
    return 0;
}

int OS_FileSize(void* handle) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (file->fp) {
        if (file->createdEmpty)
            return 0;
        long pos = ftell(file->fp);
        fseek(file->fp, 0, SEEK_END);
        long size = ftell(file->fp);
        fseek(file->fp, static_cast<int>(pos), SEEK_SET);
        return static_cast<int>(size);
    }
    if (!file->nv)
        return -1;
    if (file->async) {
        if (file->asyncBuffer)
            file->AsyncFlush();
    } else if (file->subSize >= 0) {
        return file->subSize;
    }
    if (file->nv->type == 1) {
        FILE* fp = static_cast<FILE*>(file->nv->handle);
        long pos = ftell(fp);
        fseek(fp, 0, SEEK_END);
        long size = ftell(fp);
        fseek(fp, static_cast<int>(pos), SEEK_SET);
        return static_cast<int>(size);
    }
    return static_cast<int>(AAsset_getLength(file->nv->handle));
}

int OS_FileGetPosition(void* handle) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (file->fp)
        return static_cast<int>(ftell(file->fp));
    // Original dereferences nv without a null check TERAMATI.
    long pos = file->nv->type == 1
                   ? ftell(static_cast<FILE*>(file->nv->handle))
                   : AssetPosition(file->nv->handle);
    if (file->subSize >= 0)
        pos -= file->subOffset;
    return static_cast<int>(pos);
}

int OS_FileGetState(void* handle) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (file->async && !file->asyncBuffer)
        return 4;  // INFERENSI: async read finished
    return 0;
}

int OS_FileFlush(void* handle) {
    auto* file = static_cast<AndroidFile*>(handle);
    if (file->async)
        return file->AsyncFlush();
    return 0;
}

int OS_FileRename(OSFileDataArea /*area*/, const char* from, const char* to,
                  bool /*overwrite*/) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jobject* jfrom = env->NewStringUTF(from);
    _jobject* jto = env->NewStringUTF(to);
    unsigned char ok = env->CallBooleanMethod(
        reinterpret_cast<_jobject*>(s_event_globalThiz),
        reinterpret_cast<_jmethodID*>(s_FileRename), jfrom, jto);
    env->DeleteLocalRef(jfrom);
    env->DeleteLocalRef(jto);
    return ok ? 0 : 3;
}

void OS_FileSetNoBackup(const char* /*name*/) {}  // no-op TERAMATI

long OS_FileGetDate(OSFileDataArea area, const char* name) {
    size_t len = strlen(name) + strlen(BasePath) +
                 strlen(StorageRootBuffer) + 10;
    char* path = static_cast<char*>(malloc(len));
    if (area == OSFDA_User)
        sprintf(path, "%s/%s", StorageRootBuffer, BasePath);
    else
        strcpy(path, BasePath);
    strcat(path, name);
    struct stat st;
    int rc = stat(path, &st);
    free(path);
    // Original reads st_mtime at bionic offset 0x58; host shortcut
    // uses the field (same semantics).
    return rc == 0 ? static_cast<long>(st.st_mtime) : 0;
}

int OS_FileCreateDirectory(OSFileDataArea /*area*/,
                           const char* /*name*/) {
    return 0;  // always succeeds, creates nothing TERAMATI
}

char** OS_FileListUserFiles() {
    char dirPath[2048];  // original stack buffer 0x200 TERAMATI; host enlarged
    // snprintf is a host shortcut (original sprintf, unbounded).
    snprintf(dirPath, sizeof(dirPath), "%s/%s", StorageRootBuffer,
             BasePath);
    DIR* dir = opendir(dirPath);
    char* block = static_cast<char*>(malloc(0x10800));
    memset(block, 0, 0x800);  // 256 pointers, then string pool
    auto** list = reinterpret_cast<char**>(block);
    char* pool = block + 0x800;
    if (dir) {
        int count = 0;
        while (dirent* ent = readdir(dir)) {
            const char* name = ent->d_name;  // bionic offset 0x13
            if (name[0] == '.')
                continue;
            if (strncmp(name, "fs_", 3) == 0)
                continue;
            // No count/pool bounds in original TERAMATI.
            strcpy(pool, name);
            list[count++] = pool;
            pool += strlen(pool) + 1;
        }
        closedir(dir);
    }
    return list;
}

int AndroidFile::UpdateRead(int amount) {
    AsyncFileLock();
    if (!asyncBuffer) {
        AsyncFileUnlock();
        return 1;
    }
    if (asyncRemaining > amount) {
        if (nv->type == 1)
            fread(asyncBuffer, 1, amount, static_cast<FILE*>(nv->handle));
        else
            AssetReadClamped(nv->handle, asyncBuffer, amount);
        asyncBuffer = static_cast<char*>(asyncBuffer) + amount;
        asyncRemaining -= amount;
        AsyncFileUnlock();
        return 0;
    }
    if (nv->type == 1)
        fread(asyncBuffer, 1, asyncRemaining,
              static_cast<FILE*>(nv->handle));
    else
        AssetReadClamped(nv->handle, asyncBuffer, asyncRemaining);
    asyncBuffer = nullptr;
    AsyncFileUnlock();
    return 1;
}

int AndroidFile::AsyncFlush() {
    AsyncFileLock();
    if (asyncBuffer) {
        if (nv->type == 1)
            fread(asyncBuffer, 1, asyncRemaining,
                  static_cast<FILE*>(nv->handle));
        else
            AssetReadClamped(nv->handle, asyncBuffer, asyncRemaining);
        asyncBuffer = nullptr;
    }
    AsyncFileUnlock();
    return 0;
}

// -------------------------------------------------------------- thread

void AND_ThreadInitialize() {
    if (ANDThread_Initted)
        return;
    pthread_key_create(&ANDThreadStorageKey, &ANDThreadData::Destroy);
    auto* data = static_cast<ANDThreadData*>(malloc(0x18));
    data->fn = nullptr;
    data->arg = nullptr;
    data->value = nullptr;
    pthread_setspecific(ANDThreadStorageKey, data);
    ANDThread_Initted = true;
}

void AND_ThreadCleanup() {
    pthread_key_delete(ANDThreadStorageKey);
}

void AND_CurrentThreadAffinityMask(const char* /*name*/, int index) {
    ApplyAffinityIndex(index);
}

void* ANDRunThread(void* handlePtr) {
    auto* handle = static_cast<ANDThreadHandle*>(handlePtr);
    if (handle->affinityIndex != 0)
        ApplyAffinityIndex(handle->affinityIndex);
    if (handle->name[0] != '\0')
        pthread_setname_np(handle->tid, handle->name);
    pthread_setspecific(ANDThreadStorageKey, handle->data);
    handle->running = 1;
    handle->data->fn(handle->data->arg);
    // strh 1 at +0x68: done=1 and running=0 in one store TERAMATI.
    handle->done = 1;
    handle->running = 0;
    return nullptr;
}

void* OS_ThreadLaunch(unsigned (*fn)(void*), void* arg, unsigned affinity,
                      const char* name, int /*unused*/,
                      OSThreadPriority prio) {
    auto* handle = static_cast<ANDThreadHandle*>(malloc(0x70));
    auto* data = static_cast<ANDThreadData*>(malloc(0x18));
    data->fn = fn;
    data->arg = arg;
    data->value = nullptr;
    if (name)
        strcpy(handle->name, name);  // unbounded TERAMATI
    else
        strcpy(handle->name, "AppThread");
    handle->data = data;
    handle->tid = 0;
    handle->affinityIndex = static_cast<int>(affinity);
    handle->done = 0;
    handle->running = 0;
    pthread_attr_init(&handle->attr);
    size_t stackSize = 0;
    pthread_attr_getstacksize(&handle->attr, &stackSize);  // unused
    int minPrio = sched_get_priority_min(0);
    int maxPrio = sched_get_priority_max(0);
    sched_param param{};
    pthread_attr_getschedparam(&handle->attr, &param);
    switch (prio) {
    case OSTP_Low:
        param.sched_priority = minPrio;
        break;
    case OSTP_Normal:
        param.sched_priority = minPrio + (maxPrio - minPrio) * 2 / 3;
        break;
    case OSTP_High:
        param.sched_priority = minPrio + (maxPrio - minPrio) * 4 / 5;
        break;
    case OSTP_Max:
        param.sched_priority = maxPrio;
        break;
    default:
        break;  // param left as-is TERAMATI
    }
    pthread_attr_setschedparam(&handle->attr, &param);

    // Spawn block handed to NVThreadSpawnProc: handle, entry, name.
    struct Spawn {
        void* handle;
        void* (*entry)(void*);
        char name[0x20];
    };
    auto* spawn = static_cast<Spawn*>(malloc(0x30));
    spawn->handle = handle;
    spawn->entry = &ANDRunThread;
    strncpy(spawn->name, handle->name, 0x1f);
    if (pthread_create(&handle->tid, &handle->attr, &NVThreadSpawnProc,
                       spawn) != 0)
        free(spawn);
    // Runs even when create failed (tid unset) TERAMATI.
    pthread_setschedparam(handle->tid, 0, &param);
    // Original passes `name` even when null TERAMATI; glibc crashes
    // on that, host shortcut falls back to the handle name.
    pthread_setname_np(handle->tid, name ? name : handle->name);
    return handle;
}

void OS_ThreadSetValue(void* value) {
    auto* data = static_cast<ANDThreadData*>(
        pthread_getspecific(ANDThreadStorageKey));
    if (data)
        data->value = value;
}

void* OS_ThreadGetValue() {
    auto* data = static_cast<ANDThreadData*>(
        pthread_getspecific(ANDThreadStorageKey));
    return data ? data->value : nullptr;
}

void OS_ThreadSetStackSize(unsigned /*size*/) {}  // no-op TERAMATI

bool OS_ThreadIsRunning(void* handle) {
    if (!handle)
        return false;
    return static_cast<ANDThreadHandle*>(handle)->running != 0;
}

int OS_ThreadWait(void* handle) {
    if (!handle)
        return 0;
    return pthread_join(static_cast<ANDThreadHandle*>(handle)->tid,
                        nullptr);
}

void OS_ThreadClose(void* handle) {
    auto* h = static_cast<ANDThreadHandle*>(handle);
    pthread_attr_destroy(&h->attr);
    free(h);  // data freed via key destructor TERAMATI
}

bool AND_ThreadOnMain() {
    auto* data = static_cast<ANDThreadData*>(
        pthread_getspecific(ANDThreadStorageKey));
    return data->fn == nullptr;  // no null check in original TERAMATI
}

void ANDThreadData::Destroy(void* p) {
    if (p)
        free(p);
}

// ----------------------------------------------------------- semaphore

void* OS_SemaphoreCreate() {
    // Original malloc(0x10) zeroed (bionic sem_t); host sem_t is
    // larger, shortcut allocates sizeof(sem_t).
    size_t size = sizeof(sem_t) > 0x10 ? sizeof(sem_t) : 0x10;
    auto* sem = static_cast<sem_t*>(malloc(size));
    memset(sem, 0, 0x10);
    sem_init(sem, 0, 0);
    return sem;
}

void OS_SemaphoreDelete(void* sem) {
    sem_destroy(static_cast<sem_t*>(sem));  // block leaked TERAMATI
}

void OS_SemaphorePost(void* sem) {
    sem_post(static_cast<sem_t*>(sem));
}

void OS_SemaphoreWait(void* sem) {
    sem_wait(static_cast<sem_t*>(sem));
}

int OS_SemaphoreTryWait(void* sem) {
    if (sem_trywait(static_cast<sem_t*>(sem)) == -1 && errno == EAGAIN)
        return 0;  // would block
    return 1;      // acquired (or other error) TERAMATI
}

int OS_SemaphoreGet(void* sem) {
    int value = 0;
    sem_getvalue(static_cast<sem_t*>(sem), &value);
    return value;
}
