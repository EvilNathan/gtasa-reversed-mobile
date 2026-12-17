// Differential A/B: PED + VEHICLE + AUDIO perluasan (ped3/vehicle2/audio2).
//
// Cakupan: helper stateless / ctor / getter-setter / predikat field
// CPed, CVehicle (+subclass), CAE* dan kelas pendukungnya yang
// terisolasi: badan fungsi (dibaca dari source/game/Peds|Vehicles|
// Audio) hanya menyentuh field objek sendiri, argumen, dan/atau
// dummy bersama di bawah. Setiap entri tabel dipanggil di kedua sisi
// dengan state objek yang di-seed identik (8 varian pola: nol, konst
// 1/54/-1, urutan kecil, bit float, pola byte, acak) x 6 tuple
// argumen (int/float/pointer dummy), lalu return + byte objek +
// arena dummy dibandingkan.
//
// Isolasi:
//  * Objek = buffer statis besar; jendela banding = ukuran kelas
//    (VALIDATE_SIZE header) + guard. Pointer field yang benar-benar
//    di-dereference badan terpilih di-fixup ke arena dummy bersama
//    (CPed m_pMat/m_pPlayerData/m_pPedStats, CVehicle
//    m_pMat/pHandling/pDriver/m_remapTxdName, modelIndex/pedState/
//    pedType/vehicleType di-seed per varian, CAESoundManager
//    m_PhysicallyPlayingSoundList); arena di-snapshot
//    sebelum sisi orig dan di-restore sebelum sisi rev, hasil akhir
//    arena kedua sisi dibandingkan (menangkap tulis lewat pointer
//    argumen/field, mis. ClearAimFlag, GetSirenState, out-pointer).
//  * Normalisasi banding objek: qword yang menunjuk ke buffer objek
//    sendiri diubah jadi offset (ctor CPedGroup menyimpan this,
//    GetRideAnimData mengembalikan alamat member); qword 8-aligned
//    yang berbeda di kedua sisi dan sama-sama mirip pointer
//    (>0x1'0000'0000) disamakan (vtable orig/rev beda library,
//    termasuk vptr subobjek). Konsekuensi: perbedaan pointer-ke-
//    global/alokasi pada slot seperti itu tidak tertangkap; fungsi
//    yang menulis pointer semacam itu sengaja tidak dipilih.
//  * Argumen universal AAPCS: argumen integer/pointer mengisi
//    x1..x7+stack, float s0..s7, CVector by-value = 3 float HFA;
//    fungsi static/free menggeser argumen integer pertama ke x0.
//    Spesifikasi argumen per entri ("I" int, "P" pointer dummy,
//    "F" float, "V" CVector) diturunkan dari signature ledger.
//    Return dibandingkan dengan mask lebar tipe (bool/u8/i16/i32/
//    i64), float via expectF32, pointer dinormalisasi offset,
//    const char* (GetPedStateString) via strcmp.
//  * Dtor yang hanya aman pada objek nol (member ScratchSound/
//    list/scanner) ditandai kZeroSeed; ctor decoder yang memanggil
//    Initialise stream hanya dipanggil dengan stream nullptr
//    (kNullPtr). D0 (deleting dtor) tidak diuji.
//
// Sengaja TIDAK diuji di sini (tetap reversed): fungsi yang membaca/
// menulis global statis terpisah per library (mis. s_bAllSpeech-
// Disabled, m_sAllTaxiLights, GenPlane_*, CAudioZones::Init),
// yang butuh pool/model/anim/audio-device/file/timer/rand/game
// state hidup, dan badan besar Process*/Update*/Control*.
// Triase r5: entri referensi/out-param (CMatrix&, CVector&,
// cVehicleParams&, callback material/object) crash karena
// siklus argumen P memuat nullptr -> flag kPtrArena (256)
// memaksa P=arena; ctor WaterCreatureManager/CAEVehicle-
// AudioEntity membandingkan CVector tak-diinisialisasi orig
// -> mask kMaskWaterCells/kMaskScratchPos; dtor MonsterTruck/
// Trailer tanpa kFixVeh (pointer arena m_pMat/pDriver masuk
// rantai dtor).
// Triase r4: case crash/fail residual dipecah per 1 entri
// (suffix _N_M) agar satu fungsi crash/gagal hanya memblokir
// dirinya; chunk lain tetap per 6 entri.
// Triase r3 (2026-12-17): case crash/fail dipecah per 6 entri
// (suffix _1.._N) agar satu fungsi crash/gagal hanya memblokir
// chunk-nya; semua dtor dipaksa kZeroSeed (dtor rev menghancurkan
// member ber-pointer sampah, orig banyak yang bare ret).
// Mangled name verbatim dari ledger/functions-arm64.csv; hanya
// simbol yang dipanggil di kedua sisi yang didaftarkan di DT_TEST.
#include "../framework.h"

namespace {

using i64 = int64_t;
using u8 = uint8_t;
using u32 = uint32_t;
using u64 = uint64_t;

// flag entri
constexpr uint8_t kStatic = 1;  // static/free: arg integer pertama di x0
constexpr uint8_t kSmall = 2;   // argumen int kecil (indeks array)
constexpr uint8_t kZeroSeed = 4;
constexpr uint8_t kFixPed = 8;
constexpr uint8_t kFixVeh = 16;
constexpr uint8_t kNullPtr = 32;
constexpr uint8_t kFixSoundMgr = 64; // m_PhysicallyPlayingSoundList -> arena
constexpr uint8_t kMaskScratchPos = 128; // TwinLoop ctor: ScratchSound posisi tak diinisialisasi orig (rev CVector menolkan)
constexpr uint16_t kPtrArena = 256; // argumen P selalu arena (referensi/out-param: siklus pointer memuat nullptr -> crash r5)
constexpr uint16_t kMaskWaterCells = 512; // WaterCreatureManager ctor: m_offsetPos tiap item tak diinisialisasi orig (rev CVector menolkan)

struct Entry {
    const char* mangled;
    char ret;        // V,1,2,4,8,F,P,S
    const char* spec; // I/P/F/V per argumen
    uint16_t flags;
    uint32_t win;     // jendela objek yang di-seed + dibandingkan
};

constexpr size_t kObjSize = 0x30000; // CAEStreamingChannel 0x24090
constexpr size_t kArenaSize = 0x3000;
alignas(16) unsigned char g_objA[kObjSize];
alignas(16) unsigned char g_objB[kObjSize];
alignas(16) unsigned char g_normA[kObjSize];
alignas(16) unsigned char g_normB[kObjSize];
alignas(16) unsigned char g_arena[kArenaSize];
alignas(16) unsigned char g_arenaSnap[kArenaSize];
alignas(16) unsigned char g_arenaAfter[kArenaSize];

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}

// Seed pola kata 32-bit; identik kedua sisi.
void seedWords(dt::Ctx& c, unsigned char* p, size_t n, int variant) {
    static const uint32_t kConst[] = {0u, 1u, 54u, 0xFFFFFFFFu};
    for (size_t i = 0; i + 4 <= n; i += 4) {
        uint32_t w;
        switch (variant) {
        case 0: case 1: case 2: case 3: w = kConst[variant]; break;
        case 4: w = static_cast<uint32_t>(static_cast<int>((i / 4 * 7) % 11) - 5); break;
        case 5: w = 0x3FC00000u + static_cast<uint32_t>((i / 4) % 16) * 0x00100000u; break;
        case 6: w = (i / 4) % 2 ? 0x5A5A5A5Au : 0xA5A5A5A5u; break;
        default: w = static_cast<uint32_t>(c.rng()); break;
        }
        put<uint32_t>(p, i, w);
    }
}

const int16_t kModels[8] = {0, 400, 407, 417, 425, 447, 520, 596};
const int32_t kPedStates[8] = {0, 1, 22, 54, 55, 63, 47, 9};

void seedArena(dt::Ctx& c, int variant) {
    seedWords(c, g_arena, kArenaSize, variant);
    unsigned char* a = g_arena;
    // cVehicleParams di +0x000: pVehicle/pTransmission ke dummy.
    put<void*>(a, 0x10, a + 0x1000);
    put<void*>(a, 0x18, a + 0x1800);
    put<float>(a, 0x24, variant * 1.5f - 3.f);       // fSpeed
    put<float>(a, 0x34, variant * 0.25f);            // fSpeedRatio
    put<float>(a, 0x48, variant * 0.125f);           // fRealRevsRatio
    put<float>(a, 0x4C, variant == 3 ? 10.f : 1.f);  // fWheelSpin
    put<u8>(a, 0x52, static_cast<u8>(variant % 3));  // drive wheels
    // dummy vehicle/ped di +0x1000
    put<int16_t>(a, 0x1000 + 0x32, kModels[variant]);
    put<u8>(a, 0x1000 + 0x5A, static_cast<u8>(variant * 0x11));
    put<int32_t>(a, 0x1000 + 0x6A4, variant - 2);
    put<int8_t>(a, 0x1000 + 0x56D, static_cast<int8_t>(variant - 4));
    // handling di +0x2000
    put<u8>(a, 0x2000 + 0xC7, static_cast<u8>(variant % 2));
    put<u8>(a, 0x2000 + 0xC8, static_cast<u8>((variant + 1) % 2));
    put<u8>(a, 0x2000 + 0xCF, static_cast<u8>(variant % 9));
    // matrix di +0x2100
    static const float kMat[8] = {-1.f, -0.95f, -0.5f, 0.f, 0.5f, 0.85f, 1.f, 2.f};
    put<float>(a, 0x2100 + 0x08, kMat[variant]);
    put<float>(a, 0x2100 + 0x28, kMat[7 - variant]);
    // playerData/pedStats di +0x2200
    static const int8_t kTemper[8] = {0, 0x33, 0x34, 0x36, 0x37, 100, -1, 50};
    put<int8_t>(a, 0x2200 + 0x25, kTemper[variant]);
    put<float>(a, 0x2200 + 0x68, 123.f);
    // CVector dummy di +0x2500
    put<float>(a, 0x2500, variant - 3.f);
    put<float>(a, 0x2504, 2.f);
    put<float>(a, 0x2508, -1.f);
    std::strcpy(reinterpret_cast<char*>(a + 0x2600), "remap_txd_a");
    std::strcpy(reinterpret_cast<char*>(a + 0x2680), "remap_txd_b");
}

void fixup(unsigned char* obj, uint16_t flags, int variant) {
    unsigned char* a = g_arena;
    if (flags & kFixPed) {
        put<void*>(obj, 0x18, a + 0x2100);                    // m_pMat
        put<void*>(obj, 0x538, a + 0x1800);                   // intelligence
        put<void*>(obj, 0x540, variant == 0 ? nullptr
                                            : static_cast<void*>(a + 0x2200));
        put<void*>(obj, 0x728, a + 0x2200);                   // m_pPedStats
        put<int16_t>(obj, 0x32, kModels[variant]);            // modelIndex
        put<int32_t>(obj, 0x54C, kPedStates[variant]);        // pedState
        put<int32_t>(obj, 0x720, variant % 4);                // pedType
    }
    if (flags & kFixVeh) {
        static const int32_t kVehType[8] = {0, 3, 4, 9, 0, 11, 0, 4};
        put<void*>(obj, 0x18, a + 0x2100);                    // m_pMat
        put<void*>(obj, 0x4A8, a + 0x2000);                   // pHandling
        put<void*>(obj, 0x5A0, a + 0x1000);                   // pDriver
        put<void*>(obj, 0x740, variant % 3 == 0 ? static_cast<void*>(a + 0x2600)
                               : variant % 3 == 1 ? nullptr
                                                  : static_cast<void*>(a + 0x2680));
        put<int16_t>(obj, 0x32, kModels[variant]);
        put<int32_t>(obj, 0x738, kVehType[variant]);          // vehicleType
    }
    if (flags & kFixSoundMgr)
        put<void*>(obj, 0x9608, a + 0x1800); // m_PhysicallyPlayingSoundList
}

bool ptrLike(uint64_t v) { return v >= 0x100000000ull && v < 0x800000000000ull; }

void normalise(unsigned char* dst, const unsigned char* src, size_t n) {
    std::memcpy(dst, src, n);
    uintptr_t base = reinterpret_cast<uintptr_t>(src);
    for (size_t i = 0; i + 8 <= n; i += 8) {
        uint64_t v = get<uint64_t>(dst, i);
        if (v >= base && v < base + kObjSize)
            put<uint64_t>(dst, i, 0x1000 + (v - base));
    }
}
void maskDifferingPtrs(size_t n) {
    for (size_t i = 0; i + 8 <= n; i += 8) {
        uint64_t x = get<uint64_t>(g_normA, i);
        uint64_t y = get<uint64_t>(g_normB, i);
        if (x != y && ptrLike(x) && ptrLike(y)) {
            put<uint64_t>(g_normA, i, 0xDEAD);
            put<uint64_t>(g_normB, i, 0xDEAD);
        }
    }
}

using FnV = void (*)(void*, i64, i64, i64, i64, i64, i64, i64, i64,
                     float, float, float, float, float, float, float, float);
using FnI = i64 (*)(void*, i64, i64, i64, i64, i64, i64, i64, i64,
                    float, float, float, float, float, float, float, float);
using FnF = float (*)(void*, i64, i64, i64, i64, i64, i64, i64, i64,
                      float, float, float, float, float, float, float, float);
using FnP = void* (*)(void*, i64, i64, i64, i64, i64, i64, i64, i64,
                      float, float, float, float, float, float, float, float);

struct Args {
    void* self;
    i64 a[8];
    float f[8];
};

Args buildArgs(const Entry& e, unsigned char* obj, int seedVar, int tuple) {
    static const i64 kInts[] = {0, 1, -1, 2, 7, 42, 255, 400,
                                427, 520, 65535, -100, 100000, 3, 4, 9};
    static const i64 kSmallInts[] = {0, 1, 2, 3, 4, 5, 7, -1};
    static const float kFloats[] = {0.f, 1.f, -1.f, 0.5f, 100.f, -100.f,
                                    500.f, 949.f, 1500.f, 0.1f, 5.f, 35.f};
    unsigned char* ar = g_arena;
    void* ptrs[8] = {ar + 0x1000, nullptr, ar, ar + 0x2400,
                     ar + 0x2500, ar + 0x2600, ar + 0x1000, nullptr};
    Args r{};
    r.self = obj;
    for (int i = 0; i < 8; ++i) { r.a[i] = 0; r.f[i] = 0.f; }
    int ni = (e.flags & kStatic) ? -1 : 0; // static: arg integer pertama -> self
    int nf = 0, pos = 0;
    for (const char* s = e.spec; *s; ++s, ++pos) {
        if (*s == 'F' || *s == 'V') {
            int cnt = (*s == 'V') ? 3 : 1;
            for (int k = 0; k < cnt && nf < 8; ++k)
                r.f[nf++] = kFloats[(tuple * 3 + pos + k) % 12];
            continue;
        }
        i64 v;
        if (*s == 'P') {
            void* p = (e.flags & kNullPtr)
                          ? nullptr
                          : (e.flags & kPtrArena)
                                ? static_cast<void*>(ar)
                                : ptrs[(tuple + pos + seedVar) % 8];
            v = static_cast<i64>(reinterpret_cast<intptr_t>(p));
        } else if (e.flags & kSmall) {
            v = kSmallInts[(tuple + pos) % 8];
        } else {
            v = kInts[(tuple * 3 + pos * 5 + seedVar) % 16];
        }
        if (ni < 0) r.self = reinterpret_cast<void*>(static_cast<intptr_t>(v));
        else if (ni < 8) r.a[ni] = v;
        ++ni;
    }
    return r;
}

template <typename Fn>
auto callFn(Fn fn, const Args& r) -> decltype(fn(r.self, r.a[0], r.a[1], r.a[2],
        r.a[3], r.a[4], r.a[5], r.a[6], r.a[7], r.f[0], r.f[1], r.f[2],
        r.f[3], r.f[4], r.f[5], r.f[6], r.f[7])) {
    return fn(r.self, r.a[0], r.a[1], r.a[2], r.a[3], r.a[4], r.a[5],
              r.a[6], r.a[7], r.f[0], r.f[1], r.f[2], r.f[3], r.f[4],
              r.f[5], r.f[6], r.f[7]);
}

// onlySide>=0: diagnostik satu sisi (0=orig,1=rev) tanpa
// simbol terdaftar; lewati invoke sisi lain + compare.
void runEntry(dt::Ctx& c, const Entry& e, int onlySide = -1) {
    FnV oV, rV;
    if (!c.pair(e.mangled, oV, rV)) return;
    size_t win = e.win + 0x40; // + guard byte sesudah ukuran kelas
    if (win > kObjSize) win = kObjSize;
    int seeds = (e.flags & kZeroSeed) ? 1 : 8;
    for (int sv = 0; sv < seeds; ++sv) {
        for (int tuple = 0; tuple < 6; ++tuple) {
            // r6: label carries seed/tuple so a fail names the
            // exact combination (GetSpareHasslePosId mystery).
            char label[512];
            std::snprintf(label, sizeof label, "%s sv=%d tuple=%d",
                          e.mangled, sv, tuple);
            seedArena(c, sv);
            std::memcpy(g_arenaSnap, g_arena, kArenaSize);
            seedWords(c, g_objA, win, sv);
            std::memcpy(g_objB, g_objA, win);
            fixup(g_objA, e.flags, sv);
            fixup(g_objB, e.flags, sv);

            Args ra = buildArgs(e, g_objA, sv, tuple);
            Args rb = buildArgs(e, g_objB, sv, tuple);
            // r6 vehicle2: DoHeadLightReflectionTwin derefs
            // ms_modelInfoPtrs[model]+0x90 structure and
            // gpShadowHeadLightsTex; seed fakes both sides
            // (rev binds the orig shadow store/texture).
            // Dtor entries (Dummy/Civilian/Monster/Trailer)
            // run the base chain into the ped/vehicle pool
            // handle; seed fake pools whose storage is the
            // object buffer itself (index 0).
            struct SeedGuard {
                void** slot[8] = {};
                void* saved[8] = {};
                int n = 0;
                void set(void** s, void* v) {
                    if (s && n < 8) { slot[n] = s; saved[n] = *s; *s = v; ++n; }
                }
                ~SeedGuard() { for (int i = 0; i < n; ++i) *slot[i] = saved[i]; }
            } guard;
            alignas(16) static unsigned char fakeModel[0x100];
            alignas(16) static unsigned char fakeStruct[0x360];
            alignas(16) static unsigned char fakeTex[0x40];
            alignas(16) static unsigned char poolO[0x20], poolR[0x20];
            static unsigned char poolFlags[64];
            if (std::strstr(e.mangled, "DoHeadLightReflectionTwin")) {
                std::memset(fakeModel, 0, sizeof fakeModel);
                std::memset(fakeStruct, 0, sizeof fakeStruct);
                std::memset(fakeTex, 0, sizeof fakeTex);
                put<void*>(fakeModel, 0x90, fakeStruct);
                put<float>(fakeStruct, 0x00, 0.8f);
                put<float>(fakeStruct, 0x04, 2.0f);
                for (int side = 0; side < 2; ++side) {
                    void** ptrs = side ? c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE")
                                       : c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
                    if (ptrs) guard.set(&ptrs[kModels[sv]], fakeModel);
                    void** tex = side ? c.rev<void**>("gpShadowHeadLightsTex")
                                      : c.orig<void**>("gpShadowHeadLightsTex");
                    if (tex) guard.set(tex, fakeTex);
                }
            }
            const bool isDtorEntry =
                std::strstr(e.mangled, "CDummyPedD") ||
                std::strstr(e.mangled, "CCivilianPedD") ||
                std::strstr(e.mangled, "CMonsterTruckD") ||
                std::strstr(e.mangled, "CTrailerD");
            if (isDtorEntry) {
                // r7 ped3/vehicle2 dtor crash: the r6 pool seed
                // never landed -- both pool symbols had a wrong
                // length prefix (12/16 for 11/15), so the base
                // dtor chain dereferenced the null pool. The
                // chain also dispatches virtually (CWorld::Remove
                // -> CEntity::Remove/GetBoundRect) on the zeroed
                // object and reads ms_modelInfoPtrs[0]->m_pColModel,
                // so seed the class vptr and a fake model info.
                std::memset(poolFlags, 0x80, sizeof poolFlags);
                unsigned char* pools[2] = {poolO, poolR};
                unsigned char* objs[2] = {g_objA, g_objB};
                const char* poolSym =
                    (std::strstr(e.mangled, "PedD"))
                        ? "_ZN6CPools11ms_pPedPoolE"
                        : "_ZN6CPools15ms_pVehiclePoolE";
                const char* vtSym =
                    std::strstr(e.mangled, "CCivilianPedD")
                        ? "_ZTV12CCivilianPed"
                    : std::strstr(e.mangled, "CMonsterTruckD")
                        ? "_ZTV13CMonsterTruck"
                    : std::strstr(e.mangled, "CTrailerD")
                        ? "_ZTV8CTrailer"
                        : "_ZTV9CDummyPed";
                alignas(16) static unsigned char fakeCol[0x100];
                alignas(16) static unsigned char fakeClump[0x40];
                std::memset(fakeModel, 0, sizeof fakeModel);
                std::memset(fakeCol, 0, sizeof fakeCol);
                std::memset(fakeClump, 0, sizeof fakeClump);
                put<void*>(fakeModel, 0x30, fakeCol); // m_pColModel
                // Empty RpClump atomic list (head self-linked):
                // CVehicle::DeleteRwObject -> RemoveAllUpgrades
                // calls RpClumpForAllAtomics(m_pRwObject) with
                // no null guard, so a zeroed vehicle crashed
                // in the dtor chain (r8 vehicle2). Type byte 0
                // keeps CEntity::DeleteRwObject off the
                // clump/atomic destroy paths.
                put<void*>(fakeClump, 0x10, fakeClump + 0x10);
                put<void*>(fakeClump, 0x18, fakeClump + 0x10);
                for (int side = 0; side < 2; ++side) {
                    std::memset(pools[side], 0, 0x20);
                    put<void*>(pools[side], 0x00, objs[side]);
                    put<void*>(pools[side], 0x08, poolFlags);
                    put<int32_t>(pools[side], 0x10, 16);
                    void** slot = side ? c.rev<void**>(poolSym)
                                       : c.orig<void**>(poolSym);
                    if (slot) guard.set(slot, pools[side]);
                    char* vt = side ? c.rev<char*>(vtSym)
                                    : c.orig<char*>(vtSym);
                    if (vt) put<void*>(objs[side], 0, vt + 0x10);
                    if (!std::strstr(e.mangled, "PedD")) {
                        // Valid vehicle dtor state: RwObject
                        // present, health above the blown-up
                        // threshold (zero health registers a
                        // Darkel kill / stat increment), no
                        // special col model.
                        put<void*>(objs[side], 0x20, fakeClump);
                        objs[side][0x5A] = 2; // entity type vehicle
                        put<float>(objs[side], 0x634, 1000.0f);
                        objs[side][0x5EF] = 0xFF;
                    } else {
                        objs[side][0x5A] = 3; // entity type ped
                        put<int32_t>(objs[side], 0x720, 4);
                    }
                    void** ptrs = side
                        ? c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE")
                        : c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
                    if (ptrs) guard.set(&ptrs[0], fakeModel);
                }
            }
            // Argumen pointer/int/float identik; self hanya beda buffer.
            i64 retI = 0, retI2 = 0;
            float retF = 0.f, retF2 = 0.f;
            void* retP = nullptr;
            void* retP2 = nullptr;
            auto invoke = [&](FnV fn, const Args& r, i64& ri, float& rf,
                              void*& rp) {
                if (e.ret == 'F') rf = callFn(reinterpret_cast<FnF>(fn), r);
                else if (e.ret == 'P' || e.ret == 'S')
                    rp = callFn(reinterpret_cast<FnP>(fn), r);
                else if (e.ret != 'V')
                    ri = callFn(reinterpret_cast<FnI>(fn), r);
                else
                    callFn(fn, r);
            };
            if (onlySide != 1) invoke(oV, ra, retI, retF, retP);
            std::memcpy(g_arenaAfter, g_arena, kArenaSize);
            std::memcpy(g_arena, g_arenaSnap, kArenaSize);
            // Rev base dtors read the ORIGINAL pool global (asm
            // EXT binding), so repoint its storage at the rev
            // object before the rev call or the pool index is
            // computed against the orig buffer.
            if (isDtorEntry) put<void*>(poolO, 0x00, g_objB);
            if (onlySide != 0) invoke(rV, rb, retI2, retF2, retP2);

            if (onlySide >= 0) continue;
            if (e.ret == 'F') {
                c.expectF32(retF, retF2, label);
            } else if (e.ret == 'P') {
                auto normPtr = [&](void* p, unsigned char* obj) -> i64 {
                    uintptr_t v = reinterpret_cast<uintptr_t>(p);
                    uintptr_t base = reinterpret_cast<uintptr_t>(obj);
                    if (v >= base && v < base + kObjSize)
                        return static_cast<i64>(0x1000 + (v - base));
                    return static_cast<i64>(v);
                };
                c.expectEq(normPtr(retP, g_objA), normPtr(retP2, g_objB),
                           label);
            } else if (e.ret == 'S') {
                const char* x = static_cast<const char*>(retP);
                const char* y = static_cast<const char*>(retP2);
                c.check((!x && !y) || (x && y && std::strcmp(x, y) == 0),
                        label);
            } else if (e.ret != 'V') {
                uint64_t mask = e.ret == '1' ? 0xFFull
                                : e.ret == '2' ? 0xFFFFull
                                : e.ret == '4' ? 0xFFFFFFFFull
                                               : ~0ull;
                c.expectEq<uint64_t>(static_cast<uint64_t>(retI) & mask,
                                     static_cast<uint64_t>(retI2) & mask,
                                     label);
            }
            normalise(g_normA, g_objA, win);
            normalise(g_normB, g_objB, win);
            if (e.flags & kMaskScratchPos) {
                // 0x40..0x58 = ScratchSound.m_Position(+LastFrame):
                // orig ctor tidak menyentuhnya (TERAMATI disasm
                // 0x487130), rev menolkannya lewat CVector.
                // 0x268 = m_SkidSound.ScratchSound.m_Position
                // (CAEVehicleAudioEntity ctor, r5 audio2 diff @64).
                std::memset(g_normA + 0x40, 0, 0x18);
                std::memset(g_normB + 0x40, 0, 0x18);
                if (win > 0x280) {
                    std::memset(g_normA + 0x268, 0, 0x18);
                    std::memset(g_normB + 0x268, 0, 0x18);
                }
            }
            if (e.flags & kMaskWaterCells) {
                // 128 item x 0x48: m_offsetPos @+0x30 tak
                // diinisialisasi orig (TERAMATI ctor 0x6B7EE8:
                // ListItem + m_pObject=null saja), rev menolkan
                // lewat CVector NSDMI (r5 vehicle2 diff @48).
                for (int i = 0; i < 128; ++i) {
                    std::memset(g_normA + i * 0x48 + 0x30, 0, 0xC);
                    std::memset(g_normB + i * 0x48 + 0x30, 0, 0xC);
                }
            }
            maskDifferingPtrs(win);
            c.expectMem(g_normA, g_normB, win, label);
            c.expectMem(g_arenaAfter, g_arena, kArenaSize, label);
        }
    }
}

template <size_t N>
void runTable(dt::Ctx& c, const Entry (&table)[N]) {
    for (const Entry& e : table) runEntry(c, e);
}

} // namespace


DT_TEST(ped3, ped3_cped_state_1,
        "_ZN4CPed12FinishJumpCBEP21CAnimBlendAssociationPv",
        "_ZN4CPed24UpdateStatLeavingVehicleEv",
        "_ZN4CPed6UpdateEv",
        "_ZN4CPed25UpdateStatEnteringVehicleEv",
        "_ZN4CPed20SpawnFlyingComponentEia",
        "_ZN4CPed12SetMoveStateE10eMoveState") {
    static const Entry kTable[] = {
        {"_ZN4CPed12FinishJumpCBEP21CAnimBlendAssociationPv", 'V', "PP", 9, 0x988}, // CPed::FinishJumpCB(CAnimBlendAssociation*, void*)
        {"_ZN4CPed24UpdateStatLeavingVehicleEv", 'V', "", 8, 0x988}, // CPed::UpdateStatLeavingVehicle()
        {"_ZN4CPed6UpdateEv", 'V', "", 8, 0x988}, // CPed::Update()
        {"_ZN4CPed25UpdateStatEnteringVehicleEv", 'V', "", 8, 0x988}, // CPed::UpdateStatEnteringVehicle()
        {"_ZN4CPed20SpawnFlyingComponentEia", 'V', "II", 8, 0x988}, // CPed::SpawnFlyingComponent(int, signed char)
        {"_ZN4CPed12SetMoveStateE10eMoveState", 'V', "I", 8, 0x988}, // CPed::SetMoveState(eMoveState)
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_2,
        "_ZN4CPed19UseFreeAimMagnetizeEv",
        "_ZN4CPed14IsPedShootableEv",
        "_ZNK4CPed7IsAliveEv",
        "_ZN4CPed14SetWeaponSkillE11eWeaponTypea",
        "_ZNK4CPed8IsPlayerEv",
        "_ZN4CPed25CanBeDeletedEvenInVehicleEv") {
    static const Entry kTable[] = {
        {"_ZN4CPed19UseFreeAimMagnetizeEv", '1', "", 8, 0x988}, // CPed::UseFreeAimMagnetize()
        {"_ZN4CPed14IsPedShootableEv", '1', "", 8, 0x988}, // CPed::IsPedShootable()
        {"_ZNK4CPed7IsAliveEv", '1', "", 8, 0x988}, // CPed::IsAlive() const
        {"_ZN4CPed14SetWeaponSkillE11eWeaponTypea", 'V', "II", 8, 0x988}, // CPed::SetWeaponSkill(eWeaponType, signed char)
        {"_ZNK4CPed8IsPlayerEv", '1', "", 8, 0x988}, // CPed::IsPlayer() const
        {"_ZN4CPed25CanBeDeletedEvenInVehicleEv", '1', "", 8, 0x988}, // CPed::CanBeDeletedEvenInVehicle()
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_3,
        "_ZN4CPed22CanUseTorsoWhenLookingEv",
        "_ZN4CPed17UseGroundColModelEv",
        "_ZN4CPed14CanSetPedStateEv",
        "_ZN4CPed13CanBeArrestedEv",
        "_ZN4CPed14IsPedInControlEv",
        "_ZN4CPed23CanStrafeOrMouseControlEv") {
    static const Entry kTable[] = {
        {"_ZN4CPed22CanUseTorsoWhenLookingEv", '1', "", 8, 0x988}, // CPed::CanUseTorsoWhenLooking()
        {"_ZN4CPed17UseGroundColModelEv", '1', "", 8, 0x988}, // CPed::UseGroundColModel()
        {"_ZN4CPed14CanSetPedStateEv", '1', "", 8, 0x988}, // CPed::CanSetPedState()
        {"_ZN4CPed13CanBeArrestedEv", '1', "", 8, 0x988}, // CPed::CanBeArrested()
        {"_ZN4CPed14IsPedInControlEv", '1', "", 8, 0x988}, // CPed::IsPedInControl()
        {"_ZN4CPed23CanStrafeOrMouseControlEv", '1', "", 8, 0x988}, // CPed::CanStrafeOrMouseControl()
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_4,
        "_ZN4CPed7SetIdleEv",
        "_ZN4CPed12ClearAimFlagEv",
        "_ZN10CPlayerPed19ProcessPlayerWeaponEP4CPad",
        "_ZN10CPlayerPed25RotatePlayerToTrackTargetEv",
        "_ZN10CPlayerPed11SetMoveAnimEv",
        "_ZN10CPlayerPed28PedCanBeTargettedVehicleWiseEP4CPed") {
    static const Entry kTable[] = {
        {"_ZN4CPed7SetIdleEv", 'V', "", 8, 0x988}, // CPed::SetIdle()
        {"_ZN4CPed12ClearAimFlagEv", 'V', "", 8, 0x988}, // CPed::ClearAimFlag()
        {"_ZN10CPlayerPed19ProcessPlayerWeaponEP4CPad", 'V', "P", 8, 0x998}, // CPlayerPed::ProcessPlayerWeapon(CPad*)
        {"_ZN10CPlayerPed25RotatePlayerToTrackTargetEv", 'V', "", 8, 0x998}, // CPlayerPed::RotatePlayerToTrackTarget()
        {"_ZN10CPlayerPed11SetMoveAnimEv", 'V', "", 8, 0x998}, // CPlayerPed::SetMoveAnim()
        {"_ZN10CPlayerPed28PedCanBeTargettedVehicleWiseEP4CPed", '1', "P", 8, 0x998}, // CPlayerPed::PedCanBeTargettedVehicleWise(CPed*)
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_5_1,
        "_ZN10CPlayerPed34MovementDisabledBecauseOfTargetingEv") {
    static const Entry kTable[] = {
        {"_ZN10CPlayerPed34MovementDisabledBecauseOfTargetingEv", '1', "", 8, 0x998}, // CPlayerPed::MovementDisabledBecauseOfTargeting(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_5_2,
        "_ZN4CPed17GetPedStateStringEv") {
    static const Entry kTable[] = {
        {"_ZN4CPed17GetPedStateStringEv", 'S', "", 8, 0x988}, // CPed::GetPedStateString(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_5_3,
        "_ZN4CPed8ClearAllEv") {
    static const Entry kTable[] = {
        {"_ZN4CPed8ClearAllEv", 'V', "", 8, 0x988}, // CPed::ClearAll(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_cped_state_5_4,
        "_ZN10CPlayerPed14AnnoyPlayerPedEb") {
    static const Entry kTable[] = {
        {"_ZN10CPlayerPed14AnnoyPlayerPedEb", 'V', "I", 8, 0x998}, // CPlayerPed::AnnoyPlayerPed(bool),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_1,
        "_ZN23CPedAcquaintanceScanner8SetTimerEi") {
    static const Entry kTable[] = {
        {"_ZN23CPedAcquaintanceScanner8SetTimerEi", 'V', "I", 0, 0x400}, // CPedAcquaintanceScanner::SetTimer(int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_2,
        "_ZN9CPedGroupC1Ev") {
    static const Entry kTable[] = {
        {"_ZN9CPedGroupC1Ev", 'V', "", 0, 0x4A0}, // CPedGroup::CPedGroup(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_3,
        "_ZN9CPedGroupC2Ev") {
    static const Entry kTable[] = {
        {"_ZN9CPedGroupC2Ev", 'V', "", 0, 0x4A0}, // CPedGroup::CPedGroup(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_4,
        "_ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi") {
    static const Entry kTable[] = {
        {"_ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi", 'V', "I", 0, 0x438}, // CPedGroupIntelligence::SetGroupDecisionMakerType(int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_5,
        "_ZN6CPedIKC2EP4CPed") {
    static const Entry kTable[] = {
        {"_ZN6CPedIKC2EP4CPed", 'V', "P", 0, 0x28}, // CPedIK::CPedIK(CPed*),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_1_6,
        "_ZN16CPedIntelligence30SetPedDecisionMakerTypeInGroupEi") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence30SetPedDecisionMakerTypeInGroupEi", 'V', "I", 0, 0x440}, // CPedIntelligence::SetPedDecisionMakerTypeInGroup(int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_1,
        "_ZN16CPedIntelligence15SetHearingRangeEf") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence15SetHearingRangeEf", 'V', "F", 0, 0x440}, // CPedIntelligence::SetHearingRange(float),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_2,
        "_ZN16CPedIntelligence14SetSeeingRangeEf") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence14SetSeeingRangeEf", 'V', "F", 0, 0x440}, // CPedIntelligence::SetSeeingRange(float),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_3,
        "_ZNK16CPedIntelligence14GetEffectInUseEv") {
    static const Entry kTable[] = {
        {"_ZNK16CPedIntelligence14GetEffectInUseEv", 'P', "", 0, 0x440}, // CPedIntelligence::GetEffectInUse() const,
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_4,
        "_ZN16CPedIntelligence14SetEffectInUseEP9C2dEffect") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence14SetEffectInUseEP9C2dEffect", 'V', "P", 0, 0x440}, // CPedIntelligence::SetEffectInUse(C2dEffect*),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_5,
        "_ZN16CPedIntelligence27RestorePedDecisionMakerTypeEv") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence27RestorePedDecisionMakerTypeEv", 'V', "", 0, 0x440}, // CPedIntelligence::RestorePedDecisionMakerType(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_2_6,
        "_ZN16CPedIntelligence20RecordEventForScriptEii") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence20RecordEventForScriptEii", 'V', "II", 0, 0x440}, // CPedIntelligence::RecordEventForScript(int, int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_3,
        "_ZNK11CPedScanner20GetClosestPedInRangeEv",
        "_ZN26CPedScriptedTaskRecordData18AssociateWithEventEP19CEventScriptCommand",
        "_ZN26CPedScriptedTaskRecordData17AssociateWithTaskEP5CTask",
        "_ZN26CPedScriptedTaskRecordDataC1Ev",
        "_ZN26CPedScriptedTaskRecordDataC2Ev",
        "_ZNK9CDecision11HasResponseEv") {
    static const Entry kTable[] = {
        {"_ZNK11CPedScanner20GetClosestPedInRangeEv", 'P', "", 0, 0x98}, // CPedScanner::GetClosestPedInRange() const
        {"_ZN26CPedScriptedTaskRecordData18AssociateWithEventEP19CEventScriptCommand", 'V', "P", 0, 0x28}, // CPedScriptedTaskRecordData::AssociateWithEvent(CEventScriptCommand*)
        {"_ZN26CPedScriptedTaskRecordData17AssociateWithTaskEP5CTask", 'V', "P", 0, 0x28}, // CPedScriptedTaskRecordData::AssociateWithTask(CTask*)
        {"_ZN26CPedScriptedTaskRecordDataC1Ev", 'V', "", 0, 0x28}, // CPedScriptedTaskRecordData::CPedScriptedTaskRecordData()
        {"_ZN26CPedScriptedTaskRecordDataC2Ev", 'V', "", 0, 0x28}, // CPedScriptedTaskRecordData::CPedScriptedTaskRecordData()
        {"_ZNK9CDecision11HasResponseEv", '1', "", 0, 0x3C}, // CDecision::HasResponse() const
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_1,
        "_ZNK21CPedGroupIntelligence17IsGroupRespondingEv") {
    static const Entry kTable[] = {
        {"_ZNK21CPedGroupIntelligence17IsGroupRespondingEv", '1', "", 0, 0x438}, // CPedGroupIntelligence::IsGroupResponding() const,
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_2,
        "_ZN16CPedIntelligence21HasInterestingEntitesEv") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence21HasInterestingEntitesEv", '1', "", 0, 0x440}, // CPedIntelligence::HasInterestingEntites(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_3,
        "_ZN16CPedIntelligence19IsInterestingEntityEP7CEntity") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence19IsInterestingEntityEP7CEntity", '1', "P", 0, 0x440}, // CPedIntelligence::IsInterestingEntity(CEntity*),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_4,
        "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi") {
    static const Entry kTable[] = {
        {"_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi", 'V', "I", 0, 0x440}, // CPedIntelligence::SetPedDecisionMakerType(int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_5,
        "_ZN17CMoveStateStrings18GetMoveStateStringEi") {
    static const Entry kTable[] = {
        {"_ZN17CMoveStateStrings18GetMoveStateStringEi", 'P', "I", 0, 0x38}, // CMoveStateStrings::GetMoveStateString(int),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_4_6,
        "_ZN9CDecisionC1Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDecisionC1Ev", 'V', "", 0, 0x3C}, // CDecision::CDecision(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_5,
        "_ZN9CDecisionC2Ev",
        "_ZN19CPedGroupMembershipD1Ev",
        "_ZN19CPedGroupMembershipD2Ev",
        "_ZN21CPedGroupIntelligenceD1Ev",
        "_ZN21CPedGroupIntelligenceD2Ev",
        "_ZN13CEventScannerD1Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDecisionC2Ev", 'V', "", 0, 0x3C}, // CDecision::CDecision()
        {"_ZN19CPedGroupMembershipD1Ev", 'V', "", 4, 0x50}, // CPedGroupMembership::~CPedGroupMembership()
        {"_ZN19CPedGroupMembershipD2Ev", 'V', "", 4, 0x50}, // CPedGroupMembership::~CPedGroupMembership()
        {"_ZN21CPedGroupIntelligenceD1Ev", 'V', "", 4, 0x438}, // CPedGroupIntelligence::~CPedGroupIntelligence()
        {"_ZN21CPedGroupIntelligenceD2Ev", 'V', "", 4, 0x438}, // CPedGroupIntelligence::~CPedGroupIntelligence()
        {"_ZN13CEventScannerD1Ev", 'V', "", 4, 0x130}, // CEventScanner::~CEventScanner()
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_intelligence_groups_6,
        "_ZN14CEntityScannerC1Ev",
        "_ZN14CEntityScannerC2Ev",
        "_ZN14CEntityScannerD1Ev",
        "_ZN14CEntityScannerD2Ev",
        "_ZN9CPedGroupD1Ev",
        "_ZN9CPedGroupD2Ev") {
    static const Entry kTable[] = {
        {"_ZN14CEntityScannerC1Ev", 'V', "", 0, 0x98}, // CEntityScanner::CEntityScanner()
        {"_ZN14CEntityScannerC2Ev", 'V', "", 0, 0x98}, // CEntityScanner::CEntityScanner()
        {"_ZN14CEntityScannerD1Ev", 'V', "", 4, 0x98}, // CEntityScanner::~CEntityScanner()
        {"_ZN14CEntityScannerD2Ev", 'V', "", 4, 0x98}, // CEntityScanner::~CEntityScanner()
        {"_ZN9CPedGroupD1Ev", 'V', "", 4, 0x4A0}, // CPedGroup::~CPedGroup()
        {"_ZN9CPedGroupD2Ev", 'V', "", 4, 0x4A0}, // CPedGroup::~CPedGroup()
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_1,
        "_ZN12CCivilianPedD1Ev") {
    static const Entry kTable[] = {
        {"_ZN12CCivilianPedD1Ev", 'V', "", 4, 0x988}, // CCivilianPed::~CCivilianPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_2,
        "_ZN12CCivilianPedD2Ev") {
    static const Entry kTable[] = {
        {"_ZN12CCivilianPedD2Ev", 'V', "", 4, 0x988}, // CCivilianPed::~CCivilianPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_3,
        "_ZN8COctTreeC1Ev") {
    static const Entry kTable[] = {
        {"_ZN8COctTreeC1Ev", 'V', "", 0, 0x30}, // COctTree::COctTree(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_4,
        "_ZN8COctTreeC2Ev") {
    static const Entry kTable[] = {
        {"_ZN8COctTreeC2Ev", 'V', "", 0, 0x30}, // COctTree::COctTree(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_5,
        "_ZN12COctTreeBaseC1Ev") {
    static const Entry kTable[] = {
        {"_ZN12COctTreeBaseC1Ev", 'V', "", 0, 0x38}, // COctTreeBase::COctTreeBase(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_1_6,
        "_ZN12COctTreeBaseC2Ev") {
    static const Entry kTable[] = {
        {"_ZN12COctTreeBaseC2Ev", 'V', "", 0, 0x38}, // COctTreeBase::COctTreeBase(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_2,
        "_ZNK16CPedAtmAttractor7GetTypeEv",
        "_ZNK19CPedDebugVisualiser21VisualiseOneAttractorERK7CVectorS2_S2_S2_",
        "_ZNK19CPedDebugVisualiser20VisualiseTextViaMenuERK4CPed",
        "_ZNK19CPedDebugVisualiser15VisualiseEventsERK4CPed",
        "_ZNK19CPedDebugVisualiser14VisualiseTasksERK4CPed",
        "_ZNK19CPedDebugVisualiser12VisualiseFOVERK4CPed") {
    static const Entry kTable[] = {
        {"_ZNK16CPedAtmAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedAtmAttractor::GetType() const
        {"_ZNK19CPedDebugVisualiser21VisualiseOneAttractorERK7CVectorS2_S2_S2_", 'V', "PPPP", 0, 0x400}, // CPedDebugVisualiser::VisualiseOneAttractor(CVector const&, CVector const&, CVector const&, CVector const&) const
        {"_ZNK19CPedDebugVisualiser20VisualiseTextViaMenuERK4CPed", 'V', "P", 0, 0x400}, // CPedDebugVisualiser::VisualiseTextViaMenu(CPed const&) const
        {"_ZNK19CPedDebugVisualiser15VisualiseEventsERK4CPed", 'V', "P", 0, 0x400}, // CPedDebugVisualiser::VisualiseEvents(CPed const&) const
        {"_ZNK19CPedDebugVisualiser14VisualiseTasksERK4CPed", 'V', "P", 0, 0x400}, // CPedDebugVisualiser::VisualiseTasks(CPed const&) const
        {"_ZNK19CPedDebugVisualiser12VisualiseFOVERK4CPed", 'V', "P", 0, 0x400}, // CPedDebugVisualiser::VisualiseFOV(CPed const&) const
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_3,
        "_ZNK19CPedDebugVisualiser17VisualisePositionERK4CPed",
        "_ZNK19CPedLookAtAttractor7GetTypeEv",
        "_ZNK17CPedParkAttractor7GetTypeEv",
        "_ZNK18CPedPizzaAttractor7GetTypeEv",
        "_ZNK21CPedScriptedAttractor7GetTypeEv",
        "_ZNK17CPedSeatAttractor7GetTypeEv") {
    static const Entry kTable[] = {
        {"_ZNK19CPedDebugVisualiser17VisualisePositionERK4CPed", 'V', "P", 0, 0x400}, // CPedDebugVisualiser::VisualisePosition(CPed const&) const
        {"_ZNK19CPedLookAtAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedLookAtAttractor::GetType() const
        {"_ZNK17CPedParkAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedParkAttractor::GetType() const
        {"_ZNK18CPedPizzaAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedPizzaAttractor::GetType() const
        {"_ZNK21CPedScriptedAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedScriptedAttractor::GetType() const
        {"_ZNK17CPedSeatAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedSeatAttractor::GetType() const
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_4,
        "_ZNK20CPedShelterAttractor15IsAtHeadOfQueueEP4CPed",
        "_ZNK20CPedShelterAttractor7GetTypeEv",
        "_ZNK17CPedStepAttractor7GetTypeEv",
        "_ZNK17CPedStopAttractor7GetTypeEv",
        "_ZNK26CPedTriggerScriptAttractor7GetTypeEv",
        "_ZN8COctTree12NoOfChildrenEv") {
    static const Entry kTable[] = {
        {"_ZNK20CPedShelterAttractor15IsAtHeadOfQueueEP4CPed", '1', "P", 0, 0xD0}, // CPedShelterAttractor::IsAtHeadOfQueue(CPed*) const
        {"_ZNK20CPedShelterAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedShelterAttractor::GetType() const
        {"_ZNK17CPedStepAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedStepAttractor::GetType() const
        {"_ZNK17CPedStopAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedStopAttractor::GetType() const
        {"_ZNK26CPedTriggerScriptAttractor7GetTypeEv", '4', "", 0, 0xD0}, // CPedTriggerScriptAttractor::GetType() const
        {"_ZN8COctTree12NoOfChildrenEv", '4', "", 0, 0x30}, // COctTree::NoOfChildren()
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_1,
        "_ZN9CDummyPedC1Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDummyPedC1Ev", 'V', "", 8, 0x68}, // CDummyPed::CDummyPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_2,
        "_ZN9CDummyPedC2Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDummyPedC2Ev", 'V', "", 8, 0x68}, // CDummyPed::CDummyPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_3,
        "_ZN9CDummyPedD1Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDummyPedD1Ev", 'V', "", 4, 0x68}, // CDummyPed::~CDummyPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_4,
        "_ZN9CDummyPedD2Ev") {
    static const Entry kTable[] = {
        {"_ZN9CDummyPedD2Ev", 'V', "", 4, 0x68}, // CDummyPed::~CDummyPed(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_5,
        "_ZN16CPedStuckCheckerC1Ev") {
    static const Entry kTable[] = {
        {"_ZN16CPedStuckCheckerC1Ev", 'V', "", 0, 0x400}, // CPedStuckChecker::CPedStuckChecker(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_5_6,
        "_ZN16CPedStuckCheckerC2Ev") {
    static const Entry kTable[] = {
        {"_ZN16CPedStuckCheckerC2Ev", 'V', "", 0, 0x400}, // CPedStuckChecker::CPedStuckChecker(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_1,
        "_ZN19CPedDebugVisualiser17CTextDisplayFlagsC1Ev") {
    static const Entry kTable[] = {
        {"_ZN19CPedDebugVisualiser17CTextDisplayFlagsC1Ev", 'P', "", 0, 0x400}, // CPedDebugVisualiser::CTextDisplayFlags::CTextDisplayFlags(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_2,
        "_ZN19CPedDebugVisualiser17CTextDisplayFlagsC2Ev") {
    static const Entry kTable[] = {
        {"_ZN19CPedDebugVisualiser17CTextDisplayFlagsC2Ev", 'P', "", 0, 0x400}, // CPedDebugVisualiser::CTextDisplayFlags::CTextDisplayFlags(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_3,
        "_ZN17CAttractorScannerC1Ev") {
    static const Entry kTable[] = {
        {"_ZN17CAttractorScannerC1Ev", 'V', "", 0, 0xE8}, // CAttractorScanner::CAttractorScanner(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_4,
        "_ZN17CAttractorScannerC2Ev") {
    static const Entry kTable[] = {
        {"_ZN17CAttractorScannerC2Ev", 'V', "", 0, 0xE8}, // CAttractorScanner::CAttractorScanner(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_5,
        "_ZN17CAttractorScannerD1Ev") {
    static const Entry kTable[] = {
        {"_ZN17CAttractorScannerD1Ev", 'V', "", 4, 0xE8}, // CAttractorScanner::~CAttractorScanner(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_attractors_octtree_6_6,
        "_ZN17CAttractorScannerD2Ev") {
    static const Entry kTable[] = {
        {"_ZN17CAttractorScannerD2Ev", 'V', "", 4, 0xE8}, // CAttractorScanner::~CAttractorScanner(),
    };
    runTable(c, kTable);
}

DT_TEST(ped3, ped3_population_misc,
        "_Z23ResetDebugPedAICountersv",
        "_ZN9CPopCycle7DisplayEv",
        "_ZN11CPopulation8ShutdownEv",
        "_ZN11CPopulation34MoveCarsAndPedsOutOfAbandonedZonesEv",
        "_ZN11CPopulation19AddExistingPedInCarEP4CPedP8CVehicle",
        "_ZN11CPopulation18DealWithZoneChangeE10eLevelNameS0_b",
        "_ZN11CPopulation25FindPedMultiplierMotorwayEv",
        "_ZN11CPopulation25ChoosePolicePedOccupationEv",
        "_ZN11CPopulation15IsSecurityGuardE8ePedType",
        "_ZN11CPopulation22CanSolicitPlayerOnFootEi",
        "_ZN11CPopulation21FindDummyDistForModelEi",
        "_ZNK21CVehicleThreatScanner26ScanForVehicleThreatEventsERK4CPedRK15CVehicleThreatsPP7CEntityiP11CEventGroup") {
    static const Entry kTable[] = {
        {"_Z23ResetDebugPedAICountersv", 'V', "", 1, 0x400}, // ResetDebugPedAICounters()
        {"_ZN9CPopCycle7DisplayEv", 'V', "", 1, 0x400}, // CPopCycle::Display()
        {"_ZN11CPopulation8ShutdownEv", 'V', "", 1, 0x400}, // CPopulation::Shutdown()
        {"_ZN11CPopulation34MoveCarsAndPedsOutOfAbandonedZonesEv", 'V', "", 1, 0x400}, // CPopulation::MoveCarsAndPedsOutOfAbandonedZones()
        {"_ZN11CPopulation19AddExistingPedInCarEP4CPedP8CVehicle", 'P', "PP", 1, 0x400}, // CPopulation::AddExistingPedInCar(CPed*, CVehicle*)
        {"_ZN11CPopulation18DealWithZoneChangeE10eLevelNameS0_b", 'V', "III", 1, 0x400}, // CPopulation::DealWithZoneChange(eLevelName, eLevelName, bool)
        {"_ZN11CPopulation25FindPedMultiplierMotorwayEv", 'F', "", 1, 0x400}, // CPopulation::FindPedMultiplierMotorway()
        {"_ZN11CPopulation25ChoosePolicePedOccupationEv", '4', "", 1, 0x400}, // CPopulation::ChoosePolicePedOccupation()
        {"_ZN11CPopulation15IsSecurityGuardE8ePedType", '1', "I", 1, 0x400}, // CPopulation::IsSecurityGuard(ePedType)
        {"_ZN11CPopulation22CanSolicitPlayerOnFootEi", '1', "I", 1, 0x400}, // CPopulation::CanSolicitPlayerOnFoot(int)
        {"_ZN11CPopulation21FindDummyDistForModelEi", 'F', "I", 1, 0x400}, // CPopulation::FindDummyDistForModel(int)
        {"_ZNK21CVehicleThreatScanner26ScanForVehicleThreatEventsERK4CPedRK15CVehicleThreatsPP7CEntityiP11CEventGroup", 'V', "PPPIP", 0, 0x400}, // CVehicleThreatScanner::ScanForVehicleThreatEvents(CPed const&, CVehicleThreats const&, CEntity**, int, CEventGroup*) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_1,
        "_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv",
        "_ZN8CVehicle8OpenDoorEP4CPedi6eDoorsfb",
        "_ZN8CVehicle28ProcessControlCollisionCheckEb",
        "_ZN8CVehicle20SetupDamageAfterLoadEv",
        "_ZN8CVehicle13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType",
        "_ZN8CVehicle9BlowUpCarEP7CEntityh") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv", 'V', "", 16, 0x758}, // CVehicle::FlagToDestroyWhenNextProcessed()
        {"_ZN8CVehicle8OpenDoorEP4CPedi6eDoorsfb", 'V', "PIIFI", 16, 0x758}, // CVehicle::OpenDoor(CPed*, int, eDoors, float, bool)
        {"_ZN8CVehicle28ProcessControlCollisionCheckEb", 'V', "I", 16, 0x758}, // CVehicle::ProcessControlCollisionCheck(bool)
        {"_ZN8CVehicle20SetupDamageAfterLoadEv", 'V', "", 16, 0x758}, // CVehicle::SetupDamageAfterLoad()
        {"_ZN8CVehicle13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType", 'V', "FIPPPI", 16, 0x758}, // CVehicle::VehicleDamage(float, unsigned short, CEntity*, CVector*, CVector*, eWeaponType)
        {"_ZN8CVehicle9BlowUpCarEP7CEntityh", 'V', "PI", 16, 0x758}, // CVehicle::BlowUpCar(CEntity*, unsigned char)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_2,
        "_ZN8CVehicle15GetRideAnimDataEv",
        "_ZNK8CVehicle12IsOpenTopCarEv",
        "_ZN8CVehicle10SetTowLinkEPS_b",
        "_ZN8CVehicle12BreakTowLinkEv",
        "_ZNK8CVehicle11IsDoorReadyE6eDoors",
        "_ZNK8CVehicle15IsDoorFullyOpenE6eDoors") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle15GetRideAnimDataEv", 'P', "", 16, 0x758}, // CVehicle::GetRideAnimData()
        {"_ZNK8CVehicle12IsOpenTopCarEv", '1', "", 16, 0x758}, // CVehicle::IsOpenTopCar() const
        {"_ZN8CVehicle10SetTowLinkEPS_b", '1', "PI", 16, 0x758}, // CVehicle::SetTowLink(CVehicle*, bool)
        {"_ZN8CVehicle12BreakTowLinkEv", '1', "", 16, 0x758}, // CVehicle::BreakTowLink()
        {"_ZNK8CVehicle11IsDoorReadyE6eDoors", '1', "I", 16, 0x758}, // CVehicle::IsDoorReady(eDoors) const
        {"_ZNK8CVehicle15IsDoorFullyOpenE6eDoors", '1', "I", 16, 0x758}, // CVehicle::IsDoorFullyOpen(eDoors) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_3,
        "_ZNK8CVehicle12IsDoorClosedE6eDoors",
        "_ZNK8CVehicle13IsDoorMissingE6eDoors",
        "_ZN8CVehicle22IsRoomForPedToLeaveCarEjP7CVector",
        "_ZN8CVehicle28ShufflePassengersToMakeSpaceEv",
        "_ZN8CVehicle14FindWheelWidthEb",
        "_ZNK8CVehicle22GetDooorAngleOpenRatioE6eDoors") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle12IsDoorClosedE6eDoors", '1', "I", 16, 0x758}, // CVehicle::IsDoorClosed(eDoors) const
        {"_ZNK8CVehicle13IsDoorMissingE6eDoors", '1', "I", 16, 0x758}, // CVehicle::IsDoorMissing(eDoors) const
        {"_ZN8CVehicle22IsRoomForPedToLeaveCarEjP7CVector", '1', "IP", 16, 0x758}, // CVehicle::IsRoomForPedToLeaveCar(unsigned int, CVector*)
        {"_ZN8CVehicle28ShufflePassengersToMakeSpaceEv", '1', "", 16, 0x758}, // CVehicle::ShufflePassengersToMakeSpace()
        {"_ZN8CVehicle14FindWheelWidthEb", 'F', "I", 16, 0x758}, // CVehicle::FindWheelWidth(bool)
        {"_ZNK8CVehicle22GetDooorAngleOpenRatioE6eDoors", 'F', "I", 16, 0x758}, // CVehicle::GetDooorAngleOpenRatio(eDoors) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_4,
        "_ZN8CVehicle17GetNewSteeringAmtEv",
        "_ZN8CVehicle17SetGettingInFlagsEh",
        "_ZN8CVehicle20ClearGettingOutFlagsEh",
        "_ZN8CVehicle9InitWinchEi",
        "_ZNK8CVehicle8IsDriverEPK4CPed",
        "_ZN8CVehicle14SetHasslePosIdEib") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle17GetNewSteeringAmtEv", 'F', "", 16, 0x758}, // CVehicle::GetNewSteeringAmt()
        {"_ZN8CVehicle17SetGettingInFlagsEh", 'V', "I", 16, 0x758}, // CVehicle::SetGettingInFlags(unsigned char)
        {"_ZN8CVehicle20ClearGettingOutFlagsEh", 'V', "I", 16, 0x758}, // CVehicle::ClearGettingOutFlags(unsigned char)
        {"_ZN8CVehicle9InitWinchEi", 'V', "I", 16, 0x758}, // CVehicle::InitWinch(int)
        {"_ZNK8CVehicle8IsDriverEPK4CPed", '1', "P", 16, 0x758}, // CVehicle::IsDriver(CPed const*) const
        {"_ZN8CVehicle14SetHasslePosIdEib", 'V', "II", 18, 0x758}, // CVehicle::SetHasslePosId(int, bool)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_1,
        "_ZNK8CVehicle17CanDoorsBeDamagedEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle17CanDoorsBeDamagedEv", '1', "", 16, 0x758}, // CVehicle::CanDoorsBeDamaged() const,
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_2,
        "_ZNK8CVehicle10CarHasRoofEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle10CarHasRoofEv", '1', "", 16, 0x758}, // CVehicle::CarHasRoof() const,
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_3,
        "_ZN8CVehicle23GetFiringRateMultiplierEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle23GetFiringRateMultiplierEv", 'F', "", 16, 0x758}, // CVehicle::GetFiringRateMultiplier(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_4,
        "_ZN8CVehicle25DoHeadLightReflectionTwinER7CMatrix") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle25DoHeadLightReflectionTwinER7CMatrix", 'V', "P", 272, 0x758}, // CVehicle::DoHeadLightReflectionTwin(CMatrix&),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_5,
        "_ZN8CVehicle20ProcessWheelRotationE11tWheelStateRK7CVectorS3_f") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle20ProcessWheelRotationE11tWheelStateRK7CVectorS3_f", 'F', "IPPF", 272, 0x758}, // CVehicle::ProcessWheelRotation(tWheelState, CVector const&, CVector const&, float),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_5_6,
        "_ZN8CVehicle19UpdatePassengerListEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle19UpdatePassengerListEv", 'V', "", 16, 0x758}, // CVehicle::UpdatePassengerList(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_6_1,
        "_ZNK8CVehicle20GetVehicleAppearanceEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle20GetVehicleAppearanceEv", '4', "", 16, 0x758}, // CVehicle::GetVehicleAppearance() const,
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_6_2,
        "_ZNK8CVehicle23IsLawEnforcementVehicleEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle23IsLawEnforcementVehicleEv", '1', "", 16, 0x758}, // CVehicle::IsLawEnforcementVehicle() const,
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_6_3,
        "_ZN8CVehicle24GetPlaneGunsAutoAimAngleEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle24GetPlaneGunsAutoAimAngleEv", 'F', "", 16, 0x758}, // CVehicle::GetPlaneGunsAutoAimAngle(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_a_6_4,
        "_ZN8CVehicle17SelectPlaneWeaponEb13eOrdnanceType") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle17SelectPlaneWeaponEb13eOrdnanceType", 'V', "II", 16, 0x758}, // CVehicle::SelectPlaneWeapon(bool, eOrdnanceType),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_1,
        "_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb",
        "_ZN8CVehicle19RemoveRefsToVehicleEP7CEntity",
        "_ZN8CVehicle20SetupSuspensionLinesEv",
        "_ZN8CVehicle3FixEv",
        "_ZN8CVehicle26DoBurstAndSoftGroundRatiosEv",
        "_ZN8CVehicle11PlayCarHornEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb", 'V', "IIII", 16, 0x758}, // CVehicle::BlowUpCarCutSceneNoExtras(bool, bool, bool, bool)
        {"_ZN8CVehicle19RemoveRefsToVehicleEP7CEntity", 'V', "P", 16, 0x758}, // CVehicle::RemoveRefsToVehicle(CEntity*)
        {"_ZN8CVehicle20SetupSuspensionLinesEv", 'V', "", 16, 0x758}, // CVehicle::SetupSuspensionLines()
        {"_ZN8CVehicle3FixEv", 'V', "", 16, 0x758}, // CVehicle::Fix()
        {"_ZN8CVehicle26DoBurstAndSoftGroundRatiosEv", 'V', "", 16, 0x758}, // CVehicle::DoBurstAndSoftGroundRatios()
        {"_ZN8CVehicle11PlayCarHornEv", 'V', "", 16, 0x758}, // CVehicle::PlayCarHorn()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_2,
        "_ZN8CVehicle20ProcessControlInputsEh",
        "_ZN8CVehicle25GetComponentWorldPositionEiR7CVector",
        "_ZN8CVehicle20DoReverseLightEffectEiR7CMatrixhhjh",
        "_ZNK8CVehicle22GetDooorAngleOpenRatioEj",
        "_ZNK8CVehicle11IsDoorReadyEj",
        "_ZNK8CVehicle15IsDoorFullyOpenEj") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle20ProcessControlInputsEh", 'V', "I", 16, 0x758}, // CVehicle::ProcessControlInputs(unsigned char)
        {"_ZN8CVehicle25GetComponentWorldPositionEiR7CVector", 'V', "IP", 16, 0x758}, // CVehicle::GetComponentWorldPosition(int, CVector&)
        {"_ZN8CVehicle20DoReverseLightEffectEiR7CMatrixhhjh", 'V', "IPIIII", 16, 0x758}, // CVehicle::DoReverseLightEffect(int, CMatrix&, unsigned char, unsigned char, unsigned int, unsigned char)
        {"_ZNK8CVehicle22GetDooorAngleOpenRatioEj", 'F', "I", 16, 0x758}, // CVehicle::GetDooorAngleOpenRatio(unsigned int) const
        {"_ZNK8CVehicle11IsDoorReadyEj", '1', "I", 16, 0x758}, // CVehicle::IsDoorReady(unsigned int) const
        {"_ZNK8CVehicle15IsDoorFullyOpenEj", '1', "I", 16, 0x758}, // CVehicle::IsDoorFullyOpen(unsigned int) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_3,
        "_ZNK8CVehicle12IsDoorClosedEj",
        "_ZNK8CVehicle13IsDoorMissingEj",
        "_ZN8CVehicle18SetUpWheelColModelEP9CColModel",
        "_ZN8CVehicle9BurstTyreEhb",
        "_ZN8CVehicle19GetNumContactWheelsEv",
        "_ZNK8CVehicle18IsComponentPresentEi") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle12IsDoorClosedEj", '1', "I", 16, 0x758}, // CVehicle::IsDoorClosed(unsigned int) const
        {"_ZNK8CVehicle13IsDoorMissingEj", '1', "I", 16, 0x758}, // CVehicle::IsDoorMissing(unsigned int) const
        {"_ZN8CVehicle18SetUpWheelColModelEP9CColModel", '1', "P", 16, 0x758}, // CVehicle::SetUpWheelColModel(CColModel*)
        {"_ZN8CVehicle9BurstTyreEhb", '1', "II", 16, 0x758}, // CVehicle::BurstTyre(unsigned char, bool)
        {"_ZN8CVehicle19GetNumContactWheelsEv", '4', "", 16, 0x758}, // CVehicle::GetNumContactWheels()
        {"_ZNK8CVehicle18IsComponentPresentEi", '1', "I", 16, 0x758}, // CVehicle::IsComponentPresent(int) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_4,
        "_ZN8CVehicle18GetHasDualExhaustsEv",
        "_ZN8CVehicle18SetGettingOutFlagsEh",
        "_ZN8CVehicle19ClearGettingInFlagsEh",
        "_ZNK8CVehicle12IsUpsideDownEv",
        "_ZN8CVehicle21SetRemapTexDictionaryEPKc",
        "_ZNK8CVehicle8IsDriverEi") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle18GetHasDualExhaustsEv", '1', "", 16, 0x758}, // CVehicle::GetHasDualExhausts()
        {"_ZN8CVehicle18SetGettingOutFlagsEh", 'V', "I", 16, 0x758}, // CVehicle::SetGettingOutFlags(unsigned char)
        {"_ZN8CVehicle19ClearGettingInFlagsEh", 'V', "I", 16, 0x758}, // CVehicle::ClearGettingInFlags(unsigned char)
        {"_ZNK8CVehicle12IsUpsideDownEv", '1', "", 16, 0x758}, // CVehicle::IsUpsideDown() const
        {"_ZN8CVehicle21SetRemapTexDictionaryEPKc", 'V', "P", 16, 0x758}, // CVehicle::SetRemapTexDictionary(char const*)
        {"_ZNK8CVehicle8IsDriverEi", '1', "I", 16, 0x758}, // CVehicle::IsDriver(int) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_1,
        "_ZNK8CVehicle11IsOnItsSideEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle11IsOnItsSideEv", '1', "", 16, 0x758}, // CVehicle::IsOnItsSide() const,
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_2,
        "_ZN8CVehicle18HeightAboveCeilingEf12eFlightModel") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle18HeightAboveCeilingEf12eFlightModel", 'F', "FI", 16, 0x758}, // CVehicle::HeightAboveCeiling(float, eFlightModel),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_3,
        "_ZN8CVehicle20SetCollisionLightingEh") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle20SetCollisionLightingEh", 'V', "I", 16, 0x758}, // CVehicle::SetCollisionLighting(unsigned char),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_4,
        "_ZN8CVehicle29UpdateLightingFromStoredPolysEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle29UpdateLightingFromStoredPolysEv", 'V', "", 16, 0x758}, // CVehicle::UpdateLightingFromStoredPolys(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_5,
        "_ZN8CVehicle19GetSpareHasslePosIdEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle19GetSpareHasslePosIdEv", '4', "", 16, 0x758}, // CVehicle::GetSpareHasslePosId(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_5_6,
        "_ZN8CVehicle15GetPlaneNumGunsEv") {
    static const Entry kTable[] = {
        {"_ZN8CVehicle15GetPlaneNumGunsEv", '4', "", 16, 0x758}, // CVehicle::GetPlaneNumGuns(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_cvehicle_b_6,
        "_ZNK8CVehicle11IsPassengerEPK4CPed",
        "_ZNK8CVehicle9UsesSirenEv",
        "_ZN8CVehicle25CanUseCameraHeightSettingEv") {
    static const Entry kTable[] = {
        {"_ZNK8CVehicle11IsPassengerEPK4CPed", '1', "P", 16, 0x758}, // CVehicle::IsPassenger(CPed const*) const
        {"_ZNK8CVehicle9UsesSirenEv", '1', "", 16, 0x758}, // CVehicle::UsesSiren() const
        {"_ZN8CVehicle25CanUseCameraHeightSettingEv", '1', "", 16, 0x758}, // CVehicle::CanUseCameraHeightSetting()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_1,
        "_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector",
        "_ZN11CAutomobile14KnockPedOutCarE11eWeaponTypetP4CPed",
        "_ZN11CAutomobile12SetTaxiLightEb",
        "_ZN5CBike28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType",
        "_ZN5CBike9DebugCodeEv",
        "_ZN5CBike20SetupDamageAfterLoadEv") {
    static const Entry kTable[] = {
        {"_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector", '1', "IP", 16, 0xBC8}, // CAutomobile::IsRoomForPedToLeaveCar(unsigned int, CVector*)
        {"_ZN11CAutomobile14KnockPedOutCarE11eWeaponTypetP4CPed", 'P', "IIP", 16, 0xBC8}, // CAutomobile::KnockPedOutCar(eWeaponType, unsigned short, CPed*)
        {"_ZN11CAutomobile12SetTaxiLightEb", 'V', "I", 16, 0xBC8}, // CAutomobile::SetTaxiLight(bool)
        {"_ZN5CBike28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType", 'V', "PFI", 16, 0xA18}, // CBike::dmgDrawCarCollidingParticles(CVector const&, float, eWeaponType)
        {"_ZN5CBike9DebugCodeEv", 'V', "", 16, 0xA18}, // CBike::DebugCode()
        {"_ZN5CBike20SetupDamageAfterLoadEv", 'V', "", 16, 0xA18}, // CBike::SetupDamageAfterLoad()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_2,
        "_ZN5CBike15ProcessOpenDoorEP4CPedjjjf",
        "_ZN5CBike13KnockOffRiderE11eWeaponTypehP4CPedb",
        "_ZN5CBike22IsRoomForPedToLeaveCarEjP7CVector",
        "_ZNK5CBike11IsDoorReadyE6eDoors",
        "_ZNK5CBike15IsDoorFullyOpenE6eDoors",
        "_ZNK5CBike12IsDoorClosedE6eDoors") {
    static const Entry kTable[] = {
        {"_ZN5CBike15ProcessOpenDoorEP4CPedjjjf", 'V', "PIIIF", 16, 0xA18}, // CBike::ProcessOpenDoor(CPed*, unsigned int, unsigned int, unsigned int, float)
        {"_ZN5CBike13KnockOffRiderE11eWeaponTypehP4CPedb", 'P', "IIPI", 16, 0xA18}, // CBike::KnockOffRider(eWeaponType, unsigned char, CPed*, bool)
        {"_ZN5CBike22IsRoomForPedToLeaveCarEjP7CVector", '1', "IP", 16, 0xA18}, // CBike::IsRoomForPedToLeaveCar(unsigned int, CVector*)
        {"_ZNK5CBike11IsDoorReadyE6eDoors", '1', "I", 16, 0xA18}, // CBike::IsDoorReady(eDoors) const
        {"_ZNK5CBike15IsDoorFullyOpenE6eDoors", '1', "I", 16, 0xA18}, // CBike::IsDoorFullyOpen(eDoors) const
        {"_ZNK5CBike12IsDoorClosedE6eDoors", '1', "I", 16, 0xA18}, // CBike::IsDoorClosed(eDoors) const
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_3,
        "_ZNK5CBike13IsDoorMissingE6eDoors",
        "_ZNK5CBike11IsDoorReadyEj",
        "_ZNK5CBike15IsDoorFullyOpenEj",
        "_ZNK5CBike12IsDoorClosedEj",
        "_ZNK5CBike13IsDoorMissingEj",
        "_ZN5CBike15GetRideAnimDataEv") {
    static const Entry kTable[] = {
        {"_ZNK5CBike13IsDoorMissingE6eDoors", '1', "I", 16, 0xA18}, // CBike::IsDoorMissing(eDoors) const
        {"_ZNK5CBike11IsDoorReadyEj", '1', "I", 16, 0xA18}, // CBike::IsDoorReady(unsigned int) const
        {"_ZNK5CBike15IsDoorFullyOpenEj", '1', "I", 16, 0xA18}, // CBike::IsDoorFullyOpen(unsigned int) const
        {"_ZNK5CBike12IsDoorClosedEj", '1', "I", 16, 0xA18}, // CBike::IsDoorClosed(unsigned int) const
        {"_ZNK5CBike13IsDoorMissingEj", '1', "I", 16, 0xA18}, // CBike::IsDoorMissing(unsigned int) const
        {"_ZN5CBike15GetRideAnimDataEv", 'P', "", 16, 0xA18}, // CBike::GetRideAnimData()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_4,
        "_ZNK5CBike18GetHeightAboveRoadEv",
        "_ZN5CBike19GetNumContactWheelsEv",
        "_ZN5CBike14FindWheelWidthEb",
        "_ZN5CBike21GetAllWheelsOffGroundEv",
        "_ZN5CBike17ReduceHornCounterEv",
        "_ZN4CBmx9BlowUpCarEP7CEntityh") {
    static const Entry kTable[] = {
        {"_ZNK5CBike18GetHeightAboveRoadEv", 'F', "", 16, 0xA18}, // CBike::GetHeightAboveRoad() const
        {"_ZN5CBike19GetNumContactWheelsEv", '4', "", 16, 0xA18}, // CBike::GetNumContactWheels()
        {"_ZN5CBike14FindWheelWidthEb", 'F', "I", 16, 0xA18}, // CBike::FindWheelWidth(bool)
        {"_ZN5CBike21GetAllWheelsOffGroundEv", '1', "", 16, 0xA18}, // CBike::GetAllWheelsOffGround()
        {"_ZN5CBike17ReduceHornCounterEv", 'V', "", 16, 0xA18}, // CBike::ReduceHornCounter()
        {"_ZN4CBmx9BlowUpCarEP7CEntityh", 'V', "PI", 16, 0xA40}, // CBmx::BlowUpCar(CEntity*, unsigned char)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_5,
        "_ZN4CBmx18SetUpWheelColModelEP9CColModel",
        "_ZN4CBmx9BurstTyreEhb",
        "_ZN4CBmx14FindWheelWidthEb",
        "_ZN5CBoat15ProcessOpenDoorEP4CPedjjjf",
        "_ZNK5CBoat18IsComponentPresentEi",
        "_ZN11CAutomobile15ResetSuspensionEv") {
    static const Entry kTable[] = {
        {"_ZN4CBmx18SetUpWheelColModelEP9CColModel", '1', "P", 16, 0xA40}, // CBmx::SetUpWheelColModel(CColModel*)
        {"_ZN4CBmx9BurstTyreEhb", '1', "II", 16, 0xA40}, // CBmx::BurstTyre(unsigned char, bool)
        {"_ZN4CBmx14FindWheelWidthEb", 'F', "I", 16, 0xA40}, // CBmx::FindWheelWidth(bool)
        {"_ZN5CBoat15ProcessOpenDoorEP4CPedjjjf", 'V', "PIIIF", 16, 0x9E0}, // CBoat::ProcessOpenDoor(CPed*, unsigned int, unsigned int, unsigned int, float)
        {"_ZNK5CBoat18IsComponentPresentEi", '1', "I", 16, 0x9E0}, // CBoat::IsComponentPresent(int) const
        {"_ZN11CAutomobile15ResetSuspensionEv", 'V', "", 16, 0xBC8}, // CAutomobile::ResetSuspension()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_a_6,
        "_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity",
        "_ZNK5CBike18IsComponentPresentEi",
        "_ZN5CBike15ResetSuspensionEv",
        "_ZN5CBike3FixEv",
        "_ZN5CBike19RemoveRefsToVehicleEP7CEntity") {
    static const Entry kTable[] = {
        {"_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity", 'V', "P", 16, 0xBC8}, // CAutomobile::RemoveRefsToVehicle(CEntity*)
        {"_ZNK5CBike18IsComponentPresentEi", '1', "I", 18, 0xA18}, // CBike::IsComponentPresent(int) const
        {"_ZN5CBike15ResetSuspensionEv", 'V', "", 16, 0xA18}, // CBike::ResetSuspension()
        {"_ZN5CBike3FixEv", 'V', "", 16, 0xA18}, // CBike::Fix()
        {"_ZN5CBike19RemoveRefsToVehicleEP7CEntity", 'V', "P", 16, 0xA18}, // CBike::RemoveRefsToVehicle(CEntity*)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_1,
        "_ZN5CHeli18SetUpWheelColModelEP9CColModel",
        "_ZN5CHeli9BurstTyreEhb",
        "_ZN5CHeli20SetupDamageAfterLoadEv",
        "_ZN13CMonsterTruck18SetUpWheelColModelEP9CColModel",
        "_ZN13CMonsterTruck9BurstTyreEhb",
        "_ZN6CPlane18SetUpWheelColModelEP9CColModel") {
    static const Entry kTable[] = {
        {"_ZN5CHeli18SetUpWheelColModelEP9CColModel", '1', "P", 16, 0xC60}, // CHeli::SetUpWheelColModel(CColModel*)
        {"_ZN5CHeli9BurstTyreEhb", '1', "II", 16, 0xC60}, // CHeli::BurstTyre(unsigned char, bool)
        {"_ZN5CHeli20SetupDamageAfterLoadEv", 'V', "", 16, 0xC60}, // CHeli::SetupDamageAfterLoad()
        {"_ZN13CMonsterTruck18SetUpWheelColModelEP9CColModel", '1', "P", 16, 0xBE0}, // CMonsterTruck::SetUpWheelColModel(CColModel*)
        {"_ZN13CMonsterTruck9BurstTyreEhb", '1', "II", 16, 0xBE0}, // CMonsterTruck::BurstTyre(unsigned char, bool)
        {"_ZN6CPlane18SetUpWheelColModelEP9CColModel", '1', "P", 16, 0xC68}, // CPlane::SetUpWheelColModel(CColModel*)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_2,
        "_ZN6CPlane9BurstTyreEhb",
        "_ZN9CQuadBike15GetRideAnimDataEv",
        "_ZN6CTrain12UpdateTrainsEv",
        "_ZN6CTrain13OpenTrainDoorEf",
        "_ZN6CTrain12AddPassengerEP4CPed",
        "_ZN6CTrain15RemovePassengerEP4CPed") {
    static const Entry kTable[] = {
        {"_ZN6CPlane9BurstTyreEhb", '1', "II", 16, 0xC68}, // CPlane::BurstTyre(unsigned char, bool)
        {"_ZN9CQuadBike15GetRideAnimDataEv", 'P', "", 16, 0xC00}, // CQuadBike::GetRideAnimData()
        {"_ZN6CTrain12UpdateTrainsEv", 'V', "", 17, 0x8B8}, // CTrain::UpdateTrains()
        {"_ZN6CTrain13OpenTrainDoorEf", 'V', "F", 16, 0x8B8}, // CTrain::OpenTrainDoor(float)
        {"_ZN6CTrain12AddPassengerEP4CPed", 'V', "P", 16, 0x8B8}, // CTrain::AddPassenger(CPed*)
        {"_ZN6CTrain15RemovePassengerEP4CPed", 'V', "P", 16, 0x8B8}, // CTrain::RemovePassenger(CPed*)
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_1,
        "_ZN6CTrain22IsRoomForPedToLeaveCarEjP7CVector") {
    static const Entry kTable[] = {
        {"_ZN6CTrain22IsRoomForPedToLeaveCarEjP7CVector", '1', "IP", 16, 0x8B8}, // CTrain::IsRoomForPedToLeaveCar(unsigned int, CVector*),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_2,
        "_ZN6CTrain19FindSideStationIsOnEv") {
    static const Entry kTable[] = {
        {"_ZN6CTrain19FindSideStationIsOnEv", '1', "", 16, 0x8B8}, // CTrain::FindSideStationIsOn(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_3,
        "_ZN13CMonsterTruckD1Ev") {
    static const Entry kTable[] = {
        {"_ZN13CMonsterTruckD1Ev", 'V', "", 4, 0xBE0}, // CMonsterTruck::~CMonsterTruck(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_4,
        "_ZN13CMonsterTruckD2Ev") {
    static const Entry kTable[] = {
        {"_ZN13CMonsterTruckD2Ev", 'V', "", 4, 0xBE0}, // CMonsterTruck::~CMonsterTruck(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_5,
        "_ZN8CTrailerD1Ev") {
    static const Entry kTable[] = {
        {"_ZN8CTrailerD1Ev", 'V', "", 4, 0xC38}, // CTrailer::~CTrailer(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_subclasses_b_3_6,
        "_ZN8CTrailerD2Ev") {
    static const Entry kTable[] = {
        {"_ZN8CTrailerD2Ev", 'V', "", 4, 0xC38}, // CTrailer::~CTrailer(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_1,
        "_Z10CranesLoadPhj") {
    static const Entry kTable[] = {
        {"_Z10CranesLoadPhj", 'V', "PI", 1, 0x400}, // CranesLoad(unsigned char*, unsigned int),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_2,
        "_Z25ProcessTrainAnnouncementsv") {
    static const Entry kTable[] = {
        {"_Z25ProcessTrainAnnouncementsv", 'V', "", 1, 0x400}, // ProcessTrainAnnouncements(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_3,
        "_Z16PlayAnnouncementhh") {
    static const Entry kTable[] = {
        {"_Z16PlayAnnouncementhh", 'V', "II", 1, 0x400}, // PlayAnnouncement(unsigned char, unsigned char),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_4,
        "_Z14SetCompAlphaCBP10RpMaterialPv") {
    static const Entry kTable[] = {
        {"_Z14SetCompAlphaCBP10RpMaterialPv", 'P', "PP", 257, 0x400}, // SetCompAlphaCB(RpMaterial*, void*),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_5,
        "_ZN13CCarGenerator9SwitchOffEv") {
    static const Entry kTable[] = {
        {"_ZN13CCarGenerator9SwitchOffEv", 'V', "", 0, 0x400}, // CCarGenerator::SwitchOff(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_1_6,
        "_ZN7CCranes10InitCranesEv") {
    static const Entry kTable[] = {
        {"_ZN7CCranes10InitCranesEv", 'V', "", 1, 0x400}, // CCranes::InitCranes(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_2,
        "_ZN7CCranes12UpdateCranesEv",
        "_ZN7CCranes4SaveEPhPj",
        "_ZN7CCranes17IsThisCarPickedUpEffP8CVehicle",
        "_ZN7CCranes31IsThisCarBeingCarriedByAnyCraneEP8CVehicle",
        "_ZN7CCranes33IsThisCarBeingTargettedByAnyCraneEP8CVehicle",
        "_ZN13CRideAnimDataD1Ev") {
    static const Entry kTable[] = {
        {"_ZN7CCranes12UpdateCranesEv", 'V', "", 1, 0x400}, // CCranes::UpdateCranes()
        {"_ZN7CCranes4SaveEPhPj", 'V', "PP", 1, 0x400}, // CCranes::Save(unsigned char*, unsigned int*)
        {"_ZN7CCranes17IsThisCarPickedUpEffP8CVehicle", '1', "FFP", 1, 0x400}, // CCranes::IsThisCarPickedUp(float, float, CVehicle*)
        {"_ZN7CCranes31IsThisCarBeingCarriedByAnyCraneEP8CVehicle", '1', "P", 1, 0x400}, // CCranes::IsThisCarBeingCarriedByAnyCrane(CVehicle*)
        {"_ZN7CCranes33IsThisCarBeingTargettedByAnyCraneEP8CVehicle", '1', "P", 1, 0x400}, // CCranes::IsThisCarBeingTargettedByAnyCrane(CVehicle*)
        {"_ZN13CRideAnimDataD1Ev", 'V', "", 4, 0x100}, // CRideAnimData::~CRideAnimData()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_3,
        "_ZN13CRideAnimDataD2Ev",
        "_ZN13CRideAnimDataC1Ev",
        "_ZN13CRideAnimDataC2Ev",
        "_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv",
        "_ZN11CWaterLevel20RenderShipsOnHorizonEv",
        "_ZN22WaterCreatureManager_cD1Ev") {
    static const Entry kTable[] = {
        {"_ZN13CRideAnimDataD2Ev", 'V', "", 4, 0x100}, // CRideAnimData::~CRideAnimData()
        {"_ZN13CRideAnimDataC1Ev", 'V', "", 0, 0x100}, // CRideAnimData::CRideAnimData()
        {"_ZN13CRideAnimDataC2Ev", 'V', "", 0, 0x100}, // CRideAnimData::CRideAnimData()
        {"_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv", 'P', "", 0, 0x98}, // CVehicleScanner::GetClosestVehicleInRange() const
        {"_ZN11CWaterLevel20RenderShipsOnHorizonEv", 'V', "", 0, 0x400}, // CWaterLevel::RenderShipsOnHorizon()
        {"_ZN22WaterCreatureManager_cD1Ev", 'V', "", 4, 0x2438}, // WaterCreatureManager_c::~WaterCreatureManager_c()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_1,
        "_ZN22WaterCreatureManager_cD2Ev") {
    static const Entry kTable[] = {
        {"_ZN22WaterCreatureManager_cD2Ev", 'V', "", 4, 0x2438}, // WaterCreatureManager_c::~WaterCreatureManager_c(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_2,
        "_ZN22WaterCreatureManager_cC1Ev") {
    static const Entry kTable[] = {
        {"_ZN22WaterCreatureManager_cC1Ev", 'V', "", 512, 0x2438}, // WaterCreatureManager_c::WaterCreatureManager_c(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_3,
        "_ZN22WaterCreatureManager_cC2Ev") {
    static const Entry kTable[] = {
        {"_ZN22WaterCreatureManager_cC2Ev", 'V', "", 512, 0x2438}, // WaterCreatureManager_c::WaterCreatureManager_c(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_4,
        "_ZN13cTransmissionC2Ev") {
    static const Entry kTable[] = {
        {"_ZN13cTransmissionC2Ev", 'V', "", 0, 0x400}, // cTransmission::cTransmission(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_5,
        "_Z24GetCurrentAtomicObjectCBP8RwObjectPv") {
    static const Entry kTable[] = {
        {"_Z24GetCurrentAtomicObjectCBP8RwObjectPv", 'P', "PP", 257, 0x400}, // GetCurrentAtomicObjectCB(RwObject*, void*),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_4_6,
        "_ZN20CSpecialPlateHandler4InitEv") {
    static const Entry kTable[] = {
        {"_ZN20CSpecialPlateHandler4InitEv", 'V', "", 0, 0xF4}, // CSpecialPlateHandler::Init(),
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_5,
        "_ZN17CVehicleAnimGroup24ComputeCriticalBlendTimeEi",
        "_ZN16cHandlingDataMgrC1Ev",
        "_ZN16cHandlingDataMgrC2Ev",
        "_ZN15WaterCreature_cC1Ev",
        "_ZN15WaterCreature_cC2Ev",
        "_ZN15WaterCreature_cD1Ev") {
    static const Entry kTable[] = {
        {"_ZN17CVehicleAnimGroup24ComputeCriticalBlendTimeEi", 'F', "I", 0, 0x94}, // CVehicleAnimGroup::ComputeCriticalBlendTime(int)
        {"_ZN16cHandlingDataMgrC1Ev", 'V', "", 0, 0xC624}, // cHandlingDataMgr::cHandlingDataMgr()
        {"_ZN16cHandlingDataMgrC2Ev", 'V', "", 0, 0xC624}, // cHandlingDataMgr::cHandlingDataMgr()
        {"_ZN15WaterCreature_cC1Ev", 'V', "", 0, 0x48}, // WaterCreature_c::WaterCreature_c()
        {"_ZN15WaterCreature_cC2Ev", 'V', "", 0, 0x48}, // WaterCreature_c::WaterCreature_c()
        {"_ZN15WaterCreature_cD1Ev", 'V', "", 4, 0x48}, // WaterCreature_c::~WaterCreature_c()
    };
    runTable(c, kTable);
}

DT_TEST(vehicle2, vehicle2_misc_6,
        "_ZN15WaterCreature_cD2Ev") {
    static const Entry kTable[] = {
        {"_ZN15WaterCreature_cD2Ev", 'V', "", 4, 0x48}, // WaterCreature_c::~WaterCreature_c()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_1,
        "_ZN14CAEAudioEntity16UpdateParametersEP8CAESounds",
        "_ZN14CAEAudioEntityD2Ev",
        "_ZN18CAEFireAudioEntity10InitialiseEP10FxSystem_c",
        "_ZN8CAESound31GetLifespanTiedToPhysicalEntityEv",
        "_ZN8CAESound17GetRequestUpdatesEv",
        "_ZN8CAESound16GetUncancellableEv") {
    static const Entry kTable[] = {
        {"_ZN14CAEAudioEntity16UpdateParametersEP8CAESounds", 'V', "PI", 0, 0x90}, // CAEAudioEntity::UpdateParameters(CAESound*, short)
        {"_ZN14CAEAudioEntityD2Ev", 'V', "", 4, 0x90}, // CAEAudioEntity::~CAEAudioEntity()
        {"_ZN18CAEFireAudioEntity10InitialiseEP10FxSystem_c", 'V', "P", 0, 0xA8}, // CAEFireAudioEntity::Initialise(FxSystem_c*)
        {"_ZN8CAESound31GetLifespanTiedToPhysicalEntityEv", '2', "", 0, 0x80}, // CAESound::GetLifespanTiedToPhysicalEntity()
        {"_ZN8CAESound17GetRequestUpdatesEv", '2', "", 0, 0x80}, // CAESound::GetRequestUpdates()
        {"_ZN8CAESound16GetUncancellableEv", '2', "", 0, 0x80}, // CAESound::GetUncancellable()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_2,
        "_ZN8CAESound11GetFrontEndEv",
        "_ZN8CAESound13GetUnpausableEv",
        "_ZN8CAESound17GetPlayPhysicallyEv",
        "_ZN8CAESound18GetStartPercentageEv",
        "_ZN8CAESound16GetMusicMasteredEv",
        "_ZN8CAESound13GetUnduckableEv") {
    static const Entry kTable[] = {
        {"_ZN8CAESound11GetFrontEndEv", '2', "", 0, 0x80}, // CAESound::GetFrontEnd()
        {"_ZN8CAESound13GetUnpausableEv", '2', "", 0, 0x80}, // CAESound::GetUnpausable()
        {"_ZN8CAESound17GetPlayPhysicallyEv", '2', "", 0, 0x80}, // CAESound::GetPlayPhysically()
        {"_ZN8CAESound18GetStartPercentageEv", '2', "", 0, 0x80}, // CAESound::GetStartPercentage()
        {"_ZN8CAESound16GetMusicMasteredEv", '2', "", 0, 0x80}, // CAESound::GetMusicMastered()
        {"_ZN8CAESound13GetUnduckableEv", '2', "", 0, 0x80}, // CAESound::GetUnduckable()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_3,
        "_ZN8CAESound17GetUncompressableEv",
        "_ZN8CAESound12GetRolledOffEv",
        "_ZN8CAESound16GetSmoothDuckingEv",
        "_ZN8CAESound14GetForcedFrontEv",
        "_ZN8CAESound15UpdateFrequencyEv",
        "_ZN8CAESound24SetIndividualEnvironmentEtt") {
    static const Entry kTable[] = {
        {"_ZN8CAESound17GetUncompressableEv", '2', "", 0, 0x80}, // CAESound::GetUncompressable()
        {"_ZN8CAESound12GetRolledOffEv", '2', "", 0, 0x80}, // CAESound::GetRolledOff()
        {"_ZN8CAESound16GetSmoothDuckingEv", '2', "", 0, 0x80}, // CAESound::GetSmoothDucking()
        {"_ZN8CAESound14GetForcedFrontEv", '2', "", 0, 0x80}, // CAESound::GetForcedFront()
        {"_ZN8CAESound15UpdateFrequencyEv", 'V', "", 0, 0x80}, // CAESound::UpdateFrequency()
        {"_ZN8CAESound24SetIndividualEnvironmentEtt", 'V', "II", 0, 0x80}, // CAESound::SetIndividualEnvironment(unsigned short, unsigned short)
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_4,
        "_ZN15CAESoundManager13PauseManuallyEh",
        "_ZN22CAETwinLoopSoundEntity17IsTwinLoopPlayingEv",
        "_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss",
        "_ZN25CAEWaterCannonAudioEntity13AddAudioEventEiR7CVector",
        "_ZN25CAEWaterCannonAudioEntity16StaticInitialiseEv",
        "_ZN25CAEWaterCannonAudioEntity13SetSplashInfoE7CVectorf") {
    static const Entry kTable[] = {
        {"_ZN15CAESoundManager13PauseManuallyEh", 'V', "I", 64, 0x9AE0}, // CAESoundManager::PauseManually(unsigned char)
        {"_ZN22CAETwinLoopSoundEntity17IsTwinLoopPlayingEv", '1', "", 0, 0xC8}, // CAETwinLoopSoundEntity::IsTwinLoopPlaying()
        {"_ZN22CAETwinLoopSoundEntity10InitialiseEsssP14CAEAudioEntityttss", 'V', "IIIPIIII", 0, 0xC8}, // CAETwinLoopSoundEntity::Initialise(short, short, short, CAEAudioEntity*, unsigned short, unsigned short, short, short)
        {"_ZN25CAEWaterCannonAudioEntity13AddAudioEventEiR7CVector", 'V', "IP", 0, 0xC8}, // CAEWaterCannonAudioEntity::AddAudioEvent(int, CVector&)
        {"_ZN25CAEWaterCannonAudioEntity16StaticInitialiseEv", 'V', "", 1, 0xC8}, // CAEWaterCannonAudioEntity::StaticInitialise()
        {"_ZN25CAEWaterCannonAudioEntity13SetSplashInfoE7CVectorf", 'V', "VF", 0, 0xC8}, // CAEWaterCannonAudioEntity::SetSplashInfo(CVector, float)
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_5,
        "_ZN9OALSource9SetStreamEv",
        "_ZN26CAEGlobalWeaponAudioEntity16UpdateParametersEP8CAESounds",
        "_ZN8CAESound14UpdatePlayTimeEsss",
        "_ZN15CAESoundManager35GetVirtualChannelForPhysicalChannelEs",
        "_ZN25CAEWaterCannonAudioEntity16UpdateParametersEP8CAESounds",
        "_ZN8CAESoundC1EssP14CAEAudioEntity7CVectorffffhtf") {
    static const Entry kTable[] = {
        {"_ZN9OALSource9SetStreamEv", 'V', "", 0, 0x40}, // OALSource::SetStream()
        {"_ZN26CAEGlobalWeaponAudioEntity16UpdateParametersEP8CAESounds", 'V', "PI", 0, 0xC8}, // CAEGlobalWeaponAudioEntity::UpdateParameters(CAESound*, short)
        {"_ZN8CAESound14UpdatePlayTimeEsss", 'V', "III", 0, 0x80}, // CAESound::UpdatePlayTime(short, short, short)
        {"_ZN15CAESoundManager35GetVirtualChannelForPhysicalChannelEs", '2', "I", 66, 0x9AE0}, // CAESoundManager::GetVirtualChannelForPhysicalChannel(short)
        {"_ZN25CAEWaterCannonAudioEntity16UpdateParametersEP8CAESounds", 'V', "PI", 0, 0xC8}, // CAEWaterCannonAudioEntity::UpdateParameters(CAESound*, short)
        {"_ZN8CAESoundC1EssP14CAEAudioEntity7CVectorffffhtf", 'V', "IIPVFFFFIIF", 0, 0x80}, // CAESound::CAESound(short, short, CAEAudioEntity*, CVector, float, float, float, float, unsigned char, unsigned short, float)
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_6,
        "_ZN8CAESoundC2EssP14CAEAudioEntity7CVectorffffhtf",
        "_ZN8CAESoundD1Ev",
        "_ZN8CAESoundD2Ev",
        "_ZN22CAETwinLoopSoundEntityC1EsssP14CAEAudioEntityttss",
        "_ZN22CAETwinLoopSoundEntityC2EsssP14CAEAudioEntityttss",
        "_ZN22CAETwinLoopSoundEntityD1Ev") {
    static const Entry kTable[] = {
        {"_ZN8CAESoundC2EssP14CAEAudioEntity7CVectorffffhtf", 'V', "IIPVFFFFIIF", 0, 0x80}, // CAESound::CAESound(short, short, CAEAudioEntity*, CVector, float, float, float, float, unsigned char, unsigned short, float)
        {"_ZN8CAESoundD1Ev", 'V', "", 4, 0x80}, // CAESound::~CAESound()
        {"_ZN8CAESoundD2Ev", 'V', "", 4, 0x80}, // CAESound::~CAESound()
        {"_ZN22CAETwinLoopSoundEntityC1EsssP14CAEAudioEntityttss", 'V', "IIIPIIII", 128, 0xC8}, // CAETwinLoopSoundEntity::CAETwinLoopSoundEntity(short, short, short, CAEAudioEntity*, unsigned short, unsigned short, short, short)
        {"_ZN22CAETwinLoopSoundEntityC2EsssP14CAEAudioEntityttss", 'V', "IIIPIIII", 128, 0xC8}, // CAETwinLoopSoundEntity::CAETwinLoopSoundEntity(short, short, short, CAEAudioEntity*, unsigned short, unsigned short, short, short)
        {"_ZN22CAETwinLoopSoundEntityD1Ev", 'V', "", 4, 0xC8}, // CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_sound_entities_7,
        "_ZN22CAETwinLoopSoundEntityD2Ev",
        "_ZN15CAESoundManagerD2Ev") {
    static const Entry kTable[] = {
        {"_ZN22CAETwinLoopSoundEntityD2Ev", 'V', "", 4, 0xC8}, // CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity()
        {"_ZN15CAESoundManagerD2Ev", 'V', "", 68, 0x9AE0}, // CAESoundManager::~CAESoundManager()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_1,
        "_ZN17CAEPedAudioEntity12PlayWindRushEff",
        "_ZN17CAEPedAudioEntity10InitialiseEP7CEntity",
        "_ZN23CAEPedSpeechAudioEntity17GetAllocatedVoiceEv",
        "_ZN23CAEPedSpeechAudioEntity19GetSexForSpecialPedEj",
        "_ZN23CAEPedSpeechAudioEntity28IsGlobalContextUberImportantEs",
        "_ZN23CAEPedSpeechAudioEntity15EnablePedSpeechEv") {
    static const Entry kTable[] = {
        {"_ZN17CAEPedAudioEntity12PlayWindRushEff", 'V', "FF", 0, 0x1A8}, // CAEPedAudioEntity::PlayWindRush(float, float)
        {"_ZN17CAEPedAudioEntity10InitialiseEP7CEntity", 'V', "P", 0, 0x1A8}, // CAEPedAudioEntity::Initialise(CEntity*)
        {"_ZN23CAEPedSpeechAudioEntity17GetAllocatedVoiceEv", '2', "", 0, 0x130}, // CAEPedSpeechAudioEntity::GetAllocatedVoice()
        {"_ZN23CAEPedSpeechAudioEntity19GetSexForSpecialPedEj", '1', "I", 0, 0x130}, // CAEPedSpeechAudioEntity::GetSexForSpecialPed(unsigned int)
        {"_ZN23CAEPedSpeechAudioEntity28IsGlobalContextUberImportantEs", '1', "I", 0, 0x130}, // CAEPedSpeechAudioEntity::IsGlobalContextUberImportant(short)
        {"_ZN23CAEPedSpeechAudioEntity15EnablePedSpeechEv", 'V', "", 0, 0x130}, // CAEPedSpeechAudioEntity::EnablePedSpeech()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_1,
        "_ZN23CAEPedSpeechAudioEntity30EnablePedSpeechForScriptSpeechEv") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntity30EnablePedSpeechForScriptSpeechEv", 'V', "", 0, 0x130}, // CAEPedSpeechAudioEntity::EnablePedSpeechForScriptSpeech(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_2,
        "_ZN23CAEPedSpeechAudioEntity13GetPedTalkingEv") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntity13GetPedTalkingEv", '1', "", 0, 0x130}, // CAEPedSpeechAudioEntity::GetPedTalking(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_3,
        "_ZN23CAEPedSpeechAudioEntity10GetPedTypeEv") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntity10GetPedTypeEv", '2', "", 0, 0x130}, // CAEPedSpeechAudioEntity::GetPedType(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_4,
        "_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv", '1', "", 0, 0x130}, // CAEPedSpeechAudioEntity::IsPedFemaleForAudio(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_5,
        "_ZN23CAEPedSpeechAudioEntityC1Ev") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntityC1Ev", 'V', "", 128, 0x130}, // CAEPedSpeechAudioEntity::CAEPedSpeechAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_2_6,
        "_ZN23CAEPedSpeechAudioEntityC2Ev") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntityC2Ev", 'V', "", 128, 0x130}, // CAEPedSpeechAudioEntity::CAEPedSpeechAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_1,
        "_ZN27CAEPedlessSpeechAudioEntity17AddScriptSayEventEiihhh") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntity17AddScriptSayEventEiihhh", 'V', "IIIII", 0, 0x160}, // CAEPedlessSpeechAudioEntity::AddScriptSayEvent(int, int, unsigned char, unsigned char, unsigned char),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_2,
        "_ZN27CAEPedlessSpeechAudioEntity17GetAllocatedVoiceEv") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntity17GetAllocatedVoiceEv", '2', "", 0, 0x160}, // CAEPedlessSpeechAudioEntity::GetAllocatedVoice(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_3,
        "_ZN27CAEPedlessSpeechAudioEntity21WillPedChatAboutTopicEs") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntity21WillPedChatAboutTopicEs", '1', "I", 0, 0x160}, // CAEPedlessSpeechAudioEntity::WillPedChatAboutTopic(short),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_4,
        "_ZN27CAEPedlessSpeechAudioEntity10GetPedTypeEv") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntity10GetPedTypeEv", '2', "", 0, 0x160}, // CAEPedlessSpeechAudioEntity::GetPedType(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_5,
        "_ZN27CAEPedlessSpeechAudioEntity19IsPedFemaleForAudioEv") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntity19IsPedFemaleForAudioEv", '1', "", 0, 0x160}, // CAEPedlessSpeechAudioEntity::IsPedFemaleForAudio(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_3_6,
        "_ZN27CAEPedlessSpeechAudioEntityC1Ev") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntityC1Ev", 'V', "", 128, 0x160}, // CAEPedlessSpeechAudioEntity::CAEPedlessSpeechAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_1,
        "_ZN27CAEPedlessSpeechAudioEntityC2Ev") {
    static const Entry kTable[] = {
        {"_ZN27CAEPedlessSpeechAudioEntityC2Ev", 'V', "", 128, 0x160}, // CAEPedlessSpeechAudioEntity::CAEPedlessSpeechAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_2,
        "_ZN20CAEScriptAudioEntity13AddAudioEventEi") {
    static const Entry kTable[] = {
        {"_ZN20CAEScriptAudioEntity13AddAudioEventEi", 'V', "I", 0, 0x2A8}, // CAEScriptAudioEntity::AddAudioEvent(int),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_3,
        "_ZN21CAEVehicleAudioEntity13StaticServiceEv") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity13StaticServiceEv", 'V', "", 1, 0x310}, // CAEVehicleAudioEntity::StaticService(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_4,
        "_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainEngineER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity24ProcessPlayerTrainEngineER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerTrainEngine(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_5,
        "_ZN21CAEVehicleAudioEntity20ProcessPlayerRCPlaneER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity20ProcessPlayerRCPlaneER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerRCPlane(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_4_6,
        "_ZN21CAEVehicleAudioEntity19ProcessPlayerRCHeliER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity19ProcessPlayerRCHeliER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerRCHeli(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_1,
        "_ZN21CAEVehicleAudioEntity18ProcessPlayerRCCarER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity18ProcessPlayerRCCarER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerRCCar(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_2,
        "_ZN21CAEVehicleAudioEntity23ProcessPlayerHovercraftER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity23ProcessPlayerHovercraftER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerHovercraft(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_3,
        "_ZN21CAEVehicleAudioEntity21ProcessPlayerGolfCartER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity21ProcessPlayerGolfCartER14cVehicleParams", 'V', "P", 0, 0x310}, // CAEVehicleAudioEntity::ProcessPlayerGolfCart(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_4,
        "_ZN21CAEVehicleAudioEntity16EnableHelicoptorEv") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity16EnableHelicoptorEv", 'V', "", 0, 0x310}, // CAEVehicleAudioEntity::EnableHelicoptor(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_5,
        "_ZN21CAEVehicleAudioEntity17DisableHelicoptorEv") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity17DisableHelicoptorEv", 'V', "", 0, 0x310}, // CAEVehicleAudioEntity::DisableHelicoptor(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_5_6,
        "_ZN21CAEVehicleAudioEntity23IsAccInhibitedBackwardsER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity23IsAccInhibitedBackwardsER14cVehicleParams", '1', "P", 256, 0x310}, // CAEVehicleAudioEntity::IsAccInhibitedBackwards(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_1,
        "_ZN21CAEVehicleAudioEntity25IsAccInhibitedForLowSpeedER14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity25IsAccInhibitedForLowSpeedER14cVehicleParams", '1', "P", 256, 0x310}, // CAEVehicleAudioEntity::IsAccInhibitedForLowSpeed(cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_2,
        "_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv", '2', "", 0, 0x310}, // CAEVehicleAudioEntity::GetVehicleTypeForAudio(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_3,
        "_ZN23CAECollisionAudioEntity28AddCollisionSoundIDToHistoryEhs") {
    static const Entry kTable[] = {
        {"_ZN23CAECollisionAudioEntity28AddCollisionSoundIDToHistoryEhs", 'V', "II", 2, 0x27A0}, // CAECollisionAudioEntity::AddCollisionSoundIDToHistory(unsigned char, short),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_4,
        "_ZN23CAECollisionAudioEntity23GetCollisionSoundStatusEP7CEntityS1_hhPi") {
    static const Entry kTable[] = {
        {"_ZN23CAECollisionAudioEntity23GetCollisionSoundStatusEP7CEntityS1_hhPi", '1', "PPIIP", 256, 0x27A0}, // CAECollisionAudioEntity::GetCollisionSoundStatus(CEntity*, CEntity*, unsigned char, unsigned char, int*),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_5,
        "_ZN23CAEPedSpeechAudioEntity16GetNextMoodToUseEs") {
    static const Entry kTable[] = {
        {"_ZN23CAEPedSpeechAudioEntity16GetNextMoodToUseEs", '2', "I", 0, 0x130}, // CAEPedSpeechAudioEntity::GetNextMoodToUse(short),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_6_6,
        "_ZN20CAEScriptAudioEntity20GetMissionAudioEventEh") {
    static const Entry kTable[] = {
        {"_ZN20CAEScriptAudioEntity20GetMissionAudioEventEh", '4', "I", 2, 0x2A8}, // CAEScriptAudioEntity::GetMissionAudioEvent(unsigned char),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_7_1,
        "_ZN20CAEScriptAudioEntity23SetMissionAudioPositionEhR7CVector") {
    static const Entry kTable[] = {
        {"_ZN20CAEScriptAudioEntity23SetMissionAudioPositionEhR7CVector", 'V', "IP", 258, 0x2A8}, // CAEScriptAudioEntity::SetMissionAudioPosition(unsigned char, CVector&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_7_2,
        "_ZN21CAEVehicleAudioEntity13GetSirenStateEPhS0_R14cVehicleParams") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntity13GetSirenStateEPhS0_R14cVehicleParams", 'V', "PPP", 256, 0x310}, // CAEVehicleAudioEntity::GetSirenState(unsigned char*, unsigned char*, cVehicleParams&),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_7_3,
        "_ZN21CAEVehicleAudioEntityC1Ev") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntityC1Ev", 'V', "", 128, 0x310}, // CAEVehicleAudioEntity::CAEVehicleAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_ped_vehicle_entities_7_4,
        "_ZN21CAEVehicleAudioEntityC2Ev") {
    static const Entry kTable[] = {
        {"_ZN21CAEVehicleAudioEntityC2Ev", 'V', "", 128, 0x310}, // CAEVehicleAudioEntity::CAEVehicleAudioEntity(),
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_tracks_engine,
        "_ZN23CAEAmbienceTrackManager31PlaySpecialMissionAmbienceTrackEi",
        "_ZN23CAEAmbienceTrackManager21IsAmbienceTrackActiveEv",
        "_ZN23CAEAmbienceTrackManager21IsAmbienceRadioActiveEv",
        "_ZN23CAEAmbienceTrackManager5ResetEv",
        "_ZN23CAEAmbienceTrackManager17StopAmbienceTrackEv",
        "_ZN23CAEAmbienceTrackManager10InitialiseEi",
        "_ZN23CAECutsceneTrackManager10PauseTrackEh",
        "_ZN23CAECutsceneTrackManager26PlayPreloadedCutsceneTrackEv",
        "_ZN23CAECutsceneTrackManager21IsCutsceneTrackActiveEv",
        "_ZN23CAECutsceneTrackManager17StopCutsceneTrackEv",
        "_ZN23CAECutsceneTrackManager10InitialiseEi",
        "_ZN20CAERadioTrackManager23SetRadioAutoRetuneOnOffEh",
        "_ZN20CAERadioTrackManager25HasRadioRetuneJustStartedEv",
        "_ZN20CAERadioTrackManager26GetRadioStationListenTimesEv",
        "_ZN20CAERadioTrackManager24InitialiseRadioStationIDEa",
        "_ZN20CAERadioTrackManager9IsRadioOnEv",
        "_ZN12CAudioEngine21PlayRadioAnnouncementEj",
        "_ZN23CAEAmbienceTrackManager22GetAmbienceTrackStatusEv",
        "_ZN23CAECutsceneTrackManager22GetCutsceneTrackStatusEv") {
    static const Entry kTable[] = {
        {"_ZN23CAEAmbienceTrackManager31PlaySpecialMissionAmbienceTrackEi", 'V', "I", 0, 0x38}, // CAEAmbienceTrackManager::PlaySpecialMissionAmbienceTrack(int)
        {"_ZN23CAEAmbienceTrackManager21IsAmbienceTrackActiveEv", '1', "", 0, 0x38}, // CAEAmbienceTrackManager::IsAmbienceTrackActive()
        {"_ZN23CAEAmbienceTrackManager21IsAmbienceRadioActiveEv", '1', "", 0, 0x38}, // CAEAmbienceTrackManager::IsAmbienceRadioActive()
        {"_ZN23CAEAmbienceTrackManager5ResetEv", 'V', "", 0, 0x38}, // CAEAmbienceTrackManager::Reset()
        {"_ZN23CAEAmbienceTrackManager17StopAmbienceTrackEv", 'V', "", 0, 0x38}, // CAEAmbienceTrackManager::StopAmbienceTrack()
        {"_ZN23CAEAmbienceTrackManager10InitialiseEi", '1', "I", 0, 0x38}, // CAEAmbienceTrackManager::Initialise(int)
        {"_ZN23CAECutsceneTrackManager10PauseTrackEh", 'V', "I", 0, 0x34}, // CAECutsceneTrackManager::PauseTrack(unsigned char)
        {"_ZN23CAECutsceneTrackManager26PlayPreloadedCutsceneTrackEv", 'V', "", 0, 0x34}, // CAECutsceneTrackManager::PlayPreloadedCutsceneTrack()
        {"_ZN23CAECutsceneTrackManager21IsCutsceneTrackActiveEv", '1', "", 0, 0x34}, // CAECutsceneTrackManager::IsCutsceneTrackActive()
        {"_ZN23CAECutsceneTrackManager17StopCutsceneTrackEv", 'V', "", 0, 0x34}, // CAECutsceneTrackManager::StopCutsceneTrack()
        {"_ZN23CAECutsceneTrackManager10InitialiseEi", '1', "I", 0, 0x34}, // CAECutsceneTrackManager::Initialise(int)
        {"_ZN20CAERadioTrackManager23SetRadioAutoRetuneOnOffEh", 'V', "I", 0, 0x370}, // CAERadioTrackManager::SetRadioAutoRetuneOnOff(unsigned char)
        {"_ZN20CAERadioTrackManager25HasRadioRetuneJustStartedEv", '1', "", 0, 0x370}, // CAERadioTrackManager::HasRadioRetuneJustStarted()
        {"_ZN20CAERadioTrackManager26GetRadioStationListenTimesEv", 'P', "", 0, 0x370}, // CAERadioTrackManager::GetRadioStationListenTimes()
        {"_ZN20CAERadioTrackManager24InitialiseRadioStationIDEa", 'V', "I", 0, 0x370}, // CAERadioTrackManager::InitialiseRadioStationID(signed char)
        {"_ZN20CAERadioTrackManager9IsRadioOnEv", '1', "", 0, 0x370}, // CAERadioTrackManager::IsRadioOn()
        {"_ZN12CAudioEngine21PlayRadioAnnouncementEj", 'V', "I", 0, 0x400}, // CAudioEngine::PlayRadioAnnouncement(unsigned int)
        {"_ZN23CAEAmbienceTrackManager22GetAmbienceTrackStatusEv", '1', "", 0, 0x38}, // CAEAmbienceTrackManager::GetAmbienceTrackStatus()
        {"_ZN23CAECutsceneTrackManager22GetCutsceneTrackStatusEv", '1', "", 0, 0x34}, // CAECutsceneTrackManager::GetCutsceneTrackStatus()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_1,
        "_ZN15CAEAudioChannel12UpdateStatusEv",
        "_ZN15CAEAudioChannel9GetVolumeEv",
        "_ZN15CAEAudioChannel20SetOriginalFrequencyEj",
        "_ZN15CAEAudioChannelC2Etjt",
        "_ZN16CAEAudioHardware23UpdateReverbEnvironmentEv",
        "_ZN16CAEAudioHardware33GetActualNumberOfHardwareChannelsEv") {
    static const Entry kTable[] = {
        {"_ZN15CAEAudioChannel12UpdateStatusEv", 'V', "", 0, 0x38}, // CAEAudioChannel::UpdateStatus()
        {"_ZN15CAEAudioChannel9GetVolumeEv", 'F', "", 0, 0x38}, // CAEAudioChannel::GetVolume()
        {"_ZN15CAEAudioChannel20SetOriginalFrequencyEj", 'V', "I", 0, 0x38}, // CAEAudioChannel::SetOriginalFrequency(unsigned int)
        {"_ZN15CAEAudioChannelC2Etjt", 'V', "III", 0, 0x38}, // CAEAudioChannel::CAEAudioChannel(unsigned short, unsigned int, unsigned short)
        {"_ZN16CAEAudioHardware23UpdateReverbEnvironmentEv", 'V', "", 0, 0xD98}, // CAEAudioHardware::UpdateReverbEnvironment()
        {"_ZN16CAEAudioHardware33GetActualNumberOfHardwareChannelsEv", '4', "", 0, 0xD98}, // CAEAudioHardware::GetActualNumberOfHardwareChannels()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_2,
        "_ZN16CAEAudioHardware23GetNumAvailableChannelsEv",
        "_ZN16CAEAudioHardware20EnableEffectsLoadingEv",
        "_ZN16CAEAudioHardware27SetMusicMasterScalingFactorEf",
        "_ZN16CAEAudioHardware29SetEffectsMasterScalingFactorEf",
        "_ZN16CAEAudioHardware26SetMusicFaderScalingFactorEf",
        "_ZN16CAEAudioHardware28SetEffectsFaderScalingFactorEf") {
    static const Entry kTable[] = {
        {"_ZN16CAEAudioHardware23GetNumAvailableChannelsEv", '2', "", 0, 0xD98}, // CAEAudioHardware::GetNumAvailableChannels()
        {"_ZN16CAEAudioHardware20EnableEffectsLoadingEv", 'V', "", 0, 0xD98}, // CAEAudioHardware::EnableEffectsLoading()
        {"_ZN16CAEAudioHardware27SetMusicMasterScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetMusicMasterScalingFactor(float)
        {"_ZN16CAEAudioHardware29SetEffectsMasterScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetEffectsMasterScalingFactor(float)
        {"_ZN16CAEAudioHardware26SetMusicFaderScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetMusicFaderScalingFactor(float)
        {"_ZN16CAEAudioHardware28SetEffectsFaderScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetEffectsFaderScalingFactor(float)
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_3,
        "_ZN16CAEAudioHardware29GetEffectsMasterScalingFactorEv",
        "_ZN16CAEAudioHardware27GetMusicMasterScalingFactorEv",
        "_ZN16CAEAudioHardware28GetEffectsFaderScalingFactorEv",
        "_ZN16CAEAudioHardware27SetStreamFaderScalingFactorEf",
        "_ZN16CAEAudioHardware30SetNonStreamFaderScalingFactorEf",
        "_ZN16CAEAudioHardware18IsStreamingFromDVDEv") {
    static const Entry kTable[] = {
        {"_ZN16CAEAudioHardware29GetEffectsMasterScalingFactorEv", 'F', "", 0, 0xD98}, // CAEAudioHardware::GetEffectsMasterScalingFactor()
        {"_ZN16CAEAudioHardware27GetMusicMasterScalingFactorEv", 'F', "", 0, 0xD98}, // CAEAudioHardware::GetMusicMasterScalingFactor()
        {"_ZN16CAEAudioHardware28GetEffectsFaderScalingFactorEv", 'F', "", 0, 0xD98}, // CAEAudioHardware::GetEffectsFaderScalingFactor()
        {"_ZN16CAEAudioHardware27SetStreamFaderScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetStreamFaderScalingFactor(float)
        {"_ZN16CAEAudioHardware30SetNonStreamFaderScalingFactorEf", 'V', "F", 0, 0xD98}, // CAEAudioHardware::SetNonStreamFaderScalingFactor(float)
        {"_ZN16CAEAudioHardware18IsStreamingFromDVDEv", '1', "", 0, 0xD98}, // CAEAudioHardware::IsStreamingFromDVD()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_4,
        "_ZN16CAEAudioHardware17GetDVDDriveLetterEv",
        "_ZN16CAEAudioHardware8CheckDVDEv",
        "_ZN16CAEAudioHardware21DisableEffectsLoadingEv",
        "_ZN16CAEStaticChannelC1Etjt",
        "_ZN16CAEStaticChannelC2Etjt",
        "_ZN19CAEStreamingChannel17InitialiseSilenceEv") {
    static const Entry kTable[] = {
        {"_ZN16CAEAudioHardware17GetDVDDriveLetterEv", '1', "", 0, 0xD98}, // CAEAudioHardware::GetDVDDriveLetter()
        {"_ZN16CAEAudioHardware8CheckDVDEv", '1', "", 0, 0xD98}, // CAEAudioHardware::CheckDVD()
        {"_ZN16CAEAudioHardware21DisableEffectsLoadingEv", 'V', "", 0, 0xD98}, // CAEAudioHardware::DisableEffectsLoading()
        {"_ZN16CAEStaticChannelC1Etjt", 'V', "III", 0, 0x68}, // CAEStaticChannel::CAEStaticChannel(unsigned short, unsigned int, unsigned short)
        {"_ZN16CAEStaticChannelC2Etjt", 'V', "III", 0, 0x68}, // CAEStaticChannel::CAEStaticChannel(unsigned short, unsigned int, unsigned short)
        {"_ZN19CAEStreamingChannel17InitialiseSilenceEv", 'V', "", 0, 0x24090}, // CAEStreamingChannel::InitialiseSilence()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_5,
        "_ZN19CAEStreamingChannel9SetBassEQEaf",
        "_ZN19CAEStreamingChannel13SynchPlaybackEv",
        "_ZN19CAEStreamingChannel14IsSoundPlayingEv",
        "_ZN19CAEStreamingChannelC1Et",
        "_ZN19CAEStreamingChannelC2Et",
        "_ZN16CAEAudioHardware30RequestVirtualChannelSoundInfoEttt") {
    static const Entry kTable[] = {
        {"_ZN19CAEStreamingChannel9SetBassEQEaf", 'V', "IF", 0, 0x24090}, // CAEStreamingChannel::SetBassEQ(signed char, float)
        {"_ZN19CAEStreamingChannel13SynchPlaybackEv", 'V', "", 0, 0x24090}, // CAEStreamingChannel::SynchPlayback()
        {"_ZN19CAEStreamingChannel14IsSoundPlayingEv", '1', "", 0, 0x24090}, // CAEStreamingChannel::IsSoundPlaying()
        {"_ZN19CAEStreamingChannelC1Et", 'V', "I", 0, 0x24090}, // CAEStreamingChannel::CAEStreamingChannel(unsigned short)
        {"_ZN19CAEStreamingChannelC2Et", 'V', "I", 0, 0x24090}, // CAEStreamingChannel::CAEStreamingChannel(unsigned short)
        {"_ZN16CAEAudioHardware30RequestVirtualChannelSoundInfoEttt", 'V', "III", 2, 0xD98}, // CAEAudioHardware::RequestVirtualChannelSoundInfo(unsigned short, unsigned short, unsigned short)
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_hardware_channels_6,
        "_ZN16CAEAudioHardware16SetChannelVolumeEstfh",
        "_ZN16CAEAudioHardware32SetChannelFrequencyScalingFactorEstf",
        "_ZN16CAEAudioHardware15SetChannelFlagsEsts",
        "_ZN16CAEAudioHardwareD2Ev",
        "_ZN16CAEStaticChannelD1Ev",
        "_ZN16CAEStaticChannelD2Ev") {
    static const Entry kTable[] = {
        {"_ZN16CAEAudioHardware16SetChannelVolumeEstfh", 'V', "IIFI", 2, 0xD98}, // CAEAudioHardware::SetChannelVolume(short, unsigned short, float, unsigned char)
        {"_ZN16CAEAudioHardware32SetChannelFrequencyScalingFactorEstf", 'V', "IIF", 2, 0xD98}, // CAEAudioHardware::SetChannelFrequencyScalingFactor(short, unsigned short, float)
        {"_ZN16CAEAudioHardware15SetChannelFlagsEsts", 'V', "III", 2, 0xD98}, // CAEAudioHardware::SetChannelFlags(short, unsigned short, short)
        {"_ZN16CAEAudioHardwareD2Ev", 'V', "", 4, 0xD98}, // CAEAudioHardware::~CAEAudioHardware()
        {"_ZN16CAEStaticChannelD1Ev", 'V', "", 4, 0x68}, // CAEStaticChannel::~CAEStaticChannel()
        {"_ZN16CAEStaticChannelD2Ev", 'V', "", 4, 0x68}, // CAEStaticChannel::~CAEStaticChannel()
    };
    runTable(c, kTable);
}

DT_TEST(audio2, audio2_decoders_threads,
        "_Z14SwapEndiannessI10WaveHeaderEvPT_",
        "_ZN13CAEMP3Decoder13GetSampleRateEv",
        "_ZN13CAEMP3Decoder17GetStreamLengthMsEv",
        "_ZN13CAEMP3Decoder19GetStreamPlayTimeMsEv",
        "_ZN17CAEMP3TrackLoaderC1Ev",
        "_ZN17CAEMP3TrackLoaderC2Ev",
        "_ZN19CAESmoothFadeThreadD1Ev",
        "_ZN19CAESmoothFadeThreadD2Ev",
        "_ZN19CAESmoothFadeThread4StopEv",
        "_ZN19CAESmoothFadeThread5StartEv",
        "_ZN19CAESmoothFadeThreadC1Ev",
        "_ZN19CAESmoothFadeThreadC2Ev",
        "_ZN15CAEStreamThreadC1Ev",
        "_ZN15CAEStreamThreadC2Ev",
        "_ZN15CAEStreamThread11IsUserTrackEv",
        "_ZN15CAEStreamThread16GetTrackLengthMsEv",
        "_ZN15CAEStreamThread16GetActiveTrackIDEv",
        "_ZN15CAEStreamThread17GetPlayingTrackIDEv",
        "_ZN15CAEStreamThread9StopTrackEv",
        "_ZN14CAEWaveDecoder13GetSampleRateEv",
        "_ZN14CAEWaveDecoder17GetStreamLengthMsEv",
        "_Z14IsRemovedTracki",
        "_ZN19CAESmoothFadeThread22InitialiseRequestSlotsEv",
        "_ZN19CAESmoothFadeThread10CancelFadeEP9OALSource",
        "_ZN19CAEStreamingDecoderC2EP13CAEDataStream",
        "_ZN19CAEStreamingDecoderD1Ev",
        "_ZN19CAEStreamingDecoderD2Ev",
        "_ZN14CAEWaveDecoderC1EP13CAEDataStream",
        "_ZN14CAEWaveDecoderC2EP13CAEDataStream",
        "_ZN14CAEWaveDecoderD1Ev",
        "_ZN14CAEWaveDecoderD2Ev",
        "_ZN17CAEMP3TrackLoaderD1Ev",
        "_ZN17CAEMP3TrackLoaderD2Ev") {
    static const Entry kTable[] = {
        {"_Z14SwapEndiannessI10WaveHeaderEvPT_", 'V', "P", 1, 0x400}, // void SwapEndianness<WaveHeader>(WaveHeader*)
        {"_ZN13CAEMP3Decoder13GetSampleRateEv", '8', "", 0, 0x80}, // CAEMP3Decoder::GetSampleRate()
        {"_ZN13CAEMP3Decoder17GetStreamLengthMsEv", '8', "", 0, 0x80}, // CAEMP3Decoder::GetStreamLengthMs()
        {"_ZN13CAEMP3Decoder19GetStreamPlayTimeMsEv", '8', "", 0, 0x80}, // CAEMP3Decoder::GetStreamPlayTimeMs()
        {"_ZN17CAEMP3TrackLoaderC1Ev", 'V', "", 0, 0x38}, // CAEMP3TrackLoader::CAEMP3TrackLoader()
        {"_ZN17CAEMP3TrackLoaderC2Ev", 'V', "", 0, 0x38}, // CAEMP3TrackLoader::CAEMP3TrackLoader()
        {"_ZN19CAESmoothFadeThreadD1Ev", 'V', "", 4, 0xA20}, // CAESmoothFadeThread::~CAESmoothFadeThread()
        {"_ZN19CAESmoothFadeThreadD2Ev", 'V', "", 4, 0xA20}, // CAESmoothFadeThread::~CAESmoothFadeThread()
        {"_ZN19CAESmoothFadeThread4StopEv", 'V', "", 0, 0xA20}, // CAESmoothFadeThread::Stop()
        {"_ZN19CAESmoothFadeThread5StartEv", 'V', "", 0, 0xA20}, // CAESmoothFadeThread::Start()
        {"_ZN19CAESmoothFadeThreadC1Ev", 'V', "", 0, 0xA20}, // CAESmoothFadeThread::CAESmoothFadeThread()
        {"_ZN19CAESmoothFadeThreadC2Ev", 'V', "", 0, 0xA20}, // CAESmoothFadeThread::CAESmoothFadeThread()
        {"_ZN15CAEStreamThreadC1Ev", 'V', "", 0, 0x58}, // CAEStreamThread::CAEStreamThread()
        {"_ZN15CAEStreamThreadC2Ev", 'V', "", 0, 0x58}, // CAEStreamThread::CAEStreamThread()
        {"_ZN15CAEStreamThread11IsUserTrackEv", '1', "", 0, 0x58}, // CAEStreamThread::IsUserTrack()
        {"_ZN15CAEStreamThread16GetTrackLengthMsEv", '4', "", 0, 0x58}, // CAEStreamThread::GetTrackLengthMs()
        {"_ZN15CAEStreamThread16GetActiveTrackIDEv", '4', "", 0, 0x58}, // CAEStreamThread::GetActiveTrackID()
        {"_ZN15CAEStreamThread17GetPlayingTrackIDEv", '4', "", 0, 0x58}, // CAEStreamThread::GetPlayingTrackID()
        {"_ZN15CAEStreamThread9StopTrackEv", 'V', "", 0, 0x58}, // CAEStreamThread::StopTrack()
        {"_ZN14CAEWaveDecoder13GetSampleRateEv", '8', "", 0, 0x50}, // CAEWaveDecoder::GetSampleRate()
        {"_ZN14CAEWaveDecoder17GetStreamLengthMsEv", '8', "", 0, 0x50}, // CAEWaveDecoder::GetStreamLengthMs()
        {"_Z14IsRemovedTracki", '1', "I", 1, 0x400}, // IsRemovedTrack(int)
        {"_ZN19CAESmoothFadeThread22InitialiseRequestSlotsEv", 'V', "", 0, 0xA20}, // CAESmoothFadeThread::InitialiseRequestSlots()
        {"_ZN19CAESmoothFadeThread10CancelFadeEP9OALSource", 'V', "P", 0, 0xA20}, // CAESmoothFadeThread::CancelFade(OALSource*)
        {"_ZN19CAEStreamingDecoderC2EP13CAEDataStream", 'V', "P", 32, 0x10}, // CAEStreamingDecoder::CAEStreamingDecoder(CAEDataStream*)
        {"_ZN19CAEStreamingDecoderD1Ev", 'V', "", 4, 0x10}, // CAEStreamingDecoder::~CAEStreamingDecoder()
        {"_ZN19CAEStreamingDecoderD2Ev", 'V', "", 4, 0x10}, // CAEStreamingDecoder::~CAEStreamingDecoder()
        {"_ZN14CAEWaveDecoderC1EP13CAEDataStream", 'V', "P", 32, 0x50}, // CAEWaveDecoder::CAEWaveDecoder(CAEDataStream*)
        {"_ZN14CAEWaveDecoderC2EP13CAEDataStream", 'V', "P", 32, 0x50}, // CAEWaveDecoder::CAEWaveDecoder(CAEDataStream*)
        {"_ZN14CAEWaveDecoderD1Ev", 'V', "", 4, 0x50}, // CAEWaveDecoder::~CAEWaveDecoder()
        {"_ZN14CAEWaveDecoderD2Ev", 'V', "", 4, 0x50}, // CAEWaveDecoder::~CAEWaveDecoder()
        {"_ZN17CAEMP3TrackLoaderD1Ev", 'V', "", 4, 0x38}, // CAEMP3TrackLoader::~CAEMP3TrackLoader()
        {"_ZN17CAEMP3TrackLoaderD2Ev", 'V', "", 4, 0x38}, // CAEMP3TrackLoader::~CAEMP3TrackLoader()
    };
    runTable(c, kTable);
}

// Diagnostik r9 (tanpa simbol): CCivilianPed/CMonsterTruck/
// CTrailer D1/D2 crash, CDummyPed lolos; sisi + titik crash
// rantai dtor CPed/CAutomobile belum diketahui.
DT_TEST(ped3, ped3_diag_civilian_dtor_orig) {
    static const Entry kTable[] = {
        {"_ZN12CCivilianPedD1Ev", 'V', "", 4, 0x988},
    };
    runEntry(c, kTable[0], 0);
}
DT_TEST(ped3, ped3_diag_civilian_dtor_rev) {
    static const Entry kTable[] = {
        {"_ZN12CCivilianPedD1Ev", 'V', "", 4, 0x988},
    };
    runEntry(c, kTable[0], 1);
}
DT_TEST(vehicle2, vehicle2_diag_monster_dtor_orig) {
    static const Entry kTable[] = {
        {"_ZN13CMonsterTruckD1Ev", 'V', "", 4, 0xBE0},
    };
    runEntry(c, kTable[0], 0);
}
DT_TEST(vehicle2, vehicle2_diag_monster_dtor_rev) {
    static const Entry kTable[] = {
        {"_ZN13CMonsterTruckD1Ev", 'V', "", 4, 0xBE0},
    };
    runEntry(c, kTable[0], 1);
}
DT_TEST(vehicle2, vehicle2_diag_trailer_dtor_orig) {
    static const Entry kTable[] = {
        {"_ZN8CTrailerD1Ev", 'V', "", 4, 0xC38},
    };
    runEntry(c, kTable[0], 0);
}
DT_TEST(vehicle2, vehicle2_diag_trailer_dtor_rev) {
    static const Entry kTable[] = {
        {"_ZN8CTrailerD1Ev", 'V', "", 4, 0xC38},
    };
    runEntry(c, kTable[0], 1);
}
