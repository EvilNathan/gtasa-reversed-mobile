// Differential A/B wave 24: _ZL murni belum ter-cover
// (device-test/proposals/ZL-ALIAS.md). Accounting di HEAD
// 5fa4b3b (verified 12.636/18.265): ledger _ZL 440 baris /
// 437 nama unik, 390 belum verified. Hitung ulang terhadap
// semua native/tests/*.cpp yang ada (termasuk test_wave25.cpp
// worker paralel): 307 baris _ZL belum verified belum disebut
// di test mana pun. Dari 307 itu: 4 baris jpeg duplikat nama
// (start_pass_coef x2, compress_output x2; 2 baris duplikat
// lain sudah disebut) TIDAK diklaim sesuai tugas, dan 3 nama
// non-murni T+t (BMPImageSetSpan, ClumpAtomicCloneAndAttach,
// MoveTexturesCB) juga tidak diklaim. Jadi pool _ZL murni
// belum ter-cover = 300 (proposal menulis 301; selisih 1 dari
// hitung ulang ini dilaporkan apa adanya).
//
// File ini mengklaim 186 simbol dalam 17 case,
// semuanya dipanggil literal di body case-nya (dicek statis),
// fixture fabrikasi, tanpa check(true) skeleton. Sisa _ZL
// murni belum ter-cover sesudah file ini: 114
// (mayoritas render GL/JNI/PadHandler, mesh/native stream
// WorldObj, tri-strip, dan jpeg controller yang butuh state
// hidup/GL sehingga tidak jujur sebagai A/B langsung di sini).
//
// Pola test_wave22.cpp: blok RwGlobals fabrikasi per sisi,
// stub pencatat stdFunc/device, modul dibuka di offset tetap,
// plugin attach prasyarat tidak diklaim. Pointer
// dinormalisasi (null/non-null/relasi/indeks), alamat mentah
// tidak dibandingkan antar sisi.
// BELUM TERBUKTI: file ini belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan build/run/commit).
#define _GNU_SOURCE 1
#include "../framework.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace wave24 {

struct V3 { float x, y, z; };
struct Mat {
    V3 right; uint32_t flags;
    V3 up;    uint32_t pad1;
    V3 at;    uint32_t pad2;
    V3 pos;   uint32_t pad3;
};
struct RwErrorA { int32_t pluginID, errorCode; };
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
    return 0;
}
int32_t fexistStub(const char* name) {
    return name && std::strstr(name, "exist") ? 1 : 0;
}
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
// Native texture getSize/write stdFunc (eng+0x148/+0x158):
// deterministic size + byte pattern, recorded.
int32_t nativeTexSizeStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({40, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    if (a) *static_cast<int32_t*>(a) = 0x24;
    return g_stubRet;
}
int32_t nativeTexWriteStub(void* a, void* b, void* c, void* d) {
    g_log.push_back({41, (intptr_t)a, (intptr_t)b, (intptr_t)c,
                     (intptr_t)d});
    return g_stubRet;
}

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
    kOffWorld = 0x8C0, kOffWorldObj = 0x8D0, kOffSector = 0x8E0,
    kOffColor = 0x8F0, kOffPipe = 0x900, kOffIm3D = 0xA00,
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
        poke<void*>(s.eng, 0x148, (void*)&nativeTexSizeStub);
        poke<void*>(s.eng, 0x158, (void*)&nativeTexWriteStub);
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
void outStream(Out& o, const Side& s, void* stream) {
    o.ret((int32_t)streamPos(stream));
    std::vector<uint8_t> b = closeStreamBytes(s, stream);
    o.ret((int32_t)b.size());
    o.bytes.insert(o.bytes.end(), b.begin(), b.end());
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

// Plugin/world setup (wave15 pattern, unclaimed prerequisites):
// world attach, optional family attach, render-pipeline open,
// optional family open, world + world-object open, module opens.
void moduleOpens(const Side& s) {
    openStreamModule(s);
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
    openModule(s, "_Z12_rwImageOpenPvii", kOffImage, 0x238);
    openModule(s, "_Z16_rwResourcesOpenPvii", kOffResources, 0x48);
}
void setupWorld(const Side& s, const char* familyAttach,
                const char* familyOpen) {
    using AttachFn = int32_t (*)();
    s.fn<AttachFn>("_Z19RpWorldPluginAttachv")();
    if (familyAttach) s.fn<AttachFn>(familyAttach)();
    openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe, 0x98);
    if (familyOpen)
        s.fn<OpenFn>(familyOpen)(s.eng, 0, 0);
    s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
    s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj, 0x10);
    // World globals fabrication if WorldOpen failed early
    // (wave15 ensureWorldGlobals).
    if (!at<void*>(s.eng, kOffWorld) ||
        !at<void*>(s.eng, kOffWorld + 8) ||
        !at<void*>(s.eng, kOffWorld + 0x10)) {
        if (!at<void*>(s.eng, kOffWorld)) {
            void* fl = s.fn<void* (*)(int32_t, int32_t, int32_t)>(
                "_Z16RwFreeListCreateiii")(0x20, 8, 4);
            poke<void*>(s.eng, kOffWorld, fl);
        }
        poke<void*>(s.eng, kOffWorld + 8, s.eng + kOffWorld + 8);
        poke<void*>(s.eng, kOffWorld + 0x10, s.eng + kOffWorld + 8);
    }
    moduleOpens(s);
}

} // namespace wave24

// ================= pure string/vector/matrix/quat (14) ============
namespace wave24_pure {
using namespace wave24;
DT_TEST(wave24, w24_string_vector_matrix_quat,
        "_ZL7StrRChrPKci", "_ZL6StrChrPKci", "_ZL7StrICmpPKcS0_", "_ZL6StrUprPc",
        "_ZL6StrLwrPc", "_ZL15VectorMultPointP5RwV3dPKS_PK11RwMatrixTag", "_ZL16VectorMultPointsP5RwV3dPKS_iPK11RwMatrixTag",
        "_ZL16VectorMultVectorP5RwV3dPKS_PK11RwMatrixTag", "_ZL17VectorMultVectorsP5RwV3dPKS_iPK11RwMatrixTag",
        "_ZL14MatrixMultiplyP11RwMatrixTagPKS_S2_", "_ZL19MatrixInvertGenericP11RwMatrixTagPKS_",
        "_ZL22QuatFromXDiagDomMatrixP6RtQuatPK11RwMatrixTag", "_ZL22QuatFromYDiagDomMatrixP6RtQuatPK11RwMatrixTag",
        "_ZL22QuatFromZDiagDomMatrixP6RtQuatPK11RwMatrixTag") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using StrChrFn = const char* (*)(const char*, int32_t);
        using StrICmpFn = int32_t (*)(const char*, const char*);
        using StrCaseFn = char* (*)(char*);
        auto strRChr = s.fn<StrChrFn>("_ZL7StrRChrPKci");
        auto strChr = s.fn<StrChrFn>("_ZL6StrChrPKci");
        auto strICmp = s.fn<StrICmpFn>("_ZL7StrICmpPKcS0_");
        auto strUpr = s.fn<StrCaseFn>("_ZL6StrUprPc");
        auto strLwr = s.fn<StrCaseFn>("_ZL6StrLwrPc");
        const char* hay = "AbcXdefXghi";
        for (int32_t ch : {(int32_t)'X', (int32_t)'A', (int32_t)'i', (int32_t)'z', 0}) {
            const char* p = strChr(hay, ch);
            o.ret(p ? (int32_t)(p - hay) : -1);
            const char* q = strRChr(hay, ch);
            o.ret(q ? (int32_t)(q - hay) : -1);
        }
        o.ret(strChr("", 'a') ? 1 : 0);
        o.ret(strRChr("", 0) ? 1 : 0);
        for (auto pr : {std::pair<const char*, const char*>{"abc", "ABC"},
                        {"abc", "abd"}, {"abd", "abc"}, {"", ""},
                        {"a", ""}, {"", "a"}, {nullptr, "a"},
                        {"a", nullptr}, {nullptr, nullptr},
                        {"AbC123", "aBc123"}})
            o.ret(strICmp(pr.first, pr.second));
        char buf1[] = "aBc9zZ! q";
        o.retPtr(strUpr(buf1)); o.mem(buf1, sizeof buf1);
        char buf2[] = "AbC9Zz! Q";
        o.retPtr(strLwr(buf2)); o.mem(buf2, sizeof buf2);
        o.retPtr(strUpr(nullptr));
        o.retPtr(strLwr(nullptr));
        char empty[] = "";
        o.retPtr(strUpr(empty)); o.ret(empty[0]);

        using MultFn = V3* (*)(V3*, const V3*, const Mat*);
        using MultsFn = V3* (*)(V3*, const V3*, int32_t, const Mat*);
        auto multPoint = s.fn<MultFn>("_ZL15VectorMultPointP5RwV3dPKS_PK11RwMatrixTag");
        auto multPoints = s.fn<MultsFn>("_ZL16VectorMultPointsP5RwV3dPKS_iPK11RwMatrixTag");
        auto multVector = s.fn<MultFn>("_ZL16VectorMultVectorP5RwV3dPKS_PK11RwMatrixTag");
        auto multVectors = s.fn<MultsFn>("_ZL17VectorMultVectorsP5RwV3dPKS_iPK11RwMatrixTag");
        Mat m = identMat({10, -3, 2});
        m.right = {2, 0.5f, -1}; m.up = {0, 3, 0.25f};
        m.at = {-0.5f, 1, 4}; m.flags = 0;
        V3 in[4] = {{1, 2, 3}, {-4, 0.5f, 7}, {0, 0, 0}, {9, -8, 6}};
        V3 out[4];
        o.retPtr(multPoint(&out[0], &in[0], &m));
        o.mem(&out[0], 12);
        o.retPtr(multVector(&out[1], &in[1], &m));
        o.mem(&out[1], 12);
        o.retPtr(multPoints(out, in, 4, &m));
        o.mem(out, sizeof out);
        o.retPtr(multVectors(out, in, 4, &m));
        o.mem(out, sizeof out);
        o.retPtr(multPoints(out, in, 0, &m));
        // In-place singular.
        V3 ip = in[2];
        multPoint(&ip, &ip, &m);
        o.mem(&ip, 12);

        using MatMulFn = Mat* (*)(Mat*, const Mat*, const Mat*);
        using MatInvFn = Mat* (*)(Mat*, const Mat*);
        auto matMul = s.fn<MatMulFn>("_ZL14MatrixMultiplyP11RwMatrixTagPKS_S2_");
        auto matInv = s.fn<MatInvFn>("_ZL19MatrixInvertGenericP11RwMatrixTagPKS_");
        Mat a = identMat({1, 2, 3});
        a.right = {2, 0, 0}; a.up = {0, 3, 0}; a.at = {0, 0, 4};
        Mat b = identMat({-5, 6, 7});
        b.right = {0, 1, 0}; b.up = {-1, 0, 0}; b.at = {0, 0, 2};
        Mat r{};
        o.retPtr(matMul(&r, &a, &b)); outMat(o, r);
        o.retPtr(matMul(&r, &b, &a)); outMat(o, r);
        Mat id = identMat();
        o.retPtr(matMul(&r, &a, &id)); outMat(o, r);
        o.retPtr(matInv(&r, &a)); outMat(o, r);
        o.retPtr(matInv(&r, &b)); outMat(o, r);
        o.retPtr(matInv(&r, &id)); outMat(o, r);
        Mat sing = identMat({4, 5, 6});
        sing.right = {1, 2, 3}; sing.up = {2, 4, 6};
        sing.at = {0, 1, 0};
        o.retPtr(matInv(&r, &sing)); outMat(o, r);

        using QuatFn = float* (*)(float*, const Mat*);
        auto qx = s.fn<QuatFn>("_ZL22QuatFromXDiagDomMatrixP6RtQuatPK11RwMatrixTag");
        auto qy = s.fn<QuatFn>("_ZL22QuatFromYDiagDomMatrixP6RtQuatPK11RwMatrixTag");
        auto qz = s.fn<QuatFn>("_ZL22QuatFromZDiagDomMatrixP6RtQuatPK11RwMatrixTag");
        // Diagonal-dominant matrices per axis (trace branch).
        Mat mx = identMat(); mx.right.x = 3; mx.up.y = -1; mx.at.z = -1;
        Mat my = identMat(); my.right.x = -1; my.up.y = 3; my.at.z = -1;
        Mat mz = identMat(); mz.right.x = -1; mz.up.y = -1; mz.at.z = 3;
        float q[4];
        o.retPtr(qx(q, &mx)); o.mem(q, sizeof q);
        o.retPtr(qy(q, &my)); o.mem(q, sizeof q);
        o.retPtr(qz(q, &mz)); o.mem(q, sizeof q);
        o.retPtr(qx(q, &id)); o.mem(q, sizeof q);
        o.retPtr(qy(q, &id)); o.mem(q, sizeof q);
        o.retPtr(qz(q, &id)); o.mem(q, sizeof q);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_string_vector_matrix_quat");
}
} // namespace wave24_pure

// ================= pure misc (19) =================================
namespace wave24_misc {
using namespace wave24;
int32_t g_pngLog[8];
int32_t g_pngLogN = 0;
DT_TEST(wave24, w24_pure_misc,
        "_ZL13MallocWrapperP10RwFreeList", "_ZL11FreeWrapperP10RwFreeListPv",
        "_ZL24PluginDefaultConstructorPvii",
        "_ZL23PluginDefaultDestructorPvii", "_ZL17PluginDefaultCopyPvPKvii",
        "_ZL9PNGMallocP14png_struct_defm", "_ZL7PNGFreeP14png_struct_defPv", "_ZL8PNGWriteP14png_struct_defPhm",
        "_ZL8PNGFlushP14png_struct_def", "_ZL7PNGReadP14png_struct_defPhm", "_ZL18OpenGLNullStandardPvS_i",
        "_ZL22_rwGLRasterContextCtorPvii", "_ZL21SortVertsByMaterialCBPKvS0_",
        "_ZL24openglResEntryDestructorP10RwResEntry",
        "_ZL27setClumpForAllAtomicsFlagCBP8RpAtomicPv",
        "_ZL29clearClumpForAllAtomicsFlagCBP8RpAtomicPv",
        "_ZL8rwfexistPKc", "_ZL10rwES2fopenPKcS0_", "_ZL9AnimClosePvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        openStreamModule(s);
        // MallocWrapper/FreeWrapper: freelist entrySize at +0.
        using MallocWrapFn = void* (*)(void*);
        using FreeWrapFn = void* (*)(void*, void*);
        auto mallocWrap = s.fn<MallocWrapFn>("_ZL13MallocWrapperP10RwFreeList");
        auto freeWrap = s.fn<FreeWrapFn>("_ZL11FreeWrapperP10RwFreeListPv");
        alignas(8) unsigned char freeList[0x38] = {};
        poke<int32_t>(freeList, 0, 0x48);
        void* p = mallocWrap(freeList);
        o.retPtr(p);
        if (p) {
            std::memset(p, 0x5A, 0x48);
            o.ret(freeWrap(freeList, p) == freeList);
        }
        poke<int32_t>(freeList, 0, 0);
        p = mallocWrap(freeList);
        o.retPtr(p);
        if (p) o.ret(freeWrap(freeList, p) == freeList);
        o.ret(freeWrap(freeList, nullptr) == freeList);

        using CtorFn = void* (*)(void*, int32_t, int32_t);
        using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
        auto defCtor = s.fn<CtorFn>("_ZL24PluginDefaultConstructorPvii");
        auto defDtor = s.fn<CtorFn>("_ZL23PluginDefaultDestructorPvii");
        auto defCopy = s.fn<CopyFn>("_ZL17PluginDefaultCopyPvPKvii");
        alignas(8) unsigned char obj[0x40], obj2[0x40];
        std::memset(obj, 0xA5, sizeof obj);
        std::memset(obj2, 0x3C, sizeof obj2);
        o.ret(defCtor(obj, 8, 0x10) == obj);
        o.mem(obj, sizeof obj);
        o.ret(defDtor(obj, 8, 0x10) == obj);
        o.mem(obj, sizeof obj);
        o.ret(defCopy(obj2, obj, 8, 0x10) == obj2);
        o.mem(obj2, sizeof obj2);
        o.retPtr(defCtor(nullptr, 0, 0));
        o.retPtr(defDtor(nullptr, 0, 0));
        o.retPtr(defCopy(nullptr, nullptr, 0, 0));

        // PNG callbacks: io_ptr at png_struct+0x140 is RwStream.
        using PngMallocFn = void* (*)(void*, size_t);
        using PngFreeFn = void (*)(void*, void*);
        using PngIoFn = void (*)(void*, unsigned char*, size_t);
        using PngFlushFn = void (*)(void*);
        auto pngMalloc = s.fn<PngMallocFn>("_ZL9PNGMallocP14png_struct_defm");
        auto pngFree = s.fn<PngFreeFn>("_ZL7PNGFreeP14png_struct_defPv");
        auto pngWrite = s.fn<PngIoFn>("_ZL8PNGWriteP14png_struct_defPhm");
        auto pngFlush = s.fn<PngFlushFn>("_ZL8PNGFlushP14png_struct_def");
        auto pngRead = s.fn<PngIoFn>("_ZL7PNGReadP14png_struct_defPhm");
        alignas(8) unsigned char png[0x160] = {};
        void* pm = pngMalloc(png, 0x30);
        o.retPtr(pm);
        if (pm) { std::memset(pm, 0x11, 0x30); pngFree(png, pm); }
        pngFree(png, nullptr);
        void* ws = memStreamWrite(s);
        poke<void*>(png, 0x140, ws);
        unsigned char payload[10] = {1,2,3,4,5,6,7,8,9,10};
        pngWrite(png, payload, sizeof payload);
        pngFlush(png);
        o.ret((int32_t)streamPos(ws));
        std::vector<uint8_t> written = closeStreamBytes(s, ws);
        o.ret((int32_t)written.size());
        o.bytes.insert(o.bytes.end(), written.begin(), written.end());
        void* rs = memStreamRead(s, written.data(),
                                 (uint32_t)written.size());
        poke<void*>(png, 0x140, rs);
        unsigned char back[10] = {};
        pngRead(png, back, sizeof back);
        o.mem(back, sizeof back);
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);

        using NullStdFn = int32_t (*)(void*, void*, int32_t);
        auto nullStd = s.fn<NullStdFn>("_ZL18OpenGLNullStandardPvS_i");
        o.ret(nullStd(obj, obj2, 0));
        o.ret(nullStd(nullptr, nullptr, 7));
        using Ctor2Fn = void* (*)(void*, int32_t, int32_t);
        auto rasterCtor = s.fn<Ctor2Fn>("_ZL22_rwGLRasterContextCtorPvii");
        o.ret(rasterCtor(obj, 0x20, 4) == obj);
        o.retPtr(rasterCtor(nullptr, 0, 0));

        using SortFn = int32_t (*)(const void*, const void*);
        auto sortCb = s.fn<SortFn>("_ZL21SortVertsByMaterialCBPKvS0_");
        // SortVert: faceIndex 0, matIndex int16 +4, origIndex u16 +6.
        auto mkVert = [](int32_t face, int16_t mat, uint16_t orig) {
            std::array<unsigned char, 8> v{};
            std::memcpy(v.data(), &face, 4);
            std::memcpy(v.data() + 4, &mat, 2);
            std::memcpy(v.data() + 6, &orig, 2);
            return v;
        };
        auto v1 = mkVert(3, 2, 9), v2 = mkVert(1, 2, 4);
        auto v3 = mkVert(7, 5, 0), v4 = mkVert(7, 5, 0);
        o.ret(sortCb(v1.data(), v2.data()));
        o.ret(sortCb(v2.data(), v1.data()));
        o.ret(sortCb(v1.data(), v3.data()));
        o.ret(sortCb(v3.data(), v4.data()));
        o.ret(sortCb(v3.data(), v1.data()));

        using ResDtorFn = void (*)(void*);
        auto resDtor = s.fn<ResDtorFn>("_ZL24openglResEntryDestructorP10RwResEntry");
        alignas(8) unsigned char res[0x200] = {};
        // header +0x30, numMeshes u16 +0x32, instances +0x34
        // stride 0x58, emuArrayRef +0x18, indexData +0x40.
        poke<uint16_t>(res, 0x32, 2);
        void* idx0 = std::malloc(16);
        void* idx1 = std::malloc(16);
        poke<void*>(res, 0x34 + 0x40, idx0);
        poke<void*>(res, 0x34 + 0x58 + 0x40, idx1);
        resDtor(res);
        o.retPtr(at<void*>(res, 0x34 + 0x40));
        o.retPtr(at<void*>(res, 0x34 + 0x58 + 0x40));
        alignas(8) unsigned char res0[0x80] = {};
        poke<uint16_t>(res0, 0x32, 0);
        resDtor(res0);
        o.ret(at<uint16_t>(res0, 0x32));

        // Visibility flag callbacks: offset global + info id u16.
        using FlagCbFn = void* (*)(void*, void*);
        auto setFlag = s.fn<FlagCbFn>(
            "_ZL27setClumpForAllAtomicsFlagCBP8RpAtomicPv");
        auto clearFlag = s.fn<FlagCbFn>(
            "_ZL29clearClumpForAllAtomicsFlagCBP8RpAtomicPv");
        int32_t* offSlot = s.data<int32_t>(
            "_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
        if (offSlot) {
            int32_t saved = *offSlot;
            *offSlot = 0x40;
            alignas(8) unsigned char atomic[0x80] = {};
            poke<uint16_t>(atomic, 0x40, 0x00F0);
            o.ret(setFlag(atomic, (void*)(uintptr_t)0x0F0F) == atomic);
            o.ret(at<uint16_t>(atomic, 0x40));
            o.ret(clearFlag(atomic, (void*)(uintptr_t)0x00FF) == atomic);
            o.ret(at<uint16_t>(atomic, 0x40));
            o.ret(setFlag(atomic, nullptr) == atomic);
            o.ret(at<uint16_t>(atomic, 0x40));
            *offSlot = saved;
        }

        using FexistFn = int32_t (*)(const char*);
        auto rwfexist = s.fn<FexistFn>("_ZL8rwfexistPKc");
        o.ret(rwfexist("/dev/null"));
        o.ret(rwfexist("/nonexistent-w24/nope"));
        using Es2OpenFn = void* (*)(const char*, const char*);
        auto rwES2fopen = s.fn<Es2OpenFn>("_ZL10rwES2fopenPKcS0_");
        void* fh = rwES2fopen("/dev/null", "rb");
        o.retPtr(fh);
        // batch37: handle is an OS_FileOpen handle, not a
        // FILE* (Es2BaFsys.cpp rwES2fopen); fclose on it is
        // a fixture crash. Close via _rwES2fclose.
        if (fh)
            s.fn<int32_t (*)(void*)>("_Z12_rwES2fclosePv")(fh);
        o.retPtr(rwES2fopen("/nonexistent-w24/nope", "rb"));

        // AnimClose: module close callback (engine instance arg).
        auto animClose = s.fn<CtorFn>("_ZL9AnimClosePvii");
        o.ret(animClose(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_pure_misc");
}
} // namespace wave24_misc

// ================= PalQuant (6) ===================================
namespace wave24_palquant {
using namespace wave24;
DT_TEST(wave24, w24_palquant,
        "_ZL10CountLeafsP7OctNodei", "_ZL12ExtractNodesP7OctNodeP6RwRGBAii", "_ZL13DeleteOctTreeP10rwPalQuantP7OctNodei",
        "_ZL9nMaximizeP7OctNodeP3boxiPiP8LeafNode", "_ZL11assignindexP7OctNodeP6RwRGBAiP3boxi", "_ZL9addvolumeP7OctNodeP6RwRGBAiP3boxP8LeafNode") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        alignas(8) unsigned char pq[0x20] = {};
        o.ret(s.fn<int32_t (*)(void*)>(
            "_Z15_rwPalQuantInitP10rwPalQuant")(pq));
        void* root = at<void*>(pq, 0x10);
        o.retPtr(root);
        // Fabricated 32bpp image, 8x4, varied colours.
        alignas(8) unsigned char img[0x28] = {};
        static unsigned char pixels[8 * 4 * 4];
        for (int i = 0; i < 32; ++i) {
            pixels[i * 4 + 0] = (unsigned char)(i * 37 % 256);
            pixels[i * 4 + 1] = (unsigned char)(i * 91 % 256);
            pixels[i * 4 + 2] = (unsigned char)(i * 53 % 256);
            pixels[i * 4 + 3] = 255;
        }
        poke<int32_t>(img, 0x04, 8);
        poke<int32_t>(img, 0x08, 4);
        poke<int32_t>(img, 0x0C, 32);
        poke<int32_t>(img, 0x10, 32);
        poke<void*>(img, 0x18, pixels);
        s.fn<void (*)(void*, void*, float)>(
            "_Z19_rwPalQuantAddImageP10rwPalQuantP7RwImagef")(
            pq, img, 1.0f);
        using CountFn = int32_t (*)(void*, int32_t);
        using ExtractFn = int32_t (*)(void*, unsigned char*,
                                      int32_t, int32_t);
        using DeleteFn = void (*)(void*, void*, int32_t);
        using NMaxFn = float (*)(void*, unsigned char*, int32_t,
                                 int32_t*, unsigned char*);
        using AssignFn = void (*)(void*, unsigned char*, int32_t,
                                  unsigned char*, int32_t);
        using AddVolFn = void (*)(void*, unsigned char*, int32_t,
                                  unsigned char*, unsigned char*);
        auto countLeafs = s.fn<CountFn>("_ZL10CountLeafsP7OctNodei");
        auto extract = s.fn<ExtractFn>("_ZL12ExtractNodesP7OctNodeP6RwRGBAii");
        auto deleteTree = s.fn<DeleteFn>("_ZL13DeleteOctTreeP10rwPalQuantP7OctNodei");
        auto nMax = s.fn<NMaxFn>("_ZL9nMaximizeP7OctNodeP3boxiPiP8LeafNode");
        auto assignIdx = s.fn<AssignFn>("_ZL11assignindexP7OctNodeP6RwRGBAiP3boxi");
        auto addVol = s.fn<AddVolFn>("_ZL9addvolumeP7OctNodeP6RwRGBAiP3boxP8LeafNode");
        o.ret(countLeafs(root, 5));
        o.ret(countLeafs(root, 0));
        o.ret(countLeafs(nullptr, 5));
        o.ret(countLeafs(root, 2));
        unsigned char palette[256 * 4];
        std::memset(palette, 0xEE, sizeof palette);
        int32_t n = extract(root, palette, 0, 5);
        o.ret(n);
        o.mem(palette, (size_t)(n > 0 ? n * 4 : 0));
        o.ret(extract(nullptr, palette, 7, 5));
        // Whole-cube volume + assign + maximize per channel.
        unsigned char origin[4] = {0, 0, 0, 0};
        unsigned char wholeBox[8] = {0, 0, 0, 0, 32, 32, 32, 32};
        alignas(8) unsigned char volume[0x1C] = {};
        addVol(root, origin, 5, wholeBox, volume);
        o.mem(volume, sizeof volume);
        unsigned char halfBox[8] = {0, 0, 0, 0, 16, 32, 32, 32};
        alignas(8) unsigned char volume2[0x1C] = {};
        addVol(root, origin, 5, halfBox, volume2);
        o.mem(volume2, sizeof volume2);
        addVol(nullptr, origin, 5, wholeBox, volume2);
        o.mem(volume2, sizeof volume2);
        assignIdx(root, origin, 5, halfBox, 42);
        // Re-extract: palIndex side effect is internal; palette
        // bytes must stay identical.
        std::memset(palette, 0xEE, sizeof palette);
        n = extract(root, palette, 3, 5);
        o.ret(n);
        o.mem(palette, (size_t)(n > 3 ? n * 4 : 0));
        assignIdx(nullptr, origin, 5, halfBox, 1);
        for (int32_t dir = 0; dir <= 5; ++dir) {
            int32_t cut = -99;
            float gain = nMax(root, wholeBox, dir, &cut, volume);
            o.val(gain);
            o.ret(cut);
        }
        unsigned char emptyBox[8] = {10, 0, 0, 0, 10, 32, 32, 32};
        int32_t cut = -99;
        o.val(nMax(root, emptyBox, 1, &cut, volume));
        o.ret(cut);
        deleteTree(pq, nullptr, 5);
        deleteTree(pq, root, 5);
        poke<void*>(pq, 0x10, nullptr);
        // Term without root: frees freelist/Mcube/Mvv.
        s.fn<void (*)(void*)>("_Z15_rwPalQuantTermP10rwPalQuant")(pq);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_palquant");
}
} // namespace wave24_palquant

// ================= NodeName / Pipeline / OpenGLLights (14) ========
namespace wave24_plugins_small {
using namespace wave24;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);

DT_TEST(wave24, w24_nodename,
        "_ZL19NodeNameConstructorPvii", "_ZL18NodeNameDestructorPvii",
        "_ZL12NodeNameCopyPvPKvii", "_ZL18NodeNameStreamReadP8RwStreamiPvii",
        "_ZL19NodeNameStreamWriteP8RwStreamiPKvii", "_ZL21NodeNameStreamGetSizePKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, "_Z20NodeNamePluginAttachv", nullptr);
        auto ctor = s.fn<CtorFn>("_ZL19NodeNameConstructorPvii");
        auto dtor = s.fn<CtorFn>("_ZL18NodeNameDestructorPvii");
        auto copy = s.fn<CopyFn>("_ZL12NodeNameCopyPvPKvii");
        auto read = s.fn<StreamFn>("_ZL18NodeNameStreamReadP8RwStreamiPvii");
        auto write = s.fn<StreamCFn>("_ZL19NodeNameStreamWriteP8RwStreamiPKvii");
        auto getSize = s.fn<SizeFn>("_ZL21NodeNameStreamGetSizePKvii");
        alignas(8) unsigned char frame[0x400], frame2[0x400];
        std::memset(frame, 0xA5, sizeof frame);
        std::memset(frame2, 0xA5, sizeof frame2);
        o.ret(ctor(frame, 0, 0) == frame);
        o.ret(getSize(frame, 0, 0));
        // Stream read a name (length arg = bytes in stream).
        const char name[] = "BoneNode_01\0\0\0\0\0";
        void* rs = memStreamRead(s, (const uint8_t*)name, 16);
        o.retPtr(read(rs, 16, frame, 0, 0));
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);
        o.ret(getSize(frame, 0, 0));
        void* ws = memStreamWrite(s);
        o.retPtr(write(ws, 16, frame, 0, 0));
        outStream(o, s, ws);
        o.ret(copy(frame2, frame, 0, 0) == frame2);
        o.ret(getSize(frame2, 0, 0));
        void* ws2 = memStreamWrite(s);
        o.retPtr(write(ws2, 0x18, frame2, 0, 0));
        outStream(o, s, ws2);
        o.ret(dtor(frame, 0, 0) == frame);
        o.ret(getSize(frame, 0, 0));
        // Long name truncation via copy source stream read.
        char longName[0x20];
        std::memset(longName, 'x', sizeof longName);
        void* rs2 = memStreamRead(s, (const uint8_t*)longName,
                                  sizeof longName);
        o.retPtr(read(rs2, 0x20, frame2, 0, 0));
        closeStreamBytes(s, rs2);
        o.ret(getSize(frame2, 0, 0));
        void* ws3 = memStreamWrite(s);
        o.retPtr(write(ws3, 0x18, frame2, 0, 0));
        outStream(o, s, ws3);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_nodename");
}

// Get/SetFrameNodeName (batch25 S8): klaim dipindah dari
// wave19/nodename_pre_attach yang hanya melatih jalur
// pra-attach (lemah, spot-audit batch21). Case ini melatih
// pra-attach (offset .bss 0: Get null, Set no-op) DAN
// pasca-attach per sisi (openEngine + setupWorld dengan
// NodeNamePluginAttach, pola w24_nodename di atas; attach
// sendiri prasyarat tak diklaim di sini). Offset plugin
// tidak diasumsikan nilainya: dicatat relatif ke frame dan
// dibandingkan antar sisi, di luar rentang buffer = gagal
// eksplisit (fail-closed), bukan dilewati diam-diam.
// Fork per case menjamin offset segar; run(o) meng-attach
// sisi orig saja, run(r) mulai dari offset rev yang masih 0.
DT_TEST(wave24, w24_nodename_get_set,
        "_Z16GetFrameNodeNameP7RwFrame", "_Z16SetFrameNodeNameP7RwFramePKc") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using GetFn = char* (*)(void*);
        using SetFn = void (*)(void*, const char*);
        auto get = s.fn<GetFn>("_Z16GetFrameNodeNameP7RwFrame");
        auto set = s.fn<SetFn>("_Z16SetFrameNodeNameP7RwFramePKc");
        if (!get || !set) return o;  // check(false) sudah tercatat
        alignas(16) static unsigned char frame[0x2000];
        alignas(16) static unsigned char frame2[0x2000];
        std::memset(frame, 0x77, sizeof frame);
        std::memset(frame2, 0x77, sizeof frame2);
        // Pra-attach: Get null, Set no-op atas sentinel utuh.
        o.retPtr(get(frame));
        set(frame, "wheel_lf");
        o.mem(frame, 0x100);
        // Attach per sisi, lalu jalur pasca-attach.
        setupWorld(s, "_Z20NodeNamePluginAttachv", nullptr);
        char* slot = get(frame);
        o.retPtr(slot);
        int32_t off = slot ? (int32_t)(slot - (char*)frame) : -1;
        o.ret(off);
        bool offOk = off >= 1 && off + 0x19 <= (int32_t)sizeof frame;
        c.check(offOk, "nodename plugin offset in frame");
        if (!offOk) return o;
        o.ret(get(frame) == slot);          // identitas stabil
        o.ret(get(nullptr) == (char*)(uintptr_t)off);
        // Tiap Set: isi slot 0x18 persis (strncpy 0x17 +
        // terminator slot[0x17]) + tetangga sentinel utuh.
        auto exercise = [&](const char* name) {
            set(frame, name);
            o.ret(get(frame) == slot);
            o.mem(slot - 1, 0x1A);
        };
        exercise("wheel_lf");
        exercise("");                        // slot ter-nol penuh
        exercise("12345678901234567890123"); // tepat 0x17 char
        exercise("123456789012345678901234"); // 0x18: terpotong
        exercise("a_very_long_node_name_that_exceeds_slot");
        exercise("x");
        // Frame kedua independen: slot-nya sendiri, frame
        // pertama tidak berubah.
        char* slot2 = get(frame2);
        o.ret(slot2 ? (int32_t)(slot2 - (char*)frame2) : -1);
        c.check(slot2 != nullptr, "nodename second frame slot");
        if (!slot2) return o;
        set(frame2, "door_dam");
        o.mem(slot2 - 1, 0x1A);
        o.mem(slot - 1, 0x1A);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_nodename_get_set");
}

DT_TEST(wave24, w24_pipeline,
        "_ZL19PipelineConstructorPvii", "_ZL12PipelineCopyPvPKvii",
        "_ZL18PipelineStreamReadP8RwStreamiPvii", "_ZL19PipelineStreamWriteP8RwStreamiPKvii",
        "_ZL21PipelineStreamGetSizePKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, "_Z20PipelinePluginAttachv", nullptr);
        auto ctor = s.fn<CtorFn>("_ZL19PipelineConstructorPvii");
        auto copy = s.fn<CopyFn>("_ZL12PipelineCopyPvPKvii");
        auto read = s.fn<StreamFn>("_ZL18PipelineStreamReadP8RwStreamiPvii");
        auto write = s.fn<StreamCFn>("_ZL19PipelineStreamWriteP8RwStreamiPKvii");
        auto getSize = s.fn<SizeFn>("_ZL21PipelineStreamGetSizePKvii");
        alignas(8) unsigned char atomic[0x400], atomic2[0x400];
        std::memset(atomic, 0xA5, sizeof atomic);
        std::memset(atomic2, 0xA5, sizeof atomic2);
        o.ret(ctor(atomic, 0, 0) == atomic);
        o.ret(getSize(atomic, 0, 0));
        int32_t id = 0x12345678;
        void* rs = memStreamRead(s, (const uint8_t*)&id, 4);
        o.retPtr(read(rs, 4, atomic, 0, 0));
        closeStreamBytes(s, rs);
        o.ret(getSize(atomic, 0, 0));
        void* ws = memStreamWrite(s);
        o.retPtr(write(ws, 4, atomic, 0, 0));
        outStream(o, s, ws);
        o.ret(copy(atomic2, atomic, 0, 0) == atomic2);
        o.ret(getSize(atomic2, 0, 0));
        void* ws2 = memStreamWrite(s);
        o.retPtr(write(ws2, 4, atomic2, 0, 0));
        outStream(o, s, ws2);
        int32_t zero = 0;
        void* rs2 = memStreamRead(s, (const uint8_t*)&zero, 4);
        o.retPtr(read(rs2, 4, atomic2, 0, 0));
        closeStreamBytes(s, rs2);
        o.ret(getSize(atomic2, 0, 0));
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_pipeline");
}

DT_TEST(wave24, w24_opengl_lights,
        "_ZL22openglLightConstructorPvii", "_ZL21openglLightDestructorPvii",
        "_ZL15openglLightCopyPvPKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, "_Z26_rpOpenGLLightPluginAttachv", nullptr);
        auto ctor = s.fn<CtorFn>("_ZL22openglLightConstructorPvii");
        auto dtor = s.fn<CtorFn>("_ZL21openglLightDestructorPvii");
        auto copy = s.fn<CopyFn>("_ZL15openglLightCopyPvPKvii");
        alignas(8) unsigned char light[0x400], light2[0x400];
        std::memset(light, 0, sizeof light);
        std::memset(light2, 0, sizeof light2);
        o.ret(ctor(light, 0, 0) == light);
        o.mem(light, sizeof light);
        o.ret(copy(light2, light, 0, 0) == light2);
        o.mem(light2, sizeof light2);
        o.ret(dtor(light, 0, 0) == light);
        o.mem(light, sizeof light);
        o.retPtr(ctor(nullptr, 0, 0));
        o.retPtr(dtor(nullptr, 0, 0));
        o.retPtr(copy(nullptr, light2, 0, 0));
        o.retPtr(copy(light2, nullptr, 0, 0));
        o.mem(light2, sizeof light2);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_opengl_lights");
}
} // namespace wave24_plugins_small

// ================= jpeg marker/datadst/param (14) =================
namespace wave24_jpeg {
using namespace wave24;
// Fabricated jpeg_compress_struct (0x1F8) + dest mgr + err mgr.
// Offsets TERAMATI (L07Jpeg.h): err 0, mem 8, dest 0x28,
// image_w/h 0x30/0x34, num_components 0x4C, jpeg_color_space
// 0x50, comp_info 0x58, quant 0x60, dc_huff 0x80, ac_huff 0xA0,
// arith_code 0x101, restart_interval 0x10C, write_JFIF 0x114,
// JFIF ver 0x115/0x116, density 0x117/0x118/0x11A, Adobe 0x11C,
// progressive 0x124, comps_in_scan 0x134, cur_comp_info 0x138,
// Ss 0x18C Se 0x190 Ah 0x194 Al 0x198, marker 0x1C0.
// dest mgr: next 0, free 8, init 0x10, empty 0x18, term 0x20.
// err mgr: error_exit 0, emit_message 8, msg_code 0x28,
// msg_parm 0x2C, trace_level 0x7C.
struct JpegFix {
    alignas(8) unsigned char ci[0x1F8] = {};
    alignas(8) unsigned char dest[0x38] = {};
    alignas(8) unsigned char err[0xA8] = {};
    alignas(8) unsigned char marker[0x40] = {};
    alignas(8) unsigned char comps[4 * 0x60] = {};
    alignas(8) unsigned char quant[0x90] = {};
    alignas(8) unsigned char dcHuff[0x120] = {};
    alignas(8) unsigned char acHuff[0x120] = {};
    unsigned char outBuf[4096] = {};
    static void errExit(void*) {}
    static void emitMsg(void*, int32_t) {}
    static unsigned char emptyOut(void*) { return 1; }
    void seed() {
        poke<void*>(ci, 0x00, err);
        poke<void*>(err, 0x00, (void*)&errExit);
        poke<void*>(err, 0x08, (void*)&emitMsg);
        poke<void*>(ci, 0x28, dest);
        poke<void*>(dest, 0x00, outBuf);
        poke<size_t>(dest, 0x08, sizeof outBuf);
        poke<void*>(dest, 0x18, (void*)&emptyOut);
        poke<uint32_t>(ci, 0x30, 64);
        poke<uint32_t>(ci, 0x34, 48);
        poke<int32_t>(ci, 0x48, 8);   // data_precision
        poke<int32_t>(ci, 0x4C, 3);   // num_components
        poke<int32_t>(ci, 0x50, 3);   // jpeg_color_space YCbCr
        poke<void*>(ci, 0x58, comps);
        for (int i = 0; i < 3; ++i) {
            unsigned char* comp = comps + i * 0x60;
            poke<int32_t>(comp, 0x00, i + 1);
            poke<int32_t>(comp, 0x08, i == 0 ? 2 : 1);
            poke<int32_t>(comp, 0x0C, i == 0 ? 2 : 1);
            poke<int32_t>(comp, 0x10, 0);
            poke<int32_t>(comp, 0x14, i == 0 ? 0 : 1);
            poke<int32_t>(comp, 0x18, i == 0 ? 0 : 1);
            poke<void*>(ci, 0x138 + i * 8, comp);
        }
        for (int i = 0; i < 64; ++i)
            poke<uint16_t>(quant, i * 2, (uint16_t)(i + 1));
        poke<void*>(ci, 0x60, quant);
        dcHuff[1] = 0; dcHuff[2] = 1; dcHuff[3] = 5;
        for (int i = 0; i < 12; ++i) dcHuff[0x11 + i] = (unsigned char)i;
        std::memcpy(acHuff, dcHuff, sizeof dcHuff);
        poke<void*>(ci, 0x80, dcHuff);
        poke<void*>(ci, 0x80 + 8, dcHuff);
        poke<void*>(ci, 0xA0, acHuff);
        poke<void*>(ci, 0xA0 + 8, acHuff);
        ci[0x114] = 1; ci[0x115] = 1; ci[0x116] = 1;
        poke<uint16_t>(ci, 0x118, 1);
        poke<uint16_t>(ci, 0x11A, 1);
        ci[0x11C] = 1;
        poke<int32_t>(ci, 0x134, 3);
        poke<int32_t>(ci, 0x18C, 0);
        poke<int32_t>(ci, 0x190, 63);
        poke<void*>(ci, 0x1C0, marker);
    }
    void snapshot(Out& o) {
        size_t used = sizeof outBuf - at<size_t>(dest, 0x08);
        o.ret((int32_t)used);
        o.mem(outBuf, used);
        o.ret(at<int32_t>(err, 0x28));
        o.ret(quant[0x80]);
        o.ret(dcHuff[0x111]);
        o.ret(acHuff[0x111]);
    }
    void resetOut() {
        std::memset(outBuf, 0, sizeof outBuf);
        poke<void*>(dest, 0x00, outBuf);
        poke<size_t>(dest, 0x08, sizeof outBuf);
        quant[0x80] = 0;
        dcHuff[0x111] = 0;
        acHuff[0x111] = 0;
        poke<int32_t>(err, 0x28, 0);
        poke<int32_t>(marker, 0x38, 0);
    }
};
DT_TEST(wave24, w24_jpeg_marker,
        "_ZL17write_file_headerP20jpeg_compress_struct", "_ZL18write_frame_headerP20jpeg_compress_struct",
        "_ZL17write_scan_headerP20jpeg_compress_struct", "_ZL18write_file_trailerP20jpeg_compress_struct",
        "_ZL17write_tables_onlyP20jpeg_compress_struct", "_ZL19write_marker_headerP20jpeg_compress_structij",
        "_ZL17write_marker_byteP20jpeg_compress_structi", "_ZL8emit_dqtP20jpeg_compress_structi", "_ZL8emit_sofP20jpeg_compress_struct11JPEG_MARKER",
        "_ZL8emit_dhtP20jpeg_compress_structih", "_ZL16init_destinationP20jpeg_compress_struct",
        "_ZL19empty_output_bufferP20jpeg_compress_struct", "_ZL16term_destinationP20jpeg_compress_struct",
        "_ZL14add_huff_tableP20jpeg_compress_structPP9JHUFF_TBLPKhS5_") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using VoidFn = void (*)(void*);
        auto writeFileHeader = s.fn<VoidFn>("_ZL17write_file_headerP20jpeg_compress_struct");
        auto writeFrameHeader = s.fn<VoidFn>("_ZL18write_frame_headerP20jpeg_compress_struct");
        auto writeScanHeader = s.fn<VoidFn>("_ZL17write_scan_headerP20jpeg_compress_struct");
        auto writeFileTrailer = s.fn<VoidFn>("_ZL18write_file_trailerP20jpeg_compress_struct");
        auto writeTablesOnly = s.fn<VoidFn>("_ZL17write_tables_onlyP20jpeg_compress_struct");
        using MarkerHeaderFn = void (*)(void*, int32_t, uint32_t);
        auto writeMarkerHeader =
            s.fn<MarkerHeaderFn>("_ZL19write_marker_headerP20jpeg_compress_structij");
        using MarkerByteFn = void (*)(void*, int32_t);
        auto writeMarkerByte =
            s.fn<MarkerByteFn>("_ZL17write_marker_byteP20jpeg_compress_structi");
        using EmitDqtFn = int32_t (*)(void*, int32_t);
        auto emitDqt = s.fn<EmitDqtFn>("_ZL8emit_dqtP20jpeg_compress_structi");
        using EmitSofFn = void (*)(void*, int32_t);
        auto emitSof = s.fn<EmitSofFn>("_ZL8emit_sofP20jpeg_compress_struct11JPEG_MARKER");
        using EmitDhtFn = void (*)(void*, int32_t, unsigned char);
        auto emitDht = s.fn<EmitDhtFn>("_ZL8emit_dhtP20jpeg_compress_structih");
        auto initDest = s.fn<VoidFn>("_ZL16init_destinationP20jpeg_compress_struct");
        using EmptyFn = unsigned char (*)(void*);
        auto emptyOut = s.fn<EmptyFn>("_ZL19empty_output_bufferP20jpeg_compress_struct");
        auto termDest = s.fn<VoidFn>("_ZL16term_destinationP20jpeg_compress_struct");
        using AddHuffFn = void (*)(void*, void**, const unsigned char*,
                                   const unsigned char*);
        auto addHuff = s.fn<AddHuffFn>("_ZL14add_huff_tableP20jpeg_compress_structPP9JHUFF_TBLPKhS5_");

        JpegFix f;
        f.seed();
        writeFileHeader(f.ci); f.snapshot(o); f.resetOut();
        f.ci[0x114] = 0; f.ci[0x11C] = 0;
        writeFileHeader(f.ci); f.snapshot(o); f.resetOut();
        f.ci[0x114] = 1; f.ci[0x11C] = 1;
        writeFrameHeader(f.ci); f.snapshot(o); f.resetOut();
        writeScanHeader(f.ci); f.snapshot(o); f.resetOut();
        poke<uint32_t>(f.ci, 0x10C, 4);
        writeScanHeader(f.ci); f.snapshot(o); f.resetOut();
        poke<uint32_t>(f.ci, 0x10C, 0);
        writeFileTrailer(f.ci); f.snapshot(o); f.resetOut();
        writeTablesOnly(f.ci); f.snapshot(o); f.resetOut();
        writeMarkerHeader(f.ci, 0xE1, 10); f.snapshot(o); f.resetOut();
        writeMarkerByte(f.ci, 0xAB); f.snapshot(o); f.resetOut();
        o.ret(emitDqt(f.ci, 0)); f.snapshot(o);
        o.ret(emitDqt(f.ci, 0)); f.snapshot(o); f.resetOut();
        poke<uint16_t>(f.quant, 0, 300);
        o.ret(emitDqt(f.ci, 0)); f.snapshot(o); f.resetOut();
        poke<uint16_t>(f.quant, 0, 1);
        emitSof(f.ci, 0xC0); f.snapshot(o); f.resetOut();
        emitSof(f.ci, 0xC2); f.snapshot(o); f.resetOut();
        emitDht(f.ci, 0, 0); f.snapshot(o);
        emitDht(f.ci, 0, 0); f.snapshot(o); f.resetOut();
        emitDht(f.ci, 1, 1); f.snapshot(o); f.resetOut();
        // Destination manager callbacks (JDATADST):
        // my_destination_mgr pub 0, outfile +40, buffer +48.
        // Seed mem alloc_small + outfile before init.
        alignas(8) unsigned char mem2[0x68] = {};
        static unsigned char destBuf[4096];
        auto allocSmall2 = [](void*, int32_t, size_t) -> void* {
            return destBuf;
        };
        poke<void*>(mem2, 0x00,
                    (void*)(void* (*)(void*, int32_t, size_t))
                        allocSmall2);
        poke<void*>(f.ci, 0x08, mem2);
        FILE* outfile = std::fopen("/dev/null", "wb");
        poke<void*>(f.dest, 40, outfile);
        initDest(f.ci);
        o.retPtr(at<void*>(f.dest, 0x00));
        o.ret((int32_t)at<size_t>(f.dest, 0x08));
        o.ret(emptyOut(f.ci));
        o.ret((int32_t)at<size_t>(f.dest, 0x08));
        termDest(f.ci);
        o.ret((int32_t)at<size_t>(f.dest, 0x08));
        if (outfile) std::fclose(outfile);
        // add_huff_table: allocate via mem mgr is required;
        // seed mem with alloc_small stub returning static tbl.
        alignas(8) unsigned char mem[0x68] = {};
        alignas(8) static unsigned char newTbl[0x120];
        std::memset(newTbl, 0xEE, sizeof newTbl);
        auto allocSmall = [](void*, int32_t, size_t) -> void* {
            return newTbl;
        };
        poke<void*>(mem, 0x00, (void*)(void* (*)(void*, int32_t,
                                                 size_t))allocSmall);
        poke<void*>(f.ci, 0x08, mem);
        unsigned char bits[17] = {};
        bits[2] = 1; bits[3] = 2;
        unsigned char vals[3] = {5, 6, 7};
        void* tblSlot = nullptr;
        addHuff(f.ci, &tblSlot, bits, vals);
        o.ret(tblSlot == newTbl);
        o.mem(newTbl, 0x11 + 3);
        o.ret(newTbl[0x111]);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_jpeg_marker");
}
} // namespace wave24_jpeg

// ================= frame/async/bintex/camera/light (16) ===========
namespace wave24_frame {
using namespace wave24;
// RwFrame layout: parent +8, dirty link +0x10, modelling
// +0x20, ltm +0x60, objectList +0xA0, child +0xB0, next
// +0xB8, root +0xC0, privateFlags byte +3, size 0xC8.
void* makeFrame(const Side& s, V3 pos) {
    void* f = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
    if (f) {
        Mat m = identMat(pos);
        std::memcpy((char*)f + 0x20, &m, sizeof m);
    }
    return f;
}
void outFrameTree(Out& o, void* f, int depth = 0) {
    if (!f || depth > 4) { o.ret(-1); return; }
    o.ret(1);
    Mat m;
    std::memcpy(&m, (char*)f + 0x20, sizeof m);
    outMat(o, m);
    o.ret(at<unsigned char>(f, 3));
    o.retPtr(at<void*>(f, 8));
    outFrameTree(o, at<void*>(f, 0xB0), depth + 1);
    outFrameTree(o, at<void*>(f, 0xB8), depth + 1);
}
DT_TEST(wave24, w24_frame_async,
        "_ZL19rwFrameCloneRecurseP7RwFrameS0_", "_ZL18rwSetHierarchyRootP7RwFrameS0_",
        "_ZL21rwFrameDestroyRecurseP7RwFrame",
        "_ZL27rwFrameListMakeBreadthFirstPPP7RwFrameS0_",
        "_ZL28FrameSyncHierarchyLTMRecurseP7RwFramei",
        "_ZL25FrameSyncHierarchyRecurseP7RwFramei",
        "_ZL30FrameSyncHierarchyRecurseNoLTMP7RwFrame") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using CloneFn = void* (*)(void*, void*);
        using SetRootFn = void (*)(void*, void*);
        using DestroyFn = void (*)(void*);
        using BreadthFn = void* (*)(void***, void*);
        using SyncFn = void (*)(void*, int32_t);
        using SyncNoLtmFn = void (*)(void*);
        auto cloneRec = s.fn<CloneFn>("_ZL19rwFrameCloneRecurseP7RwFrameS0_");
        auto setRoot = s.fn<SetRootFn>("_ZL18rwSetHierarchyRootP7RwFrameS0_");
        auto destroyRec = s.fn<DestroyFn>(
            "_ZL21rwFrameDestroyRecurseP7RwFrame");
        auto breadth = s.fn<BreadthFn>(
            "_ZL27rwFrameListMakeBreadthFirstPPP7RwFrameS0_");
        auto syncLtm = s.fn<SyncFn>(
            "_ZL28FrameSyncHierarchyLTMRecurseP7RwFramei");
        auto syncRec = s.fn<SyncFn>("_ZL25FrameSyncHierarchyRecurseP7RwFramei");
        auto syncNoLtm = s.fn<SyncNoLtmFn>(
            "_ZL30FrameSyncHierarchyRecurseNoLTMP7RwFrame");
        auto addChild = s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_");
        void* root = makeFrame(s, {1, 0, 0});
        void* childA = makeFrame(s, {0, 2, 0});
        void* childB = makeFrame(s, {0, 0, 3});
        void* grand = makeFrame(s, {4, 4, 4});
        o.retPtr(root); o.retPtr(childA);
        if (!root || !childA || !childB || !grand) return o;
        addChild(root, childA);
        addChild(root, childB);
        addChild(childA, grand);
        // Breadth-first list.
        void** list = nullptr;
        o.retPtr(breadth(&list, root));
        if (list) {
            for (int i = 0; i < 4; ++i) {
                void* f = list[i];
                o.ret(f == root ? 0 : f == childA ? 1 :
                      f == childB ? 2 : f == grand ? 3 : -2);
            }
            std::free(list);
        }
        void** emptyList = nullptr;
        o.retPtr(breadth(&emptyList, nullptr));
        if (emptyList) std::free(emptyList);
        // Clone recurse (child order reversed quirk observable
        // through modelling positions).
        void* clone = cloneRec(root, nullptr);
        o.retPtr(clone);
        outFrameTree(o, clone);
        if (clone) destroyRec(clone);
        // Set hierarchy root on a detached subtree.
        void* newRoot = makeFrame(s, {9, 9, 9});
        setRoot(childA, newRoot);
        o.ret(at<void*>(childA, 0xC0) == newRoot);
        o.ret(at<void*>(grand, 0xC0) == newRoot);
        o.ret(at<void*>(root, 0xC0) == root);
        setRoot(childA, root);
        o.ret(at<void*>(grand, 0xC0) == root);
        // Async sync variants: dirty flags + object sync stub.
        for (void* f : {root, childA, childB, grand}) {
            at<unsigned char>(f, 3) = 0xFF;
        }
        syncNoLtm(root);
        for (void* f : {root, childA, childB, grand})
            o.ret(at<unsigned char>(f, 3));
        for (void* f : {root, childA, childB, grand})
            at<unsigned char>(f, 3) = 0xFF;
        syncRec(root, 0);
        for (void* f : {root, childA, childB, grand}) {
            o.ret(at<unsigned char>(f, 3));
            Mat ltm;
            std::memcpy(&ltm, (char*)f + 0x60, sizeof ltm);
            o.mem(&ltm.pos, 12);
        }
        for (void* f : {root, childA, childB, grand})
            at<unsigned char>(f, 3) = 0xFF;
        syncLtm(root, 1);
        for (void* f : {root, childA, childB, grand}) {
            o.ret(at<unsigned char>(f, 3));
            Mat ltm;
            std::memcpy(&ltm, (char*)f + 0x60, sizeof ltm);
            o.mem(&ltm.pos, 12);
        }
        destroyRec(root);
        if (newRoot) destroyRec(newRoot);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_frame_async");
}

DT_TEST(wave24, w24_bintex_camera_light,
        "_ZL20addNativeTextureSizeP9RwTexturePv",
        "_ZL25countTexturesInDictionaryP9RwTexturePv", "_ZL18writeNativeTextureP9RwTexturePv",
        "_ZL14destroyTextureP9RwTexturePv", "_ZL10CameraSyncP16RwObjectHasFrame",
        "_ZL17CameraBeginUpdateP8RwCamera", "_ZL15CameraEndUpdateP8RwCamera",
        "_ZL9LightSyncP16RwObjectHasFrame", "_ZL21LightTidyDestroyLightPvS_",
        "_ZL10WorldClosePvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using TexCbFn = void* (*)(void*, void*);
        auto addSize = s.fn<TexCbFn>("_ZL20addNativeTextureSizeP9RwTexturePv");
        auto countTex = s.fn<TexCbFn>(
            "_ZL25countTexturesInDictionaryP9RwTexturePv");
        auto writeNative = s.fn<TexCbFn>("_ZL18writeNativeTextureP9RwTexturePv");
        auto destroyTex = s.fn<TexCbFn>("_ZL14destroyTextureP9RwTexturePv");
        alignas(8) unsigned char tex[0x80] = {};
        poke<int32_t>(tex, 0x64, 5); // refCount
        struct SizeData { int32_t size, pad, success; };
        SizeData sd{0x10, 0, 1};
        o.ret(addSize(tex, &sd) == tex);
        o.ret(sd.size); o.ret(sd.success);
        g_stubRet = 0;
        SizeData sd2{0x10, 0, 1};
        o.retPtr(addSize(tex, &sd2));
        o.ret(sd2.size); o.ret(sd2.success);
        g_stubRet = 1;
        int32_t count = 41;
        o.ret(countTex(tex, &count) == tex);
        o.ret(count);
        struct WriteData { void* stream; int32_t success; int32_t pad; };
        void* ws = memStreamWrite(s);
        WriteData wd{ws, 1, 0};
        o.ret(writeNative(tex, &wd) == tex);
        o.ret(wd.success);
        outStream(o, s, ws);
        g_stubRet = 0;
        void* ws2 = memStreamWrite(s);
        WriteData wd2{ws2, 1, 0};
        o.retPtr(writeNative(tex, &wd2));
        o.ret(wd2.success);
        outStream(o, s, ws2);
        g_stubRet = 1;
        o.ret(destroyTex(tex, nullptr) == tex);
        o.ret(at<int32_t>(tex, 0x64));

        // Camera sync/begin/end on fabricated camera + frame.
        using CamFn = void* (*)(void*);
        auto camSync = s.fn<CamFn>("_ZL10CameraSyncP16RwObjectHasFrame");
        auto camBegin = s.fn<CamFn>("_ZL17CameraBeginUpdateP8RwCamera");
        auto camEnd = s.fn<CamFn>("_ZL15CameraEndUpdateP8RwCamera");
        void* frame = makeFrame(s, {0, 0, -10});
        alignas(8) unsigned char cam[0x400] = {};
        poke<void*>(cam, 8, frame);
        // projectionType 0x28=1 perspective, viewWindow 0x90,
        // recipViewWindow 0x98, viewOffset 0xA0, near 0xA8,
        // far 0xAC, renderFrame 0xBC, frustumPlanes 0xC0.
        poke<int32_t>(cam, 0x28, 1);
        poke<float>(cam, 0x90, 1.0f);
        poke<float>(cam, 0x94, 1.0f);
        poke<float>(cam, 0x98, 1.0f);
        poke<float>(cam, 0x9C, 1.0f);
        poke<float>(cam, 0xA0, 0.0f);
        poke<float>(cam, 0xA4, 0.0f);
        poke<float>(cam, 0xA8, 0.1f);
        poke<float>(cam, 0xAC, 100.0f);
        poke<int32_t>(cam, 0xBC, 0);
        if (frame) {
            Mat ltm = identMat({0, 0, -10});
            std::memcpy((char*)frame + 0x60, &ltm, sizeof ltm);
        }
        o.retPtr(camSync(cam));
        o.mem(cam + 0xC0, 0x140);
        o.retPtr(camBegin(cam));
        o.retPtr(at<void*>(s.eng, 0));
        o.retPtr(camEnd(cam));
        o.retPtr(at<void*>(s.eng, 0));
        g_stubRet = 0;
        o.retPtr(camBegin(cam));
        o.retPtr(camEnd(cam));
        g_stubRet = 1;

        using LightSyncFn = void* (*)(void*);
        auto lightSync = s.fn<LightSyncFn>("_ZL9LightSyncP16RwObjectHasFrame");
        alignas(8) unsigned char light[0x200] = {};
        o.ret(lightSync(light) == light);
        using TidyFn = void (*)(void*, void*);
        auto tidyLight = s.fn<TidyFn>("_ZL21LightTidyDestroyLightPvS_");
        void* realLight = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(1);
        o.retPtr(realLight);
        if (realLight) tidyLight(realLight, nullptr);
        // WorldClose after WorldOpen in setupWorld.
        using CloseFn = void* (*)(void*, int32_t, int32_t);
        auto worldClose = s.fn<CloseFn>("_ZL10WorldClosePvii");
        o.ret(worldClose(s.eng, kOffWorld, 0x18) == s.eng);
        o.retPtr(at<void*>(s.eng, kOffWorld));
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_bintex_camera_light");
}
} // namespace wave24_frame

// ================= Handy (6) ======================================
namespace wave24_handy {
using namespace wave24_frame;
DT_TEST(wave24, w24_handy,
        "_ZL26cbsCalcMeanBSphereCenterCBP8RpAtomicPv",
        "_ZL26cbsCalcMeanBSphereRadiusCBP8RpAtomicPv", "_ZL16GetSkinHierarchyP8RpAtomicPv",
        "_ZL22GetChildFrameHierarchyP7RwFramePv", "_ZL19atomicConvertToTLcbP8RpAtomicPv",
        "_ZL19atomicConvertToTScbP8RpAtomicPv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        // HAnim + Skin prerequisites for hierarchy getters.
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>("_Z19RpHAnimPluginAttachv")();
        s.fn<OpenFn>("_ZL8AnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9HAnimOpenPvii")(s.eng, 0, 0);
        s.fn<int32_t (*)()>("RpSkinPluginAttach")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL8SkinOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj,
                                            0x10);
        moduleOpens(s);
        using AtomicCbFn = void* (*)(void*, void*);
        using FrameCbFn = void* (*)(void*, void*);
        auto centerCb = s.fn<AtomicCbFn>(
            "_ZL26cbsCalcMeanBSphereCenterCBP8RpAtomicPv");
        auto radiusCb = s.fn<AtomicCbFn>(
            "_ZL26cbsCalcMeanBSphereRadiusCBP8RpAtomicPv");
        auto getSkin = s.fn<AtomicCbFn>("_ZL16GetSkinHierarchyP8RpAtomicPv");
        auto getChild = s.fn<FrameCbFn>("_ZL22GetChildFrameHierarchyP7RwFramePv");
        auto convTL = s.fn<AtomicCbFn>("_ZL19atomicConvertToTLcbP8RpAtomicPv");
        auto convTS = s.fn<AtomicCbFn>("_ZL19atomicConvertToTScbP8RpAtomicPv");
        void* frame = makeFrame(s, {10, 0, 0});
        alignas(8) unsigned char clump[0x100] = {};
        poke<void*>(clump, 8, frame);
        alignas(8) unsigned char atomic[0x200] = {};
        poke<void*>(atomic, 0x58, clump);
        // boundingSphere +0x38 center/radius, interpolator
        // flags +0x78 (bit1 clear: no resync).
        poke<V3>(atomic, 0x38, {1, 2, 3});
        poke<float>(atomic, 0x44, 5.0f);
        V3 sum{0, 0, 0};
        o.ret(centerCb(atomic, &sum) == atomic);
        o.mem(&sum, 12);
        struct Sphere { V3 center; float radius; };
        Sphere sphere{{11, 2, 3}, 1.0f};
        o.ret(radiusCb(atomic, &sphere) == atomic);
        o.mem(&sphere, sizeof sphere);
        Sphere far{{0, 0, 0}, 100.0f};
        o.ret(radiusCb(atomic, &far) == atomic);
        o.mem(&far, sizeof far);
        // Skin hierarchy slot: null first, then seeded sentinel
        // through the public setter.
        void* hier = (void*)(uintptr_t)0x1234;
        o.retPtr(getSkin(atomic, &hier));
        o.retPtr(hier);
        alignas(8) unsigned char hierObj[0x40] = {};
        s.fn<void* (*)(void*, void*)>(
            "RpSkinAtomicSetHAnimHierarchy")(atomic, hierObj);
        hier = nullptr;
        o.retPtr(getSkin(atomic, &hier));
        o.ret(hier == hierObj);
        // Child frame hierarchy: parent without, child with.
        void* parent = makeFrame(s, {0, 0, 0});
        void* child = makeFrame(s, {1, 1, 1});
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(parent, child);
        void* found = (void*)(uintptr_t)0x1234;
        o.ret(getChild(parent, &found) == parent);
        o.retPtr(found);
        s.fn<int32_t (*)(void*, void*)>(
            "_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy")(
            child, hierObj);
        found = nullptr;
        o.ret(getChild(parent, &found) == parent);
        o.ret(found == hierObj);
        found = nullptr;
        o.retPtr(getChild(child, &found));
        o.ret(found == hierObj);
        // Convert callbacks: geometry flags gate the lock path.
        alignas(8) unsigned char geom[0x100] = {};
        poke<void*>(atomic, 0x30, geom);
        bool ok = true;
        poke<uint32_t>(geom, 0x10, 0x01000001);
        o.ret(convTL(atomic, &ok) == atomic);
        o.ret(ok);
        o.ret(at<uint32_t>(geom, 0x10));
        ok = true;
        poke<uint32_t>(geom, 0x10, 0);
        o.ret(convTS(atomic, &ok) == atomic);
        o.ret(ok);
        o.ret(at<uint32_t>(geom, 0x10));
        ok = true;
        poke<uint32_t>(geom, 0x10, 0x40);
        o.ret(convTL(atomic, &ok) == atomic);
        o.ret(ok);
        ok = true;
        o.ret(convTS(atomic, &ok) == atomic);
        o.ret(ok);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_handy");
}
} // namespace wave24_handy

// ================= MatFX (20) =====================================
namespace wave24_matfx {
using namespace wave24;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
// rpMatFXMaterialData: 2 slots stride 0x28, slot flag +0x20,
// flags +0x50, size 0x58. Bump frame0 tex8 bumpTex0x10 coef
// 0x18 invBumpWidth 0x1C; Env frame0 tex8 coef0x10 alpha0x14;
// Dual tex0 src8 dst0xC; UV base0 dual8.
void outMatFxData(Out& o, const unsigned char* data) {
    if (!data) { o.ret(-1); return; }
    o.ret(1);
    for (int i = 0; i < 2; ++i) {
        const unsigned char* slot = data + i * 0x28;
        o.ret(at<int32_t>(slot, 0x20));
        o.retPtr(at<void*>(slot, 0));
        o.retPtr(at<void*>(slot, 8));
        o.retPtr(at<void*>(slot, 0x10));
        o.mem(slot + 0x18, 8);
    }
    o.ret(at<int32_t>(data, 0x50));
}
DT_TEST(wave24, w24_matfx,
        "_ZL10MatFXClosePvii", "_ZL24MatFXMaterialConstructorPvii",
        "_ZL23MatFXMaterialDestructorPvii", "_ZL17MatFXMaterialCopyPvPKvii",
        "_ZL23MatFXMaterialStreamReadP8RwStreamiPvii",
        "_ZL24MatFXMaterialStreamWriteP8RwStreamiPKvii",
        "_ZL26MatFXMaterialStreamGetSizePKvii",
        "_ZL22MatFXAtomicConstructorPvii", "_ZL21MatFXAtomicDestructorPvii",
        "_ZL15MatFXAtomicCopyPvPKvii", "_ZL21MatFXAtomicStreamReadP8RwStreamiPvii",
        "_ZL22MatFXAtomicStreamWriteP8RwStreamiPKvii", "_ZL24MatFXAtomicStreamGetSizePKvii",
        "_ZL27MatFXWorldSectorConstructorPvii",
        "_ZL26MatFXWorldSectorDestructorPvii", "_ZL20MatFXWorldSectorCopyPvPKvii",
        "_ZL26MatFXWorldSectorStreamReadP8RwStreamiPvii",
        "_ZL27MatFXWorldSectorStreamWriteP8RwStreamiPKvii",
        "_ZL29MatFXWorldSectorStreamGetSizePKvii",
        "_ZL22MatFXMaterialDataCleanP19rpMatFXMaterialData") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, "_Z19RpMatFXPluginAttachv", "_ZL9MatFXOpenPvii");
        int32_t* matOff = s.data<int32_t>("MatFXMaterialDataOffset");
        auto matCtor = s.fn<CtorFn>("_ZL24MatFXMaterialConstructorPvii");
        auto matDtor = s.fn<CtorFn>("_ZL23MatFXMaterialDestructorPvii");
        auto matCopy = s.fn<CopyFn>("_ZL17MatFXMaterialCopyPvPKvii");
        auto matRead = s.fn<StreamFn>("_ZL23MatFXMaterialStreamReadP8RwStreamiPvii");
        auto matWrite = s.fn<StreamCFn>(
            "_ZL24MatFXMaterialStreamWriteP8RwStreamiPKvii");
        auto matSize = s.fn<SizeFn>(
            "_ZL26MatFXMaterialStreamGetSizePKvii");
        auto atomCtor = s.fn<CtorFn>("_ZL22MatFXAtomicConstructorPvii");
        auto atomDtor = s.fn<CtorFn>("_ZL21MatFXAtomicDestructorPvii");
        auto atomCopy = s.fn<CopyFn>("_ZL15MatFXAtomicCopyPvPKvii");
        auto atomRead = s.fn<StreamFn>("_ZL21MatFXAtomicStreamReadP8RwStreamiPvii");
        auto atomWrite = s.fn<StreamCFn>(
            "_ZL22MatFXAtomicStreamWriteP8RwStreamiPKvii");
        auto atomSize = s.fn<SizeFn>(
            "_ZL24MatFXAtomicStreamGetSizePKvii");
        auto secCtor = s.fn<CtorFn>(
            "_ZL27MatFXWorldSectorConstructorPvii");
        auto secDtor = s.fn<CtorFn>(
            "_ZL26MatFXWorldSectorDestructorPvii");
        auto secCopy = s.fn<CopyFn>("_ZL20MatFXWorldSectorCopyPvPKvii");
        auto secRead = s.fn<StreamFn>(
            "_ZL26MatFXWorldSectorStreamReadP8RwStreamiPvii");
        auto secWrite = s.fn<StreamCFn>(
            "_ZL27MatFXWorldSectorStreamWriteP8RwStreamiPKvii");
        auto secSize = s.fn<SizeFn>(
            "_ZL29MatFXWorldSectorStreamGetSizePKvii");
        using CleanFn = void (*)(void*);
        auto clean = s.fn<CleanFn>("_ZL22MatFXMaterialDataCleanP19rpMatFXMaterialData");
        if (!matOff) return o;
        o.ret(*matOff >= 0);
        alignas(8) unsigned char mat[0x200] = {};
        alignas(8) unsigned char mat2[0x200] = {};
        auto dataOf = [&](unsigned char* m) {
            return at<unsigned char*>(m, *matOff);
        };
        o.ret(matCtor(mat, 0, 0) == mat);
        o.retPtr(dataOf(mat));
        o.ret(matSize(mat, 0, 0));
        // Stream read: flags=dual(4), slot0 dual blends + no
        // texture, slot1 null.
        int32_t inDual[] = {4, 4, 2, 3, 0, 0};
        void* rs = memStreamRead(s, (const uint8_t*)inDual,
                                 sizeof inDual);
        o.retPtr(matRead(rs, (int32_t)sizeof inDual, mat, 0, 0));
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);
        outMatFxData(o, dataOf(mat));
        o.ret(matSize(mat, 0, 0));
        void* ws = memStreamWrite(s);
        o.retPtr(matWrite(ws, 0, mat, 0, 0));
        outStream(o, s, ws);
        // Copy to fresh material.
        o.ret(matCtor(mat2, 0, 0) == mat2);
        o.ret(matCopy(mat2, mat, 0, 0) == mat2);
        outMatFxData(o, dataOf(mat2));
        o.ret(matSize(mat2, 0, 0));
        // Bump+env stream read into mat2 (textures null).
        // flags bumpEnv=3; slot0 bump coef + 2 null tex;
        // slot1 env coef/alpha + null tex.
        struct BumpEnvIn {
            int32_t flags, type0;
            float coef0;
            int32_t hasTex, hasBump, type1;
            float coef1;
            int32_t alpha, hasEnvTex;
        } inBE{3, 1, 0.5f, 0, 0, 2, 0.25f, 1, 0};
        void* rs2 = memStreamRead(s, (const uint8_t*)&inBE,
                                  sizeof inBE);
        o.retPtr(matRead(rs2, (int32_t)sizeof inBE, mat2, 0, 0));
        o.ret((int32_t)streamPos(rs2));
        closeStreamBytes(s, rs2);
        outMatFxData(o, dataOf(mat2));
        o.ret(matSize(mat2, 0, 0));
        void* ws2 = memStreamWrite(s);
        o.retPtr(matWrite(ws2, 0, mat2, 0, 0));
        outStream(o, s, ws2);
        // UV slot via direct data seed + clean + destructor.
        unsigned char* d2 = dataOf(mat2);
        if (d2) {
            poke<int32_t>(d2, 0x20, 5);
            poke<void*>(d2, 0, (void*)(uintptr_t)0x1111);
            poke<void*>(d2, 8, (void*)(uintptr_t)0x2222);
            clean(d2);
            outMatFxData(o, d2);
        }
        o.ret(matDtor(mat2, 0, 0) == mat2);
        o.retPtr(dataOf(mat2));
        o.ret(matDtor(mat, 0, 0) == mat);
        o.retPtr(dataOf(mat));
        // Copy from data-less source returns null.
        alignas(8) unsigned char mat3[0x200] = {};
        matCtor(mat3, 0, 0);
        o.retPtr(matCopy(mat3, mat, 0, 0));

        // Atomic + world sector enabled-int callbacks.
        alignas(8) unsigned char atomic[0x200] = {};
        alignas(8) unsigned char atomic2[0x200] = {};
        alignas(8) unsigned char sector[0x200] = {};
        alignas(8) unsigned char sector2[0x200] = {};
        o.ret(atomCtor(atomic, 0, 0) == atomic);
        o.ret(atomSize(atomic, 0, 0));
        int32_t one = 1, zero = 0;
        void* ars = memStreamRead(s, (const uint8_t*)&one, 4);
        o.retPtr(atomRead(ars, 4, atomic, 0, 0));
        closeStreamBytes(s, ars);
        o.ret(atomSize(atomic, 0, 0));
        void* aws = memStreamWrite(s);
        o.retPtr(atomWrite(aws, 4, atomic, 0, 0));
        outStream(o, s, aws);
        atomCtor(atomic2, 0, 0);
        o.ret(atomCopy(atomic2, atomic, 0, 0) == atomic2);
        o.ret(atomSize(atomic2, 0, 0));
        o.ret(atomDtor(atomic, 0, 0) == atomic);
        o.ret(atomSize(atomic, 0, 0));
        void* ars2 = memStreamRead(s, (const uint8_t*)&zero, 4);
        o.retPtr(atomRead(ars2, 4, atomic, 0, 0));
        closeStreamBytes(s, ars2);
        o.ret(atomSize(atomic, 0, 0));

        o.ret(secCtor(sector, 0, 0) == sector);
        o.ret(secSize(sector, 0, 0));
        void* srs = memStreamRead(s, (const uint8_t*)&one, 4);
        o.retPtr(secRead(srs, 4, sector, 0, 0));
        closeStreamBytes(s, srs);
        o.ret(secSize(sector, 0, 0));
        void* sws = memStreamWrite(s);
        o.retPtr(secWrite(sws, 4, sector, 0, 0));
        outStream(o, s, sws);
        secCtor(sector2, 0, 0);
        o.ret(secCopy(sector2, sector, 0, 0) == sector2);
        o.ret(secSize(sector2, 0, 0));
        o.ret(secDtor(sector, 0, 0) == sector);
        o.ret(secSize(sector, 0, 0));
        // Close last (destroys material-data freelist).
        auto close = s.fn<CtorFn>("_ZL10MatFXClosePvii");
        o.ret(close(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_matfx");
}
} // namespace wave24_matfx

// ================= MultiTex (7) ===================================
namespace wave24_multitex {
using namespace wave24;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
// RpMultiTexture: regEntry 0, numTextures 8, textures 0x10,
// coordMap 0x50, effect 0x58, extension 0x60, size 0x68.
void outMulti(Out& o, const unsigned char* mt) {
    if (!mt) { o.ret(-1); return; }
    o.ret(1);
    o.retPtr(at<void*>(mt, 0));
    o.ret((int32_t)at<uint32_t>(mt, 8));
    for (int i = 0; i < 8; ++i)
        o.retPtr(at<void*>(mt, 0x10 + i * 8));
    o.mem(mt + 0x50, 8);
    o.retPtr(at<void*>(mt, 0x58));
    o.retPtr(at<void*>(mt, 0x60));
}
DT_TEST(wave24, w24_multitex,
        "_ZL17MultiTextureClosePvii", "_ZL23MultiTextureConstructorPvii",
        "_ZL22MultiTextureDestructorPvii", "_ZL16MultiTextureCopyPvPKvii",
        "_ZL22MultiTextureStreamReadP8RwStreamiPvii", "_ZL23MultiTextureStreamWriteP8RwStreamiPKvii",
        "_ZL25MultiTextureStreamGetSizePKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>(
            "_Z27_rpMultiTexturePluginAttachv")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL16MultiTextureOpenPvii")(s.eng, 0xB00, 0x30);
        // Register platform 1 material slot (wave15 pattern).
        o.ret(s.fn<int32_t (*)(int32_t, uint32_t, uint32_t)>(
            "_Z37_rpMaterialRegisterMultiTexturePlugin12RwPlatformIDjj")(
            1, 0x12C, 0x68));
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj,
                                            0x10);
        moduleOpens(s);
        auto ctor = s.fn<CtorFn>("_ZL23MultiTextureConstructorPvii");
        auto dtor = s.fn<CtorFn>("_ZL22MultiTextureDestructorPvii");
        auto copy = s.fn<CopyFn>("_ZL16MultiTextureCopyPvPKvii");
        auto read = s.fn<StreamFn>("_ZL22MultiTextureStreamReadP8RwStreamiPvii");
        auto write = s.fn<StreamCFn>(
            "_ZL23MultiTextureStreamWriteP8RwStreamiPKvii");
        auto getSize = s.fn<SizeFn>(
            "_ZL25MultiTextureStreamGetSizePKvii");
        const int32_t off = 0x40;
        alignas(8) unsigned char mat[0x200] = {};
        alignas(8) unsigned char mat2[0x200] = {};
        o.ret(ctor(mat, off, 8) == mat);
        o.retPtr(at<void*>(mat, off));
        o.ret(getSize(mat, off, 8));
        void* ws0 = memStreamWrite(s);
        o.retPtr(write(ws0, 0, mat, off, 8));
        outStream(o, s, ws0);
        // Stream read: version, header{platform1,numTex2,flags0},
        // coordMap 2 bytes, 2 null textures.
        struct In {
            int32_t version;
            unsigned char header[4];
            unsigned char coord[2];
            int32_t hasTex0, hasTex1;
        } in{0x36003, {1, 2, 0, 0}, {3, 5}, 0, 0};
        void* rs = memStreamRead(s, (const uint8_t*)&in, sizeof in);
        o.retPtr(read(rs, (int32_t)sizeof in, mat, off, 8));
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);
        outMulti(o, at<unsigned char*>(mat, off));
        o.ret(getSize(mat, off, 8));
        void* ws = memStreamWrite(s);
        o.retPtr(write(ws, 0, mat, off, 8));
        outStream(o, s, ws);
        // Copy.
        ctor(mat2, off, 8);
        o.ret(copy(mat2, mat, off, 8) == mat2);
        outMulti(o, at<unsigned char*>(mat2, off));
        o.ret(getSize(mat2, off, 8));
        // Destructor both.
        o.ret(dtor(mat2, off, 8) == mat2);
        o.retPtr(at<void*>(mat2, off));
        o.ret(dtor(mat, off, 8) == mat);
        o.retPtr(at<void*>(mat, off));
        // Copy from empty source leaves dst untouched.
        o.ret(copy(mat2, mat, off, 8) == mat2);
        o.retPtr(at<void*>(mat2, off));
        auto close = s.fn<CtorFn>("_ZL17MultiTextureClosePvii");
        o.ret(close(s.eng, 0xB00, 0x30) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_multitex");
}
} // namespace wave24_multitex

// ================= Skin (16) ======================================
namespace wave24_skin {
using namespace wave24;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
// RpSkin 0x68: boneData numBones0 numUsed4 usedList8
// invMat0x10; vertexMaps maxWeights0x18 indices0x20 weights
// 0x28; platformData 0x30 split 0x38 unaligned 0x60.
void outSkin(Out& o, const unsigned char* skin, int32_t numVerts) {
    if (!skin) { o.ret(-1); return; }
    o.ret(1);
    uint32_t numBones = at<uint32_t>(skin, 0);
    uint32_t numUsed = at<uint32_t>(skin, 4);
    o.ret((int32_t)numBones);
    o.ret((int32_t)numUsed);
    const unsigned char* used = at<unsigned char*>(skin, 8);
    o.retPtr(used);
    if (used && numUsed <= 64) o.mem(used, numUsed);
    const unsigned char* inv = at<unsigned char*>(skin, 0x10);
    o.retPtr(inv);
    if (inv && numBones <= 16) o.mem(inv, numBones * 0x40);
    o.ret((int32_t)at<uint32_t>(skin, 0x18));
    const unsigned char* idx = at<unsigned char*>(skin, 0x20);
    const unsigned char* wts = at<unsigned char*>(skin, 0x28);
    o.retPtr(idx); o.retPtr(wts);
    if (idx && numVerts > 0 && numVerts <= 64)
        o.mem(idx, numVerts * 4);
    if (wts && numVerts > 0 && numVerts <= 64)
        o.mem(wts, numVerts * 16);
    o.retPtr(at<void*>(skin, 0x30));
    o.retPtr(at<void*>(skin, 0x38));
    o.retPtr(at<void*>(skin, 0x60));
}
DT_TEST(wave24, w24_skin,
        "_ZL9SkinClosePvii", "_ZL21SkinAtomicConstructorPvii",
        "_ZL20SkinAtomicDestructorPvii", "_ZL14SkinAtomicCopyPvPKvii",
        "_ZL14SkinAtomicReadP8RwStreamiPvii", "_ZL15SkinAtomicWriteP8RwStreamiPKvii",
        "_ZL17SkinAtomicGetSizePKvii", "_ZL16SkinAtomicAlwaysPvii",
        "_ZL16SkinAtomicRightsPviij", "_ZL23SkinGeometryConstructorPvii",
        "_ZL22SkinGeometryDestructorPvii", "_ZL16SkinGeometryCopyPvPKvii",
        "_ZL16SkinGeometryReadP8RwStreamiPvii", "_ZL17SkinGeometryWriteP8RwStreamiPKvii",
        "_ZL16SkinGeometrySizePKvii", "_ZL10SkinCreatejjjjP15RwMatrixWeightsPjP11RwMatrixTag") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>("_Z19RpHAnimPluginAttachv")();
        s.fn<OpenFn>("_ZL8AnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9HAnimOpenPvii")(s.eng, 0, 0);
        s.fn<int32_t (*)()>("RpSkinPluginAttach")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL8SkinOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj,
                                            0x10);
        moduleOpens(s);
        auto atomCtor = s.fn<CtorFn>("_ZL21SkinAtomicConstructorPvii");
        auto atomDtor = s.fn<CtorFn>("_ZL20SkinAtomicDestructorPvii");
        auto atomCopy = s.fn<CopyFn>("_ZL14SkinAtomicCopyPvPKvii");
        auto atomRead = s.fn<StreamFn>("_ZL14SkinAtomicReadP8RwStreamiPvii");
        auto atomWrite = s.fn<StreamCFn>("_ZL15SkinAtomicWriteP8RwStreamiPKvii");
        auto atomSize = s.fn<SizeFn>("_ZL17SkinAtomicGetSizePKvii");
        using AlwaysFn = int32_t (*)(void*, int32_t, int32_t);
        using RightsFn = int32_t (*)(void*, int32_t, int32_t,
                                     uint32_t);
        auto atomAlways = s.fn<AlwaysFn>("_ZL16SkinAtomicAlwaysPvii");
        auto atomRights = s.fn<RightsFn>("_ZL16SkinAtomicRightsPviij");
        auto geomCtor = s.fn<CtorFn>("_ZL23SkinGeometryConstructorPvii");
        auto geomDtor = s.fn<CtorFn>("_ZL22SkinGeometryDestructorPvii");
        auto geomCopy = s.fn<CopyFn>("_ZL16SkinGeometryCopyPvPKvii");
        auto geomRead = s.fn<StreamFn>("_ZL16SkinGeometryReadP8RwStreamiPvii");
        auto geomWrite = s.fn<StreamCFn>("_ZL17SkinGeometryWriteP8RwStreamiPKvii");
        auto geomSize = s.fn<SizeFn>("_ZL16SkinGeometrySizePKvii");
        using SkinCreateFn = void* (*)(uint32_t, uint32_t, uint32_t,
                                       uint32_t, const void*,
                                       const uint32_t*, const void*);
        auto skinCreate = s.fn<SkinCreateFn>("_ZL10SkinCreatejjjjP15RwMatrixWeightsPjP11RwMatrixTag");
        auto getSkin = s.fn<void* (*)(void*)>(
            "RpSkinGeometryGetSkin");

        // SkinCreate direct: scan path (numBonesUsed=0,
        // maxWeights=0) with fabricated weights/indices.
        float weights[4][4] = {{1,0,0,0},{0.5f,0.5f,0,0},
                               {0.25f,0.25f,0.25f,0.25f},{0,0,1,0}};
        uint32_t indices[4] = {0, 0x100, 0x20100, 0x20000};
        Mat invMats[3] = {identMat({1,0,0}), identMat({0,2,0}),
                          identMat({0,0,3})};
        void* skin = skinCreate(4, 3, 0, 0, weights, indices,
                                invMats);
        o.retPtr(skin);
        outSkin(o, (unsigned char*)skin, 4);
        if (skin)
            s.fn<void* (*)(void*)>("RpSkinDestroy")(skin);
        void* skin0 = skinCreate(0, 0, 0, 0, nullptr, nullptr,
                                 nullptr);
        o.retPtr(skin0);
        outSkin(o, (unsigned char*)skin0, 0);
        if (skin0)
            s.fn<void* (*)(void*)>("RpSkinDestroy")(skin0);

        // Geometry callbacks on fabricated geometry
        // (flags +0x10, numVertices +0x1C).
        alignas(8) unsigned char geom[0x200] = {};
        alignas(8) unsigned char geom2[0x200] = {};
        poke<int32_t>(geom, 0x1C, 4);
        poke<int32_t>(geom2, 0x1C, 4);
        o.ret(geomCtor(geom, 0, 0) == geom);
        o.retPtr(getSkin(geom));
        o.ret(geomSize(geom, 0, 0));
        void* gws0 = memStreamWrite(s);
        o.retPtr(geomWrite(gws0, 0, geom, 0, 0));
        outStream(o, s, gws0);
        // Legacy geometry read: header numBones=3 (maxWeights 0),
        // indices, weights, per-bone skip4 + matrix (TERAMATI
        // 0x25DBA8; atomic legacy skips 12, batch36).
        std::vector<uint8_t> gin;
        auto push32 = [&](int32_t v) {
            const uint8_t* b = (const uint8_t*)&v;
            gin.insert(gin.end(), b, b + 4);
        };
        push32(3);
        for (int i = 0; i < 4; ++i) push32((int32_t)indices[i]);
        gin.insert(gin.end(), (const uint8_t*)weights,
                   (const uint8_t*)weights + sizeof weights);
        for (int i = 0; i < 3; ++i) {
            gin.insert(gin.end(), 4, 0x77);
            gin.insert(gin.end(), (const uint8_t*)&invMats[i],
                       (const uint8_t*)&invMats[i] + 0x40);
        }
        void* grs = memStreamRead(s, gin.data(),
                                  (uint32_t)gin.size());
        o.retPtr(geomRead(grs, (int32_t)gin.size(), geom, 0, 0));
        o.ret((int32_t)streamPos(grs));
        closeStreamBytes(s, grs);
        outSkin(o, (unsigned char*)getSkin(geom), 4);
        o.ret(geomSize(geom, 0, 0));
        void* gws = memStreamWrite(s);
        o.retPtr(geomWrite(gws, 0, geom, 0, 0));
        outStream(o, s, gws);
        // Copy quirk: skin not copied.
        geomCtor(geom2, 0, 0);
        o.ret(geomCopy(geom2, geom, 0, 0) == geom2);
        o.retPtr(getSkin(geom2));
        // Split-format read into geom2: header bones3 used2
        // maxWeights2, used list, indices, weights, matrices,
        // split stream (boneLimit/numMeshes0/numRLE0).
        std::vector<uint8_t> sin;
        auto spush32 = [&](int32_t v) {
            const uint8_t* b = (const uint8_t*)&v;
            sin.insert(sin.end(), b, b + 4);
        };
        spush32(3 | (2 << 8) | (2 << 16));
        sin.push_back(0); sin.push_back(2);
        for (int i = 0; i < 4; ++i) spush32((int32_t)indices[i]);
        sin.insert(sin.end(), (const uint8_t*)weights,
                   (const uint8_t*)weights + sizeof weights);
        for (int i = 0; i < 3; ++i)
            sin.insert(sin.end(), (const uint8_t*)&invMats[i],
                       (const uint8_t*)&invMats[i] + 0x40);
        spush32(0); spush32(0); spush32(0);
        void* srs = memStreamRead(s, sin.data(),
                                  (uint32_t)sin.size());
        o.retPtr(geomRead(srs, (int32_t)sin.size(), geom2, 0, 0));
        o.ret((int32_t)streamPos(srs));
        closeStreamBytes(s, srs);
        outSkin(o, (unsigned char*)getSkin(geom2), 4);
        o.ret(geomSize(geom2, 0, 0));
        void* sws = memStreamWrite(s);
        o.retPtr(geomWrite(sws, 0, geom2, 0, 0));
        outStream(o, s, sws);

        // Atomic callbacks; geometry at atomic+0x30.
        alignas(8) unsigned char atomic[0x200] = {};
        alignas(8) unsigned char atomic2[0x200] = {};
        poke<void*>(atomic, 0x30, geom);
        poke<void*>(atomic2, 0x30, geom2);
        o.ret(atomCtor(atomic, 0, 0) == atomic);
        o.ret(atomSize(atomic, 0, 0));
        void* aws = memStreamWrite(s);
        o.retPtr(atomWrite(aws, 0, atomic, 0, 0));
        outStream(o, s, aws);
        // Atomic read with skin already present: skip path.
        unsigned char skipBuf[16] = {};
        void* ars = memStreamRead(s, skipBuf, sizeof skipBuf);
        o.retPtr(atomRead(ars, 12, atomic, 0, 12));
        o.ret((int32_t)streamPos(ars));
        closeStreamBytes(s, ars);
        o.ret(atomAlways(atomic, 0, 0));
        o.ret(atomRights(atomic, 0, 0, 0));
        o.ret(atomRights(atomic, 0, 0, 1));
        atomCtor(atomic2, 0, 0);
        o.ret(atomCopy(atomic2, atomic, 0, 0) == atomic2);
        o.ret(atomDtor(atomic, 0, 0) == atomic);
        o.ret(atomDtor(atomic2, 0, 0) == atomic2);
        // Atomic legacy read into skin-less geometry.
        alignas(8) unsigned char geom3[0x200] = {};
        poke<int32_t>(geom3, 0x1C, 4);
        geomCtor(geom3, 0, 0);
        poke<void*>(atomic, 0x30, geom3);
        std::vector<uint8_t> ain;
        auto apush32 = [&](int32_t v) {
            const uint8_t* b = (const uint8_t*)&v;
            ain.insert(ain.end(), b, b + 4);
        };
        apush32(3);
        apush32(0x55555555);
        for (int i = 0; i < 4; ++i) apush32((int32_t)indices[i]);
        ain.insert(ain.end(), (const uint8_t*)weights,
                   (const uint8_t*)weights + sizeof weights);
        for (int i = 0; i < 3; ++i) {
            ain.insert(ain.end(), 12, 0x33);
            ain.insert(ain.end(), (const uint8_t*)&invMats[i],
                       (const uint8_t*)&invMats[i] + 0x40);
        }
        void* ars2 = memStreamRead(s, ain.data(),
                                   (uint32_t)ain.size());
        o.retPtr(atomRead(ars2, (int32_t)ain.size(), atomic, 0, 0));
        o.ret((int32_t)streamPos(ars2));
        closeStreamBytes(s, ars2);
        outSkin(o, (unsigned char*)getSkin(geom3), 4);
        // Geometry destructors free skins.
        o.ret(geomDtor(geom, 0, 0) == geom);
        o.retPtr(getSkin(geom));
        o.ret(geomDtor(geom2, 0, 0) == geom2);
        o.ret(geomDtor(geom3, 0, 0) == geom3);
        auto close = s.fn<CtorFn>("_ZL9SkinClosePvii");
        o.ret(close(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_skin");
}
} // namespace wave24_skin

// ================= HAnim (9) ======================================
namespace wave24_hanim {
using namespace wave24_frame;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
// Hierarchy 0x40: flags0 numNodes4 matrixArray8 unaligned0x10
// nodeInfo0x18 parentFrame0x20 parentHierarchy0x28
// rootParentOffset0x30 currentAnim0x38. NodeInfo 0x18:
// nodeID0 nodeIndex4 flags8 pFrame0x10.
void outHierarchy(Out& o, const unsigned char* h,
                  const void* const* frames, int nFrames) {
    if (!h) { o.ret(-1); return; }
    o.ret(1);
    o.ret(at<int32_t>(h, 0));
    int32_t numNodes = at<int32_t>(h, 4);
    o.ret(numNodes);
    o.retPtr(at<void*>(h, 8));
    o.retPtr(at<void*>(h, 0x10));
    const unsigned char* nodes = at<unsigned char*>(h, 0x18);
    o.retPtr(nodes);
    if (nodes && numNodes > 0 && numNodes <= 16) {
        for (int i = 0; i < numNodes; ++i) {
            const unsigned char* nd = nodes + i * 0x18;
            o.ret(at<int32_t>(nd, 0));
            o.ret(at<int32_t>(nd, 4));
            o.ret(at<int32_t>(nd, 8));
            const void* pf = at<void*>(nd, 0x10);
            int idx = -1;
            for (int j = 0; j < nFrames; ++j)
                if (frames[j] == pf) idx = j;
            o.ret(pf ? idx : -2);
        }
    }
    o.retPtr(at<void*>(h, 0x20));
    o.ret(at<void*>(h, 0x28) == h);
    o.ret(at<int32_t>(h, 0x30));
    const unsigned char* anim = at<unsigned char*>(h, 0x38);
    o.retPtr(anim);
    if (anim) o.ret(at<int32_t>(anim, 0x40));
}
DT_TEST(wave24, w24_hanim,
        "_ZL10HAnimClosePvii", "_ZL16HAnimConstructorPvii",
        "_ZL15HAnimDestructorPvii", "_ZL9HAnimCopyPvPKvii", "_ZL9HAnimReadP8RwStreamiPvii",
        "_ZL10HAnimWriteP8RwStreamiPKvii", "_ZL9HAnimSizePKvii",
        "_ZL26HAnimFramesLinkToHierarchyP7RwFramePv",
        "_ZL25HAnimFrameLinkToHierarchyP7RwFramePv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>("_Z19RpHAnimPluginAttachv")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL8AnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9HAnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj,
                                            0x10);
        moduleOpens(s);
        auto ctor = s.fn<CtorFn>("_ZL16HAnimConstructorPvii");
        auto dtor = s.fn<CtorFn>("_ZL15HAnimDestructorPvii");
        auto copy = s.fn<CopyFn>("_ZL9HAnimCopyPvPKvii");
        auto read = s.fn<StreamFn>("_ZL9HAnimReadP8RwStreamiPvii");
        auto write = s.fn<StreamCFn>("_ZL10HAnimWriteP8RwStreamiPKvii");
        auto getSize = s.fn<SizeFn>("_ZL9HAnimSizePKvii");
        using LinkFn = void* (*)(void*, void*);
        auto framesLink = s.fn<LinkFn>(
            "_ZL26HAnimFramesLinkToHierarchyP7RwFramePv");
        auto frameLink = s.fn<LinkFn>(
            "_ZL25HAnimFrameLinkToHierarchyP7RwFramePv");
        auto getHier = s.fn<void* (*)(void*)>(
            "_Z24RpHAnimFrameGetHierarchyP7RwFrame");
        void* root = makeFrame(s, {0, 0, 0});
        void* child = makeFrame(s, {1, 0, 0});
        void* grand = makeFrame(s, {2, 0, 0});
        void* frames[3] = {root, child, grand};
        if (!root || !child || !grand) return o;
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(root, child);
        s.fn<void* (*)(void*, void*)>(
            "_Z15RwFrameAddChildP7RwFrameS0_")(child, grand);
        o.ret(ctor(root, 0, 0) == root);
        o.retPtr(getHier(root));
        o.ret(getSize(root, 0, 0));
        // Read hierarchy: version, id, numNodes, flags,
        // maxInterp, node triples.
        int32_t in[] = {0x100, 100, 3, 0, 0x30,
                        100, 0, 2, 101, 1, 0, 102, 2, 1};
        void* rs = memStreamRead(s, (const uint8_t*)in, sizeof in);
        o.retPtr(read(rs, (int32_t)sizeof in, root, 0, 0));
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);
        unsigned char* hier = (unsigned char*)getHier(root);
        outHierarchy(o, hier, frames, 3);
        o.ret(getSize(root, 0, 0));
        void* ws = memStreamWrite(s);
        o.retPtr(write(ws, 0, root, 0, 0));
        outStream(o, s, ws);
        // Link frames by id: set child/grand ids first via
        // constructor + stream read of id-only hierarchies.
        ctor(child, 0, 0);
        ctor(grand, 0, 0);
        int32_t idIn1[] = {0x100, 101, 0};
        void* rs1 = memStreamRead(s, (const uint8_t*)idIn1,
                                  sizeof idIn1);
        o.retPtr(read(rs1, (int32_t)sizeof idIn1, child, 0, 0));
        closeStreamBytes(s, rs1);
        int32_t idIn2[] = {0x100, 102, 0};
        void* rs2 = memStreamRead(s, (const uint8_t*)idIn2,
                                  sizeof idIn2);
        o.retPtr(read(rs2, (int32_t)sizeof idIn2, grand, 0, 0));
        closeStreamBytes(s, rs2);
        o.ret(getSize(child, 0, 0));
        void* ws1 = memStreamWrite(s);
        o.retPtr(write(ws1, 0, child, 0, 0));
        outStream(o, s, ws1);
        o.ret(framesLink(root, hier) == root);
        outHierarchy(o, hier, frames, 3);
        // Single-frame link for node 102 after clearing.
        if (hier) {
            unsigned char* nodes = at<unsigned char*>(hier, 0x18);
            if (nodes) poke<void*>(nodes + 2 * 0x18, 0x10, nullptr);
        }
        struct LinkData { void* hierarchy; int32_t nodeID; };
        LinkData ld{hier, 102};
        o.ret(frameLink(root, &ld) == root);
        outHierarchy(o, hier, frames, 3);
        // Copy hierarchy to a fresh frame.
        void* dst = makeFrame(s, {5, 5, 5});
        ctor(dst, 0, 0);
        o.ret(copy(dst, root, 0, 0) == dst);
        void* frames2[4] = {root, child, grand, dst};
        outHierarchy(o, (unsigned char*)getHier(dst), frames2, 4);
        o.ret(getSize(dst, 0, 0));
        // Bad version read.
        int32_t bad[] = {0x200, 7, 0};
        void* rs3 = memStreamRead(s, (const uint8_t*)bad,
                                  sizeof bad);
        o.retPtr(read(rs3, (int32_t)sizeof bad, child, 0, 0));
        closeStreamBytes(s, rs3);
        // Destructors (owning frames free hierarchies).
        o.ret(dtor(dst, 0, 0) == dst);
        o.retPtr(getHier(dst));
        o.ret(dtor(root, 0, 0) == root);
        o.retPtr(getHier(root));
        o.ret(dtor(child, 0, 0) == child);
        o.ret(dtor(grand, 0, 0) == grand);
        auto close = s.fn<CtorFn>("_ZL10HAnimClosePvii");
        o.ret(close(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_hanim");
}
} // namespace wave24_hanim

// ================= UVAnim (9) =====================================
namespace wave24_uvanim {
using namespace wave24;
using CtorFn = void* (*)(void*, int32_t, int32_t);
using CopyFn = void* (*)(void*, const void*, int32_t, int32_t);
using StreamFn = void* (*)(void*, int32_t, void*, int32_t, int32_t);
using StreamCFn = void* (*)(void*, int32_t, const void*, int32_t,
                            int32_t);
using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
// Extension 0x50: uv[2] 0, interp[8] 0x10. CustomData 0x44:
// name 0, map[8] 0x20, refCount 0x40. Animation customData
// reached via RpUVAnimGetName public getter instead.
void outUvExt(Out& o, const Side& s, const unsigned char* ext) {
    if (!ext) { o.ret(-1); return; }
    o.ret(1);
    o.retPtr(at<void*>(ext, 0));
    o.retPtr(at<void*>(ext, 8));
    auto getName = s.fn<const char* (*)(void*)>(
        "_Z15RpUVAnimGetNamePK15RtAnimAnimation");
    for (int i = 0; i < 8; ++i) {
        const unsigned char* interp =
            at<unsigned char*>(ext, 0x10 + i * 8);
        o.retPtr(interp);
        if (interp) {
            void* anim = at<void*>(interp, 0);
            o.retPtr(anim);
            if (anim) {
                const char* name = getName(anim);
                o.retPtr(name);
                if (name) o.mem(name, 32);
            }
            o.ret(at<int32_t>(interp, 0x4C));
        }
    }
}
DT_TEST(wave24, w24_uvanim,
        "_ZL11UVAnimClosePvii", "_ZL17UVAnimConstructorPvii",
        "_ZL16UVAnimDestructorPvii", "_ZL10UVAnimCopyPvPKvii", "_ZL10UVAnimReadP8RwStreamiPvii",
        "_ZL11UVAnimWriteP8RwStreamiPKvii", "_ZL10UVAnimSizePKvii",
        "_ZL33_rpUVAnimCreateConsistantMatricesP25RpUVAnimMaterialExtension",
        "_ZL15CreateDummyAnimPKc") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>("_Z16RtAnimInitializev")();
        s.fn<int32_t (*)()>("_Z20RpUVAnimPluginAttachv")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL8AnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL10UVAnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(s.eng, kOffWorldObj,
                                            0x10);
        moduleOpens(s);
        int32_t* extOff = s.data<int32_t>(
            "RpUVAnimMaterialGlobals");
        auto ctor = s.fn<CtorFn>("_ZL17UVAnimConstructorPvii");
        auto dtor = s.fn<CtorFn>("_ZL16UVAnimDestructorPvii");
        auto copy = s.fn<CopyFn>("_ZL10UVAnimCopyPvPKvii");
        auto read = s.fn<StreamFn>("_ZL10UVAnimReadP8RwStreamiPvii");
        auto write = s.fn<StreamCFn>("_ZL11UVAnimWriteP8RwStreamiPKvii");
        auto getSize = s.fn<SizeFn>("_ZL10UVAnimSizePKvii");
        using ConsistFn = void* (*)(void*);
        auto consist = s.fn<ConsistFn>(
            "_ZL33_rpUVAnimCreateConsistantMatricesP25RpUVAnimMaterialExtension");
        using DummyFn = void* (*)(const char*);
        auto dummy = s.fn<DummyFn>("_ZL15CreateDummyAnimPKc");
        if (!extOff) return o;
        o.ret(*extOff >= 0);
        auto extOf = [&](unsigned char* m) {
            return m + *extOff;
        };
        // CreateDummyAnim direct.
        void* anim = dummy("w24dummy");
        o.retPtr(anim);
        if (anim) {
            const char* name = s.fn<const char* (*)(void*)>(
                "_Z15RpUVAnimGetNamePK15RtAnimAnimation")(anim);
            o.retPtr(name);
            if (name) o.mem(name, 32);
            o.ret(s.fn<int32_t (*)(void*)>(
                "_Z26RtAnimAnimationGetNumNodesPK15RtAnimAnimation")(
                anim));
        }
        alignas(8) unsigned char mat[0x200] = {};
        alignas(8) unsigned char mat2[0x200] = {};
        std::memset(mat, 0xA5, sizeof mat);
        o.ret(ctor(mat, 0, 0) == mat);
        outUvExt(o, s, extOf(mat));
        o.ret(getSize(mat, 0, 0));
        o.ret(consist(extOf(mat)) == extOf(mat));
        outUvExt(o, s, extOf(mat));
        // Read: chunk type1 header (versioned), channels bit0|2,
        // two 32-byte names.
        std::vector<uint8_t> in;
        auto push32 = [&](int32_t v) {
            const uint8_t* b = (const uint8_t*)&v;
            in.insert(in.end(), b, b + 4);
        };
        push32(1);
        push32(4 + 64);
        push32(0x36003);
        push32(0xFFFF);
        push32(0x5);
        char name1[32] = "uvchan0";
        char name2[32] = "uvchan2";
        in.insert(in.end(), name1, name1 + 32);
        in.insert(in.end(), name2, name2 + 32);
        void* rs = memStreamRead(s, in.data(), (uint32_t)in.size());
        o.retPtr(read(rs, (int32_t)in.size(), mat, 0, 0));
        o.ret((int32_t)streamPos(rs));
        closeStreamBytes(s, rs);
        outUvExt(o, s, extOf(mat));
        o.ret(getSize(mat, 0, 0));
        void* ws = memStreamWrite(s);
        o.retPtr(write(ws, 0, mat, 0, 0));
        outStream(o, s, ws);
        o.ret(consist(extOf(mat)) == extOf(mat));
        outUvExt(o, s, extOf(mat));
        // Copy (AddRef animations).
        ctor(mat2, 0, 0);
        o.ret(copy(mat2, mat, 0, 0) == mat2);
        outUvExt(o, s, extOf(mat2));
        o.ret(getSize(mat2, 0, 0));
        void* ws2 = memStreamWrite(s);
        o.retPtr(write(ws2, 0, mat2, 0, 0));
        outStream(o, s, ws2);
        o.ret(dtor(mat2, 0, 0) == mat2);
        o.ret(dtor(mat, 0, 0) == mat);
        auto close = s.fn<CtorFn>("_ZL11UVAnimClosePvii");
        o.ret(close(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_uvanim");
}
} // namespace wave24_uvanim

// ================= Clump (11) =====================================
namespace wave24_clump {
using namespace wave24_frame;
DT_TEST(wave24, w24_clump,
        "_ZL21ClumpTidyDestroyClumpPvS_", "_ZL22ClumpTidyDestroyAtomicPvS_",
        "_ZL18ClumpInitCameraExtPvii", "_ZL20ClumpDeInitCameraExtPvii",
        "_ZL17ClumpInitLightExtPvii", "_ZL19ClumpDeInitLightExtPvii",
        "_ZL10AtomicSyncP16RwObjectHasFrame", "_ZL13ClumpCallBackP7RpClumpPv",
        "_ZL22GeometryListInitializeP14rpGeometryListP7RpClump",
        "_ZL22ClumpAtomicStreamWriteP8RpAtomicPv", "_ZL21ClumpAtomicStreamReadP8RwStreamP11rwFrameListP14rpGeometryList") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        s.fn<int32_t (*)()>("_Z26_rpClumpRegisterExtensionsv")();
        using TidyFn = void (*)(void*, void*);
        using CtorFn = void* (*)(void*, int32_t, int32_t);
        auto tidyClump = s.fn<TidyFn>("_ZL21ClumpTidyDestroyClumpPvS_");
        auto tidyAtomic = s.fn<TidyFn>(
            "_ZL22ClumpTidyDestroyAtomicPvS_");
        auto initCam = s.fn<CtorFn>("_ZL18ClumpInitCameraExtPvii");
        auto deinitCam = s.fn<CtorFn>("_ZL20ClumpDeInitCameraExtPvii");
        auto initLight = s.fn<CtorFn>("_ZL17ClumpInitLightExtPvii");
        auto deinitLight = s.fn<CtorFn>(
            "_ZL19ClumpDeInitLightExtPvii");
        using SyncFn = void* (*)(void*);
        auto atomicSync = s.fn<SyncFn>("_ZL10AtomicSyncP16RwObjectHasFrame");
        using CbFn = void* (*)(void*, void*);
        auto clumpCb = s.fn<CbFn>("_ZL13ClumpCallBackP7RpClumpPv");
        using GeomListFn = void* (*)(void*, void*);
        auto geomListInit = s.fn<GeomListFn>(
            "_ZL22GeometryListInitializeP14rpGeometryListP7RpClump");
        using WriteFn = void* (*)(void*, void*);
        auto atomicWrite = s.fn<WriteFn>(
            "_ZL22ClumpAtomicStreamWriteP8RpAtomicPv");
        using ReadFn = void* (*)(void*, void*, void*);
        auto atomicRead = s.fn<ReadFn>(
            "_ZL21ClumpAtomicStreamReadP8RwStreamP11rwFrameListP14rpGeometryList");

        void* clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
        void* atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        void* atomic2 = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        void* geom = s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
            "_Z16RpGeometryCreateiij")(4, 2, 0);
        void* frame = makeFrame(s, {1, 2, 3});
        o.retPtr(clump); o.retPtr(atomic); o.retPtr(geom);
        if (!clump || !atomic || !atomic2 || !geom || !frame)
            return o;
        s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            atomic, geom, 0);
        s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            atomic2, geom, 0);
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame")(atomic, frame);
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic")(clump, atomic);
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic")(clump, atomic2);
        o.ret(clumpCb(clump, nullptr) == clump);
        o.retPtr(clumpCb(nullptr, nullptr));
        // AtomicSync: privateFlags byte +3 bit0 set.
        at<unsigned char>(atomic, 3) = 0;
        o.ret(atomicSync(atomic) == atomic);
        o.ret(at<unsigned char>(atomic, 3));
        // Geometry list: unique geometries (both atomics share).
        struct GeomList { void** geometries; int32_t numGeoms;
                          int32_t pad; };
        GeomList gl{nullptr, -7, 0};
        o.ret(geomListInit(&gl, clump) == &gl);
        o.ret(gl.numGeoms);
        o.retPtr(gl.geometries);
        if (gl.geometries && gl.numGeoms > 0)
            o.ret(gl.geometries[0] == geom);
        if (gl.geometries) std::free(gl.geometries);
        // Atomic stream write with geometry+frame lists.
        void* framesArr[1] = {frame};
        void* geomsArr[1] = {geom};
        struct WriteData {
            void* stream;
            void** frames; int32_t numFrames; int32_t pad0;
            void** geometries; int32_t numGeoms; int32_t pad1;
            int32_t result; int32_t pad2;
        };
        void* ws = memStreamWrite(s);
        WriteData wd{ws, framesArr, 1, 0, geomsArr, 1, 0, 1, 0};
        o.ret(atomicWrite(atomic, &wd) == atomic);
        o.ret(wd.result);
        std::vector<uint8_t> written;
        {
            o.ret((int32_t)streamPos(ws));
            written = closeStreamBytes(s, ws);
            o.ret((int32_t)written.size());
            o.bytes.insert(o.bytes.end(), written.begin(),
                           written.end());
        }
        // Read back: skip outer chunk header (0x0C) so the
        // struct chunk (type 1) is first.
        struct FrameList { void** frames; int32_t numFrames;
                           int32_t pad; };
        struct GeomList2 { void** geometries; int32_t numGeoms;
                           int32_t pad; };
        FrameList fl{framesArr, 1, 0};
        GeomList2 gl2{geomsArr, 1, 0};
        if (written.size() > 0x0C) {
            void* rs = memStreamRead(s, written.data() + 0x0C,
                                     (uint32_t)written.size() - 0x0C);
            void* readAtomic = atomicRead(rs, &fl, &gl2);
            o.retPtr(readAtomic);
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
            if (readAtomic) {
                o.ret(at<void*>(readAtomic, 0x30) == geom);
                o.ret(at<void*>(readAtomic, 8) == frame);
                o.ret(at<unsigned char>(readAtomic, 2));
                tidyAtomic(readAtomic, nullptr);
            }
        }
        // Bad stream read (no chunk).
        unsigned char junk[16] = {};
        void* rs2 = memStreamRead(s, junk, sizeof junk);
        clearError(s);
        o.retPtr(atomicRead(rs2, &fl, &gl2));
        o.err(s);
        closeStreamBytes(s, rs2);
        // Camera/light clump extensions on real objects.
        void* cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        void* light = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(1);
        o.retPtr(cam); o.retPtr(light);
        if (cam) {
            o.ret(initCam(cam, 0, 0) == cam);
            o.retPtr(s.fn<void* (*)(void*)>(
                "_Z16RwCameraGetClumpPK8RwCamera")(cam));
            o.ret(deinitCam(cam, 0, 0) == cam);
        }
        if (light) {
            o.ret(initLight(light, 0, 0) == light);
            o.retPtr(s.fn<void* (*)(void*)>(
                "_Z15RpLightGetClumpPK7RpLight")(light));
            o.ret(deinitLight(light, 0, 0) == light);
        }
        // Tidy destroy: atomic2 standalone, then clump (with
        // atomic still attached).
        tidyAtomic(atomic2, nullptr);
        tidyClump(clump, nullptr);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_clump");
}
} // namespace wave24_clump

// ================= WorldObj (24, mesh/native excluded) ============
namespace wave24_worldobj {
using namespace wave24_frame;
// Batch36: identity old-callback. Objects created after
// world attach may already carry the world extension, so
// calling init again captured World*Sync/BeginUpdate
// itself as oldSync/oldBeginUpdate and the first sync
// recursed until stack overflow (orig 0x2C8778 calls
// ext+0x28 first). Seeding sync/begin/end to this stub
// before init makes the captured old callback safe in
// both the already-inited and not-yet-inited cases.
void* oldCallbackStub(void* p) { return p; }
void seedOldCallbacks(void* obj, bool camera) {
    poke<void*>(obj, 0x20, (void*)&oldCallbackStub);
    if (camera) {
        poke<void*>(obj, 0x30, (void*)&oldCallbackStub);
        poke<void*>(obj, 0x38, (void*)&oldCallbackStub);
    }
}
DT_TEST(wave24, w24_worldobj,
        "_ZL16WorldObjectClosePvii", "_ZL18WorldInitCameraExtPvii",
        "_ZL20WorldDeInitCameraExtPvii", "_ZL18WorldCopyCameraExtPvPKvii",
        "_ZL18WorldInitAtomicExtPvii", "_ZL20WorldDeInitAtomicExtPvii",
        "_ZL18WorldCopyAtomicExtPvPKvii", "_ZL17WorldInitClumpExtPvii",
        "_ZL19WorldDeInitClumpExtPvii", "_ZL17WorldCopyClumpExtPvPKvii",
        "_ZL17WorldInitLightExtPvii", "_ZL19WorldDeInitLightExtPvii",
        "_ZL17WorldCopyLightExtPvPKvii", "_ZL19WorldAddClumpAtomicP8RpAtomicPv",
        "_ZL18WorldAddClumpLightP7RpLightPv", "_ZL19WorldAddClumpCameraP8RwCameraPv",
        "_ZL22WorldRemoveClumpAtomicP8RpAtomicPv", "_ZL21WorldRemoveClumpLightP7RpLightPv",
        "_ZL22WorldRemoveClumpCameraP8RwCameraPv", "_ZL15WorldCameraSyncP16RwObjectHasFrame",
        "_ZL22WorldCameraBeginUpdateP8RwCamera", "_ZL20WorldCameraEndUpdateP8RwCamera",
        "_ZL15WorldAtomicSyncP16RwObjectHasFrame", "_ZL14WorldLightSyncP16RwObjectHasFrame") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using CtorFn = void* (*)(void*, int32_t, int32_t);
        using CopyFn = void* (*)(void*, const void*, int32_t,
                                 int32_t);
        auto initCam = s.fn<CtorFn>("_ZL18WorldInitCameraExtPvii");
        auto deinitCam = s.fn<CtorFn>("_ZL20WorldDeInitCameraExtPvii");
        auto copyCam = s.fn<CopyFn>("_ZL18WorldCopyCameraExtPvPKvii");
        auto initAtom = s.fn<CtorFn>("_ZL18WorldInitAtomicExtPvii");
        auto deinitAtom = s.fn<CtorFn>("_ZL20WorldDeInitAtomicExtPvii");
        auto copyAtom = s.fn<CopyFn>("_ZL18WorldCopyAtomicExtPvPKvii");
        auto initClump = s.fn<CtorFn>("_ZL17WorldInitClumpExtPvii");
        auto deinitClump = s.fn<CtorFn>("_ZL19WorldDeInitClumpExtPvii");
        auto copyClump = s.fn<CopyFn>("_ZL17WorldCopyClumpExtPvPKvii");
        auto initLight = s.fn<CtorFn>("_ZL17WorldInitLightExtPvii");
        auto deinitLight = s.fn<CtorFn>(
            "_ZL19WorldDeInitLightExtPvii");
        auto copyLight = s.fn<CopyFn>("_ZL17WorldCopyLightExtPvPKvii");
        using CbFn = void* (*)(void*, void*);
        auto addAtom = s.fn<CbFn>("_ZL19WorldAddClumpAtomicP8RpAtomicPv");
        auto addLight = s.fn<CbFn>("_ZL18WorldAddClumpLightP7RpLightPv");
        auto addCam = s.fn<CbFn>("_ZL19WorldAddClumpCameraP8RwCameraPv");
        auto remAtom = s.fn<CbFn>("_ZL22WorldRemoveClumpAtomicP8RpAtomicPv");
        auto remLight = s.fn<CbFn>("_ZL21WorldRemoveClumpLightP7RpLightPv");
        auto remCam = s.fn<CbFn>("_ZL22WorldRemoveClumpCameraP8RwCameraPv");
        using SyncFn = void* (*)(void*);
        auto camSync = s.fn<SyncFn>("_ZL15WorldCameraSyncP16RwObjectHasFrame");
        auto camBegin = s.fn<SyncFn>("_ZL22WorldCameraBeginUpdateP8RwCamera");
        auto camEnd = s.fn<SyncFn>("_ZL20WorldCameraEndUpdateP8RwCamera");
        auto atomSync = s.fn<SyncFn>("_ZL15WorldAtomicSyncP16RwObjectHasFrame");
        auto lightSync = s.fn<SyncFn>("_ZL14WorldLightSyncP16RwObjectHasFrame");

        // World with one root sector via RpWorldCreate bbox.
        struct BBox { V3 sup; V3 inf; };
        BBox bbox{{100, 100, 100}, {-100, -100, -100}};
        void* world = s.fn<void* (*)(void*)>(
            "_Z13RpWorldCreateP6RwBBox")(&bbox);
        o.retPtr(world);
        void* clump = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
        void* atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        void* geom = s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
            "_Z16RpGeometryCreateiij")(4, 2, 0);
        void* cam = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        void* light = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(2);
        void* frame = makeFrame(s, {0, 0, 0});
        o.retPtr(clump); o.retPtr(atomic); o.retPtr(cam);
        o.retPtr(light);
        if (!world || !clump || !atomic || !geom || !cam ||
            !light || !frame)
            return o;
        s.fn<void* (*)(void*, void*, uint32_t)>(
            "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj")(
            atomic, geom, 0);
        s.fn<void* (*)(void*, void*)>(
            "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame")(atomic, frame);
        // Bounding sphere for atomic sync.
        poke<V3>(atomic, 0x38, {0, 0, 0});
        poke<float>(atomic, 0x44, 10.0f);
        poke<void*>(cam, 8, frame);
        poke<void*>(light, 8, frame);
        poke<float>(light, 0x28, 50.0f); // radius

        // Extension init/deinit/copy on real objects. Objects
        // created after world attach already carry extensions;
        // calling init again re-seeds deterministically.
        seedOldCallbacks(cam, true);
        seedOldCallbacks(atomic, false);
        seedOldCallbacks(light, false);
        o.ret(initCam(cam, 0, 0) == cam);
        o.ret(initAtom(atomic, 0, 0) == atomic);
        o.ret(initClump(clump, 0, 0) == clump);
        o.ret(initLight(light, 0, 0) == light);
        o.retPtr(s.fn<void* (*)(void*)>(
            "_Z15RpClumpGetWorldPK7RpClump")(clump));
        o.retPtr(s.fn<void* (*)(void*)>(
            "_Z15RpLightGetWorldPK7RpLight")(light));
        // Sync with no world: oldSync paths.
        o.retPtr(camSync(cam));
        o.retPtr(atomSync(atomic));
        clearError(s);
        o.retPtr(lightSync(light));
        o.err(s);
        // Add to world via callbacks.
        o.ret(addAtom(atomic, world) == atomic);
        o.ret(addCam(cam, world) == cam);
        o.ret(addLight(light, world) == light);
        o.ret(s.fn<void* (*)(void*)>(
            "_Z15RpLightGetWorldPK7RpLight")(light) == world);
        // Sync in world (sector traversal + ties).
        o.retPtr(atomSync(atomic));
        // Light subtype: negative takes sector path.
        at<unsigned char>(light, 1) = 0xFF;
        clearError(s);
        o.retPtr(lightSync(light));
        o.err(s);
        at<unsigned char>(light, 1) = 2;
        o.retPtr(lightSync(light));
        o.retPtr(camSync(cam));
        // Camera begin/end update (device stubs return 1).
        o.retPtr(camBegin(cam));
        o.ret(at<void*>(s.eng, 8) == world);
        o.retPtr(camEnd(cam));
        o.retPtr(at<void*>(s.eng, 8));
        // Copy extensions to fresh objects.
        void* cam2 = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        void* atomic2 = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        void* clump2 = s.fn<void* (*)()>("_Z13RpClumpCreatev")();
        void* light2 = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(2);
        if (cam2) {
            seedOldCallbacks(cam2, true);
            initCam(cam2, 0, 0);
            poke<void*>(cam2, 8, frame);
            o.ret(copyCam(cam2, cam, 0, 0) == cam2);
        }
        if (atomic2) {
            seedOldCallbacks(atomic2, false);
            initAtom(atomic2, 0, 0);
            o.ret(copyAtom(atomic2, atomic, 0, 0) == atomic2);
        }
        if (light2) {
            seedOldCallbacks(light2, false);
            initLight(light2, 0, 0);
            poke<void*>(light2, 8, frame);
            o.ret(copyLight(light2, light, 0, 0) == light2);
            o.ret(s.fn<void* (*)(void*)>(
                "_Z15RpLightGetWorldPK7RpLight")(light2) == world);
            o.ret(remLight(light2, world) == light2);
            o.retPtr(s.fn<void* (*)(void*)>(
                "_Z15RpLightGetWorldPK7RpLight")(light2));
        }
        if (clump2) {
            initClump(clump2, 0, 0);
            // Src clump has no world: copy is no-op.
            o.ret(copyClump(clump2, clump, 0, 0) == clump2);
            o.retPtr(s.fn<void* (*)(void*)>(
                "_Z15RpClumpGetWorldPK7RpClump")(clump2));
        }
        // Remove callbacks.
        o.ret(remAtom(atomic, world) == atomic);
        o.ret(remCam(cam, world) == cam);
        o.ret(remLight(light, world) == light);
        o.retPtr(s.fn<void* (*)(void*)>(
            "_Z15RpLightGetWorldPK7RpLight")(light));
        // Remove again (world mismatch paths).
        o.ret(remAtom(atomic, world) == atomic);
        o.ret(remCam(cam, world) == cam);
        o.ret(remLight(light, world) == light);
        // Deinit extensions.
        o.ret(deinitCam(cam, 0, 0) == cam);
        o.ret(deinitAtom(atomic, 0, 0) == atomic);
        o.ret(deinitClump(clump, 0, 0) == clump);
        o.ret(deinitLight(light, 0, 0) == light);
        if (cam2) o.ret(deinitCam(cam2, 0, 0) == cam2);
        if (atomic2) o.ret(deinitAtom(atomic2, 0, 0) == atomic2);
        if (clump2) o.ret(deinitClump(clump2, 0, 0) == clump2);
        if (light2) o.ret(deinitLight(light2, 0, 0) == light2);
        // Close world-object module last.
        auto close = s.fn<CtorFn>("_ZL16WorldObjectClosePvii");
        o.ret(close(s.eng, kOffWorldObj, 0x10) == s.eng);
        o.retPtr(at<void*>(s.eng, kOffWorldObj));
        o.retPtr(at<void*>(s.eng, kOffWorldObj + 8));
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w24_worldobj");
}
} // namespace wave24_worldobj
