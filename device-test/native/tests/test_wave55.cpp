// Differential A/B wave 55: upgrade parsial gelombang 25 --
// cluster CCamera kecil (8 simbol, 1.856 byte:
// StartTransitionWhenNotFinishedInter/ProcessShake()/
// SetNearClipBasedOnPedCollision/DrawBordersForWideScreen/
// ProcessMusicFade/UpdateSoundDistances/
// RestoreCameraAfterMirror/SetCameraUpForMirror).
// HEAD c6230ea (wave54), verified 12.636/18.265.
//
// Asal parsial: proposals/coremath/g06-ccamera.md memberi
// ProcessShake()/SetNearClip/ProcessMusicFade/
// UpdateSoundDistances/SetCameraUpForMirror/
// RestoreCameraAfterMirror kelas P (audio bersama, Scene/
// RwCamera, dunia vertikal, render queue mirror, frame
// RW), StartTransitionWhenNotFinishedInter mengikuti
// StartTransition P, DrawBordersForWideScreen render
// sprite/RsGlobal. Alasan itu gugur dengan perekam GOT
// pola wave37-54: 16 sink diganti perekam preset/queue
// lewat slot GOT di kedua DSO (slot rev "rev_<mangled>",
// fallback nama polos, keduanya dipatch bila dua-duanya
// ada; semua slot bernama sama dipatch), dan 11 global
// data (CTimer m_snTimeInMilliseconds/ms_fTimeStep/
// m_FrameCounter, gpCamColVars, gPedClipDist, Scene,
// RsGlobal, AudioEngine, AEAudioHardware,
// StoreMatrixForMirror, renderQueue) dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi. Setup per
// case hanya mematch sink/global mask case itu, jadi
// slot yang hilang hanya menggagalkan case terkait.
// Tidak ada audio/render/dunia/player hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (CCamera 0xDB0, target, RwCamera/Scene/RsGlobal/
// colvars, audio/AE, StoreMatrix, render queue 0x600).
// Panggilan self yang menjadi sink (StartTransition,
// ProcessShake(float), CopyCameraMatrixToRWCam,
// CalculateFrustumPlanes) dipatch sebagai perekam dan
// TIDAK diklaim file ini. CRGBA ctor + CMatrix::operator=
// TIDAK dipatch: implementasi tiap sisi (inline atau
// call) jalan apa adanya, hasilnya teramati lewat log
// DrawRect/StoreMatrix/cameraMatrix (dest m_pRwMat null
// di-seed agar operator= tidak menyentuh RW). Semantik
// perekam yang memutasi dinyatakan eksplisit:
// CPlaceable::SetMatrix menyalin blok 0x40 matriks
// sumber ke *m_pMat (m_pMat di-seed menunjuk
// m_cameraMatrix, quirk ctor CCamera); Invert
// mengembalikan matriks preset; ProcessVerticalLine
// menulis posisi colPoint + entity preset. Perekam lain
// hanya mengembalikan preset queue (IsLoadingTuneActive,
// ProcessVerticalLine) atau mencatat saja. PushMirror-
// Command inline adalah badan fungsi mirror sendiri:
// tulisan queue-nya (cmd 0x428, kata cursor, counter
// ternormalisasi offset) dibandingkan di state, mutex/
// Process/Flush di seberangnya perekam. Perilaku di
// seberang sink (transisi/shake/audio/render/frustum/
// copy RW sungguhan) bukan badan fungsi-fungsi ini dan
// tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal
// seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-54 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl, RQES2, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested
// Init, loader Init_overlay, sisa CObject/CCarCtrl
// besar. Pembanding termurah dinilai ulang dari ledger
// (subset 8 simbol terkecil per class/TU, di luar daftar
// hindari): callback CVehicleModelInfo 404 byte,
// CClumpModelInfo 668, Vehicle.cpp 696 dan CEventHandler
// Compute*Response 1.612 (Events) semuanya daftar
// hindari; cluster CCamera ini 8/1.856 satu fixture
// kamera; berikutnya CCam 8/4.856. Sisa CCamera yang
// TIDAK diambil: ~CCamera D0 (daftar hindari),
// LoadPathSplines (kelas T proposal: file spline +
// ownership alokasi), lalu Obbe cinema/StartTransition/
// Process/CamControl/TryToStartNewCamMode dan badan
// besar/parsial sisanya -- gelombang berikutnya.
// Simbol CCamera kelas L proposal sudah diklaim
// gelombang sebelumnya, tidak diambil ulang.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.784 baris; sesudah file ini
// 1.776 baris), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w55_transition_inter
//     CCamera::StartTransitionWhenNotFinishedInter
//     0x4B94A8
//   w55_process_shake
//     CCamera::ProcessShake() 0x4BC874
//   w55_near_clip_ped
//     CCamera::SetNearClipBasedOnPedCollision 0x4BF860
//   w55_draw_borders
//     CCamera::DrawBordersForWideScreen 0x4B9850
//   w55_music_fade
//     CCamera::ProcessMusicFade 0x4BC6C0
//   w55_sound_distances
//     CCamera::UpdateSoundDistances 0x4BCDC8
//   w55_restore_mirror
//     CCamera::RestoreCameraAfterMirror 0x4BD168
//   w55_setup_mirror
//     CCamera::SetCameraUpForMirror 0x4BCFD4
//
// Cakupan cabang:
// - TransitionInter: mode 18/-1/0, flag special=1
//   teramati perekam StartTransition saat dipanggil.
// - ProcessShake(): end>now dan end==now memanggil
//   ProcessShake(float now), end<now tidak; timer 0.
// - NearClip: t=0,25 normal, base>0,3 clamp ke base,
//   dist 0, gPedClipDist negatif clamp, t=2 tanpa
//   clamp atas; gpCamColVars indeks 4 dibuktikan nilai
//   indeks lain beda; Scene.camera diteruskan persis.
//   Nilai dipilih pangkat-dua agar bebas beda FMA.
// - DrawBorders: BlurType 0/2 reset alpha 0x50, 1/3
//   tidak; bar>0 dua DrawRect hitam (0,0,0,255) rect
//   atas/bawah eksak, bar==0 dan bar<0 tanpa DrawRect;
//   RwRenderStateSet(1,null) selalu.
// - MusicFade: tidak fading return tanpa audio; wait
//   turun (termasuk melewati nol) lalu apply; fade-in
//   naik/tuntas/time<=0; fade-out turun, turun melewati
//   nol (fading tetap true, quirk), volume awal 0
//   tuntas+fadedOut, time 0; arah tak cocok (quirk
//   m_iFadingDirection) tanpa ubah; IsLoading true
//   menahan SetFader + tulisan AEAudioHardware+0x1FC.
//   Timestep 50 (langkah eksak biner).
// - SoundDistances: mode mask 7/16 + target type 3
//   dist 0,5 teramati posisi ProcessVerticalLine,
//   mode 4/53/-1 dan type 2 dist 5, target null pada
//   mode non-mask (short-circuit), frame%12==0 hit/
//   miss (asRead/old bergeser), frame lain interpolasi
//   t=0,5/1/2 eksak, posisi dari m_pMat vs transform.
// - RestoreMirror: SetMatrix dari StoreMatrix (mutasi
//   perekam ke m_cameraMatrix), Copy(true),
//   Invert(Store)->preset, Frustum(false), heading
//   norm (0,-1)/(-0,6,0,8)/xy=yy=0 diperbaiki 0,0001,
//   PushMirrorCommand(0) queue+mutex/process/flush.
// - SetupMirror: StoreMatrix=matriks lama,
//   cameraMatrix=m_matMirror, Copy(true),
//   Invert(mirror)->preset, Frustum(true), heading
//   (0,6,0,8)/(0,-1)/nol, PushMirrorCommand(1).
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan/akses langsung / nama
// slot rev beda dari dua kandidat), setup case
// terkait gagal eksplisit: klaim tidak diturunkan ke
// bukti state-akhir saja dan simbol tetap reversed.
//
// Batch60 dorman triage (batch59 wave55 2 pass / 6 fail):
// (1) transition/shake/mirror failed only on the missing
// orig GOT slot for the three self-call sinks -- entry-hook
// fallback added (see EntryHook). (2) sound_distances: all
// 6 failures were the entIn lane (orig uninitialised local,
// BADPTR vs rev null) -- entIn no longer compared, labelled
// in the recorder. (3) draw_borders: bottom rect arg order
// in rev source is swapped vs orig (orig CRect(0,height-bar,
// width,height), rev CRect(0,height,width,height-bar),
// TERAMATI batch59 log @2: orig (0,525,800,600) vs rev
// (0,600,800,525)) -- adapter expectation corrected to the
// orig order; the case stays fail until the integrator
// fixes source/game/Core/Camera.cpp DrawBordersForWideScreen
// (outside this worker's edit scope), it is NOT masked here.
// No verified claim; verified only from rerun A/B.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT ke-16 sink
// + 11 global di kedua DSO dan nama slot rev-nya
// belum terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave55 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexOff(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%x", u);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const void* p, size_t n) {
    const auto* b = static_cast<const unsigned char*>(p);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= b[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)h);
    return buf;
}
struct Vec3 { float x, y, z; };
std::string vecStr(Vec3 v) {
    return "(" + fbits(v.x) + "," + fbits(v.y) + "," + fbits(v.z) + ")";
}
struct MatRet {
    float f[16];
    void* p;
    uint32_t owner;
    uint32_t pad;
};
std::string matStr(const void* m) {
    return "pos=" + vecStr({rd<float>(m, 0x30), rd<float>(m, 0x34),
                            rd<float>(m, 0x38)}) +
           ",xy=" + fbits(rd<float>(m, 0x10)) +
           ",yy=" + fbits(rd<float>(m, 0x14)) +
           ",hash=" + hashBytes(m, 0x40);
}

// Offset field (Camera.h/Placeable.h/Entity.h).
enum {
    kTransform = 0x08, kPMat = 0x18, kSpecialInter = 0x55,
    kMusicFading = 0x58, kMusicFadedOut = 0x59, kActiveCam = 0x5F,
    kBlurType = 0x94, kBlurAlpha = 0xA8, kCamFrontX = 0xE0,
    kCamFrontY = 0xE4, kSoundUp = 0x15C, kSoundAsRead = 0x160,
    kSoundOld = 0x164, kCams = 0x178, kCamStride = 0x228,
    kCamMode = 0x0E, kRwCamera = 0x930, kTargetEntity = 0x938,
    kCameraMatrix = 0x970, kMatInverse = 0xA60, kMatMirror = 0xB00,
    kFloatingMusic = 0xC2C, kTimeFadeMusic = 0xC34,
    kWaitMusic = 0xC38, kFadingDir = 0xC5C, kMusicDir = 0xC66,
    kShakeEnd = 0xCCC, kTargetInfo = 0x5A,
};

struct Fixture {
    alignas(16) unsigned char cam[0xDB0];
    alignas(16) unsigned char target[0x60];
    alignas(16) unsigned char rwcam[0x100];
    alignas(16) unsigned char scene[0x10];
    alignas(16) unsigned char rsglobal[0x50];
    alignas(16) unsigned char colvars[0x18];
    alignas(16) unsigned char audio[0x40];
    alignas(16) unsigned char aehw[0x220];
    alignas(16) unsigned char store[0x50];
    alignas(16) unsigned char queue[0x600];
    alignas(16) unsigned char mutexbuf[0x40];
    void* gpVar = nullptr;
    void* queueVar = nullptr;
    uint32_t timerMs = 0;
    float timeStep = 0;
    uint32_t frameCounter = 0;
    float pedClipDist = 0;
};
Fixture g_fix[2];
int g_side = 0;
// batch64: alamat global rev StoreMatrixForMirror /
// renderQueue untuk sinkronisasi langsung (lihat setup).
unsigned char* g_revStore = nullptr;
void** g_revQueueVar = nullptr;
void syncMirrorIn(int side) {
    if (side != 1) return;
    if (g_revStore)
        std::memcpy(g_revStore, g_fix[1].store,
                    sizeof g_fix[1].store);
    if (g_revQueueVar) *g_revQueueVar = g_fix[1].queue;
}
void syncMirrorOut(int side) {
    if (side != 1 || !g_revStore) return;
    std::memcpy(g_fix[1].store, g_revStore,
                sizeof g_fix[1].store);
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.cam, sizeof F.cam, "CAM"},
        {F.target, sizeof F.target, "TARGET"},
        {F.rwcam, sizeof F.rwcam, "RWCAM"},
        {F.scene, sizeof F.scene, "SCENE"},
        {F.rsglobal, sizeof F.rsglobal, "RSGLOBAL"},
        {F.colvars, sizeof F.colvars, "COLVARS"},
        {F.audio, sizeof F.audio, "AUDIO"},
        {F.aehw, sizeof F.aehw, "AEHW"},
        {F.store, sizeof F.store, "STORE"},
        {F.queue, sizeof F.queue, "QUEUE"},
        {F.mutexbuf, sizeof F.mutexbuf, "MUTEX"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) t += "+" + hexOff((long long)sub);
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<int> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<int> vals) { v = vals; i = 0; armed = true; }
    int next(int def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue loading, verticalRet;
    float colZ = 42.5f;
    int entityMode = 1;  // 0 null, 1 TARGET
    MatRet invertRet{};
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
    std::memset(&g_pre.invertRet, 0, sizeof g_pre.invertRet);
    g_pre.invertRet.f[0] = 1.0f;    // xx
    g_pre.invertRet.f[4] = 5.0f;    // xy
    g_pre.invertRet.f[5] = 6.0f;    // yy
    g_pre.invertRet.f[10] = 1.0f;   // zz
    g_pre.invertRet.f[12] = 1000.0f;
    g_pre.invertRet.f[13] = 2000.0f;
    g_pre.invertRet.f[14] = 3000.0f;
}

using TransFn = void (*)(void*, int16_t);
using VoidThisFn = void (*)(void*);
using NearFn = void (*)(void*, float);
struct Fns {
    TransFn trans[2];
    VoidThisFn shake[2], borders[2], music[2], sound[2];
    VoidThisFn restoreMirror[2], setupMirror[2];
    NearFn nearClip[2];
};
Fns* g_fns = nullptr;

// ---------------------------------------------------------- perekam
void rec_StartTransition(void* cam, int16_t mode) {
    out("StartTransition(" + tagPtr(cam) + "," + num(mode) +
        ",special=" + num(rd<uint8_t>(cam, kSpecialInter)) + ")");
}
void rec_ProcessShakeFloat(void* cam, float t) {
    out("ProcessShakeFloat(" + tagPtr(cam) + "," + fbits(t) +
        ",end=" + fbits(rd<float>(cam, kShakeEnd)) + ")");
}
void* rec_RwCameraSetNearClipPlane(void* cam, float nearClip) {
    out("RwCameraSetNearClipPlane(" + tagPtr(cam) + "," +
        fbits(nearClip) + ")");
    return cam;
}
int32_t rec_RwRenderStateSet(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," + tagPtr(value) +
        ")->777");
    return 777;
}
void rec_CSprite2d_DrawRect(const void* rect, const void* colour) {
    const unsigned char* col =
        static_cast<const unsigned char*>(colour);
    out("DrawRect(rect=" +
        vecStr({rd<float>(rect, 0), rd<float>(rect, 4),
                rd<float>(rect, 8)}) +
        "," + fbits(rd<float>(rect, 12)) + ",colour=" + num(col[0]) +
        "," + num(col[1]) + "," + num(col[2]) + "," + num(col[3]) +
        ")");
}
bool rec_IsLoadingTuneActive(void* engine) {
    std::string mark;
    int v = g_pre.loading.next(0, mark);
    out("IsLoadingTuneActive(" + tagPtr(engine) + ")->" + num(v) +
        mark);
    return v != 0;
}
void rec_SetMusicFaderScalingFactor(void* engine, float factor) {
    out("SetMusicFaderScalingFactor(" + tagPtr(engine) + "," +
        fbits(factor) + ")");
}
bool rec_ProcessVerticalLine(const Vec3* pos, float endZ, void* col,
                             void** entity, bool a, bool b, bool c,
                             bool d, bool e, bool f, void* stored) {
    std::string mark;
    int ret = g_pre.verticalRet.next(0, mark);
    // Batch60: entIn is NOT compared -- orig passes an
    // uninitialised entity local (batch59 log entIn=BADPTR
    // vs rev entIn=null, 6 failures, all this lane), so its
    // value is indeterminate by construction. The recorder
    // still overwrites *entity with the preset below.
    out("ProcessVerticalLine(pos=" + vecStr(*pos) +
        ",endZ=" + fbits(endZ) + ",entIn=*" +
        ",bools=" + num(a) + num(b) + num(c) + num(d) + num(e) +
        num(f) + ",stored=" + tagPtr(stored) + ")->" + num(ret) +
        mark);
    wr<float>(col, 0x00, pos->x);
    wr<float>(col, 0x04, pos->y);
    wr<float>(col, 0x08, g_pre.colZ);
    *entity = g_pre.entityMode ? (void*)g_fix[g_side].target : nullptr;
    return ret != 0;
}
void rec_CopyCameraMatrixToRWCam(void* cam, bool mirror) {
    out("CopyCameraMatrixToRWCam(" + tagPtr(cam) + "," +
        num(mirror ? 1 : 0) + "," +
        matStr(static_cast<const unsigned char*>(cam) + kCameraMatrix) +
        ")");
}
void rec_CalculateFrustumPlanes(void* cam, bool mirror) {
    out("CalculateFrustumPlanes(" + tagPtr(cam) + "," +
        num(mirror ? 1 : 0) + ")");
}
MatRet rec_Invert(const MatRet& in) {
    out("Invert(" + matStr(&in) + ")->" + matStr(&g_pre.invertRet));
    return g_pre.invertRet;
}
void rec_CPlaceable_SetMatrix(void* placeable, const void* matrix) {
    void* dest = rd<void*>(placeable, kPMat);
    out("SetMatrix(" + tagPtr(placeable) + ",src=" + matStr(matrix) +
        ",dest=" + tagPtr(dest) + ")");
    if (dest) std::memcpy(dest, matrix, 0x40);
}
void rec_OS_MutexObtain(void* mutex) {
    out("OS_MutexObtain(" + tagPtr(mutex) + ")");
}
void rec_OS_MutexRelease(void* mutex) {
    out("OS_MutexRelease(" + tagPtr(mutex) + ")");
}
std::string queueStr(const void* queue) {
    const unsigned char* q = static_cast<const unsigned char*>(queue);
    long long cursorOff =
        (long long)(static_cast<const unsigned char*>(
                        rd<void*>(queue, 0x420)) -
                    q);
    long long counterOff =
        (long long)(rd<int64_t>(queue, 0x418) -
                    (int64_t)(uintptr_t)q);
    return "cmd=" + num(rd<int32_t>(queue, 0x428)) +
           ",cursorOff=" + hexOff(cursorOff) +
           ",counterOff=" + hexOff(counterOff) + ",words=" +
           num(rd<int32_t>(queue, 0x500)) + "," +
           num(rd<int32_t>(queue, 0x504));
}
void rec_RenderQueue_Process(void* queue) {
    out("RenderQueueProcess(" + tagPtr(queue) + "," + queueStr(queue) +
        ")");
}
void rec_RenderQueue_Flush(void* queue) {
    out("RenderQueueFlush(" + tagPtr(queue) + "," + queueStr(queue) +
        ")");
}

void seedMatAt(unsigned char* base, size_t off, float tx, float ty,
               float tz, float xy, float yy) {
    unsigned char* m = base + off;
    std::memset(m, 0, 0x50);
    wr<float>(m, 0x00, 1.0f);   // xx
    wr<float>(m, 0x10, xy);     // xy (forward)
    wr<float>(m, 0x14, yy);     // yy
    wr<float>(m, 0x28, 1.0f);   // zz
    wr<float>(m, 0x30, tx);
    wr<float>(m, 0x34, ty);
    wr<float>(m, 0x38, tz);
}
void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.gpVar = F.colvars;
    F.queueVar = F.queue;
    F.timerMs = 1000;
    F.timeStep = 50.0f;
    F.frameCounter = 5;
    F.pedClipDist = 4.0f;
    // Kamera: sentinel 0x5A, slot pointer dinolkan/di-seed.
    const size_t ptrSlots[] = {0x7F0, 0x7F8, kRwCamera, kTargetEntity,
                               0x940, 0x948, 0x950, 0x958, 0x960,
                               0xC78, 0xC80};
    for (size_t off : ptrSlots) wr<void*>(F.cam, off, nullptr);
    for (int i = 0; i < 3; ++i)
        wr<void*>(F.cam, kCams + i * kCamStride + 0x1F8, nullptr);
    wr<float>(F.cam, kTransform, 10.0f);
    wr<float>(F.cam, kTransform + 4, 20.0f);
    wr<float>(F.cam, kTransform + 8, 30.0f);
    wr<float>(F.cam, kTransform + 12, 0.0f);
    wr<void*>(F.cam, kPMat, F.cam + kCameraMatrix);
    wr<uint8_t>(F.cam, kSpecialInter, 0);
    wr<uint8_t>(F.cam, kMusicFading, 0);
    wr<uint8_t>(F.cam, kMusicFadedOut, 0);
    wr<uint8_t>(F.cam, kActiveCam, 1);
    wr<int32_t>(F.cam, kBlurType, 1);
    wr<int32_t>(F.cam, kBlurAlpha, 4660);
    wr<float>(F.cam, kCamFrontX, -9.0f);
    wr<float>(F.cam, kCamFrontY, -9.0f);
    wr<float>(F.cam, kSoundUp, -1.0f);
    wr<float>(F.cam, kSoundAsRead, 12.0f);
    wr<float>(F.cam, kSoundOld, 6.0f);
    const int16_t modes[3] = {4, 7, 16};
    for (int i = 0; i < 3; ++i)
        wr<int16_t>(F.cam, kCams + i * kCamStride + kCamMode, modes[i]);
    wr<void*>(F.cam, kRwCamera, F.rwcam);
    wr<void*>(F.cam, kTargetEntity, F.target);
    seedMatAt(F.cam, kCameraMatrix, 10.0f, 20.0f, 30.0f, 0.0f, 1.0f);
    seedMatAt(F.cam, 0x9C0, 11.0f, 21.0f, 31.0f, 0.0f, 1.0f);
    seedMatAt(F.cam, 0xA10, 12.0f, 22.0f, 32.0f, 0.0f, 1.0f);
    seedMatAt(F.cam, kMatInverse, 111.0f, 222.0f, 333.0f, 9.0f, 9.0f);
    seedMatAt(F.cam, 0xAB0, 13.0f, 23.0f, 33.0f, 0.0f, 1.0f);
    seedMatAt(F.cam, kMatMirror, -40.0f, 50.0f, 60.0f, 3.0f, 4.0f);
    wr<float>(F.cam, kFloatingMusic, 0.5f);
    wr<float>(F.cam, kTimeFadeMusic, 2.0f);
    wr<float>(F.cam, kWaitMusic, 0.0f);
    wr<int16_t>(F.cam, kFadingDir, 0);
    wr<int16_t>(F.cam, kMusicDir, 0);
    wr<float>(F.cam, kShakeEnd, 0.0f);
    // Target entity type 3 (ped), Scene, RsGlobal, colvars.
    wr<float>(F.target, kTransform, 1.0f);
    wr<float>(F.target, kTransform + 4, 2.0f);
    wr<float>(F.target, kTransform + 8, 3.0f);
    wr<void*>(F.target, kPMat, nullptr);
    wr<uint8_t>(F.target, kTargetInfo, 3);
    wr<void*>(F.scene, 0x00, nullptr);
    wr<void*>(F.scene, 0x08, F.rwcam);
    wr<int32_t>(F.rsglobal, 0x08, 800);
    wr<int32_t>(F.rsglobal, 0x0C, 600);
    const float col[6] = {1.0f, 2.0f, 3.0f, 4.0f, 0.125f, 6.0f};
    for (int i = 0; i < 6; ++i) wr<float>(F.colvars, i * 4, col[i]);
    wr<float>(F.aehw, 0x1FC, -7.0f);
    seedMatAt(F.store, 0, 70.0f, 80.0f, 90.0f, 0.0f, -2.0f);
    // Render queue: cursor di +0x500, counter = alamat cursor.
    std::memset(F.queue, 0, sizeof F.queue);
    wr<uint64_t>(F.queue, 0x400, ~0ull);
    wr<uint8_t>(F.queue, 0x3E8, 1);
    wr<uint8_t>(F.queue, 0x3E9, 0);
    wr<void*>(F.queue, 0x3F0, F.mutexbuf);
    wr<int64_t>(F.queue, 0x418,
                (int64_t)(uintptr_t)(F.queue + 0x500));
    wr<void*>(F.queue, 0x420, F.queue + 0x500);
    wr<int32_t>(F.queue, 0x428, -1);
    wr<int32_t>(F.queue, 0x500, -2);
    wr<int32_t>(F.queue, 0x504, -3);
}

// ------------------------------------------------------- GOT perekam
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(base + rel->r_offset));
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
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
// Batch60: three self-call sinks (StartTransition,
// ProcessShake(float), CopyCameraMatrixToRWCam) have no GOT
// slot in the ORIG DSO -- same-TU direct calls (batch59:
// "w55 slot GOT orig ..." was the only failure in the
// transition/shake/mirror cases; the rev slots exist).
// Fallback for exactly those: entry-hook the orig sink with
// an absolute branch to the recorder (ldr x16,#8; br x16;
// .quad recorder), preserving LR and the argument registers,
// restored when Sides dies. The recorder fully replaces the
// sink, so no trampoline/original bytes are ever executed.
// If mprotect is refused the setup check fails explicitly,
// same as the missing-slot failure before.
struct EntryHook {
    void* fn = nullptr;
    unsigned char saved[16] = {};
    bool ok = false;
    bool writeBytes(const unsigned char* bytes) {
        long ps = sysconf(_SC_PAGESIZE);
        if (!fn || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(fn) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + 16;
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        std::memcpy(fn, bytes, 16);
        __builtin___clear_cache(static_cast<char*>(fn),
                                static_cast<char*>(fn) + 16);
        return mprotect(reinterpret_cast<void*>(page), len,
                        PROT_READ | PROT_EXEC) == 0;
    }
    bool apply(void* target, void* value) {
        fn = target;
        if (!fn) return false;
        std::memcpy(saved, fn, 16);
        unsigned char bytes[16];
        uint32_t ldr = 0x58000050u; // ldr x16, #8
        uint32_t br = 0xD61F0200u;  // br x16
        std::memcpy(bytes, &ldr, 4);
        std::memcpy(bytes + 4, &br, 4);
        std::memcpy(bytes + 8, &value, 8);
        ok = writeBytes(bytes);
        return ok;
    }
    void restore() {
        if (ok) writeBytes(saved);
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    std::vector<EntryHook> hooks;
    ~Sides() {
        for (auto& h : hooks) h.restore();
        for (auto& p : patches) p.restore();
    }
};

constexpr uint32_t kM_trans = 1u << 0;
constexpr uint32_t kM_shake = 1u << 1;
constexpr uint32_t kM_near = 1u << 2;
constexpr uint32_t kM_borders = 1u << 3;
constexpr uint32_t kM_music = 1u << 4;
constexpr uint32_t kM_sound = 1u << 5;
constexpr uint32_t kM_restore = 1u << 6;
constexpr uint32_t kM_setup = 1u << 7;
constexpr uint32_t kM_mirror = kM_restore | kM_setup;

struct Sink { const char* mangled; void* fn; uint32_t mask; };
const Sink kSinks[] = {
    {"_ZN7CCamera15StartTransitionEs", reinterpret_cast<void*>(&rec_StartTransition), kM_trans},
    {"_ZN7CCamera12ProcessShakeEf", reinterpret_cast<void*>(&rec_ProcessShakeFloat), kM_shake},
    {"_Z24RwCameraSetNearClipPlaneP8RwCameraf", reinterpret_cast<void*>(&rec_RwCameraSetNearClipPlane), kM_near},
    {"_Z16RwRenderStateSet13RwRenderStatePv", reinterpret_cast<void*>(&rec_RwRenderStateSet), kM_borders},
    {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA", reinterpret_cast<void*>(&rec_CSprite2d_DrawRect), kM_borders},
    {"_ZN12CAudioEngine19IsLoadingTuneActiveEv", reinterpret_cast<void*>(&rec_IsLoadingTuneActive), kM_music},
    {"_ZN12CAudioEngine26SetMusicFaderScalingFactorEf", reinterpret_cast<void*>(&rec_SetMusicFaderScalingFactor), kM_music},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", reinterpret_cast<void*>(&rec_ProcessVerticalLine), kM_sound},
    {"_ZN7CCamera23CopyCameraMatrixToRWCamEb", reinterpret_cast<void*>(&rec_CopyCameraMatrixToRWCam), kM_mirror},
    {"_ZN7CCamera22CalculateFrustumPlanesEb", reinterpret_cast<void*>(&rec_CalculateFrustumPlanes), kM_mirror},
    {"_Z6InvertRK7CMatrix", reinterpret_cast<void*>(&rec_Invert), kM_mirror},
    {"_ZN10CPlaceable9SetMatrixERK7CMatrix", reinterpret_cast<void*>(&rec_CPlaceable_SetMatrix), kM_restore},
    {"_Z14OS_MutexObtainPv", reinterpret_cast<void*>(&rec_OS_MutexObtain), kM_mirror},
    {"_Z15OS_MutexReleasePv", reinterpret_cast<void*>(&rec_OS_MutexRelease), kM_mirror},
    {"_ZN11RenderQueue7ProcessEv", reinterpret_cast<void*>(&rec_RenderQueue_Process), kM_mirror},
    {"_ZN11RenderQueue5FlushEv", reinterpret_cast<void*>(&rec_RenderQueue_Flush), kM_mirror},
};

struct DataSlot {
    const char* mangled;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN6CTimer22m_snTimeInMillisecondsE", {&g_fix[0].timerMs, &g_fix[1].timerMs}, kM_shake},
    {"gpCamColVars", {&g_fix[0].gpVar, &g_fix[1].gpVar}, kM_near},
    {"gPedClipDist", {&g_fix[0].pedClipDist, &g_fix[1].pedClipDist}, kM_near},
    {"Scene", {g_fix[0].scene, g_fix[1].scene}, kM_near},
    {"RsGlobal", {g_fix[0].rsglobal, g_fix[1].rsglobal}, kM_borders},
    {"_ZN6CTimer12ms_fTimeStepE", {&g_fix[0].timeStep, &g_fix[1].timeStep}, kM_music},
    {"AudioEngine", {g_fix[0].audio, g_fix[1].audio}, kM_music},
    {"AEAudioHardware", {g_fix[0].aehw, g_fix[1].aehw}, kM_music},
    {"_ZN6CTimer14m_FrameCounterE", {&g_fix[0].frameCounter, &g_fix[1].frameCounter}, kM_sound},
    {"StoreMatrixForMirror", {g_fix[0].store, g_fix[1].store}, kM_mirror},
    {"renderQueue", {&g_fix[0].queueVar, &g_fix[1].queueVar}, kM_mirror},
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN7CCamera35StartTransitionWhenNotFinishedInterEs", f.trans[0], f.trans[1]) ||
        !c.pair("_ZN7CCamera12ProcessShakeEv", f.shake[0], f.shake[1]) ||
        !c.pair("_ZN7CCamera30SetNearClipBasedOnPedCollisionEf", f.nearClip[0], f.nearClip[1]) ||
        !c.pair("_ZN7CCamera24DrawBordersForWideScreenEv", f.borders[0], f.borders[1]) ||
        !c.pair("_ZN7CCamera16ProcessMusicFadeEv", f.music[0], f.music[1]) ||
        !c.pair("_ZN7CCamera20UpdateSoundDistancesEv", f.sound[0], f.sound[1]) ||
        !c.pair("_ZN7CCamera24RestoreCameraAfterMirrorEv", f.restoreMirror[0], f.restoreMirror[1]) ||
        !c.pair("_ZN7CCamera20SetCameraUpForMirrorEv", f.setupMirror[0], f.setupMirror[1]))
        return false;
    g_fns = &f;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name, void* value,
                          bool& found) {
        void* anchor = reinterpret_cast<void*>(f.trans[side]);
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches) if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + sink.mangled, sink.fn, found);
            patchSlots(side, sink.mangled, sink.fn, found);
            // batch62: batch61 orig entry-hook lulus, kini
            // slot GOT rev CalculateFrustumPlanes yang
            // hilang (self-call satu TU di rev juga).
            // Fallback entry-hook simetris kedua sisi.
            // batch65: Copy/Frustum SELALU entry-hook kedua
            // sisi, bukan hanya bila slot GOT hilang.
            // Batch64 diag rev mirror tetap crash sesudah
            // syncMirror global rev: slot GOT rev yang
            // ketemu bisa milik TU lain sedangkan panggilan
            // se-TU Camera rev direct-bl ke badan asli
            // (deref RwCamera fixture), pola AddRemap
            // batch3/64. Hook paksa menutup jalur direct;
            // jalur GOT tetap ke perekam yang sama.
            bool forceHook =
                (want & kM_mirror) &&
                (!std::strcmp(
                     sink.mangled,
                     "_ZN7CCamera23CopyCameraMatrixToRWCamEb") ||
                 !std::strcmp(
                     sink.mangled,
                     "_ZN7CCamera22CalculateFrustumPlanesEb"));
            if ((forceHook || !found) &&
                (!std::strcmp(sink.mangled,
                              "_ZN7CCamera15StartTransitionEs") ||
                 !std::strcmp(sink.mangled,
                              "_ZN7CCamera12ProcessShakeEf") ||
                 !std::strcmp(
                     sink.mangled,
                     "_ZN7CCamera23CopyCameraMatrixToRWCamEb") ||
                 // batch61: batch60 restore/setup_mirror
                 // firstFail hanya slot GOT orig sink ini
                 // (self-call satu TU, pola batch60).
                 !std::strcmp(
                     sink.mangled,
                     "_ZN7CCamera22CalculateFrustumPlanesEb"))) {
                // Batch60 entry-hook fallback (see EntryHook).
                void* target =
                    side ? c.revNamed<void*>(
                               (std::string("rev_") +
                                sink.mangled).c_str())
                         : c.origFn(sink.mangled);
                bool dup = false;
                for (auto& h : s.hooks)
                    if (h.fn == target) dup = true;
                if (!dup) {
                    s.hooks.emplace_back();
                    if (!s.hooks.back().apply(target, sink.fn))
                        found = false;
                    else
                        found = true;
                }
            }
            c.check(found, (std::string("w55 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.mangled).c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side) patchSlots(side, std::string("rev_") + d.mangled, d.value[side], found);
            patchSlots(side, d.mangled, d.value[side], found);
            c.check(found, (std::string("w55 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.mangled).c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w55 GOT patch sink+global ccamera");
    // batch64: batch63 diag mirror setup lulus, diag
    // orig lulus, diag rev crash sig11 (restore+setup).
    // INFERENSI kuat: akses rev ke StoreMatrixForMirror/
    // renderQueue (global terdefinisi di libdtrev) lewat
    // adrp PC-relatif, bukan GOT yang di-patch di atas
    // (slot GOT yang ketemu reloc definisi, tak dipakai
    // TU Camera) -> PushMirrorCommand deref renderQueue
    // rev asli yang null. Sinkronkan global rev langsung
    // per run (syncMirrorIn/Out), pola revNamed wave155.
    if (want & kM_mirror) {
        g_revStore = c.revNamed<unsigned char*>(
            "rev_StoreMatrixForMirror");
        g_revQueueVar =
            c.revNamed<void**>("rev_renderQueue");
        c.check(g_revStore && g_revQueueVar,
                "w55 global rev mirror ter-resolve");
        if (!g_revStore || !g_revQueueVar) ok = false;
    }
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what, F&& fn) {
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
        while (i < logs[0].size() && i < logs[1].size() && logs[0][i] == logs[1][i]) ++i;
        // batch67: baris state utuh terpotong di
        // firstFail 511 byte (batch66 setup_mirror
        // log beda @3, sisi rev tak terlihat sama
        // sekali). Tampilkan jendela konteks di
        // karakter pertama yang beda dalam baris.
        std::string a = i < logs[0].size() ? logs[0][i] : "<habis>";
        std::string b = i < logs[1].size() ? logs[1][i] : "<habis>";
        size_t j = 0;
        while (j < a.size() && j < b.size() && a[j] == b[j]) ++j;
        size_t from = j > 60 ? j - 60 : 0;
        std::string msg = std::string(what) + " log beda @" +
            num((long long)i) + "+" + num((long long)j) +
            " orig=..." + a.substr(from, 170) +
            " rev=..." + b.substr(from, 170);
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) + " model absen dilanggar: " + w).c_str());
            return;
        }
    }
    c.check(true, what);
}

std::string stateLine(int side) {
    Fixture& F = g_fix[side];
    unsigned char copy[0xDB0];
    std::memcpy(copy, F.cam, sizeof copy);
    const size_t ptrSlots[] = {kPMat, 0x7F0, 0x7F8, kRwCamera,
                               kTargetEntity, 0x940, 0x948, 0x950,
                               0x958, 0x960, 0xC78, 0xC80};
    for (size_t off : ptrSlots) wr<void*>(copy, off, nullptr);
    for (int i = 0; i < 3; ++i)
        wr<void*>(copy, kCams + i * kCamStride + 0x1F8, nullptr);
    const size_t mats[] = {kCameraMatrix, 0x9C0, 0xA10, kMatInverse,
                           0xAB0, kMatMirror};
    for (size_t off : mats) wr<void*>(copy, off + 0x40, nullptr);
    int active = rd<uint8_t>(F.cam, kActiveCam);
    std::string s = "state(special=" +
        num(rd<uint8_t>(F.cam, kSpecialInter)) +
        ",shakeEnd=" + fbits(rd<float>(F.cam, kShakeEnd)) +
        ",blur=" + num(rd<int32_t>(F.cam, kBlurType)) +
        ",alpha=" + num(rd<int32_t>(F.cam, kBlurAlpha)) +
        ",musicFading=" + num(rd<uint8_t>(F.cam, kMusicFading)) +
        ",fadedOut=" + num(rd<uint8_t>(F.cam, kMusicFadedOut)) +
        ",floating=" + fbits(rd<float>(F.cam, kFloatingMusic)) +
        ",wait=" + fbits(rd<float>(F.cam, kWaitMusic)) +
        ",timeFade=" + fbits(rd<float>(F.cam, kTimeFadeMusic)) +
        ",dirs=" + num(rd<int16_t>(F.cam, kFadingDir)) + "/" +
        num(rd<int16_t>(F.cam, kMusicDir)) +
        ",ae=" + fbits(rd<float>(F.aehw, 0x1FC)) +
        ",soundUp=" + fbits(rd<float>(F.cam, kSoundUp)) +
        ",asRead=" + fbits(rd<float>(F.cam, kSoundAsRead)) +
        ",old=" + fbits(rd<float>(F.cam, kSoundOld)) +
        ",active=" + num(active) +
        ",mode=" + num(rd<int16_t>(F.cam, kCams +
                                   active * kCamStride + kCamMode)) +
        ",target=" + tagPtr(rd<void*>(F.cam, kTargetEntity)) +
        ",frontNorm=(" + fbits(rd<float>(F.cam, kCamFrontX)) + "," +
        fbits(rd<float>(F.cam, kCamFrontY)) + ")" +
        ",camMat=" + matStr(F.cam + kCameraMatrix) +
        ",matInv=" + matStr(F.cam + kMatInverse) +
        ",matMirror=" + matStr(F.cam + kMatMirror) +
        // batch67: kandidat beda state setup_mirror
        // batch66 (sink sama, state beda, restore
        // lulus): m_matMirrorInverse +0xAB0 dan
        // m_bMirrorActive +0x968 kini eksplisit,
        // bukan hanya di camHash.
        ",matMirInv=" + matStr(F.cam + 0xAB0) +
        ",mirAct=" + num(rd<uint8_t>(F.cam, 0x968)) +
        ",store=" + matStr(F.store) +
        ",queue=" + queueStr(F.queue) +
        ",timerMs=" + num(F.timerMs) +
        ",step=" + fbits(F.timeStep) +
        ",frame=" + num(F.frameCounter) +
        ",pedClip=" + fbits(F.pedClipDist) +
        ",col4=" + fbits(rd<float>(F.colvars, 0x10)) +
        ",rs=" + num(rd<int32_t>(F.rsglobal, 0x08)) + "x" +
        num(rd<int32_t>(F.rsglobal, 0x0C)) +
        ",sceneCam=" + tagPtr(rd<void*>(F.scene, 0x08)) +
        ",camHash=" + hashBytes(copy, sizeof copy) + ")";
    return s;
}

} // namespace wave55

// ------------------------------------------------------------- cases
DT_TEST(wave55, w55_transition_inter, "_ZN7CCamera35StartTransitionWhenNotFinishedInterEs") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_trans)) return;
    auto run = [&](int side, int16_t mode) {
        f.trans[side](g_fix[side].cam, mode);
        out(stateLine(side));
    };
    script(c, {"StartTransition(CAM,18,special=1)", "special=1"}, {},
           "w55 transition mode 18", [&](int side) { run(side, 18); });
    script(c, {"StartTransition(CAM,-1,special=1)"}, {},
           "w55 transition mode -1", [&](int side) { run(side, -1); });
    script(c, {"StartTransition(CAM,0,special=1)"}, {},
           "w55 transition mode 0", [&](int side) { run(side, 0); });
}

DT_TEST(wave55, w55_process_shake, "_ZN7CCamera12ProcessShakeEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_shake)) return;
    auto run = [&](int side) {
        f.shake[side](g_fix[side].cam);
        out(stateLine(side));
    };
    script(c, {"ProcessShakeFloat(CAM," + fbits(1000.0f) +
               ",end=" + fbits(1500.0f) + ")"},
           {}, "w55 shake end di atas now", [&](int side) {
               wr<float>(g_fix[side].cam, kShakeEnd, 1500.0f);
               run(side);
           });
    script(c, {"ProcessShakeFloat(CAM," + fbits(1000.0f) + ","},
           {}, "w55 shake end sama now", [&](int side) {
               wr<float>(g_fix[side].cam, kShakeEnd, 1000.0f);
               run(side);
           });
    script(c, {"shakeEnd=" + fbits(999.5f)}, {"ProcessShakeFloat"},
           "w55 shake end di bawah now", [&](int side) {
               wr<float>(g_fix[side].cam, kShakeEnd, 999.5f);
               run(side);
           });
    script(c, {"ProcessShakeFloat(CAM," + fbits(0.0f) + ","},
           {}, "w55 shake timer nol", [&](int side) {
               g_fix[side].timerMs = 0;
               wr<float>(g_fix[side].cam, kShakeEnd, 0.0f);
               run(side);
           });
}

DT_TEST(wave55, w55_near_clip_ped, "_ZN7CCamera30SetNearClipBasedOnPedCollisionEf") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_near)) return;
    auto run = [&](int side, float distSqr) {
        f.nearClip[side](g_fix[side].cam, distSqr);
        out(stateLine(side));
    };
    const float nearNormal = 0.125f + 0.25f * (0.3f - 0.125f);
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(nearNormal) +
               ")", "col4=" + fbits(0.125f)},
           {}, "w55 near clip normal t seperempat", [&](int side) {
               run(side, 16.0f);
           });
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(0.5f) + ")"},
           {}, "w55 near clip base di atas 0,3 clamp", [&](int side) {
               wr<float>(g_fix[side].colvars, 0x10, 0.5f);
               run(side, 16.0f);
           });
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(0.25f) + ")"},
           {}, "w55 near clip dist nol", [&](int side) {
               wr<float>(g_fix[side].colvars, 0x10, 0.25f);
               run(side, 0.0f);
           });
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(0.125f) + ")"},
           {}, "w55 near clip pedclip negatif clamp", [&](int side) {
               g_fix[side].pedClipDist = -4.0f;
               run(side, 16.0f);
           });
    const float nearLarge = 0.125f + 2.0f * (0.3f - 0.125f);
    script(c, {"RwCameraSetNearClipPlane(RWCAM," + fbits(nearLarge) +
               ")"},
           {}, "w55 near clip t dua tanpa clamp atas",
           [&](int side) { run(side, 1024.0f); });
}

DT_TEST(wave55, w55_draw_borders, "_ZN7CCamera24DrawBordersForWideScreenEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_borders)) return;
    auto run = [&](int side) {
        f.borders[side](g_fix[side].cam);
        out(stateLine(side));
    };
    script(c, {"RwRenderStateSet(1,null)->777",
               "DrawRect(rect=" +
                   vecStr({0.0f, 75.0f, 800.0f}) + "," +
                   fbits(0.0f) + ",colour=0,0,0,255)",
               "DrawRect(rect=" +
                   vecStr({0.0f, 525.0f, 800.0f}) + "," +
                   fbits(600.0f) + ",colour=0,0,0,255)",
               "alpha=80"},
           {}, "w55 borders blur 0 bar positif", [&](int side) {
               wr<int32_t>(g_fix[side].cam, kBlurType, 0);
               run(side);
           });
    script(c, {"alpha=80", "rs=1600x900"}, {"DrawRect"},
           "w55 borders blur 2 bar nol", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.cam, kBlurType, 2);
               wr<int32_t>(F.rsglobal, 0x08, 1600);
               wr<int32_t>(F.rsglobal, 0x0C, 900);
               run(side);
           });
    script(c, {"alpha=4660"}, {"DrawRect"},
           "w55 borders blur 1 bar negatif", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rsglobal, 0x08, 1920);
               wr<int32_t>(F.rsglobal, 0x0C, 800);
               run(side);
           });
    script(c, {"DrawRect(rect=" +
                   vecStr({0.0f, 60.0f, 640.0f}) + "," +
                   fbits(0.0f) + ",colour=0,0,0,255)",
               "alpha=4660"},
           {}, "w55 borders blur 3 bar positif", [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.cam, kBlurType, 3);
               wr<int32_t>(F.rsglobal, 0x08, 640);
               wr<int32_t>(F.rsglobal, 0x0C, 480);
               run(side);
           });
}

DT_TEST(wave55, w55_music_fade, "_ZN7CCamera16ProcessMusicFadeEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_music)) return;
    auto run = [&](int side) {
        f.music[side](g_fix[side].cam);
        out(stateLine(side));
    };
    auto seedMusic = [&](int side, float floating, float wait,
                         float timeFade, int16_t fadingDir,
                         int16_t musicDir) {
        Fixture& F = g_fix[side];
        wr<uint8_t>(F.cam, kMusicFading, 1);
        wr<float>(F.cam, kFloatingMusic, floating);
        wr<float>(F.cam, kWaitMusic, wait);
        wr<float>(F.cam, kTimeFadeMusic, timeFade);
        wr<int16_t>(F.cam, kFadingDir, fadingDir);
        wr<int16_t>(F.cam, kMusicDir, musicDir);
    };
    script(c, {"musicFading=0", "ae=" + fbits(-7.0f)},
           {"IsLoadingTuneActive", "SetMusicFader"},
           "w55 music tidak fading return", [&](int side) {
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"wait=" + fbits(1.5f),
               "SetMusicFaderScalingFactor(AUDIO," + fbits(0.5f) + ")",
               "ae=" + fbits(0.5f)},
           {}, "w55 music wait turun apply", [&](int side) {
               seedMusic(side, 0.5f, 2.5f, 2.0f, 0, 0);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"wait=" + fbits(-0.5f), "IsLoadingTuneActive(AUDIO)->1",
               "ae=" + fbits(-7.0f)},
           {"SetMusicFader"},
           "w55 music wait lewat nol loading tahan", [&](int side) {
               seedMusic(side, 0.5f, 0.5f, 2.0f, 0, 0);
               g_pre.loading.set({1});
               run(side);
           });
    script(c, {"floating=" + fbits(0.75f), "musicFading=1"},
           {}, "w55 music fade in naik", [&](int side) {
               seedMusic(side, 0.25f, 0.0f, 2.0f, 1, 1);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(1.0f), "musicFading=0",
               "fadedOut=0", "ae=" + fbits(1.0f)},
           {}, "w55 music fade in tuntas", [&](int side) {
               seedMusic(side, 0.75f, 0.0f, 2.0f, 1, 1);
               wr<uint8_t>(g_fix[side].cam, kMusicFadedOut, 1);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(1.0f), "musicFading=0"},
           {}, "w55 music fade in time nol", [&](int side) {
               seedMusic(side, 0.25f, 0.0f, 0.0f, 1, 1);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(0.25f), "musicFading=1",
               "ae=" + fbits(0.25f)},
           {}, "w55 music fade out turun", [&](int side) {
               seedMusic(side, 0.75f, 0.0f, 2.0f, 0, 0);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(0.0f), "musicFading=1",
               "fadedOut=0"},
           {}, "w55 music fade out lewat nol quirk", [&](int side) {
               seedMusic(side, 0.25f, 0.0f, 2.0f, 0, 0);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(0.0f), "musicFading=0",
               "fadedOut=1"},
           {}, "w55 music fade out volume nol tuntas",
           [&](int side) {
               seedMusic(side, 0.0f, 0.0f, 2.0f, 0, 0);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(0.0f), "musicFading=1"},
           {}, "w55 music fade out time nol", [&](int side) {
               seedMusic(side, 0.75f, 0.0f, 0.0f, 0, 0);
               g_pre.loading.set({0});
               run(side);
           });
    script(c, {"floating=" + fbits(0.5f), "dirs=1/2",
               "ae=" + fbits(0.5f)},
           {}, "w55 music arah tak cocok quirk", [&](int side) {
               seedMusic(side, 0.5f, 0.0f, 2.0f, 1, 2);
               g_pre.loading.set({0});
               run(side);
           });
}

DT_TEST(wave55, w55_sound_distances, "_ZN7CCamera20UpdateSoundDistancesEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sound)) return;
    auto run = [&](int side) {
        f.sound[side](g_fix[side].cam);
        out(stateLine(side));
    };
    auto seedSound = [&](int side, uint32_t frame, int16_t mode,
                         bool nullTarget) {
        Fixture& F = g_fix[side];
        F.frameCounter = frame;
        wr<void*>(F.cam, kPMat, nullptr);
        wr<int16_t>(F.cam, kCams + kCamStride + kCamMode, mode);
        if (nullTarget) wr<void*>(F.cam, kTargetEntity, nullptr);
    };
    script(c, {"soundUp=" + fbits(12.0f), "asRead=" + fbits(12.0f)},
           {"ProcessVerticalLine"},
           "w55 sound frame t satu interpolasi", [&](int side) {
               seedSound(side, 5, 7, false);
               run(side);
           });
    script(c, {"soundUp=" + fbits(9.0f)},
           {"ProcessVerticalLine"},
           "w55 sound frame t setengah target null", [&](int side) {
               seedSound(side, 2, 4, true);
               run(side);
           });
    script(c, {"soundUp=" + fbits(18.0f)},
           {"ProcessVerticalLine"},
           "w55 sound frame t dua", [&](int side) {
               seedSound(side, 11, 7, false);
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 20.5f, 30.0f}) +
                   ",endZ=" + fbits(50.0f) +
                   ",entIn=*,bools=100010,stored=null)->1",
               "asRead=" + fbits(12.5f), "old=" + fbits(12.0f)},
           {}, "w55 sound vertikal hit dist setengah",
           [&](int side) {
               seedSound(side, 12, 7, false);
               g_pre.verticalRet.set({1});
               g_pre.colZ = 42.5f;
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 25.0f, 30.0f}) + ",",
               "asRead=" + fbits(20.0f), "old=" + fbits(12.0f)},
           {}, "w55 sound vertikal miss mode nonmask",
           [&](int side) {
               seedSound(side, 24, 4, false);
               g_pre.verticalRet.set({0});
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 25.0f, 30.0f}) + ",",
               "asRead=" + fbits(-10.0f)},
           {}, "w55 sound vertikal type bukan ped", [&](int side) {
               seedSound(side, 0, 7, false);
               wr<uint8_t>(g_fix[side].target, kTargetInfo, 2);
               g_pre.verticalRet.set({1});
               g_pre.colZ = 20.0f;
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 25.0f, 30.0f}) + ",",
               "mode=53"},
           {}, "w55 sound mode 53 di luar mask", [&](int side) {
               seedSound(side, 36, 53, false);
               g_pre.verticalRet.set({1});
               g_pre.colZ = 50.0f;
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 25.0f, 30.0f}) + ",",
               "mode=-1"},
           {}, "w55 sound mode negatif uint16", [&](int side) {
               seedSound(side, 48, -1, false);
               g_pre.verticalRet.set({1});
               g_pre.colZ = 50.0f;
               run(side);
           });
    script(c, {"ProcessVerticalLine(pos=" +
                   vecStr({10.0f, 20.5f, 30.0f}) + ",",
               "active=2", "mode=16"},
           {}, "w55 sound activecam dua posisi matriks",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.frameCounter = 60;
               wr<uint8_t>(F.cam, kActiveCam, 2);
               wr<float>(F.cam, kTransform, 999.0f);
               wr<float>(F.cam, kTransform + 4, 999.0f);
               wr<float>(F.cam, kTransform + 8, 999.0f);
               g_pre.verticalRet.set({1});
               g_pre.colZ = 35.0f;
               run(side);
           });
}

DT_TEST(wave55, w55_restore_mirror, "_ZN7CCamera24RestoreCameraAfterMirrorEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_restore)) return;
    auto run = [&](int side) {
        syncMirrorIn(side);
        f.restoreMirror[side](g_fix[side].cam);
        syncMirrorOut(side);
        out(stateLine(side));
    };
    script(c, {"SetMatrix(CAM,src=pos=" +
                   vecStr({70.0f, 80.0f, 90.0f}) + ",xy=" +
                   fbits(0.0f) + ",yy=" + fbits(-2.0f),
               "dest=CAM+0x970)",
               "CopyCameraMatrixToRWCam(CAM,1,pos=" +
                   vecStr({70.0f, 80.0f, 90.0f}) + ",",
               "CalculateFrustumPlanes(CAM,0)",
               "frontNorm=(" + fbits(0.0f) + "," + fbits(-1.0f) + ")",
               "queue=cmd=41,cursorOff=0x508,counterOff=0x508,"
               "words=41,0"},
           {"OS_Mutex", "RenderQueueProcess", "RenderQueueFlush"},
           "w55 restore mirror heading selatan", [&](int side) {
               run(side);
           });
    script(c, {"frontNorm=(" + fbits(-0.6f) + "," + fbits(0.8f) + ")",
               "OS_MutexObtain(MUTEX)", "OS_MutexRelease(MUTEX)",
               "RenderQueueProcess(QUEUE,", "RenderQueueFlush(QUEUE,"},
           {}, "w55 restore mirror mutex process flush",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedMatAt(F.store, 0, 70.0f, 80.0f, 90.0f,
                         -6.0f, 8.0f);
               wr<uint8_t>(F.queue, 0x3E8, 0);
               wr<uint8_t>(F.queue, 0x3E9, 1);
               wr<uint64_t>(F.queue, 0x400, 0);
               run(side);
           });
    script(c, {"frontNorm=(" + fbits(1.0f) + "," + fbits(0.0f) + ")",
               "camMat=pos=" + vecStr({70.0f, 80.0f, 90.0f}) +
                   ",xy=" + fbits(0.0001f)},
           {}, "w55 restore mirror heading nol diperbaiki",
           [&](int side) {
               seedMatAt(g_fix[side].store, 0, 70.0f, 80.0f, 90.0f,
                         0.0f, 0.0f);
               run(side);
           });
}

DT_TEST(wave55, w55_setup_mirror, "_ZN7CCamera20SetCameraUpForMirrorEv") {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setup)) return;
    auto run = [&](int side) {
        syncMirrorIn(side);
        f.setupMirror[side](g_fix[side].cam);
        syncMirrorOut(side);
        out(stateLine(side));
    };
    script(c, {"CopyCameraMatrixToRWCam(CAM,1,pos=" +
                   vecStr({-40.0f, 50.0f, 60.0f}) + ",xy=" +
                   fbits(3.0f) + ",yy=" + fbits(4.0f),
               "Invert(pos=" + vecStr({-40.0f, 50.0f, 60.0f}) + ",",
               "CalculateFrustumPlanes(CAM,1)",
               "frontNorm=(" + fbits(0.6f) + "," + fbits(0.8f) + ")",
               "store=pos=" + vecStr({10.0f, 20.0f, 30.0f}) +
                   ",xy=" + fbits(0.0f) + ",yy=" + fbits(1.0f),
               "queue=cmd=41,cursorOff=0x508,counterOff=0x508,"
               "words=41,1"},
           {"OS_Mutex", "RenderQueueProcess", "RenderQueueFlush",
            "SetMatrix"},
           "w55 setup mirror heading 3-4-5", [&](int side) {
               run(side);
           });
    script(c, {"frontNorm=(" + fbits(1.0f) + "," + fbits(0.0f) + ")",
               "OS_MutexObtain(MUTEX)", "OS_MutexRelease(MUTEX)",
               "RenderQueueProcess(QUEUE,", "RenderQueueFlush(QUEUE,"},
           {}, "w55 setup mirror heading nol mutex flush",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedMatAt(F.cam, kMatMirror, -40.0f, 50.0f, 60.0f,
                         0.0f, 0.0f);
               wr<uint8_t>(F.queue, 0x3E8, 0);
               wr<uint8_t>(F.queue, 0x3E9, 1);
               wr<uint64_t>(F.queue, 0x400, 0);
               run(side);
           });
    script(c, {"frontNorm=(" + fbits(0.0f) + "," + fbits(-1.0f) + ")",
               "OS_MutexObtain(MUTEX)"},
           {"RenderQueueProcess", "RenderQueueFlush"},
           "w55 setup mirror heading selatan mutex saja",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedMatAt(F.cam, kMatMirror, -40.0f, 50.0f, 60.0f,
                         0.0f, -2.0f);
               wr<uint8_t>(F.queue, 0x3E9, 1);
               run(side);
           });
}

// Diag batch63 (0 klaim): batch62 restore/setup_mirror
// crash sig11 utuh sesudah setup lulus pertama kali
// (batch61 hanya fail slot GOT rev, script belum pernah
// jalan). Pisah tahap/sisi: setup saja, lalu mirror
// satu sisi per case (fork loader mengisolasi crash).
// Lulus setup + crash satu sisi = badan/fixture sisi
// itu; crash setup = hook/patch/teardown.
DT_TEST(wave55, w55_diag_mirror_setup) {
    using namespace wave55;
    Sides s; Fns f;
    c.check(true, "w55 diag checkpoint sebelum setup");
    if (!setup(c, s, f, kM_mirror)) return;
    c.check(true, "w55 diag checkpoint sesudah setup");
}
DT_TEST(wave55, w55_diag_restore_orig) {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_restore)) return;
    g_side = 0; resetRun(); seedBase(0);
    f.restoreMirror[0](g_fix[0].cam);
    out(stateLine(0));
    c.check(true, "w55 diag restore orig selesai");
}
DT_TEST(wave55, w55_diag_restore_rev) {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_restore)) return;
    g_side = 1; resetRun(); seedBase(1);
    syncMirrorIn(1);
    f.restoreMirror[1](g_fix[1].cam);
    syncMirrorOut(1);
    out(stateLine(1));
    c.check(true, "w55 diag restore rev selesai");
}
DT_TEST(wave55, w55_diag_setup_orig) {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setup)) return;
    g_side = 0; resetRun(); seedBase(0);
    f.setupMirror[0](g_fix[0].cam);
    out(stateLine(0));
    c.check(true, "w55 diag setup orig selesai");
}
// Diag batch65 (0 klaim): sync global rev saja tanpa
// panggilan mirror. Lulus + diag rev crash = badan/
// hook rev; crash di sini = resolusi/tulis global rev.
DT_TEST(wave55, w55_diag_mirror_sync_rev) {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_mirror)) return;
    g_side = 1; resetRun(); seedBase(1);
    syncMirrorIn(1);
    syncMirrorOut(1);
    out(stateLine(1));
    c.check(true, "w55 diag mirror sync rev selesai");
}
DT_TEST(wave55, w55_diag_setup_rev) {
    using namespace wave55;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_setup)) return;
    g_side = 1; resetRun(); seedBase(1);
    syncMirrorIn(1);
    f.setupMirror[1](g_fix[1].cam);
    syncMirrorOut(1);
    out(stateLine(1));
    c.check(true, "w55 diag setup rev selesai");
}
