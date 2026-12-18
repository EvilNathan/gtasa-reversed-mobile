// Differential A/B wave 123: dua fungsi bebas envmap
// terakhir TU CustomBuildingDNPipeline --
// SetEnvMapTexture 120 byte 0x38BF50 + SetNormalMatrix
// 228 byte 0x38C56C = 2 simbol, 348 byte, 2 badan,
// 2 case. HEAD 638ee2d (wave122), verified
// 12.636/18.265 (69,18%), cases 15.282.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.382 baris / 1.358 nama unik /
// 896.896 byte, semuanya `reversed`; sesudah file ini
// 1.380 / 1.356 / 896.548, cases 15.282 -> 15.284.
// Rekonsiliasi: klaim DT_TEST menutup 16.883 baris
// (12.636 verified + 4.247 reversed menunggu lulus
// perangkat); sesudah file ini 16.885 (12.636 +
// 4.249). Kedua simbol dari RenderWare
// (229/100.228 -> 227/99.880). Kantong wave92-122
// tuntas per simbol diambil; TU DWARF
// Pipes/MBR/CustomBuildingDNPipeline.cpp (35 baris
// ledger) kini seluruhnya terklaim: kelas DN wave100,
// plugin/fx-env, SetReflMap/ResetEnvMap wave122, dan
// pasangan ini.
//
// Kenapa jujur, bukan gate/orkestrasi murni:
// SetNormalMatrix membangun matrix stack 16 float
// persis (scaleX/scaleY di diagonal [0]/[5] DAN baris
// translasi [12]/[13], [10]=1.0, sisanya 0), urutan
// sink emu_glMatrixMode(0x1702) -> emu_glPushMatrix
// -> emu_glLoadIdentity -> RwMatrixCreate x2, lalu
// mengikuti rantai deref engine/frame
// RwEngineInstance -> [engine] -> [inner+8] tanpa cek
// null perantara, RwFrameGetLTM(frame), menyalin
// 0x40 byte LTM ke matrix pertama, menimpa lane
// [3]=0, [12]=trans.x, [13]=trans.y, [14]=0 (lane
// [15] salinan utuh), RwMatrixMultiply(result, copy,
// stack), _rwOpenGLApplyRwMatrix(result), lalu
// RwMatrixDestroy(copy) sebelum Destroy(result).
// SetEnvMapTexture menulis texture+0x61=0x11 sebelum
// sink, memuat [raster+RasterExtOffset] (ldrsw
// sign-extend, tanpa cek null perantara) sebagai
// argumen emu_SetEnvMap dengan shininess*1.5f
// bit-persis dan refl=0, memanggil helper direct-bl
// SetNormalMatrix(scaleX, scaleY, trans) -- helper
// jalan asli di kedua sisi, TIDAK diklaim di case
// SetEnvMapTexture (diklaim di case-nya sendiri) --
// dan menulis doPop=0 SESUDAH helper kembali.
// Berbagi state doPop wave122: SetNormalMatrix tidak
// menyentuh doPop sama sekali. Semua sink lain
// (emu_*/RwMatrix*/RwFrameGetLTM/
// _rwOpenGLApplyRwMatrix) hanya perekam GOT kedua
// DSO; perilaku di seberang sink tidak diklaim.
// CMirrors/CustomBuilding/Emu/RenderWare sebagai
// KLAIM tetap daftar hindari; di sini hanya global
// fabrikasi lewat GOT (RasterExtOffset,
// RwEngineInstance) + sink perekam.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// CustomBuildingDNPipeline.cpp, kedua badan rev
// setara instruksi modulo penjadwalan):
// - SetEnvMapTexture: strb 0x11 [texture+0x61];
//   RasterExtOffset GOT (asli GLOB_DAT 0x84E330 ->
//   0x890108; rev ADR_GOT_PAGE RasterExtOffset),
//   ldrsw, raster=[texture], arg=[raster+offset],
//   s0=shininess*1.5f (fmov 1.5 + fmul), w1=0,
//   emu_SetEnvMap PLT 0x229D80 (JUMP_SLOT 0x845F70;
//   rev CALL26 tak-terdefinisi); bl direct
//   SetNormalMatrix 0x38C56C (rev CALL26 ke definisi
//   TU yang sama); strb wzr doPop adrp langsung
//   0x8EABEC sesudah helper kembali.
// - SetNormalMatrix: matrix stack di sp (str s0 [sp],
//   str s1 [sp+0x14], 1.0f [sp+0x28], stp s0,s1
//   [sp+0x30], nol di lane lain); w0=0x1702
//   emu_glMatrixMode PLT 0x22C000 (JUMP_SLOT
//   0x8470B0), emu_glPushMatrix PLT 0x227EA0
//   (JUMP_SLOT 0x845000), emu_glLoadIdentity PLT
//   0x22C4C0 (JUMP_SLOT 0x847310), RwMatrixCreate
//   PLT 0x22F880 (JUMP_SLOT 0x848CF0) dua kali
//   (x19=copy, x20=result); RwEngineInstance GOT
//   (asli GLOB_DAT 0x84F318 -> 0x89A358; rev
//   ADR_GOT_PAGE RwEngineInstance), rantai
//   [[RwEngineInstance]] lalu [inner+8]=frame,
//   RwFrameGetLTM PLT 0x22D6E0 (JUMP_SLOT 0x847C20);
//   salin q0 0x40 byte LTM -> copy, str wzr
//   [copy+0xC], stp trans [copy+0x30], str wzr
//   [copy+0x38]; RwMatrixMultiply PLT 0x230C30
//   (JUMP_SLOT 0x8496C8) (result, copy, sp),
//   _rwOpenGLApplyRwMatrix PLT 0x21CA80 (JUMP_SLOT
//   0x83F5F0) (result), RwMatrixDestroy PLT 0x21E4C0
//   (JUMP_SLOT 0x840310) copy lalu result. Nilai
//   balik Multiply diabaikan kedua badan.
// - doPop rev: bool anonim-namespace .bss+0x14 di TU
//   rev (simbol lokal _ZN12_GLOBAL__N_15doPopE,
//   adrp langsung tanpa GOT); di libdtrev ia
//   ter-prefix rev_ dan ter-globalize bila unik
//   (build_apk.sh), jadi sisi rev diakses revNamedFn
//   rev__ZN12_GLOBAL__N_15doPopE dan sisi asli
//   in-place base+0x8EABEC -- asimetri alamat
//   dinyatakan eksplisit, keduanya
//   disimpan/dipulihkan utuh per case. Setup gagal
//   eksplisit bila ekspor rev_ fungsi/doPop atau slot
//   GOT sink/global wajib hilang di salah satu DSO
//   (nama polos + awalan rev_ di sisi rev).
//
// Fabrikasi per sisi: texture 0x80 ([0]=raster,
// byte 0x61), raster 0x120 (penunjuk di +0x40, slot
// argumen di +0x00/+0x20/+0x40/+0x80 untuk offset
// -0x40/-0x20/0/+0x40), envA/envB penanda argumen
// sink, rantai engine engineObj->inner->frame (+
// rantai B untuk mutasi), ltmSrc/ltmAlt 0x50 (16 lane
// seed berbeda + guard), pool matrix MAT0..MAT3
// 0x50 yang dikembalikan perekam RwMatrixCreate
// bergiliran; seed pola sama kedua sisi, oracle
// log+state persis (lane matrix/LTM bit-persis, hash
// ternormalisasi pointer) + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// skrip mutasi di bawah -- emu_glMatrixMode menukar
// RwEngineInstance ke rantai B (deref frame sesudah
// sink emu, GetLTM menerima FRAMEB); RwMatrixCreate
// kedua menulis doPop=0x5A + mengubah lane LTM
// (salinan melihat mutasi, doPop bertahan karena
// SetNormalMatrix tidak menyentuhnya);
// RwFrameGetLTM mengubah lane LTM sebelum kembali
// (salinan melihat mutasi) + menukar inner[1] ke
// frameB (argumen sudah dimuat FRAME), dan varian
// mengembalikan ltmAlt; RwMatrixMultiply menulis
// result[0] + copy[1] sesudah mencatat (Apply melihat
// result termutasi); RwMatrixDestroy pertama menulis
// doPop (destroy kedua tetap jalan), destroy kedua
// menulis doPop=0xFF di case SetEnvMapTexture (badan
// menimpanya 0 sesudah helper kembali);
// emu_SetEnvMap menulis doPop=0xFE + texture+0x61=
// 0x77 + RasterExtOffset=0 (argumen sink sudah
// dimuat, byte 0x61 tidak ditulis ulang badan,
// panggilan kedua memakai offset baru). Perekam lain
// hanya mencatat argumen + doPop yang terlihat.
//
// Yang ditolak gelombang ini: CSkidmarks::Shutdown
// 40 (satu sink tanpa cabang, ditolak wave63),
// SurfaceInfos_c::Init 64 (memset + 3 helper loader
// direct-bl, orkestrasi nested Init), Fx_c::Init 100
// (nested Fx Init), GetModelFromName 20 (store +
// tail-call helper Models), CCollisionPlugin::
// SetModelInfo 12 (store global saja, CCollision
// sisa), CCustomBuildingRenderer::Initialise 36/
// Shutdown 20 (gate CustomBuilding), dan sisa daftar
// hindari wave39-122 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai klaim,
// callback traversal Clump/Ped/Models, CustomBuilding
// renderer gate, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware sebagai
// klaim, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// ES2BindActiveTextures, customCarPipelineSetup-
// AtomicCB, IdleThread/Render_BeforeClouds,
// RxHeapGetGlobalHeap, RwRasterSetKeepCPU,
// ResetBlend/InvalidateRState, PerformanceWarning,
// Breakable*, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render mahal,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-122 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong berikutnya dari
// sisa 1.380 ala wave92/111/114/117-122 (saudara TU
// terlewat label blanket / pasangan berbagi state
// murah); jangan paksa bila gate/orkestrasi murni.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: ptr perantara null (texture/raster pada
// SetEnvMapTexture, RwEngineInstance/engine/inner
// pada rantai frame, return RwMatrixCreate/
// RwFrameGetLTM null yang lalu di-memcpy/ditulis --
// deref tanpa guard kedua sisi, tidak diskrip);
// RasterExtOffset sangat besar/negatif membaca jauh
// melewati guard fabrikasi tidak diuji; byte
// tetangga doPop asli/rev tidak di-oracle (hanya
// byte doPop disimpan/dipulihkan); keunikan ekspor
// rev__ZN12_GLOBAL__N_15doPopE di libdtrev hasil
// build penuh + slot GOT di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila hilang);
// dynamic-init libdtrev dineuter infra, storage rev
// di-seed fabrikasi per skrip jadi tidak bergantung
// padanya; shininess NaN tidak diskrip (payload
// fmul bergantung perangkat, bukan badan ini).
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w123_envmap_settex  SetEnvMapTexture 0x38BF50
//   w123_envmap_normal  SetNormalMatrix 0x38C56C
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave123 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex8(uint32_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFF);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
float floatFromBits(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}
std::string lanes16(const void* p) {
    std::string s = "[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ",";
        s += hex32(rd<uint32_t>(p, (size_t)i * 4));
    }
    return s + "]";
}

struct Fixture {
    alignas(8) unsigned char texture[0x80];
    alignas(8) unsigned char raster[0x120];
    alignas(8) unsigned char envA[0x20];
    alignas(8) unsigned char envB[0x20];
    alignas(8) unsigned char engineObj[0x20];
    alignas(8) unsigned char inner[0x20];
    alignas(8) unsigned char frame[0x20];
    alignas(8) unsigned char engineObjB[0x20];
    alignas(8) unsigned char innerB[0x20];
    alignas(8) unsigned char frameB[0x20];
    alignas(8) unsigned char ltmSrc[0x50];
    alignas(8) unsigned char ltmAlt[0x50];
    alignas(8) unsigned char mat[4][0x50];
    alignas(8) void* engineVal;
    alignas(8) int32_t rasterExtOffset;
    int32_t pad;
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
// doPop per sisi: asli in-place base+0x8EABEC, rev
// ekspor revNamedFn; keduanya adrp langsung tanpa GOT.
unsigned char* g_doPop[2] = {nullptr, nullptr};
unsigned char g_savedDoPop[2] = {0, 0};
bool g_doPopSaved = false;

unsigned char* rasterPtr(int side) { return g_fix[side].raster + 0x40; }
std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.texture) return "TEX";
    if (p == rasterPtr(g_side)) return "RASTER";
    if (p == F.raster) return "RASTERBASE";
    if (p == F.envA) return "ENVA";
    if (p == F.envB) return "ENVB";
    if (p == F.engineObj) return "ENGINE";
    if (p == F.inner) return "INNER";
    if (p == F.frame) return "FRAME";
    if (p == F.engineObjB) return "ENGINEB";
    if (p == F.innerB) return "INNERB";
    if (p == F.frameB) return "FRAMEB";
    if (p == F.ltmSrc) return "LTMSRC";
    if (p == F.ltmAlt) return "LTMALT";
    for (int i = 0; i < 4; ++i)
        if (p == F.mat[i]) return "MAT" + num(i);
    return "BADPTR";
}
std::string tagQword(uint64_t v) {
    if (v == 0) return "null";
    if (v == 0x5A5A5A5A5A5A5A5Aull) return "pat";
    return tagPtr(reinterpret_cast<const void*>(v));
}

struct Preset {
    int mutateMode = 0;
    int mutateAt = 0; // kemunculan sink ke-N (1-based)
    uint8_t mutateByte = 0;
    bool mutated = false;
};
Preset g_pre;
int g_setCount = 0;
int g_modeCount = 0;
int g_pushCount = 0;
int g_identCount = 0;
int g_createCount = 0;
int g_getltmCount = 0;
int g_multCount = 0;
int g_applyCount = 0;
int g_destroyCount = 0;

void seedLtm(unsigned char* p, uint32_t base, unsigned char guard) {
    for (int i = 0; i < 16; ++i)
        wr<uint32_t>(p, (size_t)i * 4,
                     base + (uint32_t)i * 0x00100000u);
    std::memset(p + 0x40, guard, 0x10);
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.texture, 0xA5, sizeof F.texture);
    std::memset(F.raster, 0x5A, sizeof F.raster);
    std::memset(F.envA, 0x11, sizeof F.envA);
    std::memset(F.envB, 0x22, sizeof F.envB);
    std::memset(F.engineObj, 0x31, sizeof F.engineObj);
    std::memset(F.inner, 0x32, sizeof F.inner);
    std::memset(F.frame, 0x33, sizeof F.frame);
    std::memset(F.engineObjB, 0x41, sizeof F.engineObjB);
    std::memset(F.innerB, 0x42, sizeof F.innerB);
    std::memset(F.frameB, 0x43, sizeof F.frameB);
    wr<void*>(F.texture, 0, rasterPtr(side));
    F.texture[0x61] = 0;
    F.engineVal = F.engineObj;
    wr<void*>(F.engineObj, 0, F.inner);
    wr<void*>(F.inner, 0x08, F.frame);
    wr<void*>(F.engineObjB, 0, F.innerB);
    wr<void*>(F.innerB, 0x08, F.frameB);
    seedLtm(F.ltmSrc, 0x3E800000u, 0xEE);
    seedLtm(F.ltmAlt, 0x3F000000u, 0xDD);
    for (int i = 0; i < 4; ++i)
        std::memset(F.mat[i], 0xC0 + i, sizeof F.mat[i]);
    F.rasterExtOffset = 0x40;
    F.pad = 0x12345678;
    *g_doPop[side] = 0;
}
// Pasang slot argumen [raster+offset] -> env.
void armRaster(int side, int32_t offset, void* env) {
    Fixture& F = g_fix[side];
    wr<void*>(F.texture, 0, rasterPtr(side));
    F.rasterExtOffset = offset;
    wr<void*>(F.raster, (size_t)(0x40 + offset), env);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    static const int kSlots[4] = {0x00, 0x20, 0x40, 0x80};
    std::string slots;
    unsigned char normR[sizeof F.raster];
    std::memcpy(normR, F.raster, sizeof normR);
    for (int i = 0; i < 4; ++i) {
        if (i) slots += ",";
        uint64_t v = rd<uint64_t>(F.raster, kSlots[i]);
        slots += hex8((uint32_t)kSlots[i]) + ":" + tagQword(v);
        wr<uint64_t>(normR, kSlots[i],
                     v == 0x5A5A5A5A5A5A5A5Aull ? v : 0xE77ull);
    }
    unsigned char normT[sizeof F.texture];
    std::memcpy(normT, F.texture, sizeof normT);
    wr<uint64_t>(normT, 0, 0xE77ull);
    std::string matHash;
    for (int i = 0; i < 4; ++i) {
        if (i) matHash += "/";
        matHash += hashBytes(F.mat[i], sizeof F.mat[i]);
    }
    out("state doPop=" + hex8(*g_doPop[g_side]) +
        " tex61=" + hex8(F.texture[0x61]) +
        " tex0=" + tagPtr(rd<void*>(F.texture, 0)) +
        " offset=" + num(F.rasterExtOffset) +
        " engine=" + tagPtr(F.engineVal) +
        " inner1=" + tagPtr(rd<void*>(F.inner, 0x08)) +
        " set=" + num(g_setCount) +
        " mode=" + num(g_modeCount) +
        " push=" + num(g_pushCount) +
        " ident=" + num(g_identCount) +
        " create=" + num(g_createCount) +
        " getltm=" + num(g_getltmCount) +
        " mult=" + num(g_multCount) +
        " apply=" + num(g_applyCount) +
        " destroy=" + num(g_destroyCount) + " slots=[" +
        slots + "] hash=" + hashBytes(normT, sizeof normT) +
        "/" + hashBytes(normR, sizeof normR) + "/" +
        hashBytes(F.ltmSrc, sizeof F.ltmSrc) + "/" +
        hashBytes(F.ltmAlt, sizeof F.ltmAlt) + "/" + matHash +
        "/" + hashBytes(F.envA, sizeof F.envA) + "/" +
        hashBytes(F.envB, sizeof F.envB));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 21 RwMatrixCreate ke-mutateAt: doPop=mutateByte,
//    ltmSrc lane2=0x12345678
// 22 RwMatrixDestroy ke-mutateAt: doPop=mutateByte
// 24 RwFrameGetLTM: ltmSrc lane0/15 diubah,
//    inner[1]=frameB (argumen sudah dimuat)
// 25 RwFrameGetLTM mengembalikan ltmAlt
// 26 RwMatrixMultiply: result[0]=0xDEADBEEF,
//    copy[1]=0x11111111 sesudah mencatat
// 27 emu_glMatrixMode: engineVal=engineObjB
// 28 emu_SetEnvMap: doPop=0xFE, texture+0x61=0x77,
//    RasterExtOffset=0
void rec_SetEnvMap(void* arg, float shininess, int32_t refl) {
    ++g_setCount;
    uint32_t bits;
    std::memcpy(&bits, &shininess, sizeof bits);
    out("emu_SetEnvMap[sink](" + tagPtr(arg) +
        ",shin=" + hex32(bits) + ",refl=" + num(refl) +
        ",doPop=" + hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 28) return;
    Fixture& F = g_fix[g_side];
    *g_doPop[g_side] = 0xFE;
    F.texture[0x61] = 0x77;
    F.rasterExtOffset = 0;
    g_pre.mutated = true;
    out("mutasi-setenvmap(mode=28)");
}
void rec_glMatrixMode(uint32_t mode) {
    ++g_modeCount;
    out("emu_glMatrixMode[sink](mode=" + hex32(mode) +
        ",doPop=" + hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 27) return;
    g_fix[g_side].engineVal = g_fix[g_side].engineObjB;
    g_pre.mutated = true;
    out("mutasi-glmatrixmode(mode=27)");
}
void rec_glPushMatrix() {
    ++g_pushCount;
    out("emu_glPushMatrix[sink](doPop=" +
        hex8(*g_doPop[g_side]) + ")");
}
void rec_glLoadIdentity() {
    ++g_identCount;
    out("emu_glLoadIdentity[sink](doPop=" +
        hex8(*g_doPop[g_side]) + ")");
}
void* rec_MatrixCreate() {
    int idx = g_createCount++;
    void* p = g_fix[g_side].mat[idx % 4];
    out("RwMatrixCreate[sink]->" + tagPtr(p) +
        " doPop=" + hex8(*g_doPop[g_side]));
    if (!g_pre.mutated && g_pre.mutateMode == 21 &&
        g_createCount == g_pre.mutateAt) {
        *g_doPop[g_side] = g_pre.mutateByte;
        wr<uint32_t>(g_fix[g_side].ltmSrc, 0x08, 0x12345678u);
        g_pre.mutated = true;
        out("mutasi-matrixcreate(mode=21)");
    }
    return p;
}
void* rec_FrameGetLTM(void* frame) {
    ++g_getltmCount;
    Fixture& F = g_fix[g_side];
    void* ret = F.ltmSrc;
    if (!g_pre.mutated && g_pre.mutateMode == 25) {
        ret = F.ltmAlt;
        g_pre.mutated = true;
    }
    out("RwFrameGetLTM[sink](" + tagPtr(frame) + ")->" +
        tagPtr(ret) + " doPop=" + hex8(*g_doPop[g_side]));
    if (g_pre.mutateMode == 25 && g_pre.mutated)
        out("mutasi-framegetltm(mode=25)");
    if (!g_pre.mutated && g_pre.mutateMode == 24) {
        wr<uint32_t>(F.ltmSrc, 0x00, 0x0BADF00Du);
        wr<uint32_t>(F.ltmSrc, 0x3C, 0x0D15EA5Eu);
        wr<void*>(F.inner, 0x08, F.frameB);
        g_pre.mutated = true;
        out("mutasi-framegetltm(mode=24)");
    }
    return ret;
}
void* rec_MatrixMultiply(void* result, const void* a,
                         const void* b) {
    ++g_multCount;
    // b adalah matrix stack badan: bukan fabrikasi.
    std::string bTag = tagPtr(b);
    if (bTag == "BADPTR") bTag = "STACK";
    out("RwMatrixMultiply[sink](out=" + tagPtr(result) +
        ",a=" + tagPtr(a) + lanes16(a) + ",b=" + bTag +
        lanes16(b) + ",doPop=" + hex8(*g_doPop[g_side]) +
        ")");
    if (!g_pre.mutated && g_pre.mutateMode == 26) {
        wr<uint32_t>(result, 0x00, 0xDEADBEEFu);
        wr<uint32_t>(const_cast<void*>(a), 0x04, 0x11111111u);
        g_pre.mutated = true;
        out("mutasi-matrixmultiply(mode=26)");
    }
    return result;
}
void rec_ApplyRwMatrix(void* m) {
    ++g_applyCount;
    out("rwOpenGLApplyRwMatrix[sink](" + tagPtr(m) +
        lanes16(m) + ",doPop=" + hex8(*g_doPop[g_side]) +
        ")");
}
void rec_MatrixDestroy(void* m) {
    ++g_destroyCount;
    out("RwMatrixDestroy[sink](" + tagPtr(m) +
        ",doPop=" + hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 22 ||
        g_destroyCount != g_pre.mutateAt)
        return;
    *g_doPop[g_side] = g_pre.mutateByte;
    g_pre.mutated = true;
    out("mutasi-matrixdestroy(mode=22)");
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
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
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
                    reinterpret_cast<void**>(norm(rel->r_offset)));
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
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (g_doPopSaved) {
            for (int side = 0; side < 2; ++side)
                if (g_doPop[side]) *g_doPop[side] = g_savedDoPop[side];
            g_doPopSaved = false;
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    const char* mangled =
        which == 0 ? "_Z16SetEnvMapTextureP9RwTexturefff5RwV2d"
                   : "_Z15SetNormalMatrixff5RwV2d";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    bool ok = true;
    auto patchName = [&](int side, const std::string& name,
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
    auto patchBoth = [&](const char* name, void* value,
                         const char* what) {
        for (int side = 0; side < 2; ++side) {
            bool found = false;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found, what);
            if (!found) ok = false;
        }
    };
    // Sink perekam kedua case sama: helper direct-bl
    // SetNormalMatrix jalan asli di case SetEnvMapTexture,
    // jadi seluruh sink rantai matrix dipasang di keduanya.
    patchBoth("_Z13emu_SetEnvMapPvfi",
              reinterpret_cast<void*>(&rec_SetEnvMap),
              "w123 slot GOT emu_SetEnvMap");
    patchBoth("_Z16emu_glMatrixModej",
              reinterpret_cast<void*>(&rec_glMatrixMode),
              "w123 slot GOT emu_glMatrixMode");
    patchBoth("_Z16emu_glPushMatrixv",
              reinterpret_cast<void*>(&rec_glPushMatrix),
              "w123 slot GOT emu_glPushMatrix");
    patchBoth("_Z18emu_glLoadIdentityv",
              reinterpret_cast<void*>(&rec_glLoadIdentity),
              "w123 slot GOT emu_glLoadIdentity");
    patchBoth("_Z14RwMatrixCreatev",
              reinterpret_cast<void*>(&rec_MatrixCreate),
              "w123 slot GOT RwMatrixCreate");
    patchBoth("_Z15RwMatrixDestroyP11RwMatrixTag",
              reinterpret_cast<void*>(&rec_MatrixDestroy),
              "w123 slot GOT RwMatrixDestroy");
    patchBoth("_Z13RwFrameGetLTMP7RwFrame",
              reinterpret_cast<void*>(&rec_FrameGetLTM),
              "w123 slot GOT RwFrameGetLTM");
    patchBoth("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_",
              reinterpret_cast<void*>(&rec_MatrixMultiply),
              "w123 slot GOT RwMatrixMultiply");
    patchBoth("_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag",
              reinterpret_cast<void*>(&rec_ApplyRwMatrix),
              "w123 slot GOT _rwOpenGLApplyRwMatrix");
    // Global fabrikasi per sisi.
    for (int side = 0; side < 2; ++side) {
        bool found = false;
        if (side)
            patchName(side, "rev_RasterExtOffset",
                      (void*)&g_fix[side].rasterExtOffset, found);
        patchName(side, "RasterExtOffset",
                  (void*)&g_fix[side].rasterExtOffset, found);
        c.check(found, "w123 slot GOT RasterExtOffset");
        if (!found) ok = false;
        found = false;
        if (side)
            patchName(side, "rev_RwEngineInstance",
                      (void*)&g_fix[side].engineVal, found);
        patchName(side, "RwEngineInstance",
                  (void*)&g_fix[side].engineVal, found);
        c.check(found, "w123 slot GOT RwEngineInstance");
        if (!found) ok = false;
    }
    // doPop adrp langsung: asli in-place, rev ekspor.
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(fn[0], &info) && info.dli_fbase)
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    g_doPop[0] = base ? reinterpret_cast<unsigned char*>(base + 0x8EABEC)
                      : nullptr;
    g_doPop[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN12_GLOBAL__N_15doPopE"));
    c.check(g_doPop[0] != nullptr, "w123 doPop asli base+0x8EABEC");
    c.check(g_doPop[1] != nullptr,
            "w123 doPop rev rev__ZN12_GLOBAL__N_15doPopE");
    if (!g_doPop[0] || !g_doPop[1]) ok = false;
    if (ok) {
        g_savedDoPop[0] = *g_doPop[0];
        g_savedDoPop[1] = *g_doPop[1];
        g_doPopSaved = true;
    }
    c.check(ok, which == 0 ? "w123 GOT patch envmap-settex"
                           : "w123 GOT patch envmap-normal");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_setCount = g_modeCount = g_pushCount = g_identCount = 0;
        g_createCount = g_getltmCount = g_multCount = 0;
        g_applyCount = g_destroyCount = 0;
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

struct V2d {
    float x, y;
};

void runNormal(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, uint32_t sx, uint32_t sy, uint32_t tx,
                    uint32_t ty) {
        reinterpret_cast<void (*)(float, float, V2d)>(fn[side])(
            floatFromBits(sx), floatFromBits(sy),
            V2d{floatFromBits(tx), floatFromBits(ty)});
        dumpState();
    };
    // Dasar: urutan sink persis, matrix stack diagonal+
    // translasi, salinan LTM lane 3/12/13/14 ditimpa,
    // lane 15 utuh, doPop preset 0xFF tidak disentuh.
    script(c,
           {"emu_glMatrixMode[sink](mode=00001702,doPop=ff)\n"
            "emu_glPushMatrix[sink](doPop=ff)\n"
            "emu_glLoadIdentity[sink](doPop=ff)\n"
            "RwMatrixCreate[sink]->MAT0 doPop=ff\n"
            "RwMatrixCreate[sink]->MAT1 doPop=ff\n"
            "RwFrameGetLTM[sink](FRAME)->LTMSRC doPop=ff",
            "RwMatrixMultiply[sink](out=MAT1,a=MAT0"
            "[3e800000,3e900000,3ea00000,00000000,3ec00000,"
            "3ed00000,3ee00000,3ef00000,3f000000,3f100000,"
            "3f200000,3f300000,3e000000,bfc00000,00000000,"
            "3f700000],b=STACK"
            "[40000000,00000000,00000000,00000000,00000000,"
            "3f000000,00000000,00000000,00000000,00000000,"
            "3f800000,00000000,40000000,3f000000,00000000,"
            "00000000],doPop=ff)",
            "rwOpenGLApplyRwMatrix[sink](MAT1",
            "RwMatrixDestroy[sink](MAT0,doPop=ff)\n"
            "RwMatrixDestroy[sink](MAT1,doPop=ff)",
            "state doPop=ff", "set=0 mode=1 push=1 ident=1",
            "create=2 getltm=1 mult=1 apply=1 destroy=2"},
           {"BADPTR", "emu_SetEnvMap", "FRAMEB"},
           "w123 normal dasar urutan matrix dopop utuh",
           [&](int side) {
               *g_doPop[side] = 0xFF;
               call(side, 0x40000000u, 0x3F000000u, 0x3E000000u,
                    0xBFC00000u);
           });
    // Scale -0.0/NaN, trans Inf/denormal bit-persis di
    // stack + lane translasi; panggilan kedua pool
    // MAT2/MAT3.
    script(c,
           {"b=STACK[80000000,00000000,00000000,00000000,"
            "00000000,7fc00001,00000000,00000000,00000000,"
            "00000000,3f800000,00000000,80000000,7fc00001,"
            "00000000,00000000]",
            "3f300000,7f800000,00000001,00000000,3f700000]",
            "panggil-kedua", "RwMatrixCreate[sink]->MAT2",
            "RwMatrixCreate[sink]->MAT3",
            "RwMatrixDestroy[sink](MAT2",
            "RwMatrixDestroy[sink](MAT3", "create=4",
            "destroy=4", "state doPop=00"},
           {"BADPTR"},
           "w123 normal bit persis panggilan kedua",
           [&](int side) {
               call(side, 0x80000000u, 0x7FC00001u, 0x7F800000u,
                    0x00000001u);
               out("panggil-kedua");
               call(side, 0x3F800000u, 0x3F800000u, 0u, 0u);
           });
    // Mutasi emu_glMatrixMode engine rantai B: deref
    // frame sesudah sink emu, GetLTM menerima FRAMEB.
    script(c,
           {"mutasi-glmatrixmode(mode=27)",
            "RwFrameGetLTM[sink](FRAMEB)->LTMSRC",
            "engine=ENGINEB"},
           {"BADPTR", "RwFrameGetLTM[sink](FRAME)"},
           "w123 normal mutasi engine rantai b",
           [&](int side) {
               g_pre.mutateMode = 27;
               call(side, 0x40000000u, 0x3F000000u, 0u, 0u);
           });
    // Mutasi RwMatrixCreate kedua doPop=0x5A + lane
    // LTM: salinan melihat lane termutasi, doPop akhir
    // mutasi bertahan (badan tidak menyentuhnya).
    script(c,
           {"mutasi-matrixcreate(mode=21)",
            "a=MAT0[3e800000,3e900000,12345678,00000000,",
            "state doPop=5a"},
           {"BADPTR"},
           "w123 normal mutasi create dopop ltm",
           [&](int side) {
               g_pre.mutateMode = 21;
               g_pre.mutateAt = 2;
               g_pre.mutateByte = 0x5A;
               call(side, 0x40000000u, 0x3F000000u, 0u, 0u);
           });
    // Mutasi RwFrameGetLTM lane LTM + inner[1]=frameB:
    // salinan melihat lane termutasi, argumen sink
    // sudah dimuat FRAME sebelum mutasi.
    script(c,
           {"RwFrameGetLTM[sink](FRAME)->LTMSRC",
            "mutasi-framegetltm(mode=24)",
            "a=MAT0[0badf00d,3e900000,3ea00000,00000000,",
            "00000000,0d15ea5e]", "inner1=FRAMEB"},
           {"BADPTR", "RwFrameGetLTM[sink](FRAMEB)"},
           "w123 normal mutasi getltm lane inner",
           [&](int side) {
               g_pre.mutateMode = 24;
               call(side, 0x40000000u, 0x3F000000u, 0u, 0u);
           });
    // Mutasi RwMatrixMultiply result[0]+copy[1]: Apply
    // melihat result termutasi.
    script(c,
           {"mutasi-matrixmultiply(mode=26)",
            "rwOpenGLApplyRwMatrix[sink](MAT1[deadbeef,",
            "destroy=2"},
           {"BADPTR"},
           "w123 normal mutasi multiply apply",
           [&](int side) {
               g_pre.mutateMode = 26;
               call(side, 0x40000000u, 0x3F000000u, 0u, 0u);
           });
    // Mutasi RwMatrixDestroy pertama doPop=0xA5:
    // destroy kedua tetap jalan, nilai akhir mutasi.
    script(c,
           {"mutasi-matrixdestroy(mode=22)",
            "RwMatrixDestroy[sink](MAT1,doPop=a5)",
            "state doPop=a5", "destroy=2"},
           {"BADPTR"},
           "w123 normal mutasi destroy pertama",
           [&](int side) {
               g_pre.mutateMode = 22;
               g_pre.mutateAt = 1;
               g_pre.mutateByte = 0xA5;
               call(side, 0x40000000u, 0x3F000000u, 0u, 0u);
           });
}

void runSetTex(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, uint32_t shin, uint32_t sx,
                    uint32_t sy, uint32_t tx, uint32_t ty) {
        reinterpret_cast<void (*)(void*, float, float, float, V2d)>(
            fn[side])(g_fix[side].texture, floatFromBits(shin),
                      floatFromBits(sx), floatFromBits(sy),
                      V2d{floatFromBits(tx), floatFromBits(ty)});
        dumpState();
    };
    // Dasar offset +0x40: tex61 0->0x11, shininess
    // 1.0*1.5=1.5 bit-persis refl=0, helper jalan,
    // doPop preset 0xFF ditimpa 0 sesudah helper.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=3fc00000,refl=0,"
            "doPop=ff)\n"
            "emu_glMatrixMode[sink](mode=00001702,doPop=ff)",
            "b=STACK[40000000,00000000,00000000,00000000,"
            "00000000,3f000000,",
            "state doPop=00 tex61=11", "offset=64",
            "80:ENVA", "set=1 mode=1", "destroy=2"},
           {"BADPTR", "ENVB"},
           "w123 settex dasar offset positif dopop nol",
           [&](int side) {
               *g_doPop[side] = 0xFF;
               armRaster(side, 0x40, g_fix[side].envA);
               call(side, 0x3F800000u, 0x40000000u, 0x3F000000u,
                    0x3E000000u, 0xBFC00000u);
           });
    // Offset 0 envB shininess -0.0, lalu offset -0x20
    // env null shininess 2.0*1.5=3.0; argumen sink
    // null tanpa cek.
    script(c,
           {"emu_SetEnvMap[sink](ENVB,shin=80000000,refl=0",
            "emu_SetEnvMap[sink](null,shin=40400000,refl=0",
            "set=2", "40:ENVB", "20:null", "tex61=11"},
           {"BADPTR", "ENVA"},
           "w123 settex offset nol negatif null",
           [&](int side) {
               armRaster(side, 0, g_fix[side].envB);
               call(side, 0x80000000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
               armRaster(side, -0x20, nullptr);
               call(side, 0x40000000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
           });
    // Offset -0x40 slot pangkal raster, shininess Inf
    // dan denormal terkecil*1.5 membulat ke 2 ulp.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=7f800000,refl=0",
            "emu_SetEnvMap[sink](ENVA,shin=00000002,refl=0",
            "00:ENVA", "offset=-64", "set=2"},
           {"BADPTR"},
           "w123 settex offset negatif jauh inf denormal",
           [&](int side) {
               armRaster(side, -0x40, g_fix[side].envA);
               call(side, 0x7F800000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
               call(side, 0x00000001u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
           });
    // Mutasi emu_SetEnvMap doPop/tex61/offset: argumen
    // sudah dimuat envA, tex61=0x77 tidak ditulis ulang
    // badan, doPop ditimpa 0 sesudah helper; panggilan
    // kedua memakai offset 0 -> envB, tex61=0x11 lagi.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=3fc00000,refl=0",
            "mutasi-setenvmap(mode=28)",
            "state doPop=00 tex61=77", "offset=0",
            "panggil-kedua",
            "emu_SetEnvMap[sink](ENVB,shin=3fc00000,refl=0",
            "state doPop=00 tex61=11", "set=2"},
           {"BADPTR"},
           "w123 settex mutasi setenvmap panggilan kedua",
           [&](int side) {
               g_pre.mutateMode = 28;
               armRaster(side, 0x40, g_fix[side].envA);
               wr<void*>(g_fix[side].raster, 0x40,
                         g_fix[side].envB);
               call(side, 0x3F800000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
               out("panggil-kedua");
               call(side, 0x3F800000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
           });
    // Mutasi RwMatrixDestroy kedua (di helper)
    // doPop=0xFF: badan menulis 0 sesudah helper
    // kembali, nilai mutasi tidak bertahan.
    script(c,
           {"mutasi-matrixdestroy(mode=22)",
            "state doPop=00 tex61=11", "destroy=2"},
           {"BADPTR", "state doPop=ff"},
           "w123 settex mutasi destroy dopop ditimpa",
           [&](int side) {
               g_pre.mutateMode = 22;
               g_pre.mutateAt = 2;
               g_pre.mutateByte = 0xFF;
               armRaster(side, 0x40, g_fix[side].envA);
               call(side, 0x3F800000u, 0x3F800000u, 0x3F800000u,
                    0u, 0u);
           });
    // Mutasi RwFrameGetLTM mengembalikan ltmAlt:
    // salinan dari seed alt, lane translasi ditimpa.
    script(c,
           {"RwFrameGetLTM[sink](FRAME)->LTMALT",
            "mutasi-framegetltm(mode=25)",
            "a=MAT0[3f000000,3f100000,3f200000,00000000,",
            "3e000000,bfc00000,00000000,3ff00000]"},
           {"BADPTR"},
           "w123 settex mutasi getltm alt",
           [&](int side) {
               g_pre.mutateMode = 25;
               armRaster(side, 0x40, g_fix[side].envA);
               call(side, 0x3F800000u, 0x40000000u, 0x3F000000u,
                    0x3E000000u, 0xBFC00000u);
           });
}

} // namespace wave123

// ------------------------------------------------------------- case
DT_TEST(wave123, w123_envmap_settex,
        "_Z16SetEnvMapTextureP9RwTexturefff5RwV2d") {
    using namespace wave123;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runSetTex(c, fn);
}
DT_TEST(wave123, w123_envmap_normal, "_Z15SetNormalMatrixff5RwV2d") {
    using namespace wave123;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runNormal(c, fn);
}
