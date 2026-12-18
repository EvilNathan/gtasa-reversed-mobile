// Differential A/B wave 115: kandidat wave114 termurah
// yang jujur -- CWeaponEffects::Init 208 byte 0x708BE0 +
// CSpecialFX::Shutdown 100 byte 0x6E44A0 = 2 simbol,
// 308 byte, 2 badan, 2 case. Pola sama: siklus hidup
// tekstur/raster, semua sink PLT perekam GOT kedua DSO,
// global fabrikasi per sisi. HEAD cb8d1b0 (wave114),
// verified 12.636/18.265 (69,18%), cases 15.271.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.393 baris / 1.369 nama unik /
// 898.632 byte, semuanya `reversed`; sesudah file ini
// 1.391 / 1.367 / 898.324, cases 15.271 -> 15.273.
// Rekonsiliasi: klaim DT_TEST 25.077 literal menutup
// 16.872 baris (12.636 verified + 4.236 reversed
// menunggu lulus perangkat); sesudah file ini 16.874
// (12.636 + 4.238). Per subsystem sisa sebelum file
// ini: Core/Math 244/246.520, RenderWare 232/100.392,
// World/Streaming 210/142.428 (CSpecialFX::Shutdown
// dari sini -> 209/142.328), Library/CRT
// 200/163.088, Audio 106/76.420, Platform/Input
// 104/76.380, Game/Other 99/12.728, Entity/Physics
// 36/16.216, Weapons 36/37.112 (CWeaponEffects::Init
// dari sini -> 35/36.904), Models 32/6.980, Vehicle
// 31/9.564, Collision 22/9.672, Tasks 11/184, HUD/UI
// 9/196, Ped 8/336, FX 5/116, Events 5/20, Animation
// 3/280. Kantong wave114 utuh: ctor C1/C2 sisa 16
// semua keluarga hindari, operator 0, dtor 113 + 33
// __cxx_global_array_dtor, Init/Shutdown <=400 byte 39
// hampir semua gate/hindari, callback CB <=300 byte 20
// traversal/CarPlate/ShCam/FileLoader.
//
// Penilaian kandidat wave114 per sink/disasm:
// CWeaponEffects::Init diambil (di bawah).
// CWeaponEffects::Shutdown 76 TIDAK diklaim ulang:
// sudah diklaim wave68 w68_weapon_shutdown (reversed
// menunggu perangkat). CSpecialFX::Shutdown diambil:
// satu-satunya panggilan direct-bl adalah
// C3dMarkers::Shutdown (verified) yang jalan asli di
// kedua sisi (asli->asli, rev->rev), dinyatakan TIDAK
// diklaim; divergensinya menggagalkan case ini secara
// konservatif. Permukaan helper-nya terbatas dan
// difabrikasi penuh: m_aMarkerArray[32] stride 0xB8
// (m_pRwObject +0x50) + m_pRpClumpArray[7]; sink di
// bawahnya (RpAtomicDestroy/RwFrameDestroy/
// RpClumpForAllAtomics/RpClumpDestroy) perekam GOT.
// CSpecialFX::Update 204 DITOLAK gelombang ini: dua
// helper direct-bl besar jalan asli sekaligus
// (CMotionBlurStreaks::Update 488 +
// CCheckpoints::Update 724, keduanya verified) di
// atas state streak/checkpoint/timer/kamera yang jauh
// lebih besar, plus loop marker CMatrix::UpdateRW +
// RwFrameUpdateObjects -- bukan cluster termurah;
// tetap kandidat berikut bila state helper-nya
// difabrikasi per simbol. CSpecialFX::Render/
// Render2DFXs dan CCoronas::RenderOutGeometryBuffer
// ForReflections tetap ditolak (render hidup/keluarga
// hindari, wave114).
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 TU rev WeaponEffects.
// cpp/SpecialFX.cpp, badan rev instruksi-identik
// modulo frame/urutan store setara):
// - Init: tulis kedua slot gCrossHair (0xD2B070,
//   GLOB_DAT 0x84DB30, stride 0x2C): m_bRender+0x00=0,
//   clearTargetTimer+0x04=0, m_vecTargetPos+0x08=0,
//   warna+0x14=0x7F0000FF (R=FF,G=0,B=0,A=7F),
//   m_fScale+0x18=1.0f, m_fRotate+0x1C=0,
//   m_bLockedOn+0x24=0, m_type+0x28=0; m_fRadius+0x20
//   dan padding +0x01..03/+0x29..2B TIDAK disentuh
//   (quirk). Lalu CTxdStore::PushCurrentTxd (JUMP_SLOT
//   PLT), FindTxdSlot("particle"), SetCurrentTxd(hasil,
//   nullptr), RwTextureRead("target256","target256m")
//   -> gpCrossHairTex (0xD2B0C8, GLOB_DAT 0x84A550),
//   RwTextureRead("lockon","lockonA") ->
//   gpCrossHairTexFlight[0] (0xD2B0D0, GLOB_DAT
//   0x8511E0), RwTextureRead("lockonFire",
//   "lockonFireA") -> flight[1], ekor tail-call
//   CTxdStore::PopCurrentTxd. Return Find diteruskan
//   apa adanya (termasuk -1); return Read disimpan apa
//   adanya (termasuk nullptr), tanpa cek.
// - Shutdown: C3dMarkers::Shutdown() direct-bl lebih
//   dulu; lalu gpFinishFlagTex (0xCFE420, GLOB_DAT
//   0x850568) non-null -> RwTextureDestroy + nol-kan;
//   CMirrors::pBuffer (0xCFE640, GLOB_DAT 0x84F6B0)
//   non-null -> RwRasterDestroy + nol-kan;
//   CMirrors::pZBuffer (0xCFE648, GLOB_DAT 0x84E9E0)
//   sama. Variabel dibaca ulang sesudah tiap sink
//   (mutasi perekam terlihat badan), null dilewati
//   tanpa sink. Return destroy diabaikan.
// Perilaku di seberang sink (isi CTxdStore/RwTexture*/
// RwRasterDestroy/Rp* asli) dan badan helper verified
// bukan badan kedua fungsi ini dan tidak diklaim.
//
// Global per sisi: asli base+vaddr di atas (+
// m_aMarkerArray 0xCFBB60, m_pRpClumpArray 0xCFBB28),
// rev rev_gCrossHair/rev_gpCrossHairTex/
// rev_gpCrossHairTexFlight/rev_gpFinishFlagTex/
// rev__ZN8CMirrors7pBufferE/rev__ZN8CMirrors8pZBufferE/
// rev__ZN10C3dMarkers14m_aMarkerArrayE/
// rev__ZN10C3dMarkers15m_pRpClumpArrayE via
// revNamedFn; semua di-seed pola sama dan
// disimpan/dipulihkan utuh per case. Setup gagal
// eksplisit bila ekspor rev_ atau slot GOT sink hilang
// di salah satu DSO.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// PushCurrentTxd mode mutasi mengotori m_bRender +
// m_fRadius slot 0 (tulisan badan sudah lewat, mutasi
// bertahan di state akhir); RwTextureRead pertama mode
// mutasi memasang gpCrossHairTex=other sebelum return
// (badan menimpanya dengan return); RwTextureDestroy
// mode mutasi memasang pBuffer=rasterLain (badan
// membaca nilai baru); RwRasterDestroy pertama mode
// mutasi memasang pZBuffer=zLain. Perekam lain hanya
// mencatat argumen persis (pointer ditag objek
// fabrikasi, string dicatat isinya, callback
// RpClumpForAllAtomics hanya ditag non-null karena
// alamatnya beda DSO) + return preset. Model-check
// hadir+absen per skrip memastikan no-op bersama tidak
// lulus diam-diam (sink wajib hadir/absen sesuai
// skrip).
//
// Yang ditolak gelombang ini: CSpecialFX::Update
// (di atas), CSpecialFX::Init 496 (nested Init
// inlined + loader tekstur, keluarga nested Init),
// CSpecialFX::Render/Render2DFXs (render hidup),
// CWeaponEffects::Render 3508 (render hidup),
// CWeaponEffects::Shutdown (sudah diklaim wave68);
// sisa daftar hindari wave39-114 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler, RwIm2D/
// CFont render-print, jpeg, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/CMirrors
// sebagai klaim, im3dpipe, callback traversal Clump/
// Ped/Models, CustomBuilding renderer gate,
// RwRenderState, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware, p2core,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas/InteriorOffice, Main/Entity/
// Renderer/World, Roadsign/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar CObject/
// CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, gate/skeleton kecil
// wave61-114, dtor/ctor keluarga hindari, kantong
// wave92-114 tuntas per simbol diambil).
// Kandidat berikutnya: CSpecialFX::Update 204 dengan
// fabrikasi state kedua helper verified-nya, atau
// audit kantong berikutnya ala wave92/111/114; jangan
// paksa bila gate.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w115_weaponeffects_init
//     CWeaponEffects::Init 0x708BE0
//   w115_specialfx_shutdown
//     CSpecialFX::Shutdown 0x6E44A0
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT sink
// di DSO terkunci 12527bfd dan di libdtrev.so serta
// ekspor rev_ kedelapan global di atas belum
// terverifikasi (setup gagal eksplisit bila hilang);
// verified tidak naik karena file ini ditulis.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave115 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
uint64_t fnv(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

// Global per sisi: [0] asli base+vaddr, [1] rev
// revNamedFn.
constexpr size_t kCrossSize = 0x58;   // gCrossHair[2] stride 0x2C
constexpr size_t kMarkerSize = 32 * 0xB8;
unsigned char* g_cross[2] = {nullptr, nullptr};
void** g_texVar[2] = {nullptr, nullptr};
void** g_flightVar[2] = {nullptr, nullptr}; // [2]
void** g_finishVar[2] = {nullptr, nullptr};
void** g_bufVar[2] = {nullptr, nullptr};
void** g_zbufVar[2] = {nullptr, nullptr};
unsigned char* g_markers[2] = {nullptr, nullptr};
void** g_clumps[2] = {nullptr, nullptr}; // [7]
int g_side = 0;

// Objek fabrikasi bersama kedua sisi (pointer sama,
// ditag namanya di log).
alignas(16) unsigned char g_fakeTex[0x40];
alignas(16) unsigned char g_fakeFlight0[0x40];
alignas(16) unsigned char g_fakeFlight1[0x40];
alignas(16) unsigned char g_fakeFinish[0x40];
alignas(16) unsigned char g_fakeRaster[0x40];
alignas(16) unsigned char g_fakeZRaster[0x40];
alignas(16) unsigned char g_fakeOther[0x40];
alignas(16) unsigned char g_fakeMarkerObj[0x40];
alignas(16) unsigned char g_fakeFrame[0x40];
alignas(16) unsigned char g_fakeClumpA[0x40];
alignas(16) unsigned char g_fakeClumpB[0x40];
alignas(16) unsigned char g_fakeOld[0x40];

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_fakeTex) return "tex";
    if (p == g_fakeFlight0) return "flight0";
    if (p == g_fakeFlight1) return "flight1";
    if (p == g_fakeFinish) return "finish";
    if (p == g_fakeRaster) return "raster";
    if (p == g_fakeZRaster) return "zraster";
    if (p == g_fakeOther) return "other";
    if (p == g_fakeMarkerObj) return "markerObj";
    if (p == g_fakeFrame) return "frame";
    if (p == g_fakeClumpA) return "clumpA";
    if (p == g_fakeClumpB) return "clumpB";
    if (p == g_fakeOld) return "old";
    return "otherPtr";
}
std::string tagStr(const char* s) {
    return s ? std::string("\"") + s + "\"" : "null";
}

enum Count {
    kPush, kFind, kSet, kRead, kPop,
    kTexDestroy, kRasterDestroy, kAtomicDestroy,
    kFrameDestroy, kForAllAtomics, kClumpDestroy,
    kCountN
};
int g_counts[kCountN] = {0};
int32_t g_findRet = 7;
void* g_readRet[3] = {nullptr, nullptr, nullptr};
bool g_mutPush = false;
bool g_mutRead = false;
bool g_mutTexDestroy = false;
bool g_mutRasterDestroy = false;

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
void rec_pushTxd() {
    ++g_counts[kPush];
    out(std::string("CTxdStore::PushCurrentTxd[sink]()") +
        (g_mutPush ? ",mut" : ""));
    if (g_mutPush) {
        g_cross[g_side][0] = 0xEE;            // m_bRender
        wr<uint32_t>(g_cross[g_side], 0x20,
                     0xDEADBEEFu);            // m_fRadius
    }
}
int32_t rec_findTxdSlot(const char* name) {
    ++g_counts[kFind];
    out("CTxdStore::FindTxdSlot[sink](" + tagStr(name) +
        ")->" + num(g_findRet));
    return g_findRet;
}
void rec_setTxd(int32_t slot, const char* name) {
    ++g_counts[kSet];
    out("CTxdStore::SetCurrentTxd[sink](" + num(slot) + "," +
        tagStr(name) + ")");
}
void* rec_textureRead(const char* name, const char* mask) {
    int idx = g_counts[kRead]++;
    void* ret = idx < 3 ? g_readRet[idx] : nullptr;
    bool mut = g_mutRead && idx == 0;
    out("RwTextureRead[sink](" + tagStr(name) + "," +
        tagStr(mask) + ")->" + tagPtr(ret) +
        (mut ? ",mut" : ""));
    if (mut) *g_texVar[g_side] = g_fakeOther;
    return ret;
}
void rec_popTxd() {
    ++g_counts[kPop];
    out("CTxdStore::PopCurrentTxd[sink]()");
}
int rec_textureDestroy(void* tex) {
    ++g_counts[kTexDestroy];
    out("RwTextureDestroy[sink](" + tagPtr(tex) + ")->11" +
        (g_mutTexDestroy ? ",mut" : ""));
    if (g_mutTexDestroy) *g_bufVar[g_side] = g_fakeOther;
    return 11;
}
int rec_rasterDestroy(void* raster) {
    bool mut = g_mutRasterDestroy &&
               g_counts[kRasterDestroy] == 0;
    ++g_counts[kRasterDestroy];
    out("RwRasterDestroy[sink](" + tagPtr(raster) + ")->22" +
        (mut ? ",mut" : ""));
    if (mut) *g_zbufVar[g_side] = g_fakeOther;
    return 22;
}
int rec_atomicDestroy(void* atomic) {
    ++g_counts[kAtomicDestroy];
    out("RpAtomicDestroy[sink](" + tagPtr(atomic) + ")->33");
    return 33;
}
int rec_frameDestroy(void* frame) {
    ++g_counts[kFrameDestroy];
    out("RwFrameDestroy[sink](" + tagPtr(frame) + ")->44");
    return 44;
}
void* rec_forAllAtomics(void* clump, void* cb, void* data) {
    ++g_counts[kForAllAtomics];
    out("RpClumpForAllAtomics[sink](" + tagPtr(clump) + "," +
        (cb ? "cb" : "null") + "," + tagPtr(data) + ")->" +
        tagPtr(clump));
    return clump;
}
int rec_clumpDestroy(void* clump) {
    ++g_counts[kClumpDestroy];
    out("RpClumpDestroy[sink](" + tagPtr(clump) + ")->55");
    return 55;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    for (size_t i = 0; i < kCrossSize; ++i)
        g_cross[side][i] = (unsigned char)(0xA0 + i);
    // m_fRadius per slot: nilai khas yang wajib utuh.
    wr<uint32_t>(g_cross[side], 0x20, 0x11223344u);
    wr<uint32_t>(g_cross[side], 0x4C, 0x55667788u);
    *g_texVar[side] = g_fakeOld;
    g_flightVar[side][0] = g_fakeOld;
    g_flightVar[side][1] = g_fakeOld;
    *g_finishVar[side] = nullptr;
    *g_bufVar[side] = nullptr;
    *g_zbufVar[side] = nullptr;
    std::memset(g_markers[side], 0, kMarkerSize);
    for (int i = 0; i < 32; ++i)
        wr<uint32_t>(g_markers[side], i * 0xB8 + 0x60,
                     0x5A5A5A5Au); // sentinel kotor, tanpa objek
    for (int i = 0; i < 7; ++i) g_clumps[side][i] = nullptr;
    std::memset(g_fakeMarkerObj, 0x3C, sizeof g_fakeMarkerObj);
    wr<void*>(g_fakeMarkerObj, 0x8, (void*)g_fakeFrame);
    g_findRet = 7;
    g_readRet[0] = g_fakeTex;
    g_readRet[1] = g_fakeFlight0;
    g_readRet[2] = g_fakeFlight1;
    g_mutPush = false;
    g_mutRead = false;
    g_mutTexDestroy = false;
    g_mutRasterDestroy = false;
}
void dumpCross() {
    for (int s = 0; s < 2; ++s) {
        const unsigned char* p = g_cross[g_side] + s * 0x2C;
        out("slot" + num(s) +
            " render=" + num(p[0]) +
            " pad=" + hex32(rd<uint32_t>(p, 0) >> 8) +
            " timer=" + num(rd<uint32_t>(p, 0x04)) +
            " pos=" + hex32(rd<uint32_t>(p, 0x08)) + "," +
            hex32(rd<uint32_t>(p, 0x0C)) + "," +
            hex32(rd<uint32_t>(p, 0x10)) +
            " colour=" + hex32(rd<uint32_t>(p, 0x14)) +
            " scale=" + hex32(rd<uint32_t>(p, 0x18)) +
            " rotate=" + hex32(rd<uint32_t>(p, 0x1C)) +
            " radius=" + hex32(rd<uint32_t>(p, 0x20)) +
            " locked=" + hex32(rd<uint32_t>(p, 0x24)) +
            " type=" + num(p[0x28]) +
            " tail=" + hex32(rd<uint32_t>(p, 0x28) >> 8));
    }
    out("vars tex=" + tagPtr(*g_texVar[g_side]) +
        " flight0=" + tagPtr(g_flightVar[g_side][0]) +
        " flight1=" + tagPtr(g_flightVar[g_side][1]) +
        " counts push=" + num(g_counts[kPush]) +
        " find=" + num(g_counts[kFind]) +
        " set=" + num(g_counts[kSet]) +
        " read=" + num(g_counts[kRead]) +
        " pop=" + num(g_counts[kPop]));
}
void dumpShutdown() {
    const unsigned char* m = g_markers[g_side] + 3 * 0xB8;
    std::string clumps;
    for (int i = 0; i < 7; ++i)
        clumps += (i ? "," : "") + tagPtr(g_clumps[g_side][i]);
    out("vars finish=" + tagPtr(*g_finishVar[g_side]) +
        " buffer=" + tagPtr(*g_bufVar[g_side]) +
        " zbuffer=" + tagPtr(*g_zbufVar[g_side]) +
        " marker3 obj=" + tagPtr(rd<void*>(m, 0x50)) +
        " sentinel=" + hex32(rd<uint32_t>(m, 0x60)) +
        " id=" + hex64(rd<uint64_t>(m, 0x68)) +
        " start=" + num(rd<uint32_t>(m, 0x78)) +
        " markersHash=" +
        hex64(fnv(g_markers[g_side], kMarkerSize)) +
        " clumps=" + clumps +
        " counts texDestroy=" + num(g_counts[kTexDestroy]) +
        " rasterDestroy=" + num(g_counts[kRasterDestroy]) +
        " atomic=" + num(g_counts[kAtomicDestroy]) +
        " frame=" + num(g_counts[kFrameDestroy]) +
        " forAll=" + num(g_counts[kForAllAtomics]) +
        " clumpDestroy=" + num(g_counts[kClumpDestroy]));
}

// ------------------------------------------------------------ GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(base + rel->r_offset));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    // Semua global fabrikasi disimpan/dipulihkan utuh.
    unsigned char savedCross[2][kCrossSize];
    void* savedTex[2] = {nullptr, nullptr};
    void* savedFlight[2][2] = {};
    void* savedFinish[2] = {nullptr, nullptr};
    void* savedBuf[2] = {nullptr, nullptr};
    void* savedZbuf[2] = {nullptr, nullptr};
    unsigned char savedMarkers[2][kMarkerSize];
    void* savedClumps[2][7] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_cross[i], savedCross[i],
                            kCrossSize);
                *g_texVar[i] = savedTex[i];
                g_flightVar[i][0] = savedFlight[i][0];
                g_flightVar[i][1] = savedFlight[i][1];
                *g_finishVar[i] = savedFinish[i];
                *g_bufVar[i] = savedBuf[i];
                *g_zbufVar[i] = savedZbuf[i];
                std::memcpy(g_markers[i], savedMarkers[i],
                            kMarkerSize);
                for (int j = 0; j < 7; ++j)
                    g_clumps[i][j] = savedClumps[i][j];
            }
        }
    }
};

struct Sink {
    const char* name;
    void* fn;
};
const Sink kInitSinks[] = {
    {"_ZN9CTxdStore14PushCurrentTxdEv",
     reinterpret_cast<void*>(&rec_pushTxd)},
    {"_ZN9CTxdStore11FindTxdSlotEPKc",
     reinterpret_cast<void*>(&rec_findTxdSlot)},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
     reinterpret_cast<void*>(&rec_setTxd)},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_textureRead)},
    {"_ZN9CTxdStore13PopCurrentTxdEv",
     reinterpret_cast<void*>(&rec_popTxd)},
};
const Sink kShutdownSinks[] = {
    {"_Z16RwTextureDestroyP9RwTexture",
     reinterpret_cast<void*>(&rec_textureDestroy)},
    {"_Z15RwRasterDestroyP8RwRaster",
     reinterpret_cast<void*>(&rec_rasterDestroy)},
    {"_Z15RpAtomicDestroyP8RpAtomic",
     reinterpret_cast<void*>(&rec_atomicDestroy)},
    {"_Z14RwFrameDestroyP7RwFrame",
     reinterpret_cast<void*>(&rec_frameDestroy)},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     reinterpret_cast<void*>(&rec_forAllAtomics)},
    {"_Z14RpClumpDestroyP7RpClump",
     reinterpret_cast<void*>(&rec_clumpDestroy)},
};

bool setup(dt::Ctx& c, Sides& s, const char* claim, void* fn[2],
           const Sink* sinks, size_t nSinks) {
    fn[0] = c.origFn(claim);
    fn[1] = c.revFn(claim);
    if (!fn[0] || !fn[1]) {
        c.check(false, claim);
        return false;
    }
    uintptr_t base = dsoBase(fn[0]);
    c.check(base != 0, "w115 base DSO asli");
    if (!base) return false;
    g_cross[0] =
        reinterpret_cast<unsigned char*>(base + 0xD2B070);
    g_texVar[0] =
        reinterpret_cast<void**>(base + 0xD2B0C8);
    g_flightVar[0] =
        reinterpret_cast<void**>(base + 0xD2B0D0);
    g_finishVar[0] =
        reinterpret_cast<void**>(base + 0xCFE420);
    g_bufVar[0] =
        reinterpret_cast<void**>(base + 0xCFE640);
    g_zbufVar[0] =
        reinterpret_cast<void**>(base + 0xCFE648);
    g_markers[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFBB60);
    g_clumps[0] =
        reinterpret_cast<void**>(base + 0xCFBB28);
    g_cross[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_gCrossHair"));
    g_texVar[1] = static_cast<void**>(
        c.revNamedFn("rev_gpCrossHairTex"));
    g_flightVar[1] = static_cast<void**>(
        c.revNamedFn("rev_gpCrossHairTexFlight"));
    g_finishVar[1] = static_cast<void**>(
        c.revNamedFn("rev_gpFinishFlagTex"));
    g_bufVar[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN8CMirrors7pBufferE"));
    g_zbufVar[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN8CMirrors8pZBufferE"));
    g_markers[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN10C3dMarkers14m_aMarkerArrayE"));
    g_clumps[1] = static_cast<void**>(
        c.revNamedFn("rev__ZN10C3dMarkers15m_pRpClumpArrayE"));
    bool ok = g_cross[1] && g_texVar[1] && g_flightVar[1] &&
              g_finishVar[1] && g_bufVar[1] && g_zbufVar[1] &&
              g_markers[1] && g_clumps[1];
    c.check(ok, "w115 global rev fabrikasi");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedCross[i], g_cross[i], kCrossSize);
        s.savedTex[i] = *g_texVar[i];
        s.savedFlight[i][0] = g_flightVar[i][0];
        s.savedFlight[i][1] = g_flightVar[i][1];
        s.savedFinish[i] = *g_finishVar[i];
        s.savedBuf[i] = *g_bufVar[i];
        s.savedZbuf[i] = *g_zbufVar[i];
        std::memcpy(s.savedMarkers[i], g_markers[i],
                    kMarkerSize);
        for (int j = 0; j < 7; ++j)
            s.savedClumps[i][j] = g_clumps[i][j];
    }
    s.saved = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (size_t i = 0; i < nSinks; ++i) {
            bool found = false;
            if (side)
                patchSlots(side,
                           std::string("rev_") + sinks[i].name,
                           sinks[i].fn, found);
            patchSlots(side, sinks[i].name, sinks[i].fn, found);
            c.check(found,
                    (std::string("w115 slot GOT ") +
                     (side ? "rev " : "orig ") + sinks[i].name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w115 GOT patch sink");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
        seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

} // namespace wave115

// ------------------------------------------------------------- cases
DT_TEST(wave115, w115_weaponeffects_init,
        "_ZN14CWeaponEffects4InitEv") {
    using namespace wave115;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, "_ZN14CWeaponEffects4InitEv", fn,
               kInitSinks,
               sizeof kInitSinks / sizeof kInitSinks[0]))
        return;
    using Fn = void (*)();
    auto call = [&](int side) {
        out("call CWeaponEffects::Init()");
        reinterpret_cast<Fn>(fn[side])();
        dumpCross();
    };
    // Jalur penuh: urutan Push/Find/Set/Read x3/Pop,
    // kedua slot ditulis, radius+padding utuh (quirk),
    // variabel tekstur ditimpa return Read.
    script(c,
           {"CTxdStore::PushCurrentTxd[sink]()",
            "CTxdStore::FindTxdSlot[sink](\"particle\")->7",
            "CTxdStore::SetCurrentTxd[sink](7,null)",
            "RwTextureRead[sink](\"target256\",\"target256m\")"
            "->tex",
            "RwTextureRead[sink](\"lockon\",\"lockonA\")"
            "->flight0",
            "RwTextureRead[sink](\"lockonFire\","
            "\"lockonFireA\")->flight1",
            "CTxdStore::PopCurrentTxd[sink]()",
            "slot0 render=0", "colour=7f0000ff",
            "scale=3f800000", "radius=11223344",
            "slot1 render=0", "radius=55667788",
            "vars tex=tex flight0=flight0 flight1=flight1",
            "counts push=1 find=1 set=1 read=3 pop=1"},
           {"old"},
           "w115 init penuh radius padding utuh",
           [&](int) { call(g_side); });
    // Find -1 diteruskan apa adanya; Read null disimpan
    // apa adanya menimpa variabel lama.
    script(c,
           {"CTxdStore::FindTxdSlot[sink](\"particle\")->-1",
            "CTxdStore::SetCurrentTxd[sink](-1,null)",
            "RwTextureRead[sink](\"target256\",\"target256m\")"
            "->null",
            "vars tex=null flight0=null flight1=flight1",
            "counts push=1 find=1 set=1 read=3 pop=1"},
           {},
           "w115 init find -1 read null",
           [&](int) {
               g_findRet = -1;
               g_readRet[0] = nullptr;
               g_readRet[1] = nullptr;
               call(g_side);
           });
    // Mutasi Push (sesudah tulisan slot) bertahan;
    // mutasi Read pertama ditimpa return badan; Find 0.
    script(c,
           {"CTxdStore::PushCurrentTxd[sink](),mut",
            "CTxdStore::SetCurrentTxd[sink](0,null)",
            "RwTextureRead[sink](\"target256\",\"target256m\")"
            "->tex,mut",
            "slot0 render=238", "radius=deadbeef",
            "vars tex=tex flight0=flight0 flight1=flight1"},
           {"vars tex=other"},
           "w115 init mutasi push dan read",
           [&](int) {
               g_findRet = 0;
               g_mutPush = true;
               g_mutRead = true;
               call(g_side);
           });
}

DT_TEST(wave115, w115_specialfx_shutdown,
        "_ZN10CSpecialFX8ShutdownEv") {
    using namespace wave115;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, "_ZN10CSpecialFX8ShutdownEv", fn,
               kShutdownSinks,
               sizeof kShutdownSinks / sizeof kShutdownSinks[0]))
        return;
    using Fn = void (*)();
    auto call = [&](int side) {
        out("call CSpecialFX::Shutdown()");
        reinterpret_cast<Fn>(fn[side])();
        dumpShutdown();
    };
    auto resetCounts = [&]() {
        std::memset(g_counts, 0, sizeof g_counts);
    };
    // Semua null: helper jalan asli tanpa sink, badan
    // tanpa destroy, variabel tetap null.
    script(c,
           {"vars finish=null buffer=null zbuffer=null",
            "counts texDestroy=0 rasterDestroy=0 atomic=0 "
            "frame=0 forAll=0 clumpDestroy=0"},
           {"RwTextureDestroy[sink]", "RwRasterDestroy[sink]",
            "RpAtomicDestroy[sink]", "RpClumpDestroy[sink]"},
           "w115 shutdown semua null tanpa sink",
           [&](int) { call(g_side); });
    // Jalur penuh: helper verified jalan asli lebih
    // dulu (marker3 + clump duplikat A/B masing-masing
    // dihancurkan sekali), lalu finish/buffer/zbuffer
    // dihancurkan + dinolkan; panggilan kedua no-op.
    script(c,
           {"RpAtomicDestroy[sink](markerObj)->33",
            "RwFrameDestroy[sink](frame)->44",
            "RpClumpForAllAtomics[sink](clumpA,cb,null)"
            "->clumpA",
            "RpClumpDestroy[sink](clumpA)->55",
            "RpClumpForAllAtomics[sink](clumpB,cb,null)"
            "->clumpB",
            "RpClumpDestroy[sink](clumpB)->55",
            "RwTextureDestroy[sink](finish)->11",
            "RwRasterDestroy[sink](raster)->22",
            "RwRasterDestroy[sink](zraster)->22",
            "vars finish=null buffer=null zbuffer=null",
            "marker3 obj=null", "sentinel=00000101",
            "clumps=null,null,null,null,null,null,null",
            "counts texDestroy=1 rasterDestroy=2 atomic=1 "
            "frame=1 forAll=2 clumpDestroy=2",
            "counts texDestroy=0 rasterDestroy=0 atomic=0 "
            "frame=0 forAll=0 clumpDestroy=0"},
           {},
           "w115 shutdown penuh helper lalu destroy ulang no-op",
           [&](int side) {
               unsigned char* m = g_markers[side] + 3 * 0xB8;
               wr<void*>(m, 0x50, (void*)g_fakeMarkerObj);
               wr<uint64_t>(m, 0x68, 0x1122334455667788ull);
               wr<uint32_t>(m, 0x78, 4242);
               g_clumps[side][0] = g_fakeClumpA;
               g_clumps[side][1] = g_fakeClumpB;
               g_clumps[side][2] = g_fakeClumpA;
               g_clumps[side][4] = g_fakeClumpB;
               *g_finishVar[side] = g_fakeFinish;
               *g_bufVar[side] = g_fakeRaster;
               *g_zbufVar[side] = g_fakeZRaster;
               call(side);
               resetCounts();
               call(side);
           });
    // Parsial + mutasi: finish ada, buffer/zbuffer
    // null; mutasi destroy memasang buffer/zbuffer
    // lain yang lalu dibaca ulang badan.
    script(c,
           {"RwTextureDestroy[sink](finish)->11,mut",
            "RwRasterDestroy[sink](other)->22,mut",
            "RwRasterDestroy[sink](other)->22",
            "vars finish=null buffer=null zbuffer=null",
            "counts texDestroy=1 rasterDestroy=2 atomic=0 "
            "frame=0 forAll=0 clumpDestroy=0"},
           {"RpAtomicDestroy[sink]", "RpClumpDestroy[sink]"},
           "w115 shutdown parsial mutasi destroy",
           [&](int side) {
               *g_finishVar[side] = g_fakeFinish;
               g_mutTexDestroy = true;
               g_mutRasterDestroy = true;
               call(side);
           });
    // Hanya zbuffer: finish/buffer null dilewati tanpa
    // sink tekstur.
    script(c,
           {"RwRasterDestroy[sink](zraster)->22",
            "vars finish=null buffer=null zbuffer=null",
            "counts texDestroy=0 rasterDestroy=1 atomic=0 "
            "frame=0 forAll=0 clumpDestroy=0"},
           {"RwTextureDestroy[sink]"},
           "w115 shutdown hanya zbuffer",
           [&](int side) {
               *g_zbufVar[side] = g_fakeZRaster;
               call(side);
           });
}
