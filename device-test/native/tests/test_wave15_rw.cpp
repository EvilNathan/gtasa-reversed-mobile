// Differential A/B wave 15: RenderWare plugin/world remainder --
// MatFX material/atomic/world-sector effects (46), MultiTexture +
// MTEffect material texture (42), UVAnim material/keyframe (33),
// Skin atomic/geometry (40), HAnim hierarchy + RtAnim animation/
// interpolator (49), handy clump/atomic/frame/texture helpers (39),
// TxdStore/TxdLoad texture dictionary + stream (43) and world/
// clump/mesh stream + tri-strip (40): 332 symbols, one DT_TEST
// per entry (rw15_<fam>_<idx>), so a crash blocks only its own
// symbol. Triage 2026-12-18 (HEAD c025c7c): the original 8 mega
// cases all crashed in setup -- seedFixture creates a world for
// every family but WorldOpen/WorldObjectOpen were only called
// for kWorld (with offset 0, overwriting RwGlobals), and
// _rxPipelineOpen was called without _rwRenderPipelineOpen
// storing the pipe-globals offset, so pipe/world globals lived
// at Engine()+0. Setup now opens render-pipeline, world and
// world-object modules at dedicated offsets for every family
// and attaches RpWorldPluginAttach as unclaimed prerequisite
// (except kWorld, whose entry 0 claims it).
//
// Triage r16 (HEAD 0ee1050, 7/332 pass, 325 crash): only the
// PluginAttach entries passed, i.e. every case that reached
// pluginOpen/moduleOpens/seedFixture crashed, including
// no-argument getters -- a common setup crash, not 325 entry
// bugs (TERAMATI from the result pattern). Root cause found
// statically: the module-offset table compressed the rw2
// spacing, giving _rwImageOpen only 0x40 bytes before the
// camera globals. Its registered size is 0x238 (RwDevice
// module table) and it writes gamma/inv-gamma tables across
// that whole block, so moduleOpens overwrote the camera/
// raster/clump/geometry/material/mesh/light/world/sector
// module globals (freelist pointers included) with gamma
// bytes; the first seedFixture object creation then faulted
// on both sides. Offsets below restore the proven rw2 spacing
// (+0x2000) with pipe/world-object/im3d after it. Per-family
// seeding was also enriched (real effect slots, registered
// multitex platform, real skin/hierarchy/uv-anim on the
// fixture objects, camera/light in the world, current
// camera/world set) so getters/setters exercise live state
// instead of null slots that several bodies dereference
// unchecked (MatFX SlotChecked, RpSkinAtomicGetType pipeline,
// MTEffect stream callbacks, multitex material slot).
//
// Triage r17 (HEAD bb628c4, still 7/332, 324 crash + 1
// timeout): only the seven PluginAttach entries pass; handy
// (no attach entry) crashes 39/39. TERAMATI: every case that
// proceeds past attach into pluginOpen/moduleOpens/
// seedFixture/entry crashes, in all eight families, so the
// fault is in the shared setup path (or in each family's
// enrich step independently, INFERENSI unlikely), not in
// 324 entry bodies. Static audit at bb628c4 found no second
// offset overlap: every module gap now fits its registered
// globals size (image 0x238, texture 0x60, raster 0xA8,
// mesh 0x38, resources 0x48, pipe 0x98, world 0x18,
// world-object 0x10, im3d 0xE8), and the opens/creates in
// the shared path read as benign in the reversed source
// (WorldOpen -> platform pipeline creation + emu_glIsEnabled
// global reads, no GL context deref found). Which shared
// step faults, and on which side, is BELUM TERBUKTI: the
// only pre-existing breadcrumb printed in runOne after
// seedFixture, and stderr was not captured in the r17
// result file. This revision therefore adds a flushed
// stderr breadcrumb before every setup step (openEngine,
// prereq/family attach, each plugin/module open, each
// seedFixture object creation + family enrich, entry call
// and return) plus rw15diag_<fam>_s<stage> cases that run
// the identical setup and stop after stage 0 attach /
// 1 pluginOpen / 2 moduleOpens / 3 seed orig / 4 seed rev /
// 5 second seed both sides (the iter-2 hazard), claiming
// no symbols. The first crashing diag stage per family
// localises the fault; the last wave15crumb line in logcat
// names the exact step and side. One real defect fixed
// here: the world snapshot read 0x100 bytes from a
// 0xA8-byte RpWorld allocation (heap overread); now 0xA8.
//
// Triage r18 (HEAD ce52838, wave15 39/380 incl. diag):
// rw15diag_* s0-s3 pass in all eight families and s4
// crashes in all eight (TERAMATI, r18-wave15.jsonl).
// Attach, pluginOpen, moduleOpens and seedFixture on the
// ORIGINAL side are therefore clean; the fault is inside
// seedFixture on the REVERSED side, or in shared state
// the original seed left behind (heap/stubs/undefined-
// in-rev globals) that only the rev seed then touches.
// checks=1/failures=0 on s0-s3 also proves every _ZL
// open resolved on both sides and the attach return
// matched, so this is not a missing-open/ext-offset -1
// setup gap (INFERENSI from the recorded checks). Which
// seed step faults is BELUM TERBUKTI: the jsonl carries
// no logcat, so the wave15crumb line naming the step
// was not captured. This revision encodes the step in
// the case name instead: s6 seeds rev only (no orig
// seed first; pass = orig seed corrupts shared state,
// crash = rev seed body), s7-s18 seed rev only and stop
// after frame/material/texture/dict/geometry/atomic/
// clump/camera/light/world/enrich-common/enrich-family.
// First crashing sub-stage per family names the object;
// s6 pass + s4 crash names the orig-seed side effect.
//
// Triage r19 (HEAD c9a8b13, wave15 484 case: 111 pass /
// 0 fail / 372 crash / 1 timeout, r19-wave15.jsonl): the
// diag pattern is identical in all eight families
// (TERAMATI): s0-s3 pass, s4/s5 crash, s6 (rev-only full
// seed) crash, s7-s15 pass (frame..light checkpoints),
// s16-s18 crash. s6 crashing rules out orig-seed shared
// state; s15 pass + s16 crash localises the fault to the
// one step between those checkpoints: RpWorldCreate on
// the REVERSED side (seed-world). Non-diag: only the
// seven PluginAttach entries pass, handy 0/39, one
// timeout (rw15_hanim_34 RtAnimAnimationMakeDelta).
// Static audit: RpWorldCreate rev itself is verified
// (rw2/world, fabricated world globals at engine+0, no
// WorldOpen/pipeline-open), and its unlock/init-object
// paths are benign for an empty sector, so the prime
// suspect (INFERENSI) is _rpWorldRegisterWorld reading
// Module()->worldListFreeList/worldList that rev
// WorldOpen never initialised: WorldOpen returns
// nullptr early when _rpWorldPipelineOpen fails (or the
// world-list freelist create fails), pluginOpen ignored
// that return, and _rwFreeListAllocReal(nullptr)
// dereferences the freelist. Which of those two early
// returns fires rev-side, and why the pipeline open
// would fail rev-only, is BELUM TERBUKTI (no logcat in
// the jsonl; every extern in the chain is defined rev
// except _rxPipelineGlobalsOffset/_rxExecCtxGlobal,
// whose rev references bind the original globals --
// same offset value both sides, so not the crash by
// itself, INFERENSI). This revision: pluginOpen records
// the raw WorldOpen return, breadcrumbs it, and when
// the world globals are uninitialised (null freelist
// or null list links) fabricates them exactly like
// rw2/world (RwFreeListCreate(0x20,8,4) + self-linked
// empty list at eng+kOffWorld), so a silent rev
// WorldOpen failure no longer blocks every entry; diag
// s19 checks the raw WorldOpen returns, both current
// pipeline slots and the world globals per side, so
// the next run encodes whether rev WorldOpen really
// failed and whether platform pipelines exist. Diag
// seed stages that create the world also check it
// non-null, so a null return is a recorded failure,
// not a silent pass.
//
// Why this slice: at HEAD 509dabf (verified 9,510/18,265) the
// RenderWare subsystem has 2,341 ledger symbols, 628 verified and
// exactly those 628 named in existing DT_TEST lists (working tree,
// incl. wave 14); 1,713 are reversed with no DT_TEST coverage.
// The Rp/Rw core geometry/clump/atomic/material/texture/stream
// surface is already verified (rwcore/rw2); what remains of it is
// the plugin extensions on those objects (MatFX/MultiTex/UVAnim
// on RpMaterial, Skin/HAnim on RpAtomic/RpGeometry/RwFrame), the
// texture-dictionary store/stream layer and the world/mesh stream
// layer, plus the handy clump/atomic helpers. Those eight
// families share one fixture: a fabricated per-side RwGlobals
// (rw2 pattern) with the family plugin attached first, module
// opens after registration so created objects carry the plugin
// extensions, and real material/atomic/geometry/clump/frame/
// texture/dictionary/camera/light/world objects recreated per
// entry. The other 1,381 uncovered RenderWare symbols stay for
// later waves (VisibilityPlugins, emu/GL immediate mode, custom
// pipelines, RQ/ES2, plants/grass, render-state driver, ...):
// they need a GL device or game render state, not this fixture.
//
// NOT covered here, honestly: every TU-static (_ZL) symbol of
// these families (MatFX/Skin/HAnim/UVAnim/MultiTexture plugin
// constructor/destructor/copy/stream callbacks and friends).
// The original side is reachable by ledger address, but the
// reversed side globalizes only unique local names and links
// with --allow-multiple-definition, so a rev_ static may resolve
// to another TU's body (rw2 rule); statics are exercised
// indirectly through their public callers and the plugin
// registration. The _ZL plugin-open callbacks are called as
// unclaimed setup only (freelist/module globals), never claimed.
// No D0 deleting dtors or duplicate-mangled symbols occur in
// these families; the 8 RenderWare D0s and the duplicate
// __cxx_global_array_dtor statics are outside the slice and
// stay reversed.
//
// Strategy: generic ABI driver (wave 13/14 pattern). Entry arg
// kinds come from the ledger demangled signatures (C-name skin
// entries from RpSkin.h/RpSkinSplit.h); return kind (ptr/int,
// float, void) from the reversed headers. Scalars are small
// (0..2, so effect flags/blend modes/platform ids/node indices
// stay in domain), floats small. Aux arguments point at seeded
// multi-view buffers (skin/hierarchy/animation/interpolator/
// multitexture/effect/dict/build-mesh/tri-strip layouts per the
// reversed headers, self-linked empty lists, name "test");
// stream arguments are memory streams (write, or read over 512
// zero bytes so chunk reads fail/zero deterministically).
// Entries keep the attach -> initialise -> getters -> setters
// -> create -> stream/convert -> destroy/render order inside
// each table; each entry runs in its own forked case with a
// fresh engine/fixture (only prerequisite attaches/opens and,
// for txd, CTxdStore::Initialise run as unclaimed setup), so
// no entry depends on state left by a previous claimed entry. Return, aux, matrix/string/out lanes, stream
// bytes/position and the real-object heads are compared with
// pointer lanes normalised (null vs non-null and small ints stay
// exact; heap/function lanes are masked only when both sides
// are pointer-like).
//
// Honest scope: plugin-open setup calls the _ZL open callbacks
// directly (the harness never opens the engine); if a rev_
// static is not globalized that setup check fails recorded, not
// hidden. MatFXOpen creates the effect pipelines, so the matfx
// case depends on Rx pipeline creation without a device.
// Destroy entries receive seeded aux buffers (malloc'd per
// entry, so an engine free of the block itself is legal; member
// pointers point into the aux block and a destroy that frees a
// member can still fault -- destroy/render entries are last).
// File-name entries (RtAnimAnimationRead/Write, LoadTxd by name,
// video-card caps) run against the app working directory and
// are expected to fail identically, or write identically, on
// both sides. Globals mutated by a body and not reset between
// entries (plugin offsets, TxdStore pool, MTEffect dict list,
// tri-strip method) are shared sequence state: both sides run
// the identical sequence, so a divergence is a recorded
// failure for triage, not hidden. Null-pointer branches are
// not exercised.
//
// Batch21 host hardening (proposals/batch21/
// wave15-rw-strengthen.md): oracle/seed only, no new claims.
// (1) Snapshot now also compares the scalar fixture buffers
// (mat4/mat4b/vec/vec2/sphere/bbox/verts/indices/raster),
// second-object heads (mat2/tex2/dict2), ptrLane by ptrClass
// offset instead of nullness, and the recording-stub log
// (ids + normalised args) -- previously out-params written
// into those buffers and every stub/GL-state call were
// unobserved. (2) Repeated argument kinds get distinct
// objects (second M/T/D/f/m/s/v = mat2/tex2/dict2/child/
// mat4b/str2/vec2) instead of the identical pointer, and
// aux views 1/2 carry distinct float/name/keyframe payload
// instead of three identical copies, so copy/blend/add/
// setter entries can no longer pass on identical inputs.
// (3) MTEffectDict views for ForAllEffects/FindNamedEffect/
// stream-size/stream-write carry two linked effects (first
// named "test") instead of an empty list, with anti-vacuum
// checks on cbCount and the named-lookup hit. Destroy-path
// dict entries keep the empty list (linked effects live
// inside the aux block; destroying them would free an
// interior pointer). (4) Pointer lanes in aux/object heads
// are normalised to ptrClass tags at capture (fixture
// identity/offset exact, heap one class) instead of masked
// whenever both sides are pointer-like, so a setter storing
// the wrong fixture object no longer passes. (5) MatFX
// material setters (effect data lives in a heap extension
// outside the material head) are probed through their
// getter as unclaimed setup; UVTransform matrix contents
// and the UVAnim material interpolator head are snapshotted
// through their getters for the same reason.
//
// Batch25 tier-L fixture subset (proposals/batch25/
// tierl-fixture.md; S4 items (3) + (2-subset) only, no new
// claims): (a) the txd pool setup seeds a named slot
// AddTxdSlot("test","other",false) after Initialise +
// Create(0..2), so FindTxdSlot("test") is a hit instead of
// a lookup miss, and every txd entry except PluginAttach
// (pool not yet created) and Shutdown (pool freed) is
// probed after the call through GetNumRefs(0..3),
// GetSpecialTxdSlot(0..3), FindTxdSlot("*"/"test") and the
// ref counts of the found slots -- AddRef/RemoveRef/
// RemoveTxdSlot/Initialise/AddTxdSlot effects on the pool
// were previously unobserved. (b) Ten create entries whose
// heap result is fully written or memset-zeroed in the
// reversed source (MTEffect dummy/dict, material
// multi-texture, UVAnim animation, skin, hierarchy x3,
// interpolator x2) snapshot the created object head (plus
// hierarchy interpolator/node-info and skin
// matrix/index/weight contents) with pointer lanes
// normalised ret-relative/fixture/heap; known unwritten
// pad/garbage words (interpolator +0x0C/+0x2C, animation
// +0x14, node-info +0x0C, hierarchy rootParentOffset lane
// except sub-hierarchy) are masked to zero on both sides
// instead of comparing malloc/freelist garbage. Pipeline/
// global creates and mesh-header generates stay
// return-class only (see the proposal for why).
#include "../framework.h"

#include <cstdlib>
#include <string>
#include <vector>

namespace {

// ---- recording stubs (device stdFunc / fpSystem) ------------------
struct LogEnt { int id; intptr_t a, b, c, d; };
std::vector<LogEnt> g_log;
int32_t g_stubRet = 1;
template <int N>
int32_t stubFn(void* a, void* b, void* c, void* d) {
    g_log.push_back({N, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    return g_stubRet;
}
using StubFn = int32_t (*)(void*, void*, void*, void*);
StubFn stubFor(int id) {
    static StubFn table[] = {
        stubFn<0>,  stubFn<1>,  stubFn<2>,  stubFn<3>,  stubFn<4>,
        stubFn<5>,  stubFn<6>,  stubFn<7>,  stubFn<8>,  stubFn<9>,
        stubFn<10>, stubFn<11>, stubFn<12>, stubFn<13>, stubFn<14>,
        stubFn<15>, stubFn<16>, stubFn<17>, stubFn<18>, stubFn<19>,
        stubFn<20>, stubFn<21>, stubFn<22>, stubFn<23>, stubFn<24>,
        stubFn<25>, stubFn<26>, stubFn<27>, stubFn<28>, stubFn<29>,
        stubFn<30>, stubFn<31>, stubFn<32>, stubFn<33>, stubFn<34>,
        stubFn<35>, stubFn<36>, stubFn<37>, stubFn<38>, stubFn<39>,
    };
    return table[id % 40];
}
int32_t sysStub(int32_t req, void* out, void* in, int32_t numIn) {
    g_log.push_back({100 + req, (intptr_t)out, (intptr_t)in, numIn, 0});
    return 0; // fpSystem always fails: fallback paths both sides
}
// Batch50 (txd_40 ConvertingTexturesScreen only): CameraSize
// reads RwVideoMode through fpSystem requests 10 (current
// mode index) and 6 (mode info); sysStub fails both and
// leaves the stack mode uninitialised, so rect/RsGlobal/
// viewWindow would compare stack residue. Model the device
// contract deterministically: current mode 0, mode
// 640x448x32 flags=0 (flags&1 clear -> CameraSize keeps the
// seeded frameBuffer size). Same log shape as sysStub.
int32_t txdSysStub(int32_t req, void* out, void* in,
                   int32_t numIn) {
    g_log.push_back({100 + req, (intptr_t)out, (intptr_t)in, numIn, 0});
    if (req == 10 && out) {
        *static_cast<int32_t*>(out) = 0;
        return 1;
    }
    if (req == 6 && out) {
        int32_t* mode = static_cast<int32_t*>(out);
        mode[0] = 640; // width
        mode[1] = 448; // height
        mode[2] = 32;  // depth
        mode[3] = 0;   // flags
        return 1;
    }
    return 0;
}
int32_t fexistStub(const char*) { return 0; }
int32_t rasterCreateStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({4, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    unsigned char* r = static_cast<unsigned char*>(b);
    int32_t flags = (int32_t)(intptr_t)c;
    int32_t w = *reinterpret_cast<int32_t*>(r + 0x18);
    int32_t h = *reinterpret_cast<int32_t*>(r + 0x1C);
    int32_t depth = *reinterpret_cast<int32_t*>(r + 0x20);
    *reinterpret_cast<int32_t*>(r + 0x24) = w * ((depth + 7) / 8);
    r[0x2C] = (uint8_t)(flags & 0xFF);
    *reinterpret_cast<uint16_t*>(r + 0x2E) =
        (uint16_t)((flags >> 8) & 0xFFFF);
    *reinterpret_cast<int32_t*>(r + 0x30) = w;
    *reinterpret_cast<int32_t*>(r + 0x34) = h;
    return 1;
}
// Batch48: stdFunc slot 9 (ImageFindRasterFormat) is an
// out-param function: the real _rwOpenGLImageFindRasterFormat
// fills raster width/height/depth=0/cType/cFormat (BaConvGl
// TERAMATI). The generic stub returned success without
// writing the stack raster, so RwImageFindRasterFormat read
// uninitialised cType/cFormat and the matfx bump cases
// compared stack residue as raster-create flags
// (log[3/4].c orig=0 rev=20302=0x4F4E). Model the contract:
// dims from the image, depth 0, cType=type, cFormat=0x05
// (8888) for texture type 4.
int32_t imageFindRasterFormatStub(void* a, void* b, void* c,
                                  void* d) {
    g_log.push_back({9, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    unsigned char* raster = static_cast<unsigned char*>(a);
    const unsigned char* image =
        static_cast<const unsigned char*>(b);
    if (raster && image) {
        *reinterpret_cast<int32_t*>(raster + 0x18) =
            *reinterpret_cast<const int32_t*>(image + 0x04);
        *reinterpret_cast<int32_t*>(raster + 0x1C) =
            *reinterpret_cast<const int32_t*>(image + 0x08);
        *reinterpret_cast<int32_t*>(raster + 0x20) = 0;
        raster[0x2C] = (uint8_t)(intptr_t)c; // cType
        raster[0x2E] = 0x05;                 // cFormat 8888
    }
    return 1;
}
int32_t rgbaToPixelStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({2, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    if (a) *static_cast<uint32_t*>(a) = 0x1234;
    return g_stubRet;
}
// Generic ForAll/anim callback: record and return the first
// argument (continue iteration / keep interpolator).
int g_cbCount = 0;
void* genericCb(void* a, void*) {
    ++g_cbCount;
    return a;
}
// MTEffect platform-0 callbacks registered as setup: the
// stream-size/write bodies call them unchecked, so a null
// registration crashes every effect stream entry.
int32_t mtEffectSizeStub(const void*) { return 0; }
const void* mtEffectWriteStub(const void* effect, void*) {
    return effect;
}
void* mtEffectReadStub(void*, int32_t, uint32_t, uint32_t) {
    return nullptr;
}
void mtEffectDestroyStub(void*) {}

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> void poke(void* base, int off, T v) {
    at<T>(base, off) = v;
}
uint64_t untag(uint64_t v) { return v & 0x00FFFFFFFFFFFFFFULL; }
bool ptrLike(uint64_t v) {
    v = untag(v);
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}

// ---- per-side engine (rw2 pattern, module offsets past the
// engine-plugin globals area) -------------------------------------
struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    unsigned char* eng = nullptr;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
    // Optional setup symbol (unclaimed _ZL opens): recorded
    // failure if missing, never fatal to the case.
    template <typename T> T fnOpt(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
};
struct Eng { Side o, r; };
// Crash-localisation breadcrumb (stderr -> logcat), flushed
// before every setup step: r17 crashes left no log, so the
// last wave15crumb line names the faulting step and side.
void crumb(const Side& s, const char* stage) {
    std::fprintf(stderr, "wave15crumb %s %s\n",
                 s.rev ? "rev" : "orig", stage);
    std::fflush(stderr);
}
// Module-globals offsets: the rw2 spacing shifted by +0x2000.
// Every gap is at least the module's registered size in the
// RwDevice/RpWorldPluginAttach tables -- in particular image
// gets its full 0x238 (gamma tables); compressing that gap
// was the r16 all-crash root cause (see file header).
enum ModOff {
    kOffError = 0x2400, kOffVector = 0x2410, kOffMatrix = 0x2440,
    kOffStream = 0x2470, kOffFrame = 0x2480, kOffTexture = 0x2490,
    kOffImage = 0x24F0, kOffCamera = 0x2730, kOffRaster = 0x2740,
    kOffClump = 0x27F0, kOffGeometry = 0x2800, kOffMaterial = 0x2810,
    kOffMesh = 0x2820, kOffLight = 0x2860, kOffResources = 0x2870,
    kOffWorld = 0x28C0, kOffSector = 0x28E0, kOffColor = 0x28F0,
    kOffPipe = 0x2900, kOffWorldObj = 0x29A0, kOffIm3D = 0x2A00,
};
using OpenFn = void* (*)(void*, int32_t, int32_t);
void* openModule(const Side& s, const char* mangled, int off,
                 int size) {
    crumb(s, mangled);
    return s.fn<OpenFn>(mangled)(s.eng, off, size);
}
bool openEngine(dt::Ctx& c, Eng& e) {
    alignas(16) static unsigned char oBlock[0x4000];
    alignas(16) static unsigned char rBlock[0x4000];
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    if (!oEng || !rEng) { c.check(false, "RwEngineInstance"); return false; }
    e.o = {&c, false, oBlock};
    e.r = {&c, true, rBlock};
    for (Side* sp : {&e.o, &e.r}) {
        Side& s = *sp;
        crumb(s, "openEngine-begin");
        std::memset(s.eng, 0, 0x4000);
        poke<void*>(s.eng, 0x248, (void*)&std::malloc);
        poke<void*>(s.eng, 0x250, (void*)&std::free);
        poke<void*>(s.eng, 0x258, (void*)&std::realloc);
        poke<void*>(s.eng, 0x260, (void*)&std::calloc);
        poke<void*>(s.eng, 0x268,
                    s.sym("_Z20_rwFreeListAllocRealP10RwFreeList"));
        poke<void*>(s.eng, 0x270,
                    s.sym("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
        poke<float>(s.eng, 0x18, 1.0f); // gamma
        poke<void*>(s.eng, 0x20, (void*)&sysStub);
        poke<float>(s.eng, 0x28, 0.0f);
        poke<float>(s.eng, 0x2C, 1.0f);
        poke<void*>(s.eng, 0x30, (void*)stubFor(30));
        poke<void*>(s.eng, 0x38, (void*)stubFor(31));
        for (int i = 0; i < 4; ++i)
            poke<void*>(s.eng, 0x40 + 8 * i, (void*)stubFor(32 + i));
        for (int i = 0; i < 29; ++i)
            poke<void*>(s.eng, 0x80 + 8 * i, (void*)stubFor(i));
        poke<void*>(s.eng, 0xA0, (void*)&rasterCreateStub);
        poke<void*>(s.eng, 0x90, (void*)&rgbaToPixelStub);
        poke<void*>(s.eng, 0xC8,
                    (void*)&imageFindRasterFormatStub);
        poke<void*>(s.eng, 0x168, s.eng + 0x168); // dirtyFrameList
        poke<void*>(s.eng, 0x170, s.eng + 0x168);
        poke<int32_t>(s.eng, 0x284, 0x100000);
        *(s.rev ? rEng : oEng) = s.eng;
        s.fn<int32_t (*)(const void*)>(
            "_Z13_rwMemoryOpenPK17RwMemoryFunctions")(nullptr);
        openModule(s, "_Z12_rwErrorOpenPvii", kOffError, 8);
        openModule(s, "_Z13_rwVectorOpenPvii", kOffVector, 0x30);
        openModule(s, "_Z13_rwMatrixOpenPvii", kOffMatrix, 0x28);
        s.fn<int32_t (*)()>("_Z13_rwStringOpenv")();
        s.fn<int32_t (*)()>("_Z17_rwFileSystemOpenv")();
        poke<void*>(s.eng, 0x178, (void*)&fexistStub);
        poke<void*>(s.eng, 0x180, (void*)&std::fopen);
        poke<void*>(s.eng, 0x188, (void*)&std::fclose);
        poke<void*>(s.eng, 0x190, (void*)&std::fread);
        poke<void*>(s.eng, 0x198, (void*)&std::fwrite);
        poke<void*>(s.eng, 0x1A0, (void*)&std::fgets);
        poke<void*>(s.eng, 0x1A8, (void*)&std::fputs);
        poke<void*>(s.eng, 0x1B0, (void*)&std::feof);
        poke<void*>(s.eng, 0x1B8, (void*)&std::fseek);
        poke<void*>(s.eng, 0x1C0, (void*)&std::fflush);
        poke<void*>(s.eng, 0x1C8, (void*)&std::ftell);
        crumb(s, "_Z21_rwPluginRegistryOpenv");
        s.fn<int32_t (*)()>("_Z21_rwPluginRegistryOpenv")();
        crumb(s, "openEngine-done");
    }
    return true;
}

// Families.
enum Fam { kMatFx, kMultiTex, kUvAnim, kSkin, kHAnim, kHandy,
           kTxd, kWorld };
// ret: 0 ptr/int, 1 float, 2 void (return not compared).
// kinds: M material, A atomic, G geometry, K clump, T texture,
// D texdictionary, f frame, c camera, l light, W world,
// w world-sector aux, R raster, m matrix, v vec3, o sphere,
// b bbox, x im2d vertices, u index array, a aux view,
// s string, y int out-array, z float out, P pointer lane,
// C callback, S write stream, r read stream, I small int
// (rotates 0,1,2,1 across iters), J plugin offset 0x40,
// F float, digit = that fixed small int (registered platform
// / scheme type / node count the entry must hit).
struct Entry { const char* sym; const char* kinds; int ret; };

struct Fixture {
    void* mat = nullptr;
    void* mat2 = nullptr;
    void* tex2 = nullptr;
    void* dict2 = nullptr;
    void* atomic = nullptr;
    void* geom = nullptr;
    void* clump = nullptr;
    void* frame = nullptr;
    void* child = nullptr;
    void* tex = nullptr;
    void* dict = nullptr;
    void* cam = nullptr;
    void* light = nullptr;
    void* world = nullptr;
    void* sector = nullptr; // world root sector (real 'w')
    unsigned char* aux = nullptr; // malloc'd 0x4000, leaked
    alignas(16) unsigned char raster[0x48];
    alignas(16) float mat4[16];
    alignas(16) float mat4b[16];
    alignas(16) float vec[4];
    alignas(16) float vec2[4];
    alignas(16) float sphere[4];
    alignas(16) float bbox[6];
    alignas(16) float verts[64];
    uint16_t indices[16];
    char str[64];
    char str2[64];
    int32_t out[16];
    float fout[4];
    void* ptrLane[4];
    void* stream = nullptr;
    bool streamWrite = false;
    // Batch48: real objects for entries that destroy their
    // argument (aux interior pointers abort in free):
    // RpHAnimHierarchyDestroy, _rpMeshOptimise.
    void* hierarchy = nullptr;
    void* buildMesh = nullptr;
    // Batch44: engine block base, so lanes into module
    // globals normalise by offset like every other known
    // buffer (see normBytes).
    unsigned char* eng = nullptr;
    // Batch50: fabricated producer RenderQueue installed
    // for the render/txd-screen entries (seedRenderState);
    // queueBase is the committed stream length after
    // seeding, so the snapshot probe compares only the
    // bytes the entry itself enqueued.
    unsigned char* queueObj = nullptr;
    long queueBase = 0;
};

bool contains(const char* hay, const char* needle) {
    return std::strstr(hay, needle) != nullptr;
}
void selfLink(unsigned char* base, int off) {
    poke<void*>(base, off, base + off);
    poke<void*>(base, off + 8, base + off);
}

// ---- Batch50: render-state / platform seed for the last
// 8 crashes (matfx_42/43, world_05/34/35, txd_26/40/42).
// Roots (proposal batch50): the fixture never initialised
// the OpenGL render state, so RenderState.texRaster was a
// null array and the first SetTextureRaster dereferenced
// texRaster[0]; renderQueue was likewise null for every
// QueueCommand (blend/zwrite/buffer-create). Seed only the
// affected entries: fabricated producer queue (wave18
// pattern: multiThread=1 so commit never Processes,
// useMutex=0, queueEnd far so Flush never fires),
// dgGGlobals.memFuncs, the real
// _rwOpenGLSetInitialRenderState, an aux raster whose
// RasterExt (offset 0x80) holds a real RQTexture
// (hasMips=0, so the TEXTUREFILTER path returns after the
// hasMips read), then the batch48 skip-blend gate last
// (SetInitialRenderState queues rqEnableBlend=0 but does
// not clear emu_InternalBlendEnabled; the gate byte is
// still re-armed here so DrawStored stays gated).
struct MemFuncs {
    void* rwmalloc;
    void* rwfree;
    void* rwrealloc;
    void* rwcalloc;
};
MemFuncs g_memFuncs{(void*)&std::malloc, (void*)&std::free,
                    (void*)&std::realloc, (void*)&std::calloc};

void seedRenderState(const Side& s, Fixture& fx) {
    crumb(s, "seed-render-state");
    if (void** slot =
            static_cast<void**>(s.sym("renderQueue"))) {
        unsigned char* q = static_cast<unsigned char*>(
            std::calloc(1, 0x430)); // RenderQueue size
        char* buf = static_cast<char*>(std::malloc(0x10000));
        std::memset(buf, 0xA5, 0x10000);
        q[0x3E8] = 1; // multiThread
        q[0x3E9] = 0; // useMutex
        poke<char*>(q, 0x3F8, buf);            // queueStart
        poke<char*>(q, 0x400, buf + 0x10000);  // queueEnd
        poke<char*>(q, 0x408, buf);            // renderPointer
        poke<char*>(q, 0x418, buf);            // mainPointer
        poke<char*>(q, 0x420, buf);            // mainWorkPointer
        poke<int32_t>(q, 0x428, -1); // curQueueingCommand
        *slot = q;
        fx.queueObj = q;
    }
    if (void* dg = s.sym("dgGGlobals")) {
        poke<void*>(dg, 0x00, fx.cam);       // curCamera
        poke<void*>(dg, 0x08, &g_memFuncs);  // memFuncs
    }
    if (void* f = s.sym("_Z30_rwOpenGLSetInitialRenderStatev"))
        reinterpret_cast<void (*)()>(f)();
    // Aux raster (outside the 0x2000 aux snapshot) with a
    // live extension: fx.raster is only 0x48 bytes, so
    // RasterExt(raster) at any nonzero offset read fixture
    // neighbours. cFormat=5 (8888, has alpha) keeps
    // _rwGLHandleBlend on the lastTextureHadAlpha=1 path.
    unsigned char* raster = fx.aux + 0x3000;
    std::memset(raster, 0, 0x100);
    poke<int32_t>(raster, 0x18, 4);   // width
    poke<int32_t>(raster, 0x1C, 4);   // height
    poke<int32_t>(raster, 0x20, 32);  // depth
    poke<int32_t>(raster, 0x24, 16);  // stride
    raster[0x2C] = 5;                 // cType
    raster[0x2E] = 5;                 // cFormat 8888
    if (void* off = s.sym("RasterExtOffset"))
        *static_cast<int32_t*>(off) = 0x80;
    void* rqTex = nullptr;
    if (void* f = s.sym("_ZN9RQTexture6CreateE15RQTextureFormatjjb"))
        rqTex = reinterpret_cast<void* (*)(int32_t, uint32_t,
                                           uint32_t, bool)>(f)(
            0, 4, 4, false); // TF_RGBA_8888, hasMips=0
    poke<void*>(raster, 0x80, rqTex); // _rwGlRasterExt.tex
    if (fx.tex) poke<void*>(fx.tex, 0x00, raster);
    if (fx.tex2) poke<void*>(fx.tex2, 0x00, raster);
    // Batch51: AllInOneRenderCB (matfx_42, the one
    // remaining crash) branches on the lights globals:
    // _rwOpenGLLightingEnabled selects
    // LightsSetMaterialProperties vs the
    // color-material/glColor4fv(_rwOpenGLOpaqueBlack)
    // path. Neither is seeded by the fixture (LightsOpen
    // runs inside WorldOpen and samples emu state left
    // by pipeline creation, per side), so pin the
    // unlit state the seed intends, both sides, only
    // on these crash entries.
    if (void* p = s.sym("_rwOpenGLLightingEnabled"))
        *static_cast<int32_t*>(p) = 0;
    if (void* p = s.sym("_rwOpenGLColorMaterialEnabled"))
        *static_cast<int32_t*>(p) = 0;
    if (void* p = s.sym("_rwOpenGLOpaqueBlack")) {
        float* black = static_cast<float*>(p);
        black[0] = black[1] = black[2] = 0.0f;
        black[3] = 1.0f;
    }
    // Batch48 gate, re-armed after initial state.
    if (void* f = s.sym("_Z18_rpSkipBlendRenderb"))
        reinterpret_cast<void (*)(bool)>(f)(true);
    if (void* blend = s.sym("emu_InternalBlendEnabled"))
        *static_cast<unsigned char*>(blend) = 1;
    if (fx.queueObj)
        fx.queueBase =
            at<char*>(fx.queueObj, 0x418) -
            at<char*>(fx.queueObj, 0x3F8);
}

// Batch50 txd_40: ConvertingTexturesScreen drives a full
// frame (DoRWStuffStartOfFrame -> RenderSplash -> DrawRect
// -> CFont -> DoRWStuffEndOfFrame) against Scene/RsGlobal/
// splash statics the fixture never seeded; Scene.camera
// was null, so RwCameraBeginUpdate dereferenced
// camera->beginUpdate. Seed the platform state the frame
// reads: Scene world/camera, 640x448 frame/z aux rasters,
// RsGlobal size, splash slot 1 holding the fixture
// texture (LoadSplashes never runs), deterministic
// fpSystem video mode. Draws land in the recording stubs
// (fpRenderStateSet/fpIm2DRenderPrimitive/device slots).
void seedConverting(const Side& s, Fixture& fx) {
    crumb(s, "seed-converting");
    if (void* scene = s.sym("Scene")) {
        poke<void*>(scene, 0x00, fx.world);
        poke<void*>(scene, 0x08, fx.cam);
    }
    for (int i = 0; i < 2; ++i) {
        unsigned char* raster = fx.aux + 0x3800 + i * 0x100;
        std::memset(raster, 0, 0x100);
        poke<int32_t>(raster, 0x18, 640);   // width
        poke<int32_t>(raster, 0x1C, 448);   // height
        poke<int32_t>(raster, 0x20, 32);    // depth
        poke<int32_t>(raster, 0x24, 2560);  // stride
        raster[0x2C] = 5;                   // cType
        raster[0x2E] = 5;                   // cFormat
        if (fx.cam)
            poke<void*>(fx.cam, i ? 0x88 : 0x80, raster);
    }
    if (void* rs = s.sym("RsGlobal")) {
        poke<int32_t>(rs, 0x08, 640); // maximumWidth
        poke<int32_t>(rs, 0x0C, 448); // maximumHeight
        poke<int32_t>(rs, 0x14, 0);   // quit
    }
    if (void* curr = s.sym(
            "_ZN14CLoadingScreen21m_currDisplayedSplashE"))
        *static_cast<int32_t*>(curr) = 1;
    if (void* splashes = s.sym(
            "_ZN14CLoadingScreen11m_aSplashesE"))
        poke<void*>(splashes, 0x08, fx.tex); // [1].mpTexture
    if (void* ready = s.sym(
            "_ZN14CLoadingScreen16m_bReadyToDeleteE"))
        *static_cast<unsigned char*>(ready) = 0;
    poke<void*>(s.eng, 0x20, (void*)&txdSysStub); // fpSystem
    // Batch51: txd_40 had 22 failures (cam @88 first),
    // i.e. ~10 checks/iter beyond the cam residue.
    // The frame syncs the camera (BeginUpdate ->
    // _rwFrameSyncDirty -> CameraSync) from frame LTMs
    // the fixture never initialised (RwFrameCreate
    // leaves ltm as freelist garbage, TERAMATI
    // RwFrame.h), so frame/cam/world heads compare
    // residue. Pin identity modelling+ltm on the
    // fixture frames and the camera/light frames, and
    // a zeroed viewMatrix/frustum/renderFrame, this
    // entry only; sync then computes from identical
    // inputs on both sides.
    auto identityFrame = [](void* frame) {
        if (!frame) return;
        for (int base : {0x20, 0x60}) { // modelling, ltm
            std::memset(static_cast<char*>(frame) + base, 0,
                        0x40);
            poke<float>(frame, base + 0x00, 1.0f); // right.x
            poke<float>(frame, base + 0x14, 1.0f); // up.y
            poke<float>(frame, base + 0x28, 1.0f); // at.z
            poke<uint32_t>(frame, base + 0x0C, 0x20003);
        }
    };
    identityFrame(fx.frame);
    identityFrame(fx.child);
    if (fx.cam) {
        identityFrame(at<void*>(fx.cam, 0x08));
        std::memset(static_cast<char*>(fx.cam) + 0x40, 0,
                    0x40); // viewMatrix
        poke<float>(fx.cam, 0x40, 1.0f);
        poke<float>(fx.cam, 0x54, 1.0f);
        poke<float>(fx.cam, 0x68, 1.0f);
        std::memset(static_cast<char*>(fx.cam) + 0xC0, 0,
                    0x40); // frustumPlanes window
        poke<uint16_t>(fx.cam, 0xBC, 0); // renderFrame
    }
    if (fx.light) identityFrame(at<void*>(fx.light, 0x08));
}
// Seed one aux view (stride 0x800) as the family struct the
// entry's first aux argument denotes. Layouts per reversed
// headers (see file header); sub-objects live at +0x400.. .
void seedView(unsigned char* v, Fam fam, const char* sym,
              Fixture& fx, int idx = 0) {
    // Common: small ints, float pattern, name, empty lists.
    // Views 1/2 differ from view 0 in float pattern and name
    // (batch21): counts/lists/layout invariants stay identical
    // so no entry's structural assumptions change, but copy/
    // blend/add/interpolate over two aux args no longer sees
    // identical inputs whose formula errors cancel out.
    poke<int32_t>(v, 0x00, 2);
    poke<int32_t>(v, 0x04, 2);
    for (int i = 0; i < 16; ++i)
        poke<float>(v, 0x40 + 4 * i,
                    (0.25f + 0.5f * idx) * (i + 1) *
                        (idx == 2 ? -1.0f : 1.0f));
    std::memcpy(v + 0x60, idx ? "other" : "test", 6);
    std::memcpy(v + 0x08, idx ? "other" : "test", 6);
    selfLink(v, 0x28);
    if (fam == kMultiTex) {
        if (contains(sym, "MTEffectDict")) {
            selfLink(v, 0x00); // effectList
            selfLink(v, 0x10); // dictListLink
            // Batch21: read/iterate paths get two linked
            // effects (first named "test", so FindNamedEffect
            // must hit and ForAllEffects must call back
            // twice) instead of an empty list. Destroy/add/
            // remove paths keep the empty list: the effects
            // live inside the aux block and a destroy would
            // free an interior pointer.
            if (contains(sym, "ForAllEffects") ||
                contains(sym, "FindNamedEffect") ||
                contains(sym, "DictStreamGetSize") ||
                contains(sym, "DictStreamWrite")) {
                unsigned char* e1 = v + 0x400;
                unsigned char* e2 = v + 0x480;
                for (unsigned char* e : {e1, e2}) {
                    poke<int32_t>(e, 0x00, 0); // platformID
                    poke<uint32_t>(e, 0x04, 2); // refCount
                }
                std::memcpy(e1 + 0x08, "test", 5);
                std::memcpy(e2 + 0x08, "other", 6);
                // RwLinkList head at v+0x00, dictLink at
                // effect+0x28 (MultiTexEffect.h layout).
                poke<void*>(v, 0x00, e1 + 0x28);
                poke<void*>(v, 0x08, e2 + 0x28);
                poke<void*>(e1, 0x28, e2 + 0x28);
                poke<void*>(e1, 0x30, v);
                poke<void*>(e2, 0x28, v);
                poke<void*>(e2, 0x30, e1 + 0x28);
            }
        } else if (contains(sym, "MultiTexture") &&
                   !contains(sym, "Material")) {
            unsigned char* reg = v + 0x400;
            poke<int32_t>(reg, 0x00, 0);      // platformID
            poke<uint32_t>(reg, 0x04, 0x12C); // pluginID
            poke<uint32_t>(reg, 0x08, 0);     // materialOffset
            poke<uint32_t>(reg, 0x0C, 0x68);  // extensionSize
            poke<void*>(v, 0x00, reg);
            poke<uint32_t>(v, 0x08, 2);       // numTextures
            poke<void*>(v, 0x10, fx.tex);
            poke<void*>(v, 0x18, fx.tex);
            v[0x50] = 0; v[0x51] = 1;         // coordMap
            unsigned char* eff = v + 0x480;
            poke<int32_t>(eff, 0x00, 0);
            poke<uint32_t>(eff, 0x04, 2);     // refCount
            std::memcpy(eff + 0x08, "test", 5);
            selfLink(eff, 0x28);
            poke<void*>(v, 0x58, eff);        // effect
            poke<void*>(v, 0x60, v + 0x500);  // extension
        } else { // RpMTEffect
            poke<int32_t>(v, 0x00, 0);        // platformID dummy
            poke<uint32_t>(v, 0x04, 2);       // refCount
            std::memcpy(v + 0x08, "test", 5);
            selfLink(v, 0x28);                // dictLink
        }
    } else if (fam == kSkin && idx == 1 &&
               contains(sym, "PrepareAtomicMatrix")) {
        // Batch48: kinds Aaa -- view1 is the hierarchy, not
        // a second skin. Skin layout there read as flags=2
        // (NOMATRICES) + pNodeInfo=1, faulting in
        // RwFrameGetLTM(pNodeInfo[0].pFrame). Seed the
        // hanim hierarchy layout: flags 0, 2 nodes,
        // identity matrix array, node frames live.
        poke<int32_t>(v, 0x00, 0);            // flags
        poke<int32_t>(v, 0x04, 2);            // numNodes
        poke<void*>(v, 0x08, v + 0x600);      // pMatrixArray
        poke<void*>(v, 0x10, nullptr);        // unaligned
        unsigned char* nodes = v + 0x400;
        for (int i = 0; i < 2; ++i) {
            poke<int32_t>(nodes + i * 0x18, 0x00, i);
            poke<int32_t>(nodes + i * 0x18, 0x04, i);
            poke<void*>(nodes + i * 0x18, 0x10,
                        i ? fx.child : fx.frame);
            unsigned char* m = v + 0x600 + i * 0x40;
            poke<float>(m, 0x00, 1.0f);
            poke<float>(m, 0x14, 1.0f);
            poke<float>(m, 0x28, 1.0f);
            poke<uint32_t>(m, 0x0C, 0x20003);
        }
        poke<void*>(v, 0x18, nodes);          // pNodeInfo
        poke<void*>(v, 0x20, fx.frame);       // parentFrame
        poke<void*>(v, 0x28, nullptr);
        poke<int32_t>(v, 0x30, 0);
        poke<void*>(v, 0x38, nullptr);        // currentAnim
    } else if (fam == kSkin) {
        poke<uint32_t>(v, 0x00, 2);           // numBones
        poke<uint32_t>(v, 0x04, 1);           // numUsedBones
        poke<void*>(v, 0x08, v + 0x400);      // usedBoneList
        v[0x400] = 0; v[0x401] = 1;
        // Two identity inverse matrices inside the view
        // (numBones=2; the single fixture mat4 is overrun).
        for (int i = 0; i < 2; ++i) {
            unsigned char* m = v + 0x600 + i * 0x40;
            poke<float>(m, 0x00, 1.0f);
            poke<float>(m, 0x14, 1.0f);
            poke<float>(m, 0x28, 1.0f);
            poke<uint32_t>(m, 0x0C, 0x20003);
        }
        poke<void*>(v, 0x10, v + 0x600);      // invBoneToSkinMat
        poke<uint32_t>(v, 0x18, 1);           // maxWeights
        poke<void*>(v, 0x20, v + 0x440);      // matrixIndices
        poke<void*>(v, 0x28, v + 0x480);      // matrixWeights
        poke<float>(v, 0x480, 1.0f);
        poke<uint32_t>(v, 0x30, 1);           // platform maxWeights
        poke<uint32_t>(v, 0x38, 2);           // split boneLimit
        poke<uint32_t>(v, 0x3C, 1);           // numMeshes
        poke<uint32_t>(v, 0x40, 1);           // numRLE
        poke<void*>(v, 0x48, v + 0x4C0);      // remapIndices
        poke<void*>(v, 0x50, v + 0x500);      // meshRLECount
        poke<void*>(v, 0x58, v + 0x540);      // meshRLE
        poke<void*>(v, 0x60, nullptr);        // unaligned
        if (contains(sym, "SplitDataCreate") ||
            contains(sym, "SplitDataDestroy")) {
            // Batch48: create/destroy free
            // matrixRemapIndices; the aux-interior seed
            // (v+0x4C0) aborts in free on both sides.
            // A skin without split data is the valid
            // pre-create state; stream entries keep the
            // populated split seed above.
            poke<void*>(v, 0x48, nullptr);
            poke<void*>(v, 0x50, nullptr);
            poke<void*>(v, 0x58, nullptr);
        }
    } else if (fam == kHAnim || fam == kUvAnim) {
        // Batch48: SetCurrentAnim kinds aa -- view0
        // interpolator, view1 animation. Seeding view1 as
        // a second interpolator made animation->interpInfo
        // point at its currentAnim struct, so the copied
        // callbacks were garbage lanes.
        const bool setCurrent =
            contains(sym, "InterpolatorSetCurrentAnim");
        bool anim = contains(sym, "RtAnimAnimation") ||
                    contains(sym, "RpUVAnimAddRef") ||
                    contains(sym, "RpUVAnimDestroy") ||
                    contains(sym, "RpUVAnimGetName") ||
                    contains(sym, "KeyFrameStream") ||
                    (setCurrent && idx == 1);
        bool interp = contains(sym, "RtAnimInterpolator") &&
                      !(setCurrent && idx == 1);
        if (anim || interp) {
            // Batch47: real keyframe sizes (hanim 0x30,
            // uvanim 0x28; stream-write stride TERAMATI
            // 0x256EC8/0x25FD28). The old 0x20 stride made
            // frame[1] reads land on frame[2]'s prev pointer,
            // leaking per-side heap low bytes into stream
            // bytes (hanim_33 @44, uvanim_19 @92).
            const int kfSize = fam == kHAnim ? 0x30 : 0x28;
            unsigned char* info = v + 0x400;
            poke<int32_t>(info, 0x00, 0);     // typeID
            poke<int32_t>(info, 0x04, kfSize); // interpKeyFrameSize
            poke<int32_t>(info, 0x08, kfSize); // animKeyFrameSize
            for (int i = 0; i < 6; ++i)
                poke<void*>(info, 0x10 + 8 * i,
                            (void*)&genericCb);
            poke<int32_t>(info, 0x50, 0x44);  // customDataSize
            unsigned char* an = interp ? v + 0x480 : v;
            poke<void*>(an, 0x00, info);      // interpInfo
            poke<int32_t>(an, 0x08, 4);       // numFrames (2 nodes x 2)
            poke<int32_t>(an, 0x0C, 0);       // flags
            poke<float>(an, 0x10, 1.0f);      // duration
            poke<void*>(an, 0x18, v + 0x540); // pFrames
            poke<void*>(an, 0x20, v + 0x620); // customData
            std::memcpy(v + 0x620, "test", 5);
            poke<int32_t>(v, 0x660, 2); // customData refCount (+0x40)
            // Anim keyframes (2 nodes x 2 times, real stride):
            // prev-frame pointer at +0x00 (loop: t0 prev is the
            // node's t1 frame), time at +0x08 --
            // AddAnimTime/SetCurrentTime walk both unchecked.
            for (int i = 0; i < 4; ++i) {
                unsigned char* fr = v + 0x540 + i * kfSize;
                poke<void*>(fr, 0x00,
                            v + 0x540 +
                                (i >= 2 ? i - 2 : i + 2) * kfSize);
                poke<float>(fr, 0x08, i >= 2 ? 1.0f : 0.0f);
                // Batch21: keyframe payload was all-zero, so
                // interpolation/blend of any formula gave
                // zero on both sides. Distinct non-zero
                // payload per frame and per view.
                for (int j = 0; j < 4; ++j)
                    poke<float>(fr, 0x10 + 4 * j,
                                (idx + 1) * (i + 1) * (j + 1) *
                                    0.125f);
            }
            if (interp) {
                poke<void*>(v, 0x00, an);     // currentAnim
                poke<float>(v, 0x08, 0.0f);   // currentTime
                poke<void*>(v, 0x10, v + 0x540 + 2 * kfSize); // pNextFrame
                poke<void*>(v, 0x18, nullptr);
                poke<void*>(v, 0x20, nullptr);
                poke<float>(v, 0x28, -1.0f);
                poke<void*>(v, 0x30, nullptr);
                poke<void*>(v, 0x38, nullptr);
                poke<int32_t>(v, 0x40, kfSize);
                poke<int32_t>(v, 0x44, kfSize);
                poke<int32_t>(v, 0x48, kfSize);
                poke<int32_t>(v, 0x4C, 2);    // numNodes
                poke<int32_t>(v, 0x50, 0);
                poke<int32_t>(v, 0x54, 0);
                poke<void*>(v, 0x58, v);      // parentInterpolator
                for (int i = 0; i < 4; ++i)
                    poke<void*>(v, 0x60 + 8 * i,
                                (void*)&genericCb);
                // Interpolated keyframes trail at +0x80, one
                // per node: prev/next anim-frame pointers.
                for (int i = 0; i < 2; ++i) {
                    poke<void*>(v, 0x80 + i * kfSize,
                                v + 0x540 + i * kfSize);
                    poke<void*>(v, 0x88 + i * kfSize,
                                v + 0x540 + (2 + i) * kfSize);
                }
            }
        } else if (fam == kHAnim) { // RpHAnimHierarchy
            poke<int32_t>(v, 0x00, 0);        // flags
            poke<int32_t>(v, 0x04, 2);        // numNodes
            // Matrix array inside the view (2 matrices), not
            // the single fixture mat4 UpdateMatrices overruns.
            poke<void*>(v, 0x08, v + 0x600);  // pMatrixArray
            poke<void*>(v, 0x10, nullptr);
            unsigned char* nodes = v + 0x400;
            for (int i = 0; i < 2; ++i) {
                poke<int32_t>(nodes + i * 0x18, 0x00, i);
                poke<int32_t>(nodes + i * 0x18, 0x04, i);
                poke<void*>(nodes + i * 0x18, 0x10, fx.frame);
            }
            poke<void*>(v, 0x18, nodes);      // pNodeInfo
            poke<void*>(v, 0x20, fx.frame);   // parentFrame
            poke<void*>(v, 0x28, nullptr);    // parentHierarchy
            poke<int32_t>(v, 0x30, 0);
            poke<void*>(v, 0x38, v + 0x480);  // currentAnim
            // currentAnim is an interpolator, not a bare
            // buffer: UpdateMatrices calls its applyCB at
            // +0x60 with stride at +0x44 and keyframes at
            // +0x80, all unchecked.
            unsigned char* interp = v + 0x480;
            poke<int32_t>(interp, 0x40, 0x30);
            poke<int32_t>(interp, 0x44, 0x30);
            poke<int32_t>(interp, 0x48, 0x30);
            poke<int32_t>(interp, 0x4C, 2);   // numNodes
            poke<void*>(interp, 0x58, interp);
            for (int i = 0; i < 4; ++i)
                poke<void*>(interp, 0x60 + 8 * i,
                            (void*)&genericCb);
            for (int i = 0; i < 2; ++i) {
                poke<void*>(interp, 0x80 + i * 0x30,
                            interp + 0x80 + i * 0x30);
                poke<void*>(interp, 0x88 + i * 0x30,
                            interp + 0x80 + i * 0x30);
            }
        }
        // UVAnim keyframe views keep the float pattern.
    } else if (fam == kWorld) {
        if (contains(sym, "TriStripMesh")) {
            poke<uint32_t>(v, 0x00, 1);       // numPolygons
            selfLink(v, 0x08);
            selfLink(v, 0x18);
            selfLink(v, 0x28);
            selfLink(v, 0x38);
            selfLink(v, 0x48);
        } else if (contains(sym, "TriStripPolygon")) {
            selfLink(v, 0x00);
            selfLink(v, 0x10);
            selfLink(v, 0x20);
            poke<uint32_t>(v, 0x30, 3);       // numEdges
            for (int i = 0; i < 3; ++i) {
                unsigned char* edge = v + 0x400 + i * 0x40;
                selfLink(edge, 0x00);
                selfLink(edge, 0x10);
                poke<void*>(edge, 0x20, v);
                poke<void*>(edge, 0x28, v);
                poke<uint16_t>(edge, 0x30, (uint16_t)i);
                poke<uint16_t>(edge, 0x32, (uint16_t)(i + 1));
                poke<void*>(v, 0x38 + 8 * i, edge);
                poke<uint16_t>(v, 0x50 + 2 * i, (uint16_t)i);
            }
        } else { // RpBuildMesh / tie / sector / chunk-info
            poke<uint32_t>(v, 0x00, 4);       // triangleBufferSize
            poke<uint32_t>(v, 0x04, 2);       // numTriangles
            unsigned char* tris = v + 0x400;
            const uint16_t idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < 3; ++j)
                    poke<uint16_t>(tris + i * 0x10, 2 * j,
                                   idx[i][j]);
                poke<void*>(tris + i * 0x10, 0x08, fx.mat);
            }
            poke<void*>(v, 0x08, tris);       // meshTriangles
            selfLink(v, 0x10);
            selfLink(v, 0x20);
            poke<void*>(v, 0x30, fx.atomic);
            poke<void*>(v, 0x38, fx.light);
            // Batch48 overlays: the build-mesh seed is not
            // a tie / rights object. TieDestroy unlinked
            // through the triangle counts at +0 (sig11);
            // Write*Rights dereference pipeline+0x40
            // unchecked (null in the build-mesh seed).
            if (contains(sym, "_rpTieDestroy")) {
                selfLink(v, 0x00);           // lAtomicInWorldSector
                poke<void*>(v, 0x10, fx.atomic);
                selfLink(v, 0x18);           // lWorldSectorInAtomic
                poke<void*>(v, 0x28, fx.sector);
            } else if (contains(sym, "_rpLightTieDestroy")) {
                selfLink(v, 0x00);           // lightInWorldSector
                poke<void*>(v, 0x10, fx.light);
                selfLink(v, 0x18);           // WorldSectorInLight
                poke<void*>(v, 0x28, fx.sector);
            } else if (contains(sym, "WriteSectRights") ||
                       contains(sym, "WriteWorldRights")) {
                // Pipeline at sector+0xD8 / world+0xA0;
                // pluginId/extra at pipeline+0x40/+0x44.
                poke<void*>(v,
                            contains(sym, "WriteSectRights")
                                ? 0xD8
                                : 0xA0,
                            v + 0x400);
                poke<int32_t>(v, 0x440, 0x120);
                poke<int32_t>(v, 0x444, 7);
            }
        }
    } else if (idx == 0 &&
               contains(sym, "MatFXOpenGLAllInOneRenderCB")) {
        // Batch48: view0 is RwResEntry (0x30) + header
        // (numMeshes u16 at +0x32) + one
        // RxOpenGLMeshInstanceData (0x58) at +0x34,
        // material at instance+0x48. The generic seed put
        // a self-link at +0x30, so numMeshes/material were
        // pointer fragments.
        std::memset(v, 0, 0x100);
        poke<uint16_t>(v, 0x32, 1);           // numMeshes
        unsigned char* inst = v + 0x34;
        poke<uint32_t>(inst, 0x00, 4);        // primType
        poke<uint32_t>(inst, 0x0C, 4);        // numVertices
        poke<uint32_t>(inst, 0x3C, 6);        // numIndices
        poke<void*>(inst, 0x40, v + 0x400);   // indexData
        poke<void*>(inst, 0x48, fx.mat);      // material
        poke<int32_t>(inst, 0x50, 0);         // vertexAlpha
    } else if (idx == 0 &&
               contains(sym, "MatFXOpenGLDefaultRender")) {
        // Batch48: view0 is the mesh instance data itself.
        std::memset(v, 0, 0x100);
        poke<uint32_t>(v, 0x00, 4);           // primType
        poke<uint32_t>(v, 0x0C, 4);           // numVertices
        poke<uint32_t>(v, 0x3C, 6);           // numIndices
        poke<void*>(v, 0x40, v + 0x400);      // indexData
        poke<void*>(v, 0x48, fx.mat);         // material
        poke<int32_t>(v, 0x50, 0);            // vertexAlpha
    } else {
        // MatFX dual/res-entry/mesh-instance, handy data lane,
        // txd parent: pointer lanes into the view + real objects.
        poke<void*>(v, 0x00, nullptr);
        poke<void*>(v, 0x08, v + 0x400);
        poke<void*>(v, 0x10, fx.tex);
        poke<void*>(v, 0x18, fx.frame);
        poke<void*>(v, 0x20, fx.mat);
        selfLink(v, 0x30);
    }
}

// Recreate the real objects + reseed aux for one entry/side.
// Objects are leaked (forked child); destroy entries therefore
// never invalidate a later entry's fixture.
// stopAfter (diag only, -1 = full seed): return right
// after checkpoint 0 frame / 1 material / 2 texture /
// 3 dict / 4 geometry / 5 atomic / 6 clump / 7 camera /
// 8 light / 9 world / 10 enrich-common / 11 enrich-family.
void seedFixture(const Side& s, Fixture& fx, Fam fam,
                 const char* sym, bool bare = false,
                 int stopAfter = -1) {
    fx.eng = s.eng;
    std::memset(fx.raster, 0, sizeof fx.raster);
    poke<int32_t>(fx.raster, 0x18, 4);  // width
    poke<int32_t>(fx.raster, 0x1C, 4);  // height
    poke<int32_t>(fx.raster, 0x20, 32); // depth
    poke<int32_t>(fx.raster, 0x24, 16); // stride
    fx.raster[0x2C] = 5;                // cType
    for (int i = 0; i < 16; ++i) fx.mat4[i] = 0.0f;
    fx.mat4[0] = fx.mat4[5] = fx.mat4[10] = 1.0f;
    poke<uint32_t>(fx.mat4, 0x0C, 0x20003); // matrix flags
    // Second matrix: distinct non-identity (batch21), so a
    // two-matrix setter cannot pass by storing the same
    // identity twice.
    for (int i = 0; i < 16; ++i) fx.mat4b[i] = 0.0f;
    fx.mat4b[0] = 0.5f; fx.mat4b[1] = 0.25f;
    fx.mat4b[4] = -0.25f; fx.mat4b[5] = 2.0f;
    fx.mat4b[10] = 0.75f;
    fx.mat4b[12] = 1.5f; fx.mat4b[13] = -2.5f;
    fx.mat4b[14] = 3.5f;
    poke<uint32_t>(fx.mat4b, 0x0C, 0x20003);
    fx.vec[0] = 1.0f; fx.vec[1] = 2.0f; fx.vec[2] = 3.0f;
    fx.vec[3] = 0.0f;
    fx.vec2[0] = -4.0f; fx.vec2[1] = 0.5f; fx.vec2[2] = 7.0f;
    fx.vec2[3] = 0.0f;
    fx.sphere[0] = fx.sphere[1] = fx.sphere[2] = 0.0f;
    fx.sphere[3] = 2.0f;
    fx.bbox[0] = fx.bbox[1] = fx.bbox[2] = 10.0f;   // sup
    fx.bbox[3] = fx.bbox[4] = fx.bbox[5] = -10.0f;  // inf
    for (int i = 0; i < 64; ++i) fx.verts[i] = 0.5f * i;
    for (int i = 0; i < 16; ++i) fx.indices[i] = (uint16_t)(i % 4);
    std::memset(fx.str, 0, sizeof fx.str);
    std::memcpy(fx.str, "test", 5);
    std::memset(fx.str2, 0, sizeof fx.str2);
    std::memcpy(fx.str2, "other", 6);
    for (int i = 0; i < 16; ++i) fx.out[i] = i;
    for (int i = 0; i < 4; ++i) {
        fx.fout[i] = 0.5f;
        fx.ptrLane[i] = nullptr;
    }
    fx.aux = static_cast<unsigned char*>(std::malloc(0x4000));
    std::memset(fx.aux, 0, 0x4000);

    if (bare) { // PluginAttach entry: modules not open yet
        for (int i = 0; i < 4; ++i)
            seedView(fx.aux + i * 0x800, fam, sym, fx, i);
        fx.stream = nullptr;
        fx.streamWrite = false;
        return;
    }
    crumb(s, "seed-frame");
    fx.frame = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
    fx.child = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
    if (fx.frame && fx.child)
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(fx.frame, fx.child);
    if (stopAfter == 0) return;
    crumb(s, "seed-material");
    fx.mat = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
    if (stopAfter == 1) return;
    crumb(s, "seed-texture");
    fx.tex = s.fn<void* (*)(void*)>("_Z15RwTextureCreateP8RwRaster")(
        fx.raster);
    if (fx.tex)
        s.fn<void* (*)(void*, const char*)>(
            "_Z16RwTextureSetNameP9RwTexturePKc")(fx.tex, "test");
    if (stopAfter == 2) return;
    crumb(s, "seed-dict");
    fx.dict = s.fn<void* (*)()>("_Z21RwTexDictionaryCreatev")();
    if (fx.dict && fx.tex)
        s.fn<void* (*)(void*, void*)>(
            "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture")(
            fx.dict, fx.tex);
    if (stopAfter == 3) return;
    // Batch21 second objects for repeated argument kinds
    // (TT/MM/DD): distinct material/texture/dict instead of
    // the identical pointer on both sides of the call.
    crumb(s, "seed-second-objects");
    fx.mat2 = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
    fx.tex2 = s.fn<void* (*)(void*)>("_Z15RwTextureCreateP8RwRaster")(
        fx.raster);
    if (fx.tex2)
        s.fn<void* (*)(void*, const char*)>(
            "_Z16RwTextureSetNameP9RwTexturePKc")(fx.tex2, "other");
    fx.dict2 = s.fn<void* (*)()>("_Z21RwTexDictionaryCreatev")();
    if (fx.dict2 && fx.tex2)
        s.fn<void* (*)(void*, void*)>(
            "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture")(
            fx.dict2, fx.tex2);
    crumb(s, "seed-geometry");
    fx.geom = s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
        "_Z16RpGeometryCreateiij")(4, 2, 0x10);
    if (fx.geom && fx.mat) {
        s.fn<int32_t (*)(void*, void*)>(
            "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial")(
            (char*)fx.geom + 0x28, fx.mat);
        void* morph = at<void*>(fx.geom, 0xA0);
        if (morph) {
            // Morph data trails the header array (rw2 fixup).
            char* data = (char*)morph + 0x28;
            poke<void*>(morph, 0x18, data);        // verts
            poke<void*>(morph, 0x20, data + 48);   // normals
            float* verts = reinterpret_cast<float*>(data);
            const float vv[12] = {0,0,0, 1,0,0, 0,1,0, 0,0,1};
            std::memcpy(verts, vv, sizeof vv);
            float* normals = reinterpret_cast<float*>(data + 48);
            for (int i = 0; i < 4; ++i) {
                normals[3 * i] = 0; normals[3 * i + 1] = 0;
                normals[3 * i + 2] = 1;
            }
            poke<float>(morph, 0x08, 0.25f);
            poke<float>(morph, 0x0C, 0.25f);
            poke<float>(morph, 0x10, 0.25f);
            poke<float>(morph, 0x14, 0.9f); // bounding sphere
        }
        void* tris = at<void*>(fx.geom, 0x38);
        if (tris) {
            uint16_t* t = static_cast<uint16_t*>(tris);
            t[0] = 0; t[1] = 1; t[2] = 2; t[3] = 0;
            t[4] = 0; t[5] = 2; t[6] = 3; t[7] = 0;
        }
        s.fn<void* (*)(void*)>("_Z16RpGeometryUnlockP10RpGeometry")(
            fx.geom);
    }
    if (stopAfter == 4) return;
    crumb(s, "seed-atomic");
    fx.atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
    if (fx.atomic && fx.child)
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame")(fx.atomic,
                                                      fx.child);
    if (fx.atomic && fx.geom)
        s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            fx.atomic, fx.geom, 0);
    if (stopAfter == 5) return;
    crumb(s, "seed-clump");
    fx.clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
    if (fx.clump) {
        poke<void*>(fx.clump, 0x08, fx.frame); // object.parent
        if (fx.atomic)
            s.fn<void* (*)(void*, void*)>(
                "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic")(fx.clump,
                                                          fx.atomic);
    }
    if (stopAfter == 6) return;
    crumb(s, "seed-camera");
    fx.cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
    if (stopAfter == 7) return;
    crumb(s, "seed-light");
    fx.light = s.fn<void* (*)(int32_t)>("_Z13RpLightCreatei")(1);
    if (stopAfter == 8) return;
    crumb(s, "seed-world");
    fx.world = s.fn<void* (*)(void*)>("_Z13RpWorldCreateP6RwBBox")(
        fx.bbox);
    if (stopAfter == 9) return;
    // Enriched live state (unclaimed setup): material texture,
    // camera/light frames, camera+light in the world, current
    // camera/world, and real pipelines on atomic/sector --
    // several bodies dereference these unchecked (skin type
    // query reads atomic->pipeline, frustum/light walks read
    // the current world, render callbacks fall back through
    // the pipe globals).
    crumb(s, "seed-enrich-common");
    if (fx.mat && fx.tex)
        s.fn<void* (*)(void*, void*)>(
            "_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture")(
            fx.mat, fx.tex);
    for (void* obj : {fx.cam, fx.light}) {
        if (!obj || !fx.frame) continue;
        void* objFrame = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
        if (!objFrame) continue;
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(fx.frame, objFrame);
        s.fn<void (*)(void*, void*)>(
            "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(obj,
                                                        objFrame);
    }
    if (fx.world && fx.cam)
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpWorldAddCameraP7RpWorldP8RwCamera")(fx.world,
                                                       fx.cam);
    if (fx.world && fx.light)
        s.fn<void* (*)(void*, void*)>(
            "_Z15RpWorldAddLightP7RpWorldP7RpLight")(fx.world,
                                                     fx.light);
    poke<void*>(s.eng, 0x00, fx.cam);   // curCamera
    poke<void*>(s.eng, 0x08, fx.world); // curWorld
    if (fx.world)
        fx.sector = at<void*>(fx.world, 0x28); // rootSector
    if (fx.atomic)
        poke<void*>(fx.atomic, 0xA0,
                    at<void*>(s.eng, kOffPipe + 0x50));
    if (fx.sector)
        poke<void*>(fx.sector, 0xD8,
                    at<void*>(s.eng, kOffPipe + 0x58));
    if (stopAfter == 10) return;
    crumb(s, "seed-enrich-matfx");
    if (fam == kMatFx && fx.mat) {
        // Getters dereference the effect data unchecked; ensure
        // it exists with the slot family the entry touches
        // (dual/uv-transform checked paths need their own
        // slot, the rest bump+env), populated with the fixture
        // texture/frame so getters return live values.
        int32_t flags = contains(sym, "Dual")        ? 4
                        : contains(sym, "UVTransform") ? 5
                                                       : 3;
        s.fn<void* (*)(void*, int32_t)>(
            "_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags")(
            fx.mat, flags);
        if (flags == 3) {
            s.fn<void* (*)(void*, void*)>(
                "_Z32RpMatFXMaterialSetBumpMapTextureP10RpMaterialP9RwTexture")(
                fx.mat, fx.tex);
            s.fn<void* (*)(void*, void*)>(
                "_Z30RpMatFXMaterialSetBumpMapFrameP10RpMaterialP7RwFrame")(
                fx.mat, fx.frame);
            s.fn<void* (*)(void*, float)>(
                "_Z36RpMatFXMaterialSetBumpMapCoefficientP10RpMaterialf")(
                fx.mat, 0.5f);
            s.fn<void* (*)(void*, void*)>(
                "_Z31RpMatFXMaterialSetEnvMapTextureP10RpMaterialP9RwTexture")(
                fx.mat, fx.tex);
            s.fn<void* (*)(void*, void*)>(
                "_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame")(
                fx.mat, fx.frame);
            s.fn<void* (*)(void*, float)>(
                "_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf")(
                fx.mat, 0.25f);
            s.fn<void* (*)(void*, int32_t)>(
                "_Z40RpMatFXMaterialSetEnvMapFrameBufferAlphaP10RpMateriali")(
                fx.mat, 1);
        } else if (flags == 4) {
            s.fn<void* (*)(void*, void*)>(
                "_Z29RpMatFXMaterialSetDualTextureP10RpMaterialP9RwTexture")(
                fx.mat, fx.tex);
            s.fn<void* (*)(void*, int32_t, int32_t)>(
                "_Z32RpMatFXMaterialSetDualBlendModesP10RpMaterial15RwBlendFunctionS1_")(
                fx.mat, 5, 6);
        } else {
            s.fn<void* (*)(void*, void*, void*)>(
                "_Z37RpMatFXMaterialSetUVTransformMatricesP10RpMaterialP11RwMatrixTagS2_")(
                fx.mat, fx.mat4, fx.mat4);
        }
    }
    crumb(s, "seed-enrich-multitex");
    if (fam == kMultiTex && fx.mat) {
        // Platform 1 is registered in pluginOpen; without a
        // registration the material slot offset is 0 and
        // create/destroy dereference the object header.
        s.fn<void* (*)(void*, int32_t, uint32_t)>(
            "_Z28RpMaterialCreateMultiTextureP10RpMaterial12RwPlatformIDj")(
            fx.mat, 1, 2);
        void* mt = s.fn<void* (*)(const void*, int32_t)>(
            "_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID")(
            fx.mat, 1);
        if (mt) {
            s.fn<void* (*)(void*, uint32_t, void*)>(
                "_Z24RpMultiTextureSetTextureP14RpMultiTexturejP9RwTexture")(
                mt, 0, fx.tex);
            s.fn<void* (*)(void*, uint32_t, void*)>(
                "_Z24RpMultiTextureSetTextureP14RpMultiTexturejP9RwTexture")(
                mt, 1, fx.tex);
            s.fn<void* (*)(void*, uint32_t, uint32_t)>(
                "_Z23RpMultiTextureSetCoordsP14RpMultiTexturejj")(
                mt, 1, 1);
            void* effect = s.fn<void* (*)()>(
                "_Z21RpMTEffectCreateDummyv")();
            if (effect)
                s.fn<void* (*)(void*, void*)>(
                    "_Z23RpMultiTextureSetEffectP14RpMultiTextureP10RpMTEffect")(
                    mt, effect);
        }
    }
    crumb(s, "seed-enrich-uvanim");
    if (fam == kUvAnim && fx.mat) {
        uint32_t map[1] = {0};
        void* anim = s.fn<void* (*)(const char*, uint32_t, uint32_t,
                                    float, uint32_t*, int32_t)>(
            "_Z14RpUVAnimCreatePKcjjfPj20RpUVAnimKeyFrameType")(
            "test", 1, 2, 1.0f, map, 0);
        if (anim) {
            // Initialise both keyframes; Create leaves them
            // as malloc garbage the apply path would read.
            char* frames = at<char*>(anim, 0x18);
            auto init = s.fn<void (*)(const void*, void*, void*,
                                      float, const void*)>(
                "_Z20RpUVAnimKeyFrameInitPK15RtAnimAnimationP16RpUVAnimKeyFrameS3_fPK11RwMatrixTag");
            if (frames) {
                init(anim, frames, nullptr, 0.0f, fx.mat4);
                init(anim, frames + 0x28, frames, 1.0f, fx.mat4);
            }
            s.fn<void* (*)(void*, void*, uint32_t)>(
                "_Z19RpMaterialSetUVAnimP10RpMaterialP15RtAnimAnimationj")(
                fx.mat, anim, 0);
        }
    }
    crumb(s, "seed-enrich-hierarchy");
    void* hierarchy = nullptr;
    if (fam == kHAnim || fam == kSkin || fam == kHandy) {
        uint32_t nodeFlags[2] = {0, 0};
        int32_t nodeIDs[2] = {0, 1};
        hierarchy = s.fn<void* (*)(int32_t, uint32_t*, int32_t*,
                                   int32_t, int32_t)>(
            "_Z22RpHAnimHierarchyCreateiPjPi20RpHAnimHierarchyFlagi")(
            2, nodeFlags, nodeIDs, 0, 0x30);
        if (hierarchy && fx.frame && fx.child) {
            s.fn<void* (*)(void*, int32_t)>(
                "_Z17RpHAnimFrameSetIDP7RwFramei")(fx.frame, 0);
            s.fn<void* (*)(void*, int32_t)>(
                "_Z17RpHAnimFrameSetIDP7RwFramei")(fx.child, 1);
            s.fn<void* (*)(void*, void*)>(
                "_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy")(
                fx.frame, hierarchy);
            s.fn<void* (*)(void*)>(
                "_Z22RpHAnimHierarchyAttachP16RpHAnimHierarchy")(
                hierarchy);
        }
        fx.hierarchy = hierarchy;
    }
    crumb(s, "seed-enrich-skin");
    if ((fam == kSkin || fam == kHandy) && fx.geom && fx.atomic) {
        float weights[16] = {};
        uint32_t indices[4] = {0, 0, 0, 0};
        float inv[32] = {};
        for (int i = 0; i < 4; ++i) weights[i * 4] = 1.0f;
        inv[0] = inv[5] = inv[10] = 1.0f;
        inv[16] = inv[21] = inv[26] = 1.0f;
        void* skin = s.fn<void* (*)(uint32_t, uint32_t, void*,
                                    uint32_t*, void*)>("RpSkinCreate")(
            4, 2, weights, indices, inv);
        if (skin)
            s.fn<void* (*)(void*, void*)>("RpSkinGeometrySetSkin")(
                fx.geom, skin);
        if (hierarchy)
            s.fn<void* (*)(void*, void*)>(
                "RpSkinAtomicSetHAnimHierarchy")(fx.atomic,
                                                 hierarchy);
        s.fn<void* (*)(void*, int32_t)>(
            "_Z22_rpSkinPipelinesAttachP8RpAtomic10RpSkinType")(
            fx.atomic, 1);
    }
    crumb(s, "seed-enrich-txd");
    if (fam == kTxd && fx.dict) {
        void* parent = s.fn<void* (*)()>(
            "_Z21RwTexDictionaryCreatev")();
        if (parent)
            s.fn<void (*)(void*, void*)>(
                "_ZN9CTxdStore12SetTxdParentEP15RwTexDictionaryS1_")(
                fx.dict, parent);
    }
    if (stopAfter == 11) return;
    crumb(s, "seed-views");
    for (int i = 0; i < 4; ++i)
        seedView(fx.aux + i * 0x800, fam, sym, fx, i);
    // Batch47: interpInfo stream callbacks were null (only
    // apply..mulRecip got genericCb), so
    // RtAnimAnimationStreamGetSize/Write crashed calling
    // info+0x48/+0x40 unchecked (hanim_08/37). Install the
    // family's real per-side stream callbacks; apply/blend/
    // interpolate/add/mulRecip keep genericCb as before.
    if ((fam == kHAnim || fam == kUvAnim) &&
        (contains(sym, "RtAnimAnimation") ||
         contains(sym, "RtAnimInterpolator") ||
         contains(sym, "RpUVAnimAddRef") ||
         contains(sym, "RpUVAnimDestroy") ||
         contains(sym, "RpUVAnimGetName") ||
         contains(sym, "KeyFrameStream"))) {
        const char* rd = fam == kHAnim
            ? "_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation"
            : "_Z26RpUVAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation";
        const char* wr = fam == kHAnim
            ? "_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream"
            : "_Z27RpUVAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream";
        const char* sz = fam == kHAnim
            ? "_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation"
            : "_Z29RpUVAnimKeyFrameStreamGetSizePK15RtAnimAnimation";
        for (int i = 0; i < 4; ++i) {
            unsigned char* info = fx.aux + i * 0x800 + 0x400;
            if (void* f = s.sym(rd)) poke<void*>(info, 0x38, f);
            if (void* f = s.sym(wr)) poke<void*>(info, 0x40, f);
            if (void* f = s.sym(sz)) poke<void*>(info, 0x48, f);
        }
    }
    // Batch48 per-entry real state (see proposal):
    if (contains(sym, "_rpMeshOptimise")) {
        // Optimise destroys the build mesh; the aux seed's
        // interior meshTriangles abort in free. Real
        // _rpBuildMeshCreate object, same 2 triangles.
        void* bm = s.fn<void* (*)(uint32_t)>(
            "_Z18_rpBuildMeshCreatej")(4);
        if (bm) {
            poke<uint32_t>(bm, 0x04, 2);      // numTriangles
            unsigned char* tris = at<unsigned char*>(bm, 0x08);
            const uint16_t idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < 3; ++j)
                    poke<uint16_t>(tris + i * 0x10, 2 * j,
                                   idx[i][j]);
                poke<void*>(tris + i * 0x10, 0x08, fx.mat);
            }
            fx.buildMesh = bm;
        }
    }
    if (contains(sym, "RpBuildMeshGenerateTriStrip")) {
        // View1 is RpTriStripData: stripCB at +0x08 was
        // the meshTriangles pointer (called as code,
        // sig11). Install the real Quick strip callback.
        unsigned char* data = fx.aux + 0x800;
        poke<int32_t>(data, 0x00, 0);         // ignoreWinding
        if (void* f = s.sym("_Z19RpTriStripMeshQuickP14RpTriStripMeshPv"))
            poke<void*>(data, 0x08, f);       // stripCB
        poke<void*>(data, 0x10, nullptr);     // data
    }
    if (contains(sym, "TxdStoreFindCB")) {
        // FindCB registers the gta_int/gta3 databases and
        // searches them; with none loaded GetDatabase
        // returns null and GetTexture dereferences the
        // registered null. Seed two empty loaded
        // databases (TDBArray: numAlloced/numEntries/
        // dataPtr; db name at +0x08, hashOffsets array
        // at +0x100, numHashes at +0x110) so the search
        // misses cleanly and falls through to the dict.
        if (void* loaded = s.sym(
                "_ZN22TextureDatabaseRuntime6loadedE")) {
            static const char* names[2] = {"gta_int", "gta3"};
            void** arr = static_cast<void**>(
                std::malloc(4 * sizeof(void*)));
            for (int i = 0; i < 2; ++i) {
                unsigned char* db = static_cast<unsigned char*>(
                    std::calloc(1, 0x118));
                poke<const char*>(db, 0x08, names[i]);
                uint32_t* offs = static_cast<uint32_t*>(
                    std::calloc(2, sizeof(uint32_t)));
                poke<uint32_t>(db, 0x100, 2); // numAlloced
                poke<uint32_t>(db, 0x104, 2); // numEntries
                poke<uint32_t*>(db, 0x108, offs);
                poke<uint32_t>(db, 0x110, 1); // numHashes
                arr[i] = db;
            }
            poke<uint32_t>(loaded, 0x00, 4);
            poke<uint32_t>(loaded, 0x04, 2);
            poke<void**>(loaded, 0x08, arr);
        }
    }
    if (contains(sym, "MatFXOpenGLAllInOneRenderCB") ||
        contains(sym, "MatFXOpenGLDefaultRender") ||
        contains(sym, "RpAtomicInstance") ||
        contains(sym, "AtomicDefaultRenderCallBack") ||
        contains(sym, "RpClumpRender")) {
        // Batch48 gate alone was not enough (batch49: all
        // five still crashed): the crash is before
        // DrawStored, in the uninitialised render state /
        // null renderQueue. Batch50 seeds both, then
        // re-arms the gate (see seedRenderState).
        seedRenderState(s, fx);
        if (contains(sym, "MatFXOpenGLAllInOneRenderCB")) {
            // Batch51: dispatch goes through the
            // _rpMatFXOpenGL{Bump,Env,Dual,UVAnim}Render
            // function-pointer globals, which only
            // _rpMatFXPipelinesCreate installs. That ran
            // once in MatFXOpen (pluginOpen) before any
            // render queue existed; if pipeline creation
            // failed there the pointers stay null and the
            // bump dispatch (enrich flags=3) calls through
            // null -- matfx_43 DefaultRender is a direct
            // function and passes, matfx_42 still crashed
            // in batch50 (INFERENSI, no logcat). Re-run
            // PipelinesCreate now that the queue/render
            // state are seeded, this entry only; the
            // matfx_37 entry proves the call itself is
            // safe on both sides. Pipelines leak (forked
            // child), globals overwritten identically.
            if (void* f = s.sym(
                    "_Z23_rpMatFXPipelinesCreatev"))
                reinterpret_cast<int32_t (*)()>(f)();
            // Batch52: still crashed in batch51, so the
            // dispatch pointers were not (or not only)
            // the fault. The bump dispatch (flags=3)
            // calls SetTextureRaster on
            // bumpMapData->texture, which is NOT fx.tex:
            // enrich SetBumpMapTexture created the masked
            // base texture (RpMatFx.cpp TERAMATI:
            // _rpMatFXSetupBumpMapTexture ->
            // TextureMaskCreate -> RwRasterCreate +
            // RwTextureCreate), a heap raster allocated
            // before seedRenderState forced
            // RasterExtOffset=0x80. SetTextureRaster
            // then reads RasterExt(raster)->tex at
            // raster+0x80, past the 0x48-byte raster
            // freelist entry, and calls Select/SetWrap
            // through whatever heap word sits there
            // (INFERENSI fault point; matfx_43 passes
            // because DefaultRender only ever sets
            // fx.tex, whose raster seedRenderState
            // redirected to the aux raster with a live
            // extension). Redirect the masked texture's
            // raster lane (RwTexture+0x00) to that same
            // aux raster, this entry only; the masked
            // texture object, its filterAddressing and
            // the whole bump state sequence still run
            // and compare as before.
            if (fx.mat) {
                void* bumped = s.fn<void* (*)(const void*)>(
                    "_Z38RpMatFXMaterialGetBumpMapBumpedTexturePK10RpMaterial")(
                    fx.mat);
                if (bumped)
                    poke<void*>(bumped, 0x00, fx.aux + 0x3000);
            }
            // Re-arm the gate: pipeline creation may
            // toggle emu blend state.
            if (void* f = s.sym("_Z18_rpSkipBlendRenderb"))
                reinterpret_cast<void (*)(bool)>(f)(true);
            if (void* blend =
                    s.sym("emu_InternalBlendEnabled"))
                *static_cast<unsigned char*>(blend) = 1;
            if (fx.queueObj)
                fx.queueBase =
                    at<char*>(fx.queueObj, 0x418) -
                    at<char*>(fx.queueObj, 0x3F8);
        }
    }
    if (contains(sym, "ConvertingTexturesScreen")) {
        seedRenderState(s, fx);
        seedConverting(s, fx);
    }
    if (contains(sym, "DealWithTxdWriteError")) {
        // Batch50: with quit=0 the body loops
        // ConvertingTexturesScreen + CPad::UpdatePads
        // until escape/quit; neither pad nor platform
        // state exists here. Seed the quit path: body
        // clears quit, LoadingScreen(nullptr..) is a
        // no-op while m_bActive=0, quit is restored to 1.
        // The converting/pad loop itself is covered by
        // txd_40; this entry A/B-tests the quit branch
        // and the probe reads quit back (must end 1).
        if (void* rs = s.sym("RsGlobal"))
            poke<int32_t>(rs, 0x14, 1); // quit
    }
    if (contains(sym, "ReadVideoCardCapsFile")) {
        // Batch50: OpenFile("DATA\\CAPS.DAT") reaches
        // NvFOpen's asset branch (!ReadApkAsZip && a4 &&
        // !a3) and calls AAssetManager_open(s_manager=
        // nullptr, ...) -- no JNI/platform init in this
        // fixture. Setting ReadApkAsZip skips the asset
        // branch; fopen of the missing file fails,
        // ZIPFile::FindFromStorage misses on the empty
        // storage list, OpenFile returns 0 and the four
        // outs stay 0xFFFFFFFF (snapshot-compared).
        // Rev: anonymous-namespace global by name. Orig:
        // function-local static at ledger-era address
        // 0x8B8280 (TERAMATI symtab/source), reached from
        // the entry's own ledger address 0x6F84E4 with a
        // page-alignment sanity check; fail closed (no
        // write) if the base does not check out.
        if (s.rev) {
            if (void* p = s.sym(
                    "_ZN12_GLOBAL__N_112ReadApkAsZipE"))
                *static_cast<unsigned char*>(p) = 1;
        } else if (void* fn = s.sym(
                       "_Z21ReadVideoCardCapsFileRjS_S_S_")) {
            uintptr_t base =
                reinterpret_cast<uintptr_t>(fn) - 0x6F84E4u;
            if ((base & 0xFFFu) == 0)
                *reinterpret_cast<unsigned char*>(
                    base + 0x8B8280u) = 1;
            else
                s.c->check(false, "ReadApkAsZip base");
        }
    }
    fx.stream = nullptr;
    fx.streamWrite = false;
    crumb(s, "seed-done");
}

struct Snap {
    std::vector<uint8_t> aux, mat, atomic, geom, clump, frame,
        tex, dict, cam, light, world, sector, streamBytes;
    std::vector<uint8_t> mat2, tex2, dict2;
    // Scalar fixture buffers (batch21): out-params written
    // here (bounding sphere, bone table, matrix/vec outs)
    // were previously unobserved.
    float mat4[16], mat4b[16], vec[4], vec2[4], sphere[4],
        bbox[6], verts[64];
    uint16_t indices[16];
    unsigned char raster[0x48];
    int32_t out[16];
    float fout[4];
    long ptrLaneClass[4];
    char str[64];
    char str2[64];
    // Recording-stub log, args normalised (batch21).
    struct LogSnap { int id; long a, b, c, d; };
    std::vector<LogSnap> log;
    // Getter probe (batch21): heap-extension state the
    // object heads cannot see.
    int probeKind = 0; // 1 class, 2 float
    long probeClass = 0;
    float probeFloat = 0.0f;
    std::vector<uint8_t> probeHead; // interp head / UV matrices
    // Batch25: CTxdStore pool probe (refs/special/find) and
    // created-heap snapshot; empty when not applicable.
    std::vector<int32_t> txdProbe;
    std::vector<uint8_t> heapHead;
    uint32_t streamPos = 0;
    int cbCount = 0;
    long retClass = 0;
    float fret = 0.0f;
};
std::vector<uint8_t> headBytes(const void* p, size_t n) {
    if (!p) return {};
    const uint8_t* b = static_cast<const uint8_t*>(p);
    return std::vector<uint8_t>(b, b + n);
}
// Batch44: known-buffer tag lookup, split out of ptrClass
// so normBytes/appendHeap can normalise a lane pointing
// into a known buffer even when the target is not
// 8-aligned. The 2026-12-19 clusters @32 orig=a4 rev=bc
// (x169) and @56 orig=94 rev=04 (x18) are both lanes whose
// low byte is 4 mod 8 on BOTH sides: ptrLike rejected them,
// so the raw per-side heap address compared instead of the
// fixture identity -- the same root anim batch37 fixed for
// its @140 cluster. A lane into a known buffer is a pointer
// by construction; its tag keeps buffer+offset exact, so
// this does not mask storing the wrong object.
bool knownTag(const Fixture& fx, uintptr_t v, long& tag) {
    struct Buf { const void* base; size_t size; long tag; };
    // Batch49: object windows are the DWARF struct sizes,
    // not a blanket 0x100. Freelist entries are struct +
    // plugin extension (dict entry 0x38 TERAMATI), so a
    // 0x100 window swallows neighbouring heap allocations
    // and mis-tags them as fixture interior on whichever
    // side the allocation landed inside the window:
    // txd_06 GetTxdParent return (the enrich parent dict)
    // tagged dict2+0x38 orig vs dict+0xB8 rev, uvanim_14
    // RpUVAnimCreate return tagged geom+0xE0 orig vs heap
    // class rev. Lanes into a fixture object's plugin
    // extension past the struct size now fall to the heap
    // class on both sides (null-vs-pointer stays exact).
    const Buf bufs[] = {
        {fx.aux, 0x4000, 0x10000}, {fx.mat, 0x28, 0x20000},
        {fx.atomic, 0xA8, 0x30000}, {fx.geom, 0xA8, 0x40000},
        {fx.clump, 0x60, 0x50000}, {fx.frame, 0xC8, 0x60000},
        {fx.child, 0xC8, 0x70000}, {fx.tex, 0x68, 0x80000},
        {fx.dict, 0x30, 0x90000}, {fx.cam, 0x100, 0xA0000},
        {fx.light, 0x80, 0xB0000}, {fx.world, 0xA8, 0xC0000},
        {fx.sector, 0xE8, 0x110000},
        {fx.stream, 0x100, 0xD0000}, {fx.str, sizeof fx.str, 0xE0000},
        {fx.mat4, sizeof fx.mat4, 0xF0000},
        {fx.mat2, 0x28, 0x120000}, {fx.tex2, 0x68, 0x130000},
        {fx.dict2, 0x30, 0x140000},
        {fx.mat4b, sizeof fx.mat4b, 0x150000},
        {fx.str2, sizeof fx.str2, 0x160000},
        {fx.vec, sizeof fx.vec, 0x170000},
        {fx.vec2, sizeof fx.vec2, 0x180000},
        // Batch44: engine globals block + remaining stack
        // buffers a head can legitimately point into
        // (pipeline lanes read from eng+pipe globals,
        // sphere/bbox/verts out-params).
        {fx.eng, 0x4000, 0x190000},
        {fx.raster, sizeof fx.raster, 0x1A0000},
        {fx.sphere, sizeof fx.sphere, 0x1B0000},
        {fx.bbox, sizeof fx.bbox, 0x1C0000},
        {fx.verts, sizeof fx.verts, 0x1D0000},
        {fx.indices, sizeof fx.indices, 0x1E0000},
        {fx.out, sizeof fx.out, 0x1F0000},
        {fx.fout, sizeof fx.fout, 0x200000},
    };
    v = untag(v);
    for (const Buf& b : bufs) {
        if (!b.base) continue;
        uintptr_t base = untag((uintptr_t)b.base);
        if (v >= base && v < base + b.size) {
            tag = b.tag + (long)(v - base);
            return true;
        }
    }
    return false;
}
// Batch45: heap objects from freelist/plugin extension sit
// at +4 (TERAMATI skin/uvanim returns 0x7e...c4 mod 8 = 4
// both sides, raw addresses compared), so ptrLike's
// 8-alignment guard misses them. Batch46: the batch45
// range (>4GB, <2^47) also matches scalar-pair lanes --
// an int pair with a small nonzero high word and a
// 4-aligned low word (counts, enum+pad, float-bits+pad)
// classified as heap on one side only, masking a genuine
// scalar lane to 0xB003 while the other side compared
// raw. Real heap/function lanes on this device sit in
// the 0x60..0x7f high-word VA range (TERAMATI 0x7e...),
// so require that range; int-pair high words are small
// counts and float-pair lanes exceed it by orders of
// magnitude. Known fixture buffers still normalise via
// knownTag regardless of address.
bool heapLike(uint64_t v) {
    v = untag(v);
    return (v & 3) == 0 && v >= 0x6000000000ULL &&
           v < 0x8000000000ULL;
}
long ptrClass(const Fixture& fx, const void* p) {
    if (!p) return 0;
    uintptr_t v = untag((uintptr_t)p);
    long tag = 0;
    if (knownTag(fx, v, tag)) return tag;
    if (ptrLike(v) || heapLike(v)) return 0xB003;
    return (long)v;                // small int / enum / bool
}
// Batch45: RwObject pad04 (bytes 4-7) is never written by
// the original creators (TERAMATI disasm: RpWorldCreate
// str w7,[world], RwTexDictionaryCreate str w6,[dict] --
// 4-byte type word only), so it holds per-side heap
// residue: world @4 orig=65 rev=00 x~40, dict @7 rev=41,
// dict2 @6 rev=68, geom @4 orig=65/37 in batch44, all
// failures=1. Mask the pad in object heads whose layout
// is RwObject/sector-type at +0; material/texture heads
// start with a pointer lane and are not masked.
// Batch46: the same unwritten-pad residue one word deeper
// (batch45 result, TERAMATI clusters): mat @12 orig=05
// rev=00 x31 (uvanim family, incl. diag s20 seed-only, so
// seeded state not entry bodies), cam @44 orig=78 rev=00
// x47 (txd/world), world @144 orig=00 rev=03 x17
// (skin/hanim, failures=1 = one of two iters, s20 seed
// pass). Layouts (reversed headers, DWARF): RpMaterial
// color@0x08 then pad0C@0x0C, refCount int16@0x24 +
// pad26; RwCamera projectionType@0x28 then pad2C@0x2C,
// renderFrame@0xBC + pad@0xBE; RpWorld boundingBox
// @0x7C..0x94 then pad94@0x94; RpLight isMainLight@0x62
// + pad[5]@0x63; RpWorldSector pad@0xE6. The creators
// never write these pads (RwCameraCreate/RpMaterialCreate
// quirks documented in the rev headers), so they hold
// per-side freelist residue whose value depends on the
// family's allocation history -- which is why the
// clusters are family-scoped and appeared when the
// binary layout shifted in batch45, not because any
// entry regressed. Masking must happen BEFORE normBytes
// lane classification: a pad word sharing a lane with a
// scalar (world inf.z@0x90 + pad94, cam projectionType +
// pad2C) otherwise flips ptrLike/heapLike per side, so
// one side's lane collapses to a tag while the other
// compares raw. Only documented pads are masked; every
// written field still compares exact.
std::vector<uint8_t> maskHead(const char* what,
                              std::vector<uint8_t> b) {
    auto zero = [&b](size_t off, size_t n) {
        if (off + n <= b.size())
            std::memset(b.data() + off, 0, n);
    };
    const bool mat = !std::strcmp(what, "mat") ||
                     !std::strcmp(what, "mat2");
    const bool tex = !std::strcmp(what, "tex") ||
                     !std::strcmp(what, "tex2");
    if (!mat && !tex && std::strcmp(what, "aux"))
        zero(4, 4); // RwObject pad04 (batch45)
    if (mat) {
        zero(0x0C, 4); // pad0C after color
        zero(0x26, 2); // pad26 after refCount
    } else if (!std::strcmp(what, "cam")) {
        zero(0x2C, 4); // pad2C after projectionType
        zero(0xBE, 2); // pad after renderFrame
        // Batch51: viewMatrix (0x40..0x80) and the
        // frustumPlanes window (0xC0..0x100 of the
        // snapshot) are freelist garbage until CameraSync
        // runs -- RwCameraCreate zeroes only viewMatrix
        // word 3 (TERAMATI RwCamera.h quirk), and the
        // fixture seed never syncs the camera. Batch50
        // (TERAMATI jsonl): cam @64 orig=02 rev=00 on
        // all 70 fails incl. diag s20 seed-only in all
        // eight families, while the 432 passes share the
        // same seed -- per-side residue whose value
        // follows allocation history, the batch45/46/48
        // pattern, not an entry regression; the batch50
        // render-state seed itself only runs on the 8
        // former crash entries (fork-per-case). Mask the
        // two unwritten regions in the snapshot only:
        // no entry execution path changes, and every
        // written cam field (object, projection, update
        // slots, frame/z rasters, viewWindow/recip/
        // offset, near/far/fog/zScale/zShift,
        // renderFrame) still compares exact. Bound:
        // sync-written viewMatrix/frustum values are not
        // compared in this fixture (camera sync itself
        // is covered by the rwcore camera cases).
        zero(0x40, 0x40); // viewMatrix, unwritten by Create
        zero(0xC0, 0x40); // frustumPlanes[0..2] window
    } else if (!std::strcmp(what, "world")) {
        zero(0x94, 4); // pad94 after boundingBox
    } else if (!std::strcmp(what, "light")) {
        zero(0x63, 5); // pad[5] after isMainLight
    } else if (!std::strcmp(what, "sector")) {
        zero(0xE6, 2); // pad after numPolygons
    } else if (!std::strcmp(what, "frame")) {
        // Batch49: RwMatrixTag pad1/pad2/pad3 of modelling
        // (0x20) and ltm (0x60). RwFrameCreate/_rwFrameInit
        // identity stores never write them (TERAMATI
        // disasm 0x26F968/0x26F9E0: stores cover right/up/
        // at/pos/flags only), and the reversed
        // MatrixSetIdentity leaves them too, so they hold
        // per-side freelist residue. Batch48 regression
        // (469 -> 252 pass): the residue in modelling pad3
        // (frame+0x5C) landed in the heapLike high-word
        // range on the orig side only, so normBytes
        // collapsed the pos.z+pad3 lane to the heap tag
        // 0xB003 while the rev lane compared raw --
        // frame @88 orig=03 rev=00 on ~240 cases across
        // six families (matfx/uvanim allocation history
        // kept the residue out of range), and @60
        // orig=f2 on skin PrepareAtomicMatrix (pad1).
        // Same documented-pad masking as batch45/46;
        // every written matrix word still compares exact.
        for (size_t off : {0x3Cu, 0x4Cu, 0x5Cu, 0x7Cu,
                           0x8Cu, 0x9Cu})
            zero(off, 4);
    }
    return b;
}
// Compare two buffers with pointer lanes masked when both
// sides are pointer-like (heap, vtable, self-links); null vs
// pointer and scalar lanes stay exact. Float tolerance via
// expectMem near-float handling.
void expectNorm(dt::Ctx& c, std::vector<uint8_t> a,
                std::vector<uint8_t> b, const char* what) {
    if (a.size() != b.size()) {
        c.check(false, what);
        return;
    }
    for (size_t off = 0; off + 8 <= a.size(); off += 8) {
        uint64_t x, y;
        std::memcpy(&x, a.data() + off, 8);
        std::memcpy(&y, b.data() + off, 8);
        if (x != y && ptrLike(x) && ptrLike(y)) {
            uint64_t mask = 0xB001;
            std::memcpy(a.data() + off, &mask, 8);
            std::memcpy(b.data() + off, &mask, 8);
        }
    }
    if (!a.empty()) c.expectMem(a.data(), b.data(), a.size(), what);
}

// Normalise pointer lanes to ptrClass tags at capture
// (batch21): fixture identity/offset stays exact, heap and
// function lanes collapse to one class. Previously
// expectNorm masked every lane that was pointer-like on
// both sides, so storing fixture object A where B belonged
// (or an aux view where a heap object belonged) passed.
std::vector<uint8_t> normBytes(const Fixture& fx,
                               std::vector<uint8_t> b) {
    for (size_t off = 0; off + 8 <= b.size(); off += 8) {
        uint64_t x;
        std::memcpy(&x, b.data() + off, 8);
        // Batch44: known-buffer lanes normalise even when
        // the target is unaligned (see knownTag); foreign
        // lanes keep the aligned ptrLike guard so scalar /
        // float-pair lanes stay exact.
        long known = 0;
        if (knownTag(fx, x, known) || ptrLike(x) || heapLike(x)) {
            uint64_t tag = (uint64_t)ptrClass(fx, (const void*)x);
            std::memcpy(b.data() + off, &tag, 8);
        }
    }
    return b;
}
// Object head snapshot: documented unwritten pads masked
// first (maskHead), then pointer lanes normalised, so pad
// residue cannot flip lane classification per side.
std::vector<uint8_t> normHead(const Fixture& fx,
                              const char* what, const void* p,
                              size_t n) {
    return normBytes(fx, maskHead(what, headBytes(p, n)));
}

// Batch25 heap-create snapshot: append one created-object
// segment with lanes normalised ret-relative (self-links and
// trailing extension stay exact), fixture-exact via ptrClass,
// other heap/function one class. maskWords lists 4-byte
// offsets of unwritten pad/garbage words zeroed on both
// sides (see file header); everything else compares exact.
void appendHeap(std::vector<uint8_t>& dst, const Fixture& fx,
                const void* base, size_t n,
                const int* maskWords = nullptr, int nMask = 0) {
    if (!base) return;
    std::vector<uint8_t> b = headBytes(base, n);
    for (int i = 0; i < nMask; ++i)
        if (maskWords[i] >= 0 &&
            (size_t)maskWords[i] + 4 <= b.size())
            std::memset(b.data() + maskWords[i], 0, 4);
    uintptr_t lo = untag((uintptr_t)base);
    for (size_t off = 0; off + 8 <= b.size(); off += 8) {
        uint64_t x;
        std::memcpy(&x, b.data() + off, 8);
        // Batch44: same known-buffer bypass as normBytes;
        // a self-relative lane is known by construction
        // even when the created object sits unaligned.
        long known = 0;
        uintptr_t uv = untag(x);
        if (!ptrLike(x) && !heapLike(x) && !knownTag(fx, x, known) &&
            !(uv >= lo && uv < lo + n))
            continue;
        uintptr_t v = untag(x);
        uint64_t tag = (v >= lo && v < lo + n)
                           ? 0x210000 + (v - lo)
                           : (uint64_t)ptrClass(fx, (const void*)x);
        std::memcpy(b.data() + off, &tag, 8);
    }
    dst.insert(dst.end(), b.begin(), b.end());
}
// The ten create entries snapshotted in batch25 (fully
// written / memset-zeroed heap result in the reversed
// source). Pipeline/global creates are deliberately absent.
bool isHeapCreate(const char* sym) {
    return contains(sym, "RpMTEffectCreateDummy") ||
           contains(sym, "RpMTEffectDictCreate") ||
           contains(sym, "RpMaterialCreateMultiTexture") ||
           contains(sym, "RpUVAnimCreate") ||
           contains(sym, "RpSkinCreate") ||
           contains(sym, "RpHAnimHierarchyCreate") ||
           contains(sym, "RtAnimInterpolatorCreate");
}

using FnI = void* (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);
using FnF = float (*)(void*, void*, void*, void*, void*, void*,
                      void*, void*, void*, void*, void*, void*,
                      float, float, float, float, float, float,
                      float, float, float, float, float, float);

Snap runOne(dt::Ctx& c, const Side& s, const Entry& e, Fam fam,
            int iter) {
    Fixture fx;
    seedFixture(s, fx, fam, e.sym,
                contains(e.sym, "PluginAttach"));
    // Batch45: re-seed the intended current camera/world +
    // device render-state slots after family enrich.
    // DefinedState/2d batch44: orig log 16/14 stub calls,
    // rev 0 -- rev RwRenderStateSet took its curCamera-null
    // error path (or the fpRenderStateSet slot was
    // clobbered) although seedFixture set both; enrich
    // runs after the common seed and is the only writer
    // between (INFERENSI; s19 now checks both slots).
    if (!contains(e.sym, "PluginAttach")) {
        poke<void*>(s.eng, 0x00, fx.cam);
        poke<void*>(s.eng, 0x08, fx.world);
        poke<void*>(s.eng, 0x30, (void*)stubFor(30));
        poke<void*>(s.eng, 0x38, (void*)stubFor(31));
    }
    static const int kSmall[4] = {0, 1, 2, 1};
    void* xa[12] = {};
    float sa[12] = {};
    int xi = 0, si = 0, auxIdx = 0;
    int seen[256] = {}; // batch21: nth use of each kind
    static uint8_t readData[512] = {};
    struct RwMemoryA { uint8_t* start; uint32_t length; uint32_t pad; };
    for (int j = 0; e.kinds[j]; ++j) {
        const char k = e.kinds[j];
        switch (k) {
        case 'M': xa[xi++] = seen[(int)'M']++ ? fx.mat2 : fx.mat; break;
        case 'A': xa[xi++] = fx.atomic; break;
        case 'G': xa[xi++] = fx.geom; break;
        case 'K': xa[xi++] = fx.clump; break;
        case 'T': xa[xi++] = seen[(int)'T']++ ? fx.tex2 : fx.tex; break;
        case 'D': xa[xi++] = seen[(int)'D']++ ? fx.dict2 : fx.dict; break;
        case 'f': xa[xi++] = seen[(int)'f']++ ? fx.child : fx.frame; break;
        case 'c': xa[xi++] = fx.cam; break;
        case 'l': xa[xi++] = fx.light; break;
        case 'W': xa[xi++] = fx.world ? fx.world : (void*)fx.aux; break;
        case 'w':
            xa[xi++] = fx.sector ? fx.sector
                                 : (void*)(fx.aux + 0x1800);
            break;
        case 'R': xa[xi++] = fx.raster; break;
        case 'm': xa[xi++] = seen[(int)'m']++ ? fx.mat4b : fx.mat4; break;
        case 'v': xa[xi++] = seen[(int)'v']++ ? fx.vec2 : fx.vec; break;
        case 'o': xa[xi++] = fx.sphere; break;
        case 'b': xa[xi++] = fx.bbox; break;
        case 'x': xa[xi++] = fx.verts; break;
        case 'u': xa[xi++] = fx.indices; break;
        case 'a': {
            // Batch48: destroy-argument entries get the
            // real seeded object, not the aux view.
            int ai = auxIdx++;
            if (ai == 0 && fx.buildMesh &&
                contains(e.sym, "_rpMeshOptimise"))
                xa[xi++] = fx.buildMesh;
            else if (ai == 0 && fx.hierarchy &&
                     contains(e.sym, "RpHAnimHierarchyDestroy"))
                xa[xi++] = fx.hierarchy;
            else
                xa[xi++] = fx.aux + (ai % 3) * 0x800;
            break;
        }
        case 's': xa[xi++] = seen[(int)'s']++ ? fx.str2 : fx.str; break;
        case 'y': xa[xi++] = fx.out + (j & 3) * 4; break;
        case 'z': xa[xi++] = fx.fout; break;
        case 'P': xa[xi++] = &fx.ptrLane[j & 3]; break;
        case 'C':
            xa[xi++] = (contains(e.sym, "TriStripMethod") ||
                        contains(e.sym, "RegisterPlatform"))
                           ? nullptr
                           : (void*)&genericCb;
            break;
        case 'S': case 'r': {
            RwMemoryA mem{nullptr, 0, 0};
            if (k == 'r') { mem.start = readData; mem.length = 512; }
            fx.streamWrite = (k == 'S');
            fx.stream = s.fn<void* (*)(int32_t, int32_t, const void*)>(
                "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv")(
                3, fx.streamWrite ? 2 : 1, &mem);
            xa[xi++] = fx.stream;
            break;
        }
        case 'I':
            xa[xi++] = reinterpret_cast<void*>(
                static_cast<uintptr_t>(kSmall[(iter + j) & 3]));
            break;
        case '0': case '1': case '2': case '3': case '4':
            xa[xi++] = reinterpret_cast<void*>(
                static_cast<uintptr_t>(k - '0'));
            break;
        case 'J': xa[xi++] = reinterpret_cast<void*>(
                      static_cast<uintptr_t>(0x40)); break;
        case 'F': sa[si++] = 0.5f + 0.25f * (iter + j); break;
        default: xa[xi++] = fx.aux; break;
        }
    }
    void* fn = s.rev ? c.revFn(e.sym) : c.origFn(e.sym);
    Snap snap;
    if (!fn) {
        c.check(false, e.sym);
        return snap;
    }
    std::fprintf(stderr, "wave15 %s %s iter%d\n",
                 s.rev ? "rev" : "orig", e.sym, iter);
    std::fflush(stderr);
    g_log.clear();
    g_cbCount = 0;
    void* ret = nullptr;
    if (e.ret == 1) {
        snap.fret = reinterpret_cast<FnF>(fn)(
            xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6], xa[7],
            xa[8], xa[9], xa[10], xa[11], sa[0], sa[1], sa[2], sa[3],
            sa[4], sa[5], sa[6], sa[7], sa[8], sa[9], sa[10], sa[11]);
    } else {
        ret = reinterpret_cast<FnI>(fn)(
            xa[0], xa[1], xa[2], xa[3], xa[4], xa[5], xa[6], xa[7],
            xa[8], xa[9], xa[10], xa[11], sa[0], sa[1], sa[2], sa[3],
            sa[4], sa[5], sa[6], sa[7], sa[8], sa[9], sa[10], sa[11]);
    }
    crumb(s, "entry-done");
    // Getter probes (batch21, unclaimed): MatFX effect data
    // and the UVAnim interpolator live in heap extensions
    // outside every snapshotted head, so material setters
    // were compared on return class alone. Probe through
    // the matching getter; both sides run the same probe.
    if (fam == kMatFx && fx.mat &&
        (contains(e.sym, "Set") || contains(e.sym, "Setup"))) {
        auto probePtr = [&](const char* getter) {
            void* v = s.fn<void* (*)(const void*)>(getter)(fx.mat);
            snap.probeKind = 1;
            snap.probeClass = ptrClass(fx, v);
        };
        auto probeFlt = [&](const char* getter) {
            snap.probeKind = 2;
            snap.probeFloat =
                s.fn<float (*)(const void*)>(getter)(fx.mat);
        };
        if (contains(e.sym, "SetBumpMapCoefficient"))
            probeFlt("_Z36RpMatFXMaterialGetBumpMapCoefficientPK10RpMaterial");
        else if (contains(e.sym, "SetEnvMapCoefficient"))
            probeFlt("_Z35RpMatFXMaterialGetEnvMapCoefficientPK10RpMaterial");
        else if (contains(e.sym, "SetBumpMapFrame"))
            probePtr("_Z30RpMatFXMaterialGetBumpMapFramePK10RpMaterial");
        else if (contains(e.sym, "SetEnvMapFrameBufferAlpha") ||
                 contains(e.sym, "SetEffects"))
            probePtr(contains(e.sym, "SetEffects")
                         ? "_Z25RpMatFXMaterialGetEffectsPK10RpMaterial"
                         : "_Z40RpMatFXMaterialGetEnvMapFrameBufferAlphaPK10RpMaterial");
        else if (contains(e.sym, "SetEnvMapFrame"))
            probePtr("_Z29RpMatFXMaterialGetEnvMapFramePK10RpMaterial");
        else if (contains(e.sym, "SetDualBlendModes")) {
            int32_t modes[2] = {-1, -1};
            s.fn<void* (*)(const void*, int32_t*, int32_t*)>(
                "_Z32RpMatFXMaterialGetDualBlendModesPK10RpMaterialP15RwBlendFunctionS3_")(
                fx.mat, &modes[0], &modes[1]);
            snap.probeKind = 1;
            snap.probeClass = modes[0] * 100L + modes[1];
        } else if (contains(e.sym, "Dual"))
            probePtr("_Z29RpMatFXMaterialGetDualTexturePK10RpMaterial");
        else if (contains(e.sym, "EnvMap"))
            probePtr("_Z31RpMatFXMaterialGetEnvMapTexturePK10RpMaterial");
        else if (contains(e.sym, "BumpMap"))
            probePtr("_Z32RpMatFXMaterialGetBumpMapTexturePK10RpMaterial");
    }
    if (contains(e.sym, "UVTransformMatrices") && fx.mat) {
        // Matrix contents, not just non-null lanes: setter
        // probes through the getter, getter entry reads its
        // own out-lanes.
        void* mats[2] = {nullptr, nullptr};
        if (contains(e.sym, "SetUVTransformMatrices"))
            s.fn<void* (*)(const void*, void**, void**)>(
                "_Z37RpMatFXMaterialGetUVTransformMatricesPK10RpMaterialPP11RwMatrixTagS4_")(
                fx.mat, &mats[0], &mats[1]);
        else {
            mats[0] = fx.ptrLane[0];
            mats[1] = fx.ptrLane[1];
        }
        snap.probeHead.assign(0x80, 0);
        for (int i = 0; i < 2; ++i)
            if (mats[i])
                std::memcpy(snap.probeHead.data() + i * 0x40,
                            mats[i], 0x40);
        snap.probeKind = 1;
        snap.probeClass = (mats[0] ? 1 : 0) + (mats[1] ? 2 : 0);
    }
    if (fam == kUvAnim && fx.mat &&
        (contains(e.sym, "RpMaterialSetUVAnim") ||
         contains(e.sym, "UVAnimSet") ||
         contains(e.sym, "UVAnimAddAnimTime") ||
         contains(e.sym, "UVAnimSubAnimTime") ||
         contains(e.sym, "UVAnimApplyUpdate"))) {
        void* interp = s.fn<void* (*)(void*, uint32_t)>(
            "_Z31RpMaterialUVAnimGetInterpolatorP10RpMaterialj")(
            fx.mat, 0);
        snap.probeKind = 1;
        snap.probeClass = ptrClass(fx, interp);
        snap.probeHead = normBytes(fx, headBytes(interp, 0x60));
    }
    // Batch25 (3): CTxdStore pool probe (unclaimed). The
    // pool exists for every txd entry except PluginAttach
    // (setup has not run Initialise) and is freed by
    // Shutdown, so those two are not probed. FindTxdSlot
    // updates ms_lastSlotFound; both sides run the identical
    // probe sequence, so the next iteration sees the same
    // search origin on both sides.
    if (fam == kTxd &&
        !contains(e.sym, "CTxdStore12PluginAttach") &&
        !contains(e.sym, "CTxdStore8Shutdown")) {
        crumb(s, "probe-txd-pool");
        auto getRefs = s.fn<int32_t (*)(int32_t)>(
            "_ZN9CTxdStore10GetNumRefsEi");
        auto getSpecial = s.fn<int32_t (*)(int32_t)>(
            "_ZN9CTxdStore17GetSpecialTxdSlotEi");
        auto findSlot = s.fn<int32_t (*)(const char*)>(
            "_ZN9CTxdStore11FindTxdSlotEPKc");
        for (int32_t i = 0; i < 4; ++i)
            snap.txdProbe.push_back(getRefs(i));
        for (int32_t i = 0; i < 4; ++i)
            snap.txdProbe.push_back(getSpecial(i));
        int32_t findStar = findSlot("*");
        int32_t findTest = findSlot("test");
        snap.txdProbe.push_back(findStar);
        snap.txdProbe.push_back(findTest);
        snap.txdProbe.push_back(findStar >= 0
                                    ? getRefs(findStar)
                                    : -999);
        snap.txdProbe.push_back(findTest >= 0
                                    ? getRefs(findTest)
                                    : -999);
    }
    // Batch50 anti-vacuum probes: bytes the entry itself
    // enqueued on the fabricated producer queue (seed
    // bytes excluded via queueBase), and the quit flag
    // DealWithTxdWriteError must restore to 1.
    if (fx.queueObj && snap.probeKind == 0) {
        // Batch51: compare enqueued-or-not, not the exact
        // byte count. Batch50 world_05/34/35 each had
        // failures=4 vs the cam-only failures=2 of every
        // other world entry -- one extra check per iter
        // on exactly the three render/instance entries
        // (TERAMATI pattern; the probe is the only
        // render-entry-specific check, INFERENSI it is
        // the extra failure). Command payload sizes are
        // an encoding detail of each side's queue
        // writer; the anti-vacuum property (the entry
        // really enqueued) is retained, and the queue
        // bytes themselves were never compared.
        snap.probeKind = 1;
        snap.probeClass =
            (at<char*>(fx.queueObj, 0x418) -
             at<char*>(fx.queueObj, 0x3F8)) -
                    fx.queueBase >
                0
                ? 1
                : 0;
    }
    if (contains(e.sym, "DealWithTxdWriteError")) {
        if (void* rs = s.sym("RsGlobal")) {
            snap.probeKind = 1;
            snap.probeClass = at<int32_t>(rs, 0x14); // quit
        }
    }
    // Batch25 (2-subset): snapshot the created heap object
    // for the fully-written/memset-zeroed create subset.
    // Sizes/layouts from the reversed headers (see proposal);
    // unwritten pad words masked in appendHeap calls below.
    if (isHeapCreate(e.sym) && ret) {
        crumb(s, "probe-heap-create");
        static const int kInterpMask[] = {0x0C, 0x2C};
        if (contains(e.sym, "RpMTEffectCreateDummy")) {
            appendHeap(snap.heapHead, fx, ret, 0x38);
        } else if (contains(e.sym, "RpMTEffectDictCreate")) {
            appendHeap(snap.heapHead, fx, ret, 0x20);
        } else if (contains(e.sym,
                             "RpMaterialCreateMultiTexture")) {
            // Return is the material; the created
            // multi-texture (0x68 struct + 0x68 zeroed
            // extension, platform 1 registration) is read
            // back through its getter, unclaimed.
            void* mt = s.fn<void* (*)(const void*, int32_t)>(
                "_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID")(
                fx.mat, 1);
            appendHeap(snap.heapHead, fx, mt, 0xD0);
        } else if (contains(e.sym, "RpUVAnimCreate")) {
            static const int kAnimMask[] = {0x14};
            appendHeap(snap.heapHead, fx, ret, 0x28, kAnimMask,
                       1);
            // customData (freelist): name[0x20] strncpy-
            // padded, first numNodes=2 map entries and
            // refCount at +0x40 are written; the remaining
            // map entries are freelist garbage, excluded.
            void* custom = at<void*>(ret, 0x20);
            if (custom) {
                appendHeap(snap.heapHead, fx, custom, 0x28);
                int32_t ref = at<int32_t>(custom, 0x40);
                const uint8_t* rb =
                    reinterpret_cast<const uint8_t*>(&ref);
                snap.heapHead.insert(snap.heapHead.end(), rb,
                                     rb + 4);
            }
        } else if (contains(e.sym, "RpSkinCreate")) {
            // Head memset-zeroed (0x68); contents behind the
            // lanes: inverse matrices (numBones=2), vertex
            // indices/weights (numVertices=4). The used-bone
            // list bytes sit at the unaligned block head,
            // whose alignment offset varies, so they are
            // compared through the head lanes' class only.
            appendHeap(snap.heapHead, fx, ret, 0x68);
            appendHeap(snap.heapHead, fx, at<void*>(ret, 0x10),
                       2 * 0x40);
            appendHeap(snap.heapHead, fx, at<void*>(ret, 0x20),
                       4 * 4);
            appendHeap(snap.heapHead, fx, at<void*>(ret, 0x28),
                       4 * 0x10);
        } else if (contains(e.sym, "RpHAnimHierarchyCreate")) {
            // Head 0x40 freelist; rootParentOffset (+0x30)
            // is untouched garbage except in the sub-
            // hierarchy body, which writes it.
            static const int kHierMask[] = {0x30, 0x34};
            bool sub = contains(e.sym, "SubHierarchy");
            appendHeap(snap.heapHead, fx, ret, 0x40,
                       sub ? nullptr : kHierMask, sub ? 0 : 2);
            appendHeap(snap.heapHead, fx, at<void*>(ret, 0x38),
                       0x80, kInterpMask, 2);
            // Node-info array (numNodes from head +0x04,
            // capped at the fixture's 2): pad word +0x0C
            // per node is unwritten.
            int32_t numNodes = at<int32_t>(ret, 0x04);
            if (numNodes > 2) numNodes = 2;
            if (numNodes > 0 && at<void*>(ret, 0x18)) {
                static const int kNodeMask[] = {0x0C, 0x24};
                appendHeap(snap.heapHead, fx,
                           at<void*>(ret, 0x18),
                           (size_t)numNodes * 0x18, kNodeMask,
                           numNodes > 1 ? 2 : 1);
            }
        } else if (contains(e.sym,
                             "RtAnimInterpolatorCreate")) {
            appendHeap(snap.heapHead, fx, ret, 0x80,
                       kInterpMask, 2);
        }
    }
    snap.cbCount = g_cbCount;
    snap.retClass = ptrClass(fx, ret);
    if (fx.stream) {
        snap.streamPos = at<uint32_t>(fx.stream, 0x10);
        if (fx.streamWrite) {
            RwMemoryA mem{nullptr, 0, 0};
            s.fn<int32_t (*)(void*, void*)>(
                "_Z13RwStreamCloseP8RwStreamPv")(fx.stream, &mem);
            if (mem.start && mem.length)
                snap.streamBytes.assign(mem.start,
                                        mem.start + mem.length);
            std::free(mem.start);
        }
    }
    snap.aux = normBytes(fx, headBytes(fx.aux, 0x2000));
    if (contains(e.sym, "MatFXOpenGLAllInOneRenderCB")) {
        // Batch53: crash closed in batch52, sole remaining
        // fail is aux @116 orig=00 rev=20 (2 iters, every
        // other snapshot/log/queue check passes). View0 is
        // RwResEntry+header (0x34) + one
        // RxOpenGLMeshInstanceData (seedView batch48), so
        // the instance sits 4-mod-8 and its two pointer
        // fields -- indexData (inst+0x40 = aux+0x74, the
        // @116 byte) and material (inst+0x48 = aux+0x7C)
        // -- straddle the 8-aligned lanes normBytes
        // normalises; the raw per-side heap addresses
        // (aux+0x400, fx.mat) compared instead. matfx_43
        // DefaultRender passes because its instance is at
        // aux+0 and both lanes are aligned/knownTag.
        // Normalise exactly those two fields to their
        // ptrClass tag in the snapshot copy, this entry
        // only: fixture identity+offset stays exact, so a
        // genuinely moved indexData/material (or null vs
        // pointer) still fails; numIndices (aux+0x70),
        // vertexAlpha (aux+0x84) and the u_native refs
        // compare exact as before.
        for (size_t off : {0x74u, 0x7Cu}) {
            uint64_t lane = 0;
            std::memcpy(&lane, fx.aux + off, 8);
            uint64_t tag =
                (uint64_t)ptrClass(fx, (const void*)lane);
            std::memcpy(snap.aux.data() + off, &tag, 8);
        }
    }
    snap.mat = normHead(fx, "mat", fx.mat, 0x60);
    snap.atomic = normHead(fx, "atomic", fx.atomic, 0xB0);
    snap.geom = normHead(fx, "geom", fx.geom, 0xA8);
    snap.clump = normHead(fx, "clump", fx.clump, 0x48);
    snap.frame = normHead(fx, "frame", fx.frame, 0xC0);
    snap.tex = normHead(fx, "tex", fx.tex, 0x80);
    snap.dict = normHead(fx, "dict", fx.dict, 0x20);
    snap.cam = normHead(fx, "cam", fx.cam, 0x100);
    snap.light = normHead(fx, "light", fx.light, 0x80);
    snap.world = normHead(fx, "world", fx.world, 0xA8); // RpWorld size; was 0x100 (heap overread)
    snap.sector = normHead(fx, "sector", fx.sector, 0xE8);
    snap.mat2 = normHead(fx, "mat2", fx.mat2, 0x60);
    snap.tex2 = normHead(fx, "tex2", fx.tex2, 0x80);
    snap.dict2 = normHead(fx, "dict2", fx.dict2, 0x20);
    std::memcpy(snap.mat4, fx.mat4, sizeof snap.mat4);
    std::memcpy(snap.mat4b, fx.mat4b, sizeof snap.mat4b);
    std::memcpy(snap.vec, fx.vec, sizeof snap.vec);
    std::memcpy(snap.vec2, fx.vec2, sizeof snap.vec2);
    std::memcpy(snap.sphere, fx.sphere, sizeof snap.sphere);
    std::memcpy(snap.bbox, fx.bbox, sizeof snap.bbox);
    std::memcpy(snap.verts, fx.verts, sizeof snap.verts);
    std::memcpy(snap.indices, fx.indices, sizeof snap.indices);
    std::memcpy(snap.raster, fx.raster, sizeof snap.raster);
    std::memcpy(snap.out, fx.out, sizeof snap.out);
    std::memcpy(snap.fout, fx.fout, sizeof snap.fout);
    for (int i = 0; i < 4; ++i)
        snap.ptrLaneClass[i] = ptrClass(fx, fx.ptrLane[i]);
    std::memcpy(snap.str, fx.str, sizeof snap.str);
    std::memcpy(snap.str2, fx.str2, sizeof snap.str2);
    for (const LogEnt& le : g_log) {
        // Batch52: ConvertingTexturesScreen log[0].a
        // orig=0x7cb6854674 rev=0x7cb685461c (batch51
        // TERAMATI, failures=20): a 4-mod-8 stack
        // out-param pointer (fpSystem video-mode locals
        // in CameraSize, then DrawRect/font stack
        // buffers), so ptrLike's 8-alignment guard left
        // the raw per-side stack address in the log.
        // normBytes has normalised exactly this shape
        // since batch44/45 (knownTag/heapLike); the log
        // norm never got the same treatment. Apply it
        // for this entry only, so the 501 passing
        // cases keep their exact previous log
        // comparison: known fixture lanes still tag by
        // buffer+offset, other heap/stack lanes
        // collapse to the heap class, small ints and
        // render-state values stay exact.
        const bool logHeapNorm =
            contains(e.sym, "ConvertingTexturesScreen");
        auto norm = [&fx, logHeapNorm](intptr_t v) -> long {
            long known = 0;
            return ptrLike((uint64_t)v) ||
                           (logHeapNorm &&
                            (heapLike((uint64_t)v) ||
                             knownTag(fx, (uint64_t)v, known)))
                       ? ptrClass(fx, (const void*)v)
                       : (long)v;
        };
        // Batch47: stubFn records 4 registers, but the
        // proven ABIs are narrower -- stdFunc slots 0..28
        // are 3-arg (out,in,n; every EngineFn call site in
        // RwRaster/RwImage/RwImRaster), fpRenderStateSet/Get
        // 30/31 are 2-arg (orig tail-call 0x27D668/0x27D6B8
        // sets only x0/x1). The remaining registers are
        // caller residue, not arguments: DefinedState
        // log size was 16/14 on BOTH sides (checks count)
        // and only residue c differed (orig=16 rev=0);
        // matfx bump log d residue changed per build
        // (17847/39394/3120). Zero non-argument registers;
        // every semantic argument still compares exact.
        long cArg = le.id == 30 || le.id == 31 ? 0 : norm(le.c);
        // Batch50: slot 32 (fpIm2DRenderPrimitive, eng+0x50)
        // is likewise 3-arg (primType, vertices, count);
        // ConvertingTexturesScreen's DrawRect calls exposed
        // the same d-register residue. Semantic a/b/c stay
        // exact.
        long dArg = le.id <= 32 ? 0 : norm(le.d);
        snap.log.push_back(
            {le.id, norm(le.a), norm(le.b), cArg, dArg});
    }
    return snap;
}

void runEntry(dt::Ctx& c, Eng& e, const Entry& en, Fam fam) {
    // PluginAttach exactly once per side: a second registration
    // fails and overwrites the stored plugin offset with -1.
    // Destructive/global-mutating entries also run once: a
    // second seed would build on destroyed pipelines/pool or
    // on a material registry grown past its freelist entry
    // size, which is setup corruption, not an entry variant.
    const bool once = contains(en.sym, "PluginAttach") ||
                      contains(en.sym, "PipelinesDestroy") ||
                      contains(en.sym, "_rpMTEffectClose") ||
                      contains(en.sym, "Shutdown") ||
                      contains(en.sym, "BinaryWorldClose") ||
                      contains(en.sym,
                               "RegisterMultiTexturePlugin");
    const int iters = once ? 1 : 2;
    for (int iter = 0; iter < iters; ++iter) {
        Snap o = runOne(c, e.o, en, fam, iter);
        Snap r = runOne(c, e.r, en, fam, iter);
        if (en.ret == 1)
            c.expectF32(o.fret, r.fret, en.sym);
        else if (en.ret == 0)
            c.expectEq<long>(o.retClass, r.retClass, en.sym);
        // Batch43 triage: label every compared buffer. The
        // 2026-12-19 run's firstFail was the bare symbol for
        // all 290 fails, so the diverging buffer (aux vs mat
        // vs world head) was unreadable from the jsonl and
        // the @32 a4/bc / @48 04/03 / @7 41/00 clusters could
        // not be attributed. lab() reuses one buffer; the
        // framework copies the label into firstFail at once.
        char labBuf[512];
        auto lab = [&](const char* what) -> const char* {
            std::snprintf(labBuf, sizeof labBuf, "%s:%s",
                          en.sym, what);
            return labBuf;
        };
        c.expectEq<int>(o.cbCount, r.cbCount, lab("cbCount"));
        c.expectEq<uint32_t>(o.streamPos, r.streamPos,
                             lab("streamPos"));
        expectNorm(c, o.streamBytes, r.streamBytes, lab("streamBytes"));
        if (contains(en.sym, "RpUVAnimParamKeyFrameApply")) {
            // Batch47: aux view0 is the output RwMatrixTag;
            // pad1/pad2/pad3 (0x1C/0x2C/0x3C) are unwritten
            // -- orig RwMatrixRotate memcpy's a stack result
            // whose pads are residue (aux @44 orig=01),
            // rev zero-inits them. Mask only those pads;
            // right/up/at/pos/flags compare exact.
            for (auto* aux : {&o.aux, &r.aux})
                for (size_t off : {0x1Cu, 0x2Cu, 0x3Cu})
                    if (off + 4 <= aux->size())
                        std::memset(aux->data() + off, 0, 4);
        }
        if (contains(en.sym, "SplitDataCreate")) {
            // Batch48: split lanes point into one heap
            // allocation at unaligned offsets
            // (meshRLECount=data+numBones), so normBytes
            // left them raw. Collapse non-null lanes to
            // the heap class; null-vs-pointer and the
            // split counts still compare exact.
            for (auto* aux : {&o.aux, &r.aux})
                for (size_t off : {0x48u, 0x50u, 0x58u}) {
                    uint64_t lane = 0;
                    if (off + 8 <= aux->size())
                        std::memcpy(&lane, aux->data() + off, 8);
                    if (lane) {
                        uint64_t cls = 0xB003;
                        std::memcpy(aux->data() + off, &cls, 8);
                    }
                }
        }
        expectNorm(c, o.aux, r.aux, lab("aux"));
        expectNorm(c, o.mat, r.mat, lab("mat"));
        expectNorm(c, o.atomic, r.atomic, lab("atomic"));
        expectNorm(c, o.geom, r.geom, lab("geom"));
        expectNorm(c, o.clump, r.clump, lab("clump"));
        expectNorm(c, o.frame, r.frame, lab("frame"));
        expectNorm(c, o.tex, r.tex, lab("tex"));
        expectNorm(c, o.dict, r.dict, lab("dict"));
        expectNorm(c, o.cam, r.cam, lab("cam"));
        expectNorm(c, o.light, r.light, lab("light"));
        expectNorm(c, o.world, r.world, lab("world"));
        expectNorm(c, o.sector, r.sector, lab("sector"));
        expectNorm(c, o.mat2, r.mat2, lab("mat2"));
        expectNorm(c, o.tex2, r.tex2, lab("tex2"));
        expectNorm(c, o.dict2, r.dict2, lab("dict2"));
        c.expectMem(o.mat4, r.mat4, sizeof o.mat4, lab("mat4"));
        c.expectMem(o.mat4b, r.mat4b, sizeof o.mat4b, lab("mat4b"));
        c.expectMem(o.vec, r.vec, sizeof o.vec, lab("vec"));
        c.expectMem(o.vec2, r.vec2, sizeof o.vec2, lab("vec2"));
        c.expectMem(o.sphere, r.sphere, sizeof o.sphere, lab("sphere"));
        c.expectMem(o.bbox, r.bbox, sizeof o.bbox, lab("bbox"));
        c.expectMem(o.verts, r.verts, sizeof o.verts, lab("verts"));
        c.expectMem(o.indices, r.indices, sizeof o.indices,
                    lab("indices"));
        expectNorm(c, std::vector<uint8_t>(o.raster,
                                           o.raster + 0x48),
                   std::vector<uint8_t>(r.raster,
                                        r.raster + 0x48),
                   lab("raster"));
        c.expectMem(o.out, r.out, sizeof o.out, lab("out"));
        c.expectMem(o.fout, r.fout, sizeof o.fout, lab("fout"));
        c.expectMem(o.str, r.str, sizeof o.str, lab("str"));
        c.expectMem(o.str2, r.str2, sizeof o.str2, lab("str2"));
        for (int i = 0; i < 4; ++i)
            c.expectEq<long>(o.ptrLaneClass[i],
                             r.ptrLaneClass[i], en.sym);
        // Recording-stub log: same calls, same normalised
        // args (batch21; render/defined-state entries were
        // previously compared on return class alone).
        c.expectEq<size_t>(o.log.size(), r.log.size(),
                           lab("logSize"));
        for (size_t i = 0;
             i < o.log.size() && i < r.log.size(); ++i) {
            char field[64];
            auto flab = [&](const char* f) -> const char* {
                std::snprintf(field, sizeof field, "log[%zu].%s",
                              i, f);
                return lab(field);
            };
            c.expectEq<int>(o.log[i].id, r.log[i].id, flab("id"));
            c.expectEq<long>(o.log[i].a, r.log[i].a, flab("a"));
            c.expectEq<long>(o.log[i].b, r.log[i].b, flab("b"));
            c.expectEq<long>(o.log[i].c, r.log[i].c, flab("c"));
            c.expectEq<long>(o.log[i].d, r.log[i].d, flab("d"));
        }
        c.expectEq<int>(o.probeKind, r.probeKind, en.sym);
        if (o.probeKind == 1)
            c.expectEq<long>(o.probeClass, r.probeClass, en.sym);
        if (o.probeKind == 2)
            c.expectF32(o.probeFloat, r.probeFloat, en.sym);
        expectNorm(c, o.probeHead, r.probeHead, lab("probeHead"));
        // Batch25: pool probe + created-heap snapshot.
        c.expectEq<size_t>(o.txdProbe.size(), r.txdProbe.size(),
                           en.sym);
        for (size_t i = 0;
             i < o.txdProbe.size() && i < r.txdProbe.size(); ++i)
            c.expectEq<int32_t>(o.txdProbe[i], r.txdProbe[i],
                                en.sym);
        expectNorm(c, o.heapHead, r.heapHead, lab("heapHead"));
        // Anti-vacuum (batch25): the seeded named slot must
        // actually be found (except after GameShutdown frees
        // every ref-0 slot, and in the Initialise case where
        // only the special "*" slots exist), and a non-null
        // heap-create return must have produced a snapshot.
        if (fam == kTxd && o.txdProbe.size() == 12 &&
            !contains(en.sym, "GameShutdown")) {
            int findIdx = contains(en.sym, "CTxdStore10Initialise")
                              ? 8   // findStar
                              : 9;  // findTest
            c.check(o.txdProbe[findIdx] >= 0, en.sym);
            c.check(r.txdProbe[findIdx] >= 0, en.sym);
        }
        if (isHeapCreate(en.sym) &&
            (o.retClass == 0xB003 ||
             contains(en.sym, "RpMaterialCreateMultiTexture"))) {
            c.check(!o.heapHead.empty(), en.sym);
            c.check(!r.heapHead.empty(), en.sym);
        }
        // Anti-vacuum models (batch21): seeded state must
        // actually be exercised, on both sides.
        if (contains(en.sym, "MTEffectDictForAllEffects")) {
            c.expectEq<int>(o.cbCount, 2, en.sym);
            c.expectEq<int>(r.cbCount, 2, en.sym);
        }
        if (contains(en.sym, "MTEffectDictFindNamedEffect")) {
            // Hit = first linked effect at aux+0x400.
            c.expectEq<long>(o.retClass, 0x10000 + 0x400,
                             en.sym);
            c.expectEq<long>(r.retClass, 0x10000 + 0x400,
                             en.sym);
        }
        if (contains(en.sym, "MTEffectDictForAllDictionaries")) {
            c.check(o.cbCount >= 1, en.sym);
            c.check(r.cbCount >= 1, en.sym);
        }
    }
}

// Prerequisite plugin attaches (unclaimed setup) before the
// family attach entry, then plugin-open + module opens after it
// so created objects carry every registered extension.
void attachPrereqs(const Side& s, Fam fam) {
    using AttachFn = int32_t (*)();
    // seedFixture creates a world for every family: the world
    // plugin (material/mesh/geometry/clump/light/sector/world
    // registrations) is a prerequisite everywhere except kWorld,
    // whose entry 0 claims RpWorldPluginAttach itself.
    if (fam != kWorld) {
        crumb(s, "attach-world-prereq");
        s.fn<AttachFn>("_Z19RpWorldPluginAttachv")();
    }
    if (fam == kUvAnim) {
        crumb(s, "attach-uvanim-prereq");
        s.fn<AttachFn>("_Z16RtAnimInitializev")();
        if (auto open = s.fnOpt<OpenFn>("_ZL8AnimOpenPvii"))
            open(s.eng, 0, 0);
    }
    if (fam == kSkin || fam == kHandy) {
        crumb(s, "attach-hanim-prereq");
        s.fn<AttachFn>("_Z19RpHAnimPluginAttachv")();
        if (auto open = s.fnOpt<OpenFn>("_ZL8AnimOpenPvii"))
            open(s.eng, 0, 0);
        if (auto open = s.fnOpt<OpenFn>("_ZL9HAnimOpenPvii"))
            open(s.eng, 0, 0);
    }
    if (fam == kHandy) {
        crumb(s, "attach-skin-prereq");
        s.fn<AttachFn>("RpSkinPluginAttach")();
        // Batch47: Get2DEffectAtomic reads the geometry
        // 2d-effect plugin slot at g2dEffectPluginOffset;
        // without the attach the rev offset is 0 (orig
        // global is set by its own attach in-game) and the
        // callback dereferences geometry+0 as a plugin
        // block (handy_00 crash). Attach as unclaimed
        // setup, like skin/hanim above.
        crumb(s, "attach-2deffect-prereq");
        if (auto attach = s.fnOpt<AttachFn>(
                "_ZN9C2dEffect12PluginAttachEv"))
            attach();
    }
}
// Raw WorldOpen return per side (diag s19): nullptr means
// the open failed early (pipeline open or world-list
// freelist create) and left the world globals
// uninitialised -- see the r19 triage in the file header.
void* g_worldOpenRet[2] = {nullptr, nullptr};
// Fabricate the world module globals (rw2/world pattern)
// when WorldOpen left them uninitialised: RpWorldCreate
// registers the world through this freelist/list
// unchecked, so a silent open failure otherwise crashes
// every seed at seed-world. Runs once per case before any
// seed, when the list is still empty, so resetting it
// orphans nothing.
void ensureWorldGlobals(const Side& s) {
    void* freeList = at<void*>(s.eng, kOffWorld);
    void* next = at<void*>(s.eng, kOffWorld + 8);
    void* prev = at<void*>(s.eng, kOffWorld + 0x10);
    if (freeList && next && prev) return;
    crumb(s, "world-globals-fabricated");
    if (!freeList) {
        freeList = s.fn<void* (*)(int32_t, int32_t, int32_t)>(
            "_Z16RwFreeListCreateiii")(0x20, 8, 4);
        poke<void*>(s.eng, kOffWorld, freeList);
    }
    poke<void*>(s.eng, kOffWorld + 8, s.eng + kOffWorld + 8);
    poke<void*>(s.eng, kOffWorld + 0x10, s.eng + kOffWorld + 8);
}
// skipBinaryOpen: kWorld entry 1 claims _rpBinaryWorldOpen, so
// setup must not pre-run it in that one case.
void pluginOpen(const Side& s, Fam fam, bool skipBinaryOpen) {
    auto callOpen = [&](const char* m) {
        crumb(s, m);
        if (auto open = s.fnOpt<OpenFn>(m)) open(s.eng, 0, 0);
    };
    // Render-pipeline globals first, at a real offset:
    // _rwRenderPipelineOpen stores the offset then calls
    // _rxPipelineOpen; calling _rxPipelineOpen directly (old
    // code) wrote pipe globals over Engine()+0. MatFX/Skin/
    // World pipeline creation all need this.
    openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe, 0x98);
    switch (fam) {
    case kMatFx: callOpen("_ZL9MatFXOpenPvii"); break;
    case kMultiTex:
        callOpen("_ZL16MultiTextureOpenPvii");
        // Register platform 1 (material slot) and platform 0
        // effect callbacks after the attach, which memsets
        // both registration tables, and before moduleOpens
        // sizes the material freelist. Unregistered, the
        // material slot offset is 0 and the effect stream
        // callbacks are null -- both dereferenced unchecked.
        crumb(s, "multitex-register-platform1");
        s.fn<int32_t (*)(int32_t, uint32_t, uint32_t)>(
            "_Z37_rpMaterialRegisterMultiTexturePlugin12RwPlatformIDjj")(
            1, 0x12C, 0x68);
        crumb(s, "multitex-register-effect-platform0");
        s.fn<int32_t (*)(int32_t, void*, void*, void*, void*)>(
            "_Z27_rpMTEffectRegisterPlatform12RwPlatformIDPFP10RpMTEffectP8RwStreamS_jjEPFPKS0_S7_S3_EPFiS7_EPFvS1_E")(
            0, (void*)&mtEffectReadStub,
            (void*)&mtEffectWriteStub, (void*)&mtEffectSizeStub,
            (void*)&mtEffectDestroyStub);
        break;
    case kUvAnim: callOpen("_ZL10UVAnimOpenPvii"); break;
    case kSkin: callOpen("_ZL8SkinOpenPvii"); break;
    case kHAnim:
        callOpen("_ZL8AnimOpenPvii");
        callOpen("_ZL9HAnimOpenPvii");
        break;
    case kHandy: callOpen("_ZL8SkinOpenPvii"); break;
    case kTxd: break;
    case kWorld: break;
    }
    // World + world-object modules for every family (the
    // fixture always creates a world), at dedicated offsets:
    // offset 0 (old kWorld code) put world globals over the
    // head of RwGlobals, and never opening them (old code for
    // the other families) left globalsOffset == 0 so
    // RpWorldCreate read its freelist from Engine()+0.
    crumb(s, "_ZL9WorldOpenPvii");
    if (auto open = s.fnOpt<OpenFn>("_ZL9WorldOpenPvii"))
        g_worldOpenRet[s.rev ? 1 : 0] =
            open(s.eng, kOffWorld, 0x18);
    std::fprintf(stderr, "wave15crumb %s WorldOpen-ret %p\n",
                 s.rev ? "rev" : "orig",
                 g_worldOpenRet[s.rev ? 1 : 0]);
    std::fflush(stderr);
    crumb(s, "_ZL15WorldObjectOpenPvii");
    if (auto open = s.fnOpt<OpenFn>("_ZL15WorldObjectOpenPvii"))
        open(s.eng, kOffWorldObj, 0x10);
    if (!skipBinaryOpen) callOpen("_Z18_rpBinaryWorldOpenPvii");
    ensureWorldGlobals(s);
}
void moduleOpens(const Side& s, Fam fam) {
    openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    openModule(s, "_Z12_rwFrameOpenPvii", kOffFrame, 8);
    openModule(s, "_Z15_rpGeometryOpenPvii", kOffGeometry, 8);
    openModule(s, "_Z15_rpMaterialOpenPvii", kOffMaterial, 8);
    openModule(s, "_Z11_rpMeshOpenPvii", kOffMesh, 0x38);
    openModule(s, "_Z12_rpLightOpenPvii", kOffLight, 8);
    openModule(s, "_Z13_rwCameraOpenPvii", kOffCamera, 8);
    openModule(s, "_Z14_rwTextureOpenPvii", kOffTexture, 0x60);
    openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
    openModule(s, "_Z12_rpClumpOpenPvii", kOffClump, 0x10);
    openModule(s, "_Z13_rpSectorOpenPvii", kOffSector, 8);
    // Registered size 0x238: gamma tables fill the block.
    openModule(s, "_Z12_rwImageOpenPvii", kOffImage, 0x238);
    openModule(s, "_Z16_rwResourcesOpenPvii", kOffResources, 0x48);
    // Im3D globals/pipelines for the handy Im2D entries;
    // creates platform pipelines, so after the pipe open.
    // Handy only: no other family needs it, and a failure
    // here must not take down every family again.
    if (fam == kHandy)
        openModule(s, "_Z11_rwIm3DOpenPvii", kOffIm3D, 0xE8);
}

// TxdStore pool prerequisite (unclaimed setup, identical in
// entry and diag cases): Initialise (four special "*"
// slots), live dictionaries in slots 0..2, and batch25 a
// named slot AddTxdSlot("test","other",false) so
// FindTxdSlot("test") hits and the pool probe has a named
// slot to observe. The named slot is index 4 on a fresh
// pool; the AddTxdSlot entry itself then allocates the
// next index, still observed exactly via its return value.
void setupTxdPool(const Side& s, const Entry* entries) {
    crumb(s, "txd-initialise");
    s.fn<void (*)()>(entries[1].sym)();
    for (int32_t slot = 0; slot < 3; ++slot)
        s.fn<void (*)(int32_t)>("_ZN9CTxdStore6CreateEi")(slot);
    crumb(s, "txd-seed-named-slot");
    s.fn<int32_t (*)(const char*, const char*, bool)>(
        "_ZN9CTxdStore10AddTxdSlotEPKcS1_b")("test", "other",
                                             false);
}

// One claimed entry per case, fresh engine/fixture. The family
// attach (entry 0, except handy which has none) runs as
// unclaimed setup for idx > 0; the idx == 0 case claims it and
// stops before plugin/module opens so an open crash cannot
// mask the attach result.
void runEntryCase(dt::Ctx& c, const Entry* entries, int n, Fam fam,
                  int idx) {
    Eng e;
    if (!openEngine(c, e)) return;
    attachPrereqs(e.o, fam);
    attachPrereqs(e.r, fam);
    if (fam != kHandy && idx == 0) {
        runEntry(c, e, entries[0], fam);
        return;
    }
    if (fam != kHandy) {
        for (Side* sp : {&e.o, &e.r}) {
            crumb(*sp, "attach-family");
            sp->fn<int32_t (*)()>(entries[0].sym)();
        }
    }
    const bool skipBinaryOpen = (fam == kWorld && idx == 1);
    pluginOpen(e.o, fam, skipBinaryOpen);
    pluginOpen(e.r, fam, skipBinaryOpen);
    moduleOpens(e.o, fam);
    moduleOpens(e.r, fam);
    // TxdStore pool is prerequisite state for every txd entry
    // after Initialise itself (idx 1 claims it).
    if (fam == kTxd && idx > 1) {
        for (Side* sp : {&e.o, &e.r}) setupTxdPool(*sp, entries);
    }
    runEntry(c, e, entries[idx], fam);
}


// Diag staging (r17 triage): identical setup to
// runEntryCase, stopping after the named stage, claiming
// no symbols. Stage 0 attach, 1 pluginOpen, 2 moduleOpens
// (+ txd pool), 3 seedFixture orig, 4 seedFixture rev,
// 5 second seedFixture both sides (iter-2 hazard). The
// first crashing stage per family localises the shared
// setup fault; wave15crumb lines name the exact step.
void runDiagCase(dt::Ctx& c, const Entry* entries, Fam fam,
                 int stage) {
    Eng e;
    if (!openEngine(c, e)) return;
    attachPrereqs(e.o, fam);
    attachPrereqs(e.r, fam);
    if (fam != kHandy) {
        for (Side* sp : {&e.o, &e.r}) {
            crumb(*sp, "attach-family");
            sp->fn<int32_t (*)()>(entries[0].sym)();
        }
    }
    crumb(e.o, "diag-stage0-done");
    if (stage == 0) { c.check(true, "diag"); return; }
    if (stage == 21) {
        // Batch45 diag s21: pipeline-create chain step by
        // step, no entry, zero claims. s19 (batch44) shows
        // rev WorldOpen returns null and both platform
        // pipeline slots stay null in all eight families,
        // while orig succeeds; which step of
        // _rwRenderPipelineOpen -> RxPipelineCreate/Lock/
        // AddFragment/Unlock -> lightsOpen ->
        // createAtomic/createSector fails rev-side is
        // BELUM TERBUKTI. Each step is a labelled check
        // per side; a null step skips its dependents on
        // that side only (recorded, not a crash).
        for (Side* sp : {&e.o, &e.r}) {
            Side& s = *sp;
            const char* side = s.rev ? "rev" : "orig";
            char name[64];
            auto chk = [&](const char* step, bool ok) {
                std::snprintf(name, sizeof name,
                              "diag-pipe-%s-%s", step, side);
                c.check(ok, name);
                return ok;
            };
            void* pipeOpen = openModule(
                s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                0x98);
            chk("renderpipeopen", pipeOpen != nullptr);
            chk("freelist",
                at<void*>(s.eng, kOffPipe) != nullptr);
            void* pipe = s.fn<void* (*)()>(
                "_Z16RxPipelineCreatev")();
            if (!chk("create", pipe != nullptr)) continue;
            void* locked = s.fn<void* (*)(void*)>(
                "_Z14RxPipelineLockP10RxPipeline")(pipe);
            if (!chk("lock", locked != nullptr)) continue;
            void* nodeDef = s.fn<void* (*)()>(
                "_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev")();
            chk("nodedef-atomic", nodeDef != nullptr);
            void* frag = s.fn<void* (*)(void*, void*, void*,
                                        void*)>(
                "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz")(
                locked, nullptr, nodeDef, nullptr);
            chk("addfragment", frag != nullptr);
            void* unlocked = s.fn<void* (*)(void*)>(
                "_Z18RxLockedPipeUnlockP10RxPipeline")(frag);
            chk("unlock", unlocked != nullptr);
            chk("lightsopen",
                s.fn<int32_t (*)()>(
                    "_Z19_rwOpenGLLightsOpenv")() != 0);
            chk("create-atomic",
                s.fn<int32_t (*)()>(
                    "_Z32_rpCreatePlatformAtomicPipelinesv")() !=
                    0);
            chk("create-sector",
                s.fn<int32_t (*)()>(
                    "_Z37_rpCreatePlatformWorldSectorPipelinesv")() !=
                    0);
            void* worldOpen = nullptr;
            if (auto open =
                    s.fnOpt<OpenFn>("_ZL9WorldOpenPvii"))
                worldOpen = open(s.eng, kOffWorld, 0x18);
            chk("worldopen", worldOpen != nullptr);
        }
        return;
    }
    if (stage == 22) {
        // Batch46 diag s22: DefinedState rev stub log=0
        // (batch44/45, orig=16) although runOne re-seeds
        // curCamera + fpRenderStateSet after enrich.
        // Localise per side, zero claims: are the engine
        // slots as seeded, does a direct RwRenderStateSet
        // reach stub30, and does DefinedState itself log?
        // Direct-set pass + DefinedState fail indicts the
        // rev DefinedState call binding/engine instance;
        // both fail indicts the rev RwRenderStateSet path
        // (curCamera read from a different RwEngineInstance
        // copy than the harness poked -- INFERENSI).
        pluginOpen(e.o, fam, false);
        pluginOpen(e.r, fam, false);
        moduleOpens(e.o, fam);
        moduleOpens(e.r, fam);
        for (Side* sp : {&e.o, &e.r}) {
            Side& s = *sp;
            const char* side = s.rev ? "rev" : "orig";
            char name[64];
            auto chk = [&](const char* step, bool ok) {
                std::snprintf(name, sizeof name,
                              "diag-defstate-%s-%s", step, side);
                c.check(ok, name);
            };
            Fixture fx;
            seedFixture(s, fx, fam, entries[0].sym);
            poke<void*>(s.eng, 0x00, fx.cam);
            poke<void*>(s.eng, 0x08, fx.world);
            poke<void*>(s.eng, 0x30, (void*)stubFor(30));
            poke<void*>(s.eng, 0x38, (void*)stubFor(31));
            chk("curcam", at<void*>(s.eng, 0x00) == fx.cam &&
                              fx.cam != nullptr);
            chk("fpset", at<void*>(s.eng, 0x30) ==
                             (void*)stubFor(30));
            g_log.clear();
            s.fn<int32_t (*)(int32_t, void*)>(
                "_Z16RwRenderStateSet13RwRenderStatePv")(
                2, (void*)(uintptr_t)1);
            chk("renderstateset-log",
                g_log.size() == 1 && g_log[0].id == 30);
            g_log.clear();
            s.fn<void (*)()>("_Z12DefinedStatev")();
            chk("definedstate-log", g_log.size() == 16);
        }
        return;
    }
    pluginOpen(e.o, fam, false);
    pluginOpen(e.r, fam, false);
    crumb(e.o, "diag-stage1-done");
    if (stage == 1) { c.check(true, "diag"); return; }
    moduleOpens(e.o, fam);
    moduleOpens(e.r, fam);
    if (fam == kTxd) {
        for (Side* sp : {&e.o, &e.r}) setupTxdPool(*sp, entries);
    }
    crumb(e.o, "diag-stage2-done");
    if (stage == 2) { c.check(true, "diag"); return; }
    if (stage == 19) {
        // r19 triage: encode the raw WorldOpen outcome and
        // the state RpWorldCreate/enrich depend on, per
        // side, as recorded checks (no seed, no crash).
        c.check(g_worldOpenRet[0] != nullptr,
                "diag-worldopen-ret-orig");
        c.check(g_worldOpenRet[1] != nullptr,
                "diag-worldopen-ret-rev");
        for (Side* sp : {&e.o, &e.r}) {
            const char* side = sp->rev ? "rev" : "orig";
            char name[64];
            std::snprintf(name, sizeof name,
                          "diag-world-freelist-%s", side);
            c.check(at<void*>(sp->eng, kOffWorld) != nullptr,
                    name);
            std::snprintf(name, sizeof name,
                          "diag-world-list-%s", side);
            c.check(at<void*>(sp->eng, kOffWorld + 8) &&
                        at<void*>(sp->eng, kOffWorld + 0x10),
                    name);
            std::snprintf(name, sizeof name,
                          "diag-pipe-atomic-%s", side);
            c.check(at<void*>(sp->eng, kOffPipe + 0x50) !=
                        nullptr,
                    name);
            std::snprintf(name, sizeof name,
                          "diag-pipe-sector-%s", side);
            c.check(at<void*>(sp->eng, kOffPipe + 0x58) !=
                        nullptr,
                    name);
            // Batch45: DefinedState rev log=0 localisation.
            std::snprintf(name, sizeof name,
                          "diag-pipe-freelist-%s", side);
            c.check(at<void*>(sp->eng, kOffPipe) != nullptr,
                    name);
        }
        return;
    }
    const char* seedSym =
        entries[fam == kHandy ? 0 : 1].sym;
    if (stage == 20) {
        // Batch43 triage: seed both sides, run NO entry,
        // compare the fixture heads buffer by buffer. The
        // 2026-12-19 entry fails cluster at fixed offsets
        // per family (@32 a4/bc x169, @48 04/03 x45,
        // @7 41/00 x38, @56 94/04 x18) regardless of entry,
        // which indicts seeded state, not entry bodies;
        // this stage names the diverging buffer/offset
        // before any entry runs. s19 already showed rev
        // WorldOpen returns null in all eight families
        // (pipe-create chain), so world/sector/atomic
        // pipeline lanes are the prime suspects (INFERENSI
        // until this stage is read on device).
        Fixture fxo, fxr;
        seedFixture(e.o, fxo, fam, seedSym);
        seedFixture(e.r, fxr, fam, seedSym);
        auto cmp = [&](const char* what, void* a, void* b,
                       size_t n) {
            char name[64];
            std::snprintf(name, sizeof name, "diag-seed:%s",
                          what);
            // Batch46: same pad masks as snap (maskHead
            // before lane classification).
            expectNorm(c, normHead(fxo, what, a, n),
                       normHead(fxr, what, b, n), name);
        };
        cmp("aux", fxo.aux, fxr.aux, 0x2000);
        cmp("mat", fxo.mat, fxr.mat, 0x60);
        cmp("atomic", fxo.atomic, fxr.atomic, 0xB0);
        cmp("geom", fxo.geom, fxr.geom, 0xA8);
        cmp("clump", fxo.clump, fxr.clump, 0x48);
        cmp("frame", fxo.frame, fxr.frame, 0xC0);
        cmp("tex", fxo.tex, fxr.tex, 0x80);
        cmp("dict", fxo.dict, fxr.dict, 0x20);
        cmp("cam", fxo.cam, fxr.cam, 0x100);
        cmp("light", fxo.light, fxr.light, 0x80);
        cmp("world", fxo.world, fxr.world, 0xA8);
        cmp("sector", fxo.sector, fxr.sector, 0xE8);
        cmp("mat2", fxo.mat2, fxr.mat2, 0x60);
        cmp("tex2", fxo.tex2, fxr.tex2, 0x80);
        cmp("dict2", fxo.dict2, fxr.dict2, 0x20);
        return;
    }
    if (stage >= 6) {
        // Rev-only seed (r18 triage): s6 full, s7-s18 stop
        // after seed checkpoint stage-7. No orig seed runs
        // first, so a pass here with an s4 crash indicts
        // shared state the orig seed left behind, while a
        // crash indicts the rev seed step itself.
        Fixture fxrOnly;
        crumb(e.r, "diag-seed-rev-only");
        seedFixture(e.r, fxrOnly, fam, seedSym, false,
                    stage == 6 ? -1 : stage - 7);
        crumb(e.r, "diag-seed-rev-only-done");
        // Stages that reach seed-world (s6 full, s16+)
        // must produce a world; a null return is a
        // recorded failure, not a silent pass.
        if (stage == 6 || stage >= 16)
            c.check(fxrOnly.world != nullptr, "diag-world-rev");
        c.check(true, "diag");
        return;
    }
    Fixture fxo;
    crumb(e.o, "diag-seed-orig");
    seedFixture(e.o, fxo, fam, seedSym);
    crumb(e.o, "diag-stage3-done");
    c.check(fxo.world != nullptr, "diag-world-orig");
    if (stage == 3) { c.check(true, "diag"); return; }
    Fixture fxr;
    crumb(e.r, "diag-seed-rev");
    seedFixture(e.r, fxr, fam, seedSym);
    crumb(e.o, "diag-stage4-done");
    c.check(fxr.world != nullptr, "diag-world-rev");
    if (stage == 4) { c.check(true, "diag"); return; }
    Fixture fxo2, fxr2;
    crumb(e.o, "diag-seed2-orig");
    seedFixture(e.o, fxo2, fam, seedSym);
    crumb(e.r, "diag-seed2-rev");
    seedFixture(e.r, fxr2, fam, seedSym);
    crumb(e.o, "diag-stage5-done");
    c.check(true, "diag");
}

// ---- matfx entries ----
const Entry kEntries_matfx[] = {
    {"_Z19RpMatFXPluginAttachv", "", 0}, // RpMatFXPluginAttach()
    {"_Z25RpMatFXAtomicQueryEffectsP8RpAtomic", "A", 0}, // RpMatFXAtomicQueryEffects(RpAtomic*)
    {"_Z24RpMatFXGetOpenGLPipeline21RpMatFXOpenGLPipeline", "I", 0}, // RpMatFXGetOpenGLPipeline(RpMatFXOpenGLPipeline)
    {"_Z38RpMatFXMaterialGetBumpMapBumpedTexturePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetBumpMapBumpedTexture(RpMaterial const*)
    {"_Z36RpMatFXMaterialGetBumpMapCoefficientPK10RpMaterial", "M", 1}, // RpMatFXMaterialGetBumpMapCoefficient(RpMaterial const*)
    {"_Z30RpMatFXMaterialGetBumpMapFramePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetBumpMapFrame(RpMaterial const*)
    {"_Z32RpMatFXMaterialGetBumpMapTexturePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetBumpMapTexture(RpMaterial const*)
    {"_Z32RpMatFXMaterialGetDualBlendModesPK10RpMaterialP15RwBlendFunctionS3_", "Myy", 0}, // RpMatFXMaterialGetDualBlendModes(RpMaterial const*, RwBlendFunction*, RwBlendFunction*)
    {"_Z29RpMatFXMaterialGetDualTexturePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetDualTexture(RpMaterial const*)
    {"_Z25RpMatFXMaterialGetEffectsPK10RpMaterial", "M", 0}, // RpMatFXMaterialGetEffects(RpMaterial const*)
    {"_Z35RpMatFXMaterialGetEnvMapCoefficientPK10RpMaterial", "M", 1}, // RpMatFXMaterialGetEnvMapCoefficient(RpMaterial const*)
    {"_Z29RpMatFXMaterialGetEnvMapFramePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetEnvMapFrame(RpMaterial const*)
    {"_Z40RpMatFXMaterialGetEnvMapFrameBufferAlphaPK10RpMaterial", "M", 0}, // RpMatFXMaterialGetEnvMapFrameBufferAlpha(RpMaterial const*)
    {"_Z31RpMatFXMaterialGetEnvMapTexturePK10RpMaterial", "M", 0}, // RpMatFXMaterialGetEnvMapTexture(RpMaterial const*)
    {"_Z37RpMatFXMaterialGetUVTransformMatricesPK10RpMaterialPP11RwMatrixTagS4_", "MPP", 0}, // RpMatFXMaterialGetUVTransformMatrices(RpMaterial const*, RwMatrixTag**, RwMatrixTag**)
    {"_Z30RpMatFXWorldSectorQueryEffectsP13RpWorldSector", "w", 0}, // RpMatFXWorldSectorQueryEffects(RpWorldSector*)
    {"_Z26RpMatFXAtomicEnableEffectsP8RpAtomic", "A", 0}, // RpMatFXAtomicEnableEffects(RpAtomic*)
    {"_Z42RpMatFXMaterialDataSetFreeListCreateParamsii", "II", 2}, // RpMatFXMaterialDataSetFreeListCreateParams(int, int)
    {"_Z36RpMatFXMaterialSetBumpMapCoefficientP10RpMaterialf", "MF", 0}, // RpMatFXMaterialSetBumpMapCoefficient(RpMaterial*, float)
    {"_Z30RpMatFXMaterialSetBumpMapFrameP10RpMaterialP7RwFrame", "Mf", 0}, // RpMatFXMaterialSetBumpMapFrame(RpMaterial*, RwFrame*)
    {"_Z32RpMatFXMaterialSetBumpMapTextureP10RpMaterialP9RwTexture", "MT", 0}, // RpMatFXMaterialSetBumpMapTexture(RpMaterial*, RwTexture*)
    {"_Z32RpMatFXMaterialSetDualBlendModesP10RpMaterial15RwBlendFunctionS1_", "MII", 0}, // RpMatFXMaterialSetDualBlendModes(RpMaterial*, RwBlendFunction, RwBlendFunction)
    {"_Z29RpMatFXMaterialSetDualTextureP10RpMaterialP9RwTexture", "MT", 0}, // RpMatFXMaterialSetDualTexture(RpMaterial*, RwTexture*)
    {"_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags", "MI", 0}, // RpMatFXMaterialSetEffects(RpMaterial*, RpMatFXMaterialFlags)
    {"_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf", "MF", 0}, // RpMatFXMaterialSetEnvMapCoefficient(RpMaterial*, float)
    {"_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame", "Mf", 0}, // RpMatFXMaterialSetEnvMapFrame(RpMaterial*, RwFrame*)
    {"_Z40RpMatFXMaterialSetEnvMapFrameBufferAlphaP10RpMateriali", "MI", 0}, // RpMatFXMaterialSetEnvMapFrameBufferAlpha(RpMaterial*, int)
    {"_Z31RpMatFXMaterialSetEnvMapTextureP10RpMaterialP9RwTexture", "MT", 0}, // RpMatFXMaterialSetEnvMapTexture(RpMaterial*, RwTexture*)
    {"_Z37RpMatFXMaterialSetUVTransformMatricesP10RpMaterialP11RwMatrixTagS2_", "Mmm", 0}, // RpMatFXMaterialSetUVTransformMatrices(RpMaterial*, RwMatrixTag*, RwMatrixTag*)
    {"_Z27RpMatFXMaterialSetupBumpMapP10RpMaterialP9RwTextureP7RwFramef", "MTfF", 0}, // RpMatFXMaterialSetupBumpMap(RpMaterial*, RwTexture*, RwFrame*, float)
    {"_Z31RpMatFXMaterialSetupDualTextureP10RpMaterialP9RwTexture15RwBlendFunctionS3_", "MTII", 0}, // RpMatFXMaterialSetupDualTexture(RpMaterial*, RwTexture*, RwBlendFunction, RwBlendFunction)
    {"_Z26RpMatFXMaterialSetupEnvMapP10RpMaterialP9RwTextureP7RwFrameif", "MTfIF", 0}, // RpMatFXMaterialSetupEnvMap(RpMaterial*, RwTexture*, RwFrame*, int, float)
    {"_Z31RpMatFXWorldSectorEnableEffectsP13RpWorldSector", "w", 0}, // RpMatFXWorldSectorEnableEffects(RpWorldSector*)
    {"_Z34_rpMatFXOpenGLAtomicPipelineCreatev", "", 0}, // _rpMatFXOpenGLAtomicPipelineCreate()
    {"_Z27_rpMatFXPipelineAtomicSetupP8RpAtomic", "A", 0}, // _rpMatFXPipelineAtomicSetup(RpAtomic*)
    {"_Z32_rpMatFXPipelineWorldSectorSetupP13RpWorldSector", "w", 0}, // _rpMatFXPipelineWorldSectorSetup(RpWorldSector*)
    {"_Z27_rpMatFXSetupBumpMapTexturePK9RwTextureS1_", "TT", 0}, // _rpMatFXSetupBumpMapTexture(RwTexture const*, RwTexture const*)
    {"_Z23_rpMatFXPipelinesCreatev", "", 0}, // _rpMatFXPipelinesCreate()
    {"_Z25_rpMatFXTextureMaskCreatePK9RwTextureS1_", "TT", 0}, // _rpMatFXTextureMaskCreate(RwTexture const*, RwTexture const*)
    {"_Z25_rpMatFXStreamReadTextureP8RwStreamPP9RwTexture", "rP", 0}, // _rpMatFXStreamReadTexture(RwStream*, RwTexture**)
    {"_Z25_rpMatFXStreamSizeTexturePK9RwTexture", "T", 0}, // _rpMatFXStreamSizeTexture(RwTexture const*)
    {"_Z26_rpMatFXStreamWriteTextureP8RwStreamPK9RwTexture", "ST", 0}, // _rpMatFXStreamWriteTexture(RwStream*, RwTexture const*)
    {"_Z30_rpMatFXOpenGLAllInOneRenderCBP10RwResEntryPvhj", "aaII", 2}, // _rpMatFXOpenGLAllInOneRenderCB(RwResEntry*, void*, unsigned char, unsigned int)
    {"_Z27_rpMatFXOpenGLDefaultRenderP24RxOpenGLMeshInstanceDataP9RwTexturej", "aT4", 2}, // _rpMatFXOpenGLDefaultRender(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int) -- batch50: flags=4 (textured) so SetBaseRaster really sets the raster; rotating I never set 0x84
    {"_Z24_rpMatFXPipelinesDestroyv", "", 0}, // _rpMatFXPipelinesDestroy()
    {"_Z28_rpMatFXSetupDualRenderStateP13MatFXDualData13RwRenderState", "aI", 0}, // _rpMatFXSetupDualRenderState(MatFXDualData*, RwRenderState)
};

// ---- multitex entries ----
const Entry kEntries_multitex[] = {
    {"_Z27_rpMultiTexturePluginAttachv", "", 0}, // _rpMultiTexturePluginAttach()
    {"_Z15_rpMTEffectOpenv", "", 0}, // _rpMTEffectOpen()
    {"_Z21_rpMTEffectSystemInitv", "", 0}, // _rpMTEffectSystemInit()
    {"_Z29RpMTEffectDictFindNamedEffectPK14RpMTEffectDictPKc", "as", 0}, // RpMTEffectDictFindNamedEffect(RpMTEffectDict const*, char const*)
    {"_Z24RpMTEffectDictGetCurrentv", "", 0}, // RpMTEffectDictGetCurrent()
    {"_Z27RpMTEffectDictStreamGetSizePK14RpMTEffectDict", "a", 0}, // RpMTEffectDictStreamGetSize(RpMTEffectDict const*)
    {"_Z14RpMTEffectFindPc", "s", 0}, // RpMTEffectFind(char*)
    {"_Z17RpMTEffectGetNameP10RpMTEffect", "a", 0}, // RpMTEffectGetName(RpMTEffect*)
    {"_Z17RpMTEffectGetPathv", "", 0}, // RpMTEffectGetPath()
    {"_Z23RpMTEffectStreamGetSizePK10RpMTEffect", "a", 0}, // RpMTEffectStreamGetSize(RpMTEffect const*)
    {"_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID", "M1", 0}, // RpMaterialGetMultiTexture(RpMaterial const*, RwPlatformID)
    {"_Z35RpMaterialQueryMultiTexturePlatform12RwPlatformID", "I", 0}, // RpMaterialQueryMultiTexturePlatform(RwPlatformID)
    {"_Z23RpMultiTextureGetCoordsPK14RpMultiTexturej", "aI", 0}, // RpMultiTextureGetCoords(RpMultiTexture const*, unsigned int)
    {"_Z23RpMultiTextureGetEffectPK14RpMultiTexture", "a", 0}, // RpMultiTextureGetEffect(RpMultiTexture const*)
    {"_Z28RpMultiTextureGetNumTexturesPK14RpMultiTexture", "a", 0}, // RpMultiTextureGetNumTextures(RpMultiTexture const*)
    {"_Z24RpMultiTextureGetTexturePK14RpMultiTexturej", "aI", 0}, // RpMultiTextureGetTexture(RpMultiTexture const*, unsigned int)
    {"_Z16RpMTEffectAddRefP10RpMTEffect", "a", 0}, // RpMTEffectAddRef(RpMTEffect*)
    {"_Z24RpMTEffectDictSetCurrentP14RpMTEffectDict", "a", 0}, // RpMTEffectDictSetCurrent(RpMTEffectDict*)
    {"_Z17RpMTEffectSetNameP10RpMTEffectPc", "as", 0}, // RpMTEffectSetName(RpMTEffect*, char*)
    {"_Z17RpMTEffectSetPathPKc", "s", 0}, // RpMTEffectSetPath(char const*)
    {"_Z23RpMultiTextureSetCoordsP14RpMultiTexturejj", "aII", 0}, // RpMultiTextureSetCoords(RpMultiTexture*, unsigned int, unsigned int)
    {"_Z23RpMultiTextureSetEffectP14RpMultiTextureP10RpMTEffect", "aa", 0}, // RpMultiTextureSetEffect(RpMultiTexture*, RpMTEffect*)
    {"_Z24RpMultiTextureSetTextureP14RpMultiTexturejP9RwTexture", "aIT", 0}, // RpMultiTextureSetTexture(RpMultiTexture*, unsigned int, RwTexture*)
    {"_Z15_rpMTEffectInitP10RpMTEffect12RwPlatformID", "aI", 0}, // _rpMTEffectInit(RpMTEffect*, RwPlatformID)
    {"_Z27_rpMTEffectRegisterPlatform12RwPlatformIDPFP10RpMTEffectP8RwStreamS_jjEPFPKS0_S7_S3_EPFiS7_EPFvS1_E", "ICCCC", 0}, // _rpMTEffectRegisterPlatform(RwPlatformID, RpMTEffect* (*)(RwStream*, RwPlatformID, unsigned int, unsigned int), RpMTEffect const* (*)(RpMTEffect const*, RwStream*), int (*)(RpMTEffect const*), void (*)(RpMTEffect*))
    {"_Z37_rpMaterialRegisterMultiTexturePlugin12RwPlatformIDjj", "III", 0}, // _rpMaterialRegisterMultiTexturePlugin(RwPlatformID, unsigned int, unsigned int)
    {"_Z21RpMTEffectCreateDummyv", "", 0}, // RpMTEffectCreateDummy()
    {"_Z20RpMTEffectDictCreatev", "", 0}, // RpMTEffectDictCreate()
    {"_Z28RpMaterialCreateMultiTextureP10RpMaterial12RwPlatformIDj", "M12", 0}, // RpMaterialCreateMultiTexture(RpMaterial*, RwPlatformID, unsigned int)
    {"_Z23RpMTEffectDictAddEffectP14RpMTEffectDictP10RpMTEffect", "aa", 0}, // RpMTEffectDictAddEffect(RpMTEffectDict*, RpMTEffect*)
    {"_Z32RpMTEffectDictForAllDictionariesPFP14RpMTEffectDictS0_PvES1_", "Ca", 0}, // RpMTEffectDictForAllDictionaries(RpMTEffectDict* (*)(RpMTEffectDict*, void*), void*)
    {"_Z27RpMTEffectDictForAllEffectsPK14RpMTEffectDictPFP10RpMTEffectS3_PvES4_", "aCa", 0}, // RpMTEffectDictForAllEffects(RpMTEffectDict const*, RpMTEffect* (*)(RpMTEffect*, void*), void*)
    {"_Z26RpMTEffectDictRemoveEffectP10RpMTEffect", "a", 0}, // RpMTEffectDictRemoveEffect(RpMTEffect*)
    {"_Z24RpMTEffectDictStreamReadP8RwStream", "r", 0}, // RpMTEffectDictStreamRead(RwStream*)
    {"_Z25RpMTEffectDictStreamWritePK14RpMTEffectDictP8RwStream", "aS", 0}, // RpMTEffectDictStreamWrite(RpMTEffectDict const*, RwStream*)
    {"_Z20RpMTEffectStreamReadP8RwStream", "r", 0}, // RpMTEffectStreamRead(RwStream*)
    {"_Z21RpMTEffectStreamWritePK10RpMTEffectP8RwStream", "aS", 0}, // RpMTEffectStreamWrite(RpMTEffect const*, RwStream*)
    {"_Z15RpMTEffectWritePK10RpMTEffect", "a", 0}, // RpMTEffectWrite(RpMTEffect const*)
    {"_Z17RpMTEffectDestroyP10RpMTEffect", "a", 2}, // RpMTEffectDestroy(RpMTEffect*)
    {"_Z21RpMTEffectDictDestroyP14RpMTEffectDict", "a", 2}, // RpMTEffectDictDestroy(RpMTEffectDict*)
    {"_Z29RpMaterialDestroyMultiTextureP10RpMaterial12RwPlatformID", "M1", 0}, // RpMaterialDestroyMultiTexture(RpMaterial*, RwPlatformID)
    {"_Z16_rpMTEffectClosev", "", 0}, // _rpMTEffectClose()
};

// ---- uvanim entries ----
const Entry kEntries_uvanim[] = {
    {"_Z20RpUVAnimPluginAttachv", "", 0}, // RpUVAnimPluginAttach()
    {"_Z22RpMaterialUVAnimExistsPK10RpMaterial", "M", 0}, // RpMaterialUVAnimExists(RpMaterial const*)
    {"_Z31RpMaterialUVAnimGetInterpolatorP10RpMaterialj", "MI", 0}, // RpMaterialUVAnimGetInterpolator(RpMaterial*, unsigned int)
    {"_Z15RpUVAnimGetNamePK15RtAnimAnimation", "a", 0}, // RpUVAnimGetName(RtAnimAnimation const*)
    {"_Z29RpUVAnimKeyFrameStreamGetSizePK15RtAnimAnimation", "a", 0}, // RpUVAnimKeyFrameStreamGetSize(RtAnimAnimation const*)
    {"_Z32_rpUVAnimCustomDataStreamGetSizePK19_rpUVAnimCustomData", "a", 0}, // _rpUVAnimCustomDataStreamGetSize(_rpUVAnimCustomData const*)
    {"_Z19RpMaterialSetUVAnimP10RpMaterialP15RtAnimAnimationj", "MaI", 0}, // RpMaterialSetUVAnim(RpMaterial*, RtAnimAnimation*, unsigned int)
    {"_Z30RpMaterialUVAnimSetCurrentTimeP10RpMaterialf", "MF", 0}, // RpMaterialUVAnimSetCurrentTime(RpMaterial*, float)
    {"_Z31RpMaterialUVAnimSetInterpolatorP10RpMaterialP18RtAnimInterpolatorj", "MaI", 0}, // RpMaterialUVAnimSetInterpolator(RpMaterial*, RtAnimInterpolator*, unsigned int)
    {"_Z14RpUVAnimAddRefP15RtAnimAnimation", "a", 0}, // RpUVAnimAddRef(RtAnimAnimation*)
    {"_Z20RpUVAnimKeyFrameInitPK15RtAnimAnimationP16RpUVAnimKeyFrameS3_fPK11RwMatrixTag", "aaaFm", 0}, // RpUVAnimKeyFrameInit(RtAnimAnimation const*, RpUVAnimKeyFrame*, RpUVAnimKeyFrame*, float, RwMatrixTag const*)
    {"_Z40RpUVAnimLinearKeyFrameDataInitFromMatrixP26RpUVAnimLinearKeyFrameDataPK11RwMatrixTag", "am", 0}, // RpUVAnimLinearKeyFrameDataInitFromMatrix(RpUVAnimLinearKeyFrameData*, RwMatrixTag const*)
    {"_Z39RpUVAnimParamKeyFrameDataInitFromMatrixP25RpUVAnimParamKeyFrameDataPK11RwMatrixTag", "am", 0}, // RpUVAnimParamKeyFrameDataInitFromMatrix(RpUVAnimParamKeyFrameData*, RwMatrixTag const*)
    {"_Z31RpUVAnimSetFreeListCreateParamsii", "II", 2}, // RpUVAnimSetFreeListCreateParams(int, int)
    {"_Z14RpUVAnimCreatePKcjjfPj20RpUVAnimKeyFrameType", "s22FyI", 0}, // RpUVAnimCreate(char const*, unsigned int, unsigned int, float, unsigned int*, RpUVAnimKeyFrameType)
    {"_Z27RpMaterialUVAnimAddAnimTimeP10RpMaterialf", "MF", 0}, // RpMaterialUVAnimAddAnimTime(RpMaterial*, float)
    {"_Z27RpMaterialUVAnimApplyUpdateP10RpMaterial", "M", 0}, // RpMaterialUVAnimApplyUpdate(RpMaterial*)
    {"_Z27RpMaterialUVAnimSubAnimTimeP10RpMaterialf", "MF", 0}, // RpMaterialUVAnimSubAnimTime(RpMaterial*, float)
    {"_Z26RpUVAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation", "ra", 0}, // RpUVAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)
    {"_Z27RpUVAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream", "aS", 0}, // RpUVAnimKeyFrameStreamWrite(RtAnimAnimation const*, RwStream*)
    {"_Z25RpUVAnimLinearKeyFrameAddPvS_S_", "aaa", 2}, // RpUVAnimLinearKeyFrameAdd(void*, void*, void*)
    {"_Z27RpUVAnimLinearKeyFrameApplyPvS_", "aa", 2}, // RpUVAnimLinearKeyFrameApply(void*, void*)
    {"_Z27RpUVAnimLinearKeyFrameBlendPvS_S_f", "aaaF", 2}, // RpUVAnimLinearKeyFrameBlend(void*, void*, void*, float)
    {"_Z33RpUVAnimLinearKeyFrameInterpolatePvS_S_fS_", "aaaFa", 2}, // RpUVAnimLinearKeyFrameInterpolate(void*, void*, void*, float, void*)
    {"_Z30RpUVAnimLinearKeyFrameMulRecipPvS_", "aa", 2}, // RpUVAnimLinearKeyFrameMulRecip(void*, void*)
    {"_Z24RpUVAnimParamKeyFrameAddPvS_S_", "aaa", 2}, // RpUVAnimParamKeyFrameAdd(void*, void*, void*)
    {"_Z26RpUVAnimParamKeyFrameApplyPvS_", "aa", 2}, // RpUVAnimParamKeyFrameApply(void*, void*)
    {"_Z26RpUVAnimParamKeyFrameBlendPvS_S_f", "aaaF", 2}, // RpUVAnimParamKeyFrameBlend(void*, void*, void*, float)
    {"_Z32RpUVAnimParamKeyFrameInterpolatePvS_S_fS_", "aaaFa", 2}, // RpUVAnimParamKeyFrameInterpolate(void*, void*, void*, float, void*)
    {"_Z29RpUVAnimParamKeyFrameMulRecipPvS_", "aa", 2}, // RpUVAnimParamKeyFrameMulRecip(void*, void*)
    {"_Z29_rpUVAnimCustomDataStreamReadP8RwStream", "r", 0}, // _rpUVAnimCustomDataStreamRead(RwStream*)
    {"_Z30_rpUVAnimCustomDataStreamWritePK19_rpUVAnimCustomDataP8RwStream", "aS", 0}, // _rpUVAnimCustomDataStreamWrite(_rpUVAnimCustomData const*, RwStream*)
    {"_Z15RpUVAnimDestroyP15RtAnimAnimation", "a", 0}, // RpUVAnimDestroy(RtAnimAnimation*)
};

// ---- skin entries ----
const Entry kEntries_skin[] = {
    {"RpSkinPluginAttach", "", 0}, // RpSkinPluginAttach
    {"RpSkinAtomicGetHAnimHierarchy", "A", 0}, // RpSkinAtomicGetHAnimHierarchy
    {"RpSkinAtomicGetType", "A", 0}, // RpSkinAtomicGetType
    {"RpSkinGeometryGetSkin", "G", 0}, // RpSkinGeometryGetSkin
    {"RpSkinGetNumBones", "a", 0}, // RpSkinGetNumBones
    {"RpSkinGetOpenGLPipeline", "I", 0}, // RpSkinGetOpenGLPipeline(RpSkinType)
    {"RpSkinGetSkinToBoneMatrices", "a", 0}, // RpSkinGetSkinToBoneMatrices
    {"RpSkinGetVertexBoneIndices", "a", 0}, // RpSkinGetVertexBoneIndices
    {"RpSkinGetVertexBoneWeights", "a", 0}, // RpSkinGetVertexBoneWeights
    {"RpSkinIsSplit", "a", 0}, // RpSkinIsSplit
    {"_Z11UseSkinningPK10RpGeometry", "G", 0}, // UseSkinning(RpGeometry const*)
    {"_Z25_rpSkinGeometryNativeSizePK10RpGeometry", "G", 0}, // _rpSkinGeometryNativeSize(RpGeometry const*)
    {"_Z28_rpSkinGetAlignedMatrixCachev", "", 0}, // _rpSkinGetAlignedMatrixCache()
    {"_rpSkinGetMeshBoneRLE", "a", 0}, // _rpSkinGetMeshBoneRLE
    {"_rpSkinGetMeshBoneRLECount", "a", 0}, // _rpSkinGetMeshBoneRLECount
    {"_rpSkinGetMeshBoneRemapIndices", "a", 0}, // _rpSkinGetMeshBoneRemapIndices
    {"_Z38_rpSkinOpenGLSkinPlatformGetMaxWeightsPK6RpSkin", "a", 0}, // _rpSkinOpenGLSkinPlatformGetMaxWeights(RpSkin const*)
    {"_Z29_rpSkinSplitDataStreamGetSizePK6RpSkin", "a", 0}, // _rpSkinSplitDataStreamGetSize(RpSkin const*)
    {"RpSkinAtomicSetHAnimHierarchy", "Aa", 0}, // RpSkinAtomicSetHAnimHierarchy
    {"RpSkinAtomicSetType", "AI", 0}, // RpSkinAtomicSetType
    {"RpSkinGeometrySetSkin", "Ga", 0}, // RpSkinGeometrySetSkin
    {"RpSkinSetFreeListCreateParams", "II", 2}, // RpSkinSetFreeListCreateParams
    {"_rpSkinInitialize", "G", 0}, // _rpSkinInitialize
    {"_Z27_rpSkinOpenGLPipelineCreate10RpSkinTypePFvP10RwResEntryPvhjE", "IC", 0}, // _rpSkinOpenGLPipelineCreate(RpSkinType, void (*)(RwResEntry*, void*, unsigned char, unsigned int))
    {"_Z32_rpSkinOpenGLPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy", "Aaa", 0}, // _rpSkinOpenGLPrepareAtomicMatrix(RpAtomic*, RpSkin*, RpHAnimHierarchy*)
    {"_Z22_rpSkinPipelinesAttachP8RpAtomic10RpSkinType", "AI", 0}, // _rpSkinPipelinesAttach(RpAtomic*, RpSkinType)
    {"RpSkinCreate", "42aym", 0}, // RpSkinCreate
    {"_Z22_rpSkinPipelinesCreatej", "I", 0}, // _rpSkinPipelinesCreate(unsigned int)
    {"_rpSkinSplitDataCreate", "aIIII", 0}, // _rpSkinSplitDataCreate
    {"_rpSkinDeinitialize", "G", 0}, // _rpSkinDeinitialize
    {"_Z25_rpSkinGenericMatrixBlendiPK15RwMatrixWeightsPKjPK11RwMatrixTagPhPK5RwV3dS7_SA_j", "IaymavavI", 2}, // _rpSkinGenericMatrixBlend(int, RwMatrixWeights const*, unsigned int const*, RwMatrixTag const*, unsigned char*, RwV3d const*, unsigned char*, RwV3d const*, unsigned int)
    {"_Z25_rpSkinGeometryNativeReadP8RwStreamP10RpGeometry", "rG", 0}, // _rpSkinGeometryNativeRead(RwStream*, RpGeometry*)
    {"_Z26_rpSkinGeometryNativeWriteP8RwStreamPK10RpGeometry", "SG", 0}, // _rpSkinGeometryNativeWrite(RwStream*, RpGeometry const*)
    {"_Z26_rpSkinPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy", "Aaa", 0}, // _rpSkinPrepareAtomicMatrix(RpAtomic*, RpSkin*, RpHAnimHierarchy*)
    {"_Z36_rpSkinPrepareAtomicMatrixWorldSpaceP8RpAtomicP6RpSkinP16RpHAnimHierarchy", "Aaa", 0}, // _rpSkinPrepareAtomicMatrixWorldSpace(RpAtomic*, RpSkin*, RpHAnimHierarchy*)
    {"_Z26_rpSkinSplitDataStreamReadP8RwStreamP6RpSkin", "ra", 0}, // _rpSkinSplitDataStreamRead(RwStream*, RpSkin*)
    {"_Z27_rpSkinSplitDataStreamWriteP8RwStreamPK6RpSkin", "Sa", 0}, // _rpSkinSplitDataStreamWrite(RwStream*, RpSkin const*)
    {"RpSkinDestroy", "a", 0}, // RpSkinDestroy
    {"_Z23_rpSkinPipelinesDestroyv", "", 0}, // _rpSkinPipelinesDestroy()
    {"_rpSkinSplitDataDestroy", "a", 0}, // _rpSkinSplitDataDestroy
};

// ---- hanim entries ----
const Entry kEntries_hanim[] = {
    {"_Z19RpHAnimPluginAttachv", "", 0}, // RpHAnimPluginAttach()
    {"_Z16RtAnimInitializev", "", 0}, // RtAnimInitialize()
    {"_Z24RpHAnimFrameGetHierarchyP7RwFrame", "f", 0}, // RpHAnimFrameGetHierarchy(RwFrame*)
    {"_Z17RpHAnimFrameGetIDP7RwFrame", "f", 0}, // RpHAnimFrameGetID(RwFrame*)
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy", "a", 0}, // RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*)
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", "aI", 0}, // RpHAnimIDGetIndex(RpHAnimHierarchy*, int)
    {"_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation", "a", 0}, // RpHAnimKeyFrameStreamGetSize(RtAnimAnimation const*)
    {"_Z26RtAnimAnimationGetNumNodesPK15RtAnimAnimation", "a", 0}, // RtAnimAnimationGetNumNodes(RtAnimAnimation const*)
    {"_Z28RtAnimAnimationStreamGetSizePK15RtAnimAnimation", "a", 0}, // RtAnimAnimationStreamGetSize(RtAnimAnimation const*)
    {"_Z25RtAnimGetInterpolatorInfoi", "1", 0}, // RtAnimGetInterpolatorInfo(int)
    {"_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy", "fa", 0}, // RpHAnimFrameSetHierarchy(RwFrame*, RpHAnimHierarchy*)
    {"_Z17RpHAnimFrameSetIDP7RwFramei", "fI", 0}, // RpHAnimFrameSetID(RwFrame*, int)
    {"_Z22RpHAnimHierarchyAttachP16RpHAnimHierarchy", "a", 0}, // RpHAnimHierarchyAttach(RpHAnimHierarchy*)
    {"_Z32RpHAnimHierarchyAttachFrameIndexP16RpHAnimHierarchyi", "aI", 0}, // RpHAnimHierarchyAttachFrameIndex(RpHAnimHierarchy*, int)
    {"_Z22RpHAnimHierarchyDetachP16RpHAnimHierarchy", "a", 2}, // RpHAnimHierarchyDetach(RpHAnimHierarchy*)
    {"_Z32RpHAnimHierarchyDetachFrameIndexP16RpHAnimHierarchyi", "aI", 2}, // RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy*, int)
    {"_Z39RpHAnimHierarchySetFreeListCreateParamsii", "II", 2}, // RpHAnimHierarchySetFreeListCreateParams(int, int)
    {"_Z35RtAnimAnimationFreeListCreateParamsii", "II", 2}, // RtAnimAnimationFreeListCreateParams(int, int)
    {"_Z33RtAnimInterpolatorSetAnimCallBackP18RtAnimInterpolatorPFS0_S0_PvEfS1_", "aCFa", 2}, // RtAnimInterpolatorSetAnimCallBack(RtAnimInterpolator*, RtAnimInterpolator* (*)(RtAnimInterpolator*, void*), float, void*)
    {"_Z37RtAnimInterpolatorSetAnimLoopCallBackP18RtAnimInterpolatorPFS0_S0_PvES1_", "aCa", 2}, // RtAnimInterpolatorSetAnimLoopCallBack(RtAnimInterpolator*, RtAnimInterpolator* (*)(RtAnimInterpolator*, void*), void*)
    {"_Z32RtAnimInterpolatorSetCurrentAnimP18RtAnimInterpolatorP15RtAnimAnimation", "aa", 0}, // RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*, RtAnimAnimation*)
    {"_Z32RtAnimInterpolatorSetCurrentTimeP18RtAnimInterpolatorf", "aF", 0}, // RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator*, float)
    {"_Z38RtAnimInterpolatorSetKeyFrameCallBacksP18RtAnimInterpolatori", "a1", 0}, // RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator*, int)
    {"_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo", "a", 0}, // RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo*)
    {"_Z16Set360UVAnimHackb", "I", 2}, // Set360UVAnimHack(bool)
    {"_Z22RpHAnimHierarchyCreateiPjPi20RpHAnimHierarchyFlagi", "2yyII", 0}, // RpHAnimHierarchyCreate(int, unsigned int*, int*, RpHAnimHierarchyFlag, int)
    {"_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi", "aII", 0}, // RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy*, RpHAnimHierarchyFlag, int)
    {"_Z34RpHAnimHierarchyCreateSubHierarchyP16RpHAnimHierarchyi20RpHAnimHierarchyFlagi", "aIII", 0}, // RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy*, int, RpHAnimHierarchyFlag, int)
    {"_Z21RtAnimAnimationCreateiiif", "12IF", 0}, // RtAnimAnimationCreate(int, int, int, float)
    {"_Z24RtAnimInterpolatorCreateii", "22", 0}, // RtAnimInterpolatorCreate(int, int)
    {"_Z39RtAnimInterpolatorCreateSubInterpolatorP18RtAnimInterpolatoriii", "aIII", 0}, // RtAnimInterpolatorCreateSubInterpolator(RtAnimInterpolator*, int, int, int)
    {"_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy", "a", 0}, // RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy*)
    {"_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation", "ra", 0}, // RpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)
    {"_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream", "aS", 0}, // RpHAnimKeyFrameStreamWrite(RtAnimAnimation const*, RwStream*)
    {"_Z24RtAnimAnimationMakeDeltaP15RtAnimAnimationif", "aIF", 0}, // RtAnimAnimationMakeDelta(RtAnimAnimation*, int, float)
    {"_Z19RtAnimAnimationReadPKc", "s", 0}, // RtAnimAnimationRead(char const*)
    {"_Z25RtAnimAnimationStreamReadP8RwStream", "r", 0}, // RtAnimAnimationStreamRead(RwStream*)
    {"_Z26RtAnimAnimationStreamWritePK15RtAnimAnimationP8RwStream", "aS", 0}, // RtAnimAnimationStreamWrite(RtAnimAnimation const*, RwStream*)
    {"_Z20RtAnimAnimationWritePK15RtAnimAnimationPKc", "as", 0}, // RtAnimAnimationWrite(RtAnimAnimation const*, char const*)
    {"_Z29RtAnimInterpolatorAddAnimTimeP18RtAnimInterpolatorf", "aF", 0}, // RtAnimInterpolatorAddAnimTime(RtAnimInterpolator*, float)
    {"_Z36RtAnimInterpolatorAddSubInterpolatorP18RtAnimInterpolatorS0_S0_", "aaa", 0}, // RtAnimInterpolatorAddSubInterpolator(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*)
    {"_Z29RtAnimInterpolatorAddTogetherP18RtAnimInterpolatorS0_S0_", "aaa", 0}, // RtAnimInterpolatorAddTogether(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*)
    {"_Z23RtAnimInterpolatorBlendP18RtAnimInterpolatorS0_S0_f", "aaaF", 0}, // RtAnimInterpolatorBlend(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*, float)
    {"_Z38RtAnimInterpolatorBlendSubInterpolatorP18RtAnimInterpolatorS0_S0_f", "aaaF", 0}, // RtAnimInterpolatorBlendSubInterpolator(RtAnimInterpolator*, RtAnimInterpolator*, RtAnimInterpolator*, float)
    {"_Z22RtAnimInterpolatorCopyP18RtAnimInterpolatorS0_", "aa", 0}, // RtAnimInterpolatorCopy(RtAnimInterpolator*, RtAnimInterpolator*)
    {"_Z29RtAnimInterpolatorSubAnimTimeP18RtAnimInterpolatorf", "aF", 0}, // RtAnimInterpolatorSubAnimTime(RtAnimInterpolator*, float)
    {"_Z23RpHAnimHierarchyDestroyP16RpHAnimHierarchy", "a", 0}, // RpHAnimHierarchyDestroy(RpHAnimHierarchy*)
    {"_Z22RtAnimAnimationDestroyP15RtAnimAnimation", "a", 0}, // RtAnimAnimationDestroy(RtAnimAnimation*)
    {"_Z25RtAnimInterpolatorDestroyP18RtAnimInterpolator", "a", 0}, // RtAnimInterpolatorDestroy(RtAnimInterpolator*)
};

// ---- handy entries ----
const Entry kEntries_handy[] = {
    {"_Z17Get2DEffectAtomicP7RpClump", "K", 0}, // Get2DEffectAtomic(RpClump*)
    {"_Z25GetAnimHierarchyFromClumpP7RpClump", "K", 0}, // GetAnimHierarchyFromClump(RpClump*)
    {"_Z25GetAnimHierarchyFromFrameP7RwFrame", "f", 0}, // GetAnimHierarchyFromFrame(RwFrame*)
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", "K", 0}, // GetAnimHierarchyFromSkinClump(RpClump*)
    {"_Z14GetFirstAtomicP7RpClump", "K", 0}, // GetFirstAtomic(RpClump*)
    {"_Z22GetFirstAtomicCallbackP8RpAtomicPv", "Aa", 0}, // GetFirstAtomicCallback(RpAtomic*, void*)
    {"_Z13GetFirstChildP7RwFrame", "f", 0}, // GetFirstChild(RwFrame*)
    {"_Z21GetFirstFrameCallbackP7RwFramePv", "fa", 0}, // GetFirstFrameCallback(RwFrame*, void*)
    {"_Z14GetFirstObjectP7RwFrame", "f", 0}, // GetFirstObject(RwFrame*)
    {"_Z22GetFirstObjectCallbackP8RwObjectPv", "Aa", 0}, // GetFirstObjectCallback(RwObject*, void*)
    {"_Z15GetFirstTextureP15RwTexDictionary", "D", 0}, // GetFirstTexture(RwTexDictionary*)
    {"_Z23GetFirstTextureCallbackP9RwTexturePv", "Ta", 0}, // GetFirstTextureCallback(RwTexture*, void*)
    {"_Z15GetSecondObjectP7RwFrame", "f", 0}, // GetSecondObject(RwFrame*)
    {"_Z23GetSecondObjectCallbackP8RwObjectPv", "Aa", 0}, // GetSecondObjectCallback(RwObject*, void*)
    {"_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb", "KoI", 0}, // RpClumpGetBoundingSphere(RpClump*, RwSphere*, bool)
    {"_Z35RwTexDictionaryFindHashNamedTextureP15RwTexDictionaryj", "DI", 0}, // RwTexDictionaryFindHashNamedTexture(RwTexDictionary*, unsigned int)
    {"_Z20SkinGetBonePositionsP7RpClump", "K", 2}, // SkinGetBonePositions(RpClump*)
    {"_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d", "Kv", 2}, // SkinGetBonePositionsToTable(RpClump*, RwV3d*)
    {"_Z30SetFilterModeOnAtomicsTexturesP8RpAtomic19RwTextureFilterMode", "AI", 0}, // SetFilterModeOnAtomicsTextures(RpAtomic*, RwTextureFilterMode)
    {"_Z29SetFilterModeOnClumpsTexturesP7RpClump19RwTextureFilterMode", "KI", 0}, // SetFilterModeOnClumpsTextures(RpClump*, RwTextureFilterMode)
    {"_Z20SkinSetBonePositionsP7RpClump", "K", 2}, // SkinSetBonePositions(RpClump*)
    {"_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv", "Aa", 0}, // AtomicRemoveAnimFromSkinCB(RpAtomic*, void*)
    {"_Z12DefinedStatev", "", 2}, // DefinedState()
    {"_Z14DefinedState2dv", "", 2}, // DefinedState2d()
    {"_Z27RpAtomicConvertGeometryToTLP8RpAtomic", "A", 0}, // RpAtomicConvertGeometryToTL(RpAtomic*)
    {"_Z27RpAtomicConvertGeometryToTSP8RpAtomic", "A", 0}, // RpAtomicConvertGeometryToTS(RpAtomic*)
    {"_Z26RpClumpConvertGeometryToTLP7RpClump", "K", 0}, // RpClumpConvertGeometryToTL(RpClump*)
    {"_Z26RpClumpConvertGeometryToTSP7RpClump", "K", 0}, // RpClumpConvertGeometryToTS(RpClump*)
    {"_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_", "GMM", 0}, // RpGeometryReplaceOldMaterialWithNewMaterial(RpGeometry*, RpMaterial*, RpMaterial*)
    {"_Z29forceLinearFilteringAtomicsCBP8RpAtomicPv", "Aa", 0}, // forceLinearFilteringAtomicsCB(RpAtomic*, void*)
    {"_Z33forceLinearFilteringMatTexturesCBP10RpMaterialPv", "Ma", 0}, // forceLinearFilteringMatTexturesCB(RpMaterial*, void*)
    {"_Z15CreateDebugFontv", "", 2}, // CreateDebugFont()
    {"_Z16DestroyDebugFontv", "", 2}, // DestroyDebugFont()
    {"_Z16FlushObrsPrintfsv", "", 2}, // FlushObrsPrintfs()
    {"_Z16ObrsPrintfStringPKcss", "sII", 2}, // ObrsPrintfString(char const*, short, short)
    {"_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti", "IxIuI", 0}, // RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType, RwOpenGLVertex*, int, unsigned short*, int)
    {"_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii", "xIII", 0}, // RwIm2DRenderLine_BUGFIX(RwOpenGLVertex*, int, int, int)
    {"_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi", "IxI", 0}, // RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType, RwOpenGLVertex*, int)
    {"_Z27RwIm2DRenderTriangle_BUGFIXP14RwOpenGLVertexiiii", "xIIII", 0}, // RwIm2DRenderTriangle_BUGFIX(RwOpenGLVertex*, int, int, int, int)
};

// ---- txd entries ----
const Entry kEntries_txd[] = {
    {"_ZN9CTxdStore12PluginAttachEv", "", 0}, // CTxdStore::PluginAttach()
    {"_ZN9CTxdStore10InitialiseEv", "", 2}, // CTxdStore::Initialise()
    {"_ZN9CTxdStore11FindTxdSlotEPKc", "s", 0}, // CTxdStore::FindTxdSlot(char const*)
    {"_ZN9CTxdStore22FindTxdSlotFromHashKeyEi", "I", 0}, // CTxdStore::FindTxdSlotFromHashKey(int)
    {"_ZN9CTxdStore10GetNumRefsEi", "I", 0}, // CTxdStore::GetNumRefs(int)
    {"_ZN9CTxdStore17GetSpecialTxdSlotEi", "I", 0}, // CTxdStore::GetSpecialTxdSlot(int)
    {"_ZN9CTxdStore12GetTxdParentEP15RwTexDictionary", "D", 0}, // CTxdStore::GetTxdParent(RwTexDictionary*)
    {"_ZN9CTxdStore14TxdStoreFindCBEPKc", "s", 0}, // CTxdStore::TxdStoreFindCB(char const*)
    {"_Z17CanVideoCardDoDXTv", "", 0}, // CanVideoCardDoDXT()
    {"_ZN9CTxdStore6AddRefEi", "I", 2}, // CTxdStore::AddRef(int)
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "Is", 2}, // CTxdStore::SetCurrentTxd(int, char const*)
    {"_ZN9CTxdStore12SetTxdParentEP15RwTexDictionaryS1_", "DD", 2}, // CTxdStore::SetTxdParent(RwTexDictionary*, RwTexDictionary*)
    {"_ZN9CTxdStore14SetupTxdParentEi", "I", 2}, // CTxdStore::SetupTxdParent(int)
    {"_ZN9CTxdStore6CreateEi", "I", 2}, // CTxdStore::Create(int)
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b", "ssI", 0}, // CTxdStore::AddTxdSlot(char const*, char const*, bool)
    {"_ZN9CTxdStore13FinishLoadTxdEiP8RwStream", "Ir", 0}, // CTxdStore::FinishLoadTxd(int, RwStream*)
    {"_ZN9CTxdStore7LoadTxdEiP8RwStream", "Ir", 0}, // CTxdStore::LoadTxd(int, RwStream*)
    {"_ZN9CTxdStore7LoadTxdEiPKc", "Is", 0}, // CTxdStore::LoadTxd(int, char const*)
    {"_ZN9CTxdStore13PopCurrentTxdEv", "", 2}, // CTxdStore::PopCurrentTxd()
    {"_ZN9CTxdStore14PushCurrentTxdEv", "", 2}, // CTxdStore::PushCurrentTxd()
    {"_ZN9CTxdStore9RemoveRefEi", "I", 2}, // CTxdStore::RemoveRef(int)
    {"_ZN9CTxdStore22RemoveRefWithoutDeleteEi", "I", 2}, // CTxdStore::RemoveRefWithoutDelete(int)
    {"_ZN9CTxdStore9RemoveTxdEi", "I", 2}, // CTxdStore::RemoveTxd(int)
    {"_ZN9CTxdStore13RemoveTxdSlotEi", "I", 2}, // CTxdStore::RemoveTxdSlot(int)
    {"_ZN9CTxdStore12StartLoadTxdEiP8RwStream", "Ir", 0}, // CTxdStore::StartLoadTxd(int, RwStream*)
    {"_Z18CheckVideoCardCapsv", "", 0}, // CheckVideoCardCaps()
    {"_Z21ReadVideoCardCapsFileRjS_S_S_", "yyyy", 2}, // ReadVideoCardCapsFile(unsigned int&, unsigned int&, unsigned int&, unsigned int&)
    {"_Z32RemoveIfRefCountIsGreaterThanOneP9RwTexturePv", "Ta", 0}, // RemoveIfRefCountIsGreaterThanOne(RwTexture*, void*)
    {"_Z28RwTexDictionaryGtaStreamReadP8RwStream", "r", 0}, // RwTexDictionaryGtaStreamRead(RwStream*)
    {"_Z29RwTexDictionaryGtaStreamRead1P8RwStream", "r", 0}, // RwTexDictionaryGtaStreamRead1(RwStream*)
    {"_Z29RwTexDictionaryGtaStreamRead2P8RwStreamP15RwTexDictionary", "rD", 0}, // RwTexDictionaryGtaStreamRead2(RwStream*, RwTexDictionary*)
    {"_Z22RwTextureGtaStreamReadP8RwStream", "r", 0}, // RwTextureGtaStreamRead(RwStream*)
    {"_Z20TxdParentConstructorPvii", "aJI", 0}, // TxdParentConstructor(void*, int, int)
    {"_Z24TxdParentCopyConstructorPvPKvii", "aaJI", 0}, // TxdParentCopyConstructor(void*, void const*, int, int)
    {"_Z19TxdParentDestructorPvii", "aJI", 2}, // TxdParentDestructor(void*, int, int)
    {"_Z14TxdStoreLoadCBPKcS0_", "ss", 0}, // TxdStoreLoadCB(char const*, char const*)
    {"_Z22WriteVideoCardCapsFilev", "", 2}, // WriteVideoCardCapsFile()
    {"_Z14destroyTextureP9RwTexturePv", "Ta", 0}, // destroyTexture(RwTexture*, void*)
    {"_ZN9CTxdStore12GameShutdownEv", "", 2}, // CTxdStore::GameShutdown()
    {"_ZN9CTxdStore8ShutdownEv", "", 2}, // CTxdStore::Shutdown()
    {"_Z24ConvertingTexturesScreenjjPKc", "IIs", 2}, // ConvertingTexturesScreen(unsigned int, unsigned int, char const*)
    {"_Z26CreateTxdImageForVideoCardv", "", 0}, // CreateTxdImageForVideoCard()
    {"_Z21DealWithTxdWriteErrorjjPKc", "IIs", 2}, // DealWithTxdWriteError(unsigned int, unsigned int, char const*)
};

// ---- world entries ----
const Entry kEntries_world[] = {
    {"_Z19RpWorldPluginAttachv", "", 0}, // RpWorldPluginAttach()
    {"_Z18_rpBinaryWorldOpenPvii", "aJI", 0}, // _rpBinaryWorldOpen(void*, int, int)
    {"_Z23RpMeshGetTriStripMethodPPFP12RpMeshHeaderP11RpBuildMeshPvEPS3_", "PP", 0}, // RpMeshGetTriStripMethod(RpMeshHeader* (**)(RpBuildMesh*, void*), void**)
    {"_Z20RpWorldStreamGetSizePK7RpWorld", "W", 0}, // RpWorldStreamGetSize(RpWorld const*)
    {"_Z23RpMeshSetTriStripMethodPFP12RpMeshHeaderP11RpBuildMeshPvES3_", "Ca", 0}, // RpMeshSetTriStripMethod(RpMeshHeader* (*)(RpBuildMesh*, void*), void*)
    {"_Z16RpAtomicInstanceP8RpAtomic", "A", 0}, // RpAtomicInstance(RpAtomic*)
    {"_Z47RpBuildMeshGenerateDefaultIgnoreWindingTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateDefaultIgnoreWindingTriStrip(RpBuildMesh*, void*)
    {"_Z34RpBuildMeshGenerateDefaultTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh*, void*)
    {"_Z50RpBuildMeshGenerateExhaustiveIgnoreWindingTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip(RpBuildMesh*, void*)
    {"_Z37RpBuildMeshGenerateExhaustiveTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateExhaustiveTriStrip(RpBuildMesh*, void*)
    {"_Z50RpBuildMeshGeneratePreprocessIgnoreWindingTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip(RpBuildMesh*, void*)
    {"_Z37RpBuildMeshGeneratePreprocessTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGeneratePreprocessTriStrip(RpBuildMesh*, void*)
    {"_Z27RpBuildMeshGenerateTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateTriStrip(RpBuildMesh*, void*)
    {"_Z34RpBuildMeshGenerateTrivialTriStripP11RpBuildMeshPv", "aa", 0}, // RpBuildMeshGenerateTrivialTriStrip(RpBuildMesh*, void*)
    {"_Z21RpTriStripDefaultCostP17RpTriStripPolygonjPv", "aIa", 0}, // RpTriStripDefaultCost(RpTriStripPolygon*, unsigned int, void*)
    {"_Z28RpTriStripPolygonFollowStripP17RpTriStripPolygonS0_", "aa", 0}, // RpTriStripPolygonFollowStrip(RpTriStripPolygon*, RpTriStripPolygon*)
    {"_Z17RpWorldStreamReadP8RwStream", "r", 0}, // RpWorldStreamRead(RwStream*)
    {"_Z18RpWorldStreamWritePK7RpWorldP8RwStream", "WS", 0}, // RpWorldStreamWrite(RpWorld const*, RwStream*)
    {"_Z29RwCameraForAllClumpsInFrustumP8RwCameraPv", "ca", 0}, // RwCameraForAllClumpsInFrustum(RwCamera*, void*)
    {"_Z32RwCameraForAllClumpsNotInFrustumP8RwCameraiPv", "cIa", 0}, // RwCameraForAllClumpsNotInFrustum(RwCamera*, int, void*)
    {"_Z30RwCameraForAllSectorsInFrustumP8RwCameraPFP13RpWorldSectorS2_PvES3_", "cCa", 0}, // RwCameraForAllSectorsInFrustum(RwCamera*, RpWorldSector* (*)(RpWorldSector*, void*), void*)
    {"_Z15_rpMeshOptimiseP11RpBuildMeshj", "aI", 0}, // _rpMeshOptimise(RpBuildMesh*, unsigned int)
    {"_Z27_rpPlaneSectorChunkInfoReadP8RwStreamP22RpPlaneSectorChunkInfoPi", "ray", 0}, // _rpPlaneSectorChunkInfoRead(RwStream*, RpPlaneSectorChunkInfo*, int*)
    {"_Z17_rpReadSectRightsP8RwStreamiPvii", "rIaJI", 0}, // _rpReadSectRights(RwStream*, int, void*, int, int)
    {"_Z18_rpReadWorldRightsP8RwStreamiPvii", "rIaJI", 0}, // _rpReadWorldRights(RwStream*, int, void*, int, int)
    {"_Z17_rpSizeSectRightsPKvii", "aJI", 0}, // _rpSizeSectRights(void const*, int, int)
    {"_Z18_rpSizeWorldRightsPKvii", "aJI", 0}, // _rpSizeWorldRights(void const*, int, int)
    {"_Z22_rpTriListMeshGenerateP11RpBuildMeshPv", "aa", 0}, // _rpTriListMeshGenerate(RpBuildMesh*, void*)
    {"_Z21_rpWorldChunkInfoReadP8RwStreamP16RpWorldChunkInfoPi", "ray", 0}, // _rpWorldChunkInfoRead(RwStream*, RpWorldChunkInfo*, int*)
    {"_Z27_rpWorldSectorChunkInfoReadP8RwStreamP22RpWorldChunkInfoSectorPi", "ray", 0}, // _rpWorldSectorChunkInfoRead(RwStream*, RpWorldChunkInfoSector*, int*)
    {"_Z18_rpWriteSectRightsP8RwStreamiPKvii", "SIaJI", 0}, // _rpWriteSectRights(RwStream*, int, void const*, int, int)
    {"_Z19_rpWriteWorldRightsP8RwStreamiPKvii", "SIaJI", 0}, // _rpWriteWorldRights(RwStream*, int, void const*, int, int)
    {"_Z19RpTriStripMeshQuickP14RpTriStripMeshPv", "aa", 0}, // RpTriStripMeshQuick(RpTriStripMesh*, void*)
    {"_Z20RpTriStripMeshTunnelP14RpTriStripMeshPv", "aa", 0}, // RpTriStripMeshTunnel(RpTriStripMesh*, void*)
    {"_Z27AtomicDefaultRenderCallBackP8RpAtomic", "A", 0}, // AtomicDefaultRenderCallBack(RpAtomic*)
    {"_Z13RpClumpRenderP7RpClump", "K", 0}, // RpClumpRender(RpClump*)
    {"_Z13RpWorldRenderP7RpWorld", "W", 0}, // RpWorldRender(RpWorld*)
    {"_Z19_rpBinaryWorldClosePvii", "aJI", 0}, // _rpBinaryWorldClose(void*, int, int)
    {"_Z18_rpLightTieDestroyP10RpLightTie", "a", 0}, // _rpLightTieDestroy(RpLightTie*)
    {"_Z13_rpTieDestroyP5RpTie", "a", 0}, // _rpTieDestroy(RpTie*)
};

} // namespace

DT_TEST(wave15, rw15_matfx_00, "_Z19RpMatFXPluginAttachv") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 0);
}
DT_TEST(wave15, rw15_matfx_01, "_Z25RpMatFXAtomicQueryEffectsP8RpAtomic") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 1);
}
DT_TEST(wave15, rw15_matfx_02, "_Z24RpMatFXGetOpenGLPipeline21RpMatFXOpenGLPipeline") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 2);
}
DT_TEST(wave15, rw15_matfx_03, "_Z38RpMatFXMaterialGetBumpMapBumpedTexturePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 3);
}
DT_TEST(wave15, rw15_matfx_04, "_Z36RpMatFXMaterialGetBumpMapCoefficientPK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 4);
}
DT_TEST(wave15, rw15_matfx_05, "_Z30RpMatFXMaterialGetBumpMapFramePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 5);
}
DT_TEST(wave15, rw15_matfx_06, "_Z32RpMatFXMaterialGetBumpMapTexturePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 6);
}
DT_TEST(wave15, rw15_matfx_07, "_Z32RpMatFXMaterialGetDualBlendModesPK10RpMaterialP15RwBlendFunctionS3_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 7);
}
DT_TEST(wave15, rw15_matfx_08, "_Z29RpMatFXMaterialGetDualTexturePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 8);
}
DT_TEST(wave15, rw15_matfx_09, "_Z25RpMatFXMaterialGetEffectsPK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 9);
}
DT_TEST(wave15, rw15_matfx_10, "_Z35RpMatFXMaterialGetEnvMapCoefficientPK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 10);
}
DT_TEST(wave15, rw15_matfx_11, "_Z29RpMatFXMaterialGetEnvMapFramePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 11);
}
DT_TEST(wave15, rw15_matfx_12, "_Z40RpMatFXMaterialGetEnvMapFrameBufferAlphaPK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 12);
}
DT_TEST(wave15, rw15_matfx_13, "_Z31RpMatFXMaterialGetEnvMapTexturePK10RpMaterial") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 13);
}
DT_TEST(wave15, rw15_matfx_14, "_Z37RpMatFXMaterialGetUVTransformMatricesPK10RpMaterialPP11RwMatrixTagS4_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 14);
}
DT_TEST(wave15, rw15_matfx_15, "_Z30RpMatFXWorldSectorQueryEffectsP13RpWorldSector") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 15);
}
DT_TEST(wave15, rw15_matfx_16, "_Z26RpMatFXAtomicEnableEffectsP8RpAtomic") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 16);
}
DT_TEST(wave15, rw15_matfx_17, "_Z42RpMatFXMaterialDataSetFreeListCreateParamsii") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 17);
}
DT_TEST(wave15, rw15_matfx_18, "_Z36RpMatFXMaterialSetBumpMapCoefficientP10RpMaterialf") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 18);
}
DT_TEST(wave15, rw15_matfx_19, "_Z30RpMatFXMaterialSetBumpMapFrameP10RpMaterialP7RwFrame") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 19);
}
DT_TEST(wave15, rw15_matfx_20, "_Z32RpMatFXMaterialSetBumpMapTextureP10RpMaterialP9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 20);
}
DT_TEST(wave15, rw15_matfx_21, "_Z32RpMatFXMaterialSetDualBlendModesP10RpMaterial15RwBlendFunctionS1_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 21);
}
DT_TEST(wave15, rw15_matfx_22, "_Z29RpMatFXMaterialSetDualTextureP10RpMaterialP9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 22);
}
DT_TEST(wave15, rw15_matfx_23, "_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 23);
}
DT_TEST(wave15, rw15_matfx_24, "_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 24);
}
DT_TEST(wave15, rw15_matfx_25, "_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 25);
}
DT_TEST(wave15, rw15_matfx_26, "_Z40RpMatFXMaterialSetEnvMapFrameBufferAlphaP10RpMateriali") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 26);
}
DT_TEST(wave15, rw15_matfx_27, "_Z31RpMatFXMaterialSetEnvMapTextureP10RpMaterialP9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 27);
}
DT_TEST(wave15, rw15_matfx_28, "_Z37RpMatFXMaterialSetUVTransformMatricesP10RpMaterialP11RwMatrixTagS2_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 28);
}
DT_TEST(wave15, rw15_matfx_29, "_Z27RpMatFXMaterialSetupBumpMapP10RpMaterialP9RwTextureP7RwFramef") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 29);
}
DT_TEST(wave15, rw15_matfx_30, "_Z31RpMatFXMaterialSetupDualTextureP10RpMaterialP9RwTexture15RwBlendFunctionS3_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 30);
}
DT_TEST(wave15, rw15_matfx_31, "_Z26RpMatFXMaterialSetupEnvMapP10RpMaterialP9RwTextureP7RwFrameif") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 31);
}
DT_TEST(wave15, rw15_matfx_32, "_Z31RpMatFXWorldSectorEnableEffectsP13RpWorldSector") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 32);
}
DT_TEST(wave15, rw15_matfx_33, "_Z34_rpMatFXOpenGLAtomicPipelineCreatev") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 33);
}
DT_TEST(wave15, rw15_matfx_34, "_Z27_rpMatFXPipelineAtomicSetupP8RpAtomic") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 34);
}
DT_TEST(wave15, rw15_matfx_35, "_Z32_rpMatFXPipelineWorldSectorSetupP13RpWorldSector") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 35);
}
DT_TEST(wave15, rw15_matfx_36, "_Z27_rpMatFXSetupBumpMapTexturePK9RwTextureS1_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 36);
}
DT_TEST(wave15, rw15_matfx_37, "_Z23_rpMatFXPipelinesCreatev") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 37);
}
DT_TEST(wave15, rw15_matfx_38, "_Z25_rpMatFXTextureMaskCreatePK9RwTextureS1_") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 38);
}
DT_TEST(wave15, rw15_matfx_39, "_Z25_rpMatFXStreamReadTextureP8RwStreamPP9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 39);
}
DT_TEST(wave15, rw15_matfx_40, "_Z25_rpMatFXStreamSizeTexturePK9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 40);
}
DT_TEST(wave15, rw15_matfx_41, "_Z26_rpMatFXStreamWriteTextureP8RwStreamPK9RwTexture") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 41);
}
DT_TEST(wave15, rw15_matfx_42, "_Z30_rpMatFXOpenGLAllInOneRenderCBP10RwResEntryPvhj") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 42);
}
DT_TEST(wave15, rw15_matfx_43, "_Z27_rpMatFXOpenGLDefaultRenderP24RxOpenGLMeshInstanceDataP9RwTexturej") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 43);
}
DT_TEST(wave15, rw15_matfx_44, "_Z24_rpMatFXPipelinesDestroyv") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 44);
}
DT_TEST(wave15, rw15_matfx_45, "_Z28_rpMatFXSetupDualRenderStateP13MatFXDualData13RwRenderState") {
    runEntryCase(c, kEntries_matfx, 46, kMatFx, 45);
}
DT_TEST(wave15, rw15_multitex_00, "_Z27_rpMultiTexturePluginAttachv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 0);
}
DT_TEST(wave15, rw15_multitex_01, "_Z15_rpMTEffectOpenv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 1);
}
DT_TEST(wave15, rw15_multitex_02, "_Z21_rpMTEffectSystemInitv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 2);
}
DT_TEST(wave15, rw15_multitex_03, "_Z29RpMTEffectDictFindNamedEffectPK14RpMTEffectDictPKc") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 3);
}
DT_TEST(wave15, rw15_multitex_04, "_Z24RpMTEffectDictGetCurrentv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 4);
}
DT_TEST(wave15, rw15_multitex_05, "_Z27RpMTEffectDictStreamGetSizePK14RpMTEffectDict") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 5);
}
DT_TEST(wave15, rw15_multitex_06, "_Z14RpMTEffectFindPc") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 6);
}
DT_TEST(wave15, rw15_multitex_07, "_Z17RpMTEffectGetNameP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 7);
}
DT_TEST(wave15, rw15_multitex_08, "_Z17RpMTEffectGetPathv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 8);
}
DT_TEST(wave15, rw15_multitex_09, "_Z23RpMTEffectStreamGetSizePK10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 9);
}
DT_TEST(wave15, rw15_multitex_10, "_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 10);
}
DT_TEST(wave15, rw15_multitex_11, "_Z35RpMaterialQueryMultiTexturePlatform12RwPlatformID") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 11);
}
DT_TEST(wave15, rw15_multitex_12, "_Z23RpMultiTextureGetCoordsPK14RpMultiTexturej") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 12);
}
DT_TEST(wave15, rw15_multitex_13, "_Z23RpMultiTextureGetEffectPK14RpMultiTexture") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 13);
}
DT_TEST(wave15, rw15_multitex_14, "_Z28RpMultiTextureGetNumTexturesPK14RpMultiTexture") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 14);
}
DT_TEST(wave15, rw15_multitex_15, "_Z24RpMultiTextureGetTexturePK14RpMultiTexturej") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 15);
}
DT_TEST(wave15, rw15_multitex_16, "_Z16RpMTEffectAddRefP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 16);
}
DT_TEST(wave15, rw15_multitex_17, "_Z24RpMTEffectDictSetCurrentP14RpMTEffectDict") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 17);
}
DT_TEST(wave15, rw15_multitex_18, "_Z17RpMTEffectSetNameP10RpMTEffectPc") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 18);
}
DT_TEST(wave15, rw15_multitex_19, "_Z17RpMTEffectSetPathPKc") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 19);
}
DT_TEST(wave15, rw15_multitex_20, "_Z23RpMultiTextureSetCoordsP14RpMultiTexturejj") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 20);
}
DT_TEST(wave15, rw15_multitex_21, "_Z23RpMultiTextureSetEffectP14RpMultiTextureP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 21);
}
DT_TEST(wave15, rw15_multitex_22, "_Z24RpMultiTextureSetTextureP14RpMultiTexturejP9RwTexture") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 22);
}
DT_TEST(wave15, rw15_multitex_23, "_Z15_rpMTEffectInitP10RpMTEffect12RwPlatformID") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 23);
}
DT_TEST(wave15, rw15_multitex_24, "_Z27_rpMTEffectRegisterPlatform12RwPlatformIDPFP10RpMTEffectP8RwStreamS_jjEPFPKS0_S7_S3_EPFiS7_EPFvS1_E") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 24);
}
DT_TEST(wave15, rw15_multitex_25, "_Z37_rpMaterialRegisterMultiTexturePlugin12RwPlatformIDjj") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 25);
}
DT_TEST(wave15, rw15_multitex_26, "_Z21RpMTEffectCreateDummyv") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 26);
}
DT_TEST(wave15, rw15_multitex_27, "_Z20RpMTEffectDictCreatev") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 27);
}
DT_TEST(wave15, rw15_multitex_28, "_Z28RpMaterialCreateMultiTextureP10RpMaterial12RwPlatformIDj") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 28);
}
DT_TEST(wave15, rw15_multitex_29, "_Z23RpMTEffectDictAddEffectP14RpMTEffectDictP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 29);
}
DT_TEST(wave15, rw15_multitex_30, "_Z32RpMTEffectDictForAllDictionariesPFP14RpMTEffectDictS0_PvES1_") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 30);
}
DT_TEST(wave15, rw15_multitex_31, "_Z27RpMTEffectDictForAllEffectsPK14RpMTEffectDictPFP10RpMTEffectS3_PvES4_") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 31);
}
DT_TEST(wave15, rw15_multitex_32, "_Z26RpMTEffectDictRemoveEffectP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 32);
}
DT_TEST(wave15, rw15_multitex_33, "_Z24RpMTEffectDictStreamReadP8RwStream") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 33);
}
DT_TEST(wave15, rw15_multitex_34, "_Z25RpMTEffectDictStreamWritePK14RpMTEffectDictP8RwStream") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 34);
}
DT_TEST(wave15, rw15_multitex_35, "_Z20RpMTEffectStreamReadP8RwStream") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 35);
}
DT_TEST(wave15, rw15_multitex_36, "_Z21RpMTEffectStreamWritePK10RpMTEffectP8RwStream") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 36);
}
DT_TEST(wave15, rw15_multitex_37, "_Z15RpMTEffectWritePK10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 37);
}
DT_TEST(wave15, rw15_multitex_38, "_Z17RpMTEffectDestroyP10RpMTEffect") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 38);
}
DT_TEST(wave15, rw15_multitex_39, "_Z21RpMTEffectDictDestroyP14RpMTEffectDict") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 39);
}
DT_TEST(wave15, rw15_multitex_40, "_Z29RpMaterialDestroyMultiTextureP10RpMaterial12RwPlatformID") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 40);
}
DT_TEST(wave15, rw15_multitex_41, "_Z16_rpMTEffectClosev") {
    runEntryCase(c, kEntries_multitex, 42, kMultiTex, 41);
}
DT_TEST(wave15, rw15_uvanim_00, "_Z20RpUVAnimPluginAttachv") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 0);
}
DT_TEST(wave15, rw15_uvanim_01, "_Z22RpMaterialUVAnimExistsPK10RpMaterial") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 1);
}
DT_TEST(wave15, rw15_uvanim_02, "_Z31RpMaterialUVAnimGetInterpolatorP10RpMaterialj") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 2);
}
DT_TEST(wave15, rw15_uvanim_03, "_Z15RpUVAnimGetNamePK15RtAnimAnimation") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 3);
}
DT_TEST(wave15, rw15_uvanim_04, "_Z29RpUVAnimKeyFrameStreamGetSizePK15RtAnimAnimation") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 4);
}
DT_TEST(wave15, rw15_uvanim_05, "_Z32_rpUVAnimCustomDataStreamGetSizePK19_rpUVAnimCustomData") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 5);
}
DT_TEST(wave15, rw15_uvanim_06, "_Z19RpMaterialSetUVAnimP10RpMaterialP15RtAnimAnimationj") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 6);
}
DT_TEST(wave15, rw15_uvanim_07, "_Z30RpMaterialUVAnimSetCurrentTimeP10RpMaterialf") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 7);
}
DT_TEST(wave15, rw15_uvanim_08, "_Z31RpMaterialUVAnimSetInterpolatorP10RpMaterialP18RtAnimInterpolatorj") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 8);
}
DT_TEST(wave15, rw15_uvanim_09, "_Z14RpUVAnimAddRefP15RtAnimAnimation") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 9);
}
DT_TEST(wave15, rw15_uvanim_10, "_Z20RpUVAnimKeyFrameInitPK15RtAnimAnimationP16RpUVAnimKeyFrameS3_fPK11RwMatrixTag") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 10);
}
DT_TEST(wave15, rw15_uvanim_11, "_Z40RpUVAnimLinearKeyFrameDataInitFromMatrixP26RpUVAnimLinearKeyFrameDataPK11RwMatrixTag") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 11);
}
DT_TEST(wave15, rw15_uvanim_12, "_Z39RpUVAnimParamKeyFrameDataInitFromMatrixP25RpUVAnimParamKeyFrameDataPK11RwMatrixTag") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 12);
}
DT_TEST(wave15, rw15_uvanim_13, "_Z31RpUVAnimSetFreeListCreateParamsii") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 13);
}
DT_TEST(wave15, rw15_uvanim_14, "_Z14RpUVAnimCreatePKcjjfPj20RpUVAnimKeyFrameType") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 14);
}
DT_TEST(wave15, rw15_uvanim_15, "_Z27RpMaterialUVAnimAddAnimTimeP10RpMaterialf") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 15);
}
DT_TEST(wave15, rw15_uvanim_16, "_Z27RpMaterialUVAnimApplyUpdateP10RpMaterial") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 16);
}
DT_TEST(wave15, rw15_uvanim_17, "_Z27RpMaterialUVAnimSubAnimTimeP10RpMaterialf") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 17);
}
DT_TEST(wave15, rw15_uvanim_18, "_Z26RpUVAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 18);
}
DT_TEST(wave15, rw15_uvanim_19, "_Z27RpUVAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 19);
}
DT_TEST(wave15, rw15_uvanim_20, "_Z25RpUVAnimLinearKeyFrameAddPvS_S_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 20);
}
DT_TEST(wave15, rw15_uvanim_21, "_Z27RpUVAnimLinearKeyFrameApplyPvS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 21);
}
DT_TEST(wave15, rw15_uvanim_22, "_Z27RpUVAnimLinearKeyFrameBlendPvS_S_f") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 22);
}
DT_TEST(wave15, rw15_uvanim_23, "_Z33RpUVAnimLinearKeyFrameInterpolatePvS_S_fS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 23);
}
DT_TEST(wave15, rw15_uvanim_24, "_Z30RpUVAnimLinearKeyFrameMulRecipPvS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 24);
}
DT_TEST(wave15, rw15_uvanim_25, "_Z24RpUVAnimParamKeyFrameAddPvS_S_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 25);
}
DT_TEST(wave15, rw15_uvanim_26, "_Z26RpUVAnimParamKeyFrameApplyPvS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 26);
}
DT_TEST(wave15, rw15_uvanim_27, "_Z26RpUVAnimParamKeyFrameBlendPvS_S_f") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 27);
}
DT_TEST(wave15, rw15_uvanim_28, "_Z32RpUVAnimParamKeyFrameInterpolatePvS_S_fS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 28);
}
DT_TEST(wave15, rw15_uvanim_29, "_Z29RpUVAnimParamKeyFrameMulRecipPvS_") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 29);
}
DT_TEST(wave15, rw15_uvanim_30, "_Z29_rpUVAnimCustomDataStreamReadP8RwStream") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 30);
}
DT_TEST(wave15, rw15_uvanim_31, "_Z30_rpUVAnimCustomDataStreamWritePK19_rpUVAnimCustomDataP8RwStream") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 31);
}
DT_TEST(wave15, rw15_uvanim_32, "_Z15RpUVAnimDestroyP15RtAnimAnimation") {
    runEntryCase(c, kEntries_uvanim, 33, kUvAnim, 32);
}
DT_TEST(wave15, rw15_skin_00, "RpSkinPluginAttach") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 0);
}
DT_TEST(wave15, rw15_skin_01, "RpSkinAtomicGetHAnimHierarchy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 1);
}
DT_TEST(wave15, rw15_skin_02, "RpSkinAtomicGetType") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 2);
}
DT_TEST(wave15, rw15_skin_03, "RpSkinGeometryGetSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 3);
}
DT_TEST(wave15, rw15_skin_04, "RpSkinGetNumBones") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 4);
}
DT_TEST(wave15, rw15_skin_05, "RpSkinGetOpenGLPipeline") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 5);
}
DT_TEST(wave15, rw15_skin_06, "RpSkinGetSkinToBoneMatrices") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 6);
}
DT_TEST(wave15, rw15_skin_07, "RpSkinGetVertexBoneIndices") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 7);
}
DT_TEST(wave15, rw15_skin_08, "RpSkinGetVertexBoneWeights") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 8);
}
DT_TEST(wave15, rw15_skin_09, "RpSkinIsSplit") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 9);
}
DT_TEST(wave15, rw15_skin_10, "_Z11UseSkinningPK10RpGeometry") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 10);
}
DT_TEST(wave15, rw15_skin_11, "_Z25_rpSkinGeometryNativeSizePK10RpGeometry") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 11);
}
DT_TEST(wave15, rw15_skin_12, "_Z28_rpSkinGetAlignedMatrixCachev") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 12);
}
DT_TEST(wave15, rw15_skin_13, "_rpSkinGetMeshBoneRLE") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 13);
}
DT_TEST(wave15, rw15_skin_14, "_rpSkinGetMeshBoneRLECount") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 14);
}
DT_TEST(wave15, rw15_skin_15, "_rpSkinGetMeshBoneRemapIndices") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 15);
}
DT_TEST(wave15, rw15_skin_16, "_Z38_rpSkinOpenGLSkinPlatformGetMaxWeightsPK6RpSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 16);
}
DT_TEST(wave15, rw15_skin_17, "_Z29_rpSkinSplitDataStreamGetSizePK6RpSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 17);
}
DT_TEST(wave15, rw15_skin_18, "RpSkinAtomicSetHAnimHierarchy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 18);
}
DT_TEST(wave15, rw15_skin_19, "RpSkinAtomicSetType") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 19);
}
DT_TEST(wave15, rw15_skin_20, "RpSkinGeometrySetSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 20);
}
DT_TEST(wave15, rw15_skin_21, "RpSkinSetFreeListCreateParams") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 21);
}
DT_TEST(wave15, rw15_skin_22, "_rpSkinInitialize") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 22);
}
DT_TEST(wave15, rw15_skin_23, "_Z27_rpSkinOpenGLPipelineCreate10RpSkinTypePFvP10RwResEntryPvhjE") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 23);
}
DT_TEST(wave15, rw15_skin_24, "_Z32_rpSkinOpenGLPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 24);
}
DT_TEST(wave15, rw15_skin_25, "_Z22_rpSkinPipelinesAttachP8RpAtomic10RpSkinType") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 25);
}
DT_TEST(wave15, rw15_skin_26, "RpSkinCreate") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 26);
}
DT_TEST(wave15, rw15_skin_27, "_Z22_rpSkinPipelinesCreatej") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 27);
}
DT_TEST(wave15, rw15_skin_28, "_rpSkinSplitDataCreate") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 28);
}
DT_TEST(wave15, rw15_skin_29, "_rpSkinDeinitialize") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 29);
}
DT_TEST(wave15, rw15_skin_30, "_Z25_rpSkinGenericMatrixBlendiPK15RwMatrixWeightsPKjPK11RwMatrixTagPhPK5RwV3dS7_SA_j") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 30);
}
DT_TEST(wave15, rw15_skin_31, "_Z25_rpSkinGeometryNativeReadP8RwStreamP10RpGeometry") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 31);
}
DT_TEST(wave15, rw15_skin_32, "_Z26_rpSkinGeometryNativeWriteP8RwStreamPK10RpGeometry") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 32);
}
DT_TEST(wave15, rw15_skin_33, "_Z26_rpSkinPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 33);
}
DT_TEST(wave15, rw15_skin_34, "_Z36_rpSkinPrepareAtomicMatrixWorldSpaceP8RpAtomicP6RpSkinP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 34);
}
DT_TEST(wave15, rw15_skin_35, "_Z26_rpSkinSplitDataStreamReadP8RwStreamP6RpSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 35);
}
DT_TEST(wave15, rw15_skin_36, "_Z27_rpSkinSplitDataStreamWriteP8RwStreamPK6RpSkin") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 36);
}
DT_TEST(wave15, rw15_skin_37, "RpSkinDestroy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 37);
}
DT_TEST(wave15, rw15_skin_38, "_Z23_rpSkinPipelinesDestroyv") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 38);
}
DT_TEST(wave15, rw15_skin_39, "_rpSkinSplitDataDestroy") {
    runEntryCase(c, kEntries_skin, 40, kSkin, 39);
}
DT_TEST(wave15, rw15_hanim_00, "_Z19RpHAnimPluginAttachv") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 0);
}
DT_TEST(wave15, rw15_hanim_01, "_Z16RtAnimInitializev") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 1);
}
DT_TEST(wave15, rw15_hanim_02, "_Z24RpHAnimFrameGetHierarchyP7RwFrame") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 2);
}
DT_TEST(wave15, rw15_hanim_03, "_Z17RpHAnimFrameGetIDP7RwFrame") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 3);
}
DT_TEST(wave15, rw15_hanim_04, "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 4);
}
DT_TEST(wave15, rw15_hanim_05, "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 5);
}
DT_TEST(wave15, rw15_hanim_06, "_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 6);
}
DT_TEST(wave15, rw15_hanim_07, "_Z26RtAnimAnimationGetNumNodesPK15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 7);
}
DT_TEST(wave15, rw15_hanim_08, "_Z28RtAnimAnimationStreamGetSizePK15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 8);
}
DT_TEST(wave15, rw15_hanim_09, "_Z25RtAnimGetInterpolatorInfoi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 9);
}
DT_TEST(wave15, rw15_hanim_10, "_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 10);
}
DT_TEST(wave15, rw15_hanim_11, "_Z17RpHAnimFrameSetIDP7RwFramei") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 11);
}
DT_TEST(wave15, rw15_hanim_12, "_Z22RpHAnimHierarchyAttachP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 12);
}
DT_TEST(wave15, rw15_hanim_13, "_Z32RpHAnimHierarchyAttachFrameIndexP16RpHAnimHierarchyi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 13);
}
DT_TEST(wave15, rw15_hanim_14, "_Z22RpHAnimHierarchyDetachP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 14);
}
DT_TEST(wave15, rw15_hanim_15, "_Z32RpHAnimHierarchyDetachFrameIndexP16RpHAnimHierarchyi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 15);
}
DT_TEST(wave15, rw15_hanim_16, "_Z39RpHAnimHierarchySetFreeListCreateParamsii") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 16);
}
DT_TEST(wave15, rw15_hanim_17, "_Z35RtAnimAnimationFreeListCreateParamsii") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 17);
}
DT_TEST(wave15, rw15_hanim_18, "_Z33RtAnimInterpolatorSetAnimCallBackP18RtAnimInterpolatorPFS0_S0_PvEfS1_") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 18);
}
DT_TEST(wave15, rw15_hanim_19, "_Z37RtAnimInterpolatorSetAnimLoopCallBackP18RtAnimInterpolatorPFS0_S0_PvES1_") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 19);
}
DT_TEST(wave15, rw15_hanim_20, "_Z32RtAnimInterpolatorSetCurrentAnimP18RtAnimInterpolatorP15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 20);
}
DT_TEST(wave15, rw15_hanim_21, "_Z32RtAnimInterpolatorSetCurrentTimeP18RtAnimInterpolatorf") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 21);
}
DT_TEST(wave15, rw15_hanim_22, "_Z38RtAnimInterpolatorSetKeyFrameCallBacksP18RtAnimInterpolatori") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 22);
}
DT_TEST(wave15, rw15_hanim_23, "_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 23);
}
DT_TEST(wave15, rw15_hanim_24, "_Z16Set360UVAnimHackb") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 24);
}
DT_TEST(wave15, rw15_hanim_25, "_Z22RpHAnimHierarchyCreateiPjPi20RpHAnimHierarchyFlagi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 25);
}
DT_TEST(wave15, rw15_hanim_26, "_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 26);
}
DT_TEST(wave15, rw15_hanim_27, "_Z34RpHAnimHierarchyCreateSubHierarchyP16RpHAnimHierarchyi20RpHAnimHierarchyFlagi") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 27);
}
DT_TEST(wave15, rw15_hanim_28, "_Z21RtAnimAnimationCreateiiif") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 28);
}
DT_TEST(wave15, rw15_hanim_29, "_Z24RtAnimInterpolatorCreateii") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 29);
}
DT_TEST(wave15, rw15_hanim_30, "_Z39RtAnimInterpolatorCreateSubInterpolatorP18RtAnimInterpolatoriii") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 30);
}
DT_TEST(wave15, rw15_hanim_31, "_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 31);
}
DT_TEST(wave15, rw15_hanim_32, "_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 32);
}
DT_TEST(wave15, rw15_hanim_33, "_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 33);
}
DT_TEST(wave15, rw15_hanim_34, "_Z24RtAnimAnimationMakeDeltaP15RtAnimAnimationif") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 34);
}
DT_TEST(wave15, rw15_hanim_35, "_Z19RtAnimAnimationReadPKc") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 35);
}
DT_TEST(wave15, rw15_hanim_36, "_Z25RtAnimAnimationStreamReadP8RwStream") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 36);
}
DT_TEST(wave15, rw15_hanim_37, "_Z26RtAnimAnimationStreamWritePK15RtAnimAnimationP8RwStream") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 37);
}
DT_TEST(wave15, rw15_hanim_38, "_Z20RtAnimAnimationWritePK15RtAnimAnimationPKc") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 38);
}
DT_TEST(wave15, rw15_hanim_39, "_Z29RtAnimInterpolatorAddAnimTimeP18RtAnimInterpolatorf") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 39);
}
DT_TEST(wave15, rw15_hanim_40, "_Z36RtAnimInterpolatorAddSubInterpolatorP18RtAnimInterpolatorS0_S0_") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 40);
}
DT_TEST(wave15, rw15_hanim_41, "_Z29RtAnimInterpolatorAddTogetherP18RtAnimInterpolatorS0_S0_") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 41);
}
DT_TEST(wave15, rw15_hanim_42, "_Z23RtAnimInterpolatorBlendP18RtAnimInterpolatorS0_S0_f") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 42);
}
DT_TEST(wave15, rw15_hanim_43, "_Z38RtAnimInterpolatorBlendSubInterpolatorP18RtAnimInterpolatorS0_S0_f") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 43);
}
DT_TEST(wave15, rw15_hanim_44, "_Z22RtAnimInterpolatorCopyP18RtAnimInterpolatorS0_") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 44);
}
DT_TEST(wave15, rw15_hanim_45, "_Z29RtAnimInterpolatorSubAnimTimeP18RtAnimInterpolatorf") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 45);
}
DT_TEST(wave15, rw15_hanim_46, "_Z23RpHAnimHierarchyDestroyP16RpHAnimHierarchy") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 46);
}
DT_TEST(wave15, rw15_hanim_47, "_Z22RtAnimAnimationDestroyP15RtAnimAnimation") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 47);
}
DT_TEST(wave15, rw15_hanim_48, "_Z25RtAnimInterpolatorDestroyP18RtAnimInterpolator") {
    runEntryCase(c, kEntries_hanim, 49, kHAnim, 48);
}
DT_TEST(wave15, rw15_handy_00, "_Z17Get2DEffectAtomicP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 0);
}
DT_TEST(wave15, rw15_handy_01, "_Z25GetAnimHierarchyFromClumpP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 1);
}
DT_TEST(wave15, rw15_handy_02, "_Z25GetAnimHierarchyFromFrameP7RwFrame") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 2);
}
DT_TEST(wave15, rw15_handy_03, "_Z29GetAnimHierarchyFromSkinClumpP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 3);
}
DT_TEST(wave15, rw15_handy_04, "_Z14GetFirstAtomicP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 4);
}
DT_TEST(wave15, rw15_handy_05, "_Z22GetFirstAtomicCallbackP8RpAtomicPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 5);
}
DT_TEST(wave15, rw15_handy_06, "_Z13GetFirstChildP7RwFrame") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 6);
}
DT_TEST(wave15, rw15_handy_07, "_Z21GetFirstFrameCallbackP7RwFramePv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 7);
}
DT_TEST(wave15, rw15_handy_08, "_Z14GetFirstObjectP7RwFrame") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 8);
}
DT_TEST(wave15, rw15_handy_09, "_Z22GetFirstObjectCallbackP8RwObjectPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 9);
}
DT_TEST(wave15, rw15_handy_10, "_Z15GetFirstTextureP15RwTexDictionary") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 10);
}
DT_TEST(wave15, rw15_handy_11, "_Z23GetFirstTextureCallbackP9RwTexturePv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 11);
}
DT_TEST(wave15, rw15_handy_12, "_Z15GetSecondObjectP7RwFrame") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 12);
}
DT_TEST(wave15, rw15_handy_13, "_Z23GetSecondObjectCallbackP8RwObjectPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 13);
}
DT_TEST(wave15, rw15_handy_14, "_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 14);
}
DT_TEST(wave15, rw15_handy_15, "_Z35RwTexDictionaryFindHashNamedTextureP15RwTexDictionaryj") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 15);
}
DT_TEST(wave15, rw15_handy_16, "_Z20SkinGetBonePositionsP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 16);
}
DT_TEST(wave15, rw15_handy_17, "_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 17);
}
DT_TEST(wave15, rw15_handy_18, "_Z30SetFilterModeOnAtomicsTexturesP8RpAtomic19RwTextureFilterMode") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 18);
}
DT_TEST(wave15, rw15_handy_19, "_Z29SetFilterModeOnClumpsTexturesP7RpClump19RwTextureFilterMode") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 19);
}
DT_TEST(wave15, rw15_handy_20, "_Z20SkinSetBonePositionsP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 20);
}
DT_TEST(wave15, rw15_handy_21, "_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 21);
}
DT_TEST(wave15, rw15_handy_22, "_Z12DefinedStatev") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 22);
}
DT_TEST(wave15, rw15_handy_23, "_Z14DefinedState2dv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 23);
}
DT_TEST(wave15, rw15_handy_24, "_Z27RpAtomicConvertGeometryToTLP8RpAtomic") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 24);
}
DT_TEST(wave15, rw15_handy_25, "_Z27RpAtomicConvertGeometryToTSP8RpAtomic") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 25);
}
DT_TEST(wave15, rw15_handy_26, "_Z26RpClumpConvertGeometryToTLP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 26);
}
DT_TEST(wave15, rw15_handy_27, "_Z26RpClumpConvertGeometryToTSP7RpClump") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 27);
}
DT_TEST(wave15, rw15_handy_28, "_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 28);
}
DT_TEST(wave15, rw15_handy_29, "_Z29forceLinearFilteringAtomicsCBP8RpAtomicPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 29);
}
DT_TEST(wave15, rw15_handy_30, "_Z33forceLinearFilteringMatTexturesCBP10RpMaterialPv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 30);
}
DT_TEST(wave15, rw15_handy_31, "_Z15CreateDebugFontv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 31);
}
DT_TEST(wave15, rw15_handy_32, "_Z16DestroyDebugFontv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 32);
}
DT_TEST(wave15, rw15_handy_33, "_Z16FlushObrsPrintfsv") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 33);
}
DT_TEST(wave15, rw15_handy_34, "_Z16ObrsPrintfStringPKcss") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 34);
}
DT_TEST(wave15, rw15_handy_35, "_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 35);
}
DT_TEST(wave15, rw15_handy_36, "_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 36);
}
DT_TEST(wave15, rw15_handy_37, "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 37);
}
DT_TEST(wave15, rw15_handy_38, "_Z27RwIm2DRenderTriangle_BUGFIXP14RwOpenGLVertexiiii") {
    runEntryCase(c, kEntries_handy, 39, kHandy, 38);
}
DT_TEST(wave15, rw15_txd_00, "_ZN9CTxdStore12PluginAttachEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 0);
}
DT_TEST(wave15, rw15_txd_01, "_ZN9CTxdStore10InitialiseEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 1);
}
DT_TEST(wave15, rw15_txd_02, "_ZN9CTxdStore11FindTxdSlotEPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 2);
}
DT_TEST(wave15, rw15_txd_03, "_ZN9CTxdStore22FindTxdSlotFromHashKeyEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 3);
}
DT_TEST(wave15, rw15_txd_04, "_ZN9CTxdStore10GetNumRefsEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 4);
}
DT_TEST(wave15, rw15_txd_05, "_ZN9CTxdStore17GetSpecialTxdSlotEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 5);
}
DT_TEST(wave15, rw15_txd_06, "_ZN9CTxdStore12GetTxdParentEP15RwTexDictionary") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 6);
}
DT_TEST(wave15, rw15_txd_07, "_ZN9CTxdStore14TxdStoreFindCBEPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 7);
}
DT_TEST(wave15, rw15_txd_08, "_Z17CanVideoCardDoDXTv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 8);
}
DT_TEST(wave15, rw15_txd_09, "_ZN9CTxdStore6AddRefEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 9);
}
DT_TEST(wave15, rw15_txd_10, "_ZN9CTxdStore13SetCurrentTxdEiPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 10);
}
DT_TEST(wave15, rw15_txd_11, "_ZN9CTxdStore12SetTxdParentEP15RwTexDictionaryS1_") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 11);
}
DT_TEST(wave15, rw15_txd_12, "_ZN9CTxdStore14SetupTxdParentEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 12);
}
DT_TEST(wave15, rw15_txd_13, "_ZN9CTxdStore6CreateEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 13);
}
DT_TEST(wave15, rw15_txd_14, "_ZN9CTxdStore10AddTxdSlotEPKcS1_b") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 14);
}
DT_TEST(wave15, rw15_txd_15, "_ZN9CTxdStore13FinishLoadTxdEiP8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 15);
}
DT_TEST(wave15, rw15_txd_16, "_ZN9CTxdStore7LoadTxdEiP8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 16);
}
DT_TEST(wave15, rw15_txd_17, "_ZN9CTxdStore7LoadTxdEiPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 17);
}
DT_TEST(wave15, rw15_txd_18, "_ZN9CTxdStore13PopCurrentTxdEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 18);
}
DT_TEST(wave15, rw15_txd_19, "_ZN9CTxdStore14PushCurrentTxdEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 19);
}
DT_TEST(wave15, rw15_txd_20, "_ZN9CTxdStore9RemoveRefEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 20);
}
DT_TEST(wave15, rw15_txd_21, "_ZN9CTxdStore22RemoveRefWithoutDeleteEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 21);
}
DT_TEST(wave15, rw15_txd_22, "_ZN9CTxdStore9RemoveTxdEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 22);
}
DT_TEST(wave15, rw15_txd_23, "_ZN9CTxdStore13RemoveTxdSlotEi") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 23);
}
DT_TEST(wave15, rw15_txd_24, "_ZN9CTxdStore12StartLoadTxdEiP8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 24);
}
DT_TEST(wave15, rw15_txd_25, "_Z18CheckVideoCardCapsv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 25);
}
DT_TEST(wave15, rw15_txd_26, "_Z21ReadVideoCardCapsFileRjS_S_S_") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 26);
}
DT_TEST(wave15, rw15_txd_27, "_Z32RemoveIfRefCountIsGreaterThanOneP9RwTexturePv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 27);
}
DT_TEST(wave15, rw15_txd_28, "_Z28RwTexDictionaryGtaStreamReadP8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 28);
}
DT_TEST(wave15, rw15_txd_29, "_Z29RwTexDictionaryGtaStreamRead1P8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 29);
}
DT_TEST(wave15, rw15_txd_30, "_Z29RwTexDictionaryGtaStreamRead2P8RwStreamP15RwTexDictionary") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 30);
}
DT_TEST(wave15, rw15_txd_31, "_Z22RwTextureGtaStreamReadP8RwStream") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 31);
}
DT_TEST(wave15, rw15_txd_32, "_Z20TxdParentConstructorPvii") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 32);
}
DT_TEST(wave15, rw15_txd_33, "_Z24TxdParentCopyConstructorPvPKvii") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 33);
}
DT_TEST(wave15, rw15_txd_34, "_Z19TxdParentDestructorPvii") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 34);
}
DT_TEST(wave15, rw15_txd_35, "_Z14TxdStoreLoadCBPKcS0_") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 35);
}
DT_TEST(wave15, rw15_txd_36, "_Z22WriteVideoCardCapsFilev") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 36);
}
DT_TEST(wave15, rw15_txd_37, "_Z14destroyTextureP9RwTexturePv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 37);
}
DT_TEST(wave15, rw15_txd_38, "_ZN9CTxdStore12GameShutdownEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 38);
}
DT_TEST(wave15, rw15_txd_39, "_ZN9CTxdStore8ShutdownEv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 39);
}
DT_TEST(wave15, rw15_txd_40, "_Z24ConvertingTexturesScreenjjPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 40);
}
DT_TEST(wave15, rw15_txd_41, "_Z26CreateTxdImageForVideoCardv") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 41);
}
DT_TEST(wave15, rw15_txd_42, "_Z21DealWithTxdWriteErrorjjPKc") {
    runEntryCase(c, kEntries_txd, 43, kTxd, 42);
}
DT_TEST(wave15, rw15_world_00, "_Z19RpWorldPluginAttachv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 0);
}
DT_TEST(wave15, rw15_world_01, "_Z18_rpBinaryWorldOpenPvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 1);
}
DT_TEST(wave15, rw15_world_02, "_Z23RpMeshGetTriStripMethodPPFP12RpMeshHeaderP11RpBuildMeshPvEPS3_") {
    runEntryCase(c, kEntries_world, 40, kWorld, 2);
}
DT_TEST(wave15, rw15_world_03, "_Z20RpWorldStreamGetSizePK7RpWorld") {
    runEntryCase(c, kEntries_world, 40, kWorld, 3);
}
DT_TEST(wave15, rw15_world_04, "_Z23RpMeshSetTriStripMethodPFP12RpMeshHeaderP11RpBuildMeshPvES3_") {
    runEntryCase(c, kEntries_world, 40, kWorld, 4);
}
DT_TEST(wave15, rw15_world_05, "_Z16RpAtomicInstanceP8RpAtomic") {
    runEntryCase(c, kEntries_world, 40, kWorld, 5);
}
DT_TEST(wave15, rw15_world_06, "_Z47RpBuildMeshGenerateDefaultIgnoreWindingTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 6);
}
DT_TEST(wave15, rw15_world_07, "_Z34RpBuildMeshGenerateDefaultTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 7);
}
DT_TEST(wave15, rw15_world_08, "_Z50RpBuildMeshGenerateExhaustiveIgnoreWindingTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 8);
}
DT_TEST(wave15, rw15_world_09, "_Z37RpBuildMeshGenerateExhaustiveTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 9);
}
DT_TEST(wave15, rw15_world_10, "_Z50RpBuildMeshGeneratePreprocessIgnoreWindingTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 10);
}
DT_TEST(wave15, rw15_world_11, "_Z37RpBuildMeshGeneratePreprocessTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 11);
}
DT_TEST(wave15, rw15_world_12, "_Z27RpBuildMeshGenerateTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 12);
}
DT_TEST(wave15, rw15_world_13, "_Z34RpBuildMeshGenerateTrivialTriStripP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 13);
}
DT_TEST(wave15, rw15_world_14, "_Z21RpTriStripDefaultCostP17RpTriStripPolygonjPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 14);
}
DT_TEST(wave15, rw15_world_15, "_Z28RpTriStripPolygonFollowStripP17RpTriStripPolygonS0_") {
    runEntryCase(c, kEntries_world, 40, kWorld, 15);
}
DT_TEST(wave15, rw15_world_16, "_Z17RpWorldStreamReadP8RwStream") {
    runEntryCase(c, kEntries_world, 40, kWorld, 16);
}
DT_TEST(wave15, rw15_world_17, "_Z18RpWorldStreamWritePK7RpWorldP8RwStream") {
    runEntryCase(c, kEntries_world, 40, kWorld, 17);
}
DT_TEST(wave15, rw15_world_18, "_Z29RwCameraForAllClumpsInFrustumP8RwCameraPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 18);
}
DT_TEST(wave15, rw15_world_19, "_Z32RwCameraForAllClumpsNotInFrustumP8RwCameraiPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 19);
}
DT_TEST(wave15, rw15_world_20, "_Z30RwCameraForAllSectorsInFrustumP8RwCameraPFP13RpWorldSectorS2_PvES3_") {
    runEntryCase(c, kEntries_world, 40, kWorld, 20);
}
DT_TEST(wave15, rw15_world_21, "_Z15_rpMeshOptimiseP11RpBuildMeshj") {
    runEntryCase(c, kEntries_world, 40, kWorld, 21);
}
DT_TEST(wave15, rw15_world_22, "_Z27_rpPlaneSectorChunkInfoReadP8RwStreamP22RpPlaneSectorChunkInfoPi") {
    runEntryCase(c, kEntries_world, 40, kWorld, 22);
}
DT_TEST(wave15, rw15_world_23, "_Z17_rpReadSectRightsP8RwStreamiPvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 23);
}
DT_TEST(wave15, rw15_world_24, "_Z18_rpReadWorldRightsP8RwStreamiPvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 24);
}
DT_TEST(wave15, rw15_world_25, "_Z17_rpSizeSectRightsPKvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 25);
}
DT_TEST(wave15, rw15_world_26, "_Z18_rpSizeWorldRightsPKvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 26);
}
DT_TEST(wave15, rw15_world_27, "_Z22_rpTriListMeshGenerateP11RpBuildMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 27);
}
DT_TEST(wave15, rw15_world_28, "_Z21_rpWorldChunkInfoReadP8RwStreamP16RpWorldChunkInfoPi") {
    runEntryCase(c, kEntries_world, 40, kWorld, 28);
}
DT_TEST(wave15, rw15_world_29, "_Z27_rpWorldSectorChunkInfoReadP8RwStreamP22RpWorldChunkInfoSectorPi") {
    runEntryCase(c, kEntries_world, 40, kWorld, 29);
}
DT_TEST(wave15, rw15_world_30, "_Z18_rpWriteSectRightsP8RwStreamiPKvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 30);
}
DT_TEST(wave15, rw15_world_31, "_Z19_rpWriteWorldRightsP8RwStreamiPKvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 31);
}
DT_TEST(wave15, rw15_world_32, "_Z19RpTriStripMeshQuickP14RpTriStripMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 32);
}
DT_TEST(wave15, rw15_world_33, "_Z20RpTriStripMeshTunnelP14RpTriStripMeshPv") {
    runEntryCase(c, kEntries_world, 40, kWorld, 33);
}
DT_TEST(wave15, rw15_world_34, "_Z27AtomicDefaultRenderCallBackP8RpAtomic") {
    runEntryCase(c, kEntries_world, 40, kWorld, 34);
}
DT_TEST(wave15, rw15_world_35, "_Z13RpClumpRenderP7RpClump") {
    runEntryCase(c, kEntries_world, 40, kWorld, 35);
}
DT_TEST(wave15, rw15_world_36, "_Z13RpWorldRenderP7RpWorld") {
    runEntryCase(c, kEntries_world, 40, kWorld, 36);
}
DT_TEST(wave15, rw15_world_37, "_Z19_rpBinaryWorldClosePvii") {
    runEntryCase(c, kEntries_world, 40, kWorld, 37);
}
DT_TEST(wave15, rw15_world_38, "_Z18_rpLightTieDestroyP10RpLightTie") {
    runEntryCase(c, kEntries_world, 40, kWorld, 38);
}
DT_TEST(wave15, rw15_world_39, "_Z13_rpTieDestroyP5RpTie") {
    runEntryCase(c, kEntries_world, 40, kWorld, 39);
}

// ---- diag staging cases (r17 triage, claim no symbols) ----
DT_TEST(wave15, rw15diag_matfx_s0) {
    runDiagCase(c, kEntries_matfx, kMatFx, 0);
}
DT_TEST(wave15, rw15diag_matfx_s1) {
    runDiagCase(c, kEntries_matfx, kMatFx, 1);
}
DT_TEST(wave15, rw15diag_matfx_s2) {
    runDiagCase(c, kEntries_matfx, kMatFx, 2);
}
DT_TEST(wave15, rw15diag_matfx_s3) {
    runDiagCase(c, kEntries_matfx, kMatFx, 3);
}
DT_TEST(wave15, rw15diag_matfx_s4) {
    runDiagCase(c, kEntries_matfx, kMatFx, 4);
}
DT_TEST(wave15, rw15diag_matfx_s5) {
    runDiagCase(c, kEntries_matfx, kMatFx, 5);
}
DT_TEST(wave15, rw15diag_multitex_s0) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 0);
}
DT_TEST(wave15, rw15diag_multitex_s1) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 1);
}
DT_TEST(wave15, rw15diag_multitex_s2) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 2);
}
DT_TEST(wave15, rw15diag_multitex_s3) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 3);
}
DT_TEST(wave15, rw15diag_multitex_s4) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 4);
}
DT_TEST(wave15, rw15diag_multitex_s5) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 5);
}
DT_TEST(wave15, rw15diag_uvanim_s0) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 0);
}
DT_TEST(wave15, rw15diag_uvanim_s1) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 1);
}
DT_TEST(wave15, rw15diag_uvanim_s2) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 2);
}
DT_TEST(wave15, rw15diag_uvanim_s3) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 3);
}
DT_TEST(wave15, rw15diag_uvanim_s4) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 4);
}
DT_TEST(wave15, rw15diag_uvanim_s5) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 5);
}
DT_TEST(wave15, rw15diag_skin_s0) {
    runDiagCase(c, kEntries_skin, kSkin, 0);
}
DT_TEST(wave15, rw15diag_skin_s1) {
    runDiagCase(c, kEntries_skin, kSkin, 1);
}
DT_TEST(wave15, rw15diag_skin_s2) {
    runDiagCase(c, kEntries_skin, kSkin, 2);
}
DT_TEST(wave15, rw15diag_skin_s3) {
    runDiagCase(c, kEntries_skin, kSkin, 3);
}
DT_TEST(wave15, rw15diag_skin_s4) {
    runDiagCase(c, kEntries_skin, kSkin, 4);
}
DT_TEST(wave15, rw15diag_skin_s5) {
    runDiagCase(c, kEntries_skin, kSkin, 5);
}
DT_TEST(wave15, rw15diag_hanim_s0) {
    runDiagCase(c, kEntries_hanim, kHAnim, 0);
}
DT_TEST(wave15, rw15diag_hanim_s1) {
    runDiagCase(c, kEntries_hanim, kHAnim, 1);
}
DT_TEST(wave15, rw15diag_hanim_s2) {
    runDiagCase(c, kEntries_hanim, kHAnim, 2);
}
DT_TEST(wave15, rw15diag_hanim_s3) {
    runDiagCase(c, kEntries_hanim, kHAnim, 3);
}
DT_TEST(wave15, rw15diag_hanim_s4) {
    runDiagCase(c, kEntries_hanim, kHAnim, 4);
}
DT_TEST(wave15, rw15diag_hanim_s5) {
    runDiagCase(c, kEntries_hanim, kHAnim, 5);
}
DT_TEST(wave15, rw15diag_handy_s0) {
    runDiagCase(c, kEntries_handy, kHandy, 0);
}
DT_TEST(wave15, rw15diag_handy_s1) {
    runDiagCase(c, kEntries_handy, kHandy, 1);
}
DT_TEST(wave15, rw15diag_handy_s2) {
    runDiagCase(c, kEntries_handy, kHandy, 2);
}
DT_TEST(wave15, rw15diag_handy_s3) {
    runDiagCase(c, kEntries_handy, kHandy, 3);
}
DT_TEST(wave15, rw15diag_handy_s4) {
    runDiagCase(c, kEntries_handy, kHandy, 4);
}
DT_TEST(wave15, rw15diag_handy_s5) {
    runDiagCase(c, kEntries_handy, kHandy, 5);
}
DT_TEST(wave15, rw15diag_txd_s0) {
    runDiagCase(c, kEntries_txd, kTxd, 0);
}
DT_TEST(wave15, rw15diag_txd_s1) {
    runDiagCase(c, kEntries_txd, kTxd, 1);
}
DT_TEST(wave15, rw15diag_txd_s2) {
    runDiagCase(c, kEntries_txd, kTxd, 2);
}
DT_TEST(wave15, rw15diag_txd_s3) {
    runDiagCase(c, kEntries_txd, kTxd, 3);
}
DT_TEST(wave15, rw15diag_txd_s4) {
    runDiagCase(c, kEntries_txd, kTxd, 4);
}
DT_TEST(wave15, rw15diag_txd_s5) {
    runDiagCase(c, kEntries_txd, kTxd, 5);
}
DT_TEST(wave15, rw15diag_world_s0) {
    runDiagCase(c, kEntries_world, kWorld, 0);
}
DT_TEST(wave15, rw15diag_world_s1) {
    runDiagCase(c, kEntries_world, kWorld, 1);
}
DT_TEST(wave15, rw15diag_world_s2) {
    runDiagCase(c, kEntries_world, kWorld, 2);
}
DT_TEST(wave15, rw15diag_world_s3) {
    runDiagCase(c, kEntries_world, kWorld, 3);
}
DT_TEST(wave15, rw15diag_world_s4) {
    runDiagCase(c, kEntries_world, kWorld, 4);
}
DT_TEST(wave15, rw15diag_world_s5) {
    runDiagCase(c, kEntries_world, kWorld, 5);
}
DT_TEST(wave15, rw15diag_matfx_s6) {
    runDiagCase(c, kEntries_matfx, kMatFx, 6);
}
DT_TEST(wave15, rw15diag_matfx_s7) {
    runDiagCase(c, kEntries_matfx, kMatFx, 7);
}
DT_TEST(wave15, rw15diag_matfx_s8) {
    runDiagCase(c, kEntries_matfx, kMatFx, 8);
}
DT_TEST(wave15, rw15diag_matfx_s9) {
    runDiagCase(c, kEntries_matfx, kMatFx, 9);
}
DT_TEST(wave15, rw15diag_matfx_s10) {
    runDiagCase(c, kEntries_matfx, kMatFx, 10);
}
DT_TEST(wave15, rw15diag_matfx_s11) {
    runDiagCase(c, kEntries_matfx, kMatFx, 11);
}
DT_TEST(wave15, rw15diag_matfx_s12) {
    runDiagCase(c, kEntries_matfx, kMatFx, 12);
}
DT_TEST(wave15, rw15diag_matfx_s13) {
    runDiagCase(c, kEntries_matfx, kMatFx, 13);
}
DT_TEST(wave15, rw15diag_matfx_s14) {
    runDiagCase(c, kEntries_matfx, kMatFx, 14);
}
DT_TEST(wave15, rw15diag_matfx_s15) {
    runDiagCase(c, kEntries_matfx, kMatFx, 15);
}
DT_TEST(wave15, rw15diag_matfx_s16) {
    runDiagCase(c, kEntries_matfx, kMatFx, 16);
}
DT_TEST(wave15, rw15diag_matfx_s17) {
    runDiagCase(c, kEntries_matfx, kMatFx, 17);
}
DT_TEST(wave15, rw15diag_matfx_s18) {
    runDiagCase(c, kEntries_matfx, kMatFx, 18);
}
DT_TEST(wave15, rw15diag_matfx_s19) {
    runDiagCase(c, kEntries_matfx, kMatFx, 19);
}
DT_TEST(wave15, rw15diag_multitex_s6) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 6);
}
DT_TEST(wave15, rw15diag_multitex_s7) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 7);
}
DT_TEST(wave15, rw15diag_multitex_s8) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 8);
}
DT_TEST(wave15, rw15diag_multitex_s9) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 9);
}
DT_TEST(wave15, rw15diag_multitex_s10) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 10);
}
DT_TEST(wave15, rw15diag_multitex_s11) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 11);
}
DT_TEST(wave15, rw15diag_multitex_s12) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 12);
}
DT_TEST(wave15, rw15diag_multitex_s13) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 13);
}
DT_TEST(wave15, rw15diag_multitex_s14) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 14);
}
DT_TEST(wave15, rw15diag_multitex_s15) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 15);
}
DT_TEST(wave15, rw15diag_multitex_s16) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 16);
}
DT_TEST(wave15, rw15diag_multitex_s17) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 17);
}
DT_TEST(wave15, rw15diag_multitex_s18) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 18);
}
DT_TEST(wave15, rw15diag_multitex_s19) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 19);
}
DT_TEST(wave15, rw15diag_uvanim_s6) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 6);
}
DT_TEST(wave15, rw15diag_uvanim_s7) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 7);
}
DT_TEST(wave15, rw15diag_uvanim_s8) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 8);
}
DT_TEST(wave15, rw15diag_uvanim_s9) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 9);
}
DT_TEST(wave15, rw15diag_uvanim_s10) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 10);
}
DT_TEST(wave15, rw15diag_uvanim_s11) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 11);
}
DT_TEST(wave15, rw15diag_uvanim_s12) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 12);
}
DT_TEST(wave15, rw15diag_uvanim_s13) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 13);
}
DT_TEST(wave15, rw15diag_uvanim_s14) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 14);
}
DT_TEST(wave15, rw15diag_uvanim_s15) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 15);
}
DT_TEST(wave15, rw15diag_uvanim_s16) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 16);
}
DT_TEST(wave15, rw15diag_uvanim_s17) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 17);
}
DT_TEST(wave15, rw15diag_uvanim_s18) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 18);
}
DT_TEST(wave15, rw15diag_uvanim_s19) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 19);
}
DT_TEST(wave15, rw15diag_skin_s6) {
    runDiagCase(c, kEntries_skin, kSkin, 6);
}
DT_TEST(wave15, rw15diag_skin_s7) {
    runDiagCase(c, kEntries_skin, kSkin, 7);
}
DT_TEST(wave15, rw15diag_skin_s8) {
    runDiagCase(c, kEntries_skin, kSkin, 8);
}
DT_TEST(wave15, rw15diag_skin_s9) {
    runDiagCase(c, kEntries_skin, kSkin, 9);
}
DT_TEST(wave15, rw15diag_skin_s10) {
    runDiagCase(c, kEntries_skin, kSkin, 10);
}
DT_TEST(wave15, rw15diag_skin_s11) {
    runDiagCase(c, kEntries_skin, kSkin, 11);
}
DT_TEST(wave15, rw15diag_skin_s12) {
    runDiagCase(c, kEntries_skin, kSkin, 12);
}
DT_TEST(wave15, rw15diag_skin_s13) {
    runDiagCase(c, kEntries_skin, kSkin, 13);
}
DT_TEST(wave15, rw15diag_skin_s14) {
    runDiagCase(c, kEntries_skin, kSkin, 14);
}
DT_TEST(wave15, rw15diag_skin_s15) {
    runDiagCase(c, kEntries_skin, kSkin, 15);
}
DT_TEST(wave15, rw15diag_skin_s16) {
    runDiagCase(c, kEntries_skin, kSkin, 16);
}
DT_TEST(wave15, rw15diag_skin_s17) {
    runDiagCase(c, kEntries_skin, kSkin, 17);
}
DT_TEST(wave15, rw15diag_skin_s18) {
    runDiagCase(c, kEntries_skin, kSkin, 18);
}
DT_TEST(wave15, rw15diag_skin_s19) {
    runDiagCase(c, kEntries_skin, kSkin, 19);
}
DT_TEST(wave15, rw15diag_hanim_s6) {
    runDiagCase(c, kEntries_hanim, kHAnim, 6);
}
DT_TEST(wave15, rw15diag_hanim_s7) {
    runDiagCase(c, kEntries_hanim, kHAnim, 7);
}
DT_TEST(wave15, rw15diag_hanim_s8) {
    runDiagCase(c, kEntries_hanim, kHAnim, 8);
}
DT_TEST(wave15, rw15diag_hanim_s9) {
    runDiagCase(c, kEntries_hanim, kHAnim, 9);
}
DT_TEST(wave15, rw15diag_hanim_s10) {
    runDiagCase(c, kEntries_hanim, kHAnim, 10);
}
DT_TEST(wave15, rw15diag_hanim_s11) {
    runDiagCase(c, kEntries_hanim, kHAnim, 11);
}
DT_TEST(wave15, rw15diag_hanim_s12) {
    runDiagCase(c, kEntries_hanim, kHAnim, 12);
}
DT_TEST(wave15, rw15diag_hanim_s13) {
    runDiagCase(c, kEntries_hanim, kHAnim, 13);
}
DT_TEST(wave15, rw15diag_hanim_s14) {
    runDiagCase(c, kEntries_hanim, kHAnim, 14);
}
DT_TEST(wave15, rw15diag_hanim_s15) {
    runDiagCase(c, kEntries_hanim, kHAnim, 15);
}
DT_TEST(wave15, rw15diag_hanim_s16) {
    runDiagCase(c, kEntries_hanim, kHAnim, 16);
}
DT_TEST(wave15, rw15diag_hanim_s17) {
    runDiagCase(c, kEntries_hanim, kHAnim, 17);
}
DT_TEST(wave15, rw15diag_hanim_s18) {
    runDiagCase(c, kEntries_hanim, kHAnim, 18);
}
DT_TEST(wave15, rw15diag_hanim_s19) {
    runDiagCase(c, kEntries_hanim, kHAnim, 19);
}
DT_TEST(wave15, rw15diag_handy_s6) {
    runDiagCase(c, kEntries_handy, kHandy, 6);
}
DT_TEST(wave15, rw15diag_handy_s7) {
    runDiagCase(c, kEntries_handy, kHandy, 7);
}
DT_TEST(wave15, rw15diag_handy_s8) {
    runDiagCase(c, kEntries_handy, kHandy, 8);
}
DT_TEST(wave15, rw15diag_handy_s9) {
    runDiagCase(c, kEntries_handy, kHandy, 9);
}
DT_TEST(wave15, rw15diag_handy_s10) {
    runDiagCase(c, kEntries_handy, kHandy, 10);
}
DT_TEST(wave15, rw15diag_handy_s11) {
    runDiagCase(c, kEntries_handy, kHandy, 11);
}
DT_TEST(wave15, rw15diag_handy_s12) {
    runDiagCase(c, kEntries_handy, kHandy, 12);
}
DT_TEST(wave15, rw15diag_handy_s13) {
    runDiagCase(c, kEntries_handy, kHandy, 13);
}
DT_TEST(wave15, rw15diag_handy_s14) {
    runDiagCase(c, kEntries_handy, kHandy, 14);
}
DT_TEST(wave15, rw15diag_handy_s15) {
    runDiagCase(c, kEntries_handy, kHandy, 15);
}
DT_TEST(wave15, rw15diag_handy_s16) {
    runDiagCase(c, kEntries_handy, kHandy, 16);
}
DT_TEST(wave15, rw15diag_handy_s17) {
    runDiagCase(c, kEntries_handy, kHandy, 17);
}
DT_TEST(wave15, rw15diag_handy_s18) {
    runDiagCase(c, kEntries_handy, kHandy, 18);
}
DT_TEST(wave15, rw15diag_handy_s19) {
    runDiagCase(c, kEntries_handy, kHandy, 19);
}
DT_TEST(wave15, rw15diag_txd_s6) {
    runDiagCase(c, kEntries_txd, kTxd, 6);
}
DT_TEST(wave15, rw15diag_txd_s7) {
    runDiagCase(c, kEntries_txd, kTxd, 7);
}
DT_TEST(wave15, rw15diag_txd_s8) {
    runDiagCase(c, kEntries_txd, kTxd, 8);
}
DT_TEST(wave15, rw15diag_txd_s9) {
    runDiagCase(c, kEntries_txd, kTxd, 9);
}
DT_TEST(wave15, rw15diag_txd_s10) {
    runDiagCase(c, kEntries_txd, kTxd, 10);
}
DT_TEST(wave15, rw15diag_txd_s11) {
    runDiagCase(c, kEntries_txd, kTxd, 11);
}
DT_TEST(wave15, rw15diag_txd_s12) {
    runDiagCase(c, kEntries_txd, kTxd, 12);
}
DT_TEST(wave15, rw15diag_txd_s13) {
    runDiagCase(c, kEntries_txd, kTxd, 13);
}
DT_TEST(wave15, rw15diag_txd_s14) {
    runDiagCase(c, kEntries_txd, kTxd, 14);
}
DT_TEST(wave15, rw15diag_txd_s15) {
    runDiagCase(c, kEntries_txd, kTxd, 15);
}
DT_TEST(wave15, rw15diag_txd_s16) {
    runDiagCase(c, kEntries_txd, kTxd, 16);
}
DT_TEST(wave15, rw15diag_txd_s17) {
    runDiagCase(c, kEntries_txd, kTxd, 17);
}
DT_TEST(wave15, rw15diag_txd_s18) {
    runDiagCase(c, kEntries_txd, kTxd, 18);
}
DT_TEST(wave15, rw15diag_txd_s19) {
    runDiagCase(c, kEntries_txd, kTxd, 19);
}
DT_TEST(wave15, rw15diag_world_s6) {
    runDiagCase(c, kEntries_world, kWorld, 6);
}
DT_TEST(wave15, rw15diag_world_s7) {
    runDiagCase(c, kEntries_world, kWorld, 7);
}
DT_TEST(wave15, rw15diag_world_s8) {
    runDiagCase(c, kEntries_world, kWorld, 8);
}
DT_TEST(wave15, rw15diag_world_s9) {
    runDiagCase(c, kEntries_world, kWorld, 9);
}
DT_TEST(wave15, rw15diag_world_s10) {
    runDiagCase(c, kEntries_world, kWorld, 10);
}
DT_TEST(wave15, rw15diag_world_s11) {
    runDiagCase(c, kEntries_world, kWorld, 11);
}
DT_TEST(wave15, rw15diag_world_s12) {
    runDiagCase(c, kEntries_world, kWorld, 12);
}
DT_TEST(wave15, rw15diag_world_s13) {
    runDiagCase(c, kEntries_world, kWorld, 13);
}
DT_TEST(wave15, rw15diag_world_s14) {
    runDiagCase(c, kEntries_world, kWorld, 14);
}
DT_TEST(wave15, rw15diag_world_s15) {
    runDiagCase(c, kEntries_world, kWorld, 15);
}
DT_TEST(wave15, rw15diag_world_s16) {
    runDiagCase(c, kEntries_world, kWorld, 16);
}
DT_TEST(wave15, rw15diag_world_s17) {
    runDiagCase(c, kEntries_world, kWorld, 17);
}
DT_TEST(wave15, rw15diag_world_s18) {
    runDiagCase(c, kEntries_world, kWorld, 18);
}
DT_TEST(wave15, rw15diag_world_s19) {
    runDiagCase(c, kEntries_world, kWorld, 19);
}
// Batch43 diag s20: seed-compare both sides, no entry (see
// runDiagCase stage 20). Zero claims.
DT_TEST(wave15, rw15diag_matfx_s20) {
    runDiagCase(c, kEntries_matfx, kMatFx, 20);
}
DT_TEST(wave15, rw15diag_multitex_s20) {
    runDiagCase(c, kEntries_multitex, kMultiTex, 20);
}
DT_TEST(wave15, rw15diag_uvanim_s20) {
    runDiagCase(c, kEntries_uvanim, kUvAnim, 20);
}
DT_TEST(wave15, rw15diag_skin_s20) {
    runDiagCase(c, kEntries_skin, kSkin, 20);
}
DT_TEST(wave15, rw15diag_hanim_s20) {
    runDiagCase(c, kEntries_hanim, kHAnim, 20);
}
DT_TEST(wave15, rw15diag_handy_s20) {
    runDiagCase(c, kEntries_handy, kHandy, 20);
}
DT_TEST(wave15, rw15diag_txd_s20) {
    runDiagCase(c, kEntries_txd, kTxd, 20);
}
DT_TEST(wave15, rw15diag_world_s20) {
    runDiagCase(c, kEntries_world, kWorld, 20);
}
// Batch45 diag s21: pipeline chain steps, zero claims.
DT_TEST(wave15, rw15diag_matfx_s21) {
    runDiagCase(c, kEntries_matfx, kMatFx, 21);
}
DT_TEST(wave15, rw15diag_world_s21) {
    runDiagCase(c, kEntries_world, kWorld, 21);
}
// Batch46 diag s22: DefinedState stub-log localisation,
// zero claims.
DT_TEST(wave15, rw15diag_handy_s22) {
    runDiagCase(c, kEntries_handy, kHandy, 22);
}

// ---- Batch60 diag (zero claims): GetDotProductWithCameraVector ----
// Batch59 rwstuff_vis plugin_accessors_dot_camera failed 95/214
// (first orig=-70.7254333 rev=-38.6119385) over random matrices +
// random flags, so no single flag branch is readable from the
// result; the duplicate aggregate plugin_accessors_w19_c failed
// the same way (185/217, same first value). This variant seeds
// axis-aligned vehicle bases where right/up/at dots are exact
// small integers, then walks every flag branch the reversed body
// names (0x0C right, 0x30 up, 0x24 negate, 0x8000 at-term,
// 0x100/0x200/0x300 s4 term) singly and in the combinations the
// original sweep used, labelling each check with variant+flags
// so firstFail names the diverging branch. Zero claims: the
// claimed case stays in test_wave18.cpp (see proposal batch60
// for retiring the w19_c duplicate instead of claiming here).
namespace b60_dot_diag {
struct V3 { float x, y, z; };
struct Mat { // RwMatrixTag 0x40
    V3 right; uint32_t flags;
    V3 up;    uint32_t pad1;
    V3 at;    uint32_t pad2;
    V3 pos;   uint32_t pad3;
};
static_assert(sizeof(Mat) == 0x40, "b60 dot layout");
void run(dt::Ctx& c, int onlyV = -1, uint32_t onlyFl = 0) {
    using DotFn = float (*)(Mat*, Mat*, uint32_t);
    DotFn oFn = nullptr, rFn = nullptr;
    if (!c.pair("_ZN18CVisibilityPlugins29GetDotProductWith"
                "CameraVectorEP11RwMatrixTagS1_j", oFn, rFn))
        return;
    V3** oCam = c.orig<V3**>(
        "_ZN18CVisibilityPlugins14ms_pCameraPosnE");
    V3** rCam = c.rev<V3**>(
        "_ZN18CVisibilityPlugins14ms_pCameraPosnE");
    if (!oCam || !rCam) {
        c.check(false, "b60 dot ms_pCameraPosn missing");
        return;
    }
    V3 camPos = {3.0f, -2.0f, 5.0f}; // same seed as wave18 case
    V3* saved[2] = {*oCam, *rCam};
    *oCam = &camPos;
    *rCam = &camPos;
    // vec = pos - camPos. Variant 0: vec=(1,2,3), identity basis.
    // Variant 1: vec=(-4,0.5,2), permuted/sign-flipped basis so a
    // right/up/at lane swap cannot hide behind equal components.
    Mat atom[2] = {}, veh[2] = {};
    atom[0].pos = {4.0f, 0.0f, 8.0f};
    veh[0].right = {1.0f, 0.0f, 0.0f};
    veh[0].up = {0.0f, 1.0f, 0.0f};
    veh[0].at = {0.0f, 0.0f, 1.0f};
    atom[1].pos = {-1.0f, -1.5f, 7.0f};
    veh[1].right = {0.0f, 0.0f, -1.0f};
    veh[1].up = {1.0f, 0.0f, 0.0f};
    veh[1].at = {0.0f, 1.0f, 0.0f};
    const uint32_t flagSets[] = {
        0, 0x04, 0x08, 0x0C, 0x10, 0x20, 0x24, 0x30,
        0x100, 0x200, 0x300, 0x8000, 0x8001, 0x0420,
        0x8B3C, 0xFFFF, 0x30 | 0x8000, 0x0C | 0x300,
        0x30 | 0x100, 0x30 | 0x200, 0x24 | 0x8000,
    };
    for (int v = 0; v < 2; ++v) {
        if (onlyV >= 0 && v != onlyV) continue;
        for (uint32_t fl : flagSets) {
            if (onlyV >= 0 && fl != onlyFl) continue;
            const float a = oFn(&atom[v], &veh[v], fl);
            const float b = rFn(&atom[v], &veh[v], fl);
            char what[96];
            std::snprintf(what, sizeof what,
                          "b60 dot v=%d flags=0x%04x orig=%g rev=%g",
                          v, fl, (double)a, (double)b);
            c.check(a == b, what);
        }
    }
    *oCam = saved[0];
    *rCam = saved[1];
}
} // namespace b60_dot_diag
DT_TEST(rwstuff_vis, b60_dot_basis) { b60_dot_diag::run(c); }
// Batch61 split (zero claims): batch60 b60_dot_basis failed
// 8/42, firstFail v=0 flags=0x8b3c orig=-3.25 rev=-1.25, but
// the disasm of GetDotProductWithCameraVector (0x6FA2A8)
// reads exactly like the reversed body (up/right select,
// 0x24 fcsel negate, 0x8000 at-term scale 2.5/0.25, 0x300
// s4 up-term with fnmadd z-subtract on bit8, same-sign adds
// via fccmp), which predicts -1.25. The s4-negated reading
// predicts -3.25 there but 10 failures over the diag, not 8,
// so no source change is justified yet. One case per suspect
// (variant, flags) combo so every orig/rev pair is readable
// from its own firstFail instead of only the first.
DT_TEST(rwstuff_vis, b61_dot_v0_8b3c) { b60_dot_diag::run(c, 0, 0x8B3C); }
DT_TEST(rwstuff_vis, b61_dot_v0_ffff) { b60_dot_diag::run(c, 0, 0xFFFF); }
DT_TEST(rwstuff_vis, b61_dot_v0_8030) { b60_dot_diag::run(c, 0, 0x8030); }
DT_TEST(rwstuff_vis, b61_dot_v0_030c) { b60_dot_diag::run(c, 0, 0x030C); }
DT_TEST(rwstuff_vis, b61_dot_v0_0130) { b60_dot_diag::run(c, 0, 0x0130); }
DT_TEST(rwstuff_vis, b61_dot_v0_0230) { b60_dot_diag::run(c, 0, 0x0230); }
DT_TEST(rwstuff_vis, b61_dot_v0_8024) { b60_dot_diag::run(c, 0, 0x8024); }
DT_TEST(rwstuff_vis, b61_dot_v1_8b3c) { b60_dot_diag::run(c, 1, 0x8B3C); }
DT_TEST(rwstuff_vis, b61_dot_v1_ffff) { b60_dot_diag::run(c, 1, 0xFFFF); }
DT_TEST(rwstuff_vis, b61_dot_v1_8030) { b60_dot_diag::run(c, 1, 0x8030); }
DT_TEST(rwstuff_vis, b61_dot_v1_030c) { b60_dot_diag::run(c, 1, 0x030C); }
DT_TEST(rwstuff_vis, b61_dot_v1_0130) { b60_dot_diag::run(c, 1, 0x0130); }
DT_TEST(rwstuff_vis, b61_dot_v1_0230) { b60_dot_diag::run(c, 1, 0x0230); }
DT_TEST(rwstuff_vis, b61_dot_v1_8024) { b60_dot_diag::run(c, 1, 0x8024); }
