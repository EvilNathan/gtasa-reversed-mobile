// Differential A/B wave 140: audit ulang sisa
// sesudah wave139 (blanket-label, saudara TU,
// fungsi bebas, callback literal, dtor/ctor
// non-gate) menemukan kantong blanket-label
// Interior_c/Group yang terjangkau jujur --
// InteriorGroup_c::SetupOfficePeds (48) +
// DereferenceAnims (72) + CalcIsVisible (112) +
// ReferenceAnims (128), TU source/game/Core/
// Interior.cpp = 4 simbol, 360 byte, 4 badan,
// 4 case. HEAD e587ccc (wave139), verified
// 12.636/18.265 (69,18%), cases 15.317.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.347 baris / 1.323 nama
// unik / 891.960 byte, semuanya `reversed`;
// sesudah file ini 1.343 / 1.319 / 891.600,
// cases 15.317 -> 15.321. Rekonsiliasi: klaim
// DT_TEST menutup 16.918 baris (12.636 verified
// + 4.282 reversed menunggu lulus perangkat);
// sesudah file ini 16.922 (12.636 + 4.286).
// World/Streaming 201 -> 197. Case tak-terlihat
// regex (string-concatenation tanpa koma, temuan
// wave139) diperiksa ulang di semua tests/*.cpp:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan keempat simbol
// di bawah tidak ada di case tak-terlihat mana
// pun. Tiap simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: keempatnya dipanggil literal
// langsung dan seluruh badan teramati persis di
// sink perekam GOT kedua DSO + fabrikasi group/
// interior + global ms_aAnimBlocks di-seed
// in-place per sisi. Bukan traversal Interior_c
// (Furnish/Exit/Unfurnish/Place* tidak diklaim),
// bukan SetupPeds/UpdatePeds (direct-bl
// SetupHousePeds/SetupShopPeds/RemovePed dan
// tail UpdateOfficePeds jalan asli, ditolak di
// bawah). SetupOfficePeds: StreamPedsForInterior
// (2) -> LoadAllRequestedModels(false) ->
// m_numPeds+0x6A=0 sesudah kedua sink (badan
// yang sama di-inline SetupPeds cabang office
// orig, di sini dipanggil literal sebagai
// simbolnya sendiri). DereferenceAnims: byte
// m_animsReferenced+0x172 nol = no-op utuh;
// nonzero (termasuk 2/255) ->
// RemoveAnimBlockRef(GetAnimationBlockIndex(
// nama[m_groupType+0x1A])) lalu byte=0 sesudah
// sink; nama int_house/int_shop/int_office
// untuk groupType 0/1/2 teramati sebagai isi
// string argumen sink. CalcIsVisible:
// m_lastIsVisible+0x69 = m_isVisible+0x68 lama,
// m_isVisible=0, loop i < m_numInteriors+0x1B
// (int8, negatif = tanpa loop) memanggil
// Interior_c::IsVisible(slot[i]+0x20) berurutan,
// hasil di-AND 0xFF, nonzero pertama ->
// m_isVisible=1 dan berhenti; slot null/
// sentinel diteruskan ke sink apa adanya
// (badan klaim tidak men-deref slot).
// ReferenceAnims: referenced nonzero = return
// tanpa sink; selain itu index =
// GetAnimationBlockIndex(nama[groupType]),
// ms_aAnimBlocks[index].loaded+0x10 (stride
// 0x20) == 1 persis -> AddAnimBlockRef(index)
// lalu referenced=1 sesudah sink; selain itu
// (0/2/255) tail RequestModel(index+25575, 8)
// tanpa store referenced. Isi seberang sink
// (streaming/anim manager/IsVisible sungguhan)
// tidak diklaim.
//
// FIX SOURCE gelombang ini (divergensi terbukti
// disasm ab39a4ce): CalcIsVisible orig 0x52FC34
// me-reload m_numInteriors (ldrsb +0x1B) sesudah
// tiap sink IsVisible dan membandingkan i
// dengan nilai segar itu, sedangkan rev sebelum
// fix meng-hoist-nya jadi countdown
// (and x20,w8,#0xff lalu subs) sehingga mutasi
// m_numInteriors oleh sink diabaikan rev.
// Fix: baca volatile int8 per iterasi di
// source/game/Core/Interior.cpp; sesudah fix
// badan rev 112 byte setara instruksi orig
// (reload ldrsb + slot reload sama). Mutasi
// 21/22/26 di bawah membuktikan reload itu di
// perangkat. Host test relevan test_interior
// SEGFAULT pre-existing di HEAD e587ccc (build
// segar /tmp + build-host lama, dengan dan tanpa
// fix ini, exit 139 si_addr=0x30) -- bukan
// disebabkan fix; hijau host BELUM TERBUKTI,
// integrator jangan anggap fix terverifikasi
// host sampai segfault itu dibereskan.
//
// Bukti badan lain (TERAMATI disasm/dynsym/
// relokasi libGTASA.so ab39a4ce di samptest,
// alamat+ukuran sama ledger; hash terkunci
// 12527bfd BELUM TERBUKTI untuk rincian slot ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// Interior.cpp: office 48, deref 80, calc 112
// sesudah fix, reference 136 byte):
// - office orig 0x531938: w0=2 bl PLT
//   StreamPedsForInterior (JUMP_SLOT 0x843B78),
//   w0=0 bl PLT LoadAllRequestedModels
//   (0x848CB8), strb wzr [this,#0x6A]. Rev sama
//   persis modulo prolog.
// - deref orig 0x52F9D4: ldrb +0x172 cbz ret;
//   ldrsb groupType+0x1A cmp #2 b.hi lewati Get;
//   adrp 0x830190 tabel nama, ldr [tabel,type*8],
//   bl PLT GetAnimationBlockIndex (0x840550);
//   bl PLT RemoveAnimBlockRef (0x83DFA0); strb
//   wzr +0x172. Rev sama untuk groupType 0..2
//   (ldrb, tabel .data.rel.ro TU sendiri);
//   groupType di luar 0..2 DIVERGENSI dinyatakan:
//   orig meneruskan w0=this terpotong ke
//   RemoveAnimBlockRef (register tak diinisialisasi
//   di source rev, BELUM TERBUKTI sebagai kontrak),
//   rev meneruskan 0 -- tidak diskrip, lihat
//   Unchecked.
// - calc orig 0x52FBF0: ldrb is+0x68, strb 0
//   is, strb lama last+0x69, ldrsb num+0x1B cmp
//   #1 b.lt ret; loop ldr slot [this+0x20+i*8],
//   bl PLT Interior_c::IsVisible (0x846B50),
//   and w8,w0,#0xff cbnz -> strb 1 is + ret;
//   ldrsb num reload, i++, cmp i vs num b.lt.
//   Rev sesudah fix setara persis.
// - reference orig 0x5309EC: ldrb +0x172 cbnz
//   ret; groupType/nama/Get seperti deref; GOT
//   ms_aAnimBlocks (GLOB_DAT 0x850780 -> storage
//   0xBA7220), sxtw index, ldrb [base+index*0x20
//   +0x10] cmp #1 b.ne tail; bl PLT
//   AddAnimBlockRef (0x83F680), strb 1 +0x172;
//   tail w0=index+0x63E7 w1=8 b PLT RequestModel
//   (0x8420B0). Rev sama untuk groupType 0..2;
//   di luar itu orig memakai w0=this sebagai
//   index (deref liar), rev index 0 -- tidak
//   diskrip.
// State persisten ms_aAnimBlocks kedua sisi
// disimpan/dipulihkan per case untuk indeks
// yang di-seed (-1,0,1,2,5,6,179; byte loaded
// saja, orig base+0xBA7220 di-seed in-place,
// rev revNamedFn
// rev__ZN12CAnimManager14ms_aAnimBlocksE; setup
// gagal eksplisit bila hilang atau fn orig bukan
// base+alamat ledger persis). Asimetri
// dinyatakan: alamat storage global berbeda
// antar sisi secara inheren, perekam hanya
// mencatat argumen/state fabrikasi + byte
// loaded yang di-seed. Sink GOT lain diganti
// perekam kedua DSO (rev dicoba nama rev_ + nama
// polos, semua slot bernama itu dipatch dan
// dipulihkan sesudah case, kode lain pemakai
// slot tidak jalan selama case; setup gagal
// eksplisit bila slot hilang di salah satu
// sisi). Oracle log+state persis + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 stream
// m_numPeds=0xA5 (load melihatnya, store akhir
// menimpa 0); 12 load m_numPeds=0xA5 (ditimpa
// 0); 13 stream reentransi SetupOfficePeds;
// 14 Get deref referenced=0xA5 + groupType=2
// (nama sudah dipilih, store 0 sesudah Remove);
// 15 Remove referenced=0xA5 (ditimpa 0); 16 Get
// reentransi DereferenceAnims; 17 Remove
// reentransi DereferenceAnims (referenced masih
// nonzero saat masuk bersarang); 21 IsVisible
// pertama m_numInteriors 4->1 (loop berhenti,
// reload terbukti); 22 m_numInteriors 2->4
// (slot ekstra ikut); 23 slot[1]=INT7 +
// slot[2]=null (slot di-reload tiap iterasi);
// 24 is=0xA5 + last=0x5A di sink (bertahan bila
// tak ada yang visible); 25 IsVisible reentransi
// CalcIsVisible; 26 m_numInteriors=-1 di sink
// (loop berhenti); 31 Get reference membalik
// byte loaded indeksnya + referenced=0xA5
// (loaded dibaca sesudah sink, cabang berbalik;
// referenced bertahan di jalur Request, ditimpa
// 1 di jalur Add); 32 Add referenced=0xA5
// (ditimpa 1); 33 Request referenced=0xA5
// (bertahan, tanpa store); 34 Get reentransi
// ReferenceAnims; 35 Add reentransi
// ReferenceAnims (referenced masih 0 saat masuk
// bersarang); 36 Request reentransi
// ReferenceAnims. Jadwal/reload lain tidak
// diskrip; preset sink hanya antrean index
// GetAnimationBlockIndex dan nilai kembali
// IsVisible yang diteruskan/di-AND klaim apa
// adanya.
//
// Yang ditolak gelombang ini: InteriorGroup_c::
// SetupPeds 132 / UpdatePeds 132 (direct-bl
// SetupHousePeds 596/SetupShopPeds 468/
// RemovePed 372 + tail UpdateOfficePeds 764
// jalan asli di atas fabrikasi, bukan sink GOT),
// Interior_c::Furnish 64 (dispatch direct-bl
// FurnishShop/Office/Lounge/Bedroom/Kitchen),
// Interior_c::Exit 84 (sink + Unfurnish direct),
// InteriorGroup_c::Setup 244 / Exit 424 /
// Update 468 / RemovePed 372, CWeapon::
// UpdateWeapons 28 / ShutdownWeapons 44 /
// InitialiseWeapons 60 (orkestrasi forwarding
// murni tanpa cabang/state pembentuk badan,
// Initialise hanya 2 store byte sesudah 5
// forward), CRenderer::RenderFadingInEntities
// 60 / RenderFadingInUnderwaterEntities 24
// (forward murni), dtor D0 36-176 (forward
// D1+operator delete, keluarga D0), jpeg_fdct_
// float 444 / jpeg_make_c_derived_tbl 644
// (saudara case tak-terlihat, mahal/alloc lewat
// cinfo), NvCreateTextureFromHHDDSImage 432
// (case tak-terlihat w77), dan sisa daftar
// hindari wave39-139 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal Clump/
// Ped/Models, CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader, CAEAudio
// Hardware, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/
// CRopes, CCollision sisa, CAEPedSpeech,
// Interior_c/Group selain empat simbol ini,
// CPlayerInfo, Fire/Projectile/Coronas/
// InteriorOffice, Main/Entity/Renderer/World,
// Roadsign/MobileMenu, nested Init/Fx Init,
// loader Init_overlay, sisa besar CObject/
// CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Models/Vehicle/Audio/Radio, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudio
// Entity mahal, CopyObjectsCB, CMemoryMgr::
// InternalRealloc, CGridRef::Init, CPad::
// UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESound
// Manager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker, DrawBorderAroundTexture/
// GetShadowRwTexture, StalacAlloc/texture
// Compare, CSpecialFX::Render/Render2DFXs,
// CCoronas reflections, CUserDisplay::Process,
// CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::
// Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-139 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.343
// ala wave92/111/114/117-140; bernama jujur
// terdekat C3dMarker::DeleteMarkerObject 68
// (store state + 2 sink, blanket C3dMarkers)
// dan Im2DRenderQuad 120 (bangun vertex +
// 1 sink, fungsi bebas RealTimeShadowFree)
// untuk dinilai ulang, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 tetap kandidat
// mahal case tak-terlihat, Models tersisa 20
// baris jangan paksa. Simbol besar berikut
// tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA
// 7152, CEscalator::Update 1988.
//
// Unchecked: groupType di luar 0..2 pada
// Dereference/ReferenceAnims (orig w0=this
// terpotong sebagai index/argumen, rev 0 --
// divergensi di luar domain groupType yang
// ditulis Setup selain -1; -1 pun tidak diskrip
// karena orig men-deref ms_aAnimBlocks[this]
// liar), group null, m_numInteriors > 8 (loop
// membaca melewati slot[8] ke field berikut;
// mutasi tumbuh hanya sampai 4 di fabrikasi),
// index Get di luar -1..179 yang di-seed, isi
// seberang sink tidak diklaim. Slot GOT/storage
// rev di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang), dynamic-
// init libdtrev dineuter infra, fabrikasi
// di-seed per skrip jadi tidak bergantung
// padanya.
//
// Klaim file ini: 4 simbol, 4 case, `reversed`,
// dipanggil literal di body case-nya:
//   w140_interior_group_setup_office_peds
//     _ZN15InteriorGroup_c15SetupOfficePedsEv
//     0x531938
//   w140_interior_group_dereference_anims
//     _ZN15InteriorGroup_c16DereferenceAnimsEv
//     0x52F9D4
//   w140_interior_group_calc_is_visible
//     _ZN15InteriorGroup_c13CalcIsVisibleEv
//     0x52FBF0
//   w140_interior_group_reference_anims
//     _ZN15InteriorGroup_c14ReferenceAnimsEv
//     0x5309EC
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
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

namespace wave140 {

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

struct Fixture {
    alignas(8) unsigned char data[2][64];
    alignas(8) unsigned char group[0x180];
    alignas(8) unsigned char interiors[8][0x20];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};
// State persisten ms_aAnimBlocks per sisi (bukan
// fabrikasi test): [0] asli base+0xBA7220, [1] rev
// revNamedFn. Stride blok 0x20, loaded +0x10.
unsigned char* g_animBlocks[2] = {nullptr, nullptr};
const int kLoadedIdx[] = {-1, 0, 1, 2, 5, 6, 179};
unsigned char* loadedPtr(int side, int idx) {
    return g_animBlocks[side] + idx * 0x20 + 0x10;
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    Fixture& F = g_fix[g_side];
    auto region = [&](const void* base, size_t n,
                      const char* name) -> std::string {
        uintptr_t b = reinterpret_cast<uintptr_t>(base);
        if (v >= b && v <= b + n)
            return std::string(name) + "+" +
                   num((long long)(v - b));
        return "";
    };
    std::string s;
    if (!(s = region(F.data[0], sizeof F.data[0], "DATA0")).empty())
        return s;
    if (!(s = region(F.data[1], sizeof F.data[1], "DATA1")).empty())
        return s;
    for (int i = 0; i < 8; ++i) {
        std::string name = "INT" + num(i);
        if (!(s = region(F.interiors[i], sizeof F.interiors[i],
                         name.c_str()))
                 .empty())
            return s;
    }
    if (!(s = region(F.group, sizeof F.group, "GROUP")).empty())
        return s;
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int getQueue[6] = {5, 5, 5, 5, 5, 5};
    int getIdx = 0;
    int visQueue[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int visIdx = 0;
};
Preset g_pre;
int g_lastGetIdx = 5;
int g_streamCount = 0, g_loadCount = 0, g_getCount = 0;
int g_removeCount = 0, g_addCount = 0, g_requestCount = 0;
int g_visCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i)
        for (size_t j = 0; j < sizeof F.data[i]; ++j)
            F.data[i][j] = (unsigned char)(0x10 * (i + 1) + j);
    std::memset(F.group, 0x5A, sizeof F.group);
    for (int i = 0; i < 8; ++i) {
        std::memset(F.interiors[i], 0x40 + i,
                    sizeof F.interiors[i]);
        wr<void*>(F.group, 0x20 + i * 8, F.interiors[i]);
    }
    F.group[0x1A] = 0;    // m_groupType
    F.group[0x1B] = 0;    // m_numInteriors
    F.group[0x68] = 0;    // m_isVisible
    F.group[0x69] = 0;    // m_lastIsVisible
    F.group[0x6A] = 7;    // m_numPeds
    F.group[0x172] = 0;   // m_animsReferenced
    if (g_animBlocks[side])
        for (int idx : kLoadedIdx) *loadedPtr(side, idx) = 0;
}
void seedGroup(int side, unsigned char type, unsigned char numInt,
               unsigned char is, unsigned char last,
               unsigned char numPeds, unsigned char ref) {
    Fixture& F = g_fix[side];
    F.group[0x1A] = type;
    F.group[0x1B] = numInt;
    F.group[0x68] = is;
    F.group[0x69] = last;
    F.group[0x6A] = numPeds;
    F.group[0x172] = ref;
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string slots;
    for (int i = 0; i < 8; ++i) {
        if (i) slots += ",";
        slots += tagPtr(rd<void*>(F.group, 0x20 + i * 8));
    }
    std::string loaded;
    for (int idx : kLoadedIdx) {
        loaded += " L" + num(idx) + "=" +
                  num(g_animBlocks[g_side]
                          ? *loadedPtr(g_side, idx)
                          : 0);
    }
    out("state stream=" + num(g_streamCount) +
        " load=" + num(g_loadCount) +
        " get=" + num(g_getCount) +
        " remove=" + num(g_removeCount) +
        " add=" + num(g_addCount) +
        " request=" + num(g_requestCount) +
        " vis=" + num(g_visCount) +
        " type=" + num(F.group[0x1A]) +
        " num=" + num((int)(int8_t)F.group[0x1B]) +
        " is=" + num(F.group[0x68]) +
        " last=" + num(F.group[0x69]) +
        " numPeds=" + num(F.group[0x6A]) +
        " ref=" + num(F.group[0x172]) + " slots=" + slots +
        loaded + " hash=" +
        hashBytes(F.data[0], sizeof F.data[0]) + "/" +
        hashBytes(F.data[1], sizeof F.data[1]));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-17 (office/deref), 21-26 (calc),
// 31-36 (reference).
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
    case 12:
        F.group[0x6A] = 0xA5;
        break;
    case 13:
    case 16:
    case 17:
    case 25:
    case 34:
    case 35:
    case 36:
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            F.group);
        out("reentransi-kembali");
        break;
    case 14:
        F.group[0x172] = 0xA5;
        F.group[0x1A] = 2;
        break;
    case 15:
    case 32:
    case 33:
        F.group[0x172] = 0xA5;
        break;
    case 21:
        F.group[0x1B] = 1;
        break;
    case 22:
        F.group[0x1B] = 4;
        break;
    case 23:
        wr<void*>(F.group, 0x20 + 8, F.interiors[7]);
        wr<void*>(F.group, 0x20 + 16, nullptr);
        break;
    case 24:
        F.group[0x68] = 0xA5;
        F.group[0x69] = 0x5A;
        break;
    case 26:
        F.group[0x1B] = 0xFF; // -1
        break;
    case 31: {
        unsigned char* p = loadedPtr(g_side, g_lastGetIdx);
        *p = (*p == 1) ? 0 : 1;
        F.group[0x172] = 0xA5;
        break;
    }
    default:
        break;
    }
}
void rec_StreamPedsForInterior(int kind) {
    ++g_streamCount;
    Fixture& F = g_fix[g_side];
    out("StreamPedsForInterior[sink](kind=" + num(kind) +
        ",numPeds=" + num(F.group[0x6A]) + ")");
    maybeMutate(11);
    maybeMutate(13);
}
void rec_LoadAllRequestedModels(int flag) {
    ++g_loadCount;
    Fixture& F = g_fix[g_side];
    out("LoadAllRequestedModels[sink](flag=" + num(flag) +
        ",numPeds=" + num(F.group[0x6A]) + ")");
    maybeMutate(12);
}
int rec_GetAnimationBlockIndex(const char* name) {
    ++g_getCount;
    int ret = g_pre.getIdx < 6 ? g_pre.getQueue[g_pre.getIdx++]
                               : 5;
    g_lastGetIdx = ret;
    Fixture& F = g_fix[g_side];
    std::string shown;
    if (name) {
        for (int i = 0; i < 32 && name[i]; ++i) shown += name[i];
    } else {
        shown = "<null>";
    }
    out("GetAnimationBlockIndex[sink](name=" + shown +
        ",type=" + num(F.group[0x1A]) +
        ",ref=" + num(F.group[0x172]) + ")->" + num(ret));
    maybeMutate(14);
    maybeMutate(16);
    maybeMutate(31);
    maybeMutate(34);
    return ret;
}
void rec_RemoveAnimBlockRef(int block) {
    ++g_removeCount;
    Fixture& F = g_fix[g_side];
    out("RemoveAnimBlockRef[sink](block=" + num(block) +
        ",ref=" + num(F.group[0x172]) + ")");
    maybeMutate(15);
    maybeMutate(17);
}
void rec_AddAnimBlockRef(int block) {
    ++g_addCount;
    Fixture& F = g_fix[g_side];
    out("AddAnimBlockRef[sink](block=" + num(block) +
        ",ref=" + num(F.group[0x172]) + ")");
    maybeMutate(32);
    maybeMutate(35);
}
void rec_RequestModel(int model, int flags) {
    ++g_requestCount;
    Fixture& F = g_fix[g_side];
    out("RequestModel[sink](model=" + num(model) +
        ",flags=" + num(flags) +
        ",ref=" + num(F.group[0x172]) + ")");
    maybeMutate(33);
    maybeMutate(36);
}
int rec_InteriorIsVisible(void* interior) {
    ++g_visCount;
    int ret = g_pre.visIdx < 8 ? g_pre.visQueue[g_pre.visIdx++]
                               : 0;
    Fixture& F = g_fix[g_side];
    out("InteriorIsVisible[sink](interior=" + tagPtr(interior) +
        ",is=" + num(F.group[0x68]) +
        ",last=" + num(F.group[0x69]) +
        ",num=" + num((int)(int8_t)F.group[0x1B]) + ")->" +
        num(ret));
    maybeMutate(21);
    maybeMutate(22);
    maybeMutate(23);
    maybeMutate(24);
    maybeMutate(25);
    maybeMutate(26);
    return ret;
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
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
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
    // Byte loaded ms_aAnimBlocks disimpan/dipulihkan.
    unsigned char savedLoaded[2][7] = {};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i)
                for (int j = 0; j < 7; ++j)
                    *loadedPtr(i, kLoadedIdx[j]) =
                        savedLoaded[i][j];
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_ZN15InteriorGroup_c15SetupOfficePedsEv"
        : which == 1
            ? "_ZN15InteriorGroup_c16DereferenceAnimsEv"
        : which == 2 ? "_ZN15InteriorGroup_c13CalcIsVisibleEv"
                     : "_ZN15InteriorGroup_c14ReferenceAnimsEv";
    const uintptr_t ledgerAddr =
        which == 0 ? 0x531938u
        : which == 1 ? 0x52F9D4u
        : which == 2 ? 0x52FBF0u
                     : 0x5309ECu;
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    uintptr_t base = dsoBase(fn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(fn[0]) == base + ledgerAddr;
    c.check(ok, which == 0
                    ? "w140 orig SetupOfficePeds alamat ledger"
                : which == 1
                    ? "w140 orig DereferenceAnims alamat ledger"
                : which == 2
                    ? "w140 orig CalcIsVisible alamat ledger"
                    : "w140 orig ReferenceAnims alamat ledger");
    if (!ok) return false;
    g_animBlocks[0] =
        reinterpret_cast<unsigned char*>(base + 0xBA7220);
    g_animBlocks[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN12CAnimManager14ms_aAnimBlocksE"));
    ok = g_animBlocks[1] != nullptr;
    c.check(ok, "w140 state rev ms_aAnimBlocks");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 7; ++j)
            s.savedLoaded[i][j] = *loadedPtr(i, kLoadedIdx[j]);
    s.saved = true;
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
        patchBoth("_ZN10CStreaming21StreamPedsForInteriorEi",
                  reinterpret_cast<void*>(
                      &rec_StreamPedsForInterior),
                  "w140 slot GOT StreamPedsForInterior");
        patchBoth("_ZN10CStreaming22LoadAllRequestedModelsEb",
                  reinterpret_cast<void*>(
                      &rec_LoadAllRequestedModels),
                  "w140 slot GOT LoadAllRequestedModels");
    } else if (which == 1 || which == 3) {
        patchBoth("_ZN12CAnimManager22GetAnimationBlockIndexEPKc",
                  reinterpret_cast<void*>(
                      &rec_GetAnimationBlockIndex),
                  "w140 slot GOT GetAnimationBlockIndex");
        if (which == 1) {
            patchBoth("_ZN12CAnimManager18RemoveAnimBlockRefEi",
                      reinterpret_cast<void*>(
                          &rec_RemoveAnimBlockRef),
                      "w140 slot GOT RemoveAnimBlockRef");
        } else {
            patchBoth("_ZN12CAnimManager15AddAnimBlockRefEi",
                      reinterpret_cast<void*>(&rec_AddAnimBlockRef),
                      "w140 slot GOT AddAnimBlockRef");
            patchBoth("_ZN10CStreaming12RequestModelEii",
                      reinterpret_cast<void*>(&rec_RequestModel),
                      "w140 slot GOT RequestModel");
        }
    } else {
        patchBoth("_ZN10Interior_c9IsVisibleEv",
                  reinterpret_cast<void*>(&rec_InteriorIsVisible),
                  "w140 slot GOT Interior_c::IsVisible");
    }
    c.check(ok, which == 0 ? "w140 GOT patch office"
                : which == 1 ? "w140 GOT patch deref"
                : which == 2 ? "w140 GOT patch calc"
                             : "w140 GOT patch reference");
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
        g_streamCount = g_loadCount = g_getCount = 0;
        g_removeCount = g_addCount = g_requestCount = 0;
        g_visCount = 0;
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

void runOffice(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].group);
        out("kembali");
        dumpState();
    };
    // Dasar: stream(2) -> load(false) -> numPeds=0
    // sesudah kedua sink (keduanya melihat 7).
    script(c,
           {"StreamPedsForInterior[sink](kind=2,numPeds=7)",
            "LoadAllRequestedModels[sink](flag=0,numPeds=7)",
            "state stream=1 load=1 get=0 remove=0 add=0 "
            "request=0 vis=0 type=0 num=0 is=0 last=0 "
            "numPeds=0 ref=0"},
           {"BADPTR", "GetAnimationBlockIndex[sink]"},
           "w140 office dasar", [&](int side) { call(side); });
    // numPeds byte lain ditimpa 0 tiap panggilan.
    script(c,
           {"StreamPedsForInterior[sink](kind=2,numPeds=255)",
            "LoadAllRequestedModels[sink](flag=0,numPeds=128)",
            "state stream=2 load=2", "numPeds=0 ref=0"},
           {"BADPTR"}, "w140 office byte", [&](int side) {
               g_fix[side].group[0x6A] = 0xFF;
               call(side);
               g_fix[side].group[0x6A] = 0x80;
               call(side);
           });
    // Mutasi 11: numPeds ditimpa di stream, load
    // melihatnya, store akhir menimpa 0.
    script(c,
           {"mutasi(mode=11)",
            "LoadAllRequestedModels[sink](flag=0,numPeds=165)",
            "numPeds=0 ref=0"},
           {"BADPTR"}, "w140 office mutasi stream",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side);
           });
    // Mutasi 12: numPeds ditimpa di load, store
    // sesudah sink menimpa 0.
    script(c,
           {"mutasi(mode=12)",
            "LoadAllRequestedModels[sink](flag=0,numPeds=7)",
            "numPeds=0 ref=0"},
           {"BADPTR"}, "w140 office mutasi load",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side);
           });
    // Mutasi 13: reentransi di stream.
    script(c,
           {"mutasi(mode=13)", "reentransi-kembali",
            "LoadAllRequestedModels[sink](flag=0,numPeds=0)",
            "state stream=2 load=2", "numPeds=0 ref=0"},
           {"BADPTR"}, "w140 office reentransi",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side);
           });
}

void runDeref(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].group);
        out("kembali");
        dumpState();
    };
    // Referenced 0: no-op utuh tanpa sink.
    script(c,
           {"state stream=0 load=0 get=0 remove=0 add=0 "
            "request=0 vis=0 type=0 num=0 is=0 last=0 "
            "numPeds=7 ref=0"},
           {"BADPTR", "GetAnimationBlockIndex[sink]",
            "RemoveAnimBlockRef[sink]"},
           "w140 deref nol", [&](int side) { call(side); });
    // Dasar type 0: nama int_house, index preset
    // diteruskan ke Remove, ref ditimpa 0.
    script(c,
           {"GetAnimationBlockIndex[sink](name=int_house,"
            "type=0,ref=1)->5",
            "RemoveAnimBlockRef[sink](block=5,ref=1)",
            "get=1 remove=1", "numPeds=7 ref=0"},
           {"BADPTR"}, "w140 deref dasar", [&](int side) {
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
    // Type 1/2 + referenced byte lain + index
    // -1/179 diteruskan apa adanya.
    script(c,
           {"GetAnimationBlockIndex[sink](name=int_shop,"
            "type=1,ref=2)->-1",
            "RemoveAnimBlockRef[sink](block=-1,ref=2)",
            "GetAnimationBlockIndex[sink](name=int_office,"
            "type=2,ref=255)->179",
            "RemoveAnimBlockRef[sink](block=179,ref=255)",
            "get=2 remove=2", "type=2", "ref=0"},
           {"BADPTR"}, "w140 deref type byte",
           [&](int side) {
               g_pre.getQueue[0] = -1;
               g_pre.getQueue[1] = 179;
               seedGroup(side, 1, 0, 0, 0, 7, 2);
               call(side);
               seedGroup(side, 2, 0, 0, 0, 7, 255);
               call(side);
           });
    // Mutasi 14: ref/type ditimpa di Get, nama
    // sudah dipilih, store 0 sesudah Remove.
    script(c,
           {"mutasi(mode=14)",
            "RemoveAnimBlockRef[sink](block=5,ref=165)",
            "type=2", "ref=0"},
           {"BADPTR", "name=int_office"},
           "w140 deref mutasi get", [&](int side) {
               g_pre.mutateMode = 14;
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
    // Mutasi 15: ref ditimpa di Remove, store
    // sesudah sink menimpa 0.
    script(c,
           {"mutasi(mode=15)",
            "RemoveAnimBlockRef[sink](block=5,ref=1)",
            "ref=0"},
           {"BADPTR"}, "w140 deref mutasi remove",
           [&](int side) {
               g_pre.mutateMode = 15;
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
    // Mutasi 16: reentransi di Get.
    script(c,
           {"mutasi(mode=16)", "reentransi-kembali",
            "RemoveAnimBlockRef[sink](block=6,ref=1)",
            "RemoveAnimBlockRef[sink](block=5,ref=0)",
            "get=2 remove=2", "ref=0"},
           {"BADPTR"}, "w140 deref reentransi get",
           [&](int side) {
               g_pre.mutateMode = 16;
               g_pre.getQueue[0] = 5;
               g_pre.getQueue[1] = 6;
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
    // Mutasi 17: reentransi di Remove (ref masih
    // nonzero saat masuk bersarang).
    script(c,
           {"mutasi(mode=17)", "reentransi-kembali",
            "get=2 remove=2", "ref=0"},
           {"BADPTR"}, "w140 deref reentransi remove",
           [&](int side) {
               g_pre.mutateMode = 17;
               g_pre.getQueue[0] = 5;
               g_pre.getQueue[1] = 6;
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
}

void runCalc(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].group);
        out("kembali");
        dumpState();
    };
    // Num 0: tanpa loop, last=is lama, is=0.
    script(c,
           {"vis=0 type=0 num=0 is=0 last=7 numPeds=7 ref=0"},
           {"BADPTR", "InteriorIsVisible[sink]"},
           "w140 calc nol", [&](int side) {
               seedGroup(side, 0, 0, 7, 9, 7, 0);
               call(side);
           });
    // Num negatif int8: tanpa loop.
    script(c,
           {"num=-1 is=0 last=1", "num=-128 is=0 last=2",
            "vis=0"},
           {"BADPTR", "InteriorIsVisible[sink]"},
           "w140 calc negatif", [&](int side) {
               seedGroup(side, 0, 0xFF, 1, 9, 7, 0);
               call(side);
               seedGroup(side, 0, 0x80, 2, 9, 7, 0);
               call(side);
           });
    // Dasar: berurutan sampai visible pertama.
    script(c,
           {"InteriorIsVisible[sink](interior=INT0+0,is=0,"
            "last=3,num=3)->0",
            "InteriorIsVisible[sink](interior=INT1+0,is=0,"
            "last=3,num=3)->0",
            "InteriorIsVisible[sink](interior=INT2+0,is=0,"
            "last=3,num=3)->1",
            "vis=3", "is=1 last=3"},
           {"BADPTR", "interior=INT3+0"}, "w140 calc dasar",
           [&](int side) {
               g_pre.visQueue[0] = 0;
               g_pre.visQueue[1] = 0;
               g_pre.visQueue[2] = 1;
               seedGroup(side, 0, 3, 3, 9, 7, 0);
               call(side);
           });
    // Hasil di-AND 0xFF: 256/512 dianggap tak
    // visible, loop habis, is tetap 0.
    script(c,
           {"InteriorIsVisible[sink](interior=INT0+0,is=0,"
            "last=0,num=3)->256",
            "InteriorIsVisible[sink](interior=INT2+0,is=0,"
            "last=0,num=3)->0",
            "vis=3", "is=0 last=0"},
           {"BADPTR"}, "w140 calc and ff", [&](int side) {
               g_pre.visQueue[0] = 256;
               g_pre.visQueue[1] = 512;
               g_pre.visQueue[2] = 0;
               seedGroup(side, 0, 3, 0, 0, 7, 0);
               call(side);
           });
    // 257 & 0xFF = 1: berhenti di slot pertama.
    script(c,
           {"InteriorIsVisible[sink](interior=INT0+0,is=0,"
            "last=0,num=2)->257",
            "vis=1", "is=1 last=0"},
           {"BADPTR", "interior=INT1+0"}, "w140 calc 257",
           [&](int side) {
               g_pre.visQueue[0] = 257;
               seedGroup(side, 0, 2, 0, 0, 7, 0);
               call(side);
           });
    // Slot null/sentinel diteruskan apa adanya.
    script(c,
           {"InteriorIsVisible[sink](interior=null,is=0,"
            "last=0,num=3)->0",
            "InteriorIsVisible[sink](interior=SENTINEL+0,"
            "is=0,last=0,num=3)->0",
            "InteriorIsVisible[sink](interior=INT2+0,is=0,"
            "last=0,num=3)->2",
            "vis=3", "is=1 last=0",
            "slots=null,SENTINEL+0,INT2+0"},
           {"BADPTR"}, "w140 calc slot null sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.group, 0x20, nullptr);
               wr<void*>(F.group, 0x28,
                         reinterpret_cast<void*>(uintptr_t(0x1000)));
               g_pre.visQueue[0] = 0;
               g_pre.visQueue[1] = 0;
               g_pre.visQueue[2] = 2;
               seedGroup(side, 0, 3, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 21: num menyusut 4->1 di sink pertama,
    // loop berhenti (reload terbukti; fix wave140).
    script(c,
           {"mutasi(mode=21)",
            "InteriorIsVisible[sink](interior=INT0+0,is=0,"
            "last=0,num=4)->0",
            "vis=1", "num=1 is=0 last=0"},
           {"BADPTR", "interior=INT1+0"},
           "w140 calc mutasi susut", [&](int side) {
               g_pre.mutateMode = 21;
               seedGroup(side, 0, 4, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 22: num tumbuh 2->4, slot ekstra ikut.
    script(c,
           {"mutasi(mode=22)",
            "InteriorIsVisible[sink](interior=INT3+0,is=0,"
            "last=0,num=4)->1",
            "vis=4", "num=4 is=1 last=0"},
           {"BADPTR"}, "w140 calc mutasi tumbuh",
           [&](int side) {
               g_pre.mutateMode = 22;
               g_pre.visQueue[3] = 1;
               seedGroup(side, 0, 2, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 23: slot berikut diganti di sink.
    script(c,
           {"mutasi(mode=23)",
            "InteriorIsVisible[sink](interior=INT7+0,is=0,"
            "last=0,num=3)->0",
            "InteriorIsVisible[sink](interior=null,is=0,"
            "last=0,num=3)->1",
            "vis=3", "is=1 last=0",
            "slots=INT0+0,INT7+0,null"},
           {"BADPTR", "interior=INT1+0"},
           "w140 calc mutasi slot", [&](int side) {
               g_pre.mutateMode = 23;
               g_pre.visQueue[2] = 1;
               seedGroup(side, 0, 3, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 24: is/last ditimpa di sink, bertahan
    // bila tak ada yang visible.
    script(c,
           {"mutasi(mode=24)", "vis=2",
            "is=165 last=90"},
           {"BADPTR"}, "w140 calc mutasi is last",
           [&](int side) {
               g_pre.mutateMode = 24;
               seedGroup(side, 0, 2, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 25: reentransi di IsVisible pertama.
    script(c,
           {"mutasi(mode=25)", "reentransi-kembali",
            "vis=4", "num=2 is=1 last=0"},
           {"BADPTR"}, "w140 calc reentransi",
           [&](int side) {
               g_pre.mutateMode = 25;
               g_pre.visQueue[0] = 0; // luar INT0
               g_pre.visQueue[1] = 0; // dalam INT0
               g_pre.visQueue[2] = 1; // dalam INT1
               g_pre.visQueue[3] = 0; // luar INT1
               seedGroup(side, 0, 2, 5, 9, 7, 0);
               call(side);
           });
    // Mutasi 26: num=-1 di sink, loop berhenti.
    script(c,
           {"mutasi(mode=26)", "vis=1",
            "num=-1 is=0 last=0"},
           {"BADPTR", "interior=INT1+0"},
           "w140 calc mutasi negatif", [&](int side) {
               g_pre.mutateMode = 26;
               seedGroup(side, 0, 3, 0, 0, 7, 0);
               call(side);
           });
}

void runReference(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].group);
        out("kembali");
        dumpState();
    };
    // Referenced nonzero: return tanpa sink.
    script(c,
           {"get=0 remove=0 add=0 request=0 vis=0 type=0 "
            "num=0 is=0 last=0 numPeds=7 ref=1"},
           {"BADPTR", "GetAnimationBlockIndex[sink]",
            "AddAnimBlockRef[sink]", "RequestModel[sink]"},
           "w140 reference sudah", [&](int side) {
               seedGroup(side, 0, 0, 0, 0, 7, 1);
               call(side);
           });
    // Loaded==1: Add lalu ref=1 sesudah sink.
    script(c,
           {"GetAnimationBlockIndex[sink](name=int_house,"
            "type=0,ref=0)->5",
            "AddAnimBlockRef[sink](block=5,ref=0)",
            "get=1 add=1 request=0", "ref=1", "L5=1"},
           {"BADPTR", "RequestModel[sink]"},
           "w140 reference loaded", [&](int side) {
               *loadedPtr(side, 5) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Loaded==0: tail Request(index+25575, 8),
    // ref tak disentuh.
    script(c,
           {"GetAnimationBlockIndex[sink](name=int_shop,"
            "type=1,ref=0)->5",
            "RequestModel[sink](model=25580,flags=8,ref=0)",
            "get=1 add=0 request=1", "ref=0", "L5=0"},
           {"BADPTR", "AddAnimBlockRef[sink]"},
           "w140 reference request", [&](int side) {
               seedGroup(side, 1, 0, 0, 0, 7, 0);
               call(side);
           });
    // Loaded 2/255 bukan 1; index 179/0/-1 dan
    // stride/loaded -1 di-seed in-place.
    script(c,
           {"RequestModel[sink](model=25754,flags=8,ref=0)",
            "RequestModel[sink](model=25575,flags=8,ref=0)",
            "AddAnimBlockRef[sink](block=-1,ref=0)",
            "get=3 add=1 request=2", "ref=1",
            "L-1=1", "L179=2"},
           {"BADPTR"}, "w140 reference loaded byte index",
           [&](int side) {
               g_pre.getQueue[0] = 179;
               g_pre.getQueue[1] = 0;
               g_pre.getQueue[2] = -1;
               *loadedPtr(side, 179) = 2;
               *loadedPtr(side, 0) = 255;
               *loadedPtr(side, -1) = 1;
               seedGroup(side, 2, 0, 0, 0, 7, 0);
               call(side);
               seedGroup(side, 2, 0, 0, 0, 7, 0);
               call(side);
               seedGroup(side, 2, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 31: loaded dibalik di Get (1->0),
    // cabang berbalik ke Request, ref mutasi
    // bertahan.
    script(c,
           {"mutasi(mode=31)",
            "RequestModel[sink](model=25580,flags=8,ref=165)",
            "add=0 request=1", "ref=165", "L5=0"},
           {"BADPTR", "AddAnimBlockRef[sink]"},
           "w140 reference mutasi loaded turun",
           [&](int side) {
               g_pre.mutateMode = 31;
               *loadedPtr(side, 5) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 31 arah lain: loaded 0->1 di Get,
    // Add, ref mutasi ditimpa 1.
    script(c,
           {"mutasi(mode=31)",
            "AddAnimBlockRef[sink](block=5,ref=165)",
            "add=1 request=0", "ref=1", "L5=1"},
           {"BADPTR", "RequestModel[sink]"},
           "w140 reference mutasi loaded naik",
           [&](int side) {
               g_pre.mutateMode = 31;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 32: ref ditimpa di Add, store sesudah
    // sink menimpa 1.
    script(c,
           {"mutasi(mode=32)",
            "AddAnimBlockRef[sink](block=5,ref=0)",
            "ref=1"},
           {"BADPTR"}, "w140 reference mutasi add",
           [&](int side) {
               g_pre.mutateMode = 32;
               *loadedPtr(side, 5) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 33: ref ditimpa di Request, bertahan
    // (tanpa store di jalur ini).
    script(c,
           {"mutasi(mode=33)",
            "RequestModel[sink](model=25580,flags=8,ref=0)",
            "ref=165"},
           {"BADPTR"}, "w140 reference mutasi request",
           [&](int side) {
               g_pre.mutateMode = 33;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 34: reentransi di Get.
    script(c,
           {"mutasi(mode=34)", "reentransi-kembali",
            "AddAnimBlockRef[sink](block=6,ref=0)",
            "AddAnimBlockRef[sink](block=5,ref=1)",
            "get=2 add=2 request=0", "ref=1"},
           {"BADPTR"}, "w140 reference reentransi get",
           [&](int side) {
               g_pre.mutateMode = 34;
               g_pre.getQueue[0] = 5;
               g_pre.getQueue[1] = 6;
               *loadedPtr(side, 5) = 1;
               *loadedPtr(side, 6) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 35: reentransi di Add (ref masih 0
    // saat masuk bersarang, jalur Request dalam).
    script(c,
           {"mutasi(mode=35)", "reentransi-kembali",
            "RequestModel[sink](model=25581,flags=8,ref=0)",
            "get=2 add=1 request=1", "ref=1"},
           {"BADPTR"}, "w140 reference reentransi add",
           [&](int side) {
               g_pre.mutateMode = 35;
               g_pre.getQueue[0] = 5;
               g_pre.getQueue[1] = 6;
               *loadedPtr(side, 5) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
    // Mutasi 36: reentransi di Request.
    script(c,
           {"mutasi(mode=36)", "reentransi-kembali",
            "AddAnimBlockRef[sink](block=6,ref=0)",
            "get=2 add=1 request=1", "ref=1"},
           {"BADPTR"}, "w140 reference reentransi request",
           [&](int side) {
               g_pre.mutateMode = 36;
               g_pre.getQueue[0] = 5;
               g_pre.getQueue[1] = 6;
               *loadedPtr(side, 6) = 1;
               seedGroup(side, 0, 0, 0, 0, 7, 0);
               call(side);
           });
}

} // namespace wave140

// ------------------------------------------------------------- case
DT_TEST(wave140, w140_interior_group_setup_office_peds,
        "_ZN15InteriorGroup_c15SetupOfficePedsEv") {
    using namespace wave140;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runOffice(c, fn);
}
DT_TEST(wave140, w140_interior_group_dereference_anims,
        "_ZN15InteriorGroup_c16DereferenceAnimsEv") {
    using namespace wave140;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runDeref(c, fn);
}
DT_TEST(wave140, w140_interior_group_calc_is_visible,
        "_ZN15InteriorGroup_c13CalcIsVisibleEv") {
    using namespace wave140;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 2)) return;
    runCalc(c, fn);
}
DT_TEST(wave140, w140_interior_group_reference_anims,
        "_ZN15InteriorGroup_c14ReferenceAnimsEv") {
    using namespace wave140;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 3)) return;
    runReference(c, fn);
}
