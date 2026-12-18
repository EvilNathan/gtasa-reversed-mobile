// Differential A/B wave 129: pasangan callback
// kandidat wave128 yang sink-nya semua GOT --
// SetHierarchyForSkinAtomic 72 byte 0x45BA4C (TU
// ModelInfo/ClumpModelInfo.cpp, saudara
// SetAtomicPipeCB wave126) + MaterialUpdateUVAnimCB
// 80 byte 0x4CBD70 (TU Core/Entity.cpp, rev
// EntityFree.cpp) = 2 simbol, 152 byte, 2 badan,
// 2 case. HEAD be83cf5 (wave128), verified
// 12.636/18.265 (69,18%), cases 15.294.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.370 baris / 1.346 nama unik /
// 895.244 byte, semuanya `reversed`; sesudah file ini
// 1.368 / 1.344 / 895.092, cases 15.294 -> 15.296.
// Rekonsiliasi: klaim DT_TEST menutup 16.895 baris
// (12.636 verified + 4.259 reversed menunggu lulus
// perangkat); sesudah file ini 16.897 (12.636 +
// 4.261). Models 31/6.908 -> 30/6.836, Core/Math
// 243/246.476 -> 242/246.396. Kantong wave92-128
// tuntas per simbol diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// RpClumpForAllAtomics/RpGeometryForAllMaterials,
// yang tidak diklaim/dipakai di sini), dan seluruh
// perilaku badannya teramati persis di sink GOT kedua
// DSO. SetHierarchy: data bukan-null ->
// RpSkinAtomicSetHAnimHierarchy(atomic,data) saja,
// kembali nullptr (berhenti iterasi), lane frame
// atomic+0x08 tidak dibaca; data null -> frame =
// *(atomic+0x08), GetAnimHierarchyFromFrame(frame),
// SetHAnim(atomic,hasilnya), kembali atomic. Hasil
// SetHAnim dibuang kedua jalur. MaterialUV: gate
// RpMaterialUVAnimExists(material) kata penuh
// (cbz w0 kedua sisi, jadi preset 2/-1/0x80000000
// jujur di dalam domain), benar ->
// RpMaterialUVAnimAddAnimTime(material,
// CTimer::ms_fTimeStep/50.0f) lalu
// RpMaterialUVAnimApplyUpdate(material), urutan
// persis; data tidak pernah dibaca, hasil kedua sink
// dibuang, kembali material apa pun. Timer dibaca
// sesudah Exists (mutasi perekam Exists membuktikan
// urutannya) dan pembagian float bit-persis dilog.
// Perilaku di seberang sink (skin hierarchy, UV anim
// asli) tidak diklaim di sini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// ClumpModelInfo.cpp dan EntityFree.cpp, kedua badan
// rev setara modulo penjadwalan):
// - SetHierarchy: cbz x1 -> jalur frame; mov x0,x19,
//   bl PLT 0x225590 RpSkinAtomicSetHAnimHierarchy
//   (JUMP_SLOT 0x843B78 nama C polos), x19=xzr;
//   jalur null: ldr x0,[x19,#8], bl PLT 0x22FC50
//   GetAnimHierarchyFromFrame (JUMP_SLOT 0x848ED8),
//   x1=x0, x0=x19, bl SetHAnim; kembali x19. Rev
//   CALL26 nama sama, cbz/ldr sama persis.
// - MaterialUV: bl PLT 0x22B4E0 RpMaterialUVAnim-
//   Exists (JUMP_SLOT 0x846B20), cbz w0 -> akhir;
//   GOT 0x84CE50 (GLOB_DAT _ZN6CTimer12ms_fTimeStepE)
//   ldr x8, konstanta 50.0f di 0x73ABB0 ldr s1,
//   ldr s0,[x8], fdiv s0,s0,s1, bl PLT 0x22CC60
//   RpMaterialUVAnimAddAnimTime (JUMP_SLOT 0x8476E0),
//   bl PLT 0x21F430 RpMaterialUVAnimApplyUpdate
//   (JUMP_SLOT 0x840AC8); kembali material. Rev sama
//   (cbz w0, ADR_GOT_PAGE timer, fdiv /50.0f).
// - Rev klaim: SetHierarchy static _ZL di
//   ClumpModelInfo.cpp, satu-satunya definisi nama itu
//   di source/ -- aturan globalize build (lokal hanya
//   bila tepat satu definisi) membuat
//   rev__ZL25... deterministik; MaterialUV definisi
//   global tunggal EntityFree.cpp (Entity.cpp hanya
//   deklarasi+panggilan) -> rev__Z22.... Tidak ada
//   duplikat nama qualified/pairAt. Sink rev bernama
//   rev_ + nama polos/mangled di atas bila terdefinisi
//   di libdtrev; slot nama polos di sisi rev (tak
//   terdefinisi, terikat libGTASA) ikut dipatch.
// Setup gagal eksplisit bila ekspor rev_ klaim atau
// slot GOT wajib hilang di salah satu DSO (nama polos
// + awalan rev_ di sisi rev): tiap sink wajib >=1
// slot per DSO (orig tepat 1 JUMP_SLOT per sink di
// atas); timer wajib >=1 slot alamat GLOB_DAT per
// DSO (orig tepat 1: 0x84CE50), dipatch menunjuk
// float fabrikasi bersama yang di-seed per skrip.
// Semua slot bernama itu di kedua DSO dipatch ke
// perekam/fabrikasi dan dipulihkan sesudah case;
// kode lain yang memakai slot itu tidak jalan selama
// case. Asimetri adrp tidak ada: timer kedua sisi
// lewat GOT, jadi fabrikasi satu alamat untuk kedua
// DSO, di-reset per sisi oleh seed skrip.
//
// Fabrikasi per sisi: atomic[2]/material[2] 0x40
// (lane frame atomic+0x08), frame[2]/hier[2] 0x20,
// dataObj 0x20; seed pola sama kedua sisi, oracle
// log+state persis (hash lane penunjuk dimask, tag
// lane/timer dilog terpisah, float delta bit-persis)
// + model-check hadir/absen per skrip. Perekam
// GetHier/Exists kembali preset antrean per skrip
// (habis = null/0); perekam lain kembali penunjuk
// preset yang dibuang klaim.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 SetHAnim mengganti lane
// frame ATOMIC0 jadi FRAME1 (panggilan data-null
// kedua melihatnya); 12 GetHier reentransi klaim
// bersarang ATOMIC1 data=HIER1 sebelum kembali
// preset; 13 SetHAnim reentransi klaim bersarang
// ATOMIC1 data=null; 21 AddAnimTime mengganti timer
// sesudah mencatat (delta berjalan tak berubah,
// panggilan kedua memakai timer baru); 22 Exists
// reentransi klaim bersarang MAT1; 23 ApplyUpdate
// mengganti timer; 24 Exists mengganti timer sebelum
// kembali 1 (delta memakai timer baru = timer dibaca
// sesudah Exists). Jadwal/reload/gate lain tidak
// diskrip; preset sink hanya penunjuk/int/float
// fabrikasi yang dibuang/dibaca klaim apa adanya.
//
// Yang ditolak gelombang ini: FindPedFrameFromNameCB
// 112 0x45D81C (callback literal jujur potensial tapi
// sink lebih banyak: GetFrameNodeName + strcasecmp
// libc + RwFrameForAllChildren perekam + alamat
// callback sendiri via GOT -- kandidat berikut,
// bukan termurah), saudara TU Im2DRenderQuad 120
// 0x6DBE74 (RwIm2D hindari), CShadowCamera D1/D2
// 4 byte alias satu badan (dtor hindari),
// DrawBorderAroundTexture 8 (gate stub), saudara
// traversal SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (traversal
// murni, tetap ditolak), dan sisa daftar hindari
// wave39-128 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai
// klaim, callback traversal Clump/Ped/Models,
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
// keluarga hindari, kantong wave92-128 tuntas per
// simbol diambil).
// Kandidat berikutnya: FindPedFrameFromNameCB 112
// (strcasecmp nama+1/frameName+1, state found di
// data+0x08, sink RwFrameForAllChildren perekam
// tanpa traversal + slot alamat callback sendiri),
// dinilai per sink/state; saudara traversal 56/52
// tetap ditolak, jangan paksa bila gate/orkestrasi
// murni. Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: atomic null + data null (deref lane
// frame tanpa guard; atomic null + data bukan-null
// diskrip karena tak ada deref), material null
// diteruskan ke sink apa adanya (diskrip, isi sink
// tidak diklaim), lane frame/data berisi penunjuk
// bukan objek valid selain sentinel yang diteruskan
// apa adanya, timer tidak dibaca saat Exists=0
// (teramati disasm cbz, tidak dibuktikan skrip),
// payload NaN timer selain yang diskrip, isi
// seberang sink tidak diklaim, slot GOT di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip jadi
// tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w129_sethierarchy SetHierarchyForSkinAtomic
//                     0x45BA4C
//   w129_materialuv   MaterialUpdateUVAnimCB 0x4CBD70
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

namespace wave129 {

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
    char buf[12];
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
uint32_t fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return u;
}
float fromBits(uint32_t u) {
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

struct Fixture {
    alignas(8) unsigned char atomic[2][0x40];
    alignas(8) unsigned char material[2][0x40];
    alignas(8) unsigned char frame[2][0x20];
    alignas(8) unsigned char hier[2][0x20];
    alignas(8) unsigned char dataObj[0x20];
};
alignas(8) static Fixture g_fix[2];
alignas(4) static float g_timer = 0.0f; // fabrikasi GOT timer
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x1000)))
        return "SENTINEL";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
        if (p == F.material[i]) return "MAT" + num(i);
        if (p == F.frame[i]) return "FRAME" + num(i);
        if (p == F.hier[i]) return "HIER" + num(i);
    }
    if (p == F.dataObj) return "DATA";
    return "BADPTR";
}
// tag: 0 null, 1/2 ATOMIC, 3/4 MAT, 5/6 FRAME, 7/8 HIER,
// 9 DATA, 10 SENTINEL
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.atomic[0];
    case 2: return F.atomic[1];
    case 3: return F.material[0];
    case 4: return F.material[1];
    case 5: return F.frame[0];
    case 6: return F.frame[1];
    case 7: return F.hier[0];
    case 8: return F.hier[1];
    case 9: return F.dataObj;
    case 10: return reinterpret_cast<void*>(uintptr_t(0x1000));
    default: return nullptr;
    }
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int sinkRetTag = 0;   // hasil sink penunjuk (dibuang klaim)
    int hierQueue[4] = {0, 0, 0, 0};
    int hierIdx = 0;
    int existsQueue[6] = {0, 0, 0, 0, 0, 0};
    int existsIdx = 0;
    uint32_t timerAfterBits = 0; // timer baru mode 21/23/24
};
Preset g_pre;
int g_setCount = 0, g_getCount = 0;
int g_existsCount = 0, g_addCount = 0, g_applyCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.atomic[i], 0x50 + i, sizeof F.atomic[i]);
        wr<uint32_t>(F.atomic[i], 0x00, 0xA7000000u + (uint32_t)i);
        wr<void*>(F.atomic[i], 0x08, F.frame[i]);
        std::memset(F.material[i], 0x60 + i, sizeof F.material[i]);
        wr<uint32_t>(F.material[i], 0x00, 0xB7000000u + (uint32_t)i);
        std::memset(F.frame[i], 0x70 + i, sizeof F.frame[i]);
        std::memset(F.hier[i], 0x80 + i, sizeof F.hier[i]);
    }
    std::memset(F.dataObj, 0x77, sizeof F.dataObj);
    g_timer = 0.0f;
}
std::string hashAtomic(const unsigned char* a) {
    unsigned char buf[0x40];
    std::memcpy(buf, a, sizeof buf);
    std::memset(buf + 0x08, 0, sizeof(void*)); // lane frame dimask
    return hashBytes(buf, sizeof buf);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state set=" + num(g_setCount) + " get=" + num(g_getCount) +
        " exists=" + num(g_existsCount) + " add=" + num(g_addCount) +
        " apply=" + num(g_applyCount) +
        " frame0=" + tagPtr(rd<void*>(F.atomic[0], 0x08)) +
        " frame1=" + tagPtr(rd<void*>(F.atomic[1], 0x08)) +
        " timer=0x" + hex32(fbits(g_timer)) +
        " hash=" + hashAtomic(F.atomic[0]) + "/" +
        hashAtomic(F.atomic[1]) + "/" +
        hashBytes(F.material[0], sizeof F.material[0]) + "/" +
        hashBytes(F.material[1], sizeof F.material[1]));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 SetHAnim: lane frame ATOMIC0 jadi FRAME1
// 12 GetHier: reentransi klaim ATOMIC1 data=HIER1
// 13 SetHAnim: reentransi klaim ATOMIC1 data=null
// 21 AddAnimTime: timer diganti sesudah catat
// 22 Exists: reentransi klaim MAT1 sebelum kembali
// 23 ApplyUpdate: timer diganti sesudah catat
// 24 Exists: timer diganti sebelum kembali preset
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    if (atMode == 11) {
        wr<void*>(F.atomic[0], 0x08, ptrByTag(6));
    } else if (atMode == 12) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic[1], F.hier[1]);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 13) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic[1], nullptr);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 22) {
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.material[1], F.dataObj);
        out("reentransi-kembali=" + tagPtr(inner));
    } else if (atMode == 21 || atMode == 23 || atMode == 24) {
        g_timer = fromBits(g_pre.timerAfterBits);
    }
}
void* rec_SetHAnim(void* atomic, void* hier) {
    ++g_setCount;
    out("RpSkinAtomicSetHAnimHierarchy[sink](atomic=" +
        tagPtr(atomic) + ",hier=" + tagPtr(hier) + ")");
    maybeMutate(11);
    maybeMutate(13);
    return ptrByTag(g_pre.sinkRetTag);
}
void* rec_GetHier(void* frame) {
    ++g_getCount;
    out("GetAnimHierarchyFromFrame[sink](frame=" + tagPtr(frame) +
        ")");
    maybeMutate(12);
    int tag = g_pre.hierIdx < 4 ? g_pre.hierQueue[g_pre.hierIdx++]
                                : 0;
    return ptrByTag(tag);
}
int rec_Exists(void* material) {
    ++g_existsCount;
    out("RpMaterialUVAnimExists[sink](material=" + tagPtr(material) +
        ")");
    maybeMutate(22);
    maybeMutate(24);
    return g_pre.existsIdx < 6 ? g_pre.existsQueue[g_pre.existsIdx++]
                               : 0;
}
void* rec_AddTime(void* material, float delta) {
    ++g_addCount;
    out("RpMaterialUVAnimAddAnimTime[sink](material=" +
        tagPtr(material) + ",delta=0x" + hex32(fbits(delta)) + ")");
    maybeMutate(21);
    return ptrByTag(g_pre.sinkRetTag);
}
void* rec_Apply(void* material) {
    ++g_applyCount;
    out("RpMaterialUVAnimApplyUpdate[sink](material=" +
        tagPtr(material) + ")");
    maybeMutate(23);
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
        which == 0 ? "_ZL25SetHierarchyForSkinAtomicP8RpAtomicPv"
                   : "_Z22MaterialUpdateUVAnimCBP10RpMaterialPv";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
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
        patchBoth("RpSkinAtomicSetHAnimHierarchy",
                  reinterpret_cast<void*>(&rec_SetHAnim),
                  "w129 slot GOT RpSkinAtomicSetHAnimHierarchy");
        patchBoth("_Z25GetAnimHierarchyFromFrameP7RwFrame",
                  reinterpret_cast<void*>(&rec_GetHier),
                  "w129 slot GOT GetAnimHierarchyFromFrame");
    } else {
        patchBoth("_Z22RpMaterialUVAnimExistsPK10RpMaterial",
                  reinterpret_cast<void*>(&rec_Exists),
                  "w129 slot GOT RpMaterialUVAnimExists");
        patchBoth("_Z27RpMaterialUVAnimAddAnimTimeP10RpMaterialf",
                  reinterpret_cast<void*>(&rec_AddTime),
                  "w129 slot GOT RpMaterialUVAnimAddAnimTime");
        patchBoth("_Z27RpMaterialUVAnimApplyUpdateP10RpMaterial",
                  reinterpret_cast<void*>(&rec_Apply),
                  "w129 slot GOT RpMaterialUVAnimApplyUpdate");
        patchBoth("_ZN6CTimer12ms_fTimeStepE",
                  reinterpret_cast<void*>(&g_timer),
                  "w129 slot GOT CTimer::ms_fTimeStep");
    }
    c.check(ok, which == 0 ? "w129 GOT patch sethierarchy"
                           : "w129 GOT patch materialuv");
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
        g_setCount = g_getCount = 0;
        g_existsCount = g_addCount = g_applyCount = 0;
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

void runHierarchy(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar data bukan-null: SetHAnim saja, kembali
    // null, lane frame tidak dibaca (GetHier absen).
    script(c,
           {"RpSkinAtomicSetHAnimHierarchy[sink](atomic=ATOMIC0,"
            "hier=HIER0)",
            "kembali=null", "state set=1 get=0"},
           {"BADPTR", "GetAnimHierarchyFromFrame[sink]"},
           "w129 hier data eksplisit",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.atomic[0], F.hier[0]);
           });
    // Dasar data null: frame dari lane +0x08, hasil
    // GetHier diteruskan ke SetHAnim, kembali atomic.
    script(c,
           {"GetAnimHierarchyFromFrame[sink](frame=FRAME0)",
            "hier=HIER1", "kembali=ATOMIC0", "state set=1 get=1"},
           {"BADPTR"},
           "w129 hier data null frame lane",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.hierQueue[0] = 8; // HIER1
               call(side, F.atomic[0], nullptr);
           });
    // GetHier kembali null: SetHAnim(atomic,null)
    // tetap dipanggil, kembali atomic.
    script(c,
           {"frame=FRAME1", "hier=null", "kembali=ATOMIC1",
            "state set=1 get=1"},
           {"BADPTR"},
           "w129 hier gethier null",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.atomic[1], nullptr);
           });
    // Data sentinel/alias apa pun bukan-null: jalur
    // eksplisit, diteruskan apa adanya; atomic null +
    // data bukan-null tanpa deref.
    script(c,
           {"hier=SENTINEL", "hier=ATOMIC0", "atomic=null,hier=HIER0",
            "state set=3 get=0", "kembali=null"},
           {"BADPTR", "GetAnimHierarchyFromFrame[sink]"},
           "w129 hier data sentinel alias atomic null",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.atomic[1], ptrByTag(10));
               call(side, F.atomic[0], F.atomic[0]);
               call(side, nullptr, F.hier[0]);
           });
    // Lane frame null/sentinel/data: diteruskan ke
    // GetHier apa adanya, hasil antrean ke SetHAnim.
    script(c,
           {"frame=null", "frame=SENTINEL", "frame=DATA",
            "hier=HIER0", "hier=DATA", "state set=3 get=3"},
           {"BADPTR"},
           "w129 hier lane frame aneh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.hierQueue[0] = 7; // HIER0
               g_pre.hierQueue[1] = 9; // DATA
               g_pre.hierQueue[2] = 10; // SENTINEL
               wr<void*>(F.atomic[0], 0x08, nullptr);
               call(side, F.atomic[0], nullptr);
               wr<void*>(F.atomic[0], 0x08, ptrByTag(10));
               call(side, F.atomic[0], nullptr);
               wr<void*>(F.atomic[0], 0x08, F.dataObj);
               call(side, F.atomic[0], nullptr);
           });
    // Hasil SetHAnim dibuang kedua jalur.
    script(c,
           {"state set=3 get=1", "kembali=null", "kembali=ATOMIC0"},
           {"BADPTR"},
           "w129 hier hasil sethanim dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.sinkRetTag = 9;
               call(side, F.atomic[0], F.hier[0]);
               g_pre.sinkRetTag = 0;
               g_pre.hierQueue[0] = 7;
               call(side, F.atomic[0], nullptr);
               g_pre.sinkRetTag = 2;
               call(side, F.atomic[0], F.hier[1]);
           });
    // Mutasi perekam lane frame jadi FRAME1 saat
    // SetHAnim pertama; panggilan data-null kedua
    // membaca lane baru.
    script(c,
           {"mutasi(mode=11)", "panggil-kedua", "frame=FRAME1",
            "frame0=FRAME1", "state set=2 get=1"},
           {"BADPTR", "frame=FRAME0"},
           "w129 hier mutasi lane frame perekam",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 11;
               g_pre.hierQueue[0] = 8;
               call(side, F.atomic[0], F.hier[0]);
               out("panggil-kedua");
               call(side, F.atomic[0], nullptr);
           });
    // Reentransi GetHier: klaim bersarang ATOMIC1
    // data=HIER1 (SetHAnim, kembali null), luar lanjut
    // SetHAnim(ATOMIC0, preset HIER0), kembali ATOMIC0.
    script(c,
           {"mutasi(mode=12)", "atomic=ATOMIC1,hier=HIER1",
            "reentransi-kembali=null", "atomic=ATOMIC0,hier=HIER0",
            "kembali=ATOMIC0", "state set=2 get=1"},
           {"BADPTR"},
           "w129 hier reentransi gethier",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 12;
               g_pre.hierQueue[0] = 7;
               call(side, F.atomic[0], nullptr);
           });
    // Reentransi SetHAnim: klaim bersarang ATOMIC1
    // data=null (GetHier FRAME1 + SetHAnim), luar
    // kembali null (jalur eksplisit).
    script(c,
           {"mutasi(mode=13)", "frame=FRAME1",
            "reentransi-kembali=ATOMIC1", "kembali=null",
            "state set=2 get=1"},
           {"BADPTR"},
           "w129 hier reentransi sethanim",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 13;
               g_pre.hierQueue[0] = 7;
               call(side, F.atomic[0], F.hier[0]);
           });
}

void runMaterial(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* material, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(material, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar: exists=1, timer 100 -> delta 2.0 bit
    // persis, Add lalu Apply, kembali material.
    script(c,
           {"RpMaterialUVAnimExists[sink](material=MAT0)",
            "delta=0x40000000",
            "RpMaterialUVAnimApplyUpdate[sink](material=MAT0)",
            "kembali=MAT0", "state set=0 get=0 exists=1 add=1 "
            "apply=1"},
           {"BADPTR"},
           "w129 uv dasar delta dua",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1;
               g_timer = 100.0f;
               call(side, F.material[0], F.dataObj);
           });
    // Exists=0: Add/Apply absen, kembali material,
    // timer apa pun tidak teramati berubah.
    script(c,
           {"exists=2 add=0 apply=0", "kembali=MAT0",
            "timer=0x42c80000"},
           {"BADPTR", "AddAnimTime[sink]", "ApplyUpdate[sink]"},
           "w129 uv exists nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_timer = 100.0f;
               call(side, F.material[0], nullptr);
               call(side, F.material[0], F.dataObj);
           });
    // Gate kata penuh: preset 2/-1/0x80000000 semua
    // benar (cbz w0 kedua sisi); delta bit-persis
    // 1/50, -50/50=-1, 7.5/50.
    script(c,
           {"delta=0x3ca3d70a", "delta=0xbf800000",
            "delta=0x3e19999a", "exists=3 add=3 apply=3"},
           {"BADPTR"},
           "w129 uv gate kata penuh delta",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 2;
               g_pre.existsQueue[1] = -1;
               g_pre.existsQueue[2] =
                   static_cast<int>(0x80000000u);
               g_timer = 1.0f;
               call(side, F.material[0], nullptr);
               g_timer = -50.0f;
               call(side, F.material[0], nullptr);
               g_timer = 7.5f;
               call(side, F.material[0], nullptr);
           });
    // Float tepi bit-persis: +0, -0, inf, NaN qNaN
    // payload, subnormal terkecil /50 -> +0.
    script(c,
           {"delta=0x00000000", "delta=0x80000000",
            "delta=0x7f800000",
            "exists=5 add=5 apply=5"},
           {"BADPTR"},
           "w129 uv float tepi",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 5; ++i) g_pre.existsQueue[i] = 1;
               const uint32_t timers[5] = {0x00000000u, 0x80000000u,
                                           0x7f800000u, 0x7fc00001u,
                                           0x00000001u};
               for (uint32_t t : timers) {
                   g_timer = fromBits(t);
                   call(side, F.material[0], nullptr);
               }
           });
    // Data diabaikan + material kedua + material null
    // diteruskan ke sink apa adanya.
    script(c,
           {"material=MAT1", "material=null", "kembali=MAT1",
            "kembali=null", "exists=3 add=3 apply=3"},
           {"BADPTR"},
           "w129 uv data diabaikan mat null",
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 3; ++i) g_pre.existsQueue[i] = 1;
               g_timer = 50.0f;
               call(side, F.material[1], nullptr);
               call(side, F.material[1], ptrByTag(10));
               call(side, nullptr, F.material[0]);
           });
    // Hasil Add/Apply dibuang.
    script(c,
           {"exists=2 add=2 apply=2", "kembali=MAT0"},
           {"BADPTR"},
           "w129 uv hasil sink dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1;
               g_pre.existsQueue[1] = 1;
               g_timer = 50.0f;
               g_pre.sinkRetTag = 9;
               call(side, F.material[0], nullptr);
               g_pre.sinkRetTag = 0;
               call(side, F.material[0], nullptr);
           });
    // Mutasi AddAnimTime mengganti timer 100->250:
    // delta berjalan tetap 2.0, panggilan kedua 5.0.
    script(c,
           {"mutasi(mode=21)", "delta=0x40000000",
            "delta=0x40a00000", "timer=0x437a0000",
            "exists=2 add=2 apply=2"},
           {"BADPTR"},
           "w129 uv mutasi timer addtime",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1;
               g_pre.existsQueue[1] = 1;
               g_pre.mutateMode = 21;
               g_pre.timerAfterBits = 0x437a0000u; // 250.0f
               g_timer = 100.0f;
               call(side, F.material[0], nullptr);
               call(side, F.material[0], nullptr);
           });
    // Mutasi Exists mengganti timer 100->250 sebelum
    // kembali 1: delta 5.0 (timer dibaca sesudah
    // Exists, bukan sebelum).
    script(c,
           {"mutasi(mode=24)", "delta=0x40a00000",
            "exists=1 add=1 apply=1"},
           {"BADPTR", "delta=0x40000000"},
           "w129 uv mutasi timer exists urutan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1;
               g_pre.mutateMode = 24;
               g_pre.timerAfterBits = 0x437a0000u;
               g_timer = 100.0f;
               call(side, F.material[0], nullptr);
           });
    // Mutasi ApplyUpdate mengganti timer; panggilan
    // kedua delta baru, urutan Add<Apply per panggilan
    // teramati log persis.
    script(c,
           {"mutasi(mode=23)", "delta=0x3f800000",
            "delta=0x40000000", "exists=2 add=2 apply=2"},
           {"BADPTR"},
           "w129 uv mutasi timer apply",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1;
               g_pre.existsQueue[1] = 1;
               g_pre.mutateMode = 23;
               g_pre.timerAfterBits = 0x42c80000u; // 100.0f
               g_timer = 50.0f;
               call(side, F.material[0], nullptr);
               call(side, F.material[0], nullptr);
           });
    // Reentransi Exists: klaim bersarang MAT1
    // (exists antrean kedua=1, Add+Apply MAT1),
    // luar lanjut Add+Apply MAT0.
    script(c,
           {"mutasi(mode=22)", "material=MAT1",
            "reentransi-kembali=MAT1", "kembali=MAT0",
            "exists=2 add=2 apply=2"},
           {"BADPTR"},
           "w129 uv reentransi exists",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.existsQueue[0] = 1; // bersarang
               g_pre.existsQueue[1] = 1; // luar
               g_pre.mutateMode = 22;
               g_timer = 50.0f;
               call(side, F.material[0], F.dataObj);
           });
}

} // namespace wave129

// ------------------------------------------------------------- case
DT_TEST(wave129, w129_sethierarchy,
        "_ZL25SetHierarchyForSkinAtomicP8RpAtomicPv") {
    using namespace wave129;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runHierarchy(c, fn);
}
DT_TEST(wave129, w129_materialuv,
        "_Z22MaterialUpdateUVAnimCBP10RpMaterialPv") {
    using namespace wave129;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runMaterial(c, fn);
}
