// Differential A/B wave 38: upgrade parsial gelombang 8 --
// ZIPFile/APKFile L43 sisa 8 + Menu_Show* 2. HEAD 0f2e486,
// verified 12.636/18.265.
//
// Asal parsial: header wave37 menyebut cluster ini pembanding
// yang ditolak gelombang 7 ("fixture file sintetis wave31/33 +
// storageFiles wave35 bisa, tapi normalisasi graf entri/mutex/
// OS_File retry lebih mahal per simbol"). Gelombang ini membayar
// biaya itu: fixture file sintetis wave33 (StorageRootBuffer=
// external-files-dir APK tes + BasePath="" + pemanasan
// ReadApkAsZip, nama polos terbaca lewat NvFOpen), storageFiles/
// storageMutex di-seed kedua sisi, graf entri dinormalisasi
// (offset/length/nama + offset nama di pool, bukan pointer
// mentah), dan sink Menu_Show* diganti perekam lewat GOT-patch
// pola wave26/37.
//
// Sisa L43 yang diambil = tepat 8 simbol ZIP/APK berstatus
// `reversed` yang belum diklaim DT_TEST mana pun. Dua sisa
// lain TIDAK diambil ulang: ZIPFile::~ZIPFile D1 +
// OSArray<ZIPFile*>::~OSArray sudah diklaim wave25
// (oswrapper_array_zip_dtor), EntryCompare/SortEntries/Find/
// D2/ZIP_FileCreate/ZIP_FileSet/LockStorage sudah verified.
// Menu_ShowMissionRetry/Menu_ShowNag juga `reversed` belum
// diklaim. Dicek terhadap ledger + seluruh native/tests/*.cpp
// saat file ini ditulis.
//
// Klaim file ini: 10 simbol, 10 case + 1 case probe tanpa
// klaim. Setiap simbol dipanggil literal di body case-nya pada
// cabang pembentuk badannya, bukan gate/empty-state saja:
//   w38_zip_initialize  ZIPFile::Initialize       1
//   w38_apk_find        APKFile::Find             1
//   w38_zip_open        ZIPFile::Open             1
//   w38_zip_read_exist  ZIPFile::ReadExisting     1
//   w38_zip_find_store  ZIPFile::FindFromStorage  1
//   w38_zip_open_store  ZIPFile::OpenFromStorage  1
//   w38_zip_add_store   ZIP_AddStorage            1
//   w38_unlock_storage  UnlockStorage             1
//   w38_menu_retry      Menu_ShowMissionRetry     1
//   w38_menu_nag        Menu_ShowNag              1
//
// Cakupan cabang:
// - Initialize: file absen (false, objek utuh), scan header
//   lokal ZIP (entri tak terurut -> terurut strcasecmp,
//   direktori '/' dilewati, extra field, data-descriptor
//   flag bit3 + signature descriptor, nama backslash),
//   sig bukan ZIP (true, Shrink), .idx pooled kecil (urutan
//   pool dipertahankan, tanpa sort), .idx >= 2 MiB jalur
//   streamed, .idx dengan entri lama (quirk: entri ditulis
//   dari indeks 0, numEntries tumbuh sebesar count, sisa
//   entri lama tertinggal), scan dengan entri lama (Add
//   menempel + sort gabungan). Oracle: return, filename,
//   header entries (numAlloced/numEntries), daftar entri
//   (offset/length/nama), pooledName null/bukan + offset
//   nama di dalam pool + isi pool, sisa byte objek 0x128
//   ternormalisasi, plus model entri kunci per skenario
//   agar kedua sisi yang sama-sama gagal membuka fixture
//   tidak lulus diam-diam.
// - APKFile::Find: hit "assets/<name>", hit fallback
//   ".mp3", hit eksak mengalahkan ".mp3", miss, backslash,
//   trailing space, beda case, nama kosong. Entri crafted
//   terurut; badan ZIPFile::Find yang dipanggil di dalam
//   bukan klaim file ini (sudah verified terpisah).
// - Open: handle non-null, *length (dan varian length
//   nullptr), field handle +0x30 (entry length) / +0x34
//   (subOffset awal -1 + entry offset), isi byte terbaca
//   lewat OS_FileRead sisi itu (setup/probe, bukan klaim),
//   entri length 0, entri di ujung file. ReadExisting:
//   argumen size diabaikan (size 0 dan size raksasa sama-
//   sama membaca entry.length), entri length 0, offset di
//   luar EOF (buffer sentinel utuh).
// - FindFromStorage: hit zip pertama (membayangi zip
//   ketiga), hit APK lewat dispatch virtual slot 0
//   (assets/ + .mp3), prefix "./", beda case, miss
//   (out=nullptr), storage kosong; out dinormalisasi ke
//   indeks zip crafted; sesudah tiap panggilan mutex
//   storage terbukti ter-unlock (pthread_mutex_trylock)
//   dan storageMutex lazy sudah tercipta.
// - OpenFromStorage: hit zip biasa + hit APK, field
//   handle + isi terbaca, miss nullptr, storage kosong
//   nullptr. FindFromStorage di dalamnya bukan klaim case
//   ini (diklaim langsung di case-nya sendiri).
// - ZIP_AddStorage: tambah ke kosong, duplikat beda case
//   ditolak tanpa menambah, pointer sama ditolak,
//   pertumbuhan numAlloced OSArray (4 -> 9 pada entri
//   ke-5), duplikat terhadap entri pre-seed + growth dari
//   alloc kecil; identitas pointer dinormalisasi ke
//   indeks crafted, mutex ter-unlock sesudahnya.
// - UnlockStorage: pasangan LockStorage (verified, setup)
//   dari storageMutex nullptr (lazy-create), siklus
//   lock/unlock kedua, lock bersarang rekursif x2 +
//   unlock x2, dan mutex adapter non-rekursif yang di-
//   lock manual lalu di-unlock fungsi ini; bukti unlock =
//   pthread_mutex_trylock berhasil sesudahnya.
// - Menu_Show*: gMobileMenu di-seed pola deterministik
//   (orig plain "gMobileMenu", rev "_Z11gMobileMenu",
//   salinan nama lain ikut di-seed bila ter-resolve beda).
//   Cabang stack terisi / pendingScreen terisi: tidak ada
//   panggilan, byte menu 0xD0 utuh. Cabang kosong+pending
//   null: MobileMenu::InitForRetry/InitForNag diganti
//   perekam lewat slot GOT DT_JMPREL kedua DSO (pola
//   wave37) -- yang dibandingkan = jumlah panggilan +
//   this == &gMobileMenu sisi itu + menu utuh; badan
//   InitFor* sendiri (Load tekstur dsb) bukan badan
//   Menu_Show* dan tidak diklaim di sini. Kalau slot GOT
//   tidak ada di salah satu DSO (panggilan BL langsung),
//   case gagal eksplisit: klaim tidak diturunkan ke
//   cabang gate saja dan simbol tetap reversed.
//
// Batas yang dinyatakan eksplisit (quirk crash asli,
// dikecualikan -- bukan bukti perilaku): Open/OpenFrom-
// Storage atas file absen (retry 20x lalu SetPosition
// lewat handle null), Open access tulis/async (menimpa
// fixture / fileMutex async), UnlockStorage sebelum
// pernah lock (deref storageMutex null), Initialize nama
// >= 260 char (strcpy tanpa batas), APKFile::Find nama
// sangat panjang (buffer stack), ReadExisting entri di
// luar daftar. Cache /sdcard/GTASA tidak disentuh; file
// sintetis di external-files-dir APK tes sendiri, nama
// polos, storageFiles/storageMutex/BasePath/StorageRoot-
// Buffer/gMobileMenu dipulihkan sesudah case. Alokasi
// hasil Initialize/AddStorage dibiarkan bocor di fork
// child (pola wave33), tidak di-free lewat pointer yang
// sudah tertimpa quirk .idx.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit).
// Khusus Menu_Show*: keberadaan slot GOT InitForRetry/
// InitForNag di kedua DSO belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena
// ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <pthread.h>
#include <string>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace wave38 {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i32 = int32_t;
using i64 = int64_t;

template <typename T> T getAt(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(p) + off, sizeof(T));
    return v;
}
template <typename T> void putAt(void* p, size_t off, T v) {
    std::memcpy(static_cast<u8*>(p) + off, &v, sizeof(T));
}

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return false;                      \
    } while (0)

// ---------------------------------------------------------- layout
struct ZipEntry {
    u32 offset, length;
    const char* filename;
};
static_assert(sizeof(ZipEntry) == 0x10, "ZipEntry layout");
// ZIPFile/APKFile 0x128: vtable +0, entries OSArray +0x08,
// filename[260] +0x18, pooledName +0x120 (L43, TERAMATI).
struct CraftZip {
    void* vtable[1];
    u32 numAlloced, numEntries;
    ZipEntry* entries;
    char filename[260];
    void* pooledName;
};
static_assert(sizeof(CraftZip) == 0x128, "ZIPFile layout");
struct OSArrayCraft {
    u32 numAlloced, numEntries;
    void* dataPtr;
};
static_assert(sizeof(OSArrayCraft) == 0x10, "OSArray layout");

using InitFn = bool (*)(void*, const char*);
using FindFn = i32 (*)(void*, const char*);
using OpenFn = void* (*)(void*, i32, i32, u32*);
using ReadExistFn = void (*)(void*, void*, i32, void*, u32);
using FindStoreFn = i32 (*)(const char*, void**);
using OpenStoreFn = void* (*)(const char*, i32);
using AddStoreFn = bool (*)(void*);
using VoidFn = void (*)();
using OsOpenFn = i32 (*)(i32, void**, const char*, i32);
using OsReadFn = i32 (*)(void*, void*, i32);
using OsCloseFn = i32 (*)(void*);

// ---------------------------------------------------------- fixture
constexpr const char* kFixDir =
    "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/"
    "dt_w38_fix";

void mkdirs() {
    char buf[512];
    std::snprintf(buf, sizeof buf, "%s", kFixDir);
    for (char* p = buf + 1; *p; ++p)
        if (*p == '/') { *p = 0; ::mkdir(buf, 0777); *p = '/'; }
    ::mkdir(buf, 0777);
}
bool writeFix(const char* name, const void* data, size_t n) {
    char path[512];
    std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    bool ok = n == 0 || std::fwrite(data, 1, n, f) == n;
    std::fclose(f);
    return ok;
}
bool writeFix(const char* name, const std::vector<u8>& data) {
    return writeFix(name, data.data(), data.size());
}
void removeFix(const char* name) {
    char path[512];
    std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
    std::remove(path);
}

// Slot global per sisi yang di-seed + dipulihkan.
struct Side {
    OSArrayCraft* storage = nullptr; // _ZN7ZIPFile12storageFilesE
    void** mutex = nullptr;          // storageMutex
    void** mutexAlt = nullptr;       // _Z12storageMutex bila beda
    char* root = nullptr;            // StorageRootBuffer
    char** basePath = nullptr;       // BasePath
    // Simpan keadaan awal.
    OSArrayCraft savedStorage{};
    void* savedMutex = nullptr;
    void* savedMutexAlt = nullptr;
    char savedRoot[512] = {};
    char* savedBasePath = nullptr;
    char* ownBasePath = nullptr;

    void setMutex(void* v) {
        *mutex = v;
        if (mutexAlt) *mutexAlt = v;
    }
    void setStorage(u32 alloc, u32 num, void* data) {
        storage->numAlloced = alloc;
        storage->numEntries = num;
        storage->dataPtr = data;
    }
};

struct Fixture {
    Side s[2];
    bool ok = false;
    bool init(dt::Ctx& c) {
        mkdirs();
        for (int side = 0; side < 2; ++side) {
            Side& sd = s[side];
            auto sym = [&](const char* m) {
                return side ? c.revFn(m) : c.origFn(m);
            };
            sd.storage = static_cast<OSArrayCraft*>(
                sym("_ZN7ZIPFile12storageFilesE"));
            sd.mutex = static_cast<void**>(sym("storageMutex"));
            sd.mutexAlt =
                static_cast<void**>(sym("_Z12storageMutex"));
            if (sd.mutexAlt == sd.mutex) sd.mutexAlt = nullptr;
            sd.root = static_cast<char*>(sym("StorageRootBuffer"));
            sd.basePath = static_cast<char**>(sym("BasePath"));
            if (!sd.storage || !sd.mutex || !sd.root ||
                !sd.basePath) {
                c.check(false, side ? "w38 fixture global rev"
                                    : "w38 fixture global orig");
                return false;
            }
            sd.savedStorage = *sd.storage;
            sd.savedMutex = *sd.mutex;
            if (sd.mutexAlt) sd.savedMutexAlt = *sd.mutexAlt;
            std::memcpy(sd.savedRoot, sd.root, sizeof sd.savedRoot);
            sd.savedBasePath = *sd.basePath;
            char root[512];
            std::snprintf(root, sizeof root, "%s/", kFixDir);
            std::memcpy(sd.root, root, std::strlen(root) + 1);
            sd.ownBasePath = strdup("");
            *sd.basePath = sd.ownBasePath;
            // Storage kosong + mutex belum tercipta: jalur
            // fallback OS_FileOpen (FindFromStorage) dan
            // lazy-create mutex teramati dari keadaan bersih.
            sd.setStorage(0, 0, nullptr);
            sd.setMutex(nullptr);
        }
        // Pemanasan ReadApkAsZip kedua sisi (trik wave33):
        // sesudah ini cabang AAssetManager dilewati.
        using NvOpenFn = void* (*)(const char*, const char*, bool,
                                   bool);
        NvOpenFn oNv, rNv;
        PAIR("_Z7NvFOpenPKcS0_bb", oNv, rNv);
        c.check(oNv(nullptr, "/data/app/dt_no_such_w38", false,
                    true) == nullptr,
                "w38 fixture warm orig");
        c.check(rNv(nullptr, "/data/app/dt_no_such_w38", false,
                    true) == nullptr,
                "w38 fixture warm rev");
        ok = true;
        return true;
    }
    // Probe sentinel terbaca per sisi lewat OS_FileOpen/
    // Read/Close sisi itu (setup, bukan klaim).
    bool probe(dt::Ctx& c) {
        if (!ok) return false;
        const char* sentinel = "W38PROBE-sentinel-0123456789";
        if (!writeFix("w38_probe.txt", sentinel,
                      std::strlen(sentinel))) {
            c.check(false, "w38 fixture write probe");
            return false;
        }
        for (int side = 0; side < 2; ++side) {
            OsOpenFn open = side
                ? c.rev<OsOpenFn>(
                      "_Z11OS_FileOpen14OSFileDataAreaPPvPKc"
                      "16OSFileAccessType")
                : c.orig<OsOpenFn>(
                      "_Z11OS_FileOpen14OSFileDataAreaPPvPKc"
                      "16OSFileAccessType");
            OsReadFn read = side
                ? c.rev<OsReadFn>("_Z11OS_FileReadPvS_i")
                : c.orig<OsReadFn>("_Z11OS_FileReadPvS_i");
            OsCloseFn close = side
                ? c.rev<OsCloseFn>("_Z12OS_FileClosePv")
                : c.orig<OsCloseFn>("_Z12OS_FileClosePv");
            if (!open || !read || !close) {
                c.check(false, "w38 fixture OS_File resolve");
                return false;
            }
            void* h = nullptr;
            i32 rc = open(0, &h, "w38_probe.txt", 0);
            char buf[64] = {};
            i32 n = (rc == 0 && h) ? read(h, buf, 28) : -1;
            if (h) close(h);
            bool good = rc == 0 && h && n == 28 &&
                        std::memcmp(buf, sentinel, 28) == 0;
            c.check(good, side ? "w38 fixture probe rev"
                               : "w38 fixture probe orig");
            if (!good) return false;
        }
        return true;
    }
    ~Fixture() {
        if (!ok) return;
        for (int side = 0; side < 2; ++side) {
            Side& sd = s[side];
            *sd.storage = sd.savedStorage;
            sd.setMutex(sd.savedMutex);
            if (sd.mutexAlt) *sd.mutexAlt = sd.savedMutexAlt;
            std::memcpy(sd.root, sd.savedRoot, sizeof sd.savedRoot);
            *sd.basePath = sd.savedBasePath;
            std::free(sd.ownBasePath);
        }
    }
};

// Mutex storage sisi itu ter-unlock? trylock pada mutex
// rekursif yang bebas berhasil; kunci lagi dilepas bersih.
bool mutexUnlocked(Side& sd) {
    if (!*sd.mutex) return false;
    auto* m = static_cast<pthread_mutex_t*>(*sd.mutex);
    if (pthread_mutex_trylock(m) != 0) return false;
    pthread_mutex_unlock(m);
    return true;
}

// ------------------------------------------------- builder file ZIP
struct ZipSpec {
    const char* name;
    std::string data;
    u16 flags = 0;
    u16 extraLen = 0;
    bool descriptor = false; // flag bit3 + descriptor sesudah data
};
struct BuiltZip {
    std::vector<u8> bytes;
    // name -> (dataPos, length) untuk entri non-direktori.
    std::vector<ZipEntry> entries; // filename menunjuk spec
};
BuiltZip buildZip(const std::vector<ZipSpec>& specs) {
    BuiltZip out;
    auto put16 = [&](u16 v) {
        out.bytes.push_back(u8(v));
        out.bytes.push_back(u8(v >> 8));
    };
    auto put32 = [&](u32 v) {
        for (int i = 0; i < 4; ++i) out.bytes.push_back(u8(v >> 8 * i));
    };
    for (const ZipSpec& sp : specs) {
        size_t nameLen = std::strlen(sp.name);
        u32 dataPos = u32(out.bytes.size() + 30 + nameLen +
                          sp.extraLen);
        put32(0x04034B50u);
        put16(20);            // version
        put16(sp.flags);
        put16(0);             // method stored
        put16(0); put16(0);   // time/date
        put32(0);             // crc (tidak dibaca parser)
        put32(u32(sp.data.size()));
        put32(u32(sp.data.size()));
        put16(u16(nameLen));
        put16(sp.extraLen);
        out.bytes.insert(out.bytes.end(), sp.name,
                         sp.name + nameLen);
        for (u16 i = 0; i < sp.extraLen; ++i)
            out.bytes.push_back(0xE0);
        out.bytes.insert(out.bytes.end(), sp.data.begin(),
                         sp.data.end());
        if (sp.descriptor) {
            put32(0x08074B50u);
            put32(0); // crc
            put32(u32(sp.data.size()));
            put32(u32(sp.data.size()));
        }
        if (nameLen && sp.name[nameLen - 1] != '/' &&
            sp.name[nameLen - 1] != '\\')
            out.entries.push_back(
                {dataPos, u32(sp.data.size()), sp.name});
    }
    // Central directory semu: sig bukan lokal -> parser berhenti.
    put32(0x02014B50u);
    for (int i = 0; i < 42; ++i) out.bytes.push_back(0);
    return out;
}

// File .idx: u32 count, per entri offset/length/u16 nameLen/name.
std::vector<u8> buildIdx(const std::vector<ZipEntry>& entries,
                         size_t padTo = 0) {
    std::vector<u8> out;
    auto put16 = [&](u16 v) {
        out.push_back(u8(v));
        out.push_back(u8(v >> 8));
    };
    auto put32 = [&](u32 v) {
        for (int i = 0; i < 4; ++i) out.push_back(u8(v >> 8 * i));
    };
    put32(u32(entries.size()));
    for (const ZipEntry& e : entries) {
        put32(e.offset);
        put32(e.length);
        put16(u16(std::strlen(e.filename)));
        const char* n = e.filename;
        out.insert(out.end(), n, n + std::strlen(n));
    }
    if (out.size() < padTo) out.resize(padTo, 0);
    return out;
}

// Data biner deterministik 256 byte untuk Open/ReadExisting.
std::vector<u8> dataFile() {
    std::vector<u8> d(256);
    for (int i = 0; i < 256; ++i) d[i] = u8(i * 37 + 11);
    std::memcpy(d.data() + 10, "HELLO", 5);
    std::memcpy(d.data() + 100, "WXYZ", 4);
    std::memcpy(d.data() + 250, "TAIL!!", 6);
    return d;
}

// --------------------------------------------- oracle objek ZIPFile
struct ZipObs {
    bool ret = false;
    std::string filename;
    u32 numAlloced = 0, numEntries = 0;
    bool dataNonNull = false;
    bool pooledNonNull = false;
    struct E {
        u32 offset, length;
        std::string name;
        i64 poolOff; // -1 = bukan di pool
    };
    std::vector<E> entries;
    std::string pool; // isi pool s.d. akhir nama terakhir
    u8 rest[0x128] = {}; // byte objek ternormalisasi
};

ZipObs observeZip(const CraftZip& z, bool ret) {
    ZipObs o;
    o.ret = ret;
    o.filename = z.filename;
    o.numAlloced = z.numAlloced;
    o.numEntries = z.numEntries;
    o.dataNonNull = z.entries != nullptr;
    o.pooledNonNull = z.pooledName != nullptr;
    size_t poolEnd = 0;
    for (u32 i = 0; i < z.numEntries && z.entries; ++i) {
        const ZipEntry& e = z.entries[i];
        i64 poolOff = -1;
        if (z.pooledName && e.filename) {
            poolOff = e.filename -
                      static_cast<const char*>(z.pooledName);
            size_t end = size_t(poolOff) +
                         std::strlen(e.filename) + 1;
            if (end > poolEnd) poolEnd = end;
        }
        o.entries.push_back({e.offset, e.length,
                             e.filename ? e.filename : "<null>",
                             poolOff});
    }
    if (z.pooledName && poolEnd)
        o.pool.assign(static_cast<const char*>(z.pooledName),
                      poolEnd);
    std::memcpy(o.rest, &z, 0x128);
    putAt<void*>(o.rest, 0x00, nullptr); // vtable
    putAt<void*>(o.rest, 0x10, nullptr); // entries.dataPtr
    putAt<void*>(o.rest, 0x120, nullptr); // pooledName
    return o;
}

void compareZipObs(dt::Ctx& c, const ZipObs& a, const ZipObs& b,
                   const char* what) {
    c.check(a.ret == b.ret && a.filename == b.filename &&
                a.numAlloced == b.numAlloced &&
                a.numEntries == b.numEntries &&
                a.dataNonNull == b.dataNonNull &&
                a.pooledNonNull == b.pooledNonNull &&
                a.pool == b.pool,
            what);
    c.expectEq((long)a.entries.size(), (long)b.entries.size(),
               what);
    size_t n = a.entries.size() < b.entries.size()
                   ? a.entries.size()
                   : b.entries.size();
    for (size_t i = 0; i < n; ++i)
        c.check(a.entries[i].offset == b.entries[i].offset &&
                    a.entries[i].length == b.entries[i].length &&
                    a.entries[i].name == b.entries[i].name &&
                    a.entries[i].poolOff == b.entries[i].poolOff,
                what);
    c.expectMem(a.rest, b.rest, 0x128, what);
}

// Model daftar entri (nama, offset, length) persis.
void expectEntries(dt::Ctx& c, const ZipObs& o,
                   const std::vector<ZipEntry>& want,
                   const char* what) {
    c.expectEq((long)o.entries.size(), (long)want.size(), what);
    size_t n = o.entries.size() < want.size() ? o.entries.size()
                                              : want.size();
    for (size_t i = 0; i < n; ++i)
        c.check(o.entries[i].name == want[i].filename &&
                    o.entries[i].offset == want[i].offset &&
                    o.entries[i].length == want[i].length,
                what);
}

// Objek ZIPFile awal deterministik; entri lama opsional
// (nama strdup milik adapter, bocor di fork bila tertimpa).
void seedZipObj(CraftZip& z, u32 alloc,
                const std::vector<ZipEntry>& old) {
    std::memset(&z, 0xA5, sizeof z);
    z.vtable[0] = nullptr;
    z.numAlloced = alloc;
    z.numEntries = u32(old.size());
    z.entries = nullptr;
    if (alloc) {
        z.entries = static_cast<ZipEntry*>(
            std::calloc(alloc, sizeof(ZipEntry)));
        for (size_t i = 0; i < old.size(); ++i) {
            z.entries[i].offset = old[i].offset;
            z.entries[i].length = old[i].length;
            z.entries[i].filename = strdup(old[i].filename);
        }
    }
    std::memset(z.filename, 0xA5, sizeof z.filename);
    std::memcpy(z.filename, "SENTINEL", 9);
    z.pooledName = nullptr;
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave37).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return nullptr;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel =
            reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* symName =
            reinterpret_cast<const char*>(strtab + s->st_name);
        if (std::strcmp(symName, name) == 0)
            return reinterpret_cast<void**>(base + rel->r_offset);
    }
    return nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};

int g_initCount = 0;
void* g_initThis = nullptr;
void RecInit(void* thiz) {
    ++g_initCount;
    g_initThis = thiz;
}

} // namespace wave38

DT_TEST(wave38, w38_fixture_probe) {
    using namespace wave38;
    Fixture fx;
    if (!fx.init(c)) return;
    fx.probe(c);
}

DT_TEST(wave38, w38_zip_initialize, "_ZN7ZIPFile10InitializeEPKc") {
    using namespace wave38;
    InitFn oFn, rFn;
    if (!c.pair("_ZN7ZIPFile10InitializeEPKc", oFn, rFn)) return;
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;

    // File scan: urutan file b, dir/, a(extra), sub\c, z
    // (descriptor), m. Hasil terurut: a, b, m, sub\c, z.
    BuiltZip scan = buildZip({
        {"b.txt", "BBBB"},
        {"dir/", ""},
        {"a.txt", "AA", 0, 4},
        {"sub\\c.txt", "CCC"},
        {"z.bin", "ZZZZZ", 8, 0, true},
        {"m.txt", "M"},
    });
    std::vector<ZipEntry> scanSorted = scan.entries;
    // Urut strcasecmp manual sesuai model.
    std::vector<ZipEntry> wantScan;
    for (const char* n :
         {"a.txt", "b.txt", "m.txt", "sub\\c.txt", "z.bin"})
        for (const ZipEntry& e : scanSorted)
            if (std::strcmp(e.filename, n) == 0) wantScan.push_back(e);
    bool wrote =
        writeFix("w38_scan.zip", scan.bytes) &&
        writeFix("w38_bad.zip", "NOPE-not-a-zip........", 22) &&
        writeFix("w38_idx.zip", "PK dummy main", 13) &&
        writeFix("w38_idx2.zip", "PK dummy main", 13) &&
        writeFix("w38_big.zip", "PK dummy main", 13);
    std::vector<ZipEntry> idxEntries = {
        {100, 5, "z.dat"}, {200, 0, "a.dat"}, {300, 7, "dir/b.dat"}};
    std::vector<ZipEntry> idx2Entries = {
        {11, 1, "new1.dat"}, {22, 2, "new2.dat"}};
    std::vector<ZipEntry> bigEntries = {
        {1000, 9, "big1.dat"}, {2000, 9, "big2.dat"}};
    wrote = wrote &&
            writeFix("w38_idx.zip.idx", buildIdx(idxEntries)) &&
            writeFix("w38_idx2.zip.idx", buildIdx(idx2Entries)) &&
            writeFix("w38_big.zip.idx",
                     buildIdx(bigEntries, 0x200000 + 123));
    removeFix("w38_nope.zip");
    removeFix("w38_nope.zip.idx");
    removeFix("w38_scan.zip.idx");
    removeFix("w38_bad.zip.idx");
    c.check(wrote, "w38 initialize fixture write");
    if (!wrote) return;

    struct Scenario {
        const char* name;
        u32 alloc;
        std::vector<ZipEntry> old;
    };
    const Scenario scenarios[] = {
        {"w38_nope.zip", 0, {}},                    // absen
        {"w38_scan.zip", 0, {}},                    // scan
        {"w38_bad.zip", 7, {}},                     // sig salah
        {"w38_idx.zip", 0, {}},                     // .idx kecil
        {"w38_idx2.zip", 8,
         {{1, 1, "old1.dat"}, {2, 2, "old2.dat"}}}, // quirk .idx
        {"w38_big.zip", 0, {}},                     // .idx streamed
        {"w38_scan.zip", 1, {{7, 7, "0ld.txt"}}},   // scan + lama
    };
    ZipObs obs[2][7];
    for (int side = 0; side < 2; ++side) {
        InitFn fn = side ? rFn : oFn;
        for (int i = 0; i < 7; ++i) {
            CraftZip z;
            seedZipObj(z, scenarios[i].alloc, scenarios[i].old);
            bool ret = fn(&z, scenarios[i].name);
            obs[side][i] = observeZip(z, ret);
        }
    }
    for (int i = 0; i < 7; ++i)
        compareZipObs(c, obs[0][i], obs[1][i],
                      "w38 Initialize A/B");
    // Model per skenario (sisi orig; A/B di atas menyamakan rev).
    c.check(!obs[0][0].ret && obs[0][0].filename == "SENTINEL" &&
                obs[0][0].numEntries == 0 &&
                !obs[0][0].pooledNonNull,
            "w38 Initialize absen model");
    c.check(obs[0][1].ret && obs[0][1].filename == "w38_scan.zip" &&
                !obs[0][1].pooledNonNull,
            "w38 Initialize scan model");
    expectEntries(c, obs[0][1], wantScan,
                  "w38 Initialize scan entri model");
    c.check(obs[0][2].ret && obs[0][2].numEntries == 0 &&
                obs[0][2].numAlloced == 0,
            "w38 Initialize sig-salah model");
    c.check(obs[0][3].ret && obs[0][3].pooledNonNull &&
                obs[0][3].numAlloced == 3,
            "w38 Initialize idx model");
    expectEntries(c, obs[0][3], idxEntries,
                  "w38 Initialize idx entri model");
    c.check(obs[0][3].pool ==
                std::string("z.dat\0a.dat\0dir/b.dat\0", 22),
            "w38 Initialize idx pool model");
    // Quirk .idx + entri lama: [new1, new2, old2? tidak --
    // indeks 2..3 di luar alloc awal terisi calloc nol].
    // numEntries = 2 lama + 2 count = 4; entri 0..1 baru,
    // entri 2..3 sisa buffer calloc (offset/length 0, nama
    // null) karena seed alloc 8 calloc. Nama lama tertimpa.
    c.check(obs[0][4].ret && obs[0][4].numEntries == 4 &&
                obs[0][4].numAlloced == 8 &&
                obs[0][4].entries.size() == 4 &&
                obs[0][4].entries[0].name == "new1.dat" &&
                obs[0][4].entries[1].name == "new2.dat" &&
                obs[0][4].entries[2].offset == 0 &&
                obs[0][4].entries[2].name == "<null>" &&
                obs[0][4].entries[3].name == "<null>",
            "w38 Initialize idx quirk model");
    c.check(obs[0][5].ret && obs[0][5].pooledNonNull,
            "w38 Initialize idx besar model");
    expectEntries(c, obs[0][5], bigEntries,
                  "w38 Initialize idx besar entri model");
    // Scan + lama: 0ld.txt ikut terurut paling depan.
    std::vector<ZipEntry> wantScanOld = {{7, 7, "0ld.txt"}};
    wantScanOld.insert(wantScanOld.end(), wantScan.begin(),
                       wantScan.end());
    c.check(obs[0][6].ret, "w38 Initialize scan+lama model");
    expectEntries(c, obs[0][6], wantScanOld,
                  "w38 Initialize scan+lama entri model");
}

DT_TEST(wave38, w38_apk_find, "_ZN7APKFile4FindEPKc") {
    using namespace wave38;
    FindFn oFn, rFn;
    if (!c.pair("_ZN7APKFile4FindEPKc", oFn, rFn)) return;
    // Entri terurut strcasecmp untuk binary search ZIPFile::Find.
    static ZipEntry entries[] = {
        {10, 1, "assets/a.txt"},   {20, 2, "assets/b.mp3"},
        {30, 3, "assets/c"},       {40, 4, "assets/c.mp3"},
        {50, 5, "assets/dir/d.txt"},
    };
    CraftZip z[2];
    for (int side = 0; side < 2; ++side) {
        std::memset(&z[side], 0, sizeof z[side]);
        z[side].numAlloced = 5;
        z[side].numEntries = 5;
        z[side].entries = entries;
        std::strcpy(z[side].filename, "w38.apk");
    }
    struct Q { const char* name; i32 want; };
    const Q queries[] = {
        {"a.txt", 0},      // assets/a.txt
        {"b", 1},          // fallback assets/b.mp3
        {"c", 2},          // eksak menang atas c.mp3
        {"c.mp3", 3},      // assets/c.mp3 langsung
        {"dir\\d.txt", 4}, // backslash -> slash di Find
        {"dir/d.txt", 4},
        {"A.TXT", 0},      // strcasecmp
        {"a.txt  ", 0},    // trailing space dipangkas
        {"missing", -1},
        {"missing.mp3", -1},
        {"", -1},
        {"a", -1}, // assets/a dan assets/a.mp3 tidak ada
    };
    for (const Q& q : queries) {
        i32 ro = oFn(&z[0], q.name);
        i32 rr = rFn(&z[1], q.name);
        c.expectEq(ro, rr, "w38 APKFile::Find A/B");
        c.expectEq(ro, q.want, "w38 APKFile::Find model");
    }
    // APK kosong.
    CraftZip empty[2];
    for (int side = 0; side < 2; ++side) {
        std::memset(&empty[side], 0, sizeof empty[side]);
    }
    c.expectEq(oFn(&empty[0], "a.txt"), rFn(&empty[1], "a.txt"),
               "w38 APKFile::Find kosong A/B");
    c.expectEq(oFn(&empty[0], "a.txt"), -1,
               "w38 APKFile::Find kosong model");
}

DT_TEST(wave38, w38_zip_open, "_ZN7ZIPFile4OpenEi16OSFileAccessTypePj") {
    using namespace wave38;
    OpenFn oFn, rFn;
    if (!c.pair("_ZN7ZIPFile4OpenEi16OSFileAccessTypePj", oFn, rFn))
        return;
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    std::vector<u8> data = dataFile();
    c.check(writeFix("w38_data.bin", data), "w38 open fixture");
    removeFix("w38_data.bin.idx");

    static ZipEntry entries[] = {
        {10, 5, "hello.dat"}, {100, 0, "empty.dat"},
        {250, 6, "tail.dat"},
    };
    struct Obs {
        bool nonNull = false;
        u32 lengthOut = 0;
        i32 field30 = 0, field34 = 0;
        std::string bytes;
    };
    auto run = [&](int side, i32 entry, bool nullLen) {
        CraftZip z;
        std::memset(&z, 0, sizeof z);
        z.numAlloced = 3;
        z.numEntries = 3;
        z.entries = entries;
        std::strcpy(z.filename, "w38_data.bin");
        u32 len = 0xDEADBEEF;
        void* h = (side ? rFn : oFn)(&z, entry, 0,
                                     nullLen ? nullptr : &len);
        Obs o;
        o.nonNull = h != nullptr;
        o.lengthOut = len;
        if (h) {
            o.field30 = getAt<i32>(h, 0x30);
            o.field34 = getAt<i32>(h, 0x34);
            OsReadFn read = side
                ? c.rev<OsReadFn>("_Z11OS_FileReadPvS_i")
                : c.orig<OsReadFn>("_Z11OS_FileReadPvS_i");
            OsCloseFn close = side
                ? c.rev<OsCloseFn>("_Z12OS_FileClosePv")
                : c.orig<OsCloseFn>("_Z12OS_FileClosePv");
            char buf[64] = {};
            i32 want = i32(entries[entry].length);
            i32 n = read ? read(h, buf, want) : -1;
            if (n > 0) o.bytes.assign(buf, size_t(n));
            if (close) close(h);
        }
        return o;
    };
    for (i32 entry = 0; entry < 3; ++entry) {
        Obs oo = run(0, entry, false);
        Obs orr = run(1, entry, false);
        c.check(oo.nonNull == orr.nonNull &&
                    oo.lengthOut == orr.lengthOut &&
                    oo.field30 == orr.field30 &&
                    oo.field34 == orr.field34 &&
                    oo.bytes == orr.bytes,
                "w38 ZIPFile::Open A/B");
        c.check(oo.nonNull &&
                    oo.lengthOut == entries[entry].length &&
                    oo.field30 == i32(entries[entry].length) &&
                    oo.field34 == i32(entries[entry].offset) - 1,
                "w38 ZIPFile::Open model");
    }
    Obs oo = run(0, 0, true);
    Obs orr = run(1, 0, true);
    c.check(oo.nonNull && orr.nonNull && oo.bytes == "HELLO" &&
                orr.bytes == "HELLO" &&
                oo.lengthOut == 0xDEADBEEF,
            "w38 ZIPFile::Open length-null model");
    Obs tail = run(0, 2, false);
    c.check(tail.bytes == "TAIL!!", "w38 ZIPFile::Open tail model");
}

DT_TEST(wave38, w38_zip_read_exist,
        "_ZN7ZIPFile12ReadExistingEPviS0_j") {
    using namespace wave38;
    ReadExistFn oFn, rFn;
    if (!c.pair("_ZN7ZIPFile12ReadExistingEPviS0_j", oFn, rFn))
        return;
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    c.check(writeFix("w38_data.bin", dataFile()),
            "w38 read-existing fixture");
    static ZipEntry entries[] = {
        {10, 5, "hello.dat"}, {100, 0, "empty.dat"},
        {300, 10, "beyond.dat"}, {100, 4, "wxyz.dat"},
    };
    struct Obs { std::string buf; };
    auto run = [&](int side, i32 entry, u32 sizeArg) {
        CraftZip z;
        std::memset(&z, 0, sizeof z);
        z.numAlloced = 4;
        z.numEntries = 4;
        z.entries = entries;
        std::strcpy(z.filename, "w38_data.bin");
        OsOpenFn open = side
            ? c.rev<OsOpenFn>("_Z11OS_FileOpen14OSFileDataAreaPPvPKc"
                              "16OSFileAccessType")
            : c.orig<OsOpenFn>("_Z11OS_FileOpen14OSFileDataAreaPPvPKc"
                               "16OSFileAccessType");
        OsCloseFn close = side
            ? c.rev<OsCloseFn>("_Z12OS_FileClosePv")
            : c.orig<OsCloseFn>("_Z12OS_FileClosePv");
        void* h = nullptr;
        i32 rc = open ? open(0, &h, "w38_data.bin", 0) : -1;
        c.check(rc == 0 && h != nullptr,
                "w38 ReadExisting handle setup");
        char buf[64];
        std::memset(buf, 0x5A, sizeof buf);
        if (h) (side ? rFn : oFn)(&z, h, entry, buf, sizeArg);
        if (h && close) close(h);
        return Obs{std::string(buf, sizeof buf)};
    };
    struct Q { i32 entry; u32 size; const char* want; };
    const Q queries[] = {
        {0, 0, "HELLO"},        // size diabaikan
        {0, 9999, "HELLO"},     // tetap entry.length
        {3, 1, "WXYZ"},
        {1, 50, ""},            // length 0: sentinel utuh
        {2, 10, ""},            // di luar EOF: sentinel utuh
    };
    for (const Q& q : queries) {
        Obs oo = run(0, q.entry, q.size);
        Obs orr = run(1, q.entry, q.size);
        c.check(oo.buf == orr.buf, "w38 ReadExisting A/B");
        size_t wl = std::strlen(q.want);
        bool model = oo.buf.compare(0, wl, q.want) == 0;
        for (size_t i = wl; i < oo.buf.size(); ++i)
            model = model && u8(oo.buf[i]) == 0x5A;
        c.check(model, "w38 ReadExisting model");
    }
}

// Crafted storage bersama Find/OpenFromStorage: zipA biasa,
// apkB (vtable APKFile::Find), zipC membayangi nama zipA.
namespace wave38 {
struct CraftStorage {
    CraftZip zips[2][3];
    ZipEntry entriesA[2] = {{10, 5, "a.dat"}, {100, 4, "b.dat"}};
    ZipEntry entriesB[2] = {{10, 5, "assets/x.dat"},
                            {100, 4, "assets/y.mp3"}};
    ZipEntry entriesC[1] = {{0, 9, "a.dat"}};
    CraftZip* ptrs[2][3];
    bool init(dt::Ctx& c, Fixture& fx, int count) {
        void* zipFind[2] = {c.origFn("_ZN7ZIPFile4FindEPKc"),
                            c.revFn("_ZN7ZIPFile4FindEPKc")};
        void* apkFind[2] = {c.origFn("_ZN7APKFile4FindEPKc"),
                            c.revFn("_ZN7APKFile4FindEPKc")};
        if (!zipFind[0] || !zipFind[1] || !apkFind[0] ||
            !apkFind[1]) {
            c.check(false, "w38 crafted vtable resolve");
            return false;
        }
        const char* names[3] = {"w38_data.bin", "w38_data.bin",
                                "w38_shadow.zip"};
        ZipEntry* ents[3] = {entriesA, entriesB, entriesC};
        u32 counts[3] = {2, 2, 1};
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < 3; ++i) {
                CraftZip& z = zips[side][i];
                std::memset(&z, 0, sizeof z);
                z.vtable[0] = i == 1 ? apkFind[side] : zipFind[side];
                z.numAlloced = counts[i];
                z.numEntries = counts[i];
                z.entries = ents[i];
                std::strcpy(z.filename, names[i]);
                ptrs[side][i] = &z;
            }
            fx.s[side].setStorage(3, u32(count), ptrs[side]);
            fx.s[side].setMutex(nullptr);
        }
        return true;
    }
    int indexOf(int side, void* p) const {
        if (!p) return -1;
        for (int i = 0; i < 3; ++i)
            if (ptrs[side][i] == p) return i;
        return -2;
    }
};
} // namespace wave38

DT_TEST(wave38, w38_zip_find_store,
        "_ZN7ZIPFile15FindFromStorageEPKcPPS_") {
    using namespace wave38;
    FindStoreFn oFn, rFn;
    if (!c.pair("_ZN7ZIPFile15FindFromStorageEPKcPPS_", oFn, rFn))
        return;
    Fixture fx;
    if (!fx.init(c)) return;
    CraftStorage cs;
    if (!cs.init(c, fx, 3)) return;
    struct Q { const char* name; i32 wantIdx; int wantZip; };
    const Q queries[] = {
        {"a.dat", 0, 0},   // zipA, bukan zipC bayangan
        {"b.dat", 1, 0},
        {"x.dat", 0, 1},   // APK assets/x.dat
        {"y", 1, 1},       // APK assets/y.mp3
        {"./a.dat", 0, 0},
        {"A.DAT", 0, 0},
        {"missing.dat", -1, -1},
        {"", -1, -1},
    };
    for (const Q& q : queries) {
        void* outO = reinterpret_cast<void*>(uintptr_t(0x1234));
        void* outR = reinterpret_cast<void*>(uintptr_t(0x1234));
        i32 ro = oFn(q.name, &outO);
        bool unlockedO = mutexUnlocked(fx.s[0]);
        i32 rr = rFn(q.name, &outR);
        bool unlockedR = mutexUnlocked(fx.s[1]);
        c.expectEq(ro, rr, "w38 FindFromStorage A/B");
        c.expectEq(cs.indexOf(0, outO), cs.indexOf(1, outR),
                   "w38 FindFromStorage out A/B");
        c.expectEq(ro, q.wantIdx, "w38 FindFromStorage model");
        c.expectEq(cs.indexOf(0, outO), q.wantZip,
                   "w38 FindFromStorage zip model");
        c.check(unlockedO && unlockedR,
                "w38 FindFromStorage mutex ter-unlock");
        c.check(*fx.s[0].mutex != nullptr &&
                    *fx.s[1].mutex != nullptr,
                "w38 FindFromStorage mutex lazy tercipta");
    }
    // Storage kosong.
    for (int side = 0; side < 2; ++side)
        fx.s[side].setStorage(0, 0, nullptr);
    void* outO = reinterpret_cast<void*>(uintptr_t(0x1234));
    void* outR = reinterpret_cast<void*>(uintptr_t(0x1234));
    c.expectEq(oFn("a.dat", &outO), rFn("a.dat", &outR),
               "w38 FindFromStorage kosong A/B");
    c.check(outO == nullptr && outR == nullptr,
            "w38 FindFromStorage kosong model");
}

DT_TEST(wave38, w38_zip_open_store,
        "_ZN7ZIPFile15OpenFromStorageEPKc16OSFileAccessType") {
    using namespace wave38;
    OpenStoreFn oFn, rFn;
    if (!c.pair("_ZN7ZIPFile15OpenFromStorageEPKc16OSFileAccessType",
                oFn, rFn))
        return;
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    c.check(writeFix("w38_data.bin", dataFile()),
            "w38 open-storage fixture");
    CraftStorage cs;
    if (!cs.init(c, fx, 3)) return;
    struct Obs {
        bool nonNull = false;
        i32 field30 = 0, field34 = 0;
        std::string bytes;
    };
    auto run = [&](int side, const char* name, i32 readLen) {
        void* h = (side ? rFn : oFn)(name, 0);
        Obs o;
        o.nonNull = h != nullptr;
        if (h) {
            o.field30 = getAt<i32>(h, 0x30);
            o.field34 = getAt<i32>(h, 0x34);
            OsReadFn read = side
                ? c.rev<OsReadFn>("_Z11OS_FileReadPvS_i")
                : c.orig<OsReadFn>("_Z11OS_FileReadPvS_i");
            OsCloseFn close = side
                ? c.rev<OsCloseFn>("_Z12OS_FileClosePv")
                : c.orig<OsCloseFn>("_Z12OS_FileClosePv");
            char buf[64] = {};
            i32 n = read ? read(h, buf, readLen) : -1;
            if (n > 0) o.bytes.assign(buf, size_t(n));
            if (close) close(h);
        }
        return o;
    };
    struct Q {
        const char* name;
        i32 readLen;
        i32 want30, want34;
        const char* wantBytes;
    };
    const Q queries[] = {
        {"a.dat", 5, 5, 9, "HELLO"},   // zipA offset 10
        {"b.dat", 4, 4, 99, "WXYZ"},   // zipA offset 100
        {"x.dat", 5, 5, 9, "HELLO"},   // APK assets/x.dat
        {"y", 4, 4, 99, "WXYZ"},       // APK assets/y.mp3
    };
    for (const Q& q : queries) {
        Obs oo = run(0, q.name, q.readLen);
        Obs orr = run(1, q.name, q.readLen);
        c.check(oo.nonNull == orr.nonNull &&
                    oo.field30 == orr.field30 &&
                    oo.field34 == orr.field34 &&
                    oo.bytes == orr.bytes,
                "w38 OpenFromStorage A/B");
        c.check(oo.nonNull && oo.field30 == q.want30 &&
                    oo.field34 == q.want34 &&
                    oo.bytes == q.wantBytes,
                "w38 OpenFromStorage model");
    }
    c.check(run(0, "missing.dat", 1).nonNull ==
                    run(1, "missing.dat", 1).nonNull &&
                !run(0, "missing.dat", 1).nonNull,
            "w38 OpenFromStorage miss model");
    for (int side = 0; side < 2; ++side)
        fx.s[side].setStorage(0, 0, nullptr);
    c.check(!run(0, "a.dat", 1).nonNull &&
                !run(1, "a.dat", 1).nonNull,
            "w38 OpenFromStorage kosong model");
}

DT_TEST(wave38, w38_zip_add_store, "_Z14ZIP_AddStorageP7ZIPFile") {
    using namespace wave38;
    AddStoreFn oFn, rFn;
    if (!c.pair("_Z14ZIP_AddStorageP7ZIPFile", oFn, rFn)) return;
    Fixture fx;
    if (!fx.init(c)) return;
    // Crafted zip per sisi, filename saja yang dibaca.
    CraftZip zips[2][8];
    const char* names[8] = {"One.zip", "ONE.ZIP", "two.zip",
                            "three.zip", "four.zip", "five.zip",
                            "six.zip", "pre.zip"};
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 8; ++i) {
            std::memset(&zips[side][i], 0, sizeof zips[side][i]);
            std::strcpy(zips[side][i].filename, names[i]);
        }
    auto storageObs = [&](int side) {
        OSArrayCraft* st = fx.s[side].storage;
        std::vector<int> idx;
        auto** data = static_cast<CraftZip**>(st->dataPtr);
        for (u32 i = 0; i < st->numEntries; ++i) {
            int found = -2;
            for (int j = 0; j < 8; ++j)
                if (data && data[i] == &zips[side][j]) found = j;
            idx.push_back(found);
        }
        return idx;
    };
    // Urutan: tambah One, duplikat ONE.ZIP, two, pointer
    // sama lagi, three, four, five (growth ke-5: cap 9).
    const int order[] = {0, 1, 2, 0, 3, 4, 5};
    const bool wantRet[] = {true, false, true, false,
                            true, true, true};
    for (int side = 0; side < 2; ++side) {
        fx.s[side].setStorage(0, 0, nullptr);
        fx.s[side].setMutex(nullptr);
    }
    for (size_t k = 0; k < 7; ++k) {
        bool ro = oFn(&zips[0][order[k]]);
        bool unlockedO = mutexUnlocked(fx.s[0]);
        bool rr = rFn(&zips[1][order[k]]);
        bool unlockedR = mutexUnlocked(fx.s[1]);
        c.check(ro == rr, "w38 ZIP_AddStorage A/B");
        c.check(ro == wantRet[k], "w38 ZIP_AddStorage model");
        c.check(unlockedO && unlockedR,
                "w38 ZIP_AddStorage mutex ter-unlock");
        c.check(fx.s[0].storage->numAlloced ==
                        fx.s[1].storage->numAlloced &&
                    fx.s[0].storage->numEntries ==
                        fx.s[1].storage->numEntries &&
                    storageObs(0) == storageObs(1),
                "w38 ZIP_AddStorage storage A/B");
    }
    c.check(fx.s[0].storage->numEntries == 5 &&
                fx.s[0].storage->numAlloced == 9 &&
                storageObs(0) ==
                    std::vector<int>({0, 2, 3, 4, 5}),
            "w38 ZIP_AddStorage growth model");
    // Pre-seed alloc kecil: duplikat terhadap isi lama,
    // lalu tambah baru memicu growth 2 -> 7.
    CraftZip* pre[2][2];
    for (int side = 0; side < 2; ++side) {
        pre[side][0] = &zips[side][7]; // pre.zip
        pre[side][1] = &zips[side][2]; // two.zip
        auto** data = static_cast<CraftZip**>(
            std::malloc(2 * sizeof(CraftZip*)));
        data[0] = pre[side][0];
        data[1] = pre[side][1];
        fx.s[side].setStorage(2, 2, data);
    }
    bool dupO = oFn(&zips[0][7]);
    bool dupR = rFn(&zips[1][7]);
    c.check(!dupO && !dupR,
            "w38 ZIP_AddStorage duplikat pre-seed");
    bool ro = oFn(&zips[0][6]);
    bool rr = rFn(&zips[1][6]);
    c.check(ro && rr && fx.s[0].storage->numEntries == 3 &&
                fx.s[0].storage->numAlloced == 7 &&
                fx.s[1].storage->numAlloced == 7 &&
                storageObs(0) == storageObs(1) &&
                storageObs(0) == std::vector<int>({7, 2, 6}),
            "w38 ZIP_AddStorage growth pre-seed model");
}

DT_TEST(wave38, w38_unlock_storage, "_Z13UnlockStoragev") {
    using namespace wave38;
    VoidFn oFn, rFn, oLock, rLock;
    if (!c.pair("_Z13UnlockStoragev", oFn, rFn)) return;
    if (!c.pair("_Z11LockStoragev", oLock, rLock)) return;
    Fixture fx;
    if (!fx.init(c)) return;
    for (int side = 0; side < 2; ++side) {
        Side& sd = fx.s[side];
        VoidFn lock = side ? rLock : oLock;
        VoidFn unlock = side ? rFn : oFn;
        sd.setMutex(nullptr);
        lock(); // lazy-create + lock (setup verified)
        c.check(*sd.mutex != nullptr,
                "w38 UnlockStorage mutex lazy tercipta");
        // Sedang terkunci oleh thread ini (rekursif):
        // trylock thread sama selalu berhasil dan akan
        // meng-unlock satu level, jadi bukti unlock hanya
        // diambil sesudah unlock() di bawah.
        unlock();
        c.check(mutexUnlocked(sd),
                "w38 UnlockStorage sesudah lock model");
        // Siklus kedua + bersarang x2.
        lock();
        lock();
        unlock();
        unlock();
        c.check(mutexUnlocked(sd),
                "w38 UnlockStorage bersarang model");
        // Mutex adapter non-rekursif: lock manual, unlock
        // lewat fungsi ini, trylock harus berhasil.
        alignas(8) static char buf[2][0x30];
        std::memset(buf[side], 0, sizeof buf[side]);
        auto* m = reinterpret_cast<pthread_mutex_t*>(buf[side]);
        pthread_mutex_init(m, nullptr);
        sd.setMutex(buf[side]);
        pthread_mutex_lock(m);
        unlock();
        bool free_ = pthread_mutex_trylock(m) == 0;
        if (free_) pthread_mutex_unlock(m);
        c.check(free_, "w38 UnlockStorage mutex adapter model");
        pthread_mutex_destroy(m);
        sd.setMutex(nullptr);
    }
}

// Menu_Show*: perekam InitFor* lewat GOT + menu utuh.
namespace wave38 {
bool menuCase(dt::Ctx& c, const char* showMangled,
              const char* initMangled, const char* what) {
    VoidFn oShow, rShow;
    if (!c.pair(showMangled, oShow, rShow)) return false;
    // gMobileMenu: orig plain, rev mangled (hud_core2);
    // salinan nama lain ikut di-seed bila beda alamat.
    u8* menu[2] = {static_cast<u8*>(c.origFn("gMobileMenu")),
                   static_cast<u8*>(c.revFn("_Z11gMobileMenu"))};
    u8* menuAlt[2] = {
        static_cast<u8*>(c.origFn("_Z11gMobileMenu")),
        static_cast<u8*>(c.revFn("gMobileMenu"))};
    if (!menu[0] || !menu[1]) {
        c.check(false, "w38 gMobileMenu resolve");
        return false;
    }
    for (int side = 0; side < 2; ++side)
        if (menuAlt[side] == menu[side]) menuAlt[side] = nullptr;
    u8 saved[2][0xD0], savedAlt[2][0xD0];
    for (int side = 0; side < 2; ++side) {
        std::memcpy(saved[side], menu[side], 0xD0);
        if (menuAlt[side])
            std::memcpy(savedAlt[side], menuAlt[side], 0xD0);
    }
    // Slot GOT InitFor* kedua DSO; tidak ada = gagal
    // eksplisit (lihat header), bukan klaim gate saja.
    std::string revInit = std::string("rev_") + initMangled;
    void** oSlot = findGotSlot((void*)oShow, initMangled);
    void** rSlot = findGotSlot((void*)rShow, revInit.c_str());
    c.check(oSlot != nullptr, "w38 slot GOT orig InitFor");
    c.check(rSlot != nullptr, "w38 slot GOT rev InitFor");
    if (!oSlot || !rSlot) {
        for (int side = 0; side < 2; ++side) {
            std::memcpy(menu[side], saved[side], 0xD0);
            if (menuAlt[side])
                std::memcpy(menuAlt[side], savedAlt[side], 0xD0);
        }
        return false;
    }
    GotPatch po, pr;
    bool okO = po.apply(oSlot, (void*)&RecInit);
    bool okR = pr.apply(rSlot, (void*)&RecInit);
    c.check(okO && okR, "w38 GOT patch InitFor");
    if (!okO || !okR) {
        po.restore();
        pr.restore();
        return false;
    }
    static void* stackData[4] = {nullptr, nullptr, nullptr,
                                 nullptr};
    static char pendingSentinel;
    struct Scenario { u32 stackNum; bool pending; int want; };
    const Scenario scenarios[] = {
        {0, false, 1}, // kosong: InitFor* dipanggil
        {2, false, 0}, // stack terisi
        {0, true, 0},  // pending terisi
        {3, true, 0},
    };
    for (const Scenario& sc : scenarios) {
        int counts[2] = {0, 0};
        void* thisPtr[2] = {nullptr, nullptr};
        u8 after[2][0xD0];
        for (int side = 0; side < 2; ++side) {
            for (u8* m : {menu[side], menuAlt[side]}) {
                if (!m) continue;
                std::memset(m, 0x5A, 0xD0);
                putAt<u32>(m, 0x20, 4);            // alloc
                putAt<u32>(m, 0x24, sc.stackNum);  // numEntries
                putAt<void*>(m, 0x28, stackData);  // dataPtr
                putAt<void*>(m, 0x30,
                             sc.pending
                                 ? (void*)&pendingSentinel
                                 : nullptr);
            }
            g_initCount = 0;
            g_initThis = nullptr;
            (side ? rShow : oShow)();
            counts[side] = g_initCount;
            thisPtr[side] = g_initThis;
            std::memcpy(after[side], menu[side], 0xD0);
        }
        c.expectEq(counts[0], counts[1], what);
        c.expectEq(counts[0], sc.want, what);
        if (sc.want) {
            c.check(thisPtr[0] == menu[0], what);
            c.check(thisPtr[1] == menu[1], what);
        }
        // Menu utuh + identik antar sisi di semua cabang.
        c.expectMem(after[0], after[1], 0xD0, what);
        u8 wantMenu[0xD0];
        std::memset(wantMenu, 0x5A, sizeof wantMenu);
        putAt<u32>(wantMenu, 0x20, 4);
        putAt<u32>(wantMenu, 0x24, sc.stackNum);
        putAt<void*>(wantMenu, 0x28, stackData);
        putAt<void*>(wantMenu, 0x30,
                     sc.pending ? (void*)&pendingSentinel
                                : nullptr);
        c.expectMem(after[0], wantMenu, 0xD0, what);
    }
    po.restore();
    pr.restore();
    for (int side = 0; side < 2; ++side) {
        std::memcpy(menu[side], saved[side], 0xD0);
        if (menuAlt[side])
            std::memcpy(menuAlt[side], savedAlt[side], 0xD0);
    }
    return true;
}
} // namespace wave38

DT_TEST(wave38, w38_menu_retry, "_Z21Menu_ShowMissionRetryv") {
    wave38::menuCase(c, "_Z21Menu_ShowMissionRetryv",
                     "_ZN10MobileMenu12InitForRetryEv",
                     "w38 Menu_ShowMissionRetry");
}

DT_TEST(wave38, w38_menu_nag, "_Z12Menu_ShowNagv") {
    wave38::menuCase(c, "_Z12Menu_ShowNagv",
                     "_ZN10MobileMenu10InitForNagEv",
                     "w38 Menu_ShowNag");
}
