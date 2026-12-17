// Differential A/B wave 15: RenderWare plugin/world remainder --
// MatFX material/atomic/world-sector effects (46), MultiTexture +
// MTEffect material texture (42), UVAnim material/keyframe (33),
// Skin atomic/geometry (40), HAnim hierarchy + RtAnim animation/
// interpolator (49), handy clump/atomic/frame/texture helpers (39),
// TxdStore/TxdLoad texture dictionary + stream (43) and world/
// clump/mesh stream + tri-strip (40): 332 symbols in 8 cases.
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
// Entries are ordered attach -> initialise -> getters -> setters
// -> create -> stream/convert -> destroy/render last, so a
// GL/render crash blocks only the tail of its own case; a
// per-entry stderr breadcrumb (side + symbol) localises it for
// triage splitting. Return, aux, matrix/string/out lanes, stream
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
enum ModOff {
    kOffError = 0x2000, kOffVector = 0x2010, kOffMatrix = 0x2040,
    kOffStream = 0x2070, kOffFrame = 0x2080, kOffTexture = 0x2090,
    kOffImage = 0x20F0, kOffCamera = 0x2130, kOffRaster = 0x2140,
    kOffClump = 0x21F0, kOffGeometry = 0x2200, kOffMaterial = 0x2210,
    kOffMesh = 0x2220, kOffLight = 0x2260, kOffResources = 0x2270,
    kOffWorld = 0x22C0, kOffSector = 0x22E0, kOffColor = 0x22F0,
};
using OpenFn = void* (*)(void*, int32_t, int32_t);
void* openModule(const Side& s, const char* mangled, int off,
                 int size) {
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
        s.fn<int32_t (*)()>("_Z21_rwPluginRegistryOpenv")();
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
// C callback, S write stream, r read stream, I small int,
// J plugin offset 0x40, F float.
struct Entry { const char* sym; const char* kinds; int ret; };

struct Fixture {
    void* mat = nullptr;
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
    unsigned char* aux = nullptr; // malloc'd 0x4000, leaked
    alignas(16) unsigned char raster[0x48];
    alignas(16) float mat4[16];
    alignas(16) float vec[4];
    alignas(16) float sphere[4];
    alignas(16) float bbox[6];
    alignas(16) float verts[64];
    uint16_t indices[16];
    char str[64];
    int32_t out[16];
    float fout[4];
    void* ptrLane[4];
    void* stream = nullptr;
    bool streamWrite = false;
};

bool contains(const char* hay, const char* needle) {
    return std::strstr(hay, needle) != nullptr;
}
void selfLink(unsigned char* base, int off) {
    poke<void*>(base, off, base + off);
    poke<void*>(base, off + 8, base + off);
}
// Seed one aux view (stride 0x800) as the family struct the
// entry's first aux argument denotes. Layouts per reversed
// headers (see file header); sub-objects live at +0x400.. .
void seedView(unsigned char* v, Fam fam, const char* sym,
              Fixture& fx) {
    // Common: small ints, float pattern, name, empty lists.
    poke<int32_t>(v, 0x00, 2);
    poke<int32_t>(v, 0x04, 2);
    for (int i = 0; i < 16; ++i)
        poke<float>(v, 0x40 + 4 * i, 0.25f * (i + 1));
    std::memcpy(v + 0x60, "test", 5);
    std::memcpy(v + 0x08, "test", 5);
    selfLink(v, 0x28);
    if (fam == kMultiTex) {
        if (contains(sym, "MTEffectDict")) {
            selfLink(v, 0x00); // effectList
            selfLink(v, 0x10); // dictListLink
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
    } else if (fam == kSkin) {
        poke<uint32_t>(v, 0x00, 2);           // numBones
        poke<uint32_t>(v, 0x04, 1);           // numUsedBones
        poke<void*>(v, 0x08, v + 0x400);      // usedBoneList
        v[0x400] = 0; v[0x401] = 1;
        poke<void*>(v, 0x10, fx.mat4);        // invBoneToSkinMat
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
    } else if (fam == kHAnim || fam == kUvAnim) {
        bool anim = contains(sym, "RtAnimAnimation") ||
                    contains(sym, "RpUVAnimAddRef") ||
                    contains(sym, "RpUVAnimDestroy") ||
                    contains(sym, "RpUVAnimGetName") ||
                    contains(sym, "KeyFrameStream");
        bool interp = contains(sym, "RtAnimInterpolator");
        if (anim || interp) {
            unsigned char* info = v + 0x400;
            poke<int32_t>(info, 0x00, 0);     // typeID
            poke<int32_t>(info, 0x04, 0x20);  // interpKeyFrameSize
            poke<int32_t>(info, 0x08, 0x20);  // animKeyFrameSize
            for (int i = 0; i < 6; ++i)
                poke<void*>(info, 0x10 + 8 * i,
                            (void*)&genericCb);
            poke<int32_t>(info, 0x50, 0x44);  // customDataSize
            unsigned char* an = interp ? v + 0x480 : v;
            poke<void*>(an, 0x00, info);      // interpInfo
            poke<int32_t>(an, 0x08, 2);       // numFrames
            poke<int32_t>(an, 0x0C, 0);       // flags
            poke<float>(an, 0x10, 1.0f);      // duration
            poke<void*>(an, 0x18, v + 0x540); // pFrames
            poke<void*>(an, 0x20, v + 0x5C0); // customData
            std::memcpy(v + 0x5C0, "test", 5);
            poke<int32_t>(v, 0x600, 2);
            if (interp) {
                poke<void*>(v, 0x00, an);     // currentAnim
                poke<float>(v, 0x08, 0.0f);   // currentTime
                poke<void*>(v, 0x10, v + 0x540); // pNextFrame
                poke<void*>(v, 0x18, nullptr);
                poke<void*>(v, 0x20, nullptr);
                poke<float>(v, 0x28, -1.0f);
                poke<void*>(v, 0x30, nullptr);
                poke<void*>(v, 0x38, nullptr);
                poke<int32_t>(v, 0x40, 0x20);
                poke<int32_t>(v, 0x44, 0x20);
                poke<int32_t>(v, 0x48, 0x20);
                poke<int32_t>(v, 0x4C, 2);    // numNodes
                poke<int32_t>(v, 0x50, 0);
                poke<int32_t>(v, 0x54, 0);
                poke<void*>(v, 0x58, v);      // parentInterpolator
                for (int i = 0; i < 4; ++i)
                    poke<void*>(v, 0x60 + 8 * i,
                                (void*)&genericCb);
            }
        } else if (fam == kHAnim) { // RpHAnimHierarchy
            poke<int32_t>(v, 0x00, 0);        // flags
            poke<int32_t>(v, 0x04, 2);        // numNodes
            poke<void*>(v, 0x08, fx.mat4);    // pMatrixArray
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
        }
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
void seedFixture(const Side& s, Fixture& fx, Fam fam,
                 const char* sym, bool bare = false) {
    std::memset(fx.raster, 0, sizeof fx.raster);
    poke<int32_t>(fx.raster, 0x18, 4);  // width
    poke<int32_t>(fx.raster, 0x1C, 4);  // height
    poke<int32_t>(fx.raster, 0x20, 32); // depth
    poke<int32_t>(fx.raster, 0x24, 16); // stride
    fx.raster[0x2C] = 5;                // cType
    for (int i = 0; i < 16; ++i) fx.mat4[i] = 0.0f;
    fx.mat4[0] = fx.mat4[5] = fx.mat4[10] = 1.0f;
    poke<uint32_t>(fx.mat4, 0x0C, 0x20003); // matrix flags
    fx.vec[0] = 1.0f; fx.vec[1] = 2.0f; fx.vec[2] = 3.0f;
    fx.vec[3] = 0.0f;
    fx.sphere[0] = fx.sphere[1] = fx.sphere[2] = 0.0f;
    fx.sphere[3] = 2.0f;
    fx.bbox[0] = fx.bbox[1] = fx.bbox[2] = 10.0f;   // sup
    fx.bbox[3] = fx.bbox[4] = fx.bbox[5] = -10.0f;  // inf
    for (int i = 0; i < 64; ++i) fx.verts[i] = 0.5f * i;
    for (int i = 0; i < 16; ++i) fx.indices[i] = (uint16_t)(i % 4);
    std::memset(fx.str, 0, sizeof fx.str);
    std::memcpy(fx.str, "test", 5);
    for (int i = 0; i < 16; ++i) fx.out[i] = i;
    for (int i = 0; i < 4; ++i) {
        fx.fout[i] = 0.5f;
        fx.ptrLane[i] = nullptr;
    }
    fx.aux = static_cast<unsigned char*>(std::malloc(0x4000));
    std::memset(fx.aux, 0, 0x4000);

    if (bare) { // PluginAttach entry: modules not open yet
        for (int i = 0; i < 4; ++i)
            seedView(fx.aux + i * 0x800, fam, sym, fx);
        fx.stream = nullptr;
        fx.streamWrite = false;
        return;
    }
    fx.frame = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
    fx.child = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
    if (fx.frame && fx.child)
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(fx.frame, fx.child);
    fx.mat = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
    fx.tex = s.fn<void* (*)(void*)>("_Z15RwTextureCreateP8RwRaster")(
        fx.raster);
    if (fx.tex)
        s.fn<void* (*)(void*, const char*)>(
            "_Z16RwTextureSetNameP9RwTexturePKc")(fx.tex, "test");
    fx.dict = s.fn<void* (*)()>("_Z21RwTexDictionaryCreatev")();
    if (fx.dict && fx.tex)
        s.fn<void* (*)(void*, void*)>(
            "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture")(
            fx.dict, fx.tex);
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
    fx.atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
    if (fx.atomic && fx.child)
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame")(fx.atomic,
                                                      fx.child);
    if (fx.atomic && fx.geom)
        s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            fx.atomic, fx.geom, 0);
    fx.clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
    if (fx.clump) {
        poke<void*>(fx.clump, 0x08, fx.frame); // object.parent
        if (fx.atomic)
            s.fn<void* (*)(void*, void*)>(
                "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic")(fx.clump,
                                                          fx.atomic);
    }
    fx.cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
    fx.light = s.fn<void* (*)(int32_t)>("_Z13RpLightCreatei")(1);
    fx.world = s.fn<void* (*)(void*)>("_Z13RpWorldCreateP6RwBBox")(
        fx.bbox);
    if (fam == kMatFx && fx.mat) {
        // Getters dereference the effect data unchecked; ensure
        // it exists with the slot family the entry touches
        // (dual checked-setters need a dual slot, the rest
        // bump+env). Unclaimed setup call.
        int32_t flags = contains(sym, "Dual") ? 4 : 3;
        s.fn<void* (*)(void*, int32_t)>(
            "_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags")(
            fx.mat, flags);
    }
    for (int i = 0; i < 4; ++i)
        seedView(fx.aux + i * 0x800, fam, sym, fx);
    fx.stream = nullptr;
    fx.streamWrite = false;
}

struct Snap {
    std::vector<uint8_t> aux, mat, atomic, geom, clump, frame,
        tex, dict, cam, light, world, streamBytes;
    int32_t out[16];
    float fout[4];
    void* ptrLane[4];
    char str[64];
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
long ptrClass(const Fixture& fx, const void* p) {
    if (!p) return 0;
    uintptr_t v = untag((uintptr_t)p);
    struct Buf { const void* base; size_t size; long tag; };
    const Buf bufs[] = {
        {fx.aux, 0x4000, 0x10000}, {fx.mat, 0x100, 0x20000},
        {fx.atomic, 0x100, 0x30000}, {fx.geom, 0x100, 0x40000},
        {fx.clump, 0x100, 0x50000}, {fx.frame, 0x100, 0x60000},
        {fx.child, 0x100, 0x70000}, {fx.tex, 0x100, 0x80000},
        {fx.dict, 0x100, 0x90000}, {fx.cam, 0x100, 0xA0000},
        {fx.light, 0x100, 0xB0000}, {fx.world, 0x100, 0xC0000},
        {fx.stream, 0x100, 0xD0000}, {fx.str, sizeof fx.str, 0xE0000},
        {fx.mat4, sizeof fx.mat4, 0xF0000},
    };
    for (const Buf& b : bufs) {
        if (!b.base) continue;
        uintptr_t base = untag((uintptr_t)b.base);
        if (v >= base && v < base + b.size)
            return b.tag + (long)(v - base);
    }
    if (ptrLike(v)) return 0xB003; // heap / function lane
    return (long)v;                // small int / enum / bool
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
    static const int kSmall[4] = {0, 1, 2, 1};
    void* xa[12] = {};
    float sa[12] = {};
    int xi = 0, si = 0, auxIdx = 0;
    static uint8_t readData[512] = {};
    struct RwMemoryA { uint8_t* start; uint32_t length; uint32_t pad; };
    for (int j = 0; e.kinds[j]; ++j) {
        const char k = e.kinds[j];
        switch (k) {
        case 'M': xa[xi++] = fx.mat; break;
        case 'A': xa[xi++] = fx.atomic; break;
        case 'G': xa[xi++] = fx.geom; break;
        case 'K': xa[xi++] = fx.clump; break;
        case 'T': xa[xi++] = fx.tex; break;
        case 'D': xa[xi++] = fx.dict; break;
        case 'f': xa[xi++] = fx.frame; break;
        case 'c': xa[xi++] = fx.cam; break;
        case 'l': xa[xi++] = fx.light; break;
        case 'W': xa[xi++] = fx.world ? fx.world : (void*)fx.aux; break;
        case 'w': xa[xi++] = fx.aux + 0x1800; break;
        case 'R': xa[xi++] = fx.raster; break;
        case 'm': xa[xi++] = fx.mat4; break;
        case 'v': xa[xi++] = fx.vec; break;
        case 'o': xa[xi++] = fx.sphere; break;
        case 'b': xa[xi++] = fx.bbox; break;
        case 'x': xa[xi++] = fx.verts; break;
        case 'u': xa[xi++] = fx.indices; break;
        case 'a': xa[xi++] = fx.aux + (auxIdx++ % 3) * 0x800; break;
        case 's': xa[xi++] = fx.str; break;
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
    snap.aux = headBytes(fx.aux, 0x2000);
    snap.mat = headBytes(fx.mat, 0x60);
    snap.atomic = headBytes(fx.atomic, 0xB0);
    snap.geom = headBytes(fx.geom, 0xA8);
    snap.clump = headBytes(fx.clump, 0x48);
    snap.frame = headBytes(fx.frame, 0xC0);
    snap.tex = headBytes(fx.tex, 0x80);
    snap.dict = headBytes(fx.dict, 0x20);
    snap.cam = headBytes(fx.cam, 0x100);
    snap.light = headBytes(fx.light, 0x80);
    snap.world = headBytes(fx.world, 0x100);
    std::memcpy(snap.out, fx.out, sizeof snap.out);
    std::memcpy(snap.fout, fx.fout, sizeof snap.fout);
    std::memcpy(snap.ptrLane, fx.ptrLane, sizeof snap.ptrLane);
    std::memcpy(snap.str, fx.str, sizeof snap.str);
    return snap;
}

void runEntry(dt::Ctx& c, Eng& e, const Entry& en, Fam fam) {
    // PluginAttach exactly once per side: a second registration
    // fails and overwrites the stored plugin offset with -1.
    const int iters = contains(en.sym, "PluginAttach") ? 1 : 2;
    for (int iter = 0; iter < iters; ++iter) {
        Snap o = runOne(c, e.o, en, fam, iter);
        Snap r = runOne(c, e.r, en, fam, iter);
        if (en.ret == 1)
            c.expectF32(o.fret, r.fret, en.sym);
        else if (en.ret == 0)
            c.expectEq<long>(o.retClass, r.retClass, en.sym);
        c.expectEq<int>(o.cbCount, r.cbCount, en.sym);
        c.expectEq<uint32_t>(o.streamPos, r.streamPos, en.sym);
        expectNorm(c, o.streamBytes, r.streamBytes, en.sym);
        expectNorm(c, o.aux, r.aux, en.sym);
        expectNorm(c, o.mat, r.mat, en.sym);
        expectNorm(c, o.atomic, r.atomic, en.sym);
        expectNorm(c, o.geom, r.geom, en.sym);
        expectNorm(c, o.clump, r.clump, en.sym);
        expectNorm(c, o.frame, r.frame, en.sym);
        expectNorm(c, o.tex, r.tex, en.sym);
        expectNorm(c, o.dict, r.dict, en.sym);
        expectNorm(c, o.cam, r.cam, en.sym);
        expectNorm(c, o.light, r.light, en.sym);
        expectNorm(c, o.world, r.world, en.sym);
        c.expectMem(o.out, r.out, sizeof o.out, en.sym);
        c.expectMem(o.fout, r.fout, sizeof o.fout, en.sym);
        c.expectMem(o.str, r.str, sizeof o.str, en.sym);
        for (int i = 0; i < 4; ++i)
            c.check((o.ptrLane[i] == nullptr) ==
                        (r.ptrLane[i] == nullptr),
                    en.sym);
    }
}

// Prerequisite plugin attaches (unclaimed setup) before the
// family attach entry, then plugin-open + module opens after it
// so created objects carry every registered extension.
void attachPrereqs(const Side& s, Fam fam) {
    using AttachFn = int32_t (*)();
    if (fam == kMatFx)
        s.fn<AttachFn>("_Z19RpWorldPluginAttachv")();
    if (fam == kUvAnim) {
        s.fn<AttachFn>("_Z16RtAnimInitializev")();
        if (auto open = s.fnOpt<OpenFn>("_ZL8AnimOpenPvii"))
            open(s.eng, 0, 0);
    }
    if (fam == kSkin || fam == kHandy) {
        s.fn<AttachFn>("_Z19RpHAnimPluginAttachv")();
        if (auto open = s.fnOpt<OpenFn>("_ZL9HAnimOpenPvii"))
            open(s.eng, 0, 0);
    }
    if (fam == kHandy)
        s.fn<AttachFn>("RpSkinPluginAttach")();
}
void pluginOpen(const Side& s, Fam fam) {
    auto callOpen = [&](const char* m) {
        if (auto open = s.fnOpt<OpenFn>(m)) open(s.eng, 0, 0);
    };
    switch (fam) {
    case kMatFx:
        if (auto pipe = s.fnOpt<int32_t (*)()>(
                "_Z15_rxPipelineOpenv"))
            pipe();
        callOpen("_ZL9MatFXOpenPvii");
        break;
    case kMultiTex: callOpen("_ZL16MultiTextureOpenPvii"); break;
    case kUvAnim: callOpen("_ZL10UVAnimOpenPvii"); break;
    case kSkin: callOpen("_ZL8SkinOpenPvii"); break;
    case kHAnim:
        callOpen("_ZL9HAnimOpenPvii");
        callOpen("_ZL8AnimOpenPvii");
        break;
    case kHandy: callOpen("_ZL8SkinOpenPvii"); break;
    case kTxd: break;
    case kWorld:
        callOpen("_ZL9WorldOpenPvii");
        callOpen("_ZL15WorldObjectOpenPvii");
        break;
    }
}
void moduleOpens(const Side& s) {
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
    openModule(s, "_Z12_rwImageOpenPvii", kOffImage, 8);
}

void runCase(dt::Ctx& c, const Entry* entries, int n, Fam fam) {
    Eng e;
    if (!openEngine(c, e)) return;
    attachPrereqs(e.o, fam);
    attachPrereqs(e.r, fam);
    // First entry is the family PluginAttach (handy has none;
    // its first entry is a getter and runs after module opens).
    int first = 0;
    if (fam != kHandy && n > 0) {
        runEntry(c, e, entries[0], fam);
        first = 1;
    }
    pluginOpen(e.o, fam);
    pluginOpen(e.r, fam);
    moduleOpens(e.o);
    moduleOpens(e.r);
    for (int i = first; i < n; ++i) runEntry(c, e, entries[i], fam);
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
    {"_Z27_rpMatFXOpenGLDefaultRenderP24RxOpenGLMeshInstanceDataP9RwTexturej", "aTI", 2}, // _rpMatFXOpenGLDefaultRender(RxOpenGLMeshInstanceData*, RwTexture*, unsigned int)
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
    {"_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID", "MI", 0}, // RpMaterialGetMultiTexture(RpMaterial const*, RwPlatformID)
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
    {"_Z28RpMaterialCreateMultiTextureP10RpMaterial12RwPlatformIDj", "MII", 0}, // RpMaterialCreateMultiTexture(RpMaterial*, RwPlatformID, unsigned int)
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
    {"_Z29RpMaterialDestroyMultiTextureP10RpMaterial12RwPlatformID", "MI", 0}, // RpMaterialDestroyMultiTexture(RpMaterial*, RwPlatformID)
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
    {"_Z14RpUVAnimCreatePKcjjfPj20RpUVAnimKeyFrameType", "sIIFyI", 0}, // RpUVAnimCreate(char const*, unsigned int, unsigned int, float, unsigned int*, RpUVAnimKeyFrameType)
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
    {"RpSkinCreate", "IIaym", 0}, // RpSkinCreate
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
    {"_Z25RtAnimGetInterpolatorInfoi", "I", 0}, // RtAnimGetInterpolatorInfo(int)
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
    {"_Z38RtAnimInterpolatorSetKeyFrameCallBacksP18RtAnimInterpolatori", "aI", 0}, // RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator*, int)
    {"_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo", "a", 0}, // RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo*)
    {"_Z16Set360UVAnimHackb", "I", 2}, // Set360UVAnimHack(bool)
    {"_Z22RpHAnimHierarchyCreateiPjPi20RpHAnimHierarchyFlagi", "IyyII", 0}, // RpHAnimHierarchyCreate(int, unsigned int*, int*, RpHAnimHierarchyFlag, int)
    {"_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi", "aII", 0}, // RpHAnimHierarchyCreateFromHierarchy(RpHAnimHierarchy*, RpHAnimHierarchyFlag, int)
    {"_Z34RpHAnimHierarchyCreateSubHierarchyP16RpHAnimHierarchyi20RpHAnimHierarchyFlagi", "aIII", 0}, // RpHAnimHierarchyCreateSubHierarchy(RpHAnimHierarchy*, int, RpHAnimHierarchyFlag, int)
    {"_Z21RtAnimAnimationCreateiiif", "IIIF", 0}, // RtAnimAnimationCreate(int, int, int, float)
    {"_Z24RtAnimInterpolatorCreateii", "II", 0}, // RtAnimInterpolatorCreate(int, int)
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

DT_TEST(wave15, rw15_matfx,
        "_Z19RpMatFXPluginAttachv",
        "_Z25RpMatFXAtomicQueryEffectsP8RpAtomic",
        "_Z24RpMatFXGetOpenGLPipeline21RpMatFXOpenGLPipeline",
        "_Z38RpMatFXMaterialGetBumpMapBumpedTexturePK10RpMaterial",
        "_Z36RpMatFXMaterialGetBumpMapCoefficientPK10RpMaterial",
        "_Z30RpMatFXMaterialGetBumpMapFramePK10RpMaterial",
        "_Z32RpMatFXMaterialGetBumpMapTexturePK10RpMaterial",
        "_Z32RpMatFXMaterialGetDualBlendModesPK10RpMaterialP15RwBlendFunctionS3_",
        "_Z29RpMatFXMaterialGetDualTexturePK10RpMaterial",
        "_Z25RpMatFXMaterialGetEffectsPK10RpMaterial",
        "_Z35RpMatFXMaterialGetEnvMapCoefficientPK10RpMaterial",
        "_Z29RpMatFXMaterialGetEnvMapFramePK10RpMaterial",
        "_Z40RpMatFXMaterialGetEnvMapFrameBufferAlphaPK10RpMaterial",
        "_Z31RpMatFXMaterialGetEnvMapTexturePK10RpMaterial",
        "_Z37RpMatFXMaterialGetUVTransformMatricesPK10RpMaterialPP11RwMatrixTagS4_",
        "_Z30RpMatFXWorldSectorQueryEffectsP13RpWorldSector",
        "_Z26RpMatFXAtomicEnableEffectsP8RpAtomic",
        "_Z42RpMatFXMaterialDataSetFreeListCreateParamsii",
        "_Z36RpMatFXMaterialSetBumpMapCoefficientP10RpMaterialf",
        "_Z30RpMatFXMaterialSetBumpMapFrameP10RpMaterialP7RwFrame",
        "_Z32RpMatFXMaterialSetBumpMapTextureP10RpMaterialP9RwTexture",
        "_Z32RpMatFXMaterialSetDualBlendModesP10RpMaterial15RwBlendFunctionS1_",
        "_Z29RpMatFXMaterialSetDualTextureP10RpMaterialP9RwTexture",
        "_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags",
        "_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf",
        "_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame",
        "_Z40RpMatFXMaterialSetEnvMapFrameBufferAlphaP10RpMateriali",
        "_Z31RpMatFXMaterialSetEnvMapTextureP10RpMaterialP9RwTexture",
        "_Z37RpMatFXMaterialSetUVTransformMatricesP10RpMaterialP11RwMatrixTagS2_",
        "_Z27RpMatFXMaterialSetupBumpMapP10RpMaterialP9RwTextureP7RwFramef",
        "_Z31RpMatFXMaterialSetupDualTextureP10RpMaterialP9RwTexture15RwBlendFunctionS3_",
        "_Z26RpMatFXMaterialSetupEnvMapP10RpMaterialP9RwTextureP7RwFrameif",
        "_Z31RpMatFXWorldSectorEnableEffectsP13RpWorldSector",
        "_Z34_rpMatFXOpenGLAtomicPipelineCreatev",
        "_Z27_rpMatFXPipelineAtomicSetupP8RpAtomic",
        "_Z32_rpMatFXPipelineWorldSectorSetupP13RpWorldSector",
        "_Z27_rpMatFXSetupBumpMapTexturePK9RwTextureS1_",
        "_Z23_rpMatFXPipelinesCreatev",
        "_Z25_rpMatFXTextureMaskCreatePK9RwTextureS1_",
        "_Z25_rpMatFXStreamReadTextureP8RwStreamPP9RwTexture",
        "_Z25_rpMatFXStreamSizeTexturePK9RwTexture",
        "_Z26_rpMatFXStreamWriteTextureP8RwStreamPK9RwTexture",
        "_Z30_rpMatFXOpenGLAllInOneRenderCBP10RwResEntryPvhj",
        "_Z27_rpMatFXOpenGLDefaultRenderP24RxOpenGLMeshInstanceDataP9RwTexturej",
        "_Z24_rpMatFXPipelinesDestroyv",
        "_Z28_rpMatFXSetupDualRenderStateP13MatFXDualData13RwRenderState") {
    runCase(c, kEntries_matfx,
            (int)(sizeof(kEntries_matfx) /
                  sizeof(kEntries_matfx[0])), kMatFx);
}

DT_TEST(wave15, rw15_multitex,
        "_Z27_rpMultiTexturePluginAttachv",
        "_Z15_rpMTEffectOpenv",
        "_Z21_rpMTEffectSystemInitv",
        "_Z29RpMTEffectDictFindNamedEffectPK14RpMTEffectDictPKc",
        "_Z24RpMTEffectDictGetCurrentv",
        "_Z27RpMTEffectDictStreamGetSizePK14RpMTEffectDict",
        "_Z14RpMTEffectFindPc",
        "_Z17RpMTEffectGetNameP10RpMTEffect",
        "_Z17RpMTEffectGetPathv",
        "_Z23RpMTEffectStreamGetSizePK10RpMTEffect",
        "_Z25RpMaterialGetMultiTexturePK10RpMaterial12RwPlatformID",
        "_Z35RpMaterialQueryMultiTexturePlatform12RwPlatformID",
        "_Z23RpMultiTextureGetCoordsPK14RpMultiTexturej",
        "_Z23RpMultiTextureGetEffectPK14RpMultiTexture",
        "_Z28RpMultiTextureGetNumTexturesPK14RpMultiTexture",
        "_Z24RpMultiTextureGetTexturePK14RpMultiTexturej",
        "_Z16RpMTEffectAddRefP10RpMTEffect",
        "_Z24RpMTEffectDictSetCurrentP14RpMTEffectDict",
        "_Z17RpMTEffectSetNameP10RpMTEffectPc",
        "_Z17RpMTEffectSetPathPKc",
        "_Z23RpMultiTextureSetCoordsP14RpMultiTexturejj",
        "_Z23RpMultiTextureSetEffectP14RpMultiTextureP10RpMTEffect",
        "_Z24RpMultiTextureSetTextureP14RpMultiTexturejP9RwTexture",
        "_Z15_rpMTEffectInitP10RpMTEffect12RwPlatformID",
        "_Z27_rpMTEffectRegisterPlatform12RwPlatformIDPFP10RpMTEffectP8RwStreamS_jjEPFPKS0_S7_S3_EPFiS7_EPFvS1_E",
        "_Z37_rpMaterialRegisterMultiTexturePlugin12RwPlatformIDjj",
        "_Z21RpMTEffectCreateDummyv",
        "_Z20RpMTEffectDictCreatev",
        "_Z28RpMaterialCreateMultiTextureP10RpMaterial12RwPlatformIDj",
        "_Z23RpMTEffectDictAddEffectP14RpMTEffectDictP10RpMTEffect",
        "_Z32RpMTEffectDictForAllDictionariesPFP14RpMTEffectDictS0_PvES1_",
        "_Z27RpMTEffectDictForAllEffectsPK14RpMTEffectDictPFP10RpMTEffectS3_PvES4_",
        "_Z26RpMTEffectDictRemoveEffectP10RpMTEffect",
        "_Z24RpMTEffectDictStreamReadP8RwStream",
        "_Z25RpMTEffectDictStreamWritePK14RpMTEffectDictP8RwStream",
        "_Z20RpMTEffectStreamReadP8RwStream",
        "_Z21RpMTEffectStreamWritePK10RpMTEffectP8RwStream",
        "_Z15RpMTEffectWritePK10RpMTEffect",
        "_Z17RpMTEffectDestroyP10RpMTEffect",
        "_Z21RpMTEffectDictDestroyP14RpMTEffectDict",
        "_Z29RpMaterialDestroyMultiTextureP10RpMaterial12RwPlatformID",
        "_Z16_rpMTEffectClosev") {
    runCase(c, kEntries_multitex,
            (int)(sizeof(kEntries_multitex) /
                  sizeof(kEntries_multitex[0])), kMultiTex);
}

DT_TEST(wave15, rw15_uvanim,
        "_Z20RpUVAnimPluginAttachv",
        "_Z22RpMaterialUVAnimExistsPK10RpMaterial",
        "_Z31RpMaterialUVAnimGetInterpolatorP10RpMaterialj",
        "_Z15RpUVAnimGetNamePK15RtAnimAnimation",
        "_Z29RpUVAnimKeyFrameStreamGetSizePK15RtAnimAnimation",
        "_Z32_rpUVAnimCustomDataStreamGetSizePK19_rpUVAnimCustomData",
        "_Z19RpMaterialSetUVAnimP10RpMaterialP15RtAnimAnimationj",
        "_Z30RpMaterialUVAnimSetCurrentTimeP10RpMaterialf",
        "_Z31RpMaterialUVAnimSetInterpolatorP10RpMaterialP18RtAnimInterpolatorj",
        "_Z14RpUVAnimAddRefP15RtAnimAnimation",
        "_Z20RpUVAnimKeyFrameInitPK15RtAnimAnimationP16RpUVAnimKeyFrameS3_fPK11RwMatrixTag",
        "_Z40RpUVAnimLinearKeyFrameDataInitFromMatrixP26RpUVAnimLinearKeyFrameDataPK11RwMatrixTag",
        "_Z39RpUVAnimParamKeyFrameDataInitFromMatrixP25RpUVAnimParamKeyFrameDataPK11RwMatrixTag",
        "_Z31RpUVAnimSetFreeListCreateParamsii",
        "_Z14RpUVAnimCreatePKcjjfPj20RpUVAnimKeyFrameType",
        "_Z27RpMaterialUVAnimAddAnimTimeP10RpMaterialf",
        "_Z27RpMaterialUVAnimApplyUpdateP10RpMaterial",
        "_Z27RpMaterialUVAnimSubAnimTimeP10RpMaterialf",
        "_Z26RpUVAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation",
        "_Z27RpUVAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream",
        "_Z25RpUVAnimLinearKeyFrameAddPvS_S_",
        "_Z27RpUVAnimLinearKeyFrameApplyPvS_",
        "_Z27RpUVAnimLinearKeyFrameBlendPvS_S_f",
        "_Z33RpUVAnimLinearKeyFrameInterpolatePvS_S_fS_",
        "_Z30RpUVAnimLinearKeyFrameMulRecipPvS_",
        "_Z24RpUVAnimParamKeyFrameAddPvS_S_",
        "_Z26RpUVAnimParamKeyFrameApplyPvS_",
        "_Z26RpUVAnimParamKeyFrameBlendPvS_S_f",
        "_Z32RpUVAnimParamKeyFrameInterpolatePvS_S_fS_",
        "_Z29RpUVAnimParamKeyFrameMulRecipPvS_",
        "_Z29_rpUVAnimCustomDataStreamReadP8RwStream",
        "_Z30_rpUVAnimCustomDataStreamWritePK19_rpUVAnimCustomDataP8RwStream",
        "_Z15RpUVAnimDestroyP15RtAnimAnimation") {
    runCase(c, kEntries_uvanim,
            (int)(sizeof(kEntries_uvanim) /
                  sizeof(kEntries_uvanim[0])), kUvAnim);
}

DT_TEST(wave15, rw15_skin,
        "RpSkinPluginAttach",
        "RpSkinAtomicGetHAnimHierarchy",
        "RpSkinAtomicGetType",
        "RpSkinGeometryGetSkin",
        "RpSkinGetNumBones",
        "RpSkinGetOpenGLPipeline",
        "RpSkinGetSkinToBoneMatrices",
        "RpSkinGetVertexBoneIndices",
        "RpSkinGetVertexBoneWeights",
        "RpSkinIsSplit",
        "_Z11UseSkinningPK10RpGeometry",
        "_Z25_rpSkinGeometryNativeSizePK10RpGeometry",
        "_Z28_rpSkinGetAlignedMatrixCachev",
        "_rpSkinGetMeshBoneRLE",
        "_rpSkinGetMeshBoneRLECount",
        "_rpSkinGetMeshBoneRemapIndices",
        "_Z38_rpSkinOpenGLSkinPlatformGetMaxWeightsPK6RpSkin",
        "_Z29_rpSkinSplitDataStreamGetSizePK6RpSkin",
        "RpSkinAtomicSetHAnimHierarchy",
        "RpSkinAtomicSetType",
        "RpSkinGeometrySetSkin",
        "RpSkinSetFreeListCreateParams",
        "_rpSkinInitialize",
        "_Z27_rpSkinOpenGLPipelineCreate10RpSkinTypePFvP10RwResEntryPvhjE",
        "_Z32_rpSkinOpenGLPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy",
        "_Z22_rpSkinPipelinesAttachP8RpAtomic10RpSkinType",
        "RpSkinCreate",
        "_Z22_rpSkinPipelinesCreatej",
        "_rpSkinSplitDataCreate",
        "_rpSkinDeinitialize",
        "_Z25_rpSkinGenericMatrixBlendiPK15RwMatrixWeightsPKjPK11RwMatrixTagPhPK5RwV3dS7_SA_j",
        "_Z25_rpSkinGeometryNativeReadP8RwStreamP10RpGeometry",
        "_Z26_rpSkinGeometryNativeWriteP8RwStreamPK10RpGeometry",
        "_Z26_rpSkinPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy",
        "_Z36_rpSkinPrepareAtomicMatrixWorldSpaceP8RpAtomicP6RpSkinP16RpHAnimHierarchy",
        "_Z26_rpSkinSplitDataStreamReadP8RwStreamP6RpSkin",
        "_Z27_rpSkinSplitDataStreamWriteP8RwStreamPK6RpSkin",
        "RpSkinDestroy",
        "_Z23_rpSkinPipelinesDestroyv",
        "_rpSkinSplitDataDestroy") {
    runCase(c, kEntries_skin,
            (int)(sizeof(kEntries_skin) /
                  sizeof(kEntries_skin[0])), kSkin);
}

DT_TEST(wave15, rw15_hanim,
        "_Z19RpHAnimPluginAttachv",
        "_Z16RtAnimInitializev",
        "_Z24RpHAnimFrameGetHierarchyP7RwFrame",
        "_Z17RpHAnimFrameGetIDP7RwFrame",
        "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
        "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
        "_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation",
        "_Z26RtAnimAnimationGetNumNodesPK15RtAnimAnimation",
        "_Z28RtAnimAnimationStreamGetSizePK15RtAnimAnimation",
        "_Z25RtAnimGetInterpolatorInfoi",
        "_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy",
        "_Z17RpHAnimFrameSetIDP7RwFramei",
        "_Z22RpHAnimHierarchyAttachP16RpHAnimHierarchy",
        "_Z32RpHAnimHierarchyAttachFrameIndexP16RpHAnimHierarchyi",
        "_Z22RpHAnimHierarchyDetachP16RpHAnimHierarchy",
        "_Z32RpHAnimHierarchyDetachFrameIndexP16RpHAnimHierarchyi",
        "_Z39RpHAnimHierarchySetFreeListCreateParamsii",
        "_Z35RtAnimAnimationFreeListCreateParamsii",
        "_Z33RtAnimInterpolatorSetAnimCallBackP18RtAnimInterpolatorPFS0_S0_PvEfS1_",
        "_Z37RtAnimInterpolatorSetAnimLoopCallBackP18RtAnimInterpolatorPFS0_S0_PvES1_",
        "_Z32RtAnimInterpolatorSetCurrentAnimP18RtAnimInterpolatorP15RtAnimAnimation",
        "_Z32RtAnimInterpolatorSetCurrentTimeP18RtAnimInterpolatorf",
        "_Z38RtAnimInterpolatorSetKeyFrameCallBacksP18RtAnimInterpolatori",
        "_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo",
        "_Z16Set360UVAnimHackb",
        "_Z22RpHAnimHierarchyCreateiPjPi20RpHAnimHierarchyFlagi",
        "_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi",
        "_Z34RpHAnimHierarchyCreateSubHierarchyP16RpHAnimHierarchyi20RpHAnimHierarchyFlagi",
        "_Z21RtAnimAnimationCreateiiif",
        "_Z24RtAnimInterpolatorCreateii",
        "_Z39RtAnimInterpolatorCreateSubInterpolatorP18RtAnimInterpolatoriii",
        "_Z30RpHAnimHierarchyUpdateMatricesP16RpHAnimHierarchy",
        "_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation",
        "_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream",
        "_Z24RtAnimAnimationMakeDeltaP15RtAnimAnimationif",
        "_Z19RtAnimAnimationReadPKc",
        "_Z25RtAnimAnimationStreamReadP8RwStream",
        "_Z26RtAnimAnimationStreamWritePK15RtAnimAnimationP8RwStream",
        "_Z20RtAnimAnimationWritePK15RtAnimAnimationPKc",
        "_Z29RtAnimInterpolatorAddAnimTimeP18RtAnimInterpolatorf",
        "_Z36RtAnimInterpolatorAddSubInterpolatorP18RtAnimInterpolatorS0_S0_",
        "_Z29RtAnimInterpolatorAddTogetherP18RtAnimInterpolatorS0_S0_",
        "_Z23RtAnimInterpolatorBlendP18RtAnimInterpolatorS0_S0_f",
        "_Z38RtAnimInterpolatorBlendSubInterpolatorP18RtAnimInterpolatorS0_S0_f",
        "_Z22RtAnimInterpolatorCopyP18RtAnimInterpolatorS0_",
        "_Z29RtAnimInterpolatorSubAnimTimeP18RtAnimInterpolatorf",
        "_Z23RpHAnimHierarchyDestroyP16RpHAnimHierarchy",
        "_Z22RtAnimAnimationDestroyP15RtAnimAnimation",
        "_Z25RtAnimInterpolatorDestroyP18RtAnimInterpolator") {
    runCase(c, kEntries_hanim,
            (int)(sizeof(kEntries_hanim) /
                  sizeof(kEntries_hanim[0])), kHAnim);
}

DT_TEST(wave15, rw15_handy,
        "_Z17Get2DEffectAtomicP7RpClump",
        "_Z25GetAnimHierarchyFromClumpP7RpClump",
        "_Z25GetAnimHierarchyFromFrameP7RwFrame",
        "_Z29GetAnimHierarchyFromSkinClumpP7RpClump",
        "_Z14GetFirstAtomicP7RpClump",
        "_Z22GetFirstAtomicCallbackP8RpAtomicPv",
        "_Z13GetFirstChildP7RwFrame",
        "_Z21GetFirstFrameCallbackP7RwFramePv",
        "_Z14GetFirstObjectP7RwFrame",
        "_Z22GetFirstObjectCallbackP8RwObjectPv",
        "_Z15GetFirstTextureP15RwTexDictionary",
        "_Z23GetFirstTextureCallbackP9RwTexturePv",
        "_Z15GetSecondObjectP7RwFrame",
        "_Z23GetSecondObjectCallbackP8RwObjectPv",
        "_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb",
        "_Z35RwTexDictionaryFindHashNamedTextureP15RwTexDictionaryj",
        "_Z20SkinGetBonePositionsP7RpClump",
        "_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d",
        "_Z30SetFilterModeOnAtomicsTexturesP8RpAtomic19RwTextureFilterMode",
        "_Z29SetFilterModeOnClumpsTexturesP7RpClump19RwTextureFilterMode",
        "_Z20SkinSetBonePositionsP7RpClump",
        "_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv",
        "_Z12DefinedStatev",
        "_Z14DefinedState2dv",
        "_Z27RpAtomicConvertGeometryToTLP8RpAtomic",
        "_Z27RpAtomicConvertGeometryToTSP8RpAtomic",
        "_Z26RpClumpConvertGeometryToTLP7RpClump",
        "_Z26RpClumpConvertGeometryToTSP7RpClump",
        "_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_",
        "_Z29forceLinearFilteringAtomicsCBP8RpAtomicPv",
        "_Z33forceLinearFilteringMatTexturesCBP10RpMaterialPv",
        "_Z15CreateDebugFontv",
        "_Z16DestroyDebugFontv",
        "_Z16FlushObrsPrintfsv",
        "_Z16ObrsPrintfStringPKcss",
        "_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti",
        "_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii",
        "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi",
        "_Z27RwIm2DRenderTriangle_BUGFIXP14RwOpenGLVertexiiii") {
    runCase(c, kEntries_handy,
            (int)(sizeof(kEntries_handy) /
                  sizeof(kEntries_handy[0])), kHandy);
}

DT_TEST(wave15, rw15_txd,
        "_ZN9CTxdStore12PluginAttachEv",
        "_ZN9CTxdStore10InitialiseEv",
        "_ZN9CTxdStore11FindTxdSlotEPKc",
        "_ZN9CTxdStore22FindTxdSlotFromHashKeyEi",
        "_ZN9CTxdStore10GetNumRefsEi",
        "_ZN9CTxdStore17GetSpecialTxdSlotEi",
        "_ZN9CTxdStore12GetTxdParentEP15RwTexDictionary",
        "_ZN9CTxdStore14TxdStoreFindCBEPKc",
        "_Z17CanVideoCardDoDXTv",
        "_ZN9CTxdStore6AddRefEi",
        "_ZN9CTxdStore13SetCurrentTxdEiPKc",
        "_ZN9CTxdStore12SetTxdParentEP15RwTexDictionaryS1_",
        "_ZN9CTxdStore14SetupTxdParentEi",
        "_ZN9CTxdStore6CreateEi",
        "_ZN9CTxdStore10AddTxdSlotEPKcS1_b",
        "_ZN9CTxdStore13FinishLoadTxdEiP8RwStream",
        "_ZN9CTxdStore7LoadTxdEiP8RwStream",
        "_ZN9CTxdStore7LoadTxdEiPKc",
        "_ZN9CTxdStore13PopCurrentTxdEv",
        "_ZN9CTxdStore14PushCurrentTxdEv",
        "_ZN9CTxdStore9RemoveRefEi",
        "_ZN9CTxdStore22RemoveRefWithoutDeleteEi",
        "_ZN9CTxdStore9RemoveTxdEi",
        "_ZN9CTxdStore13RemoveTxdSlotEi",
        "_ZN9CTxdStore12StartLoadTxdEiP8RwStream",
        "_Z18CheckVideoCardCapsv",
        "_Z21ReadVideoCardCapsFileRjS_S_S_",
        "_Z32RemoveIfRefCountIsGreaterThanOneP9RwTexturePv",
        "_Z28RwTexDictionaryGtaStreamReadP8RwStream",
        "_Z29RwTexDictionaryGtaStreamRead1P8RwStream",
        "_Z29RwTexDictionaryGtaStreamRead2P8RwStreamP15RwTexDictionary",
        "_Z22RwTextureGtaStreamReadP8RwStream",
        "_Z20TxdParentConstructorPvii",
        "_Z24TxdParentCopyConstructorPvPKvii",
        "_Z19TxdParentDestructorPvii",
        "_Z14TxdStoreLoadCBPKcS0_",
        "_Z22WriteVideoCardCapsFilev",
        "_Z14destroyTextureP9RwTexturePv",
        "_ZN9CTxdStore12GameShutdownEv",
        "_ZN9CTxdStore8ShutdownEv",
        "_Z24ConvertingTexturesScreenjjPKc",
        "_Z26CreateTxdImageForVideoCardv",
        "_Z21DealWithTxdWriteErrorjjPKc") {
    runCase(c, kEntries_txd,
            (int)(sizeof(kEntries_txd) /
                  sizeof(kEntries_txd[0])), kTxd);
}

DT_TEST(wave15, rw15_world,
        "_Z19RpWorldPluginAttachv",
        "_Z18_rpBinaryWorldOpenPvii",
        "_Z23RpMeshGetTriStripMethodPPFP12RpMeshHeaderP11RpBuildMeshPvEPS3_",
        "_Z20RpWorldStreamGetSizePK7RpWorld",
        "_Z23RpMeshSetTriStripMethodPFP12RpMeshHeaderP11RpBuildMeshPvES3_",
        "_Z16RpAtomicInstanceP8RpAtomic",
        "_Z47RpBuildMeshGenerateDefaultIgnoreWindingTriStripP11RpBuildMeshPv",
        "_Z34RpBuildMeshGenerateDefaultTriStripP11RpBuildMeshPv",
        "_Z50RpBuildMeshGenerateExhaustiveIgnoreWindingTriStripP11RpBuildMeshPv",
        "_Z37RpBuildMeshGenerateExhaustiveTriStripP11RpBuildMeshPv",
        "_Z50RpBuildMeshGeneratePreprocessIgnoreWindingTriStripP11RpBuildMeshPv",
        "_Z37RpBuildMeshGeneratePreprocessTriStripP11RpBuildMeshPv",
        "_Z27RpBuildMeshGenerateTriStripP11RpBuildMeshPv",
        "_Z34RpBuildMeshGenerateTrivialTriStripP11RpBuildMeshPv",
        "_Z21RpTriStripDefaultCostP17RpTriStripPolygonjPv",
        "_Z28RpTriStripPolygonFollowStripP17RpTriStripPolygonS0_",
        "_Z17RpWorldStreamReadP8RwStream",
        "_Z18RpWorldStreamWritePK7RpWorldP8RwStream",
        "_Z29RwCameraForAllClumpsInFrustumP8RwCameraPv",
        "_Z32RwCameraForAllClumpsNotInFrustumP8RwCameraiPv",
        "_Z30RwCameraForAllSectorsInFrustumP8RwCameraPFP13RpWorldSectorS2_PvES3_",
        "_Z15_rpMeshOptimiseP11RpBuildMeshj",
        "_Z27_rpPlaneSectorChunkInfoReadP8RwStreamP22RpPlaneSectorChunkInfoPi",
        "_Z17_rpReadSectRightsP8RwStreamiPvii",
        "_Z18_rpReadWorldRightsP8RwStreamiPvii",
        "_Z17_rpSizeSectRightsPKvii",
        "_Z18_rpSizeWorldRightsPKvii",
        "_Z22_rpTriListMeshGenerateP11RpBuildMeshPv",
        "_Z21_rpWorldChunkInfoReadP8RwStreamP16RpWorldChunkInfoPi",
        "_Z27_rpWorldSectorChunkInfoReadP8RwStreamP22RpWorldChunkInfoSectorPi",
        "_Z18_rpWriteSectRightsP8RwStreamiPKvii",
        "_Z19_rpWriteWorldRightsP8RwStreamiPKvii",
        "_Z19RpTriStripMeshQuickP14RpTriStripMeshPv",
        "_Z20RpTriStripMeshTunnelP14RpTriStripMeshPv",
        "_Z27AtomicDefaultRenderCallBackP8RpAtomic",
        "_Z13RpClumpRenderP7RpClump",
        "_Z13RpWorldRenderP7RpWorld",
        "_Z19_rpBinaryWorldClosePvii",
        "_Z18_rpLightTieDestroyP10RpLightTie",
        "_Z13_rpTieDestroyP5RpTie") {
    runCase(c, kEntries_world,
            (int)(sizeof(kEntries_world) /
                  sizeof(kEntries_world[0])), kWorld);
}
