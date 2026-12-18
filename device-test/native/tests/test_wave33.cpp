// Differential A/B wave 33: upgrade parsial gelombang 3 --
// cluster cache-parse + cluster termurah lain yang berbagi
// fixture-nya. HEAD 83c1831, verified 12.636/18.265.
//
// Gelombang 1 = FX probe file (wave31, 42), gelombang 2 =
// forward JNI war_media (wave32, 40). Sisa contoh yang disebut
// header wave32: cache-parse (P-col coremath/g04 6 +
// CINFO.BIN start/endCache + LoadCollisionFile nama = 9) dan
// RwIm2D/CFont (ditolak wave32: panggilan render/font bersama
// tidak teramati). File ini mengambil cache-parse 9 itu plus
// cluster termurah berikutnya yang prasyaratnya sama persis
// dengan separuh cache-parse: sisa P-file CFileMgr g04 yang
// belum diklaim (7; ReadLine/CloseFile sudah wave31,
// OpenFile/Seek verified). Satu fixture file sintetis +
// seeding layer OS membuka keduanya; tidak ada infra baru di
// luar pola wave17 (pool/model-info palsu), wave25
// (StorageRootBuffer/BasePath), wave31 (probe fixture).
//
// Klaim file ini: 16 simbol, 13 case + 1 case probe tanpa
// klaim. Semua `reversed`, belum diklaim DT_TEST mana pun
// (dicek ledger + seluruh native/tests/*.cpp saat ditulis),
// dipanggil literal di body case-nya pada cabang pembentuk
// badannya, bukan gate/empty-state saja:
//   w33_col_v1              LoadCollisionModel (COLL v1)
//   w33_col_ver2/3/4        LoadCollisionModelVer2/3/4
//   w33_col_file_buffer     LoadCollisionFile(buffer,size,area)
//   w33_col_file_firsttime  LoadCollisionFileFirstTime
//   w33_col_file_name       LoadCollisionFile(name,area)
//   w33_cache_start         CColAccel::startCache
//   w33_cache_end           CColAccel::endCache
//   w33_filemgr_loadfile    CFileMgr::LoadFile
//   w33_filemgr_write       OpenFileForWriting + Write
//   w33_filemgr_read        Read_old + ReadBytes
//   w33_filemgr_size_tell   GetTotalSize + Tell
//
// Oracle collision: header CColModel (m_pColData
// dinormalisasi), header CCollisionData (count/flag bit
// terdefinisi; byte flag Ver2/3/4 dimask 0x07 karena bit
// 3-7 sampah malloc -- TERAMATI source), isi array
// sphere/box/line/triangle/shadow/vertex, offset pointer
// relatif terhadap blok single-alloc + isi payload utuh
// (Ver2/3/4), slot pool CColModel, registry model-info,
// ColDef area, item addCacheCol, cursor pencarian. Tail
// padding hasil konversi (sphere +0x13, box +0x1B, triangle
// +0x0E..0x0F) sampah heap -> tidak dibandingkan, sama
// seperti wave17 expectData.
//
// Fixture file: file sintetis di external-files-dir APK tes
// sendiri (dt_w33_fix), cache /sdcard/GTASA tidak disentuh.
// Seeding per sisi (dipulihkan sesudah case):
// StorageRootBuffer=dir+"/", BasePath=strdup(""),
// CFileMgr::ms_dirName="", fileDataArea=0, sehingga nama
// polos "w33_*.bin" terbaca lewat NvFOpen
// (StorageRootBuffer+nama) dan tertulis lewat jalur
// userArea OS_FileOpen (StorageRootBuffer+"/"+BasePath+
// nama). Pemanasan ReadApkAsZip kedua sisi (trik
// test_lib_media/wave20) wajib sebelum baca file absen,
// kalau tidak NvFOpen kedua memanggil
// AAssetManager_open(nullptr). Case probe memvalidasi isi
// sentinel terbaca + jalur tulis membuka file; probe gagal
// = semua case file berhenti di check fixture yang sama,
// tidak ada pass diam-diam dan klaim tidak diturunkan ke
// jalur kosong.
//
// Batas yang dinyatakan eksplisit (quirk crash/UB asli,
// dikecualikan -- bukan bukti perilaku):
// - LoadCollisionFile(name) file absen: OS_FileRead(nullptr)
//   deref handle. Hanya file ada yang diuji.
// - LoadCollisionFile(name) model tanpa col model: hasil
//   `new CColModel` dibuang lalu load menulis lewat null
//   (quirk TERAMATI source). Model diuji selalu punya col
//   model; cabang buat-baru teruji di varian buffer.
// - COLL v1 vertex: alokasi count*6, copy count*12 (heap
//   overflow asli, TERAMATI). Diuji count 1-2 saja; lolosnya
//   bisa bergantung slack malloc bionic (risiko tercatat
//   g04). Fork-per-case menampung crash; crash = case
//   gagal, bukan verified palsu.
// - Count triangle negatif Ver2/3/4 (malloc raksasa) dan
//   offset triangle 0 dengan count>0 (GetNoVectors deref
//   array null) tidak diuji.
// - Handle null untuk Read_old/ReadBytes/Write/GetTotalSize/
//   Tell dan endCache SAVING yang gagal membuka file
//   (Write lewat handle 0) crash di OS layer; tidak diuji.
// - LoadFile cabang nama ber-':' diuji apa adanya (A/B
//   return+buffer), hasil absolutnya bergantung resolusi
//   path OS layer dan tidak diklaim sebagai ekspektasi.
// - startCache jalur SAVING: isi array col/ipl/section hasil
//   new[] tidak terinisialisasi (hanya non-null + ctor CRect
//   iplDefs/colBounds yang teramati); ukuran alokasi
//   m_iCachingIPLSize tidak teramati tanpa menulis keluar
//   batas dan tidak diklaim terbukti.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit).
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string.h>
#include <initializer_list>
#include <sys/stat.h>
#include <vector>

namespace wave33 {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

template <typename T> void put(void* b, size_t off, T v) {
    std::memcpy(static_cast<u8*>(b) + off, &v, sizeof(T));
}
template <typename T> T get(const void* b, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(b) + off, sizeof(T));
    return v;
}

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// Resolve a data symbol on one side (0 = orig, 1 = rev).
template <typename T> T* gslot(dt::Ctx& c, int side, const char* m) {
    return side ? c.rev<T*>(m) : c.orig<T*>(m);
}

// Seeding guard: pointer/i32 slots + byte regions, restored
// in reverse order. Repeated set() of one slot is fine.
struct Guard {
    struct SavedPtr { void** slot; void* old; };
    struct SavedI32 { i32* slot; i32 old; };
    struct SavedBytes { u8* addr; u8 buf[512]; size_t n; };
    SavedPtr savedPtr[256];
    int nPtr = 0;
    SavedI32 savedI32[128];
    int nI32 = 0;
    SavedBytes savedBytes[16];
    int nBytes = 0;
    bool ok = true;

    void set(dt::Ctx& c, int side, const char* m, void* value) {
        void** slot = gslot<void*>(c, side, m);
        if (!slot) { c.check(false, m); ok = false; return; }
        if (nPtr < 256) savedPtr[nPtr++] = {slot, *slot};
        *slot = value;
    }
    void setI32(dt::Ctx& c, int side, const char* m, i32 value) {
        i32* slot = gslot<i32>(c, side, m);
        if (!slot) { c.check(false, m); ok = false; return; }
        if (nI32 < 128) savedI32[nI32++] = {slot, *slot};
        *slot = value;
    }
    void seedBytes(dt::Ctx& c, int side, const char* m,
                   const void* src, size_t n) {
        u8* addr = gslot<u8>(c, side, m);
        if (!addr || n > 512) { c.check(false, m); ok = false; return; }
        if (nBytes < 16) {
            SavedBytes& s = savedBytes[nBytes++];
            s.addr = addr;
            s.n = n;
            std::memcpy(s.buf, addr, n);
        }
        std::memcpy(addr, src, n);
    }
    ~Guard() {
        for (int i = nBytes - 1; i >= 0; --i)
            std::memcpy(savedBytes[i].addr, savedBytes[i].buf,
                        savedBytes[i].n);
        for (int i = nI32 - 1; i >= 0; --i)
            *savedI32[i].slot = savedI32[i].old;
        for (int i = nPtr - 1; i >= 0; --i)
            *savedPtr[i].slot = savedPtr[i].old;
    }
};

// ---------------------------------------------------------- layouts
struct Vec { float x, y, z; };                  // CVector 0x0C
struct Rect { float left, top, right, bottom; }; // CRect 0x10
struct ColDef {                                 // 0x2C
    Rect bb;
    char name[18];
    i16 firstModel, lastModel, refCount;
    u8 loaded, required, inMemoryAlways, interior;
};
static_assert(sizeof(ColDef) == 0x2C, "ColDef layout");

// Per-side fake state (pola wave17 saveloadetc/09).
struct Side {
    alignas(16) u8 colPoolObj[0x20];
    ColDef defs[255];
    u8 defFlags[255];
    alignas(16) u8 colModelPoolObj[0x20];
    alignas(16) u8 colModels[64 * 0x38];
    u8 colModelFlags[64];
    alignas(16) u8 modelInfo[16][0x48];
    alignas(16) u8 colItems[64 * 0x30]; // CColAccelItem

    void poolInit(u8* obj, void* storage, u8* flags, i32 size,
                  i32 firstFree) {
        std::memset(obj, 0, 0x20);
        put<void*>(obj, 0x00, storage);
        put<void*>(obj, 0x08, flags);
        put<i32>(obj, 0x10, size);
        put<i32>(obj, 0x14, firstFree);
        put<u8>(obj, 0x18, 0); // ownsAllocations: static buffers
        std::memset(flags, 0x80, (size_t)size); // all free
    }
    void reset() {
        std::memset(defs, 0x5A, sizeof defs);
        poolInit(colPoolObj, defs, defFlags, 255, 0);
        std::memset(colModels, 0x5A, sizeof colModels);
        poolInit(colModelPoolObj, colModels, colModelFlags, 64, 0);
        std::memset(modelInfo, 0, sizeof modelInfo);
        std::memset(colItems, 0x5A, sizeof colItems);
    }
    void useDef(int slot, i16 first, i16 last) {
        ColDef d;
        std::memset(&d, 0x5A, sizeof d);
        d.bb = {-10.f, 10.f, 10.f, -10.f};
        d.firstModel = first;
        d.lastModel = last;
        d.refCount = 0;
        d.loaded = d.required = d.inMemoryAlways = d.interior = 0;
        defs[slot] = d;
        defFlags[slot] = 0x01;
    }
};
Side g_side[2];

// Fake CBaseModelInfo vtable (pola wave17): slot 5
// GetModelType (type byte at +0x44 of the dummy), slot 6
// GetTimeInfo -> nullptr; everything else returns 0/nullptr.
void* fakeRetNull(void*) { return nullptr; }
i32 fakeModelType(void* self) {
    return static_cast<u8*>(self)[0x44];
}
void* g_fakeVtable[16] = {
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeModelType,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull,
};
void initModelInfo(Side& s, int idx, u16 flags, void* colModel,
                   u32 hash, u8 type) {
    u8* m = s.modelInfo[idx];
    std::memset(m, 0, 0x48);
    put<void*>(m, 0x00, g_fakeVtable);
    put<u32>(m, 0x08, hash);       // m_hashKey
    put<u16>(m, 0x2C, flags);      // m_flags (0x80 = owns col)
    put<void*>(m, 0x30, colModel); // m_pColModel
    put<float>(m, 0x38, 100.f);    // m_lodDistance
    m[0x44] = type;
}

bool installPools(dt::Ctx& c, Guard& g) {
    for (int side = 0; side < 2; ++side) {
        g.set(c, side, "_ZN9CColStore11ms_pColPoolE",
              g_side[side].colPoolObj);
        g.set(c, side, "_ZN6CPools16ms_pColModelPoolE",
              g_side[side].colModelPoolObj);
        g.setI32(c, side,
                 "_ZN10CModelInfo23ms_lastPositionSearchedE", 0);
    }
    return g.ok;
}

// ms_modelInfoPtrs[20000]: save + zero the whole array on
// both sides (GetModelInfo scans all of it; leftover entries
// must not be dereferenced), seed ours, restore on scope
// exit.
struct ModelPtrs {
    alignas(16) static void* saved[2][20000];
    void** arr[2] = {nullptr, nullptr};
    bool ok = false;
    bool install(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            arr[side] = gslot<void*>(
                c, side, "_ZN10CModelInfo16ms_modelInfoPtrsE");
            if (!arr[side]) {
                c.check(false, "ms_modelInfoPtrs");
                return false;
            }
            std::memcpy(saved[side], arr[side], sizeof saved[side]);
            std::memset(arr[side], 0, sizeof saved[side]);
        }
        ok = true;
        return true;
    }
    void clear() {
        if (!ok) return;
        for (int side = 0; side < 2; ++side)
            std::memset(arr[side], 0, sizeof saved[side]);
    }
    void seed(int index, int dummyIdx) {
        for (int side = 0; side < 2; ++side)
            arr[side][index] = g_side[side].modelInfo[dummyIdx];
    }
    ~ModelPtrs() {
        if (!ok) return;
        for (int side = 0; side < 2; ++side)
            std::memcpy(arr[side], saved[side], sizeof saved[side]);
    }
};
alignas(16) void* ModelPtrs::saved[2][20000];

using HashFn = u32 (*)(const char*);
HashFn hashFn(dt::Ctx& c) {
    HashFn h = c.orig<HashFn>("_ZN7CKeyGen15GetUppercaseKeyEPKc");
    if (!h) c.check(false, "GetUppercaseKey resolve");
    return h;
}

// ------------------------------------------------- collision oracle
struct DataExpect {
    bool singleAlloc = false; // ptr offsets vs data base matter
    u8 flagMask = 0xFF;       // CCollisionData flag byte +0x07
    int vertCount = 0;        // converted vertex array length
    int shadVertCount = 0;    // converted shadow vertex length
    size_t payloadSize = 0;   // single-alloc payload at data+0x58
};

void expectColData(dt::Ctx& c, const u8* a, const u8* b,
                   const DataExpect& ex, const char* what) {
    c.check((a != nullptr) == (b != nullptr), what);
    if (!a || !b) return;
    // Counts + flag byte (masked), shadow counts.
    alignas(16) u8 ha[0x08], hb[0x08];
    std::memcpy(ha, a, 0x08);
    std::memcpy(hb, b, 0x08);
    ha[0x07] &= ex.flagMask;
    hb[0x07] &= ex.flagMask;
    c.expectMem(ha, hb, 0x08, what);
    c.expectMem(a + 0x38, b + 0x38, 0x08, what);
    // Pointer slots: null-ness always; offset from the data
    // block for single-alloc (sphere/box/line/modelSec point
    // into/near the block; converted arrays are separate
    // mallocs and only null-ness + contents are compared).
    const size_t ptrOffs[] = {0x08, 0x10, 0x18, 0x20, 0x28,
                              0x30, 0x40, 0x48, 0x50};
    for (size_t off : ptrOffs) {
        const u8* pa = get<const u8*>(a, off);
        const u8* pb = get<const u8*>(b, off);
        c.check((pa != nullptr) == (pb != nullptr), what);
        if (ex.singleAlloc && pa && pb &&
            (off == 0x08 || off == 0x10 || off == 0x18 ||
             off == 0x50))
            c.expectEq<i64>(pa - a, pb - b, what);
    }
    auto cmpArr = [&](size_t off, int count, size_t stride,
                      size_t cmpBytes) {
        const u8* pa = get<const u8*>(a, off);
        const u8* pb = get<const u8*>(b, off);
        if (!pa || !pb) return;
        for (int i = 0; i < count; ++i)
            c.expectMem(pa + (size_t)i * stride,
                        pb + (size_t)i * stride, cmpBytes, what);
    };
    const i16 ns = get<i16>(a, 0x00);
    const i16 nb = get<i16>(a, 0x02);
    const i16 nt = get<i16>(a, 0x04);
    const i8 nl = get<i8>(a, 0x06);
    const i32 nst = get<i32>(a, 0x38);
    if (ns > 0) cmpArr(0x08, ns, 0x14, 0x13); // sphere, tail pad
    if (nb > 0) cmpArr(0x10, nb, 0x1C, 0x1B); // box, tail pad
    if (nl > 0) cmpArr(0x18, nl, 0x20, 0x20); // line
    if (nt > 0) cmpArr(0x28, nt, 0x10, 0x0E); // triangle
    if (nst > 0) cmpArr(0x48, nst, 0x10, 0x0E); // shadow tri
    if (ex.vertCount > 0) cmpArr(0x20, ex.vertCount, 0x0C, 0x0C);
    if (ex.shadVertCount > 0)
        cmpArr(0x40, ex.shadVertCount, 0x0C, 0x0C);
    if (ex.payloadSize)
        c.expectMem(a + 0x58, b + 0x58, ex.payloadSize, what);
}

// CColModel header (0x38) with m_pColData normalised, then
// the data oracle. Returns the data pointers via da/db.
void expectColModel(dt::Ctx& c, const u8* ma, const u8* mb,
                    const DataExpect& ex, const char* what) {
    c.check((ma != nullptr) == (mb != nullptr), what);
    if (!ma || !mb) return;
    alignas(16) u8 ha[0x38], hb[0x38];
    std::memcpy(ha, ma, 0x38);
    std::memcpy(hb, mb, 0x38);
    put<void*>(ha, 0x30, nullptr);
    put<void*>(hb, 0x30, nullptr);
    c.expectMem(ha, hb, 0x38, what);
    expectColData(c, get<const u8*>(ma, 0x30),
                  get<const u8*>(mb, 0x30), ex, what);
}

// Model-info dummy compare: header bytes with m_pColModel
// normalised to pool slot index (-1 null, -2 foreign).
void expectModelInfo(dt::Ctx& c, int dummyIdx, const char* what) {
    alignas(16) u8 ha[0x48], hb[0x48];
    std::memcpy(ha, g_side[0].modelInfo[dummyIdx], 0x48);
    std::memcpy(hb, g_side[1].modelInfo[dummyIdx], 0x48);
    for (int side = 0; side < 2; ++side) {
        u8* h = side ? hb : ha;
        const u8* cm = get<const u8*>(h, 0x30);
        i64 slot = -1;
        if (cm) {
            const u8* base = g_side[side].colModels;
            slot = (cm >= base && cm < base + sizeof g_side[side].colModels)
                       ? (cm - base) / 0x38
                       : -2;
        }
        put<i64>(h, 0x30, slot);
    }
    c.expectMem(ha, hb, 0x48, what);
}
const u8* dummyColModel(int side, int dummyIdx) {
    return get<const u8*>(g_side[side].modelInfo[dummyIdx], 0x30);
}
void expectDefsAndPool(dt::Ctx& c, const char* what) {
    c.expectMem(g_side[0].defs, g_side[1].defs,
                sizeof g_side[0].defs, what);
    c.expectMem(g_side[0].defFlags, g_side[1].defFlags, 255, what);
    c.expectMem(g_side[0].colModelFlags, g_side[1].colModelFlags,
                64, what);
}

// ------------------------------------------------------- COL builder
struct SphereSpec { float radius; Vec centre; u8 surf, piece, light; };
struct BoxSpec { Vec mn, mx; u8 surf, piece, light; };
struct TriSpec { i32 a, b, cc; u8 surf, light; };

void putBoundsV1(u8* d) { // radius, centre, min, max
    put<float>(d, 0x00, 5.5f);
    put<Vec>(d, 0x04, {1.f, 2.f, 3.f});
    put<Vec>(d, 0x10, {-4.f, -5.f, -6.f});
    put<Vec>(d, 0x1C, {4.f, 5.f, 6.f});
}
void putBoundsVer(u8* d) { // CBoundingBox memory order
    put<Vec>(d, 0x00, {-4.f, -5.f, -6.f});
    put<Vec>(d, 0x0C, {4.f, 5.f, 6.f});
    put<Vec>(d, 0x18, {1.f, 2.f, 3.f});
    put<float>(d, 0x24, 5.5f);
}

// COLL v1 data (tanpa header entry). Raw count fields may
// differ from item counts (truncation/negative variants);
// the byte walk mirrors the parser's pointer arithmetic,
// including the line-skip and +4 gaps (TERAMATI source).
struct V1Spec {
    u32 sphereCountRaw;
    std::vector<SphereSpec> spheres;
    u32 lineCountRaw; // int8 di parser
    u32 boxCountRaw;
    std::vector<BoxSpec> boxes;
    std::vector<Vec> verts;
    u32 triCountRaw;
    std::vector<TriSpec> tris;
};
std::vector<u8> buildV1(const V1Spec& s) {
    std::vector<u8> buf(0x400, 0xA5);
    u8* d = buf.data();
    putBoundsV1(d);
    size_t p = 0x28;
    put<u32>(d, p, s.sphereCountRaw);
    p += 4;
    for (const SphereSpec& sp : s.spheres) {
        put<float>(d, p, sp.radius);
        put<Vec>(d, p + 4, sp.centre);
        d[p + 0x10] = sp.surf;
        d[p + 0x11] = sp.piece;
        d[p + 0x12] = 0xEE; // dilewati parser
        d[p + 0x13] = sp.light;
        p += 0x14;
    }
    const size_t lineCountPos = p;
    put<u32>(d, p, s.lineCountRaw);
    const i32 numLines = (i8)(i32)s.lineCountRaw;
    if (numLines >= 1)
        p = lineCountPos + (size_t)(numLines > 1 ? numLines : 0) *
                               0x18 +
            0x1C;
    else
        p += 4;
    put<u32>(d, p, s.boxCountRaw);
    p += 4;
    for (const BoxSpec& bx : s.boxes) {
        put<Vec>(d, p, bx.mn);
        put<Vec>(d, p + 0x0C, bx.mx);
        d[p + 0x18] = bx.surf;
        d[p + 0x19] = bx.piece;
        d[p + 0x1A] = 0xEE;
        d[p + 0x1B] = bx.light;
        p += 0x1C;
    }
    if (!s.boxes.empty()) p += 4; // gap sesudah box array
    put<u32>(d, p, (u32)s.verts.size());
    p += 4;
    for (const Vec& v : s.verts) {
        put<Vec>(d, p, v);
        p += 0x0C;
    }
    if (!s.verts.empty()) p += 4; // gap sesudah vertex array
    put<u32>(d, p, s.triCountRaw);
    p += 4;
    for (const TriSpec& t : s.tris) {
        put<i32>(d, p, t.a);
        put<i32>(d, p + 4, t.b);
        put<i32>(d, p + 8, t.cc);
        d[p + 0x0C] = t.surf;
        d[p + 0x0D] = 0xEE;
        d[p + 0x0E] = 0xDD;
        d[p + 0x0F] = t.light;
        p += 0x10;
    }
    buf.resize(p);
    return buf;
}

// COL2/3/4 data (tanpa header entry): header + payload.
// Offsets file = (0x58 - baseAdjust) + payloadPos, atau 0
// bila zeroOff dipilih. Counts boleh beda dari item payload
// (varian count-0/negatif); caller menjaga kombinasi yang
// tidak crash (lihat header file).
struct VerSpec {
    i16 spheres = 0, boxes = 0, tris = 0;
    i8 lines = 0;
    u8 flags = 0;
    std::vector<SphereSpec> sphereItems;
    std::vector<BoxSpec> boxItems;
    int lineItems = 0;
    std::vector<i16> verts;     // compressed, 3 per vertex
    std::vector<TriSpec> triItems;
    i32 shadTris = 0;
    std::vector<i16> shadVerts; // compressed
    std::vector<TriSpec> shadTriItems;
    bool zeroSphereOff = false, zeroBoxOff = false,
         zeroLineOff = false, zeroVertOff = false,
         zeroTriOff = false, zeroShadVertOff = false,
         zeroShadTriOff = false;
    bool headerOnly = false; // size == headerSize, early return
};
int verHeaderSize(int version) {
    return version == 2 ? 0x4C : version == 3 ? 0x58 : 0x88;
}
std::vector<u8> buildVer(int version, const VerSpec& s) {
    const int headerSize = verHeaderSize(version);
    const bool wide = version == 4;
    const bool shadow = version >= 3;
    const i32 baseOff = version == 2 ? 0x68
                        : version == 3 ? 0x74
                                       : 0xA4;
    std::vector<u8> payload;
    auto append = [&](const void* src, size_t n) {
        const u8* p = static_cast<const u8*>(src);
        payload.insert(payload.end(), p, p + n);
    };
    auto pos = [&]() { return (i32)payload.size(); };
    i32 offSpheres = 0, offBoxes = 0, offLines = 0, offVerts = 0,
        offTris = 0, offShadVerts = 0, offShadTris = 0;
    if (!s.zeroSphereOff) offSpheres = baseOff + pos();
    for (const SphereSpec& sp : s.sphereItems) {
        u8 item[0x14];
        std::memset(item, 0xA5, sizeof item);
        put<Vec>(item, 0x00, sp.centre);
        put<float>(item, 0x0C, sp.radius);
        item[0x10] = sp.surf;
        item[0x11] = sp.piece;
        item[0x12] = sp.light;
        append(item, sizeof item);
    }
    if (!s.zeroBoxOff) offBoxes = baseOff + pos();
    for (const BoxSpec& bx : s.boxItems) {
        u8 item[0x1C];
        std::memset(item, 0xA5, sizeof item);
        put<Vec>(item, 0x00, bx.mn);
        put<Vec>(item, 0x0C, bx.mx);
        item[0x18] = bx.surf;
        item[0x19] = bx.piece;
        item[0x1A] = bx.light;
        append(item, sizeof item);
    }
    if (!s.zeroLineOff) offLines = baseOff + pos();
    for (int i = 0; i < s.lineItems; ++i) {
        u8 item[0x20];
        std::memset(item, 0xA5, sizeof item);
        put<Vec>(item, 0x00, {(float)i, 1.f, 2.f});
        put<Vec>(item, 0x10, {(float)i + 3.f, 4.f, 5.f});
        append(item, sizeof item);
    }
    if (!s.zeroVertOff) offVerts = baseOff + pos();
    if (!s.verts.empty()) append(s.verts.data(), s.verts.size() * 2);
    if (!s.zeroTriOff) offTris = baseOff + pos();
    for (const TriSpec& t : s.triItems) {
        u8 item[8];
        put<u16>(item, 0, (u16)t.a);
        put<u16>(item, 2, (u16)t.b);
        put<u16>(item, 4, (u16)t.cc);
        item[6] = t.surf;
        item[7] = t.light;
        append(item, sizeof item);
    }
    if (shadow) {
        if (!s.zeroShadVertOff) offShadVerts = baseOff + pos();
        if (!s.shadVerts.empty())
            append(s.shadVerts.data(), s.shadVerts.size() * 2);
        if (!s.zeroShadTriOff) offShadTris = baseOff + pos();
        for (const TriSpec& t : s.shadTriItems) {
            u8 item[8];
            put<u16>(item, 0, (u16)t.a);
            put<u16>(item, 2, (u16)t.b);
            put<u16>(item, 4, (u16)t.cc);
            item[6] = t.surf;
            item[7] = t.light;
            append(item, sizeof item);
        }
    }
    std::vector<u8> buf((size_t)headerSize, 0xA5);
    u8* d = buf.data();
    putBoundsVer(d);
    put<i16>(d, 0x28, s.spheres);
    put<i16>(d, 0x2A, s.boxes);
    put<i16>(d, 0x2C, s.tris);
    put<i8>(d, 0x2E, s.lines);
    d[0x2F] = 0xEE;
    d[0x30] = s.flags;
    auto putOff = [&](size_t at, i32 v) {
        if (wide) put<i64>(d, at, v);
        else put<i32>(d, at, v);
    };
    const size_t offBase = wide ? 0x38 : 0x34;
    const size_t offStep = wide ? 8 : 4;
    putOff(offBase + 0 * offStep, offSpheres);
    putOff(offBase + 1 * offStep, offBoxes);
    putOff(offBase + 2 * offStep, offLines);
    putOff(offBase + 3 * offStep, offVerts);
    putOff(offBase + 4 * offStep, offTris);
    if (shadow) {
        put<i32>(d, wide ? 0x68 : 0x4C, s.shadTris);
        putOff(wide ? 0x70 : 0x50, offShadVerts);
        putOff(wide ? 0x78 : 0x54, offShadTris);
    }
    if (!s.headerOnly)
        buf.insert(buf.end(), payload.begin(), payload.end());
    return buf;
}

// Entry .col utuh: magic + sizeField + name[24] (id di
// 0x1E menimpa name[22..23]) + data.
std::vector<u8> buildEntry(const char* magic, const char* name,
                           u16 id, const std::vector<u8>& data) {
    std::vector<u8> buf(0x20 + data.size(), 0);
    std::memcpy(buf.data(), magic, 4);
    put<u32>(buf.data(), 4, (u32)(0x18 + data.size()));
    std::memcpy(buf.data() + 8, name, std::strlen(name));
    put<u16>(buf.data(), 0x1E, id);
    std::memcpy(buf.data() + 0x20, data.data(), data.size());
    return buf;
}
void appendEntry(std::vector<u8>& file,
                 const std::vector<u8>& entry) {
    file.insert(file.end(), entry.begin(), entry.end());
}

// Model CColModel fabrikasi untuk case loader langsung:
// prefill sentinel, level/flag byte dipilih caller,
// m_pColData sentinel (harus ditimpa loader / dipertahankan
// pada early return).
void seedModel(u8* model, u8 level, u8 flagByte) {
    std::memset(model, 0xA5, 0x38);
    model[0x28] = level;
    model[0x29] = flagByte;
    put<void*>(model, 0x30,
               reinterpret_cast<void*>(uintptr_t(0x777000)));
}

SphereSpec sphereA() { return {1.25f, {0.5f, 0.f, 0.f}, 7, 3, 9}; }
SphereSpec sphereB() { return {2.5f, {-1.f, 2.f, -3.f}, 8, 4, 10}; }
BoxSpec boxA() { return {{-1.f, -1.f, -1.f}, {1.f, 1.f, 1.f}, 11, 4, 6}; }
BoxSpec boxB() { return {{-2.f, 0.f, 1.f}, {3.f, 4.f, 5.f}, 12, 5, 7}; }

} // namespace wave33

// Cases live outside the namespace so DT_TEST names stay
// plain; helpers are wave33::-qualified via using.
using namespace wave33;

DT_TEST(wave33, w33_col_v1,
        "_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc") {
    using Fn = void (*)(u8*, void*, const char*);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader18LoadCollisionModelEPhR9CColModelPKc",
         oFn, rFn);
    struct Variant {
        V1Spec spec;
        u8 level, flagByte;
        const char* name;
        const char* what;
    };
    std::vector<Variant> variants;
    {
        V1Spec s;
        s.sphereCountRaw = 2;
        s.spheres = {sphereA(), sphereB()};
        s.lineCountRaw = 2;
        s.boxCountRaw = 2;
        s.boxes = {boxA(), boxB()};
        s.verts = {{0.f, 0.f, 0.f}, {1.f, 0.5f, -0.25f}};
        s.triCountRaw = 2;
        s.tris = {{0, 1, 1, 42, 200}, {1, 0, 1, 43, 201}};
        variants.push_back({s, 0x77, 0xFE, "full", "v1 full"});
    }
    {
        V1Spec s{0, {}, 0, 0, {}, {}, 0, {}};
        variants.push_back({s, 0x01, 0xFF, nullptr, "v1 empty"});
    }
    {
        // Truncation int16 + count negatif: sphere 0x10001->1,
        // lines -1, boxes -1, tris 0x10000->0 eksplisit.
        V1Spec s;
        s.sphereCountRaw = 0x10001;
        s.spheres = {sphereA()};
        s.lineCountRaw = 0xFFFFFFFFu;
        s.boxCountRaw = 0xFFFFFFFFu;
        s.triCountRaw = 0x10000;
        variants.push_back({s, 0x02, 0x00, "trunc", "v1 trunc"});
    }
    {
        V1Spec s;
        s.sphereCountRaw = 0;
        s.lineCountRaw = 1;
        s.boxCountRaw = 0;
        s.verts = {{9.f, 8.f, 7.f}};
        s.triCountRaw = 1;
        s.tris = {{0, 0, 0, 1, 2}};
        variants.push_back({s, 0x03, 0x02, "line1", "v1 line1"});
    }
    {
        V1Spec s;
        s.sphereCountRaw = 1;
        s.spheres = {sphereB()};
        s.lineCountRaw = 3;
        s.boxCountRaw = 1;
        s.boxes = {boxA()};
        s.triCountRaw = 0;
        variants.push_back({s, 0x04, 0x04, "line3", "v1 line3"});
    }
    for (const Variant& v : variants) {
        std::vector<u8> data = buildV1(v.spec);
        alignas(16) u8 ma[0x38], mb[0x38];
        seedModel(ma, v.level, v.flagByte);
        seedModel(mb, v.level, v.flagByte);
        oFn(data.data(), ma, v.name);
        rFn(data.data(), mb, v.name);
        DataExpect ex;
        ex.vertCount = (int)v.spec.verts.size();
        expectColModel(c, ma, mb, ex, v.what);
    }
}

namespace wave33 {
// Shared Ver2/3/4 runner: same variant shapes, version
// selects header/offsets/shadow.
void runVer(dt::Ctx& c, int version,
            void (*oFn)(u8*, u32, void*, const char*),
            void (*rFn)(u8*, u32, void*, const char*)) {
    struct Variant {
        VerSpec spec;
        u8 level, flagByte;
        int vertCount, shadVertCount;
        const char* what;
    };
    std::vector<Variant> variants;
    {
        VerSpec s;
        s.spheres = 2; s.boxes = 1; s.tris = 2; s.lines = 2;
        s.flags = 0xFF; // sections bit3 + single bit1 + sampah
        s.sphereItems = {sphereA(), sphereB()};
        s.boxItems = {boxA()};
        s.lineItems = 2;
        s.verts = {0, 0, 0, 128, 0, 0, 0, 256, -128};
        s.triItems = {{0, 1, 2, 42, 200}, {2, 1, 0, 43, 201}};
        if (version >= 3) {
            s.shadTris = 2;
            s.shadVerts = {0, 0, 0, 64, 0, 0, 0, 64, 0};
            s.shadTriItems = {{0, 1, 2, 7, 8}, {2, 2, 1, 9, 10}};
        }
        variants.push_back({s, 0x77, 0xF8, 3, version >= 3 ? 3 : 0,
                            "ver full"});
    }
    {
        // Early return size==headerSize: bounds + useSingleAlloc
        // dari flag bit1 saja, m_pColData sentinel dipertahankan.
        VerSpec s;
        s.spheres = 9; s.boxes = 9; s.tris = 9; s.lines = 9;
        s.flags = 0x02;
        s.headerOnly = true;
        variants.push_back({s, 0x11, 0x00, 0, 0, "ver early single"});
        s.flags = 0x00;
        variants.push_back({s, 0x11, 0x06, 0, 0, "ver early nosingle"});
    }
    {
        // Semua offset 0: array null, modelSec = blok+adjust.
        VerSpec s;
        s.spheres = 2; s.boxes = 1; s.lines = 1;
        s.zeroSphereOff = s.zeroBoxOff = s.zeroLineOff = true;
        s.zeroVertOff = s.zeroTriOff = true;
        s.sphereItems = {sphereA()}; // payload junk tetap ada
        if (version >= 3) {
            s.zeroShadVertOff = s.zeroShadTriOff = true;
        }
        variants.push_back({s, 0x22, 0x00, 0, 0, "ver zero off"});
    }
    {
        // Count 0 tapi offset nonzero: ptr ter-rebase,
        // convertTriangles malloc(0), convertVertices 1 vert
        // (GetNoVectors tanpa triangle = 1).
        VerSpec s;
        s.verts = {256, -256, 128};
        s.triItems = {{0, 0, 0, 5, 6}};
        if (version >= 3) {
            s.shadVerts = {128, 128, 128};
            s.shadTriItems = {{0, 0, 0, 7, 8}};
        }
        variants.push_back({s, 0x33, 0x00, 1,
                            version >= 3 ? 1 : 0, "ver count0 off"});
    }
    {
        // Count negatif sphere/box, lines negatif, 1 triangle.
        VerSpec s;
        s.spheres = -2; s.boxes = -1; s.lines = -2; s.tris = 1;
        s.sphereItems = {sphereA()};
        s.boxItems = {boxA()};
        s.verts = {0, 0, 0, 128, 0, 0};
        s.triItems = {{0, 1, 1, 42, 200}};
        variants.push_back({s, 0x44, 0x00, 2, 0, "ver negative"});
    }
    if (version >= 3) {
        // Shadow tris ada, shadow verts offset 0:
        // hasShadowTris=0, array shadow tri tetap terkonversi,
        // m_nNoOfShadTriangleVerts=0.
        VerSpec s;
        s.tris = 1;
        s.verts = {0, 0, 0};
        s.triItems = {{0, 0, 0, 42, 200}};
        s.shadTris = 1;
        s.shadTriItems = {{0, 0, 0, 7, 8}};
        s.zeroShadVertOff = true;
        variants.push_back({s, 0x55, 0x00, 1, 0, "ver shadow noverts"});
    }
    for (const Variant& v : variants) {
        std::vector<u8> data = buildVer(version, v.spec);
        alignas(16) u8 ma[0x38], mb[0x38];
        seedModel(ma, v.level, v.flagByte);
        seedModel(mb, v.level, v.flagByte);
        oFn(data.data(), (u32)data.size(), ma, "ver");
        rFn(data.data(), (u32)data.size(), mb, nullptr);
        if (v.spec.headerOnly) {
            // Early return: m_pColData sentinel dipertahankan.
            c.check(get<void*>(ma, 0x30) ==
                        reinterpret_cast<void*>(uintptr_t(0x777000)),
                    v.what);
            c.check(get<void*>(mb, 0x30) ==
                        reinterpret_cast<void*>(uintptr_t(0x777000)),
                    v.what);
        }
        DataExpect ex;
        ex.singleAlloc = !v.spec.headerOnly;
        ex.flagMask = 0x07;
        ex.vertCount = v.vertCount;
        ex.shadVertCount = v.shadVertCount;
        if (!v.spec.headerOnly)
            ex.payloadSize = data.size() - (size_t)verHeaderSize(version);
        expectColModel(c, ma, mb, ex, v.what);
    }
}
} // namespace wave33

DT_TEST(wave33, w33_col_ver2,
        "_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc") {
    using Fn = void (*)(u8*, u32, void*, const char*);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader22LoadCollisionModelVer2EPhjR9CColModelPKc",
         oFn, rFn);
    runVer(c, 2, oFn, rFn);
}
DT_TEST(wave33, w33_col_ver3,
        "_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc") {
    using Fn = void (*)(u8*, u32, void*, const char*);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader22LoadCollisionModelVer3EPhjR9CColModelPKc",
         oFn, rFn);
    runVer(c, 3, oFn, rFn);
}
DT_TEST(wave33, w33_col_ver4,
        "_ZN11CFileLoader22LoadCollisionModelVer4EPhjR9CColModelPKc") {
    using Fn = void (*)(u8*, u32, void*, const char*);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader22LoadCollisionModelVer4EPhjR9CColModelPKc",
         oFn, rFn);
    runVer(c, 4, oFn, rFn);
}

DT_TEST(wave33, w33_col_file_buffer,
        "_ZN11CFileLoader17LoadCollisionFileEPhjh") {
    using Fn = bool (*)(u8*, u32, u8);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader17LoadCollisionFileEPhjh", oFn, rFn);
    HashFn hash = hashFn(c);
    if (!hash) return;
    Guard g;
    ModelPtrs ptrs;
    if (!ptrs.install(c)) return;

    auto col2Data = []() {
        VerSpec s;
        s.spheres = 1; s.boxes = 1; s.tris = 1; s.lines = 1;
        s.sphereItems = {sphereA()};
        s.boxItems = {boxA()};
        s.lineItems = 1;
        s.verts = {0, 0, 0, 128, 0, 0, 0, 256, 0};
        s.triItems = {{0, 1, 2, 42, 200}};
        return buildVer(2, s);
    };
    auto v1Data = []() {
        V1Spec s;
        s.sphereCountRaw = 1;
        s.spheres = {sphereB()};
        s.lineCountRaw = 0;
        s.boxCountRaw = 1;
        s.boxes = {boxB()};
        s.verts = {{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}};
        s.triCountRaw = 1;
        s.tris = {{0, 1, 1, 43, 201}};
        return buildV1(s);
    };

    // 1) Multi-entry: COL2 hash-match type-1 (col model dibuat
    // dari pool, plant flag), COLL hash-match type-2 (col
    // model lama dipakai ulang), magic tak dikenal berhenti
    // (entry valid sesudahnya tidak dimuat).
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, 90, 110);
            initModelInfo(s, 0, 0x80 | 0x200, nullptr,
                          hash("TESTCOL"), 1);
            // Col model lama di slot pool 5, sentinel.
            u8* cm = s.colModels + 5 * 0x38;
            seedModel(cm, 0x66, 0x00);
            s.colModelFlags[5] = 0x01;
            initModelInfo(s, 1, 0x80, cm, hash("V1COL"), 2);
            initModelInfo(s, 2, 0x80, nullptr, hash("NEVER"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.seed(100, 0);
        ptrs.seed(101, 1);
        ptrs.seed(102, 2);
        std::vector<u8> file;
        appendEntry(file, buildEntry("COL2", "TESTCOL", 100, col2Data()));
        appendEntry(file, buildEntry("COLL", "V1COL", 101, v1Data()));
        appendEntry(file, buildEntry("XXXX", "NEVER", 102, col2Data()));
        appendEntry(file, buildEntry("COL2", "NEVER", 102, col2Data()));
        bool a = oFn(file.data(), (u32)file.size(), 7);
        bool b = rFn(file.data(), (u32)file.size(), 7);
        c.check(a && b, "file buffer multi return");
        expectDefsAndPool(c, "file buffer multi defs/pool");
        for (int i = 0; i < 3; ++i)
            expectModelInfo(c, i, "file buffer multi modelinfo");
        DataExpect ex2;
        ex2.singleAlloc = true;
        ex2.flagMask = 0x07;
        ex2.vertCount = 3;
        ex2.payloadSize = col2Data().size() - 0x4C;
        expectColModel(c, dummyColModel(0, 0), dummyColModel(1, 0),
                       ex2, "file buffer COL2 model");
        DataExpect ex1;
        ex1.vertCount = 2;
        expectColModel(c, dummyColModel(0, 1), dummyColModel(1, 1),
                       ex1, "file buffer COLL model");
        c.check(dummyColModel(0, 2) == nullptr &&
                    dummyColModel(1, 2) == nullptr,
                "file buffer unknown magic stops");
        c.expectEq<i32>(dummyColModel(0, 0)[0x28], 7,
                        "file buffer level=area");
    }

    // 2) Hash mismatch di id -> GetModelInfo(name, first,last)
    // dari ColDef area; varian range-miss dan first>last.
    for (int variant = 0; variant < 3; ++variant) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(3, variant == 2 ? i16(110) : i16(90),
                     variant == 1 ? i16(99) : i16(110));
            initModelInfo(s, 0, 0x80, nullptr, hash("OTHER"), 2);
            initModelInfo(s, 1, 0x80, nullptr, hash("TARGET"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.clear();
        ptrs.seed(100, 0);
        ptrs.seed(105, 1);
        std::vector<u8> file =
            buildEntry("COL3", "TARGET", 100, []() {
                VerSpec s;
                s.spheres = 1;
                s.sphereItems = {sphereA()};
                return buildVer(3, s);
            }());
        bool a = oFn(file.data(), (u32)file.size(), 3);
        bool b = rFn(file.data(), (u32)file.size(), 3);
        c.check(a && b, "file buffer range return");
        expectDefsAndPool(c, "file buffer range defs/pool");
        expectModelInfo(c, 0, "file buffer range other");
        expectModelInfo(c, 1, "file buffer range target");
        if (variant == 0) {
            DataExpect ex;
            ex.singleAlloc = true;
            ex.flagMask = 0x07;
            ex.vertCount = 1; // tris 0, vert offset nonzero
            expectColModel(c, dummyColModel(0, 1),
                           dummyColModel(1, 1), ex,
                           "file buffer COL3 range model");
        } else {
            c.check(dummyColModel(0, 1) == nullptr &&
                        dummyColModel(1, 1) == nullptr,
                    "file buffer range miss skips");
        }
    }

    // 3) Flags tanpa 0x80: dilewati utuh. 4) COL4 dispatch.
    // 5) Id raksasa: modelInfo entry sebelumnya dipakai ulang
    // (quirk) bila hash nama cocok dengannya.
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, 90, 110);
            initModelInfo(s, 0, 0x200, nullptr, hash("NOFLAG"), 2);
            initModelInfo(s, 1, 0x80, nullptr, hash("COL4COL"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.clear();
        ptrs.seed(100, 0);
        ptrs.seed(101, 1);
        std::vector<u8> file;
        appendEntry(file, buildEntry("COL2", "NOFLAG", 100, col2Data()));
        appendEntry(file, buildEntry("COL4", "COL4COL", 101, []() {
            VerSpec s;
            s.boxes = 1;
            s.boxItems = {boxA()};
            s.shadTris = 1;
            s.shadVerts = {0, 0, 0};
            s.shadTriItems = {{0, 0, 0, 7, 8}};
            return buildVer(4, s);
        }()));
        // Id 0xFFFF: (id>>5)>624, modelInfo tetap COL4COL.
        appendEntry(file, buildEntry("COL2", "COL4COL", 0xFFFF,
                                     col2Data()));
        bool a = oFn(file.data(), (u32)file.size(), 7);
        bool b = rFn(file.data(), (u32)file.size(), 7);
        c.check(a && b, "file buffer flags/col4/id return");
        expectDefsAndPool(c, "file buffer flags/col4/id defs");
        expectModelInfo(c, 0, "file buffer noflag");
        expectModelInfo(c, 1, "file buffer col4");
        c.check(dummyColModel(0, 0) == nullptr &&
                    dummyColModel(1, 0) == nullptr,
                "file buffer no 0x80 skips");
        DataExpect ex;
        ex.singleAlloc = true;
        ex.flagMask = 0x07;
        ex.vertCount = 3;
        ex.payloadSize = col2Data().size() - 0x4C;
        // Entry ketiga menimpa model COL4COL dengan data COL2.
        expectColModel(c, dummyColModel(0, 1), dummyColModel(1, 1),
                       ex, "file buffer huge-id reuse model");
    }

    // 6) Buffer kosong/kecil/magic tak dikenal di awal.
    for (u32 sz : {0u, 8u, 64u}) {
        for (int side = 0; side < 2; ++side) {
            g_side[side].reset();
            g_side[side].useDef(7, 90, 110);
            initModelInfo(g_side[side], 0, 0x80, nullptr,
                          hash("TESTCOL"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.clear();
        ptrs.seed(100, 0);
        alignas(16) u8 buf[64];
        std::memset(buf, 0xA5, sizeof buf);
        bool a = oFn(buf, sz, 7);
        bool b = rFn(buf, sz, 7);
        c.check(a && b, "file buffer tiny return");
        expectModelInfo(c, 0, "file buffer tiny untouched");
        c.check(dummyColModel(0, 0) == nullptr &&
                    dummyColModel(1, 0) == nullptr,
                "file buffer tiny no load");
    }
}

DT_TEST(wave33, w33_col_file_firsttime,
        "_ZN11CFileLoader26LoadCollisionFileFirstTimeEPhjh") {
    using Fn = bool (*)(u8*, u32, u8);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader26LoadCollisionFileFirstTimeEPhjh", oFn, rFn);
    HashFn hash = hashFn(c);
    if (!hash) return;
    Guard g;
    ModelPtrs ptrs;
    if (!ptrs.install(c)) return;

    auto col2Data = []() {
        VerSpec s;
        s.spheres = 1; s.tris = 1;
        s.sphereItems = {sphereA()};
        s.verts = {0, 0, 0, 128, 0, 0, 0, 256, 0};
        s.triItems = {{0, 1, 2, 42, 200}};
        return buildVer(2, s);
    };
    auto seedAccel = [&](i32 state) {
        for (int side = 0; side < 2; ++side) {
            g.set(c, side, "_ZN9CColAccel15mp_caccColItemsE",
                  g_side[side].colItems);
            g.setI32(c, side, "_ZN9CColAccel13m_iCacheStateE", state);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE", 0);
        }
    };
    auto expectAccel = [&](const char* what) {
        c.expectMem(g_side[0].colItems, g_side[1].colItems,
                    2 * 0x30, what);
        for (const char* m :
             {"_ZN9CColAccel14m_iNumColItemsE",
              "_ZN10CModelInfo23ms_lastPositionSearchedE"}) {
            i32* pa = gslot<i32>(c, 0, m);
            i32* pb = gslot<i32>(c, 1, m);
            if (pa && pb) c.expectEq<i32>(*pa, *pb, what);
        }
    };

    // 1) Hash-match COL2, cache SAVING: IncludeModelIndex
    // menggeser first/last ColDef, col model baru selalu,
    // addCacheCol mencatat item.
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, 200, 50);
            initModelInfo(s, 0, 0x80, nullptr, hash("TESTCOL"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.seed(100, 0);
        seedAccel(1); // STATE_SAVING
        if (!g.ok) return;
        std::vector<u8> file =
            buildEntry("COL2", "TESTCOL", 100, col2Data());
        bool a = oFn(file.data(), (u32)file.size(), 7);
        bool b = rFn(file.data(), (u32)file.size(), 7);
        c.check(a && b, "firsttime saving return");
        expectDefsAndPool(c, "firsttime saving defs/pool");
        expectModelInfo(c, 0, "firsttime saving modelinfo");
        expectAccel("firsttime saving accel");
        c.expectEq<i32>(g_side[0].defs[7].firstModel, 100,
                        "firsttime Include first");
        c.expectEq<i32>(g_side[0].defs[7].lastModel, 100,
                        "firsttime Include last");
        c.expectEq<i32>(get<i32>(g_side[0].colItems, 0x28), 100,
                        "firsttime addCacheCol id");
        DataExpect ex;
        ex.singleAlloc = true;
        ex.flagMask = 0x07;
        ex.vertCount = 3;
        ex.payloadSize = col2Data().size() - 0x4C;
        expectColModel(c, dummyColModel(0, 0), dummyColModel(1, 0),
                       ex, "firsttime COL2 model");
    }

    // 2) Hash mismatch -> GetModelInfo(name,&id) menemukan di
    // 105; Include/addCacheCol memakai id hasil. Cache NONE:
    // addCacheCol no-op.
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, 200, 50);
            initModelInfo(s, 0, 0x80, nullptr, hash("OTHER"), 2);
            initModelInfo(s, 1, 0x80, nullptr, hash("TARGET"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.clear();
        ptrs.seed(100, 0);
        ptrs.seed(105, 1);
        seedAccel(0); // STATE_NONE
        if (!g.ok) return;
        std::vector<u8> file =
            buildEntry("COLL", "TARGET", 100, []() {
                V1Spec s;
                s.sphereCountRaw = 1;
                s.spheres = {sphereA()};
                s.lineCountRaw = 0;
                s.boxCountRaw = 0;
                s.triCountRaw = 0;
                return buildV1(s);
            }());
        bool a = oFn(file.data(), (u32)file.size(), 7);
        bool b = rFn(file.data(), (u32)file.size(), 7);
        c.check(a && b, "firsttime lookup return");
        expectDefsAndPool(c, "firsttime lookup defs/pool");
        expectModelInfo(c, 0, "firsttime lookup other");
        expectModelInfo(c, 1, "firsttime lookup target");
        expectAccel("firsttime lookup accel");
        c.expectEq<i32>(g_side[0].defs[7].firstModel, 105,
                        "firsttime Include found id");
        DataExpect ex;
        expectColModel(c, dummyColModel(0, 1), dummyColModel(1, 1),
                       ex, "firsttime COLL model");
    }

    // 3) Tidak ditemukan -> advance ke entry berikut; flags
    // tanpa 0x80 tetap Include tapi tidak load; COL4 tidak
    // dikenal -> berhenti (entry sesudahnya tidak dimuat).
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, 200, 50);
            initModelInfo(s, 0, 0x00, nullptr, hash("NOFLAG"), 2);
            initModelInfo(s, 1, 0x80, nullptr, hash("AFTER"), 2);
        }
        if (!installPools(c, g)) return;
        ptrs.clear();
        ptrs.seed(100, 0);
        ptrs.seed(101, 1);
        seedAccel(1);
        if (!g.ok) return;
        std::vector<u8> file;
        appendEntry(file, buildEntry("COL2", "MISSING", 100, col2Data()));
        appendEntry(file, buildEntry("COL3", "NOFLAG", 100, []() {
            VerSpec s;
            s.spheres = 1;
            s.sphereItems = {sphereA()};
            return buildVer(3, s);
        }()));
        appendEntry(file, buildEntry("COL4", "AFTER", 101, col2Data()));
        appendEntry(file, buildEntry("COL2", "AFTER", 101, col2Data()));
        bool a = oFn(file.data(), (u32)file.size(), 7);
        bool b = rFn(file.data(), (u32)file.size(), 7);
        c.check(a && b, "firsttime miss/flags/col4 return");
        expectDefsAndPool(c, "firsttime miss/flags/col4 defs");
        expectModelInfo(c, 0, "firsttime noflag");
        expectModelInfo(c, 1, "firsttime after col4");
        expectAccel("firsttime miss/flags/col4 accel");
        c.check(dummyColModel(0, 0) == nullptr &&
                    dummyColModel(1, 0) == nullptr,
                "firsttime no 0x80 no load");
        c.check(dummyColModel(0, 1) == nullptr &&
                    dummyColModel(1, 1) == nullptr,
                "firsttime COL4 stops");
        // Include hanya dari entry NOFLAG (id 100).
        c.expectEq<i32>(g_side[0].defs[7].firstModel, 100,
                        "firsttime Include noflag only");
    }
}

// --------------------------------------------------- fixture file
namespace wave33 {

constexpr const char* kFixDir =
    "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/"
    "dt_w33_fix";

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
std::vector<u8> readFix(const char* name) {
    char path[512];
    std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::vector<u8> out;
    u8 chunk[4096];
    size_t n;
    while ((n = std::fread(chunk, 1, sizeof chunk, f)) > 0)
        out.insert(out.end(), chunk, chunk + n);
    std::fclose(f);
    return out;
}
void removeFix(const char* name) {
    char path[512];
    std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
    std::remove(path);
}

// Seed layer OS + CFileMgr kedua sisi selama case file;
// dipulihkan di destruktor. Nama polos terbaca/tertulis di
// kFixDir (lihat header file).
struct Fixture {
    Guard g;
    char* basePath[2] = {nullptr, nullptr}; // strdup milik kita
    bool ok = false;
    bool init(dt::Ctx& c) {
        mkdirs();
        for (int side = 0; side < 2; ++side) {
            char root[512];
            std::snprintf(root, sizeof root, "%s/", kFixDir);
            g.seedBytes(c, side, "StorageRootBuffer", root,
                        std::strlen(root) + 1);
            char** base = gslot<char*>(c, side, "BasePath");
            if (!base) { c.check(false, "BasePath"); return false; }
            if (g.nPtr < 256)
                g.savedPtr[g.nPtr++] = {(void**)base, *base};
            basePath[side] = strdup("");
            *base = basePath[side];
            char dir[128] = {};
            g.seedBytes(c, side, "_ZN8CFileMgr10ms_dirNameE", dir,
                        sizeof dir);
            g.setI32(c, side, "_ZN8CFileMgr12fileDataAreaE", 0);
        }
        if (!g.ok) return false;
        // Pemanasan ReadApkAsZip kedua sisi (setup, bukan
        // klaim): sesudah ini cabang AAssetManager dilewati.
        using NvOpenFn = void* (*)(const char*, const char*, bool,
                                   bool);
        NvOpenFn oNv, rNv;
        if (!c.pair("_Z7NvFOpenPKcS0_bb", oNv, rNv)) return false;
        c.check(oNv(nullptr, "/data/app/dt_no_such_w33", false,
                    true) == nullptr,
                "w33 fixture warm orig");
        c.check(rNv(nullptr, "/data/app/dt_no_such_w33", false,
                    true) == nullptr,
                "w33 fixture warm rev");
        ok = true;
        return true;
    }
    // Probe isi sentinel terbaca + jalur tulis membuka file,
    // per sisi. Helper saja (OpenFile/ReadLine/CloseFile
    // original + OpenFileForWriting sisi itu); tanpa klaim.
    bool probe(dt::Ctx& c) {
        if (!ok) return false;
        const char* sentinel = "W33PROBE\nsecond\n";
        if (!writeFix("w33_probe.txt", sentinel,
                      std::strlen(sentinel))) {
            c.check(false, "w33 fixture write probe");
            return false;
        }
        using OpenFn = unsigned long long (*)(const char*,
                                              const char*);
        using ReadLineFn = bool (*)(unsigned long long, char*, i32);
        using CloseFn = i32 (*)(unsigned long long);
        using OpenWriteFn = unsigned long long (*)(const char*);
        ReadLineFn readLine =
            c.orig<ReadLineFn>("_ZN8CFileMgr8ReadLineEyPci");
        CloseFn close = c.orig<CloseFn>("_ZN8CFileMgr9CloseFileEy");
        if (!readLine || !close) {
            c.check(false, "w33 fixture helper resolve");
            return false;
        }
        for (int side = 0; side < 2; ++side) {
            OpenFn open = side
                ? c.rev<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_")
                : c.orig<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_");
            OpenWriteFn openW = side
                ? c.rev<OpenWriteFn>(
                      "_ZN8CFileMgr18OpenFileForWritingEPKc")
                : c.orig<OpenWriteFn>(
                      "_ZN8CFileMgr18OpenFileForWritingEPKc");
            if (!open || !openW) {
                c.check(false, "w33 fixture open resolve");
                return false;
            }
            unsigned long long h = open("w33_probe.txt", "r");
            char buf[256] = {};
            bool rd = h && readLine(h, buf, (i32)sizeof buf);
            if (h) close(h);
            c.check(rd && std::strstr(buf, "W33PROBE") != nullptr,
                    side ? "w33 fixture probe read rev"
                         : "w33 fixture probe read orig");
            if (!rd) return false;
            char name[64];
            std::snprintf(name, sizeof name, "w33_probe_w%d.bin",
                          side);
            removeFix(name);
            unsigned long long hw = openW(name);
            c.check(hw != 0, side ? "w33 fixture probe write rev"
                                  : "w33 fixture probe write orig");
            if (!hw) return false;
            close(hw);
            std::FILE* f = nullptr;
            char path[512];
            std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
            f = std::fopen(path, "rb");
            c.check(f != nullptr, "w33 fixture probe file exists");
            if (f) std::fclose(f);
            if (!f) return false;
        }
        return true;
    }
    ~Fixture() {
        // Guard memulihkan slot BasePath; strdup kita bebas
        // sesudahnya (urutan: anggota g hancur sesudah body).
        for (int side = 0; side < 2; ++side)
            std::free(basePath[side]);
    }
};

} // namespace wave33

DT_TEST(wave33, w33_fixture_probe) {
    Fixture fx;
    if (!fx.init(c)) return;
    fx.probe(c);
}

DT_TEST(wave33, w33_col_file_name,
        "_ZN11CFileLoader17LoadCollisionFileEPKch") {
    using Fn = void (*)(const char*, u8);
    Fn oFn, rFn;
    PAIR("_ZN11CFileLoader17LoadCollisionFileEPKch", oFn, rFn);
    HashFn hash = hashFn(c);
    if (!hash) return;
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    Guard g;
    ModelPtrs ptrs;
    if (!ptrs.install(c)) return;

    auto col2Data = []() {
        VerSpec s;
        s.spheres = 1; s.tris = 1;
        s.sphereItems = {sphereA()};
        s.verts = {0, 0, 0, 128, 0, 0, 0, 256, 0};
        s.triItems = {{0, 1, 2, 42, 200}};
        return buildVer(2, s);
    };
    auto col3Data = []() {
        VerSpec s;
        s.boxes = 1;
        s.boxItems = {boxA()};
        s.shadTris = 1;
        s.shadVerts = {0, 0, 0};
        s.shadTriItems = {{0, 0, 0, 7, 8}};
        return buildVer(3, s);
    };
    auto v1Data = []() {
        V1Spec s;
        s.sphereCountRaw = 1;
        s.spheres = {sphereB()};
        s.lineCountRaw = 0;
        s.boxCountRaw = 0;
        s.triCountRaw = 0;
        return buildV1(s);
    };
    // Model selalu punya col model lama (cabang null crash,
    // lihat header). Slot pool 1..4.
    auto seedScene = [&]() {
        ptrs.clear();
        const char* names[4] = {"NAMECOL2", "NAMECOLL", "NAMECOL3",
                                "NAMEQUIRK"};
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(5, 90, 110);
            for (int i = 0; i < 4; ++i) {
                u8* cm = s.colModels + (i + 1) * 0x38;
                seedModel(cm, 0x66, 0x00);
                s.colModelFlags[i + 1] = 0x01;
                initModelInfo(s, i, i == 3 ? 0x00 : 0x80, cm,
                              hash(names[i]), 2);
            }
        }
        for (int i = 0; i < 4; ++i) ptrs.seed(100 + i, i);
    };

    // Entry berurutan COL2/COLL/COL3, model tak ditemukan,
    // flags tanpa 0x80, magic tak dikenal + COL4 memakai
    // version entry sebelumnya (quirk), ekor header parsial.
    {
        seedScene();
        if (!installPools(c, g)) return;
        std::vector<u8> file;
        appendEntry(file, buildEntry("COL2", "NAMECOL2", 100, col2Data()));
        appendEntry(file, buildEntry("COLL", "NAMECOLL", 101, v1Data()));
        appendEntry(file, buildEntry("COL3", "NAMECOL3", 102, col3Data()));
        appendEntry(file, buildEntry("COL2", "MISSING", 103, col2Data()));
        appendEntry(file, buildEntry("COL2", "NAMEQUIRK", 103, col2Data()));
        // Magic XXXX: version tetap 2 (COL3) -> data COL3
        // dimuat ke NAMECOL3 lagi.
        appendEntry(file, buildEntry("XXXX", "NAMECOL3", 102, col3Data()));
        // Magic COL4: version tetap 2 -> data format COL3
        // dimuat sebagai Ver3 ke NAMECOL2.
        appendEntry(file, buildEntry("COL4", "NAMECOL2", 100, col3Data()));
        file.insert(file.end(), {0x43, 0x4F, 0x4C, 0x32}); // parsial
        if (!writeFix("w33_colname_orig.col", file) ||
            !writeFix("w33_colname_rev.col", file)) {
            c.check(false, "w33 colname fixture write");
            return;
        }
        oFn("w33_colname_orig.col", 5);
        rFn("w33_colname_rev.col", 5);
        expectDefsAndPool(c, "col name defs/pool");
        for (int i = 0; i < 4; ++i)
            expectModelInfo(c, i, "col name modelinfo");
        DataExpect ex3;
        ex3.singleAlloc = true;
        ex3.flagMask = 0x07;
        ex3.vertCount = 1;
        ex3.shadVertCount = 1;
        ex3.payloadSize = col3Data().size() - 0x58;
        // NAMECOL2 terakhir ditimpa entry COL4-as-COL3.
        expectColModel(c, dummyColModel(0, 0), dummyColModel(1, 0),
                       ex3, "col name COL4 quirk model");
        DataExpect ex1;
        expectColModel(c, dummyColModel(0, 1), dummyColModel(1, 1),
                       ex1, "col name COLL model");
        expectColModel(c, dummyColModel(0, 2), dummyColModel(1, 2),
                       ex3, "col name COL3/XXXX model");
        c.expectEq<i32>(dummyColModel(0, 0)[0x28], 5,
                        "col name level=area");
        // NAMEQUIRK flags tanpa 0x80: col model sentinel utuh.
        c.expectEq<i32>(dummyColModel(0, 3)[0x28], 0x66,
                        "col name noflag untouched");
    }

    // File kosong: header read EOF langsung, tidak ada load.
    {
        seedScene();
        if (!installPools(c, g)) return;
        if (!writeFix("w33_colname_orig.col", std::vector<u8>{}) ||
            !writeFix("w33_colname_rev.col", std::vector<u8>{})) {
            c.check(false, "w33 colname empty write");
            return;
        }
        oFn("w33_colname_orig.col", 5);
        rFn("w33_colname_rev.col", 5);
        for (int i = 0; i < 4; ++i)
            expectModelInfo(c, i, "col name empty modelinfo");
        c.expectEq<i32>(dummyColModel(0, 0)[0x28], 0x66,
                        "col name empty untouched");
    }
}

// CINFO.BIN sintetis untuk startCache/endCache.
namespace wave33 {
std::vector<u8> buildCinfo(i32 numCol, i32 numSections,
                           i32 numBounds, i32 numIpl) {
    std::vector<u8> out;
    auto append = [&](const void* src, size_t n) {
        const u8* p = static_cast<const u8*>(src);
        out.insert(out.end(), p, p + n);
    };
    auto appendI32 = [&](i32 v) { append(&v, 4); };
    appendI32(numCol);
    for (i32 i = 0; i < numCol; ++i) {
        u8 item[0x30];
        std::memset(item, 0xA5, sizeof item);
        put<Vec>(item, 0x00, {-1.f - i, -2.f, -3.f});
        put<Vec>(item, 0x0C, {1.f + i, 2.f, 3.f});
        put<Vec>(item, 0x18, {0.f, 0.f, 0.f});
        put<float>(item, 0x24, 4.f + i);
        put<i32>(item, 0x28, 100 + i);
        item[0x2C] = 7;
        item[0x2D] = (u8)(i % 2);
        append(item, sizeof item);
    }
    appendI32(numSections);
    for (i32 i = 0; i < numSections; ++i) appendI32(10 + i);
    for (int i = 0; i < 256; ++i) { // IplDef[256] utuh
        u8 item[0x34];
        std::memset(item, 0x5A, sizeof item);
        put<Rect>(item, 0x00,
                  {-50.f - i, 50.f + i, 50.f + i, -50.f - i});
        std::memset(item + 0x10, 'A' + (i % 26), 18);
        put<i16>(item, 0x22, (i16)i);
        put<i16>(item, 0x24, (i16)(i + 10));
        append(item, sizeof item);
    }
    appendI32(numBounds);
    for (i32 i = 0; i < numBounds; ++i) {
        u8 item[0x18];
        std::memset(item, 0xA5, sizeof item);
        put<Rect>(item, 0x00,
                  {-60.f - i, 60.f + i, 60.f + i, -60.f - i});
        put<i16>(item, 0x10, (i16)(100 + i));
        put<i16>(item, 0x12, (i16)(200 + i));
        item[0x14] = (u8)(i % 2);
        item[0x15] = (u8)(i % 3 == 0);
        append(item, sizeof item);
    }
    appendI32(numIpl);
    for (i32 i = 0; i < numIpl; ++i) {
        u8 item[0x14];
        for (int k = 0; k < 5; ++k)
            put<i32>(item, (size_t)k * 4, i * 10 + k);
        append(item, sizeof item);
    }
    return out;
}
const char* kAccelPtrs[5] = {
    "_ZN9CColAccel15mp_caccColItemsE",
    "_ZN9CColAccel15mp_caccIPLItemsE",
    "_ZN9CColAccel14m_iSectionSizeE",
    "_ZN9CColAccel9m_iplDefsE",
    "_ZN9CColAccel11m_colBoundsE",
};
i32 accelI32(dt::Ctx& c, int side, const char* m) {
    i32* p = gslot<i32>(c, side, m);
    return p ? *p : -99999;
}
void seedAccelGlobals(dt::Ctx& c, Guard& g, char* cacheName[2],
                      i32 state) {
    for (int side = 0; side < 2; ++side) {
        g.set(c, side, "_ZN9CColAccel13mp_cCacheNameE",
              cacheName[side]);
        g.setI32(c, side, "_ZN9CColAccel17m_iCachingIPLSizeE", 37);
        g.setI32(c, side, "_ZN9CColAccel13m_iCacheStateE", state);
    }
}
} // namespace wave33

DT_TEST(wave33, w33_cache_start, "_ZN9CColAccel10startCacheEv") {
    using Fn = void (*)();
    Fn oFn, rFn;
    PAIR("_ZN9CColAccel10startCacheEv", oFn, rFn);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    Guard g;
    // bDontBuildPaths global bersama (tidak terdefinisi di
    // source/): satu slot untuk kedua sisi.
    u8* dontBuild = c.orig<u8*>("bDontBuildPaths");
    if (!dontBuild) { c.check(false, "bDontBuildPaths"); return; }
    const u8 savedDontBuild = *dontBuild;
    char nameOrig[] = "w33_cinfo_orig.bin";
    char nameRev[] = "w33_cinfo_rev.bin";
    char* cacheName[2] = {nameOrig, nameRev};

    auto seedScene = [&](i32 numCol, i32 numSections,
                         i32 numBounds) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            put<i32>(s.colModelPoolObj, 0x10, 13); // caching size
            for (const char* m : kAccelPtrs)
                g.set(c, side, m, nullptr);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE",
                     numCol);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumSectionsE",
                     numSections);
            g.setI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE",
                     numBounds);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumIPLItemsE", 99);
        }
        seedAccelGlobals(c, g, cacheName, 0);
        installPools(c, g);
    };
    auto expectCounters = [&](i32 state, i32 numCol, i32 numSections,
                              i32 numBounds, i32 numIpl,
                              const char* what) {
        for (int side = 0; side < 2; ++side) {
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel13m_iCacheStateE"),
                state, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumColItemsE"),
                numCol, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumSectionsE"),
                numSections, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE"),
                numBounds, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumIPLItemsE"),
                numIpl, what);
            c.expectEq<i32>(
                accelI32(c, side,
                         "_ZN9CColAccel17m_iCachingColSizeE"),
                13, what);
            for (const char* m : kAccelPtrs)
                c.check(*gslot<void*>(c, side, m) != nullptr, what);
        }
    };

    // A) LOADING: file ada + bDontBuildPaths.
    {
        std::vector<u8> cinfo = buildCinfo(2, 3, 2, 2);
        if (!writeFix(nameOrig, cinfo) || !writeFix(nameRev, cinfo)) {
            c.check(false, "w33 cinfo write");
            *dontBuild = savedDontBuild;
            return;
        }
        seedScene(9, 8, 7);
        if (!g.ok) { *dontBuild = savedDontBuild; return; }
        *dontBuild = 1;
        oFn();
        rFn();
        *dontBuild = savedDontBuild;
        // Counter sections/ipl/bounds reset 0 (kursor baca),
        // numColItems dari file.
        expectCounters(2, 2, 0, 0, 0, "startCache loading");
        const u8* colA = *gslot<u8*>(c, 0, kAccelPtrs[0]);
        const u8* colB = *gslot<u8*>(c, 1, kAccelPtrs[0]);
        const u8* iplA = *gslot<u8*>(c, 0, kAccelPtrs[1]);
        const u8* iplB = *gslot<u8*>(c, 1, kAccelPtrs[1]);
        const u8* secA = *gslot<u8*>(c, 0, kAccelPtrs[2]);
        const u8* secB = *gslot<u8*>(c, 1, kAccelPtrs[2]);
        const u8* defA = *gslot<u8*>(c, 0, kAccelPtrs[3]);
        const u8* defB = *gslot<u8*>(c, 1, kAccelPtrs[3]);
        const u8* bndA = *gslot<u8*>(c, 0, kAccelPtrs[4]);
        const u8* bndB = *gslot<u8*>(c, 1, kAccelPtrs[4]);
        if (colA && colB) c.expectMem(colA, colB, 2 * 0x30, "startCache colItems");
        if (iplA && iplB) c.expectMem(iplA, iplB, 2 * 0x14, "startCache iplItems");
        if (secA && secB) c.expectMem(secA, secB, 3 * 4, "startCache sections");
        if (defA && defB) c.expectMem(defA, defB, 256 * 0x34, "startCache iplDefs");
        if (bndA && bndB) c.expectMem(bndA, bndB, 2 * 0x18, "startCache colBounds");
        // Isi persis file (offset sesudah count pertama).
        if (colA)
            c.expectMem(colA, cinfo.data() + 4, 2 * 0x30,
                        "startCache colItems isi file");
    }

    // B) File ada tapi bDontBuildPaths=0 -> SAVING, file
    // ditutup tanpa diubah; counter col/sections/bounds
    // TIDAK di-reset, numIPLItems di-reset.
    {
        std::vector<u8> cinfo = buildCinfo(2, 3, 2, 2);
        writeFix(nameOrig, cinfo);
        writeFix(nameRev, cinfo);
        seedScene(9, 8, 7);
        if (!g.ok) { *dontBuild = savedDontBuild; return; }
        *dontBuild = 0;
        oFn();
        rFn();
        *dontBuild = savedDontBuild;
        expectCounters(1, 9, 8, 7, 0, "startCache saving exists");
        c.check(readFix(nameOrig) == cinfo &&
                    readFix(nameRev) == cinfo,
                "startCache saving file utuh");
        // Ctor CRect pada iplDefs[256] + colBounds[256].
        for (int side = 0; side < 2; ++side) {
            const u8* defs = *gslot<u8*>(c, side, kAccelPtrs[3]);
            const u8* bnds = *gslot<u8*>(c, side, kAccelPtrs[4]);
            if (!defs || !bnds) continue;
            for (int i = 0; i < 256; ++i) {
                Rect r = get<Rect>(defs, (size_t)i * 0x34);
                c.check(r.left == 1000000.f && r.top == -1000000.f &&
                            r.right == -1000000.f &&
                            r.bottom == 1000000.f,
                        "startCache iplDef CRect ctor");
                Rect q = get<Rect>(bnds, (size_t)i * 0x18);
                c.check(q.left == 1000000.f && q.top == -1000000.f &&
                            q.right == -1000000.f &&
                            q.bottom == 1000000.f,
                        "startCache colBound CRect ctor");
            }
        }
    }

    // C) File absen + bDontBuildPaths=1 -> SAVING.
    {
        removeFix(nameOrig);
        removeFix(nameRev);
        seedScene(4, 3, 2);
        if (!g.ok) { *dontBuild = savedDontBuild; return; }
        *dontBuild = 1;
        oFn();
        rFn();
        *dontBuild = savedDontBuild;
        expectCounters(1, 4, 3, 2, 0, "startCache saving absent");
    }

    // D) LOADING count nol semua (iplDefs tetap dibaca utuh).
    {
        std::vector<u8> cinfo = buildCinfo(0, 0, 0, 0);
        writeFix(nameOrig, cinfo);
        writeFix(nameRev, cinfo);
        seedScene(9, 8, 7);
        if (!g.ok) { *dontBuild = savedDontBuild; return; }
        *dontBuild = 1;
        oFn();
        rFn();
        *dontBuild = savedDontBuild;
        expectCounters(2, 0, 0, 0, 0, "startCache loading zero");
        const u8* defA = *gslot<u8*>(c, 0, kAccelPtrs[3]);
        const u8* defB = *gslot<u8*>(c, 1, kAccelPtrs[3]);
        if (defA && defB)
            c.expectMem(defA, defB, 256 * 0x34,
                        "startCache zero iplDefs");
    }
    *dontBuild = savedDontBuild;
}

DT_TEST(wave33, w33_cache_end, "_ZN9CColAccel8endCacheEv") {
    using Fn = void (*)();
    Fn oFn, rFn;
    PAIR("_ZN9CColAccel8endCacheEv", oFn, rFn);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    Guard g;
    char nameOrig[] = "w33_cinfo_orig.bin";
    char nameRev[] = "w33_cinfo_rev.bin";
    char* cacheName[2] = {nameOrig, nameRev};

    // Array fabrikasi new[] terisi pola buildCinfo yang sama
    // dengan yang akan ditulis; counter dipilih caller.
    auto seedArrays = [&](i32 numCol, i32 numSections, i32 numBounds,
                          i32 numIpl) {
        std::vector<u8> cinfo =
            buildCinfo(numCol, numSections, numBounds, numIpl);
        // Potong cinfo menjadi potongan array-nya.
        for (int side = 0; side < 2; ++side) {
            size_t q = 4;
            auto take = [&](size_t n) {
                u8* arr = new u8[n ? n : 1];
                if (n) std::memcpy(arr, cinfo.data() + q, n);
                q += n;
                return arr;
            };
            g.set(c, side, kAccelPtrs[0],
                  take((size_t)numCol * 0x30));
            q += 4;
            g.set(c, side, kAccelPtrs[2],
                  take((size_t)numSections * 4));
            g.set(c, side, kAccelPtrs[3], take(256 * 0x34));
            q += 4;
            g.set(c, side, kAccelPtrs[4],
                  take((size_t)numBounds * 0x18));
            q += 4;
            g.set(c, side, kAccelPtrs[1],
                  take((size_t)numIpl * 0x14));
            g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE",
                     numCol);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumSectionsE",
                     numSections);
            g.setI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE",
                     numBounds);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumIPLItemsE",
                     numIpl);
        }
        return cinfo;
    };
    auto expectEnd = [&](i32 numCol, i32 numSections, i32 numBounds,
                         i32 numIpl, const char* what) {
        for (int side = 0; side < 2; ++side) {
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel13m_iCacheStateE"),
                0, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumColItemsE"),
                numCol, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumSectionsE"),
                numSections, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE"),
                numBounds, what);
            c.expectEq<i32>(
                accelI32(c, side, "_ZN9CColAccel14m_iNumIPLItemsE"),
                numIpl, what);
            for (const char* m : kAccelPtrs)
                c.check(*gslot<void*>(c, side, m) == nullptr, what);
        }
    };

    // A) SAVING: byte file persis buildCinfo, menimpa junk
    // yang lebih panjang; counter tidak berubah.
    {
        std::vector<u8> expect = seedArrays(2, 3, 2, 2);
        seedAccelGlobals(c, g, cacheName, 1);
        if (!g.ok) return;
        std::vector<u8> junk(expect.size() + 100, 0xEE);
        writeFix(nameOrig, junk);
        writeFix(nameRev, junk);
        oFn();
        rFn();
        expectEnd(2, 3, 2, 2, "endCache saving");
        c.check(readFix(nameOrig) == expect, "endCache file orig");
        c.check(readFix(nameRev) == expect, "endCache file rev");
    }
    // B) SAVING count nol.
    {
        std::vector<u8> expect = seedArrays(0, 0, 0, 0);
        seedAccelGlobals(c, g, cacheName, 1);
        if (!g.ok) return;
        writeFix(nameOrig, std::vector<u8>(10, 0xEE));
        writeFix(nameRev, std::vector<u8>(10, 0xEE));
        oFn();
        rFn();
        expectEnd(0, 0, 0, 0, "endCache saving zero");
        c.check(readFix(nameOrig) == expect, "endCache zero orig");
        c.check(readFix(nameRev) == expect, "endCache zero rev");
    }
    // C) LOADING / NONE / state asing: tanpa tulis, file utuh,
    // delete[] + null + NONE.
    for (i32 state : {2, 0, 99}) {
        seedArrays(1, 1, 1, 1);
        seedAccelGlobals(c, g, cacheName, state);
        if (!g.ok) return;
        std::vector<u8> keep = {'K', 'E', 'E', 'P'};
        writeFix(nameOrig, keep);
        writeFix(nameRev, keep);
        oFn();
        rFn();
        expectEnd(1, 1, 1, 1, "endCache non-saving");
        c.check(readFix(nameOrig) == keep &&
                    readFix(nameRev) == keep,
                "endCache non-saving file utuh");
    }
}

DT_TEST(wave33, w33_filemgr_loadfile,
        "_ZN8CFileMgr8LoadFileEPKcPhiS1_") {
    using Fn = unsigned long long (*)(const char*, u8*, i32,
                                      const char*);
    Fn oFn, rFn;
    PAIR("_ZN8CFileMgr8LoadFileEPKcPhiS1_", oFn, rFn);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;

    std::vector<u8> content(100);
    for (size_t i = 0; i < content.size(); ++i)
        content[i] = (u8)(i * 7 + 3);
    if (!writeFix("w33_load_orig.bin", content) ||
        !writeFix("w33_load_rev.bin", content)) {
        c.check(false, "w33 loadfile fixture write");
        return;
    }
    // Ukuran minta > file (clamp + buf[size]=0), < file,
    // == file, 0. Argumen keempat tidak dibaca (divariasi).
    for (i32 ask : {150, 40, 100, 0, 1}) {
        alignas(16) u8 ba[256], bb[256];
        std::memset(ba, 0xA5, sizeof ba);
        std::memset(bb, 0xA5, sizeof bb);
        unsigned long long a =
            oFn("w33_load_orig.bin", ba, ask, "diabaikan");
        unsigned long long b =
            rFn("w33_load_rev.bin", bb, ask, nullptr);
        c.expectEq<unsigned long long>(a, b, "LoadFile return");
        c.expectMem(ba, bb, sizeof ba, "LoadFile buffer");
        const i32 expect = ask < 100 ? ask : 100;
        c.expectEq<unsigned long long>(
            a, (unsigned long long)expect, "LoadFile clamp");
        c.expectEq<i32>(ba[expect], 0, "LoadFile nul terminator");
    }
    // File kosong + file absen (-1, buffer tak disentuh).
    writeFix("w33_load_orig.bin", std::vector<u8>{});
    writeFix("w33_load_rev.bin", std::vector<u8>{});
    removeFix("w33_load_missing.bin");
    for (const char* name :
         {"w33_load_orig.bin", "w33_load_missing.bin"}) {
        alignas(16) u8 ba[64], bb[64];
        std::memset(ba, 0xA5, sizeof ba);
        std::memset(bb, 0xA5, sizeof bb);
        const char* nameB = std::strcmp(name, "w33_load_orig.bin") == 0
                                ? "w33_load_rev.bin"
                                : name;
        unsigned long long a = oFn(name, ba, 50, nullptr);
        unsigned long long b = rFn(nameB, bb, 50, nullptr);
        c.expectEq<unsigned long long>(a, b, "LoadFile empty/missing");
        c.expectMem(ba, bb, sizeof ba, "LoadFile empty/missing buf");
    }
    // Nama ber-':' : ms_dirName tidak ditempel (cabang
    // strchr). File literal ada di fixture dir; hasil absolut
    // bergantung resolusi OS, yang dibandingkan A/B-nya.
    writeFix("w33:colon.bin", content);
    {
        alignas(16) u8 ba[256], bb[256];
        std::memset(ba, 0xA5, sizeof ba);
        std::memset(bb, 0xA5, sizeof bb);
        unsigned long long a = oFn("w33:colon.bin", ba, 150, nullptr);
        unsigned long long b = rFn("w33:colon.bin", bb, 150, nullptr);
        c.expectEq<unsigned long long>(a, b, "LoadFile colon return");
        c.expectMem(ba, bb, sizeof ba, "LoadFile colon buffer");
    }
}

DT_TEST(wave33, w33_filemgr_write,
        "_ZN8CFileMgr18OpenFileForWritingEPKc",
        "_ZN8CFileMgr5WriteEyPci") {
    using OpenFn = unsigned long long (*)(const char*);
    using WriteFn = i32 (*)(unsigned long long, char*, i32);
    using CloseFn = i32 (*)(unsigned long long);
    OpenFn oOpen, rOpen;
    WriteFn oWrite, rWrite;
    PAIR("_ZN8CFileMgr18OpenFileForWritingEPKc", oOpen, rOpen);
    PAIR("_ZN8CFileMgr5WriteEyPci", oWrite, rWrite);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    CloseFn close = c.orig<CloseFn>("_ZN8CFileMgr9CloseFileEy");
    if (!close) { c.check(false, "CloseFile helper"); return; }

    // Tulis menimpa junk lebih panjang (truncate), potongan
    // termasuk ukuran 0, byte hasil dibandingkan persis.
    std::vector<u8> junk(500, 0xEE);
    writeFix("w33_write_orig.bin", junk);
    writeFix("w33_write_rev.bin", junk);
    unsigned long long ha = oOpen("w33_write_orig.bin");
    unsigned long long hb = rOpen("w33_write_rev.bin");
    c.check(ha != 0 && hb != 0, "OpenFileForWriting handle");
    if (!ha || !hb) return;
    char chunk1[] = "halo w33";
    char chunk2[] = "\x00\x01\x02\xff binary";
    c.expectEq<i32>(oWrite(ha, chunk1, 8), rWrite(hb, chunk1, 8),
                    "Write chunk1");
    c.expectEq<i32>(oWrite(ha, chunk1, 0), rWrite(hb, chunk1, 0),
                    "Write zero");
    c.expectEq<i32>(oWrite(ha, chunk2, 11), rWrite(hb, chunk2, 11),
                    "Write chunk2");
    close(ha);
    close(hb);
    std::vector<u8> expect;
    expect.insert(expect.end(), chunk1, chunk1 + 8);
    expect.insert(expect.end(), chunk2, chunk2 + 11);
    c.check(readFix("w33_write_orig.bin") == expect,
            "Write file orig");
    c.check(readFix("w33_write_rev.bin") == expect,
            "Write file rev");

    // Direktori tujuan tidak ada: handle 0 kedua sisi
    // (Write lewat handle 0 crash, tidak diuji).
    unsigned long long na = oOpen("w33_no_dir/x.bin");
    unsigned long long nb = rOpen("w33_no_dir/x.bin");
    c.check(na == 0 && nb == 0, "OpenFileForWriting missing dir");
    if (na) close(na);
    if (nb) close(nb);
}

DT_TEST(wave33, w33_filemgr_read,
        "_ZN8CFileMgr8Read_oldEyPci",
        "_ZN8CFileMgr9ReadBytesEyPci") {
    using OpenFn = unsigned long long (*)(const char*, const char*);
    using ReadFn = i32 (*)(unsigned long long, char*, i32);
    using CloseFn = i32 (*)(unsigned long long);
    ReadFn oOld, rOld, oBytes, rBytes;
    PAIR("_ZN8CFileMgr8Read_oldEyPci", oOld, rOld);
    PAIR("_ZN8CFileMgr9ReadBytesEyPci", oBytes, rBytes);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    OpenFn oOpen = c.orig<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_");
    OpenFn rOpen = c.rev<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_");
    CloseFn close = c.orig<CloseFn>("_ZN8CFileMgr9CloseFileEy");
    if (!oOpen || !rOpen || !close) {
        c.check(false, "w33 read helper resolve");
        return;
    }
    std::vector<u8> content(100);
    for (size_t i = 0; i < content.size(); ++i)
        content[i] = (u8)(i * 11 + 5);
    writeFix("w33_read_orig.bin", content);
    writeFix("w33_read_rev.bin", content);
    unsigned long long ha = oOpen("w33_read_orig.bin", "r");
    unsigned long long hb = rOpen("w33_read_rev.bin", "r");
    c.check(ha != 0 && hb != 0, "read open handle");
    if (!ha || !hb) return;

    auto step = [&](ReadFn fa, ReadFn fb, i32 ask, const char* what) {
        alignas(16) u8 ba[256], bb[256];
        std::memset(ba, 0xA5, sizeof ba);
        std::memset(bb, 0xA5, sizeof bb);
        i32 ra = fa(ha, (char*)ba, ask);
        i32 rb = fb(hb, (char*)bb, ask);
        c.expectEq<i32>(ra, rb, what);
        c.expectMem(ba, bb, sizeof ba, what);
        return ra;
    };
    // Urutan sekuensial kedua fungsi pada handle yang sama:
    // posisi maju bersama, baca lewat EOF mengembalikan 0
    // dengan buffer terisi sebagian, ukuran 0 tidak bergerak.
    c.expectEq<i32>(step(oOld, rOld, 30, "Read_old 30"), 30,
                    "Read_old 30 return");
    c.expectEq<i32>(step(oBytes, rBytes, 0, "ReadBytes 0"), 0,
                    "ReadBytes 0 return");
    c.expectEq<i32>(step(oBytes, rBytes, 50, "ReadBytes 50"), 50,
                    "ReadBytes 50 return");
    c.expectEq<i32>(step(oOld, rOld, 50, "Read_old past EOF"), 0,
                    "Read_old past EOF return");
    c.expectEq<i32>(step(oBytes, rBytes, 10, "ReadBytes at EOF"), 0,
                    "ReadBytes at EOF return");
    close(ha);
    close(hb);

    // File kosong: baca pertama langsung 0.
    writeFix("w33_read_orig.bin", std::vector<u8>{});
    writeFix("w33_read_rev.bin", std::vector<u8>{});
    ha = oOpen("w33_read_orig.bin", "r");
    hb = rOpen("w33_read_rev.bin", "r");
    c.check(ha != 0 && hb != 0, "read empty open");
    if (!ha || !hb) return;
    c.expectEq<i32>(step(oOld, rOld, 10, "Read_old empty"), 0,
                    "Read_old empty return");
    c.expectEq<i32>(step(oBytes, rBytes, 10, "ReadBytes empty"), 0,
                    "ReadBytes empty return");
    close(ha);
    close(hb);
}

DT_TEST(wave33, w33_filemgr_size_tell,
        "_ZN8CFileMgr12GetTotalSizeEy",
        "_ZN8CFileMgr4TellEy") {
    using OpenFn = unsigned long long (*)(const char*, const char*);
    using SizeFn = i32 (*)(unsigned long long);
    using SeekFn = bool (*)(unsigned long long, i32, i32);
    using CloseFn = i32 (*)(unsigned long long);
    SizeFn oSize, rSize, oTell, rTell;
    PAIR("_ZN8CFileMgr12GetTotalSizeEy", oSize, rSize);
    PAIR("_ZN8CFileMgr4TellEy", oTell, rTell);
    Fixture fx;
    if (!fx.init(c) || !fx.probe(c)) return;
    OpenFn oOpen = c.orig<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_");
    OpenFn rOpen = c.rev<OpenFn>("_ZN8CFileMgr8OpenFileEPKcS1_");
    SeekFn seek = c.orig<SeekFn>("_ZN8CFileMgr4SeekEyii");
    CloseFn close = c.orig<CloseFn>("_ZN8CFileMgr9CloseFileEy");
    if (!oOpen || !rOpen || !seek || !close) {
        c.check(false, "w33 size/tell helper resolve");
        return;
    }
    std::vector<u8> content(100, 0x5A);
    writeFix("w33_size_orig.bin", content);
    writeFix("w33_size_rev.bin", content);
    unsigned long long ha = oOpen("w33_size_orig.bin", "r");
    unsigned long long hb = rOpen("w33_size_rev.bin", "r");
    c.check(ha != 0 && hb != 0, "size/tell open");
    if (!ha || !hb) return;
    auto both = [&](const char* what) {
        c.expectEq<i32>(oSize(ha), rSize(hb), what);
        c.expectEq<i32>(oTell(ha), rTell(hb), what);
    };
    both("size/tell awal");
    c.expectEq<i32>(oSize(ha), 100, "GetTotalSize 100");
    c.expectEq<i32>(oTell(ha), 0, "Tell 0");
    // Seek helper (verified) menggerakkan posisi; Tell dan
    // GetTotalSize (posisi dipertahankan) dibandingkan.
    seek(ha, 30, 0);
    seek(hb, 30, 0);
    both("size/tell sesudah seek 30");
    c.expectEq<i32>(oTell(ha), 30, "Tell 30");
    seek(ha, -10, 1);
    seek(hb, -10, 1);
    both("size/tell seek relatif");
    seek(ha, 0, 2);
    seek(hb, 0, 2);
    both("size/tell di EOF");
    c.expectEq<i32>(oTell(ha), 100, "Tell EOF");
    seek(ha, 500, 0);
    seek(hb, 500, 0);
    both("size/tell lewat EOF");
    close(ha);
    close(hb);

    // File kosong.
    writeFix("w33_size_orig.bin", std::vector<u8>{});
    writeFix("w33_size_rev.bin", std::vector<u8>{});
    ha = oOpen("w33_size_orig.bin", "r");
    hb = rOpen("w33_size_rev.bin", "r");
    c.check(ha != 0 && hb != 0, "size/tell empty open");
    if (!ha || !hb) return;
    both("size/tell kosong");
    c.expectEq<i32>(oSize(ha), 0, "GetTotalSize kosong");
    close(ha);
    close(hb);
}
