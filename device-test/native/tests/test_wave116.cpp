// Differential A/B wave 116: kandidat wave115 --
// CSpecialFX::Update 204 byte 0x6E4A7C = 1 simbol,
// 204 byte, 1 badan, 1 case. Dua helper direct-bl
// verified jalan asli kedua sisi di atas state
// fabrikasi penuh, sink bawahnya perekam GOT kedua
// DSO. HEAD f951412 (wave115), verified
// 12.636/18.265 (69,18%), cases 15.273.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.391 baris / 1.367 nama unik /
// 898.324 byte, semuanya `reversed`; sesudah file ini
// 1.390 / 1.366 / 898.120, cases 15.273 -> 15.274.
// Rekonsiliasi: klaim DT_TEST 25.079 literal menutup
// 16.874 baris (12.636 verified + 4.238 reversed
// menunggu lulus perangkat); sesudah file ini 16.875
// (12.636 + 4.239). Per subsystem sisa sebelum file
// ini: Core/Math 244/246.520, RenderWare 232/100.392,
// World/Streaming 209/142.328 (CSpecialFX::Update dari
// sini -> 208/142.124), Library/CRT 200/163.088,
// Audio 106/76.420, Platform/Input 104/76.380,
// Game/Other 99/12.728, Entity/Physics 36/16.216,
// Weapons 35/36.904, Models 32/6.980, Vehicle
// 31/9.564, Collision 22/9.672, Tasks 11/184, HUD/UI
// 9/196, Ped 8/336, FX 5/116, Events 5/20, Animation
// 3/280. Kantong wave92-115 tuntas per simbol diambil.
//
// Kenapa jujur, bukan gate orkestrasi murni: badan
// Update sendiri punya tiga blok state teramati di
// antara dua panggilan helper (TERAMATI disasm di
// bawah): (1) loop kedaluwarsa bullet-trace inline
// 16 x 0x2C (salinan inline CBulletTraces::Update 72
// yang sudah verified terpisah, tidak diklaim ulang),
// (2) m_angleDiamond += ms_fTimeStep * 5.0f (fmadd),
// (3) loop marker 32 x 0xB8: m_bIsUsed -> sink
// CMatrix::UpdateRW + RwFrameUpdateObjects lalu
// m_bIsActive = 1. Urutan kelima tahap (streak ->
// trace -> checkpoint -> angle -> marker) dibuktikan
// skrip mutasi perekam, bukan hanya log panggilan.
// Kedua helper direct-bl verified --
// CMotionBlurStreaks::Update 488 0x6E4B48 (verified,
// case world_postfx/pure_state) dan
// CCheckpoints::Update 724 0x6E4D78 (verified, case
// worldaudio/wmf_checkpoints), status dibaca dari
// ledger + status-overrides.csv -- jalan asli kedua
// sisi (asli->asli, rev->rev), dinyatakan TIDAK
// diklaim; divergensinya menggagalkan case ini secara
// konservatif. Permukaan state kedua helper terbatas
// dan difabrikasi + di-reset per sisi tanpa live-state:
// aStreaks[4] stride 0x58 (tanpa panggilan sama sekali
// di badan helper-nya), m_aCheckPtArray[32] stride
// 0x38 + sink FindPlayerCoors(-1) (return CVector
// fabrikasi, bukan kamera/waktu nyata) +
// CVector::Normalise perekam GOT. Timer fabrikasi:
// m_snTimeInMilliseconds/ms_fTimeStep di-seed nilai
// tetap per skrip, tidak bergantung waktu nyata.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 TU rev SpecialFX.cpp/
// MotionBlurStreaks.cpp/Checkpoints.cpp, badan rev
// Update instruksi-identik modulo frame/bentuk
// penghitung loop):
// - bl CMotionBlurStreaks::Update (direct, bukan PLT).
// - now = m_snTimeInMilliseconds (0xBDC558, GLOB_DAT
//   0x84C030) dibaca sekali sesudah helper streak;
//   aTraces (0xCFA500, GLOB_DAT 0x851598) 16 x 0x2C:
//   byte +0x18 nonzero dan (now - start+0x1C) unsigned
//   >= life+0x20 -> +0x18 = 0; byte non-bool dan wrap
//   unsigned apa adanya, field lain tidak disentuh.
// - bl CCheckpoints::Update (direct, bukan PLT);
//   sink di bawahnya FindPlayerCoors (JUMP_SLOT
//   0x840678) sekali di awal + CVector::Normalise
//   (JUMP_SLOT 0x846D00) per checkpoint tipe 5.
// - m_angleDiamond (0xCFD268, GLOB_DAT 0x84C390) =
//   fmadd(ms_fTimeStep 0xBDC580 GLOB_DAT 0x84CE50,
//   5.0f, m_angleDiamond); kedua float dibaca sesudah
//   helper checkpoint (mutasi perekam terlihat).
// - m_aMarkerArray (0xCFBB60, GLOB_DAT 0x8513D0)
//   32 x 0xB8: m_bIsUsed+0x62 nonzero ->
//   CMatrix::UpdateRW(this=marker, JUMP_SLOT
//   0x844648), lalu m_pRwObject+0x50 dibaca ulang,
//   RwFrameUpdateObjects(frame di +0x08 objek itu,
//   JUMP_SLOT 0x842078, return diabaikan),
//   m_bIsActive+0x63 = 1; marker tak terpakai tidak
//   disentuh sama sekali (active sentinel utuh).
// Perilaku di seberang sink (isi FindPlayerCoors/
// CVector::Normalise/CMatrix::UpdateRW/
// RwFrameUpdateObjects asli) dan badan kedua helper
// verified bukan badan fungsi ini dan tidak diklaim.
//
// Global per sisi: asli base+vaddr di atas (+
// aStreaks 0xCFA7C0, m_aCheckPtArray 0xCFD270), rev
// rev__ZN18CMotionBlurStreaks8aStreaksE/
// rev__ZN13CBulletTraces7aTracesE/
// rev__ZN12CCheckpoints15m_aCheckPtArrayE/
// rev__ZN10C3dMarkers14m_aMarkerArrayE/
// rev__ZN10C3dMarkers14m_angleDiamondE/
// rev__ZN6CTimer22m_snTimeInMillisecondsE/
// rev__ZN6CTimer12ms_fTimeStepE via revNamedFn; semua
// di-seed pola sama dan disimpan/dipulihkan utuh per
// case. Setup gagal eksplisit bila ekspor rev_ atau
// slot GOT sink hilang di salah satu DSO.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (skrip mutasi urutan): FindPlayerCoors memasang
// m_angleDiamond=10 + ms_fTimeStep=2 (fmadd sesudahnya
// memakai keduanya -> 20), menghidupkan trace0 yang
// loop-nya sudah lewat (bertahan), menghidupkan
// marker1 yang loop-nya belum jalan (diproses), dan
// memasang id streak0 yang helper-nya sudah lewat
// (bertahan); CVector::Normalise memasang pointDir
// tetap; CMatrix::UpdateRW marker0 menukar
// m_pRwObject sebelum badan membacanya;
// RwFrameUpdateObjects pertama mematikan m_bIsUsed
// marker2 sebelum gilirannya (dilewati). Perekam lain
// hanya mencatat argumen persis (this ditag indeks
// checkpoint/marker, frame ditag objek fabrikasi) +
// return preset. Model-check hadir+absen per skrip
// memastikan no-op bersama tidak lulus diam-diam
// (sink wajib hadir/absen sesuai skrip).
//
// Yang ditolak gelombang ini: CSpecialFX::Init 496
// (nested Init inlined + loader tekstur, keluarga
// nested Init), CSpecialFX::Render/Render2DFXs
// (render hidup), CBulletTraces::Update (sudah
// verified, salinan inline-nya di badan ini bukan
// klaim ulang); sisa daftar hindari wave39-115 utuh
// (CCheat, NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont render-print, jpeg, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors sebagai klaim, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding renderer gate,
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
// wave61-115, dtor/ctor keluarga hindari, kantong
// wave92-115 tuntas per simbol diambil).
// Kandidat berikutnya: audit kantong berikutnya dari
// sisa 1.390 ala wave92/111/114 (kelompok nama/ukuran
// baru di luar kantong yang sudah tuntas); jangan
// paksa bila gate/orkestrasi murni.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w116_specialfx_update
//     CSpecialFX::Update 0x6E4A7C
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT sink
// di DSO terkunci 12527bfd dan di libdtrev.so serta
// ekspor rev_ ketujuh global di atas belum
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

namespace wave116 {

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
uint32_t fbits(float f) {
    uint32_t v;
    std::memcpy(&v, &f, sizeof v);
    return v;
}

// Global per sisi: [0] asli base+vaddr, [1] rev
// revNamedFn.
constexpr size_t kStreakSize = 4 * 0x58;
constexpr size_t kTraceSize = 16 * 0x2C;
constexpr size_t kCpSize = 32 * 0x38;
constexpr size_t kMarkerSize = 32 * 0xB8;
unsigned char* g_streaks[2] = {nullptr, nullptr};
unsigned char* g_traces[2] = {nullptr, nullptr};
unsigned char* g_cps[2] = {nullptr, nullptr};
unsigned char* g_markers[2] = {nullptr, nullptr};
float* g_angle[2] = {nullptr, nullptr};
uint32_t* g_now[2] = {nullptr, nullptr};
float* g_step[2] = {nullptr, nullptr};
int g_side = 0;

// Objek fabrikasi bersama kedua sisi (pointer sama,
// ditag namanya di log). Frame di +0x08 objek.
struct FakeObj {
    void* pad;
    void* frame;
    unsigned char rest[0x30];
};
alignas(16) static unsigned char g_fakeFrame0[0x40];
alignas(16) static unsigned char g_fakeFrame1[0x40];
alignas(16) static unsigned char g_fakeFrame2[0x40];
alignas(16) static unsigned char g_fakeFrame31[0x40];
alignas(16) static unsigned char g_fakeFrameOther[0x40];
alignas(16) static FakeObj g_fakeObj0;
alignas(16) static FakeObj g_fakeObj1;
alignas(16) static FakeObj g_fakeObj2;
alignas(16) static FakeObj g_fakeObj31;
alignas(16) static FakeObj g_fakeObjOther;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == &g_fakeObj0) return "obj0";
    if (p == &g_fakeObj1) return "obj1";
    if (p == &g_fakeObj2) return "obj2";
    if (p == &g_fakeObj31) return "obj31";
    if (p == &g_fakeObjOther) return "objOther";
    if (p == g_fakeFrame0) return "frame0";
    if (p == g_fakeFrame1) return "frame1";
    if (p == g_fakeFrame2) return "frame2";
    if (p == g_fakeFrame31) return "frame31";
    if (p == g_fakeFrameOther) return "frameOther";
    return "otherPtr";
}
int markerIndex(const void* p) {
    const unsigned char* base = g_markers[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (q < base || q >= base + kMarkerSize) return -1;
    size_t off = (size_t)(q - base);
    return off % 0xB8 == 0 ? (int)(off / 0xB8) : -1;
}
int cpIndex(const void* pointDir) {
    const unsigned char* base = g_cps[g_side];
    const unsigned char* q =
        static_cast<const unsigned char*>(pointDir) - 0x1C;
    if (q < base || q >= base + kCpSize) return -1;
    size_t off = (size_t)(q - base);
    return off % 0x38 == 0 ? (int)(off / 0x38) : -1;
}

struct Vec3 {
    float x, y, z;
};
enum Count { kFind, kNormalise, kUpdateRW, kFrame, kCountN };
int g_counts[kCountN] = {0};
Vec3 g_player = {10.0f, 20.0f, 30.0f};
bool g_mutFind = false;
bool g_mutNormalise = false;
bool g_mutUpdateRW = false;
bool g_mutFrame = false;

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
Vec3 rec_findPlayerCoors(int player) {
    ++g_counts[kFind];
    out("FindPlayerCoors[sink](" + num(player) + ")->" +
        hex32(fbits(g_player.x)) + "," +
        hex32(fbits(g_player.y)) + "," +
        hex32(fbits(g_player.z)) + (g_mutFind ? ",mut" : ""));
    if (g_mutFind) {
        // Urutan: trace/streak sudah lewat, angle/step
        // dan marker belum.
        *g_angle[g_side] = 10.0f;
        *g_step[g_side] = 2.0f;
        unsigned char* t0 = g_traces[g_side];
        t0[0x18] = 1;
        wr<uint32_t>(t0, 0x1C, 0);
        wr<uint32_t>(t0, 0x20, 1);
        unsigned char* m1 = g_markers[g_side] + 0xB8;
        m1[0x62] = 1;
        m1[0x63] = 0;
        wr<void*>(m1, 0x50, (void*)&g_fakeObj1);
        wr<uint64_t>(g_streaks[g_side], 0, 0x9999ull);
        g_streaks[g_side][0x54] = 7;
    }
    return g_player;
}
void rec_normalise(void* self) {
    ++g_counts[kNormalise];
    out("CVector::Normalise[sink](cp" + num(cpIndex(self)) +
        " dir=" + hex32(rd<uint32_t>(self, 0)) + "," +
        hex32(rd<uint32_t>(self, 4)) + "," +
        hex32(rd<uint32_t>(self, 8)) + ")" +
        (g_mutNormalise ? ",mut" : ""));
    if (g_mutNormalise) {
        wr<float>(self, 0, 0.25f);
        wr<float>(self, 4, -0.5f);
        wr<float>(self, 8, 0.75f);
    }
}
void rec_updateRW(const void* self) {
    ++g_counts[kUpdateRW];
    int idx = markerIndex(self);
    bool mut = g_mutUpdateRW && idx == 0;
    out("CMatrix::UpdateRW[sink](marker" + num(idx) + ")" +
        (mut ? ",mut" : ""));
    if (mut)
        wr<void*>(const_cast<void*>(self), 0x50,
                  (void*)&g_fakeObjOther);
}
int rec_frameUpdateObjects(void* frame) {
    bool mut = g_mutFrame && g_counts[kFrame] == 0;
    ++g_counts[kFrame];
    out("RwFrameUpdateObjects[sink](" + tagPtr(frame) +
        ")->66" + (mut ? ",mut" : ""));
    if (mut) g_markers[g_side][2 * 0xB8 + 0x62] = 0;
    return 66;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    unsigned char* streaks = g_streaks[side];
    for (size_t i = 0; i < kStreakSize; ++i)
        streaks[i] = (unsigned char)(0x10 + i);
    // slot0 bebas (id 0, bUpdated kotor utuh), slot1
    // bUpdated[0], slot2 bUpdated[1], slot3 hanya
    // bUpdated[2] -> kedaluwarsa sesudah geser.
    const uint64_t ids[4] = {0, 0x1111, 0x2222, 0x3333};
    const unsigned char upd[4][3] = {
        {9, 8, 7}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int i = 0; i < 4; ++i) {
        wr<uint64_t>(streaks, i * 0x58, ids[i]);
        for (int j = 0; j < 3; ++j)
            streaks[i * 0x58 + 0x54 + j] = upd[i][j];
        streaks[i * 0x58 + 0x57] = 0xEE; // padding
    }
    unsigned char* traces = g_traces[side];
    for (size_t i = 0; i < kTraceSize; ++i)
        traces[i] = (unsigned char)(0x40 + i);
    for (int i = 0; i < 16; ++i) {
        traces[i * 0x2C + 0x18] = 0;
        wr<uint32_t>(traces, i * 0x2C + 0x1C, 0);
        wr<uint32_t>(traces, i * 0x2C + 0x20, 0);
    }
    auto trace = [&](int i, unsigned char used, uint32_t start,
                     uint32_t life) {
        traces[i * 0x2C + 0x18] = used;
        wr<uint32_t>(traces, i * 0x2C + 0x1C, start);
        wr<uint32_t>(traces, i * 0x2C + 0x20, life);
    };
    trace(0, 1, 900, 100);   // diff == life: kedaluwarsa
    trace(1, 1, 901, 100);   // diff 99: bertahan
    trace(2, 0, 0, 0);       // tak terpakai: utuh
    trace(3, 0x7F, 2000, 10);// byte non-bool, start masa
                             // depan: wrap -> kedaluwarsa
    trace(15, 1, 0, 0xFFFFFFFFu); // bertahan
    unsigned char* cps = g_cps[side];
    for (size_t i = 0; i < kCpSize; ++i)
        cps[i] = (unsigned char)(0x60 + i);
    for (int i = 0; i < 32; ++i) {
        unsigned char* cp = cps + i * 0x38;
        wr<uint16_t>(cp, 0x00, 257);
        cp[0x02] = 0;
        cp[0x03] = 1;
        wr<uint32_t>(cp, 0x04, (uint32_t)i);
        wr<float>(cp, 0x10, 0.0f);
        wr<float>(cp, 0x14, 0.0f);
        wr<float>(cp, 0x18, 0.0f);
        wr<float>(cp, 0x1C, 0.0f);
        wr<float>(cp, 0x20, 0.0f);
        wr<float>(cp, 0x24, 0.0f);
        wr<float>(cp, 0x2C, 1.0f);
        wr<float>(cp, 0x34, 0.0f);
    }
    auto cpSet = [&](int i, uint16_t type, unsigned char rot,
                     float multi, float px, float py, float pz,
                     float size) {
        unsigned char* cp = cps + i * 0x38;
        wr<uint16_t>(cp, 0x00, type);
        cp[0x02] = 1;
        cp[0x03] = rot;
        wr<float>(cp, 0x34, multi);
        wr<float>(cp, 0x10, px);
        wr<float>(cp, 0x14, py);
        wr<float>(cp, 0x18, pz);
        wr<float>(cp, 0x2C, size);
    };
    cpSet(0, 5, 1, 0.6f, 0, 0, 0, 1.0f);
    wr<float>(cps, 0x1C, 1.0f);
    wr<float>(cps, 0x20, 2.0f);
    wr<float>(cps, 0x24, 3.0f);
    cpSet(1, 5, 0, -0.6f, 0, 0, 0, 1.0f);
    cpSet(2, 8, 1, 0.02f, 11, 21, 29, 2.0f);
    cpSet(3, 8, 0, 0.02f, 20, 20, 40, 1.0f);
    cpSet(4, 7, 1, -0.1f, 10.5f, 20, 31, 1.0f);
    cpSet(5, 7, 1, 0.3f, 30, 20, 10, 1.0f);
    cpSet(6, 6, 1, 0.8f, 0, 0, 0, 1.0f);
    cpSet(7, 6, 0, 0.001f, 0, 0, 0, 1.0f);
    cpSet(31, 8, 1, 0.02f, 100, 100, 50, 1.0f);
    unsigned char* markers = g_markers[side];
    for (size_t i = 0; i < kMarkerSize; ++i)
        markers[i] = (unsigned char)(0x80 + i);
    for (int i = 0; i < 32; ++i) {
        unsigned char* m = markers + i * 0xB8;
        wr<void*>(m, 0x50, nullptr);
        m[0x62] = 0;
        m[0x63] = 0x3C; // sentinel active
    }
    auto marker = [&](int i, unsigned char used,
                      unsigned char active, FakeObj* obj) {
        unsigned char* m = markers + i * 0xB8;
        m[0x62] = used;
        m[0x63] = active;
        wr<void*>(m, 0x50, (void*)obj);
    };
    g_fakeObj0 = {nullptr, g_fakeFrame0, {}};
    g_fakeObj1 = {nullptr, g_fakeFrame1, {}};
    g_fakeObj2 = {nullptr, g_fakeFrame2, {}};
    g_fakeObj31 = {nullptr, g_fakeFrame31, {}};
    g_fakeObjOther = {nullptr, g_fakeFrameOther, {}};
    marker(0, 1, 0, &g_fakeObj0);
    marker(1, 0, 0x5A, &g_fakeObj1); // tak terpakai: utuh
    marker(2, 0x7F, 0, &g_fakeObj2); // byte non-bool
    marker(31, 1, 0, &g_fakeObj31);
    *g_angle[side] = 1.5f;
    *g_step[side] = 0.5f;
    *g_now[side] = 1000;
    g_player = {10.0f, 20.0f, 30.0f};
    g_mutFind = false;
    g_mutNormalise = false;
    g_mutUpdateRW = false;
    g_mutFrame = false;
}
void dumpState() {
    int side = g_side;
    out("angle=" + hex32(rd<uint32_t>(g_angle[side], 0)) +
        " step=" + hex32(rd<uint32_t>(g_step[side], 0)) +
        " now=" + num(*g_now[side]) +
        " counts find=" + num(g_counts[kFind]) +
        " normalise=" + num(g_counts[kNormalise]) +
        " updateRW=" + num(g_counts[kUpdateRW]) +
        " frame=" + num(g_counts[kFrame]));
    std::string streaks;
    for (int i = 0; i < 4; ++i) {
        const unsigned char* s = g_streaks[side] + i * 0x58;
        streaks += (i ? " " : "") + num((long long)rd<uint64_t>(s, 0)) +
                   ":" + num(s[0x54]) + "," + num(s[0x55]) +
                   "," + num(s[0x56]) + "," + num(s[0x57]);
    }
    out("streaks " + streaks + " hash=" +
        hex64(fnv(g_streaks[side], kStreakSize)));
    std::string used;
    for (int i = 0; i < 16; ++i)
        used += (i ? "," : "") +
                num(g_traces[side][i * 0x2C + 0x18]);
    out("traces used=" + used + " hash=" +
        hex64(fnv(g_traces[side], kTraceSize)));
    const int cpIdx[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 31};
    for (int i : cpIdx) {
        const unsigned char* cp = g_cps[side] + i * 0x38;
        out("cp" + num(i) +
            " type=" + num(rd<uint16_t>(cp, 0)) +
            " rot=" + num(cp[0x03]) +
            " multi=" + hex32(rd<uint32_t>(cp, 0x34)) +
            " posz=" + hex32(rd<uint32_t>(cp, 0x18)) +
            " dir=" + hex32(rd<uint32_t>(cp, 0x1C)) + "," +
            hex32(rd<uint32_t>(cp, 0x20)) + "," +
            hex32(rd<uint32_t>(cp, 0x24)));
    }
    out("cps hash=" + hex64(fnv(g_cps[side], kCpSize)));
    const int mIdx[] = {0, 1, 2, 31};
    for (int i : mIdx) {
        const unsigned char* m = g_markers[side] + i * 0xB8;
        out("marker" + num(i) + " used=" + num(m[0x62]) +
            " active=" + num(m[0x63]) +
            " obj=" + tagPtr(rd<void*>(m, 0x50)));
    }
    out("markers hash=" +
        hex64(fnv(g_markers[side], kMarkerSize)));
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
    unsigned char savedStreaks[2][kStreakSize];
    unsigned char savedTraces[2][kTraceSize];
    unsigned char savedCps[2][kCpSize];
    unsigned char savedMarkers[2][kMarkerSize];
    uint32_t savedAngle[2] = {0, 0};
    uint32_t savedNow[2] = {0, 0};
    uint32_t savedStep[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_streaks[i], savedStreaks[i],
                            kStreakSize);
                std::memcpy(g_traces[i], savedTraces[i],
                            kTraceSize);
                std::memcpy(g_cps[i], savedCps[i], kCpSize);
                std::memcpy(g_markers[i], savedMarkers[i],
                            kMarkerSize);
                wr<uint32_t>(g_angle[i], 0, savedAngle[i]);
                *g_now[i] = savedNow[i];
                wr<uint32_t>(g_step[i], 0, savedStep[i]);
            }
        }
    }
};

struct Sink {
    const char* name;
    void* fn;
};
const Sink kSinks[] = {
    {"_Z15FindPlayerCoorsi",
     reinterpret_cast<void*>(&rec_findPlayerCoors)},
    {"_ZN7CVector9NormaliseEv",
     reinterpret_cast<void*>(&rec_normalise)},
    {"_ZNK7CMatrix8UpdateRWEv",
     reinterpret_cast<void*>(&rec_updateRW)},
    {"_Z20RwFrameUpdateObjectsP7RwFrame",
     reinterpret_cast<void*>(&rec_frameUpdateObjects)},
};

bool setup(dt::Ctx& c, Sides& s, const char* claim, void* fn[2]) {
    fn[0] = c.origFn(claim);
    fn[1] = c.revFn(claim);
    if (!fn[0] || !fn[1]) {
        c.check(false, claim);
        return false;
    }
    uintptr_t base = dsoBase(fn[0]);
    c.check(base != 0, "w116 base DSO asli");
    if (!base) return false;
    g_streaks[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFA7C0);
    g_traces[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFA500);
    g_cps[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFD270);
    g_markers[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFBB60);
    g_angle[0] = reinterpret_cast<float*>(base + 0xCFD268);
    g_now[0] = reinterpret_cast<uint32_t*>(base + 0xBDC558);
    g_step[0] = reinterpret_cast<float*>(base + 0xBDC580);
    g_streaks[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN18CMotionBlurStreaks8aStreaksE"));
    g_traces[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN13CBulletTraces7aTracesE"));
    g_cps[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN12CCheckpoints15m_aCheckPtArrayE"));
    g_markers[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN10C3dMarkers14m_aMarkerArrayE"));
    g_angle[1] = static_cast<float*>(
        c.revNamedFn("rev__ZN10C3dMarkers14m_angleDiamondE"));
    g_now[1] = static_cast<uint32_t*>(c.revNamedFn(
        "rev__ZN6CTimer22m_snTimeInMillisecondsE"));
    g_step[1] = static_cast<float*>(
        c.revNamedFn("rev__ZN6CTimer12ms_fTimeStepE"));
    bool ok = g_streaks[1] && g_traces[1] && g_cps[1] &&
              g_markers[1] && g_angle[1] && g_now[1] &&
              g_step[1];
    c.check(ok, "w116 global rev fabrikasi");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedStreaks[i], g_streaks[i],
                    kStreakSize);
        std::memcpy(s.savedTraces[i], g_traces[i], kTraceSize);
        std::memcpy(s.savedCps[i], g_cps[i], kCpSize);
        std::memcpy(s.savedMarkers[i], g_markers[i],
                    kMarkerSize);
        s.savedAngle[i] = rd<uint32_t>(g_angle[i], 0);
        s.savedNow[i] = *g_now[i];
        s.savedStep[i] = rd<uint32_t>(g_step[i], 0);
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
        for (const Sink& sink : kSinks) {
            bool found = false;
            if (side)
                patchSlots(side,
                           std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w116 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w116 GOT patch sink");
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

} // namespace wave116

// ------------------------------------------------------------- cases
DT_TEST(wave116, w116_specialfx_update,
        "_ZN10CSpecialFX6UpdateEv") {
    using namespace wave116;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, "_ZN10CSpecialFX6UpdateEv", fn))
        return;
    using Fn = void (*)();
    auto call = [&](int side) {
        out("call CSpecialFX::Update()");
        reinterpret_cast<Fn>(fn[side])();
        dumpState();
    };
    // Jalur penuh: kedua helper verified jalan asli,
    // trace kedaluwarsa di batas diff==life + wrap,
    // angle fmadd 1.5+0.5*5=4, marker terpakai
    // (termasuk byte 0x7F) di-UpdateRW/frame/active=1,
    // marker tak terpakai sentinel utuh.
    script(c,
           {"FindPlayerCoors[sink](-1)->41200000,41a00000,"
            "41f00000",
            "CVector::Normalise[sink](cp0 dir=3f666666,"
            "3ff33333,4039999a)",
            "CVector::Normalise[sink](cp1 dir=3dcccccd,"
            "3dcccccd,3dcccccd)",
            "CMatrix::UpdateRW[sink](marker0)",
            "RwFrameUpdateObjects[sink](frame0)->66",
            "CMatrix::UpdateRW[sink](marker2)",
            "RwFrameUpdateObjects[sink](frame2)->66",
            "CMatrix::UpdateRW[sink](marker31)",
            "angle=40800000 step=3f000000 now=1000 "
            "counts find=1 normalise=2 updateRW=3 frame=3",
            "streaks 0:9,8,7,238 4369:0,1,0,238 "
            "8738:0,0,1,238 0:0,0,0,238",
            "traces used=0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1",
            "cp0 type=5 rot=0 multi=bdcccccd",
            "cp1 type=5 rot=1 multi=3dcccccd",
            "cp2 type=8 rot=1 multi=3ca3d70a posz=41e80000",
            "cp3 type=7 rot=1 multi=3ca3d70a posz=4220147b",
            "cp4 type=8 rot=1 multi=bdcccccd posz=41f73333",
            "cp5 type=7 rot=0 multi=3e8f5c29 posz=41247ae1",
            "cp6 type=6 rot=0 multi=3f4a3d71",
            "cp7 type=257 rot=0 multi=bc1374bc",
            "cp31 type=7",
            "marker0 used=1 active=1 obj=obj0",
            "marker1 used=0 active=90 obj=obj1",
            "marker2 used=127 active=1 obj=obj2",
            "marker31 used=1 active=1 obj=obj31"},
           {"CMatrix::UpdateRW[sink](marker1)",
            "RwFrameUpdateObjects[sink](frame1)"},
           "w116 update penuh helper trace angle marker",
           [&](int) { call(g_side); });
    // Semua diam: streak bebas, trace tak terpakai,
    // checkpoint 257, marker tak terpakai; helper
    // checkpoint tetap memanggil FindPlayerCoors
    // sekali; angle -0 + 0*5 = +0 (fmadd).
    script(c,
           {"FindPlayerCoors[sink](-1)",
            "angle=00000000 step=00000000",
            "counts find=1 normalise=0 updateRW=0 frame=0",
            "traces used=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0",
            "marker0 used=0 active=0 obj=obj0"},
           {"CVector::Normalise[sink]",
            "CMatrix::UpdateRW[sink]",
            "RwFrameUpdateObjects[sink]"},
           "w116 update semua diam angle -0 jadi +0",
           [&](int side) {
               for (int i = 0; i < 4; ++i)
                   wr<uint64_t>(g_streaks[side], i * 0x58, 0);
               for (int i = 0; i < 16; ++i)
                   g_traces[side][i * 0x2C + 0x18] = 0;
               for (int i = 0; i < 32; ++i)
                   wr<uint16_t>(g_cps[side], i * 0x38, 257);
               for (int i = 0; i < 32; ++i) {
                   g_markers[side][i * 0xB8 + 0x62] = 0;
                   g_markers[side][i * 0xB8 + 0x63] = 0;
               }
               wr<uint32_t>(g_angle[side], 0, 0x80000000u);
               *g_step[side] = 0.0f;
               call(side);
           });
    // Mutasi urutan: FindPlayerCoors mengubah
    // angle/step (fmadd sesudahnya -> 20), trace0 +
    // streak0 yang tahapnya sudah lewat bertahan,
    // marker1 yang belum giliran diproses; Normalise
    // memasang pointDir; UpdateRW menukar rwObject
    // sebelum dibaca badan; frame pertama mematikan
    // marker2 sebelum gilirannya.
    script(c,
           {"FindPlayerCoors[sink](-1)->41200000,41a00000,"
            "41f00000,mut",
            "CVector::Normalise[sink](cp0 dir=3f666666,"
            "3ff33333,4039999a),mut",
            "CMatrix::UpdateRW[sink](marker0),mut",
            "RwFrameUpdateObjects[sink](frameOther)->66,mut",
            "CMatrix::UpdateRW[sink](marker1)",
            "RwFrameUpdateObjects[sink](frame1)->66",
            "angle=41a00000 step=40000000",
            "counts find=1 normalise=1 updateRW=2 frame=2",
            "streaks 39321:7,8,7,238",
            "traces used=1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1",
            "cp0 type=5 rot=0 multi=bdcccccd posz=00000000 "
            "dir=3e800000,bf000000,3f400000",
            "marker0 used=1 active=1 obj=objOther",
            "marker1 used=1 active=1 obj=obj1",
            "marker2 used=0 active=0 obj=obj2"},
           {"CMatrix::UpdateRW[sink](marker2)",
            "RwFrameUpdateObjects[sink](frame2)",
            "RwFrameUpdateObjects[sink](frame0)"},
           "w116 update mutasi urutan perekam",
           [&](int side) {
               g_traces[side][0x18] = 0;
               for (int i = 1; i < 32; ++i)
                   wr<uint16_t>(g_cps[side], i * 0x38, 257);
               g_markers[side][31 * 0xB8 + 0x62] = 0;
               g_mutFind = true;
               g_mutNormalise = true;
               g_mutUpdateRW = true;
               g_mutFrame = true;
               call(side);
           });
    // Wrap timer + NaN: diff unsigned melintasi 2^32,
    // angle NaN payload lewat fmadd, multi NaN tipe
    // 6/7 mengikuti arah cabang helper, player NaN
    // mengubah tipe 8 -> 7; step negatif.
    script(c,
           {"counts find=1 normalise=0 updateRW=1 frame=1",
            "traces used=1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0",
            "cp0 type=6 rot=0",
            "cp1 type=7 rot=0",
            "cp2 type=7 rot=1 multi=3ca3d70a",
            "marker0 used=1 active=1 obj=obj0"},
           {"CVector::Normalise[sink]",
            "CMatrix::UpdateRW[sink](marker2)"},
           "w116 update wrap timer dan NaN",
           [&](int side) {
               *g_now[side] = 10;
               unsigned char* traces = g_traces[side];
               for (int i = 0; i < 16; ++i)
                   traces[i * 0x2C + 0x18] = 0;
               traces[0x18] = 1;
               wr<uint32_t>(traces, 0x1C, 0xFFFFFFF0u);
               wr<uint32_t>(traces, 0x20, 0x20u);
               traces[0x2C + 0x18] = 1;
               wr<uint32_t>(traces, 0x2C + 0x1C, 0xFFFFFFE0u);
               wr<uint32_t>(traces, 0x2C + 0x20, 0x20u);
               unsigned char* cps = g_cps[side];
               for (int i = 0; i < 32; ++i)
                   wr<uint16_t>(cps, i * 0x38, 257);
               auto cpSet = [&](int i, uint16_t type,
                                unsigned char rot, float px,
                                float py, float pz) {
                   unsigned char* cp = cps + i * 0x38;
                   wr<uint16_t>(cp, 0, type);
                   cp[0x03] = rot;
                   wr<uint32_t>(cp, 0x34, 0x7FC00000u);
                   wr<float>(cp, 0x10, px);
                   wr<float>(cp, 0x14, py);
                   wr<float>(cp, 0x18, pz);
                   wr<float>(cp, 0x2C, 1.0f);
               };
               cpSet(0, 6, 1, 0, 0, 0);
               cpSet(1, 7, 1, 30, 20, 10);
               cpSet(2, 8, 0, 0, 0, 100);
               wr<float>(cps + 2 * 0x38, 0x34, 0.02f);
               for (int i = 0; i < 32; ++i)
                   g_markers[side][i * 0xB8 + 0x62] = 0;
               g_markers[side][0x62] = 1;
               wr<uint32_t>(g_angle[side], 0, 0x7FC00001u);
               *g_step[side] = -0.25f;
               wr<uint32_t>(&g_player.x, 0, 0x7FC00000u);
               call(side);
           });
}
