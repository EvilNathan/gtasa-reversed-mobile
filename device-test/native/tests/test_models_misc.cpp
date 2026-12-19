// Differential A/B: MODELS + SAVELOAD + CAMERA + MOBILE UI +
// ENTITY/PHYSICAL yang terisolasi.
//
// Strategi umum: buffer ABI lokal dengan layout/offset disalin dari
// header source (adapter tidak include header source), prefill pola
// deterministik identik di kedua sisi, jalankan operasi yang sama,
// bandingkan seluruh buffer. Vtable dan pointer antar-sisi
// dinormalisasi (di-nol-kan di salinan perbandingan atau dibandingkan
// sebagai offset/relasi identitas), tidak pernah sebagai alamat mentah
// kecuali sentinel bernilai sama yang sengaja dipasang di kedua sisi.
//
// State global yang di-seed identik per sisi lewat simbol data:
//   - fake CTxdPool (ms_pTxdPool/ms_lastSlotFound): tanpa ini
//     AddRef/SetTexDictionary/CModelInfo::Initialise deref null.
//   - CModelInfo::ms_modelInfoPtrs + ms_lastPositionSearched.
//   - TheCamera (LODDistMultiplier, sphere-map, transform).
//   - CTimer::m_snTimeInMilliseconds / ms_fTimeStep, RsGlobal,
//     CDraw fade/FOV/near/far/aspect, CCollision cam flags,
//     CWeather old/new, gCamColVars family, CGameLogic focus,
//     CCamera::m_f3rdPersonCHairMultY, CTimeCycle colours.
//   - SaveLoad work buffer + fence globals per sisi.
//   - CReferences::pEmptyList dengan node palsu per sisi.
//
// Kuirk integrasi TERAMATI dari source (bukan dugaan):
//   - TU rev GenericGameStorage me-referensi UseDataFence /
//     TotalLoadSize / DefaultPCSaveFileName / AddDataFence /
//     ReadDataFence / CKeyGen::GetKey tanpa prefix (EXT/EXTV), jadi
//     sisi rev membaca global ORIGINAL untuk itu. Karena itu
//     _Save/_LoadDataToWorkBuffer diuji dengan fence MATI, dan
//     fungsi fence diuji langsung (Add/Read/Reset memakai global
//     masing-masing sisi). TotalLoadSize dibandingkan sebagai delta
//     pada global original yang di-reset sebelum tiap sisi.
//   - MakeValidSaveName: PcSave.cpp mendefinisikan
//     DefaultPCSaveFileName rev sendiri, jadi rev membaca global
//     REV (bukan original); adapter men-seed kedua sisi.
//   - CEntity rev memanggil CCamera::IsSphereVisible original atas
//     TheCamera original; adapter men-seed TheCamera original.
//
// Sengaja TIDAK di-cover (alasan di laporan): jalur RW/render/
// texture/pipeline, file IO save/load + checksum append (handle dan
// buffer checksum tersembunyi), rand() (ChooseComponent, ProcessShake,
// GetRandomBGCoords), world/sector list (Add/Remove/Dettach penuh),
// pad/player/world state kamera, D0 deleting destructor, dan
// Menu_SwitchOffToGame (pad/touch/telemetry).
// Tidak ada akses /sdcard/GTASA: semua input sintetis.
#include "../framework.h"

#include <cstdlib>
#include <cctype>
#include <initializer_list>
#include <vector>

namespace {

using Bytes = std::vector<uint8_t>;
struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };
struct Rect4 { float left, top, right, bottom; };

using VoidThis = void (*)(void*);
using IntThis = int (*)(void*);
using UIntThis = unsigned (*)(void*);
using U64This = uint64_t (*)(void*);
using PtrThis = void* (*)(void*);
using BoolThis = bool (*)(void*);

template <typename T>
bool F(dt::Ctx& c, const char* m, T& o, T& r) {
    return c.pair<T>(m, o, r);
}
template <typename T>
bool D(dt::Ctx& c, const char* m, T*& o, T*& r) {
    return c.pair<T*>(m, o, r);
}

// Deterministic identical prefill (LCG), independent of ctx rng.
Bytes pat(size_t n, uint32_t seed = 0x1234567u) {
    Bytes b(n);
    uint32_t s = seed;
    for (size_t i = 0; i < n; ++i) {
        s = s * 1664525u + 1013904223u;
        b[i] = static_cast<uint8_t>(s >> 24);
    }
    return b;
}
Bytes zero(size_t n) { return Bytes(n, 0); }

template <typename T>
void put(Bytes& b, size_t off, T v) {
    std::memcpy(b.data() + off, &v, sizeof(T));
}
template <typename T>
T get(const Bytes& b, size_t off) {
    T v;
    std::memcpy(&v, b.data() + off, sizeof(T));
    return v;
}
template <typename T>
T getp(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof(T));
    return v;
}
template <typename T>
void putp(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof(T));
}

// Compare buffers, zeroing 8-byte pointer slots at norm offsets.
void cmp(dt::Ctx& c, const Bytes& a, const Bytes& b, const char* what,
         std::initializer_list<size_t> norm = {}) {
    Bytes x = a, y = b;
    for (size_t off : norm) {
        if (off + 8 <= x.size()) std::memset(x.data() + off, 0, 8);
        if (off + 8 <= y.size()) std::memset(y.data() + off, 0, 8);
    }
    c.expectMem(x.data(), y.data(), x.size(), what);
}
void cmpRaw(dt::Ctx& c, const void* a, const void* b, size_t n,
            const char* what, std::initializer_list<size_t> norm = {}) {
    Bytes x(static_cast<const uint8_t*>(a),
            static_cast<const uint8_t*>(a) + n);
    Bytes y(static_cast<const uint8_t*>(b),
            static_cast<const uint8_t*>(b) + n);
    cmp(c, x, y, what, norm);
}

// CKeyGen replicas (CRC-32 reflected, seed ~0, no final xor).
uint32_t keyGen(const char* s, bool upper) {
    uint32_t key = 0xFFFFFFFFu;
    while (*s) {
        uint8_t ch = static_cast<uint8_t>(*s++);
        if (upper) ch = static_cast<uint8_t>(std::toupper(ch));
        uint32_t crc = (key ^ ch) & 0xFF;
        for (int i = 0; i < 8; ++i)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        key = crc ^ (key >> 8);
    }
    return key;
}
uint32_t upperKey(const char* s) { return keyGen(s, true); }

// ------------------------------------------------------------------
// Fake TXD pool: TxdDef 0x40, CTxdPool 0x20 (TxdStore.h).
struct TxdFake {
    Bytes pool = zero(0x20);
    Bytes objs = zero(64 * 0x40);
    Bytes map = Bytes(64, 0x80); // bit7 = free
    void** poolGlobal = nullptr;
    int32_t* lastSlot = nullptr;
    void init() {
        put<void*>(pool, 0x00, objs.data());
        put<void*>(pool, 0x08, map.data());
        put<int32_t>(pool, 0x10, 64);
        put<int32_t>(pool, 0x14, -1);
        put<uint8_t>(pool, 0x18, 0);
    }
    void install() {
        *poolGlobal = pool.data();
        *lastSlot = 0;
    }
};
bool resolveTxd(dt::Ctx& c, TxdFake& o, TxdFake& r) {
    bool ok = D(c, "_ZN9CTxdStore11ms_pTxdPoolE", o.poolGlobal,
                r.poolGlobal);
    ok = D(c, "_ZN9CTxdStore16ms_lastSlotFoundE", o.lastSlot,
           r.lastSlot) && ok;
    o.init();
    r.init();
    o.install();
    r.install();
    return ok;
}
void cmpTxd(dt::Ctx& c, TxdFake& o, TxdFake& r, const char* what) {
    cmp(c, o.objs, r.objs, what);
    cmp(c, o.map, r.map, what);
    cmp(c, o.pool, r.pool, what, {0x00, 0x08});
    c.expectEq<int32_t>(*o.lastSlot, *r.lastSlot, what);
}

// ModelInfo globals + TheCamera.
struct ModelGlobals {
    void** ptrs = nullptr; // ms_modelInfoPtrs[20000]
    int32_t* cursor = nullptr;
    char* camera = nullptr; // TheCamera
};
bool resolveModelGlobals(dt::Ctx& c, ModelGlobals& o, ModelGlobals& r) {
    bool ok = D(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", o.ptrs, r.ptrs);
    ok = D(c, "_ZN10CModelInfo23ms_lastPositionSearchedE", o.cursor,
           r.cursor) && ok;
    ok = D(c, "TheCamera", o.camera, r.camera) && ok;
    return ok;
}

// Poke a real vtable (address point = symbol + 0x10) into a buffer.
bool pokeVtable(dt::Ctx& c, const char* sym, Bytes& o, Bytes& r) {
    char* ov = nullptr;
    char* rv = nullptr;
    if (!D(c, sym, ov, rv)) return false;
    put<void*>(o, 0, ov + 0x10);
    put<void*>(r, 0, rv + 0x10);
    return true;
}

// Crash-localisation breadcrumb (stderr -> logcat), same idea as
// rw2 stageMark: r4 segment crashes had no log, so mark each
// sub-step of the still-unlocalised stages.
void stageMarkModels(const char* what) {
    std::fprintf(stderr, "models %s\n", what);
    std::fflush(stderr);
}

} // namespace

// ==================================================================
// MODELS: CBaseModelInfo + atomic/damage/lod + TXD ref jalur fake pool
// ==================================================================
DT_TEST(models, base_atomic_model_info,
        "_ZN14CBaseModelInfoC2Ev",
        "_ZN14CBaseModelInfoD2Ev",
        "_ZN14CBaseModelInfo4InitEv",
        "_ZN14CBaseModelInfo8ShutdownEv",
        "_ZN14CBaseModelInfo20AsAtomicModelInfoPtrEv",
        "_ZN14CBaseModelInfo26AsDamageAtomicModelInfoPtrEv",
        "_ZN14CBaseModelInfo23AsLodAtomicModelInfoPtrEv",
        "_ZN14CBaseModelInfo11GetTimeInfoEv",
        "_ZN14CBaseModelInfo11SetAnimFileEPKc",
        "_ZN14CBaseModelInfo20ConvertAnimFileIndexEv",
        "_ZN14CBaseModelInfo16GetAnimFileIndexEv",
        "_ZN14CBaseModelInfo20DeleteCollisionModelEv",
        "_ZN14CBaseModelInfo11SetColModelEP9CColModelb",
        "_ZN14CBaseModelInfo13Init2dEffectsEv",
        "_ZN14CBaseModelInfo11Add2dEffectEP9C2dEffect",
        "_ZN14CBaseModelInfo11Get2dEffectEi",
        "_ZN10CModelInfo16Get2dEffectStoreEv",
        "_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_",
        "_ZN14CBaseModelInfo18ClearTexDictionaryEv",
        "_ZN14CBaseModelInfo19AddTexDictionaryRefEv",
        "_ZN14CBaseModelInfo22RemoveTexDictionaryRefEv",
        "_ZN14CBaseModelInfo6AddRefEv",
        "_ZN14CBaseModelInfo9RemoveRefEv",
        "_ZN16CAtomicModelInfo4InitEv",
        "_ZN16CAtomicModelInfo20AsAtomicModelInfoPtrEv",
        "_ZN16CAtomicModelInfo12GetModelTypeEv",
        "_ZN16CAtomicModelInfo14GetRwModelTypeEv",
        "_ZN16CAtomicModelInfo14DeleteRwObjectEv",
        "_ZN16CAtomicModelInfo14CreateInstanceEv",
        "_ZN16CAtomicModelInfo14CreateInstanceEP11RwMatrixTag",
        "_ZN16CAtomicModelInfo21GetAtomicFromDistanceEf",
        "_ZN16CAtomicModelInfo24SetupVehicleUpgradeFlagsEPKc",
        "_ZN22CDamageAtomicModelInfo4InitEv",
        "_ZN22CDamageAtomicModelInfo26AsDamageAtomicModelInfoPtrEv",
        "_ZN22CDamageAtomicModelInfo14DeleteRwObjectEv",
        "_ZN22CDamageAtomicModelInfo14CreateInstanceEv",
        "_ZN22CDamageAtomicModelInfo14CreateInstanceEP11RwMatrixTag",
        "_ZN19CLodAtomicModelInfo4InitEv",
        "_ZN19CLodAtomicModelInfo23AsLodAtomicModelInfoPtrEv",
        "_ZN19CLodAtomicModelInfo12GetModelTypeEv") {
    TxdFake txo, txr;
    ModelGlobals go, gr;
    if (!resolveTxd(c, txo, txr)) return;
    if (!resolveModelGlobals(c, go, gr)) return;
    // LODDistMultiplier @ TheCamera+0xF4
    putp<float>(go.camera, 0xF4, 1.5f);
    putp<float>(gr.camera, 0xF4, 1.5f);

    VoidThis oInit, rInit, oShut, rShut, oDelCol, rDelCol, oInit2d,
        rInit2d, oClearTxd, rClearTxd, oAddTxdRef, rAddTxdRef,
        oRemTxdRef, rRemTxdRef, oAddRef, rAddRef, oRemRef, rRemRef;
    VoidThis oCtor, rCtor, oDtor, rDtor, oConv, rConv;
    PtrThis oAsA, rAsA, oAsD, rAsD, oAsL, rAsL, oTime, rTime;
    U64This oAnimIdx, rAnimIdx;
    using SetAnimFn = void (*)(void*, const char*);
    SetAnimFn oSetAnim, rSetAnim;
    using SetColFn = void (*)(void*, void*, bool);
    SetColFn oSetCol, rSetCol;
    using Add2dFn = void (*)(void*, void*);
    Add2dFn oAdd2d, rAdd2d;
    using Get2dFn = void* (*)(void*, int);
    Get2dFn oGet2d, rGet2d;
    using StoreFn = void* (*)();
    StoreFn oStore, rStore;
    using SetTxdFn = void (*)(void*, const char*, const char*);
    SetTxdFn oSetTxd, rSetTxd;
    bool ok = true;
    ok = F(c, "_ZN14CBaseModelInfoC2Ev", oCtor, rCtor) && ok;
    ok = F(c, "_ZN14CBaseModelInfoD2Ev", oDtor, rDtor) && ok;
    ok = F(c, "_ZN14CBaseModelInfo4InitEv", oInit, rInit) && ok;
    ok = F(c, "_ZN14CBaseModelInfo8ShutdownEv", oShut, rShut) && ok;
    ok = F(c, "_ZN14CBaseModelInfo20AsAtomicModelInfoPtrEv", oAsA, rAsA) && ok;
    ok = F(c, "_ZN14CBaseModelInfo26AsDamageAtomicModelInfoPtrEv", oAsD, rAsD) && ok;
    ok = F(c, "_ZN14CBaseModelInfo23AsLodAtomicModelInfoPtrEv", oAsL, rAsL) && ok;
    ok = F(c, "_ZN14CBaseModelInfo11GetTimeInfoEv", oTime, rTime) && ok;
    ok = F(c, "_ZN14CBaseModelInfo11SetAnimFileEPKc", oSetAnim, rSetAnim) && ok;
    ok = F(c, "_ZN14CBaseModelInfo20ConvertAnimFileIndexEv", oConv, rConv) && ok;
    ok = F(c, "_ZN14CBaseModelInfo16GetAnimFileIndexEv", oAnimIdx, rAnimIdx) && ok;
    ok = F(c, "_ZN14CBaseModelInfo20DeleteCollisionModelEv", oDelCol, rDelCol) && ok;
    ok = F(c, "_ZN14CBaseModelInfo11SetColModelEP9CColModelb", oSetCol, rSetCol) && ok;
    ok = F(c, "_ZN14CBaseModelInfo13Init2dEffectsEv", oInit2d, rInit2d) && ok;
    ok = F(c, "_ZN14CBaseModelInfo11Add2dEffectEP9C2dEffect", oAdd2d, rAdd2d) && ok;
    ok = F(c, "_ZN14CBaseModelInfo11Get2dEffectEi", oGet2d, rGet2d) && ok;
    ok = F(c, "_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_", oSetTxd, rSetTxd) && ok;
    ok = F(c, "_ZN14CBaseModelInfo18ClearTexDictionaryEv", oClearTxd, rClearTxd) && ok;
    ok = F(c, "_ZN14CBaseModelInfo19AddTexDictionaryRefEv", oAddTxdRef, rAddTxdRef) && ok;
    ok = F(c, "_ZN14CBaseModelInfo22RemoveTexDictionaryRefEv", oRemTxdRef, rRemTxdRef) && ok;
    ok = F(c, "_ZN14CBaseModelInfo6AddRefEv", oAddRef, rAddRef) && ok;
    ok = F(c, "_ZN14CBaseModelInfo9RemoveRefEv", oRemRef, rRemRef) && ok;
    ok = F(c, "_ZN10CModelInfo16Get2dEffectStoreEv", oStore, rStore) && ok;
    if (!ok) return;

    void* sentinel = reinterpret_cast<void*>(uintptr_t(0x12345000));
    Bytes o = pat(0x48), r = pat(0x48);
    oCtor(o.data());
    rCtor(r.data());
    cmp(c, o, r, "base ctor", {0});
    oInit(o.data());
    rInit(r.data());
    cmp(c, o, r, "base Init", {0});
    c.check(oAsA(o.data()) == nullptr && rAsA(r.data()) == nullptr,
            "base AsAtomic null");
    c.check(oAsD(o.data()) == nullptr && rAsD(r.data()) == nullptr,
            "base AsDamage null");
    c.check(oAsL(o.data()) == nullptr && rAsL(r.data()) == nullptr,
            "base AsLod null");
    c.check(oTime(o.data()) == nullptr && rTime(r.data()) == nullptr,
            "base GetTimeInfo null");
    oSetAnim(o.data(), "whatever");
    rSetAnim(r.data(), "whatever");
    oConv(o.data());
    rConv(r.data());
    cmp(c, o, r, "base SetAnimFile/Convert no-op", {0});
    c.expectEq<uint64_t>(oAnimIdx(o.data()), rAnimIdx(r.data()),
                         "base GetAnimFileIndex");

    // DeleteCollisionModel: owns=false + sentinel, owns=true + null.
    for (int variant = 0; variant < 2; ++variant) {
        o = pat(0x48, 7);
        r = pat(0x48, 7);
        put<void*>(o, 0x30, variant ? nullptr : sentinel);
        put<void*>(r, 0x30, variant ? nullptr : sentinel);
        put<uint16_t>(o, 0x2C, variant ? 0x80 : 0x00);
        put<uint16_t>(r, 0x2C, variant ? 0x80 : 0x00);
        oDelCol(o.data());
        rDelCol(r.data());
        cmp(c, o, r, "DeleteCollisionModel", {0});
    }
    // SetColModel false, then owns=true with base vtable (GetTimeInfo
    // null, so no sharing deref).
    o = pat(0x48, 9);
    r = pat(0x48, 9);
    if (!pokeVtable(c, "_ZTV14CBaseModelInfo", o, r)) return;
    oSetCol(o.data(), sentinel, false);
    rSetCol(r.data(), sentinel, false);
    cmp(c, o, r, "SetColModel owns=false", {0});
    oSetCol(o.data(), sentinel, true);
    rSetCol(r.data(), sentinel, true);
    cmp(c, o, r, "SetColModel owns=true base", {0});

    // Shutdown with atomic vtable poked, RW null, col sentinel not owned.
    o = pat(0x48, 11);
    r = pat(0x48, 11);
    if (!pokeVtable(c, "_ZTV16CAtomicModelInfo", o, r)) return;
    put<void*>(o, 0x40, nullptr);
    put<void*>(r, 0x40, nullptr);
    put<void*>(o, 0x30, sentinel);
    put<void*>(r, 0x30, sentinel);
    put<uint16_t>(o, 0x2C, 0x0040);
    put<uint16_t>(r, 0x2C, 0x0040);
    // Shutdown -> CBaseModelInfo::Shutdown virtual DeleteRwObject
    // (vtable slot +0x48): vtable pola acak = crash adapter, bukan
    // bug rev. Pasang vtable asli + RW null seperti base case.
    if (!pokeVtable(c, "_ZTV15CClumpModelInfo", o, r)) return;
    put<void*>(o, 0x40, nullptr);
    put<void*>(r, 0x40, nullptr);
    oShut(o.data());
    rShut(r.data());
    cmp(c, o, r, "base Shutdown atomic-vtable", {0});

    // 2d effects against the real store base of each side.
    char* storeO = static_cast<char*>(oStore());
    char* storeR = static_cast<char*>(rStore());
    c.check(storeO != nullptr && storeR != nullptr, "2d store non-null");
    o = pat(0x48, 13);
    r = pat(0x48, 13);
    if (!pokeVtable(c, "_ZTV16CAtomicModelInfo", o, r)) return;
    put<void*>(o, 0x40, nullptr);
    put<void*>(r, 0x40, nullptr);
    oInit2d(o.data());
    rInit2d(r.data());
    cmp(c, o, r, "Init2dEffects", {0});
    oAdd2d(o.data(), storeO + 8 + 3 * 0x40);
    rAdd2d(r.data(), storeR + 8 + 3 * 0x40);
    cmp(c, o, r, "Add2dEffect first", {0});
    oAdd2d(o.data(), storeO + 8 + 9 * 0x40);
    rAdd2d(r.data(), storeR + 8 + 9 * 0x40);
    cmp(c, o, r, "Add2dEffect second", {0});
    for (int idx = 0; idx < 2; ++idx) {
        char* eo = static_cast<char*>(oGet2d(o.data(), idx));
        char* er = static_cast<char*>(rGet2d(r.data(), idx));
        c.expectEq<int64_t>(eo - storeO, er - storeR, "Get2dEffect offset");
    }

    // TXD dictionary ref flow on the fake pool.
    o = pat(0x48, 15);
    r = pat(0x48, 15);
    oInit(o.data());
    rInit(r.data());
    oSetTxd(o.data(), "generic", "txd");
    rSetTxd(r.data(), "generic", "txd");
    cmp(c, o, r, "SetTexDictionary generic", {0});
    cmpTxd(c, txo, txr, "txd pool after generic");
    oSetTxd(o.data(), "generic", "txd");
    rSetTxd(r.data(), "generic", "txd");
    cmp(c, o, r, "SetTexDictionary find-hit", {0});
    oSetTxd(o.data(), "vehicles", "txd");
    rSetTxd(r.data(), "vehicles", "txd");
    cmp(c, o, r, "SetTexDictionary second", {0});
    cmpTxd(c, txo, txr, "txd pool after second");
    oAddRef(o.data());
    rAddRef(r.data());
    oAddRef(o.data());
    rAddRef(r.data());
    oRemRef(o.data());
    rRemRef(r.data());
    oAddTxdRef(o.data());
    rAddTxdRef(r.data());
    oRemTxdRef(o.data());
    rRemTxdRef(r.data());
    cmp(c, o, r, "AddRef/RemoveRef flow", {0});
    cmpTxd(c, txo, txr, "txd pool after refs");
    oClearTxd(o.data());
    rClearTxd(r.data());
    cmp(c, o, r, "ClearTexDictionary", {0});
    oDtor(o.data());
    rDtor(r.data());
    cmp(c, o, r, "base dtor", {0});

    // --- atomic / damage / lod ---
    VoidThis oAInit, rAInit, oADel, rADel, oDInit, rDInit, oDDel, rDDel,
        oLInit, rLInit;
    PtrThis oAAs, rAAs, oACreate, rACreate, oDAs, rDAs, oDCreate,
        rDCreate, oLAs, rLAs;
    using CreateMatFn = void* (*)(void*, void*);
    CreateMatFn oACreateM, rACreateM, oDCreateM, rDCreateM;
    IntThis oAType, rAType, oARwType, rARwType, oLType, rLType;
    using DistFn = void* (*)(void*, float);
    DistFn oDist, rDist;
    using UpgFn = void (*)(void*, const char*);
    UpgFn oUpg, rUpg;
    ok = true;
    ok = F(c, "_ZN16CAtomicModelInfo4InitEv", oAInit, rAInit) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo20AsAtomicModelInfoPtrEv", oAAs, rAAs) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo12GetModelTypeEv", oAType, rAType) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo14GetRwModelTypeEv", oARwType, rARwType) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo14DeleteRwObjectEv", oADel, rADel) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo14CreateInstanceEv", oACreate, rACreate) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo14CreateInstanceEP11RwMatrixTag", oACreateM, rACreateM) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo21GetAtomicFromDistanceEf", oDist, rDist) && ok;
    ok = F(c, "_ZN16CAtomicModelInfo24SetupVehicleUpgradeFlagsEPKc", oUpg, rUpg) && ok;
    ok = F(c, "_ZN22CDamageAtomicModelInfo4InitEv", oDInit, rDInit) && ok;
    ok = F(c, "_ZN22CDamageAtomicModelInfo26AsDamageAtomicModelInfoPtrEv", oDAs, rDAs) && ok;
    ok = F(c, "_ZN22CDamageAtomicModelInfo14DeleteRwObjectEv", oDDel, rDDel) && ok;
    ok = F(c, "_ZN22CDamageAtomicModelInfo14CreateInstanceEv", oDCreate, rDCreate) && ok;
    ok = F(c, "_ZN22CDamageAtomicModelInfo14CreateInstanceEP11RwMatrixTag", oDCreateM, rDCreateM) && ok;
    ok = F(c, "_ZN19CLodAtomicModelInfo4InitEv", oLInit, rLInit) && ok;
    ok = F(c, "_ZN19CLodAtomicModelInfo23AsLodAtomicModelInfoPtrEv", oLAs, rLAs) && ok;
    ok = F(c, "_ZN19CLodAtomicModelInfo12GetModelTypeEv", oLType, rLType) && ok;
    if (!ok) return;

    o = pat(0x48, 17);
    r = pat(0x48, 17);
    oAInit(o.data());
    rAInit(r.data());
    cmp(c, o, r, "atomic Init", {0});
    c.check(oAAs(o.data()) == o.data() && rAAs(r.data()) == r.data(),
            "atomic AsAtomic this");
    c.expectEq<int>(oAType(o.data()) & 0xFF, rAType(r.data()) & 0xFF,
                    "atomic GetModelType");
    c.expectEq<int>(oARwType(o.data()), rARwType(r.data()),
                    "atomic GetRwModelType");
    oADel(o.data());
    rADel(r.data());
    cmp(c, o, r, "atomic DeleteRwObject null", {0});
    c.check(oACreate(o.data()) == nullptr &&
                rACreate(r.data()) == nullptr,
            "atomic CreateInstance null");
    Bytes mat = pat(0x40, 3);
    c.check(oACreateM(o.data(), mat.data()) == nullptr &&
                rACreateM(r.data(), mat.data()) == nullptr,
            "atomic CreateInstance(matrix) null");
    put<float>(o, 0x38, 100.0f);
    put<float>(r, 0x38, 100.0f);
    put<void*>(o, 0x40, sentinel);
    put<void*>(r, 0x40, sentinel);
    for (float d : {0.0f, 149.0f, 150.0f, 151.0f, 1e9f}) {
        c.check(oDist(o.data(), d) == rDist(r.data(), d),
                "GetAtomicFromDistance identity");
    }
    const char* names[] = {"bnt_x", "bntl_x", "bntr_x", "spl_x", "wg_l_x",
                           "wg_r_x", "fbb_x", "bbb_x", "lgt_x", "rf_x",
                           "nto_x", "hydralics", "stereo", "chss_x",
                           "wheel_x", "exh_x", "fbmp_x", "rbmp_x",
                           "misc_a_x", "misc_b_x", "misc_c_x", "nomatch",
                           "", "bnt"};
    for (const char* n : names) {
        o = pat(0x48, 19);
        r = pat(0x48, 19);
        put<uint16_t>(o, 0x2C, 0x00C0);
        put<uint16_t>(r, 0x2C, 0x00C0);
        oUpg(o.data(), n);
        rUpg(r.data(), n);
        cmp(c, o, r, "SetupVehicleUpgradeFlags", {0});
    }
    o = pat(0x48, 19);
    r = pat(0x48, 19);
    put<uint16_t>(o, 0x2C, 0x8C40);
    put<uint16_t>(r, 0x2C, 0x8C40);
    oUpg(o.data(), "bnt_x");
    rUpg(r.data(), "bnt_x");
    cmp(c, o, r, "SetupVehicleUpgradeFlags already-set", {0});

    o = pat(0x50, 21);
    r = pat(0x50, 21);
    oDInit(o.data());
    rDInit(r.data());
    cmp(c, o, r, "damage Init", {0});
    c.check(oDAs(o.data()) == o.data() && rDAs(r.data()) == r.data(),
            "damage AsDamage this");
    oDDel(o.data());
    rDDel(r.data());
    cmp(c, o, r, "damage DeleteRwObject null", {0});
    c.check(oDCreate(o.data()) == nullptr &&
                rDCreate(r.data()) == nullptr,
            "damage CreateInstance null");
    c.check(oDCreateM(o.data(), mat.data()) == nullptr &&
                rDCreateM(r.data(), mat.data()) == nullptr,
            "damage CreateInstance(matrix) null");

    o = pat(0x50, 23);
    r = pat(0x50, 23);
    oLInit(o.data());
    rLInit(r.data());
    cmp(c, o, r, "lod Init (counters untouched)", {0});
    c.check(oLAs(o.data()) == o.data() && rLAs(r.data()) == r.data(),
            "lod AsLod this");
    c.expectEq<int>(oLType(o.data()) & 0xFF, rLType(r.data()) & 0xFF,
                    "lod GetModelType");
}

// ==================================================================
// MODELS: clump / weapon / ped / time + ped free callbacks
// ==================================================================
namespace {
void case_clump_ped_weapon_time_upto(dt::Ctx& c, int upto) {
    ModelGlobals go, gr;
    if (!resolveModelGlobals(c, go, gr)) return;
    VoidThis oInit, rInit, oShut, rShut, oDel, rDel, oConv, rConv;
    PtrThis oCreate, rCreate, oBBox, rBBox;
    using CreateMatFn = void* (*)(void*, void*);
    CreateMatFn oCreateM, rCreateM;
    using SetAnimFn = void (*)(void*, const char*);
    SetAnimFn oSetAnim, rSetAnim;
    IntThis oType, rType, oRwType, rRwType;
    U64This oAnimIdx, rAnimIdx;
    using CheckBonesFn = void (*)(void*);
    CheckBonesFn oBones, rBones;
    bool ok = true;
    ok = F(c, "_ZN15CClumpModelInfo4InitEv", oInit, rInit) && ok;
    ok = F(c, "_ZN15CClumpModelInfo8ShutdownEv", oShut, rShut) && ok;
    ok = F(c, "_ZN15CClumpModelInfo14DeleteRwObjectEv", oDel, rDel) && ok;
    ok = F(c, "_ZN15CClumpModelInfo14CreateInstanceEv", oCreate, rCreate) && ok;
    ok = F(c, "_ZN15CClumpModelInfo14CreateInstanceEP11RwMatrixTag", oCreateM, rCreateM) && ok;
    ok = F(c, "_ZN15CClumpModelInfo11SetAnimFileEPKc", oSetAnim, rSetAnim) && ok;
    ok = F(c, "_ZN15CClumpModelInfo20ConvertAnimFileIndexEv", oConv, rConv) && ok;
    ok = F(c, "_ZN15CClumpModelInfo12GetModelTypeEv", oType, rType) && ok;
    ok = F(c, "_ZN15CClumpModelInfo14GetRwModelTypeEv", oRwType, rRwType) && ok;
    ok = F(c, "_ZN15CClumpModelInfo16GetAnimFileIndexEv", oAnimIdx, rAnimIdx) && ok;
    ok = F(c, "_ZN15CClumpModelInfo14GetBoundingBoxEv", oBBox, rBBox) && ok;
    ok = F(c, "_Z10CheckBonesP16RpHAnimHierarchy", oBones, rBones) && ok;
    if (!ok) return;

    void* sentinel = reinterpret_cast<void*>(uintptr_t(0x12345000));
    Bytes o = pat(0x50, 29), r = pat(0x50, 29);
    oInit(o.data());
    rInit(r.data());
    cmp(c, o, r, "clump Init", {0});
    c.expectEq<int>(oType(o.data()) & 0xFF, rType(r.data()) & 0xFF,
                    "clump GetModelType");
    c.expectEq<int>(oRwType(o.data()), rRwType(r.data()),
                    "clump GetRwModelType");
    c.expectEq<uint64_t>(oAnimIdx(o.data()), rAnimIdx(r.data()),
                         "clump GetAnimFileIndex -1");
    put<void*>(o, 0x30, sentinel);
    put<void*>(r, 0x30, sentinel);
    c.check(oBBox(o.data()) == sentinel && rBBox(r.data()) == sentinel,
            "clump GetBoundingBox identity");
    oDel(o.data());
    rDel(r.data());
    cmp(c, o, r, "clump DeleteRwObject null", {0});
    c.check(oCreate(o.data()) == nullptr && rCreate(r.data()) == nullptr,
            "clump CreateInstance null");
    Bytes mat = pat(0x40, 3);
    c.check(oCreateM(o.data(), mat.data()) == nullptr &&
                rCreateM(r.data(), mat.data()) == nullptr,
            "clump CreateInstance(matrix) null");
    if (upto < 1) return; // split checkpoint
    // SetAnimFile "null" leaves index; name heap-copies; Convert -> -1
    // (no anim blocks registered in the test app).
    oSetAnim(o.data(), "NULL");
    rSetAnim(r.data(), "NULL");
    cmp(c, o, r, "clump SetAnimFile null", {0});
    oConv(o.data());
    rConv(r.data());
    cmp(c, o, r, "clump ConvertAnimFileIndex -1 early", {0});
    oSetAnim(o.data(), "ped.ifp");
    rSetAnim(r.data(), "ped.ifp");
    const char* so = reinterpret_cast<const char*>(get<uint64_t>(o, 0x48));
    const char* sr = reinterpret_cast<const char*>(get<uint64_t>(r, 0x48));
    c.check(so && sr && std::strcmp(so, sr) == 0 &&
                std::strcmp(so, "ped.ifp") == 0,
            "clump SetAnimFile copy content");
    cmp(c, o, r, "clump SetAnimFile name", {0, 0x48});
    oConv(o.data());
    rConv(r.data());
    cmp(c, o, r, "clump ConvertAnimFileIndex name", {0});
    c.expectEq<uint64_t>(oAnimIdx(o.data()), rAnimIdx(r.data()),
                         "clump anim index after convert");
    put<uint16_t>(o, 0x2C, 0x0040);
    put<uint16_t>(r, 0x2C, 0x0040);
    // CClumpModelInfo::Shutdown -> CBaseModelInfo::Shutdown calls
    // virtual DeleteRwObject(); Init does not install a vtable,
    // so the pattern buffer dispatched through garbage (r4
    // clump _2 crash). Install the real vtable first.
    if (!pokeVtable(c, "_ZTV15CClumpModelInfo", o, r)) return;
    stageMarkModels("clump Shutdown orig");
    oShut(o.data());
    stageMarkModels("clump Shutdown rev");
    rShut(r.data());
    cmp(c, o, r, "clump Shutdown", {0});
    oBones(nullptr);
    rBones(nullptr);
    c.check(true, "CheckBones null no-crash");

    // Weapon / ped / time.
    VoidThis oWInit, rWInit, oVoice, rVoice, oPDel, rPDel, oPDtor, rPDtor;
    IntThis oWType, rWType, oPType, rPType, oTType, rTType, oLTType,
        rLTType;
    PtrThis oTInfo, rTInfo, oLTInfo, rLTInfo;
    using PtrArgFn = void (*)(void*, void*);
    PtrArgFn oXtra, rXtra, oFace, rFace;
    ok = true;
    ok = F(c, "_ZN16CWeaponModelInfo4InitEv", oWInit, rWInit) && ok;
    ok = F(c, "_ZN16CWeaponModelInfo12GetModelTypeEv", oWType, rWType) && ok;
    ok = F(c, "_ZN13CPedModelInfo12GetModelTypeEv", oPType, rPType) && ok;
    ok = F(c, "_ZN13CPedModelInfo14IncrementVoiceEv", oVoice, rVoice) && ok;
    ok = F(c, "_ZN13CPedModelInfo14DeleteRwObjectEv", oPDel, rPDel) && ok;
    ok = F(c, "_ZN13CPedModelInfo14AddXtraAtomicsEP7RpClump", oXtra, rXtra) && ok;
    ok = F(c, "_ZN13CPedModelInfo14SetFaceTextureEP9RwTexture", oFace, rFace) && ok;
    ok = F(c, "_ZN13CPedModelInfoD2Ev", oPDtor, rPDtor) && ok;
    ok = F(c, "_ZN14CTimeModelInfo12GetModelTypeEv", oTType, rTType) && ok;
    ok = F(c, "_ZN14CTimeModelInfo11GetTimeInfoEv", oTInfo, rTInfo) && ok;
    ok = F(c, "_ZN17CLodTimeModelInfo12GetModelTypeEv", oLTType, rLTType) && ok;
    ok = F(c, "_ZN17CLodTimeModelInfo11GetTimeInfoEv", oLTInfo, rLTInfo) && ok;
    if (!ok) return;

    if (upto < 2) return; // split checkpoint
    o = pat(0x58, 31);
    r = pat(0x58, 31);
    oWInit(o.data());
    rWInit(r.data());
    cmp(c, o, r, "weapon Init", {0});
    c.expectEq<int>(oWType(o.data()) & 0xFF, rWType(r.data()) & 0xFF,
                    "weapon GetModelType");

    o = pat(0x78, 37);
    r = pat(0x78, 37);
    c.expectEq<int>(oPType(o.data()) & 0xFF, rPType(r.data()) & 0xFF,
                    "ped GetModelType");
    const int16_t voices[][3] = {{-1, 10, 5}, {0, -1, 5}, {2, 5, 2},
                                 {2, 5, 5},   {2, 5, 9},  {2, 5, 0},
                                 {0, 0, 0},   {3, 3, 3}};
    for (auto& v : voices) {
        put<int16_t>(o, 0x6E, v[0]);
        put<int16_t>(r, 0x6E, v[0]);
        put<int16_t>(o, 0x70, v[1]);
        put<int16_t>(r, 0x70, v[1]);
        put<int16_t>(o, 0x72, v[2]);
        put<int16_t>(r, 0x72, v[2]);
        oVoice(o.data());
        rVoice(r.data());
        cmp(c, o, r, "ped IncrementVoice", {0});
    }
    put<void*>(o, 0x40, nullptr);
    put<void*>(r, 0x40, nullptr);
    put<void*>(o, 0x60, nullptr);
    put<void*>(r, 0x60, nullptr);
    oPDel(o.data());
    rPDel(r.data());
    cmp(c, o, r, "ped DeleteRwObject null", {0});
    oXtra(o.data(), nullptr);
    rXtra(r.data(), nullptr);
    oFace(o.data(), nullptr);
    rFace(r.data(), nullptr);
    cmp(c, o, r, "ped AddXtraAtomics/SetFaceTexture no-op", {0});
    oPDtor(o.data());
    rPDtor(r.data());
    cmp(c, o, r, "ped dtor hit-null", {0});

    if (upto < 3) return; // split checkpoint
    o = pat(0x50, 41);
    r = pat(0x50, 41);
    c.expectEq<int>(oTType(o.data()) & 0xFF, rTType(r.data()) & 0xFF,
                    "time GetModelType");
    c.expectEq<int>(oLTType(o.data()) & 0xFF, rLTType(r.data()) & 0xFF,
                    "lodtime GetModelType");
    c.expectEq<int64_t>(
        static_cast<char*>(oTInfo(o.data())) - reinterpret_cast<char*>(o.data()),
        static_cast<char*>(rTInfo(r.data())) - reinterpret_cast<char*>(r.data()),
        "time GetTimeInfo offset");
    c.expectEq<int64_t>(
        static_cast<char*>(oLTInfo(o.data())) - reinterpret_cast<char*>(o.data()),
        static_cast<char*>(rLTInfo(r.data())) - reinterpret_cast<char*>(r.data()),
        "lodtime GetTimeInfo offset");

    // CTimeInfo::FindOtherTimeModel with fake time elements in the
    // model ptr table (real vtable poked so GetTimeInfo dispatches).
    using FindOtherFn = void* (*)(void*, const char*);
    FindOtherFn oFind, rFind;
    if (!F(c, "_ZN9CTimeInfo18FindOtherTimeModelEPKc", oFind, rFind))
        return;
    Bytes elemO = pat(0x50, 43), elemR = pat(0x50, 43);
    if (!pokeVtable(c, "_ZTV14CTimeModelInfo", elemO, elemR)) return;
    put<uint32_t>(elemO, 0x08, upperKey("house_dy"));
    put<uint32_t>(elemR, 0x08, upperKey("house_dy"));
    const int kId = 1234;
    void* savedO = go.ptrs[kId];
    void* savedR = gr.ptrs[kId];
    go.ptrs[kId] = elemO.data();
    gr.ptrs[kId] = elemR.data();
    Bytes tiO = pat(0x4, 47), tiR = pat(0x4, 47);
    put<int16_t>(tiO, 0x02, -7);
    put<int16_t>(tiR, 0x02, -7);
    void* hitO = oFind(tiO.data(), "house_nt");
    void* hitR = rFind(tiR.data(), "house_nt");
    c.expectEq<int64_t>(static_cast<char*>(hitO) -
                            reinterpret_cast<char*>(elemO.data()),
                        static_cast<char*>(hitR) -
                            reinterpret_cast<char*>(elemR.data()),
                        "FindOtherTimeModel hit offset");
    cmp(c, tiO, tiR, "FindOtherTimeModel otherModel set");
    void* missO = oFind(tiO.data(), "nope_nt");
    void* missR = rFind(tiR.data(), "nope_nt");
    c.check(missO == nullptr && missR == nullptr,
            "FindOtherTimeModel miss");
    cmp(c, tiO, tiR, "FindOtherTimeModel miss keeps otherModel");
    c.check(oFind(tiO.data(), "plain") == nullptr &&
                rFind(tiR.data(), "plain") == nullptr,
            "FindOtherTimeModel no suffix");
    go.ptrs[kId] = savedO;
    gr.ptrs[kId] = savedR;

    if (upto < 4) return; // split checkpoint
    // Ped free callbacks.
    using CbFn = void* (*)(void*, void*);
    CbFn oList, rList, oCount, rCount, oHead, rHead;
    ok = true;
    ok = F(c, "_Z15GetAtomicListCBP8RpAtomicPv", oList, rList) && ok;
    ok = F(c, "_Z14CountAtomicsCBP8RpAtomicPv", oCount, rCount) && ok;
    ok = F(c, "_Z16FindHeadRadiusCBP8RwObjectPv", oHead, rHead) && ok;
    if (!ok) return;
    void* listO[4] = {};
    void* listR[4] = {};
    void** curO = listO;
    void** curR = listR;
    void* a1 = reinterpret_cast<void*>(uintptr_t(0x11110000));
    void* a2 = reinterpret_cast<void*>(uintptr_t(0x22220000));
    c.check(oList(a1, &curO) == a1 && rList(a1, &curR) == a1,
            "GetAtomicListCB return");
    oList(a2, &curO);
    rList(a2, &curR);
    c.check(listO[0] == listR[0] && listO[1] == listR[1] &&
                curO - listO == curR - listR,
            "GetAtomicListCB append+cursor");
    int32_t cntO = 5, cntR = 5;
    c.check(oCount(a1, &cntO) == a1 && rCount(a1, &cntR) == a1 &&
                cntO == cntR && cntO == 6,
            "CountAtomicsCB");
    Bytes atomic = pat(0x80, 53);
    put<float>(atomic, 0x44, 0.375f);
    atomic[0x78] = 0; // resync bit clear
    float radO = -1, radR = -1;
    c.check(oHead(atomic.data(), &radO) == nullptr &&
                rHead(atomic.data(), &radR) == nullptr,
            "FindHeadRadiusCB return null");
    c.expectF32(radO, radR, "FindHeadRadiusCB radius");
}
} // namespace

DT_TEST(models, clump_ped_weapon_time_1,
        "_ZN15CClumpModelInfo4InitEv",
        "_ZN15CClumpModelInfo14DeleteRwObjectEv",
        "_ZN15CClumpModelInfo14CreateInstanceEv",
        "_ZN15CClumpModelInfo14CreateInstanceEP11RwMatrixTag",
        "_ZN15CClumpModelInfo12GetModelTypeEv",
        "_ZN15CClumpModelInfo14GetRwModelTypeEv",
        "_ZN15CClumpModelInfo16GetAnimFileIndexEv",
        "_ZN15CClumpModelInfo14GetBoundingBoxEv") {
    case_clump_ped_weapon_time_upto(c, 0);
}

DT_TEST(models, clump_ped_weapon_time_2,
        "_ZN15CClumpModelInfo8ShutdownEv",
        "_ZN15CClumpModelInfo11SetAnimFileEPKc",
        "_ZN15CClumpModelInfo20ConvertAnimFileIndexEv",
        "_Z10CheckBonesP16RpHAnimHierarchy") {
    case_clump_ped_weapon_time_upto(c, 1);
}

DT_TEST(models, clump_ped_weapon_time_3,
        "_ZN16CWeaponModelInfo4InitEv",
        "_ZN16CWeaponModelInfo12GetModelTypeEv",
        "_ZN13CPedModelInfo12GetModelTypeEv",
        "_ZN13CPedModelInfo14IncrementVoiceEv",
        "_ZN13CPedModelInfo14DeleteRwObjectEv",
        "_ZN13CPedModelInfo14AddXtraAtomicsEP7RpClump",
        "_ZN13CPedModelInfo14SetFaceTextureEP9RwTexture",
        "_ZN13CPedModelInfoD2Ev") {
    case_clump_ped_weapon_time_upto(c, 2);
}

DT_TEST(models, clump_ped_weapon_time_4,
        "_ZN14CTimeModelInfo12GetModelTypeEv",
        "_ZN14CTimeModelInfo11GetTimeInfoEv",
        "_ZN17CLodTimeModelInfo12GetModelTypeEv",
        "_ZN17CLodTimeModelInfo11GetTimeInfoEv",
        "_ZN9CTimeInfo18FindOtherTimeModelEPKc") {
    case_clump_ped_weapon_time_upto(c, 3);
}

DT_TEST(models, clump_ped_weapon_time_5,
        "_Z15GetAtomicListCBP8RpAtomicPv",
        "_Z14CountAtomicsCBP8RpAtomicPv",
        "_Z16FindHeadRadiusCBP8RwObjectPv") {
    case_clump_ped_weapon_time_upto(c, 4);
}

// ==================================================================
// MODELS: CModelInfo pool + lookup + Is*Model
// ==================================================================
namespace {
void case_model_info_pool_lookup_upto(dt::Ctx& c, int upto) {
    TxdFake txo, txr;
    ModelGlobals go, gr;
    if (!resolveTxd(c, txo, txr)) return;
    if (!resolveModelGlobals(c, go, gr)) return;

    using VoidFn = void (*)();
    VoidFn oInitialise, rInitialise, oPrint, rPrint, oReInit, rReInit,
        oShutDown, rShutDown;
    using AddFn = void* (*)(int);
    AddFn oAddAtomic, rAddAtomic, oAddDamage, rAddDamage, oAddLod,
        rAddLod, oAddTime, rAddTime, oAddLodTime, rAddLodTime,
        oAddWeapon, rAddWeapon, oAddClump, rAddClump, oAddVehicle,
        rAddVehicle, oAddPed, rAddPed;
    using GetFn = void* (*)(const char*, int*);
    GetFn oGet, rGet;
    using GetHashFn = void* (*)(uint32_t, int*);
    GetHashFn oGetHash, rGetHash;
    using GetU16Fn = void* (*)(const char*, uint16_t*);
    GetU16Fn oGetU16, rGetU16;
    using GetRangeFn = void* (*)(const char*, int, int);
    GetRangeFn oGetRange, rGetRange;
    using GetFastFn = void* (*)(void*, const char*, int*);
    GetFastFn oGetFast, rGetFast;
    using IsFn = int (*)(int);
    IsFn oIsBoat, rIsBoat, oIsCar, rIsCar, oIsTrain, rIsTrain, oIsHeli,
        rIsHeli, oIsPlane, rIsPlane, oIsBike, rIsBike, oIsFake, rIsFake,
        oIsMonster, rIsMonster, oIsQuad, rIsQuad, oIsBmx, rIsBmx,
        oIsTrailer, rIsTrailer, oIsVehType, rIsVehType;
    bool ok = true;
    ok = F(c, "_ZN10CModelInfo10InitialiseEv", oInitialise, rInitialise) && ok;
    ok = F(c, "_ZN10CModelInfo24PrintModelInfoStoreUsageEv", oPrint, rPrint) && ok;
    ok = F(c, "_ZN10CModelInfo15ReInit2dEffectsEv", oReInit, rReInit) && ok;
    ok = F(c, "_ZN10CModelInfo8ShutDownEv", oShutDown, rShutDown) && ok;
    ok = F(c, "_ZN10CModelInfo14AddAtomicModelEi", oAddAtomic, rAddAtomic) && ok;
    ok = F(c, "_ZN10CModelInfo20AddDamageAtomicModelEi", oAddDamage, rAddDamage) && ok;
    ok = F(c, "_ZN10CModelInfo17AddLodAtomicModelEi", oAddLod, rAddLod) && ok;
    ok = F(c, "_ZN10CModelInfo12AddTimeModelEi", oAddTime, rAddTime) && ok;
    ok = F(c, "_ZN10CModelInfo15AddLodTimeModelEi", oAddLodTime, rAddLodTime) && ok;
    ok = F(c, "_ZN10CModelInfo14AddWeaponModelEi", oAddWeapon, rAddWeapon) && ok;
    ok = F(c, "_ZN10CModelInfo13AddClumpModelEi", oAddClump, rAddClump) && ok;
    ok = F(c, "_ZN10CModelInfo15AddVehicleModelEi", oAddVehicle, rAddVehicle) && ok;
    ok = F(c, "_ZN10CModelInfo11AddPedModelEi", oAddPed, rAddPed) && ok;
    ok = F(c, "_ZN10CModelInfo12GetModelInfoEPKcPi", oGet, rGet) && ok;
    ok = F(c, "_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi", oGetHash, rGetHash) && ok;
    ok = F(c, "_ZN10CModelInfo18GetModelInfoUInt16EPKcPt", oGetU16, rGetU16) && ok;
    ok = F(c, "_ZN10CModelInfo12GetModelInfoEPKcii", oGetRange, rGetRange) && ok;
    ok = F(c, "_ZN10CModelInfo16GetModelInfoFastEP21CModelInfoAcceleratorPKcPi", oGetFast, rGetFast) && ok;
    ok = F(c, "_ZN10CModelInfo11IsBoatModelEi", oIsBoat, rIsBoat) && ok;
    ok = F(c, "_ZN10CModelInfo10IsCarModelEi", oIsCar, rIsCar) && ok;
    ok = F(c, "_ZN10CModelInfo12IsTrainModelEi", oIsTrain, rIsTrain) && ok;
    ok = F(c, "_ZN10CModelInfo11IsHeliModelEi", oIsHeli, rIsHeli) && ok;
    ok = F(c, "_ZN10CModelInfo12IsPlaneModelEi", oIsPlane, rIsPlane) && ok;
    ok = F(c, "_ZN10CModelInfo11IsBikeModelEi", oIsBike, rIsBike) && ok;
    ok = F(c, "_ZN10CModelInfo16IsFakePlaneModelEi", oIsFake, rIsFake) && ok;
    ok = F(c, "_ZN10CModelInfo19IsMonsterTruckModelEi", oIsMonster, rIsMonster) && ok;
    ok = F(c, "_ZN10CModelInfo15IsQuadBikeModelEi", oIsQuad, rIsQuad) && ok;
    ok = F(c, "_ZN10CModelInfo10IsBmxModelEi", oIsBmx, rIsBmx) && ok;
    ok = F(c, "_ZN10CModelInfo14IsTrailerModelEi", oIsTrailer, rIsTrailer) && ok;
    ok = F(c, "_ZN10CModelInfo18IsVehicleModelTypeEi", oIsVehType, rIsVehType) && ok;
    if (!ok) return;

    if (upto < 1) return; // split checkpoint
    // Rev store elements are never constructed (global ctors
    // neutered in libdtrev), so their vtable words are null and
    // Add*Model's virtual Init() crashes (r5 lookup_2..5).
    // Poke the rev class vtable (+0x10) into the first elements
    // of each rev store (CStore: m_count +0x00, m_items +0x08).
    {
        struct StoreSpec { const char* store; const char* vtable;
                           size_t elemSize; int count; };
        const StoreSpec stores[] = {
            {"_ZL19ms_atomicModelStore", "_ZTV16CAtomicModelInfo", 0x48, 16},
            {"_ZL25ms_damageAtomicModelStore", "_ZTV22CDamageAtomicModelInfo", 0x50, 4},
            {"_ZL16ms_lodModelStore", "_ZTV19CLodAtomicModelInfo", 0x50, 2},
            {"_ZL17ms_timeModelStore", "_ZTV14CTimeModelInfo", 0x50, 4},
            {"_ZL20ms_lodTimeModelStore", "_ZTV17CLodTimeModelInfo", 0x50, 2},
            {"_ZL19ms_weaponModelStore", "_ZTV16CWeaponModelInfo", 0x58, 4},
            {"_ZL18ms_clumpModelStore", "_ZTV15CClumpModelInfo", 0x50, 4},
            {"_ZL20ms_vehicleModelStore", "_ZTV17CVehicleModelInfo", 0x6B0, 4},
            {"_ZL16ms_pedModelStore", "_ZTV13CPedModelInfo", 0x78, 4},
        };
        for (const StoreSpec& sp : stores) {
            char* store = c.rev<char*>(sp.store);
            char* vt = c.rev<char*>(sp.vtable);
            if (!store || !vt) {
                c.check(false, sp.store);
                continue;
            }
            for (int i = 0; i < sp.count; ++i) {
                char* elem = store + 0x08 + i * sp.elemSize;
                putp<void*>(elem, 0, vt + 0x10);
                // r6: orig static construction seeds
                // CTimeInfo::m_otherModel=-1 (time +0x4A,
                // lod-time +0x4E); rev global ctors are
                // neutered and Add*Model's Init() never
                // touches m_time, so seed it here too.
                if (std::strcmp(sp.store, "_ZL17ms_timeModelStore") == 0)
                    putp<int16_t>(elem, 0x4A, -1);
                if (std::strcmp(sp.store, "_ZL20ms_lodTimeModelStore") == 0)
                    putp<int16_t>(elem, 0x4E, -1);
                // r7: same for CVehicleModelInfo ctor seeds
                // m_upgradeModels[18]=-1 (+0x65E, AddVehicleModel
                // first diff @1630 orig=ff rev=00) and
                // m_animFileIndex=-1 (+0x6A8); Init() touches
                // neither.
                if (std::strcmp(sp.store,
                                "_ZL20ms_vehicleModelStore") == 0) {
                    for (int u = 0; u < 18; ++u)
                        putp<int16_t>(elem, 0x65E + u * 2, -1);
                    putp<int64_t>(elem, 0x6A8, -1);
                }
            }
        }
    }
    stageMarkModels("model_info Initialise orig");
    oInitialise();
    stageMarkModels("model_info Initialise rev");
    rInitialise();
    stageMarkModels("model_info dummy compare");
    // Eight dummy atomics 374..381; col ptr + vtable normalized.
    for (int id = 374; id <= 381; ++id) {
        c.check(go.ptrs[id] != nullptr && gr.ptrs[id] != nullptr,
                "Initialise dummy present");
        cmpRaw(c, go.ptrs[id], gr.ptrs[id], 0x48, "Initialise dummy",
               {0, 0x30});
    }
    cmpTxd(c, txo, txr, "txd pool after Initialise");
    stageMarkModels("model_info Print orig");
    oPrint();
    stageMarkModels("model_info Print rev");
    rPrint();
    stageMarkModels("model_info Add loop");
    c.check(true, "PrintModelInfoStoreUsage no-crash");

    struct AddCase { AddFn o, r; int id; size_t size; const char* what; };
    const AddCase adds[] = {
        {oAddAtomic, rAddAtomic, 100, 0x48, "AddAtomicModel"},
        {oAddDamage, rAddDamage, 101, 0x50, "AddDamageAtomicModel"},
        {oAddLod, rAddLod, 102, 0x50, "AddLodAtomicModel"},
        {oAddTime, rAddTime, 103, 0x50, "AddTimeModel"},
        {oAddLodTime, rAddLodTime, 104, 0x50, "AddLodTimeModel"},
        {oAddWeapon, rAddWeapon, 105, 0x58, "AddWeaponModel"},
        {oAddClump, rAddClump, 106, 0x50, "AddClumpModel"},
        {oAddVehicle, rAddVehicle, 107, 0x6B0, "AddVehicleModel"},
        {oAddPed, rAddPed, 108, 0x78, "AddPedModel"},
    };
    void* firstAtomicO = nullptr;
    void* firstAtomicR = nullptr;
    for (const AddCase& a : adds) {
        stageMarkModels(a.what);
        void* eo = a.o(a.id);
        stageMarkModels("model_info Add rev side");
        void* er = a.r(a.id);
        stageMarkModels("model_info Add compare");
        c.check(eo == go.ptrs[a.id] && er == gr.ptrs[a.id],
                "Add* returns registered slot");
        if (a.id == 100) { firstAtomicO = eo; firstAtomicR = er; }
        // Vehicle element: structure ptr + remaps normalized too.
        if (a.id == 107)
            cmpRaw(c, eo, er, a.size, a.what,
                   {0, 0x30, 0x40, 0x90, 0x688, 0x690, 0x698, 0x6A0});
        else
            cmpRaw(c, eo, er, a.size, a.what, {0, 0x30, 0x40});
    }

    if (upto < 2) return; // split checkpoint
    // Lookup by hash/name with cursor seeding.
    const struct { int id; const char* name; } named[] = {
        {100, "alpha"}, {101, "bravo"}, {106, "charlie"}, {108, "delta"},
    };
    for (auto& n : named) {
        putp<uint32_t>(go.ptrs[n.id], 0x08, upperKey(n.name));
        putp<uint32_t>(gr.ptrs[n.id], 0x08, upperKey(n.name));
    }
    auto slotId = [&](ModelGlobals& g, void* p) {
        if (!p) return -1;
        for (int i = 0; i < 20000; ++i)
            if (g.ptrs[i] == p) return i;
        return -2;
    };
    for (int cursor : {0, 100, 105, 19999}) {
        *go.cursor = cursor;
        *gr.cursor = cursor;
        int idO = -99, idR = -99;
        void* hitO = oGet("CHARLIE", &idO);
        void* hitR = rGet("CHARLIE", &idR);
        c.expectEq<int>(slotId(go, hitO), slotId(gr, hitR),
                        "GetModelInfo hit slot");
        c.expectEq<int>(idO, idR, "GetModelInfo hit id");
        c.expectEq<int32_t>(*go.cursor, *gr.cursor,
                            "GetModelInfo cursor after hit");
    }
    *go.cursor = 50;
    *gr.cursor = 50;
    int idO = -99, idR = -99;
    c.check(oGet("missing", &idO) == nullptr &&
                rGet("missing", &idR) == nullptr,
            "GetModelInfo miss");
    c.expectEq<int>(idO, idR, "GetModelInfo miss id untouched");
    c.expectEq<int32_t>(*go.cursor, *gr.cursor,
                        "GetModelInfo miss cursor untouched");
    uint16_t uO = 777, uR = 777;
    void* uHitO = oGetU16("bravo", &uO);
    void* uHitR = rGetU16("bravo", &uR);
    c.expectEq<int>(slotId(go, uHitO), slotId(gr, uHitR),
                    "GetModelInfoUInt16 hit slot");
    c.expectEq<int>(uO, uR, "GetModelInfoUInt16 hit id");
    uO = 777;
    uR = 777;
    c.check(oGetU16("missing", &uO) == nullptr &&
                rGetU16("missing", &uR) == nullptr,
            "GetModelInfoUInt16 miss");
    c.expectEq<int>(uO, uR, "GetModelInfoUInt16 miss id 0");
    idO = -99;
    idR = -99;
    void* hO = oGetHash(upperKey("delta"), &idO);
    void* hR = rGetHash(upperKey("delta"), &idR);
    c.expectEq<int>(slotId(go, hO), slotId(gr, hR),
                    "GetModelInfoFromHashKey slot");
    c.expectEq<int>(idO, idR, "GetModelInfoFromHashKey id");
    c.check(oGetHash(0xDEADBEEF, &idO) == nullptr &&
                rGetHash(0xDEADBEEF, &idR) == nullptr,
            "GetModelInfoFromHashKey miss");
    c.expectEq<int>(slotId(go, oGetRange("alpha", 90, 110)),
                    slotId(gr, rGetRange("alpha", 90, 110)),
                    "GetModelInfo range hit");
    c.check(oGetRange("alpha", 101, 110) == nullptr &&
                rGetRange("alpha", 101, 110) == nullptr,
            "GetModelInfo range excludes");
    c.check(oGetRange("alpha", 110, 90) == nullptr &&
                rGetRange("alpha", 110, 90) == nullptr,
            "GetModelInfo range start>end");

    if (upto < 3) return; // split checkpoint
    // GetModelInfoFast through a hand-built accelerator buffer
    // (array ptr 0x00, cursor uint16 0x08).
    uint16_t idsO[4] = {106, 0xFFFF, 999, 100};
    uint16_t idsR[4] = {106, 0xFFFF, 999, 100};
    Bytes accO = zero(0x20), accR = zero(0x20);
    put<void*>(accO, 0, idsO);
    put<void*>(accR, 0, idsR);
    idO = -99;
    idR = -99;
    c.expectEq<int>(slotId(go, oGetFast(accO.data(), "charlie", &idO)),
                    slotId(gr, rGetFast(accR.data(), "charlie", &idR)),
                    "GetModelInfoFast hit");
    c.expectEq<int>(idO, idR, "GetModelInfoFast id");
    c.check(oGetFast(accO.data(), "charlie", &idO) == nullptr &&
                rGetFast(accR.data(), "charlie", &idR) == nullptr,
            "GetModelInfoFast 0xFFFF");
    c.check(oGetFast(accO.data(), "charlie", &idO) == nullptr &&
                rGetFast(accR.data(), "charlie", &idR) == nullptr,
            "GetModelInfoFast empty slot");
    c.check(oGetFast(accO.data(), "bravo", &idO) == nullptr &&
                rGetFast(accR.data(), "bravo", &idR) == nullptr,
            "GetModelInfoFast hash mismatch");
    cmp(c, accO, accR, "accelerator cursor after fast", {0});

    // Is*Model over vehicle types + empty/non-vehicle slots.
    IsFn isO[] = {oIsCar, oIsMonster, oIsQuad, oIsHeli, oIsPlane,
                  oIsBoat, oIsTrain, oIsFake, oIsBike, oIsBmx, oIsTrailer};
    IsFn isR[] = {rIsCar, rIsMonster, rIsQuad, rIsHeli, rIsPlane,
                  rIsBoat, rIsTrain, rIsFake, rIsBike, rIsBmx, rIsTrailer};
    const int types[] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11};
    for (int t : types) {
        putp<int32_t>(go.ptrs[107], 0x6C, t);
        putp<int32_t>(gr.ptrs[107], 0x6C, t);
        for (int i = 0; i < 11; ++i)
            c.expectEq<int>(isO[i](107) & 0xFF, isR[i](107) & 0xFF,
                            "Is*Model vehicle type");
        c.expectEq<int>(oIsVehType(107), rIsVehType(107),
                        "IsVehicleModelType");
    }
    for (int i = 0; i < 11; ++i) {
        c.expectEq<int>(isO[i](999) & 0xFF, isR[i](999) & 0xFF,
                        "Is*Model empty slot");
        c.expectEq<int>(isO[i](100) & 0xFF, isR[i](100) & 0xFF,
                        "Is*Model non-vehicle");
    }
    c.expectEq<int>(oIsVehType(999), rIsVehType(999),
                    "IsVehicleModelType empty");
    c.expectEq<int>(oIsVehType(100), rIsVehType(100),
                    "IsVehicleModelType non-vehicle");
    c.expectEq<int>(oIsVehType(20000), rIsVehType(20000),
                    "IsVehicleModelType out of range");

    if (upto < 4) return; // split checkpoint
    // ReInit2dEffects resets every registered element.
    for (int id : {100, 106, 374}) {
        putp<int16_t>(go.ptrs[id], 0x28, 5);
        putp<int16_t>(gr.ptrs[id], 0x28, 5);
        putp<uint8_t>(go.ptrs[id], 0x27, 3);
        putp<uint8_t>(gr.ptrs[id], 0x27, 3);
    }
    oReInit();
    rReInit();
    for (int id : {100, 106, 374})
        cmpRaw(c, go.ptrs[id], gr.ptrs[id], 0x48, "ReInit2dEffects",
               {0, 0x30, 0x40});

    // ShutDown: all elements RW/col-safe; counts reset so the next
    // AddAtomicModel reuses the first element. ptrs/cursor survive.
    for (int id = 100; id <= 108; ++id) {
        putp<void*>(go.ptrs[id], 0x40, nullptr);
        putp<void*>(gr.ptrs[id], 0x40, nullptr);
        putp<void*>(go.ptrs[id], 0x30, nullptr);
        putp<void*>(gr.ptrs[id], 0x30, nullptr);
    }
    putp<void*>(go.ptrs[108], 0x60, nullptr); // ped hit col
    putp<void*>(gr.ptrs[108], 0x60, nullptr);
    putp<void*>(go.ptrs[107], 0x90, nullptr); // vehicle structure
    putp<void*>(gr.ptrs[107], 0x90, nullptr);
    *go.cursor = 4242;
    *gr.cursor = 4242;
    oShutDown();
    rShutDown();
    c.expectEq<int32_t>(*go.cursor, *gr.cursor,
                        "ShutDown keeps cursor");
    c.check(go.ptrs[100] != nullptr && gr.ptrs[100] != nullptr,
            "ShutDown keeps ptrs");
    cmpRaw(c, go.ptrs[100], gr.ptrs[100], 0x48, "ShutDown atomic elem",
           {0});
    void* againO = oAddAtomic(200);
    void* againR = rAddAtomic(200);
    // First store element was dummy 374's element (Initialise ran
    // first); identity is against that slot, still registered.
    c.check(againO == go.ptrs[374] && againR == gr.ptrs[374],
            "AddAtomicModel after ShutDown reuses first element");
    (void)firstAtomicO;
    (void)firstAtomicR;
}
} // namespace

DT_TEST(models, model_info_pool_lookup_2,
        "_ZN10CModelInfo10InitialiseEv",
        "_ZN10CModelInfo14AddAtomicModelEi",
        "_ZN10CModelInfo24PrintModelInfoStoreUsageEv",
        "_ZN10CModelInfo20AddDamageAtomicModelEi",
        "_ZN10CModelInfo17AddLodAtomicModelEi",
        "_ZN10CModelInfo12AddTimeModelEi",
        "_ZN10CModelInfo15AddLodTimeModelEi",
        "_ZN10CModelInfo14AddWeaponModelEi",
        "_ZN10CModelInfo13AddClumpModelEi",
        "_ZN10CModelInfo15AddVehicleModelEi",
        "_ZN10CModelInfo11AddPedModelEi") {
    case_model_info_pool_lookup_upto(c, 1);
}

DT_TEST(models, model_info_pool_lookup_3,
        "_ZN10CModelInfo12GetModelInfoEPKcPi",
        "_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi",
        "_ZN10CModelInfo18GetModelInfoUInt16EPKcPt",
        "_ZN10CModelInfo12GetModelInfoEPKcii") {
    case_model_info_pool_lookup_upto(c, 2);
}

DT_TEST(models, model_info_pool_lookup_4,
        "_ZN10CModelInfo16GetModelInfoFastEP21CModelInfoAcceleratorPKcPi",
        "_ZN10CModelInfo11IsBoatModelEi",
        "_ZN10CModelInfo10IsCarModelEi",
        "_ZN10CModelInfo12IsTrainModelEi",
        "_ZN10CModelInfo11IsHeliModelEi",
        "_ZN10CModelInfo12IsPlaneModelEi",
        "_ZN10CModelInfo11IsBikeModelEi",
        "_ZN10CModelInfo16IsFakePlaneModelEi",
        "_ZN10CModelInfo19IsMonsterTruckModelEi",
        "_ZN10CModelInfo15IsQuadBikeModelEi",
        "_ZN10CModelInfo10IsBmxModelEi",
        "_ZN10CModelInfo14IsTrailerModelEi",
        "_ZN10CModelInfo18IsVehicleModelTypeEi") {
    case_model_info_pool_lookup_upto(c, 3);
}

DT_TEST(models, model_info_pool_lookup_5,
        "_ZN10CModelInfo15ReInit2dEffectsEv",
        "_ZN10CModelInfo8ShutDownEv") {
    case_model_info_pool_lookup_upto(c, 4);
}

// ==================================================================
// MODELS: accelerator + vehicle model info + linked upgrades/structure
// ==================================================================
namespace {
void case_accelerator_vehicle_model_info_upto(dt::Ctx& c, int upto) {
    ModelGlobals go, gr;
    if (!resolveModelGlobals(c, go, gr)) return;
    // Weather + wheel-upgrade globals.
    uint16_t *oldWO, *oldWR, *newWO, *newWR;
    int16_t *numWheelO, *numWheelR; // ms_numWheelUpgrades is int16[4]
    int16_t *wheelsO, *wheelsR;
    bool ok = true;
    ok = D(c, "_ZN8CWeather14OldWeatherTypeE", oldWO, oldWR) && ok;
    ok = D(c, "_ZN8CWeather14NewWeatherTypeE", newWO, newWR) && ok;
    ok = D(c, "_ZN17CVehicleModelInfo19ms_numWheelUpgradesE", numWheelO,
           numWheelR) && ok;
    ok = D(c, "_ZN17CVehicleModelInfo16ms_upgradeWheelsE", wheelsO,
           wheelsR) && ok;
    if (!ok) return;

    VoidThis oAccC1, rAccC1, oAccC2, rAccC2, oAccInit, rAccInit,
        oAccD1, rAccD1, oAccD2, rAccD2, oAlloc, rAlloc, oFree, rFree;
    using AddIdFn = void (*)(void*, uint16_t);
    AddIdFn oAddId, rAddId;
    using NextIdFn = uint16_t (*)(void*);
    NextIdFn oNextId, rNextId;
    using GetEntryFn = void (*)(void*, void**, int*, char*);
    GetEntryFn oGetEntry, rGetEntry;
    ok = true;
    ok = F(c, "_ZN21CModelInfoAcceleratorC1Ev", oAccC1, rAccC1) && ok;
    ok = F(c, "_ZN21CModelInfoAcceleratorC2Ev", oAccC2, rAccC2) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator4InitEv", oAccInit, rAccInit) && ok;
    ok = F(c, "_ZN21CModelInfoAcceleratorD1Ev", oAccD1, rAccD1) && ok;
    ok = F(c, "_ZN21CModelInfoAcceleratorD2Ev", oAccD2, rAccD2) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator17AllocModelInfoIdsEv", oAlloc, rAlloc) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator16FreeModelInfoIdsEv", oFree, rFree) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator14AddModelInfoIdEt", oAddId, rAddId) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator18GetNextModelInfoIdEv", oNextId, rNextId) && ok;
    ok = F(c, "_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc", oGetEntry, rGetEntry) && ok;
    if (!ok) return;

    Bytes o = pat(0x20, 59), r = pat(0x20, 59);
    oAccC1(o.data());
    rAccC1(r.data());
    cmp(c, o, r, "accelerator C1");
    o = pat(0x20, 59);
    r = pat(0x20, 59);
    oAccC2(o.data());
    rAccC2(r.data());
    cmp(c, o, r, "accelerator C2");
    o = pat(0x20, 61);
    r = pat(0x20, 61);
    oAccInit(o.data());
    rAccInit(r.data());
    cmp(c, o, r, "accelerator Init");
    oAlloc(o.data());
    rAlloc(r.data());
    uint16_t* arrO = get<uint16_t*>(o, 0);
    uint16_t* arrR = get<uint16_t*>(r, 0);
    c.check(arrO != nullptr && arrR != nullptr, "AllocModelInfoIds ptr");
    c.expectMem(arrO, arrR, 0xA08C, "AllocModelInfoIds zeroed");
    cmp(c, o, r, "accelerator after alloc", {0});
    for (uint16_t id : {uint16_t(100), uint16_t(106), uint16_t(0xFFFF),
                        uint16_t(7)}) {
        oAddId(o.data(), id);
        rAddId(r.data(), id);
    }
    cmp(c, o, r, "AddModelInfoId cursor", {0});
    c.expectMem(arrO, arrR, 16, "AddModelInfoId entries");
    if (upto < 1) return; // split checkpoint
    // GetEntry file-found path consumes ids via GetModelInfoFast;
    // seed a named element at slot 100 of each table.
    Bytes elemO = pat(0x48, 67), elemR = pat(0x48, 67);
    put<uint32_t>(elemO, 0x08, upperKey("alpha"));
    put<uint32_t>(elemR, 0x08, upperKey("alpha"));
    void* savedO = go.ptrs[100];
    void* savedR = gr.ptrs[100];
    go.ptrs[100] = elemO.data();
    gr.ptrs[100] = elemR.data();
    put<uint16_t>(o, 0x08, 0);
    put<uint16_t>(r, 0x08, 0);
    put<uint8_t>(o, 0x1F, 1);
    put<uint8_t>(r, 0x1F, 1);
    void* infoO = nullptr;
    void* infoR = nullptr;
    int idO = -99, idR = -99;
    char nameBuf[] = "alpha";
    oGetEntry(o.data(), &infoO, &idO, nameBuf);
    rGetEntry(r.data(), &infoR, &idR, nameBuf);
    c.check(infoO == elemO.data() && infoR == elemR.data(),
            "GetEntry file-found hit");
    c.expectEq<int>(idO, idR, "GetEntry file-found id");
    // GetEntry record path: lookup by name, append id / 0xFFFF.
    put<uint8_t>(o, 0x1F, 0);
    put<uint8_t>(r, 0x1F, 0);
    put<uint16_t>(o, 0x08, 10);
    put<uint16_t>(r, 0x08, 10);
    *go.cursor = 0;
    *gr.cursor = 0;
    oGetEntry(o.data(), &infoO, &idO, nameBuf);
    rGetEntry(r.data(), &infoR, &idR, nameBuf);
    c.check(infoO == elemO.data() && infoR == elemR.data(),
            "GetEntry record hit");
    char missBuf[] = "missing";
    oGetEntry(o.data(), &infoO, &idO, missBuf);
    rGetEntry(r.data(), &infoR, &idR, missBuf);
    c.check(infoO == nullptr && infoR == nullptr, "GetEntry record miss");
    cmp(c, o, r, "accelerator after GetEntry", {0});
    c.expectMem(arrO, arrR, 32, "GetEntry recorded ids");
    put<uint16_t>(o, 0x08, 0);
    put<uint16_t>(r, 0x08, 0);
    for (int i = 0; i < 4; ++i)
        c.expectEq<int>(oNextId(o.data()), rNextId(r.data()),
                        "GetNextModelInfoId");
    cmp(c, o, r, "accelerator after next-id", {0});
    oFree(o.data());
    rFree(r.data());
    cmp(c, o, r, "FreeModelInfoIds");
    oAccD1(o.data());
    rAccD1(r.data());
    cmp(c, o, r, "accelerator D1");
    oAccD2(o.data());
    rAccD2(r.data());
    cmp(c, o, r, "accelerator D2");
    go.ptrs[100] = savedO;
    gr.ptrs[100] = savedR;

    // --- vehicle model info ---
    VoidThis oVC1, rVC1, oVC2, rVC2, oVInit, rVInit, oVDel, rVDel,
        oVConv, rVConv;
    IntThis oVType, rVType, oNumRemaps, rNumRemaps;
    PtrThis oPlateGet, rPlateGet;
    using SetAnimFn = void (*)(void*, const char*);
    SetAnimFn oVSetAnim, rVSetAnim;
    U64This oVAnimIdx, rVAnimIdx;
    using ColourFn = void (*)(void*, uint8_t, uint8_t, uint8_t, uint8_t);
    ColourFn oSetColour, rSetColour;
    using ChooseColourFn = void (*)(void*, uint8_t&, uint8_t&, uint8_t&,
                                    uint8_t&, int);
    ChooseColourFn oChooseColour, rChooseColour;
    using RemapFn = void (*)(void*, const char*);
    RemapFn oAddRemap, rAddRemap;
    // Wheel-upgrade accessors are static: no `this` (passing
    // one shifted wheelClass/id, r5 accelerator_4..6 crash).
    using WheelAddFn = void (*)(int, int);
    WheelAddFn oWheelAdd, rWheelAdd;
    using WheelNumFn = int (*)(int);
    WheelNumFn oWheelNum, rWheelNum;
    using WheelGetFn = int (*)(int, int);
    WheelGetFn oWheelGet, rWheelGet;
    using PlateSetFn = void (*)(void*, char*);
    PlateSetFn oPlateSet, rPlateSet;
    using UpgradeAvailFn = bool (*)(void*, int);
    UpgradeAvailFn oUpgradeAvail, rUpgradeAvail;
    using ResetMatFn = void (*)(void*, void*);
    ResetMatFn oResetMat, rResetMat;
    using VoidFn = void (*)();
    VoidFn oShutLight, rShutLight, oDelColTex, rDelColTex;
    ok = true;
    ok = F(c, "_ZN17CVehicleModelInfoC1Ev", oVC1, rVC1) && ok;
    ok = F(c, "_ZN17CVehicleModelInfoC2Ev", oVC2, rVC2) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo4InitEv", oVInit, rVInit) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo12GetModelTypeEv", oVType, rVType) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo11SetAnimFileEPKc", oVSetAnim, rVSetAnim) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo20ConvertAnimFileIndexEv", oVConv, rVConv) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo16GetAnimFileIndexEv", oVAnimIdx, rVAnimIdx) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo14DeleteRwObjectEv", oVDel, rVDel) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo16SetVehicleColourEhhhh", oSetColour, rSetColour) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i", oChooseColour, rChooseColour) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo12GetNumRemapsEv", oNumRemaps, rNumRemaps) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo8AddRemapEPKc", oAddRemap, rAddRemap) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo15AddWheelUpgradeEii", oWheelAdd, rWheelAdd) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo19GetNumWheelUpgradesEi", oWheelNum, rWheelNum) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo15GetWheelUpgradeEii", oWheelGet, rWheelGet) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc", oPlateSet, rPlateSet) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo21GetCustomCarPlateTextEv", oPlateGet, rPlateGet) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo18IsUpgradeAvailableE18VehicleUpgradePosn", oUpgradeAvail, rUpgradeAvail) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo22ResetEditableMaterialsEP7RpClump", oResetMat, rResetMat) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo20ShutdownLightTextureEv", oShutLight, rShutLight) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo27DeleteVehicleColourTexturesEv", oDelColTex, rDelColTex) && ok;
    if (!ok) return;

    if (upto < 2) return; // split checkpoint
    Bytes vo = pat(0x6B0, 71), vr = pat(0x6B0, 71);
    oVC1(vo.data());
    rVC1(vr.data());
    cmp(c, vo, vr, "vehicle C1", {0});
    vo = pat(0x6B0, 71);
    vr = pat(0x6B0, 71);
    oVC2(vo.data());
    rVC2(vr.data());
    cmp(c, vo, vr, "vehicle C2", {0});
    oVInit(vo.data());
    rVInit(vr.data());
    cmp(c, vo, vr, "vehicle Init", {0});
    c.expectEq<int>(oVType(vo.data()) & 0xFF, rVType(vr.data()) & 0xFF,
                    "vehicle GetModelType");
    // Anim file: name copy, convert, "null" clears (vehicle quirk).
    oVSetAnim(vo.data(), "cars.ifp");
    rVSetAnim(vr.data(), "cars.ifp");
    const char* so =
        reinterpret_cast<const char*>(get<uint64_t>(vo, 0x6A8));
    const char* sr =
        reinterpret_cast<const char*>(get<uint64_t>(vr, 0x6A8));
    c.check(so && sr && std::strcmp(so, sr) == 0, "vehicle SetAnimFile");
    cmp(c, vo, vr, "vehicle SetAnimFile buffer", {0, 0x6A8});
    oVConv(vo.data());
    rVConv(vr.data());
    cmp(c, vo, vr, "vehicle ConvertAnimFileIndex", {0});
    oVSetAnim(vo.data(), "null");
    rVSetAnim(vr.data(), "null");
    cmp(c, vo, vr, "vehicle SetAnimFile null clears", {0});
    c.expectEq<uint64_t>(oVAnimIdx(vo.data()), rVAnimIdx(vr.data()),
                         "vehicle GetAnimFileIndex");
    // CreateInstance TIDAK diuji/diklaim: original (0x45ECD0) dan
    // rev sama-sama deref m_pStructure dan meneruskan clump null
    // ke RpClumpForAllAtomics tanpa cek, jadi jalur RW-null tidak
    // terisolasi; butuh RW clump asli.
    put<void*>(vo, 0x40, nullptr);
    put<void*>(vr, 0x40, nullptr);
    put<void*>(vo, 0x90, nullptr);
    put<void*>(vr, 0x90, nullptr);
    oVDel(vo.data());
    rVDel(vr.data());
    cmp(c, vo, vr, "vehicle DeleteRwObject nulls", {0});
    if (upto < 3) return; // split checkpoint
    // Colours.
    stageMarkModels("accelerator SetVehicleColour orig");
    oSetColour(vo.data(), 3, 5, 7, 9);
    stageMarkModels("accelerator SetVehicleColour rev");
    rSetColour(vr.data(), 3, 5, 7, 9);
    cmp(c, vo, vr, "SetVehicleColour", {0});
    put<uint8_t>(vo, 0x658, 0);
    put<uint8_t>(vr, 0x658, 0);
    uint8_t cO[4] = {9, 9, 9, 9}, cR[4] = {9, 9, 9, 9};
    stageMarkModels("accelerator ChooseColour none orig");
    oChooseColour(vo.data(), cO[0], cO[1], cO[2], cO[3], 1);
    stageMarkModels("accelerator ChooseColour none rev");
    rChooseColour(vr.data(), cR[0], cR[1], cR[2], cR[3], 1);
    c.expectMem(cO, cR, 4, "ChooseVehicleColour none");
    // One possible colour (cheat bytes assumed BSS-zero both sides).
    put<uint8_t>(vo, 0x658, 1);
    put<uint8_t>(vr, 0x658, 1);
    for (int i = 0; i < 4; ++i) {
        put<uint8_t>(vo, 0x638 + i * 8, uint8_t(10 + i));
        put<uint8_t>(vr, 0x638 + i * 8, uint8_t(10 + i));
    }
    put<uint8_t>(vo, 0x659, 0);
    put<uint8_t>(vr, 0x659, 0);
    stageMarkModels("accelerator ChooseColour one orig");
    oChooseColour(vo.data(), cO[0], cO[1], cO[2], cO[3], 1);
    stageMarkModels("accelerator ChooseColour one rev");
    rChooseColour(vr.data(), cR[0], cR[1], cR[2], cR[3], 1);
    c.expectMem(cO, cR, 4, "ChooseVehicleColour one");
    cmp(c, vo, vr, "vehicle after colour choose", {0});
    // Remaps (5th overwrites anim index: quirk, buffer is full-size).
    for (int i = 0; i < 4; ++i) put<void*>(vo, 0x688 + i * 8, nullptr);
    for (int i = 0; i < 4; ++i) put<void*>(vr, 0x688 + i * 8, nullptr);
    const char* remaps[] = {"remap_a", "remap_b", "remap_c", "remap_d",
                            "remap_e"};
    for (const char* name : remaps) {
        stageMarkModels("accelerator remap step");
        c.expectEq<int>(oNumRemaps(vo.data()), rNumRemaps(vr.data()),
                        "GetNumRemaps");
        oAddRemap(vo.data(), name);
        rAddRemap(vr.data(), name);
        cmp(c, vo, vr, "AddRemap", {0});
    }
    // Wheel upgrades on seeded statics.
    for (int i = 0; i < 4; ++i) {
        numWheelO[i] = 0;
        numWheelR[i] = 0;
    }
    std::memset(wheelsO, 0, 4 * 15 * 2);
    std::memset(wheelsR, 0, 4 * 15 * 2);
    stageMarkModels("accelerator wheel add orig");
    oWheelAdd(0, 1073);
    rWheelAdd(0, 1073);
    oWheelAdd(0, 1074);
    rWheelAdd(0, 1074);
    oWheelAdd(3, 1080);
    stageMarkModels("accelerator wheel add rev");
    rWheelAdd(3, 1080);
    stageMarkModels("accelerator wheel get");
    for (int cls = 0; cls < 4; ++cls) {
        c.expectEq<int>(oWheelNum(cls), rWheelNum(cls),
                        "GetNumWheelUpgrades");
        for (int i = 0; i < 3; ++i)
            c.expectEq<int>(oWheelGet(cls, i), rWheelGet(cls, i),
                            "GetWheelUpgrade");
    }
    if (upto < 4) return; // split checkpoint
    // Custom plate.
    char plate[] = "AB12CD34EF";
    oPlateSet(vo.data(), plate);
    rPlateSet(vr.data(), plate);
    cmp(c, vo, vr, "SetCustomCarPlateText long", {0});
    char* pO = static_cast<char*>(oPlateGet(vo.data()));
    char* pR = static_cast<char*>(rPlateGet(vr.data()));
    c.expectEq<int64_t>(pO - reinterpret_cast<char*>(vo.data()),
                        pR - reinterpret_cast<char*>(vr.data()),
                        "GetCustomCarPlateText offset");
    oPlateSet(vo.data(), nullptr);
    rPlateSet(vr.data(), nullptr);
    cmp(c, vo, vr, "SetCustomCarPlateText null", {0});
    c.check(oPlateGet(vo.data()) == nullptr &&
                rPlateGet(vr.data()) == nullptr,
            "GetCustomCarPlateText empty null");
    // IsUpgradeAvailable over a fake structure.
    Bytes fakeStruct = pat(0x360, 73);
    put<void*>(vo, 0x90, fakeStruct.data());
    put<void*>(vr, 0x90, fakeStruct.data());
    for (int pos = 0; pos < 18; ++pos) {
        int16_t parent = (pos % 3 == 0) ? int16_t(-1) : int16_t(pos);
        put<int16_t>(fakeStruct, 0xB4 + pos * 0x20 + 0x1C, parent);
        c.expectEq<int>(oUpgradeAvail(vo.data(), pos) ? 1 : 0,
                        rUpgradeAvail(vr.data(), pos) ? 1 : 0,
                        "IsUpgradeAvailable");
    }
    put<void*>(vo, 0x90, nullptr);
    put<void*>(vr, 0x90, nullptr);
    oResetMat(vo.data(), nullptr);
    rResetMat(vr.data(), nullptr);
    cmp(c, vo, vr, "ResetEditableMaterials empty list", {0});
    oShutLight();
    rShutLight();
    oDelColTex();
    rDelColTex();
    c.check(true, "ShutdownLightTexture/DeleteVehicleColourTextures");

    // Linked upgrade list + vehicle structure.
    using AddLinkFn = void (*)(void*, int16_t, int16_t);
    AddLinkFn oAddLink, rAddLink;
    using FindOtherFn = int16_t (*)(void*, int16_t);
    FindOtherFn oFindOther, rFindOther;
    VoidThis oStructC1, rStructC1, oStructC2, rStructC2, oStructD1,
        rStructD1, oStructD2, rStructD2;
    ok = true;
    ok = F(c, "_ZN17CVehicleModelInfo18CLinkedUpgradeList14AddUpgradeLinkEss", oAddLink, rAddLink) && ok;
    ok = F(c, "_ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs", oFindOther, rFindOther) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo17CVehicleStructureC1Ev", oStructC1, rStructC1) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo17CVehicleStructureC2Ev", oStructC2, rStructC2) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo17CVehicleStructureD1Ev", oStructD1, rStructD1) && ok;
    ok = F(c, "_ZN17CVehicleModelInfo17CVehicleStructureD2Ev", oStructD2, rStructD2) && ok;
    if (!ok) return;
    Bytes lo = zero(0x7C), lr = zero(0x7C);
    const int16_t links[][2] = {{100, 200}, {300, 100}, {400, 500},
                                {200, 600}};
    for (auto& l : links) {
        oAddLink(lo.data(), l[0], l[1]);
        rAddLink(lr.data(), l[0], l[1]);
    }
    cmp(c, lo, lr, "AddUpgradeLink");
    for (int16_t q : {int16_t(100), int16_t(200), int16_t(500),
                      int16_t(600), int16_t(999), int16_t(-1)})
        c.expectEq<int>(oFindOther(lo.data(), q), rFindOther(lr.data(), q),
                        "FindOtherUpgrade");
    // r6 diff @180: orig ctor (0x45DD34) writes only
    // m_positions, upgrade parentCompId (-1) and the tail;
    // upgrade posn+quat (+0xB4+i*0x20, 0x1C bytes) stay
    // uninitialised, rev CVector/CQuaternion NSDMIs zero
    // them. Mask exactly those bytes; parentCompId at
    // +0x1C of each upgrade is still compared.
    auto cmpStruct = [&](const Bytes& a, const Bytes& b,
                         const char* what) {
        Bytes x = a, y = b;
        for (int i = 0; i < 18; ++i) {
            std::memset(x.data() + 0xB4 + i * 0x20, 0, 0x1C);
            std::memset(y.data() + 0xB4 + i * 0x20, 0, 0x1C);
        }
        cmp(c, x, y, what);
    };
    Bytes so2 = pat(0x360, 79), sr2 = pat(0x360, 79);
    oStructC1(so2.data());
    rStructC1(sr2.data());
    cmpStruct(so2, sr2, "CVehicleStructure C1");
    so2 = pat(0x360, 79);
    sr2 = pat(0x360, 79);
    oStructC2(so2.data());
    rStructC2(sr2.data());
    cmpStruct(so2, sr2, "CVehicleStructure C2");
    put<int8_t>(so2, 0x358, 0);
    put<int8_t>(sr2, 0x358, 0);
    oStructD1(so2.data());
    rStructD1(sr2.data());
    cmpStruct(so2, sr2, "CVehicleStructure D1 empty");
    oStructD2(so2.data());
    rStructD2(sr2.data());
    cmpStruct(so2, sr2, "CVehicleStructure D2 empty");

    if (upto < 5) return; // split checkpoint
    // Component rules (free functions).
    using CountFn = int (*)(int);
    CountFn oCount, rCount;
    using ListFn = int (*)(uint32_t, int, int*);
    ListFn oList, rList;
    using ValidFn = bool (*)(int);
    ValidFn oValid, rValid;
    ok = true;
    ok = F(c, "_Z16CountCompsInRulei", oCount, rCount) && ok;
    ok = F(c, "_Z33GetListOfComponentsNotUsedByRulesjiPi", oList, rList) && ok;
    ok = F(c, "_Z15IsValidCompRulei", oValid, rValid) && ok;
    if (!ok) return;
    for (int v : {0, 0xF, 0xFF, 0x123, 0xFFFF, 0x1F2F3, 0x44444})
        c.expectEq<int>(oCount(v), rCount(v), "CountCompsInRule");
    const uint32_t ruleSets[] = {0, 0x00001012, 0x20003045, 0x00004000,
                                 0x1000FFFF, 0x30002143, 0xFFFFFFFFu};
    for (uint32_t rules : ruleSets) {
        // Nibbles must stay <=5 or 0xF outside rule fields; skip the
        // all-0xF set's comp fields are 0xF, which is allowed.
        int outO[8], outR[8];
        std::memset(outO, 0x5A, sizeof outO);
        std::memset(outR, 0x5A, sizeof outR);
        *oldWO = 0;
        *oldWR = 0;
        *newWO = 0;
        *newWR = 0;
        int nO = oList(rules, 6, outO);
        int nR = rList(rules, 6, outR);
        c.expectEq<int>(nO, nR, "GetListOfComponentsNotUsedByRules n");
        c.expectMem(outO, outR, sizeof outO,
                    "GetListOfComponentsNotUsedByRules out");
    }
    for (int rule = -1; rule <= 5; ++rule) {
        for (int w : {0, 8, 16, 3}) {
            *oldWO = uint16_t(w);
            *oldWR = uint16_t(w);
            *newWO = 0;
            *newWR = 0;
            c.expectEq<int>(oValid(rule) ? 1 : 0, rValid(rule) ? 1 : 0,
                            "IsValidCompRule old");
            *oldWO = 0;
            *oldWR = 0;
            *newWO = uint16_t(w);
            *newWR = uint16_t(w);
            c.expectEq<int>(oValid(rule) ? 1 : 0, rValid(rule) ? 1 : 0,
                            "IsValidCompRule new");
        }
    }
}
} // namespace

DT_TEST(models, accelerator_vehicle_model_info_1,
        "_ZN21CModelInfoAcceleratorC1Ev",
        "_ZN21CModelInfoAcceleratorC2Ev",
        "_ZN21CModelInfoAccelerator4InitEv",
        "_ZN21CModelInfoAccelerator17AllocModelInfoIdsEv",
        "_ZN21CModelInfoAccelerator14AddModelInfoIdEt") {
    case_accelerator_vehicle_model_info_upto(c, 0);
}

DT_TEST(models, accelerator_vehicle_model_info_2,
        "_ZN21CModelInfoAcceleratorD1Ev",
        "_ZN21CModelInfoAcceleratorD2Ev",
        "_ZN21CModelInfoAccelerator16FreeModelInfoIdsEv",
        "_ZN21CModelInfoAccelerator18GetNextModelInfoIdEv",
        "_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc") {
    case_accelerator_vehicle_model_info_upto(c, 1);
}

DT_TEST(models, accelerator_vehicle_model_info_3,
        "_ZN17CVehicleModelInfoC1Ev",
        "_ZN17CVehicleModelInfoC2Ev",
        "_ZN17CVehicleModelInfo4InitEv",
        "_ZN17CVehicleModelInfo12GetModelTypeEv",
        "_ZN17CVehicleModelInfo11SetAnimFileEPKc",
        "_ZN17CVehicleModelInfo20ConvertAnimFileIndexEv",
        "_ZN17CVehicleModelInfo16GetAnimFileIndexEv",
        "_ZN17CVehicleModelInfo14DeleteRwObjectEv") {
    case_accelerator_vehicle_model_info_upto(c, 2);
}

DT_TEST(models, accelerator_vehicle_model_info_4,
        "_ZN17CVehicleModelInfo16SetVehicleColourEhhhh",
        "_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i",
        "_ZN17CVehicleModelInfo12GetNumRemapsEv",
        "_ZN17CVehicleModelInfo8AddRemapEPKc",
        "_ZN17CVehicleModelInfo15AddWheelUpgradeEii",
        "_ZN17CVehicleModelInfo19GetNumWheelUpgradesEi",
        "_ZN17CVehicleModelInfo15GetWheelUpgradeEii") {
    case_accelerator_vehicle_model_info_upto(c, 3);
}

DT_TEST(models, accelerator_vehicle_model_info_5,
        "_ZN17CVehicleModelInfo18CLinkedUpgradeList14AddUpgradeLinkEss",
        "_ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs",
        "_ZN17CVehicleModelInfo17CVehicleStructureC1Ev",
        "_ZN17CVehicleModelInfo17CVehicleStructureC2Ev",
        "_ZN17CVehicleModelInfo17CVehicleStructureD1Ev",
        "_ZN17CVehicleModelInfo17CVehicleStructureD2Ev",
        "_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc",
        "_ZN17CVehicleModelInfo21GetCustomCarPlateTextEv",
        "_ZN17CVehicleModelInfo18IsUpgradeAvailableE18VehicleUpgradePosn",
        "_ZN17CVehicleModelInfo22ResetEditableMaterialsEP7RpClump",
        "_ZN17CVehicleModelInfo20ShutdownLightTextureEv",
        "_ZN17CVehicleModelInfo27DeleteVehicleColourTexturesEv") {
    case_accelerator_vehicle_model_info_upto(c, 4);
}

DT_TEST(models, accelerator_vehicle_model_info_6,
        "_Z16CountCompsInRulei",
        "_Z33GetListOfComponentsNotUsedByRulesjiPi",
        "_Z15IsValidCompRulei") {
    case_accelerator_vehicle_model_info_upto(c, 5);
}

// ==================================================================
// SAVELOAD: work buffer + data fence (fence off for _Save/_Load:
// rev TU binds UseDataFence/AddDataFence to the original, see header)
// ==================================================================
namespace {
struct WorkSide {
    Bytes buf = pat(4096, 83);
    uint8_t** bufGlobal = nullptr; // _ms_WorkBuffer
    uint32_t* pos = nullptr;
    uint32_t* size = nullptr;
    uint8_t* failed = nullptr;
    uint32_t* filePos = nullptr;
    uint32_t* fileSize = nullptr;
    uint8_t* useFence = nullptr;
    int32_t* saveCount = nullptr;
    int32_t* loadCount = nullptr;
    int16_t* dataFence = nullptr;
    void seed(uint32_t p, uint32_t s, bool f) {
        *bufGlobal = buf.data();
        *pos = p;
        *size = s;
        *failed = f ? 1 : 0;
    }
};
bool resolveWork(dt::Ctx& c, WorkSide& o, WorkSide& r) {
    bool ok = true;
    ok = D(c, "_ZN19CGenericGameStorage14_ms_WorkBufferE", o.bufGlobal,
           r.bufGlobal) && ok;
    ok = D(c, "_ZN19CGenericGameStorage16ms_WorkBufferPosE", o.pos,
           r.pos) && ok;
    ok = D(c, "_ZN19CGenericGameStorage17ms_WorkBufferSizeE", o.size,
           r.size) && ok;
    ok = D(c, "_ZN19CGenericGameStorage10ms_bFailedE", o.failed,
           r.failed) && ok;
    ok = D(c, "_ZN19CGenericGameStorage10ms_FilePosE", o.filePos,
           r.filePos) && ok;
    ok = D(c, "_ZN19CGenericGameStorage11ms_FileSizeE", o.fileSize,
           r.fileSize) && ok;
    ok = D(c, "UseDataFence", o.useFence, r.useFence) && ok;
    ok = D(c, "currentSaveFenceCount", o.saveCount, r.saveCount) && ok;
    ok = D(c, "currentLoadFenceCount", o.loadCount, r.loadCount) && ok;
    ok = D(c, "DataFence", o.dataFence, r.dataFence) && ok;
    return ok;
}
} // namespace

DT_TEST(saveload, workbuffer_fence,
        "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
        "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
        "_ZN19CGenericGameStorage14SaveWorkBufferEb",
        "_ZN19CGenericGameStorage14LoadWorkBufferEv",
        "_Z15ResetFenceCountv",
        "_Z12AddDataFencev",
        "_Z13ReadDataFencev",
        "_Z22SaveSomeStaticSettingsv",
        "_Z22LoadSomeStaticSettingsv") {
    WorkSide wo, wr;
    if (!resolveWork(c, wo, wr)) return;
    // Tiap DSO punya TotalLoadSize sendiri (orig 0xC885D4,
    // rev rev_TotalLoadSize; TERAMATI nm batch36 -- asumsi
    // lama "rev tidak punya" salah, delta rev selalu 0).
    int32_t* totalLoadO = c.orig<int32_t*>("TotalLoadSize");
    int32_t* totalLoadR = c.rev<int32_t*>("TotalLoadSize");
    c.check(totalLoadO != nullptr && totalLoadR != nullptr,
            "TotalLoadSize resolve");
    if (!totalLoadO || !totalLoadR) return;
    using SaveFn = bool (*)(void*, int);
    SaveFn oSave, rSave, oLoad, rLoad;
    using SaveBufFn = bool (*)(bool);
    SaveBufFn oSaveBuf, rSaveBuf;
    using LoadBufFn = bool (*)();
    LoadBufFn oLoadBuf, rLoadBuf;
    using VoidFn = void (*)();
    VoidFn oReset, rReset, oAddFence, rAddFence, oReadFence, rReadFence,
        oSaveStatic, rSaveStatic, oLoadStatic, rLoadStatic;
    bool ok = true;
    ok = F(c, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi", oSave, rSave) && ok;
    ok = F(c, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi", oLoad, rLoad) && ok;
    ok = F(c, "_ZN19CGenericGameStorage14SaveWorkBufferEb", oSaveBuf, rSaveBuf) && ok;
    ok = F(c, "_ZN19CGenericGameStorage14LoadWorkBufferEv", oLoadBuf, rLoadBuf) && ok;
    ok = F(c, "_Z15ResetFenceCountv", oReset, rReset) && ok;
    ok = F(c, "_Z12AddDataFencev", oAddFence, rAddFence) && ok;
    ok = F(c, "_Z13ReadDataFencev", oReadFence, rReadFence) && ok;
    ok = F(c, "_Z22SaveSomeStaticSettingsv", oSaveStatic, rSaveStatic) && ok;
    ok = F(c, "_Z22LoadSomeStaticSettingsv", oLoadStatic, rLoadStatic) && ok;
    if (!ok) return;

    auto resetSides = [&](uint32_t p, uint32_t s, bool failed) {
        wo.buf = pat(4096, 83);
        wr.buf = pat(4096, 83);
        wo.seed(p, s, failed);
        wr.seed(p, s, failed);
        *wo.useFence = 0;
        *wr.useFence = 0;
    };
    Bytes payload = pat(512, 89);

    // Save: normal, zero, negative, failed.
    for (int sz : {64, 1, 0, -5, 512}) {
        resetSides(16, 4096, false);
        bool ro = oSave(payload.data(), sz);
        bool rr = rSave(payload.data(), sz);
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0, "_SaveData ret");
        cmp(c, wo.buf, wr.buf, "_SaveData buffer");
        c.expectEq<uint32_t>(*wo.pos, *wr.pos, "_SaveData pos");
    }
    resetSides(16, 4096, true);
    c.check(!oSave(payload.data(), 64) && !rSave(payload.data(), 64),
            "_SaveData failed ret");
    cmp(c, wo.buf, wr.buf, "_SaveData failed buffer");
    c.expectEq<uint32_t>(*wo.pos, *wr.pos, "_SaveData failed pos");

    // Load: normal, zero, negative, failed (TotalLoadSize delta).
    for (int sz : {64, 1, 0, -5, 512}) {
        resetSides(16, 4096, false);
        Bytes outO = pat(512, 97), outR = pat(512, 97);
        *totalLoadO = 1000;
        bool ro = oLoad(outO.data(), sz);
        int32_t deltaO = *totalLoadO - 1000;
        *totalLoadR = 1000;
        bool rr = rLoad(outR.data(), sz);
        int32_t deltaR = *totalLoadR - 1000;
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0, "_LoadData ret");
        c.expectEq<int32_t>(deltaO, deltaR, "_LoadData TotalLoadSize");
        cmp(c, outO, outR, "_LoadData out");
        c.expectEq<uint32_t>(*wo.pos, *wr.pos, "_LoadData pos");
    }
    resetSides(16, 4096, true);
    {
        Bytes outO = pat(512, 97), outR = pat(512, 97);
        *totalLoadO = 1000;
        bool ro = oLoad(outO.data(), 64);
        int32_t deltaO = *totalLoadO - 1000;
        *totalLoadR = 1000;
        bool rr = rLoad(outR.data(), 64);
        int32_t deltaR = *totalLoadR - 1000;
        c.check(!ro && !rr, "_LoadData failed ret");
        c.expectEq<int32_t>(deltaO, deltaR,
                            "_LoadData failed TotalLoadSize quirk");
        cmp(c, outO, outR, "_LoadData failed out untouched");
    }

    // SaveWorkBuffer / LoadWorkBuffer early paths only (no file IO).
    resetSides(0, 4096, false);
    c.check(oSaveBuf(false) && rSaveBuf(false), "SaveWorkBuffer pos0");
    c.check(oSaveBuf(true) && rSaveBuf(true),
            "SaveWorkBuffer pos0 checksum");
    resetSides(16, 4096, true);
    c.check(!oSaveBuf(false) && !rSaveBuf(false),
            "SaveWorkBuffer failed");
    resetSides(0, 4096, true);
    *wo.filePos = 0;
    *wr.filePos = 0;
    *wo.fileSize = 4096;
    *wr.fileSize = 4096;
    c.check(!oLoadBuf() && !rLoadBuf(), "LoadWorkBuffer failed");
    resetSides(0, 4096, false);
    *wo.filePos = 4096;
    *wr.filePos = 4096;
    *wo.fileSize = 4096;
    *wr.fileSize = 4096;
    c.check(!oLoadBuf() && !rLoadBuf(), "LoadWorkBuffer toRead 0");
    c.expectEq<int>(*wo.failed, *wr.failed,
                    "LoadWorkBuffer toRead0 failed untouched");
    *wo.filePos = 0;
    *wr.filePos = 0;
    *wo.fileSize = 4098; // not multiple of 4, below flush size
    *wr.fileSize = 4098;
    c.check(!oLoadBuf() && !rLoadBuf(), "LoadWorkBuffer toRead unaligned");

    // Fence functions directly (own globals per side).
    resetSides(0, 4096, false);
    *wo.saveCount = 41;
    *wr.saveCount = 41;
    *wo.loadCount = 17;
    *wr.loadCount = 17;
    *wo.dataFence = 0x4000;
    *wr.dataFence = 0x4000;
    *wo.useFence = 1;
    *wr.useFence = 1;
    oAddFence();
    rAddFence();
    cmp(c, wo.buf, wr.buf, "AddDataFence bytes");
    c.expectEq<uint32_t>(*wo.pos, *wr.pos, "AddDataFence pos");
    c.expectEq<int32_t>(*wo.saveCount, *wr.saveCount,
                        "AddDataFence count");
    c.expectEq<int>(*wo.useFence, *wr.useFence,
                    "AddDataFence fence restored");
    oAddFence();
    rAddFence();
    cmp(c, wo.buf, wr.buf, "AddDataFence second");
    // Read back: pos reset to 0, fence bytes consumed/discarded.
    *wo.pos = 0;
    *wr.pos = 0;
    oReadFence();
    rReadFence();
    c.expectEq<uint32_t>(*wo.pos, *wr.pos, "ReadDataFence pos");
    c.expectEq<int32_t>(*wo.loadCount, *wr.loadCount,
                        "ReadDataFence load count untouched");
    c.expectEq<int>(*wo.useFence, *wr.useFence,
                    "ReadDataFence fence restored");
    oReset();
    rReset();
    c.expectEq<int32_t>(*wo.saveCount, *wr.saveCount, "ResetFenceCount save");
    c.expectEq<int32_t>(*wo.loadCount, *wr.loadCount, "ResetFenceCount load");
    // Fence wrap: count + DataFence truncated to uint16.
    resetSides(0, 4096, false);
    *wo.saveCount = 0x7FF0;
    *wr.saveCount = 0x7FF0;
    *wo.dataFence = 0x4000;
    *wr.dataFence = 0x4000;
    oAddFence();
    rAddFence();
    cmp(c, wo.buf, wr.buf, "AddDataFence wrap");

    // Static settings round-trip through the work buffer.
    float *carO, *carR, *pedO, *pedR;
    uint8_t *emergO, *emergR;
    ok = true;
    ok = D(c, "_ZN8CCarCtrl20CarDensityMultiplierE", carO, carR) && ok;
    ok = D(c, "_ZN11CPopulation20PedDensityMultiplierE", pedO, pedR) && ok;
    ok = D(c, "_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE", emergO,
           emergR) && ok;
    if (!ok) return;
    resetSides(0, 4096, false);
    *carO = 1.25f;
    *carR = 1.25f;
    *pedO = 0.75f;
    *pedR = 0.75f;
    *emergO = 1;
    *emergR = 1;
    oSaveStatic();
    rSaveStatic();
    cmp(c, wo.buf, wr.buf, "SaveSomeStaticSettings bytes");
    c.expectEq<uint32_t>(*wo.pos, *wr.pos, "SaveSomeStaticSettings pos");
    *carO = 9.0f;
    *carR = 9.0f;
    *pedO = 9.0f;
    *pedR = 9.0f;
    *emergO = 0;
    *emergR = 0;
    *wo.pos = 0;
    *wr.pos = 0;
    *totalLoadO = 0;
    oLoadStatic();
    *totalLoadR = 0;
    rLoadStatic();
    c.expectF32(*carO, *carR, "LoadSomeStaticSettings car density");
    c.expectF32(*pedO, *pedR, "LoadSomeStaticSettings ped density");
    c.expectEq<int>(*emergO, *emergR, "LoadSomeStaticSettings emergency");
    c.expectEq<uint32_t>(*wo.pos, *wr.pos, "LoadSomeStaticSettings pos");
}

// ==================================================================
// SAVELOAD: version / save name / error / radio / CDate
// ==================================================================
DT_TEST(saveload, version_name_date,
        "_ZN19CGenericGameStorage21GetSavedVersionNumberEj",
        "_ZN19CGenericGameStorage23GetCurrentVersionNumberEv",
        "_ZN19CGenericGameStorage17MakeValidSaveNameEi",
        "_ZN19CGenericGameStorage18GetNameOfSavedGameEi",
        "_ZN19CGenericGameStorage11ReportErrorENS_7eBlocksENS_14eSaveLoadErrorE",
        "_ZN19CGenericGameStorage28InitRadioStationPositionListEv",
        "_ZN19CGenericGameStorage28GetSavedRadioStationPositionEi",
        "_ZN19CGenericGameStorage24InitNewSettingsAfterLoadEv",
        "_ZN19CGenericGameStorage19RestoreForStartLoadEv",
        "_ZN5CDateC1Ev",
        "_ZN5CDateC2Ev",
        "_ZN5CDate18PopulateDateFieldsERKcS1_S1_S1_S1_s",
        "_ZNK5CDateltERKS_",
        "_ZNK5CDategtERKS_",
        "_ZNK5CDateeqERKS_") {
    using U32Fn = uint32_t (*)();
    U32Fn oCurrent, rCurrent;
    using SavedFn = uint32_t (*)(uint32_t);
    SavedFn oSaved, rSaved;
    using MakeNameFn = void (*)(int);
    MakeNameFn oMakeName, rMakeName;
    using GetNameFn = void* (*)(int);
    GetNameFn oGetName, rGetName;
    using ReportFn = void (*)(int, int);
    ReportFn oReport, rReport;
    using VoidFn = void (*)();
    VoidFn oRadioInit, rRadioInit, oInitSettings, rInitSettings;
    using RadioPosFn = uint32_t (*)(int);
    RadioPosFn oRadioPos, rRadioPos;
    using BoolFn = bool (*)();
    BoolFn oRestore, rRestore;
    bool ok = true;
    ok = F(c, "_ZN19CGenericGameStorage23GetCurrentVersionNumberEv", oCurrent, rCurrent) && ok;
    ok = F(c, "_ZN19CGenericGameStorage21GetSavedVersionNumberEj", oSaved, rSaved) && ok;
    ok = F(c, "_ZN19CGenericGameStorage17MakeValidSaveNameEi", oMakeName, rMakeName) && ok;
    ok = F(c, "_ZN19CGenericGameStorage18GetNameOfSavedGameEi", oGetName, rGetName) && ok;
    ok = F(c, "_ZN19CGenericGameStorage11ReportErrorENS_7eBlocksENS_14eSaveLoadErrorE", oReport, rReport) && ok;
    ok = F(c, "_ZN19CGenericGameStorage28InitRadioStationPositionListEv", oRadioInit, rRadioInit) && ok;
    ok = F(c, "_ZN19CGenericGameStorage28GetSavedRadioStationPositionEi", oRadioPos, rRadioPos) && ok;
    ok = F(c, "_ZN19CGenericGameStorage24InitNewSettingsAfterLoadEv", oInitSettings, rInitSettings) && ok;
    ok = F(c, "_ZN19CGenericGameStorage19RestoreForStartLoadEv", oRestore, rRestore) && ok;
    if (!ok) return;

    c.expectEq<uint32_t>(oCurrent(), rCurrent(), "GetCurrentVersionNumber");
    c.expectEq<uint32_t>(oCurrent(), keyGen("GTASA4", false),
                         "current version is GTASA4 key");
    for (int v = 0; v <= 4; ++v) {
        char buf[16];
        std::snprintf(buf, sizeof buf, "GTASA%d", v);
        uint32_t key = keyGen(buf, false);
        c.expectEq<uint32_t>(oSaved(key), rSaved(key),
                             "GetSavedVersionNumber known");
        c.expectEq<uint32_t>(oSaved(key), uint32_t(v),
                             "GetSavedVersionNumber value");
    }
    c.expectEq<uint32_t>(oSaved(0xDEADBEEF), rSaved(0xDEADBEEF),
                         "GetSavedVersionNumber unknown");

    // MakeValidSaveName: rev PcSave.cpp defines its OWN
    // DefaultPCSaveFileName, so rev reads the rev global, not the
    // original (TERAMATI r2: '?' slots differed, plain passed).
    // Seed BOTH sides identically (with '?' for replacement).
    char *defNameO, *defNameR;
    char *validO, *validR;
    ok = D(c, "DefaultPCSaveFileName", defNameO, defNameR);
    ok = D(c, "_ZN19CGenericGameStorage16ms_ValidSaveNameE", validO,
           validR) && ok;
    c.check(ok, "save name globals resolve");
    if (!ok) return;
    char savedDefO[260], savedDefR[260];
    std::memcpy(savedDefO, defNameO, 260);
    std::memcpy(savedDefR, defNameR, 260);
    auto seedDefName = [&](const char* name) {
        std::memset(defNameO, 0, 260);
        std::memset(defNameR, 0, 260);
        std::strcpy(defNameO, name);
        std::strcpy(defNameR, name);
    };
    seedDefName("GT?SA?sf");
    for (int slot : {0, 1, 7, 8, 10}) {
        // Slot 6/7 would be cloud slots if useCloudSaves were on;
        // assumed off in the test app (BSS). 7 included on that basis.
        std::memset(validO, 0x5A, 260);
        std::memset(validR, 0x5A, 260);
        oMakeName(slot);
        rMakeName(slot);
        c.expectMem(validO, validR, 260, "MakeValidSaveName");
    }
    seedDefName("GTASAsf");
    std::memset(validO, 0x5A, 260);
    std::memset(validR, 0x5A, 260);
    oMakeName(0);
    rMakeName(0);
    c.expectMem(validO, validR, 260, "MakeValidSaveName plain");
    std::memcpy(defNameO, savedDefO, 260);
    std::memcpy(defNameR, savedDefR, 260);

    // GetNameOfSavedGame: hidden array per side; compare stride and
    // first GxtChar (assumed BSS-zero / untouched by this case).
    char* name0O = static_cast<char*>(oGetName(0));
    char* name0R = static_cast<char*>(rGetName(0));
    for (int slot : {1, 2, 8}) {
        char* nO = static_cast<char*>(oGetName(slot));
        char* nR = static_cast<char*>(rGetName(slot));
        c.expectEq<int64_t>(nO - name0O, nR - name0R,
                            "GetNameOfSavedGame stride");
    }
    c.expectEq<int>(getp<uint16_t>(name0O, 0), getp<uint16_t>(name0R, 0),
                    "GetNameOfSavedGame first char");

    for (int block = -1; block <= 28; ++block)
        for (int err = -1; err <= 3; ++err) {
            oReport(block, err);
            rReport(block, err);
        }
    c.check(true, "ReportError sweep no-crash");
    oRadioInit();
    rRadioInit();
    for (int station : {-1, 0, 5, 100})
        c.expectEq<uint32_t>(oRadioPos(station), rRadioPos(station),
                             "GetSavedRadioStationPosition");
    oInitSettings();
    rInitSettings();
    c.check(true, "InitNewSettingsAfterLoad no-crash");
    c.expectEq<int>(oRestore() ? 1 : 0, rRestore() ? 1 : 0,
                    "RestoreForStartLoad");

    // CDate.
    VoidThis oDateC1, rDateC1, oDateC2, rDateC2;
    using PopulateFn = void (*)(void*, const char&, const char&,
                                const char&, const char&, const char&,
                                int16_t);
    PopulateFn oPopulate, rPopulate;
    using CmpFn = bool (*)(void*, void*);
    CmpFn oLt, rLt, oGt, rGt, oEq, rEq;
    ok = true;
    ok = F(c, "_ZN5CDateC1Ev", oDateC1, rDateC1) && ok;
    ok = F(c, "_ZN5CDateC2Ev", oDateC2, rDateC2) && ok;
    ok = F(c, "_ZN5CDate18PopulateDateFieldsERKcS1_S1_S1_S1_s", oPopulate,
           rPopulate) && ok;
    ok = F(c, "_ZNK5CDateltERKS_", oLt, rLt) && ok;
    ok = F(c, "_ZNK5CDategtERKS_", oGt, rGt) && ok;
    ok = F(c, "_ZNK5CDateeqERKS_", oEq, rEq) && ok;
    if (!ok) return;
    Bytes o = pat(0x18, 101), r = pat(0x18, 101);
    oDateC1(o.data());
    rDateC1(r.data());
    cmp(c, o, r, "CDate C1");
    o = pat(0x18, 101);
    r = pat(0x18, 101);
    oDateC2(o.data());
    rDateC2(r.data());
    cmp(c, o, r, "CDate C2");
    const struct { char f[5]; int16_t year; } dates[] = {
        {{30, 59, 23, 31, 12}, 2026},
        {{0, 0, 0, 1, 1}, 2000},
        {{char(0xFF), char(0x80), 24, 0, 13}, -44},
        {{1, 2, 3, 4, 5}, 32767},
        {{1, 2, 3, 4, 5}, -32768},
    };
    Bytes datesO[5], datesR[5];
    for (int i = 0; i < 5; ++i) {
        datesO[i] = pat(0x18, 103);
        datesR[i] = pat(0x18, 103);
        const char* f = dates[i].f;
        oPopulate(datesO[i].data(), f[0], f[1], f[2], f[3], f[4],
                  dates[i].year);
        rPopulate(datesR[i].data(), f[0], f[1], f[2], f[3], f[4],
                  dates[i].year);
        cmp(c, datesO[i], datesR[i], "CDate PopulateDateFields");
    }
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j) {
            c.expectEq<int>(oLt(datesO[i].data(), datesO[j].data()) ? 1 : 0,
                            rLt(datesR[i].data(), datesR[j].data()) ? 1 : 0,
                            "CDate operator<");
            c.expectEq<int>(oGt(datesO[i].data(), datesO[j].data()) ? 1 : 0,
                            rGt(datesR[i].data(), datesR[j].data()) ? 1 : 0,
                            "CDate operator>");
            c.expectEq<int>(oEq(datesO[i].data(), datesO[j].data()) ? 1 : 0,
                            rEq(datesR[i].data(), datesR[j].data()) ? 1 : 0,
                            "CDate operator==");
        }
}

// ==================================================================
// SAVELOAD: serialize copy helpers + pool refs + simple/post vars
// ==================================================================
DT_TEST(saveload, serialize_copies,
        "_Z22CopyToSerializedScriptP14CRunningScriptR23CRunningScriptSerialize",
        "_Z24CopyFromSerializedScriptP14CRunningScriptR23CRunningScriptSerialize",
        "_ZN11CSaveGarage24CopyGarageIntoSaveGarageEP7CGarage",
        "_ZN11CSaveGarage25CopyGarageOutOfSaveGarageEP7CGarage",
        "_ZN25CPostEffectsSaveStructure10CopyValuesEb",
        "_ZN29CSimpleVariablesSaveStructure9ConstructEv",
        "_ZN29CSimpleVariablesSaveStructure7ExtractERj",
        "_Z19ClassSerializeErrorii",
        "_Z18GettPoolVehicleRefP8CVehicle",
        "_Z14GetPoolVehiclei",
        "_Z14GettPoolPedRefP4CPed",
        "_Z10GetPoolPedi",
        "_Z14GettPoolObjRefP7CObject",
        "_Z10GetPoolObji") {
    using ScriptFn = void (*)(void*, void*);
    ScriptFn oScriptTo, rScriptTo, oScriptFrom, rScriptFrom;
    using GarageFn = void (*)(void*, void*);
    GarageFn oGarageIn, rGarageIn, oGarageOut, rGarageOut;
    using PostFn = void (*)(void*, bool);
    PostFn oPost, rPost;
    VoidThis oConstruct, rConstruct;
    using ExtractFn = void (*)(void*, uint32_t&);
    ExtractFn oExtract, rExtract;
    using ClassErrFn = void (*)(int, int);
    ClassErrFn oClassErr, rClassErr;
    using RefFn = int (*)(void*);
    RefFn oVehRef, rVehRef, oPedRef, rPedRef, oObjRef, rObjRef;
    using PoolFn = void* (*)(int);
    PoolFn oGetVeh, rGetVeh, oGetPed, rGetPed, oGetObj, rGetObj;
    bool ok = true;
    ok = F(c, "_Z22CopyToSerializedScriptP14CRunningScriptR23CRunningScriptSerialize", oScriptTo, rScriptTo) && ok;
    ok = F(c, "_Z24CopyFromSerializedScriptP14CRunningScriptR23CRunningScriptSerialize", oScriptFrom, rScriptFrom) && ok;
    ok = F(c, "_ZN11CSaveGarage24CopyGarageIntoSaveGarageEP7CGarage", oGarageIn, rGarageIn) && ok;
    ok = F(c, "_ZN11CSaveGarage25CopyGarageOutOfSaveGarageEP7CGarage", oGarageOut, rGarageOut) && ok;
    ok = F(c, "_ZN25CPostEffectsSaveStructure10CopyValuesEb", oPost, rPost) && ok;
    ok = F(c, "_ZN29CSimpleVariablesSaveStructure9ConstructEv", oConstruct, rConstruct) && ok;
    ok = F(c, "_ZN29CSimpleVariablesSaveStructure7ExtractERj", oExtract, rExtract) && ok;
    ok = F(c, "_Z19ClassSerializeErrorii", oClassErr, rClassErr) && ok;
    ok = F(c, "_Z18GettPoolVehicleRefP8CVehicle", oVehRef, rVehRef) && ok;
    ok = F(c, "_Z14GetPoolVehiclei", oGetVeh, rGetVeh) && ok;
    ok = F(c, "_Z14GettPoolPedRefP4CPed", oPedRef, rPedRef) && ok;
    ok = F(c, "_Z10GetPoolPedi", oGetPed, rGetPed) && ok;
    ok = F(c, "_Z14GettPoolObjRefP7CObject", oObjRef, rObjRef) && ok;
    ok = F(c, "_Z10GetPoolObji", oGetObj, rGetObj) && ok;
    if (!ok) return;

    // Running script: only name (0x08, 8B) + tail (0x38, 0xC8B) move.
    {
        Bytes scriptO = pat(0x130, 127), scriptR = pat(0x130, 127);
        Bytes serO = pat(0x100, 131), serR = pat(0x100, 131);
        oScriptTo(scriptO.data(), serO.data());
        rScriptTo(scriptR.data(), serR.data());
        cmp(c, serO, serR, "CopyToSerializedScript");
        Bytes backO = pat(0x130, 137), backR = pat(0x130, 137);
        oScriptFrom(backO.data(), serO.data());
        rScriptFrom(backR.data(), serR.data());
        cmp(c, backO, backR, "CopyFromSerializedScript");
    }
    // Garage round-trip; Name NUL inside 8 bytes.
    {
        Bytes garageO = pat(0xF4, 139), garageR = pat(0xF4, 139);
        std::memcpy(garageO.data() + 0x48, "garage1", 8);
        std::memcpy(garageR.data() + 0x48, "garage1", 8);
        Bytes saveO = pat(0x50, 149), saveR = pat(0x50, 149);
        oGarageIn(saveO.data(), garageO.data());
        rGarageIn(saveR.data(), garageR.data());
        cmp(c, saveO, saveR, "CopyGarageIntoSaveGarage");
        Bytes outO = pat(0xF4, 151), outR = pat(0xF4, 151);
        oGarageOut(saveO.data(), outO.data());
        rGarageOut(saveR.data(), outR.data());
        cmp(c, outO, outR, "CopyGarageOutOfSaveGarage");
    }
    // Post-effects: save from globals, load random struct, save again.
    {
        // Load first: seeds both sides' globals identically
        // (orig .data init m_CCTVcol alpha 0x40 vs rev neutered
        // init made save-first differ @156, r3).
        Bytes loadO = pat(0x15C, 163), loadR = pat(0x15C, 163);
        oPost(loadO.data(), true);
        rPost(loadR.data(), true);
        cmp(c, loadO, loadR, "CPostEffects CopyValues load struct");
        Bytes postO = pat(0x15C, 157), postR = pat(0x15C, 157);
        oPost(postO.data(), false);
        rPost(postR.data(), false);
        cmp(c, postO, postR, "CPostEffects CopyValues save");
        Bytes againO = pat(0x15C, 157), againR = pat(0x15C, 157);
        oPost(againO.data(), false);
        rPost(againR.data(), false);
        cmp(c, againO, againR, "CPostEffects CopyValues round-trip");
    }
    // Simple variables: construct from globals, extract with
    // cheat bytes zeroed, construct again. Seed
    // FrontEndMenuManager identically on both sides first:
    // Construct copies prefs bytes +0x18..+0x48 from it, and the
    // original .data default (music volume 0x40) differs from the
    // rev global (0) -- r4 fail @386 orig=40 rev=00.
    {
        char *femO = nullptr, *femR = nullptr;
        if (D(c, "FrontEndMenuManager", femO, femR)) {
            Bytes fem = pat(0x60, 171);
            std::memcpy(femO, fem.data(), fem.size());
            std::memcpy(femR, fem.data(), fem.size());
        }
        Bytes svO = pat(0x1AC, 167), svR = pat(0x1AC, 167);
        oConstruct(svO.data());
        rConstruct(svR.data());
        cmp(c, svO, svR, "CSimpleVariables Construct");
        svO[0x1A5] = 0;
        svR[0x1A5] = 0;
        svO[0x1A6] = 0;
        svR[0x1A6] = 0;
        uint32_t verO = 0, verR = 0;
        oExtract(svO.data(), verO);
        rExtract(svR.data(), verR);
        c.expectEq<uint32_t>(verO, verR, "CSimpleVariables Extract version");
        Bytes sv2O = pat(0x1AC, 167), sv2R = pat(0x1AC, 167);
        oConstruct(sv2O.data());
        rConstruct(sv2R.data());
        cmp(c, sv2O, sv2R, "CSimpleVariables Construct after Extract");
    }
    for (int a : {-1, 0, 1, 100})
        for (int b : {-1, 0, 2, 100}) {
            oClassErr(a, b);
            rClassErr(a, b);
        }
    c.check(true, "ClassSerializeError sweep no-crash");
    c.expectEq<int>(oVehRef(nullptr), rVehRef(nullptr), "GettPoolVehicleRef null");
    c.expectEq<int>(oPedRef(nullptr), rPedRef(nullptr), "GettPoolPedRef null");
    c.expectEq<int>(oObjRef(nullptr), rObjRef(nullptr), "GettPoolObjRef null");
    c.check(oGetVeh(-1) == nullptr && rGetVeh(-1) == nullptr,
            "GetPoolVehicle -1");
    c.check(oGetPed(-1) == nullptr && rGetPed(-1) == nullptr,
            "GetPoolPed -1");
    c.check(oGetObj(-1) == nullptr && rGetObj(-1) == nullptr,
            "GetPoolObj -1");
}

// ==================================================================
// CAMERA: ctor/accessors/setters (buffer 0xDB0, Cams @0x178/0x228)
// ==================================================================
namespace {
constexpr size_t kCamSize = 0xDB0;
constexpr size_t kCams = 0x178;
constexpr size_t kCamStride = 0x228;
struct TimerGlobals {
    uint32_t *msO, *msR;
    float *stepO, *stepR;
    char *rsO, *rsR; // RsGlobal, width +0x08 height +0x0C
};
bool resolveTimer(dt::Ctx& c, TimerGlobals& t) {
    bool ok = true;
    ok = D(c, "_ZN6CTimer22m_snTimeInMillisecondsE", t.msO, t.msR) && ok;
    ok = D(c, "_ZN6CTimer12ms_fTimeStepE", t.stepO, t.stepR) && ok;
    ok = D(c, "RsGlobal", t.rsO, t.rsR) && ok;
    return ok;
}
void seedRs(TimerGlobals& t, int w, int h) {
    putp<int32_t>(t.rsO, 0x08, w);
    putp<int32_t>(t.rsO, 0x0C, h);
    putp<int32_t>(t.rsR, 0x08, w);
    putp<int32_t>(t.rsR, 0x0C, h);
}
} // namespace

DT_TEST(camera, ctor_accessors_setters,
        "_ZN7CCameraC1Ev",
        "_ZN7CCameraC2Ev",
        "_ZN7CCameraD1Ev",
        "_ZN7CCameraD2Ev",
        "_ZN7CCamera4InitEv",
        "_ZN7CCamera30InitialiseScriptableComponentsEv",
        "_ZN7CCamera28InitialiseCameraForDebugModeEv",
        "_ZN7CCamera9GetFadingEv",
        "_ZN7CCamera18GetFadingDirectionEv",
        "_ZN7CCamera19GetScreenFadeStatusEv",
        "_ZN7CCamera24Get_Just_Switched_StatusEv",
        "_ZN7CCamera18GetGameCamPositionEv",
        "_ZN7CCamera22GetPositionAlongSplineEv",
        "_ZN7CCamera27ShouldPedControlsBeRelativeEv",
        "_ZN7CCamera10FindCamFOVEv",
        "_ZN7CCamera14SetToSphereMapEf",
        "_ZN7CCamera17SetNearClipScriptEf",
        "_ZN7CCamera18SetMotionBlurAlphaEi",
        "_ZN7CCamera13SetMotionBlurEiiiii",
        "_ZN7CCamera31Enable1rstPersonCamCntrlsScriptEv",
        "_ZN7CCamera29Enable1rstPersonWeaponsCameraEv",
        "_ZN7CCamera15SetWideScreenOnEv",
        "_ZN7CCamera16SetWideScreenOffEv",
        "_ZN7CCamera19ProcessWideScreenOnEv",
        "_ZN7CCamera20GetCutsceneBarHeightEv",
        "_ZN7CCamera20SetCamCutSceneOffSetERK7CVector",
        "_ZN7CCamera17UpdateAimingCoorsERK7CVector",
        "_ZN7CCamera30AllowShootingWith2PlayersInCarEb",
        "_ZN7CCamera35SetParametersForScriptInterpolationEffj",
        "_ZN7CCamera21TakeControlWithSplineEs",
        "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi",
        "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_",
        "_ZN7CCamera18ResetDuckingSystemEP4CPed",
        "_ZN7CCamera26ProcessObbeCinemaCameraPedEv",
        "_ZN7CCamera27DontProcessObbeCinemaCameraEv",
        "_ZN7CCamera14FinishCutsceneEv",
        "_ZN7CCamera23SetPercentAlongCutSceneEf",
        "_ZN7CCamera21GetCutSceneFinishTimeEv",
        "_ZN7CCamera22SetNewPlayerWeaponModeEsss",
        "_ZN7CCamera21ClearPlayerWeaponModeEv",
        "_ZN7CCamera24Using1stPersonWeaponModeEv",
        "_ZN7CCamera23StartCooperativeCamModeEv",
        "_ZN7CCamera22StopCooperativeCamModeEv",
        "_ZN7CCamera27SetZoomValueFollowPedScriptEs",
        "_ZN7CCamera27SetZoomValueCamStringScriptEs",
        "_ZN7CCamera21IsExtraEntityToIgnoreEP7CEntity",
        "_ZN7CCamera17IsTargetingActiveEP10CPlayerPed",
        "_ZN7CCamera17IsTargetingActiveEv",
        "_ZN7CCamera20GetCamDirectlyBehindEv",
        "_ZN7CCamera48SetCameraDirectlyBehindForFollowPed_CamOnAStringEv",
        "_ZN7CCamera49SetCameraDirectlyInFrontForFollowPed_CamOnAStringEv",
        "_ZN7CCamera13GetScreenRectER5CRect",
        "_ZN7CCamera27DeleteCutSceneCamDataMemoryEv",
        "_ZN7CCamera17IsItTimeForNewcamEii") {
    TimerGlobals t;
    ModelGlobals go, gr;
    if (!resolveTimer(c, t)) return;
    if (!resolveModelGlobals(c, go, gr)) return;
    seedRs(t, 1920, 1080);
    *t.msO = 100000;
    *t.msR = 100000;

    VoidThis oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2, oInit, rInit,
        oInitScript, rInitScript, oInitDebug, rInitDebug;
    bool ok = true;
    ok = F(c, "_ZN7CCameraC1Ev", oC1, rC1) && ok;
    ok = F(c, "_ZN7CCameraC2Ev", oC2, rC2) && ok;
    ok = F(c, "_ZN7CCameraD1Ev", oD1, rD1) && ok;
    ok = F(c, "_ZN7CCameraD2Ev", oD2, rD2) && ok;
    ok = F(c, "_ZN7CCamera4InitEv", oInit, rInit) && ok;
    ok = F(c, "_ZN7CCamera30InitialiseScriptableComponentsEv", oInitScript, rInitScript) && ok;
    ok = F(c, "_ZN7CCamera28InitialiseCameraForDebugModeEv", oInitDebug, rInitDebug) && ok;
    if (!ok) return;

    // r6 ctor_accessors 8 fails, first @628 (cam0 +0xFC):
    // orig CCam::Init/CCamera ctor leave most CVector and
    // embedded-matrix bytes uninitialised; rev CVector
    // NSDMIs zero them. Mask only those regions for
    // ctor/dtor compares (Init stays strict below).
    auto cmpCamCtor = [&](const Bytes& a, const Bytes& b,
                          const char* what) {
        Bytes x = a, y = b;
        auto mask = [&](size_t off, size_t n) {
            if (off + n <= x.size()) {
                std::memset(x.data() + off, 0, n);
                std::memset(y.data() + off, 0, n);
            }
        };
        for (int i = 0; i < 3; ++i) {
            size_t base = kCams + i * kCamStride;
            mask(base + 0xFC, 0x6C);   // speed/target/up/... vectors
            mask(base + 0x174, 0x18);  // Source + BeforeLookBehind
            mask(base + 0x198, 0x18);  // m_arrPreviousVectors
        }
        mask(0x818, 0x114);            // CCamera vectors
        for (size_t m : {0x970, 0x9C0, 0xA10, 0xA60, 0xAB0, 0xB00})
            mask(m, 0x40);             // matrix axes/translation
        mask(0xB50, 0x90);             // frustum normals
        mask(0xC00, 0x24);             // old inter vectors
        mask(0xC98, 0x18);
        mask(0xCB4, 0xC);
        mask(0xCF8, 0x18);
        mask(0xD14, 0xC);
        mask(0xD98, 0xC);              // m_StartPositionFOVLO
        cmp(c, x, y, what, {0, 0x18});
    };
    Bytes o = pat(kCamSize, 173), r = pat(kCamSize, 173);
    oC1(o.data());
    rC1(r.data());
    cmpCamCtor(o, r, "CCamera C1");
    // m_pMat must point at own m_cameraMatrix (+0x970).
    c.expectEq<int64_t>(get<char*>(o, 0x18) - reinterpret_cast<char*>(o.data()),
                        get<char*>(r, 0x18) - reinterpret_cast<char*>(r.data()),
                        "CCamera ctor m_pMat offset");
    o = pat(kCamSize, 173);
    r = pat(kCamSize, 173);
    oC2(o.data());
    rC2(r.data());
    cmpCamCtor(o, r, "CCamera C2");
    oD1(o.data());
    rD1(r.data());
    cmpCamCtor(o, r, "CCamera D1");
    o = pat(kCamSize, 173);
    r = pat(kCamSize, 173);
    oC2(o.data());
    rC2(r.data());
    oD2(o.data());
    rD2(r.data());
    cmpCamCtor(o, r, "CCamera D2");
    // Init memsets from +0x20 and calls TheCamera scriptable init +
    // ClearPlayerWeaponMode (player ped assumed null).
    o = pat(kCamSize, 179);
    r = pat(kCamSize, 179);
    oInit(o.data());
    rInit(r.data());
    cmp(c, o, r, "CCamera Init", {0, 0x18});
    o = pat(kCamSize, 181);
    r = pat(kCamSize, 181);
    oInitScript(o.data());
    rInitScript(r.data());
    cmp(c, o, r, "InitialiseScriptableComponents", {0, 0x18});
    oInitDebug(o.data());
    rInitDebug(r.data());
    cmp(c, o, r, "InitialiseCameraForDebugMode", {0, 0x18});

    // Accessors on a seeded buffer.
    using U8This = uint8_t (*)(void*);
    U8This oGetFading, rGetFading, oJustSwitched, rJustSwitched;
    IntThis oFadingDir, rFadingDir, oFadeStatus, rFadeStatus;
    PtrThis oGameCamPos, rGameCamPos;
    using FloatThis = float (*)(void*);
    FloatThis oPosSpline, rPosSpline, oFindFov, rFindFov, oBarHeight,
        rBarHeight;
    using I8This = int8_t (*)(void*);
    I8This oShouldRel, rShouldRel;
    ok = true;
    ok = F(c, "_ZN7CCamera9GetFadingEv", oGetFading, rGetFading) && ok;
    ok = F(c, "_ZN7CCamera18GetFadingDirectionEv", oFadingDir, rFadingDir) && ok;
    ok = F(c, "_ZN7CCamera19GetScreenFadeStatusEv", oFadeStatus, rFadeStatus) && ok;
    ok = F(c, "_ZN7CCamera24Get_Just_Switched_StatusEv", oJustSwitched, rJustSwitched) && ok;
    ok = F(c, "_ZN7CCamera18GetGameCamPositionEv", oGameCamPos, rGameCamPos) && ok;
    ok = F(c, "_ZN7CCamera22GetPositionAlongSplineEv", oPosSpline, rPosSpline) && ok;
    ok = F(c, "_ZN7CCamera27ShouldPedControlsBeRelativeEv", oShouldRel, rShouldRel) && ok;
    ok = F(c, "_ZN7CCamera10FindCamFOVEv", oFindFov, rFindFov) && ok;
    ok = F(c, "_ZN7CCamera20GetCutsceneBarHeightEv", oBarHeight, rBarHeight) && ok;
    if (!ok) return;

    o = pat(kCamSize, 191);
    r = pat(kCamSize, 191);
    for (int fading : {0, 1}) {
        put<uint8_t>(o, 0x57, uint8_t(fading));
        put<uint8_t>(r, 0x57, uint8_t(fading));
        for (int16_t dir : {int16_t(0), int16_t(1), int16_t(7)}) {
            put<int16_t>(o, 0xC5C, dir);
            put<int16_t>(r, 0xC5C, dir);
            c.expectEq<int>(oGetFading(o.data()), rGetFading(r.data()),
                            "GetFading");
            c.expectEq<int>(oFadingDir(o.data()), rFadingDir(r.data()),
                            "GetFadingDirection");
        }
    }
    for (float fade : {0.0f, 255.0f, 128.0f, -1.0f}) {
        put<float>(o, 0xC28, fade);
        put<float>(r, 0xC28, fade);
        c.expectEq<int>(oFadeStatus(o.data()), rFadeStatus(r.data()),
                        "GetScreenFadeStatus");
    }
    put<uint8_t>(o, 0x30, 1);
    put<uint8_t>(r, 0x30, 1);
    c.expectEq<int>(oJustSwitched(o.data()), rJustSwitched(r.data()),
                    "Get_Just_Switched_Status");
    c.expectEq<int64_t>(
        static_cast<char*>(oGameCamPos(o.data())) - reinterpret_cast<char*>(o.data()),
        static_cast<char*>(rGameCamPos(r.data())) - reinterpret_cast<char*>(r.data()),
        "GetGameCamPosition offset");
    put<float>(o, 0x144, 0.625f);
    put<float>(r, 0x144, 0.625f);
    c.expectF32(oPosSpline(o.data()), rPosSpline(r.data()),
                "GetPositionAlongSpline");
    c.expectEq<int>(oShouldRel(o.data()), rShouldRel(r.data()),
                    "ShouldPedControlsBeRelative");
    for (int active = 0; active < 3; ++active) {
        put<uint8_t>(o, 0x5F, uint8_t(active));
        put<uint8_t>(r, 0x5F, uint8_t(active));
        put<float>(o, kCams + active * kCamStride + 0x8C, 70.0f + active);
        put<float>(r, kCams + active * kCamStride + 0x8C, 70.0f + active);
        c.expectF32(oFindFov(o.data()), rFindFov(r.data()), "FindCamFOV");
    }
    seedRs(t, 1920, 1080);
    c.expectF32(oBarHeight(o.data()), rBarHeight(r.data()),
                "GetCutsceneBarHeight wide");
    seedRs(t, 800, 1200);
    c.expectF32(oBarHeight(o.data()), rBarHeight(r.data()),
                "GetCutsceneBarHeight tall");
    seedRs(t, 1920, 1080);

    // Setters, buffer-compared after each.
    using FloatArgFn = void (*)(void*, float);
    FloatArgFn oSphere, rSphere, oNear, rNear, oPercent, rPercent;
    using IntArgFn = void (*)(void*, int);
    IntArgFn oBlurAlpha, rBlurAlpha;
    using MotionBlurFn = void (*)(void*, int, int, int, int, int);
    MotionBlurFn oMotionBlur, rMotionBlur;
    VoidThis oEnableCntrls, rEnableCntrls, oEnableWeapons,
        rEnableWeapons, oWideOn, rWideOn, oWideOff, rWideOff,
        oProcessWide, rProcessWide, oFinishCut, rFinishCut,
        oClearWeapon, rClearWeapon, oStartCoop, rStartCoop,
        oStopCoop, rStopCoop, oObbePed, rObbePed, oDontObbe, rDontObbe,
        oBehind, rBehind, oInFront, rInFront;
    using VecArgFn = void (*)(void*, const Vec3&);
    VecArgFn oCutOffset, rCutOffset, oAiming, rAiming;
    using BoolArgFn = void (*)(void*, bool);
    BoolArgFn oAllowShoot, rAllowShoot;
    using ScriptInterpFn = void (*)(void*, float, float, uint32_t);
    ScriptInterpFn oScriptInterp, rScriptInterp;
    using SplineFn = void (*)(void*, int16_t);
    SplineFn oSpline, rSpline, oZoomPed, rZoomPed, oZoomString,
        rZoomString;
    using TakeNoEntFn = void (*)(void*, const Vec3&, int16_t, int);
    TakeNoEntFn oTakeNoEnt, rTakeNoEnt;
    using FixedModeFn = void (*)(void*, const Vec3&, const Vec3&);
    FixedModeFn oFixedMode, rFixedMode;
    using PtrArgFn = void (*)(void*, void*);
    PtrArgFn oResetDuck, rResetDuck;
    using U32This = uint32_t (*)(void*);
    U32This oCutFinish, rCutFinish;
    using WeaponModeFn = void (*)(void*, int16_t, int16_t, int16_t);
    WeaponModeFn oWeaponMode, rWeaponMode;
    BoolThis oUsing1st, rUsing1st, oTargeting, rTargeting, oDirectlyBehind,
        rDirectlyBehind;
    using TargetingFn = bool (*)(void*, void*);
    TargetingFn oTargetingPed, rTargetingPed;
    using ExtraFn = bool (*)(void*, void*);
    ExtraFn oIsExtra, rIsExtra;
    using ScreenRectFn = void (*)(void*, Rect4&);
    ScreenRectFn oScreenRect, rScreenRect;
    VoidThis oDeleteCut, rDeleteCut;
    using NewcamFn = bool (*)(void*, int, int);
    NewcamFn oNewcam, rNewcam;
    ok = true;
    ok = F(c, "_ZN7CCamera14SetToSphereMapEf", oSphere, rSphere) && ok;
    ok = F(c, "_ZN7CCamera17SetNearClipScriptEf", oNear, rNear) && ok;
    ok = F(c, "_ZN7CCamera18SetMotionBlurAlphaEi", oBlurAlpha, rBlurAlpha) && ok;
    ok = F(c, "_ZN7CCamera13SetMotionBlurEiiiii", oMotionBlur, rMotionBlur) && ok;
    ok = F(c, "_ZN7CCamera31Enable1rstPersonCamCntrlsScriptEv", oEnableCntrls, rEnableCntrls) && ok;
    ok = F(c, "_ZN7CCamera29Enable1rstPersonWeaponsCameraEv", oEnableWeapons, rEnableWeapons) && ok;
    ok = F(c, "_ZN7CCamera15SetWideScreenOnEv", oWideOn, rWideOn) && ok;
    ok = F(c, "_ZN7CCamera16SetWideScreenOffEv", oWideOff, rWideOff) && ok;
    ok = F(c, "_ZN7CCamera19ProcessWideScreenOnEv", oProcessWide, rProcessWide) && ok;
    ok = F(c, "_ZN7CCamera20SetCamCutSceneOffSetERK7CVector", oCutOffset, rCutOffset) && ok;
    ok = F(c, "_ZN7CCamera17UpdateAimingCoorsERK7CVector", oAiming, rAiming) && ok;
    ok = F(c, "_ZN7CCamera30AllowShootingWith2PlayersInCarEb", oAllowShoot, rAllowShoot) && ok;
    ok = F(c, "_ZN7CCamera35SetParametersForScriptInterpolationEffj", oScriptInterp, rScriptInterp) && ok;
    ok = F(c, "_ZN7CCamera21TakeControlWithSplineEs", oSpline, rSpline) && ok;
    ok = F(c, "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi", oTakeNoEnt, rTakeNoEnt) && ok;
    ok = F(c, "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_", oFixedMode, rFixedMode) && ok;
    ok = F(c, "_ZN7CCamera18ResetDuckingSystemEP4CPed", oResetDuck, rResetDuck) && ok;
    ok = F(c, "_ZN7CCamera26ProcessObbeCinemaCameraPedEv", oObbePed, rObbePed) && ok;
    ok = F(c, "_ZN7CCamera27DontProcessObbeCinemaCameraEv", oDontObbe, rDontObbe) && ok;
    ok = F(c, "_ZN7CCamera14FinishCutsceneEv", oFinishCut, rFinishCut) && ok;
    ok = F(c, "_ZN7CCamera23SetPercentAlongCutSceneEf", oPercent, rPercent) && ok;
    ok = F(c, "_ZN7CCamera21GetCutSceneFinishTimeEv", oCutFinish, rCutFinish) && ok;
    ok = F(c, "_ZN7CCamera22SetNewPlayerWeaponModeEsss", oWeaponMode, rWeaponMode) && ok;
    ok = F(c, "_ZN7CCamera21ClearPlayerWeaponModeEv", oClearWeapon, rClearWeapon) && ok;
    ok = F(c, "_ZN7CCamera24Using1stPersonWeaponModeEv", oUsing1st, rUsing1st) && ok;
    ok = F(c, "_ZN7CCamera23StartCooperativeCamModeEv", oStartCoop, rStartCoop) && ok;
    ok = F(c, "_ZN7CCamera22StopCooperativeCamModeEv", oStopCoop, rStopCoop) && ok;
    ok = F(c, "_ZN7CCamera27SetZoomValueFollowPedScriptEs", oZoomPed, rZoomPed) && ok;
    ok = F(c, "_ZN7CCamera27SetZoomValueCamStringScriptEs", oZoomString, rZoomString) && ok;
    ok = F(c, "_ZN7CCamera21IsExtraEntityToIgnoreEP7CEntity", oIsExtra, rIsExtra) && ok;
    ok = F(c, "_ZN7CCamera17IsTargetingActiveEP10CPlayerPed", oTargetingPed, rTargetingPed) && ok;
    ok = F(c, "_ZN7CCamera17IsTargetingActiveEv", oTargeting, rTargeting) && ok;
    ok = F(c, "_ZN7CCamera20GetCamDirectlyBehindEv", oDirectlyBehind, rDirectlyBehind) && ok;
    ok = F(c, "_ZN7CCamera48SetCameraDirectlyBehindForFollowPed_CamOnAStringEv", oBehind, rBehind) && ok;
    ok = F(c, "_ZN7CCamera49SetCameraDirectlyInFrontForFollowPed_CamOnAStringEv", oInFront, rInFront) && ok;
    ok = F(c, "_ZN7CCamera13GetScreenRectER5CRect", oScreenRect, rScreenRect) && ok;
    ok = F(c, "_ZN7CCamera27DeleteCutSceneCamDataMemoryEv", oDeleteCut, rDeleteCut) && ok;
    ok = F(c, "_ZN7CCamera17IsItTimeForNewcamEii", oNewcam, rNewcam) && ok;
    if (!ok) return;

    o = pat(kCamSize, 193);
    r = pat(kCamSize, 193);
    put<uint8_t>(o, 0x5F, 0);
    put<uint8_t>(r, 0x5F, 0);
    auto both = [&](const char* what) { cmp(c, o, r, what, {0, 0x18}); };
    oSphere(o.data(), 12.5f);
    rSphere(r.data(), 12.5f);
    both("SetToSphereMap");
    oNear(o.data(), 0.35f);
    rNear(r.data(), 0.35f);
    both("SetNearClipScript");
    oBlurAlpha(o.data(), 77);
    rBlurAlpha(r.data(), 77);
    both("SetMotionBlurAlpha");
    oMotionBlur(o.data(), 10, 20, 30, 40, 2);
    rMotionBlur(r.data(), 10, 20, 30, 40, 2);
    both("SetMotionBlur");
    oEnableCntrls(o.data());
    rEnableCntrls(r.data());
    both("Enable1rstPersonCamCntrlsScript");
    oEnableWeapons(o.data());
    rEnableWeapons(r.data());
    both("Enable1rstPersonWeaponsCamera");
    oWideOn(o.data());
    rWideOn(r.data());
    both("SetWideScreenOn");
    oProcessWide(o.data());
    rProcessWide(r.data());
    both("ProcessWideScreenOn on");
    oWideOff(o.data());
    rWideOff(r.data());
    both("SetWideScreenOff");
    oProcessWide(o.data());
    rProcessWide(r.data());
    both("ProcessWideScreenOn off");
    Vec3 v{1.5f, -2.5f, 3.5f};
    oCutOffset(o.data(), v);
    rCutOffset(r.data(), v);
    both("SetCamCutSceneOffSet");
    oAiming(o.data(), v);
    rAiming(r.data(), v);
    both("UpdateAimingCoors");
    oAllowShoot(o.data(), true);
    rAllowShoot(r.data(), true);
    both("AllowShootingWith2PlayersInCar");
    oScriptInterp(o.data(), 25.0f, 75.0f, 1234);
    rScriptInterp(r.data(), 25.0f, 75.0f, 1234);
    both("SetParametersForScriptInterpolation");
    oSpline(o.data(), 3);
    rSpline(r.data(), 3);
    both("TakeControlWithSpline");
    oTakeNoEnt(o.data(), v, 2, 1);
    rTakeNoEnt(r.data(), v, 2, 1);
    both("TakeControlNoEntity");
    oFixedMode(o.data(), v, Vec3{0, 0, 1});
    rFixedMode(r.data(), v, Vec3{0, 0, 1});
    both("SetCamPositionForFixedMode");
    oResetDuck(o.data(), nullptr);
    rResetDuck(r.data(), nullptr);
    both("ResetDuckingSystem null");
    oObbePed(o.data());
    rObbePed(r.data());
    both("ProcessObbeCinemaCameraPed");
    // DontProcessObbeCinemaCamera clears bDidWeProcessAnyCinemaCam;
    // each DSO has its OWN storage (orig 0xBBA8C5, rev
    // rev_bDidWeProcessAnyCinemaCam; TERAMATI nm batch36 --
    // asumsi lama "rev menulis global orig" salah dan membuat
    // case fail orig=0 rev=1). Seed/compare per sisi.
    uint8_t* obbeO = c.orig<uint8_t*>("bDidWeProcessAnyCinemaCam");
    uint8_t* obbeR = c.rev<uint8_t*>("bDidWeProcessAnyCinemaCam");
    c.check(obbeO != nullptr && obbeR != nullptr,
            "bDidWeProcessAnyCinemaCam resolve");
    if (obbeO && obbeR) {
        *obbeO = 1;
        oDontObbe(o.data());
        *obbeR = 1;
        rDontObbe(r.data());
        c.expectEq<int>(*obbeO, *obbeR, "DontProcessObbeCinemaCamera");
        c.expectEq<int>(*obbeO, 0, "DontProcessObbeCinemaCamera clears");
    }
    // Cutscene flyby: active cam mode 17 (MODE_FLYBY) vs other cam.
    for (int active = 0; active < 2; ++active) {
        put<uint8_t>(o, 0x5F, uint8_t(active));
        put<uint8_t>(r, 0x5F, uint8_t(active));
        put<int16_t>(o, kCams + 0x0E, 17);
        put<int16_t>(r, kCams + 0x0E, 17);
        put<int16_t>(o, kCams + kCamStride + 0x0E, 4);
        put<int16_t>(r, kCams + kCamStride + 0x0E, 4);
        oPercent(o.data(), 40.0f);
        rPercent(r.data(), 40.0f);
        both("SetPercentAlongCutScene");
        c.expectEq<uint32_t>(oCutFinish(o.data()), rCutFinish(r.data()),
                             "GetCutSceneFinishTime");
        oFinishCut(o.data());
        rFinishCut(r.data());
        both("FinishCutscene");
    }
    put<int16_t>(o, kCams + 0x0E, 4);
    put<int16_t>(r, kCams + 0x0E, 4);
    oPercent(o.data(), 40.0f);
    rPercent(r.data(), 40.0f);
    both("SetPercentAlongCutScene no flyby");
    c.expectEq<uint32_t>(oCutFinish(o.data()), rCutFinish(r.data()),
                         "GetCutSceneFinishTime none");
    // Weapon mode + 1st person mask sweep.
    for (int16_t mode = -2; mode <= 70; ++mode) {
        oWeaponMode(o.data(), mode, 1, 3);
        rWeaponMode(r.data(), mode, 1, 3);
        c.expectEq<int>(oUsing1st(o.data()) ? 1 : 0,
                        rUsing1st(r.data()) ? 1 : 0,
                        "Using1stPersonWeaponMode");
    }
    both("SetNewPlayerWeaponMode");
    oClearWeapon(o.data());
    rClearWeapon(r.data());
    both("ClearPlayerWeaponMode player-null");
    // Cooperative mode writes CGameLogic::n2PlayerPedInFocus.
    int32_t *focusO, *focusR;
    if (D(c, "_ZN10CGameLogic18n2PlayerPedInFocusE", focusO, focusR)) {
        *focusO = 9;
        *focusR = 9;
        oStartCoop(o.data());
        rStartCoop(r.data());
        both("StartCooperativeCamMode");
        c.expectEq<int32_t>(*focusO, *focusR, "coop focus start");
        *focusO = 9;
        *focusR = 9;
        oStopCoop(o.data());
        rStopCoop(r.data());
        both("StopCooperativeCamMode");
        c.expectEq<int32_t>(*focusO, *focusR, "coop focus stop");
    }
    for (int16_t zoom : {int16_t(-1), int16_t(0), int16_t(1), int16_t(2),
                         int16_t(3)}) {
        oZoomPed(o.data(), zoom);
        rZoomPed(r.data(), zoom);
        both("SetZoomValueFollowPedScript");
    }
    // Cam-string zoom: target entity type != vehicle -> ped path.
    Bytes fakeEnt = zero(0x60);
    fakeEnt[0x5A] = 3; // type ped in low bits
    put<void*>(o, kCams + 0x1F8, fakeEnt.data());
    put<void*>(r, kCams + 0x1F8, fakeEnt.data());
    for (int16_t zoom : {int16_t(0), int16_t(2), int16_t(5)}) {
        oZoomString(o.data(), zoom);
        rZoomString(r.data(), zoom);
        cmp(c, o, r, "SetZoomValueCamStringScript ped", {0, 0x18, kCams + 0x1F8});
    }
    put<void*>(o, kCams + 0x1F8, nullptr);
    put<void*>(r, kCams + 0x1F8, nullptr);
    // Extra entities to ignore.
    void* extra1 = reinterpret_cast<void*>(uintptr_t(0x11110000));
    void* extra2 = reinterpret_cast<void*>(uintptr_t(0x22220000));
    put<int32_t>(o, 0xC74, 2);
    put<int32_t>(r, 0xC74, 2);
    put<void*>(o, 0xC78, extra1);
    put<void*>(r, 0xC78, extra1);
    put<void*>(o, 0xC80, extra2);
    put<void*>(r, 0xC80, extra2);
    for (void* q : {extra1, extra2, static_cast<void*>(nullptr)})
        c.expectEq<int>(oIsExtra(o.data(), q) ? 1 : 0,
                        rIsExtra(r.data(), q) ? 1 : 0,
                        "IsExtraEntityToIgnore");
    put<int32_t>(o, 0xC74, 0);
    put<int32_t>(r, 0xC74, 0);
    c.expectEq<int>(oIsExtra(o.data(), extra1) ? 1 : 0,
                    rIsExtra(r.data(), extra1) ? 1 : 0,
                    "IsExtraEntityToIgnore empty");
    // Targeting with fake player ped.
    Bytes ped = zero(0x900);
    Bytes intel = zero(0x60);
    put<void*>(ped, 0x540, intel.data());
    for (int variant = 0; variant < 3; ++variant) {
        intel[0x48] = variant == 1 ? 0x08 : 0x00;
        put<void*>(ped, 0x8E0,
                   variant == 2 ? extra1 : nullptr);
        oWeaponMode(o.data(), 7, 1, 3);
        rWeaponMode(r.data(), 7, 1, 3);
        c.expectEq<int>(oTargetingPed(o.data(), ped.data()) ? 1 : 0,
                        rTargetingPed(r.data(), ped.data()) ? 1 : 0,
                        "IsTargetingActive(player)");
    }
    c.expectEq<int>(oTargetingPed(o.data(), nullptr) ? 1 : 0,
                    rTargetingPed(r.data(), nullptr) ? 1 : 0,
                    "IsTargetingActive(null)");
    c.expectEq<int>(oTargeting(o.data()) ? 1 : 0,
                    rTargeting(r.data()) ? 1 : 0,
                    "IsTargetingActive player-null");
    put<uint8_t>(o, 0x22, 1);
    put<uint8_t>(r, 0x22, 1);
    c.expectEq<int>(oDirectlyBehind(o.data()) ? 1 : 0,
                    rDirectlyBehind(r.data()) ? 1 : 0,
                    "GetCamDirectlyBehind player-null");
    // Directly behind writes TheCamera+0x22 (own global per side);
    // in-front writes this+0x23. Player ped assumed null.
    go.camera[0x22] = 0;
    gr.camera[0x22] = 0;
    oBehind(o.data());
    rBehind(r.data());
    c.expectEq<int>(go.camera[0x22], gr.camera[0x22],
                    "SetCameraDirectlyBehind global flag");
    both("SetCameraDirectlyBehind buffer");
    oInFront(o.data());
    rInFront(r.data());
    both("SetCameraDirectlyInFront buffer");
    // Screen rect widescreen on/off.
    for (int wide = 0; wide < 2; ++wide) {
        put<uint8_t>(o, 0x43, uint8_t(wide));
        put<uint8_t>(r, 0x43, uint8_t(wide));
        put<float>(o, 0x148, 30.0f);
        put<float>(r, 0x148, 30.0f);
        Rect4 rectO{}, rectR{};
        oScreenRect(o.data(), rectO);
        rScreenRect(r.data(), rectR);
        c.expectMem(&rectO, &rectR, sizeof rectO, "GetScreenRect");
    }
    // DeleteCutSceneCamDataMemory frees own heap arrays, nulls ptrs.
    for (int i = 0; i < 4; ++i) {
        put<void*>(o, 0x948 + i * 8, new float[8]);
        put<void*>(r, 0x948 + i * 8, new float[8]);
    }
    oDeleteCut(o.data());
    rDeleteCut(r.data());
    both("DeleteCutSceneCamDataMemory");
    // IsItTimeForNewcam early paths only.
    *t.msO = 100000;
    *t.msR = 100000;
    c.expectEq<int>(oNewcam(o.data(), -1, 0) ? 1 : 0,
                    rNewcam(r.data(), -1, 0) ? 1 : 0,
                    "IsItTimeForNewcam mode<0");
    c.expectEq<int>(oNewcam(o.data(), 0, 1000) ? 1 : 0,
                    rNewcam(r.data(), 0, 1000) ? 1 : 0,
                    "IsItTimeForNewcam elapsed>20000");
}

// ==================================================================
// CAMERA: scripted motion / fade / shake (timer-seeded)
// ==================================================================
DT_TEST(camera, scripted_motion_fade,
        "_ZN7CCamera4FadeEfs",
        "_ZN7CCamera11ProcessFadeEv",
        "_ZN7CCamera13SetFadeColourEhhh",
        "_ZN7CCamera8CamShakeEffff",
        "_ZN7CCamera8AddShakeEfffff",
        "_ZN7CCamera14AddShakeSimpleEfif",
        "_ZN7CCamera7LerpFOVEfffb",
        "_ZN7CCamera16VectorMoveLinearEP7CVectorS1_fb",
        "_ZN7CCamera17VectorTrackLinearEP7CVectorS1_fb",
        "_ZN7CCamera23ProcessVectorMoveLinearEf",
        "_ZN7CCamera23ProcessVectorMoveLinearEv",
        "_ZN7CCamera24ProcessVectorTrackLinearEf",
        "_ZN7CCamera24ProcessVectorTrackLinearEv",
        "_ZN7CCamera14ProcessFOVLerpEf",
        "_ZN7CCamera14ProcessFOVLerpEv",
        "_ZN7CCamera23ProcessScriptedCommandsEv") {
    TimerGlobals t;
    if (!resolveTimer(c, t)) return;
    uint8_t *fadeRedO, *fadeRedR, *fadeGreenO, *fadeGreenR, *fadeBlueO,
        *fadeBlueR, *fadeValO, *fadeValR;
    bool ok = true;
    ok = D(c, "_ZN5CDraw7FadeRedE", fadeRedO, fadeRedR) && ok;
    ok = D(c, "_ZN5CDraw9FadeGreenE", fadeGreenO, fadeGreenR) && ok;
    ok = D(c, "_ZN5CDraw8FadeBlueE", fadeBlueO, fadeBlueR) && ok;
    ok = D(c, "_ZN5CDraw9FadeValueE", fadeValO, fadeValR) && ok;
    if (!ok) return;

    using FadeFn = void (*)(void*, float, int16_t);
    FadeFn oFade, rFade;
    VoidThis oProcessFade, rProcessFade;
    using FadeColourFn = void (*)(void*, uint8_t, uint8_t, uint8_t);
    FadeColourFn oFadeColour, rFadeColour;
    using CamShakeFn = void (*)(void*, float, float, float, float);
    CamShakeFn oCamShake, rCamShake;
    using AddShakeFn = void (*)(void*, float, float, float, float, float);
    AddShakeFn oAddShake, rAddShake;
    using AddShakeSimpleFn = void (*)(void*, float, int, float);
    AddShakeSimpleFn oAddShakeSimple, rAddShakeSimple;
    using LerpFovFn = void (*)(void*, float, float, float, bool);
    LerpFovFn oLerpFov, rLerpFov;
    using VecLinearFn = void (*)(void*, Vec3*, Vec3*, float, bool);
    VecLinearFn oVecMove, rVecMove, oVecTrack, rVecTrack;
    using ProcessFloatFn = void (*)(void*, float);
    ProcessFloatFn oProcMoveF, rProcMoveF, oProcTrackF, rProcTrackF,
        oProcFovF, rProcFovF;
    VoidThis oProcMove, rProcMove, oProcTrack, rProcTrack, oProcFov,
        rProcFov, oProcScripted, rProcScripted;
    ok = true;
    ok = F(c, "_ZN7CCamera4FadeEfs", oFade, rFade) && ok;
    ok = F(c, "_ZN7CCamera11ProcessFadeEv", oProcessFade, rProcessFade) && ok;
    ok = F(c, "_ZN7CCamera13SetFadeColourEhhh", oFadeColour, rFadeColour) && ok;
    ok = F(c, "_ZN7CCamera8CamShakeEffff", oCamShake, rCamShake) && ok;
    ok = F(c, "_ZN7CCamera8AddShakeEfffff", oAddShake, rAddShake) && ok;
    ok = F(c, "_ZN7CCamera14AddShakeSimpleEfif", oAddShakeSimple, rAddShakeSimple) && ok;
    ok = F(c, "_ZN7CCamera7LerpFOVEfffb", oLerpFov, rLerpFov) && ok;
    ok = F(c, "_ZN7CCamera16VectorMoveLinearEP7CVectorS1_fb", oVecMove, rVecMove) && ok;
    ok = F(c, "_ZN7CCamera17VectorTrackLinearEP7CVectorS1_fb", oVecTrack, rVecTrack) && ok;
    ok = F(c, "_ZN7CCamera23ProcessVectorMoveLinearEf", oProcMoveF, rProcMoveF) && ok;
    ok = F(c, "_ZN7CCamera23ProcessVectorMoveLinearEv", oProcMove, rProcMove) && ok;
    ok = F(c, "_ZN7CCamera24ProcessVectorTrackLinearEf", oProcTrackF, rProcTrackF) && ok;
    ok = F(c, "_ZN7CCamera24ProcessVectorTrackLinearEv", oProcTrack, rProcTrack) && ok;
    ok = F(c, "_ZN7CCamera14ProcessFOVLerpEf", oProcFovF, rProcFovF) && ok;
    ok = F(c, "_ZN7CCamera14ProcessFOVLerpEv", oProcFov, rProcFov) && ok;
    ok = F(c, "_ZN7CCamera23ProcessScriptedCommandsEv", oProcScripted, rProcScripted) && ok;
    if (!ok) return;

    Bytes o = pat(kCamSize, 197), r = pat(kCamSize, 197);
    auto both = [&](const char* what) { cmp(c, o, r, what, {0, 0x18}); };
    *t.msO = 50000;
    *t.msR = 50000;
    *t.stepO = 1.0f;
    *t.stepR = 1.0f;
    // Fade directions incl. music-ignore flag byte somewhere in the
    // pattern buffer: identical prefill makes it comparable either way.
    for (int16_t dir : {int16_t(0), int16_t(1), int16_t(5)}) {
        oFade(o.data(), 2.0f, dir);
        rFade(r.data(), 2.0f, dir);
        both("Fade");
    }
    oFade(o.data(), 0.0f, 0);
    rFade(r.data(), 0.0f, 0);
    both("Fade zero duration out");
    // ProcessFade driven from Fade state + floating fade seeding.
    oFade(o.data(), 1.0f, 0);
    rFade(r.data(), 1.0f, 0);
    put<float>(o, 0xC28, 100.0f);
    put<float>(r, 0xC28, 100.0f);
    *fadeValO = 0;
    *fadeValR = 0;
    oProcessFade(o.data());
    rProcessFade(r.data());
    both("ProcessFade out step");
    c.expectEq<int>(*fadeValO, *fadeValR, "ProcessFade FadeValue");
    put<float>(o, 0xC28, 254.0f);
    put<float>(r, 0xC28, 254.0f);
    *t.stepO = 50.0f;
    *t.stepR = 50.0f;
    oProcessFade(o.data());
    rProcessFade(r.data());
    both("ProcessFade out clamp");
    oFade(o.data(), 1.0f, 1);
    rFade(r.data(), 1.0f, 1);
    put<float>(o, 0xC28, 100.0f);
    put<float>(r, 0xC28, 100.0f);
    *t.stepO = 1.0f;
    *t.stepR = 1.0f;
    oProcessFade(o.data());
    rProcessFade(r.data());
    both("ProcessFade in step");
    put<uint8_t>(o, 0x57, 0);
    put<uint8_t>(r, 0x57, 0);
    oProcessFade(o.data());
    rProcessFade(r.data());
    both("ProcessFade not fading");
    // Fade colour incl. splash sentinel (2,2,2).
    for (auto col : {0, 1}) {
        uint8_t rr = col ? 2 : 200, gg = col ? 2 : 100, bb = col ? 2 : 50;
        oFadeColour(o.data(), rr, gg, bb);
        rFadeColour(r.data(), rr, gg, bb);
        both("SetFadeColour");
        c.expectEq<int>(*fadeRedO, *fadeRedR, "FadeRed");
        c.expectEq<int>(*fadeGreenO, *fadeGreenR, "FadeGreen");
        c.expectEq<int>(*fadeBlueO, *fadeBlueR, "FadeBlue");
    }
    // CamShake from active cam Source.
    put<uint8_t>(o, 0x5F, 1);
    put<uint8_t>(r, 0x5F, 1);
    Vec3 src{10.0f, 20.0f, 30.0f};
    put<Vec3>(o, kCams + kCamStride + 0x174, src);
    put<Vec3>(r, kCams + kCamStride + 0x174, src);
    put<float>(o, 0x130, 0.1f);
    put<float>(r, 0x130, 0.1f);
    put<uint32_t>(o, 0x60, 49000);
    put<uint32_t>(r, 0x60, 49000);
    oCamShake(o.data(), 1.0f, 10.0f, 20.0f, 30.0f);
    rCamShake(r.data(), 1.0f, 10.0f, 20.0f, 30.0f);
    both("CamShake at source");
    oCamShake(o.data(), 5.0f, 500.0f, 500.0f, 500.0f);
    rCamShake(r.data(), 5.0f, 500.0f, 500.0f, 500.0f);
    both("CamShake far");
    oAddShake(o.data(), 800.0f, 1, 2, 3, 4);
    rAddShake(r.data(), 800.0f, 1, 2, 3, 4);
    both("AddShake");
    oAddShakeSimple(o.data(), 600.0f, 2, 0.5f);
    rAddShakeSimple(r.data(), 600.0f, 2, 0.5f);
    both("AddShakeSimple");
    // Scripted motion: set up move/track/FOV, process at fractions
    // and via timer (no-arg), smooth on/off.
    Vec3 from{0, 0, 0}, to{10, 20, 30};
    Vec3 from2{5, 5, 5}, to2{-5, 15, 25};
    *t.msO = 60000;
    *t.msR = 60000;
    oVecMove(o.data(), &to, &from, 2000.0f, true);
    rVecMove(r.data(), &to, &from, 2000.0f, true);
    both("VectorMoveLinear setup");
    oVecTrack(o.data(), &to2, &from2, 2000.0f, false);
    rVecTrack(r.data(), &to2, &from2, 2000.0f, false);
    both("VectorTrackLinear setup");
    oLerpFov(o.data(), 70.0f, 50.0f, 2000.0f, true);
    rLerpFov(r.data(), 70.0f, 50.0f, 2000.0f, true);
    both("LerpFOV setup");
    for (float frac : {0.0f, 0.25f, 0.5f, 1.0f, 1.5f}) {
        oProcMoveF(o.data(), frac);
        rProcMoveF(r.data(), frac);
        both("ProcessVectorMoveLinear(float)");
        oProcTrackF(o.data(), frac);
        rProcTrackF(r.data(), frac);
        both("ProcessVectorTrackLinear(float)");
        oProcFovF(o.data(), frac);
        rProcFovF(r.data(), frac);
        both("ProcessFOVLerp(float)");
    }
    *t.msO = 61000;
    *t.msR = 61000;
    oProcMove(o.data());
    rProcMove(r.data());
    both("ProcessVectorMoveLinear timer");
    oProcTrack(o.data());
    rProcTrack(r.data());
    both("ProcessVectorTrackLinear timer");
    oProcFov(o.data());
    rProcFov(r.data());
    both("ProcessFOVLerp timer");
    *t.msO = 61500;
    *t.msR = 61500;
    oProcScripted(o.data());
    rProcScripted(r.data());
    both("ProcessScriptedCommands");
    // Past end time: persist flags from pattern buffer decide.
    *t.msO = 999999;
    *t.msR = 999999;
    oProcScripted(o.data());
    rProcScripted(r.data());
    both("ProcessScriptedCommands past end");
}

// ==================================================================
// CAMERA: collision vars / tweaks / look / special cases / aim pitch
// ==================================================================
DT_TEST(camera, colvars_tweaks_look,
        "_ZN7CCamera25SetCamCollisionVarDataSetEi",
        "_ZN7CCamera13SetColVarsPedEii",
        "_ZN7CCamera17SetColVarsVehicleEii",
        "_ZN7CCamera19SetColVarsAimWeaponEi",
        "_ZN7CCamera23GetArrPosForVehicleTypeEiRi",
        "_ZN7CCamera23InitCameraVehicleTweaksEv",
        "_ZN7CCamera24ApplyVehicleCameraTweaksEP8CVehicle",
        "_ZN7CCamera26Find3rdPersonQuickAimPitchEv",
        "_ZN7CCamera29CameraGenericModeSpecialCasesEP4CPed",
        "_ZN7CCamera29CameraVehicleModeSpecialCasesEP8CVehicle",
        "_ZN7CCamera25CameraPedModeSpecialCasesEP4CPed",
        "_ZN7CCamera28CameraPedAimModeSpecialCasesEP4CPed") {
    uint8_t *curO, *curR;
    float *distO, *distR;
    char *gpO, *gpR, *baseO, *baseR;
    bool ok = true;
    ok = D(c, "gCurCamColVars", curO, curR) && ok;
    ok = D(c, "gCurDistForCam", distO, distR) && ok;
    ok = D(c, "gpCamColVars", gpO, gpR) && ok;
    ok = D(c, "gCamColVars", baseO, baseR) && ok;
    if (!ok) return;

    // TERAMATI: keempat SetColVars* STATIC (DWARF, no this) di
    // original maupun rev. Adapter lama meneruskan this sebagai
    // argumen pertama (index = byte rendah alamat buffer:
    // 176 vs 192 di r2) -- bug adapter, bukan rev.
    using IntArgFn = void (*)(int);
    IntArgFn oSetDataSet, rSetDataSet, oAimWeapon, rAimWeapon;
    using TwoIntFn = void (*)(int, int);
    TwoIntFn oColPed, rColPed, oColVehicle, rColVehicle;
    using ArrPosFn = bool (*)(void*, int, int&);
    ArrPosFn oArrPos, rArrPos;
    VoidThis oInitTweaks, rInitTweaks;
    using PtrArgFn = void (*)(void*, void*);
    PtrArgFn oApplyTweaks, rApplyTweaks, oGeneric, rGeneric, oVehSpecial,
        rVehSpecial, oPedSpecial, rPedSpecial, oPedAimSpecial,
        rPedAimSpecial;
    using FloatThis = float (*)(void*);
    FloatThis oAimPitch, rAimPitch;
    IntThis oLookDir, rLookDir;
    BoolThis oLookLRB, rLookLRB, oLookFwd, rLookFwd;
    ok = true;
    ok = F(c, "_ZN7CCamera25SetCamCollisionVarDataSetEi", oSetDataSet, rSetDataSet) && ok;
    ok = F(c, "_ZN7CCamera13SetColVarsPedEii", oColPed, rColPed) && ok;
    ok = F(c, "_ZN7CCamera17SetColVarsVehicleEii", oColVehicle, rColVehicle) && ok;
    ok = F(c, "_ZN7CCamera19SetColVarsAimWeaponEi", oAimWeapon, rAimWeapon) && ok;
    ok = F(c, "_ZN7CCamera23GetArrPosForVehicleTypeEiRi", oArrPos, rArrPos) && ok;
    ok = F(c, "_ZN7CCamera23InitCameraVehicleTweaksEv", oInitTweaks, rInitTweaks) && ok;
    ok = F(c, "_ZN7CCamera24ApplyVehicleCameraTweaksEP8CVehicle", oApplyTweaks, rApplyTweaks) && ok;
    ok = F(c, "_ZN7CCamera26Find3rdPersonQuickAimPitchEv", oAimPitch, rAimPitch) && ok;
    ok = F(c, "_ZN7CCamera29CameraGenericModeSpecialCasesEP4CPed", oGeneric, rGeneric) && ok;
    ok = F(c, "_ZN7CCamera29CameraVehicleModeSpecialCasesEP8CVehicle", oVehSpecial, rVehSpecial) && ok;
    ok = F(c, "_ZN7CCamera25CameraPedModeSpecialCasesEP4CPed", oPedSpecial, rPedSpecial) && ok;
    ok = F(c, "_ZN7CCamera28CameraPedAimModeSpecialCasesEP4CPed", oPedAimSpecial, rPedAimSpecial) && ok;
    ok = F(c, "_ZN7CCamera16GetLookDirectionEv", oLookDir, rLookDir) && ok;
    ok = F(c, "_ZN7CCamera24GetLookingLRBFirstPersonEv", oLookLRB, rLookLRB) && ok;
    ok = F(c, "_ZN7CCamera28GetLookingForwardFirstPersonEv", oLookFwd, rLookFwd) && ok;
    if (!ok) return;

    Bytes o = pat(kCamSize, 199), r = pat(kCamSize, 199);
    auto both = [&](const char* what) { cmp(c, o, r, what, {0, 0x18}); };
    auto cmpColVars = [&](const char* what) {
        c.expectEq<int>(*curO, *curR, what);
        c.expectF32(*distO, *distR, what);
        // gpCamColVars holds a pointer value; read through globals.
        char* gpValO = *reinterpret_cast<char**>(gpO);
        char* gpValR = *reinterpret_cast<char**>(gpR);
        c.expectEq<int64_t>(gpValO - baseO, gpValR - baseR, what);
    };
    auto seedColVars = [&](uint8_t cur) {
        *curO = cur;
        *curR = cur;
        *distO = 7.0f;
        *distR = 7.0f;
        *reinterpret_cast<char**>(gpO) = baseO;
        *reinterpret_cast<char**>(gpR) = baseR;
    };
    for (int set : {0, 5, 27}) {
        seedColVars(200);
        oSetDataSet(set);
        rSetDataSet(set);
        cmpColVars("SetCamCollisionVarDataSet");
    }
    seedColVars(5);
    oSetDataSet(5);
    rSetDataSet(5);
    cmpColVars("SetCamCollisionVarDataSet same-index early");
    for (int mode = -1; mode <= 3; ++mode)
        for (int zoom = 0; zoom <= 2; ++zoom) {
            seedColVars(200);
            oColPed(mode, zoom);
            rColPed(mode, zoom);
            cmpColVars("SetColVarsPed");
        }
    for (int mode = -1; mode <= 7; ++mode)
        for (int zoom = 0; zoom <= 2; ++zoom) {
            seedColVars(200);
            oColVehicle(mode, zoom);
            rColVehicle(mode, zoom);
            cmpColVars("SetColVarsVehicle");
        }
    for (int weapon = -1; weapon <= 5; ++weapon) {
        seedColVars(200);
        oAimWeapon(weapon);
        rAimWeapon(weapon);
        cmpColVars("SetColVarsAimWeapon");
    }
    for (int type = -1; type <= 7; ++type) {
        int posO = -99, posR = -99;
        bool ro = oArrPos(o.data(), type, posO);
        bool rr = rArrPos(r.data(), type, posR);
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0, "GetArrPosForVehicleType ret");
        c.expectEq<int>(posO, posR, "GetArrPosForVehicleType pos");
    }
    // Tweaks: m_bInitedVehicleCamTweaks +0xD78 (TERAMATI); paksa
    // jalur inisialisasi tabel agar deterministik, lalu apply
    // model cocok (501 = entri 0) dan tidak cocok.
    o[0xD78] = 0;
    r[0xD78] = 0;
    oInitTweaks(o.data());
    rInitTweaks(r.data());
    both("InitCameraVehicleTweaks");
    Bytes vehicle = zero(0x800);
    for (int16_t model : {int16_t(501), int16_t(400), int16_t(-1)}) {
        put<int16_t>(vehicle, 0x32, model);
        oApplyTweaks(o.data(), vehicle.data());
        rApplyTweaks(r.data(), vehicle.data());
        both("ApplyVehicleCameraTweaks");
        oApplyTweaks(o.data(), vehicle.data());
        rApplyTweaks(r.data(), vehicle.data());
        both("ApplyVehicleCameraTweaks same model early");
    }
    // Aim pitch.
    float *multO, *multR, *aspectO, *aspectR;
    ok = D(c, "_ZN7CCamera22m_f3rdPersonCHairMultYE", multO, multR);
    ok = D(c, "_ZN5CDraw15ms_fAspectRatioE", aspectO, aspectR) && ok;
    if (!ok) return;
    put<uint8_t>(o, 0x5F, 0);
    put<uint8_t>(r, 0x5F, 0);
    for (float alpha : {0.0f, 0.3f, -0.7f}) {
        put<float>(o, kCams + 0x84, alpha);
        put<float>(r, kCams + 0x84, alpha);
        put<float>(o, kCams + 0x8C, 70.0f);
        put<float>(r, kCams + 0x8C, 70.0f);
        *multO = 0.4f;
        *multR = 0.4f;
        *aspectO = 1.777f;
        *aspectR = 1.777f;
        c.expectF32(oAimPitch(o.data()), rAimPitch(r.data()),
                    "Find3rdPersonQuickAimPitch");
    }
    // Special cases + collision flags.
    uint8_t *colVehO, *colVehR, *colPedO, *colPedR, *colObjO, *colObjR;
    float *relVelO, *relVelR;
    ok = true;
    ok = D(c, "_ZN10CCollision23bCamCollideWithVehiclesE", colVehO, colVehR) && ok;
    ok = D(c, "_ZN10CCollision19bCamCollideWithPedsE", colPedO, colPedR) && ok;
    ok = D(c, "_ZN10CCollision22bCamCollideWithObjectsE", colObjO, colObjR) && ok;
    ok = D(c, "_ZN10CCollision29relVelCamCollisionVehiclesSqrE", relVelO, relVelR) && ok;
    if (!ok) return;
    auto seedColFlags = [&]() {
        *colVehO = *colVehR = 9;
        *colPedO = *colPedR = 9;
        *colObjO = *colObjR = 9;
        *relVelO = *relVelR = 9.0f;
        put<int32_t>(o, 0xC74, 0);
        put<int32_t>(r, 0xC74, 0);
    };
    auto cmpColFlags = [&](const char* what) {
        c.expectEq<int>(*colVehO, *colVehR, what);
        c.expectEq<int>(*colPedO, *colPedR, what);
        c.expectEq<int>(*colObjO, *colObjR, what);
        c.expectF32(*relVelO, *relVelR, what);
        both(what);
    };
    seedColFlags();
    oGeneric(o.data(), nullptr);
    rGeneric(r.data(), nullptr);
    cmpColFlags("CameraGenericModeSpecialCases null");
    void* extra = reinterpret_cast<void*>(uintptr_t(0x33330000));
    for (int fast = 0; fast < 2; ++fast) {
        seedColFlags();
        Bytes veh = zero(0x700);
        put<Vec3>(veh, 0x68, fast ? Vec3{1, 0, 0} : Vec3{0.1f, 0, 0});
        put<void*>(veh, 0x640, extra);
        oVehSpecial(o.data(), veh.data());
        rVehSpecial(r.data(), veh.data());
        cmpColFlags("CameraVehicleModeSpecialCases");
    }
    seedColFlags();
    oPedSpecial(o.data(), nullptr);
    rPedSpecial(r.data(), nullptr);
    cmpColFlags("CameraPedModeSpecialCases");
    for (int variant = 0; variant < 2; ++variant) {
        seedColFlags();
        Bytes ped = zero(0x800);
        ped[0x585] = variant ? 1 : 0;
        put<void*>(ped, 0x708, extra);
        oPedAimSpecial(o.data(), ped.data());
        rPedAimSpecial(r.data(), ped.data());
        cmpColFlags("CameraPedAimModeSpecialCases");
    }
    (void)oLookDir; (void)rLookDir; (void)oLookLRB; (void)rLookLRB;
    (void)oLookFwd; (void)rLookFwd; // look isolated below (r3)
}

DT_TEST(camera, look_direction,
        "_ZN7CCamera16GetLookDirectionEv",
        "_ZN7CCamera24GetLookingLRBFirstPersonEv",
        "_ZN7CCamera28GetLookingForwardFirstPersonEv") {
    IntThis oLookDir, rLookDir;
    BoolThis oLookLRB, rLookLRB, oLookFwd, rLookFwd;
    bool ok = true;
    ok = F(c, "_ZN7CCamera16GetLookDirectionEv", oLookDir, rLookDir) && ok;
    ok = F(c, "_ZN7CCamera24GetLookingLRBFirstPersonEv", oLookLRB, rLookLRB) && ok;
    ok = F(c, "_ZN7CCamera28GetLookingForwardFirstPersonEv", oLookFwd, rLookFwd) && ok;
    if (!ok) return;
    Bytes o = pat(kCamSize, 199), r = pat(kCamSize, 199);
    put<uint8_t>(o, 0x5F, 0);
    put<uint8_t>(r, 0x5F, 0);
    // Sweep all eCamMode values (0..59) so other first-person
    // modes (34/41/42/45) are covered too; label with mode/dir.
    for (int16_t mode = 0; mode <= 59; ++mode) {
        put<int16_t>(o, kCams + 0x0E, mode);
        put<int16_t>(r, kCams + 0x0E, mode);
        for (int dir : {0, 1, 2, 3}) {
            put<int32_t>(o, kCams + 0x20, dir);
            put<int32_t>(r, kCams + 0x20, dir);
            char buf[96];
            std::snprintf(buf, sizeof buf,
                          "GetLookDirection mode=%d dir=%d", mode, dir);
            c.expectEq<int>(oLookDir(o.data()), rLookDir(r.data()), buf);
            std::snprintf(buf, sizeof buf,
                          "GetLookingLRBFirstPerson mode=%d dir=%d",
                          mode, dir);
            c.expectEq<int>(oLookLRB(o.data()) ? 1 : 0,
                            rLookLRB(r.data()) ? 1 : 0, buf);
            std::snprintf(buf, sizeof buf,
                          "GetLookingForwardFirstPerson mode=%d dir=%d",
                          mode, dir);
            c.expectEq<int>(oLookFwd(o.data()) ? 1 : 0,
                            rLookFwd(r.data()) ? 1 : 0, buf);
        }
    }
}

// ==================================================================
// CAMERA: mirror / frustum / derived / sphere visible / interpol
// ==================================================================
namespace {
// r7 mirror_3_1..3 crash: TransformVectors/RwV3dTransformPoints
// dispatch through RwEngineInstance + vectorModule globals
// (TERAMATI RwV3dTransformVector 0x28239C); with no engine
// opened both sides deref a null engine. Fabricate one engine
// block per side and run each side's own module-open functions
// on it, as in test_animation's setupRwEngine.
bool setupRwEngineMirror(dt::Ctx& c) {
    static bool done = false;
    if (done) return true;
    using OpenFn = void* (*)(void*, int32_t, int32_t);
    using MemOpenFn = int32_t (*)(const void*);
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    OpenFn oErr, rErr, oVec, rVec, oMat, rMat;
    MemOpenFn oMem, rMem;
    void *oAlloc, *rAlloc, *oFree, *rFree;
    if (!oEng || !rEng ||
        !c.pair("_Z12_rwErrorOpenPvii", oErr, rErr) ||
        !c.pair("_Z13_rwVectorOpenPvii", oVec, rVec) ||
        !c.pair("_Z13_rwMatrixOpenPvii", oMat, rMat) ||
        !c.pair("_Z13_rwMemoryOpenPK17RwMemoryFunctions", oMem, rMem) ||
        !c.pair("_Z20_rwFreeListAllocRealP10RwFreeList", oAlloc, rAlloc) ||
        !c.pair("_Z19_rwFreeListFreeRealP10RwFreeListPv", oFree, rFree))
        return false;
    alignas(16) static unsigned char oBlock[0x800];
    alignas(16) static unsigned char rBlock[0x800];
    struct Side {
        unsigned char* block;
        void** engine;
        OpenFn err, vec, mat;
        MemOpenFn mem;
        void* alloc;
        void* freeFn;
    };
    const Side sides[] = {
        {oBlock, oEng, oErr, oVec, oMat, oMem, oAlloc, oFree},
        {rBlock, rEng, rErr, rVec, rMat, rMem, rAlloc, rFree},
    };
    for (const Side& s : sides) {
        std::memset(s.block, 0, 0x800);
        putp<void*>(s.block, 0x248,
                    reinterpret_cast<void*>(&std::malloc));
        putp<void*>(s.block, 0x250,
                    reinterpret_cast<void*>(&std::free));
        putp<void*>(s.block, 0x258,
                    reinterpret_cast<void*>(&std::realloc));
        putp<void*>(s.block, 0x260,
                    reinterpret_cast<void*>(&std::calloc));
        putp<void*>(s.block, 0x268, s.alloc);
        putp<void*>(s.block, 0x270, s.freeFn);
        *s.engine = s.block;
        s.mem(nullptr);
        s.err(s.block, 0x400, 0x8);
        s.vec(s.block, 0x410, 0x30);
        s.mat(s.block, 0x440, 0x28);
    }
    done = true;
    return true;
}
void case_mirror_frustum_sphere_upto(dt::Ctx& c, int upto,
                                     int from = 1) {
    TimerGlobals t;
    if (!resolveTimer(c, t)) return;
    seedRs(t, 1920, 1080);
    float *fovO, *fovR, *nearO, *nearR, *farO, *farR;
    bool ok = true;
    ok = D(c, "_ZN5CDraw7ms_fFOVE", fovO, fovR) && ok;
    ok = D(c, "_ZN5CDraw13ms_fNearClipZE", nearO, nearR) && ok;
    ok = D(c, "_ZN5CDraw12ms_fFarClipZE", farO, farR) && ok;
    if (!ok) return;
    *fovO = *fovR = 70.0f;
    *nearO = *nearR = 0.3f;
    *farO = *farR = 1000.0f;

    using MirrorMatFn = void (*)(void*, Vec3, float, void*, void*);
    MirrorMatFn oMirrorMat, rMirrorMat;
    using DealMirrorFn = void (*)(void*, bool, Vec3, float, void*);
    DealMirrorFn oDeal, rDeal;
    using BoolArgFn = void (*)(void*, bool);
    BoolArgFn oFrustum, rFrustum;
    using DerivedFn = void (*)(void*, bool, bool);
    DerivedFn oDerived, rDerived;
    using SphereFn = bool (*)(void*, const Vec3&, float);
    SphereFn oSphere, rSphere;
    using StoreFn = void (*)(void*, Vec3&, Vec3&, Vec3&, float&);
    StoreFn oStore, rStore;
    ok = true;
    ok = F(c, "_ZN7CCamera23CalculateMirroredMatrixE7CVectorfP7CMatrixS2_", oMirrorMat, rMirrorMat) && ok;
    ok = F(c, "_ZN7CCamera39DealWithMirrorBeforeConstructRenderListEb7CVectorfP7CMatrix", oDeal, rDeal) && ok;
    ok = F(c, "_ZN7CCamera22CalculateFrustumPlanesEb", oFrustum, rFrustum) && ok;
    ok = F(c, "_ZN7CCamera22CalculateDerivedValuesEbb", oDerived, rDerived) && ok;
    ok = F(c, "_ZN7CCamera15IsSphereVisibleERK7CVectorf", oSphere, rSphere) && ok;
    ok = F(c, "_ZN7CCamera25StoreValuesDuringInterPolER7CVectorS1_S1_Rf", oStore, rStore) && ok;
    if (!ok) return;

    auto makeMatrix = [&](float tx, float ty, float tz, float yaw) {
        Bytes m = zero(0x50);
        float cs = std::cos(yaw), sn = std::sin(yaw);
        // CMatrix axes: X +0x00, Y +0x10, Z +0x20, T +0x30 (vec3+pad)
        put<Vec3>(m, 0x00, Vec3{cs, sn, 0});
        put<Vec3>(m, 0x10, Vec3{-sn, cs, 0});
        put<Vec3>(m, 0x20, Vec3{0, 0, 1});
        put<Vec3>(m, 0x30, Vec3{tx, ty, tz});
        return m;
    };
    Bytes o = pat(kCamSize, 211), r = pat(kCamSize, 211);
    // CMatrix::operator= menulis ke m_pAttachMatrix (+0x40) bila
    // non-null; buffer pola membuat DealWithMirror/
    // CalculateDerivedValues deref pointer sampah (crash adapter).
    // Ctor CCamera meng-nol-kan slot ini; lakukan hal sama untuk
    // semua embedded matrix (+0x48 owner word sekalian).
    for (size_t m : {0x970, 0x9C0, 0xA10, 0xA60, 0xAB0, 0xB00}) {
        put<void*>(o, m + 0x40, nullptr);
        put<void*>(r, m + 0x40, nullptr);
        put<uint32_t>(o, m + 0x48, 0);
        put<uint32_t>(r, m + 0x48, 0);
    }
    // CMatrix pad words (+0xC/+0x1C/+0x2C/+0x3C of each embedded
    // matrix) are left at the prefill pattern by orig and zeroed
    // by rev (r5 DealWithMirror computed diff @2748 orig=7c
    // rev=00 = m_matMirrorInverse pad); normalise them out.
    auto both = [&](const char* what) {
        Bytes x = o, y = r;
        for (size_t m : {0x970, 0x9C0, 0xA10, 0xA60, 0xAB0, 0xB00})
            for (size_t pad : {0xC, 0x1C, 0x2C, 0x3C}) {
                std::memset(x.data() + m + pad, 0, 4);
                std::memset(y.data() + m + pad, 0, 4);
            }
        cmp(c, x, y, what, {0, 0x18});
    };
    Bytes camMat = makeMatrix(100, 200, 10, 0.3f);
    // r6 frustum/derived/sphere crash: TransformVectors
    // (orig, also bound from rev) uses CGame::
    // m_pWorkingMatrix1 as RwMatrix scratch; it is null
    // until game init. Seed fake scratch both sides, and
    // give every embedded matrix a valid camMat so
    // segment-only entry does not run on pattern axes.
    // r7: also fabricate RwEngineInstance (see helper above).
    if (!setupRwEngineMirror(c)) return;
    {
        alignas(16) static unsigned char workO[0x40], workR[0x40];
        std::memset(workO, 0, sizeof workO);
        std::memset(workR, 0, sizeof workR);
        void **wmO = nullptr, **wmR = nullptr;
        if (D(c, "_ZN5CGame17m_pWorkingMatrix1E", wmO, wmR)) {
            *wmO = workO;
            *wmR = workR;
        }
        for (size_t m : {0x970, 0x9C0, 0xA10, 0xA60, 0xAB0, 0xB00}) {
            std::memcpy(o.data() + m, camMat.data(), 0x40);
            std::memcpy(r.data() + m, camMat.data(), 0x40);
        }
        std::memset(o.data() + 0xB50, 0, 0x90);
        std::memset(r.data() + 0xB50, 0, 0x90);
    }
    // Segment-only entry must not inherit seg2's fixups.
    put<void*>(o, 0x18, nullptr);
    put<void*>(r, 0x18, nullptr);
    put<Vec3>(o, 0x08, Vec3{100, 200, 10});
    put<Vec3>(r, 0x08, Vec3{100, 200, 10});
    // Segment-only mode (r5: mirror_3/_4 crash; split per
    // sub-step so one crash blocks only its own segment).
    if (from == 2) goto mseg2;
    if (from == 3) goto mseg3;
    if (from == 4) goto mseg4;
    if (from == 5) goto mseg5;
    if (from == 6) goto mseg6;
    if (upto < 1) return; // split checkpoint
    {
    // Mirrored matrix: unit / tilted / zero normals.
    for (Vec3 n : {Vec3{0, 0, 1}, Vec3{0.6f, 0.8f, 0}, Vec3{0, 0, 0},
                   Vec3{1, 0, 0}}) {
        Bytes in = makeMatrix(10, 20, 30, 0.7f);
        Bytes outO = pat(0x50, 223), outR = pat(0x50, 223);
        oMirrorMat(o.data(), n, 5.0f, in.data(), outO.data());
        rMirrorMat(r.data(), n, 5.0f, in.data(), outR.data());
        for (size_t pad : {0xC, 0x1C, 0x2C, 0x3C}) {
            std::memset(outO.data() + pad, 0, 4);
            std::memset(outR.data() + pad, 0, 4);
        }
        cmp(c, outO, outR, "CalculateMirroredMatrix");
    }
    // Deal with mirror: inactive, explicit matrix, computed.
    std::memcpy(o.data() + 0x970, camMat.data(), 0x50);
    std::memcpy(r.data() + 0x970, camMat.data(), 0x50);
    oDeal(o.data(), false, Vec3{0, 0, 1}, 0.0f, nullptr);
    rDeal(r.data(), false, Vec3{0, 0, 1}, 0.0f, nullptr);
    both("DealWithMirror inactive");
    Bytes explicitMat = makeMatrix(1, 2, 3, 1.1f);
    oDeal(o.data(), true, Vec3{0, 0, 1}, 0.0f, explicitMat.data());
    rDeal(r.data(), true, Vec3{0, 0, 1}, 0.0f, explicitMat.data());
    both("DealWithMirror explicit");
    oDeal(o.data(), true, Vec3{0, 0, 1}, 4.0f, nullptr);
    rDeal(r.data(), true, Vec3{0, 0, 1}, 4.0f, nullptr);
    both("DealWithMirror computed");
    }
  mseg2:
    if (upto < 2) return; // split checkpoint (frustum)
    {
    put<void*>(o, 0x18, nullptr);
    put<void*>(r, 0x18, nullptr);
    put<Vec3>(o, 0x08, Vec3{100, 200, 10});
    put<Vec3>(r, 0x08, Vec3{100, 200, 10});
    for (int mirror = 0; mirror < 2; ++mirror) {
        stageMarkModels(mirror ? "mirror frustum mirror orig"
                               : "mirror frustum orig");
        oFrustum(o.data(), mirror != 0);
        stageMarkModels("mirror frustum rev");
        rFrustum(r.data(), mirror != 0);
        both("CalculateFrustumPlanes");
    }
    }
  mseg3:
    if (upto < 3) return; // split checkpoint (derived)
    {
    for (int mirror = 0; mirror < 2; ++mirror)
        for (int heading = 0; heading < 2; ++heading) {
            std::memcpy(o.data() + 0x970, camMat.data(), 0x50);
            std::memcpy(r.data() + 0x970, camMat.data(), 0x50);
            stageMarkModels("mirror derived orig");
            oDerived(o.data(), mirror != 0, heading != 0);
            stageMarkModels("mirror derived rev");
            rDerived(r.data(), mirror != 0, heading != 0);
            both("CalculateDerivedValues");
        }
    // Degenerate camera matrix xy/yy zero.
    Bytes degen = makeMatrix(0, 0, 0, 0);
    put<float>(degen, 0x10, 0.0f); // yy
    put<float>(degen, 0x14, 0.0f);
    std::memcpy(o.data() + 0x970, degen.data(), 0x50);
    std::memcpy(r.data() + 0x970, degen.data(), 0x50);
    stageMarkModels("mirror derived degenerate orig");
    oDerived(o.data(), false, true);
    rDerived(r.data(), false, true);
    both("CalculateDerivedValues degenerate");
    }
  mseg4:
    if (upto < 4) return; // split checkpoint (sphere)
    {
    // Sphere visible: sphere-map path, then frustum path.
    std::memcpy(o.data() + 0x970, camMat.data(), 0x50);
    std::memcpy(r.data() + 0x970, camMat.data(), 0x50);
    stageMarkModels("mirror derived sphere setup orig");
    oDerived(o.data(), false, false);
    stageMarkModels("mirror derived sphere setup rev");
    rDerived(r.data(), false, false);
    stageMarkModels("mirror sphere-map");
    put<float>(o, 0x96C, 100.0f); // squared radius stored
    put<float>(r, 0x96C, 100.0f);
    for (Vec3 p : {Vec3{100, 200, 10}, Vec3{105, 200, 10},
                   Vec3{200, 200, 10}}) {
        c.expectEq<int>(oSphere(o.data(), p, 1.0f) ? 1 : 0,
                        rSphere(r.data(), p, 1.0f) ? 1 : 0,
                        "IsSphereVisible sphere-map");
    }
    put<float>(o, 0x96C, 0.0f);
    put<float>(r, 0x96C, 0.0f);
    put<uint8_t>(o, 0x968, 0);
    put<uint8_t>(r, 0x968, 0);
    stageMarkModels("mirror sphere frustum");
    for (Vec3 p : {Vec3{100, 260, 10}, Vec3{100, 140, 10},
                   Vec3{300, 200, 10}, Vec3{100, 200, 500},
                   Vec3{100, 200, 10}}) {
        c.expectEq<int>(oSphere(o.data(), p, 2.0f) ? 1 : 0,
                        rSphere(r.data(), p, 2.0f) ? 1 : 0,
                        "IsSphereVisible frustum");
    }
    }
  mseg5:
    if (upto < 5) return; // split checkpoint (mirror fallback)
    {
    // Mirror fallback path.
    oDeal(o.data(), true, Vec3{0, 1, 0}, 200.0f, nullptr);
    rDeal(r.data(), true, Vec3{0, 1, 0}, 200.0f, nullptr);
    oFrustum(o.data(), true);
    rFrustum(r.data(), true);
    for (Vec3 p : {Vec3{100, 140, 10}, Vec3{100, 260, 10}}) {
        c.expectEq<int>(oSphere(o.data(), p, 2.0f) ? 1 : 0,
                        rSphere(r.data(), p, 2.0f) ? 1 : 0,
                        "IsSphereVisible mirror fallback");
    }
    }
  mseg6:
    if (upto < 6) return; // split checkpoint (store)
    {
    // Store interpolation values.
    Vec3 src{10, 20, 30}, tgt{0, 0, 10}, up{0, 0, 1};
    float fov = 65.0f;
    oStore(o.data(), src, tgt, up, fov);
    rStore(r.data(), src, tgt, up, fov);
    both("StoreValuesDuringInterPol");
    Vec3 src2{0, 0, 0}, tgt2{0, 0, 0};
    oStore(o.data(), src2, tgt2, up, fov);
    rStore(r.data(), src2, tgt2, up, fov);
    both("StoreValuesDuringInterPol coincident");
    }
}
} // namespace

DT_TEST(camera, mirror_frustum_sphere_2,
        "_ZN7CCamera23CalculateMirroredMatrixE7CVectorfP7CMatrixS2_",
        "_ZN7CCamera39DealWithMirrorBeforeConstructRenderListEb7CVectorfP7CMatrix") {
    case_mirror_frustum_sphere_upto(c, 1);
}

DT_TEST(camera, mirror_frustum_sphere_3_1,
        "_ZN7CCamera22CalculateFrustumPlanesEb") {
    case_mirror_frustum_sphere_upto(c, 2, 2);
}

DT_TEST(camera, mirror_frustum_sphere_3_2,
        "_ZN7CCamera22CalculateDerivedValuesEbb") {
    case_mirror_frustum_sphere_upto(c, 3, 3);
}

DT_TEST(camera, mirror_frustum_sphere_3_3,
        "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
        "_ZN7CCamera39DealWithMirrorBeforeConstructRenderListEb7CVectorfP7CMatrix",
        "_ZN7CCamera22CalculateFrustumPlanesEb") {
    case_mirror_frustum_sphere_upto(c, 5, 4);
}

DT_TEST(camera, mirror_frustum_sphere_4,
        "_ZN7CCamera25StoreValuesDuringInterPolER7CVectorS1_S1_Rf") {
    case_mirror_frustum_sphere_upto(c, 6, 6);
}

// ==================================================================
// ENTITY: CSimpleTransform / CPlaceable matrix pool
// ==================================================================
DT_TEST(entity, placeable_matrix_pool,
        "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
        "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
        "_ZN16CSimpleTransform6InvertERKS_",
        "_ZN10CPlaceableC1Ev",
        "_ZN10CPlaceableC2Ev",
        "_ZN10CPlaceableD1Ev",
        "_ZN10CPlaceableD2Ev",
        "_ZN10CPlaceable14AllocateMatrixEv",
        "_ZN10CPlaceable9SetMatrixERK7CMatrix",
        "_ZN10CPlaceable12RemoveMatrixEv",
        "_ZN10CPlaceable20AllocateStaticMatrixEv",
        "_ZN10CPlaceable16FreeStaticMatrixEv",
        "_ZNK10CPlaceable12IsWithinAreaEffff",
        "_ZNK10CPlaceable12IsWithinAreaEffffff",
        "_ZN10CPlaceable15InitMatrixArrayEv",
        "_ZN10CPlaceable19ShutdownMatrixArrayEv") {
    using UpdateMatFn = void (*)(const void*, void*);
    UpdateMatFn oUpdRw, rUpdRw, oUpdMat, rUpdMat;
    using InvertFn = void (*)(void*, const void*);
    InvertFn oInvert, rInvert;
    VoidThis oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2, oAlloc, rAlloc,
        oRemove, rRemove, oAllocStatic, rAllocStatic, oFreeStatic,
        rFreeStatic;
    using SetMatrixFn = void (*)(void*, const void*);
    SetMatrixFn oSetMatrix, rSetMatrix;
    using Within2Fn = bool (*)(const void*, float, float, float, float);
    Within2Fn oWithin2, rWithin2;
    using Within3Fn = bool (*)(const void*, float, float, float, float,
                               float, float);
    Within3Fn oWithin3, rWithin3;
    using VoidFn = void (*)();
    VoidFn oInitArr, rInitArr, oShutdownArr, rShutdownArr;
    bool ok = true;
    ok = F(c, "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", oUpdRw, rUpdRw) && ok;
    ok = F(c, "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", oUpdMat, rUpdMat) && ok;
    ok = F(c, "_ZN16CSimpleTransform6InvertERKS_", oInvert, rInvert) && ok;
    ok = F(c, "_ZN10CPlaceableC1Ev", oC1, rC1) && ok;
    ok = F(c, "_ZN10CPlaceableC2Ev", oC2, rC2) && ok;
    ok = F(c, "_ZN10CPlaceableD1Ev", oD1, rD1) && ok;
    ok = F(c, "_ZN10CPlaceableD2Ev", oD2, rD2) && ok;
    ok = F(c, "_ZN10CPlaceable14AllocateMatrixEv", oAlloc, rAlloc) && ok;
    ok = F(c, "_ZN10CPlaceable9SetMatrixERK7CMatrix", oSetMatrix, rSetMatrix) && ok;
    ok = F(c, "_ZN10CPlaceable12RemoveMatrixEv", oRemove, rRemove) && ok;
    ok = F(c, "_ZN10CPlaceable20AllocateStaticMatrixEv", oAllocStatic, rAllocStatic) && ok;
    ok = F(c, "_ZN10CPlaceable16FreeStaticMatrixEv", oFreeStatic, rFreeStatic) && ok;
    ok = F(c, "_ZNK10CPlaceable12IsWithinAreaEffff", oWithin2, rWithin2) && ok;
    ok = F(c, "_ZNK10CPlaceable12IsWithinAreaEffffff", oWithin3, rWithin3) && ok;
    ok = F(c, "_ZN10CPlaceable15InitMatrixArrayEv", oInitArr, rInitArr) && ok;
    ok = F(c, "_ZN10CPlaceable19ShutdownMatrixArrayEv", oShutdownArr, rShutdownArr) && ok;
    if (!ok) return;

    // CSimpleTransform: translate +0x00, heading +0x0C, size 0x10.
    for (float heading : {0.0f, 0.7f, -2.0f, 3.14159f}) {
        Bytes st = zero(0x10);
        put<Vec3>(st, 0, Vec3{10, -20, 30});
        put<float>(st, 0x0C, heading);
        Bytes rwO = pat(0x40, 227), rwR = pat(0x40, 227);
        oUpdRw(st.data(), rwO.data());
        rUpdRw(st.data(), rwR.data());
        cmp(c, rwO, rwR, "CSimpleTransform UpdateRwMatrix");
        Bytes mO = pat(0x50, 229), mR = pat(0x50, 229);
        oUpdMat(st.data(), mO.data());
        rUpdMat(st.data(), mR.data());
        cmp(c, mO, mR, "CSimpleTransform UpdateMatrix");
        Bytes invO = pat(0x10, 233), invR = pat(0x10, 233);
        oInvert(invO.data(), st.data());
        rInvert(invR.data(), st.data());
        cmp(c, invO, invR, "CSimpleTransform Invert");
        Bytes aliasO = st, aliasR = st;
        oInvert(aliasO.data(), aliasO.data());
        rInvert(aliasR.data(), aliasR.data());
        cmp(c, aliasO, aliasR, "CSimpleTransform Invert alias");
    }
    oInitArr();
    rInitArr();
    Bytes o = pat(0x20, 239), r = pat(0x20, 239);
    oC1(o.data());
    rC1(r.data());
    cmp(c, o, r, "CPlaceable C1", {0});
    o = pat(0x20, 239);
    r = pat(0x20, 239);
    oC2(o.data());
    rC2(r.data());
    cmp(c, o, r, "CPlaceable C2", {0});
    auto matContent = [&](Bytes& b, Bytes& out) {
        char* m = get<char*>(b, 0x18);
        out.assign(m, m + 0x50);
    };
    // AllocateMatrix: unity + link back-pointer.
    oAlloc(o.data());
    rAlloc(r.data());
    cmp(c, o, r, "AllocateMatrix buffer", {0, 0x18});
    Bytes matO, matR;
    matContent(o, matO);
    matContent(r, matR);
    cmp(c, matO, matR, "AllocateMatrix unity");
    c.check(get<char*>(o, 0x18) != nullptr &&
                get<char*>(r, 0x18) != nullptr,
            "AllocateMatrix non-null");
    // SetMatrix with existing matrix copies.
    Bytes srcMat = zero(0x50);
    put<Vec3>(srcMat, 0x00, Vec3{0, 1, 0});
    put<Vec3>(srcMat, 0x10, Vec3{-1, 0, 0});
    put<Vec3>(srcMat, 0x20, Vec3{0, 0, 1});
    put<Vec3>(srcMat, 0x30, Vec3{5, 6, 7});
    oSetMatrix(o.data(), srcMat.data());
    rSetMatrix(r.data(), srcMat.data());
    matContent(o, matO);
    matContent(r, matR);
    cmp(c, matO, matR, "SetMatrix copy existing");
    cmp(c, o, r, "SetMatrix buffer", {0, 0x18});
    // IsWithinArea via matrix position (5,6,7).
    struct Area { float a, b, cc, d; };
    for (Area a : {Area{0, 0, 10, 10}, Area{10, 10, 0, 0},
                   Area{5, 6, 5, 6}, Area{6, 0, 10, 10}}) {
        c.expectEq<int>(oWithin2(o.data(), a.a, a.b, a.cc, a.d) ? 1 : 0,
                        rWithin2(r.data(), a.a, a.b, a.cc, a.d) ? 1 : 0,
                        "IsWithinArea 2D matrix");
        c.expectEq<int>(
            oWithin3(o.data(), a.a, a.b, 0, a.cc, a.d, 10) ? 1 : 0,
            rWithin3(r.data(), a.a, a.b, 0, a.cc, a.d, 10) ? 1 : 0,
            "IsWithinArea 3D matrix");
        c.expectEq<int>(
            oWithin3(o.data(), a.a, a.b, 8, a.cc, a.d, 10) ? 1 : 0,
            rWithin3(r.data(), a.a, a.b, 8, a.cc, a.d, 10) ? 1 : 0,
            "IsWithinArea 3D z-out");
    }
    // RemoveMatrix folds back into simple transform.
    oRemove(o.data());
    rRemove(r.data());
    cmp(c, o, r, "RemoveMatrix", {0, 0x18});
    // SetMatrix without matrix + zz==1: simple-transform extract only.
    Bytes o2 = pat(0x20, 241), r2 = pat(0x20, 241);
    oC2(o2.data());
    rC2(r2.data());
    oSetMatrix(o2.data(), srcMat.data());
    rSetMatrix(r2.data(), srcMat.data());
    cmp(c, o2, r2, "SetMatrix zz=1 no-alloc", {0});
    c.check(get<char*>(o2, 0x18) == nullptr &&
                get<char*>(r2, 0x18) == nullptr,
            "SetMatrix zz=1 keeps m_pMat null");
    // SetMatrix without matrix + zz!=1: allocates.
    Bytes tiltMat = srcMat;
    put<float>(tiltMat, 0x28, 0.5f); // zz
    oSetMatrix(o2.data(), tiltMat.data());
    rSetMatrix(r2.data(), tiltMat.data());
    cmp(c, o2, r2, "SetMatrix zz!=1 alloc", {0, 0x18});
    matContent(o2, matO);
    matContent(r2, matR);
    cmp(c, matO, matR, "SetMatrix zz!=1 content");
    // Static matrix alloc/free round trip.
    Bytes o3 = pat(0x20, 251), r3 = pat(0x20, 251);
    oC2(o3.data());
    rC2(r3.data());
    oAllocStatic(o3.data());
    rAllocStatic(r3.data());
    cmp(c, o3, r3, "AllocateStaticMatrix", {0, 0x18});
    matContent(o3, matO);
    matContent(r3, matR);
    cmp(c, matO, matR, "AllocateStaticMatrix content");
    oFreeStatic(o3.data());
    rFreeStatic(r3.data());
    cmp(c, o3, r3, "FreeStaticMatrix", {0, 0x18});
    // Destructors with and without matrix.
    oD1(o2.data());
    rD1(r2.data());
    cmp(c, o2, r2, "CPlaceable D1 with matrix", {0, 0x18});
    Bytes o4 = pat(0x20, 257), r4 = pat(0x20, 257);
    oC2(o4.data());
    rC2(r4.data());
    put<Vec3>(o4, 0x08, Vec3{1, 2, 3});
    put<Vec3>(r4, 0x08, Vec3{1, 2, 3});
    oD2(o4.data());
    rD2(r4.data());
    cmp(c, o4, r4, "CPlaceable D2 no matrix", {0, 0x18});
    oShutdownArr();
    rShutdownArr();
}

// ==================================================================
// ENTITY: CEntity + CPhysical getters/setters/attach
// ==================================================================
namespace {
void case_entity_physical_attach_upto(dt::Ctx& c, int upto) {
    // r8 triage: upto 41..47 = single RW/visibility step of
    // segment 4 (r7 attach_3_3 crash blocks 3_4..8 cumulatively);
    // upto 50 = everything except segment 4.
    int onlyRw = -1;
    bool skipRw = false;
    if (upto >= 41 && upto <= 47) { onlyRw = upto; upto = 4; }
    if (upto == 50) { skipRw = true; upto = 10; }
    TimerGlobals t;
    ModelGlobals go, gr;
    if (!resolveTimer(c, t)) return;
    if (!resolveModelGlobals(c, go, gr)) return;
    *t.msO = 200000;
    *t.msR = 200000;
    *t.stepO = 1.0f;
    *t.stepR = 1.0f;
    // GetIsOnScreen -> CCamera::IsSphereVisible ->
    // RwV3dTransformPoints, and AttachEntityToEntity(ptr)
    // -> RtQuatConvertFromMatrix: both dispatch through
    // RwEngineInstance module globals (r8 entity crash in
    // attach_3_3 and norw; engine was never opened here).
    if (!setupRwEngineMirror(c)) return;
    {
        float *nearO, *nearR, *farO, *farR;
        if (D(c, "_ZN5CDraw13ms_fNearClipZE", nearO, nearR))
            *nearO = *nearR = 0.3f;
        if (D(c, "_ZN5CDraw12ms_fFarClipZE", farO, farR))
            *farO = *farR = 1000.0f;
    }

    // Matrix pool for CPhysical ctor (AllocateStaticMatrix).
    using VoidFn = void (*)();
    VoidFn oInitArr, rInitArr;
    if (!F(c, "_ZN10CPlaceable15InitMatrixArrayEv", oInitArr, rInitArr))
        return;
    oInitArr();
    rInitArr();

    VoidThis oEC1, rEC1, oEC2, rEC2, oED1, rED1, oED2, rED2;
    bool ok = true;
    ok = F(c, "_ZN7CEntityC1Ev", oEC1, rEC1) && ok;
    ok = F(c, "_ZN7CEntityC2Ev", oEC2, rEC2) && ok;
    ok = F(c, "_ZN7CEntityD1Ev", oED1, rED1) && ok;
    ok = F(c, "_ZN7CEntityD2Ev", oED2, rED2) && ok;
    if (!ok) return;
    constexpr size_t kEntSize = 0x200; // covers derived reads (+0x1A4)
    Bytes o = pat(kEntSize, 263), r = pat(kEntSize, 263);
    oEC1(o.data());
    rEC1(r.data());
    cmp(c, o, r, "CEntity C1", {0, 0x18, 0x30});
    o = pat(kEntSize, 263);
    r = pat(kEntSize, 263);
    oEC2(o.data());
    rEC2(r.data());
    cmp(c, o, r, "CEntity C2", {0, 0x18, 0x30});
    oED1(o.data());
    rED1(r.data());
    cmp(c, o, r, "CEntity D1", {0, 0x18, 0x30});
    o = pat(kEntSize, 263);
    r = pat(kEntSize, 263);
    oEC2(o.data());
    rEC2(r.data());
    oED2(o.data());
    rED2(r.data());
    cmp(c, o, r, "CEntity D2", {0, 0x18, 0x30});

    // Small virtuals / no-ops.
    using BoolArgFn = void (*)(void*, bool);
    BoolArgFn oSetStatic, rSetStatic, oRemoveLighting, rRemoveLighting;
    VoidThis oProcCtl, rProcCtl, oProcCol, rProcCol, oProcShift,
        rProcShift, oFlagDestroy, rFlagDestroy, oDetachRw, rDetachRw,
        oDeleteRw, rDeleteRw, oUpdateFrame, rUpdateFrame, oUpdateAnim,
        rUpdateAnim, oSetupBig, rSetupBig, oPrune, rPrune, oResolve,
        rResolve;
    using TestColFn = bool (*)(void*, bool);
    TestColFn oTestCol, rTestCol;
    using TeleportFn = void (*)(void*, Vec3, uint8_t);
    TeleportFn oTeleport, rTeleport;
    using PreColFn = void (*)(void*, void*, bool, bool&, bool&, bool&,
                              bool&);
    PreColFn oPreCol, rPreCol;
    using CalcStepsFn = int (*)(void*, bool&, bool&);
    CalcStepsFn oCalcSteps, rCalcSteps;
    using SetModelFn = void (*)(void*, uint32_t);
    SetModelFn oSetModel, rSetModel;
    BoolThis oHasPreRender, rHasPreRender, oNoFlyers, rNoFlyers,
        oIsVisible, rIsVisible, oOnScreen, rOnScreen, oSetupLighting,
        rSetupLighting;
    using BoundRectFn = Rect4 (*)(const void*);
    BoundRectFn oBoundRect, rBoundRect, oPhysBoundRect, rPhysBoundRect;
    using BoundCentreFn = Vec3 (*)(const void*);
    BoundCentreFn oBoundCentre, rBoundCentre;
    using BoundCentreOutFn = void (*)(const void*, Vec3&);
    BoundCentreOutFn oBoundCentreOut, rBoundCentreOut;
    using TouchingFn = bool (*)(const void*, void*);
    TouchingFn oTouching, rTouching;
    using TouchingPtFn = bool (*)(const void*, const Vec3&, float);
    TouchingPtFn oTouchingPt, rTouchingPt;
    using SectorFn = bool (*)(void*, int, int);
    SectorFn oSector, rSector;
    using FloatThis = float (*)(void*);
    FloatThis oDistBase, rDistBase;
    PtrThis oGetCol, rGetCol;
    using RefFn = void (*)(void*, void**);
    RefFn oRegister, rRegister, oCleanUp, rCleanUp;
    ok = true;
    ok = F(c, "_ZN7CEntity11SetIsStaticEb", oSetStatic, rSetStatic) && ok;
    ok = F(c, "_ZN7CEntity14ProcessControlEv", oProcCtl, rProcCtl) && ok;
    ok = F(c, "_ZN7CEntity16ProcessCollisionEv", oProcCol, rProcCol) && ok;
    ok = F(c, "_ZN7CEntity12ProcessShiftEv", oProcShift, rProcShift) && ok;
    ok = F(c, "_ZN7CEntity13TestCollisionEb", oTestCol, rTestCol) && ok;
    ok = F(c, "_ZN7CEntity8TeleportE7CVectorh", oTeleport, rTeleport) && ok;
    ok = F(c, "_ZN7CEntity30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_", oPreCol, rPreCol) && ok;
    ok = F(c, "_ZN7CEntity31SpecialEntityCalcCollisionStepsERbS0_", oCalcSteps, rCalcSteps) && ok;
    ok = F(c, "_ZN7CEntity30FlagToDestroyWhenNextProcessedEv", oFlagDestroy, rFlagDestroy) && ok;
    ok = F(c, "_ZN7CEntity21SetModelIndexNoCreateEj", oSetModel, rSetModel) && ok;
    ok = F(c, "_ZN7CEntity19HasPreRenderEffectsEv", oHasPreRender, rHasPreRender) && ok;
    ok = F(c, "_ZN7CEntity24DoesNotCollideWithFlyersEv", oNoFlyers, rNoFlyers) && ok;
    ok = F(c, "_ZNK7CEntity12GetBoundRectEv", oBoundRect, rBoundRect) && ok;
    ok = F(c, "_ZNK7CEntity14GetBoundCentreEv", oBoundCentre, rBoundCentre) && ok;
    ok = F(c, "_ZNK7CEntity14GetBoundCentreER7CVector", oBoundCentreOut, rBoundCentreOut) && ok;
    ok = F(c, "_ZNK7CEntity13GetIsTouchingEPS_", oTouching, rTouching) && ok;
    ok = F(c, "_ZNK7CEntity13GetIsTouchingERK7CVectorf", oTouchingPt, rTouchingPt) && ok;
    ok = F(c, "_ZN7CEntity18DetachFromRwObjectEv", oDetachRw, rDetachRw) && ok;
    ok = F(c, "_ZN7CEntity14DeleteRwObjectEv", oDeleteRw, rDeleteRw) && ok;
    ok = F(c, "_ZN7CEntity13UpdateRwFrameEv", oUpdateFrame, rUpdateFrame) && ok;
    ok = F(c, "_ZN7CEntity10UpdateAnimEv", oUpdateAnim, rUpdateAnim) && ok;
    ok = F(c, "_ZN7CEntity9IsVisibleEv", oIsVisible, rIsVisible) && ok;
    ok = F(c, "_ZN7CEntity13GetIsOnScreenEv", oOnScreen, rOnScreen) && ok;
    ok = F(c, "_ZN7CEntity27LivesInThisNonOverlapSectorEii", oSector, rSector) && ok;
    ok = F(c, "_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv", oDistBase, rDistBase) && ok;
    ok = F(c, "_ZN7CEntity11GetColModelEv", oGetCol, rGetCol) && ok;
    ok = F(c, "_ZN7CEntity16SetupBigBuildingEv", oSetupBig, rSetupBig) && ok;
    ok = F(c, "_ZN7CEntity17RegisterReferenceEPPS_", oRegister, rRegister) && ok;
    ok = F(c, "_ZN7CEntity15PruneReferencesEv", oPrune, rPrune) && ok;
    ok = F(c, "_ZN7CEntity19CleanUpOldReferenceEPPS_", oCleanUp, rCleanUp) && ok;
    ok = F(c, "_ZN7CEntity17ResolveReferencesEv", oResolve, rResolve) && ok;
    ok = F(c, "_ZN7CEntity13SetupLightingEv", oSetupLighting, rSetupLighting) && ok;
    ok = F(c, "_ZN7CEntity14RemoveLightingEb", oRemoveLighting, rRemoveLighting) && ok;
    if (!ok) return;

    if (upto < 1) return; // split checkpoint
    o = pat(kEntSize, 269);
    r = pat(kEntSize, 269);
    oEC2(o.data());
    rEC2(r.data());
    auto bothEnt = [&](const char* what) {
        cmp(c, o, r, what, {0, 0x18, 0x30, 0x38});
    };
    oSetStatic(o.data(), true);
    rSetStatic(r.data(), true);
    bothEnt("SetIsStatic true");
    oSetStatic(o.data(), false);
    rSetStatic(r.data(), false);
    bothEnt("SetIsStatic false");
    oProcCtl(o.data());
    rProcCtl(r.data());
    oProcCol(o.data());
    rProcCol(r.data());
    oProcShift(o.data());
    rProcShift(r.data());
    oFlagDestroy(o.data());
    rFlagDestroy(r.data());
    bothEnt("entity empty virtuals");
    c.expectEq<int>(oTestCol(o.data(), true) ? 1 : 0,
                    rTestCol(r.data(), true) ? 1 : 0, "TestCollision");
    oTeleport(o.data(), Vec3{1, 2, 3}, 1);
    rTeleport(r.data(), Vec3{1, 2, 3}, 1);
    bothEnt("Teleport no-op");
    bool b1o = true, b2o = false, b3o = true, b4o = false;
    bool b1r = true, b2r = false, b3r = true, b4r = false;
    oPreCol(o.data(), nullptr, true, b1o, b2o, b3o, b4o);
    rPreCol(r.data(), nullptr, true, b1r, b2r, b3r, b4r);
    c.expectEq<int>(b1o + b2o * 2 + b3o * 4 + b4o * 8,
                    b1r + b2r * 2 + b3r * 4 + b4r * 8,
                    "SpecialEntityPreCollisionStuff refs");
    bothEnt("SpecialEntityPreCollisionStuff");
    bool s1o = false, s2o = false, s1r = false, s2r = false;
    c.expectEq<int>(oCalcSteps(o.data(), s1o, s2o),
                    rCalcSteps(r.data(), s1r, s2r),
                    "SpecialEntityCalcCollisionSteps");
    // Fake model info + col model in slot 500.
    Bytes colO = zero(0x38), colR = zero(0x38);
    for (Bytes* col : {&colO, &colR}) {
        put<Vec3>(*col, 0x00, Vec3{-2, -3, -1});
        put<Vec3>(*col, 0x0C, Vec3{2, 3, 4});
        put<Vec3>(*col, 0x18, Vec3{0.5f, 0, 1.5f});
        put<float>(*col, 0x24, 5.0f);
    }
    Bytes modelO = zero(0x48), modelR = zero(0x48);
    pokeVtable(c, "_ZTV16CAtomicModelInfo", modelO, modelR);
    put<void*>(modelO, 0x30, colO.data());
    put<void*>(modelR, 0x30, colR.data());
    void* savedPtrO = go.ptrs[500];
    void* savedPtrR = gr.ptrs[500];
    go.ptrs[500] = modelO.data();
    gr.ptrs[500] = modelR.data();
    // SetModelIndexNoCreate flag propagation sweep.
    for (uint16_t mflags : {uint16_t(0), uint16_t(0x2), uint16_t(0x40),
                            uint16_t(0x42), uint16_t(0x800),
                            uint16_t(0x1000), uint16_t(0x4800),
                            uint16_t(0x400)}) {
        put<uint16_t>(modelO, 0x2C, mflags);
        put<uint16_t>(modelR, 0x2C, mflags);
        oSetModel(o.data(), 500);
        rSetModel(r.data(), 500);
        bothEnt("SetModelIndexNoCreate");
        cmp(c, modelO, modelR, "SetModelIndexNoCreate model",
            {0, 0x30, 0x40});
        c.expectEq<int>(oHasPreRender(o.data()) ? 1 : 0,
                        rHasPreRender(r.data()) ? 1 : 0,
                        "HasPreRenderEffects");
        c.expectEq<int>(oNoFlyers(o.data()) ? 1 : 0,
                        rNoFlyers(r.data()) ? 1 : 0,
                        "DoesNotCollideWithFlyers");
    }
    // Special model indices for HasPreRenderEffects.
    for (uint32_t idx : {0x156u, 0x157u, 0x158u, 0x159u}) {
        go.ptrs[idx] = modelO.data();
        gr.ptrs[idx] = modelR.data();
        put<uint16_t>(modelO, 0x2C, 0);
        put<uint16_t>(modelR, 0x2C, 0);
        oSetModel(o.data(), idx);
        rSetModel(r.data(), idx);
        c.expectEq<int>(oHasPreRender(o.data()) ? 1 : 0,
                        rHasPreRender(r.data()) ? 1 : 0,
                        "HasPreRenderEffects special index");
        go.ptrs[idx] = nullptr;
        gr.ptrs[idx] = nullptr;
    }
    oSetModel(o.data(), 500);
    rSetModel(r.data(), 500);
    if (upto < 2) return; // split checkpoint (bounds; r5
    // attach_3 crash split per sub-step 2..5)
    stageMarkModels("entity bounds");
    // Bounds from transform position.
    put<void*>(o, 0x18, nullptr);
    put<void*>(r, 0x18, nullptr);
    put<Vec3>(o, 0x08, Vec3{100, 200, 10});
    put<Vec3>(r, 0x08, Vec3{100, 200, 10});
    Rect4 rectO = oBoundRect(o.data());
    Rect4 rectR = rBoundRect(r.data());
    c.expectMem(&rectO, &rectR, sizeof rectO, "CEntity GetBoundRect");
    Vec3 centreO = oBoundCentre(o.data());
    Vec3 centreR = rBoundCentre(r.data());
    c.expectMem(&centreO, &centreR, sizeof centreO, "GetBoundCentre");
    Vec3 outO{}, outR{};
    oBoundCentreOut(o.data(), outO);
    rBoundCentreOut(r.data(), outR);
    c.expectMem(&outO, &outR, sizeof outO, "GetBoundCentre out");
    c.expectF32(oDistBase(o.data()), rDistBase(r.data()),
                "GetDistanceFromCentreOfMassToBaseOfModel");
    c.expectEq<int>(oGetCol(o.data()) == colO.data() ? 1 : 0,
                    rGetCol(r.data()) == colR.data() ? 1 : 0,
                    "GetColModel identity");
    if (upto < 3) return; // split checkpoint (touching)
    stageMarkModels("entity touching");
    // Touching: other entity same model, moved around.
    Bytes otherO = pat(kEntSize, 271), otherR = pat(kEntSize, 271);
    oEC2(otherO.data());
    rEC2(otherR.data());
    oSetModel(otherO.data(), 500);
    rSetModel(otherR.data(), 500);
    for (Vec3 p : {Vec3{100, 200, 10}, Vec3{109, 200, 10},
                   Vec3{111, 200, 10}, Vec3{100, 200, 30}}) {
        put<Vec3>(otherO, 0x08, p);
        put<Vec3>(otherR, 0x08, p);
        c.expectEq<int>(oTouching(o.data(), otherO.data()) ? 1 : 0,
                        rTouching(r.data(), otherR.data()) ? 1 : 0,
                        "GetIsTouching entity");
    }
    for (Vec3 p : {Vec3{100, 200, 11.5f}, Vec3{120, 200, 10}}) {
        c.expectEq<int>(oTouchingPt(o.data(), p, 1.0f) ? 1 : 0,
                        rTouchingPt(r.data(), p, 1.0f) ? 1 : 0,
                        "GetIsTouching point");
    }
    for (int sx = 58; sx <= 64; ++sx)
        for (int sy = 62; sy <= 66; ++sy)
            c.expectEq<int>(oSector(o.data(), sx, sy) ? 1 : 0,
                            rSector(r.data(), sx, sy) ? 1 : 0,
                            "LivesInThisNonOverlapSector");
    if (upto < 4) return; // split checkpoint (rw/visibility)
    if (!skipRw) {
    stageMarkModels("entity rw-null/visibility");
    // RW-null paths + visibility (TheCamera original sphere-map for
    // rev entity code; seed both globals identically).
    put<void*>(o, 0x20, nullptr);
    put<void*>(r, 0x20, nullptr);
    if (onlyRw == -1 || onlyRw == 41) {
    stageMarkModels("entity DetachRw orig");
    oDetachRw(o.data());
    stageMarkModels("entity DetachRw rev");
    rDetachRw(r.data());
    }
    if (onlyRw == 41) return;
    if (onlyRw == -1 || onlyRw == 42) {
    stageMarkModels("entity DeleteRw orig");
    oDeleteRw(o.data());
    stageMarkModels("entity DeleteRw rev");
    rDeleteRw(r.data());
    }
    if (onlyRw == 42) return;
    if (onlyRw == -1 || onlyRw == 43) {
    stageMarkModels("entity UpdateFrame orig");
    oUpdateFrame(o.data());
    stageMarkModels("entity UpdateFrame rev");
    rUpdateFrame(r.data());
    }
    if (onlyRw == 43) return;
    if (onlyRw == -1 || onlyRw == 44) {
    stageMarkModels("entity UpdateAnim orig");
    oUpdateAnim(o.data());
    stageMarkModels("entity UpdateAnim rev");
    rUpdateAnim(r.data());
    bothEnt("RW-null entity paths");
    }
    if (onlyRw == 44) return;
    // r6 attach_3_3 crash chain: GetIsOnScreen runs
    // IsSphereVisible over TheCamera; seed a valid camera
    // (own m_cameraMatrix at +0x970 with the test position,
    // identity inverse/mirror matrices, zero frustum
    // normals) on both globals, not just pos+radius.
    for (char* cam : {go.camera, gr.camera}) {
        putp<Vec3>(cam, 0x08, Vec3{100, 200, 10});
        putp<void*>(cam, 0x18, cam + 0x970);
        for (size_t m : {0x970, 0x9C0, 0xA10, 0xA60, 0xAB0, 0xB00}) {
            std::memset(cam + m, 0, 0x50);
            putp<float>(cam, m + 0x00, 1.0f);
            putp<float>(cam, m + 0x14, 1.0f);
            putp<float>(cam, m + 0x28, 1.0f);
            putp<Vec3>(cam, m + 0x30, Vec3{100, 200, 10});
        }
        std::memset(cam + 0xB50, 0, 0x90);
        putp<uint8_t>(cam, 0x968, 0);
        putp<float>(cam, 0x96C, 10000.0f);
    }
    if (onlyRw == -1 || onlyRw == 45) {
    stageMarkModels("entity IsVisible orig");
    int visO = oIsVisible(o.data()) ? 1 : 0;
    stageMarkModels("entity IsVisible rev");
    c.expectEq<int>(visO, rIsVisible(r.data()) ? 1 : 0,
                    "IsVisible RW null");
    }
    if (onlyRw == 45) return;
    if (onlyRw == -1 || onlyRw == 46) {
    stageMarkModels("entity OnScreen near orig");
    int nearO = oOnScreen(o.data()) ? 1 : 0;
    stageMarkModels("entity OnScreen near rev");
    c.expectEq<int>(nearO, rOnScreen(r.data()) ? 1 : 0,
                    "GetIsOnScreen near");
    putp<float>(go.camera, 0x96C, 0.0f);
    putp<float>(gr.camera, 0x96C, 0.0f);
    stageMarkModels("entity OnScreen far orig");
    int farO = oOnScreen(o.data()) ? 1 : 0;
    stageMarkModels("entity OnScreen far rev");
    c.expectEq<int>(farO, rOnScreen(r.data()) ? 1 : 0,
                    "GetIsOnScreen far");
    }
    if (onlyRw == 46) return;
    if (onlyRw == -1 || onlyRw == 47) {
    stageMarkModels("entity SetupBigBuilding orig");
    oSetupBig(o.data());
    stageMarkModels("entity SetupBigBuilding rev");
    rSetupBig(r.data());
    bothEnt("SetupBigBuilding");
    cmp(c, modelO, modelR, "SetupBigBuilding model", {0, 0x30, 0x40});
    }
    } // !skipRw
    if (upto < 5) return; // split checkpoint (references)
    stageMarkModels("entity references");
    // References with fake free list.
    char *emptyO, *emptyR;
    if (D(c, "_ZN11CReferences10pEmptyListE", emptyO, emptyR)) {
        Bytes nodesO = zero(4 * 0x10), nodesR = zero(4 * 0x10);
        auto seedFreeList = [&](Bytes& nodes, char* emptySlot) {
            for (int i = 0; i < 4; ++i)
                put<void*>(nodes, i * 0x10,
                           i < 3 ? nodes.data() + (i + 1) * 0x10
                                 : nullptr);
            *reinterpret_cast<void**>(emptySlot) = nodes.data();
        };
        seedFreeList(nodesO, emptyO);
        seedFreeList(nodesR, emptyR);
        void* varO = nullptr;
        void* varR = nullptr;
        // Building type1 + ipl 0: no reference taken.
        o[0x5A] = 1;
        r[0x5A] = 1;
        o[0x4A] = 0;
        r[0x4A] = 0;
        oRegister(o.data(), &varO);
        rRegister(r.data(), &varR);
        bothEnt("RegisterReference building no-op");
        // Object type4: takes a node.
        o[0x5A] = 4;
        r[0x5A] = 4;
        oRegister(o.data(), &varO);
        rRegister(r.data(), &varR);
        bothEnt("RegisterReference object");
        // Dedupe same ppReferenceAddress.
        oRegister(o.data(), &varO);
        rRegister(r.data(), &varR);
        bothEnt("RegisterReference dedupe");
        void* var2O = nullptr;
        void* var2R = nullptr;
        oRegister(o.data(), &var2O);
        rRegister(r.data(), &var2R);
        bothEnt("RegisterReference second");
        // Resolve: registered vars nulled, list cleared.
        varO = o.data();
        varR = r.data();
        var2O = o.data();
        var2R = r.data();
        oResolve(o.data());
        rResolve(r.data());
        c.expectEq<int>(varO == nullptr ? 1 : 0, varR == nullptr ? 1 : 0,
                        "ResolveReferences var");
        c.expectEq<int>(var2O == nullptr ? 1 : 0,
                        var2R == nullptr ? 1 : 0,
                        "ResolveReferences var2");
        bothEnt("ResolveReferences");
        // Prune + CleanUpOldReference with manual list.
        seedFreeList(nodesO, emptyO);
        seedFreeList(nodesR, emptyR);
        put<void*>(o, 0x38, nullptr);
        put<void*>(r, 0x38, nullptr);
        oRegister(o.data(), &varO);
        rRegister(r.data(), &varR);
        oRegister(o.data(), &var2O);
        rRegister(r.data(), &var2R);
        oCleanUp(o.data(), &varO);
        rCleanUp(r.data(), &varR);
        bothEnt("CleanUpOldReference");
        oPrune(o.data());
        rPrune(r.data());
        bothEnt("PruneReferences");
    }
    if (upto < 6) return; // split checkpoint
    // Lighting: non-light-object paths only.
    uint64_t flagsO = get<uint64_t>(o, 0x28);
    uint64_t flagsR = get<uint64_t>(r, 0x28);
    put<uint64_t>(o, 0x28, flagsO & ~(1ull << 28));
    put<uint64_t>(r, 0x28, flagsR & ~(1ull << 28));
    c.expectEq<int>(oSetupLighting(o.data()) ? 1 : 0,
                    rSetupLighting(r.data()) ? 1 : 0,
                    "SetupLighting not light object");
    oRemoveLighting(o.data(), false);
    rRemoveLighting(r.data(), false);
    bothEnt("RemoveLighting false");
    go.ptrs[500] = savedPtrO;
    gr.ptrs[500] = savedPtrR;

    // ---------------- CPhysical ----------------
    VoidThis oPC1, rPC1, oPC2, rPC2, oPD1, rPD1, oPD2, rPD2;
    ok = true;
    ok = F(c, "_ZN9CPhysicalC1Ev", oPC1, rPC1) && ok;
    ok = F(c, "_ZN9CPhysicalC2Ev", oPC2, rPC2) && ok;
    ok = F(c, "_ZN9CPhysicalD1Ev", oPD1, rPD1) && ok;
    ok = F(c, "_ZN9CPhysicalD2Ev", oPD2, rPD2) && ok;
    ok = F(c, "_ZNK9CPhysical12GetBoundRectEv", oPhysBoundRect, rPhysBoundRect) && ok;
    if (!ok) return;
    constexpr size_t kPhysSize = 0x800; // covers derived reads
    // TERAMATI (disasm ctor orig): m_vecAttachPosnOffset (0x158)
    // dan m_vecAttachTiltOffset (0x164) tidak diinisialisasi ctor
    // orig; rev menolkannya lewat default-ctor CVector. Pre-zero
    // kedua sisi sebelum ctor supaya compare penuh tetap jalan
    // (r9 diff @344 = byte pola pat yang dibiarkan orig).
    auto zeroAttachOffsets = [](Bytes& b) {
        std::memset(b.data() + 0x158, 0, 0x18);
    };
    Bytes po = pat(kPhysSize, 277), pr = pat(kPhysSize, 277);
    zeroAttachOffsets(po);
    zeroAttachOffsets(pr);
    oPC1(po.data());
    rPC1(pr.data());
    cmp(c, po, pr, "CPhysical C1", {0, 0x18, 0x30, 0x38, 0xE0, 0x190});
    po = pat(kPhysSize, 277);
    pr = pat(kPhysSize, 277);
    zeroAttachOffsets(po);
    zeroAttachOffsets(pr);
    oPC2(po.data());
    rPC2(pr.data());
    cmp(c, po, pr, "CPhysical C2", {0, 0x18, 0x30, 0x38, 0xE0, 0x190});
    auto bothPhys = [&](const char* what) {
        cmp(c, po, pr, what,
            {0, 0x18, 0x30, 0x38, 0xE0, 0x128, 0x150, 0x180, 0x190});
    };
    auto physMatrix = [&](Bytes& b, Bytes& out) {
        char* m = get<char*>(b, 0x18);
        if (m) out.assign(m, m + 0x50);
        else out.clear();
    };
    Bytes pmatO, pmatR;
    physMatrix(po, pmatO);
    physMatrix(pr, pmatR);
    cmp(c, pmatO, pmatR, "CPhysical ctor matrix");
    // Bound rect via model 500 again.
    go.ptrs[500] = modelO.data();
    gr.ptrs[500] = modelR.data();
    oSetModel(po.data(), 500);
    rSetModel(pr.data(), 500);
    put<Vec3>(po, 0x08, Vec3{100, 200, 10});
    put<Vec3>(pr, 0x08, Vec3{100, 200, 10});
    {
        char* mO = get<char*>(po, 0x18);
        char* mR = get<char*>(pr, 0x18);
        putp<Vec3>(mO, 0x30, Vec3{100, 200, 10});
        putp<Vec3>(mR, 0x30, Vec3{100, 200, 10});
    }
    rectO = oPhysBoundRect(po.data());
    rectR = rPhysBoundRect(pr.data());
    c.expectMem(&rectO, &rectR, sizeof rectO, "CPhysical GetBoundRect");

    using DamagedFn = void (*)(void*, float, void*, void*, float);
    DamagedFn oDamaged, rDamaged;
    VoidThis oApplyMove, rApplyMove, oApplyTurn, rApplyTurn, oApplySpeed,
        rApplySpeed, oUnsetSafe, rUnsetSafe, oGravity, rGravity,
        oFriction, rFriction, oAirRes, rAirRes, oPhysProc, rPhysProc,
        oPositionAttached, rPositionAttached, oDettach, rDettach;
    using FrictionPtFn = bool (*)(void*, float, void*);
    FrictionPtFn oFrictionPt, rFrictionPt;
    using AddRecordFn = void (*)(void*, void*);
    AddRecordFn oAddRecord, rAddRecord;
    using SpringFn = bool (*)(void*, float, Vec3&, Vec3&, float, float,
                              float&);
    SpringFn oSpring, rSpring;
    using SpringAltFn = void (*)(void*, float, Vec3&, Vec3&, float, float,
                                 Vec3&, float&);
    SpringAltFn oSpringAlt, rSpringAlt;
    using DampFn = void (*)(void*, float, float, Vec3&, Vec3&, Vec3&);
    DampFn oDamp, rDamp, oDampOld, rDampOld;
    using LightingColFn = float (*)(const void*, bool);
    LightingColFn oLightingCol, rLightingCol;
    using LightingTotalFn = float (*)(const void*);
    LightingTotalFn oLightingTotal, rLightingTotal;
    using AttachFn = void* (*)(void*, void*, Vec3, Vec3);
    AttachFn oAttach, rAttach;
    using AttachPtrFn = void* (*)(void*, void*, Vec3*, void*);
    AttachPtrFn oAttachPtr, rAttachPtr;
    ok = true;
    ok = F(c, "_ZN9CPhysical21SetDamagedPieceRecordEfP7CEntityR9CColPointf", oDamaged, rDamaged) && ok;
    ok = F(c, "_ZN9CPhysical14ApplyMoveSpeedEv", oApplyMove, rApplyMove) && ok;
    ok = F(c, "_ZN9CPhysical14ApplyTurnSpeedEv", oApplyTurn, rApplyTurn) && ok;
    ok = F(c, "_ZN9CPhysical10ApplySpeedEv", oApplySpeed, rApplySpeed) && ok;
    ok = F(c, "_ZN9CPhysical13ApplyFrictionEfR9CColPoint", oFrictionPt, rFrictionPt) && ok;
    ok = F(c, "_ZN9CPhysical21UnsetIsInSafePositionEv", oUnsetSafe, rUnsetSafe) && ok;
    ok = F(c, "_ZN9CPhysical12ApplyGravityEv", oGravity, rGravity) && ok;
    ok = F(c, "_ZN9CPhysical13ApplyFrictionEv", oFriction, rFriction) && ok;
    ok = F(c, "_ZN9CPhysical18ApplyAirResistanceEv", oAirRes, rAirRes) && ok;
    ok = F(c, "_ZN9CPhysical14ProcessControlEv", oPhysProc, rPhysProc) && ok;
    ok = F(c, "_ZN9CPhysical18AddCollisionRecordEP7CEntity", oAddRecord, rAddRecord) && ok;
    ok = F(c, "_ZN9CPhysical20ApplySpringCollisionEfR7CVectorS1_ffRf", oSpring, rSpring) && ok;
    ok = F(c, "_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf", oSpringAlt, rSpringAlt) && ok;
    ok = F(c, "_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_", oDamp, rDamp) && ok;
    ok = F(c, "_ZN9CPhysical23ApplySpringDampeningOldEffR7CVectorS1_S1_", oDampOld, rDampOld) && ok;
    ok = F(c, "_ZNK9CPhysical18GetLightingFromColEb", oLightingCol, rLightingCol) && ok;
    ok = F(c, "_ZNK9CPhysical16GetLightingTotalEv", oLightingTotal, rLightingTotal) && ok;
    ok = F(c, "_ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_", oAttach, rAttach) && ok;
    ok = F(c, "_ZN9CPhysical22PositionAttachedEntityEv", oPositionAttached, rPositionAttached) && ok;
    ok = F(c, "_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat", oAttachPtr, rAttachPtr) && ok;
    ok = F(c, "_ZN9CPhysical25DettachAutoAttachedEntityEv", oDettach, rDettach) && ok;
    if (!ok) return;

    if (upto < 7) return; // split checkpoint
    auto seedPhys = [&](uint8_t type) {
        po = pat(kPhysSize, 281);
        pr = pat(kPhysSize, 281);
        zeroAttachOffsets(po);
        zeroAttachOffsets(pr);
        oPC2(po.data());
        rPC2(pr.data());
        po[0x5A] = type;
        pr[0x5A] = type;
        oSetModel(po.data(), 500);
        rSetModel(pr.data(), 500);
        char* mO = get<char*>(po, 0x18);
        char* mR = get<char*>(pr, 0x18);
        putp<Vec3>(mO, 0x30, Vec3{100, 200, 10});
        putp<Vec3>(mR, 0x30, Vec3{100, 200, 10});
        put<Vec3>(po, 0x08, Vec3{100, 200, 10});
        put<Vec3>(pr, 0x08, Vec3{100, 200, 10});
    };
    auto cmpPhysMat = [&](const char* what) {
        physMatrix(po, pmatO);
        physMatrix(pr, pmatR);
        // r10 entity: pad1..pad4 CMatrix (0xC/0x1C/0x2C/0x3C,
        // 4 byte) tidak ditulis CMatrix::operator* -- orig
        // membawa garbage stack, rev 0 (NSDMI). Bukan perilaku
        // teramati; nolkan hanya lane pad di salinan compare
        // (cmp() memask 8 byte, akan ikut menelan float sah).
        for (Bytes* m : {&pmatO, &pmatR})
            for (size_t off : {0x0Cu, 0x1Cu, 0x2Cu, 0x3Cu})
                if (off + 4 <= m->size())
                    std::memset(m->data() + off, 0, 4);
        cmp(c, pmatO, pmatR, what);
    };
    // Damaged piece record (building entity: RegisterReference no-op).
    seedPhys(4);
    Bytes dmgEnt = zero(kEntSize);
    dmgEnt[0x5A] = 1;
    dmgEnt[0x4A] = 0;
    Bytes colPoint = zero(0x2C);
    put<Vec3>(colPoint, 0x00, Vec3{1, 2, 3});
    put<Vec3>(colPoint, 0x10, Vec3{0, 0, 1});
    colPoint[0x20] = 0; // surface
    colPoint[0x21] = 7; // piece
    oDamaged(po.data(), 5.0f, dmgEnt.data(), colPoint.data(), 2.0f);
    rDamaged(pr.data(), 5.0f, dmgEnt.data(), colPoint.data(), 2.0f);
    bothPhys("SetDamagedPieceRecord");
    c.expectEq<int>(get<void*>(po, 0x128) == dmgEnt.data() ? 1 : 0,
                    get<void*>(pr, 0x128) == dmgEnt.data() ? 1 : 0,
                    "SetDamagedPieceRecord entity identity");
    oDamaged(po.data(), 1.0f, dmgEnt.data(), colPoint.data(), 2.0f);
    rDamaged(pr.data(), 1.0f, dmgEnt.data(), colPoint.data(), 2.0f);
    bothPhys("SetDamagedPieceRecord smaller impulse");
    // Speeds / friction / gravity / air / process control.
    seedPhys(4);
    put<Vec3>(po, 0x68, Vec3{1, 2, 3});
    put<Vec3>(pr, 0x68, Vec3{1, 2, 3});
    put<Vec3>(po, 0x74, Vec3{0.01f, 0.02f, 0.03f});
    put<Vec3>(pr, 0x74, Vec3{0.01f, 0.02f, 0.03f});
    *t.stepO = *t.stepR = 2.0f;
    oApplyMove(po.data());
    rApplyMove(pr.data());
    bothPhys("ApplyMoveSpeed");
    cmpPhysMat("ApplyMoveSpeed matrix");
    oApplyTurn(po.data());
    rApplyTurn(pr.data());
    bothPhys("ApplyTurnSpeed");
    cmpPhysMat("ApplyTurnSpeed matrix");
    oApplySpeed(po.data());
    rApplySpeed(pr.data());
    bothPhys("ApplySpeed");
    cmpPhysMat("ApplySpeed matrix");
    // Frozen by script: speeds zeroed.
    put<uint32_t>(po, 0x64, get<uint32_t>(po, 0x64) | (1u << 13));
    put<uint32_t>(pr, 0x64, get<uint32_t>(pr, 0x64) | (1u << 13));
    oApplyMove(po.data());
    rApplyMove(pr.data());
    oApplyTurn(po.data());
    rApplyTurn(pr.data());
    bothPhys("ApplyMove/TurnSpeed frozen");
    put<uint32_t>(po, 0x64, get<uint32_t>(po, 0x64) & ~(1u << 13));
    put<uint32_t>(pr, 0x64, get<uint32_t>(pr, 0x64) & ~(1u << 13));
    // UnsetIsInSafePosition.
    put<uint64_t>(po, 0x28, get<uint64_t>(po, 0x28) | (1ull << 5));
    put<uint64_t>(pr, 0x28, get<uint64_t>(pr, 0x28) | (1ull << 5));
    put<Vec3>(po, 0x68, Vec3{1, 0, 0});
    put<Vec3>(pr, 0x68, Vec3{1, 0, 0});
    oUnsetSafe(po.data());
    rUnsetSafe(pr.data());
    bothPhys("UnsetIsInSafePosition");
    cmpPhysMat("UnsetIsInSafePosition matrix");
    if (upto < 8) return; // split checkpoint
    // Gravity variants.
    for (uint32_t pflags : {2u, 0u, 0x22u, 2u | (1u << 5)}) {
        seedPhys(4);
        put<uint32_t>(po, 0x64, pflags);
        put<uint32_t>(pr, 0x64, pflags);
        put<Vec3>(po, 0x68, Vec3{0, 0, 1});
        put<Vec3>(pr, 0x68, Vec3{0, 0, 1});
        oGravity(po.data());
        rGravity(pr.data());
        bothPhys("ApplyGravity");
    }
    // Friction accumulation.
    seedPhys(4);
    put<Vec3>(po, 0x68, Vec3{1, 2, 3});
    put<Vec3>(pr, 0x68, Vec3{1, 2, 3});
    put<Vec3>(po, 0x80, Vec3{0.1f, 0.2f, 0.3f});
    put<Vec3>(pr, 0x80, Vec3{0.1f, 0.2f, 0.3f});
    put<Vec3>(po, 0x8C, Vec3{0.01f, 0.02f, 0.03f});
    put<Vec3>(pr, 0x8C, Vec3{0.01f, 0.02f, 0.03f});
    oFriction(po.data());
    rFriction(pr.data());
    bothPhys("ApplyFriction()");
    // Friction point: general + ped-physics + infinite mass.
    for (uint32_t pflags : {2u, 2u | (1u << 4), 2u | (1u << 2)}) {
        seedPhys(4);
        put<uint32_t>(po, 0x64, pflags);
        put<uint32_t>(pr, 0x64, pflags);
        put<Vec3>(po, 0x68, Vec3{0.5f, 0.25f, 0});
        put<Vec3>(pr, 0x68, Vec3{0.5f, 0.25f, 0});
        put<float>(po, 0xB0, 100.0f);
        put<float>(pr, 0xB0, 100.0f);
        put<float>(po, 0xB4, 100.0f);
        put<float>(pr, 0xB4, 100.0f);
        Bytes cp = zero(0x2C);
        put<Vec3>(cp, 0x00, Vec3{100, 200, 9});
        put<Vec3>(cp, 0x10, Vec3{0, 0, 1});
        cp[0x20] = 0;
        bool ro = oFrictionPt(po.data(), 0.05f, cp.data());
        bool rr = rFrictionPt(pr.data(), 0.05f, cp.data());
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0, "ApplyFriction(pt) ret");
        bothPhys("ApplyFriction(pt)");
    }
    // Air resistance.
    for (float air : {0.05f, 0.5f}) {
        seedPhys(4);
        put<float>(po, 0xBC, air);
        put<float>(pr, 0xBC, air);
        put<Vec3>(po, 0x68, Vec3{2, 0, 0});
        put<Vec3>(pr, 0x68, Vec3{2, 0, 0});
        put<Vec3>(po, 0x74, Vec3{0.1f, 0, 0});
        put<Vec3>(pr, 0x74, Vec3{0.1f, 0, 0});
        *t.stepO = *t.stepR = 1.0f;
        oAirRes(po.data());
        rAirRes(pr.data());
        bothPhys("ApplyAirResistance");
    }
    // ProcessControl (object, status 0, no attach).
    seedPhys(4);
    put<Vec3>(po, 0x68, Vec3{1, 0, 1});
    put<Vec3>(pr, 0x68, Vec3{1, 0, 1});
    put<void*>(po, 0x128, nullptr);
    put<void*>(pr, 0x128, nullptr);
    put<void*>(po, 0x150, nullptr);
    put<void*>(pr, 0x150, nullptr);
    oPhysProc(po.data());
    rPhysProc(pr.data());
    bothPhys("CPhysical ProcessControl");
    cmpPhysMat("CPhysical ProcessControl matrix");
    // Collision records.
    seedPhys(4);
    put<uint32_t>(po, 0x64, get<uint32_t>(po, 0x64) | (1u << 28));
    put<uint32_t>(pr, 0x64, get<uint32_t>(pr, 0x64) | (1u << 28));
    Bytes recEnt1 = zero(kEntSize);
    recEnt1[0x5A] = 4;
    Bytes recEnt2 = zero(kEntSize);
    recEnt2[0x5A] = 1;
    oAddRecord(po.data(), recEnt1.data());
    rAddRecord(pr.data(), recEnt1.data());
    bothPhys("AddCollisionRecord 1");
    oAddRecord(po.data(), recEnt1.data());
    rAddRecord(pr.data(), recEnt1.data());
    bothPhys("AddCollisionRecord dedupe");
    oAddRecord(po.data(), recEnt2.data());
    rAddRecord(pr.data(), recEnt2.data());
    bothPhys("AddCollisionRecord 2");
    if (upto < 9) return; // split checkpoint
    // Records disabled: flag/time only.
    seedPhys(4);
    oAddRecord(po.data(), recEnt1.data());
    rAddRecord(pr.data(), recEnt1.data());
    bothPhys("AddCollisionRecord disabled");
    // Springs.
    seedPhys(4);
    put<float>(po, 0xB0, 100.0f);
    put<float>(pr, 0xB0, 100.0f);
    put<float>(po, 0xB4, 100.0f);
    put<float>(pr, 0xB4, 100.0f);
    put<Vec3>(po, 0x68, Vec3{1, 0, 0});
    put<Vec3>(pr, 0x68, Vec3{1, 0, 0});
    {
        Vec3 dir{0, 0, 1}, point{100, 200, 9};
        float biasO = 0, biasR = 0;
        bool ro = oSpring(po.data(), 0.5f, dir, point, 10.0f, 1.0f, biasO);
        bool rr = rSpring(pr.data(), 0.5f, dir, point, 10.0f, 1.0f, biasR);
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0, "ApplySpringCollision ret");
        c.expectF32(biasO, biasR, "ApplySpringCollision bias");
        bothPhys("ApplySpringCollision");
        ro = oSpring(po.data(), 2.0f, dir, point, 10.0f, 1.0f, biasO);
        rr = rSpring(pr.data(), 2.0f, dir, point, 10.0f, 1.0f, biasR);
        c.expectEq<int>(ro ? 1 : 0, rr ? 1 : 0,
                        "ApplySpringCollision ratio>=1");
    }
    {
        Vec3 dir{0, 0, 1}, point{100, 200, 9}, speed{1, 0, 0};
        float biasO = 0, biasR = 0;
        oSpringAlt(po.data(), 0.5f, dir, point, 10.0f, 1.0f, speed, biasO);
        rSpringAlt(pr.data(), 0.5f, dir, point, 10.0f, 1.0f, speed, biasR);
        c.expectF32(biasO, biasR, "ApplySpringCollisionAlt bias");
        bothPhys("ApplySpringCollisionAlt");
    }
    {
        Vec3 dir{0, 0, 1}, point{100, 200, 9}, speed{0, 0, -1};
        oDamp(po.data(), 0.5f, 1.0f, dir, point, speed);
        rDamp(pr.data(), 0.5f, 1.0f, dir, point, speed);
        bothPhys("ApplySpringDampening");
        oDampOld(po.data(), 0.5f, 1.0f, dir, point, speed);
        rDampOld(pr.data(), 0.5f, 1.0f, dir, point, speed);
        bothPhys("ApplySpringDampeningOld");
    }
    // Lighting (seed time-cycle colours identically).
    char *coloursO, *coloursR;
    if (D(c, "_ZN10CTimeCycle16m_CurrentColoursE", coloursO, coloursR)) {
        Bytes cols = pat(0x100, 283);
        std::memcpy(coloursO, cols.data(), 0x100);
        std::memcpy(coloursR, cols.data(), 0x100);
        seedPhys(4);
        po[0x4B] = 0;
        pr[0x4B] = 0;
        put<float>(po, 0x188, 0.8f);
        put<float>(pr, 0x188, 0.8f);
        put<float>(po, 0x18C, 0.2f);
        put<float>(pr, 0x18C, 0.2f);
        c.expectF32(oLightingCol(po.data(), false),
                    rLightingCol(pr.data(), false), "GetLightingFromCol out");
        c.expectF32(oLightingCol(po.data(), true),
                    rLightingCol(pr.data(), true), "GetLightingFromCol in");
        c.expectF32(oLightingTotal(po.data()), rLightingTotal(pr.data()),
                    "GetLightingTotal area0");
        po[0x4B] = 3;
        pr[0x4B] = 3;
        c.expectF32(oLightingTotal(po.data()), rLightingTotal(pr.data()),
                    "GetLightingTotal area3");
    }
    // Attach: this=ped type3, attach=building type1 ipl0.
    seedPhys(3);
    Bytes attachO = pat(kPhysSize, 293), attachR = pat(kPhysSize, 293);
    zeroAttachOffsets(attachO);
    zeroAttachOffsets(attachR);
    oPC2(attachO.data());
    rPC2(attachR.data());
    attachO[0x5A] = 1;
    attachR[0x5A] = 1;
    attachO[0x4A] = 0;
    attachR[0x4A] = 0;
    {
        char* mO = get<char*>(attachO, 0x18);
        char* mR = get<char*>(attachR, 0x18);
        putp<Vec3>(mO, 0x30, Vec3{100, 200, 10});
        putp<Vec3>(mR, 0x30, Vec3{100, 200, 10});
    }
    void* retO = oAttach(po.data(), attachO.data(), Vec3{1, 0, 0},
                         Vec3{0, 0, 0});
    void* retR = rAttach(pr.data(), attachR.data(), Vec3{1, 0, 0},
                         Vec3{0, 0, 0});
    c.expectEq<int>(retO == attachO.data() ? 1 : 0,
                    retR == attachR.data() ? 1 : 0, "AttachEntityToEntity ret");
    bothPhys("AttachEntityToEntity pos/tilt");
    cmpPhysMat("AttachEntityToEntity matrix");
    oPositionAttached(po.data());
    rPositionAttached(pr.data());
    bothPhys("PositionAttachedEntity");
    cmpPhysMat("PositionAttachedEntity matrix");
    if (upto < 10) return; // split checkpoint
    // Pointer/quat overload: null offset + null quat, then explicit.
    seedPhys(3);
    void* ret2O = oAttachPtr(po.data(), attachO.data(), nullptr, nullptr);
    void* ret2R = rAttachPtr(pr.data(), attachR.data(), nullptr, nullptr);
    c.expectEq<int>(ret2O == attachO.data() ? 1 : 0,
                    ret2R == attachR.data() ? 1 : 0,
                    "AttachEntityToEntity ptr ret");
    bothPhys("AttachEntityToEntity ptr null/null");
    cmpPhysMat("AttachEntityToEntity ptr matrix");
    Vec3 offset{0.5f, 0.5f, 0.5f};
    float quat[4] = {0.0f, 0.0f, 0.7071f, 0.7071f};
    seedPhys(3);
    oAttachPtr(po.data(), attachO.data(), &offset, quat);
    rAttachPtr(pr.data(), attachR.data(), &offset, quat);
    bothPhys("AttachEntityToEntity ptr explicit");
    cmpPhysMat("AttachEntityToEntity ptr explicit matrix");
    oPositionAttached(po.data());
    rPositionAttached(pr.data());
    bothPhys("PositionAttachedEntity quat");
    cmpPhysMat("PositionAttachedEntity quat matrix");
    // Dettach: speeds copied from attach physical.
    put<Vec3>(attachO, 0x68, Vec3{3, 4, 5});
    put<Vec3>(attachR, 0x68, Vec3{3, 4, 5});
    put<Vec3>(attachO, 0x74, Vec3{0.1f, 0.2f, 0.3f});
    put<Vec3>(attachR, 0x74, Vec3{0.1f, 0.2f, 0.3f});
    oDettach(po.data());
    rDettach(pr.data());
    bothPhys("DettachAutoAttachedEntity");
    // Destructors (shadow null, list head null from ctor).
    seedPhys(4);
    oPD1(po.data());
    rPD1(pr.data());
    bothPhys("CPhysical D1");
    seedPhys(4);
    oPD2(po.data());
    rPD2(pr.data());
    bothPhys("CPhysical D2");
    go.ptrs[500] = savedPtrO;
    gr.ptrs[500] = savedPtrR;
}
} // namespace

DT_TEST(entity, entity_physical_attach_1,
        "_ZN10CPlaceable15InitMatrixArrayEv",
        "_ZN7CEntityC1Ev",
        "_ZN7CEntityC2Ev",
        "_ZN7CEntityD1Ev",
        "_ZN7CEntityD2Ev") {
    case_entity_physical_attach_upto(c, 0);
}

DT_TEST(entity, entity_physical_attach_2,
        "_ZN7CEntity11SetIsStaticEb",
        "_ZN7CEntity14ProcessControlEv",
        "_ZN7CEntity16ProcessCollisionEv",
        "_ZN7CEntity12ProcessShiftEv",
        "_ZN7CEntity13TestCollisionEb",
        "_ZN7CEntity8TeleportE7CVectorh",
        "_ZN7CEntity30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_",
        "_ZN7CEntity31SpecialEntityCalcCollisionStepsERbS0_",
        "_ZN7CEntity30FlagToDestroyWhenNextProcessedEv",
        "_ZN7CEntity21SetModelIndexNoCreateEj",
        "_ZN7CEntity19HasPreRenderEffectsEv",
        "_ZN7CEntity24DoesNotCollideWithFlyersEv") {
    case_entity_physical_attach_upto(c, 1);
}

DT_TEST(entity, entity_physical_attach_3_1,
        "_ZNK7CEntity12GetBoundRectEv",
        "_ZNK7CEntity14GetBoundCentreEv",
        "_ZNK7CEntity14GetBoundCentreER7CVector",
        "_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv",
        "_ZN7CEntity11GetColModelEv") {
    case_entity_physical_attach_upto(c, 2);
}

DT_TEST(entity, entity_physical_attach_3_2,
        "_ZNK7CEntity13GetIsTouchingEPS_",
        "_ZNK7CEntity13GetIsTouchingERK7CVectorf",
        "_ZN7CEntity27LivesInThisNonOverlapSectorEii") {
    case_entity_physical_attach_upto(c, 3);
}

DT_TEST(entity, entity_physical_attach_3_3,
        "_ZN7CEntity18DetachFromRwObjectEv",
        "_ZN7CEntity14DeleteRwObjectEv",
        "_ZN7CEntity13UpdateRwFrameEv",
        "_ZN7CEntity10UpdateAnimEv",
        "_ZN7CEntity9IsVisibleEv",
        "_ZN7CEntity13GetIsOnScreenEv",
        "_ZN7CEntity16SetupBigBuildingEv") {
    case_entity_physical_attach_upto(c, 4);
}

DT_TEST(entity, entity_physical_attach_3_4,
        "_ZN7CEntity17RegisterReferenceEPPS_",
        "_ZN7CEntity15PruneReferencesEv",
        "_ZN7CEntity19CleanUpOldReferenceEPPS_",
        "_ZN7CEntity17ResolveReferencesEv") {
    case_entity_physical_attach_upto(c, 5);
}

DT_TEST(entity, entity_physical_attach_4,
        "_ZN7CEntity13SetupLightingEv",
        "_ZN7CEntity14RemoveLightingEb",
        "_ZN9CPhysicalC1Ev",
        "_ZN9CPhysicalC2Ev",
        "_ZNK9CPhysical12GetBoundRectEv") {
    case_entity_physical_attach_upto(c, 6);
}

DT_TEST(entity, entity_physical_attach_5,
        "_ZN9CPhysical21SetDamagedPieceRecordEfP7CEntityR9CColPointf",
        "_ZN9CPhysical14ApplyMoveSpeedEv",
        "_ZN9CPhysical14ApplyTurnSpeedEv",
        "_ZN9CPhysical10ApplySpeedEv",
        "_ZN9CPhysical21UnsetIsInSafePositionEv") {
    case_entity_physical_attach_upto(c, 7);
}

DT_TEST(entity, entity_physical_attach_6,
        "_ZN9CPhysical13ApplyFrictionEfR9CColPoint",
        "_ZN9CPhysical12ApplyGravityEv",
        "_ZN9CPhysical13ApplyFrictionEv",
        "_ZN9CPhysical18ApplyAirResistanceEv",
        "_ZN9CPhysical14ProcessControlEv",
        "_ZN9CPhysical18AddCollisionRecordEP7CEntity") {
    case_entity_physical_attach_upto(c, 8);
}

DT_TEST(entity, entity_physical_attach_7,
        "_ZN9CPhysical20ApplySpringCollisionEfR7CVectorS1_ffRf",
        "_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf",
        "_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_",
        "_ZN9CPhysical23ApplySpringDampeningOldEffR7CVectorS1_S1_",
        "_ZNK9CPhysical18GetLightingFromColEb",
        "_ZNK9CPhysical16GetLightingTotalEv",
        "_ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_",
        "_ZN9CPhysical22PositionAttachedEntityEv") {
    case_entity_physical_attach_upto(c, 9);
}

DT_TEST(entity, entity_physical_attach_8,
        "_ZN9CPhysicalD1Ev",
        "_ZN9CPhysicalD2Ev",
        "_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat",
        "_ZN9CPhysical25DettachAutoAttachedEntityEv") {
    case_entity_physical_attach_upto(c, 10);
}

DT_TEST(entity, entity_rw_detach,
        "_ZN7CEntity18DetachFromRwObjectEv") {
    case_entity_physical_attach_upto(c, 41);
}
DT_TEST(entity, entity_rw_delete,
        "_ZN7CEntity14DeleteRwObjectEv") {
    case_entity_physical_attach_upto(c, 42);
}
DT_TEST(entity, entity_rw_update_frame,
        "_ZN7CEntity13UpdateRwFrameEv") {
    case_entity_physical_attach_upto(c, 43);
}
DT_TEST(entity, entity_rw_update_anim,
        "_ZN7CEntity10UpdateAnimEv") {
    case_entity_physical_attach_upto(c, 44);
}
DT_TEST(entity, entity_rw_is_visible,
        "_ZN7CEntity9IsVisibleEv") {
    case_entity_physical_attach_upto(c, 45);
}
DT_TEST(entity, entity_rw_on_screen,
        "_ZN7CEntity13GetIsOnScreenEv") {
    case_entity_physical_attach_upto(c, 46);
}
DT_TEST(entity, entity_rw_setup_big,
        "_ZN7CEntity16SetupBigBuildingEv") {
    case_entity_physical_attach_upto(c, 47);
}
DT_TEST(entity, entity_physical_attach_norw,
        "_ZN7CEntity17RegisterReferenceEPPS_",
        "_ZN7CEntity15PruneReferencesEv",
        "_ZN7CEntity19CleanUpOldReferenceEPPS_",
        "_ZN7CEntity17ResolveReferencesEv",
        "_ZN7CEntity13SetupLightingEv",
        "_ZN7CEntity14RemoveLightingEb",
        "_ZN9CPhysicalC1Ev",
        "_ZN9CPhysicalC2Ev",
        "_ZNK9CPhysical12GetBoundRectEv",
        "_ZN9CPhysical21SetDamagedPieceRecordEfP7CEntityR9CColPointf",
        "_ZN9CPhysical14ApplyMoveSpeedEv",
        "_ZN9CPhysical14ApplyTurnSpeedEv",
        "_ZN9CPhysical10ApplySpeedEv",
        "_ZN9CPhysical21UnsetIsInSafePositionEv",
        "_ZN9CPhysical13ApplyFrictionEfR9CColPoint",
        "_ZN9CPhysical12ApplyGravityEv",
        "_ZN9CPhysical13ApplyFrictionEv",
        "_ZN9CPhysical18ApplyAirResistanceEv",
        "_ZN9CPhysical14ProcessControlEv",
        "_ZN9CPhysical18AddCollisionRecordEP7CEntity",
        "_ZN9CPhysical20ApplySpringCollisionEfR7CVectorS1_ffRf",
        "_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf",
        "_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_",
        "_ZN9CPhysical23ApplySpringDampeningOldEffR7CVectorS1_S1_",
        "_ZNK9CPhysical18GetLightingFromColEb",
        "_ZNK9CPhysical16GetLightingTotalEv",
        "_ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_",
        "_ZN9CPhysical22PositionAttachedEntityEv",
        "_ZN9CPhysicalD1Ev",
        "_ZN9CPhysicalD2Ev",
        "_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat",
        "_ZN9CPhysical25DettachAutoAttachedEntityEv") {
    case_entity_physical_attach_upto(c, 50);
}

// ==================================================================
// MOBILE UI: MenuScreen / MobileMenu state helpers
// ==================================================================
DT_TEST(mobileui, menu_screen_state,
        "_ZN10MenuScreen6UpdateEf",
        "_ZN10MenuScreenD1Ev",
        "_ZN10MenuScreenD2Ev",
        "_ZN10MenuScreen11GainedFocusEv",
        "_ZN10MenuScreen17SetPreviousScreenEPS_",
        "_ZN10MenuScreen12IsFlowScreenEv",
        "_ZN10MenuScreen13IsPauseScreenEv",
        "_ZN10MenuScreen22IsSaveLoadDeleteScreenEv",
        "_ZN10MenuScreen6IsFlowEv",
        "_ZN10MobileMenuC1Ev",
        "_ZN10MobileMenuC2Ev",
        "_ZN10MobileMenuD2Ev",
        "_ZN10MobileMenu12CalcBGUVSizeEv",
        "_ZN10MobileMenu13ClampBGCoordsER9CVector2D",
        "_ZN10MobileMenu12InitGameVarsEv") {
    TimerGlobals t;
    if (!resolveTimer(c, t)) return;
    seedRs(t, 1920, 1080);
    using UpdateFn = void (*)(void*, float);
    UpdateFn oUpdate, rUpdate;
    VoidThis oD1, rD1, oD2, rD2, oGained, rGained, oSetPrev, rSetPrev;
    BoolThis oIsFlowScreen, rIsFlowScreen, oIsPause, rIsPause,
        oIsSaveLoad, rIsSaveLoad, oIsFlow, rIsFlow;
    VoidThis oMC1, rMC1, oMC2, rMC2, oMD2, rMD2, oInitVars, rInitVars;
    using CalcBgFn = Vec2 (*)(void*);
    CalcBgFn oCalcBg, rCalcBg;
    using ClampFn = void (*)(void*, Vec2&);
    ClampFn oClamp, rClamp;
    bool ok = true;
    ok = F(c, "_ZN10MenuScreen6UpdateEf", oUpdate, rUpdate) && ok;
    ok = F(c, "_ZN10MenuScreenD1Ev", oD1, rD1) && ok;
    ok = F(c, "_ZN10MenuScreenD2Ev", oD2, rD2) && ok;
    ok = F(c, "_ZN10MenuScreen11GainedFocusEv", oGained, rGained) && ok;
    ok = F(c, "_ZN10MenuScreen17SetPreviousScreenEPS_", oSetPrev, rSetPrev) && ok;
    ok = F(c, "_ZN10MenuScreen12IsFlowScreenEv", oIsFlowScreen, rIsFlowScreen) && ok;
    ok = F(c, "_ZN10MenuScreen13IsPauseScreenEv", oIsPause, rIsPause) && ok;
    ok = F(c, "_ZN10MenuScreen22IsSaveLoadDeleteScreenEv", oIsSaveLoad, rIsSaveLoad) && ok;
    ok = F(c, "_ZN10MenuScreen6IsFlowEv", oIsFlow, rIsFlow) && ok;
    ok = F(c, "_ZN10MobileMenuC1Ev", oMC1, rMC1) && ok;
    ok = F(c, "_ZN10MobileMenuC2Ev", oMC2, rMC2) && ok;
    ok = F(c, "_ZN10MobileMenuD2Ev", oMD2, rMD2) && ok;
    ok = F(c, "_ZN10MobileMenu12CalcBGUVSizeEv", oCalcBg, rCalcBg) && ok;
    ok = F(c, "_ZN10MobileMenu13ClampBGCoordsER9CVector2D", oClamp, rClamp) && ok;
    ok = F(c, "_ZN10MobileMenu12InitGameVarsEv", oInitVars, rInitVars) && ok;
    if (!ok) return;

    // MenuScreen size 0x18: vtable 0, arrowTex 0x08, opacity 0x10.
    Bytes o = pat(0x18, 307), r = pat(0x18, 307);
    put<void*>(o, 0x08, nullptr);
    put<void*>(r, 0x08, nullptr);
    for (float opacity : {0.0f, 0.5f, 0.99f, 1.0f, 2.0f}) {
        put<float>(o, 0x10, opacity);
        put<float>(r, 0x10, opacity);
        oUpdate(o.data(), 0.1f);
        rUpdate(r.data(), 0.1f);
        cmp(c, o, r, "MenuScreen Update", {0});
    }
    oGained(o.data());
    rGained(r.data());
    oSetPrev(o.data());
    rSetPrev(r.data());
    cmp(c, o, r, "MenuScreen GainedFocus/SetPreviousScreen", {0});
    c.expectEq<int>(oIsFlowScreen(o.data()) ? 1 : 0,
                    rIsFlowScreen(r.data()) ? 1 : 0, "IsFlowScreen");
    c.expectEq<int>(oIsPause(o.data()) ? 1 : 0,
                    rIsPause(r.data()) ? 1 : 0, "IsPauseScreen");
    c.expectEq<int>(oIsSaveLoad(o.data()) ? 1 : 0,
                    rIsSaveLoad(r.data()) ? 1 : 0,
                    "IsSaveLoadDeleteScreen");
    c.expectEq<int>(oIsFlow(o.data()) ? 1 : 0,
                    rIsFlow(r.data()) ? 1 : 0, "IsFlow");
    oD1(o.data());
    rD1(r.data());
    cmp(c, o, r, "MenuScreen D1", {0});
    o = pat(0x18, 307);
    r = pat(0x18, 307);
    put<void*>(o, 0x08, nullptr);
    put<void*>(r, 0x08, nullptr);
    oD2(o.data());
    rD2(r.data());
    cmp(c, o, r, "MenuScreen D2", {0});

    // MobileMenu size 0xD0, no vtable.
    Bytes mo = pat(0xD0, 311), mr = pat(0xD0, 311);
    oMC1(mo.data());
    rMC1(mr.data());
    cmp(c, mo, mr, "MobileMenu C1", {0x28, 0x30});
    mo = pat(0xD0, 311);
    mr = pat(0xD0, 311);
    oMC2(mo.data());
    rMC2(mr.data());
    cmp(c, mo, mr, "MobileMenu C2", {0x28, 0x30});
    Vec2 bgO = oCalcBg(mo.data());
    Vec2 bgR = rCalcBg(mr.data());
    c.expectMem(&bgO, &bgR, sizeof bgO, "CalcBGUVSize 1920x1080");
    seedRs(t, 800, 600);
    bgO = oCalcBg(mo.data());
    bgR = rCalcBg(mr.data());
    c.expectMem(&bgO, &bgR, sizeof bgO, "CalcBGUVSize 800x600");
    seedRs(t, 1920, 1080);
    put<Vec2>(mo, 0x00, Vec2{0.7f, 0.4f});
    put<Vec2>(mr, 0x00, Vec2{0.7f, 0.4f});
    for (Vec2 coords : {Vec2{0, 0}, Vec2{0.5f, 0.5f}, Vec2{1, 1},
                        Vec2{-1, 2}}) {
        Vec2 co = coords, cr = coords;
        oClamp(mo.data(), co);
        rClamp(mr.data(), cr);
        c.expectMem(&co, &cr, sizeof co, "ClampBGCoords");
    }
    put<int32_t>(mo, 0x68, 12345);
    put<int32_t>(mr, 0x68, 12345);
    mo[0x6C] = 1;
    mr[0x6C] = 1;
    oInitVars(mo.data());
    rInitVars(mr.data());
    cmp(c, mo, mr, "InitGameVars", {0x28, 0x30});
    // Dtor with heap stack array per side, then null stack.
    put<int32_t>(mo, 0x20, 4);
    put<int32_t>(mr, 0x20, 4);
    put<int32_t>(mo, 0x24, 0);
    put<int32_t>(mr, 0x24, 0);
    put<void*>(mo, 0x28, new void*[4]);
    put<void*>(mr, 0x28, new void*[4]);
    oMD2(mo.data());
    rMD2(mr.data());
    cmp(c, mo, mr, "MobileMenu D2 heap stack", {0x30});
    oMD2(mo.data());
    rMD2(mr.data());
    cmp(c, mo, mr, "MobileMenu D2 empty stack", {0x30});
}
