// Differential A/B wave 135: gelombang FIX SOURCE +
// adapter. Fix rev (VehicleModelInfo.cpp, di luar file
// ini): fallthrough SetAtomicRendererCB_RealHeli tidak
// lagi memanggil SetAtomicRendererCB (yang mengambil
// ulang nama frame); logika plain kini helper
// always_inline SetAtomicRendererCBWithName(atomic,
// name) yang dipakai plain (sesudah fetch nama) dan
// RealHeli (nama hasil probe rotor dipakai ulang).
// Sesudah fix, klaim CVehicleModelInfo::
// SetAtomicRendererCB_RealHeli 304 byte 0x45F50C (TU
// ModelInfo/VehicleModelInfo.cpp) = 1 simbol, 304
// byte, 1 badan, 1 case. HEAD e0f8592 (wave134),
// verified 12.636/18.265 (69,18%), cases 15.305.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.359 baris / 1.335 nama unik /
// 893.484 byte, semuanya `reversed`; sesudah file ini
// 1.358 / 1.334 / 893.180, cases 15.305 -> 15.306.
// Rekonsiliasi: klaim DT_TEST menutup 16.906 baris
// (12.636 verified + 4.270 reversed menunggu lulus
// perangkat); sesudah file ini 16.907 (12.636 +
// 4.271). Models 21/5.228 -> 20/4.924. Kantong
// wave92-134 tuntas per simbol diambil.
//
// Bukti fix (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest + source rev +
// kompilasi NDK clang -O2 -fPIC TU rev
// VehicleModelInfo.cpp sebelum/sesudah fix; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini):
// 1. Orig 0x45F50C: ldr frame *(atomic+0x08), bl
//    GetFrameNodeName (PLT 0x220FD0, JUMP_SLOT
//    0x841898), nama disimpan x20, strcmp
//    "moving_rotor" (literal 0x74592D, PLT 0x228660,
//    JUMP_SLOT 0x8453E0 strcmp@LIBC), strcmp
//    "moving_rotor2" (0x74593A), lalu logika plain
//    TER-INLINE pada nama x20 yang sama: strstr
//    "_vlo" (0x74591D, PLT 0x21D0F0, JUMP_SLOT
//    0x83F928 strstr@LIBC), HasAlpha inline (byte
//    stack 0, RpGeometryForAllMaterials(
//    *(atomic+0x30), HasAlphaMaterialCB GOT orig
//    0x850560->0x45F400, &byte)), strncmp
//    "windscreen",10 (0x745922, PLT 0x22B6A0,
//    JUMP_SLOT 0x846C00 strncmp@LIBC), tepat satu
//    SetAtomicRenderCallback (PLT 0x22B420,
//    JUMP_SLOT 0x846AC0), ekor HideDamaged inline
//    (frame dimuat ulang *(atomic+0x08),
//    GetFrameNodeName, strstr "_dam" 0x745BD6,
//    refetch GetFrameNodeName frame tersimpan +
//    strstr "_ok" 0x745DED, SetAtomicFlag PLT
//    0x21A940 JUMP_SLOT 0x83E550). TIDAK ada
//    GetFrameNodeName kedua / muat ulang lane frame
//    sebelum probe "_vlo" di jalur fallthrough, dan
//    argumen data tidak pernah dibaca.
// 2. Rev sebelum fix: fallthrough direct-bl (CALL26
//    relokasi TU) ke SetAtomicRendererCB(atomic,
//    data), yang memuat ulang *(atomic+0x08) dan
//    memanggil GetFrameNodeName LAGI -- sink ekstra
//    teramati dan keputusan _vlo/windscreen bisa
//    membaca nama lain bila lane/isi berubah selama
//    strcmp rotor. Divergensi terbukti, bukan jadwal.
// 3. Fix: helper always_inline
//    SetAtomicRendererCBWithName(atomic,name) di
//    anonymous namespace (isi persis badan plain
//    lama); plain = fetch nama + helper, RealHeli
//    fallthrough = helper dengan nama probe, data
//    tak bernama. Kompilasi sesudah fix: plain tetap
//    244 byte urutan CALL26 sink identik wave134,
//    RealHeli 312 byte (orig 304, selisih prolog)
//    urutan CALL26 sink identik orig (GetFrameNode
//    Name, strcmp, strcmp, strstr, ForAllMaterials,
//    strncmp, SetAtomicRenderCallback,
//    GetFrameNodeName, strstr, GetFrameNodeName,
//    strstr, SetAtomicFlag). Mutasi mode 23/25 (lane
//    frame diganti di strcmp ke-1/ke-2, keputusan
//    fallthrough tetap dari nama probe dan ekor
//    memuat FRAME1, getname tetap 2/3) membuktikan
//    pemakaian-ulang nama itu di A/B; rev sebelum
//    fix gagal di getname ekstra.
//
// Kenapa jujur, bukan traversal/gate murni: klaim
// dipanggil literal langsung, seluruh badan teramati
// persis di sink GOT kedua DSO + state fabrikasi.
// Cabang rotor: strcmp(name,"moving_rotor")==0 ->
// RenderHeliRotorAlphaCB (dynsym GLOBAL FUNC
// 22@0x6FA768, GLOB_DAT GOT 0x851FE0), strcmp kedua
// absen. Cabang tail: strcmp pertama bukan-nol,
// strcmp(name,"moving_rotor2")==0 ->
// RenderHeliTailRotorAlphaCB (26@0x6FA8A8, GOT
// 0x8508A8). Fallthrough: logika plain pada nama
// yang sama (_vlo -> RenderVehicleReallyLowDetailCB
// 30@0x6FA1E8 GOT 0x84F068; alpha byte bukan-nol ->
// RenderVehicleHiDetailAlphaCB 28@0x6FA4D0 GOT
// 0x850B18; strncmp windscreen nol -> alpha yang
// sama; selain itu RenderVehicleHiDetailCB
// 23@0x6FA3AC GOT 0x851788). Helper plain jalan
// asli di kedua sisi dan TIDAK diklaim ulang di
// file ini (plain sudah diklaim wave134; klaim file
// ini hanya literal RealHeli), state di bawahnya
// teramati sink GOT, cabang rotor/tail/fallthrough
// RealHeli sendiri cukup bukan orkestrasi. Semua
// jalur: tepat satu SetAtomicRenderCallback(atomic,
// callback) lalu ekor HideDamaged sama seperti
// wave133/134 (frame dimuat ULANG, "_dam" ->
// *(atomic+0x02)=0 + SetAtomicFlag(atomic,2); null
// -> GetFrameNodeName(frame tersimpan) LAGI,
// "_ok" -> SetAtomicFlag(atomic,1); getname=2 jalur
// _dam, 3 jalur bukan-_dam, termasuk fallthrough).
// Selalu kembali atomic, data tidak dideref, hasil
// ForAllMaterials dibuang. Perekam strstr/strcmp/
// strncmp model persis (offset/sign dilog, literal
// +n terbukti); perekam ForAllMaterials membaca
// byte awal *data (bukti init 0) lalu menulis byte
// alpha preset; perekam SetAtomicFlag melog byte
// atomic+0x02 saat dipanggil (bukti urutan
// zeroing). Alamat callback ditag hanya bila sama
// persis nilai slot GOT alamat callback sisi itu
// (slot sengaja tidak dipatch), alamat salah =
// BADCB. Perilaku seberang sink (node-name plugin,
// traversal material sungguhan, isi
// HasAlphaMaterialCB, render callback rotor/tail/
// plain, plugin flag) tidak diklaim.
//
// Divergensi jadwal dinyatakan, TIDAK diskrip:
// muat GOT alamat callback: orig memuat hanya
// callback terpilih sesudah keputusan; rev memuat
// spekulatif reallylow+rotor+tail sesudah strstr
// "_vlo" (csel), alpha sesudah ForAllMaterials
// sebelum uji byte/strncmp, hi sesudah strncmp.
// Mutasi slot GOT callback di tengah sink tidak
// diskrip. Selain itu urutan muat lane terhadap
// sink identik kedua sisi (geometry sesudah strstr
// "_vlo" null, frame ekor sesudah
// SetAtomicRenderCallback, frame refetch dari
// register tersimpan). Tanpa helper inline/direct-
// bl selain lane mentah + HasAlpha/HideDamaged/
// plain-with-name ter-inline penuh. Rev klaim:
// definisi global tunggal VehicleModelInfo.cpp ->
// rev__ZN17...; tidak ada duplikat nama
// qualified/pairAt. Sink terdefinisi di libdtrev
// (GetFrameNodeName, RpGeometryForAllMaterials,
// SetAtomicRenderCallback, SetAtomicFlag, enam
// callback) jadi slot rev bernama rev_ + mangled;
// strstr/strcmp/strncmp nama polos libc; nama polos
// sisi rev ikut dicoba untuk sink panggilan. Setup
// gagal eksplisit bila ekspor rev_ klaim, orig
// bukan base+alamat ledger persis (origFn nama
// global, terverifikasi dynsym T 304 byte di
// alamat ledger), slot GOT sink panggilan hilang
// di salah satu DSO (orig tepat 1 JUMP_SLOT per
// sink di atas; strstr/strcmp/strncmp semua slot
// bernama itu di kedua DSO dipatch ke perekam
// model dan dipulihkan sesudah case, kode lain
// yang memakai slot itu tidak jalan selama case),
// atau slot alamat callback wajib hilang/nilai
// beda/null (rev wajib nama rev_ mangle benar
// 22/26/30/28/23 + HasAlphaMaterialCB, orig wajib
// base+alamat ledger callback; slot alamat
// SENGAJA tidak dipatch). Tidak ada global
// fabrikasi.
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
// luar sesudahnya); 18 strstr pertama (_vlo
// fallthrough) reentransi ATOMIC1; 19
// SetAtomicRenderCallback reentransi ATOMIC1; 20
// RpGeometryForAllMaterials mengganti lane
// geometry ATOMIC0=GEO1 (lane tidak dibaca ulang);
// 21 strcmp pertama reentransi ATOMIC1; 22
// GetFrameNodeName pertama mengganti lane geometry
// ATOMIC0=GEO1 (ForAll melihat GEO1); 23 strcmp
// pertama mengganti lane frame ATOMIC0=FRAME1
// (fallthrough tetap nama probe, ekor FRAME1,
// tanpa refetch); 24 strcmp pertama mengganti isi
// NAME0 "body"->"x_vlo" sesudah hasil strcmp
// dihitung (strstr sesudahnya kena); 25 strcmp
// kedua mengganti lane frame ATOMIC0=FRAME1 (sama
// seperti 23 di probe kedua); 27 strstr pertama
// (_vlo) mengganti isi NAME0 "body"->"windscreen"
// sesudah hasil strstr dihitung (strncmp sesudah
// ForAll alpha=0 kena). Jadwal/reload/gate lain
// tidak diskrip; preset sink hanya penunjuk/byte/
// nama fabrikasi yang dibuang/dibaca klaim apa
// adanya.
//
// Yang ditolak gelombang ini: orkestrasi
// SetRenderPipelines 124 0x45E334 /
// SetAtomicRenderCallbacks 140 0x45E2A8 /
// SetCarCustomPlate 140 0x45EC44 (orkestrasi/gate
// clump), traversal carplate SetCustomCarPlateCB
// 56 / SetCustomCarPlateAfterUpgradeCB 52
// (traversal murni), ReduceMaterialsInVehicle 344 /
// FindEditableMaterialList 344 (orkestrasi
// traversal + global), SetVehicleComponentFlags
// 384 0x45F9E8 (traversal RwFrameForAllObjects
// berulang + global HandlingManager + gate flags),
// SetEditableMaterialsCB 752 (traversal material
// besar), dan sisa daftar hindari wave39-134 utuh
// (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ
// draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader sebagai klaim, CGlass/
// C3dMarkers/CMirrors, im3dpipe sebagai klaim,
// callback traversal Clump/Ped/Models lain,
// CustomBuilding renderer gate, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware sebagai klaim, p2core, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service,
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
// kantong wave92-134 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.358 ala
// wave92/111/114/117-135; Models tersisa 20 baris
// orkestrasi/traversal/dtor/SetEditableMaterialsCB
// 752/SetVehicleComponentFlags 384, jangan paksa;
// orkestrasi SetRenderPipelines/
// SetAtomicRenderCallbacks/SetCarCustomPlate dan
// traversal 56/52 tetap ditolak. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: atomic null (deref lane frame tanpa
// guard), name null dari GetFrameNodeName
// (argumen strcmp/strstr/strncmp null, perekam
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
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w135_realheli CVehicleModelInfo::
//                 SetAtomicRendererCB_RealHeli
//                 0x45F50C
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis; oracle
// w58_hide_damaged belum di-run ulang sesudah fix
// HideDamaged wave133, dan case w134_plain belum
// di-run ulang sesudah refactor helper wave135
// (badan plain sesudah fix 244 byte urutan sink
// identik, tetapi bukti perangkatnya tetap belum
// ada). Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.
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

namespace wave135 {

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
void* g_claimFn[2] = {nullptr, nullptr};
// Nilai slot GOT alamat callback per sisi:
// 0 REALLYLOW, 1 ALPHA, 2 HI, 3 ROTOR, 4 TAIL,
// 5 HASALPHA.
void* g_cbAddr[2][6] = {};
const char* kCbTag[6] = {"REALLYLOW", "ALPHA", "HI",
                         "ROTOR",     "TAIL",  "HASALPHA"};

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
// 14 strstr "_dam": isi NAME2="mut_ok"
// 15 SetAtomicFlag: byte flags ATOMIC0=0x5A
// 16 ForAllMaterials: reentransi ATOMIC1
// 17 GetFrameNodeName ke-1: reentransi ATOMIC1
// 18 strstr ke-1: reentransi ATOMIC1
// 19 SetAtomicRenderCallback: reentransi ATOMIC1
// 20 ForAllMaterials: lane geometry ATOMIC0=GEO1
// 21 strcmp ke-1: reentransi ATOMIC1
// 22 GetFrameNodeName ke-1: lane geometry=GEO1
// 23 strcmp ke-1: lane frame ATOMIC0=FRAME1
// 24 strcmp ke-1: isi NAME0="x_vlo"
// 25 strcmp ke-2: lane frame ATOMIC0=FRAME1
// 27 strstr ke-1: isi NAME0="windscreen"
void callClaimNested();
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11 || atMode == 12 || atMode == 13 ||
        atMode == 23 || atMode == 25) {
        wr<void*>(F.atomic[0], 0x08, ptrByTag(4));
    } else if (atMode == 14) {
        std::strncpy(F.name[2], "mut_ok", 31);
    } else if (atMode == 15) {
        F.atomic[0][0x02] = 0x5A;
    } else if (atMode == 16 || atMode == 17 || atMode == 18 ||
               atMode == 19 || atMode == 21) {
        callClaimNested();
    } else if (atMode == 20 || atMode == 22) {
        wr<void*>(F.atomic[0], 0x30, ptrByTag(6));
    } else if (atMode == 24) {
        std::strncpy(F.name[0], "x_vlo", 31);
    } else if (atMode == 27) {
        std::strncpy(F.name[0], "windscreen", 31);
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
    if (g_strstrCount == 1) {
        maybeMutate(18);
        maybeMutate(27);
    }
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
        maybeMutate(23);
        maybeMutate(24);
    }
    if (g_strcmpCount == 2) maybeMutate(25);
    return r;
}
int rec_Strncmp(const char* a, const char* b, size_t n) {
    ++g_strncmpCount;
    int r = std::strncmp(a, b, n);
    out("strncmp[sink](a=" + tagNamePtr(a) + ":" + std::string(a) +
        ",b=" + std::string(b) + ",n=" + num((long long)n) +
        ",sign=" + num((r > 0) - (r < 0)) + ")");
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

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_ZN17CVehicleModelInfo28SetAtomicRendererCB_"
        "RealHeliEP8RpAtomicPv";
    const unsigned addr = 0x45F50Cu;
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
            "w135 orig base+alamat ledger");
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
              "w135 slot GOT GetFrameNodeName");
    patchBoth("strstr", reinterpret_cast<void*>(&rec_Strstr),
              "w135 slot GOT strstr");
    patchBoth("strcmp", reinterpret_cast<void*>(&rec_Strcmp),
              "w135 slot GOT strcmp");
    patchBoth("strncmp", reinterpret_cast<void*>(&rec_Strncmp),
              "w135 slot GOT strncmp");
    patchBoth("_Z25RpGeometryForAllMaterialsP10RpGeometry"
              "PFP10RpMaterialS2_PvES3_",
              reinterpret_cast<void*>(&rec_ForAllMaterials),
              "w135 slot GOT RpGeometryForAllMaterials");
    patchBoth("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
              "EP8RpAtomicPFS1_S1_E",
              reinterpret_cast<void*>(&rec_SetRenderCallback),
              "w135 slot GOT SetAtomicRenderCallback");
    patchBoth("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict",
              reinterpret_cast<void*>(&rec_SetAtomicFlag),
              "w135 slot GOT SetAtomicFlag");
    // Slot alamat callback: wajib >=1 per DSO per
    // callback (rev wajib nama rev_ mangle BENAR),
    // semua nilai sama bukan-null, orig base+alamat
    // ledger, SENGAJA tidak dipatch.
    const char* cbName[6] = {
        "_ZN18CVisibilityPlugins30RenderVehicleReallyLow"
        "DetailCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins28RenderVehicleHiDetail"
        "AlphaCBEP8RpAtomic",
        "_ZN18CVisibilityPlugins23RenderVehicleHiDetail"
        "CBEP8RpAtomic",
        "_ZN18CVisibilityPlugins22RenderHeliRotorAlpha"
        "CBEP8RpAtomic",
        "_ZN18CVisibilityPlugins26RenderHeliTailRotor"
        "AlphaCBEP8RpAtomic",
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCB"
        "EP10RpMaterialPv"};
    const unsigned cbAddr[6] = {0x6FA1E8u, 0x6FA4D0u, 0x6FA3ACu,
                                0x6FA768u, 0x6FA8A8u, 0x45F400u};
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
            c.check(good, "w135 slot GOT alamat callback");
            if (!good) ok = false;
            g_cbAddr[side][k] = value;
        }
    }
    c.check(ok, "w135 GOT patch realheli");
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

void runRealHeli(dt::Ctx& c, void* fn[2]) {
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
    // Rotor persis + _dam: strcmp kedua/forall/
    // strncmp/strstr _vlo absen, getname=2, flag=2.
    script(c,
           {"strcmp[sink](a=NAME0+0:moving_rotor,"
            "b=moving_rotor,sign=0)",
            "cb=ROTOR",
            "strstr[sink](a=NAME1+0:door_dam,b=_dam,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=2,"
            "flagsByte=00)",
            "getname=2 strstr=1 forall=0 setcb=1 strcmp=1 "
            "strncmp=0 setflag=1",
            "flags0=00", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "b=moving_rotor2", "b=_vlo",
            "RpGeometryForAllMaterials[sink]", "strncmp[sink]",
            "b=_ok"},
           "w135 rotor dam",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // Rotor + bukan-_dam + _ok: REFETCH getname=3.
    script(c,
           {"cb=ROTOR",
            "strstr[sink](a=NAME1+0:door,b=_dam,off=-1)",
            "strstr[sink](a=NAME2+0:door_ok,b=_ok,off=4)",
            "SetAtomicFlag[sink](atomic=ATOMIC0,flag=1,"
            "flagsByte=a5)",
            "getname=3 strstr=2 forall=0", "flags0=a5"},
           {"BADPTR", "BADCB", "b=moving_rotor2", "b=_vlo",
            "RpGeometryForAllMaterials[sink]", "strncmp[sink]"},
           "w135 rotor ok refetch",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Tail persis: strcmp1 sign=1, strcmp2 sign=0,
    // cb=TAIL, _dam.
    script(c,
           {"strcmp[sink](a=NAME0+0:moving_rotor2,"
            "b=moving_rotor,sign=1)",
            "strcmp[sink](a=NAME0+0:moving_rotor2,"
            "b=moving_rotor2,sign=0)",
            "cb=TAIL", "getname=2 strstr=1 forall=0",
            "strcmp=2", "flag=2,flagsByte=00"},
           {"BADPTR", "BADCB", "b=_vlo",
            "RpGeometryForAllMaterials[sink]", "strncmp[sink]",
            "b=_ok"},
           "w135 tail dam",
           [&](int side) {
               setName(0, "moving_rotor2");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // Tail + _ok refetch.
    script(c,
           {"cb=TAIL", "getname=3", "flag=1,flagsByte=a5"},
           {"BADPTR", "BADCB", "b=_vlo",
            "RpGeometryForAllMaterials[sink]"},
           "w135 tail ok refetch",
           [&](int side) {
               setName(0, "moving_rotor2");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Near-miss rotor lebih panjang: dua strcmp
    // sign=1, fallthrough alpha=1 -> ALPHA.
    script(c,
           {"a=NAME0+0:moving_rotorX,b=moving_rotor,sign=1",
            "a=NAME0+0:moving_rotorX,b=moving_rotor2,sign=1",
            "cb=ALPHA", "forall=1", "strncmp=0"},
           {"BADPTR", "BADCB", "cb=ROTOR", "cb=TAIL",
            "strncmp[sink]"},
           "w135 near miss rotorX alpha",
           [&](int side) {
               setName(0, "moving_rotorX");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // Near-miss rotor lebih pendek: sign=-1/-1,
    // alpha=0 -> HI.
    script(c,
           {"a=NAME0+0:moving_roto,b=moving_rotor,sign=-1",
            "a=NAME0+0:moving_roto,b=moving_rotor2,sign=-1",
            "cb=HI", "forall=1", "strncmp=1"},
           {"BADPTR", "BADCB", "cb=ROTOR", "cb=TAIL"},
           "w135 near miss roto hi",
           [&](int side) {
               setName(0, "moving_roto");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Fallthrough _vlo + _dam: REALLYLOW, getname=2
    // (tanpa refetch nama sebelum _vlo).
    script(c,
           {"strstr[sink](a=NAME0+0:wheel_vlo,b=_vlo,off=5)",
            "cb=REALLYLOW", "strcmp=2",
            "getname=2 strstr=2 forall=0", "flag=2"},
           {"BADPTR", "BADCB",
            "RpGeometryForAllMaterials[sink]", "strncmp[sink]",
            "b=_ok"},
           "w135 fallthrough vlo dam",
           [&](int side) {
               setName(0, "wheel_vlo");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               call(side, 0, dataOf(side));
           });
    // Fallthrough _vlo + _ok: getname=3.
    script(c,
           {"cb=REALLYLOW", "getname=3 strstr=3", "flag=1"},
           {"BADPTR", "BADCB",
            "RpGeometryForAllMaterials[sink]"},
           "w135 fallthrough vlo ok",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Fallthrough alpha=1: ALPHA, strncmp absen.
    script(c,
           {"RpGeometryForAllMaterials[sink](geometry=GEO0,"
            "cb=HASALPHA,dataInit=00)",
            "cb=ALPHA", "getname=3", "strncmp=0 setflag=0"},
           {"BADPTR", "BADCB", "strncmp[sink]",
            "SetAtomicFlag[sink]"},
           "w135 fallthrough alpha",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               queueName(0); queueName(1); queueName(1);
               queueAlpha(1);
               call(side, 0, dataOf(side));
           });
    // Fallthrough windscreen alpha=0: ALPHA.
    script(c,
           {"strncmp[sink](a=NAME0+0:windscreen,"
            "b=windscreen,n=10,sign=0)",
            "cb=ALPHA", "forall=1", "strncmp=1"},
           {"BADPTR", "BADCB", "cb=HI"},
           "w135 fallthrough windscreen",
           [&](int side) {
               setName(0, "windscreen");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Windscreen variasi tiga panggilan fallthrough.
    script(c,
           {"a=NAME0+0:windscreen_long,b=windscreen,n=10,"
            "sign=0",
            "a=NAME2+0:windscree,b=windscreen,n=10,sign=-1",
            "a=NAME4+0:xwindscreen,b=windscreen,n=10,sign=1",
            "forall=3", "strncmp=3", "setcb=3", "strcmp=6"},
           {"BADPTR", "BADCB"},
           "w135 windscreen variasi",
           [&](int side) {
               setName(0, "windscreen_long");
               setName(1, "door");
               setName(2, "windscree");
               setName(3, "door");
               setName(4, "xwindscreen");
               setName(5, "door");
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
    // Fallthrough hi + _dam.
    script(c,
           {"cb=HI", "forall=1", "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok"},
           "w135 fallthrough hi dam",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0);
               queueName(1);
               queueAlpha(0);
               call(side, 0, dataOf(side));
           });
    // Byte alpha 2 dan 0x80 bukan-nol.
    script(c,
           {"forall=2", "setcb=2", "getname=6", "strncmp=0",
            "strcmp=4"},
           {"BADPTR", "BADCB", "cb=HI", "strncmp[sink]"},
           "w135 alpha byte 2/80",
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
    // Nama _vlo+_dam+_ok: _dam menang.
    script(c,
           {"cb=REALLYLOW", "getname=2", "flag=2"},
           {"BADPTR", "BADCB", "b=_ok",
            "RpGeometryForAllMaterials[sink]"},
           "w135 vlo dam ok satu nama",
           [&](int side) {
               setName(0, "a_vlo_dam_ok");
               queueName(0);
               queueName(0);
               call(side, 0, dataOf(side));
           });
    // Nama kosong alpha=0: HI.
    script(c,
           {"cb=HI", "getname=3", "setflag=0",
            "b=windscreen,n=10,sign=-1"},
           {"BADPTR", "BADCB", "SetAtomicFlag[sink]"},
           "w135 nama kosong",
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
           {"BADPTR", "BADCB",
            "RpGeometryForAllMaterials[sink]"},
           "w135 vlo ok persis",
           [&](int side) {
               setName(0, "_vlo");
               setName(1, "door");
               setName(2, "_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 0, dataOf(side));
           });
    // Near-miss semua probe: HI.
    script(c,
           {"cb=HI", "getname=3", "setflag=0"},
           {"BADPTR", "BADCB", "off=0", "off=1", "off=2",
            "SetAtomicFlag[sink]"},
           "w135 near miss",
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
    // Data DATA/null/SENTINEL tidak dideref (rotor).
    script(c,
           {"getname=6 strstr=3 forall=0 setcb=3",
            "strcmp=3", "setflag=3"},
           {"BADPTR", "BADCB"},
           "w135 data variasi",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "x_dam");
               for (int i = 0; i < 3; ++i) {
                   queueName(0);
                   queueName(1);
               }
               call(side, 0, dataOf(side));
               call(side, 0, nullptr);
               call(side, 0, ptrByTag(8));
           });
    // ATOMIC1/FRAME1 tail + _ok.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME1)",
            "cb=TAIL",
            "SetAtomicFlag[sink](atomic=ATOMIC1,flag=1",
            "kembali=ATOMIC1", "flags1=a5"},
           {"BADPTR", "BADCB"},
           "w135 atomic1 tail ok",
           [&](int side) {
               setName(0, "moving_rotor2");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0);
               queueName(1);
               queueName(2);
               call(side, 1, dataOf(side));
           });
    // Lane geometry SENTINEL/null diteruskan ForAll.
    script(c,
           {"geometry=SENTINEL", "geometry=null", "forall=2"},
           {"BADPTR", "BADCB"},
           "w135 geometry sentinel null",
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
           "w135 frame sentinel null",
           [&](int side) {
               setName(0, "moving_rotor");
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
           "w135 hasil forall dibuang",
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
            "frame0=FRAME1", "getname=3", "cb=ROTOR"},
           {"BADPTR", "BADCB"},
           "w135 mutasi lane frame getname1",
           [&](int side) {
               setName(0, "moving_rotor");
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
            "frame0=FRAME1", "flag=1", "cb=TAIL"},
           {"BADPTR", "BADCB"},
           "w135 mutasi lane frame setcb",
           [&](int side) {
               setName(0, "moving_rotor2");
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
           "w135 mutasi lane frame ekor refetch",
           [&](int side) {
               setName(0, "moving_rotor");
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
           "w135 mutasi isi buffer refetch",
           [&](int side) {
               setName(0, "moving_rotor");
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
           "w135 mutasi setflag flags",
           [&](int side) {
               setName(0, "moving_rotor2");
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
           "w135 mutasi lane geometry forall",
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
           "w135 mutasi lane geometry getname1",
           [&](int side) {
               setName(0, "body");
               setName(1, "x_dam");
               queueName(0); queueName(1);
               queueAlpha(1);
               g_pre.mutateMode = 22;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame di strcmp pertama: fallthrough
    // tetap nama probe (_vlo), ekor FRAME1, getname=2
    // (bukti nama dipakai ulang, tanpa refetch).
    script(c,
           {"mutasi(mode=23)", "cb=REALLYLOW", "getname=2",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "flag=2"},
           {"BADPTR", "BADCB",
            "RpGeometryForAllMaterials[sink]"},
           "w135 mutasi lane frame strcmp1 reuse nama",
           [&](int side) {
               setName(0, "wheel_vlo");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               g_pre.mutateMode = 23;
               call(side, 0, dataOf(side));
           });
    // Mutasi lane frame di strcmp kedua: fallthrough
    // alpha dari nama probe, ekor FRAME1, getname=3.
    script(c,
           {"mutasi(mode=25)", "cb=ALPHA", "getname=3",
            "GetFrameNodeName[sink](frame=FRAME1)",
            "frame0=FRAME1", "flag=1"},
           {"BADPTR", "BADCB", "strncmp[sink]"},
           "w135 mutasi lane frame strcmp2 reuse nama",
           [&](int side) {
               setName(0, "body");
               setName(1, "door");
               setName(2, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueAlpha(1);
               g_pre.mutateMode = 25;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi NAME0 di strcmp pertama sesudah hasil
    // dihitung: strstr _vlo sesudahnya kena.
    script(c,
           {"mutasi(mode=24)",
            "a=NAME0+0:body,b=moving_rotor,sign=-1",
            "a=NAME0+0:x_vlo,b=moving_rotor2,sign=1",
            "cb=REALLYLOW", "forall=0", "getname=2"},
           {"BADPTR", "BADCB", "cb=ALPHA", "cb=HI",
            "RpGeometryForAllMaterials[sink]"},
           "w135 mutasi nama strcmp1",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               g_pre.mutateMode = 24;
               call(side, 0, dataOf(side));
           });
    // Mutasi isi NAME0 di strstr _vlo sesudah hasil
    // dihitung: strncmp windscreen sesudahnya kena.
    script(c,
           {"mutasi(mode=27)",
            "strstr[sink](a=NAME0+0:body,b=_vlo,off=-1)",
            "a=NAME0+0:windscreen,b=windscreen,n=10,sign=0",
            "cb=ALPHA", "getname=2"},
           {"BADPTR", "BADCB", "cb=HI", "cb=REALLYLOW"},
           "w135 mutasi nama strstr vlo",
           [&](int side) {
               setName(0, "body");
               setName(1, "door_dam");
               queueName(0); queueName(1);
               queueAlpha(0);
               g_pre.mutateMode = 27;
               call(side, 0, dataOf(side));
           });
    // Reentransi ForAll: dalam rotor+_dam, luar alpha.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali=ATOMIC1",
            "cb=ROTOR", "cb=ALPHA", "getname=5", "strcmp=3",
            "setcb=2"},
           {"BADPTR", "BADCB"},
           "w135 reentransi forall",
           [&](int side) {
               setName(0, "body");
               setName(1, "moving_rotor");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1);
               g_pre.mutateMode = 16;
               call(side, 0, dataOf(side));
           });
    // Reentransi GetFrameNodeName pertama: dalam
    // rotor+_dam dulu, luar _vlo+_ok.
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali=ATOMIC1",
            "cb=ROTOR", "cb=REALLYLOW", "getname=5",
            "strcmp=3", "setcb=2", "setflag=2"},
           {"BADPTR", "BADCB"},
           "w135 reentransi getname",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "x_dam");
               setName(2, "x_vlo");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               g_pre.mutateMode = 17;
               call(side, 0, dataOf(side));
           });
    // Reentransi strcmp pertama: dalam rotor+_dam,
    // luar fallthrough alpha.
    script(c,
           {"mutasi(mode=21)", "reentransi-kembali=ATOMIC1",
            "cb=ROTOR", "cb=ALPHA", "getname=5", "strcmp=3",
            "setcb=2"},
           {"BADPTR", "BADCB"},
           "w135 reentransi strcmp",
           [&](int side) {
               setName(0, "body");
               setName(1, "moving_rotor");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               queueAlpha(1);
               g_pre.mutateMode = 21;
               call(side, 0, dataOf(side));
           });
    // Reentransi strstr pertama (_vlo): dalam
    // tail+_dam, luar reallylow+_ok.
    script(c,
           {"mutasi(mode=18)", "reentransi-kembali=ATOMIC1",
            "cb=TAIL", "cb=REALLYLOW", "getname=5",
            "strcmp=4", "setcb=2"},
           {"BADPTR", "BADCB"},
           "w135 reentransi strstr",
           [&](int side) {
               setName(0, "x_vlo");
               setName(1, "moving_rotor2");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               g_pre.mutateMode = 18;
               call(side, 0, dataOf(side));
           });
    // Reentransi SetAtomicRenderCallback: dalam
    // _vlo+_dam, luar rotor+_ok.
    script(c,
           {"mutasi(mode=19)", "reentransi-kembali=ATOMIC1",
            "cb=ROTOR", "cb=REALLYLOW", "getname=5",
            "strcmp=3", "setcb=2", "setflag=2"},
           {"BADPTR", "BADCB"},
           "w135 reentransi setcb",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "x_vlo");
               setName(2, "x_dam");
               setName(3, "door");
               setName(4, "door_ok");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               g_pre.mutateMode = 19;
               call(side, 0, dataOf(side));
           });
    // Dua panggilan: rotor+_ok lalu _vlo+_dam.
    script(c,
           {"getname=5", "setcb=2", "setflag=2",
            "flags0=00", "strcmp=3"},
           {"BADPTR", "BADCB"},
           "w135 dua panggilan",
           [&](int side) {
               setName(0, "moving_rotor");
               setName(1, "door");
               setName(2, "door_ok");
               setName(3, "x_vlo");
               setName(4, "x_dam");
               queueName(0); queueName(1); queueName(2);
               queueName(3); queueName(4);
               call(side, 0, dataOf(side));
               call(side, 0, dataOf(side));
           });
}

} // namespace wave135

DT_TEST(wave135, w135_realheli,
        "_ZN17CVehicleModelInfo28SetAtomicRendererCB_RealHeliEP8RpAtomicPv") {
    void* fn[2] = {nullptr, nullptr};
    wave135::Sides sides;
    if (!wave135::setup(c, sides, fn)) return;
    wave135::runRealHeli(c, fn);
}
