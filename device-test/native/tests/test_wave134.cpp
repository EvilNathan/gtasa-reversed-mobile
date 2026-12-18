// Differential A/B wave 134: gelombang FIX SOURCE +
// adapter. Fix rev (VehicleModelInfo.cpp, di luar file
// ini): enam label asm callback dibetulkan ke mangle
// orig + urutan sink SetAtomicRendererCB_Boat
// (GetFrameNodeName sebelum probe alpha). Sesudah fix,
// klaim CVehicleModelInfo::SetAtomicRendererCB 240
// byte 0x45F41C + SetAtomicRendererCB_Boat 244 byte
// 0x45F710 (TU ModelInfo/VehicleModelInfo.cpp) = 2
// simbol, 484 byte, 2 badan, 2 case. HEAD afc6f64
// (wave133), verified 12.636/18.265 (69,18%),
// cases 15.303.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.361 baris / 1.337 nama unik /
// 893.968 byte, semuanya `reversed`; sesudah file ini
// 1.359 / 1.335 / 893.484, cases 15.303 -> 15.305.
// Rekonsiliasi: klaim DT_TEST menutup 16.904 baris
// (12.636 verified + 4.268 reversed menunggu lulus
// perangkat); sesudah file ini 16.906 (12.636 +
// 4.270). Models 23/5.712 -> 21/5.228. Kantong
// wave92-133 tuntas per simbol diambil.
//
// Bukti fix (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest + source rev +
// kompilasi NDK clang -O2 -fPIC TU rev
// VehicleModelInfo.cpp + Renderer/
// VisibilityPlugins.cpp sesudah fix; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini):
// 1. Enam label: rev sebelum fix
//    25RenderVehicleHiDetailCB/
//    30RenderVehicleHiDetailAlphaCB/
//    31RenderVehicleReallyLowDetailCB/
//    31RenderVehicleHiDetailCB_Boat/
//    36RenderVehicleHiDetailAlphaCB_Boat/
//    31RenderVehicleLoDetailCB_Boat (tak terdefinisi
//    di mana pun -> stub gen_stubs), orig dynsym
//    GLOBAL FUNC + GLOB_DAT GOT 23@0x6FA3AC
//    (slot 0x851788), 28Alpha@0x6FA4D0 (0x850B18),
//    30ReallyLow@0x6FA1E8 (0x84F068),
//    28Hi_Boat@0x6FB124 (0x850368),
//    33Alpha_Boat@0x6FB1A4 (0x84D518),
//    28Lo_Boat@0x6FB07C (0x84BCA8); panjang nama
//    persis 23/28/30/28/33/28. Definisi
//    VisibilityPlugins.cpp mengompilasi ke T dengan
//    enam mangle benar itu. Fix enam label persis;
//    relokasi ADR_GOT_PAGE TU rev sesudah fix nama
//    23/28/30/28/33/28 dan cocok definisi T itu,
//    jadi ref mengikat definisi, bukan stub. Setup
//    case ini mewajibkan slot GOT rev_<mangle benar>
//    ketujuh callback (enam + HasAlphaMaterialCB)
//    di libdtrev: label salah lama gagal setup
//    eksplisit.
// 2. Urutan Boat: orig 0x45F710 ldr frame+0x08, bl
//    GetFrameNodeName (PLT 0x220FD0, JUMP_SLOT
//    0x841898), BARU strb hasAlpha=0, ldr
//    geometry+0x30, bl RpGeometryForAllMaterials.
//    Rev sebelum fix HasAlpha dulu baru
//    GetFrameNodeName (urutan sink teramati beda).
//    Fix: tukar dua baris; kompilasi sesudah fix
//    badan Boat 252 byte, plain 244 byte (orig
//    244/240, selisih prolog), urutan CALL26 sink
//    identik orig. Mutasi mode 22 (lane geometry
//    diganti di GetFrameNodeName pertama, ForAll
//    melihat GEO1) membuktikan urutan itu di A/B.
//
// Kenapa jujur, bukan traversal/gate murni: kedua
// klaim dipanggil literal langsung, seluruh badan
// teramati persis di sink GOT kedua DSO + state
// fabrikasi. Badan plain: frame=*(atomic+0x08),
// name=GetFrameNodeName(frame), strstr(name,"_vlo")
// (literal 0x74591D) bukan-null -> callback
// RenderVehicleReallyLowDetailCB. Null -> HasAlpha
// inline (byte stack 0, RpGeometryForAllMaterials(
// *(atomic+0x30), HasAlphaMaterialCB GOT orig
// 0x850560->0x45F400, &byte)): byte bukan-nol ->
// RenderVehicleHiDetailAlphaCB; byte nol ->
// strncmp(name,"windscreen",10) (literal 0x745922,
// PLT 0x22B6A0, JUMP_SLOT 0x846C00 strncmp@LIBC)
// nol -> alpha yang sama, selain itu
// RenderVehicleHiDetailCB. Badan Boat:
// name=GetFrameNodeName(frame) DULU, lalu HasAlpha
// inline SELALU (juga jalur boat_hi), strcmp(name,
// "boat_hi") (literal 0x745948, PLT 0x228660,
// JUMP_SLOT 0x8453E0 strcmp@LIBC) nol ->
// RenderVehicleHiDetailCB_Boat; selain itu
// strstr(name,"_vlo") bukan-null ->
// RenderVehicleLoDetailCB_Boat; null + byte alpha
// bukan-nol -> RenderVehicleHiDetailAlphaCB_Boat;
// selain itu Hi_Boat. Keduanya tepat satu
// CVisibilityPlugins::SetAtomicRenderCallback
// (atomic,callback), lalu ekor HideDamaged sama
// seperti wave133: frame dimuat ULANG dari
// *(atomic+0x08), GetFrameNodeName, strstr "_dam"
// (0x745BD6) bukan-null -> *(atomic+0x02)=0 lalu
// SetAtomicFlag(atomic,2); null ->
// GetFrameNodeName(frame tersimpan) LAGI (refetch:
// getname=3 jalur bukan-_dam, 2 jalur _dam),
// strstr "_ok" (0x745DED) bukan-null ->
// SetAtomicFlag(atomic,1). Selalu kembali atomic,
// data tidak dideref, hasil ForAllMaterials
// dibuang. Perekam strstr/strcmp/strncmp model
// persis (offset/sign dilog, literal+n terbukti);
// perekam ForAllMaterials membaca byte awal *data
// (bukti init 0) lalu menulis byte alpha preset;
// perekam SetAtomicFlag melog byte atomic+0x02
// saat dipanggil (bukti urutan zeroing). Alamat
// callback ditag hanya bila sama persis nilai slot
// GOT alamat callback sisi itu (slot sengaja tidak
// dipatch), alamat salah = BADCB. Perilaku seberang
// sink (node-name plugin, traversal material
// sungguhan, isi HasAlphaMaterialCB, render
// callback, plugin flag) tidak diklaim.
//
// Divergensi jadwal dinyatakan, TIDAK diskrip:
// (a) muat GOT alamat callback: orig memuat hanya
// callback terpilih sesudah keputusan; rev
// memuat spekulatif (plain: alpha sebelum
// strncmp; Boat: hi_boat sebelum hasil strcmp,
// alpha/lo_boat sesudah strstr sebelum csel).
// Mutasi slot GOT callback di tengah sink tidak
// diskrip. (b) byte alpha Boat: orig ldrb
// [sp,#0xc] sesudah strstr "_vlo"; rev memuat
// byte ke register sebelum strcmp. Perekam tidak
// punya akses byte stack itu, tidak diskrip.
// Selain itu urutan muat lane terhadap sink
// identik kedua sisi (frame ekor sesudah
// SetAtomicRenderCallback, frame refetch dari
// register tersimpan, geometry sesudah
// GetFrameNodeName pertama di Boat / sesudah
// strstr "_vlo" null di plain). Tanpa helper
// inline/direct-bl selain lane mentah +
// HasAlpha/HideDamaged ter-inline penuh.
// Rev klaim: definisi global tunggal
// VehicleModelInfo.cpp -> rev__ZN17...; tidak ada
// duplikat nama qualified/pairAt. Sink terdefinisi
// di libdtrev (GetFrameNodeName, RpGeometryForAll
// Materials, SetAtomicRenderCallback, SetAtomic
// Flag, tujuh callback) jadi slot rev bernama
// rev_ + mangled; strstr/strcmp/strncmp nama
// polos libc; nama polos sisi rev ikut dicoba
// untuk sink panggilan. Setup gagal eksplisit
// bila ekspor rev_ klaim, orig bukan
// base+alamat ledger persis (origFn nama global,
// terverifikasi dynsym T di alamat ledger), slot
// GOT sink panggilan hilang di salah satu DSO
// (orig tepat 1 JUMP_SLOT per sink di atas;
// strstr/strcmp/strncmp semua slot bernama itu di
// kedua DSO dipatch ke perekam model dan
// dipulihkan sesudah case, kode lain yang memakai
// slot itu tidak jalan selama case), atau slot
// alamat callback wajib hilang/nilai beda/null
// (rev wajib nama rev_, orig wajib base+alamat
// ledger callback; slot alamat SENGAJA tidak
// dipatch). Tidak ada global fabrikasi.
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
// mengganti isi NAME2 jadi "mut_ok" (buffer
// refetch dibaca segar); 15 SetAtomicFlag menimpa
// byte flags ATOMIC0=0x5A sesudah zeroing _dam;
// 16 RpGeometryForAllMaterials reentransi klaim
// bersarang ATOMIC1; 17 GetFrameNodeName pertama
// reentransi ATOMIC1 (antrean nama: dalam dulu,
// luar sesudahnya); 18 strstr pertama reentransi
// ATOMIC1; 19 SetAtomicRenderCallback reentransi
// ATOMIC1; 20 RpGeometryForAllMaterials mengganti
// lane geometry ATOMIC0=GEO1 (lane tidak dibaca
// ulang); 21 strcmp/strncmp pertama reentransi
// ATOMIC1; 22 GetFrameNodeName pertama mengganti
// lane geometry ATOMIC0=GEO1 (ForAll melihat GEO1:
// bukti urutan Boat/plain); 24 strcmp/strncmp
// pertama mengganti isi NAME0 (Boat "x_vlo" ->
// strstr sesudahnya kena; plain "windscreen"
// sesudah hasil strncmp dihitung -> tetap hi).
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
// traversal + global), dan sisa daftar hindari
// wave39-133 utuh (CCheat, NVEvent/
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
// kantong wave92-133 tuntas per simbol diambil).
// Kandidat berikutnya: SetAtomicRendererCB_
// RealHeli 304 0x45F50C kini dinilai ulang --
// label heli 22/26 benar, HideDamaged benar, enam
// label saudara kini benar; orig badan meng-inline
// logika plain sesudah strcmp moving_rotor/
// moving_rotor2, rev memanggil SetAtomicRendererCB
// direct-bl (bukan sink GOT): nilai kejujuran =
// apakah klaim RealHeli menutup badan sendiri
// tanpa mengklaim ulang perilaku plain yang kini
// diklaim file ini. SetRenderPipelines/
// SetAtomicRenderCallbacks/SetCarCustomPlate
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
// (argumen strstr/strcmp/strncmp null, perekam
// tidak meniru crash libc), isi seberang sink
// tidak diklaim. Lane frame/geometry
// null/SENTINEL diteruskan ke sink apa adanya
// (diskrip; klaim tidak menderefnya). Slot
// GOT/alamat callback di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang/nilai bukan fn), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip jadi
// tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w134_plain CVehicleModelInfo::
//              SetAtomicRendererCB 0x45F41C
//   w134_boat  CVehicleModelInfo::
//              SetAtomicRendererCB_Boat 0x45F710
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis; oracle
// w58_hide_damaged belum di-run ulang sesudah fix
// HideDamaged wave133. Integrator: regen
// cases.inc/ledger.inc lewat device-test/tools/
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

namespace wave134 {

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
int g_which = 0; // 0 plain, 1 Boat
void* g_claimFn[2] = {nullptr, nullptr};
// Nilai slot GOT alamat callback per sisi:
// 0 REALLYLOW, 1 ALPHA, 2 HI, 3 HI_BOAT,
// 4 ALPHA_BOAT, 5 LO_BOAT, 6 HASALPHA.
void* g_cbAddr[2][7] = {};
const char* kCbTag[7] = {"REALLYLOW", "ALPHA",    "HI",
                         "HI_BOAT",   "ALPHA_BOAT", "LO_BOAT",
                         "HASALPHA"};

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
    for (int k = 0; k < 7; ++k)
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
int g_strcmpCount = 0, g_strncmpCount = 0;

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
        " strcmp=" + num(g_strcmpCount) +
        " strncmp=" + num(g_strncmpCount) +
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
// 21 strcmp/strncmp ke-1: reentransi ATOMIC1
// 22 GetFrameNodeName ke-1: lane geometry=GEO1
// 24 strcmp/strncmp ke-1: isi NAME0 diganti
//    (Boat "x_vlo", plain "windscreen")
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
    } else if (atMode == 20 || atMode == 22) {
        wr<void*>(F.atomic[0], 0x30, ptrByTag(6));
    } else if (atMode == 21) {
        callClaimNested();
    } else if (atMode == 24) {
        std::strncpy(F.name[0], g_which == 1 ? "x_vlo" : "windscreen",
                     31);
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
        maybeMutate(22);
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
    if (std::strcmp(b, "_dam") == 0) maybeMutate(14);
    return hit;
}
int rec_Strcmp(const char* a, const char* b) {
    ++g_strcmpCount;
    int r = std::strcmp(a, b);
    out("strcmp[sink](a=" + tagNamePtr(a) + ":" + std::string(a) +
        ",b=" + std::string(b) +
        ",sign=" + num((r > 0) - (r < 0)) + ")");
    if (g_strcmpCount == 1) {
        maybeMutate(21);
        maybeMutate(24);
    }
    return r;
}
int rec_Strncmp(const char* a, const char* b, size_t n) {
    ++g_strncmpCount;
    int r = std::strncmp(a, b, n);
    out("strncmp[sink](a=" + tagNamePtr(a) + ":" + std::string(a) +
        ",b=" + std::string(b) + ",n=" + num((long long)n) +
        ",sign=" + num((r > 0) - (r < 0)) + ")");
    if (g_strncmpCount == 1) {
        maybeMutate(21);
        maybeMutate(24);
    }
    return r;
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
            ? "_ZN17CVehicleModelInfo19SetAtomicRendererCB"
              "EP8RpAtomicPv"
            : "_ZN17CVehicleModelInfo24SetAtomicRendererCB_"
              "BoatEP8RpAtomicPv";
    const unsigned addr = which == 0 ? 0x45F41Cu : 0x45F710u;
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
            "w134 orig base+alamat ledger");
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
              "w134 slot GOT GetFrameNodeName");
    patchBoth("strstr", reinterpret_cast<void*>(&rec_Strstr),
              "w134 slot GOT strstr");
    patchBoth("strcmp", reinterpret_cast<void*>(&rec_Strcmp),
              "w134 slot GOT strcmp");
    patchBoth("strncmp", reinterpret_cast<void*>(&rec_Strncmp),
              "w134 slot GOT strncmp");
    patchBoth("_Z25RpGeometryForAllMaterialsP10RpGeometry"
              "PFP10RpMaterialS2_PvES3_",
              reinterpret_cast<void*>(&rec_ForAllMaterials),
              "w134 slot GOT RpGeometryForAllMaterials");
    patchBoth("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
              "EP8RpAtomicPFS1_S1_E",
              reinterpret_cast<void*>(&rec_SetRenderCallback),
              "w134 slot GOT SetAtomicRenderCallback");
    patchBoth("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict",
              reinterpret_cast<void*>(&rec_SetAtomicFlag),
              "w134 slot GOT SetAtomicFlag");
    // Slot alamat callback: wajib >=1 per DSO per
    // callback (rev wajib nama rev_ mangle BENAR --
    // label asm salah lama gagal di sini), semua
    // nilai sama bukan-null, orig base+alamat ledger,
    // SENGAJA tidak dipatch.
    const char* cbName[7] = {
        "_ZN18CVisibilityPlugins30RenderVehicleReallyLow"
        "DetailCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleHiDetail"
        "AlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins23RenderVehicleHiDetail"
        "CBEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleHiDetail"
        "CB_BoatEP8RpAtomic",
        "_ZN18CVisibilityPlugins33RenderVehicleHiDetail"
        "AlphaCB_BoatEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleLoDetail"
        "CB_BoatEP8RpAtomic",
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCB"
        "EP10RpMaterialPv"};
    const unsigned cbAddr[7] = {0x6FA1E8u, 0x6FA4D0u, 0x6FA3ACu,
                                0x6FB124u, 0x6FB1A4u, 0x6FB07Cu,
                                0x45F400u};
    for (int side = 0; side < 2; ++side) {
        for (int k = 0; k < 7; ++k) {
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
            c.check(good, "w134 slot GOT alamat callback");
            if (!good) ok = false;
            g_cbAddr[side][k] = value;
        }
    }
    c.check(ok, which == 0 ? "w134 GOT patch plain"
                           : "w134 GOT patch boat");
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
        g_strcmpCount = g_strncmpCount = 0;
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

void runPlain(dt::Ctx& c, void* fn[2]) {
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
    // _vlo + _dam: reallylow, forall/strncmp absen,
    // getname=2, flags dizeroing, flag=2.
    script(c,
           {"strstr[sink](a=NAME0+0:wheel_vlo,b=_vlo,off=5)",
            "cb=REALLYLOW",
            "strstr[sink](a=NAME1+0:door_dam,b=_dam,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=2,"
            "flagsByte=00)",
            "getname=2 strstr=2 forall=0 setcb=1 strcmp=0 "
            "strncmp=0 setflag=1",
            "flags0=00", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]",
            "strncmp[sink]", "b=_ok"},
           "w134 plain vlo dam",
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
           {"cb=REALLYLOW",
            "strstr[sink](a=NAME1+0:door,b=_dam,off=-1)",
            "strstr[sink](a=NAME2+0:door_ok,b=_ok,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=1,"
            "flagsByte=a5)",
            "getname=3 strstr=3 forall=0", "flags0=a5"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]",
            "strncmp[sink]"},
           "w134 plain vlo ok refetch",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Bukan _vlo, alpha=1: alpha cb, strncmp absen
    // (alpha menang sebelum windscreen), refetch.
    script(c,
           {"RpGeometryForAllMaterials[sink](geometry=GEO0,"
            "cb=HASALPHA,dataInit=00)",
            "cb=ALPHA", "getname=3 strstr=3 forall=1",
            "strncmp=0 setflag=0", "flags0=a5"},
           {"BADPTR", "BADCB", "strncmp[sink]",
            "SetAtomicFlag[sink]"},
           "w134 plain alpha plain refetch",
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
    // Alpha=0 + windscreen persis: strncmp n=10
    // sign=0 -> alpha cb.
    script(c,
           {"strncmp[sink](a=NAME0+0:windscreen,b=windscreen,"
            "n=10,sign=0)",
            "cb=ALPHA", "forall=1", "strncmp=1"},
           {"BADPTR", "BADCB", "cb=HI"},
           "w134 plain windscreen alpha",
           [&](int side) {
               setName(0, "windscreen");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Windscreen lebih panjang tetap alpha (strncmp
    // 10); windscree (9) dan xwindscreen -> hi.
    script(c,
           {"a=NAME0+0:windscreen_long,b=windscreen,n=10,sign=0",
            "a=NAME2+0:windscree,b=windscreen,n=10,sign=-1",
            "a=NAME4+0:xwindscreen,b=windscreen,n=10,sign=1",
            "forall=3", "strncmp=3", "setcb=3"},
           {"BADPTR", "BADCB"},
           "w134 plain windscreen variasi",
           [&](int side) {
               setName(0, "windscreen_long");
               setName(1, "door");
               setName(2, "windscree");
               setName(3, "door");
               setName(4, "xwindscreen");
               setName(5, "door");
               for (int i = 0; i < 6; ++i) queueName(i);
               // refetch tiap panggilan: nama ekor dua
               // kali per panggilan.
               g_pre.nameLen = 0;
               queueName(0); queueName(1); queueName(1);
               queueName(2); queueName(3); queueName(3);
               queueName(4); queueName(5); queueName(5);
               queueAlpha(0);
               queueAlpha(0);
               queueAlpha(0);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
    // Bukan _vlo, alpha=0, body: hi cb, _dam flag=2.
    script(c,
           {"cb=HI", "forall=1", "getname=2", "strncmp=1",
            "flag=2,flagsByte=00", "flags0=00"},
           {"BADPTR", "BADCB", "b=_ok"},
           "w134 plain hi dam",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Byte alpha 2 dan 0x80 bukan-nol: alpha dua
    // kali, strncmp absen.
    script(c,
           {"forall=2", "setcb=2", "getname=6", "strncmp=0"},
           {"BADPTR", "BADCB", "cb=HI", "strncmp[sink]",
            "SetAtomicFlag[sink]"},
           "w134 plain alpha byte 2/80",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueName(0); queueName(1); queueName(1);
               queueAlpha(2);
               queueAlpha(0x80);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
    // Nama _vlo+_dam+_ok: _dam menang, tanpa refetch.
    script(c,
           {"cb=REALLYLOW", "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok",
            "RpGeometryForAllMaterials[sink]"},
           "w134 plain vlo dam ok satu nama",
           [&](int side) {
               setName(0, "a_vlo_dam_ok");
               queueName(0);
               queueName(0);
               call(side, 0, dataOf(side));
           });
    // _ok sebelum _dam: probe _dam kena, flag=2.
    script(c,
           {"strstr[sink](a=NAME1+0:x_ok_dam,b=_dam,off=4)",
            "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok"},
           "w134 plain ok sebelum dam",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_ok_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // Nama kosong alpha=0: hi, strncmp sign=-1,
    // refetch, tanpa flag.
    script(c,
           {"cb=HI", "getname=3 strstr=3", "setflag=0",
            "b=windscreen,n=10,sign=-1"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           "w134 plain nama kosong",
           [&](int side) {
               queueName(0);
               queueName(0);
               queueName(0);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // _vlo/_ok persis di awal.
    script(c,
           {"b=_vlo,off=0", "b=_ok,off=0", "flag=1",
            "cb=REALLYLOW"},
           {"BADPTR", "BADCB", "RpGeometryForAllMaterials[sink]"},
           "w134 plain vlo ok persis",
           [&](int side) {
               setName(0, "_vlo");
               setName(1, "door");
               setName(2, "_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Near-miss: semua probe -1, hi.
    script(c,
           {"cb=HI", "getname=3", "setflag=0"},
           {"BADPTR", "BADCB", "off=0", "off=1", "off=2",
            "SetAtomicFlag[sink]"},
           "w134 plain near miss",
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
    // Data DATA/null/SENTINEL tidak dideref.
    script(c,
           {"getname=6 strstr=6 forall=0 setcb=3", "setflag=3"},
           {"BADPTR", "BADCB"},
           "w134 plain data variasi",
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
    // ATOMIC1/FRAME1/GEO1 alpha=1 _ok.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME1)",
            "geometry=GEO1", "cb=ALPHA",
            "SetAtomicFlag[sink](atomic=ATOMIC1,flag=1",
            "kembali=ATOMIC1", "flags1=a5"},
           {"BADPTR", "BADCB"},
           "w134 plain atomic1 alpha ok",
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
           "w134 plain geometry sentinel null",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueName(0); queueName(1);
               queueAlpha(1);
               queueAlpha(0);
               setGeoLane(0, 8);
               call(side, 0, dataOf(side));
               setGeoLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Lane frame SENTINEL/null diteruskan apa adanya.
    script(c,
           {"GetFrameNodeName[sink](frame=SENTINEL)",
            "GetFrameNodeName[sink](frame=null)", "getname=4"},
           {"BADPTR", "BADCB"},
           "w134 plain frame sentinel null",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueName(0); queueName(1);
               setFrameLane(0, 8);
               call(side, 0, dataOf(side));
               setFrameLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Hasil ForAllMaterials dibuang.
    script(c,
           {"cb=ALPHA", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "kembali=GEO1"},
           "w134 plain hasil forall dibuang",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(1);
               g_pre.forallRetTag = 6;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame GetFrameNodeName pertama:
    // argumen FRAME0, ekor FRAME1.
    script(c,
           {"mutasi(mode=11)",
            "GetFrameNodeName[sink](frame=FRAME0)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "getname=3"},
           {"BADPTR", "BADCB"},
           "w134 plain mutasi lane frame getname1",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               g_pre.mutateMode = 11;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame SetAtomicRenderCallback.
    script(c,
           {"mutasi(mode=12)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "flag=1"},
           {"BADPTR", "BADCB"},
           "w134 plain mutasi lane frame setcb",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               g_pre.mutateMode = 12;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame ekor: refetch frame tersimpan.
    script(c,
           {"mutasi(mode=13)", "getname=3", "frame0=FRAME1",
            "flag=1"},
           {"BADPTR", "BADCB",
            "GetFrameNodeName[sink](frame=FRAME1)"},
           "w134 plain mutasi lane frame ekor refetch",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               g_pre.mutateMode = 13;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi buffer refetch di strstr _dam.
    script(c,
           {"mutasi(mode=14)",
            "strstr[sink](a=NAME2+0:mut_ok,b=_ok,off=3)",
            "flag=1"},
           {"BADPTR", "BADCB", "a=NAME2+0:plain"},
           "w134 plain mutasi isi buffer refetch",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "plain");
               queueName(0); queueName(1); queueName(2);
               g_pre.mutateMode = 14;
               call(side, 0, dataOf(side));
           });
    // Mutasi SetAtomicFlag menimpa flags sesudah
    // zeroing.
    script(c,
           {"mutasi(mode=15)", "flag=2,flagsByte=00",
            "flags0=5a"},
           {"BADPTR", "BADCB"},
           "w134 plain mutasi setflag flags",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               g_pre.mutateMode = 15;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane geometry di ForAll: tidak dibaca
    // ulang.
    script(c,
           {"mutasi(mode=20)", "geometry=GEO0", "geo0=GEO1",
            "cb=ALPHA"},
           {"BADPTR", "BADCB", "geometry=GEO1"},
           "w134 plain mutasi lane geometry forall",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 20;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane geometry di GetFrameNodeName
    // pertama: ForAll melihat GEO1.
    script(c,
           {"mutasi(mode=22)", "geometry=GEO1", "geo0=GEO1",
            "cb=ALPHA"},
           {"BADPTR", "BADCB", "geometry=GEO0"},
           "w134 plain mutasi lane geometry getname1",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 22;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi NAME0 di strncmp: hasil sudah
    // dihitung dari "body" -> tetap hi.
    script(c,
           {"mutasi(mode=24)", "a=NAME0+0:body,b=windscreen",
            "cb=HI"},
           {"BADPTR", "BADCB", "cb=ALPHA"},
           "w134 plain mutasi nama strncmp",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueAlpha(0);
               g_pre.mutateMode = 24;
               call(side, 0, dataOf(side));
           });
    // Reentransi ForAll: dalam _vlo+_dam.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali=ATOMIC1",
            "cb=ALPHA", "getname=5", "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 plain reentransi forall",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_vlo");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1);
               g_pre.mutateMode = 16;
               call(side, 0, dataOf(side));
           });
    // Reentransi GetFrameNodeName pertama.
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali=ATOMIC1",
            "cb=REALLYLOW", "getname=5", "setcb=2",
            "setflag=2"},
           {"BADPTR", "BADCB"},
           "w134 plain reentransi getname",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); queueName(1); queueName(0);
               queueName(2); queueName(3);
               g_pre.mutateMode = 17;
               call(side, 0, dataOf(side));
           });
    // Reentransi strstr pertama.
    script(c,
           {"mutasi(mode=18)", "reentransi-kembali=ATOMIC1",
            "getname=5", "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 plain reentransi strstr",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); queueName(0); queueName(1);
               queueName(2); queueName(3);
               g_pre.mutateMode = 18;
               call(side, 0, dataOf(side));
           });
    // Reentransi strncmp: dalam selesai, luar hi.
    script(c,
           {"mutasi(mode=21)", "reentransi-kembali=ATOMIC1",
            "cb=HI", "getname=5", "strncmp=1", "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 plain reentransi strncmp",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_vlo");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(0);
               g_pre.mutateMode = 21;
               call(side, 0, dataOf(side));
           });
    // Reentransi SetAtomicRenderCallback.
    script(c,
           {"mutasi(mode=19)", "reentransi-kembali=ATOMIC1",
            "getname=5", "setcb=2", "setflag=2"},
           {"BADPTR", "BADCB"},
           "w134 plain reentransi setcb",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); queueName(0); queueName(1);
               queueName(2); queueName(3);
               g_pre.mutateMode = 19;
               call(side, 0, dataOf(side));
           });
    // Dua panggilan: alpha+_ok lalu reallylow+_dam.
    script(c,
           {"getname=5 strstr=5 forall=1 setcb=2", "setflag=2",
            "flags0=00"},
           {"BADPTR", "BADCB"},
           "w134 plain dua panggilan",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               setName(3, "x_vlo");
               setName(4, "x_dam");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
}

void runBoat(dt::Ctx& c, void* fn[2]) {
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
    // boat_hi + alpha=1 + _dam: ForAll TETAP jalan
    // sebelum strcmp, HI_BOAT, strstr _vlo absen.
    script(c,
           {"RpGeometryForAllMaterials[sink](geometry=GEO0,"
            "cb=HASALPHA,dataInit=00)",
            "strcmp[sink](a=NAME0+0:boat_hi,b=boat_hi,sign=0)",
            "cb=HI_BOAT",
            "strstr[sink](a=NAME1+0:door_dam,b=_dam,off=4)",
            "getname=2 strstr=1 forall=1 setcb=1 strcmp=1 "
            "strncmp=0 setflag=1",
            "flags0=00", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "b=_vlo", "b=_ok"},
           "w134 boat boat_hi alpha dam",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // boat_hi alpha=0 + _ok refetch flag=1.
    script(c,
           {"cb=HI_BOAT", "getname=3", "flag=1,flagsByte=a5",
            "flags0=a5"},
           {"BADPTR", "BADCB", "b=_vlo"},
           "w134 boat boat_hi ok refetch",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // _vlo menang atas alpha=1: LO_BOAT.
    script(c,
           {"strcmp[sink](a=NAME0+0:x_vlo,b=boat_hi,sign=1)",
            "strstr[sink](a=NAME0+0:x_vlo,b=_vlo,off=1)",
            "cb=LO_BOAT", "forall=1"},
           {"BADPTR", "BADCB", "cb=ALPHA_BOAT"},
           "w134 boat vlo atas alpha",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // Body alpha=1: ALPHA_BOAT, refetch plain.
    script(c,
           {"cb=ALPHA_BOAT", "getname=3", "setflag=0"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           "w134 boat alpha plain refetch",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door2");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // Body alpha=0: HI_BOAT + _dam.
    script(c,
           {"cb=HI_BOAT", "flag=2,flagsByte=00", "flags0=00"},
           {"BADPTR", "BADCB", "b=_ok"},
           "w134 boat hi dam",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Byte alpha 2/0x80: ALPHA_BOAT dua kali.
    script(c,
           {"forall=2", "setcb=2", "getname=6"},
           {"BADPTR", "BADCB", "cb=HI_BOAT",
            "SetAtomicFlag[sink]"},
           "w134 boat alpha byte 2/80",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueName(0); queueName(1); queueName(1);
               queueAlpha(2);
               queueAlpha(0x80);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
    // boat_hi2 (strcmp !=0, tanpa _vlo, alpha=0) HI;
    // xboat_hi alpha=1 ALPHA; boat_hi_vlo LO.
    script(c,
           {"a=NAME0+0:boat_hi2,b=boat_hi,sign=1",
            "a=NAME2+0:xboat_hi,b=boat_hi,sign=1",
            "a=NAME4+0:boat_hi_vlo,b=boat_hi,sign=1",
            "b=_vlo,off=7", "forall=3", "strcmp=3", "setcb=3"},
           {"BADPTR", "BADCB"},
           "w134 boat boat_hi variasi",
           [&](int side) {
               setName(0, "boat_hi2");
               setName(1, "door");
               setName(2, "xboat_hi");
               setName(3, "door");
               setName(4, "boat_hi_vlo");
               setName(5, "door");
               queueName(0); queueName(1); queueName(1);
               queueName(2); queueName(3); queueName(3);
               queueName(4); queueName(5); queueName(5);
               queueAlpha(0);
               queueAlpha(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
    // Nama kosong alpha=0: HI_BOAT, strcmp sign=-1.
    script(c,
           {"cb=HI_BOAT", "getname=3", "setflag=0",
            "b=boat_hi,sign=-1"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           "w134 boat nama kosong",
           [&](int side) {
               queueName(0); queueName(0); queueName(0);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // _vlo/_ok persis.
    script(c,
           {"b=_vlo,off=0", "b=_ok,off=0", "flag=1",
            "cb=LO_BOAT"},
           {"BADPTR", "BADCB"},
           "w134 boat vlo ok persis",
           [&](int side) {
               setName(0, "_vlo");
               setName(1, "door");
               setName(2, "_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Near-miss boat_h/xvlo/x_da/x_o alpha=0 HI.
    script(c,
           {"cb=HI_BOAT", "getname=3", "setflag=0"},
           {"BADPTR", "BADCB", "off=0", "off=1",
            "SetAtomicFlag[sink]"},
           "w134 boat near miss",
           [&](int side) {
               setName(0, "boat_h");
               setName(1, "x_da");
               setName(2, "x_o");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Data variasi boat_hi+_dam tiga kali.
    script(c,
           {"getname=6", "forall=3", "setcb=3", "setflag=3"},
           {"BADPTR", "BADCB"},
           "w134 boat data variasi",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               for (int i = 0; i < 3; ++i) {
                   queueName(0);
                   queueName(1);
                   queueAlpha(1);
               }
               call(side, 0, dataOf(side));
               call(side, 0, nullptr);
               call(side, 0, ptrByTag(8));
           });
    // ATOMIC1 body alpha=1 _ok ALPHA_BOAT.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME1)",
            "geometry=GEO1", "cb=ALPHA_BOAT",
            "SetAtomicFlag[sink](atomic=ATOMIC1,flag=1",
            "kembali=ATOMIC1", "flags1=a5"},
           {"BADPTR", "BADCB"},
           "w134 boat atomic1 alpha ok",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(1);
               call(side, 1, dataOf(side));
           });
    // Geometry SENTINEL/null boat_hi: alpha preset
    // dibuang keputusan boat_hi.
    script(c,
           {"geometry=SENTINEL", "geometry=null", "forall=2"},
           {"BADPTR", "BADCB", "cb=ALPHA_BOAT"},
           "w134 boat geometry sentinel null",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueName(0); queueName(1);
               queueAlpha(1);
               queueAlpha(1);
               setGeoLane(0, 8);
               call(side, 0, dataOf(side));
               setGeoLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Frame SENTINEL/null boat_hi _dam.
    script(c,
           {"GetFrameNodeName[sink](frame=SENTINEL)",
            "GetFrameNodeName[sink](frame=null)", "getname=4"},
           {"BADPTR", "BADCB"},
           "w134 boat frame sentinel null",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueName(0); queueName(1);
               queueAlpha(0);
               queueAlpha(0);
               setFrameLane(0, 8);
               call(side, 0, dataOf(side));
               setFrameLane(0, 0);
               call(side, 0, dataOf(side));
           });
    // Hasil ForAll dibuang.
    script(c,
           {"cb=ALPHA_BOAT", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "kembali=GEO1"},
           "w134 boat hasil forall dibuang",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.forallRetTag = 6;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame getname pertama.
    script(c,
           {"mutasi(mode=11)",
            "GetFrameNodeName[sink](frame=FRAME0)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "getname=3"},
           {"BADPTR", "BADCB"},
           "w134 boat mutasi lane frame getname1",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               g_pre.mutateMode = 11;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame setcb.
    script(c,
           {"mutasi(mode=12)",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "flag=1"},
           {"BADPTR", "BADCB"},
           "w134 boat mutasi lane frame setcb",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               g_pre.mutateMode = 12;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame ekor: refetch tersimpan.
    script(c,
           {"mutasi(mode=13)", "getname=3", "frame0=FRAME1",
            "flag=1"},
           {"BADPTR", "BADCB",
            "GetFrameNodeName[sink](frame=FRAME1)"},
           "w134 boat mutasi lane frame ekor refetch",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               g_pre.mutateMode = 13;
               call(side, 0, dataOf(side));
           });
    // Mutasi buffer refetch di strstr _dam (jalur
    // boat_hi: _dam strstr pertama).
    script(c,
           {"mutasi(mode=14)",
            "strstr[sink](a=NAME2+0:mut_ok,b=_ok,off=3)",
            "flag=1"},
           {"BADPTR", "BADCB", "a=NAME2+0:plain"},
           "w134 boat mutasi isi buffer refetch",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "door");
               setName(2, "plain");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(0);
               g_pre.mutateMode = 14;
               call(side, 0, dataOf(side));
           });
    // Mutasi SetAtomicFlag flags.
    script(c,
           {"mutasi(mode=15)", "flag=2,flagsByte=00",
            "flags0=5a"},
           {"BADPTR", "BADCB"},
           "w134 boat mutasi setflag flags",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(0);
               g_pre.mutateMode = 15;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane geometry ForAll tidak dibaca ulang.
    script(c,
           {"mutasi(mode=20)", "geometry=GEO0", "geo0=GEO1",
            "cb=ALPHA_BOAT"},
           {"BADPTR", "BADCB", "geometry=GEO1"},
           "w134 boat mutasi lane geometry forall",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 20;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane geometry getname pertama: ForAll
    // GEO1 (bukti urutan getname sebelum probe).
    script(c,
           {"mutasi(mode=22)", "geometry=GEO1", "geo0=GEO1",
            "cb=HI_BOAT"},
           {"BADPTR", "BADCB", "geometry=GEO0"},
           "w134 boat mutasi lane geometry getname1",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 22;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi NAME0 di strcmp body->x_vlo: strstr
    // sesudahnya kena, LO_BOAT atas alpha.
    script(c,
           {"mutasi(mode=24)", "a=NAME0+0:body,b=boat_hi",
            "strstr[sink](a=NAME0+0:x_vlo,b=_vlo,off=1)",
            "cb=LO_BOAT"},
           {"BADPTR", "BADCB", "cb=ALPHA_BOAT"},
           "w134 boat mutasi nama strcmp",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 24;
               call(side, 0, dataOf(side));
           });
    // Reentransi ForAll: dalam boat_hi+_dam
    // mengonsumsi byte alpha antrean pertama (0),
    // luar byte kedua (1) -> ALPHA_BOAT.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali=ATOMIC1",
            "cb=ALPHA_BOAT", "getname=5", "forall=2",
            "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 boat reentransi forall",
           [&](int side) {
               setName(0, "body");
               setName(1, "boat_hi");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(0); // dalam
               queueAlpha(1); // luar
               g_pre.mutateMode = 16;
               call(side, 0, dataOf(side));
           });
    // Reentransi getname pertama.
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali=ATOMIC1",
            "cb=HI_BOAT", "getname=5", "setcb=2",
            "setflag=2"},
           {"BADPTR", "BADCB"},
           "w134 boat reentransi getname",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); queueName(1); queueName(0);
               queueName(2); queueName(3);
               queueAlpha(0); // dalam
               queueAlpha(0); // luar
               g_pre.mutateMode = 17;
               call(side, 0, dataOf(side));
           });
    // Reentransi strstr pertama (_vlo luar).
    script(c,
           {"mutasi(mode=18)", "reentransi-kembali=ATOMIC1",
            "cb=ALPHA_BOAT", "getname=5", "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 boat reentransi strstr",
           [&](int side) {
               setName(0, "body");
               setName(1, "boat_hi");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1); // luar (ForAll sebelum strstr)
               queueAlpha(0); // dalam
               g_pre.mutateMode = 18;
               call(side, 0, dataOf(side));
           });
    // Reentransi strcmp: luar alpha=1 ALPHA_BOAT.
    script(c,
           {"mutasi(mode=21)", "reentransi-kembali=ATOMIC1",
            "cb=ALPHA_BOAT", "getname=5", "strcmp=2",
            "setcb=2"},
           {"BADPTR", "BADCB"},
           "w134 boat reentransi strcmp",
           [&](int side) {
               setName(0, "body");
               setName(1, "boat_hi");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1); // luar
               queueAlpha(0); // dalam
               g_pre.mutateMode = 21;
               call(side, 0, dataOf(side));
           });
    // Reentransi setcb.
    script(c,
           {"mutasi(mode=19)", "reentransi-kembali=ATOMIC1",
            "getname=5", "setcb=2", "setflag=2"},
           {"BADPTR", "BADCB"},
           "w134 boat reentransi setcb",
           [&](int side) {
               setName(0, "boat_hi");
               setName(1, "x_dam");
               setName(2, "door");
               setName(3, "door_ok");
               queueName(0); queueName(0); queueName(1);
               queueName(2); queueName(3);
               queueAlpha(0); // luar
               queueAlpha(0); // dalam
               g_pre.mutateMode = 19;
               call(side, 0, dataOf(side));
           });
    // Dua panggilan: alpha+_ok lalu boat_hi+_dam.
    script(c,
           {"getname=5", "forall=2", "setcb=2", "setflag=2",
            "flags0=00"},
           {"BADPTR", "BADCB"},
           "w134 boat dua panggilan",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               setName(3, "boat_hi");
               setName(4, "x_dam");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
}

} // namespace wave134

DT_TEST(wave134, w134_plain,
        "_ZN17CVehicleModelInfo19SetAtomicRendererCBEP8RpAtomicPv") {
    void* fn[2] = {nullptr, nullptr};
    wave134::Sides sides;
    if (!wave134::setup(c, sides, fn, 0)) return;
    wave134::runPlain(c, fn);
}

DT_TEST(wave134, w134_boat,
        "_ZN17CVehicleModelInfo24SetAtomicRendererCB_BoatEP8RpAtomicPv") {
    void* fn[2] = {nullptr, nullptr};
    wave134::Sides sides;
    if (!wave134::setup(c, sides, fn, 1)) return;
    wave134::runBoat(c, fn);
}
