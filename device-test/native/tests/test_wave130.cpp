// Differential A/B wave 130: kandidat wave129
// FindPedFrameFromNameCB 112 byte 0x45D81C (TU
// ModelInfo/PedWeaponTimeModelInfo.cpp) + pasangan
// kantong murah Models berikutnya
// UseReducedMaterialListCB 120 byte 0x460A84 (TU
// ModelInfo/VehicleModelInfo.cpp, static _ZL) =
// 2 simbol, 232 byte, 2 badan, 2 case. HEAD 1a7ef56
// (wave129), verified 12.636/18.265 (69,18%),
// cases 15.296.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.368 baris / 1.344 nama unik /
// 895.092 byte, semuanya `reversed`; sesudah file ini
// 1.366 / 1.342 / 894.860, cases 15.296 -> 15.298.
// Rekonsiliasi: klaim DT_TEST menutup 16.897 baris
// (12.636 verified + 4.261 reversed menunggu lulus
// perangkat); sesudah file ini 16.899 (12.636 +
// 4.263). Models 30/6.836 -> 28/6.604. Kantong
// wave92-129 tuntas per simbol diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// RwFrameForAllChildren/RpClumpForAllAtomics, yang
// tidak diklaim; perekam ForAllChildren SENGAJA tanpa
// traversal dan tidak memanggil callback yang
// diteruskan), dan seluruh perilaku badannya teramati
// persis di sink GOT kedua DSO + state fabrikasi.
// FindPed: name = *(data+0x00), frameName =
// GetFrameNodeName(frame), strcasecmp(name+1,
// frameName+1) -- kedua argumen dilog sebagai tag
// buffer+offset+isi, jadi +1/+1 terbukti, bukan hanya
// cabangnya; perekam strcasecmp adalah model diff
// ASCII persis (selisih unsigned-char sesudah
// tolower A-Z saja, nilai nyata -255..255, gate
// cbz w0 kata penuh kedua sisi). Cocok (diff 0) ->
// *(data+0x08)=frame, kembali nullptr, ForAllChildren
// absen, found lama apa pun ditimpa. Tidak cocok ->
// RwFrameForAllChildren(frame, alamat callback
// sendiri dari slot GOT, data) tepat sekali, hasilnya
// dibuang, lalu found DIBACA ULANG sesudah sink:
// found bukan-null -> kembali nullptr, found null ->
// kembali frame. Found yang sudah terisi sebelum
// panggilan tidak menghalangi ForAllChildren.
// UseReduced: id = CVisibilityPlugins::GetAtomicId
// (atomic), gate tbnz w0,#13 (bit 0x2000 kata penuh,
// preset nilai nyata termasuk 0xFFFFDFFF lolos dan
// 0xFFFFFFFF tertahan); bit mati -> helper
// AppendMeshMaterials jalan asli ter-inline kedua
// sisi: geometry=*(atomic+0x30), mesh=
// *(geometry+0x90), numMeshes uint16 mesh+0x04,
// entri mesh+0x28+i*0x20, material entri+0x00,
// _rpMaterialListAppendMaterial(data,material) per
// entri berurutan; kembali atomic apa pun, hasil
// append dibuang, data tidak dideref badan. Perilaku
// di seberang sink (node-name plugin, traversal RW
// asli, isi material list, plugin atomic-id) tidak
// diklaim di sini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// PedWeaponTimeModelInfo.cpp dan VehicleModelInfo.cpp):
// - FindPed orig: ldr x8,[x20] name, add x21,x8,#1
//   SEBELUM bl PLT 0x220FD0 GetFrameNodeName
//   (JUMP_SLOT 0x841898 _Z16GetFrameNodeNameP7RwFrame),
//   add x1,x0,#1, bl PLT 0x2215B0 strcasecmp
//   (JUMP_SLOT 0x841B88), cbz w0 -> cocok; tidak cocok:
//   GOT 0x84C9D0 (GLOB_DAT
//   _Z22FindPedFrameFromNameCBP7RwFramePv, alamat
//   callback sendiri) ldr x1, bl PLT 0x226B70
//   RwFrameForAllChildren (JUMP_SLOT 0x844668), ldr
//   x8,[x20,#8] found sesudah sink, cmp/csel kembali
//   frame/null; cocok: str x19,[x20,#8], kembali xzr.
//   Rev setara persis modulo prolog: name dimuat+1
//   sebelum GetFrameNodeName, +1 hasil sink, cbz w0,
//   ADR_GOT_PAGE/LD64_GOT nama sendiri, CALL26 tiga
//   sink, found reload+csel, store cocok sama.
// - UseReduced orig: ldr x21,[x19,#0x30] geometry dan
//   ldr x23,[x21,#0x90] mesh DIMUAT SEBELUM bl PLT
//   0x2252B0 GetAtomicId (JUMP_SLOT 0x843A08
//   _ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic),
//   tbnz w0,#0xd -> akhir; ldr mesh lagi, ldrh
//   numMeshes mesh+4, cbz; loop ldr x1,[x23],#0x20
//   dari mesh+0x28, bl PLT 0x230DE0
//   _rpMaterialListAppendMaterial (JUMP_SLOT
//   0x8497A0), lalu mesh+numMeshes DIMUAT ULANG tiap
//   iterasi, cmp w22,w8 b.lt; kembali atomic. Rev:
//   gate GetAtomicId dulu, baru geometry/mesh/
//   numMeshes dimuat SEKALI (helper
//   AppendMeshMaterials anonim ter-inline, bukan
//   klaim), loop hitung-mundur entri stride 0x20,
//   CALL26 dua sink, tbnz/cbz sama. Divergensi
//   jadwal/reload itu dinyatakan dan TIDAK diskrip
//   (lihat Unchecked): mutasi lane geometry/mesh
//   selama GetAtomicId dan mutasi lane mesh/
//   numMeshes selama AppendMaterial bisa beda sisi.
// - Rev klaim: FindPed definisi global tunggal
//   PedWeaponTimeModelInfo.cpp -> rev__Z22...;
//   UseReduced static _ZL satu-satunya definisi nama
//   itu di source/ -- aturan globalize build (lokal
//   hanya bila tepat satu definisi) membuat
//   rev__ZL24... deterministik. Tidak ada duplikat
//   nama qualified/pairAt. Sink rev bernama rev_ +
//   mangled bila terdefinisi di libdtrev
//   (GetFrameNodeName NodeNamePluginFree.cpp,
//   RwFrameForAllChildren RwFrame.cpp, GetAtomicId
//   VisibilityPlugins.cpp, AppendMaterial
//   RwMatList.cpp); strcasecmp tak terdefinisi,
//   nama polos libc; slot nama polos di sisi rev
//   ikut dipatch.
// Setup gagal eksplisit bila ekspor rev_ klaim, orig
// bukan base+alamat ledger persis (FindPed via
// origFn nama global, UseReduced _ZL tidak ada di
// dynsym orig jadi via origAtFn alamat ledger; rev
// keduanya revFn -> rev__Z22.../rev__ZL24...), atau
// slot GOT
// wajib hilang di salah satu DSO (nama polos +
// awalan rev_ di sisi rev): tiap sink panggilan
// wajib >=1 slot per DSO (orig tepat 1 JUMP_SLOT per
// sink di atas; strcasecmp semua slot bernama itu di
// kedua DSO dipatch ke perekam diff ASCII dan
// dipulihkan sesudah case, kode lain yang memakai
// slot itu tidak jalan selama case). Slot ALAMAT
// callback sendiri FindPed wajib >=1 per DSO (orig
// GLOB_DAT 0x84C9D0; rev wajib nama rev__Z22...,
// bukan nama polos) dan minimal satu nilainya wajib
// sama dengan fn sisi itu; slot alamat ini SENGAJA
// TIDAK dipatch -- perekam ForAllChildren menag
// argumen callback SELF hanya bila sama persis
// dengan fn sisi itu, jadi alamat salah terlihat.
// Asimetri adrp/global tidak ada: tanpa global
// fabrikasi, semua state di fabrikasi per sisi yang
// di-seed per skrip.
//
// Fabrikasi per sisi: frame[2]/atomic[2] 0x40/0x80
// (lane geometry atomic+0x30), data[2] 0x30 (lane
// name +0x00, found +0x08), sname/fname[4][32],
// geometry[2] 0xA0 (lane mesh +0x90), mesh[2]
// 0x28+6*0x20 (numMeshes +0x04, entri +0x28 stride
// 0x20), material[4] 0x20, listObj 0x30; seed pola
// sama kedua sisi, oracle log+state persis (hash
// lane penunjuk dimask, tag lane/nama/entri dilog
// terpisah) + model-check hadir/absen per skrip.
// Perekam GetFrameNodeName kembali antrean buffer
// nama preset per skrip; GetAtomicId kembali antrean
// uint32 preset (habis = 0); perekam lain kembali
// penunjuk preset yang dibuang klaim.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 GetFrameNodeName mengisi
// found DATA0=FRAME1 sebelum kembali; 12 strcasecmp
// mengisi found DATA0=FRAME1 sesudah diff dihitung;
// 13 ForAllChildren mengisi found data argumennya
// (simulasi anak ketemu TANPA traversal/panggilan
// callback); 14 ForAllChildren mengosongkan found
// (bukti baca-ulang sesudah sink); 15 ForAllChildren
// reentransi klaim bersarang FRAME1/DATA1; 16
// GetFrameNodeName reentransi klaim bersarang
// FRAME1/DATA1 sebelum kembali nama luar; 21
// AppendMaterial mengganti entri mesh0[2] jadi MAT3
// sesudah append pertama (entri dimuat per iterasi
// kedua sisi); 22 AppendMaterial reentransi klaim
// bersarang ATOMIC1; 23 GetAtomicId reentransi klaim
// bersarang ATOMIC1; 25 GetAtomicId mengubah byte
// penanda listObj. Jadwal/reload/gate lain tidak
// diskrip; preset sink hanya penunjuk/int/nama
// fabrikasi yang dibuang/dibaca klaim apa adanya.
//
// Yang ditolak gelombang ini: saudara Models
// SetEnvironmentMapCB 124 0x46083C (jujur potensial
// tapi sink+global lebih banyak: data sentinel
// 0xFFFF, GetEffects, pMatFxIdentityFrame +
// gpWhiteTexture, lane texture -- kandidat berikut,
// bukan termurah), Im2DRenderQuad 120 0x6DBE74
// (RwIm2D hindari), CShadowCamera D1/D2 4 byte alias
// satu badan (dtor hindari), DrawBorderAroundTexture
// 8 (gate stub), saudara traversal
// SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (traversal
// murni, tetap ditolak), dan sisa daftar hindari
// wave39-129 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai
// klaim, callback traversal Clump/Ped/Models lain,
// CustomBuilding renderer gate, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera D1/D2,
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
// DrawTriPlants sebagai klaim, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGLObjPipe,
// RemoveEscalatorsForEntity, _rwRenderPipelineOpen/
// Close, gate/skeleton/orkestrasi murni, dtor/ctor
// keluarga hindari, kantong wave92-129 tuntas per
// simbol diambil).
// Kandidat berikutnya: CVehicleModelInfo::
// SetEnvironmentMapCB 124 (sentinel data 0xFFFF vs
// GetEffects==2, sink MatFX + global frame/texture
// GOT/data, lane texture material) dan/atau
// SetAtomicRendererCB_Heli 128, dinilai per
// sink/global; saudara traversal 56/52 tetap
// ditolak, jangan paksa bila gate/orkestrasi murni.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: FindPed data null (deref lane name tanpa
// guard), name/frameName null (argumen strcasecmp
// 0x1, perekam tidak meniru crash libc), nama
// non-ASCII/locale strcasecmp di luar model diff
// ASCII perekam, mutasi lane name selama
// GetFrameNodeName (urutan evaluasi argumen tak
// ditentukan bahasa; disasm orig+rev TU sama-sama
// memuat name sebelum sink, titik jadwal ini tidak
// diskrip), traversal anak asli + isi seberang sink
// tidak diklaim. UseReduced atomic/geometry/mesh
// null (orig deref geometry+mesh sebelum gate, rev
// sesudah gate -- beda jadwal), mutasi lane
// geometry/mesh selama GetAtomicId, mutasi lane
// mesh/numMeshes selama AppendMaterial (orig muat
// ulang numMeshes tiap iterasi dari lane mesh, rev
// numMeshes lokal sekali), numMeshes melebihi entri
// fabrikasi, isi seberang sink tidak diklaim. Slot
// GOT/alamat callback di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra, fabrikasi
// di-seed per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w130_findpedframe FindPedFrameFromNameCB
//                     0x45D81C
//   w130_reducedmat   UseReducedMaterialListCB
//                     0x460A84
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
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave130 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
template <size_t N>
std::string hashMasked(const unsigned char (&a)[N],
                       std::initializer_list<size_t> lanes) {
    unsigned char buf[N];
    std::memcpy(buf, a, N);
    for (size_t off : lanes) std::memset(buf + off, 0, sizeof(void*));
    return hashBytes(buf, N);
}

struct Fixture {
    alignas(8) unsigned char frame[2][0x40];
    alignas(8) unsigned char data[2][0x30];
    alignas(8) char sname[4][32];
    alignas(8) char fname[4][32];
    alignas(8) unsigned char atomic[2][0x80];
    alignas(8) unsigned char geometry[2][0xA0];
    alignas(8) unsigned char mesh[2][0x28 + 6 * 0x20];
    alignas(8) unsigned char material[4][0x20];
    alignas(8) unsigned char listObj[0x30];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};

// tag: 0 null, 1/2 FRAME, 3/4 DATA, 5/6 ATOMIC,
// 7/8 GEOM, 9/10 MESH, 11-14 MAT0-3, 15 LIST,
// 16 SENTINEL
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.frame[0];
    case 2: return F.frame[1];
    case 3: return F.data[0];
    case 4: return F.data[1];
    case 5: return F.atomic[0];
    case 6: return F.atomic[1];
    case 7: return F.geometry[0];
    case 8: return F.geometry[1];
    case 9: return F.mesh[0];
    case 10: return F.mesh[1];
    case 11: return F.material[0];
    case 12: return F.material[1];
    case 13: return F.material[2];
    case 14: return F.material[3];
    case 15: return F.listObj;
    case 16: return reinterpret_cast<void*>(uintptr_t(0x1000));
    default: return nullptr;
    }
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x1000)))
        return "SENTINEL";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.frame[i]) return "FRAME" + num(i);
        if (p == F.data[i]) return "DATA" + num(i);
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
        if (p == F.geometry[i]) return "GEOM" + num(i);
        if (p == F.mesh[i]) return "MESH" + num(i);
    }
    for (int i = 0; i < 4; ++i)
        if (p == F.material[i]) return "MAT" + num(i);
    if (p == F.listObj) return "LIST";
    return "BADPTR";
}
std::string tagNamePtr(const char* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 4; ++i) {
        if (p >= F.sname[i] && p < F.sname[i] + 32)
            return "SNAME" + num(i) + "+" + num(p - F.sname[i]);
        if (p >= F.fname[i] && p < F.fname[i] + 32)
            return "FNAME" + num(i) + "+" + num(p - F.fname[i]);
    }
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int sinkRetTag = 0; // hasil sink penunjuk (dibuang klaim)
    int fnameIdx[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int fnameOff[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int fnameLen = 0;
    int fnamePos = 0;
    uint32_t idQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int idLen = 0;
    int idPos = 0;
};
Preset g_pre;
int g_getNameCount = 0, g_cmpCount = 0, g_childrenCount = 0;
int g_getIdCount = 0, g_appendCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.frame[i], 0x50 + i, sizeof F.frame[i]);
        std::memset(F.data[i], 0x60 + i, sizeof F.data[i]);
        wr<void*>(F.data[i], 0x00, F.sname[0]);
        wr<void*>(F.data[i], 0x08, nullptr);
        std::memset(F.atomic[i], 0x70 + i, sizeof F.atomic[i]);
        wr<void*>(F.atomic[i], 0x30, F.geometry[i]);
        std::memset(F.geometry[i], 0x80 + i, sizeof F.geometry[i]);
        wr<void*>(F.geometry[i], 0x90, F.mesh[i]);
        std::memset(F.mesh[i], 0x90 + i, sizeof F.mesh[i]);
        wr<uint16_t>(F.mesh[i], 0x04, 0);
        for (int e = 0; e < 6; ++e)
            wr<void*>(F.mesh[i], 0x28 + e * 0x20,
                      F.material[e % 4]);
    }
    for (int i = 0; i < 4; ++i) {
        std::memset(F.sname[i], 0, sizeof F.sname[i]);
        std::memset(F.fname[i], 0, sizeof F.fname[i]);
        std::memset(F.material[i], 0xA0 + i, sizeof F.material[i]);
    }
    std::memset(F.listObj, 0x77, sizeof F.listObj);
}
void setSName(int idx, const char* s) {
    std::strncpy(g_fix[g_side].sname[idx], s, 31);
}
void setFName(int idx, const char* s) {
    std::strncpy(g_fix[g_side].fname[idx], s, 31);
}
void queueFName(int idx, int off = 0) {
    if (g_pre.fnameLen < 8) {
        g_pre.fnameIdx[g_pre.fnameLen] = idx;
        g_pre.fnameOff[g_pre.fnameLen] = off;
        ++g_pre.fnameLen;
    }
}
void queueId(uint32_t v) {
    if (g_pre.idLen < 8) g_pre.idQueue[g_pre.idLen++] = v;
}
void setData(int idx, int snameIdx, int off, int foundTag) {
    Fixture& F = g_fix[g_side];
    wr<void*>(F.data[idx], 0x00, F.sname[snameIdx] + off);
    wr<void*>(F.data[idx], 0x08, ptrByTag(foundTag));
}
void setMesh(int idx, int numMeshes,
             std::initializer_list<int> entryTags) {
    Fixture& F = g_fix[g_side];
    wr<uint16_t>(F.mesh[idx], 0x04, (uint16_t)numMeshes);
    int e = 0;
    for (int tag : entryTags)
        if (e < 6) wr<void*>(F.mesh[idx], 0x28 + e++ * 0x20,
                             ptrByTag(tag));
}
std::string entryTags(int meshIdx, int n) {
    Fixture& F = g_fix[g_side];
    std::string s;
    for (int e = 0; e < n; ++e) {
        if (e) s += ",";
        s += tagPtr(rd<void*>(F.mesh[meshIdx], 0x28 + e * 0x20));
    }
    return s;
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state getname=" + num(g_getNameCount) +
        " cmp=" + num(g_cmpCount) +
        " children=" + num(g_childrenCount) +
        " getid=" + num(g_getIdCount) +
        " append=" + num(g_appendCount) +
        " name0=" +
        tagNamePtr(rd<const char*>(F.data[0], 0x00)) +
        " found0=" + tagPtr(rd<void*>(F.data[0], 0x08)) +
        " found1=" + tagPtr(rd<void*>(F.data[1], 0x08)) +
        " geom0=" + tagPtr(rd<void*>(F.atomic[0], 0x30)) +
        " mesh0=" + tagPtr(rd<void*>(F.geometry[0], 0x90)) +
        " num0=" + num(rd<uint16_t>(F.mesh[0], 0x04)) +
        " num1=" + num(rd<uint16_t>(F.mesh[1], 0x04)) +
        " entries0=" + entryTags(0, 3) +
        " entries1=" + entryTags(1, 2) +
        " hash=" + hashMasked(F.data[0], {0x00, 0x08}) + "/" +
        hashMasked(F.data[1], {0x00, 0x08}) + "/" +
        hashMasked(F.atomic[0], {0x30}) + "/" +
        hashMasked(F.geometry[0], {0x90}) + "/" +
        hashMasked(F.mesh[0], {0x28, 0x48, 0x68, 0x88, 0xA8,
                                0xC8}) +
        "/" + hashBytes(F.listObj, sizeof F.listObj) + "/" +
        hashBytes(reinterpret_cast<unsigned char*>(F.sname),
                  sizeof F.sname) +
        "/" +
        hashBytes(reinterpret_cast<unsigned char*>(F.fname),
                  sizeof F.fname));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 GetFrameNodeName: found DATA0=FRAME1
// 12 strcasecmp: found DATA0=FRAME1 sesudah diff
// 13 ForAllChildren: found data argumen=FRAME1
// 14 ForAllChildren: found data argumen=null
// 15 ForAllChildren: reentransi klaim FRAME1/DATA1
// 16 GetFrameNodeName: reentransi klaim FRAME1/DATA1
// 21 AppendMaterial: entri mesh0[2]=MAT3
// 22 AppendMaterial: reentransi klaim ATOMIC1
// 23 GetAtomicId: reentransi klaim ATOMIC1
// 25 GetAtomicId: byte penanda listObj=0x5A
void maybeMutate(int atMode, void* ctx = nullptr) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11 || atMode == 12) {
        wr<void*>(F.data[0], 0x08, ptrByTag(2));
    } else if (atMode == 13) {
        wr<void*>(ctx, 0x08, ptrByTag(2));
    } else if (atMode == 14) {
        wr<void*>(ctx, 0x08, nullptr);
    } else if (atMode == 15 || atMode == 16) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.frame[1], F.data[1]);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 21) {
        wr<void*>(F.mesh[0], 0x28 + 2 * 0x20, ptrByTag(14));
    } else if (atMode == 22 || atMode == 23) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic[1], F.listObj);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 25) {
        F.listObj[0] = 0x5A;
    }
}
const char* rec_GetFrameNodeName(void* frame) {
    ++g_getNameCount;
    out("GetFrameNodeName[sink](frame=" + tagPtr(frame) + ")");
    maybeMutate(11);
    maybeMutate(16);
    int idx = 0, off = 0;
    if (g_pre.fnamePos < g_pre.fnameLen) {
        idx = g_pre.fnameIdx[g_pre.fnamePos];
        off = g_pre.fnameOff[g_pre.fnamePos];
        ++g_pre.fnamePos;
    }
    return g_fix[g_side].fname[idx] + off;
}
int rec_Strcasecmp(const char* a, const char* b) {
    ++g_cmpCount;
    // Model diff ASCII persis: tolower A-Z saja,
    // selisih unsigned char pertama yang beda.
    const unsigned char* pa =
        reinterpret_cast<const unsigned char*>(a);
    const unsigned char* pb =
        reinterpret_cast<const unsigned char*>(b);
    int diff = 0;
    for (;;) {
        int ca = *pa, cb = *pb;
        if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
        if (ca != cb) {
            diff = ca - cb;
            break;
        }
        if (ca == 0) break;
        ++pa;
        ++pb;
    }
    out("strcasecmp[sink](a=" + tagNamePtr(a) + ":" +
        std::string(a) + ",b=" + tagNamePtr(b) + ":" +
        std::string(b) + ",diff=" + num(diff) + ")");
    maybeMutate(12);
    return diff;
}
void* rec_ForAllChildren(void* frame, void* cb, void* data) {
    ++g_childrenCount;
    std::string cbTag = !cb ? "null"
                        : cb == g_claimFn[g_side] ? "SELF"
                                                  : "BADCB";
    out("RwFrameForAllChildren[sink](frame=" + tagPtr(frame) +
        ",cb=" + cbTag + ",data=" + tagPtr(data) + ")");
    maybeMutate(13, data);
    maybeMutate(14, data);
    maybeMutate(15);
    return ptrByTag(g_pre.sinkRetTag);
}
uint32_t rec_GetAtomicId(void* atomic) {
    ++g_getIdCount;
    out("CVisibilityPlugins::GetAtomicId[sink](atomic=" +
        tagPtr(atomic) + ")");
    maybeMutate(23);
    maybeMutate(25);
    return g_pre.idPos < g_pre.idLen
               ? g_pre.idQueue[g_pre.idPos++]
               : 0;
}
void* rec_AppendMaterial(void* list, void* material) {
    ++g_appendCount;
    out("_rpMaterialListAppendMaterial[sink](list=" +
        tagPtr(list) + ",material=" + tagPtr(material) + ")");
    maybeMutate(21);
    maybeMutate(22);
    return ptrByTag(g_pre.sinkRetTag);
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
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_Z22FindPedFrameFromNameCBP7RwFramePv"
                   : "_ZL24UseReducedMaterialListCBP8RpAtomicPv";
    const unsigned addr = which == 0 ? 0x45D81Cu : 0x460A84u;
    // _ZL UseReduced tidak diekspor dynsym orig:
    // orig lewat alamat ledger, rev lewat rev__ZL.
    fn[0] = which == 0 ? c.origFn(mangled) : c.origAtFn(addr);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(fn[0], &info) && info.dli_fbase)
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    c.check(base != 0 &&
                reinterpret_cast<uintptr_t>(fn[0]) == base + addr,
            "w130 orig base+alamat ledger");
    if (!base || reinterpret_cast<uintptr_t>(fn[0]) != base + addr)
        return false;
    bool ok = true;
    auto patchName = [&](int side, const std::string& name,
                         void* value, int& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            ++found;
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
            int found = 0;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    if (which == 0) {
        patchBoth("_Z16GetFrameNodeNameP7RwFrame",
                  reinterpret_cast<void*>(&rec_GetFrameNodeName),
                  "w130 slot GOT GetFrameNodeName");
        patchBoth("strcasecmp",
                  reinterpret_cast<void*>(&rec_Strcasecmp),
                  "w130 slot GOT strcasecmp");
        patchBoth("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_",
                  reinterpret_cast<void*>(&rec_ForAllChildren),
                  "w130 slot GOT RwFrameForAllChildren");
        // Slot alamat callback sendiri: wajib >=1 per
        // DSO (rev wajib nama rev_), minimal satu
        // nilainya fn sisi itu, SENGAJA tidak dipatch.
        for (int side = 0; side < 2; ++side) {
            std::string name =
                side ? std::string("rev_") + mangled : mangled;
            std::vector<void**> slots =
                findGotSlots(fn[side], name.c_str());
            bool anySelf = false;
            for (void** slot : slots)
                if (*slot == fn[side]) anySelf = true;
            c.check(!slots.empty() && anySelf,
                    "w130 slot GOT alamat callback sendiri");
            if (slots.empty() || !anySelf) ok = false;
        }
    } else {
        patchBoth("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_GetAtomicId),
                  "w130 slot GOT GetAtomicId");
        patchBoth("_Z29_rpMaterialListAppendMaterialP14RpMaterialList"
                  "P10RpMaterial",
                  reinterpret_cast<void*>(&rec_AppendMaterial),
                  "w130 slot GOT _rpMaterialListAppendMaterial");
    }
    c.check(ok, which == 0 ? "w130 GOT patch findpedframe"
                           : "w130 GOT patch reducedmat");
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
        g_getNameCount = g_cmpCount = g_childrenCount = 0;
        g_getIdCount = g_appendCount = 0;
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

void runFindPed(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* frame, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(frame, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Cocok: huruf pertama beda diabaikan (+1/+1),
    // case-insensitive, found lama FRAME1 ditimpa
    // FRAME0, kembali null, ForAllChildren absen.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME0)",
            "strcasecmp[sink](a=SNAME0+1:head,b=FNAME0+1:HEAD,"
            "diff=0)",
            "kembali=null", "found0=FRAME0",
            "state getname=1 cmp=1 children=0"},
           {"BADPTR", "BADCB", "RwFrameForAllChildren[sink]"},
           "w130 findped cocok +1 case-insensitive",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "XHEAD");
               setData(0, 0, 0, 2);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
           });
    // Tidak cocok diff -1: ForAllChildren(frame,SELF,
    // data) sekali, hasil sink FRAME1 dibuang, found
    // null -> kembali frame.
    script(c,
           {"a=SNAME0+1:abc,b=FNAME0+1:abd,diff=-1",
            "RwFrameForAllChildren[sink](frame=FRAME0,cb=SELF,"
            "data=DATA0)",
            "kembali=FRAME0", "found0=null",
            "state getname=1 cmp=1 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped tidak cocok children self",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Sabc");
               setFName(0, "Xabd");
               setData(0, 0, 0, 0);
               queueFName(0);
               g_pre.sinkRetTag = 2;
               call(side, F.frame[0], F.data[0]);
           });
    // Diff prefix -99/+99; found sudah terisi sebelum
    // panggilan kedua tidak menghalangi ForAllChildren
    // dan membuat kembali null.
    script(c,
           {"a=SNAME0+1:ab,b=FNAME0+1:abc,diff=-99",
            "a=SNAME0+1:abc,b=FNAME0+1:ab,diff=99",
            "kembali=FRAME0", "kembali=null",
            "state getname=2 cmp=2 children=2"},
           {"BADPTR", "BADCB"},
           "w130 findped diff prefix found lama",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Sab");
               setFName(0, "Xabc");
               setFName(1, "Xab");
               setData(0, 0, 0, 0);
               queueFName(0);
               queueFName(1);
               call(side, F.frame[0], F.data[0]);
               setSName(0, "Sabc");
               wr<void*>(F.data[0], 0x08, F.frame[1]);
               call(side, F.frame[0], F.data[0]);
           });
    // Nama satu huruf: +1 keduanya string kosong,
    // cocok. Nama kosong: +1 melewati NUL ke byte
    // buffer berikutnya (terdefinisi fabrikasi).
    // "S" vs "Xa": "" vs "a" diff -97.
    script(c,
           {"a=SNAME0+1:,b=FNAME0+1:,diff=0",
            "a=SNAME1+1:a,b=FNAME1+1:A,diff=0",
            "a=SNAME0+1:,b=FNAME0+1:a,diff=-97",
            "state getname=3 cmp=3 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped nama pendek kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "S");
               setFName(0, "X");
               setData(0, 0, 0, 0);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
               F.sname[1][0] = '\0';
               F.sname[1][1] = 'a';
               F.fname[1][0] = '\0';
               F.fname[1][1] = 'A';
               setData(0, 1, 0, 0);
               queueFName(1);
               call(side, F.frame[0], F.data[0]);
               setSName(0, "S");
               setFName(0, "Xa");
               setData(0, 0, 0, 0);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
           });
    // Penunjuk name/frameName ber-offset + alias buffer
    // yang sama: argumen strcasecmp tag offset persis.
    script(c,
           {"a=SNAME0+3:EAD,b=FNAME0+2:EAD,diff=0",
            "a=FNAME1+1:head,b=FNAME1+1:head,diff=0",
            "state getname=2 cmp=2 children=0"},
           {"BADPTR", "BADCB", "RwFrameForAllChildren[sink]"},
           "w130 findped offset alias nama",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "abHEAD");
               setFName(0, "xYEAD");
               setData(0, 0, 2, 0);
               queueFName(0, 1);
               call(side, F.frame[0], F.data[0]);
               setFName(1, "Shead");
               wr<void*>(F.data[0], 0x00, F.fname[1]);
               wr<void*>(F.data[0], 0x08, nullptr);
               queueFName(1);
               call(side, F.frame[0], F.data[0]);
           });
    // Frame null: cocok -> found ditimpa null;
    // tidak cocok -> ForAllChildren(null,SELF,data),
    // kembali frame (null); found lama -> null.
    script(c,
           {"GetFrameNodeName[sink](frame=null)",
            "RwFrameForAllChildren[sink](frame=null,cb=SELF,"
            "data=DATA0)",
            "found0=null", "state getname=3 cmp=3 children=2"},
           {"BADPTR", "BADCB"},
           "w130 findped frame null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xhead");
               setFName(1, "Xneck");
               setData(0, 0, 0, 2);
               queueFName(0);
               call(side, nullptr, F.data[0]);
               setData(0, 0, 0, 0);
               queueFName(1);
               call(side, nullptr, F.data[0]);
               setData(0, 0, 0, 2);
               queueFName(1);
               call(side, nullptr, F.data[0]);
           });
    // Berurutan DATA1/FRAME1: tidak cocok, cocok,
    // tidak cocok dengan found sisa panggilan cocok.
    script(c,
           {"data=DATA1", "found1=FRAME1", "kembali=FRAME1",
            "kembali=null", "state getname=3 cmp=3 children=2"},
           {"BADPTR", "BADCB"},
           "w130 findped berurutan state",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(1, "Sfoot");
               setFName(0, "Xneck");
               setFName(1, "YFOOT");
               setData(1, 1, 0, 0);
               queueFName(0);
               queueFName(1);
               queueFName(0);
               call(side, F.frame[1], F.data[1]);
               call(side, F.frame[1], F.data[1]);
               call(side, F.frame[1], F.data[1]);
           });
    // Diff ASCII lain + spasi/underscore/digit cocok.
    script(c,
           {"diff=-30", "a=SNAME0+1: a,b=FNAME0+1: A,diff=0",
            "a=SNAME0+1:_a-9,b=FNAME0+1:_A-9,diff=0",
            "state getname=3 cmp=3 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped diff ascii punct",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "S1!");
               setFName(0, "x1?");
               setData(0, 0, 0, 0);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
               setSName(0, "S a");
               setFName(0, "X A");
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
               setSName(0, "S_a-9");
               setFName(0, "x_A-9");
               wr<void*>(F.data[0], 0x08, nullptr);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
           });
    // Found sentinel: cocok menimpa, tidak cocok
    // kembali null, hasil children sentinel dibuang.
    script(c,
           {"found0=FRAME0", "found0=SENTINEL", "kembali=null",
            "state getname=2 cmp=2 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped found sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xhead");
               setFName(1, "Xneck");
               setData(0, 0, 0, 16);
               queueFName(0);
               call(side, F.frame[0], F.data[0]);
               setData(0, 0, 0, 16);
               queueFName(1);
               g_pre.sinkRetTag = 16;
               call(side, F.frame[0], F.data[0]);
           });
    // Mutasi GetFrameNodeName found=FRAME1, tidak
    // cocok: children tetap dipanggil, kembali null.
    script(c,
           {"mutasi(mode=11)", "found0=FRAME1", "kembali=null",
            "state getname=1 cmp=1 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped mutasi found getname",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xneck");
               setData(0, 0, 0, 0);
               queueFName(0);
               g_pre.mutateMode = 11;
               call(side, F.frame[0], F.data[0]);
           });
    // Mutasi GetFrameNodeName found=FRAME1, cocok:
    // found ditimpa FRAME0, children absen.
    script(c,
           {"mutasi(mode=11)", "found0=FRAME0", "kembali=null",
            "state getname=1 cmp=1 children=0"},
           {"BADPTR", "BADCB", "RwFrameForAllChildren[sink]"},
           "w130 findped mutasi found getname cocok",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "XHEAD");
               setData(0, 0, 0, 0);
               queueFName(0);
               g_pre.mutateMode = 11;
               call(side, F.frame[0], F.data[0]);
           });
    // Mutasi strcasecmp found=FRAME1 sesudah diff,
    // tidak cocok: kembali null.
    script(c,
           {"mutasi(mode=12)", "found0=FRAME1", "kembali=null",
            "state getname=1 cmp=1 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped mutasi found strcasecmp",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xneck");
               setData(0, 0, 0, 0);
               queueFName(0);
               g_pre.mutateMode = 12;
               call(side, F.frame[0], F.data[0]);
           });
    // Mutasi ForAllChildren found=FRAME1 (anak ketemu
    // tanpa traversal): baca-ulang -> kembali null.
    script(c,
           {"mutasi(mode=13)", "found0=FRAME1", "kembali=null",
            "state getname=1 cmp=1 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped mutasi found children",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xneck");
               setData(0, 0, 0, 0);
               queueFName(0);
               g_pre.mutateMode = 13;
               call(side, F.frame[0], F.data[0]);
           });
    // Mutasi ForAllChildren found=null menghapus found
    // lama FRAME1: baca-ulang -> kembali frame.
    script(c,
           {"mutasi(mode=14)", "found0=null", "kembali=FRAME0",
            "state getname=1 cmp=1 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped mutasi found children kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setFName(0, "Xneck");
               setData(0, 0, 0, 2);
               queueFName(0);
               g_pre.mutateMode = 14;
               call(side, F.frame[0], F.data[0]);
           });
    // Reentransi ForAllChildren: klaim bersarang
    // FRAME1/DATA1 cocok, found luar tetap null,
    // kembali FRAME0.
    script(c,
           {"mutasi(mode=15)", "reentransi-kembali=null",
            "found1=FRAME1", "found0=null", "kembali=FRAME0",
            "state getname=2 cmp=2 children=1"},
           {"BADPTR", "BADCB"},
           "w130 findped reentransi children",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setSName(1, "Sfoot");
               setFName(0, "Xneck");
               setFName(1, "YFOOT");
               setData(0, 0, 0, 0);
               setData(1, 1, 0, 0);
               queueFName(0);
               queueFName(1);
               g_pre.mutateMode = 15;
               call(side, F.frame[0], F.data[0]);
           });
    // Reentransi GetFrameNodeName: bersarang cocok
    // dulu (antrean nama pertama), luar kembali nama
    // kedua dan cocok.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali=null",
            "found1=FRAME1", "found0=FRAME0", "kembali=null",
            "state getname=2 cmp=2 children=0"},
           {"BADPTR", "BADCB", "RwFrameForAllChildren[sink]"},
           "w130 findped reentransi getname",
           [&](int side) {
               Fixture& F = g_fix[side];
               setSName(0, "Shead");
               setSName(1, "Sfoot");
               setFName(0, "Yfoot");
               setFName(1, "XHEAD");
               setData(0, 0, 0, 0);
               setData(1, 1, 0, 0);
               queueFName(0);
               queueFName(1);
               g_pre.mutateMode = 16;
               call(side, F.frame[0], F.data[0]);
           });
}

void runReduced(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar gate mati id=0: append 3 entri berurutan
    // termasuk material null, kembali atomic.
    script(c,
           {"CVisibilityPlugins::GetAtomicId[sink](atomic=ATOMIC0)",
            "_rpMaterialListAppendMaterial[sink](list=LIST,"
            "material=MAT0)",
            "material=MAT1", "material=null", "kembali=ATOMIC0",
            "state getname=0 cmp=0 children=0 getid=1 append=3"},
           {"BADPTR", "BADCB"},
           "w130 reduced dasar append tiga",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 3, {11, 12, 0});
               queueId(0);
               call(side, F.atomic[0], F.listObj);
           });
    // Gate bit13 menyala nilai nyata: 0x2000,
    // 0xFFFFFFFF, 0x2001, 0x80002000 -> append absen.
    script(c,
           {"kembali=ATOMIC0", "getid=4 append=0"},
           {"BADPTR", "BADCB", "AppendMaterial[sink]"},
           "w130 reduced gate bit13 menyala",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 3, {11, 12, 13});
               queueId(0x2000u);
               queueId(0xFFFFFFFFu);
               queueId(0x2001u);
               queueId(0x80002000u);
               for (int i = 0; i < 4; ++i)
                   call(side, F.atomic[0], F.listObj);
           });
    // Gate bit13 mati nilai nyata lain: 0x1FFF,
    // 0xFFFFDFFF, 0xDFFF -> append jalan.
    script(c,
           {"material=MAT2", "getid=3 append=3",
            "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w130 reduced gate bit13 mati nilai lain",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 1, {13});
               queueId(0x1FFFu);
               queueId(0xFFFFDFFFu);
               queueId(0xDFFFu);
               for (int i = 0; i < 3; ++i)
                   call(side, F.atomic[0], F.listObj);
           });
    // numMeshes 0 gate mati: append absen. Data null
    // diteruskan ke append apa adanya.
    script(c,
           {"list=null,material=MAT0", "getid=2 append=1",
            "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w130 reduced num nol data null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 0, {11});
               queueId(0);
               queueId(0);
               call(side, F.atomic[0], F.listObj);
               setMesh(0, 1, {11});
               call(side, F.atomic[0], nullptr);
           });
    // Entri sentinel/alias berulang + stride: append
    // urutan entri persis, lane pad entri diabaikan.
    script(c,
           {"material=SENTINEL", "material=MAT0",
            "entries0=SENTINEL,MAT0,MAT0", "getid=1 append=3"},
           {"BADPTR", "BADCB"},
           "w130 reduced entri sentinel alias",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 3, {16, 11, 11});
               queueId(0);
               g_pre.sinkRetTag = 15;
               call(side, F.atomic[0], F.listObj);
           });
    // ATOMIC1/GEOM1/MESH1 + data sentinel diteruskan.
    script(c,
           {"atomic=ATOMIC1", "list=SENTINEL,material=MAT3",
            "kembali=ATOMIC1", "getid=1 append=2"},
           {"BADPTR", "BADCB"},
           "w130 reduced atomic1 data sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(1, 2, {14, 11});
               queueId(0);
               call(side, F.atomic[1], ptrByTag(16));
           });
    // Berurutan: gate menyala lalu mati, numMeshes
    // diubah skrip antar panggilan 2 -> 1.
    script(c,
           {"getid=3 append=3", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w130 reduced berurutan gate num",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 2, {11, 12});
               queueId(0x2000u);
               queueId(0);
               queueId(0);
               call(side, F.atomic[0], F.listObj);
               call(side, F.atomic[0], F.listObj);
               setMesh(0, 1, {13});
               call(side, F.atomic[0], F.listObj);
           });
    // Mutasi AppendMaterial entri[2]=MAT3 sesudah
    // append pertama: append ketiga melihatnya.
    script(c,
           {"mutasi(mode=21)", "material=MAT3",
            "entries0=MAT0,MAT1,MAT3", "getid=1 append=3"},
           {"BADPTR", "BADCB", "material=MAT2"},
           "w130 reduced mutasi entri append",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 3, {11, 12, 13});
               queueId(0);
               g_pre.mutateMode = 21;
               call(side, F.atomic[0], F.listObj);
           });
    // Reentransi AppendMaterial: bersarang ATOMIC1
    // append MAT2, luar lanjut MAT1.
    script(c,
           {"mutasi(mode=22)", "reentransi-kembali=ATOMIC1",
            "material=MAT2", "material=MAT1",
            "getid=2 append=3", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w130 reduced reentransi append",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 2, {11, 12});
               setMesh(1, 1, {13});
               queueId(0);
               queueId(0);
               g_pre.mutateMode = 22;
               call(side, F.atomic[0], F.listObj);
           });
    // Reentransi GetAtomicId: bersarang ATOMIC1 gate
    // menyala (antrean id pertama), luar id kedua
    // gate mati append jalan.
    script(c,
           {"mutasi(mode=23)", "reentransi-kembali=ATOMIC1",
            "material=MAT0", "getid=2 append=1",
            "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "material=MAT3"},
           "w130 reduced reentransi getid",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 1, {11});
               setMesh(1, 1, {14});
               queueId(0x2000u); // bersarang
               queueId(0);       // luar
               g_pre.mutateMode = 23;
               call(side, F.atomic[0], F.listObj);
           });
    // Mutasi GetAtomicId byte listObj: append tetap
    // list sama, hash state berubah sama kedua sisi.
    script(c,
           {"mutasi(mode=25)", "list=LIST,material=MAT0",
            "getid=1 append=1", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w130 reduced mutasi list getid",
           [&](int side) {
               Fixture& F = g_fix[side];
               setMesh(0, 1, {11});
               queueId(0);
               g_pre.mutateMode = 25;
               call(side, F.atomic[0], F.listObj);
           });
}

} // namespace wave130

// ------------------------------------------------------------- case
DT_TEST(wave130, w130_findpedframe,
        "_Z22FindPedFrameFromNameCBP7RwFramePv") {
    using namespace wave130;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runFindPed(c, fn);
}
DT_TEST(wave130, w130_reducedmat,
        "_ZL24UseReducedMaterialListCBP8RpAtomicPv") {
    using namespace wave130;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runReduced(c, fn);
}
