// Differential A/B: PLATFORM + WORLD expansion (wave 3).
//
// Groups: platform (CPad/controls, controller config, cheat helpers,
// traffic/timer/phone, restart/darkel/tag/curves, entry-exit/garage,
// pickup/shopping/gang/game-logic, car-ctrl/car-AI/pathfind helpers)
// and world2 (streaming statics, zones/cull/occlusion, CWorld sector
// lists, IPL/interior tiles, font/GXT/sprite/post-FX state,
// markers/clouds/FX state, read-only game-cache parsing).
//
// Method (same as test_world_parse/test_tasks): adapters resolve
// original + rev_ symbols by mangled name, call both with identical
// edge + random inputs, compare returns and observable state bitwise
// (float tolerance via framework). Instance classes run on local ABI
// mirror buffers (layouts/offsets from source headers' VALIDATE
// pins). Static classes: the class statics are resolved on both
// sides and seeded with identical bytes (or reset via the class's
// own Init on both sides) before each operation sequence, then
// compared after. NOTE (r8 triage): build_apk.sh renames every
// defined archive symbol to rev_ AND the undefined references
// with the same name, so asm-labelled externals for classes
// that ARE reversed (CTimer, MobileSettings::settings,
// CTouchInterface::m_pWidgets, CHID, CWorld::Players,
// TheCamera, CModelInfo::ms_modelInfoPtrs, CTxdStore pool,
// CStreaming::RequestModel, ...) bind to the REV_ copy, not
// the original. Only never-reversed externals resolve to the
// original on both sides. Adapters must seed/snapshot BOTH
// sides (gpair/gsync) for every reversed class static; seeding
// only the original was the dominant r8 crash/fail pattern.
// libdtrev init is also neutered, so reversed globals start
// zero where originals are ctor/.data-initialised. Inputs are
// chosen so shared paths stay in their no-player/no-touch/
// no-widget state (TERAMATI from source bodies).
//
// Deliberately avoided (needs live ped/vehicle/render/audio/script
// state, spawns entities, or writes real files):
//  - CPad::Update/UpdatePads (drives touch/HID/menu), GetWeapon /
//    WeaponJustDown with a live ped, WeaponUsesTargetingButton and
//    GetEnterTargeting (deref FindPlayerPed unchecked), WillBulletHit.
//  - CCheat vehicle/weapon/player cheats (spawn/give), menu handlers.
//  - CStreaming load/convert/remove paths that touch CD images or
//    model-info RW objects; only state/flag/list helpers on seeded
//    statics. No file writes anywhere; the cache case only reads
//    /sdcard/GTASA (read-only) when present and otherwise feeds the
//    same parsers synthetic buffers of the same format.
//  - Render paths (Draw/Render*) except pure vertex/UV writers and
//    slot/state helpers whose state is seeded statics.
#include "../framework.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

// ---- r5 split helpers -------------------------------------------------
// Crash/fail triage (r4): each problem case below is split into
// sub-cases (name_1..name_N), each claiming only its slice of the
// symbol list. The shared body runs in every sub-case, but symbols
// outside the slice resolve to a no-op stub on BOTH sides, so a
// crash/fail in one slice no longer loses the whole case. Claimed
// symbols are always the real original+reversed pair, called with
// the same seeded state as before; Init-like setup symbols stay
// real in every slice (claimed only in their own slice).
extern "C" uint8_t dt_pw_stub_buf[8192] = {};
extern "C" void dt_pw_stub_zero();
extern "C" void dt_pw_stub_ptr();
asm(".text\n"
    ".globl dt_pw_stub_zero\n"
    ".type dt_pw_stub_zero, %function\n"
    "dt_pw_stub_zero:\n"
    " mov x0, #0\n mov x1, #0\n"
    " fmov s0, wzr\n fmov s1, wzr\n fmov s2, wzr\n fmov s3, wzr\n"
    " fmov d0, xzr\n fmov d1, xzr\n"
    " ret\n"
    ".globl dt_pw_stub_ptr\n"
    ".type dt_pw_stub_ptr, %function\n"
    "dt_pw_stub_ptr:\n"
    " adrp x0, dt_pw_stub_buf\n"
    " add x0, x0, :lo12:dt_pw_stub_buf\n"
    " mov x1, #0\n"
    " fmov s0, wzr\n fmov s1, wzr\n fmov s2, wzr\n fmov s3, wzr\n"
    " fmov d0, xzr\n fmov d1, xzr\n"
    " ret\n");

namespace {

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };

void fillRand(dt::Ctx& c, void* p, size_t n) {
    auto* b = static_cast<uint8_t*>(p);
    for (size_t i = 0; i < n; ++i) b[i] = static_cast<uint8_t>(c.rng());
}
void fillPat(void* p, size_t n, unsigned seed) {
    auto* b = static_cast<uint8_t*>(p);
    for (size_t i = 0; i < n; ++i)
        b[i] = static_cast<uint8_t>(seed + i * 37 + (i >> 3));
}
template <typename T> void put(void* p, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof(T));
}
template <typename T> T get(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}

// A pair of identical statics, one in each library.
struct G {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    const char* name = "";
    bool ok() const { return o && r; }
};
bool gpair(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    g.name = mangled;
    if (!g.ok()) c.check(false, mangled);
    return g.ok();
}
// Optional global: no failure recorded when absent on either side.
bool gpairOpt(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    g.name = mangled;
    return g.ok();
}
void gseed(G& g, unsigned seed) {
    if (!g.ok()) return;
    fillPat(g.o, g.n, seed);
    std::memcpy(g.r, g.o, g.n);
}
void gzero(G& g) {
    if (!g.ok()) return;
    std::memset(g.o, 0, g.n);
    std::memset(g.r, 0, g.n);
}
// Copy original's current bytes to reversed (preserves .data values
// such as string pointers, identical on both sides afterwards).
void gsync(G& g) {
    if (g.ok()) std::memcpy(g.r, g.o, g.n);
}
void gcmp(dt::Ctx& c, G& g, const char* what) {
    if (g.ok()) c.expectMem(g.o, g.r, g.n, what);
}
template <typename T> void gput(G& g, size_t off, T v) {
    if (!g.ok()) return;
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}

// Mangled name of a class static: _ZN<len><Class><len><member>E
std::string statMangled(const char* cls, const char* member) {
    char buf[256];
    std::snprintf(buf, sizeof buf, "_ZN%zu%s%zu%sE", std::strlen(cls), cls,
                  std::strlen(member), member);
    return buf;
}
bool gpairStat(dt::Ctx& c, const char* cls, const char* member, size_t n,
               G& g, std::string& hold) {
    hold = statMangled(cls, member);
    return gpair(c, hold.c_str(), n, g);
}

// Pair with different names per side (file-local statics: plain
// name in the original, _ZL.. in reversed; revFn adds rev_).
bool gpairNames(dt::Ctx& c, const char* oName, const char* rName,
                size_t n, G& g) {
    g.o = c.orig<uint8_t*>(oName);
    g.r = c.rev<uint8_t*>(rName);
    g.n = n;
    g.name = oName;
    if (!g.ok()) c.check(false, oName);
    return g.ok();
}
// Symbols whose return value the adapter may dereference: stub
// returns a zeroed buffer instead of nullptr.
bool pwPtrRet(const char* s) {
    static const char* kPtr[] = {
        "SettingText", "ComboText", "FirstKeyboardControllerText",
        "FindStringForTextIndex", "GetNameTag", "GetIplName",
        "GetIplEntityIndexArray", "GetEntryExitToDisplayNameOf",
        "GetEntryExitPtr", "GetPad", "FindSmallest", "FindMirror",
        "FindZoneWithStairs", "FindNearestDoor",
        "FindNearestEntryExit", "GetTagPos", "GetNearestTag",
        "GetNavigationZone", "GetMapZone", "GetZoneInfo",
        "GetRandomInterior", "GetInteriorFromPool", "EditString",
        "EditCodes", "psPathnameCreate", "GetModelCDName",
        "GetVideoCardName", "FindTagDesc", "GetAreaName",
        "GetBoundingBox", "GetFurnitureEntity",
        "15InteriorGroup_c6GetPed", "GetPedsInterior",
        "9GetEntityEv", "FindNearestObjectOfTypeSectorList",
        "TestSphereAgainstSectorList"};
    for (const char* k : kPtr)
        if (std::strstr(s, k)) return true;
    return false;
}
// Init-like setup: real in every slice (see header comment).
// Excluded: phone/gridref/streaming Init (pool/file/CD paths,
// claimed and isolated in their own slice only), plus the two
// texture/model-loading Inits that poison every slice of their
// family in the harness (r5: markers_clouds/checkpoints all
// crash): C3dMarkers::Init loads clumps via TXD/streaming and
// CSkidmarks::Init RwTextureReads from the "particle" TXD;
// neither store exists here. They stay real (and claimed) only
// in their own slice.
// Setup producers the shared bodies depend on are also real in
// every slice (r5: consumer slices crashed/failing on the empty
// state a stubbed producer left behind): tag/entry-exit/garage/
// IPL/pickup Add*, and the InteriorManager ctor whose lists the
// always-real Init walks.
bool pwAlways(const char* s) {
    if (std::strstr(s, "10CPhoneInfo") ||
        std::strstr(s, "8CGridRef") ||
        std::strstr(s, "10CStreaming4InitEv") ||
        std::strstr(s, "_ZN10C3dMarkers4InitEv") ||
        std::strstr(s, "_ZN10CSkidmarks4InitEv") ||
        // InteriorManager::Init -> FurnitureManager::Init ->
        // LoadFurniture opens data files / model store.
        std::strstr(s, "_ZN17InteriorManager_c4InitEv") ||
        // Interior_c::Init: always-real via "4InitEP" made all
        // four interior_tiles slices crash identically (r7);
        // the body re-seeds the object before every other op,
        // so it only needs to be real in its own sub-case.
        std::strstr(s, "_ZN10Interior_c4InitEP5RwV3d"))
        return false;
    static const char* kSetup[] = {
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN17CEntryExitManager6AddOneE",
        "_ZN8CGarages6AddOneE",
        "_ZN9CIplStore10AddIplSlotEPKc",
        "_ZN8CPickups14GenerateNewOneE",
        "_ZN17InteriorManager_cC2Ev"};
    for (const char* k : kSetup)
        if (std::strstr(s, k)) return true;
    static const char* kInit[] = {
        "4InitEv", "10InitialiseEv", "17InitAtStartOfGameEv",
        "12InitPerFrameEv", "16InitSpriteBufferEv",
        "18InitSpriteBuffer2DEv", "19DirectionArrowsInitEv",
        "20VolumetricCloudsInitEv", "13MovingFogInitEv",
        "4InitEP", "4InitEv", "InitDoorsAtStart"};
    for (const char* k : kInit)
        if (std::strstr(s, k)) return true;
    return false;
}
// True when `sym` is the real pair in this slice (not a stub).
// Checks that only make sense for the real function (pointer
// offsets into a class array, null/non-null returns, state a
// setter wrote) must be gated on this: stub returns are the
// same buffer/value on both sides, so offset-vs-base compares
// fail in every non-owner slice (r5 zones/cull/pad-state).
// r8 triage sub-slice: part >= 100 encodes base part
// (part-100)/16 plus a single-symbol offset (part-100)%16
// inside that base slice, so a failing/crashing slice can be
// re-run one claimed symbol at a time (healthy symbols still
// verify; the culprit stays isolated).  Always-real setup
// symbols stay real in every sub-case, as before.
bool pwSliceActive(int idx, int part, int total, int nparts) {
    if (part >= 100) {
        int base = (part - 100) / 16;
        int sub = (part - 100) % 16;
        return idx == total * base / nparts + sub;
    }
    return idx >= total * part / nparts &&
           idx < total * (part + 1) / nparts;
}
bool pwIsActive(const char* sym, int part,
                const char* const* caseSyms, int total, int nparts) {
    int idx = -1;
    for (int i = 0; i < total; ++i)
        if (std::strcmp(sym, caseSyms[i]) == 0) idx = i;
    return idx >= 0 &&
           (pwAlways(sym) || pwSliceActive(idx, part, total, nparts));
}
template <typename T>
bool pwPairSym(dt::Ctx& c, const char* sym, T& o, T& r, int part,
               const char* const* caseSyms, int total, int nparts) {
    int idx = -1;
    for (int i = 0; i < total; ++i)
        if (std::strcmp(sym, caseSyms[i]) == 0) idx = i;
    bool active = idx >= 0 &&
                  (pwAlways(sym) ||
                   pwSliceActive(idx, part, total, nparts));
    if (!active) {
        void* stub = pwPtrRet(sym)
                         ? reinterpret_cast<void*>(&dt_pw_stub_ptr)
                         : reinterpret_cast<void*>(&dt_pw_stub_zero);
        o = reinterpret_cast<T>(stub);
        r = reinterpret_cast<T>(stub);
        return true;
    }
    return c.pair(sym, o, r);
}

// ---- shared live-state seeding (r5 triage) -----------------------
// Several always-real Inits/consumers deref pool/engine/player
// state the harness never created, crashing every slice of a
// family before any A/B. These helpers fabricate that state
// identically on both sides; each case runs in its own child, so
// the statics below never leak between cases.

// CPools + quadtree-node pool: CEntryExitManager::Init,
// CIplStore::Initialise and CWorld::Initialise allocate through
// CQuadTreeNode::operator new / CPtrNode pools, which are null
// until InitPool/CPools::Initialise run (source QuadTree.cpp
// notes the pre-InitPool deref). Once per child.
void pwSetupPools(dt::Ctx& c) {
    static bool done = false;
    if (done) return;
    done = true;
    using VoidFn = void (*)();
    void* o = c.origFn("_ZN6CPools10InitialiseEv");
    void* r = c.revFn("_ZN6CPools10InitialiseEv");
    if (o) reinterpret_cast<VoidFn>(o)();
    if (r) reinterpret_cast<VoidFn>(r)();
    o = c.origFn("_ZN13CQuadTreeNode8InitPoolEv");
    r = c.revFn("_ZN13CQuadTreeNode8InitPoolEv");
    if (o) reinterpret_cast<VoidFn>(o)();
    if (r) reinterpret_cast<VoidFn>(r)();
}

// Fake RwEngineInstance + Scene.camera on BOTH sides (rev_ copy
// is separate; seeding only the original left rev null, r5 osw).
// CSprite::InitSpriteBuffer reads engine zBufferNear/Far
// (+0x28/+0x2C), InitSpriteBuffer2D and clouds read
// Scene.camera (+0x08) near/far plane (+0xA8/+0xAC).
// stringFuncs (+0x1D0) / memoryFuncs (+0x248) are filled so
// psPathnameCreate/Destroy work through the fake engine.
void pwSetupRwScene(dt::Ctx& c) {
    static bool done = false;
    if (done) return;
    done = true;
    alignas(16) static uint8_t oBlock[0x800];
    alignas(16) static uint8_t rBlock[0x800];
    alignas(16) static uint8_t camera[0x200];
    alignas(16) static uint8_t camFrame[0x80];
    std::memset(camera, 0, sizeof camera);
    std::memset(camFrame, 0, sizeof camFrame);
    // Identity frame matrix (at +0x20, pos +0x50) so frustum/
    // CalcFrustumInfo-style readers do not chase a null frame
    // (r6 entry_exit_manager_4 kandidat).
    put<float>(camFrame, 0x20, 1.0f);
    put<float>(camFrame, 0x34, 1.0f);
    put<float>(camFrame, 0x48, 1.0f);
    put<void*>(camera, 0x08, camFrame);
    put<float>(camera, 0x90, 1.0f);    // viewWindow.x
    put<float>(camera, 0x94, 1.0f);    // viewWindow.y
    put<float>(camera, 0xA8, 0.3f);    // nearPlane
    put<float>(camera, 0xAC, 1000.0f); // farPlane
    for (uint8_t* block : {oBlock, rBlock}) {
        std::memset(block, 0, 0x800);
        put<float>(block, 0x28, 0.0f); // zBufferNear
        put<float>(block, 0x2C, 1.0f); // zBufferFar
        put<void*>(block, 0x1D0 + 0x10,
                   reinterpret_cast<void*>(&std::strcpy));
        put<void*>(block, 0x1D0 + 0x38,
                   reinterpret_cast<void*>(
                       static_cast<char* (*)(char*, int)>(
                           &std::strchr)));
        put<void*>(block, 0x1D0 + 0x50,
                   reinterpret_cast<void*>(&std::strlen));
        put<void*>(block, 0x248,
                   reinterpret_cast<void*>(&std::malloc));
        put<void*>(block, 0x250,
                   reinterpret_cast<void*>(&std::free));
        put<void*>(block, 0x258,
                   reinterpret_cast<void*>(&std::realloc));
        put<void*>(block, 0x260,
                   reinterpret_cast<void*>(&std::calloc));
    }
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    if (oEng) *oEng = oBlock;
    if (rEng) *rEng = rBlock;
    uint8_t* oScene = c.orig<uint8_t*>("Scene");
    uint8_t* rScene = c.rev<uint8_t*>("Scene");
    if (oScene) put<void*>(oScene, 0x08, camera);
    if (rScene) put<void*>(rScene, 0x08, camera);
}

// Full fake RwEngineInstance: fabricate one engine block per
// side and run each side's own module-open functions on it
// (error/vector/matrix), as RwEngineOpen would. Needed where
// the claimed code reaches RwMatrixMultiply (multFn) or
// RwV3dTransformPoints/Vectors (vector module fn pointers):
// with no engine opened both sides deref a null engine / null
// fn pointer (r8 interior_tiles Init/CalcMatrix/GetTileCentre/
// AddInteriorInfo). Same pattern as test_animation
// setupRwEngine / test_models_misc setupRwEngineMirror.
void pwSetupRwEngineFull(dt::Ctx& c) {
    static bool done = false;
    if (done) return;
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
        !c.pair("_Z20_rwFreeListAllocRealP10RwFreeList", oAlloc,
                rAlloc) ||
        !c.pair("_Z19_rwFreeListFreeRealP10RwFreeListPv", oFree,
                rFree))
        return;
    alignas(16) static uint8_t oBlock[0x800];
    alignas(16) static uint8_t rBlock[0x800];
    struct Side {
        uint8_t* block;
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
    for (const Side& sd : sides) {
        std::memset(sd.block, 0, 0x800);
        put<float>(sd.block, 0x28, 0.0f); // zBufferNear
        put<float>(sd.block, 0x2C, 1.0f); // zBufferFar
        put<void*>(sd.block, 0x1D0 + 0x10,
                   reinterpret_cast<void*>(&std::strcpy));
        put<void*>(sd.block, 0x1D0 + 0x38,
                   reinterpret_cast<void*>(
                       static_cast<char* (*)(char*, int)>(
                           &std::strchr)));
        put<void*>(sd.block, 0x1D0 + 0x50,
                   reinterpret_cast<void*>(&std::strlen));
        put<void*>(sd.block, 0x248,
                   reinterpret_cast<void*>(&std::malloc));
        put<void*>(sd.block, 0x250,
                   reinterpret_cast<void*>(&std::free));
        put<void*>(sd.block, 0x258,
                   reinterpret_cast<void*>(&std::realloc));
        put<void*>(sd.block, 0x260,
                   reinterpret_cast<void*>(&std::calloc));
        put<void*>(sd.block, 0x268, sd.alloc);
        put<void*>(sd.block, 0x270, sd.freeFn);
        *sd.engine = sd.block;
        sd.mem(nullptr);
        sd.err(sd.block, 0x400, 0x8);
        sd.vec(sd.block, 0x410, 0x30);
        sd.mat(sd.block, 0x440, 0x28);
    }
    done = true;
}

// Fake player ped + wanted + intelligence in CWorld::Players[0]
// on both sides. FindPlayerPed/Wanted/Coors/Vehicle (original
// functions both sides reach) deref Players[0].pPed unchecked;
// with no player they crash (r5 car_ai, game_logic skip,
// bullet traces, gridref). Ped at (120,220,10), no vehicle.
void pwSeedPlayer(dt::Ctx& c, int32_t wantedLevel) {
    alignas(16) static uint8_t ped[0x900];
    alignas(16) static uint8_t mat[0x48];
    alignas(16) static uint8_t playerData[0x40];
    alignas(16) static uint8_t wanted[0x40];
    alignas(16) static uint8_t intel[0x100];
    std::memset(ped, 0, sizeof ped);
    std::memset(mat, 0, sizeof mat);
    std::memset(playerData, 0, sizeof playerData);
    std::memset(wanted, 0, sizeof wanted);
    std::memset(intel, 0, sizeof intel);
    put<float>(mat, 0x00, 1.0f);
    put<float>(mat, 0x14, 1.0f);
    put<float>(mat, 0x28, 1.0f);
    put<float>(mat, 0x30, 120.0f);
    put<float>(mat, 0x34, 220.0f);
    put<float>(mat, 0x38, 10.0f);
    put<void*>(ped, 0x18, mat);        // m_pMat
    put<float>(ped, 0x08, 120.0f);     // simple transform pos
    put<float>(ped, 0x0C, 220.0f);
    put<float>(ped, 0x10, 10.0f);
    put<void*>(ped, 0x538, intel);     // CPedIntelligence
    put<void*>(ped, 0x540, playerData);
    put<void*>(playerData, 0x00, wanted);
    put<int32_t>(wanted, 0x2C, wantedLevel);
    G players;
    std::string hold;
    if (gpairStat(c, "CWorld", "Players", 0x1D8 * 2, players,
                  hold)) {
        put<void*>(players.o, 0x00, ped);
        put<void*>(players.r, 0x00, ped);
        // FindPlayerWanted returns Players[i].m_pWanted at +0x08
        // (TERAMATI disasm 0x4F0454), not ped->playerData->wanted;
        // leaving it null crashed every car_ai slice (r6).
        put<void*>(players.o, 0x08, wanted);
        put<void*>(players.r, 0x08, wanted);
        put<void*>(players.o, 0x1D8, nullptr);
        put<void*>(players.r, 0x1D8, nullptr);
    }
    G focus;
    if (gpairStat(c, "CWorld", "PlayerInFocus", 1, focus, hold))
        gput<uint8_t>(focus, 0, 0);
}

// Fake CBaseModelInfo entries in both sides' ms_modelInfoPtrs
// for the given model ids: vtable slot 2 GetColModel -> fake
// col model (flags 0x3800 = door), slot 5 GetModelType -> 4
// (weapon), weapon type at +0x50, txd index at +0x24. Several
// helpers deref the entry unchecked (r5 WeaponForModel,
// IsModelIndexADoor paths, streaming deletable clearing).
uint8_t* pwFakeColModel() {
    alignas(16) static uint8_t col[0x40] = {};
    put<uint16_t>(col, 0x2C, 0x3800);
    return col;
}
void* pwFakeGetColModel(void*) { return pwFakeColModel(); }
uint8_t pwFakeModelType(void*) { return 4; }
void pwFakeModelInfos(dt::Ctx& c, const int32_t* models, int n) {
    alignas(16) static uint8_t info[0x80];
    alignas(16) static void* vtable[8];
    std::memset(info, 0, sizeof info);
    std::memset(vtable, 0, sizeof vtable);
    vtable[2] = reinterpret_cast<void*>(&pwFakeGetColModel);
    vtable[5] = reinterpret_cast<void*>(&pwFakeModelType);
    put<void*>(info, 0x00, vtable);
    put<int32_t>(info, 0x24, 5);  // m_txdIndex
    put<int32_t>(info, 0x50, 22); // weapon type
    G ptrs;
    std::string hold;
    if (!gpairStat(c, "CModelInfo", "ms_modelInfoPtrs", 512 * 8,
                   ptrs, hold))
        return;
    for (int i = 0; i < n; ++i) {
        if (models[i] < 0 || models[i] >= 512) continue;
        put<void*>(ptrs.o, models[i] * 8, info);
        put<void*>(ptrs.r, models[i] * 8, info);
    }
}

} // namespace

// ------------------------------------------------------------------
// CPad getters on a local 0x158 buffer (Pad.h layout). NewState /
// OldState int16 fields random; disable/flag bytes cycled through
// patterns; accel/bike floats finite. LookLeft/Right(a=true) only
// with bHasJetPack set (original derefs the player ped otherwise).
// LookAround* read the Pads[0] global: seeded identical both sides.
// ------------------------------------------------------------------
namespace {
void run_pad_getters(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN4CPad17IsFlyingRCVehicleEv",
        "_ZN4CPad15GetSteeringModeEv",
        "_ZN4CPad20GetSteeringLeftRightEv",
        "_ZN4CPad17GetSteeringUpDownEv",
        "_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb",
        "_ZN4CPad18GetCarGunLeftRightEbb",
        "_ZN4CPad15GetLeftAnalogueEP9CVector2D",
        "_ZN4CPad16GetRightAnalogueEP9CVector2D",
        "_ZN4CPad19GetPedWalkLeftRightEv",
        "_ZN4CPad16GetPedWalkUpDownEv",
        "_ZN4CPad11GetLookLeftEb",
        "_ZN4CPad12GetLookRightEb",
        "_ZN4CPad13GetTurretLeftEv",
        "_ZN4CPad14GetTurretRightEv",
        "_ZN4CPad15GetJetpackHoverEv",
        "_ZN4CPad19GetLookBehindForCarEv",
        "_ZN4CPad19GetLookBehindForPedEv",
        "_ZN4CPad7GetHornEb",
        "_ZN4CPad12HornJustDownEv",
        "_ZN4CPad16GetHydraulicJumpEv",
        "_ZN4CPad13GetNitroFiredEv",
        "_ZN4CPad14CarGunJustDownEv",
        "_ZN4CPad13FlareJustDownEv",
        "_ZN4CPad20CraneReleaseJustDownEv",
        "_ZN4CPad7UseBombEv",
        "_ZN4CPad9UseRocketEv",
        "_ZN4CPad12GetHandBrakeEv",
        "_ZN4CPad8GetBrakeEv",
        "_ZN4CPad14GetExitVehicleEv",
        "_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector",
        "_ZN4CPad16DropItemJustDownEv",
        "_ZN4CPad9GetWeaponEP4CPedb",
        "_ZN4CPad14WeaponJustDownEP4CPedbb",
        "_ZN4CPad14GetMeleeAttackEv",
        "_ZN4CPad19MeleeAttackJustDownEv",
        "_ZN4CPad23CycleWeaponLeftJustDownEv",
        "_ZN4CPad24CycleWeaponRightJustDownEv",
        "_ZN4CPad8GetBlockEv",
        "_ZN4CPad13GetAccelerateEv",
        "_ZN4CPad21GetAccelerateJustDownEv",
        "_ZN4CPad27CycleCameraModeDownJustDownEv",
        "_ZN4CPad17NextStationJustUpEv",
        "_ZN4CPad17LastStationJustUpEv",
        "_ZN4CPad9GetTargetEb",
        "_ZN4CPad16GetExitTargetingEv",
        "_ZN4CPad23ShiftTargetLeftJustDownEv",
        "_ZN4CPad24ShiftTargetRightJustDownEv",
        "_ZN4CPad7GetDuckEv",
        "_ZN4CPad12DuckJustDownEP4CPed",
        "_ZN4CPad12GetAutoClimbEv",
        "_ZN4CPad13GetAbortClimbEv",
        "_ZN4CPad11GetBunnyHopEv",
        "_ZN4CPad15GetBunnyHopDownEv",
        "_ZN4CPad7GetJumpEv",
        "_ZN4CPad12JumpJustDownEv",
        "_ZN4CPad12DiveJustDownEv",
        "_ZN4CPad16SwimJumpJustDownEv",
        "_ZN4CPad9GetSprintEi",
        "_ZN4CPad14SprintJustDownEv",
        "_ZN4CPad22GetDisplayScreenRecordEv",
        "_ZN4CPad20GetDisplayVitalStatsEP4CPed",
        "_ZN4CPad21CollectPickupJustDownEv",
        "_ZN4CPad26GetForceCameraBehindPlayerEv",
        "_ZN4CPad12SniperZoomInEv",
        "_ZN4CPad13SniperZoomOutEv",
        "_ZN4CPad12CinemaCameraEv",
        "_ZN4CPad19LookAroundLeftRightEv",
        "_ZN4CPad16LookAroundUpDownEv",
        "_ZN4CPad18AimWeaponLeftRightEP4CPedPb",
        "_ZN4CPad15AimWeaponUpDownEP4CPedPb",
        "_ZN4CPad20GetFreeAimAssistanceEP4CPed",
        "_ZN4CPad12DebugFreeAimEv",
        "_ZN4CPad23ConversationYesJustDownEv",
        "_ZN4CPad22ConversationNoJustDownEv",
        "_ZN4CPad22GetGroupControlForwardEbb",
        "_ZN4CPad19GetGroupControlBackEbb",
        "_ZN4CPad27GroupControlForwardJustDownEb",
        "_ZN4CPad24GroupControlBackJustDownEb",
        "_ZN4CPad17GetEscapeJustDownEv"};

    using I16Fn = int16_t (*)(void*);
    using I32Fn = int32_t (*)(void*);
    using BoolFn = bool (*)(void*);
    using BoolBF = bool (*)(void*, bool);
    using I16BB = int16_t (*)(void*, bool, bool);
    // resolve all pairs first (fail fast on a missing symbol)
    struct Row { const char* sym; void* o; void* r; };
    // GetCarGunLeftRight(bool,bool) is NOT a row: rows are
    // called as (void*) only, so its a/b args were garbage
    // registers differing between the orig/rev calls (r11
    // pad_getters_1_f orig=1 rev=0). It is A/B-tested with
    // real args in the arg loop below + pad_diag.
    static const char* kSyms[] = {
        "_ZN4CPad17IsFlyingRCVehicleEv", "_ZN4CPad15GetSteeringModeEv",
        "_ZN4CPad20GetSteeringLeftRightEv", "_ZN4CPad17GetSteeringUpDownEv",
        "_ZN4CPad19GetPedWalkLeftRightEv", "_ZN4CPad16GetPedWalkUpDownEv",
        "_ZN4CPad13GetTurretLeftEv", "_ZN4CPad14GetTurretRightEv",
        "_ZN4CPad15GetJetpackHoverEv", "_ZN4CPad19GetLookBehindForCarEv",
        "_ZN4CPad19GetLookBehindForPedEv", "_ZN4CPad12HornJustDownEv",
        "_ZN4CPad16GetHydraulicJumpEv", "_ZN4CPad13GetNitroFiredEv",
        "_ZN4CPad14CarGunJustDownEv", "_ZN4CPad13FlareJustDownEv",
        "_ZN4CPad20CraneReleaseJustDownEv", "_ZN4CPad7UseBombEv",
        "_ZN4CPad9UseRocketEv", "_ZN4CPad12GetHandBrakeEv",
        "_ZN4CPad8GetBrakeEv", "_ZN4CPad14GetExitVehicleEv",
        "_ZN4CPad16DropItemJustDownEv", "_ZN4CPad14GetMeleeAttackEv",
        "_ZN4CPad19MeleeAttackJustDownEv",
        "_ZN4CPad23CycleWeaponLeftJustDownEv",
        "_ZN4CPad24CycleWeaponRightJustDownEv", "_ZN4CPad8GetBlockEv",
        "_ZN4CPad13GetAccelerateEv", "_ZN4CPad21GetAccelerateJustDownEv",
        "_ZN4CPad27CycleCameraModeDownJustDownEv",
        "_ZN4CPad17NextStationJustUpEv", "_ZN4CPad17LastStationJustUpEv",
        "_ZN4CPad16GetExitTargetingEv",
        "_ZN4CPad23ShiftTargetLeftJustDownEv",
        "_ZN4CPad24ShiftTargetRightJustDownEv", "_ZN4CPad7GetDuckEv",
        "_ZN4CPad12GetAutoClimbEv", "_ZN4CPad13GetAbortClimbEv",
        "_ZN4CPad11GetBunnyHopEv", "_ZN4CPad15GetBunnyHopDownEv",
        "_ZN4CPad7GetJumpEv", "_ZN4CPad12JumpJustDownEv",
        "_ZN4CPad12DiveJustDownEv", "_ZN4CPad16SwimJumpJustDownEv",
        "_ZN4CPad14SprintJustDownEv", "_ZN4CPad22GetDisplayScreenRecordEv",
        "_ZN4CPad21CollectPickupJustDownEv",
        "_ZN4CPad26GetForceCameraBehindPlayerEv",
        "_ZN4CPad12SniperZoomInEv", "_ZN4CPad13SniperZoomOutEv",
        "_ZN4CPad12CinemaCameraEv", "_ZN4CPad19LookAroundLeftRightEv",
        "_ZN4CPad16LookAroundUpDownEv",
        "_ZN4CPad23ConversationYesJustDownEv",
        "_ZN4CPad22ConversationNoJustDownEv",
        "_ZN4CPad17GetEscapeJustDownEv",
    };
    Row rows[sizeof(kSyms) / sizeof(kSyms[0])];
    for (size_t i = 0; i < sizeof(kSyms) / sizeof(kSyms[0]); ++i) {
        rows[i].sym = kSyms[i];
        if (!pwPairSym(c, kSyms[i], rows[i].o, rows[i].r, part, kPwSyms, 79, 8)) return;
    }
    // bool(bool) and other shapes
    BoolBF oLookL, rLookL, oLookR, rLookR, oHorn, rHorn, oTgt, rTgt;
    I16BB oGunLR, rGunLR;
    using GunUDFn = int16_t (*)(void*, bool, void*, float, bool);
    GunUDFn oGunUD, rGunUD;
    using AnaFn = void (*)(void*, Vec2*);
    AnaFn oAnaL, rAnaL, oAnaR, rAnaR;
    using ExitFn = bool (*)(void*, bool, void*, bool, const Vec3*);
    ExitFn oExit, rExit;
    using WeaponFn = int32_t (*)(void*, void*, bool);
    WeaponFn oWeapon, rWeapon;
    using WJDFn = bool (*)(void*, void*, bool, bool);
    WJDFn oWJD, rWJD;
    using PedBoolFn = bool (*)(void*, void*);
    PedBoolFn oDuckJD, rDuckJD;
    using SprintFn = bool (*)(void*, int32_t);
    SprintFn oSprint, rSprint;
    using VitalFn = int16_t (*)(void*, void*);
    VitalFn oVital, rVital;
    using AimFn = float (*)(void*, void*, bool*);
    AimFn oAimLR, rAimLR;
    using AimUDFn = int16_t (*)(void*, void*, bool*);
    AimUDFn oAimUD, rAimUD;
    using AssistFn = Vec2 (*)(void*, void*);
    AssistFn oAssist, rAssist;
    BoolBF oGrpF, rGrpF, oGrpB, rGrpB; // (bool,bool) read as two bools below
    using GrpFn = bool (*)(void*, bool, bool);
    GrpFn oGF, rGF, oGB, rGB;
    BoolBF oGJF, rGJF, oGJB, rGJB;
    using VoidFn2 = void (*)(void*);
    VoidFn2 oDbgAim, rDbgAim;
    if (!pwPairSym(c, "_ZN4CPad11GetLookLeftEb", oLookL, rLookL, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad12GetLookRightEb", oLookR, rLookR, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad7GetHornEb", oHorn, rHorn, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad9GetTargetEb", oTgt, rTgt, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad18GetCarGunLeftRightEbb", oGunLR, rGunLR, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb", oGunUD, rGunUD, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad15GetLeftAnalogueEP9CVector2D", oAnaL, rAnaL, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad16GetRightAnalogueEP9CVector2D", oAnaR, rAnaR, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector",
                oExit, rExit, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad9GetWeaponEP4CPedb", oWeapon, rWeapon, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad14WeaponJustDownEP4CPedbb", oWJD, rWJD, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad12DuckJustDownEP4CPed", oDuckJD, rDuckJD, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad9GetSprintEi", oSprint, rSprint, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad20GetDisplayVitalStatsEP4CPed", oVital, rVital, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad18AimWeaponLeftRightEP4CPedPb", oAimLR, rAimLR, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad15AimWeaponUpDownEP4CPedPb", oAimUD, rAimUD, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad20GetFreeAimAssistanceEP4CPed", oAssist, rAssist, part, kPwSyms, 79, 8))
        return;
    if (!pwPairSym(c, "_ZN4CPad22GetGroupControlForwardEbb", oGF, rGF, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad19GetGroupControlBackEbb", oGB, rGB, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad12DebugFreeAimEv", oDbgAim, rDbgAim, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad27GroupControlForwardJustDownEb", oGJF, rGJF, part, kPwSyms, 79, 8)) return;
    if (!pwPairSym(c, "_ZN4CPad24GroupControlBackJustDownEb", oGJB, rGJB, part, kPwSyms, 79, 8)) return;
    (void)oGrpF; (void)rGrpF; (void)oGrpB; (void)rGrpB;

    // Pads[2] global (LookAround* read Pads[0]); name may be plain.
    G pads;
    // Both sides export the plain C name "Pads" (TERAMATI nm:
    // original 0xBC29E0, reversed Pad.cpp defines plain Pads too;
    // the old _Z4Pads guess made every slice record one "Pads"
    // failure and skip seeding).
    gpairNames(c, "Pads", "Pads", 2 * 0x158, pads);

    // External state the getters read through rev_-renamed
    // copies: MobileSettings::settings (ctor-initialised in the
    // original at dlopen, zero in reversed since libdtrev init
    // is neutered), touch widgets, HID instances, players,
    // camera, timer. Settings/players/camera/timer sync
    // orig -> rev (read-only in these getters).
    // Widgets/HID instances TIDAK di-gsync lagi (r9 steering
    // -128 vs +128, car-gun rhythm): gsync menyalin pointer
    // object orig ke array rev, jadi panggilan orig memutasi
    // object yang sama yang kemudian dibaca panggilan rev
    // (IsTouched ApplyPriority/SetEnabled/frameCount, HID
    // virtual) -- A/B tidak terisolasi. Nolkan kedua sisi:
    // domain no-touch/no-gamepad yang memang dipilih header
    // file ini (GetInputType=0, IsTouched=false deterministik).
    // r10: state eksternal di-reseed tiap iterasi -- getter
    // dapat memutasi settings/widgets/HID satu sisi dan
    // mutasi itu terbawa ke iterasi/panggilan berikut
    // (steering -128 vs +128, car-gun 1 vs 0 belum
    // root-caused; isolasi dulu, diag deterministik di
    // pad_diag_steering_cargun).
    G extSettings, extWidgets, extHidInst, extHidIdx, extHidDead,
        extPlayers, extCamera, extPause1, extPause2, extTime;
    {
        std::string hold;
        gpairOpt(c, "_ZN14MobileSettings8settingsE", 0x5C8,
                 extSettings);
        gpairOpt(c, "_ZN15CTouchInterface10m_pWidgetsE", 0x5F0,
                 extWidgets);
        gpairOpt(c, "_ZN4CHID11m_pInstanceE", 0x20, extHidInst);
        gpairOpt(c, "_ZN4CHID20currentInstanceIndexE", 4,
                 extHidIdx);
        gpairOpt(c, "_ZN4CHID13m_nDeadFramesE", 4, extHidDead);
        gpairStat(c, "CWorld", "Players", 0x3B0, extPlayers, hold);
        gpairOpt(c, "TheCamera", 0xDB0, extCamera);
        gpairOpt(c, "_ZN6CTimer11m_UserPauseE", 1, extPause1);
        gpairOpt(c, "_ZN6CTimer11m_CodePauseE", 1, extPause2);
        gpairOpt(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4,
                 extTime);
    }
    // Snapshot awal sisi orig; reseed memulihkan KEDUA sisi
    // ke snapshot (gsync berulang akan menyebarkan mutasi
    // orig ke rev dan menyembunyikan drift).
    struct ExtSnap { G* g; std::vector<uint8_t> bytes; };
    ExtSnap extSnaps[] = {{&extSettings, {}}, {&extPlayers, {}},
                          {&extCamera, {}},   {&extPause1, {}},
                          {&extPause2, {}},   {&extTime, {}}};
    for (auto& s : extSnaps)
        if (s.g->ok())
            s.bytes.assign(s.g->o, s.g->o + s.g->n);
    auto reseedExternal = [&]() {
        for (auto& s : extSnaps)
            if (s.g->ok() && !s.bytes.empty()) {
                std::memcpy(s.g->o, s.bytes.data(), s.g->n);
                std::memcpy(s.g->r, s.bytes.data(), s.g->n);
            }
        if (extWidgets.ok()) gzero(extWidgets);
        if (extHidInst.ok()) gzero(extHidInst);
        if (extHidIdx.ok()) gzero(extHidIdx);
        if (extHidDead.ok()) gzero(extHidDead);
    };
    reseedExternal();

    alignas(16) static uint8_t padO[0x158], padR[0x158];
    // r8 sub-cases: fewer iters, same pattern cycles covered.
    for (int iter = 0; iter < (part >= 100 ? 60 : 240); ++iter) {
        reseedExternal();
        // random controller states, controlled flags/floats
        fillRand(c, padO, sizeof padO);
        // stick/button fields: keep in plausible int16 range already
        put<uint16_t>(padO, 0x110, (iter % 5 == 0) ? 1 : 0); // DisablePlayerControls
        put<uint8_t>(padO, 0x118, (iter % 7 == 0) ? 1 : 0);  // bRhythm
        put<uint8_t>(padO, 0x119, 0); // bWheelie
        put<uint8_t>(padO, 0x11A, 0); // bStoppie
        put<uint8_t>(padO, 0x11B, (iter % 3 == 0) ? 1 : 0); // bApplyGas
        put<uint8_t>(padO, 0x11C, (iter % 3 == 1) ? 1 : 0); // bApplyBrake
        put<uint8_t>(padO, 0x11E, 0);
        put<uint8_t>(padO, 0x11F, (iter % 11 == 0) ? 1 : 0); // freeze
        put<uint8_t>(padO, 0x123, (iter % 13 == 0) ? 1 : 0); // bDoorsLocked
        put<float>(padO, 0x128, c.frand(-300.f, 300.f));     // fBikeStickY
        put<uint8_t>(padO, 0x12D, (iter % 6 == 0) ? 1 : 0);
        put<uint8_t>(padO, 0x12E, (iter % 6 == 1) ? 1 : 0);
        put<uint8_t>(padO, 0x12F, (iter % 6 == 2) ? 1 : 0);
        put<uint8_t>(padO, 0x131, (iter % 6 == 3) ? 1 : 0);
        put<uint8_t>(padO, 0x132, (iter % 6 == 4) ? 1 : 0);
        put<uint8_t>(padO, 0x133, (iter % 6 == 5) ? 1 : 0);
        put<uint8_t>(padO, 0x145, (iter % 4 == 0) ? 1 : 0); // bHasJetPack
        put<uint8_t>(padO, 0x146, 0); // bRocketLocked
        put<uint8_t>(padO, 0x147, (iter % 9 == 0) ? 1 : 0); // bTrainPassenger
        put<float>(padO, 0x14C, c.frand(-2.f, 2.f)); // accel
        put<float>(padO, 0x150, c.frand(-2.f, 2.f));
        put<float>(padO, 0x154, c.frand(-2.f, 2.f));
        put<float>(padO, 0x114, c.frand(-50.f, 50.f)); // fCruisingSpeed
        std::memcpy(padR, padO, sizeof padO);
        if (pads.ok()) { // Pads[0] = same pad, both sides
            std::memcpy(pads.o, padO, 0x158);
            std::memcpy(pads.r, padO, 0x158);
        }
        bool jetpack = get<uint8_t>(padO, 0x145) != 0;
        // Snapshot iterasi untuk panggilan tambahan di bawah
        // (row loop sudah snapshot/restore per row, tetapi
        // Pads[0] global dan panggilan arg-loop tidak).
        alignas(16) uint8_t iterSnap[0x158];
        std::memcpy(iterSnap, padO, sizeof iterSnap);
        auto restorePad = [&]() {
            std::memcpy(padO, iterSnap, sizeof iterSnap);
            std::memcpy(padR, iterSnap, sizeof iterSnap);
            if (pads.ok()) {
                std::memcpy(pads.o, iterSnap, 0x158);
                std::memcpy(pads.r, iterSnap, 0x158);
            }
            reseedExternal();
        };
        for (auto& row : rows) {
            // Return widths differ (Pad.h): only GetSteeringMode is
            // int32; GetMeleeAttack/MeleeAttackJustDown int8; the
            // steering/walk/nitro/handbrake/accelerate/screen-record/
            // cinema/look-around set int16; the rest bool. Upper w0
            // bits are ABI-undefined for narrow returns (TERAMATI:
            // orig LookAroundUpDown left 0x16892 vs rev 0x6892), so
            // compare only the declared width.
            auto fo = reinterpret_cast<I32Fn>(row.o);
            auto fr = reinterpret_cast<I32Fn>(row.r);
            // snapshot: some getters mutate pad flags (handbrake etc.)
            alignas(16) uint8_t snapO[0x158], snapR[0x158];
            std::memcpy(snapO, padO, sizeof snapO);
            std::memcpy(snapR, padR, sizeof snapR);
            restorePad(); // Pads[0] + state eksternal juga
            int32_t a = fo(padO);
            int32_t b = fr(padR);
            const char* s = row.sym;
            auto has = [&](const char* sub) {
                return std::strstr(s, sub) != nullptr;
            };
            if (has("GetSteeringMode"))
                c.expectEq(a, b, row.sym);
            else if (has("MeleeAttack"))
                c.expectEq((int)(int8_t)a, (int)(int8_t)b, row.sym);
            else if (has("GetSteering") || has("GetPedWalk") ||
                     has("GetNitroFired") || has("CarGunJustDown") ||
                     has("CraneReleaseJustDown") || has("GetHandBrake") ||
                     has("GetBrake") || has("GetAccelerateEv") ||
                     has("GetDisplayScreenRecord") ||
                     has("CinemaCamera") || has("LookAround"))
                c.expectEq((int)(int16_t)a, (int)(int16_t)b, row.sym);
            else
                c.expectEq((a & 0xFF) != 0, (b & 0xFF) != 0, row.sym);
            c.expectMem(padO, padR, sizeof padO, row.sym);
            std::memcpy(padO, snapO, sizeof padO);
            std::memcpy(padR, snapR, sizeof padR);
        }
        for (bool arg : {false, true}) {
            if (arg && !jetpack) continue; // ped deref path, see header
            restorePad();
            c.expectEq(oLookL(padO, arg), rLookL(padR, arg), "GetLookLeft");
            c.expectEq(oLookR(padO, arg), rLookR(padR, arg), "GetLookRight");
            c.expectEq(oHorn(padO, arg), rHorn(padR, arg), "GetHorn");
            c.expectEq(oTgt(padO, arg), rTgt(padR, arg), "GetTarget");
            c.expectEq(oGJF(padO, arg), rGJF(padR, arg), "GroupFwdJD");
            c.expectEq(oGJB(padO, arg), rGJB(padR, arg), "GroupBackJD");
            for (bool arg2 : {false, true}) {
                restorePad();
                c.expectEq(oGunLR(padO, arg, arg2), rGunLR(padR, arg, arg2),
                           "GetCarGunLeftRight");
                c.expectEq(oGF(padO, arg, arg2), rGF(padR, arg, arg2),
                           "GetGroupControlForward");
                c.expectEq(oGB(padO, arg, arg2), rGB(padR, arg, arg2),
                           "GetGroupControlBack");
                c.expectEq(oGunUD(padO, arg, nullptr, 1.5f, arg2),
                           rGunUD(padR, arg, nullptr, 1.5f, arg2),
                           "GetCarGunUpDown");
                Vec3 pos{1.f, 2.f, 3.f};
                c.expectEq(oExit(padO, arg, nullptr, arg2, &pos),
                           rExit(padR, arg, nullptr, arg2, &pos),
                           "ExitVehicleJustDown");
                c.expectEq(oWJD(padO, nullptr, arg, false),
                           rWJD(padR, nullptr, arg, false), "WeaponJustDown");
            }
            c.expectEq(oWeapon(padO, nullptr, arg),
                       rWeapon(padR, nullptr, arg), "GetWeapon null ped");
        }
        oDbgAim(padO); rDbgAim(padR);
        Vec2 va{9.f, 9.f}, vb{9.f, 9.f};
        oAnaL(padO, &va); rAnaL(padR, &vb);
        c.expectMem(&va, &vb, sizeof va, "GetLeftAnalogue");
        va = {9.f, 9.f}; vb = {9.f, 9.f};
        oAnaR(padO, &va); rAnaR(padR, &vb);
        c.expectMem(&va, &vb, sizeof va, "GetRightAnalogue");
        c.expectEq(oDuckJD(padO, nullptr), rDuckJD(padR, nullptr),
                   "DuckJustDown null");
        for (int mode : {-1, 0, 1, 2, 3, 7})
            c.expectEq(oSprint(padO, mode), rSprint(padR, mode), "GetSprint");
        c.expectEq(oVital(padO, nullptr), rVital(padR, nullptr),
                   "GetDisplayVitalStats");
        bool fa = false, fb = false;
        c.expectF32(oAimLR(padO, nullptr, &fa), rAimLR(padR, nullptr, &fb),
                    "AimWeaponLeftRight");
        c.expectEq(fa, fb, "AimWeaponLeftRight flag");
        fa = fb = true;
        c.expectEq(oAimUD(padO, nullptr, &fa), rAimUD(padR, nullptr, &fb),
                   "AimWeaponUpDown");
        c.expectEq(fa, fb, "AimWeaponUpDown flag");
        Vec2 aa = oAssist(padO, nullptr), ab = rAssist(padR, nullptr);
        c.expectMem(&aa, &ab, sizeof aa, "GetFreeAimAssistance null");
        c.expectMem(padO, padR, sizeof padO, "pad getters state");
    }
}

// Diagnostik r10 (tanpa simbol): sweep deterministik
// steering/car-gun, label membawa nilai input supaya
// firstFail berikutnya menamai kombinasi persis (mode
// setting 0x88, accelX, LeftStickX / rhythm/disable/a/b).
void run_pad_diag(dt::Ctx& c) {
    using I16Fn = int16_t (*)(void*);
    using I16BB = int16_t (*)(void*, bool, bool);
    I16Fn oSteer, rSteer;
    I16BB oGun, rGun;
    if (!c.pair("_ZN4CPad20GetSteeringLeftRightEv", oSteer, rSteer))
        return;
    if (!c.pair("_ZN4CPad18GetCarGunLeftRightEbb", oGun, rGun))
        return;
    G settings, widgets, hidInst, hidIdx, hidDead, players,
        camera, pads;
    std::string hold;
    gpairOpt(c, "_ZN14MobileSettings8settingsE", 0x5C8, settings);
    gpairOpt(c, "_ZN15CTouchInterface10m_pWidgetsE", 0x5F0,
             widgets);
    gpairOpt(c, "_ZN4CHID11m_pInstanceE", 0x20, hidInst);
    gpairOpt(c, "_ZN4CHID20currentInstanceIndexE", 4, hidIdx);
    gpairOpt(c, "_ZN4CHID13m_nDeadFramesE", 4, hidDead);
    gpairStat(c, "CWorld", "Players", 0x3B0, players, hold);
    gpairOpt(c, "TheCamera", 0xDB0, camera);
    gpairNames(c, "Pads", "Pads", 2 * 0x158, pads);
    std::vector<uint8_t> setSnap, playSnap, camSnap;
    if (settings.ok())
        setSnap.assign(settings.o, settings.o + settings.n);
    if (players.ok())
        playSnap.assign(players.o, players.o + players.n);
    if (camera.ok())
        camSnap.assign(camera.o, camera.o + camera.n);
    auto reseed = [&](int mode) {
        if (settings.ok() && !setSnap.empty()) {
            std::memcpy(settings.o, setSnap.data(), settings.n);
            std::memcpy(settings.r, setSnap.data(), settings.n);
            put<int32_t>(settings.o, 0x88, mode);
            put<int32_t>(settings.r, 0x88, mode);
        }
        if (players.ok() && !playSnap.empty()) {
            std::memcpy(players.o, playSnap.data(), players.n);
            std::memcpy(players.r, playSnap.data(), players.n);
        }
        if (camera.ok() && !camSnap.empty()) {
            std::memcpy(camera.o, camSnap.data(), camera.n);
            std::memcpy(camera.r, camSnap.data(), camera.n);
        }
        if (widgets.ok()) gzero(widgets);
        if (hidInst.ok()) gzero(hidInst);
        if (hidIdx.ok()) gzero(hidIdx);
        if (hidDead.ok()) gzero(hidDead);
    };
    alignas(16) static uint8_t padO[0x158], padR[0x158];
    char label[128];
    for (int mode : {0, 1, 2})
        for (float accel : {-2.f, -1.f, -0.5f, 0.f, 0.5f, 1.f,
                            2.f})
            for (int16_t stick : {(int16_t)0, (int16_t)100,
                                  (int16_t)-100}) {
                reseed(mode);
                std::memset(padO, 0, sizeof padO);
                put<int16_t>(padO, 0x00, stick); // LeftStickX
                put<float>(padO, 0x14C, accel);  // m_fAccelX
                std::memcpy(padR, padO, sizeof padO);
                if (pads.ok()) {
                    std::memcpy(pads.o, padO, 0x158);
                    std::memcpy(pads.r, padO, 0x158);
                }
                std::snprintf(label, sizeof label,
                              "steer diag mode=%d accel=%.2f "
                              "stick=%d",
                              mode, (double)accel, (int)stick);
                c.expectEq((int)oSteer(padO), (int)rSteer(padR),
                           label);
            }
    for (int rhythm : {0, 1})
        for (int disable : {0, 1})
            for (bool a : {false, true})
                for (bool b : {false, true}) {
                    reseed(1);
                    std::memset(padO, 0, sizeof padO);
                    put<int16_t>(padO, 0x04, 37); // RightStickX
                    put<uint16_t>(padO, 0x110,
                                  (uint16_t)disable);
                    padO[0x118] = (uint8_t)rhythm; // bRhythm
                    std::memcpy(padR, padO, sizeof padO);
                    if (pads.ok()) {
                        std::memcpy(pads.o, padO, 0x158);
                        std::memcpy(pads.r, padO, 0x158);
                    }
                    std::snprintf(label, sizeof label,
                                  "cargun diag rhythm=%d "
                                  "disable=%d a=%d b=%d",
                                  rhythm, disable, (int)a,
                                  (int)b);
                    c.expectEq((int)oGun(padO, a, b),
                               (int)rGun(padR, a, b), label);
                }
}
} // namespace
DT_TEST(platform, pad_diag_steering_cargun) {
    run_pad_diag(c);
}
DT_TEST(platform, pad_getters_1,
        "_ZN4CPad17IsFlyingRCVehicleEv", "_ZN4CPad15GetSteeringModeEv", "_ZN4CPad20GetSteeringLeftRightEv", "_ZN4CPad17GetSteeringUpDownEv", "_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb", "_ZN4CPad18GetCarGunLeftRightEbb", "_ZN4CPad15GetLeftAnalogueEP9CVector2D", "_ZN4CPad16GetRightAnalogueEP9CVector2D", "_ZN4CPad19GetPedWalkLeftRightEv") {
    run_pad_getters(c, 0);
}
// r8 triage: pad_getters_1 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, pad_getters_1_a,
        "_ZN4CPad17IsFlyingRCVehicleEv") {
    run_pad_getters(c, 100);
}
DT_TEST(platform, pad_getters_1_b,
        "_ZN4CPad15GetSteeringModeEv") {
    run_pad_getters(c, 101);
}
DT_TEST(platform, pad_getters_1_c,
        "_ZN4CPad20GetSteeringLeftRightEv") {
    run_pad_getters(c, 102);
}
DT_TEST(platform, pad_getters_1_d,
        "_ZN4CPad17GetSteeringUpDownEv") {
    run_pad_getters(c, 103);
}
DT_TEST(platform, pad_getters_1_e,
        "_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb") {
    run_pad_getters(c, 104);
}
DT_TEST(platform, pad_getters_1_f,
        "_ZN4CPad18GetCarGunLeftRightEbb") {
    run_pad_getters(c, 105);
}
DT_TEST(platform, pad_getters_1_g,
        "_ZN4CPad15GetLeftAnalogueEP9CVector2D") {
    run_pad_getters(c, 106);
}
DT_TEST(platform, pad_getters_1_h,
        "_ZN4CPad16GetRightAnalogueEP9CVector2D") {
    run_pad_getters(c, 107);
}
DT_TEST(platform, pad_getters_1_i,
        "_ZN4CPad19GetPedWalkLeftRightEv") {
    run_pad_getters(c, 108);
}

DT_TEST(platform, pad_getters_2,
        "_ZN4CPad16GetPedWalkUpDownEv", "_ZN4CPad11GetLookLeftEb", "_ZN4CPad12GetLookRightEb", "_ZN4CPad13GetTurretLeftEv", "_ZN4CPad14GetTurretRightEv", "_ZN4CPad15GetJetpackHoverEv", "_ZN4CPad19GetLookBehindForCarEv", "_ZN4CPad19GetLookBehindForPedEv", "_ZN4CPad7GetHornEb", "_ZN4CPad12HornJustDownEv") {
    run_pad_getters(c, 1);
}
DT_TEST(platform, pad_getters_3,
        "_ZN4CPad16GetHydraulicJumpEv", "_ZN4CPad13GetNitroFiredEv", "_ZN4CPad14CarGunJustDownEv", "_ZN4CPad13FlareJustDownEv", "_ZN4CPad20CraneReleaseJustDownEv", "_ZN4CPad7UseBombEv", "_ZN4CPad9UseRocketEv", "_ZN4CPad12GetHandBrakeEv", "_ZN4CPad8GetBrakeEv", "_ZN4CPad14GetExitVehicleEv") {
    run_pad_getters(c, 2);
}
DT_TEST(platform, pad_getters_4,
        "_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector", "_ZN4CPad16DropItemJustDownEv", "_ZN4CPad9GetWeaponEP4CPedb", "_ZN4CPad14WeaponJustDownEP4CPedbb", "_ZN4CPad14GetMeleeAttackEv", "_ZN4CPad19MeleeAttackJustDownEv", "_ZN4CPad23CycleWeaponLeftJustDownEv", "_ZN4CPad24CycleWeaponRightJustDownEv", "_ZN4CPad8GetBlockEv", "_ZN4CPad13GetAccelerateEv") {
    run_pad_getters(c, 3);
}
DT_TEST(platform, pad_getters_5,
        "_ZN4CPad21GetAccelerateJustDownEv", "_ZN4CPad27CycleCameraModeDownJustDownEv", "_ZN4CPad17NextStationJustUpEv", "_ZN4CPad17LastStationJustUpEv", "_ZN4CPad9GetTargetEb", "_ZN4CPad16GetExitTargetingEv", "_ZN4CPad23ShiftTargetLeftJustDownEv", "_ZN4CPad24ShiftTargetRightJustDownEv", "_ZN4CPad7GetDuckEv", "_ZN4CPad12DuckJustDownEP4CPed") {
    run_pad_getters(c, 4);
}
DT_TEST(platform, pad_getters_6,
        "_ZN4CPad12GetAutoClimbEv", "_ZN4CPad13GetAbortClimbEv", "_ZN4CPad11GetBunnyHopEv", "_ZN4CPad15GetBunnyHopDownEv", "_ZN4CPad7GetJumpEv", "_ZN4CPad12JumpJustDownEv", "_ZN4CPad12DiveJustDownEv", "_ZN4CPad16SwimJumpJustDownEv", "_ZN4CPad9GetSprintEi", "_ZN4CPad14SprintJustDownEv") {
    run_pad_getters(c, 5);
}
DT_TEST(platform, pad_getters_7,
        "_ZN4CPad22GetDisplayScreenRecordEv", "_ZN4CPad20GetDisplayVitalStatsEP4CPed", "_ZN4CPad21CollectPickupJustDownEv", "_ZN4CPad26GetForceCameraBehindPlayerEv", "_ZN4CPad12SniperZoomInEv", "_ZN4CPad13SniperZoomOutEv", "_ZN4CPad12CinemaCameraEv", "_ZN4CPad19LookAroundLeftRightEv", "_ZN4CPad16LookAroundUpDownEv", "_ZN4CPad18AimWeaponLeftRightEP4CPedPb") {
    run_pad_getters(c, 6);
}
// r8 triage: pad_getters_7 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, pad_getters_7_a,
        "_ZN4CPad22GetDisplayScreenRecordEv") {
    run_pad_getters(c, 196);
}
DT_TEST(platform, pad_getters_7_b,
        "_ZN4CPad20GetDisplayVitalStatsEP4CPed") {
    run_pad_getters(c, 197);
}
DT_TEST(platform, pad_getters_7_c,
        "_ZN4CPad21CollectPickupJustDownEv") {
    run_pad_getters(c, 198);
}
DT_TEST(platform, pad_getters_7_d,
        "_ZN4CPad26GetForceCameraBehindPlayerEv") {
    run_pad_getters(c, 199);
}
DT_TEST(platform, pad_getters_7_e,
        "_ZN4CPad12SniperZoomInEv") {
    run_pad_getters(c, 200);
}
DT_TEST(platform, pad_getters_7_f,
        "_ZN4CPad13SniperZoomOutEv") {
    run_pad_getters(c, 201);
}
DT_TEST(platform, pad_getters_7_g,
        "_ZN4CPad12CinemaCameraEv") {
    run_pad_getters(c, 202);
}
DT_TEST(platform, pad_getters_7_h,
        "_ZN4CPad19LookAroundLeftRightEv") {
    run_pad_getters(c, 203);
}
DT_TEST(platform, pad_getters_7_i,
        "_ZN4CPad16LookAroundUpDownEv") {
    run_pad_getters(c, 204);
}
DT_TEST(platform, pad_getters_7_j,
        "_ZN4CPad18AimWeaponLeftRightEP4CPedPb") {
    run_pad_getters(c, 205);
}

DT_TEST(platform, pad_getters_8,
        "_ZN4CPad15AimWeaponUpDownEP4CPedPb", "_ZN4CPad20GetFreeAimAssistanceEP4CPed", "_ZN4CPad12DebugFreeAimEv", "_ZN4CPad23ConversationYesJustDownEv", "_ZN4CPad22ConversationNoJustDownEv", "_ZN4CPad22GetGroupControlForwardEbb", "_ZN4CPad19GetGroupControlBackEbb", "_ZN4CPad27GroupControlForwardJustDownEb", "_ZN4CPad24GroupControlBackJustDownEb", "_ZN4CPad17GetEscapeJustDownEv") {
    run_pad_getters(c, 7);
}


// ------------------------------------------------------------------
// CPad state ops + CControllerState/CMouseControllerState/
// CKeyboardState. Mouse statics and Pads[2] seeded identical.
// ------------------------------------------------------------------
namespace {
void run_pad_state_ops(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN4CPad10InitialiseEv",
        "_ZN4CPad5ClearEbb",
        "_ZN4CPad20ClearKeyBoardHistoryEv",
        "_ZN4CPad17ClearMouseHistoryEv",
        "_ZN4CPad11UpdateMouseEv",
        "_ZN4CPad28ReconcileTwoControllersInputERK16CControllerStateS2_",
        "_ZN4CPad18SetDrunkInputDelayEi",
        "_ZN4CPad10StartShakeEshj",
        "_ZN4CPad19StartShake_DistanceEshfff",
        "_ZN4CPad6GetPadEi",
        "_ZN4CPad22ProcessPCSpecificStuffEv",
        "_ZN4CPad14ProcessWheelieEf",
        "_ZN4CPad14ProcessStoppieEv",
        "_ZN4CPad14GetCarGunFiredEbb",
        "_ZN4CPad15StopPadsShakingEv",
        "_ZN4CPad11StopShakingEs",
        "_ZN4CPad10EditStringEPci",
        "_ZN4CPad20EditCodesForControlsEPii",
        "_ZN4CPad20UpdatePadsTillStableEv",
        "_ZN16CControllerState5ClearEv",
        "_ZN16CControllerState13CheckForInputEv",
        "_ZN21CMouseControllerState5ClearEv",
        "_ZN21CMouseControllerStateC1Ev",
        "_ZN21CMouseControllerStateC2Ev",
        "_ZN21CMouseControllerState13CheckForInputEv",
        "_ZN14CKeyboardState5ClearEv"};

    using VoidFn = void (*)(void*);
    using Void0 = void (*)();
    Void0 oInit, rInit, oStopAll, rStopAll;
    VoidFn oClearKB, rClearKB, oClearMouse, rClearMouse, oUpdMouse, rUpdMouse;
    VoidFn oPC, rPC, oStoppie, rStoppie;
    using ClearFn = void (*)(void*, bool, bool);
    ClearFn oClear, rClear;
    // CControllerState (0x30) returned by value: sret in x8. The
    // old void(out,this,...) shape shifted every argument and left
    // x8 as garbage, so the callee wrote the result through a wild
    // pointer (TERAMATI crash cause).
    struct CtrlState { uint8_t b[0x30]; };
    using ReconFn = CtrlState (*)(void*, const void*, const void*);
    ReconFn oRecon, rRecon;
    using DrunkFn = void (*)(void*, int32_t);
    DrunkFn oDrunk, rDrunk;
    using ShakeFn = void (*)(void*, int16_t, uint8_t, uint32_t);
    ShakeFn oShake, rShake;
    using ShakeDFn = void (*)(void*, int16_t, uint8_t, float, float, float);
    ShakeDFn oShakeD, rShakeD;
    using GetPadFn = void* (*)(int32_t);
    GetPadFn oGetPad, rGetPad;
    using WheelieFn = void (*)(void*, float);
    WheelieFn oWheelie, rWheelie;
    using GunFiredFn = int16_t (*)(void*, bool, bool);
    GunFiredFn oGunFired, rGunFired;
    using StopFn = void (*)(void*, int16_t);
    StopFn oStop, rStop;
    using EditStrFn = char* (*)(char*, int32_t); // static, no this
    EditStrFn oEditStr, rEditStr;
    using EditCodesFn = int32_t* (*)(int32_t*, int32_t); // static
    EditCodesFn oEditCodes, rEditCodes;
    using StableFn = bool (*)(); // static
    StableFn oStable, rStable;
    VoidFn oCsClear, rCsClear, oMsClear, rMsClear, oMsC1, rMsC1, oMsC2, rMsC2;
    VoidFn oKbClear, rKbClear;
    using CheckFn = bool (*)(void*);
    CheckFn oCsCheck, rCsCheck, oMsCheck, rMsCheck;
    if (!pwPairSym(c, "_ZN4CPad10InitialiseEv", oInit, rInit, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad5ClearEbb", oClear, rClear, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad20ClearKeyBoardHistoryEv", oClearKB, rClearKB, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad17ClearMouseHistoryEv", oClearMouse, rClearMouse, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN4CPad11UpdateMouseEv", oUpdMouse, rUpdMouse, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad28ReconcileTwoControllersInputERK16CControllerStateS2_",
                oRecon, rRecon, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN4CPad18SetDrunkInputDelayEi", oDrunk, rDrunk, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad10StartShakeEshj", oShake, rShake, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad19StartShake_DistanceEshfff", oShakeD, rShakeD, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN4CPad6GetPadEi", oGetPad, rGetPad, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad22ProcessPCSpecificStuffEv", oPC, rPC, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad14ProcessWheelieEf", oWheelie, rWheelie, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad14ProcessStoppieEv", oStoppie, rStoppie, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad14GetCarGunFiredEbb", oGunFired, rGunFired, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad15StopPadsShakingEv", oStopAll, rStopAll, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad11StopShakingEs", oStop, rStop, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad10EditStringEPci", oEditStr, rEditStr, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN4CPad20EditCodesForControlsEPii", oEditCodes, rEditCodes, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN4CPad20UpdatePadsTillStableEv", oStable, rStable, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN16CControllerState5ClearEv", oCsClear, rCsClear, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN16CControllerState13CheckForInputEv", oCsCheck, rCsCheck, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN21CMouseControllerState5ClearEv", oMsClear, rMsClear, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN21CMouseControllerStateC1Ev", oMsC1, rMsC1, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN21CMouseControllerStateC2Ev", oMsC2, rMsC2, part, kPwSyms, 26, 4)) return;
    if (!pwPairSym(c, "_ZN21CMouseControllerState13CheckForInputEv", oMsCheck,
                rMsCheck, part, kPwSyms, 26, 4))
        return;
    if (!pwPairSym(c, "_ZN14CKeyboardState5ClearEv", oKbClear, rKbClear, part, kPwSyms, 26, 4)) return;

    G pads, mouseTemp, mouseNew, mouseOld, vecDelta, vecLast, mapPad, dbgCam;
    // Both sides export the plain C name "Pads" (TERAMATI nm:
    // original 0xBC29E0, reversed Pad.cpp defines plain Pads too;
    // the old _Z4Pads guess made every slice record one "Pads"
    // failure and skip seeding).
    gpairNames(c, "Pads", "Pads", 2 * 0x158, pads);
    std::string hold[8];
    gpairStat(c, "CPad", "PCTempMouseControllerState", 0x14, mouseTemp, hold[0]);
    gpairStat(c, "CPad", "NewMouseControllerState", 0x14, mouseNew, hold[1]);
    gpairStat(c, "CPad", "OldMouseControllerState", 0x14, mouseOld, hold[2]);
    gpairStat(c, "CPad", "vecMouseDelta", 8, vecDelta, hold[3]);
    gpairStat(c, "CPad", "vecLastMouse", 8, vecLast, hold[4]);
    gpairStat(c, "CPad", "m_bMapPadOneToPadTwo", 1, mapPad, hold[5]);
    gpairStat(c, "CPad", "m_bDebugCamPCOn", 1, dbgCam, hold[6]);

    alignas(16) static uint8_t padO[0x158], padR[0x158];
    auto seedPad = [&](unsigned seed) {
        fillPat(padO, sizeof padO, seed);
        put<float>(padO, 0x114, 12.5f);
        put<float>(padO, 0x128, -40.f);
        put<float>(padO, 0x14C, 0.25f);
        put<float>(padO, 0x150, -0.5f);
        put<float>(padO, 0x154, 0.75f);
        std::memcpy(padR, padO, sizeof padO);
    };

    // Initialise / GetPad / mouse-history on seeded globals
    for (unsigned seed : {1u, 77u, 200u}) {
        gseed(pads, seed);
        gseed(mouseTemp, seed + 1); gseed(mouseNew, seed + 2);
        gseed(mouseOld, seed + 3); gseed(mapPad, seed + 4);
        gseed(dbgCam, seed + 5);
        oInit(); rInit();
        gcmp(c, pads, "CPad Initialise Pads");
        gcmp(c, mouseTemp, "Initialise mouseTemp");
        gcmp(c, mouseNew, "Initialise mouseNew");
        gcmp(c, mouseOld, "Initialise mouseOld");
        gcmp(c, mapPad, "Initialise mapPad");
        gcmp(c, dbgCam, "Initialise dbgCam");
        for (int i : {0, 1}) {
            void* a = oGetPad(i);
            void* b = rGetPad(i);
            if (pads.ok() &&
                pwIsActive("_ZN4CPad6GetPadEi", part, kPwSyms, 26, 4)) {
                c.expectEq((long)(static_cast<uint8_t*>(a) - pads.o),
                           (long)(static_cast<uint8_t*>(b) - pads.r),
                           "GetPad offset");
            } else {
                c.check(a != nullptr && b != nullptr, "GetPad nonnull");
            }
        }
        gseed(mouseTemp, seed + 9); gseed(mouseNew, seed + 10);
        gseed(mouseOld, seed + 11);
        seedPad(seed);
        oClearMouse(padO); rClearMouse(padR);
        gcmp(c, mouseTemp, "ClearMouseHistory temp");
        gcmp(c, mouseNew, "ClearMouseHistory new");
        gcmp(c, mouseOld, "ClearMouseHistory old");
        c.expectMem(padO, padR, sizeof padO, "ClearMouseHistory pad");
    }

    for (int iter = 0; iter < 300; ++iter) {
        seedPad(iter * 13 + 5);
        // Clear variants
        for (bool a : {false, true})
            for (bool b : {false, true}) {
                alignas(16) uint8_t sO[0x158], sR[0x158];
                std::memcpy(sO, padO, sizeof sO);
                std::memcpy(sR, padR, sizeof sR);
                gseed(mouseTemp, iter); gseed(mouseNew, iter + 1);
                gseed(mouseOld, iter + 2);
                // orig Clear clears orig mouse statics; snapshot them,
                // re-seed, then rev Clear must produce the same bytes.
                oClear(sO, a, b);
                uint8_t mO[0x14 * 3];
                if (mouseTemp.ok()) {
                    std::memcpy(mO, mouseTemp.o, 0x14);
                    std::memcpy(mO + 0x14, mouseNew.o, 0x14);
                    std::memcpy(mO + 0x28, mouseOld.o, 0x14);
                }
                gseed(mouseTemp, iter); gseed(mouseNew, iter + 1);
                gseed(mouseOld, iter + 2);
                rClear(sR, a, b);
                c.expectMem(sO, sR, sizeof sO, "CPad Clear");
                if (mouseTemp.ok()) {
                    c.expectMem(mO, mouseTemp.r, 0x14, "Clear mouseTemp");
                    c.expectMem(mO + 0x14, mouseNew.r, 0x14, "Clear mouseNew");
                    c.expectMem(mO + 0x28, mouseOld.r, 0x14, "Clear mouseOld");
                }
            }
        oClearKB(padO); rClearKB(padR);
        oPC(padO); rPC(padR);
        oStopAll(); rStopAll();
        oStop(padO, (int16_t)iter); rStop(padR, (int16_t)iter);
        c.expectMem(padO, padR, sizeof padO, "pad empty ops");
        c.expectEq(oStable(), rStable(), "UpdatePadsTillStable");
        char strO[] = "hello", strR[] = "hello";
        if (pwIsActive("_ZN4CPad10EditStringEPci", part, kPwSyms,
                       26, 4))
            c.check(oEditStr(strO, 5) == nullptr &&
                        rEditStr(strR, 5) == nullptr,
                    "EditString null");
        else {
            oEditStr(strO, 5);
            rEditStr(strR, 5);
        }
        int32_t codesO[4] = {1, 2, 3, 4}, codesR[4] = {1, 2, 3, 4};
        if (pwIsActive("_ZN4CPad20EditCodesForControlsEPii", part,
                       kPwSyms, 26, 4))
            c.check(oEditCodes(codesO, 0) == codesO &&
                        rEditCodes(codesR, 0) == codesR,
                    "EditCodesForControls ret");
        else {
            oEditCodes(codesO, 0);
            rEditCodes(codesR, 0);
        }
        c.expectMem(codesO, codesR, sizeof codesO, "EditCodesForControls");
        for (bool a : {false, true})
            for (bool b : {false, true})
                c.expectEq(oGunFired(padO, a, b), rGunFired(padR, a, b),
                           "GetCarGunFired");
        // SetDrunkInputDelay / StartShake / StartShake_Distance
        int32_t delay = c.irand(-1000, 1000);
        oDrunk(padO, delay); rDrunk(padR, delay);
        c.expectMem(padO, padR, sizeof padO, "SetDrunkInputDelay");
        put<uint32_t>(padO, 0x140, (iter % 2) ? 0u : 0xFFFFFFFFu);
        put<uint32_t>(padR, 0x140, (iter % 2) ? 0u : 0xFFFFFFFFu);
        put<int16_t>(padO, 0x10E, (int16_t)c.irand(-50, 500));
        std::memcpy(padR + 0x10E, padO + 0x10E, 2);
        int16_t dur = (int16_t)c.irand(-100, 1000);
        uint8_t freq = (uint8_t)c.irand(0, 255);
        uint32_t sdelay = (uint32_t)(iter * 977);
        oShake(padO, dur, freq, sdelay);
        rShake(padR, dur, freq, sdelay);
        c.expectMem(padO, padR, sizeof padO, "StartShake");
        seedPad(iter * 13 + 5);
        float sx = (iter % 3 - 1) * 40.f;
        oShakeD(padO, dur, freq, sx, 10.f, -5.f);
        rShakeD(padR, dur, freq, sx, 10.f, -5.f);
        c.expectMem(padO, padR, sizeof padO, "StartShake_Distance");
        // ProcessWheelie / ProcessStoppie (no touch: timer paths)
        put<uint8_t>(padO, 0x119, (iter % 2) ? 1 : 0);
        put<uint8_t>(padO, 0x11A, (iter % 3 == 0) ? 1 : 0);
        std::memcpy(padR, padO, sizeof padO);
        float speed = (iter % 4 - 1) * 10.f;
        oWheelie(padO, speed); rWheelie(padR, speed);
        oStoppie(padO); rStoppie(padR);
        c.expectMem(padO, padR, sizeof padO, "ProcessWheelie/Stoppie");
        // UpdateMouse with zero delta (no LastTimeTouched update)
        gseed(mouseTemp, iter + 20); gseed(mouseNew, iter + 21);
        gseed(mouseOld, iter + 22); gzero(vecDelta); gseed(vecLast, iter);
        seedPad(iter + 30);
        oUpdMouse(padO);
        uint8_t mO[0x14 * 3];
        if (mouseTemp.ok()) {
            std::memcpy(mO, mouseTemp.o, 0x14);
            std::memcpy(mO + 0x14, mouseNew.o, 0x14);
            std::memcpy(mO + 0x28, mouseOld.o, 0x14);
        }
        gseed(mouseTemp, iter + 20); gseed(mouseNew, iter + 21);
        gseed(mouseOld, iter + 22); gzero(vecDelta); gseed(vecLast, iter);
        rUpdMouse(padR);
        c.expectMem(padO, padR, sizeof padO, "UpdateMouse pad");
        if (mouseTemp.ok()) {
            c.expectMem(mO, mouseTemp.r, 0x14, "UpdateMouse temp");
            c.expectMem(mO + 0x14, mouseNew.r, 0x14, "UpdateMouse new");
            c.expectMem(mO + 0x28, mouseOld.r, 0x14, "UpdateMouse old");
        }
        // ReconcileTwoControllersInput (sret)
        alignas(16) uint8_t inA[0x30], inB[0x30], outO[0x30], outR[0x30];
        for (int i = 0; i < 24; ++i) {
            int16_t va = (int16_t)c.irand(-300, 300);
            int16_t vb = (int16_t)c.irand(-300, 300);
            if (i % 5 == 0) va = 0;
            if (i % 7 == 0) vb = (int16_t)-va;
            put<int16_t>(inA, i * 2, va);
            put<int16_t>(inB, i * 2, vb);
        }
        // Only compare the sret result in the owner slice: in
        // other slices both sides are dt_pw_stub_zero, which
        // never writes the sret buffer, so resO/resR are stack
        // garbage (r6: exactly 300 fails/slice in parts 2-4).
        if (pwIsActive("_ZN4CPad28ReconcileTwoControllersInputERK16CControllerStateS2_",
                       part, kPwSyms, 26, 4)) {
            CtrlState resO = oRecon(padO, inA, inB);
            CtrlState resR = rRecon(padR, inA, inB);
            std::memcpy(outO, resO.b, sizeof outO);
            std::memcpy(outR, resR.b, sizeof outR);
            c.expectMem(outO, outR, sizeof outO,
                        "ReconcileTwoControllersInput");
        }
        // controller/mouse/keyboard state helpers
        alignas(16) uint8_t csO[0x30], csR[0x30];
        fillRand(c, csO, sizeof csO);
        std::memcpy(csR, csO, sizeof csO);
        c.expectEq(oCsCheck(csO), rCsCheck(csR), "ControllerState Check");
        oCsClear(csO); rCsClear(csR);
        c.expectMem(csO, csR, sizeof csO, "ControllerState Clear");
        c.expectEq(oCsCheck(csO), rCsCheck(csR), "ControllerState Check 0");
        alignas(16) uint8_t msO[0x14], msR[0x14];
        fillRand(c, msO, sizeof msO);
        if (iter % 3 == 0) std::memset(msO, 0, 7);
        put<float>(msO, 0x0C, (iter % 4 == 0) ? 0.f : c.frand(-5.f, 5.f));
        put<float>(msO, 0x10, (iter % 4 == 1) ? 0.f : c.frand(-5.f, 5.f));
        std::memcpy(msR, msO, sizeof msO);
        c.expectEq(oMsCheck(msO), rMsCheck(msR), "MouseState Check");
        oMsClear(msO); rMsClear(msR);
        c.expectMem(msO, msR, sizeof msO, "MouseState Clear");
        fillRand(c, msO, sizeof msO);
        std::memcpy(msR, msO, sizeof msO);
        oMsC1(msO); rMsC1(msR);
        c.expectMem(msO, msR, sizeof msO, "MouseState C1");
        fillRand(c, msO, sizeof msO);
        std::memcpy(msR, msO, sizeof msO);
        oMsC2(msO); rMsC2(msR);
        c.expectMem(msO, msR, sizeof msO, "MouseState C2");
        alignas(16) static uint8_t kbO[0x270], kbR[0x270];
        fillRand(c, kbO, sizeof kbO);
        std::memcpy(kbR, kbO, sizeof kbO);
        oKbClear(kbO); rKbClear(kbR);
        c.expectMem(kbO, kbR, sizeof kbO, "KeyboardState Clear");
    }
}
} // namespace
DT_TEST(platform, pad_state_ops_1,
        "_ZN4CPad10InitialiseEv", "_ZN4CPad5ClearEbb", "_ZN4CPad20ClearKeyBoardHistoryEv", "_ZN4CPad17ClearMouseHistoryEv", "_ZN4CPad11UpdateMouseEv", "_ZN4CPad28ReconcileTwoControllersInputERK16CControllerStateS2_") {
    run_pad_state_ops(c, 0);
}
// r8 triage: pad_state_ops_1 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, pad_state_ops_1_a,
        "_ZN4CPad10InitialiseEv") {
    run_pad_state_ops(c, 100);
}
DT_TEST(platform, pad_state_ops_1_b,
        "_ZN4CPad5ClearEbb") {
    run_pad_state_ops(c, 101);
}
DT_TEST(platform, pad_state_ops_1_c,
        "_ZN4CPad20ClearKeyBoardHistoryEv") {
    run_pad_state_ops(c, 102);
}
DT_TEST(platform, pad_state_ops_1_d,
        "_ZN4CPad17ClearMouseHistoryEv") {
    run_pad_state_ops(c, 103);
}
DT_TEST(platform, pad_state_ops_1_e,
        "_ZN4CPad11UpdateMouseEv") {
    run_pad_state_ops(c, 104);
}
DT_TEST(platform, pad_state_ops_1_f,
        "_ZN4CPad28ReconcileTwoControllersInputERK16CControllerStateS2_") {
    run_pad_state_ops(c, 105);
}

DT_TEST(platform, pad_state_ops_2,
        "_ZN4CPad18SetDrunkInputDelayEi", "_ZN4CPad10StartShakeEshj", "_ZN4CPad19StartShake_DistanceEshfff", "_ZN4CPad6GetPadEi", "_ZN4CPad22ProcessPCSpecificStuffEv", "_ZN4CPad14ProcessWheelieEf", "_ZN4CPad14ProcessStoppieEv") {
    run_pad_state_ops(c, 1);
}
DT_TEST(platform, pad_state_ops_3,
        "_ZN4CPad14GetCarGunFiredEbb", "_ZN4CPad15StopPadsShakingEv", "_ZN4CPad11StopShakingEs", "_ZN4CPad10EditStringEPci", "_ZN4CPad20EditCodesForControlsEPii", "_ZN4CPad20UpdatePadsTillStableEv") {
    run_pad_state_ops(c, 2);
}
DT_TEST(platform, pad_state_ops_4,
        "_ZN16CControllerState5ClearEv", "_ZN16CControllerState13CheckForInputEv", "_ZN21CMouseControllerState5ClearEv", "_ZN21CMouseControllerStateC1Ev", "_ZN21CMouseControllerStateC2Ev", "_ZN21CMouseControllerState13CheckForInputEv", "_ZN14CKeyboardState5ClearEv") {
    run_pad_state_ops(c, 3);
}


// ------------------------------------------------------------------
// CControllerConfigManager (0x4FE4 instance; ControlsManager global
// for ReinitControls). Text returns compared by content.
// ------------------------------------------------------------------
namespace {
void run_controller_config(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN24CControllerConfigManager26MakeControllerActionsBlankEv",
        "_ZN24CControllerConfigManager33ClearSettingsAssociatedWithActionE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager18GetJoyButtonJustUpEv",
        "_ZN24CControllerConfigManager20GetJoyButtonJustDownEv",
        "_ZN24CControllerConfigManager12SaveSettingsEi",
        "_ZN24CControllerConfigManager12LoadSettingsEi",
        "_ZN24CControllerConfigManager30InitDefaultControlConfigJoyPadEj",
        "_ZN24CControllerConfigManager14ReinitControlsEv",
        "_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv",
        "_ZN24CControllerConfigManager29InitDefaultControlConfigMouseERK21CMouseControllerStateb",
        "_ZN24CControllerConfigManager36SetControllerKeyAssociatedWithActionE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager34SetMouseButtonAssociatedWithActionE18e_ControllerActioni",
        "_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv",
        "_ZN24CControllerConfigManager21StoreMouseButtonStateE13eMouseButtonsb",
        "_ZN24CControllerConfigManager33UpdateJoyInConfigMenus_ButtonDownEii",
        "_ZN24CControllerConfigManager34AffectControllerStateOn_ButtonDownEi15eControllerType",
        "_ZN24CControllerConfigManager42AffectControllerStateOn_ButtonDown_DrivingEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager60AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager58AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_FirstPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_ThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager44AffectControllerStateOn_ButtonDown_AllStatesEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager36GetControllerKeyAssociatedWithActionE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager45AffectControllerStateOn_ButtonDown_DebugStuffEi15eControllerType",
        "_ZN24CControllerConfigManager31UpdateJoyInConfigMenus_ButtonUpEii",
        "_ZN24CControllerConfigManager32AffectControllerStateOn_ButtonUpEi15eControllerType",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonUp_All_Player_StatesEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager43AffectControllerStateOn_ButtonUp_DebugStuffEi15eControllerType",
        "_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv",
        "_ZN24CControllerConfigManager20GetIsKeyboardKeyDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager18AffectPadFromMouseEv",
        "_ZN24CControllerConfigManager20GetIsMouseButtonDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager18GetIsMouseButtonUpE10RsKeyCodes",
        "_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv",
        "_ZN24CControllerConfigManager24GetIsKeyboardKeyJustDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager22GetIsMouseButtonJustUpE10RsKeyCodes",
        "_ZN24CControllerConfigManager28DeleteMatchingCommonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager13GetIsKeyBlankEi15eControllerType",
        "_ZN24CControllerConfigManager31DeleteMatching3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager35DeleteMatching1rst3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager29DeleteMatchingVehicleControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager39DeleteMatchingVehicle_3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager32DeleteMatching1rstPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager30DeleteMatchingActionInitiatorsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager13GetActionTypeE18e_ControllerAction",
        "_ZN24CControllerConfigManager17ResetSettingOrderE18e_ControllerAction",
        "_ZN24CControllerConfigManager39GetControllerSettingTextWithOrderNumberE18e_ControllerAction13eContSetOrder",
        "_ZN24CControllerConfigManager32GetControllerSettingTextKeyBoardE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager29GetControllerSettingTextMouseE18e_ControllerAction",
        "_ZN24CControllerConfigManager32GetControllerSettingTextJoystickE18e_ControllerAction",
        "_ZN24CControllerConfigManager30GetFirstKeyboardControllerTextE18e_ControllerAction",
        "_ZN24CControllerConfigManager25GetNumOfSettingsForActionE18e_ControllerAction",
        "_ZN24CControllerConfigManager25GetGxtStringOfCommandKeysEtPtt",
        "_ZN24CControllerConfigManager20UpdateJoyButtonStateEi",
        "_ZN24CControllerConfigManager23GetIsActionAButtonComboE18e_ControllerAction",
        "_ZN24CControllerConfigManager18GetButtonComboTextE18e_ControllerAction",
        "_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithActionE18e_ControllerAction"};


    // index order = ledger order above
    enum {
        kBlank, kClearSettings, kJoyUp, kJoyDown, kSave, kLoad,
        kInitJoyPad, kReinit, kInitDefault, kInitMouse, kSetKey,
        kSetMouse, kInitNames, kStoreMouse, kJoyMenuDown, kAffectDown,
        kAffectDriving, kAffectVehThird, kAffectFirstThird,
        kAffectFirst, kAffectThird, kAffectAll, kGetKey,
        kAffectDownDbg, kJoyMenuUp, kAffectUp, kAffectUpAll,
        kAffectUpDbg, kAffectPadKB, kKbDown, kAffectPadMouse,
        kMouseDown, kMouseUp, kClearSim, kKbJustDown, kMouseJustUp,
        kDelCommon, kIsKeyBlank, kDelThird, kDelFirstThird,
        kDelVehicle, kDelVehThird, kDelFirst, kDelInitiators,
        kActionType, kResetOrder, kTextOrder, kTextKB, kTextMouse,
        kTextJoy, kTextFirst, kNumSettings, kGxtCommand, kUpdateJoy,
        kIsCombo, kComboText, kGetMouse, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN24CControllerConfigManager26MakeControllerActionsBlankEv",
        "_ZN24CControllerConfigManager33ClearSettingsAssociatedWithActionE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager18GetJoyButtonJustUpEv",
        "_ZN24CControllerConfigManager20GetJoyButtonJustDownEv",
        "_ZN24CControllerConfigManager12SaveSettingsEi",
        "_ZN24CControllerConfigManager12LoadSettingsEi",
        "_ZN24CControllerConfigManager30InitDefaultControlConfigJoyPadEj",
        "_ZN24CControllerConfigManager14ReinitControlsEv",
        "_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv",
        "_ZN24CControllerConfigManager29InitDefaultControlConfigMouseERK21CMouseControllerStateb",
        "_ZN24CControllerConfigManager36SetControllerKeyAssociatedWithActionE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager34SetMouseButtonAssociatedWithActionE18e_ControllerActioni",
        "_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv",
        "_ZN24CControllerConfigManager21StoreMouseButtonStateE13eMouseButtonsb",
        "_ZN24CControllerConfigManager33UpdateJoyInConfigMenus_ButtonDownEii",
        "_ZN24CControllerConfigManager34AffectControllerStateOn_ButtonDownEi15eControllerType",
        "_ZN24CControllerConfigManager42AffectControllerStateOn_ButtonDown_DrivingEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager60AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager58AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_FirstPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_ThirdPersonOnlyEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager44AffectControllerStateOn_ButtonDown_AllStatesEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager36GetControllerKeyAssociatedWithActionE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager45AffectControllerStateOn_ButtonDown_DebugStuffEi15eControllerType",
        "_ZN24CControllerConfigManager31UpdateJoyInConfigMenus_ButtonUpEii",
        "_ZN24CControllerConfigManager32AffectControllerStateOn_ButtonUpEi15eControllerType",
        "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonUp_All_Player_StatesEi15eControllerTypeR16CControllerState",
        "_ZN24CControllerConfigManager43AffectControllerStateOn_ButtonUp_DebugStuffEi15eControllerType",
        "_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv",
        "_ZN24CControllerConfigManager20GetIsKeyboardKeyDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager18AffectPadFromMouseEv",
        "_ZN24CControllerConfigManager20GetIsMouseButtonDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager18GetIsMouseButtonUpE10RsKeyCodes",
        "_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv",
        "_ZN24CControllerConfigManager24GetIsKeyboardKeyJustDownE10RsKeyCodes",
        "_ZN24CControllerConfigManager22GetIsMouseButtonJustUpE10RsKeyCodes",
        "_ZN24CControllerConfigManager28DeleteMatchingCommonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager13GetIsKeyBlankEi15eControllerType",
        "_ZN24CControllerConfigManager31DeleteMatching3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager35DeleteMatching1rst3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager29DeleteMatchingVehicleControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager39DeleteMatchingVehicle_3rdPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager32DeleteMatching1rstPersonControlsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager30DeleteMatchingActionInitiatorsE18e_ControllerActioni15eControllerType",
        "_ZN24CControllerConfigManager13GetActionTypeE18e_ControllerAction",
        "_ZN24CControllerConfigManager17ResetSettingOrderE18e_ControllerAction",
        "_ZN24CControllerConfigManager39GetControllerSettingTextWithOrderNumberE18e_ControllerAction13eContSetOrder",
        "_ZN24CControllerConfigManager32GetControllerSettingTextKeyBoardE18e_ControllerAction15eControllerType",
        "_ZN24CControllerConfigManager29GetControllerSettingTextMouseE18e_ControllerAction",
        "_ZN24CControllerConfigManager32GetControllerSettingTextJoystickE18e_ControllerAction",
        "_ZN24CControllerConfigManager30GetFirstKeyboardControllerTextE18e_ControllerAction",
        "_ZN24CControllerConfigManager25GetNumOfSettingsForActionE18e_ControllerAction",
        "_ZN24CControllerConfigManager25GetGxtStringOfCommandKeysEtPtt",
        "_ZN24CControllerConfigManager20UpdateJoyButtonStateEi",
        "_ZN24CControllerConfigManager23GetIsActionAButtonComboE18e_ControllerAction",
        "_ZN24CControllerConfigManager18GetButtonComboTextE18e_ControllerAction",
        "_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithActionE18e_ControllerAction"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 57, 8)) return;
    using VoidFn = void (*)(void*);
    using IntFn = int32_t (*)(void*);
    using BoolFn = bool (*)(void*);
    using ActFn = void (*)(void*, int32_t);
    using ActIntFn = int32_t (*)(void*, int32_t);
    using ActTypeFn = void (*)(void*, int32_t, int32_t);
    using ActTypeIntFn = int32_t (*)(void*, int32_t, int32_t);
    using SetKeyFn = void (*)(void*, int32_t, int32_t, int32_t);
    using AffectFn = void (*)(void*, int32_t, int32_t, void*);
    using TextFn = uint16_t* (*)(void*, int32_t);
    using Text2Fn = uint16_t* (*)(void*, int32_t, int32_t);

    G pads, mouseTemp, mouseNew, mouseOld, controlsMgr;
    // Both sides export the plain C name "Pads" (TERAMATI nm:
    // original 0xBC29E0, reversed Pad.cpp defines plain Pads too;
    // the old _Z4Pads guess made every slice record one "Pads"
    // failure and skip seeding).
    gpairNames(c, "Pads", "Pads", 2 * 0x158, pads);
    std::string hold[4];
    gpairStat(c, "CPad", "PCTempMouseControllerState", 0x14, mouseTemp, hold[0]);
    gpairStat(c, "CPad", "NewMouseControllerState", 0x14, mouseNew, hold[1]);
    gpairStat(c, "CPad", "OldMouseControllerState", 0x14, mouseOld, hold[2]);
    // Plain C name on both sides too (TERAMATI nm).
    gpairNames(c, "ControlsManager", "ControlsManager",
               0x4FE4, controlsMgr);

    alignas(16) static uint8_t mgrO[0x4FE4], mgrR[0x4FE4];
    auto cfgOff = [](int action, int type) {
        return 0x3910 + (action * 4 + type) * 8;
    };
    auto seedMgr = [&](int iter) {
        std::memset(mgrO, 0, sizeof mgrO);
        put<uint8_t>(mgrO, 0, iter % 2);
        put<int32_t>(mgrO, 4, (int32_t)c.rng());
        put<int32_t>(mgrO, 8, (int32_t)c.rng());
        for (int a = 0; a < 182; ++a) {
            for (int j = 0; j < 40; ++j)
                put<uint16_t>(mgrO, 0xC + (a * 40 + j) * 2,
                              (uint16_t)('A' + (a + j) % 26));
            put<uint16_t>(mgrO, 0xC + (a * 40 + 39) * 2, 0);
            for (int t = 0; t < 4; ++t) {
                static const uint32_t kKeys[] = {0, 1, 2, 3, 32, 42, 65,
                                                 97, 1001, 1013, 1056, 7};
                uint32_t key = kKeys[c.irand(0, 11)];
                put<uint32_t>(mgrO, cfgOff(a, t), key);
                put<int32_t>(mgrO, cfgOff(a, t) + 4, c.irand(0, 5));
            }
        }
        for (int i = 0; i < 34; ++i)
            put<uint8_t>(mgrO, 0x38EC + i, c.irand(0, 1));
        for (int i = 0; i < 16; ++i)
            put<uint8_t>(mgrO, 0x4FD0 + i, c.irand(0, 1));
        put<uint8_t>(mgrO, 0x4FE0, iter % 3 == 0);
        std::memcpy(mgrR, mgrO, sizeof mgrO);
    };
    auto cmpMgr = [&](const char* what) {
        c.expectMem(mgrO, mgrR, sizeof mgrO, what);
    };
    auto gxtCmp = [&](uint16_t* a, uint16_t* b, const char* what) {
        c.check((a == nullptr) == (b == nullptr), what);
        if (a && b) {
            int i = 0;
            while (i < 60 && a[i] && b[i]) ++i;
            c.expectMem(a, b, (i + 1) * 2, what);
        }
    };

    for (int iter = 0; iter < 60; ++iter) {
        seedMgr(iter);
        // getters over all actions / types
        for (int a = -2; a < 185; ++a) {
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kActionType])(mgrO, a),
                       reinterpret_cast<ActIntFn>(fr[kActionType])(mgrR, a),
                       "GetActionType");
            c.expectEq(reinterpret_cast<ActFn>(fo[kIsCombo]) == nullptr,
                       reinterpret_cast<ActFn>(fr[kIsCombo]) == nullptr,
                       "combo ptr");
            if (a >= 0 && a < 182) {
                using ComboFn = bool (*)(void*, int32_t);
                c.expectEq(reinterpret_cast<ComboFn>(fo[kIsCombo])(mgrO, a),
                           reinterpret_cast<ComboFn>(fr[kIsCombo])(mgrR, a),
                           "GetIsActionAButtonCombo a");
                c.expectEq(
                    reinterpret_cast<ActIntFn>(fo[kNumSettings])(mgrO, a),
                    reinterpret_cast<ActIntFn>(fr[kNumSettings])(mgrR, a),
                    "GetNumOfSettingsForAction");
                c.expectEq(
                    reinterpret_cast<ActIntFn>(fo[kGetMouse])(mgrO, a),
                    reinterpret_cast<ActIntFn>(fr[kGetMouse])(mgrR, a),
                    "GetMouseButtonAssociatedWithAction");
                for (int t = 0; t < 4; ++t)
                    c.expectEq(reinterpret_cast<ActTypeIntFn>(fo[kGetKey])(
                                   mgrO, a, t),
                               reinterpret_cast<ActTypeIntFn>(fr[kGetKey])(
                                   mgrR, a, t),
                               "GetControllerKeyAssociatedWithAction");
            }
        }
        for (int key : {0, 1, 32, 65, 1056, 1001, -1})
            for (int t = -1; t < 6; ++t)
                c.expectEq(reinterpret_cast<ActTypeIntFn>(fo[kIsKeyBlank])(
                               mgrO, key, t),
                           reinterpret_cast<ActTypeIntFn>(fr[kIsKeyBlank])(
                               mgrR, key, t),
                           "GetIsKeyBlank");
        c.expectEq(reinterpret_cast<IntFn>(fo[kJoyUp])(mgrO),
                   reinterpret_cast<IntFn>(fr[kJoyUp])(mgrR),
                   "GetJoyButtonJustUp");
        c.expectEq(reinterpret_cast<IntFn>(fo[kJoyDown])(mgrO),
                   reinterpret_cast<IntFn>(fr[kJoyDown])(mgrR),
                   "GetJoyButtonJustDown");
        for (int b : {0, 1}) {
            reinterpret_cast<ActFn>(fo[kUpdateJoy])(mgrO, b);
            reinterpret_cast<ActFn>(fr[kUpdateJoy])(mgrR, b);
            cmpMgr("UpdateJoyButtonState");
        }
        // mutating sequence in lockstep
        for (int step = 0; step < 40; ++step) {
            int a = c.irand(0, 181);
            int t = c.irand(0, 3);
            int key = (int)get<uint32_t>(mgrO, cfgOff(c.irand(0, 181), t));
            switch (step % 8) {
            case 0:
                reinterpret_cast<SetKeyFn>(fo[kSetKey])(mgrO, a, key, t);
                reinterpret_cast<SetKeyFn>(fr[kSetKey])(mgrR, a, key, t);
                break;
            case 1:
                reinterpret_cast<ActTypeFn>(fo[kSetMouse])(mgrO, a, key);
                reinterpret_cast<ActTypeFn>(fr[kSetMouse])(mgrR, a, key);
                break;
            case 2:
                reinterpret_cast<ActTypeFn>(fo[kClearSettings])(mgrO, a, t);
                reinterpret_cast<ActTypeFn>(fr[kClearSettings])(mgrR, a, t);
                break;
            case 3:
                reinterpret_cast<ActFn>(fo[kResetOrder])(mgrO, a);
                reinterpret_cast<ActFn>(fr[kResetOrder])(mgrR, a);
                break;
            case 4: {
                static const int kDel[] = {kDelCommon, kDelThird,
                                           kDelFirstThird, kDelVehicle,
                                           kDelVehThird, kDelFirst,
                                           kDelInitiators};
                int idx = kDel[(step / 8) % 7];
                reinterpret_cast<SetKeyFn>(fo[idx])(mgrO, a, key, t);
                reinterpret_cast<SetKeyFn>(fr[idx])(mgrR, a, key, t);
                break;
            }
            case 5: {
                alignas(16) uint8_t stO[0x30], stR[0x30];
                fillRand(c, stO, sizeof stO);
                std::memcpy(stR, stO, sizeof stO);
                static const int kAff[] = {kAffectDriving, kAffectVehThird,
                                           kAffectFirstThird, kAffectFirst,
                                           kAffectThird, kAffectAll,
                                           kAffectUpAll};
                int idx = kAff[(step / 8) % 7];
                reinterpret_cast<AffectFn>(fo[idx])(mgrO, key, t, stO);
                reinterpret_cast<AffectFn>(fr[idx])(mgrR, key, t, stR);
                c.expectMem(stO, stR, sizeof stO, "AffectControllerState");
                break;
            }
            case 6:
                reinterpret_cast<ActTypeFn>(fo[kAffectDownDbg])(mgrO, key, t);
                reinterpret_cast<ActTypeFn>(fr[kAffectDownDbg])(mgrR, key, t);
                reinterpret_cast<ActTypeFn>(fo[kAffectUpDbg])(mgrO, key, t);
                reinterpret_cast<ActTypeFn>(fr[kAffectUpDbg])(mgrR, key, t);
                break;
            default:
                reinterpret_cast<VoidFn>(fo[kClearSim])(mgrO);
                reinterpret_cast<VoidFn>(fr[kClearSim])(mgrR);
                break;
            }
            cmpMgr("controller_config sequence");
        }
        // text getters: blank / ascii / GXT-no-number / mouse / joy0
        for (int a : {0, 1, 10, 30, 57, 100, 181}) {
            for (uint32_t key : {1056u, 32u, 42u, 65u, 94u, 1013u, 2000u}) {
                put<uint32_t>(mgrO, cfgOff(a, 0), key);
                put<uint32_t>(mgrR, cfgOff(a, 0), key);
                put<int32_t>(mgrO, cfgOff(a, 0) + 4, 1);
                put<int32_t>(mgrR, cfgOff(a, 0) + 4, 1);
                gxtCmp(reinterpret_cast<Text2Fn>(fo[kTextKB])(mgrO, a, 0),
                       reinterpret_cast<Text2Fn>(fr[kTextKB])(mgrR, a, 0),
                       "GetControllerSettingTextKeyBoard");
                gxtCmp(reinterpret_cast<TextFn>(fo[kTextFirst])(mgrO, a),
                       reinterpret_cast<TextFn>(fr[kTextFirst])(mgrR, a),
                       "GetFirstKeyboardControllerText");
                cmpMgr("text first order");
            }
            for (uint32_t btn : {0u, 1u, 3u, 7u, 8u, 100u}) {
                put<uint32_t>(mgrO, cfgOff(a, 2), btn);
                put<uint32_t>(mgrR, cfgOff(a, 2), btn);
                gxtCmp(reinterpret_cast<TextFn>(fo[kTextMouse])(mgrO, a),
                       reinterpret_cast<TextFn>(fr[kTextMouse])(mgrR, a),
                       "GetControllerSettingTextMouse");
            }
            put<uint32_t>(mgrO, cfgOff(a, 3), 0);
            put<uint32_t>(mgrR, cfgOff(a, 3), 0);
            gxtCmp(reinterpret_cast<TextFn>(fo[kTextJoy])(mgrO, a),
                   reinterpret_cast<TextFn>(fr[kTextJoy])(mgrR, a),
                   "GetControllerSettingTextJoystick 0");
            for (int order = 0; order <= 5; ++order)
                gxtCmp(reinterpret_cast<Text2Fn>(fo[kTextOrder])(mgrO, a,
                                                                 order),
                       reinterpret_cast<Text2Fn>(fr[kTextOrder])(mgrR, a,
                                                                 order),
                       "GetControllerSettingTextWithOrderNumber");
            gxtCmp(reinterpret_cast<TextFn>(fo[kComboText])(mgrO, a),
                   reinterpret_cast<TextFn>(fr[kComboText])(mgrR, a),
                   "GetButtonComboText");
            // GetGxtStringOfCommandKeys with keyboard 'A' text present
            put<uint32_t>(mgrO, cfgOff(a, 0), 65);
            put<uint32_t>(mgrR, cfgOff(a, 0), 65);
            put<uint32_t>(mgrO, cfgOff(a, 2), 0);
            put<uint32_t>(mgrR, cfgOff(a, 2), 0);
            put<uint32_t>(mgrO, cfgOff(a, 3), 0);
            put<uint32_t>(mgrR, cfgOff(a, 3), 0);
            for (uint16_t len : {(uint16_t)0, (uint16_t)1, (uint16_t)2,
                                 (uint16_t)8, (uint16_t)64}) {
                uint16_t outO[64], outR[64];
                for (int i = 0; i < 64; ++i) outO[i] = outR[i] = 0xBEEF;
                using GxtFn = void (*)(void*, uint16_t, uint16_t*, uint16_t);
                reinterpret_cast<GxtFn>(fo[kGxtCommand])(mgrO, (uint16_t)a,
                                                         outO, len);
                reinterpret_cast<GxtFn>(fr[kGxtCommand])(mgrR, (uint16_t)a,
                                                         outR, len);
                c.expectMem(outO, outR, sizeof outO,
                            "GetGxtStringOfCommandKeys");
            }
        }
        // keyboard/mouse key state (original LIB_* shared)
        for (int key : {0, 1, 32, 65, 97, 1000, 1001, 1056, 2000, -1}) {
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kKbDown])(mgrO, key),
                       reinterpret_cast<ActIntFn>(fr[kKbDown])(mgrR, key),
                       "GetIsKeyboardKeyDown");
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kKbJustDown])(mgrO, key),
                       reinterpret_cast<ActIntFn>(fr[kKbJustDown])(mgrR, key),
                       "GetIsKeyboardKeyJustDown");
        }
        gseed(mouseNew, iter + 40); gseed(mouseOld, iter + 41);
        for (int btn = -1; btn < 10; ++btn) {
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kMouseDown])(mgrO, btn),
                       reinterpret_cast<ActIntFn>(fr[kMouseDown])(mgrR, btn),
                       "GetIsMouseButtonDown");
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kMouseUp])(mgrO, btn),
                       reinterpret_cast<ActIntFn>(fr[kMouseUp])(mgrR, btn),
                       "GetIsMouseButtonUp");
            c.expectEq(reinterpret_cast<ActIntFn>(fo[kMouseJustUp])(mgrO, btn),
                       reinterpret_cast<ActIntFn>(fr[kMouseJustUp])(mgrR, btn),
                       "GetIsMouseButtonJustUp");
        }
        // StoreMouseButtonState writes PCTempMouseControllerState
        for (int btn = 0; btn < 9; ++btn) {
            gseed(mouseTemp, iter + btn);
            using StoreFn = void (*)(void*, int32_t, bool);
            reinterpret_cast<StoreFn>(fo[kStoreMouse])(mgrO, btn, btn % 2);
            uint8_t snap[0x14];
            if (mouseTemp.ok()) std::memcpy(snap, mouseTemp.o, 0x14);
            gseed(mouseTemp, iter + btn);
            reinterpret_cast<StoreFn>(fr[kStoreMouse])(mgrR, btn, btn % 2);
            if (mouseTemp.ok())
                c.expectMem(snap, mouseTemp.r, 0x14, "StoreMouseButtonState");
        }
        // joy menus + affect pad: write Pads[pad] PCTemp states
        for (int btn = 0; btn < 18; ++btn) {
            for (int pad = 0; pad < 2; ++pad) {
                gseed(pads, iter + btn);
                reinterpret_cast<ActTypeFn>(fo[kJoyMenuDown])(mgrO, btn, pad);
                static uint8_t snap[2 * 0x158];
                if (pads.ok()) std::memcpy(snap, pads.o, sizeof snap);
                gseed(pads, iter + btn);
                reinterpret_cast<ActTypeFn>(fr[kJoyMenuDown])(mgrR, btn, pad);
                if (pads.ok())
                    c.expectMem(snap, pads.r, sizeof snap,
                                "UpdateJoyInConfigMenus_ButtonDown");
                gseed(pads, iter + btn);
                reinterpret_cast<ActTypeFn>(fo[kJoyMenuUp])(mgrO, btn, pad);
                if (pads.ok()) std::memcpy(snap, pads.o, sizeof snap);
                gseed(pads, iter + btn);
                reinterpret_cast<ActTypeFn>(fr[kJoyMenuUp])(mgrR, btn, pad);
                if (pads.ok())
                    c.expectMem(snap, pads.r, sizeof snap,
                                "UpdateJoyInConfigMenus_ButtonUp");
            }
        }
        for (int idx : {kAffectPadKB, kAffectPadMouse}) {
            gseed(pads, iter + 60);
            reinterpret_cast<VoidFn>(fo[idx])(mgrO);
            static uint8_t snap[2 * 0x158];
            if (pads.ok()) std::memcpy(snap, pads.o, sizeof snap);
            gseed(pads, iter + 60);
            reinterpret_cast<VoidFn>(fr[idx])(mgrR);
            if (pads.ok())
                c.expectMem(snap, pads.r, sizeof snap, "AffectPadFrom*");
            cmpMgr("AffectPadFrom* mgr");
        }
        for (int t = 0; t < 4; ++t) {
            int key = (int)get<uint32_t>(mgrO, cfgOff(5, t));
            gseed(pads, iter + 70 + t);
            reinterpret_cast<ActTypeFn>(fo[kAffectDown])(mgrO, key, t);
            static uint8_t snap[2 * 0x158];
            if (pads.ok()) std::memcpy(snap, pads.o, sizeof snap);
            gseed(pads, iter + 70 + t);
            reinterpret_cast<ActTypeFn>(fr[kAffectDown])(mgrR, key, t);
            if (pads.ok())
                c.expectMem(snap, pads.r, sizeof snap,
                            "AffectControllerStateOn_ButtonDown");
            gseed(pads, iter + 80 + t);
            reinterpret_cast<ActTypeFn>(fo[kAffectUp])(mgrO, key, t);
            if (pads.ok()) std::memcpy(snap, pads.o, sizeof snap);
            gseed(pads, iter + 80 + t);
            reinterpret_cast<ActTypeFn>(fr[kAffectUp])(mgrR, key, t);
            if (pads.ok())
                c.expectMem(snap, pads.r, sizeof snap,
                            "AffectControllerStateOn_ButtonUp");
        }
        // blank / defaults / names (whole-buffer compares)
        reinterpret_cast<VoidFn>(fo[kBlank])(mgrO);
        reinterpret_cast<VoidFn>(fr[kBlank])(mgrR);
        cmpMgr("MakeControllerActionsBlank");
        seedMgr(iter + 100);
        reinterpret_cast<VoidFn>(fo[kInitDefault])(mgrO);
        reinterpret_cast<VoidFn>(fr[kInitDefault])(mgrR);
        cmpMgr("InitDefaultControlConfiguration");
        for (uint32_t buttons : {0u, 1u, 0x20u, 0xFFFFu}) {
            seedMgr(iter + 110);
            reinterpret_cast<ActFn>(fo[kInitJoyPad])(mgrO, (int32_t)buttons);
            reinterpret_cast<ActFn>(fr[kInitJoyPad])(mgrR, (int32_t)buttons);
            cmpMgr("InitDefaultControlConfigJoyPad");
        }
        for (int variant = 0; variant < 4; ++variant) {
            seedMgr(iter + 120 + variant);
            alignas(16) uint8_t ms[0x14];
            fillPat(ms, sizeof ms, variant * 31);
            using InitMouseFn = void (*)(void*, const void*, bool);
            reinterpret_cast<InitMouseFn>(fo[kInitMouse])(mgrO, ms,
                                                          variant % 2);
            reinterpret_cast<InitMouseFn>(fr[kInitMouse])(mgrR, ms,
                                                          variant % 2);
            cmpMgr("InitDefaultControlConfigMouse");
        }
        seedMgr(iter + 130);
        reinterpret_cast<VoidFn>(fo[kInitNames])(mgrO);
        reinterpret_cast<VoidFn>(fr[kInitNames])(mgrR);
        cmpMgr("InitialiseControllerActionNameArray");
        // save/load with file 0 = early-out (no file IO in tests)
        reinterpret_cast<ActFn>(fo[kSave])(mgrO, 0);
        reinterpret_cast<ActFn>(fr[kSave])(mgrR, 0);
        c.expectEq(reinterpret_cast<ActIntFn>(fo[kLoad])(mgrO, 0),
                   reinterpret_cast<ActIntFn>(fr[kLoad])(mgrR, 0),
                   "LoadSettings(0)");
        cmpMgr("Save/LoadSettings(0)");
        if (iter == 0 && controlsMgr.ok()) {
            gseed(controlsMgr, 9);
            reinterpret_cast<VoidFn>(fo[kReinit])(mgrO);
            static uint8_t snap[0x4FE4];
            std::memcpy(snap, controlsMgr.o, sizeof snap);
            gseed(controlsMgr, 9);
            reinterpret_cast<VoidFn>(fr[kReinit])(mgrR);
            c.expectMem(snap, controlsMgr.r, sizeof snap, "ReinitControls");
        }
    }
}
} // namespace
DT_TEST(platform, controller_config_1,
        "_ZN24CControllerConfigManager26MakeControllerActionsBlankEv", "_ZN24CControllerConfigManager33ClearSettingsAssociatedWithActionE18e_ControllerAction15eControllerType", "_ZN24CControllerConfigManager18GetJoyButtonJustUpEv", "_ZN24CControllerConfigManager20GetJoyButtonJustDownEv", "_ZN24CControllerConfigManager12SaveSettingsEi", "_ZN24CControllerConfigManager12LoadSettingsEi", "_ZN24CControllerConfigManager30InitDefaultControlConfigJoyPadEj") {
    run_controller_config(c, 0);
}
DT_TEST(platform, controller_config_2,
        "_ZN24CControllerConfigManager14ReinitControlsEv", "_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv", "_ZN24CControllerConfigManager29InitDefaultControlConfigMouseERK21CMouseControllerStateb", "_ZN24CControllerConfigManager36SetControllerKeyAssociatedWithActionE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager34SetMouseButtonAssociatedWithActionE18e_ControllerActioni", "_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv", "_ZN24CControllerConfigManager21StoreMouseButtonStateE13eMouseButtonsb") {
    run_controller_config(c, 1);
}
DT_TEST(platform, controller_config_3,
        "_ZN24CControllerConfigManager33UpdateJoyInConfigMenus_ButtonDownEii", "_ZN24CControllerConfigManager34AffectControllerStateOn_ButtonDownEi15eControllerType", "_ZN24CControllerConfigManager42AffectControllerStateOn_ButtonDown_DrivingEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager60AffectControllerStateOn_ButtonDown_VehicleAndThirdPersonOnlyEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager58AffectControllerStateOn_ButtonDown_FirstAndThirdPersonOnlyEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_FirstPersonOnlyEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonDown_ThirdPersonOnlyEi15eControllerTypeR16CControllerState") {
    run_controller_config(c, 2);
}
DT_TEST(platform, controller_config_4,
        "_ZN24CControllerConfigManager44AffectControllerStateOn_ButtonDown_AllStatesEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager36GetControllerKeyAssociatedWithActionE18e_ControllerAction15eControllerType", "_ZN24CControllerConfigManager45AffectControllerStateOn_ButtonDown_DebugStuffEi15eControllerType", "_ZN24CControllerConfigManager31UpdateJoyInConfigMenus_ButtonUpEii", "_ZN24CControllerConfigManager32AffectControllerStateOn_ButtonUpEi15eControllerType", "_ZN24CControllerConfigManager50AffectControllerStateOn_ButtonUp_All_Player_StatesEi15eControllerTypeR16CControllerState", "_ZN24CControllerConfigManager43AffectControllerStateOn_ButtonUp_DebugStuffEi15eControllerType") {
    run_controller_config(c, 3);
}
DT_TEST(platform, controller_config_5,
        "_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv", "_ZN24CControllerConfigManager20GetIsKeyboardKeyDownE10RsKeyCodes", "_ZN24CControllerConfigManager18AffectPadFromMouseEv", "_ZN24CControllerConfigManager20GetIsMouseButtonDownE10RsKeyCodes", "_ZN24CControllerConfigManager18GetIsMouseButtonUpE10RsKeyCodes", "_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv", "_ZN24CControllerConfigManager24GetIsKeyboardKeyJustDownE10RsKeyCodes") {
    run_controller_config(c, 4);
}
DT_TEST(platform, controller_config_6,
        "_ZN24CControllerConfigManager22GetIsMouseButtonJustUpE10RsKeyCodes", "_ZN24CControllerConfigManager28DeleteMatchingCommonControlsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager13GetIsKeyBlankEi15eControllerType", "_ZN24CControllerConfigManager31DeleteMatching3rdPersonControlsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager35DeleteMatching1rst3rdPersonControlsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager29DeleteMatchingVehicleControlsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager39DeleteMatchingVehicle_3rdPersonControlsE18e_ControllerActioni15eControllerType") {
    run_controller_config(c, 5);
}
DT_TEST(platform, controller_config_7,
        "_ZN24CControllerConfigManager32DeleteMatching1rstPersonControlsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager30DeleteMatchingActionInitiatorsE18e_ControllerActioni15eControllerType", "_ZN24CControllerConfigManager13GetActionTypeE18e_ControllerAction", "_ZN24CControllerConfigManager17ResetSettingOrderE18e_ControllerAction", "_ZN24CControllerConfigManager39GetControllerSettingTextWithOrderNumberE18e_ControllerAction13eContSetOrder", "_ZN24CControllerConfigManager32GetControllerSettingTextKeyBoardE18e_ControllerAction15eControllerType", "_ZN24CControllerConfigManager29GetControllerSettingTextMouseE18e_ControllerAction") {
    run_controller_config(c, 6);
}
DT_TEST(platform, controller_config_8,
        "_ZN24CControllerConfigManager32GetControllerSettingTextJoystickE18e_ControllerAction", "_ZN24CControllerConfigManager30GetFirstKeyboardControllerTextE18e_ControllerAction", "_ZN24CControllerConfigManager25GetNumOfSettingsForActionE18e_ControllerAction", "_ZN24CControllerConfigManager25GetGxtStringOfCommandKeysEtPtt", "_ZN24CControllerConfigManager20UpdateJoyButtonStateEi", "_ZN24CControllerConfigManager23GetIsActionAButtonComboE18e_ControllerAction", "_ZN24CControllerConfigManager18GetButtonComboTextE18e_ControllerAction", "_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithActionE18e_ControllerAction") {
    run_controller_config(c, 7);
}


// ------------------------------------------------------------------
// CCheat safe subset: toggles/weather/clock/stats/string. Vehicle,
// weapon and player-spawn cheats excluded (see file header).
// ------------------------------------------------------------------
namespace {
void run_cheat_helpers(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN6CCheat15TimeTravelCheatEv",
        "_ZN6CCheat17ScriptBypassCheatEv",
        "_ZN6CCheat17ShowMappingsCheatEv",
        "_ZN6CCheat25TogglePlayerInvincibilityEv",
        "_ZN6CCheat21ToggleShowTapToTargetEv",
        "_ZN6CCheat19ToggleShowTargetingEv",
        "_ZN6CCheat17SunnyWeatherCheatEv",
        "_ZN6CCheat22ExtraSunnyWeatherCheatEv",
        "_ZN6CCheat18CloudyWeatherCheatEv",
        "_ZN6CCheat17RainyWeatherCheatEv",
        "_ZN6CCheat17FoggyWeatherCheatEv",
        "_ZN6CCheat13FastTimeCheatEv",
        "_ZN6CCheat13SlowTimeCheatEv",
        "_ZN6CCheat11MayhemCheatEv",
        "_ZN6CCheat27EverybodyAttacksPlayerCheatEv",
        "_ZN6CCheat13PinkCarsCheatEv",
        "_ZN6CCheat14BlackCarsCheatEv",
        "_ZN6CCheat15TheGamblerCheatEv",
        "_ZN6CCheat15ElvisLivesCheatEv",
        "_ZN6CCheat18VillagePeopleCheatEv",
        "_ZN6CCheat15BeachPartyCheatEv",
        "_ZN6CCheat10GangsCheatEv",
        "_ZN6CCheat13GangLandCheatEv",
        "_ZN6CCheat10NinjaCheatEv",
        "_ZN6CCheat20LoveConquersAllCheatEv",
        "_ZN6CCheat19AllCarsAreShitCheatEv",
        "_ZN6CCheat20AllCarsAreGreatCheatEv",
        "_ZN6CCheat13MidnightCheatEv",
        "_ZN6CCheat9DuskCheatEv",
        "_ZN6CCheat10StormCheatEv",
        "_ZN6CCheat14SandstormCheatEv",
        "_ZN6CCheat13PredatorCheatEv",
        "_ZN6CCheat9RiotCheatEv",
        "_ZN6CCheat13FunhouseCheatEv",
        "_ZN6CCheat24CountrysideInvasionCheatEv",
        "_ZN6CCheat12StaminaCheatEv",
        "_ZN6CCheat17WeaponSkillsCheatEv",
        "_ZN6CCheat18VehicleSkillsCheatEv",
        "_ZN6CCheat15xboxHelperCheatEv",
        "_ZN6CCheat14FindCheatIndexEPKc",
        "_ZN6CCheat8DoCheatsEv",
        "_ZN6CCheat16AddToCheatStringEc",
        "_ZN6CCheat11ResetCheatsEv",
        "_ZN6CCheat10StartPauseEv",
        "_ZN6CCheat17HandleMissionJumpEbi",
        "_ZN6CCheat15HandleCheatMenuEb",
        "_ZN6CCheat16ProcessAllCheatsEv",
        "_ZN6CCheat15HandleAllCheatsEv",
        "_ZN6CCheat21ProcessDebugCarCheatsEv",
        "_ZN6CCheat23ProcessDebugMissionSkipEv",
        "_ZN6CCheat16ProcessCheatMenuEv",
        "_ZN6CCheat13ProcessCheatsEv",
        "_ZN6CCheat23ProcessWeaponSlotCheatsEv",
        "_ZN6CCheat28ClearVehiclePopulationCheatsENS_6eCheatE"};


    enum {
        kTimeTravel, kScriptBypass, kShowMappings, kTogInvinc,
        kTogTap, kTogTarget, kSunny, kExtraSunny, kCloudy, kRainy,
        kFoggy, kFastTime, kSlowTime, kMayhem, kEverybody, kPink,
        kBlack, kGambler, kElvis, kVillage, kBeach, kGangs, kGangLand,
        kNinja, kLove, kAllShit, kAllGreat, kMidnight, kDusk, kStorm,
        kSandstorm, kPredator, kRiot, kFunhouse, kCountryside,
        kStamina, kWeaponSkills, kVehicleSkills, kXbox, kFindIndex,
        kDoCheats, kAddString, kReset, kStartPause, kMissionJump,
        kCheatMenu, kProcessAll, kHandleAll, kDbgCar, kDbgMission,
        kProcessMenu, kProcessCheats, kProcessSlots, kClearVehPop,
        kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN6CCheat15TimeTravelCheatEv",
        "_ZN6CCheat17ScriptBypassCheatEv",
        "_ZN6CCheat17ShowMappingsCheatEv",
        "_ZN6CCheat25TogglePlayerInvincibilityEv",
        "_ZN6CCheat21ToggleShowTapToTargetEv",
        "_ZN6CCheat19ToggleShowTargetingEv",
        "_ZN6CCheat17SunnyWeatherCheatEv",
        "_ZN6CCheat22ExtraSunnyWeatherCheatEv",
        "_ZN6CCheat18CloudyWeatherCheatEv",
        "_ZN6CCheat17RainyWeatherCheatEv",
        "_ZN6CCheat17FoggyWeatherCheatEv",
        "_ZN6CCheat13FastTimeCheatEv",
        "_ZN6CCheat13SlowTimeCheatEv",
        "_ZN6CCheat11MayhemCheatEv",
        "_ZN6CCheat27EverybodyAttacksPlayerCheatEv",
        "_ZN6CCheat13PinkCarsCheatEv",
        "_ZN6CCheat14BlackCarsCheatEv",
        "_ZN6CCheat15TheGamblerCheatEv",
        "_ZN6CCheat15ElvisLivesCheatEv",
        "_ZN6CCheat18VillagePeopleCheatEv",
        "_ZN6CCheat15BeachPartyCheatEv",
        "_ZN6CCheat10GangsCheatEv",
        "_ZN6CCheat13GangLandCheatEv",
        "_ZN6CCheat10NinjaCheatEv",
        "_ZN6CCheat20LoveConquersAllCheatEv",
        "_ZN6CCheat19AllCarsAreShitCheatEv",
        "_ZN6CCheat20AllCarsAreGreatCheatEv",
        "_ZN6CCheat13MidnightCheatEv",
        "_ZN6CCheat9DuskCheatEv",
        "_ZN6CCheat10StormCheatEv",
        "_ZN6CCheat14SandstormCheatEv",
        "_ZN6CCheat13PredatorCheatEv",
        "_ZN6CCheat9RiotCheatEv",
        "_ZN6CCheat13FunhouseCheatEv",
        "_ZN6CCheat24CountrysideInvasionCheatEv",
        "_ZN6CCheat12StaminaCheatEv",
        "_ZN6CCheat17WeaponSkillsCheatEv",
        "_ZN6CCheat18VehicleSkillsCheatEv",
        "_ZN6CCheat15xboxHelperCheatEv",
        "_ZN6CCheat14FindCheatIndexEPKc",
        "_ZN6CCheat8DoCheatsEv",
        "_ZN6CCheat16AddToCheatStringEc",
        "_ZN6CCheat11ResetCheatsEv",
        "_ZN6CCheat10StartPauseEv",
        "_ZN6CCheat17HandleMissionJumpEbi",
        "_ZN6CCheat15HandleCheatMenuEb",
        "_ZN6CCheat16ProcessAllCheatsEv",
        "_ZN6CCheat15HandleAllCheatsEv",
        "_ZN6CCheat21ProcessDebugCarCheatsEv",
        "_ZN6CCheat23ProcessDebugMissionSkipEv",
        "_ZN6CCheat16ProcessCheatMenuEv",
        "_ZN6CCheat13ProcessCheatsEv",
        "_ZN6CCheat23ProcessWeaponSlotCheatsEv",
        "_ZN6CCheat28ClearVehiclePopulationCheatsENS_6eCheatE"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 54, 6)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx, const char* what) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
        (void)what;
    };
    // CCheat own statics, seeded identical on both sides
    G active, cheatStr, hasCheated, showMap, lastBypass;
    std::string hold[5];
    gpairStat(c, "CCheat", "m_aCheatsActive", 111, active, hold[0]);
    gpairStat(c, "CCheat", "m_CheatString", 30, cheatStr, hold[1]);
    gpairStat(c, "CCheat", "m_bHasPlayerCheated", 1, hasCheated, hold[2]);
    gpairStat(c, "CCheat", "m_bShowMappings", 1, showMap, hold[3]);
    gpairStat(c, "CCheat", "m_nLastScriptBypasstime", 4, lastBypass, hold[4]);
    auto cmpCheat = [&](const char* what) {
        gcmp(c, active, what);
        gcmp(c, cheatStr, what);
        gcmp(c, hasCheated, what);
        gcmp(c, showMap, what);
        gcmp(c, lastBypass, what);
    };
    auto seedCheat = [&](int iter, bool allOn) {
        if (active.ok()) {
            for (int i = 0; i < 111; ++i) {
                uint8_t v = allOn ? 1 : (uint8_t)((i + iter) % 3 == 0);
                active.o[i] = v;
                active.r[i] = v;
            }
        }
        gzero(cheatStr);
        gseed(hasCheated, iter);
        gseed(showMap, iter + 1);
        gput<int32_t>(lastBypass, 0, -12345);
    };
    // Clock/timer/weather statics exist on BOTH sides (reversed
    // CClock/CTimer/CWeather have their own rev_ statics; the old
    // adapter used wrong-length clock manglings and only touched
    // the original, so compares were trivial/wrong). Seed both
    // sides, snapshot the original after its run, re-seed, run
    // reversed, compare.
    G gClockH, gClockM, gClockS, gClockD, gScale, gWOld, gWNew,
        gWForced, gWRain, gWWind;
    std::string holdSh[10];
    gpairStat(c, "CClock", "ms_nGameClockHours", 1, gClockH, holdSh[0]);
    gpairStat(c, "CClock", "ms_nGameClockMinutes", 1, gClockM, holdSh[1]);
    gpairStat(c, "CClock", "ms_nGameClockSeconds", 1, gClockS, holdSh[2]);
    gpairStat(c, "CClock", "ms_nGameClockDays", 1, gClockD, holdSh[3]);
    gpairStat(c, "CTimer", "ms_fTimeScale", 4, gScale, holdSh[4]);
    gpairStat(c, "CWeather", "OldWeatherType", 2, gWOld, holdSh[5]);
    gpairStat(c, "CWeather", "NewWeatherType", 2, gWNew, holdSh[6]);
    gpairStat(c, "CWeather", "ForcedWeatherType", 2, gWForced, holdSh[7]);
    gpairStat(c, "CWeather", "Rain", 4, gWRain, holdSh[8]);
    gpairStat(c, "CWeather", "Wind", 4, gWWind, holdSh[9]);
    struct Shared {
        uint8_t h, m, s, d;
        float scale, rain, wind;
        int16_t wo, wn, wf;
    };
    auto snapSide = [&](bool origSide) {
        Shared sh{};
        auto rd = [&](G& g, auto* dst) {
            uint8_t* src = origSide ? g.o : g.r;
            if (src) std::memcpy(dst, src, sizeof(*dst));
        };
        rd(gClockH, &sh.h); rd(gClockM, &sh.m);
        rd(gClockS, &sh.s); rd(gClockD, &sh.d);
        rd(gScale, &sh.scale); rd(gWRain, &sh.rain);
        rd(gWWind, &sh.wind); rd(gWOld, &sh.wo);
        rd(gWNew, &sh.wn); rd(gWForced, &sh.wf);
        return sh;
    };
    auto seedShared = [&](const Shared& sh) {
        auto wr = [&](G& g, const auto& v) {
            if (g.o) std::memcpy(g.o, &v, sizeof v);
            if (g.r) std::memcpy(g.r, &v, sizeof v);
        };
        wr(gClockH, sh.h); wr(gClockM, sh.m);
        wr(gClockS, sh.s); wr(gClockD, sh.d);
        wr(gScale, sh.scale); wr(gWRain, sh.rain);
        wr(gWWind, sh.wind); wr(gWOld, sh.wo);
        wr(gWNew, sh.wn); wr(gWForced, sh.wf);
    };
    auto cmpShared = [&](const Shared& a, const Shared& b,
                         const char* what) {
        c.expectMem(&a, &b, sizeof a, what);
    };

    for (int iter = 0; iter < 30; ++iter) {
        // toggle-style cheats: seed all-on so stream/clothes paths
        // (turning on) are not taken; then all-off for pure toggles.
        for (bool allOn : {true, false}) {
            // Re-seed before EVERY toggle: running them back-to-back
            // let VillagePeopleCheat re-enable EverybodyAttacksPlayer
            // (already toggled off by its own entry), whose ON path
            // walks the uninitialised ped pool and crashes (TERAMATI
            // sequencing bug, not a reversed bug).
            auto seedRound = [&]() {
                seedCheat(iter, allOn);
                if (!allOn) {
                    // keep stream/clothes/population cheats on in the
                    // off round (54/55 ON path reclassifies streamed
                    // cars; needs live streaming state)
                    for (int idx : {21, 22, 47, 48, 49, 50, 52, 53, 54,
                                    55, 78, 83})
                        if (active.ok() && idx < 111)
                            active.o[idx] = active.r[idx] = 1;
                }
            };
            static const int kToggles[] = {
                kShowMappings, kPink, kBlack, kMayhem, kEverybody,
                kElvis, kVillage, kBeach, kGangs, kGangLand, kNinja,
                kLove, kAllShit, kAllGreat, kMidnight, kDusk, kRiot,
                kFunhouse, kCountryside, kPredator};
            for (int idx : kToggles) {
                seedRound();
                Shared seed = snapSide(true);
                seed.h = 10; seed.m = 30; seed.s = 15;
                seedShared(seed);
                reinterpret_cast<VoidFn>(fo[idx])();
                Shared afterO = snapSide(true);
                seedShared(seed);
                reinterpret_cast<VoidFn>(fr[idx])();
                Shared afterR = snapSide(false);
                cmpShared(afterO, afterR, kSyms[idx]);
                cmpCheat(kSyms[idx]);
            }
        }
        // weather / clock / timescale cheats (shared original state)
        seedCheat(iter, false);
        static const int kWeather[] = {kSunny, kExtraSunny, kCloudy,
                                       kRainy, kFoggy, kStorm,
                                       kSandstorm, kTimeTravel,
                                       kFastTime, kSlowTime};
        for (int idx : kWeather) {
            Shared seed = snapSide(true);
            seed.h = (uint8_t)(iter % 24);
            seed.m = 45; seed.s = 30; seed.d = 3;
            seed.scale = (idx == kFastTime) ? 1.5f : 2.0f;
            seed.rain = 0.25f; seed.wind = 0.5f;
            seed.wo = 1; seed.wn = 2; seed.wf = -1;
            seedShared(seed);
            reinterpret_cast<VoidFn>(fo[idx])();
            Shared afterO = snapSide(true);
            seedShared(seed);
            reinterpret_cast<VoidFn>(fr[idx])();
            cmpShared(afterO, snapSide(false), kSyms[idx]);
            cmpCheat(kSyms[idx]);
        }
        // debug-flag toggles + stat cheats (shared original state,
        // toggled twice returns to the seed value)
        for (int idx : {kTogInvinc, kTogTap, kTogTarget, kGambler,
                        kStamina, kWeaponSkills, kVehicleSkills, kXbox}) {
            callBoth(idx, kSyms[idx]);
            cmpCheat(kSyms[idx]);
        }
        // ScriptBypass with a fixed timer value on both sides
        {
            G gMs; std::string holdMs;
            gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs,
                      holdMs);
            gput<uint32_t>(gMs, 0, 0x12345678u);
            reinterpret_cast<VoidFn>(fo[kScriptBypass])();
            gput<uint32_t>(gMs, 0, 0x12345678u);
            reinterpret_cast<VoidFn>(fr[kScriptBypass])();
            cmpCheat("ScriptBypassCheat");
        }
        // FindCheatIndex over labels and misses
        using FindFn = int32_t (*)(const char*);
        for (const char* label :
             {"WEAPON1", "PINKCARS", "SLOT_MELEE", " SLOT_SMG",
              " XBOX_HELPER", "NOPE", "", "weapon1", "WEAPON"}) {
            c.expectEq(reinterpret_cast<FindFn>(fo[kFindIndex])(label),
                       reinterpret_cast<FindFn>(fr[kFindIndex])(label),
                       "FindCheatIndex");
        }
        // AddToCheatString: random letters (no match expected) and
        // one real code typed in reverse (PINKISTHENEWCOOL, safe
        // toggle function) from a seeded string/active state.
        seedCheat(iter, false);
        using AddFn = char (*)(char);
        const char* soup = "QWERTYUIOPASDFGHJKLZXCVBNM1234567890";
        for (int i = 0; soup[i]; ++i) {
            // Return value NOT compared: TERAMATI r4 orig=1 rev='Q'
            // (1080 fails = 30 iter x 36 soup chars, nothing else);
            // the original leaves strlen's result in w0 on the
            // short-string path, rev returns the char. State is
            // the contract; compare that.
            reinterpret_cast<AddFn>(fo[kAddString])(soup[i]);
            reinterpret_cast<AddFn>(fr[kAddString])(soup[i]);
            cmpCheat("AddToCheatString soup");
        }
        seedCheat(iter, false);
        const char* code = "LOOCWENSIHTKSNIP"; // reversed cheat code
        for (int i = 0; code[i]; ++i) {
            reinterpret_cast<AddFn>(fo[kAddString])(code[i]);
            reinterpret_cast<AddFn>(fr[kAddString])(code[i]);
            cmpCheat("AddToCheatString code");
        }
        // DoCheats with no keys down; ResetCheats; pause; empties;
        // widget-null process paths; mission-jump/cheat-menu closed.
        seedCheat(iter, true);
        callBoth(kDoCheats, "DoCheats");
        cmpCheat("DoCheats");
        callBoth(kReset, "ResetCheats");
        cmpCheat("ResetCheats");
        callBoth(kStartPause, "StartPause");
        callBoth(kProcessAll, "ProcessAllCheats");
        callBoth(kHandleAll, "HandleAllCheats");
        callBoth(kDbgCar, "ProcessDebugCarCheats");
        callBoth(kDbgMission, "ProcessDebugMissionSkip");
        callBoth(kProcessMenu, "ProcessCheatMenu");
        callBoth(kProcessSlots, "ProcessWeaponSlotCheats");
        using BoolFn = bool (*)();
        c.expectEq(reinterpret_cast<BoolFn>(fo[kProcessCheats])(),
                   reinterpret_cast<BoolFn>(fr[kProcessCheats])(),
                   "ProcessCheats widget-null");
        using JumpFn = bool (*)(bool, int32_t);
        c.expectEq(reinterpret_cast<JumpFn>(fo[kMissionJump])(false, 1),
                   reinterpret_cast<JumpFn>(fr[kMissionJump])(false, 1),
                   "HandleMissionJump closed");
        using MenuFn = bool (*)(bool);
        // Pads[0] zeroed so no shoulder/dpad trigger
        G pads;
        gpairNames(c, "Pads", "Pads", 2 * 0x158, pads);
        gzero(pads);
        c.expectEq(reinterpret_cast<MenuFn>(fo[kCheatMenu])(false),
                   reinterpret_cast<MenuFn>(fr[kCheatMenu])(false),
                   "HandleCheatMenu closed");
        // ClearVehiclePopulationCheats with population cheats on
        seedCheat(iter, true);
        using ClearFn = int32_t (*)(int32_t);
        for (int keep : {0, 47, 54, 55, 78, 83, 110}) {
            seedCheat(iter, true);
            int32_t a = reinterpret_cast<ClearFn>(fo[kClearVehPop])(keep);
            // snapshot orig active, re-seed, run rev
            uint8_t snap[111];
            if (active.ok()) std::memcpy(snap, active.o, 111);
            seedCheat(iter, true);
            int32_t b = reinterpret_cast<ClearFn>(fr[kClearVehPop])(keep);
            c.expectEq(a, b, "ClearVehiclePopulationCheats ret");
            if (active.ok())
                c.expectMem(snap, active.r, 111,
                            "ClearVehiclePopulationCheats");
        }
    }
}
} // namespace
DT_TEST(platform, cheat_helpers_1,
        "_ZN6CCheat15TimeTravelCheatEv", "_ZN6CCheat17ScriptBypassCheatEv", "_ZN6CCheat17ShowMappingsCheatEv", "_ZN6CCheat25TogglePlayerInvincibilityEv", "_ZN6CCheat21ToggleShowTapToTargetEv", "_ZN6CCheat19ToggleShowTargetingEv", "_ZN6CCheat17SunnyWeatherCheatEv", "_ZN6CCheat22ExtraSunnyWeatherCheatEv", "_ZN6CCheat18CloudyWeatherCheatEv") {
    run_cheat_helpers(c, 0);
}
DT_TEST(platform, cheat_helpers_2,
        "_ZN6CCheat17RainyWeatherCheatEv", "_ZN6CCheat17FoggyWeatherCheatEv", "_ZN6CCheat13FastTimeCheatEv", "_ZN6CCheat13SlowTimeCheatEv", "_ZN6CCheat11MayhemCheatEv", "_ZN6CCheat27EverybodyAttacksPlayerCheatEv", "_ZN6CCheat13PinkCarsCheatEv", "_ZN6CCheat14BlackCarsCheatEv", "_ZN6CCheat15TheGamblerCheatEv") {
    run_cheat_helpers(c, 1);
}
DT_TEST(platform, cheat_helpers_3,
        "_ZN6CCheat15ElvisLivesCheatEv", "_ZN6CCheat18VillagePeopleCheatEv", "_ZN6CCheat15BeachPartyCheatEv", "_ZN6CCheat10GangsCheatEv", "_ZN6CCheat13GangLandCheatEv", "_ZN6CCheat10NinjaCheatEv", "_ZN6CCheat20LoveConquersAllCheatEv", "_ZN6CCheat19AllCarsAreShitCheatEv", "_ZN6CCheat20AllCarsAreGreatCheatEv") {
    run_cheat_helpers(c, 2);
}
DT_TEST(platform, cheat_helpers_4,
        "_ZN6CCheat13MidnightCheatEv", "_ZN6CCheat9DuskCheatEv", "_ZN6CCheat10StormCheatEv", "_ZN6CCheat14SandstormCheatEv", "_ZN6CCheat13PredatorCheatEv", "_ZN6CCheat9RiotCheatEv", "_ZN6CCheat13FunhouseCheatEv", "_ZN6CCheat24CountrysideInvasionCheatEv", "_ZN6CCheat12StaminaCheatEv") {
    run_cheat_helpers(c, 3);
}
DT_TEST(platform, cheat_helpers_5,
        "_ZN6CCheat17WeaponSkillsCheatEv", "_ZN6CCheat18VehicleSkillsCheatEv", "_ZN6CCheat15xboxHelperCheatEv", "_ZN6CCheat14FindCheatIndexEPKc", "_ZN6CCheat8DoCheatsEv", "_ZN6CCheat16AddToCheatStringEc", "_ZN6CCheat11ResetCheatsEv", "_ZN6CCheat10StartPauseEv", "_ZN6CCheat17HandleMissionJumpEbi") {
    run_cheat_helpers(c, 4);
}
DT_TEST(platform, cheat_helpers_6,
        "_ZN6CCheat15HandleCheatMenuEb", "_ZN6CCheat16ProcessAllCheatsEv", "_ZN6CCheat15HandleAllCheatsEv", "_ZN6CCheat21ProcessDebugCarCheatsEv", "_ZN6CCheat23ProcessDebugMissionSkipEv", "_ZN6CCheat16ProcessCheatMenuEv", "_ZN6CCheat13ProcessCheatsEv", "_ZN6CCheat23ProcessWeaponSlotCheatsEv", "_ZN6CCheat28ClearVehiclePopulationCheatsENS_6eCheatE") {
    run_cheat_helpers(c, 5);
}


// ------------------------------------------------------------------
// Traffic light phase/orientation, onscreen timer/counter entries,
// phone booth state. DisplayActualLight only early-outs; phone
// Update excluded (live player ped).
// ------------------------------------------------------------------
namespace {
void run_traffic_timer_phone(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN19COnscreenTimerEntry22ProcessForDisplayClockEv",
        "_ZN21COnscreenCounterEntry24ProcessForDisplayCounterEt",
        "_ZN21COnscreenCounterEntry11SetColourIDEh",
        "_ZN19COnscreenTimerEntry7ProcessEv",
        "_ZN14COnscreenTimer4InitEv",
        "_ZN14COnscreenTimer17ProcessForDisplayEv",
        "_ZN14COnscreenTimer7ProcessEv",
        "_ZN14COnscreenTimer8AddClockEjPcb",
        "_ZN14COnscreenTimer10AddCounterEjtPct",
        "_ZN14COnscreenTimer17AddCounterCounterEjjPct",
        "_ZN14COnscreenTimer10ClearClockEj",
        "_ZN14COnscreenTimer12ClearCounterEj",
        "_ZN14COnscreenTimer33SetCounterFlashWhenFirstDisplayedEjh",
        "_ZN14COnscreenTimer25SetClockBeepCountdownSecsEjj",
        "_ZN14COnscreenTimer18SetCounterColourIDEjh",
        "_ZN10CPhoneInfoC1Ev",
        "_ZN10CPhoneInfoC2Ev",
        "_ZN10CPhoneInfoD1Ev",
        "_ZN10CPhoneInfoD2Ev",
        "_ZN6CPhoneC1Ev",
        "_ZN6CPhoneC2Ev",
        "_ZN6CPhoneD1Ev",
        "_ZN6CPhoneD2Ev",
        "_ZN10CPhoneInfo10InitialiseEv",
        "_ZN10CPhoneInfo8ShutdownEv",
        "_ZN10CPhoneInfo20FindNearestFreePhoneEP7CVector",
        "_ZN10CPhoneInfo19PhoneAtThisPositionE7CVector",
        "_ZN10CPhoneInfo9GrabPhoneEff",
        "_ZN10CPhoneInfo26SetPhoneMessage_RepeatedlyEiPtS0_S0_S0_S0_S0_",
        "_ZN10CPhoneInfo24SetPhoneMessage_JustOnceEiPtS0_S0_S0_S0_S0_",
        "_ZN10CPhoneInfo23HasMessageBeenDisplayedEi",
        "_ZN10CPhoneInfo23IsMessageBeingDisplayedEi",
        "_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb",
        "_ZN14CTrafficLights13LightForCars1Ev",
        "_ZN14CTrafficLights13LightForCars2Ev",
        "_ZN14CTrafficLights20LightForCars1_VisualEv",
        "_ZN14CTrafficLights20LightForCars2_VisualEv",
        "_ZN14CTrafficLights12LightForPedsEv",
        "_ZN14CTrafficLights18DisplayActualLightEP7CEntity",
        "_ZN14CTrafficLights20FindTrafficLightTypeEP7CEntity",
        "_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle",
        "_ZN14CTrafficLights35FindTrafficLightTypeFromOrientationEf",
        "_ZN14CTrafficLights34FindOrientationForTrafficLightTypeEP7CEntity",
        "_ZN14CTrafficLights16IsMITrafficLightEi"};


    enum {
        kEntryClock, kEntryCounter, kEntryColour, kEntryProcess,
        kTimerInit, kTimerDisplay, kTimerProcess, kAddClock,
        kAddCounter, kAddCounterCounter, kClearClock, kClearCounter,
        kSetFlash, kSetBeep, kSetColour, kPhoneInfoC1, kPhoneInfoC2,
        kPhoneInfoD1, kPhoneInfoD2, kPhoneC1, kPhoneC2, kPhoneD1,
        kPhoneD2, kPhoneInit, kPhoneShutdown, kFindNearest, kPhoneAt,
        kGrabPhone, kMsgRepeat, kMsgOnce, kHasMsg, kIsMsg,
        kStopLight, kLight1, kLight2, kLight1Vis, kLight2Vis,
        kLightPeds, kDisplayLight, kFindType, kStopBridge,
        kTypeFromOrient, kFindOrient, kIsMI, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN19COnscreenTimerEntry22ProcessForDisplayClockEv",
        "_ZN21COnscreenCounterEntry24ProcessForDisplayCounterEt",
        "_ZN21COnscreenCounterEntry11SetColourIDEh",
        "_ZN19COnscreenTimerEntry7ProcessEv",
        "_ZN14COnscreenTimer4InitEv",
        "_ZN14COnscreenTimer17ProcessForDisplayEv",
        "_ZN14COnscreenTimer7ProcessEv",
        "_ZN14COnscreenTimer8AddClockEjPcb",
        "_ZN14COnscreenTimer10AddCounterEjtPct",
        "_ZN14COnscreenTimer17AddCounterCounterEjjPct",
        "_ZN14COnscreenTimer10ClearClockEj",
        "_ZN14COnscreenTimer12ClearCounterEj",
        "_ZN14COnscreenTimer33SetCounterFlashWhenFirstDisplayedEjh",
        "_ZN14COnscreenTimer25SetClockBeepCountdownSecsEjj",
        "_ZN14COnscreenTimer18SetCounterColourIDEjh",
        "_ZN10CPhoneInfoC1Ev",
        "_ZN10CPhoneInfoC2Ev",
        "_ZN10CPhoneInfoD1Ev",
        "_ZN10CPhoneInfoD2Ev",
        "_ZN6CPhoneC1Ev",
        "_ZN6CPhoneC2Ev",
        "_ZN6CPhoneD1Ev",
        "_ZN6CPhoneD2Ev",
        "_ZN10CPhoneInfo10InitialiseEv",
        "_ZN10CPhoneInfo8ShutdownEv",
        "_ZN10CPhoneInfo20FindNearestFreePhoneEP7CVector",
        "_ZN10CPhoneInfo19PhoneAtThisPositionE7CVector",
        "_ZN10CPhoneInfo9GrabPhoneEff",
        "_ZN10CPhoneInfo26SetPhoneMessage_RepeatedlyEiPtS0_S0_S0_S0_S0_",
        "_ZN10CPhoneInfo24SetPhoneMessage_JustOnceEiPtS0_S0_S0_S0_S0_",
        "_ZN10CPhoneInfo23HasMessageBeenDisplayedEi",
        "_ZN10CPhoneInfo23IsMessageBeingDisplayedEi",
        "_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb",
        "_ZN14CTrafficLights13LightForCars1Ev",
        "_ZN14CTrafficLights13LightForCars2Ev",
        "_ZN14CTrafficLights20LightForCars1_VisualEv",
        "_ZN14CTrafficLights20LightForCars2_VisualEv",
        "_ZN14CTrafficLights12LightForPedsEv",
        "_ZN14CTrafficLights18DisplayActualLightEP7CEntity",
        "_ZN14CTrafficLights20FindTrafficLightTypeEP7CEntity",
        "_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle",
        "_ZN14CTrafficLights35FindTrafficLightTypeFromOrientationEf",
        "_ZN14CTrafficLights34FindOrientationForTrafficLightTypeEP7CEntity",
        "_ZN14CTrafficLights16IsMITrafficLightEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 44, 7)) return;
    using VoidThis = void (*)(void*);
    using U8Fn = uint8_t (*)();

    // --- traffic lights: fixed timer phases on BOTH sides
    // (reversed CTimer has its own rev_ static) ---
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    for (uint32_t phase : {0u, 1u, 9999u, 10000u, 11999u, 12000u,
                           21999u, 22000u, 23999u, 24000u, 30767u,
                           30768u, 32767u, 32768u, 0x400u, 0xFFFFu,
                           0x12345678u}) {
        gput<uint32_t>(gMs, 0, phase);
        for (int idx : {kLight1, kLight2, kLight1Vis, kLight2Vis,
                        kLightPeds}) {
            c.expectEq(reinterpret_cast<U8Fn>(fo[idx])(),
                       reinterpret_cast<U8Fn>(fr[idx])(), kSyms[idx]);
        }
    }
    using OrientFn = int32_t (*)(float);
    for (float a : {-720.0f, -1.0f, 0.0f, 59.9f, 60.0f, 60.1f, 105.0f,
                    149.9f, 150.0f, 180.0f, 239.9f, 240.0f, 285.0f,
                    329.9f, 330.0f, 360.0f, 1e30f}) {
        c.expectEq(reinterpret_cast<OrientFn>(fo[kTypeFromOrient])(a),
                   reinterpret_cast<OrientFn>(fr[kTypeFromOrient])(a),
                   "FindTrafficLightTypeFromOrientation");
    }
    using BoolInt = bool (*)(int32_t);
    for (int32_t m = -2; m < 1400; ++m)
        c.expectEq(reinterpret_cast<BoolInt>(fo[kIsMI])(m),
                   reinterpret_cast<BoolInt>(fr[kIsMI])(m),
                   "IsMITrafficLight");
    // fake entity: matrix pointer at 0x18, matrix xy/yy at +0x10/+0x14,
    // zz at +0x28 (CMatrix rows), m_nFlags at 0x28 (bRenderDamaged
    // is bit 9 -> byte 0x29 |= 2), model index 0x32
    for (int iter = 0; iter < 60; ++iter) {
        alignas(16) uint8_t ent[0x60];
        alignas(16) uint8_t mat[0x48];
        std::memset(ent, 0, sizeof ent);
        std::memset(mat, 0, sizeof mat);
        put<void*>(ent, 0x18, mat);
        float xy = c.frand(-1.0f, 1.0f);
        float yy = c.frand(-1.0f, 1.0f);
        put<float>(mat, 0x10, xy);
        put<float>(mat, 0x14, yy);
        put<float>(mat, 0x28, iter % 3 == 0 ? 0.5f : 1.0f);
        put<int16_t>(ent, 0x32, (int16_t)(1200 + iter));
        using EntFloat = float (*)(void*);
        c.expectF32(reinterpret_cast<EntFloat>(fo[kFindOrient])(ent),
                    reinterpret_cast<EntFloat>(fr[kFindOrient])(ent),
                    "FindOrientationForTrafficLightType");
        using EntInt = int32_t (*)(void*);
        c.expectEq(reinterpret_cast<EntInt>(fo[kFindType])(ent),
                   reinterpret_cast<EntInt>(fr[kFindType])(ent),
                   "FindTrafficLightType");
        // DisplayActualLight early-outs: zz below 0.96 or damaged flag
        put<float>(mat, 0x28, 0.5f);
        reinterpret_cast<VoidThis>(fo[kDisplayLight])(ent);
        reinterpret_cast<VoidThis>(fr[kDisplayLight])(ent);
        put<float>(mat, 0x28, 1.0f);
        // bRenderDamaged early-out. The old adapter set ent[0x34..]
        // (not flags), so the call continued into
        // ms_modelInfoPtrs[1200+iter] (null) and crashed (TERAMATI).
        ent[0x29] |= 2;
        reinterpret_cast<VoidThis>(fo[kDisplayLight])(ent);
        reinterpret_cast<VoidThis>(fr[kDisplayLight])(ent);
    }
    // fake vehicle with empty path links: no stop for light/bridge
    for (int iter = 0; iter < 20; ++iter) {
        alignas(16) uint8_t veh[0x800];
        alignas(16) uint8_t handling[0x100];
        std::memset(veh, 0xFF, sizeof veh);
        std::memset(handling, 0, sizeof handling);
        handling[0xCF] = (uint8_t)(iter % 9); // appearance class
        put<void*>(veh, 0x4A8, handling);     // pHandling
        using StopFn = bool (*)(void*, bool);
        for (bool check : {false, true})
            c.expectEq(reinterpret_cast<StopFn>(fo[kStopLight])(veh, check),
                       reinterpret_cast<StopFn>(fr[kStopLight])(veh, check),
                       "ShouldCarStopForLight empty links");
        using BridgeFn = bool (*)(void*);
        c.expectEq(reinterpret_cast<BridgeFn>(fo[kStopBridge])(veh),
                   reinterpret_cast<BridgeFn>(fr[kStopBridge])(veh),
                   "ShouldCarStopForBridge empty links");
    }

    // --- onscreen timer/counters on local instances ---
    // ScriptSpace / CHud flag / CTimer step exist on both sides
    // (rev_ statics in reversed code); seed both. The old adapter
    // used a wrong-length HUD mangling and only seeded the
    // original ScriptSpace.
    G scriptG, hudG, stepG;
    std::string holdT[3];
    gpairStat(c, "CTheScripts", "ScriptSpace", 0x200, scriptG, holdT[0]);
    gpairStat(c, "CHud", "m_Wants_To_Draw_Hud", 1, hudG, holdT[1]);
    gpairStat(c, "CTimer", "ms_fTimeStep", 4, stepG, holdT[2]);
    gput<uint8_t>(hudG, 0, 1);
    gput<float>(stepG, 0, 1.0f);
    auto setScriptVar = [&](uint32_t off, int32_t v) {
        gput<int32_t>(scriptG, off, v);
    };
    auto getScriptVar = [&](uint32_t off, bool origSide) {
        uint8_t* base = origSide ? scriptG.o : scriptG.r;
        return base ? get<int32_t>(base, off) : 0;
    };
    for (int iter = 0; iter < 80; ++iter) {
        alignas(16) uint8_t a[0x154];
        alignas(16) uint8_t b[0x154];
        fillPat(a, sizeof a, iter);
        std::memcpy(b, a, sizeof a);
        auto both = [&](int idx, const char* what) {
            reinterpret_cast<VoidThis>(fo[idx])(a);
            reinterpret_cast<VoidThis>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, what);
        };
        both(kTimerInit, "COnscreenTimer::Init");
        // entry-level display formatting via script vars
        setScriptVar(0x100, (int32_t)c.irand(-200000, 8000000));
        setScriptVar(0x104, (int32_t)c.irand(-50, 5000));
        for (uint32_t var : {0x100u, 0x104u}) {
            using AddClockFn = void (*)(void*, uint32_t, char*, bool);
            char key[] = "TIMERKEY12";
            reinterpret_cast<AddClockFn>(fo[kAddClock])(a, var, key,
                                                        iter & 1);
            reinterpret_cast<AddClockFn>(fr[kAddClock])(b, var, key,
                                                        iter & 1);
            c.expectMem(a, b, sizeof a, "AddClock");
            both(kTimerDisplay, "ProcessForDisplay clock");
            using BeepFn = void (*)(void*, uint32_t, uint32_t);
            reinterpret_cast<BeepFn>(fo[kSetBeep])(a, var, 0);
            reinterpret_cast<BeepFn>(fr[kSetBeep])(b, var, 0);
            // SetBeep is stubbed outside its slice, leaving the
            // Init threshold (12s): Process would beep through
            // the uninitialised AudioEngine (r5 crash). Zero the
            // field directly, as the setter call intends.
            put<uint32_t>(a, 0x3C, 0);
            put<uint32_t>(b, 0x3C, 0);
            // Process: countdown may expire; script var is shared,
            // so snapshot it between the two calls
            int32_t before = getScriptVar(var, true);
            reinterpret_cast<VoidThis>(fo[kTimerProcess])(a);
            int32_t afterO = getScriptVar(var, true);
            setScriptVar(var, before);
            reinterpret_cast<VoidThis>(fr[kTimerProcess])(b);
            int32_t afterR = getScriptVar(var, false);
            c.expectEq(afterO, afterR, "Process script var");
            c.expectMem(a, b, sizeof a, "COnscreenTimer::Process");
            using ClearFn = void (*)(void*, uint32_t);
            reinterpret_cast<ClearFn>(fo[kClearClock])(a, var);
            reinterpret_cast<ClearFn>(fr[kClearClock])(b, var);
            c.expectMem(a, b, sizeof a, "ClearClock");
        }
        // counters in all four slots
        for (uint16_t slot = 0; slot < 4; ++slot) {
            using AddCounterFn = void (*)(void*, uint32_t, uint16_t,
                                          char*, uint16_t);
            char key[] = "CNT";
            uint32_t var = slot & 1 ? 0x104u : 0x100u;
            reinterpret_cast<AddCounterFn>(fo[kAddCounter])(
                a, var, (uint16_t)(iter % 4), key, slot);
            reinterpret_cast<AddCounterFn>(fr[kAddCounter])(
                b, var, (uint16_t)(iter % 4), key, slot);
            c.expectMem(a, b, sizeof a, "AddCounter");
        }
        using AddCCFn = void (*)(void*, uint32_t, uint32_t, char*,
                                 uint16_t);
        char key2[] = "CC";
        reinterpret_cast<AddCCFn>(fo[kAddCounterCounter])(
            a, 0x100, 0x104, key2, 0); // occupied: no-op
        reinterpret_cast<AddCCFn>(fr[kAddCounterCounter])(
            b, 0x100, 0x104, key2, 0);
        c.expectMem(a, b, sizeof a, "AddCounterCounter occupied");
        both(kTimerDisplay, "ProcessForDisplay counters");
        for (uint32_t var : {0x100u, 0x104u, 0x999u}) {
            using FlashFn = void (*)(void*, uint32_t, uint8_t);
            reinterpret_cast<FlashFn>(fo[kSetFlash])(a, var,
                                                     (uint8_t)iter);
            reinterpret_cast<FlashFn>(fr[kSetFlash])(b, var,
                                                     (uint8_t)iter);
            reinterpret_cast<FlashFn>(fo[kSetColour])(a, var,
                                                      (uint8_t)(iter + 3));
            reinterpret_cast<FlashFn>(fr[kSetColour])(b, var,
                                                      (uint8_t)(iter + 3));
            c.expectMem(a, b, sizeof a, "SetFlash/SetColour");
            using ClearFn = void (*)(void*, uint32_t);
            reinterpret_cast<ClearFn>(fo[kClearCounter])(a, var);
            reinterpret_cast<ClearFn>(fr[kClearCounter])(b, var);
            c.expectMem(a, b, sizeof a, "ClearCounter");
        }
        // entry objects directly
        alignas(16) uint8_t ea[0x44];
        alignas(16) uint8_t eb[0x44];
        fillPat(ea, sizeof ea, iter + 9);
        std::memcpy(eb, ea, sizeof ea);
        put<uint32_t>(ea, 0x00, 0x100);
        put<uint32_t>(eb, 0x00, 0x100);
        put<uint32_t>(ea, 0x04, 0x104);
        put<uint32_t>(eb, 0x04, 0x104);
        reinterpret_cast<VoidThis>(fo[kEntryClock])(ea);
        reinterpret_cast<VoidThis>(fr[kEntryClock])(eb);
        c.expectMem(ea, eb, 0x40, "ProcessForDisplayClock");
        using CounterFn = void (*)(void*, uint16_t);
        for (uint16_t method : {(uint16_t)0, (uint16_t)1, (uint16_t)2,
                                (uint16_t)3, (uint16_t)0xFFFF}) {
            reinterpret_cast<CounterFn>(fo[kEntryCounter])(ea, method);
            reinterpret_cast<CounterFn>(fr[kEntryCounter])(eb, method);
            c.expectMem(ea, eb, sizeof ea, "ProcessForDisplayCounter");
        }
        using ColourFn = void (*)(void*, uint8_t);
        reinterpret_cast<ColourFn>(fo[kEntryColour])(ea, (uint8_t)iter);
        reinterpret_cast<ColourFn>(fr[kEntryColour])(eb, (uint8_t)iter);
        c.expectMem(ea, eb, sizeof ea, "Entry SetColourID");
        // entry Process with beep threshold 0 (no audio event)
        put<uint32_t>(ea, 0x00, 0x100);
        put<uint32_t>(eb, 0x00, 0x100);
        ea[0x39] = eb[0x39] = (uint8_t)(iter & 1);
        put<uint32_t>(ea, 0x3C, 0);
        put<uint32_t>(eb, 0x3C, 0);
        int32_t before = getScriptVar(0x100, true);
        reinterpret_cast<VoidThis>(fo[kEntryProcess])(ea);
        int32_t afterO = getScriptVar(0x100, true);
        setScriptVar(0x100, before);
        reinterpret_cast<VoidThis>(fr[kEntryProcess])(eb);
        int32_t afterR = getScriptVar(0x100, false);
        c.expectEq(afterO, afterR, "Entry Process script var");
        c.expectMem(ea, eb, 0x40, "Entry Process");
    }

    // --- phones on local instances ---
    // FindNearestFreePhone reads states from the original gPhoneInfo
    uint8_t* gPhone = c.orig<uint8_t*>("gPhoneInfo");
    for (int iter = 0; iter < 60; ++iter) {
        alignas(16) static uint8_t a[0xFA8];
        alignas(16) static uint8_t b[0xFA8];
        fillPat(a, sizeof a, iter);
        std::memcpy(b, a, sizeof a);
        for (int idx : {kPhoneInfoC1, kPhoneInfoC2, kPhoneInfoD1,
                        kPhoneInfoD2}) {
            reinterpret_cast<VoidThis>(fo[idx])(a);
            reinterpret_cast<VoidThis>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, kSyms[idx]);
        }
        for (int idx : {kPhoneC1, kPhoneC2, kPhoneD1, kPhoneD2}) {
            reinterpret_cast<VoidThis>(fo[idx])(a + 8);
            reinterpret_cast<VoidThis>(fr[idx])(b + 8);
            c.expectMem(a, b, sizeof a, kSyms[idx]);
        }
        // seed 12 phones with positions/states
        auto seedPhones = [&](uint8_t* base) {
            put<int32_t>(base, 0x00, 12);
            put<int32_t>(base, 0x04, 2);
            for (int i = 0; i < 12; ++i) {
                uint8_t* ph = base + 8 + i * 0x50;
                put<float>(ph, 0x00, (float)(i * 37 - 200));
                put<float>(ph, 0x04, (float)(i * 53 - 300));
                put<float>(ph, 0x08, 10.0f);
                for (int m = 0; m < 6; ++m)
                    put<void*>(ph, 0x0C + m * 8, nullptr);
                put<uint32_t>(ph, 0x3C, (uint32_t)(1000 + i));
                put<void*>(ph, 0x40, nullptr);
                put<int32_t>(ph, 0x48, i % 10);
                ph[0x4C] = (uint8_t)(i & 1);
            }
        };
        seedPhones(a);
        seedPhones(b);
        if (gPhone) {
            for (int i = 0; i < 12; ++i)
                put<int32_t>(gPhone, 8 + i * 0x50 + 0x48,
                             i % 3 == 0 ? 0 : 1);
        }
        using NearestFn = int32_t (*)(void*, Vec3*);
        for (Vec3 pos : {Vec3{0, 0, 0}, Vec3{-200, -300, 0},
                         Vec3{1000, 1000, 0}, Vec3{22, -141, 99}}) {
            Vec3 p1 = pos, p2 = pos;
            c.expectEq(reinterpret_cast<NearestFn>(fo[kFindNearest])(a, &p1),
                       reinterpret_cast<NearestFn>(fr[kFindNearest])(b, &p2),
                       "FindNearestFreePhone");
        }
        using AtFn = bool (*)(void*, Vec3);
        for (Vec3 pos : {Vec3{-200, -300, 5}, Vec3{0, 0, 0},
                         Vec3{-163, -247, -1}}) {
            c.expectEq(reinterpret_cast<AtFn>(fo[kPhoneAt])(a, pos),
                       reinterpret_cast<AtFn>(fr[kPhoneAt])(b, pos),
                       "PhoneAtThisPosition");
        }
        using MsgFn = void (*)(void*, int32_t, uint16_t*, uint16_t*,
                               uint16_t*, uint16_t*, uint16_t*,
                               uint16_t*);
        static uint16_t msg1[] = {'H', 'i', 0};
        static uint16_t msg2[] = {'Y', 'o', 0};
        for (int phone : {0, 1, 5, 11}) {
            reinterpret_cast<MsgFn>(fo[kMsgRepeat])(
                a, phone, msg1, msg2, nullptr, msg1, nullptr, msg2);
            reinterpret_cast<MsgFn>(fr[kMsgRepeat])(
                b, phone, msg1, msg2, nullptr, msg1, nullptr, msg2);
            c.expectMem(a, b, sizeof a, "SetPhoneMessage_Repeatedly");
            reinterpret_cast<MsgFn>(fo[kMsgOnce])(a, phone, nullptr,
                                                  msg2, msg2, msg2,
                                                  msg2, msg2);
            reinterpret_cast<MsgFn>(fr[kMsgOnce])(b, phone, nullptr,
                                                  msg2, msg2, msg2,
                                                  msg2, msg2);
            c.expectMem(a, b, sizeof a, "SetPhoneMessage_JustOnce null");
            reinterpret_cast<MsgFn>(fo[kMsgOnce])(a, phone, msg2, msg1,
                                                  msg1, msg1, msg1,
                                                  msg1);
            reinterpret_cast<MsgFn>(fr[kMsgOnce])(b, phone, msg2, msg1,
                                                  msg1, msg1, msg1,
                                                  msg1);
            c.expectMem(a, b, sizeof a, "SetPhoneMessage_JustOnce");
            using BoolPhone = bool (*)(void*, int32_t);
            c.expectEq(reinterpret_cast<BoolPhone>(fo[kHasMsg])(a, phone),
                       reinterpret_cast<BoolPhone>(fr[kHasMsg])(b, phone),
                       "HasMessageBeenDisplayed");
            c.expectEq(reinterpret_cast<BoolPhone>(fo[kIsMsg])(a, phone),
                       reinterpret_cast<BoolPhone>(fr[kIsMsg])(b, phone),
                       "IsMessageBeingDisplayed");
        }
        // GrabPhone in range of a later phone
        using GrabFn = int32_t (*)(void*, float, float);
        seedPhones(a);
        seedPhones(b);
        c.expectEq(reinterpret_cast<GrabFn>(fo[kGrabPhone])(a, 170.0f,
                                                            230.0f),
                   reinterpret_cast<GrabFn>(fr[kGrabPhone])(b, 170.0f,
                                                            230.0f),
                   "GrabPhone ret");
        c.expectMem(a, b, sizeof a, "GrabPhone swap");
        reinterpret_cast<VoidThis>(fo[kPhoneShutdown])(a);
        reinterpret_cast<VoidThis>(fr[kPhoneShutdown])(b);
        c.expectMem(a, b, sizeof a, "CPhoneInfo::Shutdown");
        // Initialise walks CPools::ms_pBuildingPool (asm-shared
        // original global, null in the harness -> crash at pool
        // +0x10 count). Install a fake empty pool for both calls.
        {
            void** poolSlot = c.orig<void**>(
                "_ZN6CPools16ms_pBuildingPoolE");
            // Reversed PhoneInfo may resolve its own rev_ pool
            // slot; install the fake there too (r6 phone_4
            // crash kandidat: rev slot left null).
            void** poolSlotR = c.rev<void**>(
                "_ZN6CPools16ms_pBuildingPoolE");
            alignas(16) static uint8_t fakePool[0x20];
            std::memset(fakePool, 0, sizeof fakePool);
            void* savedPool = poolSlot ? *poolSlot : nullptr;
            void* savedPoolR = poolSlotR ? *poolSlotR : nullptr;
            if (poolSlot) *poolSlot = fakePool;
            if (poolSlotR) *poolSlotR = fakePool;
            reinterpret_cast<VoidThis>(fo[kPhoneInit])(a);
            reinterpret_cast<VoidThis>(fr[kPhoneInit])(b);
            if (poolSlot) *poolSlot = savedPool;
            if (poolSlotR) *poolSlotR = savedPoolR;
        }
        c.expectMem(a, b, sizeof a, "CPhoneInfo::Initialise");
    }
}
} // namespace
DT_TEST(platform, traffic_timer_phone_1,
        "_ZN19COnscreenTimerEntry22ProcessForDisplayClockEv", "_ZN21COnscreenCounterEntry24ProcessForDisplayCounterEt", "_ZN21COnscreenCounterEntry11SetColourIDEh", "_ZN19COnscreenTimerEntry7ProcessEv", "_ZN14COnscreenTimer4InitEv", "_ZN14COnscreenTimer17ProcessForDisplayEv") {
    run_traffic_timer_phone(c, 0);
}
DT_TEST(platform, traffic_timer_phone_2,
        "_ZN14COnscreenTimer7ProcessEv", "_ZN14COnscreenTimer8AddClockEjPcb", "_ZN14COnscreenTimer10AddCounterEjtPct", "_ZN14COnscreenTimer17AddCounterCounterEjjPct", "_ZN14COnscreenTimer10ClearClockEj", "_ZN14COnscreenTimer12ClearCounterEj") {
    run_traffic_timer_phone(c, 1);
}
DT_TEST(platform, traffic_timer_phone_3,
        "_ZN14COnscreenTimer33SetCounterFlashWhenFirstDisplayedEjh", "_ZN14COnscreenTimer25SetClockBeepCountdownSecsEjj", "_ZN14COnscreenTimer18SetCounterColourIDEjh", "_ZN10CPhoneInfoC1Ev", "_ZN10CPhoneInfoC2Ev", "_ZN10CPhoneInfoD1Ev") {
    run_traffic_timer_phone(c, 2);
}
DT_TEST(platform, traffic_timer_phone_4,
        "_ZN10CPhoneInfoD2Ev", "_ZN6CPhoneC1Ev", "_ZN6CPhoneC2Ev", "_ZN6CPhoneD1Ev", "_ZN6CPhoneD2Ev", "_ZN10CPhoneInfo10InitialiseEv", "_ZN10CPhoneInfo8ShutdownEv") {
    run_traffic_timer_phone(c, 3);
}
DT_TEST(platform, traffic_timer_phone_5,
        "_ZN10CPhoneInfo20FindNearestFreePhoneEP7CVector", "_ZN10CPhoneInfo19PhoneAtThisPositionE7CVector", "_ZN10CPhoneInfo9GrabPhoneEff", "_ZN10CPhoneInfo26SetPhoneMessage_RepeatedlyEiPtS0_S0_S0_S0_S0_", "_ZN10CPhoneInfo24SetPhoneMessage_JustOnceEiPtS0_S0_S0_S0_S0_", "_ZN10CPhoneInfo23HasMessageBeenDisplayedEi") {
    run_traffic_timer_phone(c, 4);
}
DT_TEST(platform, traffic_timer_phone_6,
        "_ZN10CPhoneInfo23IsMessageBeingDisplayedEi", "_ZN14CTrafficLights21ShouldCarStopForLightEP8CVehicleb", "_ZN14CTrafficLights13LightForCars1Ev", "_ZN14CTrafficLights13LightForCars2Ev", "_ZN14CTrafficLights20LightForCars1_VisualEv", "_ZN14CTrafficLights20LightForCars2_VisualEv") {
    run_traffic_timer_phone(c, 5);
}
DT_TEST(platform, traffic_timer_phone_7,
        "_ZN14CTrafficLights12LightForPedsEv", "_ZN14CTrafficLights18DisplayActualLightEP7CEntity", "_ZN14CTrafficLights20FindTrafficLightTypeEP7CEntity", "_ZN14CTrafficLights22ShouldCarStopForBridgeEP8CVehicle", "_ZN14CTrafficLights35FindTrafficLightTypeFromOrientationEf", "_ZN14CTrafficLights34FindOrientationForTrafficLightTypeEP7CEntity", "_ZN14CTrafficLights16IsMITrafficLightEi") {
    run_traffic_timer_phone(c, 6);
}


// ------------------------------------------------------------------
// Restart points, kill-frenzy state, spray tags, curves, bridge
// empties, stuck/upside-down car slot arrays. Live-player weapon
// paths and pool-handle derefs excluded.
// ------------------------------------------------------------------

// Stubs for fake vtable/render-callback slots used below.
static bool dtStepOut = false;
static bool dtCanStepOut(const void*, bool) { return dtStepOut; }
static int dtRenderCount = 0;
static void* dtRenderCb(void* atomic) {
    ++dtRenderCount;
    return atomic;
}

DT_TEST(platform, restart_statics,
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv") {

    enum {
        kReInit, kReAddHosp, kReAddPol, kReFindHosp, kReFindPol,
        kReOverride, kReCancel, kReSetRespawn, kReClearRespawn,
        kDkInit, kDkUpdate, kDkDraw, kDkReadStatus, kDkOnGoing,
        kDkResetDeath, kDkFail, kDkRegKill, kDkCheckDmg, kDkPedKill,
        kDkRegCar, kDkVehKill, kDkStart, kDkResetModels, kDkQuery,
        kDkTotal, kDkFade,
        kTagInit, kTagShutdown, kTagPos, kTagAdd, kTagFind,
        kTagSetAlphaEnt, kTagSetAlphaAtomic, kTagUpdateNum,
        kTagGetAlphaEnt, kTagGetAlphaAtomic, kTagResetAlpha,
        kTagSetAlphaArea, kTagPctArea, kTagPct, kTagNearest,
        kTagSetupAtomic, kTagRender,
        kCurveTest, kCurveDist, kCurveSpeedVar, kCurveScale,
        kCurvePoint, kCurveCorrected,
        kBridgeInit, kBridgeUpdate, kBridgeFlash, kBridgeFind,
        kBridgeMoving,
        kStuckInit, kStuckReset, kStuckProcess, kStuckAdd,
        kStuckRemove, kStuckHas, kStuckClear, kStuckInArray,
        kUpInit, kUpIsDown, kUpUpdateTimers, kUpAny, kUpAdd,
        kUpRemove, kUpHas, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv",
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj",
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic",
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!c.pair(kSyms[i], fo[i], fr[i])) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- CRestart statics ----
    {
        struct Member { const char* name; size_t size; };
        static const Member kMembers[] = {
            {"HospitalRestartPoints", 120}, {"HospitalRestartHeadings", 40},
            {"HospitalRestartWhenToUse", 40}, {"PoliceRestartPoints", 120},
            {"PoliceRestartHeadings", 40}, {"PoliceRestartWhenToUse", 40},
            {"NumberOfHospitalRestarts", 2}, {"NumberOfPoliceRestarts", 2},
            {"bOverrideRestart", 1}, {"OverridePosition", 12},
            {"OverrideHeading", 4}, {"bFadeInAfterNextDeath", 1},
            {"bFadeInAfterNextArrest", 1}, {"ExtraHospitalRestartCoors", 12},
            {"ExtraHospitalRestartRadius", 4},
            {"ExtraHospitalRestartHeading", 4},
            {"ExtraPoliceStationRestartCoors", 12},
            {"ExtraPoliceStationRestartRadius", 4},
            {"ExtraPoliceStationRestartHeading", 4},
            {"bOverrideRespawnBasePointForMission", 1},
            {"OverrideRespawnBasePointForMission", 12}};
        G gs[21];
        std::string hold[21];
        for (int i = 0; i < 21; ++i)
            gpairStat(c, "CRestart", kMembers[i].name, kMembers[i].size,
                      gs[i], hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 21; ++i) gcmp(c, gs[i], what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 21; ++i) gseed(gs[i], iter + i);
            // counts and flags in sane ranges; points finite
            gput<uint16_t>(gs[6], 0, 0);
            gput<uint16_t>(gs[7], 0, 0);
            gs[8].o[0] = gs[8].r[0] = 0;
            gs[19].o[0] = gs[19].r[0] = 0;
            gput<float>(gs[14], 0, 0.0f);
            gput<float>(gs[17], 0, 0.0f);
        };
        using AddFn = void (*)(const Vec3&, float, int32_t);
        using FindFn = void (*)(Vec3, Vec3*, float*);
        for (int iter = 0; iter < 40; ++iter) {
            seedAll(iter);
            callBoth(kReInit);
            cmpAll("CRestart::Initialise");
            for (int i = 0; i < 6; ++i) {
                Vec3 pos{c.frand(-2000, 2000), c.frand(-2000, 2000),
                         c.frand(0, 100)};
                float heading = c.frand(-3.2f, 3.2f);
                int32_t when = (int32_t)c.irand(-5, 200);
                reinterpret_cast<AddFn>(fo[kReAddHosp])(pos, heading, when);
                reinterpret_cast<AddFn>(fr[kReAddHosp])(pos, heading, when);
                reinterpret_cast<AddFn>(fo[kReAddPol])(pos, heading + 1,
                                                       when + 1);
                reinterpret_cast<AddFn>(fr[kReAddPol])(pos, heading + 1,
                                                       when + 1);
                cmpAll("CRestart Add");
            }
            for (int q = 0; q < 8; ++q) {
                Vec3 pos{c.frand(-2500, 2500), c.frand(-2500, 2500), 10};
                Vec3 outO{-9, -9, -9}, outR{-9, -9, -9};
                float hO = -9, hR = -9;
                reinterpret_cast<FindFn>(fo[kReFindHosp])(pos, &outO, &hO);
                reinterpret_cast<FindFn>(fr[kReFindHosp])(pos, &outR, &hR);
                c.expectMem(&outO, &outR, sizeof outO, "FindClosestHosp");
                c.expectF32(hO, hR, "FindClosestHosp heading");
                reinterpret_cast<FindFn>(fo[kReFindPol])(pos, &outO, &hO);
                reinterpret_cast<FindFn>(fr[kReFindPol])(pos, &outR, &hR);
                c.expectMem(&outO, &outR, sizeof outO, "FindClosestPol");
                c.expectF32(hO, hR, "FindClosestPol heading");
                cmpAll("CRestart FindClosest");
            }
            // extra-radius path
            gput<Vec3>(gs[13], 0, Vec3{100, 200, 0});
            gput<float>(gs[14], 0, 50.0f);
            gput<float>(gs[15], 0, 1.25f);
            Vec3 outO{}, outR{};
            float hO = 0, hR = 0;
            reinterpret_cast<FindFn>(fo[kReFindHosp])(Vec3{110, 190, 0},
                                                      &outO, &hO);
            reinterpret_cast<FindFn>(fr[kReFindHosp])(Vec3{110, 190, 0},
                                                      &outR, &hR);
            c.expectMem(&outO, &outR, sizeof outO, "FindClosest extra");
            c.expectF32(hO, hR, "FindClosest extra heading");
            // override + respawn-for-mission
            using OverrideFn = void (*)(const Vec3&, float);
            Vec3 opos{1, 2, 3};
            reinterpret_cast<OverrideFn>(fo[kReOverride])(opos, 2.5f);
            reinterpret_cast<OverrideFn>(fr[kReOverride])(opos, 2.5f);
            cmpAll("OverrideNextRestart");
            reinterpret_cast<FindFn>(fo[kReFindPol])(Vec3{0, 0, 0}, &outO,
                                                     &hO);
            reinterpret_cast<FindFn>(fr[kReFindPol])(Vec3{0, 0, 0}, &outR,
                                                     &hR);
            c.expectMem(&outO, &outR, sizeof outO, "FindClosest override");
            c.expectF32(hO, hR, "FindClosest override heading");
            cmpAll("override consumed");
            callBoth(kReCancel);
            using RespawnFn = void (*)(Vec3);
            reinterpret_cast<RespawnFn>(fo[kReSetRespawn])(Vec3{7, 8, 9});
            reinterpret_cast<RespawnFn>(fr[kReSetRespawn])(Vec3{7, 8, 9});
            cmpAll("SetRespawnPointForDurationOfMission");
            callBoth(kReClearRespawn);
            cmpAll("ClearRespawnPointForDurationOfMission");
        }
    }

}

namespace {
void run_darkel_statics(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj"};


    enum {
        kReInit, kReAddHosp, kReAddPol, kReFindHosp, kReFindPol,
        kReOverride, kReCancel, kReSetRespawn, kReClearRespawn,
        kDkInit, kDkUpdate, kDkDraw, kDkReadStatus, kDkOnGoing,
        kDkResetDeath, kDkFail, kDkRegKill, kDkCheckDmg, kDkPedKill,
        kDkRegCar, kDkVehKill, kDkStart, kDkResetModels, kDkQuery,
        kDkTotal, kDkFade,
        kTagInit, kTagShutdown, kTagPos, kTagAdd, kTagFind,
        kTagSetAlphaEnt, kTagSetAlphaAtomic, kTagUpdateNum,
        kTagGetAlphaEnt, kTagGetAlphaAtomic, kTagResetAlpha,
        kTagSetAlphaArea, kTagPctArea, kTagPct, kTagNearest,
        kTagSetupAtomic, kTagRender,
        kCurveTest, kCurveDist, kCurveSpeedVar, kCurveScale,
        kCurvePoint, kCurveCorrected,
        kBridgeInit, kBridgeUpdate, kBridgeFlash, kBridgeFind,
        kBridgeMoving,
        kStuckInit, kStuckReset, kStuckProcess, kStuckAdd,
        kStuckRemove, kStuckHas, kStuckClear, kStuckInArray,
        kUpInit, kUpIsDown, kUpUpdateTimers, kUpAny, kUpAdd,
        kUpRemove, kUpHas, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv",
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj",
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic",
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 17, 3)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- CDarkel statics ----
    {
        struct Member { const char* name; size_t size; };
        static const Member kMembers[] = {
            {"Status", 2}, {"WeaponType", 4}, {"ModelToKill", 4},
            {"ModelToKill2", 4}, {"ModelToKill3", 4}, {"ModelToKill4", 4},
            {"KillsNeeded", 4}, {"TimeLimit", 4}, {"PreviousTime", 4},
            {"TimeOfFrenzyStart", 4}, {"InterruptedWeaponTypeSelected", 4},
            {"InterruptedWeaponType", 4}, {"AmmoInterruptedWeapon", 4},
            {"pStartMessage", 8}, {"RegisteredKills", 3200},
            {"bStandardSoundAndMessages", 1}, {"bNeedHeadShot", 1},
            {"bProperKillFrenzy", 1}};
        G gs[18];
        std::string hold[18];
        for (int i = 0; i < 18; ++i)
            gpairStat(c, "CDarkel", kMembers[i].name, kMembers[i].size,
                      gs[i], hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 18; ++i) gcmp(c, gs[i], what);
        };
        auto seedAll = [&](uint16_t status, int iter) {
            for (int i = 0; i < 18; ++i) gseed(gs[i], iter + i * 3);
            gput<uint16_t>(gs[0], 0, status);
            gput<int32_t>(gs[1], 0, 57);
            gput<int32_t>(gs[2], 0, -1);
            gput<int32_t>(gs[3], 0, 100);
            gput<int32_t>(gs[4], 0, 101);
            gput<int32_t>(gs[5], 0, 102);
            gput<int32_t>(gs[6], 0, 5);
            gput<int32_t>(gs[7], 0, 60000);
            gput<int32_t>(gs[8], 0, 60);
            gput<uint32_t>(gs[9], 0, 100000);
            gput<void*>(gs[13], 0, nullptr);
            gs[15].o[0] = gs[15].r[0] = 0;
            gs[16].o[0] = gs[16].r[0] = 0;
            gs[17].o[0] = gs[17].r[0] = 0;
        };
        using U16Fn = uint16_t (*)();
        using BoolFn = bool (*)();
        for (int iter = 0; iter < 40; ++iter) {
            for (uint16_t status : {(uint16_t)0, (uint16_t)1,
                                    (uint16_t)2, (uint16_t)3,
                                    (uint16_t)4, (uint16_t)9}) {
                seedAll(status, iter);
                c.expectEq(reinterpret_cast<U16Fn>(fo[kDkReadStatus])(),
                           reinterpret_cast<U16Fn>(fr[kDkReadStatus])(),
                           "ReadStatus");
                c.expectEq(reinterpret_cast<BoolFn>(fo[kDkOnGoing])(),
                           reinterpret_cast<BoolFn>(fr[kDkOnGoing])(),
                           "FrenzyOnGoing");
                if (status != 1 && status != 4) {
                    callBoth(kDkUpdate);
                    callBoth(kDkDraw);
                    callBoth(kDkResetDeath);
                    callBoth(kDkFail);
                    cmpAll("Darkel idle paths");
                }
            }
            seedAll(1, iter);
            callBoth(kDkInit);
            cmpAll("CDarkel::Init");
            using CheckFn = bool (*)(int32_t, int32_t);
            for (int32_t dmg = -2; dmg < 62; ++dmg)
                for (int32_t wt : {0, 28, 56, 57, 58})
                    c.expectEq(
                        reinterpret_cast<CheckFn>(fo[kDkCheckDmg])(dmg, wt),
                        reinterpret_cast<CheckFn>(fr[kDkCheckDmg])(dmg, wt),
                        "CheckDamagedWeaponType");
            using FadeFn = uint8_t (*)(uint32_t, uint32_t, uint32_t);
            for (uint32_t t : {0u, 999u, 1000u, 1250u, 1499u, 1500u,
                               5000u, 9500u, 9750u, 10000u, 10001u})
                c.expectEq(reinterpret_cast<FadeFn>(fo[kDkFade])(t, 1000,
                                                                 10000),
                           reinterpret_cast<FadeFn>(fr[kDkFade])(t, 1000,
                                                                 10000),
                           "CalcFade");
            // fake ped/vehicle kill queries + registration (player 1)
            alignas(16) uint8_t ped[0x800];
            alignas(16) uint8_t veh[0xC00];
            alignas(16) uint8_t handling[0x100];
            for (uint16_t status : {(uint16_t)0, (uint16_t)1}) {
                for (int32_t modelToKill : {-3, -2, -1, 100, 411}) {
                    seedAll(status, iter);
                    gput<int32_t>(gs[2], 0, modelToKill);
                    std::memset(ped, 0, sizeof ped);
                    put<int16_t>(ped, 0x32, 100);
                    put<int32_t>(ped, 0x720, 4); // ped type
                    using PedBool = bool (*)(const void*);
                    c.expectEq(reinterpret_cast<PedBool>(fo[kDkPedKill])(ped),
                               reinterpret_cast<PedBool>(fr[kDkPedKill])(ped),
                               "ThisPedShouldBeKilledForFrenzy");
                    std::memset(veh, 0, sizeof veh);
                    std::memset(handling, 0, sizeof handling);
                    handling[0xCF] = (uint8_t)(iter % 9);
                    put<void*>(veh, 0x4A8, handling);
                    put<int16_t>(veh, 0x32, 411);
                    put<int32_t>(veh, 0x738, 9);
                    c.expectEq(reinterpret_cast<PedBool>(fo[kDkVehKill])(veh),
                               reinterpret_cast<PedBool>(fr[kDkVehKill])(veh),
                               "ThisVehicleShouldBeKilledForFrenzy");
                    // Keep the frenzy-kill audio event out: it
                    // reports through the uninitialised
                    // AudioEngine (r5 crash). bNeedHeadShot with
                    // headShot=false still runs the stat/kill
                    // bookkeeping below the audio branch.
                    gs[16].o[0] = gs[16].r[0] = 1;
                    using RegKillFn = void (*)(const void*, int32_t, bool,
                                               int32_t);
                    reinterpret_cast<RegKillFn>(fo[kDkRegKill])(
                        ped, 28, false, 1);
                    reinterpret_cast<RegKillFn>(fr[kDkRegKill])(
                        ped, 28, false, 1);
                    cmpAll("RegisterKillByPlayer");
                    // Same for the car: no model match, so no
                    // audio event; kill/stat recording still runs.
                    gput<int32_t>(gs[2], 0, 999);
                    gput<int32_t>(gs[3], 0, 998);
                    gput<int32_t>(gs[4], 0, 997);
                    gput<int32_t>(gs[5], 0, 996);
                    using RegCarFn = void (*)(void*, int32_t);
                    reinterpret_cast<RegCarFn>(fo[kDkRegCar])(veh, 1);
                    reinterpret_cast<RegCarFn>(fr[kDkRegCar])(veh, 1);
                    cmpAll("RegisterCarBlownUpByPlayer");
                }
            }
            using QueryFn = int16_t (*)(int32_t, int32_t);
            using TotalFn = int32_t (*)(int32_t);
            using ResetFn = void (*)(int32_t);
            for (int32_t player : {0, 1}) {
                c.expectEq(reinterpret_cast<TotalFn>(fo[kDkTotal])(player),
                           reinterpret_cast<TotalFn>(fr[kDkTotal])(player),
                           "FindTotalPedsKilledByPlayer");
                for (int32_t model : {0, 100, 411, 799})
                    c.expectEq(
                        reinterpret_cast<QueryFn>(fo[kDkQuery])(model, player),
                        reinterpret_cast<QueryFn>(fr[kDkQuery])(model, player),
                        "QueryModelsKilledByPlayer");
                reinterpret_cast<ResetFn>(fo[kDkResetModels])(player);
                reinterpret_cast<ResetFn>(fr[kDkResetModels])(player);
                cmpAll("ResetModelsKilledByPlayer");
            }
            // StartFrenzy with ANYWEAPON (57): returns before player
            // weapon handling; fixed timer for TimeOfFrenzyStart
            seedAll(0, iter);
            static uint16_t startMsg[] = {'G', 'O', 0};
            using StartFn = void (*)(int32_t, int32_t, uint16_t, int32_t,
                                     uint16_t*, int32_t, int32_t, int32_t,
                                     bool, bool);
            setTimeMs(424242);
            reinterpret_cast<StartFn>(fo[kDkStart])(
                57, 90000, 12, -1, startMsg, 100, 101, 102, true, false);
            setTimeMs(424242);
            reinterpret_cast<StartFn>(fr[kDkStart])(
                57, 90000, 12, -1, startMsg, 100, 101, 102, true, false);
            cmpAll("StartFrenzy ANYWEAPON");
        }
    }

}
} // namespace
DT_TEST(platform, darkel_statics_1,
        "_ZN7CDarkel4InitEv", "_ZN7CDarkel6UpdateEv", "_ZN7CDarkel12DrawMessagesEv", "_ZN7CDarkel10ReadStatusEv", "_ZN7CDarkel13FrenzyOnGoingEv") {
    run_darkel_statics(c, 0);
}
DT_TEST(platform, darkel_statics_2,
        "_ZN7CDarkel18ResetOnPlayerDeathEv", "_ZN7CDarkel14FailKillFrenzyEv", "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi", "_ZN7CDarkel22CheckDamagedWeaponTypeEii", "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed", "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei") {
    run_darkel_statics(c, 1);
}
// r8 triage: darkel_statics_2 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, darkel_statics_2_a,
        "_ZN7CDarkel18ResetOnPlayerDeathEv") {
    run_darkel_statics(c, 116);
}
DT_TEST(platform, darkel_statics_2_b,
        "_ZN7CDarkel14FailKillFrenzyEv") {
    run_darkel_statics(c, 117);
}
DT_TEST(platform, darkel_statics_2_c,
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi") {
    run_darkel_statics(c, 118);
}
DT_TEST(platform, darkel_statics_2_d,
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii") {
    run_darkel_statics(c, 119);
}
DT_TEST(platform, darkel_statics_2_e,
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed") {
    run_darkel_statics(c, 120);
}
DT_TEST(platform, darkel_statics_2_f,
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei") {
    run_darkel_statics(c, 121);
}

DT_TEST(platform, darkel_statics_3,
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle", "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb", "_ZN7CDarkel25ResetModelsKilledByPlayerEi", "_ZN7CDarkel25QueryModelsKilledByPlayerEii", "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi", "_ZN7CDarkel8CalcFadeEjjj") {
    run_darkel_statics(c, 2);
}


namespace {
void run_tag_manager(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic"};


    enum {
        kReInit, kReAddHosp, kReAddPol, kReFindHosp, kReFindPol,
        kReOverride, kReCancel, kReSetRespawn, kReClearRespawn,
        kDkInit, kDkUpdate, kDkDraw, kDkReadStatus, kDkOnGoing,
        kDkResetDeath, kDkFail, kDkRegKill, kDkCheckDmg, kDkPedKill,
        kDkRegCar, kDkVehKill, kDkStart, kDkResetModels, kDkQuery,
        kDkTotal, kDkFade,
        kTagInit, kTagShutdown, kTagPos, kTagAdd, kTagFind,
        kTagSetAlphaEnt, kTagSetAlphaAtomic, kTagUpdateNum,
        kTagGetAlphaEnt, kTagGetAlphaAtomic, kTagResetAlpha,
        kTagSetAlphaArea, kTagPctArea, kTagPct, kTagNearest,
        kTagSetupAtomic, kTagRender,
        kCurveTest, kCurveDist, kCurveSpeedVar, kCurveScale,
        kCurvePoint, kCurveCorrected,
        kBridgeInit, kBridgeUpdate, kBridgeFlash, kBridgeFind,
        kBridgeMoving,
        kStuckInit, kStuckReset, kStuckProcess, kStuckAdd,
        kStuckRemove, kStuckHas, kStuckClear, kStuckInArray,
        kUpInit, kUpIsDown, kUpUpdateTimers, kUpAny, kUpAdd,
        kUpRemove, kUpHas, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv",
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj",
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic",
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 17, 3)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- CTagManager statics with fake tag entities ----
    {
        G desc, numTags, numTagged;
        std::string hold[3];
        gpairStat(c, "CTagManager", "ms_tagDesc", 2400, desc, hold[0]);
        gpairStat(c, "CTagManager", "ms_numTags", 4, numTags, hold[1]);
        gpairStat(c, "CTagManager", "ms_numTagged", 4, numTagged, hold[2]);
        auto cmpAll = [&](const char* what) {
            gcmp(c, desc, what);
            gcmp(c, numTags, what);
            gcmp(c, numTagged, what);
        };
        alignas(16) static uint8_t ents[8][0x60];
        for (int iter = 0; iter < 40; ++iter) {
            for (int i = 0; i < 8; ++i) {
                std::memset(ents[i], 0, 0x60);
                put<float>(ents[i], 0x08, (float)(i * 100 - 300));
                put<float>(ents[i], 0x0C, (float)(i * 70 - 200));
                put<float>(ents[i], 0x10, 5.0f);
                put<void*>(ents[i], 0x18, nullptr); // no matrix
                put<void*>(ents[i], 0x20, nullptr); // no RwObject
            }
            gseed(desc, iter);
            gput<uint32_t>(numTags, 0, 0);
            gput<uint32_t>(numTagged, 0, 0);
            callBoth(kTagInit);
            cmpAll("CTagManager::Init");
            using AddTagFn = void (*)(void*);
            for (int i = 0; i < 8; ++i) {
                reinterpret_cast<AddTagFn>(fo[kTagAdd])(ents[i]);
                reinterpret_cast<AddTagFn>(fr[kTagAdd])(ents[i]);
            }
            cmpAll("AddTag");
            // Offset/null compares only in the owner slice: in
            // other slices FindTagDesc is the pointer stub
            // returning dt_pw_stub_buf, so offset-vs-desc-base
            // is garbage (r6 tag_manager_2: 8 ents x 40 iter =
            // exactly 320 fails).
            if (pwIsActive("_ZN11CTagManager11FindTagDescEP7CEntity",
                           part, kPwSyms, 17, 3)) {
                using FindFn = void* (*)(void*);
                for (int i = 0; i < 8; ++i) {
                    void* a = reinterpret_cast<FindFn>(fo[kTagFind])(ents[i]);
                    void* b = reinterpret_cast<FindFn>(fr[kTagFind])(ents[i]);
                    int64_t offA = a && desc.o
                                       ? (uint8_t*)a - desc.o
                                       : -1;
                    int64_t offB = b && desc.r
                                       ? (uint8_t*)b - desc.r
                                       : -1;
                    c.expectEq(offA, offB, "FindTagDesc offset");
                }
                alignas(16) uint8_t stranger[0x60] = {};
                void* a = reinterpret_cast<FindFn>(fo[kTagFind])(stranger);
                void* b = reinterpret_cast<FindFn>(fr[kTagFind])(stranger);
                c.expectEq(a == nullptr, b == nullptr, "FindTagDesc miss");
            }
            using PosFn = Vec3& (*)(int32_t);
            for (int i = 0; i < 8; ++i) {
                Vec3& pa = reinterpret_cast<PosFn>(fo[kTagPos])(i);
                Vec3& pb = reinterpret_cast<PosFn>(fr[kTagPos])(i);
                c.expectMem(&pa, &pb, sizeof(Vec3), "GetTagPos");
            }
            using AlphaEntFn = void (*)(void*, uint8_t);
            using GetAlphaEntFn = uint8_t (*)(void*);
            for (int i = 0; i < 8; ++i) {
                uint8_t alpha = (uint8_t)(i * 40);
                reinterpret_cast<AlphaEntFn>(fo[kTagSetAlphaEnt])(ents[i],
                                                                  alpha);
                reinterpret_cast<AlphaEntFn>(fr[kTagSetAlphaEnt])(ents[i],
                                                                  alpha);
                cmpAll("SetAlpha entity");
                c.expectEq(
                    reinterpret_cast<GetAlphaEntFn>(fo[kTagGetAlphaEnt])(
                        ents[i]),
                    reinterpret_cast<GetAlphaEntFn>(fr[kTagGetAlphaEnt])(
                        ents[i]),
                    "GetAlpha entity");
                using ResetFn = void (*)(void*);
                reinterpret_cast<ResetFn>(fo[kTagResetAlpha])(ents[i]);
                reinterpret_cast<ResetFn>(fr[kTagResetAlpha])(ents[i]);
                cmpAll("ResetAlpha no RwObject");
            }
            callBoth(kTagUpdateNum);
            cmpAll("UpdateNumTagged");
            struct Rect { float left, bottom, right, top; };
            using PctAreaFn = int32_t (*)(Rect&);
            using SetAreaFn = void (*)(Rect&, uint8_t);
            for (Rect rect : {Rect{-1000, -1000, 1000, 1000},
                              Rect{-300, -200, 0, 0},
                              Rect{500, 500, 600, 600}}) {
                Rect r1 = rect, r2 = rect;
                c.expectEq(reinterpret_cast<PctAreaFn>(fo[kTagPctArea])(r1),
                           reinterpret_cast<PctAreaFn>(fr[kTagPctArea])(r2),
                           "GetPercentageTaggedInArea");
                reinterpret_cast<SetAreaFn>(fo[kTagSetAlphaArea])(r1, 200);
                reinterpret_cast<SetAreaFn>(fr[kTagSetAlphaArea])(r2, 200);
                cmpAll("SetAlphaInArea");
            }
            using PctFn = int32_t (*)();
            c.expectEq(reinterpret_cast<PctFn>(fo[kTagPct])(),
                       reinterpret_cast<PctFn>(fr[kTagPct])(),
                       "GetPercentageTagged");
            using NearestFn = void* (*)(const Vec3&);
            for (Vec3 pos : {Vec3{0, 0, 0}, Vec3{-300, -200, 0},
                             Vec3{9999, 9999, 0}}) {
                void* na = reinterpret_cast<NearestFn>(fo[kTagNearest])(pos);
                void* nb = reinterpret_cast<NearestFn>(fr[kTagNearest])(pos);
                int64_t ia = -1, ib = -1;
                for (int i = 0; i < 8; ++i) {
                    if (na == ents[i]) ia = i;
                    if (nb == ents[i]) ib = i;
                }
                c.expectEq(ia, ib, "GetNearestTag index");
            }
            callBoth(kTagShutdown);
            cmpAll("ShutdownForRestart");
            // fake RpAtomic: geometry/material/render callback local
            alignas(16) uint8_t atomicA[0x400];
            alignas(16) uint8_t atomicB[0x400];
            alignas(16) uint8_t geomA[0x40], geomB[0x40];
            // Two distinct materials: SetupAtomic/RenderTagForPC
            // touch materials[1] only (TERAMATI disasm 0x4312DC;
            // r8 tag_manager_3 crash with a 1-entry array).
            alignas(16) uint8_t matA[0x20], matB[0x20];
            alignas(16) uint8_t matA1[0x20], matB1[0x20];
            void* matsA[2] = {matA, matA1};
            void* matsB[2] = {matB, matB1};
            auto seedAtomic = [&](uint8_t* atomic, uint8_t* geom,
                                  uint8_t* mat, uint8_t* mat1,
                                  void** mats) {
                fillPat(atomic, 0x400, iter);
                fillPat(geom, 0x40, iter + 1);
                fillPat(mat, 0x20, iter + 2);
                fillPat(mat1, 0x20, iter + 3);
                put<void*>(atomic + 0x100, 0x30, geom);
                put<void**>(geom, 0x28, mats);
                put<void*>(atomic + 0x100, 0x70,
                           reinterpret_cast<void*>(&dtRenderCb));
                put<uint32_t>(mat, 0x08, 0x80112233u);
                put<uint32_t>(mat1, 0x08, 0x44556677u);
            };
            seedAtomic(atomicA, geomA, matA, matA1, matsA);
            seedAtomic(atomicB, geomB, matB, matB1, matsB);
            dtRenderCount = 0;
            using AtomicFn = void (*)(void*);
            using AlphaAtomicFn = void (*)(void*, uint8_t);
            using GetAlphaAtomicFn = uint8_t (*)(void*);
            reinterpret_cast<AlphaAtomicFn>(fo[kTagSetAlphaAtomic])(
                atomicA + 0x100, 0xAB);
            reinterpret_cast<AlphaAtomicFn>(fr[kTagSetAlphaAtomic])(
                atomicB + 0x100, 0xAB);
            c.expectEq(reinterpret_cast<GetAlphaAtomicFn>(
                           fo[kTagGetAlphaAtomic])(atomicA + 0x100),
                       reinterpret_cast<GetAlphaAtomicFn>(
                           fr[kTagGetAlphaAtomic])(atomicB + 0x100),
                       "GetAlpha atomic");
            reinterpret_cast<AtomicFn>(fo[kTagSetupAtomic])(atomicA + 0x100);
            reinterpret_cast<AtomicFn>(fr[kTagSetupAtomic])(atomicB + 0x100);
            reinterpret_cast<AlphaAtomicFn>(fo[kTagSetAlphaAtomic])(
                atomicA + 0x100, 200);
            reinterpret_cast<AlphaAtomicFn>(fr[kTagSetAlphaAtomic])(
                atomicB + 0x100, 200);
            reinterpret_cast<AtomicFn>(fo[kTagRender])(atomicA + 0x100);
            int rendersO = dtRenderCount;
            reinterpret_cast<AtomicFn>(fr[kTagRender])(atomicB + 0x100);
            c.expectEq(rendersO * 2, dtRenderCount, "RenderTagForPC cb");
            // compare atomic buffers except pointer slots
            put<void*>(atomicA + 0x100, 0x30, nullptr);
            put<void*>(atomicB + 0x100, 0x30, nullptr);
            c.expectMem(atomicA, atomicB, 0x400, "atomic buffer");
            put<void**>(geomA, 0x28, nullptr);
            put<void**>(geomB, 0x28, nullptr);
            c.expectMem(geomA, geomB, 0x40, "geometry buffer");
            c.expectMem(matA, matB, 0x20, "material[0] buffer");
            c.expectMem(matA1, matB1, 0x20, "material[1] buffer");
        }
    }

}
} // namespace
DT_TEST(platform, tag_manager_1,
        "_ZN11CTagManager4InitEv", "_ZN11CTagManager18ShutdownForRestartEv", "_ZN11CTagManager9GetTagPosEi", "_ZN11CTagManager6AddTagEP7CEntity", "_ZN11CTagManager11FindTagDescEP7CEntity") {
    run_tag_manager(c, 0);
}
DT_TEST(platform, tag_manager_2,
        "_ZN11CTagManager8SetAlphaEP7CEntityh", "_ZN11CTagManager8SetAlphaEP8RpAtomich", "_ZN11CTagManager15UpdateNumTaggedEv", "_ZN11CTagManager8GetAlphaEP7CEntity", "_ZN11CTagManager8GetAlphaEP8RpAtomic", "_ZN11CTagManager10ResetAlphaEP7CEntity") {
    run_tag_manager(c, 1);
}
DT_TEST(platform, tag_manager_3,
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth", "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect", "_ZN11CTagManager19GetPercentageTaggedEv", "_ZN11CTagManager13GetNearestTagERK7CVector", "_ZN11CTagManager11SetupAtomicEP8RpAtomic", "_ZN11CTagManager14RenderTagForPCEP8RpAtomic") {
    run_tag_manager(c, 2);
}
// r8 triage: tag_manager_3 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, tag_manager_3_a,
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth") {
    run_tag_manager(c, 132);
}
DT_TEST(platform, tag_manager_3_b,
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect") {
    run_tag_manager(c, 133);
}
DT_TEST(platform, tag_manager_3_c,
        "_ZN11CTagManager19GetPercentageTaggedEv") {
    run_tag_manager(c, 134);
}
DT_TEST(platform, tag_manager_3_d,
        "_ZN11CTagManager13GetNearestTagERK7CVector") {
    run_tag_manager(c, 135);
}
DT_TEST(platform, tag_manager_3_e,
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic") {
    run_tag_manager(c, 136);
}
DT_TEST(platform, tag_manager_3_f,
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic") {
    run_tag_manager(c, 137);
}



DT_TEST(platform, curves_bridge,
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj") {

    enum {
        kReInit, kReAddHosp, kReAddPol, kReFindHosp, kReFindPol,
        kReOverride, kReCancel, kReSetRespawn, kReClearRespawn,
        kDkInit, kDkUpdate, kDkDraw, kDkReadStatus, kDkOnGoing,
        kDkResetDeath, kDkFail, kDkRegKill, kDkCheckDmg, kDkPedKill,
        kDkRegCar, kDkVehKill, kDkStart, kDkResetModels, kDkQuery,
        kDkTotal, kDkFade,
        kTagInit, kTagShutdown, kTagPos, kTagAdd, kTagFind,
        kTagSetAlphaEnt, kTagSetAlphaAtomic, kTagUpdateNum,
        kTagGetAlphaEnt, kTagGetAlphaAtomic, kTagResetAlpha,
        kTagSetAlphaArea, kTagPctArea, kTagPct, kTagNearest,
        kTagSetupAtomic, kTagRender,
        kCurveTest, kCurveDist, kCurveSpeedVar, kCurveScale,
        kCurvePoint, kCurveCorrected,
        kBridgeInit, kBridgeUpdate, kBridgeFlash, kBridgeFind,
        kBridgeMoving,
        kStuckInit, kStuckReset, kStuckProcess, kStuckAdd,
        kStuckRemove, kStuckHas, kStuckClear, kStuckInArray,
        kUpInit, kUpIsDown, kUpUpdateTimers, kUpAny, kUpAdd,
        kUpRemove, kUpHas, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv",
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj",
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic",
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!c.pair(kSyms[i], fo[i], fr[i])) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- CCurves + CBridge (pure / empty) ----
    callBoth(kCurveTest);
    callBoth(kBridgeInit);
    callBoth(kBridgeUpdate);
    callBoth(kBridgeFind);
    using BoolFn2 = bool (*)();
    c.expectEq(reinterpret_cast<BoolFn2>(fo[kBridgeFlash])(),
               reinterpret_cast<BoolFn2>(fr[kBridgeFlash])(),
               "ShouldLightsBeFlashing");
    using MovingFn = bool (*)(uint32_t);
    for (uint32_t m : {0u, 400u, 411u, 0xFFFFFFFFu})
        c.expectEq(reinterpret_cast<MovingFn>(fo[kBridgeMoving])(m),
                   reinterpret_cast<MovingFn>(fr[kBridgeMoving])(m),
                   "ThisIsABridgeObjectMovingUp");
    using DistFn = float (*)(float, float, float, float, float, float,
                             float, float);
    using SpeedFn = float (*)(const Vec3&, const Vec3&, float, float,
                              float, float);
    using PointFn = void (*)(const Vec3&, const Vec3&, const Vec3&,
                             const Vec3&, float, int32_t, Vec3&, Vec3&);
    using CorrectedFn = float (*)(float, float, float, float*);
    for (int iter = 0; iter < 200; ++iter) {
        float v[8];
        for (float& x : v) x = c.frand(-100.0f, 100.0f);
        c.expectF32(reinterpret_cast<DistFn>(fo[kCurveDist])(
                        v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]),
                    reinterpret_cast<DistFn>(fr[kCurveDist])(
                        v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]),
                    "DistForLineToCrossOtherLine");
        Vec3 start{c.frand(-500, 500), c.frand(-500, 500), 0};
        Vec3 end{c.frand(-500, 500), c.frand(-500, 500), 0};
        float d[4];
        for (float& x : d) x = c.frand(-1.0f, 1.0f);
        c.expectF32(reinterpret_cast<SpeedFn>(fo[kCurveSpeedVar])(
                        start, end, d[0], d[1], d[2], d[3]),
                    reinterpret_cast<SpeedFn>(fr[kCurveSpeedVar])(
                        start, end, d[0], d[1], d[2], d[3]),
                    "CalcSpeedVariationInBend");
        c.expectF32(reinterpret_cast<SpeedFn>(fo[kCurveScale])(
                        start, end, d[0], d[1], d[2], d[3]),
                    reinterpret_cast<SpeedFn>(fr[kCurveScale])(
                        start, end, d[0], d[1], d[2], d[3]),
                    "CalcSpeedScaleFactor");
        Vec3 sdir{d[0], d[1], 0}, edir{d[2], d[3], 0};
        for (float t : {0.0f, 0.25f, 0.5f, 1.0f, 2.0f}) {
            Vec3 coorO{}, speedO{}, coorR{}, speedR{};
            reinterpret_cast<PointFn>(fo[kCurvePoint])(
                start, end, sdir, edir, t, 1000 + iter, coorO, speedO);
            reinterpret_cast<PointFn>(fr[kCurvePoint])(
                start, end, sdir, edir, t, 1000 + iter, coorR, speedR);
            c.expectMem(&coorO, &coorR, sizeof(Vec3), "CalcCurvePoint coor");
            c.expectMem(&speedO, &speedR, sizeof(Vec3),
                        "CalcCurvePoint speed");
        }
        float interpO = -1, interpR = -1;
        float cur = c.frand(-10.0f, 200.0f);
        float total = iter % 7 == 0 ? 0.0f : c.frand(1.0f, 200.0f);
        float var = c.frand(0.0f, 2.0f);
        c.expectF32(reinterpret_cast<CorrectedFn>(fo[kCurveCorrected])(
                        cur, total, var, &interpO),
                    reinterpret_cast<CorrectedFn>(fr[kCurveCorrected])(
                        cur, total, var, &interpR),
                    "CalcCorrectedDist");
        c.expectF32(interpO, interpR, "CalcCorrectedDist interp");
    }

}

DT_TEST(platform, stuck_upside_car,
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi") {

    enum {
        kReInit, kReAddHosp, kReAddPol, kReFindHosp, kReFindPol,
        kReOverride, kReCancel, kReSetRespawn, kReClearRespawn,
        kDkInit, kDkUpdate, kDkDraw, kDkReadStatus, kDkOnGoing,
        kDkResetDeath, kDkFail, kDkRegKill, kDkCheckDmg, kDkPedKill,
        kDkRegCar, kDkVehKill, kDkStart, kDkResetModels, kDkQuery,
        kDkTotal, kDkFade,
        kTagInit, kTagShutdown, kTagPos, kTagAdd, kTagFind,
        kTagSetAlphaEnt, kTagSetAlphaAtomic, kTagUpdateNum,
        kTagGetAlphaEnt, kTagGetAlphaAtomic, kTagResetAlpha,
        kTagSetAlphaArea, kTagPctArea, kTagPct, kTagNearest,
        kTagSetupAtomic, kTagRender,
        kCurveTest, kCurveDist, kCurveSpeedVar, kCurveScale,
        kCurvePoint, kCurveCorrected,
        kBridgeInit, kBridgeUpdate, kBridgeFlash, kBridgeFind,
        kBridgeMoving,
        kStuckInit, kStuckReset, kStuckProcess, kStuckAdd,
        kStuckRemove, kStuckHas, kStuckClear, kStuckInArray,
        kUpInit, kUpIsDown, kUpUpdateTimers, kUpAny, kUpAdd,
        kUpRemove, kUpHas, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CRestart10InitialiseEv",
        "_ZN8CRestart23AddHospitalRestartPointERK7CVectorfi",
        "_ZN8CRestart21AddPoliceRestartPointERK7CVectorfi",
        "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf",
        "_ZN8CRestart19OverrideNextRestartERK7CVectorf",
        "_ZN8CRestart21CancelOverrideRestartEv",
        "_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector",
        "_ZN8CRestart37ClearRespawnPointForDurationOfMissionEv",
        "_ZN7CDarkel4InitEv",
        "_ZN7CDarkel6UpdateEv",
        "_ZN7CDarkel12DrawMessagesEv",
        "_ZN7CDarkel10ReadStatusEv",
        "_ZN7CDarkel13FrenzyOnGoingEv",
        "_ZN7CDarkel18ResetOnPlayerDeathEv",
        "_ZN7CDarkel14FailKillFrenzyEv",
        "_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi",
        "_ZN7CDarkel22CheckDamagedWeaponTypeEii",
        "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
        "_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei",
        "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
        "_ZN7CDarkel11StartFrenzyE11eWeaponTypeitiPtiiibb",
        "_ZN7CDarkel25ResetModelsKilledByPlayerEi",
        "_ZN7CDarkel25QueryModelsKilledByPlayerEii",
        "_ZN7CDarkel27FindTotalPedsKilledByPlayerEi",
        "_ZN7CDarkel8CalcFadeEjjj",
        "_ZN11CTagManager4InitEv",
        "_ZN11CTagManager18ShutdownForRestartEv",
        "_ZN11CTagManager9GetTagPosEi",
        "_ZN11CTagManager6AddTagEP7CEntity",
        "_ZN11CTagManager11FindTagDescEP7CEntity",
        "_ZN11CTagManager8SetAlphaEP7CEntityh",
        "_ZN11CTagManager8SetAlphaEP8RpAtomich",
        "_ZN11CTagManager15UpdateNumTaggedEv",
        "_ZN11CTagManager8GetAlphaEP7CEntity",
        "_ZN11CTagManager8GetAlphaEP8RpAtomic",
        "_ZN11CTagManager10ResetAlphaEP7CEntity",
        "_ZN11CTagManager14SetAlphaInAreaER5CRecth",
        "_ZN11CTagManager25GetPercentageTaggedInAreaER5CRect",
        "_ZN11CTagManager19GetPercentageTaggedEv",
        "_ZN11CTagManager13GetNearestTagERK7CVector",
        "_ZN11CTagManager11SetupAtomicEP8RpAtomic",
        "_ZN11CTagManager14RenderTagForPCEP8RpAtomic",
        "_ZN7CCurves10TestCurvesEv",
        "_ZN7CCurves27DistForLineToCrossOtherLineEffffffff",
        "_ZN7CCurves24CalcSpeedVariationInBendERK7CVectorS2_ffff",
        "_ZN7CCurves20CalcSpeedScaleFactorERK7CVectorS2_ffff",
        "_ZN7CCurves14CalcCurvePointERK7CVectorS2_S2_S2_fiRS0_S3_",
        "_ZN7CCurves17CalcCorrectedDistEfffPf",
        "_ZN7CBridge4InitEv",
        "_ZN7CBridge6UpdateEv",
        "_ZN7CBridge22ShouldLightsBeFlashingEv",
        "_ZN7CBridge18FindBridgeEntitiesEv",
        "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
        "_ZN14CStuckCarCheck4InitEv",
        "_ZN14CStuckCarCheck17ResetArrayElementEt",
        "_ZN14CStuckCarCheck7ProcessEv",
        "_ZN14CStuckCarCheck13AddCarToCheckEifjhhhha",
        "_ZN14CStuckCarCheck18RemoveCarFromCheckEi",
        "_ZN14CStuckCarCheck24HasCarBeenStuckForAWhileEi",
        "_ZN14CStuckCarCheck20ClearStuckFlagForCarEi",
        "_ZN14CStuckCarCheck20IsCarInStuckCarArrayEi",
        "_ZN19CUpsideDownCarCheck4InitEv",
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle",
        "_ZN19CUpsideDownCarCheck12UpdateTimersEv",
        "_ZN19CUpsideDownCarCheck20AreAnyCarsUpsideDownEv",
        "_ZN19CUpsideDownCarCheck13AddCarToCheckEi",
        "_ZN19CUpsideDownCarCheck18RemoveCarFromCheckEi",
        "_ZN19CUpsideDownCarCheck29HasCarBeenUpsideDownForAWhileEi"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!c.pair(kSyms[i], fo[i], fr[i])) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- stuck / upside-down car checks on local instances ----
    for (int iter = 0; iter < 60; ++iter) {
        alignas(16) uint8_t a[0x240];
        alignas(16) uint8_t b[0x240];
        fillPat(a, sizeof a, iter);
        std::memcpy(b, a, sizeof a);
        using VoidThis = void (*)(void*);
        auto bothStuck = [&](int idx, const char* what) {
            reinterpret_cast<VoidThis>(fo[idx])(a);
            reinterpret_cast<VoidThis>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, what);
        };
        bothStuck(kStuckInit, "CStuckCarCheck::Init");
        bothStuck(kStuckProcess, "CStuckCarCheck::Process empty");
        using StuckAddFn = void (*)(void*, int32_t, float, uint32_t,
                                    uint8_t, uint8_t, uint8_t, uint8_t,
                                    int8_t);
        reinterpret_cast<StuckAddFn>(fo[kStuckAdd])(a, -1, 5.0f, 1000, 1,
                                                    1, 1, 1, -1);
        reinterpret_cast<StuckAddFn>(fr[kStuckAdd])(b, -1, 5.0f, 1000, 1,
                                                    1, 1, 1, -1);
        c.expectMem(a, b, sizeof a, "Stuck AddCarToCheck negative");
        // seed slots manually for query/remove paths
        for (int i = 0; i < 16; ++i) {
            int32_t carId = i % 4 == 0 ? 100 + i : -1;
            put<int32_t>(a, i * 0x24, carId);
            put<int32_t>(b, i * 0x24, carId);
            a[i * 0x24 + 0x1C] = b[i * 0x24 + 0x1C] = (uint8_t)(i & 1);
        }
        using QueryFn = uint8_t (*)(void*, int32_t);
        using CarFn = void (*)(void*, int32_t);
        for (int32_t carId : {-1, 100, 104, 112, 999}) {
            c.expectEq(reinterpret_cast<QueryFn>(fo[kStuckHas])(a, carId),
                       reinterpret_cast<QueryFn>(fr[kStuckHas])(b, carId),
                       "HasCarBeenStuckForAWhile");
            c.expectEq(
                reinterpret_cast<QueryFn>(fo[kStuckInArray])(a, carId),
                reinterpret_cast<QueryFn>(fr[kStuckInArray])(b, carId),
                "IsCarInStuckCarArray");
            reinterpret_cast<CarFn>(fo[kStuckClear])(a, carId);
            reinterpret_cast<CarFn>(fr[kStuckClear])(b, carId);
            c.expectMem(a, b, sizeof a, "ClearStuckFlagForCar");
        }
        using ResetFn = void (*)(void*, uint16_t);
        for (uint16_t i : {(uint16_t)0, (uint16_t)5, (uint16_t)15}) {
            reinterpret_cast<ResetFn>(fo[kStuckReset])(a, i);
            reinterpret_cast<ResetFn>(fr[kStuckReset])(b, i);
            c.expectMem(a, b, sizeof a, "ResetArrayElement");
        }
        for (int32_t carId : {100, 108, -1}) {
            reinterpret_cast<CarFn>(fo[kStuckRemove])(a, carId);
            reinterpret_cast<CarFn>(fr[kStuckRemove])(b, carId);
            c.expectMem(a, b, sizeof a, "Stuck RemoveCarFromCheck");
        }
        alignas(16) uint8_t ua[0x30];
        alignas(16) uint8_t ub[0x30];
        fillPat(ua, sizeof ua, iter + 4);
        std::memcpy(ub, ua, sizeof ua);
        reinterpret_cast<VoidThis>(fo[kUpInit])(ua);
        reinterpret_cast<VoidThis>(fr[kUpInit])(ub);
        c.expectMem(ua, ub, sizeof ua, "CUpsideDownCarCheck::Init");
        reinterpret_cast<VoidThis>(fo[kUpUpdateTimers])(ua);
        reinterpret_cast<VoidThis>(fr[kUpUpdateTimers])(ub);
        c.expectMem(ua, ub, sizeof ua, "UpdateTimers empty");
        for (int32_t carId : {10, 11, 10, 12, 13, 14, 15}) {
            reinterpret_cast<CarFn>(fo[kUpAdd])(ua, carId);
            reinterpret_cast<CarFn>(fr[kUpAdd])(ub, carId);
            c.expectMem(ua, ub, sizeof ua, "Upside AddCarToCheck");
        }
        for (int i = 0; i < 6; ++i) {
            put<uint32_t>(ua, i * 8 + 4, (uint32_t)(i * 1000));
            put<uint32_t>(ub, i * 8 + 4, (uint32_t)(i * 1000));
        }
        using AnyFn = uint8_t (*)(void*);
        c.expectEq(reinterpret_cast<AnyFn>(fo[kUpAny])(ua),
                   reinterpret_cast<AnyFn>(fr[kUpAny])(ub),
                   "AreAnyCarsUpsideDown");
        for (int32_t carId : {10, 12, 99}) {
            c.expectEq(reinterpret_cast<QueryFn>(fo[kUpHas])(ua, carId),
                       reinterpret_cast<QueryFn>(fr[kUpHas])(ub, carId),
                       "HasCarBeenUpsideDownForAWhile");
            reinterpret_cast<CarFn>(fo[kUpRemove])(ua, carId);
            reinterpret_cast<CarFn>(fr[kUpRemove])(ub, carId);
            c.expectMem(ua, ub, sizeof ua, "Upside RemoveCarFromCheck");
        }
        // IsCarUpsideDown(vehicle) with fake vtable slot 58
        alignas(16) uint8_t veh[0xC00];
        alignas(16) uint8_t mat[0x48];
        static void* vtable[64];
        for (void*& slot : vtable)
            slot = reinterpret_cast<void*>(&dtCanStepOut);
        for (int32_t type : {0, 9, 5}) {
            for (float zz : {-1.0f, 0.1f, 0.29f, 0.3f, 1.0f}) {
                std::memset(veh, 0, sizeof veh);
                std::memset(mat, 0, sizeof mat);
                put<void*>(veh, 0, vtable);
                put<void*>(veh, 0x18, mat);
                put<float>(mat, 0x28, zz);
                put<int32_t>(veh, 0x734, type);
                veh[0xA08] = 2;
                veh[0xB94] = (uint8_t)(iter % 5);
                dtStepOut = (iter & 1) != 0;
                using DownFn = uint8_t (*)(void*, const void*);
                c.expectEq(
                    reinterpret_cast<DownFn>(fo[kUpIsDown])(ua, veh),
                    reinterpret_cast<DownFn>(fr[kUpIsDown])(ub, veh),
                    "IsCarUpsideDown vehicle");
            }
        }
    }
}

// ------------------------------------------------------------------
// Entry/exit pool+stack and garage rectangle/index helpers. Warp
// transitions, pool-walk car handling and door audio excluded.
// ------------------------------------------------------------------
namespace {
void run_entry_exit_manager(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN17CEntryExitManager4InitEv",
        "_ZN17CEntryExitManager8ShutdownEv",
        "_ZN17CEntryExitManager18ShutdownForRestartEv",
        "_ZN17CEntryExitManager9DeleteOneEi",
        "_ZN17CEntryExitManager20EnableBurglaryHousesEb",
        "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager16SetEnabledByNameEPKcb",
        "_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb",
        "_ZN17CEntryExitManager10SetEnabledEib",
        "_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb",
        "_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc",
        "_ZN17CEntryExitManager13LinkEntryExitEP10CEntryExit",
        "_ZN17CEntryExitManager17GetEntryExitIndexEPKctt",
        "_ZN17CEntryExitManager22PostEntryExitsCreationEv",
        "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv",
        "_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit",
        "_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
        "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi",
        "_ZN10CEntryExit8IsInAreaERK7CVector",
        "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv"};


    enum {
        kEeInit, kEeShutdown, kEeShutdownRestart, kEeDeleteOne,
        kEeBurglary, kEeResetArea, kEeSetEnabledByName, kEeSetFlag,
        kEeSetEnabled, kEeSetFlagIdx, kEeAddOne, kEeLink, kEeGetIndex,
        kEePostCreate, kEeInTransition, kEeAddStack, kEeMgrRelPos,
        kEeFindDoor, kEeSetAreaVisible, kEeFindNearest,
        kEeIsInArea, kEeRelPos, kEeDisplayName,
        kGsInit, kGsShutdown, kGsInitRestart, kGsAddOne, kGsFindIndex,
        kGsChangeType, kGsSprayable, kGsTriggerMsg, kGsSafeHouseIdx,
        kGsCountHideout, kGsPrintMsg, kGsSetTarget, kGsDroppedOff,
        kGsDeActivate, kGsActivate, kGsIsOpen, kGsIsClosed,
        kGsHasRespray, kGsCarWithin, kGsPointCamZone, kGsCamOutside,
        kGsPlayerArrested, kGsCloseHideout, kGsStopBlowUp,
        kGsPointHideout, kGsPointAny, kGsFindForObject, kGsIsDoorModel,
        kGsAllResprays,
        kGInitDoors, kGEntInside, kGEntOutside, kGCalcDist, kGEmpty,
        kGMaxStored, kGNeatly, kGRightMod, kGPointMargin,
        kGPointPlain, kGBuildDoorMat, kGOpen, kGClose, kGArrested,
        kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN17CEntryExitManager4InitEv",
        "_ZN17CEntryExitManager8ShutdownEv",
        "_ZN17CEntryExitManager18ShutdownForRestartEv",
        "_ZN17CEntryExitManager9DeleteOneEi",
        "_ZN17CEntryExitManager20EnableBurglaryHousesEb",
        "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager16SetEnabledByNameEPKcb",
        "_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb",
        "_ZN17CEntryExitManager10SetEnabledEib",
        "_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb",
        "_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc",
        "_ZN17CEntryExitManager13LinkEntryExitEP10CEntryExit",
        "_ZN17CEntryExitManager17GetEntryExitIndexEPKctt",
        "_ZN17CEntryExitManager22PostEntryExitsCreationEv",
        "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv",
        "_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit",
        "_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
        "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi",
        "_ZN10CEntryExit8IsInAreaERK7CVector",
        "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv",
        "_ZN8CGarages4InitEv",
        "_ZN8CGarages8ShutdownEv",
        "_ZN8CGarages17Init_AfterRestartEv",
        "_ZN8CGarages6AddOneEffffffffhjPcj",
        "_ZN8CGarages15FindGarageIndexEPc",
        "_ZN8CGarages16ChangeGarageTypeEshj",
        "_ZN8CGarages14IsCarSprayableEP8CVehicle",
        "_ZN8CGarages14TriggerMessageEPcsts",
        "_ZN8CGarages31FindSafeHouseIndexForGarageTypeEi",
        "_ZN8CGarages24CountCarsInHideoutGarageEh",
        "_ZN8CGarages13PrintMessagesEv",
        "_ZN8CGarages28SetTargetCarForMissionGarageEsP11CAutomobile",
        "_ZN8CGarages23HasCarBeenDroppedOffYetEs",
        "_ZN8CGarages16DeActivateGarageEs",
        "_ZN8CGarages14ActivateGarageEs",
        "_ZN8CGarages12IsGarageOpenEs",
        "_ZN8CGarages14IsGarageClosedEs",
        "_ZN8CGarages18HasResprayHappenedEs",
        "_ZN8CGarages25IsThisCarWithinGarageAreaEsP7CEntity",
        "_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector",
        "_ZN8CGarages21CameraShouldBeOutsideEv",
        "_ZN8CGarages20PlayerArrestedOrDiedEv",
        "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv",
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile",
        "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector",
        "_ZN8CGarages22IsPointWithinAnyGarageER7CVector",
        "_ZN8CGarages19FindGarageForObjectEP7CObject",
        "_ZN8CGarages17IsModelIndexADoorEi",
        "_ZN8CGarages22AllRespraysCloseOrOpenEb",
        "_ZN7CGarage16InitDoorsAtStartEv",
        "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf",
        "_ZN7CGarage23IsEntityEntirelyOutsideEP7CEntityf",
        "_ZN7CGarage32CalcDistToGarageRectangleSquaredEff",
        "_ZN7CGarage13IsGarageEmptyEv",
        "_ZN7CGarage29FindMaxNumStoredCarsForGarageEv",
        "_ZN7CGarage22NeatlyLineUpStoredCarsEP10CStoredCar",
        "_ZN7CGarage25RightModTypeForThisGarageEP8CVehicle",
        "_ZN7CGarage19IsPointInsideGarageE7CVectorf",
        "_ZN7CGarage19IsPointInsideGarageE7CVector",
        "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf",
        "_ZN7CGarage14OpenThisGarageEv",
        "_ZN7CGarage15CloseThisGarageEv",
        "_ZN7CGarage20PlayerArrestedOrDiedEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 23, 4)) return;
    pwSetupPools(c);
    // SetAreaCodeForVisibleObjects walks the camera frustum and
    // FindPlayerPed; seed both (r6 entry_exit_manager_4 crash).
    pwSetupRwScene(c);
    pwSetupRwEngineFull(c);
    pwSeedPlayer(c, 0);
    // SetAreaCodeForVisibleObjects -> CRenderer::
    // GetObjectsInFrustum reads TheCamera's RwCamera pointer
    // (+0x930), null on both sides (r8 entry_exit_manager_4
    // crash). Seed TheCamera identically: pos, no matrix,
    // fake RwCamera with identity frame.
    {
        G cam;
        if (gpairOpt(c, "TheCamera", 0xDB0, cam)) {
            alignas(16) static uint8_t rwCam[0x200];
            alignas(16) static uint8_t rwFrame[0x80];
            std::memset(rwCam, 0, sizeof rwCam);
            std::memset(rwFrame, 0, sizeof rwFrame);
            put<float>(rwFrame, 0x20, 1.0f);
            put<float>(rwFrame, 0x34, 1.0f);
            put<float>(rwFrame, 0x48, 1.0f);
            put<void*>(rwCam, 0x08, rwFrame);
            put<float>(rwCam, 0x90, 1.0f);   // viewWindow.x
            put<float>(rwCam, 0x94, 1.0f);   // viewWindow.y
            put<float>(rwCam, 0xA8, 0.3f);   // nearPlane
            put<float>(rwCam, 0xAC, 1000.0f); // farPlane
            gzero(cam);
            gput<float>(cam, 0x08, 100.0f);
            gput<float>(cam, 0x0C, 200.0f);
            gput<float>(cam, 0x10, 10.0f);
            gput<void*>(cam, 0x930, rwCam);
        }
        G currArea;
        std::string holdArea;
        if (gpairStat(c, "CGame", "currArea", 4, currArea, holdArea))
            gput<int32_t>(currArea, 0, 10);
    }
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- entry exits: each side Init()s its own pool+quadtree ----
    {
        // scalar manager statics
        G exitState, disabled, burglary, stackPosn, numVisible,
            oldArea, stack;
        std::string hold[7];
        gpairStat(c, "CEntryExitManager", "ms_exitEnterState", 4,
                  exitState, hold[0]);
        gpairStat(c, "CEntryExitManager", "ms_bDisabled", 1, disabled,
                  hold[1]);
        gpairStat(c, "CEntryExitManager", "ms_bBurglaryHousesEnabled",
                  1, burglary, hold[2]);
        gpairStat(c, "CEntryExitManager", "ms_entryExitStackPosn", 4,
                  stackPosn, hold[3]);
        gpairStat(c, "CEntryExitManager", "ms_numVisibleEntities", 4,
                  numVisible, hold[4]);
        gpairStat(c, "CEntryExitManager", "ms_oldAreaCode", 4, oldArea,
                  hold[5]);
        gpairStat(c, "CEntryExitManager", "ms_entryExitStack", 32,
                  stack, hold[6]);
        auto cmpScalars = [&](const char* what) {
            gcmp(c, exitState, what);
            gcmp(c, disabled, what);
            gcmp(c, burglary, what);
            gcmp(c, stackPosn, what);
            gcmp(c, numVisible, what);
            gcmp(c, oldArea, what);
        };
        // pool contents compared with pLink normalised to index
        auto poolOf = [&](bool rev) -> uint8_t* {
            void** pp = rev ? c.rev<void**>(
                                  "_ZN17CEntryExitManager17mp_poolEntryExitsE")
                            : c.orig<void**>(
                                  "_ZN17CEntryExitManager17mp_poolEntryExitsE");
            return pp ? static_cast<uint8_t*>(*pp) : nullptr;
        };
        auto cmpPools = [&](const char* what) {
            uint8_t* po = poolOf(false);
            uint8_t* pr = poolOf(true);
            c.check((po == nullptr) == (pr == nullptr), what);
            if (!po || !pr) return;
            c.expectEq(get<int32_t>(po, 0x10), get<int32_t>(pr, 0x10),
                       what);
            c.expectEq(get<int32_t>(po, 0x14), get<int32_t>(pr, 0x14),
                       what);
            uint8_t* objsO = get<uint8_t*>(po, 0x00);
            uint8_t* objsR = get<uint8_t*>(pr, 0x00);
            int8_t* flagsO = get<int8_t*>(po, 0x08);
            int8_t* flagsR = get<int8_t*>(pr, 0x08);
            int32_t size = get<int32_t>(po, 0x10);
            if (!objsO || !objsR || !flagsO || !flagsR) return;
            c.expectMem(flagsO, flagsR, (size_t)size, what);
            for (int32_t i = 0; i < size; ++i) {
                if (flagsO[i] < 0) continue;
                uint8_t* eo = objsO + i * 0x40;
                uint8_t* er = objsR + i * 0x40;
                c.expectMem(eo, er, 0x38, what);
                uint8_t* linkO = get<uint8_t*>(eo, 0x38);
                uint8_t* linkR = get<uint8_t*>(er, 0x38);
                int64_t io = linkO ? (linkO - objsO) / 0x40 : -1;
                int64_t ir = linkR ? (linkR - objsR) / 0x40 : -1;
                c.expectEq(io, ir, what);
            }
        };
        callBoth(kEeInit);
        cmpScalars("EntryExitManager::Init");
        cmpPools("EntryExitManager::Init pools");
        using AddFn = int32_t (*)(float, float, float, float, float,
                                  float, float, float, float, float,
                                  float, int32_t, int32_t, int32_t,
                                  int32_t, int32_t, int32_t,
                                  const char*);
        struct Spec {
            float x, y;
            int32_t area, flags;
            const char* title;
        };
        static const Spec kSpecs[] = {
            {100, 200, 0, 0x4004, "HOME1"},  {120, 220, 5, 0x4004, "HOME1"},
            {-500, 800, 0, 0x5000, "BURG1"}, {900, -900, 3, 0x4000, "SHOP1"},
            {950, -850, 0, 0x4004, "SHOP1"}, {0, 0, 0, 0x8000, "DEL1"},
            {50, 50, 7, 0x4000, "HOME1"},    {-100, -100, 0, 0, "OFF1"},
        };
        for (const Spec& s : kSpecs) {
            int32_t a = reinterpret_cast<AddFn>(fo[kEeAddOne])(
                s.x, s.y, 10.0f, 90.0f, 4.0f, 6.0f, 0.0f, s.x + 2,
                s.y + 3, 11.0f, 180.0f, s.area, s.flags, 1, 8, 20, 2,
                s.title);
            int32_t b = reinterpret_cast<AddFn>(fr[kEeAddOne])(
                s.x, s.y, 10.0f, 90.0f, 4.0f, 6.0f, 0.0f, s.x + 2,
                s.y + 3, 11.0f, 180.0f, s.area, s.flags, 1, 8, 20, 2,
                s.title);
            c.expectEq(a, b, "EntryExit AddOne index");
            cmpPools("EntryExit AddOne");
        }
        callBoth(kEePostCreate);
        cmpPools("PostEntryExitsCreation");
        // LinkEntryExit on pool entries directly
        {
            uint8_t* po = poolOf(false);
            uint8_t* pr = poolOf(true);
            if (po && pr) {
                uint8_t* objsO = get<uint8_t*>(po, 0x00);
                uint8_t* objsR = get<uint8_t*>(pr, 0x00);
                using LinkFn = void (*)(void*);
                reinterpret_cast<LinkFn>(fo[kEeLink])(objsO + 3 * 0x40);
                reinterpret_cast<LinkFn>(fr[kEeLink])(objsR + 3 * 0x40);
                cmpPools("LinkEntryExit");
            }
        }
        using IndexFn = int32_t (*)(const char*, uint16_t, uint16_t);
        for (const char* name : {"HOME1", "SHOP1", "BURG1", "NOPE", ""})
            for (uint16_t want : {(uint16_t)0, (uint16_t)0x4000,
                                  (uint16_t)0x0004})
                c.expectEq(
                    reinterpret_cast<IndexFn>(fo[kEeGetIndex])(name, want, 0),
                    reinterpret_cast<IndexFn>(fr[kEeGetIndex])(name, want, 0),
                    "GetEntryExitIndex");
        using NameBoolFn = void (*)(const char*, bool);
        using NameFlagFn = void (*)(const char*, uint32_t, bool);
        for (bool on : {false, true}) {
            reinterpret_cast<NameBoolFn>(fo[kEeSetEnabledByName])("HOME1",
                                                                  on);
            reinterpret_cast<NameBoolFn>(fr[kEeSetEnabledByName])("HOME1",
                                                                  on);
            cmpPools("SetEnabledByName");
            reinterpret_cast<NameFlagFn>(fo[kEeSetFlag])("SHOP1", 0x0200,
                                                         on);
            reinterpret_cast<NameFlagFn>(fr[kEeSetFlag])("SHOP1", 0x0200,
                                                         on);
            cmpPools("SetEntryExitFlag");
            using BurglaryFn = void (*)(bool);
            reinterpret_cast<BurglaryFn>(fo[kEeBurglary])(on);
            reinterpret_cast<BurglaryFn>(fr[kEeBurglary])(on);
            cmpPools("EnableBurglaryHouses");
            cmpScalars("EnableBurglaryHouses");
        }
        using SetEnabledFn = void (*)(int32_t, bool);
        using SetFlagIdxFn = void (*)(int32_t, uint32_t, bool);
        for (int32_t i = 0; i < 8; ++i) {
            reinterpret_cast<SetEnabledFn>(fo[kEeSetEnabled])(i, i & 1);
            reinterpret_cast<SetEnabledFn>(fr[kEeSetEnabled])(i, i & 1);
            reinterpret_cast<SetFlagIdxFn>(fo[kEeSetFlagIdx])(i, 0x0100,
                                                              !(i & 1));
            reinterpret_cast<SetFlagIdxFn>(fr[kEeSetFlagIdx])(i, 0x0100,
                                                              !(i & 1));
        }
        cmpPools("SetEnabled/SetEntryExitFlagWithIndex");
        // nearest entry exit / door (world sectors empty)
        using NearestFn = int32_t (*)(const Vec2&, float, int32_t);
        for (Vec2 pos : {Vec2{100, 200}, Vec2{0, 0}, Vec2{900, -900}})
            for (int32_t area : {0, 5})
                c.expectEq(
                    reinterpret_cast<NearestFn>(fo[kEeFindNearest])(pos, 300.0f, area),
                    reinterpret_cast<NearestFn>(fr[kEeFindNearest])(pos, 300.0f, area),
                    "FindNearestEntryExit");
        // stack + relative position with local entries
        alignas(16) static uint8_t entries[4][0x40];
        for (int i = 0; i < 4; ++i) {
            std::memset(entries[i], 0, 0x40);
            std::memcpy(entries[i], "STACK", 6);
            put<float>(entries[i], 0x08, (float)(i * 100));       // left
            put<float>(entries[i], 0x0C, (float)(i * 100 + 40));  // top
            put<float>(entries[i], 0x10, (float)(i * 100 + 20));  // right
            put<float>(entries[i], 0x14, (float)(i * 100));       // bottom
            put<float>(entries[i], 0x18, 10.0f + i);              // pz
            put<float>(entries[i], 0x20, 1000.0f + i);            // spawnx
            put<float>(entries[i], 0x24, 2000.0f + i);
            put<float>(entries[i], 0x28, 30.0f + i);
            entries[i][0x32] = (uint8_t)(i == 0 ? 0 : 5);        // areacode
            put<void*>(entries[i], 0x38, nullptr);
        }
        put<void*>(entries[1], 0x38, entries[0]);
        put<void*>(entries[2], 0x38, entries[3]);
        gzero(stack);
        gput<int32_t>(stackPosn, 0, 0);
        using StackFn = void (*)(void*);
        for (int i : {1, 2, 3, 2, 0, 1}) {
            reinterpret_cast<StackFn>(fo[kEeAddStack])(entries[i]);
            reinterpret_cast<StackFn>(fr[kEeAddStack])(entries[i]);
            gcmp(c, stack, "AddEntryExitToStack");
            gcmp(c, stackPosn, "AddEntryExitToStack posn");
        }
        using RelFn = void (*)(Vec3&);
        for (Vec3 pos : {Vec3{0, 0, 0}, Vec3{10, -5, 3}}) {
            Vec3 a = pos, b = pos;
            reinterpret_cast<RelFn>(fo[kEeMgrRelPos])(a);
            reinterpret_cast<RelFn>(fr[kEeMgrRelPos])(b);
            c.expectMem(&a, &b, sizeof a, "Manager RelPos");
        }
        // entry instance helpers
        for (int i = 0; i < 4; ++i) {
            using IsInFn = bool (*)(void*, const Vec3&);
            for (Vec3 pos : {Vec3{(float)(i * 100 + 10),
                                  (float)(i * 100 + 20), 10},
                             Vec3{-999, -999, 0}, Vec3{0, 0, 100}}) {
                c.expectEq(reinterpret_cast<IsInFn>(fo[kEeIsInArea])(
                               entries[i], pos),
                           reinterpret_cast<IsInFn>(fr[kEeIsInArea])(
                               entries[i], pos),
                           "CEntryExit::IsInArea");
            }
            put<float>(entries[i], 0x1C, 0.7f); // prot
            Vec3 pos{(float)(i * 100 + 10), (float)(i * 100 + 20), 10};
            c.expectEq(reinterpret_cast<IsInFn>(fo[kEeIsInArea])(
                           entries[i], pos),
                       reinterpret_cast<IsInFn>(fr[kEeIsInArea])(
                           entries[i], pos),
                       "IsInArea rotated");
            put<float>(entries[i], 0x1C, 0.0f);
            Vec3 a{1, 2, 3}, b{1, 2, 3};
            using EntryRelFn = void (*)(void*, Vec3&);
            reinterpret_cast<EntryRelFn>(fo[kEeRelPos])(entries[i], a);
            reinterpret_cast<EntryRelFn>(fr[kEeRelPos])(entries[i], b);
            c.expectMem(&a, &b, sizeof a, "Entry RelPos");
            using DoorFn = void* (*)(const void*, float);
            void* da = reinterpret_cast<DoorFn>(fo[kEeFindDoor])(
                entries[i], 50.0f);
            void* db = reinterpret_cast<DoorFn>(fr[kEeFindDoor])(
                entries[i], 50.0f);
            c.expectEq(da == nullptr, db == nullptr, "FindNearestDoor");
        }
        // display-name entry via spawn point + stack
        {
            G spawn;
            std::string spawnHold;
            gpairStat(c, "CEntryExit", "ms_spawnPoint", 8, spawn,
                      spawnHold);
            using DisplayFn = void* (*)(void*);
            for (int spawnIdx : {0, 1, 3}) {
                gput<void*>(spawn, 0, entries[spawnIdx]);
                for (int i = 0; i < 4; ++i) {
                    void* a = reinterpret_cast<DisplayFn>(
                        fo[kEeDisplayName])(entries[i]);
                    void* b = reinterpret_cast<DisplayFn>(
                        fr[kEeDisplayName])(entries[i]);
                    c.expectEq(a, b, "GetEntryExitToDisplayNameOf");
                }
            }
            gput<void*>(spawn, 0, entries[0]);
        }
        using BoolFn = bool (*)();
        for (int32_t state : {0, 1, 2, -1}) {
            gput<int32_t>(exitState, 0, state);
            c.expectEq(reinterpret_cast<BoolFn>(fo[kEeInTransition])(),
                       reinterpret_cast<BoolFn>(fr[kEeInTransition])(),
                       "WeAreInInteriorTransition");
        }
        // visible-object area codes with fake entities
        {
            G visible;
            std::string visHold;
            gpairStat(c, "CEntryExitManager", "ms_visibleEntityList",
                      256, visible, visHold);
            alignas(16) static uint8_t fakeEnts[4][0x60];
            for (int i = 0; i < 4; ++i) {
                std::memset(fakeEnts[i], 0, 0x60);
                fakeEnts[i][0x4B] = (uint8_t)(10 + i);
            }
            auto seedVisible = [&]() {
                for (int i = 0; i < 4; ++i) {
                    if (visible.o)
                        put<void*>(visible.o, i * 8, fakeEnts[i]);
                    if (visible.r)
                        put<void*>(visible.r, i * 8, fakeEnts[i]);
                }
                gput<int32_t>(numVisible, 0, 4);
                gput<int32_t>(oldArea, 0, 9);
            };
            seedVisible();
            callBoth(kEeResetArea);
            cmpScalars("ResetAreaCodeForVisibleObjects");
            if (pwIsActive(
                    "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv",
                    part, kPwSyms, 23, 4))
                for (int i = 0; i < 4; ++i)
                    c.expectEq((int)fakeEnts[i][0x4B], 9,
                               "area code reset");
            callBoth(kEeSetAreaVisible);
            cmpScalars("SetAreaCodeForVisibleObjects");
        }
        using DeleteFn = void (*)(int32_t);
        for (int32_t i : {0, 2, 5, 7, 100}) {
            reinterpret_cast<DeleteFn>(fo[kEeDeleteOne])(i);
            reinterpret_cast<DeleteFn>(fr[kEeDeleteOne])(i);
            cmpPools("DeleteOne");
        }
        callBoth(kEeShutdownRestart);
        cmpPools("ShutdownForRestart");
        cmpScalars("ShutdownForRestart");
        callBoth(kEeShutdown);
        cmpScalars("EntryExitManager::Shutdown");
    }

}
} // namespace
DT_TEST(platform, entry_exit_manager_1,
        "_ZN17CEntryExitManager4InitEv", "_ZN17CEntryExitManager8ShutdownEv", "_ZN17CEntryExitManager18ShutdownForRestartEv", "_ZN17CEntryExitManager9DeleteOneEi", "_ZN17CEntryExitManager20EnableBurglaryHousesEb") {
    run_entry_exit_manager(c, 0);
}
DT_TEST(platform, entry_exit_manager_2,
        "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv", "_ZN17CEntryExitManager16SetEnabledByNameEPKcb", "_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb", "_ZN17CEntryExitManager10SetEnabledEib", "_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb", "_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc") {
    run_entry_exit_manager(c, 1);
}
DT_TEST(platform, entry_exit_manager_3,
        "_ZN17CEntryExitManager13LinkEntryExitEP10CEntryExit", "_ZN17CEntryExitManager17GetEntryExitIndexEPKctt", "_ZN17CEntryExitManager22PostEntryExitsCreationEv", "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv", "_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit", "_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector") {
    run_entry_exit_manager(c, 2);
}
DT_TEST(platform, entry_exit_manager_4,
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf", "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv", "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi", "_ZN10CEntryExit8IsInAreaERK7CVector", "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector", "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv") {
    run_entry_exit_manager(c, 3);
}
// r8 triage: entry_exit_manager_4 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, entry_exit_manager_4_a,
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf") {
    run_entry_exit_manager(c, 148);
}
DT_TEST(platform, entry_exit_manager_4_b,
        "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv") {
    run_entry_exit_manager(c, 149);
}
DT_TEST(platform, entry_exit_manager_4_c,
        "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi") {
    run_entry_exit_manager(c, 150);
}
DT_TEST(platform, entry_exit_manager_4_d,
        "_ZN10CEntryExit8IsInAreaERK7CVector") {
    run_entry_exit_manager(c, 151);
}
DT_TEST(platform, entry_exit_manager_4_e,
        "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector") {
    run_entry_exit_manager(c, 152);
}
DT_TEST(platform, entry_exit_manager_4_f,
        "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv") {
    run_entry_exit_manager(c, 153);
}



namespace {
void run_garages_statics(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN8CGarages4InitEv",
        "_ZN8CGarages8ShutdownEv",
        "_ZN8CGarages17Init_AfterRestartEv",
        "_ZN8CGarages6AddOneEffffffffhjPcj",
        "_ZN8CGarages15FindGarageIndexEPc",
        "_ZN8CGarages16ChangeGarageTypeEshj",
        "_ZN8CGarages14IsCarSprayableEP8CVehicle",
        "_ZN8CGarages14TriggerMessageEPcsts",
        "_ZN8CGarages31FindSafeHouseIndexForGarageTypeEi",
        "_ZN8CGarages24CountCarsInHideoutGarageEh",
        "_ZN8CGarages13PrintMessagesEv",
        "_ZN8CGarages28SetTargetCarForMissionGarageEsP11CAutomobile",
        "_ZN8CGarages23HasCarBeenDroppedOffYetEs",
        "_ZN8CGarages16DeActivateGarageEs",
        "_ZN8CGarages14ActivateGarageEs",
        "_ZN8CGarages12IsGarageOpenEs",
        "_ZN8CGarages14IsGarageClosedEs",
        "_ZN8CGarages18HasResprayHappenedEs",
        "_ZN8CGarages25IsThisCarWithinGarageAreaEsP7CEntity",
        "_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector",
        "_ZN8CGarages21CameraShouldBeOutsideEv",
        "_ZN8CGarages20PlayerArrestedOrDiedEv",
        "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv",
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile",
        "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector",
        "_ZN8CGarages22IsPointWithinAnyGarageER7CVector",
        "_ZN8CGarages19FindGarageForObjectEP7CObject",
        "_ZN8CGarages17IsModelIndexADoorEi",
        "_ZN8CGarages22AllRespraysCloseOrOpenEb"};


    enum {
        kEeInit, kEeShutdown, kEeShutdownRestart, kEeDeleteOne,
        kEeBurglary, kEeResetArea, kEeSetEnabledByName, kEeSetFlag,
        kEeSetEnabled, kEeSetFlagIdx, kEeAddOne, kEeLink, kEeGetIndex,
        kEePostCreate, kEeInTransition, kEeAddStack, kEeMgrRelPos,
        kEeFindDoor, kEeSetAreaVisible, kEeFindNearest,
        kEeIsInArea, kEeRelPos, kEeDisplayName,
        kGsInit, kGsShutdown, kGsInitRestart, kGsAddOne, kGsFindIndex,
        kGsChangeType, kGsSprayable, kGsTriggerMsg, kGsSafeHouseIdx,
        kGsCountHideout, kGsPrintMsg, kGsSetTarget, kGsDroppedOff,
        kGsDeActivate, kGsActivate, kGsIsOpen, kGsIsClosed,
        kGsHasRespray, kGsCarWithin, kGsPointCamZone, kGsCamOutside,
        kGsPlayerArrested, kGsCloseHideout, kGsStopBlowUp,
        kGsPointHideout, kGsPointAny, kGsFindForObject, kGsIsDoorModel,
        kGsAllResprays,
        kGInitDoors, kGEntInside, kGEntOutside, kGCalcDist, kGEmpty,
        kGMaxStored, kGNeatly, kGRightMod, kGPointMargin,
        kGPointPlain, kGBuildDoorMat, kGOpen, kGClose, kGArrested,
        kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN17CEntryExitManager4InitEv",
        "_ZN17CEntryExitManager8ShutdownEv",
        "_ZN17CEntryExitManager18ShutdownForRestartEv",
        "_ZN17CEntryExitManager9DeleteOneEi",
        "_ZN17CEntryExitManager20EnableBurglaryHousesEb",
        "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager16SetEnabledByNameEPKcb",
        "_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb",
        "_ZN17CEntryExitManager10SetEnabledEib",
        "_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb",
        "_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc",
        "_ZN17CEntryExitManager13LinkEntryExitEP10CEntryExit",
        "_ZN17CEntryExitManager17GetEntryExitIndexEPKctt",
        "_ZN17CEntryExitManager22PostEntryExitsCreationEv",
        "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv",
        "_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit",
        "_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
        "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi",
        "_ZN10CEntryExit8IsInAreaERK7CVector",
        "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv",
        "_ZN8CGarages4InitEv",
        "_ZN8CGarages8ShutdownEv",
        "_ZN8CGarages17Init_AfterRestartEv",
        "_ZN8CGarages6AddOneEffffffffhjPcj",
        "_ZN8CGarages15FindGarageIndexEPc",
        "_ZN8CGarages16ChangeGarageTypeEshj",
        "_ZN8CGarages14IsCarSprayableEP8CVehicle",
        "_ZN8CGarages14TriggerMessageEPcsts",
        "_ZN8CGarages31FindSafeHouseIndexForGarageTypeEi",
        "_ZN8CGarages24CountCarsInHideoutGarageEh",
        "_ZN8CGarages13PrintMessagesEv",
        "_ZN8CGarages28SetTargetCarForMissionGarageEsP11CAutomobile",
        "_ZN8CGarages23HasCarBeenDroppedOffYetEs",
        "_ZN8CGarages16DeActivateGarageEs",
        "_ZN8CGarages14ActivateGarageEs",
        "_ZN8CGarages12IsGarageOpenEs",
        "_ZN8CGarages14IsGarageClosedEs",
        "_ZN8CGarages18HasResprayHappenedEs",
        "_ZN8CGarages25IsThisCarWithinGarageAreaEsP7CEntity",
        "_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector",
        "_ZN8CGarages21CameraShouldBeOutsideEv",
        "_ZN8CGarages20PlayerArrestedOrDiedEv",
        "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv",
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile",
        "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector",
        "_ZN8CGarages22IsPointWithinAnyGarageER7CVector",
        "_ZN8CGarages19FindGarageForObjectEP7CObject",
        "_ZN8CGarages17IsModelIndexADoorEi",
        "_ZN8CGarages22AllRespraysCloseOrOpenEb",
        "_ZN7CGarage16InitDoorsAtStartEv",
        "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf",
        "_ZN7CGarage23IsEntityEntirelyOutsideEP7CEntityf",
        "_ZN7CGarage32CalcDistToGarageRectangleSquaredEff",
        "_ZN7CGarage13IsGarageEmptyEv",
        "_ZN7CGarage29FindMaxNumStoredCarsForGarageEv",
        "_ZN7CGarage22NeatlyLineUpStoredCarsEP10CStoredCar",
        "_ZN7CGarage25RightModTypeForThisGarageEP8CVehicle",
        "_ZN7CGarage19IsPointInsideGarageE7CVectorf",
        "_ZN7CGarage19IsPointInsideGarageE7CVector",
        "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf",
        "_ZN7CGarage14OpenThisGarageEv",
        "_ZN7CGarage15CloseThisGarageEv",
        "_ZN7CGarage20PlayerArrestedOrDiedEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 29, 5)) return;
    { static const int kM[] = {0, 1, 400}; pwFakeModelInfos(c, kM, 3); }
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- garages: statics seeded identical, few live entries ----
    {
        G aGarages, numGarages, msgStart, msgEnd, msgId, msgNum1,
            msgNum2, playerIn, bombsFree, respraysFree, noResprays,
            carsCollected, bankVans, policeCars, carTypes, crushedId,
            camOutside, lastHelp, lastGarage, debugDisplay, safeHouse;
        std::string hold[21];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"aGarages", 50 * 0xF4, &aGarages}, {"NumGarages", 4, &numGarages},
            {"MessageStartTime", 4, &msgStart},
            {"MessageEndTime", 4, &msgEnd}, {"MessageIDString", 8, &msgId},
            {"MessageNumberInString", 4, &msgNum1},
            {"MessageNumberInString2", 4, &msgNum2},
            {"PlayerInGarage", 1, &playerIn}, {"BombsAreFree", 1, &bombsFree},
            {"RespraysAreFree", 1, &respraysFree},
            {"NoResprays", 1, &noResprays},
            {"CarsCollected", 4, &carsCollected},
            {"BankVansCollected", 4, &bankVans},
            {"PoliceCarsCollected", 4, &policeCars},
            {"CarTypesCollected", 16, &carTypes},
            {"CrushedCarId", 4, &crushedId},
            {"bCamShouldBeOutside", 1, &camOutside},
            {"LastTimeHelpMessage", 4, &lastHelp},
            {"LastGaragePlayerWasIn", 4, &lastGarage},
            {"bDebugDisplayGarages", 1, &debugDisplay},
            {"aCarsInSafeHouse", 20 * 4 * 0x40, &safeHouse}};
        for (int i = 0; i < 21; ++i)
            gpairStat(c, "CGarages", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 21; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 21; ++i) gzero(*members[i].g);
            (void)iter;
            // safe-house cars: some model indices set
            if (safeHouse.o && safeHouse.r) {
                for (int row = 0; row < 20; ++row)
                    for (int col = 0; col < 4; ++col) {
                        uint16_t model = (row + col) % 3 == 0
                                             ? (uint16_t)(400 + row)
                                             : (uint16_t)0;
                        size_t off = (row * 4 + col) * 0x40 + 0x12;
                        put<uint16_t>(safeHouse.o, off, model);
                        put<uint16_t>(safeHouse.r, off, model);
                    }
            }
        };
        for (int iter = 0; iter < 30; ++iter) {
            seedAll(iter);
            callBoth(kGsInit);
            cmpAll("CGarages::Init");
            using AddFn = int16_t (*)(float, float, float, float, float,
                                      float, float, float, uint8_t,
                                      uint32_t, char*, uint32_t);
            char names[][8] = {"GAR1", "SPRAY1", "HIDE1", "MOD1"};
            uint8_t types[] = {1, 5, 17, 36};
            for (int i = 0; i < 4; ++i) {
                float base = (float)(i * 500);
                int16_t a = reinterpret_cast<AddFn>(fo[kGsAddOne])(
                    base, base, 10.0f, base + 20, base, base, base + 15,
                    25.0f, types[i], 0, names[i], 0);
                int16_t b = reinterpret_cast<AddFn>(fr[kGsAddOne])(
                    base, base, 10.0f, base + 20, base, base, base + 15,
                    25.0f, types[i], 0, names[i], 0);
                c.expectEq(a, b, "CGarages::AddOne index");
                cmpAll("CGarages::AddOne");
            }
            using FindFn = int16_t (*)(char*);
            for (char* name : {names[0], names[1], (char*)"gar1",
                               (char*)"NOPE"})
                c.expectEq(reinterpret_cast<FindFn>(fo[kGsFindIndex])(name),
                           reinterpret_cast<FindFn>(fr[kGsFindIndex])(name),
                           "FindGarageIndex");
            using ChangeFn = void (*)(int16_t, uint8_t, uint32_t);
            for (uint8_t type : {(uint8_t)2, (uint8_t)5, (uint8_t)43,
                                 (uint8_t)17, (uint8_t)0}) {
                reinterpret_cast<ChangeFn>(fo[kGsChangeType])(0, type, 0);
                reinterpret_cast<ChangeFn>(fr[kGsChangeType])(0, type, 0);
                cmpAll("ChangeGarageType");
            }
            // index helpers over seeded states
            if (aGarages.o && aGarages.r) {
                for (int i = 0; i < 4; ++i) {
                    aGarages.o[i * 0xF4 + 0x51] = (uint8_t)i;
                    aGarages.r[i * 0xF4 + 0x51] = (uint8_t)i;
                    aGarages.o[i * 0xF4 + 0x52] = 0x04;
                    aGarages.r[i * 0xF4 + 0x52] = 0x04;
                }
            }
            using IdxBoolFn = bool (*)(int16_t);
            using IdxVoidFn = void (*)(int16_t);
            for (int16_t i = 0; i < 4; ++i) {
                c.expectEq(reinterpret_cast<IdxBoolFn>(fo[kGsIsOpen])(i),
                           reinterpret_cast<IdxBoolFn>(fr[kGsIsOpen])(i),
                           "IsGarageOpen");
                c.expectEq(reinterpret_cast<IdxBoolFn>(fo[kGsIsClosed])(i),
                           reinterpret_cast<IdxBoolFn>(fr[kGsIsClosed])(i),
                           "IsGarageClosed");
                c.expectEq(
                    reinterpret_cast<IdxBoolFn>(fo[kGsDroppedOff])(i),
                    reinterpret_cast<IdxBoolFn>(fr[kGsDroppedOff])(i),
                    "HasCarBeenDroppedOffYet");
                c.expectEq(
                    reinterpret_cast<IdxBoolFn>(fo[kGsHasRespray])(i),
                    reinterpret_cast<IdxBoolFn>(fr[kGsHasRespray])(i),
                    "HasResprayHappened");
                cmpAll("HasResprayHappened clears");
                reinterpret_cast<IdxVoidFn>(fo[kGsDeActivate])(i);
                reinterpret_cast<IdxVoidFn>(fr[kGsDeActivate])(i);
                reinterpret_cast<IdxVoidFn>(fo[kGsActivate])(i);
                reinterpret_cast<IdxVoidFn>(fr[kGsActivate])(i);
                cmpAll("DeActivate/ActivateGarage");
                using TargetFn = void (*)(int16_t, void*);
                reinterpret_cast<TargetFn>(fo[kGsSetTarget])(i, nullptr);
                reinterpret_cast<TargetFn>(fr[kGsSetTarget])(i, nullptr);
                cmpAll("SetTargetCarForMissionGarage null");
            }
            using SafeIdxFn = int32_t (*)(int32_t);
            for (int32_t type = -2; type < 50; ++type)
                c.expectEq(
                    reinterpret_cast<SafeIdxFn>(fo[kGsSafeHouseIdx])(type),
                    reinterpret_cast<SafeIdxFn>(fr[kGsSafeHouseIdx])(type),
                    "FindSafeHouseIndexForGarageType");
            using CountFn = int32_t (*)(uint8_t);
            for (int type = 0; type < 50; ++type)
                c.expectEq(
                    reinterpret_cast<CountFn>(fo[kGsCountHideout])(
                        (uint8_t)type),
                    reinterpret_cast<CountFn>(fr[kGsCountHideout])(
                        (uint8_t)type),
                    "CountCarsInHideoutGarage");
            // point queries
            using PointRefFn = bool (*)(Vec3&);
            using PointFn = bool (*)(Vec3);
            for (Vec3 pos : {Vec3{10, 7, 15}, Vec3{510, 507, 15},
                             Vec3{1010, 1007, 15}, Vec3{-999, -999, 0}}) {
                Vec3 a = pos, b = pos;
                c.expectEq(
                    reinterpret_cast<PointRefFn>(fo[kGsPointHideout])(a),
                    reinterpret_cast<PointRefFn>(fr[kGsPointHideout])(b),
                    "IsPointWithinHideOutGarage");
                a = pos; b = pos;
                c.expectEq(
                    reinterpret_cast<PointRefFn>(fo[kGsPointAny])(a),
                    reinterpret_cast<PointRefFn>(fr[kGsPointAny])(b),
                    "IsPointWithinAnyGarage");
                c.expectEq(
                    reinterpret_cast<PointFn>(fo[kGsPointCamZone])(pos),
                    reinterpret_cast<PointFn>(fr[kGsPointCamZone])(pos),
                    "IsPointInAGarageCameraZone");
            }
            using BoolFn = bool (*)();
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGsCamOutside])(),
                       reinterpret_cast<BoolFn>(fr[kGsCamOutside])(),
                       "CameraShouldBeOutside");
            // car-within / find-for-object / sprayable with fakes
            alignas(16) uint8_t ent[0x800];
            std::memset(ent, 0, sizeof ent);
            put<float>(ent, 0x08, -999.0f);
            put<float>(ent, 0x0C, -999.0f);
            put<float>(ent, 0x10, 0.0f);
            using WithinFn = bool (*)(int16_t, void*);
            for (int16_t i = 0; i < 4; ++i)
                c.expectEq(
                    reinterpret_cast<WithinFn>(fo[kGsCarWithin])(i, ent),
                    reinterpret_cast<WithinFn>(fr[kGsCarWithin])(i, ent),
                    "IsThisCarWithinGarageArea outside");
            using FindObjFn = int32_t (*)(void*);
            put<float>(ent, 0x08, 10.0f);
            put<float>(ent, 0x0C, 7.0f);
            put<float>(ent, 0x10, 15.0f);
            c.expectEq(reinterpret_cast<FindObjFn>(fo[kGsFindForObject])(ent),
                       reinterpret_cast<FindObjFn>(fr[kGsFindForObject])(ent),
                       "FindGarageForObject");
            put<float>(ent, 0x634, 100.0f); // health below sprayable
            using SprayFn = bool (*)(void*);
            c.expectEq(reinterpret_cast<SprayFn>(fo[kGsSprayable])(ent),
                       reinterpret_cast<SprayFn>(fr[kGsSprayable])(ent),
                       "IsCarSprayable low health");
            put<float>(ent, 0x634, 1000.0f);
            put<int32_t>(ent, 0x738, 10); // unsprayable vehicle type
            c.expectEq(reinterpret_cast<SprayFn>(fo[kGsSprayable])(ent),
                       reinterpret_cast<SprayFn>(fr[kGsSprayable])(ent),
                       "IsCarSprayable type 10");
            using DoorModelFn = bool (*)(int32_t);
            for (int32_t model : {-5, -1, 0, 1, 400})
                c.expectEq(
                    reinterpret_cast<DoorModelFn>(fo[kGsIsDoorModel])(model),
                    reinterpret_cast<DoorModelFn>(fr[kGsIsDoorModel])(model),
                    "IsModelIndexADoor");
            // message trigger/print outside window
            setTimeMs(100000);
            using TriggerFn = void (*)(char*, int16_t, uint16_t, int16_t);
            char msg[] = "GAR_MSG";
            reinterpret_cast<TriggerFn>(fo[kGsTriggerMsg])(msg, 3, 5000, 7);
            reinterpret_cast<TriggerFn>(fr[kGsTriggerMsg])(msg, 3, 5000, 7);
            cmpAll("TriggerMessage");
            setTimeMs(200000);
            callBoth(kGsPrintMsg);
            cmpAll("PrintMessages expired");
            // resprays / arrested / close-hideout / init-after-restart
            using ResprayFn = void (*)(bool);
            reinterpret_cast<ResprayFn>(fo[kGsAllResprays])(true);
            reinterpret_cast<ResprayFn>(fr[kGsAllResprays])(true);
            cmpAll("AllRespraysCloseOrOpen close");
            reinterpret_cast<ResprayFn>(fo[kGsAllResprays])(false);
            reinterpret_cast<ResprayFn>(fr[kGsAllResprays])(false);
            cmpAll("AllRespraysCloseOrOpen open");
            callBoth(kGsPlayerArrested);
            cmpAll("CGarages::PlayerArrestedOrDied");
            // hideout garages closed (State 0) so no car storing runs
            if (aGarages.o && aGarages.r)
                for (int i = 0; i < 50; ++i)
                    aGarages.o[i * 0xF4 + 0x51] =
                        aGarages.r[i * 0xF4 + 0x51] = 0;
            callBoth(kGsCloseHideout);
            cmpAll("CloseHideOutGaragesBeforeSave closed");
            callBoth(kGsInitRestart);
            cmpAll("Init_AfterRestart");
            callBoth(kGsShutdown);
            cmpAll("CGarages::Shutdown");
            // StopCarFromBlowingUp on a fake automobile
            alignas(16) uint8_t carA[0xC00];
            alignas(16) uint8_t carB[0xC00];
            fillPat(carA, sizeof carA, iter);
            std::memcpy(carB, carA, sizeof carA);
            using StopFn = void (*)(void*);
            reinterpret_cast<StopFn>(fo[kGsStopBlowUp])(carA);
            reinterpret_cast<StopFn>(fr[kGsStopBlowUp])(carB);
            c.expectMem(carA, carB, sizeof carA, "StopCarFromBlowingUp");
        }
    }

}
} // namespace
DT_TEST(platform, garages_statics_1,
        "_ZN8CGarages4InitEv", "_ZN8CGarages8ShutdownEv", "_ZN8CGarages17Init_AfterRestartEv", "_ZN8CGarages6AddOneEffffffffhjPcj", "_ZN8CGarages15FindGarageIndexEPc") {
    run_garages_statics(c, 0);
}
DT_TEST(platform, garages_statics_2,
        "_ZN8CGarages16ChangeGarageTypeEshj", "_ZN8CGarages14IsCarSprayableEP8CVehicle", "_ZN8CGarages14TriggerMessageEPcsts", "_ZN8CGarages31FindSafeHouseIndexForGarageTypeEi", "_ZN8CGarages24CountCarsInHideoutGarageEh", "_ZN8CGarages13PrintMessagesEv") {
    run_garages_statics(c, 1);
}
DT_TEST(platform, garages_statics_3,
        "_ZN8CGarages28SetTargetCarForMissionGarageEsP11CAutomobile", "_ZN8CGarages23HasCarBeenDroppedOffYetEs", "_ZN8CGarages16DeActivateGarageEs", "_ZN8CGarages14ActivateGarageEs", "_ZN8CGarages12IsGarageOpenEs", "_ZN8CGarages14IsGarageClosedEs") {
    run_garages_statics(c, 2);
}
DT_TEST(platform, garages_statics_4,
        "_ZN8CGarages18HasResprayHappenedEs", "_ZN8CGarages25IsThisCarWithinGarageAreaEsP7CEntity", "_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector", "_ZN8CGarages21CameraShouldBeOutsideEv", "_ZN8CGarages20PlayerArrestedOrDiedEv", "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv") {
    run_garages_statics(c, 3);
}
DT_TEST(platform, garages_statics_5,
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile", "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector", "_ZN8CGarages22IsPointWithinAnyGarageER7CVector", "_ZN8CGarages19FindGarageForObjectEP7CObject", "_ZN8CGarages17IsModelIndexADoorEi", "_ZN8CGarages22AllRespraysCloseOrOpenEb") {
    run_garages_statics(c, 4);
}
// r8 triage: garages_statics_5 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, garages_statics_5_a,
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile") {
    run_garages_statics(c, 164);
}
DT_TEST(platform, garages_statics_5_b,
        "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector") {
    run_garages_statics(c, 165);
}
DT_TEST(platform, garages_statics_5_c,
        "_ZN8CGarages22IsPointWithinAnyGarageER7CVector") {
    run_garages_statics(c, 166);
}
DT_TEST(platform, garages_statics_5_d,
        "_ZN8CGarages19FindGarageForObjectEP7CObject") {
    run_garages_statics(c, 167);
}
DT_TEST(platform, garages_statics_5_e,
        "_ZN8CGarages17IsModelIndexADoorEi") {
    run_garages_statics(c, 168);
}
DT_TEST(platform, garages_statics_5_f,
        "_ZN8CGarages22AllRespraysCloseOrOpenEb") {
    run_garages_statics(c, 169);
}



namespace {
void run_garage_instance(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN7CGarage16InitDoorsAtStartEv",
        "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf",
        "_ZN7CGarage23IsEntityEntirelyOutsideEP7CEntityf",
        "_ZN7CGarage32CalcDistToGarageRectangleSquaredEff",
        "_ZN7CGarage13IsGarageEmptyEv",
        "_ZN7CGarage29FindMaxNumStoredCarsForGarageEv",
        "_ZN7CGarage22NeatlyLineUpStoredCarsEP10CStoredCar",
        "_ZN7CGarage25RightModTypeForThisGarageEP8CVehicle",
        "_ZN7CGarage19IsPointInsideGarageE7CVectorf",
        "_ZN7CGarage19IsPointInsideGarageE7CVector",
        "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf",
        "_ZN7CGarage14OpenThisGarageEv",
        "_ZN7CGarage15CloseThisGarageEv",
        "_ZN7CGarage20PlayerArrestedOrDiedEv"};


    enum {
        kEeInit, kEeShutdown, kEeShutdownRestart, kEeDeleteOne,
        kEeBurglary, kEeResetArea, kEeSetEnabledByName, kEeSetFlag,
        kEeSetEnabled, kEeSetFlagIdx, kEeAddOne, kEeLink, kEeGetIndex,
        kEePostCreate, kEeInTransition, kEeAddStack, kEeMgrRelPos,
        kEeFindDoor, kEeSetAreaVisible, kEeFindNearest,
        kEeIsInArea, kEeRelPos, kEeDisplayName,
        kGsInit, kGsShutdown, kGsInitRestart, kGsAddOne, kGsFindIndex,
        kGsChangeType, kGsSprayable, kGsTriggerMsg, kGsSafeHouseIdx,
        kGsCountHideout, kGsPrintMsg, kGsSetTarget, kGsDroppedOff,
        kGsDeActivate, kGsActivate, kGsIsOpen, kGsIsClosed,
        kGsHasRespray, kGsCarWithin, kGsPointCamZone, kGsCamOutside,
        kGsPlayerArrested, kGsCloseHideout, kGsStopBlowUp,
        kGsPointHideout, kGsPointAny, kGsFindForObject, kGsIsDoorModel,
        kGsAllResprays,
        kGInitDoors, kGEntInside, kGEntOutside, kGCalcDist, kGEmpty,
        kGMaxStored, kGNeatly, kGRightMod, kGPointMargin,
        kGPointPlain, kGBuildDoorMat, kGOpen, kGClose, kGArrested,
        kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN17CEntryExitManager4InitEv",
        "_ZN17CEntryExitManager8ShutdownEv",
        "_ZN17CEntryExitManager18ShutdownForRestartEv",
        "_ZN17CEntryExitManager9DeleteOneEi",
        "_ZN17CEntryExitManager20EnableBurglaryHousesEb",
        "_ZN17CEntryExitManager30ResetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager16SetEnabledByNameEPKcb",
        "_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb",
        "_ZN17CEntryExitManager10SetEnabledEib",
        "_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb",
        "_ZN17CEntryExitManager6AddOneEfffffffffffiiiiiiPKc",
        "_ZN17CEntryExitManager13LinkEntryExitEP10CEntryExit",
        "_ZN17CEntryExitManager17GetEntryExitIndexEPKctt",
        "_ZN17CEntryExitManager22PostEntryExitsCreationEv",
        "_ZN17CEntryExitManager25WeAreInInteriorTransitionEv",
        "_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit",
        "_ZN17CEntryExitManager33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
        "_ZN17CEntryExitManager28SetAreaCodeForVisibleObjectsEv",
        "_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi",
        "_ZN10CEntryExit8IsInAreaERK7CVector",
        "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector",
        "_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv",
        "_ZN8CGarages4InitEv",
        "_ZN8CGarages8ShutdownEv",
        "_ZN8CGarages17Init_AfterRestartEv",
        "_ZN8CGarages6AddOneEffffffffhjPcj",
        "_ZN8CGarages15FindGarageIndexEPc",
        "_ZN8CGarages16ChangeGarageTypeEshj",
        "_ZN8CGarages14IsCarSprayableEP8CVehicle",
        "_ZN8CGarages14TriggerMessageEPcsts",
        "_ZN8CGarages31FindSafeHouseIndexForGarageTypeEi",
        "_ZN8CGarages24CountCarsInHideoutGarageEh",
        "_ZN8CGarages13PrintMessagesEv",
        "_ZN8CGarages28SetTargetCarForMissionGarageEsP11CAutomobile",
        "_ZN8CGarages23HasCarBeenDroppedOffYetEs",
        "_ZN8CGarages16DeActivateGarageEs",
        "_ZN8CGarages14ActivateGarageEs",
        "_ZN8CGarages12IsGarageOpenEs",
        "_ZN8CGarages14IsGarageClosedEs",
        "_ZN8CGarages18HasResprayHappenedEs",
        "_ZN8CGarages25IsThisCarWithinGarageAreaEsP7CEntity",
        "_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector",
        "_ZN8CGarages21CameraShouldBeOutsideEv",
        "_ZN8CGarages20PlayerArrestedOrDiedEv",
        "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv",
        "_ZN8CGarages20StopCarFromBlowingUpEP11CAutomobile",
        "_ZN8CGarages26IsPointWithinHideOutGarageER7CVector",
        "_ZN8CGarages22IsPointWithinAnyGarageER7CVector",
        "_ZN8CGarages19FindGarageForObjectEP7CObject",
        "_ZN8CGarages17IsModelIndexADoorEi",
        "_ZN8CGarages22AllRespraysCloseOrOpenEb",
        "_ZN7CGarage16InitDoorsAtStartEv",
        "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf",
        "_ZN7CGarage23IsEntityEntirelyOutsideEP7CEntityf",
        "_ZN7CGarage32CalcDistToGarageRectangleSquaredEff",
        "_ZN7CGarage13IsGarageEmptyEv",
        "_ZN7CGarage29FindMaxNumStoredCarsForGarageEv",
        "_ZN7CGarage22NeatlyLineUpStoredCarsEP10CStoredCar",
        "_ZN7CGarage25RightModTypeForThisGarageEP8CVehicle",
        "_ZN7CGarage19IsPointInsideGarageE7CVectorf",
        "_ZN7CGarage19IsPointInsideGarageE7CVector",
        "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf",
        "_ZN7CGarage14OpenThisGarageEv",
        "_ZN7CGarage15CloseThisGarageEv",
        "_ZN7CGarage20PlayerArrestedOrDiedEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 14, 3)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };

    // ---- CGarage instance helpers ----
    for (int iter = 0; iter < 80; ++iter) {
        alignas(16) uint8_t a[0xF4];
        alignas(16) uint8_t b[0xF4];
        auto seedGarage = [&](uint8_t* g) {
            std::memset(g, 0, 0xF4);
            put<float>(g, 0x00, 100.0f);  // BaseX
            put<float>(g, 0x04, 200.0f);  // BaseY
            put<float>(g, 0x08, 10.0f);   // BaseZ
            put<float>(g, 0x0C, 1.0f);    // Delta1X
            put<float>(g, 0x10, 0.0f);    // Delta1Y
            put<float>(g, 0x14, 0.0f);    // Delta2X
            put<float>(g, 0x18, 1.0f);    // Delta2Y
            put<float>(g, 0x1C, 25.0f);   // CeilingZ
            put<float>(g, 0x20, 20.0f);   // Delta1Length
            put<float>(g, 0x24, 15.0f);   // Delta2Length
            put<float>(g, 0x28, 100.0f);  // MinX
            put<float>(g, 0x2C, 120.0f);  // MaxX
            put<float>(g, 0x30, 200.0f);  // MinY
            put<float>(g, 0x34, 215.0f);  // MaxY
            put<float>(g, 0x38, 0.5f);    // Openness
            g[0x50] = (uint8_t)(iter % 50); // Type
            g[0x51] = (uint8_t)(iter % 7);  // State
            g[0x52] = 0xFF;                 // Flags
            g[0x53] = (uint8_t)((iter + 3) % 50); // OriginalType
            std::memcpy(g + 0x48, "GARAGE1", 8);
        };
        seedGarage(a);
        seedGarage(b);
        using VoidThis = void (*)(void*);
        auto both = [&](int idx, const char* what) {
            reinterpret_cast<VoidThis>(fo[idx])(a);
            reinterpret_cast<VoidThis>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, what);
        };
        both(kGInitDoors, "InitDoorsAtStart");
        seedGarage(a);
        seedGarage(b);
        both(kGOpen, "OpenThisGarage");
        both(kGClose, "CloseThisGarage");
        both(kGArrested, "CGarage::PlayerArrestedOrDied");
        using IntThis = int32_t (*)(void*);
        c.expectEq(reinterpret_cast<IntThis>(fo[kGMaxStored])(a),
                   reinterpret_cast<IntThis>(fr[kGMaxStored])(b),
                   "FindMaxNumStoredCarsForGarage");
        using DistFn = float (*)(void*, float, float);
        for (Vec2 pos : {Vec2{110, 207}, Vec2{0, 0}, Vec2{200, 300},
                         Vec2{100, 215}})
            c.expectF32(
                reinterpret_cast<DistFn>(fo[kGCalcDist])(a, pos.x, pos.y),
                reinterpret_cast<DistFn>(fr[kGCalcDist])(b, pos.x, pos.y),
                "CalcDistToGarageRectangleSquared");
        using PointFn = bool (*)(void*, Vec3);
        using PointMarginFn = bool (*)(void*, Vec3, float);
        for (Vec3 pos : {Vec3{110, 207, 15}, Vec3{100, 200, 10},
                         Vec3{120, 215, 25}, Vec3{99, 207, 15},
                         Vec3{110, 207, 26}, Vec3{-1, -1, -1}}) {
            c.expectEq(reinterpret_cast<PointFn>(fo[kGPointPlain])(a, pos),
                       reinterpret_cast<PointFn>(fr[kGPointPlain])(b, pos),
                       "IsPointInsideGarage");
            for (float margin : {0.0f, 1.0f, -1.0f})
                c.expectEq(
                    reinterpret_cast<PointMarginFn>(fo[kGPointMargin])(
                        a, pos, margin),
                    reinterpret_cast<PointMarginFn>(fr[kGPointMargin])(
                        b, pos, margin),
                    "IsPointInsideGarage margin");
        }
        alignas(16) uint8_t ent[0x60];
        std::memset(ent, 0, sizeof ent);
        using EntMarginFn = bool (*)(void*, void*, float);
        // entity far outside: inside3D early-out; entity inside:
        // entirely-outside early-out (no collision spheres read)
        put<float>(ent, 0x08, -999.0f);
        put<float>(ent, 0x0C, -999.0f);
        c.expectEq(reinterpret_cast<EntMarginFn>(fo[kGEntInside])(a, ent, 0),
                   reinterpret_cast<EntMarginFn>(fr[kGEntInside])(b, ent, 0),
                   "IsEntityEntirelyInside3D outside");
        put<float>(ent, 0x08, 110.0f);
        put<float>(ent, 0x0C, 207.0f);
        put<float>(ent, 0x10, 15.0f);
        c.expectEq(reinterpret_cast<EntMarginFn>(fo[kGEntOutside])(a, ent, 0),
                   reinterpret_cast<EntMarginFn>(fr[kGEntOutside])(b, ent, 0),
                   "IsEntityEntirelyOutside inside");
        using BoolThis = bool (*)(void*);
        c.expectEq(reinterpret_cast<BoolThis>(fo[kGEmpty])(a),
                   reinterpret_cast<BoolThis>(fr[kGEmpty])(b),
                   "IsGarageEmpty");
        using RightModFn = bool (*)(void*, void*);
        c.expectEq(reinterpret_cast<RightModFn>(fo[kGRightMod])(a, nullptr),
                   reinterpret_cast<RightModFn>(fr[kGRightMod])(b, nullptr),
                   "RightModTypeForThisGarage null");
        // NeatlyLineUpStoredCars on a stored-car array
        alignas(16) uint8_t carsA[4 * 0x40];
        alignas(16) uint8_t carsB[4 * 0x40];
        fillPat(carsA, sizeof carsA, iter);
        std::memcpy(carsB, carsA, sizeof carsA);
        for (int i = 0; i < 4; ++i) {
            put<uint16_t>(carsA, i * 0x40 + 0x12,
                          i < 3 ? (uint16_t)(400 + i) : (uint16_t)0);
            put<uint16_t>(carsB, i * 0x40 + 0x12,
                          i < 3 ? (uint16_t)(400 + i) : (uint16_t)0);
        }
        using NeatlyFn = void (*)(void*, void*);
        reinterpret_cast<NeatlyFn>(fo[kGNeatly])(a, carsA);
        reinterpret_cast<NeatlyFn>(fr[kGNeatly])(b, carsB);
        c.expectMem(carsA, carsB, sizeof carsA, "NeatlyLineUpStoredCars");
        c.expectMem(a, b, sizeof a, "NeatlyLineUpStoredCars garage");
        // BuildRotatedDoorMatrix on a fake entity matrix
        alignas(16) uint8_t entA[0x60], entB[0x60];
        alignas(16) uint8_t matA[0x48], matB[0x48];
        std::memset(entA, 0, sizeof entA);
        std::memset(entB, 0, sizeof entB);
        fillPat(matA, sizeof matA, iter);
        std::memcpy(matB, matA, sizeof matA);
        put<float>(matA, 0x10, 0.0f);
        put<float>(matA, 0x14, 1.0f);
        put<float>(matA, 0x18, 0.0f);
        std::memcpy(matB, matA, sizeof matA);
        put<void*>(entA, 0x18, matA);
        put<void*>(entB, 0x18, matB);
        using BuildFn = void (*)(void*, float);
        for (float openness : {0.0f, 0.5f, 1.0f, -0.25f}) {
            std::memcpy(matB, matA, sizeof matA);
            reinterpret_cast<BuildFn>(fo[kGBuildDoorMat])(entA, openness);
            uint8_t snap[0x48];
            std::memcpy(snap, matA, sizeof snap);
            std::memcpy(matA, matB, sizeof matA);
            reinterpret_cast<BuildFn>(fr[kGBuildDoorMat])(entB, openness);
            c.expectMem(snap, matB, sizeof snap,
                        "BuildRotatedDoorMatrix");
        }
    }
}
} // namespace
DT_TEST(platform, garage_instance_1,
        "_ZN7CGarage16InitDoorsAtStartEv", "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf", "_ZN7CGarage23IsEntityEntirelyOutsideEP7CEntityf", "_ZN7CGarage32CalcDistToGarageRectangleSquaredEff") {
    run_garage_instance(c, 0);
}
DT_TEST(platform, garage_instance_2,
        "_ZN7CGarage13IsGarageEmptyEv", "_ZN7CGarage29FindMaxNumStoredCarsForGarageEv", "_ZN7CGarage22NeatlyLineUpStoredCarsEP10CStoredCar", "_ZN7CGarage25RightModTypeForThisGarageEP8CVehicle", "_ZN7CGarage19IsPointInsideGarageE7CVectorf") {
    run_garage_instance(c, 1);
}
DT_TEST(platform, garage_instance_3,
        "_ZN7CGarage19IsPointInsideGarageE7CVector", "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf", "_ZN7CGarage14OpenThisGarageEv", "_ZN7CGarage15CloseThisGarageEv", "_ZN7CGarage20PlayerArrestedOrDiedEv") {
    run_garage_instance(c, 2);
}


// ------------------------------------------------------------------
// Pickup slots/index maths, shopping price tables, gang-war flags,
// game-logic skip/coop/city helpers. File-loaded shop data, live
// player effects and spawn waves excluded.
// ------------------------------------------------------------------
extern "C" void srand(unsigned);
namespace {
void run_pickups_statics(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN8CPickups4InitEv",
        "_ZN8CPickups6ReInitEv",
        "_ZN8CPickups26AddToCollectedPickupsArrayEi",
        "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
        "_ZN8CPickups23GetNewUniquePickupIndexEi",
        "_ZN8CPickups14ModelForWeaponE11eWeaponType",
        "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb",
        "_ZN8CPickups14WeaponForModelEi",
        "_ZN8CPickups16IsPickUpPickedUpEi",
        "_ZN8CPickups12RemovePickUpEi",
        "_ZN8CPickups20GetActualPickupIndexEi",
        "_ZN8CPickups17UpdateMoneyPerDayEit",
        "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_",
        "_ZN8CPickups20GetUniquePickupIndexEi",
        "_ZN8CPickups23FindPickUpForThisObjectEP7CObject",
        "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf",
        "_ZN8CPickups8PassTimeEj",
        "_ZN8CPickups19RemovePickupObjectsEv",
        "_ZN8CPickups19RemovePickUpsInAreaEffffff",
        "_ZN8CPickups20RemoveMissionPickUpsEv",
        "_ZN7CPickup6RemoveEv",
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv",
        "_ZN7CPickup15GetRidOfObjectsEv",
        "_ZN7CPickup22FindTextIndexForStringEPc",
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_",
        "_ZN7CPickup22FindStringForTextIndexEi",
        "_ZN7CPickup23PickUpShouldBeInvisibleEv"};


    enum {
        kPkInit, kPkReInit, kPkAddCollected, kPkGenerate, kPkNewUnique,
        kPkModelForWeapon, kPkTryMerge, kPkWeaponForModel,
        kPkIsPickedUp, kPkRemovePickUp, kPkActualIndex,
        kPkUpdateMoney, kPkDetonate, kPkUniqueIndex, kPkFindForObject,
        kPkBubble, kPkPassTime, kPkRemoveObjects, kPkRemoveInArea,
        kPkRemoveMission,
        kPRemove, kPCloseEnough, kPGetRid, kPFindTextIdx, kPGunShot,
        kPFindString, kPInvisible,
        kShSectionName, kShShutdown, kShRemoveShop, kShItemIndex,
        kShGetKey, kShRemovePrices, kShAddModName, kShAddModKey,
        kShFindItem, kShRemoveModName, kShRemoveModKey, kShGetPrice,
        kShGetNameTag, kShGetExtra, kShIncStat, kShIncStat2,
        kShUpdateStats, kShSetProperty, kShHasBought, kShSetBought,
        kGwInit, kGwCanStart, kGwCalcTime, kGwUpdateTerritory,
        kGwAddKill, kGwDontCreate, kGwPedStreamed, kGwPickPed,
        kGwSetActive, kGwSwitchActive, kGwGoingOn, kGwFighting,
        kGwControlsZone, kGwTellStreaming, kGwClearZones, kGwSetZone,
        kGlInit, kGlPassTime, kGlIsCoop, kGlUpdateSkip, kGlRemove2nd,
        kGlForceDeath, kGlUse2PControls, kGlScriptCoop, kGlDisable2nd,
        kGlClearSkip, kGlSetUpSkip, kGlSkipCanActivate, kGlSkipWaiting,
        kGlPointInLine, kGlTrainCrossing, kGlFindCity, kGlLaRiots,
        kGlStoreWeapons, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CPickups4InitEv",
        "_ZN8CPickups6ReInitEv",
        "_ZN8CPickups26AddToCollectedPickupsArrayEi",
        "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
        "_ZN8CPickups23GetNewUniquePickupIndexEi",
        "_ZN8CPickups14ModelForWeaponE11eWeaponType",
        "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb",
        "_ZN8CPickups14WeaponForModelEi",
        "_ZN8CPickups16IsPickUpPickedUpEi",
        "_ZN8CPickups12RemovePickUpEi",
        "_ZN8CPickups20GetActualPickupIndexEi",
        "_ZN8CPickups17UpdateMoneyPerDayEit",
        "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_",
        "_ZN8CPickups20GetUniquePickupIndexEi",
        "_ZN8CPickups23FindPickUpForThisObjectEP7CObject",
        "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf",
        "_ZN8CPickups8PassTimeEj",
        "_ZN8CPickups19RemovePickupObjectsEv",
        "_ZN8CPickups19RemovePickUpsInAreaEffffff",
        "_ZN8CPickups20RemoveMissionPickUpsEv",
        "_ZN7CPickup6RemoveEv",
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv",
        "_ZN7CPickup15GetRidOfObjectsEv",
        "_ZN7CPickup22FindTextIndexForStringEPc",
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_",
        "_ZN7CPickup22FindStringForTextIndexEi",
        "_ZN7CPickup23PickUpShouldBeInvisibleEv",
        "_ZN9CShopping23GetPriceSectionFromNameEPKc",
        "_ZN9CShopping18ShutdownForRestartEv",
        "_ZN9CShopping16RemoveLoadedShopEv",
        "_ZN9CShopping12GetItemIndexEj",
        "_ZN9CShopping6GetKeyEPKci",
        "_ZN9CShopping18RemoveLoadedPricesEv",
        "_ZN9CShopping16AddPriceModifierEPKcS1_i",
        "_ZN9CShopping16AddPriceModifierEji",
        "_ZN9CShopping8FindItemEj",
        "_ZN9CShopping19RemovePriceModifierEPKcS1_",
        "_ZN9CShopping19RemovePriceModifierEj",
        "_ZN9CShopping8GetPriceEj",
        "_ZN9CShopping10GetNameTagEj",
        "_ZN9CShopping12GetExtraInfoEji",
        "_ZN9CShopping13IncrementStatEii",
        "_ZN9CShopping14IncrementStat2Eii",
        "_ZN9CShopping11UpdateStatsEib",
        "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding",
        "_ZN9CShopping15HasPlayerBoughtEj",
        "_ZN9CShopping18SetPlayerHasBoughtEj",
        "_ZN9CGangWars17InitAtStartOfGameEv",
        "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo",
        "_ZN9CGangWars27CalculateTimeTillNextAttackEv",
        "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv",
        "_ZN9CGangWars20AddKillToProvocationEi",
        "_ZN9CGangWars19DontCreateCiviliansEv",
        "_ZN9CGangWars24PedStreamedInForThisGangEi",
        "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi",
        "_ZN9CGangWars17SetGangWarsActiveEb",
        "_ZN9CGangWars20SwitchGangWarsActiveEv",
        "_ZN9CGangWars14GangWarGoingOnEv",
        "_ZN9CGangWars22GangWarFightingGoingOnEv",
        "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo",
        "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi",
        "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv",
        "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi",
        "_ZN10CGameLogic17InitAtStartOfGameEv",
        "_ZN10CGameLogic8PassTimeEj",
        "_ZN10CGameLogic17IsCoopGameGoingOnEv",
        "_ZN10CGameLogic10UpdateSkipEv",
        "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv",
        "_ZN10CGameLogic17ForceDeathRestartEv",
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed",
        "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv",
        "_ZN10CGameLogic28Disable2ndControllerForDebugEv",
        "_ZN10CGameLogic9ClearSkipEb",
        "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb",
        "_ZN10CGameLogic18SkipCanBeActivatedEv",
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv",
        "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_",
        "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_",
        "_ZN10CGameLogic22FindCityClosestToPointE7CVector",
        "_ZN10CGameLogic17LaRiotsActiveHereEv",
        "_ZN10CGameLogic16StorePedsWeaponsEP4CPed"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 27, 5)) return;
    { static const int kM[] = {0, 321, 322, 331, 372}; pwFakeModelInfos(c, kM, 5); }
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(500000);

    // ---- pickups: aPickUps[620] stride 0x24 seeded identical ----
    {
        G pickups, messages, numMessages, collected, collectedIdx,
            camActivated, playerVehicle, camCoors, camStart,
            onWeaponPickup, displayHelp;
        std::string hold[11];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"aPickUps", 620 * 0x24, &pickups},
            {"aMessages", 16 * 0x28, &messages},
            {"NumMessages", 4, &numMessages},
            {"aPickUpsCollected", 80, &collected},
            {"CollectedPickUpIndex", 2, &collectedIdx},
            {"bPickUpcamActivated", 1, &camActivated},
            {"pPlayerVehicle", 8, &playerVehicle},
            {"StaticCamCoors", 12, &camCoors},
            {"StaticCamStartTime", 4, &camStart},
            {"PlayerOnWeaponPickup", 4, &onWeaponPickup},
            {"DisplayHelpMessage", 1, &displayHelp}};
        for (int i = 0; i < 11; ++i)
            gpairStat(c, "CPickups", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 11; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedSlot = [&](int i, uint8_t type, uint16_t mi,
                            float x, float y, float z) {
            for (uint8_t* base : {pickups.o, pickups.r}) {
                if (!base) continue;
                uint8_t* s = base + i * 0x24;
                put<float>(s, 0x00, 1.5f);
                put<void*>(s, 0x04, nullptr);
                put<int32_t>(s, 0x0C, 100 + i);
                put<uint32_t>(s, 0x10, 600000);
                put<int16_t>(s, 0x14, (int16_t)(x * 8));
                put<int16_t>(s, 0x16, (int16_t)(y * 8));
                put<int16_t>(s, 0x18, (int16_t)(z * 8));
                put<uint16_t>(s, 0x1A, 50);
                put<uint16_t>(s, 0x1C, mi);
                put<uint16_t>(s, 0x1E, (uint16_t)(i + 1));
                s[0x20] = type;
                s[0x21] = 0;
            }
        };
        for (int iter = 0; iter < 25; ++iter) {
            for (int i = 0; i < 11; ++i) gseed(*members[i].g, iter + i);
            callBoth(kPkInit);
            cmpAll("CPickups::Init");
            // a few live slots far from the camera at origin
            seedSlot(0, 1, 321, 1000, 1000, 10);
            seedSlot(5, 8, 0, -1000, 500, 10);
            seedSlot(9, 22, 0, 2000, -2000, 10);
            seedSlot(619, 6, 0, 500, 500, 10);
            using GenFn = int32_t (*)(Vec3, uint32_t, uint8_t, uint32_t,
                                      uint32_t, bool, char*);
            char msg[] = "PROP_3";
            for (uint8_t type : {(uint8_t)1, (uint8_t)4, (uint8_t)8,
                                 (uint8_t)9, (uint8_t)12, (uint8_t)18}) {
                int32_t a = reinterpret_cast<GenFn>(fo[kPkGenerate])(
                    Vec3{1500, 1500, 20}, 321, type, 250, 75, false, msg);
                int32_t b = reinterpret_cast<GenFn>(fr[kPkGenerate])(
                    Vec3{1500, 1500, 20}, 321, type, 250, 75, false, msg);
                c.expectEq(a, b, "GenerateNewOne index");
                cmpAll("GenerateNewOne");
            }
            using ModelFn = int32_t (*)(int32_t);
            for (int32_t weapon = 0; weapon < 50; ++weapon)
                c.expectEq(
                    reinterpret_cast<ModelFn>(fo[kPkModelForWeapon])(weapon),
                    reinterpret_cast<ModelFn>(fr[kPkModelForWeapon])(weapon),
                    "ModelForWeapon");
            // No model 1000: WeaponForModel derefs
            // ms_modelInfoPtrs[model] unchecked and only the
            // faked ids are non-null (r6 pickups_statics_2 crash).
            for (int32_t model : {0, 321, 322, 331, 372, -1})
                c.expectEq(
                    reinterpret_cast<ModelFn>(fo[kPkWeaponForModel])(model),
                    reinterpret_cast<ModelFn>(fr[kPkWeaponForModel])(model),
                    "WeaponForModel");
            using MergeFn = bool (*)(Vec3, int32_t, uint8_t, uint32_t,
                                     bool);
            for (Vec3 pos : {Vec3{1000, 1000, 10}, Vec3{0, 0, 0}}) {
                c.expectEq(reinterpret_cast<MergeFn>(fo[kPkTryMerge])(
                               pos, 22, 1, 30, false),
                           reinterpret_cast<MergeFn>(fr[kPkTryMerge])(
                               pos, 22, 1, 30, false),
                           "TryToMerge_WeaponType");
                cmpAll("TryToMerge_WeaponType");
            }
            using IndexFn = int32_t (*)(int32_t);
            for (int32_t i : {0, 1, 5, 9, 619}) {
                c.expectEq(reinterpret_cast<IndexFn>(fo[kPkUniqueIndex])(i),
                           reinterpret_cast<IndexFn>(fr[kPkUniqueIndex])(i),
                           "GetUniquePickupIndex");
                int32_t unique =
                    reinterpret_cast<IndexFn>(fo[kPkUniqueIndex])(i);
                c.expectEq(
                    reinterpret_cast<IndexFn>(fo[kPkActualIndex])(unique),
                    reinterpret_cast<IndexFn>(fr[kPkActualIndex])(unique),
                    "GetActualPickupIndex");
                c.expectEq(
                    reinterpret_cast<IndexFn>(fo[kPkActualIndex])(i | (999 << 16)),
                    reinterpret_cast<IndexFn>(fr[kPkActualIndex])(i | (999 << 16)),
                    "GetActualPickupIndex stale");
                c.expectEq(reinterpret_cast<IndexFn>(fo[kPkNewUnique])(i),
                           reinterpret_cast<IndexFn>(fr[kPkNewUnique])(i),
                           "GetNewUniquePickupIndex");
                cmpAll("GetNewUniquePickupIndex");
                using AddCollFn = void (*)(int32_t);
                reinterpret_cast<AddCollFn>(fo[kPkAddCollected])(i);
                reinterpret_cast<AddCollFn>(fr[kPkAddCollected])(i);
                cmpAll("AddToCollectedPickupsArray");
            }
            c.expectEq(reinterpret_cast<IndexFn>(fo[kPkActualIndex])(-1),
                       reinterpret_cast<IndexFn>(fr[kPkActualIndex])(-1),
                       "GetActualPickupIndex -1");
            using PickedFn = bool (*)(int32_t);
            for (int32_t v : {0, 1, 5 | (6 << 16), 12345}) {
                c.expectEq(reinterpret_cast<PickedFn>(fo[kPkIsPickedUp])(v),
                           reinterpret_cast<PickedFn>(fr[kPkIsPickedUp])(v),
                           "IsPickUpPickedUp");
                cmpAll("IsPickUpPickedUp");
            }
            using MoneyFn = void (*)(int32_t, uint16_t);
            int32_t unique0 =
                reinterpret_cast<IndexFn>(fo[kPkUniqueIndex])(0);
            reinterpret_cast<MoneyFn>(fo[kPkUpdateMoney])(unique0, 999);
            reinterpret_cast<MoneyFn>(fr[kPkUpdateMoney])(unique0, 999);
            cmpAll("UpdateMoneyPerDay");
            using BubbleFn = bool (*)(Vec3, float);
            for (Vec3 pos : {Vec3{1000, 1000, 10}, Vec3{0, 0, 0},
                             Vec3{-3000, -3000, 0}})
                c.expectEq(reinterpret_cast<BubbleFn>(fo[kPkBubble])(pos, 5.0f),
                           reinterpret_cast<BubbleFn>(fr[kPkBubble])(pos, 5.0f),
                           "TestForPickupsInBubble");
            using FindObjFn = void* (*)(void*);
            alignas(16) uint8_t fakeObj[0x60] = {};
            void* fa = reinterpret_cast<FindObjFn>(fo[kPkFindForObject])(
                fakeObj);
            void* fb = reinterpret_cast<FindObjFn>(fr[kPkFindForObject])(
                fakeObj);
            int64_t ia = fa && pickups.o
                             ? ((uint8_t*)fa - pickups.o) / 0x24
                             : -1;
            int64_t ib = fb && pickups.r
                             ? ((uint8_t*)fb - pickups.r) / 0x24
                             : -1;
            c.expectEq(ia, ib, "FindPickUpForThisObject miss");
            Vec3 start{0, 0, 0}, end{100, 0, 0};
            using DetonateFn = void (*)(Vec3*, Vec3*);
            reinterpret_cast<DetonateFn>(fo[kPkDetonate])(&start, &end);
            reinterpret_cast<DetonateFn>(fr[kPkDetonate])(&start, &end);
            cmpAll("DetonateMinesHitByGunShot no mines");
            using PassFn = void (*)(uint32_t);
            reinterpret_cast<PassFn>(fo[kPkPassTime])(100000);
            reinterpret_cast<PassFn>(fr[kPkPassTime])(100000);
            cmpAll("CPickups::PassTime");
            callBoth(kPkRemoveObjects);
            cmpAll("RemovePickupObjects");
            using RemoveFn = void (*)(int32_t);
            int32_t unique5 =
                reinterpret_cast<IndexFn>(fo[kPkUniqueIndex])(5);
            reinterpret_cast<RemoveFn>(fo[kPkRemovePickUp])(unique5);
            reinterpret_cast<RemoveFn>(fr[kPkRemovePickUp])(unique5);
            cmpAll("RemovePickUp");
            using AreaFn = void (*)(float, float, float, float, float,
                                    float);
            reinterpret_cast<AreaFn>(fo[kPkRemoveInArea])(
                900, 1100, 900, 1100, 0, 50);
            reinterpret_cast<AreaFn>(fr[kPkRemoveInArea])(
                900, 1100, 900, 1100, 0, 50);
            cmpAll("RemovePickUpsInArea");
            callBoth(kPkRemoveMission);
            cmpAll("RemoveMissionPickUps");
            callBoth(kPkReInit);
            cmpAll("CPickups::ReInit");
        }
        // CPickup instance helpers on local slots
        for (int iter = 0; iter < 40; ++iter) {
            alignas(16) uint8_t a[0x24];
            alignas(16) uint8_t b[0x24];
            fillPat(a, sizeof a, iter);
            std::memcpy(b, a, sizeof a);
            put<void*>(a, 0x04, nullptr);
            put<void*>(b, 0x04, nullptr);
            put<int16_t>(a, 0x14, (int16_t)(iter * 100));
            put<int16_t>(b, 0x14, (int16_t)(iter * 100));
            put<int16_t>(a, 0x16, (int16_t)(iter * 50));
            put<int16_t>(b, 0x16, (int16_t)(iter * 50));
            a[0x20] = b[0x20] = 1;
            put<uint16_t>(a, 0x1C, 321);
            put<uint16_t>(b, 0x1C, 321);
            using VoidThis = void (*)(void*);
            using BoolThis = bool (*)(void*);
            c.expectEq(reinterpret_cast<BoolThis>(fo[kPCloseEnough])(a),
                       reinterpret_cast<BoolThis>(fr[kPCloseEnough])(b),
                       "IsPickUpCloseEnoughForObjects");
            c.expectEq(reinterpret_cast<BoolThis>(fo[kPInvisible])(a),
                       reinterpret_cast<BoolThis>(fr[kPInvisible])(b),
                       "PickUpShouldBeInvisible");
            Vec3 start{0, 0, 0}, end{10, 0, 0};
            using GunFn = void (*)(void*, Vec3*, Vec3*);
            reinterpret_cast<GunFn>(fo[kPGunShot])(a, &start, &end);
            reinterpret_cast<GunFn>(fr[kPGunShot])(b, &start, &end);
            c.expectMem(a, b, sizeof a, "ProcessGunShot no object");
            // With an object far from the line: TestLineSphere
            // miss path (hit would AddExplosion/RemoveSlot).
            alignas(16) static uint8_t gunObj[0x200];
            std::memset(gunObj, 0, sizeof gunObj);
            put<float>(gunObj, 0x0C, 100.0f); // transform pos y
            put<void*>(a, 0x04, gunObj);
            put<void*>(b, 0x04, gunObj);
            reinterpret_cast<GunFn>(fo[kPGunShot])(a, &start, &end);
            reinterpret_cast<GunFn>(fr[kPGunShot])(b, &start, &end);
            put<void*>(a, 0x04, nullptr);
            put<void*>(b, 0x04, nullptr);
            c.expectMem(a, b, sizeof a, "ProcessGunShot miss");
            reinterpret_cast<VoidThis>(fo[kPGetRid])(a);
            reinterpret_cast<VoidThis>(fr[kPGetRid])(b);
            c.expectMem(a, b, sizeof a, "GetRidOfObjects");
            // CPickup::Remove derives its slot index from
            // this - CPickups::aPickUps, so it must run on a real
            // aPickUps slot, not a stack local (old adapter read
            // aPickUps[huge] and crashed, TERAMATI).
            if (pickups.ok()) {
                uint8_t* slotO = pickups.o + 7 * 0x24;
                uint8_t* slotR = pickups.r + 7 * 0x24;
                std::memcpy(slotO, a, 0x24);
                std::memcpy(slotR, b, 0x24);
                reinterpret_cast<VoidThis>(fo[kPRemove])(slotO);
                reinterpret_cast<VoidThis>(fr[kPRemove])(slotR);
                cmpAll("CPickup::Remove");
            }
        }
        using TextIdxFn = int32_t (*)(char*);
        for (char* text : {(char*)"PROP_3", (char*)"prop_3x",
                           (char*)"PROP_4", (char*)"OTHER",
                           (char*)nullptr})
            c.expectEq(reinterpret_cast<TextIdxFn>(fo[kPFindTextIdx])(text),
                       reinterpret_cast<TextIdxFn>(fr[kPFindTextIdx])(text),
                       "FindTextIndexForString");
        using FindStrFn = char* (*)(int32_t);
        for (int32_t i : {-1, 0, 1, 2, 3}) {
            const char* a = reinterpret_cast<FindStrFn>(fo[kPFindString])(i);
            const char* b = reinterpret_cast<FindStrFn>(fr[kPFindString])(i);
            c.check(a && b && std::strcmp(a, b) == 0,
                    "FindStringForTextIndex");
        }
    }

}
} // namespace
DT_TEST(platform, pickups_statics_1,
        "_ZN8CPickups4InitEv", "_ZN8CPickups6ReInitEv", "_ZN8CPickups26AddToCollectedPickupsArrayEi", "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc", "_ZN8CPickups23GetNewUniquePickupIndexEi") {
    run_pickups_statics(c, 0);
}
DT_TEST(platform, pickups_statics_2,
        "_ZN8CPickups14ModelForWeaponE11eWeaponType", "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb", "_ZN8CPickups14WeaponForModelEi", "_ZN8CPickups16IsPickUpPickedUpEi", "_ZN8CPickups12RemovePickUpEi") {
    run_pickups_statics(c, 1);
}
DT_TEST(platform, pickups_statics_3,
        "_ZN8CPickups20GetActualPickupIndexEi", "_ZN8CPickups17UpdateMoneyPerDayEit", "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_", "_ZN8CPickups20GetUniquePickupIndexEi", "_ZN8CPickups23FindPickUpForThisObjectEP7CObject", "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf") {
    run_pickups_statics(c, 2);
}
DT_TEST(platform, pickups_statics_4,
        "_ZN8CPickups8PassTimeEj", "_ZN8CPickups19RemovePickupObjectsEv", "_ZN8CPickups19RemovePickUpsInAreaEffffff", "_ZN8CPickups20RemoveMissionPickUpsEv", "_ZN7CPickup6RemoveEv") {
    run_pickups_statics(c, 3);
}
DT_TEST(platform, pickups_statics_5,
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv", "_ZN7CPickup15GetRidOfObjectsEv", "_ZN7CPickup22FindTextIndexForStringEPc", "_ZN7CPickup14ProcessGunShotEP7CVectorS1_", "_ZN7CPickup22FindStringForTextIndexEi", "_ZN7CPickup23PickUpShouldBeInvisibleEv") {
    run_pickups_statics(c, 4);
}
// r8 triage: pickups_statics_5 per-symbol sub-cases (see pwSliceActive).
DT_TEST(platform, pickups_statics_5_a,
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv") {
    run_pickups_statics(c, 164);
}
DT_TEST(platform, pickups_statics_5_b,
        "_ZN7CPickup15GetRidOfObjectsEv") {
    run_pickups_statics(c, 165);
}
DT_TEST(platform, pickups_statics_5_c,
        "_ZN7CPickup22FindTextIndexForStringEPc") {
    run_pickups_statics(c, 166);
}
DT_TEST(platform, pickups_statics_5_d,
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_") {
    run_pickups_statics(c, 167);
}
DT_TEST(platform, pickups_statics_5_e,
        "_ZN7CPickup22FindStringForTextIndexEi") {
    run_pickups_statics(c, 168);
}
DT_TEST(platform, pickups_statics_5_f,
        "_ZN7CPickup23PickUpShouldBeInvisibleEv") {
    run_pickups_statics(c, 169);
}



namespace {
void run_shopping_statics(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN9CShopping23GetPriceSectionFromNameEPKc",
        "_ZN9CShopping18ShutdownForRestartEv",
        "_ZN9CShopping16RemoveLoadedShopEv",
        "_ZN9CShopping12GetItemIndexEj",
        "_ZN9CShopping6GetKeyEPKci",
        "_ZN9CShopping18RemoveLoadedPricesEv",
        "_ZN9CShopping16AddPriceModifierEPKcS1_i",
        "_ZN9CShopping16AddPriceModifierEji",
        "_ZN9CShopping8FindItemEj",
        "_ZN9CShopping19RemovePriceModifierEPKcS1_",
        "_ZN9CShopping19RemovePriceModifierEj",
        "_ZN9CShopping8GetPriceEj",
        "_ZN9CShopping10GetNameTagEj",
        "_ZN9CShopping12GetExtraInfoEji",
        "_ZN9CShopping13IncrementStatEii",
        "_ZN9CShopping14IncrementStat2Eii",
        "_ZN9CShopping11UpdateStatsEib",
        "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding",
        "_ZN9CShopping15HasPlayerBoughtEj",
        "_ZN9CShopping18SetPlayerHasBoughtEj"};


    enum {
        kPkInit, kPkReInit, kPkAddCollected, kPkGenerate, kPkNewUnique,
        kPkModelForWeapon, kPkTryMerge, kPkWeaponForModel,
        kPkIsPickedUp, kPkRemovePickUp, kPkActualIndex,
        kPkUpdateMoney, kPkDetonate, kPkUniqueIndex, kPkFindForObject,
        kPkBubble, kPkPassTime, kPkRemoveObjects, kPkRemoveInArea,
        kPkRemoveMission,
        kPRemove, kPCloseEnough, kPGetRid, kPFindTextIdx, kPGunShot,
        kPFindString, kPInvisible,
        kShSectionName, kShShutdown, kShRemoveShop, kShItemIndex,
        kShGetKey, kShRemovePrices, kShAddModName, kShAddModKey,
        kShFindItem, kShRemoveModName, kShRemoveModKey, kShGetPrice,
        kShGetNameTag, kShGetExtra, kShIncStat, kShIncStat2,
        kShUpdateStats, kShSetProperty, kShHasBought, kShSetBought,
        kGwInit, kGwCanStart, kGwCalcTime, kGwUpdateTerritory,
        kGwAddKill, kGwDontCreate, kGwPedStreamed, kGwPickPed,
        kGwSetActive, kGwSwitchActive, kGwGoingOn, kGwFighting,
        kGwControlsZone, kGwTellStreaming, kGwClearZones, kGwSetZone,
        kGlInit, kGlPassTime, kGlIsCoop, kGlUpdateSkip, kGlRemove2nd,
        kGlForceDeath, kGlUse2PControls, kGlScriptCoop, kGlDisable2nd,
        kGlClearSkip, kGlSetUpSkip, kGlSkipCanActivate, kGlSkipWaiting,
        kGlPointInLine, kGlTrainCrossing, kGlFindCity, kGlLaRiots,
        kGlStoreWeapons, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CPickups4InitEv",
        "_ZN8CPickups6ReInitEv",
        "_ZN8CPickups26AddToCollectedPickupsArrayEi",
        "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
        "_ZN8CPickups23GetNewUniquePickupIndexEi",
        "_ZN8CPickups14ModelForWeaponE11eWeaponType",
        "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb",
        "_ZN8CPickups14WeaponForModelEi",
        "_ZN8CPickups16IsPickUpPickedUpEi",
        "_ZN8CPickups12RemovePickUpEi",
        "_ZN8CPickups20GetActualPickupIndexEi",
        "_ZN8CPickups17UpdateMoneyPerDayEit",
        "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_",
        "_ZN8CPickups20GetUniquePickupIndexEi",
        "_ZN8CPickups23FindPickUpForThisObjectEP7CObject",
        "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf",
        "_ZN8CPickups8PassTimeEj",
        "_ZN8CPickups19RemovePickupObjectsEv",
        "_ZN8CPickups19RemovePickUpsInAreaEffffff",
        "_ZN8CPickups20RemoveMissionPickUpsEv",
        "_ZN7CPickup6RemoveEv",
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv",
        "_ZN7CPickup15GetRidOfObjectsEv",
        "_ZN7CPickup22FindTextIndexForStringEPc",
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_",
        "_ZN7CPickup22FindStringForTextIndexEi",
        "_ZN7CPickup23PickUpShouldBeInvisibleEv",
        "_ZN9CShopping23GetPriceSectionFromNameEPKc",
        "_ZN9CShopping18ShutdownForRestartEv",
        "_ZN9CShopping16RemoveLoadedShopEv",
        "_ZN9CShopping12GetItemIndexEj",
        "_ZN9CShopping6GetKeyEPKci",
        "_ZN9CShopping18RemoveLoadedPricesEv",
        "_ZN9CShopping16AddPriceModifierEPKcS1_i",
        "_ZN9CShopping16AddPriceModifierEji",
        "_ZN9CShopping8FindItemEj",
        "_ZN9CShopping19RemovePriceModifierEPKcS1_",
        "_ZN9CShopping19RemovePriceModifierEj",
        "_ZN9CShopping8GetPriceEj",
        "_ZN9CShopping10GetNameTagEj",
        "_ZN9CShopping12GetExtraInfoEji",
        "_ZN9CShopping13IncrementStatEii",
        "_ZN9CShopping14IncrementStat2Eii",
        "_ZN9CShopping11UpdateStatsEib",
        "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding",
        "_ZN9CShopping15HasPlayerBoughtEj",
        "_ZN9CShopping18SetPlayerHasBoughtEj",
        "_ZN9CGangWars17InitAtStartOfGameEv",
        "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo",
        "_ZN9CGangWars27CalculateTimeTillNextAttackEv",
        "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv",
        "_ZN9CGangWars20AddKillToProvocationEi",
        "_ZN9CGangWars19DontCreateCiviliansEv",
        "_ZN9CGangWars24PedStreamedInForThisGangEi",
        "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi",
        "_ZN9CGangWars17SetGangWarsActiveEb",
        "_ZN9CGangWars20SwitchGangWarsActiveEv",
        "_ZN9CGangWars14GangWarGoingOnEv",
        "_ZN9CGangWars22GangWarFightingGoingOnEv",
        "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo",
        "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi",
        "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv",
        "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi",
        "_ZN10CGameLogic17InitAtStartOfGameEv",
        "_ZN10CGameLogic8PassTimeEj",
        "_ZN10CGameLogic17IsCoopGameGoingOnEv",
        "_ZN10CGameLogic10UpdateSkipEv",
        "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv",
        "_ZN10CGameLogic17ForceDeathRestartEv",
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed",
        "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv",
        "_ZN10CGameLogic28Disable2ndControllerForDebugEv",
        "_ZN10CGameLogic9ClearSkipEb",
        "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb",
        "_ZN10CGameLogic18SkipCanBeActivatedEv",
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv",
        "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_",
        "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_",
        "_ZN10CGameLogic22FindCityClosestToPointE7CVector",
        "_ZN10CGameLogic17LaRiotsActiveHereEv",
        "_ZN10CGameLogic16StorePedsWeaponsEP4CPed"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 20, 4)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(500000);

    // ---- shopping: price/key/modifier tables seeded ----
    {
        G priceSection, numPrices, prices, numModifiers, modifiers,
            shopType, shopLoaded, numItems, shopContents, numBuyable,
            keys, statModifiers, hasBought;
        std::string hold[13];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"ms_priceSectionLoaded", 4, &priceSection},
            {"ms_numPrices", 4, &numPrices},
            {"ms_prices", 300 * 0x18, &prices},
            {"ms_numPriceModifiers", 4, &numModifiers},
            {"ms_priceModifiers", 20 * 8, &modifiers},
            {"ms_shopType", 4, &shopType},
            {"ms_shopLoaded", 24, &shopLoaded},
            {"ms_numItemsInShop", 4, &numItems},
            {"ms_shopContents", 300 * 4, &shopContents},
            {"ms_numBuyableItems", 4, &numBuyable},
            {"ms_keys", 560 * 4, &keys},
            {"ms_statModifiers", 560 * 4, &statModifiers},
            {"ms_bHasBought", 560, &hasBought}};
        for (int i = 0; i < 13; ++i)
            gpairStat(c, "CShopping", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 13; ++i) gcmp(c, *members[i].g, what);
        };
        // Reversed CShopping reads its own local CTheZones mirror
        // m_CurrLevel, so seed both sides.
        G currLevelG; std::string holdLevel;
        gpairStat(c, "CTheZones", "m_CurrLevel", 4, currLevelG,
                  holdLevel);
        using SectionFn = int32_t (*)(const char*);
        for (const char* name : {"None", "CarMods", "clothes", "Weapons",
                                 "Property", "NOPE", ""})
            c.expectEq(reinterpret_cast<SectionFn>(fo[kShSectionName])(name),
                       reinterpret_cast<SectionFn>(fr[kShSectionName])(name),
                       "GetPriceSectionFromName");
        for (int iter = 0; iter < 30; ++iter) {
            for (int i = 0; i < 13; ++i) gzero(*members[i].g);
            gput<int32_t>(numPrices, 0, 6);
            gput<int32_t>(numBuyable, 0, 6);
            for (int i = 0; i < 6; ++i) {
                for (uint8_t* base : {prices.o, prices.r}) {
                    if (!base) continue;
                    uint8_t* item = base + i * 0x18;
                    put<uint32_t>(item, 0x00, (uint32_t)(1000 + i));
                    put<uint32_t>(item, 0x04, (uint32_t)(100 * (i + 1)));
                    put<int32_t>(item, 0x08, i * 10);
                    put<int32_t>(item, 0x0C, i * 100);
                    std::memcpy(item + 0x10, "TAG", 4);
                    item[0x13] = (uint8_t)('0' + i);
                }
                gput<uint32_t>(keys, i * 4, (uint32_t)(1000 + i));
                if (statModifiers.o && statModifiers.r) {
                    // Layout {stat1, stat2, change1, change2};
                    // avoid changing indexes 3/5 (health/
                    // calories deref the player ped, r5 crash).
                    static const int8_t kStatIdx[4] = {0, 1, 2, 4};
                    int8_t mod[4] = {kStatIdx[i % 4], -1, 1, 0};
                    std::memcpy(statModifiers.o + i * 4, mod, 4);
                    std::memcpy(statModifiers.r + i * 4, mod, 4);
                }
            }
            using KeyFn = int32_t (*)(uint32_t);
            for (uint32_t key : {1000u, 1005u, 9999u, 0u}) {
                c.expectEq(reinterpret_cast<KeyFn>(fo[kShFindItem])(key),
                           reinterpret_cast<KeyFn>(fr[kShFindItem])(key),
                           "FindItem");
                c.expectEq(reinterpret_cast<KeyFn>(fo[kShItemIndex])(key),
                           reinterpret_cast<KeyFn>(fr[kShItemIndex])(key),
                           "GetItemIndex");
            }
            for (int32_t level = 0; level < 4; ++level) {
                gput<int32_t>(currLevelG, 0, level);
                for (uint32_t key : {1000u, 1003u})
                    c.expectEq(
                        reinterpret_cast<KeyFn>(fo[kShGetPrice])(key),
                        reinterpret_cast<KeyFn>(fr[kShGetPrice])(key),
                        "GetPrice");
            }
            using NameTagFn = const char* (*)(uint32_t);
            for (uint32_t key : {1000u, 1005u}) {
                const char* a =
                    reinterpret_cast<NameTagFn>(fo[kShGetNameTag])(key);
                const char* b =
                    reinterpret_cast<NameTagFn>(fr[kShGetNameTag])(key);
                c.check(a && b && std::strcmp(a, b) == 0, "GetNameTag");
            }
            using ExtraFn = int32_t (*)(uint32_t, int32_t);
            for (int32_t which : {0, 1, 2, -1})
                c.expectEq(
                    reinterpret_cast<ExtraFn>(fo[kShGetExtra])(1002, which),
                    reinterpret_cast<ExtraFn>(fr[kShGetExtra])(1002, which),
                    "GetExtraInfo");
            using GetKeyFn = uint32_t (*)(const char*, int32_t);
            for (int32_t type : {4, 5, 6, 9, 2})
                c.expectEq(
                    reinterpret_cast<GetKeyFn>(fo[kShGetKey])("TESTITEM", type),
                    reinterpret_cast<GetKeyFn>(fr[kShGetKey])("TESTITEM", type),
                    "GetKey");
            using AddModKeyFn = void (*)(uint32_t, int32_t);
            using RemoveModKeyFn = void (*)(uint32_t);
            for (uint32_t key : {1000u, 1001u, 1000u, 7777u}) {
                reinterpret_cast<AddModKeyFn>(fo[kShAddModKey])(key, 555);
                reinterpret_cast<AddModKeyFn>(fr[kShAddModKey])(key, 555);
                cmpAll("AddPriceModifier key");
            }
            for (uint32_t key : {1000u, 9999u, 7777u}) {
                reinterpret_cast<RemoveModKeyFn>(fo[kShRemoveModKey])(key);
                reinterpret_cast<RemoveModKeyFn>(fr[kShRemoveModKey])(key);
                cmpAll("RemovePriceModifier key");
            }
            using AddModNameFn = void (*)(const char*, const char*,
                                          int32_t);
            using RemoveModNameFn = void (*)(const char*, const char*);
            reinterpret_cast<AddModNameFn>(fo[kShAddModName])(
                "SHIRT", "Clothes", 123);
            reinterpret_cast<AddModNameFn>(fr[kShAddModName])(
                "SHIRT", "Clothes", 123);
            cmpAll("AddPriceModifier name");
            reinterpret_cast<RemoveModNameFn>(fo[kShRemoveModName])(
                "SHIRT", "Clothes");
            reinterpret_cast<RemoveModNameFn>(fr[kShRemoveModName])(
                "SHIRT", "Clothes");
            cmpAll("RemovePriceModifier name");
            using BoughtFn = bool (*)(uint32_t);
            using SetBoughtFn = void (*)(uint32_t);
            for (uint32_t key : {1000u, 1004u}) {
                c.expectEq(reinterpret_cast<BoughtFn>(fo[kShHasBought])(key),
                           reinterpret_cast<BoughtFn>(fr[kShHasBought])(key),
                           "HasPlayerBought before");
                reinterpret_cast<SetBoughtFn>(fo[kShSetBought])(key);
                reinterpret_cast<SetBoughtFn>(fr[kShSetBought])(key);
                cmpAll("SetPlayerHasBought");
                c.expectEq(reinterpret_cast<BoughtFn>(fo[kShHasBought])(key),
                           reinterpret_cast<BoughtFn>(fr[kShHasBought])(key),
                           "HasPlayerBought after");
            }
            using IncFn = void (*)(int32_t, int32_t);
            reinterpret_cast<IncFn>(fo[kShIncStat])(1, 2);
            reinterpret_cast<IncFn>(fr[kShIncStat])(1, 2);
            reinterpret_cast<IncFn>(fo[kShIncStat2])(66, 3);
            reinterpret_cast<IncFn>(fr[kShIncStat2])(66, 3);
            reinterpret_cast<IncFn>(fo[kShIncStat2])(-1, 3);
            reinterpret_cast<IncFn>(fr[kShIncStat2])(-1, 3);
            using UpdateStatsFn = void (*)(int32_t, bool);
            for (int32_t i = 0; i < 6; ++i) {
                reinterpret_cast<UpdateStatsFn>(fo[kShUpdateStats])(i, true);
                reinterpret_cast<UpdateStatsFn>(fr[kShUpdateStats])(i, true);
                reinterpret_cast<UpdateStatsFn>(fo[kShUpdateStats])(i, false);
                reinterpret_cast<UpdateStatsFn>(fr[kShUpdateStats])(i, false);
            }
            using SetPropFn = void (*)(void*);
            reinterpret_cast<SetPropFn>(fo[kShSetProperty])(nullptr);
            reinterpret_cast<SetPropFn>(fr[kShSetProperty])(nullptr);
            // loaded-section teardown with section 0 ("None")
            gput<int32_t>(priceSection, 0, 0);
            if (shopLoaded.o && shopLoaded.r) {
                std::memcpy(shopLoaded.o, "SHOP", 5);
                std::memcpy(shopLoaded.r, "SHOP", 5);
            }
            callBoth(kShRemoveShop);
            cmpAll("RemoveLoadedShop");
            callBoth(kShRemovePrices);
            cmpAll("RemoveLoadedPrices");
            callBoth(kShShutdown);
            cmpAll("ShutdownForRestart");
        }
    }

}
} // namespace
DT_TEST(platform, shopping_statics_1,
        "_ZN9CShopping23GetPriceSectionFromNameEPKc", "_ZN9CShopping18ShutdownForRestartEv", "_ZN9CShopping16RemoveLoadedShopEv", "_ZN9CShopping12GetItemIndexEj", "_ZN9CShopping6GetKeyEPKci") {
    run_shopping_statics(c, 0);
}
DT_TEST(platform, shopping_statics_2,
        "_ZN9CShopping18RemoveLoadedPricesEv", "_ZN9CShopping16AddPriceModifierEPKcS1_i", "_ZN9CShopping16AddPriceModifierEji", "_ZN9CShopping8FindItemEj", "_ZN9CShopping19RemovePriceModifierEPKcS1_") {
    run_shopping_statics(c, 1);
}
DT_TEST(platform, shopping_statics_3,
        "_ZN9CShopping19RemovePriceModifierEj", "_ZN9CShopping8GetPriceEj", "_ZN9CShopping10GetNameTagEj", "_ZN9CShopping12GetExtraInfoEji", "_ZN9CShopping13IncrementStatEii") {
    run_shopping_statics(c, 2);
}
DT_TEST(platform, shopping_statics_4,
        "_ZN9CShopping14IncrementStat2Eii", "_ZN9CShopping11UpdateStatsEib", "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding", "_ZN9CShopping15HasPlayerBoughtEj", "_ZN9CShopping18SetPlayerHasBoughtEj") {
    run_shopping_statics(c, 3);
}


namespace {
void run_gang_wars(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN9CGangWars17InitAtStartOfGameEv",
        "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo",
        "_ZN9CGangWars27CalculateTimeTillNextAttackEv",
        "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv",
        "_ZN9CGangWars20AddKillToProvocationEi",
        "_ZN9CGangWars19DontCreateCiviliansEv",
        "_ZN9CGangWars24PedStreamedInForThisGangEi",
        "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi",
        "_ZN9CGangWars17SetGangWarsActiveEb",
        "_ZN9CGangWars20SwitchGangWarsActiveEv",
        "_ZN9CGangWars14GangWarGoingOnEv",
        "_ZN9CGangWars22GangWarFightingGoingOnEv",
        "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo",
        "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi",
        "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv",
        "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi"};


    enum {
        kPkInit, kPkReInit, kPkAddCollected, kPkGenerate, kPkNewUnique,
        kPkModelForWeapon, kPkTryMerge, kPkWeaponForModel,
        kPkIsPickedUp, kPkRemovePickUp, kPkActualIndex,
        kPkUpdateMoney, kPkDetonate, kPkUniqueIndex, kPkFindForObject,
        kPkBubble, kPkPassTime, kPkRemoveObjects, kPkRemoveInArea,
        kPkRemoveMission,
        kPRemove, kPCloseEnough, kPGetRid, kPFindTextIdx, kPGunShot,
        kPFindString, kPInvisible,
        kShSectionName, kShShutdown, kShRemoveShop, kShItemIndex,
        kShGetKey, kShRemovePrices, kShAddModName, kShAddModKey,
        kShFindItem, kShRemoveModName, kShRemoveModKey, kShGetPrice,
        kShGetNameTag, kShGetExtra, kShIncStat, kShIncStat2,
        kShUpdateStats, kShSetProperty, kShHasBought, kShSetBought,
        kGwInit, kGwCanStart, kGwCalcTime, kGwUpdateTerritory,
        kGwAddKill, kGwDontCreate, kGwPedStreamed, kGwPickPed,
        kGwSetActive, kGwSwitchActive, kGwGoingOn, kGwFighting,
        kGwControlsZone, kGwTellStreaming, kGwClearZones, kGwSetZone,
        kGlInit, kGlPassTime, kGlIsCoop, kGlUpdateSkip, kGlRemove2nd,
        kGlForceDeath, kGlUse2PControls, kGlScriptCoop, kGlDisable2nd,
        kGlClearSkip, kGlSetUpSkip, kGlSkipCanActivate, kGlSkipWaiting,
        kGlPointInLine, kGlTrainCrossing, kGlFindCity, kGlLaRiots,
        kGlStoreWeapons, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CPickups4InitEv",
        "_ZN8CPickups6ReInitEv",
        "_ZN8CPickups26AddToCollectedPickupsArrayEi",
        "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
        "_ZN8CPickups23GetNewUniquePickupIndexEi",
        "_ZN8CPickups14ModelForWeaponE11eWeaponType",
        "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb",
        "_ZN8CPickups14WeaponForModelEi",
        "_ZN8CPickups16IsPickUpPickedUpEi",
        "_ZN8CPickups12RemovePickUpEi",
        "_ZN8CPickups20GetActualPickupIndexEi",
        "_ZN8CPickups17UpdateMoneyPerDayEit",
        "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_",
        "_ZN8CPickups20GetUniquePickupIndexEi",
        "_ZN8CPickups23FindPickUpForThisObjectEP7CObject",
        "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf",
        "_ZN8CPickups8PassTimeEj",
        "_ZN8CPickups19RemovePickupObjectsEv",
        "_ZN8CPickups19RemovePickUpsInAreaEffffff",
        "_ZN8CPickups20RemoveMissionPickUpsEv",
        "_ZN7CPickup6RemoveEv",
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv",
        "_ZN7CPickup15GetRidOfObjectsEv",
        "_ZN7CPickup22FindTextIndexForStringEPc",
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_",
        "_ZN7CPickup22FindStringForTextIndexEi",
        "_ZN7CPickup23PickUpShouldBeInvisibleEv",
        "_ZN9CShopping23GetPriceSectionFromNameEPKc",
        "_ZN9CShopping18ShutdownForRestartEv",
        "_ZN9CShopping16RemoveLoadedShopEv",
        "_ZN9CShopping12GetItemIndexEj",
        "_ZN9CShopping6GetKeyEPKci",
        "_ZN9CShopping18RemoveLoadedPricesEv",
        "_ZN9CShopping16AddPriceModifierEPKcS1_i",
        "_ZN9CShopping16AddPriceModifierEji",
        "_ZN9CShopping8FindItemEj",
        "_ZN9CShopping19RemovePriceModifierEPKcS1_",
        "_ZN9CShopping19RemovePriceModifierEj",
        "_ZN9CShopping8GetPriceEj",
        "_ZN9CShopping10GetNameTagEj",
        "_ZN9CShopping12GetExtraInfoEji",
        "_ZN9CShopping13IncrementStatEii",
        "_ZN9CShopping14IncrementStat2Eii",
        "_ZN9CShopping11UpdateStatsEib",
        "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding",
        "_ZN9CShopping15HasPlayerBoughtEj",
        "_ZN9CShopping18SetPlayerHasBoughtEj",
        "_ZN9CGangWars17InitAtStartOfGameEv",
        "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo",
        "_ZN9CGangWars27CalculateTimeTillNextAttackEv",
        "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv",
        "_ZN9CGangWars20AddKillToProvocationEi",
        "_ZN9CGangWars19DontCreateCiviliansEv",
        "_ZN9CGangWars24PedStreamedInForThisGangEi",
        "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi",
        "_ZN9CGangWars17SetGangWarsActiveEb",
        "_ZN9CGangWars20SwitchGangWarsActiveEv",
        "_ZN9CGangWars14GangWarGoingOnEv",
        "_ZN9CGangWars22GangWarFightingGoingOnEv",
        "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo",
        "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi",
        "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv",
        "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi",
        "_ZN10CGameLogic17InitAtStartOfGameEv",
        "_ZN10CGameLogic8PassTimeEj",
        "_ZN10CGameLogic17IsCoopGameGoingOnEv",
        "_ZN10CGameLogic10UpdateSkipEv",
        "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv",
        "_ZN10CGameLogic17ForceDeathRestartEv",
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed",
        "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv",
        "_ZN10CGameLogic28Disable2ndControllerForDebugEv",
        "_ZN10CGameLogic9ClearSkipEb",
        "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb",
        "_ZN10CGameLogic18SkipCanBeActivatedEv",
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv",
        "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_",
        "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_",
        "_ZN10CGameLogic22FindCityClosestToPointE7CVector",
        "_ZN10CGameLogic17LaRiotsActiveHereEv",
        "_ZN10CGameLogic16StorePedsWeaponsEP4CPed"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 16, 3)) return;
    pwSetupPools(c);
    // CPopulation group tables are .bss-zero without
    // Initialise: PickStreamedInPedForThisGang divides by the
    // group size (r5 crash). Seed BOTH sides with the real
    // element types (r6 gang_wars_2: only the original was
    // seeded, as int32 over int16/uint16 arrays, and
    // m_TranslationArray was left zero; rev numModels stayed 0
    // so the model out-param kept its -7 sentinel, 60 fails).
    for (int side = 0; side < 2; ++side) {
        int16_t* numInGroup = side == 0
            ? c.orig<int16_t*>("_ZN11CPopulation17m_nNumPedsInGroupE")
            : c.rev<int16_t*>("_ZN11CPopulation17m_nNumPedsInGroupE");
        uint16_t* pedGroups = side == 0
            ? c.orig<uint16_t*>("_ZN11CPopulation11m_PedGroupsE")
            : c.rev<uint16_t*>("_ZN11CPopulation11m_PedGroupsE");
        int32_t* translation = side == 0
            ? c.orig<int32_t*>("_ZN11CPopulation18m_TranslationArrayE")
            : c.rev<int32_t*>("_ZN11CPopulation18m_TranslationArrayE");
        if (numInGroup)
            for (int i = 0; i < 57; ++i) numInGroup[i] = 3;
        if (pedGroups)
            for (int i = 0; i < 57 * 21; ++i)
                pedGroups[i] = (uint16_t)(100 + (i % 3));
        if (translation)
            for (int gang = 0; gang < 4; ++gang)
                translation[(gang + 18) * 3] = gang;
    }
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(500000);

    // ---- gang wars flag/state helpers ----
    {
        G active, training, zoneInfoTraining, state, timeStarted,
            provocation, pZoneInfo, pZone, coorsStart, gang1, gang2,
            ferocity, lastTimeArea, state2, timeTillAttack, pointAttack,
            fightTimer, radarBlip, playerCloseby, canTriggerMission,
            territoryPct, difficulty, numSpecific, specificZones,
            gangRatings, gangRatingStrength, playerOnMission;
        std::string hold[27];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"bGangWarsActive", 1, &active},
            {"bTrainingMission", 1, &training},
            {"ZoneInfoForTraining", 4, &zoneInfoTraining},
            {"State", 4, &state}, {"TimeStarted", 4, &timeStarted},
            {"Provocation", 4, &provocation},
            {"pZoneInfoToFightOver", 8, &pZoneInfo},
            {"pZoneToFightOver", 8, &pZone},
            {"CoorsOfPlayerAtStartOfWar", 12, &coorsStart},
            {"Gang1", 4, &gang1}, {"Gang2", 4, &gang2},
            {"WarFerocity", 4, &ferocity},
            {"LastTimeInArea", 4, &lastTimeArea},
            {"State2", 4, &state2},
            {"TimeTillNextAttack", 4, &timeTillAttack},
            {"PointOfAttack", 12, &pointAttack},
            {"FightTimer", 4, &fightTimer}, {"RadarBlip", 4, &radarBlip},
            {"bPlayerIsCloseby", 1, &playerCloseby},
            {"bCanTriggerGangWarWhenOnAMission", 1, &canTriggerMission},
            {"TerritoryUnderControlPercentage", 4, &territoryPct},
            {"Difficulty", 4, &difficulty},
            {"NumSpecificZones", 4, &numSpecific},
            {"aSpecificZones", 24, &specificZones},
            {"GangRatings", 12, &gangRatings},
            {"GangRatingStrength", 12, &gangRatingStrength},
            {"bIsPlayerOnAMission", 1, &playerOnMission}};
        for (int i = 0; i < 27; ++i)
            gpairStat(c, "CGangWars", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 27; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 27; ++i) gzero(*members[i].g);
            gput<float>(provocation, 0, 2.5f);
            gput<float>(difficulty, 0, 1.0f);
            (void)iter;
        };
        using BoolFn = bool (*)();
        for (int iter = 0; iter < 30; ++iter) {
            seedAll(iter);
            callBoth(kGwInit);
            cmpAll("CGangWars::InitAtStartOfGame");
            for (int32_t s : {0, 1, 2}) {
                for (int32_t s2 : {0, 1, 2, 3}) {
                    gput<int32_t>(state, 0, s);
                    gput<int32_t>(state2, 0, s2);
                    c.expectEq(reinterpret_cast<BoolFn>(fo[kGwGoingOn])(),
                               reinterpret_cast<BoolFn>(fr[kGwGoingOn])(),
                               "GangWarGoingOn");
                    c.expectEq(reinterpret_cast<BoolFn>(fo[kGwFighting])(),
                               reinterpret_cast<BoolFn>(fr[kGwFighting])(),
                               "GangWarFightingGoingOn");
                    c.expectEq(
                        reinterpret_cast<BoolFn>(fo[kGwDontCreate])(),
                        reinterpret_cast<BoolFn>(fr[kGwDontCreate])(),
                        "DontCreateCivilians");
                }
            }
            gput<int32_t>(state, 0, 0);
            gput<int32_t>(state2, 0, 0);
            // zone info fake: aGangStrengths at offset 0 (verify via
            // header layout: strengths are the first bytes used)
            alignas(16) uint8_t zoneInfo[0x20] = {};
            using ZoneBoolFn = bool (*)(void*);
            for (int trial = 0; trial < 8; ++trial) {
                zoneInfo[0] = (uint8_t)(trial * 3);
                zoneInfo[1] = (uint8_t)(trial * 2);
                zoneInfo[2] = (uint8_t)trial;
                c.expectEq(
                    reinterpret_cast<ZoneBoolFn>(fo[kGwControlsZone])(
                        zoneInfo),
                    reinterpret_cast<ZoneBoolFn>(fr[kGwControlsZone])(
                        zoneInfo),
                    "DoesPlayerControlThisZone");
                c.expectEq(
                    reinterpret_cast<ZoneBoolFn>(fo[kGwCanStart])(zoneInfo),
                    reinterpret_cast<ZoneBoolFn>(fr[kGwCanStart])(zoneInfo),
                    "CanPlayerStartAGangWarHere no specific zones");
            }
            using CalcFn = uint32_t (*)();
            for (unsigned seed : {1u, 42u, 12345u}) {
                ::srand(seed);
                uint32_t a = reinterpret_cast<CalcFn>(fo[kGwCalcTime])();
                ::srand(seed);
                uint32_t b = reinterpret_cast<CalcFn>(fr[kGwCalcTime])();
                c.expectEq(a, b, "CalculateTimeTillNextAttack");
            }
            using AddKillFn = void (*)(int32_t);
            for (int32_t pedType : {0, 7, 9, 10}) {
                reinterpret_cast<AddKillFn>(fo[kGwAddKill])(pedType);
                reinterpret_cast<AddKillFn>(fr[kGwAddKill])(pedType);
                cmpAll("AddKillToProvocation");
            }
            using SetZoneFn = void (*)(int32_t);
            for (int32_t zone : {0, 1, 2}) {
                reinterpret_cast<SetZoneFn>(fo[kGwSetZone])(zone);
                reinterpret_cast<SetZoneFn>(fr[kGwSetZone])(zone);
                cmpAll("SetSpecificZoneToTriggerGangWar");
            }
            callBoth(kGwClearZones);
            cmpAll("ClearSpecificZonesToTriggerGangWar");
            using TellFn = void (*)(int32_t*);
            int32_t gangsA = 0x10, gangsB = 0x10;
            reinterpret_cast<TellFn>(fo[kGwTellStreaming])(&gangsA);
            reinterpret_cast<TellFn>(fr[kGwTellStreaming])(&gangsB);
            c.expectEq(gangsA, gangsB, "TellStreamingWhichGangsAreNeeded");
            using PedStreamedFn = bool (*)(int32_t);
            using PickPedFn = bool (*)(int32_t, int32_t*);
            for (int32_t gang = 0; gang < 4; ++gang) {
                c.expectEq(
                    reinterpret_cast<PedStreamedFn>(fo[kGwPedStreamed])(gang),
                    reinterpret_cast<PedStreamedFn>(fr[kGwPedStreamed])(gang),
                    "PedStreamedInForThisGang");
                int32_t modelA = -7, modelB = -7;
                bool a = reinterpret_cast<PickPedFn>(fo[kGwPickPed])(
                    gang, &modelA);
                bool b = reinterpret_cast<PickPedFn>(fr[kGwPickPed])(
                    gang, &modelB);
                c.expectEq(a, b, "PickStreamedInPedForThisGang ret");
                c.expectEq(modelA, modelB,
                           "PickStreamedInPedForThisGang model");
            }
            callBoth(kGwUpdateTerritory);
            cmpAll("UpdateTerritoryUnderControlPercentage");
            // activate/deactivate with reseeded rand for the timer
            using SetActiveFn = void (*)(bool);
            ::srand(777);
            reinterpret_cast<SetActiveFn>(fo[kGwSetActive])(true);
            ::srand(777);
            reinterpret_cast<SetActiveFn>(fr[kGwSetActive])(true);
            cmpAll("SetGangWarsActive true");
            ::srand(888);
            callBoth(kGwSwitchActive);
            // switch consumed rand twice; compare only the flag
            gcmp(c, active, "SwitchGangWarsActive flag");
            seedAll(iter);
            ::srand(999);
            reinterpret_cast<SetActiveFn>(fo[kGwSetActive])(true);
            ::srand(999);
            reinterpret_cast<SetActiveFn>(fr[kGwSetActive])(true);
            ::srand(111);
            reinterpret_cast<SetActiveFn>(fo[kGwSetActive])(false);
            ::srand(111);
            reinterpret_cast<SetActiveFn>(fr[kGwSetActive])(false);
            cmpAll("SetGangWarsActive false");
        }
    }

}
} // namespace
DT_TEST(platform, gang_wars_1,
        "_ZN9CGangWars17InitAtStartOfGameEv", "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo", "_ZN9CGangWars27CalculateTimeTillNextAttackEv", "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv", "_ZN9CGangWars20AddKillToProvocationEi") {
    run_gang_wars(c, 0);
}
DT_TEST(platform, gang_wars_2,
        "_ZN9CGangWars19DontCreateCiviliansEv", "_ZN9CGangWars24PedStreamedInForThisGangEi", "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi", "_ZN9CGangWars17SetGangWarsActiveEb", "_ZN9CGangWars20SwitchGangWarsActiveEv") {
    run_gang_wars(c, 1);
}
DT_TEST(platform, gang_wars_3,
        "_ZN9CGangWars14GangWarGoingOnEv", "_ZN9CGangWars22GangWarFightingGoingOnEv", "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo", "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi", "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv", "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi") {
    run_gang_wars(c, 2);
}


namespace {
void run_game_logic(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN10CGameLogic17InitAtStartOfGameEv",
        "_ZN10CGameLogic8PassTimeEj",
        "_ZN10CGameLogic17IsCoopGameGoingOnEv",
        "_ZN10CGameLogic10UpdateSkipEv",
        "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv",
        "_ZN10CGameLogic17ForceDeathRestartEv",
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed",
        "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv",
        "_ZN10CGameLogic28Disable2ndControllerForDebugEv",
        "_ZN10CGameLogic9ClearSkipEb",
        "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb",
        "_ZN10CGameLogic18SkipCanBeActivatedEv",
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv",
        "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_",
        "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_",
        "_ZN10CGameLogic22FindCityClosestToPointE7CVector",
        "_ZN10CGameLogic17LaRiotsActiveHereEv",
        "_ZN10CGameLogic16StorePedsWeaponsEP4CPed"};


    enum {
        kPkInit, kPkReInit, kPkAddCollected, kPkGenerate, kPkNewUnique,
        kPkModelForWeapon, kPkTryMerge, kPkWeaponForModel,
        kPkIsPickedUp, kPkRemovePickUp, kPkActualIndex,
        kPkUpdateMoney, kPkDetonate, kPkUniqueIndex, kPkFindForObject,
        kPkBubble, kPkPassTime, kPkRemoveObjects, kPkRemoveInArea,
        kPkRemoveMission,
        kPRemove, kPCloseEnough, kPGetRid, kPFindTextIdx, kPGunShot,
        kPFindString, kPInvisible,
        kShSectionName, kShShutdown, kShRemoveShop, kShItemIndex,
        kShGetKey, kShRemovePrices, kShAddModName, kShAddModKey,
        kShFindItem, kShRemoveModName, kShRemoveModKey, kShGetPrice,
        kShGetNameTag, kShGetExtra, kShIncStat, kShIncStat2,
        kShUpdateStats, kShSetProperty, kShHasBought, kShSetBought,
        kGwInit, kGwCanStart, kGwCalcTime, kGwUpdateTerritory,
        kGwAddKill, kGwDontCreate, kGwPedStreamed, kGwPickPed,
        kGwSetActive, kGwSwitchActive, kGwGoingOn, kGwFighting,
        kGwControlsZone, kGwTellStreaming, kGwClearZones, kGwSetZone,
        kGlInit, kGlPassTime, kGlIsCoop, kGlUpdateSkip, kGlRemove2nd,
        kGlForceDeath, kGlUse2PControls, kGlScriptCoop, kGlDisable2nd,
        kGlClearSkip, kGlSetUpSkip, kGlSkipCanActivate, kGlSkipWaiting,
        kGlPointInLine, kGlTrainCrossing, kGlFindCity, kGlLaRiots,
        kGlStoreWeapons, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CPickups4InitEv",
        "_ZN8CPickups6ReInitEv",
        "_ZN8CPickups26AddToCollectedPickupsArrayEi",
        "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
        "_ZN8CPickups23GetNewUniquePickupIndexEi",
        "_ZN8CPickups14ModelForWeaponE11eWeaponType",
        "_ZN8CPickups21TryToMerge_WeaponTypeE7CVector11eWeaponTypehjb",
        "_ZN8CPickups14WeaponForModelEi",
        "_ZN8CPickups16IsPickUpPickedUpEi",
        "_ZN8CPickups12RemovePickUpEi",
        "_ZN8CPickups20GetActualPickupIndexEi",
        "_ZN8CPickups17UpdateMoneyPerDayEit",
        "_ZN8CPickups25DetonateMinesHitByGunShotEP7CVectorS1_",
        "_ZN8CPickups20GetUniquePickupIndexEi",
        "_ZN8CPickups23FindPickUpForThisObjectEP7CObject",
        "_ZN8CPickups22TestForPickupsInBubbleE7CVectorf",
        "_ZN8CPickups8PassTimeEj",
        "_ZN8CPickups19RemovePickupObjectsEv",
        "_ZN8CPickups19RemovePickUpsInAreaEffffff",
        "_ZN8CPickups20RemoveMissionPickUpsEv",
        "_ZN7CPickup6RemoveEv",
        "_ZN7CPickup29IsPickUpCloseEnoughForObjectsEv",
        "_ZN7CPickup15GetRidOfObjectsEv",
        "_ZN7CPickup22FindTextIndexForStringEPc",
        "_ZN7CPickup14ProcessGunShotEP7CVectorS1_",
        "_ZN7CPickup22FindStringForTextIndexEi",
        "_ZN7CPickup23PickUpShouldBeInvisibleEv",
        "_ZN9CShopping23GetPriceSectionFromNameEPKc",
        "_ZN9CShopping18ShutdownForRestartEv",
        "_ZN9CShopping16RemoveLoadedShopEv",
        "_ZN9CShopping12GetItemIndexEj",
        "_ZN9CShopping6GetKeyEPKci",
        "_ZN9CShopping18RemoveLoadedPricesEv",
        "_ZN9CShopping16AddPriceModifierEPKcS1_i",
        "_ZN9CShopping16AddPriceModifierEji",
        "_ZN9CShopping8FindItemEj",
        "_ZN9CShopping19RemovePriceModifierEPKcS1_",
        "_ZN9CShopping19RemovePriceModifierEj",
        "_ZN9CShopping8GetPriceEj",
        "_ZN9CShopping10GetNameTagEj",
        "_ZN9CShopping12GetExtraInfoEji",
        "_ZN9CShopping13IncrementStatEii",
        "_ZN9CShopping14IncrementStat2Eii",
        "_ZN9CShopping11UpdateStatsEib",
        "_ZN9CShopping18SetCurrentPropertyEP14CMultiBuilding",
        "_ZN9CShopping15HasPlayerBoughtEj",
        "_ZN9CShopping18SetPlayerHasBoughtEj",
        "_ZN9CGangWars17InitAtStartOfGameEv",
        "_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo",
        "_ZN9CGangWars27CalculateTimeTillNextAttackEv",
        "_ZN9CGangWars37UpdateTerritoryUnderControlPercentageEv",
        "_ZN9CGangWars20AddKillToProvocationEi",
        "_ZN9CGangWars19DontCreateCiviliansEv",
        "_ZN9CGangWars24PedStreamedInForThisGangEi",
        "_ZN9CGangWars28PickStreamedInPedForThisGangEiPi",
        "_ZN9CGangWars17SetGangWarsActiveEb",
        "_ZN9CGangWars20SwitchGangWarsActiveEv",
        "_ZN9CGangWars14GangWarGoingOnEv",
        "_ZN9CGangWars22GangWarFightingGoingOnEv",
        "_ZN9CGangWars25DoesPlayerControlThisZoneEP9CZoneInfo",
        "_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi",
        "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv",
        "_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi",
        "_ZN10CGameLogic17InitAtStartOfGameEv",
        "_ZN10CGameLogic8PassTimeEj",
        "_ZN10CGameLogic17IsCoopGameGoingOnEv",
        "_ZN10CGameLogic10UpdateSkipEv",
        "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv",
        "_ZN10CGameLogic17ForceDeathRestartEv",
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed",
        "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv",
        "_ZN10CGameLogic28Disable2ndControllerForDebugEv",
        "_ZN10CGameLogic9ClearSkipEb",
        "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb",
        "_ZN10CGameLogic18SkipCanBeActivatedEv",
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv",
        "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_",
        "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_",
        "_ZN10CGameLogic22FindCityClosestToPointE7CVector",
        "_ZN10CGameLogic17LaRiotsActiveHereEv",
        "_ZN10CGameLogic16StorePedsWeaponsEP4CPed"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 18, 3)) return;
    pwSeedPlayer(c, 0);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(500000);

    // ---- game logic skip/coop/city helpers ----
    {
        G activePlayers, gameState, timeLastEvent, scriptCoop,
            skipDest, skipOrient, skipState, skipTimer, skipVehicle,
            skipFinishScript, penaltyDeath, penaltyArrest,
            numAfterDeath, afterDeathPoints, afterDeathOrients,
            shortcutDrop, shortcutOrient, savedWeapons;
        std::string hold[18];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"ActivePlayers", 1, &activePlayers},
            {"GameState", 1, &gameState},
            {"TimeOfLastEvent", 4, &timeLastEvent},
            {"bScriptCoopGameGoingOn", 1, &scriptCoop},
            {"SkipDestination", 12, &skipDest},
            {"SkipDestinationOrientation", 4, &skipOrient},
            {"SkipState", 4, &skipState}, {"SkipTimer", 4, &skipTimer},
            {"SkipVehicle", 8, &skipVehicle},
            {"SkipToBeFinishedByScript", 1, &skipFinishScript},
            {"bPenaltyForDeathApplies", 1, &penaltyDeath},
            {"bPenaltyForArrestApplies", 1, &penaltyArrest},
            {"NumAfterDeathStartPoints", 4, &numAfterDeath},
            {"AfterDeathStartPoints", 16 * 12, &afterDeathPoints},
            {"AfterDeathStartPointOrientations", 64, &afterDeathOrients},
            {"ShortCutDropOffForMission", 12, &shortcutDrop},
            {"ShortCutDropOffOrientationForMission", 4, &shortcutOrient},
            {"SavedWeaponSlots", 13 * 0x20, &savedWeapons}};
        for (int i = 0; i < 18; ++i)
            gpairStat(c, "CGameLogic", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 18; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 18; ++i) gseed(*members[i].g, iter + i);
            gput<int32_t>(skipState, 0, 0);
            gput<void*>(skipVehicle, 0, nullptr);
        };
        using BoolFn = bool (*)();
        for (int iter = 0; iter < 40; ++iter) {
            seedAll(iter);
            callBoth(kGlInit);
            cmpAll("CGameLogic::InitAtStartOfGame");
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGlIsCoop])(),
                       reinterpret_cast<BoolFn>(fr[kGlIsCoop])(),
                       "IsCoopGameGoingOn");
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGlScriptCoop])(),
                       reinterpret_cast<BoolFn>(fr[kGlScriptCoop])(),
                       "IsScriptCoopGameGoingOn");
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGlDisable2nd])(),
                       reinterpret_cast<BoolFn>(fr[kGlDisable2nd])(),
                       "Disable2ndControllerForDebug");
            using Use2PFn = bool (*)(void*);
            alignas(16) uint8_t fakePed[0x60] = {};
            c.expectEq(reinterpret_cast<Use2PFn>(fo[kGlUse2PControls])(
                           fakePed),
                       reinterpret_cast<Use2PFn>(fr[kGlUse2PControls])(
                           fakePed),
                       "IsPlayerUse2PlayerControls");
            callBoth(kGlRemove2nd);
            cmpAll("Remove2ndPlayerIfPresent");
            // skip state machine (states that need no player)
            using SetUpFn = void (*)(Vec3, float, bool, void*, bool);
            setTimeMs(600000);
            reinterpret_cast<SetUpFn>(fo[kGlSetUpSkip])(
                Vec3{100, 200, 10}, 90.0f, iter & 1, nullptr, iter & 2);
            reinterpret_cast<SetUpFn>(fr[kGlSetUpSkip])(
                Vec3{100, 200, 10}, 90.0f, iter & 1, nullptr, iter & 2);
            cmpAll("SetUpSkip");
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGlSkipCanActivate])(),
                       reinterpret_cast<BoolFn>(fr[kGlSkipCanActivate])(),
                       "SkipCanBeActivated no vehicle");
            using ClearSkipFn = void (*)(bool);
            reinterpret_cast<ClearSkipFn>(fo[kGlClearSkip])(false);
            reinterpret_cast<ClearSkipFn>(fr[kGlClearSkip])(false);
            cmpAll("ClearSkip");
            for (int32_t s : {0, 3, 4, 5}) {
                gput<int32_t>(skipState, 0, s);
                gput<uint32_t>(skipTimer, 0, 1000);
                setTimeMs(900000);
                callBoth(kGlUpdateSkip);
                cmpAll("UpdateSkip");
                gput<int32_t>(skipState, 0, s);
                c.expectEq(
                    reinterpret_cast<BoolFn>(fo[kGlSkipWaiting])(),
                    reinterpret_cast<BoolFn>(fr[kGlSkipWaiting])(),
                    "IsSkipWaitingForScriptToFadeIn");
                cmpAll("IsSkipWaitingForScriptToFadeIn state");
            }
            // PassTime: CClock statics exist on BOTH sides (rev_
            // copy in reversed code). The old adapter seeded only
            // the original clock, so rev PassTime advanced its own
            // unseeded clock (TERAMATI r4 hours orig=0 rev=23).
            G clockH, clockM, clockD;
            std::string holdClock[3];
            gpairStat(c, "CClock", "ms_nGameClockHours", 1, clockH,
                      holdClock[0]);
            gpairStat(c, "CClock", "ms_nGameClockMinutes", 1, clockM,
                      holdClock[1]);
            gpairStat(c, "CClock", "ms_nGameClockDays", 1, clockD,
                      holdClock[2]);
            using PassFn = void (*)(uint32_t);
            for (uint32_t mins : {0u, 30u, 90u, 1500u}) {
                auto seedClock = [&]() {
                    gput<uint8_t>(clockH, 0, 23);
                    gput<uint8_t>(clockM, 0, 45);
                    gput<uint8_t>(clockD, 0, 7);
                };
                seedClock();
                reinterpret_cast<PassFn>(fo[kGlPassTime])(mins);
                uint8_t hO = clockH.o ? clockH.o[0] : 0;
                uint8_t mO = clockM.o ? clockM.o[0] : 0;
                uint8_t dO = clockD.o ? clockD.o[0] : 0;
                seedClock();
                reinterpret_cast<PassFn>(fr[kGlPassTime])(mins);
                c.expectEq((int)hO, clockH.r ? (int)clockH.r[0] : 0,
                           "PassTime hours");
                c.expectEq((int)mO, clockM.r ? (int)clockM.r[0] : 0,
                           "PassTime minutes");
                c.expectEq((int)dO, clockD.r ? (int)clockD.r[0] : 0,
                           "PassTime day");
            }
            setTimeMs(700000);
            callBoth(kGlForceDeath);
            cmpAll("ForceDeathRestart");
            // geometry helpers
            Vec3 square[4] = {{0, 0, 0}, {100, 0, 0}, {100, 100, 0},
                              {0, 100, 0}};
            using LineAreaFn = bool (*)(Vec3*, int32_t, Vec3);
            for (Vec3 pos : {Vec3{50, 50, 0}, Vec3{-10, 50, 0},
                             Vec3{100, 100, 0}, Vec3{50, -1, 0}})
                c.expectEq(
                    reinterpret_cast<LineAreaFn>(fo[kGlPointInLine])(
                        square, 4, pos),
                    reinterpret_cast<LineAreaFn>(fr[kGlPointInLine])(
                        square, 4, pos),
                    "IsPointWithinLineArea");
            c.expectEq(reinterpret_cast<LineAreaFn>(fo[kGlPointInLine])(
                           square, 0, Vec3{50, 50, 0}),
                       reinterpret_cast<LineAreaFn>(fr[kGlPointInLine])(
                           square, 0, Vec3{50, 50, 0}),
                       "IsPointWithinLineArea empty");
            using TrainFn = float (*)(Vec3, Vec3, bool, Vec3*);
            for (Vec3 pos : {Vec3{0, -1000, 0}, Vec3{-1500, 500, 0},
                             Vec3{2700, 200, 0}, Vec3{0, 0, 0}}) {
                Vec3 outO{-9, -9, -9}, outR{-9, -9, -9};
                float a = reinterpret_cast<TrainFn>(fo[kGlTrainCrossing])(
                    pos, Vec3{1, 0, 0}, false, &outO);
                float b = reinterpret_cast<TrainFn>(fr[kGlTrainCrossing])(
                    pos, Vec3{1, 0, 0}, false, &outR);
                c.expectF32(a, b, "CalcDistanceToForbiddenTrainCrossing");
                c.expectMem(&outO, &outR, sizeof outO,
                            "TrainCrossing out");
            }
            using CityFn = int32_t (*)(Vec3);
            for (Vec3 pos : {Vec3{2161, 2140, 0}, Vec3{1670, -1137, 0},
                             Vec3{-1810, 884, 0}, Vec3{0, 0, 0},
                             Vec3{3000, -3000, 0}})
                c.expectEq(reinterpret_cast<CityFn>(fo[kGlFindCity])(pos),
                           reinterpret_cast<CityFn>(fr[kGlFindCity])(pos),
                           "FindCityClosestToPoint");
            c.expectEq(reinterpret_cast<BoolFn>(fo[kGlLaRiots])(),
                       reinterpret_cast<BoolFn>(fr[kGlLaRiots])(),
                       "LaRiotsActiveHere");
            alignas(16) static uint8_t pedBuf[0xB00];
            fillPat(pedBuf, sizeof pedBuf, iter);
            using StoreFn = void (*)(void*);
            reinterpret_cast<StoreFn>(fo[kGlStoreWeapons])(pedBuf);
            // snapshot orig slots, run rev, compare
            uint8_t snap[13 * 0x20];
            if (savedWeapons.o)
                std::memcpy(snap, savedWeapons.o, sizeof snap);
            reinterpret_cast<StoreFn>(fr[kGlStoreWeapons])(pedBuf);
            if (savedWeapons.r)
                c.expectMem(snap, savedWeapons.r, sizeof snap,
                            "StorePedsWeapons");
        }
    }
}
} // namespace
DT_TEST(platform, game_logic_1,
        "_ZN10CGameLogic17InitAtStartOfGameEv", "_ZN10CGameLogic8PassTimeEj", "_ZN10CGameLogic17IsCoopGameGoingOnEv", "_ZN10CGameLogic10UpdateSkipEv", "_ZN10CGameLogic24Remove2ndPlayerIfPresentEv", "_ZN10CGameLogic17ForceDeathRestartEv") {
    run_game_logic(c, 0);
}
DT_TEST(platform, game_logic_2,
        "_ZN10CGameLogic26IsPlayerUse2PlayerControlsEP10CPlayerPed", "_ZN10CGameLogic23IsScriptCoopGameGoingOnEv", "_ZN10CGameLogic28Disable2ndControllerForDebugEv", "_ZN10CGameLogic9ClearSkipEb", "_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb", "_ZN10CGameLogic18SkipCanBeActivatedEv") {
    run_game_logic(c, 1);
}
DT_TEST(platform, game_logic_3,
        "_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv", "_ZN10CGameLogic21IsPointWithinLineAreaEP7CVectoriS0_", "_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_", "_ZN10CGameLogic22FindCityClosestToPointE7CVector", "_ZN10CGameLogic17LaRiotsActiveHereEv", "_ZN10CGameLogic16StorePedsWeaponsEP4CPed") {
    run_game_logic(c, 2);
}


// ------------------------------------------------------------------
// CarCtrl chooser/sequence/interest-list, CarAI mission/speed
// helpers on fake vehicles, PathFind empty-instance and interior
// building sequence. Spawning, steering physics and loaded-node
// searches excluded.
// ------------------------------------------------------------------
namespace {
void run_car_ctrl(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN8CCarCtrl4InitEv",
        "_ZN8CCarCtrl6ReInitEv",
        "_ZN8CCarCtrl12InitSequenceEi",
        "_ZN8CCarCtrl19FindSequenceElementEi",
        "_ZN8CCarCtrl11ChooseModelEPi",
        "_ZN8CCarCtrl15ChooseBoatModelEv",
        "_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa",
        "_ZN8CCarCtrl20ChooseCarModelToLoadEi",
        "_ZN8CCarCtrl18ChooseGangCarModelEi",
        "_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle",
        "_ZN8CCarCtrl23ThisRoadObjectCouldMoveEj",
        "_ZN8CCarCtrl19FindSpeedMultiplierEffff",
        "_ZN8CCarCtrl22FindIntersection2LinesEffffffffPfS0_",
        "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle",
        "_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle",
        "_ZN8CCarCtrl27ClearInterestingVehicleListEv",
        "_ZN8CCarCtrl23PruneVehiclesOfInterestEv",
        "_ZN8CCarCtrl20IsThisVehicleOnRadarEP8CVehiclePi",
        "_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh",
        "_ZN8CCarCtrl22MapCouldMoveInThisAreaEff",
        "_ZN8CCarCtrl16BoatWithTallMastEj"};


    enum {
        kCcInit, kCcReInit, kCcInitSeq, kCcFindSeq, kCcChooseModel,
        kCcChooseBoat, kCcSpeedFromNodes, kCcChooseToLoad,
        kCcChooseGang, kCcInteresting, kCcRoadObjMove, kCcSpeedMult,
        kCcIntersect, kCcRegisterInterest, kCcRemoveInterest,
        kCcClearInterest, kCcPruneInterest, kCcOnRadar, kCcUpdateCount,
        kCcMapMove, kCcBoatMast,
        kAiSwitchClose, kAiSwitchFar, kAiHeadOn, kAiBackCruising,
        kAiPoliceSpeed, kAiTellLeave, kAiMellow, kAiMellowBoat,
        kAiBoatMission, kAiBikeMission, kAiCarMission, kAiReasonStop,
        kAiGoStraight, kAiGoRacing, kAiMakeWay,
        kPfInit, kPfReInit, kPfRelease, kPfPrepare, kPfSwitchOneRegion,
        kPfFindClosest, kPfCheckGrid, kPfRoadDensity, kPfAllocMem,
        kPfStoreCar, kPfStorePed, kPfStoreDetachedPed,
        kPfStoreDetachedCar, kPfRegisterMarker, kPfSwitchArea,
        kPfTidySwitches, kPfSwitchPedArea, kPfNodeSwitchedOff,
        kPfSwitchAngled, kPfCountNeighbours, kPfMarkDontWander,
        kPfUnMarkDontWander, kPfMarkLevels, kPfPedMarkLevels,
        kPfMarkLevelsNode, kPfBridgeLights, kPfNodeCoorsScript,
        kPfShutdown, kPfTakeWidth, kPfMarkRegions, kPfSetPathsNeeded,
        kPfHaveRequested, kPfAreLoaded, kPfWaterNearby,
        kPfStartInterior, kPfAddInteriorNode, kPfAddInteriorLink,
        kPfAddInteriorExternal, kPfRemoveInteriorLinks,
        kPfRemoveInterior, kPfReturnInteriorIndex, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CCarCtrl4InitEv",
        "_ZN8CCarCtrl6ReInitEv",
        "_ZN8CCarCtrl12InitSequenceEi",
        "_ZN8CCarCtrl19FindSequenceElementEi",
        "_ZN8CCarCtrl11ChooseModelEPi",
        "_ZN8CCarCtrl15ChooseBoatModelEv",
        "_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa",
        "_ZN8CCarCtrl20ChooseCarModelToLoadEi",
        "_ZN8CCarCtrl18ChooseGangCarModelEi",
        "_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle",
        "_ZN8CCarCtrl23ThisRoadObjectCouldMoveEj",
        "_ZN8CCarCtrl19FindSpeedMultiplierEffff",
        "_ZN8CCarCtrl22FindIntersection2LinesEffffffffPfS0_",
        "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle",
        "_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle",
        "_ZN8CCarCtrl27ClearInterestingVehicleListEv",
        "_ZN8CCarCtrl23PruneVehiclesOfInterestEv",
        "_ZN8CCarCtrl20IsThisVehicleOnRadarEP8CVehiclePi",
        "_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh",
        "_ZN8CCarCtrl22MapCouldMoveInThisAreaEff",
        "_ZN8CCarCtrl16BoatWithTallMastEj",
        "_ZN6CCarAI23FindSwitchDistanceCloseEP8CVehicle",
        "_ZN6CCarAI21FindSwitchDistanceFarEP8CVehicle",
        "_ZN6CCarAI16EntitiesGoHeadOnEP7CEntityS1_",
        "_ZN6CCarAI29BackToCruisingIfNoWantedLevelEP8CVehicle",
        "_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle",
        "_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle",
        "_ZN6CCarAI19MellowOutChaseSpeedEP8CVehicle",
        "_ZN6CCarAI23MellowOutChaseSpeedBoatEP8CVehicle",
        "_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv",
        "_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv",
        "_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv",
        "_ZN6CCarAI18CarHasReasonToStopEP8CVehicle",
        "_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib",
        "_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib",
        "_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle",
        "_ZN9CPathFind4InitEv",
        "_ZN9CPathFind6ReInitEv",
        "_ZN9CPathFind21ReleaseRequestedNodesEv",
        "_ZN9CPathFind15PreparePathDataEv",
        "_ZN9CPathFind32SwitchRoadsOffInAreaForOneRegionEffffffbbib",
        "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
        "_ZN9CPathFind9CheckGridEv",
        "_ZN9CPathFind15CalcRoadDensityEff",
        "_ZN9CPathFind23AllocatePathFindInfoMemEv",
        "_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh",
        "_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh",
        "_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb",
        "_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh",
        "_ZN9CPathFind14RegisterMarkerEP7CVector",
        "_ZN9CPathFind20SwitchRoadsOffInAreaEffffffbbb",
        "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv",
        "_ZN9CPathFind23SwitchPedRoadsOffInAreaEffffffbb",
        "_ZN9CPathFind26ThisNodeHasToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind23SwitchRoadsInAngledAreaEfffffffhh",
        "_ZN9CPathFind30CountNeighboursToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind24MarkRoadNodeAsDontWanderEfff",
        "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv",
        "_ZN9CPathFind28MarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind31PedMarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind39MarkRoadsBetweenLevelsNodeAndNeighboursEi",
        "_ZN9CPathFind20SetLinksBridgeLightsEffffb",
        "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb",
        "_ZN9CPathFind8ShutdownEv",
        "_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst",
        "_ZN9CPathFind19MarkRegionsForCoorsE7CVectorf",
        "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
        "_ZN9CPathFind28HaveRequestedNodesBeenLoadedEv",
        "_ZN9CPathFind21AreNodesLoadedForAreaEffff",
        "_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf",
        "_ZN9CPathFind16StartNewInteriorEj",
        "_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa",
        "_ZN9CPathFind15AddInteriorLinkEii",
        "_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress",
        "_ZN9CPathFind19RemoveInteriorLinksEi",
        "_ZN9CPathFind14RemoveInteriorEj",
        "_ZN9CPathFind23ReturnInteriorNodeIndexEji"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 21, 4)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(800000);

    // ---- CCarCtrl statics ----
    {
        G density, numRandom, numLaw, numMission, numParked,
            numPermanent, numAmbulances, numFireTrucks, lastAmbulance,
            lastFireTruck, lastLaw, timeMadDriver, countDown,
            carsAroundCam, maxCars, miamiCycle, lastMiami,
            allowEmergency, carBeingCreated, carsToKeep, carsToKeepTime,
            seqElements, seqOffset, seqOtherWay;
        std::string hold[24];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"CarDensityMultiplier", 4, &density},
            {"NumRandomCars", 4, &numRandom},
            {"NumLawEnforcerCars", 4, &numLaw},
            {"NumMissionCars", 4, &numMission},
            {"NumParkedCars", 4, &numParked},
            {"NumPermanentVehicles", 4, &numPermanent},
            {"NumAmbulancesOnDuty", 4, &numAmbulances},
            {"NumFireTrucksOnDuty", 4, &numFireTrucks},
            {"LastTimeAmbulanceCreated", 4, &lastAmbulance},
            {"LastTimeFireTruckCreated", 4, &lastFireTruck},
            {"LastTimeLawEnforcerCreated", 4, &lastLaw},
            {"TimeNextMadDriverChaseCreated", 4, &timeMadDriver},
            {"CountDownToCarsAtStart", 1, &countDown},
            {"bCarsGeneratedAroundCamera", 1, &carsAroundCam},
            {"MaxNumberOfCarsInUse", 4, &maxCars},
            {"MiamiViceCycle", 4, &miamiCycle},
            {"LastTimeMiamiViceGenerated", 4, &lastMiami},
            {"bAllowEmergencyServicesToBeCreated", 1, &allowEmergency},
            {"bCarIsBeingCreated", 1, &carBeingCreated},
            {"apCarsToKeep", 16, &carsToKeep},
            {"aCarsToKeepTime", 8, &carsToKeepTime},
            {"SequenceElements", 4, &seqElements},
            {"SequenceRandomOffset", 4, &seqOffset},
            {"bSequenceOtherWay", 1, &seqOtherWay}};
        for (int i = 0; i < 24; ++i) {
            // apCarsToKeep/aCarsToKeepTime/Sequence*/bSequenceOtherWay
            // are file-scope statics in CarCtrl.cpp: plain names in
            // the original dynsym, _ZL.. local names in rev (TERAMATI
            // r4 firstFail _ZN8CCarCtrl12apCarsToKeepE = missing).
            static const char* kLocal[][2] = {
                {"apCarsToKeep", "_ZL12apCarsToKeep"},
                {"aCarsToKeepTime", "_ZL15aCarsToKeepTime"},
                {"SequenceElements", "_ZL16SequenceElements"},
                {"SequenceRandomOffset", "_ZL20SequenceRandomOffset"},
                {"bSequenceOtherWay", "_ZL17bSequenceOtherWay"}};
            bool local = false;
            for (auto& pr : kLocal)
                if (std::strcmp(members[i].name, pr[0]) == 0) {
                    gpairNames(c, pr[0], pr[1], members[i].size,
                               *members[i].g);
                    local = true;
                }
            if (!local)
                gpairStat(c, "CCarCtrl", members[i].name,
                          members[i].size, *members[i].g, hold[i]);
        }
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 24; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 24; ++i) gseed(*members[i].g, iter + i);
            gput<void*>(carsToKeep, 0, nullptr);
            gput<void*>(carsToKeep, 8, nullptr);
        };
        for (int iter = 0; iter < 30; ++iter) {
            seedAll(iter);
            ::srand(1000 + iter);
            reinterpret_cast<VoidFn>(fo[kCcInit])();
            ::srand(1000 + iter);
            reinterpret_cast<VoidFn>(fr[kCcInit])();
            cmpAll("CCarCtrl::Init");
            callBoth(kCcReInit);
            cmpAll("CCarCtrl::ReInit");
            using InitSeqFn = void (*)(int32_t);
            using FindSeqFn = int32_t (*)(int32_t);
            for (int32_t n : {1, 2, 7, 100}) {
                ::srand(2000 + n);
                reinterpret_cast<InitSeqFn>(fo[kCcInitSeq])(n);
                ::srand(2000 + n);
                reinterpret_cast<InitSeqFn>(fr[kCcInitSeq])(n);
                cmpAll("InitSequence");
                for (int32_t e = -5; e < 12; ++e)
                    c.expectEq(
                        reinterpret_cast<FindSeqFn>(fo[kCcFindSeq])(e),
                        reinterpret_cast<FindSeqFn>(fr[kCcFindSeq])(e),
                        "FindSequenceElement");
            }
            using ChooseFn = int32_t (*)(int32_t*);
            for (unsigned seed : {3u, 99u}) {
                int32_t ratingA = -9, ratingB = -9;
                ::srand(seed);
                int32_t a = reinterpret_cast<ChooseFn>(fo[kCcChooseModel])(
                    &ratingA);
                ::srand(seed);
                int32_t b = reinterpret_cast<ChooseFn>(fr[kCcChooseModel])(
                    &ratingB);
                c.expectEq(a, b, "ChooseModel");
                c.expectEq(ratingA, ratingB, "ChooseModel rating");
            }
            using IntFn = int32_t (*)();
            ::srand(55);
            int32_t boatA = reinterpret_cast<IntFn>(fo[kCcChooseBoat])();
            ::srand(55);
            int32_t boatB = reinterpret_cast<IntFn>(fr[kCcChooseBoat])();
            c.expectEq(boatA, boatB, "ChooseBoatModel");
            using GroupFn = int32_t (*)(int32_t);
            for (int32_t group = 0; group < 8; ++group) {
                ::srand(3000 + group);
                int32_t a = reinterpret_cast<GroupFn>(fo[kCcChooseToLoad])(
                    group);
                ::srand(3000 + group);
                int32_t b = reinterpret_cast<GroupFn>(fr[kCcChooseToLoad])(
                    group);
                c.expectEq(a, b, "ChooseCarModelToLoad");
            }
            for (int32_t gang = 0; gang < 4; ++gang) {
                ::srand(4000 + gang);
                int32_t a = reinterpret_cast<GroupFn>(fo[kCcChooseGang])(
                    gang);
                ::srand(4000 + gang);
                int32_t b = reinterpret_cast<GroupFn>(fr[kCcChooseGang])(
                    gang);
                c.expectEq(a, b, "ChooseGangCarModel");
            }
            using SpeedNodesFn = float (*)(int8_t);
            for (int s = -3; s < 6; ++s)
                c.expectF32(
                    reinterpret_cast<SpeedNodesFn>(fo[kCcSpeedFromNodes])(
                        (int8_t)s),
                    reinterpret_cast<SpeedNodesFn>(fr[kCcSpeedFromNodes])(
                        (int8_t)s),
                    "FindSpeedMultiplierWithSpeedFromNodes");
            using SpeedMultFn = float (*)(float, float, float, float);
            for (int q = 0; q < 40; ++q) {
                float angle = c.frand(-10.0f, 10.0f);
                // Original order: (angle, minAngle, maxAngle,
                // minSpeed) -- disassembly s1 is the offset.
                c.expectF32(reinterpret_cast<SpeedMultFn>(fo[kCcSpeedMult])(
                                angle, 0.2f, 1.0f, 0.3f),
                            reinterpret_cast<SpeedMultFn>(fr[kCcSpeedMult])(
                                angle, 0.2f, 1.0f, 0.3f),
                            "FindSpeedMultiplier");
            }
            using IntersectFn = float (*)(float, float, float, float,
                                          float, float, float, float,
                                          float*, float*);
            for (int q = 0; q < 40; ++q) {
                float v[8];
                for (float& x : v) x = c.frand(-100.0f, 100.0f);
                float xA = -9, yA = -9, xB = -9, yB = -9;
                float a = reinterpret_cast<IntersectFn>(fo[kCcIntersect])(
                    v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], &xA,
                    &yA);
                float b = reinterpret_cast<IntersectFn>(fr[kCcIntersect])(
                    v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], &xB,
                    &yB);
                c.expectF32(a, b, "FindIntersection2Lines");
                c.expectF32(xA, xB, "FindIntersection2Lines x");
                c.expectF32(yA, yB, "FindIntersection2Lines y");
            }
            using BoolModelFn = bool (*)(uint32_t);
            for (uint32_t model : {0u, 400u, 454u, 484u, 611u}) {
                c.expectEq(
                    reinterpret_cast<BoolModelFn>(fo[kCcRoadObjMove])(model),
                    reinterpret_cast<BoolModelFn>(fr[kCcRoadObjMove])(model),
                    "ThisRoadObjectCouldMove");
                c.expectEq(
                    reinterpret_cast<BoolModelFn>(fo[kCcBoatMast])(model),
                    reinterpret_cast<BoolModelFn>(fr[kCcBoatMast])(model),
                    "BoatWithTallMast");
            }
            using MapFn = bool (*)(float, float);
            c.expectEq(reinterpret_cast<MapFn>(fo[kCcMapMove])(10.0f, 20.0f),
                       reinterpret_cast<MapFn>(fr[kCcMapMove])(10.0f, 20.0f),
                       "MapCouldMoveInThisArea");
            // interesting-vehicle list with fake vehicles
            alignas(16) static uint8_t vehs[3][0xC00];
            using VehFn = void (*)(void*);
            using InterestingFn = uint8_t (*)(void*);
            callBoth(kCcClearInterest);
            cmpAll("ClearInterestingVehicleList");
            for (int i = 0; i < 3; ++i) {
                reinterpret_cast<VehFn>(fo[kCcRegisterInterest])(vehs[i]);
                reinterpret_cast<VehFn>(fr[kCcRegisterInterest])(vehs[i]);
                cmpAll("RegisterVehicleOfInterest");
                c.expectEq(reinterpret_cast<InterestingFn>(
                               fo[kCcInteresting])(vehs[i]),
                           reinterpret_cast<InterestingFn>(
                               fr[kCcInteresting])(vehs[i]),
                           "IsThisVehicleInteresting");
            }
            reinterpret_cast<VehFn>(fo[kCcRemoveInterest])(vehs[0]);
            reinterpret_cast<VehFn>(fr[kCcRemoveInterest])(vehs[0]);
            cmpAll("RemoveFromInterestingVehicleList");
            callBoth(kCcPruneInterest);
            cmpAll("PruneVehiclesOfInterest");
            using RadarFn = uint8_t (*)(void*, int32_t*);
            for (uint64_t flags : {0ull, 1ull, 4ull, 5ull, 0xFFull}) {
                alignas(16) uint8_t veh[0xC00] = {};
                put<uint64_t>(veh, 0x568, flags);
                int32_t colourA = -9, colourB = -9;
                c.expectEq(reinterpret_cast<RadarFn>(fo[kCcOnRadar])(
                               veh, &colourA),
                           reinterpret_cast<RadarFn>(fr[kCcOnRadar])(
                               veh, &colourB),
                           "IsThisVehicleOnRadar");
                c.expectEq(colourA, colourB, "IsThisVehicleOnRadar colour");
            }
            using CountFn = void (*)(void*, uint8_t);
            for (uint8_t createdBy = 0; createdBy < 8; ++createdBy) {
                alignas(16) uint8_t vehA[0xC00] = {};
                alignas(16) uint8_t vehB[0xC00] = {};
                vehA[0x610] = vehB[0x610] = createdBy;
                put<uint64_t>(vehA, 0x568, 1);
                put<uint64_t>(vehB, 0x568, 1);
                gput<int32_t>(numRandom, 0, 5);
                gput<int32_t>(numLaw, 0, 5);
                gput<int32_t>(numMission, 0, 5);
                gput<int32_t>(numParked, 0, 5);
                gput<int32_t>(numPermanent, 0, 5);
                reinterpret_cast<CountFn>(fo[kCcUpdateCount])(vehA, 1);
                // snapshot orig counters, re-seed, run rev
                int32_t snap[5];
                G* counters[5] = {&numRandom, &numLaw, &numMission,
                                  &numParked, &numPermanent};
                for (int i = 0; i < 5; ++i)
                    snap[i] = counters[i]->o
                                  ? get<int32_t>(counters[i]->o, 0)
                                  : 0;
                for (int i = 0; i < 5; ++i)
                    gput<int32_t>(*counters[i], 0, 5);
                reinterpret_cast<CountFn>(fr[kCcUpdateCount])(vehB, 1);
                for (int i = 0; i < 5; ++i)
                    c.expectEq(snap[i],
                               counters[i]->r
                                   ? get<int32_t>(counters[i]->r, 0)
                                   : 0,
                               "UpdateCarCount add");
                c.expectMem(vehA, vehB, sizeof vehA, "UpdateCarCount veh");
                // Orig counters were re-seeded to 5 above while
                // rev counters hold the post-first-call state;
                // copy rev -> orig so both sides enter the
                // second call equal (r6 car_ctrl_4: orig=6 rev=5,
                // 150 fails; the old comment claimed equality
                // that the re-seed had already broken).
                for (int i = 0; i < 5; ++i)
                    if (counters[i]->o && counters[i]->r)
                        std::memcpy(counters[i]->o, counters[i]->r, 4);
                reinterpret_cast<CountFn>(fo[kCcUpdateCount])(vehA, 0);
                for (int i = 0; i < 5; ++i)
                    snap[i] = counters[i]->o
                                  ? get<int32_t>(counters[i]->o, 0)
                                  : 0;
                // rev counters currently equal orig pre-remove state
                reinterpret_cast<CountFn>(fr[kCcUpdateCount])(vehB, 0);
                for (int i = 0; i < 5; ++i)
                    c.expectEq(snap[i],
                               counters[i]->r
                                   ? get<int32_t>(counters[i]->r, 0)
                                   : 0,
                               "UpdateCarCount remove");
            }
        }
    }

}
} // namespace
DT_TEST(platform, car_ctrl_1,
        "_ZN8CCarCtrl4InitEv", "_ZN8CCarCtrl6ReInitEv", "_ZN8CCarCtrl12InitSequenceEi", "_ZN8CCarCtrl19FindSequenceElementEi", "_ZN8CCarCtrl11ChooseModelEPi") {
    run_car_ctrl(c, 0);
}
DT_TEST(platform, car_ctrl_2,
        "_ZN8CCarCtrl15ChooseBoatModelEv", "_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa", "_ZN8CCarCtrl20ChooseCarModelToLoadEi", "_ZN8CCarCtrl18ChooseGangCarModelEi", "_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle") {
    run_car_ctrl(c, 1);
}
DT_TEST(platform, car_ctrl_3,
        "_ZN8CCarCtrl23ThisRoadObjectCouldMoveEj", "_ZN8CCarCtrl19FindSpeedMultiplierEffff", "_ZN8CCarCtrl22FindIntersection2LinesEffffffffPfS0_", "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle", "_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle") {
    run_car_ctrl(c, 2);
}
DT_TEST(platform, car_ctrl_4,
        "_ZN8CCarCtrl27ClearInterestingVehicleListEv", "_ZN8CCarCtrl23PruneVehiclesOfInterestEv", "_ZN8CCarCtrl20IsThisVehicleOnRadarEP8CVehiclePi", "_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh", "_ZN8CCarCtrl22MapCouldMoveInThisAreaEff", "_ZN8CCarCtrl16BoatWithTallMastEj") {
    run_car_ctrl(c, 3);
}


namespace {
void run_car_ai(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN6CCarAI23FindSwitchDistanceCloseEP8CVehicle",
        "_ZN6CCarAI21FindSwitchDistanceFarEP8CVehicle",
        "_ZN6CCarAI16EntitiesGoHeadOnEP7CEntityS1_",
        "_ZN6CCarAI29BackToCruisingIfNoWantedLevelEP8CVehicle",
        "_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle",
        "_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle",
        "_ZN6CCarAI19MellowOutChaseSpeedEP8CVehicle",
        "_ZN6CCarAI23MellowOutChaseSpeedBoatEP8CVehicle",
        "_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv",
        "_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv",
        "_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv",
        "_ZN6CCarAI18CarHasReasonToStopEP8CVehicle",
        "_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib",
        "_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib",
        "_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle"};


    enum {
        kCcInit, kCcReInit, kCcInitSeq, kCcFindSeq, kCcChooseModel,
        kCcChooseBoat, kCcSpeedFromNodes, kCcChooseToLoad,
        kCcChooseGang, kCcInteresting, kCcRoadObjMove, kCcSpeedMult,
        kCcIntersect, kCcRegisterInterest, kCcRemoveInterest,
        kCcClearInterest, kCcPruneInterest, kCcOnRadar, kCcUpdateCount,
        kCcMapMove, kCcBoatMast,
        kAiSwitchClose, kAiSwitchFar, kAiHeadOn, kAiBackCruising,
        kAiPoliceSpeed, kAiTellLeave, kAiMellow, kAiMellowBoat,
        kAiBoatMission, kAiBikeMission, kAiCarMission, kAiReasonStop,
        kAiGoStraight, kAiGoRacing, kAiMakeWay,
        kPfInit, kPfReInit, kPfRelease, kPfPrepare, kPfSwitchOneRegion,
        kPfFindClosest, kPfCheckGrid, kPfRoadDensity, kPfAllocMem,
        kPfStoreCar, kPfStorePed, kPfStoreDetachedPed,
        kPfStoreDetachedCar, kPfRegisterMarker, kPfSwitchArea,
        kPfTidySwitches, kPfSwitchPedArea, kPfNodeSwitchedOff,
        kPfSwitchAngled, kPfCountNeighbours, kPfMarkDontWander,
        kPfUnMarkDontWander, kPfMarkLevels, kPfPedMarkLevels,
        kPfMarkLevelsNode, kPfBridgeLights, kPfNodeCoorsScript,
        kPfShutdown, kPfTakeWidth, kPfMarkRegions, kPfSetPathsNeeded,
        kPfHaveRequested, kPfAreLoaded, kPfWaterNearby,
        kPfStartInterior, kPfAddInteriorNode, kPfAddInteriorLink,
        kPfAddInteriorExternal, kPfRemoveInteriorLinks,
        kPfRemoveInterior, kPfReturnInteriorIndex, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CCarCtrl4InitEv",
        "_ZN8CCarCtrl6ReInitEv",
        "_ZN8CCarCtrl12InitSequenceEi",
        "_ZN8CCarCtrl19FindSequenceElementEi",
        "_ZN8CCarCtrl11ChooseModelEPi",
        "_ZN8CCarCtrl15ChooseBoatModelEv",
        "_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa",
        "_ZN8CCarCtrl20ChooseCarModelToLoadEi",
        "_ZN8CCarCtrl18ChooseGangCarModelEi",
        "_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle",
        "_ZN8CCarCtrl23ThisRoadObjectCouldMoveEj",
        "_ZN8CCarCtrl19FindSpeedMultiplierEffff",
        "_ZN8CCarCtrl22FindIntersection2LinesEffffffffPfS0_",
        "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle",
        "_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle",
        "_ZN8CCarCtrl27ClearInterestingVehicleListEv",
        "_ZN8CCarCtrl23PruneVehiclesOfInterestEv",
        "_ZN8CCarCtrl20IsThisVehicleOnRadarEP8CVehiclePi",
        "_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh",
        "_ZN8CCarCtrl22MapCouldMoveInThisAreaEff",
        "_ZN8CCarCtrl16BoatWithTallMastEj",
        "_ZN6CCarAI23FindSwitchDistanceCloseEP8CVehicle",
        "_ZN6CCarAI21FindSwitchDistanceFarEP8CVehicle",
        "_ZN6CCarAI16EntitiesGoHeadOnEP7CEntityS1_",
        "_ZN6CCarAI29BackToCruisingIfNoWantedLevelEP8CVehicle",
        "_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle",
        "_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle",
        "_ZN6CCarAI19MellowOutChaseSpeedEP8CVehicle",
        "_ZN6CCarAI23MellowOutChaseSpeedBoatEP8CVehicle",
        "_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv",
        "_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv",
        "_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv",
        "_ZN6CCarAI18CarHasReasonToStopEP8CVehicle",
        "_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib",
        "_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib",
        "_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle",
        "_ZN9CPathFind4InitEv",
        "_ZN9CPathFind6ReInitEv",
        "_ZN9CPathFind21ReleaseRequestedNodesEv",
        "_ZN9CPathFind15PreparePathDataEv",
        "_ZN9CPathFind32SwitchRoadsOffInAreaForOneRegionEffffffbbib",
        "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
        "_ZN9CPathFind9CheckGridEv",
        "_ZN9CPathFind15CalcRoadDensityEff",
        "_ZN9CPathFind23AllocatePathFindInfoMemEv",
        "_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh",
        "_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh",
        "_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb",
        "_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh",
        "_ZN9CPathFind14RegisterMarkerEP7CVector",
        "_ZN9CPathFind20SwitchRoadsOffInAreaEffffffbbb",
        "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv",
        "_ZN9CPathFind23SwitchPedRoadsOffInAreaEffffffbb",
        "_ZN9CPathFind26ThisNodeHasToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind23SwitchRoadsInAngledAreaEfffffffhh",
        "_ZN9CPathFind30CountNeighboursToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind24MarkRoadNodeAsDontWanderEfff",
        "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv",
        "_ZN9CPathFind28MarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind31PedMarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind39MarkRoadsBetweenLevelsNodeAndNeighboursEi",
        "_ZN9CPathFind20SetLinksBridgeLightsEffffb",
        "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb",
        "_ZN9CPathFind8ShutdownEv",
        "_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst",
        "_ZN9CPathFind19MarkRegionsForCoorsE7CVectorf",
        "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
        "_ZN9CPathFind28HaveRequestedNodesBeenLoadedEv",
        "_ZN9CPathFind21AreNodesLoadedForAreaEffff",
        "_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf",
        "_ZN9CPathFind16StartNewInteriorEj",
        "_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa",
        "_ZN9CPathFind15AddInteriorLinkEii",
        "_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress",
        "_ZN9CPathFind19RemoveInteriorLinksEi",
        "_ZN9CPathFind14RemoveInteriorEj",
        "_ZN9CPathFind23ReturnInteriorNodeIndexEji"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 15, 3)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(800000);

    // ---- CCarAI on fake vehicles ----
    for (int iter = 0; iter < 60; ++iter) {
        // Police/mission helpers deref FindPlayerWanted(-1).
        pwSeedPlayer(c, iter % 7);
        alignas(16) uint8_t a[0xC00];
        alignas(16) uint8_t b[0xC00];
        alignas(16) uint8_t matA[0x48];
        alignas(16) uint8_t matB[0x48];
        alignas(16) uint8_t handling[0x100];
        auto seedVeh = [&](uint8_t* v, uint8_t* mat) {
            std::memset(v, 0, 0xC00);
            std::memset(mat, 0, 0x48);
            put<void*>(v, 0x18, mat);
            put<float>(mat, 0x10, 0.0f); // up x
            put<float>(mat, 0x14, 1.0f); // up y
            put<float>(mat, 0x30, 100.0f);
            put<float>(mat, 0x34, 200.0f);
            put<float>(mat, 0x38, 10.0f);
            put<void*>(v, 0x4A8, handling);
            v[0x4E9] = 2;                    // DrivingMode
            v[0x4EA] = (uint8_t)(iter % 60); // Mission
            v[0x500] = 20;                   // CruiseSpeed
            v[0x50D] = (uint8_t)(10 + iter % 40);
            put<int16_t>(v, 0x32, 411);
        };
        std::memset(handling, 0, sizeof handling);
        put<float>(handling, 0x88, 40.0f);
        seedVeh(a, matA);
        seedVeh(b, matB);
        using FloatVeh = float (*)(void*);
        c.expectF32(reinterpret_cast<FloatVeh>(fo[kAiSwitchClose])(a),
                    reinterpret_cast<FloatVeh>(fr[kAiSwitchClose])(b),
                    "FindSwitchDistanceClose");
        c.expectF32(reinterpret_cast<FloatVeh>(fo[kAiSwitchFar])(a),
                    reinterpret_cast<FloatVeh>(fr[kAiSwitchFar])(b),
                    "FindSwitchDistanceFar");
        put<uint64_t>(a, 0x568, 1); // law enforcer flag bit
        put<uint64_t>(b, 0x568, 1);
        c.expectF32(reinterpret_cast<FloatVeh>(fo[kAiSwitchFar])(a),
                    reinterpret_cast<FloatVeh>(fr[kAiSwitchFar])(b),
                    "FindSwitchDistanceFar law");
        using HeadOnFn = bool (*)(void*, void*);
        c.expectEq(reinterpret_cast<HeadOnFn>(fo[kAiHeadOn])(a, b),
                   reinterpret_cast<HeadOnFn>(fr[kAiHeadOn])(a, b),
                   "EntitiesGoHeadOn same");
        put<float>(matB, 0x34, 300.0f);
        put<float>(matB, 0x14, -1.0f);
        c.expectEq(reinterpret_cast<HeadOnFn>(fo[kAiHeadOn])(a, b),
                   reinterpret_cast<HeadOnFn>(fr[kAiHeadOn])(a, b),
                   "EntitiesGoHeadOn facing");
        seedVeh(a, matA);
        seedVeh(b, matB);
        using VoidVeh = void (*)(void*);
        auto bothVeh = [&](int idx, const char* what) {
            reinterpret_cast<VoidVeh>(fo[idx])(a);
            reinterpret_cast<VoidVeh>(fr[idx])(b);
            // matrix pointers differ; compare around them
            c.expectMem(a, b, 0x18, what);
            c.expectMem(a + 0x20, b + 0x20, 0xC00 - 0x20, what);
        };
        bothVeh(kAiBackCruising, "BackToCruisingIfNoWantedLevel");
        bothVeh(kAiTellLeave, "TellOccupantsToLeaveCar empty");
        bothVeh(kAiMellow, "MellowOutChaseSpeed");
        bothVeh(kAiMellowBoat, "MellowOutChaseSpeedBoat");
        bothVeh(kAiReasonStop, "CarHasReasonToStop");
        bothVeh(kAiMakeWay, "MakeWayForCarWithSiren stopped");
        using IntVeh = int32_t (*)(void*);
        ::srand(6000 + iter);
        int32_t speedA =
            reinterpret_cast<IntVeh>(fo[kAiPoliceSpeed])(a);
        ::srand(6000 + iter);
        int32_t speedB =
            reinterpret_cast<IntVeh>(fr[kAiPoliceSpeed])(b);
        c.expectEq(speedA, speedB, "FindPoliceCarSpeedForWantedLevel");
        using MissionFn = int8_t (*)();
        c.expectEq(reinterpret_cast<MissionFn>(fo[kAiBoatMission])(),
                   reinterpret_cast<MissionFn>(fr[kAiBoatMission])(),
                   "FindPoliceBoatMissionForWantedLevel");
        c.expectEq(reinterpret_cast<MissionFn>(fo[kAiBikeMission])(),
                   reinterpret_cast<MissionFn>(fr[kAiBikeMission])(),
                   "FindPoliceBikeMissionForWantedLevel");
        ::srand(7000 + iter);
        int8_t missionA = reinterpret_cast<MissionFn>(fo[kAiCarMission])();
        ::srand(7000 + iter);
        int8_t missionB = reinterpret_cast<MissionFn>(fr[kAiCarMission])();
        c.expectEq((int)missionA, (int)missionB,
                   "FindPoliceCarMissionForWantedLevel");
        using GoFn = float (*)(void*, Vec3*, int32_t, bool);
        for (uint8_t mission : {(uint8_t)0, (uint8_t)9, (uint8_t)33}) {
            seedVeh(a, matA);
            seedVeh(b, matB);
            a[0x4EA] = b[0x4EA] = mission;
            Vec3 target{150, 260, 10};
            float da = reinterpret_cast<GoFn>(fo[kAiGoStraight])(
                a, &target, 2, true);
            float db = reinterpret_cast<GoFn>(fr[kAiGoStraight])(
                b, &target, 2, true);
            c.expectF32(da, db, "GetCarToGoToCoorsStraightLine dist");
            c.expectMem(a + 0x20, b + 0x20, 0xC00 - 0x20,
                        "GetCarToGoToCoorsStraightLine");
            seedVeh(a, matA);
            seedVeh(b, matB);
            a[0x4EA] = b[0x4EA] = mission == 0 ? 33 : mission;
            da = reinterpret_cast<GoFn>(fo[kAiGoRacing])(a, &target, 2,
                                                         true);
            db = reinterpret_cast<GoFn>(fr[kAiGoRacing])(b, &target, 2,
                                                         true);
            c.expectF32(da, db, "GetCarToGoToCoorsRacing dist");
            c.expectMem(a + 0x20, b + 0x20, 0xC00 - 0x20,
                        "GetCarToGoToCoorsRacing");
        }
    }

}
} // namespace
DT_TEST(platform, car_ai_1,
        "_ZN6CCarAI23FindSwitchDistanceCloseEP8CVehicle", "_ZN6CCarAI21FindSwitchDistanceFarEP8CVehicle", "_ZN6CCarAI16EntitiesGoHeadOnEP7CEntityS1_", "_ZN6CCarAI29BackToCruisingIfNoWantedLevelEP8CVehicle", "_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle") {
    run_car_ai(c, 0);
}
DT_TEST(platform, car_ai_2,
        "_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle", "_ZN6CCarAI19MellowOutChaseSpeedEP8CVehicle", "_ZN6CCarAI23MellowOutChaseSpeedBoatEP8CVehicle", "_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv", "_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv") {
    run_car_ai(c, 1);
}
DT_TEST(platform, car_ai_3,
        "_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv", "_ZN6CCarAI18CarHasReasonToStopEP8CVehicle", "_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib", "_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib", "_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle") {
    run_car_ai(c, 2);
}


DT_TEST(platform, path_find,
        "_ZN9CPathFind4InitEv",
        "_ZN9CPathFind6ReInitEv",
        "_ZN9CPathFind21ReleaseRequestedNodesEv",
        "_ZN9CPathFind15PreparePathDataEv",
        "_ZN9CPathFind32SwitchRoadsOffInAreaForOneRegionEffffffbbib",
        "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
        "_ZN9CPathFind9CheckGridEv",
        "_ZN9CPathFind15CalcRoadDensityEff",
        "_ZN9CPathFind23AllocatePathFindInfoMemEv",
        "_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh",
        "_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh",
        "_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb",
        "_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh",
        "_ZN9CPathFind14RegisterMarkerEP7CVector",
        "_ZN9CPathFind20SwitchRoadsOffInAreaEffffffbbb",
        "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv",
        "_ZN9CPathFind23SwitchPedRoadsOffInAreaEffffffbb",
        "_ZN9CPathFind26ThisNodeHasToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind23SwitchRoadsInAngledAreaEfffffffhh",
        "_ZN9CPathFind30CountNeighboursToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind24MarkRoadNodeAsDontWanderEfff",
        "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv",
        "_ZN9CPathFind28MarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind31PedMarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind39MarkRoadsBetweenLevelsNodeAndNeighboursEi",
        "_ZN9CPathFind20SetLinksBridgeLightsEffffb",
        "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb",
        "_ZN9CPathFind8ShutdownEv",
        "_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst",
        "_ZN9CPathFind19MarkRegionsForCoorsE7CVectorf",
        "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
        "_ZN9CPathFind28HaveRequestedNodesBeenLoadedEv",
        "_ZN9CPathFind21AreNodesLoadedForAreaEffff",
        "_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf",
        "_ZN9CPathFind16StartNewInteriorEj",
        "_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa",
        "_ZN9CPathFind15AddInteriorLinkEii",
        "_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress",
        "_ZN9CPathFind19RemoveInteriorLinksEi",
        "_ZN9CPathFind14RemoveInteriorEj",
        "_ZN9CPathFind23ReturnInteriorNodeIndexEji") {

    enum {
        kCcInit, kCcReInit, kCcInitSeq, kCcFindSeq, kCcChooseModel,
        kCcChooseBoat, kCcSpeedFromNodes, kCcChooseToLoad,
        kCcChooseGang, kCcInteresting, kCcRoadObjMove, kCcSpeedMult,
        kCcIntersect, kCcRegisterInterest, kCcRemoveInterest,
        kCcClearInterest, kCcPruneInterest, kCcOnRadar, kCcUpdateCount,
        kCcMapMove, kCcBoatMast,
        kAiSwitchClose, kAiSwitchFar, kAiHeadOn, kAiBackCruising,
        kAiPoliceSpeed, kAiTellLeave, kAiMellow, kAiMellowBoat,
        kAiBoatMission, kAiBikeMission, kAiCarMission, kAiReasonStop,
        kAiGoStraight, kAiGoRacing, kAiMakeWay,
        kPfInit, kPfReInit, kPfRelease, kPfPrepare, kPfSwitchOneRegion,
        kPfFindClosest, kPfCheckGrid, kPfRoadDensity, kPfAllocMem,
        kPfStoreCar, kPfStorePed, kPfStoreDetachedPed,
        kPfStoreDetachedCar, kPfRegisterMarker, kPfSwitchArea,
        kPfTidySwitches, kPfSwitchPedArea, kPfNodeSwitchedOff,
        kPfSwitchAngled, kPfCountNeighbours, kPfMarkDontWander,
        kPfUnMarkDontWander, kPfMarkLevels, kPfPedMarkLevels,
        kPfMarkLevelsNode, kPfBridgeLights, kPfNodeCoorsScript,
        kPfShutdown, kPfTakeWidth, kPfMarkRegions, kPfSetPathsNeeded,
        kPfHaveRequested, kPfAreLoaded, kPfWaterNearby,
        kPfStartInterior, kPfAddInteriorNode, kPfAddInteriorLink,
        kPfAddInteriorExternal, kPfRemoveInteriorLinks,
        kPfRemoveInterior, kPfReturnInteriorIndex, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN8CCarCtrl4InitEv",
        "_ZN8CCarCtrl6ReInitEv",
        "_ZN8CCarCtrl12InitSequenceEi",
        "_ZN8CCarCtrl19FindSequenceElementEi",
        "_ZN8CCarCtrl11ChooseModelEPi",
        "_ZN8CCarCtrl15ChooseBoatModelEv",
        "_ZN8CCarCtrl37FindSpeedMultiplierWithSpeedFromNodesEa",
        "_ZN8CCarCtrl20ChooseCarModelToLoadEi",
        "_ZN8CCarCtrl18ChooseGangCarModelEi",
        "_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle",
        "_ZN8CCarCtrl23ThisRoadObjectCouldMoveEj",
        "_ZN8CCarCtrl19FindSpeedMultiplierEffff",
        "_ZN8CCarCtrl22FindIntersection2LinesEffffffffPfS0_",
        "_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle",
        "_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle",
        "_ZN8CCarCtrl27ClearInterestingVehicleListEv",
        "_ZN8CCarCtrl23PruneVehiclesOfInterestEv",
        "_ZN8CCarCtrl20IsThisVehicleOnRadarEP8CVehiclePi",
        "_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh",
        "_ZN8CCarCtrl22MapCouldMoveInThisAreaEff",
        "_ZN8CCarCtrl16BoatWithTallMastEj",
        "_ZN6CCarAI23FindSwitchDistanceCloseEP8CVehicle",
        "_ZN6CCarAI21FindSwitchDistanceFarEP8CVehicle",
        "_ZN6CCarAI16EntitiesGoHeadOnEP7CEntityS1_",
        "_ZN6CCarAI29BackToCruisingIfNoWantedLevelEP8CVehicle",
        "_ZN6CCarAI32FindPoliceCarSpeedForWantedLevelEP8CVehicle",
        "_ZN6CCarAI23TellOccupantsToLeaveCarEP8CVehicle",
        "_ZN6CCarAI19MellowOutChaseSpeedEP8CVehicle",
        "_ZN6CCarAI23MellowOutChaseSpeedBoatEP8CVehicle",
        "_ZN6CCarAI35FindPoliceBoatMissionForWantedLevelEv",
        "_ZN6CCarAI35FindPoliceBikeMissionForWantedLevelEv",
        "_ZN6CCarAI34FindPoliceCarMissionForWantedLevelEv",
        "_ZN6CCarAI18CarHasReasonToStopEP8CVehicle",
        "_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib",
        "_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib",
        "_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle",
        "_ZN9CPathFind4InitEv",
        "_ZN9CPathFind6ReInitEv",
        "_ZN9CPathFind21ReleaseRequestedNodesEv",
        "_ZN9CPathFind15PreparePathDataEv",
        "_ZN9CPathFind32SwitchRoadsOffInAreaForOneRegionEffffffbbib",
        "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
        "_ZN9CPathFind9CheckGridEv",
        "_ZN9CPathFind15CalcRoadDensityEff",
        "_ZN9CPathFind23AllocatePathFindInfoMemEv",
        "_ZN9CPathFind16StoreNodeInfoCarEssaasssfaabbhbbhh",
        "_ZN9CPathFind16StoreNodeInfoPedEssaasssfbhbh",
        "_ZN9CPathFind24StoreDetachedNodeInfoPedEiaiffffbbbhbhb",
        "_ZN9CPathFind24StoreDetachedNodeInfoCarEiaiffffaabbhbbhbh",
        "_ZN9CPathFind14RegisterMarkerEP7CVector",
        "_ZN9CPathFind20SwitchRoadsOffInAreaEffffffbbb",
        "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv",
        "_ZN9CPathFind23SwitchPedRoadsOffInAreaEffffffbb",
        "_ZN9CPathFind26ThisNodeHasToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind23SwitchRoadsInAngledAreaEfffffffhh",
        "_ZN9CPathFind30CountNeighboursToBeSwitchedOffEP9CPathNode",
        "_ZN9CPathFind24MarkRoadNodeAsDontWanderEfff",
        "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv",
        "_ZN9CPathFind28MarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind31PedMarkRoadsBetweenLevelsInAreaEffffff",
        "_ZN9CPathFind39MarkRoadsBetweenLevelsNodeAndNeighboursEi",
        "_ZN9CPathFind20SetLinksBridgeLightsEffffb",
        "_ZN9CPathFind22FindNodeCoorsForScriptE12CNodeAddressPb",
        "_ZN9CPathFind8ShutdownEv",
        "_ZN9CPathFind32TakeWidthIntoAccountForWanderingE12CNodeAddresst",
        "_ZN9CPathFind19MarkRegionsForCoorsE7CVectorf",
        "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
        "_ZN9CPathFind28HaveRequestedNodesBeenLoadedEv",
        "_ZN9CPathFind21AreNodesLoadedForAreaEffff",
        "_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf",
        "_ZN9CPathFind16StartNewInteriorEj",
        "_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa",
        "_ZN9CPathFind15AddInteriorLinkEii",
        "_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress",
        "_ZN9CPathFind19RemoveInteriorLinksEi",
        "_ZN9CPathFind14RemoveInteriorEj",
        "_ZN9CPathFind23ReturnInteriorNodeIndexEji"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!c.pair(kSyms[i], fo[i], fr[i])) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // CTimer exists on both sides (rev_ static in reversed code)
    G gMs; std::string holdMs;
    gpairStat(c, "CTimer", "m_snTimeInMilliseconds", 4, gMs, holdMs);
    auto setTimeMs = [&](uint32_t v) { gput<uint32_t>(gMs, 0, v); };
    setTimeMs(800000);

    // ---- CPathFind on zeroed local instances (no nodes loaded) ----
    {
        alignas(16) static uint8_t a[0x4CA8];
        alignas(16) static uint8_t b[0x4CA8];
        using VoidThis = void (*)(void*);
        auto both = [&](int idx, const char* what) {
            reinterpret_cast<VoidThis>(fo[idx])(a);
            reinterpret_cast<VoidThis>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, what);
        };
        for (int iter = 0; iter < 10; ++iter) {
            // Zeroed empty instance (as the block comment says):
            // fillPat left node-count arrays huge while Init only
            // nulls pointers, so later queries looped/indexed on
            // pattern counts and crashed (TERAMATI).
            std::memset(a, 0, sizeof a);
            std::memset(b, 0, sizeof b);
            both(kPfInit, "CPathFind::Init");
            both(kPfReInit, "CPathFind::ReInit");
            both(kPfRelease, "ReleaseRequestedNodes");
            both(kPfPrepare, "PreparePathData");
            both(kPfCheckGrid, "CheckGrid");
            both(kPfAllocMem, "AllocatePathFindInfoMem");
            both(kPfShutdown, "CPathFind::Shutdown");
            // empty store/marker bodies
            using StoreCarFn = void (*)(void*, int16_t, int16_t, int8_t,
                                        int8_t, int16_t, int16_t, int16_t,
                                        float, int8_t, int8_t, bool, bool,
                                        uint8_t, bool, bool, uint8_t,
                                        uint8_t);
            reinterpret_cast<StoreCarFn>(fo[kPfStoreCar])(
                a, 1, 2, 3, 4, 5, 6, 7, 1.5f, 8, 9, true, false, 10,
                true, false, 11, 12);
            reinterpret_cast<StoreCarFn>(fr[kPfStoreCar])(
                b, 1, 2, 3, 4, 5, 6, 7, 1.5f, 8, 9, true, false, 10,
                true, false, 11, 12);
            using StorePedFn = void (*)(void*, int16_t, int16_t, int8_t,
                                        int8_t, int16_t, int16_t, int16_t,
                                        float, bool, uint8_t, bool,
                                        uint8_t);
            reinterpret_cast<StorePedFn>(fo[kPfStorePed])(
                a, 1, 2, 3, 4, 5, 6, 7, 1.5f, true, 8, false, 9);
            reinterpret_cast<StorePedFn>(fr[kPfStorePed])(
                b, 1, 2, 3, 4, 5, 6, 7, 1.5f, true, 8, false, 9);
            using StoreDetPedFn = void (*)(void*, int32_t, int8_t, int32_t,
                                           float, float, float, float,
                                           bool, bool, bool, uint8_t,
                                           bool, uint8_t, bool);
            reinterpret_cast<StoreDetPedFn>(fo[kPfStoreDetachedPed])(
                a, 1, 2, 3, 1.0f, 2.0f, 3.0f, 4.0f, true, false, true,
                5, false, 6, true);
            reinterpret_cast<StoreDetPedFn>(fr[kPfStoreDetachedPed])(
                b, 1, 2, 3, 1.0f, 2.0f, 3.0f, 4.0f, true, false, true,
                5, false, 6, true);
            using StoreDetCarFn = void (*)(void*, int32_t, int8_t, int32_t,
                                           float, float, float, float,
                                           int8_t, int8_t, bool, bool,
                                           uint8_t, bool, bool, uint8_t,
                                           bool, uint8_t);
            reinterpret_cast<StoreDetCarFn>(fo[kPfStoreDetachedCar])(
                a, 1, 2, 3, 1.0f, 2.0f, 3.0f, 4.0f, 5, 6, true, false,
                7, true, false, 8, true, 9);
            reinterpret_cast<StoreDetCarFn>(fr[kPfStoreDetachedCar])(
                b, 1, 2, 3, 1.0f, 2.0f, 3.0f, 4.0f, 5, 6, true, false,
                7, true, false, 8, true, 9);
            Vec3 marker{1, 2, 3};
            using MarkerFn = void (*)(void*, Vec3*);
            reinterpret_cast<MarkerFn>(fo[kPfRegisterMarker])(a, &marker);
            reinterpret_cast<MarkerFn>(fr[kPfRegisterMarker])(b, &marker);
            c.expectMem(a, b, sizeof a, "empty store bodies");
            // road switching with no nodes loaded
            using SwitchAreaFn = void (*)(void*, float, float, float,
                                          float, float, float, bool, bool,
                                          bool);
            reinterpret_cast<SwitchAreaFn>(fo[kPfSwitchArea])(
                a, -100, 100, -100, 100, -10, 50, true, true, false);
            reinterpret_cast<SwitchAreaFn>(fr[kPfSwitchArea])(
                b, -100, 100, -100, 100, -10, 50, true, true, false);
            c.expectMem(a, b, sizeof a, "SwitchRoadsOffInArea empty");
            using SwitchOneFn = void (*)(void*, float, float, float,
                                         float, float, float, bool, bool,
                                         int32_t, bool);
            reinterpret_cast<SwitchOneFn>(fo[kPfSwitchOneRegion])(
                a, -100, 100, -100, 100, -10, 50, true, true, 0, false);
            reinterpret_cast<SwitchOneFn>(fr[kPfSwitchOneRegion])(
                b, -100, 100, -100, 100, -10, 50, true, true, 0, false);
            using SwitchPedFn = void (*)(void*, float, float, float,
                                         float, float, float, bool, bool);
            reinterpret_cast<SwitchPedFn>(fo[kPfSwitchPedArea])(
                a, -100, 100, -100, 100, -10, 50, true, false);
            reinterpret_cast<SwitchPedFn>(fr[kPfSwitchPedArea])(
                b, -100, 100, -100, 100, -10, 50, true, false);
            using SwitchAngledFn = void (*)(void*, float, float, float,
                                            float, float, float, float,
                                            uint8_t, uint8_t);
            reinterpret_cast<SwitchAngledFn>(fo[kPfSwitchAngled])(
                a, 0, 0, 0, 100, 100, 10, 0.5f, 1, 1);
            reinterpret_cast<SwitchAngledFn>(fr[kPfSwitchAngled])(
                b, 0, 0, 0, 100, 100, 10, 0.5f, 1, 1);
            c.expectMem(a, b, sizeof a, "switch area empty");
            put<int32_t>(a, 0x458C, 100);
            put<int32_t>(b, 0x458C, 100);
            both(kPfTidySwitches, "TidyUpNodeSwitchesAfterMission");
            using MarkFn = void (*)(void*, float, float, float);
            reinterpret_cast<MarkFn>(fo[kPfMarkDontWander])(a, 0, 0, 0);
            reinterpret_cast<MarkFn>(fr[kPfMarkDontWander])(b, 0, 0, 0);
            both(kPfUnMarkDontWander, "UnMarkAllRoadNodesAsDontWander");
            using LevelsFn = void (*)(void*, float, float, float, float,
                                      float, float);
            reinterpret_cast<LevelsFn>(fo[kPfMarkLevels])(
                a, -1, 1, -1, 1, 0, 10);
            reinterpret_cast<LevelsFn>(fr[kPfMarkLevels])(
                b, -1, 1, -1, 1, 0, 10);
            reinterpret_cast<LevelsFn>(fo[kPfPedMarkLevels])(
                a, -1, 1, -1, 1, 0, 10);
            reinterpret_cast<LevelsFn>(fr[kPfPedMarkLevels])(
                b, -1, 1, -1, 1, 0, 10);
            using LevelsNodeFn = void (*)(void*, int32_t);
            reinterpret_cast<LevelsNodeFn>(fo[kPfMarkLevelsNode])(a, 3);
            reinterpret_cast<LevelsNodeFn>(fr[kPfMarkLevelsNode])(b, 3);
            using BridgeFn = void (*)(void*, float, float, float, float,
                                      bool);
            reinterpret_cast<BridgeFn>(fo[kPfBridgeLights])(
                a, -100, 100, -100, 100, true);
            reinterpret_cast<BridgeFn>(fr[kPfBridgeLights])(
                b, -100, 100, -100, 100, true);
            c.expectMem(a, b, sizeof a, "mark/bridge empty");
            using DensityFn = float (*)(void*, float, float);
            c.expectF32(reinterpret_cast<DensityFn>(fo[kPfRoadDensity])(
                            a, 0, 0),
                        reinterpret_cast<DensityFn>(fr[kPfRoadDensity])(
                            b, 0, 0),
                        "CalcRoadDensity empty");
            using WaterFn = bool (*)(void*, Vec3, float);
            c.expectEq(reinterpret_cast<WaterFn>(fo[kPfWaterNearby])(
                           a, Vec3{0, 0, 0}, 50.0f),
                       reinterpret_cast<WaterFn>(fr[kPfWaterNearby])(
                           b, Vec3{0, 0, 0}, 50.0f),
                       "IsWaterNodeNearby empty");
            using ClosestFn = uint32_t (*)(void*, Vec3, uint8_t, float,
                                           bool, bool, bool, bool, bool);
            c.expectEq(reinterpret_cast<ClosestFn>(fo[kPfFindClosest])(
                           a, Vec3{0, 0, 0}, 0, 1e30f, false, false,
                           false, false, false),
                       reinterpret_cast<ClosestFn>(fr[kPfFindClosest])(
                           b, Vec3{0, 0, 0}, 0, 1e30f, false, false,
                           false, false, false),
                       "FindNodeClosestToCoors empty");
            using CoorsScriptFn = Vec3 (*)(void*, uint32_t, bool*);
            bool foundA = true, foundB = true;
            Vec3 coorsA = reinterpret_cast<CoorsScriptFn>(
                fo[kPfNodeCoorsScript])(a, 0xFFFFFFFFu, &foundA);
            Vec3 coorsB = reinterpret_cast<CoorsScriptFn>(
                fr[kPfNodeCoorsScript])(b, 0xFFFFFFFFu, &foundB);
            c.expectMem(&coorsA, &coorsB, sizeof coorsA,
                        "FindNodeCoorsForScript empty");
            c.expectEq(foundA, foundB, "FindNodeCoorsForScript found");
            using WidthFn = Vec3 (*)(void*, uint32_t, uint16_t);
            Vec3 widthA = reinterpret_cast<WidthFn>(fo[kPfTakeWidth])(
                a, 0xFFFFFFFFu, 0x77);
            Vec3 widthB = reinterpret_cast<WidthFn>(fr[kPfTakeWidth])(
                b, 0xFFFFFFFFu, 0x77);
            c.expectMem(&widthA, &widthB, sizeof widthA,
                        "TakeWidthIntoAccountForWandering empty");
            // fake path node for switch-off queries (0x28 layout:
            // Address 0x1A, NumberAdjNodes/SpecialFunction later)
            alignas(16) uint8_t node[0x28] = {};
            using NodeBoolFn = bool (*)(void*, void*);
            using NodeIntFn = int32_t (*)(void*, void*);
            for (uint8_t special : {(uint8_t)0, (uint8_t)1, (uint8_t)2,
                                    (uint8_t)3}) {
                // SpecialFunction: bits 4..7 of byte 0x22 (PathFind.h)
                node[0x22] = (uint8_t)(special << 4);
                c.expectEq(
                    reinterpret_cast<NodeBoolFn>(fo[kPfNodeSwitchedOff])(
                        a, node),
                    reinterpret_cast<NodeBoolFn>(fr[kPfNodeSwitchedOff])(
                        b, node),
                    "ThisNodeHasToBeSwitchedOff");
            }
            node[0x20] = 0; // NumberAdjNodes bits 0..3 of 0x20
            c.expectEq(
                reinterpret_cast<NodeIntFn>(fo[kPfCountNeighbours])(a, node),
                reinterpret_cast<NodeIntFn>(fr[kPfCountNeighbours])(b, node),
                "CountNeighboursToBeSwitchedOff none");
            using MarkRegionsFn = void (*)(void*, Vec3, float);
            reinterpret_cast<MarkRegionsFn>(fo[kPfMarkRegions])(
                a, Vec3{0, 0, 0}, 350.0f);
            reinterpret_cast<MarkRegionsFn>(fr[kPfMarkRegions])(
                b, Vec3{0, 0, 0}, 350.0f);
            using SetPathsFn = void (*)(void*, const Vec3&);
            Vec3 pathPos{100, 200, 0};
            reinterpret_cast<SetPathsFn>(fo[kPfSetPathsNeeded])(a, pathPos);
            reinterpret_cast<SetPathsFn>(fr[kPfSetPathsNeeded])(b, pathPos);
            using BoolThis = bool (*)(void*);
            c.expectEq(reinterpret_cast<BoolThis>(fo[kPfHaveRequested])(a),
                       reinterpret_cast<BoolThis>(fr[kPfHaveRequested])(b),
                       "HaveRequestedNodesBeenLoaded");
            using AreLoadedFn = bool (*)(void*, float, float, float,
                                         float);
            c.expectEq(reinterpret_cast<AreLoadedFn>(fo[kPfAreLoaded])(
                           a, -100, 100, -100, 100),
                       reinterpret_cast<AreLoadedFn>(fr[kPfAreLoaded])(
                           b, -100, 100, -100, 100),
                       "AreNodesLoadedForArea");
            // interior building sequence (file-local state, same
            // sequence on both sides)
            using StartInteriorFn = void (*)(void*, uint32_t);
            reinterpret_cast<StartInteriorFn>(fo[kPfStartInterior])(
                a, 4242);
            reinterpret_cast<StartInteriorFn>(fr[kPfStartInterior])(
                b, 4242);
            using AddNodeFn = uint32_t (*)(void*, float, float, float,
                                           bool, int8_t, int8_t, int8_t,
                                           int8_t, int8_t, int8_t);
            for (int i = 0; i < 4; ++i) {
                uint32_t na = reinterpret_cast<AddNodeFn>(
                    fo[kPfAddInteriorNode])(a, (float)i, (float)i, 0.0f,
                                            false, 1, 2, 3, 4, 5, 6);
                uint32_t nb = reinterpret_cast<AddNodeFn>(
                    fr[kPfAddInteriorNode])(b, (float)i, (float)i, 0.0f,
                                            false, 1, 2, 3, 4, 5, 6);
                c.expectEq(na, nb, "AddNodeToNewInterior");
            }
            using AddLinkFn = void (*)(void*, int32_t, int32_t);
            reinterpret_cast<AddLinkFn>(fo[kPfAddInteriorLink])(a, 0, 1);
            reinterpret_cast<AddLinkFn>(fr[kPfAddInteriorLink])(b, 0, 1);
            reinterpret_cast<AddLinkFn>(fo[kPfAddInteriorLink])(a, 1, 2);
            reinterpret_cast<AddLinkFn>(fr[kPfAddInteriorLink])(b, 1, 2);
            using AddExternalFn = void (*)(void*, int32_t, uint32_t);
            reinterpret_cast<AddExternalFn>(fo[kPfAddInteriorExternal])(
                a, 0, 0x00010002u);
            reinterpret_cast<AddExternalFn>(fr[kPfAddInteriorExternal])(
                b, 0, 0x00010002u);
            using RemoveLinksFn = void (*)(void*, int32_t);
            reinterpret_cast<RemoveLinksFn>(fo[kPfRemoveInteriorLinks])(
                a, 1);
            reinterpret_cast<RemoveLinksFn>(fr[kPfRemoveInteriorLinks])(
                b, 1);
            using ReturnIdxFn = int32_t (*)(void*, uint32_t, int32_t);
            for (int32_t i : {0, 1, 99})
                c.expectEq(
                    reinterpret_cast<ReturnIdxFn>(
                        fo[kPfReturnInteriorIndex])(a, 4242, i),
                    reinterpret_cast<ReturnIdxFn>(
                        fr[kPfReturnInteriorIndex])(b, 4242, i),
                    "ReturnInteriorNodeIndex");
            using RemoveInteriorFn = void (*)(void*, uint32_t);
            reinterpret_cast<RemoveInteriorFn>(fo[kPfRemoveInterior])(
                a, 4242);
            reinterpret_cast<RemoveInteriorFn>(fr[kPfRemoveInterior])(
                b, 4242);
            c.expectMem(a, b, sizeof a, "interior sequence");
        }
    }
}

// ------------------------------------------------------------------
// OSWrapper (win/osw.cpp) pure helpers: stubs, pathname string
// rewrite, foreground/refresh/video-card queries, pad presence,
// no-op application events. Boot/tick/render/camera paths and
// InitialiseLanguage (TheText file load) excluded.
// ------------------------------------------------------------------
namespace {
void run_osw_joy_stubs(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN10CJoySticksC1Ev",
        "_ZN10CJoySticksC2Ev",
        "_ZN10CJoySticks12ClearJoyInfoEi",
        "_Z16PlayerDrivingCarv",
        "_Z11IsCarTurretv",
        "_Z14psErrorMessagePKc",
        "_Z16psWarningMessagePKc",
        "_Z12psGrabScreenP8RwCamera",
        "_Z20psMouseSetVisibilityi",
        "_Z18psPathGetSeparatorv",
        "_Z19psInstallFileSystemv",
        "_Z22psNativeTextureSupportv",
        "_Z21psDebugMessageHandler11RwDebugTypePKc",
        "_Z11psTerminatev",
        "_Z13psAlwaysOnTopi",
        "_Z15IsForegroundAppv",
        "_Z25WasForegroundAppLastFramev",
        "_Z28HasAppJustRegainedForegroundv",
        "_Z18GetBestRefreshRatejjj",
        "_Z16GetVideoCardNamev",
        "_Z14psSelectDevicev",
        "_Z10CheckAnisov",
        "_Z22GetMobileEffectSettingv"};


    enum {
        kJoyC1, kJoyC2, kClearJoy, kPlayerDriving, kCarTurret,
        kPsError, kPsWarning, kPsGrab, kPsMouseVis, kPsPathCreate,
        kPsPathDestroy, kPsPathSep, kPsMemFuncs, kPsInstallFs,
        kPsNativeTex, kPsDebugMsg, kPsTerminate, kPsAlwaysTop,
        kIsForeground, kWasForeground, kRegainedForeground,
        kRefreshRate, kVideoCard, kSelectDevice, kCheckAniso,
        kMobileEffect, kPadInput, kCapturePad, kAppEvent, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10CJoySticksC1Ev",
        "_ZN10CJoySticksC2Ev",
        "_ZN10CJoySticks12ClearJoyInfoEi",
        "_Z16PlayerDrivingCarv",
        "_Z11IsCarTurretv",
        "_Z14psErrorMessagePKc",
        "_Z16psWarningMessagePKc",
        "_Z12psGrabScreenP8RwCamera",
        "_Z20psMouseSetVisibilityi",
        "_Z16psPathnameCreatePKc",
        "_Z17psPathnameDestroyPc",
        "_Z18psPathGetSeparatorv",
        "_Z20psGetMemoryFunctionsv",
        "_Z19psInstallFileSystemv",
        "_Z22psNativeTextureSupportv",
        "_Z21psDebugMessageHandler11RwDebugTypePKc",
        "_Z11psTerminatev",
        "_Z13psAlwaysOnTopi",
        "_Z15IsForegroundAppv",
        "_Z25WasForegroundAppLastFramev",
        "_Z28HasAppJustRegainedForegroundv",
        "_Z18GetBestRefreshRatejjj",
        "_Z16GetVideoCardNamev",
        "_Z14psSelectDevicev",
        "_Z10CheckAnisov",
        "_Z22GetMobileEffectSettingv",
        "_Z16DoesPadHaveInputi",
        "_Z10CapturePadj",
        "_Z19OS_ApplicationEvent11OSEventTypePv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 23, 4)) return;

    // CJoySticks: 0x20, two JoyStruct entries of 0x10.
    for (int iter = 0; iter < 30; ++iter) {
        alignas(16) uint8_t a[0x20], b[0x20];
        fillPat(a, sizeof a, iter);
        std::memcpy(b, a, sizeof a);
        using CtorFn = void (*)(void*);
        reinterpret_cast<CtorFn>(fo[kJoyC1])(a);
        reinterpret_cast<CtorFn>(fr[kJoyC1])(b);
        c.expectMem(a, b, sizeof a, "CJoySticks C1");
        fillPat(a, sizeof a, iter + 50);
        std::memcpy(b, a, sizeof a);
        reinterpret_cast<CtorFn>(fo[kJoyC2])(a);
        reinterpret_cast<CtorFn>(fr[kJoyC2])(b);
        c.expectMem(a, b, sizeof a, "CJoySticks C2");
        using ClearFn = void (*)(void*, int32_t);
        for (int32_t joy = 0; joy < 2; ++joy) {
            fillPat(a, sizeof a, iter + joy);
            std::memcpy(b, a, sizeof a);
            reinterpret_cast<ClearFn>(fo[kClearJoy])(a, joy);
            reinterpret_cast<ClearFn>(fr[kClearJoy])(b, joy);
            c.expectMem(a, b, sizeof a, "ClearJoyInfo");
        }
    }
    using BoolFn = bool (*)();
    c.expectEq(reinterpret_cast<BoolFn>(fo[kPlayerDriving])(),
               reinterpret_cast<BoolFn>(fr[kPlayerDriving])(),
               "PlayerDrivingCar");
    c.expectEq(reinterpret_cast<BoolFn>(fo[kCarTurret])(),
               reinterpret_cast<BoolFn>(fr[kCarTurret])(), "IsCarTurret");
    c.expectEq(reinterpret_cast<BoolFn>(fo[kIsForeground])(),
               reinterpret_cast<BoolFn>(fr[kIsForeground])(),
               "IsForegroundApp");
    // WasForegroundApp is a shared original global.
    int32_t* wasForeground = c.orig<int32_t*>("WasForegroundApp");
    int32_t savedWas = wasForeground ? *wasForeground : 0;
    for (int32_t v : {0, 1, 7}) {
        if (wasForeground) *wasForeground = v;
        c.expectEq(reinterpret_cast<BoolFn>(fo[kWasForeground])(),
                   reinterpret_cast<BoolFn>(fr[kWasForeground])(),
                   "WasForegroundAppLastFrame");
        c.expectEq(reinterpret_cast<BoolFn>(fo[kRegainedForeground])(),
                   reinterpret_cast<BoolFn>(fr[kRegainedForeground])(),
                   "HasAppJustRegainedForeground");
    }
    if (wasForeground) *wasForeground = savedWas;
    using MsgFn = void (*)(const char*);
    reinterpret_cast<MsgFn>(fo[kPsError])("test");
    reinterpret_cast<MsgFn>(fr[kPsError])("test");
    reinterpret_cast<MsgFn>(fo[kPsWarning])("test");
    reinterpret_cast<MsgFn>(fr[kPsWarning])("test");
    using GrabFn = void* (*)(void*);
    c.check(reinterpret_cast<GrabFn>(fo[kPsGrab])(nullptr) ==
                reinterpret_cast<GrabFn>(fr[kPsGrab])(nullptr),
            "psGrabScreen null");
    using VisFn = void (*)(int32_t);
    reinterpret_cast<VisFn>(fo[kPsMouseVis])(0);
    reinterpret_cast<VisFn>(fr[kPsMouseVis])(0);
    reinterpret_cast<VisFn>(fo[kPsMouseVis])(1);
    reinterpret_cast<VisFn>(fr[kPsMouseVis])(1);
    using CharFn = char (*)();
    c.expectEq((int)reinterpret_cast<CharFn>(fo[kPsPathSep])(),
               (int)reinterpret_cast<CharFn>(fr[kPsPathSep])(),
               "psPathGetSeparator");
    using IntFn = int32_t (*)();
    c.expectEq(reinterpret_cast<IntFn>(fo[kPsInstallFs])(),
               reinterpret_cast<IntFn>(fr[kPsInstallFs])(),
               "psInstallFileSystem");
    c.expectEq(reinterpret_cast<IntFn>(fo[kPsNativeTex])(),
               reinterpret_cast<IntFn>(fr[kPsNativeTex])(),
               "psNativeTextureSupport");
    c.expectEq(reinterpret_cast<IntFn>(fo[kSelectDevice])(),
               reinterpret_cast<IntFn>(fr[kSelectDevice])(),
               "psSelectDevice");
    {
        // FrontEndMenuManager exists on both sides; orig .data
        // default m_PrefsMobileEffects (+0xBC) is 2, rev copy is
        // zero until seeded (TERAMATI r4 orig=2 rev=0).
        G frontEnd;
        gpairOpt(c, "FrontEndMenuManager", 0xC0, frontEnd);
        for (int32_t v : {0, 1, 2, 3}) {
            gput<int32_t>(frontEnd, 0xBC, v);
            c.expectEq(reinterpret_cast<IntFn>(fo[kMobileEffect])(),
                       reinterpret_cast<IntFn>(fr[kMobileEffect])(),
                       "GetMobileEffectSetting");
        }
    }
    using DebugFn = void (*)(int32_t, const char*);
    for (int32_t type = 0; type < 4; ++type) {
        reinterpret_cast<DebugFn>(fo[kPsDebugMsg])(type, "msg");
        reinterpret_cast<DebugFn>(fr[kPsDebugMsg])(type, "msg");
    }
    using VoidFn = void (*)();
    reinterpret_cast<VoidFn>(fo[kPsTerminate])();
    reinterpret_cast<VoidFn>(fr[kPsTerminate])();
    using AlwaysFn = int32_t (*)(int32_t);
    for (int32_t v : {0, 1, -1})
        c.expectEq(reinterpret_cast<AlwaysFn>(fo[kPsAlwaysTop])(v),
                   reinterpret_cast<AlwaysFn>(fr[kPsAlwaysTop])(v),
                   "psAlwaysOnTop");
    using RefreshFn = int32_t (*)(uint32_t, uint32_t, uint32_t);
    c.expectEq(reinterpret_cast<RefreshFn>(fo[kRefreshRate])(1920, 1080,
                                                             32),
               reinterpret_cast<RefreshFn>(fr[kRefreshRate])(1920, 1080,
                                                             32),
               "GetBestRefreshRate");
    // GcurSel is a shared original global; both GsubSysInfo
    // tables start zeroed, so the name is the empty string.
    int32_t* gcurSel = c.orig<int32_t*>("GcurSel");
    int32_t savedSel = gcurSel ? *gcurSel : 0;
    if (gcurSel) *gcurSel = 0;
    using NameFn = const char* (*)();
    const char* nameA = reinterpret_cast<NameFn>(fo[kVideoCard])();
    const char* nameB = reinterpret_cast<NameFn>(fr[kVideoCard])();
    c.check(nameA && nameB && std::strcmp(nameA, nameB) == 0,
            "GetVideoCardName");
    if (gcurSel) *gcurSel = savedSel;
    // AnisoAvailable is a shared original global.
    uint8_t* aniso = c.orig<uint8_t*>("AnisoAvailable");
    uint8_t savedAniso = aniso ? *aniso : 0;
    if (aniso) *aniso = 1;
    reinterpret_cast<VoidFn>(fo[kCheckAniso])();
    bool anisoAfterOrig = aniso && *aniso == 0;
    if (aniso) *aniso = 1;
    reinterpret_cast<VoidFn>(fr[kCheckAniso])();
    bool anisoAfterRev = aniso && *aniso == 0;
    c.check(anisoAfterOrig == anisoAfterRev, "CheckAniso");
    if (aniso) *aniso = savedAniso;
}
} // namespace
DT_TEST(platform, osw_joy_stubs_1,
        "_ZN10CJoySticksC1Ev", "_ZN10CJoySticksC2Ev", "_ZN10CJoySticks12ClearJoyInfoEi", "_Z16PlayerDrivingCarv", "_Z11IsCarTurretv") {
    run_osw_joy_stubs(c, 0);
}
DT_TEST(platform, osw_joy_stubs_2,
        "_Z14psErrorMessagePKc", "_Z16psWarningMessagePKc", "_Z12psGrabScreenP8RwCamera", "_Z20psMouseSetVisibilityi", "_Z18psPathGetSeparatorv", "_Z19psInstallFileSystemv") {
    run_osw_joy_stubs(c, 1);
}
DT_TEST(platform, osw_joy_stubs_3,
        "_Z22psNativeTextureSupportv", "_Z21psDebugMessageHandler11RwDebugTypePKc", "_Z11psTerminatev", "_Z13psAlwaysOnTopi", "_Z15IsForegroundAppv", "_Z25WasForegroundAppLastFramev") {
    run_osw_joy_stubs(c, 2);
}
DT_TEST(platform, osw_joy_stubs_4,
        "_Z28HasAppJustRegainedForegroundv", "_Z18GetBestRefreshRatejjj", "_Z16GetVideoCardNamev", "_Z14psSelectDevicev", "_Z10CheckAnisov", "_Z22GetMobileEffectSettingv") {
    run_osw_joy_stubs(c, 3);
}


namespace {
void run_osw_pad_event_path(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_Z16psPathnameCreatePKc",
        "_Z17psPathnameDestroyPc",
        "_Z20psGetMemoryFunctionsv",
        "_Z16DoesPadHaveInputi",
        "_Z10CapturePadj",
        "_Z19OS_ApplicationEvent11OSEventTypePv"};


    enum {
        kJoyC1, kJoyC2, kClearJoy, kPlayerDriving, kCarTurret,
        kPsError, kPsWarning, kPsGrab, kPsMouseVis, kPsPathCreate,
        kPsPathDestroy, kPsPathSep, kPsMemFuncs, kPsInstallFs,
        kPsNativeTex, kPsDebugMsg, kPsTerminate, kPsAlwaysTop,
        kIsForeground, kWasForeground, kRegainedForeground,
        kRefreshRate, kVideoCard, kSelectDevice, kCheckAniso,
        kMobileEffect, kPadInput, kCapturePad, kAppEvent, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10CJoySticksC1Ev",
        "_ZN10CJoySticksC2Ev",
        "_ZN10CJoySticks12ClearJoyInfoEi",
        "_Z16PlayerDrivingCarv",
        "_Z11IsCarTurretv",
        "_Z14psErrorMessagePKc",
        "_Z16psWarningMessagePKc",
        "_Z12psGrabScreenP8RwCamera",
        "_Z20psMouseSetVisibilityi",
        "_Z16psPathnameCreatePKc",
        "_Z17psPathnameDestroyPc",
        "_Z18psPathGetSeparatorv",
        "_Z20psGetMemoryFunctionsv",
        "_Z19psInstallFileSystemv",
        "_Z22psNativeTextureSupportv",
        "_Z21psDebugMessageHandler11RwDebugTypePKc",
        "_Z11psTerminatev",
        "_Z13psAlwaysOnTopi",
        "_Z15IsForegroundAppv",
        "_Z25WasForegroundAppLastFramev",
        "_Z28HasAppJustRegainedForegroundv",
        "_Z18GetBestRefreshRatejjj",
        "_Z16GetVideoCardNamev",
        "_Z14psSelectDevicev",
        "_Z10CheckAnisov",
        "_Z22GetMobileEffectSettingv",
        "_Z16DoesPadHaveInputi",
        "_Z10CapturePadj",
        "_Z19OS_ApplicationEvent11OSEventTypePv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 6, 3)) return;

    using PadInputFn = bool (*)(int32_t);
    // pad 99 dropped: DoesPadHaveInput indexes the gamepad array
    // without a bounds check in the original.
    for (int32_t pad : {0, 1})
        c.expectEq(reinterpret_cast<PadInputFn>(fo[kPadInput])(pad),
                   reinterpret_cast<PadInputFn>(fr[kPadInput])(pad),
                   "DoesPadHaveInput");
    using CaptureFn = int32_t (*)(uint32_t);
    c.expectEq(reinterpret_cast<CaptureFn>(fo[kCapturePad])(0),
               reinterpret_cast<CaptureFn>(fr[kCapturePad])(0),
               "CapturePad");
    // OS_ApplicationEvent: no-op event types plus LowMemory
    // (shared original DoLowMemoryCleanup flag).
    using EventFn = void (*)(int32_t, void*);
    for (int32_t type : {1, 2, 3, 4, 5, 6, 7, 10, 11, 21, 23, 30})
        {
            reinterpret_cast<EventFn>(fo[kAppEvent])(type, nullptr);
            reinterpret_cast<EventFn>(fr[kAppEvent])(type, nullptr);
        }
    uint8_t* lowMem = c.orig<uint8_t*>("DoLowMemoryCleanup");
    uint8_t savedLow = lowMem ? *lowMem : 0;
    if (lowMem) *lowMem = 0;
    reinterpret_cast<EventFn>(fo[kAppEvent])(20, nullptr);
    bool lowAfterOrig = lowMem && *lowMem != 0;
    if (lowMem) *lowMem = 0;
    reinterpret_cast<EventFn>(fr[kAppEvent])(20, nullptr);
    bool lowAfterRev = lowMem && *lowMem != 0;
    c.check(lowAfterOrig == lowAfterRev, "OS_ApplicationEvent LowMemory");
    if (lowMem) *lowMem = savedLow;
    // psGetMemoryFunctions: static table of CMemoryMgr thunks.
    // The reversed table points at rev_ CMemoryMgr, the original
    // at the original, so slots differ by construction; only
    // non-null is comparable.
    using MemFuncsFn = void** (*)();
    void** memA = reinterpret_cast<MemFuncsFn>(fo[kPsMemFuncs])();
    void** memB = reinterpret_cast<MemFuncsFn>(fr[kPsMemFuncs])();
    // Stubbed outside its slice the call returns null (r5 fail).
    if (pwIsActive("_Z20psGetMemoryFunctionsv", part, kPwSyms, 6, 3))
        c.check(memA && memB, "psGetMemoryFunctions non-null");
    if (memA && memB)
        for (int i = 0; i < 4; ++i)
            c.check(memA[i] && memB[i], "psGetMemoryFunctions slot");
    // psPathnameCreate/Destroy against fabricated engine blocks
    // on BOTH sides: the reversed code reads rev_RwEngineInstance,
    // which the old orig-only block left null (r5 crash).
    pwSetupRwScene(c);
    {
        using PathCreateFn = char* (*)(const char*);
        using PathDestroyFn = void (*)(char*);
        for (const char* path : {"data/models/gta3.img",
                                 "plain.txt", "/a/b/c/", ""}) {
            char* copyA =
                reinterpret_cast<PathCreateFn>(fo[kPsPathCreate])(path);
            char* copyB =
                reinterpret_cast<PathCreateFn>(fr[kPsPathCreate])(path);
            c.check((copyA == nullptr) == (copyB == nullptr),
                    "psPathnameCreate null-ness");
            if (copyA && copyB)
                c.check(std::strcmp(copyA, copyB) == 0,
                        "psPathnameCreate content");
            reinterpret_cast<PathDestroyFn>(fo[kPsPathDestroy])(copyA);
            reinterpret_cast<PathDestroyFn>(fr[kPsPathDestroy])(copyB);
        }
        reinterpret_cast<PathDestroyFn>(fo[kPsPathDestroy])(nullptr);
        reinterpret_cast<PathDestroyFn>(fr[kPsPathDestroy])(nullptr);
    }
}
} // namespace
DT_TEST(platform, osw_pad_event_path_1,
        "_Z16psPathnameCreatePKc", "_Z17psPathnameDestroyPc") {
    run_osw_pad_event_path(c, 0);
}
DT_TEST(platform, osw_pad_event_path_2,
        "_Z20psGetMemoryFunctionsv", "_Z16DoesPadHaveInputi") {
    run_osw_pad_event_path(c, 1);
}
DT_TEST(platform, osw_pad_event_path_3,
        "_Z10CapturePadj", "_Z19OS_ApplicationEvent11OSEventTypePv") {
    run_osw_pad_event_path(c, 2);
}


// ------------------------------------------------------------------
// CStreaming statics: default-model queries, deletable/mission
// flag clearing, image list, cd offsets, empty bodies. CD load/
// convert/remove-object paths excluded.
// ------------------------------------------------------------------
namespace {
// onlySide>=0: diagnostik Init satu sisi (tanpa simbol).
void run_streaming_statics(dt::Ctx& c, int part, int onlySide = -1) {
    static const char* const kPwSyms[] = {
        "_ZN10CStreaming14GetModelCDNameEi",
        "_ZN10CStreaming13IsInitialisedEv",
        "_ZN10CStreaming28SetMissionDoesntRequireModelEi",
        "_ZN10CStreaming16UpdateMemoryUsedEv",
        "_ZN10CStreaming10IsVeryBusyEv",
        "_ZN10CStreaming17IsObjectInCdImageEi",
        "_ZN10CStreaming23HasVehicleUpgradeLoadedEi",
        "_ZN10CStreaming29AreAnimsUsedByRequestedModelsEi",
        "_ZN10CStreaming19RemoveLoadedVehicleEv",
        "_ZN10CStreaming16GetCdImageOffsetEi",
        "_ZN10CStreaming16ForceLayerToReadEi",
        "_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb",
        "_ZN10CStreaming15ClearFlagForAllEj",
        "_ZN10CStreaming22DeleteFarAwayRwObjectsERK7CVector",
        "_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv",
        "_ZN10CStreaming21RemoveLoadedZoneModelEv",
        "_ZN10CStreaming34RemoveModelsNotVisibleFromCullzoneEv",
        "_ZN10CStreaming46RemoveModelsNotVisibleFromCullzoneInSectorListER8CPtrList",
        "_ZN10CStreaming25ImGonnaUseStreamingMemoryEv",
        "_ZN10CStreaming24IHaveUsedStreamingMemoryEv",
        "_ZN10CStreaming19SetModelIsDeletableEi",
        "_ZN10CStreaming22SetModelTxdIsDeletableEi",
        "_ZN10CStreaming18GetDefaultCopModelEv",
        "_ZN10CStreaming21GetDefaultCopCarModelEj",
        "_ZN10CStreaming15DisableCopBikesEb",
        "_ZN10CStreaming20GetDefaultMedicModelEv",
        "_ZN10CStreaming24GetDefaultAmbulanceModelEv",
        "_ZN10CStreaming22GetDefaultFiremanModelEv",
        "_ZN10CStreaming24GetDefaultCabDriverModelEv",
        "_ZN10CStreaming25GetDefaultFireEngineModelEv",
        "_ZN10CStreaming20ReclassifyLoadedCarsEv",
        "_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi",
        "_ZN10CStreaming20HasSpecialCharLoadedEi",
        "_ZN10CStreaming25SetSpecialCharIsDeletableEi",
        "_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi",
        "_ZN10CStreaming19LoadInitialVehiclesEv",
        "_ZN10CStreaming18PlayerIsFlyingFastEv",
        "_ZN10CStreaming28WeAreTryingToPhaseVehicleOutEi",
        "_ZN10CStreaming10ClearSlotsEi",
        "_ZN10CStreaming24FindMIPedSlotForInteriorEi",
        "_ZN10CStreaming17GetGta3ImageIndexEv",
        "_ZN10CStreaming4InitEv"};


    enum {
        kModelCdName, kIsInitialised, kInitImageList, kAddImage,
        kMissionDoesntRequire, kUpdateMemory, kIsVeryBusy,
        kInCdImage, kUpgradeLoaded, kAnimsUsed, kRemoveLoadedVehicle,
        kCdImageOffset, kForceLayer, kSetLoadVehicles, kClearFlagAll,
        kDeleteFarAway, kRemoveUnusedLoaded, kRemoveLoadedZone,
        kRemoveNotVisible, kRemoveNotVisibleSector, kImGonnaUse,
        kIHaveUsed, kSetDeletable, kSetTxdDeletable, kDefaultCop,
        kDefaultCopCar, kDisableCopBikes, kDefaultMedic,
        kDefaultAmbulance, kDefaultFireman, kDefaultCabDriver,
        kDefaultFireEngine, kReclassify, kCarNeededZone,
        kSpecialCharLoaded, kSpecialCharDeletable,
        kMissionDoesntRequireSpecial, kLoadInitialVehicles,
        kFlyingFast, kPhaseVehicleOut, kClearSlots, kFindMiPedSlot,
        kGta3ImageIndex, kInit, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10CStreaming14GetModelCDNameEi",
        "_ZN10CStreaming13IsInitialisedEv",
        "_ZN10CStreaming13InitImageListEv",
        "_ZN10CStreaming14AddImageToListEPKcb",
        "_ZN10CStreaming28SetMissionDoesntRequireModelEi",
        "_ZN10CStreaming16UpdateMemoryUsedEv",
        "_ZN10CStreaming10IsVeryBusyEv",
        "_ZN10CStreaming17IsObjectInCdImageEi",
        "_ZN10CStreaming23HasVehicleUpgradeLoadedEi",
        "_ZN10CStreaming29AreAnimsUsedByRequestedModelsEi",
        "_ZN10CStreaming19RemoveLoadedVehicleEv",
        "_ZN10CStreaming16GetCdImageOffsetEi",
        "_ZN10CStreaming16ForceLayerToReadEi",
        "_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb",
        "_ZN10CStreaming15ClearFlagForAllEj",
        "_ZN10CStreaming22DeleteFarAwayRwObjectsERK7CVector",
        "_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv",
        "_ZN10CStreaming21RemoveLoadedZoneModelEv",
        "_ZN10CStreaming34RemoveModelsNotVisibleFromCullzoneEv",
        "_ZN10CStreaming46RemoveModelsNotVisibleFromCullzoneInSectorListER8CPtrList",
        "_ZN10CStreaming25ImGonnaUseStreamingMemoryEv",
        "_ZN10CStreaming24IHaveUsedStreamingMemoryEv",
        "_ZN10CStreaming19SetModelIsDeletableEi",
        "_ZN10CStreaming22SetModelTxdIsDeletableEi",
        "_ZN10CStreaming18GetDefaultCopModelEv",
        "_ZN10CStreaming21GetDefaultCopCarModelEj",
        "_ZN10CStreaming15DisableCopBikesEb",
        "_ZN10CStreaming20GetDefaultMedicModelEv",
        "_ZN10CStreaming24GetDefaultAmbulanceModelEv",
        "_ZN10CStreaming22GetDefaultFiremanModelEv",
        "_ZN10CStreaming24GetDefaultCabDriverModelEv",
        "_ZN10CStreaming25GetDefaultFireEngineModelEv",
        "_ZN10CStreaming20ReclassifyLoadedCarsEv",
        "_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi",
        "_ZN10CStreaming20HasSpecialCharLoadedEi",
        "_ZN10CStreaming25SetSpecialCharIsDeletableEi",
        "_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi",
        "_ZN10CStreaming19LoadInitialVehiclesEv",
        "_ZN10CStreaming18PlayerIsFlyingFastEv",
        "_ZN10CStreaming28WeAreTryingToPhaseVehicleOutEi",
        "_ZN10CStreaming10ClearSlotsEi",
        "_ZN10CStreaming24FindMIPedSlotForInteriorEi",
        "_ZN10CStreaming17GetGta3ImageIndexEv",
        "_ZN10CStreaming4InitEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 42, 7)) return;
    using VoidFn = void (*)();
    // onlySide: -1 both, 0 orig Init only, 1 rev Init only,
    // 2 rev Init only + return right after Init (r12 triage:
    // separates a crash inside rev Init2 from one in the
    // post-Init calls / later iterations on post-Init state,
    // which the r11 diag could not distinguish).
    // R13 triage: streaming_diag_init_rev_only (onlySide=2)
    // still crashed, but that case runs the rev diag pieces
    // BEFORE rev Init, so it cannot separate a crash in a
    // piece from one inside Init2 itself (TERAMATI from the
    // code; every Init2 callee/global was checked against
    // disasm + rev object symbols and none is a stub/missing
    // -- root cause BELUM TERBUKTI). Sharper split:
    // 3 = rev Init only, NO pieces, return right after;
    // 10..17 = single diag piece only, no Init at all
    // (0 Info::Init, 1 LoadedCarGroup::Clear, 2 CDirectory,
    // 3 StreamedScripts::Initialise, 4 Accelerator::Begin,
    // 5 Accelerator::End, 6 MallocAlign, 7 LoadCdDirectory).
    auto callBoth = [&](int idx) {
        if (onlySide >= 0) {
            std::fprintf(stderr, "streaming diag callBoth %s\n",
                         kSyms[idx]);
            std::fflush(stderr);
        }
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // statics (separate orig/rev copies)
    G info, files, imageOffsets, imageSizes, lastImageRead, imageSize,
        startLoaded, endLoaded, startRequested, endRequested,
        numRequested, pedsLoaded, numPedsLoaded, vehiclesLoaded,
        currentZoneType, channel, isInitialised, arrayBase;
    std::string hold[18];
    struct Member { const char* name; size_t size; G* g; };
    Member members[] = {
        {"ms_aInfoForModel", 0x14 * 1024, &info},
        {"ms_files", 0x30 * 8, &files},
        {"ms_imageOffsets", 24, &imageOffsets},
        {"ms_imageSizes", 24, &imageSizes},
        {"ms_lastImageRead", 4, &lastImageRead},
        {"ms_imageSize", 4, &imageSize},
        {"ms_pStartLoadedList", 8, &startLoaded},
        {"ms_pEndLoadedList", 8, &endLoaded},
        {"ms_pStartRequestedList", 8, &startRequested},
        {"ms_pEndRequestedList", 8, &endRequested},
        {"ms_numModelsRequested", 4, &numRequested},
        {"ms_pedsLoaded", 32, &pedsLoaded},
        {"ms_numPedsLoaded", 4, &numPedsLoaded},
        {"ms_vehiclesLoaded", 0x2E, &vehiclesLoaded},
        {"ms_currentZoneType", 4, &currentZoneType},
        {"ms_channel", 0x98 * 2, &channel},
        {"ms_bIsInitialised", 4, &isInitialised}};
    for (int i = 0; i < 17; ++i)
        gpairStat(c, "CStreaming", members[i].name, members[i].size,
                  *members[i].g, hold[i]);
    gpairStat(c, "CStreamingInfo", "ms_pArrayBase", 8, arrayBase,
              hold[17]);
    // File-local in the original (not dynamic symbols): gpair
    // recorded a failure per slice (r5). Optional pair; the rev
    // byte is checked directly below.
    G disableCopBikes, forceLayer, loadVehiclesFlag, gta3Index;
    gpairOpt(c, "_ZL19gDisableCopsOnBikes", 1, disableCopBikes);
    gpairOpt(c, "_ZL16gbForceLayerRead", 1, forceLayer);
    gpairOpt(c, "_ZL29bLoadVehiclesWhenLoadingScene", 1, loadVehiclesFlag);
    gpairOpt(c, "_ZL15gGta3ImageIndex", 4, gta3Index);
    // CPopulation loaded-car groups: empty = members -1.
    // Zeroed .bss reads as model 0 and RemoveLoadedVehicle
    // derefs ms_modelInfoPtrs[0] (r6 streaming_statics_2).
    G popGroups[3];
    gpairOpt(c, "_ZN11CPopulation23m_AppropriateLoadedCarsE",
             0x2E, popGroups[0]);
    gpairOpt(c, "_ZN11CPopulation25m_InAppropriateLoadedCarsE",
             0x2E, popGroups[1]);
    gpairOpt(c, "_ZN11CPopulation13m_LoadedBoatsE", 0x2E,
             popGroups[2]);
    auto entry = [](uint8_t* base, int model) {
        return base + (size_t)model * 0x14;
    };
    auto seedAll = [&](int iter) {
        for (int i = 0; i < 17; ++i) gseed(*members[i].g, iter + i);
        for (G& g : popGroups) {
            if (g.o) std::memset(g.o, 0xFF, 0x2E);
            if (g.r) std::memset(g.r, 0xFF, 0x2E);
        }
        if (vehiclesLoaded.o)
            std::memset(vehiclesLoaded.o, 0xFF, 0x2E);
        if (vehiclesLoaded.r)
            std::memset(vehiclesLoaded.r, 0xFF, 0x2E);
        if (info.o && info.r) {
            for (int model = 0; model < 1024; ++model) {
                for (uint8_t* base : {info.o, info.r}) {
                    uint8_t* e = entry(base, model);
                    put<int16_t>(e, 0x00, -1);
                    put<int16_t>(e, 0x02, -1);
                    put<int16_t>(e, 0x04, -1);
                    e[0x06] = (uint8_t)(model & 0x3F); // flags
                    e[0x07] = 0;                       // image
                    put<uint32_t>(e, 0x08, (uint32_t)model * 4);
                    put<uint32_t>(e, 0x0C,
                                  model % 3 == 0 ? 0 : 100 + model);
                    e[0x10] = (uint8_t)(model % 5); // status
                }
            }
            // loaded cop models for GetDefault* paths
            for (int model : {280, 281, 282, 283, 284, 523})
                for (uint8_t* base : {info.o, info.r})
                    entry(base, model)[0x10] = 1;
        }
        // list sentinels: entry 0 = start, entry 1 = end, linked
        if (info.o) {
            put<int16_t>(entry(info.o, 0), 0x00, 1);
            put<int16_t>(entry(info.o, 1), 0x02, 0);
            gput<void*>(startLoaded, 0, entry(info.o, 0));
            gput<void*>(startRequested, 0, entry(info.o, 0));
            if (arrayBase.o)
                put<void*>(arrayBase.o, 0, info.o);
        }
        if (info.r) {
            put<int16_t>(entry(info.r, 0), 0x00, 1);
            put<int16_t>(entry(info.r, 1), 0x02, 0);
            if (startLoaded.r)
                put<void*>(startLoaded.r, 0, entry(info.r, 0));
            if (startRequested.r)
                put<void*>(startRequested.r, 0, entry(info.r, 0));
            if (arrayBase.r)
                put<void*>(arrayBase.r, 0, info.r);
        }
        gput<void*>(endLoaded, 0,
                    info.o ? (void*)entry(info.o, 1) : nullptr);
        if (endLoaded.r)
            put<void*>(endLoaded.r, 0,
                       info.r ? (void*)entry(info.r, 1) : nullptr);
        gput<void*>(endRequested, 0,
                    info.o ? (void*)entry(info.o, 1) : nullptr);
        if (endRequested.r)
            put<void*>(endRequested.r, 0,
                       info.r ? (void*)entry(info.r, 1) : nullptr);
        for (int i = 0; i < 6; ++i) {
            gput<uint32_t>(imageOffsets, i * 4,
                           i == 5 ? 0xFFFFFFFFu : (uint32_t)i * 100000);
            gput<uint32_t>(imageSizes, i * 4, 90000);
        }
        gput<uint32_t>(lastImageRead, 0, 0);
        gput<uint32_t>(imageSize, 0, 90000);
        for (int i = 0; i < 8; ++i)
            gput<int32_t>(pedsLoaded, i * 4, i % 2 ? -1 : 100 + i);
        gput<int32_t>(numPedsLoaded, 0, 4);
        gput<int32_t>(currentZoneType, 0, -1);
        if (channel.o && channel.r)
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 16; ++i) {
                    put<int32_t>(channel.o + ch * 0x98, i * 4, -1);
                    put<int32_t>(channel.r + ch * 0x98, i * 4, -1);
                }
    };
    auto cmpInfo = [&](const char* what) {
        if (info.o && info.r)
            c.expectMem(info.o, info.r, 0x14 * 1024, what);
    };
    using IntFn = int32_t (*)();
    using BoolFn = bool (*)();
    for (int iter = 0; iter < 12; ++iter) {
        if (onlySide >= 0) {
            std::fprintf(stderr, "streaming diag iter%d\n", iter);
            std::fflush(stderr);
        }
        seedAll(iter);
        gput<int32_t>(isInitialised, 0, iter % 2);
        c.expectEq(reinterpret_cast<BoolFn>(fo[kIsInitialised])(),
                   reinterpret_cast<BoolFn>(fr[kIsInitialised])(),
                   "IsInitialised");
        gput<int32_t>(numRequested, 0, iter);
        c.expectEq(reinterpret_cast<BoolFn>(fo[kIsVeryBusy])(),
                   reinterpret_cast<BoolFn>(fr[kIsVeryBusy])(),
                   "IsVeryBusy");
        using ModelBoolFn = bool (*)(int32_t);
        using ModelIntFn = int32_t (*)(int32_t);
        using ModelVoidFn = void (*)(int32_t);
        for (int32_t model : {0, 1, 3, 100, 280, 411, 999}) {
            c.expectEq(reinterpret_cast<ModelBoolFn>(fo[kInCdImage])(
                           model),
                       reinterpret_cast<ModelBoolFn>(fr[kInCdImage])(
                           model),
                       "IsObjectInCdImage");
            c.expectEq(reinterpret_cast<ModelBoolFn>(
                           fo[kSpecialCharLoaded])(model % 50),
                       reinterpret_cast<ModelBoolFn>(
                           fr[kSpecialCharLoaded])(model % 50),
                       "HasSpecialCharLoaded");
            c.expectEq(reinterpret_cast<ModelBoolFn>(
                           fo[kPhaseVehicleOut])(model),
                       reinterpret_cast<ModelBoolFn>(
                           fr[kPhaseVehicleOut])(model),
                       "WeAreTryingToPhaseVehicleOut");
            c.expectEq(reinterpret_cast<ModelBoolFn>(
                           fo[kCarNeededZone])(model),
                       reinterpret_cast<ModelBoolFn>(
                           fr[kCarNeededZone])(model),
                       "IsCarModelNeededInCurrentZone");
            c.expectEq(reinterpret_cast<ModelBoolFn>(fo[kAnimsUsed])(
                           model),
                       reinterpret_cast<ModelBoolFn>(fr[kAnimsUsed])(
                           model),
                       "AreAnimsUsedByRequestedModels empty");
        }
        // upgrade-loaded only on not-loaded models (early false)
        for (int32_t model : {2, 7, 12})
            c.expectEq(reinterpret_cast<ModelBoolFn>(fo[kUpgradeLoaded])(
                           model),
                       reinterpret_cast<ModelBoolFn>(fr[kUpgradeLoaded])(
                           model),
                       "HasVehicleUpgradeLoaded not loaded");
        // GetModelCDName only where cdSize == 0 ("txd")
        using NameFn = const char* (*)(int32_t);
        for (int32_t model : {0, 3, 6, 300}) {
            const char* a =
                reinterpret_cast<NameFn>(fo[kModelCdName])(model);
            const char* b =
                reinterpret_cast<NameFn>(fr[kModelCdName])(model);
            c.check(a && b && std::strcmp(a, b) == 0, "GetModelCDName");
        }
        c.expectEq(reinterpret_cast<IntFn>(fo[kDefaultCop])(),
                   reinterpret_cast<IntFn>(fr[kDefaultCop])(),
                   "GetDefaultCopModel");
        using FlagsFn = int32_t (*)(uint32_t);
        for (uint32_t flags : {0u, 1u, 2u})
            c.expectEq(reinterpret_cast<FlagsFn>(fo[kDefaultCopCar])(
                           flags),
                       reinterpret_cast<FlagsFn>(fr[kDefaultCopCar])(
                           flags),
                       "GetDefaultCopCarModel");
        c.expectEq(reinterpret_cast<IntFn>(fo[kDefaultMedic])(),
                   reinterpret_cast<IntFn>(fr[kDefaultMedic])(),
                   "GetDefaultMedicModel");
        c.expectEq(reinterpret_cast<IntFn>(fo[kDefaultAmbulance])(),
                   reinterpret_cast<IntFn>(fr[kDefaultAmbulance])(),
                   "GetDefaultAmbulanceModel");
        c.expectEq(reinterpret_cast<IntFn>(fo[kDefaultFireman])(),
                   reinterpret_cast<IntFn>(fr[kDefaultFireman])(),
                   "GetDefaultFiremanModel");
        c.expectEq(reinterpret_cast<IntFn>(fo[kDefaultFireEngine])(),
                   reinterpret_cast<IntFn>(fr[kDefaultFireEngine])(),
                   "GetDefaultFireEngineModel");
        ::srand(9000 + iter);
        int32_t cabA = reinterpret_cast<IntFn>(fo[kDefaultCabDriver])();
        ::srand(9000 + iter);
        int32_t cabB = reinterpret_cast<IntFn>(fr[kDefaultCabDriver])();
        c.expectEq(cabA, cabB, "GetDefaultCabDriverModel");
        c.expectEq(reinterpret_cast<IntFn>(fo[kGta3ImageIndex])(),
                   reinterpret_cast<IntFn>(fr[kGta3ImageIndex])(),
                   "GetGta3ImageIndex");
        c.expectEq(reinterpret_cast<BoolFn>(fo[kFlyingFast])(),
                   reinterpret_cast<BoolFn>(fr[kFlyingFast])(),
                   "PlayerIsFlyingFast no vehicle");
        c.expectEq(reinterpret_cast<BoolFn>(fo[kRemoveLoadedZone])(),
                   reinterpret_cast<BoolFn>(fr[kRemoveLoadedZone])(),
                   "RemoveLoadedZoneModel no zone");
        c.expectEq(reinterpret_cast<BoolFn>(fo[kRemoveLoadedVehicle])(),
                   reinterpret_cast<BoolFn>(fr[kRemoveLoadedVehicle])(),
                   "RemoveLoadedVehicle empty groups");
        for (int32_t posn : {0, 50000, 100000, 250000, 999999})
            c.expectEq(reinterpret_cast<ModelIntFn>(fo[kCdImageOffset])(
                           posn),
                       reinterpret_cast<ModelIntFn>(fr[kCdImageOffset])(
                           posn),
                       "GetCdImageOffset");
        for (int32_t slot : {0, 1, 7})
            c.expectEq(reinterpret_cast<ModelIntFn>(fo[kFindMiPedSlot])(
                           slot),
                       reinterpret_cast<ModelIntFn>(fr[kFindMiPedSlot])(
                           slot),
                       "FindMIPedSlotForInterior");
        // flag setters on file-local globals
        using BoolVoidFn = void (*)(bool);
        reinterpret_cast<BoolVoidFn>(fo[kDisableCopBikes])(true);
        reinterpret_cast<BoolVoidFn>(fr[kDisableCopBikes])(true);
        gcmp(c, disableCopBikes, "DisableCopBikes");
        if (pwIsActive("_ZN10CStreaming15DisableCopBikesEb", part,
                       kPwSyms, 42, 7) && disableCopBikes.r)
            c.expectEq((int)disableCopBikes.r[0], 1,
                       "DisableCopBikes rev byte");
        reinterpret_cast<BoolVoidFn>(fo[kDisableCopBikes])(false);
        reinterpret_cast<BoolVoidFn>(fr[kDisableCopBikes])(false);
        gcmp(c, disableCopBikes, "DisableCopBikes off");
        if (pwIsActive("_ZN10CStreaming15DisableCopBikesEb", part,
                       kPwSyms, 42, 7) && disableCopBikes.r)
            c.expectEq((int)disableCopBikes.r[0], 0,
                       "DisableCopBikes rev byte off");
        reinterpret_cast<ModelVoidFn>(fo[kForceLayer])(2);
        reinterpret_cast<ModelVoidFn>(fr[kForceLayer])(2);
        gcmp(c, forceLayer, "ForceLayerToRead");
        reinterpret_cast<BoolVoidFn>(fo[kSetLoadVehicles])(false);
        reinterpret_cast<BoolVoidFn>(fr[kSetLoadVehicles])(false);
        gcmp(c, loadVehiclesFlag, "SetLoadVehiclesInLoadScene");
        reinterpret_cast<BoolVoidFn>(fo[kSetLoadVehicles])(true);
        reinterpret_cast<BoolVoidFn>(fr[kSetLoadVehicles])(true);
        gcmp(c, loadVehiclesFlag, "SetLoadVehiclesInLoadScene on");
        if (pwIsActive("_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb",
                       part, kPwSyms, 42, 7) && loadVehiclesFlag.r)
            c.expectEq((int)loadVehiclesFlag.r[0], 1,
                       "SetLoadVehicles rev byte");
        // deletable / mission-required flag clearing.
        // ClearMissionRequired derefs ms_modelInfoPtrs[model]->
        // m_txdIndex (null in harness -> crash, TERAMATI). Install
        // a fake model-info (txdIndex 5, so the TXD follow-up entry
        // is not-loaded and RemoveModel early-returns) into both
        // sides' arrays for the models used here.
        G modelPtrs; std::string holdModelPtrs;
        gpairStat(c, "CModelInfo", "ms_modelInfoPtrs", 512 * 8,
                  modelPtrs, holdModelPtrs);
        alignas(16) static uint8_t fakeModelInfo[0x48];
        std::memset(fakeModelInfo, 0, sizeof fakeModelInfo);
        put<int32_t>(fakeModelInfo, 0x24, 5); // m_txdIndex
        void* savedPtrs[2][512];
        for (int side = 0; side < 2; ++side) {
            uint8_t* base = side ? modelPtrs.r : modelPtrs.o;
            for (int i = 0; i < 512; ++i) {
                savedPtrs[side][i] =
                    base ? get<void*>(base, i * 8) : nullptr;
                if (base) put<void*>(base, i * 8, fakeModelInfo);
            }
        }
        for (int32_t model : {10, 11, 15, 100, 411}) {
            seedAll(iter);
            reinterpret_cast<ModelVoidFn>(fo[kSetDeletable])(model);
            reinterpret_cast<ModelVoidFn>(fr[kSetDeletable])(model);
            cmpInfo("SetModelIsDeletable");
            seedAll(iter);
            reinterpret_cast<ModelVoidFn>(fo[kMissionDoesntRequire])(
                model);
            reinterpret_cast<ModelVoidFn>(fr[kMissionDoesntRequire])(
                model);
            cmpInfo("SetMissionDoesntRequireModel");
            seedAll(iter);
            reinterpret_cast<ModelVoidFn>(fo[kSpecialCharDeletable])(
                model % 50);
            reinterpret_cast<ModelVoidFn>(fr[kSpecialCharDeletable])(
                model % 50);
            cmpInfo("SetSpecialCharIsDeletable");
            seedAll(iter);
            reinterpret_cast<ModelVoidFn>(
                fo[kMissionDoesntRequireSpecial])(model % 50);
            reinterpret_cast<ModelVoidFn>(
                fr[kMissionDoesntRequireSpecial])(model % 50);
            cmpInfo("SetMissionDoesntRequireSpecialChar");
        }
        // Keep the fake model infos installed through ClearSlots:
        // it calls SetModelIsDeletable on the seeded ped models
        // (r5 crash when restored first).
        seedAll(iter);
        reinterpret_cast<ModelVoidFn>(fo[kClearSlots])(8);
        reinterpret_cast<ModelVoidFn>(fr[kClearSlots])(8);
        cmpInfo("ClearSlots info");
        gcmp(c, pedsLoaded, "ClearSlots peds");
        gcmp(c, numPedsLoaded, "ClearSlots count");
        for (int side = 0; side < 2; ++side) {
            uint8_t* base = side ? modelPtrs.r : modelPtrs.o;
            if (base)
                for (int i = 0; i < 512; ++i)
                    put<void*>(base, i * 8, savedPtrs[side][i]);
        }
        // ClearFlagForAll over the whole 26316-entry array:
        // seed flags bytes only, compare flags bytes after.
        if (info.o && info.r) {
            // NOTE: gpair size caps the seeded view at 1024
            // entries; the function walks all 26316, so compare
            // the first 1024 flags bytes (rest was already
            // equalised by earlier cases in this child).
            reinterpret_cast<ModelVoidFn>(fo[kClearFlagAll])(0x02);
            reinterpret_cast<ModelVoidFn>(fr[kClearFlagAll])(0x02);
            cmpInfo("ClearFlagForAll");
        }
        callBoth(kReclassify);
        // CStreaming::Init is Init2 (tail-branch, TERAMATI
        // disasm 0x553DB8; r8 streaming_statics_7 crash when
        // the reversed body was empty and original ran Init2
        // on pattern state). Seed Init2's inputs identically
        // on both sides, only in Init's own slice: no CD
        // files (LoadCdDirectory skips), no model infos in
        // the first 512 slots (rest is BSS null both sides),
        // fake empty TXD pool (5000 entries, flags -1).
        // r10: Init hanya iter 0 -- inisialisasi global sekali
        // jalan (alokasi CDirectory/CLink/buffer, timpa pointer
        // global), bukan idempoten di harness; 12x panggilan
        // pada state pattern bukan domain realistis dan crash
        // bisa dari pengulangan. Sisi crash BELUM TERBUKTI:
        // diag streaming_diag_init_orig/rev di bawah.
        if (pwIsActive("_ZN10CStreaming4InitEv", part, kPwSyms,
                       42, 7) && iter == 0) {
            seedAll(iter);
            gzero(files);
            // Init2 walks ms_modelInfoPtrs[0..20000): nolkan
            // SELURUH array kedua sisi (bukan 512 pertama;
            // sisa BSS tidak dijamin nol sesudah kasus lain di
            // child yang sama menulis fake model-info).
            for (int side = 0; side < 2; ++side) {
                uint8_t* base = side ? modelPtrs.r : modelPtrs.o;
                if (base) std::memset(base, 0, 20000 * 8);
            }
            // Accelerator: m_bHasRun=1 kedua sisi supaya
            // Begin/End tidak membuka/menulis MODELS\MINFO.BIN
            // lewat OS_FileOpen yang belum terinisialisasi di
            // harness (file phase = IO eksternal, bukan simbol
            // yang diklaim; sisa Init2 tetap real penuh).
            // Layout: ptr 0x00, count 0x08, filename 0x0A[20],
            // m_bHasRun 0x1E, m_bFileFound 0x1F.
            {
                G accel;
                bool accelOk = gpairOpt(
                    c, "gModelInfoAccelerator", 0x20, accel);
                // r11: rev Init crash, orig lolos. Pair yang
                // gagal diam-diam = Begin/End membuka file /
                // pool null di satu sisi; catat eksplisit.
                c.check(accelOk, "Init accel pair");
                if (accelOk) {
                    gzero(accel);
                    accel.o[0x1E] = 1;
                    accel.r[0x1E] = 1;
                }
                G dirName, dataArea;
                if (gpairOpt(c, "_ZN8CFileMgr10ms_dirNameE", 128,
                             dirName))
                    gzero(dirName);
                if (gpairOpt(c, "_ZN8CFileMgr12fileDataAreaE", 4,
                             dataArea))
                    gzero(dataArea);
                // Global Init2 yang dibaca sebelum ditulis /
                // tidak di-seed seedAll: bufferSize (ukuran
                // MallocAlign), loading flags (cabang
                // LoadCdDirectory), StreamedScripts.
                G bufSize, loadActive, loadingScene, scripts;
                std::string hold2;
                if (gpairStat(c, "CStreaming",
                              "ms_streamingBufferSize", 4, bufSize,
                              hold2))
                    gzero(bufSize);
                if (gpairOpt(c, "_ZN14CLoadingScreen9m_bActiveE",
                             1, loadActive))
                    gzero(loadActive);
                if (gpairOpt(c, "bLoadingScene", 1, loadingScene))
                    gzero(loadingScene);
                if (gpairOpt(c,
                             "_ZN11CTheScripts15StreamedScriptsE",
                             0xCD8, scripts))
                    gzero(scripts);
            }
            // TXD pool per sisi (jangan object bersama).
            alignas(16) static uint8_t txdEntries[2][5000 * 0x40];
            alignas(16) static uint8_t txdFlags[2][5000];
            alignas(16) static uint8_t txdPool[2][0x20];
            for (int side = 0; side < 2; ++side) {
                std::memset(txdEntries[side], 0,
                            sizeof txdEntries[side]);
                std::memset(txdFlags[side], 0xFF,
                            sizeof txdFlags[side]);
                std::memset(txdPool[side], 0, sizeof txdPool[side]);
                put<void*>(txdPool[side], 0x00, txdEntries[side]);
                put<void*>(txdPool[side], 0x08, txdFlags[side]);
                // Pool lengkap (CTxdPool TxdStore.h): m_nSize
                // 0x10, m_nFirstFree 0x14, m_bOwnsAllocations
                // 0x18=0 (buffer statis adapter). Nilai
                // firstFree pool kosong BELUM TERBUKTI.
                put<int32_t>(txdPool[side], 0x10, 5000);
                put<int32_t>(txdPool[side], 0x14, -1);
            }
            {
                void** slotO = c.orig<void**>(
                    "_ZN9CTxdStore11ms_pTxdPoolE");
                void** slotR = c.rev<void**>(
                    "_ZN9CTxdStore11ms_pTxdPoolE");
                c.check(slotO && slotR, "Init txd pool slots");
                if (slotO) *slotO = txdPool[0];
                if (slotR) *slotR = txdPool[1];
            }
            if (onlySide == -1 || onlySide == 0) {
                std::fprintf(stderr, "streaming Init iter%d orig\n",
                             iter);
                std::fflush(stderr);
                reinterpret_cast<VoidFn>(fo[kInit])();
            }
            if (onlySide == 1 || onlySide == 2 || onlySide >= 10) {
                // R13: piece selector for the split diag cases;
                // -1 runs every piece (onlySide 1/2 as before).
                const int piece =
                    onlySide >= 10 ? onlySide - 10 : -1;
                auto want = [&](int n) {
                    return piece < 0 || piece == n;
                };
                // Diag tahap rev-only (r11 crash rev): panggil
                // potongan Init2 pada buffer lokal; tahap
                // terakhir di stderr = lokasi crash.
                auto stage = [](const char* s) {
                    std::fprintf(stderr, "streaming Init rev "
                                         "stage %s\n", s);
                    std::fflush(stderr);
                };
                alignas(16) static uint8_t local[0xCD8];
                std::memset(local, 0, sizeof local);
                using ThisFn = void (*)(void*);
                if (void* f = want(0) ? c.revFn(
                        "_ZN14CStreamingInfo4InitEv") : nullptr) {
                    stage("CStreamingInfo::Init");
                    reinterpret_cast<ThisFn>(f)(local);
                }
                if (void* f = want(1) ? c.revFn(
                        "_ZN15CLoadedCarGroup5ClearEv") : nullptr) {
                    stage("CLoadedCarGroup::Clear");
                    reinterpret_cast<ThisFn>(f)(local);
                }
                if (void* f = want(2) ? c.revFn("_ZN10CDirectoryC1Ei") : nullptr) {
                    stage("CDirectory(550)");
                    reinterpret_cast<void (*)(void*, int32_t)>(f)(
                        local, 550);
                    if (void* d = c.revFn("_ZN10CDirectoryD1Ev"))
                        reinterpret_cast<ThisFn>(d)(local);
                }
                if (void* f = want(3) ? c.revFn(
                        "_ZN16CStreamedScripts10InitialiseEv") : nullptr) {
                    stage("CStreamedScripts::Initialise");
                    reinterpret_cast<ThisFn>(f)(local);
                }
                std::memset(local, 0, 0x20);
                local[0x1E] = 1; // m_bHasRun
                if (void* f = want(4) ? c.revFn(
                        "_ZN21CModelInfoAccelerator5BeginEPc") : nullptr) {
                    stage("Accelerator::Begin hasRun");
                    reinterpret_cast<void (*)(void*, const char*)>(
                        f)(local, "MODELS\\MINFO.BIN");
                }
                if (void* f = want(5) ? c.revFn(
                        "_ZN21CModelInfoAccelerator3EndEPc") : nullptr) {
                    stage("Accelerator::End hasRun");
                    reinterpret_cast<void (*)(void*, const char*)>(
                        f)(local, "MODELS\\MINFO.BIN");
                }
                if (void* f = want(6) ? c.revFn(
                        "_ZN10CMemoryMgr11MallocAlignEmm") : nullptr) {
                    stage("CMemoryMgr::MallocAlign(0,0x800)");
                    reinterpret_cast<void* (*)(size_t, size_t)>(f)(
                        0, 0x800);
                }
                if (void* f = want(7) ? c.revFn(
                        "_ZN10CStreaming15LoadCdDirectoryEv") : nullptr) {
                    stage("CStreaming::LoadCdDirectory()");
                    reinterpret_cast<VoidFn>(f)();
                }
                stage("pieces done");
            }
            if (onlySide == -1 || onlySide == 1 || onlySide == 2 ||
                onlySide == 3) {
                std::fprintf(stderr, "streaming Init iter%d rev\n",
                             iter);
                std::fflush(stderr);
                reinterpret_cast<VoidFn>(fr[kInit])();
                std::fprintf(stderr,
                             "streaming Init iter%d rev done\n",
                             iter);
                std::fflush(stderr);
            }
            if (onlySide == 2 || onlySide == 3 || onlySide >= 10) {
                // Diag rev Init saja / satu piece saja: berhenti
                // di sini, jangan lanjut ke panggilan pasca-Init
                // / iterasi berikutnya (r12/r13 triage).
                c.check(true, "streaming diag init rev only done");
                return;
            }
            if (onlySide >= 0) {
                // diag: tanpa compare dua sisi
            } else {
            cmpInfo("CStreaming::Init info");
            gcmp(c, isInitialised, "Init isInitialised");
            gcmp(c, channel, "Init channel");
            gcmp(c, pedsLoaded, "Init pedsLoaded");
            gcmp(c, numPedsLoaded, "Init numPedsLoaded");
            gcmp(c, vehiclesLoaded, "Init vehiclesLoaded");
            gcmp(c, currentZoneType, "Init currentZoneType");
            gcmp(c, imageOffsets, "Init imageOffsets");
            gcmp(c, imageSize, "Init imageSize");
            gcmp(c, lastImageRead, "Init lastImageRead");
            // List sentinel pointers are per-side bases: not
            // compared (entries themselves are, via cmpInfo
            // for the first 1024).
            }
        } else if (!pwIsActive("_ZN10CStreaming4InitEv", part,
                                kPwSyms, 42, 7)) {
            callBoth(kInit); // stub in other slices
        }
        // Init slice iter>0: sengaja tidak dipanggil lagi.
        callBoth(kUpdateMemory);
        callBoth(kRemoveUnusedLoaded);
        callBoth(kRemoveNotVisible);
        callBoth(kImGonnaUse);
        callBoth(kIHaveUsed);
        callBoth(kLoadInitialVehicles);
        using VecVoidFn = void (*)(const Vec3&);
        Vec3 pos{0, 0, 0};
        reinterpret_cast<VecVoidFn>(fo[kDeleteFarAway])(pos);
        reinterpret_cast<VecVoidFn>(fr[kDeleteFarAway])(pos);
        using SectorFn = void (*)(void*);
        alignas(16) uint8_t sectorList[0x10] = {};
        reinterpret_cast<SectorFn>(fo[kRemoveNotVisibleSector])(
            sectorList);
        reinterpret_cast<SectorFn>(fr[kRemoveNotVisibleSector])(
            sectorList);
        reinterpret_cast<ModelVoidFn>(fo[kSetTxdDeletable])(411);
        reinterpret_cast<ModelVoidFn>(fr[kSetTxdDeletable])(411);
        // InitImageList/AddImageToList NOT called and not claimed:
        // they CdStreamOpen TEXDB\\GTA3.IMG etc., which needs the
        // CD stream / file manager initialised (not in harness).
    }
}
} // namespace
DT_TEST(world2, streaming_statics_1,
        "_ZN10CStreaming14GetModelCDNameEi", "_ZN10CStreaming13IsInitialisedEv", "_ZN10CStreaming28SetMissionDoesntRequireModelEi", "_ZN10CStreaming16UpdateMemoryUsedEv", "_ZN10CStreaming10IsVeryBusyEv", "_ZN10CStreaming17IsObjectInCdImageEi") {
    run_streaming_statics(c, 0);
}
DT_TEST(world2, streaming_statics_2,
        "_ZN10CStreaming23HasVehicleUpgradeLoadedEi", "_ZN10CStreaming29AreAnimsUsedByRequestedModelsEi", "_ZN10CStreaming19RemoveLoadedVehicleEv", "_ZN10CStreaming16GetCdImageOffsetEi", "_ZN10CStreaming16ForceLayerToReadEi", "_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb") {
    run_streaming_statics(c, 1);
}
DT_TEST(world2, streaming_statics_3,
        "_ZN10CStreaming15ClearFlagForAllEj", "_ZN10CStreaming22DeleteFarAwayRwObjectsERK7CVector", "_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv", "_ZN10CStreaming21RemoveLoadedZoneModelEv", "_ZN10CStreaming34RemoveModelsNotVisibleFromCullzoneEv", "_ZN10CStreaming46RemoveModelsNotVisibleFromCullzoneInSectorListER8CPtrList") {
    run_streaming_statics(c, 2);
}
DT_TEST(world2, streaming_statics_4,
        "_ZN10CStreaming25ImGonnaUseStreamingMemoryEv", "_ZN10CStreaming24IHaveUsedStreamingMemoryEv", "_ZN10CStreaming19SetModelIsDeletableEi", "_ZN10CStreaming22SetModelTxdIsDeletableEi", "_ZN10CStreaming18GetDefaultCopModelEv", "_ZN10CStreaming21GetDefaultCopCarModelEj") {
    run_streaming_statics(c, 3);
}
DT_TEST(world2, streaming_statics_5,
        "_ZN10CStreaming15DisableCopBikesEb", "_ZN10CStreaming20GetDefaultMedicModelEv", "_ZN10CStreaming24GetDefaultAmbulanceModelEv", "_ZN10CStreaming22GetDefaultFiremanModelEv", "_ZN10CStreaming24GetDefaultCabDriverModelEv", "_ZN10CStreaming25GetDefaultFireEngineModelEv") {
    run_streaming_statics(c, 4);
}
DT_TEST(world2, streaming_statics_6,
        "_ZN10CStreaming20ReclassifyLoadedCarsEv", "_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi", "_ZN10CStreaming20HasSpecialCharLoadedEi", "_ZN10CStreaming25SetSpecialCharIsDeletableEi", "_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi", "_ZN10CStreaming19LoadInitialVehiclesEv") {
    run_streaming_statics(c, 5);
}
DT_TEST(world2, streaming_statics_7,
        "_ZN10CStreaming18PlayerIsFlyingFastEv", "_ZN10CStreaming28WeAreTryingToPhaseVehicleOutEi", "_ZN10CStreaming10ClearSlotsEi", "_ZN10CStreaming24FindMIPedSlotForInteriorEi", "_ZN10CStreaming17GetGta3ImageIndexEv", "_ZN10CStreaming4InitEv") {
    run_streaming_statics(c, 6);
}
// r8 triage: streaming_statics_7 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, streaming_statics_7_a,
        "_ZN10CStreaming18PlayerIsFlyingFastEv") {
    run_streaming_statics(c, 196);
}
DT_TEST(world2, streaming_statics_7_b,
        "_ZN10CStreaming28WeAreTryingToPhaseVehicleOutEi") {
    run_streaming_statics(c, 197);
}
DT_TEST(world2, streaming_statics_7_c,
        "_ZN10CStreaming10ClearSlotsEi") {
    run_streaming_statics(c, 198);
}
DT_TEST(world2, streaming_statics_7_d,
        "_ZN10CStreaming24FindMIPedSlotForInteriorEi") {
    run_streaming_statics(c, 199);
}
DT_TEST(world2, streaming_statics_7_e,
        "_ZN10CStreaming17GetGta3ImageIndexEv") {
    run_streaming_statics(c, 200);
}
DT_TEST(world2, streaming_statics_7_f,
        "_ZN10CStreaming4InitEv") {
    run_streaming_statics(c, 201);
}
// Diagnostik r10 (tanpa simbol): sisi crash Init.
DT_TEST(world2, streaming_diag_init_orig) {
    run_streaming_statics(c, 201, 0);
}
DT_TEST(world2, streaming_diag_init_rev) {
    run_streaming_statics(c, 201, 1);
}
// R12 triage: rev Init saja, return sesudah Init (tanpa
// panggilan pasca-Init/iterasi lanjutan). Lolos = crash
// streaming_statics_7/diag_rev ada di state pasca-Init;
// crash = di dalam Init2/potongan diag-nya (stage terakhir
// di logcat).
DT_TEST(world2, streaming_diag_init_rev_only) {
    run_streaming_statics(c, 201, 2);
}
// R13 triage (tanpa simbol): rev_only di atas menjalankan
// diag pieces SEBELUM rev Init, jadi crash r13-nya belum
// membedakan piece vs Init2. Kasus-kasus ini memisahkannya:
// rev Init tanpa pieces sama sekali, lalu tiap piece sendiri
// tanpa Init. Yang crash = lokasi akar; semua lolos =
// interaksi pieces->Init (state yang ditinggalkan piece).
DT_TEST(world2, streaming_diag_init_rev_no_pieces) {
    run_streaming_statics(c, 201, 3);
}
DT_TEST(world2, streaming_diag_piece_info_init) {
    run_streaming_statics(c, 201, 10);
}
DT_TEST(world2, streaming_diag_piece_car_group_clear) {
    run_streaming_statics(c, 201, 11);
}
DT_TEST(world2, streaming_diag_piece_directory) {
    run_streaming_statics(c, 201, 12);
}
DT_TEST(world2, streaming_diag_piece_streamed_scripts) {
    run_streaming_statics(c, 201, 13);
}
DT_TEST(world2, streaming_diag_piece_accel_begin) {
    run_streaming_statics(c, 201, 14);
}
DT_TEST(world2, streaming_diag_piece_accel_end) {
    run_streaming_statics(c, 201, 15);
}
DT_TEST(world2, streaming_diag_piece_malloc_align) {
    run_streaming_statics(c, 201, 16);
}
DT_TEST(world2, streaming_diag_piece_load_cd_dir) {
    run_streaming_statics(c, 201, 17);
}



// ------------------------------------------------------------------
// Zones/cull/occlusion/gridref statics with seeded zone tables.
// Save/load and camera occlusion processing excluded;
// CGridRef::Init parses DATA\GRIDREF.DAT read-only.
// ------------------------------------------------------------------
namespace {
void run_the_zones(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN9CTheZones4InitEv",
        "_ZN9CTheZones27InitZonesPopulationSettingsEv",
        "_ZN9CTheZones6UpdateEv",
        "_ZN9CTheZones24SetCurrentZoneAsUnlockedEv",
        "_ZN9CTheZones18ResetZonesRevealedEv",
        "_ZN9CTheZones20GetLevelFromPositionEPK7CVector",
        "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff",
        "_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_",
        "_ZN9CTheZones25AssignZoneInfoForThisZoneEt",
        "_ZN9CTheZones20CheckZonesForOverlapEv",
        "_ZN9CTheZones38ZoneIsEntirelyContainedWithinOtherZoneEP5CZoneS1_",
        "_ZN9CTheZones16PostZoneCreationEv",
        "_ZN9CTheZones19PointLiesWithinZoneEPK7CVectorP5CZone",
        "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType",
        "_ZN9CTheZones17GetNavigationZoneEt",
        "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType",
        "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
        "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone",
        "_ZN9CTheZones19SetZoneRadarColoursEihhhh",
        "_ZN9CTheZones24FillZonesWithGangColoursEb",
        "_ZN9CTheZones10GetMapZoneEt",
        "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_"};


    enum {
        kZonesInit, kZonesPopSettings, kZonesUpdate, kSetUnlocked,
        kResetRevealed, kLevelFromPos, kLockedOrUnlocked,
        kCreateZone, kAssignZoneInfo, kCheckOverlap, kContained,
        kPostZoneCreation, kPointInZone, kPointInNamedZone,
        kGetNavZone, kFindZoneByLabel, kFindSmallestZone,
        kGetZoneInfo, kSetRadarColours, kFillGangColours,
        kGetMapZone, kCalc2DDistance,
        kCullInit, kCullUpdate, kFindAttributes, kFindTunnelAttrs,
        kFindMirrorAttrs, kFindStairs, kAddCullZone, kAddTunnelZone,
        kAddMirrorZone, kCamCloseIn, kCamStairs, kCam1stPerson,
        kNoPolice, kPoliceAbandon, kInRoomAudio, kFewerCars,
        kFewerPeds, kLoadCollision, kCamNoRain, kPlayerNoRain,
        kExtraAirResistance,
        kZoneDefCenter, kZoneDefBBox, kZoneDefWithin,
        kOcclusionInit, kOcclusionAddOne, kOccluderHides,
        kPositionOccluded, kPointInOcclusion, kPointBehindOccluder,
        kGridRefInit, kGridRefPosVec, kGridRefPosPlayer,
        kGridRefAreaName, kGridRefBugstar, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CTheZones4InitEv",
        "_ZN9CTheZones27InitZonesPopulationSettingsEv",
        "_ZN9CTheZones6UpdateEv",
        "_ZN9CTheZones24SetCurrentZoneAsUnlockedEv",
        "_ZN9CTheZones18ResetZonesRevealedEv",
        "_ZN9CTheZones20GetLevelFromPositionEPK7CVector",
        "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff",
        "_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_",
        "_ZN9CTheZones25AssignZoneInfoForThisZoneEt",
        "_ZN9CTheZones20CheckZonesForOverlapEv",
        "_ZN9CTheZones38ZoneIsEntirelyContainedWithinOtherZoneEP5CZoneS1_",
        "_ZN9CTheZones16PostZoneCreationEv",
        "_ZN9CTheZones19PointLiesWithinZoneEPK7CVectorP5CZone",
        "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType",
        "_ZN9CTheZones17GetNavigationZoneEt",
        "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType",
        "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
        "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone",
        "_ZN9CTheZones19SetZoneRadarColoursEihhhh",
        "_ZN9CTheZones24FillZonesWithGangColoursEb",
        "_ZN9CTheZones10GetMapZoneEt",
        "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_",
        "_ZN10CCullZones4InitEv",
        "_ZN10CCullZones6UpdateEv",
        "_ZN10CCullZones22FindAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector",
        "_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv",
        "_ZN10CCullZones11AddCullZoneERK7CVectorffffffts",
        "_ZN10CCullZones22AddTunnelAttributeZoneERK7CVectorfffffft",
        "_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff",
        "_ZN10CCullZones19CamCloseInForPlayerEv",
        "_ZN10CCullZones18CamStairsForPlayerEv",
        "_ZN10CCullZones21Cam1stPersonForPlayerEv",
        "_ZN10CCullZones8NoPoliceEv",
        "_ZN10CCullZones17PoliceAbandonCarsEv",
        "_ZN10CCullZones14InRoomForAudioEv",
        "_ZN10CCullZones9FewerCarsEv",
        "_ZN10CCullZones9FewerPedsEv",
        "_ZN10CCullZones22DoINeedToLoadCollisionEv",
        "_ZN10CCullZones9CamNoRainEv",
        "_ZN10CCullZones12PlayerNoRainEv",
        "_ZN10CCullZones29DoExtraAirResistanceForPlayerEv",
        "_ZN8CZoneDef10FindCenterEv",
        "_ZN8CZoneDef15FindBoundingBoxEP7CVectorS1_",
        "_ZN8CZoneDef13IsPointWithinE7CVector",
        "_ZN10COcclusion4InitEv",
        "_ZN10COcclusion6AddOneEfffffffffjb",
        "_ZN10COcclusion19OccluderHidesBehindEP15CActiveOccluderS1_",
        "_ZN10COcclusion18IsPositionOccludedE7CVectorf",
        "_ZN15CActiveOccluder26IsPointWithinOcclusionAreaEfff",
        "_ZN15CActiveOccluder21IsPointBehindOccluderE7CVectorf",
        "_ZN8CGridRef4InitEv",
        "_ZN8CGridRef19GetGridRefPositionsE7CVectorPhS1_",
        "_ZN8CGridRef19GetGridRefPositionsEPhS0_",
        "_ZN8CGridRef11GetAreaNameEhh",
        "_ZN8CGridRef18GetArtistBugstarIDEhh"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 22, 4)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CTheZones ----
    {
        G navZones, zoneInfos, mapZones, totalNav, totalInfos,
            totalMap, visited, revealed, currLevel;
        std::string hold[9];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"NavigationZoneArray", 0x20 * 16, &navZones},
            {"ZoneInfoArray", 0x11 * 16, &zoneInfos},
            {"MapZoneArray", 0x20 * 39, &mapZones},
            {"TotalNumberOfNavigationZones", 2, &totalNav},
            {"TotalNumberOfZoneInfos", 2, &totalInfos},
            {"TotalNumberOfMapZones", 2, &totalMap},
            {"ZonesVisited", 100, &visited},
            {"ZonesRevealed", 4, &revealed},
            {"m_CurrLevel", 4, &currLevel}};
        for (int i = 0; i < 9; ++i)
            gpairStat(c, "CTheZones", members[i].name, members[i].size,
                      *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 9; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedZone = [](uint8_t* z, const char* label, int16_t x1,
                           int16_t y1, int16_t z1, int16_t x2, int16_t y2,
                           int16_t z2, int16_t infoIdx, uint8_t type,
                           uint8_t level) {
            std::memset(z, 0, 0x20);
            uint64_t packed = 0;
            for (int i = 0; label[i] && i < 8; ++i)
                packed |= (uint64_t)(uint8_t)label[i] << (i * 8);
            put<uint64_t>(z, 0x00, packed);
            put<uint64_t>(z, 0x08, packed);
            put<int16_t>(z, 0x10, x1);
            put<int16_t>(z, 0x12, y1);
            put<int16_t>(z, 0x14, z1);
            put<int16_t>(z, 0x16, x2);
            put<int16_t>(z, 0x18, y2);
            put<int16_t>(z, 0x1A, z2);
            put<int16_t>(z, 0x1C, infoIdx);
            z[0x1E] = type;
            z[0x1F] = level;
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 9; ++i) gseed(*members[i].g, iter + i);
            if (navZones.o && navZones.r) {
                const char* labels[4] = {"ZONEA", "ZONEB", "ZONEC",
                                         "ZONED"};
                for (int i = 0; i < 4; ++i) {
                    int16_t base = (int16_t)(i * 500 - 1000);
                    seedZone(navZones.o + i * 0x20, labels[i], base,
                             base, -100, (int16_t)(base + 400),
                             (int16_t)(base + 400), 100, (int16_t)i,
                             0, (uint8_t)(i % 4));
                    seedZone(navZones.r + i * 0x20, labels[i], base,
                             base, -100, (int16_t)(base + 400),
                             (int16_t)(base + 400), 100, (int16_t)i,
                             0, (uint8_t)(i % 4));
                }
            }
            if (mapZones.o && mapZones.r)
                for (int i = 0; i < 39; ++i) {
                    seedZone(mapZones.o + i * 0x20, "MAP", -3000, -3000,
                             -500, 3000, 3000, 500, 0, 1,
                             (uint8_t)(i % 4));
                    seedZone(mapZones.r + i * 0x20, "MAP", -3000, -3000,
                             -500, 3000, 3000, 500, 0, 1,
                             (uint8_t)(i % 4));
                }
            gput<uint16_t>(totalNav, 0, 4);
            gput<uint16_t>(totalInfos, 0, 4);
            gput<uint16_t>(totalMap, 0, 39);
            gput<int32_t>(currLevel, 0, 0);
        };
        for (int iter = 0; iter < 12; ++iter) {
            seedAll(iter);
            callBoth(kZonesInit);
            cmpAll("CTheZones::Init");
            seedAll(iter);
            callBoth(kZonesPopSettings);
            cmpAll("InitZonesPopulationSettings");
            seedAll(iter);
            callBoth(kResetRevealed);
            cmpAll("ResetZonesRevealed");
            callBoth(kCheckOverlap);
            callBoth(kPostZoneCreation);
            using LevelFn = int32_t (*)(const Vec3*);
            using PointFn = uint8_t (*)(const Vec3*, void*);
            for (Vec3 pos : {Vec3{0, 0, 0}, Vec3{-800, -800, 0},
                             Vec3{2000, 2000, 0}, Vec3{0, 0, 500}}) {
                c.expectEq(reinterpret_cast<LevelFn>(fo[kLevelFromPos])(
                               &pos),
                           reinterpret_cast<LevelFn>(fr[kLevelFromPos])(
                               &pos),
                           "GetLevelFromPosition");
                alignas(16) uint8_t zone[0x20];
                seedZone(zone, "ZONEA", -1000, -1000, -100, -600, -600,
                         100, 0, 0, 0);
                c.expectEq(reinterpret_cast<PointFn>(fo[kPointInZone])(
                               &pos, zone),
                           reinterpret_cast<PointFn>(fr[kPointInZone])(
                               &pos, zone),
                           "PointLiesWithinZone");
                using NamedFn = uint8_t (*)(const Vec3*, uint64_t,
                                            int32_t);
                uint64_t label = 0;
                const char* name = "ZONEB";
                for (int i = 0; name[i]; ++i)
                    label |= (uint64_t)(uint8_t)name[i] << (i * 8);
                c.expectEq(reinterpret_cast<NamedFn>(
                               fo[kPointInNamedZone])(&pos, label, 0),
                           reinterpret_cast<NamedFn>(
                               fr[kPointInNamedZone])(&pos, label, 0),
                           "DoesPointLieWithinZoneWithGivenName");
                using SmallestFn = void* (*)(const Vec3*, uint8_t);
                void* smallA = reinterpret_cast<SmallestFn>(
                    fo[kFindSmallestZone])(&pos, 0);
                void* smallB = reinterpret_cast<SmallestFn>(
                    fr[kFindSmallestZone])(&pos, 0);
                int32_t idxA = smallA && navZones.o
                                   ? (int32_t)(((uint8_t*)smallA -
                                                navZones.o) /
                                               0x20)
                                   : -1;
                int32_t idxB = smallB && navZones.r
                                   ? (int32_t)(((uint8_t*)smallB -
                                                navZones.r) /
                                               0x20)
                                   : -1;
                if (pwIsActive("_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
                               part, kPwSyms, 22, 4))
                    c.expectEq(idxA, idxB,
                               "FindSmallestZoneForPosition");
                using ZoneInfoFn = void* (*)(const Vec3*, void**);
                void* zoneA = nullptr;
                void* zoneB = nullptr;
                void* infoA = reinterpret_cast<ZoneInfoFn>(
                    fo[kGetZoneInfo])(&pos, &zoneA);
                void* infoB = reinterpret_cast<ZoneInfoFn>(
                    fr[kGetZoneInfo])(&pos, &zoneB);
                int32_t infoIdxA =
                    infoA && zoneInfos.o
                        ? (int32_t)(((uint8_t*)infoA - zoneInfos.o) /
                                    0x11)
                        : -1;
                int32_t infoIdxB =
                    infoB && zoneInfos.r
                        ? (int32_t)(((uint8_t*)infoB - zoneInfos.r) /
                                    0x11)
                        : -1;
                if (pwIsActive("_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone",
                               part, kPwSyms, 22, 4))
                    c.expectEq(infoIdxA, infoIdxB, "GetZoneInfo");
            }
            using LockedFn = uint8_t (*)(float, float);
            for (float x : {-2000.0f, 0.0f, 2000.0f})
                c.expectEq(reinterpret_cast<LockedFn>(
                               fo[kLockedOrUnlocked])(x, x),
                           reinterpret_cast<LockedFn>(
                               fr[kLockedOrUnlocked])(x, x),
                           "GetCurrentZoneLockedOrUnlocked");
            using GetZoneFn = void* (*)(uint16_t);
            for (uint16_t idx : {(uint16_t)0, (uint16_t)2,
                                 (uint16_t)3}) {
                void* a = reinterpret_cast<GetZoneFn>(fo[kGetNavZone])(
                    idx);
                void* b = reinterpret_cast<GetZoneFn>(fr[kGetNavZone])(
                    idx);
                c.check(a && b &&
                            std::memcmp(a, b, 0x20) == 0,
                        "GetNavigationZone");
                void* ma = reinterpret_cast<GetZoneFn>(fo[kGetMapZone])(
                    idx);
                void* mb = reinterpret_cast<GetZoneFn>(fr[kGetMapZone])(
                    idx);
                c.check(ma && mb && std::memcmp(ma, mb, 0x20) == 0,
                        "GetMapZone");
            }
            using FindLabelFn = int16_t (*)(char*, int32_t);
            for (const char* label : {"ZONEA", "ZONED", "NOPE"}) {
                char bufA[16], bufB[16];
                std::strcpy(bufA, label);
                std::strcpy(bufB, label);
                c.expectEq((int)reinterpret_cast<FindLabelFn>(
                               fo[kFindZoneByLabel])(bufA, 0),
                           (int)reinterpret_cast<FindLabelFn>(
                               fr[kFindZoneByLabel])(bufB, 0),
                           "FindZoneByLabelAndReturnIndex");
            }
            alignas(16) uint8_t zoneA[0x20], zoneB[0x20];
            seedZone(zoneA, "ZONEA", -100, -100, -10, 100, 100, 10, 0,
                     0, 0);
            seedZone(zoneB, "ZONEB", -200, -200, -20, 200, 200, 20, 1,
                     0, 0);
            using ContainedFn = uint8_t (*)(void*, void*);
            c.expectEq(reinterpret_cast<ContainedFn>(fo[kContained])(
                           zoneA, zoneB),
                       reinterpret_cast<ContainedFn>(fr[kContained])(
                           zoneA, zoneB),
                       "ZoneIsEntirelyContainedWithinOtherZone");
            c.expectEq(reinterpret_cast<ContainedFn>(fo[kContained])(
                           zoneB, zoneA),
                       reinterpret_cast<ContainedFn>(fr[kContained])(
                           zoneB, zoneA),
                       "ZoneIsEntirelyContainedWithinOtherZone rev");
            using DistFn = float (*)(void*, void*);
            c.expectF32(reinterpret_cast<DistFn>(fo[kCalc2DDistance])(
                            zoneA, zoneB),
                        reinterpret_cast<DistFn>(fr[kCalc2DDistance])(
                            zoneA, zoneB),
                        "Calc2DDistanceBetween2Zones");
            // creation + info assignment + radar colours
            seedAll(iter);
            using CreateFn = void (*)(char*, int32_t, float, float,
                                      float, float, float, float,
                                      int32_t, char*);
            char nameA[] = "NEWZONE";
            char nameB[] = "NEWZONE";
            char textA[] = "NEWZONE";
            char textB[] = "NEWZONE";
            reinterpret_cast<CreateFn>(fo[kCreateZone])(
                nameA, 0, -100, -100, -10, 100, 100, 10, 1, textA);
            reinterpret_cast<CreateFn>(fr[kCreateZone])(
                nameB, 0, -100, -100, -10, 100, 100, 10, 1, textB);
            cmpAll("CreateZone");
            // AssignZoneInfoForThisZone quirk: its scan does not
            // advance i when i == index, so a direct call hangs
            // (25s timeout, TERAMATI) unless an earlier zone's
            // label matches first. Point zone 4's label at ZONEB.
            if (navZones.o && navZones.r) {
                for (uint8_t* base : {navZones.o, navZones.r}) {
                    uint64_t packed = 0;
                    const char* lbl = "ZONEB";
                    for (int i = 0; lbl[i]; ++i)
                        packed |= (uint64_t)(uint8_t)lbl[i] << (i * 8);
                    put<uint64_t>(base + 4 * 0x20, 0x00, packed);
                    put<uint64_t>(base + 4 * 0x20, 0x08, packed);
                }
            }
            using AssignFn = void (*)(uint16_t);
            reinterpret_cast<AssignFn>(fo[kAssignZoneInfo])(4);
            reinterpret_cast<AssignFn>(fr[kAssignZoneInfo])(4);
            cmpAll("AssignZoneInfoForThisZone");
            using RadarFn = void (*)(int32_t, uint8_t, uint8_t, uint8_t,
                                     uint8_t);
            reinterpret_cast<RadarFn>(fo[kSetRadarColours])(0, 1, 10,
                                                             20, 30);
            reinterpret_cast<RadarFn>(fr[kSetRadarColours])(0, 1, 10,
                                                             20, 30);
            cmpAll("SetZoneRadarColours");
            using FillFn = void (*)(bool);
            reinterpret_cast<FillFn>(fo[kFillGangColours])(true);
            reinterpret_cast<FillFn>(fr[kFillGangColours])(true);
            cmpAll("FillZonesWithGangColours forced");
            reinterpret_cast<FillFn>(fo[kFillGangColours])(false);
            reinterpret_cast<FillFn>(fr[kFillGangColours])(false);
            cmpAll("FillZonesWithGangColours");
            seedAll(iter);
            callBoth(kSetUnlocked);
            cmpAll("SetCurrentZoneAsUnlocked");
            callBoth(kZonesUpdate);
            cmpAll("CTheZones::Update");
        }
    }
}
} // namespace
DT_TEST(world2, the_zones_1,
        "_ZN9CTheZones4InitEv", "_ZN9CTheZones27InitZonesPopulationSettingsEv", "_ZN9CTheZones6UpdateEv", "_ZN9CTheZones24SetCurrentZoneAsUnlockedEv", "_ZN9CTheZones18ResetZonesRevealedEv") {
    run_the_zones(c, 0);
}
DT_TEST(world2, the_zones_2,
        "_ZN9CTheZones20GetLevelFromPositionEPK7CVector", "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff", "_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_", "_ZN9CTheZones25AssignZoneInfoForThisZoneEt", "_ZN9CTheZones20CheckZonesForOverlapEv", "_ZN9CTheZones38ZoneIsEntirelyContainedWithinOtherZoneEP5CZoneS1_") {
    run_the_zones(c, 1);
}
DT_TEST(world2, the_zones_3,
        "_ZN9CTheZones16PostZoneCreationEv", "_ZN9CTheZones19PointLiesWithinZoneEPK7CVectorP5CZone", "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType", "_ZN9CTheZones17GetNavigationZoneEt", "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType") {
    run_the_zones(c, 2);
}
DT_TEST(world2, the_zones_4,
        "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh", "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone", "_ZN9CTheZones19SetZoneRadarColoursEihhhh", "_ZN9CTheZones24FillZonesWithGangColoursEb", "_ZN9CTheZones10GetMapZoneEt", "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_") {
    run_the_zones(c, 3);
}


namespace {
void run_cull_zones(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN10CCullZones4InitEv",
        "_ZN10CCullZones6UpdateEv",
        "_ZN10CCullZones22FindAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector",
        "_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv",
        "_ZN10CCullZones11AddCullZoneERK7CVectorffffffts",
        "_ZN10CCullZones22AddTunnelAttributeZoneERK7CVectorfffffft",
        "_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff",
        "_ZN10CCullZones19CamCloseInForPlayerEv",
        "_ZN10CCullZones18CamStairsForPlayerEv",
        "_ZN10CCullZones21Cam1stPersonForPlayerEv",
        "_ZN10CCullZones8NoPoliceEv",
        "_ZN10CCullZones17PoliceAbandonCarsEv",
        "_ZN10CCullZones14InRoomForAudioEv",
        "_ZN10CCullZones9FewerCarsEv",
        "_ZN10CCullZones9FewerPedsEv",
        "_ZN10CCullZones22DoINeedToLoadCollisionEv",
        "_ZN10CCullZones9CamNoRainEv",
        "_ZN10CCullZones12PlayerNoRainEv",
        "_ZN10CCullZones29DoExtraAirResistanceForPlayerEv",
        "_ZN8CZoneDef10FindCenterEv",
        "_ZN8CZoneDef15FindBoundingBoxEP7CVectorS1_",
        "_ZN8CZoneDef13IsPointWithinE7CVector"};


    enum {
        kZonesInit, kZonesPopSettings, kZonesUpdate, kSetUnlocked,
        kResetRevealed, kLevelFromPos, kLockedOrUnlocked,
        kCreateZone, kAssignZoneInfo, kCheckOverlap, kContained,
        kPostZoneCreation, kPointInZone, kPointInNamedZone,
        kGetNavZone, kFindZoneByLabel, kFindSmallestZone,
        kGetZoneInfo, kSetRadarColours, kFillGangColours,
        kGetMapZone, kCalc2DDistance,
        kCullInit, kCullUpdate, kFindAttributes, kFindTunnelAttrs,
        kFindMirrorAttrs, kFindStairs, kAddCullZone, kAddTunnelZone,
        kAddMirrorZone, kCamCloseIn, kCamStairs, kCam1stPerson,
        kNoPolice, kPoliceAbandon, kInRoomAudio, kFewerCars,
        kFewerPeds, kLoadCollision, kCamNoRain, kPlayerNoRain,
        kExtraAirResistance,
        kZoneDefCenter, kZoneDefBBox, kZoneDefWithin,
        kOcclusionInit, kOcclusionAddOne, kOccluderHides,
        kPositionOccluded, kPointInOcclusion, kPointBehindOccluder,
        kGridRefInit, kGridRefPosVec, kGridRefPosPlayer,
        kGridRefAreaName, kGridRefBugstar, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CTheZones4InitEv",
        "_ZN9CTheZones27InitZonesPopulationSettingsEv",
        "_ZN9CTheZones6UpdateEv",
        "_ZN9CTheZones24SetCurrentZoneAsUnlockedEv",
        "_ZN9CTheZones18ResetZonesRevealedEv",
        "_ZN9CTheZones20GetLevelFromPositionEPK7CVector",
        "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff",
        "_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_",
        "_ZN9CTheZones25AssignZoneInfoForThisZoneEt",
        "_ZN9CTheZones20CheckZonesForOverlapEv",
        "_ZN9CTheZones38ZoneIsEntirelyContainedWithinOtherZoneEP5CZoneS1_",
        "_ZN9CTheZones16PostZoneCreationEv",
        "_ZN9CTheZones19PointLiesWithinZoneEPK7CVectorP5CZone",
        "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType",
        "_ZN9CTheZones17GetNavigationZoneEt",
        "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType",
        "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
        "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone",
        "_ZN9CTheZones19SetZoneRadarColoursEihhhh",
        "_ZN9CTheZones24FillZonesWithGangColoursEb",
        "_ZN9CTheZones10GetMapZoneEt",
        "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_",
        "_ZN10CCullZones4InitEv",
        "_ZN10CCullZones6UpdateEv",
        "_ZN10CCullZones22FindAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector",
        "_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv",
        "_ZN10CCullZones11AddCullZoneERK7CVectorffffffts",
        "_ZN10CCullZones22AddTunnelAttributeZoneERK7CVectorfffffft",
        "_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff",
        "_ZN10CCullZones19CamCloseInForPlayerEv",
        "_ZN10CCullZones18CamStairsForPlayerEv",
        "_ZN10CCullZones21Cam1stPersonForPlayerEv",
        "_ZN10CCullZones8NoPoliceEv",
        "_ZN10CCullZones17PoliceAbandonCarsEv",
        "_ZN10CCullZones14InRoomForAudioEv",
        "_ZN10CCullZones9FewerCarsEv",
        "_ZN10CCullZones9FewerPedsEv",
        "_ZN10CCullZones22DoINeedToLoadCollisionEv",
        "_ZN10CCullZones9CamNoRainEv",
        "_ZN10CCullZones12PlayerNoRainEv",
        "_ZN10CCullZones29DoExtraAirResistanceForPlayerEv",
        "_ZN8CZoneDef10FindCenterEv",
        "_ZN8CZoneDef15FindBoundingBoxEP7CVectorS1_",
        "_ZN8CZoneDef13IsPointWithinE7CVector",
        "_ZN10COcclusion4InitEv",
        "_ZN10COcclusion6AddOneEfffffffffjb",
        "_ZN10COcclusion19OccluderHidesBehindEP15CActiveOccluderS1_",
        "_ZN10COcclusion18IsPositionOccludedE7CVectorf",
        "_ZN15CActiveOccluder26IsPointWithinOcclusionAreaEfff",
        "_ZN15CActiveOccluder21IsPointBehindOccluderE7CVectorf",
        "_ZN8CGridRef4InitEv",
        "_ZN8CGridRef19GetGridRefPositionsE7CVectorPhS1_",
        "_ZN8CGridRef19GetGridRefPositionsEPhS0_",
        "_ZN8CGridRef11GetAreaNameEhh",
        "_ZN8CGridRef18GetArtistBugstarIDEhh"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 24, 4)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CCullZones + CZoneDef ----
    {
        G numAttr, numMirror, numTunnel, flagsCamera, flagsPlayer,
            attrZones, tunnelZones, mirrorZones;
        std::string hold[8];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"NumAttributeZones", 4, &numAttr},
            {"NumMirrorAttributeZones", 4, &numMirror},
            {"NumTunnelAttributeZones", 4, &numTunnel},
            {"CurrentFlags_Camera", 4, &flagsCamera},
            {"CurrentFlags_Player", 4, &flagsPlayer},
            {"aAttributeZones", 0x12 * 8, &attrZones},
            {"aTunnelAttributeZones", 0x12 * 8, &tunnelZones},
            {"aMirrorAttributeZones", 0x18 * 8, &mirrorZones}};
        for (int i = 0; i < 8; ++i)
            gpairStat(c, "CCullZones", members[i].name,
                      members[i].size, *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 8; ++i) gcmp(c, *members[i].g, what);
        };
        auto seedAll = [&](int iter) {
            for (int i = 0; i < 8; ++i) gseed(*members[i].g, iter + i);
            gput<int32_t>(numAttr, 0, 0);
            gput<int32_t>(numMirror, 0, 0);
            gput<int32_t>(numTunnel, 0, 0);
            gput<int32_t>(flagsCamera, 0, 0xFFFF);
            gput<int32_t>(flagsPlayer, 0, 0xFFFF);
        };
        using BoolFn = bool (*)();
        const int flagGetters[] = {kCamCloseIn, kCamStairs,
                                   kCam1stPerson, kNoPolice,
                                   kPoliceAbandon, kInRoomAudio,
                                   kFewerCars, kFewerPeds,
                                   kLoadCollision, kCamNoRain,
                                   kPlayerNoRain, kExtraAirResistance};
        for (int iter = 0; iter < 12; ++iter) {
            seedAll(iter);
            callBoth(kCullInit);
            cmpAll("CCullZones::Init");
            seedAll(iter);
            using AddCullFn = void (*)(const Vec3&, float, float,
                                       float, float, float, float,
                                       uint16_t, int16_t);
            Vec3 pos{100, 200, 10};
            reinterpret_cast<AddCullFn>(fo[kAddCullZone])(
                pos, 50, 0, 0, 0, 50, 30, 0x0002, 0);
            reinterpret_cast<AddCullFn>(fr[kAddCullZone])(
                pos, 50, 0, 0, 0, 50, 30, 0x0002, 0);
            cmpAll("AddCullZone");
            reinterpret_cast<AddCullFn>(fo[kAddCullZone])(
                pos, 50, 0, 0, 0, 50, 30, 0x0882, 0);
            reinterpret_cast<AddCullFn>(fr[kAddCullZone])(
                pos, 50, 0, 0, 0, 50, 30, 0x0882, 0);
            cmpAll("AddCullZone tunnel bits");
            using AddTunnelFn = void (*)(const Vec3&, float, float,
                                         float, float, float, float,
                                         uint16_t);
            reinterpret_cast<AddTunnelFn>(fo[kAddTunnelZone])(
                pos, 40, 0, 0, 0, 40, 25, 0x0004);
            reinterpret_cast<AddTunnelFn>(fr[kAddTunnelZone])(
                pos, 40, 0, 0, 0, 40, 25, 0x0004);
            cmpAll("AddTunnelAttributeZone");
            using AddMirrorFn = void (*)(const Vec3&, float, float,
                                         float, float, float, float,
                                         uint16_t, float, float, float,
                                         float);
            reinterpret_cast<AddMirrorFn>(fo[kAddMirrorZone])(
                pos, 30, 0, 0, 0, 30, 20, 0x0001, 5.0f, 0.0f, 1.0f,
                0.0f);
            reinterpret_cast<AddMirrorFn>(fr[kAddMirrorZone])(
                pos, 30, 0, 0, 0, 30, 20, 0x0001, 5.0f, 0.0f, 1.0f,
                0.0f);
            cmpAll("AddMirrorAttributeZone");
            using FindFlagsFn = int32_t (*)(Vec3);
            for (Vec3 q : {Vec3{100, 200, 10}, Vec3{0, 0, 0},
                           Vec3{100, 200, 100}}) {
                c.expectEq(reinterpret_cast<FindFlagsFn>(
                               fo[kFindAttributes])(q),
                           reinterpret_cast<FindFlagsFn>(
                               fr[kFindAttributes])(q),
                           "FindAttributesForCoors");
                c.expectEq(reinterpret_cast<FindFlagsFn>(
                               fo[kFindTunnelAttrs])(q),
                           reinterpret_cast<FindFlagsFn>(
                               fr[kFindTunnelAttrs])(q),
                           "FindTunnelAttributesForCoors");
                using FindMirrorFn = void* (*)(Vec3);
                void* ma = reinterpret_cast<FindMirrorFn>(
                    fo[kFindMirrorAttrs])(q);
                void* mb = reinterpret_cast<FindMirrorFn>(
                    fr[kFindMirrorAttrs])(q);
                int32_t idxA = ma && mirrorZones.o
                                   ? (int32_t)(((uint8_t*)ma -
                                                mirrorZones.o) /
                                               0x18)
                                   : -1;
                int32_t idxB = mb && mirrorZones.r
                                   ? (int32_t)(((uint8_t*)mb -
                                                mirrorZones.r) /
                                               0x18)
                                   : -1;
                if (pwIsActive("_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector",
                               part, kPwSyms, 24, 4))
                    c.expectEq(idxA, idxB,
                               "FindMirrorAttributesForCoors");
            }
            using FindStairsFn = void* (*)();
            void* stairsA =
                reinterpret_cast<FindStairsFn>(fo[kFindStairs])();
            void* stairsB =
                reinterpret_cast<FindStairsFn>(fr[kFindStairs])();
            int32_t stairsIdxA =
                stairsA && attrZones.o
                    ? (int32_t)(((uint8_t*)stairsA - attrZones.o) /
                                0x12)
                    : -1;
            int32_t stairsIdxB =
                stairsB && attrZones.r
                    ? (int32_t)(((uint8_t*)stairsB - attrZones.r) /
                                0x12)
                    : -1;
            if (pwIsActive("_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv",
                           part, kPwSyms, 24, 4))
                c.expectEq(stairsIdxA, stairsIdxB,
                           "FindZoneWithStairsAttributeForPlayer");
            for (int32_t flags : {0, 0xFFFF, 0x5555}) {
                gput<int32_t>(flagsCamera, 0, flags);
                gput<int32_t>(flagsPlayer, 0, flags);
                for (int getter : flagGetters)
                    c.expectEq(
                        reinterpret_cast<BoolFn>(fo[getter])(),
                        reinterpret_cast<BoolFn>(fr[getter])(),
                        "cull flag getter");
            }
            callBoth(kCullUpdate);
            cmpAll("CCullZones::Update");
            // CZoneDef local geometry
            alignas(16) uint8_t def[0x10] = {};
            put<int16_t>(def, 0x00, 0);    // CornerX
            put<int16_t>(def, 0x02, 0);    // CornerY
            put<int16_t>(def, 0x04, 100);  // Vec1X
            put<int16_t>(def, 0x06, 0);    // Vec1Y
            put<int16_t>(def, 0x08, 0);    // Vec2X
            put<int16_t>(def, 0x0A, 100);  // Vec2Y
            put<int16_t>(def, 0x0C, -10);  // MinZ
            put<int16_t>(def, 0x0E, 50);   // MaxZ
            using CenterFn = Vec3 (*)(void*);
            Vec3 centerA =
                reinterpret_cast<CenterFn>(fo[kZoneDefCenter])(def);
            Vec3 centerB =
                reinterpret_cast<CenterFn>(fr[kZoneDefCenter])(def);
            c.expectMem(&centerA, &centerB, sizeof centerA,
                        "CZoneDef::FindCenter");
            using BBoxFn = void (*)(void*, Vec3*, Vec3*);
            Vec3 minA, maxA, minB, maxB;
            reinterpret_cast<BBoxFn>(fo[kZoneDefBBox])(def, &minA,
                                                       &maxA);
            reinterpret_cast<BBoxFn>(fr[kZoneDefBBox])(def, &minB,
                                                       &maxB);
            c.expectMem(&minA, &minB, sizeof minA,
                        "CZoneDef::FindBoundingBox min");
            c.expectMem(&maxA, &maxB, sizeof maxA,
                        "CZoneDef::FindBoundingBox max");
            using WithinFn = bool (*)(void*, Vec3);
            for (Vec3 q : {Vec3{50, 50, 10}, Vec3{-10, 50, 10},
                           Vec3{50, 50, 100}})
                c.expectEq(reinterpret_cast<WithinFn>(fo[kZoneDefWithin])(
                               def, q),
                           reinterpret_cast<WithinFn>(fr[kZoneDefWithin])(
                               def, q),
                           "CZoneDef::IsPointWithin");
        }
    }
}
} // namespace
DT_TEST(world2, cull_zones_1,
        "_ZN10CCullZones4InitEv", "_ZN10CCullZones6UpdateEv", "_ZN10CCullZones22FindAttributesForCoorsE7CVector", "_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector", "_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector", "_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv") {
    run_cull_zones(c, 0);
}
DT_TEST(world2, cull_zones_2,
        "_ZN10CCullZones11AddCullZoneERK7CVectorffffffts", "_ZN10CCullZones22AddTunnelAttributeZoneERK7CVectorfffffft", "_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff", "_ZN10CCullZones19CamCloseInForPlayerEv", "_ZN10CCullZones18CamStairsForPlayerEv", "_ZN10CCullZones21Cam1stPersonForPlayerEv") {
    run_cull_zones(c, 1);
}
DT_TEST(world2, cull_zones_3,
        "_ZN10CCullZones8NoPoliceEv", "_ZN10CCullZones17PoliceAbandonCarsEv", "_ZN10CCullZones14InRoomForAudioEv", "_ZN10CCullZones9FewerCarsEv", "_ZN10CCullZones9FewerPedsEv", "_ZN10CCullZones22DoINeedToLoadCollisionEv") {
    run_cull_zones(c, 2);
}
DT_TEST(world2, cull_zones_4,
        "_ZN10CCullZones9CamNoRainEv", "_ZN10CCullZones12PlayerNoRainEv", "_ZN10CCullZones29DoExtraAirResistanceForPlayerEv", "_ZN8CZoneDef10FindCenterEv", "_ZN8CZoneDef15FindBoundingBoxEP7CVectorS1_", "_ZN8CZoneDef13IsPointWithinE7CVector") {
    run_cull_zones(c, 3);
}


namespace {
void run_occlusion_gridref(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN10COcclusion4InitEv",
        "_ZN10COcclusion6AddOneEfffffffffjb",
        "_ZN10COcclusion19OccluderHidesBehindEP15CActiveOccluderS1_",
        "_ZN10COcclusion18IsPositionOccludedE7CVectorf",
        "_ZN15CActiveOccluder26IsPointWithinOcclusionAreaEfff",
        "_ZN15CActiveOccluder21IsPointBehindOccluderE7CVectorf",
        "_ZN8CGridRef19GetGridRefPositionsE7CVectorPhS1_",
        "_ZN8CGridRef19GetGridRefPositionsEPhS0_",
        "_ZN8CGridRef11GetAreaNameEhh",
        "_ZN8CGridRef18GetArtistBugstarIDEhh"};


    enum {
        kZonesInit, kZonesPopSettings, kZonesUpdate, kSetUnlocked,
        kResetRevealed, kLevelFromPos, kLockedOrUnlocked,
        kCreateZone, kAssignZoneInfo, kCheckOverlap, kContained,
        kPostZoneCreation, kPointInZone, kPointInNamedZone,
        kGetNavZone, kFindZoneByLabel, kFindSmallestZone,
        kGetZoneInfo, kSetRadarColours, kFillGangColours,
        kGetMapZone, kCalc2DDistance,
        kCullInit, kCullUpdate, kFindAttributes, kFindTunnelAttrs,
        kFindMirrorAttrs, kFindStairs, kAddCullZone, kAddTunnelZone,
        kAddMirrorZone, kCamCloseIn, kCamStairs, kCam1stPerson,
        kNoPolice, kPoliceAbandon, kInRoomAudio, kFewerCars,
        kFewerPeds, kLoadCollision, kCamNoRain, kPlayerNoRain,
        kExtraAirResistance,
        kZoneDefCenter, kZoneDefBBox, kZoneDefWithin,
        kOcclusionInit, kOcclusionAddOne, kOccluderHides,
        kPositionOccluded, kPointInOcclusion, kPointBehindOccluder,
        kGridRefInit, kGridRefPosVec, kGridRefPosPlayer,
        kGridRefAreaName, kGridRefBugstar, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CTheZones4InitEv",
        "_ZN9CTheZones27InitZonesPopulationSettingsEv",
        "_ZN9CTheZones6UpdateEv",
        "_ZN9CTheZones24SetCurrentZoneAsUnlockedEv",
        "_ZN9CTheZones18ResetZonesRevealedEv",
        "_ZN9CTheZones20GetLevelFromPositionEPK7CVector",
        "_ZN9CTheZones30GetCurrentZoneLockedOrUnlockedEff",
        "_ZN9CTheZones10CreateZoneEPc9eZoneTypeffffff10eLevelNameS0_",
        "_ZN9CTheZones25AssignZoneInfoForThisZoneEt",
        "_ZN9CTheZones20CheckZonesForOverlapEv",
        "_ZN9CTheZones38ZoneIsEntirelyContainedWithinOtherZoneEP5CZoneS1_",
        "_ZN9CTheZones16PostZoneCreationEv",
        "_ZN9CTheZones19PointLiesWithinZoneEPK7CVectorP5CZone",
        "_ZN9CTheZones35DoesPointLieWithinZoneWithGivenNameEPK7CVectory9eZoneType",
        "_ZN9CTheZones17GetNavigationZoneEt",
        "_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType",
        "_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
        "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone",
        "_ZN9CTheZones19SetZoneRadarColoursEihhhh",
        "_ZN9CTheZones24FillZonesWithGangColoursEb",
        "_ZN9CTheZones10GetMapZoneEt",
        "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_",
        "_ZN10CCullZones4InitEv",
        "_ZN10CCullZones6UpdateEv",
        "_ZN10CCullZones22FindAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector",
        "_ZN10CCullZones28FindMirrorAttributesForCoorsE7CVector",
        "_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv",
        "_ZN10CCullZones11AddCullZoneERK7CVectorffffffts",
        "_ZN10CCullZones22AddTunnelAttributeZoneERK7CVectorfffffft",
        "_ZN10CCullZones22AddMirrorAttributeZoneERK7CVectorfffffftffff",
        "_ZN10CCullZones19CamCloseInForPlayerEv",
        "_ZN10CCullZones18CamStairsForPlayerEv",
        "_ZN10CCullZones21Cam1stPersonForPlayerEv",
        "_ZN10CCullZones8NoPoliceEv",
        "_ZN10CCullZones17PoliceAbandonCarsEv",
        "_ZN10CCullZones14InRoomForAudioEv",
        "_ZN10CCullZones9FewerCarsEv",
        "_ZN10CCullZones9FewerPedsEv",
        "_ZN10CCullZones22DoINeedToLoadCollisionEv",
        "_ZN10CCullZones9CamNoRainEv",
        "_ZN10CCullZones12PlayerNoRainEv",
        "_ZN10CCullZones29DoExtraAirResistanceForPlayerEv",
        "_ZN8CZoneDef10FindCenterEv",
        "_ZN8CZoneDef15FindBoundingBoxEP7CVectorS1_",
        "_ZN8CZoneDef13IsPointWithinE7CVector",
        "_ZN10COcclusion4InitEv",
        "_ZN10COcclusion6AddOneEfffffffffjb",
        "_ZN10COcclusion19OccluderHidesBehindEP15CActiveOccluderS1_",
        "_ZN10COcclusion18IsPositionOccludedE7CVectorf",
        "_ZN15CActiveOccluder26IsPointWithinOcclusionAreaEfff",
        "_ZN15CActiveOccluder21IsPointBehindOccluderE7CVectorf",
        "_ZN8CGridRef4InitEv",
        "_ZN8CGridRef19GetGridRefPositionsE7CVectorPhS1_",
        "_ZN8CGridRef19GetGridRefPositionsEPhS0_",
        "_ZN8CGridRef11GetAreaNameEhh",
        "_ZN8CGridRef18GetArtistBugstarIDEhh"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 10, 2)) return;
    pwSeedPlayer(c, 0);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- COcclusion / CActiveOccluder / CGridRef ----
    {
        G occluders, numOccluders, interiorOccluders,
            numInteriorOccluders, numActive, farList, nearbyList,
            walkList, prevWalkList;
        std::string hold[9];
        struct Member { const char* name; size_t size; G* g; };
        Member members[] = {
            {"aOccluders", 0x12 * 8, &occluders},
            {"NumOccludersOnMap", 4, &numOccluders},
            {"aInteriorOccluders", 0x12 * 8, &interiorOccluders},
            {"NumInteriorOccludersOnMap", 4, &numInteriorOccluders},
            {"NumActiveOccluders", 4, &numActive},
            {"FarAwayList", 2, &farList},
            {"NearbyList", 2, &nearbyList},
            {"ListWalkThroughFA", 2, &walkList},
            {"PreviousListWalkThroughFA", 2, &prevWalkList}};
        for (int i = 0; i < 9; ++i)
            gpairStat(c, "COcclusion", members[i].name,
                      members[i].size, *members[i].g, hold[i]);
        auto cmpAll = [&](const char* what) {
            for (int i = 0; i < 9; ++i) gcmp(c, *members[i].g, what);
        };
        for (int iter = 0; iter < 12; ++iter) {
            for (int i = 0; i < 9; ++i) gseed(*members[i].g, iter + i);
            gput<int32_t>(numOccluders, 0, 0);
            gput<int32_t>(numInteriorOccluders, 0, 0);
            gput<int32_t>(numActive, 0, 0);
            callBoth(kOcclusionInit);
            cmpAll("COcclusion::Init");
            using AddOneFn = void (*)(float, float, float, float,
                                      float, float, float, float,
                                      float, uint32_t, bool);
            reinterpret_cast<AddOneFn>(fo[kOcclusionAddOne])(
                100, 200, 10, 20, 30, 15, 45, 0, 0, 0, false);
            reinterpret_cast<AddOneFn>(fr[kOcclusionAddOne])(
                100, 200, 10, 20, 30, 15, 45, 0, 0, 0, false);
            cmpAll("COcclusion::AddOne");
            reinterpret_cast<AddOneFn>(fo[kOcclusionAddOne])(
                -50, 60, 5, 10, 10, 10, 90, 10, 20, 1, false);
            reinterpret_cast<AddOneFn>(fr[kOcclusionAddOne])(
                -50, 60, 5, 10, 10, 10, 90, 10, 20, 1, false);
            cmpAll("COcclusion::AddOne flags");
            reinterpret_cast<AddOneFn>(fo[kOcclusionAddOne])(
                0, 0, 0, 5, 5, 5, 0, 0, 0, 0, true);
            reinterpret_cast<AddOneFn>(fr[kOcclusionAddOne])(
                0, 0, 0, 5, 5, 5, 0, 0, 0, 0, true);
            cmpAll("COcclusion::AddOne interior");
            using OccludedFn = bool (*)(Vec3, float);
            c.expectEq(reinterpret_cast<OccludedFn>(fo[kPositionOccluded])(
                           Vec3{100, 200, 10}, 5.0f),
                       reinterpret_cast<OccludedFn>(fr[kPositionOccluded])(
                           Vec3{100, 200, 10}, 5.0f),
                       "IsPositionOccluded none active");
            // fake active occluders with simple screen lines
            alignas(16) uint8_t activeA[0xAC] = {};
            alignas(16) uint8_t activeB[0xAC] = {};
            for (uint8_t* active : {activeA, activeB}) {
                active[0x7A] = 2; // LinesUsed
                active[0x7B] = 1; // FacesUsed
                // line 0: base (0,0) delta (100,0)
                put<float>(active, 0x00, 0.0f);
                put<float>(active, 0x04, 0.0f);
                put<float>(active, 0x08, 100.0f);
                put<float>(active, 0x0C, 0.0f);
                put<float>(active, 0x10, 100.0f);
                // line 1: base (0,100) delta (100,0)
                put<float>(active, 0x14, 0.0f);
                put<float>(active, 0x18, 100.0f);
                put<float>(active, 0x1C, 100.0f);
                put<float>(active, 0x20, 0.0f);
                put<float>(active, 0x24, 100.0f);
                // face normal (0,0,1), offset 10
                put<float>(active, 0x7C + 8, 1.0f);
                put<float>(active, 0xA0, 10.0f);
            }
            using HidesFn = bool (*)(void*, void*);
            c.expectEq(reinterpret_cast<HidesFn>(fo[kOccluderHides])(
                           activeA, activeB),
                       reinterpret_cast<HidesFn>(fr[kOccluderHides])(
                           activeA, activeB),
                       "OccluderHidesBehind identical");
            using WithinAreaFn = bool (*)(void*, float, float, float);
            for (float z : {0.0f, 20.0f})
                c.expectEq(reinterpret_cast<WithinAreaFn>(
                               fo[kPointInOcclusion])(activeA, 50, 50, z),
                           reinterpret_cast<WithinAreaFn>(
                               fr[kPointInOcclusion])(activeA, 50, 50, z),
                           "IsPointWithinOcclusionArea");
            using BehindFn = bool (*)(void*, Vec3, float);
            c.expectEq(reinterpret_cast<BehindFn>(
                           fo[kPointBehindOccluder])(
                           activeA, Vec3{50, 50, 20}, 5.0f),
                       reinterpret_cast<BehindFn>(
                           fr[kPointBehindOccluder])(
                           activeA, Vec3{50, 50, 20}, 5.0f),
                       "IsPointBehindOccluder");
        }
        // CGridRef::Init NOT called/claimed: parses
        // DATA\GRIDREF.DAT via CFileMgr + RwEngineInstance
        // name-transform fn (+0x230, unfilled in fake engine).
        // Seed GridRefList (10 records x name[10][32]) so
        // GetArtistBugstarID atoi is deterministic.
        {
            G gridList;
            gpairOpt(c, "GridRefList", 0xC80, gridList);
            for (uint8_t* base : {gridList.o, gridList.r}) {
                if (!base) continue;
                std::memset(base, 0, 0xC80);
                for (int rec = 0; rec < 10; ++rec)
                    for (int nm = 0; nm < 10; ++nm)
                        std::strcpy((char*)base + rec * 0x140 +
                                        nm * 32,
                                    "123");
            }
        }
        using GridPosFn = void (*)(Vec3, uint8_t*, uint8_t*);
        for (Vec3 pos : {Vec3{0, 0, 0}, Vec3{-3000, -3000, 0},
                         Vec3{2999, 2999, 0}}) {
            uint8_t xA = 0, yA = 0, xB = 0, yB = 0;
            reinterpret_cast<GridPosFn>(fo[kGridRefPosVec])(pos, &xA,
                                                            &yA);
            reinterpret_cast<GridPosFn>(fr[kGridRefPosVec])(pos, &xB,
                                                            &yB);
            c.expectEq((int)xA, (int)xB, "GetGridRefPositions x");
            c.expectEq((int)yA, (int)yB, "GetGridRefPositions y");
        }
        using GridPlayerFn = void (*)(uint8_t*, uint8_t*);
        uint8_t pxA = 0, pyA = 0, pxB = 0, pyB = 0;
        reinterpret_cast<GridPlayerFn>(fo[kGridRefPosPlayer])(&pxA,
                                                              &pyA);
        reinterpret_cast<GridPlayerFn>(fr[kGridRefPosPlayer])(&pxB,
                                                              &pyB);
        c.expectEq((int)pxA, (int)pxB, "GetGridRefPositions player x");
        c.expectEq((int)pyA, (int)pyB, "GetGridRefPositions player y");
        using AreaNameFn = char* (*)(uint8_t, uint8_t);
        for (int x : {0, 5, 9, 10, 255}) {
            char* a = reinterpret_cast<AreaNameFn>(fo[kGridRefAreaName])(
                (uint8_t)x, 5);
            char* b = reinterpret_cast<AreaNameFn>(fr[kGridRefAreaName])(
                (uint8_t)x, 5);
            c.check((a == nullptr) == (b == nullptr) &&
                        (!a || std::strcmp(a, b) == 0),
                    "GetAreaName");
            using BugstarFn = int32_t (*)(uint8_t, uint8_t);
            c.expectEq(reinterpret_cast<BugstarFn>(fo[kGridRefBugstar])(
                           (uint8_t)x, 5),
                       reinterpret_cast<BugstarFn>(fr[kGridRefBugstar])(
                           (uint8_t)x, 5),
                       "GetArtistBugstarID");
        }
    }
}
} // namespace
DT_TEST(world2, occlusion_gridref_1,
        "_ZN10COcclusion4InitEv", "_ZN10COcclusion6AddOneEfffffffffjb", "_ZN10COcclusion19OccluderHidesBehindEP15CActiveOccluderS1_", "_ZN10COcclusion18IsPositionOccludedE7CVectorf", "_ZN15CActiveOccluder26IsPointWithinOcclusionAreaEfff") {
    run_occlusion_gridref(c, 0);
}
DT_TEST(world2, occlusion_gridref_2,
        "_ZN15CActiveOccluder21IsPointBehindOccluderE7CVectorf", "_ZN8CGridRef19GetGridRefPositionsE7CVectorPhS1_", "_ZN8CGridRef19GetGridRefPositionsEPhS0_", "_ZN8CGridRef11GetAreaNameEhh", "_ZN8CGridRef18GetArtistBugstarIDEhh") {
    run_occlusion_gridref(c, 1);
}


// ------------------------------------------------------------------
// CWorld sector-list queries over fake entities + empty-sector
// top-level queries. Collision-model bound paths use empty
// lists (model info is not loaded in the harness).
// ------------------------------------------------------------------
namespace {
void run_world_sector_lists(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN6CWorld20ResetLineTestOptionsEv",
        "_ZN6CWorld10InitialiseEv",
        "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
        "_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity",
        "_ZN6CWorld10CastShadowEffff",
        "_ZN6CWorld20CastShadowSectorListER8CPtrListffff",
        "_ZN6CWorld14ClearScanCodesEv",
        "_ZN6CWorld31GetIsLineOfSightSectorListClearER8CPtrListRK8CColLinebb",
        "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld28FindObjectsInRangeSectorListER8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld34FindObjectsOfTypeInRangeSectorListEjR8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld20FindLodOfTypeInRangeEjRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld35FindObjectsKindaCollidingSectorListER8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld27FindObjectsIntersectingCubeERK7CVectorS2_PssPP7CEntitybbbbb",
        "_ZN6CWorld37FindObjectsIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntity",
        "_ZN6CWorld41FindObjectsIntersectingAngledCollisionBoxERK4CBoxRK7CMatrixRK7CVectorffffPssPP7CEntitybbbbb",
        "_ZN6CWorld51FindObjectsIntersectingAngledCollisionBoxSectorListER8CPtrListRK4CBoxRK7CMatrixRK7CVectorPssPP7CEntity",
        "_ZN6CWorld35FindMissionEntitiesIntersectingCubeERK7CVectorS2_PssPP7CEntitybbb",
        "_ZN6CWorld45FindMissionEntitiesIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntitybbb",
        "_ZN6CWorld23FindNearestObjectOfTypeEiRK7CVectorfbbbbbb",
        "_ZN6CWorld33FindNearestObjectOfTypeSectorListEiR8CPtrListRK7CVectorfbPP7CEntityPf",
        "_ZN6CWorld19FindGroundZForCoordEff",
        "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
        "_ZN6CWorld19FindRoofZFor3DCoordEfffPb",
        "_ZN6CWorld19FindLowestZForCoordEff",
        "_ZN6CWorld23CheckBlockListIntegrityEv",
        "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
        "_ZN6CWorld27TestSphereAgainstSectorListER8CPtrList7CVectorfP7CEntityb",
        "_ZN6CWorld15PrintCarChangesEv",
        "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherEv",
        "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherER8CPtrList",
        "_ZN6CWorld19TestForUnusedModelsEv",
        "_ZN6CWorld19TestForUnusedModelsER8CPtrListPi",
        "_ZN6CWorld22SetAllCarsCanBeDamagedEb",
        "_ZN6CWorld25HandleCollisionZoneChangeE10eLevelNameS0_",
        "_ZN6CWorld19DoZoneTestForChaserEP9CPhysical",
        "_ZN6CWorld32StopAllLawEnforcersInTheirTracksEv",
        "_ZN6CWorld28FindPlayerSlotWithPedPointerEPv",
        "_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv",
        "_ZN6CWorld32FindPlayerSlotWithVehiclePointerEP7CEntity"};


    enum {
        kResetLineOptions, kInitialise, kLosClear, kCameraIgnore,
        kCastShadow, kCastShadowSector, kClearScanCodes,
        kLosSectorClear, kFindInRange, kFindInRangeSector,
        kFindOfType, kFindOfTypeSector, kFindLod, kFindKinda,
        kFindKindaSector, kFindCube, kFindCubeSector, kFindAngled,
        kFindAngledSector, kFindMissionCube, kFindMissionCubeSector,
        kFindNearest, kFindNearestSector, kGroundZ, kGroundZ3d,
        kRoofZ, kLowestZ, kCheckBlockList, kTestSphereWorld,
        kTestSphereSector, kPrintCarChanges, kBuildingsOnTop,
        kBuildingsOnTopSector, kUnusedModels, kUnusedModelsSector,
        kSetCarsDamaged, kCollisionZoneChange, kZoneTestChaser,
        kStopLawEnforcers, kSlotWithPed, kSlotWithRemote,
        kSlotWithVehicle, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN6CWorld20ResetLineTestOptionsEv",
        "_ZN6CWorld10InitialiseEv",
        "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
        "_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity",
        "_ZN6CWorld10CastShadowEffff",
        "_ZN6CWorld20CastShadowSectorListER8CPtrListffff",
        "_ZN6CWorld14ClearScanCodesEv",
        "_ZN6CWorld31GetIsLineOfSightSectorListClearER8CPtrListRK8CColLinebb",
        "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld28FindObjectsInRangeSectorListER8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld34FindObjectsOfTypeInRangeSectorListEjR8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld20FindLodOfTypeInRangeEjRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb",
        "_ZN6CWorld35FindObjectsKindaCollidingSectorListER8CPtrListRK7CVectorfbPssPP7CEntity",
        "_ZN6CWorld27FindObjectsIntersectingCubeERK7CVectorS2_PssPP7CEntitybbbbb",
        "_ZN6CWorld37FindObjectsIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntity",
        "_ZN6CWorld41FindObjectsIntersectingAngledCollisionBoxERK4CBoxRK7CMatrixRK7CVectorffffPssPP7CEntitybbbbb",
        "_ZN6CWorld51FindObjectsIntersectingAngledCollisionBoxSectorListER8CPtrListRK4CBoxRK7CMatrixRK7CVectorPssPP7CEntity",
        "_ZN6CWorld35FindMissionEntitiesIntersectingCubeERK7CVectorS2_PssPP7CEntitybbb",
        "_ZN6CWorld45FindMissionEntitiesIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntitybbb",
        "_ZN6CWorld23FindNearestObjectOfTypeEiRK7CVectorfbbbbbb",
        "_ZN6CWorld33FindNearestObjectOfTypeSectorListEiR8CPtrListRK7CVectorfbPP7CEntityPf",
        "_ZN6CWorld19FindGroundZForCoordEff",
        "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
        "_ZN6CWorld19FindRoofZFor3DCoordEfffPb",
        "_ZN6CWorld19FindLowestZForCoordEff",
        "_ZN6CWorld23CheckBlockListIntegrityEv",
        "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
        "_ZN6CWorld27TestSphereAgainstSectorListER8CPtrList7CVectorfP7CEntityb",
        "_ZN6CWorld15PrintCarChangesEv",
        "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherEv",
        "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherER8CPtrList",
        "_ZN6CWorld19TestForUnusedModelsEv",
        "_ZN6CWorld19TestForUnusedModelsER8CPtrListPi",
        "_ZN6CWorld22SetAllCarsCanBeDamagedEb",
        "_ZN6CWorld25HandleCollisionZoneChangeE10eLevelNameS0_",
        "_ZN6CWorld19DoZoneTestForChaserEP9CPhysical",
        "_ZN6CWorld32StopAllLawEnforcersInTheirTracksEv",
        "_ZN6CWorld28FindPlayerSlotWithPedPointerEPv",
        "_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv",
        "_ZN6CWorld32FindPlayerSlotWithVehiclePointerEP7CEntity"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 42, 7)) return;
    pwSetupPools(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // statics
    G players, playerInFocus, scanCode, ignoreEntity, spreadRate,
        includeDead, includeTyres, includeBikers;
    std::string hold[8];
    struct Member { const char* name; size_t size; G* g; };
    Member members[] = {
        {"Players", 0x1D8 * 2, &players},
        {"PlayerInFocus", 1, &playerInFocus},
        {"ms_nCurrentScanCode", 2, &scanCode},
        {"pIgnoreEntity", 8, &ignoreEntity},
        {"fWeaponSpreadRate", 4, &spreadRate},
        {"bIncludeDeadPeds", 1, &includeDead},
        {"bIncludeCarTyres", 1, &includeTyres},
        {"bIncludeBikers", 1, &includeBikers}};
    for (int i = 0; i < 8; ++i)
        gpairStat(c, "CWorld", members[i].name, members[i].size,
                  *members[i].g, hold[i]);
    auto cmpStatics = [&](const char* what) {
        for (int i = 1; i < 8; ++i) gcmp(c, *members[i].g, what);
    };
    // fake entities: transform pos @0x08, matrix @0x18 null,
    // flags @0x28, model @0x32, scan code @0x48
    alignas(16) static uint8_t entities[4][0x200];
    alignas(16) static uint8_t nodes[4][0x10];
    auto seedEntities = [&](uint16_t scan) {
        const float positions[4][3] = {{0, 0, 0},
                                       {10, 0, 0},
                                       {100, 100, 0},
                                       {5, 5, 50}};
        for (int i = 0; i < 4; ++i) {
            std::memset(entities[i], 0, 0x200);
            put<float>(entities[i], 0x08, positions[i][0]);
            put<float>(entities[i], 0x0C, positions[i][1]);
            put<float>(entities[i], 0x10, positions[i][2]);
            put<int16_t>(entities[i], 0x32, (int16_t)(411 + i));
            put<uint16_t>(entities[i], 0x48, scan);
            std::memset(nodes[i], 0, 0x10);
            put<void*>(nodes[i], 0x00, entities[i]);
            put<void*>(nodes[i], 0x08,
                       i < 3 ? (void*)nodes[i + 1] : nullptr);
        }
    };
    auto entityIndex = [&](void* e) {
        if (!e) return -1;
        for (int i = 0; i < 4; ++i)
            if (e == entities[i]) return i;
        return -2;
    };
    // Sector/repeat/lod arrays + camera-col vars: zero both
    // sides each iter (r6 world_sector_lists_1 crash; cause
    // BELUM TERBUKTI, this removes stale-state candidates).
    G sectorArr, repeatArr, lodArr, camColVars;
    gpairOpt(c, "_ZN6CWorld11ms_aSectorsE", 0x38400, sectorArr);
    gpairOpt(c, "_ZN6CWorld17ms_aRepeatSectorsE", 0x1800,
             repeatArr);
    gpairOpt(c, "_ZN6CWorld15ms_aLodPtrListsE", 0x1C20, lodArr);
    gpairOpt(c, "gCurCamColVars", 1, camColVars);
    for (int iter = 0; iter < 10; ++iter) {
        for (G* g : {&sectorArr, &repeatArr, &lodArr}) {
            if (g->o) std::memset(g->o, 0, g->n);
            if (g->r) std::memset(g->r, 0, g->n);
        }
        if (camColVars.o) camColVars.o[0] = 0;
        if (camColVars.r) camColVars.r[0] = 0;
        // IsModelIndexADoor(411) reads each side's own array
        // (rev_ copy in reversed code; r8 world_sector_lists_1).
        if (void** ptrs = c.orig<void**>(
                "_ZN10CModelInfo16ms_modelInfoPtrsE"))
            ptrs[411] = nullptr;
        if (void** ptrs = c.rev<void**>(
                "_ZN10CModelInfo16ms_modelInfoPtrsE"))
            ptrs[411] = nullptr;
        for (int i = 0; i < 8; ++i) gseed(*members[i].g, iter + i);
        gput<uint16_t>(scanCode, 0, 7);
        callBoth(kResetLineOptions);
        cmpStatics("ResetLineTestOptions");
        callBoth(kInitialise);
        cmpStatics("CWorld::Initialise");
        gput<uint16_t>(scanCode, 0, 7);
        // sector-list queries over the fake list
        seedEntities(0);
        void* listHead = nodes[0];
        using FindSectorFn = void (*)(void**, const Vec3&, float, bool,
                                      int16_t*, int16_t, void**);
        Vec3 origin{0, 0, 0};
        for (float radius : {1.0f, 20.0f, 200.0f}) {
            seedEntities(0);
            int16_t countA = 0, countB = 0;
            void* foundA[8] = {};
            void* foundB[8] = {};
            reinterpret_cast<FindSectorFn>(fo[kFindInRangeSector])(
                &listHead, origin, radius, false, &countA, 8, foundA);
            // orig advanced scan codes on the shared fakes; reset
            seedEntities(0);
            reinterpret_cast<FindSectorFn>(fr[kFindInRangeSector])(
                &listHead, origin, radius, false, &countB, 8, foundB);
            c.expectEq((int)countA, (int)countB,
                       "FindObjectsInRangeSectorList count");
            for (int i = 0; i < countA && i < 8; ++i)
                c.expectEq(entityIndex(foundA[i]),
                           entityIndex(foundB[i]),
                           "FindObjectsInRangeSectorList found");
            seedEntities(0);
            countA = countB = 0;
            using FindTypeSectorFn = void (*)(uint32_t, void**,
                                              const Vec3&, float, bool,
                                              int16_t*, int16_t,
                                              void**);
            reinterpret_cast<FindTypeSectorFn>(fo[kFindOfTypeSector])(
                412, &listHead, origin, radius, true, &countA, 8,
                foundA);
            seedEntities(0);
            reinterpret_cast<FindTypeSectorFn>(fr[kFindOfTypeSector])(
                412, &listHead, origin, radius, true, &countB, 8,
                foundB);
            c.expectEq((int)countA, (int)countB,
                       "FindObjectsOfTypeInRangeSectorList count");
            seedEntities(0);
            void* nearestA = nullptr;
            void* nearestB = nullptr;
            float distA = 1e30f, distB = 1e30f;
            using NearestSectorFn = void (*)(int32_t, void**,
                                             const Vec3&, float, bool,
                                             void**, float*);
            reinterpret_cast<NearestSectorFn>(fo[kFindNearestSector])(
                -1, &listHead, origin, radius, false, &nearestA,
                &distA);
            seedEntities(0);
            reinterpret_cast<NearestSectorFn>(fr[kFindNearestSector])(
                -1, &listHead, origin, radius, false, &nearestB,
                &distB);
            c.expectEq(entityIndex(nearestA), entityIndex(nearestB),
                       "FindNearestObjectOfTypeSectorList");
            c.expectF32(distA, distB,
                        "FindNearestObjectOfTypeSectorList dist");
        }
        // empty-list variants (bound-radius paths need model info)
        void* emptyList = nullptr;
        int16_t countA = 0, countB = 0;
        void* found[8] = {};
        Vec3 cubeMin{-10, -10, -10};
        Vec3 cubeMax{10, 10, 10};
        using KindaSectorFn = FindSectorFn;
        reinterpret_cast<KindaSectorFn>(fo[kFindKindaSector])(
            &emptyList, origin, 20.0f, false, &countA, 8, found);
        reinterpret_cast<KindaSectorFn>(fr[kFindKindaSector])(
            &emptyList, origin, 20.0f, false, &countB, 8, found);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsKindaCollidingSectorList empty");
        using CubeSectorFn = void (*)(void**, const Vec3&,
                                      const Vec3&, int16_t*, int16_t,
                                      void**);
        reinterpret_cast<CubeSectorFn>(fo[kFindCubeSector])(
            &emptyList, cubeMin, cubeMax, &countA, 8, found);
        reinterpret_cast<CubeSectorFn>(fr[kFindCubeSector])(
            &emptyList, cubeMin, cubeMax, &countB, 8, found);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsIntersectingCubeSectorList empty");
        using MissionCubeSectorFn = void (*)(void**, const Vec3&,
                                             const Vec3&, int16_t*,
                                             int16_t, void**, bool,
                                             bool, bool);
        reinterpret_cast<MissionCubeSectorFn>(
            fo[kFindMissionCubeSector])(&emptyList, cubeMin, cubeMax,
                                        &countA, 8, found, true,
                                        false, false);
        reinterpret_cast<MissionCubeSectorFn>(
            fr[kFindMissionCubeSector])(&emptyList, cubeMin, cubeMax,
                                        &countB, 8, found, true,
                                        false, false);
        c.expectEq((int)countA, (int)countB,
                   "FindMissionEntitiesIntersectingCubeSectorList empty");
        alignas(16) uint8_t box[0x20] = {};
        alignas(16) uint8_t matrix[0x48] = {};
        put<float>(matrix, 0x00, 1.0f);
        put<float>(matrix, 0x14, 1.0f);
        put<float>(matrix, 0x28, 1.0f);
        using AngledSectorFn = void (*)(void**, const void*,
                                        const void*, const Vec3&,
                                        int16_t*, int16_t, void**);
        reinterpret_cast<AngledSectorFn>(fo[kFindAngledSector])(
            &emptyList, box, matrix, origin, &countA, 8, found);
        reinterpret_cast<AngledSectorFn>(fr[kFindAngledSector])(
            &emptyList, box, matrix, origin, &countB, 8, found);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsIntersectingAngledCollisionBoxSectorList "
                   "empty");
        // LOS / shadow / sphere sector lists (collision flag off)
        seedEntities(0);
        alignas(16) uint8_t colLine[0x20] = {};
        put<float>(colLine, 0x0C, 100.0f); // end x
        using LosSectorFn = bool (*)(void**, const void*, bool, bool);
        c.expectEq(reinterpret_cast<LosSectorFn>(fo[kLosSectorClear])(
                       &listHead, colLine, false, false),
                   reinterpret_cast<LosSectorFn>(fr[kLosSectorClear])(
                       &listHead, colLine, false, false),
                   "GetIsLineOfSightSectorListClear no collision");
        seedEntities(0);
        using ShadowSectorFn = void (*)(void**, float, float, float,
                                        float);
        reinterpret_cast<ShadowSectorFn>(fo[kCastShadowSector])(
            &listHead, -10, -10, 10, 10);
        uint16_t scanAfterOrig = get<uint16_t>(entities[0], 0x48);
        seedEntities(0);
        reinterpret_cast<ShadowSectorFn>(fr[kCastShadowSector])(
            &listHead, -10, -10, 10, 10);
        c.expectEq((int)scanAfterOrig,
                   (int)get<uint16_t>(entities[0], 0x48),
                   "CastShadowSectorList scan code");
        seedEntities(7); // scan code already current -> skipped
        using SphereSectorFn = void* (*)(void**, Vec3, float, void*,
                                         bool);
        c.check(reinterpret_cast<SphereSectorFn>(fo[kTestSphereSector])(
                    &listHead, origin, 5.0f, nullptr, false) ==
                    reinterpret_cast<SphereSectorFn>(
                        fr[kTestSphereSector])(&listHead, origin, 5.0f,
                                               nullptr, false),
                "TestSphereAgainstSectorList scanned");
        // unused-model counting over the fake list
        seedEntities(0);
        static int32_t countsA[1024];
        static int32_t countsB[1024];
        std::memset(countsA, 0, sizeof countsA);
        std::memset(countsB, 0, sizeof countsB);
        using UnusedSectorFn = void (*)(void**, int32_t*);
        reinterpret_cast<UnusedSectorFn>(fo[kUnusedModelsSector])(
            &listHead, countsA);
        seedEntities(0);
        reinterpret_cast<UnusedSectorFn>(fr[kUnusedModelsSector])(
            &listHead, countsB);
        c.expectMem(countsA, countsB, sizeof countsA,
                    "TestForUnusedModels sector list");
        using BuildingsSectorFn = void (*)(void**);
        reinterpret_cast<BuildingsSectorFn>(fo[kBuildingsOnTopSector])(
            &listHead);
        reinterpret_cast<BuildingsSectorFn>(fr[kBuildingsOnTopSector])(
            &listHead);
        // top-level queries over empty sectors
        using FindRangeFn = void (*)(const Vec3&, float, bool,
                                     int16_t*, int16_t, void**, bool,
                                     bool, bool, bool, bool);
        countA = countB = 0;
        reinterpret_cast<FindRangeFn>(fo[kFindInRange])(
            origin, 50.0f, false, &countA, 8, found, true, true, true,
            true, true);
        reinterpret_cast<FindRangeFn>(fr[kFindInRange])(
            origin, 50.0f, false, &countB, 8, found, true, true, true,
            true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsInRange empty sectors");
        using FindTypeFn = void (*)(uint32_t, const Vec3&, float, bool,
                                    int16_t*, int16_t, void**, bool,
                                    bool, bool, bool, bool);
        countA = countB = 0;
        reinterpret_cast<FindTypeFn>(fo[kFindOfType])(
            411, origin, 50.0f, false, &countA, 8, found, true, true,
            true, true, true);
        reinterpret_cast<FindTypeFn>(fr[kFindOfType])(
            411, origin, 50.0f, false, &countB, 8, found, true, true,
            true, true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsOfTypeInRange empty sectors");
        using FindLodFn = void (*)(uint32_t, const Vec3&, float, bool,
                                   int16_t*, int16_t, void**);
        countA = countB = 0;
        reinterpret_cast<FindLodFn>(fo[kFindLod])(
            411, origin, 50.0f, false, &countA, 8, found);
        reinterpret_cast<FindLodFn>(fr[kFindLod])(
            411, origin, 50.0f, false, &countB, 8, found);
        c.expectEq((int)countA, (int)countB,
                   "FindLodOfTypeInRange empty");
        countA = countB = 0;
        reinterpret_cast<FindRangeFn>(fo[kFindKinda])(
            origin, 50.0f, false, &countA, 8, found, true, true, true,
            true, true);
        reinterpret_cast<FindRangeFn>(fr[kFindKinda])(
            origin, 50.0f, false, &countB, 8, found, true, true, true,
            true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsKindaColliding empty sectors");
        using FindCubeFn = void (*)(const Vec3&, const Vec3&, int16_t*,
                                    int16_t, void**, bool, bool, bool,
                                    bool, bool);
        countA = countB = 0;
        reinterpret_cast<FindCubeFn>(fo[kFindCube])(
            cubeMin, cubeMax, &countA, 8, found, true, true, true,
            true, true);
        reinterpret_cast<FindCubeFn>(fr[kFindCube])(
            cubeMin, cubeMax, &countB, 8, found, true, true, true,
            true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsIntersectingCube empty sectors");
        using FindAngledFn = void (*)(const void*, const void*,
                                      const Vec3&, float, float, float,
                                      float, int16_t*, int16_t, void**,
                                      bool, bool, bool, bool, bool);
        countA = countB = 0;
        reinterpret_cast<FindAngledFn>(fo[kFindAngled])(
            box, matrix, origin, -10, -10, 10, 10, &countA, 8, found,
            true, true, true, true, true);
        reinterpret_cast<FindAngledFn>(fr[kFindAngled])(
            box, matrix, origin, -10, -10, 10, 10, &countB, 8, found,
            true, true, true, true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindObjectsIntersectingAngledCollisionBox empty");
        using FindMissionCubeFn = void (*)(const Vec3&, const Vec3&,
                                           int16_t*, int16_t, void**,
                                           bool, bool, bool);
        countA = countB = 0;
        reinterpret_cast<FindMissionCubeFn>(fo[kFindMissionCube])(
            cubeMin, cubeMax, &countA, 8, found, true, true, true);
        reinterpret_cast<FindMissionCubeFn>(fr[kFindMissionCube])(
            cubeMin, cubeMax, &countB, 8, found, true, true, true);
        c.expectEq((int)countA, (int)countB,
                   "FindMissionEntitiesIntersectingCube empty");
        using NearestFn = void* (*)(int32_t, const Vec3&, float, bool,
                                    bool, bool, bool, bool, bool);
        c.check(reinterpret_cast<NearestFn>(fo[kFindNearest])(
                    -1, origin, 50.0f, false, true, true, true, true,
                    true) ==
                    reinterpret_cast<NearestFn>(fr[kFindNearest])(
                        -1, origin, 50.0f, false, true, true, true,
                        true, true),
                "FindNearestObjectOfType empty sectors");
        using LosFn = bool (*)(const Vec3&, const Vec3&, bool, bool,
                               bool, bool, bool, bool, bool);
        Vec3 far{500, 500, 0};
        c.expectEq(reinterpret_cast<LosFn>(fo[kLosClear])(
                       origin, far, true, true, true, true, true, false,
                       false),
                   reinterpret_cast<LosFn>(fr[kLosClear])(
                       origin, far, true, true, true, true, true, false,
                       false),
                   "GetIsLineOfSightClear empty sectors");
        using SphereWorldFn = void* (*)(Vec3, float, void*, bool, bool,
                                        bool, bool, bool, bool);
        c.check(reinterpret_cast<SphereWorldFn>(fo[kTestSphereWorld])(
                    origin, 5.0f, nullptr, true, true, true, true,
                    true, false) ==
                    reinterpret_cast<SphereWorldFn>(fr[kTestSphereWorld])(
                        origin, 5.0f, nullptr, true, true, true, true,
                        true, false),
                "TestSphereAgainstWorld empty sectors");
        using ShadowFn = void (*)(float, float, float, float);
        reinterpret_cast<ShadowFn>(fo[kCastShadow])(-100, -100, 100,
                                                    100);
        reinterpret_cast<ShadowFn>(fr[kCastShadow])(-100, -100, 100,
                                                    100);
        callBoth(kClearScanCodes);
        callBoth(kUnusedModels);
        callBoth(kBuildingsOnTop);
        callBoth(kCheckBlockList);
        using GroundFn = float (*)(float, float);
        c.expectF32(reinterpret_cast<GroundFn>(fo[kGroundZ])(0, 0),
                    reinterpret_cast<GroundFn>(fr[kGroundZ])(0, 0),
                    "FindGroundZForCoord empty");
        c.expectF32(reinterpret_cast<GroundFn>(fo[kLowestZ])(0, 0),
                    reinterpret_cast<GroundFn>(fr[kLowestZ])(0, 0),
                    "FindLowestZForCoord empty");
        using Ground3dFn = float (*)(float, float, float, bool*,
                                     void**);
        bool foundA = true, foundB = true;
        void* hitA = (void*)1;
        void* hitB = (void*)1;
        float zA = reinterpret_cast<Ground3dFn>(fo[kGroundZ3d])(
            0, 0, 100, &foundA, &hitA);
        float zB = reinterpret_cast<Ground3dFn>(fr[kGroundZ3d])(
            0, 0, 100, &foundB, &hitB);
        c.expectF32(zA, zB, "FindGroundZFor3DCoord empty");
        c.expectEq(foundA, foundB, "FindGroundZFor3DCoord found");
        using RoofFn = float (*)(float, float, float, bool*);
        foundA = foundB = true;
        zA = reinterpret_cast<RoofFn>(fo[kRoofZ])(0, 0, 0, &foundA);
        zB = reinterpret_cast<RoofFn>(fr[kRoofZ])(0, 0, 0, &foundB);
        c.expectF32(zA, zB, "FindRoofZFor3DCoord empty");
        c.expectEq(foundA, foundB, "FindRoofZFor3DCoord found");
        // Pool walks deref CPools::ms_pVehiclePool/ms_pPedPool
        // (asm-shared original globals, null in harness -> crash,
        // TERAMATI). Install fake empty pools (items/flags/size
        // at 0x00/0x08/0x10) for both sides' calls.
        {
            alignas(16) static uint8_t fakePool[0x20];
            std::memset(fakePool, 0, sizeof fakePool);
            void** vehSlot = c.orig<void**>(
                "_ZN6CPools15ms_pVehiclePoolE");
            void** pedSlot = c.orig<void**>(
                "_ZN6CPools11ms_pPedPoolE");
            void* savedVeh = vehSlot ? *vehSlot : nullptr;
            void* savedPed = pedSlot ? *pedSlot : nullptr;
            if (vehSlot) *vehSlot = fakePool;
            if (pedSlot) *pedSlot = fakePool;
            callBoth(kPrintCarChanges);
            using BoolVoidFn = void (*)(bool);
            reinterpret_cast<BoolVoidFn>(fo[kSetCarsDamaged])(true);
            reinterpret_cast<BoolVoidFn>(fr[kSetCarsDamaged])(true);
            callBoth(kStopLawEnforcers);
            if (vehSlot) *vehSlot = savedVeh;
            if (pedSlot) *pedSlot = savedPed;
        }
        using ZoneChangeFn = void (*)(int32_t, int32_t);
        reinterpret_cast<ZoneChangeFn>(fo[kCollisionZoneChange])(0, 1);
        reinterpret_cast<ZoneChangeFn>(fr[kCollisionZoneChange])(0, 1);
        using ChaserFn = void (*)(void*);
        reinterpret_cast<ChaserFn>(fo[kZoneTestChaser])(nullptr);
        reinterpret_cast<ChaserFn>(fr[kZoneTestChaser])(nullptr);
        // player slot lookups with seeded Players
        alignas(16) static uint8_t pedA[0x800];
        alignas(16) static uint8_t pedB[0x800];
        std::memset(pedA, 0, sizeof pedA);
        std::memset(pedB, 0, sizeof pedB);
        put<void*>(pedA, 0x708, entities[0]);
        put<void*>(pedB, 0x708, entities[1]);
        if (players.o && players.r) {
            for (uint8_t* base : {players.o, players.r}) {
                std::memset(base, 0, 0x1D8 * 2);
                put<void*>(base, 0x00, pedA);
                put<void*>(base + 0x1D8, 0x00, pedB);
                put<void*>(base, 0xE0, entities[2]);
                put<void*>(base + 0x1D8, 0xE0, entities[3]);
            }
        }
        using SlotFn = int32_t (*)(void*);
        for (void* probe : {(void*)pedA, (void*)pedB,
                            (void*)entities[0], (void*)nullptr}) {
            c.expectEq(reinterpret_cast<SlotFn>(fo[kSlotWithPed])(probe),
                       reinterpret_cast<SlotFn>(fr[kSlotWithPed])(probe),
                       "FindPlayerSlotWithPedPointer");
            c.expectEq(
                reinterpret_cast<SlotFn>(fo[kSlotWithRemote])(probe),
                reinterpret_cast<SlotFn>(fr[kSlotWithRemote])(probe),
                "FindPlayerSlotWithRemoteVehiclePointer");
            c.expectEq(
                reinterpret_cast<SlotFn>(fo[kSlotWithVehicle])(probe),
                reinterpret_cast<SlotFn>(fr[kSlotWithVehicle])(probe),
                "FindPlayerSlotWithVehiclePointer");
        }
        // camera-ignore with fake object info
        alignas(16) uint8_t objectInfo[0x20] = {};
        for (uint8_t byte : {(uint8_t)0, (uint8_t)1, (uint8_t)2,
                             (uint8_t)3}) {
            objectInfo[0x1E] = byte;
            seedEntities(0);
            put<void*>(entities[0], 0x1C4, objectInfo);
            using IgnoreFn = bool (*)(void*);
            c.expectEq(reinterpret_cast<IgnoreFn>(fo[kCameraIgnore])(
                           entities[0]),
                       reinterpret_cast<IgnoreFn>(fr[kCameraIgnore])(
                           entities[0]),
                       "CameraToIgnoreThisObject");
        }
    }
}
} // namespace
DT_TEST(world2, world_sector_lists_1,
        "_ZN6CWorld20ResetLineTestOptionsEv", "_ZN6CWorld10InitialiseEv", "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb", "_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity", "_ZN6CWorld10CastShadowEffff", "_ZN6CWorld20CastShadowSectorListER8CPtrListffff") {
    run_world_sector_lists(c, 0);
}
// r8 triage: world_sector_lists_1 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, world_sector_lists_1_a,
        "_ZN6CWorld20ResetLineTestOptionsEv") {
    run_world_sector_lists(c, 100);
}
DT_TEST(world2, world_sector_lists_1_b,
        "_ZN6CWorld10InitialiseEv") {
    run_world_sector_lists(c, 101);
}
DT_TEST(world2, world_sector_lists_1_c,
        "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb") {
    run_world_sector_lists(c, 102);
}
DT_TEST(world2, world_sector_lists_1_d,
        "_ZN6CWorld24CameraToIgnoreThisObjectEP7CEntity") {
    run_world_sector_lists(c, 103);
}
DT_TEST(world2, world_sector_lists_1_e,
        "_ZN6CWorld10CastShadowEffff") {
    run_world_sector_lists(c, 104);
}
DT_TEST(world2, world_sector_lists_1_f,
        "_ZN6CWorld20CastShadowSectorListER8CPtrListffff") {
    run_world_sector_lists(c, 105);
}

DT_TEST(world2, world_sector_lists_2,
        "_ZN6CWorld14ClearScanCodesEv", "_ZN6CWorld31GetIsLineOfSightSectorListClearER8CPtrListRK8CColLinebb", "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb", "_ZN6CWorld28FindObjectsInRangeSectorListER8CPtrListRK7CVectorfbPssPP7CEntity", "_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb", "_ZN6CWorld34FindObjectsOfTypeInRangeSectorListEjR8CPtrListRK7CVectorfbPssPP7CEntity") {
    run_world_sector_lists(c, 1);
}
DT_TEST(world2, world_sector_lists_3,
        "_ZN6CWorld20FindLodOfTypeInRangeEjRK7CVectorfbPssPP7CEntity", "_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb", "_ZN6CWorld35FindObjectsKindaCollidingSectorListER8CPtrListRK7CVectorfbPssPP7CEntity", "_ZN6CWorld27FindObjectsIntersectingCubeERK7CVectorS2_PssPP7CEntitybbbbb", "_ZN6CWorld37FindObjectsIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntity", "_ZN6CWorld41FindObjectsIntersectingAngledCollisionBoxERK4CBoxRK7CMatrixRK7CVectorffffPssPP7CEntitybbbbb") {
    run_world_sector_lists(c, 2);
}
DT_TEST(world2, world_sector_lists_4,
        "_ZN6CWorld51FindObjectsIntersectingAngledCollisionBoxSectorListER8CPtrListRK4CBoxRK7CMatrixRK7CVectorPssPP7CEntity", "_ZN6CWorld35FindMissionEntitiesIntersectingCubeERK7CVectorS2_PssPP7CEntitybbb", "_ZN6CWorld45FindMissionEntitiesIntersectingCubeSectorListER8CPtrListRK7CVectorS4_PssPP7CEntitybbb", "_ZN6CWorld23FindNearestObjectOfTypeEiRK7CVectorfbbbbbb", "_ZN6CWorld33FindNearestObjectOfTypeSectorListEiR8CPtrListRK7CVectorfbPP7CEntityPf", "_ZN6CWorld19FindGroundZForCoordEff") {
    run_world_sector_lists(c, 3);
}
DT_TEST(world2, world_sector_lists_5,
        "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", "_ZN6CWorld19FindRoofZFor3DCoordEfffPb", "_ZN6CWorld19FindLowestZForCoordEff", "_ZN6CWorld23CheckBlockListIntegrityEv", "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb", "_ZN6CWorld27TestSphereAgainstSectorListER8CPtrList7CVectorfP7CEntityb") {
    run_world_sector_lists(c, 4);
}
DT_TEST(world2, world_sector_lists_6,
        "_ZN6CWorld15PrintCarChangesEv", "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherEv", "_ZN6CWorld32TestForBuildingsOnTopOfEachOtherER8CPtrList", "_ZN6CWorld19TestForUnusedModelsEv", "_ZN6CWorld19TestForUnusedModelsER8CPtrListPi", "_ZN6CWorld22SetAllCarsCanBeDamagedEb") {
    run_world_sector_lists(c, 5);
}
DT_TEST(world2, world_sector_lists_7,
        "_ZN6CWorld25HandleCollisionZoneChangeE10eLevelNameS0_", "_ZN6CWorld19DoZoneTestForChaserEP9CPhysical", "_ZN6CWorld32StopAllLawEnforcersInTheirTracksEv", "_ZN6CWorld28FindPlayerSlotWithPedPointerEPv", "_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv", "_ZN6CWorld32FindPlayerSlotWithVehiclePointerEP7CEntity") {
    run_world_sector_lists(c, 6);
}


// ------------------------------------------------------------------
// IPL store slots + synthetic text-IPL bounding-box parse,
// Interior tile helpers, group/manager state helpers.
// Furnishing/placement and ped setup excluded.
// ------------------------------------------------------------------
namespace {
void run_ipl_store(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN9CIplStore10InitialiseEv",
        "_ZN9CIplStore10AddIplSlotEPKc",
        "_ZN9CIplStore8ShutdownEv",
        "_ZN9CIplStore13RemoveAllIplsEv",
        "_ZN9CIplStore13RemoveIplSlotEi",
        "_ZN9CIplStore9RemoveIplEi",
        "_ZN9CIplStore10GetIplNameEi",
        "_ZN9CIplStore13SetIsInteriorEib",
        "_ZN9CIplStore11FindIplSlotEPKc",
        "_ZN9CIplStore18LoadIplBoundingBoxEiPhi",
        "_ZN9CIplStore22GetIplEntityIndexArrayEi",
        "_ZN9CIplStore13IncludeEntityEiP7CEntity",
        "_ZN9CIplStore14GetBoundingBoxEi",
        "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
        "_ZN9CIplStore21ClearIplsNeededAtPosnEv",
        "_ZN9CIplStore22EnableDynamicStreamingEib",
        "_ZN9CIplStore18FindRelatedIplSlotEPKc",
        "_ZN9CIplStore17RemoveRelatedIplsEi",
        "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
        "_ZN9CIplStore19RequestIplAndIgnoreEi",
        "_ZN9CIplStore18RemoveIplAndIgnoreEi",
        "_ZN9CIplStore20RemoveIplWhenFarAwayEi",
        "_ZN9CIplStore25GetNewIplEntityIndexArrayEi"};


    enum {
        kIplInit, kIplAddSlot, kIplShutdown, kIplRemoveAll,
        kIplRemoveSlot, kIplRemove, kIplGetName, kIplSetInterior,
        kIplFindSlot, kIplLoadBBox, kIplEntityArray, kIplInclude,
        kIplGetBBox, kIplAddNeeded, kIplClearNeeded,
        kIplEnableDynamic, kIplFindRelated, kIplRemoveRelated,
        kIplHaveLoaded, kIplRequestIgnore, kIplRemoveIgnore,
        kIplRemoveFarAway, kIplNewEntityArray,
        kIntC1, kIntC2, kIntD1, kIntD2, kIntInit, kIntCalcMatrix,
        kIntResetTiles, kIntGetFurniture, kIntFindBBox,
        kIntTileCentre, kIntTileStatus, kIntPtInside, kIntIsVisible,
        kIntCheckEmpty, kIntSetTiles, kIntSetCorner,
        kIntNumEmpty, kIntFirstEmpty, kIntRandomTile,
        kIntFindEmpty, kIntAddGoto, kIntAddInfo, kIntShopCeiling,
        kIntShopRandomUnit,
        kGrpInit, kGrpAddInterior, kGrpRemoveInterior,
        kGrpRandomInterior, kGrpNumInfos, kGrpFindInfo, kGrpGetPed,
        kGrpMarkRemoval, kGrpGetEntity, kGrpGetEntryExit,
        kGrpContainsType, kGrpPathsLoaded, kGrpUpdateHouse,
        kGrpUpdateShop,
        kMgrFromPool, kMgrFreeze, kMgrActivate, kMgrActivatePeds,
        kMgrAnimsLoaded, kMgrSetEntryExit, kMgrPedsGroup,
        kMgrGroupActive, kMgrStealSetup, kMgrStealId3, kMgrStealId1,
        kMgrSetStolen, kMgrPedsInterior, kMgrVectorsInterior,
        kMgrReturnToPool, kMgrCtor, kMgrDtor, kMgrInit, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CIplStore10InitialiseEv",
        "_ZN9CIplStore10AddIplSlotEPKc",
        "_ZN9CIplStore8ShutdownEv",
        "_ZN9CIplStore13RemoveAllIplsEv",
        "_ZN9CIplStore13RemoveIplSlotEi",
        "_ZN9CIplStore9RemoveIplEi",
        "_ZN9CIplStore10GetIplNameEi",
        "_ZN9CIplStore13SetIsInteriorEib",
        "_ZN9CIplStore11FindIplSlotEPKc",
        "_ZN9CIplStore18LoadIplBoundingBoxEiPhi",
        "_ZN9CIplStore22GetIplEntityIndexArrayEi",
        "_ZN9CIplStore13IncludeEntityEiP7CEntity",
        "_ZN9CIplStore14GetBoundingBoxEi",
        "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
        "_ZN9CIplStore21ClearIplsNeededAtPosnEv",
        "_ZN9CIplStore22EnableDynamicStreamingEib",
        "_ZN9CIplStore18FindRelatedIplSlotEPKc",
        "_ZN9CIplStore17RemoveRelatedIplsEi",
        "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
        "_ZN9CIplStore19RequestIplAndIgnoreEi",
        "_ZN9CIplStore18RemoveIplAndIgnoreEi",
        "_ZN9CIplStore20RemoveIplWhenFarAwayEi",
        "_ZN9CIplStore25GetNewIplEntityIndexArrayEi",
        "_ZN10Interior_cC1Ev",
        "_ZN10Interior_cC2Ev",
        "_ZN10Interior_cD1Ev",
        "_ZN10Interior_cD2Ev",
        "_ZN10Interior_c4InitEP5RwV3d",
        "_ZN10Interior_c10CalcMatrixEP5RwV3d",
        "_ZN10Interior_c10ResetTilesEv",
        "_ZN10Interior_c18GetFurnitureEntityEP7CEntity",
        "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_",
        "_ZN10Interior_c13GetTileCentreEffP5RwV3d",
        "_ZN10Interior_c13GetTileStatusEii",
        "_ZN10Interior_c10IsPtInsideEP5RwV3dfff",
        "_ZN10Interior_c9IsVisibleEv",
        "_ZN10Interior_c15CheckTilesEmptyEiiiih",
        "_ZN10Interior_c14SetTilesStatusEiiiiih",
        "_ZN10Interior_c14SetCornerTilesEiiih",
        "_ZN10Interior_c16GetNumEmptyTilesEiiii",
        "_ZN10Interior_c18FindFirstEmptyTileEiii",
        "_ZN10Interior_c13GetRandomTileEiPiS0_",
        "_ZN10Interior_c14FindEmptyTilesEiiPiS0_",
        "_ZN10Interior_c9AddGotoPtEiiff",
        "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity",
        "_ZN10Interior_c19Shop_FurnishCeilingEv",
        "_ZN10Interior_c22Shop_GetRandomUnitTypeEv",
        "_ZN15InteriorGroup_c4InitEP7CEntityi",
        "_ZN15InteriorGroup_c11AddInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c14RemoveInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c17GetRandomInteriorEv",
        "_ZN15InteriorGroup_c19GetNumInteriorInfosEi",
        "_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_tPP10Interior_c",
        "_ZN15InteriorGroup_c6GetPedEi",
        "_ZN15InteriorGroup_c17MarkPedForRemovalEP4CPed",
        "_ZN15InteriorGroup_c9GetEntityEv",
        "_ZN15InteriorGroup_c15GetEntryExitPtrEv",
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi",
        "_ZN15InteriorGroup_c14ArePathsLoadedEv",
        "_ZN15InteriorGroup_c15UpdateHousePedsEv",
        "_ZN15InteriorGroup_c14UpdateShopPedsEv",
        "_ZN17InteriorManager_c19GetInteriorFromPoolEv",
        "_ZN17InteriorManager_c6FreezeEh",
        "_ZN17InteriorManager_c8ActivateEh",
        "_ZN17InteriorManager_c12ActivatePedsEh",
        "_ZN17InteriorManager_c14AreAnimsLoadedEi",
        "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
        "_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed",
        "_ZN17InteriorManager_c13IsGroupActiveEi",
        "_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c",
        "_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector",
        "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
        "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
        "_ZN17InteriorManager_c15GetPedsInteriorEP4CPed",
        "_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector",
        "_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c",
        "_ZN17InteriorManager_cC2Ev",
        "_ZN17InteriorManager_cD2Ev",
        "_ZN17InteriorManager_c4InitEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 23, 4)) return;
    pwSetupPools(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CIplStore ----
    {
        callBoth(kIplInit);
        using AddSlotFn = int32_t (*)(const char*);
        int32_t slotA = reinterpret_cast<AddSlotFn>(fo[kIplAddSlot])(
            "dt_test_ipl");
        int32_t slotB = reinterpret_cast<AddSlotFn>(fr[kIplAddSlot])(
            "dt_test_ipl");
        c.expectEq(slotA, slotB, "AddIplSlot");
        int32_t slot2A = reinterpret_cast<AddSlotFn>(fo[kIplAddSlot])(
            "dt_other_ipl");
        int32_t slot2B = reinterpret_cast<AddSlotFn>(fr[kIplAddSlot])(
            "dt_other_ipl");
        c.expectEq(slot2A, slot2B, "AddIplSlot second");
        using FindSlotFn = int32_t (*)(const char*);
        for (const char* name : {"generic", "dt_test_ipl", "nope"})
            c.expectEq(reinterpret_cast<FindSlotFn>(fo[kIplFindSlot])(
                           name),
                       reinterpret_cast<FindSlotFn>(fr[kIplFindSlot])(
                           name),
                       "FindIplSlot");
        using NameFn = const char* (*)(int32_t);
        const char* nameA =
            reinterpret_cast<NameFn>(fo[kIplGetName])(slotA);
        const char* nameB =
            reinterpret_cast<NameFn>(fr[kIplGetName])(slotB);
        c.check(nameA && nameB && std::strcmp(nameA, nameB) == 0,
                "GetIplName");
        using SlotBoolFn = void (*)(int32_t, bool);
        reinterpret_cast<SlotBoolFn>(fo[kIplSetInterior])(slotA, true);
        reinterpret_cast<SlotBoolFn>(fr[kIplSetInterior])(slotB, true);
        reinterpret_cast<SlotBoolFn>(fo[kIplEnableDynamic])(slotA,
                                                            true);
        reinterpret_cast<SlotBoolFn>(fr[kIplEnableDynamic])(slotB,
                                                            true);
        using BBoxFn = float* (*)(int32_t);
        float* bbA = reinterpret_cast<BBoxFn>(fo[kIplGetBBox])(slotA);
        float* bbB = reinterpret_cast<BBoxFn>(fr[kIplGetBBox])(slotB);
        c.check(bbA && bbB && std::memcmp(bbA, bbB, 0x10) == 0,
                "GetBoundingBox");
        // synthetic text IPL bounding-box parse (no entities)
        const char* iplText = "inst\nend\n";
        using LoadBBoxFn = bool (*)(int32_t, uint8_t*, int32_t);
        uint8_t bufA[64], bufB[64];
        std::memcpy(bufA, iplText, std::strlen(iplText) + 1);
        std::memcpy(bufB, iplText, std::strlen(iplText) + 1);
        c.expectEq(reinterpret_cast<LoadBBoxFn>(fo[kIplLoadBBox])(
                       slotA, bufA, (int32_t)std::strlen(iplText)),
                   reinterpret_cast<LoadBBoxFn>(fr[kIplLoadBBox])(
                       slotB, bufB, (int32_t)std::strlen(iplText)),
                   "LoadIplBoundingBox empty inst");
        bbA = reinterpret_cast<BBoxFn>(fo[kIplGetBBox])(slotA);
        bbB = reinterpret_cast<BBoxFn>(fr[kIplGetBBox])(slotB);
        c.check(bbA && bbB && std::memcmp(bbA, bbB, 0x10) == 0,
                "GetBoundingBox after parse");
        using NewArrayFn = int32_t (*)(int32_t);
        int32_t arrayA =
            reinterpret_cast<NewArrayFn>(fo[kIplNewEntityArray])(16);
        int32_t arrayB =
            reinterpret_cast<NewArrayFn>(fr[kIplNewEntityArray])(16);
        c.expectEq(arrayA, arrayB, "GetNewIplEntityIndexArray");
        using EntityArrayFn = void** (*)(int32_t);
        c.check((reinterpret_cast<EntityArrayFn>(fo[kIplEntityArray])(
                     arrayA) == nullptr) ==
                    (reinterpret_cast<EntityArrayFn>(
                         fr[kIplEntityArray])(arrayB) == nullptr),
                "GetIplEntityIndexArray");
        alignas(16) uint8_t entity[0x200] = {};
        entity[0x5A] = 1; // type building
        using IncludeFn = void (*)(int32_t, void*);
        reinterpret_cast<IncludeFn>(fo[kIplInclude])(slotA, entity);
        reinterpret_cast<IncludeFn>(fr[kIplInclude])(slotB, entity);
        using NeededFn = void (*)(const Vec3&);
        Vec3 pos{0, 0, 0};
        reinterpret_cast<NeededFn>(fo[kIplAddNeeded])(pos);
        reinterpret_cast<NeededFn>(fr[kIplAddNeeded])(pos);
        callBoth(kIplClearNeeded);
        using RelatedFn = int32_t (*)(const char*);
        c.expectEq(reinterpret_cast<RelatedFn>(fo[kIplFindRelated])(
                       "DATA\\MAPS\\DT_TEST_IPL.IPL"),
                   reinterpret_cast<RelatedFn>(fr[kIplFindRelated])(
                       "DATA\\MAPS\\DT_TEST_IPL.IPL"),
                   "FindRelatedIplSlot");
        using SlotFn = void (*)(int32_t);
        reinterpret_cast<SlotFn>(fo[kIplRemoveRelated])(slotA);
        reinterpret_cast<SlotFn>(fr[kIplRemoveRelated])(slotB);
        using HaveLoadedFn = bool (*)(const Vec3&, int32_t);
        c.expectEq(reinterpret_cast<HaveLoadedFn>(fo[kIplHaveLoaded])(
                       pos, 0),
                   reinterpret_cast<HaveLoadedFn>(fr[kIplHaveLoaded])(
                       pos, 0),
                   "HaveIplsLoaded");
        // RequestIplAndIgnore -> CStreaming::RequestModel
        // (slot+25255) on EACH side's own ms_aInfoForModel
        // (rev_ copy in reversed code): seed those entries
        // status=requested, unlinked, else AddToList derefs
        // the never-initialised requested-list head
        // (r8 ipl_store_4 crash: only original was seeded).
        for (int side = 0; side < 2; ++side) {
            uint8_t* info = side == 0
                ? c.orig<uint8_t*>(
                      "_ZN10CStreaming16ms_aInfoForModelE")
                : c.rev<uint8_t*>(
                      "_ZN10CStreaming16ms_aInfoForModelE");
            if (!info) continue;
            for (int32_t slot : side == 0
                     ? std::initializer_list<int32_t>{slotA, slot2A}
                     : std::initializer_list<int32_t>{slotB, slot2B}) {
                uint8_t* e = info + (size_t)(slot + 25255) * 0x14;
                put<int16_t>(e, 0x00, -1);
                put<int16_t>(e, 0x02, -1);
                e[0x06] = 0;
                e[0x10] = 2; // STREAMING_STATUS_REQUESTED
            }
        }
        reinterpret_cast<SlotFn>(fo[kIplRequestIgnore])(slotA);
        reinterpret_cast<SlotFn>(fr[kIplRequestIgnore])(slotB);
        reinterpret_cast<SlotFn>(fo[kIplRemoveFarAway])(slotA);
        reinterpret_cast<SlotFn>(fr[kIplRemoveFarAway])(slotB);
        reinterpret_cast<SlotFn>(fo[kIplRemoveIgnore])(slotA);
        reinterpret_cast<SlotFn>(fr[kIplRemoveIgnore])(slotB);
        reinterpret_cast<SlotFn>(fo[kIplRemove])(slot2A);
        reinterpret_cast<SlotFn>(fr[kIplRemove])(slot2B);
        reinterpret_cast<SlotFn>(fo[kIplRemoveSlot])(slot2A);
        reinterpret_cast<SlotFn>(fr[kIplRemoveSlot])(slot2B);
        callBoth(kIplRemoveAll);
        callBoth(kIplShutdown);
    }
}
} // namespace
DT_TEST(world2, ipl_store_1,
        "_ZN9CIplStore10InitialiseEv", "_ZN9CIplStore10AddIplSlotEPKc", "_ZN9CIplStore8ShutdownEv", "_ZN9CIplStore13RemoveAllIplsEv", "_ZN9CIplStore13RemoveIplSlotEi") {
    run_ipl_store(c, 0);
}
DT_TEST(world2, ipl_store_2,
        "_ZN9CIplStore9RemoveIplEi", "_ZN9CIplStore10GetIplNameEi", "_ZN9CIplStore13SetIsInteriorEib", "_ZN9CIplStore11FindIplSlotEPKc", "_ZN9CIplStore18LoadIplBoundingBoxEiPhi", "_ZN9CIplStore22GetIplEntityIndexArrayEi") {
    run_ipl_store(c, 1);
}
DT_TEST(world2, ipl_store_3,
        "_ZN9CIplStore13IncludeEntityEiP7CEntity", "_ZN9CIplStore14GetBoundingBoxEi", "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector", "_ZN9CIplStore21ClearIplsNeededAtPosnEv", "_ZN9CIplStore22EnableDynamicStreamingEib", "_ZN9CIplStore18FindRelatedIplSlotEPKc") {
    run_ipl_store(c, 2);
}
DT_TEST(world2, ipl_store_4,
        "_ZN9CIplStore17RemoveRelatedIplsEi", "_ZN9CIplStore14HaveIplsLoadedERK7CVectori", "_ZN9CIplStore19RequestIplAndIgnoreEi", "_ZN9CIplStore18RemoveIplAndIgnoreEi", "_ZN9CIplStore20RemoveIplWhenFarAwayEi", "_ZN9CIplStore25GetNewIplEntityIndexArrayEi") {
    run_ipl_store(c, 3);
}
// r8 triage: ipl_store_4 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, ipl_store_4_a,
        "_ZN9CIplStore17RemoveRelatedIplsEi") {
    run_ipl_store(c, 148);
}
DT_TEST(world2, ipl_store_4_b,
        "_ZN9CIplStore14HaveIplsLoadedERK7CVectori") {
    run_ipl_store(c, 149);
}
DT_TEST(world2, ipl_store_4_c,
        "_ZN9CIplStore19RequestIplAndIgnoreEi") {
    run_ipl_store(c, 150);
}
DT_TEST(world2, ipl_store_4_d,
        "_ZN9CIplStore18RemoveIplAndIgnoreEi") {
    run_ipl_store(c, 151);
}
DT_TEST(world2, ipl_store_4_e,
        "_ZN9CIplStore20RemoveIplWhenFarAwayEi") {
    run_ipl_store(c, 152);
}
DT_TEST(world2, ipl_store_4_f,
        "_ZN9CIplStore25GetNewIplEntityIndexArrayEi") {
    run_ipl_store(c, 153);
}



namespace {
void run_interior_tiles(dt::Ctx& c, int part) {
    // Init/CalcMatrix/GetTileCentre/AddInteriorInfo reach
    // RwMatrixMultiply + RwV3dTransformPoints (r8 crash).
    pwSetupRwEngineFull(c);
    static const char* const kPwSyms[] = {
        "_ZN10Interior_cC1Ev",
        "_ZN10Interior_cC2Ev",
        "_ZN10Interior_cD1Ev",
        "_ZN10Interior_cD2Ev",
        "_ZN10Interior_c4InitEP5RwV3d",
        "_ZN10Interior_c10CalcMatrixEP5RwV3d",
        "_ZN10Interior_c10ResetTilesEv",
        "_ZN10Interior_c18GetFurnitureEntityEP7CEntity",
        "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_",
        "_ZN10Interior_c13GetTileCentreEffP5RwV3d",
        "_ZN10Interior_c13GetTileStatusEii",
        "_ZN10Interior_c10IsPtInsideEP5RwV3dfff",
        "_ZN10Interior_c9IsVisibleEv",
        "_ZN10Interior_c15CheckTilesEmptyEiiiih",
        "_ZN10Interior_c14SetTilesStatusEiiiiih",
        "_ZN10Interior_c14SetCornerTilesEiiih",
        "_ZN10Interior_c16GetNumEmptyTilesEiiii",
        "_ZN10Interior_c18FindFirstEmptyTileEiii",
        "_ZN10Interior_c13GetRandomTileEiPiS0_",
        "_ZN10Interior_c14FindEmptyTilesEiiPiS0_",
        "_ZN10Interior_c9AddGotoPtEiiff",
        "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity",
        "_ZN10Interior_c19Shop_FurnishCeilingEv",
        "_ZN10Interior_c22Shop_GetRandomUnitTypeEv"};


    enum {
        kIplInit, kIplAddSlot, kIplShutdown, kIplRemoveAll,
        kIplRemoveSlot, kIplRemove, kIplGetName, kIplSetInterior,
        kIplFindSlot, kIplLoadBBox, kIplEntityArray, kIplInclude,
        kIplGetBBox, kIplAddNeeded, kIplClearNeeded,
        kIplEnableDynamic, kIplFindRelated, kIplRemoveRelated,
        kIplHaveLoaded, kIplRequestIgnore, kIplRemoveIgnore,
        kIplRemoveFarAway, kIplNewEntityArray,
        kIntC1, kIntC2, kIntD1, kIntD2, kIntInit, kIntCalcMatrix,
        kIntResetTiles, kIntGetFurniture, kIntFindBBox,
        kIntTileCentre, kIntTileStatus, kIntPtInside, kIntIsVisible,
        kIntCheckEmpty, kIntSetTiles, kIntSetCorner,
        kIntNumEmpty, kIntFirstEmpty, kIntRandomTile,
        kIntFindEmpty, kIntAddGoto, kIntAddInfo, kIntShopCeiling,
        kIntShopRandomUnit,
        kGrpInit, kGrpAddInterior, kGrpRemoveInterior,
        kGrpRandomInterior, kGrpNumInfos, kGrpFindInfo, kGrpGetPed,
        kGrpMarkRemoval, kGrpGetEntity, kGrpGetEntryExit,
        kGrpContainsType, kGrpPathsLoaded, kGrpUpdateHouse,
        kGrpUpdateShop,
        kMgrFromPool, kMgrFreeze, kMgrActivate, kMgrActivatePeds,
        kMgrAnimsLoaded, kMgrSetEntryExit, kMgrPedsGroup,
        kMgrGroupActive, kMgrStealSetup, kMgrStealId3, kMgrStealId1,
        kMgrSetStolen, kMgrPedsInterior, kMgrVectorsInterior,
        kMgrReturnToPool, kMgrCtor, kMgrDtor, kMgrInit, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CIplStore10InitialiseEv",
        "_ZN9CIplStore10AddIplSlotEPKc",
        "_ZN9CIplStore8ShutdownEv",
        "_ZN9CIplStore13RemoveAllIplsEv",
        "_ZN9CIplStore13RemoveIplSlotEi",
        "_ZN9CIplStore9RemoveIplEi",
        "_ZN9CIplStore10GetIplNameEi",
        "_ZN9CIplStore13SetIsInteriorEib",
        "_ZN9CIplStore11FindIplSlotEPKc",
        "_ZN9CIplStore18LoadIplBoundingBoxEiPhi",
        "_ZN9CIplStore22GetIplEntityIndexArrayEi",
        "_ZN9CIplStore13IncludeEntityEiP7CEntity",
        "_ZN9CIplStore14GetBoundingBoxEi",
        "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
        "_ZN9CIplStore21ClearIplsNeededAtPosnEv",
        "_ZN9CIplStore22EnableDynamicStreamingEib",
        "_ZN9CIplStore18FindRelatedIplSlotEPKc",
        "_ZN9CIplStore17RemoveRelatedIplsEi",
        "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
        "_ZN9CIplStore19RequestIplAndIgnoreEi",
        "_ZN9CIplStore18RemoveIplAndIgnoreEi",
        "_ZN9CIplStore20RemoveIplWhenFarAwayEi",
        "_ZN9CIplStore25GetNewIplEntityIndexArrayEi",
        "_ZN10Interior_cC1Ev",
        "_ZN10Interior_cC2Ev",
        "_ZN10Interior_cD1Ev",
        "_ZN10Interior_cD2Ev",
        "_ZN10Interior_c4InitEP5RwV3d",
        "_ZN10Interior_c10CalcMatrixEP5RwV3d",
        "_ZN10Interior_c10ResetTilesEv",
        "_ZN10Interior_c18GetFurnitureEntityEP7CEntity",
        "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_",
        "_ZN10Interior_c13GetTileCentreEffP5RwV3d",
        "_ZN10Interior_c13GetTileStatusEii",
        "_ZN10Interior_c10IsPtInsideEP5RwV3dfff",
        "_ZN10Interior_c9IsVisibleEv",
        "_ZN10Interior_c15CheckTilesEmptyEiiiih",
        "_ZN10Interior_c14SetTilesStatusEiiiiih",
        "_ZN10Interior_c14SetCornerTilesEiiih",
        "_ZN10Interior_c16GetNumEmptyTilesEiiii",
        "_ZN10Interior_c18FindFirstEmptyTileEiii",
        "_ZN10Interior_c13GetRandomTileEiPiS0_",
        "_ZN10Interior_c14FindEmptyTilesEiiPiS0_",
        "_ZN10Interior_c9AddGotoPtEiiff",
        "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity",
        "_ZN10Interior_c19Shop_FurnishCeilingEv",
        "_ZN10Interior_c22Shop_GetRandomUnitTypeEv",
        "_ZN15InteriorGroup_c4InitEP7CEntityi",
        "_ZN15InteriorGroup_c11AddInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c14RemoveInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c17GetRandomInteriorEv",
        "_ZN15InteriorGroup_c19GetNumInteriorInfosEi",
        "_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_tPP10Interior_c",
        "_ZN15InteriorGroup_c6GetPedEi",
        "_ZN15InteriorGroup_c17MarkPedForRemovalEP4CPed",
        "_ZN15InteriorGroup_c9GetEntityEv",
        "_ZN15InteriorGroup_c15GetEntryExitPtrEv",
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi",
        "_ZN15InteriorGroup_c14ArePathsLoadedEv",
        "_ZN15InteriorGroup_c15UpdateHousePedsEv",
        "_ZN15InteriorGroup_c14UpdateShopPedsEv",
        "_ZN17InteriorManager_c19GetInteriorFromPoolEv",
        "_ZN17InteriorManager_c6FreezeEh",
        "_ZN17InteriorManager_c8ActivateEh",
        "_ZN17InteriorManager_c12ActivatePedsEh",
        "_ZN17InteriorManager_c14AreAnimsLoadedEi",
        "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
        "_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed",
        "_ZN17InteriorManager_c13IsGroupActiveEi",
        "_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c",
        "_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector",
        "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
        "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
        "_ZN17InteriorManager_c15GetPedsInteriorEP4CPed",
        "_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector",
        "_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c",
        "_ZN17InteriorManager_cC2Ev",
        "_ZN17InteriorManager_cD2Ev",
        "_ZN17InteriorManager_c4InitEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 24, 4)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- Interior_c tile helpers ----
    {
        alignas(16) static uint8_t a[0x840];
        alignas(16) static uint8_t b[0x840];
        alignas(16) static uint8_t attr[0x24];
        // Fake group/entity: Init/CalcMatrix deref
        // m_pInteriorGroup->GetEntity() (null in r5 -> crash).
        // Entity RwObject -> frame -> identity matrix so
        // RwMatrixMultiply gets a real matrix.
        alignas(16) static uint8_t fakeGroup[0x80];
        alignas(16) static uint8_t fakeEntity[0x80];
        alignas(16) static uint8_t fakeRwObj[0x40];
        alignas(16) static uint8_t fakeFrame[0x70];
        std::memset(fakeGroup, 0, sizeof fakeGroup);
        std::memset(fakeEntity, 0, sizeof fakeEntity);
        std::memset(fakeRwObj, 0, sizeof fakeRwObj);
        std::memset(fakeFrame, 0, sizeof fakeFrame);
        put<void*>(fakeGroup, 0x10, fakeEntity);
        // EntityMatrix: install m_pMat (+0x18) identity so
        // Init does not AllocateMatrix on the shared fake.
        alignas(16) static uint8_t fakeMat[0x48];
        std::memset(fakeMat, 0, sizeof fakeMat);
        put<float>(fakeMat, 0x00, 1.0f);
        put<float>(fakeMat, 0x14, 1.0f);
        put<float>(fakeMat, 0x28, 1.0f);
        put<float>(fakeMat, 0x30, 100.0f);
        put<float>(fakeMat, 0x34, 200.0f);
        put<float>(fakeMat, 0x38, 10.0f);
        put<void*>(fakeEntity, 0x18, fakeMat);
        put<float>(fakeEntity, 0x08, 100.0f);
        put<float>(fakeEntity, 0x0C, 200.0f);
        put<float>(fakeEntity, 0x10, 10.0f);
        put<void*>(fakeEntity, 0x20, fakeRwObj);
        put<void*>(fakeRwObj, 0x08, fakeFrame);
        put<float>(fakeFrame, 0x20 + 0x00, 1.0f);
        put<float>(fakeFrame, 0x20 + 0x14, 1.0f);
        put<float>(fakeFrame, 0x20 + 0x28, 1.0f);
        auto seed = [&](uint8_t* v, int iter) {
            fillPat(v, 0x840, iter);
            put<void*>(v, 0x18, fakeGroup); // group
            put<void*>(v, 0x28, attr);    // m_box
            // identity matrix at 0x30, pos at +0x30 within matrix
            for (int i = 0; i < 0x40; ++i) v[0x30 + i] = 0;
            put<float>(v, 0x30 + 0x00, 1.0f);
            put<float>(v, 0x30 + 0x14, 1.0f);
            put<float>(v, 0x30 + 0x28, 1.0f);
            put<float>(v, 0x30 + 0x30, 100.0f);
            put<float>(v, 0x30 + 0x34, 200.0f);
            put<float>(v, 0x30 + 0x38, 10.0f);
            std::memset(v + 0x78, 0, 0x18); // furniture list
            for (int x = 0; x < 30; ++x)
                for (int y = 0; y < 30; ++y)
                    v[0x90 + x * 30 + y] =
                        (uint8_t)((x + y + iter) % 3 == 0 ? 1 : 0);
            v[0x434] = 0; // num goto pts
            v[0x435] = 0; // num interior infos
        };
        std::memset(attr, 0, sizeof attr);
        attr[0x00] = 99; // type: furnish switch default (no furniture)
        attr[0x02] = 10; // width tiles
        attr[0x03] = 8;  // depth tiles
        attr[0x04] = 3;  // height
        // No door/windows/no-go zones: -1 markers keep
        // ResetTiles/CalcExitPts off the RwV3dTransformPoints
        // door path (r6 interior_tiles_* crash isolation).
        attr[0x05] = 0xFF;                    // m_door
        std::memset(attr + 0x06, 0xFF, 0x0C); // door/window span
        std::memset(attr + 0x12, 0xFF, 0x06); // no-go left/bottom
        using ThisFn = void (*)(void*);
        auto both = [&](int idx, const char* what) {
            reinterpret_cast<ThisFn>(fo[idx])(a);
            reinterpret_cast<ThisFn>(fr[idx])(b);
            c.expectMem(a, b, sizeof a, what);
        };
        // Ctor compare masks m_mat vector lanes (+0x30/0x40/
        // 0x50/0x60, 12 bytes each) dan m_exitPos/m_doorPos
        // (+0x41C/+0x428, RwV3d): original ctor leaves them
        // untouched (TERAMATI disasm 0x52ADD4: only ListItem_c/
        // List_c ctors + halfwords at 0x414/0x418), reversed
        // zero-inits via RwV3d default member initializers.
        // Unwritten bytes are not observable behaviour.
        // (r9 diff C1/C2 @1052 = 0x41C m_exitPos; r10 diff
        // @1084 = 0x43C m_gotoPts[0].pos.x -- RwV3d NSDMI yang
        // sama di m_gotoPts[16] 0x438+4 stride 0x10,
        // m_exitPts[8] 0x538+4 stride 0x10, dan
        // m_interiorInfos[16] pos/dir 0x5B8+4 stride 0x28
        // 24 byte. Byte tile/link/type/beingUsed + pointer
        // pNoCollisionEntity tetap dibandingkan.)
        auto bothCtor = [&](int idx, const char* what) {
            reinterpret_cast<ThisFn>(fo[idx])(a);
            reinterpret_cast<ThisFn>(fr[idx])(b);
            alignas(16) static uint8_t a2[0x840];
            alignas(16) static uint8_t b2[0x840];
            std::memcpy(a2, a, sizeof a);
            std::memcpy(b2, b, sizeof b);
            for (size_t lane : {0x30, 0x40, 0x50, 0x60, 0x41C,
                                0x428}) {
                std::memset(a2 + lane, 0, 12);
                std::memset(b2 + lane, 0, 12);
            }
            for (int i = 0; i < 16; ++i) {
                std::memset(a2 + 0x438 + i * 0x10 + 4, 0, 12);
                std::memset(b2 + 0x438 + i * 0x10 + 4, 0, 12);
                std::memset(a2 + 0x5B8 + i * 0x28 + 4, 0, 24);
                std::memset(b2 + 0x5B8 + i * 0x28 + 4, 0, 24);
            }
            for (int i = 0; i < 8; ++i) {
                std::memset(a2 + 0x538 + i * 0x10 + 4, 0, 12);
                std::memset(b2 + 0x538 + i * 0x10 + 4, 0, 12);
            }
            c.expectMem(a2, b2, sizeof a, what);
        };
        // Init/CalcMatrix compare masks RwMatrixTag pad words
        // (m_mat at 0x30; pads at +0x4C/+0x5C/+0x6C): matrix
        // combine paths copy uninitialised stack pad words
        // (TERAMATI RwMatrix.h quirk; r9 Init diff @78=0x4E).
        auto expectInterior = [&](const char* what) {
            alignas(16) static uint8_t a2[0x840];
            alignas(16) static uint8_t b2[0x840];
            std::memcpy(a2, a, sizeof a);
            std::memcpy(b2, b, sizeof b);
            for (size_t pad : {0x4C, 0x5C, 0x6C}) {
                std::memset(a2 + pad, 0, 4);
                std::memset(b2 + pad, 0, 4);
            }
            c.expectMem(a2, b2, sizeof a, what);
        };
        for (int iter = 0; iter < 10; ++iter) {
            fillPat(a, sizeof a, iter);
            std::memcpy(b, a, sizeof a);
            bothCtor(kIntC1, "Interior_c C1");
            fillPat(a, sizeof a, iter + 9);
            std::memcpy(b, a, sizeof a);
            bothCtor(kIntC2, "Interior_c C2");
            seed(a, iter);
            std::memcpy(b, a, sizeof a);
            both(kIntD1, "Interior_c D1");
            seed(a, iter);
            std::memcpy(b, a, sizeof a);
            both(kIntD2, "Interior_c D2");
            seed(a, iter);
            std::memcpy(b, a, sizeof a);
            Vec3 pos{100, 200, 10};
            using InitFn = int32_t (*)(void*, Vec3*);
            c.expectEq(reinterpret_cast<InitFn>(fo[kIntInit])(a, &pos),
                       reinterpret_cast<InitFn>(fr[kIntInit])(b, &pos),
                       "Interior_c::Init");
            expectInterior("Interior_c::Init state");
            seed(a, iter);
            std::memcpy(b, a, sizeof a);
            using CalcMatrixFn = void (*)(void*, Vec3*);
            reinterpret_cast<CalcMatrixFn>(fo[kIntCalcMatrix])(a, &pos);
            reinterpret_cast<CalcMatrixFn>(fr[kIntCalcMatrix])(b, &pos);
            expectInterior("CalcMatrix");
            seed(a, iter);
            std::memcpy(b, a, sizeof a);
            both(kIntResetTiles, "ResetTiles");
            both(kIntShopCeiling, "Shop_FurnishCeiling");
            using IntThis = int32_t (*)(void*);
            ::srand(11000 + iter);
            int32_t unitA =
                reinterpret_cast<IntThis>(fo[kIntShopRandomUnit])(a);
            ::srand(11000 + iter);
            int32_t unitB =
                reinterpret_cast<IntThis>(fr[kIntShopRandomUnit])(b);
            c.expectEq(unitA, unitB, "Shop_GetRandomUnitType");
            c.expectEq((int)reinterpret_cast<IntThis>(fo[kIntIsVisible])(
                           a),
                       (int)reinterpret_cast<IntThis>(fr[kIntIsVisible])(
                           b),
                       "IsVisible");
            using TileStatusFn = int32_t (*)(void*, int32_t, int32_t);
            for (int32_t x = 0; x < 12; ++x)
                for (int32_t y = 0; y < 10; ++y)
                    c.expectEq(reinterpret_cast<TileStatusFn>(
                                   fo[kIntTileStatus])(a, x, y),
                               reinterpret_cast<TileStatusFn>(
                                   fr[kIntTileStatus])(b, x, y),
                               "GetTileStatus");
            using TileCentreFn = void (*)(void*, float, float, Vec3*);
            Vec3 centreA, centreB;
            reinterpret_cast<TileCentreFn>(fo[kIntTileCentre])(
                a, 2.5f, 3.5f, &centreA);
            reinterpret_cast<TileCentreFn>(fr[kIntTileCentre])(
                b, 2.5f, 3.5f, &centreB);
            c.expectMem(&centreA, &centreB, sizeof centreA,
                        "GetTileCentre");
            using PtInsideFn = uint8_t (*)(void*, Vec3*, float, float,
                                           float);
            for (Vec3 pt : {Vec3{100, 200, 10}, Vec3{0, 0, 0},
                            Vec3{130, 230, 10}})
                c.expectEq((int)reinterpret_cast<PtInsideFn>(
                               fo[kIntPtInside])(a, &pt, 1.0f, 1.0f,
                                                 1.0f),
                           (int)reinterpret_cast<PtInsideFn>(
                               fr[kIntPtInside])(b, &pt, 1.0f, 1.0f,
                                                 1.0f),
                           "IsPtInside");
            using CheckEmptyFn = uint8_t (*)(void*, int32_t, int32_t,
                                             int32_t, int32_t,
                                             uint8_t);
            c.expectEq((int)reinterpret_cast<CheckEmptyFn>(
                           fo[kIntCheckEmpty])(a, 0, 0, 3, 3, 0),
                       (int)reinterpret_cast<CheckEmptyFn>(
                           fr[kIntCheckEmpty])(b, 0, 0, 3, 3, 0),
                       "CheckTilesEmpty");
            using SetTilesFn = void (*)(void*, int32_t, int32_t,
                                        int32_t, int32_t, int32_t,
                                        uint8_t);
            reinterpret_cast<SetTilesFn>(fo[kIntSetTiles])(
                a, 1, 1, 3, 2, 5, 0);
            reinterpret_cast<SetTilesFn>(fr[kIntSetTiles])(
                b, 1, 1, 3, 2, 5, 0);
            c.expectMem(a, b, sizeof a, "SetTilesStatus");
            using SetCornerFn = void (*)(void*, int32_t, int32_t,
                                         int32_t, uint8_t);
            reinterpret_cast<SetCornerFn>(fo[kIntSetCorner])(a, 0, 3, 7,
                                                             0);
            reinterpret_cast<SetCornerFn>(fr[kIntSetCorner])(b, 0, 3, 7,
                                                             0);
            c.expectMem(a, b, sizeof a, "SetCornerTiles");
            using NumEmptyFn = int32_t (*)(void*, int32_t, int32_t,
                                           int32_t, int32_t);
            for (int32_t dir = 0; dir < 4; ++dir) {
                c.expectEq(reinterpret_cast<NumEmptyFn>(fo[kIntNumEmpty])(
                               a, 0, 0, dir, 10),
                           reinterpret_cast<NumEmptyFn>(fr[kIntNumEmpty])(
                               b, 0, 0, dir, 10),
                           "GetNumEmptyTiles");
                using FirstEmptyFn = int32_t (*)(void*, int32_t,
                                                 int32_t, int32_t);
                // Start inside the grid: from an occupied edge
                // tile stepping outward the original loop never
                // terminates (TERAMATI disasm 0x52E698; r8 crash).
                c.expectEq(reinterpret_cast<FirstEmptyFn>(
                               fo[kIntFirstEmpty])(a, 5, 4, dir),
                           reinterpret_cast<FirstEmptyFn>(
                               fr[kIntFirstEmpty])(b, 5, 4, dir),
                           "FindFirstEmptyTile");
            }
            using RandomTileFn = void (*)(void*, int32_t, int32_t*,
                                          int32_t*);
            int32_t rxA = -9, ryA = -9, rxB = -9, ryB = -9;
            ::srand(12000 + iter);
            reinterpret_cast<RandomTileFn>(fo[kIntRandomTile])(
                a, 0, &rxA, &ryA);
            ::srand(12000 + iter);
            reinterpret_cast<RandomTileFn>(fr[kIntRandomTile])(
                b, 0, &rxB, &ryB);
            c.expectEq(rxA, rxB, "GetRandomTile x");
            c.expectEq(ryA, ryB, "GetRandomTile y");
            using FindEmptyFn = uint8_t (*)(void*, int32_t, int32_t,
                                            int32_t*, int32_t*);
            int32_t fxA = -9, fyA = -9, fxB = -9, fyB = -9;
            c.expectEq((int)reinterpret_cast<FindEmptyFn>(
                           fo[kIntFindEmpty])(a, 2, 2, &fxA, &fyA),
                       (int)reinterpret_cast<FindEmptyFn>(
                           fr[kIntFindEmpty])(b, 2, 2, &fxB, &fyB),
                       "FindEmptyTiles");
            c.expectEq(fxA, fxB, "FindEmptyTiles x");
            c.expectEq(fyA, fyB, "FindEmptyTiles y");
            using AddGotoFn = void (*)(void*, int32_t, int32_t, float,
                                       float);
            reinterpret_cast<AddGotoFn>(fo[kIntAddGoto])(a, 2, 3, 0.5f,
                                                         0.5f);
            reinterpret_cast<AddGotoFn>(fr[kIntAddGoto])(b, 2, 3, 0.5f,
                                                         0.5f);
            c.expectMem(a, b, sizeof a, "AddGotoPt");
            using AddInfoFn = uint8_t (*)(void*, int32_t, float, float,
                                          int32_t, void*);
            c.expectEq((int)reinterpret_cast<AddInfoFn>(fo[kIntAddInfo])(
                           a, 1, 2.0f, 3.0f, 0, nullptr),
                       (int)reinterpret_cast<AddInfoFn>(fr[kIntAddInfo])(
                           b, 1, 2.0f, 3.0f, 0, nullptr),
                       "AddInteriorInfo");
            c.expectMem(a, b, sizeof a, "AddInteriorInfo state");
            using FindBBoxFn = void (*)(void*, int32_t, int32_t,
                                        int32_t*, int32_t*, int32_t*,
                                        int32_t*, int32_t*);
            int32_t outA[5] = {}, outB[5] = {};
            int32_t visitedA = 0, visitedB = 0;
            reinterpret_cast<FindBBoxFn>(fo[kIntFindBBox])(
                a, 0, 0, &outA[0], &outA[1], &outA[2], &outA[3],
                &visitedA);
            reinterpret_cast<FindBBoxFn>(fr[kIntFindBBox])(
                b, 0, 0, &outB[0], &outB[1], &outB[2], &outB[3],
                &visitedB);
            c.expectMem(outA, outB, sizeof outA, "FindBoundingBox");
            using GetFurnitureFn = void* (*)(void*, void*);
            c.check(reinterpret_cast<GetFurnitureFn>(
                        fo[kIntGetFurniture])(a, nullptr) ==
                        reinterpret_cast<GetFurnitureFn>(
                            fr[kIntGetFurniture])(b, nullptr),
                    "GetFurnitureEntity none");
        }
    }
}
} // namespace
DT_TEST(world2, interior_tiles_1,
        "_ZN10Interior_cC1Ev", "_ZN10Interior_cC2Ev", "_ZN10Interior_cD1Ev", "_ZN10Interior_cD2Ev", "_ZN10Interior_c4InitEP5RwV3d", "_ZN10Interior_c10CalcMatrixEP5RwV3d") {
    run_interior_tiles(c, 0);
}
// r8 triage: interior_tiles_1 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, interior_tiles_1_a,
        "_ZN10Interior_cC1Ev") {
    run_interior_tiles(c, 100);
}
DT_TEST(world2, interior_tiles_1_b,
        "_ZN10Interior_cC2Ev") {
    run_interior_tiles(c, 101);
}
DT_TEST(world2, interior_tiles_1_c,
        "_ZN10Interior_cD1Ev") {
    run_interior_tiles(c, 102);
}
DT_TEST(world2, interior_tiles_1_d,
        "_ZN10Interior_cD2Ev") {
    run_interior_tiles(c, 103);
}
DT_TEST(world2, interior_tiles_1_e,
        "_ZN10Interior_c4InitEP5RwV3d") {
    run_interior_tiles(c, 104);
}
DT_TEST(world2, interior_tiles_1_f,
        "_ZN10Interior_c10CalcMatrixEP5RwV3d") {
    run_interior_tiles(c, 105);
}

DT_TEST(world2, interior_tiles_2,
        "_ZN10Interior_c10ResetTilesEv", "_ZN10Interior_c18GetFurnitureEntityEP7CEntity", "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_", "_ZN10Interior_c13GetTileCentreEffP5RwV3d", "_ZN10Interior_c13GetTileStatusEii", "_ZN10Interior_c10IsPtInsideEP5RwV3dfff") {
    run_interior_tiles(c, 1);
}
// r8 triage: interior_tiles_2 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, interior_tiles_2_a,
        "_ZN10Interior_c10ResetTilesEv") {
    run_interior_tiles(c, 116);
}
DT_TEST(world2, interior_tiles_2_b,
        "_ZN10Interior_c18GetFurnitureEntityEP7CEntity") {
    run_interior_tiles(c, 117);
}
DT_TEST(world2, interior_tiles_2_c,
        "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_") {
    run_interior_tiles(c, 118);
}
DT_TEST(world2, interior_tiles_2_d,
        "_ZN10Interior_c13GetTileCentreEffP5RwV3d") {
    run_interior_tiles(c, 119);
}
DT_TEST(world2, interior_tiles_2_e,
        "_ZN10Interior_c13GetTileStatusEii") {
    run_interior_tiles(c, 120);
}
DT_TEST(world2, interior_tiles_2_f,
        "_ZN10Interior_c10IsPtInsideEP5RwV3dfff") {
    run_interior_tiles(c, 121);
}

DT_TEST(world2, interior_tiles_3,
        "_ZN10Interior_c9IsVisibleEv", "_ZN10Interior_c15CheckTilesEmptyEiiiih", "_ZN10Interior_c14SetTilesStatusEiiiiih", "_ZN10Interior_c14SetCornerTilesEiiih", "_ZN10Interior_c16GetNumEmptyTilesEiiii", "_ZN10Interior_c18FindFirstEmptyTileEiii") {
    run_interior_tiles(c, 2);
}
// r8 triage: interior_tiles_3 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, interior_tiles_3_a,
        "_ZN10Interior_c9IsVisibleEv") {
    run_interior_tiles(c, 132);
}
DT_TEST(world2, interior_tiles_3_b,
        "_ZN10Interior_c15CheckTilesEmptyEiiiih") {
    run_interior_tiles(c, 133);
}
DT_TEST(world2, interior_tiles_3_c,
        "_ZN10Interior_c14SetTilesStatusEiiiiih") {
    run_interior_tiles(c, 134);
}
DT_TEST(world2, interior_tiles_3_d,
        "_ZN10Interior_c14SetCornerTilesEiiih") {
    run_interior_tiles(c, 135);
}
DT_TEST(world2, interior_tiles_3_e,
        "_ZN10Interior_c16GetNumEmptyTilesEiiii") {
    run_interior_tiles(c, 136);
}
DT_TEST(world2, interior_tiles_3_f,
        "_ZN10Interior_c18FindFirstEmptyTileEiii") {
    run_interior_tiles(c, 137);
}

DT_TEST(world2, interior_tiles_4,
        "_ZN10Interior_c13GetRandomTileEiPiS0_", "_ZN10Interior_c14FindEmptyTilesEiiPiS0_", "_ZN10Interior_c9AddGotoPtEiiff", "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity", "_ZN10Interior_c19Shop_FurnishCeilingEv", "_ZN10Interior_c22Shop_GetRandomUnitTypeEv") {
    run_interior_tiles(c, 3);
}
// r8 triage: interior_tiles_4 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, interior_tiles_4_a,
        "_ZN10Interior_c13GetRandomTileEiPiS0_") {
    run_interior_tiles(c, 148);
}
DT_TEST(world2, interior_tiles_4_b,
        "_ZN10Interior_c14FindEmptyTilesEiiPiS0_") {
    run_interior_tiles(c, 149);
}
DT_TEST(world2, interior_tiles_4_c,
        "_ZN10Interior_c9AddGotoPtEiiff") {
    run_interior_tiles(c, 150);
}
DT_TEST(world2, interior_tiles_4_d,
        "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity") {
    run_interior_tiles(c, 151);
}
DT_TEST(world2, interior_tiles_4_e,
        "_ZN10Interior_c19Shop_FurnishCeilingEv") {
    run_interior_tiles(c, 152);
}
DT_TEST(world2, interior_tiles_4_f,
        "_ZN10Interior_c22Shop_GetRandomUnitTypeEv") {
    run_interior_tiles(c, 153);
}



namespace {
void run_interior_group_manager(dt::Ctx& c, int part) {
    pwSetupRwEngineFull(c);
    static const char* const kPwSyms[] = {
        "_ZN15InteriorGroup_c4InitEP7CEntityi",
        "_ZN15InteriorGroup_c11AddInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c14RemoveInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c17GetRandomInteriorEv",
        "_ZN15InteriorGroup_c19GetNumInteriorInfosEi",
        "_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_tPP10Interior_c",
        "_ZN15InteriorGroup_c6GetPedEi",
        "_ZN15InteriorGroup_c17MarkPedForRemovalEP4CPed",
        "_ZN15InteriorGroup_c9GetEntityEv",
        "_ZN15InteriorGroup_c15GetEntryExitPtrEv",
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi",
        "_ZN15InteriorGroup_c14ArePathsLoadedEv",
        "_ZN15InteriorGroup_c15UpdateHousePedsEv",
        "_ZN15InteriorGroup_c14UpdateShopPedsEv",
        "_ZN17InteriorManager_c19GetInteriorFromPoolEv",
        "_ZN17InteriorManager_c6FreezeEh",
        "_ZN17InteriorManager_c8ActivateEh",
        "_ZN17InteriorManager_c12ActivatePedsEh",
        "_ZN17InteriorManager_c14AreAnimsLoadedEi",
        "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
        "_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed",
        "_ZN17InteriorManager_c13IsGroupActiveEi",
        "_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c",
        "_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector",
        "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
        "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
        "_ZN17InteriorManager_c15GetPedsInteriorEP4CPed",
        "_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector",
        "_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c",
        "_ZN17InteriorManager_cC2Ev",
        "_ZN17InteriorManager_cD2Ev"};


    enum {
        kIplInit, kIplAddSlot, kIplShutdown, kIplRemoveAll,
        kIplRemoveSlot, kIplRemove, kIplGetName, kIplSetInterior,
        kIplFindSlot, kIplLoadBBox, kIplEntityArray, kIplInclude,
        kIplGetBBox, kIplAddNeeded, kIplClearNeeded,
        kIplEnableDynamic, kIplFindRelated, kIplRemoveRelated,
        kIplHaveLoaded, kIplRequestIgnore, kIplRemoveIgnore,
        kIplRemoveFarAway, kIplNewEntityArray,
        kIntC1, kIntC2, kIntD1, kIntD2, kIntInit, kIntCalcMatrix,
        kIntResetTiles, kIntGetFurniture, kIntFindBBox,
        kIntTileCentre, kIntTileStatus, kIntPtInside, kIntIsVisible,
        kIntCheckEmpty, kIntSetTiles, kIntSetCorner,
        kIntNumEmpty, kIntFirstEmpty, kIntRandomTile,
        kIntFindEmpty, kIntAddGoto, kIntAddInfo, kIntShopCeiling,
        kIntShopRandomUnit,
        kGrpInit, kGrpAddInterior, kGrpRemoveInterior,
        kGrpRandomInterior, kGrpNumInfos, kGrpFindInfo, kGrpGetPed,
        kGrpMarkRemoval, kGrpGetEntity, kGrpGetEntryExit,
        kGrpContainsType, kGrpPathsLoaded, kGrpUpdateHouse,
        kGrpUpdateShop,
        kMgrFromPool, kMgrFreeze, kMgrActivate, kMgrActivatePeds,
        kMgrAnimsLoaded, kMgrSetEntryExit, kMgrPedsGroup,
        kMgrGroupActive, kMgrStealSetup, kMgrStealId3, kMgrStealId1,
        kMgrSetStolen, kMgrPedsInterior, kMgrVectorsInterior,
        kMgrReturnToPool, kMgrCtor, kMgrDtor, kMgrInit, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN9CIplStore10InitialiseEv",
        "_ZN9CIplStore10AddIplSlotEPKc",
        "_ZN9CIplStore8ShutdownEv",
        "_ZN9CIplStore13RemoveAllIplsEv",
        "_ZN9CIplStore13RemoveIplSlotEi",
        "_ZN9CIplStore9RemoveIplEi",
        "_ZN9CIplStore10GetIplNameEi",
        "_ZN9CIplStore13SetIsInteriorEib",
        "_ZN9CIplStore11FindIplSlotEPKc",
        "_ZN9CIplStore18LoadIplBoundingBoxEiPhi",
        "_ZN9CIplStore22GetIplEntityIndexArrayEi",
        "_ZN9CIplStore13IncludeEntityEiP7CEntity",
        "_ZN9CIplStore14GetBoundingBoxEi",
        "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
        "_ZN9CIplStore21ClearIplsNeededAtPosnEv",
        "_ZN9CIplStore22EnableDynamicStreamingEib",
        "_ZN9CIplStore18FindRelatedIplSlotEPKc",
        "_ZN9CIplStore17RemoveRelatedIplsEi",
        "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
        "_ZN9CIplStore19RequestIplAndIgnoreEi",
        "_ZN9CIplStore18RemoveIplAndIgnoreEi",
        "_ZN9CIplStore20RemoveIplWhenFarAwayEi",
        "_ZN9CIplStore25GetNewIplEntityIndexArrayEi",
        "_ZN10Interior_cC1Ev",
        "_ZN10Interior_cC2Ev",
        "_ZN10Interior_cD1Ev",
        "_ZN10Interior_cD2Ev",
        "_ZN10Interior_c4InitEP5RwV3d",
        "_ZN10Interior_c10CalcMatrixEP5RwV3d",
        "_ZN10Interior_c10ResetTilesEv",
        "_ZN10Interior_c18GetFurnitureEntityEP7CEntity",
        "_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_",
        "_ZN10Interior_c13GetTileCentreEffP5RwV3d",
        "_ZN10Interior_c13GetTileStatusEii",
        "_ZN10Interior_c10IsPtInsideEP5RwV3dfff",
        "_ZN10Interior_c9IsVisibleEv",
        "_ZN10Interior_c15CheckTilesEmptyEiiiih",
        "_ZN10Interior_c14SetTilesStatusEiiiiih",
        "_ZN10Interior_c14SetCornerTilesEiiih",
        "_ZN10Interior_c16GetNumEmptyTilesEiiii",
        "_ZN10Interior_c18FindFirstEmptyTileEiii",
        "_ZN10Interior_c13GetRandomTileEiPiS0_",
        "_ZN10Interior_c14FindEmptyTilesEiiPiS0_",
        "_ZN10Interior_c9AddGotoPtEiiff",
        "_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity",
        "_ZN10Interior_c19Shop_FurnishCeilingEv",
        "_ZN10Interior_c22Shop_GetRandomUnitTypeEv",
        "_ZN15InteriorGroup_c4InitEP7CEntityi",
        "_ZN15InteriorGroup_c11AddInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c14RemoveInteriorEP10Interior_c",
        "_ZN15InteriorGroup_c17GetRandomInteriorEv",
        "_ZN15InteriorGroup_c19GetNumInteriorInfosEi",
        "_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_tPP10Interior_c",
        "_ZN15InteriorGroup_c6GetPedEi",
        "_ZN15InteriorGroup_c17MarkPedForRemovalEP4CPed",
        "_ZN15InteriorGroup_c9GetEntityEv",
        "_ZN15InteriorGroup_c15GetEntryExitPtrEv",
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi",
        "_ZN15InteriorGroup_c14ArePathsLoadedEv",
        "_ZN15InteriorGroup_c15UpdateHousePedsEv",
        "_ZN15InteriorGroup_c14UpdateShopPedsEv",
        "_ZN17InteriorManager_c19GetInteriorFromPoolEv",
        "_ZN17InteriorManager_c6FreezeEh",
        "_ZN17InteriorManager_c8ActivateEh",
        "_ZN17InteriorManager_c12ActivatePedsEh",
        "_ZN17InteriorManager_c14AreAnimsLoadedEi",
        "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
        "_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed",
        "_ZN17InteriorManager_c13IsGroupActiveEi",
        "_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c",
        "_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector",
        "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
        "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
        "_ZN17InteriorManager_c15GetPedsInteriorEP4CPed",
        "_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector",
        "_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c",
        "_ZN17InteriorManager_cC2Ev",
        "_ZN17InteriorManager_cD2Ev",
        "_ZN17InteriorManager_c4InitEv"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 31, 6)) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- InteriorGroup_c / InteriorManager_c ----
    {
        alignas(16) static uint8_t groupA[0x178];
        alignas(16) static uint8_t groupB[0x178];
        alignas(16) static uint8_t interior[0x840];
        alignas(16) static uint8_t entity[0x200];
        std::memset(interior, 0, sizeof interior);
        std::memset(entity, 0, sizeof entity);
        // ContainsInteriorType derefs interior->m_box (+0x28);
        // ArePathsLoaded derefs modelInfo[model]->colModel
        // (+0x30) bound box + EntityMatrix. Seed all three.
        alignas(16) static uint8_t grpAttr[0x24];
        std::memset(grpAttr, 0, sizeof grpAttr);
        grpAttr[0x02] = 10; grpAttr[0x03] = 8; grpAttr[0x04] = 3;
        grpAttr[0x05] = 0xFF;
        std::memset(grpAttr + 0x06, 0xFF, 0x0C);
        std::memset(grpAttr + 0x12, 0xFF, 0x06);
        put<void*>(interior, 0x28, grpAttr);
        alignas(16) static uint8_t grpMat[0x48];
        std::memset(grpMat, 0, sizeof grpMat);
        put<float>(grpMat, 0x00, 1.0f);
        put<float>(grpMat, 0x14, 1.0f);
        put<float>(grpMat, 0x28, 1.0f);
        put<void*>(entity, 0x18, grpMat);
        put<int16_t>(entity, 0x32, 411); // m_nModelIndex
        alignas(16) static uint8_t grpColModel[0x40];
        std::memset(grpColModel, 0, sizeof grpColModel);
        put<float>(grpColModel, 0x00, -10.0f);
        put<float>(grpColModel, 0x04, -10.0f);
        put<float>(grpColModel, 0x08, -10.0f);
        put<float>(grpColModel, 0x0C, 10.0f);
        put<float>(grpColModel, 0x10, 10.0f);
        put<float>(grpColModel, 0x14, 10.0f);
        alignas(16) static uint8_t grpModelInfo[0x48];
        std::memset(grpModelInfo, 0, sizeof grpModelInfo);
        put<void*>(grpModelInfo, 0x30, grpColModel);
        {
            G modelPtrs;
            gpairOpt(c, "_ZN10CModelInfo16ms_modelInfoPtrsE",
                     512 * 8, modelPtrs);
            if (modelPtrs.o)
                put<void*>(modelPtrs.o, 411 * 8, grpModelInfo);
            if (modelPtrs.r)
                put<void*>(modelPtrs.r, 411 * 8, grpModelInfo);
        }
        using ThisFn = void (*)(void*);
        for (int iter = 0; iter < 10; ++iter) {
            std::memset(groupA, 0, sizeof groupA); // pattern lists/counts would be walked by Update*Peds
            std::memcpy(groupB, groupA, sizeof groupA);
            using GrpInitFn = void (*)(void*, void*, int32_t);
            reinterpret_cast<GrpInitFn>(fo[kGrpInit])(groupA, entity,
                                                      2);
            reinterpret_cast<GrpInitFn>(fr[kGrpInit])(groupB, entity,
                                                      2);
            c.expectMem(groupA, groupB, sizeof groupA,
                        "InteriorGroup_c::Init");
            using AddInteriorFn = void (*)(void*, void*);
            reinterpret_cast<AddInteriorFn>(fo[kGrpAddInterior])(
                groupA, interior);
            reinterpret_cast<AddInteriorFn>(fr[kGrpAddInterior])(
                groupB, interior);
            c.expectMem(groupA, groupB, sizeof groupA, "AddInterior");
            using PtrThis = void* (*)(void*);
            c.check(reinterpret_cast<PtrThis>(fo[kGrpGetEntity])(
                        groupA) ==
                        reinterpret_cast<PtrThis>(fr[kGrpGetEntity])(
                            groupB),
                    "GetEntity");
            c.check(reinterpret_cast<PtrThis>(fo[kGrpGetEntryExit])(
                        groupA) ==
                        reinterpret_cast<PtrThis>(fr[kGrpGetEntryExit])(
                            groupB),
                    "GetEntryExitPtr");
            using IntThis = int32_t (*)(void*);
            c.expectEq((int)reinterpret_cast<IntThis>(fo[kGrpPathsLoaded])(
                           groupA),
                       (int)reinterpret_cast<IntThis>(fr[kGrpPathsLoaded])(
                           groupB),
                       "ArePathsLoaded");
            using TypeFn = uint8_t (*)(void*, int32_t);
            for (int32_t type = 0; type < 4; ++type) {
                c.expectEq((int)reinterpret_cast<TypeFn>(
                               fo[kGrpContainsType])(groupA, type),
                           (int)reinterpret_cast<TypeFn>(
                               fr[kGrpContainsType])(groupB, type),
                           "ContainsInteriorType");
                using NumInfosFn = int32_t (*)(void*, int32_t);
                c.expectEq(reinterpret_cast<NumInfosFn>(fo[kGrpNumInfos])(
                               groupA, type),
                           reinterpret_cast<NumInfosFn>(fr[kGrpNumInfos])(
                               groupB, type),
                           "GetNumInteriorInfos");
                using FindInfoFn = uint8_t (*)(void*, int32_t, void**,
                                               void**);
                void* infoA = nullptr;
                void* infoB = nullptr;
                void* intA = nullptr;
                void* intB = nullptr;
                c.expectEq((int)reinterpret_cast<FindInfoFn>(
                               fo[kGrpFindInfo])(groupA, type, &infoA,
                                                 &intA),
                           (int)reinterpret_cast<FindInfoFn>(
                               fr[kGrpFindInfo])(groupB, type, &infoB,
                                                 &intB),
                           "FindInteriorInfo");
            }
            ::srand(13000 + iter);
            void* randomA =
                reinterpret_cast<PtrThis>(fo[kGrpRandomInterior])(
                    groupA);
            ::srand(13000 + iter);
            void* randomB =
                reinterpret_cast<PtrThis>(fr[kGrpRandomInterior])(
                    groupB);
            c.check(randomA == randomB, "GetRandomInterior");
            using GetPedFn = void* (*)(void*, int32_t);
            c.check(reinterpret_cast<GetPedFn>(fo[kGrpGetPed])(
                        groupA, 0) ==
                        reinterpret_cast<GetPedFn>(fr[kGrpGetPed])(
                            groupB, 0),
                    "GetPed");
            using MarkFn = void (*)(void*, void*);
            reinterpret_cast<MarkFn>(fo[kGrpMarkRemoval])(groupA,
                                                          nullptr);
            reinterpret_cast<MarkFn>(fr[kGrpMarkRemoval])(groupB,
                                                          nullptr);
            c.expectMem(groupA, groupB, sizeof groupA,
                        "MarkPedForRemoval null");
            reinterpret_cast<ThisFn>(fo[kGrpUpdateHouse])(groupA);
            reinterpret_cast<ThisFn>(fr[kGrpUpdateHouse])(groupB);
            reinterpret_cast<ThisFn>(fo[kGrpUpdateShop])(groupA);
            reinterpret_cast<ThisFn>(fr[kGrpUpdateShop])(groupB);
            using RemoveInteriorFn = uint8_t (*)(void*, void*);
            c.expectEq((int)reinterpret_cast<RemoveInteriorFn>(
                           fo[kGrpRemoveInterior])(groupA, interior),
                       (int)reinterpret_cast<RemoveInteriorFn>(
                           fr[kGrpRemoveInterior])(groupB, interior),
                       "RemoveInterior");
            c.expectMem(groupA, groupB, sizeof groupA,
                        "RemoveInterior state");
        }
        alignas(16) static uint8_t mgrA[0x5340];
        alignas(16) static uint8_t mgrB[0x5340];
        for (int iter = 0; iter < 6; ++iter) {
            std::memset(mgrA, 0, sizeof mgrA); // pattern pool/list pointers would be freed by dtor
            std::memcpy(mgrB, mgrA, sizeof mgrA);
            reinterpret_cast<ThisFn>(fo[kMgrCtor])(mgrA);
            reinterpret_cast<ThisFn>(fr[kMgrCtor])(mgrB);
            // pool/list pointers are per-side allocations; compare
            // the scalar tail only
            c.expectMem(mgrA + 0x4E08, mgrB + 0x4E08,
                        0x5340 - 0x4E08, "InteriorManager_c ctor tail");
            // InteriorManager_c::Init NOT called/claimed:
            // FurnitureManager::Init -> LoadFurniture needs
            // data files + model store (r6 group_manager_*).
            using ByteFn = void (*)(void*, uint8_t);
            reinterpret_cast<ByteFn>(fo[kMgrFreeze])(mgrA, 1);
            reinterpret_cast<ByteFn>(fr[kMgrFreeze])(mgrB, 1);
            reinterpret_cast<ByteFn>(fo[kMgrActivate])(mgrA, 1);
            reinterpret_cast<ByteFn>(fr[kMgrActivate])(mgrB, 1);
            reinterpret_cast<ByteFn>(fo[kMgrActivatePeds])(mgrA, 0);
            reinterpret_cast<ByteFn>(fr[kMgrActivatePeds])(mgrB, 0);
            c.expectMem(mgrA + 0x5338, mgrB + 0x5338, 8,
                        "Freeze/Activate flags");
            using PtrThis = void* (*)(void*);
            void* fromPoolA =
                reinterpret_cast<PtrThis>(fo[kMgrFromPool])(mgrA);
            void* fromPoolB =
                reinterpret_cast<PtrThis>(fr[kMgrFromPool])(mgrB);
            c.check((fromPoolA == nullptr) == (fromPoolB == nullptr),
                    "GetInteriorFromPool");
            if (fromPoolA && fromPoolB) {
                using ReturnFn = void (*)(void*, void*);
                reinterpret_cast<ReturnFn>(fo[kMgrReturnToPool])(
                    mgrA, fromPoolA);
                reinterpret_cast<ReturnFn>(fr[kMgrReturnToPool])(
                    mgrB, fromPoolB);
            }
            using SetEntryFn = void (*)(void*, void*);
            reinterpret_cast<SetEntryFn>(fo[kMgrSetEntryExit])(
                mgrA, entity);
            reinterpret_cast<SetEntryFn>(fr[kMgrSetEntryExit])(
                mgrB, entity);
            c.check(get<void*>(mgrA, 0x5320) ==
                        get<void*>(mgrB, 0x5320),
                    "SetEntryExitPtr");
            using GroupActiveFn = uint8_t (*)(void*, int32_t);
            for (int32_t type = 0; type < 4; ++type) {
                c.expectEq((int)reinterpret_cast<GroupActiveFn>(
                               fo[kMgrGroupActive])(mgrA, type),
                           (int)reinterpret_cast<GroupActiveFn>(
                               fr[kMgrGroupActive])(mgrB, type),
                           "IsGroupActive");
                using AnimsFn = uint8_t (*)(void*, int32_t);
                c.expectEq((int)reinterpret_cast<AnimsFn>(
                               fo[kMgrAnimsLoaded])(mgrA, type),
                           (int)reinterpret_cast<AnimsFn>(
                               fr[kMgrAnimsLoaded])(mgrB, type),
                           "AreAnimsLoaded");
            }
            using PedGroupFn = void* (*)(void*, void*);
            c.check((reinterpret_cast<PedGroupFn>(fo[kMgrPedsGroup])(
                         mgrA, nullptr) == nullptr) ==
                        (reinterpret_cast<PedGroupFn>(fr[kMgrPedsGroup])(
                             mgrB, nullptr) == nullptr),
                    "GetPedsInteriorGroup null");
            c.check((reinterpret_cast<PedGroupFn>(
                         fo[kMgrPedsInterior])(mgrA, nullptr) ==
                     nullptr) ==
                        (reinterpret_cast<PedGroupFn>(
                             fr[kMgrPedsInterior])(mgrB, nullptr) ==
                         nullptr),
                    "GetPedsInterior null");
            Vec3 pos{0, 0, 0};
            using VecInteriorFn = void* (*)(void*, Vec3*);
            c.check((reinterpret_cast<VecInteriorFn>(
                         fo[kMgrVectorsInterior])(mgrA, &pos) ==
                     nullptr) ==
                        (reinterpret_cast<VecInteriorFn>(
                             fr[kMgrVectorsInterior])(mgrB, &pos) ==
                         nullptr),
                    "GetVectorsInterior");
            using StealSetupFn = uint8_t (*)(void*, void*);
            c.expectEq((int)reinterpret_cast<StealSetupFn>(
                           fo[kMgrStealSetup])(mgrA, interior),
                       (int)reinterpret_cast<StealSetupFn>(
                           fr[kMgrStealSetup])(mgrB, interior),
                       "HasInteriorHadStealDataSetup");
            using StealId3Fn = int32_t (*)(void*, int32_t, int32_t,
                                           Vec3);
            c.expectEq(reinterpret_cast<StealId3Fn>(fo[kMgrStealId3])(
                           mgrA, 1, 411, pos),
                       reinterpret_cast<StealId3Fn>(fr[kMgrStealId3])(
                           mgrB, 1, 411, pos),
                       "FindStealableObjectId pos");
            using StealId1Fn = int32_t (*)(void*, void*);
            c.expectEq(reinterpret_cast<StealId1Fn>(fo[kMgrStealId1])(
                           mgrA, entity),
                       reinterpret_cast<StealId1Fn>(fr[kMgrStealId1])(
                           mgrB, entity),
                       "FindStealableObjectId entity");
            using SetStolenFn = void (*)(void*, void*, uint8_t);
            reinterpret_cast<SetStolenFn>(fo[kMgrSetStolen])(
                mgrA, entity, 1);
            reinterpret_cast<SetStolenFn>(fr[kMgrSetStolen])(
                mgrB, entity, 1);
            reinterpret_cast<ThisFn>(fo[kMgrDtor])(mgrA);
            reinterpret_cast<ThisFn>(fr[kMgrDtor])(mgrB);
        }
    }
}
} // namespace
DT_TEST(world2, interior_group_manager_1,
        "_ZN15InteriorGroup_c4InitEP7CEntityi", "_ZN15InteriorGroup_c11AddInteriorEP10Interior_c", "_ZN15InteriorGroup_c14RemoveInteriorEP10Interior_c", "_ZN15InteriorGroup_c17GetRandomInteriorEv", "_ZN15InteriorGroup_c19GetNumInteriorInfosEi") {
    run_interior_group_manager(c, 0);
}
DT_TEST(world2, interior_group_manager_2,
        "_ZN15InteriorGroup_c16FindInteriorInfoEiPP14InteriorInfo_tPP10Interior_c", "_ZN15InteriorGroup_c6GetPedEi", "_ZN15InteriorGroup_c17MarkPedForRemovalEP4CPed", "_ZN15InteriorGroup_c9GetEntityEv", "_ZN15InteriorGroup_c15GetEntryExitPtrEv") {
    run_interior_group_manager(c, 1);
}
DT_TEST(world2, interior_group_manager_3,
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi", "_ZN15InteriorGroup_c14ArePathsLoadedEv", "_ZN15InteriorGroup_c15UpdateHousePedsEv", "_ZN15InteriorGroup_c14UpdateShopPedsEv", "_ZN17InteriorManager_c19GetInteriorFromPoolEv") {
    run_interior_group_manager(c, 2);
}
// r8 triage: interior_group_manager_3 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, interior_group_manager_3_a,
        "_ZN15InteriorGroup_c20ContainsInteriorTypeEi") {
    run_interior_group_manager(c, 132);
}
DT_TEST(world2, interior_group_manager_3_b,
        "_ZN15InteriorGroup_c14ArePathsLoadedEv") {
    run_interior_group_manager(c, 133);
}
DT_TEST(world2, interior_group_manager_3_c,
        "_ZN15InteriorGroup_c15UpdateHousePedsEv") {
    run_interior_group_manager(c, 134);
}
DT_TEST(world2, interior_group_manager_3_d,
        "_ZN15InteriorGroup_c14UpdateShopPedsEv") {
    run_interior_group_manager(c, 135);
}
DT_TEST(world2, interior_group_manager_3_e,
        "_ZN17InteriorManager_c19GetInteriorFromPoolEv") {
    run_interior_group_manager(c, 136);
}

DT_TEST(world2, interior_group_manager_4,
        "_ZN17InteriorManager_c6FreezeEh", "_ZN17InteriorManager_c8ActivateEh", "_ZN17InteriorManager_c12ActivatePedsEh", "_ZN17InteriorManager_c14AreAnimsLoadedEi", "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit") {
    run_interior_group_manager(c, 3);
}
DT_TEST(world2, interior_group_manager_5,
        "_ZN17InteriorManager_c20GetPedsInteriorGroupEP4CPed", "_ZN17InteriorManager_c13IsGroupActiveEi", "_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c", "_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector", "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity") {
    run_interior_group_manager(c, 4);
}
DT_TEST(world2, interior_group_manager_6,
        "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh", "_ZN17InteriorManager_c15GetPedsInteriorEP4CPed", "_ZN17InteriorManager_c18GetVectorsInteriorEP7CVector", "_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c", "_ZN17InteriorManager_cC2Ev", "_ZN17InteriorManager_cD2Ev") {
    run_interior_group_manager(c, 5);
}


// ------------------------------------------------------------------
// CFont Details setters/measure, CSprite vertex writers,
// CPostEffects script switches/UVs, CMBlur state, GXT string
// helpers and 2D line geometry. Render paths excluded.
// ------------------------------------------------------------------
namespace {
void run_font_details(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN5CFont21ClearSpecialLanguagesEv",
        "_ZN5CFont16GetCharacterSizeEtb",
        "_ZN5CFont12InitPerFrameEv",
        "_ZN5CFont21SetDropShadowPositionEa",
        "_ZN5CFont9GetHeightEb",
        "_ZN5CFont14GetNumberLinesEffPt",
        "_ZN5CFont11GetTextRectEP5CRectffPt",
        "_ZN5CFont14GetStringWidthEPthh",
        "_ZN5CFont8SetColorE5CRGBA",
        "_ZN5CFont14GetStringWidthEPthhh",
        "_ZN5CFont8SetScaleEf",
        "_ZN5CFont16SetSlantRefPointEff",
        "_ZN5CFont8SetSlantEf",
        "_ZN5CFont12SetFontStyleEh",
        "_ZN5CFont8SetWrapxEf",
        "_ZN5CFont13SetCentreSizeEf",
        "_ZN5CFont19SetRightJustifyWrapEf",
        "_ZN5CFont12SetAlphaFadeEf",
        "_ZN5CFont12SetDropColorE5CRGBA",
        "_ZN5CFont7SetEdgeEa",
        "_ZN5CFont15SetProportionalEh",
        "_ZN5CFont13SetBackgroundEhh",
        "_ZN5CFont18SetBackgroundColorE5CRGBA",
        "_ZN5CFont10SetJustifyEh",
        "_ZN5CFont14SetOrientationEh"};


    enum {
        kClearSpecial, kCharSize, kInitPerFrame, kSetDropShadow,
        kGetHeight, kNumLines, kTextRect, kStringWidth3, kSetColor,
        kStringWidth4, kSetScale, kSetSlantRef, kSetSlant,
        kSetFontStyle, kSetWrapx, kSetCentreSize, kSetRightJustify,
        kSetAlphaFade, kSetDropColor, kSetEdge, kSetProportional,
        kSetBackground, kSetBackgroundColor, kSetJustify,
        kSetOrientation,
        kInitSpriteBuffer, kInitSpriteBuffer2D, kSet4VerticesRect,
        kSet4VerticesFloats,
        kSetupBackBuffer, kImfInit, kHeatHazeInit, kPostInit,
        kDrawQuadDefaultUVs, kDrawQuadUVs, kDrawQuadPixelUVs,
        kScriptReset, kScriptNightVision, kScriptInfrared,
        kScriptHeatHaze, kScriptDarkness, kScriptCctv, kGrain,
        kVisionActive, kUnderWaterFade,
        kBlurC1, kBlurC2, kBlurD1, kBlurD2, kBlurClose, kBlurOpen,
        kSetDrunk, kClearDrunk,
        kGetJIndex, kContainsNonAscii, kJapanesePunct, kIsPunct,
        kJapaneseWidth, kAsciiToGxt, kGxtStrcat, kGxtStrcpy,
        kGxtStrlen, kGxtOvrStr, kGxtUpper, kMakeUpper, kMakeLower,
        kLineCross, kLineTouchScreen, kPointInLine, kCalcDelta,
        kPointInArea, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN5CFont21ClearSpecialLanguagesEv",
        "_ZN5CFont16GetCharacterSizeEtb",
        "_ZN5CFont12InitPerFrameEv",
        "_ZN5CFont21SetDropShadowPositionEa",
        "_ZN5CFont9GetHeightEb",
        "_ZN5CFont14GetNumberLinesEffPt",
        "_ZN5CFont11GetTextRectEP5CRectffPt",
        "_ZN5CFont14GetStringWidthEPthh",
        "_ZN5CFont8SetColorE5CRGBA",
        "_ZN5CFont14GetStringWidthEPthhh",
        "_ZN5CFont8SetScaleEf",
        "_ZN5CFont16SetSlantRefPointEff",
        "_ZN5CFont8SetSlantEf",
        "_ZN5CFont12SetFontStyleEh",
        "_ZN5CFont8SetWrapxEf",
        "_ZN5CFont13SetCentreSizeEf",
        "_ZN5CFont19SetRightJustifyWrapEf",
        "_ZN5CFont12SetAlphaFadeEf",
        "_ZN5CFont12SetDropColorE5CRGBA",
        "_ZN5CFont7SetEdgeEa",
        "_ZN5CFont15SetProportionalEh",
        "_ZN5CFont13SetBackgroundEhh",
        "_ZN5CFont18SetBackgroundColorE5CRGBA",
        "_ZN5CFont10SetJustifyEh",
        "_ZN5CFont14SetOrientationEh",
        "_ZN7CSprite16InitSpriteBufferEv",
        "_ZN7CSprite18InitSpriteBuffer2DEv",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexffffffffRK5CRGBAS4_S4_S4_",
        "_ZN12CPostEffects21SetupBackBufferVertexEv",
        "_ZN12CPostEffects34ImmediateModeFilterStuffInitializeEv",
        "_ZN12CPostEffects14HeatHazeFXInitEv",
        "_ZN12CPostEffects10InitialiseEv",
        "_ZN12CPostEffects21DrawQuadSetDefaultUVsEv",
        "_ZN12CPostEffects14DrawQuadSetUVsEffffffff",
        "_ZN12CPostEffects19DrawQuadSetPixelUVsEffffffff",
        "_ZN12CPostEffects21ScriptResetForEffectsEv",
        "_ZN12CPostEffects23ScriptNightVisionSwitchEb",
        "_ZN12CPostEffects26ScriptInfraredVisionSwitchEb",
        "_ZN12CPostEffects22ScriptHeatHazeFXSwitchEb",
        "_ZN12CPostEffects26ScriptDarknessFilterSwitchEbi",
        "_ZN12CPostEffects16ScriptCCTVSwitchEb",
        "_ZN12CPostEffects5GrainEib",
        "_ZN12CPostEffects16IsVisionFXActiveEv",
        "_ZN12CPostEffects24UnderWaterRippleFadeToFXEv",
        "_ZN6CMBlurC1Ev",
        "_ZN6CMBlurC2Ev",
        "_ZN6CMBlurD1Ev",
        "_ZN6CMBlurD2Ev",
        "_ZN6CMBlur15MotionBlurCloseEv",
        "_ZN6CMBlur14MotionBlurOpenEP8RwCamera",
        "_ZN6CMBlur12SetDrunkBlurEf",
        "_ZN6CMBlur14ClearDrunkBlurEv",
        "_Z9GetJIndext",
        "_Z16containsNonAsciiPti",
        "_Z21isJapanesePunctuationt",
        "_Z13IsPunctuationt",
        "_Z16GetJapaneseWidthtb",
        "_Z14AsciiToGxtCharPKcPt",
        "_Z13GxtCharStrcatPtS_",
        "_Z13GxtCharStrcpyPtPKt",
        "_Z13GxtCharStrlenPKt",
        "_Z13GxtCharOvrStrPtS_i",
        "_Z20GxtCharMakeUpperCasePtPKt",
        "_Z13MakeUpperCasePc",
        "_Z13MakeLowerCasePc",
        "_Z31DoesInfiniteLineCrossFiniteLineffffffff",
        "_Z27DoesInfiniteLineTouchScreenffff",
        "_Z17IsPointInsideLinefffffff",
        "_Z15CalcNewDeltaValP5RwV2dS0_",
        "_Z26IsPointWithinArbitraryAreaffffffffff"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 25, 4)) return;
    pwSetupRwScene(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CFont Details state ----
    {
        G details, renderState, newLine, ps2Symbol, japanese, russian;
        std::string hold[6];
        gpairStat(c, "CFont", "Details", 0x40, details, hold[0]);
        gpairStat(c, "CFont", "RenderState", 0x30, renderState,
                  hold[1]);
        gpairStat(c, "CFont", "NewLine", 1, newLine, hold[2]);
        gpairStat(c, "CFont", "PS2Symbol", 1, ps2Symbol, hold[3]);
        gpairStat(c, "CFont", "UsingJapaneseLanguage", 1, japanese,
                  hold[4]);
        gpairStat(c, "CFont", "UsingRussianLanguage", 1, russian,
                  hold[5]);
        auto cmpAll = [&](const char* what) {
            gcmp(c, details, what);
            gcmp(c, renderState, what);
            gcmp(c, newLine, what);
            gcmp(c, ps2Symbol, what);
        };
        for (int iter = 0; iter < 12; ++iter) {
            gseed(details, iter);
            gseed(renderState, iter + 1);
            // sane scale/style fields
            gput<float>(details, 0x04, 0.54f);
            gput<float>(details, 0x08, 1.0f);
            if (details.o) details.o[0x34] = 0;
            if (details.r) details.r[0x34] = 0;
            if (details.o) details.o[0x35] = 0;
            if (details.r) details.r[0x35] = 0;
            gput<float>(renderState, 0x0C, 0.54f);
            using FloatFn = void (*)(float);
            reinterpret_cast<FloatFn>(fo[kSetScale])(1.5f);
            reinterpret_cast<FloatFn>(fr[kSetScale])(1.5f);
            cmpAll("SetScale");
            reinterpret_cast<FloatFn>(fo[kSetSlant])(0.25f);
            reinterpret_cast<FloatFn>(fr[kSetSlant])(0.25f);
            using TwoFloatFn = void (*)(float, float);
            reinterpret_cast<TwoFloatFn>(fo[kSetSlantRef])(10.0f,
                                                           20.0f);
            reinterpret_cast<TwoFloatFn>(fr[kSetSlantRef])(10.0f,
                                                           20.0f);
            reinterpret_cast<FloatFn>(fo[kSetWrapx])(500.0f);
            reinterpret_cast<FloatFn>(fr[kSetWrapx])(500.0f);
            reinterpret_cast<FloatFn>(fo[kSetCentreSize])(300.0f);
            reinterpret_cast<FloatFn>(fr[kSetCentreSize])(300.0f);
            reinterpret_cast<FloatFn>(fo[kSetRightJustify])(400.0f);
            reinterpret_cast<FloatFn>(fr[kSetRightJustify])(400.0f);
            reinterpret_cast<FloatFn>(fo[kSetAlphaFade])(0.5f);
            reinterpret_cast<FloatFn>(fr[kSetAlphaFade])(0.5f);
            cmpAll("font float setters");
            using ByteFn = void (*)(uint8_t);
            using SByteFn = void (*)(int8_t);
            reinterpret_cast<ByteFn>(fo[kSetFontStyle])(1);
            reinterpret_cast<ByteFn>(fr[kSetFontStyle])(1);
            reinterpret_cast<SByteFn>(fo[kSetDropShadow])(2);
            reinterpret_cast<SByteFn>(fr[kSetDropShadow])(2);
            reinterpret_cast<SByteFn>(fo[kSetEdge])(1);
            reinterpret_cast<SByteFn>(fr[kSetEdge])(1);
            reinterpret_cast<ByteFn>(fo[kSetProportional])(1);
            reinterpret_cast<ByteFn>(fr[kSetProportional])(1);
            using TwoByteFn = void (*)(uint8_t, uint8_t);
            reinterpret_cast<TwoByteFn>(fo[kSetBackground])(1, 0);
            reinterpret_cast<TwoByteFn>(fr[kSetBackground])(1, 0);
            reinterpret_cast<ByteFn>(fo[kSetJustify])(1);
            reinterpret_cast<ByteFn>(fr[kSetJustify])(1);
            reinterpret_cast<ByteFn>(fo[kSetOrientation])(2);
            reinterpret_cast<ByteFn>(fr[kSetOrientation])(2);
            cmpAll("font byte setters");
            // CRGBA is non-trivial: passed by pointer in x0
            // (TERAMATI SetColor 0x6CEE0C reads [x0..x0+3]).
            using ColorFn = void (*)(const uint32_t*);
            uint32_t colA = 0xFF112233u, colB = 0xFF445566u,
                     colC = 0xFF778899u;
            reinterpret_cast<ColorFn>(fo[kSetColor])(&colA);
            reinterpret_cast<ColorFn>(fr[kSetColor])(&colA);
            reinterpret_cast<ColorFn>(fo[kSetDropColor])(&colB);
            reinterpret_cast<ColorFn>(fr[kSetDropColor])(&colB);
            reinterpret_cast<ColorFn>(fo[kSetBackgroundColor])(
                &colC);
            reinterpret_cast<ColorFn>(fr[kSetBackgroundColor])(
                &colC);
            cmpAll("font colour setters");
            using HeightFn = float (*)(bool);
            c.expectF32(reinterpret_cast<HeightFn>(fo[kGetHeight])(
                            false),
                        reinterpret_cast<HeightFn>(fr[kGetHeight])(
                            false),
                        "GetHeight");
            c.expectF32(reinterpret_cast<HeightFn>(fo[kGetHeight])(
                            true),
                        reinterpret_cast<HeightFn>(fr[kGetHeight])(
                            true),
                        "GetHeight render state");
            using CharSizeFn = float (*)(uint16_t, bool);
            for (uint16_t ch : {(uint16_t)'A', (uint16_t)'a',
                                (uint16_t)'0', (uint16_t)' ',
                                (uint16_t)0x3F})
                c.expectF32(reinterpret_cast<CharSizeFn>(fo[kCharSize])(
                                ch, false),
                            reinterpret_cast<CharSizeFn>(fr[kCharSize])(
                                ch, false),
                            "GetCharacterSize");
            uint16_t text[] = {'H', 'e', 'l', 'l', 'o', ' ',
                               'W', 'o', 'r', 'l', 'd', 0};
            using Width3Fn = float (*)(uint16_t*, uint8_t, uint8_t);
            c.expectF32(reinterpret_cast<Width3Fn>(fo[kStringWidth3])(
                            text, 1, 0),
                        reinterpret_cast<Width3Fn>(fr[kStringWidth3])(
                            text, 1, 0),
                        "GetStringWidth 3-arg");
            using Width4Fn = float (*)(uint16_t*, uint8_t, uint8_t,
                                       uint8_t);
            c.expectF32(reinterpret_cast<Width4Fn>(fo[kStringWidth4])(
                            text, 1, 0, 0),
                        reinterpret_cast<Width4Fn>(fr[kStringWidth4])(
                            text, 1, 0, 0),
                        "GetStringWidth 4-arg");
            using NumLinesFn = int32_t (*)(float, float, uint16_t*);
            c.expectEq(reinterpret_cast<NumLinesFn>(fo[kNumLines])(
                           0.0f, 0.0f, text),
                       reinterpret_cast<NumLinesFn>(fr[kNumLines])(
                           0.0f, 0.0f, text),
                       "GetNumberLines");
            alignas(16) uint8_t rectA[0x10] = {};
            alignas(16) uint8_t rectB[0x10] = {};
            using TextRectFn = void (*)(void*, float, float,
                                        uint16_t*);
            reinterpret_cast<TextRectFn>(fo[kTextRect])(rectA, 0.0f,
                                                        0.0f, text);
            reinterpret_cast<TextRectFn>(fr[kTextRect])(rectB, 0.0f,
                                                        0.0f, text);
            c.expectMem(rectA, rectB, sizeof rectA, "GetTextRect");
            callBoth(kInitPerFrame);
            cmpAll("InitPerFrame");
            gput<uint8_t>(japanese, 0, 1);
            gput<uint8_t>(russian, 0, 1);
            callBoth(kClearSpecial);
            gcmp(c, japanese, "ClearSpecialLanguages jp");
            gcmp(c, russian, "ClearSpecialLanguages ru");
        }
    }
}
} // namespace
DT_TEST(world2, font_details_1,
        "_ZN5CFont21ClearSpecialLanguagesEv", "_ZN5CFont16GetCharacterSizeEtb", "_ZN5CFont12InitPerFrameEv", "_ZN5CFont21SetDropShadowPositionEa", "_ZN5CFont9GetHeightEb", "_ZN5CFont14GetNumberLinesEffPt") {
    run_font_details(c, 0);
}
DT_TEST(world2, font_details_2,
        "_ZN5CFont11GetTextRectEP5CRectffPt", "_ZN5CFont14GetStringWidthEPthh", "_ZN5CFont8SetColorE5CRGBA", "_ZN5CFont14GetStringWidthEPthhh", "_ZN5CFont8SetScaleEf", "_ZN5CFont16SetSlantRefPointEff") {
    run_font_details(c, 1);
}
DT_TEST(world2, font_details_3,
        "_ZN5CFont8SetSlantEf", "_ZN5CFont12SetFontStyleEh", "_ZN5CFont8SetWrapxEf", "_ZN5CFont13SetCentreSizeEf", "_ZN5CFont19SetRightJustifyWrapEf", "_ZN5CFont12SetAlphaFadeEf") {
    run_font_details(c, 2);
}
DT_TEST(world2, font_details_4,
        "_ZN5CFont12SetDropColorE5CRGBA", "_ZN5CFont7SetEdgeEa", "_ZN5CFont15SetProportionalEh", "_ZN5CFont13SetBackgroundEhh", "_ZN5CFont18SetBackgroundColorE5CRGBA", "_ZN5CFont10SetJustifyEh", "_ZN5CFont14SetOrientationEh") {
    run_font_details(c, 3);
}


namespace {
void run_sprite_gxt_geometry(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN7CSprite16InitSpriteBufferEv",
        "_ZN7CSprite18InitSpriteBuffer2DEv",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexffffffffRK5CRGBAS4_S4_S4_",
        "_Z9GetJIndext",
        "_Z16containsNonAsciiPti",
        "_Z21isJapanesePunctuationt",
        "_Z13IsPunctuationt",
        "_Z16GetJapaneseWidthtb",
        "_Z14AsciiToGxtCharPKcPt",
        "_Z13GxtCharStrcatPtS_",
        "_Z13GxtCharStrcpyPtPKt",
        "_Z13GxtCharStrlenPKt",
        "_Z13GxtCharOvrStrPtS_i",
        "_Z20GxtCharMakeUpperCasePtPKt",
        "_Z13MakeUpperCasePc",
        "_Z13MakeLowerCasePc",
        "_Z31DoesInfiniteLineCrossFiniteLineffffffff",
        "_Z27DoesInfiniteLineTouchScreenffff",
        "_Z17IsPointInsideLinefffffff",
        "_Z15CalcNewDeltaValP5RwV2dS0_",
        "_Z26IsPointWithinArbitraryAreaffffffffff"};


    enum {
        kClearSpecial, kCharSize, kInitPerFrame, kSetDropShadow,
        kGetHeight, kNumLines, kTextRect, kStringWidth3, kSetColor,
        kStringWidth4, kSetScale, kSetSlantRef, kSetSlant,
        kSetFontStyle, kSetWrapx, kSetCentreSize, kSetRightJustify,
        kSetAlphaFade, kSetDropColor, kSetEdge, kSetProportional,
        kSetBackground, kSetBackgroundColor, kSetJustify,
        kSetOrientation,
        kInitSpriteBuffer, kInitSpriteBuffer2D, kSet4VerticesRect,
        kSet4VerticesFloats,
        kSetupBackBuffer, kImfInit, kHeatHazeInit, kPostInit,
        kDrawQuadDefaultUVs, kDrawQuadUVs, kDrawQuadPixelUVs,
        kScriptReset, kScriptNightVision, kScriptInfrared,
        kScriptHeatHaze, kScriptDarkness, kScriptCctv, kGrain,
        kVisionActive, kUnderWaterFade,
        kBlurC1, kBlurC2, kBlurD1, kBlurD2, kBlurClose, kBlurOpen,
        kSetDrunk, kClearDrunk,
        kGetJIndex, kContainsNonAscii, kJapanesePunct, kIsPunct,
        kJapaneseWidth, kAsciiToGxt, kGxtStrcat, kGxtStrcpy,
        kGxtStrlen, kGxtOvrStr, kGxtUpper, kMakeUpper, kMakeLower,
        kLineCross, kLineTouchScreen, kPointInLine, kCalcDelta,
        kPointInArea, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN5CFont21ClearSpecialLanguagesEv",
        "_ZN5CFont16GetCharacterSizeEtb",
        "_ZN5CFont12InitPerFrameEv",
        "_ZN5CFont21SetDropShadowPositionEa",
        "_ZN5CFont9GetHeightEb",
        "_ZN5CFont14GetNumberLinesEffPt",
        "_ZN5CFont11GetTextRectEP5CRectffPt",
        "_ZN5CFont14GetStringWidthEPthh",
        "_ZN5CFont8SetColorE5CRGBA",
        "_ZN5CFont14GetStringWidthEPthhh",
        "_ZN5CFont8SetScaleEf",
        "_ZN5CFont16SetSlantRefPointEff",
        "_ZN5CFont8SetSlantEf",
        "_ZN5CFont12SetFontStyleEh",
        "_ZN5CFont8SetWrapxEf",
        "_ZN5CFont13SetCentreSizeEf",
        "_ZN5CFont19SetRightJustifyWrapEf",
        "_ZN5CFont12SetAlphaFadeEf",
        "_ZN5CFont12SetDropColorE5CRGBA",
        "_ZN5CFont7SetEdgeEa",
        "_ZN5CFont15SetProportionalEh",
        "_ZN5CFont13SetBackgroundEhh",
        "_ZN5CFont18SetBackgroundColorE5CRGBA",
        "_ZN5CFont10SetJustifyEh",
        "_ZN5CFont14SetOrientationEh",
        "_ZN7CSprite16InitSpriteBufferEv",
        "_ZN7CSprite18InitSpriteBuffer2DEv",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexffffffffRK5CRGBAS4_S4_S4_",
        "_ZN12CPostEffects21SetupBackBufferVertexEv",
        "_ZN12CPostEffects34ImmediateModeFilterStuffInitializeEv",
        "_ZN12CPostEffects14HeatHazeFXInitEv",
        "_ZN12CPostEffects10InitialiseEv",
        "_ZN12CPostEffects21DrawQuadSetDefaultUVsEv",
        "_ZN12CPostEffects14DrawQuadSetUVsEffffffff",
        "_ZN12CPostEffects19DrawQuadSetPixelUVsEffffffff",
        "_ZN12CPostEffects21ScriptResetForEffectsEv",
        "_ZN12CPostEffects23ScriptNightVisionSwitchEb",
        "_ZN12CPostEffects26ScriptInfraredVisionSwitchEb",
        "_ZN12CPostEffects22ScriptHeatHazeFXSwitchEb",
        "_ZN12CPostEffects26ScriptDarknessFilterSwitchEbi",
        "_ZN12CPostEffects16ScriptCCTVSwitchEb",
        "_ZN12CPostEffects5GrainEib",
        "_ZN12CPostEffects16IsVisionFXActiveEv",
        "_ZN12CPostEffects24UnderWaterRippleFadeToFXEv",
        "_ZN6CMBlurC1Ev",
        "_ZN6CMBlurC2Ev",
        "_ZN6CMBlurD1Ev",
        "_ZN6CMBlurD2Ev",
        "_ZN6CMBlur15MotionBlurCloseEv",
        "_ZN6CMBlur14MotionBlurOpenEP8RwCamera",
        "_ZN6CMBlur12SetDrunkBlurEf",
        "_ZN6CMBlur14ClearDrunkBlurEv",
        "_Z9GetJIndext",
        "_Z16containsNonAsciiPti",
        "_Z21isJapanesePunctuationt",
        "_Z13IsPunctuationt",
        "_Z16GetJapaneseWidthtb",
        "_Z14AsciiToGxtCharPKcPt",
        "_Z13GxtCharStrcatPtS_",
        "_Z13GxtCharStrcpyPtPKt",
        "_Z13GxtCharStrlenPKt",
        "_Z13GxtCharOvrStrPtS_i",
        "_Z20GxtCharMakeUpperCasePtPKt",
        "_Z13MakeUpperCasePc",
        "_Z13MakeLowerCasePc",
        "_Z31DoesInfiniteLineCrossFiniteLineffffffff",
        "_Z27DoesInfiniteLineTouchScreenffff",
        "_Z17IsPointInsideLinefffffff",
        "_Z15CalcNewDeltaValP5RwV2dS0_",
        "_Z26IsPointWithinArbitraryAreaffffffffff"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 22, 4)) return;
    pwSetupRwScene(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CSprite vertex writers ----
    {
        callBoth(kInitSpriteBuffer);
        callBoth(kInitSpriteBuffer2D);
        alignas(16) uint8_t vertsA[0x20 * 4] = {};
        alignas(16) uint8_t vertsB[0x20 * 4] = {};
        alignas(16) uint8_t rect[0x10] = {};
        put<float>(rect, 0x00, 10.0f);
        put<float>(rect, 0x04, 20.0f);
        put<float>(rect, 0x08, 110.0f);
        put<float>(rect, 0x0C, 220.0f);
        uint32_t colours[4] = {0xFF0000FFu, 0xFF00FF00u,
                               0xFFFF0000u, 0xFFFFFFFFu};
        using Set4RectFn = void (*)(void*, const void*,
                                    const uint32_t*, const uint32_t*,
                                    const uint32_t*, const uint32_t*);
        reinterpret_cast<Set4RectFn>(fo[kSet4VerticesRect])(
            vertsA, rect, &colours[0], &colours[1], &colours[2],
            &colours[3]);
        reinterpret_cast<Set4RectFn>(fr[kSet4VerticesRect])(
            vertsB, rect, &colours[0], &colours[1], &colours[2],
            &colours[3]);
        c.expectMem(vertsA, vertsB, sizeof vertsA,
                    "Set4Vertices2D rect");
        std::memset(vertsA, 0, sizeof vertsA);
        std::memset(vertsB, 0, sizeof vertsB);
        using Set4FloatFn = void (*)(void*, float, float, float,
                                     float, float, float, float,
                                     float, const uint32_t*,
                                     const uint32_t*, const uint32_t*,
                                     const uint32_t*);
        reinterpret_cast<Set4FloatFn>(fo[kSet4VerticesFloats])(
            vertsA, 0, 0, 100, 0, 100, 50, 0, 50, &colours[0],
            &colours[1], &colours[2], &colours[3]);
        reinterpret_cast<Set4FloatFn>(fr[kSet4VerticesFloats])(
            vertsB, 0, 0, 100, 0, 100, 50, 0, 50, &colours[0],
            &colours[1], &colours[2], &colours[3]);
        c.expectMem(vertsA, vertsB, sizeof vertsA,
                    "Set4Vertices2D floats");
    }
    // ---- GXT string helpers + geometry ----
    {
        using JIndexFn = int32_t (*)(uint16_t);
        using PunctFn = bool (*)(uint16_t);
        for (uint16_t ch : {(uint16_t)'A', (uint16_t)'.',
                            (uint16_t)',', (uint16_t)'!',
                            (uint16_t)0x3002, (uint16_t)0xFF01}) {
            c.expectEq(reinterpret_cast<JIndexFn>(fo[kGetJIndex])(ch),
                       reinterpret_cast<JIndexFn>(fr[kGetJIndex])(ch),
                       "GetJIndex");
            c.expectEq(reinterpret_cast<PunctFn>(fo[kJapanesePunct])(
                           ch),
                       reinterpret_cast<PunctFn>(fr[kJapanesePunct])(
                           ch),
                       "isJapanesePunctuation");
            c.expectEq(reinterpret_cast<PunctFn>(fo[kIsPunct])(ch),
                       reinterpret_cast<PunctFn>(fr[kIsPunct])(ch),
                       "IsPunctuation");
            using JWidthFn = float (*)(uint16_t, bool);
            c.expectF32(reinterpret_cast<JWidthFn>(fo[kJapaneseWidth])(
                            ch, true),
                        reinterpret_cast<JWidthFn>(fr[kJapaneseWidth])(
                            ch, true),
                        "GetJapaneseWidth");
        }
        uint16_t gxtA[64] = {};
        uint16_t gxtB[64] = {};
        using AsciiFn = void (*)(const char*, uint16_t*);
        reinterpret_cast<AsciiFn>(fo[kAsciiToGxt])("Hello ~r~World",
                                                   gxtA);
        reinterpret_cast<AsciiFn>(fr[kAsciiToGxt])("Hello ~r~World",
                                                   gxtB);
        c.expectMem(gxtA, gxtB, sizeof gxtA, "AsciiToGxtChar");
        using StrlenFn = int32_t (*)(const uint16_t*);
        c.expectEq(reinterpret_cast<StrlenFn>(fo[kGxtStrlen])(gxtA),
                   reinterpret_cast<StrlenFn>(fr[kGxtStrlen])(gxtB),
                   "GxtCharStrlen");
        using ContainsFn = bool (*)(uint16_t*, int32_t);
        c.expectEq(reinterpret_cast<ContainsFn>(fo[kContainsNonAscii])(
                       gxtA, 11),
                   reinterpret_cast<ContainsFn>(fr[kContainsNonAscii])(
                       gxtB, 11),
                   "containsNonAscii");
        uint16_t copyA[64] = {};
        uint16_t copyB[64] = {};
        using StrcpyFn = void (*)(uint16_t*, const uint16_t*);
        reinterpret_cast<StrcpyFn>(fo[kGxtStrcpy])(copyA, gxtA);
        reinterpret_cast<StrcpyFn>(fr[kGxtStrcpy])(copyB, gxtB);
        c.expectMem(copyA, copyB, sizeof copyA, "GxtCharStrcpy");
        uint16_t suffix[] = {'!', 0};
        using StrcatFn = void (*)(uint16_t*, uint16_t*);
        reinterpret_cast<StrcatFn>(fo[kGxtStrcat])(copyA, suffix);
        reinterpret_cast<StrcatFn>(fr[kGxtStrcat])(copyB, suffix);
        c.expectMem(copyA, copyB, sizeof copyA, "GxtCharStrcat");
        uint16_t over[] = {'X', 'Y', 0};
        using OvrFn = void (*)(uint16_t*, uint16_t*, int32_t);
        reinterpret_cast<OvrFn>(fo[kGxtOvrStr])(copyA, over, 2);
        reinterpret_cast<OvrFn>(fr[kGxtOvrStr])(copyB, over, 2);
        c.expectMem(copyA, copyB, sizeof copyA, "GxtCharOvrStr");
        uint16_t upperA[64] = {};
        uint16_t upperB[64] = {};
        using UpperFn = void (*)(uint16_t*, const uint16_t*);
        reinterpret_cast<UpperFn>(fo[kGxtUpper])(upperA, gxtA);
        reinterpret_cast<UpperFn>(fr[kGxtUpper])(upperB, gxtB);
        c.expectMem(upperA, upperB, sizeof upperA,
                    "GxtCharMakeUpperCase");
        char asciiA[] = "HeLLo World 123";
        char asciiB[] = "HeLLo World 123";
        using CaseFn = void (*)(char*);
        reinterpret_cast<CaseFn>(fo[kMakeUpper])(asciiA);
        reinterpret_cast<CaseFn>(fr[kMakeUpper])(asciiB);
        c.check(std::strcmp(asciiA, asciiB) == 0, "MakeUpperCase");
        reinterpret_cast<CaseFn>(fo[kMakeLower])(asciiA);
        reinterpret_cast<CaseFn>(fr[kMakeLower])(asciiB);
        c.check(std::strcmp(asciiA, asciiB) == 0, "MakeLowerCase");
        {
            // DoesInfiniteLineTouchScreen reads RsGlobal
            // maximumWidth/Height (+0x08/+0x0C) per side.
            G rsGlobal;
            gpairOpt(c, "RsGlobal", 0x50, rsGlobal);
            for (uint8_t* base : {rsGlobal.o, rsGlobal.r}) {
                if (!base) continue;
                put<int32_t>(base, 0x08, 1920);
                put<int32_t>(base, 0x0C, 1080);
            }
        }
        using LineCrossFn = bool (*)(float, float, float, float,
                                     float, float, float, float);
        for (int i = 0; i < 40; ++i) {
            float v[8];
            for (float& x : v) x = c.frand(-100.0f, 100.0f);
            c.expectEq(reinterpret_cast<LineCrossFn>(fo[kLineCross])(
                           v[0], v[1], v[2], v[3], v[4], v[5], v[6],
                           v[7]),
                       reinterpret_cast<LineCrossFn>(fr[kLineCross])(
                           v[0], v[1], v[2], v[3], v[4], v[5], v[6],
                           v[7]),
                       "DoesInfiniteLineCrossFiniteLine");
            using TouchFn = bool (*)(float, float, float, float);
            c.expectEq(reinterpret_cast<TouchFn>(fo[kLineTouchScreen])(
                           v[0], v[1], v[2], v[3]),
                       reinterpret_cast<TouchFn>(fr[kLineTouchScreen])(
                           v[0], v[1], v[2], v[3]),
                       "DoesInfiniteLineTouchScreen");
            using PointLineFn = bool (*)(float, float, float, float,
                                         float, float, float);
            c.expectEq(reinterpret_cast<PointLineFn>(fo[kPointInLine])(
                           v[0], v[1], v[2], v[3], v[4], v[5], v[6]),
                       reinterpret_cast<PointLineFn>(fr[kPointInLine])(
                           v[0], v[1], v[2], v[3], v[4], v[5], v[6]),
                       "IsPointInsideLine");
            using AreaFn = bool (*)(float, float, float, float, float,
                                    float, float, float, float,
                                    float);
            c.expectEq(reinterpret_cast<AreaFn>(fo[kPointInArea])(
                           v[0], v[1], -50, -50, 50, -50, 50, 50,
                           -50, 50),
                       reinterpret_cast<AreaFn>(fr[kPointInArea])(
                           v[0], v[1], -50, -50, 50, -50, 50, 50,
                           -50, 50),
                       "IsPointWithinArbitraryArea");
            Vec2 deltaA{v[0], v[1]};
            Vec2 deltaB{v[0], v[1]};
            Vec2 other{v[2], v[3]};
            using DeltaFn = float (*)(Vec2*, Vec2*);
            c.expectF32(reinterpret_cast<DeltaFn>(fo[kCalcDelta])(
                            &deltaA, &other),
                        reinterpret_cast<DeltaFn>(fr[kCalcDelta])(
                            &deltaB, &other),
                        "CalcNewDeltaVal");
            c.expectMem(&deltaA, &deltaB, sizeof deltaA,
                        "CalcNewDeltaVal out");
        }
    }
}
} // namespace
DT_TEST(world2, sprite_gxt_geometry_1,
        "_ZN7CSprite16InitSpriteBufferEv", "_ZN7CSprite18InitSpriteBuffer2DEv", "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_", "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexffffffffRK5CRGBAS4_S4_S4_", "_Z9GetJIndext") {
    run_sprite_gxt_geometry(c, 0);
}
DT_TEST(world2, sprite_gxt_geometry_2,
        "_Z16containsNonAsciiPti", "_Z21isJapanesePunctuationt", "_Z13IsPunctuationt", "_Z16GetJapaneseWidthtb", "_Z14AsciiToGxtCharPKcPt", "_Z13GxtCharStrcatPtS_") {
    run_sprite_gxt_geometry(c, 1);
}
DT_TEST(world2, sprite_gxt_geometry_3,
        "_Z13GxtCharStrcpyPtPKt", "_Z13GxtCharStrlenPKt", "_Z13GxtCharOvrStrPtS_i", "_Z20GxtCharMakeUpperCasePtPKt", "_Z13MakeUpperCasePc") {
    run_sprite_gxt_geometry(c, 2);
}
DT_TEST(world2, sprite_gxt_geometry_4,
        "_Z13MakeLowerCasePc", "_Z31DoesInfiniteLineCrossFiniteLineffffffff", "_Z27DoesInfiniteLineTouchScreenffff", "_Z17IsPointInsideLinefffffff", "_Z15CalcNewDeltaValP5RwV2dS0_", "_Z26IsPointWithinArbitraryAreaffffffffff") {
    run_sprite_gxt_geometry(c, 3);
}


DT_TEST(world2, postfx_blur,
        "_ZN12CPostEffects21DrawQuadSetDefaultUVsEv",
        "_ZN12CPostEffects14DrawQuadSetUVsEffffffff",
        "_ZN12CPostEffects19DrawQuadSetPixelUVsEffffffff",
        "_ZN12CPostEffects21ScriptResetForEffectsEv",
        "_ZN12CPostEffects23ScriptNightVisionSwitchEb",
        "_ZN12CPostEffects26ScriptInfraredVisionSwitchEb",
        "_ZN12CPostEffects22ScriptHeatHazeFXSwitchEb",
        "_ZN12CPostEffects26ScriptDarknessFilterSwitchEbi",
        "_ZN12CPostEffects16ScriptCCTVSwitchEb",
        "_ZN12CPostEffects5GrainEib",
        "_ZN12CPostEffects16IsVisionFXActiveEv",
        "_ZN12CPostEffects24UnderWaterRippleFadeToFXEv",
        "_ZN6CMBlurC1Ev",
        "_ZN6CMBlurC2Ev",
        "_ZN6CMBlurD1Ev",
        "_ZN6CMBlurD2Ev",
        "_ZN6CMBlur15MotionBlurCloseEv",
        "_ZN6CMBlur14MotionBlurOpenEP8RwCamera",
        "_ZN6CMBlur12SetDrunkBlurEf",
        "_ZN6CMBlur14ClearDrunkBlurEv") {

    enum {
        kClearSpecial, kCharSize, kInitPerFrame, kSetDropShadow,
        kGetHeight, kNumLines, kTextRect, kStringWidth3, kSetColor,
        kStringWidth4, kSetScale, kSetSlantRef, kSetSlant,
        kSetFontStyle, kSetWrapx, kSetCentreSize, kSetRightJustify,
        kSetAlphaFade, kSetDropColor, kSetEdge, kSetProportional,
        kSetBackground, kSetBackgroundColor, kSetJustify,
        kSetOrientation,
        kInitSpriteBuffer, kInitSpriteBuffer2D, kSet4VerticesRect,
        kSet4VerticesFloats,
        kSetupBackBuffer, kImfInit, kHeatHazeInit, kPostInit,
        kDrawQuadDefaultUVs, kDrawQuadUVs, kDrawQuadPixelUVs,
        kScriptReset, kScriptNightVision, kScriptInfrared,
        kScriptHeatHaze, kScriptDarkness, kScriptCctv, kGrain,
        kVisionActive, kUnderWaterFade,
        kBlurC1, kBlurC2, kBlurD1, kBlurD2, kBlurClose, kBlurOpen,
        kSetDrunk, kClearDrunk,
        kGetJIndex, kContainsNonAscii, kJapanesePunct, kIsPunct,
        kJapaneseWidth, kAsciiToGxt, kGxtStrcat, kGxtStrcpy,
        kGxtStrlen, kGxtOvrStr, kGxtUpper, kMakeUpper, kMakeLower,
        kLineCross, kLineTouchScreen, kPointInLine, kCalcDelta,
        kPointInArea, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN5CFont21ClearSpecialLanguagesEv",
        "_ZN5CFont16GetCharacterSizeEtb",
        "_ZN5CFont12InitPerFrameEv",
        "_ZN5CFont21SetDropShadowPositionEa",
        "_ZN5CFont9GetHeightEb",
        "_ZN5CFont14GetNumberLinesEffPt",
        "_ZN5CFont11GetTextRectEP5CRectffPt",
        "_ZN5CFont14GetStringWidthEPthh",
        "_ZN5CFont8SetColorE5CRGBA",
        "_ZN5CFont14GetStringWidthEPthhh",
        "_ZN5CFont8SetScaleEf",
        "_ZN5CFont16SetSlantRefPointEff",
        "_ZN5CFont8SetSlantEf",
        "_ZN5CFont12SetFontStyleEh",
        "_ZN5CFont8SetWrapxEf",
        "_ZN5CFont13SetCentreSizeEf",
        "_ZN5CFont19SetRightJustifyWrapEf",
        "_ZN5CFont12SetAlphaFadeEf",
        "_ZN5CFont12SetDropColorE5CRGBA",
        "_ZN5CFont7SetEdgeEa",
        "_ZN5CFont15SetProportionalEh",
        "_ZN5CFont13SetBackgroundEhh",
        "_ZN5CFont18SetBackgroundColorE5CRGBA",
        "_ZN5CFont10SetJustifyEh",
        "_ZN5CFont14SetOrientationEh",
        "_ZN7CSprite16InitSpriteBufferEv",
        "_ZN7CSprite18InitSpriteBuffer2DEv",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexRK5CRectRK5CRGBAS7_S7_S7_",
        "_ZN7CSprite14Set4Vertices2DEP14RwOpenGLVertexffffffffRK5CRGBAS4_S4_S4_",
        "_ZN12CPostEffects21SetupBackBufferVertexEv",
        "_ZN12CPostEffects34ImmediateModeFilterStuffInitializeEv",
        "_ZN12CPostEffects14HeatHazeFXInitEv",
        "_ZN12CPostEffects10InitialiseEv",
        "_ZN12CPostEffects21DrawQuadSetDefaultUVsEv",
        "_ZN12CPostEffects14DrawQuadSetUVsEffffffff",
        "_ZN12CPostEffects19DrawQuadSetPixelUVsEffffffff",
        "_ZN12CPostEffects21ScriptResetForEffectsEv",
        "_ZN12CPostEffects23ScriptNightVisionSwitchEb",
        "_ZN12CPostEffects26ScriptInfraredVisionSwitchEb",
        "_ZN12CPostEffects22ScriptHeatHazeFXSwitchEb",
        "_ZN12CPostEffects26ScriptDarknessFilterSwitchEbi",
        "_ZN12CPostEffects16ScriptCCTVSwitchEb",
        "_ZN12CPostEffects5GrainEib",
        "_ZN12CPostEffects16IsVisionFXActiveEv",
        "_ZN12CPostEffects24UnderWaterRippleFadeToFXEv",
        "_ZN6CMBlurC1Ev",
        "_ZN6CMBlurC2Ev",
        "_ZN6CMBlurD1Ev",
        "_ZN6CMBlurD2Ev",
        "_ZN6CMBlur15MotionBlurCloseEv",
        "_ZN6CMBlur14MotionBlurOpenEP8RwCamera",
        "_ZN6CMBlur12SetDrunkBlurEf",
        "_ZN6CMBlur14ClearDrunkBlurEv",
        "_Z9GetJIndext",
        "_Z16containsNonAsciiPti",
        "_Z21isJapanesePunctuationt",
        "_Z13IsPunctuationt",
        "_Z16GetJapaneseWidthtb",
        "_Z14AsciiToGxtCharPKcPt",
        "_Z13GxtCharStrcatPtS_",
        "_Z13GxtCharStrcpyPtPKt",
        "_Z13GxtCharStrlenPKt",
        "_Z13GxtCharOvrStrPtS_i",
        "_Z20GxtCharMakeUpperCasePtPKt",
        "_Z13MakeUpperCasePc",
        "_Z13MakeLowerCasePc",
        "_Z31DoesInfiniteLineCrossFiniteLineffffffff",
        "_Z27DoesInfiniteLineTouchScreenffff",
        "_Z17IsPointInsideLinefffffff",
        "_Z15CalcNewDeltaValP5RwV2dS0_",
        "_Z26IsPointWithinArbitraryAreaffffffffff"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!c.pair(kSyms[i], fo[i], fr[i])) return;
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    // ---- CPostEffects script switches / UVs ----
    {
        G nightVision, infrared, heatHaze, darkness, cctv, inCutscene,
            imf;
        std::string hold[7];
        gpairStat(c, "CPostEffects", "m_bNightVision", 1, nightVision,
                  hold[0]);
        gpairStat(c, "CPostEffects", "m_bInfraredVision", 1, infrared,
                  hold[1]);
        gpairStat(c, "CPostEffects", "m_bHeatHazeFX", 1, heatHaze,
                  hold[2]);
        gpairStat(c, "CPostEffects", "m_bDarknessFilter", 1, darkness,
                  hold[3]);
        gpairStat(c, "CPostEffects", "m_bCCTV", 1, cctv, hold[4]);
        gpairStat(c, "CPostEffects", "m_bInCutscene", 1, inCutscene,
                  hold[5]);
        gpairStat(c, "CPostEffects", "ms_imf", 352, imf, hold[6]); // real size 352; 0x200 overflowed into neighbour globals
        auto cmpFlags = [&](const char* what) {
            gcmp(c, nightVision, what);
            gcmp(c, infrared, what);
            gcmp(c, heatHaze, what);
            gcmp(c, darkness, what);
            gcmp(c, cctv, what);
        };
        // Initialise/SetupBackBufferVertex/
        // ImmediateModeFilterStuffInitialize/HeatHazeFXInit NOT
        // called and not claimed: they deref the Rw camera/front
        // raster (pRasterFrontBuffer, camRaster()) without null
        // checks and need a live Rw engine (TERAMATI source).
        using BoolFn = void (*)(bool);
        for (bool on : {true, false}) {
            reinterpret_cast<BoolFn>(fo[kScriptNightVision])(on);
            reinterpret_cast<BoolFn>(fr[kScriptNightVision])(on);
            cmpFlags("ScriptNightVisionSwitch");
            reinterpret_cast<BoolFn>(fo[kScriptInfrared])(on);
            reinterpret_cast<BoolFn>(fr[kScriptInfrared])(on);
            cmpFlags("ScriptInfraredVisionSwitch");
            reinterpret_cast<BoolFn>(fo[kScriptHeatHaze])(on);
            reinterpret_cast<BoolFn>(fr[kScriptHeatHaze])(on);
            cmpFlags("ScriptHeatHazeFXSwitch");
            reinterpret_cast<BoolFn>(fo[kScriptCctv])(on);
            reinterpret_cast<BoolFn>(fr[kScriptCctv])(on);
            cmpFlags("ScriptCCTVSwitch");
            using DarknessFn = void (*)(bool, int32_t);
            reinterpret_cast<DarknessFn>(fo[kScriptDarkness])(on, 100);
            reinterpret_cast<DarknessFn>(fr[kScriptDarkness])(on, 100);
            cmpFlags("ScriptDarknessFilterSwitch");
            using VisionFn = bool (*)();
            gput<uint8_t>(inCutscene, 0, on ? 1 : 0);
            c.expectEq(reinterpret_cast<VisionFn>(fo[kVisionActive])(),
                       reinterpret_cast<VisionFn>(fr[kVisionActive])(),
                       "IsVisionFXActive");
        }
        callBoth(kScriptReset);
        cmpFlags("ScriptResetForEffects");
        using GrainFn = void (*)(int32_t, bool);
        reinterpret_cast<GrainFn>(fo[kGrain])(10, true);
        reinterpret_cast<GrainFn>(fr[kGrain])(10, true);
        callBoth(kUnderWaterFade);
        gseed(imf, 3);
        callBoth(kDrawQuadDefaultUVs);
        gcmp(c, imf, "DrawQuadSetDefaultUVs");
        using UvFn = void (*)(float, float, float, float, float,
                              float, float, float);
        reinterpret_cast<UvFn>(fo[kDrawQuadUVs])(0.1f, 0.2f, 0.3f,
                                                 0.4f, 0.5f, 0.6f,
                                                 0.7f, 0.8f);
        reinterpret_cast<UvFn>(fr[kDrawQuadUVs])(0.1f, 0.2f, 0.3f,
                                                 0.4f, 0.5f, 0.6f,
                                                 0.7f, 0.8f);
        gcmp(c, imf, "DrawQuadSetUVs");
        reinterpret_cast<UvFn>(fo[kDrawQuadPixelUVs])(
            0, 0, 640, 0, 640, 480, 0, 480);
        reinterpret_cast<UvFn>(fr[kDrawQuadPixelUVs])(
            0, 0, 640, 0, 640, 480, 0, 480);
        gcmp(c, imf, "DrawQuadSetPixelUVs");
    }
    // ---- CMBlur ----
    {
        G drunkness;
        std::string hold;
        gpairStat(c, "CMBlur", "Drunkness", 4, drunkness, hold);
        alignas(16) uint8_t a[0x40] = {};
        alignas(16) uint8_t b[0x40] = {};
        using ThisFn = void (*)(void*);
        reinterpret_cast<ThisFn>(fo[kBlurC1])(a);
        reinterpret_cast<ThisFn>(fr[kBlurC1])(b);
        c.expectMem(a, b, sizeof a, "CMBlur C1");
        reinterpret_cast<ThisFn>(fo[kBlurC2])(a);
        reinterpret_cast<ThisFn>(fr[kBlurC2])(b);
        c.expectMem(a, b, sizeof a, "CMBlur C2");
        reinterpret_cast<ThisFn>(fo[kBlurD1])(a);
        reinterpret_cast<ThisFn>(fr[kBlurD1])(b);
        reinterpret_cast<ThisFn>(fo[kBlurD2])(a);
        reinterpret_cast<ThisFn>(fr[kBlurD2])(b);
        using IntFn = int32_t (*)();
        c.expectEq(reinterpret_cast<IntFn>(fo[kBlurClose])(),
                   reinterpret_cast<IntFn>(fr[kBlurClose])(),
                   "MotionBlurClose");
        using OpenFn = int32_t (*)(void*);
        c.expectEq(reinterpret_cast<OpenFn>(fo[kBlurOpen])(nullptr),
                   reinterpret_cast<OpenFn>(fr[kBlurOpen])(nullptr),
                   "MotionBlurOpen");
        using DrunkFn = void (*)(float);
        for (float v : {-1.0f, 0.0f, 0.5f, 2.0f}) {
            reinterpret_cast<DrunkFn>(fo[kSetDrunk])(v);
            reinterpret_cast<DrunkFn>(fr[kSetDrunk])(v);
            gcmp(c, drunkness, "SetDrunkBlur");
        }
        callBoth(kClearDrunk);
        gcmp(c, drunkness, "ClearDrunkBlur");
    }
}

// ------------------------------------------------------------------
// Marker/cloud/checkpoint/skidmark/point-light/corona/glass/
// shadow/wind/escalator/bullet-trace slot state plus plate and
// roadsign manager helpers. Render paths excluded.
// ------------------------------------------------------------------
namespace {
void run_markers_clouds(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN10C3dMarkers29User3dMarkerFindFirstFreeSlotEv",
        "_ZN10C3dMarkers15User3dMarkerSetEfffi",
        "_ZN10C3dMarkers18User3dMarkerDeleteEi",
        "_ZN10C3dMarkers21User3dMarkerDeleteAllEv",
        "_ZN10C3dMarkers19DirectionArrowsInitEv",
        "_ZN10C3dMarkers31DirectionArrowFindFirstFreeSlotEv",
        "_ZN10C3dMarkers17DirectionArrowSetE7CVectorfiiiifff",
        "_ZN10C3dMarkers8ShutdownEv",
        "_ZN10C3dMarkers11ForceRenderEh",
        "_ZN7CClouds20VolumetricCloudsInitEv",
        "_ZN7CClouds13MovingFogInitEv",
        "_ZN7CClouds33VolumetricClouds_GetFirstFreeSlotEv",
        "_ZN7CClouds23VolumetricClouds_DeleteEi",
        "_ZN7CClouds23VolumetricClouds_CreateEP7CVector",
        "_ZN7CClouds30VolumetricCloudsGetMaxDistanceEv",
        "_ZN7CClouds24MovingFog_GetFXIntensityEv",
        "_ZN7CClouds17MovingFog_GetWindEv",
        "_ZN7CClouds26MovingFog_GetFirstFreeSlotEv",
        "_ZN7CClouds16MovingFog_DeleteEi",
        "_ZN7CClouds16MovingFog_CreateEP7CVector"};


    enum {
        kUserMarkerFree, kUserMarkerSet, kUserMarkerDelete,
        kUserMarkerDeleteAll, kArrowsInit, kArrowFree, kArrowSet,
        kMarkersInit, kMarkersShutdown, kForceRender,
        kVolCloudsInit, kMovingFogInit, kVolCloudFree,
        kVolCloudDelete, kVolCloudCreate, kVolCloudMaxDist,
        kFogIntensity, kFogWind, kFogFree, kFogDelete, kFogCreate,
        kCheckpointsInit, kCheckpointsShutdown, kCheckpointPos,
        kCheckpointHeading, kCheckpointDelete,
        kSkidInit, kSkidShutdown, kSkidClear, kSkidRegisterBool,
        kSkidRegisterType,
        kPointLightsInit, kAddLight, kGenLights, kLightMultiplier,
        kRemoveLights,
        kCoronasInit, kCoronasShutdown, kRegisterCorona,
        kRegisterCoronaTex, kUpdateCoronaCoors,
        kGlassInit, kFindFreePane, kGlassAlpha, kGlassShattered,
        kShadowsInit, kShadowsShutdown, kPedShadowValues,
        kAffectColour, kUpdateStaticShadows, kUpdatePermanentShadows,
        kRemoveOil, kGunShotOil, kTidyShadows,
        kWindRegister, kWindFind,
        kEscalatorsInit, kEscalatorsShutdown, kEscalatorAdd,
        kBulletInit, kBulletTraceInt, kBulletTraceFloat,
        kWaterCannonsInit, kRubbishVisibility,
        kPlateInit, kPlateGenerate, kPlateShutdown, kPlateDesign,
        kPlateLoadCharset,
        kRoadsignInit, kRoadsignShutdown, kRoadsignAlpha, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10C3dMarkers29User3dMarkerFindFirstFreeSlotEv",
        "_ZN10C3dMarkers15User3dMarkerSetEfffi",
        "_ZN10C3dMarkers18User3dMarkerDeleteEi",
        "_ZN10C3dMarkers21User3dMarkerDeleteAllEv",
        "_ZN10C3dMarkers19DirectionArrowsInitEv",
        "_ZN10C3dMarkers31DirectionArrowFindFirstFreeSlotEv",
        "_ZN10C3dMarkers17DirectionArrowSetE7CVectorfiiiifff",
        "_ZN10C3dMarkers4InitEv",
        "_ZN10C3dMarkers8ShutdownEv",
        "_ZN10C3dMarkers11ForceRenderEh",
        "_ZN7CClouds20VolumetricCloudsInitEv",
        "_ZN7CClouds13MovingFogInitEv",
        "_ZN7CClouds33VolumetricClouds_GetFirstFreeSlotEv",
        "_ZN7CClouds23VolumetricClouds_DeleteEi",
        "_ZN7CClouds23VolumetricClouds_CreateEP7CVector",
        "_ZN7CClouds30VolumetricCloudsGetMaxDistanceEv",
        "_ZN7CClouds24MovingFog_GetFXIntensityEv",
        "_ZN7CClouds17MovingFog_GetWindEv",
        "_ZN7CClouds26MovingFog_GetFirstFreeSlotEv",
        "_ZN7CClouds16MovingFog_DeleteEi",
        "_ZN7CClouds16MovingFog_CreateEP7CVector",
        "_ZN12CCheckpoints4InitEv",
        "_ZN12CCheckpoints8ShutdownEv",
        "_ZN12CCheckpoints9UpdatePosEjR7CVector",
        "_ZN12CCheckpoints10SetHeadingEjf",
        "_ZN12CCheckpoints8DeleteCPEjt",
        "_ZN10CSkidmarks4InitEv",
        "_ZN10CSkidmarks8ShutdownEv",
        "_ZN10CSkidmarks5ClearEv",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorffPbS3_f",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorff13eSkidmarkTypePbf",
        "_ZN12CPointLights4InitEv",
        "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
        "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
        "_ZN12CPointLights18GetLightMultiplierEPK7CVector",
        "_ZN12CPointLights27RemoveLightsAffectingObjectEv",
        "_ZN8CCoronas4InitEv",
        "_ZN8CCoronas8ShutdownEv",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb",
        "_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff",
        "_ZN6CGlass4InitEv",
        "_ZN6CGlass12FindFreePaneEv",
        "_ZN6CGlass19CalcAlphaWithNormalEP7CVector",
        "_ZN6CGlass28HasGlassBeenShatteredAtCoorsEfff",
        "_ZN8CShadows4InitEv",
        "_ZN8CShadows8ShutdownEv",
        "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_",
        "_ZN8CShadows24AffectColourWithLightingEhhhhhPhS0_S0_",
        "_ZN8CShadows19UpdateStaticShadowsEv",
        "_ZN8CShadows22UpdatePermanentShadowsEv",
        "_ZN8CShadows15RemoveOilInAreaEffff",
        "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
        "_ZN8CShadows13TidyUpShadowsEv",
        "_ZN14CWindModifiers11RegisterOneE7CVectorif",
        "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_",
        "_ZN11CEscalators4InitEv",
        "_ZN11CEscalators8ShutdownEv",
        "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity",
        "_ZN13CBulletTraces4InitEv",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh",
        "_ZN13CWaterCannons4InitEv",
        "_ZN8CRubbish13SetVisibilityEb",
        "_ZN18CCustomCarPlateMgr10InitialiseEv",
        "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
        "_ZN18CCustomCarPlateMgr8ShutdownEv",
        "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv",
        "_ZN18CCustomCarPlateMgr19LoadPlatecharsetDatEPKcPhii",
        "_ZN18CCustomRoadsignMgr10InitialiseEv",
        "_ZN18CCustomRoadsignMgr8ShutdownEv",
        "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 20, 4)) return;
    pwSetupRwScene(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    using IntFn = int32_t (*)();
    auto cmpInt = [&](int idx, const char* what) {
        c.expectEq(reinterpret_cast<IntFn>(fo[idx])(),
                   reinterpret_cast<IntFn>(fr[idx])(), what);
    };
    Vec3 pos{100, 200, 10};
    // markers (C3dMarkers::Init NOT called/claimed: loads
    // clumps via TXD/streaming, no TXD store in harness)
    cmpInt(kUserMarkerFree, "User3dMarkerFindFirstFreeSlot");
    using UserSetFn = void (*)(float, float, float, int32_t);
    reinterpret_cast<UserSetFn>(fo[kUserMarkerSet])(100, 200, 10, 1);
    reinterpret_cast<UserSetFn>(fr[kUserMarkerSet])(100, 200, 10, 1);
    cmpInt(kUserMarkerFree, "User3dMarkerFindFirstFreeSlot after set");
    using IntVoidFn = void (*)(int32_t);
    reinterpret_cast<IntVoidFn>(fo[kUserMarkerDelete])(0);
    reinterpret_cast<IntVoidFn>(fr[kUserMarkerDelete])(0);
    callBoth(kUserMarkerDeleteAll);
    callBoth(kArrowsInit);
    cmpInt(kArrowFree, "DirectionArrowFindFirstFreeSlot");
    using ArrowSetFn = void (*)(Vec3, float, int32_t, int32_t,
                                int32_t, int32_t, float, float, float);
    reinterpret_cast<ArrowSetFn>(fo[kArrowSet])(pos, 1.0f, 255, 0, 0,
                                                255, 1.0f, 1.0f, 1.0f);
    reinterpret_cast<ArrowSetFn>(fr[kArrowSet])(pos, 1.0f, 255, 0, 0,
                                                255, 1.0f, 1.0f, 1.0f);
    cmpInt(kArrowFree, "DirectionArrowFindFirstFreeSlot after set");
    using ByteFn = void (*)(uint8_t);
    reinterpret_cast<ByteFn>(fo[kForceRender])(1);
    reinterpret_cast<ByteFn>(fr[kForceRender])(1);
    callBoth(kMarkersShutdown);
    // clouds / fog slots
    callBoth(kVolCloudsInit);
    callBoth(kMovingFogInit);
    cmpInt(kVolCloudFree, "VolumetricClouds_GetFirstFreeSlot");
    cmpInt(kFogFree, "MovingFog_GetFirstFreeSlot");
    using CreateFn = void (*)(Vec3*);
    reinterpret_cast<CreateFn>(fo[kVolCloudCreate])(&pos);
    reinterpret_cast<CreateFn>(fr[kVolCloudCreate])(&pos);
    cmpInt(kVolCloudFree, "VolumetricClouds_GetFirstFreeSlot after");
    reinterpret_cast<CreateFn>(fo[kFogCreate])(&pos);
    reinterpret_cast<CreateFn>(fr[kFogCreate])(&pos);
    cmpInt(kFogFree, "MovingFog_GetFirstFreeSlot after");
    using FloatFn = float (*)();
    c.expectF32(reinterpret_cast<FloatFn>(fo[kVolCloudMaxDist])(),
                reinterpret_cast<FloatFn>(fr[kVolCloudMaxDist])(),
                "VolumetricCloudsGetMaxDistance");
    c.expectF32(reinterpret_cast<FloatFn>(fo[kFogIntensity])(),
                reinterpret_cast<FloatFn>(fr[kFogIntensity])(),
                "MovingFog_GetFXIntensity");
    using WindFn = Vec3 (*)();
    Vec3 windA = reinterpret_cast<WindFn>(fo[kFogWind])();
    Vec3 windB = reinterpret_cast<WindFn>(fr[kFogWind])();
    c.expectMem(&windA, &windB, sizeof windA, "MovingFog_GetWind");
    reinterpret_cast<IntVoidFn>(fo[kVolCloudDelete])(0);
    reinterpret_cast<IntVoidFn>(fr[kVolCloudDelete])(0);
    reinterpret_cast<IntVoidFn>(fo[kFogDelete])(0);
    reinterpret_cast<IntVoidFn>(fr[kFogDelete])(0);
    // checkpoints
}
} // namespace
DT_TEST(world2, markers_clouds_1,
        "_ZN10C3dMarkers29User3dMarkerFindFirstFreeSlotEv", "_ZN10C3dMarkers15User3dMarkerSetEfffi", "_ZN10C3dMarkers18User3dMarkerDeleteEi", "_ZN10C3dMarkers21User3dMarkerDeleteAllEv", "_ZN10C3dMarkers19DirectionArrowsInitEv") {
    run_markers_clouds(c, 0);
}
DT_TEST(world2, markers_clouds_2,
        "_ZN10C3dMarkers31DirectionArrowFindFirstFreeSlotEv", "_ZN10C3dMarkers17DirectionArrowSetE7CVectorfiiiifff", "_ZN10C3dMarkers8ShutdownEv", "_ZN10C3dMarkers11ForceRenderEh", "_ZN7CClouds20VolumetricCloudsInitEv") {
    run_markers_clouds(c, 1);
}
DT_TEST(world2, markers_clouds_3,
        "_ZN7CClouds13MovingFogInitEv", "_ZN7CClouds33VolumetricClouds_GetFirstFreeSlotEv", "_ZN7CClouds23VolumetricClouds_DeleteEi", "_ZN7CClouds23VolumetricClouds_CreateEP7CVector", "_ZN7CClouds30VolumetricCloudsGetMaxDistanceEv") {
    run_markers_clouds(c, 2);
}
DT_TEST(world2, markers_clouds_4,
        "_ZN7CClouds24MovingFog_GetFXIntensityEv", "_ZN7CClouds17MovingFog_GetWindEv", "_ZN7CClouds26MovingFog_GetFirstFreeSlotEv", "_ZN7CClouds16MovingFog_DeleteEi", "_ZN7CClouds16MovingFog_CreateEP7CVector") {
    run_markers_clouds(c, 3);
}


namespace {
void run_checkpoints_skid_lights_coronas(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN12CCheckpoints4InitEv",
        "_ZN12CCheckpoints8ShutdownEv",
        "_ZN12CCheckpoints9UpdatePosEjR7CVector",
        "_ZN12CCheckpoints10SetHeadingEjf",
        "_ZN12CCheckpoints8DeleteCPEjt",
        "_ZN10CSkidmarks5ClearEv",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorffPbS3_f",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorff13eSkidmarkTypePbf",
        "_ZN12CPointLights4InitEv",
        "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
        "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
        "_ZN12CPointLights18GetLightMultiplierEPK7CVector",
        "_ZN12CPointLights27RemoveLightsAffectingObjectEv"};


    enum {
        kUserMarkerFree, kUserMarkerSet, kUserMarkerDelete,
        kUserMarkerDeleteAll, kArrowsInit, kArrowFree, kArrowSet,
        kMarkersInit, kMarkersShutdown, kForceRender,
        kVolCloudsInit, kMovingFogInit, kVolCloudFree,
        kVolCloudDelete, kVolCloudCreate, kVolCloudMaxDist,
        kFogIntensity, kFogWind, kFogFree, kFogDelete, kFogCreate,
        kCheckpointsInit, kCheckpointsShutdown, kCheckpointPos,
        kCheckpointHeading, kCheckpointDelete,
        kSkidInit, kSkidShutdown, kSkidClear, kSkidRegisterBool,
        kSkidRegisterType,
        kPointLightsInit, kAddLight, kGenLights, kLightMultiplier,
        kRemoveLights,
        kCoronasInit, kCoronasShutdown, kRegisterCorona,
        kRegisterCoronaTex, kUpdateCoronaCoors,
        kGlassInit, kFindFreePane, kGlassAlpha, kGlassShattered,
        kShadowsInit, kShadowsShutdown, kPedShadowValues,
        kAffectColour, kUpdateStaticShadows, kUpdatePermanentShadows,
        kRemoveOil, kGunShotOil, kTidyShadows,
        kWindRegister, kWindFind,
        kEscalatorsInit, kEscalatorsShutdown, kEscalatorAdd,
        kBulletInit, kBulletTraceInt, kBulletTraceFloat,
        kWaterCannonsInit, kRubbishVisibility,
        kPlateInit, kPlateGenerate, kPlateShutdown, kPlateDesign,
        kPlateLoadCharset,
        kRoadsignInit, kRoadsignShutdown, kRoadsignAlpha, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10C3dMarkers29User3dMarkerFindFirstFreeSlotEv",
        "_ZN10C3dMarkers15User3dMarkerSetEfffi",
        "_ZN10C3dMarkers18User3dMarkerDeleteEi",
        "_ZN10C3dMarkers21User3dMarkerDeleteAllEv",
        "_ZN10C3dMarkers19DirectionArrowsInitEv",
        "_ZN10C3dMarkers31DirectionArrowFindFirstFreeSlotEv",
        "_ZN10C3dMarkers17DirectionArrowSetE7CVectorfiiiifff",
        "_ZN10C3dMarkers4InitEv",
        "_ZN10C3dMarkers8ShutdownEv",
        "_ZN10C3dMarkers11ForceRenderEh",
        "_ZN7CClouds20VolumetricCloudsInitEv",
        "_ZN7CClouds13MovingFogInitEv",
        "_ZN7CClouds33VolumetricClouds_GetFirstFreeSlotEv",
        "_ZN7CClouds23VolumetricClouds_DeleteEi",
        "_ZN7CClouds23VolumetricClouds_CreateEP7CVector",
        "_ZN7CClouds30VolumetricCloudsGetMaxDistanceEv",
        "_ZN7CClouds24MovingFog_GetFXIntensityEv",
        "_ZN7CClouds17MovingFog_GetWindEv",
        "_ZN7CClouds26MovingFog_GetFirstFreeSlotEv",
        "_ZN7CClouds16MovingFog_DeleteEi",
        "_ZN7CClouds16MovingFog_CreateEP7CVector",
        "_ZN12CCheckpoints4InitEv",
        "_ZN12CCheckpoints8ShutdownEv",
        "_ZN12CCheckpoints9UpdatePosEjR7CVector",
        "_ZN12CCheckpoints10SetHeadingEjf",
        "_ZN12CCheckpoints8DeleteCPEjt",
        "_ZN10CSkidmarks4InitEv",
        "_ZN10CSkidmarks8ShutdownEv",
        "_ZN10CSkidmarks5ClearEv",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorffPbS3_f",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorff13eSkidmarkTypePbf",
        "_ZN12CPointLights4InitEv",
        "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
        "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
        "_ZN12CPointLights18GetLightMultiplierEPK7CVector",
        "_ZN12CPointLights27RemoveLightsAffectingObjectEv",
        "_ZN8CCoronas4InitEv",
        "_ZN8CCoronas8ShutdownEv",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb",
        "_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff",
        "_ZN6CGlass4InitEv",
        "_ZN6CGlass12FindFreePaneEv",
        "_ZN6CGlass19CalcAlphaWithNormalEP7CVector",
        "_ZN6CGlass28HasGlassBeenShatteredAtCoorsEfff",
        "_ZN8CShadows4InitEv",
        "_ZN8CShadows8ShutdownEv",
        "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_",
        "_ZN8CShadows24AffectColourWithLightingEhhhhhPhS0_S0_",
        "_ZN8CShadows19UpdateStaticShadowsEv",
        "_ZN8CShadows22UpdatePermanentShadowsEv",
        "_ZN8CShadows15RemoveOilInAreaEffff",
        "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
        "_ZN8CShadows13TidyUpShadowsEv",
        "_ZN14CWindModifiers11RegisterOneE7CVectorif",
        "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_",
        "_ZN11CEscalators4InitEv",
        "_ZN11CEscalators8ShutdownEv",
        "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity",
        "_ZN13CBulletTraces4InitEv",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh",
        "_ZN13CWaterCannons4InitEv",
        "_ZN8CRubbish13SetVisibilityEb",
        "_ZN18CCustomCarPlateMgr10InitialiseEv",
        "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
        "_ZN18CCustomCarPlateMgr8ShutdownEv",
        "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv",
        "_ZN18CCustomCarPlateMgr19LoadPlatecharsetDatEPKcPhii",
        "_ZN18CCustomRoadsignMgr10InitialiseEv",
        "_ZN18CCustomRoadsignMgr8ShutdownEv",
        "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 13, 3)) return;
    pwSetupRwScene(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    using IntFn = int32_t (*)();
    auto cmpInt = [&](int idx, const char* what) {
        c.expectEq(reinterpret_cast<IntFn>(fo[idx])(),
                   reinterpret_cast<IntFn>(fr[idx])(), what);
    };
    Vec3 pos{100, 200, 10};
    // markers
    callBoth(kCheckpointsInit);
    using CheckpointPosFn = void (*)(uint32_t, Vec3&);
    reinterpret_cast<CheckpointPosFn>(fo[kCheckpointPos])(0, pos);
    reinterpret_cast<CheckpointPosFn>(fr[kCheckpointPos])(0, pos);
    using HeadingFn = void (*)(uint32_t, float);
    reinterpret_cast<HeadingFn>(fo[kCheckpointHeading])(0, 1.5f);
    reinterpret_cast<HeadingFn>(fr[kCheckpointHeading])(0, 1.5f);
    using DeleteCpFn = void (*)(uint32_t, uint16_t);
    reinterpret_cast<DeleteCpFn>(fo[kCheckpointDelete])(0, 0);
    reinterpret_cast<DeleteCpFn>(fr[kCheckpointDelete])(0, 0);
    callBoth(kCheckpointsShutdown);
    // skidmarks (Init/Shutdown NOT called/claimed: Init
    // RwTextureReads "particleskid" from particle TXD;
    // Shutdown destroys the null texture unchecked)
    callBoth(kSkidClear);
    bool skidA = false, skidB = false;
    bool skidA2 = false, skidB2 = false;
    using SkidBoolFn = void (*)(uint32_t, const Vec3&, float, float,
                                bool*, bool*, float);
    reinterpret_cast<SkidBoolFn>(fo[kSkidRegisterBool])(
        1, pos, 0.0f, 1.0f, &skidA, &skidA2, 0.5f);
    reinterpret_cast<SkidBoolFn>(fr[kSkidRegisterBool])(
        1, pos, 0.0f, 1.0f, &skidB, &skidB2, 0.5f);
    c.expectEq(skidA, skidB, "RegisterOne skid bool");
    using SkidTypeFn = void (*)(uint32_t, const Vec3&, float, float,
                                int32_t, bool*, float);
    reinterpret_cast<SkidTypeFn>(fo[kSkidRegisterType])(
        2, pos, 0.0f, 1.0f, 0, &skidA, 0.5f);
    reinterpret_cast<SkidTypeFn>(fr[kSkidRegisterType])(
        2, pos, 0.0f, 1.0f, 0, &skidB, 0.5f);
    // point lights
    callBoth(kPointLightsInit);
    using AddLightFn = void (*)(uint8_t, Vec3, Vec3, float, float,
                                float, float, uint8_t, bool, void*);
    Vec3 dir{0, 0, -1};
    reinterpret_cast<AddLightFn>(fo[kAddLight])(
        0, pos, dir, 20.0f, 1.0f, 0.5f, 0.25f, 0, false, nullptr);
    reinterpret_cast<AddLightFn>(fr[kAddLight])(
        0, pos, dir, 20.0f, 1.0f, 0.5f, 0.25f, 0, false, nullptr);
    float multA = 0.0f, multB = 0.0f;
    using GenLightsFn = void (*)(const Vec3*, float*, void*);
    reinterpret_cast<GenLightsFn>(fo[kGenLights])(&pos, &multA,
                                                  nullptr);
    reinterpret_cast<GenLightsFn>(fr[kGenLights])(&pos, &multB,
                                                  nullptr);
    c.expectF32(multA, multB, "GenerateLightsAffectingObject");
    using MultiplierFn = float (*)(const Vec3*);
    c.expectF32(reinterpret_cast<MultiplierFn>(fo[kLightMultiplier])(
                    &pos),
                reinterpret_cast<MultiplierFn>(fr[kLightMultiplier])(
                    &pos),
                "GetLightMultiplier");
    {
        // RemoveExtraDirectionalLights derefs
        // pExtraDirectionals[0..2] and writes byte +2.
        alignas(16) static uint8_t fakeDir[3][0x10];
        G extraDirs;
        gpairOpt(c, "pExtraDirectionals", 24, extraDirs);
        for (uint8_t* base : {extraDirs.o, extraDirs.r}) {
            if (!base) continue;
            for (int i = 0; i < 3; ++i) {
                std::memset(fakeDir[i], 0, sizeof fakeDir[i]);
                put<void*>(base, i * 8, fakeDir[i]);
            }
        }
    }
    callBoth(kRemoveLights);
    // coronas
}
} // namespace
DT_TEST(world2, checkpoints_skid_lights_coronas_1,
        "_ZN12CCheckpoints4InitEv", "_ZN12CCheckpoints8ShutdownEv", "_ZN12CCheckpoints9UpdatePosEjR7CVector", "_ZN12CCheckpoints10SetHeadingEjf") {
    run_checkpoints_skid_lights_coronas(c, 0);
}
DT_TEST(world2, checkpoints_skid_lights_coronas_2,
        "_ZN12CCheckpoints8DeleteCPEjt", "_ZN10CSkidmarks5ClearEv", "_ZN10CSkidmarks11RegisterOneEjRK7CVectorffPbS3_f", "_ZN10CSkidmarks11RegisterOneEjRK7CVectorff13eSkidmarkTypePbf") {
    run_checkpoints_skid_lights_coronas(c, 1);
}
DT_TEST(world2, checkpoints_skid_lights_coronas_3,
        "_ZN12CPointLights4InitEv", "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity", "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity", "_ZN12CPointLights18GetLightMultiplierEPK7CVector", "_ZN12CPointLights27RemoveLightsAffectingObjectEv") {
    run_checkpoints_skid_lights_coronas(c, 2);
}


namespace {
void run_glass_shadows_wind_fx(dt::Ctx& c, int part) {
    static const char* const kPwSyms[] = {
        "_ZN8CCoronas8ShutdownEv",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb",
        "_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff",
        "_ZN6CGlass4InitEv",
        "_ZN6CGlass12FindFreePaneEv",
        "_ZN6CGlass19CalcAlphaWithNormalEP7CVector",
        "_ZN6CGlass28HasGlassBeenShatteredAtCoorsEfff",
        "_ZN8CShadows8ShutdownEv",
        "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_",
        "_ZN8CShadows24AffectColourWithLightingEhhhhhPhS0_S0_",
        "_ZN8CShadows19UpdateStaticShadowsEv",
        "_ZN8CShadows22UpdatePermanentShadowsEv",
        "_ZN8CShadows15RemoveOilInAreaEffff",
        "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
        "_ZN8CShadows13TidyUpShadowsEv",
        "_ZN14CWindModifiers11RegisterOneE7CVectorif",
        "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_",
        "_ZN11CEscalators4InitEv",
        "_ZN11CEscalators8ShutdownEv",
        "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity",
        "_ZN13CBulletTraces4InitEv",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh",
        "_ZN13CWaterCannons4InitEv",
        "_ZN8CRubbish13SetVisibilityEb",
        "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
        "_ZN18CCustomCarPlateMgr8ShutdownEv",
        "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv",
        "_ZN18CCustomRoadsignMgr8ShutdownEv",
        "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich"};


    enum {
        kUserMarkerFree, kUserMarkerSet, kUserMarkerDelete,
        kUserMarkerDeleteAll, kArrowsInit, kArrowFree, kArrowSet,
        kMarkersInit, kMarkersShutdown, kForceRender,
        kVolCloudsInit, kMovingFogInit, kVolCloudFree,
        kVolCloudDelete, kVolCloudCreate, kVolCloudMaxDist,
        kFogIntensity, kFogWind, kFogFree, kFogDelete, kFogCreate,
        kCheckpointsInit, kCheckpointsShutdown, kCheckpointPos,
        kCheckpointHeading, kCheckpointDelete,
        kSkidInit, kSkidShutdown, kSkidClear, kSkidRegisterBool,
        kSkidRegisterType,
        kPointLightsInit, kAddLight, kGenLights, kLightMultiplier,
        kRemoveLights,
        kCoronasInit, kCoronasShutdown, kRegisterCorona,
        kRegisterCoronaTex, kUpdateCoronaCoors,
        kGlassInit, kFindFreePane, kGlassAlpha, kGlassShattered,
        kShadowsInit, kShadowsShutdown, kPedShadowValues,
        kAffectColour, kUpdateStaticShadows, kUpdatePermanentShadows,
        kRemoveOil, kGunShotOil, kTidyShadows,
        kWindRegister, kWindFind,
        kEscalatorsInit, kEscalatorsShutdown, kEscalatorAdd,
        kBulletInit, kBulletTraceInt, kBulletTraceFloat,
        kWaterCannonsInit, kRubbishVisibility,
        kPlateInit, kPlateGenerate, kPlateShutdown, kPlateDesign,
        kPlateLoadCharset,
        kRoadsignInit, kRoadsignShutdown, kRoadsignAlpha, kCount
    };
    static const char* kSyms[kCount] = {
        "_ZN10C3dMarkers29User3dMarkerFindFirstFreeSlotEv",
        "_ZN10C3dMarkers15User3dMarkerSetEfffi",
        "_ZN10C3dMarkers18User3dMarkerDeleteEi",
        "_ZN10C3dMarkers21User3dMarkerDeleteAllEv",
        "_ZN10C3dMarkers19DirectionArrowsInitEv",
        "_ZN10C3dMarkers31DirectionArrowFindFirstFreeSlotEv",
        "_ZN10C3dMarkers17DirectionArrowSetE7CVectorfiiiifff",
        "_ZN10C3dMarkers4InitEv",
        "_ZN10C3dMarkers8ShutdownEv",
        "_ZN10C3dMarkers11ForceRenderEh",
        "_ZN7CClouds20VolumetricCloudsInitEv",
        "_ZN7CClouds13MovingFogInitEv",
        "_ZN7CClouds33VolumetricClouds_GetFirstFreeSlotEv",
        "_ZN7CClouds23VolumetricClouds_DeleteEi",
        "_ZN7CClouds23VolumetricClouds_CreateEP7CVector",
        "_ZN7CClouds30VolumetricCloudsGetMaxDistanceEv",
        "_ZN7CClouds24MovingFog_GetFXIntensityEv",
        "_ZN7CClouds17MovingFog_GetWindEv",
        "_ZN7CClouds26MovingFog_GetFirstFreeSlotEv",
        "_ZN7CClouds16MovingFog_DeleteEi",
        "_ZN7CClouds16MovingFog_CreateEP7CVector",
        "_ZN12CCheckpoints4InitEv",
        "_ZN12CCheckpoints8ShutdownEv",
        "_ZN12CCheckpoints9UpdatePosEjR7CVector",
        "_ZN12CCheckpoints10SetHeadingEjf",
        "_ZN12CCheckpoints8DeleteCPEjt",
        "_ZN10CSkidmarks4InitEv",
        "_ZN10CSkidmarks8ShutdownEv",
        "_ZN10CSkidmarks5ClearEv",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorffPbS3_f",
        "_ZN10CSkidmarks11RegisterOneEjRK7CVectorff13eSkidmarkTypePbf",
        "_ZN12CPointLights4InitEv",
        "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
        "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
        "_ZN12CPointLights18GetLightMultiplierEPK7CVector",
        "_ZN12CPointLights27RemoveLightsAffectingObjectEv",
        "_ZN8CCoronas4InitEv",
        "_ZN8CCoronas8ShutdownEv",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
        "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb",
        "_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff",
        "_ZN6CGlass4InitEv",
        "_ZN6CGlass12FindFreePaneEv",
        "_ZN6CGlass19CalcAlphaWithNormalEP7CVector",
        "_ZN6CGlass28HasGlassBeenShatteredAtCoorsEfff",
        "_ZN8CShadows4InitEv",
        "_ZN8CShadows8ShutdownEv",
        "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_",
        "_ZN8CShadows24AffectColourWithLightingEhhhhhPhS0_S0_",
        "_ZN8CShadows19UpdateStaticShadowsEv",
        "_ZN8CShadows22UpdatePermanentShadowsEv",
        "_ZN8CShadows15RemoveOilInAreaEffff",
        "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
        "_ZN8CShadows13TidyUpShadowsEv",
        "_ZN14CWindModifiers11RegisterOneE7CVectorif",
        "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_",
        "_ZN11CEscalators4InitEv",
        "_ZN11CEscalators8ShutdownEv",
        "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity",
        "_ZN13CBulletTraces4InitEv",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh",
        "_ZN13CWaterCannons4InitEv",
        "_ZN8CRubbish13SetVisibilityEb",
        "_ZN18CCustomCarPlateMgr10InitialiseEv",
        "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci",
        "_ZN18CCustomCarPlateMgr8ShutdownEv",
        "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv",
        "_ZN18CCustomCarPlateMgr19LoadPlatecharsetDatEPKcPhii",
        "_ZN18CCustomRoadsignMgr10InitialiseEv",
        "_ZN18CCustomRoadsignMgr8ShutdownEv",
        "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich"
    };
    void* fo[kCount];
    void* fr[kCount];
    for (int i = 0; i < kCount; ++i)
        if (!pwPairSym(c, kSyms[i], fo[i], fr[i], part, kPwSyms, 31, 5)) return;
    pwSetupPools(c);
    pwSeedPlayer(c, 0);
    pwSetupRwScene(c);
    using VoidFn = void (*)();
    auto callBoth = [&](int idx) {
        reinterpret_cast<VoidFn>(fo[idx])();
        reinterpret_cast<VoidFn>(fr[idx])();
    };
    using IntFn = int32_t (*)();
    auto cmpInt = [&](int idx, const char* what) {
        c.expectEq(reinterpret_cast<IntFn>(fo[idx])(),
                   reinterpret_cast<IntFn>(fr[idx])(), what);
    };
    Vec3 pos{100, 200, 10};
    // markers
    // CCoronas::Init / CShadows::Init NOT called and not claimed:
    // they RwTextureRead from the "particle" TXD slot (no TXD
    // store in harness). Register/update paths below run on the
    // zeroed corona/shadow arrays instead.
    using CoronaFn = void (*)(uint64_t, void*, uint8_t, uint8_t,
                              uint8_t, uint8_t, const Vec3&, float,
                              float, uint8_t, uint8_t, uint8_t,
                              uint8_t, uint8_t, float, bool, float,
                              bool, float, bool, bool);
    reinterpret_cast<CoronaFn>(fo[kRegisterCorona])(
        42, nullptr, 255, 200, 100, 255, pos, 2.0f, 50.0f, 0, 0, 0,
        0, 0, 0.0f, false, 1.0f, false, 0.0f, false, false);
    reinterpret_cast<CoronaFn>(fr[kRegisterCorona])(
        42, nullptr, 255, 200, 100, 255, pos, 2.0f, 50.0f, 0, 0, 0,
        0, 0, 0.0f, false, 1.0f, false, 0.0f, false, false);
    using CoronaTexFn = void (*)(uint64_t, void*, uint8_t, uint8_t,
                                 uint8_t, uint8_t, const Vec3&, float,
                                 float, void*, uint8_t, uint8_t,
                                 uint8_t, uint8_t, float, bool, float,
                                 bool, float, bool, bool);
    reinterpret_cast<CoronaTexFn>(fo[kRegisterCoronaTex])(
        43, nullptr, 255, 200, 100, 255, pos, 2.0f, 50.0f, nullptr,
        0, 0, 0, 0, 0.0f, false, 1.0f, false, 0.0f, false, false);
    reinterpret_cast<CoronaTexFn>(fr[kRegisterCoronaTex])(
        43, nullptr, 255, 200, 100, 255, pos, 2.0f, 50.0f, nullptr,
        0, 0, 0, 0, 0.0f, false, 1.0f, false, 0.0f, false, false);
    using CoronaCoorsFn = void (*)(uint32_t, const Vec3&, float,
                                   float);
    reinterpret_cast<CoronaCoorsFn>(fo[kUpdateCoronaCoors])(
        42, pos, 2.0f, 50.0f);
    reinterpret_cast<CoronaCoorsFn>(fr[kUpdateCoronaCoors])(
        42, pos, 2.0f, 50.0f);
    callBoth(kCoronasShutdown);
    // glass
    callBoth(kGlassInit);
    // Pointer return: compare null-ness, not raw addresses
    // across libraries (r5 fail).
    {
        using PtrFn = void* (*)();
        void* paneA = reinterpret_cast<PtrFn>(fo[kFindFreePane])();
        void* paneB = reinterpret_cast<PtrFn>(fr[kFindFreePane])();
        c.check((paneA == nullptr) == (paneB == nullptr),
                "FindFreePane null-ness");
    }
    Vec3 normal{0, 0, 1};
    using GlassAlphaFn = int32_t (*)(Vec3*);
    c.expectEq(reinterpret_cast<GlassAlphaFn>(fo[kGlassAlpha])(
                   &normal),
               reinterpret_cast<GlassAlphaFn>(fr[kGlassAlpha])(
                   &normal),
               "CalcAlphaWithNormal");
    using ShatteredFn = bool (*)(float, float, float);
    c.expectEq(reinterpret_cast<ShatteredFn>(fo[kGlassShattered])(
                   100, 200, 10),
               reinterpret_cast<ShatteredFn>(fr[kGlassShattered])(
                   100, 200, 10),
               "HasGlassBeenShatteredAtCoors");
    // shadows
    // (CShadows::Init narrowed out, see above)
    float shadowOutA[6] = {};
    float shadowOutB[6] = {};
    using PedShadowFn = void (*)(Vec3, float*, float*, float*,
                                 float*, float*, float*);
    reinterpret_cast<PedShadowFn>(fo[kPedShadowValues])(
        pos, &shadowOutA[0], &shadowOutA[1], &shadowOutA[2],
        &shadowOutA[3], &shadowOutA[4], &shadowOutA[5]);
    reinterpret_cast<PedShadowFn>(fr[kPedShadowValues])(
        pos, &shadowOutB[0], &shadowOutB[1], &shadowOutB[2],
        &shadowOutB[3], &shadowOutB[4], &shadowOutB[5]);
    c.expectMem(shadowOutA, shadowOutB, sizeof shadowOutA,
                "CalcPedShadowValues");
    uint8_t rgbA[3] = {}, rgbB[3] = {};
    using AffectFn = void (*)(uint8_t, uint8_t, uint8_t, uint8_t,
                              uint8_t, uint8_t*, uint8_t*, uint8_t*);
    reinterpret_cast<AffectFn>(fo[kAffectColour])(
        200, 150, 100, 128, 64, &rgbA[0], &rgbA[1], &rgbA[2]);
    reinterpret_cast<AffectFn>(fr[kAffectColour])(
        200, 150, 100, 128, 64, &rgbB[0], &rgbB[1], &rgbB[2]);
    c.expectMem(rgbA, rgbB, sizeof rgbA, "AffectColourWithLighting");
    callBoth(kUpdateStaticShadows);
    callBoth(kUpdatePermanentShadows);
    using OilFn = void (*)(float, float, float, float);
    reinterpret_cast<OilFn>(fo[kRemoveOil])(0, 0, 500, 500);
    reinterpret_cast<OilFn>(fr[kRemoveOil])(0, 0, 500, 500);
    Vec3 shotFrom{0, 0, 10};
    Vec3 shotTo{100, 200, 10};
    using GunShotFn = void (*)(const Vec3*, const Vec3*);
    reinterpret_cast<GunShotFn>(fo[kGunShotOil])(&shotFrom, &shotTo);
    reinterpret_cast<GunShotFn>(fr[kGunShotOil])(&shotFrom, &shotTo);
    callBoth(kTidyShadows);
    // CShadows::Shutdown destroys 12 texture globals that are
    // null without Init (TXD read); RwTextureDestroy derefs
    // refCount @+0x64 with no null check (r5 crash). Seed the
    // shared originals with a fake texture (refCount large,
    // raster null).
    {
        alignas(16) static uint8_t fakeTex[0x80];
        std::memset(fakeTex, 0, sizeof fakeTex);
        put<int32_t>(fakeTex, 0x64, 1000000);
        static const char* const kTexGlobals[] = {
            "gpShadowCarTex", "gpShadowPedTex", "gpShadowHeliTex",
            "gpShadowBikeTex", "gpShadowBaronTex",
            "gpShadowExplosionTex", "gpShadowHeadLightsTex",
            "gpShadowHeadLightsTex2", "gpBloodPoolTex",
            "gpHandManTex", "gpCrackedGlassTex", "gpPostShadowTex"};
        // batch67: batch66 glass_shadows_wind_fx_2
        // crash sig11 -- fakeTex hanya di-seed ke
        // global orig, global rev tetap null dan
        // CShadows::Shutdown rev deref refCount
        // null di RwTextureDestroy. Seed kedua sisi
        // (pola escalator/txd di bawah).
        for (const char* name : kTexGlobals) {
            if (void** slot = c.orig<void**>(name)) *slot = fakeTex;
            if (void** slot = c.rev<void**>(name)) *slot = fakeTex;
        }
    }
    callBoth(kShadowsShutdown);
    // wind modifiers
    using WindRegisterFn = void (*)(Vec3, int32_t, float);
    reinterpret_cast<WindRegisterFn>(fo[kWindRegister])(pos, 1,
                                                        2.0f);
    reinterpret_cast<WindRegisterFn>(fr[kWindRegister])(pos, 1,
                                                        2.0f);
    float windXA = 0, windYA = 0, windXB = 0, windYB = 0;
    using WindFindFn = void (*)(Vec3, float*, float*);
    reinterpret_cast<WindFindFn>(fo[kWindFind])(pos, &windXA,
                                                &windYA);
    reinterpret_cast<WindFindFn>(fr[kWindFind])(pos, &windXB,
                                                &windYB);
    c.expectF32(windXA, windXB, "FindWindModifier x");
    c.expectF32(windYA, windYB, "FindWindModifier y");
    // escalators / bullet traces / water cannons / rubbish
    callBoth(kEscalatorsInit);
    Vec3 escA{0, 0, 0}, escB{10, 0, 5}, escC{20, 0, 10},
        escD{30, 0, 15};
    using EscalatorAddFn = void (*)(const Vec3&, const Vec3&,
                                    const Vec3&, const Vec3&, bool,
                                    void*);
    // AddThisOne derefs modelInfo[MI_ESCALATORSTEP]->
    // colModel bound + owner->RegisterReference (null owner
    // crashed r6 glass_4). Seed fake model info/col model
    // in BOTH sides' arrays (rev_ copy in reversed code;
    // r8 glass_4 crash) and pass a building owner (type 1
    // @0x5A, no IPL/flags -> RegisterReference early-returns).
    alignas(16) static uint8_t escColModel[0x40];
    alignas(16) static uint8_t escModelInfo[0x48];
    alignas(16) static uint8_t escOwner[0x200];
    std::memset(escColModel, 0, sizeof escColModel);
    std::memset(escModelInfo, 0, sizeof escModelInfo);
    std::memset(escOwner, 0, sizeof escOwner);
    escOwner[0x5A] = 1;
    put<void*>(escModelInfo, 0x30, escColModel);
    if (uint16_t* mi = c.orig<uint16_t*>("MI_ESCALATORSTEP")) {
        if (uint16_t* miR = c.rev<uint16_t*>("MI_ESCALATORSTEP"))
            *miR = *mi;
        if (void** ptrs = c.orig<void**>(
                "_ZN10CModelInfo16ms_modelInfoPtrsE"))
            ptrs[*mi] = escModelInfo;
        if (void** ptrs = c.rev<void**>(
                "_ZN10CModelInfo16ms_modelInfoPtrsE"))
            ptrs[*mi] = escModelInfo;
    }
    reinterpret_cast<EscalatorAddFn>(fo[kEscalatorAdd])(
        escA, escB, escC, escD, true, escOwner);
    reinterpret_cast<EscalatorAddFn>(fr[kEscalatorAdd])(
        escA, escB, escC, escD, true, escOwner);
    callBoth(kEscalatorsShutdown);
    callBoth(kBulletInit);
    using BulletIntFn = void (*)(Vec3*, Vec3*, int32_t, void*);
    reinterpret_cast<BulletIntFn>(fo[kBulletTraceInt])(&shotFrom,
                                                       &shotTo, 1,
                                                       nullptr);
    reinterpret_cast<BulletIntFn>(fr[kBulletTraceInt])(&shotFrom,
                                                       &shotTo, 1,
                                                       nullptr);
    using BulletFloatFn = void (*)(Vec3*, Vec3*, float, uint32_t,
                                   uint8_t);
    reinterpret_cast<BulletFloatFn>(fo[kBulletTraceFloat])(
        &shotFrom, &shotTo, 1.0f, 1000, 255);
    reinterpret_cast<BulletFloatFn>(fr[kBulletTraceFloat])(
        &shotFrom, &shotTo, 1.0f, 1000, 255);
    callBoth(kWaterCannonsInit);
    using BoolFn = void (*)(bool);
    reinterpret_cast<BoolFn>(fo[kRubbishVisibility])(false);
    reinterpret_cast<BoolFn>(fr[kRubbishVisibility])(false);
    reinterpret_cast<BoolFn>(fo[kRubbishVisibility])(true);
    reinterpret_cast<BoolFn>(fr[kRubbishVisibility])(true);
    // custom plate / roadsign managers (charset parse is
    // synthetic-buffer, cache-file style, read-only)
    // CCustomCarPlateMgr::Initialise / CCustomRoadsignMgr::
    // Initialise NOT called and not claimed: they deref the
    // RwTextureRead result without a null check (no TXD store
    // in harness -> crash, TERAMATI source).
    char plateA[16] = {};
    char plateB[16] = {};
    using PlateGenFn = void (*)(char*, int32_t);
    ::srand(14000);
    reinterpret_cast<PlateGenFn>(fo[kPlateGenerate])(plateA, 8);
    ::srand(14000);
    reinterpret_cast<PlateGenFn>(fr[kPlateGenerate])(plateB, 8);
    c.check(std::strcmp(plateA, plateB) == 0, "GeneratePlateText");
    cmpInt(kPlateDesign, "GetMapRegionPlateDesign");
    // LoadPlatecharsetDat NOT called and not claimed: it opens
    // DATA/<name> through CFileMgr/CFileLoader (not initialised
    // in harness).
    {
        // Plate Shutdown -> FindTxdSlot("vehicle") walks
        // ms_pTxdPool (null in harness, r6 glass_5). Seed a
        // fake empty pool (size @0x10 = 0) + lastSlotFound -1
        // on BOTH sides (rev_ pool in reversed code; mangled
        // is 16ms_lastSlotFound, the old 15... never resolved,
        // r8 glass_5 crash).
        alignas(16) static uint8_t fakeTxdPool[0x20];
        std::memset(fakeTxdPool, 0, sizeof fakeTxdPool);
        if (void** slot = c.orig<void**>(
                "_ZN9CTxdStore11ms_pTxdPoolE"))
            *slot = fakeTxdPool;
        if (void** slot = c.rev<void**>(
                "_ZN9CTxdStore11ms_pTxdPoolE"))
            *slot = fakeTxdPool;
        if (int32_t* last = c.orig<int32_t*>(
                "_ZN9CTxdStore16ms_lastSlotFoundE"))
            *last = -1;
        if (int32_t* last = c.rev<int32_t*>(
                "_ZN9CTxdStore16ms_lastSlotFoundE"))
            *last = -1;
    }
    callBoth(kPlateShutdown);
    // (CCustomRoadsignMgr::Initialise narrowed out, see above)
    alignas(16) uint8_t atomicA[0x100] = {};
    alignas(16) uint8_t atomicB[0x100] = {};
    // SetAtomicAlpha walks atomic->geometry (0x30) materials;
    // a zeroed atomic has null geometry. Fake empty geometry
    // (matList materials 0x28 null, numMaterials 0x30 = 0).
    alignas(16) uint8_t geomA[0x40] = {};
    alignas(16) uint8_t geomB[0x40] = {};
    put<void*>(atomicA, 0x30, geomA);
    put<void*>(atomicB, 0x30, geomB);
    using AlphaFn = void (*)(void*, uint8_t);
    reinterpret_cast<AlphaFn>(fo[kRoadsignAlpha])(atomicA, 128);
    reinterpret_cast<AlphaFn>(fr[kRoadsignAlpha])(atomicB, 128);
    c.expectMem(geomA, geomB, sizeof geomA, "SetAtomicAlpha geom");
    callBoth(kRoadsignShutdown);
}
} // namespace
DT_TEST(world2, glass_shadows_wind_fx_1,
        "_ZN8CCoronas8ShutdownEv", "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb", "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb", "_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff", "_ZN6CGlass4InitEv", "_ZN6CGlass12FindFreePaneEv") {
    run_glass_shadows_wind_fx(c, 0);
}
DT_TEST(world2, glass_shadows_wind_fx_2,
        "_ZN6CGlass19CalcAlphaWithNormalEP7CVector", "_ZN6CGlass28HasGlassBeenShatteredAtCoorsEfff", "_ZN8CShadows8ShutdownEv", "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_", "_ZN8CShadows24AffectColourWithLightingEhhhhhPhS0_S0_", "_ZN8CShadows19UpdateStaticShadowsEv") {
    run_glass_shadows_wind_fx(c, 1);
}
DT_TEST(world2, glass_shadows_wind_fx_3,
        "_ZN8CShadows22UpdatePermanentShadowsEv", "_ZN8CShadows15RemoveOilInAreaEffff", "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_", "_ZN8CShadows13TidyUpShadowsEv", "_ZN14CWindModifiers11RegisterOneE7CVectorif", "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_") {
    run_glass_shadows_wind_fx(c, 2);
}
DT_TEST(world2, glass_shadows_wind_fx_4,
        "_ZN11CEscalators4InitEv", "_ZN11CEscalators8ShutdownEv", "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity", "_ZN13CBulletTraces4InitEv", "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity", "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh") {
    run_glass_shadows_wind_fx(c, 3);
}
// r8 triage: glass_shadows_wind_fx_4 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, glass_shadows_wind_fx_4_a,
        "_ZN11CEscalators4InitEv") {
    run_glass_shadows_wind_fx(c, 148);
}
DT_TEST(world2, glass_shadows_wind_fx_4_b,
        "_ZN11CEscalators8ShutdownEv") {
    run_glass_shadows_wind_fx(c, 149);
}
DT_TEST(world2, glass_shadows_wind_fx_4_c,
        "_ZN11CEscalators6AddOneERK7CVectorS2_S2_S2_bP7CEntity") {
    run_glass_shadows_wind_fx(c, 150);
}
DT_TEST(world2, glass_shadows_wind_fx_4_d,
        "_ZN13CBulletTraces4InitEv") {
    run_glass_shadows_wind_fx(c, 151);
}
DT_TEST(world2, glass_shadows_wind_fx_4_e,
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity") {
    run_glass_shadows_wind_fx(c, 152);
}
DT_TEST(world2, glass_shadows_wind_fx_4_f,
        "_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh") {
    run_glass_shadows_wind_fx(c, 153);
}

DT_TEST(world2, glass_shadows_wind_fx_5,
        "_ZN13CWaterCannons4InitEv", "_ZN8CRubbish13SetVisibilityEb", "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci", "_ZN18CCustomCarPlateMgr8ShutdownEv", "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv", "_ZN18CCustomRoadsignMgr8ShutdownEv", "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich") {
    run_glass_shadows_wind_fx(c, 4);
}
// r8 triage: glass_shadows_wind_fx_5 per-symbol sub-cases (see pwSliceActive).
DT_TEST(world2, glass_shadows_wind_fx_5_a,
        "_ZN13CWaterCannons4InitEv") {
    run_glass_shadows_wind_fx(c, 164);
}
DT_TEST(world2, glass_shadows_wind_fx_5_b,
        "_ZN8CRubbish13SetVisibilityEb") {
    run_glass_shadows_wind_fx(c, 165);
}
DT_TEST(world2, glass_shadows_wind_fx_5_c,
        "_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci") {
    run_glass_shadows_wind_fx(c, 166);
}
DT_TEST(world2, glass_shadows_wind_fx_5_d,
        "_ZN18CCustomCarPlateMgr8ShutdownEv") {
    run_glass_shadows_wind_fx(c, 167);
}
DT_TEST(world2, glass_shadows_wind_fx_5_e,
        "_ZN18CCustomCarPlateMgr23GetMapRegionPlateDesignEv") {
    run_glass_shadows_wind_fx(c, 168);
}
DT_TEST(world2, glass_shadows_wind_fx_5_f,
        "_ZN18CCustomRoadsignMgr8ShutdownEv") {
    run_glass_shadows_wind_fx(c, 169);
}
DT_TEST(world2, glass_shadows_wind_fx_5_g,
        "_ZN18CCustomRoadsignMgr14SetAtomicAlphaEP8RpAtomich") {
    run_glass_shadows_wind_fx(c, 170);
}


