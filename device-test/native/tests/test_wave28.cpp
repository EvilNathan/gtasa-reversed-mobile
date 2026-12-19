// Differential A/B wave 28: klasifikasi bucket F
// RenderWare + World/Streaming (AUDIT-SISA.md di 2705d6c:
// RW F=296, World F=201, total 497; HEAD 5eedda3,
// verified 12.636/18.265).
//
// Rekonstruksi pool (TERAMATI, dihitung ulang dari ledger +
// klaim DT_TEST + tier proposal): di 2705d6c sisa tak
// ter-klaim RW 474 = C168+D10+F296 (4 D0 pola-D + 4 gate
// drop menjelaskan selisih tier mentah), World 306 =
// C101+D4+F201. Wave27 sesudah audit mengklaim 29 dari
// F RW (40 RW total, 11 sisanya tier-B), jadi pool yang
// diklasifikasi di sini = 468 (RW 267 + World 201).
//
// Hasil klasifikasi 468: LANGSUNG 94 (RW 76 + World 18,
// diklaim file ini, 13 case), PARSIAL 349 (RW 169 +
// World 180), TIDAK 25 (RW 22 + World 3). Total pool
// audit 497 = langsung 123 (29 wave27 + 94 di sini) +
// parsial 349 + tidak 25.
//
// Definisi tier (jujur, bukan sekadar bisa dipanggil):
// - langsung: fixture fabrikasi menjangkau badan fungsi
//   dan return/state/stream/log stub teramati penuh;
//   badan no-op murni (mis. trio sector-native,
//   _rpWorldPipeAttach) dihitung langsung karena return
//   + state tak berubah adalah seluruh badannya.
// - parsial: hanya jalur aman/gate/parse/state yang
//   teramati tanpa GL-live, file/cache asli, entity/
//   ped/vehicle hidup, waktu/random, atau buffer yang
//   tak bisa di-seed simetris; mengklaim sekarang akan
//   menaikkan ledger melebihi buktinya.
// - tidak: butuh thread/draw/readback/swap, lifecycle
//   engine, atau file database asli; bahkan jalur
//   amannya tak bermakna sebagai A/B.
//
// Rincian per grup DWARF (total L/P/T; L = diklaim di
// file ini, sisanya P kecuali yang disebut T di bawah):
// RW: lights 24=23/1/0 (P: SetLightsWithTimeOfDayColour,
//   state CTimeCycle/CCoronas), batexdb_runtime
//   18=0/11/7, ImplShader 17=2/14/1, RQES2Texture
//   16=0/16/0, EmuRenderTarget 14=0/12/2, openglpipe
//   14=8/6/0, ImplArrays 12=0/12/0, RenderQueue.h
//   11=0/10/1, RQES2Shader 11=0/11/0, opengllights
//   11=5/6/0, RQES2Buffer 10=0/8/2, native 9=8/1/0
//   (P: _rpGeometryNativeRead, emu array store),
//   bapipew 8=8/0/0, wrldpipe 7=7/0/0, batexdb
//   6=0/2/4, nodeAtomicAllInOne 6=0/6/0, RenderQueue
//   5=0/4/1, ClumpLoad 5=0/5/0, matfx effectPipes
//   4=0/4/0, RQES2Misc 4=0/3/1, baworld 4=1/3/0,
//   nodeWorldSectorAllInOne 4=0/4/0, baintogl 3=0/3/0,
//   EmuDebug 3=3/0/0, RQES2State 3=0/3/0, badevice
//   3=0/1/2, PipelinePlugin 3=3/0/0, MemoryMgr
//   3=0/3/0 (heap tak terinisialisasi), DXT 2=0/2/0,
//   EmuCustomShader 2=0/2/0, ShaderBuilder 2=0/2/0
//   (buffer _ZL tak teramati simetris + konflik dedupe
//   pixelSrc/vertexSrc), RwCam 2=2/0/0, dan 21 grup
//   tunggal: L = EmuLighting, multiTex, rpmatfx,
//   rpuvanim, baworobj, NodeNamePlugin; T =
//   EmuBufferReading; P = 14 sisanya (baim2dgl,
//   barstate, bautilgl, bawines2, EmuImmRendering,
//   emutypebuffer, ImplDebugging, ImplInternal,
//   ImplShaderCache, osintf, RQES2Debug, bacamval,
//   nodeSubmitNoLight, basector).
// World: RealTimeShadow 35=17/18/0 (P termasuk
//   CShadowCamera D1/D2 4-byte bare-ret vs rev Destroy:
//   konflik ukuran, hanya jalur null yang aman),
//   specialfx 30=0/30/0, Shadows 19=0/19/0,
//   InteriorGroup 15=0/15/0, glass 15=0/15/0,
//   Interior 10=0/10/0, InteriorShop 8=0/8/0, clouds
//   8=0/8/0, fluff 8=0/8/0, InteriorManager 7=0/7/0,
//   InteriorOffice 7=0/7/0, Coronas 6=0/6/0, Lounge
//   5=0/5/0, weather 5=0/3/2, InteriorInit 3=0/2/1,
//   birds/Lines/skidmarks/watercannon masing-masing
//   3=0/3/0, bedroom/kitchen masing-masing 2=0/2/0,
//   2dEffect 1=1/0/0, PlayerSkin/PointLights x2
//   1=0/1/0.
// TIDAK (25, nama demangled): RW emu_glReadPixels,
//   emu_ResolveShadowTarget, emu_FlushAltRenderTarget,
//   emu_ShaderListCompile, RQ_Command_rqDrawIndexed,
//   RQ_Command_rqDrawNonIndexed, RQ_Command_rqReadPixels,
//   RQ_Command_rqSwapBuffers, GraphicsThread,
//   RwEngineOpen, RwEngineInit, TextureDatabase::
//   LoadEntries/LoadDataFile/LoadThumbs/LoadDataOffsets,
//   TextureListingContainer::CreateRaster,
//   TextureDatabaseEntry::LoadInstance/LoadPNG,
//   TextureDatabaseRuntime::LoadFullTexture/GetTexture/
//   ReloadEntries/Load; World FurnitureManager_c::
//   LoadFurniture, CWeather::Update/AddRain.
// Catatan downgrade jujur: emu_SetAltRTGrading P
// (grade _ZL tak teramati simetris, hanya usingGrading
// yang terlihat) dan RpClumpGtaCancelStream P (list
// file-static tak bisa di-seed, jalur kosong saja).
// Alasan P dominan: render/GL emu (RQ_Command, ES2,
//   node pipeline, matfx, shadow/marker/corona/cloud/
//   glass render), interior/furniture/ped hidup,
//   texture/TXD/file hidup, queue RenderQueue, dan
//   state global file-scope yang tak bisa di-seed
//   simetris (texdb runtime, shader closet compile).
//
// Semua klaim di bawah dipanggil literal di body
// case-nya, fixture fabrikasi, tanpa check(true)
// skeleton. Pointer dinormalisasi (null/relasi/indeks),
// alamat mentah tak dibandingkan antar sisi. Alpha
// tak dibandingkan pada jalur stack-colour tak
// terinisialisasi (scorched/AddExtra, quirk TERAMATI).
// BELUM TERBUKTI: file ini belum di-build/dijalankan
// di perangkat (tugas worker: tulis saja, jangan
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

namespace wave28 {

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
} // namespace wave28

// ================= lights (23) ===================================
namespace wave28_lights {
using namespace wave28;
// RpLight 0x68 {subType +1, flags +2, privateFlags +3,
// frame +8, color +0x2C, isMainLight +0x62}; RwFrame
// modelling matrix +0x20 (at +0x40). Globals plain-name
// (Lights.h) + CTimer/CGame/CTimeCycle/CPostEffects
// mangled statics.
DT_TEST(wave28, w28_lights,
        "_Z13LightsDestroyP7RpWorld",
        "_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf",
        "_Z36WorldReplaceScorchedLightsWithNormalP7RpWorld",
        "_Z26AddAnExtraDirectionalLightP7RpWorldffffff",
        "_Z28RemoveExtraDirectionalLightsP7RpWorld",
        "_Z31SetAmbientAndDirectionalColoursf",
        "_Z16SetFlashyColoursf", "_Z21SetFlashyColours_Mildf",
        "_Z22SetBrightMarkerColoursf",
        "_Z33ReSetAmbientAndDirectionalColoursv",
        "_Z21DeActivateDirectionalv", "_Z19ActivateDirectionalv",
        "_Z36SetAmbientColoursToIndicateRoadGroupi",
        "_Z14SetFullAmbientv", "_Z17SetAmbientColoursv",
        "_Z17SetAmbientColoursP10RwRGBAReal",
        "_Z21SetDirectionalColoursP10RwRGBAReal",
        "_Z36SetLightColoursForPedsCarsAndObjectsf",
        "_Z37SetLightsForInfraredVisionHeatObjectsv",
        "_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv",
        "_Z41RestoreLightsForInfraredVisionHeatObjectsv",
        "_Z40SetLightsForInfraredVisionDefaultObjectsv",
        "_Z23SetLightsForNightVisionv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using VoidFn = void (*)();
        using VoidFFn = void (*)(float);
        auto scorched = s.fn<void (*)(void*, float)>(
            "_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf");
        auto unscorched = s.fn<void (*)(void*)>(
            "_Z36WorldReplaceScorchedLightsWithNormalP7RpWorld");
        auto addExtra = s.fn<void (*)(void*, float, float, float,
                                      float, float, float)>(
            "_Z26AddAnExtraDirectionalLightP7RpWorldffffff");
        auto removeExtra = s.fn<void (*)(void*)>(
            "_Z28RemoveExtraDirectionalLightsP7RpWorld");
        auto setAmbDir = s.fn<VoidFFn>(
            "_Z31SetAmbientAndDirectionalColoursf");
        auto flashy = s.fn<VoidFFn>("_Z16SetFlashyColoursf");
        auto flashyMild = s.fn<VoidFFn>(
            "_Z21SetFlashyColours_Mildf");
        auto bright = s.fn<VoidFFn>("_Z22SetBrightMarkerColoursf");
        auto reset = s.fn<VoidFn>(
            "_Z33ReSetAmbientAndDirectionalColoursv");
        auto deactivate = s.fn<VoidFn>(
            "_Z21DeActivateDirectionalv");
        auto activate = s.fn<VoidFn>("_Z19ActivateDirectionalv");
        auto indicate = s.fn<void (*)(int32_t)>(
            "_Z36SetAmbientColoursToIndicateRoadGroupi");
        auto fullAmbient = s.fn<VoidFn>("_Z14SetFullAmbientv");
        auto setAmbient = s.fn<VoidFn>("_Z17SetAmbientColoursv");
        auto setAmbientCol = s.fn<void (*)(float*)>(
            "_Z17SetAmbientColoursP10RwRGBAReal");
        auto setDirectCol = s.fn<void (*)(float*)>(
            "_Z21SetDirectionalColoursP10RwRGBAReal");
        auto pedsCars = s.fn<VoidFFn>(
            "_Z36SetLightColoursForPedsCarsAndObjectsf");
        auto heat = s.fn<VoidFn>(
            "_Z37SetLightsForInfraredVisionHeatObjectsv");
        auto storeHeat = s.fn<VoidFn>(
            "_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv");
        auto restoreHeat = s.fn<VoidFn>(
            "_Z41RestoreLightsForInfraredVisionHeatObjectsv");
        auto infraredDef = s.fn<VoidFn>(
            "_Z40SetLightsForInfraredVisionDefaultObjectsv");
        auto night = s.fn<VoidFn>("_Z23SetLightsForNightVisionv");
        auto lightsDestroy = s.fn<void* (*)(void*)>(
            "_Z13LightsDestroyP7RpWorld");

        // Fabricated lights with real frames (AddExtra
        // updates the frame matrix/objects).
        auto frameCreate = s.fn<void* (*)()>("_Z13RwFrameCreatev");
        alignas(8) unsigned char amb[0x68] = {};
        alignas(8) unsigned char dir[0x68] = {};
        alignas(8) unsigned char extra[3][0x68] = {};
        void* frames[5];
        for (int i = 0; i < 5; ++i) frames[i] = frameCreate();
        o.retPtr(frames[0]);
        poke<void*>(amb, 8, frames[0]);
        poke<void*>(dir, 8, frames[1]);
        for (int i = 0; i < 3; ++i)
            poke<void*>(extra[i], 8, frames[2 + i]);
        void** pAmbient = s.data<void*>("pAmbient");
        void** pDirect = s.data<void*>("pDirect");
        void** pExtra = s.data<void*>("pExtraDirectionals");
        int32_t* numExtra = s.data<int32_t>(
            "NumExtraDirLightsInWorld");
        float* ambFrame = s.data<float>(
            "AmbientLightColourForFrame");
        float* ambPeds = s.data<float>(
            "AmbientLightColourForFrame_PedsCarsAndObjects");
        float* dirFrame = s.data<float>(
            "DirectionalLightColourForFrame");
        float* strengths = s.data<float>("LightStrengths");
        uint32_t* timerMs = s.data<uint32_t>(
            "_ZN6CTimer22m_snTimeInMillisecondsE");
        int32_t* currArea = s.data<int32_t>("_ZN5CGame8currAreaE");
        float* brightR = s.data<float>(
            "_ZN10CTimeCycle29m_BrightnessAddedToAmbientRedE");
        float* brightG = s.data<float>(
            "_ZN10CTimeCycle31m_BrightnessAddedToAmbientGreenE");
        float* brightB = s.data<float>(
            "_ZN10CTimeCycle30m_BrightnessAddedToAmbientBlueE");
        float* heatCol = s.data<float>(
            "_ZN12CPostEffects30m_fInfraredVisionHeatObjectColE");
        if (!pAmbient || !pDirect || !pExtra || !numExtra ||
            !ambFrame || !ambPeds || !dirFrame || !strengths ||
            !timerMs || !currArea || !brightR || !brightG ||
            !brightB || !heatCol || !frames[0])
            return o;
        *pAmbient = amb;
        *pDirect = dir;
        for (int i = 0; i < 3; ++i) pExtra[i] = extra[i];
        *numExtra = 0;
        float seedAmb[4] = {0.2f, 0.4f, 0.6f, 0.9f};
        float seedPeds[4] = {0.1f, 0.05f, 0.3f, 0.8f};
        float seedDir[4] = {0.7f, 0.5f, 0.25f, 0.7f};
        std::memcpy(ambFrame, seedAmb, 16);
        std::memcpy(ambPeds, seedPeds, 16);
        std::memcpy(dirFrame, seedDir, 16);
        strengths[0] = strengths[1] = strengths[2] = 0.0f;
        *brightR = 0.01f; *brightG = 0.02f; *brightB = 0.03f;
        float seedHeat[4] = {0.9f, 0.1f, 0.2f, 1.0f};
        std::memcpy(heatCol, seedHeat, 16);
        auto snap = [&](bool alpha) {
            // RGB (+alpha when deterministic), flags,
            // privateFlags for ambient/directional/extras.
            unsigned char* lights[5] = {amb, dir, extra[0],
                                        extra[1], extra[2]};
            for (auto* l : lights) {
                o.mem(l + 0x2C, alpha ? 16 : 12);
                o.ret(l[2]);
                o.ret(l[3]);
            }
            o.ret(*numExtra);
            for (int i = 0; i < 3; ++i) o.val(strengths[i]);
        };
        // Colour setters (alpha deterministic except
        // scorched stack colour: RGB-only snap there).
        scorched(nullptr, 0.35f); snap(false);
        unscorched(nullptr); snap(true);
        setAmbDir(0.5f); snap(true);
        *timerMs = 0x100; flashy(0.8f); snap(true);
        *timerMs = 0; flashy(0.8f); snap(true);
        *timerMs = 0x1FF; flashyMild(0.8f); snap(true);
        *timerMs = 0x200; flashyMild(0.8f); snap(true);
        bright(123.0f); snap(true);
        reset(); snap(true);
        deactivate(); snap(true);
        activate(); snap(true);
        for (int g : {0, 1, 3, 6, 7, 13}) {
            indicate(g); snap(true);
        }
        fullAmbient(); snap(true);
        setAmbient(); snap(true);
        float custom[4] = {0.11f, 0.22f, 0.33f, 0.44f};
        setAmbientCol(custom); snap(true);
        setDirectCol(custom); snap(true);
        *currArea = 0; pedsCars(0.5f); snap(true);
        *currArea = 2; pedsCars(0.1f); snap(true);
        heat(); snap(true);
        // Store/restore: seed file-static colours via a
        // prior setter, store, change, restore.
        setAmbDir(0.25f);
        storeHeat(); snap(true);
        night(); snap(true);
        restoreHeat(); snap(true);
        infraredDef(); snap(true);
        night(); snap(true);
        // Extra directionals: fill, weakest-reuse, remove.
        *currArea = 0; *numExtra = 0;
        addExtra(nullptr, 1, 0, 0, 0.5f, 0.2f, 0.1f);
        snap(false);
        o.mem((char*)frames[2] + 0x20, 0x40);
        addExtra(nullptr, 0, 1, 0, 0.9f, 0.1f, 0.1f);
        snap(false);
        addExtra(nullptr, 0, 0, 1, 0.6f, 0.6f, 0.6f);
        snap(false); // full outdoors: weakest (0.5) reused
        addExtra(nullptr, 1, 1, 0, 0.4f, 0.1f, 0.1f);
        snap(false); // weaker than all: no slot
        *currArea = 1; // indoors limit 3
        addExtra(nullptr, 1, 1, 0, 0.4f, 0.1f, 0.1f);
        snap(false);
        removeExtra(nullptr); snap(false);
        // LightsDestroy on a real world + real lights.
        struct BBox { V3 sup; V3 inf; };
        BBox bbox{{100, 100, 100}, {-100, -100, -100}};
        void* world = s.fn<void* (*)(void*)>(
            "_Z13RpWorldCreateP6RwBBox")(&bbox);
        o.retPtr(world);
        o.ret(lightsDestroy(nullptr) == nullptr);
        if (world) {
            auto lightCreate = s.fn<void* (*)(int32_t)>(
                "_Z13RpLightCreatei");
            auto addLight = s.fn<void* (*)(void*, void*)>(
                "_Z15RpWorldAddLightP7RpWorldP7RpLight");
            void* la = lightCreate(2);
            void* ld = lightCreate(1);
            void* le = lightCreate(1);
            o.retPtr(la); o.retPtr(ld); o.retPtr(le);
            if (la && ld && le) {
                // Batch36: link frames properly. Poking
                // frame+8 left lFrame (+0x10) zeroed, and
                // RpLightDestroy -> _rwObjectHasFrameRelease-
                // Frame (0x275D40) stores through lFrame
                // prev/next = null deref in LightsDestroy.
                auto setFrame = s.fn<void* (*)(void*, void*)>(
                    "_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
                setFrame(ld, frameCreate());
                setFrame(le, frameCreate());
                addLight(world, la);
                addLight(world, ld);
                addLight(world, le);
                *pAmbient = la; *pDirect = ld;
                pExtra[0] = le; pExtra[1] = nullptr;
                pExtra[2] = nullptr;
                o.ret(lightsDestroy(world) == world);
                o.retPtr(*pAmbient); o.retPtr(*pDirect);
                o.retPtr(pExtra[0]);
                // Second destroy: globals already null.
                o.ret(lightsDestroy(world) == world);
            }
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_lights");
}
} // namespace wave28_lights

// ================= pipe callbacks + GL light plugin (13) =========
namespace wave28_pipe {
using namespace wave28;
// RxPipelineNode privateData +0x28; private data
// {instanceDLandVA +0, instanceCB +8, reinstanceCB +0x10,
// lightingCB +0x18, renderCB +0x20}. RpLight plugin data
// (softSpotExponent, attenuation{3}) at registered offset.
DT_TEST(wave28, w28_pipe_callbacks,
        "_Z18_rpSkipBlendRenderb", "_Z21_rpSkipNonblendRenderb",
        "_Z37RxOpenGLAllInOneSetReinstanceCallBackP14RxPipelineNodePFiPvP10RwResEntryPK12RpMeshHeaderiPFiS1_P24RxOpenGLMeshInstanceDataiiEE",
        "_Z37RxOpenGLAllInOneGetReinstanceCallBackP14RxPipelineNode",
        "_Z35RxOpenGLAllInOneSetLightingCallBackP14RxPipelineNodePFvPvE",
        "_Z35RxOpenGLAllInOneGetLightingCallBackP14RxPipelineNode",
        "_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE",
        "_Z33RxOpenGLAllInOneGetRenderCallBackP14RxPipelineNode",
        "_Z26_rpOpenGLLightPluginAttachv",
        "_Z33RpOpenGLLightSetAttenuationParamsPvPK25RpOpenGLLightAttentuation",
        "_Z33RpOpenGLLightGetAttenuationParamsPKv",
        "_Z32RpOpenGLLightSetSoftSpotExponentPvf",
        "_Z32RpOpenGLLightGetSoftSpotExponentPKv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using SetCbFn = void (*)(void*, void*);
        using GetCbFn = void* (*)(void*);
        auto skipBlend = s.fn<void (*)(bool)>(
            "_Z18_rpSkipBlendRenderb");
        auto skipNonblend = s.fn<void (*)(bool)>(
            "_Z21_rpSkipNonblendRenderb");
        auto setReinst = s.fn<SetCbFn>(
            "_Z37RxOpenGLAllInOneSetReinstanceCallBackP14RxPipelineNodePFiPvP10RwResEntryPK12RpMeshHeaderiPFiS1_P24RxOpenGLMeshInstanceDataiiEE");
        auto getReinst = s.fn<GetCbFn>(
            "_Z37RxOpenGLAllInOneGetReinstanceCallBackP14RxPipelineNode");
        auto setLightCb = s.fn<SetCbFn>(
            "_Z35RxOpenGLAllInOneSetLightingCallBackP14RxPipelineNodePFvPvE");
        auto getLightCb = s.fn<GetCbFn>(
            "_Z35RxOpenGLAllInOneGetLightingCallBackP14RxPipelineNode");
        auto setRenderCb = s.fn<SetCbFn>(
            "_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE");
        auto getRenderCb = s.fn<GetCbFn>(
            "_Z33RxOpenGLAllInOneGetRenderCallBackP14RxPipelineNode");
        uint8_t* skipB = s.data<uint8_t>("skipBlendRender");
        uint8_t* skipN = s.data<uint8_t>("skipNonblendRender");
        if (!skipB || !skipN) return o;
        *skipB = 0; *skipN = 1;
        skipBlend(true); o.ret(*skipB); o.ret(*skipN);
        skipBlend(false); o.ret(*skipB);
        skipNonblend(true); o.ret(*skipN); // quirk: always clears
        *skipN = 1; skipNonblend(false); o.ret(*skipN);
        alignas(8) unsigned char node[0x40] = {};
        alignas(8) unsigned char priv[0x28] = {};
        poke<void*>(node, 0x28, priv);
        void* markers[3] = {(void*)&stubFn<11>,
                            (void*)&stubFn<12>,
                            (void*)&stubFn<13>};
        const void* table[3] = {markers[0], markers[1],
                                markers[2]};
        o.ret(ptrIndex(getReinst(node), table, 3));
        setReinst(node, markers[0]);
        setLightCb(node, markers[1]);
        setRenderCb(node, markers[2]);
        o.ret(ptrIndex(getReinst(node), table, 3));
        o.ret(ptrIndex(getLightCb(node), table, 3));
        o.ret(ptrIndex(getRenderCb(node), table, 3));
        o.ret(ptrIndex(at<void*>(priv, 0x10), table, 3));
        o.ret(ptrIndex(at<void*>(priv, 0x18), table, 3));
        o.ret(ptrIndex(at<void*>(priv, 0x20), table, 3));
        setReinst(node, nullptr);
        setLightCb(node, nullptr);
        setRenderCb(node, nullptr);
        o.retPtr(getReinst(node));
        o.retPtr(getLightCb(node));
        o.retPtr(getRenderCb(node));
        // OpenGL light plugin: attach, create soft-spot
        // light (constructor defaults), set/get params.
        auto attach = s.fn<int32_t (*)()>(
            "_Z26_rpOpenGLLightPluginAttachv");
        struct Atten { float c, l, q; };
        auto setAtten = s.fn<void (*)(void*, const Atten*)>(
            "_Z33RpOpenGLLightSetAttenuationParamsPvPK25RpOpenGLLightAttentuation");
        auto getAtten = s.fn<Atten (*)(const void*)>(
            "_Z33RpOpenGLLightGetAttenuationParamsPKv");
        auto setSoft = s.fn<void (*)(void*, float)>(
            "_Z32RpOpenGLLightSetSoftSpotExponentPvf");
        auto getSoft = s.fn<float (*)(const void*)>(
            "_Z32RpOpenGLLightGetSoftSpotExponentPKv");
        o.ret(attach());
        void* light = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(130);
        o.retPtr(light);
        if (light) {
            Atten a = getAtten(light);
            o.val(a.c); o.val(a.l); o.val(a.q);
            o.val(getSoft(light));
            Atten want{0.25f, 0.5f, 0.75f};
            setAtten(light, &want);
            a = getAtten(light);
            o.val(a.c); o.val(a.l); o.val(a.q);
            setSoft(light, 2.5f);
            o.val(getSoft(light));
            // Non-soft-spot: set ignored, get returns 0.
            at<uint8_t>(light, 1) = 1;
            setSoft(light, 9.0f);
            o.val(getSoft(light));
            at<uint8_t>(light, 1) = 130;
            o.val(getSoft(light));
        }
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_pipe_callbacks");
}
} // namespace wave28_pipe

// ================= default/platform pipelines (13) ===============
namespace wave28_worldpipe {
using namespace wave28;
// rwPipeGlobals at eng+kOffPipe: current atomic +0x50,
// sector +0x58, material +0x60; platform atomic +0x80,
// sector +0x88, material +0x90 (RpPipeWorld offsets).
DT_TEST(wave28, w28_worldpipe,
        "_Z31RpWorldSetDefaultSectorPipelineP10RxPipeline",
        "_Z26RpAtomicSetDefaultPipelineP10RxPipeline",
        "_Z28RpMaterialSetDefaultPipelineP10RxPipeline",
        "_Z21_rpWorldPipelineClosev", "_Z20_rpWorldPipelineOpenv",
        "_Z18_rpWorldPipeAttachv",
        "_Z26_rxWorldDevicePluginAttachv",
        "_Z34_rpCreatePlatformMaterialPipelinesv",
        "_Z35_rpDestroyPlatformMaterialPipelinesv",
        "_Z37_rpCreatePlatformWorldSectorPipelinesv",
        "_Z38_rpDestroyPlatformWorldSectorPipelinesv",
        "_Z32_rpCreatePlatformAtomicPipelinesv",
        "_Z33_rpDestroyPlatformAtomicPipelinesv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using BoolFn = int32_t (*)();
        using SetFn = void* (*)(void*);
        s.fn<BoolFn>("_Z19RpWorldPluginAttachv")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        moduleOpens(s);
        auto setSector = s.fn<SetFn>(
            "_Z31RpWorldSetDefaultSectorPipelineP10RxPipeline");
        auto setAtomic = s.fn<SetFn>(
            "_Z26RpAtomicSetDefaultPipelineP10RxPipeline");
        auto setMaterial = s.fn<SetFn>(
            "_Z28RpMaterialSetDefaultPipelineP10RxPipeline");
        auto pipeClose = s.fn<void (*)()>(
            "_Z21_rpWorldPipelineClosev");
        auto pipeOpen = s.fn<BoolFn>("_Z20_rpWorldPipelineOpenv");
        auto pipeAttach = s.fn<BoolFn>("_Z18_rpWorldPipeAttachv");
        auto deviceAttach = s.fn<BoolFn>(
            "_Z26_rxWorldDevicePluginAttachv");
        auto createMat = s.fn<BoolFn>(
            "_Z34_rpCreatePlatformMaterialPipelinesv");
        auto destroyMat = s.fn<void (*)()>(
            "_Z35_rpDestroyPlatformMaterialPipelinesv");
        auto createSector = s.fn<BoolFn>(
            "_Z37_rpCreatePlatformWorldSectorPipelinesv");
        auto destroySector = s.fn<void (*)()>(
            "_Z38_rpDestroyPlatformWorldSectorPipelinesv");
        auto createAtomic = s.fn<BoolFn>(
            "_Z32_rpCreatePlatformAtomicPipelinesv");
        auto destroyAtomic = s.fn<void (*)()>(
            "_Z33_rpDestroyPlatformAtomicPipelinesv");
        unsigned char* g = s.eng + kOffPipe;
        auto slot = [&](int off) { return at<void*>(g, off); };
        auto snapSlots = [&]() {
            for (int off : {0x50, 0x58, 0x60, 0x80, 0x88, 0x90})
                o.retPtr(slot(off));
            o.ret(slot(0x50) == slot(0x80));
            o.ret(slot(0x58) == slot(0x88));
            o.ret(slot(0x60) == slot(0x90));
        };
        // Default setters with marker pipelines.
        alignas(8) unsigned char fakeA[0x48] = {};
        alignas(8) unsigned char fakeB[0x48] = {};
        const void* table[2] = {fakeA, fakeB};
        poke<void*>(g, 0x80, fakeA);
        poke<void*>(g, 0x88, fakeB);
        poke<void*>(g, 0x90, fakeA);
        o.ret(ptrIndex(setAtomic(nullptr), table, 2));
        o.ret(ptrIndex(setSector(nullptr), table, 2));
        o.ret(ptrIndex(setMaterial(nullptr), table, 2));
        o.ret(ptrIndex(setAtomic(fakeB), table, 2));
        o.ret(ptrIndex(setSector(fakeA), table, 2));
        o.ret(ptrIndex(setMaterial(fakeB), table, 2));
        o.ret(ptrIndex(slot(0x50), table, 2));
        o.ret(ptrIndex(slot(0x58), table, 2));
        o.ret(ptrIndex(slot(0x60), table, 2));
        for (int off : {0x50, 0x58, 0x60, 0x80, 0x88, 0x90})
            poke<void*>(g, off, nullptr);
        // Batch36: record + seed the Rx heap. createSector
        // returned orig=1/rev=0 (rets@28); pipeline create/
        // lock/add-fragment/unlock all need _rxHeapGlobal,
        // whose state differed per side with no checkpoint.
        {
            void** heapSlot = s.data<void*>("_rxHeapGlobal");
            o.retPtr(heapSlot ? *heapSlot : nullptr);
            if (heapSlot && !*heapSlot) {
                *heapSlot = s.fn<void* (*)(uint32_t)>(
                    "_Z12RxHeapCreatej")(0x10000);
                o.retPtr(*heapSlot);
            } else {
                o.ret(-1);
            }
            if (heapSlot && *heapSlot)
                o.ret(at<int32_t>(*heapSlot, 0x28)); // dirty
            else
                o.ret(-1);
        }
        // Platform create/destroy per family.
        o.ret(createMat()); snapSlots();
        destroyMat(); snapSlots();
        o.ret(createSector()); snapSlots();
        destroySector(); snapSlots();
        o.ret(createAtomic()); snapSlots();
        destroyAtomic(); snapSlots();
        o.ret(deviceAttach());
        o.ret(pipeAttach());
        // Full open/close twice.
        o.ret(pipeOpen()); snapSlots();
        pipeClose(); snapSlots();
        o.ret(pipeOpen()); snapSlots();
        pipeClose(); snapSlots();
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_worldpipe");
}
} // namespace wave28_worldpipe

// ================= plugin attach (5) =============================
namespace wave28_plugin {
using namespace wave28;
DT_TEST(wave28, w28_plugin_attach,
        "_Z20PipelinePluginAttachv",
        "_Z13GetPipelineIDP8RpAtomic",
        "_Z13SetPipelineIDP8RpAtomicj",
        "_Z20NodeNamePluginAttachv",
        "_ZN9C2dEffect12PluginAttachEv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        using BoolFn = int32_t (*)();
        auto pipelineAttach = s.fn<BoolFn>(
            "_Z20PipelinePluginAttachv");
        auto getId = s.fn<uint32_t (*)(void*)>(
            "_Z13GetPipelineIDP8RpAtomic");
        auto setId = s.fn<uint32_t (*)(void*, uint32_t)>(
            "_Z13SetPipelineIDP8RpAtomicj");
        auto nodeNameAttach = s.fn<BoolFn>(
            "_Z20NodeNamePluginAttachv");
        auto effectAttach = s.fn<BoolFn>(
            "_ZN9C2dEffect12PluginAttachEv");
        o.ret(pipelineAttach());
        void* atomic = s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
        o.retPtr(atomic);
        if (atomic) {
            o.ret((int32_t)getId(atomic));
            o.ret((int32_t)setId(atomic, 0x12345678u));
            o.ret((int32_t)getId(atomic));
            o.ret((int32_t)setId(atomic, 0u));
            o.ret((int32_t)getId(atomic));
            void* atomic2 =
                s.fn<void* (*)()>("_Z14RpAtomicCreatev")();
            o.retPtr(atomic2);
            if (atomic2) o.ret((int32_t)getId(atomic2));
        }
        o.ret(nodeNameAttach());
        o.ret(effectAttach());
        // Re-attach: duplicate registration result is
        // part of the observable behaviour.
        o.ret(pipelineAttach());
        o.ret(nodeNameAttach());
        o.ret(effectAttach());
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_plugin_attach");
}
} // namespace wave28_plugin

// ================= module opens (5) ==============================
namespace wave28_opens {
using namespace wave28;
DT_TEST(wave28, w28_module_opens,
        "_ZL9WorldOpenPvii", "_ZL15WorldObjectOpenPvii",
        "_ZL9MatFXOpenPvii", "_ZL10UVAnimOpenPvii",
        "_ZL16MultiTextureOpenPvii") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        using BoolFn = int32_t (*)();
        s.fn<BoolFn>("_Z19RpWorldPluginAttachv")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        moduleOpens(s);
        auto worldOpen = s.fn<OpenFn>("_ZL9WorldOpenPvii");
        auto worldObjOpen = s.fn<OpenFn>(
            "_ZL15WorldObjectOpenPvii");
        auto matfxOpen = s.fn<OpenFn>("_ZL9MatFXOpenPvii");
        auto uvanimOpen = s.fn<OpenFn>("_ZL10UVAnimOpenPvii");
        auto multiOpen = s.fn<OpenFn>(
            "_ZL16MultiTextureOpenPvii");
        o.ret(worldOpen(s.eng, kOffWorld, 0x18) == s.eng);
        o.retPtr(at<void*>(s.eng, kOffWorld));
        o.ret(at<void*>(s.eng, kOffWorld + 8) ==
              s.eng + kOffWorld + 8);
        o.ret(at<void*>(s.eng, kOffWorld + 0x10) ==
              s.eng + kOffWorld + 8);
        o.ret(worldObjOpen(s.eng, kOffWorldObj, 0x10) == s.eng);
        o.retPtr(at<void*>(s.eng, kOffWorldObj));
        o.retPtr(at<void*>(s.eng, kOffWorldObj + 8));
        // Family opens: first call builds state, second
        // call exercises the instance-count path where
        // one exists.
        o.ret(matfxOpen(s.eng, 0, 0) == s.eng);
        o.ret(matfxOpen(s.eng, 0, 0) == s.eng);
        o.ret(uvanimOpen(s.eng, 0, 0) == s.eng);
        o.ret(uvanimOpen(s.eng, 0, 0) == s.eng);
        o.ret(multiOpen(s.eng, 0, 0) == s.eng);
        o.ret(multiOpen(s.eng, 0, 0) == s.eng);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_module_opens");
}
} // namespace wave28_opens

// ================= emu debug/backlight/list (6) ==================
namespace wave28_emu {
using namespace wave28;
// EmuShader {programFlags +0xC, nextShader +0x18};
// ShaderCloset[256] static array. Debug setters call
// RecompileShaders, which walks the (seeded-empty)
// closet.
DT_TEST(wave28, w28_emu_state,
        "_Z24emu_DebugLightingEnabledh",
        "_Z25emu_DebugTexturingEnabledh",
        "_Z25emu_DebugAlphaTestEnabledh",
        "_Z24emu_LightingSetBackLighth",
        "_Z21emu_ShaderListGetListPj") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        void** closet = s.data<void*>(
            "_ZN9EmuShader12ShaderClosetE");
        if (!closet) return o;
        for (int i = 0; i < 256; ++i) closet[i] = nullptr;
        using SetFn = void (*)(uint8_t);
        auto dbgLight = s.fn<SetFn>(
            "_Z24emu_DebugLightingEnabledh");
        auto dbgTex = s.fn<SetFn>(
            "_Z25emu_DebugTexturingEnabledh");
        auto dbgAlpha = s.fn<SetFn>(
            "_Z25emu_DebugAlphaTestEnabledh");
        auto backLight = s.fn<SetFn>(
            "_Z24emu_LightingSetBackLighth");
        auto listGet = s.fn<uint32_t* (*)(uint32_t*)>(
            "_Z21emu_ShaderListGetListPj");
        const char* names[3] = {"debug_Lighting",
                                "debug_Texturing",
                                "debug_AlphaTest"};
        SetFn setters[3] = {dbgLight, dbgTex, dbgAlpha};
        for (int i = 0; i < 3; ++i) {
            uint8_t* slot = s.data<uint8_t>(names[i]);
            if (!slot) return o;
            for (uint8_t v : {(uint8_t)0, (uint8_t)1,
                              (uint8_t)2, (uint8_t)255}) {
                setters[i](v);
                o.ret(*slot);
            }
            *slot = 1;
        }
        uint32_t* flags = s.data<uint32_t>("curShaderStateFlags");
        if (!flags) return o;
        for (uint32_t seed : {0u, 0x1000u, 0xFFFFFFFFu}) {
            *flags = seed;
            backLight(0);
            o.ret((int32_t)*flags);
            backLight(1);
            o.ret((int32_t)*flags);
            backLight(2);
            o.ret((int32_t)*flags);
        }
        // Shader list: empty, then seeded buckets.
        uint32_t count = 999;
        uint32_t* list = listGet(&count);
        o.ret((int32_t)count);
        o.retPtr(list);
        std::free(list);
        alignas(8) unsigned char nodes[4][0x20] = {};
        uint32_t want[4] = {0x102, 0x202, 0x103, 0x7FF};
        for (int i = 0; i < 4; ++i)
            poke<uint32_t>(nodes[i], 0xC, want[i]);
        poke<void*>(nodes[0], 0x18, nodes[1]);
        poke<void*>(nodes[2], 0x18, nullptr);
        poke<void*>(nodes[3], 0x18, nullptr);
        closet[2] = nodes[0];
        closet[3] = nodes[2];
        closet[255] = nodes[3];
        count = 999;
        list = listGet(&count);
        o.ret((int32_t)count);
        o.retPtr(list);
        if (list && count <= 16)
            for (uint32_t i = 0; i < count; ++i)
                o.ret((int32_t)list[i]);
        std::free(list);
        for (int i = 0; i < 256; ++i) closet[i] = nullptr;
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_emu_state");
}
} // namespace wave28_emu

// ================= emu shader cur source (1) =====================
namespace wave28_cursource {
using namespace wave28;
// Assigned path rebuilds sources via RQShader::BuildSource.
// NOTE: rev side has the known pixelSrc/vertexSrc dedupe
// conflict (RQES2ShaderBuilderFree.h): if that is still
// unfixed at run time this case fails on the rev side
// alone, which is the honest A/B result; it is isolated
// in its own case so it cannot block other claims.
DT_TEST(wave28, w28_emu_cursource,
        "_Z22emu_ShaderGetCurSourcePcS_") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        auto getCur = s.fn<void (*)(char*, char*)>(
            "_Z22emu_ShaderGetCurSourcePcS_");
        void** assigned = s.data<void*>("curAssignedShader");
        uint8_t* caps = s.data<uint8_t>("RQCaps");
        int32_t* maxBones = s.data<int32_t>("RQMaxBones");
        if (!assigned || !caps || !maxBones) return o;
        for (int i = 0; i < 16; ++i) caps[i] = 0;
        *maxBones = 64;
        static char pbuf[16384];
        static char vbuf[16384];
        *assigned = nullptr;
        std::memset(pbuf, 0x5A, sizeof pbuf);
        std::memset(vbuf, 0x5A, sizeof vbuf);
        getCur(pbuf, vbuf);
        o.ret((int32_t)std::strlen(pbuf));
        o.mem(pbuf, std::strlen(pbuf));
        o.ret((int32_t)std::strlen(vbuf));
        o.mem(vbuf, std::strlen(vbuf));
        alignas(8) unsigned char fake[0x20] = {};
        for (uint32_t flag : {0u, 0x42u, 0x2u}) {
            poke<uint32_t>(fake, 0xC, flag);
            *assigned = fake;
            std::memset(pbuf, 0, sizeof pbuf);
            std::memset(vbuf, 0, sizeof vbuf);
            getCur(pbuf, vbuf);
            o.ret((int32_t)std::strlen(pbuf));
            o.mem(pbuf, std::strlen(pbuf));
            o.ret((int32_t)std::strlen(vbuf));
            o.mem(vbuf, std::strlen(vbuf));
        }
        *assigned = nullptr;
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_emu_cursource");
}
} // namespace wave28_cursource

// ================= geometry/native (10) ==========================
namespace wave28_geom {
using namespace wave28;
// RpGeometry 0xA8 {flags +0x10, numTriangles +0x18,
// numVertices +0x1C, numMorphTargets +0x20,
// numTexCoordSets +0x24, materials +0x28, numMaterials
// +0x30, matListSpace +0x34, triangles +0x38, preLitLum
// +0x40, texCoords +0x48, morphTarget +0xA0};
// RpTriangle 8 {vertIndex[3] u16, matIndex i16 +6};
// RpMorphTarget 0x28 {boundingSphere +8, verts +0x18,
// normals +0x20}; RpSkin {vertexMaps +0x18: maxWeights
// +0, matrixIndices +8, matrixWeights +0x10};
// _rpGeometryStreamBuilder 0x28 {type +0, desc +4:
// normalized byte +5, count +8, stride +0xC, offset
// +0x10, format +0x14, buffer +0x18, ownsBuffer +0x20};
// streams OSArray {numAlloced +0, numEntries +4,
// dataPtr +8}.
uint16_t g_sortMap[64];
int32_t g_sortNum = -1;
int32_t g_sortCalls = 0;
void sortCb(const void*, void*, uint16_t* map, uint16_t num) {
    ++g_sortCalls;
    g_sortNum = num;
    for (int i = 0; i < num && i < 64; ++i) g_sortMap[i] = map[i];
}
DT_TEST(wave28, w28_geometry_native,
        "_Z27RpGeometryIsCorrectlySortedPK10RpGeometryPi",
        "_Z24RpGeometrySortByMaterialPK10RpGeometryPFvS1_PS_PttE",
        "_Z14RegisterStream21RQVertexAttributeTypej23RQVertexAttributeFormatbjPvb",
        "_Z27_rpGeometryNeedsPreciseSkinPK10RpGeometryP6RpSkin",
        "_Z22_rpGeometryNativeWriteP8RwStreamPK10RpGeometry",
        "_Z21_rpGeometryNativeSizePK10RpGeometry",
        "_Z25_rpWorldSectorNativeWriteP8RwStreamPK13RpWorldSector",
        "_Z24_rpWorldSectorNativeReadP8RwStreamP13RpWorldSector",
        "_Z24_rpWorldSectorNativeSizePK13RpWorldSector",
        "_ZNK24_rpGeometryStreamBuilder15WriteStreamInfoEP8RwStream") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        // World + skin prerequisites (wave24 pattern).
        s.fn<int32_t (*)()>("_Z19RpWorldPluginAttachv")();
        s.fn<int32_t (*)()>("_Z19RpHAnimPluginAttachv")();
        s.fn<OpenFn>("_ZL8AnimOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9HAnimOpenPvii")(s.eng, 0, 0);
        s.fn<int32_t (*)()>("RpSkinPluginAttach")();
        openModule(s, "_Z21_rwRenderPipelineOpenPvii", kOffPipe,
                   0x98);
        s.fn<OpenFn>("_ZL8SkinOpenPvii")(s.eng, 0, 0);
        s.fn<OpenFn>("_ZL9WorldOpenPvii")(s.eng, kOffWorld, 0x18);
        s.fn<OpenFn>("_ZL15WorldObjectOpenPvii")(
            s.eng, kOffWorldObj, 0x10);
        moduleOpens(s);
        using IsSortedFn = const void* (*)(const void*,
                                           int32_t*);
        auto isSorted = s.fn<IsSortedFn>(
            "_Z27RpGeometryIsCorrectlySortedPK10RpGeometryPi");
        auto sortByMat = s.fn<void* (*)(const void*, void*)>(
            "_Z24RpGeometrySortByMaterialPK10RpGeometryPFvS1_PS_PttE");
        auto registerStream = s.fn<void (*)(
            int32_t, uint32_t, int32_t, bool, uint32_t, void*,
            bool)>(
            "_Z14RegisterStream21RQVertexAttributeTypej23RQVertexAttributeFormatbjPvb");
        auto needsSkin = s.fn<bool (*)(const void*, void*)>(
            "_Z27_rpGeometryNeedsPreciseSkinPK10RpGeometryP6RpSkin");
        auto nativeWrite = s.fn<void* (*)(void*, const void*)>(
            "_Z22_rpGeometryNativeWriteP8RwStreamPK10RpGeometry");
        auto nativeSize = s.fn<int32_t (*)(const void*)>(
            "_Z21_rpGeometryNativeSizePK10RpGeometry");
        auto sectorWrite = s.fn<void* (*)(void*, const void*)>(
            "_Z25_rpWorldSectorNativeWriteP8RwStreamPK13RpWorldSector");
        auto sectorRead = s.fn<void* (*)(void*, void*)>(
            "_Z24_rpWorldSectorNativeReadP8RwStreamP13RpWorldSector");
        auto sectorSize = s.fn<int32_t (*)(const void*)>(
            "_Z24_rpWorldSectorNativeSizePK13RpWorldSector");
        auto writeInfo = s.fn<bool (*)(const void*, void*)>(
            "_ZNK24_rpGeometryStreamBuilder15WriteStreamInfoEP8RwStream");

        // --- IsCorrectlySorted ---
        alignas(8) unsigned char geom[0x400] = {};
        struct Tri { uint16_t v[3]; int16_t m; };
        Tri tris[2] = {{{0, 1, 2}, 1}, {{2, 3, 0}, 0}};
        poke<uint32_t>(geom, 0x10, 0);
        poke<int32_t>(geom, 0x18, 2);
        poke<int32_t>(geom, 0x1C, 4);
        poke<int32_t>(geom, 0x30, 2);
        poke<void*>(geom, 0x38, tris);
        int32_t result = -7;
        o.ret(isSorted(geom, &result) == geom);
        o.ret(result); // ranges 4+3 > 4: unsorted
        tris[0] = {{0, 1, 1}, 0};
        tris[1] = {{2, 3, 3}, 1};
        result = -7;
        o.ret(isSorted(geom, &result) == geom);
        o.ret(result); // ranges 2+2 <= 4: sorted
        poke<uint32_t>(geom, 0x10, 0x1000000u); // native: skip
        tris[0] = {{0, 1, 2}, 1};
        result = -7;
        o.ret(isSorted(geom, &result) == geom);
        o.ret(result);

        // --- SortByMaterial ---
        // Real materials so material-list copy refcounts.
        void* mat0 = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        void* mat1 = s.fn<void* (*)()>("_Z16RpMaterialCreatev")();
        o.retPtr(mat0); o.retPtr(mat1);
        alignas(8) unsigned char src[0x400] = {};
        float verts[4][3] = {{0, 0, 0}, {1, 0, 0},
                             {1, 1, 0}, {0, 1, 0}};
        float normals[4][3] = {{0, 0, 1}, {0, 0, 1},
                               {0, 0, 1}, {0, 0, 1}};
        float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        uint8_t prelit[4][4] = {{10, 20, 30, 255},
                                {40, 50, 60, 255},
                                {70, 80, 90, 255},
                                {100, 110, 120, 255}};
        Tri stris[2] = {{{0, 1, 2}, 1}, {{2, 3, 0}, 0}};
        alignas(8) unsigned char morph[0x28] = {};
        poke<void*>(morph, 0x18, verts);
        poke<void*>(morph, 0x20, normals);
        void* mats[2] = {mat0, mat1};
        poke<uint32_t>(src, 0x10, 4 | 8 | 16);
        poke<int32_t>(src, 0x18, 2);
        poke<int32_t>(src, 0x1C, 4);
        poke<int32_t>(src, 0x20, 1);
        poke<int32_t>(src, 0x24, 1);
        poke<void*>(src, 0x28, mats);
        poke<int32_t>(src, 0x30, 2);
        poke<int32_t>(src, 0x34, 2);
        poke<void*>(src, 0x38, stris);
        poke<void*>(src, 0x40, prelit);
        poke<void*>(src, 0x48, uvs);
        poke<void*>(src, 0xA0, morph);
        g_sortCalls = 0; g_sortNum = -1;
        void* sorted = sortByMat(src, (void*)&sortCb);
        o.retPtr(sorted);
        o.ret(g_sortCalls);
        o.ret(g_sortNum);
        for (int i = 0; i < g_sortNum && i < 64; ++i)
            o.ret(g_sortMap[i]);
        if (sorted) {
            unsigned char* g = (unsigned char*)sorted;
            o.ret((int32_t)at<uint32_t>(g, 0x10));
            o.ret(at<int32_t>(g, 0x18));
            o.ret(at<int32_t>(g, 0x1C));
            o.ret(at<int32_t>(g, 0x20));
            o.ret(at<int32_t>(g, 0x24));
            o.ret(at<int32_t>(g, 0x30));
            const void* mtable[2] = {mat0, mat1};
            void** gmats = at<void**>(g, 0x28);
            o.retPtr(gmats);
            if (gmats) {
                o.ret(ptrIndex(gmats[0], mtable, 2));
                o.ret(ptrIndex(gmats[1], mtable, 2));
            }
            Tri* gtris = at<Tri*>(g, 0x38);
            o.retPtr(gtris);
            if (gtris) o.mem(gtris, sizeof stris);
            unsigned char* gmorph = at<unsigned char*>(g, 0xA0);
            o.retPtr(gmorph);
            if (gmorph) {
                o.mem(gmorph + 8, 16); // bounding sphere
                float* gv = at<float*>(gmorph, 0x18);
                float* gn = at<float*>(gmorph, 0x20);
                o.retPtr(gv); o.retPtr(gn);
                if (gv) o.mem(gv, sizeof verts);
                if (gn) o.mem(gn, sizeof normals);
            }
            void* guv = at<void*>(g, 0x48);
            o.retPtr(guv);
            if (guv) o.mem(guv, sizeof uvs);
            void* gpre = at<void*>(g, 0x40);
            o.retPtr(gpre);
            if (gpre) o.mem(gpre, sizeof prelit);
        }

        // --- RegisterStream / WriteStreamInfo ---
        unsigned char* streams = s.data<unsigned char>("streams");
        o.retPtr(streams);
        if (streams) {
            poke<uint32_t>(streams, 4, 0); // numEntries
            alignas(8) unsigned char bufA[16] = {};
            alignas(8) unsigned char bufB[16] = {};
            const void* btable[2] = {bufA, bufB};
            registerStream(0, 3, 0, false, 12, bufA, false);
            registerStream(1, 2, 3, true, 4, bufB, true);
            o.ret((int32_t)at<uint32_t>(streams, 4));
            unsigned char* entries =
                at<unsigned char*>(streams, 8);
            o.retPtr(entries);
            if (entries) {
                for (int i = 0; i < 2; ++i) {
                    unsigned char* en = entries + i * 0x28;
                    o.ret(at<int32_t>(en, 0));
                    o.ret(en[5]);
                    o.ret(at<int32_t>(en, 8));
                    o.ret(at<int32_t>(en, 0xC));
                    o.ret(at<int32_t>(en, 0x10));
                    o.ret(at<int32_t>(en, 0x14));
                    o.ret(ptrIndex(at<void*>(en, 0x18),
                                   btable, 2));
                    o.ret(en[0x20]);
                }
            }
            poke<uint32_t>(streams, 4, 0);
        }
        alignas(8) unsigned char builder[0x28] = {};
        poke<int32_t>(builder, 0, 2);
        builder[5] = 1;
        poke<int32_t>(builder, 8, 3);
        poke<int32_t>(builder, 0xC, 4);
        poke<int32_t>(builder, 0x10, 24);
        poke<int32_t>(builder, 0x14, 1);
        void* stream = memStreamWrite(s);
        o.retPtr(stream);
        if (stream) {
            o.ret(writeInfo(builder, stream));
            outStream(o, s, stream);
        }

        // --- NeedsPreciseSkin / NativeSize / NativeWrite ---
        int32_t* skinGlobals = s.data<int32_t>("_rpSkinGlobals");
        o.retPtr(skinGlobals);
        int32_t geomSkinOff =
            skinGlobals ? skinGlobals[2] : -1;
        o.ret(geomSkinOff > 0);
        alignas(8) unsigned char skin[0x68] = {};
        float weights[4][4] = {{0.5f, 0.3f, 0.15f, 0.05f},
                               {0.4f, 0.3f, 0.2f, 0.1f},
                               {0.7f, 0.2f, 0.1f, 0.0f},
                               {0.25f, 0.25f, 0.25f, 0.25f}};
        uint32_t indices[4] = {0x03020100u, 0x07060504u,
                               0x0B0A0908u, 0x0F0E0D0Cu};
        poke<uint32_t>(skin, 0x18, 4); // maxWeights
        poke<void*>(skin, 0x20, indices);
        poke<void*>(skin, 0x28, weights);
        alignas(8) unsigned char ngeom[0x400] = {};
        alignas(8) unsigned char nmorph[0x28] = {};
        poke<void*>(nmorph, 0x18, verts);
        poke<void*>(nmorph, 0x20, normals);
        poke<uint32_t>(ngeom, 0x10,
                       0x1000000u | 4 | 8 | 16);
        poke<int32_t>(ngeom, 0x18, 2);
        poke<int32_t>(ngeom, 0x1C, 4);
        poke<int32_t>(ngeom, 0x20, 1);
        poke<int32_t>(ngeom, 0x24, 1);
        poke<void*>(ngeom, 0x40, prelit);
        poke<void*>(ngeom, 0x48, uvs);
        poke<void*>(ngeom, 0xA0, nmorph);
        if (geomSkinOff > 0 && geomSkinOff < 0x3F0)
            poke<void*>(ngeom, geomSkinOff, skin);
        o.ret(needsSkin(ngeom, skin)); // w3 max 0.25: precise
        float savedW = weights[3][3];
        weights[3][3] = 0.01f;
        weights[1][3] = 0.01f;
        o.ret(needsSkin(ngeom, skin)); // below 0.07
        poke<uint32_t>(skin, 0x18, 3);
        weights[3][3] = savedW;
        o.ret(needsSkin(ngeom, skin)); // gate maxWeights != 4
        poke<uint32_t>(skin, 0x18, 4);
        o.ret(nativeSize(ngeom));
        // Precise-UV variant charges float texcoords.
        float bigUvs[4][2] = {{100.0f, 0}, {0, 0}, {0, 0},
                              {0, 0}};
        poke<void*>(ngeom, 0x48, bigUvs);
        o.ret(nativeSize(ngeom));
        poke<void*>(ngeom, 0x48, uvs);
        // Non-native: size 0, write untouched.
        poke<uint32_t>(ngeom, 0x10, 4 | 8 | 16);
        o.ret(nativeSize(ngeom));
        stream = memStreamWrite(s);
        if (stream) {
            o.ret(nativeWrite(stream, ngeom) == stream);
            outStream(o, s, stream);
        }
        // Native write with skin (precise weights).
        poke<uint32_t>(ngeom, 0x10,
                       0x1000000u | 4 | 8 | 16);
        stream = memStreamWrite(s);
        if (stream) {
            o.ret(nativeWrite(stream, ngeom) == stream);
            outStream(o, s, stream);
        }
        // Native write without skin, packed UVs.
        if (geomSkinOff > 0 && geomSkinOff < 0x3F0)
            poke<void*>(ngeom, geomSkinOff, nullptr);
        stream = memStreamWrite(s);
        if (stream) {
            o.ret(nativeWrite(stream, ngeom) == stream);
            outStream(o, s, stream);
        }
        o.ret(nativeSize(ngeom));

        // --- Sector native trio ---
        alignas(8) unsigned char sector[0x200] = {};
        stream = memStreamWrite(s);
        if (stream) {
            o.ret(sectorWrite(stream, sector) == stream);
            o.ret((int32_t)streamPos(stream));
            outStream(o, s, stream);
        }
        o.ret(sectorRead(nullptr, sector) == sector);
        o.ret(sectorSize(sector));
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_geometry_native");
}
} // namespace wave28_geom

// ================= camera size/destroy (2) =======================
namespace wave28_camera {
using namespace wave28;
// RwCamera {frame +8, projectionType +0x28, frameBuffer
// +0x80, zBuffer +0x88, viewWindow +0x90, near +0xA8,
// far +0xAC}; RwRaster {parent +0, width +0x18,
// height +0x1C}; RwRect {w +8, h +0xC}; RsGlobal
// {maximumWidth +8, maximumHeight +0xC}. Video mode via
// device fpSystem (eng+0x20): req 10 = current mode,
// req 6 = mode info {w,h,depth,flags}.
int32_t g_modeW = 800, g_modeH = 600, g_modeFlags = 0;
int32_t modeSysStub(int32_t req, void* out, void*, int32_t) {
    g_log.push_back({100 + req, 0, 0, 0, 0});
    if (req == 10) {
        if (out) *static_cast<int32_t*>(out) = 3;
        return 1;
    }
    if (req == 6) {
        int32_t* m = static_cast<int32_t*>(out);
        m[0] = g_modeW; m[1] = g_modeH; m[2] = 32;
        m[3] = g_modeFlags;
        return 1;
    }
    return 0;
}
DT_TEST(wave28, w28_camera,
        "_Z10CameraSizeP8RwCameraP6RwRectff",
        "_Z13CameraDestroyP8RwCamera") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        poke<void*>(s.eng, 0x20, (void*)&modeSysStub);
        auto cameraSize = s.fn<void (*)(void*, void*, float,
                                        float)>(
            "_Z10CameraSizeP8RwCameraP6RwRectff");
        auto cameraDestroy = s.fn<void (*)(void*)>(
            "_Z13CameraDestroyP8RwCamera");
        unsigned char* rs = s.data<unsigned char>("RsGlobal");
        if (!rs) return o;
        void* camera = s.fn<void* (*)()>("_Z14RwCameraCreatev")();
        void* frame = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
        using RasterCreateFn = void* (*)(int32_t, int32_t,
                                         int32_t, int32_t);
        auto rasterCreate = s.fn<RasterCreateFn>(
            "_Z14RwRasterCreateiiii");
        void* fb = rasterCreate(64, 64, 32, 5);
        void* zb = rasterCreate(64, 64, 32, 5);
        void* parent = rasterCreate(128, 128, 32, 5);
        o.retPtr(camera); o.retPtr(frame); o.retPtr(fb);
        o.retPtr(zb); o.retPtr(parent);
        if (!camera || !fb || !zb || !parent) return o;
        // batch37: link via SetFrame, not a bare poke at +8.
        // CameraDestroy (orig 0x6F80E8) calls
        // _rwObjectHasFrameSetFrame(camera,nullptr), whose
        // release walks lFrame+0x10; a poked frame leaves
        // lFrame zero -> store through null (same pattern
        // as w28_lights, batch36).
        s.fn<void* (*)(void*, void*)>(
            "_Z25_rwObjectHasFrameSetFramePvP7RwFrame")(camera,
                                                       frame);
        poke<void*>(camera, 0x80, fb);
        poke<void*>(camera, 0x88, zb);
        poke<void*>(fb, 0, parent);
        poke<void*>(zb, 0, zb); // self-parent quirk
        auto snap = [&]() {
            o.ret(at<int32_t>(fb, 0x18));
            o.ret(at<int32_t>(fb, 0x1C));
            o.ret(at<int32_t>(zb, 0x18));
            o.ret(at<int32_t>(zb, 0x1C));
            o.val(at<float>(camera, 0x90));
            o.val(at<float>(camera, 0x94));
            o.ret(at<int32_t>(rs, 8));
            o.ret(at<int32_t>(rs, 0xC));
        };
        cameraSize(nullptr, nullptr, 0.7f, 1.3333334f);
        snap();
        struct Rect { int32_t x, y, w, h; };
        Rect rect{0, 0, 800, 600};
        g_modeFlags = 0;
        cameraSize(camera, &rect, 0.7f, 1.3333334f);
        snap();
        rect = {0, 0, 600, 800};
        cameraSize(camera, &rect, 0.7f, 0.75f);
        snap();
        rect = {0, 0, 512, 512};
        cameraSize(camera, &rect, 0.5f, 1.0f);
        snap();
        // Null rect, flags&1 clear: keep frameBuffer size.
        cameraSize(camera, nullptr, 0.5f, 1.0f);
        snap();
        // Null rect, flags&1 set: video-mode size.
        g_modeFlags = 1; g_modeW = 1024; g_modeH = 768;
        cameraSize(camera, nullptr, 0.7f, 1.3333334f);
        snap();
        g_modeFlags = 0;
        // Destroy: frame + fb + parent + zb (self-parent
        // not double-destroyed) + camera; log ids record
        // the raster-destroy device calls.
        cameraDestroy(nullptr);
        o.ret((int32_t)g_log.size());
        cameraDestroy(camera);
        o.ret((int32_t)g_log.size());
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_camera");
}
} // namespace wave28_camera

// ================= shadow camera (6) =============================
namespace wave28_shadowcam {
using namespace wave28;
// CShadowCamera {m_pShadowCamera +0, m_pShadowTexture
// +8}; texture filter byte +0x60, addressing +0x61.
DT_TEST(wave28, w28_shadow_camera,
        "_ZN13CShadowCamera7DestroyEv",
        "_ZN13CShadowCamera6CreateEi",
        "_ZN13CShadowCamera13ReInitRastersEv",
        "_ZN13CShadowCamera10SetFrustumEf",
        "_ZN13CShadowCamera8SetLightEP7RpLight",
        "_ZN13CShadowCamera9SetCenterEP5RwV3d") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        auto destroy = s.fn<void (*)(void*)>(
            "_ZN13CShadowCamera7DestroyEv");
        auto create = s.fn<void* (*)(void*, int32_t)>(
            "_ZN13CShadowCamera6CreateEi");
        auto reinit = s.fn<void (*)(void*)>(
            "_ZN13CShadowCamera13ReInitRastersEv");
        auto setFrustum = s.fn<void* (*)(void*, float)>(
            "_ZN13CShadowCamera10SetFrustumEf");
        auto setLight = s.fn<void* (*)(void*, void*)>(
            "_ZN13CShadowCamera8SetLightEP7RpLight");
        auto setCenter = s.fn<void* (*)(void*, float*)>(
            "_ZN13CShadowCamera9SetCenterEP5RwV3d");
        alignas(8) unsigned char sc[0x10] = {};
        destroy(sc);
        o.retPtr(at<void*>(sc, 0));
        o.retPtr(at<void*>(sc, 8));
        void* cam = create(sc, 4); // 16x16 raster
        o.retPtr(cam);
        o.ret(cam == at<void*>(sc, 0));
        unsigned char* texture = at<unsigned char*>(sc, 8);
        o.retPtr(texture);
        auto snapCam = [&]() {
            unsigned char* camera = at<unsigned char*>(sc, 0);
            unsigned char* tex = at<unsigned char*>(sc, 8);
            o.retPtr(camera); o.retPtr(tex);
            if (camera) {
                o.ret(at<int32_t>(camera, 0x28));
                o.val(at<float>(camera, 0x90));
                o.val(at<float>(camera, 0x94));
                o.val(at<float>(camera, 0xA8));
                o.val(at<float>(camera, 0xAC));
                unsigned char* raster =
                    at<unsigned char*>(camera, 0x80);
                o.retPtr(raster);
                if (raster) {
                    o.ret(at<int32_t>(raster, 0x18));
                    o.ret(at<int32_t>(raster, 0x1C));
                    o.ret(at<int32_t>(raster, 0x20));
                    o.ret(raster[0x2C]);
                }
                unsigned char* frame =
                    at<unsigned char*>(camera, 8);
                o.retPtr(frame);
                if (frame) o.mem(frame + 0x20, 0x40);
            }
            if (tex) {
                o.ret(tex[0x60]);
                o.ret(tex[0x61]);
                o.retPtr(at<void*>(tex, 0));
            }
        };
        snapCam();
        o.ret(setFrustum(sc, 10.0f) == at<void*>(sc, 0));
        snapCam();
        // Light with a real frame, rotated matrix.
        void* light = s.fn<void* (*)(int32_t)>(
            "_Z13RpLightCreatei")(1);
        void* lframe = s.fn<void* (*)()>("_Z13RwFrameCreatev")();
        o.retPtr(light); o.retPtr(lframe);
        if (light && lframe) {
            poke<void*>(light, 8, lframe);
            float m[12] = {0, 1, 0, 0, -1, 0, 0, 0,
                           0, 0, 1, 0};
            std::memcpy((unsigned char*)lframe + 0x20, m,
                        sizeof m);
            float pos[3] = {5, 6, 7};
            std::memcpy((unsigned char*)lframe + 0x50, pos,
                        sizeof pos);
            o.ret(setLight(sc, light) == at<void*>(sc, 0));
            snapCam();
        }
        float center[3] = {10, 20, 30};
        o.ret(setCenter(sc, center) == at<void*>(sc, 0));
        snapCam();
        reinit(sc);
        snapCam();
        destroy(sc);
        o.retPtr(at<void*>(sc, 0));
        o.retPtr(at<void*>(sc, 8));
        destroy(sc);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_shadow_camera");
}
} // namespace wave28_shadowcam

// ================= real-time shadow (6) ==========================
namespace wave28_rts {
using namespace wave28;
// CRealTimeShadow {m_pPhysical +0, m_usedThisFrame +8,
// m_fadeVal +9, m_ShadowCamera +0x10, m_bAAResample
// +0x18, m_nNumBlurPass +0x1C, m_bGradientDistDisappear
// +0x20, m_rpObjectType +0x24, m_pDirectionalLight
// +0x28, spheres +0x30/+0x40}. Type 2 = 16x16 raster.
DT_TEST(wave28, w28_realtime_shadow,
        "_ZN15CRealTimeShadowD1Ev", "_ZN15CRealTimeShadowD2Ev",
        "_ZN15CRealTimeShadow7DestroyEv",
        "_ZN15CRealTimeShadow6CreateEibib",
        "_ZN15CRealTimeShadow18SetLightPropertiesEffb",
        "_ZN15CRealTimeShadow18GetShadowRwTextureEv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        auto d1 = s.fn<void (*)(void*)>(
            "_ZN15CRealTimeShadowD1Ev");
        auto d2 = s.fn<void (*)(void*)>(
            "_ZN15CRealTimeShadowD2Ev");
        auto destroy = s.fn<void (*)(void*)>(
            "_ZN15CRealTimeShadow7DestroyEv");
        auto create = s.fn<bool (*)(void*, int32_t, bool,
                                    int32_t, bool)>(
            "_ZN15CRealTimeShadow6CreateEibib");
        auto setProps = s.fn<void* (*)(void*, float, float,
                                       bool)>(
            "_ZN15CRealTimeShadow18SetLightPropertiesEffb");
        auto getTex = s.fn<void* (*)(void*)>(
            "_ZN15CRealTimeShadow18GetShadowRwTextureEv");
        auto snap = [&](unsigned char* rts) {
            o.retPtr(at<void*>(rts, 0));
            o.ret(rts[8]); o.ret(rts[9]);
            unsigned char* sc = at<unsigned char*>(rts, 0x10);
            o.retPtr(sc);
            if (sc) {
                o.retPtr(at<void*>(sc, 0));
                o.retPtr(at<void*>(sc, 8));
                unsigned char* camera =
                    at<unsigned char*>(sc, 0);
                if (camera) {
                    unsigned char* raster =
                        at<unsigned char*>(camera, 0x80);
                    o.retPtr(raster);
                    if (raster) {
                        o.ret(at<int32_t>(raster, 0x18));
                        o.ret(at<int32_t>(raster, 0x1C));
                    }
                    unsigned char* frame =
                        at<unsigned char*>(camera, 8);
                    o.retPtr(frame);
                    if (frame) o.mem(frame + 0x20, 0x40);
                }
            }
            o.ret(at<int32_t>(rts, 0x18));
            o.ret(at<int32_t>(rts, 0x1C));
            o.ret(at<int32_t>(rts, 0x20));
            o.ret(at<int32_t>(rts, 0x24));
            unsigned char* light =
                at<unsigned char*>(rts, 0x28);
            o.retPtr(light);
            if (light) {
                o.mem(light + 0x2C, 16);
                unsigned char* frame =
                    at<unsigned char*>(light, 8);
                o.retPtr(frame);
                if (frame) o.mem(frame + 0x20, 0x40);
            }
        };
        alignas(8) unsigned char rts[0x50] = {};
        o.ret(create(rts, 2, true, 3, false));
        snap(rts);
        o.ret(getTex(rts) ==
              at<void*>(at<unsigned char*>(rts, 0x10), 8));
        void* frame = setProps(rts, 0.5f, 0.25f, true);
        o.retPtr(frame);
        o.ret(frame ==
              at<void*>(at<unsigned char*>(rts, 0x28), 8));
        snap(rts);
        frame = setProps(rts, -0.5f, 1.0f, false);
        o.retPtr(frame);
        snap(rts);
        destroy(rts);
        snap(rts);
        // D1/D2 on separate created fixtures.
        alignas(8) unsigned char rts1[0x50] = {};
        o.ret(create(rts1, 2, false, 4, true));
        d1(rts1);
        snap(rts1);
        alignas(8) unsigned char rts2[0x50] = {};
        o.ret(create(rts2, 2, false, 4, true));
        d2(rts2);
        snap(rts2);
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_realtime_shadow");
}
} // namespace wave28_rts

// ================= shadow manager (5) ============================
namespace wave28_manager {
using namespace wave28;
// CRealTimeShadowManager 0x170 {m_initialised +0,
// m_pRealTimeShadows[40] +8, m_updatingShadows +0x148,
// m_IPCameraMB +0x150, m_IPCameraGradient +0x160}.
// g_stubRet=0 makes camera begin-update fail inside
// MakeGradientRaster (returns raster, no im2d draw).
DT_TEST(wave28, w28_shadow_manager,
        "_ZN22CRealTimeShadowManagerD1Ev",
        "_ZN22CRealTimeShadowManagerD2Ev",
        "_ZN22CRealTimeShadowManager4InitEv",
        "_ZN22CRealTimeShadowManager4ExitEv",
        "_ZN22CRealTimeShadowManager6ReInitEv") {
    Eng e;
    if (!openEngine(c, e)) return;
    auto run = [&](const Side& s) {
        Out o;
        g_log.clear();
        setupWorld(s, nullptr, nullptr);
        auto d1 = s.fn<void (*)(void*)>(
            "_ZN22CRealTimeShadowManagerD1Ev");
        auto d2 = s.fn<void (*)(void*)>(
            "_ZN22CRealTimeShadowManagerD2Ev");
        auto init = s.fn<void (*)(void*)>(
            "_ZN22CRealTimeShadowManager4InitEv");
        auto exitFn = s.fn<void (*)(void*)>(
            "_ZN22CRealTimeShadowManager4ExitEv");
        auto reinit = s.fn<void (*)(void*)>(
            "_ZN22CRealTimeShadowManager6ReInitEv");
        alignas(8) unsigned char mgr[0x170] = {};
        auto snap = [&]() {
            o.ret(mgr[0]);
            int nonNull = 0;
            for (int i = 0; i < 40; ++i)
                if (at<void*>(mgr, 8 + 8 * i)) ++nonNull;
            o.ret(nonNull);
            // Raster width per type group (0, 4, 12, 39).
            for (int i : {0, 4, 12, 39}) {
                unsigned char* rts =
                    at<unsigned char*>(mgr, 8 + 8 * i);
                int32_t w = -1;
                if (rts) {
                    unsigned char* sc =
                        at<unsigned char*>(rts, 0x10);
                    if (sc) {
                        unsigned char* camera =
                            at<unsigned char*>(sc, 0);
                        if (camera) {
                            unsigned char* raster =
                                at<unsigned char*>(camera,
                                                   0x80);
                            if (raster)
                                w = at<int32_t>(raster, 0x18);
                        }
                    }
                }
                o.ret(w);
            }
            o.retPtr(at<void*>(mgr, 0x150));
            o.retPtr(at<void*>(mgr, 0x160));
            unsigned char* mb = at<unsigned char*>(mgr, 0x150);
            unsigned char* gr = at<unsigned char*>(mgr, 0x160);
            o.retPtr(mb ? at<void*>(mb, 0) : nullptr);
            o.retPtr(gr ? at<void*>(gr, 0) : nullptr);
        };
        exitFn(mgr); // before Init: no-op
        snap();
        g_stubRet = 0;
        init(mgr);
        snap();
        init(mgr); // already initialised: no-op
        snap();
        reinit(mgr);
        snap();
        g_stubRet = 1;
        exitFn(mgr);
        snap();
        exitFn(mgr);
        snap();
        // D1/D2 on zeroed fixtures (embedded cameras null).
        alignas(8) unsigned char mgr1[0x170] = {};
        d1(mgr1);
        o.retPtr(at<void*>(mgr1, 0x150));
        o.retPtr(at<void*>(mgr1, 0x160));
        alignas(8) unsigned char mgr2[0x170] = {};
        d2(mgr2);
        o.retPtr(at<void*>(mgr2, 0x150));
        o.retPtr(at<void*>(mgr2, 0x160));
        o.log = g_log;
        return o;
    };
    cmpOut(c, run(e.o), run(e.r), "w28_shadow_manager");
}
} // namespace wave28_manager
