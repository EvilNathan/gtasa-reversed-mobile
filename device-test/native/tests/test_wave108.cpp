// Differential A/B wave 108: upgrade parsial gelombang 78 --
// kantong CPedModelInfo non-D0 yang ditunjuk wave107:
// SetClump 100 + CreateHitColModelSkinned 460 +
// AnimatePedColModelSkinned 520 +
// AnimatePedColModelSkinnedWorld 376 = 4 simbol, 1456
// byte, 364 byte/simbol. HEAD 9250276 (wave107), verified
// 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.411 baris / 1.387 nama unik, semuanya
// `reversed`; sesudah file ini 1.407 / 1.383, cases
// 15.255 -> 15.259. Kantong nominal lebih murah semuanya
// sudah ditolak wave107 dan penolakannya TIDAK gugur
// gelombang ini (CShadowCamera D1/D2 4-byte duplikat,
// CCustomBuildingRenderer gate delegasi, MenuScreen
// dtor/MobileMenu, CTaskComplexProstituteSolicit/
// CProjectile dtor, RenderQueue RQ, CPlayerSkin
// skeleton/trap, CAEStreamThread AEStream, CCheat,
// OALSource/OALBuffer OpenAL state, TextureDatabaseEntry,
// ES2Texture, CAEStaticChannel, CPlantColEntEntry
// PlantMgr, CTaskComplexPlayHandSignalAnim dtor,
// CColStore 314 quadtree/pool statik + CStreaming loader
// gate/cache, C3dMarker 344 specialfx blanket,
// CAEAudioHardware 345 blanket). Sesudah kantong ini:
// CRealTimeShadow non-gate 3/1168 = 389
// (SetShadowedObject 516 + Update 528 + Render 124;
// DrawBorderAroundTexture gate 8-byte tidak ikut),
// lalu CCredits::RenderCredits 24804 satu simbol.
//
// Asal parsial/tidak: proposals/library2/09-models-sisa.md
// + proposals/fclass/models.md memberi SetClump tier
// parsial dan tiga fungsi skinned tier tidak dengan
// alasan generik pra-GOT-recorder yang sama ("butuh pohon
// RwFrame/clump/material RW + plugin offset
// (node-name/hierarchy/visibility/MatFX) atau TXD/file:
// hanya sub-jalur crafted yang terisolasi" / "skin/
// clump-instance/hierarchy RW hidup yang tak bisa
// difabrikasi jujur"), dan daftar hindari wave39-107
// memuatnya sebagai blanket "PedModelInfo/Roadsign/
// MobileMenu". Alasan baru eksplisit penolakan itu gugur
// per simbol: tidak satu pun dari empat badan membaca
// pohon frame/material/skin hidup -- permukaan sentuhnya
// persis (TERAMATI source/game/ModelInfo/
// PedWeaponTimeModelInfo.{h,cpp}) self m_pRwObject +0x40
// dan m_pHitColModel +0x60, clump->frame +0x08 lalu
// pointer aritmetika frame+0x20 (tanpa deref frame),
// array statik m_pPedIds/m_pColNodeInfos, dua pointer
// global CGame::m_pWorkingMatrix1/2, dan sink dispatch
// yang semuanya bisa diganti perekam lewat slot GOT
// kedua DSO persis pola wave37-107: base
// CClumpModelInfo::SetClump + SetFrameIds (keduanya
// sudah diklaim wave98 sebagai badan, di sini sink),
// CreateHitColModelSkinned internal (sink di case
// SetClump/Animate/World, klaim hanya di case-nya
// sendiri), RpClumpForAllAtomics (callback
// SetAtomicRendererCB + data RenderPedCB ditag dari
// alamat ter-resolve per sisi, jadi callback/data salah
// terlihat), GetAnimHierarchyFromClump/
// FromSkinClump, CColModel::operator new + ctor +
// AllocateData, RwMatrixInvert, RpHAnimHierarchy-
// GetMatrixArray, RpHAnimIDGetIndex, RwMatrixTransform,
// RwV3dTransformPoints, CSphere::Set, CBox::Set.
// Global dialihkan ke storage fabrikasi per sisi lewat
// slot GOT: m_pPedIds, m_pColNodeInfos (isi array
// diganti skrip, jadi badan yang membaca array asli
// terlihat beda), dan slot pointer m_pWorkingMatrix1/2
// ke variabel pointer fabrikasi. memcpy working2=
// working1 SENGAJA tidak dipatch: kedua sisi menjalankan
// libc yang sama atas matriks fabrikasi dan hasilnya
// dibandingkan sebagai state; perilaku memcpy tidak
// diklaim. Yang tersisa sebagai badan keempat fungsi
// persis teramati: urutan dispatch SetClump (base ->
// SetFrameIds -> Create hanya bila hit null -> ForAll
// dengan GetClump() yang dibaca ULANG sesudah sink ->
// GetAnimHierarchyFromClump dengan argumen asli, hasil
// dibuang), alokasi+ctor+AllocateData(12,0,0,0,0,false)
// Create, invert ke working1 dari frame+0x20, loop 12
// node (offset titik awal, boneId ke IDGetIndex, indeks
// ke matriks bone, combine=1, centre/radius/surface
// 0x3E/piece uint8 ditulis, lighting+pad tidak disentuh),
// bounds Create tetap (sphere 1.5 di origin, box
// +/-0.5,+/-0.5,+/-1.2, level=0, hit ditulis terakhir),
// quirk Animate hit-null (Create lalu return TANPA
// animasi) vs World hit-null (Create lalu tetap
// animasi), Animate memakai working1/2+invert sedangkan
// World mentransformasi langsung dengan matriks bone
// (working tidak disentuh), centre bounds dari bone 3
// (sphere 1.5, box centre +/-1.2), return hit persis,
// dan radius/surface/piece sphere existing yang tidak
// ditulis ulang oleh kedua Animate. Perilaku di seberang
// sink (isi base SetClump/SetFrameIds, traversal atomik
// asli, pencarian hierarchy/skin, pool CColModel,
// alokasi AllocateData asli, matematika RwMatrix/RwV3d
// asli, isi CSphere/CBox::Set asli) bukan badan keempat
// fungsi ini dan tidak diklaim; D0 CPedModelInfo 72
// byte tidak ikut (dtor, di luar kantong non-D0).
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-107 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
// CFont render/print di luar wave102, deflate/trees,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/clouds/fluff, baintogl/
// basprigl, RQES2Texture/Shader, C3dMarkers sebagai
// klaim, im3dpipe sebagai klaim, CustomBuilding di luar
// wave100, RwRenderState sebagai klaim, OpenGLLights,
// RealTimeShadow/specialfx sebagai klaim (termasuk
// CRealTimeShadow SetShadowedObject/Update/Render +
// DrawBorderAroundTexture gate 8-byte),
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// CarPlate/Grass/BreakObject/CCollision/FileMgrInit di
// luar wave99, CAEAudioHardware sebagai klaim, p2core,
// MP3Bank, AEStream sebagai klaim, ColStore/IplStore,
// Shopping, CRope/CRopes, CAEPedSpeech, CPlayerInfo,
// Fire/Projectile/Coronas sebagai klaim, Main/Entity/
// Renderer/World sebagai klaim, PedModelInfo D0 di luar
// file ini + Roadsign/MobileMenu, nested Init/Fx Init,
// loader Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-107, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/
// CShadows render hidup, callback traversal Ped/Models
// lain, CHandObject D0 di luar wave101, CIdleCam/CCam
// sisa di luar wave103, ProcSurfaceInfo_c::AddObject/
// AddObjects spawn di luar wave104, CPed D0 di luar
// wave105, CShadowCamera di luar wave106,
// CRealTimeShadowManager di luar wave107).
// Kandidat berikutnya: CRealTimeShadow non-gate 3/1168
// (389/simbol; sink DrawOutlineBorder/ShadowRasterRender/
// SetFrustum/SetCenter + g_realTimeShadowMan harus
// terbukti per simbol) sebelum CCredits::RenderCredits
// 24804.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// matriks fabrikasi hanya memakai skala diagonal
// (+0x00/+0x04/+0x08) + translasi (+0x30..+0x38);
// RwMatrixInvert perekam menulis out skala=1/in dan
// translasi=-inTrans/inScale (frame null: in=0x20 tidak
// di-deref, out ditulis preset skala 2 translasi
// (1,2,3)); RwMatrixTransform perekam menulis
// m.skala*=t.skala dan m.trans=m.trans*t.skala+t.trans;
// RwV3dTransformPoints perekam menulis
// out=in*skala+translasi matriks yang diterima.
// Matematika asli di seberang sink tidak diklaim, yang
// dibandingkan adalah argumen persis + state hasil model
// ini. Base SetClump perekam menulis m_pRwObject=clump
// (store yang dibaca GetClump sesudahnya; skrip mutasi
// menulis clump lain), SetFrameIds perekam membaca isi
// array yang diterima dan pada skrip mutasi menimpa
// m_pHitColModel sebelum tes hit badan, Create sink
// perekam menulis hit preset (baru/existing/null/tetap),
// operator new perekam mengembalikan buffer CColModel
// fabrikasi (ukuran argumen dicatat), ctor perekam
// hanya mencatat (buffer pola seed utuh),
// AllocateData perekam menulis m_pColData + count +
// sphere-array fabrikasi (skrip mutasi: sphere-array
// alternatif), CSphere/CBox::Set perekam menulis
// centre/radius dan min/max ke this yang diterima,
// GetMatrixArray perekam mengembalikan array bone
// fabrikasi (skrip mutasi: array alternatif mulai
// panggilan tertentu), IDGetIndex perekam memetakan
// boneId preset (boneId%12 / peta aneh termasuk -1 dan
// 20 yang masih di dalam guard array / konstan -1 /
// urutan panggilan), RwV3dTransformPoints perekam pada
// skrip mutasi mengubah offset node berikutnya
// (dibaca badan pada iterasi sesudahnya), invert
// perekam pada skrip mutasi menukar pointer
// m_pWorkingMatrix1 sesudah menulis out lama dan/atau
// mengotori working2 (ditimpa memcpy badan). Perekam
// lain hanya mencatat argumen persis dan mengembalikan
// preset. Tidak ada clump/frame/hierarchy/skin/colmodel
// hidup: semua yang disentuh badan adalah log perekam +
// model/clump/frame/matriks/colmodel/sphere/array
// fabrikasi. Model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak lulus
// diam-diam. Cabang yang sengaja tidak dibandingkan:
// clump null pada Create (frame di-deref tanpa cek),
// operator new null dan AllocateData yang tidak memasang
// colData/sphere-array (deref unchecked sesudahnya),
// World hit-null dengan Create yang membiarkan hit null
// (deref m_pHitColModel unchecked; Animate jalur yang
// sama dibandingkan karena return awal), indeks bone di
// luar guard array fabrikasi, dan array node lebih
// pendek dari 12 (loop tetap 12).
//
// Klaim file ini: 4 simbol, 4 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.411 baris / 1.387 nama unik; sesudah
// file ini 1.407 baris / 1.383 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w108_pedmodel_setclump CPedModelInfo::SetClump
//                          0x45D514
//   w108_pedmodel_create   CPedModelInfo::
//                          CreateHitColModelSkinned
//                          0x45D578
//   w108_pedmodel_animate  CPedModelInfo::
//                          AnimatePedColModelSkinned
//                          0x45D8D0
//   w108_pedmodel_world    CPedModelInfo::
//                          AnimatePedColModelSkinnedWorld
//                          0x45DAD8
//
// Cakupan cabang:
// - SetClump: hit existing (tanpa Create) vs hit null
//   (Create argumen asli), clump null, base mutasi
//   rwObject=clump lain (ForAll membaca ulang, Create +
//   GetAnimHierarchy tetap argumen asli), SetFrameIds
//   mutasi hit null->existing dan existing->null, isi
//   m_pPedIds kustom + terminator awal, ForAll return
//   null/clump lain, GetAnimHierarchy return null.
// - Create: node asli + frame matrix berskala, node
//   kustom (bone/piece uint8/offset/radius) + hierarchy
//   null + frame null + peta indeks -1/20 + array bone
//   alternatif + return sink null, hit existing ditimpa
//   + Create dua kali dengan node/frame berubah,
//   AllocateData sphere-array alternatif + invert tukar
//   working1/kotori working2, bounds/level tetap.
// - Animate: hit existing (centre saja ditulis, radius/
//   surface/piece/lighting utuh, bounds bone 3), hit
//   null Create-lalu-return-tanpa-animasi, hit null +
//   Create membiarkan null return null, node kustom +
//   hierarchy/frame null + indeks aneh + array alternatif
//   pada panggilan centre, mutasi node berikutnya.
// - World: hit existing tanpa invert/working disentuh,
//   hit null Create-lalu-tetap-animasi, node kustom +
//   hierarchy/clump null + indeks aneh, mutasi node
//   berikutnya, bounds bone 3.
//
// Kalau slot GOT sink/global wajib case mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di luar
// kandidat, termasuk akses langsung m_pPedIds/
// m_pColNodeInfos satu TU dan panggilan internal
// CreateHitColModelSkinned), setup case itu gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed. Satu-satunya kelonggaran
// nama: ctor CColModel boleh slot C1 atau C2 (alias
// ledger yang sama), salah satu wajib ada.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO dan
// nama slot rev-nya belum terverifikasi tanpa run.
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

namespace wave108 {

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
std::string vec3(float x, float y, float z) {
    return "(" + fnum(x) + "," + fnum(y) + "," + fnum(z) + ")";
}
std::string hex8(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
    return buf;
}
std::string hexRange(const unsigned char* p, size_t off, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) s += hex8(p[off + i]);
    return s;
}

// Layout TERAMATI PedWeaponTimeModelInfo.h +
// ClumpModelInfo.h + ColModel.h + ColPrimitives.h:
// CPedModelInfo 0x78 (m_pRwObject +0x40, m_animFileIndex
// +0x48, m_pHitColModel +0x60); clump->frame +0x08, frame
// matrix +0x20; CColModel 0x38 (box +0, sphereBound
// +0x18, m_level +0x28, m_pColData +0x30); CCollisionData
// 0x58 (count +0..+7, m_pSphereArray +0x08); CColSphere
// 0x14 (centre +0, radius +0x0C, surface +0x10, piece
// +0x11, lighting +0x12); RwObjectNameIdAssocation 0x10;
// colModelNodeInfo 0x20; matriks fabrikasi 0x40 dengan
// skala diagonal +0/+4/+8 dan translasi +0x30..+0x38.
struct Fixture {
    alignas(16) unsigned char model[0x78];
    alignas(16) unsigned char clumps[3][0x20];
    alignas(16) unsigned char frames[3][0x80];
    alignas(16) unsigned char hierarchy[0x40];
    alignas(16) unsigned char hierarchy2[0x40];
    alignas(16) unsigned char matrices[24][0x40];
    alignas(16) unsigned char altMatrices[24][0x40];
    alignas(16) unsigned char working1[0x40];
    alignas(16) unsigned char working2[0x40];
    alignas(16) unsigned char altWorking1[0x40];
    void* working1Ptr;
    void* working2Ptr;
    alignas(16) unsigned char colModelNew[0x38];
    alignas(16) unsigned char colModelExisting[0x38];
    alignas(16) unsigned char colDataNew[0x58];
    alignas(16) unsigned char colDataExisting[0x58];
    alignas(16) unsigned char spheresNew[16][0x14];
    alignas(16) unsigned char spheresExisting[16][0x14];
    alignas(16) unsigned char pedIds[14][0x10];
    alignas(16) unsigned char colNodes[12][0x20];
    char names[14][32];
};
Fixture g_fix[2];
int g_side = 0;
void* g_cb[2] = {nullptr, nullptr};
void* g_renderPed[2] = {nullptr, nullptr};

struct Counts {
    int base = 0, frameIds = 0, createSink = 0, forAll = 0;
    int getAnim = 0, getSkin = 0, opNew = 0, ctor = 0;
    int alloc = 0, invert = 0, getMat = 0, idIdx = 0;
    int matTrans = 0, points = 0, sphereSet = 0, boxSet = 0;
};
Counts g_cnt;
int g_hierMode = 0; // 0 hierarchy, 1 null, 2 hierarchy2
int g_idMode = 0;   // 0 bone%12, 1 aneh, 2 bone%20, 3 -1, 4 urut
int g_matrixSwitchAt = 0; // 0 tidak; >=1 panggilan ke-N alt
bool g_invertRetNull = false;
bool g_invertSwapWorking = false;
bool g_invertDirtyWorking2 = false;
bool g_allocAltSpheres = false;
int g_createMode = 0; // 0 hit=new, 1 existing, 2 tetap, 3 null
bool g_baseMutateRw = false;
int g_frameIdsMutateHit = -1; // -1 tidak, 0 null, 1 existing, 2 new
int g_forAllRetMode = 0;      // 0 arg, 1 null, 2 clump2
bool g_getAnimRetNull = false;
bool g_matTransRetNull = false;
bool g_pointsRetNull = false;
int g_pointsMutateNodeAt = 0; // panggilan points ke-N ubah node N

void* boneBase(int side) { return g_fix[side].matrices[2]; }
void* altBoneBase(int side) { return g_fix[side].altMatrices[2]; }

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>((uintptr_t)0x5EED))
        return "sentinel";
    if (p == reinterpret_cast<const void*>((uintptr_t)0x20))
        return "frameMatNull";
    if (p == g_cb[g_side]) return "setAtomicRendererCB";
    if (p == g_renderPed[g_side]) return "renderPedCB";
    Fixture& F = g_fix[g_side];
    if (p == F.model) return "model";
    if (p == F.hierarchy) return "hierarchy";
    if (p == F.hierarchy2) return "hierarchy2";
    if (p == F.working1) return "working1";
    if (p == F.working2) return "working2";
    if (p == F.altWorking1) return "altWorking1";
    if (p == F.colModelNew) return "colModelNew";
    if (p == F.colModelNew + 0x18) return "colModelNew+sphereBound";
    if (p == F.colModelExisting) return "colModelExisting";
    if (p == F.colModelExisting + 0x18)
        return "colModelExisting+sphereBound";
    if (p == F.colDataNew) return "colDataNew";
    if (p == F.colDataExisting) return "colDataExisting";
    if (p == F.pedIds) return "pedIds";
    if (p == F.colNodes) return "colNodes";
    if (p == boneBase(g_side)) return "boneMats";
    if (p == altBoneBase(g_side)) return "altBoneMats";
    for (int i = 0; i < 3; ++i) {
        if (p == F.clumps[i]) return "clump" + num(i);
        if (p == F.frames[i]) return "frame" + num(i);
        if (p == F.frames[i] + 0x20) return "frameMat" + num(i);
    }
    const unsigned char* q = static_cast<const unsigned char*>(p);
    auto inArr = [&](const unsigned char* base, size_t stride,
                     int count, const char* label) -> std::string {
        if (q >= base && q < base + stride * (size_t)count &&
            (size_t)(q - base) % stride == 0)
            return std::string(label) + "[" +
                   num((long long)((q - base) / stride)) + "]";
        return "";
    };
    std::string s;
    if (!(s = inArr(F.spheresNew[0], 0x14, 16, "sphereNew")).empty())
        return s;
    if (!(s = inArr(F.spheresExisting[0], 0x14, 16,
                    "sphereExisting"))
             .empty())
        return s;
    if (q >= F.matrices[0] && q < F.matrices[0] + 24 * 0x40 &&
        (size_t)(q - F.matrices[0]) % 0x40 == 0)
        return "boneMat[" +
               num((long long)((q - F.matrices[0]) / 0x40) - 2) + "]";
    if (q >= F.altMatrices[0] &&
        q < F.altMatrices[0] + 24 * 0x40 &&
        (size_t)(q - F.altMatrices[0]) % 0x40 == 0)
        return "altBoneMat[" +
               num((long long)((q - F.altMatrices[0]) / 0x40) - 2) +
               "]";
    return "other";
}
bool readableMat(const void* p) {
    std::string t = tagPtr(p);
    return t != "other" && t != "null" && t != "sentinel" &&
           t != "frameMatNull";
}
std::string matStr(const void* p) {
    if (!readableMat(p)) return tagPtr(p);
    return tagPtr(p) + " scale=" +
           vec3(rd<float>(p, 0), rd<float>(p, 4), rd<float>(p, 8)) +
           " trans=" +
           vec3(rd<float>(p, 0x30), rd<float>(p, 0x34),
                rd<float>(p, 0x38));
}
void seedMat(unsigned char* m, float sx, float sy, float sz,
             float tx, float ty, float tz) {
    wr<float>(m, 0, sx);
    wr<float>(m, 4, sy);
    wr<float>(m, 8, sz);
    wr<float>(m, 0x30, tx);
    wr<float>(m, 0x34, ty);
    wr<float>(m, 0x38, tz);
}
void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
void rec_baseSetClump(void* self, void* clump) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.base;
    out("CClumpModelInfo::SetClump[sink](" + tagPtr(self) + "," +
        tagPtr(clump) + ",rwBefore=" +
        tagPtr(rd<void*>(F.model, 0x40)) +
        ",hitBefore=" + tagPtr(rd<void*>(F.model, 0x60)) + ")");
    wr<void*>(F.model, 0x40,
              g_baseMutateRw ? (void*)F.clumps[2] : clump);
}
void rec_setFrameIds(void* self, void* data) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.frameIds;
    std::string entries;
    if (data == (void*)F.pedIds) {
        for (int i = 0; i < 14; ++i) {
            char* name = rd<char*>(F.pedIds[i], 0);
            if (!name) {
                entries += ",term";
                break;
            }
            if (i) entries += ",";
            entries += std::string(name) + ":" +
                       num(rd<int32_t>(F.pedIds[i], 8)) + ":" +
                       num(rd<uint32_t>(F.pedIds[i], 0xC));
        }
    }
    out("CClumpModelInfo::SetFrameIds[sink](" + tagPtr(self) + "," +
        tagPtr(data) + ",[" + entries + "])");
    if (g_frameIdsMutateHit >= 0) {
        void* hit = g_frameIdsMutateHit == 0
                        ? nullptr
                        : g_frameIdsMutateHit == 1
                              ? (void*)F.colModelExisting
                              : (void*)F.colModelNew;
        wr<void*>(F.model, 0x60, hit);
    }
}
void rec_createSink(void* self, void* clump) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.createSink;
    if (g_createMode == 0)
        wr<void*>(F.model, 0x60, (void*)F.colModelNew);
    else if (g_createMode == 1)
        wr<void*>(F.model, 0x60, (void*)F.colModelExisting);
    else if (g_createMode == 3)
        wr<void*>(F.model, 0x60, nullptr);
    out("CPedModelInfo::CreateHitColModelSkinned[sink](" +
        tagPtr(self) + "," + tagPtr(clump) +
        ")->hit=" + tagPtr(rd<void*>(F.model, 0x60)));
}
void* rec_forAllAtomics(void* clump, void* cb, void* data) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.forAll;
    void* ret = g_forAllRetMode == 1
                    ? nullptr
                    : g_forAllRetMode == 2 ? (void*)F.clumps[2]
                                           : clump;
    out("RpClumpForAllAtomics[sink](" + tagPtr(clump) + ",cb=" +
        tagPtr(cb) + ",data=" + tagPtr(data) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_getAnimFromClump(void* clump) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.getAnim;
    void* ret = g_getAnimRetNull ? nullptr : (void*)F.hierarchy;
    out("GetAnimHierarchyFromClump[sink](" + tagPtr(clump) + ")->" +
        tagPtr(ret));
    return ret;
}
void* rec_getSkin(void* clump) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.getSkin;
    void* ret = g_hierMode == 1   ? nullptr
                : g_hierMode == 2 ? (void*)F.hierarchy2
                                  : (void*)F.hierarchy;
    out("GetAnimHierarchyFromSkinClump[sink](" + tagPtr(clump) +
        ")->" + tagPtr(ret));
    return ret;
}
void* rec_opNew(size_t size) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.opNew;
    out("CColModel::operator new[sink](size=" +
        num((long long)size) + ")->colModelNew");
    return F.colModelNew;
}
void rec_ctor(void* self) {
    ++g_cnt.ctor;
    out("CColModel::CColModel[sink](" + tagPtr(self) + ")");
}
void rec_allocate(void* self, int nSpheres, int nBoxes,
                  int nLinesDisks, int nTriVerts, int nTriangles,
                  bool useDisks) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.alloc;
    unsigned char* spheres =
        g_allocAltSpheres ? F.spheresExisting[0] : F.spheresNew[0];
    wr<int16_t>(F.colDataNew, 0, (int16_t)nSpheres);
    wr<int16_t>(F.colDataNew, 2, (int16_t)nBoxes);
    wr<int16_t>(F.colDataNew, 4, (int16_t)nTriangles);
    F.colDataNew[6] = (unsigned char)(int8_t)nLinesDisks;
    F.colDataNew[7] = useDisks ? 1 : 0;
    wr<void*>(F.colDataNew, 8, (void*)spheres);
    wr<void*>(self, 0x30, (void*)F.colDataNew);
    out("CColModel::AllocateData[sink](" + tagPtr(self) + "," +
        num(nSpheres) + "," + num(nBoxes) + "," + num(nLinesDisks) +
        "," + num(nTriVerts) + "," + num(nTriangles) + "," +
        (useDisks ? "true" : "false") +
        ")->colData=colDataNew,spheres=" +
        (g_allocAltSpheres ? "spheresExisting" : "spheresNew"));
}
void* rec_invert(void* dst, const void* src) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.invert;
    std::string inStr = matStr(src);
    if (readableMat(src)) {
        float sx = rd<float>(src, 0), sy = rd<float>(src, 4),
              sz = rd<float>(src, 8);
        seedMat(static_cast<unsigned char*>(dst), 1.0f / sx,
                1.0f / sy, 1.0f / sz, -rd<float>(src, 0x30) / sx,
                -rd<float>(src, 0x34) / sy,
                -rd<float>(src, 0x38) / sz);
    } else {
        seedMat(static_cast<unsigned char*>(dst), 2.0f, 2.0f, 2.0f,
                1.0f, 2.0f, 3.0f);
    }
    void* ret = g_invertRetNull ? nullptr : dst;
    out("RwMatrixInvert[sink](out=" + tagPtr(dst) + ",in=" + inStr +
        ")->" + tagPtr(ret));
    if (g_invertDirtyWorking2)
        seedMat(F.working2, 99.0f, 99.0f, 99.0f, 99.0f, 99.0f,
                99.0f);
    if (g_invertSwapWorking) F.working1Ptr = F.altWorking1;
    return ret;
}
void* rec_getMatrixArray(void* hierarchy) {
    ++g_cnt.getMat;
    bool alt = g_matrixSwitchAt > 0 && g_cnt.getMat >= g_matrixSwitchAt;
    void* ret = alt ? altBoneBase(g_side) : boneBase(g_side);
    out("RpHAnimHierarchyGetMatrixArray[sink](" + tagPtr(hierarchy) +
        ")->" + tagPtr(ret));
    return ret;
}
int rec_idGetIndex(void* hierarchy, int boneId) {
    ++g_cnt.idIdx;
    int idx;
    if (g_idMode == 1)
        idx = boneId == 5    ? -1
              : boneId == 32 ? 20
              : boneId == 3  ? 7
                             : boneId % 12;
    else if (g_idMode == 2)
        idx = boneId % 20;
    else if (g_idMode == 3)
        idx = -1;
    else if (g_idMode == 4)
        idx = g_cnt.idIdx - 1;
    else
        idx = boneId % 12;
    out("RpHAnimIDGetIndex[sink](" + tagPtr(hierarchy) +
        ",bone=" + num(boneId) + ")->" + num(idx));
    return idx;
}
void* rec_matrixTransform(void* m, const void* t, int combine) {
    ++g_cnt.matTrans;
    std::string tStr = matStr(t);
    float msx = rd<float>(m, 0), msy = rd<float>(m, 4),
          msz = rd<float>(m, 8);
    float tsx = rd<float>(t, 0), tsy = rd<float>(t, 4),
          tsz = rd<float>(t, 8);
    seedMat(static_cast<unsigned char*>(m), msx * tsx, msy * tsy,
            msz * tsz,
            rd<float>(m, 0x30) * tsx + rd<float>(t, 0x30),
            rd<float>(m, 0x34) * tsy + rd<float>(t, 0x34),
            rd<float>(m, 0x38) * tsz + rd<float>(t, 0x38));
    void* ret = g_matTransRetNull ? nullptr : m;
    out("RwMatrixTransform[sink](" + tagPtr(m) + "," + tStr +
        ",combine=" + num(combine) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_transformPoints(void* dst, const void* src, int count,
                          const void* mat) {
    Fixture& F = g_fix[g_side];
    ++g_cnt.points;
    float ix = rd<float>(src, 0), iy = rd<float>(src, 4),
          iz = rd<float>(src, 8);
    float ox = ix * rd<float>(mat, 0) + rd<float>(mat, 0x30);
    float oy = iy * rd<float>(mat, 4) + rd<float>(mat, 0x34);
    float oz = iz * rd<float>(mat, 8) + rd<float>(mat, 0x38);
    wr<float>(dst, 0, ox);
    wr<float>(dst, 4, oy);
    wr<float>(dst, 8, oz);
    void* ret = g_pointsRetNull ? nullptr : dst;
    out("RwV3dTransformPoints[sink](point,point,count=" +
        num(count) + ",mat=" + matStr(mat) +
        ",in=" + vec3(ix, iy, iz) + ")->out=" + vec3(ox, oy, oz) +
        ",ret=" + (ret ? "point" : "null"));
    if (g_pointsMutateNodeAt == g_cnt.points &&
        g_cnt.points >= 1 && g_cnt.points <= 11) {
        int nodeIdx = g_cnt.points; // node berikutnya
        wr<float>(F.colNodes[nodeIdx], 0x10,
                  rd<float>(F.colNodes[nodeIdx], 0x10) + 10.0f);
    }
    return ret;
}
void rec_sphereSet(void* self, float radius, const float* centre) {
    ++g_cnt.sphereSet;
    wr<float>(self, 0, centre[0]);
    wr<float>(self, 4, centre[1]);
    wr<float>(self, 8, centre[2]);
    wr<float>(self, 0xC, radius);
    out("CSphere::Set[sink](" + tagPtr(self) +
        ",radius=" + fnum(radius) +
        ",centre=" + vec3(centre[0], centre[1], centre[2]) + ")");
}
void rec_boxSet(void* self, const float* mn, const float* mx) {
    ++g_cnt.boxSet;
    for (int i = 0; i < 3; ++i) {
        wr<float>(self, (size_t)i * 4, mn[i]);
        wr<float>(self, 0xC + (size_t)i * 4, mx[i]);
    }
    out("CBox::Set[sink](" + tagPtr(self) +
        ",min=" + vec3(mn[0], mn[1], mn[2]) +
        ",max=" + vec3(mx[0], mx[1], mx[2]) + ")");
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (size_t i = 0; i < sizeof F.model; ++i)
        F.model[i] = (unsigned char)(0x11 + i);
    wr<void*>(F.model, 0x40, nullptr);
    wr<uint64_t>(F.model, 0x48, 0xAABBCCDDEEFF0011ull);
    wr<void*>(F.model, 0x60, nullptr);
    const float frameScale[3][3] = {{2, 4, 0.5f}, {1, 1, 1},
                                    {-2, 0.25f, 8}};
    const float frameTrans[3][3] = {{10, 20, 30}, {1, 2, 3},
                                    {-4, 5, -6}};
    for (int i = 0; i < 3; ++i) {
        for (size_t k = 0; k < sizeof F.clumps[i]; ++k)
            F.clumps[i][k] = (unsigned char)(0x30 + i);
        wr<void*>(F.clumps[i], 8, (void*)F.frames[i]);
        for (size_t k = 0; k < sizeof F.frames[i]; ++k)
            F.frames[i][k] = (unsigned char)(0x40 + i);
        seedMat(F.frames[i] + 0x20, frameScale[i][0],
                frameScale[i][1], frameScale[i][2], frameTrans[i][0],
                frameTrans[i][1], frameTrans[i][2]);
    }
    for (int k = 0; k < 24; ++k) {
        int idx = k - 2;
        for (size_t j = 0; j < 0x40; ++j) {
            F.matrices[k][j] = 0x51;
            F.altMatrices[k][j] = 0x52;
        }
        seedMat(F.matrices[k], 1, 1, 1, (float)idx, 0, 0);
        seedMat(F.altMatrices[k], 2, 0.5f, -1, 100.0f + (float)idx,
                10, -10);
    }
    seedMat(F.working1, 9, 9, 9, 90, 91, 92);
    seedMat(F.working2, 8, 8, 8, 80, 81, 82);
    seedMat(F.altWorking1, 0.25f, 2, 4, 7, 8, 9);
    F.working1Ptr = F.working1;
    F.working2Ptr = F.working2;
    for (size_t i = 0; i < sizeof F.colModelNew; ++i)
        F.colModelNew[i] = 0xC1;
    F.colModelNew[0x28] = 0xEE;
    wr<void*>(F.colModelNew, 0x30,
              reinterpret_cast<void*>((uintptr_t)0x5EED));
    for (size_t i = 0; i < sizeof F.colModelExisting; ++i)
        F.colModelExisting[i] = 0xE1;
    wr<float>(F.colModelExisting, 0, -9);
    wr<float>(F.colModelExisting, 4, -8);
    wr<float>(F.colModelExisting, 8, -7);
    wr<float>(F.colModelExisting, 0xC, 9);
    wr<float>(F.colModelExisting, 0x10, 8);
    wr<float>(F.colModelExisting, 0x14, 7);
    wr<float>(F.colModelExisting, 0x18, 6);
    wr<float>(F.colModelExisting, 0x1C, 5);
    wr<float>(F.colModelExisting, 0x20, 4);
    wr<float>(F.colModelExisting, 0x24, 3.25f);
    F.colModelExisting[0x28] = 0x77;
    wr<void*>(F.colModelExisting, 0x30, (void*)F.colDataExisting);
    for (size_t i = 0; i < sizeof F.colDataNew; ++i)
        F.colDataNew[i] = 0xD1;
    wr<void*>(F.colDataNew, 8,
              reinterpret_cast<void*>((uintptr_t)0x5EED));
    for (size_t i = 0; i < sizeof F.colDataExisting; ++i)
        F.colDataExisting[i] = 0xD2;
    wr<int16_t>(F.colDataExisting, 0, 12);
    wr<int16_t>(F.colDataExisting, 2, 0);
    wr<int16_t>(F.colDataExisting, 4, 0);
    F.colDataExisting[6] = 0;
    F.colDataExisting[7] = 0;
    wr<void*>(F.colDataExisting, 8, (void*)F.spheresExisting[0]);
    for (int i = 0; i < 16; ++i) {
        wr<float>(F.spheresNew[i], 0, 100.0f + (float)i);
        wr<float>(F.spheresNew[i], 4, 200.0f + (float)i);
        wr<float>(F.spheresNew[i], 8, 300.0f + (float)i);
        wr<float>(F.spheresNew[i], 0xC, 50.0f + (float)i);
        F.spheresNew[i][0x10] = 0xAA;
        F.spheresNew[i][0x11] = 0xBB;
        F.spheresNew[i][0x12] = 0xCC;
        F.spheresNew[i][0x13] = 0xDD;
        wr<float>(F.spheresExisting[i], 0, -100.0f - (float)i);
        wr<float>(F.spheresExisting[i], 4, -200.0f - (float)i);
        wr<float>(F.spheresExisting[i], 8, -300.0f - (float)i);
        wr<float>(F.spheresExisting[i], 0xC, 60.0f + (float)i);
        F.spheresExisting[i][0x10] = 0x11;
        F.spheresExisting[i][0x11] = 0x22;
        F.spheresExisting[i][0x12] = 0x33;
        F.spheresExisting[i][0x13] = 0x44;
    }
    const char* pedNames[12] = {"Smid",     "Shead",   "Supperarml",
                                "Supperarmr", "SLhand", "SRhand",
                                "Supperlegl", "Supperlegr", "Sfootl",
                                "Sfootr",   "Slowerlegl",
                                "Slowerlegr"};
    const int pedHier[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 11};
    for (int i = 0; i < 14; ++i) {
        if (i < 12) {
            std::snprintf(F.names[i], sizeof F.names[i], "%s",
                          pedNames[i]);
            wr<char*>(F.pedIds[i], 0, F.names[i]);
            wr<int32_t>(F.pedIds[i], 8, pedHier[i]);
            wr<uint32_t>(F.pedIds[i], 0xC, 0);
        } else {
            wr<char*>(F.pedIds[i], 0, nullptr);
            wr<int32_t>(F.pedIds[i], 8, 0);
            wr<uint32_t>(F.pedIds[i], 0xC, 0);
        }
    }
    const uint32_t bone[12] = {5, 3, 3, 2, 32, 22,
                               33, 23, 42, 52, 43, 53};
    const int32_t piece[12] = {9, 3, 3, 4, 5, 6, 5, 6, 7, 8, 7, 8};
    const float off[12][3] = {
        {0.05f, 0, 0},     {0.2f, 0, 0},    {0, 0, 0},
        {-0.1f, 0, 0},     {0.06f, 0, 0},   {0.06f, 0, 0},
        {0.05f, 0, 0},     {0.05f, 0, 0},   {-0.1f, 0, 0},
        {-0.1f, 0, 0},     {-0.18f, 0, 0},  {-0.18f, 0, 0}};
    const float radius[12] = {0.15f, 0.2f, 0.2f, 0.2f, 0.14f, 0.14f,
                              0.14f, 0.14f, 0.18f, 0.18f, 0.16f,
                              0.16f};
    for (int i = 0; i < 12; ++i) {
        wr<char*>(F.colNodes[i], 0, nullptr);
        wr<uint32_t>(F.colNodes[i], 8, bone[i]);
        wr<int32_t>(F.colNodes[i], 0xC, piece[i]);
        wr<float>(F.colNodes[i], 0x10, off[i][0]);
        wr<float>(F.colNodes[i], 0x14, off[i][1]);
        wr<float>(F.colNodes[i], 0x18, off[i][2]);
        wr<float>(F.colNodes[i], 0x1C, radius[i]);
    }
    g_cnt = Counts{};
    g_hierMode = 0;
    g_idMode = 0;
    g_matrixSwitchAt = 0;
    g_invertRetNull = false;
    g_invertSwapWorking = false;
    g_invertDirtyWorking2 = false;
    g_allocAltSpheres = false;
    g_createMode = 0;
    g_baseMutateRw = false;
    g_frameIdsMutateHit = -1;
    g_forAllRetMode = 0;
    g_getAnimRetNull = false;
    g_matTransRetNull = false;
    g_pointsRetNull = false;
    g_pointsMutateNodeAt = 0;
}
void setHit(int side, int which) { // 0 null, 1 existing, 2 new
    Fixture& F = g_fix[side];
    void* hit = which == 1   ? (void*)F.colModelExisting
                : which == 2 ? (void*)F.colModelNew
                             : nullptr;
    wr<void*>(F.model, 0x60, hit);
}
void setCustomNodes(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 12; ++i) {
        wr<uint32_t>(F.colNodes[i], 8, (uint32_t)(100 + i));
        wr<int32_t>(F.colNodes[i], 0xC, 200 + i);
        wr<float>(F.colNodes[i], 0x10, (float)i);
        wr<float>(F.colNodes[i], 0x14, (float)(2 * i));
        wr<float>(F.colNodes[i], 0x18, (float)(-i));
        wr<float>(F.colNodes[i], 0x1C, 1.0f + 0.5f * (float)i);
    }
}
void dumpModel() {
    Fixture& F = g_fix[g_side];
    out("model rw=" + tagPtr(rd<void*>(F.model, 0x40)) +
        " hit=" + tagPtr(rd<void*>(F.model, 0x60)) +
        " f48=" + num((long long)rd<uint64_t>(F.model, 0x48)) +
        " mid=" + hexRange(F.model, 0x50, 0x10) +
        " tail=" + hexRange(F.model, 0x68, 0x10));
}
void dumpColModel(const unsigned char* cm, const char* label) {
    out(std::string(label) + " box=" +
        vec3(rd<float>(cm, 0), rd<float>(cm, 4), rd<float>(cm, 8)) +
        "-" +
        vec3(rd<float>(cm, 0xC), rd<float>(cm, 0x10),
             rd<float>(cm, 0x14)) +
        " sphere=" +
        vec3(rd<float>(cm, 0x18), rd<float>(cm, 0x1C),
             rd<float>(cm, 0x20)) +
        " r=" + fnum(rd<float>(cm, 0x24)) +
        " level=" + num(cm[0x28]) +
        " flags=" + hexRange(cm, 0x29, 7) +
        " colData=" + tagPtr(rd<void*>(cm, 0x30)));
}
void dumpSpheres(const unsigned char (*spheres)[0x14],
                 const char* label) {
    for (int base = 0; base < 12; base += 4) {
        std::string s = std::string(label) + num(base) + "-" +
                        num(base + 3) + ":";
        for (int i = base; i < base + 4; ++i) {
            s += " [" + num(i) + "]=" +
                 vec3(rd<float>(spheres[i], 0),
                      rd<float>(spheres[i], 4),
                      rd<float>(spheres[i], 8)) +
                 " r=" + fnum(rd<float>(spheres[i], 0xC)) +
                 " surf=" + num(spheres[i][0x10]) +
                 " piece=" + num(spheres[i][0x11]) +
                 " light=" + num(spheres[i][0x12]) +
                 " pad=" + num(spheres[i][0x13]);
        }
        out(s);
    }
}
void dumpWorking() {
    Fixture& F = g_fix[g_side];
    out("working ptr1=" + tagPtr(F.working1Ptr) +
        " ptr2=" + tagPtr(F.working2Ptr) + " w1=" +
        matStr(F.working1) + " w2=" + matStr(F.working2) +
        " altW1=" + matStr(F.altWorking1));
}
void dumpColData() {
    Fixture& F = g_fix[g_side];
    out("colDataNew counts=" + num(rd<int16_t>(F.colDataNew, 0)) +
        "," + num(rd<int16_t>(F.colDataNew, 2)) + "," +
        num(rd<int16_t>(F.colDataNew, 4)) + "," +
        num((int)(int8_t)F.colDataNew[6]) + "," +
        num(F.colDataNew[7]) +
        " spheres=" + tagPtr(rd<void*>(F.colDataNew, 8)) +
        " rest=" + hexRange(F.colDataNew, 0x10, 0x10));
}
void dumpCounts() {
    out("counts base=" + num(g_cnt.base) +
        " frameIds=" + num(g_cnt.frameIds) +
        " createSink=" + num(g_cnt.createSink) +
        " forAll=" + num(g_cnt.forAll) +
        " getAnim=" + num(g_cnt.getAnim) +
        " getSkin=" + num(g_cnt.getSkin) +
        " new=" + num(g_cnt.opNew) + " ctor=" + num(g_cnt.ctor) +
        " alloc=" + num(g_cnt.alloc) +
        " invert=" + num(g_cnt.invert) +
        " getMat=" + num(g_cnt.getMat) +
        " idIdx=" + num(g_cnt.idIdx) +
        " matTrans=" + num(g_cnt.matTrans) +
        " points=" + num(g_cnt.points) +
        " sphereSet=" + num(g_cnt.sphereSet) +
        " boxSet=" + num(g_cnt.boxSet));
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

constexpr uint32_t kM_setClump = 1u << 0;
constexpr uint32_t kM_create = 1u << 1;
constexpr uint32_t kM_animate = 1u << 2;
constexpr uint32_t kM_world = 1u << 3;
constexpr uint32_t kM_skin = kM_create | kM_animate | kM_world;

struct Sink {
    const char* name;
    const char* altName; // nullptr, atau alias C1/C2
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN15CClumpModelInfo8SetClumpEP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_baseSetClump), kM_setClump},
    {"_ZN15CClumpModelInfo11SetFrameIdsEP24RwObjectNameIdAssocation",
     nullptr, reinterpret_cast<void*>(&rec_setFrameIds),
     kM_setClump},
    {"_ZN13CPedModelInfo24CreateHitColModelSkinnedEP7RpClump",
     nullptr, reinterpret_cast<void*>(&rec_createSink),
     kM_setClump | kM_animate | kM_world},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     nullptr, reinterpret_cast<void*>(&rec_forAllAtomics),
     kM_setClump},
    {"_Z25GetAnimHierarchyFromClumpP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_getAnimFromClump), kM_setClump},
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", nullptr,
     reinterpret_cast<void*>(&rec_getSkin), kM_skin},
    {"_ZN9CColModelnwEm", nullptr,
     reinterpret_cast<void*>(&rec_opNew), kM_create},
    {"_ZN9CColModelC2Ev", "_ZN9CColModelC1Ev",
     reinterpret_cast<void*>(&rec_ctor), kM_create},
    {"_ZN9CColModel12AllocateDataEiiiiib", nullptr,
     reinterpret_cast<void*>(&rec_allocate), kM_create},
    {"_Z14RwMatrixInvertP11RwMatrixTagPKS_", nullptr,
     reinterpret_cast<void*>(&rec_invert),
     kM_create | kM_animate},
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
     nullptr, reinterpret_cast<void*>(&rec_getMatrixArray),
     kM_skin},
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", nullptr,
     reinterpret_cast<void*>(&rec_idGetIndex), kM_skin},
    {"_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType",
     nullptr, reinterpret_cast<void*>(&rec_matrixTransform),
     kM_create | kM_animate},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
     nullptr, reinterpret_cast<void*>(&rec_transformPoints),
     kM_skin},
    {"_ZN7CSphere3SetEfRK7CVector", nullptr,
     reinterpret_cast<void*>(&rec_sphereSet), kM_skin},
    {"_ZN4CBox3SetERK7CVectorS2_", nullptr,
     reinterpret_cast<void*>(&rec_boxSet), kM_skin},
};

struct Fns {
    void* fn[4][2];
};
const char* const kClaimNames[4] = {
    "_ZN13CPedModelInfo8SetClumpEP7RpClump",
    "_ZN13CPedModelInfo24CreateHitColModelSkinnedEP7RpClump",
    "_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump",
    "_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 4; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    g_cb[0] = c.origFn(
        "_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv");
    g_cb[1] = c.revFn(
        "_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv");
    g_renderPed[0] =
        c.origFn("_ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic");
    g_renderPed[1] =
        c.revFn("_ZN18CVisibilityPlugins11RenderPedCBEP8RpAtomic");
    if ((want & kM_setClump) &&
        (!g_cb[0] || !g_cb[1] || !g_renderPed[0] ||
         !g_renderPed[1])) {
        c.check(false, "w108 resolve callback SetClump");
        return false;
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
        if (!name) return;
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
            patchName(side, sink.altName, sink.fn, found);
            c.check(found,
                    (std::string("w108 slot GOT ") +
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
            {"_ZN13CPedModelInfo9m_pPedIdsE", (void*)F.pedIds,
             kM_setClump},
            {"_ZN13CPedModelInfo15m_pColNodeInfosE",
             (void*)F.colNodes, kM_skin},
            {"_ZN5CGame17m_pWorkingMatrix1E",
             (void*)&F.working1Ptr, kM_create | kM_animate},
            {"_ZN5CGame17m_pWorkingMatrix2E",
             (void*)&F.working2Ptr, kM_create | kM_animate},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w108 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w108 GOT patch sink+global CPedModelInfo");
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

} // namespace wave108

// ------------------------------------------------------------- cases
DT_TEST(wave108, w108_pedmodel_setclump,
        "_ZN13CPedModelInfo8SetClumpEP7RpClump") {
    using namespace wave108;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_setClump)) return;
    using Fn = void (*)(void*, void*);
    auto call = [&](int side, int clumpIdx) {
        void* clump = clumpIdx < 0
                          ? nullptr
                          : (void*)g_fix[side].clumps[clumpIdx];
        reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].model,
                                            clump);
        dumpModel();
        dumpCounts();
    };
    script(c,
           {"CClumpModelInfo::SetClump[sink](model,clump0,"
            "rwBefore=null,hitBefore=colModelExisting)",
            "CClumpModelInfo::SetFrameIds[sink](model,pedIds,"
            "[Smid:1:0,Shead:2:0,Supperarml:3:0,Supperarmr:4:0,"
            "SLhand:5:0,SRhand:6:0,Supperlegl:7:0,"
            "Supperlegr:8:0,Sfootl:9:0,Sfootr:10:0,"
            "Slowerlegl:12:0,Slowerlegr:11:0,term])",
            "RpClumpForAllAtomics[sink](clump0,"
            "cb=setAtomicRendererCB,data=renderPedCB)->clump0",
            "GetAnimHierarchyFromClump[sink](clump0)->hierarchy",
            "model rw=clump0 hit=colModelExisting",
            "counts base=1 frameIds=1 createSink=0 forAll=1 "
            "getAnim=1"},
           {"CreateHitColModelSkinned[sink]"},
           "w108 setclump hit existing tanpa create",
           [&](int side) {
               setHit(side, 1);
               call(side, 0);
           });
    script(c,
           {"CPedModelInfo::CreateHitColModelSkinned[sink]"
            "(model,clump1)->hit=colModelNew",
            "RpClumpForAllAtomics[sink](clump1,",
            "model rw=clump1 hit=colModelNew",
            "counts base=1 frameIds=1 createSink=1 forAll=1 "
            "getAnim=1"},
           {},
           "w108 setclump hit null create argumen asli",
           [&](int side) { call(side, 1); });
    script(c,
           {"CClumpModelInfo::SetClump[sink](model,null,"
            "rwBefore=null,hitBefore=null)",
            "CreateHitColModelSkinned[sink](model,null)",
            "RpClumpForAllAtomics[sink](null,cb="
            "setAtomicRendererCB,data=renderPedCB)->null",
            "GetAnimHierarchyFromClump[sink](null)->hierarchy",
            "model rw=null hit=colModelNew"},
           {},
           "w108 setclump clump null",
           [&](int side) { call(side, -1); });
    script(c,
           {"CreateHitColModelSkinned[sink](model,clump0)",
            "RpClumpForAllAtomics[sink](clump2,",
            "GetAnimHierarchyFromClump[sink](clump0)",
            "model rw=clump2 hit=colModelNew"},
           {"RpClumpForAllAtomics[sink](clump0,",
            "GetAnimHierarchyFromClump[sink](clump2)"},
           "w108 setclump base mutasi rw dibaca ulang",
           [&](int side) {
               g_baseMutateRw = true;
               call(side, 0);
           });
    script(c,
           {"counts base=1 frameIds=1 createSink=0 forAll=1",
            "counts base=1 frameIds=1 createSink=1 forAll=1",
            "model rw=clump0 hit=colModelExisting",
            "model rw=clump0 hit=colModelNew"},
           {},
           "w108 setclump frameids mutasi hit dua arah",
           [&](int side) {
               g_frameIdsMutateHit = 1;
               call(side, 0); // hit null -> existing: tanpa create
               seedBase(side);
               setHit(side, 1);
               g_frameIdsMutateHit = 0;
               call(side, 0); // hit existing -> null: create
           });
    script(c,
           {"[Xalpha:42:3,Ybeta:-7:2147483648,term]",
            "RpClumpForAllAtomics[sink](clump2,cb="
            "setAtomicRendererCB,data=renderPedCB)->null",
            "GetAnimHierarchyFromClump[sink](clump2)->null",
            "model rw=clump2 hit=colModelExisting"},
           {"CreateHitColModelSkinned[sink]", "Smid:1:0"},
           "w108 setclump pedids kustom return null",
           [&](int side) {
               Fixture& F = g_fix[side];
               std::snprintf(F.names[0], sizeof F.names[0],
                             "Xalpha");
               wr<int32_t>(F.pedIds[0], 8, 42);
               wr<uint32_t>(F.pedIds[0], 0xC, 3);
               std::snprintf(F.names[1], sizeof F.names[1],
                             "Ybeta");
               wr<int32_t>(F.pedIds[1], 8, -7);
               wr<uint32_t>(F.pedIds[1], 0xC, 0x80000000u);
               wr<char*>(F.pedIds[2], 0, nullptr);
               setHit(side, 1);
               g_forAllRetMode = 1;
               g_getAnimRetNull = true;
               call(side, 2);
           });
}

DT_TEST(wave108, w108_pedmodel_create,
        "_ZN13CPedModelInfo24CreateHitColModelSkinnedEP7RpClump") {
    using namespace wave108;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_create)) return;
    using Fn = void (*)(void*, void*);
    auto call = [&](int side, int clumpIdx) {
        reinterpret_cast<Fn>(f.fn[1][side])(
            g_fix[side].model, g_fix[side].clumps[clumpIdx]);
        dumpModel();
        dumpColModel(g_fix[side].colModelNew, "colModelNew");
        dumpColData();
        dumpSpheres(g_fix[side].spheresNew, "spheresNew");
        dumpWorking();
        dumpCounts();
    };
    script(c,
           {"GetAnimHierarchyFromSkinClump[sink](clump0)"
            "->hierarchy",
            "CColModel::operator new[sink](size=56)"
            "->colModelNew",
            "CColModel::CColModel[sink](colModelNew)",
            "CColModel::AllocateData[sink](colModelNew,12,0,0,"
            "0,0,false)->colData=colDataNew,spheres=spheresNew",
            "RwMatrixInvert[sink](out=working1,in=frameMat0 "
            "scale=(2.000000,4.000000,0.500000) "
            "trans=(10.000000,20.000000,30.000000))->working1",
            "RpHAnimIDGetIndex[sink](hierarchy,bone=5)->5",
            "RwMatrixTransform[sink](working2,boneMat[5] "
            "scale=(1.000000,1.000000,1.000000) "
            "trans=(5.000000,0.000000,0.000000),combine=1)",
            "spheresNew0-3: [0]=(0.025000,-5.000000,-60.000000)"
            " r=0.150000 surf=62 piece=9 light=204 pad=221 "
            "[1]=(-1.900000,-5.000000,-60.000000) r=0.200000 "
            "surf=62 piece=3",
            "CSphere::Set[sink](colModelNew+sphereBound,"
            "radius=1.500000,centre=(0.000000,0.000000,"
            "0.000000))",
            "CBox::Set[sink](colModelNew,min=(-0.500000,"
            "-0.500000,-1.200000),max=(0.500000,0.500000,"
            "1.200000))",
            "colModelNew box=(-0.500000,-0.500000,-1.200000)-"
            "(0.500000,0.500000,1.200000) sphere=(0.000000,"
            "0.000000,0.000000) r=1.500000 level=0",
            "model rw=null hit=colModelNew",
            "counts base=0 frameIds=0 createSink=0 forAll=0 "
            "getAnim=0 getSkin=1 new=1 ctor=1 alloc=1 invert=1 "
            "getMat=12 idIdx=12 matTrans=12 points=12 "
            "sphereSet=1 boxSet=1"},
           {"CreateHitColModelSkinned[sink]"},
           "w108 create node asli frame berskala",
           [&](int side) { call(side, 0); });
    script(c,
           {"GetAnimHierarchyFromSkinClump[sink](clump0)->null",
            "RwMatrixInvert[sink](out=working1,"
            "in=frameMatNull)->null",
            "RpHAnimIDGetIndex[sink](null,bone=5)->-1",
            "RpHAnimIDGetIndex[sink](null,bone=32)->20",
            "RpHAnimHierarchyGetMatrixArray[sink](null)"
            "->altBoneMats",
            "[0]=(0.000000,2.000000,3.000000) r=1.000000 "
            "surf=62 piece=200",
            "[4]=(29.000000,18.000000,-5.000000) r=3.000000 "
            "surf=62 piece=204",
            "[6]=(136.000000,23.000000,-1.000000) r=4.000000 "
            "surf=62 piece=206",
            "counts base=0 frameIds=0 createSink=0 forAll=0 "
            "getAnim=0 getSkin=1 new=1 ctor=1 alloc=1 invert=1 "
            "getMat=12 idIdx=12 matTrans=12 points=12"},
           {},
           "w108 create node kustom hier frame null indeks aneh",
           [&](int side) {
               Fixture& F = g_fix[side];
               setCustomNodes(side);
               wr<uint32_t>(F.colNodes[0], 8, 5);
               wr<uint32_t>(F.colNodes[1], 8, 3);
               wr<uint32_t>(F.colNodes[4], 8, 32);
               wr<void*>(F.clumps[0], 8, nullptr);
               g_hierMode = 1;
               g_idMode = 1;
               g_matrixSwitchAt = 7;
               g_invertRetNull = true;
               g_matTransRetNull = true;
               g_pointsRetNull = true;
               call(side, 0);
           });
    script(c,
           {"out=(4.050000,-2.000000,-3.000000)",
            "[0]=(2.000000,-20.000000,0.750000) r=1.000000 "
            "surf=62 piece=200",
            "model rw=null hit=colModelNew",
            "counts base=0 frameIds=0 createSink=0 forAll=0 "
            "getAnim=0 getSkin=2 new=2 ctor=2 alloc=2 invert=2 "
            "getMat=24 idIdx=24 matTrans=24 points=24 "
            "sphereSet=2 boxSet=2"},
           {},
           "w108 create dua kali hit existing ditimpa",
           [&](int side) {
               setHit(side, 1);
               call(side, 1);
               setCustomNodes(side);
               call(side, 2);
           });
    script(c,
           {"spheres=spheresExisting",
            "spheresExisting0-3: [0]=(12.012500,8.000000,"
            "9.000000) r=0.150000 surf=62 piece=9 light=51 "
            "pad=68",
            "spheresNew0-3: [0]=(100.000000,200.000000,"
            "300.000000) r=50.000000 surf=170 piece=187",
            "working ptr1=altWorking1 ptr2=working2 "
            "w1=working1 scale=(0.500000,0.250000,2.000000) "
            "trans=(-5.000000,-5.000000,-60.000000) "
            "w2=working2 scale=(0.250000,2.000000,4.000000) "
            "trans=(12.000000,8.000000,9.000000)"},
           {},
           "w108 create alloc alt invert tukar working",
           [&](int side) {
               g_allocAltSpheres = true;
               g_invertSwapWorking = true;
               g_invertDirtyWorking2 = true;
               call(side, 0);
               dumpSpheres(g_fix[side].spheresExisting,
                           "spheresExisting");
           });
}

DT_TEST(wave108, w108_pedmodel_animate,
        "_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump") {
    using namespace wave108;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_animate)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side, int clumpIdx) {
        void* clump = clumpIdx < 0
                          ? nullptr
                          : (void*)g_fix[side].clumps[clumpIdx];
        void* ret = reinterpret_cast<Fn>(f.fn[2][side])(
            g_fix[side].model, clump);
        out("ret=" + tagPtr(ret));
        dumpModel();
        dumpColModel(g_fix[side].colModelExisting,
                     "colModelExisting");
        dumpSpheres(g_fix[side].spheresExisting,
                    "spheresExisting");
        dumpWorking();
        dumpCounts();
    };
    script(c,
           {"ret=colModelExisting",
            "spheresExisting0-3: [0]=(0.025000,-5.000000,"
            "-60.000000) r=60.000000 surf=17 piece=34 light=51 "
            "pad=68",
            "CSphere::Set[sink](colModelExisting+sphereBound,"
            "radius=1.500000,centre=(-2.000000,-5.000000,"
            "-60.000000))",
            "CBox::Set[sink](colModelExisting,min=(-3.200000,"
            "-6.200000,-61.200001),max=(-0.800000,-3.800000,"
            "-58.799999))",
            "colModelExisting box=(-3.200000,-6.200000,"
            "-61.200001)-(-0.800000,-3.800000,-58.799999) "
            "sphere=(-2.000000,-5.000000,-60.000000) "
            "r=1.500000 level=119",
            "counts base=0 frameIds=0 createSink=0 forAll=0 "
            "getAnim=0 getSkin=1 new=0 ctor=0 alloc=0 invert=1 "
            "getMat=13 idIdx=13 matTrans=13 points=13 "
            "sphereSet=1 boxSet=1"},
           {"CreateHitColModelSkinned[sink]",
            "operator new[sink]"},
           "w108 animate hit existing bounds bone3",
           [&](int side) {
               setHit(side, 1);
               call(side, 0);
           });
    script(c,
           {"ret=colModelExisting",
            "CreateHitColModelSkinned[sink](model,clump0)"
            "->hit=colModelExisting",
            "spheresExisting0-3: [0]=(-100.000000,-200.000000,"
            "-300.000000) r=60.000000",
            "counts base=0 frameIds=0 createSink=1 forAll=0 "
            "getAnim=0 getSkin=0 new=0 ctor=0 alloc=0 invert=0 "
            "getMat=0 idIdx=0 matTrans=0 points=0 sphereSet=0 "
            "boxSet=0"},
           {"GetAnimHierarchyFromSkinClump[sink]",
            "RwV3dTransformPoints[sink]"},
           "w108 animate hit null create return tanpa animasi",
           [&](int side) {
               g_createMode = 1;
               call(side, 0);
           });
    script(c,
           {"ret=null", "model rw=null hit=null",
            "counts base=0 frameIds=0 createSink=1 forAll=0 "
            "getAnim=0 getSkin=0"},
           {"RwV3dTransformPoints[sink]"},
           "w108 animate hit null create tetap null",
           [&](int side) {
               g_createMode = 3;
               call(side, 0);
           });
    script(c,
           {"ret=colModelExisting",
            "[0]=(0.000000,2.000000,3.000000) r=60.000000",
            "[1]=(30.000000,6.000000,1.000000) r=61.000000",
            "CSphere::Set[sink](colModelExisting+sphereBound,"
            "radius=1.500000,centre=(109.000000,11.000000,"
            "-13.000000))",
            "CBox::Set[sink](colModelExisting,min=(107.800003,"
            "9.800000,-14.200000),max=(110.199997,12.200000,"
            "-11.800000))",
            "getSkin=1 new=0 ctor=0 alloc=0 invert=1 getMat=13 "
            "idIdx=13 matTrans=13 points=13"},
           {},
           "w108 animate node kustom mutasi node berikutnya",
           [&](int side) {
               Fixture& F = g_fix[side];
               setHit(side, 1);
               setCustomNodes(side);
               wr<uint32_t>(F.colNodes[0], 8, 5);
               wr<uint32_t>(F.colNodes[1], 8, 3);
               wr<uint32_t>(F.colNodes[4], 8, 32);
               wr<void*>(F.clumps[0], 8, nullptr);
               g_hierMode = 1;
               g_idMode = 1;
               g_matrixSwitchAt = 13;
               g_pointsMutateNodeAt = 1;
               call(side, 0);
           });
    script(c,
           {"GetAnimHierarchyFromSkinClump[sink](clump1)"
            "->hierarchy2",
            "[0]=(-0.950000,-2.000000,-3.000000) r=60.000000",
            "centre=(11.000000,-2.000000,-3.000000)",
            "RpHAnimIDGetIndex[sink](hierarchy2,bone=3)->12"},
           {"CreateHitColModelSkinned[sink]"},
           "w108 animate indeks urutan hierarchy2",
           [&](int side) {
               setHit(side, 1);
               g_hierMode = 2;
               g_idMode = 4;
               call(side, 1);
           });
}

DT_TEST(wave108, w108_pedmodel_world,
        "_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump") {
    using namespace wave108;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_world)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side, int clumpIdx) {
        void* clump = clumpIdx < 0
                          ? nullptr
                          : (void*)g_fix[side].clumps[clumpIdx];
        void* ret = reinterpret_cast<Fn>(f.fn[3][side])(
            g_fix[side].model, clump);
        out("ret=" + tagPtr(ret));
        dumpModel();
        dumpColModel(g_fix[side].colModelExisting,
                     "colModelExisting");
        dumpSpheres(g_fix[side].spheresExisting,
                    "spheresExisting");
        dumpWorking();
        dumpCounts();
    };
    script(c,
           {"ret=colModelExisting",
            "spheresExisting0-3: [0]=(5.050000,0.000000,"
            "0.000000) r=60.000000 surf=17 piece=34",
            "CSphere::Set[sink](colModelExisting+sphereBound,"
            "radius=1.500000,centre=(3.000000,0.000000,"
            "0.000000))",
            "CBox::Set[sink](colModelExisting,min=(1.800000,"
            "-1.200000,-1.200000),max=(4.200000,1.200000,"
            "1.200000))",
            "working ptr1=working1 ptr2=working2 "
            "w1=working1 scale=(9.000000,9.000000,9.000000) "
            "trans=(90.000000,91.000000,92.000000) "
            "w2=working2 scale=(8.000000,8.000000,8.000000) "
            "trans=(80.000000,81.000000,82.000000)",
            "counts base=0 frameIds=0 createSink=0 forAll=0 "
            "getAnim=0 getSkin=1 new=0 ctor=0 alloc=0 invert=0 "
            "getMat=13 idIdx=13 matTrans=0 points=13 "
            "sphereSet=1 boxSet=1"},
           {"RwMatrixInvert[sink]", "RwMatrixTransform[sink]",
            "CreateHitColModelSkinned[sink]"},
           "w108 world hit existing tanpa working",
           [&](int side) {
               setHit(side, 1);
               call(side, 0);
           });
    script(c,
           {"ret=colModelExisting",
            "CreateHitColModelSkinned[sink](model,clump0)"
            "->hit=colModelExisting",
            "[0]=(5.050000,0.000000,0.000000) r=60.000000",
            "counts base=0 frameIds=0 createSink=1 forAll=0 "
            "getAnim=0 getSkin=1 new=0 ctor=0 alloc=0 invert=0 "
            "getMat=13 idIdx=13 matTrans=0 points=13"},
           {"RwMatrixInvert[sink]"},
           "w108 world hit null create tetap animasi",
           [&](int side) {
               g_createMode = 1;
               call(side, 0);
           });
    script(c,
           {"GetAnimHierarchyFromSkinClump[sink](null)->null",
            "[0]=(-1.000000,0.000000,0.000000) r=60.000000",
            "[2]=(18.000000,4.000000,-2.000000) r=62.000000",
            "centre=(7.000000,0.000000,0.000000)",
            "ret=colModelExisting"},
           {"RwMatrixInvert[sink]", "RwMatrixTransform[sink]"},
           "w108 world node kustom clump hierarchy null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setHit(side, 1);
               setCustomNodes(side);
               wr<uint32_t>(F.colNodes[0], 8, 5);
               wr<uint32_t>(F.colNodes[1], 8, 3);
               wr<uint32_t>(F.colNodes[4], 8, 32);
               g_hierMode = 1;
               g_idMode = 1;
               g_pointsMutateNodeAt = 2;
               call(side, -1);
           });
    script(c,
           {"[0]=(99.099998,10.000000,-10.000000) r=60.000000",
            "centre=(99.000000,10.000000,-10.000000)",
            "RpHAnimHierarchyGetMatrixArray[sink](hierarchy)"
            "->altBoneMats",
            "RpHAnimIDGetIndex[sink](hierarchy,bone=5)->-1"},
           {"RwMatrixTransform[sink]"},
           "w108 world indeks konstan minus satu array alt",
           [&](int side) {
               setHit(side, 1);
               g_idMode = 3;
               g_matrixSwitchAt = 1;
               call(side, 0);
           });
}
