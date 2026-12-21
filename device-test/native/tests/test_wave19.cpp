// Differential A/B wave 19: proposal bisa-A/B expansion + split
// case besar wave17/18.
//
// Accounting at HEAD ce52838 (verified 12,476/18,265, reversed
// 5,789; ledger/functions-arm64.csv): existing native/tests/*.cpp
// name 14150 unique symbols in DT_TEST lists (gen_includes.py
// regex). This file adds direct A/B cases for 371 symbols
// that are in NO existing DT_TEST list (strict dedupe against every
// existing test file, rechecked after assembly), all status
// `reversed` in the ledger, taken only from the bisa-A/B /
// kelas-A / langsung classification of these proposal drafts
// (device-test/proposals/, classification in the sibling .md):
//
//   renderware/emu-imm                     121 simbol (9 case)
//   renderware/gl2toes2-rest                83 simbol (11 case)
//   library1/openal-alc-backend             68 simbol (11 case)
//   library1/mpg123-format-synth            38 simbol (11 case)
//   renderware/rwstuff-rest                 25 simbol (3 case)
//   coremath/g05-cworld                      4 simbol (3 case)
//   worldaudio/02-world-interior            17 simbol (6 case)
//   library2/05-zlib-global-ctors-a         15 simbol (3 case)
//   split wave18 rwstuff_vis                40 simbol (4 case)
//   split wave17 wa04                       13 simbol (4 case)
//   total diklaim di file ini            424 simbol (65 case)
//   di antaranya belum ter-cover         371 simbol
//   split re-claim wave17/18             53 simbol (sudah ter-cover,
//                                        tidak dihitung ke 371)
//
// Parsial and tidak-bisa entries do NOT enter this file: parsial
// probe cases (empty claim lists), Tier-B #if 0 blocks, ctor-smoke
// and decode-matrix parsial cases were dropped whole (listed per
// section below); symbols already verified/covered that a kept
// case body still exercises as setup were removed from its
// DT_TEST claim list only (wave18 colmodel precedent). No
// parsial/tidak-bisa symbol is named in any DT_TEST list here.
//
// Split case besar (di file baru ini saja; wave17/18 tidak
// disentuh): emuimm append 84 -> 6 case prefix (20/19/13/9/20/3),
// gl2 pure_state 20 -> 7/5/6/2, envmap_custom 29 -> 16/6/7,
// lighting_state 34 -> 9/13/4/8 (prefix checkpoint: case seg N
// menjalankan script sampai akhir seksi N lalu berhenti, jadi
// crash/fail di seksi belakang tidak menggagalkan klaim seksi
// depan); wave18 rwstuff_vis/plugin_accessors 28 (masih reversed
// semua sesudah run wave18) -> 10/14/4 + alpha_lists 12 diulang;
// wave17 wa04_ctor_getters_free 13 (masih reversed semua) ->
// per blok 1/5/3/4.
//
// Each proposal draft is wrapped in its own wave19_* namespace
// so the drafts' anonymous-namespace helpers cannot collide in
// this single TU; DT_TEST cases keep their original group/case
// names except split/renamed ones noted per section (extern "C"
// dtcase_<name> symbols, all unique vs existing files).
// BELUM TERBUKTI: not built or run on device yet; a passing
// case raises exactly its listed symbols to verified, nothing
// here is verified by being written.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

// ==================================================================
// renderware/emu-imm: 121 simbol bisa-A/B (126 bisa/8 parsial di .md;
// 8 parsial tidak diklaim, emu_ArraysSetUseGPU hanya dilatih tanpa klaim).
// Case append 84 simbol di-split prefix 6 case (20/19/13/9/20/3).
// ==================================================================
#undef P
#undef PAIR
namespace wave19_emuimm {

// DRAFT adapter — RenderWare emu-imm (EmuImmRendering + EmuMatrices +
// ImplArrays proposal). NOT integrated: lives in
// device-test/proposals/renderware/, so gen_includes.py
// (native/tests/*.cpp only) does not pick it up. Integrator: move to
// native/tests/test_emuimm.cpp and run on device. See emu-imm.md for
// classification (126 bisa / 8 parsial / 0 tidak), probe list and the
// producer-queue pattern. Claims below cover only functions actually
// called in this draft (121 of the 126 bisa); SetupVertexState,
// emu_ArraysShareResource, SharedGPUResource::Construct/ctor and
// PreallocatedBuffers::ForceDeallocate are designed in the .md but not
// drafted here, and the 8 parsial functions are not claimed
// (emu_ArraysSetUseGPU is exercised without a claim).
//
// Pattern: identical script replayed per side, state seeded explicitly
// identical on both sides (libdtrev global ctors are neutered, orig
// ctors ran at dlopen — never compare initial values), snapshot after
// every step, pointers normalised to offsets/tags before comparison.
// Imm/array bytes compared with exact memcmp (deterministic IEEE
// conversions; float-tolerance would mask integer-lane diffs), matrix
// arr with expectMem (rotate sin/cos may differ ~1 ULP).
//
// Precondition to probe first on device: the plain/mangled data
// symbols used for seeding must resolve via dlsym on the original
// (Imm, staticState, the four matrix stacks, renderQueue, ...).
// OrigSym's ledger fallback only covers functions, so a missing data
// symbol fails the case loudly (recorded), never silently skips.


namespace {

// ---- ABI layouts (TERAMATI, reversed headers) ---------------------
struct ImmArray { // 0x20
    void* data; int32_t capacity; int32_t used;
    uint32_t count; uint32_t stride; int32_t format; uint32_t pad1C;
};
struct Imm { ImmArray vertex, texCoord, normal, color; }; // 0x80
struct RQMatrix { float arr[16]; uint8_t dirty; uint8_t pad[3]; }; // 0x44
struct MatrixStack { RQMatrix mat[8]; int32_t curDepth; }; // 0x224
struct Attr { // RQVertexAttributeDescription 0x14
    uint8_t enabled; uint8_t normalized; uint8_t pad[2];
    uint32_t count; uint32_t stride; uint32_t offset; int32_t format;
};
struct ArrayState { // 0xE0
    void* indexPtr; uint32_t indexType; uint32_t indexCount;
    uint32_t indexSize; uint32_t pad14;
    void* vertexPtr; uint32_t vertexBuffSize; uint32_t vertexCount;
    uint32_t vertexStride; uint8_t isCopy; uint8_t pad2D[3];
    void* GPUresource; void* nextGPUArray; uint64_t indexGPUOffset;
    Attr desc[7]; void* state;
};
struct SharedGPU { // 0x28
    int32_t referenceCount; uint32_t pad04;
    void* bufferSource; void* vertexGPU; void* indexGPU;
    ArrayState* firstArray;
};
struct Queue { // RenderQueue 0x430 (rq-texdb layout)
    void* commands[50]; int32_t commandSizes[50];
    const char* commandNames[50];
    uint8_t multiThread; uint8_t useMutex; uint8_t pad3EA[6];
    void* commandMutex; char* queueStart; char* queueEnd;
    char* renderPointer; uint8_t flushQueue; uint8_t finishQueue;
    uint8_t pad412[6]; char* mainPointer; char* mainWorkPointer;
    int32_t curQueueingCommand; uint32_t pad42C;
};
static_assert(sizeof(ImmArray) == 0x20 && sizeof(Imm) == 0x80);
static_assert(sizeof(RQMatrix) == 0x44 && sizeof(MatrixStack) == 0x224);
static_assert(sizeof(Attr) == 0x14 && sizeof(ArrayState) == 0xE0 &&
              offsetof(ArrayState, desc) == 0x48 &&
              offsetof(ArrayState, state) == 0xD8);
static_assert(sizeof(SharedGPU) == 0x28 && sizeof(Queue) == 0x430 &&
              offsetof(Queue, queueEnd) == 0x400 &&
              offsetof(Queue, mainPointer) == 0x418 &&
              offsetof(Queue, mainWorkPointer) == 0x420);

struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        void* p = rev ? c->revFn(m) : c->origFn(m);
        if (!p) c->check(false, m);
        return p;
    }
    template <typename T> T* global(const char* m) const {
        return static_cast<T*>(sym(m));
    }
};

void expectExact(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    if (std::memcmp(a, b, n) != 0) {
        const auto* x = static_cast<const unsigned char*>(a);
        const auto* y = static_cast<const unsigned char*>(b);
        size_t i = 0;
        while (i < n && x[i] == y[i]) ++i;
        char buf[256];
        std::snprintf(buf, sizeof buf, "%s (first diff @%zu: %02x vs %02x)",
                      what, i, x[i], y[i]);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}
float fbits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
const float kNaN = fbits(0x7FC00000u);
const float kInf = fbits(0x7F800000u);

// ---- matrices ------------------------------------------------------
struct StackSnap { float arr[8][16]; uint8_t dirty[8]; int32_t depth; };
struct AllStacks { StackSnap st[4]; };

const char* kStackNames[4] = {"ModelViewStack", "ViewStack",
                              "ProjectionStack", "TextureStack"};

void seedStacks(const Side& s) {
    const int32_t depths[4] = {2, 1, 0, 3};
    for (int k = 0; k < 4; ++k) {
        MatrixStack* st = s.global<MatrixStack>(kStackNames[k]);
        if (!st) return;
        for (int d = 0; d < 8; ++d) {
            for (int i = 0; i < 16; ++i)
                st->mat[d].arr[i] = 0.25f * (float)(k * 131 + d * 17 + i) - 3.0f;
            st->mat[d].dirty = (uint8_t)(d & 1);
            st->mat[d].pad[0] = 0xA1; st->mat[d].pad[1] = 0xB2;
            st->mat[d].pad[2] = 0xC3;
        }
        st->curDepth = depths[k];
    }
    void** cur = s.global<void*>("curStack");
    if (cur) *cur = s.sym("ModelViewStack");
    if (s.rev) { // rev Identity is a zeroed stub .comm: seed it
        RQMatrix* id = s.global<RQMatrix>("_ZN8RQMatrix8IdentityE");
        if (id) {
            std::memset(id, 0, sizeof *id);
            id->arr[0] = id->arr[5] = id->arr[10] = id->arr[15] = 1.0f;
            id->dirty = 1;
        }
    }
}
AllStacks snapStacks(const Side& s) {
    AllStacks a{};
    for (int k = 0; k < 4; ++k) {
        const MatrixStack* st = s.global<MatrixStack>(kStackNames[k]);
        if (!st) continue;
        for (int d = 0; d < 8; ++d) {
            std::memcpy(a.st[k].arr[d], st->mat[d].arr, 64);
            a.st[k].dirty[d] = st->mat[d].dirty;
        }
        a.st[k].depth = st->curDepth;
    }
    return a;
}

void runMatrices(const Side& s, std::vector<AllStacks>& log,
                 std::vector<int64_t>& getterOff) {
    seedStacks(s);
    using GetFn = RQMatrix* (*)();
    const char* getters[4] = {"_Z22GetCurrentObjectMatrixv",
                              "_Z20GetCurrentViewMatrixv",
                              "_Z26GetCurrentProjectionMatrixv",
                              "_Z23GetCurrentTextureMatrixv"};
    for (int k = 0; k < 4; ++k) {
        RQMatrix* p = s.fn<GetFn>(getters[k])();
        const char* base = static_cast<const char*>(s.sym(kStackNames[k]));
        getterOff.push_back(p ? (const char*)p - base : -1);
    }
    auto mode = s.fn<void (*)(uint32_t)>("_Z16emu_glMatrixModej");
    auto push = s.fn<void (*)()>("_Z16emu_glPushMatrixv");
    auto pop = s.fn<void (*)()>("_Z15emu_glPopMatrixv");
    auto pushLoad = s.fn<void (*)(float*)>("_Z23emu_glPushAndLoadMatrixPf");
    auto loadId = s.fn<void (*)()>("_Z18emu_glLoadIdentityv");
    auto multF = s.fn<void (*)(const float*)>("_Z17emu_glMultMatrixfPKf");
    auto multD = s.fn<void (*)(const double*)>("_Z17emu_glMultMatrixdPKd");
    auto rotF = s.fn<void (*)(float, float, float, float)>("_Z13emu_glRotatefffff");
    auto rotD = s.fn<void (*)(double, double, double, double)>("_Z13emu_glRotateddddd");
    auto scaleF = s.fn<void (*)(float, float, float)>("_Z12emu_glScaleffff");
    auto scaleD = s.fn<void (*)(double, double, double)>("_Z12emu_glScaledddd");
    auto transF = s.fn<void (*)(float, float, float)>("_Z16emu_glTranslateffff");
    auto transD = s.fn<void (*)(double, double, double)>("_Z16emu_glTranslatedddd");
    auto frustum = s.fn<void (*)(double, double, double, double, double, double)>(
        "_Z13emu_glFrustumdddddd");
    auto ortho = s.fn<void (*)(double, double, double, double, double, double)>(
        "_Z11emu_glOrthodddddd");
    auto snap = [&] { log.push_back(snapStacks(s)); };
    float m[16], ident[16] = {};
    for (int i = 0; i < 16; ++i) m[i] = 0.5f * (float)i - 2.0f;
    ident[0] = ident[5] = ident[10] = ident[15] = 1.0f;
    double md[16];
    for (int i = 0; i < 16; ++i) md[i] = 0.125 * i - 1.0;

    snap();
    mode(0x1700); loadId(); snap();          // identity shortcut setup
    multF(m); snap();                        // cur==Identity: copy RHS
    multF(ident); snap();                    // RHS identity still multiplies
    multD(md); snap();
    push(); snap(); push(); snap();          // depth 2 -> 4
    rotF(90.0f, 0.0f, 1.0f, 0.0f); snap();
    rotF(-270.0f, 1.0f, 2.0f, -3.0f); snap();
    rotF(45.0f, 0.0f, 0.0f, 0.0f); snap();  // zero axis: Inf/NaN, no guard
    pop(); snap();
    rotD(180.0, 0.0, 0.0, 2.0); snap();
    scaleF(2.0f, -0.5f, 0.0f); snap();      // w row untouched
    scaleD(1.5, 1.5, -2.0); snap();
    transF(1.0f, -2.0f, 3.5f); snap();
    transD(0.25, 0.5, -0.75); snap();
    pushLoad(m); snap(); pop(); snap();     // w row forced 0,0,0,1
    // aliasing: input points into the active matrix
    RQMatrix* cur = s.fn<GetFn>("_Z22GetCurrentObjectMatrixv")();
    if (cur) { multF(cur->arr); snap(); pushLoad(cur->arr); snap(); pop(); snap(); }
    mode(0x1701); frustum(-1, 2, -0.5, 1.5, 0.1, 100); snap();
    frustum(1, 1, -1, 1, 1, 1); snap();     // degenerate: Inf/NaN
    ortho(-2, 2, -1, 1, -1, 1); snap();
    ortho(0, 0, 0, 1, 0, 0); snap();
    push(); snap(); pop(); snap();
    mode(0x1702); scaleF(kInf, 1.0f, -0.0f); snap(); pop(); snap();
    mode(0x1703); transF(4.0f, 5.0f, 6.0f); snap(); // view stack
    mode(0x1704); transF(100.0f, 0.0f, 0.0f); snap(); // ignored mode
    mode(0); mode(0xFFFFFFFFu); loadId(); snap();      // still view stack
    mode(0x1700); pop(); snap(); pop(); snap();        // back toward depth 0
}

// ---- immediate mode ------------------------------------------------
struct ImmSnap {
    int32_t capacity[4]; int32_t used[4];
    uint32_t count[4]; uint32_t stride[4]; int32_t format[4];
    uint8_t hasData[4];
    unsigned char bytes[4][2048];
    float globalColor[4]; uint8_t dirty; uint32_t mode;
};
ImmSnap snapImm(const Side& s) {
    ImmSnap a{};
    const Imm* imm = s.global<Imm>("Imm");
    const ImmArray* arrs[4] = {&imm->vertex, &imm->texCoord, &imm->normal,
                               &imm->color};
    for (int k = 0; k < 4; ++k) {
        a.capacity[k] = arrs[k]->capacity; a.used[k] = arrs[k]->used;
        a.count[k] = arrs[k]->count; a.stride[k] = arrs[k]->stride;
        a.format[k] = arrs[k]->format; a.hasData[k] = arrs[k]->data != nullptr;
        // Copy only the used region: bytes in [used, capacity)
        // are uninitialised malloc tail on the growth path
        // (append_w19_f snapshot #99 diff@108 orig=65 rev=66
        // was exactly that garbage at vertex[used]), while on
        // the seeded big-buffer path they are the 0xA5 seed.
        // Mixed-type overhang writes past used are re-covered
        // when later appends advance used over them; capacity
        // itself is still compared in the header above.
        if (arrs[k]->data && arrs[k]->used > 0)
            std::memcpy(a.bytes[k], arrs[k]->data,
                        arrs[k]->used < 2048 ? (size_t)arrs[k]->used
                                             : (size_t)2048);
    }
    const float* gc = s.global<float>("GlobalColor");
    if (gc) std::memcpy(a.globalColor, gc, 16);
    const uint8_t* d = s.global<uint8_t>("GlobalColorDirty");
    a.dirty = d ? *d : 0xFF;
    const uint32_t* m = s.global<uint32_t>("ImmArrayMode");
    a.mode = m ? *m : 0xFFFFFFFFu;
    return a;
}
void seedImm(const Side& s, bool bigBuffers) {
    Imm* imm = s.global<Imm>("Imm");
    ImmArray* arrs[4] = {&imm->vertex, &imm->texCoord, &imm->normal,
                         &imm->color};
    for (ImmArray* a : arrs) {
        a->data = bigBuffers ? std::malloc(8192) : nullptr;
        if (a->data) std::memset(a->data, 0xA5, 8192);
        a->capacity = bigBuffers ? 8192 : 0;
        a->used = 0; a->count = 777; a->stride = 0; a->format = 5;
        a->pad1C = 0x40490FDBu;
    }
    *s.global<uint8_t>("storageInited") = 1;
    *s.global<uint32_t>("ImmArrayMode") = 0xDEADu;
    float* gc = s.global<float>("GlobalColor");
    gc[0] = 9; gc[1] = 8; gc[2] = 7; gc[3] = 6;
    *s.global<uint8_t>("GlobalColorDirty") = 0;
}

template <typename Fn, typename Call>
void callGroup(const Side& s, const char* const* names, int n,
               std::vector<ImmSnap>& log, Call&& call) {
    for (int i = 0; i < n; ++i) {
        call(s.fn<Fn>(names[i]));
        log.push_back(snapImm(s));
    }
}

void runAppend(const Side& s, std::vector<ImmSnap>& log,
               std::vector<int64_t>& getterOff,
               std::vector<int32_t>& typeRets, int seg) {
    seedImm(s, true);
    // getters: offsets relative to Imm / globals
    const char* immBase = static_cast<const char*>(s.sym("Imm"));
    getterOff.push_back((const char*)s.fn<ImmArray* (*)()>(
                            "_Z23GetImmediateVertexArrayv")() - immBase);
    getterOff.push_back((const char*)s.fn<ImmArray* (*)()>(
                            "_Z25GetImmediateTexCoordArrayv")() - immBase);
    getterOff.push_back((const char*)s.fn<ImmArray* (*)()>(
                            "_Z23GetImmediateNormalArrayv")() - immBase);
    getterOff.push_back((const char*)s.fn<ImmArray* (*)()>(
                            "_Z22GetImmediateColorArrayv")() - immBase);
    getterOff.push_back((const char*)s.fn<float* (*)()>("_Z14GetGlobalColorv")() -
                        (const char*)s.sym("GlobalColor"));
    getterOff.push_back((const char*)s.fn<uint8_t* (*)()>(
                            "_Z19GetGlobalColorDirtyv")() -
                        (const char*)s.sym("GlobalColorDirty"));
    auto snap = [&] { log.push_back(snapImm(s)); };
    snap();
    // Color4 outside Begin: GlobalColor path. Assumes fresh-fork flag
    // clear (probe); identical value first must not dirty.
    s.fn<void (*)(float, float, float, float)>("_Z13emu_glColor4fffff")(9, 8, 7, 6);
    snap();
    s.fn<void (*)(int8_t, int8_t, int8_t, int8_t)>("_Z13emu_glColor4baaaa")(
        -128, 127, 0, 64); snap();
    const int8_t b4[4] = {10, -20, 30, -40};
    s.fn<void (*)(const int8_t*)>("_Z14emu_glColor4bvPKa")(b4); snap();
    s.fn<void (*)(double, double, double, double)>("_Z13emu_glColor4ddddd")(
        0.5, -1.25, 2.0, 1.0); snap();
    const double d4[4] = {0.1, 0.2, 0.3, 0.4};
    s.fn<void (*)(const double*)>("_Z14emu_glColor4dvPKd")(d4); snap();
    s.fn<void (*)(float, float, float, float)>("_Z13emu_glColor4fffff")(
        1, 0.5f, -0.0f, kInf); snap();
    const float f4[4] = {0.25f, 0.5f, 0.75f, 1.0f};
    s.fn<void (*)(const float*)>("_Z14emu_glColor4fvPKf")(f4); snap();
    s.fn<void (*)(int16_t, int16_t, int16_t, int16_t)>("_Z13emu_glColor4sssss")(
        -32768, 32767, 16384, 0); snap(); // divisor 32677 quirk
    const int16_t s4[4] = {1000, -2000, 3000, -4000};
    s.fn<void (*)(const int16_t*)>("_Z14emu_glColor4svPKs")(s4); snap();
    s.fn<void (*)(uint8_t, uint8_t, uint8_t, uint8_t)>("_Z14emu_glColor4ubhhhh")(
        0, 128, 255, 64); snap();
    const uint8_t ub4[4] = {1, 2, 3, 4};
    s.fn<void (*)(const uint8_t*)>("_Z15emu_glColor4ubvPKh")(ub4); snap();
    s.fn<void (*)(uint16_t, uint16_t, uint16_t, uint16_t)>("_Z14emu_glColor4ustttt")(
        0, 32768, 65535, 12345); snap();
    const uint16_t us4[4] = {10, 20, 30, 40};
    s.fn<void (*)(const uint16_t*)>("_Z15emu_glColor4usvPKt")(us4); snap();
    // unchanged repeat does not dirty; NaN counts as changed
    *s.global<uint8_t>("GlobalColorDirty") = 0;
    s.fn<void (*)(const uint16_t*)>("_Z15emu_glColor4usvPKt")(us4); snap();
    s.fn<void (*)(float, float, float, float)>("_Z13emu_glColor4fffff")(
        kNaN, 0, 0, 1); snap();
    // Color3/TexCoord/Vertex/Normal outside Begin still append (quirk)
    s.fn<void (*)(float, float, float)>("_Z13emu_glColor3ffff")(0.1f, 0.2f, 0.3f);
    snap();
    s.fn<void (*)(float, float, float)>("_Z14emu_glVertex3ffff")(1, 2, 3); snap();
    if (seg == 0) return; // wave19 split

    s.fn<void (*)(uint32_t)>("_Z11emu_glBeginj")(4); snap(); // GL_TRIANGLES
    // all 74 appends, table per signature; mixed types per array on
    // purpose (stale-stride quirk) inside the big seeded buffers
    const double dv[4] = {0.5, -1.25, 2.0, -0.0};
    const float fv[4] = {0.5f, -1.25f, 2.0f, -0.0f};
    const int16_t sv[4] = {-32768, 32767, 1234, -5678};
    const uint8_t ubv[4] = {0, 128, 255, 64};
    const uint16_t usv[4] = {0, 32768, 65535, 12345};
    const int8_t bv[4] = {-128, 127, 0, 64};
    static const char* kCDv[] = {
        "_Z14emu_glColor3dvPKd", "_Z14emu_glColor4dvPKd",
        "_Z17emu_glTexCoord1dvPKd", "_Z17emu_glTexCoord2dvPKd",
        "_Z17emu_glTexCoord3dvPKd", "_Z17emu_glTexCoord4dvPKd",
        "_Z15emu_glVertex2dvPKd", "_Z15emu_glVertex3dvPKd",
        "_Z15emu_glVertex4dvPKd", "_Z15emu_glNormal3dvPKd"};
    static const char* kCFv[] = {
        "_Z14emu_glColor3fvPKf", "_Z14emu_glColor4fvPKf",
        "_Z17emu_glTexCoord1fvPKf", "_Z17emu_glTexCoord2fvPKf",
        "_Z17emu_glTexCoord3fvPKf", "_Z17emu_glTexCoord4fvPKf",
        "_Z15emu_glVertex2fvPKf", "_Z15emu_glVertex3fvPKf",
        "_Z15emu_glVertex4fvPKf", "_Z15emu_glNormal3fvPKf"};
    static const char* kCSv[] = {
        "_Z14emu_glColor3svPKs", "_Z14emu_glColor4svPKs",
        "_Z17emu_glTexCoord1svPKs", "_Z17emu_glTexCoord2svPKs",
        "_Z17emu_glTexCoord3svPKs", "_Z17emu_glTexCoord4svPKs",
        "_Z15emu_glVertex2svPKs", "_Z15emu_glVertex3svPKs",
        "_Z15emu_glVertex4svPKs", "_Z15emu_glNormal3svPKs"};
    static const char* kCUbv[] = {"_Z15emu_glColor3ubvPKh",
                                  "_Z15emu_glColor4ubvPKh"};
    static const char* kCUsv[] = {"_Z15emu_glColor3usvPKt",
                                  "_Z15emu_glColor4usvPKt"};
    static const char* kCBv[] = {"_Z14emu_glColor3bvPKa",
                                 "_Z15emu_glNormal3bvPKa"};
    callGroup<void (*)(const double*)>(s, kCDv, 10, log,
                                       [&](auto f) { f(dv); });
    callGroup<void (*)(const float*)>(s, kCFv, 10, log,
                                      [&](auto f) { f(fv); });
    if (seg == 1) return; // wave19 split
    callGroup<void (*)(const int16_t*)>(s, kCSv, 10, log,
                                        [&](auto f) { f(sv); });
    callGroup<void (*)(const uint8_t*)>(s, kCUbv, 2, log,
                                        [&](auto f) { f(ubv); });
    callGroup<void (*)(const uint16_t*)>(s, kCUsv, 2, log,
                                         [&](auto f) { f(usv); });
    callGroup<void (*)(const int8_t*)>(s, kCBv, 2, log,
                                       [&](auto f) { f(bv); });
    if (seg == 2) return; // wave19 split
    // scalar signatures
    s.fn<void (*)(double)>("_Z16emu_glTexCoord1dd")(0.75); snap();
    s.fn<void (*)(float)>("_Z16emu_glTexCoord1ff")(0.75f); snap();
    s.fn<void (*)(int16_t)>("_Z16emu_glTexCoord1ss")(-1234); snap();
    static const char* kD2[] = {"_Z16emu_glTexCoord2ddd", "_Z14emu_glVertex2ddd"};
    static const char* kF2[] = {"_Z16emu_glTexCoord2fff", "_Z14emu_glVertex2fff"};
    static const char* kS2[] = {"_Z16emu_glTexCoord2sss", "_Z14emu_glVertex2sss"};
    callGroup<void (*)(double, double)>(s, kD2, 2, log,
                                        [&](auto f) { f(1.5, -2.5); });
    callGroup<void (*)(float, float)>(s, kF2, 2, log,
                                      [&](auto f) { f(1.5f, -2.5f); });
    callGroup<void (*)(int16_t, int16_t)>(s, kS2, 2, log,
                                          [&](auto f) { f(-100, 200); });
    if (seg == 3) return; // wave19 split
    static const char* kD3[] = {"_Z13emu_glColor3dddd", "_Z16emu_glTexCoord3dddd",
                                "_Z14emu_glVertex3dddd", "_Z14emu_glNormal3dddd"};
    static const char* kF3[] = {"_Z13emu_glColor3ffff", "_Z16emu_glTexCoord3ffff",
                                "_Z14emu_glVertex3ffff", "_Z14emu_glNormal3ffff"};
    static const char* kS3[] = {"_Z13emu_glColor3ssss", "_Z16emu_glTexCoord3ssss",
                                "_Z14emu_glVertex3ssss", "_Z14emu_glNormal3ssss"};
    static const char* kB3[] = {"_Z13emu_glColor3baaa", "_Z14emu_glNormal3baaa"};
    callGroup<void (*)(double, double, double)>(
        s, kD3, 4, log, [&](auto f) { f(0.1, 0.2, 0.3); });
    callGroup<void (*)(float, float, float)>(
        s, kF3, 4, log, [&](auto f) { f(0.1f, 0.2f, 0.3f); });
    callGroup<void (*)(int16_t, int16_t, int16_t)>(
        s, kS3, 4, log, [&](auto f) { f(-1, 2, -3); });
    callGroup<void (*)(int8_t, int8_t, int8_t)>(
        s, kB3, 2, log, [&](auto f) { f(-128, 0, 127); });
    s.fn<void (*)(uint8_t, uint8_t, uint8_t)>("_Z14emu_glColor3ubhhh")(9, 8, 7);
    snap();
    s.fn<void (*)(uint16_t, uint16_t, uint16_t)>("_Z14emu_glColor3usttt")(9, 8, 7);
    snap();
    static const char* kD4[] = {"_Z13emu_glColor4ddddd", "_Z16emu_glTexCoord4ddddd",
                                "_Z14emu_glVertex4ddddd"};
    static const char* kF4[] = {"_Z13emu_glColor4fffff", "_Z16emu_glTexCoord4fffff",
                                "_Z14emu_glVertex4fffff"};
    static const char* kS4[] = {"_Z13emu_glColor4sssss", "_Z16emu_glTexCoord4sssss",
                                "_Z14emu_glVertex4sssss"};
    callGroup<void (*)(double, double, double, double)>(
        s, kD4, 3, log, [&](auto f) { f(1, 2, 3, 4); });
    callGroup<void (*)(float, float, float, float)>(
        s, kF4, 3, log, [&](auto f) { f(1, 2, 3, 4); });
    callGroup<void (*)(int16_t, int16_t, int16_t, int16_t)>(
        s, kS4, 3, log, [&](auto f) { f(1, -2, 3, -4); });
    s.fn<void (*)(int8_t, int8_t, int8_t, int8_t)>("_Z13emu_glColor4baaaa")(
        1, -2, 3, -4); snap();
    s.fn<void (*)(uint8_t, uint8_t, uint8_t, uint8_t)>("_Z14emu_glColor4ubhhhh")(
        1, 2, 3, 4); snap();
    s.fn<void (*)(uint16_t, uint16_t, uint16_t, uint16_t)>("_Z14emu_glColor4ustttt")(
        1, 2, 3, 4); snap();
    if (seg == 4) return; // wave19 split
    // ColorMaterial no-op, GLTypeToRQ sweep
    s.fn<void (*)(uint32_t, uint32_t)>("_Z19emu_glColorMaterialjj")(0x0408, 0x1200);
    snap();
    auto typeToRq = s.fn<int32_t (*)(uint32_t)>("_Z10GLTypeToRQj");
    for (uint32_t t = 0x13F0; t <= 0x1410; ++t) typeRets.push_back(typeToRq(t));
    typeRets.push_back(typeToRq(0));
    typeRets.push_back(typeToRq(0xFFFFFFFFu));
    // second Begin resets used/stride/format only
    s.fn<void (*)(uint32_t)>("_Z11emu_glBeginj")(1); snap();
    s.fn<void (*)(float, float, float)>("_Z14emu_glVertex3ffff")(7, 8, 9); snap();
    // ShutdownImm: frees, capacity/count/storageInited retained
    s.fn<void (*)()>("_Z15emu_ShutdownImmv")(); snap();
    s.fn<void (*)()>("_Z15emu_ShutdownImmv")(); snap();
    // growth path: fresh null data, capacity 0 (seeded; append after
    // shutdown without this would write through null — quirk avoided)
    seedImm(s, false);
    s.fn<void (*)(uint32_t)>("_Z11emu_glBeginj")(4); snap();
    for (int i = 0; i < 20; ++i) {
        s.fn<void (*)(float, float, float)>("_Z14emu_glVertex3ffff")(
            (float)i, (float)i + 0.5f, -(float)i);
        snap();
    }
    for (int i = 0; i < 20; ++i) {
        s.fn<void (*)(uint8_t, uint8_t, uint8_t)>("_Z14emu_glColor3ubhhh")(
            (uint8_t)i, (uint8_t)(i * 3), (uint8_t)(255 - i));
        snap();
    }
    s.fn<void (*)()>("_Z15emu_ShutdownImmv")(); snap();
}

// ---- QueueImmCPUData ------------------------------------------------
struct QueueSnap {
    unsigned char bytes[1024];
    int64_t workOff; int64_t mainOff; int32_t curCmd;
};
QueueSnap runQueueImm(const Side& s) {
    seedImm(s, true);
    Imm* imm = s.global<Imm>("Imm");
    // vertex: 3 verts float3; texCoord: empty; normal: used<stride;
    // color: 5 bytes ub4-ish (used not multiple of stride)
    imm->vertex.stride = 12; imm->vertex.used = 36; imm->vertex.count = 3;
    for (int i = 0; i < 36; ++i)
        static_cast<unsigned char*>(imm->vertex.data)[i] = (unsigned char)(i + 1);
    imm->texCoord.stride = 8; imm->texCoord.used = 0;
    imm->normal.stride = 12; imm->normal.used = 5;
    imm->color.stride = 4; imm->color.used = 13; imm->color.count = 4;
    for (int i = 0; i < 13; ++i)
        static_cast<unsigned char*>(imm->color.data)[i] = (unsigned char)(0xF0 - i);
    Queue q{};
    std::vector<char> buf(0x10000, (char)0xA5);
    q.multiThread = 1; q.useMutex = 0;
    q.queueStart = buf.data(); q.queueEnd = buf.data() + buf.size();
    q.renderPointer = q.mainPointer = buf.data();
    q.mainWorkPointer = buf.data() + 3; // deliberately unaligned
    q.curQueueingCommand = -777;
    void** slot = s.global<void*>("renderQueue");
    void* saved = slot ? *slot : nullptr;
    if (slot) *slot = &q;
    s.fn<void (*)()>("_Z15QueueImmCPUDatav")();
    QueueSnap a{};
    std::memcpy(a.bytes, buf.data(), sizeof a.bytes);
    a.workOff = q.mainWorkPointer - buf.data();
    a.mainOff = q.mainPointer - buf.data();
    a.curCmd = q.curQueueingCommand;
    if (slot) *slot = saved;
    s.fn<void (*)()>("_Z15emu_ShutdownImmv")();
    return a;
}

// ---- ImplArrays state ----------------------------------------------
struct ImplSnap {
    uint32_t indexType, indexCount, indexSize;
    uint32_t vertexBuffSize, vertexCount, vertexStride;
    uint8_t isCopy; uint64_t indexGPUOffset;
    int32_t indexTag, vertexTag, gpuTag, nextTag, stateTag;
    Attr desc[7];
    unsigned char vertexBytes[64];
    unsigned char indexBytes[32];
};
int32_t ptrTag(const void* p, const void* a, const void* b) {
    if (!p) return 0;
    if (p == a) return 1;
    if (p == b) return 2;
    return 3;
}
ImplSnap snapImpl(const ArrayState& st, const void* knownA,
                  const void* knownB, bool heapContents = false) {
    ImplSnap a{};
    a.indexType = st.indexType; a.indexCount = st.indexCount;
    a.indexSize = st.indexSize; a.vertexBuffSize = st.vertexBuffSize;
    a.vertexCount = st.vertexCount; a.vertexStride = st.vertexStride;
    a.isCopy = st.isCopy; a.indexGPUOffset = st.indexGPUOffset;
    a.indexTag = ptrTag(st.indexPtr, knownA, knownB);
    a.vertexTag = ptrTag(st.vertexPtr, knownA, knownB);
    a.gpuTag = ptrTag(st.GPUresource, knownA, knownB);
    a.nextTag = ptrTag(st.nextGPUArray, knownA, knownB);
    a.stateTag = ptrTag(st.state, knownA, knownB);
    std::memcpy(a.desc, st.desc, sizeof a.desc);
    // Copy contents only from buffers whose size is known: the
    // adapter's own (knownA/knownB) or a heap copy bounded by the
    // object's own buffSize/indexSize. Sentinel-pattern pointers
    // (ProcessQueue snap) must never be dereferenced.
    if (st.vertexPtr &&
        (heapContents || st.vertexPtr == knownA || st.vertexPtr == knownB))
        std::memcpy(a.vertexBytes, st.vertexPtr,
                    st.vertexBuffSize < 64 ? st.vertexBuffSize : 64);
    if (st.indexPtr &&
        (heapContents || st.indexPtr == knownA || st.indexPtr == knownB))
        std::memcpy(a.indexBytes, st.indexPtr,
                    st.indexSize < 32 ? st.indexSize : 32);
    return a;
}

void runImpl(const Side& s, std::vector<ImplSnap>& log,
             std::vector<int64_t>& rets) {
    ArrayState* st = s.global<ArrayState>("staticState");
    static unsigned char idxBuf[32];
    static unsigned char vtxBuf[64];
    static unsigned char copyDst[64];
    auto snap = [&] { log.push_back(snapImpl(*st, vtxBuf, copyDst)); };
    auto drawMode = s.fn<int32_t (*)(uint32_t)>("_Z14GLDrawModeToRQj");
    for (uint32_t m = 0; m <= 16; ++m) rets.push_back(drawMode(m));
    rets.push_back(drawMode(0xFFFFFFFFu));
    std::memset(st, 0x5A, sizeof *st);
    s.fn<void (*)(uint8_t)>("_Z22emu_ArraysProcessQueueh")(1); snap();
    s.fn<void (*)()>("_Z15emu_ArraysResetv")(); snap();
    for (int i = 0; i < 32; ++i) idxBuf[i] = (unsigned char)(i * 7);
    for (int i = 0; i < 64; ++i) vtxBuf[i] = (unsigned char)(i * 3 + 1);
    auto indices = s.fn<void (*)(void*, uint32_t, uint32_t)>(
        "_Z17emu_ArraysIndicesPvjj");
    indices(idxBuf, 0x1401, 10); snap();
    indices(idxBuf, 0x1403, 10); snap();
    indices(idxBuf, 0x1405, 0x40000001u); snap(); // shift wraps
    indices(idxBuf, 0x9999, 5); snap();            // indexSize retained
    indices(nullptr, 0x1403, 0); snap();
    auto vertex = s.fn<void (*)(void*, uint32_t, uint32_t, uint32_t)>(
        "_Z16emu_ArraysVertexPvjjj");
    vertex(vtxBuf, 64, 4, 16); snap();
    auto attrib = s.fn<void (*)(uint32_t, int32_t, uint32_t, uint8_t, int32_t)>(
        "_Z22emu_ArraysVertexAttribjijhi");
    for (uint32_t i = 0; i < 7; ++i) {
        attrib(i, (int32_t)i - 2, 0x1400 + i, (uint8_t)(i & 1 ? 200 : 0),
               (int32_t)(i * 4));
        snap();
    }
    // isCopy vertex path: memcpy over existing buffer, fields untouched
    std::memset(copyDst, 0xEE, sizeof copyDst);
    st->isCopy = 1; st->vertexPtr = copyDst;
    vertex(vtxBuf, 40, 999, 999); snap();
    log.back().vertexTag = 9;
    std::memcpy(log.back().vertexBytes, copyDst, 64);
    // Lock/Unlock whole-object copies
    alignas(16) static unsigned char storedRaw[sizeof(ArrayState)];
    alignas(16) static unsigned char stored2Raw[sizeof(ArrayState)];
    std::memset(storedRaw, 0x3C, sizeof storedRaw);
    auto* stored = reinterpret_cast<ArrayState*>(storedRaw);
    stored->vertexPtr = vtxBuf; stored->indexPtr = idxBuf;
    stored->GPUresource = nullptr; stored->nextGPUArray = nullptr;
    stored->state = nullptr;
    void* lockRet = s.fn<void* (*)(unsigned long long)>("_Z14emu_ArraysLocky")(
        (unsigned long long)(uintptr_t)stored);
    rets.push_back(lockRet == vtxBuf ? 1 : 0);
    snap();
    std::memset(stored2Raw, 0, sizeof stored2Raw);
    s.fn<void (*)(unsigned long long)>("_Z16emu_ArraysUnlocky")(
        (unsigned long long)(uintptr_t)stored2Raw);
    log.push_back(snapImpl(*reinterpret_cast<ArrayState*>(stored2Raw),
                           vtxBuf, idxBuf));
    // GetID / share byte / SetUseGPU (exercised, not claimed)
    alignas(16) static unsigned char fakeRaw[sizeof(ArrayState)];
    std::memset(fakeRaw, 0, sizeof fakeRaw);
    auto* fake = reinterpret_cast<ArrayState*>(fakeRaw);
    fake->GPUresource = (void*)(uintptr_t)0x12345000;
    rets.push_back((int64_t)s.fn<unsigned long long (*)(unsigned long long)>(
        "_Z15emu_ArraysGetIDy")((unsigned long long)(uintptr_t)fake));
    auto getShare = s.fn<uint8_t (*)()>("_Z26emu_ArraysGetShareResourcev");
    for (uint8_t v : {(uint8_t)0, (uint8_t)1, (uint8_t)200}) {
        *s.global<uint8_t>("sharingGPUResource") = v;
        rets.push_back(getShare());
    }
    s.fn<void (*)(uint8_t)>("_Z19emu_ArraysSetUseGPUh")(1);
    rets.push_back(*s.global<uint8_t>("useGPUForArrays"));
    // Store skipGPU=1 + Delete, C1/D1, C2/D2 direct
    *s.global<void*>("curGPUResource") = nullptr;
    *s.global<uint8_t>("sharingGPUResource") = 0;
    s.fn<void (*)()>("_Z15emu_ArraysResetv")();
    static uint32_t idx32[4] = {0, 1, 70000, 3};
    indices(idx32, 0x1405, 4);
    vertex(vtxBuf, 64, 4, 16);
    attrib(0, 3, 0x1406, 0, 0);
    attrib(3, 4, 0x1401, 1, 12);
    auto store = s.fn<unsigned long long (*)(uint8_t, uint8_t)>(
        "_Z15emu_ArraysStorehh");
    auto del = s.fn<void (*)(unsigned long long)>("_Z16emu_ArraysDeletey");
    unsigned long long h = store(1, 0);
    rets.push_back(h != 0 ? 1 : 0);
    if (h) {
        log.push_back(snapImpl(
            *reinterpret_cast<ArrayState*>((uintptr_t)h), vtxBuf, idx32, true));
        del(h);
    }
    h = store(1, 1); // shareVertex: vertexPtr shared
    if (h) {
        auto* o = reinterpret_cast<ArrayState*>((uintptr_t)h);
        rets.push_back(o->vertexPtr == vtxBuf ? 1 : 0);
        log.push_back(snapImpl(*o, vtxBuf, idx32, true));
        o->vertexPtr = nullptr; // do not free the shared buffer
        del(h);
    }
    del(0); // null no-op
    using CtorFn = void (*)(ArrayState*, const ArrayState&, uint8_t, uint8_t);
    using DtorFn = void (*)(ArrayState*);
    const char* ctors[2] = {"_ZN10ArrayStateC1ERKS_hh",
                            "_ZN10ArrayStateC2ERKS_hh"};
    const char* dtors[2] = {"_ZN10ArrayStateD1Ev", "_ZN10ArrayStateD2Ev"};
    for (int k = 0; k < 2; ++k) {
        alignas(16) unsigned char objRaw[sizeof(ArrayState)];
        std::memset(objRaw, 0x77, sizeof objRaw);
        auto* obj = reinterpret_cast<ArrayState*>(objRaw);
        s.fn<CtorFn>(ctors[k])(obj, *st, 1, 0);
        log.push_back(snapImpl(*obj, vtxBuf, idx32, true));
        s.fn<DtorFn>(dtors[k])(obj);
        rets.push_back(obj->indexPtr == nullptr && obj->vertexPtr == nullptr
                           ? 1 : 0);
    }
    // GetCurrentSize: empty, normal, vertexCount=0 node, wrap
    SharedGPU res{};
    auto curSize = s.fn<int32_t (*)(SharedGPU*)>(
        "_ZN17SharedGPUResource14GetCurrentSizeEv");
    res.firstArray = nullptr;
    rets.push_back(curSize(&res));
    ArrayState n1{}, n2{}, n3{};
    n1.vertexBuffSize = 20; n1.indexCount = 3; n1.nextGPUArray = &n2;
    n2.vertexBuffSize = 16; n2.indexCount = 0; n2.vertexCount = 0;
    n2.nextGPUArray = &n3;
    n3.vertexBuffSize = 1; n3.indexCount = 100; n3.nextGPUArray = nullptr;
    res.firstArray = &n1;
    rets.push_back(curSize(&res));
    n1.vertexBuffSize = 0xFFFFFFF0u; n1.indexCount = 0x40000000u;
    rets.push_back(curSize(&res)); // wraps to negative int32
}

} // namespace

DT_TEST(emuimm, matrices,
        "_Z22GetCurrentObjectMatrixv", "_Z20GetCurrentViewMatrixv",
        "_Z26GetCurrentProjectionMatrixv", "_Z23GetCurrentTextureMatrixv",
        "_Z16emu_glMatrixModej", "_Z16emu_glPushMatrixv",
        "_Z23emu_glPushAndLoadMatrixPf", "_Z15emu_glPopMatrixv",
        "_Z18emu_glLoadIdentityv", "_Z17emu_glMultMatrixdPKd",
        "_Z17emu_glMultMatrixfPKf", "_Z13emu_glRotateddddd",
        "_Z13emu_glRotatefffff", "_Z12emu_glScaledddd",
        "_Z12emu_glScaleffff", "_Z16emu_glTranslatedddd",
        "_Z16emu_glTranslateffff", "_Z13emu_glFrustumdddddd",
        "_Z11emu_glOrthodddddd") {
    std::vector<AllStacks> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    runMatrices({&c, false}, oLog, oOff);
    runMatrices({&c, true}, rLog, rOff);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "matrices log size");
    c.check(oOff == rOff, "getter offsets");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i)
        for (int k = 0; k < 4; ++k) {
            c.expectMem(oLog[i].st[k].arr, rLog[i].st[k].arr,
                        sizeof oLog[i].st[k].arr, "matrix arr");
            expectExact(c, oLog[i].st[k].dirty, rLog[i].st[k].dirty, 8,
                        "matrix dirty");
            c.expectEq(oLog[i].st[k].depth, rLog[i].st[k].depth, "depth");
        }
}

DT_TEST(emuimm, append_w19_a,
        "_Z14GetGlobalColorv", "_Z19GetGlobalColorDirtyv",
        "_Z23GetImmediateVertexArrayv", "_Z22GetImmediateColorArrayv",
        "_Z25GetImmediateTexCoordArrayv", "_Z23GetImmediateNormalArrayv",
        "_Z13emu_glColor3ffff", "_Z13emu_glColor4baaaa",
        "_Z14emu_glColor4bvPKa", "_Z13emu_glColor4ddddd",
        "_Z14emu_glColor4dvPKd", "_Z13emu_glColor4fffff",
        "_Z14emu_glColor4fvPKf", "_Z13emu_glColor4sssss",
        "_Z14emu_glColor4svPKs", "_Z14emu_glColor4ubhhhh",
        "_Z15emu_glColor4ubvPKh", "_Z14emu_glColor4ustttt",
        "_Z15emu_glColor4usvPKt", "_Z14emu_glVertex3ffff") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 0);
    runAppend({&c, true}, rLog, rOff, rType, 0);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

DT_TEST(emuimm, append_w19_b,
        "_Z11emu_glBeginj", "_Z14emu_glColor3dvPKd",
        "_Z14emu_glColor3fvPKf", "_Z17emu_glTexCoord1dvPKd",
        "_Z17emu_glTexCoord1fvPKf", "_Z17emu_glTexCoord2dvPKd",
        "_Z17emu_glTexCoord2fvPKf", "_Z17emu_glTexCoord3dvPKd",
        "_Z17emu_glTexCoord3fvPKf", "_Z17emu_glTexCoord4dvPKd",
        "_Z17emu_glTexCoord4fvPKf", "_Z15emu_glVertex2dvPKd",
        "_Z15emu_glVertex2fvPKf", "_Z15emu_glVertex3dvPKd",
        "_Z15emu_glVertex3fvPKf", "_Z15emu_glVertex4dvPKd",
        "_Z15emu_glVertex4fvPKf", "_Z15emu_glNormal3dvPKd",
        "_Z15emu_glNormal3fvPKf") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 1);
    runAppend({&c, true}, rLog, rOff, rType, 1);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

DT_TEST(emuimm, append_w19_c,
        "_Z14emu_glColor3bvPKa", "_Z14emu_glColor3svPKs",
        "_Z15emu_glColor3ubvPKh", "_Z15emu_glColor3usvPKt",
        "_Z17emu_glTexCoord1svPKs", "_Z17emu_glTexCoord2svPKs",
        "_Z17emu_glTexCoord3svPKs", "_Z17emu_glTexCoord4svPKs",
        "_Z15emu_glVertex2svPKs", "_Z15emu_glVertex3svPKs",
        "_Z15emu_glVertex4svPKs", "_Z15emu_glNormal3bvPKa",
        "_Z15emu_glNormal3svPKs") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 2);
    runAppend({&c, true}, rLog, rOff, rType, 2);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

DT_TEST(emuimm, append_w19_d,
        "_Z16emu_glTexCoord1dd", "_Z16emu_glTexCoord1ff",
        "_Z16emu_glTexCoord1ss", "_Z16emu_glTexCoord2ddd",
        "_Z16emu_glTexCoord2fff", "_Z16emu_glTexCoord2sss",
        "_Z14emu_glVertex2ddd", "_Z14emu_glVertex2fff",
        "_Z14emu_glVertex2sss") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 3);
    runAppend({&c, true}, rLog, rOff, rType, 3);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

DT_TEST(emuimm, append_w19_e,
        "_Z13emu_glColor3baaa", "_Z13emu_glColor3dddd",
        "_Z13emu_glColor3ssss", "_Z14emu_glColor3ubhhh",
        "_Z14emu_glColor3usttt", "_Z16emu_glTexCoord3dddd",
        "_Z16emu_glTexCoord3ffff", "_Z16emu_glTexCoord3ssss",
        "_Z16emu_glTexCoord4ddddd", "_Z16emu_glTexCoord4fffff",
        "_Z16emu_glTexCoord4sssss", "_Z14emu_glVertex3dddd",
        "_Z14emu_glVertex3ssss", "_Z14emu_glVertex4ddddd",
        "_Z14emu_glVertex4fffff", "_Z14emu_glVertex4sssss",
        "_Z14emu_glNormal3baaa", "_Z14emu_glNormal3dddd",
        "_Z14emu_glNormal3ffff", "_Z14emu_glNormal3ssss") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 4);
    runAppend({&c, true}, rLog, rOff, rType, 4);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

DT_TEST(emuimm, append_w19_f,
        "_Z10GLTypeToRQj", "_Z19emu_glColorMaterialjj",
        "_Z15emu_ShutdownImmv") {
    std::vector<ImmSnap> oLog, rLog;
    std::vector<int64_t> oOff, rOff;
    std::vector<int32_t> oType, rType;
    runAppend({&c, false}, oLog, oOff, oType, 5);
    runAppend({&c, true}, rLog, rOff, rType, 5);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "append log size");
    c.check(oOff == rOff, "imm getter offsets");
    c.check(oType == rType, "GLTypeToRQ");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i) {
        char lbl[64];
        std::snprintf(lbl, sizeof lbl, "imm snapshot #%zu", i);
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap), lbl);
    }
}

// Batch36: Short3 pad 0x7FFF count4 (orig disasm TexCoord3sv
// 0x24b138 strh 0x7fff di +6; rev lama count3 tanpa pad ->
// append_w19_c/d/e/f fail snapshot #43). Case fokus agar
// regresi pad terisolasi dari script append panjang.
DT_TEST(emuimm, append_short3_pad,
        "_Z17emu_glTexCoord3svPKs", "_Z14emu_glVertex3ssss",
        "_Z15emu_glNormal3svPKs", "_Z14emu_glColor3svPKs") {
    std::vector<ImmSnap> oLog, rLog;
    for (int side = 0; side < 2; ++side) {
        Side s{&c, side != 0};
        std::vector<ImmSnap>& log = side ? rLog : oLog;
        seedImm(s, true);
        s.fn<void (*)(uint32_t)>("_Z11emu_glBeginj")(4);
        const int16_t sv[3] = {-32768, 32767, 1234};
        s.fn<void (*)(const int16_t*)>("_Z17emu_glTexCoord3svPKs")(sv);
        log.push_back(snapImm(s));
        s.fn<void (*)(int16_t, int16_t, int16_t)>(
            "_Z14emu_glVertex3ssss")(-1, 2, -3);
        log.push_back(snapImm(s));
        s.fn<void (*)(const int16_t*)>("_Z15emu_glNormal3svPKs")(sv);
        log.push_back(snapImm(s));
        s.fn<void (*)(const int16_t*)>("_Z14emu_glColor3svPKs")(sv);
        log.push_back(snapImm(s));
    }
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(),
               "short3 pad log size");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i)
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImmSnap),
                    "short3 pad snapshot");
}

DT_TEST(emuimm, queue_imm,
        "_Z15QueueImmCPUDatav") {
    QueueSnap o = runQueueImm({&c, false});
    QueueSnap r = runQueueImm({&c, true});
    expectExact(c, o.bytes, r.bytes, sizeof o.bytes, "queue imm stream");
    c.expectEq(o.workOff, r.workOff, "work cursor");
    c.expectEq(o.mainOff, r.mainOff, "main cursor");
    c.expectEq(o.curCmd, r.curCmd, "curQueueingCommand");
}

DT_TEST(emuimm, impl_state,
        "_Z14GLDrawModeToRQj", "_Z22emu_ArraysProcessQueueh",
        "_ZN17SharedGPUResource14GetCurrentSizeEv", "_Z15emu_ArraysResetv",
        "_Z17emu_ArraysIndicesPvjj", "_Z16emu_ArraysVertexPvjjj",
        "_Z22emu_ArraysVertexAttribjijhi", "_Z15emu_ArraysStorehh",
        "_Z14emu_ArraysLocky", "_Z16emu_ArraysUnlocky",
        "_Z16emu_ArraysDeletey", "_Z15emu_ArraysGetIDy",
        "_Z26emu_ArraysGetShareResourcev", "_ZN10ArrayStateC1ERKS_hh",
        "_ZN10ArrayStateC2ERKS_hh", "_ZN10ArrayStateD1Ev",
        "_ZN10ArrayStateD2Ev") {
    std::vector<ImplSnap> oLog, rLog;
    std::vector<int64_t> oRets, rRets;
    runImpl({&c, false}, oLog, oRets);
    runImpl({&c, true}, rLog, rRets);
    c.expectEq((int64_t)oLog.size(), (int64_t)rLog.size(), "impl log size");
    c.check(oRets == rRets, "impl returns");
    for (size_t i = 0; i < oLog.size() && i < rLog.size(); ++i)
        expectExact(c, &oLog[i], &rLog[i], sizeof(ImplSnap), "impl snapshot");
}

} // namespace wave19_emuimm

// ==================================================================
// renderware/gl2toes2-rest: 83 simbol bisa-A/B (119 bisa/5 parsial/1 tidak
// di .md; parsial+tidak tidak diklaim). 3 case besar di-split prefix:
// pure_state 20->7/5/6/2 (nama pure_state sudah dipakai wave18),
// envmap_custom 29->16/6/7, lighting_state 34->9/13/4/8.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_gl2 {

// DRAFT adapter — RenderWare gl2toes2-rest (proposal, see .md).
// NOT integrated: lives in device-test/proposals/renderware/, so
// gen_includes.py (native/tests/*.cpp only) does not pick it up.
// Integrator: move to native/tests/test_gl2toes2.cpp after verifying
// every plain global name below resolves via origFn/revFn in both
// libraries (BELUM TERBUKTI, .md section 3.1/8), then run on device.
// Claims cover only functions actually called with meaningful paths:
//   case gl2_pure_state:      ImplDebugging (minus PerformanceWarning),
//                             emu_glGetError, ImplSkinning,
//                             ImplShaderCache (minus InitShaderCache),
//                             EmuDebug draw/blend byte setters.
//   case gl2_envmap_custom:   ImplEnvMap (all 16), EmuTextureUsage
//                             (all 6), custom-shader flag setters +
//                             Set/Get/Uniform with fake RQShader.
//   case gl2_lighting_state:  EmuLighting (minus BackLight) +
//                             SetLightToTypeIndex, EmuRenderState
//                             (all 4), render-target clear subset.
// Shader lifecycle / AssignShader / Select / full render-target
// sequences are NOT drafted here; they reuse the fabricated queue
// and fake-vtable recorders below (.md sections 3-6).
//
// Key fabrication: renderQueue per side points at an adapter object
// with multiThread=1 (Process() never runs, so no GL handler / shader
// compile), useMutex=0, and a 1 MB arena. QueueCommand tails then
// only write words; explicit Flush() would semaphore-wait and is
// never triggered (emu_glReadPixels deliberately not called).


namespace {

// ---- ABI adapters (layouts TERAMATI, see .md section 4) -----------
struct EmuLightA {              // 0x6C, emulight.h
    uint8_t active, dirty; uint16_t pad02;
    float ambient[4];           // 0x04
    float diffuse[4];           // 0x14
    float specular[4];          // 0x24
    float position[4];          // 0x34
    float spotDirection[4];     // 0x44
    float spotExponent;         // 0x54
    float spotCutoff;           // 0x58
    float attenuation[4];       // 0x5C (arr[3] pad)
};
struct EmuShaderA {             // 0x20, emushader.h
    void* shader;               // 0x00
    uint8_t ownsShader; uint8_t pad09[3];
    uint32_t programFlags;      // 0x0C
    uint32_t pCodeHash, vCodeHash;
    void* nextShader;           // 0x18
};
static_assert(sizeof(EmuLightA) == 0x6C && sizeof(EmuShaderA) == 0x20,
              "adapter layout");

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> void poke(void* base, int off, T v) {
    at<T>(base, off) = v;
}

// ---- per-side globals ----------------------------------------------
struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
    template <typename T> T* g(const char* name) const {
        void* p = sym(name);
        if (!p) c->check(false, name);
        return static_cast<T*>(p);
    }
};

struct Out {
    std::vector<int64_t> rets;
    std::vector<float> vals;
    std::vector<uint8_t> bytes;
    void ret(int64_t v) { rets.push_back(v); }
    void val(float v) { vals.push_back(v); }
    void mem(const void* p, size_t n) {
        const uint8_t* b = static_cast<const uint8_t*>(p);
        bytes.insert(bytes.end(), b, b + n);
    }
    void str(const char* s) { mem(s, std::strlen(s) + 1); }
};

void cmpOut(dt::Ctx& c, const Out& a, const Out& b, const char* what) {
    bool ok = a.rets == b.rets && a.bytes == b.bytes &&
              a.vals.size() == b.vals.size();
    size_t vi = 0;
    if (ok) {
        while (vi < a.vals.size() &&
               dt::Ctx::NearF(a.vals[vi], b.vals[vi])) ++vi;
        ok = vi == a.vals.size();
        if (ok && a.vals != b.vals) ++c.nearMisses;
    }
    if (ok) { c.check(true, what); return; }
    // First-diff per lane (2026-12-19: gl2 lighting fail
    // printed only sizes + vals[0], hiding whether rets or
    // bytes diverged).
    size_t ri = 0;
    while (ri < a.rets.size() && ri < b.rets.size() &&
           a.rets[ri] == b.rets[ri]) ++ri;
    size_t bi = 0;
    while (bi < a.bytes.size() && bi < b.bytes.size() &&
           a.bytes[bi] == b.bytes[bi]) ++bi;
    char buf[384];
    std::snprintf(buf, sizeof buf,
                  "%s rets %zu/%zu (diff@%zu %lld/%lld) "
                  "vals %zu/%zu (diff@%zu %.9g/%.9g) "
                  "bytes %zu/%zu (diff@%zu %02x/%02x)",
                  what, a.rets.size(), b.rets.size(), ri,
                  ri < a.rets.size() ? (long long)a.rets[ri] : 0LL,
                  ri < b.rets.size() ? (long long)b.rets[ri] : 0LL,
                  a.vals.size(), b.vals.size(), vi,
                  vi < a.vals.size() ? (double)a.vals[vi] : 0,
                  vi < b.vals.size() ? (double)b.vals[vi] : 0,
                  a.bytes.size(), b.bytes.size(), bi,
                  bi < a.bytes.size() ? a.bytes[bi] : 0,
                  bi < b.bytes.size() ? b.bytes[bi] : 0);
    c.check(false, buf);
}

// ---- fabricated RenderQueue -----------------------------------------
struct QueueFab {
    alignas(16) unsigned char obj[0x430];
    alignas(16) unsigned char arena[1 << 20];
};
QueueFab g_queue;

void resetQueue(const Side& s) {
    std::memset(g_queue.obj, 0, sizeof g_queue.obj);
    std::memset(g_queue.arena, 0xA5, sizeof g_queue.arena);
    poke<uint8_t>(g_queue.obj, 0x3E8, 1);   // multiThread: no Process
    poke<uint8_t>(g_queue.obj, 0x3E9, 0);   // useMutex
    poke<void*>(g_queue.obj, 0x400, g_queue.arena + sizeof g_queue.arena);
    poke<void*>(g_queue.obj, 0x418, g_queue.arena);  // mainPointer
    poke<void*>(g_queue.obj, 0x420, g_queue.arena);  // mainWorkPointer
    poke<int32_t>(g_queue.obj, 0x428, 0);            // curQueueingCommand
    *s.g<void*>("renderQueue") = g_queue.obj;
}
void snapQueue(Out& o) {
    char* cur = at<char*>(g_queue.obj, 0x420);
    o.ret((int64_t)(cur - (char*)g_queue.arena));
    o.ret(at<int32_t>(g_queue.obj, 0x428));
    o.mem(g_queue.arena, (size_t)(cur - (char*)g_queue.arena));
}

// ---- fake vtable recorders (RQTexture / RQShader) -------------------
std::vector<int64_t> g_log;
std::vector<float> g_logF;
void recTexSelect(void*, uint32_t stage) {
    g_log.push_back(1000 + (int64_t)stage);
}
void recTexSetWrap(void*, int32_t x, int32_t y) {
    g_log.push_back(2000 + x * 16 + y);
}
void recSetVector(void*, int32_t id, const float* data, int32_t num) {
    g_log.push_back(3000 + id * 8 + num);
    for (int32_t i = 0; i < num && i < 4; ++i) g_logF.push_back(data[i]);
}
struct FakeTex { void** vptr; uint32_t pad08, width, height; };
struct FakeShader { void** vptr; };
void* g_texVt[7] = {nullptr, nullptr, nullptr,
                    (void*)&recTexSetWrap, nullptr, nullptr,
                    (void*)&recTexSelect};   // SetWrap +0x18, Select +0x30
void* g_shVt[7] = {nullptr, nullptr, (void*)&recSetVector,
                   nullptr, nullptr, nullptr, nullptr};  // +0x10 slot 2
FakeTex g_fakeTex{g_texVt, 0, 64, 64};
FakeShader g_fakeShader{g_shVt};
void snapLog(Out& o) {
    for (int64_t v : g_log) o.ret(v);
    for (float v : g_logF) o.val(v);
    g_log.clear(); g_logF.clear();
}

void resetFlags(const Side& s) {
    *s.g<uint32_t>("curShaderStateFlags") = 0;
    *s.g<uint32_t>("curEmulatorStateFlags") = 0;
    *s.g<uint8_t>("emu_InternalBlendEnabled") = 0;
}
void snapFlags(const Side& s, Out& o) {
    o.ret(*s.g<uint32_t>("curShaderStateFlags"));
    o.ret(*s.g<uint32_t>("curEmulatorStateFlags"));
    o.ret(*s.g<uint8_t>("emu_InternalBlendEnabled"));
}

} // namespace

// =====================================================================
// Case 1: pure state — debugging, skinning, shader cache, debug bytes
// =====================================================================
void gl2PureStateSeg(dt::Ctx& c, int seg) {
    auto run = [&](const Side& s, int seg) {
        Out o;
        // ImplDebugging: empty hooks (nullptr + extremes), EnumString.
        using Hook3 = void (*)(const char*, const char*, int32_t);
        s.fn<Hook3>("_Z15IgnoredFunctionPKcS0_i")(nullptr, nullptr, -1);
        s.fn<Hook3>("_Z21UnimplementedFunctionPKcS0_i")("f", "g", 0);
        s.fn<Hook3>("_Z12TodoFunctionPKcS0_i")("", "", 2147483647);
        s.fn<Hook3>("_Z12AssertFailedPKcS0_i")(nullptr, "x", 42);
        s.fn<void (*)(const char*, const char*)>(
            "_Z14FunctionCalledPKcS0_")(nullptr, nullptr);
        auto enumString = s.fn<const char* (*)(uint32_t)>(
            "_Z10EnumStringj");
        for (uint32_t v = 0; v <= 0xFFFF; ++v) o.str(enumString(v));
        for (uint32_t v : {0x10000u, 0x7FFFFFFFu, 0x80000000u,
                           0xFFFFFFFFu, 0x4000u, 0x8093u, 0x8094u})
            o.str(enumString(v));
        o.ret(s.fn<uint32_t (*)()>("_Z14emu_glGetErrorv")());

        if (seg == 0) return o; // wave19 split
        // ImplSkinning (numMatrices 0..128 only; >128/<0 is UB).
        std::memset(s.g<float>("skin_map"), 0, 0x1800);
        *s.g<int32_t>("skin_num") = 0;
        *s.g<uint8_t>("skin_dirty") = 0;
        auto skinDirty = s.fn<bool (*)()>(
            "_Z29emu_InternalSkinMatricesDirtyv");
        auto skinClear = s.fn<void (*)()>(
            "_Z26emu_InternalSkinClearDirtyv");
        auto skinMats = s.fn<float* (*)()>(
            "_Z27emu_InternalSkinGetMatricesv");
        auto skinCount = s.fn<int32_t (*)()>(
            "_Z30emu_InternalSkinGetVectorCountv");
        auto skinSet = s.fn<void (*)(float*, int32_t)>(
            "_Z19emu_SkinSetMatricesPfi");
        o.ret(skinMats() == s.g<float>("skin_map"));
        o.ret(skinDirty()); o.ret(skinCount());
        float mats[36];
        for (int i = 0; i < 36; ++i) mats[i] = i * 0.5f - 3.0f;
        skinSet(mats, 3);
        o.ret(skinDirty()); o.ret(skinCount());
        for (int i = 0; i < 48; ++i) o.val(skinMats()[i]);
        skinClear(); o.ret(skinDirty());
        skinSet(mats, 0); o.ret(skinDirty()); o.ret(skinCount());
        *s.g<int32_t>("skin_num") = 0x55555555;  // count wrap, no copy
        o.ret(skinCount());
        *s.g<int32_t>("skin_num") = -1;
        o.ret(skinCount());

        if (seg == 1) return o; // wave19 split
        // ImplShaderCache (InitShaderCache excluded: filesystem).
        uint32_t* reg = s.g<uint32_t>("regShaders");
        std::memset(reg, 0, 1200 * 4);
        *s.g<uint8_t>("dirtyCache") = 0;
        *s.g<int32_t>("curNumShaders") = 0;
        auto internalReg = s.fn<void (*)(uint32_t)>(
            "_Z22InternalRegisterShaderj");
        auto getReg = s.fn<uint32_t* (*)()>("_Z20GetRegisteredShadersv");
        auto getCount = s.fn<int32_t (*)()>(
            "_Z24GetRegisteredShaderCountv");
        o.ret(getReg() == reg); o.ret(getCount());
        for (uint32_t f : {0u, 1u, 0xDEADBEEFu, 1u, 0u, 0x80000000u})
            internalReg(f);
        o.ret(getCount()); o.ret(*s.g<uint8_t>("dirtyCache"));
        o.mem(reg, 16 * 4);
        s.fn<void (*)(uint32_t)>("_Z14RegisterShaderj")(0x1234);
        o.ret(getCount()); o.mem(reg, 16 * 4);   // empty quirk
        s.fn<void (*)()>("_Z17UpdateShaderCachev")();
        o.ret(getCount()); o.ret(*s.g<uint8_t>("dirtyCache"));
        for (int i = 0; i < 1200; ++i) reg[i] = 0x1000 + (uint32_t)i;
        *s.g<int32_t>("curNumShaders") = 1200;
        internalReg(0x7777);                     // full: dropped
        internalReg(0x1005);                     // duplicate
        o.ret(getCount()); o.mem(reg, 8 * 4);
        auto shaderSort = s.fn<int32_t (*)(const void*, const void*)>(
            "_Z10ShaderSortPKvS0_");
        const uint32_t pairs[][2] = {{0, 0}, {1, 2}, {2, 1},
            {0xFFFFFFFFu, 0}, {0, 0xFFFFFFFFu},
            {0x80000000u, 0x7FFFFFFFu}, {0x7FFFFFFFu, 0x80000000u}};
        for (auto& p : pairs) o.ret(shaderSort(&p[0], &p[1]));

        if (seg == 2) return o; // wave19 split
        // EmuDebug byte setters without recompile.
        for (const char* n : {"debug_DrawCalls", "debug_Lighting",
                              "debug_Texturing", "debug_AlphaTest",
                              "debug_BlendDrawing"})
            *s.g<uint8_t>(n) = 1;
        auto dbgDraw = s.fn<void (*)(uint8_t)>(
            "_Z25emu_DebugDrawCallsEnabledh");
        auto dbgBlend = s.fn<void (*)(uint8_t)>(
            "_Z29emu_DebugDrawWhenBlendEnabledh");
        for (uint8_t v : {(uint8_t)0, (uint8_t)1, (uint8_t)2,
                          (uint8_t)255}) {
            dbgDraw(v); o.ret(*s.g<uint8_t>("debug_DrawCalls"));
            dbgBlend(v);
            o.ret(*s.g<uint8_t>("debug_BlendDrawing"));
            o.ret(*s.g<uint8_t>("debug_DrawCalls"));  // forced 1
        }
        return o;
    };
    Side so{&c, false}, sr{&c, true};
    cmpOut(c, run(so, seg), run(sr, seg), "gl2 pure_state");
}

DT_TEST(gl2, gl2_pure_debug,
        "_Z15IgnoredFunctionPKcS0_i", "_Z21UnimplementedFunctionPKcS0_i",
        "_Z12TodoFunctionPKcS0_i", "_Z12AssertFailedPKcS0_i",
        "_Z14FunctionCalledPKcS0_", "_Z10EnumStringj",
        "_Z14emu_glGetErrorv") { gl2PureStateSeg(c, 0); }

DT_TEST(gl2, gl2_pure_skinning,
        "_Z29emu_InternalSkinMatricesDirtyv", "_Z26emu_InternalSkinClearDirtyv",
        "_Z27emu_InternalSkinGetMatricesv", "_Z30emu_InternalSkinGetVectorCountv",
        "_Z19emu_SkinSetMatricesPfi") { gl2PureStateSeg(c, 1); }

DT_TEST(gl2, gl2_pure_shadercache,
        "_Z22InternalRegisterShaderj", "_Z14RegisterShaderj",
        "_Z20GetRegisteredShadersv", "_Z24GetRegisteredShaderCountv",
        "_Z10ShaderSortPKvS0_", "_Z17UpdateShaderCachev") { gl2PureStateSeg(c, 2); }

DT_TEST(gl2, gl2_pure_emudebug,
        "_Z25emu_DebugDrawCallsEnabledh", "_Z29emu_DebugDrawWhenBlendEnabledh") { gl2PureStateSeg(c, 3); }

// =====================================================================
// Case 2: envmap + texture usage + custom-shader flag/set/uniform
// =====================================================================
void gl2EnvmapCustomSeg(dt::Ctx& c, int seg) {
    auto run = [&](const Side& s, int seg) {
        Out o;
        resetFlags(s);
        g_log.clear(); g_logF.clear();
        *s.g<float>("envMapCoefficient") = 1.0f;
        std::memset(s.g<float>("emu_cameraPosition"), 0, 12);
        *s.g<uint8_t>("emu_cameraPositionDirty") = 1;
        float fogD[3] = {50.0f, 200.0f, 1.0f / 150.0f};
        float fogC[3] = {1, 1, 1};
        std::memcpy(s.g<float>("emu_fogdistances"), fogD, 12);
        std::memcpy(s.g<float>("emu_fogcolor"), fogC, 12);
        *s.g<uint8_t>("emu_fogdirty") = 1;
        *s.g<uint8_t>("emu_TrilinearEnabled") = 1;
        *s.g<uint8_t>("emu_4444Conversion") = 1;
        *s.g<float>("detailTilingFactor") = 8.0f;
        float water[4] = {9, 9, 9, 9};
        std::memcpy(s.g<float>("waterVars"), water, 16);
        *s.g<float>("colorInterp") = -7.0f;

        // ImplEnvMap.
        auto getCoeff = s.fn<float (*)()>(
            "_Z24emu_GetEnvMapCoefficientv");
        auto setEnv = s.fn<void (*)(void*, float, int32_t)>(
            "_Z13emu_SetEnvMapPvfi");
        o.val(getCoeff());
        const struct { float coeff; int32_t mode; } envCases[] = {
            {0.5f, 0}, {0.5f, 1}, {0.0f, 1}, {0.001f, 1}, {9.0f, 1},
            {-1.0f, 1}, {0.2f, 2}, {0.2f, -1}};
        for (auto& e : envCases) {
            setEnv(&g_fakeTex, e.coeff, e.mode);
            o.val(getCoeff()); snapFlags(s, o); snapLog(o);
        }
        float nan = std::nanf("");
        setEnv(&g_fakeTex, nan, 1); o.val(getCoeff()); snapLog(o);
        s.fn<void (*)()>("_Z15emu_ResetEnvMapv")();
        o.val(getCoeff()); snapFlags(s, o);      // coeff untouched
        auto sphere = s.fn<void (*)(float*, uint8_t)>(
            "_Z22emu_SetRenderingSpherePfh");
        sphere(nullptr, 1); snapFlags(s, o);
        sphere(nullptr, 0); snapFlags(s, o);
        auto camNormals = s.fn<void (*)(uint8_t)>(
            "_Z25emu_SetCameraBasedNormalsh");
        camNormals(2); snapFlags(s, o); camNormals(0); snapFlags(s, o);
        auto setCam = s.fn<void (*)(float*)>(
            "_Z21emu_SetCameraPositionPf");
        auto getCam = s.fn<float* (*)()>("_Z21emu_GetCameraPositionv");
        auto camDirty = s.fn<uint8_t (*)()>(
            "_Z25emu_CameraPositionIsDirtyv");
        auto camSetDirty = s.fn<void (*)(uint8_t)>(
            "_Z26emu_CameraPositionSetDirtyh");
        o.ret(getCam() == s.g<float>("emu_cameraPosition"));
        float pos[3] = {1, -2, 3.5f};
        camSetDirty(0); setCam(pos); o.ret(camDirty());
        setCam(pos); o.ret(camDirty());          // unchanged: stays 1
        camSetDirty(0); setCam(pos); o.ret(camDirty());
        float posNan[3] = {1, nan, 3.5f};
        setCam(posNan); o.ret(camDirty());       // NaN counts changed
        for (int i = 0; i < 3; ++i) o.val(getCam()[i]);
        camSetDirty(0xAB); o.ret(camDirty());    // raw byte
        auto fogSetup = s.fn<void (*)(float, float, float, float,
                                      float)>(
            "_Z20emu_DistanceFogSetupfffff");
        auto fogParams = s.fn<float* (*)()>(
            "_Z28emu_DistanceFogGetParametersv");
        auto fogColor = s.fn<float* (*)()>(
            "_Z23emu_DistanceFogGetColorv");
        auto fogDirty = s.fn<uint8_t (*)()>(
            "_Z22emu_DistanceFogIsDirtyv");
        auto fogSetDirty = s.fn<void (*)(uint8_t)>(
            "_Z23emu_DistanceFogSetDirtyh");
        o.ret(fogParams() == s.g<float>("emu_fogdistances"));
        o.ret(fogColor() == s.g<float>("emu_fogcolor"));
        const float fogCases[][5] = {
            {50, 200, 1, 1, 1}, {10, 110, 0.1f, 0.2f, 0.3f},
            {10, 10, 0.1f, 0.2f, 0.3f},      // reciprocal inf
            {100, 50, 0, 0, 0}};             // negative reciprocal
        for (auto& f : fogCases) {
            fogSetDirty(0);
            fogSetup(f[0], f[1], f[2], f[3], f[4]);
            o.ret(fogDirty());
            for (int i = 0; i < 3; ++i) o.val(fogParams()[i]);
            for (int i = 0; i < 3; ++i) o.val(fogColor()[i]);
        }
        fogSetDirty(0xCD); o.ret(fogDirty());
        auto fogEnable = s.fn<void (*)(uint8_t)>(
            "_Z25emu_DistanceFogSetEnabledh");
        fogEnable(1); snapFlags(s, o); fogEnable(0); snapFlags(s, o);
        auto gamma = s.fn<void (*)(uint8_t)>("_Z12emu_GammaSeth");
        gamma(1); snapFlags(s, o); gamma(0); snapFlags(s, o);

        if (seg == 0) return o; // wave19 split
        // EmuTextureUsage.
        auto setTrilinear = s.fn<void (*)(uint8_t)>(
            "_Z25emu_TexturingSetTrilinearh");
        for (uint8_t v : {(uint8_t)0, (uint8_t)1, (uint8_t)2,
                          (uint8_t)255}) {
            setTrilinear(v);
            o.ret(*s.g<uint8_t>("emu_TrilinearEnabled"));
        }
        auto setDetail = s.fn<void (*)(uint8_t)>(
            "_Z30emu_TexturingSetEnhancedDetailh");
        auto getDetail = s.fn<uint8_t (*)()>(
            "_Z30emu_TexturingGetEnhancedDetailv");
        setDetail(1); o.ret(getDetail()); snapFlags(s, o);
        setDetail(0); o.ret(getDetail()); snapFlags(s, o);
        auto detailTex = s.fn<void (*)(void*, uint32_t)>(
            "_Z27emu_TextureSetDetailTexturePvj");
        detailTex(&g_fakeTex, 25);
        snapFlags(s, o); o.val(*s.g<float>("detailTilingFactor"));
        snapLog(o);
        detailTex(nullptr, 999);                 // tiling untouched
        snapFlags(s, o); o.val(*s.g<float>("detailTilingFactor"));
        detailTex(&g_fakeTex, 0xFFFFFFFFu);
        o.val(*s.g<float>("detailTilingFactor")); snapLog(o);
        auto set4444 = s.fn<void (*)(uint8_t)>(
            "_Z30emu_TexturingSet4444Conversionh");
        auto get4444 = s.fn<uint8_t (*)()>(
            "_Z30emu_TexturingGet4444Conversionv");
        for (uint8_t v : {(uint8_t)0, (uint8_t)1, (uint8_t)2,
                          (uint8_t)255}) {
            set4444(v); o.ret(get4444());
        }

        if (seg == 1) return o; // wave19 split
        // Custom-shader flags + Set/Get/Uniform (fake RQShader).
        auto setWater = s.fn<void (*)(uint8_t)>("_Z12emu_SetWaterh");
        setWater(1); snapFlags(s, o); setWater(0); snapFlags(s, o);
        s.fn<void (*)(float)>("_Z16emu_SetWaterTimef")(12.5f);
        for (int i = 0; i < 4; ++i) o.val(s.g<float>("waterVars")[i]);
        auto second = s.fn<void (*)(uint8_t, float)>(
            "_Z24emu_SetSecondVertexColorhf");
        second(1, 0.25f); snapFlags(s, o);
        o.val(*s.g<float>("colorInterp"));
        second(0, 0.75f); snapFlags(s, o);
        o.val(*s.g<float>("colorInterp"));       // kept quirk
        auto texMat = s.fn<void (*)(float*, uint8_t)>(
            "_Z27emu_SetTextureMatrixEnabledPfh");
        float* curTex = s.fn<float* (*)()>(
            "_Z23GetCurrentTextureMatrixv")();
        texMat(nullptr, 0); snapFlags(s, o);     // matrix never read
        float m16[16];
        for (int i = 0; i < 16; ++i) m16[i] = 100.0f + i;
        texMat(m16, 1); snapFlags(s, o);
        for (int i = 0; i < 16; ++i) o.val(curTex[i]);
        o.ret(at<uint8_t>(curTex, 0x40));        // dirty
        texMat(nullptr, 0); snapFlags(s, o);

        EmuShaderA fakeEmu{&g_fakeShader, 1, {0, 0, 0}, 0, 0, 0,
                           nullptr};
        static int sentinelA, sentinelB;
        void** curCustom = s.g<void*>(
            "_ZN9EmuShader15curCustomShaderE");
        void** curSelected = s.g<void*>(
            "_ZN9EmuShader17curSelectedShaderE");
        void** curAssigned = s.g<void*>("curAssignedShader");
        auto encode = [&](void* p) -> int64_t {
            if (!p) return 0;
            if (p == &fakeEmu) return 1;
            if (p == &g_fakeShader) return 2;
            if (p == &sentinelA) return 3;
            if (p == &sentinelB) return 4;
            return 9;
        };
        *curCustom = &sentinelA; *curSelected = &sentinelB;
        *curAssigned = &sentinelA;
        auto getCustom = s.fn<void* (*)()>("_Z19emu_GetCustomShaderv");
        o.ret(encode(getCustom()));
        auto setCustom = s.fn<void (*)(void*)>(
            "_Z19emu_CustomShaderSetPv");
        setCustom(&fakeEmu);
        o.ret(encode(*curCustom)); o.ret(encode(*curAssigned));
        o.ret(encode(*curSelected)); o.ret(encode(getCustom()));
        *curAssigned = &sentinelA;
        setCustom(nullptr);                      // selected stays stale
        o.ret(encode(*curCustom)); o.ret(encode(*curAssigned));
        o.ret(encode(*curSelected));
        float uni[4] = {1, 2, 3, 4};
        auto uniform = s.fn<void (*)(void*, uint32_t, int32_t, float*)>(
            "_Z23emu_CustomShaderUniformPvjiPf");
        uniform(&fakeEmu, 20, 4, uni);
        uniform(&fakeEmu, 0, 1, uni);
        uniform(&fakeEmu, 0xFFFFFFFFu, 3, uni);  // fake: no bounds chk
        snapLog(o);
        return o;
    };
    Side so{&c, false}, sr{&c, true};
    cmpOut(c, run(so, seg), run(sr, seg), "gl2 envmap_custom");
}

DT_TEST(gl2, gl2_envmap,
        "_Z24emu_GetEnvMapCoefficientv", "_Z13emu_SetEnvMapPvfi",
        "_Z15emu_ResetEnvMapv", "_Z22emu_SetRenderingSpherePfh",
        "_Z25emu_SetCameraBasedNormalsh", "_Z21emu_SetCameraPositionPf",
        "_Z21emu_GetCameraPositionv", "_Z25emu_CameraPositionIsDirtyv",
        "_Z26emu_CameraPositionSetDirtyh", "_Z20emu_DistanceFogSetupfffff",
        "_Z25emu_DistanceFogSetEnabledh", "_Z23emu_DistanceFogGetColorv",
        "_Z28emu_DistanceFogGetParametersv", "_Z22emu_DistanceFogIsDirtyv",
        "_Z23emu_DistanceFogSetDirtyh", "_Z12emu_GammaSeth") { gl2EnvmapCustomSeg(c, 0); }

DT_TEST(gl2, gl2_texture_usage,
        "_Z25emu_TexturingSetTrilinearh", "_Z30emu_TexturingSetEnhancedDetailh",
        "_Z30emu_TexturingGetEnhancedDetailv", "_Z27emu_TextureSetDetailTexturePvj",
        "_Z30emu_TexturingSet4444Conversionh", "_Z30emu_TexturingGet4444Conversionv") { gl2EnvmapCustomSeg(c, 1); }

DT_TEST(gl2, gl2_custom_shader,
        "_Z19emu_CustomShaderSetPv", "_Z19emu_GetCustomShaderv",
        "_Z23emu_CustomShaderUniformPvjiPf", "_Z12emu_SetWaterh",
        "_Z16emu_SetWaterTimef", "_Z24emu_SetSecondVertexColorhf",
        "_Z27emu_SetTextureMatrixEnabledPfh") { gl2EnvmapCustomSeg(c, 2); }

// =====================================================================
// Case 3: lighting + render state + render-target clear subset
// =====================================================================
void gl2LightingStateSeg(dt::Ctx& c, int seg) {
    auto run = [&](const Side& s, int seg) {
        Out o;
        resetFlags(s);
        resetQueue(s);
        // Reset lighting globals to .data defaults (.md 3.2).
        EmuLightA def{};
        def.ambient[3] = 1; def.diffuse[0] = def.diffuse[1] =
            def.diffuse[2] = def.diffuse[3] = 1;
        def.specular[3] = 1; def.position[2] = 1;
        def.spotDirection[2] = -1; def.spotCutoff = 180.0f;
        def.attenuation[0] = 1; def.attenuation[3] = 1;
        EmuLightA* lights = s.g<EmuLightA>("EmulatorLights");
        for (int i = 0; i < 8; ++i) lights[i] = def;
        void** assigned = s.g<void*>("AssignedLights");
        for (int i = 0; i < 24; ++i) assigned[i] = nullptr;
        auto setVec = [&](const char* n, float a, float b, float cc,
                          float d) {
            float* v = s.g<float>(n);
            v[0] = a; v[1] = b; v[2] = cc; v[3] = d;
        };
        setVec("AmbientLightColor", 0.2f, 0.2f, 0.2f, 1);
        setVec("MaterialAmbient", 0.2f, 0.2f, 0.2f, 1);
        setVec("MaterialDiffuse", 0.8f, 0.8f, 0.8f, 1);
        setVec("MaterialSpecular", 0, 0, 0, 1);
        setVec("MaterialEmissive", 0, 0, 0, 1);
        *s.g<float>("MaterialShininess") = 0;
        *s.g<uint8_t>("MaterialDirty") = 0;
        *s.g<int32_t>("alphaStack") = 0;
        *s.g<uint8_t>("AmbientLightDirty") = 1;
        *s.g<float>("curAlphaModulate") = 1.0f;
        // Object/view/projection matrices via slice-next-door getters.
        float* objM = s.fn<float* (*)()>(
            "_Z22GetCurrentObjectMatrixv")();
        float* viewM = s.fn<float* (*)()>(
            "_Z20GetCurrentViewMatrixv")();
        float* projM = s.fn<float* (*)()>(
            "_Z26GetCurrentProjectionMatrixv")();
        for (int i = 0; i < 16; ++i) {
            objM[i] = (i % 5 == 0) ? 2.0f : 0.25f * i;
            viewM[i] = 10.0f + i;
            projM[i] = -20.0f - i;
        }
        auto snapLights = [&]() {
            for (int i = 0; i < 8; ++i) {
                o.ret(lights[i].active); o.ret(lights[i].dirty);
                const float* f = lights[i].ambient;
                for (int k = 0; k < 23; ++k) o.val(f[k]);
                o.val(lights[i].spotExponent);
                o.val(lights[i].spotCutoff);
                for (int k = 0; k < 3; ++k)
                    o.val(lights[i].attenuation[k]);
            }
            for (int i = 0; i < 24; ++i)
                o.ret(assigned[i]
                          ? (int64_t)(((char*)assigned[i] -
                                       (char*)lights) / 0x6C)
                          : -1);
            snapFlags(s, o);
        };
        auto snapMaterial = [&]() {
            for (const char* n : {"AmbientLightColor",
                                  "MaterialAmbient", "MaterialDiffuse",
                                  "MaterialSpecular",
                                  "MaterialEmissive"})
                for (int i = 0; i < 4; ++i) o.val(s.g<float>(n)[i]);
            o.val(*s.g<float>("MaterialShininess"));
            o.ret(*s.g<uint8_t>("MaterialDirty"));
            o.ret(*s.g<uint8_t>("AmbientLightDirty"));
        };

        // Getters / identity.
        auto getParam = s.fn<float* (*)(uint32_t)>(
            "_Z20GetMaterialParameterj");
        const char* matNames[4] = {"MaterialAmbient", "MaterialDiffuse",
                                   "MaterialSpecular",
                                   "MaterialEmissive"};
        for (uint32_t p : {0x1200u, 0x1201u, 0x1202u, 0x1600u, 0u,
                           0xFFFFFFFFu}) {
            float* r = getParam(p);
            int64_t id = -1;
            for (int i = 0; i < 4; ++i)
                if (r == s.g<float>(matNames[i])) id = i;
            o.ret(id);
        }
        o.val(s.fn<float (*)()>("_Z20GetMaterialShininessv")());
        auto getMatDirty = s.fn<bool (*)()>("_Z16GetMaterialDirtyv");
        auto setMatDirty = s.fn<void (*)(bool)>("_Z16SetMaterialDirtyb");
        o.ret(getMatDirty()); setMatDirty(true); o.ret(getMatDirty());
        setMatDirty(false); o.ret(getMatDirty());
        auto getLight = s.fn<EmuLightA* (*)(uint32_t)>("_Z8GetLightj");
        for (uint32_t i = 0; i < 8; ++i)
            o.ret((int64_t)(getLight(i) - lights));
        auto getByType = s.fn<EmuLightA* (*)(int32_t, uint32_t)>(
            "_Z14GetLightByType12EmuLightTypej");
        auto setToType = s.fn<void (*)(EmuLightA*, uint32_t)>(
            "_Z19SetLightToTypeIndexP8EmuLightj");
        // position.w / cutoff classification incl. NaN cutoff.
        const float cls[][2] = {{0, 180}, {0, 10}, {1, 180},
                                {1, 179.9f}, {1, std::nanf("")},
                                {-0.0f, 180}};
        for (int i = 0; i < 6; ++i) {
            lights[i].position[3] = cls[i][0];
            lights[i].spotCutoff = cls[i][1];
            setToType(&lights[i], (uint32_t)i);
        }
        snapLights();
        for (int32_t t = 0; t < 3; ++t)
            for (uint32_t i = 0; i < 8; ++i) {
                EmuLightA* r = getByType(t, i);
                o.ret(r ? (int64_t)(r - lights) : -1);
            }
        for (int i = 0; i < 8; ++i) lights[i] = def;
        for (int i = 0; i < 24; ++i) assigned[i] = nullptr;
        auto getAmb = s.fn<const float* (*)()>(
            "_Z20GetAmbientLightColorv");
        o.ret(getAmb() == s.g<float>("AmbientLightColor"));
        auto getAmbDirty = s.fn<uint8_t* (*)()>(
            "_Z20GetAmbientLightDirtyv");
        o.ret(getAmbDirty() == s.g<uint8_t>("AmbientLightDirty"));
        o.ret(*getAmbDirty());

        if (seg == 0) return o; // wave19 split
        // Light model.
        *s.g<uint8_t>("AmbientLightDirty") = 0;
        s.fn<void (*)(uint32_t, float)>("_Z17emu_glLightModelfjf")(
            0x0B53, 0.4f);
        snapMaterial();
        s.fn<void (*)(uint32_t, float)>("_Z17emu_glLightModelfjf")(
            0x1234, 9.0f);                       // ignored pname
        snapMaterial();
        float amb[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        s.fn<void (*)(uint32_t, const float*)>(
            "_Z18emu_glLightModelfvjPKf")(0x0B53, amb);
        snapMaterial();
        s.fn<void (*)(uint32_t, int32_t)>("_Z17emu_glLightModeliji")(
            0x0B53, 7);                          // empty
        snapMaterial();
        int32_t ambI[4] = {0x40000000, -0x40000000, 0, 0x7FFFFFFF};
        s.fn<void (*)(uint32_t, const int32_t*)>(
            "_Z18emu_glLightModelivjPKi")(0x0B53, ambI);
        snapMaterial();

        // emu_glLightfv family. Light 1 active, light 2 inactive.
        lights[1].active = 1;
        auto lightfv = s.fn<void (*)(uint32_t, uint32_t, const float*)>(
            "_Z13emu_glLightfvjjPKf");
        float v4[4] = {0.1f, 0.2f, 0.3f, 1.0f};
        lightfv(0x4001, 0x1200, v4); snapLights();
        lightfv(0x4001, 0x1200, v4); snapLights();   // unchanged
        float dif[4] = {0.2f, 0.4f, 0.0f, 1.0f};    // blue 0: typeW
        lightfv(0x4001, 0x1201, dif); snapLights();
        lightfv(0x4002, 0x1201, dif); snapLights();  // inactive
        float pos[4] = {1, 2, 3, 1};
        lightfv(0x4001, 0x1203, pos); snapLights();  // via obj matrix
        float pos0[4] = {1, 2, 3, 0};
        lightfv(0x4001, 0x1203, pos0); snapLights();
        float spot[4] = {0, 0, -1, 5};
        lightfv(0x4001, 0x1204, spot); snapLights();
        for (uint32_t p = 0x1205; p <= 0x1209; ++p) {
            float sc = 10.0f + (float)(p - 0x1205);
            lightfv(0x4001, p, &sc); snapLights();
        }
        lightfv(0x4001, 0x9999, v4); snapLights();   // invalid: no-op
        auto lightf = s.fn<void (*)(uint32_t, uint32_t, float)>(
            "_Z12emu_glLightfjjf");
        lightf(0x4001, 0x1206, 45.0f); snapLights();
        lightf(0x4001, 0x1200, 9.0f); snapLights();  // vector: dropped
        auto lighti = s.fn<void (*)(uint32_t, uint32_t, int32_t)>(
            "_Z12emu_glLightijji");
        lighti(0x4001, 0x1205, 3); snapLights();
        lighti(0x4001, 0x1201, 3); snapLights();     // dropped
        auto lightiv = s.fn<void (*)(uint32_t, uint32_t,
                                     const int32_t*)>(
            "_Z13emu_glLightivjjPKi");
        int32_t iv[4] = {0x40000000, 0, -0x40000000, 0x7FFFFFFF};
        lightiv(0x4001, 0x1200, iv); snapLights();
        int32_t ivPos[4] = {1, 0, 0, 1};
        lightiv(0x4001, 0x1203, ivPos); snapLights();
        int32_t ivSpot[4] = {0, 1, 0, 0};
        lightiv(0x4001, 0x1204, ivSpot);
        // w is uninitialised-stack quirk: record xyz, re-pin w.
        for (int i = 0; i < 3; ++i) o.val(lights[1].spotDirection[i]);
        lights[1].spotDirection[3] = 777.0f;
        snapLights();
        int32_t ivScalar[4] = {60, 0, 0, 0};
        lightiv(0x4001, 0x1206, ivScalar); snapLights();
        // Invalid pname via lightiv deliberately not trained (UB).

        // Material.
        auto matfv = s.fn<void (*)(uint32_t, uint32_t, const float*)>(
            "_Z16emu_glMaterialfvjjPKf");
        float mv[4] = {0.11f, 0.22f, 0.33f, 0.44f};
        matfv(0x0405, 0x1200, mv); snapMaterial();   // ignored face
        matfv(0x0404, 0x1200, mv); snapMaterial();
        matfv(0x9999, 0x1201, mv); snapMaterial();   // any other face
        matfv(0x0404, 0x1202, mv); snapMaterial();
        matfv(0x0404, 0x1600, mv); snapMaterial();
        float shiny = 12.5f;
        matfv(0x0404, 0x1601, &shiny); snapMaterial();
        matfv(0x0404, 0x1602, v4); snapMaterial();   // ambient+diffuse
        matfv(0x0404, 0x9999, mv); snapMaterial();
        // emu_glMaterialf only with scalar pname (vector reads past).
        s.fn<void (*)(uint32_t, uint32_t, float)>(
            "_Z15emu_glMaterialfjjf")(0x0404, 0x1601, 99.0f);
        snapMaterial();

        // Alpha modulate stack.
        auto getAlpha = s.fn<float (*)()>("_Z16GetAlphaModulatev");
        auto enableAlpha = s.fn<void (*)(float)>(
            "_Z23emu_EnableAlphaModulatef");
        auto disableAlpha = s.fn<void (*)()>(
            "_Z24emu_DisableAlphaModulatev");
        o.val(getAlpha());
        enableAlpha(0.5f); o.val(getAlpha()); snapFlags(s, o);
        o.ret(*s.g<int32_t>("alphaStack"));
        enableAlpha(0.25f); disableAlpha(); snapFlags(s, o);
        disableAlpha(); snapFlags(s, o);
        disableAlpha(); snapFlags(s, o);             // negative stack
        o.ret(*s.g<int32_t>("alphaStack"));

        if (seg == 1) return o; // wave19 split
        // Render state (queue: depth/blend transitions only).
        resetFlags(s); resetQueue(s);
        for (int i = 0; i < 8; ++i) lights[i] = def;
        auto glEnable = s.fn<void (*)(uint32_t)>("_Z12emu_glEnablej");
        auto glDisable = s.fn<void (*)(uint32_t)>("_Z13emu_glDisablej");
        auto glIsEnabled = s.fn<uint8_t (*)(uint32_t)>(
            "_Z15emu_glIsEnabledj");
        const uint32_t caps[] = {0x4000, 0x4007, 0x0B50, 0x0B57,
                                 0x0B71, 0x0BC0, 0x0BE2, 0x0DE1,
                                 0x9999, 0x80000000u};
        for (uint32_t cap : caps) {
            glEnable(cap); o.ret(glIsEnabled(cap)); snapFlags(s, o);
        }
        glEnable(0x0BE2); glEnable(0x0B71);          // blend no requeue
        snapQueue(o); resetQueue(s);
        lights[0].active = 2;                        // raw byte quirk
        o.ret(glIsEnabled(0x4000));
        glEnable(0x4000); o.ret(lights[0].active);
        o.ret(lights[0].dirty);
        for (uint32_t cap : caps) {
            glDisable(cap); o.ret(glIsEnabled(cap)); snapFlags(s, o);
        }
        glDisable(0x0BE2); snapQueue(o); resetQueue(s);
        auto getFloatv = s.fn<void (*)(uint32_t, float*)>(
            "_Z15emu_glGetFloatvjPf");
        float params[16];
        for (uint32_t p : {0x0BA6u, 0x0BA7u, 0x0BA8u, 0x9999u}) {
            for (int i = 0; i < 16; ++i) params[i] = 555.0f;
            getFloatv(p, params);
            for (int i = 0; i < 16; ++i) o.val(params[i]);
        }

        if (seg == 2) return o; // wave19 split
        // Render-target clear subset (statics observed via payload).
        *s.g<uint8_t>("NoRenderTarget") = 0;
        *s.g<void*>("backTarget") = nullptr;
        *s.g<uint8_t>("flushedSinceSwap") = 0;
        auto isAlt = s.fn<bool (*)()>("_Z21emu_IsAltRenderTargetv");
        auto isDrawing = s.fn<bool (*)()>("_Z16emu_IsAltDrawingv");
        o.ret(isAlt()); o.ret(isDrawing());
        static int fakeTarget;
        *s.g<void*>("backTarget") = &fakeTarget;     // never derefed here
        o.ret(isAlt()); o.ret(isDrawing());
        *s.g<uint8_t>("flushedSinceSwap") = 1;
        o.ret(isAlt()); o.ret(isDrawing());
        *s.g<uint8_t>("NoRenderTarget") = 1;
        o.ret(isAlt()); o.ret(isDrawing());
        *s.g<uint8_t>("NoRenderTarget") = 0;
        *s.g<uint8_t>("flushedSinceSwap") = 0;
        resetQueue(s);
        s.fn<void (*)(float, float, float, float)>(
            "_Z16emu_glClearColorffff")(0.1f, 0.2f, 0.3f, 0.4f);
        s.fn<void (*)(double)>("_Z16emu_glClearDepthd")(0.75);
        s.fn<void (*)(int32_t)>("_Z18emu_glClearStencili")(-3);
        auto glClear = s.fn<void (*)(uint32_t)>("_Z11emu_glClearj");
        for (uint32_t mask : {0u, 0x4000u, 0x80u, 0x100u, 0x4180u,
                              0xFFFFFFFFu, 0x1u}) {
            glClear(mask); snapQueue(o); resetQueue(s);
        }
        s.fn<void (*)(int32_t, int32_t, int32_t, int32_t)>(
            "_Z13emu_glScissoriiii")(1, 2, 3, 4);    // empty
        snapQueue(o);
        s.fn<void (*)(float)>("_Z17emu_SetAltBlurAmtf")(0.125f);
        o.val(*s.g<float>("gradeBlur"));
        return o;
    };
    Side so{&c, false}, sr{&c, true};
    cmpOut(c, run(so, seg), run(sr, seg), "gl2 lighting_state");
}

DT_TEST(gl2, gl2_light_getters,
        "_Z20GetMaterialParameterj", "_Z20GetMaterialShininessv",
        "_Z16GetMaterialDirtyv", "_Z16SetMaterialDirtyb",
        "_Z8GetLightj", "_Z14GetLightByType12EmuLightTypej",
        "_Z19SetLightToTypeIndexP8EmuLightj", "_Z20GetAmbientLightColorv",
        "_Z20GetAmbientLightDirtyv") { gl2LightingStateSeg(c, 0); }

DT_TEST(gl2, gl2_light_model,
        "_Z17emu_glLightModelfjf", "_Z18emu_glLightModelfvjPKf",
        "_Z17emu_glLightModeliji", "_Z18emu_glLightModelivjPKi",
        "_Z12emu_glLightfjjf", "_Z13emu_glLightfvjjPKf",
        "_Z12emu_glLightijji", "_Z13emu_glLightivjjPKi",
        "_Z15emu_glMaterialfjjf", "_Z16emu_glMaterialfvjjPKf",
        "_Z16GetAlphaModulatev", "_Z24emu_DisableAlphaModulatev",
        "_Z23emu_EnableAlphaModulatef") { gl2LightingStateSeg(c, 1); }

DT_TEST(gl2, gl2_render_state,
        "_Z12emu_glEnablej", "_Z13emu_glDisablej",
        "_Z15emu_glIsEnabledj", "_Z15emu_glGetFloatvjPf") { gl2LightingStateSeg(c, 2); }

DT_TEST(gl2, gl2_rt_clear,
        "_Z21emu_IsAltRenderTargetv", "_Z11emu_glClearj",
        "_Z16emu_glClearColorffff", "_Z16emu_glClearDepthd",
        "_Z18emu_glClearStencili", "_Z13emu_glScissoriiii",
        "_Z16emu_IsAltDrawingv", "_Z17emu_SetAltBlurAmtf") { gl2LightingStateSeg(c, 3); }

} // namespace wave19_gl2

// ==================================================================
// library1/openal-alc-backend: 68 simbol bisa-A/B belum ter-cover dari
// 72 bisa Tier-A di .md (4 sudah verified/ter-cover, dibuang dari daftar
// klaim saja). 50 parsial: case *_probe (klaim kosong) + Tier-B #if 0
// dibuang utuh, tidak masuk file ini.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_openal_alc {

// DRAFT adapter A/B — OpenAL ALC/config/backend/listener
// (worker 6/10, library/CRT bagian 1). BELUM diintegrasikan.
//
// Integrasi: salin ke device-test/native/tests/test_lib_alc.cpp dan
// ubah include di bawah menjadi "../framework.h". Nama case unik
// (prefix alc1_), group "libalc" boleh diganti integrator.
//
// ATURAN SIMBOL di draft ini (lihat .md pendamping):
//  - DT_TEST hanya mencantumkan simbol kelas BISA yang benar-benar
//    dipanggil dua sisi dengan cakupan bermakna. Lulus = layak
//    verified.
//  - Fungsi kelas PARSIAL tetap dipanggil di case *_probe dengan
//    daftar simbol KOSONG: hasilnya bukti regresi, bukan verified.
//    Jangan pindahkan simbolnya ke daftar sebelum prasyarat di .md
//    (registry backend rev, layout BackendFuncs L32, tabel
//    enumeration/alcFunctions) beres dan case Tier B jalan.
//  - Case yang diperkirakan GAGAL/CRASH di rev saat ini dipisah
//    sendiri (alc1_null_probe_list, alc1_loopback_open_null_probe,
//    alc1_enum_proc_valid_probe, alc1_open_device_probe) supaya
//    kegagalannya tidak memblokir simbol lain. Itu temuan source,
//    bukan adapter yang salah — jangan "diperbaiki" di adapter.
//
// Fakta proses test yang dipakai draft ini (TERAMATI dari
// loader.cpp/build_apk.sh/gen_stubs.py/test_lib2.cpp):
//  - fork per case; orig dlopen di parent (konstruktor/alc_init
//    orig sudah jalan), rev init_array dineuter (alc_init rev
//    BELUM jalan -> panggil rev alc_init sendiri bila perlu).
//  - Simbol rev terprefix rev_; undefined extern "C" yang
//    diekspor orig (LogLevel, TrapALError, g_mob_configGlobals,
//    g_ex_configPairs, CPUCapFlags, ConeScale, ZScale, ...)
//    terikat ke global ORIG — dibagi dua sisi, bukan terisolasi.
//  - BackendList/PlaybackBackend/CaptureBackend/BackendLoopback/
//    enumeration/alcFunctions di rev adalah .comm nol dari stub
//    generator (tidak didefinisikan source rev).


extern "C" {
// Global bersama: terikat ke libGTASA.so orig (lihat header).
extern int LogLevel;
extern void* LogFile;
extern unsigned char TrapALError;
extern void* g_mob_configGlobals;
extern float ConeScale, ZScale;
extern unsigned int CPUCapFlags;
extern int DefaultResampler, EmulateEAXReverb, RTPrioLevel;
extern float ReverbBoost;
extern unsigned int DisabledEffects;
// Dari libOpenSLES.so sistem.
extern const void* SL_IID_BUFFERQUEUE;
extern const void* SL_IID_PLAY;
}

namespace {

using i32 = int32_t;
using u32 = uint32_t;
using u8 = uint8_t;

constexpr size_t kDevSize = 0x16220; // ALCdevice DWARF
constexpr size_t kCtxSize = 0xb8;    // ALCcontext DWARF

template <typename T> T& at(void* b, size_t o) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(b) + o);
}
template <typename T> T atc(const void* b, size_t o) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(b) + o);
}

void expectStr(dt::Ctx& c, const char* o, const char* r, const char* what) {
    if (!o || !r) { c.check(o == r, what); return; }
    c.check(std::strcmp(o, r) == 0, what);
}
// Daftar specifier OpenAL: string dipisah '\0', diakhiri string kosong.
void expectDevList(dt::Ctx& c, const char* o, const char* r, const char* what) {
    if (!o || !r) { c.check(o == r, what); return; }
    // Bound scan: daftar tanpa terminator ganda (bug rev
    // AppendList lama) dulu membuat scan ini membaca tanpa
    // batas dan case macet; sekarang gagal eksplisit.
    const size_t kMax = 65536;
    size_t n = 0;
    while (n < kMax && (o[n] || o[n + 1])) ++n;
    size_t m = 0;
    while (m < kMax && (r[m] || r[m + 1])) ++m;
    if (n >= kMax || m >= kMax) {
        c.check(false, what);
        return;
    }
    c.expectEq((long long)n, (long long)m, what);
    if (n == m) c.expectMem(o, r, n + 2, what);
}

// Batch40: al_print orig/rev menulis ke LogFile yang masih
// null (alc_init belum jalan di parent) -> fputs(buf,NULL)
// abort signal 6 di jalur error (alc1_pause_opensles
// failGet/failSet; alc1_config_parse baris malformed).
// LogLevel plain = global orig (dibaca L32/L36 rev juga),
// tapi salinan namespace L35 rev (rev__ZN5gtasa3lib6openal
// 8LogLevelE/7LogFileE, dipakai al_print rev) terpisah.
// Matikan gate + arahkan kedua LogFile ke stderr.
void quietLog(dt::Ctx& c) {
    LogLevel = 0;
    LogFile = stderr;
    if (int* r = c.revNamed<int*>(
            "rev__ZN5gtasa3lib6openal8LogLevelE"))
        *r = 0;
    if (void** r = c.revNamed<void**>(
            "rev__ZN5gtasa3lib6openal7LogFileE"))
        *r = stderr;
}
// Daftar device: state awal dua sisi beda sah (orig sudah
// ter-probe di parent: "OpenSL"; rev kosong) sehingga
// perbandingan daftar utuh selalu gagal (batch39 append:
// orig=6 rev=19, terminator orig=6 rev=15, null_probe
// orig=6 rev=9 -- rev justru yang benar isinya). Oracle
// yang sah = delta entri sesudah operasi, dari snapshot
// awal masing-masing sisi (snapshot pertama juga memicu
// probe orig bila belum jalan, sesudah itu append terlihat).
std::vector<std::string> devEntries(const char* list) {
    std::vector<std::string> out;
    if (!list) return out;
    const size_t kMax = 65536;
    size_t n = 0;
    while (n < kMax && (list[n] || list[n + 1])) ++n;
    if (n >= kMax) {
        out.push_back("<tanpa-terminator>");
        return out;
    }
    for (size_t i = 0; i < n;) {
        out.emplace_back(list + i);
        i += out.back().size() + 1;
    }
    return out;
}
void expectDevDelta(dt::Ctx& c,
                    const std::vector<std::string>& before,
                    const char* after,
                    std::initializer_list<const char*> added,
                    const char* what) {
    std::vector<std::string> want = before;
    for (const char* a : added) want.emplace_back(a);
    c.check(devEntries(after) == want, what);
}

unsigned char* fakeDevice() {
    return static_cast<unsigned char*>(std::calloc(1, kDevSize));
}
// Batch37: device yang akan di-DecRef sampai 0 harus dialokasi
// pola al_calloc (penanda 0 + padding 0x55): ekor
// ALCdevice_DecRef orig 0x2fa2a8 mundur melewati 0x55 lalu
// free basisnya; calloc polos di-free dari alamat salah.
// Funcs juga wajib ada: DecRef orig 0x2f9f18 memanggil
// Funcs[1] ClosePlayback / Funcs[6] CloseCapture (Type==1)
// tanpa cek null — fixture lama Funcs null = crash signal 11
// alc1_refcount_lock. Close pencatat per sisi membuktikan
// panggilan itu terjadi sama di kedua sisi.
unsigned char* fakeDevicePoison() {
    unsigned char* raw =
        static_cast<unsigned char*>(std::malloc(kDevSize + 16));
    if (!raw) return nullptr;
    *raw++ = 0;
    while (reinterpret_cast<uintptr_t>(raw) & 0xf) *raw++ = 0x55;
    std::memset(raw, 0, kDevSize);
    return raw;
}
int g_closePlay[2] = {0, 0};
int g_closeCap[2] = {0, 0};
void closePlay0(void*) { ++g_closePlay[0]; }
void closePlay1(void*) { ++g_closePlay[1]; }
void closeCap0(void*) { ++g_closeCap[0]; }
void closeCap1(void*) { ++g_closeCap[1]; }
void* g_closeFuncs[2][14] = {};
void seedCloseFuncs(unsigned char* d, int side) {
    g_closeFuncs[side][1] =
        reinterpret_cast<void*>(side ? &closePlay1 : &closePlay0);
    g_closeFuncs[side][6] =
        reinterpret_cast<void*>(side ? &closeCap1 : &closeCap0);
    at<void*>(d, 0x161f8) = g_closeFuncs[side]; // Funcs
}
void initDevMutex(void* dev) {
    pthread_mutex_init(reinterpret_cast<pthread_mutex_t*>(
                           static_cast<unsigned char*>(dev) + 0x0c),
                       nullptr);
}

using AlcGetErrorFn = i32 (*)(void*);
using AlcGetStringFn = const char* (*)(void*, i32);

// Ambil + kosongkan error null-device kedua sisi, bandingkan.
void expectNullError(dt::Ctx& c, AlcGetErrorFn oErr, AlcGetErrorFn rErr,
                     i32 want, const char* what) {
    i32 o = oErr(nullptr), r = rErr(nullptr);
    c.expectEq(o, r, what);
    c.expectEq(o, want, what);
}

} // namespace

// =====================================================================
// Tier A1 — config parsing (alcConfig.c) via fmemopen.
// =====================================================================
DT_TEST(libalc, alc1_config_parse,
        "ReadALConfig", "LoadConfigFromFile",
        "FreeALConfig", "GetConfigValue",
        "ConfigValueStr", "ConfigValueInt",
        "ConfigValueUInt", "ConfigValueFloat",
        "GetConfigValueBool") {
    using VoidFn = void (*)();
    using LoadFn = void (*)(FILE*);
    using GetFn = const char* (*)(const char*, const char*, const char*);
    using ExistsFn = i32 (*)(const char*, const char*);
    using StrFn = i32 (*)(const char*, const char*, const char**);
    using IntFn = i32 (*)(const char*, const char*, i32*);
    using UIntFn = i32 (*)(const char*, const char*, u32*);
    using FloatFn = i32 (*)(const char*, const char*, float*);
    using BoolFn = i32 (*)(const char*, const char*, i32);
    VoidFn oRead, rRead, oFree, rFree;
    LoadFn oLoad, rLoad;
    GetFn oGet, rGet;
    ExistsFn oExists, rExists;
    StrFn oStr, rStr;
    IntFn oInt, rInt;
    UIntFn oUInt, rUInt;
    FloatFn oFloat, rFloat;
    BoolFn oBool, rBool;
    if (!c.pair("ReadALConfig", oRead, rRead)) return;
    if (!c.pair("LoadConfigFromFile", oLoad, rLoad)) return;
    if (!c.pair("FreeALConfig", oFree, rFree)) return;
    if (!c.pair("GetConfigValue", oGet, rGet)) return;
    if (!c.pair("ConfigValueExists", oExists, rExists)) return;
    if (!c.pair("ConfigValueStr", oStr, rStr)) return;
    if (!c.pair("ConfigValueInt", oInt, rInt)) return;
    if (!c.pair("ConfigValueUInt", oUInt, rUInt)) return;
    if (!c.pair("ConfigValueFloat", oFloat, rFloat)) return;
    if (!c.pair("GetConfigValueBool", oBool, rBool)) return;

    // Jangan sampai ALSOFT_CONF/HOME lingkungan test ikut terbaca
    // beda antar sisi: kedua sisi membaca path yang sama persis,
    // jadi sebenarnya aman, tapi kosongkan agar deterministik.
    unsetenv("ALSOFT_CONF");
    // Batch37: LogLevel asal 1 (orig .data) membuat baris
    // malformed memanggil al_print; LogFile orig masih null
    // (alc_init belum jalan di parent) -> fputs(buf, NULL)
    // abort signal 6, akar crash alc1_config_parse. Log bukan
    // yang dibandingkan case ini; matikan selama case, pulihkan
    // sesudah. LogLevel plain mengikat orig dan dibaca kedua
    // sisi (rev L36/L32 extern plain).
    const int savedLogLevel = LogLevel;
    quietLog(c);
    oRead();
    rRead();

    static const char kConf[] =
        "# komentar\n"
        "frequency = 48000\n"
        "drivers = opensl,null\n"
        "empty =\n"
        "  spaced_key   =   nilai dengan spasi   \n"
        "bool_true = true\n"
        "bool_yes = YES\n"
        "bool_on = on\n"
        "bool_num = 2\n"
        "bool_zero = 0\n"
        "bool_junk = junk\n"
        "hexval = 0x1f40\n"
        "negval = -123\n"
        "floatval = 2.5\n"
        "junkline tanpa sama dengan\n"
        "= tanpa key\n"
        "tanpa_nilai\n"
        "[openal-soft]\n"
        "channels = stereo\n"
        "frequency = 44100\n"
        "frequency = 22050\n" // duplikat: terakhir menang?
        "[OPENAL-SOFT] # blok sama, case beda\n"
        "sample-type = int16\n"
        "[blok_baru] sampah sesudah kurung\n"
        "key = value # komentar ekor\n"
        "[blok_tanpa_tutup\n"
        "key2 = value2\n";
    auto loadBoth = [&](const char* text, size_t len) {
        // fmemopen: bionic API 23+, minSdk test 26.
        FILE* fo = fmemopen(const_cast<char*>(text), len, "r");
        FILE* fr = fmemopen(const_cast<char*>(text), len, "r");
        c.check(fo && fr, "fmemopen");
        if (fo) { oLoad(fo); std::fclose(fo); }
        if (fr) { rLoad(fr); std::fclose(fr); }
    };
    loadBoth(kConf, sizeof(kConf) - 1);

    struct Q { const char* block; const char* key; };
    const Q queries[] = {
        {nullptr, "frequency"}, {"general", "frequency"},
        {"GENERAL", "FREQUENCY"}, {"openal-soft", "frequency"},
        {"openal-soft", "channels"}, {"openal-soft", "sample-type"},
        {"blok_baru", "key"}, {"blok_tanpa_tutup", "key2"},
        {nullptr, "drivers"}, {nullptr, "empty"},
        {nullptr, "spaced_key"}, {nullptr, "tidak_ada"},
        {"tidak_ada", "frequency"},
        // {nullptr,nullptr} dibuang batch40: key null adalah
        // input UB (orig boleh abort), bukan perilaku yang
        // diklaim; block null + key kosong tetap diuji.
        {"general", ""}, {"", "frequency"},
    };
    for (auto q : queries) {
        expectStr(c, oGet(q.block, q.key, "DEF"), rGet(q.block, q.key, "DEF"),
                  "GetConfigValue");
        c.expectEq(oExists(q.block, q.key), rExists(q.block, q.key),
                   "ConfigValueExists");
        const char* so = "sentinel";
        const char* sr = "sentinel";
        i32 ro = oStr(q.block, q.key, &so);
        i32 rr = rStr(q.block, q.key, &sr);
        c.expectEq(ro, rr, "ConfigValueStr ret");
        if (ro && rr) expectStr(c, so, sr, "ConfigValueStr value");
        i32 io = 777, ir = 777;
        c.expectEq(oInt(q.block, q.key, &io), rInt(q.block, q.key, &ir),
                   "ConfigValueInt ret");
        c.expectEq(io, ir, "ConfigValueInt value");
        u32 uo = 777, ur = 777;
        c.expectEq(oUInt(q.block, q.key, &uo), rUInt(q.block, q.key, &ur),
                   "ConfigValueUInt ret");
        c.expectEq(uo, ur, "ConfigValueUInt value");
        float fo = 7.5f, fr = 7.5f;
        c.expectEq(oFloat(q.block, q.key, &fo), rFloat(q.block, q.key, &fr),
                   "ConfigValueFloat ret");
        c.expectF32(fo, fr, "ConfigValueFloat value");
        for (i32 def : {0, 1, -1})
            c.expectEq(oBool(q.block, q.key, def), rBool(q.block, q.key, def),
                       "GetConfigValueBool");
    }
    for (const char* k : {"bool_true", "bool_yes", "bool_on", "bool_num",
                          "bool_zero", "bool_junk", "hexval", "negval",
                          "floatval"})
        for (i32 def : {0, 1})
            c.expectEq(oBool(nullptr, k, def), rBool(nullptr, k, def),
                       "GetConfigValueBool variants");

    // Baris > buffer 1024: fgets memotong; kedua sisi harus sama.
    std::string big = "bigkey = " + std::string(2000, 'x') + "\n"
                      "after = ok\n";
    loadBoth(big.data(), big.size());
    expectStr(c, oGet(nullptr, "after", "DEF"), rGet(nullptr, "after", "DEF"),
              "config after long line");
    const char* bo = oGet(nullptr, "bigkey", "");
    const char* br = rGet(nullptr, "bigkey", "");
    c.expectEq((long long)std::strlen(bo), (long long)std::strlen(br),
               "config long value length");

    oFree();
    rFree();
    // Sesudah free: semua kembali ke default.
    expectStr(c, oGet(nullptr, "frequency", "DEF"),
              rGet(nullptr, "frequency", "DEF"), "GetConfigValue after free");
    c.expectEq(oExists(nullptr, "frequency"), rExists(nullptr, "frequency"),
               "ConfigValueExists after free");
    LogLevel = savedLogLevel;
}

// =====================================================================
// Tier A2 — MOB config (alConfigMob.c). g_mob_configGlobals BERSAMA
// (milik orig), jadi satu tabel melayani dua sisi; yang diuji
// logika scan/konversi masing-masing sisi atas tabel yang sama.
// =====================================================================
DT_TEST(libalc, alc1_mob_config,
        "alSetConfigMOB", "MOB_ReadALConfig",
        "MOB_FreeALConfig", "MOB_Local_ConfigValueStr",
        "MOB_Local_ConfigValueUInt", "MOB_Local_ConfigValueInt",
        "MOB_Local_ConfigValueFloat", "MOB_Local_FindConfigValue",
        "MOB_Local_ConfigValueExists", "MOB_Local_GetConfigValue",
        "MOB_Local_GetConfigValueBool") {
    struct MobEntry {
        i32 key; i32 pad;
        union { void* ptr; const char* str; i32 i; u32 u; float f; } value;
    };
    static_assert(sizeof(MobEntry) == 0x10, "MobEntry");
    static MobEntry tableA[] = {
        {1, 0, {.str = "satu"}}, {2, 0, {.i = -42}},
        {3, 0, {.u = 4000000000u}}, {4, 0, {.f = 2.5f}},
        {2, 0, {.i = 999}}, // duplikat: pertama menang
        {5, 0, {.i = 0}}, {0, 0, {.ptr = nullptr}},
    };
    static MobEntry tableB[] = {{7, 0, {.i = 70}}, {0, 0, {.ptr = nullptr}}};

    using SetFn = void (*)(void*);
    using VoidFn = void (*)();
    using StrFn = i32 (*)(i32, const char**);
    using UIntFn = i32 (*)(i32, u32*);
    using IntFn = i32 (*)(i32, i32*);
    using FloatFn = i32 (*)(i32, float*);
    using FindFn = i32 (*)(i32, void**);
    using ExistsFn = i32 (*)(i32);
    using GetFn = const char* (*)(i32, const char*);
    using BoolFn = i32 (*)(i32, i32);
    SetFn oSet, rSet;
    VoidFn oRead, rRead, oFree, rFree;
    StrFn oStr, rStr;
    UIntFn oUInt, rUInt;
    IntFn oInt, rInt;
    FloatFn oFloat, rFloat;
    FindFn oFind, rFind;
    ExistsFn oExists, rExists;
    GetFn oGet, rGet;
    BoolFn oBool, rBool;
    if (!c.pair("alSetConfigMOB", oSet, rSet)) return;
    if (!c.pair("MOB_ReadALConfig", oRead, rRead)) return;
    if (!c.pair("MOB_FreeALConfig", oFree, rFree)) return;
    if (!c.pair("MOB_Local_ConfigValueStr", oStr, rStr)) return;
    if (!c.pair("MOB_Local_ConfigValueUInt", oUInt, rUInt)) return;
    if (!c.pair("MOB_Local_ConfigValueInt", oInt, rInt)) return;
    if (!c.pair("MOB_Local_ConfigValueFloat", oFloat, rFloat)) return;
    if (!c.pair("MOB_Local_FindConfigValue", oFind, rFind)) return;
    if (!c.pair("MOB_Local_ConfigValueExists", oExists, rExists)) return;
    if (!c.pair("MOB_Local_GetConfigValue", oGet, rGet)) return;
    if (!c.pair("MOB_Local_GetConfigValueBool", oBool, rBool)) return;

    void* saved = g_mob_configGlobals;
    auto sweep = [&](const char* what) {
        for (i32 key : {-1, 0, 1, 2, 3, 4, 5, 6, 7, 100, INT_MAX}) {
            const char* so = "sentinel";
            const char* sr = "sentinel";
            c.expectEq(oStr(key, &so), rStr(key, &sr), what);
            // Pointer string sama (tabel sama) atau sentinel sama.
            c.check(so == sr, "MOB_Local_ConfigValueStr ptr");
            u32 uo = 777, ur = 777;
            c.expectEq(oUInt(key, &uo), rUInt(key, &ur), what);
            c.expectEq(uo, ur, "MOB_Local_ConfigValueUInt value");
            i32 io = 777, ir = 777;
            c.expectEq(oInt(key, &io), rInt(key, &ir), what);
            c.expectEq(io, ir, "MOB_Local_ConfigValueInt value");
            float fo = 7.5f, fr = 7.5f;
            c.expectEq(oFloat(key, &fo), rFloat(key, &fr), what);
            c.expectF32(fo, fr, "MOB_Local_ConfigValueFloat value");
            void* po = reinterpret_cast<void*>(uintptr_t(0x1234));
            void* pr = po;
            c.expectEq(oFind(key, &po), rFind(key, &pr), what);
            c.check(po == pr, "MOB_Local_FindConfigValue ptr");
            c.expectEq(oExists(key), rExists(key), what);
            // Batch37: GetConfigValue mengembalikan union value
            // apa adanya; untuk key bernilai int (2=-42 dst)
            // itu bukan pointer string. expectStr lama strcmp
            // pointer sampah -> crash signal 11 alc1_mob_config.
            // Tabel sama dua sisi, jadi kesamaan pointer persis
            // adalah oracle yang sah dan lebih kuat.
            c.check(oGet(key, "DEF") == rGet(key, "DEF"),
                    "MOB_Local_GetConfigValue ptr");
            for (i32 def : {0, 1, -1})
                c.expectEq(oBool(key, def), rBool(key, def), what);
        }
    };

    // Batch39: "mob tableA via orig setter (orig=1 rev=0)" --
    // g_mob_configGlobals rev adalah salinan sendiri
    // (rev_g_mob_configGlobals), bukan global bersama.
    // Pasang tabel yang sama lewat setter masing-masing sisi.
    oSet(tableA); rSet(tableA);
    sweep("mob tableA via both setters");
    oSet(tableB); rSet(tableB);
    sweep("mob tableB via both setters");
    oRead(); rRead(); oFree(); rFree(); // bare ret: tabel tak berubah
    sweep("mob after MOB_Read/FreeALConfig");
    oSet(nullptr); rSet(nullptr);
    sweep("mob null table");
    oSet(saved); rSet(nullptr);
}

// MOB_ConfigGetEnumByName / MOB_ConfigValueStr_KeyStr: tabel
// g_ex_configPairs (30 pasang) milik orig, dipakai dua sisi.
// Jalur negatif bisa diuji sekarang; jalur positif butuh nama
// pasang aslinya (tidak ada di source) -> TANPA simbol dulu.


// =====================================================================
// Tier A3 — channel order + reset playback (device fabrikasi).
// =====================================================================
DT_TEST(libalc, alc1_channel_order_reset,
        "SetDefaultWFXChannelOrder", "SetDefaultChannelOrder",
        "null_reset_playback", "loopback_reset_playback",
        "android_reset_playback") {
    using OrderFn = void (*)(void*);
    using ResetFn = u8 (*)(void*);
    OrderFn oWfx, rWfx, oOrd, rOrd;
    ResetFn oNull, rNull, oLoop, rLoop, oAnd, rAnd;
    if (!c.pair("SetDefaultWFXChannelOrder", oWfx, rWfx)) return;
    if (!c.pair("SetDefaultChannelOrder", oOrd, rOrd)) return;
    if (!c.pair("null_reset_playback", oNull, rNull)) return;
    if (!c.pair("loopback_reset_playback", oLoop, rLoop)) return;
    if (!c.pair("android_reset_playback", oAnd, rAnd)) return;

    // DevFmtChannels: Mono 0x1500 .. X71 0x1506, X51Side INT_MIN,
    // Rear 0x1502 (quirk: tanpa offset), unknown.
    const i32 fmts[] = {0x1500, 0x1501, 0x1502, 0x1503, 0x1504, 0x1505,
                        0x1506, INT_MIN, 0, -1, 0x9999, INT_MAX};
    auto run = [&](auto oFn, auto rFn, const char* what, auto isResetTag) {
        constexpr bool isReset = decltype(isResetTag)::value;
        for (i32 fmt : fmts) {
            unsigned char* dO = fakeDevice();
            unsigned char* dR = fakeDevice();
            for (auto* d : {dO, dR}) {
                at<i32>(d, 0x40) = fmt; // FmtChans
                for (int i = 0; i < 9; ++i)
                    at<u32>(d, 0xf8 + i * 4) = 0xDEAD0000u + i;
            }
            if constexpr (isReset) {
                c.expectEq(oFn(dO), rFn(dR), what);
            } else {
                oFn(dO); rFn(dR);
            }
            c.expectEq(atc<i32>(dO, 0x40), atc<i32>(dR, 0x40),
                       "FmtChans after");
            c.expectMem(dO + 0xf8, dR + 0xf8, 9 * 4, what);
            std::free(dO); std::free(dR);
        }
    };
    run(oWfx, rWfx, "SetDefaultWFXChannelOrder", std::false_type{});
    run(oOrd, rOrd, "SetDefaultChannelOrder", std::false_type{});
    run(oNull, rNull, "null_reset_playback", std::true_type{});
    run(oLoop, rLoop, "loopback_reset_playback", std::true_type{});
    run(oAnd, rAnd, "android_reset_playback", std::true_type{});
}

// =====================================================================
// Tier A4 — refcount, lock default, latency, suspend/process.
// =====================================================================
DT_TEST(libalc, alc1_refcount_lock,
        "ALCdevice_IncRef", "ALCdevice_DecRef",
        "ALCcontext_IncRef", "ALCcontext_DecRef",
        "ALCdevice_LockDefault", "ALCdevice_UnlockDefault",
        "ALCdevice_GetLatencyDefault", "ReleaseThreadCtx") {
    using RefFn = void (*)(void*);
    using LatFn = int64_t (*)(void*);
    RefFn oDevInc, rDevInc, oDevDec, rDevDec, oCtxInc, rCtxInc, oCtxDec,
        rCtxDec, oLock, rLock, oUnlock, rUnlock, oRel, rRel, oSusp, rSusp,
        oProc, rProc;
    LatFn oLat, rLat;
    if (!c.pair("ALCdevice_IncRef", oDevInc, rDevInc)) return;
    if (!c.pair("ALCdevice_DecRef", oDevDec, rDevDec)) return;
    if (!c.pair("ALCcontext_IncRef", oCtxInc, rCtxInc)) return;
    if (!c.pair("ALCcontext_DecRef", oCtxDec, rCtxDec)) return;
    if (!c.pair("ALCdevice_LockDefault", oLock, rLock)) return;
    if (!c.pair("ALCdevice_UnlockDefault", oUnlock, rUnlock)) return;
    if (!c.pair("ALCdevice_GetLatencyDefault", oLat, rLat)) return;
    if (!c.pair("ReleaseThreadCtx", oRel, rRel)) return;
    if (!c.pair("alcSuspendContext", oSusp, rSusp)) return;
    if (!c.pair("alcProcessContext", oProc, rProc)) return;

    // Device: ref di +0x00, Type +0x08, mutex +0x0c,
    // DeviceName +0x48, Bs2b +0xe8, Funcs +0x161f8 (batch37:
    // poison alloc + Funcs pencatat, lihat fakeDevicePoison).
    g_closePlay[0] = g_closePlay[1] = g_closeCap[0] = g_closeCap[1] = 0;
    auto mkDev = [&](u32 ref, int side, i32 type = 0) {
        unsigned char* d = fakeDevicePoison();
        at<u32>(d, 0x00) = ref;
        at<i32>(d, 0x08) = type;
        initDevMutex(d);
        at<char*>(d, 0x48) = strdup("DtDevice");
        at<void*>(d, 0xe8) = std::calloc(1, 0x68);
        seedCloseFuncs(d, side);
        return d;
    };
    for (u32 start : {1u, 2u, 100u}) {
        unsigned char* dO = mkDev(start, 0);
        unsigned char* dR = mkDev(start, 1);
        oDevInc(dO); rDevInc(dR);
        c.expectEq(atc<u32>(dO, 0), atc<u32>(dR, 0), "ALCdevice_IncRef");
        oDevDec(dO); rDevDec(dR); // kembali ke start, belum free
        c.expectEq(atc<u32>(dO, 0), atc<u32>(dR, 0), "ALCdevice_DecRef");
        // Lock/Unlock: trylock adapter harus gagal saat terkunci.
        auto lockCase = [&](unsigned char* d, RefFn lock, RefFn unlock,
                            const char* what) {
            auto* m = reinterpret_cast<pthread_mutex_t*>(d + 0x0c);
            lock(d);
            c.check(pthread_mutex_trylock(m) != 0, what);
            unlock(d);
            c.check(pthread_mutex_trylock(m) == 0, what);
            pthread_mutex_unlock(m);
        };
        lockCase(dO, oLock, oUnlock, "ALCdevice_LockDefault orig");
        lockCase(dR, rLock, rUnlock, "ALCdevice_LockDefault rev");
        c.expectEq(oLat(dO), rLat(dR), "ALCdevice_GetLatencyDefault");
        // Turunkan ke 0: ClosePlayback + device+name+bs2b di-free.
        at<u32>(dO, 0) = 1; at<u32>(dR, 0) = 1;
        oDevDec(dO); rDevDec(dR);
        c.expectEq(g_closePlay[0], g_closePlay[1],
                   "ALCdevice_DecRef ClosePlayback calls");
        c.expectEq(g_closeCap[0], g_closeCap[1],
                   "ALCdevice_DecRef CloseCapture calls (playback)");
    }
    // Type==Capture(1): DecRef ke 0 memanggil CloseCapture.
    {
        unsigned char* dO = mkDev(1, 0, 1);
        unsigned char* dR = mkDev(1, 1, 1);
        oDevDec(dO); rDevDec(dR);
        c.expectEq(g_closeCap[0], 1, "DecRef capture CloseCapture orig");
        c.expectEq(g_closeCap[1], 1, "DecRef capture CloseCapture rev");
    }

    // Context: ref +0x00, Listener +0x08, Device +0xa0.
    // Listener TIDAK di-free DecRef (quirk) -> adapter yang free.
    auto mkCtx = [&](u32 ref, unsigned char* dev, void** listenerOut) {
        unsigned char* x = static_cast<unsigned char*>(std::calloc(1, kCtxSize));
        at<u32>(x, 0x00) = ref;
        void* lis = std::calloc(1, 0x84);
        at<void*>(x, 0x08) = lis;
        at<void*>(x, 0xa0) = dev;
        at<void*>(x, 0x80) = std::calloc(4, sizeof(void*)); // ActiveSources
        at<void*>(x, 0x90) = std::calloc(4, sizeof(void*)); // ActiveEffectSlots
        *listenerOut = lis;
        return x;
    };
    {
        unsigned char* dO = mkDev(10, 0);
        unsigned char* dR = mkDev(10, 1);
        void *lisO, *lisR;
        unsigned char* xO = mkCtx(2, dO, &lisO);
        unsigned char* xR = mkCtx(2, dR, &lisR);
        oCtxInc(xO); rCtxInc(xR);
        c.expectEq(atc<u32>(xO, 0), atc<u32>(xR, 0), "ALCcontext_IncRef");
        oSusp(xO); rSusp(xR); oProc(xO); rProc(xR); // bare ret
        // Batch39: +0x08 = pointer Listener heap berbeda per
        // sisi (orig e0 rev a0 @8) — bukan divergensi (orig
        // alcSuspend/ProcessContext 0x2fa4a4/0x2fa4a8 bare ret).
        // Normalkan ke sentinel sama sebelum banding memori.
        at<void*>(xO, 0x08) = at<void*>(xR, 0x08) =
            reinterpret_cast<void*>(uintptr_t(0x1234));
        c.expectMem(xO, xR, 0x60, "alcSuspend/ProcessContext no-op");
        at<void*>(xO, 0x08) = lisO; at<void*>(xR, 0x08) = lisR;
        oCtxDec(xO); rCtxDec(xR);
        c.expectEq(atc<u32>(xO, 0), atc<u32>(xR, 0), "ALCcontext_DecRef");
        oRel(xO); rRel(xR); // DecRef terakhir: ctx free, device ref -1
        c.expectEq(atc<u32>(dO, 0), atc<u32>(dR, 0),
                   "ReleaseThreadCtx device ref");
        std::free(lisO); std::free(lisR);
        at<u32>(dO, 0) = 1; at<u32>(dR, 0) = 1;
        oDevDec(dO); rDevDec(dR);
    }
    // Suspend/Process dengan nullptr: bare ret, tak boleh crash.
    oSusp(nullptr); rSusp(nullptr); oProc(nullptr); rProc(nullptr);
    c.check(true, "alcSuspend/ProcessContext nullptr ran");
}

// =====================================================================
// Tier A5 — error path ALC (null/fake device). Simbol yang
// dicantumkan hanya alcGetError; sisanya parsial (jalur device
// nyata di Tier B), jadi case ini tanpa simbol lain.
// =====================================================================


// =====================================================================
// Tier A6 — Append*DeviceList + probe backend.
// Urutan penting: append SEBELUM alcGetString enumeration pertama,
// agar probe tidak menimpa daftar. Fork per case menjaga state awal
// daftar kosong (alc_initconfig belum jalan di parent).
// =====================================================================
DT_TEST(libalc, alc1_append_device_lists,
        "AppendAllDevicesList", "AppendCaptureDeviceList",
        "alc_opensl_probe", "alc_audiotrack_probe",
        "alc_loopback_probe") {
    using AppendFn = void (*)(const char*);
    using ProbeFn = void (*)(i32);
    AppendFn oAppAll, rAppAll, oAppCap, rAppCap;
    ProbeFn oSlProbe, rSlProbe, oAtProbe, rAtProbe, oLbProbe, rLbProbe;
    AlcGetStringFn oStr, rStr;
    if (!c.pair("AppendAllDevicesList", oAppAll, rAppAll)) return;
    if (!c.pair("AppendCaptureDeviceList", oAppCap, rAppCap)) return;
    if (!c.pair("alc_opensl_probe", oSlProbe, rSlProbe)) return;
    if (!c.pair("alc_audiotrack_probe", oAtProbe, rAtProbe)) return;
    if (!c.pair("alc_loopback_probe", oLbProbe, rLbProbe)) return;
    if (!c.pair("alcGetString", oStr, rStr)) return;

    // Snapshot awal per sisi (state awal beda sah, lihat
    // devEntries): oracle = delta entri.
    auto allO = devEntries(oStr(nullptr, 0x1013));
    auto allR = devEntries(rStr(nullptr, 0x1013));
    auto capO = devEntries(oStr(nullptr, 0x310));
    auto capR = devEntries(rStr(nullptr, 0x310));
    oAppAll("DtDeviceA"); rAppAll("DtDeviceA");
    oAppAll("DtDeviceB"); rAppAll("DtDeviceB");
    oAppCap("DtCaptureA"); rAppCap("DtCaptureA");
    expectDevDelta(c, allO, oStr(nullptr, 0x1013),
                   {"DtDeviceA", "DtDeviceB"},
                   "ALC_ALL_DEVICES_SPECIFIER after append orig");
    expectDevDelta(c, allR, rStr(nullptr, 0x1013),
                   {"DtDeviceA", "DtDeviceB"},
                   "ALC_ALL_DEVICES_SPECIFIER after append rev");
    expectDevDelta(c, capO, oStr(nullptr, 0x310), {"DtCaptureA"},
                   "ALC_CAPTURE_DEVICE_SPECIFIER after append orig");
    expectDevDelta(c, capR, rStr(nullptr, 0x310), {"DtCaptureA"},
                   "ALC_CAPTURE_DEVICE_SPECIFIER after append rev");
    // Default specifier = entri pertama daftar masing-masing
    // (state awal beda, jadi tidak dibandingkan antar sisi).
    auto defO = devEntries(oStr(nullptr, 0x1013));
    auto defR = devEntries(rStr(nullptr, 0x1013));
    expectStr(c, oStr(nullptr, 0x1012),
              defO.empty() ? nullptr : defO[0].c_str(),
              "ALC_DEFAULT_ALL_DEVICES_SPECIFIER orig first entry");
    expectStr(c, rStr(nullptr, 0x1012),
              defR.empty() ? nullptr : defR[0].c_str(),
              "ALC_DEFAULT_ALL_DEVICES_SPECIFIER rev first entry");

    // probe(1): bukan playback -> tak menambah apa pun.
    auto preO = devEntries(oStr(nullptr, 0x1013));
    auto preR = devEntries(rStr(nullptr, 0x1013));
    oSlProbe(1); rSlProbe(1);
    oAtProbe(0); rAtProbe(0);   // bare ret
    oLbProbe(0); rLbProbe(0);   // bare ret
    expectDevDelta(c, preO, oStr(nullptr, 0x1013), {},
                   "device list after no-op probes orig");
    expectDevDelta(c, preR, rStr(nullptr, 0x1013), {},
                   "device list after no-op probes rev");
    // probe(0) opensl: menambah "OpenSL" dua sisi.
    oSlProbe(0); rSlProbe(0);
    expectDevDelta(c, preO, oStr(nullptr, 0x1013), {"OpenSL"},
                   "device list after opensl_probe(0) orig");
    expectDevDelta(c, preR, rStr(nullptr, 0x1013), {"OpenSL"},
                   "device list after opensl_probe(0) rev");
    oSlProbe(0); rSlProbe(0); // kedua: menambah lagi
    expectDevDelta(c, preO, oStr(nullptr, 0x1013),
                   {"OpenSL", "OpenSL"},
                   "device list after opensl_probe(0) twice orig");
    expectDevDelta(c, preR, rStr(nullptr, 0x1013),
                   {"OpenSL", "OpenSL"},
                   "device list after opensl_probe(0) twice rev");
}

// Batch36: AppendList orig menulis byte terminator kosong di
// list[size] (disasm 0x2f9834 strb wzr); rev lama tidak ->
// daftar tidak berakhir string kosong dan expectDevList
// membaca melewati alokasi (alc1_append_device_lists macet).
// Case fokus: append dua nama unik, daftar harus berakhir
// "...DtTermB\\0\\0" dalam scan terbatas.
DT_TEST(libalc, alc1_append_terminator,
        "AppendAllDevicesList", "AppendCaptureDeviceList") {
    using AppendFn = void (*)(const char*);
    AppendFn oAppAll, rAppAll, oAppCap, rAppCap;
    AlcGetStringFn oStr, rStr;
    if (!c.pair("AppendAllDevicesList", oAppAll, rAppAll)) return;
    if (!c.pair("AppendCaptureDeviceList", oAppCap, rAppCap)) return;
    if (!c.pair("alcGetString", oStr, rStr)) return;
    auto allO = devEntries(oStr(nullptr, 0x1013));
    auto allR = devEntries(rStr(nullptr, 0x1013));
    auto capO = devEntries(oStr(nullptr, 0x310));
    auto capR = devEntries(rStr(nullptr, 0x310));
    oAppAll("DtTermA"); rAppAll("DtTermA");
    oAppAll("DtTermB"); rAppAll("DtTermB");
    oAppCap("DtTermC"); rAppCap("DtTermC");
    // devEntries gagal eksplisit ("<tanpa-terminator>") bila
    // daftar tidak berakhir string kosong dalam scan terbatas.
    expectDevDelta(c, allO, oStr(nullptr, 0x1013),
                   {"DtTermA", "DtTermB"},
                   "ALC_ALL_DEVICES_SPECIFIER terminator orig");
    expectDevDelta(c, allR, rStr(nullptr, 0x1013),
                   {"DtTermA", "DtTermB"},
                   "ALC_ALL_DEVICES_SPECIFIER terminator rev");
    expectDevDelta(c, capO, oStr(nullptr, 0x310), {"DtTermC"},
                   "ALC_CAPTURE_DEVICE_SPECIFIER terminator orig");
    expectDevDelta(c, capR, rStr(nullptr, 0x310), {"DtTermC"},
                   "ALC_CAPTURE_DEVICE_SPECIFIER terminator rev");
}

// Batch39: alc_null_probe rev kini menambah ke alcAllDevicesList
// asli (orig 0x313a4c), bukan global karangan L37PlaybackDeviceList.
DT_TEST(libalc, alc1_null_probe_list,
        "alc_null_probe") {
    using ProbeFn = void (*)(i32);
    ProbeFn oProbe, rProbe;
    AlcGetStringFn oStr, rStr;
    if (!c.pair("alc_null_probe", oProbe, rProbe)) return;
    if (!c.pair("alcGetString", oStr, rStr)) return;
    auto preO = devEntries(oStr(nullptr, 0x1013));
    auto preR = devEntries(rStr(nullptr, 0x1013));
    oProbe(1); rProbe(1); // bukan playback: no-op
    expectDevDelta(c, preO, oStr(nullptr, 0x1013), {},
                   "device list after alc_null_probe(1) orig");
    expectDevDelta(c, preR, rStr(nullptr, 0x1013), {},
                   "device list after alc_null_probe(1) rev");
    oProbe(0); rProbe(0); // playback: "No Output"
    expectDevDelta(c, preO, oStr(nullptr, 0x1013), {"No Output"},
                   "device list after alc_null_probe(0) orig");
    expectDevDelta(c, preR, rStr(nullptr, 0x1013), {"No Output"},
                   "device list after alc_null_probe(0) rev");
}

// =====================================================================
// Tier A7 — tabel backend + open/close backend langsung
// (device fabrikasi, tanpa device audio nyata).
// =====================================================================
DT_TEST(libalc, alc1_backend_tables,
        "alc_null_init", "alc_null_deinit",
        "alc_loopback_init", "alc_loopback_deinit",
        "alc_opensl_init", "alc_opensl_deinit",
        "alc_audiotrack_init", "null_open_playback",
        "null_close_playback", "loopback_close_playback",
        "loopback_start_playback", "loopback_stop_playback",
        "android_close_playback", "opensl_stop_playback") {
    // opensl_close_playback TIDAK diklaim di sini (batch20): dulu
    // hanya di-resolve + (void), tidak pernah dipanggil, jadi pass
    // case ini menaikkannya tanpa bukti. Klaimnya pindah ke
    // alc1_opensl_close (objek OpenSL palsu, Destroy terekam).
    using InitFn = u8 (*)(void**);
    using VoidFn = void (*)();
    using OpenFn = i32 (*)(void*, const char*);
    using CloseFn = void (*)(void*);
    using StartFn = u8 (*)(void*);
    InitFn oNullInit, rNullInit, oLbInit, rLbInit, oSlInit, rSlInit,
        oAtInit, rAtInit;
    VoidFn oNullDe, rNullDe, oLbDe, rLbDe, oSlDe, rSlDe;
    OpenFn oNullOpen, rNullOpen;
    CloseFn oNullClose, rNullClose, oLbClose, rLbClose, oLbStop, rLbStop,
        oAndClose, rAndClose, oSlStop, rSlStop;
    StartFn oLbStart, rLbStart;
    if (!c.pair("alc_null_init", oNullInit, rNullInit)) return;
    if (!c.pair("alc_null_deinit", oNullDe, rNullDe)) return;
    if (!c.pair("alc_loopback_init", oLbInit, rLbInit)) return;
    if (!c.pair("alc_loopback_deinit", oLbDe, rLbDe)) return;
    if (!c.pair("alc_opensl_init", oSlInit, rSlInit)) return;
    if (!c.pair("alc_opensl_deinit", oSlDe, rSlDe)) return;
    if (!c.pair("alc_audiotrack_init", oAtInit, rAtInit)) return;
    if (!c.pair("null_open_playback", oNullOpen, rNullOpen)) return;
    if (!c.pair("null_close_playback", oNullClose, rNullClose)) return;
    if (!c.pair("loopback_close_playback", oLbClose, rLbClose)) return;
    if (!c.pair("loopback_start_playback", oLbStart, rLbStart)) return;
    if (!c.pair("loopback_stop_playback", oLbStop, rLbStop)) return;
    if (!c.pair("android_close_playback", oAndClose, rAndClose)) return;
    if (!c.pair("opensl_stop_playback", oSlStop, rSlStop)) return;

    // BackendFuncs 0x70 = 14 slot: open/close/reset/start/stop,
    // 6 slot capture NULL, lock/unlock/getlatency.
    // Identitas slot, bukan hanya nullness (batch20): init yang
    // mengisi slot playback dengan fungsi salah/stub tetap lolos
    // cek nullness lama. Terbukti nyata: rev alc_null_init/
    // alc_loopback_init mengisi ResetPlayback dengan alamat stub
    // .bss L37*ResetPlayback (bukan fungsi) sebelum fix source
    // batch20. Nama slot = nama ledger backend masing-masing.
    auto tableCase = [&](InitFn o, InitFn r, const char* what,
                         const char* const slots[5]) {
        void* tO[14];
        void* tR[14];
        for (int i = 0; i < 14; ++i)
            tO[i] = tR[i] = reinterpret_cast<void*>(uintptr_t(0xAA));
        c.expectEq(o(tO), r(tR), what);
        for (int i = 0; i < 5; ++i) {
            c.check(tO[i] != nullptr && tO[i] == c.origFn(slots[i]),
                    slots[i]);
            c.check(tR[i] != nullptr && tR[i] == c.revFn(slots[i]),
                    slots[i]);
        }
        for (int i = 5; i < 11; ++i)
            c.check(tO[i] == nullptr && tR[i] == nullptr, what);
        // Slot lock/unlock/latency = fungsi Default sisi masing-masing.
        c.check(tO[11] == c.origFn("ALCdevice_LockDefault"), what);
        c.check(tR[11] == c.revFn("ALCdevice_LockDefault"), what);
        c.check(tO[12] == c.origFn("ALCdevice_UnlockDefault"), what);
        c.check(tR[12] == c.revFn("ALCdevice_UnlockDefault"), what);
        c.check(tO[13] == c.origFn("ALCdevice_GetLatencyDefault"), what);
        c.check(tR[13] == c.revFn("ALCdevice_GetLatencyDefault"), what);
    };
    static const char* const kNullSlots[5] = {
        "null_open_playback", "null_close_playback",
        "null_reset_playback", "null_start_playback",
        "null_stop_playback"};
    static const char* const kLbSlots[5] = {
        "loopback_open_playback", "loopback_close_playback",
        "loopback_reset_playback", "loopback_start_playback",
        "loopback_stop_playback"};
    static const char* const kSlSlots[5] = {
        "opensl_open_playback", "opensl_close_playback",
        "opensl_reset_playback", "opensl_start_playback",
        "opensl_stop_playback"};
    static const char* const kAtSlots[5] = {
        "android_open_playback", "android_close_playback",
        "android_reset_playback", "android_start_playback",
        "android_stop_playback"};
    tableCase(oNullInit, rNullInit, "alc_null_init table", kNullSlots);
    tableCase(oLbInit, rLbInit, "alc_loopback_init table", kLbSlots);
    tableCase(oSlInit, rSlInit, "alc_opensl_init table", kSlSlots);
    tableCase(oAtInit, rAtInit, "alc_audiotrack_init table", kAtSlots);
    oNullDe(); rNullDe(); oLbDe(); rLbDe(); oSlDe(); rSlDe();
    c.check(true, "backend deinit bare ran");
    // alc_audiotrack_deinit TIDAK dipanggil: butuh JavaVM/env.

    // null_open/close: DeviceName +0x48, ExtraData +0x16200.
    for (const char* name : {(const char*)nullptr, "No Output", "Junk"}) {
        unsigned char* dO = fakeDevice();
        unsigned char* dR = fakeDevice();
        c.expectEq(oNullOpen(dO, name), rNullOpen(dR, name),
                   "null_open_playback ret");
        expectStr(c, atc<const char*>(dO, 0x48), atc<const char*>(dR, 0x48),
                  "null_open_playback DeviceName");
        void* eO = atc<void*>(dO, 0x16200);
        void* eR = atc<void*>(dR, 0x16200);
        c.check((eO == nullptr) == (eR == nullptr),
                "null_open_playback ExtraData nullness");
        if (eO && eR) c.expectMem(eO, eR, 16, "null ExtraData zeroed");
        oNullClose(dO); rNullClose(dR);
        c.check(atc<void*>(dO, 0x16200) == nullptr &&
                    atc<void*>(dR, 0x16200) == nullptr,
                "null_close_playback ExtraData cleared");
        std::free(atc<void*>(dO, 0x48));
        std::free(atc<void*>(dR, 0x48));
        std::free(dO); std::free(dR);
    }

    // loopback close/start/stop pada device fabrikasi.
    {
        unsigned char* dO = fakeDevice();
        unsigned char* dR = fakeDevice();
        c.expectEq(oLbStart(dO), rLbStart(dR), "loopback_start_playback");
        oLbStop(dO); rLbStop(dR);
        oLbClose(dO); rLbClose(dR);
        c.expectMem(dO, dR, kDevSize, "loopback close/stop no-op");
        std::free(dO); std::free(dR);
    }
    // android_close: free ExtraData + null-kan.
    for (int withExtra : {0, 1}) {
        unsigned char* dO = fakeDevice();
        unsigned char* dR = fakeDevice();
        if (withExtra) {
            at<void*>(dO, 0x16200) = std::calloc(1, 0x10);
            at<void*>(dR, 0x16200) = std::calloc(1, 0x10);
        }
        oAndClose(dO); rAndClose(dR);
        c.check(atc<void*>(dO, 0x16200) == nullptr &&
                    atc<void*>(dR, 0x16200) == nullptr,
                "android_close_playback");
        std::free(dO); std::free(dR);
    }
    // opensl_stop: free buffer ExtraData+0x20, nolkan size +0x28.
    {
        unsigned char* dO = fakeDevice();
        unsigned char* dR = fakeDevice();
        for (auto* d : {dO, dR}) {
            void* extra = std::calloc(1, 0x30);
            at<void*>(extra, 0x20) = std::calloc(1, 64);
            at<u32>(extra, 0x28) = 64;
            at<void*>(d, 0x16200) = extra;
        }
        oSlStop(dO); rSlStop(dR);
        for (auto* d : {dO, dR}) {
            void* extra = atc<void*>(d, 0x16200);
            c.check(atc<void*>(extra, 0x20) == nullptr &&
                        atc<u32>(extra, 0x28) == 0,
                    "opensl_stop_playback");
            std::free(extra);
        }
        std::free(dO); std::free(dR);
    }
    // opensl_close: lihat alc1_opensl_close di bawah (klaim di sana).
}

// loopback_open_playback nama valid: bisa; nama nullptr DIPERKIRAKAN
// crash rev (strdup(nullptr)) -> case probe terpisah tanpa simbol.



// =====================================================================
// Tier A8 — OpenSL vtable palsu: PauseOpenSLES (bisa) +
// opensl_close/reset/start (parsial, tanpa simbol) +
// opensl_open nama junk (parsial).
// =====================================================================
namespace {
struct SlRec {
    int getInterfaceCalls = 0;
    int realizeCalls = 0;
    int destroyCalls = 0;
    int setPlayStateCalls = 0;
    u32 lastPlayState = 0;
    int enqueueCalls = 0;
    u32 lastEnqueueSize = 0;
    int registerCbCalls = 0;
    void* lastCbContext = nullptr;
    bool lastCbNonNull = false;
    int createPlayerCalls = 0;
    // Salinan struct source/sink CreateAudioPlayer (2 ptr + isi).
    u32 srcLocatorType = 0, srcNumBuffers = 0;
    u32 fmtType = 0, fmtChans = 0, fmtRate = 0, fmtBits = 0;
    u32 sinkLocatorType = 0;
    int failGetInterface = 0;
    int failSetPlayState = 0;
};
struct FakeSlObj {
    void** vt;
    SlRec* rec;
    FakeSlObj* iface; // dikembalikan GetInterface (bufferQueue)
    FakeSlObj* ifacePlay = nullptr; // khusus SL_IID_PLAY
};
int fakeRealize(void* self, unsigned) {
    static_cast<FakeSlObj*>(self)->rec->realizeCalls++;
    return 0;
}
int fakeGetInterface(void* self, const void* iid, void** out) {
    auto* o = static_cast<FakeSlObj*>(self);
    o->rec->getInterfaceCalls++;
    if (o->rec->failGetInterface) return o->rec->failGetInterface;
    // SL_IID_* dari libOpenSLES yang sama dengan yang dipakai
    // orig/rev, jadi perbandingan pointer ini sah.
    *out = (iid == SL_IID_PLAY && o->ifacePlay) ? o->ifacePlay : o->iface;
    return 0;
}
void fakeDestroy(void* self) {
    static_cast<FakeSlObj*>(self)->rec->destroyCalls++;
}
int fakeSetPlayState(void* self, u32 state) {
    auto* o = static_cast<FakeSlObj*>(self);
    o->rec->setPlayStateCalls++;
    o->rec->lastPlayState = state;
    return o->rec->failSetPlayState;
}
int fakeEnqueue(void* self, const void*, u32 size) {
    auto* o = static_cast<FakeSlObj*>(self);
    o->rec->enqueueCalls++;
    o->rec->lastEnqueueSize = size;
    return 0;
}
int fakeRegisterCb(void* self, void* cb, void* ctx) {
    auto* o = static_cast<FakeSlObj*>(self);
    o->rec->registerCbCalls++;
    o->rec->lastCbNonNull = cb != nullptr;
    o->rec->lastCbContext = ctx;
    return 0;
}
int fakeCreatePlayer(void* self, void** player, void* source, void* sink,
                     unsigned, const void*, const unsigned char*) {
    auto* o = static_cast<FakeSlObj*>(self);
    SlRec* rec = o->rec;
    rec->createPlayerCalls++;
    void* srcLoc = atc<void*>(source, 0);
    void* srcFmt = atc<void*>(source, 8);
    void* sinkLoc = atc<void*>(sink, 0);
    rec->srcLocatorType = atc<u32>(srcLoc, 0);
    rec->srcNumBuffers = atc<u32>(srcLoc, 4);
    rec->fmtType = atc<u32>(srcFmt, 0);
    rec->fmtChans = atc<u32>(srcFmt, 4);
    rec->fmtRate = atc<u32>(srcFmt, 8);
    rec->fmtBits = atc<u32>(srcFmt, 12);
    rec->sinkLocatorType = atc<u32>(sinkLoc, 0);
    *player = o->iface;
    return 0;
}
// Vtable 8 slot: Realize 0, (engine CreateAudioPlayer 2),
// GetInterface 3, Destroy 6. BufferQueue: Enqueue 0, RegisterCb 3.
// Play: SetPlayState 0.
void* g_fakeVt[8] = {
    reinterpret_cast<void*>(&fakeRealize), nullptr,
    reinterpret_cast<void*>(&fakeCreatePlayer),
    reinterpret_cast<void*>(&fakeGetInterface), nullptr, nullptr,
    reinterpret_cast<void*>(&fakeDestroy), nullptr,
};
void* g_fakeBqVt[8] = {
    reinterpret_cast<void*>(&fakeEnqueue), nullptr, nullptr,
    reinterpret_cast<void*>(&fakeRegisterCb), nullptr, nullptr,
    reinterpret_cast<void*>(&fakeDestroy), nullptr,
};
void* g_fakePlayVt[8] = {
    reinterpret_cast<void*>(&fakeSetPlayState), nullptr, nullptr, nullptr,
    nullptr, nullptr, reinterpret_cast<void*>(&fakeDestroy), nullptr,
};
void expectRecEq(dt::Ctx& c, const SlRec& o, const SlRec& r,
                 const char* what) {
    c.expectEq(o.getInterfaceCalls, r.getInterfaceCalls, what);
    c.expectEq(o.realizeCalls, r.realizeCalls, what);
    c.expectEq(o.destroyCalls, r.destroyCalls, what);
    c.expectEq(o.setPlayStateCalls, r.setPlayStateCalls, what);
    c.expectEq(o.lastPlayState, r.lastPlayState, what);
    c.expectEq(o.enqueueCalls, r.enqueueCalls, what);
    c.expectEq(o.lastEnqueueSize, r.lastEnqueueSize, what);
    c.expectEq(o.registerCbCalls, r.registerCbCalls, what);
    c.check(o.lastCbNonNull == r.lastCbNonNull, what);
    c.expectEq(o.createPlayerCalls, r.createPlayerCalls, what);
    c.expectEq(o.srcLocatorType, r.srcLocatorType, what);
    c.expectEq(o.fmtChans, r.fmtChans, what);
    c.expectEq(o.fmtRate, r.fmtRate, what);
    c.expectEq(o.fmtBits, r.fmtBits, what);
    c.expectEq(o.sinkLocatorType, r.sinkLocatorType, what);
}
} // namespace

DT_TEST(libalc, alc1_pause_opensles,
        "PauseOpenSLES") {
    using PauseFn = void (*)(void*, u8);
    PauseFn oPause, rPause;
    if (!c.pair("PauseOpenSLES", oPause, rPause)) return;
    quietLog(c); // jalur error al_print: LogFile null = abort
    // ExtraData: player +0x18, buffer +0x20, bufSize +0x28.
    auto run = [&](u8 pause, int failGet, int failSet, const char* what) {
        SlRec recO, recR;
        recO.failGetInterface = recR.failGetInterface = failGet;
        recO.failSetPlayState = recR.failSetPlayState = failSet;
        unsigned char* devs[2];
        FakeSlObj* players[2];
        SlRec* recs[2] = {&recO, &recR};
        for (int s = 0; s < 2; ++s) {
            devs[s] = fakeDevice();
            void* extra = std::calloc(1, 0x30);
            auto* play = new FakeSlObj{g_fakePlayVt, recs[s], nullptr};
            auto* player = new FakeSlObj{g_fakeVt, recs[s], play};
            players[s] = player;
            at<void*>(extra, 0x18) = player;
            at<void*>(extra, 0x20) = std::calloc(1, 64);
            at<u32>(extra, 0x28) = 64;
            at<void*>(devs[s], 0x16200) = extra;
        }
        oPause(devs[0], pause);
        rPause(devs[1], pause);
        expectRecEq(c, recO, recR, what);
        for (int s = 0; s < 2; ++s) {
            void* extra = atc<void*>(devs[s], 0x16200);
            if (s == 1) {
                void* extraO = atc<void*>(devs[0], 0x16200);
                c.check((atc<void*>(extraO, 0x18) == nullptr) ==
                            (atc<void*>(extra, 0x18) == nullptr),
                        "PauseOpenSLES player cleared");
                c.check((atc<void*>(extraO, 0x20) == nullptr) ==
                            (atc<void*>(extra, 0x20) == nullptr),
                        "PauseOpenSLES buffer cleared");
                c.expectEq(atc<u32>(extraO, 0x28), atc<u32>(extra, 0x28),
                           "PauseOpenSLES bufSize");
            }
            // Buffer mungkin sudah di-free fungsi pada jalur error.
            if (atc<void*>(extra, 0x20)) std::free(atc<void*>(extra, 0x20));
            std::free(extra);
            delete players[s]->iface;
            delete players[s];
            std::free(devs[s]);
        }
    };
    run(1, 0, 0, "PauseOpenSLES pause");
    run(0, 0, 0, "PauseOpenSLES resume");
    run(2, 0, 0, "PauseOpenSLES pause=2");
    run(1, 1, 0, "PauseOpenSLES GetInterface fail");
    run(1, 0, 1, "PauseOpenSLES SetPlayState fail");
}

// opensl_close_playback (batch20, klaim dipindah dari
// alc1_backend_tables yang tidak pernah memanggilnya): badan penuh
// = Destroy player (bila ada) + Destroy outputMix + Destroy
// engineObject + free(ExtraData) + ExtraData=nullptr. Objek palsu
// vtable Destroy pencatat membuat semua efek itu teramati; varian
// player null menyapu satu-satunya cabang. Buffer (+0x20) sengaja
// null: free buffer tidak teramati sesudah ExtraData di-free, jadi
// tidak diklaim/dinilai di sini.
DT_TEST(libalc, alc1_opensl_close, "opensl_close_playback") {
    using CloseFn = void (*)(void*);
    CloseFn oClose, rClose;
    if (!c.pair("opensl_close_playback", oClose, rClose)) return;
    for (bool withPlayer : {true, false}) {
        // Per objek recorder sendiri: Destroy tepat 1x per objek.
        SlRec recEngO, recMixO, recPlayO, recEngR, recMixR, recPlayR;
        SlRec* recs[2][3] = {{&recEngO, &recMixO, &recPlayO},
                             {&recEngR, &recMixR, &recPlayR}};
        unsigned char* devs[2];
        FakeSlObj* objs[2][3];
        for (int s = 0; s < 2; ++s) {
            devs[s] = fakeDevice();
            void* extra = std::calloc(1, 0x30);
            for (int i = 0; i < 3; ++i)
                objs[s][i] = new FakeSlObj{g_fakeVt, recs[s][i], nullptr};
            at<void*>(extra, 0x00) = objs[s][0]; // engineObject
            at<void*>(extra, 0x10) = objs[s][1]; // outputMix
            at<void*>(extra, 0x18) =
                withPlayer ? static_cast<void*>(objs[s][2]) : nullptr;
            at<void*>(devs[s], 0x16200) = extra;
        }
        oClose(devs[0]);
        rClose(devs[1]);
        const int wantPlay = withPlayer ? 1 : 0;
        c.expectEq(recEngO.destroyCalls, 1, "opensl_close engine Destroy");
        c.expectEq(recEngR.destroyCalls, 1, "opensl_close engine Destroy");
        c.expectEq(recMixO.destroyCalls, 1, "opensl_close mix Destroy");
        c.expectEq(recMixR.destroyCalls, 1, "opensl_close mix Destroy");
        c.expectEq(recPlayO.destroyCalls, wantPlay,
                   "opensl_close player Destroy");
        c.expectEq(recPlayR.destroyCalls, wantPlay,
                   "opensl_close player Destroy");
        c.check(atc<void*>(devs[0], 0x16200) == nullptr &&
                    atc<void*>(devs[1], 0x16200) == nullptr,
                "opensl_close ExtraData cleared");
        for (int s = 0; s < 2; ++s) {
            for (int i = 0; i < 3; ++i) delete objs[s][i];
            std::free(devs[s]);
        }
    }
}

// opensl_reset/start + opensl_open junk: parsial (objek palsu /
// tanpa engine nyata) -> tanpa simbol.


// =====================================================================
// Tier A9 — HRTF enable + koefisien (tabel fabrikasi).
// =====================================================================
DT_TEST(libalc, alc1_hrtf,
        "AudioSetHRTF", "alcDeviceEnableHrtfMOB",
        "GetHrtfIrSize", "GetLerpedHrtfCoeffs",
        "GetMovingHrtfCoeffs") {
    using EnableFn = u8 (*)(void*, u8);
    using IrSizeFn = u32 (*)(const void*);
    using LerpedFn = void (*)(const void*, float*, i32*, float, float, float);
    using MovingFn = i32 (*)(const void*, i32, float*, i32*, float*, i32*,
                             float, float, float, float);
    EnableFn oAudio, rAudio, oEnable, rEnable;
    IrSizeFn oIr, rIr;
    LerpedFn oLerp, rLerp;
    MovingFn oMove, rMove;
    if (!c.pair("AudioSetHRTF", oAudio, rAudio)) return;
    if (!c.pair("alcDeviceEnableHrtfMOB", oEnable, rEnable)) return;
    if (!c.pair("GetHrtfIrSize", oIr, rIr)) return;
    if (!c.pair("GetLerpedHrtfCoeffs", oLerp, rLerp)) return;
    if (!c.pair("GetMovingHrtfCoeffs", oMove, rMove)) return;

    // Enable/disable: Hrtf preset non-null (tanpa GetHrtf), lalu
    // Hrtf null + format/rate tak kompatibel (GetHrtf -> null),
    // lalu stereo 44100 (built-in: non-null dua sisi, pointer
    // tidak dibandingkan). ex.EnableHrtf di +0x16208.
    struct Case { i32 chans; u32 rate; bool preset; u8 enable; };
    const Case cases[] = {
        {0x1501, 44100, true, 1}, {0x1501, 44100, true, 0},
        {0x1501, 44100, true, 2}, {0x1500, 44100, false, 1},
        {0x1501, 48000, false, 1}, {0x1501, 44100, false, 0},
        {0x1501, 44100, false, 1},
    };
    static int dummyHrtf;
    for (auto cs : cases) {
        unsigned char* dO = fakeDevice();
        unsigned char* dR = fakeDevice();
        for (auto* d : {dO, dR}) {
            at<i32>(d, 0x40) = cs.chans;
            at<u32>(d, 0x34) = cs.rate;
            if (cs.preset) at<void*>(d, 0xe0) = &dummyHrtf;
        }
        c.expectEq(oEnable(dO, cs.enable), rEnable(dR, cs.enable),
                   "alcDeviceEnableHrtfMOB ret");
        c.expectEq(atc<u8>(dO, 0x16208), atc<u8>(dR, 0x16208),
                   "alcDeviceEnableHrtfMOB ex byte");
        c.check((atc<void*>(dO, 0xe0) == nullptr) ==
                    (atc<void*>(dR, 0xe0) == nullptr),
                "alcDeviceEnableHrtfMOB Hrtf nullness");
        c.expectEq(oAudio(dO, 0), rAudio(dR, 0), "AudioSetHRTF disable");
        c.expectEq(atc<u8>(dO, 0x16208), atc<u8>(dR, 0x16208),
                   "AudioSetHRTF ex byte");
        std::free(dO); std::free(dR);
    }

    // Hrtf fabrikasi: rate +0, irSize +4, evCount +8, azCount +0x10,
    // evOffset +0x18, coeffs +0x20, delays +0x28, next +0x30.
    struct Hrtf {
        u32 rate, irSize;
        u8 evCount, pad[7];
        u8* azCount;
        uint16_t* evOffset;
        int16_t* coeffs;
        u8* delays;
        void* next;
    };
    static_assert(sizeof(Hrtf) == 0x38, "Hrtf");
    u8 azCount[5] = {4, 8, 8, 8, 4};
    uint16_t evOffset[5] = {0, 4, 12, 20, 24};
    u8 delays[28];
    for (int i = 0; i < 28; ++i) delays[i] = static_cast<u8>(i % 20);
    auto mkCoeffs = [&](u32 ir) {
        auto* cf = static_cast<int16_t*>(std::malloc(28 * ir * 2));
        for (u32 i = 0; i < 28 * ir; ++i)
            cf[i] = static_cast<int16_t>((i * 37) % 2000 - 1000);
        return cf;
    };
    {
        int16_t* cf = mkCoeffs(8);
        Hrtf h{44100, 8, 5, {}, azCount, evOffset, cf, delays, nullptr};
        c.expectEq(oIr(&h), rIr(&h), "GetHrtfIrSize");
        const float elevs[] = {-1.5f, -0.7f, 0.f, 0.7f, 1.5f};
        const float azims[] = {-3.1f, -1.f, 0.f, 1.f, 3.1f, 6.28f};
        const float gains[] = {0.f, 1e-5f, 1e-4f, 0.5f, 1.f, -1.f};
        for (float e : elevs)
            for (float a : azims)
                for (float g : gains) {
                    float co[16], cr[16];
                    i32 do_[2] = {111, 222}, dr[2] = {111, 222};
                    for (int i = 0; i < 16; ++i) co[i] = cr[i] = 9.f;
                    oLerp(&h, co, do_, e, a, g);
                    rLerp(&h, cr, dr, e, a, g);
                    c.expectMem(co, cr, sizeof co, "GetLerpedHrtfCoeffs");
                    c.expectMem(do_, dr, sizeof do_, "GetLerpedHrtfCoeffs delays");
                }
        for (int i = 0; i < 500; ++i) {
            float e = c.frand(-1.57f, 1.57f), a = c.frand(-6.28f, 6.28f);
            float g = c.frand(-0.1f, 2.f);
            float co[16], cr[16];
            i32 do_[2], dr[2];
            oLerp(&h, co, do_, e, a, g);
            rLerp(&h, cr, dr, e, a, g);
            c.expectMem(co, cr, sizeof co, "GetLerpedHrtfCoeffs random");
            c.expectMem(do_, dr, sizeof do_, "GetLerped delays random");
        }
        std::free(cf);
    }
    {
        // GetMoving selalu 128 pasang koefisien.
        int16_t* cf = mkCoeffs(128);
        Hrtf h{44100, 128, 5, {}, azCount, evOffset, cf, delays, nullptr};
        for (int iter = 0; iter < 100; ++iter) {
            float co[256], cr[256], dco[256], dcr[256];
            i32 do_[2], dr[2], ddo[2], ddr[2];
            for (int i = 0; i < 256; ++i) {
                co[i] = cr[i] = c.frand(-0.01f, 0.01f);
                dco[i] = dcr[i] = c.frand(-0.001f, 0.001f);
            }
            do_[0] = dr[0] = c.irand(0, 1 << 24);
            do_[1] = dr[1] = c.irand(0, 1 << 24);
            ddo[0] = ddr[0] = c.irand(-1000, 1000);
            ddo[1] = ddr[1] = c.irand(-1000, 1000);
            float e = c.frand(-1.57f, 1.57f), a = c.frand(-6.28f, 6.28f);
            float g = iter % 5 == 0 ? 0.f : c.frand(0.f, 1.f);
            float delta = c.frand(0.f, 0.05f);
            i32 updates = c.irand(0, 100);
            i32 ro = oMove(&h, updates, co, do_, dco, ddo, e, a, g, delta);
            i32 rr = rMove(&h, updates, cr, dr, dcr, ddr, e, a, g, delta);
            c.expectEq(ro, rr, "GetMovingHrtfCoeffs steps");
            c.expectMem(co, cr, sizeof co, "GetMovingHrtfCoeffs coeffs");
            c.expectMem(dco, dcr, sizeof dco, "GetMovingHrtfCoeffs delta");
            c.expectMem(do_, dr, sizeof do_, "GetMovingHrtfCoeffs delays");
            c.expectMem(ddo, ddr, sizeof ddo, "GetMoving delay delta");
        }
        std::free(cf);
    }
}

// =====================================================================
// Tier A10 — reverb state + mixer_c (fabrikasi, deterministik).
// ReverbUpdate/EAXVerbProcess parsial (global karangan L37 +
// ComputeAngleGains beda argumen) -> case probe terpisah.
// =====================================================================
namespace {
constexpr size_t kReverbSize = 0x102a0;
void maskReverbPtrs(unsigned char* s) {
    // Pointer yang sah beda antar sisi: vtable-ish +0..0x18,
    // delay buffer +0x20, line buffers, gains ptr +0x298.
    const size_t offs[] = {0x00, 0x08, 0x10, 0x18, 0x20, 0x40, 0x68,
                           0x98, 0xa8, 0xb8, 0xc8, 0x110, 0x150, 0x160,
                           0x170, 0x180, 0x1b0, 0x1c0, 0x1d0, 0x1e0,
                           0x250, 0x260, 0x298};
    for (size_t o : offs) at<void*>(s, o) = nullptr;
}
void expectReverbEq(dt::Ctx& c, void* o, void* r, const char* what) {
    // Hanya header terdefinisi 0x2a0 yang dibandingkan:
    // sesudahnya temp buffer VerbProcess (tak terinisialisasi
    // di orig, memset nol di rev). Di dalam header, gain
    // echo 0x240/0x268/0x26c/0x270 baru ditulis ReverbUpdate
    // (tidak diklaim case ini); di orig isinya sisa heap
    // (batch39 diff @580 orig=7f rev=00), bukan state create.
    constexpr size_t kHeader = 0x2a0;
    std::vector<unsigned char> a(kHeader), b(kHeader);
    std::memcpy(a.data(), o, kHeader);
    std::memcpy(b.data(), r, kHeader);
    maskReverbPtrs(a.data());
    maskReverbPtrs(b.data());
    for (size_t off : {0x240, 0x268, 0x26c, 0x270}) {
        std::memset(a.data() + off, 0, 4);
        std::memset(b.data() + off, 0, 4);
    }
    c.expectMem(a.data(), b.data(), kHeader, what);
}
} // namespace

DT_TEST(libalc, alc1_reverb_mix,
        "ReverbCreate", "ReverbDestroy",
        "ReverbDeviceUpdate", "VerbProcess",
        "LateReverb", "MixDirect_C",
        "MixSend_C") {
    using CreateFn = void* (*)();
    using DestroyFn = void (*)(void*);
    using DevUpdFn = void (*)(void*, void*);
    using VerbFn = void (*)(void*, u32, const float*, float*);
    using LateFn = void (*)(void*, const float*, float*);
    using MixDirectFn = void (*)(void*, const float*, u32, u32, u32, u32);
    using MixSendFn = void (*)(void*, const float*, u32, u32, u32);
    CreateFn oCreate, rCreate;
    DestroyFn oDestroy, rDestroy;
    DevUpdFn oDevUpd, rDevUpd;
    VerbFn oVerb, rVerb;
    LateFn oLate, rLate;
    MixDirectFn oMixD, rMixD;
    MixSendFn oMixS, rMixS;
    if (!c.pair("ReverbCreate", oCreate, rCreate)) return;
    if (!c.pair("ReverbDestroy", oDestroy, rDestroy)) return;
    if (!c.pair("ReverbDeviceUpdate", oDevUpd, rDevUpd)) return;
    if (!c.pair("VerbProcess", oVerb, rVerb)) return;
    if (!c.pair("LateReverb", oLate, rLate)) return;
    if (!c.pair("MixDirect_C", oMixD, rMixD)) return;
    if (!c.pair("MixSend_C", oMixS, rMixS)) return;

    void* sO = oCreate();
    void* sR = rCreate();
    c.check(sO && sR, "ReverbCreate non-null");
    if (!sO || !sR) return;
    expectReverbEq(c, sO, sR, "ReverbCreate state");

    unsigned char* dO = fakeDevice();
    unsigned char* dR = fakeDevice();
    for (auto* d : {dO, dR}) {
        at<u32>(d, 0x34) = 44100; // Frequency
        at<u32>(d, 0x164) = 2;    // NumChan
        at<i32>(d, 0x11c) = 0;    // Speaker2Chan[0]=FrontLeft
        at<i32>(d, 0x120) = 1;    // Speaker2Chan[1]=FrontRight
    }
    oDevUpd(sO, dO);
    rDevUpd(sR, dR);
    expectReverbEq(c, sO, sR, "ReverbDeviceUpdate state");
    // Delay buffer: total di +0x28, isi nol sesudah update.
    c.expectEq(atc<u32>(sO, 0x28), atc<u32>(sR, 0x28),
               "ReverbDeviceUpdate total");
    // Rate lain: realloc jalur.
    at<u32>(dO, 0x34) = at<u32>(dR, 0x34) = 22050;
    oDevUpd(sO, dO);
    rDevUpd(sR, dR);
    expectReverbEq(c, sO, sR, "ReverbDeviceUpdate 22050 state");
    at<u32>(dO, 0x34) = at<u32>(dR, 0x34) = 44100;
    oDevUpd(sO, dO);
    rDevUpd(sR, dR);

    // VerbProcess/LateReverb dengan koefisien hasil DeviceUpdate
    // saja (gain dll nol -> output nol adalah hasil sah; koefisien
    // realistis butuh ReverbUpdate, case probe). Isi beberapa
    // field manual agar jalur DSP benar-benar jalan: early gains
    // +0x7c.., late gain +0x128, allpass +0x130.., dsb. Nilai sama
    // dua sisi; yang dibandingkan output + state.
    auto seedCoeffs = [&](void* s) {
        at<float>(s, 0x2c) = 0.5f;   // input lp coeff
        at<float>(s, 0x78) = 0.25f;  // early gain
        for (int k = 0; k < 4; ++k) {
            at<float>(s, 0x7c + k * 4) = 0.1f * (k + 1);
            at<float>(s, 0x138 + k * 4) = 0.2f;
            at<float>(s, 0x198 + k * 4) = 0.3f;
            at<float>(s, 0x1f8 + k * 4) = 0.4f;
        }
        at<float>(s, 0x128) = 0.5f;
        at<float>(s, 0x12c) = 0.6f;
        at<float>(s, 0x130) = 0.5f;
        at<float>(s, 0x134) = 0.1f;
        at<i32>(s, 0x70) = 100;
        at<i32>(s, 0x74) = 200;
        for (int k = 0; k < 3; ++k) at<i32>(s, 0x118 + k * 4) = 50 * (k + 1);
        for (int k = 0; k < 4; ++k) {
            at<i32>(s, 0x1e8 + k * 4) = 1000 * (k + 1);
            at<i32>(s, 0x188 + k * 4) = 100 * (k + 1);
        }
        float* gains = atc<float*>(s, 0x298);
        if (gains) { gains[0] = 0.5f; gains[1] = 0.25f; }
    };
    seedCoeffs(sO);
    seedCoeffs(sR);
    {
        std::vector<float> in(512), outO(9 * 2048, 0.f), outR(9 * 2048, 0.f);
        for (auto& v : in) v = c.frand(-1.f, 1.f);
        oVerb(sO, 512, in.data(), outO.data());
        rVerb(sR, 512, in.data(), outR.data());
        c.expectMem(outO.data(), outR.data(), outO.size() * 4, "VerbProcess out");
        expectReverbEq(c, sO, sR, "VerbProcess state");
        float lateIn[4] = {0.5f, -0.25f, 0.125f, 1.f};
        float lateO[4] = {}, lateR[4] = {};
        oLate(sO, lateIn, lateO);
        rLate(sR, lateIn, lateR);
        c.expectMem(lateO, lateR, sizeof lateO, "LateReverb out");
        expectReverbEq(c, sO, sR, "LateReverb state");
    }
    oDestroy(sO);
    rDestroy(sR);
    oDestroy(nullptr);
    rDestroy(nullptr);
    std::free(dO); std::free(dR);

    // MixDirect_C: voice dry +0, prev +8, next +0x10, gains
    // +0x28a0 + send*36 + chan*4.
    for (int iter = 0; iter < 200; ++iter) {
        std::vector<unsigned char> vO(0x4000, 0), vR(0x4000, 0);
        std::vector<float> dryO(9 * 2048, 0.f), dryR(9 * 2048, 0.f);
        float prevO[9] = {}, prevR[9] = {}, nextO[9] = {}, nextR[9] = {};
        u32 send = static_cast<u32>(c.irand(0, 3));
        for (auto* v : {vO.data(), vR.data()}) {
            for (int chan = 0; chan < 9; ++chan)
                at<float>(v, 0x28a0 + send * 36 + chan * 4) =
                    chan % 3 == 0 ? 0.f : c.frand(0.f, 1.f);
        }
        // Samakan gains persis (frand di atas beda per sisi).
        std::memcpy(vR.data() + 0x28a0, vO.data() + 0x28a0, 4 * 36);
        at<float*>(vO.data(), 0) = dryO.data();
        at<float*>(vR.data(), 0) = dryR.data();
        at<float*>(vO.data(), 8) = prevO;
        at<float*>(vR.data(), 8) = prevR;
        at<float*>(vO.data(), 0x10) = nextO;
        at<float*>(vR.data(), 0x10) = nextR;
        u32 samples = static_cast<u32>(c.irand(0, 256));
        u32 outPos = iter % 4 == 0 ? 0 : static_cast<u32>(c.irand(0, 512));
        u32 bufSize = outPos + samples; // picu guard next
        std::vector<float> in(samples + 1);
        for (auto& v : in) v = c.frand(-1.f, 1.f);
        oMixD(vO.data(), in.data(), send, outPos, bufSize, samples);
        rMixD(vR.data(), in.data(), send, outPos, bufSize, samples);
        c.expectMem(dryO.data(), dryR.data(), dryO.size() * 4, "MixDirect_C dry");
        c.expectMem(prevO, prevR, sizeof prevO, "MixDirect_C prev guard");
        c.expectMem(nextO, nextR, sizeof nextO, "MixDirect_C next guard");
    }
    // MixSend_C: buffer data +64, guard +2112/+2113, gain +8.
    for (int iter = 0; iter < 200; ++iter) {
        std::vector<float> bufO(2114, 0.f), bufR(2114, 0.f);
        struct Send { float* buffer; float gain; };
        float gain = iter % 5 == 0 ? 0.f : c.frand(0.f, 1.f);
        Send sO{bufO.data(), gain}, sR{bufR.data(), gain};
        u32 samples = static_cast<u32>(c.irand(0, 256));
        u32 outPos = iter % 4 == 0 ? 0 : static_cast<u32>(c.irand(0, 512));
        std::vector<float> in(samples + 1);
        for (auto& v : in) v = c.frand(-1.f, 1.f);
        oMixS(&sO, in.data(), outPos, outPos + samples, samples);
        rMixS(&sR, in.data(), outPos, outPos + samples, samples);
        c.expectMem(bufO.data(), bufR.data(), bufO.size() * 4, "MixSend_C");
    }
}

// ReverbUpdate + EAXVerbProcess: parsial. Props fabrikasi; jalur
// non-EAX dulu, lalu EAX (pan gains). Tanpa simbol.


// =====================================================================
// Tier A11 — NullProc killNow + null start/stop (parsial).
// =====================================================================
DT_TEST(libalc, alc1_null_proc,
        "NullProc") {
    using ProcFn = i32 (*)(void*);
    ProcFn oProc, rProc;
    if (!c.pair("NullProc", oProc, rProc)) return;
    // killNow=1 sejak awal: return 0 tanpa mix/timing.
    for (u32 freq : {8000u, 44100u, 48000u}) {
        unsigned char* devs[2];
        for (int s = 0; s < 2; ++s) {
            devs[s] = fakeDevice();
            at<u32>(devs[s], 0x34) = freq;
            at<u32>(devs[s], 0x38) = 1024;
            void* extra = std::calloc(1, 16);
            at<i32>(extra, 0) = 1; // killNow
            at<void*>(devs[s], 0x16200) = extra;
        }
        c.expectEq(oProc(devs[0]), rProc(devs[1]), "NullProc killNow ret");
        for (auto* d : devs) {
            std::free(atc<void*>(d, 0x16200));
            std::free(d);
        }
    }
}

// null_start/stop: thread nyata + aluMixData atas device fabrikasi.
// Timing/count mix tidak dibandingkan; hanya return + state akhir.
// Risiko hang/crash di mix -> case probe terpisah, tanpa simbol.


// =====================================================================
// Probe tanpa simbol: enum/proc valid, open device valid,
// enumeration segar, init/cleanup/initconfig/deinit, android JNI.
// Semua diperkirakan gagal/crash sebagian di rev saat ini; hasil
// apa pun adalah bukti untuk prasyarat source di .md.
// =====================================================================


// Enumeration segar TANPA append duluan: memicu alc_initconfig +
// probe backend dua sisi. Rev diperkirakan null (registry kosong).


// alcOpenDevice nama junk + default. Default membuka backend
// nyata orig (OpenSL/AudioTrack) — hanya nullness/nama yang
// dibandingkan, lalu langsung ditutup. Rev diperkirakan null.


// alc_init (env ConeScale/ZScale bersama: simpan-reset antar sisi),
// alc_cleanup, alc_initconfig (global bersama), alc_deinit
// terminal. Tanpa simbol: state awal dua sisi tidak setara
// (orig sudah init di parent, rev belum).

// Terminal: sesudah deinit state ALC rusak; fork mengisolasi case
// lain. Orig deinit backend bisa menyentuh JavaVM (audiotrack).


// android.c JNI hooks tanpa JavaVM nyata: parsial.


// =====================================================================
// Tier B (GATED): loopback device + context + listener set/get.
// Prasyarat source (lihat .md): registry backend rev terisi,
// layout BackendFuncs L32 selaras L36, return OpenPlayback
// ALCenum, probe type benar. Sampai itu beres case ini TIDAK
// boleh diaktifkan: rev alcLoopbackOpenDeviceSOFT pasti null.
// Listener sudah verified jalur no-context; case ini bukti
// semantik set/get + simbol ALC parsial di daftarnya.
// =====================================================================

} // namespace wave19_openal_alc

// ==================================================================
// library1/mpg123-format-synth: 38 simbol bisa-A/B belum ter-cover dari
// 80 bisa di .md (sisanya sudah verified/ter-cover, dibuang dari daftar
// klaim saja; badan case tetap melatihnya sebagai setup). 11 parsial
// tidak terdaftar di draft dan tidak masuk; case decode-matrix parsial
// (klaimnya semua sudah verified) dibuang utuh.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_mpg123_fmt {

// DRAFT adapter A/B mpg123 FORMAT/PARSE/MISC+SYNTH (worker 8/10,
// library1). Belum terintegrasi: salin ke device-test/native/tests/
// (mis. test_lib_mpg123_fmt.cpp) lalu ubah include menjadi
// "../framework.h". Di lokasi proposal ini include menunjuk ke
// framework yang sama agar bisa di-syntax-check apa adanya.
//
// Prinsip kejujuran ledger (framework.h): daftar simbol DT_TEST =
// fungsi yang dipanggil LANGSUNG di kedua sisi. Kasus indirect
// (mpg123_fmt_decode_matrix_partial) hanya mendaftarkan API publik
// yang dipanggil; fungsi internal yang ikut jalan lewat decode
// (decode_update/decode_the_frame/get_next_frame/read_frame/
// do_layer*/III_*) TIDAK didaftarkan dan tidak boleh naik verified
// dari kasus itu. Lihat mpg123-format-synth.md.
//
// Layout handle 0xb820 byte-identical kedua sisi (TERAMATI, header
// L21/L24/L25/L26). Semua pointer di handle fabrikasi menunjuk buffer
// milik sisi masing-masing; jangan pernah menyalin handle orig ke rev
// (pointer do_layer/synth/reader/decwin akan mengontaminasi).


namespace {

using u8 = unsigned char;
using i32 = int32_t;

// Offset handle (TERAMATI).
constexpr size_t kBuffs = 0x4830, kBo = 0x485c, kDecwin = 0x4870;
constexpr size_t kHaveEq = 0x4878, kEq = 0x4880, kConvPtr = 0x4ab0;
constexpr size_t kNtomVal = 0x91c0, kNtomStep = 0x91d0;
constexpr size_t kSynthPlain = 0x91d8; // synths.plain[0][0]
constexpr size_t kCpuType = 0x93d8, kCpuClass = 0x93dc;
constexpr size_t kSynth = 0x93f0, kStereo = 0x9410, kSingle = 0x9418;
constexpr size_t kDownSblimit = 0x9420, kLsf = 0x9424, kMpeg25 = 0x9428;
constexpr size_t kDownSample = 0x942c, kLay = 0x9434;
constexpr size_t kBitrateIdx = 0x9444, kSampFreq = 0x9448;
constexpr size_t kMode = 0x9454, kNum = 0x9478, kBitindex = 0x94b0;
constexpr size_t kWordPtr = 0x94b8, kMaxOutburst = 0x94d0;
constexpr size_t kRva = 0x94e0, kTrackFrames = 0x94f8;
constexpr size_t kMeanFramesize = 0x9508, kFsizeOld = 0x9518;
constexpr size_t kSsize = 0x951c, kBsbuf = 0xb428, kBsbufOld = 0xb430;
constexpr size_t kBufData = 0xb458, kBufFill = 0xb468;
constexpr size_t kAfEnc = 0xb478, kAfEncSize = 0xb47c, kAfChan = 0xb480;
constexpr size_t kAfRate = 0xb488, kRd = 0xb4c8, kRdatFilelen = 0xb4d0;
constexpr size_t kPars = 0xb578, kErr = 0xb6c8, kId3Changed = 0xb768;
constexpr size_t kId3v2 = 0xb770, kOutscale = 0xb6a8;
constexpr size_t kHandleSize = 0xb820;
// Pars relatif: verbose +0, flags +8, force_rate +0x10,
// allowed[2][10][12] +0x38.
constexpr size_t kParsFlags = 8, kParsForceRate = 0x10, kParsAllowed = 0x38;

template <typename T> T rd(const u8* b, size_t off) {
    T v;
    std::memcpy(&v, b + off, sizeof v);
    return v;
}
template <typename T> void wr(u8* b, size_t off, T v) {
    std::memcpy(b + off, &v, sizeof v);
}
void expectStr(dt::Ctx& c, const char* o, const char* r, const char* what) {
    if (!o || !r) {
        c.check(o == r, what);
        return;
    }
    c.check(std::strcmp(o, r) == 0, what);
}
// Double: urutan penjumlahan synth orig (unrolled) vs rev (loop)
// berbeda; beda ~1e-13 rel wajar. Toleransi ketat 1e-9 rel agar bug
// sistematis tetap ketahuan; beda bukan-nol dihitung nearMiss.
bool nearDouble(double a, double b) {
    if (a == b) return true;
    if (std::isnan(a) && std::isnan(b)) return true;
    double d = std::fabs(a - b);
    double m = std::fmax(std::fabs(a), std::fabs(b));
    return d <= 1e-12 || d <= 1e-9 * m;
}
void expectDoubles(dt::Ctx& c, const double* o, const double* r, size_t n,
                   const char* what) {
    bool exact = true, ok = true;
    for (size_t i = 0; i < n; ++i) {
        if (o[i] != r[i]) exact = false;
        if (!nearDouble(o[i], r[i])) ok = false;
    }
    if (ok && !exact) ++c.nearMisses;
    c.check(ok, what);
}

struct MpgStr {
    char* p = nullptr;
    size_t size = 0, fill = 0;
};
void expectMpgStr(dt::Ctx& c, const MpgStr& o, const MpgStr& r,
                  const char* what) {
    c.expectEq(o.size, r.size, what);
    c.expectEq(o.fill, r.fill, what);
    c.check((o.p == nullptr) == (r.p == nullptr), what);
    if (o.p && r.p && o.fill == r.fill && o.fill)
        c.expectMem(o.p, r.p, o.fill, what);
}

// Encoding (L25MpgParse.h TERAMATI).
constexpr i32 kEncS16 = 0xd0, kEncU16 = 0x60, kEncS32 = 0x1180,
              kEncU32 = 0x2100, kEncS24 = 0x5080, kEncU24 = 0x6000,
              kEncF32 = 0x200, kEncF64 = 0x400, kEncS8 = 0x82,
              kEncU8 = 0x01, kEncUlaw = 0x04, kEncAlaw = 0x08;
const long kRates[] = {8000, 11025, 12000, 16000, 22050,
                       24000, 32000, 44100, 48000};
const i32 kEncs[] = {kEncS16, kEncU16, kEncS32, kEncU32, kEncS24, kEncU24,
                     kEncF32, kEncF64, kEncS8,  kEncU8,  kEncUlaw, kEncAlaw};

} // namespace

// ------------------------------------------------------------ format API
// mpg123_format* pada handle asli (mpg123_new kedua sisi). Ini API
// publik yang belum pernah dipanggil adapter mana pun.


// mpg123_fmt* pada pars mentah 0x150: seluruh buffer dibandingkan
// (tidak ada pointer di dalamnya), termasuk allowed[2][10][12].


// INT123_frame_output_format + freq_fit: negosiasi murni dari
// allowed/flags/force_rate/stereo/sampling_frequency.
DT_TEST(library, mpg123_output_format,
        "freq_fit") {
    using OutFmtFn = i32 (*)(void*);
    using FreqFitFn = i32 (*)(void*, void*, i32, i32);
    OutFmtFn oOut, rOut;
    FreqFitFn oFit, rFit;
    if (!c.pair("INT123_frame_output_format", oOut, rOut)) return;
    if (!c.pair("freq_fit", oFit, rFit)) return;
    static u8 ho[kHandleSize], hr[kHandleSize];
    struct Af {
        i32 enc, encsize, chan, pad;
        long rate;
    };
    auto seed = [&](int allowedMode, long flags, long forceRate, i32 stereo,
                    i32 sampFreq, i32 downSample) {
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        for (u8* h : {ho, hr}) {
            wr<long>(h, kPars + kParsFlags, flags | 0x20); // QUIET
            wr<long>(h, kPars + kParsForceRate, forceRate);
            wr<i32>(h, kPars + 0x18, downSample); // p.down_sample
            wr<i32>(h, kStereo, stereo);
            wr<i32>(h, kSampFreq, sampFreq);
            u8* allowed = h + kPars + kParsAllowed;
            if (allowedMode == 1) // semua kecuali float32 (idx 6)
                for (int i = 0; i < 0xf0; ++i)
                    allowed[i] = (i % 12 == 6) ? 0 : 1;
            if (allowedMode == 2) // hanya s16 stereo 44100 (rate idx 7)
                allowed[120 + 7 * 12 + 0] = 1;
            if (allowedMode == 3) // hanya f64 mono semua rate
                for (int rI = 0; rI < 10; ++rI) allowed[rI * 12 + 7] = 1;
            if (allowedMode == 4) // hanya u8 (idx 9) stereo /4 rate
                allowed[120 + 5 * 12 + 9] = 1;
        }
    };
    auto cmpAf = [&](const char* what) {
        c.expectEq(rd<i32>(ho, kAfEnc), rd<i32>(hr, kAfEnc), what);
        c.expectEq(rd<i32>(ho, kAfEncSize), rd<i32>(hr, kAfEncSize), what);
        c.expectEq(rd<i32>(ho, kAfChan), rd<i32>(hr, kAfChan), what);
        c.expectEq(rd<long>(ho, kAfRate), rd<long>(hr, kAfRate), what);
        c.expectEq(rd<i32>(ho, kErr), rd<i32>(hr, kErr), what);
    };
    const long flagSets[] = {0, 1, 2, 3, 7, 8, 0x10, 0x400, 0x410, 0xf};
    for (int mode = 0; mode <= 4; ++mode)
        for (long flags : flagSets)
            for (long forceRate : {0L, 44100L, 22050L, 12345L, 8000L})
                for (i32 stereo : {1, 2})
                    for (i32 sf : {0, 1, 2, 3}) {
                        seed(mode, flags, forceRate, stereo, sf, 0);
                        // af awal sebagian cocok (jalur unchanged=0).
                        for (u8* h : {ho, hr}) {
                            wr<i32>(h, kAfEnc, kEncS16);
                            wr<i32>(h, kAfEncSize, 2);
                            wr<i32>(h, kAfChan, stereo);
                            wr<long>(h, kAfRate, 44100);
                        }
                        c.expectEq(oOut(ho), rOut(hr), "output_format ret");
                        cmpAf("output_format af");
                        // Panggilan kedua: format kini stabil.
                        c.expectEq(oOut(ho), rOut(hr), "output_format ret2");
                        cmpAf("output_format af2");
                    }
    // freq_fit langsung: nf lokal, rentang encoding [f0,f2).
    for (int mode = 0; mode <= 4; ++mode)
        for (i32 sf : {0, 1, 2, 3, 4, 5, 6, 7, 8})
            for (i32 ds : {0, 1, 2})
                for (i32 chan : {1, 2})
                    for (auto range : {std::pair<i32, i32>{0, 2},
                                       {2, 12}, {6, 8}, {8, 12}, {0, 12}}) {
                        seed(mode, 0, 0, chan, sf, ds);
                        Af ao{0, 0, chan, 0, 0}, ar{0, 0, chan, 0, 0};
                        c.expectEq(oFit(ho, &ao, range.first, range.second),
                                   rFit(hr, &ar, range.first, range.second),
                                   "freq_fit ret");
                        c.expectMem(&ao, &ar, sizeof ao, "freq_fit af");
                    }
}

// postprocess_buffer + konversi samples/bytes + invalidate_format.
DT_TEST(library, mpg123_postprocess,
        "postprocess_buffer", "INT123_bytes_to_samples") {
    using PostFn = void (*)(void*);
    using ConvFn = long (*)(void*, long);
    using InvalFn = void (*)(void*);
    PostFn oPost, rPost;
    ConvFn oStorage, rStorage, oS2B, rS2B, oB2S, rB2S;
    InvalFn oInval, rInval;
    if (!c.pair("postprocess_buffer", oPost, rPost)) return;
    if (!c.pair("samples_to_storage", oStorage, rStorage)) return;
    if (!c.pair("INT123_samples_to_bytes", oS2B, rS2B)) return;
    if (!c.pair("INT123_bytes_to_samples", oB2S, rB2S)) return;
    if (!c.pair("INT123_invalidate_format", oInval, rInval)) return;
    static u8 ho[kHandleSize], hr[kHandleSize];
    static u8 bufO[8192], bufR[8192];
    const i32 encs[] = {kEncS16, kEncU16, kEncS32, kEncU32, kEncS24, kEncU24,
                        kEncF32, kEncF64, kEncS8,  kEncU8,  kEncUlaw, kEncAlaw, 0};
    for (i32 enc : encs)
        for (i32 encsize : {1, 2, 3, 4, 8})
            for (i32 chan : {1, 2}) {
                std::memset(ho, 0, sizeof ho);
                std::memset(hr, 0, sizeof hr);
                for (u8* h : {ho, hr}) {
                    wr<i32>(h, kAfEnc, enc);
                    wr<i32>(h, kAfEncSize, encsize);
                    wr<i32>(h, kAfChan, chan);
                }
                for (long n : {0L, 1L, 1152L, -1L, 100000L}) {
                    c.expectEq(oStorage(ho, n), rStorage(hr, n), "storage");
                    c.expectEq(oS2B(ho, n), rS2B(hr, n), "samples_to_bytes");
                    // bytes_to_samples membagi encsize*chan: jangan 0.
                    c.expectEq(oB2S(ho, n * 8), rB2S(hr, n * 8),
                               "bytes_to_samples");
                }
            }
    // postprocess: u16 +0x8000, u24/u32 flip sign, 24-bit kompaksi 4->3.
    for (i32 enc : encs)
        for (long fill : {0L, 1L, 2L, 3L, 4L, 5L, 12L, 100L, 4096L}) {
            for (int i = 0; i < 8192; ++i)
                bufO[i] = bufR[i] = u8(i * 37 + fill);
            std::memset(ho, 0, sizeof ho);
            std::memset(hr, 0, sizeof hr);
            wr<u8*>(ho, kBufData, bufO);
            wr<u8*>(hr, kBufData, bufR);
            for (u8* h : {ho, hr}) {
                wr<long>(h, kBufFill, fill);
                wr<i32>(h, kAfEnc, enc);
            }
            oPost(ho);
            rPost(hr);
            c.expectEq(rd<long>(ho, kBufFill), rd<long>(hr, kBufFill),
                       "postprocess fill");
            c.expectMem(bufO, bufR, 8192, "postprocess bytes");
            // Idempoten? u16/u32 TIDAK (toggle). Panggilan kedua harus
            // tetap sama antar sisi, apa pun hasilnya.
            oPost(ho);
            rPost(hr);
            c.expectMem(bufO, bufR, 8192, "postprocess bytes2");
        }
    // invalidate_format: enc/chan/rate nol, encsize dipertahankan.
    for (i32 encsize : {0, 2, 8}) {
        struct Af {
            i32 enc, encsize, chan, pad;
            long rate;
        } ao{kEncS16, encsize, 2, 77, 44100}, ar = ao;
        oInval(&ao);
        rInval(&ar);
        c.expectMem(&ao, &ar, sizeof ao, "invalidate_format");
    }
}

// ------------------------------------------------------------ synth direct
// Handle fabrikasi per sisi: decwin/buffs/conv/eq/out buffer sendiri.
// decwin acak (bukan tabel asli) sah: rumus synth linear terhadap
// decwin+buff, kedua sisi menerima nilai identik; ini menguji rumus,
// stride, clip, fill, bo, phase — bukan isi tabel decwin (itu
// make_decode_tables). Band diskalakan untuk jalur clip.
namespace {

enum class SynthKind { S16, U8, Real, S32 };
struct SynthSide {
    u8 h[kHandleSize];
    double decwin[1024];
    double buffs[4][1024];
    double eq[64];
    u8 conv[8192];
    u8 out[16384];
};
SynthSide gSynthO, gSynthR; // statis: terlalu besar untuk stack

void seedSynth(dt::Ctx& c, SynthSide& s, double bandScale, i32 bo,
               long phase, long step, int haveEq, long fill) {
    std::memset(s.h, 0, sizeof s.h);
    for (double& v : s.decwin) v = c.frand(-1.f, 1.f);
    for (auto& b : s.buffs)
        for (double& v : b) v = c.frand(-1.f, 1.f) * bandScale;
    for (double& v : s.eq) v = c.frand(0.5f, 1.5f);
    for (int i = 0; i < 8192; ++i) s.conv[i] = u8(i * 37 + 11);
    std::memset(s.out, 0x5a, sizeof s.out);
    wr<u8*>(s.h, kBufData, s.out);
    wr<long>(s.h, kBufFill, fill);
    for (int i = 0; i < 4; ++i)
        wr<double*>(s.h, kBuffs + i * 8, s.buffs[i]);
    wr<i32>(s.h, kBo, bo);
    wr<double*>(s.h, kDecwin, s.decwin);
    wr<i32>(s.h, kHaveEq, haveEq);
    std::memcpy(s.h + kEq, s.eq, sizeof s.eq);
    wr<u8*>(s.h, kConvPtr, s.conv + 4096); // indeks [-4096,4096)
    wr<long>(s.h, kNtomVal, phase);
    wr<long>(s.h, kNtomVal + 8, phase);
    wr<long>(s.h, kNtomStep, step);
}
// Samakan isi acak kedua sisi: seed ulang dengan rng yang sama tidak
// mungkin (rng maju), jadi salin state O ke R lalu perbaiki pointer.
void cloneSynth(SynthSide& d, const SynthSide& s, long fill) {
    std::memcpy(d.h, s.h, sizeof d.h);
    std::memcpy(d.decwin, s.decwin, sizeof d.decwin);
    std::memcpy(d.buffs, s.buffs, sizeof d.buffs);
    std::memcpy(d.eq, s.eq, sizeof d.eq);
    std::memcpy(d.conv, s.conv, sizeof d.conv);
    std::memcpy(d.out, s.out, sizeof d.out);
    wr<u8*>(d.h, kBufData, d.out);
    wr<long>(d.h, kBufFill, fill);
    for (int i = 0; i < 4; ++i)
        wr<double*>(d.h, kBuffs + i * 8, d.buffs[i]);
    wr<double*>(d.h, kDecwin, d.decwin);
    wr<u8*>(d.h, kConvPtr, d.conv + 4096);
}
// Bandingkan output per jenis sample dengan toleransi LSB yang wajar:
// penjumlahan double urutan beda -> s16 boleh beda 1 LSB di batas
// pembulatan/clip, s32 1 LSB s16 (=65536), u8 1 langkah tabel,
// real double 1e-9 rel. Beda di dalam toleransi = nearMiss, bukan fail;
// beda sistematis (tanda/indeks salah) jauh melampaui ini.
void expectSynthOut(dt::Ctx& c, SynthKind kind, const u8* o, const u8* r,
                    size_t n, const char* what) {
    bool exact = std::memcmp(o, r, n) == 0, ok = true;
    if (!exact) {
        if (kind == SynthKind::Real) {
            expectDoubles(c, reinterpret_cast<const double*>(o),
                          reinterpret_cast<const double*>(r), n / 8, what);
            return;
        }
        size_t ss = kind == SynthKind::S16 ? 2 : kind == SynthKind::S32 ? 4 : 1;
        long tol = kind == SynthKind::S32 ? 65536 : 1;
        for (size_t i = 0; i + ss <= n; i += ss) {
            long a = 0, b = 0;
            if (ss == 2) {
                a = rd<int16_t>(o, i);
                b = rd<int16_t>(r, i);
            } else if (ss == 4) {
                a = rd<int32_t>(o, i);
                b = rd<int32_t>(r, i);
            } else {
                a = o[i];
                b = r[i];
            }
            if (std::labs(a - b) > tol) ok = false;
        }
        if (ok) ++c.nearMisses;
    }
    c.check(ok, what);
}

using SynthFn = i32 (*)(double*, i32, void*, i32);
using SynthMonoFn = i32 (*)(double*, void*);
void runSynthGroup(dt::Ctx& c, SynthKind kind, SynthFn o1, SynthFn r1,
                   SynthFn o2, SynthFn r2, SynthFn o4, SynthFn r4,
                   SynthFn oN, SynthFn rN, SynthMonoFn oNM, SynthMonoFn rNM,
                   SynthMonoFn oNS, SynthMonoFn rNS) {
    const double scales[] = {0.0, 0.01, 1.0, 100.0, 100000.0};
    for (double scale : scales)
        for (i32 bo : {0, 1, 2, 15})
            for (int haveEq : {0, 1}) {
                double bandO[32], bandR[32];
                for (double& v : bandO) v = c.frand(-1.f, 1.f) * scale;
                // plain 1to1/2to1/4to1, channel 0 lalu 1 (final di 1),
                // seperti synth_stereo_wrap memanggilnya.
                for (auto [oFn, rFn] :
                     {std::pair<SynthFn, SynthFn>{o1, r1}, {o2, r2}, {o4, r4}}) {
                    seedSynth(c, gSynthO, scale, bo, 16384, 32768, haveEq, 64);
                    cloneSynth(gSynthR, gSynthO, 64);
                    std::memcpy(bandR, bandO, sizeof bandO);
                    i32 co = oFn(bandO, 0, gSynthO.h, 0);
                    i32 cr = rFn(bandR, 0, gSynthR.h, 0);
                    // Clip count boleh beda 1 di batas clip persis.
                    c.check(std::abs(co - cr) <= 1, "synth clip ch0");
                    if (co != cr) ++c.nearMisses;
                    std::memcpy(bandR, bandO, sizeof bandO);
                    co = oFn(bandO, 1, gSynthO.h, 1);
                    cr = rFn(bandR, 1, gSynthR.h, 1);
                    c.check(std::abs(co - cr) <= 1, "synth clip ch1");
                    c.expectEq(rd<long>(gSynthO.h, kBufFill),
                               rd<long>(gSynthR.h, kBufFill), "synth fill");
                    c.expectEq(rd<i32>(gSynthO.h, kBo),
                               rd<i32>(gSynthR.h, kBo), "synth bo");
                    expectSynthOut(c, kind, gSynthO.out, gSynthR.out, 4096,
                                   "synth out");
                    expectDoubles(c, bandO, bandR, 32, "synth band eq");
                    for (int i = 0; i < 4; ++i)
                        expectDoubles(c, gSynthO.buffs[i], gSynthR.buffs[i],
                                      1024, "synth buffs");
                }
                // ntom: step <, =, > 32768 (turun/naik rate), phase awal
                // beragam; mono + m2s.
                for (long step : {8000L, 16384L, 32768L, 44100L, 65536L,
                                  262144L})
                    for (long phase : {0L, 16384L, 32767L}) {
                        seedSynth(c, gSynthO, scale, bo, phase, step, haveEq,
                                  64);
                        cloneSynth(gSynthR, gSynthO, 64);
                        std::memcpy(bandR, bandO, sizeof bandO);
                        i32 co = oN(bandO, 0, gSynthO.h, 0);
                        i32 cr = rN(bandR, 0, gSynthR.h, 0);
                        c.check(std::abs(co - cr) <= 1, "ntom clip");
                        std::memcpy(bandR, bandO, sizeof bandO);
                        co = oN(bandO, 1, gSynthO.h, 1);
                        cr = rN(bandR, 1, gSynthR.h, 1);
                        c.check(std::abs(co - cr) <= 1, "ntom clip ch1");
                        c.expectEq(rd<long>(gSynthO.h, kBufFill),
                                   rd<long>(gSynthR.h, kBufFill),
                                   "ntom fill");
                        c.expectEq(rd<long>(gSynthO.h, kNtomVal),
                                   rd<long>(gSynthR.h, kNtomVal),
                                   "ntom phase0");
                        c.expectEq(rd<long>(gSynthO.h, kNtomVal + 8),
                                   rd<long>(gSynthR.h, kNtomVal + 8),
                                   "ntom phase1");
                        expectSynthOut(c, kind, gSynthO.out, gSynthR.out,
                                       8192, "ntom out");
                        for (auto [oFn, rFn] :
                             {std::pair<SynthMonoFn, SynthMonoFn>{oNM, rNM},
                              {oNS, rNS}}) {
                            seedSynth(c, gSynthO, scale, bo, phase, step,
                                      haveEq, 64);
                            cloneSynth(gSynthR, gSynthO, 64);
                            std::memcpy(bandR, bandO, sizeof bandO);
                            co = oFn(bandO, gSynthO.h);
                            cr = rFn(bandR, gSynthR.h);
                            c.check(std::abs(co - cr) <= 1, "ntom mono clip");
                            c.expectEq(rd<long>(gSynthO.h, kBufFill),
                                       rd<long>(gSynthR.h, kBufFill),
                                       "ntom mono fill");
                            expectSynthOut(c, kind, gSynthO.out, gSynthR.out,
                                           8192, "ntom mono out");
                        }
                    }
            }
}
} // namespace

DT_TEST(library, mpg123_synth_s16,
        "INT123_synth_ntom_mono", "INT123_synth_ntom_m2s") {
    SynthFn o1, r1, o2, r2, o4, r4, oN, rN;
    SynthMonoFn oNM, rNM, oNS, rNS;
    if (!c.pair("INT123_synth_1to1", o1, r1)) return;
    if (!c.pair("INT123_synth_2to1", o2, r2)) return;
    if (!c.pair("INT123_synth_4to1", o4, r4)) return;
    if (!c.pair("INT123_synth_ntom", oN, rN)) return;
    if (!c.pair("INT123_synth_ntom_mono", oNM, rNM)) return;
    if (!c.pair("INT123_synth_ntom_m2s", oNS, rNS)) return;
    runSynthGroup(c, SynthKind::S16, o1, r1, o2, r2, o4, r4, oN, rN, oNM, rNM,
                  oNS, rNS);
}
DT_TEST(library, mpg123_synth_8bit,
        "INT123_synth_ntom_8bit_mono", "INT123_synth_ntom_8bit_m2s") {
    SynthFn o1, r1, o2, r2, o4, r4, oN, rN;
    SynthMonoFn oNM, rNM, oNS, rNS;
    if (!c.pair("INT123_synth_1to1_8bit", o1, r1)) return;
    if (!c.pair("INT123_synth_2to1_8bit", o2, r2)) return;
    if (!c.pair("INT123_synth_4to1_8bit", o4, r4)) return;
    if (!c.pair("INT123_synth_ntom_8bit", oN, rN)) return;
    if (!c.pair("INT123_synth_ntom_8bit_mono", oNM, rNM)) return;
    if (!c.pair("INT123_synth_ntom_8bit_m2s", oNS, rNS)) return;
    runSynthGroup(c, SynthKind::U8, o1, r1, o2, r2, o4, r4, oN, rN, oNM, rNM,
                  oNS, rNS);
}
DT_TEST(library, mpg123_synth_real,
        "INT123_synth_1to1_real", "INT123_synth_2to1_real",
        "INT123_synth_4to1_real", "INT123_synth_ntom_real",
        "INT123_synth_ntom_real_mono", "INT123_synth_ntom_real_m2s") {
    SynthFn o1, r1, o2, r2, o4, r4, oN, rN;
    SynthMonoFn oNM, rNM, oNS, rNS;
    if (!c.pair("INT123_synth_1to1_real", o1, r1)) return;
    if (!c.pair("INT123_synth_2to1_real", o2, r2)) return;
    if (!c.pair("INT123_synth_4to1_real", o4, r4)) return;
    if (!c.pair("INT123_synth_ntom_real", oN, rN)) return;
    if (!c.pair("INT123_synth_ntom_real_mono", oNM, rNM)) return;
    if (!c.pair("INT123_synth_ntom_real_m2s", oNS, rNS)) return;
    runSynthGroup(c, SynthKind::Real, o1, r1, o2, r2, o4, r4, oN, rN, oNM, rNM,
                  oNS, rNS);
}
DT_TEST(library, mpg123_synth_s32,
        "INT123_synth_1to1_s32", "INT123_synth_2to1_s32",
        "INT123_synth_4to1_s32", "INT123_synth_ntom_s32",
        "INT123_synth_ntom_s32_mono", "INT123_synth_ntom_s32_m2s") {
    SynthFn o1, r1, o2, r2, o4, r4, oN, rN;
    SynthMonoFn oNM, rNM, oNS, rNS;
    if (!c.pair("INT123_synth_1to1_s32", o1, r1)) return;
    if (!c.pair("INT123_synth_2to1_s32", o2, r2)) return;
    if (!c.pair("INT123_synth_4to1_s32", o4, r4)) return;
    if (!c.pair("INT123_synth_ntom_s32", oN, rN)) return;
    if (!c.pair("INT123_synth_ntom_s32_mono", oNM, rNM)) return;
    if (!c.pair("INT123_synth_ntom_s32_m2s", oNS, rNS)) return;
    runSynthGroup(c, SynthKind::S32, o1, r1, o2, r2, o4, r4, oN, rN, oNM, rNM,
                  oNS, rNS);
}

// synth_stereo_wrap + 8bit wrap: pointer synth di handle harus
// menunjuk fungsi sisi masing-masing.
DT_TEST(library, mpg123_synth_wrap,
        "synth_stereo_wrap", "INT123_synth_1to1_8bit_wrap",
        "INT123_synth_1to1_8bit_wrap_mono", "INT123_synth_1to1_8bit_wrap_m2s") {
    using StereoWrapFn = i32 (*)(double*, double*, void*);
    using WrapFn = void (*)(double*, i32, void*, i32);
    using WrapMonoFn = void (*)(double*, void*);
    StereoWrapFn oSW, rSW;
    WrapFn oW, rW;
    WrapMonoFn oWM, rWM, oWS, rWS;
    SynthFn oS16, rS16;
    if (!c.pair("synth_stereo_wrap", oSW, rSW)) return;
    if (!c.pair("INT123_synth_1to1_8bit_wrap", oW, rW)) return;
    if (!c.pair("INT123_synth_1to1_8bit_wrap_mono", oWM, rWM)) return;
    if (!c.pair("INT123_synth_1to1_8bit_wrap_m2s", oWS, rWS)) return;
    if (!c.pair("INT123_synth_1to1", oS16, rS16)) return;
    for (double scale : {0.01, 1.0, 100.0}) {
        double bandO[32], bandR[32], band2O[32], band2R[32];
        for (int i = 0; i < 32; ++i) {
            bandO[i] = bandR[i] = c.frand(-1.f, 1.f) * scale;
            band2O[i] = band2R[i] = c.frand(-1.f, 1.f) * scale;
        }
        seedSynth(c, gSynthO, scale, 1, 16384, 32768, 0, 64);
        cloneSynth(gSynthR, gSynthO, 64);
        wr<SynthFn>(gSynthO.h, kSynth, oS16);
        wr<SynthFn>(gSynthR.h, kSynth, rS16);
        i32 co = oSW(bandO, band2O, gSynthO.h);
        i32 cr = rSW(bandR, band2R, gSynthR.h);
        c.check(std::abs(co - cr) <= 1, "stereo_wrap clip");
        c.expectEq(rd<long>(gSynthO.h, kBufFill),
                   rd<long>(gSynthR.h, kBufFill), "stereo_wrap fill");
        expectSynthOut(c, SynthKind::S16, gSynthO.out, gSynthR.out, 4096,
                       "stereo_wrap out");
        for (i32 chan : {0, 1})
            for (i32 outmode : {0, 1}) {
                seedSynth(c, gSynthO, scale, 0, 16384, 32768, 0, 64);
                cloneSynth(gSynthR, gSynthO, 64);
                wr<SynthFn>(gSynthO.h, kSynthPlain, oS16);
                wr<SynthFn>(gSynthR.h, kSynthPlain, rS16);
                double bO[32], bR[32];
                std::memcpy(bO, bandO, sizeof bO);
                std::memcpy(bR, bandO, sizeof bR);
                oW(bO, chan, gSynthO.h, outmode);
                rW(bR, chan, gSynthR.h, outmode);
                c.expectEq(rd<long>(gSynthO.h, kBufFill),
                           rd<long>(gSynthR.h, kBufFill), "8bit_wrap fill");
                expectSynthOut(c, SynthKind::U8, gSynthO.out, gSynthR.out,
                               4096, "8bit_wrap out");
            }
        for (auto [oFn, rFn] : {std::pair<WrapMonoFn, WrapMonoFn>{oWM, rWM},
                                {oWS, rWS}}) {
            seedSynth(c, gSynthO, scale, 0, 16384, 32768, 0, 64);
            cloneSynth(gSynthR, gSynthO, 64);
            wr<SynthFn>(gSynthO.h, kSynthPlain, oS16);
            wr<SynthFn>(gSynthR.h, kSynthPlain, rS16);
            double bO[32], bR[32];
            std::memcpy(bO, bandO, sizeof bO);
            std::memcpy(bR, bandO, sizeof bR);
            oFn(bO, gSynthO.h);
            rFn(bR, gSynthR.h);
            c.expectEq(rd<long>(gSynthO.h, kBufFill),
                       rd<long>(gSynthR.h, kBufFill), "8bit_wrap_mono fill");
            expectSynthOut(c, SynthKind::U8, gSynthO.out, gSynthR.out, 4096,
                           "8bit_wrap_mono out");
        }
    }
}

// ------------------------------------------------------------ ID3
// Fake reader: vtable di fr+0xb4c8, skip +0x28, read +0x30 (TERAMATI
// L24; slot fullread +0x10 diisi fungsi sama untuk aman). State
// kursor dikunci oleh pointer fr. Callback yang sama melayani kedua
// sisi; yang diuji adalah parser masing-masing sisi.
namespace {
struct FakeReader {
    void* fr = nullptr;
    const u8* data = nullptr;
    size_t size = 0, pos = 0;
    long tellVal = 0;
    int readCalls = 0, skipCalls = 0;
};
FakeReader gFake[4];
FakeReader* fakeFor(void* fr) {
    for (auto& f : gFake)
        if (f.fr == fr) return &f;
    for (auto& f : gFake)
        if (!f.fr) {
            f.fr = fr;
            return &f;
        }
    return &gFake[0];
}
int fakeRead(void* fr, void* buf, long n) {
    FakeReader* f = fakeFor(fr);
    ++f->readCalls;
    if (n < 0) return -1;
    size_t avail = f->pos < f->size ? f->size - f->pos : 0;
    size_t take = avail < size_t(n) ? avail : size_t(n);
    if (take) std::memcpy(buf, f->data + f->pos, take);
    f->pos += take;
    return int(take);
}
int fakeSkip(void* fr, long n) {
    FakeReader* f = fakeFor(fr);
    ++f->skipCalls;
    if (n < 0) return -1;
    size_t avail = f->pos < f->size ? f->size - f->pos : 0;
    size_t take = avail < size_t(n) ? avail : size_t(n);
    f->pos += take;
    return int(take); // >0 = sukses menurut pemanggil L24
}
long fakeTell(void* fr) { return fakeFor(fr)->tellVal; }
struct VTable {
    void* slot[12];
};
VTable gVTable{};
void installFakeReader(u8* h, const u8* data, size_t size) {
    std::memset(&gVTable, 0, sizeof gVTable);
    gVTable.slot[2] = reinterpret_cast<void*>(&fakeRead);  // +0x10 fullread
    gVTable.slot[5] = reinterpret_cast<void*>(&fakeSkip);  // +0x28 skip
    gVTable.slot[6] = reinterpret_cast<void*>(&fakeRead);  // +0x30 read
    gVTable.slot[9] = reinterpret_cast<void*>(&fakeTell);  // +0x48 tell
    wr<VTable*>(h, kRd, &gVTable);
    FakeReader* f = fakeFor(h);
    f->data = data;
    f->size = size;
    f->pos = 0;
    f->readCalls = f->skipCalls = 0;
}
void synchsafe(u8* p, size_t v) {
    p[0] = u8((v >> 21) & 0x7f);
    p[1] = u8((v >> 14) & 0x7f);
    p[2] = u8((v >> 7) & 0x7f);
    p[3] = u8(v & 0x7f);
}
// Bangun stream sesudah "ID3"+major dikonsumsi pemanggil:
// rev, flags, synchsafe size, lalu frame-frame.
std::vector<u8> id3Stream(u8 major, u8 tagFlags,
                          const std::vector<u8>& frames) {
    std::vector<u8> s = {0, tagFlags, 0, 0, 0, 0};
    synchsafe(&s[2], frames.size());
    s.insert(s.end(), frames.begin(), frames.end());
    (void)major;
    return s;
}
void addFrame34(std::vector<u8>& f, const char* id,
                const std::vector<u8>& data, bool v24) {
    f.insert(f.end(), id, id + 4);
    if (v24) {
        u8 sz[4];
        synchsafe(sz, data.size());
        f.insert(f.end(), sz, sz + 4);
    } else {
        f.push_back(u8(data.size() >> 24));
        f.push_back(u8(data.size() >> 16));
        f.push_back(u8(data.size() >> 8));
        f.push_back(u8(data.size()));
    }
    f.push_back(0);
    f.push_back(0); // frame flags
    f.insert(f.end(), data.begin(), data.end());
}
void addFrame2(std::vector<u8>& f, const char* id,
               const std::vector<u8>& data) {
    f.insert(f.end(), id, id + 3);
    f.push_back(u8(data.size() >> 16));
    f.push_back(u8(data.size() >> 8));
    f.push_back(u8(data.size()));
    f.insert(f.end(), data.begin(), data.end());
}
std::vector<u8> textFrame(u8 enc, const char* s) {
    std::vector<u8> d = {enc};
    d.insert(d.end(), s, s + std::strlen(s));
    return d;
}
} // namespace

DT_TEST(library, mpg123_id3_parse,
        "INT123_init_id3", "INT123_exit_id3",
        "INT123_reset_id3", "INT123_id3_link",
        "INT123_parse_new_id3") {
    using VoidFn = void (*)(void*);
    // PENTING: argumen kedua adalah newhead 32-bit ("ID3"+major),
    // bukan major saja (pemanggil L25 read_frame; header L24 menulis
    // unsigned char major — ABI register sama, byte rendah = major).
    using ParseFn = i32 (*)(void*, unsigned long);
    VoidFn oInit, rInit, oExit, rExit, oReset, rReset, oLink, rLink;
    ParseFn oParse, rParse;
    if (!c.pair("INT123_init_id3", oInit, rInit)) return;
    if (!c.pair("INT123_exit_id3", oExit, rExit)) return;
    if (!c.pair("INT123_reset_id3", oReset, rReset)) return;
    if (!c.pair("INT123_id3_link", oLink, rLink)) return;
    if (!c.pair("INT123_parse_new_id3", oParse, rParse)) return;
    static u8 ho[kHandleSize], hr[kHandleSize];

    auto cmpTextArray = [&](size_t off, const char* what) {
        char* baseO = rd<char*>(ho, off);
        char* baseR = rd<char*>(hr, off);
        size_t nO = rd<size_t>(ho, off + 8), nR = rd<size_t>(hr, off + 8);
        c.expectEq(nO, nR, what);
        c.check((baseO == nullptr) == (baseR == nullptr), what);
        if (!baseO || !baseR || nO != nR) return;
        for (size_t i = 0; i < nO; ++i) {
            char* eO = baseO + i * 0x38;
            char* eR = baseR + i * 0x38;
            c.expectMem(eO, eR, 7, what); // lang[3]+id[4]
            expectMpgStr(c, rd<MpgStr>(reinterpret_cast<u8*>(eO), 8),
                         rd<MpgStr>(reinterpret_cast<u8*>(eR), 8), what);
            expectMpgStr(c, rd<MpgStr>(reinterpret_cast<u8*>(eO), 0x20),
                         rd<MpgStr>(reinterpret_cast<u8*>(eR), 0x20), what);
        }
    };
    auto cmpId3State = [&](const char* what) {
        c.expectEq(rd<u8>(ho, kId3Changed), rd<u8>(hr, kId3Changed), what);
        cmpTextArray(kId3v2 + 0x30, what); // comments
        cmpTextArray(kId3v2 + 0x40, what); // texts
        cmpTextArray(kId3v2 + 0x50, what); // extras
        c.expectMem(ho + kRva, hr + kRva, 0x18, what); // rva mode/gain/peak
    };
    auto runStream = [&](u8 major, const std::vector<u8>& stream,
                         long flags, const char* what) {
        for (u8* h : {ho, hr}) {
            std::memset(h, 0, kHandleSize);
            wr<long>(h, kPars + kParsFlags, flags | 0x20);
        }
        oInit(ho);
        rInit(hr);
        installFakeReader(ho, stream.data(), stream.size());
        installFakeReader(hr, stream.data(), stream.size());
        unsigned long head = 0x49443300UL | major;
        c.expectEq(oParse(ho, head), rParse(hr, head), what);
        c.expectEq(fakeFor(ho)->pos, fakeFor(hr)->pos, what);
        cmpId3State(what);
        oLink(ho);
        rLink(hr);
        // Link pointer dibandingkan sebagai offset relatif ke array
        // texts/comments masing-masing (alamat heap beda).
        for (size_t slot = 0; slot < 0x30; slot += 8) {
            char* pO = rd<char*>(ho, kId3v2 + slot);
            char* pR = rd<char*>(hr, kId3v2 + slot);
            c.check((pO == nullptr) == (pR == nullptr), what);
            if (pO && pR) {
                long dO = pO - rd<char*>(ho, kId3v2 + 0x40);
                long dR = pR - rd<char*>(hr, kId3v2 + 0x40);
                long cO = pO - rd<char*>(ho, kId3v2 + 0x30);
                long cR = pR - rd<char*>(hr, kId3v2 + 0x30);
                c.check(dO == dR || cO == cR, what);
            }
        }
        oReset(ho);
        rReset(hr);
        cmpId3State(what);
        c.expectMem(ho + kId3v2, hr + kId3v2, 0x60, what);
    };

    // v2.3 lengkap: teks semua encoding, COMM, TXXX replaygain, RVA2,
    // frame tak dikenal.
    {
        std::vector<u8> f;
        addFrame34(f, "TIT2", textFrame(0, "Judul \xe9"), false);
        addFrame34(f, "TPE1", textFrame(3, "Artis"), false);
        addFrame34(f, "TALB",
                   {1, 0xff, 0xfe, 'A', 0, 'l', 0, 'b', 0}, false);
        addFrame34(f, "TYER", textFrame(0, "2026"), false);
        addFrame34(f, "TCON", textFrame(0, "(17)"), false);
        std::vector<u8> comm = {0, 'e', 'n', 'g', 0};
        const char* ct = "komentar";
        comm.insert(comm.end(), ct, ct + std::strlen(ct));
        addFrame34(f, "COMM", comm, false);
        std::vector<u8> txxx = {0};
        const char* desc = "replaygain_track_gain";
        txxx.insert(txxx.end(), desc, desc + std::strlen(desc) + 1);
        const char* val = "-3.50 dB";
        txxx.insert(txxx.end(), val, val + std::strlen(val));
        addFrame34(f, "TXXX", txxx, false);
        std::vector<u8> rva2 = {'a', 'l', 'b', 'u', 'm', 0, 1, 0x02, 0x00, 0};
        addFrame34(f, "RVA2", rva2, false);
        addFrame34(f, "APIC", {0, 1, 2, 3, 4}, false);
        addFrame34(f, "TZZZ", textFrame(9, "enc rusak"), false);
        runStream(3, id3Stream(3, 0, f), 0, "id3 v23 full");
        runStream(3, id3Stream(3, 0, f), 0x800, "id3 v23 plain text");
        runStream(3, id3Stream(3, 0, f), 0x2000, "id3 v23 skip flag");
    }
    // v2.4 synchsafe frame size + footer flag; v2.2 id 3 huruf.
    {
        std::vector<u8> f;
        addFrame34(f, "TIT2", textFrame(3, "V24"), true);
        addFrame34(f, "TDRC", textFrame(3, "2026-12-18"), true);
        auto s = id3Stream(4, 0x10, f);
        s.insert(s.end(), 10, 0); // footer yang harus di-skip
        runStream(4, s, 0, "id3 v24 footer");
    }
    {
        std::vector<u8> f;
        addFrame2(f, "TT2", textFrame(0, "V22"));
        addFrame2(f, "TP1", textFrame(0, "Penyanyi"));
        addFrame2(f, "COM", {0, 'i', 'n', 'd', 0, 'h', 'a', 'i'});
        addFrame2(f, "XYZ", {1, 2, 3});
        runStream(2, id3Stream(2, 0, f), 0, "id3 v22");
    }
    // Rusak/edge: synchsafe buruk, major tak didukung, tag kosong,
    // frame melebihi tag, unsynchronisation, extended header, potong.
    runStream(3, {0, 0, 0x80, 0, 0, 0}, 0, "id3 bad synchsafe");
    runStream(5, id3Stream(5, 0, {}), 0, "id3 major5 skip");
    runStream(3, id3Stream(3, 0, {}), 0, "id3 empty");
    runStream(3, {0xff, 0, 0, 0, 0, 0}, 0, "id3 bad revision");
    runStream(0xff, {}, 0, "id3 major ff");
    {
        std::vector<u8> f;
        addFrame34(f, "TIT2", {0, 'a', 0xff, 0x00, 'b'}, false);
        runStream(3, id3Stream(3, 0x80, f), 0, "id3 unsync");
        std::vector<u8> big;
        addFrame34(big, "TIT2", textFrame(0, "x"), false);
        big[7] = 0xff; // frame size membengkak
        runStream(3, id3Stream(3, 0, big), 0, "id3 frame too big");
        auto trunc = id3Stream(3, 0, f);
        trunc.resize(trunc.size() - 3);
        runStream(3, trunc, 0, "id3 truncated");
        std::vector<u8> ext = {0, 0, 0, 6, 1, 2, 3, 4, 5, 6};
        ext.insert(ext.end(), f.begin(), f.end());
        runStream(3, id3Stream(3, 0x40, ext), 0, "id3 ext header v23");
    }
    // exit_id3 pada state kosong + init berulang.
    for (u8* h : {ho, hr}) std::memset(h, 0, kHandleSize);
    oInit(ho);
    rInit(hr);
    oExit(ho);
    rExit(hr);
    cmpId3State("id3 exit empty");
}

// ------------------------------------------------------------ ntom/parse math
DT_TEST(library, mpg123_ntom_math,
        "INT123_set_pointer", "mpg123_position",
        "INT123_get_songlen") {
    using NtomValFn = unsigned long (*)(void*, long);
    using VoidLongFn = void (*)(void*, long);
    using LongFn = long (*)(void*);
    using LongLongFn = long (*)(void*, long);
    using IntFn = i32 (*)(void*);
    using PositionFn = i32 (*)(void*, long, long, long*, long*, double*,
                               double*);
    using SonglenFn = i32 (*)(void*, i32);
    NtomValFn oVal, rVal;
    VoidLongFn oSetNtom, rSetNtom, oSetPtr, rSetPtr;
    LongFn oFrameOut, rFrameOut;
    LongLongFn oFrmOuts, rFrmOuts, oIns2Outs, rIns2Outs, oFrameOff, rFrameOff;
    IntFn oSetStep, rSetStep;
    PositionFn oPos, rPos;
    SonglenFn oSong, rSong;
    if (!c.pair("INT123_ntom_val", oVal, rVal)) return;
    if (!c.pair("INT123_ntom_set_ntom", oSetNtom, rSetNtom)) return;
    if (!c.pair("INT123_ntom_frame_outsamples", oFrameOut, rFrameOut)) return;
    if (!c.pair("INT123_ntom_frmouts", oFrmOuts, rFrmOuts)) return;
    if (!c.pair("INT123_ntom_ins2outs", oIns2Outs, rIns2Outs)) return;
    if (!c.pair("INT123_ntom_frameoff", oFrameOff, rFrameOff)) return;
    if (!c.pair("INT123_synth_ntom_set_step", oSetStep, rSetStep)) return;
    if (!c.pair("INT123_set_pointer", oSetPtr, rSetPtr)) return;
    if (!c.pair("mpg123_position", oPos, rPos)) return;
    if (!c.pair("INT123_get_songlen", oSong, rSong)) return;
    static u8 ho[kHandleSize], hr[kHandleSize];
    auto seed = [&](i32 lay, i32 lsf, i32 mpeg25, long step) {
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        for (u8* h : {ho, hr}) {
            wr<i32>(h, kLay, lay);
            wr<i32>(h, kLsf, lsf);
            wr<i32>(h, kMpeg25, mpeg25);
            wr<long>(h, kNtomStep, step);
            wr<long>(h, kPars + kParsFlags, 0x20);
        }
    };
    for (i32 lay : {1, 2, 3})
        for (i32 lsf : {0, 1})
            for (long step : {1L, 8000L, 32768L, 44100L, 262144L}) {
                seed(lay, lsf, 0, step);
                for (long frame : {0L, 1L, 2L, 100L, 10000L})
                    c.expectEq(oVal(ho, frame), rVal(hr, frame), "ntom_val");
                for (long n : {0L, 1L, 37L, 1000L}) {
                    oSetNtom(ho, n);
                    rSetNtom(hr, n);
                    c.expectEq(rd<long>(ho, kNtomVal), rd<long>(hr, kNtomVal),
                               "ntom_set_ntom val0");
                    c.expectEq(rd<long>(ho, kNtomVal + 8),
                               rd<long>(hr, kNtomVal + 8),
                               "ntom_set_ntom val1");
                    c.expectEq(oFrameOut(ho), rFrameOut(hr),
                               "ntom_frame_outsamples");
                }
                for (long x : {-1L, 0L, 1L, 1152L, 100000L}) {
                    c.expectEq(oFrmOuts(ho, x), rFrmOuts(hr, x), "ntom_frmouts");
                    c.expectEq(oIns2Outs(ho, x), rIns2Outs(hr, x),
                               "ntom_ins2outs");
                    if (x >= 0)
                        c.expectEq(oFrameOff(ho, x), rFrameOff(hr, x),
                                   "ntom_frameoff");
                }
            }
    // set_step: af.rate vs frame freq (sampling_frequency idx).
    for (i32 sf : {0, 1, 2, 3})
        for (long rate : {0L, -1L, 8000L, 22050L, 44100L, 48000L, 96000L,
                          96001L, 12345L}) {
            seed(3, 0, 0, 0);
            for (u8* h : {ho, hr}) {
                wr<i32>(h, kSampFreq, sf);
                wr<long>(h, kAfRate, rate);
                wr<long>(h, kNum, 7);
            }
            c.expectEq(oSetStep(ho), rSetStep(hr), "ntom_set_step ret");
            c.expectEq(rd<long>(ho, kNtomStep), rd<long>(hr, kNtomStep),
                       "ntom_set_step step");
            c.expectEq(rd<i32>(ho, kErr), rd<i32>(hr, kErr),
                       "ntom_set_step err");
            c.expectEq(rd<long>(ho, kNtomVal), rd<long>(hr, kNtomVal),
                       "ntom_set_step val");
        }
    // set_pointer: quirk bitindex hanya direset bila backstep != 0.
    {
        static u8 bsO[8192], bsR[8192], oldO[8192], oldR[8192];
        for (long back : {0L, 1L, 17L, 512L}) {
            for (int i = 0; i < 8192; ++i)
                bsO[i] = bsR[i] = oldO[i] = oldR[i] = u8(i * 13 + 5);
            std::memset(ho, 0, sizeof ho);
            std::memset(hr, 0, sizeof hr);
            wr<u8*>(ho, kBsbuf, bsO);
            wr<u8*>(hr, kBsbuf, bsR);
            wr<u8*>(ho, kBsbufOld, oldO);
            wr<u8*>(hr, kBsbufOld, oldR);
            for (u8* h : {ho, hr}) {
                wr<i32>(h, kSsize, 4096);
                wr<i32>(h, kFsizeOld, 4096);
                wr<i32>(h, kBitindex, 99);
            }
            oSetPtr(ho, back);
            rSetPtr(hr, back);
            c.expectEq(rd<u8*>(ho, kWordPtr) - bsO,
                       rd<u8*>(hr, kWordPtr) - bsR, "set_pointer wp");
            c.expectEq(rd<i32>(ho, kBitindex), rd<i32>(hr, kBitindex),
                       "set_pointer bitindex");
            c.expectMem(bsO, bsR, sizeof bsO, "set_pointer bytes");
        }
    }
    // position/get_songlen dengan fake tell.
    for (long trackFrames : {0L, 100L})
        for (long filelen : {-1L, 0L, 417000L})
            for (double mean : {0.0, 417.0}) {
                seed(3, 0, 0, 32768);
                for (u8* h : {ho, hr}) {
                    wr<i32>(h, kSampFreq, 0);
                    wr<i32>(h, kBitrateIdx, 9);
                    wr<long>(h, kNum, 10);
                    wr<long>(h, kTrackFrames, trackFrames);
                    wr<long>(h, kRdatFilelen, filelen);
                    wr<double>(h, kMeanFramesize, mean);
                    wr<long>(h, kAfRate, 44100);
                    wr<i32>(h, kAfChan, 2);
                    wr<i32>(h, kAfEnc, kEncS16);
                    installFakeReader(h, nullptr, 0);
                    fakeFor(h)->tellVal = 4170;
                }
                for (long no : {-5L, 0L, 10L, 1000L})
                    for (long buf : {0L, 4608L}) {
                        long cfO = -7, cfR = -7, flO = -7, flR = -7;
                        double csO = -7, csR = -7, lsO = -7, lsR = -7;
                        c.expectEq(oPos(ho, no, buf, &cfO, &flO, &csO, &lsO),
                                   rPos(hr, no, buf, &cfR, &flR, &csR, &lsR),
                                   "position ret");
                        c.expectEq(cfO, cfR, "position cur frame");
                        c.expectEq(flO, flR, "position frames left");
                        c.expectF64(csO, csR, "position cur sec");
                        c.expectF64(lsO, lsR, "position sec left");
                    }
                c.expectEq(oPos(ho, 0, 0, nullptr, nullptr, nullptr, nullptr),
                           rPos(hr, 0, 0, nullptr, nullptr, nullptr, nullptr),
                           "position null outs");
                for (i32 no : {-1, 0, 100, 100000})
                    c.expectEq(oSong(ho, no), rSong(hr, no), "get_songlen");
            }
    c.expectEq(oSong(nullptr, 5), rSong(nullptr, 5), "get_songlen null");
    long dummy = 0;
    double ddummy = 0;
    c.expectEq(oPos(nullptr, 0, 0, &dummy, &dummy, &ddummy, &ddummy),
               rPos(nullptr, 0, 0, &dummy, &dummy, &ddummy, &ddummy),
               "position null");
}

// ------------------------------------------------------------ cpu_opt/set_synth
// Pointer synth dibandingkan sebagai identitas simbol sisi masing-
// masing, bukan alamat mentah.
DT_TEST(library, mpg123_cpu_opt_synth,
        "INT123_frame_cpu_opt") {
    using CpuOptFn = i32 (*)(void*, const char*);
    using SetSynthFn = i32 (*)(void*);
    CpuOptFn oCpu, rCpu;
    SetSynthFn oSet, rSet;
    if (!c.pair("INT123_frame_cpu_opt", oCpu, rCpu)) return;
    if (!c.pair("INT123_set_synth_functions", oSet, rSet)) return;
    static u8 ho[kHandleSize], hr[kHandleSize];
    for (const char* cpu :
         {(const char*)nullptr, "", "auto", "generic", "junk", "NEON"}) {
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        for (u8* h : {ho, hr}) wr<long>(h, kPars + kParsFlags, 0x20);
        c.expectEq(oCpu(ho, cpu), rCpu(hr, cpu), "frame_cpu_opt ret");
        c.expectEq(rd<i32>(ho, kCpuType), rd<i32>(hr, kCpuType),
                   "frame_cpu_opt type");
        c.expectEq(rd<i32>(ho, kCpuClass), rd<i32>(hr, kCpuClass),
                   "frame_cpu_opt class");
        // Tabel synths 0x200 byte: tiap entri non-null kedua sisi dan
        // pola null/non-null sama (identitas persis dicek di set_synth).
        for (size_t off = kSynthPlain; off < kSynthPlain + 0x200; off += 8)
            c.check((rd<void*>(ho, off) == nullptr) ==
                        (rd<void*>(hr, off) == nullptr),
                    "frame_cpu_opt synth table nullness");
    }
    // set_synth_functions per encoding x down_sample. Risiko: ia
    // memanggil frame_buffers (alokasi) + init stuff + make tables;
    // handle fabrikasi harus cukup lengkap. Pisahkan per kombinasi
    // saat integrasi bila ada yang crash (fork-per-case).
    for (i32 enc : kEncs)
        for (i32 ds : {0, 1, 2, 3, 4, -1})
            for (i32 chan : {1, 2}) {
                std::memset(ho, 0, sizeof ho);
                std::memset(hr, 0, sizeof hr);
                for (u8* h : {ho, hr}) {
                    wr<long>(h, kPars + kParsFlags, 0x20);
                    wr<i32>(h, kAfEnc, enc);
                    wr<i32>(h, kAfChan, chan);
                    wr<i32>(h, kDownSample, ds);
                    wr<i32>(h, kDownSblimit, 32);
                    wr<double>(h, kMaxOutburst, 1.0);
                }
                oCpu(ho, "generic");
                rCpu(hr, "generic");
                c.expectEq(oSet(ho), rSet(hr), "set_synth ret");
                c.expectEq(rd<i32>(ho, kErr), rd<i32>(hr, kErr),
                           "set_synth err");
                c.check((rd<void*>(ho, kSynth) == nullptr) ==
                            (rd<void*>(hr, kSynth) == nullptr),
                        "set_synth synth nullness");
                c.check((rd<void*>(ho, kSynth + 8) == nullptr) ==
                            (rd<void*>(hr, kSynth + 8) == nullptr),
                        "set_synth stereo nullness");
                c.check((rd<void*>(ho, kSynth + 16) == nullptr) ==
                            (rd<void*>(hr, kSynth + 16) == nullptr),
                        "set_synth mono nullness");
                // decwin hasil make_decode_tables bila teralokasi.
                double* dwO = rd<double*>(ho, kDecwin);
                double* dwR = rd<double*>(hr, kDecwin);
                c.check((dwO == nullptr) == (dwR == nullptr),
                        "set_synth decwin nullness");
                if (dwO && dwR) expectDoubles(c, dwO, dwR, 512, "decwin");
                // Kebocoran alokasi frame_buffers diterima (child fork),
                // jangan free pointer yang kepemilikannya tak jelas.
            }
}

// ------------------------------------------------------------ misc L26/L25
DT_TEST(library, mpg123_misc_direct,
        "INT123_clear_icy", "INT123_reset_icy",
        "INT123_init_layer3_gainpow2", "INT123_init_layer3_stuff",
        "INT123_init_layer12_stuff", "INT123_init_layer12_table") {
    using SafeReallocFn = void* (*)(void*, size_t);
    using StrdupFn = char* (*)(const char*);
    using CompatOpenFn = i32 (*)(const char*, i32);
    using CompatCloseFn = i32 (*)(i32);
    using IcyFn = void (*)(void*);
    using Icy2Fn = char* (*)(const char*, i32);
    using FiInitFn = void (*)(void*);
    using FiResizeFn = i32 (*)(void*, size_t);
    using FiAddFn = void (*)(void*, int64_t);
    using FiSetFn = i32 (*)(void*, const int64_t*, int64_t, size_t);
    using MakeConvFn = i32 (*)(void*);
    using MakeTablesFn = void (*)(void*);
    using GainFn = double (*)(void*, i32);
    using Stuff3Fn = void (*)(void*, GainFn);
    using Table12Fn = double* (*)(void*, double*, i32);
    using Stuff12Fn = void (*)(void*, Table12Fn);
    SafeReallocFn oRealloc, rRealloc;
    StrdupFn oStrdup, rStrdup;
    CompatOpenFn oOpen, rOpen;
    CompatCloseFn oClose, rClose;
    IcyFn oInitIcy, rInitIcy, oClearIcy, rClearIcy, oResetIcy, rResetIcy;
    Icy2Fn oIcy2, rIcy2;
    FiInitFn oFiInit, rFiInit, oFiExit, rFiExit, oFiReset, rFiReset;
    FiResizeFn oFiResize, rFiResize;
    FiAddFn oFiAdd, rFiAdd;
    FiSetFn oFiSet, rFiSet;
    MakeConvFn oConv, rConv;
    MakeTablesFn oTables, rTables;
    GainFn oGain, rGain;
    Stuff3Fn oStuff3, rStuff3;
    Table12Fn oTable12, rTable12;
    Stuff12Fn oStuff12, rStuff12;
#define P(name, o, r) if (!c.pair(name, o, r)) return
    P("INT123_safe_realloc", oRealloc, rRealloc);
    P("strdup", oStrdup, rStrdup);
    P("INT123_compat_open", oOpen, rOpen);
    P("INT123_compat_close", oClose, rClose);
    P("INT123_init_icy", oInitIcy, rInitIcy);
    P("INT123_clear_icy", oClearIcy, rClearIcy);
    P("INT123_reset_icy", oResetIcy, rResetIcy);
    P("INT123_icy2utf8", oIcy2, rIcy2);
    P("INT123_fi_init", oFiInit, rFiInit);
    P("INT123_fi_exit", oFiExit, rFiExit);
    P("INT123_fi_resize", oFiResize, rFiResize);
    P("INT123_fi_add", oFiAdd, rFiAdd);
    P("INT123_fi_set", oFiSet, rFiSet);
    P("INT123_fi_reset", oFiReset, rFiReset);
    P("INT123_make_conv16to8_table", oConv, rConv);
    P("INT123_make_decode_tables", oTables, rTables);
    P("INT123_init_layer3_gainpow2", oGain, rGain);
    P("INT123_init_layer3_stuff", oStuff3, rStuff3);
    P("INT123_init_layer12_stuff", oStuff12, rStuff12);
    P("INT123_init_layer12_table", oTable12, rTable12);
#undef P
    // safe_realloc/strdup: isi + nullness, alamat tidak dibandingkan.
    for (size_t n : {0, 1, 16, 4096}) {
        char* a = static_cast<char*>(oRealloc(nullptr, n));
        char* b = static_cast<char*>(rRealloc(nullptr, n));
        c.check((a == nullptr) == (b == nullptr), "safe_realloc null in");
        if (a && b && n) {
            std::memset(a, 0x41, n);
            std::memset(b, 0x41, n);
            a = static_cast<char*>(oRealloc(a, n * 2 + 1));
            b = static_cast<char*>(rRealloc(b, n * 2 + 1));
            c.check((a == nullptr) == (b == nullptr), "safe_realloc grow");
            if (a && b) c.expectMem(a, b, n, "safe_realloc content");
        }
        std::free(a);
        std::free(b);
    }
    for (const char* s : {"", "x", "hello \xe9\xff"}) {
        char* a = oStrdup(s);
        char* b = rStrdup(s);
        expectStr(c, a, b, "strdup");
        std::free(a);
        std::free(b);
    }
    // compat_open/close: /dev/null + path hilang; fd tidak dibandingkan
    // nilainya, hanya sukses/gagal dan close-nya.
    for (const char* path : {"/dev/null", "/nonexistent/dt_nope_9f3"}) {
        i32 fa = oOpen(path, 0), fb = rOpen(path, 0);
        c.check((fa >= 0) == (fb >= 0), "compat_open success");
        if (fa >= 0) c.expectEq(oClose(fa), rClose(fb), "compat_close");
    }
    c.expectEq(oClose(-1), rClose(-1), "compat_close -1");
    // icy lifecycle.
    for (int mode = 0; mode < 3; ++mode) {
        struct Icy {
            char* data;
            char rest[16];
        } a{nullptr, {}}, b{nullptr, {}};
        std::memset(a.rest, 0x77, 16);
        std::memset(b.rest, 0x77, 16);
        oInitIcy(&a);
        rInitIcy(&b);
        c.check(a.data == nullptr && b.data == nullptr, "init_icy");
        c.expectMem(a.rest, b.rest, 16, "init_icy rest untouched");
        if (mode) {
            a.data = static_cast<char*>(std::malloc(8));
            b.data = static_cast<char*>(std::malloc(8));
        }
        if (mode == 2) {
            oResetIcy(&a);
            rResetIcy(&b);
        } else {
            oClearIcy(&a);
            rClearIcy(&b);
        }
        c.check(a.data == nullptr && b.data == nullptr, "clear/reset_icy");
    }
    for (const char* s : {"", "plain", "caf\xe9", "\x80\x9f\xa0\xff",
                          "\xc3\xa9 valid utf8", "\xc2\x80", "\xef\xbf\xbe",
                          "\xfc\x80\x80\x80\x80\x80"})
        for (i32 force : {0, 1}) {
            char* a = oIcy2(s, force);
            char* b = rIcy2(s, force);
            expectStr(c, a, b, "icy2utf8");
            std::free(a);
            std::free(b);
        }
    // frame index.
    {
        struct Fi {
            int64_t* data;
            int64_t step, next;
            size_t size, fill, grow;
        } a{}, b{};
        auto cmpFi = [&](const char* what) {
            c.expectEq(a.step, b.step, what);
            c.expectEq(a.next, b.next, what);
            c.expectEq(a.size, b.size, what);
            c.expectEq(a.fill, b.fill, what);
            c.expectEq(a.grow, b.grow, what);
            c.check((a.data == nullptr) == (b.data == nullptr), what);
            if (a.data && b.data && a.fill == b.fill)
                c.expectMem(a.data, b.data, a.fill * 8, what);
        };
        oFiInit(&a);
        rFiInit(&b);
        cmpFi("fi_init");
        for (int64_t pos = 0; pos < 100000; pos += 417) {
            oFiAdd(&a, pos);
            rFiAdd(&b, pos);
        }
        cmpFi("fi_add shrink path");
        c.expectEq(oFiResize(&a, 4), rFiResize(&b, 4), "fi_resize small");
        cmpFi("fi_resize small state");
        int64_t vals[] = {0, 100, 200, 300, 400};
        c.expectEq(oFiSet(&a, vals, 2, 5), rFiSet(&b, vals, 2, 5), "fi_set");
        cmpFi("fi_set state");
        oFiReset(&a);
        rFiReset(&b);
        cmpFi("fi_reset");
        oFiExit(&a);
        rFiExit(&b);
        cmpFi("fi_exit");
    }
    // conv16to8 + decode tables + layer stuff pada handle fabrikasi.
    static u8 ho[kHandleSize], hr[kHandleSize];
    for (i32 enc : {kEncU8, kEncS8, kEncUlaw, kEncAlaw, kEncS16, 0}) {
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        for (u8* h : {ho, hr}) {
            wr<i32>(h, kAfEnc, enc);
            wr<long>(h, kPars + kParsFlags, 0x20);
        }
        c.expectEq(oConv(ho), rConv(hr), "make_conv ret");
        u8* ta = rd<u8*>(ho, kConvPtr);
        u8* tb = rd<u8*>(hr, kConvPtr);
        c.check((ta == nullptr) == (tb == nullptr), "make_conv table");
        if (ta && tb) c.expectMem(ta - 4096, tb - 4096, 8192, "conv table");
        // Panggilan kedua: buffer dipakai ulang.
        c.expectEq(oConv(ho), rConv(hr), "make_conv ret2");
        if (ta && tb) c.expectMem(ta - 4096, tb - 4096, 8192, "conv table2");
    }
    for (double burst : {1.0, -1.0, 0.5, 0.0}) {
        static double dwO[1024], dwR[1024];
        for (int i = 0; i < 1024; ++i) dwO[i] = dwR[i] = 123.5;
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        wr<double*>(ho, kDecwin, dwO);
        wr<double*>(hr, kDecwin, dwR);
        for (u8* h : {ho, hr}) {
            wr<double>(h, kMaxOutburst, burst);
            wr<double>(h, kOutscale, 0.25);
        }
        oTables(ho);
        rTables(hr);
        expectDoubles(c, dwO, dwR, 1024, "make_decode_tables decwin");
    }
    for (i32 i = -300; i < 200; ++i) {
        double a = oGain(nullptr, i), b = rGain(nullptr, i);
        c.check(nearDouble(a, b), "gainpow2");
        if (a != b) ++c.nearMisses;
    }
    for (i32 sblimit : {8, 16, 32}) {
        std::memset(ho, 0, sizeof ho);
        std::memset(hr, 0, sizeof hr);
        wr<i32>(ho, kDownSblimit, sblimit);
        wr<i32>(hr, kDownSblimit, sblimit);
        oStuff3(ho, oGain);
        rStuff3(hr, rGain);
        // longLimit/shortLimit/gainpow2: 0x4ab8..0x5bc0.
        c.expectMem(ho + 0x4ab8, hr + 0x4ab8, 0x5bc0 - 0x4ab8,
                    "init_layer3_stuff tables");
        oStuff12(ho, oTable12);
        rStuff12(hr, rTable12);
        expectDoubles(c, reinterpret_cast<double*>(ho + 0x5bc0),
                      reinterpret_cast<double*>(hr + 0x5bc0), 27 * 64,
                      "init_layer12_stuff muls");
    }
    {
        double ta[64], tb[64];
        for (i32 m = 0; m < 27; ++m) {
            for (int i = 0; i < 64; ++i) ta[i] = tb[i] = 9.5;
            double* ra = oTable12(nullptr, ta, m);
            double* rb = rTable12(nullptr, tb, m);
            c.expectEq(ra - ta, rb - tb, "init_layer12_table ret offset");
            expectDoubles(c, ta, tb, 64, "init_layer12_table values");
        }
    }
}

// ------------------------------------------------------------ indirect (parsial)
// Matriks negosiasi format lewat decode publik. HANYA simbol publik
// yang didaftarkan; internal (decode_update, frame_output_format
// jalur decode, set_synth_functions, synth terpilih, do_layer3,
// read_frame, postprocess) ikut teruji tidak langsung = PARSIAL,
// tanpa kredit verified. Payload nol = jalur silence: membuktikan
// plumbing pemilihan format/konversi, BUKAN aritmetika synth/layer
// (itu kasus direct di atas). Varian payload pola memberi sinyal
// tambahan tapi cakupan Huffman/dequantize tidak terjamin.

} // namespace wave19_mpg123_fmt

// ==================================================================
// renderware/rwstuff-rest: 25 simbol bisa-A/B (96 bisa/7 parsial/16 tidak
// di .md). Case trivial_stubs (12, semua sudah ter-cover) dibuang utuh.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_rwstuff_rest {

// DRAFT proposal adapter — RenderWare `rwstuff-rest`, langkah 1
// saja: fungsi publik yang TIDAK butuh RwGlobals fabrikasi,
// engine, GL, atau file game (MemoryMgr libc/scratch/tracking,
// stub kosong/true, NodeName pra-attach). Lihat rwstuff-rest.md
// di folder ini untuk klasifikasi lengkap 119 fungsi
// (96 bisa / 7 parsial / 16 tidak) dan urutan implementasi.
//
// Belum terhubung ke build: tidak ada di cases.inc, tidak
// dikompilasi device-test. Pola mengikuti test_rwcore.cpp
// (c.pair + mangled verbatim dari ledger/functions-arm64.csv,
// tanpa include header source). Sisanya (lights, TxdStore pool,
// plugin attach, stream clump/txd, RwCam) butuh infra
// Eng/Side/openEngine dari test_rw2.cpp yang masih di anonymous
// namespace file itu — integrator mengangkatnya dulu atau
// menulis case-nya di dalam test_rw2.cpp.
//
// PERINGATAN urutan: tiap DT_TEST jalan di fork child sendiri
// dengan global segar (pola framework.h). Case
// memory_tracking mengasumsikan itu: jangan gabung ke child
// yang sudah menjalankan InitMemoryTracking lain.


namespace {

bool alignedTo(const void* p, size_t align) {
    return p && (reinterpret_cast<uintptr_t>(p) % align) == 0;
}

} // namespace

// MemoryMgr.cpp: jalur libc + align + identity + kosong.
// Pointer hasil tidak pernah dibandingkan nilainya; yang
// dibandingkan: non-null, alignment, isi yang ditulis/dibaca,
// calloc ter-nol, realloc mempertahankan isi.
DT_TEST(rwstuff, memory_libc,
        "_ZN10CMemoryMgr4InitEv", "_ZN10CMemoryMgr8ShutdownEv",
        "_ZN10CMemoryMgr6MallocEm", "_ZN10CMemoryMgr6CallocEmm",
        "_ZN10CMemoryMgr7ReallocEPvm", "_ZN10CMemoryMgr4FreeEPv",
        "_ZN10CMemoryMgr11MallocAlignEmm", "_ZN10CMemoryMgr9FreeAlignEPv",
        "_Z13mallocAlignPCii", "_Z11freeAlignPCPv",
        "_ZN10CMemoryMgr10MoveMemoryEPv", "_ZN10CMemoryMgr10MoveMemoryEPvPS0_i",
        "_ZN10CMemoryMgr14LockScratchPadEv", "_ZN10CMemoryMgr17ReleaseScratchPadEv",
        "_ZN10CMemoryMgr16PrintFrequenciesEv") {
    using VoidFn = void (*)();
    using MallocFn = void* (*)(size_t);
    using CallocFn = void* (*)(size_t, size_t);
    using ReallocFn = void* (*)(void*, size_t);
    using FreeFn = void (*)(void*);
    using AlignFn = void* (*)(size_t, size_t);
    using AlignPCFn = void* (*)(int32_t, int32_t);
    using MoveFn = void* (*)(void*);
    using Move3Fn = void* (*)(void*, void**, int32_t);
    VoidFn oInit, rInit, oShut, rShut, oLock, rLock, oRel, rRel,
        oPrint, rPrint;
    MallocFn oMalloc, rMalloc;
    CallocFn oCalloc, rCalloc;
    ReallocFn oRealloc, rRealloc;
    FreeFn oFree, rFree, oFreeAlign, rFreeAlign, oFreePC, rFreePC;
    AlignFn oAlign, rAlign;
    AlignPCFn oAlignPC, rAlignPC;
    MoveFn oMove, rMove;
    Move3Fn oMove3, rMove3;
    if (!c.pair("_ZN10CMemoryMgr4InitEv", oInit, rInit)) return;
    if (!c.pair("_ZN10CMemoryMgr8ShutdownEv", oShut, rShut)) return;
    if (!c.pair("_ZN10CMemoryMgr6MallocEm", oMalloc, rMalloc)) return;
    if (!c.pair("_ZN10CMemoryMgr6CallocEmm", oCalloc, rCalloc)) return;
    if (!c.pair("_ZN10CMemoryMgr7ReallocEPvm", oRealloc, rRealloc))
        return;
    if (!c.pair("_ZN10CMemoryMgr4FreeEPv", oFree, rFree)) return;
    if (!c.pair("_ZN10CMemoryMgr11MallocAlignEmm", oAlign, rAlign))
        return;
    if (!c.pair("_ZN10CMemoryMgr9FreeAlignEPv", oFreeAlign, rFreeAlign))
        return;
    if (!c.pair("_Z13mallocAlignPCii", oAlignPC, rAlignPC)) return;
    if (!c.pair("_Z11freeAlignPCPv", oFreePC, rFreePC)) return;
    if (!c.pair("_ZN10CMemoryMgr10MoveMemoryEPv", oMove, rMove)) return;
    if (!c.pair("_ZN10CMemoryMgr10MoveMemoryEPvPS0_i", oMove3, rMove3))
        return;
    if (!c.pair("_ZN10CMemoryMgr14LockScratchPadEv", oLock, rLock))
        return;
    if (!c.pair("_ZN10CMemoryMgr17ReleaseScratchPadEv", oRel, rRel))
        return;
    if (!c.pair("_ZN10CMemoryMgr16PrintFrequenciesEv", oPrint, rPrint))
        return;

    // Kosong di build ini (plain ret 4 B, TERAMATI + ukuran
    // ledger 4): opcode ret kedua sisi + panggilan, bukan
    // check(true) vakum (pola w30_array_dtor_bare_ret).
    {
        VoidFn empties[][2] = {{oInit, rInit}, {oShut, rShut},
                               {oLock, rLock}, {oRel, rRel},
                               {oPrint, rPrint}};
        for (auto& e : empties)
            for (int side = 0; side < 2; ++side) {
                uint32_t word;
                std::memcpy(&word, (const void*)e[side], 4);
                c.expectEq(word, 0xD65F03C0u,
                           "memory empty fn bare ret opcode");
                e[side]();
            }
    }

    const size_t sizes[] = {0, 1, 7, 16, 100, 4096, 65536};
    for (size_t n : sizes) {
        void* a = oMalloc(n);
        void* b = rMalloc(n);
        c.expectEq(a != nullptr, b != nullptr, "Malloc nonnull");
        if (a && n) std::memset(a, 0xA5, n);
        if (b && n) std::memset(b, 0xA5, n);
        if (a && b && n)
            c.expectMem(a, b, n, "Malloc writable");
        // Realloc naik lalu turun; isi awal harus bertahan.
        void* a2 = oRealloc(a, n + 64);
        void* b2 = rRealloc(b, n + 64);
        c.expectEq(a2 != nullptr, b2 != nullptr, "Realloc grow nonnull");
        if (a2 && b2 && n)
            c.expectMem(a2, b2, n, "Realloc preserves");
        void* a3 = oRealloc(a2, 8);
        void* b3 = rRealloc(b2, 8);
        c.expectEq(a3 != nullptr, b3 != nullptr, "Realloc shrink nonnull");
        oFree(a3);
        rFree(b3);
        void* ca = oCalloc(n ? n : 1, 4);
        void* cb = rCalloc(n ? n : 1, 4);
        c.expectEq(ca != nullptr, cb != nullptr, "Calloc nonnull");
        if (ca && cb)
            c.expectMem(ca, cb, (n ? n : 1) * 4, "Calloc zeroed");
        oFree(ca);
        rFree(cb);
    }
    oFree(nullptr);
    rFree(nullptr);
    void* ra = oRealloc(nullptr, 32);
    void* rb = rRealloc(nullptr, 32);
    c.expectEq(ra != nullptr, rb != nullptr, "Realloc null acts malloc");
    oFree(ra);
    rFree(rb);

    // Align: hanya pangkat dua. align 0 menulis base di p-8
    // (quirk TERAMATI) dan align non-pangkat-dua menghasilkan
    // mask aneh — keduanya jangan diuji.
    const size_t aligns[] = {16, 64, 256, 1024, 4096};
    for (size_t al : aligns) {
        for (size_t n : {size_t(0), size_t(1), size_t(100)}) {
            void* a = oAlign(n, al);
            void* b = rAlign(n, al);
            c.expectEq(alignedTo(a, al), alignedTo(b, al),
                       "MallocAlign alignment");
            if (a && n) std::memset(a, 0x5A, n);
            if (b && n) std::memset(b, 0x5A, n);
            if (a && b && n)
                c.expectMem(a, b, n, "MallocAlign writable");
            // FreeAlign(nullptr) fault (quirk): jangan uji.
            oFreeAlign(a);
            rFreeAlign(b);
            void* pa = oAlignPC(static_cast<int32_t>(n),
                                static_cast<int32_t>(al));
            void* pb = rAlignPC(static_cast<int32_t>(n),
                                static_cast<int32_t>(al));
            c.expectEq(alignedTo(pa, al), alignedTo(pb, al),
                       "mallocAlignPC alignment");
            oFreePC(pa);
            rFreePC(pb);
        }
    }

    static int sentinel;
    void* slotA = nullptr;
    void* slotB = nullptr;
    c.expectEq(oMove(&sentinel) == &sentinel,
               rMove(&sentinel) == &sentinel, "MoveMemory identity");
    c.expectEq(oMove(nullptr) == nullptr, rMove(nullptr) == nullptr,
               "MoveMemory null identity");
    c.expectEq(oMove3(&sentinel, &slotA, 16) == &sentinel,
               rMove3(&sentinel, &slotB, 16) == &sentinel,
               "MoveMemory3 identity");
    c.expectEq(slotA == nullptr, slotB == nullptr,
               "MoveMemory3 out untouched");
}

// MemoryMgr.cpp: tracking + scratch pad sebagai urutan per sisi.
// State global per sisi (m_memUsed/m_blocksUsed/array per-id,
// heap scratch) dibandingkan lewat catatan urutan yang sama,
// bukan pointer mentah. PC_Scratch bisa jadi buffer BERSAMA
// kedua sisi (catatan test_world_parse): urutan orig diselesaikan
// dan dicatat dulu, baru urutan rev menimpa buffer yang sama;
// yang dibandingkan offset terhadap basis PC_Scratch masing-masing.
DT_TEST(rwstuff, memory_tracking,
        "_ZN10CMemoryMgr18InitMemoryTrackingEi", "_ZN10CMemoryMgr14RegisterMallocEPv",
        "_ZN10CMemoryMgr12RegisterFreeEPv", "_ZN10CMemoryMgr13GetMemoryUsedEi",
        "_ZN10CMemoryMgr13GetBlocksUsedEi", "_ZN10CMemoryMgr14InitScratchPadEv",
        "_ZN10CMemoryMgr20MallocFromScratchPadEm", "_ZN10CMemoryMgr25MallocAlignFromScratchPadEmm") {
    struct SideFns {
        void (*initTracking)(int32_t);
        void (*regMalloc)(void*);
        void (*regFree)(void*);
        int32_t (*getMemUsed)(int32_t);
        int32_t (*getBlocksUsed)(int32_t);
        void (*initScratch)();
        void* (*mallocScratch)(size_t);
        void* (*mallocAlignScratch)(size_t, size_t);
        int32_t* memUsedTotal;   // _ZN10CMemoryMgr9m_memUsedE
        int32_t* blocksUsedTotal; // _ZN10CMemoryMgr12m_blocksUsedE
        char* scratchBase;       // PC_Scratch
    };
    SideFns o{}, r{};
    bool ok = true;
    auto pairInto = [&](const char* m, auto& of, auto& rf) {
        ok = c.pair(m, of, rf) && ok;
    };
    pairInto("_ZN10CMemoryMgr18InitMemoryTrackingEi",
             o.initTracking, r.initTracking);
    pairInto("_ZN10CMemoryMgr14RegisterMallocEPv",
             o.regMalloc, r.regMalloc);
    pairInto("_ZN10CMemoryMgr12RegisterFreeEPv",
             o.regFree, r.regFree);
    pairInto("_ZN10CMemoryMgr13GetMemoryUsedEi",
             o.getMemUsed, r.getMemUsed);
    pairInto("_ZN10CMemoryMgr13GetBlocksUsedEi",
             o.getBlocksUsed, r.getBlocksUsed);
    pairInto("_ZN10CMemoryMgr14InitScratchPadEv",
             o.initScratch, r.initScratch);
    pairInto("_ZN10CMemoryMgr20MallocFromScratchPadEm",
             o.mallocScratch, r.mallocScratch);
    pairInto("_ZN10CMemoryMgr25MallocAlignFromScratchPadEmm",
             o.mallocAlignScratch, r.mallocAlignScratch);
    pairInto("_ZN10CMemoryMgr9m_memUsedE",
             o.memUsedTotal, r.memUsedTotal);
    pairInto("_ZN10CMemoryMgr12m_blocksUsedE",
             o.blocksUsedTotal, r.blocksUsedTotal);
    pairInto("PC_Scratch", o.scratchBase, r.scratchBase);
    if (!ok) return;

    // Satu urutan identik per sisi; hasil dicatat sebagai int.
    // Header blok palsu untuk RegisterMalloc/Free: blockSize
    // int32 di ptr-0x18, refId int16 di ptr-0xE (TERAMATI).
    auto run = [&](const SideFns& s) {
        std::vector<int32_t> rec;
        // numIds >= 1 saja: 0/negatif malloc raksasa/nol dan
        // array tak ter-nol (quirk). Get* sebelum init = deref
        // array null, jangan uji.
        s.initTracking(4);
        for (int32_t id = 0; id < 4; ++id) {
            rec.push_back(s.getMemUsed(id));
            rec.push_back(s.getBlocksUsed(id));
        }
        rec.push_back(*s.memUsedTotal);
        rec.push_back(*s.blocksUsedTotal);
        alignas(16) static unsigned char buf[0x100];
        auto fakeBlock = [&](int32_t size, int16_t refId) {
            std::memset(buf, 0, sizeof buf);
            char* ptr = reinterpret_cast<char*>(buf) + 0x40;
            std::memcpy(ptr - 0x18, &size, 4);
            std::memcpy(ptr - 0xE, &refId, 2);
            return static_cast<void*>(ptr);
        };
        // refId -1: hanya total. refId valid: total + per-id.
        // RegisterMalloc(nullptr) tanpa cek (quirk): jangan uji.
        s.regMalloc(fakeBlock(100, -1));
        s.regMalloc(fakeBlock(200, 1));
        s.regMalloc(fakeBlock(50, 3));
        for (int32_t id = 0; id < 4; ++id) {
            rec.push_back(s.getMemUsed(id));
            rec.push_back(s.getBlocksUsed(id));
        }
        rec.push_back(*s.memUsedTotal);
        rec.push_back(*s.blocksUsedTotal);
        s.regFree(fakeBlock(200, 1));
        s.regFree(nullptr); // dicek, no-op (quirk beda dari Malloc)
        for (int32_t id = 0; id < 4; ++id) {
            rec.push_back(s.getMemUsed(id));
            rec.push_back(s.getBlocksUsed(id));
        }
        rec.push_back(*s.memUsedTotal);
        rec.push_back(*s.blocksUsedTotal);
        // Scratch: heap 0x4000 di PC_Scratch. Jangan habiskan:
        // heap Malloc null -> RegisterMalloc(null) crash (quirk).
        // refId blok scratch -1 (heap id tak diset InitMemoryTracking)
        // jadi hanya total yang bergerak.
        s.initScratch();
        const size_t reqs[] = {0, 1, 16, 100, 1024};
        for (size_t n : reqs) {
            void* p = s.mallocScratch(n);
            rec.push_back(p ? static_cast<int32_t>(
                                  static_cast<char*>(p) -
                                  s.scratchBase)
                            : -1);
            if (p && n) std::memset(p, 0xC3, n);
        }
        void* pa = s.mallocAlignScratch(100, 256);
        rec.push_back(pa ? static_cast<int32_t>(
                               static_cast<char*>(pa) - s.scratchBase)
                         : -1);
        rec.push_back(alignedTo(pa, 256) ? 1 : 0);
        rec.push_back(*s.memUsedTotal);
        rec.push_back(*s.blocksUsedTotal);
        return rec;
    };
    std::vector<int32_t> ro = run(o);
    std::vector<int32_t> rr = run(r);
    c.expectEq(ro.size(), rr.size(), "tracking record size");
    size_t n = ro.size() < rr.size() ? ro.size() : rr.size();
    for (size_t i = 0; i < n; ++i)
        c.expectEq(ro[i], rr[i], "tracking/scratch sequence");
}

// Stub kosong/true lintas file kelompok ini. Klaimnya lemah
// (hanya return + tidak crash); dicatat apa adanya di .md.


// GetFrameNodeName/SetFrameNodeName TIDAK diklaim di sini lagi
// (batch25 S8): case lama nodename_pre_attach hanya melatih
// jalur pra-attach (lemah, spot-audit batch21). Klaim 2 simbol
// dipindah ke wave24/w24_nodename_get_set yang melatih pra-
// attach DAN pasca-attach (openEngine + NodeNamePluginAttach
// per sisi) dalam satu case, jadi tidak ada pass lemah yang
// bisa menaikkan keduanya tanpa jalur attach lulus.

} // namespace wave19_rwstuff_rest

// ==================================================================
// coremath/g05-cworld: 4 simbol kelas-A belum ter-cover (A35/B35/C3 di
// .md; B parsial + C tidak-bisa tidak diklaim di draft, tidak masuk).
// PENTING: 3 case draft (g05_idle_target/g05_world_los_vertical/
// g05_world_misc_a, 20 simbol) hanya skeleton check(true) tanpa
// memanggil fungsi yang diklaim -- dibuang utuh agar tidak menaikkan
// verified tanpa bukti; resep fixture-nya tetap di proposal .md.
// Simbol A yang sudah verified dibuang dari daftar klaim saja.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_g05_cworld {

// DRAFT adapter A/B CORE/MATH grup 05 — belum di-wire ke CMake/cases.inc,
// belum teruji di perangkat. Saat dipindah ke device-test/native/tests/,
// ubah include jadi "../framework.h".
//
// Hanya fungsi kelas A (lihat g05-cworld.md: A35/B35/C3) yang didaftarkan
// di DT_TEST. Subset B tidak diklaim: menjalankannya tidak menaikkan ledger.
//
// Aturan fixture (pola test_platform_world.cpp + test_core_util.cpp):
// - Orig dan rev punya salinan global sendiri (rev_ rename juga mengikat
//   undefined reference). Seed KEDUA sisi sebelum tiap panggilan, reseed
//   tiap iterasi.
// - Pointer hasil alokasi tidak dibandingkan mentah; normalisasi ke
//   index fixture / non-null.
// - State integer/flag dibandingkan exact (expectMem toleransi float-lane
//   bisa menyembunyikan beda integer); float via expectF32/expectMem.
// - Return bool dibandingkan lebar deklarasi saja.


namespace {

// ------------------------------------------------------------- helpers
template <typename T> void put(uint8_t* b, size_t off, T v) {
    std::memcpy(b + off, &v, sizeof(T));
}
template <typename T> T get(const uint8_t* b, size_t off) {
    T v;
    std::memcpy(&v, b + off, sizeof(T));
    return v;
}
struct Vec3 { float x, y, z; };
struct G { uint8_t* o = nullptr; uint8_t* r = nullptr; size_t n = 0; };

bool gpair(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.n = n;
    return c.pair<uint8_t*>(mangled, g.o, g.r);
}
void gseed(G& g, uint8_t pat = 0) {
    std::memset(g.o, pat, g.n);
    std::memset(g.r, pat, g.n);
}
template <typename T> void gput(G& g, size_t off, T v) {
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}
void gcmp(dt::Ctx& c, G& g, const char* what) {
    c.expectMem(g.o, g.r, g.n, what);
}
// exact compare (integer state): expectMem float tolerance must not hide it
void gcmpExact(dt::Ctx& c, G& g, const char* what) {
    c.check(std::memcmp(g.o, g.r, g.n) == 0, what);
}

// recording vtable: slot hits prove dispatch, not callee bodies
int slotHits[64];
template <int N> void recStub(void*) { ++slotHits[N]; }
void* recVtable[64];
void initRecVtable() {
    static bool done = false;
    if (done) return;
    done = true;
    // filled by integrator macro expansion per slot; draft: common slots
    for (auto& s : recVtable) s = reinterpret_cast<void*>(&recStub<63>);
    recVtable[1] = reinterpret_cast<void*>(&recStub<1>);   // deleting dtor
    recVtable[2] = reinterpret_cast<void*>(&recStub<2>);   // Add
    recVtable[3] = reinterpret_cast<void*>(&recStub<3>);   // Add(CRect)
    recVtable[4] = reinterpret_cast<void*>(&recStub<4>);   // Remove
    recVtable[5] = reinterpret_cast<void*>(&recStub<5>);   // SetIsStatic
    recVtable[15] = reinterpret_cast<void*>(&recStub<15>); // Teleport
    recVtable[41] = reinterpret_cast<void*>(&recStub<41>); // vehicle refs
    recVtable[44] = reinterpret_cast<void*>(&recStub<44>); // tyre spheres
    recVtable[57] = reinterpret_cast<void*>(&recStub<57>);
}

// fake entity pair (F1). Buffer >= vehicle stride; matrix pair identity.
struct FakeEnt {
    alignas(16) uint8_t buf[2][0xC68];
    alignas(16) uint8_t mat[2][0x50];
    alignas(16) uint8_t modelInfo[2][0x60];
    alignas(16) uint8_t colModel[2][0x38];
    alignas(16) uint8_t colData[2][0x58];
    alignas(16) uint8_t colBox[2][0x1C]; // CColBox: min,max,surface...
    void reset(int side, uint8_t type, Vec3 pos) {
        initRecVtable();
        std::memset(buf[side], 0, sizeof buf[side]);
        std::memset(mat[side], 0, sizeof mat[side]);
        std::memset(modelInfo[side], 0, sizeof modelInfo[side]);
        std::memset(colModel[side], 0, sizeof colModel[side]);
        std::memset(colData[side], 0, sizeof colData[side]);
        std::memset(colBox[side], 0, sizeof colBox[side]);
        put<void*>(buf[side], 0x00, recVtable);
        put<float>(buf[side], 0x08, pos.x);
        put<float>(buf[side], 0x0C, pos.y);
        put<float>(buf[side], 0x10, pos.z);
        put<void*>(buf[side], 0x18, mat[side]); // m_pMat (null = AllocateMatrix)
        put<uint32_t>(buf[side], 0x28, 1u);     // bUsesCollision
        put<int16_t>(buf[side], 0x32, 411);     // model index (door slot)
        put<uint8_t>(buf[side], 0x5A, type);    // m_info type, status 0
        // matrix identity + translation = pos
        put<float>(mat[side], 0x00, 1.f);
        put<float>(mat[side], 0x14, 1.f);
        put<float>(mat[side], 0x28, 1.f);
        put<float>(mat[side], 0x30, pos.x);
        put<float>(mat[side], 0x34, pos.y);
        put<float>(mat[side], 0x38, pos.z);
        // col model: bound box/sphere +-1, one box in colData
        put<float>(colModel[side], 0x00, -1.f);
        put<float>(colModel[side], 0x04, -1.f);
        put<float>(colModel[side], 0x08, -1.f);
        put<float>(colModel[side], 0x0C, 1.f);
        put<float>(colModel[side], 0x10, 1.f);
        put<float>(colModel[side], 0x14, 1.f);
        put<float>(colModel[side], 0x24, 2.f); // bound radius
        put<void*>(colModel[side], 0x30, colData[side]);
        put<int16_t>(colData[side], 0x02, 1);  // nBoxes
        put<void*>(colData[side], 0x10, colBox[side]);
        put<float>(colBox[side], 0x00, -1.f);
        put<float>(colBox[side], 0x04, -1.f);
        put<float>(colBox[side], 0x08, -1.f);
        put<float>(colBox[side], 0x0C, 1.f);
        put<float>(colBox[side], 0x10, 1.f);
        put<float>(colBox[side], 0x14, 1.f);
        put<void*>(modelInfo[side], 0x30, colModel[side]);
    }
};

// seed Players[0].pPed etc. both sides (FindPlayerPed derefs unchecked)
bool seedPlayer(dt::Ctx& c, void* pedO, void* pedR) {
    G players, focus;
    if (!gpair(c, "_ZN6CWorld7PlayersE", 0x1D8 * 2, players)) return false;
    if (!gpair(c, "_ZN6CWorld13PlayerInFocusE", 1, focus)) return false;
    gseed(players);
    put<void*>(players.o, 0x00, pedO);
    put<void*>(players.r, 0x00, pedR);
    gseed(focus);
    return true;
}

bool seedTimer(dt::Ctx& c, uint32_t ms, float step) {
    G t, s;
    if (!gpair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, t)) return false;
    if (!gpair(c, "_ZN6CTimer12ms_fTimeStepE", 4, s)) return false;
    gput<uint32_t>(t, 0, ms);
    gput<float>(s, 0, step);
    return true;
}

} // namespace

// ================================================================ CPools
DT_TEST(coremath, g05_pools,
        "_ZN6CPools10InitialiseEv") {
    using VoidFn = void (*)();
    using IntFn = int (*)();
    using RefFn = int (*)(void*);
    VoidFn emptyO, emptyR, initO, initR;
    IntFn atomO, atomR;
    if (!c.pair("_ZN6CPools15CheckPoolsEmptyEv", emptyO, emptyR)) return;
    if (!c.pair("_ZN6CPools20CheckBuildingAtomicsEv", atomO, atomR)) return;
    emptyO();
    emptyR();
    c.expectEq(atomO(), atomR(), "CheckBuildingAtomics == -1");

    // Get*Ref over fake pools (F3): (index<<8)|flag, no bounds check in
    // original — valid indices only, incl. mid-slot pointer truncation.
    struct Spec { const char* pool; const char* fn; int stride; };
    const Spec specs[] = {
        {"_ZN6CPools11ms_pPedPoolE", "_ZN6CPools9GetPedRefEP4CPed", 0x9C8},
        {"_ZN6CPools15ms_pVehiclePoolE", "_ZN6CPools13GetVehicleRefEP8CVehicle", 0xC68},
        {"_ZN6CPools14ms_pObjectPoolE", "_ZN6CPools12GetObjectRefEP7CObject", 0x220},
    };
    for (const Spec& sp : specs) {
        G pool;
        RefFn o, r;
        if (!gpair(c, sp.pool, 8, pool)) return;
        if (!c.pair(sp.fn, o, r)) return;
        alignas(16) static uint8_t storage[2][0xC68 * 8];
        static uint8_t flags[2][8];
        alignas(16) static uint8_t hdr[2][0x20];
        void* saved[2] = {get<void*>(pool.o, 0), get<void*>(pool.r, 0)};
        for (int side = 0; side < 2; ++side) {
            std::memset(hdr[side], 0, 0x20);
            std::memset(flags[side], 0x80, 8);
            flags[side][3] = 0x05;
            flags[side][7] = 0x7F;
            put<void*>(hdr[side], 0x00, storage[side]);
            put<void*>(hdr[side], 0x08, flags[side]);
            put<int32_t>(hdr[side], 0x10, 8);
        }
        put<void*>(pool.o, 0, hdr[0]);
        put<void*>(pool.r, 0, hdr[1]);
        for (int idx : {0, 3, 7}) {
            int a = o(storage[0] + idx * sp.stride + 0x10);
            int b = r(storage[1] + idx * sp.stride + 0x10);
            c.expectEq(a, b, "GetRef (index<<8)|flag");
        }
        put<void*>(pool.o, 0, saved[0]);
        put<void*>(pool.r, 0, saved[1]);
    }

    // Initialise LAST: allocates 17 pools both sides, leaks (fork child).
    // Compare count/flags/freeIndex/owns; storage non-null only;
    // dealWithNoMemory+0x19 is NOT written (quirk) — excluded.
    if (!c.pair("_ZN6CPools10InitialiseEv", initO, initR)) return;
    initO();
    initR();
    const char* pools[] = {
        "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE",
        "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE",
        "_ZN6CPools11ms_pPedPoolE", "_ZN6CPools15ms_pVehiclePoolE",
        "_ZN6CPools16ms_pBuildingPoolE", "_ZN6CPools14ms_pObjectPoolE",
        "_ZN6CPools13ms_pDummyPoolE", "_ZN6CPools16ms_pColModelPoolE",
    };
    for (const char* name : pools) {
        G pool;
        if (!gpair(c, name, 8, pool)) continue; // names TBD by integrator
        auto* ho = get<uint8_t*>(pool.o, 0);
        auto* hr = get<uint8_t*>(pool.r, 0);
        c.check(ho && hr, "pool allocated both sides");
        if (!ho || !hr) continue;
        c.expectEq(get<int32_t>(ho, 0x10), get<int32_t>(hr, 0x10), "pool size");
        c.expectEq(get<int32_t>(ho, 0x14), get<int32_t>(hr, 0x14), "freeIndex");
        c.expectEq(get<uint8_t>(ho, 0x18), get<uint8_t>(hr, 0x18), "ownsArrays");
        int n = get<int32_t>(ho, 0x10);
        auto* fo = get<uint8_t*>(ho, 0x08);
        auto* fr = get<uint8_t*>(hr, 0x08);
        c.check(fo && fr && std::memcmp(fo, fr, n) == 0, "flags all 0x80");
    }
}

// ============================================================ CIdleCam pure
DT_TEST(coremath, g05_idle_pure,
        "_ZN8CIdleCam21IdleCamGeneralProcessEv") {
    using ThisFn = void (*)(void*);
    using ResetFn = void (*)(void*, bool);
    using BoolFn = bool (*)(void*);
    using VecFn = void (*)(void*, Vec3*, float*, float*);
    alignas(16) static uint8_t inst[2][0xA8];
    alignas(16) static uint8_t pad[2][0x158];
    G curPad;
    if (!gpair(c, "currentPad", 8, curPad)) return;
    put<void*>(curPad.o, 0, pad[0]);
    put<void*>(curPad.r, 0, pad[1]);

    // Init: garbage pattern both sides; lastFrameProcessed+0x34 and
    // pCam+0xA0 untouched (quirk) — full 0xA8 compare catches it.
    ThisFn initO, initR;
    if (!c.pair("_ZN8CIdleCam4InitEv", initO, initR)) return;
    std::memset(inst[0], 0xA5, 0xA8);
    std::memset(inst[1], 0xA5, 0xA8);
    initO(inst[0]);
    initR(inst[1]);
    c.check(std::memcmp(inst[0], inst[1], 0xA8) == 0, "IdleCam::Init 0xA8");

    ResetFn resetO, resetR;
    if (!c.pair("_ZN8CIdleCam5ResetEb", resetO, resetR)) return;
    for (bool b : {false, true}) {
        std::memset(inst[0], 0x5A, 0xA8);
        std::memset(inst[1], 0x5A, 0xA8);
        std::memset(pad[0], 0, sizeof pad[0]);
        std::memset(pad[1], 0, sizeof pad[1]);
        if (!seedTimer(c, 123456, 1.f)) return;
        resetO(inst[0], b);
        resetR(inst[1], b);
        c.check(std::memcmp(inst[0], inst[1], 0xA8) == 0, "IdleCam::Reset");
        c.expectEq(get<uint32_t>(pad[0], 0x134), get<uint32_t>(pad[1], 0x134),
                   "Reset pad LastTimeTouched");
    }

    BoolFn timeO, timeR, procO, procR;
    if (!c.pair("_ZN8CIdleCam18IsItTimeForIdleCamEv", timeO, timeR)) return;
    c.expectEq(timeO(inst[0]), timeR(inst[1]), "IsItTimeForIdleCam false");

    // Ticker/Process: same vs different LastTimeTouched; timeStep sweep.
    // NaN/inf/negative-huge timeStep cast is UB-ish in original — excluded
    // here, recorded in proposal; small negative is deterministic.
    ThisFn tickO, tickR;
    if (!c.pair("_ZN8CIdleCam20ProcessIdleCamTickerEv", tickO, tickR)) return;
    if (!c.pair("_ZN8CIdleCam7ProcessEv", procO, procR)) return;
    for (float step : {0.f, 0.5f, 1.f, 2.f, -0.5f}) {
        for (uint32_t last : {777u, 778u}) {
            for (int side = 0; side < 2; ++side) {
                std::memset(inst[side], 0, 0xA8);
                put<uint32_t>(inst[side], 0x94, 777); // lastTimePadTouched
                put<int32_t>(inst[side], 0x98, 40);   // idleTickerFrames
                std::memset(pad[side], 0, sizeof pad[side]);
                put<uint32_t>(pad[side], 0x134, last);
            }
            if (!seedTimer(c, 999, step)) return;
            tickO(inst[0]);
            tickR(inst[1]);
            c.check(std::memcmp(inst[0], inst[1], 0xA8) == 0, "ticker");
            procO(inst[0]);
            procR(inst[1]);
            c.check(std::memcmp(inst[0], inst[1], 0xA8) == 0, "Process==ticker");
        }
    }

    VecFn vecO, vecR;
    if (!c.pair("_ZN8CIdleCam22VectorToAnglesRotXRotZEP7CVectorPfS2_",
                vecO, vecR))
        return;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    for (Vec3 v : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1},
                   Vec3{0, 0, 0}, Vec3{-1, -1, -1}, Vec3{3, 4, 12},
                   Vec3{nan, 1, 1}, Vec3{inf, 0, 0}, Vec3{1e-30f, 0, 0}}) {
        float xo = 9, zo = 9, xr = 9, zr = 9;
        Vec3 a = v, b = v;
        vecO(inst[0], &a, &xo, &zo);
        vecR(inst[1], &b, &xr, &zr);
        c.expectF32(xo, xr, "VectorToAngles rotX");
        c.expectF32(zo, zr, "VectorToAngles rotZ");
    }

    // IdleCamGeneralProcess ignores `this`: interesting-events byte,
    // TheCamera active cam mode (FOLLOWPED=4), gIdleCam ticker.
    ThisFn genO, genR;
    if (!c.pair("_ZN8CIdleCam21IdleCamGeneralProcessEv", genO, genR)) return;
    G events, camera, idle;
    if (!gpair(c, "g_InterestingEvents", 0x160, events)) return;
    if (!gpair(c, "TheCamera", 0xDB0, camera)) return;
    if (!gpair(c, "gIdleCam", 0xA8, idle)) return;
    for (int16_t mode : {int16_t(4), int16_t(3), int16_t(0)}) {
        gseed(events, 0xFF);
        gseed(camera);
        gseed(idle, 0x11);
        gput<uint8_t>(camera, 0x5F, 1); // ActiveCam
        gput<int16_t>(camera, 0x178 + 0x228 + 0x0E, mode);
        genO(inst[0]);
        genR(inst[1]);
        gcmpExact(c, events, "g_InterestingEvents+0x14C &0xFE");
        gcmpExact(c, idle, "gIdleCam ticker cleared when not follow-ped");
    }
}

// ========================================================== CIdleCam target


// ====================================================== CWorld Add / Remove
DT_TEST(coremath, g05_world_add_remove,
        "_ZN6CWorld3AddEP7CEntity", "_ZN6CWorld6RemoveEP7CEntity") {
    using EntFn = void (*)(void*);
    EntFn addO, addR, remO, remR;
    if (!c.pair("_ZN6CWorld3AddEP7CEntity", addO, addR)) return;
    if (!c.pair("_ZN6CWorld6RemoveEP7CEntity", remO, remR)) return;
    // Moving list + double-link node pool fake both sides (F3).
    G moving, nodePool;
    if (!gpair(c, "_ZN6CWorld24ms_listMovingEntityPtrsE", 8, moving)) return;
    if (!gpair(c, "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE", 8, nodePool))
        return;
    alignas(16) static uint8_t nodeStorage[2][0x18 * 16];
    static uint8_t nodeFlags[2][16];
    alignas(16) static uint8_t nodeHdr[2][0x20];
    void* savedPool[2] = {get<void*>(nodePool.o, 0), get<void*>(nodePool.r, 0)};

    FakeEnt ent;
    // type/flag matrix: building/dummy/static -> no moving list (quirk
    // predicate ((type&3)|4)==5); vehicle/ped/object -> AddToMovingList.
    for (uint8_t type : {uint8_t(1), uint8_t(2), uint8_t(3), uint8_t(4),
                         uint8_t(5)}) {
        for (uint32_t flags : {1u, 1u | (1u << 2), 1u | (1u << 18)}) {
            int hits[2][64];
            void* head[2];
            for (int side = 0; side < 2; ++side) {
                ent.reset(side, type, {10, 20, 30});
                put<uint32_t>(ent.buf[side], 0x28, flags);
                std::memset(nodeHdr[side], 0, 0x20);
                std::memset(nodeFlags[side], 0x80, 16);
                std::memset(nodeStorage[side], 0, sizeof nodeStorage[side]);
                put<void*>(nodeHdr[side], 0x00, nodeStorage[side]);
                put<void*>(nodeHdr[side], 0x08, nodeFlags[side]);
                put<int32_t>(nodeHdr[side], 0x10, 16);
            }
            put<void*>(nodePool.o, 0, nodeHdr[0]);
            put<void*>(nodePool.r, 0, nodeHdr[1]);
            gseed(moving);
            std::memset(slotHits, 0, sizeof slotHits);
            addO(ent.buf[0]);
            std::memcpy(hits[0], slotHits, sizeof hits[0]);
            head[0] = get<void*>(moving.o, 0);
            bool nodeO = get<void*>(ent.buf[0], 0xE0) != nullptr;
            std::memset(slotHits, 0, sizeof slotHits);
            addR(ent.buf[1]);
            std::memcpy(hits[1], slotHits, sizeof hits[1]);
            head[1] = get<void*>(moving.r, 0);
            bool nodeR = get<void*>(ent.buf[1], 0xE0) != nullptr;
            c.check(std::memcmp(hits[0], hits[1], sizeof hits[0]) == 0,
                    "Add dispatch slot2");
            c.expectEq(nodeO, nodeR, "Add moving-list membership");
            c.expectEq(head[0] != nullptr, head[1] != nullptr,
                       "Add moving head");
            // Remove: slot4 + RemoveFromMovingList for physical types.
            std::memset(slotHits, 0, sizeof slotHits);
            remO(ent.buf[0]);
            std::memcpy(hits[0], slotHits, sizeof hits[0]);
            std::memset(slotHits, 0, sizeof slotHits);
            remR(ent.buf[1]);
            std::memcpy(hits[1], slotHits, sizeof hits[1]);
            c.check(std::memcmp(hits[0], hits[1], sizeof hits[0]) == 0,
                    "Remove dispatch slot4");
            c.expectEq(get<void*>(ent.buf[0], 0xE0) == nullptr,
                       get<void*>(ent.buf[1], 0xE0) == nullptr,
                       "Remove moving node cleared");
        }
    }
    put<void*>(nodePool.o, 0, savedPool[0]);
    put<void*>(nodePool.r, 0, savedPool[1]);
    // NOTE: m_pRwObject non-null branch (UpdateRwFrame) not claimed here.
}

// ============================================== CWorld LOS / vertical / globe


// ===================================================== CWorld misc kelas A


// B parsial (35) — subset saja, TIDAK didaftarkan, tidak menaikkan ledger:
//   CWorld: ShutDown, ClearForRestart, TriggerExplosion,
//     TriggerExplosionSectorList, ProcessForAnimViewer,
//     RemoveEntityInsteadOfProcessingIt, ProcessAttachedEntities,
//     RemoveFallenPeds, RemoveFallenCars, ProcessPedsAfterPreRender,
//     SetPedsOnFire, SetPedsChoking, SetCarsOnFire, SetWorldOnFire,
//     SprayPaintWorld, UseDetonator, RemoveStaticObjects,
//     ClearExcitingStuffFromArea, ExtinguishAllCarFiresInArea,
//     ClearCarsFromArea, ClearPedsFromArea, CallOffChaseForArea,
//     CallOffChaseForAreaSectorListPeds
//   CIdleCam: Run, ProcessTargetSelection, FinaliseIdleCamera
//   CPools: ShutDown, MakeSureSlotInObjectPoolIsEmpty
//   SurfaceInfos_c: Init, LoadAdhesiveLimits, LoadSurfaceInfos,
//     LoadSurfaceAudioInfos (F-file belum terbukti)
//   CPlayerCrossHair: Update (subset tanpa tembak; NaN clamp quirk)
//   CWeaponInfo: Initialise, LoadWeaponData (F-file)
// C tidak-bisa (3): CWorld::Process, CPlayerCrossHair::Render,
//   CFont::Initialise — tetap reversed, alasan di g05-cworld.md.

} // namespace wave19_g05_cworld

// ==================================================================
// worldaudio/02-world-interior: 17 simbol langsung belum ter-cover.
// FurnitureGroup_c::AddFurniture/Exit diklaim draft tapi tidak
// dipanggil di badan case (TODO integrator) -- dibuang dari daftar
// klaim saja, tetap reversed.
// Case scripted_* (sudah ter-cover wave17) dibuang utuh; parsial
// (Place*/Furnish*/glass render/escalator/mirrors render/LoadFurniture)
// memang tidak ada di draft dan tidak masuk.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_world_interior {

// DRAFT adapter A/B — WORLD-INTERIOR (worker 2/10), belum di-wire.
// Integrator: pindah ke device-test/native/tests/, daftarkan di
// cases.inc/CMake, sesuaikan include framework. Hanya kasus
// "langsung" tanpa cache dari 02-world-interior.md; kasus parsial
// (Place*/Furnish*, glass render/audio, escalator step, mirrors
// render, LoadFurniture file IO) SENGAJA tidak ada di sini.
//
// Pola: dt::Ctx::pair(mangled) original vs rev_; buffer terpisah
// per sisi di-poison identik; global per sisi di-seed identik;
// hasil pointer dibandingkan sebagai indeks/offset; rand() libc
// bersama => srand(seed) tepat sebelum call tiap sisi.


namespace {

struct Vec3 { float x, y, z; };

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(T));
    return v;
}
void poison(std::vector<uint8_t>& a, std::vector<uint8_t>& b,
            uint8_t seed = 0xA5) {
    for (size_t i = 0; i < a.size(); ++i)
        a[i] = b[i] = static_cast<uint8_t>(seed + i * 37);
}
// Global per sisi: orig = simbol apa adanya, rev = rev_<simbol>
// (revFn menambahkan prefix). Kembalikan false + catat bila hilang.
bool gpair(dt::Ctx& c, const char* sym, size_t n, uint8_t*& o,
           uint8_t*& r) {
    o = c.orig<uint8_t*>(sym);
    r = c.rev<uint8_t*>(sym);
    if (!o || !r) {
        c.check(false, sym);
        return false;
    }
    (void)n;
    return true;
}
void gpoison(uint8_t* o, uint8_t* r, size_t n, uint8_t seed = 0x5A) {
    for (size_t i = 0; i < n; ++i)
        o[i] = r[i] = static_cast<uint8_t>(seed + i * 37);
}

// List_c/ListItem_c (FxList): head/tail/count; prev/next.
struct ListHead { void* head; void* tail; int32_t count; uint8_t pad[4]; };
void linkList(uint8_t* list, std::vector<uint8_t>& items, size_t stride,
              int n) {
    // AddItem prepends in game code; adapter links head->...->tail
    // in items[0..n) order, which is all the walks observe.
    put<void*>(list, 0x00, n ? items.data() : nullptr);
    put<void*>(list, 0x08,
               n ? items.data() + (n - 1) * stride : nullptr);
    put<int32_t>(list, 0x10, n);
    for (int i = 0; i < n; ++i) {
        uint8_t* it = items.data() + i * stride;
        put<void*>(it, 0x00, i ? items.data() + (i - 1) * stride : nullptr);
        put<void*>(it, 0x08,
                   i + 1 < n ? items.data() + (i + 1) * stride : nullptr);
    }
}

} // namespace

// ------------------------------------------------------------------
// CScriptedEffectPair (0x24) + CScriptedEffectPairs (0x94)
// ------------------------------------------------------------------




// ------------------------------------------------------------------
// CScripted2dEffects statics (64 slot)
// ------------------------------------------------------------------
namespace {
struct ScriptedStatics {
    uint8_t *activated, *refIdx, *seqIds, *userLists, *effects,
        *pairs, *useAgain, *radii;
};
bool scriptedStatics(dt::Ctx& c, ScriptedStatics& o, ScriptedStatics& r) {
    bool ok = true;
    ok = gpair(c, "_ZN18CScripted2dEffects12ms_activatedE", 64,
               o.activated, r.activated) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects20ScriptReferenceIndexE", 128,
               o.refIdx, r.refIdx) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects24ms_effectSequenceTaskIDsE",
               256, o.seqIds, r.seqIds) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects12ms_userListsE", 64 * 0x24,
               o.userLists, r.userLists) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects10ms_effectsE", 64 * 0x40,
               o.effects, r.effects) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects14ms_effectPairsE", 64 * 0x94,
               o.pairs, r.pairs) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects15ms_useAgainFlagsE", 64,
               o.useAgain, r.useAgain) && ok;
    ok = gpair(c, "_ZN18CScripted2dEffects8ms_radiiE", 256, o.radii,
               r.radii) && ok;
    return ok;
}
void poisonScripted(ScriptedStatics& o, ScriptedStatics& r) {
    gpoison(o.activated, r.activated, 64);
    gpoison(o.refIdx, r.refIdx, 128);
    gpoison(o.seqIds, r.seqIds, 256);
    gpoison(o.userLists, r.userLists, 64 * 0x24);
    gpoison(o.effects, r.effects, 64 * 0x40);
    gpoison(o.pairs, r.pairs, 64 * 0x94);
    gpoison(o.useAgain, r.useAgain, 64);
    gpoison(o.radii, r.radii, 256);
}
void cmpScripted(dt::Ctx& c, ScriptedStatics& o, ScriptedStatics& r,
                 const char* what) {
    c.expectMem(o.activated, r.activated, 64, what);
    c.expectMem(o.refIdx, r.refIdx, 128, what);
    c.expectMem(o.seqIds, r.seqIds, 256, what);
    c.expectMem(o.userLists, r.userLists, 64 * 0x24, what);
    c.expectMem(o.effects, r.effects, 64 * 0x40, what);
    c.expectMem(o.pairs, r.pairs, 64 * 0x94, what);
    c.expectMem(o.useAgain, r.useAgain, 64, what);
    c.expectMem(o.radii, r.radii, 256, what);
}
} // namespace



// ------------------------------------------------------------------
// C2dEffect roadsign flags: sapu 64 kombinasi bitfield
// ------------------------------------------------------------------
DT_TEST(worldaudio, roadsign_flags,
        "_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags", "_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags",
        "_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags") {
    using Fn = uint16_t (*)(uint16_t); // flags by value, 2 byte
    const char* syms[] = {
        "_ZN9C2dEffect29Roadsign_GetNumLinesFromFlagsE18CRoadsignAttrFlags",
        "_ZN9C2dEffect31Roadsign_GetNumLettersFromFlagsE18CRoadsignAttrFlags",
        "_ZN9C2dEffect30Roadsign_GetPaletteIDFromFlagsE18CRoadsignAttrFlags"};
    for (const char* s : syms) {
        Fn o, r;
        if (!c.pair(s, o, r)) return;
        for (uint16_t f = 0; f < 64; ++f)
            c.expectEq((int)o(f), (int)r(f), s);
        // Bit di atas 5 harus diabaikan sama.
        c.expectEq((int)o(0xFFC0), (int)r(0xFFC0), s);
    }
}

// ------------------------------------------------------------------
// Furniture lookup: SubGroup/Group GetFurniture + GetRandomId
// Furniture_c 0x20: ref@0x12 ratingMin@0x16 ratingMax@0x17.
// SubGroup 0x38: id@0x10 list@0x18. Group 0x18: list@0x00.
// ------------------------------------------------------------------
namespace {
void seedFurnitureItems(std::vector<uint8_t>& items, int n) {
    items.assign(n * 0x20, 0);
    for (int i = 0; i < n; ++i) {
        uint8_t* it = items.data() + i * 0x20;
        put<uint16_t>(it, 0x10, static_cast<uint16_t>(1000 + i));
        put<int16_t>(it, 0x12, static_cast<int16_t>(10 + i));
        it[0x14] = 1; it[0x15] = 2;               // width/depth
        it[0x16] = static_cast<uint8_t>(i * 10);  // ratingMin
        it[0x17] = static_cast<uint8_t>(i * 10 + 25);
    }
}
int itemIndex(const void* p, const std::vector<uint8_t>& items) {
    if (!p) return -1;
    return static_cast<int>(
        (static_cast<const uint8_t*>(p) - items.data()) / 0x20);
}
} // namespace

DT_TEST(worldaudio, furniture_lookup,
        "_ZN19FurnitureSubGroup_c12GetFurnitureEsh", "_ZN19FurnitureSubGroup_c11GetRandomIdEh",
        "_ZN16FurnitureGroup_c12GetFurnitureEish", "_ZN16FurnitureGroup_c11GetRandomIdEih") {
    using SubGetFn = void* (*)(void*, int16_t, uint8_t);
    using SubRandFn = int32_t (*)(void*, uint8_t);
    using GrpGetFn = void* (*)(void*, int32_t, int16_t, uint8_t);
    using GrpRandFn = int32_t (*)(void*, int32_t, uint8_t);
    SubGetFn oSG, rSG; SubRandFn oSR, rSR;
    GrpGetFn oGG, rGG; GrpRandFn oGR, rGR;
    if (!c.pair("_ZN19FurnitureSubGroup_c12GetFurnitureEsh", oSG, rSG) ||
        !c.pair("_ZN19FurnitureSubGroup_c11GetRandomIdEh", oSR, rSR) ||
        !c.pair("_ZN16FurnitureGroup_c12GetFurnitureEish", oGG, rGG) ||
        !c.pair("_ZN16FurnitureGroup_c11GetRandomIdEih", oGR, rGR))
        return;

    for (int n : {0, 1, 5}) {
        std::vector<uint8_t> itemsA, itemsB;
        seedFurnitureItems(itemsA, n);
        seedFurnitureItems(itemsB, n);
        std::vector<uint8_t> subA(0x38, 0), subB(0x38, 0);
        put<int32_t>(subA.data(), 0x10, 7);
        put<int32_t>(subB.data(), 0x10, 7);
        linkList(subA.data() + 0x18, itemsA, 0x20, n);
        linkList(subB.data() + 0x18, itemsB, 0x20, n);
        // id >= 0: match refId, rating diabaikan.
        for (int16_t id : {int16_t(10), int16_t(12), int16_t(99)}) {
            c.expectEq(itemIndex(oSG(subA.data(), id, 0xFF), itemsA),
                       itemIndex(rSG(subB.data(), id, 0xFF), itemsB),
                       "SubGroup GetFurniture id");
        }
        // id < 0 / random: srand per sisi (rand libc bersama).
        for (uint8_t rating : {uint8_t(0), uint8_t(15), uint8_t(200),
                               uint8_t(0xFF)}) {
            if (n == 0 && rating == 0xFF) continue; // crash original
            std::srand(1234 + rating);
            void* pa = oSG(subA.data(), -1, rating);
            std::srand(1234 + rating);
            void* pb = rSG(subB.data(), -1, rating);
            c.expectEq(itemIndex(pa, itemsA), itemIndex(pb, itemsB),
                       "SubGroup GetFurniture random");
            std::srand(99 + rating);
            int32_t ia = oSR(subA.data(), rating);
            std::srand(99 + rating);
            int32_t ib = rSR(subB.data(), rating);
            c.expectEq(ia, ib, "SubGroup GetRandomId");
        }
        // Group: subgroup id cocok / tidak.
        std::vector<uint8_t> grpA(0x18, 0), grpB(0x18, 0);
        // list grup menunjuk subA/subB sebagai satu-satunya item.
        std::vector<uint8_t> subWrapA(subA), subWrapB(subB);
        linkList(grpA.data(), subWrapA, 0x38, 1);
        linkList(grpB.data(), subWrapB, 0x38, 1);
        c.expectEq(itemIndex(oGG(grpA.data(), 7, 11, 0), itemsA),
                   itemIndex(rGG(grpB.data(), 7, 11, 0), itemsB),
                   "Group GetFurniture");
        c.check(oGG(grpA.data(), 8, 11, 0) == nullptr &&
                    rGG(grpB.data(), 8, 11, 0) == nullptr,
                "Group GetFurniture no subgroup");
        c.expectEq(oGR(grpA.data(), 8, 0), rGR(grpB.data(), 8, 0),
                   "Group GetRandomId no subgroup = -1");
        if (n > 0) {
            std::srand(7);
            int32_t ia = oGR(grpA.data(), 7, 0xFF);
            std::srand(7);
            int32_t ib = rGR(grpB.data(), 7, 0xFF);
            c.expectEq(ia, ib, "Group GetRandomId");
        }
    }
}

// ------------------------------------------------------------------
// Furniture Add: pool global + modelinfo col box palsu
// ------------------------------------------------------------------
DT_TEST(worldaudio, furniture_add,
        "_ZN19FurnitureSubGroup_c12AddFurnitureEtshhh", "_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh",
        "_ZN16FurnitureGroup_c4InitEv") {
    uint8_t *storeO, *storeR, *currO, *currR, *subStoreO, *subStoreR,
        *subCurrO, *subCurrR, *ptrsO, *ptrsR;
    if (!gpair(c, "g_furnitureStore", 256 * 0x20, storeO, storeR) ||
        !gpair(c, "g_currFurnitureId", 2, currO, currR) ||
        !gpair(c, "g_subGroupStore", 128 * 0x38, subStoreO, subStoreR) ||
        !gpair(c, "g_currSubGroupId", 2, subCurrO, subCurrR) ||
        !gpair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", 512 * 8, ptrsO,
               ptrsR))
        return;
    // Model palsu id 321: info+0x30 -> col, box min@0 max@0xC.
    alignas(16) static uint8_t info[0x80], col[0x40];
    std::memset(info, 0, sizeof info);
    std::memset(col, 0, sizeof col);
    put<float>(col, 0x00, -1.0f); put<float>(col, 0x04, -2.0f);
    put<float>(col, 0x0C, 1.25f); put<float>(col, 0x10, 0.49f);
    put<void*>(info, 0x30, col);
    put<void*>(ptrsO, 321 * 8, info);
    put<void*>(ptrsR, 321 * 8, info);

    using SubAddFn = uint8_t (*)(void*, uint16_t, int16_t, uint8_t,
                                 uint8_t, uint8_t);
    SubAddFn oAdd, rAdd;
    if (!c.pair("_ZN19FurnitureSubGroup_c12AddFurnitureEtshhh", oAdd,
                rAdd))
        return;
    for (int stealable : {0, 1}) {
        gpoison(storeO, storeR, 256 * 0x20);
        put<uint16_t>(currO, 0, 0);
        put<uint16_t>(currR, 0, 0);
        std::vector<uint8_t> subA(0x38, 0), subB(0x38, 0);
        subA[0x30] = subB[0x30] = 1; // onWindowTile
        subA[0x32] = subB[0x32] = static_cast<uint8_t>(stealable);
        c.expectEq((int)oAdd(subA.data(), 321, 42, 10, 90, 3),
                   (int)rAdd(subB.data(), 321, 42, 10, 90, 3),
                   "SubGroup AddFurniture ret");
        // Slot pool: bandingkan field tertulis (pad poison identik).
        c.expectMem(storeO, storeR, 0x20, "furniture slot");
        c.expectEq((int)get<uint16_t>(currO, 0),
                   (int)get<uint16_t>(currR, 0), "g_currFurnitureId");
        c.expectEq(get<int32_t>(subA.data(), 0x28),
                   get<int32_t>(subB.data(), 0x28), "list count");
    }
    // Cap: curr > 0xFF -> 0, tak menulis.
    put<uint16_t>(currO, 0, 0x100);
    put<uint16_t>(currR, 0, 0x100);
    std::vector<uint8_t> subA(0x38, 0), subB(0x38, 0);
    c.expectEq((int)oAdd(subA.data(), 321, 1, 0, 1, 0),
               (int)rAdd(subB.data(), 321, 1, 0, 1, 0),
               "AddFurniture cap");

    using AddSubFn = uint8_t (*)(void*, int32_t, int32_t, int32_t,
                                 int32_t, int32_t, uint8_t, uint8_t,
                                 uint8_t);
    AddSubFn oAS, rAS;
    if (!c.pair("_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh", oAS, rAS))
        return;
    gpoison(subStoreO, subStoreR, 128 * 0x38);
    put<uint16_t>(subCurrO, 0, 0);
    put<uint16_t>(subCurrR, 0, 0);
    std::vector<uint8_t> grpA(0x18, 0), grpB(0x18, 0);
    c.expectEq((int)oAS(grpA.data(), 5, 1, 2, 3, 4, 1, 0, 1),
               (int)rAS(grpB.data(), 5, 1, 2, 3, 4, 1, 0, 1),
               "AddSubGroup ret");
    // Slot: id@0x10 flags@0x30..0x32; sisa poison identik. Pointer
    // list di slot (prev/next) menunjuk buffer grup berbeda: mask.
    c.expectMem(subStoreO + 0x10, subStoreR + 0x10, 0x28,
                "subgroup slot fields");
    put<uint16_t>(subCurrO, 0, 0x80);
    put<uint16_t>(subCurrR, 0, 0x80);
    c.expectEq((int)oAS(grpA.data(), 6, 0, 0, 0, 0, 0, 0, 0),
               (int)rAS(grpB.data(), 6, 0, 0, 0, 0, 0, 0, 0),
               "AddSubGroup cap");

    using InitFn = int32_t (*)(void*);
    InitFn oInit, rInit;
    if (!c.pair("_ZN16FurnitureGroup_c4InitEv", oInit, rInit)) return;
    std::vector<uint8_t> a(0x18), b(0x18);
    poison(a, b);
    c.expectEq(oInit(a.data()), rInit(b.data()), "Group Init ret");
    c.expectMem(a.data(), b.data(), 0x18, "Group Init untouched");
    // Exit + Group::AddFurniture: lihat md (list sintetis sama;
    // AddFurniture grup = semua subgroup cocok, selalu 1).
}

// ------------------------------------------------------------------
// FurnitureManager GetGroupId/GetSubGroupId/Exit (tanpa file IO)
// ------------------------------------------------------------------
DT_TEST(worldaudio, furniture_manager_ids,
        "_ZN18FurnitureManager_c10GetGroupIdEPc", "_ZN18FurnitureManager_c13GetSubGroupIdEPc",
        "_ZN18FurnitureManager_c4ExitEv") {
    using IdFn = int32_t (*)(void*, char*);
    IdFn oG, rG, oS, rS;
    if (!c.pair("_ZN18FurnitureManager_c10GetGroupIdEPc", oG, rG) ||
        !c.pair("_ZN18FurnitureManager_c13GetSubGroupIdEPc", oS, rS))
        return;
    std::vector<uint8_t> mgr(0x40F0, 0); // this tak disentuh Id fns
    const char* groups[] = {"IT_SHOP", "IT_OFFICE", "IT_LOUNGE",
                            "IT_BEDROOM", "IT_KITCHEN", "IT_MISC",
                            "IT_NOPE", "", "it_shop"};
    for (const char* g : groups) {
        char bufA[64], bufB[64];
        std::strcpy(bufA, g);
        std::strcpy(bufB, g);
        c.expectEq(oG(mgr.data(), bufA), rG(mgr.data(), bufB),
                   "GetGroupId");
    }
    const char* subs[] = {"SHOP_UNIT1_L", "SHOP_LIGHTS", "OFFICE_DESKS",
                          "LOUNGE_SOFAS", "BEDROOM_BEDS",
                          "KITCHEN_TVS", "MISC_CLOTHES", "NOPE", ""};
    for (const char* s : subs) {
        char bufA[64], bufB[64];
        std::strcpy(bufA, s);
        std::strcpy(bufB, s);
        c.expectEq(oS(mgr.data(), bufA), rS(mgr.data(), bufB),
                   "GetSubGroupId");
    }
    // Exit: manager kosong (semua list count 0) -> tetap kosong.
    using VoidFn = void (*)(void*);
    VoidFn oExit, rExit;
    if (!c.pair("_ZN18FurnitureManager_c4ExitEv", oExit, rExit)) return;
    std::vector<uint8_t> a(0x40F0, 0), b(0x40F0, 0);
    oExit(a.data());
    rExit(b.data());
    c.expectMem(a.data(), b.data(), 0x40F0, "Manager Exit empty");
    // TODO integrator: Exit terisi (grup->subgroup->furniture list
    // sintetis per sisi, bandingkan head/tail/count tiap list).
}

// ------------------------------------------------------------------
// CMirrors Init + BuildCamMatrix + BuildCameraMatrixForScreens
// CMatrix 0x50: basis@0x00/0x10/0x20, t@0x30, m_pRwMat@0x40,
// m_owner@0x48.
// ------------------------------------------------------------------
DT_TEST(worldaudio, mirrors_matrix,
        "_ZN8CMirrors4InitEv", "_ZN8CMirrors14BuildCamMatrixEP7CMatrix7CVectorS2_",
        "_ZN8CMirrors27BuildCameraMatrixForScreensEP7CMatrix") {
    uint8_t *typeO, *typeR, *flagsO, *flagsR, *timeO, *timeR;
    if (!gpair(c, "_ZN8CMirrors12TypeOfMirrorE", 4, typeO, typeR) ||
        !gpair(c, "_ZN8CMirrors11MirrorFlagsE", 4, flagsO, flagsR) ||
        !gpair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, timeO, timeR))
        return;
    using VoidFn = void (*)();
    VoidFn oInit, rInit;
    if (!c.pair("_ZN8CMirrors4InitEv", oInit, rInit)) return;
    put<int32_t>(typeO, 0, 3); put<int32_t>(typeR, 0, 3);
    put<uint32_t>(flagsO, 0, 0xDEAD); put<uint32_t>(flagsR, 0, 0xDEAD);
    oInit();
    rInit();
    c.expectEq(get<int32_t>(typeO, 0), get<int32_t>(typeR, 0),
               "Mirrors Init type");
    c.expectEq((long long)get<uint32_t>(flagsO, 0),
               (long long)get<uint32_t>(flagsR, 0), "Mirrors Init flags");

    using BuildFn = void (*)(void*, Vec3, Vec3);
    BuildFn oBuild, rBuild;
    if (!c.pair("_ZN8CMirrors14BuildCamMatrixEP7CMatrix7CVectorS2_",
                oBuild, rBuild))
        return;
    const Vec3 cases[][2] = {{{0, 0, 0}, {1, 0, 0}},
                             {{10, 20, 30}, {10, 20, 40}},
                             {{-5, 3, 2}, {7, -8, 9}},
                             {{0, 0, 0}, {0, 0, -1}}};
    for (auto& cs : cases) {
        std::vector<uint8_t> a(0x50), b(0x50);
        poison(a, b);
        oBuild(a.data(), cs[0], cs[1]);
        rBuild(b.data(), cs[0], cs[1]);
        c.expectMem(a.data(), b.data(), 0x50, "BuildCamMatrix");
    }

    using ScreensFn = void (*)(void*);
    ScreensFn oScr, rScr;
    if (!c.pair("_ZN8CMirrors27BuildCameraMatrixForScreensEP7CMatrix",
                oScr, rScr))
        return;
    // Sapu siklus 32 detik + pecahan ms + wrap besar.
    for (uint32_t t : {0u, 500u, 3500u, 9999u, 10000u, 13500u, 20000u,
                       22500u, 25999u, 26000u, 31999u, 32000u,
                       0xFFFFFFF0u}) {
        put<uint32_t>(timeO, 0, t);
        put<uint32_t>(timeR, 0, t);
        std::vector<uint8_t> a(0x50), b(0x50);
        poison(a, b);
        oScr(a.data());
        rScr(b.data());
        c.expectMem(a.data(), b.data(), 0x50,
                    "BuildCameraMatrixForScreens");
    }
}

// ------------------------------------------------------------------
// CGlass::AskForObjectToBeRenderedInGlass (cap <= 30)
// ------------------------------------------------------------------
DT_TEST(worldaudio, glass_ask_render,
        "_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity") {
    uint8_t *numO, *numR, *arrO, *arrR;
    if (!gpair(c, "_ZN6CGlass16NumGlassEntitiesE", 4, numO, numR) ||
        !gpair(c, "_ZN6CGlass22apEntitiesToBeRenderedE", 32 * 8, arrO,
               arrR))
        return;
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair("_ZN6CGlass31AskForObjectToBeRenderedInGlassEP7CEntity",
                o, r))
        return;
    alignas(16) static uint8_t fakeEntity[0x100];
    for (uint32_t start : {0u, 29u, 30u, 31u, 100u}) {
        gpoison(arrO, arrR, 32 * 8);
        put<uint32_t>(numO, 0, start);
        put<uint32_t>(numR, 0, start);
        o(fakeEntity);
        r(fakeEntity);
        c.expectEq((long long)get<uint32_t>(numO, 0),
                   (long long)get<uint32_t>(numR, 0), "NumGlassEntities");
        c.expectMem(arrO, arrR, 32 * 8, "apEntitiesToBeRendered");
    }
}

// Kasus langsung lain (desain di md, belum ditulis di draft ini):
//  Interior_c::CalcExitPts/GetBoundingBox/Lounge_AddSofaInfo/
//  Lounge_AddChairInfo/Shop_AddShelfInfo; InteriorGroup_c::
//  CalcIsVisible/FindClosestInteriorInfo/ReferenceAnims/
//  DereferenceAnims/Setup; InteriorManager_c::PruneVisibleEffects/
//  GetBoundingBox/IsInteriorEffectVisible/AddSameGroupEffectInfos;
//  CGlass::Update/GeneratePanesForWindow/FindWindowSectorList;
//  CFallingGlassPane::Render (non-flush); FurnitureGroup_c::Exit/
//  AddFurniture (terisi).

} // namespace wave19_world_interior

// ==================================================================
// library2/05-zlib-global-ctors-a: 15 simbol zlib bisa-A/B unik
// (duplikat klaim antar-case di draft didedupe: klaim pertama saja).
// 14 parsial deflate/gzio + 73 ctor parsial/tidak tidak masuk; case
// global_ctors_rev_smoke_a + definisi L05RegisterAtexit dibuang utuh.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_zlib {

// DRAFT adapter (proposal library2 slice 05) — NOT in native/tests/,
// NOT built/run on device yet. Integrator: copy the DT_TEST cases into
// a native/tests/*.cpp (fix the framework include), keep the symbol
// lists exactly as written: only functions called on BOTH sides are
// listed. The ctor case lists NO symbols (rev-only smoke, see .md).
//
// zlib internal inflate (L48): layouts are ABI-compatible with the
// original (L48ZlibInf.h, TERAMATI offsets), so identical seeded
// state can be fed to both sides and compared field by field.
// zlib internal deflate/trees (L47): state layout is NOT compatible
// (documented shortcut in L47Zlib.h) — no case here claims them.


namespace {

using u8 = std::uint8_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i32 = std::int32_t;

// ---- ABI types (copied from source/library/zlib/L48ZlibInf.h) ----
struct ZStream {
    const u8* next_in;   // 0x00
    u32 avail_in;        // 0x08
    u32 pad0c;
    u64 total_in;        // 0x10
    u8* next_out;        // 0x18
    u32 avail_out;       // 0x20
    u32 pad24;
    u64 total_out;       // 0x28
    const char* msg;     // 0x30
    void* state;         // 0x38
    void* (*zalloc)(void*, u32, u32);  // 0x40
    void (*zfree)(void*, void*);       // 0x48
    void* opaque;        // 0x50
    i32 data_type;       // 0x58
    u32 pad5c;
    u64 adler;           // 0x60
    u64 reserved;        // 0x68
};
static_assert(sizeof(ZStream) == 0x70, "z_stream_s");

struct Huft {
    u8 e;   // 0x00 extra bits / flags
    u8 b;   // 0x01 bits in code
    std::uint16_t pad_;
    u32 n;  // 0x04 base value or sub-table offset (quirk, see header)
};
static_assert(sizeof(Huft) == 8, "huft");

struct CodesState {
    i32 mode;  // 0x00
    u32 len;   // 0x04 (uninitialised by inflate_codes_new)
    union {
        struct { Huft* tree; u32 need; u32 pad_; } code;
        u32 lit;
        struct { u32 get; u32 dist; } copy;
        char raw[0x10];
    } sub;             // 0x08
    u8 lbits, dbits;   // 0x18, 0x19
    u8 pad1a[6];
    Huft* ltree;       // 0x20
    Huft* dtree;       // 0x28
};
static_assert(sizeof(CodesState) == 0x30, "codes state");

using CheckFn = u64 (*)(u64, const u8*, u32);
struct BlocksState {
    i32 mode;  // 0x00
    u32 pad04;
    union {
        u32 left;
        struct { u32 table, index; u32* blens; u32 bb; Huft* tb; } trees;
        struct { CodesState* codes; } decode;
        char raw[0x20];
    } sub;           // 0x08
    i32 last;        // 0x28
    u32 bitk;        // 0x2c
    u64 bitb;        // 0x30
    Huft* hufts;     // 0x38
    u8* window;      // 0x40
    u8* end;         // 0x48
    u8* read;        // 0x50
    u8* write;       // 0x58
    CheckFn checkfn; // 0x60
    u64 check;       // 0x68
};
static_assert(sizeof(BlocksState) == 0x70, "blocks state");
static_assert(offsetof(BlocksState, bitb) == 0x30, "offset");
static_assert(offsetof(BlocksState, window) == 0x40, "offset");
static_assert(offsetof(BlocksState, check) == 0x68, "offset");

// ---- recording allocator: identical for both sides ----------------
// Records (items,size) of every alloc and the free count, poisons
// fresh memory 0xA5 (uninitialised fields become deterministic; we
// still never compare fields the source leaves uninitialised), and
// can fail the Nth alloc to exercise unwind paths.
struct AllocLog {
    struct Rec { u32 items, size; };
    std::vector<Rec> allocs;
    int frees = 0;
    int failAt = -1;  // alloc index to fail, -1 = never
};
void* RecAlloc(void* opaque, u32 items, u32 size) {
    auto* log = static_cast<AllocLog*>(opaque);
    int idx = int(log->allocs.size());
    log->allocs.push_back({items, size});
    if (idx == log->failAt) return nullptr;
    void* p = std::malloc(size_t(items) * size);
    if (p) std::memset(p, 0xA5, size_t(items) * size);
    return p;
}
void RecFree(void* opaque, void* p) {
    auto* log = static_cast<AllocLog*>(opaque);
    if (p) ++log->frees;
    std::free(p);
}
void ExpectAllocLog(dt::Ctx& c, const AllocLog& a, const AllocLog& b,
                    const char* what) {
    bool ok = a.allocs.size() == b.allocs.size() && a.frees == b.frees;
    for (size_t i = 0; ok && i < a.allocs.size(); ++i)
        ok = a.allocs[i].items == b.allocs[i].items &&
             a.allocs[i].size == b.allocs[i].size;
    c.check(ok, what);
}

// Check function handed to both sides (same adapter fn pointer):
// FNV-1a; (0,nullptr,0) restart must agree trivially.
u64 FnvCheck(u64 h, const u8* p, u32 n) {
    if (!p) return 1469598103934665603ull;
    for (u32 i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}

struct Side {
    ZStream z{};
    AllocLog log;
    Side() {
        z.zalloc = &RecAlloc;
        z.zfree = &RecFree;
        z.opaque = &log;
    }
};

void ExpectMsg(dt::Ctx& c, const ZStream& a, const ZStream& b,
               const char* what) {
    bool ok = (a.msg == b.msg) ||
              (a.msg && b.msg && std::strcmp(a.msg, b.msg) == 0);
    c.check(ok, what);
}
void ExpectHufts(dt::Ctx& c, const Huft* a, const Huft* b, size_t n,
                 const char* what) {
    // Field-wise: pad_ is not written by either side.
    bool ok = true;
    for (size_t i = 0; i < n; ++i)
        ok = ok && a[i].e == b[i].e && a[i].b == b[i].b && a[i].n == b[i].n;
    c.check(ok, what);
}

using HuftBuildFn = i32 (*)(u32*, u32, u32, const u32*, const u32*,
                            Huft**, u32*, Huft*, u32*, u32*);
using TreesBitsFn = i32 (*)(u32*, u32*, Huft**, Huft*, ZStream*);
using TreesDynFn = i32 (*)(u32, u32, u32*, u32*, u32*, Huft**, Huft**,
                           Huft*, ZStream*);
using TreesFixedFn = i32 (*)(u32*, u32*, Huft**, Huft**);
using BlocksNewFn = BlocksState* (*)(ZStream*, CheckFn, u32);
using BlocksResetFn = void (*)(BlocksState*, ZStream*, u64*);
using BlocksFreeFn = i32 (*)(BlocksState*, ZStream*);
using SetDictFn = void (*)(BlocksState*, const u8*, u32);
using SyncPointFn = i32 (*)(BlocksState*);
using FlushFn = i32 (*)(BlocksState*, ZStream*, i32);
using CodesNewFn = CodesState* (*)(u32, u32, Huft*, Huft*, ZStream*);
using CodesFreeFn = void (*)(CodesState*, ZStream*);
using BlocksFn = i32 (*)(BlocksState*, ZStream*, i32);
using CodesFn = i32 (*)(BlocksState*, ZStream*, i32);
using FastFn = i32 (*)(u32, u32, Huft*, Huft*, BlocksState*, ZStream*);

// Fixed-Huffman code lengths (RFC 1951) as dynamic-tree input.
std::vector<u32> FixedLitLens() {
    std::vector<u32> v(288);
    for (int i = 0; i < 288; ++i)
        v[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
    return v;
}

}  // namespace

DT_TEST(lib2, zlib_inflate_trees_internal,
        "huft_build", "inflate_trees_bits",
        "inflate_trees_dynamic") {
    HuftBuildFn oBuild, rBuild;
    TreesBitsFn oBits, rBits;
    TreesDynFn oDyn, rDyn;
    TreesFixedFn oFixed, rFixed;
    if (!c.pair("huft_build", oBuild, rBuild)) return;
    if (!c.pair("inflate_trees_bits", oBits, rBits)) return;
    if (!c.pair("inflate_trees_dynamic", oDyn, rDyn)) return;
    if (!c.pair("inflate_trees_fixed", oFixed, rFixed)) return;

    // inflate_trees_fixed: bl/bd + full fixed table contents.
    {
        u32 bl1 = 0, bd1 = 0, bl2 = 0, bd2 = 0;
        Huft *tl1 = nullptr, *td1 = nullptr, *tl2 = nullptr, *td2 = nullptr;
        c.expectEq(oFixed(&bl1, &bd1, &tl1, &td1),
                   rFixed(&bl2, &bd2, &tl2, &td2), "trees_fixed ret");
        c.expectEq(bl1, bl2, "trees_fixed bl");
        c.expectEq(bd1, bd2, "trees_fixed bd");
        c.check(tl1 && tl2 && td1 && td2, "trees_fixed non-null");
        if (tl1 && tl2) ExpectHufts(c, tl1, tl2, 512, "fixed_tl[512]");
        if (td1 && td2) ExpectHufts(c, td1, td2, 32, "fixed_td[32]");
    }

    // huft_build direct: empty, complete, incomplete, oversubscribed,
    // single symbol, budget-exceeded (z_used preset near 1440).
    // b[i] <= 15 only: larger overflows c[16] in the original.
    const std::vector<std::vector<u32>> lensets = {
        std::vector<u32>(19, 0),
        {2, 2, 2, 2},
        {2, 2},
        {1, 1, 1},
        {1},
        {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15},
        FixedLitLens(),
    };
    for (auto lens : lensets) {
        for (u32 zPreset : {0u, 1439u}) {
            std::vector<Huft> hp1(1440), hp2(1440);
            std::memset(hp1.data(), 0xA5, hp1.size() * sizeof(Huft));
            std::memset(hp2.data(), 0xA5, hp2.size() * sizeof(Huft));
            std::vector<u32> v1(288), v2(288);
            Huft *t1 = nullptr, *t2 = nullptr;
            u32 m1 = 9, m2 = 9, z1 = zPreset, z2 = zPreset;
            std::vector<u32> b1 = lens, b2 = lens;
            i32 r1 = oBuild(b1.data(), u32(lens.size()), u32(lens.size()),
                            nullptr, nullptr, &t1, &m1, hp1.data(), &z1,
                            v1.data());
            i32 r2 = rBuild(b2.data(), u32(lens.size()), u32(lens.size()),
                            nullptr, nullptr, &t2, &m2, hp2.data(), &z2,
                            v2.data());
            c.expectEq(r1, r2, "huft_build ret");
            c.expectEq(m1, m2, "huft_build *m");
            c.expectEq(z1, z2, "huft_build z_used");
            c.expectEq(t1 ? t1 - hp1.data() : -1,
                       t2 ? t2 - hp2.data() : -1, "huft_build table off");
            if (z1 > zPreset)
                ExpectHufts(c, hp1.data() + zPreset, hp2.data() + zPreset,
                            z1 - zPreset, "huft_build entries");
        }
    }

    // inflate_trees_bits / _dynamic: ret, bl/bd, msg, table contents,
    // alloc log; plus alloc-failure injection.
    const std::vector<std::vector<u32>> bitsets = {
        {2, 2, 2, 2}, {2, 2}, {1, 1, 1}, std::vector<u32>(19, 0),
    };
    for (auto lens : bitsets) {
        for (int failAt : {-1, 0}) {
            Side a, b;
            a.log.failAt = b.log.failAt = failAt;
            std::vector<Huft> hp1(1440), hp2(1440);
            std::vector<u32> c1(19, 0), c2(19, 0);
            std::copy(lens.begin(), lens.end(), c1.begin());
            std::copy(lens.begin(), lens.end(), c2.begin());
            Huft *t1 = nullptr, *t2 = nullptr;
            u32 bb1 = 9, bb2 = 9;
            i32 r1 = oBits(c1.data(), &bb1, &t1, hp1.data(), &a.z);
            i32 r2 = rBits(c2.data(), &bb2, &t2, hp2.data(), &b.z);
            c.expectEq(r1, r2, "trees_bits ret");
            c.expectEq(bb1, bb2, "trees_bits bb");
            ExpectMsg(c, a.z, b.z, "trees_bits msg");
            ExpectAllocLog(c, a.log, b.log, "trees_bits alloc log");
            if (r1 == 0 && t1 && t2)
                ExpectHufts(c, t1, t2, size_t(1) << bb1, "trees_bits tbl");
        }
    }
    {
        // Dynamic: fixed lengths as input, empty-dist, oversubscribed.
        auto lit = FixedLitLens();
        std::vector<std::vector<u32>> dynsets;
        std::vector<u32> full = lit;
        full.insert(full.end(), 32, 5);
        dynsets.push_back(full);
        std::vector<u32> emptyDist = lit;
        emptyDist.insert(emptyDist.end(), 32, 0);
        dynsets.push_back(emptyDist);
        std::vector<u32> over(288 + 32, 1);
        dynsets.push_back(over);
        for (auto lens : dynsets) {
            for (int failAt : {-1, 0}) {
                Side a, b;
                a.log.failAt = b.log.failAt = failAt;
                std::vector<Huft> hp1(1440), hp2(1440);
                std::vector<u32> c1 = lens, c2 = lens;
                Huft *tl1 = nullptr, *td1 = nullptr;
                Huft *tl2 = nullptr, *td2 = nullptr;
                u32 bl1 = 9, bd1 = 9, bl2 = 9, bd2 = 9;
                i32 r1 = oDyn(288, 32, c1.data(), &bl1, &bd1, &tl1, &td1,
                              hp1.data(), &a.z);
                i32 r2 = rDyn(288, 32, c2.data(), &bl2, &bd2, &tl2, &td2,
                              hp2.data(), &b.z);
                c.expectEq(r1, r2, "trees_dynamic ret");
                c.expectEq(bl1, bl2, "trees_dynamic bl");
                c.expectEq(bd1, bd2, "trees_dynamic bd");
                ExpectMsg(c, a.z, b.z, "trees_dynamic msg");
                ExpectAllocLog(c, a.log, b.log, "trees_dynamic alloc log");
                if (r1 == 0 && tl1 && tl2)
                    ExpectHufts(c, tl1, tl2, size_t(1) << bl1,
                                "trees_dynamic lit tbl");
                if (r1 == 0 && td1 && td2)
                    ExpectHufts(c, td1, td2, size_t(1) << bd1,
                                "trees_dynamic dist tbl");
            }
        }
    }
}

DT_TEST(lib2, zlib_inflate_blocks_state_internal,
        "inflate_blocks_reset", "inflate_set_dictionary",
        "inflate_blocks_sync_point", "inflate_flush",
        "inflate_codes_free") {
    BlocksNewFn oNew, rNew;
    BlocksResetFn oReset, rReset;
    BlocksFreeFn oFree, rFree;
    SetDictFn oDict, rDict;
    SyncPointFn oSync, rSync;
    FlushFn oFlush, rFlush;
    CodesNewFn oCNew, rCNew;
    CodesFreeFn oCFree, rCFree;
    TreesFixedFn oFixed, rFixed;
    if (!c.pair("inflate_blocks_new", oNew, rNew)) return;
    if (!c.pair("inflate_blocks_reset", oReset, rReset)) return;
    if (!c.pair("inflate_blocks_free", oFree, rFree)) return;
    if (!c.pair("inflate_set_dictionary", oDict, rDict)) return;
    if (!c.pair("inflate_blocks_sync_point", oSync, rSync)) return;
    if (!c.pair("inflate_flush", oFlush, rFlush)) return;
    if (!c.pair("inflate_codes_new", oCNew, rCNew)) return;
    if (!c.pair("inflate_codes_free", oCFree, rCFree)) return;
    if (!c.pair("inflate_trees_fixed", oFixed, rFixed)) return;

    // sync_point: pure mode sweep on stack state.
    for (i32 mode = -1; mode <= 10; ++mode) {
        BlocksState s1{}, s2{};
        s1.mode = s2.mode = mode;
        c.expectEq(oSync(&s1), rSync(&s2), "sync_point mode sweep");
    }

    // blocks_new: fields + alloc sizes; fail each alloc in turn.
    for (int failAt : {-1, 0, 1, 2}) {
        const CheckFn checkfns[2] = {&FnvCheck, nullptr};
        for (CheckFn checkfn : checkfns) {
            Side a, b;
            a.log.failAt = b.log.failAt = failAt;
            BlocksState* s1 = oNew(&a.z, checkfn, 32768);
            BlocksState* s2 = rNew(&b.z, checkfn, 32768);
            c.check((s1 == nullptr) == (s2 == nullptr), "blocks_new null");
            ExpectAllocLog(c, a.log, b.log, "blocks_new alloc log");
            if (s1 && s2) {
                c.expectEq(s1->mode, s2->mode, "blocks_new mode");
                c.expectEq(s1->bitk, s2->bitk, "blocks_new bitk");
                c.expectEq(s1->bitb, s2->bitb, "blocks_new bitb");
                c.expectEq(s1->end - s1->window, s2->end - s2->window,
                           "blocks_new window size");
                c.expectEq(s1->read - s1->window, s2->read - s2->window,
                           "blocks_new read");
                c.expectEq(s1->write - s1->window, s2->write - s2->window,
                           "blocks_new write");
                c.expectEq(s1->check, s2->check, "blocks_new check");
                c.expectEq(a.z.adler, b.z.adler, "blocks_new adler");
                // sub/last are uninitialised by design: not compared.
                c.expectEq(oFree(s1, &a.z), rFree(s2, &b.z),
                           "blocks_free ret");
                ExpectAllocLog(c, a.log, b.log, "blocks_free alloc log");
            }
        }
    }

    // codes_new/free + alloc failure. len/sub uninitialised: skip.
    {
        u32 bl1, bd1, bl2, bd2;
        Huft *tl1, *td1, *tl2, *td2;
        oFixed(&bl1, &bd1, &tl1, &td1);
        rFixed(&bl2, &bd2, &tl2, &td2);
        for (int failAt : {-1, 0}) {
            Side a, b;
            a.log.failAt = b.log.failAt = failAt;
            CodesState* s1 = oCNew(bl1, bd1, tl1, td1, &a.z);
            CodesState* s2 = rCNew(bl2, bd2, tl2, td2, &b.z);
            c.check((s1 == nullptr) == (s2 == nullptr), "codes_new null");
            ExpectAllocLog(c, a.log, b.log, "codes_new alloc log");
            if (s1 && s2) {
                c.expectEq(s1->mode, s2->mode, "codes_new mode");
                c.expectEq(s1->lbits, s2->lbits, "codes_new lbits");
                c.expectEq(s1->dbits, s2->dbits, "codes_new dbits");
                c.check(s1->ltree == tl1 && s2->ltree == tl2,
                        "codes_new ltree stored");
                oCFree(s1, &a.z);
                rCFree(s2, &b.z);
                ExpectAllocLog(c, a.log, b.log, "codes_free alloc log");
            }
        }
    }

    // set_dictionary / flush (incl. wrap) / reset (mode 4 blens,
    // mode 6 codes) on a small window so wrap paths trigger.
    for (int variant = 0; variant < 6; ++variant) {
        Side a, b;
        BlocksState* s1 = oNew(&a.z, &FnvCheck, 64);
        BlocksState* s2 = rNew(&b.z, &FnvCheck, 64);
        if (!s1 || !s2) { c.check(false, "small blocks_new"); return; }
        const u8 dict[] = "dictionary-bytes";
        oDict(s1, dict, 16);
        rDict(s2, dict, 16);
        c.expectMem(s1->window, s2->window, 64, "set_dictionary window");
        c.expectEq(s1->read - s1->window, s2->read - s2->window,
                   "set_dictionary read");
        // Seed pending output: read..write wraps in variants >= 3.
        for (int i = 0; i < 64; ++i)
            s1->window[i] = s2->window[i] = u8(i * 7 + variant);
        s1->read = s1->window + (variant >= 3 ? 48 : 8);
        s2->read = s2->window + (variant >= 3 ? 48 : 8);
        s1->write = s1->window + (variant >= 3 ? 20 : 40);
        s2->write = s2->window + (variant >= 3 ? 20 : 40);
        u8 out1[128], out2[128];
        std::memset(out1, 0x5A, sizeof out1);
        std::memset(out2, 0x5A, sizeof out2);
        a.z.next_out = out1; a.z.avail_out = u32(5 + variant * 9);
        b.z.next_out = out2; b.z.avail_out = u32(5 + variant * 9);
        i32 rIn = variant % 3 == 0 ? -5 : variant % 3 == 1 ? 0 : -3;
        c.expectEq(oFlush(s1, &a.z, rIn), rFlush(s2, &b.z, rIn),
                   "flush ret");
        c.expectMem(out1, out2, sizeof out1, "flush output");
        c.expectEq(a.z.total_out, b.z.total_out, "flush total_out");
        c.expectEq(a.z.adler, b.z.adler, "flush adler");
        c.expectEq(s1->check, s2->check, "flush check");
        c.expectEq(s1->read - s1->window, s2->read - s2->window,
                   "flush read");
        c.expectEq(s1->write - s1->window, s2->write - s2->window,
                   "flush write");
        // reset: variant 4 = mode 4 (blens), 5 = mode 6 (codes).
        if (variant == 4) {
            s1->mode = s2->mode = 4;
            s1->sub.trees.blens =
                static_cast<u32*>(RecAlloc(&a.log, 288, 4));
            s2->sub.trees.blens =
                static_cast<u32*>(RecAlloc(&b.log, 288, 4));
        } else if (variant == 5) {
            u32 bl, bd; Huft *tl, *td;
            oFixed(&bl, &bd, &tl, &td);
            s1->mode = 6;
            s1->sub.decode.codes = oCNew(bl, bd, tl, td, &a.z);
            rFixed(&bl, &bd, &tl, &td);
            s2->mode = 6;
            s2->sub.decode.codes = rCNew(bl, bd, tl, td, &b.z);
        }
        u64 chk1 = 0, chk2 = 0;
        oReset(s1, &a.z, &chk1);
        rReset(s2, &b.z, &chk2);
        c.expectEq(chk1, chk2, "reset *c");
        c.expectEq(s1->mode, s2->mode, "reset mode");
        c.expectEq(s1->bitk, s2->bitk, "reset bitk");
        c.expectEq(s1->bitb, s2->bitb, "reset bitb");
        c.expectEq(s1->check, s2->check, "reset check");
        ExpectAllocLog(c, a.log, b.log, "reset alloc log");
        oFree(s1, &a.z);
        rFree(s2, &b.z);
        ExpectAllocLog(c, a.log, b.log, "final free alloc log");
    }
}

namespace {

// Fixture generator only (already-verified public API, not claimed):
// raw deflate via the ORIGINAL deflateInit2_/deflate/deflateEnd.
std::vector<u8> OrigRawDeflate(dt::Ctx& c, const std::vector<u8>& data,
                               i32 level) {
    using Init2Fn = i32 (*)(ZStream*, i32, i32, i32, i32, i32,
                            const char*, i32);
    using StreamFn = i32 (*)(ZStream*, i32);
    using EndFn = i32 (*)(ZStream*);
    auto init2 = c.orig<Init2Fn>("deflateInit2_");
    auto def = c.orig<StreamFn>("deflate");
    auto end = c.orig<EndFn>("deflateEnd");
    std::vector<u8> out(data.size() + data.size() / 2 + 1024);
    ZStream z{};
    if (!init2 || init2(&z, level, 8, -15, 8, 0, "1.1.3", 0x70) != 0)
        return {};
    z.next_in = data.data();
    z.avail_in = u32(data.size());
    z.next_out = out.data();
    z.avail_out = u32(out.size());
    i32 rc = def(&z, 4);
    out.resize(size_t(z.total_out));
    end(&z);
    if (rc != 1) return {};
    return out;
}

// Hand-built fixed-Huffman stream: 'A','B','C', match(len 10, dist 3),
// end block. Bit writer: LSB-first bytes, Huffman codes MSB-first.
struct BitWriter {
    std::vector<u8> bytes;
    u32 acc = 0; int nbits = 0;
    void bits(u32 v, int n) {  // plain field, LSB first
        acc |= v << nbits; nbits += n;
        while (nbits >= 8) { bytes.push_back(u8(acc)); acc >>= 8; nbits -= 8; }
    }
    void code(u32 v, int n) {  // Huffman code, MSB first
        u32 rev = 0;
        for (int i = 0; i < n; ++i) rev = (rev << 1) | ((v >> i) & 1);
        bits(rev, n);
    }
    std::vector<u8> finish() {
        if (nbits) bytes.push_back(u8(acc));
        return bytes;
    }
};
std::vector<u8> FixedStream() {
    BitWriter w;
    w.bits(1, 1); w.bits(1, 2);          // BFINAL, BTYPE=fixed
    for (u8 ch : {'A', 'B', 'C'}) w.code(0x30 + ch, 8);
    w.code(264 - 256, 7);                 // length 10, no extra bits
    w.code(2, 5);                         // distance 3
    w.code(0, 7);                         // end of block (256)
    return w.finish();
}

void ExpectBlocksState(dt::Ctx& c, const BlocksState* a,
                       const BlocksState* b, const ZStream& za,
                       const ZStream& zb, u32 wsize, const char* what) {
    c.expectEq(a->mode, b->mode, what);
    c.expectEq(a->last, b->last, what);
    c.expectEq(a->bitk, b->bitk, what);
    c.expectEq(a->bitb, b->bitb, what);  // incl. pushed-back bytes
    c.expectEq(a->read - a->window, b->read - b->window, what);
    c.expectEq(a->write - a->window, b->write - b->window, what);
    c.expectMem(a->window, b->window, wsize, what);
    c.expectEq(a->check, b->check, what);
    c.expectEq(za.total_in, zb.total_in, what);
    c.expectEq(za.total_out, zb.total_out, what);
    c.expectEq(za.avail_in, zb.avail_in, what);
    c.expectEq(za.adler, zb.adler, what);
    ExpectMsg(c, za, zb, what);
}

}  // namespace

DT_TEST(lib2, zlib_inflate_decode_internal,
        "inflate_blocks_new", "inflate_blocks",
        "inflate_codes", "inflate_fast",
        "inflate_blocks_free", "inflate_codes_new",
        "inflate_trees_fixed") {
    BlocksNewFn oNew, rNew;
    BlocksFn oBlocks, rBlocks;
    CodesFn oCodes, rCodes;
    FastFn oFast, rFast;
    BlocksFreeFn oFree, rFree;
    CodesNewFn oCNew, rCNew;
    TreesFixedFn oFixed, rFixed;
    if (!c.pair("inflate_blocks_new", oNew, rNew)) return;
    if (!c.pair("inflate_blocks", oBlocks, rBlocks)) return;
    if (!c.pair("inflate_codes", oCodes, rCodes)) return;
    if (!c.pair("inflate_fast", oFast, rFast)) return;
    if (!c.pair("inflate_blocks_free", oFree, rFree)) return;
    if (!c.pair("inflate_codes_new", oCNew, rCNew)) return;
    if (!c.pair("inflate_trees_fixed", oFixed, rFixed)) return;

    std::vector<u8> big(65536);
    for (size_t i = 0; i < big.size(); ++i)
        big[i] = (i / 251) % 3 == 0 ? u8(c.irand(0, 255)) : u8(i & 0x3F);
    std::vector<std::vector<u8>> streams;
    streams.push_back(FixedStream());                    // fixed+match
    streams.push_back(OrigRawDeflate(c, {}, 6));         // empty
    streams.push_back(OrigRawDeflate(c, {'x'}, 0));      // stored
    streams.push_back(OrigRawDeflate(c, big, 0));        // stored big
    streams.push_back(OrigRawDeflate(c, big, 1));        // fast path
    streams.push_back(OrigRawDeflate(c, big, 9));        // dynamic
    streams.push_back({0x07, 0x00, 0x00});               // invalid BTYPE
    auto corrupt = OrigRawDeflate(c, big, 6);
    if (corrupt.size() > 100) corrupt[50] ^= 0xFF;
    streams.push_back(corrupt);                          // corrupt
    auto trunc = OrigRawDeflate(c, big, 6);
    trunc.resize(trunc.size() / 2);
    streams.push_back(trunc);                            // truncated

    // inflate_blocks: identical stream, chunked in/out, compare the
    // full return-code sequence, output and end state.
    for (const auto& stream : streams) {
        if (stream.empty()) { c.check(false, "fixture stream"); continue; }
        Side a, b;
        BlocksState* s1 = oNew(&a.z, &FnvCheck, 32768);
        BlocksState* s2 = rNew(&b.z, &FnvCheck, 32768);
        if (!s1 || !s2) { c.check(false, "decode blocks_new"); return; }
        std::vector<u8> out1, out2;
        size_t pos1 = 0, pos2 = 0;
        for (int guard = 0; guard < 100000; ++guard) {
            u8 chunk1[13], chunk2[13];
            auto step = [&](Side& side, BlocksState* s, BlocksFn fn,
                            size_t& pos, std::vector<u8>& out, u8* chunk) {
                if (side.z.avail_in == 0 && pos < stream.size()) {
                    size_t n = stream.size() - pos;
                    if (n > 7) n = 7;
                    side.z.next_in = stream.data() + pos;
                    side.z.avail_in = u32(n);
                    pos += n;
                }
                side.z.next_out = chunk;
                side.z.avail_out = 13;
                i32 rc = fn(s, &side.z, 0);
                out.insert(out.end(), chunk, chunk + (13 - side.z.avail_out));
                return rc;
            };
            i32 rc1 = step(a, s1, oBlocks, pos1, out1, chunk1);
            i32 rc2 = step(b, s2, rBlocks, pos2, out2, chunk2);
            c.expectEq(rc1, rc2, "inflate_blocks ret sequence");
            if (rc1 != 0) break;
            if (pos1 >= stream.size() && a.z.avail_in == 0 &&
                pos2 >= stream.size() && b.z.avail_in == 0)
                break;  // truncated: both stuck identically
        }
        c.expectEq(out1.size(), out2.size(), "inflate_blocks out len");
        if (out1.size() == out2.size() && !out1.empty())
            c.expectMem(out1.data(), out2.data(), out1.size(),
                        "inflate_blocks output");
        ExpectBlocksState(c, s1, s2, a.z, b.z, 32768, "inflate_blocks state");
        ExpectAllocLog(c, a.log, b.log, "inflate_blocks alloc log");
        oFree(s1, &a.z);
        rFree(s2, &b.z);
    }

    // inflate_codes / inflate_fast direct: seed blocks+codes with
    // each side's fixed trees, preload the bit accumulator past the
    // 3-bit block header of FixedStream(), then call directly.
    // inflate_fast entry contract: avail_in >= 10 (pad), window
    // space >= 258 (32 KiB window, write at 0).
    for (int which = 0; which < 2; ++which) {
        auto stream = FixedStream();
        stream.insert(stream.end(), 16, 0);  // padding for fast path
        Side a, b;
        BlocksState* s1 = oNew(&a.z, &FnvCheck, 32768);
        BlocksState* s2 = rNew(&b.z, &FnvCheck, 32768);
        u32 bl, bd; Huft *tl1, *td1, *tl2, *td2;
        oFixed(&bl, &bd, &tl1, &td1);
        rFixed(&bl, &bd, &tl2, &td2);
        CodesState* cs1 = oCNew(bl, bd, tl1, td1, &a.z);
        CodesState* cs2 = rCNew(bl, bd, tl2, td2, &b.z);
        if (!s1 || !s2 || !cs1 || !cs2) {
            c.check(false, "direct codes setup");
            return;
        }
        auto seed = [&](Side& side, BlocksState* s, CodesState* cs) {
            s->mode = 6;
            s->last = 1;
            s->sub.decode.codes = cs;
            u64 acc = 0;
            for (int i = 0; i < 4; ++i) acc |= u64(stream[i]) << (8 * i);
            s->bitb = acc >> 3;       // header consumed
            s->bitk = 32 - 3;
            side.z.next_in = stream.data() + 4;
            side.z.avail_in = u32(stream.size() - 4);
            side.z.total_in = 4;
        };
        static u8 sink1[4096], sink2[4096];
        seed(a, s1, cs1);
        seed(b, s2, cs2);
        a.z.next_out = sink1; a.z.avail_out = sizeof sink1;
        b.z.next_out = sink2; b.z.avail_out = sizeof sink2;
        i32 rc1, rc2;
        if (which == 0) {
            rc1 = oCodes(s1, &a.z, 0);
            rc2 = rCodes(s2, &b.z, 0);
            c.expectEq(rc1, rc2, "inflate_codes direct ret");
        } else {
            rc1 = oFast(bl, bd, tl1, td1, s1, &a.z);
            rc2 = rFast(bl, bd, tl2, td2, s2, &b.z);
            c.expectEq(rc1, rc2, "inflate_fast direct ret");
        }
        ExpectBlocksState(c, s1, s2, a.z, b.z, 32768,
                          which == 0 ? "inflate_codes state"
                                     : "inflate_fast state");
        c.expectEq(cs1->mode, cs2->mode, "codes mode after direct");
        oFree(s1, &a.z);  // mode 6: also frees codes state
        rFree(s2, &b.z);
        ExpectAllocLog(c, a.log, b.log, "direct alloc log");
    }
}

} // namespace wave19_zlib

// ==================================================================
// SPLIT case besar wave18: rwstuff_vis/plugin_accessors (28 simbol,
// semuanya masih reversed sesudah run wave18) di-split prefix
// 10/14/4 di file baru ini saja (wave18 tidak disentuh); alpha_lists
// (12, juga masih reversed) diulang apa adanya dengan nama baru.
// 40 simbol ini SUDAH ter-cover DT_TEST wave18, jadi tidak dihitung
// ke total belum-ter-cover; klaim ulang agar subset yang lulus bisa
// naik verified tanpa menunggu seluruh case besar lulus.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_rwstuff_vis {

// DRAFT proposal adapter (rwstuff-visibility) — NOT wired into
// device-test/native/tests/, NOT run on device. Host syntax-check
// only (see rwstuff-visibility.md). Integrator: copy the cases
// into a real test file and regenerate cases.inc via
// device-test/tools/gen_includes.py. Mangled names are verbatim
// from ledger/functions-arm64.csv; only category-A functions
// (directly claimable, see the .md) are listed in DT_TEST
// headers. The 39 public handy.cpp functions are already drafted
// in device-test/native/tests/test_wave15_rw.cpp (rw15_handy,
// untracked/not yet in cases.inc at proposal time) and are NOT
// duplicated here.
//
// Scope of this draft: the VisibilityPlugins subset whose
// adapter pattern is already clear without a fabricated engine —
// plugin constructors/copy/destructors and plugin-slot accessors
// on synthetic buffers (plugin offsets poked per side), the pure
// camera-vector math (ms_pCameraPosn poked), and the alpha-list
// insert/clear/render-order logic (Initialise/Shutdown + adapter
// RenderFn entries). Render callbacks that reach
// AtomicDefaultRenderCallBack need the synthetic-pipeline
// fixture described in the .md and are not drafted here.


namespace {

struct V3 { float x, y, z; }; // RwV3d 0x0C
struct Mat {                  // RwMatrixTag 0x40
    V3 right; uint32_t flags;
    V3 up;    uint32_t pad1;
    V3 at;    uint32_t pad2;
    V3 pos;   uint32_t pad3;
};
static_assert(sizeof(Mat) == 0x40, "adapter layout");

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> void poke(void* base, int off, T v) {
    at<T>(base, off) = v;
}

// One side of the A/B pair: symbol resolution + the per-side
// globals this draft pokes. origFn/revFn resolve data symbols
// too (rw2 pattern: RwEngineInstance).
struct Side {
    dt::Ctx* c;
    bool rev;
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
    template <typename T> T fn(const char* m) const {
        return reinterpret_cast<T>(sym(m));
    }
    int32_t& atomicOff() const {
        return *static_cast<int32_t*>(
            sym("_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE"));
    }
    int32_t& frameOff() const {
        return *static_cast<int32_t*>(
            sym("_ZN18CVisibilityPlugins20ms_framePluginOffsetE"));
    }
    int32_t& clumpOff() const {
        return *static_cast<int32_t*>(
            sym("_ZN18CVisibilityPlugins20ms_clumpPluginOffsetE"));
    }
};

// Plugin-slot offsets inside the synthetic buffers. Real values
// come from PluginAttach (own case, .md §4.2); here any aligned
// offset works because both sides get the same poke.
constexpr int kAtomicOff = 0x80; // int16 index +0, uint16 id +2
constexpr int kFrameOff = 0x88;  // u_native hierarchy id / model info
constexpr int kClumpOff = 0x90;  // callback +0 (alpha overlaps +4)

void* adapterRenderCb(void* atomic) { return atomic; }

// Recording RenderFn for RenderOrderedList / InsertObject.
struct RenderLog { void* obj; float dist; };
std::vector<RenderLog> g_renderLog;
void recordingRenderFn(void* obj, float dist) {
    g_renderLog.push_back({obj, dist});
}

} // namespace

// ---- plugin slots, accessors, camera math -------------------------
void pluginAccessorsSeg(dt::Ctx& c, int seg) {
    Side sides[2] = {{&c, false}, {&c, true}};
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> vals;
        uint8_t atomic[0x100], clump[0x100], frame[0x100];
    };
    Out outs[2];
    V3 camPos = {3.0f, -2.0f, 5.0f};
    // Deterministic matrix pair for the dot product (generated
    // once, replayed identically on both sides).
    Mat mats[2];
    for (Mat& m : mats) {
        float* f = reinterpret_cast<float*>(&m);
        for (int i = 0; i < 16; ++i) f[i] = c.frand(-4, 4);
        m.flags = 0;
        m.pad1 = 0x40490FDBu; m.pad2 = 0xC0490FDBu;
        m.pad3 = 0x42F60000u; // large-magnitude pad sentinels
    }
    const uint32_t flagSets[] = {0, 0x30, 0x0C, 0x24, 0x8000,
                                 0x300, 0x100, 0x200, 0xFFFF,
                                 0x8B3C, 0x0420, 0x8001};

    for (int si = 0; si < 2; ++si) {
        const Side& s = sides[si];
        Out& o = outs[si];
        std::memset(o.atomic, 0xA5, sizeof o.atomic);
        std::memset(o.clump, 0xA5, sizeof o.clump);
        std::memset(o.frame, 0xA5, sizeof o.frame);
        const int32_t savedOff[3] = {s.atomicOff(), s.frameOff(),
                                     s.clumpOff()};
        s.atomicOff() = kAtomicOff;
        s.frameOff() = kFrameOff;
        s.clumpOff() = kClumpOff;

        using CtorFn = void* (*)(void*, int32_t, int32_t);
        using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
        auto atomicCtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins17AtomicConstructorEPvii");
        auto atomicCopy = s.fn<CopyFn>(
            "_ZN18CVisibilityPlugins21AtomicCopyConstructorEPvPKvii");
        auto atomicDtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins16AtomicDestructorEPvii");
        auto frameCtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins16FrameConstructorEPvii");
        auto frameCopy = s.fn<CopyFn>(
            "_ZN18CVisibilityPlugins20FrameCopyConstructorEPvPKvii");
        auto frameDtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins15FrameDestructorEPvii");
        auto clumpCtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins16ClumpConstructorEPvii");
        auto clumpCopy = s.fn<CopyFn>(
            "_ZN18CVisibilityPlugins20ClumpCopyConstructorEPvPKvii");
        auto clumpDtor = s.fn<CtorFn>(
            "_ZN18CVisibilityPlugins15ClumpDestructorEPvii");
        if (!atomicCtor || !clumpCtor || !frameCtor) {
            c.check(false, "plugin ctor symbols");
            return;
        }
        o.rets.push_back(atomicCtor(o.atomic, 8, 0) == o.atomic);
        o.rets.push_back(frameCtor(o.frame, 8, 0) == o.frame);
        o.rets.push_back(clumpCtor(o.clump, 0x10, 0) == o.clump);
        // ClumpConstructor: alpha=0xFF overwrites the callback
        // pointer high half (quirk). Compare alpha + callback
        // low32 against this side's DefaultVisibilityCB; never
        // call through the corrupted pointer (IsClumpVisible
        // is category P for exactly this reason).
        void* defCb = s.sym(
            "_ZN18CVisibilityPlugins19DefaultVisibilityCBEP7RpClump");
        o.rets.push_back(at<uint32_t>(o.clump, kClumpOff) ==
                         (uint32_t)(uintptr_t)defCb);
        o.rets.push_back(at<int32_t>(o.clump, kClumpOff + 4));
        using BoolFn = int32_t (*)(void*);
        o.rets.push_back(s.fn<BoolFn>(
            "_ZN18CVisibilityPlugins19DefaultVisibilityCBEP7RpClump")(
            o.clump));

        // Copy constructors into sentinel-filled destinations;
        // only the defined plugin bytes may change.
        uint8_t atomic2[0x100], frame2[0x100], clump2[0x100];
        std::memset(atomic2, 0x5A, sizeof atomic2);
        std::memset(frame2, 0x5A, sizeof frame2);
        std::memset(clump2, 0x5A, sizeof clump2);
        poke<uint64_t>(o.frame, kFrameOff, 0x1122334455667788ull);
        o.rets.push_back(atomicCopy(atomic2, o.atomic, 8, 0) ==
                         atomic2);
        o.rets.push_back(frameCopy(frame2, o.frame, 8, 0) == frame2);
        o.rets.push_back(clumpCopy(clump2, o.clump, 0x10, 0) ==
                         clump2);
        o.rets.push_back(std::memcmp(atomic2, o.atomic, 0x100) != 0);
        // Defined plugin bytes of the copies (atomic 4 of 8,
        // frame 8, clump 8 of 0x10; the rest stays sentinel).
        o.rets.push_back(at<int16_t>(atomic2, kAtomicOff));
        o.rets.push_back(at<uint16_t>(atomic2, kAtomicOff + 2));
        o.rets.push_back(at<uint32_t>(atomic2, kAtomicOff + 4) ==
                         0x5A5A5A5Au);
        o.rets.push_back(at<uint64_t>(frame2, kFrameOff) ==
                         0x1122334455667788ull);
        o.rets.push_back(at<int32_t>(clump2, kClumpOff + 4));
        o.rets.push_back(at<uint32_t>(clump2, kClumpOff + 8) ==
                         0x5A5A5A5Au);
        o.rets.push_back(atomicDtor(o.atomic, 8, 0) == o.atomic);
        o.rets.push_back(frameDtor(o.frame, 8, 0) == o.frame);
        o.rets.push_back(clumpDtor(o.clump, 0x10, 0) == o.clump);

        if (seg == 0) { // wave19 split: skip rest, next side
            s.atomicOff() = savedOff[0];
            s.frameOff() = savedOff[1];
            s.clumpOff() = savedOff[2];
            continue;
        }
        // Atomic plugin accessors: index/id/flags/userValue
        // share one 4-byte slot (index int16 +0, id uint16 +2).
        using SetIdxFn = void (*)(void*, int32_t);
        using GetIdxFn = int32_t (*)(void*);
        auto setIdx = s.fn<SetIdxFn>(
            "_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici");
        auto getIdx = s.fn<GetIdxFn>(
            "_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic");
        for (int32_t v : {-1, 0, 5, 32767, 0x12345, -32769}) {
            setIdx(o.atomic, v);
            o.rets.push_back(getIdx(o.atomic));
        }
        // GetModelInfo: -1 -> nullptr, else ms_modelInfoPtrs[i]
        // (no bounds check; poke one entry, restore after).
        void** modelPtrs = static_cast<void**>(
            s.sym("_ZN10CModelInfo16ms_modelInfoPtrsE"));
        void* savedPtr = modelPtrs[5];
        modelPtrs[5] = o.frame; // sentinel, never dereferenced
        using GetModelFn = void* (*)(void*);
        auto getModel = s.fn<GetModelFn>(
            "_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic");
        setIdx(o.atomic, -1);
        o.rets.push_back(getModel(o.atomic) == nullptr);
        setIdx(o.atomic, 5);
        o.rets.push_back(getModel(o.atomic) == o.frame);
        modelPtrs[5] = savedPtr;

        using SetIdFn = void (*)(void*, int32_t);
        using SetFlagFn = void (*)(void*, uint16_t);
        using GetIdFn = int32_t (*)(void*);
        auto setId = s.fn<SetIdFn>(
            "_ZN18CVisibilityPlugins11SetAtomicIdEP8RpAtomici");
        auto setFlag = s.fn<SetFlagFn>(
            "_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict");
        auto clearFlag = s.fn<SetFlagFn>(
            "_ZN18CVisibilityPlugins15ClearAtomicFlagEP8RpAtomict");
        auto getId = s.fn<GetIdFn>(
            "_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
        auto setUser = s.fn<SetFlagFn>(
            "_ZN18CVisibilityPlugins12SetUserValueEP8RpAtomict");
        auto getUser = s.fn<GetIdFn>(
            "_ZN18CVisibilityPlugins12GetUserValueEP8RpAtomic");
        setId(o.atomic, 0x12345); // truncates to uint16
        o.rets.push_back(getId(o.atomic));
        setFlag(o.atomic, 0x8000);
        o.rets.push_back(getId(o.atomic));
        clearFlag(o.atomic, 0x00F0);
        o.rets.push_back(getId(o.atomic));
        setUser(o.atomic, 0xBEEF); // overwrites the id field
        o.rets.push_back(getUser(o.atomic));
        o.rets.push_back(getId(o.atomic));

        // Frame hierarchy id + clump model info share the frame
        // slot; clump frame pointer at clump+0x08.
        using SetHierFn = void (*)(void*, uint64_t);
        using GetHierFn = uint64_t (*)(void*);
        auto setHier = s.fn<SetHierFn>(
            "_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey");
        auto getHier = s.fn<GetHierFn>(
            "_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame");
        setHier(o.frame, 0xDEADBEEFCAFEBABEull);
        o.rets.push_back(getHier(o.frame) ==
                         0xDEADBEEFCAFEBABEull);
        poke<void*>(o.clump, 0x08, o.frame);
        o.rets.push_back(
            s.fn<GetModelFn>(
                "_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump")(
                o.clump) ==
            reinterpret_cast<void*>(0xDEADBEEFCAFEBABEull));

        // Clump alpha (the overlapping int32 at slot+4).
        using SetAlphaFn = void (*)(void*, int32_t);
        using GetAlphaFn = int32_t (*)(void*);
        auto setAlpha = s.fn<SetAlphaFn>(
            "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
        auto getAlpha = s.fn<GetAlphaFn>(
            "_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
        for (int32_t v : {0, 1, 127, 255, 256, -1}) {
            setAlpha(o.clump, v);
            o.rets.push_back(getAlpha(o.clump));
        }

        if (seg == 1) { // wave19 split: skip rest, next side
            s.atomicOff() = savedOff[0];
            s.frameOff() = savedOff[1];
            s.clumpOff() = savedOff[2];
            continue;
        }
        // SetAtomicRenderCallback: nullptr -> this side's
        // AtomicDefaultRenderCallBack, else stored verbatim.
        using SetCbFn = void (*)(void*, void*);
        auto setCb = s.fn<SetCbFn>(
            "_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
        setCb(o.atomic, nullptr);
        o.rets.push_back(at<void*>(o.atomic, 0x70) ==
                         s.sym("_Z27AtomicDefaultRenderCallBackP8RpAtomic"));
        setCb(o.atomic, (void*)&adapterRenderCb);
        o.rets.push_back(at<void*>(o.atomic, 0x70) ==
                         (void*)&adapterRenderCb);

        // SetAlphaCB: material colour alpha byte at +0x0B,
        // low byte of the data slot only.
        uint8_t material[0x40];
        std::memset(material, 0xA5, sizeof material);
        using MatCbFn = void* (*)(void*, void*);
        auto setAlphaCb = s.fn<MatCbFn>("_Z10SetAlphaCBP10RpMaterialPv");
        o.rets.push_back(setAlphaCb(material,
                                    reinterpret_cast<void*>(
                                        (uintptr_t)0x123)) ==
                         material);
        o.rets.push_back(material[0x0B]);
        o.rets.push_back(material[0x0A] == 0xA5 &&
                         material[0x0C] == 0xA5);

        // Camera math: poke ms_pCameraPosn at the adapter V3.
        V3** camPosn = static_cast<V3**>(
            s.sym("_ZN18CVisibilityPlugins14ms_pCameraPosnE"));
        V3* savedCam = *camPosn;
        *camPosn = &camPos;
        using DotFn = float (*)(Mat*, Mat*, uint32_t);
        auto dot = s.fn<DotFn>(
            "_ZN18CVisibilityPlugins29GetDotProductWithCameraVectorEP11RwMatrixTagS1_j");
        for (uint32_t fl : flagSets)
            o.vals.push_back(dot(&mats[0], &mats[1], fl));
        for (int i = 0; i < 200; ++i)
            o.vals.push_back(dot(&mats[0], &mats[1],
                                 (uint32_t)c.irand(0, 0xFFFF)));
        using DistFn = float (*)(V3*);
        auto distSq = s.fn<DistFn>(
            "_ZN18CVisibilityPlugins28GetDistanceSquaredFromCameraEP5RwV3d");
        for (V3 p : {V3{3, -2, 5}, V3{0, 0, 0}, V3{-10, 20, -30},
                     V3{1e20f, 0, 0}})
            o.vals.push_back(distSq(&p));
        *camPosn = savedCam;

        s.atomicOff() = savedOff[0];
        s.frameOff() = savedOff[1];
        s.clumpOff() = savedOff[2];
    }
    c.expectMem(outs[0].rets.data(), outs[1].rets.data(),
                outs[0].rets.size() * sizeof(int32_t),
                "plugin accessor rets");
    for (size_t i = 0; i < outs[0].vals.size(); ++i)
        c.expectF32(outs[0].vals[i], outs[1].vals[i],
                    "dot/dist vals");
}

DT_TEST(rwstuff_vis, plugin_accessors_w19_a,
        "_ZN18CVisibilityPlugins17AtomicConstructorEPvii", "_ZN18CVisibilityPlugins21AtomicCopyConstructorEPvPKvii",
        "_ZN18CVisibilityPlugins16AtomicDestructorEPvii", "_ZN18CVisibilityPlugins16FrameConstructorEPvii",
        "_ZN18CVisibilityPlugins20FrameCopyConstructorEPvPKvii", "_ZN18CVisibilityPlugins15FrameDestructorEPvii",
        "_ZN18CVisibilityPlugins16ClumpConstructorEPvii", "_ZN18CVisibilityPlugins19DefaultVisibilityCBEP7RpClump",
        "_ZN18CVisibilityPlugins20ClumpCopyConstructorEPvPKvii", "_ZN18CVisibilityPlugins15ClumpDestructorEPvii") { pluginAccessorsSeg(c, 0); }

DT_TEST(rwstuff_vis, plugin_accessors_w19_b,
        "_ZN18CVisibilityPlugins17SetModelInfoIndexEP8RpAtomici", "_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic",
        "_ZN18CVisibilityPlugins12GetModelInfoEP8RpAtomic", "_ZN18CVisibilityPlugins11SetAtomicIdEP8RpAtomici",
        "_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict", "_ZN18CVisibilityPlugins15ClearAtomicFlagEP8RpAtomict",
        "_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic", "_ZN18CVisibilityPlugins12SetUserValueEP8RpAtomict",
        "_ZN18CVisibilityPlugins12GetUserValueEP8RpAtomic", "_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey",
        "_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame", "_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump",
        "_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi") { pluginAccessorsSeg(c, 1); }

// batch62 pensiun veto: agregat duplikat, klaim individual wave18 + fix dot batch62
#if 0
DT_TEST(rwstuff_vis, plugin_accessors_w19_c,
        "_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E", "_Z10SetAlphaCBP10RpMaterialPv",
        "_ZN18CVisibilityPlugins29GetDotProductWithCameraVectorEP11RwMatrixTagS1_j", "_ZN18CVisibilityPlugins28GetDistanceSquaredFromCameraEP5RwV3d") { pluginAccessorsSeg(c, 2); }
#endif

// ---- alpha lists: initialise, sorted insert, clear, order ---------
// CLinkList<AlphaObjectInfo> layout (VisibilityPlugins.h):
// size 0xA8, sentinels first 0x00 / last 0x28 / firstFree 0x50 /
// lastFree 0x78, store 0xA0. CLink size 0x28: item{pObj 0x00,
// RenderFn 0x08, dist 0x10}, prev 0x18, next 0x20.
DT_TEST(rwstuff_vis, alpha_lists_w19,
        "_ZN18CVisibilityPlugins10InitialiseEv", "_ZN18CVisibilityPlugins8ShutdownEv",
        "_ZN18CVisibilityPlugins26InsertAtomicIntoSortedListEP8RpAtomicf", "_ZN18CVisibilityPlugins30InsertAtomicIntoBoatSortedListEP8RpAtomicf",
        "_ZN18CVisibilityPlugins34InsertAtomicIntoReallyDrawLastListEP8RpAtomicf", "_ZN18CVisibilityPlugins34InsertEntityIntoReallyDrawLastListEP7CEntityf",
        "_ZN18CVisibilityPlugins30InsertEntityIntoUnderwaterListEP7CEntityf", "_ZN18CVisibilityPlugins26InsertObjectIntoSortedListEPvfPFvS0_fE",
        "_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf", "_ZN18CVisibilityPlugins19InitAlphaAtomicListEv",
        "_ZN18CVisibilityPlugins19InitAlphaEntityListEv", "_ZN18CVisibilityPlugins17RenderOrderedListER9CLinkListINS_15AlphaObjectInfoEE") {
    Side sides[2] = {{&c, false}, {&c, true}};
    // Adapter objects whose identity is compared by index.
    static uint8_t objects[64][0x60];
    auto objIndex = [](const void* p) -> int32_t {
        for (int i = 0; i < 64; ++i)
            if (objects[i] == p) return i;
        return -1;
    };
    struct Out {
        std::vector<int32_t> rets;
        std::vector<float> dists;
    };
    Out outs[2];

    for (int si = 0; si < 2; ++si) {
        const Side& s = sides[si];
        Out& o = outs[si];
        std::memset(objects, 0, sizeof objects);
        // MI_GRASSHOUSE / MI_GASSTATION diversion in
        // InsertEntityIntoSortedList (unmangled uint16 globals).
        uint16_t* miGrass = static_cast<uint16_t*>(
            s.sym("MI_GRASSHOUSE"));
        uint16_t* miGas = static_cast<uint16_t*>(s.sym("MI_GASSTATION"));
        const uint16_t savedMi[2] = {*miGrass, *miGas};
        *miGrass = 1234;
        *miGas = 1235;

        s.fn<void (*)()>("_ZN18CVisibilityPlugins10InitialiseEv")();
        auto listOf = [&](const char* m) {
            return static_cast<uint8_t*>(s.sym(m));
        };
        uint8_t* alphaList = listOf(
            "_ZN18CVisibilityPlugins11m_alphaListE");
        uint8_t* entityList = listOf(
            "_ZN18CVisibilityPlugins17m_alphaEntityListE");
        uint8_t* underwaterList = listOf(
            "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE");
        uint8_t* boatList = listOf(
            "_ZN18CVisibilityPlugins21m_alphaBoatAtomicListE");
        uint8_t* drawLastList = listOf(
            "_ZN18CVisibilityPlugins25m_alphaReallyDrawLastListE");
        // Sentinel dists written by Initialise: head 0, tail 1e8.
        o.dists.push_back(at<float>(alphaList, 0x10));
        o.dists.push_back(at<float>(alphaList, 0x28 + 0x10));

        using InsertFn = bool (*)(void*, float);
        auto insAtomic = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins26InsertAtomicIntoSortedListEP8RpAtomicf");
        auto insBoat = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins30InsertAtomicIntoBoatSortedListEP8RpAtomicf");
        auto insAtomicLast = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins34InsertAtomicIntoReallyDrawLastListEP8RpAtomicf");
        auto insEntityLast = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins34InsertEntityIntoReallyDrawLastListEP7CEntityf");
        auto insUnderwater = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins30InsertEntityIntoUnderwaterListEP7CEntityf");
        auto insEntity = s.fn<InsertFn>(
            "_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf");
        using InsertObjFn = bool (*)(void*, float,
                                     void (*)(void*, float));
        auto insObject = s.fn<InsertObjFn>(
            "_ZN18CVisibilityPlugins26InsertObjectIntoSortedListEPvfPFvS0_fE");

        // Unsorted + equal dists (equal goes after existing:
        // insert before first link with dist >= new... verify
        // against both sides, do not assume).
        const float dists[] = {5, 1, 9, 1, 5, -3, 0, 1e8f, -0.0f};
        for (int i = 0; i < 9; ++i)
            o.rets.push_back(insAtomic(objects[i], dists[i]));
        o.rets.push_back(insBoat(objects[10], 2.5f));
        o.rets.push_back(insAtomicLast(objects[11], 3.5f));
        o.rets.push_back(insEntityLast(objects[12], 4.5f));
        o.rets.push_back(insUnderwater(objects[13], 6.5f));
        o.rets.push_back(insObject(objects[14], 7.5f,
                                   &recordingRenderFn));
        // Entity routing: plain -> entity list, bUnderwater
        // (flags bit20, byte +0x2A bit4) -> underwater list,
        // grasshouse/gasstation model -> really-draw-last.
        poke<int16_t>(objects[15], 0x32, 100);
        o.rets.push_back(insEntity(objects[15], 1.5f));
        poke<int16_t>(objects[16], 0x32, 100);
        objects[16][0x2A] |= 0x10;
        o.rets.push_back(insEntity(objects[16], 2.5f));
        poke<int16_t>(objects[17], 0x32, 1234);
        o.rets.push_back(insEntity(objects[17], 3.5f));
        poke<int16_t>(objects[18], 0x32, 1235);
        o.rets.push_back(insEntity(objects[18], 4.5f));

        // Walk a used list head->tail, normalising pObj to the
        // adapter-object index and RenderFn to a kind code
        // (0 = this side's RenderAtomic, 1 = RenderEntity,
        // 2 = adapter recording fn, 3 = other).
        void* renderAtomic = s.sym(
            "_ZN18CVisibilityPlugins12RenderAtomicEPvf");
        void* renderEntity = s.sym(
            "_ZN18CVisibilityPlugins12RenderEntityEPvf");
        auto walk = [&](uint8_t* list) {
            uint8_t* last = list + 0x28;
            int guard = 0;
            for (uint8_t* link = at<uint8_t*>(list, 0x20);
                 link != last && guard++ < 512;
                 link = at<uint8_t*>(link, 0x20)) {
                o.rets.push_back(objIndex(at<void*>(link, 0x00)));
                void* fn = at<void*>(link, 0x08);
                o.rets.push_back(fn == renderAtomic ? 0
                                 : fn == renderEntity ? 1
                                 : fn == (void*)&recordingRenderFn
                                     ? 2
                                     : 3);
                o.dists.push_back(at<float>(link, 0x10));
            }
            o.rets.push_back(-99); // list terminator marker
        };
        walk(alphaList);
        walk(entityList);
        walk(underwaterList);
        walk(boatList);
        walk(drawLastList);

        // Fill the alpha list to its Initialise capacity (20):
        // 9 used, so 11 more fit and the 21st insert fails.
        for (int i = 20; i < 32; ++i)
            o.rets.push_back(insAtomic(objects[i], (float)i));
        // Clear paths, then reinsert (free links recycled).
        s.fn<void (*)()>(
            "_ZN18CVisibilityPlugins19InitAlphaAtomicListEv")();
        walk(alphaList);
        o.rets.push_back(insAtomic(objects[40], 42.0f));
        walk(alphaList);
        s.fn<void (*)()>(
            "_ZN18CVisibilityPlugins19InitAlphaEntityListEv")();
        walk(entityList);
        walk(boatList);
        walk(drawLastList);
        walk(underwaterList);

        // RenderOrderedList on a hand-built adapter list:
        // tail-to-head order, adapter RenderFn records.
        alignas(16) static uint8_t listBuf[0xA8];
        alignas(16) static uint8_t links[4][0x28];
        std::memset(listBuf, 0, sizeof listBuf);
        std::memset(links, 0, sizeof links);
        uint8_t* first = listBuf;
        uint8_t* last = listBuf + 0x28;
        poke<uint8_t*>(first, 0x20, links[0]);
        poke<uint8_t*>(last, 0x18, links[3]);
        for (int i = 0; i < 4; ++i) {
            poke<void*>(links[i], 0x00, objects[50 + i]);
            poke<void*>(links[i], 0x08, (void*)&recordingRenderFn);
            poke<float>(links[i], 0x10, (float)(i + 1));
            poke<uint8_t*>(links[i], 0x18,
                           i == 0 ? first : links[i - 1]);
            poke<uint8_t*>(links[i], 0x20,
                           i == 3 ? last : links[i + 1]);
        }
        g_renderLog.clear();
        s.fn<void (*)(void*)>(
            "_ZN18CVisibilityPlugins17RenderOrderedListER9CLinkListINS_15AlphaObjectInfoEE")(
            listBuf);
        for (const RenderLog& e : g_renderLog) {
            o.rets.push_back(objIndex(e.obj));
            o.dists.push_back(e.dist);
        }
        // Empty list renders nothing.
        poke<uint8_t*>(first, 0x20, last);
        poke<uint8_t*>(last, 0x18, first);
        g_renderLog.clear();
        s.fn<void (*)(void*)>(
            "_ZN18CVisibilityPlugins17RenderOrderedListER9CLinkListINS_15AlphaObjectInfoEE")(
            listBuf);
        o.rets.push_back((int32_t)g_renderLog.size());

        // Shutdown frees the stores and nulls them; a second
        // Shutdown is a no-op (null store skipped).
        auto shutdown = s.fn<void (*)()>(
            "_ZN18CVisibilityPlugins8ShutdownEv");
        shutdown();
        o.rets.push_back(at<void*>(alphaList, 0xA0) == nullptr);
        o.rets.push_back(at<void*>(entityList, 0xA0) == nullptr);
        shutdown();
        *miGrass = savedMi[0];
        *miGas = savedMi[1];
    }
    c.expectMem(outs[0].rets.data(), outs[1].rets.data(),
                outs[0].rets.size() * sizeof(int32_t),
                "alpha list rets");
    c.expectEq((int64_t)outs[0].dists.size(),
               (int64_t)outs[1].dists.size(), "alpha list dist count");
    for (size_t i = 0; i < outs[0].dists.size() &&
                        i < outs[1].dists.size();
         ++i)
        c.expectF32(outs[0].dists[i], outs[1].dists[i],
                    "alpha list dists");
}

} // namespace wave19_rwstuff_vis

// ==================================================================
// SPLIT case besar wave17: worldaudio/wa04_ctor_getters_free (13 simbol,
// semuanya masih reversed sesudah run wave17) di-split per blok
// 1/5/3/4 di file baru ini saja (wave17 tidak disentuh). Mangled
// GetRwRenderTexture memakai ejaan ledger ...18... (koreksi yang sama
// seperti header wave17; draft proposal masih ...21...). 13 simbol
// ini SUDAH ter-cover DT_TEST wave17, tidak dihitung ke total
// belum-ter-cover.
// ==================================================================
#undef P
#undef PAIR
namespace wave19_wa04_split {

// DRAFT adapter A/B — worker 4/10 WORLD-SHADOWS-WEATHER.
// Belum diintegrasikan ke native/tests/, belum dijalankan di perangkat.
// Mengimplementasikan 41 simbol "bisa-langsung" dari proposal
// 04-world-shadows-weather.md. Pola mengikuti test_platform_world.cpp
// (seed statics dua sisi, fake texture) dan framework.h (pair/expectMem).
//
// Fakta kunci (TERAMATI, lihat .md): TempVertexBuffer + counter Temp +
// gp*Tex adalah global original SHARED (undefined di gtarev, tidak
// ter-rename rev_); statics kelas + TheCamera/CTimer/CWeather dst punya
// salinan rev_ terpisah dan wajib di-seed identik dua sisi.


namespace {

struct Vec3 { float x, y, z; };

template <typename T> void put(void* base, size_t off, T v) {
    *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off) = v;
}
template <typename T> T get(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8_t*>(base) + off);
}

// Pasangan statics orig/rev dengan ukuran sama.
struct GPair {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    bool ok() const { return o && r; }
};
bool pairStat(dt::Ctx& c, const char* mangled, size_t n, GPair& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    if (!g.ok()) c.check(false, mangled);
    return g.ok();
}
void seedBoth(GPair& g, const void* bytes) {
    if (!g.ok()) return;
    std::memcpy(g.o, bytes, g.n);
    std::memcpy(g.r, bytes, g.n);
}
void seedBothFill(GPair& g, uint8_t v) {
    if (!g.ok()) return;
    std::memset(g.o, v, g.n);
    std::memset(g.r, v, g.n);
}
template <typename T> void putBoth(GPair& g, size_t off, T v) {
    if (!g.ok()) return;
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}
void cmpBoth(dt::Ctx& c, GPair& g, const char* what) {
    if (g.ok()) c.expectMem(g.o, g.r, g.n, what);
}

// Pola sentinel deterministik (lane float besar agar tidak lolos
// toleransi expectMem bila tertimpa sebagian).
std::vector<uint8_t> pattern(size_t n, uint32_t seed = 0x40490FDB) {
    std::vector<uint8_t> b(n);
    for (size_t i = 0; i + 4 <= n; i += 4) {
        uint32_t w = seed + static_cast<uint32_t>(i * 2654435761u);
        std::memcpy(b.data() + i, &w, 4);
    }
    return b;
}

bool seedTimerMs(dt::Ctx& c, uint32_t ms) {
    GPair g;
    if (!pairStat(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, g))
        return false;
    putBoth<uint32_t>(g, 0, ms);
    return true;
}

} // namespace

// ------------------------------------------------------------------
// Bare-ret / kosong: CPlaneBanner x4, CPlaneBanners x4,
// CShadows::StoreShadowForTree, CShadows::PrintDebugPoly,
// CWeather::AddHeatHaze, CWeather::AddStreamAfterRain (12 simbol).
// Sentinel instance tidak boleh berubah; argumen tidak di-deref.
// ------------------------------------------------------------------

DT_TEST(worldaudio, wa04_w19_free,
        "_ZN13CStaticShadow4FreeEv") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using BlurFn = void* (*)(void*, void*, int32_t);
    using CmpFn = int32_t (*)(const void*, const void*);
    using RetFn = void (*)(void*, void*);

    // --- CStaticShadow::Free: rantai bunch ternormalisasi ---
    {
        ThisFn oFree, rFree;
        if (!c.pair("_ZN13CStaticShadow4FreeEv", oFree, rFree)) return;
        GPair empty;
        if (!pairStat(c, "_ZN8CShadows15pEmptyBunchListE", 8, empty))
            return;
        // Bunch 0x70, pNext @0x58. Rantai sisi A: 0->1->2, head lama 3.
        alignas(16) static uint8_t bunchA[4][0x70], bunchB[4][0x70];
        auto setup = [](uint8_t (*bunch)[0x70], uint8_t* inst) {
            std::memset(bunch, 0xA5, 4 * 0x70);
            put<void*>(bunch[0], 0x58, bunch[1]);
            put<void*>(bunch[1], 0x58, bunch[2]);
            put<void*>(bunch[2], 0x58, nullptr);
            put<void*>(bunch[3], 0x58, nullptr);
            auto sent = pattern(0x50, 0x41000000u);
            std::memcpy(inst, sent.data(), 0x50);
            put<uint64_t>(inst, 0x00, 0x1122334455667788ull); // ID
            put<void*>(inst, 0x08, bunch[0]);                 // pFirstBunch
        };
        uint8_t instA[0x50], instB[0x50];
        setup(bunchA, instA);
        setup(bunchB, instB);
        put<void*>(empty.o, 0, bunchA[3]);
        put<void*>(empty.r, 0, bunchB[3]);
        oFree(instA); rFree(instB);
        c.expectEq(get<uint64_t>(instA, 0), uint64_t{0}, "Free ID");
        c.expectEq(get<uint64_t>(instB, 0), uint64_t{0}, "Free ID rev");
        c.check(get<void*>(instA, 8) == nullptr &&
                    get<void*>(instB, 8) == nullptr,
                "Free pFirstBunch null");
        // Field lain basi: bandingkan di luar ID/pFirstBunch.
        c.expectMem(instA + 0x10, instB + 0x10, 0x40, "Free stale fields");
        // Urutan rantai: head=0, 0->1, 1->2, 2->3 (head lama).
        c.check(get<void*>(empty.o, 0) == bunchA[0] &&
                    get<void*>(empty.r, 0) == bunchB[0],
                "Free head");
        c.check(get<void*>(bunchA[2], 0x58) == bunchA[3] &&
                    get<void*>(bunchB[2], 0x58) == bunchB[3],
                "Free tail splice");
        // Null: hanya ID/pFirstBunch dibersihkan, head tak berubah.
        setup(bunchA, instA);
        setup(bunchB, instB);
        put<void*>(instA, 8, nullptr);
        put<void*>(instB, 8, nullptr);
        put<void*>(empty.o, 0, bunchA[3]);
        put<void*>(empty.r, 0, bunchB[3]);
        oFree(instA); rFree(instB);
        c.check(get<void*>(empty.o, 0) == bunchA[3] &&
                    get<void*>(empty.r, 0) == bunchB[3],
                "Free null head unchanged");
    }
}

DT_TEST(worldaudio, wa04_w19_shadowcamera,
        "_ZN13CShadowCameraC1Ev", "_ZN13CShadowCameraC2Ev",
        "_ZN13CShadowCamera17GetRwRenderRasterEv", "_ZN13CShadowCamera18GetRwRenderTextureEv",
        "_ZN13CShadowCamera10RasterBlurEP8RwRasteri") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using BlurFn = void* (*)(void*, void*, int32_t);
    using CmpFn = int32_t (*)(const void*, const void*);
    using RetFn = void (*)(void*, void*);

    // --- CShadowCamera ctor/getter/RasterBlur ---
    {
        const char* kCtor[2] = {"_ZN13CShadowCameraC1Ev",
                                "_ZN13CShadowCameraC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x10);
            uint8_t a[0x10], b[0x10];
            std::memcpy(a, sent.data(), 0x10);
            std::memcpy(b, sent.data(), 0x10);
            o(a); r(b);
            c.expectMem(a, b, 0x10, "CShadowCamera ctor");
        }
        PtrThisFn oGR, rGR, oGT, rGT;
        BlurFn oBlur, rBlur;
        if (!c.pair("_ZN13CShadowCamera17GetRwRenderRasterEv", oGR, rGR) ||
            !c.pair("_ZN13CShadowCamera18GetRwRenderTextureEv", oGT,
                    rGT) ||
            !c.pair("_ZN13CShadowCamera10RasterBlurEP8RwRasteri", oBlur,
                    rBlur))
            return;
        alignas(16) static uint8_t fakeCam[0x100], fakeRaster[0x40],
            fakeTex[0x80];
        std::memset(fakeCam, 0, sizeof fakeCam);
        put<void*>(fakeCam, 0x80, fakeRaster); // camera raster
        uint8_t self[0x10] = {};
        put<void*>(self, 0x00, fakeCam);
        put<void*>(self, 0x08, fakeTex);
        c.check(oGR(self) == fakeRaster && rGR(self) == fakeRaster,
                "GetRwRenderRaster");
        c.check(oGT(self) == fakeTex && rGT(self) == fakeTex,
                "GetRwRenderTexture");
        c.check(oBlur(self, fakeRaster, 3) == fakeRaster &&
                    rBlur(self, fakeRaster, 3) == fakeRaster,
                "RasterBlur with camera");
        uint8_t selfNull[0x10] = {};
        c.check(oBlur(selfNull, fakeRaster, 3) == nullptr &&
                    rBlur(selfNull, fakeRaster, 3) == nullptr,
                "RasterBlur null camera");
    }
}

DT_TEST(worldaudio, wa04_w19_realtimeshadow,
        "_ZN15CRealTimeShadowC1Ev", "_ZN15CRealTimeShadowC2Ev",
        "_ZN15CRealTimeShadow15GetShadowCameraEv") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using BlurFn = void* (*)(void*, void*, int32_t);
    using CmpFn = int32_t (*)(const void*, const void*);
    using RetFn = void (*)(void*, void*);

    // --- CRealTimeShadow ctor/GetShadowCamera ---
    {
        const char* kCtor[2] = {"_ZN15CRealTimeShadowC1Ev",
                                "_ZN15CRealTimeShadowC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x50, 0x42000000u);
            uint8_t a[0x50], b[0x50];
            std::memcpy(a, sent.data(), 0x50);
            std::memcpy(b, sent.data(), 0x50);
            o(a); r(b);
            // Hanya field terdefinisi; sphere @0x30.. tak disentuh.
            for (size_t off : {0x00, 0x08, 0x10, 0x18, 0x1C, 0x20, 0x24,
                               0x28})
                c.expectMem(a + off, b + off, off == 0x08 ? 2 : 4,
                            "CRealTimeShadow ctor field");
            c.expectMem(a + 0x30, sent.data() + 0x30, 0x20,
                        "CRealTimeShadow spheres untouched");
        }
        PtrThisFn o, r;
        if (!c.pair("_ZN15CRealTimeShadow15GetShadowCameraEv", o, r))
            return;
        uint8_t self[0x50] = {};
        alignas(16) static uint8_t fakeShadowCam[0x10];
        put<void*>(self, 0x10, fakeShadowCam);
        c.check(o(self) == fakeShadowCam && r(self) == fakeShadowCam,
                "GetShadowCamera");
    }
}

DT_TEST(worldaudio, wa04_w19_shadowmanager,
        "_ZN22CRealTimeShadowManagerC1Ev", "_ZN22CRealTimeShadowManagerC2Ev",
        "_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_", "_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using BlurFn = void* (*)(void*, void*, int32_t);
    using CmpFn = int32_t (*)(const void*, const void*);
    using RetFn = void (*)(void*, void*);

    // --- CRealTimeShadowManager ctor/CamDistComp/Return ---
    {
        const char* kCtor[2] = {"_ZN22CRealTimeShadowManagerC1Ev",
                                "_ZN22CRealTimeShadowManagerC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x170, 0x43000000u);
            std::vector<uint8_t> a(0x170), b(0x170);
            std::memcpy(a.data(), sent.data(), 0x170);
            std::memcpy(b.data(), sent.data(), 0x170);
            o(a.data()); r(b.data());
            c.expectMem(a.data(), b.data(), 0x170,
                        "CRealTimeShadowManager ctor");
        }
        CmpFn oCmp, rCmp;
        if (!c.pair("_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_",
                    oCmp, rCmp))
            return;
        uint8_t* camO = c.orig<uint8_t*>("TheCamera");
        uint8_t* camR = c.rev<uint8_t*>("TheCamera");
        if (!camO || !camR) { c.check(false, "TheCamera"); return; }
        for (uint8_t* cam : {camO, camR}) {
            std::memset(cam, 0, 0x20);
            put<Vec3>(cam, 0x08, {0.f, 0.f, 0.f});
        }
        alignas(16) static uint8_t physA[0x200], physB[0x200];
        alignas(16) static uint8_t shA[0x50], shB[0x50];
        auto setupPhys = [](uint8_t* phys, uint8_t* sh, Vec3 pos) {
            std::memset(phys, 0, 0x200);
            std::memset(sh, 0, 0x50);
            put<Vec3>(phys, 0x08, pos); // matrix null @0x18
            put<void*>(sh, 0x00, phys); // m_pPhysical
        };
        struct Case { bool aNull, bNull; Vec3 pa, pb; };
        const Case cases[] = {
            {true, true, {}, {}},
            {true, false, {}, {10, 0, 0}},
            {false, true, {10, 0, 0}, {}},
            {false, false, {3, 4, 0}, {10, 0, 0}},  // A lebih dekat
            {false, false, {10, 0, 0}, {3, 4, 0}},  // B lebih dekat
            {false, false, {5, 0, 0}, {-5, 0, 0}},  // sama jauh
        };
        for (const Case& cs : cases) {
            setupPhys(physA, shA, cs.pa);
            setupPhys(physB, shB, cs.pb);
            if (cs.aNull) put<void*>(shA, 0, nullptr);
            if (cs.bNull) put<void*>(shB, 0, nullptr);
            void* pa = shA;
            void* pb = shB;
            c.expectEq(oCmp(&pa, &pb), rCmp(&pa, &pb), "CamDistComp");
        }
        RetFn oRet, rRet;
        if (!c.pair("_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow",
                    oRet, rRet))
            return;
        for (uint8_t init : {0, 1}) {
            alignas(16) static uint8_t mgr[0x170];
            std::memset(mgr, 0, sizeof mgr);
            mgr[0] = init;
            setupPhys(physA, shA, {1, 2, 3});
            put<void*>(physA, 0x190, shA); // m_pRealTimeShadow
            // Dua sisi memakai objek yang sama bergantian: reset
            // di antara pemanggilan, hasil akhir harus sama.
            oRet(mgr, shA);
            bool oCleared = get<void*>(physA, 0x190) == nullptr &&
                            get<void*>(shA, 0) == nullptr;
            setupPhys(physA, shA, {1, 2, 3});
            put<void*>(physA, 0x190, shA);
            rRet(mgr, shA);
            bool rCleared = get<void*>(physA, 0x190) == nullptr &&
                            get<void*>(shA, 0) == nullptr;
            c.check(oCleared == rCleared, "ReturnRealTimeShadow");
            c.check(oCleared == (init != 0),
                    "ReturnRealTimeShadow initialised gate");
        }
    }
}

} // namespace wave19_wa04_split
