// Differential A/B wave 27: sisa _ZL murni 114 sesudah
// wave24 (HEAD 2705d6c, verified 12.636/18.265). Pool =
// baris _ZL belum verified yang mangled-nya belum disebut di
// native/tests/*.cpp mana pun, dikurangi 4 baris jpeg
// duplikat nama dan 3 nama non-murni T+t (tidak diklaim di
// sini sesuai tugas; mangled mereka sengaja tidak ditulis
// agar accounting "belum disebut" tidak berubah).
//
// File ini mengklaim 51 simbol dalam 12 case: tri-strip
// bameshop (12), mesh/native stream baworobj (12), batextur
// (7), babinwor (5), jpeg huff/coef/master (11), p2define
// (4). Semua dipanggil literal di body case-nya (dicek
// statis), fixture fabrikasi, tanpa check(true) skeleton.
// Sisa 63 dari 114 tidak diklaim: mayoritas render GL-live
// (im2d/sprite/matfx/skin-mbr/submit-nolight/atomic dan
// worldsector pipe), JNI/thread, PadHandler, callback
// render/model-info, baimage/baresamp, p2dep/p2heap,
// bamemory/batkreg, charset, baworld render, dan jpeg
// fdct/main/prep di luar grup tugas ini.
//
// Catatan jujur generate tri-strip: GenerateCommon
// membebaskan pointer interior (indices = outMesh+1), yang
// dengan allocator asli kemungkinan abort di kedua sisi.
// Case w27_tristrip_generate karena itu memasang tracking
// allocator fixture yang sama untuk kedua sisi: free valid
// benar-benar di-free, free interior dicatat (ukuran +
// offset) sebagai no-op, dan log alokasi ikut dibandingkan
// sehingga quirk itu terobservasi, bukan disembunyikan.
// Koordinator boleh memveto pilihan ini.
//
// Pola test_wave24.cpp: blok RwGlobals fabrikasi per sisi,
// stub pencatat stdFunc/device, modul dibuka di offset
// tetap, plugin attach prasyarat tidak diklaim. Pointer
// dinormalisasi (null/non-null/relasi/indeks/offset),
// alamat mentah tidak dibandingkan antar sisi.
// BELUM TERBUKTI: file ini belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit).
#define _GNU_SOURCE 1
#include "../framework.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace wave27 {

struct V3 { float x, y, z; };
struct RwErrorA { int32_t pluginID, errorCode; };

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
int ptrIndex(const void* p, const void* const* table, int n) {
    if (!p) return -1;
    for (int i = 0; i < n; ++i)
        if (table[i] == p) return i;
    return -2;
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

// Plugin/world setup (wave24 pattern, unclaimed
// prerequisites): world attach, optional family attach,
// render-pipeline open, optional family open, world +
// world-object open, module opens.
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

// Mesh header snapshot (RpMeshHeader 0x18, RpMesh 0x20):
// flags/numMeshes/serial/total, per mesh numIndices +
// material index in table + indices.
void outMeshHeader(Out& o, const void* hdr,
                   const void* const* matTable, int numMats) {
    if (!hdr) { o.ret(-1); return; }
    o.ret(at<int32_t>(hdr, 0));
    o.ret(at<uint16_t>(hdr, 4));
    o.ret(at<uint16_t>(hdr, 6));
    o.ret(at<int32_t>(hdr, 8));
    o.ret(at<int32_t>(hdr, 0xC));
    uint16_t numMeshes = at<uint16_t>(hdr, 4);
    for (uint16_t i = 0; i < numMeshes && i < 64; ++i) {
        const unsigned char* mesh =
            static_cast<const unsigned char*>(hdr) + 0x18 + i * 0x20;
        uint32_t numIndices = at<uint32_t>(mesh, 8);
        o.ret((int32_t)numIndices);
        o.ret(ptrIndex(at<void*>(mesh, 0x10), matTable, numMats));
        const uint16_t* indices = at<uint16_t*>(mesh, 0);
        o.retPtr(indices);
        if (indices && numIndices < 4096)
            for (uint32_t j = 0; j < numIndices; ++j)
                o.ret(indices[j]);
    }
}

} // namespace wave27

// ================= tri-strip small (4) ============================
namespace wave27_tristrip_small {
using namespace wave27;
// RpBuildMeshTriangle 0x10 {vertIndex[3] u16, material +8};
// RpMaterial {texture +0, color +8 (alpha +0xB), pipeline
// +0x10}; RwTexture {raster +0}; RwRaster cFormat +0x2E.
// RpTriStripPolygon 0x60 {inEndLink +0, inUsedLink +0x10,
// inFreeLink +0x20, numEdges +0x30, edges[3] +0x38,
// vertIndex[3] +0x50, testFrame +0x58}; RpTriStripEdge
// 0x38 {inUsedLink +0, inFreeLink +0x10, poly1 +0x20,
// poly2 +0x28, vert1 +0x30, vert2 +0x32, strip +0x34}.
// RpMesh {indices +0, numIndices +8, material +0x10}.
DT_TEST(wave27, w27_tristrip_small,
        "_ZL12SortPolygonsPKvS0_",
        "_ZL23_rpTriStripEdgeFindNextP14RpTriStripEdgeP17RpTriStripPolygontj",
        "_ZL19_rpTriStripGetStripP8RwLLLinkPP17RpTriStripPolygonS3_S3_PtS4_S4_",
        "_ZL25SortPolygonsInTriListMeshP6RpMeshP12RpMeshHeaderPv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using SortFn = int32_t (*)(const void*, const void*);
        using FindNextFn = void* (*)(void*, void*, uint16_t,
                                     uint32_t);
        using GetStripFn = void (*)(void*, void**, void**, void**,
                                    uint16_t*, uint16_t*,
                                    uint16_t*);
        using SortMeshFn = void* (*)(void*, void*, void*);
        auto sortPolygons = s.fn<SortFn>("_ZL12SortPolygonsPKvS0_");
        auto edgeFindNext = s.fn<FindNextFn>(
            "_ZL23_rpTriStripEdgeFindNextP14RpTriStripEdgeP17RpTriStripPolygontj");
        auto getStrip = s.fn<GetStripFn>(
            "_ZL19_rpTriStripGetStripP8RwLLLinkPP17RpTriStripPolygonS3_S3_PtS4_S4_");
        auto sortInMesh = s.fn<SortMeshFn>(
            "_ZL25SortPolygonsInTriListMeshP6RpMeshP12RpMeshHeaderPv");

        // Shared-address material/texture/raster fixture so
        // pointer ordering is identical on both sides.
        alignas(8) static unsigned char mats[4][0x28];
        alignas(8) static unsigned char texs[3][0x68];
        alignas(8) static unsigned char rasters[3][0x48];
        alignas(8) static unsigned char pipes[2][0x48];
        std::memset(mats, 0, sizeof mats);
        std::memset(texs, 0, sizeof texs);
        std::memset(rasters, 0, sizeof rasters);
        for (int i = 0; i < 4; ++i) mats[i][0xB] = 0xFF;
        poke<void*>(texs[0], 0, rasters[0]);
        poke<void*>(texs[1], 0, rasters[1]);
        poke<void*>(texs[2], 0, rasters[2]);
        rasters[0][0x2E] = 6;  // opaque format
        rasters[1][0x2E] = 5;  // transparent format
        rasters[2][0x2E] = 6;
        poke<void*>(mats[0], 0, texs[0]);
        poke<void*>(mats[1], 0, texs[1]); // transparent raster
        poke<void*>(mats[2], 0, texs[2]);
        mats[2][0xB] = 0x80;              // translucent
        poke<void*>(mats[3], 0x10, pipes[1]);
        poke<void*>(mats[0], 0x10, pipes[0]);
        alignas(8) unsigned char tris[6][0x10] = {};
        const void* triMats[6] = {mats[0], mats[1], mats[2],
                                  mats[3], nullptr, mats[0]};
        for (int i = 0; i < 6; ++i)
            poke<const void*>(tris[i], 8, triMats[i]);
        const void* triPtrs[6];
        for (int i = 0; i < 6; ++i) triPtrs[i] = tris[i];
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 6; ++j)
                o.ret(sortPolygons(&triPtrs[i], &triPtrs[j]));

        // Fabricated polygon/edge graph: strip chain
        // P0-P1-P2-P3 via strip edges E0,E1,E2; boundary
        // edges E3..E5 with null other polygon.
        alignas(8) unsigned char polys[4][0x60] = {};
        alignas(8) unsigned char edges[6][0x38] = {};
        const uint16_t verts[4][3] = {{0, 1, 2}, {2, 1, 3},
                                      {2, 3, 4}, {4, 3, 5}};
        for (int i = 0; i < 4; ++i) {
            poke<uint32_t>(polys[i], 0x30, 3);
            for (int j = 0; j < 3; ++j)
                poke<uint16_t>(polys[i], 0x50 + j * 2, verts[i][j]);
            poke<uint32_t>(polys[i], 0x58, 0);
            // inFreeLink.next non-null (still free).
            poke<void*>(polys[i], 0x20, polys[i]);
        }
        auto setEdge = [&](int idx, int p1, int p2, uint16_t v1,
                           uint16_t v2, int32_t strip) {
            poke<void*>(edges[idx], 0x20,
                        p1 >= 0 ? (void*)polys[p1] : nullptr);
            poke<void*>(edges[idx], 0x28,
                        p2 >= 0 ? (void*)polys[p2] : nullptr);
            poke<uint16_t>(edges[idx], 0x30, v1);
            poke<uint16_t>(edges[idx], 0x32, v2);
            poke<int32_t>(edges[idx], 0x34, strip);
        };
        setEdge(0, 0, 1, 1, 2, 1);
        setEdge(1, 1, 2, 2, 3, 1);
        setEdge(2, 2, 3, 3, 4, 1);
        setEdge(3, 0, -1, 0, 1, 0);
        setEdge(4, 0, -1, 0, 2, 0);
        setEdge(5, 3, -1, 4, 5, 0);
        // Polygon edge slots (order matters to FindNext).
        poke<void*>(polys[0], 0x38, edges[3]);
        poke<void*>(polys[0], 0x40, edges[0]);
        poke<void*>(polys[0], 0x48, edges[4]);
        poke<void*>(polys[1], 0x38, edges[0]);
        poke<void*>(polys[1], 0x40, edges[1]);
        poke<void*>(polys[1], 0x48, edges[3]);
        poke<void*>(polys[2], 0x38, edges[1]);
        poke<void*>(polys[2], 0x40, edges[2]);
        poke<void*>(polys[2], 0x48, edges[4]);
        poke<void*>(polys[3], 0x38, edges[2]);
        poke<void*>(polys[3], 0x40, edges[5]);
        poke<void*>(polys[3], 0x48, edges[3]);
        auto edgeIndex = [&](const void* p) {
            if (!p) return -1;
            return (int)(((const unsigned char*)p -
                          &edges[0][0]) / 0x38);
        };
        auto polyIndex = [&](const void* p) {
            if (!p) return -1;
            return (int)(((const unsigned char*)p -
                          &polys[0][0]) / 0x60);
        };
        // EdgeFindNext variants: otherIndex filter, testFrame
        // match/mismatch, inFreeLink.next null.
        o.ret(edgeIndex(edgeFindNext(edges[0], polys[1], 1, 7)));
        o.ret(edgeIndex(edgeFindNext(edges[0], polys[1], 2, 7)));
        o.ret(edgeIndex(edgeFindNext(edges[0], polys[1], 3, 7)));
        poke<uint32_t>(polys[2], 0x58, 7);
        o.ret(edgeIndex(edgeFindNext(edges[0], polys[1], 1, 7)));
        poke<uint32_t>(polys[2], 0x58, 0);
        poke<void*>(polys[2], 0x20, nullptr);
        o.ret(edgeIndex(edgeFindNext(edges[0], polys[1], 1, 7)));
        poke<void*>(polys[2], 0x20, polys[2]);
        o.ret(edgeIndex(edgeFindNext(edges[3], polys[0], 0, 7)));
        o.ret(edgeIndex(edgeFindNext(edges[2], polys[3], 4, 7)));
        // GetStrip: chain lengths 4 (from P0), 2 (from P2
        // after clearing E2 strip), 1 (isolated P3).
        for (int start : {0, 1}) {
            void *p1 = nullptr, *p2 = nullptr, *p3 = nullptr;
            uint16_t i1 = 99, i2 = 99, i3 = 99;
            getStrip(polys[start], &p1, &p2, &p3, &i1, &i2, &i3);
            o.ret(polyIndex(p1)); o.ret(polyIndex(p2));
            o.ret(polyIndex(p3));
            o.ret(i1); o.ret(i2); o.ret(i3);
        }
        poke<int32_t>(edges[2], 0x34, 0);
        {
            void *p1 = nullptr, *p2 = nullptr, *p3 = nullptr;
            uint16_t i1 = 99, i2 = 99, i3 = 99;
            getStrip(polys[2], &p1, &p2, &p3, &i1, &i2, &i3);
            o.ret(polyIndex(p1)); o.ret(polyIndex(p2));
            o.ret(polyIndex(p3));
            o.ret(i1); o.ret(i2); o.ret(i3);
            getStrip(polys[3], &p1, &p2, &p3, &i1, &i2, &i3);
            o.ret(polyIndex(p1)); o.ret(polyIndex(p2));
            o.ret(polyIndex(p3));
            o.ret(i1); o.ret(i2); o.ret(i3);
        }
        poke<int32_t>(edges[2], 0x34, 1);

        // SortPolygonsInTriListMesh: vertex-disjoint reorder.
        // Indices stay <= 7 (tag-buffer quirk stays in range).
        const uint16_t indexSets[3][12] = {
            {0, 1, 2, 2, 3, 4, 4, 5, 6, 0, 6, 7},
            {0, 1, 2, 3, 4, 5, 0, 1, 3, 2, 4, 5},
            {5, 6, 7, 0, 1, 2, 0, 0, 0, 0, 0, 0},
        };
        const uint32_t indexCounts[3] = {12, 12, 6};
        for (int v = 0; v < 3; ++v) {
            uint16_t indices[12];
            std::memcpy(indices, indexSets[v], sizeof indices);
            alignas(8) unsigned char mesh[0x20] = {};
            poke<uint16_t*>(mesh, 0, indices);
            poke<uint32_t>(mesh, 8, indexCounts[v]);
            o.ret(sortInMesh(mesh, nullptr, nullptr) == mesh);
            for (uint32_t i = 0; i < indexCounts[v]; ++i)
                o.ret(indices[i]);
        }
        {
            alignas(8) unsigned char mesh[0x20] = {};
            uint16_t indices[1] = {0};
            poke<uint16_t*>(mesh, 0, indices);
            poke<uint32_t>(mesh, 8, 0);
            o.ret(sortInMesh(mesh, nullptr, nullptr) == mesh);
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_tristrip_small");
}
} // namespace wave27_tristrip_small

// ================= tri-strip mesh create/output (2) ===============
namespace wave27_tristrip_mesh {
using namespace wave27;
// RpTriStripMesh 0x58 {numPolygons +0, polygonEndList +8,
// polygonUsedList +0x18, polygonFreeList +0x28,
// edgeUsedList +0x38, edgeFreeList +0x48}; polygon pool at
// mesh+0x58, edge pool after numTriangles polygons.
// RpTriStripData 0x18 {ignoreWinding +0, stripCB +8,
// data +0x10}.
DT_TEST(wave27, w27_tristrip_mesh,
        "_ZL21_rpTriStripMeshCreatePP19RpBuildMeshTrianglej",
        "_ZL27_rpTriStripMeshCreateOutputP14RpTriStripMeshP6RpMeshP14RpTriStripData") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using CreateFn = void* (*)(void**, uint32_t);
        using OutputFn = void (*)(void*, void*, void*);
        auto meshCreate = s.fn<CreateFn>(
            "_ZL21_rpTriStripMeshCreatePP19RpBuildMeshTrianglej");
        auto meshOutput = s.fn<OutputFn>(
            "_ZL27_rpTriStripMeshCreateOutputP14RpTriStripMeshP6RpMeshP14RpTriStripData");
        // Quad strip (4 tris) + degenerate + isolated tri.
        const uint16_t triVerts[6][3] = {
            {0, 1, 2}, {2, 1, 3}, {2, 3, 4},
            {4, 3, 5}, {6, 6, 7}, {8, 9, 10},
        };
        const int kNumTris = 6;
        auto buildMesh = [&]() -> unsigned char* {
            alignas(8) static unsigned char tris[6][0x10];
            std::memset(tris, 0, sizeof tris);
            const void* triPtrs[6];
            for (int i = 0; i < kNumTris; ++i) {
                for (int j = 0; j < 3; ++j)
                    poke<uint16_t>(tris[i], j * 2, triVerts[i][j]);
                triPtrs[i] = tris[i];
            }
            return static_cast<unsigned char*>(
                meshCreate(const_cast<void**>(triPtrs), kNumTris));
        };
        auto snapshotMesh = [&](unsigned char* mesh) {
            o.retPtr(mesh);
            if (!mesh) return;
            o.ret(at<int32_t>(mesh, 0)); // numPolygons
            unsigned char* polys = mesh + 0x58;
            unsigned char* edgePool = polys + kNumTris * 0x60;
            auto polyIndex = [&](const void* p) {
                if (!p) return -1;
                return (int)(((const unsigned char*)p - polys) /
                             0x60);
            };
            auto edgeIndex = [&](const void* p) {
                if (!p) return -1;
                return (int)(((const unsigned char*)p - edgePool) /
                             0x38);
            };
            // Walk used/end lists (link offsets 0x10 / 0).
            for (int listOff : {0x18, 0x08}) {
                int linkOff = listOff == 0x18 ? 0x10 : 0;
                void* head = mesh + listOff;
                void* link = at<void*>(head, 0);
                int guard = 0;
                while (link && link != head && guard++ < 32) {
                    unsigned char* poly =
                        static_cast<unsigned char*>(link) - linkOff;
                    o.ret(polyIndex(poly));
                    link = at<void*>(link, 0);
                }
                o.ret(-9);
            }
            for (int i = 0; i < kNumTris; ++i) {
                unsigned char* poly = polys + i * 0x60;
                o.ret(at<uint32_t>(poly, 0x30)); // numEdges
                for (int j = 0; j < 3; ++j)
                    o.ret(at<uint16_t>(poly, 0x50 + j * 2));
                o.ret(at<uint32_t>(poly, 0x58)); // testFrame
                for (int j = 0; j < 3; ++j) {
                    unsigned char* edge =
                        at<unsigned char*>(poly, 0x38 + j * 8);
                    o.ret(edgeIndex(edge));
                    if (edge) {
                        o.ret(at<uint16_t>(edge, 0x30));
                        o.ret(at<uint16_t>(edge, 0x32));
                        o.ret(at<int32_t>(edge, 0x34));
                        o.ret(polyIndex(at<void*>(edge, 0x20)));
                        o.ret(polyIndex(at<void*>(edge, 0x28)));
                    }
                }
            }
        };
        unsigned char* mesh = buildMesh();
        snapshotMesh(mesh);
        // CreateOutput variants on fresh meshes: strip chain
        // over shared edges, winding maintained / ignored,
        // and no strip edges at all.
        for (int variant = 0; variant < 3; ++variant) {
            unsigned char* m = buildMesh();
            o.retPtr(m);
            if (!m) continue;
            unsigned char* polys = m + 0x58;
            if (variant < 2) {
                // Mark shared edges of P0-P1-P2-P3 as strip.
                for (int i = 0; i < 3; ++i) {
                    unsigned char* poly = polys + i * 0x60;
                    for (int j = 0; j < 3; ++j) {
                        unsigned char* edge =
                            at<unsigned char*>(poly, 0x38 + j * 8);
                        if (edge && at<void*>(edge, 0x20) &&
                            at<void*>(edge, 0x28))
                            poke<int32_t>(edge, 0x34, 1);
                    }
                }
            }
            uint16_t indices[256];
            std::memset(indices, 0xEE, sizeof indices);
            alignas(8) unsigned char outMesh[0x20] = {};
            poke<uint16_t*>(outMesh, 0, indices);
            alignas(8) unsigned char data[0x18] = {};
            poke<int32_t>(data, 0, variant == 1 ? 1 : 0);
            meshOutput(m, outMesh, data);
            uint32_t numIndices = at<uint32_t>(outMesh, 8);
            o.ret((int32_t)numIndices);
            if (numIndices < 256)
                for (uint32_t i = 0; i < numIndices; ++i)
                    o.ret(indices[i]);
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_tristrip_mesh");
}
} // namespace wave27_tristrip_mesh

// ================= tri-strip bin/follow/join (4) ==================
namespace wave27_tristrip_bin {
using namespace wave27;
// TriBinEntry 0x40 {tri +0, edge[3] +8, next +0x20,
// prev +0x28, used +0x30, used2 +0x34, adjCount u8 +0x38};
// Edge 0x20 {v1 +0, v2 +2, tri1 +8, tri2 +0x10, next
// +0x18}; MeshOpFreeLists 0x10 {binEntryFreeList +0,
// edgeFreeList +8}; TriStripListEntry 0x18 {strip +0,
// stripLen +8, stripSize +0xC, next +0x10}; TriStripList
// {head +0}. Mesh globals triStripListEntryFreeList at
// eng+kOffMesh+8.
DT_TEST(wave27, w27_tristrip_bin,
        "_ZL27TriStripBinEntryArrayCreatejP15MeshOpFreeListsPP4EdgeP19RpBuildMeshTriangle",
        "_ZL19TriStripMarkTriUsedP11TriBinEntryP10TriBinListi",
        "_ZL14TriStripFollowP17TriStripListEntryP4EdgeP10TriBinListP19RpBuildMeshTrianglei",
        "_ZL12TriStripJoinP12TriStripListi") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        openModule(s, "_Z11_rpMeshOpenPvii", kOffMesh, 0x38);
        using BinCreateFn = void** (*)(uint32_t, void*, void**,
                                       void*);
        using MarkFn = void (*)(void*, void*, int32_t);
        using FollowFn = uint32_t (*)(void*, void*, void*, void*,
                                      int32_t);
        using JoinFn = int32_t (*)(void*, int32_t);
        auto binCreate = s.fn<BinCreateFn>(
            "_ZL27TriStripBinEntryArrayCreatejP15MeshOpFreeListsPP4EdgeP19RpBuildMeshTriangle");
        auto markUsed = s.fn<MarkFn>(
            "_ZL19TriStripMarkTriUsedP11TriBinEntryP10TriBinListi");
        auto follow = s.fn<FollowFn>(
            "_ZL14TriStripFollowP17TriStripListEntryP4EdgeP10TriBinListP19RpBuildMeshTrianglei");
        auto join = s.fn<JoinFn>("_ZL12TriStripJoinP12TriStripListi");
        const uint16_t triVerts[5][3] = {
            {0, 1, 2}, {2, 1, 3}, {2, 3, 4}, {4, 3, 5}, {6, 7, 8},
        };
        const int kNumTris = 5;
        alignas(8) unsigned char tris[5][0x10] = {};
        for (int i = 0; i < kNumTris; ++i)
            for (int j = 0; j < 3; ++j)
                poke<uint16_t>(tris[i], j * 2, triVerts[i][j]);
        struct BinFix {
            alignas(8) unsigned char freeLists[0x10] = {};
            void* edgelist = nullptr;
            void** entries = nullptr;
            alignas(8) unsigned char bins[4][8] = {};
        };
        auto makeBins = [&](BinFix& f) {
            f.entries = binCreate(kNumTris, f.freeLists,
                                  &f.edgelist, tris);
            // used2 is uninitialised by create (quirk): zero
            // it here so attempt<=3 paths are deterministic.
            if (f.entries)
                for (int i = 0; i < kNumTris; ++i)
                    poke<int32_t>(f.entries[i], 0x34, 0);
            // BinListInsert equivalent.
            for (int i = 0; i < kNumTris; ++i) {
                unsigned char* entry =
                    static_cast<unsigned char*>(f.entries[i]);
                int adj = entry[0x38];
                void* head = at<void*>(f.bins[adj], 0);
                poke<void*>(entry, 0x20, head);
                if (head) poke<void*>(head, 0x28, entry);
                poke<void*>(f.bins[adj], 0, entry);
                poke<void*>(entry, 0x28, nullptr);
            }
        };
        auto entryIndex = [&](BinFix& f, const void* p) {
            if (!p) return -1;
            for (int i = 0; i < kNumTris; ++i)
                if (f.entries[i] == p) return i;
            return -2;
        };
        auto snapshotBins = [&](BinFix& f) {
            o.retPtr(f.entries);
            o.retPtr(at<void*>(f.freeLists, 0));
            o.retPtr(at<void*>(f.freeLists, 8));
            if (!f.entries) return;
            for (int i = 0; i < kNumTris; ++i) {
                unsigned char* entry =
                    static_cast<unsigned char*>(f.entries[i]);
                o.ret(at<int32_t>(entry, 0));      // tri
                o.ret(entry[0x38]);                // adjCount
                o.ret(at<int32_t>(entry, 0x30));  // used
                o.ret(at<int32_t>(entry, 0x34));  // used2
                for (int j = 0; j < 3; ++j) {
                    unsigned char* edge =
                        at<unsigned char*>(entry, 8 + j * 8);
                    o.retPtr(edge);
                    if (edge) {
                        o.ret(at<uint16_t>(edge, 0));
                        o.ret(at<uint16_t>(edge, 2));
                        o.ret(entryIndex(f, at<void*>(edge, 8)));
                        o.ret(entryIndex(f, at<void*>(edge, 0x10)));
                    }
                }
            }
            // Edgelist walk.
            void* edge = f.edgelist;
            int guard = 0;
            while (edge && guard++ < 32) {
                o.ret(at<uint16_t>(edge, 0));
                o.ret(at<uint16_t>(edge, 2));
                o.ret(entryIndex(f, at<void*>(edge, 8)));
                o.ret(entryIndex(f, at<void*>(edge, 0x10)));
                edge = at<void*>(edge, 0x18);
            }
            o.ret(-9);
            // Bin heads order.
            for (int b = 0; b < 4; ++b) {
                void* entry = at<void*>(f.bins[b], 0);
                int g2 = 0;
                while (entry && g2++ < 16) {
                    o.ret(entryIndex(f, entry));
                    entry = at<void*>(entry, 0x20);
                }
                o.ret(-9);
            }
        };
        {
            BinFix f;
            makeBins(f);
            snapshotBins(f);
            // MarkTriUsed attempt<=3: used2 only.
            markUsed(f.entries[1], f.bins, 2);
            snapshotBins(f);
            // MarkTriUsed attempt>3: used + neighbour re-bin.
            markUsed(f.entries[1], f.bins, 4);
            snapshotBins(f);
            markUsed(f.entries[4], f.bins, 4);
            snapshotBins(f);
        }
        // Follow from tri 0 across shared edge, both attempt
        // regimes, fresh bins each time.
        for (int attempt : {4, 1}) {
            BinFix f;
            makeBins(f);
            uint16_t stripBuf[64] = {};
            stripBuf[0] = 0; stripBuf[1] = 1; stripBuf[2] = 2;
            alignas(8) unsigned char stripEntry[0x18] = {};
            poke<uint16_t*>(stripEntry, 0, stripBuf);
            poke<uint32_t>(stripEntry, 8, 3);
            poke<uint32_t>(stripEntry, 0xC, 64);
            markUsed(f.entries[0], f.bins, attempt);
            // Shared edge of tri0/tri1 is tri0 edge[1] (1-2).
            void* shared =
                at<void*>(f.entries[0], 8 + 1 * 8);
            o.ret((int32_t)follow(stripEntry, shared, f.bins,
                                  tris, attempt));
            uint32_t len = at<uint32_t>(stripEntry, 8);
            o.ret((int32_t)len);
            if (len < 64)
                for (uint32_t i = 0; i < len; ++i)
                    o.ret(stripBuf[i]);
            snapshotBins(f);
        }
        // Join: entries from the mesh-globals freelist.
        void* entryFreeList =
            s.fn<void* (*)(int32_t, int32_t, int32_t)>(
                "_Z16RwFreeListCreateiii")(0x18, 8, 4);
        poke<void*>(s.eng, kOffMesh + 8, entryFreeList);
        auto freeListAlloc =
            s.fn<void* (*)(void*)>(
                "_Z20_rwFreeListAllocRealP10RwFreeList");
        auto makeEntry = [&](const uint16_t* verts, uint32_t len) {
            unsigned char* entry =
                static_cast<unsigned char*>(freeListAlloc(
                    entryFreeList));
            uint16_t* buf = static_cast<uint16_t*>(
                std::malloc(len * 2));
            std::memcpy(buf, verts, len * 2);
            poke<uint16_t*>(entry, 0, buf);
            poke<uint32_t>(entry, 8, len);
            poke<uint32_t>(entry, 0xC, len);
            poke<void*>(entry, 0x10, nullptr);
            return entry;
        };
        struct JoinCase {
            uint16_t a[4]; uint32_t aLen;
            uint16_t b[4]; uint32_t bLen;
            int32_t winding;
        };
        const JoinCase joinCases[5] = {
            {{0, 1, 2, 3}, 4, {3, 4, 5, 0}, 3, 1}, // match end
            {{0, 1, 2, 3}, 4, {3, 4, 5, 0}, 3, 0},
            {{0, 1, 2, 3}, 4, {2, 4, 5, 0}, 3, 1}, // match len-2
            {{0, 1, 2, 0}, 3, {2, 4, 5, 0}, 3, 0},
            {{0, 1, 2, 0}, 3, {7, 8, 9, 0}, 3, 1}, // no match
        };
        for (const JoinCase& jc : joinCases) {
            unsigned char* ea = makeEntry(jc.a, jc.aLen);
            unsigned char* eb = makeEntry(jc.b, jc.bLen);
            poke<void*>(ea, 0x10, eb);
            alignas(8) unsigned char list[8] = {};
            poke<void*>(list, 0, ea);
            o.ret(join(list, jc.winding));
            unsigned char* head = at<unsigned char*>(list, 0);
            o.retPtr(head);
            if (head) {
                uint32_t len = at<uint32_t>(head, 8);
                o.ret((int32_t)len);
                o.ret(at<int32_t>(head, 0xC)); // stripSize
                o.retPtr(at<void*>(head, 0x10));
                uint16_t* buf = at<uint16_t*>(head, 0);
                if (buf && len < 64)
                    for (uint32_t i = 0; i < len; ++i)
                        o.ret(buf[i]);
            }
        }
        {
            // Empty list: return value is garbage in the
            // original and ignored by callers; only the
            // no-side-effect part is observed.
            alignas(8) unsigned char list[8] = {};
            join(list, 1);
            o.retPtr(at<void*>(list, 0));
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_tristrip_bin");
}
} // namespace wave27_tristrip_bin

// ================= tri-strip generate (2) =========================
namespace wave27_tristrip_generate {
using namespace wave27;
// Tracking allocator fixture (see file header): records
// malloc/free/realloc as (kind, size, offset-from-base);
// interior frees are logged and turned into no-ops.
struct TrackEnt { void* base; size_t size; };
std::vector<TrackEnt> g_track;
std::vector<std::array<int32_t, 3>> g_trackLog;
void* trackMalloc(size_t n) {
    void* p = std::malloc(n);
    g_track.push_back({p, n});
    g_trackLog.push_back({1, (int32_t)n, 0});
    return p;
}
void trackFree(void* p) {
    if (!p) { g_trackLog.push_back({2, 0, -2}); return; }
    for (size_t i = 0; i < g_track.size(); ++i) {
        char* base = static_cast<char*>(g_track[i].base);
        char* q = static_cast<char*>(p);
        if (q == base) {
            g_trackLog.push_back(
                {2, (int32_t)g_track[i].size, 0});
            g_track.erase(g_track.begin() + (int)i);
            std::free(p);
            return;
        }
        if (q > base && q < base + (intptr_t)g_track[i].size) {
            g_trackLog.push_back({2, (int32_t)g_track[i].size,
                                  (int32_t)(q - base)});
            return; // interior free: logged no-op
        }
    }
    g_trackLog.push_back({2, 0, -1});
    std::free(p);
}
void* trackRealloc(void* p, size_t n) {
    int32_t off = -1;
    for (auto& ent : g_track) {
        char* base = static_cast<char*>(ent.base);
        char* q = static_cast<char*>(p);
        if (q >= base && q < base + (intptr_t)ent.size)
            off = (int32_t)(q - base);
    }
    g_trackLog.push_back({3, (int32_t)n, off});
    void* r = std::realloc(p, n);
    for (auto& ent : g_track)
        if (ent.base == p) { ent.base = r; ent.size = n; }
    return r;
}
// RpBuildMesh 0x10 {triangleBufferSize +0, numTriangles
// +4, meshTriangles +8}.
DT_TEST(wave27, w27_tristrip_generate,
        "_ZL20TriStripMeshGenerateP11RpBuildMeshii",
        "_ZL35BuildMeshGenerateExhaustiveTriStripP11RpBuildMeshPvi") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using GenFn = void* (*)(void*, int32_t, int32_t);
        using ExhFn = void* (*)(void*, void*, int32_t);
        auto generate = s.fn<GenFn>(
            "_ZL20TriStripMeshGenerateP11RpBuildMeshii");
        auto exhaustive = s.fn<ExhFn>(
            "_ZL35BuildMeshGenerateExhaustiveTriStripP11RpBuildMeshPvi");
        // Shared-address materials (sort order identical).
        alignas(8) static unsigned char mats[2][0x28];
        alignas(8) static unsigned char texs[2][0x68];
        alignas(8) static unsigned char rasters[2][0x48];
        std::memset(mats, 0, sizeof mats);
        std::memset(texs, 0, sizeof texs);
        std::memset(rasters, 0, sizeof rasters);
        mats[0][0xB] = 0xFF;
        mats[1][0xB] = 0xFF;
        poke<void*>(texs[0], 0, rasters[0]);
        poke<void*>(texs[1], 0, rasters[1]);
        rasters[0][0x2E] = 6;
        rasters[1][0x2E] = 6;
        poke<void*>(mats[0], 0, texs[0]);
        poke<void*>(mats[1], 0, texs[1]);
        const void* matTable[2] = {mats[0], mats[1]};
        const uint16_t triVerts[6][3] = {
            {0, 1, 2}, {2, 1, 3}, {2, 3, 4},
            {4, 3, 5}, {6, 7, 8}, {8, 7, 9},
        };
        const int triMat[6] = {0, 0, 0, 0, 1, 1};
        // Install tracking allocator for the generate calls.
        poke<void*>(s.eng, 0x248, (void*)&trackMalloc);
        poke<void*>(s.eng, 0x250, (void*)&trackFree);
        poke<void*>(s.eng, 0x258, (void*)&trackRealloc);
        for (int variant = 0; variant < 4; ++variant) {
            alignas(8) unsigned char tris[6][0x10] = {};
            for (int i = 0; i < 6; ++i) {
                for (int j = 0; j < 3; ++j)
                    poke<uint16_t>(tris[i], j * 2, triVerts[i][j]);
                poke<void*>(tris[i], 8, mats[triMat[i]]);
            }
            alignas(8) unsigned char buildMesh[0x10] = {};
            poke<uint32_t>(buildMesh, 0, 6);
            poke<uint32_t>(buildMesh, 4, 6);
            poke<void*>(buildMesh, 8, tris);
            g_track.clear();
            g_trackLog.clear();
            void* result = nullptr;
            if (variant == 0)
                result = generate(buildMesh, 0, 1);
            else if (variant == 1)
                result = generate(buildMesh, 1, 0);
            else if (variant == 2)
                result = exhaustive(
                    buildMesh,
                    reinterpret_cast<void*>(
                        static_cast<uintptr_t>(1)),
                    0);
            else
                result = exhaustive(buildMesh, nullptr, 0);
            o.retPtr(result);
            outMeshHeader(o, result, matTable, 2);
            o.ret((int32_t)g_trackLog.size());
            for (auto& ent : g_trackLog) {
                o.ret(ent[0]); o.ret(ent[1]); o.ret(ent[2]);
            }
            // Mesh globals after: nextSerialNum + freelist.
            o.ret(at<int16_t>(s.eng, kOffMesh));
            o.retPtr(at<void*>(s.eng, kOffMesh + 8));
        }
        poke<void*>(s.eng, 0x248, (void*)&std::malloc);
        poke<void*>(s.eng, 0x250, (void*)&std::free);
        poke<void*>(s.eng, 0x258, (void*)&std::realloc);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_tristrip_generate");
}
} // namespace wave27_tristrip_generate

// ================= mesh stream wrappers (6) =======================
namespace wave27_mesh_stream {
using namespace wave27;
// RpGeometry 0xA8 {flags +0x10, numTriangles +0x18,
// numVertices +0x1C, matList +0x28, triangles +0x38,
// preLitLum +0x40, texCoords +0x48, mesh +0x90,
// morphTarget +0xA0}; RpMorphTarget {verts +0x18,
// normals +0x20}; RpWorld {flags +0x10, matList +0x18,
// rootSector +0x28}; RpWorldSector mesh +0xD0.
DT_TEST(wave27, w27_mesh_stream,
        "_ZL16readGeometryMeshP8RwStreamiPvii",
        "_ZL17writeGeometryMeshP8RwStreamiPKvii",
        "_ZL16sizeGeometryMeshPKvii",
        "_ZL14readSectorMeshP8RwStreamiPvii",
        "_ZL15writeSectorMeshP8RwStreamiPKvii",
        "_ZL14sizeSectorMeshPKvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using ReadFn = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteFn = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
        auto readGeomMesh = s.fn<ReadFn>(
            "_ZL16readGeometryMeshP8RwStreamiPvii");
        auto writeGeomMesh = s.fn<WriteFn>(
            "_ZL17writeGeometryMeshP8RwStreamiPKvii");
        auto sizeGeomMesh = s.fn<SizeFn>(
            "_ZL16sizeGeometryMeshPKvii");
        auto readSectorMesh = s.fn<ReadFn>(
            "_ZL14readSectorMeshP8RwStreamiPvii");
        auto writeSectorMesh = s.fn<WriteFn>(
            "_ZL15writeSectorMeshP8RwStreamiPKvii");
        auto sizeSectorMesh = s.fn<SizeFn>(
            "_ZL14sizeSectorMeshPKvii");
        auto geomCreate =
            s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
                "_Z16RpGeometryCreateiij");
        auto geomUnlock =
            s.fn<void* (*)(void*)>("_Z16RpGeometryUnlockP10RpGeometry");
        auto matCreate =
            s.fn<void* (*)()>("_Z16RpMaterialCreatev");
        auto appendMat =
            s.fn<int32_t (*)(void*, void*)>(
                "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
        auto worldCreate =
            s.fn<void* (*)(void*)>("_Z13RpWorldCreateP6RwBBox");

        // Geometry with a real unlocked mesh.
        void* mat = matCreate();
        o.retPtr(mat);
        void* geom = geomCreate(4, 2, 0x1C);
        o.retPtr(geom);
        if (geom && mat) {
            o.ret(appendMat(static_cast<char*>(geom) + 0x28, mat));
            unsigned char* tris = at<unsigned char*>(geom, 0x38);
            const uint16_t triVerts[2][3] = {{0, 1, 2}, {2, 1, 3}};
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < 3; ++j)
                    poke<uint16_t>(tris + i * 8, j * 2,
                                   triVerts[i][j]);
                poke<int16_t>(tris + i * 8, 6, 0);
            }
            unsigned char* morph = at<unsigned char*>(geom, 0xA0);
            float* verts = at<float*>(morph, 0x18);
            const float vertData[12] = {0, 0, 0, 1, 0, 0,
                                        0, 1, 0, 1, 1, 0};
            if (verts) std::memcpy(verts, vertData, sizeof vertData);
            o.retPtr(geomUnlock(geom));
            const void* matTable[1] = {mat};
            outMeshHeader(o, at<void*>(geom, 0x90), matTable, 1);
            o.ret(sizeGeomMesh(geom, 0, 0));
            void* ws = memStreamWrite(s);
            o.ret(writeGeomMesh(ws, 0, geom, 0, 0) == ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
            // Read back into a second geometry.
            void* mat2 = matCreate();
            void* geom2 = geomCreate(4, 2, 0x1C);
            o.retPtr(geom2);
            if (geom2 && mat2) {
                appendMat(static_cast<char*>(geom2) + 0x28, mat2);
                void* rs = memStreamRead(s, bytes.data(),
                                         (uint32_t)bytes.size());
                o.ret(readGeomMesh(rs, (int32_t)bytes.size(),
                                   geom2, 0, 0) == rs);
                o.ret((int32_t)streamPos(rs));
                closeStreamBytes(s, rs);
                const void* matTable2[1] = {mat2};
                outMeshHeader(o, at<void*>(geom2, 0x90), matTable2,
                              1);
                // Truncated read: null + mesh cleared.
                void* rs2 = memStreamRead(s, bytes.data(), 4);
                o.retPtr(readGeomMesh(rs2, 4, geom2, 0, 0));
                o.retPtr(at<void*>(geom2, 0x90));
                closeStreamBytes(s, rs2);
            }
        }
        // Sector mesh inside a registered world.
        struct BBox { V3 sup, inf; };
        BBox bbox{{10, 10, 10}, {-10, -10, -10}};
        void* world = worldCreate(&bbox);
        o.retPtr(world);
        if (world) {
            void* wmat = matCreate();
            appendMat(static_cast<char*>(world) + 0x18, wmat);
            unsigned char* sector = at<unsigned char*>(world, 0x28);
            o.retPtr(sector);
            o.ret(sector ? at<int32_t>(sector, 0) : 0);
            // Fabricated mesh header for the sector.
            alignas(8) unsigned char hdr[0x18 + 0x20] = {};
            uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
            poke<int32_t>(hdr, 0, 1);
            poke<uint16_t>(hdr, 4, 1);
            poke<uint16_t>(hdr, 6, 77);
            poke<int32_t>(hdr, 8, 6);
            poke<uint16_t*>(hdr, 0x18, indices);
            poke<uint32_t>(hdr, 0x18 + 8, 6);
            poke<void*>(hdr, 0x18 + 0x10, wmat);
            if (sector) poke<void*>(sector, 0xD0, hdr);
            const void* wmatTable[1] = {wmat};
            o.ret(sizeSectorMesh(sector, 0, 0));
            void* ws = memStreamWrite(s);
            o.ret(writeSectorMesh(ws, 0, sector, 0, 0) == ws);
            std::vector<uint8_t> bytes = closeStreamBytes(s, ws);
            o.ret((int32_t)bytes.size());
            o.bytes.insert(o.bytes.end(), bytes.begin(),
                           bytes.end());
            // Read into a second world's root sector.
            void* world2 = worldCreate(&bbox);
            o.retPtr(world2);
            if (world2) {
                void* wmat2 = matCreate();
                appendMat(static_cast<char*>(world2) + 0x18, wmat2);
                unsigned char* sector2 =
                    at<unsigned char*>(world2, 0x28);
                void* rs = memStreamRead(s, bytes.data(),
                                         (uint32_t)bytes.size());
                o.ret(readSectorMesh(rs, (int32_t)bytes.size(),
                                     sector2, 0, 0) == rs);
                o.ret((int32_t)streamPos(rs));
                closeStreamBytes(s, rs);
                const void* wmatTable2[1] = {wmat2};
                outMeshHeader(o,
                              sector2 ? at<void*>(sector2, 0xD0)
                                      : nullptr,
                              wmatTable2, 1);
                void* rs2 = memStreamRead(s, bytes.data(), 4);
                o.retPtr(readSectorMesh(rs2, 4, sector2, 0, 0));
                o.retPtr(sector2 ? at<void*>(sector2, 0xD0)
                                 : nullptr);
                closeStreamBytes(s, rs2);
            }
            (void)wmatTable;
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_mesh_stream");
}
} // namespace wave27_mesh_stream

// ================= native stream wrappers (6) =====================
namespace wave27_native_stream {
using namespace wave27;
// Skin attach prerequisite so the geometry skin slot reads
// as null instead of the object word (wave24 pattern).
DT_TEST(wave27, w27_native_stream,
        "_ZL18readGeometryNativeP8RwStreamiPvii",
        "_ZL19writeGeometryNativeP8RwStreamiPKvii",
        "_ZL18sizeGeometryNativePKvii",
        "_ZL21readWorldSectorNativeP8RwStreamiPvii",
        "_ZL22writeWorldSectorNativeP8RwStreamiPKvii",
        "_ZL21sizeWorldSectorNativePKvii") {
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
        using ReadFn = void* (*)(void*, int32_t, void*, int32_t,
                                 int32_t);
        using WriteFn = void* (*)(void*, int32_t, const void*,
                                  int32_t, int32_t);
        using SizeFn = int32_t (*)(const void*, int32_t, int32_t);
        auto readGeomNative = s.fn<ReadFn>(
            "_ZL18readGeometryNativeP8RwStreamiPvii");
        auto writeGeomNative = s.fn<WriteFn>(
            "_ZL19writeGeometryNativeP8RwStreamiPKvii");
        auto sizeGeomNative = s.fn<SizeFn>(
            "_ZL18sizeGeometryNativePKvii");
        auto readSectorNative = s.fn<ReadFn>(
            "_ZL21readWorldSectorNativeP8RwStreamiPvii");
        auto writeSectorNative = s.fn<WriteFn>(
            "_ZL22writeWorldSectorNativeP8RwStreamiPKvii");
        auto sizeSectorNative = s.fn<SizeFn>(
            "_ZL21sizeWorldSectorNativePKvii");
        auto geomCreate =
            s.fn<void* (*)(int32_t, int32_t, uint32_t)>(
                "_Z16RpGeometryCreateiij");
        auto worldCreate =
            s.fn<void* (*)(void*)>("_Z13RpWorldCreateP6RwBBox");

        // Native geometry: position + texcoord + normal +
        // prelit streams.
        float verts[12] = {0, 0, 0, 1.5f, 0, 0,
                           0, 2.5f, 0, 1.5f, 2.5f, 1};
        float normals[12] = {0, 0, 1, 0.5f, 0.5f, 0.7071f,
                             -1, 0, 0, 0.25f, -0.5f, 0.75f};
        float uvs[8] = {0, 0, 0.5f, 0.25f, 1, 1, 0.125f, 0.875f};
        uint8_t prelit[16] = {255, 0, 0, 255, 0, 255, 0, 255,
                              0, 0, 255, 128, 10, 20, 30, 40};
        auto makeNativeGeom = [&](uint32_t format) -> void* {
            void* geom = geomCreate(4, 2, format);
            if (!geom) return nullptr;
            unsigned char* morph = at<unsigned char*>(geom, 0xA0);
            if (morph) {
                poke<float*>(morph, 0x18, verts);
                poke<float*>(morph, 0x20, normals);
            }
            poke<uint8_t*>(geom, 0x40, prelit);
            poke<float*>(geom, 0x48, uvs);
            return geom;
        };
        void* geom = makeNativeGeom(0x1000000u | 0x1C);
        o.retPtr(geom);
        std::vector<uint8_t> nativeBytes;
        if (geom) {
            o.ret(at<int32_t>(geom, 0x10)); // flags
            o.ret(at<int32_t>(geom, 0x24)); // numTexCoordSets
            o.ret(sizeGeomNative(geom, 0, 0));
            void* ws = memStreamWrite(s);
            o.ret(writeGeomNative(ws, 0, geom, 0, 0) == ws);
            nativeBytes = closeStreamBytes(s, ws);
            o.ret((int32_t)nativeBytes.size());
            o.bytes.insert(o.bytes.end(), nativeBytes.begin(),
                           nativeBytes.end());
            // Precise-UV variant (u beyond the packed limit).
            float savedU = uvs[2];
            uvs[2] = 100.0f;
            o.ret(sizeGeomNative(geom, 0, 0));
            void* ws2 = memStreamWrite(s);
            o.ret(writeGeomNative(ws2, 0, geom, 0, 0) == ws2);
            outStream(o, s, ws2);
            uvs[2] = savedU;
        }
        // Read back into a 2-texcoord-set native geometry
        // (downgrade path).
        void* geom2 = makeNativeGeom(0x1000000u | 0x80 | 0x18);
        o.retPtr(geom2);
        if (geom2 && !nativeBytes.empty()) {
            o.ret(at<int32_t>(geom2, 0x10));
            o.ret(at<int32_t>(geom2, 0x24));
            void* rs = memStreamRead(s, nativeBytes.data(),
                                     (uint32_t)nativeBytes.size());
            o.ret(readGeomNative(rs, (int32_t)nativeBytes.size(),
                                 geom2, 0, 0) == rs);
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
            o.ret(at<int32_t>(geom2, 0x10));
            o.ret(at<int32_t>(geom2, 0x24));
            o.retPtr(at<void*>(geom2, 0x88)); // vertexBuffer
        }
        // Non-native geometry: size 0, write/read untouched.
        void* geom3 = makeNativeGeom(0x1C);
        o.retPtr(geom3);
        if (geom3) {
            o.ret(sizeGeomNative(geom3, 0, 0));
            void* ws = memStreamWrite(s);
            o.ret(writeGeomNative(ws, 0, geom3, 0, 0) == ws);
            outStream(o, s, ws);
            void* rs = memStreamRead(s, nativeBytes.data(),
                                     (uint32_t)nativeBytes.size());
            o.ret(readGeomNative(rs, (int32_t)nativeBytes.size(),
                                 geom3, 0, 0) == rs);
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
        }
        // World-sector native: lookup + no-op bodies, with a
        // sector inside a registered world and a fabricated
        // sector outside any world.
        struct BBox { V3 sup, inf; };
        BBox bbox{{10, 10, 10}, {-10, -10, -10}};
        void* world = worldCreate(&bbox);
        o.retPtr(world);
        alignas(8) unsigned char fakeSector[0x100] = {};
        poke<int32_t>(fakeSector, 0, -1);
        void* sectors[2] = {nullptr, fakeSector};
        if (world)
            sectors[0] = at<void*>(world, 0x28);
        for (void* sector : sectors) {
            o.retPtr(sector);
            if (!sector) continue;
            o.ret(sizeSectorNative(sector, 0, 0));
            void* ws = memStreamWrite(s);
            o.ret(writeSectorNative(ws, 0, sector, 0, 0) == ws);
            outStream(o, s, ws);
            void* rs = memStreamRead(s, nativeBytes.data(),
                                     (uint32_t)nativeBytes.size());
            o.ret(readSectorNative(rs,
                                   (int32_t)nativeBytes.size(),
                                   sector, 0, 0) == rs);
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_native_stream");
}
} // namespace wave27_native_stream

// ================= batextur (7) ===================================
namespace wave27_batextur {
using namespace wave27;
// RwImage {flags +0, width +4, height +8, depth +0xC,
// stride +0x10, cpPixels +0x18, palette +0x20}; RwTexture
// {raster +0, dict +8, name +0x20, mask +0x40,
// filterAddressing +0x60, refCount +0x64}; RwRaster
// {width +0x18, height +0x1C, depth +0x20, stride +0x24,
// cType +0x2C, cFormat +0x2E}.
// Device stdFunc stubs with normalised log args:
// findRasterFormat eng+0xC8, raster lock eng+0xF8,
// getNumLevels eng+0x160.
int32_t g_findFormat = 0;
int32_t g_numLevels = 1;
int32_t findRasterFormatStub(void* a, void* b, void* c, void*) {
    g_log.push_back({62, (intptr_t)c, g_findFormat, 0, 0});
    unsigned char* raster = static_cast<unsigned char*>(a);
    unsigned char* image = static_cast<unsigned char*>(b);
    poke<int32_t>(raster, 0x18, at<int32_t>(image, 4));
    poke<int32_t>(raster, 0x1C, at<int32_t>(image, 8));
    poke<int32_t>(raster, 0x20, at<int32_t>(image, 0xC));
    raster[0x2C] = 4;
    raster[0x2E] = (uint8_t)g_findFormat;
    return 1;
}
int32_t rasterLockStub(void* a, void*, void* c, void*) {
    static uint8_t pixels[65536] = {};
    int32_t mode = (int32_t)(intptr_t)c;
    g_log.push_back({60, mode >> 8, mode & 0xFF, 0, 0});
    if (a) *static_cast<void**>(a) = pixels;
    return 1;
}
int32_t numLevelsStub(void* a, void*, void*, void*) {
    g_log.push_back({61, g_numLevels, 0, 0, 0});
    if (a) *static_cast<int32_t*>(a) = g_numLevels;
    return 1;
}
// Fake image format fixture.
void* (*g_imgCreate)(int32_t, int32_t, int32_t) = nullptr;
void* (*g_imgAlloc)(void*) = nullptr;
int32_t g_fakeW = 8, g_fakeH = 8, g_fakeDepth = 32;
std::string g_formatLog;
void fillImagePattern(void* img) {
    int32_t w = at<int32_t>(img, 4);
    int32_t h = at<int32_t>(img, 8);
    int32_t depth = at<int32_t>(img, 0xC);
    int32_t stride = at<int32_t>(img, 0x10);
    uint8_t* px = at<uint8_t*>(img, 0x18);
    if (!px) return;
    std::memset(px, 0, (size_t)stride * h);
    if (depth == 32) {
        for (int32_t y = 0; y < h; ++y)
            for (int32_t x = 0; x < w; ++x) {
                uint8_t* p = px + y * stride + x * 4;
                p[0] = (uint8_t)((x * 32) & 0xFF);
                p[1] = (uint8_t)((y * 32) & 0xFF);
                p[2] = (uint8_t)(((x + y) * 16) & 0xFF);
                p[3] = 255;
            }
    } else {
        for (int32_t y = 0; y < h; ++y)
            for (int32_t x = 0; x < w; ++x)
                px[y * stride + x] = (uint8_t)((x + y * w) & 0xF);
        uint8_t* pal = at<uint8_t*>(img, 0x20);
        if (pal) {
            int entries = depth == 8 ? 256 : 16;
            std::memset(pal, 0, entries * 4);
            for (int i = 0; i < entries; ++i) {
                pal[i * 4] = (uint8_t)i;
                pal[i * 4 + 1] = (uint8_t)(255 - i);
                pal[i * 4 + 2] = (uint8_t)(i * 2);
                pal[i * 4 + 3] = 255;
            }
        }
    }
}
void* fakeReadCB(const char* name) {
    g_formatLog += "R:";
    g_formatLog += name;
    g_formatLog += ";";
    void* img = g_imgCreate(g_fakeW, g_fakeH, g_fakeDepth);
    if (img && g_imgAlloc(img)) fillImagePattern(img);
    return img;
}
void* fakeWriteCB(void* img, const char* name) {
    g_formatLog += "W:";
    g_formatLog += name;
    g_formatLog += ";";
    return img;
}
void outImage(Out& o, void* img) {
    o.retPtr(img);
    if (!img) return;
    o.ret(at<int32_t>(img, 4));
    o.ret(at<int32_t>(img, 8));
    o.ret(at<int32_t>(img, 0xC));
    o.ret(at<int32_t>(img, 0x10));
    uint8_t* px = at<uint8_t*>(img, 0x18);
    int32_t stride = at<int32_t>(img, 0x10);
    int32_t h = at<int32_t>(img, 8);
    o.retPtr(px);
    if (px && stride > 0 && h > 0 && stride * h < 65536)
        o.mem(px, (size_t)stride * h);
    uint8_t* pal = at<uint8_t*>(img, 0x20);
    int32_t depth = at<int32_t>(img, 0xC);
    o.retPtr(pal);
    if (pal && depth == 8) o.mem(pal, 1024);
    else if (pal && depth == 4) o.mem(pal, 64);
}
void outTexture(Out& o, void* tex) {
    o.retPtr(tex);
    if (!tex) return;
    const char* name = static_cast<const char*>(tex) + 0x20;
    const char* mask = static_cast<const char*>(tex) + 0x40;
    o.ret((int32_t)std::strlen(name));
    o.mem(name, std::strlen(name));
    o.ret((int32_t)std::strlen(mask));
    o.mem(mask, std::strlen(mask));
    o.ret(at<int32_t>(tex, 0x60));
    o.ret(at<int32_t>(tex, 0x64));
    unsigned char* raster = at<unsigned char*>(tex, 0);
    o.retPtr(raster);
    if (raster) {
        o.ret(at<int32_t>(raster, 0x18));
        o.ret(at<int32_t>(raster, 0x1C));
        o.ret(at<int32_t>(raster, 0x20));
        o.ret(at<int32_t>(raster, 0x24));
        o.ret(raster[0x2C]);
        o.ret(raster[0x2E]);
        o.ret(at<int32_t>(raster, 0x30));
        o.ret(at<int32_t>(raster, 0x34));
    }
}
DT_TEST(wave27, w27_batextur,
        "_ZL18TextureDefaultFindPKc",
        "_ZL18TextureDefaultReadPKcS0_",
        "_ZL32TextureRasterDefaultBuildMipmapsP8RwRasterP7RwImage",
        "_ZL24TextureDefaultMipmapNamePcS_hi",
        "_ZL23TextureImageReadAndSizePKcS0_iPiS1_S1_S1_",
        "_ZL16PalettizeMipmapsP6RwRGBAP7RwImagePS2_ii",
        "_ZL14PalettizeImagePP7RwImagei") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_formatLog.clear();
        g_findFormat = 0;
        g_numLevels = 1;
        setupWorld(s, nullptr, nullptr);
        poke<void*>(s.eng, 0xC8, (void*)&findRasterFormatStub);
        poke<void*>(s.eng, 0xF8, (void*)&rasterLockStub);
        poke<void*>(s.eng, 0x160, (void*)&numLevelsStub);
        using FindFn = void* (*)(const char*);
        using ReadFn = void* (*)(const char*, const char*);
        using BuildFn = void* (*)(void*, void*);
        using MipNameFn = int32_t (*)(char*, char*, uint8_t,
                                      int32_t);
        using ReadSizeFn = void* (*)(const char*, const char*,
                                     int32_t, int32_t*, int32_t*,
                                     int32_t*, int32_t*);
        using PalMipFn = int32_t (*)(void*, void*, void**,
                                     int32_t, int32_t);
        using PalImgFn = void (*)(void**, int32_t);
        auto texFind = s.fn<FindFn>("_ZL18TextureDefaultFindPKc");
        auto texRead = s.fn<ReadFn>("_ZL18TextureDefaultReadPKcS0_");
        auto buildMipmaps = s.fn<BuildFn>(
            "_ZL32TextureRasterDefaultBuildMipmapsP8RwRasterP7RwImage");
        auto mipmapName = s.fn<MipNameFn>(
            "_ZL24TextureDefaultMipmapNamePcS_hi");
        auto readAndSize = s.fn<ReadSizeFn>(
            "_ZL23TextureImageReadAndSizePKcS0_iPiS1_S1_S1_");
        auto palettizeMipmaps = s.fn<PalMipFn>(
            "_ZL16PalettizeMipmapsP6RwRGBAP7RwImagePS2_ii");
        auto palettizeImage = s.fn<PalImgFn>(
            "_ZL14PalettizeImagePP7RwImagei");
        auto imgCreate =
            s.fn<void* (*)(int32_t, int32_t, int32_t)>(
                "_Z13RwImageCreateiii");
        auto imgAlloc = s.fn<void* (*)(void*)>(
            "_Z21RwImageAllocatePixelsP7RwImage");
        auto imgDestroy =
            s.fn<int32_t (*)(void*)>("_Z14RwImageDestroyP7RwImage");
        g_imgCreate = imgCreate;
        g_imgAlloc = imgAlloc;
        auto makeImage = [&](int32_t w, int32_t h, int32_t depth) {
            void* img = imgCreate(w, h, depth);
            if (img && imgAlloc(img)) fillImagePattern(img);
            return img;
        };
        // Register fake format (prerequisite).
        o.ret(s.fn<int32_t (*)(const char*,
                               void* (*)(const char*),
                               void* (*)(void*, const char*))>(
            "_Z26RwImageRegisterImageFormatPKcPFP7RwImageS0_EPFS2_S2_S0_E")(
            "w27fake", &fakeReadCB, &fakeWriteCB));
        // MipmapName levels.
        for (int level : {0, 1, 9, 15, 16, 255}) {
            char name[64] = "brick";
            char mask[64] = "mask";
            o.ret(mipmapName(name, mask, (uint8_t)level, 4));
            o.ret((int32_t)std::strlen(name));
            o.mem(name, std::strlen(name));
            o.ret((int32_t)std::strlen(mask));
            o.mem(mask, std::strlen(mask));
        }
        {
            char name[64] = "brick";
            char mask[64] = "";
            o.ret(mipmapName(name, mask, 2, 4));
            o.mem(name, std::strlen(name));
            o.ret((int32_t)std::strlen(mask));
            o.ret(mipmapName(name, nullptr, 3, 4));
            o.mem(name, std::strlen(name));
        }
        // TextureDefaultFind via dictionary.
        auto rasterCreate =
            s.fn<void* (*)(int32_t, int32_t, int32_t, int32_t)>(
                "_Z14RwRasterCreateiiii");
        auto texCreate =
            s.fn<void* (*)(void*)>("_Z15RwTextureCreateP8RwRaster");
        auto texSetName = s.fn<void* (*)(void*, const char*)>(
            "_Z16RwTextureSetNameP9RwTexturePKc");
        auto texSetMask = s.fn<void* (*)(void*, const char*)>(
            "_Z20RwTextureSetMaskNameP9RwTexturePKc");
        void* dict = s.fn<void* (*)()>(
            "_Z21RwTexDictionaryCreatev")();
        o.retPtr(dict);
        void* texA = texCreate(rasterCreate(4, 4, 32, 4));
        void* texB = texCreate(rasterCreate(4, 4, 32, 5));
        texSetName(texA, "AlphaTex");
        texSetMask(texA, "alpha_mask");
        texSetName(texB, "BetaTex");
        auto addTex = s.fn<void* (*)(void*, void*)>(
            "_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture");
        addTex(dict, texA);
        addTex(dict, texB);
        auto setCurrent = s.fn<void* (*)(void*)>(
            "_Z25RwTexDictionarySetCurrentP15RwTexDictionary");
        setCurrent(dict);
        o.ret(texFind("alphatex") == texA);
        o.ret(texFind("BETATEX") == texB);
        o.retPtr(texFind("gamma"));
        setCurrent(nullptr);
        o.ret(texFind("AlphaTex") == texA);
        o.retPtr(texFind("gamma"));
        setCurrent(dict);
        // PalettizeImage depth 8 and 4.
        for (int depth : {8, 4}) {
            void* img = makeImage(8, 4, 32);
            palettizeImage(&img, depth);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        // PalettizeMipmaps shared-palette path.
        {
            void* imgs[2] = {makeImage(4, 4, 8),
                             makeImage(2, 2, 8)};
            void* before[2] = {imgs[0], imgs[1]};
            alignas(4) uint8_t palette[1024] = {};
            o.ret(palettizeMipmaps(palette, imgs[0], imgs, 2, 8));
            o.mem(palette, 1024);
            o.ret(imgs[0] == before[0]);
            o.ret(imgs[1] == before[1]);
            outImage(o, imgs[0]);
            outImage(o, imgs[1]);
            imgDestroy(imgs[0]);
            imgDestroy(imgs[1]);
        }
        // PalettizeMipmaps quantize path.
        {
            void* imgs[2] = {makeImage(8, 8, 32),
                             makeImage(4, 4, 32)};
            void* base = imgs[0];
            alignas(4) uint8_t palette[1024] = {};
            o.ret(palettizeMipmaps(palette, base, imgs, 2, 8));
            o.mem(palette, 1024);
            o.ret(imgs[0] == base);
            outImage(o, imgs[0]);
            outImage(o, imgs[1]);
            outImage(o, base); // base not destroyed
            imgDestroy(imgs[0]);
            imgDestroy(imgs[1]);
            imgDestroy(base);
        }
        // TextureImageReadAndSize variants.
        g_fakeW = 8; g_fakeH = 8; g_fakeDepth = 32;
        g_findFormat = 0;
        {
            int32_t w = 0, h = 0, depth = 0, flags = 0;
            void* img = readAndSize("existtex", "", 4, &w, &h,
                                    &depth, &flags);
            o.ret(w); o.ret(h); o.ret(depth); o.ret(flags);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        {
            int32_t w = 8, h = 8, depth = 32, flags = 4;
            void* img = readAndSize("existtex", "existmask", 4,
                                    &w, &h, &depth, &flags);
            o.ret(w); o.ret(h); o.ret(depth); o.ret(flags);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        {
            int32_t w = 4, h = 4, depth = 32, flags = 4;
            void* img = readAndSize("existtex", "", 4, &w, &h,
                                    &depth, &flags);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        g_fakeDepth = 8;
        {
            int32_t w = 4, h = 4, depth = 8, flags = 4;
            void* img = readAndSize("existtex", "", 4, &w, &h,
                                    &depth, &flags);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        g_fakeDepth = 32;
        {
            int32_t w = 0, h = 0, depth = 0, flags = 0;
            o.retPtr(readAndSize("nope", "", 4, &w, &h, &depth,
                                 &flags));
            o.ret(w); o.ret(h);
        }
        // TextureRasterDefaultBuildMipmaps variants.
        struct BuildCase { int32_t flags; int32_t imgDepth;
                           int32_t levels; };
        for (BuildCase bc : {BuildCase{4 | (0x90 << 8), 32, 3},
                             BuildCase{4 | (0xB0 << 8), 32, 2},
                             BuildCase{4 | (0x90 << 8), 8, 2},
                             BuildCase{4 | (0x90 << 8), 32, 1}}) {
            g_numLevels = bc.levels;
            void* raster = rasterCreate(8, 8, 32, bc.flags);
            void* img = makeImage(8, 8, bc.imgDepth);
            o.ret(buildMipmaps(raster, img) == raster);
            if (raster)
                o.ret(static_cast<unsigned char*>(raster)[0x2E]);
            outImage(o, img);
            if (img) imgDestroy(img);
        }
        g_numLevels = 1;
        // TextureDefaultRead variants.
        auto setMipmapping = s.fn<int32_t (*)(int32_t)>(
            "_Z22RwTextureSetMipmappingi");
        auto setAutoMipmapping = s.fn<int32_t (*)(int32_t)>(
            "_Z26RwTextureSetAutoMipmappingi");
        g_fakeW = 8; g_fakeH = 8; g_fakeDepth = 32;
        g_findFormat = 0;
        setMipmapping(0);
        setAutoMipmapping(0);
        outTexture(o, texRead("existtex", "existmask"));
        g_findFormat = 0x20; // palette format
        outTexture(o, texRead("existtex", ""));
        g_findFormat = 0x80; // mipmap format
        g_numLevels = 2;
        setMipmapping(1);
        setAutoMipmapping(1);
        outTexture(o, texRead("existtex", "existmask"));
        g_findFormat = 0; // mipmapping on, no mipmap flag
        outTexture(o, texRead("existtex", ""));
        setMipmapping(0);
        setAutoMipmapping(0);
        g_numLevels = 1;
        o.retPtr(texRead("nope", ""));
        // Fake-format read log.
        o.ret((int32_t)g_formatLog.size());
        o.mem(g_formatLog.data(), g_formatLog.size());
        // Only normalised stub log entries are compared.
        for (auto& ent : g_log)
            if (ent.id >= 60) o.log.push_back(ent);
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_batextur", 3);
}
} // namespace wave27_batextur

// ================= babinwor (5) ===================================
namespace wave27_babinwor {
using namespace wave27;
// RpWorld {flags +0x10, matList +0x18, rootSector +0x28,
// numTexCoordSets +0x30}; RpPlaneSector 0x20 {type +0,
// value +4, left +8, right +0x10, leftValue +0x18,
// rightValue +0x1C}; RpWorldSector {type +0, polygons +8,
// vertices +0x10, normals +0x18, texCoords +0x20,
// preLitLum +0x60, tightBoundingBox +0xB8 (sup,inf),
// mesh +0xD0, pipeline +0xD8, matListWindowBase +0xE0,
// numVertices +0xE2, numPolygons +0xE4}.
DT_TEST(wave27, w27_babinwor,
        "_ZL24PlaneSectorStreamGetSizePK13RpPlaneSectorPK7RpWorldj",
        "_ZL22WorldSectorStreamWritePK13RpWorldSectorP8RwStreamPK7RpWorldj",
        "_ZL22PlaneSectorStreamWritePK13RpPlaneSectorP8RwStreamPK7RpWorldj",
        "_ZL21WorldSectorStreamReadP8RwStreamPPhP7RpWorldj",
        "_ZL21PlaneSectorStreamReadP8RwStreamPPhP7RpWorldj") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using GetSizeFn = int32_t (*)(const void*, const void*,
                                      uint32_t);
        using WriteFn = const void* (*)(const void*, void*,
                                        const void*, uint32_t);
        using ReadFn = void* (*)(void*, uint8_t**, void*,
                                 uint32_t);
        auto planeGetSize = s.fn<GetSizeFn>(
            "_ZL24PlaneSectorStreamGetSizePK13RpPlaneSectorPK7RpWorldj");
        auto sectorWrite = s.fn<WriteFn>(
            "_ZL22WorldSectorStreamWritePK13RpWorldSectorP8RwStreamPK7RpWorldj");
        auto planeWrite = s.fn<WriteFn>(
            "_ZL22PlaneSectorStreamWritePK13RpPlaneSectorP8RwStreamPK7RpWorldj");
        auto sectorRead = s.fn<ReadFn>(
            "_ZL21WorldSectorStreamReadP8RwStreamPPhP7RpWorldj");
        auto planeRead = s.fn<ReadFn>(
            "_ZL21PlaneSectorStreamReadP8RwStreamPPhP7RpWorldj");
        auto matCreate =
            s.fn<void* (*)()>("_Z16RpMaterialCreatev");
        void* mat = matCreate();
        const void* matTable[1] = {mat};

        // Fabricated world + plane with two world sectors.
        alignas(8) unsigned char world[0x200] = {};
        poke<int32_t>(world, 0x10, 0x18); // normals+prelit
        poke<int32_t>(world, 0x30, 1);    // numTexCoordSets
        void* matArray[1] = {mat};
        poke<void**>(world, 0x18, matArray);
        poke<int32_t>(world, 0x28 - 8, 1); // matList numMaterials
        poke<int32_t>(world, 0x28 - 4, 1); // matList space
        struct SectorFix {
            alignas(8) unsigned char sector[0x200] = {};
            float verts[12] = {};
            uint8_t normals[16] = {};
            uint8_t prelit[16] = {};
            float uvs[8] = {};
            uint16_t polys[8] = {};
            alignas(8) unsigned char hdr[0x18 + 0x20] = {};
            uint16_t indices[6] = {0, 1, 2, 2, 1, 3};
        };
        SectorFix left, right;
        auto initSector = [&](SectorFix& f, float base,
                              uint16_t windowBase) {
            for (int i = 0; i < 12; ++i)
                f.verts[i] = base + i * 0.5f;
            for (int i = 0; i < 16; ++i) {
                f.normals[i] = (uint8_t)(base + i);
                f.prelit[i] = (uint8_t)(200 - i);
            }
            for (int i = 0; i < 8; ++i) f.uvs[i] = i * 0.25f;
            const uint16_t polyData[8] = {0, 1, 2, 0, 2, 1, 3, 0};
            std::memcpy(f.polys, polyData, sizeof polyData);
            poke<int32_t>(f.sector, 0, -1);
            poke<uint16_t*>(f.sector, 8, f.polys);
            poke<float*>(f.sector, 0x10, f.verts);
            poke<uint8_t*>(f.sector, 0x18, f.normals);
            poke<float*>(f.sector, 0x20, f.uvs);
            poke<uint8_t*>(f.sector, 0x60, f.prelit);
            // tightBoundingBox sup then inf.
            poke<V3>(f.sector, 0xB8, {base + 10, 10, 10});
            poke<V3>(f.sector, 0xC4, {base - 10, -10, -10});
            poke<int32_t>(f.hdr, 0, 1);
            poke<uint16_t>(f.hdr, 4, 1);
            poke<uint16_t>(f.hdr, 6, 55);
            poke<int32_t>(f.hdr, 8, 6);
            poke<uint16_t*>(f.hdr, 0x18, f.indices);
            poke<uint32_t>(f.hdr, 0x18 + 8, 6);
            poke<void*>(f.hdr, 0x18 + 0x10, mat);
            poke<void*>(f.sector, 0xD0, f.hdr);
            poke<uint16_t>(f.sector, 0xE0, windowBase);
            poke<uint16_t>(f.sector, 0xE2, 4); // numVertices
            poke<uint16_t>(f.sector, 0xE4, 2); // numPolygons
        };
        initSector(left, 0, 0);
        initSector(right, 100, 3);
        alignas(8) unsigned char plane[0x20] = {};
        poke<int32_t>(plane, 0, 0); // type: x plane
        poke<float>(plane, 4, 1.5f);
        poke<void*>(plane, 8, left.sector);
        poke<void*>(plane, 0x10, right.sector);
        poke<float>(plane, 0x18, -2.5f);
        poke<float>(plane, 0x1C, 3.5f);
        poke<void*>(world, 0x28, plane);

        o.ret(planeGetSize(plane, world, 0x18));
        o.ret(planeGetSize(plane, world, 0));
        poke<int32_t>(world, 0x10, 0x18 | 0x1000000);
        o.ret(planeGetSize(plane, world, 0x18));
        poke<int32_t>(world, 0x10, 0x18);

        void* ws = memStreamWrite(s);
        o.ret(planeWrite(plane, ws, world, 0x18) == plane);
        std::vector<uint8_t> planeBytes =
            closeStreamBytes(s, ws);
        o.ret((int32_t)planeBytes.size());
        o.bytes.insert(o.bytes.end(), planeBytes.begin(),
                       planeBytes.end());
        void* ws2 = memStreamWrite(s);
        o.ret(sectorWrite(left.sector, ws2, world, 0x18) ==
              left.sector);
        std::vector<uint8_t> sectorBytes =
            closeStreamBytes(s, ws2);
        o.ret((int32_t)sectorBytes.size());
        o.bytes.insert(o.bytes.end(), sectorBytes.begin(),
                       sectorBytes.end());
        // Native-world write: chunk info only.
        poke<int32_t>(world, 0x10, 0x18 | 0x1000000);
        void* ws3 = memStreamWrite(s);
        o.ret(planeWrite(plane, ws3, world, 0x18) == plane);
        outStream(o, s, ws3);
        poke<int32_t>(world, 0x10, 0x18);

        auto outSector = [&](unsigned char* sector) {
            o.retPtr(sector);
            if (!sector) return;
            o.ret(at<int32_t>(sector, 0));
            o.ret(at<uint16_t>(sector, 0xE0));
            o.ret(at<uint16_t>(sector, 0xE2));
            o.ret(at<uint16_t>(sector, 0xE4));
            V3 sup = at<V3>(sector, 0xB8);
            V3 inf = at<V3>(sector, 0xC4);
            o.val(sup.x); o.val(sup.y); o.val(sup.z);
            o.val(inf.x); o.val(inf.y); o.val(inf.z);
            uint16_t numV = at<uint16_t>(sector, 0xE2);
            uint16_t numP = at<uint16_t>(sector, 0xE4);
            float* verts = at<float*>(sector, 0x10);
            o.retPtr(verts);
            if (verts && numV < 64)
                o.mem(verts, numV * 12);
            uint8_t* normals = at<uint8_t*>(sector, 0x18);
            o.retPtr(normals);
            if (normals && numV < 64) o.mem(normals, numV * 4);
            uint8_t* prelit = at<uint8_t*>(sector, 0x60);
            o.retPtr(prelit);
            if (prelit && numV < 64) o.mem(prelit, numV * 4);
            float* uvs = at<float*>(sector, 0x20);
            o.retPtr(uvs);
            if (uvs && numV < 64) o.mem(uvs, numV * 8);
            uint16_t* polys = at<uint16_t*>(sector, 8);
            o.retPtr(polys);
            if (polys && numP < 64) o.mem(polys, numP * 8);
            outMeshHeader(o, at<void*>(sector, 0xD0), matTable, 1);
        };
        // Read plane back (stream positioned past the outer
        // chunk header, as the world reader leaves it).
        for (uint32_t format : {0x18u | 0x40000000u, 0x18u}) {
            alignas(8) static uint8_t arena[0x8000];
            std::memset(arena, 0, sizeof arena);
            uint8_t* nextFree = arena;
            void* rs = memStreamRead(
                s, planeBytes.data() + 12,
                (uint32_t)planeBytes.size() - 12);
            unsigned char* back = static_cast<unsigned char*>(
                planeRead(rs, &nextFree, world, format));
            o.retPtr(back);
            o.ret((int32_t)(nextFree - arena));
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
            if (back) {
                o.ret(at<int32_t>(back, 0));
                o.val(at<float>(back, 4));
                o.val(at<float>(back, 0x18));
                o.val(at<float>(back, 0x1C));
                outSector(at<unsigned char*>(back, 8));
                outSector(at<unsigned char*>(back, 0x10));
            }
        }
        // Direct world-sector read.
        {
            alignas(8) static uint8_t arena[0x8000];
            std::memset(arena, 0, sizeof arena);
            uint8_t* nextFree = arena;
            void* rs = memStreamRead(
                s, sectorBytes.data() + 12,
                (uint32_t)sectorBytes.size() - 12);
            unsigned char* back = static_cast<unsigned char*>(
                sectorRead(rs, &nextFree, world, 0x18));
            o.ret((int32_t)(nextFree - arena));
            o.ret((int32_t)streamPos(rs));
            closeStreamBytes(s, rs);
            outSector(back);
            // Truncated read.
            uint8_t* nextFree2 = arena;
            void* rs2 = memStreamRead(s, sectorBytes.data() + 12,
                                      8);
            o.retPtr(sectorRead(rs2, &nextFree2, world, 0x18));
            closeStreamBytes(s, rs2);
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_babinwor");
}
} // namespace wave27_babinwor

// ================= jpeg fixture ===================================
namespace wave27_jpeg {
using namespace wave27;
// jpeg_compress_struct 0x1F8 {err +0, mem +8, progress
// +0x10, dest +0x28, image_width +0x30, image_height
// +0x34, input_components +0x38, data_precision +0x48,
// num_components +0x4C, comp_info +0x58, quant +0x60,
// dc_huff +0x80, ac_huff +0xA0, raw_data_in +0x100,
// arith_code +0x101, optimize_coding +0x102,
// restart_interval +0x10C, restart_in_rows +0x110,
// next_scanline +0x120, max_h/v_samp +0x128/+0x12C,
// total_iMCU_rows +0x130, comps_in_scan +0x134,
// cur_comp_info +0x138, MCUs_per_row +0x158,
// MCU_rows_in_scan +0x15C, blocks_in_MCU +0x160,
// MCU_membership +0x164, Ss +0x18C, Se +0x190, Ah +0x194,
// Al +0x198, master +0x1A0, main +0x1A8, prep +0x1B0,
// coef +0x1B8, marker +0x1C0, cconvert +0x1C8,
// downsample +0x1D0, fdct +0x1D8, entropy +0x1E0}.
// Component 0x60 {id +0, index +4, h_samp +8, v_samp +0xC,
// quant_tbl_no +0x10, dc_tbl_no +0x14, ac_tbl_no +0x18,
// width_in_blocks +0x1C, height_in_blocks +0x20,
// DCT_scaled_size +0x24, downsampled w/h +0x28/+0x2C,
// component_needed +0x30, MCU_width +0x34, MCU_height
// +0x38, MCU_blocks +0x3C, MCU_sample_width +0x40,
// last_col_width +0x44, last_row_height +0x48}.
std::vector<int32_t> g_allocLog;
void* jpegAllocSmall(void*, int32_t, size_t size) {
    g_allocLog.push_back((int32_t)size);
    void* p = std::malloc(size);
    if (p) std::memset(p, 0, size);
    return p;
}
struct JpegFix {
    alignas(8) unsigned char ci[0x1F8] = {};
    alignas(8) unsigned char dest[0x38] = {};
    alignas(8) unsigned char err[0xA8] = {};
    alignas(8) unsigned char mem[0x68] = {};
    alignas(8) unsigned char comps[4 * 0x60] = {};
    alignas(8) unsigned char quant[0x90] = {};
    alignas(8) unsigned char dcHuff[0x120] = {};
    alignas(8) unsigned char acHuff[0x120] = {};
    unsigned char outBuf[8192] = {};
    static void errExit(void*) {}
    static void emitMsg(void*, int32_t) {}
    static unsigned char emptyOut(void*) { return 1; }
    unsigned char* comp(int i) { return comps + i * 0x60; }
    void seed() {
        poke<void*>(ci, 0x00, err);
        poke<void*>(err, 0x00, (void*)&errExit);
        poke<void*>(err, 0x08, (void*)&emitMsg);
        poke<void*>(ci, 0x08, mem);
        poke<void*>(mem, 0x00, (void*)&jpegAllocSmall);
        poke<void*>(ci, 0x28, dest);
        poke<void*>(dest, 0x00, outBuf);
        poke<size_t>(dest, 0x08, sizeof outBuf);
        poke<void*>(dest, 0x18, (void*)&emptyOut);
        poke<uint32_t>(ci, 0x30, 64);
        poke<uint32_t>(ci, 0x34, 48);
        poke<int32_t>(ci, 0x38, 3);
        poke<int32_t>(ci, 0x48, 8);
        poke<int32_t>(ci, 0x4C, 3);
        poke<int32_t>(ci, 0x50, 3);
        poke<void*>(ci, 0x58, comps);
        for (int i = 0; i < 3; ++i) {
            unsigned char* cp = comp(i);
            poke<int32_t>(cp, 0x00, i + 1);
            poke<int32_t>(cp, 0x04, i);
            poke<int32_t>(cp, 0x08, i == 0 ? 2 : 1);
            poke<int32_t>(cp, 0x0C, i == 0 ? 2 : 1);
            poke<int32_t>(cp, 0x10, 0);
            poke<int32_t>(cp, 0x14, i == 0 ? 0 : 1);
            poke<int32_t>(cp, 0x18, i == 0 ? 0 : 1);
            poke<void*>(ci, 0x138 + i * 8, cp);
        }
        for (int i = 0; i < 64; ++i)
            poke<uint16_t>(quant, i * 2, (uint16_t)(i + 1));
        poke<void*>(ci, 0x60, quant);
        dcHuff[2] = 1; dcHuff[3] = 5;
        for (int i = 0; i < 12; ++i)
            dcHuff[0x11 + i] = (unsigned char)i;
        std::memcpy(acHuff, dcHuff, sizeof dcHuff);
        poke<void*>(ci, 0x80, dcHuff);
        poke<void*>(ci, 0xA0, acHuff);
        poke<int32_t>(ci, 0x134, 3);
        poke<int32_t>(ci, 0x18C, 0);
        poke<int32_t>(ci, 0x190, 63);
    }
    void outBytes(Out& o) {
        size_t used = sizeof outBuf - at<size_t>(dest, 0x08);
        o.ret((int32_t)used);
        o.mem(outBuf, used);
    }
    void resetOut() {
        std::memset(outBuf, 0, sizeof outBuf);
        poke<void*>(dest, 0x00, outBuf);
        poke<size_t>(dest, 0x08, sizeof outBuf);
    }
};
void outAllocLog(Out& o) {
    o.ret((int32_t)g_allocLog.size());
    for (int32_t v : g_allocLog) o.ret(v);
}

// ================= jpeg huff (5) ==================================
DT_TEST(wave27, w27_jpeg_huff,
        "_ZL15start_pass_huffP20jpeg_compress_structh",
        "_ZL17encode_mcu_gatherP20jpeg_compress_structPPA64_s",
        "_ZL18finish_pass_gatherP20jpeg_compress_struct",
        "_ZL15encode_mcu_huffP20jpeg_compress_structPPA64_s",
        "_ZL16finish_pass_huffP20jpeg_compress_struct") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_allocLog.clear();
        using StartFn = void (*)(void*, unsigned char);
        using EncodeFn = unsigned char (*)(void*, void*);
        using FinishFn = void (*)(void*);
        auto startPass = s.fn<StartFn>(
            "_ZL15start_pass_huffP20jpeg_compress_structh");
        auto encodeGather = s.fn<EncodeFn>(
            "_ZL17encode_mcu_gatherP20jpeg_compress_structPPA64_s");
        auto finishGather = s.fn<FinishFn>(
            "_ZL18finish_pass_gatherP20jpeg_compress_struct");
        auto encodeHuff = s.fn<EncodeFn>(
            "_ZL15encode_mcu_huffP20jpeg_compress_structPPA64_s");
        auto finishHuff = s.fn<FinishFn>(
            "_ZL16finish_pass_huffP20jpeg_compress_struct");
        JpegFix f;
        f.seed();
        // Entropy encoder private 0xB8 {pub +0, put_buffer
        // +0x18, put_bits +0x1C, last_dc_val[4] +0x20,
        // restarts_to_go +0x30, next_restart_num +0x34,
        // dc_derived +0x38, ac_derived +0x58, dc_counts
        // +0x78, ac_counts +0x98}.
        alignas(8) unsigned char entropy[0xB8] = {};
        poke<void*>(f.ci, 0x1E0, entropy);
        poke<uint32_t>(f.ci, 0x10C, 2); // restart_interval
        poke<int32_t>(f.ci, 0x160, 6);  // blocks_in_MCU
        const int membership[6] = {0, 0, 0, 0, 1, 2};
        for (int i = 0; i < 6; ++i)
            poke<int32_t>(f.ci, 0x164 + i * 4, membership[i]);
        // Three MCU sets, 6 blocks each.
        static int16_t blocks[3][6][64];
        std::memset(blocks, 0, sizeof blocks);
        for (int m = 0; m < 3; ++m)
            for (int b = 0; b < 6; ++b) {
                blocks[m][b][0] = (int16_t)(100 + m * 37 + b * 11);
                blocks[m][b][1] = (int16_t)(5 - b);
                blocks[m][b][2] = (int16_t)(-3 + m);
                blocks[m][b][40] = (int16_t)(7 + b);
                blocks[m][b][63] = (int16_t)(-1 - m);
            }
        void* mcuPtrs[3][6];
        for (int m = 0; m < 3; ++m)
            for (int b = 0; b < 6; ++b)
                mcuPtrs[m][b] = blocks[m][b];
        auto outEntropy = [&]() {
            o.ret(at<int32_t>(entropy, 0x18));
            o.ret(at<int32_t>(entropy, 0x1C));
            for (int i = 0; i < 4; ++i)
                o.ret(at<int32_t>(entropy, 0x20 + i * 4));
            o.ret(at<int32_t>(entropy, 0x30));
            o.ret(at<int32_t>(entropy, 0x34));
            o.ret(at<void*>(entropy, 8) ==
                  s.sym("_ZL17encode_mcu_gatherP20jpeg_compress_structPPA64_s"));
            o.ret(at<void*>(entropy, 8) ==
                  s.sym("_ZL15encode_mcu_huffP20jpeg_compress_structPPA64_s"));
            o.ret(at<void*>(entropy, 0x10) ==
                  s.sym("_ZL18finish_pass_gatherP20jpeg_compress_struct"));
            o.ret(at<void*>(entropy, 0x10) ==
                  s.sym("_ZL16finish_pass_huffP20jpeg_compress_struct"));
        };
        auto outCounts = [&]() {
            for (int tbl = 0; tbl < 2; ++tbl) {
                for (int kind = 0; kind < 2; ++kind) {
                    long* counts = at<long*>(
                        entropy, (kind ? 0x98 : 0x78) + tbl * 8);
                    o.retPtr(counts);
                    if (!counts) continue;
                    int nonzero = 0;
                    for (int i = 0; i < 257; ++i)
                        if (counts[i]) nonzero++;
                    o.ret(nonzero);
                    for (int i = 0; i < 257; ++i)
                        if (counts[i]) {
                            o.ret(i);
                            o.ret((int32_t)counts[i]);
                        }
                }
            }
        };
        // Gather pass.
        startPass(f.ci, 1);
        outEntropy();
        outAllocLog(o);
        for (int m = 0; m < 3; ++m) {
            o.ret(encodeGather(f.ci, mcuPtrs[m]));
            outEntropy();
        }
        outCounts();
        // Finish gather: dc/ac tbl 1 are null in the fixture,
        // so they get allocated here.
        finishGather(f.ci);
        outAllocLog(o);
        for (int tbl = 0; tbl < 2; ++tbl) {
            unsigned char* dc =
                at<unsigned char*>(f.ci, 0x80 + tbl * 8);
            unsigned char* ac =
                at<unsigned char*>(f.ci, 0xA0 + tbl * 8);
            o.retPtr(dc);
            if (dc) { o.mem(dc, 0x11 + 256); o.ret(dc[0x111]); }
            o.retPtr(ac);
            if (ac) { o.mem(ac, 0x11 + 256); o.ret(ac[0x111]); }
        }
        // Huffman encode pass over the same MCUs (restart
        // marker before the third).
        startPass(f.ci, 0);
        outEntropy();
        outAllocLog(o);
        for (int tbl = 0; tbl < 2; ++tbl) {
            o.retPtr(at<void*>(entropy, 0x38 + tbl * 8));
            o.retPtr(at<void*>(entropy, 0x58 + tbl * 8));
        }
        for (int m = 0; m < 3; ++m) {
            o.ret(encodeHuff(f.ci, mcuPtrs[m]));
            outEntropy();
            f.outBytes(o);
        }
        finishHuff(f.ci);
        outEntropy();
        f.outBytes(o);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_jpeg_huff");
}

// ================= jpeg coef (2) ==================================
// Controller stubs: fdct forward_DCT fills deterministic
// blocks, entropy encode_mcu records block DCs,
// access_virt_barray returns fixture whole-image rows.
std::vector<std::array<int32_t, 6>> g_jlog;
int32_t g_encodeRet = 1;
int32_t g_blocksInMcu = 6;
void fdctStub(void*, void* comp, void* input, void* output,
              uint32_t startRow, uint32_t startCol,
              uint32_t numBlocks) {
    int32_t compIndex = at<int32_t>(comp, 4);
    g_jlog.push_back({70, compIndex, (int32_t)startRow,
                      (int32_t)startCol, (int32_t)numBlocks,
                      input != nullptr});
    int16_t* blk = static_cast<int16_t*>(output);
    for (uint32_t b = 0; b < numBlocks; ++b) {
        std::memset(blk + b * 64, 0, 128);
        blk[b * 64] = (int16_t)(100 * (compIndex + 1) +
                                (int32_t)startCol + (int32_t)b);
        blk[b * 64 + 1] = (int16_t)(b + 1);
        blk[b * 64 + 2] = (int16_t)startRow;
    }
}
unsigned char encodeStub(void*, void* mcu) {
    void** blocks = static_cast<void**>(mcu);
    std::array<int32_t, 6> ent = {71, g_blocksInMcu, 0, 0, 0, 0};
    g_jlog.push_back(ent);
    for (int i = 0; i < g_blocksInMcu && i < 10; ++i) {
        int16_t* blk = static_cast<int16_t*>(blocks[i]);
        g_jlog.push_back({72, i, blk[0], blk[1], blk[2], 0});
    }
    return (unsigned char)g_encodeRet;
}
int16_t g_wholeBlocks[3][4][8][64];
void* g_wholeRows[3][4];
void* accessVirtStub(void*, void* whole, uint32_t startRow,
                     uint32_t numRows, unsigned char writable) {
    int32_t idx = (int32_t)(intptr_t)whole - 1;
    g_jlog.push_back({73, idx, (int32_t)startRow,
                      (int32_t)numRows, writable, 0});
    if (idx < 0 || idx > 2) return nullptr;
    return g_wholeRows[idx];
}
void outJlog(Out& o) {
    o.ret((int32_t)g_jlog.size());
    for (auto& ent : g_jlog)
        for (int v : ent) o.ret(v);
}
DT_TEST(wave27, w27_jpeg_coef,
        "_ZL13compress_dataP20jpeg_compress_structPPPh",
        "_ZL19compress_first_passP20jpeg_compress_structPPPh") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_allocLog.clear();
        g_jlog.clear();
        g_encodeRet = 1;
        using CompressFn = unsigned char (*)(void*, void*);
        auto compressData = s.fn<CompressFn>(
            "_ZL13compress_dataP20jpeg_compress_structPPPh");
        auto compressFirstPass = s.fn<CompressFn>(
            "_ZL19compress_first_passP20jpeg_compress_structPPPh");
        JpegFix f;
        f.seed();
        // Controllers: fdct {start_pass, forward_DCT},
        // entropy {start_pass, encode_mcu, finish_pass},
        // coef private 0x90 {pub +0, iMCU_row_num +0x10,
        // mcu_ctr +0x14, MCU_vert_offset +0x18,
        // MCU_rows_per_iMCU_row +0x1C, buffer[10] +0x20,
        // whole_image[4] +0x70}.
        alignas(8) unsigned char fdct[0x10] = {};
        alignas(8) unsigned char entropy[0x18] = {};
        alignas(8) unsigned char coef[0x90] = {};
        poke<void*>(fdct, 8, (void*)&fdctStub);
        poke<void*>(entropy, 8, (void*)&encodeStub);
        poke<void*>(f.ci, 0x1D8, fdct);
        poke<void*>(f.ci, 0x1E0, entropy);
        poke<void*>(f.ci, 0x1B8, coef);
        poke<void*>(f.mem, 0x40, (void*)&accessVirtStub);
        static int16_t mcuBlocks[10][64];
        std::memset(mcuBlocks, 0, sizeof mcuBlocks);
        for (int i = 0; i < 10; ++i)
            poke<void*>(coef, 0x20 + i * 8, mcuBlocks[i]);
        static unsigned char inputDummy[3][64];
        void* inputBuf[3] = {inputDummy[0], inputDummy[1],
                             inputDummy[2]};
        auto setCompMcu = [&](int i, int32_t w, int32_t h,
                              int32_t sampleW, int32_t lastCol,
                              int32_t lastRow) {
            unsigned char* cp = f.comp(i);
            poke<int32_t>(cp, 0x34, w);
            poke<int32_t>(cp, 0x38, h);
            poke<int32_t>(cp, 0x3C, w * h);
            poke<int32_t>(cp, 0x40, sampleW);
            poke<int32_t>(cp, 0x44, lastCol);
            poke<int32_t>(cp, 0x48, lastRow);
        };
        auto outCoef = [&]() {
            o.ret(at<int32_t>(coef, 0x10));
            o.ret(at<int32_t>(coef, 0x14));
            o.ret(at<int32_t>(coef, 0x18));
            o.ret(at<int32_t>(coef, 0x1C));
        };
        // compress_data multi-component, right-edge padding
        // on the last MCU column.
        setCompMcu(0, 2, 2, 16, 1, 2);
        setCompMcu(1, 1, 1, 8, 1, 1);
        setCompMcu(2, 1, 1, 8, 1, 1);
        poke<int32_t>(f.ci, 0x134, 3);
        poke<uint32_t>(f.ci, 0x158, 2); // MCUs_per_row
        poke<uint32_t>(f.ci, 0x130, 2); // total_iMCU_rows
        poke<int32_t>(f.ci, 0x160, 6);
        g_blocksInMcu = 6;
        poke<int32_t>(coef, 0x10, 0);
        poke<int32_t>(coef, 0x14, 0);
        poke<int32_t>(coef, 0x18, 0);
        poke<int32_t>(coef, 0x1C, 1);
        o.ret(compressData(f.ci, inputBuf));
        outCoef();
        outJlog(o);
        // Suspended encode: mcu_ctr retained.
        g_jlog.clear();
        g_encodeRet = 0;
        poke<int32_t>(coef, 0x10, 0);
        poke<int32_t>(coef, 0x14, 0);
        poke<int32_t>(coef, 0x18, 0);
        poke<int32_t>(coef, 0x1C, 1);
        o.ret(compressData(f.ci, inputBuf));
        outCoef();
        outJlog(o);
        g_encodeRet = 1;
        // Bottom-edge dummy padding on the last iMCU row.
        g_jlog.clear();
        setCompMcu(0, 2, 2, 16, 2, 1);
        poke<uint32_t>(f.ci, 0x158, 1);
        poke<uint32_t>(f.ci, 0x130, 1);
        poke<int32_t>(coef, 0x10, 0);
        poke<int32_t>(coef, 0x14, 0);
        poke<int32_t>(coef, 0x18, 0);
        poke<int32_t>(coef, 0x1C, 1);
        o.ret(compressData(f.ci, inputBuf));
        outCoef();
        outJlog(o);
        // compress_first_pass: whole-image FDCT + padding,
        // then the internal output pass over the same rows.
        g_jlog.clear();
        std::memset(g_wholeBlocks, 0, sizeof g_wholeBlocks);
        for (int ci = 0; ci < 3; ++ci) {
            for (int r = 0; r < 4; ++r)
                g_wholeRows[ci][r] = g_wholeBlocks[ci][r];
            poke<void*>(coef, 0x70 + ci * 8,
                        reinterpret_cast<void*>(
                            static_cast<intptr_t>(ci + 1)));
        }
        // comp0 h2 v2 5x5 blocks, comp1/2 h1 v1.
        poke<int32_t>(f.comp(0), 0x1C, 5);
        poke<int32_t>(f.comp(0), 0x20, 5);
        poke<int32_t>(f.comp(1), 0x1C, 3);
        poke<int32_t>(f.comp(1), 0x20, 3);
        poke<int32_t>(f.comp(2), 0x1C, 2);
        poke<int32_t>(f.comp(2), 0x20, 2);
        setCompMcu(0, 2, 2, 16, 1, 1);
        setCompMcu(1, 1, 1, 8, 1, 1);
        setCompMcu(2, 1, 1, 8, 1, 1);
        poke<uint32_t>(f.ci, 0x158, 2);
        poke<uint32_t>(f.ci, 0x130, 2);
        poke<int32_t>(coef, 0x10, 1); // last iMCU row
        poke<int32_t>(coef, 0x14, 0);
        poke<int32_t>(coef, 0x18, 0);
        poke<int32_t>(coef, 0x1C, 1);
        o.ret(compressFirstPass(f.ci, inputBuf));
        outCoef();
        outJlog(o);
        for (int ci = 0; ci < 3; ++ci)
            for (int r = 0; r < 4; ++r)
                for (int b = 0; b < 8; ++b) {
                    o.ret(g_wholeBlocks[ci][r][b][0]);
                    o.ret(g_wholeBlocks[ci][r][b][1]);
                }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_jpeg_coef");
}

// ================= jpeg master (4) ================================
template <int N>
void ctrlStub(void*) {
    g_jlog.push_back({N, 0, 0, 0, 0, 0});
}
template <int N>
void ctrlStubArg(void*, int32_t arg) {
    g_jlog.push_back({N, arg, 0, 0, 0, 0});
}
DT_TEST(wave27, w27_jpeg_master,
        "_ZL16prepare_for_passP20jpeg_compress_struct",
        "_ZL12pass_startupP20jpeg_compress_struct",
        "_ZL18finish_pass_masterP20jpeg_compress_struct",
        "_ZL14per_scan_setupP20jpeg_compress_struct") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        g_allocLog.clear();
        using VoidFn = void (*)(void*);
        auto prepareForPass = s.fn<VoidFn>(
            "_ZL16prepare_for_passP20jpeg_compress_struct");
        auto passStartup = s.fn<VoidFn>(
            "_ZL12pass_startupP20jpeg_compress_struct");
        auto finishPass = s.fn<VoidFn>(
            "_ZL18finish_pass_masterP20jpeg_compress_struct");
        auto perScanSetup = s.fn<VoidFn>(
            "_ZL14per_scan_setupP20jpeg_compress_struct");
        JpegFix f;
        f.seed();
        // Master private 0x30 {pub +0, call_pass_startup
        // +0x18, is_last_pass +0x19, pass_type +0x20,
        // pass_number +0x24, total_passes +0x28,
        // scan_number +0x2C}.
        alignas(8) unsigned char master[0x30] = {};
        alignas(8) unsigned char mainCtl[0x10] = {};
        alignas(8) unsigned char prep[0x10] = {};
        alignas(8) unsigned char coef[0x10] = {};
        alignas(8) unsigned char marker[0x38] = {};
        alignas(8) unsigned char cconvert[0x10] = {};
        alignas(8) unsigned char downsample[0x10] = {};
        alignas(8) unsigned char fdct[0x10] = {};
        alignas(8) unsigned char entropy[0x18] = {};
        alignas(8) unsigned char progress[0x20] = {};
        poke<void*>(cconvert, 0, (void*)&ctrlStub<80>);
        poke<void*>(downsample, 0, (void*)&ctrlStub<81>);
        poke<void*>(prep, 0, (void*)&ctrlStubArg<82>);
        poke<void*>(fdct, 0, (void*)&ctrlStub<83>);
        poke<void*>(entropy, 0, (void*)&ctrlStubArg<84>);
        poke<void*>(entropy, 0x10, (void*)&ctrlStub<85>);
        poke<void*>(coef, 0, (void*)&ctrlStubArg<86>);
        poke<void*>(mainCtl, 0, (void*)&ctrlStubArg<87>);
        poke<void*>(marker, 8, (void*)&ctrlStub<88>);
        poke<void*>(marker, 0x10, (void*)&ctrlStub<89>);
        poke<void*>(f.ci, 0x10, progress);
        poke<void*>(f.ci, 0x1A0, master);
        poke<void*>(f.ci, 0x1A8, mainCtl);
        poke<void*>(f.ci, 0x1B0, prep);
        poke<void*>(f.ci, 0x1B8, coef);
        poke<void*>(f.ci, 0x1C0, marker);
        poke<void*>(f.ci, 0x1C8, cconvert);
        poke<void*>(f.ci, 0x1D0, downsample);
        poke<void*>(f.ci, 0x1D8, fdct);
        poke<void*>(f.ci, 0x1E0, entropy);
        poke<int32_t>(f.ci, 0x128, 2); // max_h_samp
        poke<int32_t>(f.ci, 0x12C, 2); // max_v_samp
        poke<int32_t>(f.comp(0), 0x1C, 8);
        poke<int32_t>(f.comp(0), 0x20, 6);
        poke<int32_t>(f.comp(1), 0x1C, 4);
        poke<int32_t>(f.comp(1), 0x20, 3);
        poke<int32_t>(f.comp(2), 0x1C, 4);
        poke<int32_t>(f.comp(2), 0x20, 3);
        auto outMaster = [&]() {
            o.ret(master[0x18]);
            o.ret(master[0x19]);
            o.ret(at<int32_t>(master, 0x20));
            o.ret(at<int32_t>(master, 0x24));
            o.ret(at<int32_t>(master, 0x28));
            o.ret(at<int32_t>(master, 0x2C));
            o.ret(at<int32_t>(progress, 0x18));
            o.ret(at<int32_t>(progress, 0x1C));
            o.ret(at<int32_t>(f.ci, 0x134));
            o.ret(at<int32_t>(f.ci, 0x18C));
            o.ret(at<int32_t>(f.ci, 0x190));
            o.ret(at<int32_t>(f.ci, 0x194));
            o.ret(at<int32_t>(f.ci, 0x198));
        };
        auto outScan = [&]() {
            o.ret(at<int32_t>(f.ci, 0x158));
            o.ret(at<int32_t>(f.ci, 0x15C));
            o.ret(at<int32_t>(f.ci, 0x160));
            for (int i = 0; i < 10; ++i)
                o.ret(at<int32_t>(f.ci, 0x164 + i * 4));
            o.ret(at<int32_t>(f.ci, 0x10C));
            for (int i = 0; i < 3; ++i) {
                unsigned char* cp = f.comp(i);
                o.ret(at<int32_t>(cp, 0x34));
                o.ret(at<int32_t>(cp, 0x38));
                o.ret(at<int32_t>(cp, 0x3C));
                o.ret(at<int32_t>(cp, 0x40));
                o.ret(at<int32_t>(cp, 0x44));
                o.ret(at<int32_t>(cp, 0x48));
            }
        };
        // per_scan_setup: multi-component + restart rows,
        // then single-component.
        g_jlog.clear();
        poke<int32_t>(f.ci, 0x134, 3);
        poke<uint32_t>(f.ci, 0x110, 2); // restart_in_rows
        perScanSetup(f.ci);
        outScan();
        poke<int32_t>(f.ci, 0x134, 1);
        poke<uint32_t>(f.ci, 0x110, 0);
        poke<uint32_t>(f.ci, 0x10C, 0);
        perScanSetup(f.ci);
        outScan();
        // prepare_for_pass across pass types.
        struct PrepCase {
            int32_t passType, optimize, totalPasses, passNumber,
                scanNumber, rawIn, ss, ah;
        };
        const PrepCase prepCases[7] = {
            {0, 0, 1, 0, 0, 0, 0, 0},
            {0, 1, 2, 0, 0, 0, 0, 0},
            {0, 0, 1, 0, 0, 1, 0, 0},
            {1, 1, 2, 0, 0, 0, 1, 0},
            {1, 1, 2, 0, 0, 0, 0, 0},
            {2, 0, 1, 0, 0, 0, 0, 0},
            {2, 1, 2, 1, 1, 0, 0, 0},
        };
        for (const PrepCase& pc : prepCases) {
            g_jlog.clear();
            std::memset(master, 0, sizeof master);
            poke<int32_t>(master, 0x20, pc.passType);
            poke<int32_t>(master, 0x24, pc.passNumber);
            poke<int32_t>(master, 0x28, pc.totalPasses);
            poke<int32_t>(master, 0x2C, pc.scanNumber);
            f.ci[0x100] = (unsigned char)pc.rawIn;
            f.ci[0x101] = 0;
            f.ci[0x102] = (unsigned char)pc.optimize;
            poke<int32_t>(f.ci, 0x18C, pc.ss);
            poke<int32_t>(f.ci, 0x194, pc.ah);
            prepareForPass(f.ci);
            outMaster();
            outScan();
            outJlog(o);
        }
        // pass_startup.
        g_jlog.clear();
        master[0x18] = 1;
        passStartup(f.ci);
        o.ret(master[0x18]);
        outJlog(o);
        // finish_pass_master transitions.
        for (int passType : {0, 1, 2})
            for (int optimize : {0, 1}) {
                g_jlog.clear();
                std::memset(master, 0, sizeof master);
                poke<int32_t>(master, 0x20, passType);
                poke<int32_t>(master, 0x24, 3);
                poke<int32_t>(master, 0x2C, 5);
                f.ci[0x102] = (unsigned char)optimize;
                finishPass(f.ci);
                outMaster();
                outJlog(o);
            }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_jpeg_master");
}
} // namespace wave27_jpeg

// ================= p2define (4) ===================================
namespace wave27_p2define {
using namespace wave27;
// RxPipeline 0x48 {locked +0, numNodes +4, nodes +8,
// packetNumClusterSlots +0x10, embeddedPacketState +0x14,
// embeddedPacket +0x18, numInputRequirements +0x20,
// inputRequirements +0x28, superBlock +0x30,
// superBlockSize +0x38, entryPoint +0x3C, pluginId +0x40,
// pluginData +0x44}; RxPipelineNode 0x50 {nodeDef +0,
// numOutputs +8, outputs +0x10, slotClusterRefs +0x18,
// slotsContinue +0x20, privateData +0x28,
// inputToClusterSlot +0x30, topSortData +0x38,
// initializationData +0x40, initializationDataSize +0x48};
// RxNodeDefinition 0x78 {name +0, methods +8, io +0x40
// {numClusters +0x40, clustersOfInterest +0x48,
// inputRequirements +0x50, numOutputs +0x58, outputs
// +0x60}, privateDataSize +0x68, editable +0x6C,
// InputPipesCnt +0x70}; RxClusterRef 0x10 {clusterDef +0,
// forcePresent +8, reserved +0xC}; RxOutputSpec 0x18
// {name +0, outputClusters +8, allOtherClusters +0x10};
// tagTopSortData {pipeline +0, nodesArraySlot +8}.
struct PipeEnv {
    const Side* s = nullptr;
    int32_t savedOffset = 0;
    int32_t* offsetSlot = nullptr;
    bool open(const Side& side) {
        s = &side;
        offsetSlot = side.data<int32_t>("_rxPipelineGlobalsOffset");
        if (!offsetSlot) return false;
        savedOffset = *offsetSlot;
        *offsetSlot = kOffPipe;
        std::memset(side.eng + kOffPipe, 0, 0x98);
        int32_t ok = side.fn<int32_t (*)()>(
            "_Z15_rxPipelineOpenv")();
        side.c->check(ok != 0, "_rxPipelineOpen setup");
        return ok != 0;
    }
    void close() {
        if (!s) return;
        s->fn<int32_t (*)()>("_Z16_rxPipelineClosev")();
        if (offsetSlot) *offsetSlot = savedOffset;
        s = nullptr;
    }
    uint32_t maxNodes() const {
        return at<uint32_t>(s->eng, kOffPipe + 0x48);
    }
};
template <int N>
int32_t methodStub(void* a, void* b, void* cc, void* d) {
    g_log.push_back({N, (intptr_t)a, (intptr_t)b, (intptr_t)cc,
                     (intptr_t)d});
    return 1;
}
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
struct NodeDef {
    alignas(8) unsigned char buf[0x78] = {};
    alignas(8) unsigned char refs[4][0x10] = {};
    uint32_t inputReq[4] = {};
    alignas(8) unsigned char outs[4][0x18] = {};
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
            inputReq[i] = reqs ? reqs[i] : 2;
        }
        for (int i = 0; i < numOutputs; ++i) {
            poke<const char*>(outs[i], 0, outNames[i]);
            poke<void*>(outs[i], 8, outClusters[i]);
            poke<uint32_t>(outs[i], 0x10,
                           allOther ? allOther[i] : 1);
            for (int j = 0; j < 4; ++j)
                outClusters[i][j] = (uint32_t)(1 + j);
        }
    }
    void* ptr() { return buf; }
};
DT_TEST(wave27, w27_p2define,
        "_ZL10_NodeCloneP14RxPipelineNodeP19RxClusterDefinition",
        "_ZL25ReallocAndFixupSuperBlockP10RxPipelinej",
        "_ZL11_NodeCreateP10RxPipelineP14RxPipelineNodeP16RxNodeDefinition",
        "_ZL15PipelineTopSortP14tagTopSortDataj") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        PipeEnv env;
        if (!env.open(s)) return o;
        uint32_t maxNodes = env.maxNodes();
        o.ret((int32_t)maxNodes);
        using CloneFn = void* (*)(void*, void*);
        using ReallocFn = int32_t (*)(void*, uint32_t);
        using CreateFn = int32_t (*)(void*, void*, void*);
        using TopSortFn = void (*)(void*, uint32_t);
        auto nodeClone = s.fn<CloneFn>(
            "_ZL10_NodeCloneP14RxPipelineNodeP19RxClusterDefinition");
        auto reallocSuper = s.fn<ReallocFn>(
            "_ZL25ReallocAndFixupSuperBlockP10RxPipelinej");
        auto nodeCreate = s.fn<CreateFn>(
            "_ZL11_NodeCreateP10RxPipelineP14RxPipelineNodeP16RxNodeDefinition");
        auto topSort = s.fn<TopSortFn>(
            "_ZL15PipelineTopSortP14tagTopSortDataj");
        ClusterDef clusterC, clusterD, clusterE;
        clusterC.init("clusterC", 16, 1);
        clusterD.init("clusterD", 8, 2);
        clusterE.init("clusterE", 4, 3);
        const void* clusterTable[3] = {clusterC.ptr(),
                                       clusterD.ptr(),
                                       clusterE.ptr()};
        ClusterDef* twoCD[2] = {&clusterC, &clusterD};
        ClusterDef* oneC[1] = {&clusterC};
        const uint32_t reqs[2] = {2, 1};
        const uint32_t force[2] = {0, 1};
        const char* outNames[2] = {"outA", "outB"};
        const uint32_t allOther[2] = {3, 0};
        NodeDef defA, defB, defC, defD;
        defA.init("nodeA", 2, twoCD, reqs, force, 2, outNames,
                  allOther, 0x20);
        defB.init("nodeB", 1, oneC, reqs, force, 1, outNames,
                  allOther, 0);
        defC.init("nodeC", 1, oneC, reqs, force, 1, outNames,
                  allOther, 0x10);
        defD.init("nodeD", 0, oneC, reqs, force, 0, outNames,
                  allOther, 0);
        const void* defTable[4] = {defA.ptr(), defB.ptr(),
                                   defC.ptr(), defD.ptr()};
        auto outDef = [&](unsigned char* def) {
            o.retPtr(def);
            if (!def) return;
            const char* name = at<const char*>(def, 0);
            o.ret((int32_t)std::strlen(name));
            o.mem(name, std::strlen(name));
            uint32_t numClusters = at<uint32_t>(def, 0x40);
            o.ret((int32_t)numClusters);
            unsigned char* refs = at<unsigned char*>(def, 0x48);
            uint32_t* inReq = at<uint32_t*>(def, 0x50);
            for (uint32_t i = 0; i < numClusters && i < 8; ++i) {
                o.ret(ptrIndex(at<void*>(refs + i * 0x10, 0),
                               clusterTable, 3));
                o.ret(at<int32_t>(refs + i * 0x10, 8));
                o.ret(at<int32_t>(refs + i * 0x10, 0xC));
                o.ret((int32_t)inReq[i]);
            }
            uint32_t numOutputs = at<uint32_t>(def, 0x58);
            o.ret((int32_t)numOutputs);
            unsigned char* outs = at<unsigned char*>(def, 0x60);
            for (uint32_t i = 0; i < numOutputs && i < 8; ++i) {
                const char* outName =
                    at<const char*>(outs + i * 0x18, 0);
                o.ret((int32_t)std::strlen(outName));
                o.mem(outName, std::strlen(outName));
                uint32_t* outClusters =
                    at<uint32_t*>(outs + i * 0x18, 8);
                for (uint32_t j = 0; j < numClusters && j < 8;
                     ++j)
                    o.ret((int32_t)outClusters[j]);
                o.ret(at<int32_t>(outs + i * 0x18, 0x10));
            }
            o.ret(at<int32_t>(def, 0x68));
            o.ret(at<int32_t>(def, 0x6C));
            o.ret(at<int32_t>(def, 0x70));
        };
        // _NodeClone with and without an added cluster.
        for (int variant = 0; variant < 2; ++variant) {
            alignas(8) unsigned char node[0x50] = {};
            poke<void*>(node, 0, defA.ptr());
            void* clone = nodeClone(
                node, variant == 0 ? clusterE.ptr() : nullptr);
            o.ret(at<void*>(node, 0) == clone);
            outDef(static_cast<unsigned char*>(clone));
            o.ret(at<int32_t>(defA.buf, 0x70));
        }
        // _NodeClone frees an editable, unreferenced old def.
        {
            unsigned char* oldDef = static_cast<unsigned char*>(
                std::malloc(0x78));
            std::memcpy(oldDef, defB.buf, 0x78);
            poke<int32_t>(oldDef, 0x6C, 1); // editable
            poke<int32_t>(oldDef, 0x70, 0);
            alignas(8) unsigned char node[0x50] = {};
            poke<void*>(node, 0, oldDef);
            void* clone = nodeClone(node, nullptr);
            o.retPtr(clone);
            o.ret(at<void*>(node, 0) == clone);
            outDef(static_cast<unsigned char*>(clone));
        }
        // Fabricated pipeline for _NodeCreate / realloc /
        // topsort.
        auto makePipeline = [&](unsigned char* pipe,
                                unsigned char*& block) {
            std::memset(pipe, 0, 0x48);
            block = static_cast<unsigned char*>(
                std::calloc(maxNodes, 0xE0));
            poke<int32_t>(pipe, 0, 1); // locked
            poke<uint32_t>(pipe, 4, 0);
            poke<void*>(pipe, 8, block);
            poke<void*>(pipe, 0x30, block);
            poke<uint32_t>(pipe, 0x38, maxNodes * 0xE0);
        };
        {
            alignas(8) unsigned char pipe[0x48];
            unsigned char* block = nullptr;
            makePipeline(pipe, block);
            NodeDef* defs[2] = {&defA, &defB};
            for (int i = 0; i < 2; ++i) {
                unsigned char* node = block + i * 0x50;
                clearError(s);
                o.ret(nodeCreate(pipe, node, defs[i]->ptr()));
                o.err(s);
                o.ret(at<int32_t>(pipe, 4));
                o.ret(ptrIndex(at<void*>(node, 0), defTable, 4));
                uint32_t numOutputs = at<uint32_t>(node, 8);
                o.ret((int32_t)numOutputs);
                unsigned char* outputs =
                    at<unsigned char*>(node, 0x10);
                o.ret(outputs
                          ? (int32_t)(outputs - block)
                          : -1);
                for (uint32_t j = 0; j < numOutputs; ++j)
                    o.ret((int32_t)at<uint32_t>(outputs, j * 4));
                unsigned char* top =
                    at<unsigned char*>(node, 0x38);
                o.ret(top ? (int32_t)(top - block) : -1);
                if (top) {
                    o.ret(at<int32_t>(top, 0));
                    o.ret(at<int32_t>(top, 4));
                    o.retPtr(at<void*>(top, 8));
                }
                o.retPtr(at<void*>(node, 0x40));
                o.ret(at<int32_t>(node, 0x48));
            }
            // Error variants (fabricated def headers).
            alignas(8) unsigned char badDef[0x78];
            unsigned char* node = block + 2 * 0x50;
            std::memcpy(badDef, defA.buf, 0x78);
            poke<uint32_t>(badDef, 0x58, 0x21); // numOutputs
            clearError(s);
            o.ret(nodeCreate(pipe, node, badDef));
            o.err(s);
            o.ret(at<int32_t>(pipe, 4));
            std::memcpy(badDef, defA.buf, 0x78);
            poke<uint32_t>(badDef, 0x40, 0x21); // numClusters
            clearError(s);
            o.ret(nodeCreate(pipe, node, badDef));
            o.err(s);
            o.ret(at<int32_t>(pipe, 4));
            std::memcpy(badDef, defA.buf, 0x78);
            poke<uint32_t>(badDef, 0x58, maxNodes);
            clearError(s);
            o.ret(nodeCreate(pipe, node, badDef));
            o.err(s);
            o.ret(at<int32_t>(pipe, 4));
            std::free(block);
        }
        // ReallocAndFixupSuperBlock grow + shrink.
        {
            alignas(8) unsigned char pipe[0x48];
            unsigned char* block = nullptr;
            makePipeline(pipe, block);
            poke<uint32_t>(pipe, 4, 2);
            poke<void*>(pipe, 0x18, block + 0x400);
            poke<void*>(pipe, 0x28, block + 0x480);
            for (int i = 0; i < 2; ++i) {
                unsigned char* node = block + i * 0x50;
                poke<void*>(node, 0, (void*)defTable[i]);
                poke<uint32_t>(node, 8, 2);
                poke<void*>(node, 0x10,
                            block + maxNodes * 0x50 + i * 0x80);
                poke<uint32_t>((void*)at<unsigned char*>(node, 0x10), 0,
                               (uint32_t)(i + 1));
                if (i == 0) {
                    poke<void*>(node, 0x18, block + 0x500);
                    poke<void*>(node, 0x20, block + 0x580);
                    poke<void*>(node, 0x28, block + 0x600);
                    poke<void*>(node, 0x30, block + 0x680);
                }
                poke<void*>(node, 0x38,
                            block + maxNodes * 0x50 +
                                maxNodes * 0x80 + i * 0x10);
            }
            auto outOffsets = [&]() {
                unsigned char* super =
                    at<unsigned char*>(pipe, 0x30);
                o.retPtr(super);
                o.ret(at<int32_t>(pipe, 0x38));
                o.ret(at<unsigned char*>(pipe, 8) == super);
                auto off = [&](void* p) {
                    return p ? (int32_t)(
                                   static_cast<unsigned char*>(p) -
                                   super)
                             : -1;
                };
                o.ret(off(at<void*>(pipe, 0x18)));
                o.ret(off(at<void*>(pipe, 0x28)));
                for (int i = 0; i < 2; ++i) {
                    unsigned char* node = super + i * 0x50;
                    o.ret(ptrIndex(at<void*>(node, 0), defTable,
                                   4));
                    o.ret(at<int32_t>(node, 8));
                    o.ret(off(at<void*>(node, 0x10)));
                    o.ret(off(at<void*>(node, 0x18)));
                    o.ret(off(at<void*>(node, 0x20)));
                    o.ret(off(at<void*>(node, 0x28)));
                    o.ret(off(at<void*>(node, 0x30)));
                    o.ret(off(at<void*>(node, 0x38)));
                    unsigned char* outputs =
                        at<unsigned char*>(node, 0x10);
                    if (outputs)
                        o.ret((int32_t)at<uint32_t>(outputs, 0));
                }
            };
            o.ret(reallocSuper(pipe, maxNodes * 0xE0 + 0x1000));
            outOffsets();
            o.ret(reallocSuper(pipe, maxNodes * 0xE0));
            outOffsets();
            std::free(at<void*>(pipe, 0x30));
        }
        // PipelineTopSort: diamond A->B, A->C, B->D, C->D
        // stored out of order [C, B, A, D], entry A at 2.
        {
            alignas(8) unsigned char pipe[0x48];
            unsigned char* block = nullptr;
            makePipeline(pipe, block);
            poke<uint32_t>(pipe, 4, 4);
            NodeDef* order[4] = {&defC, &defB, &defA, &defD};
            const uint32_t nodeOutputs[4][2] = {
                {3, ~0u}, {3, ~0u}, {1, 0}, {~0u, ~0u}};
            const uint32_t numOut[4] = {1, 1, 2, 0};
            const int32_t numIns[4] = {1, 1, 0, 2};
            for (int i = 0; i < 4; ++i) {
                unsigned char* node = block + i * 0x50;
                poke<void*>(node, 0, order[i]->ptr());
                poke<uint32_t>(node, 8, numOut[i]);
                unsigned char* outputs =
                    block + maxNodes * 0x50 + i * 0x80;
                std::memset(outputs, 0xFF, 0x80);
                for (uint32_t j = 0; j < numOut[i]; ++j)
                    poke<uint32_t>(outputs, j * 4,
                                   nodeOutputs[i][j]);
                poke<void*>(node, 0x10, outputs);
                unsigned char* top = block + maxNodes * 0x50 +
                                     maxNodes * 0x80 + i * 0x10;
                poke<int32_t>(top, 0, numIns[i]);
                poke<int32_t>(top, 4, 0);
                poke<void*>(top, 8, nullptr);
                poke<void*>(node, 0x38, top);
            }
            alignas(8) unsigned char data[0x10] = {};
            poke<void*>(data, 0, pipe);
            poke<uint32_t>(data, 8, 0);
            topSort(data, 2);
            o.ret(at<int32_t>(data, 8));
            for (int i = 0; i < 4; ++i) {
                unsigned char* node = block + i * 0x50;
                o.ret(ptrIndex(at<void*>(node, 0), defTable, 4));
                uint32_t numOutputs = at<uint32_t>(node, 8);
                o.ret((int32_t)numOutputs);
                uint32_t* outputs = at<uint32_t*>(node, 0x10);
                o.retPtr(outputs);
                if (outputs)
                    for (uint32_t j = 0; j < numOutputs; ++j)
                        o.ret((int32_t)outputs[j]);
                unsigned char* top =
                    at<unsigned char*>(node, 0x38);
                o.retPtr(top);
                if (top) {
                    o.ret(at<int32_t>(top, 0));
                    o.ret(at<int32_t>(top, 4));
                }
            }
            std::free(block);
        }
        env.close();
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w27_p2define");
}
} // namespace wave27_p2define
