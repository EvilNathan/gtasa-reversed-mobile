// Differential A/B wave 109: kantong CRealTimeShadow
// non-gate yang ditunjuk wave108: SetShadowedObject 516 +
// Update 528 + Render 124 = 3 simbol, 1168 byte, 389
// byte/simbol. HEAD b0f0832 (wave108), verified
// 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.407 baris / 1.383 nama unik, semuanya
// `reversed`; sesudah file ini 1.404 / 1.380, cases
// 15.259 -> 15.262. Tiga simbol ini belum diklaim DT_TEST
// mana pun (SetShadowedObject/Update hanya muncul sebagai
// sink GOT di wave107, Render tidak muncul sama sekali).
// DrawBorderAroundTexture 8-byte gate delegasi murni ke
// CShadowCamera::DrawOutlineBorder TIDAK ikut (gate saja
// bukan klaim jujur); GetShadowRwTexture 12-byte getter
// juga tidak ikut. Kantong nominal lebih murah semuanya
// sudah ditolak wave39-108 (dtor 4/8-byte + D0, gate/
// skeleton, RQ/ES2/OpenGL, jpeg/png/mpg123/OpenAL,
// NvAPK/NVEvent, CShadowCamera D1/D2 duplikat,
// CustomBuilding gate, MenuScreen/MobileMenu, CPlayerSkin,
// CAEStreamThread, CCheat, TextureDatabaseEntry,
// CPlantColEntEntry, CColStore/CStreaming, C3dMarker,
// CAEAudioHardware, dst.) dan penolakannya tidak gugur
// gelombang ini.
//
// Alasan jujur per simbol (TERAMATI source/game/Renderer/
// RealTimeShadow.{h,cpp} + ShadowCamera.h, ledger):
// permukaan sentuh ketiga badan persis self 0x50
// (m_pPhysical +0, m_ShadowCamera +0x10, m_nNumBlurPass
// +0x1C, m_bGradientDistDisappear +0x20, m_rpObjectType
// +0x24, dua RwSphere +0x30/+0x40), physical fabrikasi
// (RwObject* +0x20, byte tipe +0x5A), RwObject fabrikasi
// (tipe +0, frame +0x08, sphere atomik +0x38, flag resync
// +0x78), frame fabrikasi (matriks +0x20, hanya alamatnya
// yang diteruskan), CShadowCamera fabrikasi (RwCamera* +0,
// tekstur +8, raster RwCamera +0x80), dan sink dispatch
// yang semuanya diganti perekam lewat slot GOT kedua DSO
// persis pola wave37-108: CRealTimeShadow::Destroy (sudah
// diklaim wave28 sebagai badan, di sini sink),
// _rpAtomicResyncInterpolatedSphere,
// RpClumpGetBoundingSphere, RwV3dTransformPoints,
// CShadowCamera::SetFrustum/SetCenter/Update(RpAtomic)/
// Update(RpClump,bool,CPed*)/RasterGradient/
// ShadowRasterRender (semuanya sudah diklaim wave28/106
// sebagai badan, di sini sink), CPed::IsPlayer. Global
// dialihkan ke storage fabrikasi per sisi lewat slot GOT:
// MobileSettings::settings (quality int32 +0xD8) dan
// g_realTimeShadowMan (MB camera ptr +0x150, kamera
// gradient embedded +0x160). memcpy sphere atomik
// SENGAJA tidak dipatch: kedua sisi menjalankan libc yang
// sama atas sphere fabrikasi dan hasilnya dibandingkan
// sebagai state; perilaku memcpy tidak diklaim. Yang
// dibandingkan persis badan ketiga fungsi: store
// m_pPhysical sebelum cek null (quirk: rwObject null
// return false tapi physical tetap terpasang), store
// m_rpObjectType sebelum validasi, Destroy+false untuk
// tipe di luar 1/2/3, resync hanya bila flag bit1,
// salinan sphere atomik, sphere clump lewat sink, tipe 3
// tanpa setup sphere (frustum/center dari sphere basi,
// quirk), radius world disalin sebelum transform, urutan
// transform -> SetFrustum(radius*1.1f) -> SetCenter(world
// centre) -> return true; Update: transform hanya tipe
// 1/2, gerbang ped (quality==2 && (byte&7)==3 &&
// IsPlayer, short-circuit persis), frustum/center selalu,
// dispatch atomik vs clump (isVehicle dibaca ulang dari
// byte physical), raster dari kamera, blur-pass hanya
// men-null-kan raster gradient bila MB camera absen
// (tidak pernah blur, quirk), RasterGradient hanya bila
// quality dibaca ulang != 2 && gradient-disappear,
// return tekstur yang dibaca sesudah gradient; Render:
// floor-div/mod 4 (negatif remainder 0..3), koordinat
// rem/quot*0.2f+0.02f/+0.22f, argumen float diabaikan.
// Perilaku di seberang sink (isi Destroy/resync/sphere
// clump/transform asli, matematika kamera bayangan,
// IsPlayer asli, render raster asli) bukan badan ketiga
// fungsi ini dan tidak diklaim.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-108 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg, deflate/
// trees, png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding renderer gate,
// RwRenderState, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware, p2core,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas/InteriorOffice, Main/Entity/Renderer/
// World, Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen, CPlayerSkin,
// CAEStreamThread, CPlantColEntEntry, C3dMarker, gate/
// skeleton kecil wave61-108, DrawBorderAroundTexture gate
// 8-byte + GetShadowRwTexture getter 12-byte kelas ini,
// kantong wave92-108 yang sudah tuntas). Kandidat
// berikutnya: CCredits::RenderCredits 24804 byte satu
// simbol (0x5479C4) -- sesudah kantong ini tidak ada lagi
// cluster parsial murah yang belum ditolak; nilai badan
// RenderCredits per sink sebelum mengklaim apa pun.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RwV3dTransformPoints perekam menulis out = in +
// translasi matriks fabrikasi (+0x30..+0x38 dari alamat
// matriks yang diterima); matriks 0x20 (frame null, hanya
// aritmetika pointer badan) tidak di-deref, out ditulis
// preset (7,8,9). RpClumpGetBoundingSphere perekam
// menulis sphere preset (-1,-2,-3,r=4). Destroy perekam
// mode 0 membersihkan physical/type/camera seperti badan
// aslinya, mode 1 hanya mencatat, mode 2 mengotori
// used/radius -- badan harus return false tanpa menulis
// ulang apa pun sesudahnya. Skrip mutasi lain: resync
// menimpa sphere atomik sebelum memcpy badan, sphere
// clump menukar rwObject physical + tipe rw + m_rpObjectType
// (badan memakai variabel lokalnya), transform menimpa
// radius lokal (frustum membacanya ulang) atau
// m_rpObjectType (dispatch Update membacanya ulang),
// SetFrustum menimpa centre world (SetCenter membacanya)
// atau menukar m_ShadowCamera, SetCenter membalik byte
// tipe physical (isVehicle dibaca sesudahnya), IsPlayer
// membalik byte tipe physical, Update kamera membalik
// quality/blur/MB-ptr sebelum keputusan gradient,
// RasterGradient menukar tekstur (return membacanya
// ulang). Perekam lain hanya mencatat argumen persis +
// snapshot state dan mengembalikan preset. Tidak ada
// physical/rwObject/frame/kamera hidup: semua yang
// disentuh badan adalah log perekam + fabrikasi per sisi.
// Model-check hadir+absen per skrip memastikan kedua sisi
// yang sama-sama no-op tidak lulus diam-diam. Return bool
// dibandingkan hanya bit0-nya; argumen bool sink dicatat
// bit0-nya. Cabang yang sengaja tidak dibandingkan:
// physical null pada SetShadowedObject dan pada Update
// quality==2 (deref unchecked), rwObject null pada Update
// tipe 1/2 (frame di-deref unchecked), m_ShadowCamera
// null / RwCamera null pada Update (deref unchecked),
// index Render dekat INT32_MAX (overflow a+3 asli
// BELUM TERBUKTI menurut source), dan isi di seberang
// semua sink.
//
// Klaim file ini: 3 simbol, 3 case, semua `reversed`,
// dipanggil literal di body case-nya:
//   w109_rtshadow_set    CRealTimeShadow::
//                        SetShadowedObject 0x6DC400
//   w109_rtshadow_update CRealTimeShadow::Update 0x6DC6F0
//   w109_rtshadow_render CRealTimeShadow::Render 0x6DC914
//
// BELUM TERBUKTI: file ini belum dijalankan di perangkat
// (ADB offline saat ditulis); slot GOT sink+global belum
// terverifikasi ada di kedua DSO; verified tidak naik
// karena file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat device-test/tools/
// gen_includes.py; case yang lulus menaikkan tepat simbol
// daftarnya.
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

namespace wave109 {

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
std::string hex8(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
    return buf;
}
std::string vec3(const void* p) {
    return "(" + fnum(rd<float>(p, 0)) + "," +
           fnum(rd<float>(p, 4)) + "," + fnum(rd<float>(p, 8)) +
           ")";
}
std::string sphere(const void* p) {
    return vec3(p) + "r=" + fnum(rd<float>(p, 0xC));
}

// Layout TERAMATI RealTimeShadow.h/ShadowCamera.h +
// RealTimeShadow.cpp: shadow 0x50 (physical +0, used +8,
// fade +9, kamera +0x10, AA +0x18, blur +0x1C, gradient
// +0x20, tipe +0x24, light +0x28, sphere lokal +0x30,
// sphere world +0x40); CShadowCamera 0x10 (RwCamera +0,
// tekstur +8); RwCamera raster +0x80; physical RwObject*
// +0x20 + byte tipe +0x5A; RwObject tipe +0, frame +8,
// sphere +0x38, flag +0x78; frame matriks +0x20 (translasi
// matriks +0x30); settings quality int32 +0xD8; manager
// 0x170 (MB ptr +0x150, kamera gradient +0x160).
struct Fixture {
    alignas(16) unsigned char shadows[2][0x50];
    alignas(16) unsigned char cams[2][0x10];
    alignas(16) unsigned char rwCams[2][0x90];
    alignas(16) unsigned char rasters[3][0x20];
    alignas(16) unsigned char textures[3][0x10];
    alignas(16) unsigned char lights[1][0x10];
    alignas(16) unsigned char physicals[3][0x80];
    alignas(16) unsigned char rwObjects[3][0x90];
    alignas(16) unsigned char frames[3][0x60];
    alignas(16) unsigned char settings[0x100];
    alignas(16) unsigned char manager[0x170];
};
Fixture g_fix[2];
int g_side = 0;

int g_destroyMode = 0; // 0 clear, 1 noop, 2 weird
bool g_mutResync = false;
bool g_mutClump = false;
int g_mutTransform = 0; // 1 radius, 2 type=2+cam, 3 type=3
int g_mutFrustum = 0;   // 1 centre, 2 swap cam
int g_mutCenter = -1;   // >=0: phys byte baru
bool g_mutIsPlayer = false;
int g_mutCamUpdate = 0; // 1 q=2, 2 q=0, 3 blur+MB null
bool g_mutGradient = false;
unsigned g_isPlayerRet = 1;
int g_counts[12] = {0};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>((uintptr_t)0x5EED))
        return "sentinel";
    if (p == reinterpret_cast<const void*>((uintptr_t)0x20))
        return "nullframe+20";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.shadows[i]) return "shadow" + num(i);
        if (p == F.shadows[i] + 0x30)
            return "shadow" + num(i) + ".local";
        if (p == F.shadows[i] + 0x40)
            return "shadow" + num(i) + ".world";
        if (p == F.cams[i]) return "cam" + num(i);
        if (p == F.rwCams[i]) return "rwCam" + num(i);
    }
    for (int i = 0; i < 3; ++i) {
        if (p == F.rasters[i]) return "raster" + num(i);
        if (p == F.textures[i]) return "texture" + num(i);
        if (p == F.physicals[i]) return "phys" + num(i);
        if (p == F.rwObjects[i]) return "rw" + num(i);
        if (p == F.rwObjects[i] + 0x38)
            return "rw" + num(i) + ".sphere";
        if (p == F.frames[i]) return "frame" + num(i);
        if (p == F.frames[i] + 0x20)
            return "matrix" + num(i);
    }
    if (p == F.lights[0]) return "light0";
    if (p == F.settings) return "settings";
    if (p == F.manager) return "manager";
    if (p == F.manager + 0x160) return "gradCam";
    return "other";
}
std::string snap(const void* shadow) {
    Fixture& F = g_fix[g_side];
    return "phys=" + tagPtr(rd<void*>(shadow, 0)) +
           ",type=" + num(rd<uint32_t>(shadow, 0x24)) +
           ",cam=" + tagPtr(rd<void*>(shadow, 0x10)) +
           ",quality=" + num(rd<int32_t>(F.settings, 0xD8));
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
void rec_destroy(void* shadow) {
    ++g_counts[0];
    out("CRealTimeShadow::Destroy[sink](" + tagPtr(shadow) +
        "," + snap(shadow) + ",mode=" + num(g_destroyMode) + ")");
    if (g_destroyMode == 0) {
        wr<void*>(shadow, 0, nullptr);
        wr<uint32_t>(shadow, 0x24, 0xFFFFFFFFu);
        wr<void*>(shadow, 0x10, nullptr);
    } else if (g_destroyMode == 2) {
        static_cast<unsigned char*>(shadow)[8] = 0xEE;
        wr<float>(shadow, 0x30 + 0xC, 123.0f);
    }
}
void rec_resync(void* rw) {
    ++g_counts[1];
    out("_rpAtomicResyncInterpolatedSphere[sink](" + tagPtr(rw) +
        ",sphere=" + sphere(static_cast<char*>(rw) + 0x38) +
        (g_mutResync ? ",mutate" : "") + ")");
    if (g_mutResync) {
        wr<float>(rw, 0x38, 4.0f);
        wr<float>(rw, 0x3C, 5.0f);
        wr<float>(rw, 0x40, 6.0f);
        wr<float>(rw, 0x44, 7.0f);
    }
}
void rec_clumpSphere(void* rw, void* outSphere, unsigned inc) {
    ++g_counts[2];
    Fixture& F = g_fix[g_side];
    out("RpClumpGetBoundingSphere[sink](" + tagPtr(rw) + "," +
        tagPtr(outSphere) + ",inc=" + num(inc & 1u) +
        (g_mutClump ? ",mutate" : "") + ")");
    wr<float>(outSphere, 0, -1.0f);
    wr<float>(outSphere, 4, -2.0f);
    wr<float>(outSphere, 8, -3.0f);
    wr<float>(outSphere, 0xC, 4.0f);
    if (g_mutClump) {
        // Badan memakai variabel lokal rwObject/type:
        // tukar keduanya di fabrikasi + m_rpObjectType.
        wr<void*>(F.physicals[1], 0x20, (void*)F.rwObjects[2]);
        F.rwObjects[1][0] = 3;
        wr<uint32_t>(F.shadows[0], 0x24, 99);
    }
}
void rec_transform(void* outPts, const void* inPts, int32_t count,
                   const void* matrix) {
    ++g_counts[3];
    Fixture& F = g_fix[g_side];
    out("RwV3dTransformPoints[sink](out=" + tagPtr(outPts) +
        ",in=" + tagPtr(inPts) + ",count=" + num(count) +
        ",matrix=" + tagPtr(matrix) + ",inV=" + vec3(inPts) +
        ",outRadiusBefore=" + fnum(rd<float>(outPts, 0xC)) +
        (g_mutTransform ? ",mutate" + num(g_mutTransform) : "") +
        ")");
    float v[3] = {rd<float>(inPts, 0), rd<float>(inPts, 4),
                  rd<float>(inPts, 8)};
    if (matrix ==
        reinterpret_cast<const void*>((uintptr_t)0x20)) {
        v[0] = 7.0f;
        v[1] = 8.0f;
        v[2] = 9.0f;
    } else {
        v[0] += rd<float>(matrix, 0x30);
        v[1] += rd<float>(matrix, 0x34);
        v[2] += rd<float>(matrix, 0x38);
    }
    wr<float>(outPts, 0, v[0]);
    wr<float>(outPts, 4, v[1]);
    wr<float>(outPts, 8, v[2]);
    if (g_mutTransform == 1) {
        wr<float>(const_cast<void*>(inPts), 0, 100.0f);
        wr<float>(const_cast<void*>(inPts), 0xC, 10.0f);
    } else if (g_mutTransform == 2 || g_mutTransform == 3) {
        void* shadow = static_cast<char*>(outPts) - 0x40;
        wr<uint32_t>(shadow, 0x24,
                     g_mutTransform == 2 ? 2u : 3u);
        if (g_mutTransform == 2)
            wr<void*>(shadow, 0x10, (void*)F.cams[1]);
    }
}
void* rec_setFrustum(void* cam, float frustum) {
    ++g_counts[4];
    Fixture& F = g_fix[g_side];
    out("CShadowCamera::SetFrustum[sink](" + tagPtr(cam) + "," +
        fnum(frustum) +
        (g_mutFrustum ? ",mutate" + num(g_mutFrustum) : "") +
        ")->sentinel");
    if (g_mutFrustum == 1) {
        wr<float>(F.shadows[0], 0x40, 7.0f);
        wr<float>(F.shadows[0], 0x44, 8.0f);
        wr<float>(F.shadows[0], 0x48, 9.0f);
    } else if (g_mutFrustum == 2) {
        wr<void*>(F.shadows[0], 0x10, (void*)F.cams[1]);
    }
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}
void* rec_setCenter(void* cam, void* center) {
    ++g_counts[5];
    Fixture& F = g_fix[g_side];
    out("CShadowCamera::SetCenter[sink](" + tagPtr(cam) + "," +
        tagPtr(center) + "," + vec3(center) +
        (g_mutCenter >= 0 ? ",mutatePhysByte" : "") +
        ")->sentinel");
    if (g_mutCenter >= 0) {
        void* phys = rd<void*>(F.shadows[0], 0);
        if (phys)
            static_cast<unsigned char*>(phys)[0x5A] =
                (unsigned char)g_mutCenter;
    }
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}
unsigned rec_isPlayer(const void* phys) {
    ++g_counts[6];
    out("CPed::IsPlayer[sink](" + tagPtr(phys) + ",byte=" +
        num(static_cast<const unsigned char*>(phys)[0x5A]) +
        (g_mutIsPlayer ? ",mutate" : "") + ")->" +
        num(g_isPlayerRet & 1u));
    if (g_mutIsPlayer)
        const_cast<unsigned char*>(
            static_cast<const unsigned char*>(phys))[0x5A] = 2;
    return g_isPlayerRet & 1u;
}
void mutCamUpdate() {
    Fixture& F = g_fix[g_side];
    if (g_mutCamUpdate == 1)
        wr<int32_t>(F.settings, 0xD8, 2);
    else if (g_mutCamUpdate == 2)
        wr<int32_t>(F.settings, 0xD8, 0);
    else if (g_mutCamUpdate == 3) {
        wr<uint32_t>(F.shadows[0], 0x1C, 5);
        wr<void*>(F.manager, 0x150, nullptr);
    }
}
void* rec_camUpdateAtomic(void* cam, void* rw) {
    ++g_counts[7];
    out("CShadowCamera::UpdateAtomic[sink](" + tagPtr(cam) +
        "," + tagPtr(rw) +
        (g_mutCamUpdate ? ",mutate" + num(g_mutCamUpdate) : "") +
        ")->sentinel");
    mutCamUpdate();
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}
void* rec_camUpdateClump(void* cam, void* rw, unsigned isVehicle,
                         void* ped) {
    ++g_counts[8];
    out("CShadowCamera::UpdateClump[sink](" + tagPtr(cam) + "," +
        tagPtr(rw) + ",vehicle=" + num(isVehicle & 1u) +
        ",ped=" + tagPtr(ped) +
        (g_mutCamUpdate ? ",mutate" + num(g_mutCamUpdate) : "") +
        ")->sentinel");
    mutCamUpdate();
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}
void* rec_rasterGradient(void* cam, void* raster) {
    ++g_counts[9];
    Fixture& F = g_fix[g_side];
    out("CShadowCamera::RasterGradient[sink](" + tagPtr(cam) +
        "," + tagPtr(raster) +
        (g_mutGradient ? ",mutateTexture" : "") + ")->sentinel");
    if (g_mutGradient)
        wr<void*>(F.cams[0], 8, (void*)F.textures[1]);
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}
void* rec_shadowRasterRender(void* cam, void* coords) {
    ++g_counts[10];
    out("CShadowCamera::ShadowRasterRender[sink](" + tagPtr(cam) +
        ",coords=(" + fnum(rd<float>(coords, 0)) + "," +
        fnum(rd<float>(coords, 4)) + "," +
        fnum(rd<float>(coords, 8)) + "," +
        fnum(rd<float>(coords, 0xC)) + "))->sentinel");
    return reinterpret_cast<void*>((uintptr_t)0x5EED);
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int i = 0; i < 2; ++i) {
        unsigned char* sh = F.shadows[i];
        wr<void*>(sh, 0, nullptr);
        sh[8] = 0x11;
        sh[9] = (unsigned char)(int8_t)-3;
        for (int k = 0xA; k < 0x10; ++k)
            sh[k] = (unsigned char)(0xA0 + k);
        wr<void*>(sh, 0x10, (void*)F.cams[i]);
        sh[0x18] = 1;
        for (int k = 0x19; k < 0x1C; ++k) sh[k] = 0xB0;
        wr<uint32_t>(sh, 0x1C, 0);
        sh[0x20] = 0;
        for (int k = 0x21; k < 0x24; ++k) sh[k] = 0xC0;
        wr<uint32_t>(sh, 0x24, 77 + (uint32_t)i);
        wr<void*>(sh, 0x28, (void*)F.lights[0]);
        float s = i == 0 ? 1.0f : -1.0f;
        wr<float>(sh, 0x30, 5.0f * s);
        wr<float>(sh, 0x34, 6.0f * s);
        wr<float>(sh, 0x38, 7.0f * s);
        wr<float>(sh, 0x3C, i == 0 ? 2.0f : 3.0f);
        wr<float>(sh, 0x40, 50.0f * s);
        wr<float>(sh, 0x44, 60.0f * s);
        wr<float>(sh, 0x48, 70.0f * s);
        wr<float>(sh, 0x4C, i == 0 ? 9.0f : 8.0f);
        wr<void*>(F.cams[i], 0, (void*)F.rwCams[i]);
        wr<void*>(F.cams[i], 8, (void*)F.textures[i]);
        wr<void*>(F.rwCams[i], 0x80, (void*)F.rasters[i]);
    }
    const float trans[3][3] = {{10, 20, 30},
                               {100, 200, 300},
                               {-1, -2, -3}};
    for (int i = 0; i < 3; ++i) {
        wr<void*>(F.physicals[i], 0x20, (void*)F.rwObjects[i]);
        F.physicals[i][0x5A] = (unsigned char)(i == 1 ? 2 : i);
        F.rwObjects[i][0] = (unsigned char)(i + 1);
        wr<void*>(F.rwObjects[i], 8, (void*)F.frames[i]);
        wr<float>(F.rwObjects[i], 0x38, 1.0f);
        wr<float>(F.rwObjects[i], 0x3C, 2.0f);
        wr<float>(F.rwObjects[i], 0x40, 3.0f);
        wr<float>(F.rwObjects[i], 0x44, 2.5f);
        F.rwObjects[i][0x78] = 0;
        wr<float>(F.frames[i], 0x50, trans[i][0]);
        wr<float>(F.frames[i], 0x54, trans[i][1]);
        wr<float>(F.frames[i], 0x58, trans[i][2]);
    }
    wr<int32_t>(F.settings, 0xD8, 2);
    for (int k = 0; k < 0x170; ++k)
        F.manager[k] = (unsigned char)(0xD0 + (k & 0xF));
    wr<void*>(F.manager, 0x150, (void*)F.textures[2]);
    g_destroyMode = 0;
    g_mutResync = false;
    g_mutClump = false;
    g_mutTransform = 0;
    g_mutFrustum = 0;
    g_mutCenter = -1;
    g_mutIsPlayer = false;
    g_mutCamUpdate = 0;
    g_mutGradient = false;
    g_isPlayerRet = 1;
}
void setShadow(int side, int pid, uint32_t type, uint32_t blur,
               int gradient) {
    Fixture& F = g_fix[side];
    wr<void*>(F.shadows[0], 0,
              pid < 0 ? nullptr : (void*)F.physicals[pid]);
    wr<uint32_t>(F.shadows[0], 0x24, type);
    wr<uint32_t>(F.shadows[0], 0x1C, blur);
    F.shadows[0][0x20] = (unsigned char)gradient;
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        unsigned char* sh = F.shadows[i];
        std::string pad;
        for (int k = 0xA; k < 0x10; ++k) pad += hex8(sh[k]);
        out("shadow" + num(i) + " phys=" +
            tagPtr(rd<void*>(sh, 0)) + " used=" + num(sh[8]) +
            " fade=" + num((int)(int8_t)sh[9]) + " pad=" + pad +
            " cam=" + tagPtr(rd<void*>(sh, 0x10)) +
            " aa=" + num(sh[0x18]) +
            " blur=" + num(rd<uint32_t>(sh, 0x1C)) +
            " grad=" + num(sh[0x20]) +
            " type=" + num(rd<uint32_t>(sh, 0x24)) +
            " light=" + tagPtr(rd<void*>(sh, 0x28)) +
            " local=" + sphere(sh + 0x30) +
            " world=" + sphere(sh + 0x40));
    }
    std::string s = "phys/rw:";
    for (int i = 0; i < 3; ++i) {
        s += " [" + num(i) + "]rw=" +
             tagPtr(rd<void*>(F.physicals[i], 0x20)) + "/byte" +
             num(F.physicals[i][0x5A]) + "/rwtype" +
             num(F.rwObjects[i][0]) + "/frame=" +
             tagPtr(rd<void*>(F.rwObjects[i], 8)) + "/flag" +
             num(F.rwObjects[i][0x78]);
    }
    out(s);
    std::string emb;
    for (int k = 0x160; k < 0x170; ++k) emb += hex8(F.manager[k]);
    out("mgr mb=" + tagPtr(rd<void*>(F.manager, 0x150)) +
        " gradEmb=" + emb +
        " quality=" + num(rd<int32_t>(F.settings, 0xD8)) +
        " cam0tex=" + tagPtr(rd<void*>(F.cams[0], 8)));
    out("counts destroy=" + num(g_counts[0]) +
        " resync=" + num(g_counts[1]) +
        " clumpSphere=" + num(g_counts[2]) +
        " transform=" + num(g_counts[3]) +
        " frustum=" + num(g_counts[4]) +
        " center=" + num(g_counts[5]) +
        " isPlayer=" + num(g_counts[6]) +
        " camAtomic=" + num(g_counts[7]) +
        " camClump=" + num(g_counts[8]) +
        " gradient=" + num(g_counts[9]) +
        " rasterRender=" + num(g_counts[10]));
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

constexpr uint32_t kM_set = 1u << 0;
constexpr uint32_t kM_update = 1u << 1;
constexpr uint32_t kM_render = 1u << 2;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN15CRealTimeShadow7DestroyEv",
     reinterpret_cast<void*>(&rec_destroy), kM_set},
    {"_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic",
     reinterpret_cast<void*>(&rec_resync), kM_set},
    {"_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb",
     reinterpret_cast<void*>(&rec_clumpSphere), kM_set},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
     reinterpret_cast<void*>(&rec_transform), kM_set | kM_update},
    {"_ZN13CShadowCamera10SetFrustumEf",
     reinterpret_cast<void*>(&rec_setFrustum), kM_set | kM_update},
    {"_ZN13CShadowCamera9SetCenterEP5RwV3d",
     reinterpret_cast<void*>(&rec_setCenter), kM_set | kM_update},
    {"_ZNK4CPed8IsPlayerEv",
     reinterpret_cast<void*>(&rec_isPlayer), kM_update},
    {"_ZN13CShadowCamera6UpdateEP8RpAtomic",
     reinterpret_cast<void*>(&rec_camUpdateAtomic), kM_update},
    {"_ZN13CShadowCamera6UpdateEP7RpClumpbP4CPed",
     reinterpret_cast<void*>(&rec_camUpdateClump), kM_update},
    {"_ZN13CShadowCamera14RasterGradientEP8RwRaster",
     reinterpret_cast<void*>(&rec_rasterGradient), kM_update},
    {"_ZN13CShadowCamera18ShadowRasterRenderEP5RwV2d",
     reinterpret_cast<void*>(&rec_shadowRasterRender), kM_render},
};

struct Fns {
    void* fn[3][2];
};
const char* const kClaimNames[3] = {
    "_ZN15CRealTimeShadow17SetShadowedObjectEP9CPhysical",
    "_ZN15CRealTimeShadow6UpdateEv",
    "_ZN15CRealTimeShadow6RenderEif",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 3; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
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
    auto patchName = [&](int side, const char* name, void* value,
                         bool& found) {
        if (side)
            patchSlots(side, std::string("rev_") + name, value,
                       found);
        patchSlots(side, name, value, found);
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            patchName(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w109 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"_ZN14MobileSettings8settingsE", (void*)F.settings,
             kM_update},
            {"g_realTimeShadowMan", (void*)F.manager, kM_update},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w109 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w109 GOT patch sink+global CRealTimeShadow");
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

} // namespace wave109

// ------------------------------------------------------------- cases
DT_TEST(wave109, w109_rtshadow_set,
        "_ZN15CRealTimeShadow17SetShadowedObjectEP9CPhysical") {
    using namespace wave109;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_set)) return;
    using Fn = unsigned (*)(void*, void*);
    auto call = [&](int side, int pid) {
        unsigned ret = reinterpret_cast<Fn>(f.fn[0][side])(
            g_fix[side].shadows[0], g_fix[side].physicals[pid]);
        out("ret=" + num(ret & 1u));
        dumpState();
    };
    script(c,
           {"ret=0", "shadow0 phys=phys0", "type=77",
            "local=(5.000000,6.000000,7.000000)r=2.000000",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=0 center=0"},
           {"[sink]"},
           "w109 set rwObject null physical tetap terpasang",
           [&](int side) {
               wr<void*>(g_fix[side].physicals[0], 0x20, nullptr);
               call(side, 0);
           });
    script(c,
           {"CRealTimeShadow::Destroy[sink](shadow0,phys=phys0,"
            "type=0,cam=cam0,quality=2,mode=0)",
            "Destroy[sink](shadow0,phys=phys0,type=4",
            "Destroy[sink](shadow0,phys=phys0,type=255",
            "shadow0 phys=null", "type=4294967295",
            "shadow0 phys=phys0", "type=4",
            "used=238", "local=(5.000000,6.000000,7.000000)"
            "r=123.000000",
            "counts destroy=3"},
           {"SetFrustum[sink]", "RwV3dTransformPoints[sink]"},
           "w109 set tipe buruk destroy mode clear noop weird",
           [&](int side) {
               const int types[3] = {0, 4, 255};
               for (int v = 0; v < 3; ++v) {
                   if (v > 0) seedBase(side);
                   g_fix[side].rwObjects[0][0] =
                       (unsigned char)types[v];
                   g_destroyMode = v;
                   call(side, 0);
               }
           });
    script(c,
           {"RwV3dTransformPoints[sink](out=shadow0.world,"
            "in=shadow0.local,count=1,matrix=matrix0,"
            "inV=(1.000000,2.000000,3.000000),"
            "outRadiusBefore=2.500000)",
            "CShadowCamera::SetFrustum[sink](cam0,2.750000)",
            "CShadowCamera::SetCenter[sink](cam0,shadow0.world,"
            "(11.000000,22.000000,33.000000))",
            "ret=1", "type=1",
            "local=(1.000000,2.000000,3.000000)r=2.500000",
            "world=(11.000000,22.000000,33.000000)r=2.500000"},
           {"ResyncInterpolatedSphere[sink]",
            "RpClumpGetBoundingSphere[sink]", "Destroy[sink]"},
           "w109 set atomik flag bersih salin sphere",
           [&](int side) { call(side, 0); });
    script(c,
           {"_rpAtomicResyncInterpolatedSphere[sink](rw0,"
            "sphere=(1.000000,2.000000,3.000000)r=2.500000,"
            "mutate)",
            "local=(4.000000,5.000000,6.000000)r=7.000000",
            "world=(14.000000,25.000000,36.000000)r=7.000000",
            "SetFrustum[sink](cam0,7.700000)",
            "matrix=nullframe+20",
            "world=(7.000000,8.000000,9.000000)r=2.500000"},
           {"RpClumpGetBoundingSphere[sink]"},
           "w109 set atomik resync mutasi frame null",
           [&](int side) {
               g_fix[side].rwObjects[0][0x78] = 0x7A;
               g_mutResync = true;
               call(side, 0);
               seedBase(side);
               wr<void*>(g_fix[side].rwObjects[0], 8, nullptr);
               call(side, 0);
           });
    script(c,
           {"RpClumpGetBoundingSphere[sink](rw1,shadow0.local,"
            "inc=1,mutate)",
            "RwV3dTransformPoints[sink](out=shadow0.world,"
            "in=shadow0.local,count=1,matrix=matrix1,"
            "inV=(-1.000000,-2.000000,-3.000000),"
            "outRadiusBefore=4.000000)",
            "SetFrustum[sink](cam0,4.400000)",
            "SetCenter[sink](cam0,shadow0.world,"
            "(99.000000,198.000000,297.000000))",
            "ret=1", "type=99",
            "[1]rw=rw2/byte2/rwtype3"},
           {"ResyncInterpolatedSphere[sink]", "Destroy[sink]"},
           "w109 set clump sphere sink mutasi lokal",
           [&](int side) {
               g_mutClump = true;
               call(side, 1);
           });
    script(c,
           {"SetFrustum[sink](cam0,2.200000)",
            "SetCenter[sink](cam0,shadow0.world,"
            "(50.000000,60.000000,70.000000))",
            "ret=1", "type=3",
            "local=(5.000000,6.000000,7.000000)r=2.000000",
            "world=(50.000000,60.000000,70.000000)r=9.000000",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=1 center=1"},
           {"RwV3dTransformPoints[sink]",
            "RpClumpGetBoundingSphere[sink]"},
           "w109 set tipe3 sphere basi quirk",
           [&](int side) { call(side, 2); });
    script(c,
           {"SetFrustum[sink](cam0,11.000000)",
            "SetCenter[sink](cam0,shadow0.world,"
            "(7.000000,8.000000,9.000000))",
            "local=(100.000000,2.000000,3.000000)r=10.000000",
            "SetFrustum[sink](cam0,2.750000,mutate2)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=2 "
            "frustum=2 center=2"},
           {},
           "w109 set mutasi radius centre tukar kamera",
           [&](int side) {
               g_mutTransform = 1;
               g_mutFrustum = 1;
               call(side, 0);
               seedBase(side);
               g_mutFrustum = 2;
               call(side, 0);
           });
}

DT_TEST(wave109, w109_rtshadow_update,
        "_ZN15CRealTimeShadow6UpdateEv") {
    using namespace wave109;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_update)) return;
    using Fn = void* (*)(void*);
    auto call = [&](int side) {
        void* ret =
            reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].shadows[0]);
        out("ret=" + tagPtr(ret));
        dumpState();
    };
    script(c,
           {"CPed::IsPlayer[sink](phys2,byte=3)->1",
            "SetFrustum[sink](cam0,2.200000)",
            "SetCenter[sink](cam0,shadow0.world,"
            "(50.000000,60.000000,70.000000))",
            "ret=texture0",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=1 center=1 isPlayer=1 camAtomic=0 "
            "camClump=0 gradient=0"},
           {"RwV3dTransformPoints[sink]", "UpdateAtomic[sink]",
            "UpdateClump[sink]", "RasterGradient[sink]"},
           "w109 update tipe3 quality2 ped tanpa dispatch",
           [&](int side) {
               setShadow(side, 2, 3, 0, 1);
               call(side);
           });
    script(c,
           {"RwV3dTransformPoints[sink](out=shadow0.world,"
            "in=shadow0.local,count=1,matrix=matrix0,"
            "inV=(5.000000,6.000000,7.000000),"
            "outRadiusBefore=9.000000)",
            "CShadowCamera::UpdateAtomic[sink](cam0,rw0)",
            "CShadowCamera::RasterGradient[sink](gradCam,raster0)",
            "ret=texture0",
            "world=(15.000000,26.000000,37.000000)r=9.000000"},
           {"IsPlayer[sink]", "UpdateClump[sink]"},
           "w109 update atomik quality0 gradient raster",
           [&](int side) {
               setShadow(side, 0, 1, 0, 1);
               wr<int32_t>(g_fix[side].settings, 0xD8, 0);
               call(side);
           });
    script(c,
           {"matrix=matrix1",
            "world=(105.000000,206.000000,307.000000)r=9.000000",
            "CShadowCamera::UpdateClump[sink](cam0,rw1,vehicle=1,"
            "ped=null)",
            "ret=texture0"},
           {"IsPlayer[sink]", "UpdateAtomic[sink]",
            "RasterGradient[sink]"},
           "w109 update clump kendaraan quality2",
           [&](int side) {
               setShadow(side, 1, 2, 0, 1);
               call(side);
           });
    script(c,
           {"CPed::IsPlayer[sink](phys1,byte=251)->1",
            "UpdateClump[sink](cam0,rw1,vehicle=0,ped=phys1)",
            "IsPlayer[sink](phys1,byte=251)->0",
            "UpdateClump[sink](cam0,rw1,vehicle=0,ped=null)",
            "IsPlayer[sink](phys1,byte=251,mutate)->1",
            "UpdateClump[sink](cam0,rw1,vehicle=1,ped=phys1)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=3 "
            "frustum=3 center=3 isPlayer=3 camAtomic=0 "
            "camClump=3 gradient=0"},
           {"RasterGradient[sink]", "UpdateAtomic[sink]"},
           "w109 update clump ped player mask byte mutasi",
           [&](int side) {
               for (int v = 0; v < 3; ++v) {
                   if (v > 0) seedBase(side);
                   setShadow(side, 1, 2, 0, 1);
                   g_fix[side].physicals[1][0x5A] = 0xFB;
                   g_isPlayerRet = v == 1 ? 0 : 1;
                   g_mutIsPlayer = v == 2;
                   call(side);
               }
           });
    script(c,
           {"ret=texture0",
            "RasterGradient[sink](gradCam,null)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=2 center=2 isPlayer=0 camAtomic=0 "
            "camClump=0 gradient=1"},
           {"RwV3dTransformPoints[sink]", "UpdateAtomic[sink]",
            "UpdateClump[sink]", "IsPlayer[sink]"},
           "w109 update tipe0 gradient mati tipe4 raster null",
           [&](int side) {
               setShadow(side, 0, 0, 3, 0);
               wr<int32_t>(g_fix[side].settings, 0xD8, 1);
               wr<void*>(g_fix[side].manager, 0x150, nullptr);
               call(side);
               seedBase(side);
               setShadow(side, 0, 4, 3, 1);
               wr<int32_t>(g_fix[side].settings, 0xD8, 3);
               wr<void*>(g_fix[side].manager, 0x150, nullptr);
               call(side);
           });
    script(c,
           {"RasterGradient[sink](gradCam,null)",
            "RasterGradient[sink](gradCam,raster0)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=3 center=3 isPlayer=0 camAtomic=0 "
            "camClump=0 gradient=3"},
           {"UpdateAtomic[sink]", "UpdateClump[sink]"},
           "w109 update matriks blur MB raster gradient",
           [&](int side) {
               const uint32_t blurs[3] = {3, 3, 0};
               for (int v = 0; v < 3; ++v) {
                   if (v > 0) seedBase(side);
                   setShadow(side, 2, 3, blurs[v], 1);
                   wr<int32_t>(g_fix[side].settings, 0xD8, 0);
                   if (v != 1)
                       wr<void*>(g_fix[side].manager, 0x150,
                                 nullptr);
                   call(side);
               }
           });
    script(c,
           {"UpdateAtomic[sink](cam0,rw0,mutate1)",
            "UpdateClump[sink](cam0,rw1,vehicle=1,ped=null,"
            "mutate2)",
            "RasterGradient[sink](gradCam,raster0,mutateTexture)",
            "ret=texture1",
            "UpdateClump[sink](cam1,rw0,vehicle=1,ped=null)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=3 "
            "frustum=4 center=4 isPlayer=0 camAtomic=1 "
            "camClump=2 gradient=2"},
           {},
           "w109 update mutasi quality tekstur tipe dispatch",
           [&](int side) {
               setShadow(side, 0, 1, 0, 1);
               wr<int32_t>(g_fix[side].settings, 0xD8, 0);
               g_mutCamUpdate = 1;
               call(side); // quality 0->2: gradient dilewati
               seedBase(side);
               setShadow(side, 1, 2, 0, 1);
               g_mutCamUpdate = 2;
               call(side); // quality 2->0: gradient jalan
               seedBase(side);
               setShadow(side, 2, 3, 0, 1);
               wr<int32_t>(g_fix[side].settings, 0xD8, 0);
               g_mutGradient = true;
               call(side); // return tekstur baru
               seedBase(side);
               setShadow(side, 0, 1, 0, 0);
               wr<int32_t>(g_fix[side].settings, 0xD8, 0);
               g_mutTransform = 2;
               g_mutCenter = 2;
               call(side); // tipe 1->2 + byte kendaraan
           });
    script(c,
           {"RasterGradient[sink](gradCam,null)",
            "ret=texture0", "matrix=nullframe+20",
            "world=(7.000000,8.000000,9.000000)r=9.000000",
            "UpdateAtomic[sink](cam0,rw0)"},
           {"IsPlayer[sink]", "UpdateClump[sink]"},
           "w109 update physical null frame null",
           [&](int side) {
               setShadow(side, -1, 3, 1, 1);
               wr<int32_t>(g_fix[side].settings, 0xD8, 0);
               wr<void*>(g_fix[side].manager, 0x150, nullptr);
               call(side);
               seedBase(side);
               setShadow(side, 0, 1, 0, 0);
               wr<void*>(g_fix[side].rwObjects[0], 8, nullptr);
               call(side);
           });
}

DT_TEST(wave109, w109_rtshadow_render,
        "_ZN15CRealTimeShadow6RenderEif") {
    using namespace wave109;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_render)) return;
    using Fn = void (*)(void*, int32_t, float);
    auto call = [&](int side, int sid, int32_t index, float scale) {
        reinterpret_cast<Fn>(f.fn[2][side])(g_fix[side].shadows[sid],
                                            index, scale);
    };
    script(c,
           {"ShadowRasterRender[sink](cam0,coords=(0.020000,"
            "0.020000,0.220000,0.220000))",
            "coords=(0.220000,0.020000,0.420000,0.220000)",
            "coords=(0.620000,0.020000,0.820000,0.220000)",
            "coords=(0.020000,0.220000,0.220000,0.420000)",
            "coords=(0.220000,0.220000,0.420000,0.420000)",
            "coords=(0.620000,-0.180000,0.820000,0.020000)",
            "coords=(0.420000,-0.180000,0.620000,0.020000)",
            "coords=(0.020000,-0.180000,0.220000,0.020000)",
            "coords=(0.620000,-0.380000,0.820000,-0.180000)",
            "coords=(0.020000,5.020000,0.220000,5.220000)",
            "coords=(0.620000,-5.180000,0.820000,-4.980000)",
            "counts destroy=0 resync=0 clumpSphere=0 transform=0 "
            "frustum=0 center=0 isPlayer=0 camAtomic=0 "
            "camClump=0 gradient=0 rasterRender=11"},
           {},
           "w109 render sapuan index floor div mod",
           [&](int side) {
               const int32_t idx[11] = {0, 1, 3, 4, 5, -1, -2,
                                        -4, -5, 100, -101};
               for (int32_t i : idx) call(side, 0, i, 1.0f);
               dumpState();
           });
    script(c,
           {"ShadowRasterRender[sink](cam1,coords=(0.420000,"
            "0.220000,0.620000,0.420000))",
            "shadow1 phys=null", "type=78",
            "local=(-5.000000,-6.000000,-7.000000)r=3.000000",
            "rasterRender=6"},
           {"cam0,coords"},
           "w109 render skala diabaikan kamera kedua",
           [&](int side) {
               const float scales[6] = {
                   0.0f, -0.0f, NAN, INFINITY, -INFINITY, 1e30f};
               for (float s : scales) call(side, 1, 6, s);
               dumpState();
           });
    script(c,
           {"ShadowRasterRender[sink](cam0,coords=(0.020000,",
            "coords=(0.620000,",
            "rasterRender=4"},
           {},
           "w109 render index besar negatif ekstrem",
           [&](int side) {
               call(side, 0, 268435456, 2.0f);
               call(side, 0, -268435456, 2.0f);
               call(side, 0, INT32_MIN, 2.0f);
               call(side, 0, 1073741823, 2.0f);
               dumpState();
           });
}
