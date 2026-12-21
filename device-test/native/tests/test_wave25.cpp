// Differential A/B wave 25: integrasi draft proposals belum
// terintegrasi — library2 01/03/08/09 + saveloadetc 04
// (93 simbol langsung) + fclass upgrade (20 simbol langsung),
// di HEAD 5fa4b3b (verified 12.636/18.265).
//
// Accounting (dihitung ulang dari ledger/functions-arm64.csv +
// daftar klaim DT_TEST seluruh native/tests/*.cpp existing di
// HEAD, sebelum file ini ditulis): 26 case, 113 simbol diklaim,
// semuanya unik di dalam file ini, TIDAK ada di daftar klaim
// existing mana pun, status ledger semuanya `reversed` (satu
// baris per nama, tidak ada nama duplikat ledger), dan setiap
// simbol yang diklaim muncul literal di body case-nya serta
// benar-benar dipanggil kedua sisi (langsung, via variabel
// sisi, atau via tabel fn-pointer — dicek per simbol).
// Nama case unik terhadap seluruh file existing. Hanya kelas
// langsung/A dari .md proposal yang diklaim; parsial/tidak-bisa
// tidak masuk daftar klaim mana pun di sini. check(true) hanya
// sesudah panggilan bare-ret kedua sisi, bukan oracle skeleton.
//
//   library2/01-oswrapper-core        6 case   45 simbol
//   library2/03-war-media             2 case    6 simbol
//   library2/08-events-sisa           1 case   23 simbol
//   library2/09-models-sisa           3 case   13 simbol
//   saveloadetc/04-entity-cobject-a   4 case    6 simbol
//   subtotal langsung                            93 simbol
//   fclass/events (upgrade)           3 case    4 simbol
//   fclass/models (upgrade)           1 case    2 simbol
//   fclass/oswrapper-android (upg.)   5 case   13 simbol
//   fclass/war-media (upgrade)        1 case    1 simbol
//   subtotal fclass upgrade                      20 simbol
//   total diklaim di file ini       26 case  113 simbol
//
// Dibuang (tidak diklaim, sesuai klasifikasi .md asal):
// lib01 85 parsial + 3 tidak-bisa (+5 global-ctor milik slice
// 05/06 di luar cakupan); lib03 42 parsial forward JNI;
// lib08 24 parsial + 24 tidak-bisa (ComputeScriptCommandResponse
// parsial sudah ter-cover wave15, tidak diklaim ulang);
// lib09 58 parsial + 14 tidak-bisa; save04 21 parsial;
// fclass sisa parsial/tidak-bisa di scope masing-masing dan
// fclass/game-service 0 langsung (19 parsial + 52 tidak-bisa,
// sengaja tanpa DT_TEST — tidak ada seksi untuknya di sini).
//
// Badan case = badan draft proposal apa adanya, dibungkus
// namespace w25_* per seksi agar helper anonim antar-draft tidak
// tabrakan; penyesuaian hanya: include digabung di atas
// (../framework.h), std::strdup -> strdup (<string.h>, tanpa
// preseden std::strdup di tests existing), #undef PAIR antar
// seksi, dan komentar status draft diperbarui. BELUM TERBUKTI:
// belum di-build/dijalankan di perangkat (cases.inc regenerasi
// oleh build_apk.sh saat integrator build); case yang lulus
// menaikkan tepat simbol daftarnya ke verified, tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <string.h>

#undef PAIR


// ==================================================================
// Asal: proposals/library2/01-oswrapper-core.cpp — 6 case, 45 simbol langsung.
// ==================================================================
namespace w25_lib01 {

// Seksi wave25 (asal draft proposals) — library2 slice 01: OSWrapper-core (133
// reversed; 5 global-ctor L43/L44 dikeluarkan, milik slice 05/06).
// Hanya 45 kelas langsung diklaim; 85 parsial
// + 3 tidak-bisa tidak diklaim (01-oswrapper-core.md). Fixture: tmpfile
// FILE* + AndroidFile crafted (layout L39AndFileThread.h), mutex/
// semaphore pthread asli, fake JNIEnv argumen-eksplisit untuk Init
// (slot FindClass 6, NewGlobalRef 21, GetMethodID 33,
// RegisterNatives 215 — TERAMATI L41/L42), seed global gamepad.
// Belum di-build/dijalankan di perangkat.


namespace {
using u8 = uint8_t;
using u32 = uint32_t;
using i32 = int32_t;
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
// AndroidFile 0x38: nv 0x00, fp 0x08, async 0x10, createdEmpty 0x11,
// asyncBuffer 0x18, asyncRemaining 0x20, nextAsync 0x28,
// subSize 0x30, subOffset 0x34. NvFile: type i32 0x00, handle 0x08.
// Heap agar OS_FileClose (delete file + free nv) sah: b dan nv
// malloc terpisah seperti OS_FileOpen asli.
struct AndroidFileBuf {
    u8* b = nullptr;
    u8* nv = nullptr;
    void init(FILE* fp, bool useNv) {
        b = static_cast<u8*>(std::calloc(1, 0x38));
        nv = static_cast<u8*>(std::calloc(1, 0x10));
        put<i32>(b, 0x30, -1); // subSize whole file
        if (useNv) {
            put<void*>(b, 0x00, nv);
            put<i32>(nv, 0x00, 1); // type 1 = FILE*
            put<void*>(nv, 0x08, fp);
        } else {
            put<void*>(b, 0x08, fp);
        }
    }
};
FILE* makeTmp(const char* data, size_t len) {
    FILE* fp = std::tmpfile();
    if (fp && len) std::fwrite(data, 1, len, fp);
    if (fp) std::rewind(fp);
    return fp;
}
} // namespace

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return

// Stub murni + semaphore + mutex + thread-handle + Destroy.
DT_TEST(lib2os, oswrapper_stubs_sync,
        "_ZN13ANDThreadData7DestroyEPv",
        "_Z14OS_MutexDeletePv",
        "_Z14OS_MutexObtainPv",
        "_Z15OS_MutexReleasePv",
        "_Z18OS_SemaphoreDeletePv",
        "_Z15OS_SemaphoreGetPv",
        "_Z16OS_SemaphorePostPv",
        "_Z19OS_SemaphoreTryWaitPv",
        "_Z16OS_SemaphoreWaitPv",
        "_Z18OS_ServiceCancelAdv",
        "_Z40OS_ServiceLocalNotificationAskPermissionv",
        "_Z14OS_ThreadClosePv",
        "_Z18OS_ThreadIsRunningPv",
        "_Z13OS_ThreadWaitPv",
        "_Z18WarBillingShutdownv") {
    using VoidFn = void (*)();
    using VoidPtrFn = void (*)(void*);
    using IntPtrFn = i32 (*)(void*);
    using BoolPtrFn = bool (*)(void*);
    VoidPtrFn oDestroy, rDestroy, oMutexDel, rMutexDel;
    VoidPtrFn oObtain, rObtain, oRelease, rRelease;
    VoidPtrFn oSemDel, rSemDel, oSemPost, rSemPost, oSemWait, rSemWait;
    IntPtrFn oSemGet, rSemGet, oSemTry, rSemTry, oThreadWait, rThreadWait;
    BoolPtrFn oRunning, rRunning;
    VoidPtrFn oThreadClose, rThreadClose;
    VoidFn oCancel, rCancel, oAsk, rAsk, oShutdown, rShutdown;
    PAIR("_ZN13ANDThreadData7DestroyEPv", oDestroy, rDestroy);
    PAIR("_Z14OS_MutexDeletePv", oMutexDel, rMutexDel);
    PAIR("_Z14OS_MutexObtainPv", oObtain, rObtain);
    PAIR("_Z15OS_MutexReleasePv", oRelease, rRelease);
    PAIR("_Z18OS_SemaphoreDeletePv", oSemDel, rSemDel);
    PAIR("_Z15OS_SemaphoreGetPv", oSemGet, rSemGet);
    PAIR("_Z16OS_SemaphorePostPv", oSemPost, rSemPost);
    PAIR("_Z19OS_SemaphoreTryWaitPv", oSemTry, rSemTry);
    PAIR("_Z16OS_SemaphoreWaitPv", oSemWait, rSemWait);
    PAIR("_Z18OS_ServiceCancelAdv", oCancel, rCancel);
    PAIR("_Z40OS_ServiceLocalNotificationAskPermissionv", oAsk, rAsk);
    PAIR("_Z14OS_ThreadClosePv", oThreadClose, rThreadClose);
    PAIR("_Z18OS_ThreadIsRunningPv", oRunning, rRunning);
    PAIR("_Z13OS_ThreadWaitPv", oThreadWait, rThreadWait);
    PAIR("_Z18WarBillingShutdownv", oShutdown, rShutdown);

    // Stub 4 B (ukuran ledger): opcode ret kedua sisi +
    // panggilan, bukan check(true) vakum.
    {
        VoidFn stubs[][2] = {{oCancel, rCancel}, {oAsk, rAsk},
                             {oShutdown, rShutdown}};
        for (auto& e : stubs)
            for (int side = 0; side < 2; ++side) {
                uint32_t word;
                std::memcpy(&word, (const void*)e[side], 4);
                c.expectEq(word, 0xD65F03C0u,
                           "stub bare-ret opcode");
                e[side]();
            }
    }

    // Destroy = free(p); blok malloc terpisah per sisi.
    oDestroy(std::malloc(0x18));
    rDestroy(std::malloc(0x18));

    // Mutex block 0x30: mutex +0x00, attr +0x28 (bionic layout;
    // di host pthread_mutex_t lebih besar — alokasi 0x80 agar aman,
    // fungsi hanya menyentuh mutex di +0 dan attr di +0x28 asli;
    // BELUM TERBUKTI di bionic, integrator verifikasi ukuran).
    for (int side = 0; side < 2; ++side) {
        void* block = std::calloc(1, 0x80);
        pthread_mutex_init(static_cast<pthread_mutex_t*>(block),
                           nullptr);
        if (side == 0) {
            oObtain(block);
            oRelease(block);
            oMutexDel(block); // destroy + operator delete
        } else {
            rObtain(block);
            rRelease(block);
            rMutexDel(block);
        }
    }
    oMutexDel(nullptr);
    rMutexDel(nullptr);

    // Semaphore: urutan Post/Get/TryWait/Wait/Delete identik.
    for (int side = 0; side < 2; ++side) {
        sem_t* sem = static_cast<sem_t*>(std::malloc(sizeof(sem_t)));
        sem_init(sem, 0, 0);
        auto post = side ? rSemPost : oSemPost;
        auto getv = side ? rSemGet : oSemGet;
        auto tryw = side ? rSemTry : oSemTry;
        auto wait = side ? rSemWait : oSemWait;
        auto del = side ? rSemDel : oSemDel;
        c.expectEq<i32>(getv(sem), 0, "sem awal 0");
        c.expectEq<i32>(tryw(sem), 0, "sem trywait kosong");
        post(sem);
        post(sem);
        c.expectEq<i32>(getv(sem), 2, "sem sesudah 2 post");
        c.expectEq<i32>(tryw(sem), 1, "sem trywait dapat");
        wait(sem);
        c.expectEq<i32>(getv(sem), 0, "sem habis");
        del(sem); // blok bocor di asli (TERAMATI), jangan free ganda
    }

    // Thread handle: running +0x69, tid +0x28, attr +0x30.
    c.check(oRunning(nullptr) == rRunning(nullptr), "IsRunning null");
    c.expectEq<i32>(oThreadWait(nullptr), rThreadWait(nullptr),
                    "ThreadWait null");
    for (int side = 0; side < 2; ++side) {
        u8* handle = static_cast<u8*>(std::calloc(1, 0x70));
        handle[0x69] = 1;
        c.check((side ? rRunning : oRunning)(handle), "IsRunning 1");
        handle[0x69] = 0;
        c.check(!(side ? rRunning : oRunning)(handle), "IsRunning 0");
        pthread_attr_init(
            reinterpret_cast<pthread_attr_t*>(handle + 0x30));
        (side ? rThreadClose : oThreadClose)(handle); // free handle
    }
    // ThreadWait pada thread asli yang sudah selesai.
    for (int side = 0; side < 2; ++side) {
        u8* handle = static_cast<u8*>(std::calloc(1, 0x70));
        pthread_t tid;
        pthread_create(&tid, nullptr,
                       [](void*) -> void* { return nullptr; }, nullptr);
        put<pthread_t>(handle, 0x28, tid);
        c.expectEq<i32>((side ? rThreadWait : oThreadWait)(handle), 0,
                        "ThreadWait join");
        std::free(handle);
    }
}

// AND_FileInitialize/Cleanup + AsyncFileLock/Unlock: fileMutex
// global per sisi; sesudah Initialize lock/unlock harus jalan,
// sesudah Cleanup mutex null (dibaca lewat simbol fileMutex bila
// ter-dlsym; bila tidak, hanya perilaku lock yang dibandingkan).
DT_TEST(lib2os, oswrapper_file_mutex,
        "_Z15AND_FileCleanupv",
        "_Z18AND_FileInitializev",
        "_Z13AsyncFileLockv",
        "_Z15AsyncFileUnlockv") {
    using VoidFn = void (*)();
    VoidFn oCleanup, rCleanup, oInit, rInit;
    VoidFn oLock, rLock, oUnlock, rUnlock;
    PAIR("_Z15AND_FileCleanupv", oCleanup, rCleanup);
    PAIR("_Z18AND_FileInitializev", oInit, rInit);
    PAIR("_Z13AsyncFileLockv", oLock, rLock);
    PAIR("_Z15AsyncFileUnlockv", oUnlock, rUnlock);
    // Cleanup dulu agar keadaan awal sama (mutex mungkin sudah ada
    // dari case lain dalam fork yang sama).
    oCleanup();
    rCleanup();
    oInit();
    rInit();
    oLock(); oLock(); oUnlock(); oUnlock(); // recursive mutex
    rLock(); rLock(); rUnlock(); rUnlock();
    c.check(true, "fileMutex recursive lock/unlock");
    oCleanup();
    rCleanup();
    oCleanup(); // idempoten: fileMutex null
    rCleanup();
    c.check(true, "AND_FileCleanup idempoten");
}

// Keluarga OS_File* di atas tmpfile (fp langsung + nv type=1).
// Async/AAsset tidak diuji di sini (parsial, lihat md).
DT_TEST(lib2os, oswrapper_file_tmpfile,
        "_Z12OS_FileClosePv",
        "_Z22OS_FileCreateDirectory14OSFileDataAreaPKc",
        "_Z12OS_FileFlushPv",
        "_Z14OS_FileFromApkPPv",
        "_Z18OS_FileGetPositionPv",
        "_Z15OS_FileGetStatePv",
        "_Z11OS_FileReadPvS_i",
        "_Z18OS_FileSetNoBackupPKc",
        "_Z18OS_FileSetPositionPvi",
        "_Z11OS_FileSizePv",
        "_Z16OS_FileSubHandlePvii",
        "_Z12OS_FileWritePvPKvi") {
    using IntFn = i32 (*)(void*);
    using ReadFn = i32 (*)(void*, void*, i32);
    using WriteFn = i32 (*)(void*, const void*, i32);
    using PosFn = i32 (*)(void*, i32);
    using SubFn = void (*)(void*, i32, i32);
    using FromApkFn = bool (*)(void**);
    using CreateDirFn = i32 (*)(i32, const char*);
    using NoBackupFn = void (*)(const char*);
    IntFn oClose, rClose, oFlush, rFlush, oGetPos, rGetPos;
    IntFn oState, rState, oSize, rSize;
    ReadFn oRead, rRead;
    WriteFn oWrite, rWrite;
    PosFn oSetPos, rSetPos;
    SubFn oSub, rSub;
    FromApkFn oFromApk, rFromApk;
    CreateDirFn oCreateDir, rCreateDir;
    NoBackupFn oNoBackup, rNoBackup;
    PAIR("_Z12OS_FileClosePv", oClose, rClose);
    PAIR("_Z22OS_FileCreateDirectory14OSFileDataAreaPKc", oCreateDir,
         rCreateDir);
    PAIR("_Z12OS_FileFlushPv", oFlush, rFlush);
    PAIR("_Z14OS_FileFromApkPPv", oFromApk, rFromApk);
    PAIR("_Z18OS_FileGetPositionPv", oGetPos, rGetPos);
    PAIR("_Z15OS_FileGetStatePv", oState, rState);
    PAIR("_Z11OS_FileReadPvS_i", oRead, rRead);
    PAIR("_Z18OS_FileSetNoBackupPKc", oNoBackup, rNoBackup);
    PAIR("_Z18OS_FileSetPositionPvi", oSetPos, rSetPos);
    PAIR("_Z11OS_FileSizePv", oSize, rSize);
    PAIR("_Z16OS_FileSubHandlePvii", oSub, rSub);
    PAIR("_Z12OS_FileWritePvPKvi", oWrite, rWrite);

    for (i32 area : {0, 1, 2, 99})
        c.expectEq<i32>(oCreateDir(area, "x"), rCreateDir(area, "x"),
                        "OS_FileCreateDirectory");
    oNoBackup("x");
    rNoBackup("x");
    c.expectEq<i32>(oClose(nullptr), rClose(nullptr), "FileClose null");

    const char kData[] = "0123456789ABCDEFGHIJ";
    for (int useNv = 0; useNv < 2; ++useNv) {
        AndroidFileBuf a, b;
        FILE* fpA = makeTmp(kData, sizeof kData - 1);
        FILE* fpB = makeTmp(kData, sizeof kData - 1);
        if (!fpA || !fpB) { c.check(false, "tmpfile"); return; }
        a.init(fpA, useNv != 0);
        b.init(fpB, useNv != 0);
        void* ha = a.b;
        void* hb = b.b;
        c.check(oFromApk(&ha) == rFromApk(&hb), "OS_FileFromApk");
        c.expectEq<i32>(oState(a.b), rState(b.b), "OS_FileGetState");
        c.expectEq<i32>(oSize(a.b), rSize(b.b), "OS_FileSize");
        c.expectEq<i32>(oGetPos(a.b), rGetPos(b.b), "OS_FileGetPosition");
        char bufA[32] = {}, bufB[32] = {};
        c.expectEq<i32>(oRead(a.b, bufA, 10), rRead(b.b, bufB, 10),
                        "OS_FileRead 10");
        c.expectMem(bufA, bufB, sizeof bufA, "OS_FileRead isi");
        c.expectEq<i32>(oGetPos(a.b), rGetPos(b.b), "pos sesudah read");
        c.expectEq<i32>(oSetPos(a.b, 5), rSetPos(b.b, 5),
                        "OS_FileSetPosition");
        std::memset(bufA, 0, sizeof bufA);
        std::memset(bufB, 0, sizeof bufB);
        c.expectEq<i32>(oRead(a.b, bufA, 100), rRead(b.b, bufB, 100),
                        "OS_FileRead EOF");
        c.expectMem(bufA, bufB, sizeof bufA, "OS_FileRead EOF isi");
        c.expectEq<i32>(oFlush(a.b), rFlush(b.b), "OS_FileFlush");
        // Sub-handle: offset 4 size 8, lalu baca relatif.
        oSub(a.b, 4, 8);
        rSub(b.b, 4, 8);
        c.expectMem(a.b + 0x30, b.b + 0x30, 8, "subSize/subOffset");
        // batch37: Read jalur subSize>=0 deref nv tanpa cek
        // null di KEDUA sisi (orig 0x31C1E8 ldr x8,[x19];
        // ldr w9,[x8]) -- sub-handle hanya sah untuk handle
        // nv (apk), fp-langsung crash orig juga. Baca sub
        // hanya useNv; field sub tetap dibandingkan dua-dua.
        if (useNv) {
            std::memset(bufA, 0, sizeof bufA);
            std::memset(bufB, 0, sizeof bufB);
            c.expectEq<i32>(oRead(a.b, bufA, 100),
                            rRead(b.b, bufB, 100),
                            "OS_FileRead sub EOF");
            c.expectMem(bufA, bufB, sizeof bufA, "sub isi");
        }
        // FileClose men-delete handle + free nv + fclose: sesudah
        // ini a.b/b.b/a.nv/b.nv tidak boleh disentuh lagi.
        c.expectEq<i32>(oClose(a.b), rClose(b.b), "OS_FileClose");
        if (!useNv) { std::free(a.nv); std::free(b.nv); }
    }
    // Write di tmpfile terpisah (fp langsung; nv write tidak ada).
    {
        AndroidFileBuf a, b;
        FILE* fpA = makeTmp("", 0);
        FILE* fpB = makeTmp("", 0);
        if (!fpA || !fpB) { c.check(false, "tmpfile write"); return; }
        a.init(fpA, false);
        b.init(fpB, false);
        a.b[0x11] = b.b[0x11] = 1; // createdEmpty
        c.expectEq<i32>(oWrite(a.b, kData, 20), rWrite(b.b, kData, 20),
                        "OS_FileWrite");
        c.expectEq<int>(a.b[0x11], b.b[0x11], "createdEmpty dibersihkan");
        c.expectEq<i32>(oSize(a.b), rSize(b.b), "size sesudah write");
        std::fclose(fpA);
        std::fclose(fpB);
        std::free(a.b); std::free(b.b);
        std::free(a.nv); std::free(b.nv);
    }
}

// Diag batch37 (0 klaim): belah oswrapper_file_tmpfile per
// tahap. CreateDirectory (8 B tail ret 0) + SetNoBackup
// (4 B ret) tidak menyentuh BasePath/StorageRootBuffer/JNI
// (TERAMATI ukuran+disasm), jadi seed storage root tidak
// diperlukan untuk 12 simbol case ini.
DT_TEST(lib2os, oswrapper_diag_dir_nobackup) {
    using CreateDirFn = i32 (*)(i32, const char*);
    using NoBackupFn = void (*)(const char*);
    using IntFn = i32 (*)(void*);
    CreateDirFn oCreateDir, rCreateDir;
    NoBackupFn oNoBackup, rNoBackup;
    IntFn oClose, rClose;
    PAIR("_Z22OS_FileCreateDirectory14OSFileDataAreaPKc",
         oCreateDir, rCreateDir);
    PAIR("_Z18OS_FileSetNoBackupPKc", oNoBackup, rNoBackup);
    PAIR("_Z12OS_FileClosePv", oClose, rClose);
    c.check(true, "w25 diag checkpoint sebelum CreateDir");
    for (i32 area : {0, 1, 2, 99})
        c.expectEq<i32>(oCreateDir(area, "x"),
                        rCreateDir(area, "x"),
                        "diag CreateDirectory");
    c.check(true, "w25 diag checkpoint sesudah CreateDir");
    oNoBackup("x");
    rNoBackup("x");
    c.expectEq<i32>(oClose(nullptr), rClose(nullptr),
                    "diag FileClose null");
    c.check(true, "w25 diag checkpoint sesudah NoBackup");
}
DT_TEST(lib2os, oswrapper_diag_tmpfile_fp) {
    using FromApkFn = bool (*)(void**);
    using IntFn = i32 (*)(void*);
    FromApkFn oFromApk, rFromApk;
    IntFn oState, rState, oSize, rSize, oClose, rClose;
    PAIR("_Z14OS_FileFromApkPPv", oFromApk, rFromApk);
    PAIR("_Z15OS_FileGetStatePv", oState, rState);
    PAIR("_Z11OS_FileSizePv", oSize, rSize);
    PAIR("_Z12OS_FileClosePv", oClose, rClose);
    const char kData[] = "0123456789ABCDEFGHIJ";
    AndroidFileBuf a, b;
    FILE* fpA = makeTmp(kData, sizeof kData - 1);
    FILE* fpB = makeTmp(kData, sizeof kData - 1);
    if (!fpA || !fpB) { c.check(false, "diag tmpfile"); return; }
    a.init(fpA, false); // fp langsung, nv=nullptr
    b.init(fpB, false);
    void* ha = a.b;
    void* hb = b.b;
    c.check(true, "w25 diag checkpoint sebelum FromApk fp");
    c.check(oFromApk(&ha) == rFromApk(&hb), "diag FromApk fp");
    c.check(true, "w25 diag checkpoint sesudah FromApk fp");
    c.expectEq<i32>(oState(a.b), rState(b.b), "diag GetState");
    c.expectEq<i32>(oSize(a.b), rSize(b.b), "diag FileSize");
    c.expectEq<i32>(oClose(a.b), rClose(b.b), "diag FileClose");
    std::free(a.nv);
    std::free(b.nv);
    c.check(true, "w25 diag checkpoint sesudah Close fp");
}

// OSArray dtor x4 + ZIPFile dtor: array {numAlloced,numEntries,
// dataPtr} 0x10, dtor free(dataPtr)+nolkan. ZIPFile 0x128:
// entries OSArray +0x08, filename +0x18, pooledName +0x120.
DT_TEST(lib2os, oswrapper_array_zip_dtor,
        "_ZN7OSArrayI7KeyPairED2Ev",
        "_ZN7OSArrayIP18LeaderboardQueryStED2Ev",
        "_ZN7OSArrayI11MappingPairED2Ev",
        "_ZN7OSArrayIP7ZIPFileED2Ev",
        "_ZN7ZIPFileD1Ev") {
    using DtorFn = void (*)(void*);
    DtorFn oKey, rKey, oLead, rLead, oMap, rMap, oZipArr, rZipArr;
    DtorFn oZip, rZip;
    PAIR("_ZN7OSArrayI7KeyPairED2Ev", oKey, rKey);
    PAIR("_ZN7OSArrayIP18LeaderboardQueryStED2Ev", oLead, rLead);
    PAIR("_ZN7OSArrayI11MappingPairED2Ev", oMap, rMap);
    PAIR("_ZN7OSArrayIP7ZIPFileED2Ev", oZipArr, rZipArr);
    PAIR("_ZN7ZIPFileD1Ev", oZip, rZip);
    DtorFn pairs[][2] = {{oKey, rKey}, {oLead, rLead},
                         {oMap, rMap}, {oZipArr, rZipArr}};
    for (auto& pr : pairs) {
        alignas(16) u8 a[0x10], b[0x10];
        for (int side = 0; side < 2; ++side) {
            u8* arr = side ? b : a;
            std::memset(arr, 0xA5, 0x10);
            put<u32>(arr, 0x00, 4);
            put<u32>(arr, 0x04, 3);
            put<void*>(arr, 0x08, std::malloc(64));
            pr[side](arr);
        }
        c.expectMem(a, b, sizeof a, "OSArray dtor");
        // dataPtr null juga sah.
        std::memset(a, 0, sizeof a);
        std::memset(b, 0, sizeof b);
        pr[0](a);
        pr[1](b);
        c.expectMem(a, b, sizeof a, "OSArray dtor null");
    }
    // ZIPFile: dua jalur pooledName ada / entries filename.
    for (int scenario = 0; scenario < 2; ++scenario) {
        alignas(16) u8 a[0x128], b[0x128];
        for (int side = 0; side < 2; ++side) {
            u8* z = side ? b : a;
            std::memset(z, 0, sizeof a);
            if (scenario == 0) {
                put<void*>(z, 0x120, strdup("pooled.zip"));
            } else {
                // entries: numAlloced/numEntries +0x08, dataPtr +0x10;
                // ZipEntry stride 0x10, filename +0x08.
                u8* entries = static_cast<u8*>(std::calloc(2, 0x10));
                put<void*>(entries, 0x08, strdup("a.txt"));
                put<void*>(entries + 0x10, 0x08, strdup("b.txt"));
                put<u32>(z, 0x08, 2);
                put<u32>(z, 0x0C, 2);
                put<void*>(z, 0x10, entries);
            }
            (side ? rZip : oZip)(z);
        }
        c.expectMem(a, b, sizeof a, "ZIPFile dtor");
    }
}

// Gamepad state global: lastGamepadType/Mask/Axis di-seed kedua
// sisi (simbol plain, TERAMATI L41), restore sesudah.
DT_TEST(lib2os, oswrapper_gamepad_state,
        "_Z14OS_GamepadAxisjj",
        "_Z16OS_GamepadButtonjj",
        "_Z21OS_GamepadIsConnectedjP13OSGamepadType") {
    using AxisFn = float (*)(unsigned int, unsigned int);
    using ButtonFn = bool (*)(unsigned int, unsigned int);
    using ConnFn = bool (*)(unsigned int, i32*);
    AxisFn oAxis, rAxis;
    ButtonFn oButton, rButton;
    ConnFn oConn, rConn;
    PAIR("_Z14OS_GamepadAxisjj", oAxis, rAxis);
    PAIR("_Z16OS_GamepadButtonjj", oButton, rButton);
    PAIR("_Z21OS_GamepadIsConnectedjP13OSGamepadType", oConn, rConn);
    i32* typeO = c.orig<i32*>("lastGamepadType");
    i32* typeR = c.rev<i32*>("lastGamepadType");
    u32* maskO = c.orig<u32*>("lastGamepadMask");
    u32* maskR = c.rev<u32*>("lastGamepadMask");
    float* axisO = c.orig<float*>("lastGamepadAxis");
    float* axisR = c.rev<float*>("lastGamepadAxis");
    if (!typeO || !typeR || !maskO || !maskR || !axisO || !axisR) {
        c.check(false, "gamepad globals");
        return;
    }
    i32 savedTypeO[4], savedTypeR[4];
    u32 savedMaskO[4], savedMaskR[4];
    float savedAxisO[24], savedAxisR[24];
    std::memcpy(savedTypeO, typeO, sizeof savedTypeO);
    std::memcpy(savedTypeR, typeR, sizeof savedTypeR);
    std::memcpy(savedMaskO, maskO, sizeof savedMaskO);
    std::memcpy(savedMaskR, maskR, sizeof savedMaskR);
    std::memcpy(savedAxisO, axisO, sizeof savedAxisO);
    std::memcpy(savedAxisR, axisR, sizeof savedAxisR);
    const i32 types[4] = {-1, 0, 1, 7};
    const u32 masks[4] = {0, 1, 0x80000000u, 0xDEADBEEFu};
    for (int i = 0; i < 4; ++i) {
        typeO[i] = typeR[i] = types[i];
        maskO[i] = maskR[i] = masks[i];
        for (int j = 0; j < 6; ++j)
            axisO[i * 6 + j] = axisR[i * 6 + j] =
                (float)(i * 10 + j) * 0.25f - 1.0f;
    }
    for (unsigned int i = 0; i < 4; ++i) {
        i32 outA = -99, outB = -99;
        c.check(oConn(i, &outA) == rConn(i, &outB), "GamepadIsConnected");
        c.expectEq<i32>(outA, outB, "GamepadIsConnected out");
        c.check(oConn(i, nullptr) == rConn(i, nullptr),
                "GamepadIsConnected out null");
        for (unsigned int btn : {0u, 1u, 31u, 32u, 100u})
            c.check(oButton(i, btn) == rButton(i, btn), "GamepadButton");
        for (unsigned int ax : {0u, 0x3Fu, 0x40u, 0x45u, 0x46u, 100u})
            c.expectF32(oAxis(i, ax), rAxis(i, ax), "GamepadAxis");
    }
    std::memcpy(typeO, savedTypeO, sizeof savedTypeO);
    std::memcpy(typeR, savedTypeR, sizeof savedTypeR);
    std::memcpy(maskO, savedMaskO, sizeof savedMaskO);
    std::memcpy(maskR, savedMaskR, sizeof savedMaskR);
    std::memcpy(axisO, savedAxisO, sizeof savedAxisO);
    std::memcpy(axisR, savedAxisR, sizeof savedAxisR);
}

// Fake JNIEnv untuk Init keluarga War*: capture FindClass /
// NewGlobalRef / GetMethodID / RegisterNatives (nama+sig+jumlah;
// fnPtr native method beda alamat sisi sah, hanya non-null dicek).
namespace {
struct JniCapture {
    std::vector<std::string> log;
};
JniCapture g_jniCap;
int g_jniClass;
int g_jniGlobal;
void* capFindClass(void*, const char* name) {
    g_jniCap.log.push_back(std::string("FindClass:") + name);
    return &g_jniClass;
}
void* capNewGlobalRef(void*, void* obj) {
    g_jniCap.log.push_back(
        obj == &g_jniClass ? "NewGlobalRef:cls" : "NewGlobalRef:obj");
    return &g_jniGlobal;
}
void* capGetMethodID(void*, void*, const char* name, const char* sig) {
    g_jniCap.log.push_back(std::string("GetMethodID:") + name + sig);
    uintptr_t h = 0x2000;
    for (const char* p = name; *p; ++p) h = h * 31 + (u8)*p;
    return reinterpret_cast<void*>(h);
}
struct NativeMethod {
    const char* name;
    const char* signature;
    void* fnPtr;
};
i32 capRegisterNatives(void*, void*, const NativeMethod* methods,
                       i32 count) {
    for (i32 i = 0; i < count; ++i)
        g_jniCap.log.push_back(std::string("RegisterNatives:") +
                               methods[i].name + methods[i].signature +
                               (methods[i].fnPtr ? ":fn" : ":null"));
    return 0;
}
struct FakeJniEnv {
    void* table[234];
    void* envPtr;
    FakeJniEnv() {
        std::memset(table, 0, sizeof table);
        table[6] = reinterpret_cast<void*>(&capFindClass);
        table[21] = reinterpret_cast<void*>(&capNewGlobalRef);
        table[33] = reinterpret_cast<void*>(&capGetMethodID);
        table[215] = reinterpret_cast<void*>(&capRegisterNatives);
        envPtr = table;
    }
};
} // namespace

DT_TEST(lib2os, oswrapper_war_init_fake_jni,
        "Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob",
        "Java_com_wardrumstudios_utils_WarService_jniWarService",
        "_Z14WarBillingInitP7_JNIEnv",
        "_Z14WarGamepadInitP7_JNIEnv",
        "_Z11WarHttpInitP7_JNIEnv",
        "_Z15WarKeyboardInitP7_JNIEnv") {
    using InitFn = void (*)(void*);
    using JniFn = void (*)(void*, void*);
    struct Entry {
        const char* mangled;
        bool twoArgs;
    };
    const Entry entries[] = {
        {"Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob", true},
        {"Java_com_wardrumstudios_utils_WarService_jniWarService", true},
        {"_Z14WarBillingInitP7_JNIEnv", false},
        {"_Z14WarGamepadInitP7_JNIEnv", false},
        {"_Z11WarHttpInitP7_JNIEnv", false},
        {"_Z15WarKeyboardInitP7_JNIEnv", false},
    };
    FakeJniEnv env;
    int thizSentinel = 0;
    for (const Entry& e : entries) {
        InitFn o, r;
        if (!c.pair(e.mangled, o, r)) continue;
        g_jniCap.log.clear();
        if (e.twoArgs)
            reinterpret_cast<JniFn>(o)(&env.envPtr, &thizSentinel);
        else
            o(&env.envPtr);
        std::vector<std::string> origLog = g_jniCap.log;
        g_jniCap.log.clear();
        if (e.twoArgs)
            reinterpret_cast<JniFn>(r)(&env.envPtr, &thizSentinel);
        else
            r(&env.envPtr);
        c.check(!origLog.empty(), e.mangled);
        c.expectEq<int>((int)g_jniCap.log.size(), (int)origLog.size(),
                        e.mangled);
        for (size_t i = 0; i < origLog.size() && i < g_jniCap.log.size();
             ++i)
            c.check(origLog[i] == g_jniCap.log[i], origLog[i].c_str());
    }
}

} // namespace w25_lib01
#undef PAIR

// ==================================================================
// Asal: proposals/library2/03-war-media.cpp — 2 case, 6 simbol langsung.
// ==================================================================
namespace w25_lib03 {

// Seksi wave25 (asal draft proposals) — library2 slice 03: war_media (48 reversed).
// Hanya kelas langsung yang diklaim di DT_TEST;
// 42 forward JNI lain parsial (lihat 03-war-media.md) dan TIDAK
// diklaim di sini. Pola fake-JNIEnv argumen-eksplisit: 04-nv-libs.cpp
// + test_wave20.cpp (slot FindClass=6, GetMethodID=33 TERAMATI
// L46WarMedia.h). Belum di-build/dijalankan di perangkat.


namespace {

// Capture urutan FindClass/GetMethodID dari AND_MovieInit.
struct Capture {
    std::vector<std::string> log;
};
Capture g_cap;
int g_classSentinel;
void* fakeFindClass(void*, const char* name) {
    g_cap.log.push_back(std::string("FindClass:") + name);
    return &g_classSentinel;
}
void* fakeGetMethodID(void*, void* cls, const char* name,
                      const char* sig) {
    g_cap.log.push_back(std::string("GetMethodID:") + name + sig +
                        (cls == &g_classSentinel ? ":cls-ok"
                                                 : ":cls-BAD"));
    // methodID sentinel = hash nama (stabil, pola wave20).
    uintptr_t h = 0x1000;
    for (const char* p = name; *p; ++p) h = h * 33 + (unsigned char)*p;
    return reinterpret_cast<void*>(h);
}
struct FakeEnv {
    void* table[234];
    void* envPtr; // _JNIEnv { functions }
    FakeEnv() {
        std::memset(table, 0, sizeof table);
        table[6] = reinterpret_cast<void*>(&fakeFindClass);
        table[33] = reinterpret_cast<void*>(&fakeGetMethodID);
        envPtr = table;
    }
};

} // namespace

// AND_MovieInit: env eksplisit, 1 FindClass + 46 GetMethodID dalam
// urutan tetap; capture kedua sisi harus identik persis (nama, sig,
// urutan). Cache jmethodID per sisi tidak dibaca (global lokal orig
// tak ter-dlsym) — yang dibandingkan urutan lookup-nya, itu badan
// fungsinya. BELUM TERBUKTI di perangkat.
DT_TEST(lib2war, war_media_movie_init,
        "_Z13AND_MovieInitP7_JNIEnv") {
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair("_Z13AND_MovieInitP7_JNIEnv", o, r)) return;
    FakeEnv env;
    g_cap.log.clear();
    o(&env.envPtr);
    std::vector<std::string> origLog = g_cap.log;
    g_cap.log.clear();
    r(&env.envPtr);
    c.expectEq<int>((int)origLog.size(), 47, "MovieInit 1+46 lookup");
    c.expectEq<int>((int)g_cap.log.size(), (int)origLog.size(),
                    "MovieInit lookup count rev");
    for (size_t i = 0; i < origLog.size() && i < g_cap.log.size();
         ++i)
        c.check(origLog[i] == g_cap.log[i], origLog[i].c_str());
}

// Stub murni + getter JNI tanpa Java: tanpa NVThreadInit, env kedua
// sisi nullptr (L30NvMisc.cpp); AND_GetJNIFunc mengembalikan alamat
// NVThreadGetCurrentJNIEnv masing-masing sisi (beda alamat sah,
// yang dibandingkan: non-null + hasil panggilnya sama-sama nullptr).
DT_TEST(lib2war, war_media_stubs,
        "_Z10AND_GetJNIv",
        "_Z14AND_GetJNIFuncv",
        "_Z16IsCloudAvailablev",
        "_Z17LoadGameFromCloudjPi",
        "_Z21OS_SendStatEventFlushv") {
    using GetJniFn = void* (*)();
    using BoolFn = bool (*)();
    using LoadFn = char* (*)(unsigned int, int*);
    using VoidFn = void (*)();
    GetJniFn oGet, rGet, oFunc, rFunc;
    BoolFn oCloud, rCloud;
    LoadFn oLoad, rLoad;
    VoidFn oFlush, rFlush;
    if (!c.pair("_Z10AND_GetJNIv", oGet, rGet)) return;
    if (!c.pair("_Z14AND_GetJNIFuncv", oFunc, rFunc)) return;
    if (!c.pair("_Z16IsCloudAvailablev", oCloud, rCloud)) return;
    if (!c.pair("_Z17LoadGameFromCloudjPi", oLoad, rLoad)) return;
    if (!c.pair("_Z21OS_SendStatEventFlushv", oFlush, rFlush))
        return;
    c.check(oGet() == rGet(), "AND_GetJNI tanpa JVM sama");
    void* of = oFunc();
    void* rf = rFunc();
    c.check(of != nullptr && rf != nullptr, "AND_GetJNIFunc non-null");
    if (of && rf) {
        using EnvFn = void* (*)();
        void* oe = reinterpret_cast<EnvFn>(of)();
        void* re = reinterpret_cast<EnvFn>(rf)();
        c.check(oe == re, "GetJNIFunc() hasil sama tanpa JVM");
    }
    for (int i = 0; i < 4; ++i)
        c.check(oCloud() == rCloud(), "IsCloudAvailable");
    const unsigned int slots[] = {0u, 1u, 7u, 0xFFFFFFFFu};
    for (unsigned int s : slots) {
        int oSize = 12345, rSize = 12345;
        char* op = oLoad(s, &oSize);
        char* rp = rLoad(s, &rSize);
        c.check(op == rp && op == nullptr, "LoadGameFromCloud null");
        c.expectEq<int>(oSize, rSize, "LoadGameFromCloud size utuh");
        c.check(oLoad(s, nullptr) == rLoad(s, nullptr),
                "LoadGameFromCloud size=null");
    }
    oFlush();
    rFlush();
    c.check(true, "OS_SendStatEventFlush bare ret kedua sisi");
}

} // namespace w25_lib03
#undef PAIR

// ==================================================================
// Asal: proposals/library2/08-events-sisa.cpp — 1 case, 23 simbol langsung.
// ==================================================================
namespace w25_lib08 {

// Seksi wave25 (asal draft proposals) — library2 slice 08: Events sisa (71 reversed).
// Hanya 23 Compute*Response kelas langsung
// diklaim; 24 parsial + 24 tidak tidak diklaim (08-events-sisa.md).
// Fixture: handler 0x60 (m_pPed +0x00, response slots +0x38..0x58),
// ped crafted (intel +0x538, flags +0x584, health +0x6AC, vehicle
// +0x708, pedType +0x720), event crafted (taskType i16 +0x0E, ptr
// +0x10/+0x18/+0x20 ke dummy bersama), fake CTask pool stride 0xA8
// dipasang ke CPools::ms_pTaskPool kedua sisi (pola test_tasks.cpp).
// Pointer response dibandingkan sebagai offset pool; vtable lane
// task dinolkan sebelum memcmp. srand + CTimer di-seed identik.
// Belum di-build/dijalankan di perangkat.


namespace {
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;
template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
};
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
struct PoolHead {
    void* objects;
    u8* byteMap;
    i32 size;
    i32 freeIndex;
    u8 pad[8];
};
static_assert(sizeof(PoolHead) == 0x20, "pool head");
struct FakeTaskPool {
    static constexpr int kSlots = 16;
    static constexpr int kStride = 0xA8;
    alignas(16) u8 storage[kSlots * kStride];
    u8 flags[64];
    PoolHead head{};
    void** slot = nullptr;
    void* saved = nullptr;
    bool install(dt::Ctx& c, bool origSide) {
        slot = origSide
                   ? c.orig<void**>("_ZN6CPools12ms_pTaskPoolE")
                   : c.rev<void**>("_ZN6CPools12ms_pTaskPoolE");
        if (!slot) { c.check(false, "ms_pTaskPool"); return false; }
        saved = *slot;
        *slot = &head;
        return true;
    }
    void reset() {
        std::memset(storage, 0xA5, sizeof storage);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<u8>(0x80 | (i & 0x7F));
        head.objects = storage;
        head.byteMap = flags;
        head.size = kSlots;
        head.freeIndex = 0;
        std::memset(head.pad, 0x3C, sizeof head.pad);
    }
    long offsetOf(const void* p) const {
        if (!p) return -1;
        long d = static_cast<long>(static_cast<const u8*>(p) - storage);
        return (d >= 0 && d < (long)sizeof storage) ? d : -2;
    }
    ~FakeTaskPool() { if (slot) *slot = saved; }
};

// Satu sisi fixture. Dummy entity bersama (alamat sama kedua sisi)
// agar pointer lane di task hasil ctor sebanding bitwise.
struct Side {
    Buf<0x60> handler;
    Buf<0x800> ped;
    Buf<0x400> intel;
    Buf<0x60> event;
    FakeTaskPool pool;
};
Buf<0x800> g_dummy;      // partner/target/vehicle bersama
void* g_fakeVt[32];      // vtable event palsu (slot 11 = GetSourceEntity)
void* fakeGetSource(void*) { return g_dummy.b; }

void seedSide(Side& s, i16 taskType) {
    s.handler.zero();
    s.ped.zero();
    s.intel.zero();
    s.event.zero();
    s.pool.reset();
    put<void*>(s.handler.b, 0x00, s.ped.b);
    // Response slots sentinel non-null agar penimpaan teramati.
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u})
        put<void*>(s.handler.b, off, g_dummy.b);
    put<void*>(s.ped.b, 0x538, s.intel.b);
    put<i32>(s.ped.b, 0x720, 2); // pedType bukan player
    put<void*>(s.event.b, 0x00, g_fakeVt);
    put<i16>(s.event.b, 0x0E, taskType);
    put<void*>(s.event.b, 0x10, g_dummy.b);
    put<void*>(s.event.b, 0x18, g_dummy.b);
    put<void*>(s.event.b, 0x20, g_dummy.b);
    put<i32>(s.event.b, 0x28, 0x11223344);
}

// Bandingkan hasil kedua sisi sesudah satu panggilan Compute*.
void compareSides(dt::Ctx& c, Side& a, Side& b, const char* what) {
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u}) {
        long oa = a.pool.offsetOf(get<void*>(a.handler.b, off));
        long ob = b.pool.offsetOf(get<void*>(b.handler.b, off));
        // Sentinel dummy bersama = -2 di kedua sisi, sah sama.
        c.expectEq<long>(oa, ob, what);
    }
    c.expectMem(a.pool.flags, b.pool.flags, sizeof a.pool.flags, what);
    c.expectEq<i32>(a.pool.head.freeIndex, b.pool.head.freeIndex, what);
    // Isi pool: nolkan vtable lane tiap slot (alamat beda sisi sah).
    static u8 copyA[sizeof a.pool.storage];
    static u8 copyB[sizeof b.pool.storage];
    std::memcpy(copyA, a.pool.storage, sizeof copyA);
    std::memcpy(copyB, b.pool.storage, sizeof copyB);
    for (int i = 0; i < FakeTaskPool::kSlots; ++i) {
        std::memset(copyA + i * FakeTaskPool::kStride, 0, 8);
        std::memset(copyB + i * FakeTaskPool::kStride, 0, 8);
    }
    c.expectMem(copyA, copyB, sizeof copyA, what);
    // Ped: nolkan lane intel (alamat fixture beda sisi).
    static u8 pedA[0x800], pedB[0x800];
    std::memcpy(pedA, a.ped.b, sizeof pedA);
    std::memcpy(pedB, b.ped.b, sizeof pedB);
    std::memset(pedA + 0x538, 0, 8);
    std::memset(pedB + 0x538, 0, 8);
    c.expectMem(pedA, pedB, sizeof pedA, what);
}
} // namespace

// 23 fungsi langsung, satu driver: tiap fungsi dijalankan pada
// taskType yang relevan (200 = tanpa respons, nilai aktif dari
// badan source, dan nilai tak dikenal) dengan fixture identik.
// batch62 pensiun veto: crash lama, klaim pindah b62_* split test_batch61_unclaimed.cpp
#if 0
DT_TEST(events, events_compute_simple,
        "_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_") {
    using Fn = void (*)(void*, void*, void*, void*);
    struct Entry {
        const char* mangled;
        const char* name;
        i16 activeType; // taskType aktif dari badan source, -1 = abaikan
    };
    const Entry entries[] = {
        {"_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_", "AreaCodes", -1},
        {"_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_", "CarUpsideDown", -1},
        {"_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_", "ChatPartner", -1},
        {"_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_", "CreatePartner", -1},
        {"_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_", "Death", -1},
        {"_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_", "DontJoin", -1},
        {"_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_", "FireNearby", 0x25C},
        {"_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_", "InWater", -1},
        {"_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_", "InteriorUse", -1},
        {"_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_", "LowHealth", 0x201},
        {"_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_", "OnEscalator", -1},
        {"_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_", "OnFire", -1},
        {"_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_", "PassObject", -1},
        {"_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_", "PedSoundQuiet", 0x3A7},
        {"_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_", "PedThreatBadlyLit", 0x3A7},
        {"_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_", "PedToChase", -1},
        {"_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_", "PlayerWanted", -1},
        {"_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_", "ReallyLowHealth", 0x201},
        {"_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_", "SeenCop", 0x3E8},
        {"_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_", "SexyPed", 0x4BC},
        {"_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_", "SignalAtPed", -1},
        {"_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_", "VehicleDied", -1},
        {"_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_", "VehicleToSteal", -1},
    };
    g_dummy.zero();
    for (int i = 0; i < 32; ++i) g_fakeVt[i] = nullptr;
    g_fakeVt[0x58 / 8] = reinterpret_cast<void*>(&fakeGetSource);

    // Seed global yang dibaca ctor task / MakeSmartFlee / timer.
    u32* timerO = c.orig<u32*>("_ZN6CTimer22m_snTimeInMillisecondsE");
    u32* timerR = c.rev<u32*>("_ZN6CTimer22m_snTimeInMillisecondsE");
    float* fleeDistO = c.orig<float*>(
        "_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE");
    float* fleeDistR = c.rev<float*>(
        "_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE");
    if (!timerO || !timerR || !fleeDistO || !fleeDistR) {
        c.check(false, "events globals");
        return;
    }
    u32 savedTimerO = *timerO, savedTimerR = *timerR;
    float savedFleeO = *fleeDistO, savedFleeR = *fleeDistR;
    *timerO = *timerR = 100000;
    *fleeDistO = *fleeDistR = 15.0f;

    Side a, b;
    if (!a.pool.install(c, true) || !b.pool.install(c, false)) return;

    for (const Entry& e : entries) {
        Fn o, r;
        if (!c.pair(e.mangled, o, r)) continue;
        const i16 types[] = {200, e.activeType, 0x38F, 999};
        for (i16 taskType : types) {
            if (taskType < 0 && e.activeType < 0 && taskType != 200)
                continue;
            for (int variant = 0; variant < 3; ++variant) {
                seedSide(a, taskType);
                seedSide(b, taskType);
                // Varian: 0 dasar, 1 ped di kendaraan + player,
                // 2 event ptr null + type partner 3.
                for (Side* s : {&a, &b}) {
                    if (variant == 1) {
                        put<u32>(s->ped.b, 0x584, 1u << 8); // bInVehicle
                        put<void*>(s->ped.b, 0x708, g_dummy.b);
                        put<i32>(s->ped.b, 0x720, 0); // player
                        put<float>(s->ped.b, 0x6AC, 55.0f);
                    } else if (variant == 2) {
                        put<void*>(s->event.b, 0x10, nullptr);
                        put<i32>(s->event.b, 0x10, 3);
                        put<void*>(s->event.b, 0x18, g_dummy.b);
                    }
                    // CreatePartner membaca type i32 +0x10: varian 0/1
                    // ptr dummy sebagai int besar -> tanpa respons;
                    // varian 2 type=3 -> PartnerGreet. Death membaca
                    // i32 +0x10 + byte +0x0D.
                    s->event.b[0x0D] = 1;
                }
                std::srand(4242);
                o(a.handler.b, a.event.b, nullptr, nullptr);
                std::srand(4242);
                r(b.handler.b, b.event.b, nullptr, nullptr);
                compareSides(c, a, b, e.name);
            }
        }
    }
    *timerO = savedTimerO;
    *timerR = savedTimerR;
    *fleeDistO = savedFleeO;
    *fleeDistR = savedFleeR;
}
#endif

} // namespace w25_lib08
#undef PAIR

// ==================================================================
// Asal: proposals/library2/09-models-sisa.cpp — 3 case, 13 simbol langsung.
// ==================================================================
namespace w25_lib09 {

// Seksi wave25 (asal draft proposals) — library2 slice 09: Models sisa (85 reversed).
// Hanya 13 kelas langsung diklaim; 58 parsial
// + 14 tidak tidak diklaim (lihat 09-models-sisa.md). Pola buffer
// ABI test_models_misc.cpp; rand di-reseed identik per sisi
// (RandFraction = (rand()&0xFFFF)/65536 TERAMATI), plugin offset
// visibility di-seed kedua sisi lalu di-restore.
// Belum di-build/dijalankan di perangkat.


namespace {
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
};
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
// CVehicleModelInfo (VehicleModelInfo.h): m_vehicleType i32 0x6C,
// m_handlingId i16 0x7A, m_numDoors i8 0x7C, m_compRules u32 0x84,
// m_pStructure 0x90; CVehicleStructure m_positions[15] 0x000
// (FRONTSEAT=4 -> +0x30), m_numXtraAtomics i8 0x358.
constexpr size_t kVehType = 0x6C, kHandlingId = 0x7A;
constexpr size_t kNumDoors = 0x7C, kCompRules = 0x84;
constexpr size_t kStructure = 0x90;
} // namespace

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return

// ChooseComponent bebas + member + second. ms_compsToUse di-seed
// kedua sisi; cuaca (rule 2) di-seed bukan-8/16 agar rule 2 invalid
// deterministik; srand identik sebelum tiap panggilan.
DT_TEST(models, models_choose_component,
        "_Z15ChooseComponentii",
        "_ZN17CVehicleModelInfo15ChooseComponentEv",
        "_ZN17CVehicleModelInfo21ChooseSecondComponentEv") {
    using FreeFn = i32 (*)(i32, i32);
    using MemberFn = i32 (*)(void*);
    FreeFn oFree, rFree;
    MemberFn oChoose, rChoose, oSecond, rSecond;
    PAIR("_Z15ChooseComponentii", oFree, rFree);
    PAIR("_ZN17CVehicleModelInfo15ChooseComponentEv", oChoose, rChoose);
    PAIR("_ZN17CVehicleModelInfo21ChooseSecondComponentEv", oSecond,
         rSecond);
    i8* compsO = c.orig<i8*>("_ZN17CVehicleModelInfo13ms_compsToUseE");
    i8* compsR = c.rev<i8*>("_ZN17CVehicleModelInfo13ms_compsToUseE");
    u16* oldWO = c.orig<u16*>("_ZN8CWeather14OldWeatherTypeE");
    u16* oldWR = c.rev<u16*>("_ZN8CWeather14OldWeatherTypeE");
    u16* newWO = c.orig<u16*>("_ZN8CWeather14NewWeatherTypeE");
    u16* newWR = c.rev<u16*>("_ZN8CWeather14NewWeatherTypeE");
    if (!compsO || !compsR || !oldWO || !oldWR || !newWO || !newWR) {
        c.check(false, "choose globals");
        return;
    }
    i8 savedCompsO[2], savedCompsR[2];
    std::memcpy(savedCompsO, compsO, 2);
    std::memcpy(savedCompsR, compsR, 2);
    u16 savedW[4] = {*oldWO, *oldWR, *newWO, *newWR};
    *oldWO = *oldWR = *newWO = *newWR = 0;

    const i32 rules[] = {-1, 0, 1, 2, 3, 4, 5, 100};
    const i32 comps[] = {0, 0x1, 0x321, 0xFFFF, 0x12345678};
    for (i32 rule : rules)
        for (i32 comp : comps)
            for (unsigned seed : {1u, 42u, 12345u}) {
                std::srand(seed);
                i32 ov = oFree(rule, comp);
                std::srand(seed);
                i32 rv = rFree(rule, comp);
                c.expectEq<i32>(ov, rv, "ChooseComponent free");
            }

    // Member: jalur ms_compsToUse, rule valid, dan fallback list.
    struct Scen { i8 use0, use1; u32 compRules; i8 numXtra; };
    const Scen scens[] = {
        {3, -2, 0, 0},          // compsToUse[0] langsung
        {-2, 5, 0, 0},          // second langsung
        {-2, -2, 0x1000, 0},    // rule1, comps 0
        {-2, -2, 0x1321, 4},    // rule1 comps 0x321
        {-2, -2, 0x2000, 4},    // rule2 invalid (cuaca 0)
        {-2, -2, 0x3000, 6},    // rule3
        {-2, -2, 0x4000, 6},    // rule4
        {-2, -2, 0x00000000, 0},
        {-2, -2, 0x00000000, 6},
        {-2, -2, 0x10000000, 6}, // second rule1
        {-2, -2, 0x00001000, 6}, // second: firstRule valid
    };
    for (const Scen& s : scens)
        for (unsigned seed : {7u, 99u}) {
            Buf<0xA0> a, b;
            Buf<0x360> structA, structB;
            a.zero(); b.zero(); structA.zero(); structB.zero();
            put<u32>(a.b, kCompRules, s.compRules);
            put<u32>(b.b, kCompRules, s.compRules);
            put<void*>(a.b, kStructure, structA.b);
            put<void*>(b.b, kStructure, structB.b);
            structA.b[0x358] = structB.b[0x358] = (u8)s.numXtra;
            compsO[0] = compsR[0] = s.use0;
            compsO[1] = compsR[1] = s.use1;
            std::srand(seed);
            i32 ov = oChoose(a.b);
            std::srand(seed);
            i32 rv = rChoose(b.b);
            c.expectEq<i32>(ov, rv, "ChooseComponent member");
            c.expectEq<int>(compsO[0], compsR[0], "ms_compsToUse[0]");
            compsO[0] = compsR[0] = s.use0;
            compsO[1] = compsR[1] = s.use1;
            std::srand(seed);
            ov = oSecond(a.b);
            std::srand(seed);
            rv = rSecond(b.b);
            c.expectEq<i32>(ov, rv, "ChooseSecondComponent");
            c.expectEq<int>(compsO[1], compsR[1], "ms_compsToUse[1]");
        }
    std::memcpy(compsO, savedCompsO, 2);
    std::memcpy(compsR, savedCompsR, 2);
    *oldWO = savedW[0]; *oldWR = savedW[1];
    *newWO = savedW[2]; *newWR = savedW[3];
}

// GetMaximumNumberOfPassengersFromNumberOfDoors: seed
// ms_modelInfoPtrs[modelId] + byte handling mod_HandlingManager
// (stride 0xE0, base +0xE0, byte +1). modelId -1 TIDAK diuji:
// asli membaca ms_modelInfoPtrs[-1] sebelum cek -1 (quirk/UB).
// batch62 pensiun veto: crash lama, klaim pindah b62_* split test_batch61_unclaimed.cpp
#if 0
DT_TEST(models, models_max_passengers,
        "_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi") {
    using Fn = i32 (*)(void*, i32);
    Fn o, r;
    PAIR("_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi",
         o, r);
    void** modelO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    void** modelR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    u8* handlingO = c.orig<u8*>("mod_HandlingManager");
    u8* handlingR = c.rev<u8*>("mod_HandlingManager");
    if (!modelO || !modelR || !handlingO || !handlingR) {
        c.check(false, "passengers globals");
        return;
    }
    struct Scen {
        i32 modelId, vehType;
        i8 doors;
        u8 handlingByte; // bit1 = flag
        float frontX, frontY, frontZ;
    };
    const Scen scens[] = {
        {400, 5, 4, 0, 0, 0, 0},    // boat -> 0
        {400, 11, 4, 0, 0, 0, 0},   // trailer -> 0
        {425, 0, 4, 0, 0, 0, 0},    // doors=1
        {407, 0, 4, 2, 0, 0, 0},    // doors=2 + handling flag
        {508, 0, 4, 0, 0, 0, 0},
        {431, 0, 4, 0, 0, 0, 0},    // -> 8
        {437, 0, 2, 0, 0, 0, 0},    // -> 8
        {400, 0, 4, 0, 0, 0, 0},    // doors-1
        {400, 0, 0, 0, 1.f, 0, 0},  // doors 0, pos x
        {400, 0, 0, 2, 0, 1.f, 0},  // doors 0, handling flag, pos y
        {441, 0, 0, 0, 0, 0, 0},    // -> 0/1 jalur akhir
        {564, 2, 0, 0, 0, 0, 1.f},  // typeMask 0x604, pos z
    };
    for (const Scen& s : scens) {
        Buf<0xA0> infoA, infoB;
        Buf<0x360> structA, structB;
        infoA.zero(); infoB.zero(); structA.zero(); structB.zero();
        for (int side = 0; side < 2; ++side) {
            u8* info = side ? infoB.b : infoA.b;
            u8* st = side ? structB.b : structA.b;
            put<i32>(info, kVehType, s.vehType);
            put<i16>(info, kHandlingId, 3);
            info[kNumDoors] = (u8)s.doors;
            put<void*>(info, kStructure, st);
            put<float>(st, 0x30, s.frontX);
            put<float>(st, 0x34, s.frontY);
            put<float>(st, 0x38, s.frontZ);
        }
        void* savedO = modelO[s.modelId];
        void* savedR = modelR[s.modelId];
        modelO[s.modelId] = infoA.b;
        modelR[s.modelId] = infoB.b;
        size_t hOff = 3 * 0xE0 + 0xE0 + 1;
        u8 savedHO = handlingO[hOff], savedHR = handlingR[hOff];
        handlingO[hOff] = handlingR[hOff] = s.handlingByte;
        // this tidak dipakai selain lewat ModelInfoPtrs (static-ish);
        // tetap kirim buffer info sebagai this kedua sisi.
        i32 ov = o(infoA.b, s.modelId);
        i32 rv = r(infoB.b, s.modelId);
        c.expectEq<i32>(ov, rv, "GetMaximumNumberOfPassengers");
        modelO[s.modelId] = savedO;
        modelR[s.modelId] = savedR;
        handlingO[hOff] = savedHO;
        handlingR[hOff] = savedHR;
    }
}
#endif

// Callback material/atomic murni + SetupLightFlags.
// Plugin offset visibility di-seed 0x80 kedua sisi (id u16 di
// atomic+0x82), di-restore sesudah. Material: color u32 +0x08
// (alpha byte +0x0B). Atomic: objectFlags u8 +0x02, frame +0x08.
// batch62 pensiun veto: crash lama, klaim pindah b62_* split test_batch61_unclaimed.cpp
#if 0
DT_TEST(models, models_material_atomic_cb,
        "_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
        "_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
        "_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv",
        "_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
        "_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
        "_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle",
        "_Z23GetOkAndDamagedAtomicCBP8RwObjectPv",
        "_Z19RemoveWindowAlphaCBP10RpMaterialPv") {
    using CbFn = void* (*)(void*, void*);
    using LightFn = void (*)(void*);
    CbFn oClear, rClear, oAlpha, rAlpha, oHide, rHide, oMove, rMove;
    CbFn oSetFlag, rSetFlag, oPipe, rPipe, oOk, rOk, oRemove, rRemove;
    LightFn oLight, rLight;
    PAIR("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
         oClear, rClear);
    PAIR("_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
         oAlpha, rAlpha);
    PAIR("_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
         oHide, rHide);
    PAIR("_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv",
         oMove, rMove);
    PAIR("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
         oSetFlag, rSetFlag);
    PAIR("_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
         oPipe, rPipe);
    PAIR("_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle",
         oLight, rLight);
    PAIR("_Z23GetOkAndDamagedAtomicCBP8RwObjectPv", oOk, rOk);
    PAIR("_Z19RemoveWindowAlphaCBP10RpMaterialPv", oRemove, rRemove);

    i32* offO = c.orig<i32*>(
        "_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    i32* offR = c.rev<i32*>(
        "_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    u8* lightsO = c.orig<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    u8* lightsR = c.rev<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    if (!offO || !offR || !lightsO || !lightsR) {
        c.check(false, "models cb globals");
        return;
    }
    i32 savedOffO = *offO, savedOffR = *offR;
    *offO = *offR = 0x80;
    u8 savedLightsO[4], savedLightsR[4];
    std::memcpy(savedLightsO, lightsO, 4);
    std::memcpy(savedLightsR, lightsR, 4);

    auto seedAtomic = [](Buf<0x100>& at, u16 id, u8 objFlags) {
        at.zero();
        at.b[0x02] = objFlags;
        put<u16>(at.b, 0x82, id);
    };
    // Set/ClearAtomicFlagCB + HideAll + GetOkAndDamaged.
    const u16 ids[] = {0, 1, 2, 3, 0x2000, 0xFFFF};
    for (u16 id : ids) {
        Buf<0x100> a, b;
        seedAtomic(a, id, 0x5A);
        seedAtomic(b, id, 0x5A);
        void* data = reinterpret_cast<void*>(static_cast<uintptr_t>(0x0002));
        c.check(oSetFlag(a.b, data) == a.b, "SetAtomicFlagCB ret A");
        c.check(rSetFlag(b.b, data) == b.b, "SetAtomicFlagCB ret B");
        c.expectMem(a.b, b.b, sizeof a.b, "SetAtomicFlagCB");
        c.check(oClear(a.b, data) == a.b, "ClearAtomicFlagCB ret A");
        c.check(rClear(b.b, data) == b.b, "ClearAtomicFlagCB ret B");
        c.expectMem(a.b, b.b, sizeof a.b, "ClearAtomicFlagCB");
        for (uintptr_t mask : {0u, 1u, 2u, 0x2000u, 0xFFFFu}) {
            seedAtomic(a, id, 0x5A);
            seedAtomic(b, id, 0x5A);
            void* d = reinterpret_cast<void*>(mask);
            oHide(a.b, d);
            rHide(b.b, d);
            c.expectMem(a.b, b.b, sizeof a.b, "HideAllComponentsAtomicCB");
        }
        void* outA[2] = {nullptr, nullptr};
        void* outB[2] = {nullptr, nullptr};
        seedAtomic(a, id, 0);
        seedAtomic(b, id, 0);
        oOk(a.b, outA);
        rOk(b.b, outB);
        c.check((outA[0] == a.b) == (outB[0] == b.b), "GetOk slot0");
        c.check((outA[1] == a.b) == (outB[1] == b.b), "GetOk slot1");
    }
    // SetRenderPipelinesCB bare ret + MoveObjectsCB (RpAtomicSetFrame:
    // frame lane +0x08; list link RW di +0x10.. ikut berubah identik
    // bila fixture frame sama — bandingkan lane frame saja agar tidak
    // mengklaim layout list RW yang belum terverifikasi di sini).
    {
        Buf<0x100> a, b, frame;
        seedAtomic(a, 7, 0);
        seedAtomic(b, 7, 0);
        frame.zero();
        c.check(oPipe(a.b, nullptr) == a.b, "SetRenderPipelinesCB A");
        c.check(rPipe(b.b, nullptr) == b.b, "SetRenderPipelinesCB B");
        c.expectMem(a.b, b.b, sizeof a.b, "SetRenderPipelinesCB utuh");
        oMove(a.b, frame.b);
        rMove(b.b, frame.b);
        c.check(get<void*>(a.b, 0x08) == frame.b, "MoveObjectsCB frame A");
        c.check(get<void*>(b.b, 0x08) == frame.b, "MoveObjectsCB frame B");
    }
    // HasAlphaMaterialCB + RemoveWindowAlphaCB.
    // StoredMaterial cursor: {ptr,size u64,value u64} stride 0x18
    // (TERAMATI VehicleModelInfo.cpp gStoredMaterials).
    struct Stored { void* ptr; uint64_t size; uint64_t value; };
    const u32 colors[] = {0xFF112233u, 0x00112233u, 0x7F000000u, 0u};
    for (u32 color : colors) {
        Buf<0x40> a, b;
        a.zero(); b.zero();
        put<u32>(a.b, 0x08, color);
        put<u32>(b.b, 0x08, color);
        u8 hasA = 0, hasB = 0;
        void* ra = oAlpha(a.b, &hasA);
        void* rb = rAlpha(b.b, &hasB);
        c.expectEq<int>(hasA, hasB, "HasAlpha flag");
        c.check((ra == nullptr) == (rb == nullptr), "HasAlpha ret null");
        c.check((ra == a.b) == (rb == b.b), "HasAlpha ret self");

        Stored storeA[2]{}, storeB[2]{};
        Stored* cursorA = storeA;
        Stored* cursorB = storeB;
        oRemove(a.b, &cursorA);
        rRemove(b.b, &cursorB);
        c.expectMem(a.b, b.b, sizeof a.b, "RemoveWindowAlpha material");
        c.expectEq<long>(cursorA - storeA, cursorB - storeB,
                         "RemoveWindowAlpha cursor");
        if (cursorA > storeA && cursorB > storeB) {
            c.check(storeA[0].ptr == a.b + 0x08, "stored ptr A");
            c.check(storeB[0].ptr == b.b + 0x08, "stored ptr B");
            c.check(storeA[0].size == storeB[0].size, "stored size");
            c.check(storeA[0].value == storeB[0].value, "stored value");
        }
    }
    // SetupLightFlags: vehicle flags byte +0x720 -> ms_lightsOn[4].
    for (int v = 0; v < 256; ++v) {
        Buf<0x730> veh;
        veh.zero();
        veh.b[0x720] = (u8)v;
        std::memset(lightsO, 0xEE, 4);
        std::memset(lightsR, 0xEE, 4);
        oLight(veh.b);
        rLight(veh.b);
        c.expectMem(lightsO, lightsR, 4, "SetupLightFlags");
    }
    *offO = savedOffO;
    *offR = savedOffR;
    std::memcpy(lightsO, savedLightsO, 4);
    std::memcpy(lightsR, savedLightsR, 4);
}
#endif

} // namespace w25_lib09
#undef PAIR

// ==================================================================
// Asal: proposals/saveloadetc/04-entity-cobject-a.cpp — 4 case, 6 simbol langsung.
// ==================================================================
namespace w25_save04 {

// Seksi wave25 (asal draft proposals) — saveloadetc slice 04: entity CObject paruh
// pertama (27 reversed, demangled < CObject::ProcessControl();
// PreRender ikut di sini sebagai batas, duplikat baris batas 05).
// Hanya 6 kelas langsung diklaim; 21 parsial
// tidak diklaim (lihat 04-entity-cobject-a.md). Pola fixture sama
// dengan 05-entity-cobject-b.cpp (buffer ABI, fake pool ptr-node,
// seed aRopes/ms_modelInfoPtrs kedua sisi, restore global).
// Belum di-build/dijalankan di perangkat.


namespace {
using u8 = uint8_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;
template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
};
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
// Offset TERAMATI Object.h/Entity.h/Placeable.h (lihat md):
// m_pMat 0x18, modelIndex i16 0x32, controlNode 0x198,
// createdBy 0x1A0, objectFlags 0x1A4 (canBeTargetted bit9).
constexpr size_t kMat = 0x18, kModel = 0x32;
constexpr size_t kControlNode = 0x198, kCreatedBy = 0x1A0;
constexpr size_t kOFlags = 0x1A4;

struct GlobalSlot {
    void** slot = nullptr;
    void* saved = nullptr;
    bool install(dt::Ctx& c, const char* mangled, bool origSide,
                 void* value) {
        slot = origSide ? c.orig<void**>(mangled)
                        : c.rev<void**>(mangled);
        if (!slot) { c.check(false, mangled); return false; }
        saved = *slot;
        *slot = value;
        return true;
    }
    ~GlobalSlot() { if (slot) *slot = saved; }
};
struct PoolHead {
    void* objects;
    u8* byteMap;
    i32 size;
    i32 freeIndex;
    u8 pad[8];
};
static_assert(sizeof(PoolHead) == 0x20, "pool head");
template <size_t kStride, int kSlots = 8> struct FakePool {
    alignas(16) u8 storage[kSlots * kStride];
    u8 flags[64];
    PoolHead head{};
    void reset(i32 freeIndex) {
        std::memset(storage, 0xA5, sizeof storage);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<u8>(0x80 | (i & 0x7F));
        head.objects = storage;
        head.byteMap = flags;
        head.size = kSlots;
        head.freeIndex = freeIndex;
        std::memset(head.pad, 0x3C, sizeof head.pad);
    }
    u8* slot(int i) { return storage + i * kStride; }
    long offsetOf(const void* p) const {
        if (!p) return -1;
        long d = static_cast<long>(static_cast<const u8*>(p) - storage);
        return (d >= 0 && d < (long)sizeof storage) ? d : -2;
    }
};
} // namespace

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return

// CanBeDeleted (switch createdBy; quirk 2 -> 0x100 terpotong Bool8)
// + CanBeTargetted (bit9 objectFlags). Sweep penuh byte createdBy
// dan pola flag acak deterministik.
DT_TEST(entity, object_a_can_flags,
        "_ZN7CObject12CanBeDeletedEv",
        "_ZN7CObject14CanBeTargettedEv") {
    using Fn = unsigned char (*)(void*);
    Fn oDel, rDel, oTgt, rTgt;
    PAIR("_ZN7CObject12CanBeDeletedEv", oDel, rDel);
    PAIR("_ZN7CObject14CanBeTargettedEv", oTgt, rTgt);
    Buf<0x1F8> a, b;
    for (int v = 0; v < 256; ++v) {
        a.zero(); b.zero();
        a.b[kCreatedBy] = b.b[kCreatedBy] = (u8)v;
        u32 flags = (u32)c.rng();
        put<u32>(a.b, kOFlags, flags);
        put<u32>(b.b, kOFlags, flags);
        c.expectEq<int>(oDel(a.b), rDel(b.b), "CanBeDeleted");
        c.expectEq<int>(oTgt(a.b), rTgt(b.b), "CanBeTargetted");
    }
}

// AddToControlCodeList: node dari fake CPtrNodeDoubleLink pool
// (stride 0x18), head global di-seed per sisi (kosong / satu node
// lama). Bandingkan link sebagai offset pool + flags/freeIndex.
DT_TEST(entity, object_a_control_list,
        "_ZN7CObject20AddToControlCodeListEv") {
    using Fn = void (*)(void*);
    Fn o, r;
    PAIR("_ZN7CObject20AddToControlCodeListEv", o, r);
    for (int scenario = 0; scenario < 2; ++scenario) {
        FakePool<0x18> poolA, poolB;
        poolA.reset(0);
        poolB.reset(0);
        Buf<0x1F8> a, b;
        a.zero(); b.zero();
        // Skenario 1: head lama di slot 3 (pool freeIndex tetap 0,
        // alokasi node baru harus sama di kedua sisi).
        void* headA = nullptr;
        void* headB = nullptr;
        if (scenario == 1) {
            std::memset(poolA.slot(3), 0, 0x18);
            std::memset(poolB.slot(3), 0, 0x18);
            headA = poolA.slot(3);
            headB = poolB.slot(3);
        }
        GlobalSlot poolSlotA, poolSlotB, headSlotA, headSlotB;
        if (!poolSlotA.install(c, "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE",
                               true, &poolA.head) ||
            !poolSlotB.install(c, "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE",
                               false, &poolB.head) ||
            !headSlotA.install(c, "_ZN6CWorld29ms_listObjectsWithControlCodeE",
                               true, headA) ||
            !headSlotB.install(c, "_ZN6CWorld29ms_listObjectsWithControlCodeE",
                               false, headB))
            return;
        o(a.b);
        r(b.b);
        c.expectEq<long>(poolA.offsetOf(*headSlotA.slot),
                         poolB.offsetOf(*headSlotB.slot), "list head");
        c.expectEq<long>(poolA.offsetOf(get<void*>(a.b, kControlNode)),
                         poolB.offsetOf(get<void*>(b.b, kControlNode)),
                         "self controlNode");
        long nodeOff = poolA.offsetOf(*headSlotA.slot);
        if (nodeOff >= 0) {
            u8* na = poolA.storage + nodeOff;
            u8* nb = poolB.storage + nodeOff;
            c.check(get<void*>(na, 0x00) == a.b, "node item A");
            c.check(get<void*>(nb, 0x00) == b.b, "node item B");
            c.expectEq<long>(poolA.offsetOf(get<void*>(na, 0x08)),
                             poolB.offsetOf(get<void*>(nb, 0x08)),
                             "node next");
            c.check(get<void*>(na, 0x10) == nullptr &&
                        get<void*>(nb, 0x10) == nullptr,
                    "node prev null");
            if (scenario == 1) {
                c.expectEq<long>(
                    poolA.offsetOf(get<void*>(poolA.slot(3), 0x10)),
                    poolB.offsetOf(get<void*>(poolB.slot(3), 0x10)),
                    "old head prev");
            }
        }
        c.expectMem(poolA.flags, poolB.flags, sizeof poolA.flags,
                    "ptr-node flags");
        c.expectEq<int>(poolA.head.freeIndex, poolB.head.freeIndex,
                        "ptr-node freeIndex");
    }
}

// GetRopeHeight/GetObjectCarriedWithRope: entri aRopes[2] di-seed
// (ID = this per sisi, pola 05 object_rope_seeded), restore sesudah.
// FindRope -1 (tidak ketemu) mengindeks sebelum array di asli:
// sengaja tidak diuji.
DT_TEST(entity, object_a_rope_getters,
        "_ZN7CObject13GetRopeHeightEv",
        "_ZN7CObject24GetObjectCarriedWithRopeEv") {
    using HeightFn = float (*)(void*);
    using CarriedFn = void* (*)(void*);
    HeightFn oH, rH;
    CarriedFn oC, rC;
    PAIR("_ZN7CObject13GetRopeHeightEv", oH, rH);
    PAIR("_ZN7CObject24GetObjectCarriedWithRopeEv", oC, rC);
    u8* ropesO = c.orig<u8*>("_ZN6CRopes6aRopesE");
    u8* ropesR = c.rev<u8*>("_ZN6CRopes6aRopesE");
    if (!ropesO || !ropesR) { c.check(false, "aRopes"); return; }
    constexpr size_t kRopesBytes = 8 * 0x340;
    static u8 savedO[kRopesBytes], savedR[kRopesBytes];
    std::memcpy(savedO, ropesO, kRopesBytes);
    std::memcpy(savedR, ropesR, kRopesBytes);
    Buf<0x1F8> a, b, carriedA, carriedB;
    a.zero(); b.zero(); carriedA.zero(); carriedB.zero();
    auto seed = [](u8* ropes, void* self, void* carried, float h) {
        std::memset(ropes, 0, kRopesBytes);
        u8* rope = ropes + 2 * 0x340;
        put<void*>(rope, 0x300, self);    // ID == (uint64)this
        put<void*>(rope, 0x328, carried); // carried object
        put<float>(rope, 0x330, h);       // winchHeight
    };
    const float heights[] = {0.f, 1.5f, -3.25f, 1000.f};
    for (float h : heights) {
        seed(ropesO, a.b, carriedA.b, h);
        seed(ropesR, b.b, carriedB.b, h);
        c.expectF32(oH(a.b), rH(b.b), "GetRopeHeight");
        c.check(oC(a.b) == carriedA.b, "carried A");
        c.check(rC(b.b) == carriedB.b, "carried B");
    }
    std::memcpy(ropesO, savedO, kRopesBytes);
    std::memcpy(ropesR, savedR, kRopesBytes);
}

// CanBeUsedToTakeCoverBehind: cabang createdBy==2, modelInfo
// atomic-flags 0x7800==0x5800, tinggi col-box, mat zz. ModelInfo
// palsu dengan fake vtable: AsAtomicModelInfoPtr slot 2 (BaseModel
// Info.h) mengembalikan this/null per skenario. MI_FIRE_HYDRANT
// adalah global int (alamat 0x886210 di source) — nilainya dibaca
// dari sisi orig agar cabang hydrant ikut teruji tanpa menebak.
DT_TEST(entity, object_a_take_cover,
        "_ZN7CObject26CanBeUsedToTakeCoverBehindEv") {
    using Fn = unsigned char (*)(void*);
    Fn o, r;
    PAIR("_ZN7CObject26CanBeUsedToTakeCoverBehindEv", o, r);
    void** modelO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    void** modelR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    if (!modelO || !modelR) { c.check(false, "modelInfoPtrs"); return; }
    constexpr int kModelIdx = 402;
    void* savedO = modelO[kModelIdx];
    void* savedR = modelR[kModelIdx];

    // Fake vtable modelInfo: slot 2 = AsAtomicModelInfoPtr.
    // Dua varian fungsi: return this / return nullptr. Fungsi yang
    // sama dipakai kedua sisi (adapter), jadi tidak ada asimetri.
    struct Vt {
        static void* asAtomic(void* self) { return self; }
        static void* asNull(void*) { return nullptr; }
    };
    static void* vtAtomic[16];
    static void* vtNull[16];
    for (int i = 0; i < 16; ++i) vtAtomic[i] = vtNull[i] = nullptr;
    vtAtomic[2] = reinterpret_cast<void*>(&Vt::asAtomic);
    vtNull[2] = reinterpret_cast<void*>(&Vt::asNull);

    struct Scenario {
        u8 createdBy;
        bool atomic;
        uint16_t flags;   // modelInfo +0x2C
        float boxMinZ, boxMaxZ;
        float matZz;
    };
    const Scenario scenarios[] = {
        {2, true, 0, 0.f, 1.f, 1.f},        // createdBy 2 -> 0
        {0, true, 0x5800, 0.f, 1.f, 1.f},   // atomic flags -> 0
        {0, true, 0x5000, 0.f, 1.f, 1.f},   // flags lolos -> zz
        {0, false, 0, 0.f, 1.25f, 1.f},     // tinggi == 1.25 -> 0
        {0, false, 0, 0.f, 0.75f, 1.f},     // tinggi == 0.75 -> 0
        {0, false, 0, -0.5f, 0.5f, 0.9f},   // zz == 0.9 -> 0
        {0, false, 0, -0.5f, 0.5f, 0.91f},  // zz > 0.9 -> 1
        {3, false, 0, 0.f, 2.f, 1.f},       // terlalu tinggi -> 0
    };
    for (const Scenario& s : scenarios) {
        Buf<0x1F8> a, b;
        Buf<0x60> infoA, infoB, colA, colB;
        Buf<0x50> matA, matB;
        a.zero(); b.zero();
        infoA.zero(); infoB.zero(); colA.zero(); colB.zero();
        matA.zero(); matB.zero();
        for (int side = 0; side < 2; ++side) {
            u8* self = side ? b.b : a.b;
            u8* info = side ? infoB.b : infoA.b;
            u8* col = side ? colB.b : colA.b;
            u8* mat = side ? matB.b : matA.b;
            self[kCreatedBy] = s.createdBy;
            put<i16>(self, kModel, (i16)kModelIdx);
            put<void*>(self, kMat, mat);
            put<float>(mat, 0x28, s.matZz); // CMatrix zz (basis z +0x20, zz +0x28)
            put<void*>(info, 0x00, s.atomic ? (void*)vtAtomic
                                            : (void*)vtNull);
            put<uint16_t>(info, 0x2C, s.flags);
            put<void*>(info, 0x30, col); // m_pColModel
            // CColModel m_boxBound di +0: vecMin 0x00, vecMax 0x0C
            // (CBoundingBox; z di +0x08/+0x14).
            put<float>(col, 0x08, s.boxMinZ);
            put<float>(col, 0x14, s.boxMaxZ);
        }
        modelO[kModelIdx] = infoA.b;
        modelR[kModelIdx] = infoB.b;
        c.expectEq<int>(o(a.b), r(b.b), "CanBeUsedToTakeCoverBehind");
    }
    modelO[kModelIdx] = savedO;
    modelR[kModelIdx] = savedR;
}

} // namespace w25_save04
#undef PAIR

// ==================================================================
// Asal: proposals/fclass/events.cpp (upgrade) — 3 case, 4 simbol langsung.
// ==================================================================
namespace w25_fc_events {

// Seksi wave25 (asal draft proposals) — fclass Events upgrade (4 fungsi).
// belum di-build/dijalankan (tugas fclass).
// 23 langsung lain ada di library2/08-events-sisa.cpp; fixture
// meniru slice itu: handler 0x60 (m_pPed +0x00, response slot
// +0x38..+0x58), ped crafted (intel +0x538, flags +0x584, vehicle
// +0x708, pedType +0x720), event crafted, fake CTask pool stride
// 0xA8 ke CPools::ms_pTaskPool kedua sisi. Pointer response
// dibandingkan sebagai offset pool; vtable lane task dinolkan.


namespace {
using u8 = uint8_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
struct PoolHead {
    void* objects;
    u8* byteMap;
    i32 size;
    i32 freeIndex;
    u8 pad[8];
};
static_assert(sizeof(PoolHead) == 0x20, "pool head");
struct FakeTaskPool {
    static constexpr int kSlots = 16;
    static constexpr int kStride = 0xA8;
    alignas(16) u8 storage[kSlots * kStride];
    u8 flags[64];
    PoolHead head{};
    void** slot = nullptr;
    void* saved = nullptr;
    bool install(dt::Ctx& c, bool origSide) {
        slot = origSide ? c.orig<void**>("_ZN6CPools12ms_pTaskPoolE")
                        : c.rev<void**>("_ZN6CPools12ms_pTaskPoolE");
        if (!slot) { c.check(false, "ms_pTaskPool"); return false; }
        saved = *slot;
        *slot = &head;
        return true;
    }
    void reset() {
        std::memset(storage, 0xA5, sizeof storage);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<u8>(0x80 | (i & 0x7F));
        head.objects = storage;
        head.byteMap = flags;
        head.size = kSlots;
        head.freeIndex = 0;
        std::memset(head.pad, 0x3C, sizeof head.pad);
    }
    long offsetOf(const void* p) const {
        if (!p) return -1;
        long d = static_cast<long>(static_cast<const u8*>(p) - storage);
        return (d >= 0 && d < (long)sizeof storage) ? d : -2;
    }
    ~FakeTaskPool() { if (slot) *slot = saved; }
};
struct Side {
    alignas(16) u8 handler[0x60];
    alignas(16) u8 ped[0x800];
    alignas(16) u8 intel[0x400];
    alignas(16) u8 event[0x60];
    alignas(16) u8 matrix[0x40];
    FakeTaskPool pool;
};
alignas(16) u8 g_dummy[0x800]; // entity bersama kedua sisi
void seedSide(Side& s, i16 taskType) {
    std::memset(s.handler, 0, sizeof s.handler);
    std::memset(s.ped, 0, sizeof s.ped);
    std::memset(s.intel, 0, sizeof s.intel);
    std::memset(s.event, 0, sizeof s.event);
    std::memset(s.matrix, 0, sizeof s.matrix);
    s.pool.reset();
    put<void*>(s.handler, 0x00, s.ped);
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u})
        put<void*>(s.handler, off, g_dummy);
    put<void*>(s.ped, 0x538, s.intel);
    put<i32>(s.ped, 0x720, 2); // pedType bukan player
    put<void*>(s.ped, 0x18, s.matrix); // matriks ped (IsHeadOnCollision)
    put<float>(s.matrix, 0x10, 0.0f); // forward row
    put<float>(s.matrix, 0x14, 1.0f);
    put<float>(s.matrix, 0x18, 0.0f);
    put<i16>(s.event, 0x0E, taskType);
    put<void*>(s.event, 0x10, g_dummy);
    put<void*>(s.event, 0x18, g_dummy);
    put<void*>(s.event, 0x20, g_dummy);
}
void compareSides(dt::Ctx& c, Side& a, Side& b, const char* what) {
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u}) {
        long oa = a.pool.offsetOf(get<void*>(a.handler, off));
        long ob = b.pool.offsetOf(get<void*>(b.handler, off));
        c.expectEq<long>(oa, ob, what);
    }
    c.expectMem(a.pool.flags, b.pool.flags, sizeof a.pool.flags, what);
    c.expectEq<i32>(a.pool.head.freeIndex, b.pool.head.freeIndex, what);
    static u8 copyA[sizeof a.pool.storage];
    static u8 copyB[sizeof b.pool.storage];
    std::memcpy(copyA, a.pool.storage, sizeof copyA);
    std::memcpy(copyB, b.pool.storage, sizeof copyB);
    for (int i = 0; i < FakeTaskPool::kSlots; ++i) {
        std::memset(copyA + i * FakeTaskPool::kStride, 0, 8);
        std::memset(copyB + i * FakeTaskPool::kStride, 0, 8);
    }
    c.expectMem(copyA, copyB, sizeof copyA, what);
    static u8 pedA[0x800], pedB[0x800];
    std::memcpy(pedA, a.ped, sizeof pedA);
    std::memcpy(pedB, b.ped, sizeof pedB);
    std::memset(pedA + 0x538, 0, 8);
    std::memset(pedB + 0x538, 0, 8);
    std::memset(pedA + 0x18, 0, 8);
    std::memset(pedB + 0x18, 0, 8);
    c.expectMem(pedA, pedB, sizeof pedA, what);
}
// Simplest task crafted: vtable slot 5 GetTaskType membaca i32
// +0x18 adapter; +0x10 moveState go-to, +0x14 posisi Vec3.
i32 fakeGetTaskType(void* self) { return get<i32>(self, 0x18); }
void* g_taskVt[9];
struct Simplest {
    alignas(16) u8 b[0x40];
    void init(i32 taskType, i32 moveState) {
        std::memset(b, 0, sizeof b);
        put<void*>(b, 0x00, g_taskVt);
        put<i32>(b, 0x10, moveState);
        put<float>(b, 0x14, 1.0f);
        put<float>(b, 0x18 + 0, 0.0f); // tertimpa taskType di bawah
        put<i32>(b, 0x18, taskType);
        put<float>(b, 0x1C, 3.0f);
    }
};
bool seedGlobals(dt::Ctx& c) {
    // CTimer + global SmartFlee yang dibaca ctor task.
    struct G { const char* name; float f; i32 i; bool isFloat; };
    const G gs[] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0, 100000, false},
        {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE", 15.0f, 0, true},
        {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE", 0, 5000, false},
        {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE", 0, 1000, false},
        {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE", 2.0f, 0, true},
    };
    for (const G& g : gs) {
        void* o = c.origFn(g.name);
        void* r = c.revFn(g.name);
        if (!o || !r) { c.check(false, g.name); return false; }
        if (g.isFloat) {
            *static_cast<float*>(o) = g.f;
            *static_cast<float*>(r) = g.f;
        } else {
            *static_cast<i32*>(o) = g.i;
            *static_cast<i32*>(r) = g.i;
        }
    }
    return true;
}
} // namespace

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return
using ComputeFn = void (*)(void*, void*, void*, void*);

// ObjectCollision + Passive: IsGoTo(simplest) via GetTaskType
// 900/926; IsHeadOnCollision hasil dibuang (normal event +0x20,
// matriks ped di-seed agar tidak crash).
DT_TEST(fclass, events_object_collision,
        "_ZN13CEventHandler30ComputeObjectCollisionResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler37ComputeObjectCollisionPassiveResponseEP6CEventP5CTaskS3_") {
    ComputeFn oColl, rColl, oPass, rPass;
    PAIR("_ZN13CEventHandler30ComputeObjectCollisionResponseEP6CEventP5CTaskS3_",
         oColl, rColl);
    PAIR("_ZN13CEventHandler37ComputeObjectCollisionPassiveResponseEP6CEventP5CTaskS3_",
         oPass, rPass);
    if (!seedGlobals(c)) return;
    std::memset(g_dummy, 0, sizeof g_dummy);
    std::memset(g_taskVt, 0, sizeof g_taskVt);
    g_taskVt[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    Side a, b;
    if (!a.pool.install(c, true) || !b.pool.install(c, false)) return;
    // Varian: taskType simplest x moveState event x object null x
    // ped di kendaraan (passive).
    for (i32 simplestType : {900, 926, 100}) {
        for (i16 moveState : {0, 1, 4}) {
            for (int variant = 0; variant < 3; ++variant) {
                seedSide(a, 5);
                seedSide(b, 5);
                Simplest sa, sb;
                sa.init(simplestType, 4);
                sb.init(simplestType, 4);
                for (Side* s : {&a, &b}) {
                    put<i16>(s->event, 0x10, moveState); // m_iMoveState
                    put<i32>(s->event, 0x20, moveState); // passive moveState
                    put<float>(s->event, 0x24, 1.0f);    // normal y
                    if (variant == 1)
                        put<void*>(s->event, 0x18, nullptr);
                    if (variant == 2)
                        put<u32>(s->ped, 0x584, 1u << 8); // bInVehicle
                }
                // Normal x di +0x20 tertimpa moveState passive;
                // IsHeadOnCollision menormalisasi (0,1,0) tetap sah
                // selama moveState 0/1/4 -> vektor (m,1,0) bukan nol.
                oColl(a.handler, a.event, nullptr, sa.b);
                rColl(b.handler, b.event, nullptr, sb.b);
                compareSides(c, a, b, "ObjectCollision");
                seedSide(a, 44);
                seedSide(b, 44);
                sa.init(simplestType, variant == 2 ? 0 : 4);
                sb.init(simplestType, variant == 2 ? 0 : 4);
                for (Side* s : {&a, &b}) {
                    put<i32>(s->event, 0x20, moveState);
                    if (variant == 1)
                        put<void*>(s->event, 0x18, nullptr);
                    if (variant == 2)
                        put<u32>(s->ped, 0x584, 1u << 8);
                }
                oPass(a.handler, a.event, nullptr, sa.b);
                rPass(b.handler, b.event, nullptr, sb.b);
                compareSides(c, a, b, "ObjectCollisionPassive");
            }
        }
    }
}

// Danger: cabang flee + cabang kendaraan (IsDriver pDriver+0x5A0).
DT_TEST(fclass, events_danger,
        "_ZN13CEventHandler21ComputeDangerResponseEP6CEventP5CTaskS3_") {
    ComputeFn oDanger, rDanger;
    PAIR("_ZN13CEventHandler21ComputeDangerResponseEP6CEventP5CTaskS3_",
         oDanger, rDanger);
    if (!seedGlobals(c)) return;
    std::memset(g_dummy, 0, sizeof g_dummy);
    Side a, b;
    if (!a.pool.install(c, true) || !b.pool.install(c, false)) return;
    // taskType: 0x2D6 kendaraan, 0x38F flee, 200/lain tanpa respons.
    for (i16 taskType : {(i16)0x2D6, (i16)0x38F, (i16)200, (i16)999}) {
        for (int variant = 0; variant < 3; ++variant) {
            seedSide(a, taskType);
            seedSide(b, taskType);
            for (Side* s : {&a, &b}) {
                if (variant == 1)
                    put<void*>(s->event, 0x18, nullptr); // danger null
                if (variant == 2) {
                    // Ped di kendaraan dummy; pDriver diisi per
                    // sisi di bawah (identitas pointer ped).
                    put<u32>(s->ped, 0x584, 1u << 8);
                    put<void*>(s->ped, 0x708, g_dummy);
                }
            }
            put<float>(g_dummy, 0xB4, 12.5f); // kecepatan kendaraan
            put<void*>(g_dummy, 0x5A0, a.ped); // driver = ped orig
            oDanger(a.handler, a.event, nullptr, nullptr);
            put<void*>(g_dummy, 0x5A0, b.ped); // driver = ped rev
            rDanger(b.handler, b.event, nullptr, nullptr);
            compareSides(c, a, b, "Danger");
            // Bukan driver: respons null cabang kendaraan.
            if (variant == 2 && taskType == 0x2D6) {
                seedSide(a, taskType);
                seedSide(b, taskType);
                for (Side* s : {&a, &b}) {
                    put<u32>(s->ped, 0x584, 1u << 8);
                    put<void*>(s->ped, 0x708, g_dummy);
                }
                put<void*>(g_dummy, 0x5A0, nullptr);
                oDanger(a.handler, a.event, nullptr, nullptr);
                rDanger(b.handler, b.event, nullptr, nullptr);
                compareSides(c, a, b, "Danger bukan driver");
            }
        }
    }
}

// PedFriend: 200 / attractor / solicit / default.
DT_TEST(fclass, events_ped_friend,
        "_ZN13CEventHandler24ComputePedFriendResponseEP6CEventP5CTaskS3_") {
    ComputeFn oFriend, rFriend;
    PAIR("_ZN13CEventHandler24ComputePedFriendResponseEP6CEventP5CTaskS3_",
         oFriend, rFriend);
    if (!seedGlobals(c)) return;
    std::memset(g_dummy, 0, sizeof g_dummy);
    Side a, b;
    if (!a.pool.install(c, true) || !b.pool.install(c, false)) return;
    // 0x51D membaca FindTaskByType(intel nol -> null, preseden
    // ChatPartner slice08 BELUM TERBUKTI) + byte bInVehicle +0x585.
    for (i16 taskType : {(i16)200, (i16)0x102, (i16)0x105, (i16)0x106,
                         (i16)0x51D, (i16)999}) {
        for (int variant = 0; variant < 2; ++variant) {
            seedSide(a, taskType);
            seedSide(b, taskType);
            if (variant == 1)
                for (Side* s : {&a, &b})
                    s->ped[0x585] = 1; // bInVehicle byte
            oFriend(a.handler, a.event, nullptr, nullptr);
            rFriend(b.handler, b.event, nullptr, nullptr);
            compareSides(c, a, b, "PedFriend");
        }
    }
}

} // namespace w25_fc_events
#undef PAIR

// ==================================================================
// Asal: proposals/fclass/models.cpp (upgrade) — 1 case, 2 simbol langsung.
// ==================================================================
namespace w25_fc_models {

// Seksi wave25 (asal draft proposals) — fclass Models upgrade (2 fungsi).
// belum di-build/dijalankan (tugas fclass).
// 13 langsung lain ada di library2/09-models-sisa.cpp.
// Use/StopUsingCommonVehicleTexDicationary hanya menyentuh
// RwTexture find-callback (Get/Set terverifikasi) + gDefaultFindCB;
// this tidak dibaca, jadi buffer this dummy sah.


namespace {
using u8 = uint8_t;
void* sentinelFindCB(const char*) { return nullptr; }
} // namespace

DT_TEST(fclass, models_common_texd,
        "_ZN17CVehicleModelInfo30UseCommonVehicleTexDicationaryEv",
        "_ZN17CVehicleModelInfo36StopUsingCommonVehicleTexDicationaryEv") {
    using VoidThisFn = void (*)(void*);
    using GetCBFn = void* (*)();
    using SetCBFn = void (*)(void*);
    VoidThisFn oUse, rUse, oStop, rStop;
    GetCBFn oGet, rGet;
    SetCBFn oSet, rSet;
    if (!c.pair("_ZN17CVehicleModelInfo30UseCommonVehicleTexDicationaryEv",
                oUse, rUse))
        return;
    if (!c.pair("_ZN17CVehicleModelInfo36StopUsingCommonVehicleTexDicationaryEv",
                oStop, rStop))
        return;
    // Helper terverifikasi, dipanggil tapi TIDAK diklaim di sini.
    if (!c.pair("_Z24RwTextureGetFindCallBackv", oGet, rGet))
        return;
    if (!c.pair("_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE", oSet, rSet))
        return;
    void* findO = c.origFn("_ZN17CVehicleModelInfo13FindTextureCBEPKc");
    void* findR = c.revFn("_ZN17CVehicleModelInfo13FindTextureCBEPKc");
    void** defO = c.orig<void**>("gDefaultFindCB");
    void** defR = c.rev<void**>("gDefaultFindCB");
    if (!findO || !findR || !defO || !defR) {
        c.check(false, "FindTextureCB/gDefaultFindCB");
        return;
    }
    void* savedDefO = *defO, *savedDefR = *defR;
    void* savedCbO = oGet(), *savedCbR = rGet();
    alignas(16) u8 dummyThis[0x100] = {};

    // Pasang sentinel sebagai callback awal kedua sisi.
    oSet(reinterpret_cast<void*>(&sentinelFindCB));
    rSet(reinterpret_cast<void*>(&sentinelFindCB));
    *defO = *defR = nullptr;

    oUse(dummyThis);
    rUse(dummyThis);
    c.check(*defO == reinterpret_cast<void*>(&sentinelFindCB),
            "UseCommon gDefaultFindCB orig");
    c.check(*defR == reinterpret_cast<void*>(&sentinelFindCB),
            "UseCommon gDefaultFindCB rev");
    c.check(oGet() == findO, "UseCommon callback=FindTextureCB orig");
    c.check(rGet() == findR, "UseCommon callback=FindTextureCB rev");

    oStop(dummyThis);
    rStop(dummyThis);
    c.check(oGet() == reinterpret_cast<void*>(&sentinelFindCB),
            "StopUsing callback pulih orig");
    c.check(rGet() == reinterpret_cast<void*>(&sentinelFindCB),
            "StopUsing callback pulih rev");
    c.check(*defO == nullptr && *defR == nullptr,
            "StopUsing gDefaultFindCB null");

    oSet(savedCbO);
    rSet(savedCbR);
    *defO = savedDefO;
    *defR = savedDefR;
}

} // namespace w25_fc_models
#undef PAIR

// ==================================================================
// Asal: proposals/fclass/oswrapper-android.cpp (upgrade) — 5 case, 13 simbol langsung.
// ==================================================================
namespace w25_fc_osw {

// Seksi wave25 (asal draft proposals) — fclass OSWrapper Android upgrade (13 fungsi).
// belum di-build/dijalankan (tugas fclass).
// Hanya fungsi kelas langsung (A) yang BELUM diklaim draft lain
// (40 langsung lain ada di library2/01-oswrapper-core.cpp).
// Semua simbol klaim benar-benar dipanggil di body case.
// Global plain-name di-seed kedua sisi; bila dynsym orig absen case
// mencatat fail berlabel (bukan klaim diam-diam) — integrator cek
// llvm-nm -D dulu: MaxAsyncReadMultiply, BasePath, StorageRootBuffer,
// fileMutex, ANDThreadStorageKey, ANDThread_Initted,
// _ZN11AndroidFile14firstAsyncFileE. Terkonfirmasi preseden:
// IsAndroidPaused (test_wave15_platform), items/numItems/billingMutex
// (slice02). Sudah dipindah ke native/tests/ (wave25); cases.inc
// regenerasi oleh build_apk.sh.


namespace {
using u8 = uint8_t;
using i32 = int32_t;
using i64 = int64_t;
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
template <typename T> T* glob(dt::Ctx& c, bool origSide, const char* name) {
    return static_cast<T*>(origSide ? c.origFn(name) : c.revFn(name));
}
bool needGlob(dt::Ctx& c, const char* name) {
    if (!c.origFn(name) || !c.revFn(name)) {
        c.check(false, name);
        return false;
    }
    return true;
}
} // namespace

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return

// Global tulis murni + pause check.
DT_TEST(fclass, osw_globals_pause,
        "_Z27OS_FileSetAsyncReadMultiplei",
        "_Z20OS_SetFilePathOffsetPKc",
        "_Z12AndroidPausev",
        "_Z19OS_SystemCheckPausei") {
    using VoidIntFn = void (*)(i32);
    using VoidStrFn = void (*)(const char*);
    using VoidFn = void (*)();
    using BoolIntFn = bool (*)(i32);
    VoidIntFn oSetMult, rSetMult;
    VoidStrFn oSetBase, rSetBase;
    VoidFn oPause, rPause;
    BoolIntFn oCheck, rCheck;
    PAIR("_Z27OS_FileSetAsyncReadMultiplei", oSetMult, rSetMult);
    PAIR("_Z20OS_SetFilePathOffsetPKc", oSetBase, rSetBase);
    PAIR("_Z12AndroidPausev", oPause, rPause);
    PAIR("_Z19OS_SystemCheckPausei", oCheck, rCheck);
    if (!needGlob(c, "MaxAsyncReadMultiply") || !needGlob(c, "BasePath") ||
        !needGlob(c, "IsAndroidPaused") ||
        !needGlob(c, "IsAndroidInMultiplayer"))
        return;
    i32* multO = glob<i32>(c, true, "MaxAsyncReadMultiply");
    i32* multR = glob<i32>(c, false, "MaxAsyncReadMultiply");
    char** baseO = glob<char*>(c, true, "BasePath");
    char** baseR = glob<char*>(c, false, "BasePath");
    i32* pausedO = glob<i32>(c, true, "IsAndroidPaused");
    i32* pausedR = glob<i32>(c, false, "IsAndroidPaused");
    i32* multiO = glob<i32>(c, true, "IsAndroidInMultiplayer");
    i32* multiR = glob<i32>(c, false, "IsAndroidInMultiplayer");
    i32 savedMultO = *multO, savedMultR = *multR;
    char* savedBaseO = *baseO, *savedBaseR = *baseR;
    i32 savedPausedO = *pausedO, savedPausedR = *pausedR;
    i32 savedMultiO = *multiO, savedMultiR = *multiR;

    for (i32 v : {0, 1, 7, -3, 100000}) {
        oSetMult(v);
        c.expectEq<i32>(*multO, v, "MaxAsyncReadMultiply orig");
        rSetMult(v);
        c.expectEq<i32>(*multR, v, "MaxAsyncReadMultiply rev");
    }
    // BasePath: seed strdup agar free() di dalam fungsi sah.
    for (const char* p : {"", "data/", "a/b c/"}) {
        *baseO = strdup(p);
        *baseR = strdup(p);
        oSetBase("offset/x/");
        rSetBase("offset/x/");
        c.check(*baseO && std::strcmp(*baseO, "offset/x/") == 0,
                "BasePath orig");
        c.check(*baseR && std::strcmp(*baseR, "offset/x/") == 0,
                "BasePath rev");
        std::free(*baseO);
        std::free(*baseR);
        *baseO = *baseR = nullptr;
    }
    // AndroidPause + SystemCheckPause cabang sinkron.
    for (i32 start : {0, 7}) {
        *pausedO = *pausedR = start;
        oPause();
        rPause();
        c.expectEq<i32>(*pausedO, 1, "AndroidPause orig");
        c.expectEq<i32>(*pausedR, 1, "AndroidPause rev");
    }
    struct PauseCase { i32 paused, multi, sleepUs; bool want; };
    const PauseCase cases[] = {
        {0, 0, 0, false}, {0, 1, 0, false}, {1, 1, 0, false},
        {1, 0, 0, true},  {1, 0, 1000, true}, {0, 0, -1, false},
    };
    for (const PauseCase& pc : cases) {
        *pausedO = *pausedR = pc.paused;
        *multiO = *multiR = pc.multi;
        c.check(oCheck(pc.sleepUs) == pc.want, "SystemCheckPause orig");
        *pausedO = *pausedR = pc.paused;
        c.check(rCheck(pc.sleepUs) == pc.want, "SystemCheckPause rev");
    }
    // Cabang negatif: thread adapter membalik global sesudah 50ms;
    // fungsi menunggu slice 100ms lalu return false kedua sisi.
    for (int side = 0; side < 2; ++side) {
        i32* paused = side ? pausedR : pausedO;
        *pausedO = *pausedR = 1;
        *multiO = *multiR = 0;
        pthread_t th;
        auto flip = [](void* arg) -> void* {
            usleep(50000);
            *static_cast<i32*>(arg) = 0;
            return nullptr;
        };
        pthread_create(&th, nullptr, flip, paused);
        bool got = side ? rCheck(-1) : oCheck(-1);
        pthread_join(th, nullptr);
        c.check(got == false, "SystemCheckPause negative wait");
    }
    *multO = savedMultO;
    *multR = savedMultR;
    *baseO = savedBaseO;
    *baseR = savedBaseR;
    *pausedO = savedPausedO;
    *pausedR = savedPausedR;
    *multiO = savedMultiO;
    *multiR = savedMultiR;
}

// OS_FileGetDate + OS_FileListUserFiles di tmpdir ter-seed.
// Path fungsi: sprintf("%s/%s", StorageRootBuffer, BasePath) + name,
// jadi BasePath="" dan name="/file" (GetDate) / dir = root + "/".
DT_TEST(fclass, osw_file_date_list,
        "_Z14OS_FileGetDate14OSFileDataAreaPKc",
        "_Z20OS_FileListUserFilesv") {
    using DateFn = long (*)(i32, const char*);
    using ListFn = char** (*)();
    DateFn oDate, rDate;
    ListFn oList, rList;
    PAIR("_Z14OS_FileGetDate14OSFileDataAreaPKc", oDate, rDate);
    PAIR("_Z20OS_FileListUserFilesv", oList, rList);
    if (!needGlob(c, "StorageRootBuffer") || !needGlob(c, "BasePath"))
        return;
    char tmpl[] = "/tmp/fclass_osw_XXXXXX";
    char* dir = mkdtemp(tmpl);
    if (!dir) { c.check(false, "mkdtemp"); return; }
    std::string root = dir;
    // Fixture: dua file biasa, satu fs_ (difilter), satu subdir.
    for (const char* n : {"alpha.sav", "beta.dat", "fs_skip"}) {
        FILE* fp = std::fopen((root + "/" + n).c_str(), "wb");
        if (fp) { std::fputs("x", fp); std::fclose(fp); }
    }
    mkdir((root + "/subdir").c_str(), 0755);
    // mtime tetap agar perbandingan persis bermakna.
    struct timespec ts[2] = {{1700000000, 0}, {1700000000, 0}};
    utimensat(AT_FDCWD, (root + "/alpha.sav").c_str(), ts, 0);

    char* rootO = glob<char>(c, true, "StorageRootBuffer");
    char* rootR = glob<char>(c, false, "StorageRootBuffer");
    char** baseO = glob<char*>(c, true, "BasePath");
    char** baseR = glob<char*>(c, false, "BasePath");
    char savedRootO[512], savedRootR[512];
    std::memcpy(savedRootO, rootO, sizeof savedRootO);
    std::memcpy(savedRootR, rootR, sizeof savedRootR);
    char* savedBaseO = *baseO, *savedBaseR = *baseR;
    std::strcpy(rootO, root.c_str());
    std::strcpy(rootR, root.c_str());
    *baseO = strdup("");
    *baseR = strdup("");

    // area User (0?) dan non-User: cek enum OSFileDataArea di header
    // integrator; kedua jalur diuji apa pun nilainya.
    for (i32 area : {0, 1, 2}) {
        long a = oDate(area, "/alpha.sav");
        long b = rDate(area, "/alpha.sav");
        c.expectEq<i64>(a, b, "OS_FileGetDate ada");
        if (area == 0)
            c.expectEq<i64>(a, 1700000000, "OS_FileGetDate mtime");
        c.expectEq<i64>(oDate(area, "/tidak-ada"), 0, "GetDate missing o");
        c.expectEq<i64>(rDate(area, "/tidak-ada"), 0, "GetDate missing r");
    }
    auto collect = [](char** list) {
        std::vector<std::string> names;
        if (list)
            for (int i = 0; i < 256 && list[i]; ++i)
                names.emplace_back(list[i]);
        std::sort(names.begin(), names.end());
        return names;
    };
    char** listO = oList();
    char** listR = rList();
    std::vector<std::string> namesO = collect(listO);
    std::vector<std::string> namesR = collect(listR);
    c.expectEq<int>((int)namesO.size(), (int)namesR.size(), "ListUserFiles n");
    for (size_t i = 0; i < namesO.size() && i < namesR.size(); ++i)
        c.check(namesO[i] == namesR[i], namesO[i].c_str());
    bool hasFs = false, hasAlpha = false;
    for (const std::string& n : namesO) {
        hasFs = hasFs || n.rfind("fs_", 0) == 0;
        hasAlpha = hasAlpha || n == "alpha.sav";
    }
    c.check(hasAlpha && !hasFs, "ListUserFiles filter fs_");
    std::free(listO);
    std::free(listR);

    std::free(*baseO);
    std::free(*baseR);
    *baseO = savedBaseO;
    *baseR = savedBaseR;
    std::memcpy(rootO, savedRootO, sizeof savedRootO);
    std::memcpy(rootR, savedRootR, sizeof savedRootR);
    for (const char* n : {"alpha.sav", "beta.dat", "fs_skip"})
        unlink((root + "/" + n).c_str());
    rmdir((root + "/subdir").c_str());
    rmdir(root.c_str());
}

// Async read state machine: AndroidFile crafted 0x38, nv type=1.
namespace {
struct AsyncSide {
    u8* file = nullptr;  // AndroidFile 0x38
    u8* nv = nullptr;    // NvFile 0x10
    FILE* fp = nullptr;
    char buf[64] = {};
    void init(const char* data, size_t len, i32 remaining) {
        file = static_cast<u8*>(std::calloc(1, 0x38));
        nv = static_cast<u8*>(std::calloc(1, 0x10));
        fp = std::tmpfile();
        if (fp && len) std::fwrite(data, 1, len, fp);
        if (fp) std::rewind(fp);
        put<void*>(file, 0x00, nv);
        put<i32>(nv, 0x00, 1); // type FILE*
        put<void*>(nv, 0x08, fp);
        file[0x10] = 1; // async
        put<void*>(file, 0x18, buf);
        put<i32>(file, 0x20, remaining);
        put<i32>(file, 0x30, -1);
        std::memset(buf, 0x5A, sizeof buf);
    }
    void dispose() {
        if (fp) std::fclose(fp);
        std::free(file);
        std::free(nv);
    }
};
pthread_mutex_t g_asyncMutex;
bool seedAsyncMutex(dt::Ctx& c) {
    if (!needGlob(c, "fileMutex")) return false;
    static bool inited = false;
    if (!inited) {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&g_asyncMutex, &attr);
        pthread_mutexattr_destroy(&attr);
        inited = true;
    }
    *glob<void*>(c, true, "fileMutex") = &g_asyncMutex;
    *glob<void*>(c, false, "fileMutex") = &g_asyncMutex;
    return true;
}
} // namespace

DT_TEST(fclass, osw_async_read,
        "_ZN11AndroidFile10UpdateReadEi",
        "_ZN11AndroidFile10AsyncFlushEv",
        "_Z14AND_FileUpdated") {
    using UpdateFn = i32 (*)(void*, i32);
    using FlushFn = i32 (*)(void*);
    using FileUpdateFn = void (*)(double);
    UpdateFn oUpdate, rUpdate;
    FlushFn oFlush, rFlush;
    FileUpdateFn oFileUpdate, rFileUpdate;
    PAIR("_ZN11AndroidFile10UpdateReadEi", oUpdate, rUpdate);
    PAIR("_ZN11AndroidFile10AsyncFlushEv", oFlush, rFlush);
    PAIR("_Z14AND_FileUpdated", oFileUpdate, rFileUpdate);
    if (!seedAsyncMutex(c) || !needGlob(c, "MaxAsyncReadMultiply") ||
        !needGlob(c, "_ZN11AndroidFile14firstAsyncFileE"))
        return;
    const char kData[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    // UpdateRead: parsial (amount<remaining), tuntas, buffer null.
    for (i32 amount : {5, 36, 100}) {
        AsyncSide a, b;
        a.init(kData, 36, 36);
        b.init(kData, 36, 36);
        c.expectEq<i32>(oUpdate(a.file, amount), rUpdate(b.file, amount),
                        "UpdateRead return");
        c.expectMem(a.buf, b.buf, sizeof a.buf, "UpdateRead isi");
        c.expectEq<i32>(get<i32>(a.file, 0x20), get<i32>(b.file, 0x20),
                        "UpdateRead remaining");
        c.check((get<void*>(a.file, 0x18) == nullptr) ==
                    (get<void*>(b.file, 0x18) == nullptr),
                "UpdateRead buffer null-ness");
        a.dispose();
        b.dispose();
    }
    {
        AsyncSide a, b;
        a.init(kData, 36, 36);
        b.init(kData, 36, 36);
        put<void*>(a.file, 0x18, nullptr);
        put<void*>(b.file, 0x18, nullptr);
        c.expectEq<i32>(oUpdate(a.file, 5), rUpdate(b.file, 5),
                        "UpdateRead buffer null");
        c.expectEq<i32>(oFlush(a.file), rFlush(b.file),
                        "AsyncFlush buffer null");
        a.dispose();
        b.dispose();
    }
    // AsyncFlush tuntas.
    {
        AsyncSide a, b;
        a.init(kData, 36, 20);
        b.init(kData, 36, 20);
        c.expectEq<i32>(oFlush(a.file), rFlush(b.file), "AsyncFlush return");
        c.expectMem(a.buf, b.buf, sizeof a.buf, "AsyncFlush isi");
        c.check(get<void*>(a.file, 0x18) == nullptr &&
                    get<void*>(b.file, 0x18) == nullptr,
                "AsyncFlush buffer dikosongkan");
        a.dispose();
        b.dispose();
    }
    // AND_FileUpdate: daftar dua file; budget dt=0.1 ->
    // amount=max(mult*(int)(0.1*768*1024), 0x1400) besar = tuntas;
    // mult negatif + dt kecil -> amount lantai 0x1400 juga tuntas
    // untuk remaining kecil. Bedakan lewat remaining 0x2000 dan
    // mult=0: amount=0x1400, sisa 0xC00 teramati.
    i32* multO = glob<i32>(c, true, "MaxAsyncReadMultiply");
    i32* multR = glob<i32>(c, false, "MaxAsyncReadMultiply");
    void** firstO = glob<void*>(c, true, "_ZN11AndroidFile14firstAsyncFileE");
    void** firstR = glob<void*>(c, false, "_ZN11AndroidFile14firstAsyncFileE");
    i32 savedMultO = *multO, savedMultR = *multR;
    void* savedFirstO = *firstO, *savedFirstR = *firstR;
    static char big[0x2000];
    std::memset(big, 'q', sizeof big);
    for (i32 mult : {0, 1}) {
        AsyncSide a, b;
        a.init(big, sizeof big, 0x2000);
        b.init(big, sizeof big, 0x2000);
        // asyncBuffer menunjuk buf 64B: ganti buffer besar terpisah.
        static char outA[0x2000], outB[0x2000];
        std::memset(outA, 0x5A, sizeof outA);
        std::memset(outB, 0x5A, sizeof outB);
        put<void*>(a.file, 0x18, outA);
        put<void*>(b.file, 0x18, outB);
        *multO = *multR = mult;
        *firstO = a.file;
        *firstR = b.file;
        oFileUpdate(0.1);
        rFileUpdate(0.1);
        c.expectMem(outA, outB, sizeof outA, "AND_FileUpdate isi");
        c.expectEq<i32>(get<i32>(a.file, 0x20), get<i32>(b.file, 0x20),
                        "AND_FileUpdate remaining");
        a.dispose();
        b.dispose();
    }
    // Daftar kosong: tidak crash, tidak mengubah apa pun.
    *firstO = *firstR = nullptr;
    oFileUpdate(1.0);
    rFileUpdate(1.0);
    c.check(true, "AND_FileUpdate daftar kosong");
    *multO = savedMultO;
    *multR = savedMultR;
    *firstO = savedFirstO;
    *firstR = savedFirstR;
}

// Thread key/data/run.
namespace {
unsigned g_runCalls = 0;
void* g_runArg = nullptr;
unsigned runFn(void* arg) {
    ++g_runCalls;
    g_runArg = arg;
    return 42;
}
} // namespace

DT_TEST(fclass, osw_thread_key_run,
        "_Z20AND_ThreadInitializev",
        "_Z16AND_ThreadOnMainv",
        "_Z12ANDRunThreadPv") {
    using VoidFn = void (*)();
    using BoolFn = bool (*)();
    using RunFn = void* (*)(void*);
    VoidFn oInit, rInit;
    BoolFn oOnMain, rOnMain;
    RunFn oRun, rRun;
    PAIR("_Z20AND_ThreadInitializev", oInit, rInit);
    PAIR("_Z16AND_ThreadOnMainv", oOnMain, rOnMain);
    PAIR("_Z12ANDRunThreadPv", oRun, rRun);
    if (!needGlob(c, "ANDThreadStorageKey") ||
        !needGlob(c, "ANDThread_Initted"))
        return;
    pthread_key_t* keyO = glob<pthread_key_t>(c, true, "ANDThreadStorageKey");
    pthread_key_t* keyR = glob<pthread_key_t>(c, false, "ANDThreadStorageKey");
    u8* inittedO = glob<u8>(c, true, "ANDThread_Initted");
    u8* inittedR = glob<u8>(c, false, "ANDThread_Initted");
    pthread_key_t savedKeyO = *keyO, savedKeyR = *keyR;
    u8 savedInittedO = *inittedO, savedInittedR = *inittedR;

    // Initialize kedua sisi (key terpisah), data fn/arg/value null.
    *inittedO = *inittedR = 0;
    oInit();
    void* dataO = pthread_getspecific(*keyO);
    rInit();
    void* dataR = pthread_getspecific(*keyR);
    c.expectEq<int>(*inittedO, 1, "ThreadInitialize initted orig");
    c.expectEq<int>(*inittedR, 1, "ThreadInitialize initted rev");
    c.check(dataO != nullptr && dataR != nullptr, "ThreadInitialize data");
    if (dataO && dataR)
        c.expectMem(dataO, dataR, 0x18, "ThreadInitialize data isi");
    // Panggilan kedua = no-op (data sama).
    oInit();
    rInit();
    c.check(pthread_getspecific(*keyO) == dataO, "ThreadInitialize guard o");
    c.check(pthread_getspecific(*keyR) == dataR, "ThreadInitialize guard r");

    // OnMain: fn null -> true; fn terisi -> false.
    c.check(oOnMain() == true && rOnMain() == true, "ThreadOnMain main");
    if (dataO && dataR) {
        put<void*>(dataO, 0x00, reinterpret_cast<void*>(&runFn));
        put<void*>(dataR, 0x00, reinterpret_cast<void*>(&runFn));
        c.check(oOnMain() == false && rOnMain() == false,
                "ThreadOnMain worker");
        put<void*>(dataO, 0x00, nullptr);
        put<void*>(dataR, 0x00, nullptr);
    }

    // ANDRunThread langsung: handle 0x70, data 0x18, nama kosong,
    // affinity 0. running/done di +0x69/+0x68.
    for (int side = 0; side < 2; ++side) {
        alignas(16) u8 handle[0x70] = {};
        alignas(16) u8 data[0x18] = {};
        int sentinel = 0;
        put<void*>(data, 0x00, reinterpret_cast<void*>(&runFn));
        put<void*>(data, 0x08, &sentinel);
        put<void*>(handle, 0x20, data);
        g_runCalls = 0;
        g_runArg = nullptr;
        void* ret = side ? rRun(handle) : oRun(handle);
        c.check(ret == nullptr, "ANDRunThread return");
        c.expectEq<unsigned>(g_runCalls, 1, "ANDRunThread fn dipanggil");
        c.check(g_runArg == &sentinel, "ANDRunThread arg");
        c.expectEq<int>(handle[0x68], 1, "ANDRunThread done");
        c.expectEq<int>(handle[0x69], 0, "ANDRunThread running");
        // setspecific ke key sisi itu.
        pthread_key_t key = side ? *keyR : *keyO;
        c.check(pthread_getspecific(key) == data,
                "ANDRunThread setspecific");
    }
    *keyO = savedKeyO;
    *keyR = savedKeyR;
    *inittedO = savedInittedO;
    *inittedR = savedInittedR;
}

// WarBilling_notifyChange: env eksplisit fake + items seed.
namespace {
std::vector<std::string> g_billingLog;
const char* g_billingSku = "";
const char* capGetStringUTFChars(void*, void*, unsigned char*) {
    g_billingLog.emplace_back("GetStringUTFChars");
    return g_billingSku;
}
void capReleaseStringUTFChars(void*, void*, const char* chars) {
    g_billingLog.emplace_back(chars == g_billingSku
                                  ? "ReleaseStringUTFChars:sku"
                                  : "ReleaseStringUTFChars:lain");
}
struct FakeBillingEnv {
    void* table[234];
    void* envPtr;
    FakeBillingEnv() {
        std::memset(table, 0, sizeof table);
        table[169] = reinterpret_cast<void*>(&capGetStringUTFChars);
        table[170] = reinterpret_cast<void*>(&capReleaseStringUTFChars);
        envPtr = table;
    }
};
} // namespace

DT_TEST(fclass, osw_billing_notify,
        "_Z23WarBilling_notifyChangeP7_JNIEnvP8_jobjectP8_jstringi") {
    using NotifyFn = void (*)(void*, void*, void*, i32);
    NotifyFn oNotify, rNotify;
    PAIR("_Z23WarBilling_notifyChangeP7_JNIEnvP8_jobjectP8_jstringi",
         oNotify, rNotify);
    if (!needGlob(c, "items") || !needGlob(c, "numItems") ||
        !needGlob(c, "billingMutex"))
        return;
    // items stride 16: name+0, changed+9, state+12 (L41 header).
    struct Item { const char* name; u8 pad8; u8 changed; u8 pad[2]; i32 state; };
    static_assert(sizeof(Item) == 16, "billing item");
    Item itemsO[3] = {{"sku.a", 0, 0, {}, 0},
                      {"sku.b", 0, 0, {}, 0},
                      {"sku.c", 0, 0, {}, 0}};
    Item itemsR[3] = {{"sku.a", 0, 0, {}, 0},
                      {"sku.b", 0, 0, {}, 0},
                      {"sku.c", 0, 0, {}, 0}};
    void** itemsSlotO = glob<void*>(c, true, "items");
    void** itemsSlotR = glob<void*>(c, false, "items");
    i32* numO = glob<i32>(c, true, "numItems");
    i32* numR = glob<i32>(c, false, "numItems");
    void** mutexO = glob<void*>(c, true, "billingMutex");
    void** mutexR = glob<void*>(c, false, "billingMutex");
    void* savedItemsO = *itemsSlotO, *savedItemsR = *itemsSlotR;
    i32 savedNumO = *numO, savedNumR = *numR;
    void* savedMutexO = *mutexO, *savedMutexR = *mutexR;
    static pthread_mutex_t mutex;
    static bool mutexInited = false;
    if (!mutexInited) {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&mutex, &attr);
        pthread_mutexattr_destroy(&attr);
        mutexInited = true;
    }
    *itemsSlotO = itemsO;
    *itemsSlotR = itemsR;
    *numO = *numR = 3;
    *mutexO = *mutexR = &mutex;

    FakeBillingEnv env;
    int thiz = 0, jsku = 0;
    for (const char* sku : {"sku.b", "sku.tidak-ada", "sku.a"}) {
        g_billingSku = sku;
        g_billingLog.clear();
        oNotify(&env.envPtr, &thiz, &jsku, 5);
        std::vector<std::string> logO = g_billingLog;
        g_billingLog.clear();
        rNotify(&env.envPtr, &thiz, &jsku, 5);
        c.check(logO == g_billingLog, "notifyChange urutan JNI");
        c.expectMem(itemsO, itemsR, sizeof itemsO, "notifyChange items");
    }
    c.expectEq<int>(itemsO[1].changed, 1, "notifyChange changed");
    c.expectEq<i32>(itemsO[1].state, 5, "notifyChange state");

    *itemsSlotO = savedItemsO;
    *itemsSlotR = savedItemsR;
    *numO = savedNumO;
    *numR = savedNumR;
    *mutexO = savedMutexO;
    *mutexR = savedMutexR;
}

} // namespace w25_fc_osw
#undef PAIR

// ==================================================================
// Asal: proposals/fclass/war-media.cpp (upgrade) — 1 case, 1 simbol langsung.
// ==================================================================
namespace w25_fc_war {

// Seksi wave25 (asal draft proposals) — fclass war_media upgrade (1 fungsi).
// belum di-build/dijalankan (tugas fclass).
// 6 langsung lain ada di library2/03-war-media.cpp; 41 parsial
// forward JNI sengaja TIDAK diklaim di sini (fake-VM hanya
// membuktikan marshaling, preseden integrator wave20).

DT_TEST(fclass, war_media_load_all_stub,
        "_Z21LoadAllGamesFromCloudv") {
    using VoidFn = void (*)();
    VoidFn oLoadAll, rLoadAll;
    if (!c.pair("_Z21LoadAllGamesFromCloudv", oLoadAll, rLoadAll))
        return;
    // Badan TERAMATI (L46WarMedia.cpp): tail-call
    // NVThreadGetCurrentJNIEnv, hasil dibuang, method Java
    // LoadAllGamesFromCloud tidak pernah dipanggil. Tanpa JVM
    // kedua sisi return normal; kelas bukti sama dengan
    // stub bare-ret lain (OS_SendStatEventFlush dan
    // WarBillingShutdown diklaim di wave25 ini juga).
    oLoadAll();
    rLoadAll();
    c.check(true, "LoadAllGamesFromCloud stub return normal");
}

} // namespace w25_fc_war
#undef PAIR
