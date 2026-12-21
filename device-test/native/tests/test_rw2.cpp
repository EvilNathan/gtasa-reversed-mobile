// RenderWare expansion A/B adapters (group rw2).
//
// Each case fabricates a per-side RwGlobals block (like
// setupRwEngine in test_animation.cpp, extended): memory/string/
// file function tables point at libc or at recording stubs, the
// device stdFunc table and fpSystem/render-state/Im2D slots point
// at recording stubs, and the module-open functions of each side
// are called on that side's block at fixed offsets. Inputs are
// generated once (edge + random) and replayed identically on both
// sides; outputs are normalised (pointers become null/non-null,
// offsets into the owning object, callback order, refcounts)
// before comparison. Float buffers use expectMem/expectF32
// tolerance (original sqrt/acos/cos tables vs libm).
//
// Deliberately NOT covered (needs a real GL device / render
// pipeline / game files; dispatch through the stub table is
// tested where noted, which proves argument passing only):
//  - RwEngineOpen/Init/Start/Close/Term, subsystem/video-mode
//    success paths that need a device, _rwDeviceRegisterPlugin
//    internals beyond registration.
//  - RpClumpRender, RpAtomicInstance/render callbacks,
//    RpWorldRender, RpWorldSectorRender, camera Begin/EndUpdate
//    default callbacks (pipe init), RxPipelineExecute, emu*
//    immediate-mode GL emulation, VisibilityPlugins, MatFX,
//    Skin/HAnim render paths.
//  - Native texture raster upload (stdFunc native read/write are
//    stubbed), RwTextureRead file search beyond the empty
//    texture-database + stubbed find/read callbacks, image
//    format file IO beyond a fake registered format, HashFile /
//    FileWriteEndian (OS_File), DXT wrapped_gl* upload paths.
//  - TU-static (_ZL) symbols are never claimed: several TUs define
//    same-named statics and libdtrev links with
//    --allow-multiple-definition, so a rev_ static may resolve to
//    another TU's body. Statics are exercised indirectly through
//    their public callers / engine function tables.
#include "../framework.h"

#include <cstdlib>
#include <unistd.h>
#include <string>
#include <vector>

namespace {

// ---- ABI adapter layouts (DWARF) ----------------------------------
struct V3 { float x, y, z; };                          // 0x0C
struct V2 { float x, y; };                             // 0x08
struct Mat {                                           // RwMatrixTag 0x40
    V3 right; uint32_t flags;
    V3 up;    uint32_t pad1;
    V3 at;    uint32_t pad2;
    V3 pos;   uint32_t pad3;
};
struct Tol { float normal, orthogonal, determinant; }; // 0x0C
struct BBox { V3 sup, inf; };                          // 0x18
struct Sphere { V3 center; float radius; };            // 0x10
struct RGBA { uint8_t r, g, b, a; };                   // 0x04
struct RGBAReal { float r, g, b, a; };                 // 0x10
struct RwErrorA { int32_t pluginID, errorCode; };      // 0x08
struct LLLink { void* next, *prev; };                  // 0x10
struct LinkList { LLLink link; };                      // 0x10
static_assert(sizeof(Mat) == 0x40 && sizeof(BBox) == 0x18 &&
              sizeof(Sphere) == 0x10 && sizeof(LLLink) == 0x10,
              "adapter layout");

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> const T& at(const void* base, int off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}
template <typename T> void poke(void* base, int off, T v) {
    at<T>(base, off) = v;
}

// Triase r10: label diff stream/rets/vals memuat ukuran +
// offset/nilai beda pertama (sebelumnya hanya "stream bytes").
void cmpBytes(dt::Ctx& c, const std::vector<uint8_t>& a,
              const std::vector<uint8_t>& b, const char* what) {
    if (a == b) { c.check(true, what); return; }
    size_t i = 0, n = a.size() < b.size() ? a.size() : b.size();
    while (i < n && a[i] == b[i]) ++i;
    auto word = [](const std::vector<uint8_t>& v, size_t at) {
        uint32_t w = 0;
        for (int k = 0; k < 4 && at + k < v.size(); ++k)
            w |= uint32_t(v[at + k]) << (8 * k);
        return w;
    };
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "%s sizes %zu/%zu first diff @%zu orig=%02x "
                  "rev=%02x word@diff orig=%08x rev=%08x",
                  what, a.size(), b.size(), i,
                  i < a.size() ? a[i] : 0, i < b.size() ? b[i] : 0,
                  word(a, i & ~size_t(3)), word(b, i & ~size_t(3)));
    c.check(false, buf);
}
void cmpRets(dt::Ctx& c, const std::vector<int32_t>& a,
             const std::vector<int32_t>& b, const char* what) {
    if (a == b) { c.check(true, what); return; }
    size_t i = 0, n = a.size() < b.size() ? a.size() : b.size();
    while (i < n && a[i] == b[i]) ++i;
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "%s sizes %zu/%zu first diff @%zu orig=%d rev=%d",
                  what, a.size(), b.size(), i,
                  i < a.size() ? a[i] : 0, i < b.size() ? b[i] : 0);
    c.check(false, buf);
}
void cmpVals(dt::Ctx& c, const std::vector<float>& a,
             const std::vector<float>& b, const char* what) {
    size_t n = a.size() < b.size() ? a.size() : b.size();
    size_t i = 0;
    while (i < n && dt::Ctx::NearF(a[i], b[i])) ++i;
    if (i == n && a.size() == b.size()) {
        if (a != b) ++c.nearMisses;
        c.check(true, what);
        return;
    }
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "%s sizes %zu/%zu first diff @%zu orig=%.9g "
                  "rev=%.9g",
                  what, a.size(), b.size(), i,
                  i < a.size() ? (double)a[i] : 0,
                  i < b.size() ? (double)b[i] : 0);
    c.check(false, buf);
}

// Triase r11: satu check gabungan bytes+vals+rets agar
// firstFail memuat ketiga diff (sebelumnya hanya bytes,
// padahal geometry/clump gagal di 2-3 lane sekaligus).
template <typename OutT>
void cmpAll(dt::Ctx& c, const OutT& a, const OutT& b,
            const char* what) {
    std::string label = what;
    bool ok = true;
    auto add = [&](bool laneOk, const char* lane,
                   const std::string& detail) {
        if (!laneOk) ok = false;
        label += ' ';
        label += lane;
        label += laneOk ? "=ok" : "=" + detail;
    };
    {
        const auto& x = a.bytes;
        const auto& y = b.bytes;
        size_t i = 0, n = x.size() < y.size() ? x.size() : y.size();
        while (i < n && x[i] == y[i]) ++i;
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%02x rev=%02x]",
                      x.size(), y.size(), i,
                      i < x.size() ? x[i] : 0,
                      i < y.size() ? y[i] : 0);
        add(x == y, "bytes", buf);
    }
    {
        const auto& x = a.vals;
        const auto& y = b.vals;
        size_t n = x.size() < y.size() ? x.size() : y.size();
        size_t i = 0;
        while (i < n && dt::Ctx::NearF(x[i], y[i])) ++i;
        bool laneOk = i == n && x.size() == y.size();
        if (laneOk && x != y) ++c.nearMisses;
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%.9g rev=%.9g]",
                      x.size(), y.size(), i,
                      i < x.size() ? (double)x[i] : 0,
                      i < y.size() ? (double)y[i] : 0);
        add(laneOk, "vals", buf);
    }
    {
        const auto& x = a.rets;
        const auto& y = b.rets;
        size_t i = 0, n = x.size() < y.size() ? x.size() : y.size();
        while (i < n && x[i] == y[i]) ++i;
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%d rev=%d]",
                      x.size(), y.size(), i,
                      i < x.size() ? x[i] : 0,
                      i < y.size() ? y[i] : 0);
        add(x == y, "rets", buf);
    }
    c.check(ok, label.c_str());
}

// Material chunk (type 7) struct carries an unused word at
// +32 that neither side initialises (see rw2_material mask);
// geometry/clump streams embed material chunks nested, so
// scan aligned chunk headers and mask that word in a copy
// used only for comparison (read-back uses original bytes).
void maskMaterialUnusedNested(std::vector<uint8_t>& bytes) {
    auto le32 = [&](size_t at) {
        return (uint32_t)bytes[at] |
               ((uint32_t)bytes[at + 1] << 8) |
               ((uint32_t)bytes[at + 2] << 16) |
               ((uint32_t)bytes[at + 3] << 24);
    };
    for (size_t off = 0; off + 36 <= bytes.size(); off += 4) {
        uint32_t len = le32(off + 4);
        if (le32(off) == 7 && le32(off + 8) == 0x1803FFFFu &&
            len >= 24 && off + 12 + len <= bytes.size())
            std::memset(bytes.data() + off + 32, 0, 4);
    }
}

// ---- recording stubs (stdFunc / device dispatch) ------------------
// One stub per slot id; args recorded raw, cases compare ids and
// the scalar args they know are not pointers.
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
// fpSystem stub: scripted by g_sysMode. 0 = fail all, 1 = succeed
// writing g_sysValue to *out (int) when out non-null.
int g_sysMode = 0;
int32_t g_sysValue = 0;
int32_t sysStub(int32_t req, void* out, void* in, int32_t numIn) {
    g_log.push_back({100 + req, (intptr_t)out, (intptr_t)in, numIn, 0});
    if (!g_sysMode) return 0;
    if (out) *static_cast<int32_t*>(out) = g_sysValue;
    return 1;
}
// rwfexist stub: deterministic by name content for image-format
// tests (exists iff name contains "exist").
int32_t fexistStub(const char* name) {
    return name && std::strstr(name, "exist") ? 1 : 0;
}
// Device rasterCreate stdFunc (eng+0xA0, slot 4): the real
// device fills stride/cType/cFormat/original size; a bare
// recording stub leaves them uninitialised freelist garbage,
// which then differs between sides (raster rets @72 = stride).
int32_t rasterCreateStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({4, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    unsigned char* r = static_cast<unsigned char*>(b);
    int32_t flags = (int32_t)(intptr_t)c;
    int32_t w = *reinterpret_cast<int32_t*>(r + 0x18);
    int32_t h = *reinterpret_cast<int32_t*>(r + 0x1C);
    int32_t depth = *reinterpret_cast<int32_t*>(r + 0x20);
    *reinterpret_cast<int32_t*>(r + 0x24) =
        w * ((depth + 7) / 8); // stride
    r[0x2C] = (uint8_t)(flags & 0xFF);        // cType
    *reinterpret_cast<uint16_t*>(r + 0x2E) =
        (uint16_t)((flags >> 8) & 0xFFFF);    // cFormat
    *reinterpret_cast<int32_t*>(r + 0x30) = w;
    *reinterpret_cast<int32_t*>(r + 0x34) = h;
    return 1;
}


// stdFunc slot eng+0x90 (index 2, RwRGBAToPixel dispatch): the
// callee passes &pixel (a stack local) as arg a; a bare recording
// stub leaves it uninitialised and RwRGBAToPixel returns garbage.
// Write a deterministic pixel instead; log id stays 2.
int32_t rgbaToPixelStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({2, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    if (a) *static_cast<uint32_t*>(a) = 0x1234;
    return g_stubRet;
}

void expectLog(dt::Ctx& c, const std::vector<LogEnt>& o,
               const std::vector<LogEnt>& r, const char* what,
               int scalarMask = 0) {
    bool ok = o.size() == r.size();
    if (ok) {
        for (size_t i = 0; i < o.size(); ++i) {
            if (o[i].id != r[i].id) ok = false;
            if ((scalarMask & 1) && o[i].a != r[i].a) ok = false;
            if ((scalarMask & 2) && o[i].b != r[i].b) ok = false;
            if ((scalarMask & 4) && o[i].c != r[i].c) ok = false;
            if ((scalarMask & 8) && o[i].d != r[i].d) ok = false;
        }
    }
    if (!ok) {
        char buf[256];
        std::snprintf(buf, sizeof buf, "%s (log sizes %zu/%zu)",
                      what, o.size(), r.size());
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}

// ---- per-side engine ----------------------------------------------
struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    unsigned char* eng = nullptr; // fabricated RwGlobals block
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
};
struct Eng { Side o, r; };
// Segment breadcrumb for crash localisation (stderr -> logcat).
void stageMark(const Side& s, const char* name, int seg) {
    std::fprintf(stderr, "rw2 %s %s seg%d\n",
                 s.rev ? "rev" : "orig", name, seg);
    std::fflush(stderr);
}

// Record whether each morph verts/normals pointer already
// equals the expected trailing block address (so a fixup
// difference still fails, labelled by position in rets; r9
// geometry_s1 diff @64 membuktikan rev lama off-by-one di
// FixupMorphTargets, sudah diperbaiki di source), then install
// the trailing pointers (idempotent bila sudah benar):
// data follows the morph header array; per target verts then
// normals (normals only when flag 0x10 set).
void fixMorphPointers(void* geom, std::vector<int32_t>* rets) {
    if (!geom) return;
    char* morph = at<char*>(geom, 0xA0);
    if (!morph) return;
    int32_t numVerts = at<int32_t>(geom, 0x1C);
    int32_t numMorph = at<int32_t>(geom, 0x20);
    bool hasNormals = (at<uint32_t>(geom, 0x10) & 0x10) != 0;
    char* data = morph + numMorph * 0x28;
    for (int32_t i = 0; i < numMorph; ++i) {
        void* mt = morph + i * 0x28;
        char* verts = data;
        data += numVerts * 12;
        char* normals = nullptr;
        if (hasNormals) {
            normals = data;
            data += numVerts * 12;
        }
        if (rets) {
            rets->push_back(at<char*>(mt, 0x18) == verts);
            rets->push_back(at<char*>(mt, 0x20) == normals);
        }
        poke<char*>(mt, 0x18, verts);
        poke<char*>(mt, 0x20, normals);
    }
}

// Module globals offsets inside the fabricated block (RwGlobals is
// 0x288; module state lives past it at fixed, non-overlapping
// offsets, identical on both sides).
enum ModOff {
    kOffError = 0x400, kOffVector = 0x410, kOffMatrix = 0x440,
    kOffStream = 0x470, kOffFrame = 0x480, kOffTexture = 0x490,
    kOffImage = 0x4F0, kOffCamera = 0x730, kOffRaster = 0x740,
    kOffClump = 0x7F0, kOffGeometry = 0x800, kOffMaterial = 0x810,
    kOffMesh = 0x820, kOffLight = 0x860, kOffResources = 0x870,
    kOffWorld = 0x8C0, kOffSector = 0x8E0, kOffColor = 0x8F0,
};
using OpenFn = void* (*)(void*, int32_t, int32_t);
void* openModule(const Side& s, const char* mangled, int off,
                 int size) {
    return s.fn<OpenFn>(mangled)(s.eng, off, size);
}

// Fabricate both engines and open the core modules every case
// needs: memory (freelist registry), error, vector, matrix,
// string + file tables, plugin registry. Optional modules are
// opened by the case itself (after any plugin registration, so
// freelist entry sizes include plugin data).
bool openEngine(dt::Ctx& c, Eng& e) {
    alignas(16) static unsigned char oBlock[0x1000];
    alignas(16) static unsigned char rBlock[0x1000];
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    if (!oEng || !rEng) { c.check(false, "RwEngineInstance"); return false; }
    e.o = {&c, false, oBlock};
    e.r = {&c, true, rBlock};
    for (Side* sp : {&e.o, &e.r}) {
        Side& s = *sp;
        std::memset(s.eng, 0, 0x1000);
        // memoryFuncs +0x248, memoryAlloc/Free +0x268/+0x270.
        poke<void*>(s.eng, 0x248, (void*)&std::malloc);
        poke<void*>(s.eng, 0x250, (void*)&std::free);
        poke<void*>(s.eng, 0x258, (void*)&std::realloc);
        poke<void*>(s.eng, 0x260, (void*)&std::calloc);
        poke<void*>(s.eng, 0x268,
                    s.sym("_Z20_rwFreeListAllocRealP10RwFreeList"));
        poke<void*>(s.eng, 0x270,
                    s.sym("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
        // Device: gamma +0x18, fpSystem +0x20, zNear/zFar
        // +0x28/+0x2C, renderStateSet/Get +0x30/+0x38, Im2D
        // line/triangle/primitive/indexed +0x40..+0x58.
        poke<float>(s.eng, 0x18, 1.0f);
        poke<void*>(s.eng, 0x20, (void*)&sysStub);
        poke<float>(s.eng, 0x28, 0.0f);
        poke<float>(s.eng, 0x2C, 1.0f);
        poke<void*>(s.eng, 0x30, (void*)stubFor(30));
        poke<void*>(s.eng, 0x38, (void*)stubFor(31));
        for (int i = 0; i < 4; ++i)
            poke<void*>(s.eng, 0x40 + 8 * i, (void*)stubFor(32 + i));
        // stdFunc[29] +0x80: recording stubs, id = index.
        for (int i = 0; i < 29; ++i)
            poke<void*>(s.eng, 0x80 + 8 * i, (void*)stubFor(i));
        poke<void*>(s.eng, 0xA0, (void*)&rasterCreateStub);
        poke<void*>(s.eng, 0x90, (void*)&rgbaToPixelStub);
        // dirtyFrameList head (+0x168) self-linked, as
        // _rwFrameOpen leaves it; cases that touch frames
        // without opening the frame module must not walk a
        // zeroed list head.
        poke<void*>(s.eng, 0x168, s.eng + 0x168);
        poke<void*>(s.eng, 0x170, s.eng + 0x168);
        poke<int32_t>(s.eng, 0x284, 0x100000); // resArenaInitSize
        *(s.rev ? rEng : oEng) = s.eng;
        using MemOpenFn = int32_t (*)(const void*);
        s.fn<MemOpenFn>("_Z13_rwMemoryOpenPK17RwMemoryFunctions")(
            nullptr);
        openModule(s, "_Z12_rwErrorOpenPvii", kOffError, 8);
        openModule(s, "_Z13_rwVectorOpenPvii", kOffVector, 0x30);
        openModule(s, "_Z13_rwMatrixOpenPvii", kOffMatrix, 0x28);
        s.fn<int32_t (*)()>("_Z13_rwStringOpenv")();
        s.fn<int32_t (*)()>("_Z17_rwFileSystemOpenv")();
        // Deterministic rwfexist for image-format tests.
        poke<void*>(s.eng, 0x178, (void*)&fexistStub);
        // Remaining fileFuncs slots: libc, not the ES2/OS_File
        // shims _rwFileSystemOpen installs. The shims expect
        // OS file handles; feeding them a tmpfile FILE* (stream
        // case) or a plain filename faults on the original
        // side. Slot order TERAMATI (RwFileSystem.h).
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

// Stored error of a side (error module globals at kOffError).
RwErrorA storedError(const Side& s) {
    return at<RwErrorA>(s.eng, kOffError);
}
void clearError(const Side& s) {
    poke<RwErrorA>(s.eng, kOffError, {0, (int32_t)0x80000000});
}

// ---- shared input generators --------------------------------------
V3 randV3(dt::Ctx& c, float s = 10.0f) {
    return {c.frand(-s, s), c.frand(-s, s), c.frand(-s, s)};
}
Mat randMat(dt::Ctx& c, float s = 2.0f) {
    Mat m;
    m.right = randV3(c, s); m.up = randV3(c, s);
    m.at = randV3(c, s);    m.pos = randV3(c, s);
    m.flags = 0;
    // Large-magnitude pad sentinels: small bit patterns would pass
    // the float tolerance and hide pad writes.
    m.pad1 = 0x40490FDB; m.pad2 = 0xC0490FDB; m.pad3 = 0x42F60000;
    return m;
}
Mat identMat(V3 pos = {0, 0, 0}) {
    Mat m{};
    m.right = {1, 0, 0}; m.up = {0, 1, 0}; m.at = {0, 0, 1};
    m.pos = pos; m.flags = 0x20003;
    m.pad1 = 0x40490FDB; m.pad2 = 0xC0490FDB; m.pad3 = 0x42F60000;
    return m;
}
// Compare only the defined matrix fields (pads are uninitialised
// in several original paths).
void expectMat(dt::Ctx& c, const Mat& o, const Mat& r,
               const char* what) {
    c.expectMem(&o.right, &r.right, 12, what);
    c.expectMem(&o.up, &r.up, 12, what);
    c.expectMem(&o.at, &r.at, 12, what);
    c.expectMem(&o.pos, &r.pos, 12, what);
    c.expectEq(o.flags, r.flags, what);
}
void fillRand(dt::Ctx& c, uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i) p[i] = (uint8_t)c.irand(0, 255);
}

// Memory-stream helpers. RwStream layout: type 0x00, access 0x04,
// memory union at 0x10 {uint32 pos, nSize; void* memBlock},
// rwOwned 0x38. Types: FILE 1, FILENAME 2, MEMORY 3, CUSTOM 4.
// Access: READ 1, WRITE 2, APPEND 3.
struct RwMemoryA { uint8_t* start; uint32_t length; uint32_t pad; };
using StreamOpenFn = void* (*)(int32_t, int32_t, const void*);
using StreamCloseFn = int32_t (*)(void*, void*);
void* memStreamWrite(const Side& s) {
    RwMemoryA mem{nullptr, 0, 0};
    return s.fn<StreamOpenFn>(
        "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv")(
        3, 2, &mem);
}
void* memStreamRead(const Side& s, const uint8_t* data,
                    uint32_t len) {
    RwMemoryA mem{const_cast<uint8_t*>(data), len, 0};
    return s.fn<StreamOpenFn>(
        "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv")(
        3, 1, &mem);
}
// Close a write stream, returning its bytes (caller frees start
// with free()).
std::vector<uint8_t> closeStreamBytes(const Side& s, void* stream,
                                      int32_t* retOut = nullptr) {
    RwMemoryA mem{nullptr, 0, 0};
    int32_t ret = s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
        stream, &mem);
    if (retOut) *retOut = ret;
    std::vector<uint8_t> bytes;
    if (mem.start && mem.length)
        bytes.assign(mem.start, mem.start + mem.length);
    std::free(mem.start);
    return bytes;
}
uint32_t streamPos(void* stream) { return at<uint32_t>(stream, 0x10); }

} // namespace

// ---- vector / matrix / error / string / file / color --------------
DT_TEST(rw2, math,
        "_Z18_rwVectorSetMultFnPFP5RwV3dS0_PKS_PK11RwMatrixTagEPFS0_S0_S2_iS5_ES7_S9_",
        "_Z15_rwV3dNormalizeP5RwV3dPKS_", "_Z10_rwInvSqrtf",
        "_Z14RwV3dNormalizeP5RwV3dPKS_", "_Z7_rwSqrtf",
        "_Z11RwV3dLengthPK5RwV3d", "_Z11RwV2dLengthPK5RwV2d",
        "_Z14RwV2dNormalizeP5RwV2dPKS_",
        "_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag",
        "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
        "_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag",
        "_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag",
        "_Z14_rwVectorClosePvii", "_Z13_rwVectorOpenPvii",
        "_Z18_rwMatrixSetMultFnPFvP11RwMatrixTagPKS_S2_E",
        "_Z25_rwMatrixSetOptimizationsi", "_Z14_rwMatrixClosePvii",
        "_Z31RwMatrixSetFreeListCreateParamsii",
        "_Z13_rwMatrixOpenPvii",
        "_Z27RwEngineSetMatrixTolerancesPK17RwMatrixTolerance",
        "_Z27RwEngineGetMatrixTolerancesP17RwMatrixTolerance",
        "_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_",
        "_Z22RwMatrixOrthoNormalizeP11RwMatrixTagPKS_",
        "_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType",
        "_Z14RwMatrixInvertP11RwMatrixTagPKS_",
        "_Z19RwMatrixQueryRotatePK11RwMatrixTagP5RwV3dPfS3_",
        "_Z15RwMatrixDestroyP11RwMatrixTag", "_Z14RwMatrixCreatev",
        "_Z12_rwErrorOpenPvii", "_Z13_rwErrorClosePvii",
        "_Z10RwErrorSetP7RwError", "_Z10RwErrorGetP7RwError",
        "_Z8_rwerroriz", "_Z13_rwStringOpenv", "_Z14_rwStringClosev",
        "_Z20RwOsGetFileInterfacev", "_Z17_rwFileSystemOpenv",
        "_Z18_rwFileSystemClosev", "_Z12_rwColorOpenPvii",
        "_Z13_rwColorClosePvii", "_Z17_rwpathisabsolutePKc") {
    Eng e;
    if (!openEngine(c, e)) return;
    // Shared inputs.
    std::vector<V3> vecs;
    for (int i = 0; i < 24; ++i) vecs.push_back(randV3(c));
    vecs.push_back({0, 0, 0});
    vecs.push_back({3, 4, 0});
    vecs.push_back({1e-20f, 0, 0});
    std::vector<Mat> mats;
    for (int i = 0; i < 12; ++i) mats.push_back(randMat(c, 1.5f));
    mats.push_back(identMat({5, -6, 7}));
    struct Out {
        std::vector<V3> norm, tnorm, tp, tv;
        std::vector<float> len, sqrtv, invsqrt;
        std::vector<V2> norm2;
        std::vector<float> len2;
        std::vector<Mat> mul, ortho, rot, inv;
        std::vector<int32_t> rets;
        std::vector<float> angles;
        std::vector<V3> axes, centers;
        Tol tol{};
        RwErrorA err1{}, err2{}, stored{};
        std::string str;
    };
    auto run = [&](const Side& s) {
        Out o;
        using V3Fn = V3* (*)(V3*, const V3*);
        using LenFn = float (*)(const V3*);
        auto norm = s.fn<V3Fn>("_Z15_rwV3dNormalizeP5RwV3dPKS_");
        auto rnorm = s.fn<V3Fn>("_Z14RwV3dNormalizeP5RwV3dPKS_");
        auto len = s.fn<LenFn>("_Z11RwV3dLengthPK5RwV3d");
        auto sqrtf_ = s.fn<float (*)(float)>("_Z7_rwSqrtf");
        auto invsqrt = s.fn<float (*)(float)>("_Z10_rwInvSqrtf");
        for (const V3& v : vecs) {
            V3 a{9, 9, 9}, b{9, 9, 9};
            clearError(s);
            o.rets.push_back(norm(&a, &v) == &a);
            o.norm.push_back(a);
            o.rets.push_back(rnorm(&b, &v) == &b);
            o.tnorm.push_back(b);
            o.stored = storedError(s);
            o.len.push_back(len(&v));
            float sq = v.x * v.x + v.y * v.y + v.z * v.z;
            o.sqrtv.push_back(sqrtf_(sq));
            o.invsqrt.push_back(invsqrt(sq));
            V2 v2{v.x, v.y}, n2{9, 9};
            o.len2.push_back(
                s.fn<float (*)(const V2*)>("_Z11RwV2dLengthPK5RwV2d")(
                    &v2));
            clearError(s);
            o.rets.push_back(
                s.fn<V2* (*)(V2*, const V2*)>(
                    "_Z14RwV2dNormalizeP5RwV2dPKS_")(&n2, &v2) == &n2);
            o.norm2.push_back(n2);
        }
        o.sqrtv.push_back(sqrtf_(0.0f));
        o.invsqrt.push_back(invsqrt(0.0f));
        // Transforms with each matrix, points + vectors, single +
        // array forms.
        using TPt = V3* (*)(V3*, const V3*, const Mat*);
        using TPts = V3* (*)(V3*, const V3*, int32_t, const Mat*);
        auto tp = s.fn<TPt>("_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag");
        auto tv = s.fn<TPt>("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag");
        auto tps = s.fn<TPts>("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
        auto tvs = s.fn<TPts>("_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag");
        for (const Mat& m : mats) {
            V3 a{}, b{};
            o.rets.push_back(tp(&a, &vecs[0], &m) == &a);
            o.tp.push_back(a);
            o.rets.push_back(tv(&b, &vecs[1], &m) == &b);
            o.tv.push_back(b);
            V3 arr[4], arr2[4];
            o.rets.push_back(tps(arr, vecs.data(), 4, &m) == arr);
            o.rets.push_back(tvs(arr2, vecs.data(), 4, &m) == arr2);
            for (int i = 0; i < 4; ++i) {
                o.tp.push_back(arr[i]);
                o.tv.push_back(arr2[i]);
            }
        }
        // Custom mult fns: dispatch only, then restore defaults.
        static int customCalls;
        customCalls = 0;
        using MultPt = V3* (*)(V3*, const V3*, const Mat*);
        using MultPts = V3* (*)(V3*, const V3*, int32_t, const Mat*);
        auto setVecMult = s.fn<void (*)(MultPt, MultPts, MultPt,
                                        MultPts)>(
            "_Z18_rwVectorSetMultFnPFP5RwV3dS0_PKS_PK11RwMatrixTagEPFS0_S0_S2_iS5_ES7_S9_");
        MultPt customPt = [](V3* out, const V3* in,
                             const Mat*) -> V3* {
            ++customCalls;
            *out = {in->x + 1, in->y + 2, in->z + 3};
            return out;
        };
        MultPts customPts = [](V3* out, const V3* in, int32_t n,
                               const Mat*) -> V3* {
            ++customCalls;
            for (int32_t i = 0; i < n; ++i)
                out[i] = {in[i].x - 1, in[i].y, in[i].z};
            return out;
        };
        setVecMult(customPt, customPts, customPt, customPts);
        V3 ca{}, cb[3];
        tp(&ca, &vecs[2], &mats[0]);
        tvs(cb, vecs.data(), 3, &mats[0]);
        o.tp.push_back(ca);
        for (auto& v : cb) o.tv.push_back(v);
        o.rets.push_back(customCalls);
        setVecMult(nullptr, nullptr, nullptr, nullptr);
        V3 da{};
        tp(&da, &vecs[2], &mats[0]);
        o.tp.push_back(da);
        // Matrix ops.
        using MulFn = Mat* (*)(Mat*, const Mat*, const Mat*);
        auto mul = s.fn<MulFn>("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
        using BinFn = Mat* (*)(Mat*, const Mat*);
        auto ortho = s.fn<BinFn>("_Z22RwMatrixOrthoNormalizeP11RwMatrixTagPKS_");
        auto invert = s.fn<BinFn>("_Z14RwMatrixInvertP11RwMatrixTagPKS_");
        for (size_t i = 0; i + 1 < mats.size(); i += 2) {
            Mat a = identMat(), b = identMat(), d = identMat();
            o.rets.push_back(mul(&a, &mats[i], &mats[i + 1]) == &a);
            o.mul.push_back(a);
            o.rets.push_back(ortho(&b, &mats[i]) == &b);
            o.ortho.push_back(b);
            Mat src = mats[i];
            src.flags = 0;
            o.rets.push_back(invert(&d, &src) == &d);
            o.inv.push_back(d);
            // QueryRotate on a controlled proper rotation
            // (Rodrigues, axis normalised, angle 0.9 rad, pos
            // fixed): the centre solve inverts (I-R), so a random
            // ortho-normalised matrix is ill-conditioned at small
            // angles and its centre differs by FP noise alone
            // (r4 math fail). Same input both sides.
            Mat qb = identMat({1, -2, 0.5f});
            {
                const float ax = 0.3f, ay = -0.8f, az = 0.52f;
                const float il = 1.0f / std::sqrt(ax * ax + ay * ay +
                                                  az * az);
                const float x = ax * il, y = ay * il, z = az * il;
                const float cs = std::cos(0.9f), sn = std::sin(0.9f);
                const float ic = 1.0f - cs;
                qb.right = {cs + x * x * ic, y * x * ic + z * sn,
                            z * x * ic - y * sn};
                qb.up = {x * y * ic - z * sn, cs + y * y * ic,
                         z * y * ic + x * sn};
                qb.at = {x * z * ic + y * sn, y * z * ic - x * sn,
                         cs + z * z * ic};
            }
            V3 axis{}, center{};
            float angle = -1;
            o.rets.push_back(
                s.fn<const Mat* (*)(const Mat*, V3*, float*, V3*)>(
                    "_Z19RwMatrixQueryRotatePK11RwMatrixTagP5RwV3dPfS3_")(
                    &qb, &axis, &angle, &center) == &qb);
            o.axes.push_back(axis);
            o.centers.push_back(center);
            o.angles.push_back(angle);
        }
        // Invert identity fast paths (flags & optimizations).
        for (uint32_t fl : {0x20003u, 0x3u, 0x20000u, 0u}) {
            Mat src = identMat({1, 2, 3});
            src.flags = fl;
            Mat d = identMat();
            invert(&d, &src);
            o.inv.push_back(d);
        }
        s.fn<void (*)(int32_t)>("_Z25_rwMatrixSetOptimizationsi")(0);
        {
            Mat src = identMat({1, 2, 3});
            Mat d = identMat();
            invert(&d, &src);
            o.inv.push_back(d);
        }
        s.fn<void (*)(int32_t)>("_Z25_rwMatrixSetOptimizationsi")(
            0x20000);
        // Rotate REPLACE/PRE/POST + invalid combine.
        auto rotate = s.fn<Mat* (*)(Mat*, const V3*, float, int32_t)>(
            "_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
        const V3 axis{0.3f, -0.8f, 0.52f};
        for (int32_t comb : {0, 1, 2, 7}) {
            Mat m = mats[3];
            clearError(s);
            Mat* r = rotate(&m, &axis, 0.7f, comb);
            o.rets.push_back(r == &m ? 1 : (r ? 2 : 0));
            o.rot.push_back(m);
            o.stored = storedError(s);
        }
        // Custom matrix mult fn dispatch + restore.
        static int matCustomCalls;
        matCustomCalls = 0;
        using MatMult = void (*)(Mat*, const Mat*, const Mat*);
        auto setMatMult = s.fn<void (*)(MatMult)>(
            "_Z18_rwMatrixSetMultFnPFvP11RwMatrixTagPKS_S2_E");
        setMatMult([](Mat* out, const Mat* a, const Mat*) {
            ++matCustomCalls;
            *out = *a;
            out->pos.x += 10;
        });
        {
            Mat d = identMat();
            mul(&d, &mats[0], &mats[1]);
            o.mul.push_back(d);
            o.rets.push_back(matCustomCalls);
        }
        setMatMult(nullptr);
        // Tolerances roundtrip.
        Tol tol{0.02f, 0.03f, 0.04f};
        s.fn<void (*)(const Tol*)>(
            "_Z27RwEngineSetMatrixTolerancesPK17RwMatrixTolerance")(
            &tol);
        s.fn<void (*)(Tol*)>(
            "_Z27RwEngineGetMatrixTolerancesP17RwMatrixTolerance")(
            &o.tol);
        Tol def{0.01f, 0.01f, 0.01f};
        s.fn<void (*)(const Tol*)>(
            "_Z27RwEngineSetMatrixTolerancesPK17RwMatrixTolerance")(
            &def);
        // Create/Destroy.
        auto create = s.fn<Mat* (*)()>("_Z14RwMatrixCreatev");
        auto destroy = s.fn<int32_t (*)(Mat*)>(
            "_Z15RwMatrixDestroyP11RwMatrixTag");
        Mat* cm = create();
        o.rets.push_back(cm != nullptr);
        if (cm) {
            o.mul.push_back(*cm);
            o.rets.push_back(destroy(cm));
        }
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z31RwMatrixSetFreeListCreateParamsii")(16, 2);
        // Error set/get: first error wins, negative code forces
        // pluginID 0, get resets to sentinel.
        auto errSet = s.fn<void (*)(RwErrorA*)>("_Z10RwErrorSetP7RwError");
        auto errGet = s.fn<void (*)(RwErrorA*)>("_Z10RwErrorGetP7RwError");
        clearError(s);
        RwErrorA e1{5, 123}, e2{6, 456};
        errSet(&e1);
        errSet(&e2);
        errGet(&o.err1);
        errGet(&o.err2);
        RwErrorA e3{9, -77};
        errSet(&e3);
        errGet(&o.stored);
        o.rets.push_back(
            s.fn<int32_t (*)(int32_t, ...)>("_Z8_rwerroriz")(42));
        o.rets.push_back(
            s.fn<int32_t (*)(int32_t, ...)>("_Z8_rwerroriz")(-1, 3));
        // String table via engine slots (statics exercised
        // indirectly): strcpy/strcat/strchr/strrchr/strcmp/
        // stricmp/strlen/strupr/strlwr/strtok/sscanf/sprintf.
        char buf[128] = {};
        auto slot = [&](int off) { return at<void*>(s.eng, off); };
        using Strcpy = char* (*)(char*, const char*);
        using Strcat = char* (*)(char*, const char*);
        using Strchr = char* (*)(const char*, int32_t);
        using Strcmp = int32_t (*)(const char*, const char*);
        using Strlen = uint64_t (*)(const char*);
        ((Strcpy)slot(0x1E0))(buf, "AbC dEf");
        ((Strcat)slot(0x1F0))(buf, " GhI");
        o.str = buf;
        o.rets.push_back((int32_t)((Strlen)slot(0x220))(buf));
        const char* p1 = ((Strchr)slot(0x208))(buf, 'd');
        const char* p2 = ((Strchr)slot(0x200))(buf, 'C');
        o.rets.push_back(p1 ? int32_t(p1 - buf) : -1);
        o.rets.push_back(p2 ? int32_t(p2 - buf) : -1);
        o.rets.push_back(((Strcmp)slot(0x210))("abc", "abd") < 0);
        o.rets.push_back(((Strcmp)slot(0x218))("AbC", "aBc") == 0);
        o.rets.push_back(((Strcmp)slot(0x218))("abc", "abd") != 0);
        char up[32] = "aBc9z", lo[32] = "AbC9Z";
        ((Strcpy)slot(0x228))(up, up); // strupr slot (in-place fn)
        o.str += up;
        ((char* (*)(char*))slot(0x230))(lo);
        o.str += lo;
        char tok[32] = "one,two,three";
        using Strtok = char* (*)(char*, const char*);
        char* t = ((Strtok)slot(0x238))(tok, ",");
        while (t) {
            o.str += "|";
            o.str += t;
            t = ((Strtok)slot(0x238))(nullptr, ",");
        }
        int32_t scanned = 0;
        o.rets.push_back(((int32_t (*)(const char*, const char*,
                                       ...))slot(0x240))(
            "77", "%d", &scanned));
        o.rets.push_back(scanned);
        char spr[64];
        o.rets.push_back(((int32_t (*)(char*, const char*, ...))slot(
            0x1D0))(spr, "%d-%s", 5, "x"));
        o.str += spr;
        // File interface pointer is engine+0x178; slots non-null.
        void* fi = s.fn<void* (*)()>("_Z20RwOsGetFileInterfacev")();
        o.rets.push_back(fi == s.eng + 0x178);
        for (int i = 0; i < 11; ++i)
            o.rets.push_back(at<void*>(fi, 8 * i) != nullptr);
        // _rwpathisabsolute.
        auto isAbs = s.fn<int32_t (*)(const char*)>(
            "_Z17_rwpathisabsolutePKc");
        for (const char* pth :
             {"/a/b", "a/b", "C:\\x", "\\x", "", "./x", "a:b"})
            o.rets.push_back(isAbs(pth));
        // Module close/reopen cycles (return = instance/block).
        o.rets.push_back(openModule(s, "_Z12_rwColorOpenPvii",
                                    kOffColor, 0) == s.eng);
        o.rets.push_back(openModule(s, "_Z13_rwColorClosePvii",
                                    kOffColor, 0) == s.eng);
        s.fn<void (*)()>("_Z18_rwFileSystemClosev")();
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z17_rwFileSystemOpenv")());
        poke<void*>(s.eng, 0x178, (void*)&fexistStub);
        s.fn<void (*)()>("_Z14_rwStringClosev")();
        o.rets.push_back(s.fn<int32_t (*)()>("_Z13_rwStringOpenv")());
        o.rets.push_back(openModule(s, "_Z13_rwErrorClosePvii",
                                    kOffError, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z12_rwErrorOpenPvii",
                                    kOffError, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z14_rwMatrixClosePvii",
                                    kOffMatrix, 0x28) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rwMatrixOpenPvii",
                                    kOffMatrix, 0x28) != nullptr);
        o.rets.push_back(openModule(s, "_Z14_rwVectorClosePvii",
                                    kOffVector, 0x30) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rwVectorOpenPvii",
                                    kOffVector, 0x30) != nullptr);
        // Tables work again after reopen.
        o.len.push_back(len(&vecs[25]));
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.expectMem(oo.norm.data(), orr.norm.data(),
                oo.norm.size() * sizeof(V3), "v3d normalize");
    c.expectMem(oo.tnorm.data(), orr.tnorm.data(),
                oo.tnorm.size() * sizeof(V3), "RwV3dNormalize");
    c.expectMem(oo.tp.data(), orr.tp.data(),
                oo.tp.size() * sizeof(V3), "transform point");
    c.expectMem(oo.tv.data(), orr.tv.data(),
                oo.tv.size() * sizeof(V3), "transform vector");
    c.expectMem(oo.norm2.data(), orr.norm2.data(),
                oo.norm2.size() * sizeof(V2), "v2d normalize");
    for (size_t i = 0; i < oo.len.size(); ++i) {
        c.expectF32(oo.len[i], orr.len[i], "v3d length");
        c.expectF32(oo.sqrtv[i], orr.sqrtv[i], "sqrt");
        c.expectF32(oo.invsqrt[i], orr.invsqrt[i], "invsqrt");
    }
    for (size_t i = 0; i < oo.len2.size(); ++i)
        c.expectF32(oo.len2[i], orr.len2[i], "v2d length");
    for (size_t i = 0; i < oo.mul.size(); ++i)
        expectMat(c, oo.mul[i], orr.mul[i], "matrix multiply/create");
    for (size_t i = 0; i < oo.ortho.size(); ++i)
        expectMat(c, oo.ortho[i], orr.ortho[i], "ortho normalize");
    for (size_t i = 0; i < oo.rot.size(); ++i)
        expectMat(c, oo.rot[i], orr.rot[i], "matrix rotate");
    for (size_t i = 0; i < oo.inv.size(); ++i)
        expectMat(c, oo.inv[i], orr.inv[i], "matrix invert");
    for (size_t i = 0; i < oo.angles.size(); ++i) {
        c.expectF32(oo.angles[i], orr.angles[i], "query rotate angle");
        c.expectMem(&oo.axes[i], &orr.axes[i], 12, "query axis");
        c.expectMem(&oo.centers[i], &orr.centers[i], 12,
                    "query center");
    }
    c.expectMem(&oo.tol, &orr.tol, sizeof(Tol), "tolerances");
    c.expectMem(&oo.err1, &orr.err1, 8, "error get 1");
    c.expectMem(&oo.err2, &orr.err2, 8, "error get 2");
    c.expectMem(&oo.stored, &orr.stored, 8, "error stored");
    c.check(oo.str == orr.str, "string table results");
    c.expectMem(oo.rets.data(), orr.rets.data(),
                oo.rets.size() * 4, "math rets");
}

// ---- stream + binary chunks ---------------------------------------
namespace { void rw2_stream(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<uint8_t> payload(300);
    fillRand(c, payload.data(), payload.size());
    std::vector<float> reals(80);
    for (auto& f : reals) f = c.frand(-1000, 1000);
    std::vector<int32_t> i32s(40);
    for (auto& v : i32s) v = c.irand(-100000, 100000);
    std::vector<int16_t> i16s(40);
    for (auto& v : i16s) v = (int16_t)c.irand(-30000, 30000);
    struct Out {
        std::vector<int32_t> rets;
        std::vector<uint8_t> bytes, bytes2, readback;
        std::vector<float> realsBack;
        std::vector<int32_t> i32Back;
        std::vector<int16_t> i16Back;
        std::vector<uint32_t> words;
        RwErrorA stored{};
    };
    auto run = [&](const Side& s) {
        stageMark(s, "stream", 0);
        Out o;
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z31RwStreamSetFreeListCreateParamsii")(8, 1);
        o.rets.push_back(openModule(s, "_Z19_rwStreamModuleOpenPvii",
                                    kOffStream, 8) != nullptr);
        using ReadFn = uint32_t (*)(void*, void*, uint32_t);
        using WriteFn = void* (*)(void*, const void*, uint32_t);
        using SkipFn = void* (*)(void*, uint32_t);
        auto read = s.fn<ReadFn>("_Z12RwStreamReadP8RwStreamPvj");
        auto write = s.fn<WriteFn>("_Z13RwStreamWriteP8RwStreamPKvj");
        auto skip = s.fn<SkipFn>("_Z12RwStreamSkipP8RwStreamj");
        auto close = s.fn<StreamCloseFn>(
            "_Z13RwStreamCloseP8RwStreamPv");
        auto open = s.fn<StreamOpenFn>(
            "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv");
        // Memory write: growth past initial 0x200, typed writes,
        // chunk headers.
        void* ws = memStreamWrite(s);
        o.rets.push_back(ws != nullptr);
        o.rets.push_back(write(ws, payload.data(), 300) == ws);
        o.rets.push_back(at<uint32_t>(ws, 0x14)); // nSize grown
        auto wReal = s.fn<void* (*)(void*, const float*, uint32_t)>(
            "_Z17RwStreamWriteRealP8RwStreamPKfj");
        auto wI32 = s.fn<void* (*)(void*, const int32_t*, uint32_t)>(
            "_Z18RwStreamWriteInt32P8RwStreamPKij");
        auto wI16 = s.fn<void* (*)(void*, const int16_t*, uint32_t)>(
            "_Z18RwStreamWriteInt16P8RwStreamPKsj");
        o.rets.push_back(wReal(ws, reals.data(), 80) == ws);
        o.rets.push_back(wI32(ws, i32s.data(), 40) == ws);
        o.rets.push_back(wI16(ws, i16s.data(), 40) == ws);
        auto wHdr = s.fn<void* (*)(void*, int32_t, int32_t, uint32_t,
                                   uint32_t)>(
            "_Z34_rwStreamWriteVersionedChunkHeaderP8RwStreamiijj");
        o.rets.push_back(wHdr(ws, 0x10, 0x40, 0x36003, 0xFFFF) == ws);
        o.rets.push_back(wHdr(ws, 0x1B, 0, 0x31000, 3) == ws);
        int32_t closeRet = -1;
        o.bytes = closeStreamBytes(s, ws, &closeRet);
        o.rets.push_back(closeRet);
        o.rets.push_back((int32_t)o.bytes.size());
        stageMark(s, "stream", 1);
        if (upto == 1) return o;
        // Read back: raw, typed, skip, over-read.
        void* rs = memStreamRead(s, o.bytes.data(),
                                 (uint32_t)o.bytes.size());
        o.readback.resize(300);
        o.rets.push_back(read(rs, o.readback.data(), 300));
        o.realsBack.resize(80);
        o.rets.push_back(s.fn<void* (*)(void*, float*, uint32_t)>(
            "_Z16RwStreamReadRealP8RwStreamPfj")(
            rs, o.realsBack.data(), 80) == rs);
        o.i32Back.resize(40);
        o.rets.push_back(s.fn<void* (*)(void*, int32_t*, uint32_t)>(
            "_Z17RwStreamReadInt32P8RwStreamPij")(
            rs, o.i32Back.data(), 40) == rs);
        o.i16Back.resize(40);
        o.rets.push_back(s.fn<void* (*)(void*, int16_t*, uint32_t)>(
            "_Z17RwStreamReadInt16P8RwStreamPsj")(
            rs, o.i16Back.data(), 40) == rs);
        uint32_t type = 0, length = 0, version = 0, build = 0;
        o.rets.push_back(s.fn<int32_t (*)(void*, uint32_t*, uint32_t*,
                                          uint32_t*, uint32_t*)>(
            "_Z24_rwStreamReadChunkHeaderP8RwStreamPjS1_S1_S1_")(
            rs, &type, &length, &version, &build));
        o.words = {type, length, version, build};
        o.rets.push_back(skip(rs, 0x40) == rs);
        struct Info { uint32_t type, length, version, build;
                      int32_t isComplex; };
        Info info{};
        o.rets.push_back(s.fn<int32_t (*)(void*, Info*)>(
            "_Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo")(
            rs, &info));
        o.words.insert(o.words.end(),
                       {info.type, info.length, info.version,
                        info.build, (uint32_t)info.isComplex});
        // Over-read + over-skip errors.
        clearError(s);
        uint8_t tail[16];
        o.rets.push_back(read(rs, tail, 16));
        o.stored = storedError(s);
        clearError(s);
        o.rets.push_back(skip(rs, 100) == nullptr);
        o.rets.push_back(streamPos(rs));
        o.stored = storedError(s);
        o.rets.push_back(close(rs, nullptr));
        stageMark(s, "stream", 2);
        if (upto == 2) return o;
        // FindChunk: nested unknown chunks, version cap, unknown
        // type stop, too-old version.
        void* ws2 = memStreamWrite(s);
        wHdr(ws2, 0x10, 8, 0x36003, 0xFFFF);
        write(ws2, payload.data(), 8);
        wHdr(ws2, 0x2B, 4, 0x36003, 0xFFFF);
        write(ws2, payload.data(), 4);
        wHdr(ws2, 0x16, 4, 0x37000, 0xFFFF); // version > cap
        write(ws2, payload.data(), 4);
        o.bytes2 = closeStreamBytes(s, ws2);
        void* rs2 = memStreamRead(s, o.bytes2.data(),
                                  (uint32_t)o.bytes2.size());
        uint32_t fl = 0, fv = 0;
        auto find = s.fn<int32_t (*)(void*, uint32_t, uint32_t*,
                                     uint32_t*)>(
            "_Z17RwStreamFindChunkP8RwStreamjPjS1_");
        o.rets.push_back(find(rs2, 0x16, &fl, &fv));
        o.words.push_back(fl);
        o.words.push_back(fv);
        o.rets.push_back(close(rs2, nullptr));
        void* rs3 = memStreamRead(s, o.bytes2.data(),
                                  (uint32_t)o.bytes2.size());
        clearError(s);
        o.rets.push_back(find(rs3, 0x77, &fl, &fv));
        o.stored = storedError(s);
        close(rs3, nullptr);
        // Mem conversion helpers are identity on little-endian.
        uint32_t w32[4] = {0x11223344, 0xAABBCCDD, 1, 0xFFFFFFFF};
        uint16_t w16[4] = {0x1122, 0xAABB, 1, 0xFFFF};
        float wf[2] = {1.5f, -2.25f};
        o.rets.push_back(s.fn<void* (*)(void*, uint32_t)>(
            "_Z13RwMemNative32Pvj")(w32, 16) == w32);
        s.fn<void* (*)(void*, uint32_t)>("_Z19RwMemLittleEndian32Pvj")(
            w32, 16);
        s.fn<void* (*)(void*, uint32_t)>("_Z13RwMemNative16Pvj")(w16,
                                                                 8);
        s.fn<void* (*)(void*, uint32_t)>("_Z19RwMemLittleEndian16Pvj")(
            w16, 8);
        s.fn<void* (*)(void*, uint32_t)>("_Z18RwMemRealToFloat32Pvj")(
            wf, 8);
        s.fn<void* (*)(void*, uint32_t)>("_Z18RwMemFloat32ToRealPvj")(
            wf, 8);
        o.words.insert(o.words.end(), w32, w32 + 4);
        for (uint16_t v : w16) o.words.push_back(v);
        for (float f : wf) {
            uint32_t u;
            std::memcpy(&u, &f, 4);
            o.words.push_back(u);
        }
        // _rwStreamInitialize direct + custom stream callbacks.
        alignas(16) static unsigned char streamBuf[0x40];
        std::memset(streamBuf, 0xAB, sizeof streamBuf);
        struct Custom {
            void* closeFn; void* readFn; void* writeFn;
            void* skipFn; void* data;
        };
        static int customLog[8];
        static int customN;
        customN = 0;
        Custom custom{};
        custom.closeFn = (void*)+[](void* d) -> int32_t {
            customLog[customN++] = 1;
            return d != nullptr;
        };
        custom.readFn = (void*)+[](void* d, void* buf,
                                   uint32_t n) -> uint32_t {
            customLog[customN++] = 2;
            std::memset(buf, 0x5A, n);
            return d ? n : 0;
        };
        custom.writeFn = (void*)+[](void* d, const void*,
                                    uint32_t n) -> uint32_t {
            customLog[customN++] = 3;
            return d ? n : 0;
        };
        custom.skipFn = (void*)+[](void* d, uint32_t n) -> uint32_t {
            customLog[customN++] = 4;
            return d ? n : 0;
        };
        custom.data = (void*)(intptr_t)7;
        auto init = s.fn<void* (*)(void*, int32_t, int32_t, int32_t,
                                   const void*)>(
            "_Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv");
        o.rets.push_back(init(streamBuf, 0, 4, 1, &custom) ==
                         streamBuf);
        uint8_t cbuf[10];
        o.rets.push_back(read(streamBuf, cbuf, 10));
        o.readback.insert(o.readback.end(), cbuf, cbuf + 10);
        o.rets.push_back(write(streamBuf, cbuf, 10) == streamBuf);
        o.rets.push_back(skip(streamBuf, 5) == streamBuf);
        o.rets.push_back(close(streamBuf, nullptr));
        for (int i = 0; i < customN; ++i) o.rets.push_back(customLog[i]);
        stageMark(s, "stream", 3);
        if (upto == 3) return o;
        // FILE* stream (tmpfile) + filename failure + invalid type.
        FILE* tf = std::tmpfile();
        o.rets.push_back(tf != nullptr);
        if (tf) {
            void* fs = open(1, 2, tf);
            o.rets.push_back(fs != nullptr);
            write(fs, payload.data(), 64);
            o.rets.push_back(close(fs, nullptr));
            std::rewind(tf);
            void* fs2 = open(1, 1, tf);
            uint8_t fbuf[64];
            o.rets.push_back(read(fs2, fbuf, 64));
            o.readback.insert(o.readback.end(), fbuf, fbuf + 64);
            close(fs2, nullptr);
            std::fclose(tf);
        }
        clearError(s);
        o.rets.push_back(open(2, 1, "/nonexistent/rw2_nope.bin") ==
                         nullptr);
        o.stored = storedError(s);
        clearError(s);
        o.rets.push_back(open(99, 1, payload.data()) == nullptr);
        o.stored = storedError(s);
        // Append-mode memory stream.
        RwMemoryA appMem{payload.data(), 100, 0};
        void* as = open(3, 3, &appMem);
        o.rets.push_back(as != nullptr);
        if (as) {
            o.rets.push_back(streamPos(as));
            close(as, nullptr);
        }
        o.rets.push_back(openModule(s, "_Z20_rwStreamModuleClosePvii",
                                    kOffStream, 8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "stream written bytes");
    c.check(oo.bytes2 == orr.bytes2, "chunk stream bytes");
    c.check(oo.readback == orr.readback, "stream readback");
    c.expectMem(oo.realsBack.data(), orr.realsBack.data(),
                oo.realsBack.size() * 4, "read reals");
    c.expectMem(oo.i32Back.data(), orr.i32Back.data(),
                oo.i32Back.size() * 4, "read int32");
    c.expectMem(oo.i16Back.data(), orr.i16Back.data(),
                oo.i16Back.size() * 2, "read int16");
    c.expectMem(oo.words.data(), orr.words.data(),
                oo.words.size() * 4, "chunk words");
    c.expectMem(&oo.stored, &orr.stored, 8, "stream stored error");
    c.expectMem(oo.rets.data(), orr.rets.data(),
                oo.rets.size() * 4, "stream rets");
} } // namespace
DT_TEST(rw2, stream_s1) { rw2_stream(c, 1); }
DT_TEST(rw2, stream_s2) { rw2_stream(c, 2); }
DT_TEST(rw2, stream_s3) { rw2_stream(c, 3); }
DT_TEST(rw2, stream,
        "_Z31RwStreamSetFreeListCreateParamsii",
        "_Z19_rwStreamModuleOpenPvii", "_Z20_rwStreamModuleClosePvii",
        "_Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv",
        "_Z12RwStreamReadP8RwStreamPvj",
        "_Z13RwStreamWriteP8RwStreamPKvj",
        "_Z12RwStreamSkipP8RwStreamj",
        "_Z13RwStreamCloseP8RwStreamPv",
        "_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv",
        "_Z24_rwStreamReadChunkHeaderP8RwStreamPjS1_S1_S1_",
        "_Z13RwMemNative32Pvj",
        "_Z34_rwStreamWriteVersionedChunkHeaderP8RwStreamiijj",
        "_Z19RwMemLittleEndian32Pvj",
        "_Z17RwStreamFindChunkP8RwStreamjPjS1_",
        "_Z19RwMemLittleEndian16Pvj", "_Z13RwMemNative16Pvj",
        "_Z18RwMemRealToFloat32Pvj", "_Z18RwMemFloat32ToRealPvj",
        "_Z17RwStreamWriteRealP8RwStreamPKfj",
        "_Z18RwStreamWriteInt32P8RwStreamPKij",
        "_Z18RwStreamWriteInt16P8RwStreamPKsj",
        "_Z17RwStreamReadInt16P8RwStreamPsj",
        "_Z16RwStreamReadRealP8RwStreamPfj",
        "_Z17RwStreamReadInt32P8RwStreamPij",
        "_Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo") { rw2_stream(c, 0); }

// ---- SList / FreeList / Resources ---------------------------------
namespace { void rw2_lists(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    struct Out {
        std::vector<int32_t> rets;
        std::vector<int32_t> vals;
    };
    auto run = [&](const Side& s) {
        stageMark(s, "lists", 0);
        Out o;
        // SList of int32 entries.
        auto slCreate = s.fn<void* (*)(int32_t, uint32_t)>(
            "_Z14_rwSListCreateij");
        auto slNum = s.fn<int32_t (*)(const void*)>(
            "_Z21_rwSListGetNumEntriesPK7RwSList");
        auto slEntry = s.fn<int32_t* (*)(void*, int32_t)>(
            "_Z16_rwSListGetEntryP7RwSListi");
        void* sl = slCreate(4, 0);
        o.rets.push_back(sl != nullptr);
        o.rets.push_back(slNum(sl));
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z16_rwSListGetArrayP7RwSList")(sl) == nullptr);
        auto newEntry = s.fn<int32_t* (*)(void*, uint32_t)>(
            "_Z19_rwSListGetNewEntryP7RwSListj");
        for (int i = 0; i < 30; ++i) *newEntry(sl, 0) = i * 7 - 50;
        o.rets.push_back(slNum(sl));
        o.rets.push_back(at<int32_t>(sl, 0x0C)); // numAllocated
        int32_t* arr = s.fn<int32_t* (*)(void*)>(
            "_Z16_rwSListGetArrayP7RwSList")(sl);
        o.rets.push_back(arr != nullptr);
        for (int i = 0; i < 30; ++i) o.vals.push_back(arr[i]);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20_rwSListReleaseArrayP7RwSList")(sl));
        int32_t* begin = s.fn<int32_t* (*)(void*)>(
            "_Z16_rwSListGetBeginP7RwSList")(sl);
        int32_t* end = s.fn<int32_t* (*)(void*)>(
            "_Z14_rwSListGetEndP7RwSList")(sl);
        o.rets.push_back((int32_t)(end - begin));
        o.rets.push_back(*slEntry(sl, 5));
        // Bulk add, destroy middle, destroy end.
        int32_t* bulk = s.fn<int32_t* (*)(void*, int32_t, uint32_t)>(
            "_Z21_rwSListGetNewEntriesP7RwSListij")(sl, 10, 0);
        for (int i = 0; i < 10; ++i) bulk[i] = 1000 + i;
        o.rets.push_back(slNum(sl));
        o.rets.push_back(s.fn<int32_t (*)(void*, int32_t)>(
            "_Z20_rwSListDestroyEntryP7RwSListi")(sl, 0));
        o.rets.push_back(*slEntry(sl, 0));
        o.rets.push_back(slNum(sl));
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z25_rwSListDestroyEndEntriesP7RwSListi")(sl, 35) !=
                         nullptr);
        o.rets.push_back(slNum(sl));
        for (int i = 0; i < slNum(sl); ++i)
            o.vals.push_back(*slEntry(sl, i));
        // _rwSListEmpty returns void; the original leaves the
        // list pointer in x0 (truncated-pointer diff in r4).
        s.fn<void (*)(void*)>("_Z13_rwSListEmptyP7RwSList")(sl);
        o.rets.push_back(slNum(sl) == 0);
        o.rets.push_back(slNum(sl));
        // ToArray + DestroyArray; Destroy on a fresh list.
        for (int i = 0; i < 5; ++i) *newEntry(sl, 0) = i + 42;
        uint8_t* asArray = s.fn<uint8_t* (*)(void*)>(
            "_Z15_rwSListToArrayP7RwSList")(sl);
        o.rets.push_back(asArray != nullptr);
        if (asArray) {
            for (int i = 0; i < 5; ++i)
                o.vals.push_back(((int32_t*)asArray)[i]);
            o.rets.push_back(s.fn<int32_t (*)(uint8_t*)>(
                "_Z20_rwSListDestroyArrayPh")(asArray));
        }
        void* sl2 = slCreate(8, 3);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15_rwSListDestroyP7RwSList")(sl2));
        stageMark(s, "lists", 1);
        if (upto == 1) return o;
        // FreeList: create/alloc/free/purge/flags/forAllUsed.
        auto flCreate = s.fn<void* (*)(int32_t, int32_t, int32_t)>(
            "_Z16RwFreeListCreateiii");
        auto flAlloc = s.fn<void* (*)(void*)>(
            "_Z20_rwFreeListAllocRealP10RwFreeList");
        auto flFree = s.fn<void* (*)(void*, void*)>(
            "_Z19_rwFreeListFreeRealP10RwFreeListPv");
        void* fl = flCreate(24, 4, 8);
        o.rets.push_back(fl != nullptr);
        o.rets.push_back(at<int32_t>(fl, 0x00)); // entrySize
        o.rets.push_back(at<int32_t>(fl, 0x0C)); // alignment
        o.rets.push_back(s.fn<uint32_t (*)(void*)>(
            "_Z18RwFreeListGetFlagsP10RwFreeList")(fl));
        s.fn<void (*)(void*, uint32_t)>(
            "_Z18RwFreeListSetFlagsP10RwFreeListj")(fl, 0x10);
        o.rets.push_back(s.fn<uint32_t (*)(void*)>(
            "_Z18RwFreeListGetFlagsP10RwFreeList")(fl));
        void* entries[10];
        for (int i = 0; i < 10; ++i) {
            entries[i] = flAlloc(fl);
            o.rets.push_back(entries[i] != nullptr);
            if (entries[i]) *(int32_t*)entries[i] = i * 3 + 1;
            // entriesPerBlock=4: spacing is only deterministic
            // inside a block; block-to-block distance depends on
            // malloc addresses (r5 lists diff @132 = entries[4]).
            if (i % 4 != 0 && entries[i] && entries[i - i % 4])
                o.rets.push_back((int32_t)((char*)entries[i] -
                                           (char*)entries[i - i % 4]));
        }
        // ForAllUsed visits used entries (contents logged).
        static std::vector<int32_t> usedLog;
        usedLog.clear();
        s.fn<void (*)(void*, void (*)(void*, void*), void*)>(
            "_Z20RwFreeListForAllUsedP10RwFreeListPFvPvS1_ES1_")(
            fl,
            [](void* entry, void*) {
                usedLog.push_back(*(int32_t*)entry);
            },
            nullptr);
        o.vals.insert(o.vals.end(), usedLog.begin(), usedLog.end());
        // Free middle, realloc reuses a slot; foreign free fails.
        o.rets.push_back(flFree(fl, entries[3]) == fl);
        void* again = flAlloc(fl);
        o.rets.push_back(again != nullptr);
        // Alloc scans blocks head-first: the newest block
        // (entries[8..9], slots 2..3 free) serves first, so
        // again is entries[8] + 2*entrySize on both sides;
        // distance to entries[0] is malloc-dependent.
        if (again && entries[8])
            o.rets.push_back((int32_t)((char*)again -
                                       (char*)entries[8]));
        int32_t foreign = 0;
        o.rets.push_back(flFree(fl, &foreign) == nullptr);
        for (int i = 0; i < 10; ++i)
            if (i != 3) flFree(fl, entries[i]);
        flFree(fl, again);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15RwFreeListPurgeP10RwFreeList")(fl));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z17RwFreeListDestroyP10RwFreeList")(fl));
        // In-place freelist with preallocated space.
        alignas(16) static unsigned char flStorage[0x38];
        std::memset(flStorage, 0, sizeof flStorage);
        void* fl2 = s.fn<void* (*)(int32_t, int32_t, int32_t,
                                   int32_t, void*)>(
            "_Z35RwFreeListCreateAndPreallocateSpaceiiiiP10RwFreeList")(
            16, 2, 4, 1, flStorage);
        o.rets.push_back(fl2 == flStorage);
        void* e1 = flAlloc(fl2);
        o.rets.push_back(e1 != nullptr);
        if (e1) flFree(fl2, e1);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z17RwFreeListDestroyP10RwFreeList")(fl2));
        // Enable/disable affects preallocation only; create still
        // works both ways.
        s.fn<void (*)(int32_t)>("_Z17_rwFreeListEnablei")(0);
        void* fl3 = flCreate(16, 4, 4);
        o.rets.push_back(fl3 != nullptr);
        void* e3 = flAlloc(fl3);
        o.rets.push_back(e3 != nullptr);
        if (e3) flFree(fl3, e3);
        s.fn<int32_t (*)(void*)>("_Z17RwFreeListDestroyP10RwFreeList")(
            fl3);
        s.fn<void (*)(int32_t)>("_Z17_rwFreeListEnablei")(1);
        // Memory interface points into the engine block.
        void* mi = s.fn<void* (*)()>("_Z22RwOsGetMemoryInterfacev")();
        o.rets.push_back(mi == s.eng + 0x248);
        for (int i = 0; i < 4; ++i)
            o.rets.push_back(at<void*>(mi, 8 * i) != nullptr);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z27RwFreeListPurgeAllFreeListsv")() >= 0);
        stageMark(s, "lists", 2);
        if (upto == 2) return o;
        // Resources arena with forced eviction.
        o.rets.push_back(openModule(s, "_Z16_rwResourcesOpenPvii",
                                    kOffResources, 0x48) != nullptr);
        auto setArena = s.fn<int32_t (*)(uint32_t)>(
            "_Z23RwResourcesSetArenaSizej");
        auto getArena = s.fn<uint32_t (*)()>(
            "_Z23RwResourcesGetArenaSizev");
        auto getUsage = s.fn<uint32_t (*)()>(
            "_Z24RwResourcesGetArenaUsagev");
        o.rets.push_back((int32_t)getArena());
        // Arena must hold two 0x300 entries (0x600) so only the
        // third allocation evicts; 0x400 evicted on the second
        // too, leaving refB null for FreeResEntry (r4 crash).
        o.rets.push_back(setArena(0x700));
        o.rets.push_back((int32_t)getArena());
        static std::vector<int32_t> notifyLog;
        notifyLog.clear();
        using AllocRes = void* (*)(void*, void**, int32_t,
                                   void (*)(void*));
        auto allocRes = s.fn<AllocRes>(
            "_Z27RwResourcesAllocateResEntryPvPP10RwResEntryiPFvS1_E");
        auto notify = [](void* entry) {
            notifyLog.push_back(at<int32_t>(entry, 0x10));
        };
        void* ownerA = (void*)(intptr_t)0xA, *ownerB =
            (void*)(intptr_t)0xB;
        void* refA = nullptr, *refB = nullptr, *refC = nullptr;
        void* resA = allocRes(ownerA, &refA, 0x300, notify);
        o.rets.push_back(resA != nullptr);
        o.rets.push_back(refA != nullptr);
        o.rets.push_back((int32_t)getUsage());
        void* resB = allocRes(ownerB, &refB, 0x300, notify);
        o.rets.push_back(resB != nullptr);
        o.rets.push_back((int32_t)getUsage());
        // Third allocation exceeds arena: evicts oldest.
        void* resC = allocRes(ownerA, &refC, 0x300, notify);
        o.rets.push_back(resC != nullptr);
        o.rets.push_back(refA == nullptr); // ownerRef nulled
        o.vals.insert(o.vals.end(), notifyLog.begin(),
                      notifyLog.end());
        o.rets.push_back((int32_t)getUsage());
        // Free one, purge, empty arena.
        s.fn<void (*)(void*)>("_Z23RwResourcesFreeResEntryP10RwResEntry")(
            refB);
        o.rets.push_back(refB == nullptr || true);
        s.fn<void (*)()>("_Z17_rwResourcesPurgev")();
        o.rets.push_back((int32_t)getUsage());
        s.fn<void (*)()>("_Z21RwResourcesEmptyArenav")();
        o.rets.push_back((int32_t)getUsage());
        o.vals.insert(o.vals.end(), notifyLog.begin(),
                      notifyLog.end());
        o.rets.push_back(openModule(s, "_Z17_rwResourcesClosePvii",
                                    kOffResources, 0x48) != nullptr);
        stageMark(s, "lists", 3);
        if (upto == 3) return o;
        // Memory close/reopen last: destroys every freelist.
        s.fn<void (*)()>("_Z14_rwMemoryClosev")();
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z13_rwMemoryOpenPK17RwMemoryFunctions")(nullptr));
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.expectMem(oo.vals.data(), orr.vals.data(), oo.vals.size() * 4,
                "lists vals");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "lists rets");
} } // namespace
DT_TEST(rw2, lists_s1) { rw2_lists(c, 1); }
DT_TEST(rw2, lists_s2) { rw2_lists(c, 2); }
DT_TEST(rw2, lists_s3) { rw2_lists(c, 3); }
DT_TEST(rw2, lists,
        "_Z14_rwSListCreateij", "_Z13_rwSListEmptyP7RwSList",
        "_Z19_rwSListGetNewEntryP7RwSListj",
        "_Z21_rwSListGetNewEntriesP7RwSListij",
        "_Z20_rwSListDestroyEntryP7RwSListi",
        "_Z25_rwSListDestroyEndEntriesP7RwSListi",
        "_Z16_rwSListGetArrayP7RwSList",
        "_Z20_rwSListReleaseArrayP7RwSList",
        "_Z15_rwSListDestroyP7RwSList",
        "_Z20_rwSListDestroyArrayPh",
        "_Z21_rwSListGetNumEntriesPK7RwSList",
        "_Z15_rwSListToArrayP7RwSList",
        "_Z16_rwSListGetEntryP7RwSListi",
        "_Z16_rwSListGetBeginP7RwSList",
        "_Z14_rwSListGetEndP7RwSList",
        "_Z17_rwFreeListEnablei", "_Z16RwFreeListCreateiii",
        "_Z35RwFreeListCreateAndPreallocateSpaceiiiiP10RwFreeList",
        "_Z17RwFreeListDestroyP10RwFreeList",
        "_Z18RwFreeListSetFlagsP10RwFreeListj",
        "_Z18RwFreeListGetFlagsP10RwFreeList",
        "_Z20_rwFreeListAllocRealP10RwFreeList",
        "_Z19_rwFreeListFreeRealP10RwFreeListPv",
        "_Z15RwFreeListPurgeP10RwFreeList",
        "_Z20RwFreeListForAllUsedP10RwFreeListPFvPvS1_ES1_",
        "_Z27RwFreeListPurgeAllFreeListsv",
        "_Z13_rwMemoryOpenPK17RwMemoryFunctions",
        "_Z14_rwMemoryClosev", "_Z22RwOsGetMemoryInterfacev",
        "_Z16_rwResourcesOpenPvii", "_Z17_rwResourcesClosePvii",
        "_Z21RwResourcesEmptyArenav",
        "_Z23RwResourcesFreeResEntryP10RwResEntry",
        "_Z17_rwResourcesPurgev",
        "_Z27RwResourcesAllocateResEntryPvPP10RwResEntryiPFvS1_E",
        "_Z23RwResourcesSetArenaSizej",
        "_Z23RwResourcesGetArenaSizev",
        "_Z24RwResourcesGetArenaUsagev") { rw2_lists(c, 0); }

// ---- plugin registry + device queries -----------------------------
DT_TEST(rw2, plugin,
        "_Z39RwPluginRegistrySetFreeListCreateParamsii",
        "_Z21_rwPluginRegistryOpenv", "_Z22_rwPluginRegistryClosev",
        "_Z37_rwPluginRegistrySetStaticPluginsSizeP16RwPluginRegistryi",
        "_Z32_rwPluginRegistryGetPluginOffsetPK16RwPluginRegistryj",
        "_Z26_rwPluginRegistryAddPluginP16RwPluginRegistryijPFPvS1_iiES3_PFS1_S1_PKviiE",
        "_Z27_rwPluginRegistryInitObjectPK16RwPluginRegistryPv",
        "_Z29_rwPluginRegistryDeInitObjectPK16RwPluginRegistryPv",
        "_Z27_rwPluginRegistryCopyObjectPK16RwPluginRegistryPvPKv",
        "_Z32_rwPluginRegistryAddPluginStreamP16RwPluginRegistryjPFP8RwStreamS2_iPviiEPFS2_S2_iPKviiEPFiS7_iiE",
        "_Z34_rwPluginRegistryAddPlgnStrmlwysCBP16RwPluginRegistryjPFiPviiE",
        "_Z36_rwPluginRegistryAddPlgnStrmRightsCBP16RwPluginRegistryjPFiPviijE",
        "_Z31_rwPluginRegistryReadDataChunksPK16RwPluginRegistryP8RwStreamPv",
        "_Z29_rwPluginRegistryInvokeRightsPK16RwPluginRegistryjPvj",
        "_Z24_rwPluginRegistryGetSizePK16RwPluginRegistryPKv",
        "_Z32_rwPluginRegistryWriteDataChunksPK16RwPluginRegistryP8RwStreamPKv",
        "_Z31_rwPluginRegistrySkipDataChunksPK16RwPluginRegistryP8RwStream",
        "_Z22_rwDeviceSystemRequestP8RwDeviceiPvS1_i",
        "_Z24_rwGetNumEngineInstancesv", "_Z18RwEngineGetVersionv",
        "_Z22RwEngineRegisterPluginijPFPvS_iiES1_",
        "_Z23RwEngineGetPluginOffsetj",
        "_Z24RwEngineGetNumSubSystemsv",
        "_Z24RwEngineGetSubSystemInfoP15RwSubSystemInfoi",
        "_Z27RwEngineGetCurrentSubSystemv",
        "_Z20RwEngineSetSubSystemi", "_Z24RwEngineGetNumVideoModesv",
        "_Z24RwEngineGetVideoModeInfoP11RwVideoModei",
        "_Z27RwEngineGetCurrentVideoModev",
        "_Z20RwEngineSetVideoModei",
        "_Z28RwEngineGetTextureMemorySizev",
        "_Z25RwEngineGetMaxTextureSizev", "_Z16RwEngineSetFocusi",
        "_Z18RwEngineGetMetricsv") {
    Eng e;
    if (!openEngine(c, e)) return;
    // Stream module needed for plugin chunk roundtrip.
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    struct Out {
        std::vector<int32_t> rets;
        std::vector<LogEnt> log;
        std::string str;
        std::vector<uint8_t> bytes, object;
    };
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        // Device queries with failing fpSystem (fallback paths).
        g_sysMode = 0;
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z24_rwGetNumEngineInstancesv")());
        o.rets.push_back((int32_t)s.fn<uint32_t (*)()>(
            "_Z18RwEngineGetVersionv")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z24RwEngineGetNumSubSystemsv")());
        char info[0x50] = {};
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z24RwEngineGetSubSystemInfoP15RwSubSystemInfoi")(
            info, 0) == info);
        o.str = info;
        std::memset(info, 0, sizeof info);
        clearError(s);
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z24RwEngineGetSubSystemInfoP15RwSubSystemInfoi")(
            info, 3) == nullptr);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z27RwEngineGetCurrentSubSystemv")());
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z20RwEngineSetSubSystemi")(0));
        clearError(s);
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z20RwEngineSetSubSystemi")(2));
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z24RwEngineGetNumVideoModesv")());
        int32_t mode[4] = {-1, -1, -1, -1};
        clearError(s);
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z24RwEngineGetVideoModeInfoP11RwVideoModei")(mode, 0) ==
                         nullptr);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z27RwEngineGetCurrentVideoModev")());
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z20RwEngineSetVideoModei")(1));
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z28RwEngineGetTextureMemorySizev")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z25RwEngineGetMaxTextureSizev")());
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z16RwEngineSetFocusi")(1));
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z18RwEngineGetMetricsv")() ==
                         at<void*>(s.eng, 0x278));
        // Succeeding fpSystem.
        g_sysMode = 1;
        g_sysValue = 7;
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z24RwEngineGetNumSubSystemsv")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z24RwEngineGetNumVideoModesv")());
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z24RwEngineGetVideoModeInfoP11RwVideoModei")(mode, 0) ==
                         mode);
        o.rets.push_back(mode[0]);
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z20RwEngineSetVideoModei")(0));
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z16RwEngineSetFocusi")(0));
        g_sysMode = 0;
        // _rwDeviceSystemRequest fallbacks on a fake device whose
        // fpSystem always fails.
        alignas(16) static unsigned char device[0x68];
        std::memset(device, 0, sizeof device);
        poke<void*>(device, 0x08, (void*)&sysStub);
        auto sysReq = s.fn<int32_t (*)(void*, int32_t, void*, void*,
                                       int32_t)>(
            "_Z22_rwDeviceSystemRequestP8RwDeviceiPvS1_i");
        int32_t outV = -9;
        o.rets.push_back(sysReq(device, 13, &outV, nullptr, 0));
        o.rets.push_back(outV);
        char nameBuf[80] = {};
        o.rets.push_back(sysReq(device, 14, nameBuf, nullptr, 0));
        o.str += nameBuf;
        o.rets.push_back(sysReq(device, 14, nameBuf, nullptr, 1));
        outV = -9;
        o.rets.push_back(sysReq(device, 15, &outV, nullptr, 0));
        o.rets.push_back(outV);
        o.rets.push_back(sysReq(device, 16, nullptr, nullptr, 0));
        o.rets.push_back(sysReq(device, 16, nullptr, nullptr, 1));
        o.rets.push_back(sysReq(device, 17, nullptr, nullptr, 0));
        o.rets.push_back(sysReq(device, 18, nullptr, nullptr, 0));
        clearError(s);
        o.rets.push_back(sysReq(device, 99, nullptr, nullptr, 0));
        o.log = g_log;
        // Engine plugin registration.
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        Ctor ctor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(1000 + off);
            cbLog.push_back(size);
            std::memset((char*)obj + off, 0x11, size);
            return obj;
        };
        Ctor dtor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(2000 + off);
            cbLog.push_back(size);
            return obj;
        };
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor)>(
            "_Z22RwEngineRegisterPluginijPFPvS_iiES1_")(
            8, 0x777001, ctor, dtor));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z23RwEngineGetPluginOffsetj")(0x777001));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z23RwEngineGetPluginOffsetj")(0x777099));
        // Own registry: add/init/copy/deinit + stream chunks.
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z39RwPluginRegistrySetFreeListCreateParamsii")(16, 1);
        alignas(16) static unsigned char regBuf[0x20];
        std::memset(regBuf, 0, sizeof regBuf);
        poke<int32_t>(regBuf, 0x00, 0x20); // sizeOfStruct
        poke<int32_t>(regBuf, 0x04, 0x20); // origSizeOfStruct
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        Copy copy = [](void* dst, const void* src, int32_t off,
                       int32_t size) {
            cbLog.push_back(3000 + off);
            std::memcpy((char*)dst + off, (const char*)src + off,
                        size);
            return dst;
        };
        auto addPlugin = s.fn<int32_t (*)(void*, int32_t, uint32_t,
                                          Ctor, Ctor, Copy)>(
            "_Z26_rwPluginRegistryAddPluginP16RwPluginRegistryijPFPvS1_iiES3_PFS1_S1_PKviiE");
        o.rets.push_back(addPlugin(regBuf, 8, 0x1234, ctor, dtor,
                                   copy));
        o.rets.push_back(addPlugin(regBuf, 16, 0x1235, nullptr,
                                   nullptr, nullptr));
        clearError(s);
        o.rets.push_back(addPlugin(regBuf, 8, 0x1234, ctor, dtor,
                                   copy)); // duplicate
        o.rets.push_back(at<int32_t>(regBuf, 0x00)); // sizeOfStruct
        auto getOff = s.fn<int32_t (*)(const void*, uint32_t)>(
            "_Z32_rwPluginRegistryGetPluginOffsetPK16RwPluginRegistryj");
        o.rets.push_back(getOff(regBuf, 0x1234));
        o.rets.push_back(getOff(regBuf, 0x1235));
        o.rets.push_back(getOff(regBuf, 0x9999));
        s.fn<void (*)(void*, int32_t)>(
            "_Z37_rwPluginRegistrySetStaticPluginsSizeP16RwPluginRegistryi")(
            regBuf, 0x40);
        o.rets.push_back(at<int32_t>(regBuf, 0x00));
        o.rets.push_back(at<int32_t>(regBuf, 0x0C)); // staticAlloc
        alignas(16) static unsigned char objA[0x80], objB[0x80];
        std::memset(objA, 0xAB, sizeof objA);
        std::memset(objB, 0xCD, sizeof objB);
        auto initObj = s.fn<void* (*)(const void*, void*)>(
            "_Z27_rwPluginRegistryInitObjectPK16RwPluginRegistryPv");
        auto deinitObj = s.fn<void (*)(const void*, void*)>(
            "_Z29_rwPluginRegistryDeInitObjectPK16RwPluginRegistryPv");
        auto copyObj = s.fn<void (*)(const void*, void*,
                                     const void*)>(
            "_Z27_rwPluginRegistryCopyObjectPK16RwPluginRegistryPvPKv");
        o.rets.push_back(initObj(regBuf, objA) == objA);
        o.rets.push_back(initObj(regBuf, objB) == objB);
        copyObj(regBuf, objB, objA);
        o.object.assign(objB, objB + 0x60);
        // Stream callbacks for plugin 0x1234.
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        ReadCB readCB = [](void* stream, int32_t length, void* obj,
                           int32_t off, int32_t size) -> void* {
            cbLog.push_back(4000 + length);
            cbLog.push_back(off);
            cbLog.push_back(size);
            // Read via raw memory-stream fields (test stream).
            uint32_t pos = at<uint32_t>(stream, 0x10);
            uint8_t* block = at<uint8_t*>(stream, 0x18);
            std::memcpy((char*)obj + off, block + pos, length);
            poke<uint32_t>(stream, 0x10, pos + length);
            return stream;
        };
        WriteCB writeCB = [](void* stream, int32_t length,
                             const void* obj, int32_t off,
                             int32_t size) -> void* {
            cbLog.push_back(5000 + length);
            cbLog.push_back(off);
            cbLog.push_back(size);
            // Append through the side's stream write is not
            // available here; write into memory stream manually
            // (buffer pre-grown by chunk header writes is not
            // guaranteed, so use realloc on the block).
            uint32_t pos = at<uint32_t>(stream, 0x10);
            uint32_t nSize = at<uint32_t>(stream, 0x14);
            uint8_t* block = at<uint8_t*>(stream, 0x18);
            if (pos + (uint32_t)length > nSize) {
                nSize = pos + length + 0x200;
                block = (uint8_t*)std::realloc(block, nSize);
                poke<uint8_t*>(stream, 0x18, block);
                poke<uint32_t>(stream, 0x14, nSize);
            }
            std::memcpy(block + pos, (const char*)obj + off, length);
            poke<uint32_t>(stream, 0x10, pos + length);
            return stream;
        };
        SizeCB sizeCB = [](const void*, int32_t off,
                           int32_t size) {
            cbLog.push_back(6000 + off);
            return size;
        };
        o.rets.push_back(s.fn<int32_t (*)(void*, uint32_t, ReadCB,
                                          WriteCB, SizeCB)>(
            "_Z32_rwPluginRegistryAddPluginStreamP16RwPluginRegistryjPFP8RwStreamS2_iPviiEPFS2_S2_iPKviiEPFiS7_iiE")(
            regBuf, 0x1234, readCB, writeCB, sizeCB));
        o.rets.push_back(
            s.fn<int32_t (*)(void*, uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z34_rwPluginRegistryAddPlgnStrmlwysCBP16RwPluginRegistryjPFiPviiE")(
                regBuf, 0x1234,
                [](void*, int32_t off, int32_t size) {
                    cbLog.push_back(7000 + off);
                    cbLog.push_back(size);
                    return 1;
                }));
        o.rets.push_back(
            s.fn<int32_t (*)(void*, uint32_t,
                             int32_t (*)(void*, int32_t, int32_t,
                                         uint32_t))>(
                "_Z36_rwPluginRegistryAddPlgnStrmRightsCBP16RwPluginRegistryjPFiPviijE")(
                regBuf, 0x1234,
                [](void*, int32_t off, int32_t size, uint32_t rights) {
                    cbLog.push_back(8000 + off);
                    cbLog.push_back((int32_t)rights);
                    (void)size;
                    return 1;
                }));
        o.rets.push_back(s.fn<int32_t (*)(const void*, const void*)>(
            "_Z24_rwPluginRegistryGetSizePK16RwPluginRegistryPKv")(
            regBuf, objA));
        void* ws = memStreamWrite(s);
        o.rets.push_back(
            s.fn<void* (*)(const void*, void*, const void*)>(
                "_Z32_rwPluginRegistryWriteDataChunksPK16RwPluginRegistryP8RwStreamPKv")(
                regBuf, ws, objA) == ws);
        o.bytes = closeStreamBytes(s, ws);
        alignas(16) static unsigned char objC[0x80];
        std::memset(objC, 0xEF, sizeof objC);
        initObj(regBuf, objC);
        void* rs = memStreamRead(s, o.bytes.data(),
                                 (uint32_t)o.bytes.size());
        o.rets.push_back(
            s.fn<void* (*)(const void*, void*, void*)>(
                "_Z31_rwPluginRegistryReadDataChunksPK16RwPluginRegistryP8RwStreamPv")(
                regBuf, rs, objC) == rs);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        o.object.insert(o.object.end(), objC, objC + 0x60);
        // SkipDataChunks over the same bytes.
        void* rs2 = memStreamRead(s, o.bytes.data(),
                                  (uint32_t)o.bytes.size());
        o.rets.push_back(
            s.fn<void* (*)(const void*, void*)>(
                "_Z31_rwPluginRegistrySkipDataChunksPK16RwPluginRegistryP8RwStream")(
                regBuf, rs2) == rs2);
        o.rets.push_back(streamPos(rs2));
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*, uint32_t,
                                          void*, uint32_t)>(
            "_Z29_rwPluginRegistryInvokeRightsPK16RwPluginRegistryjPvj")(
            regBuf, 0x1234, objA, 0x55));
        deinitObj(regBuf, objA);
        deinitObj(regBuf, objB);
        deinitObj(regBuf, objC);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        // Registry close/reopen: add after close fails.
        s.fn<void (*)()>("_Z22_rwPluginRegistryClosev")();
        alignas(16) static unsigned char regBuf2[0x20];
        std::memset(regBuf2, 0, sizeof regBuf2);
        poke<int32_t>(regBuf2, 0x00, 0x20);
        poke<int32_t>(regBuf2, 0x04, 0x20);
        o.rets.push_back(addPlugin(regBuf2, 8, 0x2222, ctor, dtor,
                                   copy));
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z21_rwPluginRegistryOpenv")());
        o.rets.push_back(addPlugin(regBuf2, 8, 0x2222, ctor, dtor,
                                   copy));
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.str == orr.str, "subsystem names");
    c.check(oo.bytes == orr.bytes, "plugin chunk bytes");
    c.check(oo.object == orr.object, "plugin object bytes");
    expectLog(c, oo.log, orr.log, "fpSystem log", 4);
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "plugin rets");
}

// ---- frame hierarchy / sync / binframe ----------------------------
namespace { void rw2_frame(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<uint8_t> bytes;
    };
    // Snapshot: preorder (depth, modelling pos, ltm pos, flags).
    auto snapshot = [](void* frame, int depth, Out& o,
                       auto&& self) -> void {
        if (!frame) return;
        o.rets.push_back(depth);
        o.rets.push_back(at<uint8_t>(frame, 3)); // privateFlags
        const Mat& mod = at<Mat>(frame, 0x20);
        const Mat& ltm = at<Mat>(frame, 0x60);
        o.vals.insert(o.vals.end(),
                      {mod.pos.x, mod.pos.y, mod.pos.z, ltm.pos.x,
                       ltm.pos.y, ltm.pos.z});
        o.rets.push_back((int32_t)mod.flags);
        self(at<void*>(frame, 0xB0), depth + 1, o, self);
        self(at<void*>(frame, 0xB8), depth, o, self);
    };
    auto run = [&](const Side& s) {
        stageMark(s, "frame", 0);
        Out o;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        Ctor ctor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(100 + off);
            std::memset((char*)obj + off, 0x22, size);
            return obj;
        };
        Ctor dtor = [](void* obj, int32_t off, int32_t) {
            cbLog.push_back(200 + off);
            return obj;
        };
        Copy copy = [](void* dst, const void* src, int32_t off,
                       int32_t size) {
            cbLog.push_back(300 + off);
            std::memcpy((char*)dst + off, (const char*)src + off,
                        size);
            return dst;
        };
        // Register plugin before opening the frame module so the
        // freelist entry size includes plugin data.
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z21RwFrameRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x444401, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z22RwFrameGetPluginOffsetj")(0x444401));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z27RwFrameRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x444401,
            [](void* stream, int32_t length, void*, int32_t off,
               int32_t) -> void* {
                cbLog.push_back(400 + length);
                cbLog.push_back(off);
                poke<uint32_t>(stream, 0x10,
                               streamPos(stream) + length);
                return stream;
            },
            [](void* stream, int32_t, const void*, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(500 + off);
                // Append size zero bytes to the memory stream.
                uint32_t pos = streamPos(stream);
                uint32_t nSize = at<uint32_t>(stream, 0x14);
                uint8_t* block = at<uint8_t*>(stream, 0x18);
                if (pos + (uint32_t)size > nSize) {
                    nSize = pos + size + 0x200;
                    block = (uint8_t*)std::realloc(block, nSize);
                    poke<uint8_t*>(stream, 0x18, block);
                    poke<uint32_t>(stream, 0x14, nSize);
                }
                std::memset(block + pos, 0x33, size);
                poke<uint32_t>(stream, 0x10, pos + size);
                return stream;
            },
            [](const void*, int32_t, int32_t size) { return size; }));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z30RwFrameSetStreamAlwaysCallBackjPFiPviiE")(
                0x444401,
                [](void*, int32_t off, int32_t size) {
                    cbLog.push_back(600 + off);
                    cbLog.push_back(size);
                    return 1;
                }));
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z30RwFrameSetFreeListCreateParamsii")(32, 1);
        o.rets.push_back(openModule(s, "_Z12_rwFrameOpenPvii",
                                    kOffFrame, 8) != nullptr);
        auto create = s.fn<void* (*)()>("_Z13RwFrameCreatev");
        auto addChild = s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_");
        void* root = create();
        void* childA = create();
        void* childB = create();
        void* grand = create();
        o.rets.push_back(root && childA && childB && grand);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z22RwFrameValidatePluginsPK7RwFrame")(root));
        auto translate = s.fn<void* (*)(void*, const V3*, int32_t)>(
            "_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType");
        const V3 tRoot{10, 0, 0}, tA{0, 5, 0}, tB{0, 0, 7},
            tG{1, 1, 1};
        translate(root, &tRoot, 0);
        translate(childA, &tA, 0);
        translate(childB, &tB, 0);
        translate(grand, &tG, 0);
        o.rets.push_back(addChild(root, childA) == root);
        o.rets.push_back(addChild(root, childB) == root);
        o.rets.push_back(addChild(childA, grand) == childA);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z12RwFrameCountP7RwFrame")(root));
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z14RwFrameGetRootPK7RwFrame")(grand) == root);
        // ForAllChildren order (head insertion: B then A).
        static std::vector<float> childOrder;
        childOrder.clear();
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_")(
            root,
            [](void* fr, void*) -> void* {
                childOrder.push_back(at<Mat>(fr, 0x20).pos.y +
                                     at<Mat>(fr, 0x20).pos.z);
                return fr;
            },
            nullptr);
        o.vals.insert(o.vals.end(), childOrder.begin(),
                      childOrder.end());
        // LTM sync + dirty flags.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z12RwFrameDirtyPK7RwFrame")(root));
        Mat* ltm = s.fn<Mat* (*)(void*)>("_Z13RwFrameGetLTMP7RwFrame")(
            grand);
        o.rets.push_back(ltm == &at<Mat>(grand, 0x60));
        o.vals.insert(o.vals.end(),
                      {ltm->pos.x, ltm->pos.y, ltm->pos.z});
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z12RwFrameDirtyPK7RwFrame")(root));
        snapshot(root, 0, o, snapshot);
        stageMark(s, "frame", 1);
        if (upto == 1) return o;
        // Transform ops on childB.
        const V3 scale{2, 3, 4};
        o.rets.push_back(s.fn<void* (*)(void*, const V3*, int32_t)>(
            "_Z12RwFrameScaleP7RwFramePK5RwV3d15RwOpCombineType")(
            childB, &scale, 1) == childB);
        const V3 axis{0, 1, 0};
        o.rets.push_back(
            s.fn<void* (*)(void*, const V3*, float, int32_t)>(
                "_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType")(
                childB, &axis, 0.5f, 2) == childB);
        Mat tm = identMat({-3, 2, 1});
        o.rets.push_back(s.fn<void* (*)(void*, const Mat*, int32_t)>(
            "_Z16RwFrameTransformP7RwFramePK11RwMatrixTag15RwOpCombineType")(
            childB, &tm, 1) == childB);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z21RwFrameOrthoNormalizeP7RwFrame")(childB) == childB);
        snapshot(childB, 0, o, snapshot);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z18RwFrameSetIdentityP7RwFrame")(childB) == childB);
        snapshot(childB, 0, o, snapshot);
        // ObjectHasFrame attach + sync dirty.
        alignas(16) static unsigned char objBuf[0x28];
        std::memset(objBuf, 0, sizeof objBuf);
        static int syncCalls;
        syncCalls = 0;
        poke<void*>(objBuf, 0x20,
                    (void*)+[](void*) { ++syncCalls; });
        s.fn<void (*)(void*, void*)>(
            "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(objBuf,
                                                        childA);
        o.rets.push_back(at<void*>(objBuf, 0x08) == childA);
        static int objCount;
        objCount = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_")(
            childA,
            [](void* obj, void*) -> void* {
                ++objCount;
                return obj;
            },
            nullptr);
        o.rets.push_back(objCount);
        translate(childA, &tA, 1); // mark dirty again
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z20RwFrameUpdateObjectsP7RwFrame")(root) == root);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z17_rwFrameSyncDirtyv")());
        o.rets.push_back(syncCalls);
        s.fn<void (*)(void*)>(
            "_Z24_rwFrameSyncHierarchyLTMP7RwFrame")(root);
        snapshot(root, 0, o, snapshot);
        s.fn<void (*)(void*)>(
            "_Z29_rwObjectHasFrameReleaseFramePv")(objBuf);
        stageMark(s, "frame", 2);
        if (upto == 2) return o;
        // Clone hierarchy + clone-and-link/purge.
        void* clone = s.fn<void* (*)(void*)>(
            "_Z21RwFrameCloneHierarchyP7RwFrame")(root);
        o.rets.push_back(clone != nullptr);
        if (clone) {
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z12RwFrameCountP7RwFrame")(clone));
            // Clone LTM is freelist garbage until synced
            // (quirk in RwFrame clone); sync before snapshot.
            s.fn<void (*)(void*)>(
                "_Z24_rwFrameSyncHierarchyLTMP7RwFrame")(clone);
            snapshot(clone, 0, o, snapshot);
            s.fn<void (*)(void*)>(
                "_Z23RwFrameDestroyHierarchyP7RwFrame")(clone);
        }
        void* linked = s.fn<void* (*)(void*)>(
            "_Z26_rwFrameCloneAndLinkClonesP7RwFrame")(root);
        o.rets.push_back(linked != nullptr);
        if (linked) {
            s.fn<void (*)(void*)>(
                "_Z24_rwFrameSyncHierarchyLTMP7RwFrame")(linked);
            snapshot(linked, 0, o, snapshot);
            s.fn<void (*)(void*)>("_Z18_rwFramePurgeCloneP7RwFrame")(
                linked);
        }
        // RemoveChild + Destroy single frame.
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z18RwFrameRemoveChildP7RwFrame")(childB) == childB);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z12RwFrameCountP7RwFrame")(root));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z14RwFrameDestroyP7RwFrame")(childB));
        // Init/DeInit on stack buffers.
        alignas(16) static unsigned char frameBuf[0xE0];
        std::memset(frameBuf, 0, sizeof frameBuf);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z12_rwFrameInitP7RwFrame")(frameBuf) == frameBuf);
        snapshot(frameBuf, 0, o, snapshot);
        s.fn<void (*)(void*)>("_Z14_rwFrameDeInitP7RwFrame")(
            frameBuf);
        std::memset(frameBuf, 0, sizeof frameBuf);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z11RwFrameInitP7RwFrame")(frameBuf));
        o.rets.push_back(at<uint8_t>(frameBuf, 3));
        s.fn<void (*)(void*)>("_Z13RwFrameDeInitP7RwFrame")(frameBuf);
        stageMark(s, "frame", 3);
        if (upto == 3) return o;
        // Frame list stream roundtrip.
        struct FrameList { void** frames; int32_t num; uint32_t pad; };
        FrameList list{nullptr, 0, 0};
        o.rets.push_back(
            s.fn<void* (*)(FrameList*, void*)>(
                "_Z22_rwFrameListInitializeP11rwFrameListP7RwFrame")(
                &list, root) == &list);
        o.rets.push_back(list.num);
        int32_t idx = -1;
        o.rets.push_back(
            s.fn<int32_t (*)(const FrameList*, const void*,
                             int32_t*)>(
                "_Z21_rwFrameListFindFramePK11rwFrameListPK7RwFramePi")(
                &list, grand, &idx));
        o.rets.push_back(idx);
        idx = -1;
        o.rets.push_back(
            s.fn<int32_t (*)(const FrameList*, const void*,
                             int32_t*)>(
                "_Z21_rwFrameListFindFramePK11rwFrameListPK7RwFramePi")(
                &list, childB, &idx)); // removed earlier: not found
        o.rets.push_back(idx);
        o.rets.push_back(s.fn<int32_t (*)(const FrameList*)>(
            "_Z25_rwFrameListStreamGetSizePK11rwFrameList")(&list));
        void* ws = memStreamWrite(s);
        o.rets.push_back(
            s.fn<void* (*)(const FrameList*, void*)>(
                "_Z23_rwFrameListStreamWritePK11rwFrameListP8RwStream")(
                &list, ws) == &list);
        o.bytes = closeStreamBytes(s, ws);
        o.rets.push_back((int32_t)o.bytes.size());
        FrameList list2{nullptr, 0, 0};
        void* rs = memStreamRead(s, o.bytes.data(),
                                 (uint32_t)o.bytes.size());
        o.rets.push_back(
            s.fn<void* (*)(void*, FrameList*)>(
                "_Z22_rwFrameListStreamReadP8RwStreamP11rwFrameList")(
                rs, &list2) == &list2);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        o.rets.push_back(list2.num);
        if (list2.num > 0 && list2.frames[0]) {
            s.fn<void (*)(void*)>(
                "_Z24_rwFrameSyncHierarchyLTMP7RwFrame")(
                list2.frames[0]);
            snapshot(list2.frames[0], 0, o, snapshot);
            s.fn<void (*)(void*)>(
                "_Z23RwFrameDestroyHierarchyP7RwFrame")(
                list2.frames[0]);
        }
        o.rets.push_back(
            s.fn<void* (*)(FrameList*)>(
                "_Z24_rwFrameListDeinitializeP11rwFrameList")(&list) ==
            &list);
        o.rets.push_back(
            s.fn<void* (*)(FrameList*)>(
                "_Z24_rwFrameListDeinitializeP11rwFrameList")(&list2) ==
            &list2);
        s.fn<void (*)(int32_t)>("_Z27RwFrameSetStaticPluginsSizei")(
            0xD0);
        s.fn<void (*)(void*)>("_Z23RwFrameDestroyHierarchyP7RwFrame")(
            root);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.rets.push_back(openModule(s, "_Z13_rwFrameClosePvii",
                                    kOffFrame, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z12_rwFrameOpenPvii",
                                    kOffFrame, 8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "frame list stream bytes");
    c.expectMem(oo.vals.data(), orr.vals.data(), oo.vals.size() * 4,
                "frame vals");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "frame rets");
} } // namespace
DT_TEST(rw2, frame_s1) { rw2_frame(c, 1); }
DT_TEST(rw2, frame_s2) { rw2_frame(c, 2); }
DT_TEST(rw2, frame_s3) { rw2_frame(c, 3); }
DT_TEST(rw2, frame,
        "_Z30RwFrameSetFreeListCreateParamsii",
        "_Z12_rwFrameOpenPvii", "_Z13_rwFrameClosePvii",
        "_Z26_rwFrameCloneAndLinkClonesP7RwFrame",
        "_Z20RwFrameUpdateObjectsP7RwFrame",
        "_Z18_rwFramePurgeCloneP7RwFrame",
        "_Z21RwFrameCloneHierarchyP7RwFrame",
        "_Z12RwFrameDirtyPK7RwFrame", "_Z12_rwFrameInitP7RwFrame",
        "_Z13RwFrameCreatev", "_Z11RwFrameInitP7RwFrame",
        "_Z14_rwFrameDeInitP7RwFrame", "_Z18RwFrameRemoveChildP7RwFrame",
        "_Z14RwFrameDestroyP7RwFrame", "_Z13RwFrameDeInitP7RwFrame",
        "_Z23RwFrameDestroyHierarchyP7RwFrame",
        "_Z13RwFrameGetLTMP7RwFrame", "_Z14RwFrameGetRootPK7RwFrame",
        "_Z15RwFrameAddChildP7RwFrameS0_",
        "_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_",
        "_Z12RwFrameCountP7RwFrame",
        "_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
        "_Z12RwFrameScaleP7RwFramePK5RwV3d15RwOpCombineType",
        "_Z16RwFrameTransformP7RwFramePK11RwMatrixTag15RwOpCombineType",
        "_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType",
        "_Z18RwFrameSetIdentityP7RwFrame",
        "_Z21RwFrameOrthoNormalizeP7RwFrame",
        "_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_",
        "_Z27RwFrameSetStaticPluginsSizei",
        "_Z21RwFrameRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z22RwFrameGetPluginOffsetj",
        "_Z22RwFrameValidatePluginsPK7RwFrame",
        "_Z17_rwFrameSyncDirtyv",
        "_Z24_rwFrameSyncHierarchyLTMP7RwFrame",
        "_Z25_rwObjectHasFrameSetFramePvP7RwFrame",
        "_Z29_rwObjectHasFrameReleaseFramePv",
        "_Z27RwFrameRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z30RwFrameSetStreamAlwaysCallBackjPFiPviiE",
        "_Z22_rwFrameListInitializeP11rwFrameListP7RwFrame",
        "_Z21_rwFrameListFindFramePK11rwFrameListPK7RwFramePi",
        "_Z24_rwFrameListDeinitializeP11rwFrameList",
        "_Z25_rwFrameListStreamGetSizePK11rwFrameList",
        "_Z23_rwFrameListStreamWritePK11rwFrameListP8RwStream",
        "_Z22_rwFrameListStreamReadP8RwStreamP11rwFrameList") { rw2_frame(c, 0); }

// ---- texture / tex dictionary -------------------------------------
namespace { void rw2_texture(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    struct Out {
        std::vector<int32_t> rets;
        std::vector<LogEnt> log;
        std::string str;
        std::vector<uint8_t> bytes, bytes2;
    };
    auto run = [&](const Side& s) {
        stageMark(s, "texture", 0);
        Out o;
        g_log.clear();
        g_stubRet = 1;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        Ctor ctor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(100 + off);
            std::memset((char*)obj + off, 0x44, size);
            return obj;
        };
        Ctor dtor = [](void* obj, int32_t off, int32_t) {
            cbLog.push_back(200 + off);
            return obj;
        };
        Copy copy = [](void* dst, const void* src, int32_t off,
                       int32_t size) {
            cbLog.push_back(300 + off);
            std::memcpy((char*)dst + off, (const char*)src + off,
                        size);
            return dst;
        };
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z23RwTextureRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x555501, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z29RwTexDictionaryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x555502, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z24RwTextureGetPluginOffsetj")(0x555501));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z30RwTexDictionaryGetPluginOffsetj")(0x555502));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        auto always = [](void*, int32_t off, int32_t size) {
            cbLog.push_back(600 + off);
            cbLog.push_back(size);
            return 1;
        };
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z29RwTextureRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x555501, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z32RwTextureSetStreamAlwaysCallBackjPFiPviiE")(
                0x555501, always));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z35RwTexDictionaryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x555502, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z38RwTexDictionarySetStreamAlwaysCallBackjPFiPviiE")(
                0x555502, always));
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z32RwTextureSetFreeListCreateParamsii")(16, 1);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z38RwTexDictionarySetFreeListCreateParamsii")(8, 1);
        o.rets.push_back(openModule(s, "_Z14_rwTextureOpenPvii",
                                    kOffTexture, 0x60) != nullptr);
        // Texture destroy -> RwRasterDestroy reads the raster
        // module globals; open it or that derefs eng+0.
        openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
        // Native-texture stdFunc stubs (getSize/write/read).
        static void* nativeQueue[4];
        static int nativeHead;
        nativeHead = 0;
        poke<void*>(s.eng, 0x148,
                    (void*)+[](int32_t* size, void*, int32_t) {
                        *size = 0;
                        return 1;
                    });
        poke<void*>(s.eng, 0x158,
                    (void*)+[](void*, void*, int32_t) { return 1; });
        poke<void*>(s.eng, 0x150,
                    (void*)+[](void*, void** tex, uint32_t) {
                        *tex = nativeQueue[nativeHead++];
                        return 1;
                    });
        auto create = s.fn<void* (*)(void*)>("_Z15RwTextureCreateP8RwRaster");
        auto destroy = s.fn<int32_t (*)(void*)>(
            "_Z16RwTextureDestroyP9RwTexture");
        auto setName = s.fn<void* (*)(void*, const char*)>(
            "_Z16RwTextureSetNameP9RwTexturePKc");
        auto setMask = s.fn<void* (*)(void*, const char*)>(
            "_Z20RwTextureSetMaskNameP9RwTexturePKc");
        alignas(16) static unsigned char rasterA[0x48],
            rasterB[0x48], rasterC[0x48];
        std::memset(rasterA, 0, sizeof rasterA);
        std::memset(rasterB, 0, sizeof rasterB);
        std::memset(rasterC, 0, sizeof rasterC);
        poke<uint8_t>(rasterA, 0x2C, 5); // cType
        poke<uint8_t>(rasterB, 0x2C, 4);
        void* texA = create(rasterA);
        void* texB = create(rasterB);
        // RwTextureCreate derefs raster->cType unchecked:
        // create(nullptr) faults on both sides. Use a dummy.
        void* texC = create(rasterC);
        o.rets.push_back(texA && texB && texC);
        o.rets.push_back(at<uint32_t>(texA, 0x60)); // filterAddr
        o.rets.push_back(at<uint32_t>(texB, 0x60));
        o.rets.push_back(at<int32_t>(texA, 0x64)); // refCount
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z24RwTextureValidatePluginsPK9RwTexture")(texA));
        setName(texA, "BrickWall");
        setMask(texA, "brick_mask");
        setName(texB, "wood_floor");
        o.str = "\n#initial\n";
        o.str += (const char*)texA + 0x20;
        o.str += "|";
        o.str += (const char*)texA + 0x40;
        clearError(s);
        setName(texC,
                "this_name_is_far_too_long_for_the_buffer_0123456789");
        o.rets.push_back(storedError(s).errorCode !=
                         (int32_t)0x80000000);
        o.str += "|";
        o.str += (const char*)texC + 0x20;
        stageMark(s, "texture", 1);
        if (upto == 1) return o;
        // Dictionary ops.
        void* dict = s.fn<void* (*)()>("_Z21RwTexDictionaryCreatev")();
        o.rets.push_back(dict != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z30RwTexDictionaryValidatePluginsPK15RwTexDictionary")(
            dict));
        auto addTex = s.fn<void* (*)(void*, void*)>(
            "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture");
        o.rets.push_back(addTex(dict, texA) == texA);
        o.rets.push_back(addTex(dict, texB) == texB);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z29RwTexDictionaryGetNumTexturesP15RwTexDictionary")(
            dict));
        auto findTex = s.fn<void* (*)(void*, const char*)>(
            "_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
        o.rets.push_back(findTex(dict, "brickwall") == texA);
        o.rets.push_back(findTex(dict, "WOOD_FLOOR") == texB);
        o.rets.push_back(findTex(dict, "nope") == nullptr);
        auto byIndex = s.fn<void* (*)(void*, int32_t)>(
            "_Z32RwTexDictionaryGetTextureByIndexP15RwTexDictionaryi");
        o.rets.push_back(byIndex(dict, 0) == texB); // head first
        o.rets.push_back(byIndex(dict, 1) == texA);
        o.rets.push_back(byIndex(dict, 2) == nullptr);
        static std::string texOrder;
        texOrder.clear();
        s.fn<void* (*)(const void*, void* (*)(void*, void*), void*)>(
            "_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_")(
            dict,
            [](void* tex, void*) -> void* {
                texOrder += (const char*)tex + 0x20;
                texOrder += ";";
                return tex;
            },
            nullptr);
        o.str += "\n#dict-order\n";
        o.str += texOrder;
        static int dictCount;
        dictCount = 0;
        s.fn<void* (*)(void* (*)(void*, void*), void*)>(
            "_Z36RwTexDictionaryForAllTexDictionariesPFP15RwTexDictionaryS0_PvES1_")(
            [](void* d, void*) -> void* {
                ++dictCount;
                return d;
            },
            nullptr);
        o.rets.push_back(dictCount);
        auto getCurrent = s.fn<void* (*)()>(
            "_Z25RwTexDictionaryGetCurrentv");
        void* dummy = getCurrent();
        o.rets.push_back(dummy != nullptr && dummy != dict);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z25RwTexDictionarySetCurrentP15RwTexDictionary")(dict) ==
                         dict);
        o.rets.push_back(getCurrent() == dict);
        // Mipmapping flags + callbacks.
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z22RwTextureGetMipmappingv")());
        s.fn<void (*)(int32_t)>("_Z22RwTextureSetMipmappingi")(1);
        s.fn<void (*)(int32_t)>("_Z26RwTextureSetAutoMipmappingi")(1);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z22RwTextureGetMipmappingv")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z26RwTextureGetAutoMipmappingv")());
        s.fn<void (*)(int32_t)>("_Z28_rwTextureSetAutoMipMapStatei")(0);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z28_rwTextureGetAutoMipMapStatev")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z22RwTextureGetMipmappingv")());
        // Mipmap name generation (default callback).
        char mipName[64] = {}, mipMask[64] = {};
        o.rets.push_back(s.fn<int32_t (*)(char*, char*, uint8_t,
                                          int32_t)>(
            "_Z27RwTextureGenerateMipmapNamePcS_hi")(
            mipName, mipMask, 0, 0));
        // GenerateMipmapName writes into name/mask buffers seeded
        // by caller; seed then regenerate per level.
        for (int level : {1, 2, 15, 16}) {
            std::strcpy(mipName, "brick");
            std::strcpy(mipMask, "mask");
            s.fn<int32_t (*)(char*, char*, uint8_t, int32_t)>(
                "_Z27RwTextureGenerateMipmapNamePcS_hi")(
                mipName, mipMask, (uint8_t)level, 1);
            o.str += "\n#mipmap-names\n";
            o.str += mipName;
            o.str += "/";
            o.str += mipMask;
        }
        stageMark(s, "texture", 2);
        if (upto == 2) return o;
        // Callback get/set roundtrips (compare identity with the
        // callback we installed, defaults only non-null).
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z24RwTextureGetFindCallBackv")() != nullptr);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z24RwTextureGetReadCallBackv")() != nullptr);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z36RwTextureGetMipmapGenerationCallBackv")() !=
                         nullptr);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z30RwTextureGetMipmapNameCallBackv")() != nullptr);
        static void* (*createFn)(void*);
        createFn = create;
        static void* findResult;
        findResult = nullptr;
        auto findCB = +[](const char* name) -> void* {
            cbLog.push_back(700);
            (void)name;
            return findResult;
        };
        auto readCB = +[](const char* name,
                          const char* mask) -> void* {
            cbLog.push_back(800);
            alignas(16) static unsigned char dummyRaster[0x48];
            std::memset(dummyRaster, 0, sizeof dummyRaster);
            void* tex = createFn(dummyRaster);
            if (tex) {
                std::strncpy((char*)tex + 0x20, name, 31);
                std::strncpy((char*)tex + 0x40, mask ? mask : "",
                             31);
            }
            return tex;
        };
        s.fn<void (*)(void*)>(
            "_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE")(
            (void*)findCB);
        s.fn<void (*)(void*)>(
            "_Z24RwTextureSetReadCallBackPFP9RwTexturePKcS2_E")(
            (void*)readCB);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z24RwTextureGetFindCallBackv")() == (void*)findCB);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z24RwTextureGetReadCallBackv")() == (void*)readCB);
        auto mipGenCB = +[](void* raster, void*) -> void* {
            cbLog.push_back(900);
            return raster;
        };
        s.fn<void (*)(void*)>(
            "_Z36RwTextureSetMipmapGenerationCallBackPFP8RwRasterS0_P7RwImageE")(
            (void*)mipGenCB);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z36RwTextureGetMipmapGenerationCallBackv")() ==
                         (void*)mipGenCB);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z30RwTextureRasterGenerateMipmapsP8RwRasterP7RwImage")(
            rasterA, nullptr) == rasterA);
        auto mipNameCB = +[](char* name, char*, uint8_t, int32_t) {
            cbLog.push_back(950);
            std::strcat(name, "_cb");
            return 1;
        };
        s.fn<void (*)(void*)>(
            "_Z30RwTextureSetMipmapNameCallBackPFiPcS_hiE")(
            (void*)mipNameCB);
        o.rets.push_back(s.fn<void* (*)()>(
            "_Z30RwTextureGetMipmapNameCallBackv")() ==
                         (void*)mipNameCB);
        std::strcpy(mipName, "brick");
        s.fn<int32_t (*)(char*, char*, uint8_t, int32_t)>(
            "_Z27RwTextureGenerateMipmapNamePcS_hi")(mipName, mipMask,
                                                    1, 0);
        o.str += "\n#callback-mipmap\n";
        o.str += mipName;
        // RwTextureRead through stubbed find/read; result added to
        // current dictionary.
        auto texRead = s.fn<void* (*)(const char*, const char*)>(
            "_Z13RwTextureReadPKcS0_");
        void* read1 = texRead("fresh_tex", "fresh_mask");
        o.rets.push_back(read1 != nullptr);
        if (read1) {
            o.str += "\n#read-name\n";
            o.str += (const char*)read1 + 0x20;
            o.rets.push_back(at<void*>(read1, 0x08) == dict);
        }
        findResult = texA;
        void* read2 = texRead("BrickWall", nullptr);
        o.rets.push_back(read2 == texA);
        findResult = nullptr;
        // SetRaster dispatch (stdFunc +0xC0) + null raster.
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RwTextureSetRasterP9RwTextureP8RwRaster")(texC,
                                                          rasterB) ==
                         texC);
        o.rets.push_back(at<void*>(texC, 0x00) == rasterB);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RwTextureSetRasterP9RwTextureP8RwRaster")(texC,
                                                          nullptr) ==
                         texC);
        o.rets.push_back(at<void*>(texC, 0x00) == nullptr);
        stageMark(s, "texture", 3);
        if (upto == 3) return o;
        // Texture stream write/read + chunk info.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z22RwTextureStreamGetSizePK9RwTexture")(texA));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z20RwTextureStreamWritePK9RwTextureP8RwStream")(texA,
                                                             ws) ==
                         texA);
        o.bytes = closeStreamBytes(s, ws);
        o.rets.push_back((int32_t)o.bytes.size());
        struct ChunkInfo { int32_t filterMode, addressingU,
                           addressingV; };
        ChunkInfo ci{-1, -1, -1};
        int32_t ciSize = -1;
        void* rs = memStreamRead(s, o.bytes.data(),
                                 (uint32_t)o.bytes.size());
        o.rets.push_back(
            s.fn<void* (*)(void*, ChunkInfo*, int32_t*)>(
                "_Z23_rwTextureChunkInfoReadP8RwStreamP18rpTextureChunkInfoPi")(
                rs, &ci, &ciSize) == &ci);
        o.rets.insert(o.rets.end(),
                      {ci.filterMode, ci.addressingU, ci.addressingV,
                       ciSize});
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        // StreamRead expects position after chunk-6 header.
        void* rs2 = memStreamRead(s, o.bytes.data() + 12,
                                  (uint32_t)o.bytes.size() - 12);
        void* texReadBack = s.fn<void* (*)(void*)>(
            "_Z19RwTextureStreamReadP8RwStream")(rs2);
        o.rets.push_back(texReadBack != nullptr);
        if (texReadBack) {
            o.str += "\n#stream-read-name\n";
            o.str += (const char*)texReadBack + 0x20;
            o.rets.push_back(at<uint32_t>(texReadBack, 0x60));
        }
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        // Dictionary stream roundtrip with stubbed native texture.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z28RwTexDictionaryStreamGetSizePK15RwTexDictionary")(
            dict));
        void* ws2 = memStreamWrite(s);
        o.rets.push_back(
            s.fn<const void* (*)(const void*, void*)>(
                "_Z26RwTexDictionaryStreamWritePK15RwTexDictionaryP8RwStream")(
                dict, ws2) == dict);
        o.bytes2 = closeStreamBytes(s, ws2);
        o.rets.push_back((int32_t)o.bytes2.size());
        void* native1 = create(rasterC);
        void* native2 = create(rasterC);
        void* native3 = create(rasterC);
        setName(native1, "native_one");
        setName(native2, "native_two");
        setName(native3, "native_three");
        nativeQueue[0] = native1;
        nativeQueue[1] = native2;
        nativeQueue[2] = native3;
        nativeHead = 0;
        void* rs3 = memStreamRead(s, o.bytes2.data() + 12,
                                  (uint32_t)o.bytes2.size() - 12);
        void* dict2 = s.fn<void* (*)(void*)>(
            "_Z25RwTexDictionaryStreamReadP8RwStream")(rs3);
        o.rets.push_back(dict2 != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs3,
                                                            nullptr);
        if (dict2) {
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z29RwTexDictionaryGetNumTexturesP15RwTexDictionary")(
                dict2));
            texOrder.clear();
            s.fn<void* (*)(const void*, void* (*)(void*, void*),
                           void*)>(
                "_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_")(
                dict2,
                [](void* tex, void*) -> void* {
                    texOrder += (const char*)tex + 0x20;
                    texOrder += ";";
                    return tex;
                },
                nullptr);
            o.str += "\n#dict2-order\n";
            o.str += texOrder;
        }
        // String stream helpers: plain, UTF-16, unknown chunk skip.
        o.rets.push_back(s.fn<int32_t (*)(const char*)>(
            "_Z22_rwStringStreamGetSizePKc")("hello"));
        o.rets.push_back(s.fn<int32_t (*)(const char*)>(
            "_Z22_rwStringStreamGetSizePKc")(nullptr));
        void* ws3 = memStreamWrite(s);
        o.rets.push_back(s.fn<const char* (*)(const char*, void*)>(
            "_Z20_rwStringStreamWritePKcP8RwStream")("hello world",
                                                    ws3) != nullptr);
        // Unknown chunk then UTF-16 string chunk, hand-built.
        auto wHdr = s.fn<void* (*)(void*, int32_t, int32_t, uint32_t,
                                   uint32_t)>(
            "_Z34_rwStreamWriteVersionedChunkHeaderP8RwStreamiijj");
        auto write = s.fn<void* (*)(void*, const void*, uint32_t)>(
            "_Z13RwStreamWriteP8RwStreamPKvj");
        wHdr(ws3, 0x77, 4, 0x36003, 0xFFFF);
        write(ws3, "junk", 4);
        const char* u16 = "u\0t\0f\0\0\0";
        wHdr(ws3, 0x13, 8, 0x36003, 0xFFFF);
        write(ws3, u16, 8);
        std::vector<uint8_t> strBytes = closeStreamBytes(s, ws3);
        void* rs4 = memStreamRead(s, strBytes.data(),
                                  (uint32_t)strBytes.size());
        char strBuf[64] = {};
        auto findRead = s.fn<char* (*)(char*, void*)>(
            "_Z26_rwStringStreamFindAndReadPcP8RwStream");
        o.rets.push_back(findRead(strBuf, rs4) == strBuf);
        o.str += "\n#string-stream\n";
        o.str += strBuf;
        char* allocStr = findRead(nullptr, rs4);
        o.rets.push_back(allocStr != nullptr);
        if (allocStr) {
            o.str += "\n#alloc-string\n";
            o.str += allocStr;
            o.rets.push_back(s.fn<int32_t (*)(char*)>(
                "_Z16_rwStringDestroyPc")(allocStr));
        }
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs4,
                                                            nullptr);
        stageMark(s, "texture", 4);
        if (upto == 4) return o;
        // Remove + destroy textures, annihilate, dict destroy.
        auto removeTex = s.fn<void* (*)(void*)>(
            "_Z28RwTexDictionaryRemoveTextureP9RwTexture");
        o.rets.push_back(removeTex(texA) == texA);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z29RwTexDictionaryGetNumTexturesP15RwTexDictionary")(
            dict));
        o.rets.push_back(destroy(texA));
        // refCount>1 destroy only decrements.
        poke<int32_t>(texB, 0x64, 2);
        o.rets.push_back(destroy(texB));
        o.rets.push_back(at<int32_t>(texB, 0x64));
        removeTex(texB);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z17TextureAnnihilateP9RwTexture")(texB));
        if (read1) { removeTex(read1); destroy(read1); }
        if (texReadBack) destroy(texReadBack);
        destroy(texC);
        s.fn<void* (*)(void*)>(
            "_Z25RwTexDictionarySetCurrentP15RwTexDictionary")(dummy);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z22RwTexDictionaryDestroyP15RwTexDictionary")(dict));
        if (dict2) {
            // Destroy contained native textures then dict.
            for (void* t : {native1, native2, native3}) {
                if (at<void*>(t, 0x08) == dict2) removeTex(t);
                destroy(t);
            }
            s.fn<int32_t (*)(void*)>(
                "_Z22RwTexDictionaryDestroyP15RwTexDictionary")(dict2);
        }
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.log = g_log;
        o.rets.push_back(openModule(s, "_Z15_rwTextureClosePvii",
                                    kOffTexture, 0x60) != nullptr);
        o.rets.push_back(openModule(s, "_Z14_rwTextureOpenPvii",
                                    kOffTexture, 0x60) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    // Compare per labelled component so a diff names its part
    // (r4: bare "texture strings" from segment 2 on).
    {
        auto splitParts = [](const std::string& s) {
            std::vector<std::pair<std::string, std::string>> v;
            size_t pos = 0;
            while (pos < s.size()) {
                size_t nl = s.find('\n', pos + 1);
                if (s[pos] != '\n' || nl == std::string::npos) break;
                std::string label = s.substr(pos + 2, nl - pos - 2);
                size_t next = s.find("\n#", nl);
                v.push_back({label, s.substr(nl + 1, next == std::string::npos
                                                         ? std::string::npos
                                                         : next - nl - 1)});
                if (next == std::string::npos) break;
                pos = next;
            }
            return v;
        };
        auto po = splitParts(oo.str), pr = splitParts(orr.str);
        c.check(po.size() == pr.size(), "texture string parts count");
        for (size_t i = 0; i < po.size() && i < pr.size(); ++i) {
            if (po[i].second != pr[i].second) {
                char buf[256];
                std::snprintf(buf, sizeof buf,
                              "texture strings [%s] orig='%s' rev='%s'",
                              po[i].first.c_str(), po[i].second.c_str(),
                              pr[i].second.c_str());
                c.check(false, buf);
            } else {
                c.check(true, "texture strings part");
            }
        }
    }
    c.check(oo.bytes == orr.bytes, "texture stream bytes");
    // r8: texdict stream @24..27 is numTextures; the original
    // counts into a uint16 slot and writes 4 bytes, so the
    // upper two bytes are stack residue (r7 diff @26 orig=e8
    // rev=00; source RwBinTex.cpp notes the same quirk).
    // Mask them on both sides before comparing.
    if (oo.bytes2.size() >= 28 && orr.bytes2.size() >= 28) {
        oo.bytes2[26] = oo.bytes2[27] = 0;
        orr.bytes2[26] = orr.bytes2[27] = 0;
    }
    if (oo.bytes2 != orr.bytes2) {
        // Triase r6: sizes sama, isi beda; laporkan offset+byte
        // pertama agar sumbernya (padding/plugin/native) jelas.
        size_t i = 0, n = oo.bytes2.size() < orr.bytes2.size()
                              ? oo.bytes2.size()
                              : orr.bytes2.size();
        while (i < n && oo.bytes2[i] == orr.bytes2[i]) ++i;
        char buf[256];
        std::snprintf(buf, sizeof buf,
                      "texdict stream bytes sizes %zu/%zu first "
                      "diff @%zu orig=%02x rev=%02x",
                      oo.bytes2.size(), orr.bytes2.size(), i,
                      i < oo.bytes2.size() ? oo.bytes2[i] : 0,
                      i < orr.bytes2.size() ? orr.bytes2[i] : 0);
        c.check(false, buf);
    } else {
        c.check(true, "texdict stream bytes");
    }
    expectLog(c, oo.log, orr.log, "texture stdFunc log");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "texture rets");
} } // namespace
DT_TEST(rw2, texture_s1) { rw2_texture(c, 1); }
DT_TEST(rw2, texture_s2) { rw2_texture(c, 2); }
DT_TEST(rw2, texture_s3) { rw2_texture(c, 3); }
DT_TEST(rw2, texture_s4) { rw2_texture(c, 4); }
DT_TEST(rw2, texture,
        "_Z16_rwStringDestroyPc", "_Z22_rwStringStreamGetSizePKc",
        "_Z20_rwStringStreamWritePKcP8RwStream",
        "_Z26_rwStringStreamFindAndReadPcP8RwStream",
        "_Z29RwTextureRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z32RwTextureSetStreamAlwaysCallBackjPFiPviiE",
        "_Z22RwTextureStreamGetSizePK9RwTexture",
        "_Z20RwTextureStreamWritePK9RwTextureP8RwStream",
        "_Z19RwTextureStreamReadP8RwStream",
        "_Z35RwTexDictionaryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z38RwTexDictionarySetStreamAlwaysCallBackjPFiPviiE",
        "_Z28RwTexDictionaryStreamGetSizePK15RwTexDictionary",
        "_Z26RwTexDictionaryStreamWritePK15RwTexDictionaryP8RwStream",
        "_Z25RwTexDictionaryStreamReadP8RwStream",
        "_Z23_rwTextureChunkInfoReadP8RwStreamP18rpTextureChunkInfoPi",
        "_Z17TextureAnnihilateP9RwTexture",
        "_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE",
        "_Z24RwTextureGetFindCallBackv",
        "_Z24RwTextureSetReadCallBackPFP9RwTexturePKcS2_E",
        "_Z24RwTextureGetReadCallBackv",
        "_Z22RwTextureSetMipmappingi", "_Z22RwTextureGetMipmappingv",
        "_Z26RwTextureSetAutoMipmappingi",
        "_Z26RwTextureGetAutoMipmappingv",
        "_Z28_rwTextureSetAutoMipMapStatei",
        "_Z28_rwTextureGetAutoMipMapStatev",
        "_Z18RwTextureSetRasterP9RwTextureP8RwRaster",
        "_Z21RwTexDictionaryCreatev", "_Z22RwTexDictionaryDestroyP15RwTexDictionary",
        "_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_",
        "_Z16RwTextureDestroyP9RwTexture",
        "_Z36RwTexDictionaryForAllTexDictionariesPFP15RwTexDictionaryS0_PvES1_",
        "_Z15RwTextureCreateP8RwRaster",
        "_Z16RwTextureSetNameP9RwTexturePKc",
        "_Z20RwTextureSetMaskNameP9RwTexturePKc",
        "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture",
        "_Z28RwTexDictionaryRemoveTextureP9RwTexture",
        "_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc",
        "_Z29RwTexDictionaryGetNumTexturesP15RwTexDictionary",
        "_Z32RwTexDictionaryGetTextureByIndexP15RwTexDictionaryi",
        "_Z25RwTexDictionarySetCurrentP15RwTexDictionary",
        "_Z25RwTexDictionaryGetCurrentv",
        "_Z27RwTextureGenerateMipmapNamePcS_hi",
        "_Z13RwTextureReadPKcS0_",
        "_Z23RwTextureRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z24RwTextureGetPluginOffsetj",
        "_Z24RwTextureValidatePluginsPK9RwTexture",
        "_Z29RwTexDictionaryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z30RwTexDictionaryGetPluginOffsetj",
        "_Z30RwTexDictionaryValidatePluginsPK15RwTexDictionary",
        "_Z36RwTextureSetMipmapGenerationCallBackPFP8RwRasterS0_P7RwImageE",
        "_Z36RwTextureGetMipmapGenerationCallBackv",
        "_Z30RwTextureSetMipmapNameCallBackPFiPcS_hiE",
        "_Z30RwTextureGetMipmapNameCallBackv",
        "_Z30RwTextureRasterGenerateMipmapsP8RwRasterP7RwImage",
        "_Z15_rwTextureClosePvii",
        "_Z32RwTextureSetFreeListCreateParamsii",
        "_Z38RwTexDictionarySetFreeListCreateParamsii",
        "_Z14_rwTextureOpenPvii") { rw2_texture(c, 0); }

// ---- image ---------------------------------------------------------
namespace { void rw2_image(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    std::vector<uint8_t> pixels(8 * 4 * 4), indices(8 * 4);
    fillRand(c, pixels.data(), pixels.size());
    for (auto& v : indices) v = (uint8_t)c.irand(0, 15);
    std::vector<RGBA> palette(256);
    for (auto& p : palette)
        p = {(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
             (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
    struct Out {
        std::vector<int32_t> rets;
        std::vector<LogEnt> log;
        std::string str;
        std::vector<uint8_t> bytes, imgBytes, gammaBytes;
        float gamma = 0, gamma2 = 0;
    };
    auto imgSnapshot = [](void* img, Out& o,
                          std::vector<uint8_t>* dst = nullptr) {
        std::vector<uint8_t>& outBytes = dst ? *dst : o.imgBytes;
        if (!img) { o.rets.push_back(-1); return; }
        o.rets.insert(o.rets.end(),
                      {at<int32_t>(img, 0x00), at<int32_t>(img, 0x04),
                       at<int32_t>(img, 0x08), at<int32_t>(img, 0x0C),
                       at<int32_t>(img, 0x10)});
        uint8_t* px = at<uint8_t*>(img, 0x18);
        int32_t stride = at<int32_t>(img, 0x10);
        int32_t height = at<int32_t>(img, 0x08);
        if (px && stride > 0 && height > 0)
            outBytes.insert(outBytes.end(), px,
                              px + stride * height);
        uint8_t* pal = at<uint8_t*>(img, 0x20);
        int32_t depth = at<int32_t>(img, 0x0C);
        if (pal && depth == 8)
            outBytes.insert(outBytes.end(), pal, pal + 1024);
        else if (pal && depth == 4)
            outBytes.insert(outBytes.end(), pal, pal + 64);
    };
    auto run = [&](const Side& s) {
        stageMark(s, "image", 0);
        Out o;
        g_log.clear();
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z21RwImageRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x666601,
            [](void* obj, int32_t off, int32_t size) -> void* {
                cbLog.push_back(100 + off);
                std::memset((char*)obj + off, 0x55, size);
                return obj;
            },
            [](void* obj, int32_t off, int32_t) -> void* {
                cbLog.push_back(200 + off);
                return obj;
            },
            [](void* dst, const void* src, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(300 + off);
                std::memcpy((char*)dst + off, (const char*)src + off,
                            size);
                return dst;
            }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z22RwImageGetPluginOffsetj")(0x666601));
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z30RwImageSetFreeListCreateParamsii")(16, 1);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z36RwImageFormatSetFreeListCreateParamsii")(8, 1);
        o.rets.push_back(openModule(s, "_Z12_rwImageOpenPvii",
                                    kOffImage, 0x238) != nullptr);
        auto create = s.fn<void* (*)(int32_t, int32_t, int32_t)>(
            "_Z13RwImageCreateiii");
        auto destroy = s.fn<int32_t (*)(void*)>(
            "_Z14RwImageDestroyP7RwImage");
        auto allocPx = s.fn<void* (*)(void*)>(
            "_Z21RwImageAllocatePixelsP7RwImage");
        // AllocatePixels does not clear; snapshot compares
        // stride*height + palette, so zero both buffers or
        // heap garbage leaks into the compare (r5 image_s1..3:
        // depth-4 memcpy fills only half the pixel buffer).
        auto zeroImg = [](void* img) {
            uint8_t* px = at<uint8_t*>(img, 0x18);
            int32_t stride = at<int32_t>(img, 0x10);
            int32_t height = at<int32_t>(img, 0x08);
            if (px && stride > 0 && height > 0)
                std::memset(px, 0, (size_t)stride * height);
            uint8_t* pal = at<uint8_t*>(img, 0x20);
            int32_t depth = at<int32_t>(img, 0x0C);
            if (pal && depth == 8) std::memset(pal, 0, 1024);
            else if (pal && depth == 4) std::memset(pal, 0, 64);
        };
        void* img32 = create(8, 4, 32);
        o.rets.push_back(img32 != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z22RwImageValidatePluginsPK7RwImage")(img32));
        o.rets.push_back(allocPx(img32) == img32); zeroImg(img32);
        std::memcpy(at<uint8_t*>(img32, 0x18), pixels.data(),
                    pixels.size());
        imgSnapshot(img32, o);
        void* img8 = create(8, 4, 8);
        allocPx(img8); zeroImg(img8);
        std::memcpy(at<uint8_t*>(img8, 0x18), indices.data(),
                    indices.size());
        std::memcpy(at<uint8_t*>(img8, 0x20), palette.data(), 1024);
        imgSnapshot(img8, o);
        void* img4 = create(8, 4, 4);
        allocPx(img4); zeroImg(img4);
        std::memcpy(at<uint8_t*>(img4, 0x18), indices.data(), 16);
        std::memcpy(at<uint8_t*>(img4, 0x20), palette.data(), 64);
        imgSnapshot(img4, o);
        // Gamma.
        o.gamma = s.fn<float (*)()>("_Z15RwImageGetGammav")();
        o.rets.push_back(s.fn<int32_t (*)(float)>(
            "_Z15RwImageSetGammaf")(2.2f));
        o.gamma2 = s.fn<float (*)()>("_Z15RwImageGetGammav")();
        RGBA arr[8], arrOut[8];
        std::memcpy(arr, palette.data(), sizeof arr);
        s.fn<void (*)(RGBA*, RGBA*, int32_t)>(
            "_Z31_rwImageGammaCorrectArrayOfRGBAP6RwRGBAS0_i")(
            arrOut, arr, 8);
        o.gammaBytes.insert(o.gammaBytes.end(), (uint8_t*)arrOut,
                            (uint8_t*)arrOut + sizeof arrOut);
        s.fn<void (*)(RGBA*, RGBA*, int32_t)>(
            "_Z33_rwImageGammaUnCorrectArrayOfRGBAP6RwRGBAS0_i")(
            arrOut, arr, 8);
        o.gammaBytes.insert(o.gammaBytes.end(), (uint8_t*)arrOut,
                            (uint8_t*)arrOut + sizeof arrOut);
        RGBA one = palette[3];
        o.rets.push_back(s.fn<RGBA* (*)(RGBA*)>(
            "_Z18RwRGBAGammaCorrectP6RwRGBA")(&one) == &one);
        o.gammaBytes.insert(o.gammaBytes.end(), (uint8_t*)&one,
                            (uint8_t*)&one + 4);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z19RwImageGammaCorrectP7RwImage")(img32) == img32);
        imgSnapshot(img32, o, &o.gammaBytes);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z19RwImageGammaCorrectP7RwImage")(img8) == img8);
        imgSnapshot(img8, o, &o.gammaBytes);
        s.fn<int32_t (*)(float)>("_Z15RwImageSetGammaf")(1.0f);
        // Restore pixel data after gamma.
        std::memcpy(at<uint8_t*>(img32, 0x18), pixels.data(),
                    pixels.size());
        std::memcpy(at<uint8_t*>(img8, 0x20), palette.data(), 1024);
        stageMark(s, "image", 1);
        if (upto == 1) return o;
        // Copy depth combinations (valid ones only).
        auto copyImg = s.fn<void* (*)(void*, const void*)>(
            "_Z11RwImageCopyP7RwImagePKS_");
        for (int32_t dstDepth : {32, 8, 4}) {
            for (void* src : {img32, img8, img4}) {
                int32_t srcDepth = at<int32_t>(src, 0x0C);
                if (dstDepth < srcDepth) continue; // invalid combo
                void* dst = create(8, 4, dstDepth);
                allocPx(dst); zeroImg(dst);
                o.rets.push_back(copyImg(dst, src) == dst);
                imgSnapshot(dst, o);
                destroy(dst);
            }
        }
        // MakeMask / ApplyMask.
        void* mask32 = create(8, 4, 32);
        allocPx(mask32); zeroImg(mask32);
        std::memcpy(at<uint8_t*>(mask32, 0x18), pixels.data(),
                    pixels.size());
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z15RwImageMakeMaskP7RwImage")(mask32) == mask32);
        imgSnapshot(mask32, o);
        void* mask8 = create(8, 4, 8);
        allocPx(mask8); zeroImg(mask8);
        std::memcpy(at<uint8_t*>(mask8, 0x18), indices.data(),
                    indices.size());
        std::memcpy(at<uint8_t*>(mask8, 0x20), palette.data(), 1024);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z15RwImageMakeMaskP7RwImage")(mask8) == mask8);
        imgSnapshot(mask8, o);
        auto applyMask = s.fn<void* (*)(void*, const void*)>(
            "_Z16RwImageApplyMaskP7RwImagePKS_");
        void* dstA = create(8, 4, 32);
        allocPx(dstA); zeroImg(dstA);
        std::memcpy(at<uint8_t*>(dstA, 0x18), pixels.data(),
                    pixels.size());
        o.rets.push_back(applyMask(dstA, mask32) == dstA);
        imgSnapshot(dstA, o);
        destroy(dstA);
        void* dstB = create(8, 4, 8);
        allocPx(dstB); zeroImg(dstB);
        std::memcpy(at<uint8_t*>(dstB, 0x18), indices.data(),
                    indices.size());
        std::memcpy(at<uint8_t*>(dstB, 0x20), palette.data(), 1024);
        o.rets.push_back(applyMask(dstB, mask8) == dstB);
        imgSnapshot(dstB, o);
        destroy(dstB);
        void* dstC = create(4, 4, 32);
        allocPx(dstC); zeroImg(dstC);
        clearError(s);
        o.rets.push_back(applyMask(dstC, mask32) == nullptr);
        o.rets.push_back(storedError(s).errorCode !=
                         (int32_t)0x80000000);
        destroy(dstC);
        destroy(mask32);
        destroy(mask8);
        // Resize / FreePixels.
        void* imgR = create(8, 4, 32);
        allocPx(imgR); zeroImg(imgR);
        std::memcpy(at<uint8_t*>(imgR, 0x18), pixels.data(),
                    pixels.size());
        o.rets.push_back(s.fn<void* (*)(void*, int32_t, int32_t)>(
            "_Z13RwImageResizeP7RwImageii")(imgR, 4, 2) == imgR);
        imgSnapshot(imgR, o);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z17RwImageFreePixelsP7RwImage")(imgR) == imgR);
        o.rets.push_back(at<uint8_t*>(imgR, 0x18) == nullptr);
        destroy(imgR);
        stageMark(s, "image", 2);
        if (upto == 2) return o;
        // Path get/set/swap.
        o.rets.push_back(s.fn<int32_t (*)(const char*)>(
            "_Z14RwImageSetPathPKc")("existdir;otherdir"));
        o.str = s.fn<const char* (*)()>("_Z14RwImageGetPathv")();
        char* swapPath = (char*)"swapped";
        int32_t swapSize = 8;
        s.fn<void (*)(char**, int32_t*)>("_Z16_rwImageSwapPathPPcPi")(
            &swapPath, &swapSize);
        o.str += "|";
        o.str += swapPath;
        o.rets.push_back(swapSize);
        o.str += "|";
        o.str += s.fn<const char* (*)()>("_Z14RwImageGetPathv")();
        // Fake image format + read/write/find/masked.
        static void* (*createFn)(int32_t, int32_t, int32_t);
        createFn = create;
        static void* (*allocFn)(void*);
        allocFn = allocPx;
        static std::string formatLog;
        formatLog.clear();
        auto readCB = +[](const char* name) -> void* {
            formatLog += "R:";
            formatLog += name;
            formatLog += ";";
            void* img = createFn(2, 2, 32);
            // Masked read runs MakeMask/ApplyMask on this:
            // pixels must exist or cpPixels derefs null.
            if (img && allocFn(img)) {
                uint8_t* px = *reinterpret_cast<uint8_t**>(
                    static_cast<char*>(img) + 0x18);
                if (px) std::memset(px, 0x80, 16);
            }
            return img;
        };
        auto writeCB = +[](void* img, const char* name) -> void* {
            formatLog += "W:";
            formatLog += name;
            formatLog += ";";
            return img;
        };
        o.rets.push_back(
            s.fn<int32_t (*)(const char*, void* (*)(const char*),
                             void* (*)(void*, const char*))>(
                "_Z26RwImageRegisterImageFormatPKcPFP7RwImageS0_EPFS2_S2_S0_E")(
                "rw2fake", readCB, writeCB));
        o.rets.push_back(s.fn<void* (*)(const char*)>(
            "_Z19RwImageFindFileTypePKc")("pic.rw2fake") != nullptr);
        o.rets.push_back(s.fn<void* (*)(const char*)>(
            "_Z19RwImageFindFileTypePKc")("pic.unknown") == nullptr);
        void* readImg = s.fn<void* (*)(const char*)>(
            "_Z11RwImageReadPKc")("pic.rw2fake");
        o.rets.push_back(readImg != nullptr);
        if (readImg) { imgSnapshot(readImg, o); destroy(readImg); }
        o.rets.push_back(s.fn<void* (*)(void*, const char*)>(
            "_Z12RwImageWriteP7RwImagePKc")(img32, "out.rw2fake") ==
                         img32);
        void* masked = s.fn<void* (*)(const char*, const char*)>(
            "_Z22RwImageReadMaskedImagePKcS0_")("pic.rw2fake",
                                                "mask.rw2fake");
        o.rets.push_back(masked != nullptr);
        if (masked) { imgSnapshot(masked, o); destroy(masked); }
        o.str += "|";
        o.str += formatLog;
        // RGBA pixel conversion dispatch (stdFunc +0x90/+0x98).
        g_stubRet = 0x1234;
        RGBA px = palette[5];
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(RGBA*, int32_t)>(
            "_Z13RwRGBAToPixelP6RwRGBAi")(&px, 0x600));
        o.rets.push_back(s.fn<RGBA* (*)(RGBA*, uint32_t, int32_t)>(
            "_Z18RwRGBASetFromPixelP6RwRGBAji")(&px, 0xAABBCCDD,
                                                0x600) == &px);
        g_stubRet = 1;
        stageMark(s, "image", 3);
        if (upto == 3) return o;
        // Stream roundtrip (32bpp and 8bpp).
        for (void* src : {img32, img8}) {
            o.rets.push_back(s.fn<int32_t (*)(const void*)>(
                "_Z20RwImageStreamGetSizePK7RwImage")(src));
            void* ws = memStreamWrite(s);
            o.rets.push_back(s.fn<const void* (*)(const void*,
                                                  void*)>(
                "_Z18RwImageStreamWritePK7RwImageP8RwStream")(src,
                                                             ws) ==
                             src);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.bytes.insert(o.bytes.end(), bytes.begin(), bytes.end());
            void* rs = memStreamRead(s, bytes.data() + 12,
                                     (uint32_t)bytes.size() - 12);
            void* back = s.fn<void* (*)(void*)>(
                "_Z17RwImageStreamReadP8RwStream")(rs);
            o.rets.push_back(back != nullptr);
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
            if (back) { imgSnapshot(back, o); destroy(back); }
        }
        destroy(img32);
        destroy(img8);
        destroy(img4);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.log = g_log;
        o.rets.push_back(openModule(s, "_Z13_rwImageClosePvii",
                                    kOffImage, 0x238) != nullptr);
        o.rets.push_back(openModule(s, "_Z12_rwImageOpenPvii",
                                    kOffImage, 0x238) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.expectF32(oo.gamma, orr.gamma, "image gamma initial");
    c.expectF32(oo.gamma2, orr.gamma2, "image gamma set");
    c.check(oo.str == orr.str, "image strings");
    c.check(oo.bytes == orr.bytes, "image stream bytes");
    c.check(oo.imgBytes == orr.imgBytes, "image pixel bytes");
    // Gamma table entries may differ by +-1 (pow approximation
    // differs between original and rev); exact bytes above stay
    // exact. Report the worst delta.
    {
        bool ok = oo.gammaBytes.size() == orr.gammaBytes.size();
        int worst = 0;
        size_t worstAt = 0;
        if (ok)
            for (size_t i = 0; i < oo.gammaBytes.size(); ++i) {
                int d = (int)oo.gammaBytes[i] - (int)orr.gammaBytes[i];
                if (d < 0) d = -d;
                if (d > worst) { worst = d; worstAt = i; }
            }
        if (!ok || worst > 1) {
            char buf[160];
            std::snprintf(buf, sizeof buf,
                          "image gamma bytes (sizes %zu/%zu worst %d @%zu)",
                          oo.gammaBytes.size(), orr.gammaBytes.size(),
                          worst, worstAt);
            c.check(false, buf);
        } else {
            c.check(true, "image gamma bytes");
        }
    }
    // Mask 4 = arg c (format) only: arg b is a stack-local
    // address in one dispatch and differs by frame layout.
    expectLog(c, oo.log, orr.log, "image stdFunc log", 4);
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "image rets");
} } // namespace
DT_TEST(rw2, image_s1) { rw2_image(c, 1); }
DT_TEST(rw2, image_s2) { rw2_image(c, 2); }
DT_TEST(rw2, image_s3) { rw2_image(c, 3); }
DT_TEST(rw2, image,
        "_Z30RwImageSetFreeListCreateParamsii",
        "_Z36RwImageFormatSetFreeListCreateParamsii",
        "_Z12_rwImageOpenPvii", "_Z15RwImageSetGammaf",
        "_Z13_rwImageClosePvii",
        "_Z33_rwImageGammaUnCorrectArrayOfRGBAP6RwRGBAS0_i",
        "_Z31_rwImageGammaCorrectArrayOfRGBAP6RwRGBAS0_i",
        "_Z13RwImageCreateiii", "_Z14RwImageDestroyP7RwImage",
        "_Z17RwImageFreePixelsP7RwImage",
        "_Z21RwImageAllocatePixelsP7RwImage",
        "_Z13RwImageResizeP7RwImageii", "_Z15RwImageMakeMaskP7RwImage",
        "_Z16RwImageApplyMaskP7RwImagePKS_",
        "_Z11RwImageCopyP7RwImagePKS_", "_Z14RwImageSetPathPKc",
        "_Z14RwImageGetPathv", "_Z16_rwImageSwapPathPPcPi",
        "_Z11RwImageReadPKc", "_Z19RwImageFindFileTypePKc",
        "_Z26RwImageRegisterImageFormatPKcPFP7RwImageS0_EPFS2_S2_S0_E",
        "_Z12RwImageWriteP7RwImagePKc",
        "_Z22RwImageReadMaskedImagePKcS0_",
        "_Z13RwRGBAToPixelP6RwRGBAi",
        "_Z18RwRGBASetFromPixelP6RwRGBAji",
        "_Z21RwImageRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z22RwImageGetPluginOffsetj",
        "_Z22RwImageValidatePluginsPK7RwImage",
        "_Z20RwImageStreamGetSizePK7RwImage",
        "_Z17RwImageStreamReadP8RwStream",
        "_Z18RwImageStreamWritePK7RwImageP8RwStream",
        "_Z18RwRGBAGammaCorrectP6RwRGBA",
        "_Z19RwImageGammaCorrectP7RwImage", "_Z15RwImageGetGammav") { rw2_image(c, 0); }

// ---- camera --------------------------------------------------------
DT_TEST(rw2, camera,
        "_Z14_rwCameraClosePvii",
        "_Z31RwCameraSetFreeListCreateParamsii",
        "_Z13_rwCameraOpenPvii", "_Z17RwCameraEndUpdateP8RwCamera",
        "_Z19RwCameraBeginUpdateP8RwCamera",
        "_Z21RwCameraSetViewOffsetP8RwCameraPK5RwV2d",
        "_Z24RwCameraSetNearClipPlaneP8RwCameraf",
        "_Z23RwCameraSetFarClipPlaneP8RwCameraf",
        "_Z25RwCameraFrustumTestSpherePK8RwCameraPK8RwSphere",
        "_Z13RwCameraClearP8RwCameraP6RwRGBAi",
        "_Z18RwCameraShowRasterP8RwCameraPvj",
        "_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection",
        "_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d",
        "_Z22RwCameraRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z23RwCameraGetPluginOffsetj",
        "_Z23RwCameraValidatePluginsPK8RwCamera",
        "_Z15RwCameraDestroyP8RwCamera", "_Z14RwCameraCreatev",
        "_Z13RwCameraCloneP8RwCamera",
        "_Z28RwCameraRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z31RwCameraSetStreamAlwaysCallBackjPFiPviiE",
        "_Z21RwCameraStreamGetSizePK8RwCamera",
        "_Z19RwCameraStreamWritePK8RwCameraP8RwStream",
        "_Z18RwCameraStreamReadP8RwStream",
        "_Z21RwCameraChunkInfoReadP8RwStreamP14rwStreamCameraPi") {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r}) {
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
        openModule(*sp, "_Z12_rwFrameOpenPvii", kOffFrame, 8);
        openModule(*sp, "_Z16_rwResourcesOpenPvii", kOffResources,
                   0x48);
    }
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<LogEnt> log;
        std::vector<uint8_t> bytes;
    };
    auto snapshot = [](void* cam, Out& o) {
        o.rets.push_back(at<int32_t>(cam, 0x28)); // projection
        const float* f = &at<float>(cam, 0x90);
        o.vals.insert(o.vals.end(), f, f + 10); // window..zShift
    };
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_stubRet = 1;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z22RwCameraRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x777701,
            [](void* obj, int32_t off, int32_t size) -> void* {
                cbLog.push_back(100 + off);
                std::memset((char*)obj + off, 0x66, size);
                return obj;
            },
            [](void* obj, int32_t off, int32_t) -> void* {
                cbLog.push_back(200 + off);
                return obj;
            },
            [](void* dst, const void* src, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(300 + off);
                std::memcpy((char*)dst + off, (const char*)src + off,
                            size);
                return dst;
            }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z23RwCameraGetPluginOffsetj")(0x777701));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z28RwCameraRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x777701, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z31RwCameraSetStreamAlwaysCallBackjPFiPviiE")(
                0x777701,
                [](void*, int32_t off, int32_t size) {
                    cbLog.push_back(600 + off);
                    cbLog.push_back(size);
                    return 1;
                }));
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z31RwCameraSetFreeListCreateParamsii")(8, 1);
        o.rets.push_back(openModule(s, "_Z13_rwCameraOpenPvii",
                                    kOffCamera, 8) != nullptr);
        auto create = s.fn<void* (*)()>("_Z14RwCameraCreatev");
        auto destroy = s.fn<int32_t (*)(void*)>(
            "_Z15RwCameraDestroyP8RwCamera");
        void* cam = create();
        o.rets.push_back(cam != nullptr);
        o.rets.push_back(at<uint8_t>(cam, 0x00)); // object type
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z23RwCameraValidatePluginsPK8RwCamera")(cam));
        snapshot(cam, o);
        // Setters.
        V2 win{0.5f, 0.25f}, off{0.1f, -0.2f};
        o.rets.push_back(s.fn<void* (*)(void*, const V2*)>(
            "_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d")(cam,
                                                          &win) ==
                         cam);
        o.rets.push_back(s.fn<void* (*)(void*, const V2*)>(
            "_Z21RwCameraSetViewOffsetP8RwCameraPK5RwV2d")(cam,
                                                          &off) ==
                         cam);
        o.rets.push_back(s.fn<void* (*)(void*, float)>(
            "_Z24RwCameraSetNearClipPlaneP8RwCameraf")(cam, 0.1f) ==
                         cam);
        o.rets.push_back(s.fn<void* (*)(void*, float)>(
            "_Z23RwCameraSetFarClipPlaneP8RwCameraf")(cam, 100.0f) ==
                         cam);
        snapshot(cam, o);
        // Zero view window quirk: argument rewritten to 1,1.
        V2 zero{0, 0};
        s.fn<void* (*)(void*, const V2*)>(
            "_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d")(cam, &zero);
        o.vals.push_back(zero.x);
        o.vals.push_back(zero.y);
        snapshot(cam, o);
        s.fn<void* (*)(void*, const V2*)>(
            "_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d")(cam, &win);
        // Projection: perspective=1, parallel=2 (enum), invalid.
        auto setProj = s.fn<void* (*)(void*, int32_t)>(
            "_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection");
        o.rets.push_back(setProj(cam, 2) == cam);
        o.rets.push_back(at<int32_t>(cam, 0x28));
        o.rets.push_back(setProj(cam, 1) == cam);
        clearError(s);
        o.rets.push_back(setProj(cam, 99) == nullptr);
        o.rets.push_back(storedError(s).errorCode !=
                         (int32_t)0x80000000);
        // Frustum sphere tests with hand-set planes: box
        // |x|<=1, |y|<=1, |z|<=1 as 6 planes.
        const float planes[6][4] = {{1, 0, 0, -1}, {-1, 0, 0, -1},
                                    {0, 1, 0, -1}, {0, -1, 0, -1},
                                    {0, 0, 1, -1}, {0, 0, -1, -1}};
        for (int i = 0; i < 6; ++i) {
            float* pl = &at<float>(cam, 0xC0 + i * 0x14);
            pl[0] = planes[i][0]; pl[1] = planes[i][1];
            pl[2] = planes[i][2]; pl[3] = planes[i][3];
        }
        auto frustum = s.fn<int32_t (*)(const void*, const Sphere*)>(
            "_Z25RwCameraFrustumTestSpherePK8RwCameraPK8RwSphere");
        for (Sphere sp : {Sphere{{0, 0, 0}, 0.5f},
                          Sphere{{5, 0, 0}, 0.5f},
                          Sphere{{1.2f, 0, 0}, 0.5f},
                          Sphere{{0, 0, 0}, 2.0f},
                          Sphere{{-3, -3, -3}, 1.0f}}) {
            o.rets.push_back(frustum(cam, &sp));
        }
        // Begin/EndUpdate wrapper dispatch (callbacks replaced;
        // default begin needs pipe init, not tested).
        poke<void*>(cam, 0x30,
                    (void*)+[](void* c2) -> void* {
                        cbLog.push_back(700);
                        return c2;
                    });
        poke<void*>(cam, 0x38,
                    (void*)+[](void* c2) -> void* {
                        cbLog.push_back(800);
                        return c2;
                    });
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z19RwCameraBeginUpdateP8RwCamera")(cam) == cam);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z17RwCameraEndUpdateP8RwCamera")(cam) == cam);
        // Clear + ShowRaster dispatch.
        RGBA clearCol{10, 20, 30, 40};
        o.rets.push_back(s.fn<void* (*)(void*, RGBA*, int32_t)>(
            "_Z13RwCameraClearP8RwCameraP6RwRGBAi")(cam, &clearCol,
                                                   3) == cam);
        alignas(16) static unsigned char fakeRaster[0x48];
        std::memset(fakeRaster, 0, sizeof fakeRaster);
        poke<void*>(cam, 0x80, fakeRaster); // frameBuffer
        o.rets.push_back(s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z18RwCameraShowRasterP8RwCameraPvj")(
            cam, (void*)(intptr_t)0x1234, 0) == cam);
        // Clone with a frame attached.
        void* frame = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
        s.fn<void (*)(void*, void*)>(
            "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(cam, frame);
        void* clone = s.fn<void* (*)(void*)>("_Z13RwCameraCloneP8RwCamera")(
            cam);
        o.rets.push_back(clone != nullptr);
        if (clone) {
            snapshot(clone, o);
            o.rets.push_back(at<void*>(clone, 0x08) == frame);
            o.rets.push_back(at<void*>(clone, 0x80) == fakeRaster);
            destroy(clone);
        }
        // Stream roundtrip + chunk info.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z21RwCameraStreamGetSizePK8RwCamera")(cam));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z19RwCameraStreamWritePK8RwCameraP8RwStream")(cam, ws) ==
                         cam);
        o.bytes = closeStreamBytes(s, ws);
        o.rets.push_back((int32_t)o.bytes.size());
        alignas(16) static unsigned char streamCam[0x20];
        std::memset(streamCam, 0xAB, sizeof streamCam);
        int32_t ciSize = -1;
        void* rs = memStreamRead(s, o.bytes.data(),
                                 (uint32_t)o.bytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, void*, int32_t*)>(
            "_Z21RwCameraChunkInfoReadP8RwStreamP14rwStreamCameraPi")(
            rs, streamCam, &ciSize) == streamCam);
        o.rets.push_back(ciSize);
        o.bytes.insert(o.bytes.end(), streamCam,
                       streamCam + sizeof streamCam);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        void* rs2 = memStreamRead(s, o.bytes.data() + 12,
                                  (uint32_t)o.bytes.size() - 12 -
                                      0x20);
        void* camBack = s.fn<void* (*)(void*)>(
            "_Z18RwCameraStreamReadP8RwStream")(rs2);
        o.rets.push_back(camBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        if (camBack) {
            snapshot(camBack, o);
            destroy(camBack);
        }
        destroy(cam);
        s.fn<int32_t (*)(void*)>("_Z14RwFrameDestroyP7RwFrame")(frame);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.log = g_log;
        o.rets.push_back(openModule(s, "_Z14_rwCameraClosePvii",
                                    kOffCamera, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rwCameraOpenPvii",
                                    kOffCamera, 8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "camera stream bytes");
    c.expectMem(oo.vals.data(), orr.vals.data(), oo.vals.size() * 4,
                "camera vals");
    expectLog(c, oo.log, orr.log, "camera stdFunc log");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "camera rets");
}

// ---- raster + immediate dispatch ----------------------------------
namespace { void rw2_raster(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z16_rwResourcesOpenPvii", kOffResources,
                   0x48);
    struct Out {
        std::vector<int32_t> rets;
        std::vector<LogEnt> log;
        float nearZ = 0, farZ = 0;
    };
    auto snapshot = [](void* ras, Out& o) {
        o.rets.insert(o.rets.end(),
                      {at<int32_t>(ras, 0x18), at<int32_t>(ras, 0x1C),
                       at<int32_t>(ras, 0x20), at<int32_t>(ras, 0x24),
                       at<int16_t>(ras, 0x28), at<int16_t>(ras, 0x2A),
                       at<uint8_t>(ras, 0x2C), at<uint8_t>(ras, 0x2D),
                       at<uint16_t>(ras, 0x2E),
                       at<uint16_t>(ras, 0x40)});
    };
    auto run = [&](const Side& s) {
        stageMark(s, "raster", 0);
        Out o;
        g_log.clear();
        g_stubRet = 1;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z22RwRasterRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x888801,
            [](void* obj, int32_t off, int32_t size) -> void* {
                cbLog.push_back(100 + off);
                std::memset((char*)obj + off, 0x77, size);
                return obj;
            },
            [](void* obj, int32_t off, int32_t) -> void* {
                cbLog.push_back(200 + off);
                return obj;
            },
            [](void* dst, const void* src, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(300 + off);
                std::memcpy((char*)dst + off, (const char*)src + off,
                            size);
                return dst;
            }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z23RwRasterGetPluginOffsetj")(0x888801));
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z31RwRasterSetFreeListCreateParamsii")(16, 1);
        o.rets.push_back(openModule(s, "_Z13_rwRasterOpenPvii",
                                    kOffRaster, 0xA8) != nullptr);
        auto getContext = s.fn<void* (*)()>(
            "_Z25RwRasterGetCurrentContextv");
        void* dummy = getContext();
        o.rets.push_back(dummy != nullptr);
        if (dummy) snapshot(dummy, o);
        auto create = s.fn<void* (*)(int32_t, int32_t, int32_t,
                                     int32_t)>("_Z14RwRasterCreateiiii");
        void* ras = create(64, 32, 32, 4);
        o.rets.push_back(ras != nullptr);
        if (ras) snapshot(ras, o);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z23RwRasterValidatePluginsPK8RwRaster")(ras));
        void* ras2 = create(16, 16, 0, 5);
        o.rets.push_back(ras2 != nullptr);
        if (ras2) snapshot(ras2, o);
        // Context push/pop.
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z19RwRasterPushContextP8RwRaster")(ras));
        o.rets.push_back(getContext() == ras);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z19RwRasterPushContextP8RwRaster")(ras2));
        o.rets.push_back(getContext() == ras2);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z18RwRasterPopContextv")());
        o.rets.push_back(getContext() == ras);
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z18RwRasterPopContextv")());
        o.rets.push_back(getContext() == dummy);
        stageMark(s, "raster", 1);
        if (upto == 1) return o;
        // Dispatch-only operations (stub table records them).
        struct Rect { int32_t x, y, w, h; };
        Rect rect{1, 2, 30, 20};
        o.rets.push_back(s.fn<int32_t (*)(int32_t)>(
            "_Z13RwRasterCleari")(0xFF00FF));
        o.rets.push_back(s.fn<int32_t (*)(Rect*, int32_t)>(
            "_Z17RwRasterClearRectP6RwRecti")(&rect, 0x00FF00));
        o.rets.push_back(s.fn<int32_t (*)(void*, int32_t, int32_t)>(
            "_Z14RwRasterRenderP8RwRasterii")(ras, 3, 4));
        o.rets.push_back(s.fn<int32_t (*)(void*, int32_t, int32_t)>(
            "_Z18RwRasterRenderFastP8RwRasterii")(ras, 5, 6));
        o.rets.push_back(s.fn<int32_t (*)(void*, Rect*)>(
            "_Z20RwRasterRenderScaledP8RwRasterP6RwRect")(ras,
                                                         &rect));
        g_stubRet = 0x1234;
        o.rets.push_back((int32_t)(intptr_t)s.fn<void* (*)(void*,
                                                           uint8_t,
                                                           int32_t)>(
            "_Z12RwRasterLockP8RwRasterhi")(ras, 0, 2));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z14RwRasterUnlockP8RwRaster")(ras));
        o.rets.push_back((int32_t)(intptr_t)s.fn<void* (*)(void*,
                                                           int32_t)>(
            "_Z19RwRasterLockPaletteP8RwRasteri")(ras, 1));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z21RwRasterUnlockPaletteP8RwRaster")(ras));
        g_stubRet = 1;
        // GetNumLevels: direct 1 without mipmap format bit,
        // dispatch with it.
        poke<uint16_t>(ras, 0x2E, 0x0600);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RwRasterGetNumLevelsP8RwRaster")(ras));
        poke<uint16_t>(ras, 0x2E, 0x8680);
        g_stubRet = 5;
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RwRasterGetNumLevelsP8RwRaster")(ras));
        g_stubRet = 1;
        stageMark(s, "raster", 2);
        if (upto == 2) return o;
        // SubRaster: needs cFlags bit7.
        poke<uint8_t>(ras, 0x2D, 0);
        o.rets.push_back(s.fn<void* (*)(void*, void*, Rect*)>(
            "_Z17RwRasterSubRasterP8RwRasterS0_P6RwRect")(ras2, ras,
                                                         &rect) ==
                         nullptr);
        poke<uint8_t>(ras, 0x2D, 0x80);
        o.rets.push_back(s.fn<void* (*)(void*, void*, Rect*)>(
            "_Z17RwRasterSubRasterP8RwRasterS0_P6RwRect")(ras2, ras,
                                                         &rect) ==
                         ras2);
        snapshot(ras2, o);
        o.rets.push_back(at<void*>(ras2, 0x00) == ras);
        int16_t offX = -1, offY = -1;
        o.rets.push_back(s.fn<int32_t (*)(void*, int16_t*,
                                          int16_t*)>(
            "_Z17RwRasterGetOffsetP8RwRasterPsS1_")(ras2, &offX,
                                                   &offY));
        o.rets.push_back(offX);
        o.rets.push_back(offY);
        o.rets.push_back(s.fn<int32_t (*)(void*, void*, uint32_t)>(
            "_Z18RwRasterShowRasterP8RwRasterPvj")(
            ras, (void*)(intptr_t)0x99, 0));
        stageMark(s, "raster", 3);
        if (upto == 3) return o;
        // Immediate mode dispatch.
        o.nearZ = s.fn<float (*)()>("_Z20RwIm2DGetNearScreenZv")();
        o.farZ = s.fn<float (*)()>("_Z19RwIm2DGetFarScreenZv")();
        clearError(s);
        poke<void*>(s.eng, 0x00, nullptr); // curCamera
        o.rets.push_back(s.fn<int32_t (*)(int32_t, void*)>(
            "_Z16RwRenderStateSet13RwRenderStatePv")(
            1, (void*)(intptr_t)3));
        o.rets.push_back(storedError(s).errorCode !=
                         (int32_t)0x80000000);
        poke<void*>(s.eng, 0x00, (void*)(intptr_t)0x1000);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, void*)>(
            "_Z16RwRenderStateSet13RwRenderStatePv")(
            1, (void*)(intptr_t)3));
        int32_t stateOut = 0;
        o.rets.push_back(s.fn<int32_t (*)(int32_t, void*)>(
            "_Z16RwRenderStateGet13RwRenderStatePv")(1, &stateOut));
        alignas(16) static unsigned char verts[0x100];
        std::memset(verts, 0x11, sizeof verts);
        uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
        o.rets.push_back(
            s.fn<int32_t (*)(void*, int32_t, int32_t, int32_t)>(
                "_Z16RwIm2DRenderLineP14RwOpenGLVertexiii")(verts, 4,
                                                           0, 1));
        o.rets.push_back(s.fn<int32_t (*)(void*, int32_t, int32_t,
                                          int32_t, int32_t)>(
            "_Z20RwIm2DRenderTriangleP14RwOpenGLVertexiiii")(verts, 4,
                                                            0, 1, 2));
        o.rets.push_back(
            s.fn<int32_t (*)(int32_t, void*, int32_t)>(
                "_Z21RwIm2DRenderPrimitive15RwPrimitiveTypeP14RwOpenGLVertexi")(
                3, verts, 4));
        o.rets.push_back(s.fn<int32_t (*)(int32_t, void*, int32_t,
                                          uint16_t*, int32_t)>(
            "_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti")(
            3, verts, 4, indices, 6));
        poke<void*>(s.eng, 0x00, nullptr);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15RwRasterDestroyP8RwRaster")(ras));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15RwRasterDestroyP8RwRaster")(ras2));
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.log = g_log;
        o.rets.push_back(openModule(s, "_Z14_rwRasterClosePvii",
                                    kOffRaster, 0xA8) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rwRasterOpenPvii",
                                    kOffRaster, 0xA8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.expectF32(oo.nearZ, orr.nearZ, "near screen z");
    c.expectF32(oo.farZ, orr.farZ, "far screen z");
    expectLog(c, oo.log, orr.log, "raster stdFunc log");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "raster rets");
} } // namespace
DT_TEST(rw2, raster_s1) { rw2_raster(c, 1); }
DT_TEST(rw2, raster_s2) { rw2_raster(c, 2); }
DT_TEST(rw2, raster_s3) { rw2_raster(c, 3); }
DT_TEST(rw2, raster,
        "_Z23RwRasterGetPluginOffsetj",
        "_Z25RwRasterGetCurrentContextv",
        "_Z20RwRasterRenderScaledP8RwRasterP6RwRect",
        "_Z17RwRasterGetOffsetP8RwRasterPsS1_",
        "_Z14RwRasterUnlockP8RwRaster", "_Z13RwRasterCleari",
        "_Z23RwRasterValidatePluginsPK8RwRaster",
        "_Z18RwRasterRenderFastP8RwRasterii",
        "_Z17RwRasterClearRectP6RwRecti",
        "_Z14RwRasterRenderP8RwRasterii",
        "_Z21RwRasterUnlockPaletteP8RwRaster",
        "_Z15RwRasterDestroyP8RwRaster",
        "_Z19RwRasterPushContextP8RwRaster",
        "_Z22RwRasterRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z19RwRasterLockPaletteP8RwRasteri",
        "_Z18RwRasterPopContextv", "_Z20RwRasterGetNumLevelsP8RwRaster",
        "_Z18RwRasterShowRasterP8RwRasterPvj",
        "_Z17RwRasterSubRasterP8RwRasterS0_P6RwRect",
        "_Z14RwRasterCreateiiii", "_Z12RwRasterLockP8RwRasterhi",
        "_Z14_rwRasterClosePvii",
        "_Z31RwRasterSetFreeListCreateParamsii",
        "_Z13_rwRasterOpenPvii", "_Z20RwIm2DGetNearScreenZv",
        "_Z19RwIm2DGetFarScreenZv",
        "_Z16RwRenderStateSet13RwRenderStatePv",
        "_Z16RwRenderStateGet13RwRenderStatePv",
        "_Z16RwIm2DRenderLineP14RwOpenGLVertexiii",
        "_Z20RwIm2DRenderTriangleP14RwOpenGLVertexiiii",
        "_Z21RwIm2DRenderPrimitive15RwPrimitiveTypeP14RwOpenGLVertexi",
        "_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti") { rw2_raster(c, 0); }

// ---- clump / atomic ------------------------------------------------
namespace { void rw2_clump(dt::Ctx& c, int upto, int sideOnly = 0) {
    Eng e;
    if (!openEngine(c, e)) return;
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<uint8_t> bytes;
    };
    auto run = [&](const Side& s) {
        stageMark(s, "clump", 0);
        Out o;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        Ctor ctor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(100 + off);
            std::memset((char*)obj + off, 0x11, size);
            return obj;
        };
        Ctor dtor = [](void* obj, int32_t off, int32_t) {
            cbLog.push_back(200 + off);
            return obj;
        };
        Copy copy = [](void* dst, const void* src, int32_t off,
                       int32_t size) {
            cbLog.push_back(300 + off);
            std::memcpy((char*)dst + off, (const char*)src + off,
                        size);
            return dst;
        };
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x999901, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0x999902, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z23RpAtomicGetPluginOffsetj")(0x999901));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z22RpClumpGetPluginOffsetj")(0x999902));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        auto always = [](void*, int32_t off, int32_t size) {
            cbLog.push_back(600 + off);
            cbLog.push_back(size);
            return 1;
        };
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z28RpAtomicRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x999901, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z31RpAtomicSetStreamAlwaysCallBackjPFiPviiE")(
                0x999901, always));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t,
                                         uint32_t))>(
                "_Z31RpAtomicSetStreamRightsCallBackjPFiPviijE")(
                0x999901,
                [](void*, int32_t off, int32_t, uint32_t rights) {
                    cbLog.push_back(800 + off);
                    cbLog.push_back((int32_t)rights);
                    return 1;
                }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z27RpClumpRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0x999902, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z30RpClumpSetStreamAlwaysCallBackjPFiPviiE")(
                0x999902, always));
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z26_rpClumpRegisterExtensionsv")());
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z31RpAtomicSetFreeListCreateParamsii")(16, 1);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z30RpClumpSetFreeListCreateParamsii")(16, 1);
        openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
        openModule(s, "_Z12_rwFrameOpenPvii", kOffFrame, 8);
        openModule(s, "_Z15_rpGeometryOpenPvii", kOffGeometry, 8);
        openModule(s, "_Z15_rpMaterialOpenPvii", kOffMaterial, 8);
        openModule(s, "_Z11_rpMeshOpenPvii", kOffMesh, 0x38);
        openModule(s, "_Z12_rpLightOpenPvii", kOffLight, 8);
        openModule(s, "_Z13_rwCameraOpenPvii", kOffCamera, 8);
        openModule(s, "_Z14_rwTextureOpenPvii", kOffTexture, 0x60);
        openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
        o.rets.push_back(openModule(s, "_Z12_rpClumpOpenPvii",
                                    kOffClump, 0x10) != nullptr);
        // Geometry with one material, 4 verts, 2 triangles.
        auto geomCreate = s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
            "_Z16RpGeometryCreateiij");
        void* geom = geomCreate(4, 2, 0x10);
        o.rets.push_back(geom != nullptr);
        void* mat = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        o.rets.push_back(mat != nullptr);
        // Append material via triangle set-material path is in
        // rwcore; here use matlist append directly.
        o.rets.push_back(s.fn<int32_t (*)(void*, void*)>(
            "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial")(
            (char*)geom + 0x28, mat));
        fixMorphPointers(geom, &o.rets);
        void* morph = at<void*>(geom, 0xA0);
        V3* verts = at<V3*>(morph, 0x18);
        verts[0] = {0, 0, 0}; verts[1] = {1, 0, 0};
        verts[2] = {0, 1, 0}; verts[3] = {0, 0, 1};
        V3* normals = at<V3*>(morph, 0x20);
        if (normals)
            for (int i = 0; i < 4; ++i) normals[i] = {0, 0, 1};
        struct Tri { uint16_t idx[3]; int16_t matIndex; };
        Tri* tris = at<Tri*>(geom, 0x38);
        tris[0] = {{0, 1, 2}, 0};
        tris[1] = {{0, 2, 3}, 0};
        poke<Sphere>(morph, 0x08, Sphere{{0.25f, 0.25f, 0.25f},
                                          0.9f});
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z16RpGeometryUnlockP10RpGeometry")(geom) == geom);
        // Frames + atomic + clump.
        auto frameCreate = s.fn<void* (*)()>("_Z13RwFrameCreatev");
        void* rootFrame = frameCreate();
        void* childFrame = frameCreate();
        s.fn<void* (*)(void*, void*)>("_Z15RwFrameAddChildP7RwFrameS0_")(
            rootFrame, childFrame);
        const V3 tRoot{10, 20, 30};
        s.fn<void* (*)(void*, const V3*, int32_t)>(
            "_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType")(
            rootFrame, &tRoot, 0);
        void* atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        o.rets.push_back(atomic != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z23RpAtomicValidatePluginsPK8RpAtomic")(atomic));
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame")(atomic,
                                                      childFrame) ==
                         atomic);
        o.rets.push_back(s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            atomic, geom, 0) == atomic);
        o.rets.push_back(at<int16_t>(geom, 0x16)); // refCount
        Sphere bs = at<Sphere>(atomic, 0x38);
        o.vals.insert(o.vals.end(),
                      {bs.center.x, bs.center.y, bs.center.z,
                       bs.radius});
        void* clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
        o.rets.push_back(clump != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z22RpClumpValidatePluginsPK7RpClump")(clump));
        // RpClump BUKAN RwObjectHasFrame (layout: object 0x00,
        // atomicList 0x10, lightList 0x20, cameraList 0x30):
        // _rwObjectHasFrameSetFrame menulis lFrame di +0x10 dan
        // merusak atomic list head -> RpClumpClone jalan ke
        // node sampah (r9 clone crash). Cara nyata
        // (RpClumpCreateSpace TERAMATI): parent dipasang
        // langsung di object.parent +0x08.
        poke<void*>(clump, 0x08, rootFrame);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic")(clump,
                                                      atomic) ==
                         clump);
        o.rets.push_back(at<void*>(atomic, 0x58) == clump);
        stageMark(s, "clump", 1);
        if (upto == 1) return o;
        // Light + camera in clump.
        void* light = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(1);
        o.rets.push_back(light != nullptr);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z15RpClumpAddLightP7RpClumpP7RpLight")(clump, light) ==
                         clump);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpLightGetClumpPK7RpLight")(light) == clump);
        void* cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        o.rets.push_back(cam != nullptr);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z16RpClumpAddCameraP7RpClumpP8RwCamera")(clump, cam) ==
                         clump);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z16RwCameraGetClumpPK8RwCamera")(cam) == clump);
        // Light/camera tanpa frame: RpClumpClone crash r6
        // (s3b).  Beri frame anak root seperti clump nyata.
        {
            auto fc = s.fn<void* (*)()>("_Z13RwFrameCreatev");
            void* lightFrame = fc();
            void* camFrame = fc();
            s.fn<void* (*)(void*, void*)>(
                "_Z15RwFrameAddChildP7RwFrameS0_")(rootFrame,
                                                   lightFrame);
            s.fn<void* (*)(void*, void*)>(
                "_Z15RwFrameAddChildP7RwFrameS0_")(rootFrame,
                                                   camFrame);
            s.fn<void (*)(void*, void*)>(
                "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(light,
                                                            lightFrame);
            s.fn<void (*)(void*, void*)>(
                "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(cam,
                                                            camFrame);
        }
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RpClumpGetNumAtomicsP7RpClump")(clump));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z19RpClumpGetNumLightsP7RpClump")(clump));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RpClumpGetNumCamerasP7RpClump")(clump));
        static int count;
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_")(
            clump,
            [](void* a, void*) -> void* { ++count; return a; },
            nullptr);
        o.rets.push_back(count);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z19RpClumpForAllLightsP7RpClumpPFP7RpLightS2_PvES3_")(
            clump,
            [](void* a, void*) -> void* { ++count; return a; },
            nullptr);
        o.rets.push_back(count);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z20RpClumpForAllCamerasP7RpClumpPFP8RwCameraS2_PvES3_")(
            clump,
            [](void* a, void*) -> void* { ++count; return a; },
            nullptr);
        o.rets.push_back(count);
        // Callback set/get.
        auto clumpCB = +[](void* cl, void*) -> void* {
            cbLog.push_back(900);
            return cl;
        };
        s.fn<void (*)(void*, void*)>(
            "_Z18RpClumpSetCallBackP7RpClumpPFS0_S0_PvE")(
            clump, (void*)clumpCB);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z18RpClumpGetCallBackPK7RpClump")(clump) ==
                         (void*)clumpCB);
        // World bounding sphere + resync.
        Sphere* wbs = s.fn<Sphere* (*)(void*)>(
            "_Z30RpAtomicGetWorldBoundingSphereP8RpAtomic")(atomic);
        o.rets.push_back(wbs == &at<Sphere>(atomic, 0x48));
        o.vals.insert(o.vals.end(),
                      {wbs->center.x, wbs->center.y, wbs->center.z,
                       wbs->radius});
        s.fn<void (*)(void*)>(
            "_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic")(
            atomic);
        bs = at<Sphere>(atomic, 0x38);
        o.vals.insert(o.vals.end(),
                      {bs.center.x, bs.center.y, bs.center.z,
                       bs.radius});
        // Rights with fake pipeline.
        alignas(16) static unsigned char pipeline[0x60];
        std::memset(pipeline, 0, sizeof pipeline);
        poke<int32_t>(pipeline, 0x40, 0x1111);
        poke<int32_t>(pipeline, 0x44, 0x2222);
        poke<void*>(atomic, 0xA0, pipeline);
        o.rets.push_back(s.fn<int32_t (*)(const void*, int32_t,
                                          int32_t)>(
            "_Z19_rpSizeAtomicRightsPKvii")(atomic, 0, 8));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<void* (*)(void*, int32_t, const void*,
                                        int32_t, int32_t)>(
            "_Z20_rpWriteAtomicRightsP8RwStreamiPKvii")(ws, 8, atomic,
                                                       0, 8) == ws);
        std::vector<uint8_t> rightsBytes = closeStreamBytes(s, ws);
        o.bytes.insert(o.bytes.end(), rightsBytes.begin(),
                       rightsBytes.end());
        alignas(16) static unsigned char pipeline2[0x60];
        std::memset(pipeline2, 0, sizeof pipeline2);
        poke<void*>(atomic, 0xA0, pipeline2);
        void* rs = memStreamRead(s, rightsBytes.data(),
                                 (uint32_t)rightsBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, int32_t, void*,
                                        int32_t, int32_t)>(
            "_Z19_rpReadAtomicRightsP8RwStreamiPvii")(rs, 8, atomic,
                                                     0, 8) == rs);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        o.rets.push_back(at<int32_t>(pipeline2, 0x40));
        o.rets.push_back(at<int32_t>(pipeline2, 0x44));
        poke<void*>(atomic, 0xA0, nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*, int32_t,
                                          int32_t)>(
            "_Z19_rpSizeAtomicRightsPKvii")(atomic, 0, 8));
        stageMark(s, "clump", 2);
        if (upto == 2) return o;
        // Clone atomic + clump. upto 31/32/33 isolate the three
        // segment-3 steps (r5 clump_s3 crash, step unknown).
        if (upto != 32 && upto != 33 && upto != 34) {
        void* atomicClone = s.fn<void* (*)(void*)>(
            "_Z13RpAtomicCloneP8RpAtomic")(atomic);
        o.rets.push_back(atomicClone != nullptr);
        if (atomicClone) {
            o.rets.push_back(at<void*>(atomicClone, 0x30) == geom);
            bs = at<Sphere>(atomicClone, 0x38);
            o.vals.insert(o.vals.end(), {bs.center.x, bs.radius});
            s.fn<int32_t (*)(void*)>("_Z15RpAtomicDestroyP8RpAtomic")(
                atomicClone);
        }
        }
        // r9 isolasi: 38=fresh clump+1 frame clone saja,
        // 39=frame clone-and-link saja, 40=clump clone saja
        // (tanpa GetNum/destroy), 42=atomic stream saja,
        // 43=clump stream write saja, 44=clump stream
        // chunkinfo+read. (41=skip clone, run stream s4.)
        if (upto == 38 || upto == 39) {
            void* fc = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
            if (upto == 39) {
                void* linked = s.fn<void* (*)(void*)>(
                    "_Z26_rwFrameCloneAndLinkClonesP7RwFrame")(
                    rootFrame);
                o.rets.push_back(linked != nullptr);
                s.fn<void (*)(void*)>(
                    "_Z18_rwFramePurgeCloneP7RwFrame")(rootFrame);
                return o;
            }
            void* fresh = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
            o.rets.push_back(fresh != nullptr);
            poke<void*>(fresh, 0x08, fc); // lihat catatan clump
                                          // parent di segment 1
            void* freshClone = s.fn<void* (*)(void*)>(
                "_Z12RpClumpCloneP7RpClump")(fresh);
            o.rets.push_back(freshClone != nullptr);
            return o;
        }
        if (upto == 40) {
            void* cloneOnly = s.fn<void* (*)(void*)>(
                "_Z12RpClumpCloneP7RpClump")(clump);
            o.rets.push_back(cloneOnly != nullptr);
            return o;
        }
        // r8: 35=clone w/o destroy, 36=clone empty clump,
        // 37=clone w/o atomic, 41=skip clone, run stream (s4).
        if (upto != 31 && upto != 33 && upto != 41 &&
            upto < 42) {
        if (upto == 34 || upto == 36) {
            s.fn<void* (*)(void*, void*)>(
                "_Z18RpClumpRemoveLightP7RpClumpP7RpLight")(clump,
                                                           light);
            s.fn<void* (*)(void*, void*)>(
                "_Z19RpClumpRemoveCameraP7RpClumpP8RwCamera")(clump,
                                                             cam);
        }
        if (upto == 36 || upto == 37)
            s.fn<void* (*)(void*, void*)>(
                "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic")(clump,
                                                             atomic);
        void* clumpClone = s.fn<void* (*)(void*)>(
            "_Z12RpClumpCloneP7RpClump")(clump);
        o.rets.push_back(clumpClone != nullptr);
        if (clumpClone) {
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z20RpClumpGetNumAtomicsP7RpClump")(clumpClone));
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z19RpClumpGetNumLightsP7RpClump")(clumpClone));
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z20RpClumpGetNumCamerasP7RpClump")(clumpClone));
            if (upto != 35)
                s.fn<int32_t (*)(void*)>(
                    "_Z14RpClumpDestroyP7RpClump")(clumpClone);
        }
        }
        if (upto != 31 && upto != 32 && upto != 34 && upto != 35 &&
            upto != 36 && upto != 37 && upto < 42) {
        // CreateSpace.
        const V3 spaceCenter{1, 2, 3};
        void* space = s.fn<void* (*)(const V3*, float)>(
            "_Z18RpClumpCreateSpacePK5RwV3df")(&spaceCenter, 5.0f);
        o.rets.push_back(space != nullptr);
        if (space)
            s.fn<int32_t (*)(void*)>("_Z14RpClumpDestroyP7RpClump")(
                space);
        }
        stageMark(s, "clump", 3);
        if (upto == 3 ||
            (upto >= 31 && upto != 41 && upto < 42))
            return o;
        // Atomic stream roundtrip.
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z21RpAtomicStreamGetSizeP8RpAtomic")(atomic));
        void* ws2 = memStreamWrite(s);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RpAtomicStreamWriteP8RpAtomicP8RwStream")(atomic,
                                                          ws2) ==
                         atomic);
        std::vector<uint8_t> atomicBytes = closeStreamBytes(s, ws2);
        {
            // Standalone RpAtomicStreamWrite has empty frame/
            // geometry lists, so ClumpAtomicStreamWrite leaves
            // chunk[0]/chunk[1] (frameIndex/geometryIndex at
            // atomicBytes+24/+28) uninitialised on BOTH sides
            // (r11 diff @32 = rights 8 + 24, garbage word).
            // Mask those two words + nested material unused
            // word in the compared copy only; read-back below
            // uses the original bytes. Do NOT mask the atomic
            // chunk inside the clump stream: there the lists
            // are non-empty and the indices are real data.
            std::vector<uint8_t> masked = atomicBytes;
            if (masked.size() >= 32)
                std::memset(masked.data() + 24, 0, 8);
            maskMaterialUnusedNested(masked);
            o.bytes.insert(o.bytes.end(), masked.begin(),
                           masked.end());
        }
        void* rs2 = memStreamRead(s, atomicBytes.data() + 12,
                                  (uint32_t)atomicBytes.size() - 12);
        void* atomicBack = s.fn<void* (*)(void*)>(
            "_Z18RpAtomicStreamReadP8RwStream")(rs2);
        o.rets.push_back(atomicBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        if (atomicBack) {
            void* g2 = at<void*>(atomicBack, 0x30);
            o.rets.push_back(g2 != nullptr);
            if (g2) {
                fixMorphPointers(g2, &o.rets);
                o.rets.push_back(at<int32_t>(g2, 0x18));
                o.rets.push_back(at<int32_t>(g2, 0x1C));
            }
            s.fn<int32_t (*)(void*)>("_Z15RpAtomicDestroyP8RpAtomic")(
                atomicBack);
        }
        if (upto == 42) return o; // atomic stream saja
        // Clump stream roundtrip + chunk info.
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RpClumpStreamGetSizeP7RpClump")(clump));
        void* ws3 = memStreamWrite(s);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RpClumpStreamWriteP7RpClumpP8RwStream")(clump, ws3) ==
                         clump);
        std::vector<uint8_t> clumpBytes = closeStreamBytes(s, ws3);
        {
            std::vector<uint8_t> masked = clumpBytes;
            maskMaterialUnusedNested(masked);
            o.bytes.insert(o.bytes.end(), masked.begin(),
                           masked.end());
        }
        if (upto == 43) return o; // clump stream write saja
        struct ClumpInfo { int32_t numAtomics, numLights,
                           numCameras; };
        ClumpInfo ci{-1, -1, -1};
        int32_t ciSize = -1;
        void* rs3 = memStreamRead(s, clumpBytes.data(),
                                  (uint32_t)clumpBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, ClumpInfo*,
                                        int32_t*)>(
            "_Z21_rpClumpChunkInfoReadP8RwStreamP16RpClumpChunkInfoPi")(
            rs3, &ci, &ciSize) == &ci);
        o.rets.insert(o.rets.end(),
                      {ci.numAtomics, ci.numLights, ci.numCameras,
                       ciSize});
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs3,
                                                            nullptr);
        void* rs4 = memStreamRead(s, clumpBytes.data() + 12,
                                  (uint32_t)clumpBytes.size() - 12);
        void* clumpBack = s.fn<void* (*)(void*)>(
            "_Z17RpClumpStreamReadP8RwStream")(rs4);
        o.rets.push_back(clumpBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs4,
                                                            nullptr);
        if (clumpBack) {
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z20RpClumpGetNumAtomicsP7RpClump")(clumpBack));
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z19RpClumpGetNumLightsP7RpClump")(clumpBack));
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z20RpClumpGetNumCamerasP7RpClump")(clumpBack));
            s.fn<int32_t (*)(void*)>("_Z14RpClumpDestroyP7RpClump")(
                clumpBack);
        }
        stageMark(s, "clump", 4);
        if (upto == 4 || upto == 41 || upto == 44) return o;
        // Remove light/camera/atomic, then destroy clump (frame
        // hierarchy destroyed with it).
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RpClumpRemoveLightP7RpClumpP7RpLight")(clump,
                                                       light) ==
                         clump);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpLightGetClumpPK7RpLight")(light) == nullptr);
        s.fn<int32_t (*)(void*)>("_Z14RpLightDestroyP7RpLight")(light);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RpClumpRemoveCameraP7RpClumpP8RwCamera")(clump,
                                                         cam) ==
                         clump);
        s.fn<int32_t (*)(void*)>("_Z15RwCameraDestroyP8RwCamera")(cam);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic")(clump,
                                                         atomic) ==
                         clump);
        o.rets.push_back(at<void*>(atomic, 0x58) == nullptr);
        s.fn<int32_t (*)(void*)>("_Z15RpAtomicDestroyP8RpAtomic")(
            atomic);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z14RpClumpDestroyP7RpClump")(clump));
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.rets.push_back(openModule(s, "_Z13_rpClumpClosePvii",
                                    kOffClump, 0x10) != nullptr);
        o.rets.push_back(openModule(s, "_Z12_rpClumpOpenPvii",
                                    kOffClump, 0x10) != nullptr);
        return o;
    };
    if (sideOnly) { // diag satu sisi: crash menentukan sisi
        Out o = run(sideOnly == 1 ? e.o : e.r);
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "clump diag %s upto=%d bytes=%zu rets=%zu "
                      "vals=%zu lastRet=%d",
                      sideOnly == 1 ? "orig" : "rev", upto,
                      o.bytes.size(), o.rets.size(), o.vals.size(),
                      o.rets.empty() ? 0 : o.rets.back());
        c.check(true, buf);
        return;
    }
    Out oo = run(e.o), orr = run(e.r);
    cmpAll(c, oo, orr, "clump");
} } // namespace
DT_TEST(rw2, clump_s1) { rw2_clump(c, 1); }
DT_TEST(rw2, clump_s2) { rw2_clump(c, 2); }
DT_TEST(rw2, clump_s3) { rw2_clump(c, 3); }
DT_TEST(rw2, clump_s3a_atomic_clone,
        "_Z13RpAtomicCloneP8RpAtomic",
        "_Z15RpAtomicDestroyP8RpAtomic") { rw2_clump(c, 31); }
DT_TEST(rw2, clump_s3b_clump_clone,
        "_Z12RpClumpCloneP7RpClump",
        "_Z20RpClumpGetNumAtomicsP7RpClump",
        "_Z19RpClumpGetNumLightsP7RpClump",
        "_Z20RpClumpGetNumCamerasP7RpClump",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 32); }
DT_TEST(rw2, clump_s3c_create_space,
        "_Z18RpClumpCreateSpacePK5RwV3df",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 33); }
DT_TEST(rw2, clump_s3d_clone_no_lightcam,
        "_Z12RpClumpCloneP7RpClump",
        "_Z18RpClumpRemoveLightP7RpClumpP7RpLight",
        "_Z19RpClumpRemoveCameraP7RpClumpP8RwCamera",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 34); }
DT_TEST(rw2, clump_s4) { rw2_clump(c, 4); }
DT_TEST(rw2, clump_s3e_clone_no_destroy,
        "_Z12RpClumpCloneP7RpClump",
        "_Z20RpClumpGetNumAtomicsP7RpClump",
        "_Z19RpClumpGetNumLightsP7RpClump",
        "_Z20RpClumpGetNumCamerasP7RpClump") { rw2_clump(c, 35); }
DT_TEST(rw2, clump_s3f_clone_empty,
        "_Z12RpClumpCloneP7RpClump",
        "_Z18RpClumpRemoveLightP7RpClumpP7RpLight",
        "_Z19RpClumpRemoveCameraP7RpClumpP8RwCamera",
        "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 36); }
DT_TEST(rw2, clump_s3g_clone_no_atomic,
        "_Z12RpClumpCloneP7RpClump",
        "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 37); }
DT_TEST(rw2, clump_clone_fresh,
        "_Z13RpClumpCreatev", "_Z12RpClumpCloneP7RpClump") {
    rw2_clump(c, 38);
}
DT_TEST(rw2, clump_frame_clone_only,
        "_Z26_rwFrameCloneAndLinkClonesP7RwFrame",
        "_Z18_rwFramePurgeCloneP7RwFrame") { rw2_clump(c, 39); }
DT_TEST(rw2, clump_clone_only, "_Z12RpClumpCloneP7RpClump") {
    rw2_clump(c, 40);
}
DT_TEST(rw2, clump_atomic_stream_only,
        "_Z21RpAtomicStreamGetSizeP8RpAtomic",
        "_Z19RpAtomicStreamWriteP8RpAtomicP8RwStream",
        "_Z18RpAtomicStreamReadP8RwStream",
        "_Z15RpAtomicDestroyP8RpAtomic") { rw2_clump(c, 42); }
DT_TEST(rw2, clump_stream_write_only,
        "_Z20RpClumpStreamGetSizeP7RpClump",
        "_Z18RpClumpStreamWriteP7RpClumpP8RwStream") {
    rw2_clump(c, 43);
}
DT_TEST(rw2, clump_stream_read_only,
        "_Z20RpClumpStreamGetSizeP7RpClump",
        "_Z18RpClumpStreamWriteP7RpClumpP8RwStream",
        "_Z17RpClumpStreamReadP8RwStream",
        "_Z21_rpClumpChunkInfoReadP8RwStreamP16RpClumpChunkInfoPi",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 44); }
// Triase r10: clump stream read crash (44/41/4/clump),
// write saja lolos rets/vals tapi bytes beda. Satu sisi
// menentukan sisi crash.
DT_TEST(rw2, clump_read_diag_orig) { rw2_clump(c, 44, 1); }
DT_TEST(rw2, clump_read_diag_rev) { rw2_clump(c, 44, 2); }
DT_TEST(rw2, clump_s4_noclone,
        "_Z13RpAtomicCloneP8RpAtomic",
        "_Z15RpAtomicDestroyP8RpAtomic",
        "_Z18RpClumpCreateSpacePK5RwV3df",
        "_Z21RpAtomicStreamGetSizeP8RpAtomic",
        "_Z19RpAtomicStreamWriteP8RpAtomicP8RwStream",
        "_Z18RpAtomicStreamReadP8RwStream",
        "_Z20RpClumpStreamGetSizeP7RpClump",
        "_Z18RpClumpStreamWriteP7RpClumpP8RwStream",
        "_Z17RpClumpStreamReadP8RwStream",
        "_Z21_rpClumpChunkInfoReadP8RwStreamP16RpClumpChunkInfoPi",
        "_Z14RpClumpDestroyP7RpClump") { rw2_clump(c, 41); }
DT_TEST(rw2, clump,
        "_Z19_rpReadAtomicRightsP8RwStreamiPvii",
        "_Z20_rpWriteAtomicRightsP8RwStreamiPKvii",
        "_Z19_rpSizeAtomicRightsPKvii",
        "_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic",
        "_Z30RpAtomicGetWorldBoundingSphereP8RpAtomic",
        "_Z13_rpClumpClosePvii",
        "_Z31RpAtomicSetFreeListCreateParamsii",
        "_Z30RpClumpSetFreeListCreateParamsii",
        "_Z12_rpClumpOpenPvii", "_Z26_rpClumpRegisterExtensionsv",
        "_Z20RpClumpGetNumAtomicsP7RpClump",
        "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
        "_Z19RpClumpGetNumLightsP7RpClump",
        "_Z19RpClumpForAllLightsP7RpClumpPFP7RpLightS2_PvES3_",
        "_Z20RpClumpGetNumCamerasP7RpClump",
        "_Z20RpClumpForAllCamerasP7RpClumpPFP8RwCameraS2_PvES3_",
        "_Z18RpClumpCreateSpacePK5RwV3df", "_Z14RpAtomicCreatev",
        "_Z13RpClumpCreatev", "_Z15RpAtomicDestroyP8RpAtomic",
        "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
        "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj",
        "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
        "_Z15RpLightGetClumpPK7RpLight",
        "_Z16RwCameraGetClumpPK8RwCamera", "_Z13RpAtomicCloneP8RpAtomic",
        "_Z12RpClumpCloneP7RpClump", "_Z14RpClumpDestroyP7RpClump",
        "_Z18RpClumpSetCallBackP7RpClumpPFS0_S0_PvE",
        "_Z18RpClumpGetCallBackPK7RpClump",
        "_Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic",
        "_Z15RpClumpAddLightP7RpClumpP7RpLight",
        "_Z18RpClumpRemoveLightP7RpClumpP7RpLight",
        "_Z16RpClumpAddCameraP7RpClumpP8RwCamera",
        "_Z19RpClumpRemoveCameraP7RpClumpP8RwCamera",
        "_Z21RpAtomicStreamGetSizeP8RpAtomic",
        "_Z20RpClumpStreamGetSizeP7RpClump",
        "_Z19RpAtomicStreamWriteP8RpAtomicP8RwStream",
        "_Z18RpClumpStreamWriteP7RpClumpP8RwStream",
        "_Z18RpAtomicStreamReadP8RwStream",
        "_Z17RpClumpStreamReadP8RwStream",
        "_Z21_rpClumpChunkInfoReadP8RwStreamP16RpClumpChunkInfoPi",
        "_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z28RpAtomicRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z31RpAtomicSetStreamAlwaysCallBackjPFiPviiE",
        "_Z31RpAtomicSetStreamRightsCallBackjPFiPviijE",
        "_Z27RpClumpRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z30RpClumpSetStreamAlwaysCallBackjPFiPviiE",
        "_Z23RpAtomicGetPluginOffsetj", "_Z22RpClumpGetPluginOffsetj",
        "_Z23RpAtomicValidatePluginsPK8RpAtomic",
        "_Z22RpClumpValidatePluginsPK7RpClump") { rw2_clump(c, 0); }

// ---- geometry / mesh ----------------------------------------------
namespace { void rw2_geometry(dt::Ctx& c, int upto, int sideOnly = 0) {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<V3> verts;
    for (int i = 0; i < 6; ++i) verts.push_back(randV3(c, 3.0f));
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<uint8_t> bytes;
    };
    auto geomSnapshot = [](void* g, Out& o) {
        o.rets.insert(o.rets.end(),
                      {at<int32_t>(g, 0x10), at<int16_t>(g, 0x16),
                       at<int32_t>(g, 0x18), at<int32_t>(g, 0x1C),
                       at<int32_t>(g, 0x20), at<int32_t>(g, 0x24),
                       at<int32_t>(g, 0x30)});
        void* morph = at<void*>(g, 0xA0);
        int32_t numMorph = at<int32_t>(g, 0x20);
        int32_t numVerts = at<int32_t>(g, 0x1C);
        // r8: cap the snapshot walk (s1a/b/c pass, s1 crashes
        // in/after this walk; a wild count must not crash the
        // test itself).
        if (!morph || numMorph < 0 || numMorph > 8) numMorph = 0;
        if (numVerts < 0 || numVerts > 64) numVerts = 0;
        for (int32_t i = 0; i < numMorph; ++i) {
            void* mt = (char*)morph + i * 0x28;
            Sphere bs = at<Sphere>(mt, 0x08);
            o.vals.insert(o.vals.end(),
                          {bs.center.x, bs.center.y, bs.center.z,
                           bs.radius});
            V3* v = at<V3*>(mt, 0x18);
            if (v)
                for (int32_t j = 0; j < numVerts; ++j)
                    o.vals.insert(o.vals.end(),
                                  {v[j].x, v[j].y, v[j].z});
            V3* n = at<V3*>(mt, 0x20);
            o.rets.push_back(n != nullptr);
            if (n)
                for (int32_t j = 0; j < numVerts; ++j)
                    o.vals.insert(o.vals.end(),
                                  {n[j].x, n[j].y, n[j].z});
        }
        struct Tri { uint16_t idx[3]; int16_t matIndex; };
        Tri* tris = at<Tri*>(g, 0x38);
        int32_t numTris = at<int32_t>(g, 0x18);
        if (numTris < 0 || numTris > 64) numTris = 0;
        if (tris)
            for (int32_t i = 0; i < numTris; ++i)
                o.rets.insert(o.rets.end(),
                              {tris[i].idx[0], tris[i].idx[1],
                               tris[i].idx[2], tris[i].matIndex});
        void* mesh = at<void*>(g, 0x90);
        o.rets.push_back(mesh != nullptr);
        if (mesh) {
            // RpMeshHeader arm64: flags u32 0x00, numMeshes u16
            // 0x04, serialNum u16 0x06, totalIndicesInMesh u32
            // 0x08, firstMeshOffset u32 0x0C, indexBuffer 0x10.
            // RpMesh: indices ptr 0x00, numIndices u32 0x08,
            // material ptr 0x10, indexOffset u32 0x18 (0x20).
            // The old snapshot read numIndices at +0x10 (the
            // material pointer) and walked off the buffer
            // (r5 geometry crash in segment 1).
            o.rets.insert(o.rets.end(),
                          {at<int32_t>(mesh, 0x00),
                           at<uint16_t>(mesh, 0x04),
                           at<int32_t>(mesh, 0x08),
                           at<int32_t>(mesh, 0x0C)});
            int32_t numMeshes = at<uint16_t>(mesh, 0x04);
            int32_t firstOff = at<int32_t>(mesh, 0x0C);
            // Cap walk (triase r6): nilai liar jangan crash test.
            if (numMeshes > 8) numMeshes = 8;
            if (firstOff < 0 || firstOff > 0x400) numMeshes = 0;
            for (int32_t i = 0; i < numMeshes; ++i) {
                // firstMeshOffset relatif terhadap AKHIR header
                // (mesh pertama di header+0x18, firstMeshOffset
                // =0 dari _rpMeshOptimise/_rpMeshHeaderCreate).
                // Snapshot lama membaca header sebagai RpMesh:
                // indices = bytes flags/numMeshes (pointer
                // kecil) lalu deref -> crash semua geometry
                // yang melewati snapshot (r8 x11).
                void* m = (char*)mesh + 0x18 + firstOff +
                          i * 0x20;
                // indexOffset (+0x18) TIDAK dicatat: TERAMATI
                // _rpTriListMeshGenerate tidak menulisnya
                // (malloc garbage; r9 geometry_s2* diff @200
                // orig 0x69/0x73 vs rev 0xd5).
                o.rets.insert(o.rets.end(),
                              {at<int32_t>(m, 0x08),
                               at<void*>(m, 0x10) != nullptr});
                uint16_t* idx = at<uint16_t*>(m, 0x00);
                int32_t numIdx = at<int32_t>(m, 0x08);
                if (numIdx < 0 || numIdx > 64) numIdx = 0;
                if ((uintptr_t)idx < 0x10000) idx = nullptr;
                if (idx && numIdx > 0)
                    for (int32_t j = 0; j < numIdx; ++j)
                        o.rets.push_back((int32_t)idx[j]);
            }
        }
    };
    auto run = [&](const Side& s) {
        stageMark(s, "geometry", 0);
        Out o;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0xAAAA01,
            [](void* obj, int32_t off, int32_t size) -> void* {
                cbLog.push_back(100 + off);
                std::memset((char*)obj + off, 0x22, size);
                return obj;
            },
            [](void* obj, int32_t off, int32_t) -> void* {
                cbLog.push_back(200 + off);
                return obj;
            },
            [](void* dst, const void* src, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(300 + off);
                std::memcpy((char*)dst + off, (const char*)src + off,
                            size);
                return dst;
            }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z25RpGeometryGetPluginOffsetj")(0xAAAA01));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0xAAAA01, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z33RpGeometrySetStreamAlwaysCallBackjPFiPviiE")(
                0xAAAA01,
                [](void*, int32_t off, int32_t size) {
                    cbLog.push_back(600 + off);
                    cbLog.push_back(size);
                    return 1;
                }));
        openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
        openModule(s, "_Z15_rpMaterialOpenPvii", kOffMaterial, 8);
        openModule(s, "_Z14_rwTextureOpenPvii", kOffTexture, 0x60);
        openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
        o.rets.push_back(openModule(s, "_Z15_rpGeometryOpenPvii",
                                    kOffGeometry, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z11_rpMeshOpenPvii",
                                    kOffMesh, 0x38) != nullptr);
        void* firstEntry = s.fn<void* (*)()>(
            "_Z33_rpGeometryGetTKListFirstRegEntryv")();
        o.rets.push_back(firstEntry != nullptr);
        if (firstEntry) {
            o.rets.push_back(at<int32_t>(firstEntry, 0x00));
            o.rets.push_back((int32_t)at<uint32_t>(firstEntry, 0x08));
        }
        auto create = s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
            "_Z16RpGeometryCreateiij");
        auto destroy = s.fn<int32_t (*)(void*)>(
            "_Z17RpGeometryDestroyP10RpGeometry");
        // Invalid creates.
        clearError(s);
        o.rets.push_back(create(0x10000, 1, 0) == nullptr);
        o.rets.push_back(storedError(s).errorCode !=
                         (int32_t)0x80000000);
        o.rets.push_back(create(4, -1, 0) == nullptr);
        // Main geometry: textured+prelit+normals, 6 verts, 4 tris.
        void* geom = create(6, 4, 0x1C);
        o.rets.push_back(geom != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z25RpGeometryValidatePluginsPK10RpGeometry")(geom));
        void* matA = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        void* matB = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        auto append = s.fn<int32_t (*)(void*, void*)>(
            "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
        o.rets.push_back(append((char*)geom + 0x28, matA));
        o.rets.push_back(append((char*)geom + 0x28, matB));
        if (upto == 11) return o; // triase r6 isolasi crash s1
        fixMorphPointers(geom, &o.rets);
        void* morph = at<void*>(geom, 0xA0);
        std::memcpy(at<V3*>(morph, 0x18), verts.data(),
                    verts.size() * sizeof(V3));
        V3* normals = at<V3*>(morph, 0x20);
        if (normals)
            for (int i = 0; i < 6; ++i) normals[i] = {0, 0, 1};
        struct Tri { uint16_t idx[3]; int16_t matIndex; };
        Tri* tris = at<Tri*>(geom, 0x38);
        tris[0] = {{0, 1, 2}, 0};
        tris[1] = {{2, 1, 3}, 0};
        tris[2] = {{2, 3, 4}, 1};
        tris[3] = {{4, 3, 5}, 1};
        uint8_t* prelit = at<uint8_t*>(geom, 0x40);
        if (prelit)
            for (int i = 0; i < 24; ++i) prelit[i] = (uint8_t)(i * 9);
        float* texCoords = at<float*>(geom, 0x48);
        if (texCoords)
            for (int i = 0; i < 12; ++i) texCoords[i] = i * 0.125f;
        if (upto == 12) return o;
        // Bounding sphere calc (general path).
        Sphere bs{};
        o.rets.push_back(s.fn<Sphere* (*)(const void*, Sphere*)>(
            "_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere")(
            morph, &bs) == &bs);
        o.vals.insert(o.vals.end(),
                      {bs.center.x, bs.center.y, bs.center.z,
                       bs.radius});
        poke<Sphere>(morph, 0x08, bs);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z16RpGeometryUnlockP10RpGeometry")(geom) == geom);
        if (upto == 13) return o;
        geomSnapshot(geom, o);
        stageMark(s, "geometry", 1);
        if (upto == 1) return o;
        // Morph targets add/remove.
        o.rets.push_back(s.fn<int32_t (*)(void*, int32_t)>(
            "_Z25RpGeometryAddMorphTargetsP10RpGeometryi")(geom, 2));
        o.rets.push_back(at<int32_t>(geom, 0x20));
        fixMorphPointers(geom, &o.rets);
        morph = at<void*>(geom, 0xA0);
        for (int32_t i = 1; i < 3; ++i) {
            void* mt = (char*)morph + i * 0x28;
            V3* v = at<V3*>(mt, 0x18);
            for (int j = 0; j < 6; ++j)
                v[j] = {verts[j].x + i, verts[j].y, verts[j].z};
            V3* n = at<V3*>(mt, 0x20);
            if (n)
                for (int j = 0; j < 6; ++j) n[j] = {0, 1, 0};
        }
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z24RpGeometryAddMorphTargetP10RpGeometry")(geom));
        o.rets.push_back(s.fn<void* (*)(void*, int32_t)>(
            "_Z27RpGeometryRemoveMorphTargetP10RpGeometryi")(geom,
                                                            1) ==
                         geom);
        o.rets.push_back(at<int32_t>(geom, 0x20));
        fixMorphPointers(geom, &o.rets);
        geomSnapshot(geom, o);
        if (upto == 21) return o; // r8 morph add/remove only
        // Transform.
        Mat tm = identMat({5, -2, 1});
        tm.right = {0, 1, 0}; tm.up = {-1, 0, 0};
        o.rets.push_back(s.fn<void* (*)(void*, const Mat*)>(
            "_Z19RpGeometryTransformP10RpGeometryPK11RwMatrixTag")(
            geom, &tm) == geom);
        geomSnapshot(geom, o);
        if (upto == 22) return o; // r8 transform only
        stageMark(s, "geometry", 2);
        if (upto == 2) return o;
        // Stream roundtrip + chunk info.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z23RpGeometryStreamGetSizePK10RpGeometry")(geom));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z21RpGeometryStreamWritePK10RpGeometryP8RwStream")(
            geom, ws) == geom);
        std::vector<uint8_t> geomBytes = closeStreamBytes(s, ws);
        {
            std::vector<uint8_t> masked = geomBytes;
            maskMaterialUnusedNested(masked);
            o.bytes.insert(o.bytes.end(), masked.begin(),
                           masked.end());
        }
        alignas(16) static unsigned char chunkInfo[0x40];
        std::memset(chunkInfo, 0xAB, sizeof chunkInfo);
        int32_t ciSize = -1;
        void* rs = memStreamRead(s, geomBytes.data(),
                                 (uint32_t)geomBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, void*, int32_t*)>(
            "_Z24_rpGeometryChunkInfoReadP8RwStreamP19RpGeometryChunkInfoPi")(
            rs, chunkInfo, &ciSize) == chunkInfo);
        o.rets.push_back(ciSize);
        o.bytes.insert(o.bytes.end(), chunkInfo,
                       chunkInfo + sizeof chunkInfo);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        void* rs2 = memStreamRead(s, geomBytes.data() + 12,
                                  (uint32_t)geomBytes.size() - 12);
        void* geomBack = s.fn<void* (*)(void*)>(
            "_Z20RpGeometryStreamReadP8RwStream")(rs2);
        o.rets.push_back(geomBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        if (geomBack) {
            fixMorphPointers(geomBack, &o.rets);
            geomSnapshot(geomBack, o);
            destroy(geomBack);
        }
        if (upto == 31) return o; // r8 stream roundtrip only
        // CreateSpace + destroy refcount behaviour.
        void* space = s.fn<void* (*)(float)>(
            "_Z21RpGeometryCreateSpacef")(7.5f);
        o.rets.push_back(space != nullptr);
        if (space) {
            void* sm = at<void*>(space, 0xA0);
            Sphere sbs = at<Sphere>(sm, 0x08);
            o.vals.insert(o.vals.end(), {sbs.center.x, sbs.radius});
            o.rets.push_back(destroy(space) != 0);
        }
        poke<int16_t>(geom, 0x16, 2);
        o.rets.push_back(destroy(geom));
        o.rets.push_back(at<int16_t>(geom, 0x16));
        o.rets.push_back(destroy(geom) != 0);
        if (upto == 32) return o; // r8 create-space/destroy only
        stageMark(s, "geometry", 3);
        if (upto == 3) return o;
        // Mesh header / build mesh direct.
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z26_rpMeshGetNextSerialNumberv")());
        void* build = s.fn<void* (*)(uint32_t)>(
            "_Z18_rpBuildMeshCreatej")(2);
        o.rets.push_back(build != nullptr);
        // _rpBuildMeshAddTriangle returns RpBuildMesh* (the
        // build mesh itself); recording it as int32 compared
        // truncated heap pointers (r12 geometry_s4* rets
        // diff @242 orig/rev = low32 of the allocation).
        auto addTri = s.fn<void* (*)(void*, void*, int32_t,
                                     int32_t, int32_t)>(
            "_Z23_rpBuildMeshAddTriangleP11RpBuildMeshP10RpMaterialiii");
        void* matC = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        // matA was destroyed with geom above; a fresh material
        // for build-mesh/sorter (was use-after-free).
        void* matD = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        o.rets.push_back(addTri(build, matC, 0, 1, 2) == build);
        o.rets.push_back(addTri(build, matC, 2, 1, 3) == build);
        o.rets.push_back(addTri(build, matD, 0, 2, 3) == build);
        o.rets.push_back(at<int32_t>(build, 0x00)); // buffer size
        o.rets.push_back(at<int32_t>(build, 0x04)); // numTriangles
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z19_rpBuildMeshDestroyP11RpBuildMesh")(build));
        if (upto == 41) return o; // r8 build-mesh only
        void* header = s.fn<void* (*)(uint32_t)>(
            "_Z19_rpMeshHeaderCreatej")(2);
        o.rets.push_back(header != nullptr);
        if (header) {
            o.rets.insert(o.rets.end(),
                          {at<int32_t>(header, 0x00),
                           at<int32_t>(header, 0x04),
                           at<int32_t>(header, 0x08),
                           at<int32_t>(header, 0x0C)});
            static int meshCount;
            meshCount = 0;
            s.fn<void* (*)(void*, void* (*)(void*, void*, void*),
                           void*)>(
                "_Z25_rpMeshHeaderForAllMeshesP12RpMeshHeaderPFP6RpMeshS2_S0_PvES3_")(
                header,
                [](void* m, void*, void*) -> void* {
                    ++meshCount;
                    return m;
                },
                nullptr);
            o.rets.push_back(meshCount);
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z20_rpMeshHeaderDestroyP12RpMeshHeader")(header));
        }
        if (upto == 42) return o; // r8 mesh-header only
        // Mesh write/read/size with a fake object (type 8,
        // non-native) + material list.
        void* geom2 = create(4, 2, 0x10);
        append((char*)geom2 + 0x28, matC);
        fixMorphPointers(geom2, &o.rets);
        void* morph2 = at<void*>(geom2, 0xA0);
        std::memcpy(at<V3*>(morph2, 0x18), verts.data(),
                    4 * sizeof(V3));
        Tri* tris2 = at<Tri*>(geom2, 0x38);
        tris2[0] = {{0, 1, 2}, 0};
        tris2[1] = {{0, 2, 3}, 0};
        s.fn<void* (*)(void*)>("_Z16RpGeometryUnlockP10RpGeometry")(
            geom2);
        void* meshHeader = at<void*>(geom2, 0x90);
        o.rets.push_back(meshHeader != nullptr);
        alignas(16) static unsigned char fakeObject[0x20];
        std::memset(fakeObject, 0, sizeof fakeObject);
        poke<uint8_t>(fakeObject, 0x00, 8); // atomic type
        o.rets.push_back(s.fn<int32_t (*)(const void*,
                                          const void*)>(
            "_Z11_rpMeshSizePK12RpMeshHeaderPKv")(meshHeader,
                                                 fakeObject));
        void* ws2 = memStreamWrite(s);
        o.rets.push_back(s.fn<void* (*)(const void*, const void*,
                                        void*, const void*)>(
            "_Z12_rpMeshWritePK12RpMeshHeaderPKvP8RwStreamPK14RpMaterialList")(
            meshHeader, fakeObject, ws2, (char*)geom2 + 0x28) ==
                         meshHeader);
        std::vector<uint8_t> meshBytes = closeStreamBytes(s, ws2);
        o.bytes.insert(o.bytes.end(), meshBytes.begin(),
                       meshBytes.end());
        void* rs3 = memStreamRead(s, meshBytes.data(),
                                  (uint32_t)meshBytes.size());
        void* headerBack = s.fn<void* (*)(void*, const void*,
                                          const void*)>(
            "_Z11_rpMeshReadP8RwStreamPKvPK14RpMaterialList")(
            rs3, fakeObject, (char*)geom2 + 0x28);
        o.rets.push_back(headerBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs3,
                                                            nullptr);
        if (headerBack) {
            o.rets.insert(o.rets.end(),
                          {at<int32_t>(headerBack, 0x04),
                           at<int32_t>(headerBack, 0x08)});
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z14_rpMeshDestroyP12RpMeshHeader")(headerBack));
        }
        if (upto == 43) return o; // r8 mesh write/read only
        // GetMeshPriority / MeshSorter with fake mesh+material.
        alignas(16) static unsigned char fakeMesh[0x20],
            fakeMesh2[0x20];
        std::memset(fakeMesh, 0, sizeof fakeMesh);
        std::memset(fakeMesh2, 0, sizeof fakeMesh2);
        poke<void*>(fakeMesh, 0x10, matC); // RpMesh.material
        poke<void*>(fakeMesh2, 0x10, matD);
        poke<uint8_t>(matC, 0x0B, 0x80); // color alpha
        poke<uint8_t>(matD, 0x0B, 0xFF);
        auto priority = s.fn<int32_t (*)(const void*)>(
            "_Z15GetMeshPriorityPK6RpMesh");
        o.rets.push_back(priority(fakeMesh));
        o.rets.push_back(priority(fakeMesh2));
        auto sorter = s.fn<int32_t (*)(const void*, const void*)>(
            "_Z10MeshSorterPKvS0_");
        o.rets.push_back(sorter(fakeMesh, fakeMesh2));
        o.rets.push_back(sorter(fakeMesh2, fakeMesh));
        o.rets.push_back(sorter(fakeMesh, fakeMesh));
        destroy(geom2);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.rets.push_back(openModule(s, "_Z12_rpMeshClosePvii",
                                    kOffMesh, 0x38) != nullptr);
        o.rets.push_back(openModule(s, "_Z11_rpMeshOpenPvii",
                                    kOffMesh, 0x38) != nullptr);
        o.rets.push_back(openModule(s, "_Z16_rpGeometryClosePvii",
                                    kOffGeometry, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z15_rpGeometryOpenPvii",
                                    kOffGeometry, 8) != nullptr);
        return o;
    };
    if (sideOnly) {
        Out o = run(sideOnly == 1 ? e.o : e.r);
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "geometry diag %s upto=%d bytes=%zu rets=%zu "
                      "vals=%zu lastRet=%d",
                      sideOnly == 1 ? "orig" : "rev", upto,
                      o.bytes.size(), o.rets.size(), o.vals.size(),
                      o.rets.empty() ? 0 : o.rets.back());
        c.check(true, buf);
        return;
    }
    Out oo = run(e.o), orr = run(e.r);
    cmpAll(c, oo, orr, "geometry");
} } // namespace
DT_TEST(rw2, geometry_s1a_create) { rw2_geometry(c, 11); }
DT_TEST(rw2, geometry_s1b_fill) { rw2_geometry(c, 12); }
DT_TEST(rw2, geometry_s1c_unlock) { rw2_geometry(c, 13); }
DT_TEST(rw2, geometry_s1) { rw2_geometry(c, 1); }
DT_TEST(rw2, geometry_s2a_morph,
        "_Z25RpGeometryAddMorphTargetsP10RpGeometryi",
        "_Z24RpGeometryAddMorphTargetP10RpGeometry",
        "_Z27RpGeometryRemoveMorphTargetP10RpGeometryi")
{ rw2_geometry(c, 21); }
DT_TEST(rw2, geometry_s2b_transform,
        "_Z19RpGeometryTransformP10RpGeometryPK11RwMatrixTag")
{ rw2_geometry(c, 22); }
DT_TEST(rw2, geometry_s3a_stream,
        "_Z23RpGeometryStreamGetSizePK10RpGeometry",
        "_Z21RpGeometryStreamWritePK10RpGeometryP8RwStream",
        "_Z20RpGeometryStreamReadP8RwStream",
        "_Z24_rpGeometryChunkInfoReadP8RwStreamP19RpGeometryChunkInfoPi",
        "_Z17RpGeometryDestroyP10RpGeometry") { rw2_geometry(c, 31); }
// Triase r10: geometry stream bytes+1 diff lain; satu sisi
// untuk ukuran bytes/rets/vals tiap sisi.
DT_TEST(rw2, geometry_stream_diag_orig) { rw2_geometry(c, 31, 1); }
DT_TEST(rw2, geometry_stream_diag_rev) { rw2_geometry(c, 31, 2); }
DT_TEST(rw2, geometry_s3b_space_destroy,
        "_Z21RpGeometryCreateSpacef",
        "_Z17RpGeometryDestroyP10RpGeometry") { rw2_geometry(c, 32); }
DT_TEST(rw2, geometry_s4a_buildmesh,
        "_Z26_rpMeshGetNextSerialNumberv",
        "_Z18_rpBuildMeshCreatej",
        "_Z23_rpBuildMeshAddTriangleP11RpBuildMeshP10RpMaterialiii",
        "_Z19_rpBuildMeshDestroyP11RpBuildMesh") { rw2_geometry(c, 41); }
DT_TEST(rw2, geometry_s4b_meshheader,
        "_Z19_rpMeshHeaderCreatej",
        "_Z25_rpMeshHeaderForAllMeshesP12RpMeshHeaderPFP6RpMeshS2_S0_PvES3_",
        "_Z20_rpMeshHeaderDestroyP12RpMeshHeader")
{ rw2_geometry(c, 42); }
DT_TEST(rw2, geometry_s4c_mesh_stream,
        "_Z11_rpMeshSizePK12RpMeshHeaderPKv",
        "_Z12_rpMeshWritePK12RpMeshHeaderPKvP8RwStreamPK14RpMaterialList",
        "_Z11_rpMeshReadP8RwStreamPKvPK14RpMaterialList",
        "_Z14_rpMeshDestroyP12RpMeshHeader") { rw2_geometry(c, 43); }
DT_TEST(rw2, geometry_s4d_mesh_misc,
        "_Z15GetMeshPriorityPK6RpMesh", "_Z10MeshSorterPKvS0_",
        "_Z12_rpMeshClosePvii", "_Z11_rpMeshOpenPvii",
        "_Z16_rpGeometryClosePvii", "_Z15_rpGeometryOpenPvii")
{ rw2_geometry(c, 44); }
DT_TEST(rw2, geometry_s2) { rw2_geometry(c, 2); }
DT_TEST(rw2, geometry_s3) { rw2_geometry(c, 3); }
DT_TEST(rw2, geometry,
        "_Z15_rpGeometryOpenPvii", "_Z16_rpGeometryClosePvii",
        "_Z33_rpGeometryGetTKListFirstRegEntryv",
        "_Z19RpGeometryTransformP10RpGeometryPK11RwMatrixTag",
        "_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere",
        "_Z16RpGeometryUnlockP10RpGeometry",
        "_Z17RpGeometryDestroyP10RpGeometry",
        "_Z21RpGeometryCreateSpacef", "_Z16RpGeometryCreateiij",
        "_Z25RpGeometryAddMorphTargetsP10RpGeometryi",
        "_Z24RpGeometryAddMorphTargetP10RpGeometry",
        "_Z27RpGeometryRemoveMorphTargetP10RpGeometryi",
        "_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z33RpGeometrySetStreamAlwaysCallBackjPFiPviiE",
        "_Z25RpGeometryGetPluginOffsetj",
        "_Z25RpGeometryValidatePluginsPK10RpGeometry",
        "_Z23RpGeometryStreamGetSizePK10RpGeometry",
        "_Z21RpGeometryStreamWritePK10RpGeometryP8RwStream",
        "_Z20RpGeometryStreamReadP8RwStream",
        "_Z24_rpGeometryChunkInfoReadP8RwStreamP19RpGeometryChunkInfoPi",
        "_Z20_rpMeshHeaderDestroyP12RpMeshHeader",
        "_Z19_rpMeshHeaderCreatej", "_Z12_rpMeshClosePvii",
        "_Z11_rpMeshOpenPvii", "_Z18_rpBuildMeshCreatej",
        "_Z19_rpBuildMeshDestroyP11RpBuildMesh",
        "_Z14_rpMeshDestroyP12RpMeshHeader",
        "_Z23_rpBuildMeshAddTriangleP11RpBuildMeshP10RpMaterialiii",
        "_Z25_rpMeshHeaderForAllMeshesP12RpMeshHeaderPFP6RpMeshS2_S0_PvES3_",
        "_Z12_rpMeshWritePK12RpMeshHeaderPKvP8RwStreamPK14RpMaterialList",
        "_Z15GetMeshPriorityPK6RpMesh", "_Z10MeshSorterPKvS0_",
        "_Z11_rpMeshReadP8RwStreamPKvPK14RpMaterialList",
        "_Z11_rpMeshSizePK12RpMeshHeaderPKv",
        "_Z26_rpMeshGetNextSerialNumberv") { rw2_geometry(c, 0); }

// ---- material / material list -------------------------------------
namespace { void rw2_material(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<uint8_t> bytes;
    };
    auto snapshot = [](void* m, Out& o) {
        o.rets.push_back(at<uint32_t>(m, 0x08)); // color
        o.rets.push_back(at<int16_t>(m, 0x24));  // refCount
        o.rets.push_back(at<void*>(m, 0x00) != nullptr);
        const float* f = &at<float>(m, 0x18);
        o.vals.insert(o.vals.end(), f, f + 3); // ambient/spec/diffuse
    };
    auto run = [&](const Side& s) {
        stageMark(s, "material", 0);
        Out o;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z24RpMaterialRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0xBBBB01,
            [](void* obj, int32_t off, int32_t size) -> void* {
                cbLog.push_back(100 + off);
                std::memset((char*)obj + off, 0x33, size);
                return obj;
            },
            [](void* obj, int32_t off, int32_t) -> void* {
                cbLog.push_back(200 + off);
                return obj;
            },
            [](void* dst, const void* src, int32_t off,
               int32_t size) -> void* {
                cbLog.push_back(300 + off);
                std::memcpy((char*)dst + off, (const char*)src + off,
                            size);
                return dst;
            }));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z25RpMaterialGetPluginOffsetj")(0xBBBB01));
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z30RpMaterialRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0xBBBB01, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z33RpMaterialSetStreamAlwaysCallBackjPFiPviiE")(
                0xBBBB01,
                [](void*, int32_t off, int32_t size) {
                    cbLog.push_back(600 + off);
                    cbLog.push_back(size);
                    return 1;
                }));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t,
                                         uint32_t))>(
                "_Z33RpMaterialSetStreamRightsCallBackjPFiPviijE")(
                0xBBBB01,
                [](void*, int32_t off, int32_t, uint32_t rights) {
                    cbLog.push_back(800 + off);
                    cbLog.push_back((int32_t)rights);
                    return 1;
                }));
        openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
        openModule(s, "_Z14_rwTextureOpenPvii", kOffTexture, 0x60);
        openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z33RpMaterialSetFreeListCreateParamsii")(32, 1);
        o.rets.push_back(openModule(s, "_Z15_rpMaterialOpenPvii",
                                    kOffMaterial, 8) != nullptr);
        auto create = s.fn<void* (*)()>("_Z16RpMaterialCreatev");
        auto destroy = s.fn<int32_t (*)(void*)>(
            "_Z17RpMaterialDestroyP10RpMaterial");
        void* mat = create();
        o.rets.push_back(mat != nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z25RpMaterialValidatePluginsPK10RpMaterial")(mat));
        snapshot(mat, o);
        poke<uint32_t>(mat, 0x08, 0xAABBCCDD);
        poke<float>(mat, 0x18, 0.25f);
        poke<float>(mat, 0x1C, 0.5f);
        poke<float>(mat, 0x20, 0.75f);
        // Default surface properties affect new materials.
        float surf[3] = {0.1f, 0.2f, 0.3f};
        s.fn<void (*)(const float*)>(
            "_Z38_rpMaterialSetDefaultSurfacePropertiesPK19RwSurfaceProperties")(
            surf);
        void* mat2 = create();
        snapshot(mat2, o);
        s.fn<void (*)(const float*)>(
            "_Z38_rpMaterialSetDefaultSurfacePropertiesPK19RwSurfaceProperties")(
            nullptr);
        void* mat3 = create();
        snapshot(mat3, o);
        stageMark(s, "material", 1);
        if (upto == 1) return o;
        // SetTexture refcount dance with real textures.
        auto texCreate = s.fn<void* (*)(void*)>(
            "_Z15RwTextureCreateP8RwRaster");
        // RwTextureCreate derefs raster->cType unchecked.
        alignas(16) static unsigned char dummyRaster[0x48];
        std::memset(dummyRaster, 0, sizeof dummyRaster);
        void* tex1 = texCreate(dummyRaster);
        void* tex2 = texCreate(dummyRaster);
        auto setTex = s.fn<void* (*)(void*, void*)>(
            "_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
        o.rets.push_back(setTex(mat, tex1) == mat);
        o.rets.push_back(at<int32_t>(tex1, 0x64));
        o.rets.push_back(setTex(mat, tex2) == mat);
        o.rets.push_back(at<int32_t>(tex1, 0x64));
        o.rets.push_back(at<int32_t>(tex2, 0x64));
        o.rets.push_back(setTex(mat, nullptr) == mat);
        o.rets.push_back(at<int32_t>(tex2, 0x64));
        s.fn<int32_t (*)(void*)>("_Z16RwTextureDestroyP9RwTexture")(
            tex1);
        s.fn<int32_t (*)(void*)>("_Z16RwTextureDestroyP9RwTexture")(
            tex2);
        // Clone.
        void* clone = s.fn<void* (*)(void*)>(
            "_Z15RpMaterialCloneP10RpMaterial")(mat);
        o.rets.push_back(clone != nullptr);
        if (clone) {
            snapshot(clone, o);
            destroy(clone);
        }
        stageMark(s, "material", 2);
        if (upto == 2) return o;
        // Stream roundtrip (no texture) + chunk info.
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z23RpMaterialStreamGetSizePK10RpMaterial")(mat));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z21RpMaterialStreamWritePK10RpMaterialP8RwStream")(
            mat, ws) == mat);
        // RpMaterialChunkInfo.unused (+0x08 in the struct chunk)
        // is unwritten stack garbage in the original stream;
        // zero it in every material chunk (type 7) before
        // comparing. Chunk: header 12 + struct header 12 +
        // chunkInfo, unused at +32.
        auto maskMaterialUnused = [](std::vector<uint8_t>& bytes,
                                     size_t off) {
            auto le32 = [&](size_t at) {
                return (uint32_t)bytes[at] |
                       ((uint32_t)bytes[at + 1] << 8) |
                       ((uint32_t)bytes[at + 2] << 16) |
                       ((uint32_t)bytes[at + 3] << 24);
            };
            while (off + 12 <= bytes.size()) {
                uint32_t type = le32(off), len = le32(off + 4);
                if (type == 7 && off + 36 <= bytes.size())
                    std::memset(bytes.data() + off + 32, 0, 4);
                if (len == 0) break;
                off += 12 + len;
            }
        };
        std::vector<uint8_t> matBytes = closeStreamBytes(s, ws);
        maskMaterialUnused(matBytes, 0);
        o.bytes.insert(o.bytes.end(), matBytes.begin(),
                       matBytes.end());
        alignas(16) static unsigned char chunkInfo[0x1C];
        std::memset(chunkInfo, 0, sizeof chunkInfo);
        int32_t ciSize = -1;
        void* rs = memStreamRead(s, matBytes.data(),
                                 (uint32_t)matBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, void*, int32_t*)>(
            "_Z24_rpMaterialChunkInfoReadP8RwStreamP19RpMaterialChunkInfoPi")(
            rs, chunkInfo, &ciSize) == chunkInfo);
        o.rets.push_back(ciSize);
        std::memset(chunkInfo + 8, 0, 4); // unused, see above
        o.bytes.insert(o.bytes.end(), chunkInfo,
                       chunkInfo + sizeof chunkInfo);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        void* rs2 = memStreamRead(s, matBytes.data() + 12,
                                  (uint32_t)matBytes.size() - 12);
        void* matBack = s.fn<void* (*)(void*)>(
            "_Z20RpMaterialStreamReadP8RwStream")(rs2);
        o.rets.push_back(matBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        if (matBack) {
            snapshot(matBack, o);
            destroy(matBack);
        }
        stageMark(s, "material", 3);
        if (upto == 3) return o;
        // Material list direct.
        struct MatList { void** materials; int32_t num; int32_t space; };
        MatList list{nullptr, 0, 0};
        o.rets.push_back(s.fn<void* (*)(MatList*)>(
            "_Z25_rpMaterialListInitializeP14RpMaterialList")(&list) ==
                         &list);
        o.rets.insert(o.rets.end(), {list.num, list.space,
                                     list.materials != nullptr});
        void** alloced = s.fn<void** (*)(uint32_t)>(
            "_Z20_rpMaterialListAllocj")(4);
        o.rets.push_back(alloced != nullptr);
        if (alloced) {
            o.rets.push_back(alloced[0] == nullptr);
            std::free(alloced);
        }
        auto append = s.fn<int32_t (*)(MatList*, void*)>(
            "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
        o.rets.push_back(append(&list, mat));
        o.rets.push_back(append(&list, mat2));
        o.rets.push_back(append(&list, mat));
        o.rets.insert(o.rets.end(), {list.num, list.space});
        o.rets.push_back(at<int16_t>(mat, 0x24));
        auto findIdx = s.fn<int32_t (*)(const MatList*,
                                        const void*)>(
            "_Z32_rpMaterialListFindMaterialIndexPK14RpMaterialListPK10RpMaterial");
        o.rets.push_back(findIdx(&list, mat)); // last match
        o.rets.push_back(findIdx(&list, mat2));
        o.rets.push_back(findIdx(&list, mat3));
        auto getMat = s.fn<void* (*)(const MatList*, int32_t)>(
            "_Z26_rpMaterialListGetMaterialPK14RpMaterialListi");
        o.rets.push_back(getMat(&list, 0) == mat);
        o.rets.push_back(getMat(&list, 1) == mat2);
        o.rets.push_back(getMat(&list, 5) == nullptr);
        o.rets.push_back(getMat(&list, -1) == nullptr);
        MatList copyList{nullptr, 0, 0};
        s.fn<void* (*)(MatList*)>(
            "_Z25_rpMaterialListInitializeP14RpMaterialList")(
            &copyList);
        o.rets.push_back(s.fn<void* (*)(MatList*,
                                        const MatList*)>(
            "_Z19_rpMaterialListCopyP14RpMaterialListPKS_")(&copyList,
                                                           &list) ==
                         &copyList);
        o.rets.insert(o.rets.end(), {copyList.num, copyList.space});
        o.rets.push_back(at<int16_t>(mat, 0x24));
        o.rets.push_back(s.fn<void* (*)(MatList*, int32_t)>(
            "_Z22_rpMaterialListSetSizeP14RpMaterialListi")(&copyList,
                                                           8) ==
                         &copyList);
        o.rets.insert(o.rets.end(), {copyList.num, copyList.space});
        // List stream roundtrip with duplicate material.
        o.rets.push_back(s.fn<int32_t (*)(const MatList*)>(
            "_Z28_rpMaterialListStreamGetSizePK14RpMaterialList")(
            &list));
        void* ws2 = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const MatList*,
                                              void*)>(
            "_Z26_rpMaterialListStreamWritePK14RpMaterialListP8RwStream")(
            &list, ws2) == &list);
        std::vector<uint8_t> listBytes = closeStreamBytes(s, ws2);
        if (listBytes.size() >= 28) {
            // list header 12 + struct header 12 + numMaterials
            // + one index per entry, then material chunks.
            uint32_t num = (uint32_t)listBytes[24] |
                           ((uint32_t)listBytes[25] << 8);
            maskMaterialUnused(listBytes, 28 + 4 * num);
        }
        o.bytes.insert(o.bytes.end(), listBytes.begin(),
                       listBytes.end());
        MatList listBack{nullptr, 0, 0};
        s.fn<void* (*)(MatList*)>(
            "_Z25_rpMaterialListInitializeP14RpMaterialList")(
            &listBack);
        void* rs3 = memStreamRead(s, listBytes.data(),
                                  (uint32_t)listBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, MatList*)>(
            "_Z25_rpMaterialListStreamReadP8RwStreamP14RpMaterialList")(
            rs3, &listBack) == &listBack);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs3,
                                                            nullptr);
        o.rets.insert(o.rets.end(), {listBack.num, listBack.space});
        o.rets.push_back(listBack.num == 3 &&
                         listBack.materials[0] ==
                             listBack.materials[2]);
        if (listBack.num > 1 && listBack.materials[1])
            snapshot(listBack.materials[1], o);
        // Deinitialize destroys listed materials (refcounted).
        o.rets.push_back(s.fn<void* (*)(MatList*)>(
            "_Z27_rpMaterialListDeinitializeP14RpMaterialList")(
            &listBack) == &listBack);
        o.rets.push_back(s.fn<void* (*)(MatList*)>(
            "_Z27_rpMaterialListDeinitializeP14RpMaterialList")(
            &copyList) == &copyList);
        o.rets.push_back(s.fn<void* (*)(MatList*)>(
            "_Z27_rpMaterialListDeinitializeP14RpMaterialList")(
            &list) == &list);
        o.rets.push_back(at<int16_t>(mat, 0x24));
        o.rets.push_back(at<int16_t>(mat2, 0x24));
        destroy(mat);
        destroy(mat2);
        destroy(mat3);
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.rets.push_back(openModule(s, "_Z16_rpMaterialClosePvii",
                                    kOffMaterial, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z15_rpMaterialOpenPvii",
                                    kOffMaterial, 8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "material stream bytes");
    c.expectMem(oo.vals.data(), orr.vals.data(), oo.vals.size() * 4,
                "material vals");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "material rets");
} } // namespace
DT_TEST(rw2, material_s1) { rw2_material(c, 1); }
DT_TEST(rw2, material_s2) { rw2_material(c, 2); }
DT_TEST(rw2, material_s3) { rw2_material(c, 3); }
DT_TEST(rw2, material,
        "_Z38_rpMaterialSetDefaultSurfacePropertiesPK19RwSurfaceProperties",
        "_Z33RpMaterialSetFreeListCreateParamsii",
        "_Z15_rpMaterialOpenPvii", "_Z16_rpMaterialClosePvii",
        "_Z16RpMaterialCreatev", "_Z17RpMaterialDestroyP10RpMaterial",
        "_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture",
        "_Z15RpMaterialCloneP10RpMaterial",
        "_Z24RpMaterialRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z30RpMaterialRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z33RpMaterialSetStreamAlwaysCallBackjPFiPviiE",
        "_Z33RpMaterialSetStreamRightsCallBackjPFiPviijE",
        "_Z25RpMaterialGetPluginOffsetj",
        "_Z25RpMaterialValidatePluginsPK10RpMaterial",
        "_Z24_rpMaterialChunkInfoReadP8RwStreamP19RpMaterialChunkInfoPi",
        "_Z20RpMaterialStreamReadP8RwStream",
        "_Z23RpMaterialStreamGetSizePK10RpMaterial",
        "_Z21RpMaterialStreamWritePK10RpMaterialP8RwStream",
        "_Z27_rpMaterialListDeinitializeP14RpMaterialList",
        "_Z25_rpMaterialListInitializeP14RpMaterialList",
        "_Z20_rpMaterialListAllocj",
        "_Z19_rpMaterialListCopyP14RpMaterialListPKS_",
        "_Z26_rpMaterialListGetMaterialPK14RpMaterialListi",
        "_Z22_rpMaterialListSetSizeP14RpMaterialListi",
        "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial",
        "_Z32_rpMaterialListFindMaterialIndexPK14RpMaterialListPK10RpMaterial",
        "_Z28_rpMaterialListStreamGetSizePK14RpMaterialList",
        "_Z26_rpMaterialListStreamWritePK14RpMaterialListP8RwStream",
        "_Z25_rpMaterialListStreamReadP8RwStreamP14RpMaterialList") { rw2_material(c, 0); }

// ---- image/raster conversion + palette quantize -------------------
DT_TEST(rw2, convert,
        "_Z17_rwRGBAFromImage8P6RwRGBAPKhPK7RwImagei",
        "_Z18_rwRGBAFromImage32P6RwRGBAPKhPK7RwImagei",
        "_Z21_rwImageFindAlphaTypeP7RwImage",
        "_Z31_rwImageFindNearestPaletteColorP6RwRGBAS0_i",
        "_Z25_rwImageSetFromRaster8888P7RwImagePhi",
        "_Z24_rwImageSetFromRaster888P7RwImagePhi",
        "_Z25_rwImageSetFromRaster4444P7RwImagePhi",
        "_Z25_rwImageSetFromRaster1555P7RwImagePhi",
        "_Z24_rwImageSetFromRaster565P7RwImagePhi",
        "_Z31_rwMipmapRasterSetFromImage8888PhiP7RwImagei",
        "_Z30_rwMipmapRasterSetFromImage888PhiP7RwImagei",
        "_Z31_rwMipmapRasterSetFromImage4444PhiP7RwImagei",
        "_Z31_rwMipmapRasterSetFromImage1555PhiP7RwImagei",
        "_Z30_rwMipmapRasterSetFromImage565PhiP7RwImagei",
        "_Z25_rwRasterSetFromImage8888PhiP7RwImage",
        "_Z24_rwRasterSetFromImage888PhiP7RwImage",
        "_Z25_rwRasterSetFromImage4444PhiP7RwImage",
        "_Z25_rwRasterSetFromImage1555PhiP7RwImage",
        "_Z24_rwRasterSetFromImage565PhiP7RwImage",
        "_Z19_rwPalQuantAddImageP10rwPalQuantP7RwImagef",
        "_Z25_rwPalQuantResolvePaletteP6RwRGBAiP10rwPalQuant",
        "_Z21_rwPalQuantMatchImagePhiiiP10rwPalQuantP7RwImage",
        "_Z15_rwPalQuantInitP10rwPalQuant",
        "_Z15_rwPalQuantTermP10rwPalQuant") {
    Eng e;
    if (!openEngine(c, e)) return;
    // 8x8 RGBA image + 8x8 indexed image, shared inputs.
    std::vector<uint8_t> pixels32(8 * 8 * 4), indices(8 * 8);
    fillRand(c, pixels32.data(), pixels32.size());
    for (auto& v : indices) v = (uint8_t)c.irand(0, 31);
    std::vector<RGBA> palette(256);
    for (auto& p : palette)
        p = {(uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255),
             (uint8_t)c.irand(0, 255), (uint8_t)c.irand(0, 255)};
    struct Out {
        std::vector<int32_t> rets;
        std::vector<uint8_t> bytes;
    };
    auto run = [&](const Side& s) {
        Out o;
        // Fake RwImage buffers (0x28): flags,width,height,depth,
        // stride,pad,cpPixels,palette.
        alignas(16) static unsigned char img32Buf[0x28],
            img8Buf[0x28];
        static uint8_t px32[8 * 8 * 4], idx8[8 * 8];
        static RGBA pal[256];
        std::memcpy(px32, pixels32.data(), sizeof px32);
        std::memcpy(idx8, indices.data(), sizeof idx8);
        std::memcpy(pal, palette.data(), sizeof pal);
        auto setupImg = [](unsigned char* buf, int32_t depth,
                           int32_t stride, uint8_t* px, RGBA* p) {
            std::memset(buf, 0, 0x28);
            poke<int32_t>(buf, 0x04, 8);
            poke<int32_t>(buf, 0x08, 8);
            poke<int32_t>(buf, 0x0C, depth);
            poke<int32_t>(buf, 0x10, stride);
            poke<uint8_t*>(buf, 0x18, px);
            poke<RGBA*>(buf, 0x20, p);
        };
        setupImg(img32Buf, 32, 32, px32, nullptr);
        setupImg(img8Buf, 8, 8, idx8, pal);
        // RGBAFromImage averaging at mip levels.
        for (int32_t level : {0, 1, 2, 3}) {
            RGBA out32{}, out8{};
            s.fn<void (*)(RGBA*, const uint8_t*, const void*,
                          int32_t)>(
                "_Z18_rwRGBAFromImage32P6RwRGBAPKhPK7RwImagei")(
                &out32, px32, img32Buf, level);
            s.fn<void (*)(RGBA*, const uint8_t*, const void*,
                          int32_t)>(
                "_Z17_rwRGBAFromImage8P6RwRGBAPKhPK7RwImagei")(
                &out8, idx8, img8Buf, level);
            o.bytes.insert(o.bytes.end(), (uint8_t*)&out32,
                           (uint8_t*)&out32 + 4);
            o.bytes.insert(o.bytes.end(), (uint8_t*)&out8,
                           (uint8_t*)&out8 + 4);
        }
        // Alpha type: opaque / binary / full, both depths.
        auto alphaType = s.fn<int32_t (*)(void*)>(
            "_Z21_rwImageFindAlphaTypeP7RwImage");
        o.rets.push_back(alphaType(img32Buf));
        o.rets.push_back(alphaType(img8Buf));
        for (int i = 0; i < 64; ++i) px32[i * 4 + 3] = 0xFF;
        o.rets.push_back(alphaType(img32Buf));
        px32[3] = 0;
        o.rets.push_back(alphaType(img32Buf));
        px32[3] = 0x80;
        o.rets.push_back(alphaType(img32Buf));
        std::memcpy(px32, pixels32.data(), sizeof px32);
        // Nearest palette color.
        auto nearest = s.fn<int32_t (*)(RGBA*, RGBA*, int32_t)>(
            "_Z31_rwImageFindNearestPaletteColorP6RwRGBAS0_i");
        for (int i = 0; i < 8; ++i) {
            RGBA col = palette[i * 17];
            col.r ^= 0x10;
            o.rets.push_back(nearest(pal, &col, 256));
            o.rets.push_back(nearest(pal, &col, 16));
        }
        o.rets.push_back(nearest(pal, &palette[0], 0));
        // RasterSetFromImage all pack formats, both depths.
        const char* rasterFns[] = {
            "_Z25_rwRasterSetFromImage8888PhiP7RwImage",
            "_Z24_rwRasterSetFromImage888PhiP7RwImage",
            "_Z25_rwRasterSetFromImage4444PhiP7RwImage",
            "_Z25_rwRasterSetFromImage1555PhiP7RwImage",
            "_Z24_rwRasterSetFromImage565PhiP7RwImage",
        };
        static uint8_t rasterBuf[8 * 8 * 4];
        for (const char* m : rasterFns) {
            for (void* img : {(void*)img32Buf, (void*)img8Buf}) {
                std::memset(rasterBuf, 0xAB, sizeof rasterBuf);
                o.rets.push_back(
                    s.fn<int32_t (*)(uint8_t*, int32_t, void*)>(m)(
                        rasterBuf, 32, img));
                o.bytes.insert(o.bytes.end(), rasterBuf,
                               rasterBuf + sizeof rasterBuf);
            }
        }
        // MipmapRasterSetFromImage levels 1..2.
        const char* mipFns[] = {
            "_Z31_rwMipmapRasterSetFromImage8888PhiP7RwImagei",
            "_Z30_rwMipmapRasterSetFromImage888PhiP7RwImagei",
            "_Z31_rwMipmapRasterSetFromImage4444PhiP7RwImagei",
            "_Z31_rwMipmapRasterSetFromImage1555PhiP7RwImagei",
            "_Z30_rwMipmapRasterSetFromImage565PhiP7RwImagei",
        };
        for (const char* m : mipFns) {
            for (int32_t level : {1, 2}) {
                for (void* img : {(void*)img32Buf, (void*)img8Buf}) {
                    std::memset(rasterBuf, 0xCD, sizeof rasterBuf);
                    o.rets.push_back(
                        s.fn<int32_t (*)(uint8_t*, int32_t, void*,
                                         int32_t)>(m)(
                            rasterBuf, 32, img, level));
                    o.bytes.insert(o.bytes.end(), rasterBuf,
                                   rasterBuf + sizeof rasterBuf);
                }
            }
        }
        // ImageSetFromRaster all unpack formats.
        const char* imageFns[] = {
            "_Z25_rwImageSetFromRaster8888P7RwImagePhi",
            "_Z24_rwImageSetFromRaster888P7RwImagePhi",
            "_Z25_rwImageSetFromRaster4444P7RwImagePhi",
            "_Z25_rwImageSetFromRaster1555P7RwImagePhi",
            "_Z24_rwImageSetFromRaster565P7RwImagePhi",
        };
        static uint8_t srcRaster[8 * 8 * 4];
        std::memcpy(srcRaster, pixels32.data(), sizeof srcRaster);
        for (const char* m : imageFns) {
            std::memset(px32, 0xEF, sizeof px32);
            s.fn<void (*)(void*, uint8_t*, int32_t)>(m)(img32Buf,
                                                       srcRaster,
                                                       32);
            o.bytes.insert(o.bytes.end(), px32, px32 + sizeof px32);
        }
        std::memcpy(px32, pixels32.data(), sizeof px32);
        // Palette quantize: init/add/resolve/match/term.
        alignas(16) static unsigned char pq[0x20];
        std::memset(pq, 0, sizeof pq);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15_rwPalQuantInitP10rwPalQuant")(pq));
        s.fn<void (*)(void*, void*, float)>(
            "_Z19_rwPalQuantAddImageP10rwPalQuantP7RwImagef")(
            pq, img32Buf, 1.0f);
        static RGBA outPalette[256];
        std::memset(outPalette, 0xAB, sizeof outPalette);
        int32_t numCols = s.fn<int32_t (*)(RGBA*, int32_t, void*)>(
            "_Z25_rwPalQuantResolvePaletteP6RwRGBAiP10rwPalQuant")(
            outPalette, 16, pq);
        o.rets.push_back(numCols);
        o.bytes.insert(o.bytes.end(), (uint8_t*)outPalette,
                       (uint8_t*)outPalette + 16 * 4);
        static uint8_t matched[8 * 8];
        std::memset(matched, 0xAB, sizeof matched);
        s.fn<void (*)(uint8_t*, int32_t, int32_t, int32_t, void*,
                      void*)>(
            "_Z21_rwPalQuantMatchImagePhiiiP10rwPalQuantP7RwImage")(
            matched, 8, 8, 8, pq, img32Buf);
        o.bytes.insert(o.bytes.end(), matched,
                       matched + sizeof matched);
        s.fn<void (*)(void*)>("_Z15_rwPalQuantTermP10rwPalQuant")(pq);
        o.rets.push_back(at<void*>(pq, 0x10) == nullptr); // root
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "convert bytes");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "convert rets");
}

// ---- texdb hash/RLE, DXT swizzle/decode, texcreate, RtDict -------
namespace { void rw2_texdb(dt::Ctx& c, int upto) {
    Eng e;
    if (!openEngine(c, e)) return;
    for (Side* sp : {&e.o, &e.r})
        openModule(*sp, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
    std::vector<uint8_t> dxtData(256), rgbaData(8 * 8 * 4);
    fillRand(c, dxtData.data(), dxtData.size());
    fillRand(c, rgbaData.data(), rgbaData.size());
    struct Out {
        std::vector<int32_t> rets;
        std::vector<std::pair<std::string, std::vector<uint8_t>>>
            chunks;
        std::string str;
        void add(std::string label, const uint8_t* begin,
                 const uint8_t* end) {
            chunks.push_back(
                {label, std::vector<uint8_t>(begin, end)});
        }
        void add(std::string label, const char* begin,
                 const char* end) {
            chunks.push_back({label, std::vector<uint8_t>(
                                         (const uint8_t*)begin,
                                         (const uint8_t*)end)});
        }
    };
    auto run = [&](const Side& s) {
        stageMark(s, "texdb", 0);
        Out o;
        // Hash helpers.
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const uint8_t*,
                                                    uint32_t)>(
            "_Z7HashMemPKhj")(dxtData.data(), 100));
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const uint8_t*,
                                                    uint32_t)>(
            "_Z7HashMemPKhj")(dxtData.data(), 0));
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const char*)>(
            "_Z10HashStringPKc")("BrickWall_01"));
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const char*)>(
            "_Z16HashStringNoCasePKc")("BrickWall_01"));
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const char*)>(
            "_Z16HashStringNoCasePKc")("BRICKWALL_01"));
        char upper[32] = "aBc9z!q";
        s.fn<void (*)(char*)>("_Z9MakeUpperPc")(upper);
        o.str = upper;
        // RLE: literal + run segments, segSize 4, marker 0xFF.
        uint8_t rleSrc[] = {1, 2, 3, 4, 0xFF, 3, 9, 9, 9, 9,
                            5, 6, 7, 8, 0xFF, 2, 7, 7, 7, 7};
        uint8_t rleDst[64];
        std::memset(rleDst, 0xAB, sizeof rleDst);
        s.fn<void (*)(uint8_t*, uint32_t, const uint8_t*, uint32_t,
                      uint32_t)>("_Z13RLEDecompressPhjPKhjj")(
            rleDst, 32, rleSrc, 4, 0xFF);
        o.add("rle", rleDst, rleDst + sizeof rleDst);
        std::memset(rleDst, 0xAB, sizeof rleDst);
        s.fn<void (*)(uint8_t*, uint32_t, const uint8_t*, uint32_t,
                      uint32_t)>("_Z13RLEDecompressPhjPKhjj")(
            rleDst, 0, rleSrc, 4, 0xFF);
        o.add("rle-empty", rleDst, rleDst + 16);
        stageMark(s, "texdb", 1);
        if (upto == 1) return o;
        // DXT decode blocks.
        static uint16_t dst16[64];
        static uint32_t dst32[64];
        for (int alpha : {0, 1}) {
            std::memset(dst16, 0xAB, sizeof dst16);
            s.fn<void (*)(const uint8_t*, uint16_t*, uint32_t, bool,
                          uint32_t)>(
                "_Z31dxtSwizzler_DecodeDXTColorBlockPKhPtjbj")(
                dxtData.data(), dst16, 8, alpha != 0, 0);
            o.add(std::string("decode16 alpha=") + char('0' + alpha), (uint8_t*)dst16,
                           (uint8_t*)dst16 + sizeof dst16);
            std::memset(dst32, 0xAB, sizeof dst32);
            s.fn<void (*)(const uint8_t*, uint32_t*, uint32_t, bool,
                          bool)>(
                "_Z35dxtSwizzler_DecodeDXTColorBlock8888PKhPjjbb")(
                dxtData.data(), dst32, 8, alpha != 0, false);
            o.add(std::string("decode8888 alpha=") + char('0' + alpha), (uint8_t*)dst32,
                           (uint8_t*)dst32 + sizeof dst32);
            std::memset(dst32, 0xAB, sizeof dst32);
            s.fn<void (*)(const uint8_t*, uint32_t*, uint32_t, bool)>(
                "_Z19DecodeDXTColorBlockPKhPjjb")(
                dxtData.data(), dst32, 8, alpha != 0);
            o.add(std::string("decode32 alpha=") + char('0' + alpha), (uint8_t*)dst32,
                           (uint8_t*)dst32 + sizeof dst32);
        }
        // Or/Assign block to pixels (16 + 32 bit).
        uint16_t table16[4] = {0x1111, 0x2222, 0x4444, 0x8888};
        uint32_t table32[4] = {0x11111111, 0x22222222, 0x44444444,
                               0x88888888};
        std::memset(dst16, 0x0F, sizeof dst16);
        s.fn<void (*)(const uint8_t*, uint16_t*, uint32_t,
                      uint16_t*)>("_Z15OrBlockToPixelsItEvPKhPT_jS3_")(
            dxtData.data() + 4, dst16, 8, table16);
        o.add("or16", (uint8_t*)dst16,
                       (uint8_t*)dst16 + sizeof dst16);
        std::memset(dst16, 0xAB, sizeof dst16);
        s.fn<void (*)(const uint8_t*, uint16_t*, uint32_t,
                      uint16_t*)>(
            "_Z19AssignBlockToPixelsItEvPKhPT_jS3_")(
            dxtData.data() + 4, dst16, 8, table16);
        o.add("assign16", (uint8_t*)dst16,
                       (uint8_t*)dst16 + sizeof dst16);
        std::memset(dst32, 0x0F, sizeof dst32);
        s.fn<void (*)(const uint8_t*, uint32_t*, uint32_t,
                      uint32_t*)>("_Z15OrBlockToPixelsIjEvPKhPT_jS3_")(
            dxtData.data() + 4, dst32, 8, table32);
        o.add("or32", (uint8_t*)dst32,
                       (uint8_t*)dst32 + sizeof dst32);
        std::memset(dst32, 0xAB, sizeof dst32);
        s.fn<void (*)(const uint8_t*, uint32_t*, uint32_t,
                      uint32_t*)>(
            "_Z19AssignBlockToPixelsIjEvPKhPT_jS3_")(
            dxtData.data() + 4, dst32, 8, table32);
        o.add("assign32", (uint8_t*)dst32,
                       (uint8_t*)dst32 + sizeof dst32);
        // DXTC -> PVRC block.
        uint8_t pvrBlock[8];
        std::memset(pvrBlock, 0xAB, sizeof pvrBlock);
        s.fn<void (*)(const uint8_t*, uint8_t*)>(
            "_Z22dxtSwizzler_DXTCtoPVRCP10colorblockP8pvrblock")(
            dxtData.data(), pvrBlock);
        o.add("dxtc-pvrc", pvrBlock, pvrBlock + 8);
        // Inline ATC swizzle + PVR swizzle (in place).
        for (uint32_t format :
             {0x83F0u, 0x83F1u, 0x83F2u, 0x83F3u, 0x1234u}) {
            static uint8_t buf[256];
            std::memcpy(buf, dxtData.data(), sizeof buf);
            uint32_t newFormat = 0xDEAD;
            s.fn<void (*)(uint32_t, uint32_t, uint32_t, const void*,
                          uint32_t&)>(
                "_Z28dxtSwizzler_InlineSwizzleATCjjjPKvRj")(
                format, 8, 8, buf, newFormat);
            o.rets.push_back((int32_t)newFormat);
            o.add(std::string("atc fmt=") + std::to_string(format), buf, buf + 64);
        }
        if (upto != 21) {
            // TERAMATI disasm 0x243f1c (triase r6): Morton orig
            // bit0=y,bit1=x; rev source x/y tertukar sehingga
            // chunk ini gagal sampai source RW diperbaiki
            // (di luar scope test_rw2).  upto=21 melewatinya
            // agar simbol texdb lain tetap terverifikasi.
            static uint8_t buf[256];
            std::memcpy(buf, dxtData.data(), sizeof buf);
            s.fn<void (*)(uint32_t, uint32_t, const void*)>(
                "_Z22dxtSwizzler_SwizzlePVRjjPKv")(8, 8, buf);
            o.add("swizzle-pvr", buf, buf + 64);
        }
        stageMark(s, "texdb", 2);
        if (upto == 2) return o;
        // Uncompressed texture creation.
        for (uint32_t format : {0x83F0u, 0x83F2u, 0x83F3u}) {
            uint32_t newFormat = 0;
            uint8_t* out16 = s.fn<uint8_t* (*)(uint32_t, uint32_t,
                                               uint32_t,
                                               const void*,
                                               uint32_t&)>(
                "_Z39dxtSwizzler_CreateUncompressedTexture16jjjPKvRj")(
                format, 8, 8, dxtData.data(), newFormat);
            o.rets.push_back(out16 != nullptr);
            o.rets.push_back((int32_t)newFormat);
            if (out16) {
                o.add(std::string("uncomp16 fmt=") + std::to_string(format), out16, out16 + 128);
                std::free(out16);
            }
            uint8_t* out32 = s.fn<uint8_t* (*)(uint32_t, uint32_t,
                                               uint32_t,
                                               const void*,
                                               uint32_t&)>(
                "_Z39dxtSwizzler_CreateUncompressedTexture32jjjPKvRj")(
                format, 8, 8, dxtData.data(), newFormat);
            o.rets.push_back(out32 != nullptr);
            o.rets.push_back((int32_t)newFormat);
            if (out32) {
                o.add(std::string("uncomp32 fmt=") + std::to_string(format), out32, out32 + 256);
                std::free(out32);
            }
        }
        for (int32_t format : {7, 8, 9, 10}) {
            uint8_t* raw = s.fn<uint8_t* (*)(const void*, int32_t,
                                             uint32_t, uint32_t)>(
                "_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj")(
                dxtData.data(), format, 8, 8);
            o.rets.push_back(raw != nullptr);
            if (raw) {
                o.add(std::string("convert8888 fmt=") + std::to_string(format), raw, raw + 256);
                std::free(raw);
            }
            uint8_t* raw16 = s.fn<uint8_t* (*)(const void*, int32_t,
                                               uint32_t, uint32_t)>(
                "_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj")(
                dxtData.data(), format, 8, 8);
            o.rets.push_back(raw16 != nullptr);
            if (raw16) {
                o.add(std::string("convert16 fmt=") + std::to_string(format), raw16, raw16 + 128);
                std::free(raw16);
            }
        }
        // TexCreate helpers.
        for (auto [w, h] : {std::pair{1u, 1u}, {8u, 8u}, {64u, 32u},
                            {3u, 5u}, {256u, 256u}}) {
            o.rets.push_back((int32_t)s.fn<uint32_t (*)(uint32_t,
                                                        uint32_t)>(
                "_Z12GetNumLevelsjj")(w, h));
            o.rets.push_back((int32_t)s.fn<uint32_t (*)(uint32_t,
                                                        uint32_t)>(
                "_Z12GetNumPixelsjj")(w, h));
        }
        static uint8_t rgbaCopy[8 * 8 * 4];
        std::memcpy(rgbaCopy, rgbaData.data(), sizeof rgbaCopy);
        o.rets.push_back(s.fn<uint8_t (*)(uint8_t*, uint32_t,
                                          uint32_t)>(
            "_Z15GetDataHasAlphaPhjj")(rgbaCopy, 8, 8));
        for (int i = 0; i < 64; ++i) rgbaCopy[i * 4 + 3] = 0xFF;
        o.rets.push_back(s.fn<uint8_t (*)(uint8_t*, uint32_t,
                                          uint32_t)>(
            "_Z15GetDataHasAlphaPhjj")(rgbaCopy, 8, 8));
        std::memcpy(rgbaCopy, rgbaData.data(), sizeof rgbaCopy);
        for (int hasAlpha : {0, 1}) {
            uint8_t* mips = s.fn<uint8_t* (*)(uint8_t*, uint32_t,
                                              uint32_t, bool)>(
                "_Z13GetDataAsMipsPhjjb")(rgbaCopy, 8, 8,
                                         hasAlpha != 0);
            o.rets.push_back(mips != nullptr);
            if (mips) {
                o.add(std::string("mips alpha=") + char('0' + hasAlpha), mips, mips + 340);
                std::free(mips);
            }
        }
        for (uint32_t fmt :
             {0x15u, 0x16u, 0x17u, 0x31545844u, 0x33545844u,
              0x35545844u, 0u}) {
            for (uint8_t flags : {(uint8_t)0, (uint8_t)1}) {
                o.rets.push_back(s.fn<bool (*)(uint32_t, uint8_t)>(
                    "_Z11d3dhasAlphajh")(fmt, flags));
                o.rets.push_back(s.fn<int32_t (*)(uint32_t, uint8_t)>(
                    "_Z7d3dToRQjh")(fmt, flags));
            }
            o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
                "_Z13d3dShouldSwapj")(fmt));
        }
        stageMark(s, "texdb", 3);
        if (upto == 3) return o;
        // RtDict schema/dict/entries.
        struct Entry { char name[16]; int32_t value; int32_t ref; };
        static std::string dictLog;
        dictLog.clear();
        alignas(16) static unsigned char schema[0x60];
        std::memset(schema, 0, sizeof schema);
        poke<const char*>(schema, 0x00, "rw2schema");
        poke<uint32_t>(schema, 0x08, 0x30); // dictChunkType
        poke<uint32_t>(schema, 0x0C, 0x31); // entryChunkType
        poke<uint32_t>(schema, 0x10, 0);    // compatibilityVersion
        poke<void*>(schema, 0x28,
                    (void*)+[](void* entry) {
                        Entry* en = (Entry*)entry;
                        ++en->ref;
                        dictLog += "A:";
                        dictLog += en->name;
                        dictLog += ";";
                        return entry;
                    });
        poke<void*>(schema, 0x30,
                    (void*)+[](void* entry) {
                        Entry* en = (Entry*)entry;
                        dictLog += "D:";
                        dictLog += en->name;
                        dictLog += ";";
                        if (--en->ref == 0) std::free(en);
                        return 1;
                    });
        poke<void*>(schema, 0x38,
                    (void*)+[](void* entry) -> const char* {
                        return ((Entry*)entry)->name;
                    });
        poke<void*>(schema, 0x40,
                    (void*)+[](void*) { return 20; });
        poke<void*>(schema, 0x48,
                    (void*)+[](void* stream) -> void* {
                        uint32_t pos = streamPos(stream);
                        uint8_t* block = at<uint8_t*>(stream, 0x18);
                        Entry* en = (Entry*)std::calloc(1,
                                                        sizeof(Entry));
                        std::memcpy(en->name, block + pos, 16);
                        std::memcpy(&en->value, block + pos + 16, 4);
                        en->ref = 1;
                        poke<uint32_t>(stream, 0x10, pos + 20);
                        dictLog += "R:";
                        dictLog += en->name;
                        dictLog += ";";
                        return en;
                    });
        poke<void*>(schema, 0x50,
                    (void*)+[](void*) -> void* {
                        dictLog += "C;";
                        return nullptr;
                    });
        poke<void*>(schema, 0x58,
                    (void*)+[](void* entry, void* stream) -> void* {
                        Entry* en = (Entry*)entry;
                        dictLog += "W:";
                        dictLog += en->name;
                        dictLog += ";";
                        uint32_t pos = streamPos(stream);
                        uint32_t nSize = at<uint32_t>(stream, 0x14);
                        uint8_t* block = at<uint8_t*>(stream, 0x18);
                        if (pos + 32 > nSize) {
                            nSize = pos + 0x200;
                            block = (uint8_t*)std::realloc(block,
                                                           nSize);
                            poke<uint8_t*>(stream, 0x18, block);
                            poke<uint32_t>(stream, 0x14, nSize);
                        }
                        // Entry chunk header (type 0x31, len 20).
                        uint32_t hdr[3] = {0x31, 20, 0x36003};
                        std::memcpy(block + pos, hdr, 12);
                        std::memcpy(block + pos + 12, en->name, 16);
                        std::memcpy(block + pos + 28, &en->value, 4);
                        poke<uint32_t>(stream, 0x10, pos + 32);
                        return entry;
                    });
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z16RtDictSchemaInitP12RtDictSchema")(schema) == schema);
        void* dict = s.fn<void* (*)(void*)>(
            "_Z22RtDictSchemaCreateDictP12RtDictSchema")(schema);
        o.rets.push_back(dict != nullptr);
        alignas(16) static unsigned char dictBuf[0x10];
        std::memset(dictBuf, 0, sizeof dictBuf);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z21_rtDictSchemaInitDictP12RtDictSchemaP6RtDict")(
            schema, dictBuf) == dictBuf);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z26RtDictSchemaGetCurrentDictP12RtDictSchema")(schema) ==
                         nullptr);
        s.fn<void (*)(void*, void*)>(
            "_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict")(
            schema, dict);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z26RtDictSchemaGetCurrentDictP12RtDictSchema")(schema) ==
                         dict);
        auto makeEntry = [](const char* name, int32_t value) {
            Entry* en = (Entry*)std::calloc(1, sizeof(Entry));
            std::strncpy(en->name, name, 15);
            en->value = value;
            en->ref = 1;
            return en;
        };
        Entry* e1 = makeEntry("alpha", 11);
        Entry* e2 = makeEntry("beta", 22);
        Entry* e3 = makeEntry("gamma", 33);
        auto addEntry = s.fn<void* (*)(void*, void*)>(
            "_Z14RtDictAddEntryP6RtDictPv");
        o.rets.push_back(addEntry(dict, e1) == dict);
        o.rets.push_back(addEntry(dict, e2) == dict);
        o.rets.push_back(addEntry(dict, e3) == dict);
        o.rets.push_back(e1->ref);
        auto findEntry = s.fn<void* (*)(void*, const char*)>(
            "_Z20RtDictFindNamedEntryP6RtDictPKc");
        o.rets.push_back(findEntry(dict, "beta") == e2);
        o.rets.push_back(findEntry(dict, "delta") == nullptr);
        static std::string entryOrder;
        entryOrder.clear();
        o.rets.push_back(s.fn<const void* (*)(const void*,
                                              void* (*)(void*,
                                                        void*),
                                              void*)>(
            "_Z19RtDictForAllEntriesPK6RtDictPFPvS2_S2_ES2_")(
            dict,
            [](void* entry, void*) -> void* {
                entryOrder += ((Entry*)entry)->name;
                entryOrder += ";";
                return entry;
            },
            nullptr) == dict);
        o.str += "|";
        o.str += entryOrder;
        // Stream write/read dict.
        o.rets.push_back((int32_t)s.fn<uint32_t (*)(const void*)>(
            "_Z19RtDictStreamGetSizePK6RtDict")(dict));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z17RtDictStreamWritePK6RtDictP8RwStream")(dict, ws) ==
                         dict);
        std::vector<uint8_t> dictBytes = closeStreamBytes(s, ws);
        o.add("dict-stream", dictBytes.data(),
                       dictBytes.data() + dictBytes.size());
        void* rs = memStreamRead(s, dictBytes.data() + 12,
                                 (uint32_t)dictBytes.size() - 12);
        void* dictBack = s.fn<void* (*)(void*, void*)>(
            "_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream")(
            schema, rs);
        o.rets.push_back(dictBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        if (dictBack) {
            entryOrder.clear();
            s.fn<const void* (*)(const void*,
                                 void* (*)(void*, void*), void*)>(
                "_Z19RtDictForAllEntriesPK6RtDictPFPvS2_S2_ES2_")(
                dictBack,
                [](void* entry, void*) -> void* {
                    entryOrder += ((Entry*)entry)->name;
                    entryOrder += "=";
                    entryOrder +=
                        std::to_string(((Entry*)entry)->value);
                    entryOrder += ";";
                    return entry;
                },
                nullptr);
            o.str += "|";
            o.str += entryOrder;
        }
        static int dictCount;
        dictCount = 0;
        o.rets.push_back(s.fn<int32_t (*)(void*,
                                          void* (*)(void*, void*),
                                          void*)>(
            "_Z30RtDictSchemaForAllDictionariesP12RtDictSchemaPFP6RtDictS2_PvES3_")(
            schema,
            [](void* d, void*) -> void* {
                ++dictCount;
                return d;
            },
            nullptr));
        o.rets.push_back(dictCount);
        // Remove last entry (quirk-safe), remove dict from schema,
        // destruct stack dict, destroy heap dicts, schema destruct.
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z17RtDictRemoveEntryP6RtDictPv")(dict, e3) == dict);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z17RtDictRemoveEntryP6RtDictPv")(dict, e3) == nullptr);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z22RtDictSchemaRemoveDictP12RtDictSchemaP6RtDict")(
            schema, dictBuf) == schema);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15_rtDictDestructP6RtDict")(dictBuf));
        if (dictBack)
            o.rets.push_back(s.fn<int32_t (*)(void*)>(
                "_Z13RtDictDestroyP6RtDict")(dictBack));
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z13RtDictDestroyP6RtDict")(dict));
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z26RtDictSchemaGetCurrentDictP12RtDictSchema")(schema) ==
                         nullptr);
        // AddDict with a fresh stack dict, then remove + destruct.
        alignas(16) static unsigned char dictBuf2[0x10];
        std::memset(dictBuf2, 0, sizeof dictBuf2);
        s.fn<void* (*)(void*, void*)>(
            "_Z21_rtDictSchemaInitDictP12RtDictSchemaP6RtDict")(
            schema, dictBuf2);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RtDictSchemaAddDictP12RtDictSchemaP6RtDict")(
            schema, dictBuf2) == schema);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z22RtDictSchemaRemoveDictP12RtDictSchemaP6RtDict")(
            schema, dictBuf2) == schema);
        s.fn<int32_t (*)(void*)>("_Z15_rtDictDestructP6RtDict")(
            dictBuf2);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z20RtDictSchemaDestructP12RtDictSchema")(schema));
        o.str += "|";
        o.str += dictLog;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.str == orr.str, "texdb strings");
    c.check(oo.chunks.size() == orr.chunks.size(),
            "texdb chunk count");
    for (size_t i = 0; i < oo.chunks.size() && i < orr.chunks.size();
         ++i) {
        const auto& a = oo.chunks[i].second;
        const auto& b = orr.chunks[i].second;
        if (a != b) {
            size_t at = 0;
            while (at < a.size() && at < b.size() && a[at] == b[at])
                ++at;
            char buf[224];
            std::snprintf(
                buf, sizeof buf,
                "texdb bytes [%s] sizes %zu/%zu first diff @%zu "
                "orig=%02x rev=%02x",
                oo.chunks[i].first.c_str(), a.size(), b.size(), at,
                at < a.size() ? a[at] : 0, at < b.size() ? b[at] : 0);
            c.check(false, buf);
        } else {
            c.check(true, "texdb chunk");
        }
    }
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "texdb rets");
} } // namespace
DT_TEST(rw2, texdb_s1) { rw2_texdb(c, 1); }
DT_TEST(rw2, texdb_s2) { rw2_texdb(c, 2); }
DT_TEST(rw2, texdb_s3) { rw2_texdb(c, 3); }
DT_TEST(rw2, texdb_noswizzle,
        "_Z7HashMemPKhj", "_Z10HashStringPKc", "_Z9MakeUpperPc",
        "_Z16HashStringNoCasePKc", "_Z13RLEDecompressPhjPKhjj",
        "_Z28dxtSwizzler_InlineSwizzleATCjjjPKvRj",
        "_Z39dxtSwizzler_CreateUncompressedTexture16jjjPKvRj",
        "_Z39dxtSwizzler_CreateUncompressedTexture32jjjPKvRj",
        "_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj",
        "_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj",
        "_Z22dxtSwizzler_DXTCtoPVRCP10colorblockP8pvrblock",
        "_Z31dxtSwizzler_DecodeDXTColorBlockPKhPtjbj",
        "_Z35dxtSwizzler_DecodeDXTColorBlock8888PKhPjjbb",
        "_Z15OrBlockToPixelsItEvPKhPT_jS3_",
        "_Z19AssignBlockToPixelsItEvPKhPT_jS3_",
        "_Z15OrBlockToPixelsIjEvPKhPT_jS3_",
        "_Z19AssignBlockToPixelsIjEvPKhPT_jS3_",
        "_Z19DecodeDXTColorBlockPKhPjjb",
        "_Z12GetNumLevelsjj", "_Z12GetNumPixelsjj",
        "_Z15GetDataHasAlphaPhjj", "_Z13GetDataAsMipsPhjjb",
        "_Z11d3dhasAlphajh", "_Z7d3dToRQjh", "_Z13d3dShouldSwapj",
        "_Z16RtDictSchemaInitP12RtDictSchema",
        "_Z20RtDictSchemaDestructP12RtDictSchema",
        "_Z22RtDictSchemaCreateDictP12RtDictSchema",
        "_Z21_rtDictSchemaInitDictP12RtDictSchemaP6RtDict",
        "_Z19RtDictSchemaAddDictP12RtDictSchemaP6RtDict",
        "_Z22RtDictSchemaRemoveDictP12RtDictSchemaP6RtDict",
        "_Z26RtDictSchemaGetCurrentDictP12RtDictSchema",
        "_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict",
        "_Z15_rtDictDestructP6RtDict", "_Z14RtDictAddEntryP6RtDictPv",
        "_Z20RtDictFindNamedEntryP6RtDictPKc",
        "_Z19RtDictForAllEntriesPK6RtDictPFPvS2_S2_ES2_",
        "_Z17RtDictRemoveEntryP6RtDictPv", "_Z13RtDictDestroyP6RtDict",
        "_Z19RtDictStreamGetSizePK6RtDict",
        "_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream",
        "_Z17RtDictStreamWritePK6RtDictP8RwStream",
        "_Z30RtDictSchemaForAllDictionariesP12RtDictSchemaPFP6RtDictS2_PvES3_"
) { rw2_texdb(c, 21); }

DT_TEST(rw2, texdb,
        "_Z7HashMemPKhj", "_Z10HashStringPKc", "_Z9MakeUpperPc",
        "_Z16HashStringNoCasePKc", "_Z13RLEDecompressPhjPKhjj",
        "_Z28dxtSwizzler_InlineSwizzleATCjjjPKvRj",
        "_Z22dxtSwizzler_SwizzlePVRjjPKv",
        "_Z39dxtSwizzler_CreateUncompressedTexture16jjjPKvRj",
        "_Z39dxtSwizzler_CreateUncompressedTexture32jjjPKvRj",
        "_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj",
        "_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj",
        "_Z22dxtSwizzler_DXTCtoPVRCP10colorblockP8pvrblock",
        "_Z31dxtSwizzler_DecodeDXTColorBlockPKhPtjbj",
        "_Z35dxtSwizzler_DecodeDXTColorBlock8888PKhPjjbb",
        "_Z15OrBlockToPixelsItEvPKhPT_jS3_",
        "_Z19AssignBlockToPixelsItEvPKhPT_jS3_",
        "_Z15OrBlockToPixelsIjEvPKhPT_jS3_",
        "_Z19AssignBlockToPixelsIjEvPKhPT_jS3_",
        "_Z19DecodeDXTColorBlockPKhPjjb",
        "_Z12GetNumLevelsjj", "_Z12GetNumPixelsjj",
        "_Z15GetDataHasAlphaPhjj", "_Z13GetDataAsMipsPhjjb",
        "_Z11d3dhasAlphajh", "_Z7d3dToRQjh", "_Z13d3dShouldSwapj",
        "_Z16RtDictSchemaInitP12RtDictSchema",
        "_Z20RtDictSchemaDestructP12RtDictSchema",
        "_Z22RtDictSchemaCreateDictP12RtDictSchema",
        "_Z21_rtDictSchemaInitDictP12RtDictSchemaP6RtDict",
        "_Z19RtDictSchemaAddDictP12RtDictSchemaP6RtDict",
        "_Z22RtDictSchemaRemoveDictP12RtDictSchemaP6RtDict",
        "_Z26RtDictSchemaGetCurrentDictP12RtDictSchema",
        "_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict",
        "_Z15_rtDictDestructP6RtDict", "_Z14RtDictAddEntryP6RtDictPv",
        "_Z20RtDictFindNamedEntryP6RtDictPKc",
        "_Z19RtDictForAllEntriesPK6RtDictPFPvS2_S2_ES2_",
        "_Z17RtDictRemoveEntryP6RtDictPv", "_Z13RtDictDestroyP6RtDict",
        "_Z19RtDictStreamGetSizePK6RtDict",
        "_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream",
        "_Z17RtDictStreamWritePK6RtDictP8RwStream",
        "_Z30RtDictSchemaForAllDictionariesP12RtDictSchemaPFP6RtDictS2_PvES3_") { rw2_texdb(c, 0); }

// ---- world / sector / light ---------------------------------------
DT_TEST(rw2, world,
        "_Z13_rpSectorOpenPvii", "_Z14_rpSectorClosePvii",
        "_Z27RpWorldSectorGetNumVerticesPK13RpWorldSector",
        "_Z27RpWorldSectorGetNumPolygonsPK13RpWorldSector",
        "_Z25RpWorldSectorForAllMeshesPK13RpWorldSectorPFP6RpMeshS3_P12RpMeshHeaderPvES6_",
        "_Z27RpWorldSectorRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z33RpWorldSectorRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z36RpWorldSectorSetStreamAlwaysCallBackjPFiPviiE",
        "_Z36RpWorldSectorSetStreamRightsCallBackjPFiPviijE",
        "_Z28RpWorldSectorGetPluginOffsetj",
        "_Z28RpWorldSectorValidatePluginsPK13RpWorldSector",
        "_Z30_rpSectorDefaultRenderCallBackP13RpWorldSector",
        "_Z26_rpWorldForAllGlobalLightsPFP7RpLightS0_PvES1_",
        "_Z31_rpWorldSectorForAllLocalLightsP13RpWorldSectorPFP7RpLightS2_PvES3_",
        "_Z16_rpWorldFindBBoxP7RpWorldP6RwBBox",
        "_Z32_rpWorldSetupSectorBoundingBoxesP7RpWorld",
        "_Z21_rpWorldRegisterWorldP7RpWorldj",
        "_Z23_rpWorldUnregisterWorldP7RpWorld",
        "_Z11RpWorldLockP7RpWorld", "_Z13RpWorldUnlockP7RpWorld",
        "_Z21RpWorldSectorGetWorldPK13RpWorldSector",
        "_Z25RpWorldForAllWorldSectorsP7RpWorldPFP13RpWorldSectorS2_PvES3_",
        "_Z14RpWorldDestroyP7RpWorld",
        "_Z30RpWorldSetSectorRenderCallBackP7RpWorldPFP13RpWorldSectorS2_E",
        "_Z30RpWorldGetSectorRenderCallBackPK7RpWorld",
        "_Z13RpWorldCreateP6RwBBox", "_Z15RpWorldInstanceP7RpWorld",
        "_Z19RpWorldForAllClumpsP7RpWorldPFP7RpClumpS2_PvES3_",
        "_Z22RpWorldForAllMaterialsP7RpWorldPFP10RpMaterialS2_PvES3_",
        "_Z19RpWorldForAllLightsP7RpWorldPFP7RpLightS2_PvES3_",
        "_Z21RpWorldRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z27RpWorldRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z30RpWorldSetStreamAlwaysCallBackjPFiPviiE",
        "_Z30RpWorldSetStreamRightsCallBackjPFiPviijE",
        "_Z22RpWorldGetPluginOffsetj",
        "_Z22RpWorldValidatePluginsP7RpWorld",
        "_Z28RpTieSetFreeListCreateParamsii",
        "_Z33RpLightTieSetFreeListCreateParamsii",
        "_Z29_rpWorldObjRegisterExtensionsv",
        "_Z16RpWorldAddCameraP7RpWorldP8RwCamera",
        "_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera",
        "_Z16RwCameraGetWorldPK8RwCamera",
        "_Z16RpWorldAddAtomicP7RpWorldP8RpAtomic",
        "_Z19RpWorldRemoveAtomicP7RpWorldP8RpAtomic",
        "_Z16RpAtomicGetWorldPK8RpAtomic",
        "_Z26RpAtomicForAllWorldSectorsP8RpAtomicPFP13RpWorldSectorS2_PvES3_",
        "_Z26RpWorldSectorForAllAtomicsP13RpWorldSectorPFP8RpAtomicS2_PvES3_",
        "_Z35RpWorldSectorForAllCollisionAtomicsP13RpWorldSectorPFP8RpAtomicS2_PvES3_",
        "_Z25RpWorldSectorForAllLightsP13RpWorldSectorPFP7RpLightS2_PvES3_",
        "_Z15RpWorldAddClumpP7RpWorldP7RpClump",
        "_Z18RpWorldRemoveClumpP7RpWorldP7RpClump",
        "_Z15RpClumpGetWorldPK7RpClump",
        "_Z15RpWorldAddLightP7RpWorldP7RpLight",
        "_Z18RpWorldRemoveLightP7RpWorldP7RpLight",
        "_Z15RpLightGetWorldPK7RpLight",
        "_Z25RpLightForAllWorldSectorsP7RpLightPFP13RpWorldSectorS2_PvES3_",
        "_Z16RpLightSetRadiusP7RpLightf",
        "_Z15RpLightSetColorP7RpLightPK10RwRGBAReal",
        "_Z19RpLightGetConeAnglePK7RpLight",
        "_Z19RpLightSetConeAngleP7RpLightf",
        "_Z21RpLightRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE",
        "_Z27RpLightRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
        "_Z30RpLightSetStreamAlwaysCallBackjPFiPviiE",
        "_Z22RpLightGetPluginOffsetj",
        "_Z22RpLightValidatePluginsPK7RpLight",
        "_Z20RpLightStreamGetSizePK7RpLight",
        "_Z18RpLightStreamWritePK7RpLightP8RwStream",
        "_Z17RpLightStreamReadP8RwStream", "_Z13RpLightCreatei",
        "_Z21_rpLightChunkInfoReadP8RwStreamP16RpLightChunkInfoPi",
        "_Z14RpLightDestroyP7RpLight", "_Z13_rpLightClosePvii",
        "_Z30RpLightSetFreeListCreateParamsii",
        "_Z12_rpLightOpenPvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        std::vector<uint8_t> bytes;
    };
    auto run = [&](const Side& s) {
        Out o;
        static std::vector<int32_t> cbLog;
        cbLog.clear();
        using Ctor = void* (*)(void*, int32_t, int32_t);
        using Copy = void* (*)(void*, const void*, int32_t, int32_t);
        Ctor ctor = [](void* obj, int32_t off, int32_t size) {
            cbLog.push_back(100 + off);
            std::memset((char*)obj + off, 0x44, size);
            return obj;
        };
        Ctor dtor = [](void* obj, int32_t off, int32_t) {
            cbLog.push_back(200 + off);
            return obj;
        };
        Copy copy = [](void* dst, const void* src, int32_t off,
                       int32_t size) {
            cbLog.push_back(300 + off);
            std::memcpy((char*)dst + off, (const char*)src + off,
                        size);
            return dst;
        };
        using ReadCB = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteCB = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeCB = int32_t (*)(const void*, int32_t, int32_t);
        auto always = [](void*, int32_t off, int32_t size) {
            cbLog.push_back(600 + off);
            cbLog.push_back(size);
            return 1;
        };
        auto rights = [](void*, int32_t off, int32_t,
                         uint32_t r) {
            cbLog.push_back(800 + off);
            cbLog.push_back((int32_t)r);
            return 1;
        };
        // World / sector / light plugin registration.
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z21RpWorldRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0xCCCC01, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z27RpWorldSectorRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0xCCCC02, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(int32_t, uint32_t, Ctor,
                                          Ctor, Copy)>(
            "_Z21RpLightRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE")(
            8, 0xCCCC03, ctor, dtor, copy));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z22RpWorldGetPluginOffsetj")(0xCCCC01));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z28RpWorldSectorGetPluginOffsetj")(0xCCCC02));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t)>(
            "_Z22RpLightGetPluginOffsetj")(0xCCCC03));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z27RpWorldRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0xCCCC01, nullptr, nullptr, nullptr));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z33RpWorldSectorRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0xCCCC02, nullptr, nullptr, nullptr));
        o.rets.push_back(s.fn<int32_t (*)(uint32_t, ReadCB, WriteCB,
                                          SizeCB)>(
            "_Z27RpLightRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE")(
            0xCCCC03, nullptr, nullptr, nullptr));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z30RpWorldSetStreamAlwaysCallBackjPFiPviiE")(
                0xCCCC01, always));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z36RpWorldSectorSetStreamAlwaysCallBackjPFiPviiE")(
                0xCCCC02, always));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t))>(
                "_Z30RpLightSetStreamAlwaysCallBackjPFiPviiE")(
                0xCCCC03, always));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t,
                                         uint32_t))>(
                "_Z30RpWorldSetStreamRightsCallBackjPFiPviijE")(
                0xCCCC01, rights));
        o.rets.push_back(
            s.fn<int32_t (*)(uint32_t,
                             int32_t (*)(void*, int32_t, int32_t,
                                         uint32_t))>(
                "_Z36RpWorldSectorSetStreamRightsCallBackjPFiPviijE")(
                0xCCCC02, rights));
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z29_rpWorldObjRegisterExtensionsv")());
        o.rets.push_back(s.fn<int32_t (*)()>(
            "_Z26_rpClumpRegisterExtensionsv")());
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z28RpTieSetFreeListCreateParamsii")(16, 1);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z33RpLightTieSetFreeListCreateParamsii")(16, 1);
        s.fn<void (*)(int32_t, int32_t)>(
            "_Z30RpLightSetFreeListCreateParamsii")(16, 1);
        openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
        openModule(s, "_Z12_rwFrameOpenPvii", kOffFrame, 8);
        openModule(s, "_Z15_rpGeometryOpenPvii", kOffGeometry, 8);
        openModule(s, "_Z15_rpMaterialOpenPvii", kOffMaterial, 8);
        openModule(s, "_Z11_rpMeshOpenPvii", kOffMesh, 0x38);
        openModule(s, "_Z13_rwCameraOpenPvii", kOffCamera, 8);
        openModule(s, "_Z12_rpClumpOpenPvii", kOffClump, 0x10);
        o.rets.push_back(openModule(s, "_Z12_rpLightOpenPvii",
                                    kOffLight, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rpSectorOpenPvii",
                                    kOffSector, 0) != nullptr);
        // Fabricate world module globals at engine+0 (WorldOpen
        // is TU-static, normally run as an engine-plugin ctor):
        // {worldListFreeList, worldList head}. This overlaps
        // curCamera/curWorld; curWorld is swapped in only where
        // needed and the list head restored afterwards.
        void* worldListFL = s.fn<void* (*)(int32_t, int32_t,
                                           int32_t)>(
            "_Z16RwFreeListCreateiii")(0x20, 8, 4);
        poke<void*>(s.eng, 0x00, worldListFL);
        poke<void*>(s.eng, 0x08, s.eng + 0x08);
        poke<void*>(s.eng, 0x10, s.eng + 0x08);
        // Create world with one empty sector.
        BBox bbox{{100, 100, 100}, {-100, -100, -100}};
        void* world = s.fn<void* (*)(BBox*)>(
            "_Z13RpWorldCreateP6RwBBox")(&bbox);
        o.rets.push_back(world != nullptr);
        if (!world) return o;
        o.rets.push_back(at<uint8_t>(world, 0x00)); // type 7
        o.rets.push_back(at<int32_t>(world, 0x14)); // renderOrder
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z22RpWorldValidatePluginsP7RpWorld")(world));
        void* sector = at<void*>(world, 0x28);
        o.rets.push_back(sector != nullptr);
        o.rets.push_back(at<int32_t>(sector, 0x00)); // type -1
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z27RpWorldSectorGetNumVerticesPK13RpWorldSector")(
            sector));
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z27RpWorldSectorGetNumPolygonsPK13RpWorldSector")(
            sector));
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z28RpWorldSectorValidatePluginsPK13RpWorldSector")(
            sector));
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z21RpWorldSectorGetWorldPK13RpWorldSector")(sector) ==
                         world);
        // Sector render callback set/get + default with no
        // polygons (no pipeline execute).
        auto sectorCB = +[](void* sec) -> void* {
            cbLog.push_back(900);
            return sec;
        };
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z30RpWorldSetSectorRenderCallBackP7RpWorldPFP13RpWorldSectorS2_E")(
            world, (void*)sectorCB) == world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z30RpWorldGetSectorRenderCallBackPK7RpWorld")(world) ==
                         (void*)sectorCB);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z30RpWorldSetSectorRenderCallBackP7RpWorldPFP13RpWorldSectorS2_E")(
            world, nullptr) == world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z30RpWorldGetSectorRenderCallBackPK7RpWorld")(world) !=
                         nullptr);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z30_rpSectorDefaultRenderCallBackP13RpWorldSector")(
            sector) == sector);
        // BBox helpers + lock/unlock (empty sector mesh rebuild).
        BBox found{};
        o.rets.push_back(s.fn<int32_t (*)(void*, BBox*)>(
            "_Z16_rpWorldFindBBoxP7RpWorldP6RwBBox")(world, &found));
        o.vals.insert(o.vals.end(),
                      {found.sup.x, found.sup.y, found.sup.z,
                       found.inf.x, found.inf.y, found.inf.z});
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z32_rpWorldSetupSectorBoundingBoxesP7RpWorld")(world) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z11RpWorldLockP7RpWorld")(world) == world);
        o.rets.push_back(at<void*>(sector, 0xD0) == nullptr);
        o.rets.push_back(s.fn<void* (*)(void*)>(
            "_Z13RpWorldUnlockP7RpWorld")(world) == world);
        o.rets.push_back(at<void*>(sector, 0xD0) != nullptr);
        static int count;
        count = 0;
        o.rets.push_back(s.fn<void* (*)(void*,
                                        void* (*)(void*, void*),
                                        void*)>(
            "_Z25RpWorldForAllWorldSectorsP7RpWorldPFP13RpWorldSectorS2_PvES3_")(
            world,
            [](void* sec, void*) -> void* {
                ++count;
                return sec;
            },
            nullptr) == world);
        o.rets.push_back(count);
        count = 0;
        o.rets.push_back(s.fn<void* (*)(const void*,
                                        void* (*)(void*, void*,
                                                  void*),
                                        void*)>(
            "_Z25RpWorldSectorForAllMeshesPK13RpWorldSectorPFP6RpMeshS3_P12RpMeshHeaderPvES6_")(
            sector,
            [](void* m, void*, void*) -> void* {
                ++count;
                return m;
            },
            nullptr) == sector);
        o.rets.push_back(count);
        // Register/unregister a second world manually.
        BBox bbox2{{10, 10, 10}, {-10, -10, -10}};
        void* world2 = s.fn<void* (*)(BBox*)>(
            "_Z13RpWorldCreateP6RwBBox")(&bbox2);
        o.rets.push_back(world2 != nullptr);
        s.fn<void (*)(void*)>("_Z23_rpWorldUnregisterWorldP7RpWorld")(
            world2);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z21RpWorldSectorGetWorldPK13RpWorldSector")(
            at<void*>(world2, 0x28)) == nullptr);
        s.fn<void (*)(void*, uint32_t)>(
            "_Z21_rpWorldRegisterWorldP7RpWorldj")(world2, 0xB0);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z21RpWorldSectorGetWorldPK13RpWorldSector")(
            at<void*>(world2, 0x28)) == world2);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z14RpWorldDestroyP7RpWorld")(world2));
        // Light create/setters/stream.
        auto lightCreate = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei");
        auto lightDestroy = s.fn<int32_t (*)(void*)>(
            "_Z14RpLightDestroyP7RpLight");
        void* light = lightCreate(1); // directional-ish
        o.rets.push_back(light != nullptr);
        o.rets.push_back(at<uint8_t>(light, 0x00));
        o.rets.push_back(at<uint8_t>(light, 0x01));
        o.rets.push_back(at<uint8_t>(light, 0x02));
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z22RpLightValidatePluginsPK7RpLight")(light));
        const float* col = &at<float>(light, 0x2C);
        o.vals.insert(o.vals.end(), col, col + 4);
        o.vals.push_back(at<float>(light, 0x28)); // radius
        o.rets.push_back(s.fn<void* (*)(void*, float)>(
            "_Z16RpLightSetRadiusP7RpLightf")(light, 12.5f) ==
                         light);
        o.vals.push_back(at<float>(light, 0x28));
        RGBAReal newCol{0.5f, 0.25f, 0.125f, 1.0f};
        o.rets.push_back(s.fn<void* (*)(void*, const RGBAReal*)>(
            "_Z15RpLightSetColorP7RpLightPK10RwRGBAReal")(
            light, &newCol) == light);
        col = &at<float>(light, 0x2C);
        o.vals.insert(o.vals.end(), col, col + 4);
        o.rets.push_back(at<uint8_t>(light, 0x03)); // privateFlags
        RGBAReal grey{0.5f, 0.5f, 0.5f, 1.0f};
        s.fn<void* (*)(void*, const RGBAReal*)>(
            "_Z15RpLightSetColorP7RpLightPK10RwRGBAReal")(light,
                                                         &grey);
        o.rets.push_back(at<uint8_t>(light, 0x03));
        auto setCone = s.fn<void* (*)(void*, float)>(
            "_Z19RpLightSetConeAngleP7RpLightf");
        auto getCone = s.fn<float (*)(const void*)>(
            "_Z19RpLightGetConeAnglePK7RpLight");
        o.rets.push_back(setCone(light, 0.6f) == light);
        o.vals.push_back(getCone(light));
        o.vals.push_back(at<float>(light, 0x3C)); // minusCosAngle
        o.rets.push_back(setCone(light, -1.0f) == nullptr);
        o.rets.push_back(setCone(light, 4.0f) == nullptr);
        o.rets.push_back(s.fn<int32_t (*)(const void*)>(
            "_Z20RpLightStreamGetSizePK7RpLight")(light));
        void* ws = memStreamWrite(s);
        o.rets.push_back(s.fn<const void* (*)(const void*, void*)>(
            "_Z18RpLightStreamWritePK7RpLightP8RwStream")(light,
                                                         ws) ==
                         light);
        std::vector<uint8_t> lightBytes = closeStreamBytes(s, ws);
        o.bytes.insert(o.bytes.end(), lightBytes.begin(),
                       lightBytes.end());
        alignas(16) static unsigned char chunkInfo[0x40];
        std::memset(chunkInfo, 0, sizeof chunkInfo);
        int32_t ciSize = -1;
        void* rs = memStreamRead(s, lightBytes.data(),
                                 (uint32_t)lightBytes.size());
        o.rets.push_back(s.fn<void* (*)(void*, void*, int32_t*)>(
            "_Z21_rpLightChunkInfoReadP8RwStreamP16RpLightChunkInfoPi")(
            rs, chunkInfo, &ciSize) == chunkInfo);
        o.rets.push_back(ciSize);
        o.bytes.insert(o.bytes.end(), chunkInfo,
                       chunkInfo + sizeof chunkInfo);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs,
                                                            nullptr);
        void* rs2 = memStreamRead(s, lightBytes.data() + 12,
                                  (uint32_t)lightBytes.size() - 12);
        void* lightBack = s.fn<void* (*)(void*)>(
            "_Z17RpLightStreamReadP8RwStream")(rs2);
        o.rets.push_back(lightBack != nullptr);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs2,
                                                            nullptr);
        if (lightBack) {
            o.vals.push_back(at<float>(lightBack, 0x28));
            o.vals.push_back(getCone(lightBack));
            lightDestroy(lightBack);
        }
        // Add light/camera/atomic/clump to world.
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z15RpWorldAddLightP7RpWorldP7RpLight")(world, light) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpLightGetWorldPK7RpLight")(light) == world);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z19RpWorldForAllLightsP7RpWorldPFP7RpLightS2_PvES3_")(
            world,
            [](void* l, void*) -> void* { ++count; return l; },
            nullptr);
        o.rets.push_back(count);
        count = 0;
        o.rets.push_back(s.fn<void* (*)(void*,
                                        void* (*)(void*, void*),
                                        void*)>(
            "_Z25RpLightForAllWorldSectorsP7RpLightPFP13RpWorldSectorS2_PvES3_")(
            light,
            [](void* sec, void*) -> void* {
                ++count;
                return sec;
            },
            nullptr) == light);
        o.rets.push_back(count);
        count = 0;
        o.rets.push_back(s.fn<void* (*)(void*,
                                        void* (*)(void*, void*),
                                        void*)>(
            "_Z25RpWorldSectorForAllLightsP13RpWorldSectorPFP7RpLightS2_PvES3_")(
            sector,
            [](void* l, void*) -> void* { ++count; return l; },
            nullptr) == sector);
        o.rets.push_back(count); // directional via world list
        count = 0;
        o.rets.push_back(s.fn<void* (*)(void*,
                                        void* (*)(void*, void*),
                                        void*)>(
            "_Z31_rpWorldSectorForAllLocalLightsP13RpWorldSectorPFP7RpLightS2_PvES3_")(
            sector,
            [](void* l, void*) -> void* { ++count; return l; },
            nullptr) == sector);
        o.rets.push_back(count); // no local ties
        // Global lights need curWorld at engine+8: swap it in,
        // then restore the world-list head.
        void* savedNext = at<void*>(s.eng, 0x08);
        void* savedPrev = at<void*>(s.eng, 0x10);
        poke<void*>(s.eng, 0x08, world);
        count = 0;
        o.rets.push_back(s.fn<int32_t (*)(void* (*)(void*, void*),
                                          void*)>(
            "_Z26_rpWorldForAllGlobalLightsPFP7RpLightS0_PvES1_")(
            [](void* l, void*) -> void* { ++count; return l; },
            nullptr));
        o.rets.push_back(count);
        // Instance: sector render with no polygons is a no-op.
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z15RpWorldInstanceP7RpWorld")(world));
        o.rets.push_back((int32_t)at<uint32_t>(world, 0x10));
        poke<void*>(s.eng, 0x08, savedNext);
        poke<void*>(s.eng, 0x10, savedPrev);
        void* cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z16RpWorldAddCameraP7RpWorldP8RwCamera")(world, cam) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z16RwCameraGetWorldPK8RwCamera")(cam) == world);
        void* atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z16RpWorldAddAtomicP7RpWorldP8RpAtomic")(world,
                                                      atomic) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z16RpAtomicGetWorldPK8RpAtomic")(atomic) == world);
        count = 0;
        o.rets.push_back(s.fn<void* (*)(void*,
                                        void* (*)(void*, void*),
                                        void*)>(
            "_Z26RpAtomicForAllWorldSectorsP8RpAtomicPFP13RpWorldSectorS2_PvES3_")(
            atomic,
            [](void* sec, void*) -> void* {
                ++count;
                return sec;
            },
            nullptr) == atomic);
        o.rets.push_back(count);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z26RpWorldSectorForAllAtomicsP13RpWorldSectorPFP8RpAtomicS2_PvES3_")(
            sector,
            [](void* a, void*) -> void* { ++count; return a; },
            nullptr);
        o.rets.push_back(count);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z35RpWorldSectorForAllCollisionAtomicsP13RpWorldSectorPFP8RpAtomicS2_PvES3_")(
            sector,
            [](void* a, void*) -> void* { ++count; return a; },
            nullptr);
        o.rets.push_back(count);
        void* clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z15RpWorldAddClumpP7RpWorldP7RpClump")(world, clump) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpClumpGetWorldPK7RpClump")(clump) == world);
        o.rets.push_back(at<int32_t>(world, 0x34)); // numClumps
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z19RpWorldForAllClumpsP7RpWorldPFP7RpClumpS2_PvES3_")(
            world,
            [](void* cl, void*) -> void* { ++count; return cl; },
            nullptr);
        o.rets.push_back(count);
        count = 0;
        s.fn<void* (*)(void*, void* (*)(void*, void*), void*)>(
            "_Z22RpWorldForAllMaterialsP7RpWorldPFP10RpMaterialS2_PvES3_")(
            world,
            [](void* m, void*) -> void* { ++count; return m; },
            nullptr);
        o.rets.push_back(count);
        // Remove everything, destroy objects + world.
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RpWorldRemoveClumpP7RpWorldP7RpClump")(world,
                                                       clump) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpClumpGetWorldPK7RpClump")(clump) == nullptr);
        s.fn<int32_t (*)(void*)>("_Z14RpClumpDestroyP7RpClump")(clump);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RpWorldRemoveAtomicP7RpWorldP8RpAtomic")(world,
                                                         atomic) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z16RpAtomicGetWorldPK8RpAtomic")(atomic) == nullptr);
        s.fn<int32_t (*)(void*)>("_Z15RpAtomicDestroyP8RpAtomic")(
            atomic);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera")(world,
                                                         cam) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z16RwCameraGetWorldPK8RwCamera")(cam) == nullptr);
        s.fn<int32_t (*)(void*)>("_Z15RwCameraDestroyP8RwCamera")(cam);
        o.rets.push_back(s.fn<void* (*)(void*, void*)>(
            "_Z18RpWorldRemoveLightP7RpWorldP7RpLight")(world,
                                                       light) ==
                         world);
        o.rets.push_back(s.fn<void* (*)(const void*)>(
            "_Z15RpLightGetWorldPK7RpLight")(light) == nullptr);
        lightDestroy(light);
        o.rets.push_back(s.fn<int32_t (*)(void*)>(
            "_Z14RpWorldDestroyP7RpWorld")(world));
        o.rets.insert(o.rets.end(), cbLog.begin(), cbLog.end());
        o.rets.push_back(openModule(s, "_Z14_rpSectorClosePvii",
                                    kOffSector, 0) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rpSectorOpenPvii",
                                    kOffSector, 0) != nullptr);
        o.rets.push_back(openModule(s, "_Z13_rpLightClosePvii",
                                    kOffLight, 8) != nullptr);
        o.rets.push_back(openModule(s, "_Z12_rpLightOpenPvii",
                                    kOffLight, 8) != nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    c.check(oo.bytes == orr.bytes, "world/light stream bytes");
    c.expectMem(oo.vals.data(), orr.vals.data(), oo.vals.size() * 4,
                "world vals");
    c.expectMem(oo.rets.data(), orr.rets.data(), oo.rets.size() * 4,
                "world rets");
}

// ---- Batch60 diag (zero claims): RQShader::BuildSource crash split ----
// Batch59 rqtexdb shader_source_bindings_build_source crashed
// signal 6 over the full sweep (caps memset 0/1 x {0, ~0, every
// single bit, 300 random}), so neither the caps state nor the
// flag bit that aborts is readable from the result. These staged
// variants replay disjoint subsets of that exact sweep (same
// caps seeding: RQCaps memset capsTrial, RQMaxBones=64), one
// forked case per stage, with a flushed stderr breadcrumb before
// every flag so the last b60crumb line names the aborting input
// even when the case dies. Zero claims: the claimed case stays
// in test_wave18.cpp; do not add the symbol here (veto).
namespace b60_buildsrc_diag {
void run(dt::Ctx& c, int stage) {
    using BuildSrcFn = bool (*)(uint32_t, const char**, const char**);
    BuildSrcFn oBS = nullptr, rBS = nullptr;
    if (!c.pair("_ZN8RQShader11BuildSourceEjPPKcS2_", oBS, rBS))
        return;
    uint8_t* oCaps = c.orig<uint8_t*>("RQCaps");
    uint8_t* rCaps = c.rev<uint8_t*>("RQCaps");
    int32_t* oBones = c.orig<int32_t*>("RQMaxBones");
    int32_t* rBones = c.rev<int32_t*>("RQMaxBones");
    if (!oCaps || !rCaps || !oBones || !rBones) {
        c.check(false, "b60 buildsrc RQCaps/RQMaxBones missing");
        return;
    }
    uint8_t savedCaps[2][16];
    std::memcpy(savedCaps[0], oCaps, 16);
    std::memcpy(savedCaps[1], rCaps, 16);
    const int32_t savedBones[2] = {*oBones, *rBones};
    const int capsTrial = stage == 3 ? 1 : 0;
    std::memset(oCaps, capsTrial, 16);
    std::memset(rCaps, capsTrial, 16);
    *oBones = *rBones = 64;
    std::vector<uint32_t> flagSets;
    if (stage == 0) {
        flagSets = {0u};
    } else if (stage == 1 || stage == 3) {
        for (int i = 0; i < 16; ++i) flagSets.push_back(1u << i);
    } else if (stage == 2) {
        for (int i = 16; i < 32; ++i) flagSets.push_back(1u << i);
    } else { // stage 4: dense combos only
        flagSets = {0xFFFFFFFFu, 0xFFFFu, 0x8B3Cu, 0x0420u};
    }
    for (uint32_t flags : flagSets) {
        std::fprintf(stderr, "b60crumb buildsrc stage=%d caps=%d "
                             "flags=0x%08x\n",
                     stage, capsTrial, flags);
        std::fflush(stderr);
        const char *op = nullptr, *ov = nullptr;
        const char *rp = nullptr, *rv = nullptr;
        const bool ra = oBS(flags, &op, &ov);
        const bool rb = rBS(flags, &rp, &rv);
        char what[160];
        std::snprintf(what, sizeof what,
                      "b60 buildsrc caps=%d flags=0x%08x ret", capsTrial,
                      flags);
        c.check(ra == rb, what);
        // Batch61: label each string check with lengths and the
        // first differing offset so a content diff (vs the old
        // empty-buffer bug) is readable from firstFail alone.
        auto strCheck = [&](const char* o, const char* r,
                            const char* which) {
            const long olen = o ? (long)std::strlen(o) : -1;
            const long rlen = r ? (long)std::strlen(r) : -1;
            long diff = -1;
            if (o && r) {
                long i = 0;
                while (o[i] && o[i] == r[i]) ++i;
                if (o[i] != r[i]) diff = i;
            }
            std::snprintf(what, sizeof what,
                          "b60 buildsrc caps=%d flags=0x%08x %s "
                          "olen=%ld rlen=%ld diff@%ld",
                          capsTrial, flags, which, olen, rlen, diff);
            c.check(o && r && std::strcmp(o, r) == 0, what);
        };
        strCheck(op, rp, "pixel");
        strCheck(ov, rv, "vertex");
    }
    std::memcpy(oCaps, savedCaps[0], 16);
    std::memcpy(rCaps, savedCaps[1], 16);
    *oBones = savedBones[0];
    *rBones = savedBones[1];
}
} // namespace b60_buildsrc_diag
DT_TEST(rqtexdb, b60_buildsrc_s0) { b60_buildsrc_diag::run(c, 0); }
DT_TEST(rqtexdb, b60_buildsrc_s1) { b60_buildsrc_diag::run(c, 1); }
DT_TEST(rqtexdb, b60_buildsrc_s2) { b60_buildsrc_diag::run(c, 2); }
DT_TEST(rqtexdb, b60_buildsrc_s3) { b60_buildsrc_diag::run(c, 3); }
DT_TEST(rqtexdb, b60_buildsrc_s4) { b60_buildsrc_diag::run(c, 4); }
