// Differential A/B wave 98: upgrade parsial gelombang 68 --
// kantong CClumpModelInfo yang terlewat blanket-avoid
// "Models / callback traversal Clump": 10 simbol, 1228 byte
// (SetClump 524, SetFrameIds 128,
// FindFrameFromNameWithoutIdCB 120, FindFrameFromNameCB 108,
// FindFrameFromIdCB 100, FillFrameArrayCB 76,
// GetFrameFromId 56, GetFrameFromName 52,
// SetAtomicRendererCB 36, FillFrameArray 28).
// HEAD 265a0db (wave97), verified 12.636/18.265 (69,18%).
// Ukuran: 524+128+120+108+100+76+56+52+36+28 = 1228.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim berkualifikasi alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.481 baris / 1.457 nama unik, semuanya
// `reversed`; sesudah file ini 1.471 / 1.447. Wave97
// menunjuk CCredits::RenderCredits 24804 sebagai kandidat
// berikutnya, tetapi audit ulang menemukan kantong ini
// jauh lebih murah per simbol. Di
// proposals/library2/09-models-sisa.md +
// proposals/fclass/models.md kesepuluhnya tier parsial
// dengan alasan generik pra-GOT-recorder yang sama:
// "butuh pohon RwFrame/clump/material RW + plugin offset
// (node-name/hierarchy/visibility/MatFX) atau TXD/file:
// hanya sub-jalur crafted yang terisolasi", dan daftar
// hindari wave39-97 memuatnya sebagai blanket-avoid
// "Models" + "callback traversal Clump/Ped/Models".
// Alasan itu gugur per simbol oleh infra wave37-97,
// dengan alasan baru eksplisit: badan kesepuluhnya hanya
// membaca field fabrikasi (self m_num2dEffects +0x27/
// m_flags +0x2C/m_pRwObject +0x40/m_animFileIndex +0x48,
// clump->frame +0x08, atomic frame +0x08/geometry +0x30,
// geometry numVertices +0x1C/scale-ptr +0xA0/plugin di
// offset global, hierarchy flags +0x00), bercabang atas
// guard/flag/preset sink, dan memanggil sink PLT biasa.
// Hal yang dulu tampak menghalangi dinilai ulang
// eksplisit: (1) traversal RwFrameForAllChildren BUKAN
// sekadar dicatat: perekamnya menjalankan callback yang
// diteruskan badan (callback diklaim itu sendiri, ditag
// dari alamat orig/rev ter-resolve, jadi callback salah
// terlihat) atas pohon frame fabrikasi dengan semantik
// RW dinyatakan di bawah (berhenti saat callback
// mengembalikan null), sehingga rekursi, urutan kunjungan,
// early-stop, dan propagasi found badan terbukti, bukan
// hanya log panggilan; (2) node-name/hierarchy-id adalah
// sink preset perekam (GetFrameNodeName/
// GetFrameHierarchyId mengembalikan nama/id fabrikasi per
// frame, SetFrameHierarchyId menulis preset id sehingga
// pencarian berikutnya dalam SetFrameIds melihat id baru
// -- mutasi dinyatakan di bawah); strcasecmp SENGAJA
// TIDAK dipatch: kedua sisi menjalankan libc yang sama
// atas nama fabrikasi, jadi cabang case-insensitive
// adalah badan+libc asli, bukan preset; (3) SetClump
// tampak butuh clump/skin hidup, padahal sinknya
// Get2DEffectAtomic/GetFirstAtomic/RpSkinGeometryGetSkin/
// RpSkinGetVertexBoneWeights/GetAnimHierarchyFromClump/
// FromFrame/SetClumpModelInfo/AddTexDictionaryRef/
// AddAnimBlockRef semuanya perekam preset, global
// g2dEffectPluginOffset dialihkan lewat slot GOT ke
// storage per sisi (offset seed 0x40 sama kedua sisi,
// count plugin dibaca badan dari geometry fabrikasi),
// dan dua callback statik internal satu TU
// (SetAtomicPipeCB/SetHierarchyForSkinAtomic, SENGAJA
// TIDAK diklaim) dijalankan perekam RpClumpForAllAtomics
// atas atomic fabrikasi dengan sink pipeline/skin
// perekam di seberangnya -- callback statik ditag urutan
// kemunculan pertama per run, jadi badan yang meneruskan
// callback yang sama dua kali terlihat beda dari model;
// normalisasi bobot skin + skala geometry +0x14 x1.2 +
// hierarchy flags 0x3000 yang ditulis badan dibandingkan
// sebagai state persis; (4) GetAnimFileIndex adalah
// virtual slot 15 (subclass CVehicleModelInfo
// meng-override, jadi dispatch virtual memang semantik
// badannya): vtable fabrikasi slot 15 adalah perekam yang
// membaca field +0x48 (semantik dinyatakan), dan slot
// GOT-nya bila ada ikut dipatch ke perekam yang sama
// (satu-satunya sink opsional file ini: jalur dispatch
// langsung-tanpa-GOT di satu sisi vs virtual di sisi lain
// akan membuat log beda dan case gagal jujur, bukan
// lulus diam-diam). Sink wajib lain diganti perekam
// preset lewat slot GOT di kedua DSO (kandidat nama
// mangled ledger + awalan "rev_" untuk sisi rev; semua
// slot yang ditemukan dipatch) dan global data dialihkan
// lewat slot GOT-nya ke storage fabrikasi per sisi.
// Setup per case hanya mematch sink/global mask case itu,
// jadi slot yang hilang hanya menggagalkan case terkait.
// Klaim hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-97 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, baintogl/basprigl,
// RQES2Texture/Shader, C3dMarkers sebagai klaim,
// im3dpipe sebagai klaim, CustomBuilding,
// RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx sebagai klaim,
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// Grass, CarPlate, CAEAudioHardware sebagai klaim,
// p2core, ProcObjects, MP3Bank, AEStream sebagai klaim,
// ColStore/IplStore, Shopping, CRope/CRopes, CCollision,
// CAEPedSpeech, CPlayerInfo, Fire/Projectile/Coronas
// sebagai klaim, Main/Entity/Renderer/World sebagai
// klaim, HandObject/PedModelInfo/Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CPhysical/CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init, CPad::
// UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-97, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/
// skeleton ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/
// png_image/mpg123/OpenAL/OAL state mesin, NvAPK/
// NVEvent JNI/EGL hidup, CStreaming/CFileLoader loader
// gate/cache, Interior_c/Group, CPostEffects/
// CWaterLevel/CGlass/CMirrors/CShadows render hidup,
// callback traversal Ped/Models lain). Penolakan
// "Models / callback traversal Clump" sebagai keluarga
// gugur hanya per simbol dengan alasan di atas; sesudah
// file ini sisa CClumpModelInfo belum-terklaim hanya
// ~D0 4-byte trap. CCredits::RenderCredits 24804 dinilai
// dan ditolak gelombang ini: satu simbol 24804 byte
// dengan 616 pasangan TheText.Get/PrintCreditText +
// CFont blanket-avoid, jauh lebih mahal per simbol dari
// kantong ini (10 simbol/1228 byte) -- tetap kandidat
// berikutnya sesudah kantong ini, atau nilai ulang
// kantong blanket-avoid lain per simbol.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RwFrameForAllChildren perekam mengiterasi anak frame
// fabrikasi sesuai pohon preset (root->[A,B,C], A->[A1],
// B->[B1,B2]), memanggil callback badan per anak, dan
// berhenti + mengembalikan null saat callback
// mengembalikan null (semantik RW), selain itu
// mengembalikan frame; RpClumpForAllAtomics perekam sama
// atas atomic fabrikasi preset (clump null = tanpa
// iterasi); SetFrameHierarchyId perekam menulis id
// preset frame (pencarian berikutnya melihatnya);
// GetAnimFileIndex perekam membaca field +0x48 self;
// GetFrameNodeName/GetFrameHierarchyId/
// Get2DEffectAtomic/GetFirstAtomic/
// RpSkinGeometryGetSkin/RpSkinGetVertexBoneWeights/
// GetAnimHierarchyFromClump/FromFrame/IsCBPC/
// IsCCPC mengembalikan preset eksplisit per skenario.
// Perekam lain (SetAtomicRenderCallback,
// SetClumpModelInfo, AddTexDictionaryRef,
// AddAnimBlockRef, AtomicSetup, CustomCarPipeAtomicSetup,
// RpSkinAtomicSetHAnimHierarchy) hanya mencatat argumen
// persis (pointer ditag nama fabrikasinya, callback
// ditag nama klaim/statik-urutan) dan mengembalikan
// preset. Tidak ada clump/frame/atomic/skin/hierarchy
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi. Perilaku di seberang sink (isi
// traversal RW sungguhan, plugin visibility sungguhan,
// pipeline sungguhan) bukan badan fungsi-fungsi ini dan
// tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak lulus
// diam-diam. Cabang yang sengaja tidak dibandingkan:
// clump/frame/data null yang dideref badan tanpa guard
// (GetFrameFromId/GetFrameFromName/FillFrameArray clump,
// SetFrameIds clump+data, callback frame/data), nama
// null ke strcasecmp, dan id hierarchy >= ukuran array
// frame pada FillFrameArrayCB di luar seed teruji
// (tulis di luar array fabrikasi).
//
// Klaim file ini: 10 simbol, 6 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.481 baris /
// 1.457 nama unik; sesudah file ini 1.471 baris /
// 1.447 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w98_clump_findname  CClumpModelInfo::
//                       FindFrameFromNameCB 0x45BCAC
//                       CClumpModelInfo::
//                       FindFrameFromNameWithoutIdCB
//                       0x45BD18
//   w98_clump_findid    CClumpModelInfo::
//                       FindFrameFromIdCB 0x45BD90
//                       CClumpModelInfo::
//                       FillFrameArrayCB 0x45BDF4
//   w98_clump_getframe  CClumpModelInfo::GetFrameFromId
//                       0x45BE40
//                       CClumpModelInfo::GetFrameFromName
//                       0x45BE78
//                       CClumpModelInfo::FillFrameArray
//                       0x45BEAC
//   w98_clump_setids    CClumpModelInfo::SetFrameIds
//                       0x45BEC8
//                       CClumpModelInfo::
//                       SetAtomicRendererCB 0x45BC88
//   w98_clump_pipe      CClumpModelInfo::SetClump
//                       0x45B7F8 (jalur pipe/2d/null)
//   w98_clump_skin      CClumpModelInfo::SetClump
//                       0x45B7F8 (jalur skin; klaim di
//                       case pipe, dipanggil literal
//                       juga di sini tanpa klaim ulang)
//
// Cakupan cabang:
// - FindName: cocok case-insensitive di anak, cocok
//   bersarang + early-stop (subpohon lain absen), tidak
//   ketemu (semua dikunjungi), cocok di root sendiri
//   tanpa traversal; WithoutId: nama sama id!=0 dilewati
//   tanpa banding nama, nama cocok id!=0 tidak pernah
//   ketemu, cocok id==0, frame id!=0 langsung.
// - FindId: ketemu bersarang, id 0 pertama, root sendiri,
//   id -1 vs hierarchy 0xFFFFFFFF (lebar 64-bit), tidak
//   ketemu; FillCB: id>=1 ditulis (termasuk root 99),
//   id 0/negatif dilewati, return frame.
// - GetFrame: id/nama bersarang, root tidak dikunjungi
//   (id 99/nama root tidak ketemu), tidak ketemu;
//   FillArray root dikecualikan.
// - SetFrameIds: cocok id==0 kedua (yang pertama id!=0),
//   entri sama kedua tidak ketemu sesudah id terisi,
//   flags bit0 dilewati tanpa traversal, entri berikut
//   tetap jalan, tidak ketemu, daftar kosong;
//   SetAtomicRendererCB data/null/atomic null.
// - SetClump pipe: kurangi+tambah count 2d, pipe CBPC/
//   CCPC/tidak keduanya, first-atomic null berhenti,
//   anim -1 tanpa AddAnimBlockRef; clump null (semua
//   sink tetap dipanggil, tanpa iterasi); plugin null
//   count 0 + wrap uint8, anim 0 tetap AddAnimBlockRef,
//   skin absen berhenti.
// - SetClump skin: kompleks bit9 (hierarchy per frame
//   semua atomic, tanpa skala/bobot/flags), non-kompleks
//   (skala x1.2, hierarchy clump berhenti di atomic
//   pertama, normalisasi bobot 3 vertex + re-call per
//   iterasi, flags 0x3000), bobot null, numVertices 0.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk RwFrameForAllChildren,
// RpClumpForAllAtomics, dan g2dEffectPluginOffset),
// setup case terkait gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed. Satu-satunya pengecualian dinyatakan di
// atas: GetAnimFileIndex (virtual slot 15 perekam;
// slot GOT-nya dipatch bila ada, ketidakhadirannya
// bukan kegagalan setup karena dispatch virtual adalah
// jalur yang dinyatakan).
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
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

namespace wave98 {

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
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
std::string hexnum(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}

// Frame: 0 root, 1 A, 2 B, 3 C, 4 A1, 5 B1, 6 B2,
// 7 sentinel (isi awal frameArray).
const char* const kFrameTag[8] = {"root", "A",  "B",  "C",
                                  "A1",   "B1", "B2", "sentinel"};
const char* const kFrameName[8] = {"root", "Alpha", "beta", "omega",
                                   "shared", "Gamma", "shared", "sentinel"};
const int kChildren[8][3] = {{1, 2, 3}, {4, -1, -1}, {5, 6, -1},
                             {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1},
                             {-1, -1, -1}, {-1, -1, -1}};

struct Fixture {
    alignas(16) unsigned char self[0x50];
    void* vtable[20];
    alignas(16) unsigned char clumpOld[0x60];
    alignas(16) unsigned char clumpNew[0x60];
    alignas(16) unsigned char frames[8][0xC8];
    alignas(16) unsigned char atomics[3][0xA8];
    alignas(16) unsigned char atomic2dOld[0xA8];
    alignas(16) unsigned char atomic2dNew[0xA8];
    alignas(16) unsigned char geom[0xC0];
    alignas(16) unsigned char geom2dOld[0xC0];
    alignas(16) unsigned char geom2dNew[0xC0];
    alignas(16) unsigned char pluginOld[0x10];
    alignas(16) unsigned char pluginNew[0x10];
    alignas(16) unsigned char scaleBox[0x20];
    alignas(16) unsigned char hier[0x40];
    alignas(16) unsigned char hier2[0x40];
    alignas(16) unsigned char skin[0x40];
    float weights[16];
    void* frameArray[128];
    int32_t pluginOffset;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    uint64_t ids[8] = {99, 3, 0, 9, 7, 5, 0, 0};
    int32_t twoDOld = 0;   // 1 = atomic2dOld
    int32_t twoDNew = 0;   // 1 = atomic2dNew
    int32_t firstAtomic = 1;
    int32_t skinPresent = 0;
    int32_t weightsPresent = 1;
    int32_t atomicCount = 3;
    int32_t cbpc[3] = {0, 0, 0};
    int32_t ccpc[3] = {0, 0, 0};
};
Preset g_pre;

// Alamat fungsi klaim kedua sisi untuk menag callback
// yang diteruskan badan ke perekam traversal.
void* g_claimFn[10][2] = {};
const char* const kClaimTag[10] = {
    "SetClump",       "SetAtomicRendererCB", "FindFrameFromNameCB",
    "FindFrameFromNameWithoutIdCB", "FindFrameFromIdCB",
    "FillFrameArrayCB", "GetFrameFromId",    "GetFrameFromName",
    "FillFrameArray", "SetFrameIds",
};
// Callback statik internal (pipe/hierarchy) ditag urutan
// kemunculan pertama per run.
void* g_staticCb[4] = {};
int g_staticCbCount = 0;

int frameIdx(const void* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 8; ++i)
        if (p == F.frames[i]) return i;
    return -1;
}
int atomicIdx(const void* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 3; ++i)
        if (p == F.atomics[i]) return i;
    return -1;
}
void rec_DummyRender(void*) {}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.self) return "self";
    if (p == F.clumpOld) return "clumpOld";
    if (p == F.clumpNew) return "clumpNew";
    int fi = frameIdx(p);
    if (fi >= 0) return kFrameTag[fi];
    int ai = atomicIdx(p);
    if (ai >= 0) return "atomic" + num(ai);
    if (p == F.atomic2dOld) return "atomic2dOld";
    if (p == F.atomic2dNew) return "atomic2dNew";
    if (p == F.geom) return "geom";
    if (p == F.geom2dOld) return "geom2dOld";
    if (p == F.geom2dNew) return "geom2dNew";
    if (p == F.hier) return "hier";
    if (p == F.hier2) return "hier2";
    if (p == F.skin) return "skin";
    if (p == F.frameArray) return "frameArray";
    if (p == reinterpret_cast<const void*>(&rec_DummyRender))
        return "renderCb";
    return "other";
}
std::string tagCb(const void* p) {
    if (!p) return "null";
    for (int i = 0; i < 10; ++i)
        for (int s = 0; s < 2; ++s)
            if (p == g_claimFn[i][s]) return kClaimTag[i];
    if (p == reinterpret_cast<const void*>(&rec_DummyRender))
        return "renderCb";
    for (int i = 0; i < g_staticCbCount; ++i)
        if (p == g_staticCb[i]) return "staticCb" + num(i);
    if (g_staticCbCount < 4) {
        g_staticCb[g_staticCbCount] = const_cast<void*>(p);
        return "staticCb" + num(g_staticCbCount++);
    }
    return "cb?";
}

void resetRun() {
    g_out.clear();
    g_staticCbCount = 0;
    for (int i = 0; i < 4; ++i) g_staticCb[i] = nullptr;
}

// ---------------------------------------------------------- recorders
using FrameCb = void* (*)(void*, void*);
using AtomicCb = void* (*)(void*, void*);

// Traversal perekam: menjalankan callback badan atas
// anak fabrikasi, berhenti saat callback null (RW).
void* rec_ForAllChildren(void* frame, FrameCb cb, void* data) {
    Fixture& F = g_fix[g_side];
    std::string cbTag = tagCb(reinterpret_cast<const void*>(cb));
    std::string dataTag;
    if (cbTag == "FillFrameArrayCB") {
        dataTag = tagPtr(data);
    } else if (cbTag == "FindFrameFromIdCB") {
        dataTag = "id=" + num(rd<int32_t>(data, 0)) +
                  " found=" + tagPtr(rd<void*>(data, 8));
    } else {
        const char* nm = rd<const char*>(data, 0);
        dataTag = std::string("name=") + (nm ? nm : "null") +
                  " found=" + tagPtr(rd<void*>(data, 8));
    }
    out("RwFrameForAllChildren(" + tagPtr(frame) + "," + cbTag +
        "," + dataTag + ")");
    int fi = frameIdx(frame);
    if (fi < 0) {
        out("RwFrameForAllChildren->null(frame asing)");
        return nullptr;
    }
    for (int k = 0; k < 3; ++k) {
        int child = kChildren[fi][k];
        if (child < 0) break;
        void* r = cb(F.frames[child], data);
        if (!r) {
            out("RwFrameForAllChildren(" + tagPtr(frame) +
                ")->null stop@" + kFrameTag[child]);
            return nullptr;
        }
    }
    out("RwFrameForAllChildren(" + tagPtr(frame) + ")->" +
        tagPtr(frame));
    return frame;
}
const char* rec_GetFrameNodeName(void* frame) {
    int fi = frameIdx(frame);
    const char* r = fi >= 0 ? kFrameName[fi] : "asing";
    out("GetFrameNodeName(" + tagPtr(frame) + ")->" + r);
    return r;
}
uint64_t rec_GetFrameHierarchyId(void* frame) {
    int fi = frameIdx(frame);
    uint64_t r = fi >= 0 ? g_pre.ids[fi] : 0;
    out("GetFrameHierarchyId(" + tagPtr(frame) + ")->" +
        num((long long)r));
    return r;
}
void rec_SetFrameHierarchyId(void* frame, uint64_t id) {
    // Mutasi dinyatakan: id preset frame ditulis.
    int fi = frameIdx(frame);
    if (fi >= 0) g_pre.ids[fi] = id;
    out("SetFrameHierarchyId(" + tagPtr(frame) + "," +
        num((long long)id) + ")");
}
void rec_SetAtomicRenderCallback(void* atomic, void* cb) {
    out("SetAtomicRenderCallback(" + tagPtr(atomic) + "," +
        tagCb(cb) + ")");
}

// SetClump sinks.
void* rec_Get2DEffectAtomic(void* clump) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    if (clump == F.clumpOld && g_pre.twoDOld) r = F.atomic2dOld;
    if (clump == F.clumpNew && g_pre.twoDNew) r = F.atomic2dNew;
    out("Get2DEffectAtomic(" + tagPtr(clump) + ")->" + tagPtr(r));
    return r;
}
void rec_SetClumpModelInfo(void* clump, void* self) {
    out("SetClumpModelInfo(" + tagPtr(clump) + "," + tagPtr(self) +
        ")");
}
void rec_AddTexDictionaryRef(void* self) {
    out("AddTexDictionaryRef(" + tagPtr(self) + ")");
}
uint64_t rec_GetAnimFileIndex(void* self) {
    // Semantik dinyatakan: membaca field +0x48 self.
    uint64_t r = rd<uint64_t>(self, 0x48);
    out("GetAnimFileIndex(" + tagPtr(self) + ")->" +
        num((long long)(int64_t)r));
    return r;
}
void rec_AddAnimBlockRef(int32_t block) {
    out("AddAnimBlockRef(" + num(block) + ")");
}
void* rec_ForAllAtomics(void* clump, AtomicCb cb, void* data) {
    Fixture& F = g_fix[g_side];
    out("RpClumpForAllAtomics(" + tagPtr(clump) + "," +
        tagCb(reinterpret_cast<const void*>(cb)) + "," +
        tagPtr(data) + ")");
    if (!clump) {
        out("RpClumpForAllAtomics(null)->null tanpa iterasi");
        return nullptr;
    }
    for (int i = 0; i < g_pre.atomicCount && i < 3; ++i) {
        void* r = cb(F.atomics[i], data);
        if (!r) {
            out("RpClumpForAllAtomics(" + tagPtr(clump) +
                ")->null stop@atomic" + num(i));
            return nullptr;
        }
    }
    out("RpClumpForAllAtomics(" + tagPtr(clump) + ")->" +
        tagPtr(clump));
    return clump;
}
void* rec_GetFirstAtomic(void* clump) {
    Fixture& F = g_fix[g_side];
    void* r = (clump && g_pre.firstAtomic) ? (void*)F.atomics[0]
                                           : nullptr;
    out("GetFirstAtomic(" + tagPtr(clump) + ")->" + tagPtr(r));
    return r;
}
void* rec_RpSkinGeometryGetSkin(void* geom) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.skinPresent ? (void*)F.skin : nullptr;
    out("RpSkinGeometryGetSkin(" + tagPtr(geom) + ")->" +
        tagPtr(r));
    return r;
}
void* rec_GetAnimHierarchyFromClump(void* clump) {
    Fixture& F = g_fix[g_side];
    out("GetAnimHierarchyFromClump(" + tagPtr(clump) + ")->hier");
    return F.hier;
}
void* rec_GetAnimHierarchyFromFrame(void* frame) {
    Fixture& F = g_fix[g_side];
    out("GetAnimHierarchyFromFrame(" + tagPtr(frame) + ")->hier2");
    return F.hier2;
}
void rec_RpSkinAtomicSetHAnimHierarchy(void* atomic, void* hier) {
    out("RpSkinAtomicSetHAnimHierarchy(" + tagPtr(atomic) + "," +
        tagPtr(hier) + ")");
}
float* rec_RpSkinGetVertexBoneWeights(void* skin) {
    Fixture& F = g_fix[g_side];
    float* r = g_pre.weightsPresent ? F.weights : nullptr;
    out(std::string("RpSkinGetVertexBoneWeights(") +
        tagPtr(skin) + ")->" + (r ? "weights" : "null"));
    return r;
}
int32_t rec_IsCBPC(void* atomic) {
    int ai = atomicIdx(atomic);
    int32_t r = ai >= 0 ? g_pre.cbpc[ai] : 0;
    out("IsCBPCPipelineAttached(" + tagPtr(atomic) + ")->" +
        num(r));
    return r;
}
void rec_AtomicSetup(void* atomic) {
    out("AtomicSetup(" + tagPtr(atomic) + ")");
}
int32_t rec_IsCCPC(void* atomic) {
    int ai = atomicIdx(atomic);
    int32_t r = ai >= 0 ? g_pre.ccpc[ai] : 0;
    out("IsCCPCPipelineAttached(" + tagPtr(atomic) + ")->" +
        num(r));
    return r;
}
void rec_CustomCarPipeAtomicSetup(void* atomic) {
    out("CustomCarPipeAtomicSetup(" + tagPtr(atomic) + ")");
}
int32_t rec_BadVirtual(void* self) {
    out("BadVirtual(" + tagPtr(self) + ")");
    return 0;
}

void resetState(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 20; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_BadVirtual);
    F.vtable[15] =
        reinterpret_cast<void*>(&rec_GetAnimFileIndex);
    wr<void*>(F.self, 0x00, F.vtable);
    wr<void*>(F.clumpOld, 0x08, F.frames[0]);
    wr<void*>(F.clumpNew, 0x08, F.frames[0]);
    for (int i = 0; i < 3; ++i) {
        wr<void*>(F.atomics[i], 0x08, F.frames[1 + i]);
        wr<void*>(F.atomics[i], 0x30, F.geom);
    }
    wr<void*>(F.atomic2dOld, 0x30, F.geom2dOld);
    wr<void*>(F.atomic2dNew, 0x30, F.geom2dNew);
    F.pluginOffset = 0x40;
    wr<void*>(F.geom2dOld, 0x40, F.pluginOld);
    wr<void*>(F.geom2dNew, 0x40, F.pluginNew);
    wr<int32_t>(F.geom, 0x1C, 3); // numVertices
    wr<void*>(F.geom, 0xA0, F.scaleBox);
    wr<float>(F.scaleBox, 0x14, 2.0f);
    wr<int32_t>(F.hier, 0x00, 0x1111);
    wr<int32_t>(F.hier2, 0x00, 0x2222);
    const float w[12] = {1.f, 1.f, 1.f, 1.f, 2.f, 0.f,
                         0.f, 0.f, 0.5f, 0.5f, 1.f, 2.f};
    std::memcpy(F.weights, w, sizeof w);
    for (int i = 0; i < 128; ++i) F.frameArray[i] = F.frames[7];
}
void seedBase(int side) { resetState(side); }

void dumpSelf() {
    Fixture& F = g_fix[g_side];
    out("state num2d=" + num(rd<uint8_t>(F.self, 0x27)) +
        " flags=" + hexnum(rd<uint16_t>(F.self, 0x2C)) +
        " rwObj=" + tagPtr(rd<void*>(F.self, 0x40)) +
        " animIdx=" +
        num((long long)(int64_t)rd<uint64_t>(F.self, 0x48)));
}
void dumpIds() {
    std::string s = "ids";
    for (int i = 0; i < 7; ++i)
        s += " " + std::string(kFrameTag[i]) + "=" +
             num((long long)g_pre.ids[i]);
    out(s);
}
void dumpFrameArray() {
    Fixture& F = g_fix[g_side];
    std::string s = "frameArray";
    for (int i = 0; i < 128; ++i)
        if (F.frameArray[i] != F.frames[7])
            s += " [" + num(i) + "]=" + tagPtr(F.frameArray[i]);
    out(s);
}
void dumpSkin() {
    Fixture& F = g_fix[g_side];
    int32_t calls = 0;
    for (const std::string& line : g_out)
        if (line.find("RpSkinGetVertexBoneWeights") == 0) ++calls;
    std::string s = "skinState scale=" +
                    fnum(rd<float>(F.scaleBox, 0x14)) +
                    " hierFlags=" +
                    hexnum((uint32_t)rd<int32_t>(F.hier, 0x00)) +
                    " hier2Flags=" +
                    hexnum((uint32_t)rd<int32_t>(F.hier2, 0x00)) +
                    " weightsCalls=" + num(calls) + " weights=";
    for (int i = 0; i < 12; ++i) {
        if (i) s += ",";
        s += fnum(F.weights[i]);
    }
    out(s);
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
    ~Sides() { for (auto& p : patches) p.restore(); }
};

constexpr uint32_t kM_name = 1u << 0;
constexpr uint32_t kM_idfill = 1u << 1;
constexpr uint32_t kM_get = 1u << 2;
constexpr uint32_t kM_setids = 1u << 3;
constexpr uint32_t kM_pipe = 1u << 4;
constexpr uint32_t kM_skin = 1u << 5;
constexpr uint32_t kM_frame = kM_name | kM_idfill | kM_get | kM_setids;
constexpr uint32_t kM_clump = kM_pipe | kM_skin;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
    bool optional; // hanya GetAnimFileIndex (virtual slot 15)
};
const Sink kSinks[] = {
    {"_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_", nullptr,
     reinterpret_cast<void*>(&rec_ForAllChildren), kM_frame, false},
    {"_Z16GetFrameNodeNameP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_GetFrameNodeName),
     kM_name | kM_get | kM_setids, false},
    {"_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame",
     nullptr, reinterpret_cast<void*>(&rec_GetFrameHierarchyId),
     kM_name | kM_idfill | kM_get | kM_setids, false},
    {"_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey",
     nullptr, reinterpret_cast<void*>(&rec_SetFrameHierarchyId),
     kM_setids, false},
    {"_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E",
     nullptr, reinterpret_cast<void*>(&rec_SetAtomicRenderCallback),
     kM_setids, false},
    {"_Z17Get2DEffectAtomicP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_Get2DEffectAtomic), kM_clump,
     false},
    {"_ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo",
     nullptr, reinterpret_cast<void*>(&rec_SetClumpModelInfo),
     kM_clump, false},
    {"_ZN14CBaseModelInfo19AddTexDictionaryRefEv", nullptr,
     reinterpret_cast<void*>(&rec_AddTexDictionaryRef), kM_clump,
     false},
    {"_ZN15CClumpModelInfo16GetAnimFileIndexEv", nullptr,
     reinterpret_cast<void*>(&rec_GetAnimFileIndex), kM_clump, true},
    {"_ZN12CAnimManager15AddAnimBlockRefEi", nullptr,
     reinterpret_cast<void*>(&rec_AddAnimBlockRef), kM_clump, false},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     nullptr, reinterpret_cast<void*>(&rec_ForAllAtomics), kM_clump,
     false},
    {"_Z14GetFirstAtomicP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_GetFirstAtomic), kM_clump, false},
    {"RpSkinGeometryGetSkin", nullptr,
     reinterpret_cast<void*>(&rec_RpSkinGeometryGetSkin), kM_clump,
     false},
    {"_Z25GetAnimHierarchyFromClumpP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_GetAnimHierarchyFromClump), kM_skin,
     false},
    {"_Z25GetAnimHierarchyFromFrameP7RwFrame", nullptr,
     reinterpret_cast<void*>(&rec_GetAnimHierarchyFromFrame), kM_skin,
     false},
    {"RpSkinAtomicSetHAnimHierarchy", nullptr,
     reinterpret_cast<void*>(&rec_RpSkinAtomicSetHAnimHierarchy),
     kM_skin, false},
    {"RpSkinGetVertexBoneWeights", nullptr,
     reinterpret_cast<void*>(&rec_RpSkinGetVertexBoneWeights),
     kM_skin, false},
    {"_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic",
     nullptr, reinterpret_cast<void*>(&rec_IsCBPC), kM_clump, false},
    {"_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic", nullptr,
     reinterpret_cast<void*>(&rec_AtomicSetup), kM_clump, false},
    {"_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic",
     nullptr, reinterpret_cast<void*>(&rec_IsCCPC), kM_clump, false},
    {"_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic",
     nullptr,
     reinterpret_cast<void*>(&rec_CustomCarPipeAtomicSetup), kM_clump,
     false},
};

struct Fns {
    void* fn[10][2];
};
const char* const kClaimNames[10] = {
    "_ZN15CClumpModelInfo8SetClumpEP7RpClump",
    "_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv",
    "_ZN15CClumpModelInfo19FindFrameFromNameCBEP7RwFramePv",
    "_ZN15CClumpModelInfo28FindFrameFromNameWithoutIdCBEP7RwFramePv",
    "_ZN15CClumpModelInfo17FindFrameFromIdCBEP7RwFramePv",
    "_ZN15CClumpModelInfo16FillFrameArrayCBEP7RwFramePv",
    "_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi",
    "_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc",
    "_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame",
    "_ZN15CClumpModelInfo11SetFrameIdsEP24RwObjectNameIdAssocation",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 10; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        g_claimFn[i][0] = f.fn[i][0];
        g_claimFn[i][1] = f.fn[i][1];
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
        for (void** slot : findGotSlots(anchor, name.c_str())) {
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
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
                if (sink.alt)
                    patchSlots(side, std::string("rev_") + sink.alt,
                               sink.fn, found);
            }
            patchSlots(side, sink.name, sink.fn, found);
            if (sink.alt) patchSlots(side, sink.alt, sink.fn, found);
            if (!sink.optional) {
                c.check(found,
                        (std::string("w98 slot GOT ") +
                         (side ? "rev " : "orig ") + sink.name)
                            .c_str());
                if (!found) ok = false;
            }
        }
        struct Global {
            const char* name;
            const char* alt;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"g2dEffectPluginOffset",
             "_Z21g2dEffectPluginOffset",
             (void*)&F.pluginOffset, kM_clump},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
                if (g.alt)
                    patchSlots(side, std::string("rev_") + g.alt,
                               g.value, found);
            }
            patchSlots(side, g.name, g.value, found);
            if (g.alt) patchSlots(side, g.alt, g.value, found);
            c.check(found,
                    (std::string("w98 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w98 GOT patch sink+global clumpmodelinfo");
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

} // namespace wave98

// ------------------------------------------------------------- cases
DT_TEST(wave98, w98_clump_findname,
        "_ZN15CClumpModelInfo19FindFrameFromNameCBEP7RwFramePv",
        "_ZN15CClumpModelInfo28FindFrameFromNameWithoutIdCBEP7RwFramePv") {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_name)) return;
    struct FindName {
        const char* name;
        void* found;
    };
    auto runName = [&](int side, int fnIdx, int frame,
                       const char* name) {
        Fixture& F = g_fix[side];
        FindName d{name, nullptr};
        void* r = reinterpret_cast<FrameCb>(f.fn[fnIdx][side])(
            F.frames[frame], &d);
        out(std::string("result=") + tagPtr(r) +
            " found=" + tagPtr(d.found));
    };
    script(c,
           {"GetFrameNodeName(root)->root",
            "RwFrameForAllChildren(root,FindFrameFromNameCB,"
            "name=ALPHA found=null)",
            "GetFrameNodeName(A)->Alpha",
            "RwFrameForAllChildren(root)->null stop@A",
            "result=null found=A"},
           {"GetFrameNodeName(B)", "BadVirtual"},
           "w98 findname cocok anak case-insensitive",
           [&](int side) { runName(side, 2, 0, "ALPHA"); });
    script(c,
           {"GetFrameNodeName(A1)->shared",
            "RwFrameForAllChildren(A)->null stop@A1",
            "result=null found=A1"},
           {"GetFrameNodeName(B)", "GetFrameNodeName(B1)"},
           "w98 findname bersarang early-stop",
           [&](int side) { runName(side, 2, 0, "shared"); });
    script(c,
           {"GetFrameNodeName(C)->omega",
            "RwFrameForAllChildren(root)->root",
            "result=root found=null"},
           {"BadVirtual"},
           "w98 findname tidak ketemu semua dikunjungi",
           [&](int side) { runName(side, 2, 0, "missing"); });
    script(c, {"result=null found=root"},
           {"RwFrameForAllChildren"},
           "w98 findname cocok root tanpa traversal",
           [&](int side) { runName(side, 2, 0, "root"); });
    script(c,
           {"GetFrameHierarchyId(A)->3",
            "GetFrameNodeName(B2)->shared",
            "result=null found=B2"},
           {"GetFrameNodeName(root)", "GetFrameNodeName(A)",
            "GetFrameNodeName(A1)", "GetFrameNodeName(C)"},
           "w98 withoutid lewati id!=0 tanpa banding nama",
           [&](int side) { runName(side, 3, 0, "shared"); });
    script(c, {"result=root found=null"},
           {"GetFrameNodeName(A)->", "found=A"},
           "w98 withoutid nama cocok id!=0 tidak ketemu",
           [&](int side) { runName(side, 3, 0, "Alpha"); });
    script(c,
           {"GetFrameHierarchyId(B1)->5", "result=B1 found=null"},
           {"GetFrameNodeName(B1)"},
           "w98 withoutid frame id!=0 langsung",
           [&](int side) { runName(side, 3, 5, "Gamma"); });
}

DT_TEST(wave98, w98_clump_findid,
        "_ZN15CClumpModelInfo17FindFrameFromIdCBEP7RwFramePv",
        "_ZN15CClumpModelInfo16FillFrameArrayCBEP7RwFramePv") {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_idfill)) return;
    struct FindId {
        int32_t id;
        int32_t pad;
        void* found;
    };
    auto runId = [&](int side, int32_t id) {
        Fixture& F = g_fix[side];
        FindId d{id, 0, nullptr};
        void* r = reinterpret_cast<FrameCb>(f.fn[4][side])(
            F.frames[0], &d);
        out(std::string("result=") + tagPtr(r) +
            " found=" + tagPtr(d.found));
    };
    script(c,
           {"GetFrameHierarchyId(B1)->5", "result=null found=B1"},
           {"GetFrameHierarchyId(C)", "BadVirtual"},
           "w98 findid bersarang",
           [&](int side) { runId(side, 5); });
    script(c, {"result=null found=B"},
           {"GetFrameHierarchyId(B1)"},
           "w98 findid nol pertama tanpa rekursi anaknya",
           [&](int side) { runId(side, 0); });
    script(c, {"result=null found=root"},
           {"RwFrameForAllChildren"},
           "w98 findid root sendiri",
           [&](int side) { runId(side, 99); });
    script(c,
           {"GetFrameHierarchyId(C)->4294967295",
            "result=root found=null"},
           {"found=C"},
           "w98 findid minus satu lebar 64-bit",
           [&](int side) {
               g_pre.ids[3] = 0xFFFFFFFFull;
               runId(side, -1);
           });
    script(c,
           {"frameArray [3]=A [5]=B1 [7]=A1 [9]=C [99]=root",
            "GetFrameHierarchyId(B)->0", "result=root"},
           {"[0]=", "BadVirtual"},
           "w98 fillcb id>=1 ditulis id0 dilewati",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* r = reinterpret_cast<FrameCb>(f.fn[5][side])(
                   F.frames[0], F.frameArray);
               out(std::string("result=") + tagPtr(r));
               dumpFrameArray();
           });
    script(c,
           {"frameArray [1]=B [2]=B2 [5]=B1 [7]=A1",
            "GetFrameHierarchyId(C)->-2", "result=root"},
           {"[99]=", "[3]="},
           "w98 fillcb id nol negatif dilewati",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.ids[0] = 0;
               g_pre.ids[1] = 0;
               g_pre.ids[2] = 1;
               g_pre.ids[3] = ~1ull;
               g_pre.ids[6] = 2;
               void* r = reinterpret_cast<FrameCb>(f.fn[5][side])(
                   F.frames[0], F.frameArray);
               out(std::string("result=") + tagPtr(r));
               dumpFrameArray();
           });
}

DT_TEST(wave98, w98_clump_getframe,
        "_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi",
        "_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc",
        "_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame") {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_get)) return;
    using GetIdFn = void* (*)(void*, int32_t);
    using GetNameFn = void* (*)(void*, const char*);
    using FillFn = void (*)(void*, void**);
    script(c,
           {"RwFrameForAllChildren(root,FindFrameFromIdCB,"
            "id=7 found=null)",
            "result=A1"},
           {"GetFrameHierarchyId(root)", "BadVirtual"},
           "w98 getframefromid bersarang root tak dikunjungi",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* r = reinterpret_cast<GetIdFn>(f.fn[6][side])(
                   F.clumpNew, 7);
               out(std::string("result=") + tagPtr(r));
           });
    script(c, {"result=null"},
           {"GetFrameHierarchyId(root)"},
           "w98 getframefromid root tidak ketemu",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* r = reinterpret_cast<GetIdFn>(f.fn[6][side])(
                   F.clumpNew, 99);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RwFrameForAllChildren(root,FindFrameFromNameCB,"
            "name=gamma found=null)",
            "result=B1"},
           {"GetFrameNodeName(root)"},
           "w98 getframefromname bersarang",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* r = reinterpret_cast<GetNameFn>(f.fn[7][side])(
                   F.clumpNew, "gamma");
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"GetFrameNodeName(A)->Alpha", "result=null"},
           {"GetFrameNodeName(root)"},
           "w98 getframefromname root tidak ketemu",
           [&](int side) {
               Fixture& F = g_fix[side];
               void* r = reinterpret_cast<GetNameFn>(f.fn[7][side])(
                   F.clumpNew, "root");
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RwFrameForAllChildren(root,FillFrameArrayCB,"
            "frameArray)",
            "frameArray [3]=A [5]=B1 [7]=A1 [9]=C"},
           {"[99]=", "BadVirtual"},
           "w98 fillframearray root dikecualikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               reinterpret_cast<FillFn>(f.fn[8][side])(
                   F.clumpNew, F.frameArray);
               dumpFrameArray();
           });
}

DT_TEST(wave98, w98_clump_setids,
        "_ZN15CClumpModelInfo11SetFrameIdsEP24RwObjectNameIdAssocation",
        "_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv") {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_setids)) return;
    using SetIdsFn = void (*)(void*, void*);
    using RendererFn = void* (*)(void*, void*);
    struct Entry {
        const char* name;
        int32_t hierId;
        uint32_t flags;
    };
    script(c,
           {"SetFrameHierarchyId(B2,42)",
            "SetFrameHierarchyId(B,44)",
            "ids root=99 A=3 B=44 C=9 A1=7 B1=5 B2=42"},
           {",43)", ",46)", "SetFrameHierarchyId(A1",
            "BadVirtual"},
           "w98 setframeids cocok kedua flags-skip tak-ketemu",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.self, 0x40, F.clumpNew);
               Entry entries[] = {{"shared", 42, 0},
                                  {"shared", 43, 0},
                                  {"beta", 44, 1},
                                  {"beta", 44, 0},
                                  {"missing", 46, 0},
                                  {nullptr, 0, 0}};
               reinterpret_cast<SetIdsFn>(f.fn[9][side])(F.self,
                                                         entries);
               dumpIds();
           });
    script(c, {"ids root=99 A=3 B=0 C=9 A1=7 B1=5 B2=0"},
           {"RwFrameForAllChildren", "SetFrameHierarchyId"},
           "w98 setframeids daftar kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.self, 0x40, F.clumpNew);
               Entry entries[] = {{nullptr, 0, 0}};
               reinterpret_cast<SetIdsFn>(f.fn[9][side])(F.self,
                                                         entries);
               dumpIds();
           });
    script(c,
           {"SetAtomicRenderCallback(atomic0,renderCb)",
            "SetAtomicRenderCallback(atomic1,null)",
            "SetAtomicRenderCallback(null,renderCb)",
            "result=atomic0", "result=atomic1", "result=null"},
           {"BadVirtual"},
           "w98 setatomicrenderercb data null atomic null",
           [&](int side) {
               Fixture& F = g_fix[side];
               auto fn = reinterpret_cast<RendererFn>(f.fn[1][side]);
               void* r0 = fn(F.atomics[0],
                             reinterpret_cast<void*>(
                                 &rec_DummyRender));
               out(std::string("result=") + tagPtr(r0));
               void* r1 = fn(F.atomics[1], nullptr);
               out(std::string("result=") + tagPtr(r1));
               void* r2 = fn(nullptr,
                             reinterpret_cast<void*>(
                                 &rec_DummyRender));
               out(std::string("result=") + tagPtr(r2));
           });
}

DT_TEST(wave98, w98_clump_pipe,
        "_ZN15CClumpModelInfo8SetClumpEP7RpClump") {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pipe)) return;
    using SetClumpFn = void (*)(void*, void*);
    script(c,
           {"Get2DEffectAtomic(clumpOld)->atomic2dOld",
            "Get2DEffectAtomic(clumpNew)->atomic2dNew",
            "SetClumpModelInfo(clumpNew,self)",
            "AddTexDictionaryRef(self)",
            "GetAnimFileIndex(self)->-1",
            "RpClumpForAllAtomics(clumpNew,staticCb0,self)",
            "AtomicSetup(atomic0)",
            "CustomCarPipeAtomicSetup(atomic1)",
            "GetFirstAtomic(clumpNew)->null",
            "state num2d=12 flags=0x0 rwObj=clumpNew "
            "animIdx=-1"},
           {"AddAnimBlockRef", "RpSkinGeometryGetSkin",
            "AtomicSetup(atomic1)", "BadVirtual"},
           "w98 setclump 2d pipe cbpc ccpc first-null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.self, 0x27, 10);
               wr<void*>(F.self, 0x40, F.clumpOld);
               wr<uint64_t>(F.self, 0x48, ~0ull);
               wr<int32_t>(F.pluginOld, 0, 3);
               wr<int32_t>(F.pluginNew, 0, 5);
               g_pre.twoDOld = 1;
               g_pre.twoDNew = 1;
               g_pre.firstAtomic = 0;
               g_pre.cbpc[0] = 1;
               g_pre.ccpc[1] = 1;
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSelf();
           });
    script(c,
           {"SetClumpModelInfo(null,self)",
            "GetAnimFileIndex(self)->7", "AddAnimBlockRef(7)",
            "RpClumpForAllAtomics(null,staticCb0,self)",
            "RpClumpForAllAtomics(null)->null tanpa iterasi",
            "GetFirstAtomic(null)->null",
            "state num2d=10 flags=0x0 rwObj=null animIdx=7"},
           {"Get2DEffectAtomic", "AtomicSetup", "BadVirtual"},
           "w98 setclump clump null sink tetap dipanggil",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.self, 0x27, 10);
               wr<uint64_t>(F.self, 0x48, 7);
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(F.self,
                                                          nullptr);
               dumpSelf();
           });
    script(c,
           {"AddAnimBlockRef(0)",
            "RpSkinGeometryGetSkin(geom)->null",
            "state num2d=253 flags=0x0 rwObj=clumpNew "
            "animIdx=0"},
           {"GetAnimHierarchyFromClump", "IsCBPCPipelineAttached",
            "BadVirtual"},
           "w98 setclump plugin null wrap uint8 skin absen",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.self, 0x27, 2);
               wr<void*>(F.self, 0x40, F.clumpOld);
               wr<uint64_t>(F.self, 0x48, 0);
               wr<int32_t>(F.pluginOld, 0, 5);
               wr<void*>(F.geom2dNew, 0x40, nullptr);
               g_pre.twoDOld = 1;
               g_pre.twoDNew = 1;
               g_pre.atomicCount = 0;
               g_pre.firstAtomic = 1;
               g_pre.skinPresent = 0;
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSelf();
           });
}

// Klaim SetClump ada di w98_clump_pipe; case ini memanggil
// literal jalur skin-nya tanpa klaim ulang.
DT_TEST(wave98, w98_clump_skin) {
    using namespace wave98;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_skin)) return;
    using SetClumpFn = void (*)(void*, void*);
    auto seedSkin = [&](int side, uint16_t flags) {
        Fixture& F = g_fix[side];
        wr<uint16_t>(F.self, 0x2C, flags);
        wr<uint64_t>(F.self, 0x48, ~0ull);
        g_pre.firstAtomic = 1;
        g_pre.skinPresent = 1;
    };
    script(c,
           {"RpClumpForAllAtomics(clumpNew,staticCb1,null)",
            "GetAnimHierarchyFromFrame(A)->hier2",
            "RpSkinAtomicSetHAnimHierarchy(atomic2,hier2)",
            "skinState scale=2.000000 hierFlags=0x1111 "
            "hier2Flags=0x2222 weightsCalls=0"},
           {"RpSkinGetVertexBoneWeights",
            "GetAnimHierarchyFromClump", "scale=2.400000",
            "BadVirtual"},
           "w98 setclump skin kompleks bit9 semua atomic",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkin(side, 0x200);
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSelf();
               dumpSkin();
           });
    script(c,
           {"GetAnimHierarchyFromClump(clumpNew)->hier",
            "RpClumpForAllAtomics(clumpNew,staticCb1,hier)",
            "RpSkinAtomicSetHAnimHierarchy(atomic0,hier)",
            "RpClumpForAllAtomics(clumpNew)->null stop@atomic0",
            "skinState scale=2.400000 hierFlags=0x3000 "
            "hier2Flags=0x2222 weightsCalls=4 "
            "weights=0.250000,0.250000,0.250000,0.250000,"
            "1.000000,0.000000,0.000000,0.000000,"
            "0.125000,0.125000,0.250000,0.500000"},
           {"RpSkinAtomicSetHAnimHierarchy(atomic1", "BadVirtual"},
           "w98 setclump skin nonkompleks skala bobot flags",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkin(side, 0);
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSelf();
               dumpSkin();
           });
    script(c,
           {"skinState scale=2.400000 hierFlags=0x3000 "
            "hier2Flags=0x2222 weightsCalls=1 "
            "weights=1.000000,1.000000,1.000000,1.000000"},
           {"BadVirtual"},
           "w98 setclump skin bobot null",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkin(side, 0);
               g_pre.weightsPresent = 0;
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSkin();
           });
    script(c,
           {"skinState scale=2.400000 hierFlags=0x3000 "
            "hier2Flags=0x2222 weightsCalls=1"},
           {"BadVirtual"},
           "w98 setclump skin numvertices nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedSkin(side, 0);
               wr<int32_t>(F.geom, 0x1C, 0);
               reinterpret_cast<SetClumpFn>(f.fn[0][side])(
                   F.self, F.clumpNew);
               dumpSkin();
           });
}
