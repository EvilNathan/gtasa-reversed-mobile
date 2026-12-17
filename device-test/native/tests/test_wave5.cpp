// Differential A/B wave 5: FX subsystem (largest coherent uncovered
// group after Tasks/RenderWare/Library: 383 ledger symbols with no
// DT_TEST coverage at HEAD d7ce0a7; this file calls 331 of them).
//
// Strategy (layouts from source/game/Fx/*.h VALIDATE pins; mangled
// names verbatim from ledger/functions-arm64.csv, subsystem=FX):
//  - ctor C1/C2 + dtor D1/D2 on sentinel buffers, D0 on heap
//    buffers; object bytes compared excluding the vtable lane and
//    with pool-arena pointers normalised to arena offsets.
//  - Methods on zeroed/empty-list objects, FxSystem_c with a
//    hand-built FxSystemBP_c (0 prim BPs), FxManager_c/Fx_c on the
//    seeded globals (empty BP/system/entity lists, pool arena,
//    wind pointers, temp-matrix pool), FxInfo*_c::GetValue on
//    hand-built interp curves (same image as test_hud_fx).
//    Many Add*/Trigger*/Create* bodies therefore exercise their
//    empty-state / far-camera / not-found gate paths, not live
//    particle emission -- documented, not hidden. rand() is
//    reseeded identically before each side.
//  - Cases are split to <=8 symbols so one crash blocks <=8
//    symbols (wave-4 lesson).  R5 triage: the 14 crashing
//    meth cases are split per-symbol (fx_w5_meth_N_K), the
//    abstract-class D0 traps (FxInfo/FxInterpInfo/FxPrim/
//    FxPrimBP, brk #1 in both sides) are not called/listed.
//
// NOT covered here (52 symbols, stay `reversed`): the file-Load
// family (FxInfo*/FxInterp*/FxSystemBP/FxEmitterBP/FxPrimBP/
// FxInfoManager Load, LoadFxProject/LoadFxSystemBP/LoadTextures,
// Fx_c::Init which loads models\effects.fxp, ReadLine/CloseFile
// on a null handle), GL render paths (RenderBegin/RenderAddTri/
// RenderEnd, FxEmitterBP Render/RenderHeatHaze), and
// FxManager_c::FreeUpParticle (rand() % numSystems, division by
// zero on an empty system list by design).
#include "../framework.h"

#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {

struct Buf { alignas(16) unsigned char b[0x400]; };
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v; std::memcpy(&v, p + off, sizeof(T)); return v;
}

// Pool arenas (orig/rev separate, identical contents).
// 256KiB: FillEmitterPool (UnloadFxProject) mengalokasikan
// 1000 FxEmitterPrt_c 0x48+cookie = 72008B > arena lama
// 64KiB, menimpa global tetangga (r7 fx_w5_meth_8_7 fail).
alignas(16) unsigned char g_arenaO[0x40000];
alignas(16) unsigned char g_arenaR[0x40000];
// Adapter scratch shared by both sides (reset between calls).
alignas(16) unsigned char g_scratch[0x1000];
alignas(16) unsigned char g_scratch2[0x1000];
float g_windDir[3] = {0.25f, -0.5f, 0.75f};
float g_windStrength = 1.5f;
alignas(16) unsigned char g_tempMat[8][0x40];

struct FxGlobals {
    unsigned char* manO = nullptr; // g_fxMan orig (base+0xA06380)
    unsigned char* manR = nullptr; // rev_g_fxMan
    unsigned char* fxO = nullptr;  // g_fx orig (base+0xA062A8)
    unsigned char* fxR = nullptr;
    unsigned char savedManO[0x118], savedManR[0x118];
    void* (*matCreateO)() = nullptr; // RwMatrixCreate per side
    void* (*matCreateR)() = nullptr;
    unsigned char savedFxO[0xA8], savedFxR[0xA8];
    // Fake txd pools (orig/rev): FxManager_c::Exit calls
    // CTxdStore::RemoveTxdSlot(m_txdIndex=0), which derefs
    // ms_pTxdPool unchecked (r6 Exit crash kandidat).
    alignas(16) unsigned char txdPoolO[0x20], txdPoolR[0x20];
    alignas(16) unsigned char txdObjsO[0x40], txdObjsR[0x40];
    unsigned char txdMapO[1], txdMapR[1];
    bool ok = false;
    bool init(dt::Ctx& c) {
        if (ok) return true;
        void* anchor = c.origFn("_ZN11FxManager_cC1Ev"); // ledger 0x43DBA4
        if (!anchor) { c.check(false, "FxManager anchor"); return false; }
        uintptr_t base = reinterpret_cast<uintptr_t>(anchor) - 0x43DBA4;
        manO = reinterpret_cast<unsigned char*>(base + 0xA06380);
        fxO = reinterpret_cast<unsigned char*>(base + 0xA062A8);
        manR = static_cast<unsigned char*>(c.revFn("g_fxMan"));
        fxR = static_cast<unsigned char*>(c.revFn("g_fx"));
        if (!manR || !fxR) { c.check(false, "rev g_fxMan/g_fx"); return false; }
        std::memcpy(savedManO, manO, 0x118);
        std::memcpy(savedManR, manR, 0x118);
        std::memcpy(savedFxO, fxO, 0xA8);
        std::memcpy(savedFxR, fxR, 0xA8);
        setupEngine(c);
        setupTxd(c);
        matCreateO = reinterpret_cast<void* (*)()>(
            c.origFn("RwMatrixCreate"));
        matCreateR = reinterpret_cast<void* (*)()>(
            c.revFn("RwMatrixCreate"));
        ok = true;
        return true;
    }
    // Fake RwEngineInstance + vector tables. RwV3dNormalize/
    // Length/TransformPoints (original functions both sides
    // reach) deref RwEngineInstance + globalsOffset for the
    // sqrt/inv-sqrt tables; without an engine every nonzero
    // normalize crashed (r6: RotateVecIntoVec, FxInfo
    // attract/jitter/noise, emitter/system/manager update...).
    // _rwVectorOpen fills offset+tables through memoryFuncs
    // (+0x248); call both sides so each module-info copy is
    // set. curCamera (+0x00) stays null: RwRenderStateSet
    // then takes its error return instead of jumping through
    // an uninitialised stdFunc.
    void setupEngine(dt::Ctx& c, int onlySide = -1) {
        // Per-sisi (dulu satu blok bersama: module globals
        // kedua sisi saling menimpa) + modul memory/error/
        // vector/matrix dibuka seperti pola test_rw2.
        // Tanpa matrix freelist, RwMatrixCreate/Destroy di
        // FxManager::Init/Exit, Fx::Exit, CreateFxSystem,
        // emitter/system Update crash (r7: 17 crash FX).
        alignas(16) static unsigned char engineO[0x1000];
        alignas(16) static unsigned char engineR[0x1000];
        unsigned char* engines[2] = {engineO, engineR};
        using OpenFn = int32_t (*)(void*, int32_t, int32_t);
        using VoidOpenFn = int32_t (*)();
        using MemOpenFn = int32_t (*)(const void*);
        for (int side = onlySide >= 0 ? onlySide : 0;
             side < (onlySide >= 0 ? onlySide + 1 : 2); ++side) {
            unsigned char* engine = engines[side];
            std::memset(engine, 0, 0x1000);
            put<void*>(engine, 0x248,
                       reinterpret_cast<void*>(&std::malloc));
            put<void*>(engine, 0x250,
                       reinterpret_cast<void*>(&std::free));
            put<void*>(engine, 0x258,
                       reinterpret_cast<void*>(&std::realloc));
            put<void*>(engine, 0x260,
                       reinterpret_cast<void*>(&std::calloc));
            auto fn = [&](const char* sym) {
                return side ? c.revFn(sym) : c.origFn(sym);
            };
            put<void*>(engine, 0x268,
                       fn("_Z20_rwFreeListAllocRealP10RwFreeList"));
            put<void*>(engine, 0x270,
                       fn("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
            // dirtyFrameList head self-linked.
            put<void*>(engine, 0x168, engine + 0x168);
            put<void*>(engine, 0x170, engine + 0x168);
            put<int32_t>(engine, 0x284, 0x100000);
            void** eng = static_cast<void**>(fn("RwEngineInstance"));
            if (eng) *eng = engine;
            if (void* f = fn("_Z13_rwMemoryOpenPK17RwMemoryFunctions"))
                reinterpret_cast<MemOpenFn>(f)(nullptr);
            struct Mod { const char* sym; int32_t off, size; };
            for (const Mod& m : {Mod{"_Z12_rwErrorOpenPvii", 0x400, 8},
                                 Mod{"_Z13_rwVectorOpenPvii", 0x410, 0x30},
                                 Mod{"_Z13_rwMatrixOpenPvii", 0x440, 0x28}}) {
                if (void* f = fn(m.sym))
                    reinterpret_cast<OpenFn>(f)(engine, m.off, m.size);
            }
            for (const char* sym : {"_Z13_rwStringOpenv",
                                    "_Z17_rwFileSystemOpenv",
                                    "_Z21_rwPluginRegistryOpenv"}) {
                if (void* f = fn(sym))
                    reinterpret_cast<VoidOpenFn>(f)();
            }
            // String funcs libc sesudah _rwStringOpen.
            put<void*>(engine, 0x1D0 + 0x10,
                       reinterpret_cast<void*>(&std::strcpy));
            put<void*>(engine, 0x1D0 + 0x38,
                       reinterpret_cast<void*>(
                           static_cast<char* (*)(char*, int)>(
                               &std::strchr)));
            put<void*>(engine, 0x1D0 + 0x50,
                       reinterpret_cast<void*>(&std::strlen));
        }
    }
    void setupTxd(dt::Ctx& c) {
        // CTxdPool layout (TxdStore.h): objects +0x00, byteMap
        // +0x08, size +0x10, firstFree +0x14. Slot 0 occupied
        // (byteMap >= 0), TxdDef.pTxd null so RemoveTxdSlot
        // only PoolDeletes it.
        unsigned char* pools[2] = {txdPoolO, txdPoolR};
        unsigned char* objs[2] = {txdObjsO, txdObjsR};
        unsigned char* maps[2] = {txdMapO, txdMapR};
        for (int side = 0; side < 2; ++side) {
            std::memset(pools[side], 0, 0x20);
            std::memset(objs[side], 0, 0x40);
            maps[side][0] = 0;
            put<void*>(pools[side], 0x00, objs[side]);
            put<void*>(pools[side], 0x08, maps[side]);
            put<uint32_t>(pools[side], 0x10, 1);
            put<uint32_t>(pools[side], 0x14, 0);
            // 11ms_pTxdPool (name length 11, not 12): the
            // 12-prefixed lookup never resolved, the fake
            // pool was never installed, and Exit crashed in
            // RemoveTxdSlot on both sides (r11 diag).
            void** slot = static_cast<void**>(side
                ? c.revFn("_ZN9CTxdStore11ms_pTxdPoolE")
                : c.origFn("_ZN9CTxdStore11ms_pTxdPoolE"));
            if (slot) *slot = pools[side];
        }
    }
    // Zero manager + fx, seed pool arena / wind / temp matrices.
    void seed() {
        for (int side = 0; side < 2; ++side) {
            unsigned char* man = side ? manR : manO;
            unsigned char* fx = side ? fxR : fxO;
            unsigned char* arena = side ? g_arenaR : g_arenaO;
            std::memset(man, 0, 0x118);
            std::memset(fx, 0, 0xA8);
            std::memset(arena, 0, 0x40000);
            put<void*>(man, 0x58, g_windDir);
            put<void*>(man, 0x60, &g_windStrength);
            // Temp matrices must come from RwMatrixCreate:
            // Exit RwMatrixDestroys all 8 through the matrix
            // freelist, and freeing calloc/static blocks there
            // crashed FxManager_c::Exit + Fx_c::Exit (r8
            // fx_w5_meth_8_0/0_2). Leaked per seed otherwise
            // (bounded, child process).
            for (int i = 0; i < 8; ++i) {
                void* (*create)() = side ? matCreateR : matCreateO;
                unsigned char* m = static_cast<unsigned char*>(
                    create ? create() : std::calloc(1, 0x40));
                if (!m) m = static_cast<unsigned char*>(
                    std::calloc(1, 0x40));
                // Jangan memset: flags/header RwMatrixCreate
                // di lane pad (+0x0C/+0x1C/+0x2C/+0x3C) harus
                // utuh agar RwMatrixDestroy di Exit valid
                // (kandidat crash r9 FxManager/Fx Exit).
                put<float>(m, 0x00, 1.0f);
                put<float>(m, 0x04, 0.0f);
                put<float>(m, 0x08, 0.0f);
                put<float>(m, 0x10, 0.0f);
                put<float>(m, 0x14, 1.0f);
                put<float>(m, 0x18, 0.0f);
                put<float>(m, 0x20, 0.0f);
                put<float>(m, 0x24, 0.0f);
                put<float>(m, 0x28, 1.0f);
                put<float>(m, 0x30, 0.0f);
                put<float>(m, 0x34, 0.0f);
                put<float>(m, 0x38, 0.0f);
                put<void*>(man, 0xC0 + i * 8, m);
            }
            // Re-arm txd slot 0 (Exit PoolDeletes it).
            unsigned char* map = side ? txdMapR : txdMapO;
            unsigned char* objs = side ? txdObjsR : txdObjsO;
            map[0] = 0;
            std::memset(objs, 0, 0x40);
            put<void*>(man, 0x100, arena);      // pool m_pMem
            put<uint32_t>(man, 0x108, 0x40000); // pool m_size
            put<uint32_t>(man, 0x10C, 0);       // pool m_currByte
        }
    }
    void restore() {
        if (!ok) return;
        std::memcpy(manO, savedManO, 0x118);
        std::memcpy(manR, savedManR, 0x118);
        std::memcpy(fxO, savedFxO, 0xA8);
        std::memcpy(fxR, savedFxR, 0xA8);
    }
};
FxGlobals g_glob;

// Compare object bytes: mask vtable lane, normalise arena pointers
// to offsets, float-lane tolerance via expectMem.
// extraMask: lane masked unconditionally (embedded vtable).
// heapLanes: lanes masked only when BOTH sides are non-null
// (heap/list pointers that legitimately differ per side; a
// null-vs-non-null difference still fails).
void expectObj(dt::Ctx& c, const unsigned char* o,
               const unsigned char* r, size_t n, const char* what,
               int extraMask = -1,
               const int* heapLanes = nullptr, int nHeapLanes = 0) {
    Buf ob, rb;
    std::memcpy(ob.b, o, n);
    std::memcpy(rb.b, r, n);
    std::memset(ob.b, 0, 8);
    std::memset(rb.b, 0, 8);
    if (extraMask >= 0 && (size_t)extraMask + 8 <= n) {
        std::memset(ob.b + extraMask, 0, 8);
        std::memset(rb.b + extraMask, 0, 8);
    }
    for (int i = 0; i < nHeapLanes; ++i) {
        size_t off = (size_t)heapLanes[i];
        if (off + 8 > n) continue;
        if (get<uintptr_t>(ob.b, off) && get<uintptr_t>(rb.b, off)) {
            std::memset(ob.b + off, 0, 8);
            std::memset(rb.b + off, 0, 8);
        }
    }
    for (size_t off = 8; off + 8 <= n; off += 8) {
        uintptr_t ov = get<uintptr_t>(ob.b, off);
        uintptr_t rv = get<uintptr_t>(rb.b, off);
        uintptr_t oa = reinterpret_cast<uintptr_t>(g_arenaO);
        uintptr_t ra = reinterpret_cast<uintptr_t>(g_arenaR);
        if (ov >= oa && ov < oa + 0x40000)
            put<uintptr_t>(ob.b, off, ov - oa + 0x100000);
        if (rv >= ra && rv < ra + 0x40000)
            put<uintptr_t>(rb.b, off, rv - ra + 0x100000);
    }
    c.expectMem(ob.b, rb.b, n, what);
}
int64_t normRet(const void* p, const unsigned char* obj,
                const unsigned char* arena) {
    if (!p) return 0;
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    uintptr_t a = reinterpret_cast<uintptr_t>(arena);
    if (v >= a && v < a + 0x40000) return int64_t(v - a) + 0x100000;
    uintptr_t o = reinterpret_cast<uintptr_t>(obj);
    if (v >= o && v < o + 0x400) return int64_t(v - o) + 0x200000;
    uintptr_t s = reinterpret_cast<uintptr_t>(g_scratch);
    if (v >= s && v < s + sizeof g_scratch) return int64_t(v - s) + 0x300000;
    return -1; // foreign pointer: only non-nullness is compared
}

// ---- ctor/dtor driver ----
struct CtorSym { const char* sym; int size; int kind; }; // 0 ctor,1 d1/d2,2 d0
void runCtor(dt::Ctx& c, const CtorSym& s) {
    if (s.kind == 3) return; // abstract-class D0: brk #1 trap
                             // in both orig and rev (r5 sig5);
                             // unreachable via vtable, stays
                             // reversed, not listed in DT_TEST.
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair(s.sym, o, r)) return;
    for (int iter = 0; iter < 24; ++iter) {
        g_glob.seed();
        if (s.kind == 2) { // D0 frees the buffer: heap, no post-compare
            void* ob = std::malloc(s.size + 64);
            void* rb = std::malloc(s.size + 64);
            fillPat(static_cast<unsigned char*>(ob), s.size + 64, iter + 1);
            std::memcpy(rb, ob, s.size + 64);
            // Zero pointer lanes a dtor might chase (lists/items).
            for (int off = 0; off < s.size; off += 8) {
                put<void*>(static_cast<unsigned char*>(ob), off, nullptr);
                put<void*>(static_cast<unsigned char*>(rb), off, nullptr);
            }
            std::srand(1234 + iter); o(ob);
            std::srand(1234 + iter); r(rb);
            c.expectEq<uint32_t>(get<uint32_t>(g_glob.manO, 0x10C),
                                 get<uint32_t>(g_glob.manR, 0x10C), s.sym);
            continue;
        }
        Buf ob, rb;
        fillPat(ob.b, 0x400, iter * 3 + s.size);
        if (s.kind == 1) // dtor: zero pointer lanes it might chase
            for (int off = 8; off < s.size; off += 8)
                put<void*>(ob.b, off, nullptr);
        std::memcpy(rb.b, ob.b, 0x400);
        std::srand(1234 + iter); o(ob.b);
        uint32_t poolO = get<uint32_t>(g_glob.manO, 0x10C);
        g_glob.seed();
        std::srand(1234 + iter); r(rb.b);
        c.expectEq<uint32_t>(poolO, get<uint32_t>(g_glob.manR, 0x10C), s.sym);
        // FxSystem_c embeds CAEFireAudioEntity at +0xA0; its
        // vtable lane differs per side (r6 fx_w5_ctor_23).
        expectObj(c, ob.b, rb.b, s.size + 64, s.sym,
                  s.size == 328 ? 0xA0 : -1);
    }
}

// ---- method driver ----
struct MethSym {
    const char* sym; int size; const char* pat; int preset;
    int hasThis; int hasRet; int attribs;
};
struct Vec3 { float x, y, z; };

void presetObj(unsigned char* obj, int size, int preset, int attribs,
               unsigned char* bpBuf, uint16_t* times, float* keyStore,
               float** keyPtrs) {
    std::memset(obj, 0, 0x400);
    if (preset == 1) { // FxSystem_c + hand-built BP (0 prims)
        std::memset(bpBuf, 0, 0x100);
        put<float>(bpBuf, 0x14, 2.0f);   // m_length
        bpBuf[0x22] = 2;                 // m_playMode loop
        bpBuf[0x23] = 0;                 // m_numFxPrimBPs
        put<void*>(obj, 0x10, bpBuf);     // m_bpPtr
        put<void*>(obj, 0x18, g_scratch2); // m_parentMat (identity)
        put<float>(g_scratch2, 0x00, 1.0f);
        put<float>(g_scratch2, 0x14, 1.0f);
        put<float>(g_scratch2, 0x28, 1.0f);
        // m_offsetMat identity too (GetCompositeMatrix/CopyParent)
        put<float>(obj, 0x28, 1.0f);
        put<float>(obj, 0x3C, 1.0f);
        put<float>(obj, 0x50, 1.0f);
        put<uint16_t>(obj, 0x76, 1000); // m_rateMult_ui16
        put<uint16_t>(obj, 0x78, 1000); // m_timeMult_ui16
        put<void*>(obj, 0x90, nullptr); // m_boundingSphere: Exit/
        // ResetBoundingSphere free it; scratch ptr = invalid
        // free abort (r5 meth_14/15 sig11/6 kandidat)
        put<void*>(bpBuf, 0x30, g_scratch2 + 0x100); // bp sphere
        put<float>(g_scratch2 + 0x100, 0x0C, 1.0f); // radius
        // m_fxPrimPtrs null: BP has 0 prims and Exit delete[]s
        // the array (scratch ptr = invalid free, r6 sig6).
        // EnablePrim seeds a heap array in runMeth instead.
        put<void*>(obj, 0x98, nullptr);
        put<float>(obj, 0x7C, 0.5f);     // m_loopInterval
    } else if (preset == 4) { // FxInfo*_c hand-built interp curve
        obj[0x0A] = 0;                   // m_timeModeParticle
        obj[0x18] = 0;                   // interp m_looped
        obj[0x19] = 3;                   // m_numKeys
        obj[0x1A] = static_cast<unsigned char>(attribs);
        times[0] = 0; times[1] = 128; times[2] = 256;
        for (int a = 0; a < attribs && a < 9; ++a) {
            keyPtrs[a] = keyStore + a * 3;
            keyStore[a * 3 + 0] = 0.5f + a;
            keyStore[a * 3 + 1] = 1.5f + a;
            keyStore[a * 3 + 2] = 2.5f + a;
        }
        put<void*>(obj, 0x20, times);
        put<void*>(obj, 0x28, keyPtrs);
    } else if (preset == 5) { // FxMemoryPool_c over arena (set per side)
        put<uint32_t>(obj, 0x08, 0x10000);
        put<uint32_t>(obj, 0x0C, 0);
    }
    (void)size;
}

} // namespace


namespace {
// onlySide>=0: diagnostik satu sisi (tanpa simbol
// terdaftar), lewati compare; crash mengidentifikasi sisi.
// r10 triage: loop sisi WAJIB melewati sisi lain -- versi
// lama tetap menjalankan orig+rev lalu hanya melewati
// compare, jadi 6 fx_diag_* r10 crash tanpa membuktikan
// sisi mana pun (TERAMATI dari kode).
void runMeth(dt::Ctx& c, const MethSym& s, int onlySide = -1,
             int maxIter = 16) {
    void* oFn = c.origFn(s.sym);
    void* rFn = c.revFn(s.sym);
    if (!oFn || !rFn) { c.check(false, s.sym); return; }
    for (int iter = 0; iter < maxIter; ++iter) {
        int64_t rets[2] = {0, 0};
        Buf objs[2];
        unsigned char argSnap[2][0x400];
        for (int side = 0; side < 2; ++side) {
            if (onlySide >= 0 && side != onlySide) continue;
            g_glob.seed();
            alignas(16) unsigned char bpBuf[0x100];
            uint16_t times[3]; float keyStore[27]; float* keyPtrs[9];
            unsigned char* obj = objs[side].b;
            // Clear scratch BEFORE presetObj: preset 1 seeds
            // parent matrix / BP sphere into scratch2, and the
            // old order memset it away right after (r6).
            std::memset(g_scratch, 0, sizeof g_scratch);
            std::memset(g_scratch2, 0, sizeof g_scratch2);
            presetObj(obj, s.size, s.preset, s.attribs, bpBuf, times,
                      keyStore, keyPtrs);
            if (s.preset == 5)
                put<void*>(obj, 0, side ? g_arenaR : g_arenaO);
            // Shared scratch: identity-ish matrix + far position +
            // name string, identical for both sides.
            float* mf = reinterpret_cast<float*>(g_scratch);
            mf[0] = mf[1] = mf[2] = 1000.0f; // far position (camera gates)
            mf[5] = mf[10] = 1.0f;
            mf[12] = 1000.0f; mf[13] = 1000.0f; mf[14] = 1000.0f;
            std::strcpy(reinterpret_cast<char*>(g_scratch + 0x200),
                        "prt_wave5_missing");
            std::strcpy(reinterpret_cast<char*>(g_scratch + 0x280), "a");
            void* self = obj;
            if (s.preset == 2) self = side ? g_glob.manR : g_glob.manO;
            if (s.preset == 3) self = side ? g_glob.fxR : g_glob.fxO;
            void* fn = side ? rFn : oFn;
            float f = iter == 0 ? 0.0f : iter == 1 ? 1.0f : 0.25f * iter;
            int64_t i = iter % 4;
            void* p0 = g_scratch;
            void* p1 = g_scratch + 0x200;
            void* p2 = g_scratch + 0x280;
            void* p3 = g_scratch + 0x300;
            if (!std::strcmp(s.sym, "_Z8OpenFilePKcS0_")) {
                p0 = g_scratch + 0x200; p1 = g_scratch + 0x280; // mode "a": rejected
            }
            if (!std::strcmp(s.sym, "_ZN10FxSphere_cdlEPv"))
                p0 = nullptr; // CMemoryMgr::Free(scratch) abort
            if (!std::strcmp(s.sym,
                             "_ZN13FxEmitterBP_c15FreePrtFromPrimEP10FxSystem_c") ||
                !std::strcmp(s.sym,
                             "_ZN12FxSystemBP_c17FreePrtFromSystemEP10FxSystem_c")) {
                // Zeroed FxSystem_c + BP 0 prim, bukan matrix.
                put<void*>(g_scratch2, 0x10, g_scratch2 + 0x100);
                p0 = g_scratch2;
            }
            if (!std::strcmp(s.sym,
                             "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c")) {
                // DestroyFxSystem delete system: harus heap
                // per sisi, BP 0 prim di scratch2.
                unsigned char* sys =
                    static_cast<unsigned char*>(std::calloc(1, 0x148));
                put<void*>(sys, 0x10, g_scratch2 + 0x100);
                p0 = sys;
            }
            if (!std::strcmp(s.sym, "_ZN14FxMemoryPool_c4ExitEv"))
                put<void*>(obj, 0, nullptr); // jangan Free(arena)
            // ---- r6 crash triage: valid state per family ----
            auto identityMat = [](unsigned char* m) {
                std::memset(m, 0, 0x40);
                put<float>(m, 0x00, 1.0f);
                put<float>(m, 0x14, 1.0f);
                put<float>(m, 0x28, 1.0f);
            };
            auto fakeBp = [&]() {
                // FxSystemBP_c in scratch2: 0 prims, length 2,
                // bounding sphere centre 0 radius 1.
                std::memset(g_scratch2, 0, 0x100);
                put<float>(g_scratch2, 0x14, 2.0f);
                g_scratch2[0x22] = 2;
                put<void*>(g_scratch2, 0x30, g_scratch2 + 0x80);
                put<float>(g_scratch2 + 0x80, 0x0C, 1.0f);
                return g_scratch2;
            };
            auto fakeCamera = [&]() {
                // RwCamera in scratch+0x400 (outside argSnap),
                // frame at +0x600: identity at/pos, viewWindow,
                // near/far, zero frustum planes.
                unsigned char* cam = g_scratch + 0x400;
                unsigned char* frame = g_scratch + 0x600;
                std::memset(cam, 0, 0x200);
                std::memset(frame, 0, 0x80);
                identityMat(frame + 0x20);
                put<void*>(cam, 0x08, frame);
                put<float>(cam, 0x90, 1.0f);   // viewWindow.x
                put<float>(cam, 0x94, 1.0f);   // viewWindow.y
                put<float>(cam, 0xA8, 0.3f);   // nearClip
                put<float>(cam, 0xAC, 1000.0f); // farClip
                return cam;
            };
            if (!std::strcmp(s.sym, "_ZN4Fx_c6UpdateEP8RwCameraf") ||
                !std::strcmp(s.sym, "_ZN4Fx_c6RenderEP8RwCamerah") ||
                !std::strcmp(s.sym, "_ZN11FxManager_c15CalcFrustumInfoEP8RwCamera") ||
                !std::strcmp(s.sym, "_ZN11FxManager_c6UpdateEP8RwCameraf") ||
                !std::strcmp(s.sym, "_ZN11FxManager_c6RenderEP8RwCamerah") ||
                !std::strcmp(s.sym, "_ZN10FxSystem_c6UpdateEP8RwCameraf") ||
                !std::strcmp(s.sym, "_ZN12FxSystemBP_c6RenderEP8RwCamerafh"))
                p0 = fakeCamera();
            if (!std::strcmp(s.sym, "_ZN11FxManager_c4ExitEv") ||
                !std::strcmp(s.sym, "_ZN4Fx_c4ExitEv")) {
                // Pool memory must be heap: Exit frees m_pMem
                // (arena static = invalid free).
                unsigned char* man = side ? g_glob.manR : g_glob.manO;
                put<void*>(man, 0x100, std::calloc(1, 0x1000));
            }
            if (!std::strcmp(s.sym, "_ZN4Fx_c4ExitEv") ||
                !std::strcmp(s.sym, "_ZN4Fx_c17ExitStaticSystemsEv")) {
                // 17 static systems in g_fx: DestroyFxSystem
                // derefs system->m_bpPtr, null crashed (r6).
                unsigned char* fx = side ? g_glob.fxR : g_glob.fxO;
                for (int k = 0; k < 17; ++k) {
                    unsigned char* sys = static_cast<unsigned char*>(
                        std::calloc(1, 0x148));
                    unsigned char* bp = static_cast<unsigned char*>(
                        std::calloc(1, 0x38));
                    put<void*>(sys, 0x10, bp); // m_bpPtr, 0 prims
                    put<void*>(fx, k * 8, sys);
                }
            }
            if (!std::strcmp(s.sym, "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h") ||
                !std::strcmp(s.sym, "_ZN11FxManager_c12ShouldCreateEP12FxSystemBP_cP11RwMatrixTagS3_h") ||
                !std::strcmp(s.sym, "_ZN10FxSystem_c4InitEP12FxSystemBP_cP11RwMatrixTagS3_")) {
                p0 = fakeBp();
                identityMat(g_scratch2 + 0x100);
                identityMat(g_scratch2 + 0x200);
                p1 = g_scratch2 + 0x100;
                p2 = g_scratch2 + 0x200;
            }
            if (!std::strcmp(s.sym, "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh")) {
                p0 = fakeBp();
                std::memset(g_scratch2 + 0x100, 0, 0x40); // pos 0
                identityMat(g_scratch2 + 0x200);
                p1 = g_scratch2 + 0x100;
                p2 = g_scratch2 + 0x200;
            }
            if (!std::strcmp(s.sym, "_ZN10FxSystem_c10EnablePrimEih")) {
                // m_fxPrimPtrs = FxPrim_c** (array pointer),
                // bukan array objek: seeding lama membuat
                // primPtrs[id]=nullptr lalu Enable menulis
                // m_enabled di null+0x18 (r7 crash).
                void** primPtrs = static_cast<void**>(
                    std::calloc(4, sizeof(void*)));
                for (int k = 0; k < 4; ++k)
                    primPtrs[k] = std::calloc(1, 0x20);
                put<void*>(obj, 0x98, primPtrs);
            }
            if (!std::strcmp(s.sym, "_ZN10FxSystem_c19UpdateBoundingBoxCBEP10Particle_ciPPv")) {
                // Particle pos at +0x18; data -> FxBox_c in the
                // compared scratch range.
                std::memset(g_scratch2, 0, 0x100);
                put<float>(g_scratch2, 0x18, 1.0f);
                put<float>(g_scratch2, 0x1C, 2.0f);
                put<float>(g_scratch2, 0x20, 3.0f);
                p0 = g_scratch2;
                put<void*>(g_scratch + 0x300, 0, g_scratch + 0x320);
                std::memset(g_scratch + 0x320, 0, 0x40);
                p1 = g_scratch + 0x300;
            }
            if (!std::strcmp(s.sym, "_ZN10FxSystem_c12AttachToBoneEP7CEntityi")) {
                // Fake entity -> clump (one atomic) -> skin
                // hierarchy. Every atomic lane points at the
                // hierarchy (skin plugin offset unknown here);
                // nodeInfo ids 0..3, matrixArray identity.
                unsigned char* ent = g_scratch2;
                unsigned char* clump = g_scratch2 + 0x100;
                unsigned char* atomic = g_scratch2 + 0x200;
                unsigned char* hier = g_scratch2 + 0x600;
                unsigned char* nodes = g_scratch2 + 0x700;
                unsigned char* mats = g_scratch2 + 0x800;
                std::memset(g_scratch2, 0, 0x1000);
                put<void*>(ent, 0x20, clump);
                // RpClump atomicList head+tail (+0x10/+0x18),
                // RpAtomic inClumpLink +0x60, clump ptr +0x58
                // (RwClump.h layout TERAMATI).
                put<void*>(clump, 0x10, atomic + 0x60);
                put<void*>(clump, 0x18, atomic + 0x60);
                put<void*>(atomic, 0x58, clump);
                put<void*>(atomic, 0x60, clump + 0x10);
                put<void*>(atomic, 0x68, clump + 0x10);
                for (int off = 0; off < 0x400; off += 8)
                    if (off != 0x58 && off != 0x60 && off != 0x68)
                        put<void*>(atomic, off, hier);
                // Skin plugin offset may be -1/unregistered
                // (BSS) or beyond the fake atomic: pin it to
                // a lane inside the atomic for this call.
                // RpSkinAtomicGetHAnimHierarchy reads
                // *(atomic + _rpSkinGlobals.atomicOffset).
                if (unsigned char* sg = static_cast<unsigned char*>(
                        side ? c.revFn("_rpSkinGlobals")
                             : c.origFn("_rpSkinGlobals")))
                    put<int32_t>(sg, 0x04, 0x80);
                put<void*>(atomic, 0x80, hier);
                put<int32_t>(hier, 0x04, 4); // numNodes
                put<void*>(hier, 0x08, mats);
                put<void*>(hier, 0x18, nodes);
                for (int k = 0; k < 4; ++k) {
                    put<int32_t>(nodes, k * 0x18, k);
                    identityMat(mats + k * 0x40);
                }
                p0 = ent;
            }
            if (!std::strncmp(s.sym, "_ZN11FxEmitter_c", 16) &&
                std::strcmp(s.sym, "_ZN11FxEmitter_c4InitEP10FxPrimBP_cP10FxSystem_c") &&
                std::strcmp(s.sym, "_ZN11FxEmitter_c5ResetEv")) {
                // Emitter preset: bpPtr/fxSysPtr were null.
                unsigned char* bp = g_scratch2 + 0x200;
                unsigned char* sys = g_scratch2 + 0x300;
                unsigned char* sysBp = g_scratch2 + 0x400;
                std::memset(g_scratch2 + 0x200, 0, 0x300);
                put<float>(sysBp, 0x14, 2.0f);
                put<void*>(sys, 0x10, sysBp);
                put<uint16_t>(sys, 0x76, 1000);
                put<uint16_t>(sys, 0x78, 1000);
                // LOD valid: bp nol -> lodFactor 0/0=NaN di
                // CreateParticles. /64 fixed point.
                put<uint16_t>(bp, 0x70, 6400);  // lodStart=100
                put<uint16_t>(bp, 0x72, 12800); // lodEnd=200
                put<void*>(obj, 0x08, bp);
                put<void*>(obj, 0x10, sys);
                obj[0x18] = 1; // m_enabled
            }
            if (!std::strcmp(s.sym, "_ZN13FxEmitterBP_c14UpdateParticleEfP14FxEmitterPrt_c")) {
                unsigned char* prt = g_scratch2;
                unsigned char* sys = g_scratch2 + 0x100;
                unsigned char* sysBp = g_scratch2 + 0x200;
                std::memset(g_scratch2, 0, 0x300);
                put<float>(prt, 0x10, 10.0f); // m_life
                put<float>(prt, 0x18, 1.0f);
                put<float>(prt, 0x24, 0.5f);
                put<void*>(prt, 0x30, sys);
                put<float>(sysBp, 0x14, 2.0f);
                put<void*>(sys, 0x10, sysBp);
                put<uint16_t>(sys, 0x78, 1000);
                p0 = prt;
            }
            Vec3 v{1000.0f + iter, 1000.0f, 1000.0f};
            int64_t ret = 0;
            std::srand(4321 + iter);
            // Diag stage markers (stderr/logcat): r11
            // CreateInstance + AttachToBone crash rev-only
            // with no source-level cause found yet; markers
            // + the 1-iter diag cases below separate
            // seed/call/restore and first-iter vs later-iter.
            if (onlySide >= 0)
                std::fprintf(stderr,
                             "fxdiag %s side=%d iter=%d pre-call\n",
                             s.sym, side, iter);
        if (!std::strcmp(s.pat, "")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*)>(fn)(self);
            else ret = reinterpret_cast<int64_t (*)()>(fn)();
        } else
        if (!std::strcmp(s.pat, "F")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float)>(fn)(self, f);
            else ret = reinterpret_cast<int64_t (* )(float)>(fn)(f);
        } else
        if (!std::strcmp(s.pat, "FF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float, float)>(fn)(self, f, f);
            else ret = reinterpret_cast<int64_t (* )(float, float)>(fn)(f, f);
        } else
        if (!std::strcmp(s.pat, "FFFFFFF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float, float, float, float, float, float, float)>(fn)(self, f, f, f, f, f, f, f);
            else ret = reinterpret_cast<int64_t (* )(float, float, float, float, float, float, float)>(fn)(f, f, f, f, f, f, f);
        } else
        if (!std::strcmp(s.pat, "FFFFIP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float, float, float, float, int64_t, void*)>(fn)(self, f, f, f, f, i, p0);
            else ret = reinterpret_cast<int64_t (* )(float, float, float, float, int64_t, void*)>(fn)(f, f, f, f, i, p0);
        } else
        if (!std::strcmp(s.pat, "FFFIP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float, float, float, int64_t, void*)>(fn)(self, f, f, f, i, p0);
            else ret = reinterpret_cast<int64_t (* )(float, float, float, int64_t, void*)>(fn)(f, f, f, i, p0);
        } else
        if (!std::strcmp(s.pat, "FP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, float, void*)>(fn)(self, f, p0);
            else ret = reinterpret_cast<int64_t (* )(float, void*)>(fn)(f, p0);
        } else
        if (!std::strcmp(s.pat, "I")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, int64_t)>(fn)(self, i);
            else ret = reinterpret_cast<int64_t (* )(int64_t)>(fn)(i);
        } else
        if (!std::strcmp(s.pat, "IF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, int64_t, float)>(fn)(self, i, f);
            else ret = reinterpret_cast<int64_t (* )(int64_t, float)>(fn)(i, f);
        } else
        if (!std::strcmp(s.pat, "II")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, int64_t, int64_t)>(fn)(self, i, i);
            else ret = reinterpret_cast<int64_t (* )(int64_t, int64_t)>(fn)(i, i);
        } else
        if (!std::strcmp(s.pat, "P")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*)>(fn)(self, p0);
            else ret = reinterpret_cast<int64_t (* )(void*)>(fn)(p0);
        } else
        if (!std::strcmp(s.pat, "PF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, float)>(fn)(self, p0, f);
            else ret = reinterpret_cast<int64_t (* )(void*, float)>(fn)(p0, f);
        } else
        if (!std::strcmp(s.pat, "PFI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, float, int64_t)>(fn)(self, p0, f, i);
            else ret = reinterpret_cast<int64_t (* )(void*, float, int64_t)>(fn)(p0, f, i);
        } else
        if (!std::strcmp(s.pat, "PI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, int64_t)>(fn)(self, p0, i);
            else ret = reinterpret_cast<int64_t (* )(void*, int64_t)>(fn)(p0, i);
        } else
        if (!std::strcmp(s.pat, "PIP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, int64_t, void*)>(fn)(self, p0, i, p1);
            else ret = reinterpret_cast<int64_t (* )(void*, int64_t, void*)>(fn)(p0, i, p1);
        } else
        if (!std::strcmp(s.pat, "PP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*)>(fn)(self, p0, p1);
            else ret = reinterpret_cast<int64_t (* )(void*, void*)>(fn)(p0, p1);
        } else
        if (!std::strcmp(s.pat, "PPFI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, float, int64_t)>(fn)(self, p0, p1, f, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, float, int64_t)>(fn)(p0, p1, f, i);
        } else
        if (!std::strcmp(s.pat, "PPFIVIFF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, float, int64_t, Vec3, int64_t, float, float)>(fn)(self, p0, p1, f, i, v, i, f, f);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, float, int64_t, Vec3, int64_t, float, float)>(fn)(p0, p1, f, i, v, i, f, f);
        } else
        if (!std::strcmp(s.pat, "PPFPFFFI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, float, void*, float, float, float, int64_t)>(fn)(self, p0, p1, f, p2, f, f, f, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, float, void*, float, float, float, int64_t)>(fn)(p0, p1, f, p2, f, f, f, i);
        } else
        if (!std::strcmp(s.pat, "PPFPFFI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, float, void*, float, float, int64_t)>(fn)(self, p0, p1, f, p2, f, f, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, float, void*, float, float, int64_t)>(fn)(p0, p1, f, p2, f, f, i);
        } else
        if (!std::strcmp(s.pat, "PPI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, int64_t)>(fn)(self, p0, p1, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, int64_t)>(fn)(p0, p1, i);
        } else
        if (!std::strcmp(s.pat, "PPIF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, int64_t, float)>(fn)(self, p0, p1, i, f);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, int64_t, float)>(fn)(p0, p1, i, f);
        } else
        if (!std::strcmp(s.pat, "PPIIF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, int64_t, int64_t, float)>(fn)(self, p0, p1, i, i, f);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, int64_t, int64_t, float)>(fn)(p0, p1, i, i, f);
        } else
        if (!std::strcmp(s.pat, "PPP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, void*)>(fn)(self, p0, p1, p2);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, void*)>(fn)(p0, p1, p2);
        } else
        if (!std::strcmp(s.pat, "PPPF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, void*, float)>(fn)(self, p0, p1, p2, f);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, void*, float)>(fn)(p0, p1, p2, f);
        } else
        if (!std::strcmp(s.pat, "PPPFPFI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, void*, float, void*, float, int64_t)>(fn)(self, p0, p1, p2, f, p3, f, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, void*, float, void*, float, int64_t)>(fn)(p0, p1, p2, f, p3, f, i);
        } else
        if (!std::strcmp(s.pat, "PPPI")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, void*, int64_t)>(fn)(self, p0, p1, p2, i);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, void*, int64_t)>(fn)(p0, p1, p2, i);
        } else
        if (!std::strcmp(s.pat, "PPPP")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, void*, void*, void*)>(fn)(self, p0, p1, p2, p3);
            else ret = reinterpret_cast<int64_t (* )(void*, void*, void*, void*)>(fn)(p0, p1, p2, p3);
        } else
        if (!std::strcmp(s.pat, "PVIF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, Vec3, int64_t, float)>(fn)(self, p0, v, i, f);
            else ret = reinterpret_cast<int64_t (* )(void*, Vec3, int64_t, float)>(fn)(p0, v, i, f);
        } else
        if (!std::strcmp(s.pat, "PVIIF")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, void*, Vec3, int64_t, int64_t, float)>(fn)(self, p0, v, i, i, f);
            else ret = reinterpret_cast<int64_t (* )(void*, Vec3, int64_t, int64_t, float)>(fn)(p0, v, i, i, f);
        } else
        if (!std::strcmp(s.pat, "V")) {
            if (s.hasThis) ret = reinterpret_cast<int64_t (*)(void*, Vec3)>(fn)(self, v);
            else ret = reinterpret_cast<int64_t (* )(Vec3)>(fn)(v);
        } else
            { c.check(false, s.sym); return; }
            if (onlySide >= 0)
                std::fprintf(stderr,
                             "fxdiag %s side=%d iter=%d post-call\n",
                             s.sym, side, iter);
            if (s.hasRet == 2)
                rets[side] = normRet(reinterpret_cast<void*>(ret), obj,
                                     side ? g_arenaR : g_arenaO);
            else if (s.hasRet == 1)
                rets[side] = static_cast<int32_t>(ret); // mask upper bits
            else
                rets[side] = 0;
            if (s.preset == 2 || s.preset == 3)
                std::memcpy(obj, self, s.size);
            std::memcpy(argSnap[side], g_scratch, 0x400);
        }
        if (onlySide >= 0) continue;
        c.expectEq<int64_t>(rets[0], rets[1], s.sym);
        // Manager heap/list lanes + Fx static-system lanes:
        // mask when both sides non-null (see expectObj).
        static const int kManLanes[] = {
            0x00, 0x08, 0x18, 0x20, 0x30, 0x38, 0x40,
            0xC0, 0xC8, 0xD0, 0xD8, 0xE0, 0xE8, 0xF0, 0xF8,
            0x100};
        static const int kFxLanes[] = {
            0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38,
            0x40, 0x48, 0x50, 0x58, 0x60, 0x68, 0x70, 0x78, 0x80};
        if (s.preset == 2)
            expectObj(c, objs[0].b, objs[1].b, s.size + 64, s.sym,
                      -1, kManLanes, 16);
        else if (s.preset == 3)
            expectObj(c, objs[0].b, objs[1].b, s.size + 64, s.sym,
                      -1, kFxLanes, 17);
        else if (s.preset == 1) {
            // m_parentMat (CopyParentMatrix heap), bounding
            // sphere (Init CopySphere), prim array (Init/
            // EnablePrim heap).
            static const int kSysLanes[] = {0x18, 0x90, 0x98};
            expectObj(c, objs[0].b, objs[1].b, s.size + 64, s.sym,
                      0xA0, kSysLanes, 3);
        } else
            expectObj(c, objs[0].b, objs[1].b, s.size + 64, s.sym);
        c.expectMem(argSnap[0], argSnap[1], 0x400, s.sym);
    }
    if (onlySide >= 0)
        c.check(true, "fx diag side completed without crash");
}
} // namespace

namespace {
const CtorSym kCtor[] = {
    {"_ZN4Fx_cC1Ev", 168, 0},
    {"_ZN4Fx_cC2Ev", 168, 0},
    {"_ZN4Fx_cD1Ev", 168, 1},
    {"_ZN4Fx_cD2Ev", 168, 1},
    {"_ZN13FxEmitterBP_cC1Ev", 120, 0},
    {"_ZN13FxEmitterBP_cC2Ev", 120, 0},
    {"_ZN13FxEmitterBP_cD1Ev", 120, 1},
    {"_ZN13FxEmitterBP_cD2Ev", 120, 1},
    {"_ZN13FxEmitterBP_cD0Ev", 120, 2},
    {"_ZN11FxEmitter_cD0Ev", 32, 2},
    {"_ZN8FxInfo_cD1Ev", 16, 1},
    {"_ZN8FxInfo_cD2Ev", 16, 1},
    {"_ZN8FxInfo_cD0Ev", 16, 3}, // abstract D0 = brk trap
    {"_ZN15FxInfoManager_cD1Ev", 24, 1},
    {"_ZN15FxInfoManager_cD2Ev", 24, 1},
    {"_ZN14FxInfoEmRate_cC1Ev", 48, 0},
    {"_ZN14FxInfoEmRate_cC2Ev", 48, 0},
    {"_ZN14FxInfoEmSize_cC1Ev", 48, 0},
    {"_ZN14FxInfoEmSize_cC2Ev", 48, 0},
    {"_ZN15FxInfoEmSpeed_cC1Ev", 48, 0},
    {"_ZN15FxInfoEmSpeed_cC2Ev", 48, 0},
    {"_ZN13FxInfoEmDir_cC1Ev", 48, 0},
    {"_ZN13FxInfoEmDir_cC2Ev", 48, 0},
    {"_ZN15FxInfoEmAngle_cC1Ev", 48, 0},
    {"_ZN15FxInfoEmAngle_cC2Ev", 48, 0},
    {"_ZN14FxInfoEmLife_cC1Ev", 48, 0},
    {"_ZN14FxInfoEmLife_cC2Ev", 48, 0},
    {"_ZN13FxInfoEmPos_cC1Ev", 48, 0},
    {"_ZN13FxInfoEmPos_cC2Ev", 48, 0},
    {"_ZN17FxInfoEmWeather_cC1Ev", 48, 0},
    {"_ZN17FxInfoEmWeather_cC2Ev", 48, 0},
    {"_ZN18FxInfoEmRotation_cC1Ev", 48, 0},
    {"_ZN18FxInfoEmRotation_cC2Ev", 48, 0},
    {"_ZN13FxInfoNoise_cC1Ev", 48, 0},
    {"_ZN13FxInfoNoise_cC2Ev", 48, 0},
    {"_ZN13FxInfoForce_cC1Ev", 48, 0},
    {"_ZN13FxInfoForce_cC2Ev", 48, 0},
    {"_ZN16FxInfoFriction_cC1Ev", 48, 0},
    {"_ZN16FxInfoFriction_cC2Ev", 48, 0},
    {"_ZN17FxInfoAttractPt_cC1Ev", 48, 0},
    {"_ZN17FxInfoAttractPt_cC2Ev", 48, 0},
    {"_ZN19FxInfoAttractLine_cC1Ev", 48, 0},
    {"_ZN19FxInfoAttractLine_cC2Ev", 48, 0},
    {"_ZN21FxInfoGroundCollide_cC1Ev", 48, 0},
    {"_ZN21FxInfoGroundCollide_cC2Ev", 48, 0},
    {"_ZN12FxInfoWind_cC1Ev", 48, 0},
    {"_ZN12FxInfoWind_cC2Ev", 48, 0},
    {"_ZN14FxInfoJitter_cC1Ev", 48, 0},
    {"_ZN14FxInfoJitter_cC2Ev", 48, 0},
    {"_ZN16FxInfoRotSpeed_cC1Ev", 48, 0},
    {"_ZN16FxInfoRotSpeed_cC2Ev", 48, 0},
    {"_ZN13FxInfoFloat_cC1Ev", 48, 0},
    {"_ZN13FxInfoFloat_cC2Ev", 48, 0},
    {"_ZN18FxInfoUnderwater_cC1Ev", 48, 0},
    {"_ZN18FxInfoUnderwater_cC2Ev", 48, 0},
    {"_ZN14FxInfoColour_cC1Ev", 48, 0},
    {"_ZN14FxInfoColour_cC2Ev", 48, 0},
    {"_ZN12FxInfoSize_cC1Ev", 48, 0},
    {"_ZN12FxInfoSize_cC2Ev", 48, 0},
    {"_ZN18FxInfoSpriteRect_cC1Ev", 48, 0},
    {"_ZN18FxInfoSpriteRect_cC2Ev", 48, 0},
    {"_ZN16FxInfoHeatHaze_cC1Ev", 48, 0},
    {"_ZN16FxInfoHeatHaze_cC2Ev", 48, 0},
    {"_ZN13FxInfoTrail_cC1Ev", 48, 0},
    {"_ZN13FxInfoTrail_cC2Ev", 48, 0},
    {"_ZN12FxInfoFlat_cC1Ev", 48, 0},
    {"_ZN12FxInfoFlat_cC2Ev", 48, 0},
    {"_ZN11FxInfoDir_cC1Ev", 48, 0},
    {"_ZN11FxInfoDir_cC2Ev", 48, 0},
    {"_ZN19FxInfoAnimTexture_cC1Ev", 48, 0},
    {"_ZN19FxInfoAnimTexture_cC2Ev", 48, 0},
    {"_ZN19FxInfoColourRange_cC1Ev", 48, 0},
    {"_ZN19FxInfoColourRange_cC2Ev", 48, 0},
    {"_ZN15FxInfoSelfLit_cC1Ev", 48, 0},
    {"_ZN15FxInfoSelfLit_cC2Ev", 48, 0},
    {"_ZN20FxInfoColourBright_cC1Ev", 48, 0},
    {"_ZN20FxInfoColourBright_cC2Ev", 48, 0},
    {"_ZN13FxInfoSmoke_cC1Ev", 48, 0},
    {"_ZN13FxInfoSmoke_cC2Ev", 48, 0},
    {"_ZN14FxInfoEmRate_cD2Ev", 48, 1},
    {"_ZN14FxInfoEmRate_cD0Ev", 48, 2},
    {"_ZN14FxInfoEmSize_cD2Ev", 48, 1},
    {"_ZN14FxInfoEmSize_cD0Ev", 48, 2},
    {"_ZN15FxInfoEmSpeed_cD2Ev", 48, 1},
    {"_ZN15FxInfoEmSpeed_cD0Ev", 48, 2},
    {"_ZN13FxInfoEmDir_cD2Ev", 48, 1},
    {"_ZN13FxInfoEmDir_cD0Ev", 48, 2},
    {"_ZN15FxInfoEmAngle_cD2Ev", 48, 1},
    {"_ZN15FxInfoEmAngle_cD0Ev", 48, 2},
    {"_ZN14FxInfoEmLife_cD2Ev", 48, 1},
    {"_ZN14FxInfoEmLife_cD0Ev", 48, 2},
    {"_ZN13FxInfoEmPos_cD2Ev", 48, 1},
    {"_ZN13FxInfoEmPos_cD0Ev", 48, 2},
    {"_ZN17FxInfoEmWeather_cD2Ev", 48, 1},
    {"_ZN17FxInfoEmWeather_cD0Ev", 48, 2},
    {"_ZN18FxInfoEmRotation_cD2Ev", 48, 1},
    {"_ZN18FxInfoEmRotation_cD0Ev", 48, 2},
    {"_ZN13FxInfoNoise_cD2Ev", 48, 1},
    {"_ZN13FxInfoNoise_cD0Ev", 48, 2},
    {"_ZN13FxInfoForce_cD2Ev", 48, 1},
    {"_ZN13FxInfoForce_cD0Ev", 48, 2},
    {"_ZN16FxInfoFriction_cD2Ev", 48, 1},
    {"_ZN16FxInfoFriction_cD0Ev", 48, 2},
    {"_ZN17FxInfoAttractPt_cD2Ev", 48, 1},
    {"_ZN17FxInfoAttractPt_cD0Ev", 48, 2},
    {"_ZN19FxInfoAttractLine_cD2Ev", 48, 1},
    {"_ZN19FxInfoAttractLine_cD0Ev", 48, 2},
    {"_ZN21FxInfoGroundCollide_cD2Ev", 48, 1},
    {"_ZN21FxInfoGroundCollide_cD0Ev", 48, 2},
    {"_ZN12FxInfoWind_cD2Ev", 48, 1},
    {"_ZN12FxInfoWind_cD0Ev", 48, 2},
    {"_ZN14FxInfoJitter_cD2Ev", 48, 1},
    {"_ZN14FxInfoJitter_cD0Ev", 48, 2},
    {"_ZN16FxInfoRotSpeed_cD2Ev", 48, 1},
    {"_ZN16FxInfoRotSpeed_cD0Ev", 48, 2},
    {"_ZN13FxInfoFloat_cD2Ev", 48, 1},
    {"_ZN13FxInfoFloat_cD0Ev", 48, 2},
    {"_ZN18FxInfoUnderwater_cD2Ev", 48, 1},
    {"_ZN18FxInfoUnderwater_cD0Ev", 48, 2},
    {"_ZN14FxInfoColour_cD2Ev", 48, 1},
    {"_ZN14FxInfoColour_cD0Ev", 48, 2},
    {"_ZN12FxInfoSize_cD2Ev", 48, 1},
    {"_ZN12FxInfoSize_cD0Ev", 48, 2},
    {"_ZN18FxInfoSpriteRect_cD2Ev", 48, 1},
    {"_ZN18FxInfoSpriteRect_cD0Ev", 48, 2},
    {"_ZN16FxInfoHeatHaze_cD2Ev", 48, 1},
    {"_ZN16FxInfoHeatHaze_cD0Ev", 48, 2},
    {"_ZN13FxInfoTrail_cD2Ev", 48, 1},
    {"_ZN13FxInfoTrail_cD0Ev", 48, 2},
    {"_ZN12FxInfoFlat_cD2Ev", 48, 1},
    {"_ZN12FxInfoFlat_cD0Ev", 48, 2},
    {"_ZN11FxInfoDir_cD2Ev", 48, 1},
    {"_ZN11FxInfoDir_cD0Ev", 48, 2},
    {"_ZN19FxInfoAnimTexture_cD2Ev", 48, 1},
    {"_ZN19FxInfoAnimTexture_cD0Ev", 48, 2},
    {"_ZN19FxInfoColourRange_cD2Ev", 48, 1},
    {"_ZN19FxInfoColourRange_cD0Ev", 48, 2},
    {"_ZN15FxInfoSelfLit_cD2Ev", 48, 1},
    {"_ZN15FxInfoSelfLit_cD0Ev", 48, 2},
    {"_ZN20FxInfoColourBright_cD2Ev", 48, 1},
    {"_ZN20FxInfoColourBright_cD0Ev", 48, 2},
    {"_ZN13FxInfoSmoke_cD2Ev", 48, 1},
    {"_ZN13FxInfoSmoke_cD0Ev", 48, 2},
    {"_ZN14FxInterpInfo_cC2Ev", 24, 0},
    {"_ZN14FxInterpInfo_cD1Ev", 24, 1},
    {"_ZN14FxInterpInfo_cD2Ev", 24, 1},
    {"_ZN16FxInterpInfo32_cD1Ev", 32, 1},
    {"_ZN16FxInterpInfo32_cD2Ev", 32, 1},
    {"_ZN17FxInterpInfo255_cD1Ev", 32, 1},
    {"_ZN17FxInterpInfo255_cD2Ev", 32, 1},
    {"_ZN18FxInterpInfoU255_cD1Ev", 32, 1},
    {"_ZN18FxInterpInfoU255_cD2Ev", 32, 1},
    {"_ZN19FxInterpInfoFloat_cD1Ev", 32, 1},
    {"_ZN19FxInterpInfoFloat_cD2Ev", 32, 1},
    {"_ZN14FxInterpInfo_cD0Ev", 24, 3}, // abstract D0 = brk trap
    {"_ZN19FxInterpInfoFloat_cC1Ev", 32, 0},
    {"_ZN19FxInterpInfoFloat_cC2Ev", 32, 0},
    {"_ZN19FxInterpInfoFloat_cD0Ev", 32, 2},
    {"_ZN18FxInterpInfoU255_cC1Ev", 32, 0},
    {"_ZN18FxInterpInfoU255_cC2Ev", 32, 0},
    {"_ZN18FxInterpInfoU255_cD0Ev", 32, 2},
    {"_ZN16FxInterpInfo32_cC1Ev", 32, 0},
    {"_ZN16FxInterpInfo32_cC2Ev", 32, 0},
    {"_ZN16FxInterpInfo32_cD0Ev", 32, 2},
    {"_ZN17FxInterpInfo255_cC1Ev", 32, 0},
    {"_ZN17FxInterpInfo255_cC2Ev", 32, 0},
    {"_ZN17FxInterpInfo255_cD0Ev", 32, 2},
    {"_ZN11FxManager_cC1Ev", 280, 0},
    {"_ZN11FxManager_cC2Ev", 280, 0},
    {"_ZN11FxManager_cD1Ev", 280, 1},
    {"_ZN11FxManager_cD2Ev", 280, 1},
    {"_ZN14FxMemoryPool_cC1Ev", 16, 0},
    {"_ZN14FxMemoryPool_cC2Ev", 16, 0},
    {"_ZN14FxMemoryPool_cD1Ev", 16, 1},
    {"_ZN14FxMemoryPool_cD2Ev", 16, 1},
    {"_ZN10FxPrimBP_cC2Ev", 112, 0},
    {"_ZN10FxPrimBP_cD1Ev", 112, 1},
    {"_ZN10FxPrimBP_cD2Ev", 112, 1},
    {"_ZN10FxPrimBP_cD0Ev", 112, 3}, // abstract D0 = brk trap
    {"_ZN8FxPrim_cC2Ev", 32, 0},
    {"_ZN8FxPrim_cD1Ev", 32, 1},
    {"_ZN8FxPrim_cD2Ev", 32, 1},
    {"_ZN8FxPrim_cD0Ev", 32, 3}, // abstract D0 = brk trap
    {"_ZN12FxSystemBP_cC1Ev", 56, 0},
    {"_ZN12FxSystemBP_cC2Ev", 56, 0},
    {"_ZN12FxSystemBP_cD1Ev", 56, 1},
    {"_ZN12FxSystemBP_cD2Ev", 56, 1},
    {"_ZN10FxSystem_cC1Ev", 328, 0},
    {"_ZN10FxSystem_cC2Ev", 328, 0},
    {"_ZN10FxSystem_cD1Ev", 328, 1},
    {"_ZN10FxSystem_cD2Ev", 328, 1},
    {"_ZN11FxPrtMult_cC1Ev", 28, 0},
    {"_ZN11FxPrtMult_cC2Ev", 28, 0},
};
const MethSym kMeth[] = {
    {"_ZN4Fx_c17InitStaticSystemsEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c17InitEntitySystemsEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c4ExitEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c17ExitEntitySystemsEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c17ExitStaticSystemsEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c6UpdateEP8RwCameraf", 168, "PF", 3, 1, 0, 0},
    {"_ZN4Fx_c6RenderEP8RwCamerah", 168, "PI", 3, 1, 0, 0},
    {"_ZN4Fx_c5ResetEv", 168, "", 3, 1, 0, 0},
    {"_ZN4Fx_c8AddBloodER7CVectorS1_if", 168, "PPIF", 3, 1, 0, 0},
    {"_ZN4Fx_c7AddWoodER7CVectorS1_if", 168, "PPIF", 3, 1, 0, 0},
    {"_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff", 168, "PPFIVIFF", 3, 1, 0, 0},
    {"_ZN4Fx_c12AddTyreBurstER7CVectorS1_", 168, "PP", 3, 1, 0, 0},
    {"_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif", 168, "PPIIF", 3, 1, 0, 0},
    {"_ZN4Fx_c14AddPunchImpactER7CVectorS1_i", 168, "PPI", 3, 1, 0, 0},
    {"_ZN4Fx_c9AddDebrisER7CVectorR6RwRGBAfi", 168, "PPFI", 3, 1, 0, 0},
    {"_ZN4Fx_c8AddGlassER7CVectorR6RwRGBAfi", 168, "PPFI", 3, 1, 0, 0},
    {"_ZN4Fx_c13AddWheelSprayEP8CVehicle7CVectorhhf", 168, "PVIIF", 3, 1, 0, 0},
    {"_ZN4Fx_c13AddWheelGrassEP8CVehicle7CVectorhf", 168, "PVIF", 3, 1, 0, 0},
    {"_ZN4Fx_c14AddWheelGravelEP8CVehicle7CVectorhf", 168, "PVIF", 3, 1, 0, 0},
    {"_ZN4Fx_c11AddWheelMudEP8CVehicle7CVectorhf", 168, "PVIF", 3, 1, 0, 0},
    {"_ZN4Fx_c12AddWheelSandEP8CVehicle7CVectorhf", 168, "PVIF", 3, 1, 0, 0},
    {"_ZN4Fx_c12GetFxQualityEv", 168, "", 3, 1, 1, 0},
    {"_ZN4Fx_c12AddWheelDustEP8CVehicle7CVectorhf", 168, "PVIF", 3, 1, 0, 0},
    {"_ZN4Fx_c19TriggerWaterHydrantER7CVector", 168, "P", 3, 1, 0, 0},
    {"_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b", 168, "PPPI", 3, 1, 0, 0},
    {"_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_", 168, "PPP", 3, 1, 0, 0},
    {"_ZN4Fx_c15TriggerTankFireER7CVectorS1_", 168, "PP", 3, 1, 0, 0},
    {"_ZN4Fx_c18TriggerWaterSplashER7CVector", 168, "P", 3, 1, 0, 0},
    {"_ZN4Fx_c19TriggerBulletSplashER7CVector", 168, "P", 3, 1, 0, 0},
    {"_ZN4Fx_c17TriggerFootSplashER7CVector", 168, "P", 3, 1, 0, 0},
    {"_ZN4Fx_c12SetFxQualityE11FxQuality_e", 168, "I", 3, 1, 0, 0},
    {"_ZN4Fx_c14CreateEntityFxEP7CEntityPcP5RwV3dP11RwMatrixTag", 168, "PPPP", 3, 1, 0, 0},
    {"_ZN4Fx_c15DestroyEntityFxEP7CEntity", 168, "P", 3, 1, 0, 0},
    {"_Z16RotateVecIntoVecP5RwV3dS0_S0_", 64, "PPP", 0, 0, 0, 0},
    {"_Z17RotateVecAboutVecP5RwV3dS0_S0_f", 64, "PPPF", 0, 0, 0, 0},
    {"_ZN14FxEmitterPrt_cnaEm", 72, "I", 0, 0, 0, 0},
    {"_ZN13FxEmitterBP_cnwEm", 120, "I", 0, 0, 2, 0},
    {"_ZN13FxEmitterBP_c14CreateInstanceEv", 120, "", 0, 1, 2, 0},
    {"_ZN13FxEmitterBP_c6UpdateEf", 120, "F", 0, 1, 1, 0},
    {"_ZN13FxEmitterBP_c14UpdateParticleEfP14FxEmitterPrt_c", 120, "FP", 0, 1, 0, 0},
    {"_ZN13FxEmitterBP_c15IsFxInfoPresentEi", 120, "I", 0, 1, 1, 0},
    {"_ZN13FxEmitterBP_c15FreePrtFromPrimEP10FxSystem_c", 120, "P", 0, 1, 1, 0},
    {"_ZN11FxEmitter_c4InitEP10FxPrimBP_cP10FxSystem_c", 32, "PP", 0, 1, 1, 0},
    {"_ZN11FxEmitter_c6UpdateEff", 32, "FF", 0, 1, 0, 0},
    {"_ZN11FxEmitter_c15CreateParticlesEff", 32, "FF", 0, 1, 0, 0},
    {"_ZN11FxEmitter_c5ResetEv", 32, "", 0, 1, 0, 0},
    {"_ZN11FxEmitter_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cffh", 32, "PPFPFFI", 0, 1, 0, 0},
    {"_ZN11FxEmitter_c14CreateParticleEP14EmissionInfo_tP11RwMatrixTagP5RwV3dfP11FxPrtMult_cfh", 32, "PPPFPFI", 0, 1, 0, 0},
    {"_ZN11FxEmitter_c11AddParticleEP11RwMatrixTagP5RwV3dfP11FxPrtMult_cffh", 32, "PPFPFFI", 0, 1, 0, 0},
    {"_Z19FindClosestPtOnLineP5RwV3dS0_S0_S0_", 64, "PPPP", 0, 0, 0, 0},
    {"_ZN15FxInfoManager_c9AddFxInfoEi", 24, "I", 0, 1, 2, 0},
    {"_ZN15FxInfoManager_c19ProcessEmissionInfoEfffhP14EmissionInfo_t", 24, "FFFIP", 0, 1, 0, 0},
    {"_ZN15FxInfoManager_c19ProcessMovementInfoEffffhP14MovementInfo_t", 24, "FFFFIP", 0, 1, 0, 0},
    {"_ZN15FxInfoManager_c17ProcessRenderInfoEffffhP12RenderInfo_t", 24, "FFFFIP", 0, 1, 0, 0},
    {"_ZN13FxInfoNoise_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 1},
    {"_ZN17FxInfoAttractPt_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 4},
    {"_ZN19FxInfoAttractLine_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 7},
    {"_ZN21FxInfoGroundCollide_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 3},
    {"_ZN12FxInfoWind_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 1},
    {"_ZN14FxInfoJitter_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 1},
    {"_ZN12FxInfoFlat_c8GetValueEffffhPv", 48, "FFFFIP", 4, 1, 0, 9},
    {"_Z13LogTestMatrixPKcS0_i", 64, "PPI", 0, 0, 0, 0},
    {"_Z10TestMatrixP11RwMatrixTag", 64, "P", 0, 0, 0, 0},
    {"_ZN11FxManager_c4InitEv", 280, "", 2, 1, 1, 0},
    {"_ZN11FxManager_c4ExitEv", 280, "", 2, 1, 0, 0},
    {"_ZN11FxManager_c19DestroyAllFxSystemsEv", 280, "", 2, 1, 0, 0},
    {"_ZN11FxManager_c14GetFrustumInfoEv", 280, "", 2, 1, 2, 0},
    {"_ZN11FxManager_c15CalcFrustumInfoEP8RwCamera", 280, "P", 2, 1, 0, 0},
    {"_ZN11FxManager_c6UpdateEP8RwCameraf", 280, "PF", 2, 1, 0, 0},
    {"_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c", 280, "P", 2, 1, 0, 0},
    {"_ZN11FxManager_c6RenderEP8RwCamerah", 280, "PI", 2, 1, 0, 0},
    {"_ZN11FxManager_c15UnloadFxProjectEv", 280, "", 2, 1, 0, 0},
    {"_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h", 280, "PPPI", 2, 1, 2, 0},
    {"_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h", 280, "PPPI", 2, 1, 2, 0},
    {"_ZN11FxManager_c14FindFxSystemBPEPc", 280, "P", 2, 1, 2, 0},
    {"_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh", 280, "PPPI", 2, 1, 2, 0},
    {"_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh", 280, "PPPI", 2, 1, 2, 0},
    {"_ZN11FxManager_c12ShouldCreateEP12FxSystemBP_cP11RwMatrixTagS3_h", 280, "PPPI", 2, 1, 1, 0},
    {"_ZN11FxManager_c16FxRwMatrixCreateEv", 280, "", 2, 1, 2, 0},
    {"_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag", 280, "P", 2, 1, 0, 0},
    {"_ZN11FxManager_c14ReturnParticleEP14FxEmitterPrt_c", 280, "P", 2, 1, 0, 0},
    {"_ZN11FxManager_c11GetParticleEa", 280, "I", 2, 1, 2, 0},
    {"_ZN11FxManager_c11SetWindDataEP5RwV3dPf", 280, "PP", 2, 1, 0, 0},
    {"_ZN14FxMemoryPool_c4InitEv", 16, "", 5, 1, 1, 0},
    {"_ZN14FxMemoryPool_c4ExitEv", 16, "", 5, 1, 0, 0},
    {"_ZN14FxMemoryPool_c5ResetEv", 16, "", 5, 1, 0, 0},
    {"_ZN14FxMemoryPool_c6GetMemEii", 16, "II", 5, 1, 2, 0},
    {"_ZN14FxMemoryPool_c8OptimiseEv", 16, "", 5, 1, 0, 0},
    {"_ZN10FxPrimBP_c11GetRWMatrixEP11RwMatrixTag", 112, "P", 0, 1, 2, 0},
    {"_ZN8FxPrim_c6EnableEh", 32, "I", 0, 1, 0, 0},
    {"_ZN10FxSphere_cnwEmi", 20, "II", 0, 0, 2, 0},
    {"_ZN10FxSphere_cdlEPv", 20, "P", 0, 0, 0, 0},
    {"_ZN15FxFrustumInfo_c11IsCollisionEP10FxSphere_c", 84, "P", 0, 1, 1, 0},
    {"_ZN12FxSystemBP_cnwEm", 56, "I", 0, 0, 2, 0},
    {"_ZN12FxSystemBP_c6UnloadEv", 56, "", 0, 1, 0, 0},
    {"_ZN12FxSystemBP_c6UpdateEf", 56, "F", 0, 1, 1, 0},
    {"_ZN12FxSystemBP_c6RenderEP8RwCamerafh", 56, "PFI", 0, 1, 0, 0},
    {"_ZN12FxSystemBP_c17FreePrtFromSystemEP10FxSystem_c", 56, "P", 0, 1, 1, 0},
    {"_ZN12FxSystemBP_c17GetBoundingSphereEv", 56, "", 0, 1, 2, 0},
    {"_ZN12FxSystemBP_c17SetBoundingSphereEP5RwV3df", 56, "PF", 0, 1, 0, 0},
    {"_ZN10FxSystem_c4PlayEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c5PauseEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c4StopEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c11PlayAndKillEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c4KillEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c12AttachToBoneEP7CEntityi", 328, "PI", 1, 1, 0, 0},
    {"_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh", 328, "PPFPFFFI", 1, 1, 0, 0},
    {"_ZN10FxSystem_c11AddParticleEP11RwMatrixTagP5RwV3dfP11FxPrtMult_cfffh", 328, "PPFPFFFI", 1, 1, 0, 0},
    {"_ZN10FxSystem_c10EnablePrimEih", 328, "II", 1, 1, 0, 0},
    {"_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c12SetOffsetPosEP5RwV3d", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c12AddOffsetPosEP5RwV3d", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c12SetConstTimeEhf", 328, "IF", 1, 1, 0, 0},
    {"_ZN10FxSystem_c11SetRateMultEf", 328, "F", 1, 1, 0, 0},
    {"_ZN10FxSystem_c11SetTimeMultEf", 328, "F", 1, 1, 0, 0},
    {"_ZN10FxSystem_c9SetVelAddEP5RwV3d", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c4InitEP12FxSystemBP_cP11RwMatrixTagS3_", 328, "PPP", 1, 1, 1, 0},
    {"_ZN10FxSystem_c4ExitEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c9IsVisibleEv", 328, "", 1, 1, 1, 0},
    {"_ZN10FxSystem_c20GetBoundingSphereWldEP10FxSphere_c", 328, "P", 1, 1, 1, 0},
    {"_ZN10FxSystem_c6UpdateEP8RwCameraf", 328, "PF", 1, 1, 0, 0},
    {"_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c9DoFxAudioE7CVector", 328, "V", 1, 1, 0, 0},
    {"_ZN10FxSystem_c16CopyParentMatrixEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c13GetPlayStatusEv", 328, "", 1, 1, 1, 0},
    {"_ZN10FxSystem_c17SetLocalParticlesEh", 328, "I", 1, 1, 0, 0},
    {"_ZN10FxSystem_c15ForAllParticlesEPFvP10Particle_ciPPvES2_", 328, "PP", 1, 1, 1, 0},
    {"_ZN10FxSystem_c19UpdateBoundingBoxCBEP10Particle_ciPPv", 328, "PIP", 1, 0, 0, 0},
    {"_ZN10FxSystem_c14GetBoundingBoxEP7FxBox_c", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c20GetBoundingSphereLclEP10FxSphere_c", 328, "P", 1, 1, 1, 0},
    {"_ZN10FxSystem_c17SetBoundingSphereEP10FxSphere_c", 328, "P", 1, 1, 0, 0},
    {"_ZN10FxSystem_c19ResetBoundingSphereEv", 328, "", 1, 1, 0, 0},
    {"_ZN10FxSystem_c14SetZTestEnableEh", 328, "I", 1, 1, 0, 0},
    {"_ZN10FxSystem_c17SetMustCreatePrtsEh", 328, "I", 1, 1, 0, 0},
    {"_Z8OpenFilePKcS0_", 64, "PP", 0, 0, 2, 0},
    {"_ZN11FxPrtMult_cC1Efffffff", 28, "FFFFFFF", 0, 1, 0, 0},
    {"_ZN11FxPrtMult_cC2Efffffff", 28, "FFFFFFF", 0, 1, 0, 0},
    {"_ZN11FxPrtMult_c5SetUpEfffffff", 28, "FFFFFFF", 0, 1, 0, 0},
};
} // namespace

DT_TEST(fx_wave5, fx_w5_ctor_0,
        "_ZN4Fx_cC1Ev",
        "_ZN4Fx_cC2Ev",
        "_ZN4Fx_cD1Ev",
        "_ZN4Fx_cD2Ev",
        "_ZN13FxEmitterBP_cC1Ev",
        "_ZN13FxEmitterBP_cC2Ev",
        "_ZN13FxEmitterBP_cD1Ev",
        "_ZN13FxEmitterBP_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 0; k < 8; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_1,
        "_ZN13FxEmitterBP_cD0Ev",
        "_ZN11FxEmitter_cD0Ev",
        "_ZN8FxInfo_cD1Ev",
        "_ZN8FxInfo_cD2Ev",
        "_ZN15FxInfoManager_cD1Ev",
        "_ZN15FxInfoManager_cD2Ev",
        "_ZN14FxInfoEmRate_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 8; k < 16; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_2,
        "_ZN14FxInfoEmRate_cC2Ev",
        "_ZN14FxInfoEmSize_cC1Ev",
        "_ZN14FxInfoEmSize_cC2Ev",
        "_ZN15FxInfoEmSpeed_cC1Ev",
        "_ZN15FxInfoEmSpeed_cC2Ev",
        "_ZN13FxInfoEmDir_cC1Ev",
        "_ZN13FxInfoEmDir_cC2Ev",
        "_ZN15FxInfoEmAngle_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 16; k < 24; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_3,
        "_ZN15FxInfoEmAngle_cC2Ev",
        "_ZN14FxInfoEmLife_cC1Ev",
        "_ZN14FxInfoEmLife_cC2Ev",
        "_ZN13FxInfoEmPos_cC1Ev",
        "_ZN13FxInfoEmPos_cC2Ev",
        "_ZN17FxInfoEmWeather_cC1Ev",
        "_ZN17FxInfoEmWeather_cC2Ev",
        "_ZN18FxInfoEmRotation_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 24; k < 32; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_4,
        "_ZN18FxInfoEmRotation_cC2Ev",
        "_ZN13FxInfoNoise_cC1Ev",
        "_ZN13FxInfoNoise_cC2Ev",
        "_ZN13FxInfoForce_cC1Ev",
        "_ZN13FxInfoForce_cC2Ev",
        "_ZN16FxInfoFriction_cC1Ev",
        "_ZN16FxInfoFriction_cC2Ev",
        "_ZN17FxInfoAttractPt_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 32; k < 40; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_5,
        "_ZN17FxInfoAttractPt_cC2Ev",
        "_ZN19FxInfoAttractLine_cC1Ev",
        "_ZN19FxInfoAttractLine_cC2Ev",
        "_ZN21FxInfoGroundCollide_cC1Ev",
        "_ZN21FxInfoGroundCollide_cC2Ev",
        "_ZN12FxInfoWind_cC1Ev",
        "_ZN12FxInfoWind_cC2Ev",
        "_ZN14FxInfoJitter_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 40; k < 48; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_6,
        "_ZN14FxInfoJitter_cC2Ev",
        "_ZN16FxInfoRotSpeed_cC1Ev",
        "_ZN16FxInfoRotSpeed_cC2Ev",
        "_ZN13FxInfoFloat_cC1Ev",
        "_ZN13FxInfoFloat_cC2Ev",
        "_ZN18FxInfoUnderwater_cC1Ev",
        "_ZN18FxInfoUnderwater_cC2Ev",
        "_ZN14FxInfoColour_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 48; k < 56; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_7,
        "_ZN14FxInfoColour_cC2Ev",
        "_ZN12FxInfoSize_cC1Ev",
        "_ZN12FxInfoSize_cC2Ev",
        "_ZN18FxInfoSpriteRect_cC1Ev",
        "_ZN18FxInfoSpriteRect_cC2Ev",
        "_ZN16FxInfoHeatHaze_cC1Ev",
        "_ZN16FxInfoHeatHaze_cC2Ev",
        "_ZN13FxInfoTrail_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 56; k < 64; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_8,
        "_ZN13FxInfoTrail_cC2Ev",
        "_ZN12FxInfoFlat_cC1Ev",
        "_ZN12FxInfoFlat_cC2Ev",
        "_ZN11FxInfoDir_cC1Ev",
        "_ZN11FxInfoDir_cC2Ev",
        "_ZN19FxInfoAnimTexture_cC1Ev",
        "_ZN19FxInfoAnimTexture_cC2Ev",
        "_ZN19FxInfoColourRange_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 64; k < 72; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_9,
        "_ZN19FxInfoColourRange_cC2Ev",
        "_ZN15FxInfoSelfLit_cC1Ev",
        "_ZN15FxInfoSelfLit_cC2Ev",
        "_ZN20FxInfoColourBright_cC1Ev",
        "_ZN20FxInfoColourBright_cC2Ev",
        "_ZN13FxInfoSmoke_cC1Ev",
        "_ZN13FxInfoSmoke_cC2Ev",
        "_ZN14FxInfoEmRate_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 72; k < 80; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_10,
        "_ZN14FxInfoEmRate_cD0Ev",
        "_ZN14FxInfoEmSize_cD2Ev",
        "_ZN14FxInfoEmSize_cD0Ev",
        "_ZN15FxInfoEmSpeed_cD2Ev",
        "_ZN15FxInfoEmSpeed_cD0Ev",
        "_ZN13FxInfoEmDir_cD2Ev",
        "_ZN13FxInfoEmDir_cD0Ev",
        "_ZN15FxInfoEmAngle_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 80; k < 88; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_11,
        "_ZN15FxInfoEmAngle_cD0Ev",
        "_ZN14FxInfoEmLife_cD2Ev",
        "_ZN14FxInfoEmLife_cD0Ev",
        "_ZN13FxInfoEmPos_cD2Ev",
        "_ZN13FxInfoEmPos_cD0Ev",
        "_ZN17FxInfoEmWeather_cD2Ev",
        "_ZN17FxInfoEmWeather_cD0Ev",
        "_ZN18FxInfoEmRotation_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 88; k < 96; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_12,
        "_ZN18FxInfoEmRotation_cD0Ev",
        "_ZN13FxInfoNoise_cD2Ev",
        "_ZN13FxInfoNoise_cD0Ev",
        "_ZN13FxInfoForce_cD2Ev",
        "_ZN13FxInfoForce_cD0Ev",
        "_ZN16FxInfoFriction_cD2Ev",
        "_ZN16FxInfoFriction_cD0Ev",
        "_ZN17FxInfoAttractPt_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 96; k < 104; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_13,
        "_ZN17FxInfoAttractPt_cD0Ev",
        "_ZN19FxInfoAttractLine_cD2Ev",
        "_ZN19FxInfoAttractLine_cD0Ev",
        "_ZN21FxInfoGroundCollide_cD2Ev",
        "_ZN21FxInfoGroundCollide_cD0Ev",
        "_ZN12FxInfoWind_cD2Ev",
        "_ZN12FxInfoWind_cD0Ev",
        "_ZN14FxInfoJitter_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 104; k < 112; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_14,
        "_ZN14FxInfoJitter_cD0Ev",
        "_ZN16FxInfoRotSpeed_cD2Ev",
        "_ZN16FxInfoRotSpeed_cD0Ev",
        "_ZN13FxInfoFloat_cD2Ev",
        "_ZN13FxInfoFloat_cD0Ev",
        "_ZN18FxInfoUnderwater_cD2Ev",
        "_ZN18FxInfoUnderwater_cD0Ev",
        "_ZN14FxInfoColour_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 112; k < 120; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_15,
        "_ZN14FxInfoColour_cD0Ev",
        "_ZN12FxInfoSize_cD2Ev",
        "_ZN12FxInfoSize_cD0Ev",
        "_ZN18FxInfoSpriteRect_cD2Ev",
        "_ZN18FxInfoSpriteRect_cD0Ev",
        "_ZN16FxInfoHeatHaze_cD2Ev",
        "_ZN16FxInfoHeatHaze_cD0Ev",
        "_ZN13FxInfoTrail_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 120; k < 128; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_16,
        "_ZN13FxInfoTrail_cD0Ev",
        "_ZN12FxInfoFlat_cD2Ev",
        "_ZN12FxInfoFlat_cD0Ev",
        "_ZN11FxInfoDir_cD2Ev",
        "_ZN11FxInfoDir_cD0Ev",
        "_ZN19FxInfoAnimTexture_cD2Ev",
        "_ZN19FxInfoAnimTexture_cD0Ev",
        "_ZN19FxInfoColourRange_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 128; k < 136; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_17,
        "_ZN19FxInfoColourRange_cD0Ev",
        "_ZN15FxInfoSelfLit_cD2Ev",
        "_ZN15FxInfoSelfLit_cD0Ev",
        "_ZN20FxInfoColourBright_cD2Ev",
        "_ZN20FxInfoColourBright_cD0Ev",
        "_ZN13FxInfoSmoke_cD2Ev",
        "_ZN13FxInfoSmoke_cD0Ev",
        "_ZN14FxInterpInfo_cC2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 136; k < 144; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_18,
        "_ZN14FxInterpInfo_cD1Ev",
        "_ZN14FxInterpInfo_cD2Ev",
        "_ZN16FxInterpInfo32_cD1Ev",
        "_ZN16FxInterpInfo32_cD2Ev",
        "_ZN17FxInterpInfo255_cD1Ev",
        "_ZN17FxInterpInfo255_cD2Ev",
        "_ZN18FxInterpInfoU255_cD1Ev",
        "_ZN18FxInterpInfoU255_cD2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 144; k < 152; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_19,
        "_ZN19FxInterpInfoFloat_cD1Ev",
        "_ZN19FxInterpInfoFloat_cD2Ev",
        "_ZN19FxInterpInfoFloat_cC1Ev",
        "_ZN19FxInterpInfoFloat_cC2Ev",
        "_ZN19FxInterpInfoFloat_cD0Ev",
        "_ZN18FxInterpInfoU255_cC1Ev",
        "_ZN18FxInterpInfoU255_cC2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 152; k < 160; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_20,
        "_ZN18FxInterpInfoU255_cD0Ev",
        "_ZN16FxInterpInfo32_cC1Ev",
        "_ZN16FxInterpInfo32_cC2Ev",
        "_ZN16FxInterpInfo32_cD0Ev",
        "_ZN17FxInterpInfo255_cC1Ev",
        "_ZN17FxInterpInfo255_cC2Ev",
        "_ZN17FxInterpInfo255_cD0Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 160; k < 167; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_21,
        "_ZN11FxManager_cD1Ev",
        "_ZN11FxManager_cD2Ev",
        "_ZN14FxMemoryPool_cC1Ev",
        "_ZN14FxMemoryPool_cC2Ev",
        "_ZN14FxMemoryPool_cD1Ev",
        "_ZN14FxMemoryPool_cD2Ev",
        "_ZN10FxPrimBP_cC2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 169; k < 176; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_22,
        "_ZN10FxPrimBP_cD1Ev",
        "_ZN10FxPrimBP_cD2Ev",
        "_ZN8FxPrim_cC2Ev",
        "_ZN8FxPrim_cD1Ev",
        "_ZN8FxPrim_cD2Ev",
        "_ZN12FxSystemBP_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 176; k < 184; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_23,
        "_ZN12FxSystemBP_cC2Ev",
        "_ZN12FxSystemBP_cD1Ev",
        "_ZN12FxSystemBP_cD2Ev",
        "_ZN10FxSystem_cD1Ev",
        "_ZN10FxSystem_cD2Ev",
        "_ZN11FxPrtMult_cC1Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 184; k < 192; ++k) {
        if (k == 187 || k == 188) continue; // FxSystem C1/C2
        runCtor(c, kCtor[k]);
    }
    g_glob.restore();
}

// r7 isolasi bug ctor sumber (jangan mask):
// FxManager C1/C2 diff @120 (0x78) =
// m_frustumInfo.m_boundingSphere.m_lastPlaneRejected:
// orig meng-nol-kan, rev membiarkan sentinel (union anonim
// frustum). FxSystem C1/C2 diff @224 (0xE0, di dalam
// m_FireAudioEntity/ScratchSound m_Position.x): orig 0xc4,
// rev 0x00.
DT_TEST(fx_wave5, fx_w5_ctor_fxmanager_c1, "_ZN11FxManager_cC1Ev") {
    if (!g_glob.init(c)) return;
    runCtor(c, kCtor[167]);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_w5_ctor_fxmanager_c2, "_ZN11FxManager_cC2Ev") {
    if (!g_glob.init(c)) return;
    runCtor(c, kCtor[168]);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_w5_ctor_fxsystem_c1, "_ZN10FxSystem_cC1Ev") {
    if (!g_glob.init(c)) return;
    runCtor(c, kCtor[187]);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_w5_ctor_fxsystem_c2, "_ZN10FxSystem_cC2Ev") {
    if (!g_glob.init(c)) return;
    runCtor(c, kCtor[188]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_ctor_24,
        "_ZN11FxPrtMult_cC2Ev") {
    if (!g_glob.init(c)) return;
    for (int k = 192; k < 193; ++k) runCtor(c, kCtor[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_0,
        "_ZN4Fx_c17InitStaticSystemsEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[0]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_1,
        "_ZN4Fx_c17InitEntitySystemsEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[1]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_2,
        "_ZN4Fx_c4ExitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[2]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_3,
        "_ZN4Fx_c17ExitEntitySystemsEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[3]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_4,
        "_ZN4Fx_c17ExitStaticSystemsEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[4]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_5,
        "_ZN4Fx_c6UpdateEP8RwCameraf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[5]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_6,
        "_ZN4Fx_c6RenderEP8RwCamerah") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[6]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_0_7,
        "_ZN4Fx_c5ResetEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[7]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_1,
        "_ZN4Fx_c8AddBloodER7CVectorS1_if",
        "_ZN4Fx_c7AddWoodER7CVectorS1_if",
        "_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff",
        "_ZN4Fx_c12AddTyreBurstER7CVectorS1_",
        "_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif",
        "_ZN4Fx_c14AddPunchImpactER7CVectorS1_i",
        "_ZN4Fx_c9AddDebrisER7CVectorR6RwRGBAfi",
        "_ZN4Fx_c8AddGlassER7CVectorR6RwRGBAfi") {
    if (!g_glob.init(c)) return;
    for (int k = 8; k < 16; ++k) runMeth(c, kMeth[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_2,
        "_ZN4Fx_c13AddWheelSprayEP8CVehicle7CVectorhhf",
        "_ZN4Fx_c13AddWheelGrassEP8CVehicle7CVectorhf",
        "_ZN4Fx_c14AddWheelGravelEP8CVehicle7CVectorhf",
        "_ZN4Fx_c11AddWheelMudEP8CVehicle7CVectorhf",
        "_ZN4Fx_c12AddWheelSandEP8CVehicle7CVectorhf",
        "_ZN4Fx_c12GetFxQualityEv",
        "_ZN4Fx_c12AddWheelDustEP8CVehicle7CVectorhf",
        "_ZN4Fx_c19TriggerWaterHydrantER7CVector") {
    if (!g_glob.init(c)) return;
    for (int k = 16; k < 24; ++k) runMeth(c, kMeth[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_0,
        "_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[24]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_1,
        "_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[25]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_2,
        "_ZN4Fx_c15TriggerTankFireER7CVectorS1_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[26]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_3,
        "_ZN4Fx_c18TriggerWaterSplashER7CVector") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[27]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_4,
        "_ZN4Fx_c19TriggerBulletSplashER7CVector") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[28]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_5,
        "_ZN4Fx_c17TriggerFootSplashER7CVector") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[29]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_6,
        "_ZN4Fx_c12SetFxQualityE11FxQuality_e") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[30]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_3_7,
        "_ZN4Fx_c14CreateEntityFxEP7CEntityPcP5RwV3dP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[31]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_0,
        "_ZN4Fx_c15DestroyEntityFxEP7CEntity") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[32]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_1,
        "_Z16RotateVecIntoVecP5RwV3dS0_S0_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[33]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_2,
        "_Z17RotateVecAboutVecP5RwV3dS0_S0_f") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[34]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_3,
        "_ZN14FxEmitterPrt_cnaEm") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[35]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_4,
        "_ZN13FxEmitterBP_cnwEm") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[36]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_5,
        "_ZN13FxEmitterBP_c14CreateInstanceEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[37]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_6,
        "_ZN13FxEmitterBP_c6UpdateEf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[38]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_4_7,
        "_ZN13FxEmitterBP_c14UpdateParticleEfP14FxEmitterPrt_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[39]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_0,
        "_ZN13FxEmitterBP_c15IsFxInfoPresentEi") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[40]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_1,
        "_ZN13FxEmitterBP_c15FreePrtFromPrimEP10FxSystem_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[41]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_2,
        "_ZN11FxEmitter_c4InitEP10FxPrimBP_cP10FxSystem_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[42]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_3,
        "_ZN11FxEmitter_c6UpdateEff") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[43]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_4,
        "_ZN11FxEmitter_c15CreateParticlesEff") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[44]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_5,
        "_ZN11FxEmitter_c5ResetEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[45]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_6,
        "_ZN11FxEmitter_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cffh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[46]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_5_7,
        "_ZN11FxEmitter_c14CreateParticleEP14EmissionInfo_tP11RwMatrixTagP5RwV3dfP11FxPrtMult_cfh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[47]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_0,
        "_ZN11FxEmitter_c11AddParticleEP11RwMatrixTagP5RwV3dfP11FxPrtMult_cffh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[48]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_1,
        "_Z19FindClosestPtOnLineP5RwV3dS0_S0_S0_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[49]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_2,
        "_ZN15FxInfoManager_c9AddFxInfoEi") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[50]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_3,
        "_ZN15FxInfoManager_c19ProcessEmissionInfoEfffhP14EmissionInfo_t") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[51]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_4,
        "_ZN15FxInfoManager_c19ProcessMovementInfoEffffhP14MovementInfo_t") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[52]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_5,
        "_ZN15FxInfoManager_c17ProcessRenderInfoEffffhP12RenderInfo_t") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[53]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_6,
        "_ZN13FxInfoNoise_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[54]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_6_7,
        "_ZN17FxInfoAttractPt_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[55]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_0,
        "_ZN19FxInfoAttractLine_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[56]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_1,
        "_ZN21FxInfoGroundCollide_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[57]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_2,
        "_ZN12FxInfoWind_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[58]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_3,
        "_ZN14FxInfoJitter_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[59]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_4,
        "_ZN12FxInfoFlat_c8GetValueEffffhPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[60]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_5,
        "_Z13LogTestMatrixPKcS0_i") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[61]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_6,
        "_Z10TestMatrixP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[62]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_7_7,
        "_ZN11FxManager_c4InitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[63]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_0,
        "_ZN11FxManager_c4ExitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[64]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_1,
        "_ZN11FxManager_c19DestroyAllFxSystemsEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[65]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_2,
        "_ZN11FxManager_c14GetFrustumInfoEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[66]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_3,
        "_ZN11FxManager_c15CalcFrustumInfoEP8RwCamera") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[67]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_4,
        "_ZN11FxManager_c6UpdateEP8RwCameraf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[68]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_5,
        "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[69]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_6,
        "_ZN11FxManager_c6RenderEP8RwCamerah") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[70]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_8_7,
        "_ZN11FxManager_c15UnloadFxProjectEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[71]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_0,
        "_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[72]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_1,
        "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[73]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_2,
        "_ZN11FxManager_c14FindFxSystemBPEPc") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[74]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_3,
        "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[75]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_4,
        "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[76]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_5,
        "_ZN11FxManager_c12ShouldCreateEP12FxSystemBP_cP11RwMatrixTagS3_h") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[77]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_6,
        "_ZN11FxManager_c16FxRwMatrixCreateEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[78]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_9_7,
        "_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[79]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_0,
        "_ZN11FxManager_c14ReturnParticleEP14FxEmitterPrt_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[80]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_1,
        "_ZN11FxManager_c11GetParticleEa") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[81]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_2,
        "_ZN11FxManager_c11SetWindDataEP5RwV3dPf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[82]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_3,
        "_ZN14FxMemoryPool_c4InitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[83]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_4,
        "_ZN14FxMemoryPool_c4ExitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[84]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_5,
        "_ZN14FxMemoryPool_c5ResetEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[85]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_6,
        "_ZN14FxMemoryPool_c6GetMemEii") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[86]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_10_7,
        "_ZN14FxMemoryPool_c8OptimiseEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[87]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_0,
        "_ZN10FxPrimBP_c11GetRWMatrixEP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[88]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_1,
        "_ZN8FxPrim_c6EnableEh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[89]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_2,
        "_ZN10FxSphere_cnwEmi") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[90]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_3,
        "_ZN10FxSphere_cdlEPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[91]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_4,
        "_ZN15FxFrustumInfo_c11IsCollisionEP10FxSphere_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[92]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_5,
        "_ZN12FxSystemBP_cnwEm") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[93]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_6,
        "_ZN12FxSystemBP_c6UnloadEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[94]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_11_7,
        "_ZN12FxSystemBP_c6UpdateEf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[95]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_12,
        "_ZN12FxSystemBP_c6RenderEP8RwCamerafh",
        "_ZN12FxSystemBP_c17FreePrtFromSystemEP10FxSystem_c",
        "_ZN12FxSystemBP_c17GetBoundingSphereEv",
        "_ZN12FxSystemBP_c17SetBoundingSphereEP5RwV3df",
        "_ZN10FxSystem_c4PlayEv",
        "_ZN10FxSystem_c5PauseEv",
        "_ZN10FxSystem_c4StopEv",
        "_ZN10FxSystem_c11PlayAndKillEv") {
    if (!g_glob.init(c)) return;
    for (int k = 96; k < 104; ++k) runMeth(c, kMeth[k]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_0,
        "_ZN10FxSystem_c4KillEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[104]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_1,
        "_ZN10FxSystem_c12AttachToBoneEP7CEntityi") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[105]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_2,
        "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[106]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_3,
        "_ZN10FxSystem_c11AddParticleEP11RwMatrixTagP5RwV3dfP11FxPrtMult_cfffh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[107]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_4,
        "_ZN10FxSystem_c10EnablePrimEih") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[108]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_5,
        "_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[109]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_6,
        "_ZN10FxSystem_c12SetOffsetPosEP5RwV3d") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[110]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_13_7,
        "_ZN10FxSystem_c12AddOffsetPosEP5RwV3d") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[111]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_0,
        "_ZN10FxSystem_c12SetConstTimeEhf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[112]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_1,
        "_ZN10FxSystem_c11SetRateMultEf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[113]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_2,
        "_ZN10FxSystem_c11SetTimeMultEf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[114]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_3,
        "_ZN10FxSystem_c9SetVelAddEP5RwV3d") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[115]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_4,
        "_ZN10FxSystem_c4InitEP12FxSystemBP_cP11RwMatrixTagS3_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[116]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_5,
        "_ZN10FxSystem_c4ExitEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[117]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_6,
        "_ZN10FxSystem_c9IsVisibleEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[118]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_14_7,
        "_ZN10FxSystem_c20GetBoundingSphereWldEP10FxSphere_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[119]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_0,
        "_ZN10FxSystem_c6UpdateEP8RwCameraf") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[120]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_1,
        "_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[121]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_2,
        "_ZN10FxSystem_c9DoFxAudioE7CVector") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[122]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_3,
        "_ZN10FxSystem_c16CopyParentMatrixEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[123]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_4,
        "_ZN10FxSystem_c13GetPlayStatusEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[124]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_5,
        "_ZN10FxSystem_c17SetLocalParticlesEh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[125]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_6,
        "_ZN10FxSystem_c15ForAllParticlesEPFvP10Particle_ciPPvES2_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[126]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_15_7,
        "_ZN10FxSystem_c19UpdateBoundingBoxCBEP10Particle_ciPPv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[127]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_0,
        "_ZN10FxSystem_c14GetBoundingBoxEP7FxBox_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[128]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_1,
        "_ZN10FxSystem_c20GetBoundingSphereLclEP10FxSphere_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[129]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_2,
        "_ZN10FxSystem_c17SetBoundingSphereEP10FxSphere_c") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[130]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_3,
        "_ZN10FxSystem_c19ResetBoundingSphereEv") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[131]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_4,
        "_ZN10FxSystem_c14SetZTestEnableEh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[132]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_5,
        "_ZN10FxSystem_c17SetMustCreatePrtsEh") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[133]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_6,
        "_Z8OpenFilePKcS0_") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[134]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_16_7,
        "_ZN11FxPrtMult_cC1Efffffff") {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[135]);
    g_glob.restore();
}

DT_TEST(fx_wave5, fx_w5_meth_17,
        "_ZN11FxPrtMult_cC2Efffffff",
        "_ZN11FxPrtMult_c5SetUpEfffffff") {
    if (!g_glob.init(c)) return;
    for (int k = 136; k < 138; ++k) runMeth(c, kMeth[k]);
    g_glob.restore();
}

// Diagnostik r9/r10 (tanpa simbol): Fx_c::Exit +
// FxManager::Exit, CreateInstance, AttachToBone crash;
// sisi BELUM TERBUKTI karena diag r9/r10 menjalankan kedua
// sisi (diperbaiki di runMeth r10). Fx_c::Exit kini diag
// sendiri: jalurnya DrainEntityFxList + ExitStaticSystems
// + FxManager::Exit, bukan identik manager saja.
DT_TEST(fx_wave5, fx_diag_fx_exit_orig) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[2], 0);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_fx_exit_rev) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[2], 1);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_manager_exit_orig) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[64], 0);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_manager_exit_rev) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[64], 1);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_create_instance_orig) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[37], 0);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_create_instance_rev) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[37], 1);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_attach_bone_orig) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[105], 0);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_attach_bone_rev) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[105], 1);
    g_glob.restore();
}
// R11: CreateInstance/AttachToBone rev-only crash, akar
// BELUM TERBUKTI (source rev cocok disasm orig di level
// callee). Varian 1 iterasi membedakan crash iterasi
// pertama vs korupsi state iterasi lanjutan.
DT_TEST(fx_wave5, fx_diag_create_instance_rev_1iter) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[37], 1, 1);
    g_glob.restore();
}
DT_TEST(fx_wave5, fx_diag_attach_bone_rev_1iter) {
    if (!g_glob.init(c)) return;
    runMeth(c, kMeth[105], 1, 1);
    g_glob.restore();
}
// R12 triage: AttachToBone rev crash root cause found in
// source (Handy.cpp declared RpSkinAtomicGetHAnimHierarchy
// with C++ linkage; the binary symbol is unmangled, so
// libdtrev linked a bare-ret stub and the hierarchy came
// back as the atomic pointer). CreateInstance rev crash
// has no such cause in source (operator new + FxPrim_c
// ctor + vtable store, all resolved): split its steps so
// logcat separates ctor/vtable-symbol/CreateInstance.
// R13 triage: root cause TERAMATI -- FxPrim_c is abstract,
// so clang emits only its C2 ctor (FxPrim.cpp object and the
// original binary both have C2 only, no C1), but rev
// CreateInstance placement-new'd it, referencing the
// nonexistent C1. That reference was not defined in the
// archive, so it was not rev_-renamed and gen_stubs.py
// supplied a zeroed .comm object stub; calling it jumped
// into BSS (sig11 in fx_w5_meth_4_5 + all three rev diag
// cases, orig diag passed). Fixed in FxEmitter.cpp:
// CreateInstance now calls C2 directly, exactly as the
// original at 0x43715C (PLT -> _ZN8FxPrim_cC2Ev). This diag
// therefore checks C2, not C1.
DT_TEST(fx_wave5, fx_diag_create_instance_rev_steps) {
    if (!g_glob.init(c)) return;
    auto stage = [](const char* s) {
        std::fprintf(stderr, "fxdiag create_instance step %s\n", s);
        std::fflush(stderr);
    };
    stage("vtable-symbol");
    c.check(c.revFn("_ZTV11FxEmitter_c") != nullptr,
            "rev FxEmitter_c vtable symbol");
    stage("fxprim-ctor-c2");
    if (void* f = c.revFn("_ZN8FxPrim_cC2Ev")) {
        alignas(16) unsigned char buf[0x20];
        std::memset(buf, 0xAB, sizeof buf);
        reinterpret_cast<void (*)(void*)>(f)(buf);
        c.check(get<void*>(buf, 0x08) == nullptr &&
                    get<void*>(buf, 0x10) == nullptr &&
                    buf[0x18] == 1,
                "rev FxPrim_c C2 fields");
    } else {
        c.check(false, "rev FxPrim_c C2 symbol");
    }
    stage("create-instance");
    runMeth(c, kMeth[37], 1, 1);
    stage("done");
    g_glob.restore();
}
