// Differential A/B wave 133: gelombang FIX SOURCE +
// adapter. Fix rev (VehicleModelInfo.cpp, di luar file
// ini): HideDamaged refetch GetFrameNodeName sebelum
// strstr(name,"_ok") seperti orig + lima label asm
// callback dibetulkan ke mangle orig. Sesudah fix,
// kandidat wave132 yang gugur kini diambil:
// CVehicleModelInfo::SetAtomicRendererCB_BigVehicle
// 212 byte 0x45F63C + SetAtomicRendererCB_Train 212
// byte 0x45F884 (TU ModelInfo/VehicleModelInfo.cpp)
// = 2 simbol, 424 byte, 2 badan, 2 case. HEAD 4fdfd5a
// (wave132), verified 12.636/18.265 (69,18%),
// cases 15.301.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.363 baris / 1.339 nama unik /
// 894.392 byte, semuanya `reversed`; sesudah file ini
// 1.361 / 1.337 / 893.968, cases 15.301 -> 15.303.
// Rekonsiliasi: klaim DT_TEST menutup 16.902 baris
// (12.636 verified + 4.266 reversed menunggu lulus
// perangkat); sesudah file ini 16.904 (12.636 +
// 4.268). Models 25/6.136 -> 23/5.712. Kantong
// wave92-132 tuntas per simbol diambil.
//
// Bukti dua temuan wave132 + fix (TERAMATI disasm
// libGTASA.so ab39a4ce di samptest + source rev +
// kompilasi NDK clang -O2 -fPIC TU rev sebelum/
// sesudah fix; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini):
// 1. Refetch HideDamaged: orig HideDamagedAtomicCB
//    0x45F358 ldr x20,[x19,#8], bl PLT 0x220FD0
//    GetFrameNodeName (JUMP_SLOT 0x841898
//    _Z16GetFrameNodeNameP7RwFrame), strstr "_dam"
//    (literal 0x745BD6, PLT 0x21D0F0, JUMP_SLOT
//    0x83F928 strstr@LIBC) cbz -> 0x45F390 mov
//    x0,x20, bl GetFrameNodeName LAGI, strstr "_ok"
//    (literal 0x745DED). Ekor yang sama persis di
//    BigVehicle 0x45F6B0.. (refetch 0x45F6D8) dan
//    Train 0x45F8F8.. (refetch 0x45F920), frame
//    disimpan x20. Rev sebelum fix mengambil nama
//    SEKALI (kompilasi: satu CALL26 GetFrameNodeName
//    di ekor, x20=nama dipakai dua strstr). Fix:
//    frame dimuat sekali, GetFrameNodeName(frame)
//    per strstr; kompilasi sesudah fix badan
//    BigVehicle/Train/HideDamagedAtomicCB 212/212/
//    108 byte, jadwal instruksi identik orig modulo
//    prolog (ldr x20,[x19,#8] sesudah
//    SetAtomicRenderCallback, dua CALL26
//    GetFrameNodeName jalur bukan-_dam, frame tidak
//    dimuat ulang dari lane untuk refetch).
//    Divergensi yang sama di oracle w58_hide_damaged
//    ikut sembuh di sisi rev; oracle wave58 BELUM
//    di-run ulang (simbolnya tetap reversed, tidak
//    diklaim ulang di sini).
// 2. Label asm callback: rev sebelum fix
//    42RenderVehicleReallyLowDetailCB_BigVehicle/
//    41RenderVehicleHiDetailAlphaCB_BigVehicle/
//    36RenderVehicleHiDetailCB_BigVehicle/
//    29RenderTrainHiDetailAlphaCB/24RenderTrainHi
//    DetailCB (relokasi ADR_GOT_PAGE nama-nama itu,
//    tak terdefinisi di mana pun -> stub gen_stubs),
//    orig/ledger/definisi VisibilityPlugins.cpp
//    41/39/34/26/21 (GOT orig 0x850450->0x6FAD34,
//    0x850CE0->0x6FAE80, 0x851940->0x6FAD7C,
//    0x84CE68->0x6FAB20, 0x84F570->0x6FA9FC).
//    Fix lima label persis mangle orig; relokasi TU
//    rev sesudah fix nama 41/39/34/26/21 dan cocok
//    definisi T VisibilityPlugins.cpp (kompilasi
//    kedua TU), jadi ref mengikat definisi, bukan
//    stub. Setup case ini mewajibkan slot GOT
//    rev_<mangle benar> di libdtrev: label salah
//    lama akan gagal setup eksplisit.
// Sisa label asm salah di TU yang sama TIDAK
// disentuh gelombang ini (di luar lima yang
// diperintahkan): 25RenderVehicleHiDetailCB (orig
// 23), 30RenderVehicleHiDetailAlphaCB (28),
// 31RenderVehicleReallyLowDetailCB (30),
// 31RenderVehicleHiDetailCB_Boat (28),
// 36RenderVehicleHiDetailAlphaCB_Boat (33),
// 31RenderVehicleLoDetailCB_Boat (28) -- menghalangi
// klaim jujur SetAtomicRendererCB 240 0x45F41C /
// SetAtomicRendererCB_Boat 244 0x45F710 sampai
// dibetulkan; kandidat source berikutnya.
//
// Kenapa jujur, bukan traversal/gate murni: kedua
// klaim dipanggil literal langsung, seluruh badan
// teramati persis di sink GOT kedua DSO + state
// fabrikasi. Badan (identik kedua klaim kecuali
// callback alpha/hi): frame=*(atomic+0x08),
// name=GetFrameNodeName(frame), strstr(name,"_vlo")
// (literal 0x74591D) bukan-null -> callback
// RenderVehicleReallyLowDetailCB_BigVehicle (kedua
// klaim). Null -> HasAlpha inline: byte stack
// hasAlpha=0, RpGeometryForAllMaterials(
// *(atomic+0x30) geometry, HasAlphaMaterialCB
// (GOT orig 0x850560 -> 0x45F400), &hasAlpha),
// ldrb hasAlpha cbz -> callback hi (BigVehicle/
// Train), selain itu callback alpha. Tepat satu
// CVisibilityPlugins::SetAtomicRenderCallback
// (atomic,callback). Ekor HideDamaged: frame
// dimuat ULANG dari *(atomic+0x08) sesudah sink
// itu, GetFrameNodeName(frame), strstr "_dam"
// bukan-null -> *(atomic+0x02)=0 lalu
// CVisibilityPlugins::SetAtomicFlag(atomic,2);
// null -> GetFrameNodeName(frame tersimpan) LAGI
// (refetch teramati log: getname=3 total jalur
// bukan-_dam, 2 jalur _dam), strstr "_ok"
// bukan-null -> SetAtomicFlag(atomic,1). Selalu
// kembali atomic, data tidak dideref, hasil
// ForAllMaterials dibuang. Perekam strstr model
// persis (offset hasil/null dilog, literal
// terbukti); perekam ForAllMaterials membaca byte
// awal *data (bukti init 0) lalu menulis byte
// alpha preset; perekam SetAtomicFlag melog byte
// atomic+0x02 saat dipanggil (bukti urutan
// zeroing). Alamat callback ditag hanya bila sama
// persis nilai slot GOT alamat callback sisi itu
// (slot sengaja tidak dipatch), alamat salah =
// BADCB. Perilaku seberang sink (node-name plugin,
// traversal material sungguhan, isi
// HasAlphaMaterialCB, render callback, plugin
// flag) tidak diklaim.
//
// Bukti badan orig (TERAMATI, alamat+ukuran sama
// ledger): BigVehicle 0x45F63C/Train 0x45F884:
// ldr x0,[x19,#8], bl GetFrameNodeName, literal
// "_vlo", bl strstr, cbz -> strb wzr,[sp,#0xc],
// ldr x0,[x19,#0x30], GOT HasAlphaMaterialCB,
// add x2,sp,#0xc, bl PLT 0x227C90
// RpGeometryForAllMaterials (JUMP_SLOT 0x844EF8
// _Z25RpGeometryForAllMaterialsP10RpGeometryPFP10
// RpMaterialS2_PvES3_), ldrb w8,[sp,#0xc], cbz ->
// GOT hi, selain itu GOT alpha; jalur _vlo GOT
// reallylow; bl PLT 0x22B420 SetAtomicRender
// Callback (JUMP_SLOT 0x846AC0 _ZN18CVisibility
// Plugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_
// S1_E); ekor HideDamaged di atas, bl PLT 0x21A940
// SetAtomicFlag (JUMP_SLOT 0x83E550
// _ZN18CVisibilityPlugins13SetAtomicFlagEP8Rp
// Atomict, w1=2/1), kembali atomic. Rev sesudah
// fix sama persis modulo prolog (212 byte kedua
// badan): CALL26 lima sink, ADR_GOT_PAGE enam
// alamat callback (reallylow/alpha/hi BigVehicle,
// alpha/hi Train, HasAlphaMaterialCB), csel
// alpha/hi dari byte hasAlpha, strb zeroing
// atomic+2 sebelum SetAtomicFlag(2). Tanpa helper
// inline/direct-bl selain lane mentah
// AtomicFrame/AtomicGeometry/AtomicObjectFlags +
// HasAlpha/HideDamaged ter-inline penuh. Tidak ada
// divergensi jadwal/reload yang perlu dinyatakan:
// urutan muat lane terhadap sink identik kedua
// sisi (frame ekor sesudah SetAtomicRender
// Callback, frame refetch dari register tersimpan,
// geometry sebelum ForAllMaterials).
// Rev klaim: definisi global tunggal
// VehicleModelInfo.cpp -> rev__ZN17...; tidak ada
// duplikat nama qualified/pairAt. Sink terdefinisi
// di libdtrev (GetFrameNodeName, RpGeometryForAll
// Materials, SetAtomicRenderCallback, SetAtomic
// Flag, enam callback) jadi slot rev bernama
// rev_ + mangled; strstr nama polos libc; nama
// polos sisi rev ikut dicoba untuk sink panggilan.
// Setup gagal eksplisit bila ekspor rev_ klaim,
// orig bukan base+alamat ledger persis (origFn
// nama global, terverifikasi dynsym T di alamat
// ledger), slot GOT sink panggilan hilang di salah
// satu DSO (orig tepat 1 JUMP_SLOT per sink di
// atas; strstr semua slot bernama itu di kedua DSO
// dipatch ke perekam model dan dipulihkan sesudah
// case, kode lain yang memakai slot itu tidak
// jalan selama case), atau slot alamat callback
// wajib hilang/nilai beda/null (rev wajib nama
// rev_, orig wajib base+alamat ledger callback;
// slot alamat SENGAJA tidak dipatch). Tidak ada
// global fabrikasi.
//
// Fabrikasi per sisi: atomic[2] 0x80 (byte flags
// +0x02 preset 0xA5, lane frame +0x08, lane
// geometry +0x30), frame[2] 0x40, geometry[2] 0x40,
// name[6][32], dataObj 0x30; seed pola sama kedua
// sisi, oracle log+state persis (hash lane
// penunjuk dimask, tag lane/flags dilog terpisah)
// + model-check hadir/absen per skrip. Perekam
// GetFrameNodeName kembali antrean buffer nama
// preset (habis = NAME0); ForAllMaterials menulis
// byte alpha antrean preset (habis = 0) dan
// kembali penunjuk preset yang dibuang klaim.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 GetFrameNodeName
// pertama mengganti lane frame ATOMIC0=FRAME1
// (argumen pertama tetap FRAME0, ekor memuat ulang
// FRAME1); 12 SetAtomicRenderCallback mengganti
// lane frame ATOMIC0=FRAME1 (ekor sesudah sink);
// 13 GetFrameNodeName ekor pertama (panggilan ke-2)
// mengganti lane frame ATOMIC0=FRAME1 (refetch
// tetap frame tersimpan FRAME0); 14 strstr "_dam"
// (panggilan ke-2) mengganti isi NAME2 jadi
// "mut_ok" (buffer refetch dibaca segar); 15
// SetAtomicFlag menimpa byte flags ATOMIC0=0x5A
// sesudah zeroing _dam; 16 RpGeometryForAll
// Materials reentransi klaim bersarang ATOMIC1;
// 17 GetFrameNodeName pertama reentransi ATOMIC1
// (antrean nama: dalam dulu, luar sesudahnya); 18
// strstr pertama reentransi ATOMIC1; 19
// SetAtomicRenderCallback reentransi ATOMIC1; 20
// RpGeometryForAllMaterials mengganti lane
// geometry ATOMIC0=GEO1 (lane tidak dibaca ulang).
// Jadwal/reload/gate lain tidak diskrip; preset
// sink hanya penunjuk/byte/nama fabrikasi yang
// dibuang/dibaca klaim apa adanya.
//
// Yang ditolak gelombang ini: orkestrasi
// SetRenderPipelines 124 0x45E334 /
// SetAtomicRenderCallbacks 140 0x45E2A8 /
// SetCarCustomPlate 140 0x45EC44 (orkestrasi/gate
// clump), traversal carplate SetCustomCarPlateCB
// 56 / SetCustomCarPlateAfterUpgradeCB 52
// (traversal murni), ReduceMaterialsInVehicle 344 /
// FindEditableMaterialList 344 (orkestrasi
// traversal + global), Im2DRenderQuad 120
// (RwIm2D hindari), CShadowCamera D1/D2 alias
// (dtor hindari), DrawBorderAroundTexture 8 (gate
// stub), HideDamagedAtomicCB 108 (sudah diklaim
// wave58, tidak diklaim ulang; oracle-nya dinilai
// ulang integrator sesudah fix), dan sisa daftar
// hindari wave39-132 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl/basprigl, RQES2Texture/Shader sebagai
// klaim, CGlass/C3dMarkers/CMirrors, im3dpipe
// sebagai klaim, callback traversal Clump/Ped/
// Models lain, CustomBuilding renderer gate,
// RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel,
// CFileLoader, CAEAudioHardware sebagai klaim,
// p2core, MP3Bank, AEStream, ColStore/IplStore,
// Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/
// InteriorOffice, Main/Entity/Renderer/World,
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/
// Audio/Radio, LoadPathSplines, CWeapon/CShadows/
// CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay,
// DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen,
// CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker, DrawBorderAroundTexture/
// GetShadowRwTexture, StalacAlloc/textureCompare,
// CSpecialFX::Render/Render2DFXs, CCoronas
// reflections, CUserDisplay::Process,
// CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants sebagai klaim, ES2BindActive
// Textures, customCarPipelineSetupAtomicCB,
// IdleThread/Render_BeforeClouds, RxHeapGetGlobal
// Heap, RwRasterSetKeepCPU, ResetBlend/
// InvalidateRState, PerformanceWarning,
// Breakable*, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render,
// CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-132 tuntas per simbol diambil).
// Kandidat berikutnya: SetAtomicRendererCB_
// RealHeli 304 0x45F50C (label callback heli
// 22/26 sudah benar + HideDamaged kini benar;
// sink strcmp moving_rotor + saudara
// SetAtomicRendererCB sebagai direct-bl? dinilai
// dulu -- badan memanggil SetAtomicRendererCB
// langsung, bukan sink GOT, jadi mungkin belum
// jujur sampai label saudara dibetulkan), sesudah
// fix enam label asm sisa: SetAtomicRendererCB
// 240 0x45F41C dan/atau SetAtomicRendererCB_Boat
// 244 0x45F710 (pola file ini); SetRenderPipelines
// /SetAtomicRenderCallbacks/SetCarCustomPlate
// orkestrasi, jangan paksa; traversal 56/52 tetap
// ditolak. Simbol besar berikut tetap keluarga
// hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::Process
// 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: atomic null (deref lane frame tanpa
// guard), name null dari GetFrameNodeName
// (argumen strstr null, perekam tidak meniru crash
// libc), isi seberang sink tidak diklaim. Lane
// frame/geometry null/SENTINEL diteruskan ke sink
// apa adanya (diskrip; klaim tidak menderefnya).
// Slot GOT/alamat callback di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit bila
// hilang/nilai bukan fn), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip jadi
// tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w133_bigvehicle CVehicleModelInfo::
//                   SetAtomicRendererCB_BigVehicle
//                   0x45F63C
//   w133_train      CVehicleModelInfo::
//                   SetAtomicRendererCB_Train
//                   0x45F884
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis; oracle
// w58_hide_damaged belum di-run ulang sesudah fix
// HideDamaged. Integrator: regen cases.inc/
// ledger.inc lewat device-test/tools/
// gen_includes.py; case yang lulus menaikkan tepat
// simbol daftarnya.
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

namespace wave133 {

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
std::string hex8(uint32_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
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
    alignas(8) unsigned char atomic[2][0x80];
    alignas(8) unsigned char frame[2][0x40];
    alignas(8) unsigned char geometry[2][0x40];
    alignas(8) char name[6][32];
    alignas(8) unsigned char dataObj[0x30];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0; // 0 BigVehicle, 1 Train
void* g_claimFn[2] = {nullptr, nullptr};
// Nilai slot GOT alamat callback per sisi:
// 0 REALLYLOW_BIG, 1 ALPHA_BIG, 2 HI_BIG,
// 3 ALPHA_TRAIN, 4 HI_TRAIN, 5 HASALPHA.
void* g_cbAddr[2][6] = {};
const char* kCbTag[6] = {"REALLYLOW_BIG", "ALPHA_BIG", "HI_BIG",
                         "ALPHA_TRAIN",   "HI_TRAIN",  "HASALPHA"};

// tag: 0 null, 1/2 ATOMIC, 3/4 FRAME, 5/6 GEO,
// 7 DATA, 8 SENTINEL
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.atomic[0];
    case 2: return F.atomic[1];
    case 3: return F.frame[0];
    case 4: return F.frame[1];
    case 5: return F.geometry[0];
    case 6: return F.geometry[1];
    case 7: return F.dataObj;
    case 8: return reinterpret_cast<void*>(uintptr_t(0x1000));
    default: return nullptr;
    }
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x1000)))
        return "SENTINEL";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
        if (p == F.frame[i]) return "FRAME" + num(i);
        if (p == F.geometry[i]) return "GEO" + num(i);
    }
    if (p == F.dataObj) return "DATA";
    return "BADPTR";
}
std::string tagNamePtr(const char* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 6; ++i)
        if (p >= F.name[i] && p < F.name[i] + 32)
            return "NAME" + num(i) + "+" + num(p - F.name[i]);
    return "BADPTR";
}
std::string tagCb(const void* p) {
    if (!p) return "null";
    for (int k = 0; k < 6; ++k)
        if (p == g_cbAddr[g_side][k]) return kCbTag[k];
    return "BADCB";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int nameIdx[16] = {};
    int nameLen = 0;
    int namePos = 0;
    uint32_t alphaQueue[8] = {};
    int alphaLen = 0;
    int alphaPos = 0;
    int forallRetTag = 0; // hasil ForAll (dibuang klaim)
};
Preset g_pre;
int g_getNameCount = 0, g_strstrCount = 0, g_forallCount = 0;
int g_setCbCount = 0, g_setFlagCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.atomic[i], 0x60 + i, sizeof F.atomic[i]);
        F.atomic[i][0x02] = 0xA5; // byte flags preset
        wr<void*>(F.atomic[i], 0x08, F.frame[i]);
        wr<void*>(F.atomic[i], 0x30, F.geometry[i]);
        std::memset(F.frame[i], 0x70 + i, sizeof F.frame[i]);
        std::memset(F.geometry[i], 0x80 + i,
                    sizeof F.geometry[i]);
    }
    for (int i = 0; i < 6; ++i)
        std::memset(F.name[i], 0, sizeof F.name[i]);
    std::memset(F.dataObj, 0x77, sizeof F.dataObj);
}
void setName(int idx, const char* s) {
    std::strncpy(g_fix[g_side].name[idx], s, 31);
}
void queueName(int idx) {
    if (g_pre.nameLen < 16) g_pre.nameIdx[g_pre.nameLen++] = idx;
}
void queueAlpha(uint32_t v) {
    if (g_pre.alphaLen < 8) g_pre.alphaQueue[g_pre.alphaLen++] = v;
}
void setFrameLane(int atomicIdx, int tag) {
    wr<void*>(g_fix[g_side].atomic[atomicIdx], 0x08, ptrByTag(tag));
}
void setGeoLane(int atomicIdx, int tag) {
    wr<void*>(g_fix[g_side].atomic[atomicIdx], 0x30, ptrByTag(tag));
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state getname=" + num(g_getNameCount) +
        " strstr=" + num(g_strstrCount) +
        " forall=" + num(g_forallCount) +
        " setcb=" + num(g_setCbCount) +
        " setflag=" + num(g_setFlagCount) +
        " flags0=" + hex8(F.atomic[0][0x02]) +
        " flags1=" + hex8(F.atomic[1][0x02]) +
        " frame0=" + tagPtr(rd<void*>(F.atomic[0], 0x08)) +
        " frame1=" + tagPtr(rd<void*>(F.atomic[1], 0x08)) +
        " geo0=" + tagPtr(rd<void*>(F.atomic[0], 0x30)) +
        " geo1=" + tagPtr(rd<void*>(F.atomic[1], 0x30)) +
        " hash=" + hashMasked(F.atomic[0], {0x08, 0x30}) + "/" +
        hashMasked(F.atomic[1], {0x08, 0x30}) + "/" +
        hashBytes(F.frame[0], sizeof F.frame[0]) + "/" +
        hashBytes(F.frame[1], sizeof F.frame[1]) + "/" +
        hashBytes(F.geometry[0], sizeof F.geometry[0]) + "/" +
        hashBytes(F.geometry[1], sizeof F.geometry[1]));
}

// ------------------------------------------------------------ recorders
// Mode mutasi (sekali per skrip, lihat header):
// 11 GetFrameNodeName ke-1: lane frame ATOMIC0=FRAME1
// 12 SetAtomicRenderCallback: lane frame=FRAME1
// 13 GetFrameNodeName ke-2: lane frame=FRAME1
// 14 strstr ke-2: isi NAME2="mut_ok"
// 15 SetAtomicFlag: byte flags ATOMIC0=0x5A
// 16 ForAllMaterials: reentransi ATOMIC1
// 17 GetFrameNodeName ke-1: reentransi ATOMIC1
// 18 strstr ke-1: reentransi ATOMIC1
// 19 SetAtomicRenderCallback: reentransi ATOMIC1
// 20 ForAllMaterials: lane geometry ATOMIC0=GEO1
void callClaimNested();
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11 || atMode == 12 || atMode == 13) {
        wr<void*>(F.atomic[0], 0x08, ptrByTag(4));
    } else if (atMode == 14) {
        std::strncpy(F.name[2], "mut_ok", 31);
    } else if (atMode == 15) {
        F.atomic[0][0x02] = 0x5A;
    } else if (atMode == 16 || atMode == 17 || atMode == 18 ||
               atMode == 19) {
        callClaimNested();
    } else if (atMode == 20) {
        wr<void*>(F.atomic[0], 0x30, ptrByTag(6));
    }
}
void callClaimNested() {
    Fixture& F = g_fix[g_side];
    void* inner = reinterpret_cast<void* (*)(void*, void*)>(
        g_claimFn[g_side])(F.atomic[1], F.dataObj);
    out("reentransi-kembali=" + tagPtr(inner));
}
const char* rec_GetFrameNodeName(void* frame) {
    ++g_getNameCount;
    out("GetFrameNodeName[sink](frame=" + tagPtr(frame) + ")");
    if (g_getNameCount == 1) {
        maybeMutate(11);
        maybeMutate(17);
    }
    if (g_getNameCount == 2) maybeMutate(13);
    int idx = 0;
    if (g_pre.namePos < g_pre.nameLen)
        idx = g_pre.nameIdx[g_pre.namePos++];
    return g_fix[g_side].name[idx];
}
const char* rec_Strstr(const char* a, const char* b) {
    ++g_strstrCount;
    // Model strstr persis: offset kemunculan pertama
    // atau null.
    const char* hit = std::strstr(a, b);
    out("strstr[sink](a=" + tagNamePtr(a) + ":" + std::string(a) +
        ",b=" + std::string(b) +
        ",off=" + (hit ? num(hit - a) : std::string("-1")) + ")");
    if (g_strstrCount == 1) maybeMutate(18);
    if (g_strstrCount == 2) maybeMutate(14);
    return hit;
}
void* rec_ForAllMaterials(void* geometry, void* cb, void* data) {
    ++g_forallCount;
    unsigned char* byte = static_cast<unsigned char*>(data);
    out("RpGeometryForAllMaterials[sink](geometry=" +
        tagPtr(geometry) + ",cb=" + tagCb(cb) +
        ",dataInit=" + hex8(*byte) + ")");
    maybeMutate(16);
    maybeMutate(20);
    *byte = (unsigned char)(g_pre.alphaPos < g_pre.alphaLen
                                ? g_pre.alphaQueue[g_pre.alphaPos++]
                                : 0);
    return ptrByTag(g_pre.forallRetTag);
}
void rec_SetRenderCallback(void* atomic, void* cb) {
    ++g_setCbCount;
    out("CVisibilityPlugins::SetAtomicRenderCallback[sink]"
        "(atomic=" +
        tagPtr(atomic) + ",cb=" + tagCb(cb) + ")");
    maybeMutate(12);
    maybeMutate(19);
}
void rec_SetAtomicFlag(void* atomic, uint32_t flag) {
    ++g_setFlagCount;
    unsigned char flags =
        static_cast<unsigned char*>(atomic)[0x02];
    out("CVisibilityPlugins::SetAtomicFlag[sink](atomic=" +
        tagPtr(atomic) + ",flag=" + num(flag & 0xFFFFu) +
        ",flagsByte=" + hex8(flags) + ")");
    maybeMutate(15);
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
        which == 0
            ? "_ZN17CVehicleModelInfo30SetAtomicRendererCB_"
              "BigVehicleEP8RpAtomicPv"
            : "_ZN17CVehicleModelInfo25SetAtomicRendererCB_"
              "TrainEP8RpAtomicPv";
    const unsigned addr = which == 0 ? 0x45F63Cu : 0x45F884u;
    fn[0] = c.origFn(mangled);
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
            "w133 orig base+alamat ledger");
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
    patchBoth("_Z16GetFrameNodeNameP7RwFrame",
              reinterpret_cast<void*>(&rec_GetFrameNodeName),
              "w133 slot GOT GetFrameNodeName");
    patchBoth("strstr", reinterpret_cast<void*>(&rec_Strstr),
              "w133 slot GOT strstr");
    patchBoth("_Z25RpGeometryForAllMaterialsP10RpGeometry"
              "PFP10RpMaterialS2_PvES3_",
              reinterpret_cast<void*>(&rec_ForAllMaterials),
              "w133 slot GOT RpGeometryForAllMaterials");
    patchBoth("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
              "EP8RpAtomicPFS1_S1_E",
              reinterpret_cast<void*>(&rec_SetRenderCallback),
              "w133 slot GOT SetAtomicRenderCallback");
    patchBoth("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict",
              reinterpret_cast<void*>(&rec_SetAtomicFlag),
              "w133 slot GOT SetAtomicFlag");
    // Slot alamat callback: wajib >=1 per DSO per
    // callback (rev wajib nama rev_ mangle BENAR --
    // label asm salah lama gagal di sini), semua
    // nilai sama bukan-null, orig base+alamat ledger,
    // SENGAJA tidak dipatch.
    const char* cbName[6] = {
        "_ZN18CVisibilityPlugins41RenderVehicleReallyLow"
        "DetailCB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins39RenderVehicleHiDetail"
        "AlphaCB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins34RenderVehicleHiDetail"
        "CB_BigVehicleEP8RpAtomic",
        "_ZN18CVisibilityPlugins26RenderTrainHiDetail"
        "AlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins21RenderTrainHiDetail"
        "CBEP8RpAtomic",
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCB"
        "EP10RpMaterialPv"};
    const unsigned cbAddr[6] = {0x6FAD34u, 0x6FAE80u, 0x6FAD7Cu,
                                0x6FAB20u, 0x6FA9FCu, 0x45F400u};
    for (int side = 0; side < 2; ++side) {
        for (int k = 0; k < 6; ++k) {
            std::string name =
                side ? std::string("rev_") + cbName[k] : cbName[k];
            std::vector<void**> slots =
                findGotSlots(fn[side], name.c_str());
            bool good = !slots.empty();
            void* value = good ? *slots[0] : nullptr;
            for (void** slot : slots)
                if (*slot != value || !*slot) good = false;
            if (side == 0 &&
                value != reinterpret_cast<void*>(base + cbAddr[k]))
                good = false;
            c.check(good, "w133 slot GOT alamat callback");
            if (!good) ok = false;
            g_cbAddr[side][k] = value;
        }
    }
    c.check(ok, which == 0 ? "w133 GOT patch bigvehicle"
                           : "w133 GOT patch train");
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
        g_getNameCount = g_strstrCount = g_forallCount = 0;
        g_setCbCount = g_setFlagCount = 0;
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

void runClaim(dt::Ctx& c, void* fn[2]) {
    const std::string alphaCb =
        g_which == 0 ? "ALPHA_BIG" : "ALPHA_TRAIN";
    const std::string hiCb = g_which == 0 ? "HI_BIG" : "HI_TRAIN";
    const std::string pfx = g_which == 0 ? "w133 big" : "w133 train";
    auto call = [&](int side, int atomicIdx, void* data) {
        Fixture& F = g_fix[side];
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(F.atomic[atomicIdx], data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    auto dataOf = [&](int side) -> void* {
        return g_fix[side].dataObj;
    };
    // _vlo + _dam: reallylow, forall absen, getname=2,
    // flags dizeroing, flag=2.
    script(c,
           {"strstr[sink](a=NAME0+0:wheel_vlo,b=_vlo,off=5)",
            "cb=REALLYLOW_BIG",
            "strstr[sink](a=NAME1+0:door_dam,b=_dam,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=2,"
            "flagsByte=00)",
            "getname=2 strstr=2 forall=0 setcb=1 setflag=1",
            "flags0=00", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]",
            "b=_ok"},
           (pfx + " vlo dam").c_str(),
           [&](int side) {
               setName(0, "wheel_vlo");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // _vlo + bukan-_dam + _ok: REFETCH getname=3,
    // flag=1, flags utuh.
    script(c,
           {"cb=REALLYLOW_BIG",
            "strstr[sink](a=NAME1+0:door,b=_dam,off=-1)",
            "strstr[sink](a=NAME2+0:door_ok,b=_ok,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=1,"
            "flagsByte=a5)",
            "getname=3 strstr=3 forall=0 setcb=1 setflag=1",
            "flags0=a5"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]"},
           (pfx + " vlo ok refetch").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Bukan _vlo, alpha=1, ekor plain refetch tanpa
    // _ok: alpha cb, setflag absen.
    script(c,
           {"RpGeometryForAllMaterials[sink](geometry=GEO0,"
            "cb=HASALPHA,dataInit=00)",
            "cb=" + alphaCb, "getname=3 strstr=3 forall=1",
            "setflag=0", "flags0=a5"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           (pfx + " alpha plain refetch").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door2");
               queueName(0);
               queueName(1);
               queueName(2);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // Bukan _vlo, alpha=0, _dam: hi cb, flag=2.
    script(c,
           {"cb=" + hiCb, "forall=1", "getname=2",
            "flag=2,flagsByte=00", "flags0=00"},
           {"BADPTR", "BADCB", "b=_ok"},
           (pfx + " hi dam").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Byte alpha 2 dan 0x80 sama-sama bukan-nol:
    // alpha cb dua kali.
    script(c,
           {"forall=2", "setcb=2", "getname=6"},
           {"BADPTR", "BADCB", "cb=" + hiCb, "SetAtomicFlag[sink]"},
           (pfx + " alpha byte 2/80").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0);
               queueName(1);
               queueName(1);
               queueName(0);
               queueName(1);
               queueName(1);
               queueAlpha(2);
               queueAlpha(0x80);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
    // Nama memuat _vlo+_dam+_ok: _dam menang, tanpa
    // refetch/_ok.
    script(c,
           {"cb=REALLYLOW_BIG", "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok",
            "RpGeometryForAllMaterials[sink]"},
           (pfx + " vlo dam ok satu nama").c_str(),
           [&](int side) {
               setName(0, "a_vlo_dam_ok");
               queueName(0);
               queueName(0);
               call(side, 0, dataOf(side));
           });
    // _ok sebelum _dam di nama ekor: probe _dam tetap
    // kena, flag=2, tanpa refetch.
    script(c,
           {"strstr[sink](a=NAME1+0:x_ok_dam,b=_dam,off=4)",
            "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok"},
           (pfx + " ok sebelum dam").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_ok_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // Nama kosong: hi cb, refetch, tanpa flag.
    script(c,
           {"cb=" + hiCb, "getname=3 strstr=3", "setflag=0"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           (pfx + " nama kosong").c_str(),
           [&](int side) {
               queueName(0);
               queueName(0);
               queueName(0);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // _vlo/_ok persis di awal nama.
    script(c,
           {"b=_vlo,off=0", "b=_ok,off=0", "flag=1",
            "cb=REALLYLOW_BIG"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]"},
           (pfx + " vlo ok persis").c_str(),
           [&](int side) {
               setName(0, "_vlo");
               setName(1, "door");
               setName(2, "_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Near-miss tanpa underscore: semua probe -1.
    script(c,
           {"cb=" + hiCb, "getname=3", "setflag=0"},
           {"BADPTR", "BADCB", "off=0", "off=1", "off=2",
            "SetAtomicFlag[sink]"},
           (pfx + " near miss").c_str(),
           [&](int side) {
               setName(0, "xvlo");
               setName(1, "x_da");
               setName(2, "x_o");
               queueName(0);
               queueName(1);
               queueName(2);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Data DATA/null/SENTINEL tidak dideref: tiga
    // panggilan _vlo+_dam identik.
    script(c,
           {"getname=6 strstr=6 forall=0 setcb=3 setflag=3"},
           {"BADPTR", "BADCB"},
           (pfx + " data variasi").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               for (int i = 0; i < 3; ++i) {
                   queueName(0);
                   queueName(1);
               }
               call(side, 0, dataOf(side));
               call(side, 0, nullptr);
               call(side, 0, ptrByTag(8));
           });
    // ATOMIC1/FRAME1/GEO1, alpha=1, _ok.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME1)",
            "geometry=GEO1", "cb=" + alphaCb,
            "SetAtomicFlag[sink](atomic=ATOMIC1,flag=1",
            "kembali=ATOMIC1", "flags1=a5"},
           {"BADPTR", "BADCB"},
           (pfx + " atomic1 alpha ok").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               queueAlpha(1);
               call(side, 1, dataOf(side));
           });
    // Lane geometry SENTINEL/null diteruskan ForAll.
    script(c,
           {"geometry=SENTINEL", "geometry=null", "forall=2"},
           {"BADPTR", "BADCB"},
           (pfx + " geometry sentinel null").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueName(0);
               queueName(1);
               queueAlpha(1);
               queueAlpha(0);
               setGeoLane(0, 8);
               call(side, 0, dataOf(side));
               setGeoLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Lane frame SENTINEL/null diteruskan
    // GetFrameNodeName apa adanya.
    script(c,
           {"GetFrameNodeName[sink](frame=SENTINEL)",
            "GetFrameNodeName[sink](frame=null)", "getname=4"},
           {"BADPTR", "BADCB"},
           (pfx + " frame sentinel null").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               queueName(0);
               queueName(1);
               queueName(0);
               queueName(1);
               setFrameLane(0, 8);
               call(side, 0, dataOf(side));
               setFrameLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Hasil ForAllMaterials preset dibuang.
    script(c,
           {"cb=" + alphaCb, "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "kembali=GEO1"},
           (pfx + " hasil forall dibuang").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(1);
               g_pre.forallRetTag = 6;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame di GetFrameNodeName pertama:
    // argumen pertama FRAME0, ekor FRAME1.
    script(c,
           {"mutasi(mode=11)",
            "GetFrameNodeName[sink](frame=FRAME0)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "getname=3"},
           {"BADPTR", "BADCB"},
           (pfx + " mutasi lane frame getname1").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               g_pre.mutateMode = 11;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame di SetAtomicRenderCallback:
    // ekor memuat ulang sesudah sink.
    script(c,
           {"mutasi(mode=12)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "flag=1"},
           {"BADPTR", "BADCB"},
           (pfx + " mutasi lane frame setcb").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               g_pre.mutateMode = 12;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame di GetFrameNodeName ekor:
    // refetch tetap frame tersimpan FRAME0.
    script(c,
           {"mutasi(mode=13)", "getname=3", "frame0=FRAME1",
            "flag=1"},
           {"BADPTR", "BADCB",
            "GetFrameNodeName[sink](frame=FRAME1)"},
           (pfx + " mutasi lane frame ekor refetch").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               g_pre.mutateMode = 13;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi buffer refetch di strstr _dam:
    // nama refetch dibaca segar.
    script(c,
           {"mutasi(mode=14)",
            "strstr[sink](a=NAME2+0:mut_ok,b=_ok,off=3)",
            "flag=1"},
           {"BADPTR", "BADCB", "a=NAME2+0:plain"},
           (pfx + " mutasi isi buffer refetch").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "plain");
               queueName(0);
               queueName(1);
               queueName(2);
               g_pre.mutateMode = 14;
               call(side, 0, dataOf(side));
           });
    // Mutasi SetAtomicFlag menimpa flags sesudah
    // zeroing: log sink flagsByte=00, state 5a.
    script(c,
           {"mutasi(mode=15)", "flag=2,flagsByte=00",
            "flags0=5a"},
           {"BADPTR", "BADCB"},
           (pfx + " mutasi setflag flags").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               queueName(0);
               queueName(1);
               g_pre.mutateMode = 15;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane geometry di ForAll: tidak dibaca
    // ulang, state akhir GEO1.
    script(c,
           {"mutasi(mode=20)", "geometry=GEO0", "geo0=GEO1",
            "cb=" + alphaCb},
           {"BADPTR", "BADCB", "geometry=GEO1"},
           (pfx + " mutasi lane geometry forall").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "x_dam");
               queueName(0);
               queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 20;
               call(side, 0, dataOf(side));
           });
    // Reentransi ForAll: dalam ATOMIC1 _vlo+_dam
    // sebelum luar lanjut alpha/hi.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali=ATOMIC1",
            "cb=" + alphaCb, "getname=5", "setcb=2"},
           {"BADPTR", "BADCB"},
           (pfx + " reentransi forall").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "x_vlo");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); // luar _vlo probe
               queueName(1); // dalam _vlo
               queueName(2); // dalam _dam
               queueName(3); // luar _dam probe
               queueName(4); // luar refetch _ok
               queueAlpha(1);
               g_pre.mutateMode = 16;
               call(side, 0, dataOf(side));
           });
    // Reentransi GetFrameNodeName pertama: antrean
    // nama dalam dulu, luar sesudahnya.
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali=ATOMIC1",
            "cb=REALLYLOW_BIG", "getname=5", "setcb=2",
            "setflag=2"},
           {"BADPTR", "BADCB"},
           (pfx + " reentransi getname").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); // dalam _vlo
               queueName(1); // dalam _dam
               queueName(0); // luar _vlo
               queueName(2); // luar _dam probe
               queueName(3); // luar refetch
               g_pre.mutateMode = 17;
               call(side, 0, dataOf(side));
           });
    // Reentransi strstr pertama.
    script(c,
           {"mutasi(mode=18)", "reentransi-kembali=ATOMIC1",
            "getname=5", "setcb=2"},
           {"BADPTR", "BADCB"},
           (pfx + " reentransi strstr").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); // luar _vlo probe
               queueName(0); // dalam _vlo
               queueName(1); // dalam _dam
               queueName(2); // luar _dam probe
               queueName(3); // luar refetch
               g_pre.mutateMode = 18;
               call(side, 0, dataOf(side));
           });
    // Reentransi SetAtomicRenderCallback: dalam
    // selesai sebelum ekor luar.
    script(c,
           {"mutasi(mode=19)", "reentransi-kembali=ATOMIC1",
            "getname=5", "setcb=2", "setflag=2"},
           {"BADPTR", "BADCB"},
           (pfx + " reentransi setcb").c_str(),
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); // luar _vlo
               queueName(0); // dalam _vlo
               queueName(1); // dalam _dam
               queueName(2); // luar _dam probe
               queueName(3); // luar refetch
               g_pre.mutateMode = 19;
               call(side, 0, dataOf(side));
           });
    // Dua panggilan berurutan: alpha+_ok lalu
    // reallylow+_dam, antrean berurutan.
    script(c,
           {"getname=5 strstr=5 forall=1 setcb=2 setflag=2",
            "flags0=00"},
           {"BADPTR", "BADCB"},
           (pfx + " dua panggilan").c_str(),
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               setName(3, "x_vlo");
               setName(4, "x_dam");
               queueName(0);
               queueName(1);
               queueName(2);
               queueName(3);
               queueName(4);
               queueAlpha(1);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
}

} // namespace wave133

DT_TEST(wave133, w133_bigvehicle,
        "_ZN17CVehicleModelInfo30SetAtomicRendererCB_BigVehicleEP8RpAtomicPv") {
    void* fn[2] = {nullptr, nullptr};
    wave133::Sides sides;
    if (!wave133::setup(c, sides, fn, 0)) return;
    wave133::runClaim(c, fn);
}

DT_TEST(wave133, w133_train,
        "_ZN17CVehicleModelInfo25SetAtomicRendererCB_TrainEP8RpAtomicPv") {
    void* fn[2] = {nullptr, nullptr};
    wave133::Sides sides;
    if (!wave133::setup(c, sides, fn, 1)) return;
    wave133::runClaim(c, fn);
}
