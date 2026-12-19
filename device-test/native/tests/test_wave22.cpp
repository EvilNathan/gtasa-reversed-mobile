// Differential A/B wave 22: RenderWare expansion, sisa kelas-A
// proposals/renderware sesudah wave18 (draft .cpp kelima slice
// sudah terintegrasi; badan case di file ini BARU untuk sisa
// klasifikasi A di .md pendamping).
//
// Accounting at HEAD 81d6fd2 (verified 12,636/18,265; ledger/
// functions-arm64.csv + status-overrides.csv): existing
// native/tests/*.cpp name 14,903 unique symbols in DT_TEST
// lists (gen_includes.py regex, termasuk test_wave23.cpp
// worker paralel). Sisa kelas-A belum ter-cover + belum
// verified dari lima slice RenderWare: 305 simbol. File ini
// mengklaim 301 simbol (46 case), semuanya dipanggil literal
// di body case-nya (dicek statis sesudah assembly), tanpa
// check(true) skeleton:
//
//   core-pipe-driver    90 simbol (19 case)  [93 A sisa - 3 gate]
//   rq-texdb            87 simbol (14 case)  [88 A sisa - 1]
//   pipes-custom        75 simbol ( 5 case)  [47 unik + 28 alias
//                                             C1/C2/D1/D2, kedua
//                                             mangled dipanggil]
//   rwstuff-visibility  43 simbol ( 6 case)
//   skin-hanim-tools     6 simbol ( 2 case)
//
// Dibuang dengan alasan (kelas A di .md, tetapi tidak jujur
// sebagai A/B langsung):
//   StalacTiteAlloc, StalacMiteAlloc, _rxChaseDependencies
//     (core): hanya terjangkau lewat urutan lock/unlock utuh
//     dengan gMemoryLimits statik yang hanya diset selama
//     RxLockedPipeUnlock; unlock sendiri diklaim dan
//     melatihnya tidak langsung, klaim langsung akan jadi
//     gate/skeleton.
//   textureCompare (rq-texdb): staticOffsets adalah statik
//     TU (_ZL13staticOffsets) yang tidak pernah di-assign
//     (folded null) dan tidak bisa di-seed per sisi lewat
//     data symbol; panggil langsung di orig deref null.
//
// Fixture: pola test_rw2.cpp (blok RwGlobals fabrikasi per
// sisi, stub pencatat stdFunc/device, modul dibuka di offset
// tetap) + SideQueue test_wave18.cpp (producer queue palsu
// multiThread=1/useMutex=0, stream dibandingkan sesudah
// masking pointer). Pointer dinormalisasi (null/non-null/
// offset/indeks/kind), alamat mentah tidak pernah
// dibandingkan antar sisi. Statik TU (_ZL) tidak pernah
// diklaim. BELUM TERBUKTI: file ini belum di-build /
// dijalankan di perangkat (tugas worker: tulis saja).
#define _GNU_SOURCE 1
#include "../framework.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <string>
#include <vector>

namespace wave22 {

// ---- ABI adapter layouts (DWARF) ----------------------------------
struct V3 { float x, y, z; };                          // 0x0C
struct Mat {                                           // RwMatrixTag 0x40
    V3 right; uint32_t flags;
    V3 up;    uint32_t pad1;
    V3 at;    uint32_t pad2;
    V3 pos;   uint32_t pad3;
};
struct RwErrorA { int32_t pluginID, errorCode; };      // 0x08
static_assert(sizeof(Mat) == 0x40, "adapter layout");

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

// ---- recording stubs (stdFunc / device dispatch) ------------------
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
int g_sysMode = 0;
int32_t g_sysValue = 0;
int32_t sysStub(int32_t req, void* out, void* in, int32_t numIn) {
    g_log.push_back({100 + req, (intptr_t)out, (intptr_t)in, numIn, 0});
    if (!g_sysMode) return 0;
    if (out) *static_cast<int32_t*>(out) = g_sysValue;
    return 1;
}
int32_t fexistStub(const char* name) {
    return name && std::strstr(name, "exist") ? 1 : 0;
}
// Device rasterCreate stdFunc (eng+0xA0, slot 4).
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
// stdFunc eng+0x160 (RwRasterGetNumLevels dispatch): writes
// g_levels, returns g_stubRet.
int32_t g_levels = 1;
int32_t levelsStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({28, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    if (a) *static_cast<int32_t*>(a) = g_levels;
    return g_stubRet;
}
// stdFunc eng+0xB0/+0xB8/+0xC8 (image<->raster dispatch).
// Slot 9 (ImageFindRasterFormat) must fill the raster stack.
int32_t imageFindStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({9, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    unsigned char* r = static_cast<unsigned char*>(a);
    *reinterpret_cast<int32_t*>(r + 0x18) = 64;  // width
    *reinterpret_cast<int32_t*>(r + 0x1C) = 32;  // height
    *reinterpret_cast<int32_t*>(r + 0x20) = 32;  // depth
    r[0x2C] = 4;                                  // cType
    *reinterpret_cast<uint16_t*>(r + 0x2E) = 5;  // cFormat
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
    unsigned char* eng = nullptr;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        return rev ? c->revFn(m) : c->origFn(m);
    }
    // Data symbol pointer; records a failure when missing.
    template <typename T> T* data(const char* m) const {
        T* p = rev ? c->rev<T*>(m) : c->orig<T*>(m);
        if (!p) c->check(false, m);
        return p;
    }
};
struct Eng { Side o, r; };

enum ModOff {
    kOffError = 0x400, kOffVector = 0x410, kOffMatrix = 0x440,
    kOffStream = 0x470, kOffFrame = 0x480, kOffTexture = 0x490,
    kOffImage = 0x4F0, kOffCamera = 0x730, kOffRaster = 0x740,
    kOffClump = 0x7F0, kOffGeometry = 0x800, kOffMaterial = 0x810,
    kOffMesh = 0x820, kOffLight = 0x860, kOffResources = 0x870,
    kOffWorld = 0x8C0, kOffSector = 0x8E0, kOffColor = 0x8F0,
    kOffPipeGlobals = 0x900, kOffIm3DGlobals = 0xA00,
};
using OpenFn = void* (*)(void*, int32_t, int32_t);
void* openModule(const Side& s, const char* mangled, int off,
                 int size) {
    return s.fn<OpenFn>(mangled)(s.eng, off, size);
}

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
        poke<void*>(s.eng, 0x248, (void*)&std::malloc);
        poke<void*>(s.eng, 0x250, (void*)&std::free);
        poke<void*>(s.eng, 0x258, (void*)&std::realloc);
        poke<void*>(s.eng, 0x260, (void*)&std::calloc);
        poke<void*>(s.eng, 0x268,
                    s.sym("_Z20_rwFreeListAllocRealP10RwFreeList"));
        poke<void*>(s.eng, 0x270,
                    s.sym("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
        poke<float>(s.eng, 0x18, 1.0f);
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
        poke<void*>(s.eng, 0x168, s.eng + 0x168);
        poke<void*>(s.eng, 0x170, s.eng + 0x168);
        poke<int32_t>(s.eng, 0x284, 0x100000);
        *(s.rev ? rEng : oEng) = s.eng;
        using MemOpenFn = int32_t (*)(const void*);
        s.fn<MemOpenFn>("_Z13_rwMemoryOpenPK17RwMemoryFunctions")(
            nullptr);
        openModule(s, "_Z12_rwErrorOpenPvii", kOffError, 8);
        openModule(s, "_Z13_rwVectorOpenPvii", kOffVector, 0x30);
        openModule(s, "_Z13_rwMatrixOpenPvii", kOffMatrix, 0x28);
        s.fn<int32_t (*)()>("_Z13_rwStringOpenv")();
        // sprintf/strcmp slots are libc on both sides after
        // string open; poke anyway so heap growth (sprintf)
        // and MaterialRemapDirtCB (strcmp) are deterministic.
        poke<void*>(s.eng, 0x1D0, (void*)&std::sprintf);
        poke<void*>(s.eng, 0x210, (void*)&std::strcmp);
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

RwErrorA storedError(const Side& s) {
    return at<RwErrorA>(s.eng, kOffError);
}
void clearError(const Side& s) {
    poke<RwErrorA>(s.eng, kOffError, {0, (int32_t)0x80000000});
}

// Scenario output lanes, compared A/B.
struct Out {
    std::vector<int32_t> rets;
    std::vector<uint8_t> bytes;
    std::vector<float> vals;
    std::vector<LogEnt> log;
    void ret(int32_t v) { rets.push_back(v); }
    void retPtr(const void* p) { rets.push_back(p != nullptr); }
    void val(float v) { vals.push_back(v); }
    void mem(const void* p, size_t n) {
        const uint8_t* b = static_cast<const uint8_t*>(p);
        bytes.insert(bytes.end(), b, b + n);
    }
    void err(const Side& s) {
        RwErrorA e = storedError(s);
        rets.push_back(e.pluginID);
        rets.push_back(e.errorCode);
    }
};
void cmpOut(dt::Ctx& c, const Out& a, const Out& b,
            const char* what, int logMask = 0) {
    std::string label = what;
    bool ok = true;
    auto lane = [&](bool laneOk, const char* name,
                    const std::string& detail) {
        if (!laneOk) ok = false;
        label += ' ';
        label += name;
        label += laneOk ? "=ok" : "=" + detail;
    };
    {
        const auto& x = a.rets; const auto& y = b.rets;
        size_t i = 0, n = x.size() < y.size() ? x.size() : y.size();
        while (i < n && x[i] == y[i]) ++i;
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%d rev=%d]",
                      x.size(), y.size(), i,
                      i < x.size() ? x[i] : 0,
                      i < y.size() ? y[i] : 0);
        lane(x == y, "rets", buf);
    }
    {
        const auto& x = a.bytes; const auto& y = b.bytes;
        size_t i = 0, n = x.size() < y.size() ? x.size() : y.size();
        while (i < n && x[i] == y[i]) ++i;
        bool laneOk = x == y;
        if (!laneOk && x.size() == y.size() && !x.empty() &&
            c.memNearFloat(x.data(), y.data(), x.size())) {
            ++c.nearMisses;
            laneOk = true;
        }
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%02x rev=%02x]",
                      x.size(), y.size(), i,
                      i < x.size() ? x[i] : 0,
                      i < y.size() ? y[i] : 0);
        lane(laneOk, "bytes", buf);
    }
    {
        const auto& x = a.vals; const auto& y = b.vals;
        size_t i = 0, n = x.size() < y.size() ? x.size() : y.size();
        while (i < n && dt::Ctx::NearF(x[i], y[i])) ++i;
        bool laneOk = i == n && x.size() == y.size();
        if (laneOk && x != y) ++c.nearMisses;
        char buf[160];
        std::snprintf(buf, sizeof buf,
                      "[sizes %zu/%zu diff @%zu orig=%.9g rev=%.9g]",
                      x.size(), y.size(), i,
                      i < x.size() ? (double)x[i] : 0,
                      i < y.size() ? (double)y[i] : 0);
        lane(laneOk, "vals", buf);
    }
    {
        const auto& x = a.log; const auto& y = b.log;
        bool laneOk = x.size() == y.size();
        size_t i = 0;
        if (laneOk) {
            for (; i < x.size(); ++i) {
                if (x[i].id != y[i].id) laneOk = false;
                if ((logMask & 1) && x[i].a != y[i].a) laneOk = false;
                if ((logMask & 2) && x[i].b != y[i].b) laneOk = false;
                if ((logMask & 4) && x[i].c != y[i].c) laneOk = false;
                if ((logMask & 8) && x[i].d != y[i].d) laneOk = false;
                if (!laneOk) break;
            }
        }
        char buf[160];
        std::snprintf(buf, sizeof buf, "[sizes %zu/%zu diff @%zu]",
                      x.size(), y.size(), i);
        lane(laneOk, "log", buf);
    }
    c.check(ok, label.c_str());
}

// ---- fabricated producer queue, one per side (wave18) -------------
struct Queue {                 // RenderQueue 0x430
    void* commands[50];        // 0x000
    int32_t commandSizes[50];  // 0x190
    const char* commandNames[50]; // 0x258
    uint8_t multiThread;       // 0x3E8
    uint8_t useMutex;          // 0x3E9
    uint8_t pad3EA[6];
    void* commandMutex;        // 0x3F0
    char* queueStart;          // 0x3F8
    char* queueEnd;            // 0x400
    char* renderPointer;       // 0x408
    uint8_t flushQueue, finishQueue; // 0x410, 0x411
    uint8_t pad412[6];
    char* mainPointer;         // 0x418 committed
    char* mainWorkPointer;     // 0x420 producer cursor
    int32_t curQueueingCommand;// 0x428
    uint32_t pad42C;
};
static_assert(sizeof(Queue) == 0x430 &&
              offsetof(Queue, multiThread) == 0x3E8 &&
              offsetof(Queue, mainPointer) == 0x418 &&
              offsetof(Queue, curQueueingCommand) == 0x428);

struct SideQueue {
    Queue q{};
    alignas(16) char buf[0x10000];
    void** globalSlot = nullptr;
    void* saved = nullptr;
    bool install(dt::Ctx& c, bool revSide) {
        globalSlot = revSide ? c.rev<void**>("renderQueue")
                             : c.orig<void**>("renderQueue");
        if (!globalSlot) { c.check(false, "renderQueue"); return false; }
        std::memset(buf, 0xA5, sizeof buf);
        q = Queue{};
        q.multiThread = 1;
        q.useMutex = 0;
        q.queueStart = buf;
        q.queueEnd = buf + sizeof buf;
        q.renderPointer = q.mainPointer = q.mainWorkPointer = buf;
        q.curQueueingCommand = -777;
        saved = *globalSlot;
        *globalSlot = &q;
        return true;
    }
    void uninstall() { if (globalSlot) *globalSlot = saved; }
    // Stream bytes with occurrences of up to 4 pointers zeroed
    // (scan per 4 bytes, like wave18).
    std::vector<uint8_t> stream(const void* m0 = nullptr,
                                const void* m1 = nullptr,
                                const void* m2 = nullptr,
                                const void* m3 = nullptr) const {
        size_t n = (size_t)(q.mainWorkPointer - buf);
        std::vector<uint8_t> s(buf, buf + n);
        const void* masks[4] = {m0, m1, m2, m3};
        for (size_t i = 0; i + 8 <= s.size(); i += 4) {
            void* v;
            std::memcpy(&v, s.data() + i, 8);
            for (const void* m : masks)
                if (m && v == m) std::memset(s.data() + i, 0, 8);
        }
        return s;
    }
    void into(Out& o, const void* m0 = nullptr,
              const void* m1 = nullptr, const void* m2 = nullptr,
              const void* m3 = nullptr) const {
        std::vector<uint8_t> s = stream(m0, m1, m2, m3);
        o.ret((int32_t)s.size());
        o.bytes.insert(o.bytes.end(), s.begin(), s.end());
        o.ret((int32_t)(q.mainPointer - buf));
        o.ret(q.curQueueingCommand);
    }
};

// Save/seed/restore one per-side global of trivial type.
template <typename T>
struct GlobalSeed {
    T* slot = nullptr;
    T saved{};
    bool ok = false;
    GlobalSeed(const Side& s, const char* name, const T& seed) {
        slot = s.data<T>(name);
        if (slot) { saved = *slot; *slot = seed; ok = true; }
    }
    ~GlobalSeed() { if (slot) *slot = saved; }
    T get() const { return slot ? *slot : T{}; }
    void set(const T& v) { if (slot) *slot = v; }
};

// Memory-stream helpers (rw2 pattern).
struct RwMemoryA { uint8_t* start; uint32_t length; uint32_t pad; };
using StreamOpenFn = void* (*)(int32_t, int32_t, const void*);
using StreamCloseFn = int32_t (*)(void*, void*);
void openStreamModule(const Side& s) {
    openModule(s, "_Z19_rwStreamModuleOpenPvii", kOffStream, 8);
}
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

V3 randV3(dt::Ctx& c, float s = 10.0f) {
    return {c.frand(-s, s), c.frand(-s, s), c.frand(-s, s)};
}
Mat randMat(dt::Ctx& c, float s = 2.0f) {
    Mat m;
    m.right = randV3(c, s); m.up = randV3(c, s);
    m.at = randV3(c, s);    m.pos = randV3(c, s);
    m.flags = 0;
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
void outMat(Out& o, const Mat& m) {
    o.mem(&m.right, 12); o.mem(&m.up, 12);
    o.mem(&m.at, 12);    o.mem(&m.pos, 12);
    o.ret((int32_t)m.flags);
}
void fillRand(dt::Ctx& c, uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i) p[i] = (uint8_t)c.irand(0, 255);
}
// Index of ptr in a small fixture table, -1 null, -2 unknown.
int ptrIndex(const void* p, const void* const* table, int n) {
    if (!p) return -1;
    for (int i = 0; i < n; ++i)
        if (table[i] == p) return i;
    return -2;
}

} // namespace wave22

// ================= skin-hanim-tools (6) =============================
namespace wave22_skin {
using namespace wave22;

// RtCharsetDesc 0x1C; _rtgBuffer 0x28 plain symbol:
// initialised0, charSet+0x08, numChars+0x10, vertices+0x18,
// indices+0x20.
DT_TEST(w22skin, w22_skin_charset,
        "_Z16RtCharsetGetDescP8RwRasterP13RtCharsetDesc",
        "_Z16RtCharsetDestroyP8RwRaster",
        "_Z14RtCharsetClosev",
        "_Z13RtCharsetOpenv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        openModule(s, "_Z13_rwRasterOpenPvii", kOffRaster, 0xA8);
        using GetDescFn = void* (*)(void*, void*);
        using DestroyFn = void (*)(void*);
        using CloseFn = void (*)();
        using OpenFn2 = int32_t (*)();
        auto getDesc = s.fn<GetDescFn>(
            "_Z16RtCharsetGetDescP8RwRasterP13RtCharsetDesc");
        auto destroy = s.fn<DestroyFn>("_Z16RtCharsetDestroyP8RwRaster");
        auto close = s.fn<CloseFn>("_Z14RtCharsetClosev");
        auto open = s.fn<OpenFn2>("_Z13RtCharsetOpenv");
        unsigned char* buf = s.data<unsigned char>("_rtgBuffer");
        if (!buf) return o;
        // GetDesc: null paths set the stored error, success
        // fills the fixed desc and returns the charset.
        alignas(8) unsigned char rasterSentinel[0x48] = {};
        int32_t desc[7];
        for (int i = 0; i < 7; ++i) desc[i] = -55 - i;
        clearError(s);
        o.retPtr(getDesc(nullptr, desc));
        o.err(s);
        clearError(s);
        o.retPtr(getDesc(rasterSentinel, nullptr));
        o.err(s);
        clearError(s);
        void* got = getDesc(rasterSentinel, desc);
        o.ret(got == rasterSentinel);
        o.mem(desc, sizeof desc);
        o.err(s);
        // Open: allocates vertices/indices via engine malloc.
        // Seed stale fields first; open must reset them.
        poke<void*>(buf, 0x08, rasterSentinel);
        poke<uint32_t>(buf, 0x10, 777);
        poke<int32_t>(buf, 0, 0);
        o.ret(open());
        o.ret(at<int32_t>(buf, 0));
        o.retPtr(at<void*>(buf, 0x08));
        o.ret((int32_t)at<uint32_t>(buf, 0x10));
        o.retPtr(at<void*>(buf, 0x18));
        o.retPtr(at<void*>(buf, 0x20));
        // Close: frees + nulls vertices/indices, initialised=0,
        // charSet/numChars left stale (quirk). Re-seed stale
        // values so the quirk is observable identically.
        poke<void*>(buf, 0x08, rasterSentinel);
        poke<uint32_t>(buf, 0x10, 4242);
        close();
        o.ret(at<int32_t>(buf, 0));
        o.ret(at<void*>(buf, 0x08) == rasterSentinel);
        o.ret((int32_t)at<uint32_t>(buf, 0x10));
        o.retPtr(at<void*>(buf, 0x18));
        o.retPtr(at<void*>(buf, 0x20));
        // Destroy: null -> error. Real raster (rasterCreateStub
        // stdFunc) destroyed through RtCharsetDestroy; seed
        // _rtgBuffer non-matching so no flush happens.
        clearError(s);
        destroy(nullptr);
        o.err(s);
        poke<int32_t>(buf, 0, 1);
        poke<void*>(buf, 0x08, nullptr);
        using RasterCreateFn = void* (*)(int32_t, int32_t, int32_t,
                                         int32_t);
        void* raster = s.fn<RasterCreateFn>("_Z14RwRasterCreateiiii")(
            128, 128, 0, 4);
        o.retPtr(raster);
        g_log.clear();
        clearError(s);
        destroy(raster);
        o.err(s);
        o.log = g_log;
        poke<int32_t>(buf, 0, 0);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_skin_charset");
}

// RtSlerp 0x30: matRefMask0, startMat+0x08, endMat+0x10;
// axis/angle/useLerp uninitialised, never compared.
DT_TEST(w22skin, w22_skin_slerp,
        "_Z13RtSlerpCreatei",
        "_Z14RtSlerpDestroyP7RtSlerp") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using CreateFn = void* (*)(int32_t);
        using DestroyFn = void (*)(void*);
        auto create = s.fn<CreateFn>("_Z13RtSlerpCreatei");
        auto destroy = s.fn<DestroyFn>("_Z14RtSlerpDestroyP7RtSlerp");
        const int32_t masks[] = {0, 1, 2, 3, 4, 7, -1, 0x100};
        for (int32_t mask : masks) {
            clearError(s);
            void* sp = create(mask);
            o.retPtr(sp);
            o.err(s);
            if (!sp) continue;
            o.ret(at<int32_t>(sp, 0));
            void* start = at<void*>(sp, 0x08);
            void* end = at<void*>(sp, 0x10);
            o.retPtr(start);
            o.retPtr(end);
            if (start) outMat(o, at<Mat>(start, 0));
            if (end) outMat(o, at<Mat>(end, 0));
            destroy(sp);
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_skin_slerp");
}

} // namespace wave22_skin

// ================= core-pipe-driver: driver (37) ====================
namespace wave22_core {
using namespace wave22;

// Raster layout 0x48: parent0, cpPixels8, palette0x10,
// width0x18, height0x1C, depth0x20, stride0x24, cType0x2C,
// cFlags0x2D, cFormat0x2E (uint16), originalW/H 0x30/0x34.
// Image 0x28: flags0, width4, height8, depth0xC, stride0x10,
// cpPixels0x18, palette0x20.
void outRaster(Out& o, const unsigned char* r) {
    o.ret(at<int32_t>(r, 0x18));
    o.ret(at<int32_t>(r, 0x1C));
    o.ret(at<int32_t>(r, 0x20));
    o.ret(at<int32_t>(r, 0x24));
    o.ret(r[0x2C]);
    o.ret(r[0x2D]);
    o.ret(at<uint16_t>(r, 0x2E));
    o.ret(at<int32_t>(r, 0x30));
    o.ret(at<int32_t>(r, 0x34));
}

DT_TEST(w22core, w22_core_raster_format,
        "_Z24_rwOpenGLGetRasterFormatPvS_i",
        "_Z30_rwOpenGLImageFindRasterFormatPvS_i") {
    Eng e;
    if (!openEngine(c, e)) return;
    // Inputs generated once, replayed on both sides.
    std::vector<int32_t> numIns;
    for (int32_t type = 0; type <= 8; ++type)
        for (int32_t fmt : {0, 0x100, 0x200, 0x400, 0x500, 0x600,
                            0x700, 0xF00, 0x1000, 0x5000, 0x9000})
            for (int32_t extra : {0, 0x8, 0x40, 0xF8})
                numIns.push_back(type | fmt | extra);
    for (int i = 0; i < 200; ++i)
        numIns.push_back(c.irand(0, 0xFFFF));
    struct ImgCase { int32_t w, h, depth, stride, type; bool alpha; };
    std::vector<ImgCase> imgCases;
    for (int32_t type : {0, 1, 2, 3, 4, 5, 6})
        for (auto wh : {std::pair<int32_t, int32_t>{64, 32},
                        {100, 50}, {2048, 2048}, {4096, 16},
                        {1, 1}, {3, 5}})
            imgCases.push_back({wh.first, wh.second, 32,
                                wh.first * 4, type, false});
    imgCases.push_back({64, 64, 32, 256, 4, true});
    imgCases.push_back({16, 16, 8, 16, 4, true});
    imgCases.push_back({16, 16, 4, 8, 4, true});
    imgCases.push_back({16, 16, 8, 16, 4, false});
    auto run = [&](const Side& s) {
        Out o;
        using GetFmtFn = int32_t (*)(void*, void*, int32_t);
        auto getFmt = s.fn<GetFmtFn>("_Z24_rwOpenGLGetRasterFormatPvS_i");
        auto imgFmt = s.fn<GetFmtFn>(
            "_Z30_rwOpenGLImageFindRasterFormatPvS_i");
        for (int32_t numIn : numIns) {
            alignas(8) unsigned char raster[0x48];
            std::memset(raster, 0x5A, sizeof raster);
            poke<int32_t>(raster, 0x20, -99); // depth sentinel
            clearError(s);
            o.ret(getFmt(nullptr, raster, numIn));
            outRaster(o, raster);
            o.err(s);
        }
        for (const ImgCase& ic : imgCases) {
            alignas(8) unsigned char raster[0x48];
            std::memset(raster, 0x5A, sizeof raster);
            alignas(8) unsigned char image[0x28] = {};
            poke<int32_t>(image, 4, ic.w);
            poke<int32_t>(image, 8, ic.h);
            poke<int32_t>(image, 0xC, ic.depth);
            poke<int32_t>(image, 0x10, ic.stride);
            std::vector<uint8_t> pixels(
                (size_t)ic.stride * ic.h + 64, 0xFF);
            std::vector<uint8_t> palette(256 * 4, 0xFF);
            if (ic.alpha) {
                if (ic.depth == 32)
                    pixels[3] = 0; // one transparent pixel
                else
                    palette[3] = 0; // palette entry 0 alpha
                if (ic.depth != 32)
                    std::memset(pixels.data(), 0, pixels.size());
            }
            poke<void*>(image, 0x18, pixels.data());
            poke<void*>(image, 0x20, palette.data());
            clearError(s);
            o.ret(imgFmt(raster, image, ic.type));
            outRaster(o, raster);
            o.err(s);
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_raster_format");
}

DT_TEST(w22core, w22_core_im2d_device,
        "_Z17_rwOpenGLIm2DOpenP8RwDevice",
        "_Z27_rwOpenGLIm2DSetSubmitFuncsv",
        "_Z18_rwDeviceGetHandlev") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using OpenFn2 = int32_t (*)(void*);
        using VoidFn = void (*)();
        using HandleFn = void* (*)();
        auto im2dOpen = s.fn<OpenFn2>("_Z17_rwOpenGLIm2DOpenP8RwDevice");
        auto setSubmit = s.fn<VoidFn>("_Z27_rwOpenGLIm2DSetSubmitFuncsv");
        auto getHandle = s.fn<HandleFn>("_Z18_rwDeviceGetHandlev");
        // RwDevice 0x68: gamma0, fpSystem+0x08, zNear+0x10,
        // zFar+0x14, renderStateSet/Get +0x18/+0x20,
        // Im2D line/triangle/primitive/indexed +0x28..+0x40.
        alignas(8) unsigned char device[0x68];
        std::memset(device, 0x5A, sizeof device);
        o.ret(im2dOpen(device));
        void* line = at<void*>(device, 0x28);
        void* tri = at<void*>(device, 0x30);
        void* prim = at<void*>(device, 0x38);
        void* idx = at<void*>(device, 0x40);
        o.retPtr(line); o.retPtr(tri); o.retPtr(prim); o.retPtr(idx);
        o.ret(line != tri && prim != idx);
        // SetSubmitFuncs rewrites primitive/indexed of the
        // GlobalDevice installed by Open (same device here).
        setSubmit();
        o.ret(at<void*>(device, 0x28) == line);
        o.ret(at<void*>(device, 0x30) == tri);
        o.ret(at<void*>(device, 0x38) == prim);
        o.ret(at<void*>(device, 0x40) == idx);
        o.retPtr(at<void*>(device, 0x38));
        o.retPtr(at<void*>(device, 0x40));
        // Second Open on a fresh device: same fn pointers.
        alignas(8) unsigned char device2[0x68];
        std::memset(device2, 0, sizeof device2);
        o.ret(im2dOpen(device2));
        o.ret(at<void*>(device2, 0x28) == line);
        o.ret(at<void*>(device2, 0x38) == prim);
        // Static device handle: non-null, defined fields only
        // (gammaCorrection=1, zBufferFar=1 at +0x14).
        void* handle = getHandle();
        o.retPtr(handle);
        o.ret(handle == getHandle());
        if (handle) {
            o.val(at<float>(handle, 0));
            o.val(at<float>(handle, 0x14));
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_im2d_device");
}

DT_TEST(w22core, w22_core_native_tex,
        "_Z29_rwOpenGLNativeTextureGetSizePvS_i",
        "_Z20_rwSetES2TextureType12RwPlatformID",
        "_Z20_rwGetES2TextureTypev") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using GetSizeFn = int32_t (*)(void*, void*, int32_t);
        using SetTypeFn = void (*)(int32_t);
        using GetTypeFn = int32_t (*)();
        auto getSize = s.fn<GetSizeFn>(
            "_Z29_rwOpenGLNativeTextureGetSizePvS_i");
        auto setType = s.fn<SetTypeFn>("_Z20_rwSetES2TextureType12RwPlatformID");
        auto getType = s.fn<GetTypeFn>("_Z20_rwGetES2TextureTypev");
        // Texture: raster at +0. Raster stride+0x24,
        // height+0x1C, cFormat+0x2E (0x80 = mip levels via
        // stdFunc eng+0x160).
        poke<void*>(s.eng, 0x160, (void*)&levelsStub);
        alignas(8) unsigned char texture[0x68] = {};
        alignas(8) unsigned char raster[0x48] = {};
        int32_t size = -1;
        poke<void*>(texture, 0, nullptr);
        o.ret(getSize(&size, texture, 0));
        o.ret(size);
        poke<void*>(texture, 0, raster);
        poke<int32_t>(raster, 0x24, 256);
        poke<int32_t>(raster, 0x1C, 64);
        poke<uint16_t>(raster, 0x2E, 0x05); // no mip bit: 1 level
        size = -1;
        o.ret(getSize(&size, texture, 123));
        o.ret(size);
        poke<uint16_t>(raster, 0x2E, 0x85); // mip bit set
        for (int32_t levels : {0, 1, 2, 5, 12}) {
            g_levels = levels;
            g_stubRet = 1;
            size = -1;
            o.ret(getSize(&size, texture, 0));
            o.ret(size);
        }
        g_levels = 7;
        g_stubRet = 0; // GetNumLevels fails -> -1
        size = -1;
        o.ret(getSize(&size, texture, 0));
        o.ret(size);
        g_stubRet = 1;
        // ES2 texture type globals (plain symbols). Argument
        // is ignored; ClearAfterSwap survives only for PVR(11).
        GlobalSeed<int32_t> typeSeed(s, "es2TextureType", 13);
        GlobalSeed<int32_t> uncSeed(s, "UncompressedRead", 1);
        GlobalSeed<int32_t> clrSeed(s, "ClearAfterSwap", 1);
        o.ret(getType());
        for (int32_t arg : {0, 11, 13, 99}) {
            typeSeed.set(13);
            uncSeed.set(1);
            clrSeed.set(1);
            setType(arg);
            o.ret(getType());
            o.ret(uncSeed.get());
            o.ret(clrSeed.get());
            typeSeed.set(11); // rwID_ES2_PVR
            uncSeed.set(1);
            clrSeed.set(1);
            setType(arg);
            o.ret(getType());
            o.ret(uncSeed.get());
            o.ret(clrSeed.get());
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_native_tex");
}

DT_TEST(w22core, w22_core_render_state,
        "_Z16rwIsDepthWriteOnv",
        "_Z16rwIsAlphaBlendOnv",
        "_Z29_rwOpenGLSetActiveTextureUnith",
        "_Z29_rwOpenGLGetActiveTextureUnitv",
        "_Z23RwOpenGLGetStencilClearv",
        "_Z25_rwOpenGLSetRasterContextPvS_i") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using BoolFn = int32_t (*)();
        using SetUnitFn = void (*)(uint8_t);
        using GetStencilFn = uint32_t (*)();
        auto isDepth = s.fn<BoolFn>("_Z16rwIsDepthWriteOnv");
        auto isAlpha = s.fn<BoolFn>("_Z16rwIsAlphaBlendOnv");
        auto setUnit = s.fn<SetUnitFn>(
            "_Z29_rwOpenGLSetActiveTextureUnith");
        auto getUnit = s.fn<BoolFn>(
            "_Z29_rwOpenGLGetActiveTextureUnitv");
        auto getStencil = s.fn<GetStencilFn>(
            "_Z23RwOpenGLGetStencilClearv");
        // Initial cache values (TU-static RenderState, read
        // through the getters only).
        o.ret(isDepth());
        o.ret(isAlpha());
        o.ret(getUnit());
        o.ret((int32_t)getStencil());
        // SetActiveTextureUnit ignores its argument: unit=0.
        for (int32_t arg : {0, 1, 3, 255}) {
            setUnit((uint8_t)arg);
            o.ret(getUnit());
        }
        // Depth-write toggled through the (unclaimed) render
        // state setter with a fake producer queue installed:
        // ZWRITEENABLE=8 enqueues only.
        SideQueue sq;
        if (sq.install(c, s.rev)) {
            using SetStateFn = int32_t (*)(int32_t, void*);
            auto setState = s.fn<SetStateFn>(
                "_Z23_rwOpenGLSetRenderState13RwRenderStatePv");
            for (int32_t v : {0, 1, 0, 1}) {
                setState(8, (void*)(intptr_t)v);
                o.ret(isDepth());
            }
            o.ret(isAlpha());
            sq.uninstall();
        }
        // Stencil clear value through its (unclaimed) setter;
        // enqueue-only emu path, fake queue installed.
        SideQueue sq2;
        if (sq2.install(c, s.rev)) {
            using SetStencilFn = void (*)(uint32_t);
            auto setStencil = s.fn<SetStencilFn>(
                "_Z23RwOpenGLSetStencilClearj");
            for (uint32_t v : {0u, 1u, 0xFFu, 0x12345678u}) {
                setStencil(v);
                o.ret((int32_t)getStencil());
            }
            sq2.uninstall();
        }
        // SetRasterContext: CurrRasterTarget = in; return 1.
        using SetCtxFn = int32_t (*)(void*, void*, int32_t);
        auto setCtx = s.fn<SetCtxFn>("_Z25_rwOpenGLSetRasterContextPvS_i");
        // CurrRasterTarget is TU-static both sides (batch37):
        // orig _ZL16CurrRasterTarget at 0x8901B8 (not dynsym,
        // not a ledger row) via TheCamera anchor 0xBBA8D0;
        // rev anon-namespace copy in BaSpriteGl.cpp, the one
        // rev SetRasterContext stores to (libdtrev disasm
        // 0xd7671c -> 0x3d8e9e8). Plain data() resolved on
        // neither side (firstFail CurrRasterTarget x2).
        void** curr = nullptr;
        if (s.rev) {
            curr = c.revNamed<void**>(
                "rev__ZN12_GLOBAL__N_116CurrRasterTargetE");
        } else if (unsigned char* anchor =
                       c.orig<unsigned char*>("TheCamera")) {
            curr = reinterpret_cast<void**>(anchor - 0xBBA8D0 +
                                            0x8901B8);
        }
        if (!curr) c.check(false, "CurrRasterTarget slot");
        if (curr) {
            void* saved = *curr;
            alignas(8) unsigned char rasterA[0x48] = {};
            alignas(8) unsigned char rasterB[0x48] = {};
            o.ret(setCtx(nullptr, rasterA, 0));
            o.ret(*curr == rasterA);
            o.ret(setCtx(nullptr, rasterB, 7));
            o.ret(*curr == rasterB);
            o.ret(setCtx(nullptr, nullptr, 0));
            o.retPtr(*curr);
            *curr = saved;
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_render_state");
}

DT_TEST(w22core, w22_core_standards_matrix,
        "_Z21_rwOpenGLSetStandardsPPFiPvS_iEi",
        "_Z25_rwOpenGLMatrixToRwMatrixPv") {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<float> gl(16);
    for (auto& v : gl) v = c.frand(-5, 5);
    auto run = [&](const Side& s) {
        Out o;
        using SetStdFn = void (*)(void**, int32_t);
        auto setStd = s.fn<SetStdFn>(
            "_Z21_rwOpenGLSetStandardsPPFiPvS_iEi");
        // Standard slot -> expected target mangled (table
        // TERAMATI BaStdOGl.cpp); slots 0 and 22 stay null.
        static const char* kTargets[29] = {
            nullptr,
            "_Z26_rwOpenGLCameraBeginUpdatePvS_i",
            "_Z19_rwOpenGLRGBToPixelPvS_i",
            "_Z19_rwOpenGLPixelToRGBPvS_i",
            "_Z21_rwOpenGLRasterCreatePvS_i",
            "_Z22_rwOpenGLRasterDestroyPvS_i",
            "_Z23_rwOpenGLImageSetRasterPvS_i",
            "_Z23_rwOpenGLRasterSetImagePvS_i",
            "_Z25_rwOpenGLTextureSetRasterPvS_i",
            "_Z30_rwOpenGLImageFindRasterFormatPvS_i",
            "_Z24_rwOpenGLCameraEndUpdatePvS_i",
            "_Z25_rwOpenGLSetRasterContextPvS_i",
            "_Z24_rwOpenGLRasterSubRasterPvS_i",
            "_Z20_rwOpenGLRasterClearPvS_i",
            "_Z24_rwOpenGLRasterClearRectPvS_i",
            "_Z19_rwOpenGLRasterLockPvS_i",
            "_Z21_rwOpenGLRasterUnlockPvS_i",
            "_Z21_rwOpenGLRasterRenderPvS_i",
            "_Z27_rwOpenGLRasterRenderScaledPvS_i",
            "_Z25_rwOpenGLRasterRenderFastPvS_i",
            "_Z25_rwOpenGLRasterShowRasterPvS_i",
            "_Z20_rwOpenGLCameraClearPvS_i",
            nullptr,
            "_Z26_rwOpenGLRasterLockPalettePvS_i",
            "_Z28_rwOpenGLRasterUnlockPalettePvS_i",
            "_Z29_rwOpenGLNativeTextureGetSizePvS_i",
            "_Z26_rwOpenGLNativeTextureReadPvS_i",
            "_Z27_rwOpenGLNativeTextureWritePvS_i",
            "_Z27_rwOpenGLRasterGetMipLevelsPvS_i",
        };
        for (int32_t num : {0, 1, 5, 22, 29, 40}) {
            void* slots[40];
            for (auto& p : slots) p = (void*)(intptr_t)0x5A5A;
            setStd(slots, num);
            for (int32_t i = 0; i < 40; ++i) {
                if (i >= num) {
                    o.ret(slots[i] == (void*)(intptr_t)0x5A5A);
                } else if (i < 29 && kTargets[i]) {
                    o.ret(slots[i] == s.sym(kTargets[i]));
                } else {
                    // Null-standard: non-null, and the same
                    // function in every null slot.
                    o.retPtr(slots[i]);
                    if (num > 0) o.ret(slots[i] == slots[0]);
                }
            }
        }
        // MatrixToRwMatrix: RwMatrixCreate + copy of the
        // right/up/at/pos lanes, flags/pads zeroed.
        using MatFn = void* (*)(void*);
        auto matFn = s.fn<MatFn>("_Z25_rwOpenGLMatrixToRwMatrixPv");
        float glCopy[16];
        std::memcpy(glCopy, gl.data(), sizeof glCopy);
        void* m = matFn(glCopy);
        o.retPtr(m);
        if (m) {
            outMat(o, at<Mat>(m, 0));
            o.ret((int32_t)at<uint32_t>(m, 0x1C));
            o.ret((int32_t)at<uint32_t>(m, 0x2C));
            o.ret((int32_t)at<uint32_t>(m, 0x3C));
            using DestroyFn = void (*)(void*);
            s.fn<DestroyFn>("_Z15RwMatrixDestroyP11RwMatrixTag")(m);
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_standards_matrix");
}

DT_TEST(w22core, w22_core_d3d8_xbox,
        "_Z30_rwD3D8FindCorrectRasterFormat12RwRasterTypei",
        "_Z17_rwD3D8PixelToRGBPvS_i",
        "_Z17CreateTextureData12RwPlatformIDP8RwRaster",
        "_Z10GetMipSizePK8RwRasterihjj",
        "_Z23CreateUncompressedImagePhhjjh") {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<uint32_t> pixels(256);
    for (auto& p : pixels) p = (uint32_t)c.irand(0, INT32_MAX);
    std::vector<uint8_t> dxt(16 * 64);
    fillRand(c, dxt.data(), dxt.size());
    auto run = [&](const Side& s) {
        Out o;
        using FindFn = int32_t (*)(int32_t, int32_t);
        using PixFn = int32_t (*)(void*, void*, int32_t);
        auto find = s.fn<FindFn>(
            "_Z30_rwD3D8FindCorrectRasterFormat12RwRasterTypei");
        auto pix = s.fn<PixFn>("_Z17_rwD3D8PixelToRGBPvS_i");
        for (int32_t type = -1; type <= 8; ++type)
            for (int32_t flags : {0, 0x100, 0x400, 0x500, 0x600,
                                  0xF00, 0x2000, 0x2400, 0x2600,
                                  0x4000, 0xDA00, 0xFFFF, 0x12345}) {
                clearError(s);
                o.ret(find(type, flags));
                o.err(s);
            }
        for (int32_t fmt = -1; fmt <= 12; ++fmt)
            for (int32_t pal : {0, 0x2000})
                for (size_t i = 0; i < pixels.size(); i += 17) {
                    uint32_t in = pixels[i];
                    uint8_t rgba[4] = {0x5A, 0x5A, 0x5A, 0x5A};
                    clearError(s);
                    o.ret(pix(rgba, &in, (fmt << 8) | pal));
                    o.mem(rgba, 4);
                    o.err(s);
                }
        // CreateTextureData: 0x18 struct by value (sret),
        // all zero in both implementations.
        using CtdFn = void (*)(void*, int32_t, void*);
        auto ctd = s.fn<CtdFn>("_Z17CreateTextureData12RwPlatformIDP8RwRaster");
        alignas(8) unsigned char raster[0x48] = {};
        for (int32_t platform : {0, 1, 11, 13, 99}) {
            alignas(8) unsigned char out[0x18];
            std::memset(out, 0x5A, sizeof out);
            ctd(out, platform, raster);
            o.mem(out, sizeof out);
            std::memset(out, 0x5A, sizeof out);
            ctd(out, platform, nullptr);
            o.mem(out, sizeof out);
        }
        // GetMipSize(raster, format, dxt, w, h).
        using MipFn = uint32_t (*)(const void*, int32_t, uint8_t,
                                   uint32_t, uint32_t);
        auto mip = s.fn<MipFn>("_Z10GetMipSizePK8RwRasterihjj");
        poke<int32_t>(raster, 0x24, 100); // stride
        for (int32_t dxtv : {0, 1, 2, 3, 5})
            for (auto wh : {std::pair<uint32_t, uint32_t>{0, 0},
                            {1, 1}, {4, 4}, {8, 16}, {100, 50},
                            {3, 7}})
                o.ret((int32_t)mip(raster, 0, (uint8_t)dxtv,
                                   wh.first, wh.second));
        // CreateUncompressedImage(data, dxt, w, h, hasAlpha):
        // malloc'd w*h*4, compare contents, free both.
        using CuiFn = void* (*)(uint8_t*, uint8_t, uint32_t,
                                uint32_t, uint8_t);
        auto cui = s.fn<CuiFn>("_Z23CreateUncompressedImagePhhjjh");
        for (int32_t dxtv : {0, 1, 2, 3, 5, 7})
            for (auto wh : {std::pair<uint32_t, uint32_t>{4, 4},
                            {8, 8}, {16, 4}, {5, 7}, {1, 1},
                            {64, 64}})
                for (int32_t alpha : {0, 1}) {
                    std::vector<uint8_t> src = dxt;
                    void* img = cui(src.data(), (uint8_t)dxtv,
                                    wh.first, wh.second,
                                    (uint8_t)alpha);
                    o.retPtr(img);
                    if (img) {
                        o.mem(img, (size_t)wh.first * wh.second * 4);
                        std::free(img);
                    }
                }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_d3d8_xbox");
}

DT_TEST(w22core, w22_core_image_dispatch,
        "_Z20RwImageSetFromRasterP7RwImageP8RwRaster",
        "_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
        "_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        // Dispatch slots: +0xB0 imageSetFromRaster (slot 6),
        // +0xB8 rasterSetFromImage (slot 7), +0xC8
        // imageFindRasterFormat (slot 9, fills raster stack).
        poke<void*>(s.eng, 0xC8, (void*)&imageFindStub);
        using ImgRasterFn = void* (*)(void*, void*);
        using FindFn = void* (*)(void*, int32_t, int32_t*, int32_t*,
                                 int32_t*, int32_t*);
        auto imgFromRaster = s.fn<ImgRasterFn>(
            "_Z20RwImageSetFromRasterP7RwImageP8RwRaster");
        auto rasterFromImg = s.fn<ImgRasterFn>(
            "_Z20RwRasterSetFromImageP8RwRasterP7RwImage");
        auto findFmt = s.fn<FindFn>(
            "_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_");
        alignas(8) unsigned char image[0x28] = {};
        alignas(8) unsigned char raster[0x48] = {};
        for (int32_t stubRet : {1, 0}) {
            g_stubRet = stubRet;
            o.ret(imgFromRaster(image, raster) == image);
            o.retPtr(imgFromRaster(nullptr, raster));
            o.ret(rasterFromImg(raster, image) == raster);
            o.retPtr(rasterFromImg(nullptr, image));
            int32_t flags = -1, w = -1, h = -1, depth = -1;
            o.ret(findFmt(image, 4, &flags, &w, &h, &depth) == image);
            o.ret(flags); o.ret(w); o.ret(h); o.ret(depth);
            flags = w = h = depth = -2;
            o.retPtr(findFmt(nullptr, 0, &flags, &w, &h, &depth));
            o.ret(flags); o.ret(w); o.ret(h); o.ret(depth);
        }
        g_stubRet = 1;
        o.log = g_log;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_image_dispatch");
}

DT_TEST(w22core, w22_core_resample,
        "_Z15RwImageResampleP7RwImagePKS_",
        "_Z21RwImageCreateResamplePK7RwImageii") {
    Eng e;
    if (!openEngine(c, e)) return;
    struct Case { int32_t sw, sh, dw, dh, depth; };
    std::vector<Case> cases = {
        {16, 16, 8, 8, 32}, {8, 8, 16, 16, 32},
        {13, 7, 29, 3, 32}, {1, 1, 4, 4, 32},
        {32, 4, 4, 32, 32}, {16, 16, 16, 16, 32},
        {16, 16, 8, 8, 8},  {16, 16, 24, 24, 4},
    };
    std::vector<uint8_t> srcPixels(64 * 64 * 4 + 256);
    fillRand(c, srcPixels.data(), srcPixels.size());
    auto run = [&](const Side& s) {
        Out o;
        openModule(s, "_Z12_rwImageOpenPvii", kOffImage, 0x238);
        using ResampleFn = void* (*)(void*, const void*);
        using CreateFn = void* (*)(const void*, int32_t, int32_t);
        auto resample = s.fn<ResampleFn>("_Z15RwImageResampleP7RwImagePKS_");
        auto createResample = s.fn<CreateFn>(
            "_Z21RwImageCreateResamplePK7RwImageii");
        for (const Case& cs : cases) {
            // Fabricated src/dst images (depth 32 direct path).
            // Guard rows/cols: edge sampling reads past the
            // nominal end.
            int32_t sStride = cs.sw * 4 + 16;
            int32_t dStride = cs.dw * 4 + 16;
            std::vector<uint8_t> sPix((size_t)sStride * (cs.sh + 2));
            std::vector<uint8_t> dPix((size_t)dStride * (cs.dh + 2),
                                      0x5A);
            for (int32_t y = 0; y < cs.sh; ++y)
                std::memcpy(sPix.data() + (size_t)y * sStride,
                            srcPixels.data() + (size_t)y * cs.sw * 4,
                            (size_t)cs.sw * 4);
            alignas(8) unsigned char src[0x28] = {};
            alignas(8) unsigned char dst[0x28] = {};
            poke<int32_t>(src, 0, 3); // flags
            poke<int32_t>(src, 4, cs.sw);
            poke<int32_t>(src, 8, cs.sh);
            poke<int32_t>(src, 0xC, 32);
            poke<int32_t>(src, 0x10, sStride);
            poke<void*>(src, 0x18, sPix.data());
            poke<int32_t>(dst, 0, 0);
            poke<int32_t>(dst, 4, cs.dw);
            poke<int32_t>(dst, 8, cs.dh);
            poke<int32_t>(dst, 0xC, 32);
            poke<int32_t>(dst, 0x10, dStride);
            poke<void*>(dst, 0x18, dPix.data());
            o.ret(resample(dst, src) == dst);
            o.ret(at<int32_t>(dst, 0)); // flags |= src&2
            for (int32_t y = 0; y < cs.dh; ++y)
                o.mem(dPix.data() + (size_t)y * dStride,
                      (size_t)cs.dw * 4);
            // CreateResample through the real image module.
            alignas(8) unsigned char src2[0x28] = {};
            int32_t stride2 = cs.sw * (cs.depth / 8) + 8;
            std::vector<uint8_t> pix2((size_t)stride2 * (cs.sh + 2));
            std::vector<uint8_t> palette(256 * 4);
            for (size_t i = 0; i < pix2.size(); ++i)
                pix2[i] = srcPixels[i % srcPixels.size()];
            for (size_t i = 0; i < palette.size(); ++i)
                palette[i] = srcPixels[(i * 7) % srcPixels.size()];
            poke<int32_t>(src2, 4, cs.sw);
            poke<int32_t>(src2, 8, cs.sh);
            poke<int32_t>(src2, 0xC, cs.depth);
            poke<int32_t>(src2, 0x10, stride2);
            poke<void*>(src2, 0x18, pix2.data());
            poke<void*>(src2, 0x20, palette.data());
            void* made = createResample(src2, cs.dw, cs.dh);
            o.retPtr(made);
            if (made) {
                o.ret(at<int32_t>(made, 4));
                o.ret(at<int32_t>(made, 8));
                o.ret(at<int32_t>(made, 0xC));
                int32_t mStride = at<int32_t>(made, 0x10);
                o.ret(mStride);
                uint8_t* mPix = at<uint8_t*>(made, 0x18);
                o.retPtr(mPix);
                if (mPix)
                    for (int32_t y = 0; y < cs.dh; ++y)
                        o.mem(mPix + (size_t)y * mStride,
                              (size_t)cs.dw * 4);
                using DestroyFn = void (*)(void*);
                s.fn<DestroyFn>("_Z14RwImageDestroyP7RwImage")(made);
            }
        }
        // dst height < 1: early return, flags still merged.
        alignas(8) unsigned char src[0x28] = {};
        alignas(8) unsigned char dst[0x28] = {};
        poke<int32_t>(src, 0, 2);
        poke<int32_t>(dst, 8, 0);
        o.ret(resample(dst, src) == dst);
        o.ret(at<int32_t>(dst, 0));
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_resample");
}

DT_TEST(w22core, w22_core_im3d,
        "_Z26RwIm3DGetTransformPipelinev",
        "_Z23RwIm3DGetRenderPipeline15RwPrimitiveType",
        "_Z26RwIm3DSetTransformPipelineP10RxPipeline",
        "_Z23RwIm3DSetRenderPipelineP10RxPipeline15RwPrimitiveType",
        "_Z14_rwIm3DGetPoolv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        // rwImmediGlobals 0xE8 at eng+kOffIm3DGlobals:
        // transform+0, render[6]+8, platformTransform+0x38,
        // platformRender[6]+0x40, curPool+0x70.
        int32_t* module = s.data<int32_t>("_rwIm3DModule");
        if (!module) return o;
        int32_t savedOff = module[0];
        module[0] = kOffIm3DGlobals;
        unsigned char* g = s.eng + kOffIm3DGlobals;
        std::memset(g, 0, 0xE8);
        alignas(8) unsigned char pipes[8][0x48] = {};
        alignas(8) unsigned char platform[8][0x48] = {};
        poke<void*>(g, 0, platform[0]);
        for (int i = 0; i < 6; ++i) {
            poke<void*>(g, 8 + 8 * i, platform[1 + i]);
            poke<void*>(g, 0x40 + 8 * i, platform[1 + i]);
        }
        poke<void*>(g, 0x38, platform[0]);
        using GetTFn = void* (*)();
        using GetRFn = void* (*)(int32_t);
        using SetTFn = void* (*)(void*);
        using SetRFn = void* (*)(void*, int32_t);
        auto getT = s.fn<GetTFn>("_Z26RwIm3DGetTransformPipelinev");
        auto getR = s.fn<GetRFn>("_Z23RwIm3DGetRenderPipeline15RwPrimitiveType");
        auto setT = s.fn<SetTFn>("_Z26RwIm3DSetTransformPipelineP10RxPipeline");
        auto setR = s.fn<SetRFn>(
            "_Z23RwIm3DSetRenderPipelineP10RxPipeline15RwPrimitiveType");
        auto getPool = s.fn<GetTFn>("_Z14_rwIm3DGetPoolv");
        const void* table[16];
        for (int i = 0; i < 8; ++i) table[i] = pipes[i];
        for (int i = 0; i < 8; ++i) table[8 + i] = platform[i];
        o.ret(ptrIndex(getT(), table, 16));
        for (int32_t prim = -1; prim <= 8; ++prim) {
            clearError(s);
            o.ret(ptrIndex(getR(prim), table, 16));
            o.err(s);
        }
        // Set transform: explicit, then null -> platform.
        o.ret(ptrIndex(setT(pipes[0]), table, 16));
        o.ret(ptrIndex(getT(), table, 16));
        o.ret(ptrIndex(setT(nullptr), table, 16));
        o.ret(ptrIndex(getT(), table, 16));
        // Set render per primitive, invalid prims, null reset.
        for (int32_t prim = 1; prim <= 6; ++prim) {
            clearError(s);
            o.ret(ptrIndex(setR(pipes[prim], prim), table, 16));
            o.err(s);
            o.ret(ptrIndex(getR(prim), table, 16));
        }
        for (int32_t prim : {-1, 0, 7, 100}) {
            clearError(s);
            o.ret(ptrIndex(setR(pipes[0], prim), table, 16));
            o.err(s);
        }
        for (int32_t prim = 1; prim <= 6; ++prim) {
            o.ret(ptrIndex(setR(nullptr, prim), table, 16));
            o.ret(ptrIndex(getR(prim), table, 16));
        }
        void* pool = getPool();
        o.ret(pool == g + 0x70);
        module[0] = savedOff;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_im3d");
}

DT_TEST(w22core, w22_core_node_defs,
        "_Z36RxNodeDefinitionGetOpenGLImmInstancev",
        "_Z38RxNodeDefinitionGetOpenGLSubmitNoLightv") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using GetFn = void* (*)();
        auto getImm = s.fn<GetFn>(
            "_Z36RxNodeDefinitionGetOpenGLImmInstancev");
        auto getNoLight = s.fn<GetFn>(
            "_Z38RxNodeDefinitionGetOpenGLSubmitNoLightv");
        // RxNodeDefinition 0x78: name0, methods+8 (7 fn),
        // io+0x40, privateSize+0x68, editable+0x6C,
        // InputPipesCnt+0x70.
        for (GetFn get : {getImm, getNoLight}) {
            void* def = get();
            o.retPtr(def);
            o.ret(def == get());
            if (!def) continue;
            const char* name = at<const char*>(def, 0);
            o.retPtr(name);
            if (name) o.mem(name, std::strlen(name) + 1);
            for (int i = 0; i < 7; ++i)
                o.retPtr(at<void*>(def, 8 + 8 * i));
            o.ret(at<int32_t>(def, 0x40)); // numClusters
            o.retPtr(at<void*>(def, 0x48));
            o.retPtr(at<void*>(def, 0x50));
            o.ret(at<int32_t>(def, 0x58)); // numOutputs
            o.retPtr(at<void*>(def, 0x60));
            o.ret(at<int32_t>(def, 0x68)); // privateSize
            o.ret(at<int32_t>(def, 0x6C)); // editable
            o.ret(at<int32_t>(def, 0x70)); // InputPipesCnt
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_core_node_defs");
}

DT_TEST(w22core, w22_core_matrix_stream,
        "_Z21RwMatrixStreamGetSizePK11RwMatrixTag",
        "_Z19RwMatrixStreamWritePK11RwMatrixTagP8RwStream",
        "_Z21RwMatrixChunkInfoReadP8RwStreamP14rwStreamMatrixPi",
        "_Z18RwMatrixStreamReadP8RwStreamP11RwMatrixTag") {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<Mat> mats;
    for (int i = 0; i < 8; ++i) {
        Mat m = randMat(c);
        m.flags = (uint32_t)(i % 4);
        mats.push_back(m);
    }
    mats.push_back(identMat({1, 2, 3}));
    auto run = [&](const Side& s) {
        Out o;
        openStreamModule(s);
        using SizeFn = int32_t (*)(const void*);
        using WriteFn = void* (*)(const void*, void*);
        using ChunkFn = void* (*)(void*, void*, int32_t*);
        using ReadFn = void* (*)(void*, void*);
        auto getSize = s.fn<SizeFn>("_Z21RwMatrixStreamGetSizePK11RwMatrixTag");
        auto write = s.fn<WriteFn>("_Z19RwMatrixStreamWritePK11RwMatrixTagP8RwStream");
        auto chunkRead = s.fn<ChunkFn>(
            "_Z21RwMatrixChunkInfoReadP8RwStreamP14rwStreamMatrixPi");
        auto read = s.fn<ReadFn>("_Z18RwMatrixStreamReadP8RwStreamP11RwMatrixTag");
        for (const Mat& m : mats) {
            o.ret(getSize(&m));
            void* ws = memStreamWrite(s);
            o.retPtr(ws);
            o.ret(write(&m, ws) == ws);
            int32_t closeRet = -1;
            std::vector<uint8_t> bytes =
                closeStreamBytes(s, ws, &closeRet);
            o.ret(closeRet);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(), bytes.end());
            // Read back through ChunkInfoRead and StreamRead.
            void* rs = memStreamRead(s, bytes.data(),
                                     (uint32_t)bytes.size());
            alignas(8) unsigned char chunk[0x34];
            std::memset(chunk, 0x5A, sizeof chunk);
            int32_t size = -1;
            clearError(s);
            o.ret(chunkRead(rs, chunk, &size) == rs);
            o.ret(size);
            o.mem(chunk, sizeof chunk);
            o.err(s);
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
            rs = memStreamRead(s, bytes.data(),
                               (uint32_t)bytes.size());
            Mat back;
            std::memset(&back, 0x5A, sizeof back);
            clearError(s);
            o.ret(read(rs, &back) == &back);
            outMat(o, back);
            o.err(s);
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
            // StreamRead with null matrix: creates one.
            rs = memStreamRead(s, bytes.data(),
                               (uint32_t)bytes.size());
            void* made = read(rs, nullptr);
            o.retPtr(made);
            if (made) {
                outMat(o, at<Mat>(made, 0));
                using DestroyFn = void (*)(void*);
                s.fn<DestroyFn>("_Z15RwMatrixDestroyP11RwMatrixTag")(
                    made);
            }
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
        }
        // Truncated / garbage streams: error paths.
        const uint8_t garbage[16] = {0xFF, 0xFF, 0xFF, 0xFF, 1, 2, 3, 4,
                                     5, 6, 7, 8, 9, 10, 11, 12};
        void* rs = memStreamRead(s, garbage, sizeof garbage);
        alignas(8) unsigned char chunk[0x34];
        std::memset(chunk, 0x5A, sizeof chunk);
        int32_t size = -1;
        clearError(s);
        o.retPtr(chunkRead(rs, chunk, &size));
        o.ret(size);
        o.mem(chunk, sizeof chunk);
        o.err(s);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs, nullptr);
        rs = memStreamRead(s, garbage, sizeof garbage);
        Mat back;
        std::memset(&back, 0x5A, sizeof back);
        clearError(s);
        o.retPtr(read(rs, &back));
        o.err(s);
        s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(rs, nullptr);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_core_matrix_stream");
}

} // namespace wave22_core

// ================= core-pipe-driver: Rx heap/cluster/pipe (53) ======
namespace wave22_pipe {
using namespace wave22;

// RxHeap 0x30: superBlockSize0, head8, headBlock0x10,
// freeBlocks0x18, entriesAlloced0x20, entriesUsed0x24,
// dirty0x28. Block offsets are compared relative to the
// superblock base (headBlock), never as raw addresses.
void outHeap(Out& o, const unsigned char* heap) {
    o.ret(at<int32_t>(heap, 0));       // superBlockSize
    o.retPtr(at<void*>(heap, 8));      // head
    o.retPtr(at<void*>(heap, 0x10));   // headBlock
    o.retPtr(at<void*>(heap, 0x18));   // freeBlocks
    o.ret(at<int32_t>(heap, 0x20));    // entriesAlloced
    o.ret(at<int32_t>(heap, 0x24));    // entriesUsed
    o.ret(at<int32_t>(heap, 0x28));    // dirty
    // Free entries: {size, ptr} pairs; ptr as offset from
    // headBlock when inside it, else -2.
    const unsigned char* freeBlocks = at<unsigned char*>(heap, 0x18);
    const unsigned char* headBlock = at<unsigned char*>(heap, 0x10);
    int32_t used = at<int32_t>(heap, 0x24);
    if (freeBlocks && used > 0 && used < 512) {
        for (int32_t i = 0; i < used; ++i) {
            const unsigned char* entry = freeBlocks + i * 0x10;
            o.ret(at<int32_t>(entry, 0));
            const unsigned char* p = at<unsigned char*>(entry, 8);
            o.ret(p && headBlock && p >= headBlock &&
                          p < headBlock + 0x100000
                      ? (int32_t)(p - headBlock)
                      : -2);
        }
    }
}
int32_t heapOff(const unsigned char* heap, const void* p) {
    if (!p) return -1;
    const unsigned char* headBlock = at<unsigned char*>(heap, 0x10);
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (headBlock && q >= headBlock && q < headBlock + 0x100000)
        return (int32_t)(q - headBlock);
    return -2;
}

DT_TEST(w22pipe, w22_pipe_heap,
        "_Z12RxHeapCreatej",
        "_Z11RxHeapAllocP6RxHeapj",
        "_Z10RxHeapFreeP6RxHeapPv",
        "_Z13RxHeapReallocP6RxHeapPvji",
        "_Z12_rxHeapResetP6RxHeap",
        "_Z13RxHeapDestroyP6RxHeap") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using CreateFn = void* (*)(uint32_t);
        using AllocFn = void* (*)(void*, uint32_t);
        using FreeFn = void (*)(void*, void*);
        using ReallocFn = void* (*)(void*, void*, uint32_t, int32_t);
        using ResetFn = void (*)(void*);
        using DestroyFn = void (*)(void*);
        auto create = s.fn<CreateFn>("_Z12RxHeapCreatej");
        auto alloc = s.fn<AllocFn>("_Z11RxHeapAllocP6RxHeapj");
        auto freeFn = s.fn<FreeFn>("_Z10RxHeapFreeP6RxHeapPv");
        auto reallocFn = s.fn<ReallocFn>("_Z13RxHeapReallocP6RxHeapPvji");
        auto reset = s.fn<ResetFn>("_Z12_rxHeapResetP6RxHeap");
        auto destroy = s.fn<DestroyFn>("_Z13RxHeapDestroyP6RxHeap");
        destroy(nullptr); // null-safe
        for (uint32_t heapSize : {0u, 16u, 4096u, 65536u}) {
            void* heap = create(heapSize);
            o.retPtr(heap);
            if (!heap) continue;
            const unsigned char* h =
                static_cast<const unsigned char*>(heap);
            outHeap(o, h);
            void* blocks[6] = {};
            const uint32_t sizes[6] = {1, 32, 100, 512, 33, 2048};
            for (int i = 0; i < 6; ++i) {
                blocks[i] = alloc(heap, sizes[i]);
                o.ret(heapOff(h, blocks[i]));
                if (blocks[i])
                    std::memset(blocks[i], 0xA0 + i, sizes[i]);
            }
            outHeap(o, h);
            // Free in an order exercising merge back/fwd/both.
            for (int i : {2, 0, 4, 1, 3, 5}) {
                freeFn(heap, blocks[i]);
                blocks[i] = nullptr;
                outHeap(o, h);
            }
            // Realloc: grow into next free, shrink split,
            // small delta no-op, grow with copy.
            void* a = alloc(heap, 64);
            void* b = alloc(heap, 64);
            o.ret(heapOff(h, a));
            o.ret(heapOff(h, b));
            if (a) std::memset(a, 0x11, 64);
            if (b) freeFn(heap, b);
            a = reallocFn(heap, a, 96, 1);
            o.ret(heapOff(h, a));
            if (a) o.mem(a, 64);
            a = reallocFn(heap, a, 80, 1); // delta > -0x100
            o.ret(heapOff(h, a));
            a = reallocFn(heap, a, 32, 0);
            o.ret(heapOff(h, a));
            if (a) o.mem(a, 32);
            a = reallocFn(heap, a, 8192, 1); // grow + copy
            o.retPtr(a);
            if (a) o.mem(a, 32);
            outHeap(o, h);
            if (a) freeFn(heap, a);
            // Reset: entriesUsed=0, dirty=0, alloc works again.
            void* x = alloc(heap, 128);
            o.retPtr(x);
            reset(heap);
            outHeap(o, h);
            void* y = alloc(heap, 128);
            o.ret(heapOff(h, y));
            destroy(heap);
        }
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_heap");
}

// Pipeline fixture: globals offset poked into the engine
// block, _rxPipelineOpen/_rxPipelineClose as unclaimed setup.
struct PipeEnv {
    const Side* s = nullptr;
    int32_t savedOffset = 0;
    int32_t* offsetSlot = nullptr;
    bool open(const Side& side) {
        s = &side;
        offsetSlot = side.data<int32_t>("_rxPipelineGlobalsOffset");
        if (!offsetSlot) return false;
        savedOffset = *offsetSlot;
        *offsetSlot = kOffPipeGlobals;
        std::memset(side.eng + kOffPipeGlobals, 0, 0x98);
        using BoolFn = int32_t (*)();
        int32_t ok = side.fn<BoolFn>("_Z15_rxPipelineOpenv")();
        side.c->check(ok != 0, "_rxPipelineOpen setup");
        return ok != 0;
    }
    void close() {
        if (!s) return;
        using BoolFn = int32_t (*)();
        s->fn<BoolFn>("_Z16_rxPipelineClosev")();
        if (offsetSlot) *offsetSlot = savedOffset;
        s = nullptr;
    }
    unsigned char* globals() const { return s->eng + kOffPipeGlobals; }
};

// Recording node methods: ids 50..56 in RxNodeMethods order.
int32_t g_methodRet = 1;
template <int N>
int32_t methodStub(void* a, void* b, void* cc, void* d) {
    g_log.push_back({N, (intptr_t)a, (intptr_t)b, (intptr_t)cc,
                     (intptr_t)d});
    return g_methodRet;
}
// Cluster definition 0x18 {name, defaultStride,
// defaultAttributes, attributeSet}.
struct ClusterDef {
    alignas(8) unsigned char buf[0x18] = {};
    void init(const char* name, uint32_t stride, uint32_t attrs) {
        poke<const char*>(buf, 0, name);
        poke<uint32_t>(buf, 8, stride);
        poke<uint32_t>(buf, 0xC, attrs);
        poke<const char*>(buf, 0x10, "attrset");
    }
    void* ptr() { return buf; }
};
// Node definition 0x78 + io arrays. Methods recording stubs,
// editable=CONST so clone/define paths never free it.
struct NodeDef {
    alignas(8) unsigned char buf[0x78] = {};
    alignas(8) unsigned char refs[4][0x10] = {};   // RxClusterRef
    uint32_t inputReq[4] = {};
    alignas(8) unsigned char outs[4][0x18] = {};   // RxOutputSpec
    uint32_t outClusters[4][4] = {};
    void init(const char* name, int numClusters,
              ClusterDef** clusters, const uint32_t* reqs,
              const uint32_t* force, int numOutputs,
              const char** outNames, const uint32_t* allOther,
              uint32_t privateSize = 0) {
        std::memset(buf, 0, sizeof buf);
        poke<const char*>(buf, 0, name);
        using MFn = int32_t (*)(void*, void*, void*, void*);
        MFn methods[7] = {methodStub<50>, methodStub<51>,
                          methodStub<52>, methodStub<53>,
                          methodStub<54>, methodStub<55>,
                          methodStub<56>};
        for (int i = 0; i < 7; ++i)
            poke<void*>(buf, 8 + 8 * i, (void*)methods[i]);
        poke<uint32_t>(buf, 0x40, (uint32_t)numClusters);
        poke<void*>(buf, 0x48, refs);
        poke<void*>(buf, 0x50, inputReq);
        poke<uint32_t>(buf, 0x58, (uint32_t)numOutputs);
        poke<void*>(buf, 0x60, outs);
        poke<uint32_t>(buf, 0x68, privateSize);
        poke<int32_t>(buf, 0x6C, 0); // editable CONST
        poke<int32_t>(buf, 0x70, 0); // InputPipesCnt
        for (int i = 0; i < numClusters; ++i) {
            poke<void*>(refs[i], 0, clusters[i]->ptr());
            poke<uint32_t>(refs[i], 8, force ? force[i] : 0);
            poke<uint32_t>(refs[i], 0xC, 0);
            inputReq[i] = reqs ? reqs[i] : 2; // OPTIONAL
        }
        for (int i = 0; i < numOutputs; ++i) {
            poke<const char*>(outs[i], 0, outNames[i]);
            poke<void*>(outs[i], 8, outClusters[i]);
            poke<uint32_t>(outs[i], 0x10,
                           allOther ? allOther[i] : 1);
            for (int j = 0; j < 4; ++j) outClusters[i][j] = 1;
        }
    }
    void* ptr() { return buf; }
    int32_t pipesCnt() const { return at<int32_t>(buf, 0x70); }
};

// Observe a pipeline + nodes with pointers normalised
// against the fixture def/cluster tables.
void outPipeline(Out& o, const unsigned char* pipe,
                 const void* const* defTable, int numDefs,
                 const void* const* clusterTable, int numClusters) {
    if (!pipe) { o.ret(-1); return; }
    o.ret(at<int32_t>(pipe, 0));            // locked
    uint32_t numNodes = at<uint32_t>(pipe, 4);
    o.ret((int32_t)numNodes);
    uint32_t slots = at<uint32_t>(pipe, 0x10);
    o.ret((int32_t)slots);                  // packetNumClusterSlots
    o.ret(at<int32_t>(pipe, 0x14));         // embeddedPacketState
    o.retPtr(at<void*>(pipe, 0x18));        // embeddedPacket
    uint32_t numReq = at<uint32_t>(pipe, 0x20);
    o.ret((int32_t)numReq);
    const unsigned char* reqs = at<unsigned char*>(pipe, 0x28);
    if (reqs && numReq < 64)
        for (uint32_t i = 0; i < numReq; ++i) {
            o.ret(ptrIndex(at<void*>(reqs + i * 0x10, 0),
                           clusterTable, numClusters));
            o.ret(at<int32_t>(reqs + i * 0x10, 8));
            o.ret(at<int32_t>(reqs + i * 0x10, 0xC));
        }
    o.retPtr(at<void*>(pipe, 0x30));        // superBlock
    o.ret(at<int32_t>(pipe, 0x38));         // superBlockSize
    o.ret(at<int32_t>(pipe, 0x3C));         // entryPoint
    o.ret(at<int32_t>(pipe, 0x40));         // pluginId
    o.ret(at<int32_t>(pipe, 0x44));         // pluginData
    const unsigned char* nodes = at<unsigned char*>(pipe, 8);
    if (!nodes || numNodes > 64) return;
    for (uint32_t i = 0; i < numNodes; ++i) {
        const unsigned char* node = nodes + i * 0x50;
        const unsigned char* def = at<unsigned char*>(node, 0);
        o.ret(ptrIndex(def, defTable, numDefs));
        uint32_t numOutputs = at<uint32_t>(node, 8);
        o.ret((int32_t)numOutputs);
        const uint32_t* outputs = at<uint32_t*>(node, 0x10);
        o.retPtr(outputs);
        if (outputs && numOutputs < 32)
            for (uint32_t j = 0; j < numOutputs; ++j)
                o.ret((int32_t)outputs[j]);
        void** slotRefs = at<void**>(node, 0x18);
        o.retPtr(slotRefs);
        if (slotRefs && slots < 64)
            for (uint32_t j = 0; j < slots; ++j) {
                const unsigned char* pc =
                    static_cast<const unsigned char*>(slotRefs[j]);
                if (!pc) { o.ret(-1); continue; }
                o.ret(ptrIndex(at<void*>(pc, 0), clusterTable,
                               numClusters));
                o.ret(at<int32_t>(pc, 8)); // creationAttributes
            }
        const uint32_t* cont = at<uint32_t*>(node, 0x20);
        o.retPtr(cont);
        if (cont && slots < 64)
            for (uint32_t j = 0; j < slots; ++j)
                o.ret((int32_t)cont[j]);
        o.retPtr(at<void*>(node, 0x28));    // privateData
        const uint32_t* inSlot = at<uint32_t*>(node, 0x30);
        o.retPtr(inSlot);
        uint32_t defClusters = def ? at<uint32_t>(def, 0x40) : 0;
        if (inSlot && defClusters < 16)
            for (uint32_t j = 0; j < defClusters; ++j)
                o.ret((int32_t)inSlot[j]);
        const unsigned char* top = at<unsigned char*>(node, 0x38);
        o.retPtr(top);
        if (top) {
            o.ret(at<int32_t>(top, 0));
            o.ret(at<int32_t>(top, 4));
        }
        const void* initData = at<void*>(node, 0x40);
        o.retPtr(initData);
        o.ret(at<int32_t>(node, 0x48));
        if (initData && at<uint32_t>(node, 0x48) < 256)
            o.mem(initData, at<uint32_t>(node, 0x48));
    }
}

DT_TEST(w22pipe, w22_pipe_lifecycle,
        "_Z16RxPipelineCreatev",
        "_Z18_rxPipelineDestroyP10RxPipeline",
        "_Z33RxPipelineSetFreeListCreateParamsii",
        "_Z29PipelineCalcNumUniqueClustersP10RxPipeline",
        "_Z46_rwPipelineCheckForTramplingOfNodePrivateSpaceP10RxPipeline",
        "_Z26RxRenderStateVectorDestroyP19RxRenderStateVector") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        using CreateFn = void* (*)();
        using DestroyFn = void (*)(void*);
        using SetParamsFn = void (*)(int32_t, int32_t);
        using CalcFn = uint32_t (*)(void*);
        auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
        auto destroy = s.fn<DestroyFn>("_Z18_rxPipelineDestroyP10RxPipeline");
        auto setParams = s.fn<SetParamsFn>(
            "_Z33RxPipelineSetFreeListCreateParamsii");
        auto calc = s.fn<CalcFn>("_Z29PipelineCalcNumUniqueClustersP10RxPipeline");
        auto trample = s.fn<DestroyFn>(
            "_Z46_rwPipelineCheckForTramplingOfNodePrivateSpaceP10RxPipeline");
        auto rsvDestroy = s.fn<DestroyFn>(
            "_Z26RxRenderStateVectorDestroyP19RxRenderStateVector");
        // Free-list create params are observable through the
        // pipes freelist _rxPipelineOpen builds: entrySize
        // 0x48, entriesPerBlock = blockSize.
        for (auto params : {std::pair<int32_t, int32_t>{64, 1},
                            {7, 3}, {128, 2}}) {
            setParams(params.first, params.second);
            PipeEnv env;
            if (!env.open(s)) return o;
            const unsigned char* freelist =
                at<unsigned char*>(env.globals(), 0);
            o.retPtr(freelist);
            if (freelist) {
                o.ret(at<int32_t>(freelist, 0)); // entrySize
                o.ret(at<int32_t>(freelist, 4)); // entriesPerBlock
            }
            o.ret(at<int32_t>(env.globals(), 0x48)); // maxNodes
            // Create/destroy empty pipelines.
            void* pipe = create();
            o.retPtr(pipe);
            if (pipe) {
                const void* noDefs[1] = {nullptr};
                outPipeline(o, static_cast<unsigned char*>(pipe),
                            noDefs, 0, noDefs, 0);
                o.ret((int32_t)calc(pipe));
                trample(pipe);
                destroy(pipe);
            }
            destroy(nullptr); // null-safe
            trample(nullptr);
            env.close();
        }
        setParams(64, 1); // restore defaults for later cases
        // RenderStateVectorDestroy: null -> error, else
        // engine free of the allocation.
        clearError(s);
        rsvDestroy(nullptr);
        o.err(s);
        void* vec = std::malloc(0x30);
        std::memset(vec, 0x5A, 0x30);
        clearError(s);
        rsvDestroy(vec);
        o.err(s);
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_lifecycle");
}

DT_TEST(w22pipe, w22_pipe_build,
        "_Z14RxPipelineLockP10RxPipeline",
        "_Z18RxLockedPipeUnlockP10RxPipeline",
        "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz",
        "_Z19RxLockedPipeAddPathP10RxPipelinePjP14RxPipelineNode",
        "_Z22RxLockedPipeDeletePathP10RxPipelinePjP14RxPipelineNode",
        "_Z23RxLockedPipeReplaceNodeP10RxPipelineP14RxPipelineNodeP16RxNodeDefinition",
        "_Z22RxLockedPipeDeleteNodeP10RxPipelineP14RxPipelineNode",
        "_Z25RxLockedPipeSetEntryPointP10RxPipelineP14RxPipelineNode",
        "_Z25RxLockedPipeGetEntryPointP10RxPipeline",
        "_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi",
        "_Z25RxPipelineFindNodeByIndexP10RxPipelinej") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        PipeEnv env;
        if (!env.open(s)) return o;
        ClusterDef clusterC, clusterD;
        clusterC.init("clusterC", 16, 3);
        clusterD.init("clusterD", 32, 5);
        ClusterDef* oneC[1] = {&clusterC};
        ClusterDef* twoCD[2] = {&clusterC, &clusterD};
        uint32_t reqOpt[1] = {2}, reqReq[1] = {1};
        uint32_t reqOptReq[2] = {2, 1};
        const char* outNames[2] = {"out0", "out1"};
        uint32_t allOther[2] = {1, 1};
        NodeDef defA, defB, defC, defD;
        defA.init("nodeA", 1, oneC, reqOpt, nullptr, 1, outNames,
                  allOther, 16);
        defB.init("nodeB", 1, oneC, reqReq, nullptr, 0, outNames,
                  allOther);
        defC.init("nodeC", 2, twoCD, reqOptReq, nullptr, 1,
                  outNames, allOther, 8);
        defD.init("nodeD", 0, oneC, reqOpt, nullptr, 2, outNames,
                  allOther);
        const void* defTable[4] = {defA.ptr(), defB.ptr(),
                                   defC.ptr(), defD.ptr()};
        const void* clusterTable[2] = {clusterC.ptr(),
                                       clusterD.ptr()};
        using CreateFn = void* (*)();
        using DestroyFn = void (*)(void*);
        using LockFn = void* (*)(void*);
        using AddFragFn = void* (*)(void*, uint32_t*, ...);
        using AddPathFn = void* (*)(void*, uint32_t*, void*);
        using ReplaceFn = void* (*)(void*, void*, void*);
        using DeleteNodeFn = void* (*)(void*, void*);
        using SetEntryFn = void* (*)(void*, void*);
        using GetEntryFn = void* (*)(void*);
        using FindNameFn = void* (*)(void*, const char*, void*,
                                     int32_t*);
        using FindIndexFn = void* (*)(void*, uint32_t);
        auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
        auto destroy = s.fn<DestroyFn>("_Z18_rxPipelineDestroyP10RxPipeline");
        auto lock = s.fn<LockFn>("_Z14RxPipelineLockP10RxPipeline");
        auto unlock = s.fn<LockFn>("_Z18RxLockedPipeUnlockP10RxPipeline");
        auto addFrag = s.fn<AddFragFn>(
            "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
        auto addPath = s.fn<AddPathFn>(
            "_Z19RxLockedPipeAddPathP10RxPipelinePjP14RxPipelineNode");
        auto deletePath = s.fn<AddPathFn>(
            "_Z22RxLockedPipeDeletePathP10RxPipelinePjP14RxPipelineNode");
        auto replaceNode = s.fn<ReplaceFn>(
            "_Z23RxLockedPipeReplaceNodeP10RxPipelineP14RxPipelineNodeP16RxNodeDefinition");
        auto deleteNode = s.fn<DeleteNodeFn>(
            "_Z22RxLockedPipeDeleteNodeP10RxPipelineP14RxPipelineNode");
        auto setEntry = s.fn<SetEntryFn>(
            "_Z25RxLockedPipeSetEntryPointP10RxPipelineP14RxPipelineNode");
        auto getEntry = s.fn<GetEntryFn>(
            "_Z25RxLockedPipeGetEntryPointP10RxPipeline");
        auto findName = s.fn<FindNameFn>(
            "_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi");
        auto findIndex = s.fn<FindIndexFn>(
            "_Z25RxPipelineFindNodeByIndexP10RxPipelinej");
        auto nodeAt = [&](void* pipe, uint32_t i) -> void* {
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            return nodes ? nodes + i * 0x50 : nullptr;
        };
        auto nodeIndex = [&](void* pipe, void* node) -> int32_t {
            if (!node) return -1;
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            if (!nodes) return -2;
            intptr_t d = static_cast<unsigned char*>(node) - nodes;
            return d >= 0 && d % 0x50 == 0 ? (int32_t)(d / 0x50)
                                           : -2;
        };
        void* pipe = create();
        o.retPtr(pipe);
        // Unlock/lock error paths on a fresh pipeline.
        clearError(s);
        o.retPtr(unlock(pipe));
        o.err(s);
        clearError(s);
        o.retPtr(unlock(nullptr));
        o.err(s);
        o.ret(lock(pipe) == pipe);
        o.ret(lock(pipe) == pipe); // already locked: no-op
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        // AddFragment A->B (variadic, NULL-terminated).
        uint32_t nodeIndexOut = 999;
        void* frag = addFrag(pipe, &nodeIndexOut, defA.ptr(),
                             defB.ptr(), nullptr);
        o.ret(nodeIndex(pipe, frag));
        o.ret((int32_t)nodeIndexOut);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        o.ret(defA.pipesCnt());
        o.ret(defB.pipesCnt());
        // AddFragment error paths.
        clearError(s);
        o.retPtr(addFrag(nullptr, &nodeIndexOut, defA.ptr(),
                         nullptr));
        o.err(s);
        clearError(s);
        o.retPtr(addFrag(pipe, &nodeIndexOut, nullptr));
        o.err(s);
        // Entry point get/set while locked.
        o.ret(nodeIndex(pipe, getEntry(pipe)));
        o.ret(setEntry(pipe, nodeAt(pipe, 1)) == pipe);
        o.ret(nodeIndex(pipe, getEntry(pipe)));
        o.ret(setEntry(pipe, nodeAt(pipe, 0)) == pipe);
        // FindNodeByName/Index while locked.
        int32_t findIdx = -777;
        o.ret(nodeIndex(pipe,
                        findName(pipe, "nodeB", nullptr, &findIdx)));
        o.ret(findIdx);
        findIdx = -777;
        o.retPtr(findName(pipe, "nope", nullptr, &findIdx));
        o.ret(findIdx);
        findIdx = -777;
        o.ret(nodeIndex(pipe, findName(pipe, "nodeB",
                                       nodeAt(pipe, 0), &findIdx)));
        o.ret(findIdx);
        for (uint32_t i : {0u, 1u, 2u, 99u})
            o.ret(nodeIndex(pipe, findIndex(pipe, i)));
        // DeletePath then AddPath back.
        uint32_t* outSlot =
            at<uint32_t*>(nodeAt(pipe, 0), 0x10);
        o.ret(deletePath(pipe, outSlot, nodeAt(pipe, 1)) == pipe);
        o.ret((int32_t)*outSlot);
        o.ret(addPath(pipe, outSlot, nodeAt(pipe, 1)) == pipe);
        o.ret((int32_t)*outSlot);
        // Unlock: chase + topSort + init/config reverse order.
        g_log.clear();
        clearError(s);
        o.ret(unlock(pipe) == pipe);
        o.err(s);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        for (const LogEnt& le : g_log) o.ret(le.id);
        o.ret(nodeIndex(pipe, getEntry(pipe)));
        // Re-lock (pipelineNodeTerm + InputPipesCnt--), add C,
        // replace B with D, delete C, unlock again. Entry A
        // must keep numIns 0; D has 2 outputs both ~0 after
        // replace (outputs copied min, rest memset quirk).
        g_log.clear();
        o.ret(lock(pipe) == pipe);
        for (const LogEnt& le : g_log) o.ret(le.id);
        o.ret(defA.pipesCnt());
        o.ret(defB.pipesCnt());
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        nodeIndexOut = 999;
        frag = addFrag(pipe, &nodeIndexOut, defC.ptr(), nullptr);
        o.ret(nodeIndex(pipe, frag));
        o.ret((int32_t)nodeIndexOut);
        // Wire A->C as second path? A has one output (to B).
        // Replace B (index1) with D, delete C (last index).
        void* replaced = replaceNode(pipe, nodeAt(pipe, 1),
                                     defD.ptr());
        o.ret(nodeIndex(pipe, replaced));
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        uint32_t numNodes = at<uint32_t>(pipe, 4);
        o.ret(deleteNode(pipe, nodeAt(pipe, numNodes - 1)) == pipe);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        g_log.clear();
        clearError(s);
        o.ret(unlock(pipe) == pipe);
        o.err(s);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    4, clusterTable, 2);
        for (const LogEnt& le : g_log) o.ret(le.id);
        destroy(pipe);
        o.ret(defA.pipesCnt());
        o.ret(defD.pipesCnt());
        // Unlock failure: entry with an input (B first, A->B
        // reversed entry) and orphan node.
        void* pipe2 = create();
        o.ret(lock(pipe2) == pipe2);
        nodeIndexOut = 999;
        addFrag(pipe2, &nodeIndexOut, defB.ptr(), nullptr);
        nodeIndexOut = 999;
        addFrag(pipe2, &nodeIndexOut, defA.ptr(), nullptr);
        // A is index1 with output ~0; entry defaults to 0 (B,
        // no inputs but A orphan with numIns 0 -> error).
        clearError(s);
        o.retPtr(unlock(pipe2));
        o.err(s);
        destroy(pipe2);
        env.close();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_build");
}

DT_TEST(w22pipe, w22_pipe_clone_debug,
        "_Z15RxPipelineCloneP10RxPipeline",
        "_Z25RxPipelineInsertDebugNodeP10RxPipelineP14RxPipelineNodeS2_P16RxNodeDefinition") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        PipeEnv env;
        if (!env.open(s)) return o;
        ClusterDef clusterC;
        clusterC.init("clusterC", 16, 3);
        ClusterDef* oneC[1] = {&clusterC};
        uint32_t reqOpt[1] = {2}, reqReq[1] = {1};
        const char* outNames[1] = {"out0"};
        uint32_t allOther[1] = {1};
        uint32_t allOtherNoChange[1] = {0};
        NodeDef defA, defB, defDbg;
        defA.init("nodeA", 1, oneC, reqOpt, nullptr, 1, outNames,
                  allOther, 16);
        defB.init("nodeB", 1, oneC, reqReq, nullptr, 0, outNames,
                  allOther);
        defDbg.init("debug", 0, oneC, reqOpt, nullptr, 1, outNames,
                    allOtherNoChange);
        const void* defTable[3] = {defA.ptr(), defB.ptr(),
                                   defDbg.ptr()};
        const void* clusterTable[1] = {clusterC.ptr()};
        using CreateFn = void* (*)();
        using DestroyFn = void (*)(void*);
        using LockFn = void* (*)(void*);
        using AddFragFn = void* (*)(void*, uint32_t*, ...);
        using CloneFn = void* (*)(void*);
        using InsertDbgFn = void* (*)(void*, void*, void*, void*);
        auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
        auto destroy = s.fn<DestroyFn>("_Z18_rxPipelineDestroyP10RxPipeline");
        auto lock = s.fn<LockFn>("_Z14RxPipelineLockP10RxPipeline");
        auto unlock = s.fn<LockFn>("_Z18RxLockedPipeUnlockP10RxPipeline");
        auto addFrag = s.fn<AddFragFn>(
            "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
        auto clone = s.fn<CloneFn>("_Z15RxPipelineCloneP10RxPipeline");
        auto insertDbg = s.fn<InsertDbgFn>(
            "_Z25RxPipelineInsertDebugNodeP10RxPipelineP14RxPipelineNodeS2_P16RxNodeDefinition");
        auto nodeAt = [&](void* pipe, uint32_t i) -> void* {
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            return nodes ? nodes + i * 0x50 : nullptr;
        };
        void* pipe = create();
        lock(pipe);
        uint32_t idx = 999;
        addFrag(pipe, &idx, defA.ptr(), defB.ptr(), nullptr);
        // Clone of a locked pipeline and of null: null.
        o.retPtr(clone(pipe));
        o.retPtr(clone(nullptr));
        unlock(pipe);
        poke<uint32_t>(pipe, 0x40, 0x1234); // pluginId
        poke<uint32_t>(pipe, 0x44, 0x5678); // pluginData
        g_log.clear();
        void* cloned = clone(pipe);
        o.retPtr(cloned);
        if (cloned) {
            // outputs[] past numOutputs is superBlock garbage
            // in the clone (0x80 copy); outPipeline only reads
            // numOutputs entries, so this stays honest.
            outPipeline(o, static_cast<unsigned char*>(cloned),
                        defTable, 3, clusterTable, 1);
            for (const LogEnt& le : g_log) o.ret(le.id);
            destroy(cloned);
        }
        // InsertDebugNode between A and B on the original.
        g_log.clear();
        void* withDbg = insertDbg(pipe, nodeAt(pipe, 0),
                                  nodeAt(pipe, 1), defDbg.ptr());
        o.ret(withDbg == pipe);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    3, clusterTable, 1);
        for (const LogEnt& le : g_log) o.ret(le.id);
        o.ret(defDbg.pipesCnt());
        destroy(pipe);
        env.close();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_clone_debug");
}

DT_TEST(w22pipe, w22_pipe_node_ops,
        "_Z29RxPipelineNodeCloneDefinitionP14RxPipelineNodeP19RxClusterDefinition",
        "_Z30RxPipelineNodeFindOutputByNameP14RxPipelineNodePKc",
        "_Z31RxPipelineNodeFindOutputByIndexP14RxPipelineNodej",
        "_Z23RxPipelineNodeFindInputP14RxPipelineNode",
        "_Z28RxPipelineNodeRequestClusterP10RxPipelineP14RxPipelineNodeP19RxClusterDefinition",
        "_Z28RxPipelineNodeReplaceClusterP10RxPipelineP14RxPipelineNodeP19RxClusterDefinitionS4_",
        "_Z28RxPipelineNodeCreateInitDataP14RxPipelineNodej",
        "_Z25RxPipelineNodeGetInitDataP14RxPipelineNode",
        "_Z19PipelineNodeDestroyP14RxPipelineNodeP10RxPipeline",
        "_Z27RxPipelineNodeSendConfigMsgP14RxPipelineNodejjPv",
        "_Z36RxPipelineNodeForAllConnectedOutputsP14RxPipelineNodeP10RxPipelinePFS0_S0_S0_PvES3_") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        PipeEnv env;
        if (!env.open(s)) return o;
        ClusterDef clusterC, clusterD, clusterE;
        clusterC.init("clusterC", 16, 3);
        clusterD.init("clusterD", 32, 5);
        clusterE.init("clusterE", 8, 7);
        ClusterDef* oneC[1] = {&clusterC};
        uint32_t reqOpt[1] = {2}, reqReq[1] = {1};
        const char* outNames[2] = {"out0", "out1"};
        uint32_t allOther[2] = {1, 2};
        NodeDef defA, defB;
        defA.init("nodeA", 1, oneC, reqOpt, nullptr, 2, outNames,
                  allOther, 16);
        defB.init("nodeB", 1, oneC, reqReq, nullptr, 0, outNames,
                  allOther);
        const void* defTable[2] = {defA.ptr(), defB.ptr()};
        const void* clusterTable[3] = {clusterC.ptr(),
                                       clusterD.ptr(),
                                       clusterE.ptr()};
        using CreateFn = void* (*)();
        using DestroyFn = void (*)(void*);
        using LockFn = void* (*)(void*);
        using AddFragFn = void* (*)(void*, uint32_t*, ...);
        auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
        auto destroy = s.fn<DestroyFn>("_Z18_rxPipelineDestroyP10RxPipeline");
        auto lock = s.fn<LockFn>("_Z14RxPipelineLockP10RxPipeline");
        auto unlock = s.fn<LockFn>("_Z18RxLockedPipeUnlockP10RxPipeline");
        auto addFrag = s.fn<AddFragFn>(
            "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
        auto nodeAt = [&](void* pipe, uint32_t i) -> void* {
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            return nodes ? nodes + i * 0x50 : nullptr;
        };
        auto nodeIndex = [&](void* pipe, void* node) -> int32_t {
            if (!node) return -1;
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            if (!nodes) return -2;
            intptr_t d = static_cast<unsigned char*>(node) - nodes;
            return d >= 0 && d % 0x50 == 0 ? (int32_t)(d / 0x50)
                                           : -2;
        };
        void* pipe = create();
        o.retPtr(pipe);
        if (!pipe) { env.close(); return o; }
        o.ret(lock(pipe) == pipe);
        uint32_t idx = 999;
        void* frag = addFrag(pipe, &idx, defA.ptr(), defB.ptr(),
                             nullptr);
        o.ret(nodeIndex(pipe, frag));
        o.ret((int32_t)idx);
        o.ret((int32_t)at<uint32_t>(pipe, 4)); // numNodes
        if (!frag || at<uint32_t>(pipe, 4) < 2 ||
            !nodeAt(pipe, 0) || !nodeAt(pipe, 1)) {
            // Batch36 guard: a failed create/lock/fragment
            // used to deref nodeAt() blindly and crash the
            // whole case with no firstFail. Record + stop.
            destroy(pipe);
            env.close();
            return o;
        }
        void* nodeA = nodeAt(pipe, 0);
        void* nodeB = nodeAt(pipe, 1);
        // FindOutputByName/Index: pointer into outputs array.
        using FindOutNameFn = uint32_t* (*)(void*, const char*);
        using FindOutIndexFn = uint32_t* (*)(void*, uint32_t);
        auto findOutName = s.fn<FindOutNameFn>(
            "_Z30RxPipelineNodeFindOutputByNameP14RxPipelineNodePKc");
        auto findOutIndex = s.fn<FindOutIndexFn>(
            "_Z31RxPipelineNodeFindOutputByIndexP14RxPipelineNodej");
        uint32_t* outputs = at<uint32_t*>(nodeA, 0x10);
        for (const char* name : {"out0", "out1", "nope"}) {
            uint32_t* slot = findOutName(nodeA, name);
            o.ret(slot ? (int32_t)(slot - outputs) : -1);
            if (slot) o.ret((int32_t)*slot);
        }
        for (uint32_t i : {0u, 1u, 2u, 99u}) {
            uint32_t* slot = findOutIndex(nodeA, i);
            o.ret(slot ? (int32_t)(slot - outputs) : -1);
        }
        // FindInput: node itself when node+nodeDef present.
        using FindInputFn = void* (*)(void*);
        auto findInput = s.fn<FindInputFn>(
            "_Z23RxPipelineNodeFindInputP14RxPipelineNode");
        o.ret(findInput(nodeA) == nodeA);
        o.retPtr(findInput(nullptr));
        alignas(8) unsigned char bareNode[0x50] = {};
        o.retPtr(findInput(bareNode));
        // CloneDefinition: add clusterD to A's def (clone),
        // adding an existing cluster returns null. The clone
        // is engine-malloc'd; observe fields, then hand it to
        // RequestCluster path below via node def swap is NOT
        // done (ownership); free clone arrays manually is
        // unsafe, leak it (child exits).
        using CloneDefFn = void* (*)(void*, void*);
        auto cloneDef = s.fn<CloneDefFn>(
            "_Z29RxPipelineNodeCloneDefinitionP14RxPipelineNodeP19RxClusterDefinition");
        void* clonedDef = cloneDef(nodeA, clusterD.ptr());
        o.retPtr(clonedDef);
        o.retPtr(cloneDef(nodeA, clusterC.ptr()));
        if (clonedDef) {
            const unsigned char* d =
                static_cast<const unsigned char*>(clonedDef);
            const char* name = at<const char*>(d, 0);
            o.retPtr(name);
            if (name) o.mem(name, std::strlen(name) + 1);
            o.ret(at<int32_t>(d, 0x40)); // numClusters
            o.ret(at<int32_t>(d, 0x58)); // numOutputs
            o.ret(at<int32_t>(d, 0x68)); // privateSize
            o.ret(at<int32_t>(d, 0x6C)); // editable
            o.ret(at<int32_t>(d, 0x70)); // InputPipesCnt
            const unsigned char* refs = at<unsigned char*>(d, 0x48);
            const uint32_t* reqs = at<uint32_t*>(d, 0x50);
            for (int i = 0; i < 2; ++i) {
                o.ret(ptrIndex(at<void*>(refs + i * 0x10, 0),
                               clusterTable, 3));
                o.ret(at<int32_t>(refs + i * 0x10, 8));
                o.ret((int32_t)reqs[i]);
            }
            const unsigned char* outs = at<unsigned char*>(d, 0x60);
            for (int i = 0; i < 2; ++i) {
                const char* oname = at<const char*>(outs + i * 0x18, 0);
                o.retPtr(oname);
                if (oname) o.mem(oname, std::strlen(oname) + 1);
                o.ret(at<int32_t>(outs + i * 0x18, 0x10));
                const uint32_t* oc =
                    at<uint32_t*>(outs + i * 0x18, 8);
                o.retPtr(oc);
                if (oc) {
                    o.ret((int32_t)oc[0]);
                    o.ret((int32_t)oc[1]);
                }
            }
        }
        // RequestCluster (locked): new clusterE on B, then
        // duplicate request returns null.
        using RequestFn = void* (*)(void*, void*, void*);
        auto request = s.fn<RequestFn>(
            "_Z28RxPipelineNodeRequestClusterP10RxPipelineP14RxPipelineNodeP19RxClusterDefinition");
        void* reqDef = request(pipe, nodeB, clusterE.ptr());
        o.retPtr(reqDef);
        o.ret(at<void*>(nodeB, 0) == reqDef);
        o.retPtr(request(pipe, nodeB, clusterE.ptr()));
        if (reqDef) {
            o.ret(at<int32_t>(reqDef, 0x40));
            o.ret(at<int32_t>(reqDef, 0x6C));
        }
        // ReplaceCluster: C -> D on A.
        using ReplaceClusterFn = void* (*)(void*, void*, void*,
                                           void*);
        auto replaceCluster = s.fn<ReplaceClusterFn>(
            "_Z28RxPipelineNodeReplaceClusterP10RxPipelineP14RxPipelineNodeP19RxClusterDefinitionS4_");
        void* repDef = replaceCluster(pipe, nodeA, clusterC.ptr(),
                                      clusterD.ptr());
        o.retPtr(repDef);
        o.ret(at<void*>(nodeA, 0) == repDef);
        if (repDef) {
            const unsigned char* refs =
                at<unsigned char*>(repDef, 0x48);
            o.ret(ptrIndex(at<void*>(refs, 0), clusterTable, 3));
        }
        // CreateInitData/GetInitData.
        using CreateInitFn = void* (*)(void*, uint32_t);
        using GetInitFn = void* (*)(void*);
        auto createInit = s.fn<CreateInitFn>(
            "_Z28RxPipelineNodeCreateInitDataP14RxPipelineNodej");
        auto getInit = s.fn<GetInitFn>(
            "_Z25RxPipelineNodeGetInitDataP14RxPipelineNode");
        o.retPtr(getInit(nodeA));
        void* initData = createInit(nodeA, 24);
        o.retPtr(initData);
        o.ret(getInit(nodeA) == initData);
        o.ret(at<int32_t>(nodeA, 0x48));
        if (initData) std::memset(initData, 0x77, 24);
        void* initData2 = createInit(nodeA, 8);
        o.retPtr(initData2);
        o.ret(getInit(nodeA) == initData2);
        o.ret(at<int32_t>(nodeA, 0x48));
        // SendConfigMsg: handler recording stub (id 56).
        using SendFn = uint32_t (*)(void*, uint32_t, uint32_t,
                                    void*);
        auto send = s.fn<SendFn>(
            "_Z27RxPipelineNodeSendConfigMsgP14RxPipelineNodejjPv");
        g_log.clear();
        g_methodRet = 0x1234;
        o.ret((int32_t)send(nodeA, 7, 9, (void*)(intptr_t)0x55));
        for (const LogEnt& le : g_log) {
            o.ret(le.id);
            o.ret((int32_t)le.b);
            o.ret((int32_t)le.c);
            o.ret((int32_t)le.d);
        }
        g_methodRet = 1;
        o.ret((int32_t)send(nullptr, 1, 2, nullptr));
        // ForAllConnectedOutputs: callback records (from,to);
        // A out0 -> B, out1 ~0 unconnected.
        using ForAllFn = void* (*)(void*, void*, void*, void*);
        auto forAll = s.fn<ForAllFn>(
            "_Z36RxPipelineNodeForAllConnectedOutputsP14RxPipelineNodeP10RxPipelinePFS0_S0_S0_PvES3_");
        static void* g_forAllPipe;
        static std::vector<std::pair<int32_t, int32_t>> g_forAllLog;
        g_forAllPipe = pipe;
        g_forAllLog.clear();
        auto cb = +[](void* from, void* to, void* data) -> void* {
            unsigned char* nodes =
                at<unsigned char*>(g_forAllPipe, 8);
            auto idxOf = [&](void* n) -> int32_t {
                if (!n) return -1;
                intptr_t d =
                    static_cast<unsigned char*>(n) - nodes;
                return d >= 0 && d % 0x50 == 0
                           ? (int32_t)(d / 0x50)
                           : -2;
            };
            g_forAllLog.push_back({idxOf(from), idxOf(to)});
            return (void*)(intptr_t)data == (void*)(intptr_t)0x99
                       ? nullptr
                       : from;
        };
        o.ret(forAll(nodeA, pipe, (void*)cb, nullptr) == nodeA);
        for (auto& pr : g_forAllLog) { o.ret(pr.first); o.ret(pr.second); }
        g_forAllLog.clear();
        o.retPtr(forAll(nodeA, pipe, (void*)cb,
                        (void*)(intptr_t)0x99));
        for (auto& pr : g_forAllLog) { o.ret(pr.first); o.ret(pr.second); }
        // PipelineNodeDestroy locked: destroy B (index1),
        // outputs pointing at it become ~0.
        using NodeDestroyFn = void* (*)(void*, void*);
        auto nodeDestroy = s.fn<NodeDestroyFn>(
            "_Z19PipelineNodeDestroyP14RxPipelineNodeP10RxPipeline");
        void* after = nodeDestroy(nodeAt(pipe, 1), pipe);
        o.ret(nodeIndex(pipe, after));
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    2, clusterTable, 3);
        // Unlock single-node pipeline, then destroy node
        // unlocked (pipelineNodeTerm + cnt-- + memset).
        clearError(s);
        o.ret(unlock(pipe) == pipe);
        o.err(s);
        g_log.clear();
        after = nodeDestroy(nodeAt(pipe, 0), pipe);
        o.retPtr(after);
        for (const LogEnt& le : g_log) o.ret(le.id);
        o.ret(at<int32_t>(pipe, 4)); // numNodes
        destroy(pipe);
        env.close();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_node_ops");
}

DT_TEST(w22pipe, w22_pipe_cluster_data,
        "_Z18RxClusterSetStrideP9RxClusteri",
        "_Z16RxClusterSetDataP9RxClusterPvii",
        "_Z24RxClusterSetExternalDataP9RxClusterPvii",
        "_Z23RxClusterInitializeDataP9RxClusterjt",
        "_Z19RxClusterResizeDataP9RxClusterj",
        "_Z20RxClusterDestroyDataP9RxCluster",
        "_Z18RxClusterLockWriteP8RxPacketjP14RxPipelineNode",
        "_Z15RxClusterUnlockP9RxCluster") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        PipeEnv env;
        if (!env.open(s)) return o;
        void** heapSlot = s.data<void*>("_rxHeapGlobal");
        if (!heapSlot || !*heapSlot) return o;
        const unsigned char* heap =
            static_cast<const unsigned char*>(*heapSlot);
        // RxCluster 0x30: flags0, stride2, data8, currentData
        // 0x10, numAlloced0x18, numUsed0x1C, clusterRef0x20,
        // attributes0x28.
        auto outCluster = [&](const unsigned char* cl) {
            o.ret(at<uint16_t>(cl, 0));
            o.ret(at<uint16_t>(cl, 2));
            o.ret(heapOff(heap, at<void*>(cl, 8)));
            o.ret(heapOff(heap, at<void*>(cl, 0x10)));
            o.ret(at<int32_t>(cl, 0x18));
            o.ret(at<int32_t>(cl, 0x1C));
            o.retPtr(at<void*>(cl, 0x20));
            o.ret(at<int32_t>(cl, 0x28));
        };
        using SetStrideFn = void* (*)(void*, int32_t);
        using SetDataFn = void* (*)(void*, void*, int32_t, int32_t);
        using InitDataFn = void* (*)(void*, uint32_t, uint16_t);
        using ResizeFn = void* (*)(void*, uint32_t);
        using DestroyDataFn = void* (*)(void*);
        using LockWriteFn = void* (*)(void*, uint32_t, void*);
        using UnlockFn = void (*)(void*);
        auto setStride = s.fn<SetStrideFn>("_Z18RxClusterSetStrideP9RxClusteri");
        auto setData = s.fn<SetDataFn>("_Z16RxClusterSetDataP9RxClusterPvii");
        auto setExternal = s.fn<SetDataFn>(
            "_Z24RxClusterSetExternalDataP9RxClusterPvii");
        auto initData = s.fn<InitDataFn>(
            "_Z23RxClusterInitializeDataP9RxClusterjt");
        auto resize = s.fn<ResizeFn>("_Z19RxClusterResizeDataP9RxClusterj");
        auto destroyData = s.fn<DestroyDataFn>(
            "_Z20RxClusterDestroyDataP9RxCluster");
        auto lockWrite = s.fn<LockWriteFn>(
            "_Z18RxClusterLockWriteP8RxPacketjP14RxPipelineNode");
        auto clusterUnlock = s.fn<UnlockFn>("_Z15RxClusterUnlockP9RxCluster");
        alignas(8) unsigned char cluster[0x30] = {};
        o.ret(setStride(cluster, 24) == cluster);
        outCluster(cluster);
        o.ret(setStride(cluster, 0x12345) == cluster); // truncates
        outCluster(cluster);
        // InitializeData: heap alloc stride*num.
        o.ret(initData(cluster, 10, 16) == cluster);
        outCluster(cluster);
        void* data = at<void*>(cluster, 8);
        if (data) std::memset(data, 0x42, 160);
        // ResizeData grow + shrink (numUsed clamp).
        poke<uint32_t>(cluster, 0x1C, 10);
        o.ret(resize(cluster, 20) == cluster);
        outCluster(cluster);
        data = at<void*>(cluster, 8);
        if (data) o.mem(data, 160);
        o.ret(resize(cluster, 4) == cluster);
        outCluster(cluster);
        // SetData with heap-owned old data: old freed.
        alignas(8) unsigned char external[256];
        std::memset(external, 0x99, sizeof external);
        o.ret(setData(cluster, external, 8, 32) == cluster);
        outCluster(cluster);
        o.ret(at<void*>(cluster, 8) == external);
        // SetExternalData over external old: not heap-freed.
        alignas(8) unsigned char external2[128];
        std::memset(external2, 0x77, sizeof external2);
        o.ret(setExternal(cluster, external2, 4, 32) == cluster);
        outCluster(cluster);
        o.ret(at<void*>(cluster, 8) == external2);
        // DestroyData on external: pointer nulled, no free.
        o.retPtr(destroyData(cluster));
        outCluster(cluster);
        o.ret(external2[0]);
        // DestroyData on heap data.
        o.ret(initData(cluster, 8, 16) == cluster);
        outCluster(cluster);
        o.retPtr(destroyData(cluster));
        outCluster(cluster);
        clusterUnlock(cluster); // no-op, must not crash
        outCluster(cluster);
        // LockWrite through a fabricated packet + node.
        // Packet 0x58+: flags0, numClusters2, pipeline8,
        // inputToClusterSlot0x10, slotsContinue0x18,
        // slotClusterRefs0x20, clusters0x28 stride 0x30.
        alignas(8) unsigned char packet[0x58 + 0x30] = {};
        uint32_t inSlots[2] = {0, 0xFFFFFFFFu};
        uint32_t cont[1] = {1};
        alignas(8) unsigned char pipeCluster[0x10] = {};
        ClusterDef clusterDef;
        clusterDef.init("clusterC", 16, 9);
        poke<void*>(pipeCluster, 0, clusterDef.ptr());
        poke<uint32_t>(pipeCluster, 8, 0x55);
        void* slotRefs[1] = {pipeCluster};
        poke<uint16_t>(packet, 2, 1);
        poke<void*>(packet, 0x10, inSlots);
        poke<void*>(packet, 0x18, cont);
        poke<void*>(packet, 0x20, slotRefs);
        unsigned char* pktCluster = packet + 0x28;
        alignas(8) unsigned char node[0x50] = {};
        uint32_t nodeInSlots[2] = {0, 0xFFFFFFFFu};
        void* nodeSlotRefs[1] = {pipeCluster};
        poke<void*>(node, 0x18, nodeSlotRefs);
        poke<void*>(node, 0x30, nodeInSlots);
        // Slot ~0 -> null.
        o.retPtr(lockWrite(packet, 1, node));
        // Fresh cluster slot: clusterRef/attributes filled
        // from slotClusterRefs, flag|8, currentData=data.
        o.ret(initData(pktCluster, 6, 16) == pktCluster);
        poke<void*>(pktCluster, 0x20, nullptr);
        poke<uint32_t>(pktCluster, 0x28, 0);
        void* locked = lockWrite(packet, 0, node);
        o.ret(locked == pktCluster);
        outCluster(pktCluster);
        o.ret(at<void*>(pktCluster, 0x20) == pipeCluster);
        // External data lock: copied to heap, flag&~2|1.
        alignas(8) unsigned char extData[96];
        std::memset(extData, 0x33, sizeof extData);
        o.ret(setExternal(pktCluster, extData, 16, 6) == pktCluster);
        locked = lockWrite(packet, 0, node);
        o.ret(locked == pktCluster);
        outCluster(pktCluster);
        data = at<void*>(pktCluster, 8);
        o.ret(data != extData);
        if (data && data != extData) o.mem(data, 96);
        o.retPtr(destroyData(pktCluster));
        env.close();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_cluster_data");
}

DT_TEST(w22pipe, w22_pipe_cluster_attrs,
        "_Z32RxPipelineNodeGetPipelineClusterP14RxPipelineNodej",
        "_Z38RxPipelineClusterGetCreationAttributesP17RxPipelineCluster",
        "_Z38RxPipelineClusterSetCreationAttributesP17RxPipelineClusterj",
        "_Z22RxClusterGetAttributesP9RxCluster",
        "_Z22RxClusterSetAttributesP9RxClusterj") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using GetPipeClusterFn = void* (*)(void*, uint32_t);
        using GetAttrsFn = uint32_t (*)(void*);
        using SetAttrsFn = void* (*)(void*, uint32_t);
        auto getPipeCluster = s.fn<GetPipeClusterFn>(
            "_Z32RxPipelineNodeGetPipelineClusterP14RxPipelineNodej");
        auto getCreation = s.fn<GetAttrsFn>(
            "_Z38RxPipelineClusterGetCreationAttributesP17RxPipelineCluster");
        auto setCreation = s.fn<SetAttrsFn>(
            "_Z38RxPipelineClusterSetCreationAttributesP17RxPipelineClusterj");
        auto getAttrs = s.fn<GetAttrsFn>("_Z22RxClusterGetAttributesP9RxCluster");
        auto setAttrs = s.fn<SetAttrsFn>("_Z22RxClusterSetAttributesP9RxClusterj");
        alignas(8) unsigned char pipeClusters[3][0x10] = {};
        void* slotRefs[3] = {pipeClusters[0], nullptr,
                             pipeClusters[2]};
        alignas(8) unsigned char node[0x50] = {};
        poke<void*>(node, 0x18, slotRefs);
        for (uint32_t i : {0u, 1u, 2u}) {
            void* pc = getPipeCluster(node, i);
            o.ret(pc == slotRefs[i]);
        }
        // Creation attributes get/set + null paths.
        o.ret((int32_t)getCreation(nullptr));
        o.retPtr(setCreation(nullptr, 5));
        for (uint32_t v : {0u, 1u, 0xDEADBEEFu}) {
            o.ret(setCreation(pipeClusters[0], v) ==
                  pipeClusters[0]);
            o.ret((int32_t)getCreation(pipeClusters[0]));
        }
        // Cluster attributes get/set + null paths.
        alignas(8) unsigned char cluster[0x30] = {};
        o.ret((int32_t)getAttrs(nullptr));
        o.retPtr(setAttrs(nullptr, 5));
        for (uint32_t v : {0u, 7u, 0x12345678u}) {
            o.ret(setAttrs(cluster, v) == cluster);
            o.ret((int32_t)getAttrs(cluster));
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_pipe_cluster_attrs");
}

DT_TEST(w22pipe, w22_pipe_packet,
        "_Z14RxPacketCreateP14RxPipelineNode",
        "_Z16_rxPacketDestroyP8RxPacket",
        "_Z29_rxEmbeddedPacketBetweenNodesP10RxPipelineP14RxPipelineNodej",
        "_Z33_rxEmbeddedPacketBetweenPipelinesP10RxPipelineS0_") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_methodRet = 1;
        PipeEnv env;
        if (!env.open(s)) return o;
        ClusterDef clusterC, clusterD;
        clusterC.init("clusterC", 16, 3);
        clusterD.init("clusterD", 32, 5);
        ClusterDef* oneC[1] = {&clusterC};
        ClusterDef* twoCD[2] = {&clusterC, &clusterD};
        uint32_t reqOpt[1] = {2}, reqReq[1] = {1};
        uint32_t reqOptReq[2] = {2, 1};
        const char* outNames[1] = {"out0"};
        uint32_t allOther[1] = {1};
        NodeDef defA, defB, defC;
        defA.init("nodeA", 2, twoCD, reqOptReq, nullptr, 1,
                  outNames, allOther);
        defB.init("nodeB", 1, oneC, reqReq, nullptr, 0, outNames,
                  allOther);
        defC.init("nodeC", 1, oneC, reqReq, nullptr, 0, outNames,
                  allOther);
        const void* defTable[3] = {defA.ptr(), defB.ptr(),
                                   defC.ptr()};
        const void* clusterTable[2] = {clusterC.ptr(),
                                       clusterD.ptr()};
        using CreateFn = void* (*)();
        using DestroyFn = void (*)(void*);
        using LockFn = void* (*)(void*);
        using AddFragFn = void* (*)(void*, uint32_t*, ...);
        auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
        auto destroy = s.fn<DestroyFn>("_Z18_rxPipelineDestroyP10RxPipeline");
        auto lock = s.fn<LockFn>("_Z14RxPipelineLockP10RxPipeline");
        auto unlock = s.fn<LockFn>("_Z18RxLockedPipeUnlockP10RxPipeline");
        auto addFrag = s.fn<AddFragFn>(
            "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
        auto nodeAt = [&](void* pipe, uint32_t i) -> void* {
            unsigned char* nodes = at<unsigned char*>(pipe, 8);
            return nodes ? nodes + i * 0x50 : nullptr;
        };
        void* pipe = create();
        lock(pipe);
        uint32_t idx = 999;
        addFrag(pipe, &idx, defA.ptr(), defB.ptr(), nullptr);
        unlock(pipe);
        outPipeline(o, static_cast<unsigned char*>(pipe), defTable,
                    3, clusterTable, 2);
        // RxPacketCreate needs _rxExecCtxGlobal.pipeline.
        unsigned char* execCtx = s.data<unsigned char>(
            "_rxExecCtxGlobal");
        if (!execCtx) { env.close(); return o; }
        poke<void*>(execCtx, 0, pipe);
        using PacketCreateFn = void* (*)(void*);
        using PacketDestroyFn = void (*)(void*);
        using BetweenNodesFn = void* (*)(void*, void*, uint32_t);
        using BetweenPipesFn = void* (*)(void*, void*);
        auto packetCreate = s.fn<PacketCreateFn>(
            "_Z14RxPacketCreateP14RxPipelineNode");
        auto packetDestroy = s.fn<PacketDestroyFn>(
            "_Z16_rxPacketDestroyP8RxPacket");
        auto betweenNodes = s.fn<BetweenNodesFn>(
            "_Z29_rxEmbeddedPacketBetweenNodesP10RxPipelineP14RxPipelineNodej");
        auto betweenPipes = s.fn<BetweenPipesFn>(
            "_Z33_rxEmbeddedPacketBetweenPipelinesP10RxPipelineS0_");
        auto outPacket = [&](const unsigned char* pkt) {
            if (!pkt) { o.ret(-1); return; }
            o.ret(at<uint16_t>(pkt, 0));       // flags
            uint32_t numClusters = at<uint16_t>(pkt, 2);
            o.ret((int32_t)numClusters);
            o.ret(at<void*>(pkt, 8) == pipe);
            o.retPtr(at<void*>(pkt, 0x10));
            o.retPtr(at<void*>(pkt, 0x18));
            o.retPtr(at<void*>(pkt, 0x20));
            if (numClusters < 16)
                for (uint32_t i = 0; i < numClusters; ++i) {
                    const unsigned char* cl = pkt + 0x28 + i * 0x30;
                    o.ret(at<uint16_t>(cl, 0));
                    o.ret(at<uint16_t>(cl, 2));
                    o.retPtr(at<void*>(cl, 8));
                    o.ret(at<int32_t>(cl, 0x18));
                    o.ret(at<int32_t>(cl, 0x1C));
                    const unsigned char* pc =
                        at<unsigned char*>(cl, 0x20);
                    o.ret(pc ? ptrIndex(at<void*>(pc, 0),
                                        clusterTable, 2)
                             : -1);
                    o.ret(at<int32_t>(cl, 0x28));
                }
        };
        void* packet = packetCreate(nodeAt(pipe, 0));
        o.retPtr(packet);
        o.ret(packet == at<void*>(pipe, 0x18));
        o.ret(at<int32_t>(pipe, 0x14)); // embeddedState INUSE
        outPacket(static_cast<unsigned char*>(packet));
        // Give cluster 0 heap data, cluster 1 external data,
        // then destroy: heap freed, external kept, fields
        // cleaned, state UNUSED.
        using InitDataFn = void* (*)(void*, uint32_t, uint16_t);
        using SetExternalFn = void* (*)(void*, void*, int32_t,
                                        int32_t);
        auto initData = s.fn<InitDataFn>(
            "_Z23RxClusterInitializeDataP9RxClusterjt");
        auto setExternal = s.fn<SetExternalFn>(
            "_Z24RxClusterSetExternalDataP9RxClusterPvii");
        unsigned char* pkt = static_cast<unsigned char*>(packet);
        uint32_t numClusters = at<uint16_t>(pkt, 2);
        if (numClusters >= 1)
            initData(pkt + 0x28, 4, 16);
        alignas(8) unsigned char extData[64];
        std::memset(extData, 0x66, sizeof extData);
        if (numClusters >= 2)
            setExternal(pkt + 0x28 + 0x30, extData, 16, 4);
        outPacket(pkt);
        packetDestroy(packet);
        o.ret(at<int32_t>(pipe, 0x14)); // UNUSED
        outPacket(pkt);
        o.ret(extData[0]);
        // BetweenNodes: recreate, move A->B via output 0.
        packet = packetCreate(nodeAt(pipe, 0));
        o.retPtr(packet);
        void* next = betweenNodes(pipe, nodeAt(pipe, 0), 0);
        o.ret(next == nodeAt(pipe, 1));
        o.ret(at<int32_t>(pipe, 0x14)); // PENDING
        outPacket(static_cast<unsigned char*>(packet));
        // Output ~0 (B has no outputs): null.
        o.retPtr(betweenNodes(pipe, nodeAt(pipe, 1), 0));
        packetDestroy(packet);
        // BetweenNodes with state < INUSE: returns nodeTo.
        o.ret(betweenNodes(pipe, nodeAt(pipe, 0), 0) ==
              nodeAt(pipe, 1));
        // BetweenPipelines: second pipeline C alone; packet
        // from pipe (A) aligned to C's requirements.
        void* pipe2 = create();
        lock(pipe2);
        idx = 999;
        addFrag(pipe2, &idx, defC.ptr(), nullptr);
        unlock(pipe2);
        poke<void*>(execCtx, 0, pipe);
        packet = packetCreate(nodeAt(pipe, 0));
        o.retPtr(packet);
        betweenPipes(pipe, pipe2);
        o.ret(at<int32_t>(pipe2, 0x14)); // PENDING
        void* packet2 = at<void*>(pipe2, 0x18);
        o.retPtr(packet2);
        if (packet2) {
            const unsigned char* p2 =
                static_cast<const unsigned char*>(packet2);
            o.ret(at<uint16_t>(p2, 0));
            o.ret(at<uint16_t>(p2, 2));
            o.ret(at<void*>(p2, 8) == pipe2);
            uint32_t nc2 = at<uint16_t>(p2, 2);
            if (nc2 < 16)
                for (uint32_t i = 0; i < nc2; ++i) {
                    const unsigned char* cl = p2 + 0x28 + i * 0x30;
                    o.ret(at<uint16_t>(cl, 0));
                    o.retPtr(at<void*>(cl, 8));
                    const unsigned char* pc =
                        at<unsigned char*>(cl, 0x20);
                    o.ret(pc ? ptrIndex(at<void*>(pc, 0),
                                        clusterTable, 2)
                             : -1);
                }
            packetDestroy(packet2);
        }
        // BetweenPipelines with from-state < INUSE: no-op.
        betweenPipes(pipe, pipe2);
        o.ret(at<int32_t>(pipe2, 0x14));
        destroy(pipe2);
        destroy(pipe);
        env.close();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipe_packet");
}

} // namespace wave22_pipe

// ================= rq-texdb: pure/matrix/buffers (51) ===============
namespace wave22_rq {
using namespace wave22;

DT_TEST(w22rq, w22_rq_pure,
        "_Z27dxtSwizzler_GetNativeFormatv",
        "_Z14SetGlobalColorffff",
        "_Z20emu_SetAltRTContrastffffff",
        "_Z22RQVertexAttrFormatToGL23RQVertexAttributeFormat",
        "_Z20GLFactorFromRQFactor13RQBlendFactor",
        "_Z17GLDepthFuncFromRQ11RQDepthFunc",
        "_Z10GLWOFromRQ14RQWindingOrder",
        "_Z16GetGLErrorStringj",
        "_Z11RQGetVendorv",
        "_Z13RQGetRendererv",
        "_Z18GetES2TargetFormatP14RQRenderTarget",
        "_Z15ES2InitTexturesv",
        "_Z14RQ_CheckThreadv",
        "_Z16StartTexdbThreadv",
        "_Z15StopTexdbThreadv",
        "_Z15IsLowSpecDevicev",
        "_Z13GetMaxStoragev") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        // dxtSwizzler_GetNativeFormat: RQCaps[3] -> 0, else
        // RQCaps[4] ? 1 : 4. Plain globals.
        uint8_t* caps = s.data<uint8_t>("RQCaps");
        int32_t* nativeFormat = s.data<int32_t>("NativeFormat");
        if (caps && nativeFormat) {
            uint8_t savedCaps[16];
            std::memcpy(savedCaps, caps, 16);
            int32_t savedNative = *nativeFormat;
            using VoidFn = void (*)();
            auto getNative = s.fn<VoidFn>(
                "_Z27dxtSwizzler_GetNativeFormatv");
            for (int c3 : {0, 1})
                for (int c4 : {0, 1}) {
                    std::memset(caps, 0, 16);
                    caps[3] = (uint8_t)c3;
                    caps[4] = (uint8_t)c4;
                    *nativeFormat = -99;
                    getNative();
                    o.ret(*nativeFormat);
                }
            std::memcpy(caps, savedCaps, 16);
            *nativeFormat = savedNative;
        }
        // SetGlobalColor / emu_SetAltRTContrast over plain
        // float[4] globals + dirty/grading bytes.
        float* globalColor = s.data<float>("GlobalColor");
        uint8_t* colorDirty = s.data<uint8_t>("GlobalColorDirty");
        float* contrastMult = s.data<float>("contrastMult");
        float* contrastAdd = s.data<float>("contrastAdd");
        uint8_t* usingGrading = s.data<uint8_t>("usingGrading");
        if (globalColor && colorDirty && contrastMult &&
            contrastAdd && usingGrading) {
            float savedColor[4], savedMult[4], savedAdd[4];
            std::memcpy(savedColor, globalColor, 16);
            std::memcpy(savedMult, contrastMult, 16);
            std::memcpy(savedAdd, contrastAdd, 16);
            uint8_t savedDirty = *colorDirty;
            uint8_t savedGrading = *usingGrading;
            using SetColorFn = void (*)(float, float, float, float);
            using ContrastFn = void (*)(float, float, float, float,
                                        float, float);
            auto setColor = s.fn<SetColorFn>("_Z14SetGlobalColorffff");
            auto contrast = s.fn<ContrastFn>(
                "_Z20emu_SetAltRTContrastffffff");
            const float nan = std::numeric_limits<float>::quiet_NaN();
            const float cases[][4] = {
                {0, 0, 0, 0}, {1, 0.5f, 0.25f, 1},
                {1, 0.5f, 0.25f, 1}, {-0.0f, 0.5f, 0.25f, 1},
                {nan, 0, 0, 0}, {nan, 0, 0, 0},
            };
            for (auto& cs : cases) {
                *colorDirty = 0;
                setColor(cs[0], cs[1], cs[2], cs[3]);
                o.mem(globalColor, 16);
                o.ret(*colorDirty);
            }
            const float ccases[][6] = {
                {1, 1, 1, 0, 0, 0}, {2, 0.5f, 1.5f, 0.1f, -0.2f, 0.3f},
                {2, 0.5f, 1.5f, 0.1f, -0.2f, 0.3f},
            };
            for (auto& cs : ccases) {
                *usingGrading = 1;
                contrast(cs[0], cs[1], cs[2], cs[3], cs[4], cs[5]);
                o.mem(contrastMult, 16);
                o.mem(contrastAdd, 16);
                o.ret(*usingGrading);
            }
            std::memcpy(globalColor, savedColor, 16);
            std::memcpy(contrastMult, savedMult, 16);
            std::memcpy(contrastAdd, savedAdd, 16);
            *colorDirty = savedDirty;
            *usingGrading = savedGrading;
        }
        // Format conversion tables.
        using TableFn = uint32_t (*)(int32_t);
        auto attrToGL = s.fn<TableFn>(
            "_Z22RQVertexAttrFormatToGL23RQVertexAttributeFormat");
        auto factor = s.fn<TableFn>("_Z20GLFactorFromRQFactor13RQBlendFactor");
        auto depthFunc = s.fn<TableFn>("_Z17GLDepthFuncFromRQ11RQDepthFunc");
        auto winding = s.fn<TableFn>("_Z10GLWOFromRQ14RQWindingOrder");
        for (int32_t i = -2; i <= 12; ++i) {
            o.ret((int32_t)attrToGL(i));
            o.ret((int32_t)factor(i));
            o.ret((int32_t)depthFunc(i));
            o.ret((int32_t)winding(i));
        }
        // GL error strings.
        using ErrStrFn = const char* (*)(uint32_t);
        auto errStr = s.fn<ErrStrFn>("_Z16GetGLErrorStringj");
        for (uint32_t code : {0u, 0x500u, 0x501u, 0x502u, 0x503u,
                              0x504u, 0x505u, 0x506u, 0xFFFFFFFFu}) {
            const char* str = errStr(code);
            o.retPtr(str);
            if (str) o.mem(str, std::strlen(str) + 1);
        }
        // Vendor/renderer plain globals.
        const char** vendor = s.data<const char*>("rqVendor");
        const char** renderer = s.data<const char*>("rqRenderer");
        if (vendor && renderer) {
            const char* savedV = *vendor;
            const char* savedR = *renderer;
            using StrFn = const char* (*)();
            auto getVendor = s.fn<StrFn>("_Z11RQGetVendorv");
            auto getRenderer = s.fn<StrFn>("_Z13RQGetRendererv");
            *vendor = "TestVendor";
            *renderer = "TestRenderer";
            const char* v = getVendor();
            const char* r = getRenderer();
            o.retPtr(v);
            if (v) o.mem(v, std::strlen(v) + 1);
            o.retPtr(r);
            if (r) o.mem(r, std::strlen(r) + 1);
            *vendor = nullptr;
            *renderer = nullptr;
            o.retPtr(getVendor());
            o.retPtr(getRenderer());
            *vendor = savedV;
            *renderer = savedR;
        }
        // GetES2TargetFormat: colorType+8 == 0 (RGB565) -> 2,
        // else 0 (RGBA8888).
        using TargetFmtFn = int32_t (*)(void*);
        auto targetFmt = s.fn<TargetFmtFn>("_Z18GetES2TargetFormatP14RQRenderTarget");
        alignas(8) unsigned char target[0x28] = {};
        for (int32_t colorType : {-1, 0, 1, 2, 99}) {
            poke<int32_t>(target, 8, colorType);
            o.ret(targetFmt(target));
        }
        // ES2InitTextures: es2TexPool+0x18 = 0x400000
        // (IsLowSpecDevice is always false).
        unsigned char* texPool = s.data<unsigned char>("es2TexPool");
        if (texPool) {
            int32_t saved = at<int32_t>(texPool, 0x18);
            poke<int32_t>(texPool, 0x18, -99);
            s.fn<void (*)()>("_Z15ES2InitTexturesv")();
            o.ret(at<int32_t>(texPool, 0x18));
            poke<int32_t>(texPool, 0x18, saved);
        }
        // No-op / constant functions.
        s.fn<void (*)()>("_Z14RQ_CheckThreadv")();
        s.fn<void (*)()>("_Z16StartTexdbThreadv")();
        s.fn<void (*)()>("_Z15StopTexdbThreadv")();
        o.ret(s.fn<int32_t (*)()>("_Z15IsLowSpecDevicev")());
        o.ret((int32_t)s.fn<uint32_t (*)()>("_Z13GetMaxStoragev")());
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_pure");
}

DT_TEST(w22rq, w22_rq_matrix,
        "_ZN8RQMatrixmLERKS_",
        "_ZeqRK8RQMatrixS1_",
        "_ZneRK8RQMatrixS1_") {
    // RQMatrix 0x44: arr[16] + dirty byte at +0x40.
    std::vector<std::array<float, 16>> mats;
    for (int i = 0; i < 6; ++i) {
        std::array<float, 16> m;
        for (auto& v : m) v = c.frand(-3, 3);
        mats.push_back(m);
    }
    std::array<float, 16> ident = {};
    ident[0] = ident[5] = ident[10] = ident[15] = 1.0f;
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using MulFn = void* (*)(void*, const void*);
        using EqFn = bool (*)(const void*, const void*);
        auto mul = s.fn<MulFn>("_ZN8RQMatrixmLERKS_");
        auto eq = s.fn<EqFn>("_ZeqRK8RQMatrixS1_");
        auto ne = s.fn<EqFn>("_ZneRK8RQMatrixS1_");
        auto make = [&](const std::array<float, 16>& arr,
                        uint8_t dirty) {
            alignas(8) static thread_local unsigned char buf[0x44];
            std::memcpy(buf, arr.data(), 64);
            buf[0x40] = dirty;
            buf[0x41] = 0x5A;
            buf[0x42] = 0x5A;
            buf[0x43] = 0x5A;
            return buf;
        };
        // operator==/!= compare arr only (dirty ignored).
        for (size_t i = 0; i < mats.size(); ++i)
            for (size_t j = 0; j < mats.size(); ++j) {
                unsigned char a[0x44], b[0x44];
                std::memcpy(a, mats[i].data(), 64);
                std::memcpy(b, mats[j].data(), 64);
                a[0x40] = 0; b[0x40] = 1;
                o.ret(eq(a, b));
                o.ret(ne(a, b));
            }
        {
            unsigned char a[0x44], b[0x44];
            std::memcpy(a, ident.data(), 64);
            std::memcpy(b, ident.data(), 64);
            a[0x40] = 1; b[0x40] = 0;
            o.ret(eq(a, b));
            o.ret(ne(a, b));
        }
        // operator*=: identity copy path, general product,
        // a *= a.
        for (size_t i = 0; i < mats.size(); ++i)
            for (size_t j = 0; j < mats.size(); ++j) {
                alignas(8) unsigned char a[0x44], b[0x44];
                std::memcpy(a, mats[i].data(), 64);
                std::memcpy(b, mats[j].data(), 64);
                a[0x40] = 0; b[0x40] = 0;
                o.ret(mul(a, b) == a);
                o.mem(a, 64);
                o.ret(a[0x40]);
            }
        for (auto& m : mats) {
            alignas(8) unsigned char a[0x44], id[0x44];
            std::memcpy(a, ident.data(), 64);
            std::memcpy(id, m.data(), 64);
            a[0x40] = 0; id[0x40] = 0;
            o.ret(mul(a, id) == a); // identity *= m copies m
            o.mem(a, 64);
            o.ret(a[0x40]);
            alignas(8) unsigned char self[0x44];
            std::memcpy(self, m.data(), 64);
            self[0x40] = 0;
            o.ret(mul(self, self) == self);
            o.mem(self, 64);
            o.ret(self[0x40]);
        }
        (void)make;
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_matrix");
}

// Producer-side buffer/state cases share statics seeding:
// curBuffer/curState per class, bufferChanged,
// cachedDescription. Objects created by Create are compared
// by defined fields; stream pointers masked.
struct RqStatics {
    void** vertexCur = nullptr;
    void** indexCur = nullptr;
    void** stateCur = nullptr;
    uint8_t* bufferChanged = nullptr;
    unsigned char* cachedDesc = nullptr;
    void* savedVertex = nullptr;
    void* savedIndex = nullptr;
    void* savedState = nullptr;
    uint8_t savedChanged = 0;
    unsigned char savedDesc[0x8C] = {};
    bool init(const Side& s) {
        vertexCur = s.data<void*>("_ZN14RQVertexBuffer9curBufferE");
        indexCur = s.data<void*>("_ZN13RQIndexBuffer9curBufferE");
        stateCur = s.data<void*>("_ZN13RQVertexState8curStateE");
        bufferChanged = s.data<uint8_t>("bufferChanged");
        cachedDesc = s.data<unsigned char>("cachedDescription");
        if (!vertexCur || !indexCur || !stateCur ||
            !bufferChanged || !cachedDesc)
            return false;
        savedVertex = *vertexCur;
        savedIndex = *indexCur;
        savedState = *stateCur;
        savedChanged = *bufferChanged;
        std::memcpy(savedDesc, cachedDesc, 0x8C);
        reset();
        return true;
    }
    void reset() {
        *vertexCur = nullptr;
        *indexCur = nullptr;
        *stateCur = nullptr;
        *bufferChanged = 0;
        std::memset(cachedDesc, 0, 0x8C);
    }
    void restore() {
        if (!vertexCur) return;
        *vertexCur = savedVertex;
        *indexCur = savedIndex;
        *stateCur = savedState;
        *bufferChanged = savedChanged;
        std::memcpy(cachedDesc, savedDesc, 0x8C);
    }
};

DT_TEST(w22rq, w22_rq_vertex_buffer,
        "_ZN14RQVertexBuffer6CreateEPKvj",
        "_ZN14RQVertexBuffer6UpdateEPKvj",
        "_ZN14RQVertexBuffer3SetEPS_",
        "_ZN14RQVertexBuffer3SetEPKvjPFvvE",
        "_ZN14RQVertexBuffer6DeleteEPS_",
        "_ZN14RQVertexBuffer7SetSafeEv") {
    std::vector<uint8_t> data(256);
    fillRand(c, data.data(), data.size());
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        SideQueue sq;
        if (!sq.install(c, revSide)) return o;
        RqStatics st;
        if (!st.init(s)) { sq.uninstall(); return o; }
        using CreateFn = void* (*)(const void*, uint32_t);
        using UpdateFn = void (*)(void*, const void*, uint32_t);
        using SetBufFn = void (*)(void*);
        using SetDataFn = void (*)(const void*, uint32_t, void*);
        using DeleteFn = void (*)(void*);
        auto create = s.fn<CreateFn>("_ZN14RQVertexBuffer6CreateEPKvj");
        auto update = s.fn<UpdateFn>("_ZN14RQVertexBuffer6UpdateEPKvj");
        auto setBuf = s.fn<SetBufFn>("_ZN14RQVertexBuffer3SetEPS_");
        auto setData = s.fn<SetDataFn>(
            "_ZN14RQVertexBuffer3SetEPKvjPFvvE");
        auto deleteBuf = s.fn<DeleteFn>("_ZN14RQVertexBuffer6DeleteEPS_");
        auto setSafe = s.fn<void (*)()>("_ZN14RQVertexBuffer7SetSafeEv");
        // ES2VertexBuffer 0x10: vptr0, size+8, bufferId+0xC.
        void* vb = create(data.data(), 64);
        o.retPtr(vb);
        o.ret(*st.vertexCur == vb);
        o.ret(*st.bufferChanged);
        if (vb) {
            o.retPtr(at<void*>(vb, 0));
            o.ret(at<int32_t>(vb, 8));
            o.ret(at<int32_t>(vb, 0xC));
        }
        sq.into(o, vb);
        // Update same buffer (Set early-return path inside).
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        update(vb, data.data() + 64, 32);
        o.ret(*st.vertexCur == vb);
        sq.into(o, vb);
        // Update with size 0: no data block queued.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        update(vb, data.data(), 0);
        sq.into(o, vb);
        // Second buffer, Set switches + bufferChanged.
        void* vb2 = create(data.data(), 16);
        o.retPtr(vb2);
        o.ret(*st.vertexCur == vb2);
        *st.bufferChanged = 0;
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setBuf(vb);
        o.ret(*st.vertexCur == vb);
        o.ret(*st.bufferChanged);
        sq.into(o, vb, vb2);
        // Set same again: early return, no queue bytes.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        *st.bufferChanged = 0;
        setBuf(vb);
        o.ret(*st.bufferChanged);
        sq.into(o, vb);
        // Set(nullptr data path): Set(data,size,nullptr).
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        *st.bufferChanged = 0;
        setData(data.data(), 48, nullptr);
        o.retPtr(*st.vertexCur);
        o.ret(*st.bufferChanged);
        sq.into(o, vb);
        // Set(data,size,callback): callback invoked instead
        // of copying; stream identical if callback does not
        // advance the cursor. INFERENSI: callback is expected
        // to queue the data itself in the real producer.
        static int g_cbCalls;
        g_cbCalls = 0;
        auto cb = +[]() { ++g_cbCalls; };
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setData(data.data(), 48, (void*)cb);
        o.ret(g_cbCalls);
        sq.into(o, vb);
        // Set(data,0,nullptr): align-only data block.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setData(data.data(), 0, nullptr);
        sq.into(o, vb);
        // Delete current / non-current / nullptr quirk.
        setBuf(vb2);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteBuf(vb2);
        o.retPtr(*st.vertexCur);
        sq.into(o, vb2);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteBuf(vb);
        sq.into(o, vb);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteBuf(nullptr);
        sq.into(o);
        // SetSafe: seed CPU buffer statics.
        void** curCPU = s.data<void*>(
            "_ZN15ES2VertexBuffer12curCPUBufferE");
        uint32_t* curSize = s.data<uint32_t>(
            "_ZN15ES2VertexBuffer10curCPUSizeE");
        void** safeCPU = s.data<void*>(
            "_ZN15ES2VertexBuffer13safeCPUBufferE");
        uint32_t* safeSize = s.data<uint32_t>(
            "_ZN15ES2VertexBuffer11safeCPUSizeE");
        if (curCPU && curSize && safeCPU && safeSize) {
            void* savedCur = *curCPU;
            uint32_t savedCurSize = *curSize;
            void* savedSafe = *safeCPU;
            uint32_t savedSafeSize = *safeSize;
            std::vector<uint8_t> cpu(data.begin(), data.begin() + 100);
            *curCPU = cpu.data();
            *curSize = 100;
            *safeCPU = nullptr;
            *safeSize = 0;
            setSafe();
            o.ret(*safeSize);
            o.ret(*curCPU == *safeCPU);
            if (*safeCPU) o.mem(*safeCPU, 100);
            // Grow: cur bigger than safe capacity.
            std::vector<uint8_t> cpu2(data.begin(), data.end());
            *curCPU = cpu2.data();
            *curSize = 256;
            setSafe();
            o.ret(*safeSize);
            o.ret(*curCPU == *safeCPU);
            if (*safeCPU) o.mem(*safeCPU, 256);
            // No shrink when safe is big enough.
            *curCPU = cpu.data();
            *curSize = 10;
            void* safeBefore = *safeCPU;
            setSafe();
            o.ret(*safeSize);
            o.ret(*safeCPU == safeBefore);
            if (*safeCPU) o.mem(*safeCPU, 10);
            // Null cur: no-op.
            *curCPU = nullptr;
            setSafe();
            o.ret(*safeSize);
            std::free(*safeCPU);
            *curCPU = savedCur;
            *curSize = savedCurSize;
            *safeCPU = savedSafe;
            *safeSize = savedSafeSize;
        }
        st.restore();
        sq.uninstall();
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_vertex_buffer");
}

DT_TEST(w22rq, w22_rq_index_buffer,
        "_ZN13RQIndexBuffer6CreateE19RQIndexBufferFormatPKvj",
        "_ZN13RQIndexBuffer6UpdateEPKvj",
        "_ZN13RQIndexBuffer3SetEPS_",
        "_ZN13RQIndexBuffer3SetEPKvj",
        "_ZN13RQIndexBuffer6DeleteEPS_",
        "_ZN13RQIndexBuffer7SetSafeEv") {
    std::vector<uint8_t> data(256 + 8);
    fillRand(c, data.data(), data.size());
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        SideQueue sq;
        if (!sq.install(c, revSide)) return o;
        RqStatics st;
        if (!st.init(s)) { sq.uninstall(); return o; }
        using CreateFn = void* (*)(int32_t, const void*, uint32_t);
        using UpdateFn = void (*)(void*, const void*, uint32_t);
        using SetBufFn = void (*)(void*);
        using SetDataFn = void (*)(const void*, uint32_t);
        using DeleteFn = void (*)(void*);
        auto create = s.fn<CreateFn>(
            "_ZN13RQIndexBuffer6CreateE19RQIndexBufferFormatPKvj");
        auto update = s.fn<UpdateFn>("_ZN13RQIndexBuffer6UpdateEPKvj");
        auto setBuf = s.fn<SetBufFn>("_ZN13RQIndexBuffer3SetEPS_");
        auto setData = s.fn<SetDataFn>("_ZN13RQIndexBuffer3SetEPKvj");
        auto deleteBuf = s.fn<DeleteFn>("_ZN13RQIndexBuffer6DeleteEPS_");
        auto setSafe = s.fn<void (*)()>("_ZN13RQIndexBuffer7SetSafeEv");
        // ES2IndexBuffer 0x18: vptr0, format+8, size+0xC,
        // bufferId+0x10. Update copies Align4(size) bytes.
        void* ib = create(1, data.data(), 63);
        o.retPtr(ib);
        o.ret(*st.indexCur == ib);
        if (ib) {
            o.retPtr(at<void*>(ib, 0));
            o.ret(at<int32_t>(ib, 8));
            o.ret(at<int32_t>(ib, 0xC));
            o.ret(at<int32_t>(ib, 0x10));
        }
        sq.into(o, ib);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        update(ib, data.data() + 64, 30);
        sq.into(o, ib);
        void* ib2 = create(0, data.data(), 16);
        o.retPtr(ib2);
        o.ret(*st.indexCur == ib2);
        if (ib2) o.ret(at<int32_t>(ib2, 8));
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        *st.bufferChanged = 0;
        setBuf(ib);
        o.ret(*st.indexCur == ib);
        o.ret(*st.bufferChanged); // index Set does not touch it
        sq.into(o, ib, ib2);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setBuf(ib); // same: early return
        sq.into(o, ib);
        // Set(data,size): copies only size bytes.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setData(data.data(), 30);
        o.retPtr(*st.indexCur);
        sq.into(o, ib);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setData(data.data(), 0);
        sq.into(o, ib);
        // Delete current / nullptr quirk.
        setBuf(ib2);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteBuf(ib2);
        o.retPtr(*st.indexCur);
        sq.into(o, ib2);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteBuf(nullptr);
        sq.into(o);
        // SetSafe (magic-multiply growth).
        void** curCPU = s.data<void*>(
            "_ZN14ES2IndexBuffer12curCPUBufferE");
        uint32_t* curSize = s.data<uint32_t>(
            "_ZN14ES2IndexBuffer10curCPUSizeE");
        void** safeCPU = s.data<void*>(
            "_ZN14ES2IndexBuffer13safeCPUBufferE");
        uint32_t* safeSize = s.data<uint32_t>(
            "_ZN14ES2IndexBuffer11safeCPUSizeE");
        if (curCPU && curSize && safeCPU && safeSize) {
            void* savedCur = *curCPU;
            uint32_t savedCurSize = *curSize;
            void* savedSafe = *safeCPU;
            uint32_t savedSafeSize = *safeSize;
            std::vector<uint8_t> cpu(data.begin(), data.begin() + 99);
            *curCPU = cpu.data();
            *curSize = 99;
            *safeCPU = nullptr;
            *safeSize = 0;
            setSafe();
            o.ret(*safeSize);
            o.ret(*curCPU == *safeCPU);
            if (*safeCPU) o.mem(*safeCPU, 99);
            *curCPU = nullptr;
            setSafe();
            o.ret(*safeSize);
            std::free(*safeCPU);
            *curCPU = savedCur;
            *curSize = savedCurSize;
            *safeCPU = savedSafe;
            *safeSize = savedSafeSize;
        }
        st.restore();
        sq.uninstall();
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_index_buffer");
}

DT_TEST(w22rq, w22_rq_vertex_state,
        "_ZN13RQVertexState6CreateEP14RQVertexBufferP13RQIndexBufferP25RQVertexBufferDescription",
        "_ZN13RQVertexState5ApplyEPS_",
        "_ZN13RQVertexState6DeleteEPS_",
        "_Z16RQSetDescriptionRK25RQVertexBufferDescription") {
    std::vector<uint8_t> desc(0x8C), desc2(0x8C);
    fillRand(c, desc.data(), desc.size());
    fillRand(c, desc2.data(), desc2.size());
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        SideQueue sq;
        if (!sq.install(c, revSide)) return o;
        RqStatics st;
        if (!st.init(s)) { sq.uninstall(); return o; }
        using CreateFn = void* (*)(void*, void*, const void*);
        using ApplyFn = void (*)(void*);
        using DeleteFn = void (*)(void*);
        using SetDescFn = void (*)(const void*);
        auto create = s.fn<CreateFn>(
            "_ZN13RQVertexState6CreateEP14RQVertexBufferP13RQIndexBufferP25RQVertexBufferDescription");
        auto apply = s.fn<ApplyFn>("_ZN13RQVertexState5ApplyEPS_");
        auto deleteState = s.fn<DeleteFn>("_ZN13RQVertexState6DeleteEPS_");
        auto setDesc = s.fn<SetDescFn>(
            "_Z16RQSetDescriptionRK25RQVertexBufferDescription");
        alignas(8) unsigned char vbSentinel[0x10] = {};
        alignas(8) unsigned char ibSentinel[0x18] = {};
        // ES2VertexState 0x10: vptr0, vaoId+8.
        void* state = create(vbSentinel, ibSentinel, desc.data());
        o.retPtr(state);
        o.retPtr(*st.stateCur); // Create does not apply
        if (state) {
            o.retPtr(at<void*>(state, 0));
            o.ret(at<int32_t>(state, 8));
        }
        sq.into(o, state, vbSentinel, ibSentinel);
        // Apply: curState set, cachedDescription+4 = 0xFFFF,
        // curBuffers poisoned to (void*)-1.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        std::memset(st.cachedDesc, 0x5A, 0x8C);
        apply(state);
        o.ret(*st.stateCur == state);
        o.ret(at<uint32_t>(st.cachedDesc, 4));
        o.ret(*st.vertexCur == (void*)(intptr_t)-1);
        o.ret(*st.indexCur == (void*)(intptr_t)-1);
        sq.into(o, state);
        // Apply same: early return.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        apply(state);
        sq.into(o, state);
        // Apply nullptr.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        apply(nullptr);
        o.retPtr(*st.stateCur);
        sq.into(o, state);
        // RQSetDescription: changed / unchanged / bufferChanged.
        st.reset();
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setDesc(desc.data());
        o.ret(*st.bufferChanged);
        o.mem(st.cachedDesc, 0x8C);
        sq.into(o);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setDesc(desc.data()); // same + unchanged: no queue
        sq.into(o);
        *st.bufferChanged = 1;
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setDesc(desc.data()); // same but bufferChanged
        o.ret(*st.bufferChanged);
        sq.into(o);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setDesc(desc2.data());
        o.mem(st.cachedDesc, 0x8C);
        sq.into(o);
        // SetDescription with a state applied: unapplies first.
        apply(state);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        setDesc(desc.data());
        o.retPtr(*st.stateCur);
        sq.into(o, state);
        // Delete current state (unapply + delete opcode),
        // Delete nullptr quirk leaves curState.
        apply(state);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteState(state);
        o.retPtr(*st.stateCur);
        sq.into(o, state);
        apply(state);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteState(nullptr);
        o.ret(*st.stateCur == state);
        sq.into(o, state);
        st.restore();
        sq.uninstall();
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_vertex_state");
}

// Handler-side commands: payload starts after the opcode,
// handler receives char*& into the payload.
int g_deleteCalls = 0;
void* g_deleteThis = nullptr;
int32_t deleteStubD2(void* self) { return 0; }
void deleteStubD0(void* self) {
    ++g_deleteCalls;
    g_deleteThis = self;
    std::free(self);
}

DT_TEST(w22rq, w22_rq_handlers,
        "_Z28RQ_Command_rqVertexBufferCPURPc",
        "_Z27RQ_Command_rqIndexBufferCPURPc",
        "_Z30RQ_Command_rqVertexStateCreateRPc",
        "_Z29RQ_Command_rqVertexStateApplyRPc",
        "_Z30RQ_Command_rqVertexStateDeleteRPc",
        "_Z26RQ_Command_rqSelectTextureRPc",
        "_Z17RQ_Command_rqFreeRPc",
        "_Z17RQ_Command_rqCopyRPc") {
    std::vector<uint8_t> payloadData(128);
    fillRand(c, payloadData.data(), payloadData.size());
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using HandlerFn = void (*)(char*&);
        auto vertexCPU = s.fn<HandlerFn>(
            "_Z28RQ_Command_rqVertexBufferCPURPc");
        auto indexCPU = s.fn<HandlerFn>(
            "_Z27RQ_Command_rqIndexBufferCPURPc");
        auto stateCreate = s.fn<HandlerFn>(
            "_Z30RQ_Command_rqVertexStateCreateRPc");
        auto stateApply = s.fn<HandlerFn>(
            "_Z29RQ_Command_rqVertexStateApplyRPc");
        auto stateDelete = s.fn<HandlerFn>(
            "_Z30RQ_Command_rqVertexStateDeleteRPc");
        auto selectTexture = s.fn<HandlerFn>(
            "_Z26RQ_Command_rqSelectTextureRPc");
        auto rqFree = s.fn<HandlerFn>("_Z17RQ_Command_rqFreeRPc");
        auto rqCopy = s.fn<HandlerFn>("_Z17RQ_Command_rqCopyRPc");
        alignas(16) unsigned char buf[0x400];
        auto cpuCase = [&](HandlerFn handler, const char* curName,
                           const char* sizeName, uint32_t size,
                           int payloadOff) {
            std::memset(buf, 0xA5, sizeof buf);
            unsigned char* payload = buf + payloadOff;
            poke<uint32_t>(payload, 0, size);
            // Data at align8(payload+11); fill it.
            uintptr_t dataAddr =
                (reinterpret_cast<uintptr_t>(payload) + 11) &
                ~uintptr_t(7);
            std::memcpy((void*)dataAddr, payloadData.data(),
                        size < 128 ? size : 128);
            void** cur = s.data<void*>(curName);
            uint32_t* curSize = s.data<uint32_t>(sizeName);
            if (!cur || !curSize) return;
            void* savedCur = *cur;
            uint32_t savedSize = *curSize;
            char* p = reinterpret_cast<char*>(payload);
            handler(p);
            o.ret((int32_t)(p - reinterpret_cast<char*>(payload)));
            o.ret((int32_t)((unsigned char*)*cur - buf));
            o.ret((int32_t)*curSize);
            if (*cur && size > 0 && size <= 128)
                o.mem(*cur, size);
            *cur = savedCur;
            *curSize = savedSize;
        };
        for (uint32_t size : {0u, 1u, 7u, 8u, 63u, 64u, 100u})
            for (int off : {0, 4})
                cpuCase(vertexCPU,
                        "_ZN15ES2VertexBuffer12curCPUBufferE",
                        "_ZN15ES2VertexBuffer10curCPUSizeE", size, off);
        for (uint32_t size : {0u, 5u, 64u})
            cpuCase(indexCPU, "_ZN14ES2IndexBuffer12curCPUBufferE",
                    "_ZN14ES2IndexBuffer10curCPUSizeE", size, 0);
        // VertexStateCreate/Apply: cursor advance only.
        for (HandlerFn handler : {stateCreate, stateApply}) {
            std::memset(buf, 0xA5, sizeof buf);
            char* p = reinterpret_cast<char*>(buf);
            handler(p);
            o.ret((int32_t)(p - reinterpret_cast<char*>(buf)));
        }
        // VertexStateDelete: delete through fake vtable
        // (slot1 = deleting dtor recording stub).
        {
            void* vtable[2] = {(void*)&deleteStubD2,
                               (void*)&deleteStubD0};
            void* obj = std::malloc(0x10);
            poke<void*>(obj, 0, vtable);
            std::memset(buf, 0xA5, sizeof buf);
            poke<void*>(buf, 0, obj);
            g_deleteCalls = 0;
            g_deleteThis = nullptr;
            char* p = reinterpret_cast<char*>(buf);
            stateDelete(p);
            o.ret((int32_t)(p - reinterpret_cast<char*>(buf)));
            o.ret(g_deleteCalls);
            o.ret(g_deleteThis == obj);
        }
        // SelectTexture: activeTextures[stage] = texID at
        // tex+0x30, stage < 3.
        uint32_t* active = s.data<uint32_t>(
            "_ZN10ES2Texture14activeTexturesE");
        if (active) {
            uint32_t savedActive[3];
            std::memcpy(savedActive, active, 12);
            alignas(8) unsigned char tex[0x38] = {};
            poke<uint32_t>(tex, 0x30, 0xABCD);
            for (int32_t stage : {0, 1, 2}) {
                active[0] = active[1] = active[2] = 0x1111;
                std::memset(buf, 0xA5, sizeof buf);
                poke<void*>(buf, 0, tex);
                poke<int32_t>(buf, 8, stage);
                char* p = reinterpret_cast<char*>(buf);
                selectTexture(p);
                o.ret((int32_t)(p - reinterpret_cast<char*>(buf)));
                o.mem(active, 12);
            }
            std::memcpy(active, savedActive, 12);
        }
        // rqFree: frees the payload pointer.
        {
            void* victim = std::malloc(32);
            std::memset(buf, 0xA5, sizeof buf);
            poke<void*>(buf, 0, victim);
            char* p = reinterpret_cast<char*>(buf);
            rqFree(p);
            o.ret((int32_t)(p - reinterpret_cast<char*>(buf)));
        }
        // rqCopy: dst/src/size at +0/+8/+16, cursor +20.
        {
            alignas(8) unsigned char dst[64];
            std::memset(dst, 0x5A, sizeof dst);
            std::memset(buf, 0xA5, sizeof buf);
            poke<void*>(buf, 0, dst);
            poke<const void*>(buf, 8, payloadData.data());
            poke<uint32_t>(buf, 16, 40);
            char* p = reinterpret_cast<char*>(buf);
            rqCopy(p);
            o.ret((int32_t)(p - reinterpret_cast<char*>(buf)));
            o.mem(dst, sizeof dst);
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_handlers");
}

DT_TEST(w22rq, w22_rq_dtors,
        "_ZN14RQVertexBufferD2Ev",
        "_ZN15ES2VertexBufferD0Ev",
        "_ZN13RQIndexBufferD2Ev",
        "_ZN14ES2IndexBufferD0Ev",
        "_ZN13RQVertexStateD2Ev",
        "_ZN14ES2VertexStateD0Ev",
        "_ZN9RQTextureD2Ev") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using DtorFn = void (*)(void*);
        // Base D2 dtors are bare ret: sentinel this unchanged.
        const char* d2Names[4] = {
            "_ZN14RQVertexBufferD2Ev",
            "_ZN13RQIndexBufferD2Ev",
            "_ZN13RQVertexStateD2Ev",
            "_ZN9RQTextureD2Ev",
        };
        for (const char* name : d2Names) {
            auto dtor = s.fn<DtorFn>(name);
            alignas(8) unsigned char obj[0x38];
            std::memset(obj, 0x5A, sizeof obj);
            dtor(obj);
            o.mem(obj, sizeof obj);
        }
        // ES2 D0 deleting dtors: operator delete on a malloc'd
        // object (no crash, nothing else observable).
        const char* d0Names[3] = {
            "_ZN15ES2VertexBufferD0Ev",
            "_ZN14ES2IndexBufferD0Ev",
            "_ZN14ES2VertexStateD0Ev",
        };
        for (const char* name : d0Names) {
            auto dtor = s.fn<DtorFn>(name);
            void* obj = std::malloc(0x38);
            std::memset(obj, 0x5A, 0x38);
            dtor(obj);
            o.ret(1);
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_dtors");
}

} // namespace wave22_rq

// ================= rq-texdb: texture/target/shader (18) =============
namespace wave22_rq2 {
using namespace wave22;
using wave22_rq::RqStatics;

DT_TEST(w22rq, w22_rq_texture_target,
        "_ZN9RQTexture6CreateE15RQTextureFormatjjb",
        "_ZN9RQTexture6DeleteEPS_",
        "_ZN14RQRenderTarget6CreateEjj17RQTargetColorType17RQTargetDepthType",
        "_ZN14RQRenderTarget6CreateEjj17RQTargetColorTypePS_",
        "_ZN14RQRenderTarget6SelectEPS_b",
        "_ZN14RQRenderTarget6DeleteEPS_",
        "_ZN14RQRenderTarget8ViewportEiijj",
        "_ZN14RQRenderTarget5ClearEjPffi") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        SideQueue sq;
        if (!sq.install(c, revSide)) return o;
        using TexCreateFn = void* (*)(int32_t, uint32_t, uint32_t,
                                      bool);
        using TexDeleteFn = void (*)(void*);
        using TargetCreateFn = void* (*)(uint32_t, uint32_t,
                                         int32_t, int32_t);
        using TargetCreateSharedFn = void* (*)(uint32_t, uint32_t,
                                               int32_t, void*);
        using TargetSelectFn = void (*)(void*, bool);
        using TargetDeleteFn = void (*)(void*);
        using ViewportFn = void (*)(int32_t, int32_t, uint32_t,
                                    uint32_t);
        using ClearFn = void (*)(uint32_t, const float*, float,
                                 int32_t);
        auto texCreate = s.fn<TexCreateFn>(
            "_ZN9RQTexture6CreateE15RQTextureFormatjjb");
        auto texDelete = s.fn<TexDeleteFn>("_ZN9RQTexture6DeleteEPS_");
        auto targetCreate = s.fn<TargetCreateFn>(
            "_ZN14RQRenderTarget6CreateEjj17RQTargetColorType17RQTargetDepthType");
        auto targetCreateShared = s.fn<TargetCreateSharedFn>(
            "_ZN14RQRenderTarget6CreateEjj17RQTargetColorTypePS_");
        auto targetSelect = s.fn<TargetSelectFn>(
            "_ZN14RQRenderTarget6SelectEPS_b");
        auto targetDelete = s.fn<TargetDeleteFn>(
            "_ZN14RQRenderTarget6DeleteEPS_");
        auto viewport = s.fn<ViewportFn>(
            "_ZN14RQRenderTarget8ViewportEiijj");
        auto clear = s.fn<ClearFn>("_ZN14RQRenderTarget5ClearEjPffi");
        // RQTexture 0x30 / ES2Texture 0x38: vptr0, width8,
        // height0xC, hasMips0x10, format0x14, xWrap0x18,
        // yWrap0x1C, mipMode0x20, anisoMode0x24, target0x28,
        // texID0x30. Pad after hasMips uninitialised.
        auto outTex = [&](const unsigned char* tex) {
            if (!tex) { o.ret(-1); return; }
            o.retPtr(at<void*>(tex, 0));
            o.ret(at<int32_t>(tex, 8));
            o.ret(at<int32_t>(tex, 0xC));
            o.ret(tex[0x10]);
            o.ret(at<int32_t>(tex, 0x14));
            o.ret(at<int32_t>(tex, 0x18));
            o.ret(at<int32_t>(tex, 0x1C));
            o.ret(at<int32_t>(tex, 0x20));
            o.ret(at<int32_t>(tex, 0x24));
            o.retPtr(at<void*>(tex, 0x28));
            o.ret(at<int32_t>(tex, 0x30));
        };
        void* tex = texCreate(0, 64, 32, true);
        o.retPtr(tex);
        outTex(static_cast<unsigned char*>(tex));
        sq.into(o, tex);
        void* tex2 = texCreate(7, 128, 128, false);
        o.retPtr(tex2);
        outTex(static_cast<unsigned char*>(tex2));
        // Delete: clears selected[4] slots equal to tex.
        void** selected = s.data<void*>("_ZN9RQTexture8selectedE");
        if (selected) {
            void* savedSel[4];
            std::memcpy(savedSel, selected, 32);
            selected[0] = tex;
            selected[1] = tex2;
            selected[2] = tex;
            selected[3] = nullptr;
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            texDelete(tex);
            o.retPtr(selected[0]);
            o.ret(selected[1] == tex2);
            o.retPtr(selected[2]);
            o.retPtr(selected[3]);
            sq.into(o, tex);
            std::memcpy(selected, savedSel, 32);
        }
        // RenderTarget 0x18 / ES2 0x28: targetTexture0,
        // colorType8, depthType0xC, sharedDepth0x10,
        // colorBuffer0x18, depthBuffer0x1C, frameBuffer0x20.
        auto outTarget = [&](const unsigned char* target) {
            if (!target) { o.ret(-1); return; }
            const unsigned char* tex =
                at<unsigned char*>(target, 0);
            o.retPtr(tex);
            o.ret(at<int32_t>(target, 8));
            o.ret(at<int32_t>(target, 0xC));
            o.retPtr(at<void*>(target, 0x10));
            o.ret(at<int32_t>(target, 0x18));
            o.ret(at<int32_t>(target, 0x1C));
            o.ret(at<int32_t>(target, 0x20));
            if (tex) {
                outTex(tex);
                o.ret(at<void*>(tex, 0x28) == target);
            }
        };
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        void* target = targetCreate(256, 256, 0, 1);
        o.retPtr(target);
        outTarget(static_cast<unsigned char*>(target));
        void* targetTex = target ? at<void*>(target, 0) : nullptr;
        sq.into(o, target, targetTex);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        void* target2 = targetCreate(320, 240, 1, 0);
        o.retPtr(target2);
        outTarget(static_cast<unsigned char*>(target2));
        void* target2Tex = target2 ? at<void*>(target2, 0) : nullptr;
        sq.into(o, target2, target2Tex);
        // Shared-depth create: depthType copied from shared.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        void* target3 = targetCreateShared(64, 64, 1, target);
        o.retPtr(target3);
        outTarget(static_cast<unsigned char*>(target3));
        o.ret(target3 &&
              at<void*>(target3, 0x10) == target);
        void* target3Tex = target3 ? at<void*>(target3, 0) : nullptr;
        sq.into(o, target3, target3Tex, target);
        // Select: same+!force early return; square target
        // cull=1, non-square cull=0 (opcode 38 payload).
        void** targetSelected = s.data<void*>(
            "_ZN14RQRenderTarget8selectedE");
        if (targetSelected) {
            void* savedSel = *targetSelected;
            *targetSelected = nullptr;
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetSelect(target, false);
            o.ret(*targetSelected == target);
            sq.into(o, target);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetSelect(target, false); // same, no force
            sq.into(o, target);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetSelect(target, true); // forced reselect
            sq.into(o, target);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetSelect(target2, false);
            o.ret(*targetSelected == target2);
            sq.into(o, target2);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetSelect(nullptr, false);
            o.retPtr(*targetSelected);
            sq.into(o);
            // Delete selected / non-selected / nullptr quirk.
            *targetSelected = target;
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetDelete(target);
            o.retPtr(*targetSelected);
            sq.into(o, target);
            *targetSelected = target2;
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetDelete(target3);
            o.ret(*targetSelected == target2);
            sq.into(o, target3);
            *targetSelected = nullptr;
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            targetDelete(nullptr);
            sq.into(o);
            *targetSelected = savedSel;
        }
        // Viewport / Clear enqueue-only.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        viewport(1, 2, 640, 480);
        viewport(-5, -6, 0, 0);
        const float color[4] = {0.25f, 0.5f, 0.75f, 1.0f};
        clear(7, color, 0.5f, 3);
        clear(0, color, 1.0f, 0);
        sq.into(o);
        sq.uninstall();
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_texture_target");
}

// ES2Shader 0x3F8: vptr0, vBindings[24] stride 0x1C +0x008,
// mBindings[4] stride 0x4C +0x2A8, bonesLocation+0x3D8,
// pixelShader+0x3DC, ownsPixelShader+0x3E0, vertexShader
// +0x3E4, ownsVertexShader+0x3E8, fullProgram+0x3EC,
// flags+0x3F0. VectorBinding: uniformID0, isDirty4,
// value+8 (4 float), numVals+0x18. MatrixBinding:
// uniformID0, isDirty4, value+8 (RQMatrix 0x44).
void seedShader(unsigned char* shader) {
    std::memset(shader, 0, 0x3F8);
    for (int i = 0; i < 24; ++i) {
        unsigned char* b = shader + 0x008 + i * 0x1C;
        poke<int32_t>(b, 0, -2);
        b[4] = 1;
        float v[4] = {1, 1, 1, 1};
        std::memcpy(b + 8, v, 16);
        poke<int32_t>(b, 0x18, 4);
    }
    for (int i = 0; i < 4; ++i) {
        unsigned char* b = shader + 0x2A8 + i * 0x4C;
        poke<int32_t>(b, 0, -2);
        b[4] = 1;
        float* arr = reinterpret_cast<float*>(b + 8);
        for (int j = 0; j < 16; ++j) arr[j] = (j % 5 == 0) ? 1 : 0;
        b[8 + 0x40] = 0;
    }
}
void outShaderBindings(Out& o, const unsigned char* shader) {
    for (int i = 0; i < 24; ++i) {
        const unsigned char* b = shader + 0x008 + i * 0x1C;
        o.ret(at<int32_t>(b, 0));
        o.ret(b[4]);
        o.mem(b + 8, 16);
        o.ret(at<int32_t>(b, 0x18));
    }
    for (int i = 0; i < 4; ++i) {
        const unsigned char* b = shader + 0x2A8 + i * 0x4C;
        o.ret(at<int32_t>(b, 0));
        o.ret(b[4]);
        o.mem(b + 8, 64);
        o.ret(b[8 + 0x40]);
    }
    o.ret(at<int32_t>(shader, 0x3D8));
    o.ret(at<int32_t>(shader, 0x3DC));
    o.ret(shader[0x3E0]);
    o.ret(at<int32_t>(shader, 0x3E4));
    o.ret(shader[0x3E8]);
    o.ret(at<int32_t>(shader, 0x3EC));
    o.ret(at<int32_t>(shader, 0x3F0));
}

int g_shaderSelectCalls = 0;
void shaderSelectStub(void* self) { ++g_shaderSelectCalls; }

DT_TEST(w22rq, w22_rq_shader,
        "_ZN16ES2VectorBinding5ApplyEj",
        "_ZN9ES2Shader6SelectEv",
        "_ZN9ES2Shader16SetBonesConstantEiPKf",
        "_Z14RQCreateShaderPKcS0_j",
        "_Z14RQDeleteShaderP8RQShader",
        "_Z13RQDrawIndexedP8RQShader10RQDrawModejPv") {
    std::vector<float> bones(16 * 4);
    for (auto& v : bones) v = c.frand(-2, 2);
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        SideQueue sq;
        if (!sq.install(c, revSide)) return o;
        using ApplyFn = void (*)(void*, uint32_t);
        using SelectFn = void (*)(void*);
        using BonesFn = void (*)(void*, int32_t, const float*);
        using CreateShaderFn = void* (*)(const char*, const char*,
                                         uint32_t);
        using DeleteShaderFn = void (*)(void*);
        using DrawFn = void (*)(void*, int32_t, uint32_t, void*);
        auto apply = s.fn<ApplyFn>("_ZN16ES2VectorBinding5ApplyEj");
        auto select = s.fn<SelectFn>("_ZN9ES2Shader6SelectEv");
        auto setBones = s.fn<BonesFn>(
            "_ZN9ES2Shader16SetBonesConstantEiPKf");
        auto createShader = s.fn<CreateShaderFn>(
            "_Z14RQCreateShaderPKcS0_j");
        auto deleteShader = s.fn<DeleteShaderFn>(
            "_Z14RQDeleteShaderP8RQShader");
        auto drawIndexed = s.fn<DrawFn>(
            "_Z13RQDrawIndexedP8RQShader10RQDrawModejPv");
        // VectorBinding::Apply per numVals, dirty/uniformID
        // gates. No reserve/commit: cursor only.
        for (int32_t numVals : {0, 1, 2, 3, 4, 5}) {
            alignas(8) unsigned char binding[0x1C] = {};
            poke<int32_t>(binding, 0, -2);
            binding[4] = 1;
            float v[4] = {1.5f, 2.5f, 3.5f, 4.5f};
            std::memcpy(binding + 8, v, 16);
            poke<int32_t>(binding, 0x18, numVals);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            apply(binding, 7);
            o.ret(binding[4]);
            sq.into(o);
        }
        for (int32_t uniformID : {-2, -1, 0, 5}) {
            alignas(8) unsigned char binding[0x1C] = {};
            poke<int32_t>(binding, 0, uniformID);
            binding[4] = 1;
            float v[4] = {1, 2, 3, 4};
            std::memcpy(binding + 8, v, 16);
            poke<int32_t>(binding, 0x18, 4);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            apply(binding, 3);
            o.ret(binding[4]);
            sq.into(o);
        }
        {
            alignas(8) unsigned char binding[0x1C] = {};
            poke<int32_t>(binding, 0, -2);
            binding[4] = 0; // not dirty
            poke<int32_t>(binding, 0x18, 4);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x1000);
            apply(binding, 0);
            o.ret(binding[4]);
            sq.into(o);
        }
        // ES2Shader::Select over a fabricated shader +
        // aBindings static seeded/restored.
        unsigned char* aBindings = s.data<unsigned char>(
            "_ZN9ES2Shader9aBindingsE");
        if (aBindings) {
            unsigned char savedA[0x14];
            std::memcpy(savedA, aBindings, 0x14);
            alignas(8) unsigned char shader[0x3F8];
            seedShader(shader);
            // Vary a few bindings: numVals, uniformID -1,
            // not dirty, matrix dirty/clean.
            poke<int32_t>(shader + 0x008 + 1 * 0x1C, 0x18, 1);
            poke<int32_t>(shader + 0x008 + 2 * 0x1C, 0x18, 2);
            poke<int32_t>(shader + 0x008 + 3 * 0x1C, 0x18, 3);
            poke<int32_t>(shader + 0x008 + 4 * 0x1C, 0, -1);
            shader[0x008 + 5 * 0x1C + 4] = 0;
            shader[0x2A8 + 1 * 0x4C + 4] = 0;
            poke<int32_t>(shader + 0x2A8 + 2 * 0x4C, 0, -1);
            aBindings[0] = 1;
            float av[4] = {0.1f, 0.2f, 0.3f, 0.4f};
            std::memcpy(aBindings + 4, av, 16);
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x2000);
            select(shader);
            sq.into(o, shader);
            outShaderBindings(o, shader);
            o.ret(aBindings[0]);
            o.mem(aBindings + 4, 16);
            // Second select: everything clean.
            sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
            std::memset(sq.buf, 0xA5, 0x2000);
            select(shader);
            sq.into(o, shader);
            // SetBonesConstant.
            for (int32_t numBones : {0, 1, 4}) {
                sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
                std::memset(sq.buf, 0xA5, 0x2000);
                setBones(shader, numBones, bones.data());
                sq.into(o, shader);
            }
            std::memcpy(aBindings, savedA, 0x14);
        }
        // RQCreateShader / RQDeleteShader: string pointers
        // are adapter strings, identical both sides.
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x2000);
        void* shader = createShader("pixelSrc", "vertexSrc", 0x42);
        o.retPtr(shader);
        if (shader) {
            o.retPtr(at<void*>(shader, 0));
            outShaderBindings(
                o, static_cast<unsigned char*>(shader));
        }
        sq.into(o, shader);
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        deleteShader(shader);
        sq.into(o, shader);
        // RQDrawIndexed: shader vtable slot6 Select stub.
        void* vtable[8] = {};
        vtable[6] = (void*)&shaderSelectStub;
        alignas(8) unsigned char fakeShader[0x10] = {};
        poke<void*>(fakeShader, 0, vtable);
        g_shaderSelectCalls = 0;
        sq.q.mainWorkPointer = sq.q.mainPointer = sq.buf;
        std::memset(sq.buf, 0xA5, 0x1000);
        drawIndexed(fakeShader, 4, 36, (void*)(intptr_t)16);
        o.ret(g_shaderSelectCalls);
        sq.into(o, fakeShader);
        sq.uninstall();
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_shader");
}

// ES2ResourceContainer 0x20: vptr0, OSArray+8 (numAlloced0,
// numEntries4, dataPtr8), maxUnusedSize+0x18, curSize+0x1C.
// DeleteResource is vtable slot0; adapter vtable records ids.
std::vector<uint32_t> g_deletedIds;
void deleteResourceStub(void* self, uint32_t id) {
    g_deletedIds.push_back(id);
}

DT_TEST(w22rq, w22_rq_container,
        "_ZN20ES2ResourceContainerC2Ej",
        "_ZN20ES2ResourceContainer7CleanupEv",
        "_ZN20ES2ResourceContainer11PutResourceEjj",
        "_ZN20ES2ResourceContainerD2Ev") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using CtorFn = void (*)(void*, uint32_t);
        using PutFn = void (*)(void*, uint32_t, uint32_t);
        using CleanupFn = void (*)(void*);
        using DtorFn = void (*)(void*);
        auto ctor = s.fn<CtorFn>("_ZN20ES2ResourceContainerC2Ej");
        auto put = s.fn<PutFn>("_ZN20ES2ResourceContainer11PutResourceEjj");
        auto cleanup = s.fn<CleanupFn>(
            "_ZN20ES2ResourceContainer7CleanupEv");
        auto dtor = s.fn<DtorFn>("_ZN20ES2ResourceContainerD2Ev");
        void* vtable[1] = {(void*)&deleteResourceStub};
        auto outContainer = [&](const unsigned char* cont) {
            o.retPtr(at<void*>(cont, 0));
            o.ret(at<int32_t>(cont, 8));    // numAlloced
            o.ret(at<int32_t>(cont, 0xC));  // numEntries
            o.retPtr(at<void*>(cont, 0x10));
            o.ret(at<int32_t>(cont, 0x18)); // maxUnusedSize
            o.ret(at<int32_t>(cont, 0x1C)); // curSize
            const unsigned char* entries =
                at<unsigned char*>(cont, 0x10);
            int32_t numEntries = at<int32_t>(cont, 0xC);
            if (entries && numEntries > 0 && numEntries < 64)
                for (int32_t i = 0; i < numEntries; ++i) {
                    o.ret(at<int32_t>(entries + i * 8, 0));
                    o.ret(at<int32_t>(entries + i * 8, 4));
                }
        };
        for (uint32_t maxUnused : {0u, 3u, 100u, 1000u,
                                   0xFFFFFFFFu}) {
            alignas(8) unsigned char cont[0x20];
            std::memset(cont, 0x5A, sizeof cont);
            ctor(cont, maxUnused);
            outContainer(cont);
            // Adapter vtable before any PutResource/Cleanup:
            // base slot0 is pure virtual.
            poke<void*>(cont, 0, vtable);
            g_deletedIds.clear();
            std::srand(12345); // same eviction sequence
            const std::pair<uint32_t, uint32_t> puts[] = {
                {1, 10}, {2, 20}, {3, 30}, {4, 40},
                {5, 1000}, {6, 5}, {7, 60}, {8, 25},
            };
            for (auto& p : puts) {
                put(cont, p.first, p.second);
                outContainer(cont);
                o.ret((int32_t)g_deletedIds.size());
                for (uint32_t id : g_deletedIds) o.ret((int32_t)id);
                g_deletedIds.clear();
            }
            cleanup(cont);
            outContainer(cont);
            o.ret((int32_t)g_deletedIds.size());
            for (uint32_t id : g_deletedIds) o.ret((int32_t)id);
            g_deletedIds.clear();
            // Put after cleanup, then dtor with pooled ids
            // (dtor does NOT DeleteResource them: quirk).
            put(cont, 9, 10);
            outContainer(cont);
            dtor(cont);
            outContainer(cont);
            o.ret((int32_t)g_deletedIds.size());
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_rq_container");
}

} // namespace wave22_rq2

// ================= rq-texdb: texdb (18) =============================
namespace wave22_texdb {
using namespace wave22;

// TextureDatabaseEntry packed 0x1F: name0, nameHash8,
// packed0xC (format/alphaFormat/streamMode/status nibbles),
// flags0xE, category0x10, detailTexture0x11,
// detailTiling0x12, width0x13, height0x15,
// instance/matchingName0x17.
void makeEntry(unsigned char* entry, const char* name,
               uint16_t packed, uint16_t flags, uint16_t width,
               uint16_t height, const char* matching) {
    std::memset(entry, 0, 0x1F);
    poke<const char*>(entry, 0, name);
    poke<uint32_t>(entry, 8, 0xABCDEF01);
    poke<uint16_t>(entry, 0xC, packed);
    poke<uint16_t>(entry, 0xE, flags);
    entry[0x10] = 3;      // category (not compared)
    entry[0x11] = 9;      // detailTexture (not compared)
    entry[0x12] = 80;     // detailTiling
    poke<uint16_t>(entry, 0x13, width);
    poke<uint16_t>(entry, 0x15, height);
    poke<const char*>(entry, 0x17, matching);
}
void outEntry(Out& o, const unsigned char* entry) {
    const char* name = at<const char*>(entry, 0);
    o.retPtr(name);
    if (name) o.mem(name, std::strlen(name) + 1);
    o.ret((int32_t)at<uint32_t>(entry, 8));
    o.ret(at<uint16_t>(entry, 0xC));
    o.ret(at<uint16_t>(entry, 0xE));
    o.ret(entry[0x10]);
    o.ret(entry[0x11]);
    o.ret(entry[0x12]);
    o.ret(at<uint16_t>(entry, 0x13));
    o.ret(at<uint16_t>(entry, 0x15));
    const char* matching = at<const char*>(entry, 0x17);
    o.retPtr(matching);
    if (matching && (at<uint16_t>(entry, 0xE) & 4))
        o.mem(matching, std::strlen(matching) + 1);
}

DT_TEST(w22texdb, w22_texdb_entry,
        "_ZNK20TextureDatabaseEntryeqERKS_",
        "_ZN15TextureDatabase14GetPNGFilenameEPcPKc") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using EqFn = bool (*)(const void*, const void*);
        auto eq = s.fn<EqFn>("_ZNK20TextureDatabaseEntryeqERKS_");
        alignas(8) unsigned char a[0x20], b[0x20];
        struct Case {
            const char* nameA; const char* nameB;
            uint16_t packedA; uint16_t packedB;
            uint16_t flagsA; uint16_t flagsB;
            uint16_t wA; uint16_t wB;
            uint16_t hA; uint16_t hB;
            const char* matchA; const char* matchB;
        };
        const Case cases[] = {
            {"tex", "tex", 0x123, 0x123, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr},
            {"tex", "other", 0x123, 0x123, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr},
            {"tex", "tex", 0x123, 0x124, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr}, // format differs
            {"tex", "tex", 0x123, 0x133, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr}, // alphaFormat differs
            {"tex", "tex", 0x123, 0x223, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr}, // streamMode differs
            {"tex", "tex", 0x1123, 0x2123, 1, 1, 64, 64, 32, 32,
             nullptr, nullptr}, // status differs: still equal
            {"tex", "tex", 0x123, 0x123, 1, 3, 64, 64, 32, 32,
             nullptr, nullptr}, // flags differ
            {"tex", "tex", 0x123, 0x123, 1, 1, 64, 128, 32, 32,
             nullptr, nullptr},
            {"tex", "tex", 0x123, 0x123, 1, 1, 64, 64, 32, 64,
             nullptr, nullptr},
            {"tex", "tex", 0x123, 0x123, 5, 5, 64, 64, 32, 32,
             "match", "match"},
            {"tex", "tex", 0x123, 0x123, 5, 5, 64, 64, 32, 32,
             "match", "other"},
            {"tex", "tex", 0x123, 0x123, 1, 1, 64, 64, 32, 32,
             "ignoredA", "ignoredB"}, // no affiliate flag
        };
        for (const Case& cs : cases) {
            makeEntry(a, cs.nameA, cs.packedA, cs.flagsA, cs.wA,
                      cs.hA, cs.matchA);
            makeEntry(b, cs.nameB, cs.packedB, cs.flagsB, cs.wB,
                      cs.hB, cs.matchB);
            o.ret(eq(a, b));
            o.ret(eq(b, a));
        }
        // GetPNGFilename: snprintf texdb/<db>/src/<entry>.png.
        using PngFn = void (*)(void*, char*, const char*);
        auto png = s.fn<PngFn>(
            "_ZN15TextureDatabase14GetPNGFilenameEPcPKc");
        alignas(8) unsigned char db[0xA8] = {};
        for (const char* dbName : {"gta3", "player", ""}) {
            poke<const char*>(db, 8, dbName);
            for (const char* entryName : {"texture1", "a", ""}) {
                char out[300];
                std::memset(out, 0x5A, sizeof out);
                png(db, out, entryName);
                o.mem(out, std::strlen(out) + 1);
            }
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_texdb_entry");
}

DT_TEST(w22texdb, w22_texdb_load,
        "_ZN15TextureDatabase9LoadEntryEPcb") {
    // TextureDatabase 0xA8: vptr0, name8, categories0x10,
    // entries0x20, thumbs[6]0x30, toFree0x90,
    // loadedFormat0xA0. TDBArray 0x10 {numAlloced,
    // numEntries, dataPtr}. TextureCategory 0x18 {name,
    // onFoot8, slow0xC, fast0x10, defaultFormat0x14,
    // defaultStreamMode0x16}.
    const char* lines[] = {
        "cat=vehicles name=vehiclecat onfoot=10 slow=20 fast=30 "
        "defaultformat=5 defaultstream=2",
        "name=catonly onfoot=1",
        "texture1",
        "texture2 format=3 width=128 height=64",
        "texture3 format=7 mipmode=1 hassibling=1 hasbias=1 "
        "camnorm=1 forcez=1 decalz=1 noalphatest=1",
        "texture4 hasdetail=2 detailtile=40 alphamode=3 "
        "streammode=2",
        "texture5 isdetail=1",
        "texture6 affiliate=partner width=32 height=32",
        "\"quoted name\" format=1",
        "texture7 unknownkey=99 cat=0",
        "texture8 detailtile=0 format=15 streammode=15",
        "cat=second name=secondcat onfoot=5 defaultformat=9 "
        "defaultstream=3",
        "texture9 cat=1",
        "texture10 cat=0 format=2",
    };
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using LoadFn = void (*)(void*, char*, bool);
        auto load = s.fn<LoadFn>("_ZN15TextureDatabase9LoadEntryEPcb");
        alignas(8) unsigned char db[0xA8] = {};
        poke<const char*>(db, 8, "testdb");
        // Seed categories with one default category so
        // categories[category] access is always in bounds.
        unsigned char* catData =
            static_cast<unsigned char*>(std::malloc(0x18 * 8));
        std::memset(catData, 0, 0x18 * 8);
        poke<const char*>(catData, 0, "default");
        poke<int32_t>(catData, 8, 100);
        poke<int32_t>(catData, 0xC, 50);
        poke<int32_t>(catData, 0x10, 25);
        poke<uint16_t>(catData, 0x14, 2);
        poke<uint16_t>(catData, 0x16, 0);
        poke<uint32_t>(db, 0x10, 8);  // categories.numAlloced
        poke<uint32_t>(db, 0x14, 1);  // categories.numEntries
        poke<void*>(db, 0x18, catData);
        for (const char* lineText : lines) {
            char line[512];
            std::strncpy(line, lineText, sizeof line - 1);
            line[sizeof line - 1] = 0;
            load(db, line, false);
            o.ret(at<int32_t>(db, 0x10));
            o.ret(at<int32_t>(db, 0x14));
            o.ret(at<int32_t>(db, 0x20));
            o.ret(at<int32_t>(db, 0x24));
        }
        // Final categories + entries contents.
        const unsigned char* cats = at<unsigned char*>(db, 0x18);
        uint32_t numCats = at<uint32_t>(db, 0x14);
        o.ret((int32_t)numCats);
        if (cats && numCats < 16)
            for (uint32_t i = 0; i < numCats; ++i) {
                const unsigned char* cat = cats + i * 0x18;
                const char* name = at<const char*>(cat, 0);
                o.retPtr(name);
                if (name) o.mem(name, std::strlen(name) + 1);
                o.ret(at<int32_t>(cat, 8));
                o.ret(at<int32_t>(cat, 0xC));
                o.ret(at<int32_t>(cat, 0x10));
                o.ret(at<uint16_t>(cat, 0x14));
                o.ret(at<uint16_t>(cat, 0x16));
            }
        const unsigned char* entries = at<unsigned char*>(db, 0x28);
        uint32_t numEntries = at<uint32_t>(db, 0x24);
        o.ret((int32_t)numEntries);
        if (entries && numEntries < 64)
            for (uint32_t i = 0; i < numEntries; ++i)
                outEntry(o, entries + i * 0x1F);
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_texdb_load");
}

DT_TEST(w22texdb, w22_texdb_dtors,
        "_ZN15TextureDatabaseD0Ev",
        "_ZN15TextureDatabaseD1Ev",
        "_ZN15TextureDatabaseD2Ev",
        "_ZN23TextureListingContainerD1Ev",
        "_ZN23TextureListingContainerD2Ev",
        "_ZN8TDBArrayI16RQCompiledShaderED2Ev",
        "_ZN8TDBArrayIP22TextureDatabaseRuntimeED2Ev",
        "_ZN8TDBArrayIP9RwTextureED2Ev") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using DtorFn = void (*)(void*);
        // TextureListingContainer packed 0x15: listing0 (8B),
        // data+0x08, dataSize+0x10, ownsData+0x14.
        for (const char* name : {"_ZN23TextureListingContainerD1Ev",
                                 "_ZN23TextureListingContainerD2Ev"}) {
            auto dtor = s.fn<DtorFn>(name);
            for (int owns : {0, 1}) {
                alignas(8) unsigned char cont[0x18];
                std::memset(cont, 0x5A, sizeof cont);
                void* data = owns ? std::malloc(32)
                                  : (void*)(intptr_t)0x1234;
                poke<void*>(cont, 8, data);
                poke<uint32_t>(cont, 0x10, 32);
                cont[0x14] = (uint8_t)owns;
                dtor(cont);
                o.retPtr(at<void*>(cont, 8));
                o.ret(at<int32_t>(cont, 0x10));
                o.ret(cont[0x14]); // not cleared (quirk)
                o.mem(cont, 8);    // listing untouched
            }
        }
        // TDBArray dtors: Dealloc only.
        for (const char* name :
             {"_ZN8TDBArrayI16RQCompiledShaderED2Ev",
              "_ZN8TDBArrayIP22TextureDatabaseRuntimeED2Ev",
              "_ZN8TDBArrayIP9RwTextureED2Ev"}) {
            auto dtor = s.fn<DtorFn>(name);
            alignas(8) unsigned char arr[0x10];
            poke<uint32_t>(arr, 0, 8);
            poke<uint32_t>(arr, 4, 3);
            poke<void*>(arr, 8, std::malloc(64));
            dtor(arr);
            o.ret(at<int32_t>(arr, 0));
            o.ret(at<int32_t>(arr, 4));
            o.retPtr(at<void*>(arr, 8));
            poke<uint32_t>(arr, 0, 0);
            poke<uint32_t>(arr, 4, 0);
            poke<void*>(arr, 8, nullptr);
            dtor(arr);
            o.ret(at<int32_t>(arr, 0));
            o.ret(at<int32_t>(arr, 4));
            o.retPtr(at<void*>(arr, 8));
        }
        // TextureDatabase D1/D2/D0 over a fabricated db with
        // adapter-malloc'd arrays and strdup'd names.
        auto makeDb = [&]() -> unsigned char* {
            unsigned char* db = static_cast<unsigned char*>(
                std::malloc(0xA8));
            std::memset(db, 0, 0xA8);
            poke<char*>(db, 8, strdup("testdb"));
            unsigned char* cats = static_cast<unsigned char*>(
                std::malloc(0x18 * 2));
            std::memset(cats, 0, 0x18 * 2);
            poke<char*>(cats, 0, strdup("cat0"));
            poke<char*>(cats + 0x18, 0, strdup("cat1"));
            poke<uint32_t>(db, 0x10, 2);
            poke<uint32_t>(db, 0x14, 2);
            poke<void*>(db, 0x18, cats);
            unsigned char* entries = static_cast<unsigned char*>(
                std::malloc(0x1F * 2));
            std::memset(entries, 0, 0x1F * 2);
            poke<char*>(entries, 0, strdup("entry0"));
            poke<uint16_t>(entries, 0xE, 4); // affiliate
            poke<char*>(entries, 0x17, strdup("partner"));
            poke<char*>(entries + 0x1F, 0, strdup("entry1"));
            poke<uint32_t>(db, 0x20, 2);
            poke<uint32_t>(db, 0x24, 2);
            poke<void*>(db, 0x28, entries);
            // thumbs[0]: one listing container owning data.
            unsigned char* thumbs = static_cast<unsigned char*>(
                std::malloc(0x15));
            std::memset(thumbs, 0, 0x15);
            poke<void*>(thumbs, 8, std::malloc(16));
            poke<uint32_t>(thumbs, 0x10, 16);
            thumbs[0x14] = 1;
            poke<uint32_t>(db, 0x30, 1);
            poke<uint32_t>(db, 0x34, 1);
            poke<void*>(db, 0x38, thumbs);
            // toFree: two strdup'd pointers.
            char** toFree = static_cast<char**>(
                std::malloc(sizeof(char*) * 2));
            toFree[0] = strdup("free0");
            toFree[1] = strdup("free1");
            poke<uint32_t>(db, 0x90, 2);
            poke<uint32_t>(db, 0x94, 2);
            poke<void*>(db, 0x98, toFree);
            return db;
        };
        auto outDbAfter = [&](const unsigned char* db) {
            o.retPtr(at<void*>(db, 8));
            o.ret(at<int32_t>(db, 0x10));
            o.ret(at<int32_t>(db, 0x14));
            o.retPtr(at<void*>(db, 0x18));
            o.ret(at<int32_t>(db, 0x20));
            o.ret(at<int32_t>(db, 0x24));
            o.retPtr(at<void*>(db, 0x28));
            for (int i = 0; i < 6; ++i) {
                o.ret(at<int32_t>(db, 0x30 + i * 0x10));
                o.ret(at<int32_t>(db, 0x34 + i * 0x10));
                o.retPtr(at<void*>(db, 0x38 + i * 0x10));
            }
            o.ret(at<int32_t>(db, 0x90));
            o.ret(at<int32_t>(db, 0x94));
            o.retPtr(at<void*>(db, 0x98));
        };
        for (const char* name : {"_ZN15TextureDatabaseD1Ev",
                                 "_ZN15TextureDatabaseD2Ev"}) {
            auto dtor = s.fn<DtorFn>(name);
            unsigned char* db = makeDb();
            dtor(db);
            outDbAfter(db);
            std::free(db);
        }
        {
            auto dtor = s.fn<DtorFn>("_ZN15TextureDatabaseD0Ev");
            unsigned char* db = makeDb();
            dtor(db); // D1 + operator delete
            o.ret(1);
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_texdb_dtors");
}

DT_TEST(w22texdb, w22_texdb_runtime,
        "_ZN22TextureDatabaseRuntime8RegisterEPS_",
        "_ZN22TextureDatabaseRuntime10UnregisterEPS_",
        "_ZN22TextureDatabaseRuntime14GetDatabaseForEP20TextureDatabaseEntryPj",
        "_ZN22TextureDatabaseRuntime21RenderingTextureEntryEP20TextureDatabaseEntry",
        "_ZN22TextureDatabaseRuntime21CanUnloadTextureEntryEP20TextureDatabaseEntry",
        "_ZN22TextureDatabaseRuntime12SetWriteModeEb",
        "_ZN22TextureDatabaseRuntime11GetDatabaseEPKc") {
    // TextureDatabaseRuntime 0x118: base 0xA8 + priorityQ
    // 0xA8, renderedQ 0xB8, unrenderedQ 0xC8, deletionQ
    // 0xD8 (TDBArray<uint32>), streamFile0xE8,
    // fullDataOffsets0xF0, hashOffsets0x100, numHashes0x110.
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using RegisterFn = void (*)(void*);
        using GetForFn = void* (*)(void*, uint32_t*);
        using EntryFn = void (*)(void*);
        using SetWriteFn = void (*)(bool);
        using GetDbFn = void* (*)(const char*);
        auto registerDb = s.fn<RegisterFn>(
            "_ZN22TextureDatabaseRuntime8RegisterEPS_");
        auto unregisterDb = s.fn<RegisterFn>(
            "_ZN22TextureDatabaseRuntime10UnregisterEPS_");
        auto getFor = s.fn<GetForFn>(
            "_ZN22TextureDatabaseRuntime14GetDatabaseForEP20TextureDatabaseEntryPj");
        auto rendering = s.fn<EntryFn>(
            "_ZN22TextureDatabaseRuntime21RenderingTextureEntryEP20TextureDatabaseEntry");
        auto canUnload = s.fn<EntryFn>(
            "_ZN22TextureDatabaseRuntime21CanUnloadTextureEntryEP20TextureDatabaseEntry");
        auto setWrite = s.fn<SetWriteFn>(
            "_ZN22TextureDatabaseRuntime12SetWriteModeEb");
        auto getDb = s.fn<GetDbFn>(
            "_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
        unsigned char* registered = s.data<unsigned char>(
            "_ZN22TextureDatabaseRuntime10registeredE");
        unsigned char* loaded = s.data<unsigned char>(
            "_ZN22TextureDatabaseRuntime6loadedE");
        uint8_t* isWrite = s.data<uint8_t>(
            "_ZN22TextureDatabaseRuntime11isWriteModeE");
        uint8_t* pumpHack = s.data<uint8_t>("pumpHack");
        if (!registered || !loaded || !isWrite || !pumpHack)
            return o;
        unsigned char savedReg[0x10], savedLoaded[0x10];
        std::memcpy(savedReg, registered, 0x10);
        std::memcpy(savedLoaded, loaded, 0x10);
        uint8_t savedWrite = *isWrite;
        uint8_t savedPump = *pumpHack;
        // Fabricated runtime dbs with entry arrays + queues.
        struct Db {
            alignas(8) unsigned char buf[0x118] = {};
            unsigned char* entries = nullptr;
            uint32_t* queues[4] = {};
            void init(const char* name, uint32_t numEntries) {
                std::memset(buf, 0, sizeof buf);
                poke<const char*>(buf, 8, name);
                entries = static_cast<unsigned char*>(
                    std::malloc(0x1F * (numEntries ? numEntries : 1)));
                std::memset(entries, 0, 0x1F * numEntries);
                poke<uint32_t>(buf, 0x20, numEntries);
                poke<uint32_t>(buf, 0x24, numEntries);
                poke<void*>(buf, 0x28, entries);
                for (int i = 0; i < 4; ++i) {
                    queues[i] = static_cast<uint32_t*>(
                        std::malloc(sizeof(uint32_t) * 8));
                    poke<uint32_t>(buf, 0xA8 + i * 0x10, 8);
                    poke<uint32_t>(buf, 0xAC + i * 0x10, 0);
                    poke<void*>(buf, 0xB0 + i * 0x10, queues[i]);
                }
            }
            void setQueue(int q, const uint32_t* vals, uint32_t n) {
                std::memcpy(queues[q], vals, n * 4);
                poke<uint32_t>(buf, 0xAC + q * 0x10, n);
            }
            void outQueue(Out& o, int q) const {
                uint32_t n = at<uint32_t>(buf, 0xAC + q * 0x10);
                o.ret((int32_t)n);
                if (n < 64)
                    for (uint32_t i = 0; i < n; ++i)
                        o.ret((int32_t)queues[q][i]);
            }
        };
        Db dbA, dbB, dbC;
        dbA.init("alpha", 4);
        dbB.init("beta", 2);
        dbC.init("gamma", 0);
        const void* dbTable[3] = {dbA.buf, dbB.buf, dbC.buf};
        auto seedArray = [&](unsigned char* arr, void** items,
                             uint32_t n) {
            void** data = static_cast<void**>(
                std::malloc(sizeof(void*) * (n ? n : 1)));
            std::memcpy(data, items, sizeof(void*) * n);
            poke<uint32_t>(arr, 0, n ? n : 1);
            poke<uint32_t>(arr, 4, n);
            poke<void*>(arr, 8, data);
        };
        auto outArray = [&](const unsigned char* arr) {
            o.ret(at<int32_t>(arr, 0));
            uint32_t n = at<uint32_t>(arr, 4);
            o.ret((int32_t)n);
            void** data = at<void**>(arr, 8);
            o.retPtr(data);
            if (data && n < 16)
                for (uint32_t i = 0; i < n; ++i)
                    o.ret(ptrIndex(data[i], dbTable, 3));
        };
        // Register/Unregister over seeded registered array.
        {
            void* items[1] = {dbA.buf};
            seedArray(registered, items, 1);
            registerDb(dbB.buf);
            outArray(registered);
            registerDb(dbB.buf); // duplicate: no-op
            outArray(registered);
            registerDb(dbC.buf);
            outArray(registered);
            unregisterDb(dbB.buf);
            outArray(registered);
            unregisterDb(dbB.buf); // absent: no-op
            outArray(registered);
            unregisterDb(dbA.buf);
            outArray(registered);
            std::free(at<void*>(registered, 8));
        }
        // Loaded dbs for GetDatabaseFor/GetDatabase/rendering.
        {
            void* items[3] = {dbA.buf, dbB.buf, dbC.buf};
            seedArray(loaded, items, 3);
        }
        *pumpHack = 0;
        for (int which = 0; which < 6; ++which) {
            unsigned char* entry = nullptr;
            if (which < 4) entry = dbA.entries + which * 0x1F;
            else if (which == 4) entry = dbB.entries + 0x1F;
            else entry = dbA.entries + 4 * 0x1F; // past end
            uint32_t index = 0xDEADBEEF;
            void* found = getFor(entry, &index);
            o.ret(ptrIndex(found, dbTable, 3));
            o.ret((int32_t)index);
            o.ret(ptrIndex(getFor(entry, nullptr), dbTable, 3));
        }
        for (const char* name : {"alpha", "beta", "gamma",
                                 "delta", ""}) {
            o.ret(ptrIndex(getDb(name), dbTable, 3));
        }
        // RenderingTextureEntry: status nibble at packed
        // bits 12-15; status 1 -> 2 + queue move.
        auto setStatus = [&](unsigned char* entry, uint16_t st) {
            uint16_t packed = at<uint16_t>(entry, 0xC);
            packed = (uint16_t)((packed & 0x0FFF) | (st << 12));
            poke<uint16_t>(entry, 0xC, packed);
        };
        auto getStatus = [&](const unsigned char* entry) {
            return (at<uint16_t>(entry, 0xC) >> 12) & 0xF;
        };
        for (uint16_t status : {0, 1, 2, 3, 5}) {
            unsigned char* entry = dbA.entries + 2 * 0x1F;
            setStatus(entry, status);
            uint32_t unrendered[3] = {0, 2, 3};
            uint32_t rendered[1] = {1};
            dbA.setQueue(2, unrendered, 3);
            dbA.setQueue(1, rendered, 1);
            *pumpHack = 0;
            rendering(entry);
            o.ret(getStatus(entry));
            dbA.outQueue(o, 1);
            dbA.outQueue(o, 2);
        }
        {
            unsigned char* entry = dbA.entries + 2 * 0x1F;
            setStatus(entry, 1);
            uint32_t unrendered[1] = {2};
            dbA.setQueue(2, unrendered, 1);
            dbA.setQueue(1, unrendered, 0);
            *pumpHack = 1; // pumpHack: early return
            rendering(entry);
            o.ret(getStatus(entry));
            dbA.outQueue(o, 1);
            dbA.outQueue(o, 2);
            *pumpHack = 0;
        }
        // CanUnloadTextureEntry: status 1/2 -> 4 + stop
        // streaming; status 3 -> 5 + deletion queue.
        for (uint16_t status : {0, 1, 2, 3, 4, 5}) {
            unsigned char* entry = dbA.entries + 1 * 0x1F;
            setStatus(entry, status);
            uint32_t q[3] = {0, 1, 2};
            dbA.setQueue(0, q, 3);
            dbA.setQueue(1, q, 3);
            dbA.setQueue(2, q, 3);
            dbA.setQueue(3, q, 0);
            canUnload(entry);
            o.ret(getStatus(entry));
            for (int i = 0; i < 4; ++i) dbA.outQueue(o, i);
        }
        // SetWriteMode.
        for (bool v : {true, false, true}) {
            setWrite(v);
            o.ret(*isWrite);
        }
        std::free(at<void*>(loaded, 8));
        std::memcpy(registered, savedReg, 0x10);
        std::memcpy(loaded, savedLoaded, 0x10);
        *isWrite = savedWrite;
        *pumpHack = savedPump;
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_texdb_runtime");
}

} // namespace wave22_texdb

// ================= pipes-custom: carfx/envmap/building (35) =========
namespace wave22_pipes {
using namespace wave22;

// Material 0x28 base (plugin data after): texture0, color+8
// (alpha byte+0xB), pipeline+0x10, surfaceProps+0x18,
// flags+0x1C, refCount+0x24. Atomic: frame+8, geometry
// +0x30, clump+0x58, inClumpLink+0x60, renderCB+0x70,
// pipeline+0xA0. Geometry: flags+0x10, numVertices+0x1C,
// materials+0x28, numMaterials+0x30, preLitLum+0x40.
// Texture: raster0, name+0x20, filterAddressing+0x60,
// refCount+0x64. Clump: frame+8, atomicList+0x10.
struct Pool {
    alignas(8) unsigned char buf[0x20] = {};
    alignas(8) unsigned char objects[8 * 0x10] = {};
    uint8_t flags[8] = {};
    void init() {
        std::memset(buf, 0, sizeof buf);
        std::memset(objects, 0, sizeof objects);
        for (auto& f : flags) f = 0x80;
        poke<void*>(buf, 0, objects);
        poke<void*>(buf, 8, flags);
        poke<int32_t>(buf, 0x10, 8);   // m_nSize
        poke<int32_t>(buf, 0x14, -1);  // m_nFreeIndex
        buf[0x18] = 1;                 // m_bOwnsArrays
    }
    void* ptr() { return buf; }
    int indexOf(const void* p) const {
        if (!p) return -1;
        const unsigned char* q =
            static_cast<const unsigned char*>(p);
        if (q >= objects && q < objects + sizeof objects &&
            (q - objects) % 0x10 == 0)
            return (int)((q - objects) / 0x10);
        return -2;
    }
    void out(Out& o) const {
        o.ret(at<int32_t>(buf, 0x14));
        o.mem(flags, 8);
    }
};
// CustomEnvMapPipeMaterialData 0x10: cfEnvScaleX0/Y1,
// cfEnvTransSclX2/Y3 (int8), cfShininess4, pad5,
// nCurrentRenderFrame6 (uint16), pEnvTexture8.
void outEnvData(Out& o, const unsigned char* env,
                const void* fake, const Pool& pool,
                const void* const* texTable, int numTex) {
    if (!env) { o.ret(-1); return; }
    o.ret(env == fake ? 100 : pool.indexOf(env));
    o.mem(env, 5);
    o.ret(at<uint16_t>(env, 6));
    o.ret(ptrIndex(at<void*>(env, 8), texTable, numTex));
}
struct TexFixture {
    alignas(8) unsigned char buf[0x68] = {};
    void init(const char* name, int32_t refCount = 5) {
        std::memset(buf, 0, sizeof buf);
        std::strncpy(reinterpret_cast<char*>(buf + 0x20), name, 31);
        poke<int32_t>(buf, 0x64, refCount);
    }
    void* ptr() { return buf; }
};

DT_TEST(w22pipes, w22_pipes_carfx,
        "_ZN14CCarFXRenderer15RegisterPluginsEv",
        "_ZN14CCarFXRenderer15PreRenderUpdateEv",
        "_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic",
        "_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump",
        "_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv",
        "_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic",
        "_ZN14CCarFXRenderer19MaterialRemapDirtCBEP10RpMaterialPv",
        "_ZN14CCarFXRenderer17AtomicRemapDirtCBEP8RpAtomicPv",
        "_ZN14CCarFXRenderer9RemapDirtEP17CVehicleModelInfoj") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using BoolFn = int32_t (*)();
        using VoidFn = void (*)();
        using AtomicFn = void* (*)(void*);
        using AtomicDataFn = void* (*)(void*, void*);
        using MaterialDataFn = void* (*)(void*, void*);
        using RemapFn = void (*)(void*, uint32_t);
        auto registerPlugins = s.fn<BoolFn>(
            "_ZN14CCarFXRenderer15RegisterPluginsEv");
        auto preRender = s.fn<VoidFn>(
            "_ZN14CCarFXRenderer15PreRenderUpdateEv");
        auto atomicSetup = s.fn<AtomicFn>(
            "_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic");
        auto clumpSetup = s.fn<AtomicFn>(
            "_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump");
        auto vmiCb = s.fn<AtomicDataFn>(
            "_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv");
        auto isCcpc = s.fn<int32_t (*)(void*)>(
            "_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic");
        auto materialDirt = s.fn<MaterialDataFn>(
            "_ZN14CCarFXRenderer19MaterialRemapDirtCBEP10RpMaterialPv");
        auto atomicDirt = s.fn<AtomicDataFn>(
            "_ZN14CCarFXRenderer17AtomicRemapDirtCBEP8RpAtomicPv");
        auto remapDirt = s.fn<RemapFn>(
            "_ZN14CCarFXRenderer9RemapDirtEP17CVehicleModelInfoj");
        int32_t* envOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
        int32_t* specOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline26ms_specularMapPluginOffsetE");
        int32_t* atmOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline24ms_envMapAtmPluginOffsetE");
        unsigned char* fake = s.data<unsigned char>(
            "_ZN24CCustomCarEnvMapPipeline21fakeEnvMapPipeMatDataE");
        void** poolSlot = s.data<void*>(
            "_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeMatDataPoolE");
        void** objPipeline = s.data<void*>(
            "_ZN24CCustomCarEnvMapPipeline11ObjPipelineE");
        int32_t* matFxOffset = s.data<int32_t>("MatFXMaterialDataOffset");
        if (!envOffset || !specOffset || !atmOffset || !fake ||
            !poolSlot || !objPipeline || !matFxOffset)
            return o;
        o.ret(registerPlugins());
        o.ret(*envOffset);
        o.ret(*specOffset);
        o.ret(*atmOffset);
        // fake defaults: scale/trans 8, shininess 0xFF,
        // frame 0, texture null (pad5 not written).
        o.mem(fake, 5);
        o.ret(at<uint16_t>(fake, 6));
        o.retPtr(at<void*>(fake, 8));
        preRender();
        // Pipeline plugin (Get/SetPipelineID) setup.
        s.fn<BoolFn>("_Z20PipelinePluginAttachv")();
        // Seed pool, ObjPipeline sentinel, MatFX offset.
        Pool pool;
        pool.init();
        void* savedPool = *poolSlot;
        *poolSlot = pool.ptr();
        alignas(8) unsigned char pipelineSentinel[0x48] = {};
        void* savedPipeline = *objPipeline;
        *objPipeline = pipelineSentinel;
        int32_t savedMatFx = *matFxOffset;
        *matFxOffset = 0x60;
        // Textures + materials + geometry + atomic.
        TexFixture texGrunge, texOther, texDirt[3];
        texGrunge.init("vehiclegrunge256");
        texOther.init("othertex");
        for (int i = 0; i < 3; ++i) texDirt[i].init("dirt");
        const void* texTable[5] = {texGrunge.ptr(), texOther.ptr(),
                                   texDirt[0].ptr(),
                                   texDirt[1].ptr(),
                                   texDirt[2].ptr()};
        alignas(8) unsigned char materials[3][0x80] = {};
        void* materialPtrs[3] = {materials[0], materials[1],
                                  materials[2]};
        alignas(8) unsigned char geometry[0xC0] = {};
        poke<void*>(geometry, 0x28, materialPtrs);
        poke<int32_t>(geometry, 0x30, 3);
        alignas(8) unsigned char atomic[0x100] = {};
        poke<void*>(atomic, 0x30, geometry);
        auto resetMaterials = [&]() {
            for (int i = 0; i < 3; ++i) {
                std::memset(materials[i], 0, 0x80);
                poke<void*>(materials[i], *envOffset, fake);
                poke<void*>(materials[i], *specOffset, nullptr);
                poke<void*>(materials[i], 0x60, nullptr);
                poke<int32_t>(materials[i], 0x1C, 0x77);
            }
            poke<void*>(materials[0], 0, texGrunge.ptr());
            poke<void*>(materials[1], 0, texOther.ptr());
            poke<void*>(materials[2], 0, nullptr);
            texGrunge.init("vehiclegrunge256");
            texOther.init("othertex");
            for (int i = 0; i < 3; ++i) texDirt[i].init("dirt");
        };
        auto outMaterials = [&]() {
            for (int i = 0; i < 3; ++i) {
                o.ret(ptrIndex(at<void*>(materials[i], 0),
                               texTable, 5));
                o.ret(at<int32_t>(materials[i], 0x1C));
            }
            o.ret(at<int32_t>(texGrunge.buf, 0x64));
            o.ret(at<int32_t>(texOther.buf, 0x64));
            for (int i = 0; i < 3; ++i)
                o.ret(at<int32_t>(texDirt[i].buf, 0x64));
        };
        // AtomicSetup: fake env shininess 0xFF, texture
        // grunge/other/null -> flags 1/1/0.
        resetMaterials();
        fake[4] = 0xFF;
        poke<void*>(fake, 8, nullptr);
        o.retPtr(atomicSetup(atomic));
        outMaterials();
        o.ret(at<void*>(atomic, 0xA0) == pipelineSentinel);
        o.ret(isCcpc(atomic));
        // VMI callback: same setup, returns atomic.
        resetMaterials();
        o.ret(vmiCb(atomic, nullptr) == atomic);
        outMaterials();
        o.ret(isCcpc(atomic));
        // IsCCPC with a foreign pipeline id.
        using SetIdFn = uint32_t (*)(void*, uint32_t);
        s.fn<SetIdFn>("_Z13SetPipelineIDP8RpAtomicj")(
            atomic, 0x12345678);
        o.ret(isCcpc(atomic));
        // ClumpSetup: two atomics linked in clump list.
        alignas(8) unsigned char atomic2[0x100] = {};
        poke<void*>(atomic2, 0x30, geometry);
        alignas(8) unsigned char clump[0x80] = {};
        // atomicList head clump+0x10; inClumpLink atomic+0x60.
        poke<void*>(clump, 0x10, atomic + 0x60);
        poke<void*>(clump, 0x18, atomic2 + 0x60);
        poke<void*>(atomic, 0x60, atomic2 + 0x60);
        poke<void*>(atomic, 0x68, clump + 0x10);
        poke<void*>(atomic2, 0x60, clump + 0x10);
        poke<void*>(atomic2, 0x68, atomic + 0x60);
        resetMaterials();
        o.ret(clumpSetup(clump) == clump);
        outMaterials();
        o.ret(at<void*>(atomic, 0xA0) == pipelineSentinel);
        o.ret(at<void*>(atomic2, 0xA0) == pipelineSentinel);
        o.ret(isCcpc(atomic));
        o.ret(isCcpc(atomic2));
        // Dirt remap: seed ms_aDirtTextures.
        void** dirtTextures = s.data<void*>(
            "_ZN14CCarFXRenderer16ms_aDirtTexturesE");
        if (dirtTextures) {
            void* savedDirt[16];
            std::memcpy(savedDirt, dirtTextures, sizeof savedDirt);
            for (int i = 0; i < 16; ++i)
                dirtTextures[i] = texDirt[i % 3].ptr();
            resetMaterials();
            o.ret(materialDirt(materials[0],
                               (void*)(intptr_t)1) ==
                  materials[0]);
            outMaterials();
            o.ret(materialDirt(materials[1],
                               (void*)(intptr_t)2) ==
                  materials[1]);
            outMaterials();
            o.ret(materialDirt(materials[2],
                               (void*)(intptr_t)0) ==
                  materials[2]);
            outMaterials();
            resetMaterials();
            o.ret(atomicDirt(atomic, (void*)(intptr_t)2) == atomic);
            outMaterials();
            // RemapDirt over modelInfo dirt materials array
            // at +0x438 (64 entries).
            alignas(8) static unsigned char modelInfo[0x638];
            std::memset(modelInfo, 0, sizeof modelInfo);
            resetMaterials();
            poke<void*>(modelInfo, 0x438, materials[0]);
            poke<void*>(modelInfo, 0x438 + 8, nullptr);
            poke<void*>(modelInfo, 0x438 + 16, materials[1]);
            poke<void*>(modelInfo, 0x438 + 63 * 8, materials[2]);
            remapDirt(modelInfo, 1);
            outMaterials();
            std::memcpy(dirtTextures, savedDirt, sizeof savedDirt);
        }
        *poolSlot = savedPool;
        *objPipeline = savedPipeline;
        *matFxOffset = savedMatFx;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipes_carfx");
}

DT_TEST(w22pipes, w22_pipes_envmap,
        "_ZN24CCustomCarEnvMapPipeline14RegisterPluginEv",
        "_ZN24CCustomCarEnvMapPipeline15PreRenderUpdateEv",
        "_ZN24CCustomCarEnvMapPipeline23CustomPipeMaterialSetupEP10RpMaterialPv",
        "_ZN24CCustomCarEnvMapPipeline21CustomPipeAtomicSetupEP8RpAtomic",
        "_ZN24CCustomCarEnvMapPipeline24pluginEnvMatStreamReadCBEP8RwStreamiPvii",
        "_ZN24CCustomCarEnvMapPipeline25pluginEnvMatStreamWriteCBEP8RwStreamiPKvii",
        "_ZN24CCustomCarEnvMapPipeline27pluginEnvMatStreamGetSizeCBEPKvii",
        "_ZN24CCustomCarEnvMapPipeline26pluginSpecMatStreamWriteCBEP8RwStreamiPKvii",
        "_ZN24CCustomCarEnvMapPipeline28pluginSpecMatStreamGetSizeCBEPKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        openStreamModule(s);
        using BoolFn = int32_t (*)();
        using VoidFn = void (*)();
        using MaterialFn = void* (*)(void*, void*);
        using AtomicFn = void* (*)(void*);
        using StreamReadFn = void* (*)(void*, int32_t, void*,
                                       int32_t, int32_t);
        using StreamWriteFn = void* (*)(void*, int32_t,
                                        const void*, int32_t,
                                        int32_t);
        using StreamSizeFn = int32_t (*)(const void*, int32_t,
                                         int32_t);
        auto registerPlugin = s.fn<BoolFn>(
            "_ZN24CCustomCarEnvMapPipeline14RegisterPluginEv");
        auto preRender = s.fn<VoidFn>(
            "_ZN24CCustomCarEnvMapPipeline15PreRenderUpdateEv");
        auto materialSetup = s.fn<MaterialFn>(
            "_ZN24CCustomCarEnvMapPipeline23CustomPipeMaterialSetupEP10RpMaterialPv");
        auto atomicSetup = s.fn<AtomicFn>(
            "_ZN24CCustomCarEnvMapPipeline21CustomPipeAtomicSetupEP8RpAtomic");
        auto envRead = s.fn<StreamReadFn>(
            "_ZN24CCustomCarEnvMapPipeline24pluginEnvMatStreamReadCBEP8RwStreamiPvii");
        auto envWrite = s.fn<StreamWriteFn>(
            "_ZN24CCustomCarEnvMapPipeline25pluginEnvMatStreamWriteCBEP8RwStreamiPKvii");
        auto envSize = s.fn<StreamSizeFn>(
            "_ZN24CCustomCarEnvMapPipeline27pluginEnvMatStreamGetSizeCBEPKvii");
        auto specWrite = s.fn<StreamWriteFn>(
            "_ZN24CCustomCarEnvMapPipeline26pluginSpecMatStreamWriteCBEP8RwStreamiPKvii");
        auto specSize = s.fn<StreamSizeFn>(
            "_ZN24CCustomCarEnvMapPipeline28pluginSpecMatStreamGetSizeCBEPKvii");
        int32_t* envOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
        int32_t* specOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline26ms_specularMapPluginOffsetE");
        int32_t* atmOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline24ms_envMapAtmPluginOffsetE");
        unsigned char* fake = s.data<unsigned char>(
            "_ZN24CCustomCarEnvMapPipeline21fakeEnvMapPipeMatDataE");
        void** poolSlot = s.data<void*>(
            "_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeMatDataPoolE");
        void** objPipeline = s.data<void*>(
            "_ZN24CCustomCarEnvMapPipeline11ObjPipelineE");
        int32_t* matFxOffset = s.data<int32_t>("MatFXMaterialDataOffset");
        if (!envOffset || !specOffset || !atmOffset || !fake ||
            !poolSlot || !objPipeline || !matFxOffset)
            return o;
        o.ret(registerPlugin());
        o.ret(*envOffset);
        o.ret(*specOffset);
        o.ret(*atmOffset);
        o.mem(fake, 5);
        o.ret(at<uint16_t>(fake, 6));
        o.retPtr(at<void*>(fake, 8));
        preRender();
        s.fn<BoolFn>("_Z20PipelinePluginAttachv")();
        Pool pool;
        pool.init();
        void* savedPool = *poolSlot;
        *poolSlot = pool.ptr();
        alignas(8) unsigned char pipelineSentinel[0x48] = {};
        void* savedPipeline = *objPipeline;
        *objPipeline = pipelineSentinel;
        int32_t savedMatFx = *matFxOffset;
        *matFxOffset = 0x60;
        TexFixture texX, texA, texSpec;
        texX.init("xenv");
        texA.init("aenv");
        texSpec.init("speculartex");
        const void* texTable[3] = {texX.ptr(), texA.ptr(),
                                   texSpec.ptr()};
        alignas(8) unsigned char material[0x80] = {};
        alignas(8) unsigned char matFx[0x58] = {};
        alignas(8) unsigned char specData[0x10] = {};
        alignas(8) unsigned char envData[0x10] = {};
        auto resetFake = [&](uint8_t shininess, void* tex) {
            fake[0] = fake[1] = fake[2] = fake[3] = 8;
            fake[4] = shininess;
            poke<uint16_t>(fake, 6, 0);
            poke<void*>(fake, 8, tex);
        };
        auto resetMaterial = [&]() {
            std::memset(material, 0, sizeof material);
            std::memset(matFx, 0, sizeof matFx);
            std::memset(specData, 0, sizeof specData);
            std::memset(envData, 0, sizeof envData);
            poke<void*>(material, *envOffset, fake);
            poke<void*>(material, *specOffset, nullptr);
            poke<void*>(material, 0x60, matFx);
            poke<int32_t>(material, 0x1C, 0x77);
            texX.init("xenv");
            texA.init("aenv");
            texSpec.init("speculartex");
            pool.init();
        };
        auto outMaterial = [&]() {
            o.ret(at<int32_t>(material, 0x1C));
            const unsigned char* env =
                at<unsigned char*>(material, *envOffset);
            outEnvData(o, env, fake, pool, texTable, 3);
            o.ret(at<uint16_t>(texX.buf, 0x60));
            o.ret(at<uint16_t>(texA.buf, 0x60));
            pool.out(o);
        };
        // effects != 2, env=fake shininess 0 -> flags 0.
        resetFake(0, nullptr);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 1);
        o.ret(materialSetup(material, nullptr) == material);
        outMaterial();
        // effects != 2, pooled env shininess + texture name
        // variants + spec flag.
        for (void* tex : {(void*)texX.ptr(), (void*)texA.ptr(),
                          (void*)nullptr,
                          (void*)(intptr_t)0xCCCCCCCCCCCCCCCCLL}) {
            resetFake(0, nullptr);
            resetMaterial();
            envData[4] = 128;
            poke<void*>(envData, 8, tex);
            poke<void*>(material, *envOffset, envData);
            poke<int32_t>(matFx, 0x50, 0);
            o.ret(materialSetup(material, nullptr) == material);
            outMaterial();
        }
        {
            resetFake(0, nullptr);
            resetMaterial();
            envData[4] = 128;
            poke<void*>(envData, 8, texA.ptr());
            poke<void*>(material, *envOffset, envData);
            poke<float>(specData, 0, 0.5f);
            poke<void*>(specData, 8, texSpec.ptr());
            poke<void*>(material, *specOffset, specData);
            o.ret(materialSetup(material, nullptr) == material);
            outMaterial();
            // specularity 0 -> no spec flag.
            resetMaterial();
            envData[4] = 128;
            poke<void*>(envData, 8, texA.ptr());
            poke<void*>(material, *envOffset, envData);
            poke<float>(specData, 0, 0.0f);
            poke<void*>(specData, 8, texSpec.ptr());
            poke<void*>(material, *specOffset, specData);
            o.ret(materialSetup(material, nullptr) == material);
            outMaterial();
        }
        // effects == 2: Duplicate fake -> pooled, texture
        // from matFx, filter word 0x1102.
        resetFake(200, nullptr);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, texX.ptr());
        o.ret(materialSetup(material, nullptr) == material);
        outMaterial();
        // effects == 2, matFx texture null, fake texture
        // null: pooled freed back to fake.
        resetFake(200, nullptr);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, nullptr);
        o.ret(materialSetup(material, nullptr) == material);
        outMaterial();
        // effects == 2, shininess 0: pooled freed.
        resetFake(0, nullptr);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, texA.ptr());
        o.ret(materialSetup(material, nullptr) == material);
        outMaterial();
        // AtomicSetup over geometry with the material.
        alignas(8) unsigned char geometry[0xC0] = {};
        void* materialPtrs[1] = {material};
        poke<void*>(geometry, 0x28, materialPtrs);
        poke<int32_t>(geometry, 0x30, 1);
        alignas(8) unsigned char atomic[0x100] = {};
        poke<void*>(atomic, 0x30, geometry);
        resetFake(200, nullptr);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, texX.ptr());
        o.ret(atomicSetup(atomic) == atomic);
        outMaterial();
        o.ret(at<void*>(atomic, 0xA0) == pipelineSentinel);
        using GetIdFn = uint32_t (*)(void*);
        o.ret((int32_t)s.fn<GetIdFn>("_Z13GetPipelineIDP8RpAtomic")(
            atomic));
        // Stream read CB: 0x20 struct {5 float, pad, texture}.
        // Input clearly different from fake in defined fields
        // (memcmp includes an uninitialised pad byte in the
        // local copy; equal-to-fake case deliberately not
        // exercised, see header note in report).
        resetFake(0xFF, nullptr);
        resetMaterial();
        {
            alignas(8) unsigned char streamData[0x20] = {};
            float vals[5] = {1.0f, 0.5f, -0.25f, 2.0f, 0.5f};
            std::memcpy(streamData, vals, 20);
            poke<void*>(streamData, 0x18, texX.ptr());
            void* rs = memStreamRead(s, streamData, 0x20);
            o.ret(envRead(rs, 0x20, material, *envOffset, 8) == rs);
            o.ret((int32_t)streamPos(rs));
            outMaterial();
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
        }
        {
            // shininess with integer part: fraction kept.
            alignas(8) unsigned char streamData[0x20] = {};
            float vals[5] = {0.0f, 0.0f, 0.0f, 0.0f, 2.25f};
            std::memcpy(streamData, vals, 20);
            poke<void*>(streamData, 0x18, nullptr);
            void* rs = memStreamRead(s, streamData, 0x20);
            o.ret(envRead(rs, 0x20, material, *envOffset, 8) == rs);
            outMaterial();
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
        }
        // Stream write CB: pad bytes +0x14..0x17 are stack
        // garbage in both, masked before comparison.
        resetMaterial();
        envData[0] = 8; envData[1] = -8; envData[2] = 4;
        envData[3] = -4; envData[4] = 128;
        poke<void*>(envData, 8, texX.ptr());
        poke<void*>(material, *envOffset, envData);
        {
            void* ws = memStreamWrite(s);
            o.ret(envWrite(ws, 0x20, material, *envOffset, 8) == ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            if (bytes.size() >= 0x18)
                std::memset(bytes.data() + 0x14, 0, 4);
            // Mask texture pointer.
            for (size_t i = 0; i + 8 <= bytes.size(); i += 4) {
                void* v;
                std::memcpy(&v, bytes.data() + i, 8);
                if (v == texX.ptr())
                    std::memset(bytes.data() + i, 0, 8);
            }
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
        }
        o.ret(envSize(material, *envOffset, 8));
        o.ret(envSize(nullptr, *envOffset, 8));
        // Spec stream write/size.
        resetMaterial();
        poke<float>(specData, 0, 0.75f);
        poke<void*>(specData, 8, texSpec.ptr());
        poke<void*>(material, *specOffset, specData);
        {
            void* ws = memStreamWrite(s);
            o.ret(specWrite(ws, 0x1C, material, *specOffset, 8) ==
                  ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
        }
        {
            resetMaterial();
            poke<void*>(material, *specOffset, nullptr);
            void* ws = memStreamWrite(s);
            o.ret(specWrite(ws, 0x1C, material, *specOffset, 8) ==
                  ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
        }
        o.ret(specSize(material, *specOffset, 8));
        {
            int32_t savedSpec = *specOffset;
            *specOffset = -1;
            o.ret(specSize(material, -1, 8));
            *specOffset = savedSpec;
        }
        *poolSlot = savedPool;
        *objPipeline = savedPipeline;
        *matFxOffset = savedMatFx;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipes_envmap");
}

DT_TEST(w22pipes, w22_pipes_building,
        "_ZN23CCustomBuildingRenderer12PluginAttachEv",
        "_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic",
        "_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic",
        "_ZN25CCustomBuildingDNPipeline23CustomPipeMaterialSetupEP10RpMaterialPv",
        "_ZN25CCustomBuildingDNPipeline21CustomPipeAtomicSetupEP8RpAtomic",
        "_ZN25CCustomBuildingDNPipeline16UsesThisPipelineEP8RpAtomic",
        "_ZN25CCustomBuildingDNPipeline27ExtraVertColourPluginAttachEv",
        "_ZN25CCustomBuildingDNPipeline34pluginExtraVertColourConstructorCBEPvii",
        "_ZN25CCustomBuildingDNPipeline33pluginExtraVertColourDestructorCBEPvii",
        "_ZN25CCustomBuildingDNPipeline33pluginExtraVertColourStreamReadCBEP8RwStreamiPvii",
        "_ZN25CCustomBuildingDNPipeline34pluginExtraVertColourStreamWriteCBEP8RwStreamiPKvii",
        "_ZN25CCustomBuildingDNPipeline36pluginExtraVertColourStreamGetSizeCBEPKvii",
        "_Z10SwapColorsP8RpAtomic",
        "_ZN25CCustomBuildingDNPipeline21GetExtraVertColourPtrEP10RpGeometry",
        "_Z16GetExtraColorPtrP10RpGeometry",
        "_ZN23CCustomBuildingPipeline23CustomPipeMaterialSetupEP10RpMaterialPv",
        "_ZN23CCustomBuildingPipeline21CustomPipeAtomicSetupEP8RpAtomic") {
    Eng e;
    if (!openEngine(c, e)) return;
    std::vector<uint8_t> colourData(64 * 4);
    fillRand(c, colourData.data(), colourData.size());
    auto run = [&](const Side& s) {
        Out o;
        openStreamModule(s);
        using BoolFn = int32_t (*)();
        using MaterialFn = void* (*)(void*, void*);
        using AtomicFn = void* (*)(void*);
        auto pluginAttach = s.fn<BoolFn>(
            "_ZN23CCustomBuildingRenderer12PluginAttachEv");
        auto rendererAtomicSetup = s.fn<AtomicFn>(
            "_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic");
        auto isCbpc = s.fn<int32_t (*)(void*)>(
            "_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic");
        auto dnMaterial = s.fn<MaterialFn>(
            "_ZN25CCustomBuildingDNPipeline23CustomPipeMaterialSetupEP10RpMaterialPv");
        auto dnAtomic = s.fn<AtomicFn>(
            "_ZN25CCustomBuildingDNPipeline21CustomPipeAtomicSetupEP8RpAtomic");
        auto usesPipeline = s.fn<int32_t (*)(void*)>(
            "_ZN25CCustomBuildingDNPipeline16UsesThisPipelineEP8RpAtomic");
        auto extraAttach = s.fn<BoolFn>(
            "_ZN25CCustomBuildingDNPipeline27ExtraVertColourPluginAttachEv");
        using PluginCbFn = void* (*)(void*, int32_t, int32_t);
        auto extraCtor = s.fn<PluginCbFn>(
            "_ZN25CCustomBuildingDNPipeline34pluginExtraVertColourConstructorCBEPvii");
        auto extraDtor = s.fn<PluginCbFn>(
            "_ZN25CCustomBuildingDNPipeline33pluginExtraVertColourDestructorCBEPvii");
        using StreamReadFn = void* (*)(void*, int32_t, void*,
                                       int32_t, int32_t);
        using StreamWriteFn = void* (*)(void*, int32_t,
                                        const void*, int32_t,
                                        int32_t);
        using StreamSizeFn = int32_t (*)(const void*, int32_t,
                                         int32_t);
        auto extraRead = s.fn<StreamReadFn>(
            "_ZN25CCustomBuildingDNPipeline33pluginExtraVertColourStreamReadCBEP8RwStreamiPvii");
        auto extraWrite = s.fn<StreamWriteFn>(
            "_ZN25CCustomBuildingDNPipeline34pluginExtraVertColourStreamWriteCBEP8RwStreamiPKvii");
        auto extraSize = s.fn<StreamSizeFn>(
            "_ZN25CCustomBuildingDNPipeline36pluginExtraVertColourStreamGetSizeCBEPKvii");
        auto swapColors = s.fn<void (*)(void*)>("_Z10SwapColorsP8RpAtomic");
        using GetExtraFn = void* (*)(void*);
        auto getExtra = s.fn<GetExtraFn>(
            "_ZN25CCustomBuildingDNPipeline21GetExtraVertColourPtrEP10RpGeometry");
        auto getExtraColor = s.fn<GetExtraFn>(
            "_Z16GetExtraColorPtrP10RpGeometry");
        auto buildingMaterial = s.fn<MaterialFn>(
            "_ZN23CCustomBuildingPipeline23CustomPipeMaterialSetupEP10RpMaterialPv");
        auto buildingAtomic = s.fn<AtomicFn>(
            "_ZN23CCustomBuildingPipeline21CustomPipeAtomicSetupEP8RpAtomic");
        int32_t* envOffset = s.data<int32_t>(
            "_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
        int32_t* extraOffset = s.data<int32_t>(
            "_ZN25CCustomBuildingDNPipeline30ms_extraVertColourPluginOffsetE");
        unsigned char* fake = s.data<unsigned char>(
            "_ZN24CCustomCarEnvMapPipeline21fakeEnvMapPipeMatDataE");
        void** poolSlot = s.data<void*>(
            "_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeMatDataPoolE");
        void** dnPipeline = s.data<void*>(
            "_ZN25CCustomBuildingDNPipeline11ObjPipelineE");
        void** buildingPipeline = s.data<void*>(
            "_ZN23CCustomBuildingPipeline11ObjPipelineE");
        int32_t* matFxOffset = s.data<int32_t>("MatFXMaterialDataOffset");
        if (!envOffset || !extraOffset || !fake || !poolSlot ||
            !dnPipeline || !buildingPipeline || !matFxOffset)
            return o;
        s.fn<BoolFn>("_Z20PipelinePluginAttachv")();
        // Manual offsets for deterministic fixture placement;
        // real attach exercised at the end.
        int32_t savedEnv = *envOffset;
        int32_t savedExtra = *extraOffset;
        *envOffset = 0x40;
        *extraOffset = 0xB0;
        Pool pool;
        pool.init();
        void* savedPool = *poolSlot;
        *poolSlot = pool.ptr();
        alignas(8) unsigned char dnSentinel[0x48] = {};
        alignas(8) unsigned char buildingSentinel[0x48] = {};
        void* savedDn = *dnPipeline;
        void* savedBuilding = *buildingPipeline;
        *dnPipeline = dnSentinel;
        *buildingPipeline = buildingSentinel;
        int32_t savedMatFx = *matFxOffset;
        *matFxOffset = 0x60;
        TexFixture texEnv;
        texEnv.init("envtex");
        const void* texTable[1] = {texEnv.ptr()};
        alignas(8) unsigned char material[0x80] = {};
        alignas(8) unsigned char matFx[0x58] = {};
        alignas(8) unsigned char geometry[0xC0] = {};
        alignas(8) unsigned char atomic[0x100] = {};
        void* materialPtrs[1] = {material};
        poke<void*>(geometry, 0x28, materialPtrs);
        poke<int32_t>(geometry, 0x30, 1);
        poke<void*>(atomic, 0x30, geometry);
        auto resetFake = [&](uint8_t shininess) {
            fake[0] = fake[1] = fake[2] = fake[3] = 8;
            fake[4] = shininess;
            poke<uint16_t>(fake, 6, 0);
            poke<void*>(fake, 8, nullptr);
        };
        auto resetMaterial = [&]() {
            std::memset(material, 0, sizeof material);
            std::memset(matFx, 0, sizeof matFx);
            poke<void*>(material, 0x40, fake);
            poke<void*>(material, 0x60, matFx);
            poke<int32_t>(material, 0x1C, 0x77);
            texEnv.init("envtex");
            pool.init();
        };
        auto outMaterial = [&]() {
            o.ret(at<int32_t>(material, 0x1C));
            const unsigned char* env =
                at<unsigned char*>(material, 0x40);
            outEnvData(o, env, fake, pool, texTable, 1);
            o.ret(at<uint16_t>(texEnv.buf, 0x60));
            pool.out(o);
        };
        using GetIdFn = uint32_t (*)(void*);
        auto getId = s.fn<GetIdFn>("_Z13GetPipelineIDP8RpAtomic");
        // DN material setup variants.
        for (int variant = 0; variant < 4; ++variant) {
            resetFake(variant == 3 ? 0 : 200);
            resetMaterial();
            poke<int32_t>(matFx, 0x50, variant == 0 ? 1 : 2);
            poke<void*>(matFx, 8,
                        variant == 2 ? nullptr : texEnv.ptr());
            o.ret(dnMaterial(material, nullptr) == material);
            outMaterial();
        }
        // Building material setup variants (same shape).
        for (int variant = 0; variant < 3; ++variant) {
            resetFake(variant == 2 ? 0 : 200);
            resetMaterial();
            poke<int32_t>(matFx, 0x50, variant == 0 ? 0 : 2);
            poke<void*>(matFx, 8, texEnv.ptr());
            o.ret(buildingMaterial(material, nullptr) ==
                  material);
            outMaterial();
        }
        // DN atomic setup + UsesThisPipeline.
        resetFake(200);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, texEnv.ptr());
        poke<void*>(atomic, 0xA0, nullptr);
        o.ret(dnAtomic(atomic) == atomic);
        outMaterial();
        o.ret(at<void*>(atomic, 0xA0) == dnSentinel);
        o.ret((int32_t)getId(atomic));
        o.ret(usesPipeline(atomic));
        poke<void*>(atomic, 0xA0, buildingSentinel);
        o.ret(usesPipeline(atomic));
        // Building atomic setup.
        resetFake(200);
        resetMaterial();
        poke<int32_t>(matFx, 0x50, 2);
        poke<void*>(matFx, 8, texEnv.ptr());
        o.ret(buildingAtomic(atomic) == atomic);
        outMaterial();
        o.ret(at<void*>(atomic, 0xA0) == buildingSentinel);
        o.ret((int32_t)getId(atomic));
        // Renderer AtomicSetup: day/night data decides DN vs
        // building pipeline.
        auto resetGeometry = [&](uint32_t flags, void* extra,
                                 void* prelit) {
            poke<uint32_t>(geometry, 0x10, flags);
            poke<void*>(geometry, 0x40, prelit);
            poke<void*>(geometry, 0xB0, extra);
        };
        alignas(8) unsigned char extraData[0x18] = {};
        alignas(8) unsigned char prelit[64] = {};
        struct GeoCase { uint32_t flags; bool extra; bool prelit; };
        for (GeoCase gc : {GeoCase{0x208, false, false},
                           GeoCase{0x200, true, true},
                           GeoCase{0x008, true, true},
                           GeoCase{0, true, true},
                           GeoCase{0, true, false},
                           GeoCase{0, false, true},
                           GeoCase{0, false, false}}) {
            resetFake(0);
            resetMaterial();
            resetGeometry(gc.flags,
                          gc.extra ? (void*)extraData : nullptr,
                          gc.prelit ? (void*)prelit : nullptr);
            poke<void*>(atomic, 0xA0, nullptr);
            o.ret(rendererAtomicSetup(atomic) == atomic);
            o.ret(at<void*>(atomic, 0xA0) == dnSentinel);
            o.ret(at<void*>(atomic, 0xA0) == buildingSentinel);
            o.ret((int32_t)getId(atomic));
            o.ret(isCbpc(atomic));
        }
        // IsCBPC with foreign id + no day/night data.
        using SetIdFn = uint32_t (*)(void*, uint32_t);
        s.fn<SetIdFn>("_Z13SetPipelineIDP8RpAtomicj")(
            atomic, 0x12345678);
        resetGeometry(0, nullptr, nullptr);
        o.ret(isCbpc(atomic));
        resetGeometry(0x208, nullptr, nullptr);
        o.ret(isCbpc(atomic));
        // ExtraVertColour ctor/dtor CBs (offset arg explicit;
        // static seeded >= 1, then 0 for the skip path).
        alignas(8) unsigned char geo2[0xC0];
        std::memset(geo2, 0x5A, sizeof geo2);
        o.ret(extraCtor(geo2, 0xB0, 0x18) == geo2);
        o.mem(geo2 + 0xB0, 0x18);
        *extraOffset = 0;
        std::memset(geo2, 0x5A, sizeof geo2);
        o.ret(extraCtor(geo2, 0xB0, 0x18) == geo2);
        o.mem(geo2 + 0xB0, 0x18);
        *extraOffset = 0xB0;
        {
            std::memset(geo2, 0, sizeof geo2);
            poke<void*>(geo2, 0xB0, std::malloc(32));
            poke<void*>(geo2, 0xB8, std::malloc(32));
            o.ret(extraDtor(geo2, 0xB0, 0x18) == geo2);
            o.retPtr(at<void*>(geo2, 0xB0));
            o.retPtr(at<void*>(geo2, 0xB8));
            std::memset(geo2, 0, sizeof geo2);
            o.ret(extraDtor(geo2, 0xB0, 0x18) == geo2);
            o.retPtr(at<void*>(geo2, 0xB0));
            o.retPtr(at<void*>(geo2, 0xB8));
        }
        // ExtraVertColour stream read/write/size.
        {
            // hasColours=1: numVertices colours follow.
            alignas(8) unsigned char geo3[0xC0] = {};
            poke<int32_t>(geo3, 0x1C, 8); // numVertices
            alignas(8) unsigned char extra3[0x18] = {};
            poke<void*>(geo3, 0xB0, extra3);
            std::vector<uint8_t> prelitData(colourData.begin() +
                                                32,
                                            colourData.begin() + 64);
            poke<void*>(geo3, 0x40, prelitData.data());
            std::vector<uint8_t> streamData(4 + 32);
            poke<uint32_t>(streamData.data(), 0, 1);
            std::memcpy(streamData.data() + 4, colourData.data(),
                        32);
            void* rs = memStreamRead(s, streamData.data(),
                                     (uint32_t)streamData.size());
            o.ret(extraRead(rs, (int32_t)streamData.size(), geo3,
                            0xB0, 0x18) == rs);
            o.ret((int32_t)streamPos(rs));
            o.ret(at<int32_t>(geo3, 0x10));
            void* day = at<void*>(extra3, 0);
            void* night = at<void*>(extra3, 8);
            o.retPtr(day);
            o.retPtr(night);
            o.val(at<float>(extra3, 0x10));
            if (day) o.mem(day, 32);
            if (night) o.mem(night, 32);
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
            // Write back: header = first 8 colour bytes, then
            // numVertices*4 bytes.
            void* ws = memStreamWrite(s);
            o.ret(extraWrite(ws, 36, geo3, 0xB0, 0x18) == ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
            o.ret(extraSize(geo3, 0xB0, 0x18));
            std::free(day);
            std::free(night);
        }
        {
            // hasColours=0 with trailing skip bytes.
            alignas(8) unsigned char geo3[0xC0] = {};
            poke<int32_t>(geo3, 0x1C, 8);
            alignas(8) unsigned char extra3[0x18] = {};
            poke<void*>(geo3, 0xB0, extra3);
            std::vector<uint8_t> streamData(12, 0);
            void* rs = memStreamRead(s, streamData.data(), 12);
            o.ret(extraRead(rs, 12, geo3, 0xB0, 0x18) == rs);
            o.ret((int32_t)streamPos(rs));
            o.ret(at<int32_t>(geo3, 0x10));
            o.retPtr(at<void*>(extra3, 0));
            o.retPtr(at<void*>(extra3, 8));
            s.fn<StreamCloseFn>("_Z13RwStreamCloseP8RwStreamPv")(
                rs, nullptr);
            o.ret(extraSize(geo3, 0xB0, 0x18));
            o.ret(extraSize(nullptr, 0xB0, 0x18));
        }
        // SwapColors + GetExtra*Ptr.
        {
            alignas(8) unsigned char geo4[0xC0] = {};
            poke<int32_t>(geo4, 0x1C, 4);
            uint32_t extraColours[4] = {1, 2, 3, 4};
            uint32_t prelitColours[4] = {10, 20, 30, 40};
            poke<void*>(geo4, 0xB0, extraColours);
            poke<void*>(geo4, 0x40, prelitColours);
            poke<void*>(atomic, 0x30, geo4);
            o.ret(getExtra(geo4) == extraColours);
            o.ret(getExtraColor(geo4) == extraColours);
            swapColors(atomic);
            o.mem(extraColours, 16);
            o.mem(prelitColours, 16);
            poke<void*>(geo4, 0x40, nullptr);
            swapColors(atomic);
            o.mem(extraColours, 16);
            poke<void*>(geo4, 0xB0, nullptr);
            o.retPtr(getExtra(geo4));
            o.retPtr(getExtraColor(geo4));
            swapColors(atomic);
            o.mem(prelitColours, 16);
        }
        // Real plugin attach last (registers geometry plugin;
        // second attach hits duplicate-id path).
        *extraOffset = savedExtra;
        o.ret(pluginAttach());
        o.ret(*extraOffset);
        o.ret(extraAttach());
        o.ret(*extraOffset);
        *envOffset = savedEnv;
        *poolSlot = savedPool;
        *dnPipeline = savedDn;
        *buildingPipeline = savedBuilding;
        *matFxOffset = savedMatFx;
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_pipes_building");
}

} // namespace wave22_pipes

// ================= pipes-custom: grass/plant/ctors (40) =============
namespace wave22_plant {
using namespace wave22;

DT_TEST(w22pipes, w22_pipes_grass_plant,
        "_ZN14CGrassRenderer8ShutdownEv",
        "_ZN14CGrassRenderer18SetCurrentScanCodeEt",
        "_ZN14CGrassRenderer10InitialiseEv",
        "_ZN9CPlantMgr6RenderEv",
        "_ZN9CPlantMgr10InitialiseEv",
        "_ZN9CPlantMgr12ReloadConfigEv",
        "_ZN17CPlantSurfPropMgr10InitialiseEv",
        "_ZN17CPlantSurfPropMgr13LoadPlantsDatEPKc",
        "_ZN9CPlantMgr18UpdateAmbientColorEv",
        "_ZN9CPlantMgr30SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo",
        "_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh",
        "_ZN12CPlantLocTri7ReleaseEv") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using VoidFn = void (*)();
        using BoolFn = int32_t (*)();
        auto grassShutdown = s.fn<VoidFn>("_ZN14CGrassRenderer8ShutdownEv");
        auto grassScan = s.fn<void (*)(uint16_t)>(
            "_ZN14CGrassRenderer18SetCurrentScanCodeEt");
        auto grassInit = s.fn<BoolFn>("_ZN14CGrassRenderer10InitialiseEv");
        auto plantRender = s.fn<VoidFn>("_ZN9CPlantMgr6RenderEv");
        auto plantInit = s.fn<BoolFn>("_ZN9CPlantMgr10InitialiseEv");
        auto reloadConfig = s.fn<BoolFn>("_ZN9CPlantMgr12ReloadConfigEv");
        auto surfInit = s.fn<BoolFn>(
            "_ZN17CPlantSurfPropMgr10InitialiseEv");
        auto loadPlants = s.fn<int32_t (*)(const char*)>(
            "_ZN17CPlantSurfPropMgr13LoadPlantsDatEPKc");
        auto updateAmbient = s.fn<VoidFn>(
            "_ZN9CPlantMgr18UpdateAmbientColorEv");
        auto setFriendly = s.fn<int32_t (*)(void*)>(
            "_ZN9CPlantMgr30SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo");
        using AddFn = void* (*)(void*, const V3*, const V3*,
                                const V3*, uint8_t, uint8_t,
                                uint8_t, uint8_t);
        auto triAdd = s.fn<AddFn>("_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh");
        auto triRelease = s.fn<void (*)(void*)>(
            "_ZN12CPlantLocTri7ReleaseEv");
        // No-op / constant entry points.
        grassShutdown();
        grassScan(0);
        grassScan(0xFFFF);
        o.ret(grassInit());
        plantRender();
        o.ret(loadPlants("plants.dat"));
        o.ret(loadPlants(nullptr));
        // SurfPropMgr::Initialise: count=0, ptrTab all null,
        // 57 props stride 0x7C with defined defaults.
        int32_t* surfCount = s.data<int32_t>(
            "_ZN17CPlantSurfPropMgr25m_countSurfPropsAllocatedE");
        void** surfPtrTab = s.data<void*>(
            "_ZN17CPlantSurfPropMgr16m_SurfPropPtrTabE");
        unsigned char* surfTab = s.data<unsigned char>(
            "_ZN17CPlantSurfPropMgr13m_SurfPropTabE");
        if (surfCount && surfPtrTab && surfTab) {
            o.ret(surfInit());
            o.ret(*surfCount);
            int nullCount = 0;
            for (int i = 0; i < 178; ++i)
                if (!surfPtrTab[i]) ++nullCount;
            o.ret(nullCount);
            for (int propIdx : {0, 1, 56}) {
                const unsigned char* prop =
                    surfTab + propIdx * 0x7C;
                o.ret(at<uint16_t>(prop, 0)); // slotID
                for (int d = 0; d < 3; ++d) {
                    const unsigned char* data =
                        prop + 4 + d * 0x28;
                    o.ret(at<uint16_t>(data, 0));  // modelID
                    o.ret(at<uint16_t>(data, 2));  // textureID
                    o.mem(data + 4, 4);            // rgba
                    o.ret(data[8]);                // intensity
                    o.ret(data[9]);                // intensityVar
                    o.val(at<float>(data, 0xC));
                    o.val(at<float>(data, 0x10));
                    o.val(at<float>(data, 0x14));
                    o.val(at<float>(data, 0x18));
                    o.val(at<float>(data, 0x1C));
                    o.val(at<float>(data, 0x20));
                    o.val(at<float>(data, 0x24));
                }
            }
        }
        // PlantMgr Initialise/ReloadConfig: list heads as
        // indices into the static tabs, sampled entries.
        unsigned char* locTris = s.data<unsigned char>(
            "_ZN9CPlantMgr12m_LocTrisTabE");
        unsigned char* colEnts = s.data<unsigned char>(
            "_ZN9CPlantMgr16m_ColEntCacheTabE");
        void** unusedTriHead = s.data<void*>(
            "_ZN9CPlantMgr22m_UnusedLocTriListHeadE");
        void** closeTriHeads = s.data<void*>(
            "_ZN9CPlantMgr21m_CloseLocTriListHeadE");
        void** unusedColHead = s.data<void*>(
            "_ZN9CPlantMgr22m_UnusedColEntListHeadE");
        void** closeColHead = s.data<void*>(
            "_ZN9CPlantMgr21m_CloseColEntListHeadE");
        auto triIndex = [&](const void* p) -> int32_t {
            if (!p) return -1;
            const unsigned char* q =
                static_cast<const unsigned char*>(p);
            if (locTris && q >= locTris &&
                q < locTris + 256 * 0x60 && (q - locTris) % 0x60 == 0)
                return (int32_t)((q - locTris) / 0x60);
            return -2;
        };
        auto colIndex = [&](const void* p) -> int32_t {
            if (!p) return -1;
            const unsigned char* q =
                static_cast<const unsigned char*>(p);
            if (colEnts && q >= colEnts &&
                q < colEnts + 40 * 0x28 && (q - colEnts) % 0x28 == 0)
                return (int32_t)((q - colEnts) / 0x28);
            return -2;
        };
        if (locTris && colEnts && unusedTriHead && closeTriHeads &&
            unusedColHead && closeColHead) {
            // Seed lighting/creates bytes: ReloadConfig does
            // not clear them (quirk).
            for (int i : {0, 1, 255}) {
                locTris[i * 0x60 + 0x47] = 0x5A;
                locTris[i * 0x60 + 0x48] = 0xA5;
            }
            o.ret(plantInit());
            o.ret(triIndex(*unusedTriHead));
            for (int i = 0; i < 4; ++i)
                o.ret(triIndex(closeTriHeads[i]));
            o.ret(colIndex(*unusedColHead));
            o.ret(colIndex(*closeColHead));
            for (int i : {0, 1, 255}) {
                const unsigned char* tri = locTris + i * 0x60;
                o.mem(tri, 0x34); // V1/V2/V3/Center + radius
                o.mem(tri + 0x34, 12); // Seed[3]
                o.mem(tri + 0x40, 6);  // MaxNumPlants[3]
                o.ret(tri[0x46]);      // SurfaceType
                o.ret(tri[0x47]);      // Lighting (stale)
                o.ret(tri[0x48]);      // creates bits (stale)
                o.ret(triIndex(at<void*>(tri, 0x50)));
                o.ret(triIndex(at<void*>(tri, 0x58)));
            }
            for (int i : {0, 39}) {
                const unsigned char* entry = colEnts + i * 0x28;
                o.retPtr(at<void*>(entry, 0));
                o.retPtr(at<void*>(entry, 8));
                o.ret(at<uint16_t>(entry, 0x10));
                o.ret(colIndex(at<void*>(entry, 0x18)));
                o.ret(colIndex(at<void*>(entry, 0x20)));
            }
            if (surfCount) o.ret(*surfCount);
            o.ret(reloadConfig());
            o.ret(triIndex(*unusedTriHead));
            o.ret(colIndex(*unusedColHead));
        }
        // UpdateAmbientColor: seed CTimeCycle colours +
        // gfLaRiotsLightMult, read m_AmbientColor bytes.
        float* currentColours = s.data<float>(
            "_ZN10CTimeCycle16m_CurrentColoursE");
        float* riotsMult = s.data<float>("gfLaRiotsLightMult");
        unsigned char* ambientColor = s.data<unsigned char>(
            "_ZN9CPlantMgr14m_AmbientColorE");
        if (currentColours && riotsMult && ambientColor) {
            float savedColours[3];
            std::memcpy(savedColours, currentColours, 12);
            float savedMult = *riotsMult;
            unsigned char savedAmbient[4];
            std::memcpy(savedAmbient, ambientColor, 4);
            const float cases[][4] = {
                {0, 0, 0, 1}, {0.5f, 0.25f, 1.0f, 1},
                {1, 1, 1, 0.5f}, {2, -1, 0.1f, 1},
                {0.001f, 0.002f, 0.003f, 3},
            };
            for (auto& cs : cases) {
                currentColours[0] = cs[0];
                currentColours[1] = cs[1];
                currentColours[2] = cs[2];
                *riotsMult = cs[3];
                ambientColor[3] = 0x5A; // alpha untouched
                updateAmbient();
                o.mem(ambientColor, 4);
            }
            std::memcpy(currentColours, savedColours, 12);
            *riotsMult = savedMult;
            std::memcpy(ambientColor, savedAmbient, 4);
        }
        // SetPlantFriendlyFlagInAtomicMI: modelInfo flags
        // uint16+0x2C, colModel+0x30 -> colData+0x30,
        // triangles int16+0x04, array+0x28 stride 0x10,
        // surfaceType+0x0C. g_surfaceInfos entry stride 0xC
        // at +0x90, bitfield qword+2: createsPlants bit39,
        // createsObjects bit40.
        unsigned char* surfaceInfos = s.data<unsigned char>(
            "g_surfaceInfos");
        if (surfaceInfos) {
            auto seedSurface = [&](int id, bool plants,
                                   bool objects) {
                unsigned char* entry =
                    surfaceInfos + 0x90 + id * 0xC;
                uint64_t bits = 0;
                std::memcpy(&bits, entry + 2, 8);
                bits &= ~((1ULL << 39) | (1ULL << 40));
                if (plants) bits |= 1ULL << 39;
                if (objects) bits |= 1ULL << 40;
                std::memcpy(entry + 2, &bits, 8);
            };
            uint64_t savedBits[4];
            for (int i = 0; i < 4; ++i) {
                unsigned char* entry =
                    surfaceInfos + 0x90 + (10 + i) * 0xC;
                std::memcpy(&savedBits[i], entry + 2, 8);
            }
            seedSurface(10, false, false);
            seedSurface(11, true, false);
            seedSurface(12, false, true);
            seedSurface(13, false, false);
            alignas(8) unsigned char modelInfo[0x40] = {};
            alignas(8) unsigned char colModel[0x40] = {};
            alignas(8) unsigned char colData[0x40] = {};
            alignas(8) unsigned char triangles[4][0x10] = {};
            poke<void*>(modelInfo, 0x30, colModel);
            poke<void*>(colModel, 0x30, colData);
            poke<void*>(colData, 0x28, triangles);
            auto runFriendly = [&](const uint8_t* surfaces,
                                   int count, bool nullCol) {
                poke<uint16_t>(modelInfo, 0x2C, 0xFFFF);
                poke<void*>(colModel, 0x30,
                            nullCol ? nullptr : (void*)colData);
                poke<int16_t>(colData, 4, (int16_t)count);
                for (int i = 0; i < count; ++i)
                    triangles[i][0x0C] = surfaces[i];
                o.ret(setFriendly(modelInfo));
                o.ret(at<uint16_t>(modelInfo, 0x2C));
            };
            const uint8_t surfA[1] = {10};
            const uint8_t surfB[2] = {10, 11};
            const uint8_t surfC[2] = {13, 12};
            const uint8_t surfD[1] = {13};
            runFriendly(surfA, 1, false);
            runFriendly(surfB, 2, false);
            runFriendly(surfC, 2, false);
            runFriendly(surfD, 1, false);
            runFriendly(surfB, 0, false);
            runFriendly(surfB, 2, true);
            for (int i = 0; i < 4; ++i) {
                unsigned char* entry =
                    surfaceInfos + 0x90 + (10 + i) * 0xC;
                std::memcpy(entry + 2, &savedBits[i], 8);
            }
        }
        // CPlantLocTri::Add/Release over fabricated tri +
        // neighbours, heads seeded per side, surfprop seeded.
        if (unusedTriHead && closeTriHeads && surfPtrTab) {
            void* savedUnused = *unusedTriHead;
            void* savedClose[4];
            std::memcpy(savedClose, closeTriHeads, sizeof savedClose);
            // Fabricated surfprop: slotID+0, plantData[3] at
            // +4 stride 0x28, density at data+0x1C.
            alignas(8) unsigned char prop[0x7C] = {};
            auto seedProp = [&](uint16_t slot, float d0, float d1,
                                float d2) {
                std::memset(prop, 0, sizeof prop);
                poke<uint16_t>(prop, 0, slot);
                poke<float>(prop, 4 + 0x1C, d0);
                poke<float>(prop, 4 + 0x28 + 0x1C, d1);
                poke<float>(prop, 4 + 0x50 + 0x1C, d2);
                surfPtrTab[42] = prop;
            };
            alignas(8) unsigned char tri[0x60];
            alignas(8) unsigned char neighbourA[0x60];
            alignas(8) unsigned char neighbourB[0x60];
            const void* triTable[3] = {tri, neighbourA,
                                       neighbourB};
            auto resetList = [&](bool triIsHead) {
                std::memset(tri, 0, sizeof tri);
                std::memset(neighbourA, 0, sizeof neighbourA);
                std::memset(neighbourB, 0, sizeof neighbourB);
                tri[0x48] = 0xF0; // pad bits preserved
                // unused: neighbourA <-> tri <-> neighbourB
                // (or tri at head).
                if (triIsHead) {
                    *unusedTriHead = tri;
                    poke<void*>(tri, 0x50, neighbourB);
                    poke<void*>(tri, 0x58, nullptr);
                    poke<void*>(neighbourB, 0x58, tri);
                } else {
                    *unusedTriHead = neighbourA;
                    poke<void*>(neighbourA, 0x50, tri);
                    poke<void*>(neighbourA, 0x58, nullptr);
                    poke<void*>(tri, 0x50, neighbourB);
                    poke<void*>(tri, 0x58, neighbourA);
                    poke<void*>(neighbourB, 0x58, tri);
                }
                for (int i = 0; i < 4; ++i)
                    closeTriHeads[i] = nullptr;
            };
            auto outTri = [&]() {
                o.mem(tri, 0x34);
                o.mem(tri + 0x40, 6);
                o.ret(tri[0x46]);
                o.ret(tri[0x47]);
                o.ret(tri[0x48]);
                o.ret(ptrIndex(at<void*>(tri, 0x50), triTable, 3));
                o.ret(ptrIndex(at<void*>(tri, 0x58), triTable, 3));
                o.ret(ptrIndex(*unusedTriHead, triTable, 3));
                for (int i = 0; i < 4; ++i)
                    o.ret(ptrIndex(closeTriHeads[i], triTable, 3));
                o.ret(ptrIndex(at<void*>(neighbourA, 0x50),
                               triTable, 3));
                o.ret(ptrIndex(at<void*>(neighbourB, 0x58),
                               triTable, 3));
            };
            const V3 v1 = {0, 0, 0}, v2 = {4, 0, 0}, v3 = {0, 3, 0};
            // Objects-only: close[3], seeds/counts stale.
            seedProp(1, 1, 1, 1);
            resetList(false);
            o.ret(ptrIndex(triAdd(tri, &v1, &v2, &v3, 42, 7, 0, 1),
                           triTable, 3));
            outTri();
            // Release objects-only tri from close[3] head.
            triRelease(tri);
            outTri();
            // Plants with density: counts + seeds (srand same).
            seedProp(2, 0.5f, 0.25f, 0.0f);
            resetList(true);
            std::srand(999);
            o.ret(ptrIndex(triAdd(tri, &v1, &v2, &v3, 42, 3, 1, 0),
                           triTable, 3));
            o.mem(tri + 0x34, 12); // Seed[3]
            outTri();
            // Release plants tri from close[2] head.
            triRelease(tri);
            outTri();
            // Zero density, plants only: nullptr, tri mutated
            // but stays in unused list.
            seedProp(0, 0, 0, 0);
            resetList(false);
            o.retPtr(triAdd(tri, &v1, &v2, &v3, 42, 3, 1, 0));
            outTri();
            // Zero density + createsObjects: close[3] with
            // createsPlants cleared.
            resetList(false);
            o.ret(ptrIndex(triAdd(tri, &v1, &v2, &v3, 42, 3, 1, 1),
                           triTable, 3));
            outTri();
            triRelease(tri);
            outTri();
            // No surfprop for surface: nullptr.
            surfPtrTab[42] = nullptr;
            resetList(false);
            o.retPtr(triAdd(tri, &v1, &v2, &v3, 42, 3, 1, 0));
            outTri();
            *unusedTriHead = savedUnused;
            std::memcpy(closeTriHeads, savedClose,
                        sizeof savedClose);
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_pipes_grass_plant");
}

// Ctor/dtor aliases: both mangled names called literally.
// Bodies empty except CPPTriPlantBuffer ctor (0xD30:
// m_currentIndex+0, m_Buffer[32] stride 0x68 @+8 untouched,
// m_plantModelsSet+0xD08=0, m_pPlantModelsTab[4]+0xD10 null).
DT_TEST(w22pipes, w22_pipes_ctors,
        "_ZN23CCustomBuildingRendererC1Ev",
        "_ZN23CCustomBuildingRendererC2Ev",
        "_ZN23CCustomBuildingRendererD1Ev",
        "_ZN23CCustomBuildingRendererD2Ev",
        "_ZN25CCustomBuildingDNPipelineC1Ev",
        "_ZN25CCustomBuildingDNPipelineC2Ev",
        "_ZN25CCustomBuildingDNPipelineD1Ev",
        "_ZN25CCustomBuildingDNPipelineD2Ev",
        "_ZN23CCustomBuildingPipelineC1Ev",
        "_ZN23CCustomBuildingPipelineC2Ev",
        "_ZN23CCustomBuildingPipelineD1Ev",
        "_ZN23CCustomBuildingPipelineD2Ev",
        "_ZN24CCustomCarEnvMapPipelineC1Ev",
        "_ZN24CCustomCarEnvMapPipelineC2Ev",
        "_ZN24CCustomCarEnvMapPipelineD1Ev",
        "_ZN24CCustomCarEnvMapPipelineD2Ev",
        "_ZN14CGrassRendererC1Ev",
        "_ZN14CGrassRendererC2Ev",
        "_ZN14CGrassRendererD1Ev",
        "_ZN14CGrassRendererD2Ev",
        "_ZN17CPPTriPlantBufferC1Ev",
        "_ZN17CPPTriPlantBufferC2Ev",
        "_ZN17CPPTriPlantBufferD1Ev",
        "_ZN17CPPTriPlantBufferD2Ev",
        "_ZN9CPlantMgrC1Ev",
        "_ZN9CPlantMgrC2Ev",
        "_ZN9CPlantMgrD1Ev",
        "_ZN9CPlantMgrD2Ev") {
    auto run = [&](bool revSide) {
        Out o;
        Side s{&c, revSide, nullptr};
        using Fn = void (*)(void*);
        const char* names[28] = {
            "_ZN23CCustomBuildingRendererC1Ev",
            "_ZN23CCustomBuildingRendererC2Ev",
            "_ZN23CCustomBuildingRendererD1Ev",
            "_ZN23CCustomBuildingRendererD2Ev",
            "_ZN25CCustomBuildingDNPipelineC1Ev",
            "_ZN25CCustomBuildingDNPipelineC2Ev",
            "_ZN25CCustomBuildingDNPipelineD1Ev",
            "_ZN25CCustomBuildingDNPipelineD2Ev",
            "_ZN23CCustomBuildingPipelineC1Ev",
            "_ZN23CCustomBuildingPipelineC2Ev",
            "_ZN23CCustomBuildingPipelineD1Ev",
            "_ZN23CCustomBuildingPipelineD2Ev",
            "_ZN24CCustomCarEnvMapPipelineC1Ev",
            "_ZN24CCustomCarEnvMapPipelineC2Ev",
            "_ZN24CCustomCarEnvMapPipelineD1Ev",
            "_ZN24CCustomCarEnvMapPipelineD2Ev",
            "_ZN14CGrassRendererC1Ev",
            "_ZN14CGrassRendererC2Ev",
            "_ZN14CGrassRendererD1Ev",
            "_ZN14CGrassRendererD2Ev",
            "_ZN17CPPTriPlantBufferC1Ev",
            "_ZN17CPPTriPlantBufferC2Ev",
            "_ZN17CPPTriPlantBufferD1Ev",
            "_ZN17CPPTriPlantBufferD2Ev",
            "_ZN9CPlantMgrC1Ev",
            "_ZN9CPlantMgrC2Ev",
            "_ZN9CPlantMgrD1Ev",
            "_ZN9CPlantMgrD2Ev",
        };
        alignas(8) static unsigned char buf[0xD30];
        for (int i = 0; i < 28; ++i) {
            auto fn = s.fn<Fn>(names[i]);
            std::memset(buf, 0xA5, sizeof buf);
            fn(buf);
            if (i == 20 || i == 21) {
                // CPPTriPlantBuffer ctor defined fields.
                o.ret(at<int32_t>(buf, 0));
                o.mem(buf + 8, 64); // buffer head untouched
                o.ret(at<int32_t>(buf, 0xD08));
                for (int j = 0; j < 4; ++j)
                    o.retPtr(at<void*>(buf, 0xD10 + j * 8));
            } else {
                o.mem(buf, 64);
            }
        }
        return o;
    };
    Out oo = run(false), orr = run(true);
    cmpOut(c, oo, orr, "w22_pipes_ctors");
}

} // namespace wave22_plant

// ================= rwstuff-visibility (43) ==========================
namespace wave22_vis {
using namespace wave22;

// Synthetic render pipeline: AtomicDefaultRenderCallBack ->
// RxPipelineExecute -> nodeBody recording stub. Rendered
// atomics are observed through the nodeBody dataParam log;
// alpha modulation through GetAlphaModulate (setup read) +
// curShaderStateFlags.
std::vector<void*> g_nodeLog;
int32_t g_nodeBodyRet = 1;
int32_t nodeBodyStub(void* node, const void* param) {
    const void* dataParam = at<const void*>(param, 0);
    g_nodeLog.push_back(const_cast<void*>(dataParam));
    return g_nodeBodyRet;
}
std::vector<std::pair<void*, float>> g_listLog;
void listRenderStub(void* pObj, float dist) {
    g_listLog.push_back({pObj, dist});
}
int32_t g_modelType = 6;
int32_t modelTypeStub(void* self) { return g_modelType; }

struct VisFixture {
    alignas(8) unsigned char atomic[0xC0] = {};
    alignas(8) unsigned char frame[0xD8] = {};
    alignas(8) unsigned char clump[0x80] = {};
    alignas(8) unsigned char clumpFrame[0xD8] = {};
    alignas(8) unsigned char geometry[0xC0] = {};
    alignas(8) unsigned char pipeline[0x48] = {};
    alignas(8) unsigned char node[0x50] = {};
    alignas(8) unsigned char def[0x78] = {};
    alignas(8) unsigned char packet[0x58] = {};
    void initFrame(unsigned char* f, V3 pos) {
        std::memset(f, 0, 0xD8);
        Mat m = identMat(pos);
        std::memcpy(f + 0x20, &m, 0x40); // modelling
        std::memcpy(f + 0x60, &m, 0x40); // ltm
        poke<void*>(f, 0xC0, f);         // root = self
        f[3] = 0;                        // privateFlags
    }
    void init() {
        std::memset(atomic, 0, sizeof atomic);
        std::memset(clump, 0, sizeof clump);
        std::memset(geometry, 0, sizeof geometry);
        std::memset(pipeline, 0, sizeof pipeline);
        std::memset(node, 0, sizeof node);
        std::memset(def, 0, sizeof def);
        std::memset(packet, 0, sizeof packet);
        initFrame(frame, {0, 0, 0});
        initFrame(clumpFrame, {0, 0, 0});
        atomic[0] = 1; // RwObject type
        poke<void*>(atomic, 8, frame);
        poke<void*>(atomic, 0x30, geometry);
        poke<void*>(atomic, 0x58, clump);
        poke<void*>(atomic, 0xA0, pipeline);
        // AtomicVisibilityInfo at +0xA8: modelInfoIndex, id.
        poke<int16_t>(atomic, 0xA8, -1);
        poke<uint16_t>(atomic, 0xAA, 0);
        clump[0] = 2;
        poke<void*>(clump, 8, clumpFrame);
        // ClumpVisibilityInfo at +0x60: callback + alpha+4.
        poke<void*>(clump, 0x60, nullptr);
        poke<int32_t>(clump, 0x64, 0xFF);
        poke<uint32_t>(pipeline, 4, 1); // numNodes
        poke<void*>(pipeline, 8, node);
        poke<void*>(pipeline, 0x18, packet);
        poke<void*>(node, 0, def);
        poke<const char*>(def, 0, "visNode");
        poke<void*>(def, 8, (void*)&nodeBodyStub);
    }
    void setAtomicPos(V3 pos) {
        Mat m = identMat(pos);
        std::memcpy(frame + 0x20, &m, 0x40);
        std::memcpy(frame + 0x60, &m, 0x40);
    }
    void setClumpPos(V3 pos) {
        Mat m = identMat(pos);
        std::memcpy(clumpFrame + 0x20, &m, 0x40);
        std::memcpy(clumpFrame + 0x60, &m, 0x40);
    }
    void setId(uint16_t id) { poke<uint16_t>(atomic, 0xAA, id); }
    uint16_t id() const { return at<uint16_t>(atomic, 0xAA); }
    void setClumpAlpha(int32_t alpha) {
        poke<int32_t>(clump, 0x64, alpha);
    }
};

struct VisEnv {
    const Side* s = nullptr;
    // Saved statics.
    int32_t* atomicOff = nullptr;
    int32_t* frameOff = nullptr;
    int32_t* clumpOff = nullptr;
    void** pCamera = nullptr;
    void** pCameraPosn = nullptr;
    float* dists[8] = {};
    float* vehicleDist = nullptr;
    uint32_t* shaderFlags = nullptr;
    void** heapSlot = nullptr;
    int32_t savedOff[3] = {};
    void* savedCamera = nullptr;
    void* savedCameraPosn = nullptr;
    float savedDists[8] = {};
    float savedVehicleDist = 0;
    uint32_t savedShaderFlags = 0;
    void* savedHeap = nullptr;
    V3 cameraPos{0, 0, 0};
    alignas(8) unsigned char heap[0x30] = {};
    alignas(8) unsigned char camera[0x1B0] = {};
    bool init(const Side& side) {
        s = &side;
        atomicOff = side.data<int32_t>(
            "_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
        frameOff = side.data<int32_t>(
            "_ZN18CVisibilityPlugins20ms_framePluginOffsetE");
        clumpOff = side.data<int32_t>(
            "_ZN18CVisibilityPlugins20ms_clumpPluginOffsetE");
        pCamera = side.data<void*>(
            "_ZN18CVisibilityPlugins10ms_pCameraE");
        pCameraPosn = side.data<void*>(
            "_ZN18CVisibilityPlugins14ms_pCameraPosnE");
        const char* distNames[8] = {
            "_ZN18CVisibilityPlugins33ms_vehicleLod0RenderMultiPassDistE",
            "_ZN18CVisibilityPlugins18ms_vehicleLod0DistE",
            "_ZN18CVisibilityPlugins18ms_vehicleLod1DistE",
            "_ZN18CVisibilityPlugins21ms_bigVehicleLod0DistE",
            "_ZN18CVisibilityPlugins13ms_pedLodDistE",
            "_ZN18CVisibilityPlugins14ms_pedFadeDistE",
            "_ZN18CVisibilityPlugins16ms_cullCompsDistE",
            "_ZN18CVisibilityPlugins19ms_cullBigCompsDistE",
        };
        for (int i = 0; i < 8; ++i)
            dists[i] = side.data<float>(distNames[i]);
        vehicleDist = side.data<float>("gVehicleDistanceFromCamera");
        shaderFlags = side.data<uint32_t>("curShaderStateFlags");
        heapSlot = side.data<void*>("_rxHeapGlobal");
        if (!atomicOff || !frameOff || !clumpOff || !pCamera ||
            !pCameraPosn || !vehicleDist || !shaderFlags ||
            !heapSlot)
            return false;
        for (float* d : dists)
            if (!d) return false;
        savedOff[0] = *atomicOff;
        savedOff[1] = *frameOff;
        savedOff[2] = *clumpOff;
        savedCamera = *pCamera;
        savedCameraPosn = *pCameraPosn;
        for (int i = 0; i < 8; ++i) savedDists[i] = *dists[i];
        savedVehicleDist = *vehicleDist;
        savedShaderFlags = *shaderFlags;
        savedHeap = *heapSlot;
        *atomicOff = 0xA8;
        *frameOff = 0xC8;
        *clumpOff = 0x60;
        std::memset(camera, 0, sizeof camera);
        *pCamera = camera;
        cameraPos = {0, 0, 0};
        *pCameraPosn = &cameraPos;
        // multiPass, lod0, lod1, bigLod, pedLod, pedFade,
        // cullComps, cullBigComps
        const float seed[8] = {500, 1000, 4000, 2000,
                               900, 1600, 100, 50};
        for (int i = 0; i < 8; ++i) *dists[i] = seed[i];
        *vehicleDist = 0;
        *shaderFlags = 0;
        std::memset(heap, 0, sizeof heap);
        poke<int32_t>(heap, 0x28, 0); // dirty = 0
        *heapSlot = heap;
        // Engine curCamera non-null + render-state stub.
        poke<void*>(side.eng, 0, camera);
        poke<void*>(side.eng, 0x30, (void*)stubFor(30));
        g_log.clear();
        g_nodeLog.clear();
        g_listLog.clear();
        g_nodeBodyRet = 1;
        return true;
    }
    void restore() {
        if (!s) return;
        *atomicOff = savedOff[0];
        *frameOff = savedOff[1];
        *clumpOff = savedOff[2];
        *pCamera = savedCamera;
        *pCameraPosn = savedCameraPosn;
        for (int i = 0; i < 8; ++i) *dists[i] = savedDists[i];
        *vehicleDist = savedVehicleDist;
        *shaderFlags = savedShaderFlags;
        *heapSlot = savedHeap;
        s = nullptr;
    }
    float alphaModulate() {
        using Fn = float (*)();
        return s->fn<Fn>("_Z16GetAlphaModulatev")();
    }
    // Alpha-list contents: pObj indices + dists + RenderFn
    // kind (1 = RenderAtomic of this side, 2 = adapter stub).
    void outList(Out& o, const char* listName,
                 const void* const* table, int n) {
        unsigned char* list = s->data<unsigned char>(listName);
        if (!list) { o.ret(-99); return; }
        unsigned char* first = list;
        unsigned char* last = list + 0x28;
        unsigned char* link = at<unsigned char*>(first, 0x20);
        int guard = 0;
        while (link && link != last && guard++ < 256) {
            o.ret(ptrIndex(at<void*>(link, 0), table, n));
            void* renderFn = at<void*>(link, 8);
            o.ret(renderFn ==
                          s->sym("_ZN18CVisibilityPlugins12RenderAtomicEPvf")
                      ? 1
                      : renderFn == (void*)&listRenderStub ? 2 : 3);
            o.val(at<float>(link, 0x10));
            link = at<unsigned char*>(link, 0x20);
        }
        o.ret(-100); // terminator
    }
    void clearLists() {
        using VoidFn = void (*)();
        s->fn<VoidFn>(
            "_ZN18CVisibilityPlugins19InitAlphaAtomicListEv")();
        s->fn<VoidFn>(
            "_ZN18CVisibilityPlugins19InitAlphaEntityListEv")();
    }
    void initialiseLists() {
        using VoidFn = void (*)();
        s->fn<VoidFn>("_ZN18CVisibilityPlugins10InitialiseEv")();
    }
    // Manual used-list build from store links (render-list
    // scenarios; Clear afterwards restores free list).
    void buildList(const char* listName, void** objs,
                   const float* distsIn, int n) {
        unsigned char* list = s->data<unsigned char>(listName);
        if (!list) return;
        unsigned char* store = at<unsigned char*>(list, 0xA0);
        if (!store) return;
        // Batch36: used links must leave the free list.
        // The old build only rewired the used list, so
        // Clear() inserted link0 at a free head whose next
        // was link0 itself (self-loop) and every later
        // clear/insert walked a corrupted free list.
        // Collect free links not in the used set first
        // (guarded), relink them after the used build.
        unsigned char* freeHead = list + 0x50;
        unsigned char* freeLast = list + 0x78;
        unsigned char* kept[512];
        int keptN = 0;
        {
            unsigned char* link =
                at<unsigned char*>(freeHead, 0x20);
            int guard = 0;
            while (link && link != freeLast && guard++ < 512) {
                bool used = false;
                for (int i = 0; i < n; ++i)
                    if (link == store + i * 0x28) used = true;
                unsigned char* next =
                    at<unsigned char*>(link, 0x20);
                if (!used && keptN < 512) kept[keptN++] = link;
                link = next;
            }
        }
        for (int i = 0; i < n; ++i) {
            unsigned char* link = store + i * 0x28;
            poke<void*>(link, 0, objs[i]);
            poke<void*>(link, 8, (void*)&listRenderStub);
            poke<float>(link, 0x10, distsIn[i]);
            poke<void*>(link, 0x18,
                        i == 0 ? (void*)list
                               : (void*)(store + (i - 1) * 0x28));
            poke<void*>(link, 0x20,
                        i == n - 1
                            ? (void*)(list + 0x28)
                            : (void*)(store + (i + 1) * 0x28));
        }
        poke<void*>(list, 0x20,
                    n ? (void*)store : (void*)(list + 0x28));
        poke<void*>(list + 0x28, 0x18,
                    n ? (void*)(store + (n - 1) * 0x28)
                      : (void*)list);
        for (int i = 0; i < keptN; ++i) {
            poke<void*>(kept[i], 0x18,
                        i == 0 ? (void*)freeHead
                               : (void*)kept[i - 1]);
            poke<void*>(kept[i], 0x20,
                        i == keptN - 1 ? (void*)freeLast
                                       : (void*)kept[i + 1]);
        }
        poke<void*>(freeHead, 0x20,
                    keptN ? (void*)kept[0] : (void*)freeLast);
        poke<void*>(freeLast, 0x18,
                    keptN ? (void*)kept[keptN - 1]
                          : (void*)freeHead);
    }
};

DT_TEST(w22vis, w22_vis_attach_flags,
        "_ZN18CVisibilityPlugins12PluginAttachEv",
        "_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi",
        "_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpi") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        using BoolFn = int32_t (*)();
        using FlagFn = void (*)(void*, int32_t);
        auto attach = s.fn<BoolFn>(
            "_ZN18CVisibilityPlugins12PluginAttachEv");
        auto setFlag = s.fn<FlagFn>(
            "_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
        auto clearFlag = s.fn<FlagFn>(
            "_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpi");
        int32_t* atomicOff = s.data<int32_t>(
            "_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
        int32_t* frameOff = s.data<int32_t>(
            "_ZN18CVisibilityPlugins20ms_framePluginOffsetE");
        int32_t* clumpOff = s.data<int32_t>(
            "_ZN18CVisibilityPlugins20ms_clumpPluginOffsetE");
        if (!atomicOff || !frameOff || !clumpOff) return o;
        o.ret(attach());
        o.ret(*atomicOff);
        o.ret(*frameOff);
        o.ret(*clumpOff);
        // Three atomics linked into a clump; ids at
        // atomic+offset+2.
        alignas(8) unsigned char atomics[3][0xC0] = {};
        alignas(8) unsigned char clump[0x80] = {};
        for (int i = 0; i < 3; ++i) {
            poke<uint16_t>(atomics[i], *atomicOff + 2,
                           (uint16_t)(0x100 + i));
            void* next = i < 2 ? (void*)(atomics[i + 1] + 0x60)
                               : (void*)(clump + 0x10);
            void* prev = i > 0 ? (void*)(atomics[i - 1] + 0x60)
                               : (void*)(clump + 0x10);
            poke<void*>(atomics[i], 0x60, next);
            poke<void*>(atomics[i], 0x68, prev);
        }
        poke<void*>(clump, 0x10, atomics[0] + 0x60);
        poke<void*>(clump, 0x18, atomics[2] + 0x60);
        auto outIds = [&]() {
            for (int i = 0; i < 3; ++i)
                o.ret(at<uint16_t>(atomics[i], *atomicOff + 2));
        };
        outIds();
        setFlag(clump, 0x2000);
        outIds();
        setFlag(clump, 0x0040);
        outIds();
        clearFlag(clump, 0x2000);
        outIds();
        clearFlag(clump, 0xFFFF);
        outIds();
        setFlag(clump, 0x12345); // truncates to uint16
        outIds();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_vis_attach_flags");
}

DT_TEST(w22vis, w22_vis_camera,
        "_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump",
        "_ZN18CVisibilityPlugins28GetDistanceSquaredFromCameraEP7RwFrame",
        "_ZN18CVisibilityPlugins19SetRenderWareCameraEP8RwCamera") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        VisEnv env;
        if (!env.init(s)) return o;
        using SetupFn = void (*)(void*);
        using DistFn = float (*)(void*);
        using SetCamFn = void (*)(void*);
        auto setup = s.fn<SetupFn>(
            "_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump");
        auto distSq = s.fn<DistFn>(
            "_ZN18CVisibilityPlugins28GetDistanceSquaredFromCameraEP7RwFrame");
        auto setCamera = s.fn<SetCamFn>(
            "_ZN18CVisibilityPlugins19SetRenderWareCameraEP8RwCamera");
        VisFixture fx;
        fx.init();
        env.cameraPos = {10, 20, 30};
        fx.setClumpPos({13, 24, 30});
        // Modelling pos differs from LTM pos (angle quirk
        // path); distance uses LTM.
        Mat modelling = identMat({10, 20, 25});
        std::memcpy(fx.clumpFrame + 0x20, &modelling, 0x40);
        *env.vehicleDist = -99;
        setup(fx.clump);
        o.val(*env.vehicleDist);
        fx.clump[0] = 1; // not a clump: no-op
        *env.vehicleDist = -99;
        setup(fx.clump);
        o.val(*env.vehicleDist);
        fx.clump[0] = 2;
        fx.setAtomicPos({16, 28, 30});
        o.val(distSq(fx.frame));
        env.cameraPos = {0, 0, 0};
        fx.setAtomicPos({3, 4, 0});
        o.val(distSq(fx.frame));
        // SetRenderWareCamera: seed TheCamera multipliers +
        // MobileSettings quality.
        unsigned char* theCamera = s.data<unsigned char>("TheCamera");
        unsigned char* mobileSettings = s.data<unsigned char>(
            "_ZN14MobileSettings8settingsE");
        if (theCamera && mobileSettings) {
            float savedLod = at<float>(theCamera, 0xF4);
            float savedGen = at<float>(theCamera, 0xF8);
            int32_t savedQuality =
                at<int32_t>(mobileSettings, 0x10);
            alignas(8) unsigned char camFrame[0xD8] = {};
            Mat camMat = identMat({5, 6, 7});
            std::memcpy(camFrame + 0x20, &camMat, 0x40);
            poke<void*>(env.camera, 8, camFrame);
            for (auto cs : {std::pair<float, float>{1, 1},
                            {2, 0.5f}, {0.5f, 3}}) {
                for (int32_t quality : {0, 1, 3}) {
                    poke<float>(theCamera, 0xF4, cs.first);
                    poke<float>(theCamera, 0xF8, cs.second);
                    poke<int32_t>(mobileSettings, 0x10, quality);
                    setCamera(env.camera);
                    o.ret(*env.pCamera == env.camera);
                    o.ret((int32_t)((unsigned char*)*env.pCameraPosn -
                                    camFrame));
                    for (int i = 0; i < 8; ++i)
                        o.val(*env.dists[i]);
                }
            }
            poke<float>(theCamera, 0xF4, savedLod);
            poke<float>(theCamera, 0xF8, savedGen);
            poke<int32_t>(mobileSettings, 0x10, savedQuality);
        }
        env.restore();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_vis_camera");
}

DT_TEST(w22vis, w22_vis_frustum,
        "_ZN18CVisibilityPlugins15IsAtomicVisibleEP8RpAtomic",
        "_ZN18CVisibilityPlugins15FrustumSphereCBEP7RpClump",
        "_ZN18CVisibilityPlugins19VehicleVisibilityCBEP7RpClump",
        "_ZN18CVisibilityPlugins30VehicleVisibilityCB_BigVehicleEP7RpClump",
        "_ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        VisEnv env;
        if (!env.init(s)) return o;
        using BoolAtomicFn = int32_t (*)(void*);
        using BoolClumpFn = int32_t (*)(void*);
        using SetModelFn = void (*)(void*, void*);
        auto isVisible = s.fn<BoolAtomicFn>(
            "_ZN18CVisibilityPlugins15IsAtomicVisibleEP8RpAtomic");
        auto frustumCb = s.fn<BoolClumpFn>(
            "_ZN18CVisibilityPlugins15FrustumSphereCBEP7RpClump");
        auto vehicleCb = s.fn<BoolClumpFn>(
            "_ZN18CVisibilityPlugins19VehicleVisibilityCBEP7RpClump");
        auto bigCb = s.fn<BoolClumpFn>(
            "_ZN18CVisibilityPlugins30VehicleVisibilityCB_BigVehicleEP7RpClump");
        auto setModel = s.fn<SetModelFn>(
            "_ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo");
        VisFixture fx;
        fx.init();
        // Frustum planes at camera+0xC0, stride 0x14:
        // normal xyz, distance, closest xyz, pad.
        auto seedPlanes = [&](int mode) {
            for (int i = 0; i < 6; ++i) {
                unsigned char* plane = env.camera + 0xC0 + i * 0x14;
                std::memset(plane, 0, 0x14);
                if (mode == 0) {
                    poke<float>(plane, 0xC, 10); // inside
                } else if (mode == 1) {
                    poke<float>(plane, 0xC, 0); // boundary
                } else {
                    poke<float>(plane, 0, 1);
                    poke<float>(plane, 0xC, -100); // outside
                }
            }
        };
        // ModelInfo: vtable slot5 GetModelType, colModel
        // +0x30 (sphere centre/radius at colModel+0x18),
        // vehicleType+0x6C, lodDistance+0x38, flags+0x2C.
        alignas(8) unsigned char modelInfo[0x80] = {};
        alignas(8) unsigned char colModel[0x40] = {};
        void* vtable[8] = {};
        vtable[5] = (void*)&modelTypeStub;
        poke<void*>(modelInfo, 0, vtable);
        poke<void*>(modelInfo, 0x30, colModel);
        poke<float>(modelInfo, 0x38, 100);
        // Sphere centre (0,0,0) radius 5 in colModel+0x18.
        poke<float>(colModel, 0x18 + 0xC, 5);
        poke<void*>(fx.clumpFrame, 0xC8, modelInfo);
        fx.setClumpPos({0, 0, 0});
        env.cameraPos = {0, 0, 0};
        for (int mode = 0; mode < 3; ++mode) {
            seedPlanes(mode);
            o.ret(frustumCb(fx.clump));
            o.ret(bigCb(fx.clump));
            o.ret(vehicleCb(fx.clump));
        }
        // VehicleVisibilityCB distance gate (lod1 = 4000).
        seedPlanes(0);
        fx.setClumpPos({100, 0, 0}); // distSq 10000 > 4000
        o.ret(vehicleCb(fx.clump));
        o.ret(bigCb(fx.clump));
        fx.setClumpPos({0, 0, 0});
        // IsAtomicVisible: sphere at atomic+0x38, centre
        // transformed by frame modelling matrix.
        poke<float>(fx.atomic, 0x38, 0);
        poke<float>(fx.atomic, 0x3C, 0);
        poke<float>(fx.atomic, 0x40, 0);
        poke<float>(fx.atomic, 0x44, 5);
        fx.atomic[0x78] = 0;
        fx.setAtomicPos({0, 0, 0});
        for (int mode = 0; mode < 3; ++mode) {
            seedPlanes(mode);
            o.ret(isVisible(fx.atomic));
        }
        // SetClumpModelInfo: type 6 vehicle variants select
        // the visibility callback; other types leave it.
        void* vehicleCbPtr = s.sym(
            "_ZN18CVisibilityPlugins19VehicleVisibilityCBEP7RpClump");
        void* bigCbPtr = s.sym(
            "_ZN18CVisibilityPlugins30VehicleVisibilityCB_BigVehicleEP7RpClump");
        alignas(8) unsigned char sentinelCb[8] = {};
        for (int32_t modelType : {6, 5, 0}) {
            for (int32_t vehicleType : {0, 6, 8, 9}) {
                g_modelType = modelType;
                poke<int32_t>(modelInfo, 0x6C, vehicleType);
                poke<void*>(fx.clump, 0x60, sentinelCb);
                poke<int32_t>(fx.clump, 0x64, 0xFF);
                poke<void*>(fx.clumpFrame, 0xC8, nullptr);
                setModel(fx.clump, modelInfo);
                o.ret(at<void*>(fx.clumpFrame, 0xC8) == modelInfo);
                void* cb = at<void*>(fx.clump, 0x60);
                o.ret(cb == vehicleCbPtr ? 1
                      : cb == bigCbPtr   ? 2
                      : cb == sentinelCb ? 3
                                         : 4);
                o.ret(at<int32_t>(fx.clump, 0x64));
            }
        }
        env.restore();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_vis_frustum");
}

DT_TEST(w22vis, w22_vis_render_basic,
        "_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins21RenderObjNormalAtomicEP8RpAtomic",
        "_ZN18CVisibilityPlugins21RenderAtomicWithAlphaEP8RpAtomici",
        "_ZN18CVisibilityPlugins23SetupRenderFadingAtomicEP14CBaseModelInfoi",
        "_ZN18CVisibilityPlugins23ResetRenderFadingAtomicEP14CBaseModelInfo",
        "_ZN18CVisibilityPlugins18RenderFadingAtomicEP14CBaseModelInfoP8RpAtomici",
        "_ZN18CVisibilityPlugins23RenderAtomicWithAlphaCBEP8RpAtomicPv",
        "_ZN18CVisibilityPlugins17RenderFadingClumpEP14CBaseModelInfoP7RpClumpi",
        "_ZN18CVisibilityPlugins19RenderFadingClumpCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins14RenderWeaponCBEP8RpAtomic",
        "_Z12SetTextureCBP10RpMaterialPv",
        "_ZN18CVisibilityPlugins14RenderPlayerCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins12RenderAtomicEPvf") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        VisEnv env;
        if (!env.init(s)) return o;
        using AtomicFn = void* (*)(void*);
        using AtomicAlphaFn = void (*)(void*, int32_t);
        using FadingFn = void (*)(void*, int32_t);
        using FadingAtomicFn = void (*)(void*, void*, int32_t);
        using AtomicDataFn = void* (*)(void*, void*);
        auto wheel = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic");
        auto objNormal = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins21RenderObjNormalAtomicEP8RpAtomic");
        auto withAlpha = s.fn<AtomicAlphaFn>(
            "_ZN18CVisibilityPlugins21RenderAtomicWithAlphaEP8RpAtomici");
        auto setupFading = s.fn<FadingFn>(
            "_ZN18CVisibilityPlugins23SetupRenderFadingAtomicEP14CBaseModelInfoi");
        auto resetFading = s.fn<void (*)(void*)>(
            "_ZN18CVisibilityPlugins23ResetRenderFadingAtomicEP14CBaseModelInfo");
        auto fadingAtomic = s.fn<FadingAtomicFn>(
            "_ZN18CVisibilityPlugins18RenderFadingAtomicEP14CBaseModelInfoP8RpAtomici");
        auto withAlphaCb = s.fn<AtomicDataFn>(
            "_ZN18CVisibilityPlugins23RenderAtomicWithAlphaCBEP8RpAtomicPv");
        auto fadingClump = s.fn<FadingAtomicFn>(
            "_ZN18CVisibilityPlugins17RenderFadingClumpEP14CBaseModelInfoP7RpClumpi");
        auto fadingClumpCb = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins19RenderFadingClumpCBEP8RpAtomic");
        auto ped = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic");
        auto weapon = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins14RenderWeaponCBEP8RpAtomic");
        auto setTextureCb = s.fn<AtomicDataFn>(
            "_Z12SetTextureCBP10RpMaterialPv");
        auto player = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins14RenderPlayerCBEP8RpAtomic");
        auto renderAtomic = s.fn<void (*)(void*, float)>(
            "_ZN18CVisibilityPlugins12RenderAtomicEPvf");
        VisFixture fx, fx2;
        fx.init();
        fx2.init();
        const void* atomicTable[2] = {fx.atomic, fx2.atomic};
        auto outRender = [&]() {
            o.ret((int32_t)g_nodeLog.size());
            for (void* p : g_nodeLog)
                o.ret(ptrIndex(p, atomicTable, 2));
            g_nodeLog.clear();
            o.val(env.alphaModulate());
            o.ret((int32_t)*env.shaderFlags);
            for (const LogEnt& le : g_log) {
                o.ret(le.id);
                o.ret((int32_t)le.a);
                o.ret((int32_t)le.b);
            }
            g_log.clear();
        };
        // Wheel + RenderAtomic: direct render. nodeBody
        // failure returns null from the default callback.
        o.ret(wheel(fx.atomic) == fx.atomic);
        outRender();
        renderAtomic(fx2.atomic, 1.5f);
        outRender();
        g_nodeBodyRet = 0;
        o.ret(wheel(fx.atomic) == fx.atomic);
        outRender();
        g_nodeBodyRet = 1;
        // ObjNormal: len>8 and dot < len*-0.3 culls.
        env.cameraPos = {0, 0, 0};
        fx.setAtomicPos({0, 10, 0}); // vec.up = 10: render
        o.ret(objNormal(fx.atomic) == fx.atomic);
        outRender();
        fx.setAtomicPos({0, -10, 0}); // dot -10 < -3: cull
        o.ret(objNormal(fx.atomic) == fx.atomic);
        outRender();
        fx.setAtomicPos({0, -4, 0}); // len 4: render
        o.ret(objNormal(fx.atomic) == fx.atomic);
        outRender();
        // WithAlpha: alpha modulation value observable.
        withAlpha(fx.atomic, 128);
        outRender();
        withAlpha(fx.atomic, 255);
        outRender();
        // WithAlphaCB: RwObject.flags (+0x02) & 4 gate
        // (TERAMATI 0x6FA144; batch36 -- the old fixture
        // poked type byte +0, which only the buggy rev
        // read, giving alpha 64/255 rev vs 1 orig).
        int32_t alpha = 64;
        fx.atomic[0] = 1;
        fx.atomic[2] = 0;
        o.ret(withAlphaCb(fx.atomic, &alpha) == fx.atomic);
        outRender();
        fx.atomic[2] = 4;
        o.ret(withAlphaCb(fx.atomic, &alpha) == fx.atomic);
        outRender();
        fx.atomic[2] = 0;
        // Fading setup/reset: modelInfo flags+0x2C bit2 ->
        // render state 11 = 2 / 6.
        alignas(8) unsigned char modelInfo[0x80] = {};
        for (uint32_t flags : {0u, 4u, 0xFFu}) {
            poke<uint32_t>(modelInfo, 0x2C, flags);
            setupFading(modelInfo, 100);
            outRender();
            resetFading(modelInfo);
            outRender();
        }
        poke<uint32_t>(modelInfo, 0x2C, 4);
        fadingAtomic(modelInfo, fx.atomic, 32);
        outRender();
        // FadingClump: two atomics flags&4 in clump list.
        fx.atomic[2] = 4;
        fx2.atomic[2] = 4;
        poke<void*>(fx.clump, 0x10, fx.atomic + 0x60);
        poke<void*>(fx.clump, 0x18, fx2.atomic + 0x60);
        poke<void*>(fx.atomic, 0x60, fx2.atomic + 0x60);
        poke<void*>(fx.atomic, 0x68, fx.clump + 0x10);
        poke<void*>(fx2.atomic, 0x60, fx.clump + 0x10);
        poke<void*>(fx2.atomic, 0x68, fx.atomic + 0x60);
        fadingClump(modelInfo, fx.clump, 200);
        outRender();
        fx.atomic[2] = 0;
        fx2.atomic[2] = 0;
        // FadingClumpCB / Ped: clump alpha modulation.
        for (int32_t clumpAlpha : {0xFF, 128, 0}) {
            fx.setClumpAlpha(clumpAlpha);
            o.ret(fadingClumpCb(fx.atomic) == fx.atomic);
            outRender();
        }
        fx.setClumpAlpha(0xFF);
        fx.setClumpPos({0, 0, 0});
        env.cameraPos = {0, 0, 0};
        o.ret(ped(fx.atomic) == fx.atomic);
        outRender();
        fx.setClumpPos({100, 0, 0}); // distSq > pedLod 900
        o.ret(ped(fx.atomic) == fx.atomic);
        outRender();
        fx.setClumpPos({0, 0, 0});
        // Weapon: lodDistance * LODDistMultiplier gate.
        unsigned char* theCamera = s.data<unsigned char>("TheCamera");
        if (theCamera) {
            float savedLod = at<float>(theCamera, 0xF4);
            poke<float>(theCamera, 0xF4, 2.0f);
            poke<float>(modelInfo, 0x38, 10); // lod 20, sq 400
            poke<void*>(fx.clumpFrame, 0xC8, modelInfo);
            fx.setClumpPos({10, 0, 0});
            o.ret(weapon(fx.atomic) == fx.atomic);
            outRender();
            fx.setClumpPos({30, 0, 0});
            o.ret(weapon(fx.atomic) == fx.atomic);
            outRender();
            poke<float>(theCamera, 0xF4, savedLod);
        }
        fx.setClumpPos({0, 0, 0});
        // SetTextureCB + Player: material texture replaced
        // from CWorld::Players+0x1C8.
        alignas(8) unsigned char material[0x80] = {};
        alignas(8) unsigned char texOld[0x68] = {};
        alignas(8) unsigned char texNew[0x68] = {};
        poke<int32_t>(texOld, 0x64, 5);
        poke<int32_t>(texNew, 0x64, 5);
        poke<void*>(material, 0, texOld);
        o.ret(setTextureCb(material, texNew) == material);
        o.ret(at<void*>(material, 0) == texNew);
        o.ret(at<int32_t>(texOld, 0x64));
        o.ret(at<int32_t>(texNew, 0x64));
        unsigned char* players = s.data<unsigned char>(
            "_ZN6CWorld7PlayersE");
        if (players) {
            void* savedTex = at<void*>(players, 0x1C8);
            void* materialPtrs[1] = {material};
            poke<void*>(fx.geometry, 0x28, materialPtrs);
            poke<int32_t>(fx.geometry, 0x30, 1);
            poke<void*>(material, 0, texOld);
            poke<int32_t>(texOld, 0x64, 5);
            poke<int32_t>(texNew, 0x64, 5);
            poke<void*>(players, 0x1C8, texNew);
            o.ret(player(fx.atomic) == fx.atomic);
            o.ret(at<void*>(material, 0) == texNew);
            o.ret(at<int32_t>(texOld, 0x64));
            o.ret(at<int32_t>(texNew, 0x64));
            outRender();
            poke<void*>(players, 0x1C8, nullptr);
            poke<void*>(material, 0, texOld);
            o.ret(player(fx.atomic) == fx.atomic);
            o.ret(at<void*>(material, 0) == texOld);
            outRender();
            poke<void*>(players, 0x1C8, savedTex);
        }
        env.restore();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_vis_render_basic");
}

DT_TEST(w22vis, w22_vis_render_vehicle,
        "_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins21RenderTrainHiDetailCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins26RenderTrainHiDetailAlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins41RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins34RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins39RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleLoDetailCB_BoatEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleHiDetailCB_BoatEP8RpAtomic",
        "_ZN18CVisibilityPlugins33RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        VisEnv env;
        if (!env.init(s)) return o;
        env.initialiseLists();
        using AtomicFn = void* (*)(void*);
        auto reallyLow = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
        auto hiDetail = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic");
        auto hiAlpha = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic");
        auto heli = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCBEP8RpAtomic");
        auto heliTail = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCBEP8RpAtomic");
        auto train = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins21RenderTrainHiDetailCBEP8RpAtomic");
        auto trainAlpha = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins26RenderTrainHiDetailAlphaCBEP8RpAtomic");
        auto reallyLowBig = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins41RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic");
        auto hiBig = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins34RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic");
        auto hiAlphaBig = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins39RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic");
        auto loBoat = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins28RenderVehicleLoDetailCB_BoatEP8RpAtomic");
        auto hiBoat = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins28RenderVehicleHiDetailCB_BoatEP8RpAtomic");
        auto hiAlphaBoat = s.fn<AtomicFn>(
            "_ZN18CVisibilityPlugins33RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic");
        VisFixture fx;
        fx.init();
        const void* atomicTable[1] = {fx.atomic};
        // Dot control: camera at origin, atomic LTM pos
        // (10,0,0), clump LTM identity. flags 0x04 -> dot
        // +10 (cull candidate), 0x08 -> dot -10, 0 -> dot 0.
        env.cameraPos = {0, 0, 0};
        fx.setAtomicPos({10, 0, 0});
        fx.setClumpPos({0, 0, 0});
        auto scenario = [&](AtomicFn cb, float dist, uint16_t id,
                            int32_t clumpAlpha = 0xFF) {
            env.clearLists();
            fx.init();
            fx.setAtomicPos({10, 0, 0});
            fx.setClumpPos({0, 0, 0});
            fx.setId(id);
            fx.setClumpAlpha(clumpAlpha);
            *env.vehicleDist = dist;
            g_nodeLog.clear();
            g_log.clear();
            o.ret(cb(fx.atomic) == fx.atomic);
            o.ret((int32_t)g_nodeLog.size());
            o.ret(fx.id());
            o.val(env.alphaModulate());
            env.outList(o, "_ZN18CVisibilityPlugins11m_alphaListE",
                        atomicTable, 1);
            env.outList(o,
                        "_ZN18CVisibilityPlugins21m_alphaBoatAtomicListE",
                        atomicTable, 1);
        };
        // dists: multiPass 500, lod0 1000, bigLod 2000,
        // cullComps 100, cullBig 50.
        for (float dist : {0.0f, 75.0f, 500.0f, 1500.0f, 2500.0f}) {
            scenario(reallyLow, dist, 0);
            scenario(reallyLow, dist, 0, 128);
            scenario(loBoat, dist, 0);
            scenario(reallyLowBig, dist, 0);
            scenario(hiBoat, dist, 0);
        }
        for (float dist : {0.0f, 75.0f, 500.0f, 1500.0f, 2500.0f})
            for (uint16_t id : {(uint16_t)0, (uint16_t)0x04,
                                (uint16_t)0x08, (uint16_t)0x84,
                                (uint16_t)0x404, (uint16_t)0x40,
                                (uint16_t)0x44}) {
                scenario(hiDetail, dist, id);
                scenario(train, dist, id);
                scenario(hiBig, dist, id);
            }
        for (float dist : {0.0f, 75.0f, 500.0f, 1500.0f, 2500.0f})
            for (uint16_t id : {(uint16_t)0, (uint16_t)0x04,
                                (uint16_t)0x08, (uint16_t)0x84,
                                (uint16_t)0x404, (uint16_t)0x40,
                                (uint16_t)0x44}) {
                scenario(hiAlpha, dist, id);
                scenario(trainAlpha, dist, id);
                scenario(hiAlphaBig, dist, id);
                scenario(hiAlphaBoat, dist, id);
            }
        for (float dist : {0.0f, 500.0f, 1500.0f, 2500.0f}) {
            scenario(heli, dist, 0);
            scenario(heliTail, dist, 0);
        }
        // Alpha list full: hi-detail alpha renders directly.
        {
            env.clearLists();
            using InsertFn = bool (*)(void*, float);
            auto insert = s.fn<InsertFn>(
                "_ZN18CVisibilityPlugins26InsertAtomicIntoSortedListEP8RpAtomicf");
            alignas(8) static unsigned char filler[0xC0];
            for (int i = 0; i < 20; ++i)
                o.ret(insert(filler, (float)i));
            fx.init();
            fx.setAtomicPos({10, 0, 0});
            fx.setClumpPos({0, 0, 0});
            fx.setId(0);
            *env.vehicleDist = 0;
            g_nodeLog.clear();
            o.ret(hiAlpha(fx.atomic) == fx.atomic);
            o.ret((int32_t)g_nodeLog.size());
            o.ret(fx.id());
            env.clearLists();
        }
        env.restore();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, "w22_vis_render_vehicle");
}

// Batch36 split per-entry: the combined case timed out
// with no checkpoint, so each render-list entry is its
// own case (same 5 symbols, claimed once each) and a
// hang/crash in one no longer masks the other four.
void runVisLists(dt::Ctx& c, int mode, const char* what) {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        VisEnv env;
        if (!env.init(s)) return o;
        env.initialiseLists();
        using VoidFn = void (*)();
        auto renderAlpha = s.fn<VoidFn>(
            "_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv");
        auto renderBoat = s.fn<VoidFn>(
            "_ZN18CVisibilityPlugins22RenderBoatAlphaAtomicsEv");
        auto renderFading = s.fn<VoidFn>(
            "_ZN18CVisibilityPlugins20RenderFadingEntitiesEv");
        auto renderUnderwater = s.fn<VoidFn>(
            "_ZN18CVisibilityPlugins30RenderFadingUnderwaterEntitiesEv");
        auto renderReally = s.fn<VoidFn>(
            "_ZN18CVisibilityPlugins27RenderReallyDrawLastObjectsEv");
        alignas(8) unsigned char objs[3][0x10] = {};
        void* objPtrs[3] = {objs[0], objs[1], objs[2]};
        const void* objTable[3] = {objs[0], objs[1], objs[2]};
        float dists[3] = {1, 2, 3};
        auto outRender = [&]() {
            o.ret((int32_t)g_listLog.size());
            for (auto& pr : g_listLog) {
                o.ret(ptrIndex(pr.first, objTable, 3));
                o.val(pr.second);
            }
            g_listLog.clear();
            for (const LogEnt& le : g_log) {
                o.ret(le.id);
                o.ret((int32_t)le.a);
                o.ret((int32_t)le.b);
            }
            g_log.clear();
        };
        if (mode == 0) {
            env.buildList(
                "_ZN18CVisibilityPlugins11m_alphaListE",
                objPtrs, dists, 3);
            renderAlpha();
            outRender();
            env.clearLists();
        }
        if (mode == 1) {
            env.buildList(
                "_ZN18CVisibilityPlugins21m_alphaBoatAtomicListE",
                objPtrs, dists, 2);
            renderBoat();
            outRender();
            env.clearLists();
        }
        if (mode == 2) {
            env.buildList(
                "_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",
                objPtrs, dists, 3);
            renderUnderwater();
            outRender();
            env.clearLists();
        }
        // ReallyDrawLast: render states + ambient/directional
        // + list. Seed pAmbient/pDirect lights.
        if (mode == 3) {
        void** pAmbient = s.data<void*>("pAmbient");
        void** pDirect = s.data<void*>("pDirect");
        float* ambientFrame = s.data<float>(
            "AmbientLightColourForFrame");
        if (pAmbient && pDirect && ambientFrame) {
            void* savedAmbient = *pAmbient;
            void* savedDirect = *pDirect;
            float savedColour[4];
            std::memcpy(savedColour, ambientFrame, 16);
            alignas(8) unsigned char ambientLight[0x68] = {};
            alignas(8) unsigned char directLight[0x68] = {};
            directLight[2] = 1; // LightFlags
            *pAmbient = ambientLight;
            *pDirect = directLight;
            float colour[4] = {0.2f, 0.4f, 0.6f, 1.0f};
            std::memcpy(ambientFrame, colour, 16);
            env.buildList(
                "_ZN18CVisibilityPlugins25m_alphaReallyDrawLastListE",
                objPtrs, dists, 3);
            renderReally();
            outRender();
            o.mem(ambientLight + 0x2C, 16); // light colour
            o.ret(ambientLight[3]);         // privateFlags
            o.ret(directLight[2]);
            env.clearLists();
            *pAmbient = savedAmbient;
            *pDirect = savedDirect;
            std::memcpy(ambientFrame, savedColour, 16);
        }
        }
        // FadingEntities: quality 3 double-pass with skip
        // toggles, other quality single pass; boat inline.
        if (mode == 4) {
        unsigned char* mobileSettings = s.data<unsigned char>(
            "_ZN14MobileSettings8settingsE");
        uint8_t* skipBlend = s.data<uint8_t>("skipBlendRender");
        uint8_t* skipNonblend = s.data<uint8_t>(
            "skipNonblendRender");
        if (mobileSettings && skipBlend && skipNonblend) {
            int32_t savedQuality =
                at<int32_t>(mobileSettings, 0x10);
            uint8_t savedBlend = *skipBlend;
            uint8_t savedNonblend = *skipNonblend;
            for (int32_t quality : {3, 1, 0}) {
                poke<int32_t>(mobileSettings, 0x10, quality);
                *skipBlend = 0;
                *skipNonblend = 0;
                env.buildList(
                    "_ZN18CVisibilityPlugins17m_alphaEntityListE",
                    objPtrs, dists, 2);
                env.buildList(
                    "_ZN18CVisibilityPlugins21m_alphaBoatAtomicListE",
                    objPtrs + 2, dists + 2, 1);
                renderFading();
                outRender();
                o.ret(*skipBlend);
                o.ret(*skipNonblend);
                env.clearLists();
            }
            poke<int32_t>(mobileSettings, 0x10, savedQuality);
            *skipBlend = savedBlend;
            *skipNonblend = savedNonblend;
        }
        }
        env.restore();
        return o;
    };
    Out oo = run(e.o), orr = run(e.r);
    cmpOut(c, oo, orr, what);
}
DT_TEST(w22vis, w22_vis_render_lists_alpha,
        "_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv") {
    runVisLists(c, 0, "w22_vis_render_lists_alpha");
}
DT_TEST(w22vis, w22_vis_render_lists_boat,
        "_ZN18CVisibilityPlugins22RenderBoatAlphaAtomicsEv") {
    runVisLists(c, 1, "w22_vis_render_lists_boat");
}
DT_TEST(w22vis, w22_vis_render_lists_underwater,
        "_ZN18CVisibilityPlugins30RenderFadingUnderwaterEntitiesEv") {
    runVisLists(c, 2, "w22_vis_render_lists_underwater");
}
DT_TEST(w22vis, w22_vis_render_lists_really,
        "_ZN18CVisibilityPlugins27RenderReallyDrawLastObjectsEv") {
    runVisLists(c, 3, "w22_vis_render_lists_really");
}
DT_TEST(w22vis, w22_vis_render_lists_fading,
        "_ZN18CVisibilityPlugins20RenderFadingEntitiesEv") {
    runVisLists(c, 4, "w22_vis_render_lists_fading");
}

} // namespace wave22_vis

// Diag batch37 (0 klaim): membelah crash cluster pipe
// (heap/build/clone/node_ops/cluster_*/packet, lifecycle
// pass) dan fail w28_worldpipe createSector /
// w28_module_opens WorldOpen, yang sama-sama bermuara ke
// RxPipelineCreate+Lock+AddFragment(nodeDef sector)+
// Unlock. Satu sisi per case, checkpoint sebelum/sesudah
// tiap langkah; crash menunjuk langkah+sisi persis.
// Integrator: regen cases.inc.
namespace wave22_diag {
using namespace wave22;
void diagHeap(dt::Ctx& c, bool revSide) {
    Eng e;
    if (!openEngine(c, e)) return;
    const Side& s = revSide ? e.r : e.o;
    using CreateFn = void* (*)(uint32_t);
    using AllocFn = void* (*)(void*, uint32_t);
    using FreeFn = void (*)(void*, void*);
    using DestroyFn = void (*)(void*);
    auto create = s.fn<CreateFn>("_Z12RxHeapCreatej");
    auto alloc = s.fn<AllocFn>("_Z11RxHeapAllocP6RxHeapj");
    auto freeFn = s.fn<FreeFn>("_Z10RxHeapFreeP6RxHeapPv");
    auto destroy = s.fn<DestroyFn>("_Z13RxHeapDestroyP6RxHeap");
    if (!create || !alloc || !freeFn || !destroy) return;
    for (uint32_t heapSize : {0u, 4096u, 65536u}) {
        c.check(true, "w22 diag heap sebelum create");
        void* heap = create(heapSize);
        c.check(heap != nullptr, "w22 diag heap create non-null");
        if (!heap) continue;
        c.check(true, "w22 diag heap sebelum alloc");
        void* block = alloc(heap, 512);
        c.check(block != nullptr, "w22 diag heap alloc non-null");
        if (block) freeFn(heap, block);
        c.check(true, "w22 diag heap sebelum destroy");
        destroy(heap);
        c.check(true, "w22 diag heap sesudah destroy");
    }
}
void diagPipe(dt::Ctx& c, bool revSide) {
    Eng e;
    if (!openEngine(c, e)) return;
    const Side& s = revSide ? e.r : e.o;
    int32_t* offsetSlot = s.data<int32_t>("_rxPipelineGlobalsOffset");
    if (!offsetSlot) return;
    int32_t savedOffset = *offsetSlot;
    *offsetSlot = kOffPipeGlobals;
    std::memset(s.eng + kOffPipeGlobals, 0, 0x98);
    using BoolFn = int32_t (*)();
    c.check(true, "w22 diag pipe sebelum _rxPipelineOpen");
    int32_t ok = s.fn<BoolFn>("_Z15_rxPipelineOpenv")();
    c.check(ok != 0, "w22 diag _rxPipelineOpen ok");
    void** heapGlobal = s.data<void*>("_rxHeapGlobal");
    c.check(heapGlobal && *heapGlobal != nullptr,
            "w22 diag _rxHeapGlobal non-null");
    using GetDefFn = void* (*)();
    auto getSector = s.fn<GetDefFn>(
        "_Z44RxNodeDefinitionGetOpenGLWorldSectorAllInOnev");
    auto getAtomic = s.fn<GetDefFn>(
        "_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev");
    c.check(true, "w22 diag sebelum nodeDef sector");
    void* sectorDef = getSector ? getSector() : nullptr;
    c.check(sectorDef != nullptr, "w22 diag nodeDef sector non-null");
    c.check(true, "w22 diag sebelum nodeDef atomic");
    void* atomicDef = getAtomic ? getAtomic() : nullptr;
    c.check(atomicDef != nullptr, "w22 diag nodeDef atomic non-null");
    using CreateFn = void* (*)();
    using LockFn = void* (*)(void*);
    using AddFn = void* (*)(void*, void*, void*, void*);
    auto create = s.fn<CreateFn>("_Z16RxPipelineCreatev");
    auto lock = s.fn<LockFn>("_Z14RxPipelineLockP10RxPipeline");
    auto add = s.fn<AddFn>(
        "_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
    auto unlock = s.fn<LockFn>("_Z18RxLockedPipeUnlockP10RxPipeline");
    auto destroy = s.fn<void (*)(void*)>(
        "_Z18_rxPipelineDestroyP10RxPipeline");
    if (create && lock && add && unlock && sectorDef) {
        c.check(true, "w22 diag sebelum RxPipelineCreate");
        void* pipe = create();
        c.check(pipe != nullptr, "w22 diag RxPipelineCreate non-null");
        if (pipe) {
            c.check(true, "w22 diag sebelum RxPipelineLock");
            void* locked = lock(pipe);
            c.check(locked != nullptr, "w22 diag RxPipelineLock non-null");
            if (locked) {
                c.check(true, "w22 diag sebelum AddFragment sector");
                void* added = add(locked, nullptr, sectorDef, nullptr);
                c.check(added != nullptr,
                        "w22 diag AddFragment sector non-null");
                c.check(true, "w22 diag sebelum Unlock");
                void* unlocked = unlock(added ? added : locked);
                c.check(unlocked != nullptr, "w22 diag Unlock non-null");
            }
            if (destroy) destroy(pipe);
        }
    }
    s.fn<BoolFn>("_Z16_rxPipelineClosev")();
    *offsetSlot = savedOffset;
}
DT_TEST(w22pipe, w22_diag_heap_orig) { diagHeap(c, false); }
DT_TEST(w22pipe, w22_diag_heap_rev) { diagHeap(c, true); }
DT_TEST(w22pipe, w22_diag_pipe_orig) { diagPipe(c, false); }
DT_TEST(w22pipe, w22_diag_pipe_rev) { diagPipe(c, true); }
} // namespace wave22_diag
