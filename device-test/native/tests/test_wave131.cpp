// Differential A/B wave 131: kandidat wave130
// CVehicleModelInfo::SetEnvironmentMapCB 124 byte
// 0x46083C + SetAtomicRendererCB_Heli 128 byte
// 0x45F804 (keduanya TU
// ModelInfo/VehicleModelInfo.cpp) = 2 simbol,
// 252 byte, 2 badan, 2 case. HEAD 6b21a2f
// (wave130), verified 12.636/18.265 (69,18%),
// cases 15.298.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.366 baris / 1.342 nama unik /
// 894.860 byte, semuanya `reversed`; sesudah file ini
// 1.364 / 1.340 / 894.608, cases 15.298 -> 15.300.
// Rekonsiliasi: klaim DT_TEST menutup 16.899 baris
// (12.636 verified + 4.263 reversed menunggu lulus
// perangkat); sesudah file ini 16.901 (12.636 +
// 4.265). Models 28/6.604 -> 26/6.352. Kantong
// wave92-130 tuntas per simbol diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// RpGeometryForAllMaterials/RpClumpForAllAtomics, yang
// tidak diklaim), dan seluruh perilaku badannya
// teramati persis di sink GOT kedua DSO + state
// fabrikasi + global fabrikasi per sisi.
// SetEnvironmentMapCB: data == 0xFFFF persis kata
// 64-bit penuh (cmp x1,x8; 0xFFFE/0x10000/
// 0x10000FFFF/-1 bukan sentinel) ->
// RpMatFXMaterialSetEffects(material,0) saja,
// GetEffects/global/lane texture tidak disentuh.
// Selain itu GetEffects(material) cmp w0,#2 kata
// penuh; !=2 -> tidak ada sink lain. ==2 ->
// RpMatFXMaterialSetEnvMapFrame(material,
// pMatFxIdentityFrame), lalu lane texture
// *(material+0x00) dibaca SESUDAH sink itu: null ->
// RpMaterialSetTexture(material,gpWhiteTexture),
// bukan-null (termasuk SENTINEL 0x1000) -> absen;
// terakhir RpMatFXMaterialSetEnvMapCoefficient
// (material,0.25f) bit s0 persis 0x3E800000 dilog.
// Selalu kembali material, hasil semua sink dibuang,
// data selain sentinel tidak dideref.
// SetAtomicRendererCB_Heli: frame=*(atomic+0x08),
// name=GetFrameNodeName(frame), strncmp(name,
// "toprotor",8) cbz w0 -> callback
// RenderHeliRotorAlphaCB; selain itu strncmp(name,
// "rearrotor",9) cbz w0 -> RenderHeliTailRotorAlphaCB;
// selain itu callback null. Tepat satu
// CVisibilityPlugins::SetAtomicRenderCallback(atomic,
// callback), kembali atomic, data tidak dideref.
// Perekam strncmp adalah model diff unsigned-char
// persis (berhenti di NUL/beda/n, nilai nyata,
// gate cbz w0 kata penuh kedua sisi); argumen b
// dilog isi literal + n, jadi literal+n terbukti,
// bukan hanya cabangnya. Alamat callback ditag
// ROTOR/TAIL hanya bila sama persis dengan nilai
// slot GOT alamat callback sisi itu (slot sengaja
// tidak dipatch), jadi alamat salah terlihat
// BADCB. Perilaku di seberang sink (plugin MatFX,
// isi texture/frame, node-name plugin, render
// callback heli asli) tidak diklaim di sini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// VehicleModelInfo.cpp, jadwal rev identik orig
// kedua badan modulo prolog):
// - SetEnv orig: orr w8,#0xffff, cmp x1,x8, b.eq ->
//   mov w1,wzr, bl PLT 0x225160 SetEffects
//   (JUMP_SLOT 0x843960
//   _Z25RpMatFXMaterialSetEffectsP10RpMaterial
//   20RpMatFXMaterialFlags). Non-sentinel: bl PLT
//   0x223860 GetEffects (JUMP_SLOT 0x842CE0
//   _Z25RpMatFXMaterialGetEffectsPK10RpMaterial),
//   cmp w0,#2 b.ne akhir; adrp 0xB8E000 + ldr
//   [x8,#0xB68] pMatFxIdentityFrame 0xB8EB68
//   (symtab b _ZL19pMatFxIdentityFrame, adrp
//   langsung tanpa GOT), bl PLT 0x21F110
//   SetEnvMapFrame (JUMP_SLOT 0x840938
//   _Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterial
//   P7RwFrame); ldr x8,[x19] lane texture, cbnz ->
//   lewati; GOT 0x850D58 (GLOB_DAT gpWhiteTexture
//   -> 0xB8DB38) ldr x8 lalu ldr x1,[x8], bl PLT
//   0x218FE0 RpMaterialSetTexture (JUMP_SLOT
//   0x83D8A0 _Z20RpMaterialSetTextureP10RpMaterial
//   P9RwTexture); fmov s0,#0.25, bl PLT 0x219760
//   SetEnvMapCoefficient (JUMP_SLOT 0x83DC60
//   _Z35RpMatFXMaterialSetEnvMapCoefficient
//   P10RpMaterialf); kembali material. Rev sama
//   persis: cmp x1,#0xffff, CALL26 empat sink
//   MatFX nama polos C (deklarasi extern "C" di
//   VehicleModelInfo.h; definisi rev RpMatFx.cpp
//   mangled _Z25/_Z29/_Z35 jadi ref polos ini tidak
//   terdefinisi di libdtrev, di-stub gen_stubs,
//   slot GOT nama polos sisi rev) + CALL26
//   _Z20RpMaterialSetTexture, adrp .bss
//   pMatFxIdentityFrame lokal anonim
//   _ZN12_GLOBAL__N_119pMatFxIdentityFrameE
//   (satu-satunya definisi nama itu di source/ --
//   aturan globalize build membuatnya
//   rev__ZN12_GLOBAL__N_119pMatFxIdentityFrameE
//   deterministik), ADR_GOT_PAGE gpWhiteTexture
//   (ref ter-rename rev_gpWhiteTexture oleh
//   objcopy redefine-syms karena storage
//   InitOverlay asm("gpWhiteTexture") terdefinisi
//   di libdtrev; terverifikasi host pola rename
//   ref tak-terdefinisi), lane texture + cbnz +
//   fmov 0.25 sama. Tidak ada divergensi
//   jadwal/reload yang perlu dinyatakan: urutan
//   muat global/lane terhadap sink identik.
// - Heli orig: ldr x0,[x19,#8] frame, bl PLT
//   0x220FD0 GetFrameNodeName (JUMP_SLOT 0x841898
//   _Z16GetFrameNodeNameP7RwFrame); adrp/add
//   literal 0x745950 "toprotor", w2=8, bl PLT
//   0x22B6A0 strncmp (JUMP_SLOT 0x846C00), cbz w0
//   -> GOT 0x851FE0 (GLOB_DAT
//   _ZN18CVisibilityPlugins22RenderHeliRotorAlphaCB
//   EP8RpAtomic -> 0x6FA768); selain itu literal
//   0x745959 "rearrotor", w2=9, strncmp lagi, cbz
//   w0 -> GOT 0x8508A8 (GLOB_DAT
//   _ZN18CVisibilityPlugins26RenderHeliTailRotor
//   AlphaCBEP8RpAtomic -> 0x6FA8A8), selain itu
//   x1=xzr; bl PLT 0x22B420 SetAtomicRenderCallback
//   (JUMP_SLOT 0x846AC0
//   _ZN18CVisibilityPlugins23SetAtomicRenderCallback
//   EP8RpAtomicPFS1_S1_E); kembali atomic. Rev sama
//   persis modulo prolog: lane frame, CALL26
//   GetFrameNodeName/strncmp x2/SetAtomicRender
//   Callback, literal+n sama, ADR_GOT_PAGE dua
//   alamat callback (ref ter-rename rev_ karena
//   definisi VisibilityPlugins.cpp di libdtrev),
//   cbz w0 + csel null sama. Tanpa helper
//   inline/direct-bl: AtomicFrame/MaterialTexture
//   lane mentah saja.
// - Rev klaim: kedua definisi global tunggal
//   VehicleModelInfo.cpp -> rev__ZN17...; tidak ada
//   duplikat nama qualified/pairAt. Sink rev bernama
//   rev_ + mangled bila terdefinisi di libdtrev
//   (RpMaterialSetTexture, GetFrameNodeName,
//   SetAtomicRenderCallback, dua RenderHeli*CB);
//   empat sink MatFX nama polos C di sisi rev
//   (lihat atas); strncmp nama polos libc; slot
//   nama polos di sisi rev ikut dipatch.
// Setup gagal eksplisit bila ekspor rev_ klaim,
// orig bukan base+alamat ledger persis (keduanya
// via origFn nama global, terverifikasi dynsym T
// di alamat ledger), atau slot GOT wajib hilang di
// salah satu DSO (nama polos + awalan rev_ di sisi
// rev): tiap sink panggilan wajib >=1 slot per DSO
// (orig tepat 1 JUMP_SLOT per sink di atas;
// strncmp semua slot bernama itu di kedua DSO
// dipatch ke perekam diff dan dipulihkan sesudah
// case, kode lain yang memakai slot itu tidak
// jalan selama case). Slot ALAMAT callback heli
// wajib >=1 per DSO per callback (rev wajib nama
// rev_), semua nilainya sama dan bukan-null, orig
// wajib base+0x6FA768/base+0x6FA8A8; slot alamat
// ini SENGAJA TIDAK dipatch. Global fabrikasi:
// pMatFxIdentityFrame orig base+0xB8EB68 (adrp
// langsung, tanpa GOT kedua sisi -- asimetri
// dinyatakan: alamat rev lewat ekspor globalize
// revFn, bukan slot), gpWhiteTexture orig
// base+0xB8DB38 + rev revFn("gpWhiteTexture")
// storage libdtrev, dengan verifikasi slot GOT
// gpWhiteTexture/rev_gpWhiteTexture >=1 per DSO
// nilainya alamat storage sisi itu, tidak dipatch.
// Nilai lama kedua global disimpan dan dipulihkan
// sesudah case; seed per skrip per sisi.
//
// Fabrikasi per sisi: material[2] 0x40 (lane
// texture +0x00), atomic[2] 0x80 (lane frame
// +0x08), frame[2] 0x40, texture[2] 0x20,
// name[4][32], dataObj 0x30; seed pola sama kedua
// sisi (ident=FRAME1, white=TEX1 bawaan), oracle
// log+state persis (hash lane penunjuk dimask, tag
// lane/global dilog terpisah) + model-check
// hadir/absen per skrip. Perekam GetEffects kembali
// antrean int32 preset (habis = 0); GetFrameNodeName
// kembali antrean buffer nama preset; perekam lain
// kembali penunjuk preset yang dibuang klaim.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 GetEffects mengisi lane
// texture MAT0=TEX0 (lane dibaca sesudah sink);
// 12 GetEffects mengganti global ident=FRAME0
// (global dimuat sesudah sink); 13 SetEnvMapFrame
// mengganti global white=TEX0 (white dimuat
// sesudah sink); 14 SetEnvMapFrame mengisi lane
// texture MAT0=TEX0 (SetTexture jadi absen);
// 15 SetEffects reentransi klaim bersarang
// MAT1/data non-sentinel; 16 GetEffects reentransi
// klaim bersarang MAT1 sentinel sebelum nilai luar
// kembali; 17 SetTexture mengosongkan lane texture
// MAT0 + white=null sesudah dibaca; 21 strncmp
// pertama mengganti isi buffer nama jadi
// "rearrotorX" (strncmp kedua membaca buffer sama);
// 22 GetFrameNodeName mengganti lane frame
// ATOMIC0=FRAME1 (lane tidak dibaca ulang);
// 23 SetAtomicRenderCallback reentransi klaim
// bersarang ATOMIC1; 24 strncmp reentransi klaim
// bersarang ATOMIC1; 25 GetFrameNodeName reentransi
// klaim bersarang ATOMIC1 sebelum nama luar kembali
// (antrean nama: dalam dulu, luar sesudahnya).
// Jadwal/reload/gate lain tidak diskrip; preset
// sink hanya penunjuk/int/nama fabrikasi yang
// dibuang/dibaca klaim apa adanya.
//
// Yang ditolak gelombang ini: saudara Models
// SetRenderPipelines 124 0x45E334 /
// SetAtomicRenderCallbacks 140 0x45E2A8 /
// SetCarCustomPlate 140 0x45EC44 (orkestrasi/gate
// clump, bukan termurah jujur), Im2DRenderQuad 120
// 0x6DBE74 (RwIm2D hindari), CShadowCamera D1/D2
// 4 byte alias satu badan (dtor hindari),
// DrawBorderAroundTexture 8 (gate stub), saudara
// traversal SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (traversal
// murni, tetap ditolak), dan sisa daftar hindari
// wave39-130 utuh (CCheat, NVEvent/AppEventHandler/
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
// keluarga hindari, kantong wave92-130 tuntas per
// simbol diambil).
// Kandidat berikutnya: saudara Models
// SetAtomicRendererCB_BigVehicle 212 0x45F63C dan/
// atau SetAtomicRendererCB_Train 212 0x45F884
// (keluarga sama, sink lebih banyak: HasAlpha/
// HideDamaged strstr + callback lebih banyak),
// dinilai per sink/global; SetRenderPipelines 124 /
// SetAtomicRenderCallbacks 140 / SetCarCustomPlate
// 140 kemungkinan orkestrasi/gate, jangan paksa;
// saudara traversal 56/52 tetap ditolak.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: SetEnv material null jalur effects==2
// (deref lane texture tanpa guard; jalur sentinel
// argumen sink null tidak diskrip), isi seberang
// sink tidak diklaim, global pMatFxIdentityFrame/
// gpWhiteTexture di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila ekspor/slot
// hilang atau nilai slot bukan storage sisi itu).
// Heli atomic null (deref lane frame tanpa guard),
// name null (argumen strncmp null, perekam tidak
// meniru crash libc), nama non-ASCII strncmp di
// luar model diff unsigned-char perekam (model itu
// persis untuk byte apa pun yang terjangkau n),
// isi seberang sink tidak diklaim. Slot GOT/alamat
// callback di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang/nilai bukan
// fn), dynamic-init libdtrev dineuter infra,
// fabrikasi+global di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w131_setenvmap  CVehicleModelInfo::
//                   SetEnvironmentMapCB 0x46083C
//   w131_helicb     CVehicleModelInfo::
//                   SetAtomicRendererCB_Heli 0x45F804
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

namespace wave131 {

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
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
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
    alignas(8) unsigned char material[2][0x40];
    alignas(8) unsigned char atomic[2][0x80];
    alignas(8) unsigned char frame[2][0x40];
    alignas(8) unsigned char texture[2][0x20];
    alignas(8) char name[4][32];
    alignas(8) unsigned char dataObj[0x30];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
// Alamat storage global fabrikasi per sisi (env saja).
void** g_identSlot[2] = {nullptr, nullptr};
void** g_whiteSlot[2] = {nullptr, nullptr};
// Nilai slot GOT alamat callback heli per sisi:
// [side][0]=ROTOR, [side][1]=TAIL.
void* g_cbAddr[2][2] = {{nullptr, nullptr}, {nullptr, nullptr}};

// tag: 0 null, 1/2 MAT, 3/4 ATOMIC, 5/6 FRAME,
// 7/8 TEX, 9 DATA, 10 SENTINEL
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.material[0];
    case 2: return F.material[1];
    case 3: return F.atomic[0];
    case 4: return F.atomic[1];
    case 5: return F.frame[0];
    case 6: return F.frame[1];
    case 7: return F.texture[0];
    case 8: return F.texture[1];
    case 9: return F.dataObj;
    case 10: return reinterpret_cast<void*>(uintptr_t(0x1000));
    default: return nullptr;
    }
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x1000)))
        return "SENTINEL";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.material[i]) return "MAT" + num(i);
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
        if (p == F.frame[i]) return "FRAME" + num(i);
        if (p == F.texture[i]) return "TEX" + num(i);
    }
    if (p == F.dataObj) return "DATA";
    return "BADPTR";
}
std::string tagNamePtr(const char* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 4; ++i)
        if (p >= F.name[i] && p < F.name[i] + 32)
            return "NAME" + num(i) + "+" + num(p - F.name[i]);
    return "BADPTR";
}
std::string tagCb(const void* p) {
    if (!p) return "null";
    if (p == g_cbAddr[g_side][0]) return "ROTOR";
    if (p == g_cbAddr[g_side][1]) return "TAIL";
    return "BADCB";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int sinkRetTag = 0; // hasil sink penunjuk (dibuang klaim)
    int nameIdx[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int nameOff[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int nameLen = 0;
    int namePos = 0;
    int32_t effQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int effLen = 0;
    int effPos = 0;
};
Preset g_pre;
int g_setEffCount = 0, g_getEffCount = 0, g_setFrameCount = 0;
int g_setTexCount = 0, g_setCoeffCount = 0;
int g_getNameCount = 0, g_cmpCount = 0, g_setCbCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.material[i], 0x50 + i, sizeof F.material[i]);
        wr<void*>(F.material[i], 0x00, nullptr);
        std::memset(F.atomic[i], 0x60 + i, sizeof F.atomic[i]);
        wr<void*>(F.atomic[i], 0x08, F.frame[i]);
        std::memset(F.frame[i], 0x70 + i, sizeof F.frame[i]);
        std::memset(F.texture[i], 0x80 + i, sizeof F.texture[i]);
    }
    for (int i = 0; i < 4; ++i)
        std::memset(F.name[i], 0, sizeof F.name[i]);
    std::memset(F.dataObj, 0x77, sizeof F.dataObj);
    if (g_which == 0) {
        *g_identSlot[side] = F.frame[1];
        *g_whiteSlot[side] = F.texture[1];
    }
}
void setName(int idx, const char* s) {
    std::strncpy(g_fix[g_side].name[idx], s, 31);
}
void queueName(int idx, int off = 0) {
    if (g_pre.nameLen < 8) {
        g_pre.nameIdx[g_pre.nameLen] = idx;
        g_pre.nameOff[g_pre.nameLen] = off;
        ++g_pre.nameLen;
    }
}
void queueEff(int32_t v) {
    if (g_pre.effLen < 8) g_pre.effQueue[g_pre.effLen++] = v;
}
void setTexLane(int matIdx, int tag) {
    wr<void*>(g_fix[g_side].material[matIdx], 0x00, ptrByTag(tag));
}
void setFrameLane(int atomicIdx, int tag) {
    wr<void*>(g_fix[g_side].atomic[atomicIdx], 0x08, ptrByTag(tag));
}
void setGlobals(int identTag, int whiteTag) {
    *g_identSlot[g_side] = ptrByTag(identTag);
    *g_whiteSlot[g_side] = ptrByTag(whiteTag);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string ident = g_which == 0
                            ? tagPtr(*g_identSlot[g_side])
                            : "-";
    std::string white = g_which == 0
                            ? tagPtr(*g_whiteSlot[g_side])
                            : "-";
    out("state seteff=" + num(g_setEffCount) +
        " geteff=" + num(g_getEffCount) +
        " setframe=" + num(g_setFrameCount) +
        " settex=" + num(g_setTexCount) +
        " setcoeff=" + num(g_setCoeffCount) +
        " getname=" + num(g_getNameCount) +
        " cmp=" + num(g_cmpCount) +
        " setcb=" + num(g_setCbCount) +
        " tex0=" + tagPtr(rd<void*>(F.material[0], 0x00)) +
        " tex1=" + tagPtr(rd<void*>(F.material[1], 0x00)) +
        " frame0=" + tagPtr(rd<void*>(F.atomic[0], 0x08)) +
        " frame1=" + tagPtr(rd<void*>(F.atomic[1], 0x08)) +
        " ident=" + ident + " white=" + white +
        " hash=" + hashMasked(F.material[0], {0x00}) + "/" +
        hashMasked(F.material[1], {0x00}) + "/" +
        hashMasked(F.atomic[0], {0x08}) + "/" +
        hashMasked(F.atomic[1], {0x08}));
}

// ------------------------------------------------------------ recorders
// Mode mutasi (sekali per skrip, lihat header):
// 11 GetEffects: lane texture MAT0=TEX0
// 12 GetEffects: global ident=FRAME0
// 13 SetEnvMapFrame: global white=TEX0
// 14 SetEnvMapFrame: lane texture MAT0=TEX0
// 15 SetEffects: reentransi klaim MAT1 non-sentinel
// 16 GetEffects: reentransi klaim MAT1 sentinel
// 17 SetTexture: lane texture MAT0=null, white=null
// 21 strncmp: isi buffer nama0="rearrotorX"
// 22 GetFrameNodeName: lane frame ATOMIC0=FRAME1
// 23 SetAtomicRenderCallback: reentransi ATOMIC1
// 24 strncmp: reentransi klaim ATOMIC1
// 25 GetFrameNodeName: reentransi ATOMIC1
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11 || atMode == 14) {
        wr<void*>(F.material[0], 0x00, ptrByTag(7));
    } else if (atMode == 12) {
        *g_identSlot[g_side] = ptrByTag(5);
    } else if (atMode == 13) {
        *g_whiteSlot[g_side] = ptrByTag(7);
    } else if (atMode == 15) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.material[1], F.dataObj);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 16) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(
            F.material[1],
            reinterpret_cast<void*>(uintptr_t(0xFFFF)));
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 17) {
        wr<void*>(F.material[0], 0x00, nullptr);
        *g_whiteSlot[g_side] = nullptr;
    } else if (atMode == 21) {
        std::strncpy(F.name[0], "rearrotorX", 31);
    } else if (atMode == 22) {
        wr<void*>(F.atomic[0], 0x08, ptrByTag(6));
    } else if (atMode == 23 || atMode == 24 || atMode == 25) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic[1], F.dataObj);
        out("reentransi-kembali=" + tagPtr(inner));
    }
}
void* rec_SetEffects(void* material, int32_t effects) {
    ++g_setEffCount;
    out("RpMatFXMaterialSetEffects[sink](material=" +
        tagPtr(material) + ",effects=" + num(effects) + ")");
    maybeMutate(15);
    return ptrByTag(g_pre.sinkRetTag);
}
int32_t rec_GetEffects(void* material) {
    ++g_getEffCount;
    out("RpMatFXMaterialGetEffects[sink](material=" +
        tagPtr(material) + ")");
    maybeMutate(11);
    maybeMutate(12);
    maybeMutate(16);
    return g_pre.effPos < g_pre.effLen
               ? g_pre.effQueue[g_pre.effPos++]
               : 0;
}
void* rec_SetEnvMapFrame(void* material, void* frame) {
    ++g_setFrameCount;
    out("RpMatFXMaterialSetEnvMapFrame[sink](material=" +
        tagPtr(material) + ",frame=" + tagPtr(frame) + ")");
    maybeMutate(13);
    maybeMutate(14);
    return ptrByTag(g_pre.sinkRetTag);
}
void* rec_SetTexture(void* material, void* texture) {
    ++g_setTexCount;
    out("RpMaterialSetTexture[sink](material=" +
        tagPtr(material) + ",texture=" + tagPtr(texture) + ")");
    maybeMutate(17);
    return ptrByTag(g_pre.sinkRetTag);
}
void* rec_SetCoeff(void* material, float coeff) {
    ++g_setCoeffCount;
    uint32_t bits;
    std::memcpy(&bits, &coeff, 4);
    out("RpMatFXMaterialSetEnvMapCoefficient[sink](material=" +
        tagPtr(material) + ",coeffbits=" + hex32(bits) + ")");
    return ptrByTag(g_pre.sinkRetTag);
}
const char* rec_GetFrameNodeName(void* frame) {
    ++g_getNameCount;
    out("GetFrameNodeName[sink](frame=" + tagPtr(frame) + ")");
    maybeMutate(22);
    maybeMutate(25);
    int idx = 0, off = 0;
    if (g_pre.namePos < g_pre.nameLen) {
        idx = g_pre.nameIdx[g_pre.namePos];
        off = g_pre.nameOff[g_pre.namePos];
        ++g_pre.namePos;
    }
    return g_fix[g_side].name[idx] + off;
}
int rec_Strncmp(const char* a, const char* b, size_t n) {
    ++g_cmpCount;
    // Model diff unsigned-char persis: berhenti di
    // NUL/beda/n, selisih byte pertama yang beda.
    const unsigned char* pa =
        reinterpret_cast<const unsigned char*>(a);
    const unsigned char* pb =
        reinterpret_cast<const unsigned char*>(b);
    int diff = 0;
    for (size_t i = 0; i < n; ++i) {
        if (pa[i] != pb[i]) {
            diff = (int)pa[i] - (int)pb[i];
            break;
        }
        if (pa[i] == 0) break;
    }
    out("strncmp[sink](a=" + tagNamePtr(a) + ":" +
        std::string(a) + ",b=" + std::string(b) +
        ",n=" + num((long long)n) +
        ",diff=" + num(diff) + ")");
    maybeMutate(21);
    maybeMutate(24);
    return diff;
}
void rec_SetRenderCallback(void* atomic, void* cb) {
    ++g_setCbCount;
    out("CVisibilityPlugins::SetAtomicRenderCallback[sink]"
        "(atomic=" +
        tagPtr(atomic) + ",cb=" + tagCb(cb) + ")");
    maybeMutate(23);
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
    // Nilai lama global fabrikasi env, dipulihkan
    // sesudah case.
    void** savedSlot[4] = {nullptr, nullptr, nullptr, nullptr};
    void* savedVal[4] = {nullptr, nullptr, nullptr, nullptr};
    ~Sides() {
        for (auto& p : patches) p.restore();
        for (int i = 0; i < 4; ++i)
            if (savedSlot[i]) *savedSlot[i] = savedVal[i];
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0
            ? "_ZN17CVehicleModelInfo19SetEnvironmentMapCB"
              "EP10RpMaterialPv"
            : "_ZN17CVehicleModelInfo24SetAtomicRendererCB_Heli"
              "EP8RpAtomicPv";
    const unsigned addr = which == 0 ? 0x46083Cu : 0x45F804u;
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
            "w131 orig base+alamat ledger");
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
    // Sink MatFX: orig mangled, rev nama polos C
    // (stub libdtrev) -- coba semua varian sisi rev.
    auto patchMatFx = [&](const char* origName,
                          const char* revName, void* value,
                          const char* what) {
        int found0 = 0;
        patchName(0, origName, value, found0);
        c.check(found0 >= 1, what);
        if (found0 < 1) ok = false;
        int found1 = 0;
        patchName(1, revName, value, found1);
        patchName(1, std::string("rev_") + revName, value, found1);
        patchName(1, std::string("rev_") + origName, value, found1);
        patchName(1, origName, value, found1);
        c.check(found1 >= 1, what);
        if (found1 < 1) ok = false;
    };
    if (which == 0) {
        patchMatFx("_Z25RpMatFXMaterialSetEffectsP10RpMaterial"
                   "20RpMatFXMaterialFlags",
                   "RpMatFXMaterialSetEffects",
                   reinterpret_cast<void*>(&rec_SetEffects),
                   "w131 slot GOT SetEffects");
        patchMatFx("_Z25RpMatFXMaterialGetEffectsPK10RpMaterial",
                   "RpMatFXMaterialGetEffects",
                   reinterpret_cast<void*>(&rec_GetEffects),
                   "w131 slot GOT GetEffects");
        patchMatFx("_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterial"
                   "P7RwFrame",
                   "RpMatFXMaterialSetEnvMapFrame",
                   reinterpret_cast<void*>(&rec_SetEnvMapFrame),
                   "w131 slot GOT SetEnvMapFrame");
        patchMatFx("_Z35RpMatFXMaterialSetEnvMapCoefficient"
                   "P10RpMaterialf",
                   "RpMatFXMaterialSetEnvMapCoefficient",
                   reinterpret_cast<void*>(&rec_SetCoeff),
                   "w131 slot GOT SetEnvMapCoefficient");
        patchBoth("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture",
                  reinterpret_cast<void*>(&rec_SetTexture),
                  "w131 slot GOT RpMaterialSetTexture");
        // Global fabrikasi: ident adrp langsung kedua
        // sisi (orig base+0xB8EB68, rev ekspor
        // globalize), white GOT kedua sisi (orig
        // base+0xB8DB38, rev storage libdtrev).
        g_identSlot[0] =
            reinterpret_cast<void**>(base + 0xB8EB68u);
        g_identSlot[1] = reinterpret_cast<void**>(
            c.revFn("_ZN12_GLOBAL__N_119pMatFxIdentityFrameE"));
        g_whiteSlot[0] =
            reinterpret_cast<void**>(base + 0xB8DB38u);
        g_whiteSlot[1] =
            reinterpret_cast<void**>(c.revFn("gpWhiteTexture"));
        c.check(g_identSlot[1] != nullptr &&
                    g_whiteSlot[1] != nullptr,
                "w131 ekspor rev global env");
        if (!g_identSlot[1] || !g_whiteSlot[1]) return false;
        // Slot GOT white wajib >=1 per DSO, nilainya
        // alamat storage sisi itu, tidak dipatch.
        for (int side = 0; side < 2; ++side) {
            std::vector<void**> slots;
            if (side) {
                auto a = findGotSlots(fn[side],
                                      "rev_gpWhiteTexture");
                auto b = findGotSlots(fn[side], "gpWhiteTexture");
                slots.insert(slots.end(), a.begin(), a.end());
                slots.insert(slots.end(), b.begin(), b.end());
            } else {
                slots = findGotSlots(fn[side], "gpWhiteTexture");
            }
            bool anyStorage = false;
            for (void** slot : slots)
                if (*slot ==
                    reinterpret_cast<void*>(g_whiteSlot[side]))
                    anyStorage = true;
            c.check(!slots.empty() && anyStorage,
                    "w131 slot GOT gpWhiteTexture storage");
            if (slots.empty() || !anyStorage) ok = false;
        }
        s.savedSlot[0] = g_identSlot[0];
        s.savedSlot[1] = g_identSlot[1];
        s.savedSlot[2] = g_whiteSlot[0];
        s.savedSlot[3] = g_whiteSlot[1];
        for (int i = 0; i < 4; ++i)
            s.savedVal[i] = *s.savedSlot[i];
    } else {
        patchBoth("_Z16GetFrameNodeNameP7RwFrame",
                  reinterpret_cast<void*>(&rec_GetFrameNodeName),
                  "w131 slot GOT GetFrameNodeName");
        patchBoth("strncmp",
                  reinterpret_cast<void*>(&rec_Strncmp),
                  "w131 slot GOT strncmp");
        patchBoth("_ZN18CVisibilityPlugins23SetAtomicRenderCallback"
                  "EP8RpAtomicPFS1_S1_E",
                  reinterpret_cast<void*>(&rec_SetRenderCallback),
                  "w131 slot GOT SetAtomicRenderCallback");
        // Slot alamat callback: wajib >=1 per DSO per
        // callback (rev wajib nama rev_), semua nilai
        // sama bukan-null, orig base+alamat ledger,
        // SENGAJA tidak dipatch.
        const char* cbName[2] = {
            "_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCB"
            "EP8RpAtomic",
            "_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCB"
            "EP8RpAtomic"};
        const unsigned cbAddr[2] = {0x6FA768u, 0x6FA8A8u};
        for (int side = 0; side < 2; ++side) {
            for (int k = 0; k < 2; ++k) {
                std::string name =
                    side ? std::string("rev_") + cbName[k]
                         : cbName[k];
                std::vector<void**> slots =
                    findGotSlots(fn[side], name.c_str());
                bool good = !slots.empty();
                void* value = good ? *slots[0] : nullptr;
                for (void** slot : slots)
                    if (*slot != value || !*slot) good = false;
                if (side == 0 && value != reinterpret_cast<void*>(
                                             base + cbAddr[k]))
                    good = false;
                c.check(good, "w131 slot GOT alamat callback heli");
                if (!good) ok = false;
                g_cbAddr[side][k] = value;
            }
        }
    }
    c.check(ok, which == 0 ? "w131 GOT patch setenvmap"
                           : "w131 GOT patch helicb");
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
        g_setEffCount = g_getEffCount = g_setFrameCount = 0;
        g_setTexCount = g_setCoeffCount = 0;
        g_getNameCount = g_cmpCount = g_setCbCount = 0;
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

void runSetEnv(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* material, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(material, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    auto dataVal = [](uintptr_t v) {
        return reinterpret_cast<void*>(v);
    };
    // Sentinel persis: SetEffects(0) saja, lane
    // texture terisi tidak disentuh.
    script(c,
           {"RpMatFXMaterialSetEffects[sink](material=MAT0,"
            "effects=0)",
            "seteff=1 geteff=0", "kembali=MAT0"},
           {"BADPTR", "BADCB", "GetEffects[sink]",
            "SetEnvMapFrame[sink]", "SetTexture[sink]",
            "Coefficient[sink]"},
           "w131 setenv sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTexLane(0, 7);
               call(side, F.material[0], dataVal(0xFFFF));
           });
    // Sentinel, texture null, global preset: tetap
    // SetEffects saja, global tidak dibaca/diubah.
    script(c,
           {"effects=0", "ident=FRAME0 white=TEX0",
            "setframe=0 settex=0 setcoeff=0"},
           {"BADPTR", "BADCB", "GetEffects[sink]",
            "texture=TEX0"},
           "w131 setenv sentinel global utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGlobals(5, 7);
               call(side, F.material[0], dataVal(0xFFFF));
           });
    // Non-sentinel effects=2, texture terisi:
    // SetEnvMapFrame(ident) + coeff, SetTexture absen.
    script(c,
           {"RpMatFXMaterialGetEffects[sink](material=MAT0)",
            "SetEnvMapFrame[sink](material=MAT0,frame=FRAME1)",
            "coeffbits=3e800000", "settex=0", "kembali=MAT0"},
           {"BADPTR", "BADCB", "SetEffects[sink]",
            "RpMaterialSetTexture[sink]"},
           "w131 setenv effects2 texture terisi",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTexLane(0, 7);
               queueEff(2);
               call(side, F.material[0], dataVal(0));
           });
    // effects=2, texture null: SetTexture(white).
    script(c,
           {"SetEnvMapFrame[sink](material=MAT0,frame=FRAME1)",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=TEX1)",
            "coeffbits=3e800000", "geteff=1 setframe=1 settex=1"
            " setcoeff=1"},
           {"BADPTR", "BADCB", "SetEffects[sink]"},
           "w131 setenv effects2 texture null",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               call(side, F.material[0], F.dataObj);
           });
    // effects != 2 (1): GetEffects saja.
    script(c,
           {"GetEffects[sink](material=MAT0)",
            "seteff=0 geteff=1 setframe=0"},
           {"BADPTR", "BADCB", "SetEffects[sink]",
            "SetEnvMapFrame[sink]", "Coefficient[sink]"},
           "w131 setenv effects1",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(1);
               call(side, F.material[0], F.dataObj);
           });
    // data 0xFFFE bukan sentinel, effects=3.
    script(c,
           {"GetEffects[sink]", "geteff=1 setframe=0"},
           {"BADPTR", "BADCB", "SetEffects[sink]"},
           "w131 setenv data fffe effects3",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(3);
               call(side, F.material[0], dataVal(0xFFFE));
           });
    // data 0x10000 bukan sentinel, effects=-2 kata
    // penuh bukan 2.
    script(c,
           {"GetEffects[sink]", "geteff=1 setframe=0"},
           {"BADPTR", "BADCB", "SetEffects[sink]"},
           "w131 setenv data 10000 effects-2",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(-2);
               call(side, F.material[0], dataVal(0x10000));
           });
    // data 0x10000FFFF (bit atas) bukan sentinel,
    // effects=2, ident/white null diteruskan apa
    // adanya.
    script(c,
           {"SetEnvMapFrame[sink](material=MAT0,frame=null)",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=null)",
            "coeffbits=3e800000"},
           {"BADPTR", "BADCB", "SetEffects[sink]"},
           "w131 setenv data bit atas global null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setGlobals(0, 0);
               queueEff(2);
               call(side, F.material[0],
                    dataVal(uintptr_t(0x10000FFFFull)));
           });
    // data -1 bukan sentinel, effects=0.
    script(c,
           {"GetEffects[sink]", "geteff=1 setframe=0"},
           {"BADPTR", "BADCB", "SetEffects[sink]"},
           "w131 setenv data -1 effects0",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(0);
               call(side, F.material[0], dataVal(uintptr_t(-1)));
           });
    // Lane texture SENTINEL bukan-null: SetTexture
    // absen (cbnz kata penuh).
    script(c,
           {"tex0=SENTINEL", "settex=0 setcoeff=1"},
           {"BADPTR", "BADCB", "RpMaterialSetTexture[sink]"},
           "w131 setenv texture sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTexLane(0, 10);
               queueEff(2);
               call(side, F.material[0], dataVal(0));
           });
    // Hasil sink preset dibuang, kembali material.
    script(c,
           {"texture=TEX1", "kembali=MAT0"},
           {"BADPTR", "BADCB", "kembali=MAT1", "kembali=TEX0"},
           "w131 setenv hasil sink dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.sinkRetTag = 2;
               queueEff(2);
               call(side, F.material[0], dataVal(0));
           });
    // Mutasi GetEffects lane texture: lane dibaca
    // sesudah sink, SetTexture absen.
    script(c,
           {"mutasi(mode=11)", "tex0=TEX0", "settex=0"},
           {"BADPTR", "BADCB", "RpMaterialSetTexture[sink]"},
           "w131 setenv mutasi lane geteff",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               g_pre.mutateMode = 11;
               call(side, F.material[0], dataVal(0));
           });
    // Mutasi GetEffects global ident: global dimuat
    // sesudah sink.
    script(c,
           {"mutasi(mode=12)",
            "SetEnvMapFrame[sink](material=MAT0,frame=FRAME0)"},
           {"BADPTR", "BADCB", "frame=FRAME1"},
           "w131 setenv mutasi ident geteff",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTexLane(0, 7);
               queueEff(2);
               g_pre.mutateMode = 12;
               call(side, F.material[0], dataVal(0));
           });
    // Mutasi SetEnvMapFrame global white: white
    // dimuat sesudah sink.
    script(c,
           {"mutasi(mode=13)",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=TEX0)"},
           {"BADPTR", "BADCB", "texture=TEX1"},
           "w131 setenv mutasi white setframe",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               g_pre.mutateMode = 13;
               call(side, F.material[0], dataVal(0));
           });
    // Mutasi SetEnvMapFrame lane texture: lane
    // dibaca sesudah sink itu, SetTexture absen.
    script(c,
           {"mutasi(mode=14)", "tex0=TEX0", "settex=0"},
           {"BADPTR", "BADCB", "RpMaterialSetTexture[sink]"},
           "w131 setenv mutasi lane setframe",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               g_pre.mutateMode = 14;
               call(side, F.material[0], dataVal(0));
           });
    // Reentransi SetEffects: dalam MAT1
    // non-sentinel effects=1, luar sentinel.
    script(c,
           {"mutasi(mode=15)", "reentransi-kembali=MAT1",
            "GetEffects[sink](material=MAT1)",
            "seteff=1 geteff=1", "kembali=MAT0"},
           {"BADPTR", "BADCB", "SetEnvMapFrame[sink]"},
           "w131 setenv reentransi seteff",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(1);
               g_pre.mutateMode = 15;
               call(side, F.material[0], dataVal(0xFFFF));
           });
    // Reentransi GetEffects: dalam MAT1 sentinel
    // sebelum nilai luar (2) kembali.
    script(c,
           {"mutasi(mode=16)",
            "RpMatFXMaterialSetEffects[sink](material=MAT1,"
            "effects=0)",
            "reentransi-kembali=MAT1",
            "SetEnvMapFrame[sink](material=MAT0,frame=FRAME1)"},
           {"BADPTR", "BADCB"},
           "w131 setenv reentransi geteff",
           [&](int side) {
               Fixture& F = g_fix[side];
               setTexLane(0, 7);
               queueEff(2);
               g_pre.mutateMode = 16;
               call(side, F.material[0], dataVal(0));
           });
    // Mutasi SetTexture sesudah dibaca: state akhir
    // lane/white null, coeff tetap jalan.
    script(c,
           {"mutasi(mode=17)", "tex0=null", "white=null",
            "setcoeff=1"},
           {"BADPTR", "BADCB"},
           "w131 setenv mutasi settex",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               g_pre.mutateMode = 17;
               call(side, F.material[0], dataVal(0));
           });
    // Dua panggilan berurutan: MAT0 sentinel lalu
    // MAT1 effects=2 texture null.
    script(c,
           {"effects=0",
            "RpMaterialSetTexture[sink](material=MAT1,"
            "texture=TEX1)",
            "seteff=1 geteff=1 setframe=1 settex=1 setcoeff=1"},
           {"BADPTR", "BADCB"},
           "w131 setenv dua panggilan",
           [&](int side) {
               Fixture& F = g_fix[side];
               queueEff(2);
               call(side, F.material[0], dataVal(0xFFFF));
               call(side, F.material[1], F.dataObj);
           });
}

void runHeli(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // toprotor persis: ROTOR, strncmp kedua absen.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME0)",
            "strncmp[sink](a=NAME0+0:toprotor,b=toprotor,"
            "n=8,diff=0)",
            "SetAtomicRenderCallback[sink](atomic=ATOMIC0,"
            "cb=ROTOR)",
            "cmp=1 setcb=1", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB", "b=rearrotor"},
           "w131 heli toprotor",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotor");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Prefiks toprotor + ekor: n=8 tetap cocok.
    script(c,
           {"a=NAME0+0:toprotorX,b=toprotor,n=8,diff=0",
            "cb=ROTOR"},
           {"BADPTR", "BADCB", "b=rearrotor"},
           "w131 heli toprotor ekor",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotorX");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // rearrotor persis: diff pertama -2, kedua 0,
    // TAIL.
    script(c,
           {"b=toprotor,n=8,diff=-2",
            "b=rearrotor,n=9,diff=0", "cb=TAIL", "cmp=2"},
           {"BADPTR", "BADCB", "cb=ROTOR"},
           "w131 heli rearrotor",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "rearrotor");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Prefiks rearrotor + ekor: n=9 tetap cocok.
    script(c,
           {"a=NAME0+0:rearrotorZ,b=rearrotor,n=9,diff=0",
            "cb=TAIL"},
           {"BADPTR", "BADCB", "cb=ROTOR"},
           "w131 heli rearrotor ekor",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "rearrotorZ");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Nama lain: dua diff, callback null.
    script(c,
           {"a=NAME0+0:chassis,b=toprotor,n=8,diff=-17",
            "b=rearrotor,n=9,diff=-15", "cb=null"},
           {"BADPTR", "BADCB", "cb=ROTOR", "cb=TAIL"},
           "w131 heli chassis null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "chassis");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // toproto (kurang satu): NUL vs r diff -114.
    script(c,
           {"a=NAME0+0:toproto,b=toprotor,n=8,diff=-114",
            "cb=null"},
           {"BADPTR", "BADCB", "cb=ROTOR"},
           "w131 heli toproto pendek",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toproto");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // rearrot (kurang dua): NUL vs o diff -111 di
    // strncmp kedua.
    script(c,
           {"b=toprotor,n=8,diff=-2",
            "a=NAME0+0:rearrot,b=rearrotor,n=9,diff=-111",
            "cb=null"},
           {"BADPTR", "BADCB", "cb=TAIL"},
           "w131 heli rearrot pendek",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "rearrot");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Nama kosong: diff -116/-114, null.
    script(c,
           {"b=toprotor,n=8,diff=-116",
            "b=rearrotor,n=9,diff=-114", "cb=null"},
           {"BADPTR", "BADCB", "cb=ROTOR", "cb=TAIL"},
           "w131 heli nama kosong",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Huruf besar: strncmp peka kasus, null.
    script(c,
           {"a=NAME0+0:TOPROTOR,b=toprotor,n=8,diff=-32",
            "cb=null"},
           {"BADPTR", "BADCB", "cb=ROTOR"},
           "w131 heli huruf besar",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "TOPROTOR");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Nama offset buffer+2 cocok ROTOR.
    script(c,
           {"a=NAME0+2:toprotor,b=toprotor,n=8,diff=0",
            "cb=ROTOR"},
           {"BADPTR", "BADCB", "b=rearrotor"},
           "w131 heli nama offset",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "xxtoproto");
               std::strncpy(F.name[0], "xxtoproto", 31);
               std::memcpy(F.name[0] + 2, "toprotor", 9);
               queueName(0, 2);
               call(side, F.atomic[0], F.dataObj);
           });
    // Data sentinel-ish tidak dideref/diabaikan.
    script(c,
           {"cb=ROTOR", "kembali=ATOMIC0"},
           {"BADPTR", "BADCB"},
           "w131 heli data diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotor");
               queueName(0);
               call(side, F.atomic[0],
                    reinterpret_cast<void*>(uintptr_t(0xFFFF)));
           });
    // Lane frame FRAME1, atomic1 utuh.
    script(c,
           {"GetFrameNodeName[sink](frame=FRAME1)",
            "cb=TAIL", "frame0=FRAME1 frame1=FRAME1"},
           {"BADPTR", "BADCB"},
           "w131 heli frame1",
           [&](int side) {
               Fixture& F = g_fix[side];
               setFrameLane(0, 6);
               setName(0, "rearrotor");
               queueName(0);
               call(side, F.atomic[0], F.dataObj);
           });
    // Mutasi strncmp pertama isi buffer: strncmp
    // kedua membaca buffer sama -> TAIL.
    script(c,
           {"mutasi(mode=21)",
            "a=NAME0+0:rearrotorX,b=rearrotor,n=9,diff=0",
            "cb=TAIL"},
           {"BADPTR", "BADCB", "cb=ROTOR", "cb=null"},
           "w131 heli mutasi buffer strncmp",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "chassis");
               queueName(0);
               g_pre.mutateMode = 21;
               call(side, F.atomic[0], F.dataObj);
           });
    // Mutasi GetFrameNodeName lane frame: lane tidak
    // dibaca ulang, nama antrean tetap dipakai.
    script(c,
           {"mutasi(mode=22)", "frame0=FRAME1", "cb=ROTOR"},
           {"BADPTR", "BADCB"},
           "w131 heli mutasi lane frame",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotor");
               queueName(0);
               g_pre.mutateMode = 22;
               call(side, F.atomic[0], F.dataObj);
           });
    // Reentransi SetAtomicRenderCallback: dalam
    // ATOMIC1 rearrotor TAIL, luar ROTOR.
    script(c,
           {"mutasi(mode=23)",
            "SetAtomicRenderCallback[sink](atomic=ATOMIC1,"
            "cb=TAIL)",
            "reentransi-kembali=ATOMIC1", "getname=2 cmp=3"
            " setcb=2"},
           {"BADPTR", "BADCB"},
           "w131 heli reentransi setcb",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotor");
               setName(1, "rearrotor");
               queueName(0);
               queueName(1);
               g_pre.mutateMode = 23;
               call(side, F.atomic[0], F.dataObj);
           });
    // Reentransi strncmp: dalam ATOMIC1 toprotor,
    // luar chassis tetap null.
    script(c,
           {"mutasi(mode=24)", "cb=ROTOR",
            "reentransi-kembali=ATOMIC1", "cb=null"},
           {"BADPTR", "BADCB", "cb=TAIL"},
           "w131 heli reentransi strncmp",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "chassis");
               setName(1, "toprotor");
               queueName(0);
               queueName(1);
               g_pre.mutateMode = 24;
               call(side, F.atomic[0], F.dataObj);
           });
    // Reentransi GetFrameNodeName: antrean dalam
    // dulu (rearrotor TAIL), luar sesudahnya
    // (toprotor ROTOR).
    script(c,
           {"mutasi(mode=25)", "cb=TAIL",
            "reentransi-kembali=ATOMIC1", "cb=ROTOR"},
           {"BADPTR", "BADCB"},
           "w131 heli reentransi getname",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "rearrotor");
               setName(1, "toprotor");
               queueName(0);
               queueName(1);
               g_pre.mutateMode = 25;
               call(side, F.atomic[0], F.dataObj);
           });
    // Dua panggilan berurutan ATOMIC0/ATOMIC1.
    script(c,
           {"cb=ROTOR", "cb=null",
            "getname=2 cmp=3 setcb=2"},
           {"BADPTR", "BADCB"},
           "w131 heli dua panggilan",
           [&](int side) {
               Fixture& F = g_fix[side];
               setName(0, "toprotor");
               setName(1, "chassis");
               queueName(0);
               queueName(1);
               call(side, F.atomic[0], F.dataObj);
               call(side, F.atomic[1], F.dataObj);
           });
}

} // namespace wave131

// ------------------------------------------------------------- case
DT_TEST(wave131, w131_setenvmap,
        "_ZN17CVehicleModelInfo19SetEnvironmentMapCBEP10RpMaterialPv") {
    using namespace wave131;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runSetEnv(c, fn);
}
DT_TEST(wave131, w131_helicb,
        "_ZN17CVehicleModelInfo24SetAtomicRendererCB_HeliEP8RpAtomicPv") {
    using namespace wave131;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runHeli(c, fn);
}
