// Differential A/B wave 128: pasangan callback
// RealTimeShadow saudara TU label blanket
// Renderer/CShadowCamera -- ShCamStdClumpRenderCB
// 72 byte 0x6DB6B0 + ShCamStdClumpRenderVehicleCB
// 68 byte 0x6DB66C (TU Renderer/RealTimeShadow.cpp,
// rev RealTimeShadowFree.cpp) = 2 simbol, 140 byte,
// 2 badan, 2 case. HEAD 27662e9 (wave127), verified
// 12.636/18.265 (69,18%), cases 15.292.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.372 baris / 1.348 nama unik /
// 895.384 byte, semuanya `reversed`; sesudah file ini
// 1.370 / 1.346 / 895.244, cases 15.292 -> 15.294.
// Rekonsiliasi: klaim DT_TEST menutup 16.893 baris
// (12.636 verified + 4.257 reversed menunggu lulus
// perangkat); sesudah file ini 16.895 (12.636 +
// 4.259). World/Streaming 203/141.144 ->
// 201/141.004. Kantong wave92-127 tuntas per simbol
// diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// RpClumpForAllAtomics CShadowCamera::Update, yang
// tidak diklaim/dipakai di sini), berbagi state lane
// renderCallBack atomic+0x70 dan sink yang sama, dan
// seluruh perilaku badannya teramati persis.
// RenderCB: simpan old callback, tulis
// AtomicDefaultRenderCallBack ke lane SEBELUM sink
// (perekam membaca lane saat masuk = DEFAULTCB),
// panggil sink, pulihkan old -- quirk: old null
// dipulihkan sebagai DEFAULTCB, bukan null. Data
// tidak dibaca, hasil sink dibuang, kembali atomic.
// VehicleCB: render hanya bila flag byte+0x02 bit2
// terpasang DAN lane !=
// CVisibilityPlugins::RenderVehicleReallyLowDetailCB
// (tbz dulu, jadi lane tidak dibaca bila bit2 mati --
// teramati disasm, skrip hanya membuktikan hasil);
// lane tidak pernah ditukar (perekam melihat callback
// asal), data tidak dibaca, kembali atomic. Perilaku
// di seberang sink (render asli) tidak diklaim.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// RealTimeShadowFree.cpp, kedua badan rev setara
// modulo penjadwalan):
// - ShCamStdClumpRenderCB: ldr x20,[x19,#0x70] old;
//   GOT 0x84E820 (GLOB_DAT
//   _Z27AtomicDefaultRenderCallBackP8RpAtomic,
//   nilai 0x2B9B08) ldr x21, str [x19,#0x70];
//   bl PLT 0x226CE0 (JUMP_SLOT 0x844720 nama sama);
//   cmp x20,#0, csel x8,x21,x20,eq, str [x19,#0x70];
//   kembali atomic. Rev: GOT load nama sama sebelum
//   baca old (urutan tak teramati: tak ada panggilan
//   di antaranya), CALL26 nama sama, csel sama.
// - ShCamStdClumpRenderVehicleCB: ldrb w8,[x19,#2],
//   tbz w8,#2 -> akhir; GOT 0x84F068 (GLOB_DAT
//   _ZN18CVisibilityPlugins30RenderVehicleReally-
//   LowDetailCBEP8RpAtomic, nilai 0x6FA1E8) ldr x9,
//   ldr x8,[x19,#0x70], cmp, b.eq -> akhir; bl PLT
//   0x226CE0; kembali atomic. Rev sama persis
//   (tbz/cmp/b.eq, GOT nama sama, CALL26 sink).
// - Rev klaim: static _ZL di RealTimeShadowFree.cpp,
//   satu-satunya definisi nama itu di source/
//   (salinan ShadowCamera.cpp bernama
//   shCamStdClumpRenderCB huruf kecil, nama beda) --
//   aturan globalize build (lokal hanya bila tepat
//   satu definisi) membuat rev__ZL21.../rev__ZL28...
//   deterministik menunjuk badan Free, tidak ada
//   duplikat nama qualified/pairAt. Sink/alamat
//   callback rev bernama rev__Z27.../rev__ZN18...30...
//   (definisi RwClump.cpp/VisibilityPlugins.cpp).
// Setup gagal eksplisit bila ekspor rev_ klaim atau
// slot GOT wajib hilang di salah satu DSO (nama polos
// + awalan rev_ di sisi rev): AtomicDefaultRender-
// CallBack wajib >=2 slot di case RenderCB (slot
// alamat GLOB_DAT + slot panggilan JUMP_SLOT, orig
// tepat 2: 0x84E820/0x844720) dan >=1 di VehicleCB;
// RenderVehicleReallyLowDetailCB wajib >=1 slot di
// VehicleCB (orig tepat 1: 0x84F068). Semua slot
// bernama itu di kedua DSO dipatch ke perekam/
// sentinel dan dipulihkan sesudah case; kode lain
// yang memakai slot itu tidak jalan selama case.
//
// Fabrikasi per sisi: atomic[2] 0xA8 (flags +0x02,
// lane callback +0x70), dataObj 0x20; seed pola sama
// kedua sisi, lane di-seed sentinel callback yang
// sama (DEFAULTCB=perekam sink, LOWDETAIL=sentinel
// GOT, CB1/CB2 dummy tak pernah dipanggil), oracle
// log+state persis (hash lane penunjuk dimask,
// tag lane/flags dilog terpisah) + model-check
// hadir/absen per skrip. Perekam sink mencatat
// atomic+lane+flags saat masuk dan kembali penunjuk
// preset yang dibuang klaim. Tidak ada global
// fabrikasi: satu-satunya state bersama adalah lane
// atomic + nilai GOT callback yang dipatch.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 RenderCB perekam mengganti
// lane jadi CB2 sesudah mencatat (pulih tetap old);
// 12 RenderCB reentransi klaim bersarang atomic1
// old null; 13 RenderCB perekam mengosongkan lane
// (old null -> pulih DEFAULTCB); 21 VehicleCB
// perekam mematikan bit2 + lane=LOWDETAIL sesudah
// mencatat (panggilan kedua tidak render); 22
// VehicleCB reentransi klaim bersarang atomic1.
// Jadwal/reload/gate lain tidak diskrip; preset sink
// hanya penunjuk fabrikasi/null yang dibuang klaim.
//
// Yang ditolak gelombang ini: saudara TU
// Im2DRenderQuad 120 0x6DBE74 (RwIm2D hindari),
// CShadowCamera D1/D2 4 byte alias satu badan
// (dtor hindari), DrawBorderAroundTexture 8 (gate
// stub), saudara traversal SetCustomCarPlateCB 56 /
// SetCustomCarPlateAfterUpgradeCB 52 (traversal
// murni, tetap ditolak), SetHierarchyForSkinAtomic
// 72 + MaterialUpdateUVAnimCB 80 +
// FindPedFrameFromNameCB 112 (callback literal jujur
// potensial tapi sink/global lebih banyak --
// kandidat berikut, bukan termurah), dan sisa daftar
// hindari wave39-127 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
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
// keluarga hindari, kantong wave92-127 tuntas per
// simbol diambil).
// Kandidat berikutnya: SetHierarchyForSkinAtomic 72
// (saudara TU ClumpModelInfo wave126, dua sink GOT)
// + MaterialUpdateUVAnimCB 80 (tiga sink GOT +
// CTimer::ms_fTimeStep GOT data, float /50) atau
// FindPedFrameFromNameCB 112 (strcasecmp +1/+1,
// state found, sink RwFrameForAllChildren perekam
// tanpa traversal), dinilai per sink/state; saudara
// traversal 56/52 tetap ditolak, jangan paksa bila
// gate/orkestrasi murni. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::GenerateOneRandomCar
// 7656, CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: atomic null/sentinel (kedua badan deref
// lane/flags tanpa guard), lane berisi penunjuk
// bukan callback valid selain sentinel yang
// dibandingkan/dipulihkan apa adanya (tidak pernah
// dipanggil klaim), pembacaan lane VehicleCB saat
// bit2 mati (short-circuit tbz teramati disasm,
// tidak dibuktikan skrip), isi seberang sink tidak
// diklaim, slot GOT/alamat callback di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak bergantung
// padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w128_shcamrender  ShCamStdClumpRenderCB 0x6DB6B0
//   w128_shcamvehicle ShCamStdClumpRenderVehicleCB
//                     0x6DB66C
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

namespace wave128 {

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
std::string hex8(unsigned v) {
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

struct Fixture {
    alignas(8) unsigned char atomic[2][0xA8];
    alignas(8) unsigned char dataObj[0x20];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};

// Sentinel callback: tidak pernah dipanggil klaim,
// hanya dibandingkan/disimpan/dipulihkan.
void* rec_LowDetail(void* atomic) { return atomic; }
void* rec_Other1(void* atomic) { return atomic; }
void* rec_Other2(void* atomic) { return atomic; }
void* rec_AtomicDefault(void* atomic); // perekam sink

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i)
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
    if (p == F.dataObj) return "DATA";
    if (p == reinterpret_cast<const void*>(&rec_AtomicDefault))
        return "DEFAULTCB";
    if (p == reinterpret_cast<const void*>(&rec_LowDetail))
        return "LOWDETAIL";
    if (p == reinterpret_cast<const void*>(&rec_Other1))
        return "CB1";
    if (p == reinterpret_cast<const void*>(&rec_Other2))
        return "CB2";
    return "BADPTR";
}
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.atomic[0];
    case 2: return F.atomic[1];
    case 3: return F.dataObj;
    default: return nullptr;
    }
}
void* cbByTag(int tag) {
    switch (tag) {
    case 1:
        return reinterpret_cast<void*>(&rec_AtomicDefault);
    case 2: return reinterpret_cast<void*>(&rec_LowDetail);
    case 3: return reinterpret_cast<void*>(&rec_Other1);
    case 4: return reinterpret_cast<void*>(&rec_Other2);
    default: return nullptr;
    }
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int sinkRetTag = 0; // hasil sink (dibuang klaim)
};
Preset g_pre;
int g_renderCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.atomic[i], 0x50 + i, sizeof F.atomic[i]);
        wr<uint32_t>(F.atomic[i], 0x00, 0xA7000000u + (uint32_t)i);
        wr<void*>(F.atomic[i], 0x70, cbByTag(3));
    }
    std::memset(F.dataObj, 0x77, sizeof F.dataObj);
}
void setAtomic(int side, int idx, unsigned flags, int cbTag) {
    Fixture& F = g_fix[side];
    F.atomic[idx][0x02] = static_cast<unsigned char>(flags);
    wr<void*>(F.atomic[idx], 0x70, cbByTag(cbTag));
}
std::string hashAtomic(const unsigned char* a) {
    unsigned char buf[0xA8];
    std::memcpy(buf, a, sizeof buf);
    std::memset(buf + 0x70, 0, sizeof(void*)); // lane dimask
    return hashBytes(buf, sizeof buf);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state render=" + num(g_renderCount) +
        " cb0=" + tagPtr(rd<void*>(F.atomic[0], 0x70)) +
        " cb1=" + tagPtr(rd<void*>(F.atomic[1], 0x70)) +
        " flags0=0x" + hex8(F.atomic[0][0x02]) +
        " flags1=0x" + hex8(F.atomic[1][0x02]) +
        " hash=" + hashAtomic(F.atomic[0]) + "/" +
        hashAtomic(F.atomic[1]) + "/" +
        hashBytes(F.dataObj, sizeof F.dataObj));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 RenderCB: lane ATOMIC0 jadi CB2 sesudah catat
// 12 RenderCB: reentransi klaim ATOMIC1 bersarang
// 13 RenderCB: lane ATOMIC0 dikosongkan sesudah catat
// 21 VehicleCB: bit2 ATOMIC0 dimatikan + lane LOWDETAIL
// 22 VehicleCB: reentransi klaim ATOMIC1 bersarang
void* rec_AtomicDefault(void* atomic) {
    ++g_renderCount;
    Fixture& F = g_fix[g_side];
    bool isFix = atomic == F.atomic[0] || atomic == F.atomic[1];
    out("AtomicDefaultRenderCallBack[sink](atomic=" +
        tagPtr(atomic) + ",cb=" +
        (isFix ? tagPtr(rd<void*>(atomic, 0x70))
               : std::string("?")) +
        ",flags=" +
        (isFix ? "0x" + hex8(static_cast<unsigned char*>(
                              atomic)[0x02])
               : std::string("?")) +
        ")");
    if (!g_pre.mutated && g_pre.mutateMode != 0) {
        int mode = g_pre.mutateMode;
        g_pre.mutated = true;
        if (mode == 11) {
            wr<void*>(F.atomic[0], 0x70, cbByTag(4));
            out("mutasi-render(mode=11)");
        } else if (mode == 13) {
            wr<void*>(F.atomic[0], 0x70, nullptr);
            out("mutasi-render(mode=13)");
        } else if (mode == 21) {
            F.atomic[0][0x02] &=
                static_cast<unsigned char>(~0x04u);
            wr<void*>(F.atomic[0], 0x70, cbByTag(2));
            out("mutasi-vehicle(mode=21)");
        } else if (mode == 12 || mode == 22) {
            out("reentransi-shcam(mode=" + num(mode) + ")");
            void* inner = reinterpret_cast<void* (*)(void*,
                                                      void*)>(
                g_claimFn[g_side])(F.atomic[1], F.dataObj);
            out("reentransi-shcam-kembali=" + tagPtr(inner));
        }
    }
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
        which == 0 ? "_ZL21ShCamStdClumpRenderCBP8RpAtomicPv"
                   : "_ZL28ShCamStdClumpRenderVehicleCBP8RpAtomicPv";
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
                         int minSlots, const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found >= minSlots, what);
            if (found < minSlots) ok = false;
        }
    };
    // RenderCB butuh slot alamat + slot panggilan sink;
    // VehicleCB hanya slot panggilan sink + slot alamat
    // callback low-detail untuk gate eq.
    patchBoth("_Z27AtomicDefaultRenderCallBackP8RpAtomic",
              reinterpret_cast<void*>(&rec_AtomicDefault),
              which == 0 ? 2 : 1,
              "w128 slot GOT AtomicDefaultRenderCallBack");
    if (which == 1)
        patchBoth("_ZN18CVisibilityPlugins30RenderVehicleReally"
                  "LowDetailCBEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_LowDetail), 1,
                  "w128 slot GOT RenderVehicleReallyLowDetailCB");
    c.check(ok, which == 0 ? "w128 GOT patch shcamrender"
                           : "w128 GOT patch shcamvehicle");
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
        g_renderCount = 0;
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

void runRender(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar: old CB1, sink melihat lane DEFAULTCB
    // (tukar sebelum render), pulih CB1, hasil sink
    // DATA dibuang, kembali ATOMIC0.
    script(c,
           {"AtomicDefaultRenderCallBack[sink](atomic=ATOMIC0,"
            "cb=DEFAULTCB,flags=0x00)",
            "kembali=ATOMIC0", "state render=1 cb0=CB1"},
           {"BADPTR"},
           "w128 render tukar pulih cb1",
           [&](int side) {
               setAtomic(side, 0, 0x00, 3);
               g_pre.sinkRetTag = 3;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
    // Quirk old null: pulih DEFAULTCB, bukan null.
    script(c,
           {"cb=DEFAULTCB", "kembali=ATOMIC0",
            "state render=1 cb0=DEFAULTCB"},
           {"BADPTR", "cb0=null"},
           "w128 render old null quirk",
           [&](int side) {
               setAtomic(side, 0, 0x04, 0);
               call(side, g_fix[side].atomic[0], nullptr);
           });
    // Old sudah DEFAULTCB / LOWDETAIL: sink tetap
    // DEFAULTCB, pulih persis old masing-masing.
    script(c,
           {"state render=1 cb0=DEFAULTCB",
            "state render=2 cb0=LOWDETAIL", "kembali=ATOMIC0"},
           {"BADPTR"},
           "w128 render old default lowdetail",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 0, 0xFF, 1);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0xFF, 2);
               call(side, F.atomic[0], F.dataObj);
           });
    // Data diabaikan: null/sentinel/alias atomic;
    // flags apa pun tidak menggate RenderCB.
    script(c,
           {"flags=0x00", "flags=0xff", "state render=3 cb0=CB2",
            "kembali=ATOMIC0"},
           {"BADPTR"},
           "w128 render data flags diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 0, 0x00, 4);
               call(side, F.atomic[0], nullptr);
               setAtomic(side, 0, 0xFF, 4);
               call(side, F.atomic[0],
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side, F.atomic[0], F.atomic[0]);
           });
    // Atomic kedua + hasil sink bergantian dibuang.
    script(c,
           {"atomic=ATOMIC1,cb=DEFAULTCB", "kembali=ATOMIC1",
            "cb1=CB2", "state render=3"},
           {"BADPTR"},
           "w128 render atomic1 hasil sink dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 1, 0x04, 4);
               g_pre.sinkRetTag = 0;
               call(side, F.atomic[1], F.dataObj);
               g_pre.sinkRetTag = 1;
               call(side, F.atomic[1], F.dataObj);
               g_pre.sinkRetTag = 2;
               call(side, F.atomic[1], F.dataObj);
           });
    // Mutasi perekam lane jadi CB2 saat render:
    // pulih tetap old CB1 (bukan baca-balik lane).
    script(c,
           {"mutasi-render(mode=11)", "panggil-kedua",
            "state render=1 cb0=CB1", "state render=2 cb0=CB1"},
           {"BADPTR", "cb0=CB2"},
           "w128 render mutasi lane perekam",
           [&](int side) {
               setAtomic(side, 0, 0x04, 3);
               g_pre.mutateMode = 11;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
               out("panggil-kedua");
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
    // Mutasi perekam mengosongkan lane, old null:
    // pulih tetap DEFAULTCB.
    script(c,
           {"mutasi-render(mode=13)",
            "state render=1 cb0=DEFAULTCB"},
           {"BADPTR", "cb0=null"},
           "w128 render mutasi kosong old null",
           [&](int side) {
               setAtomic(side, 0, 0x04, 0);
               g_pre.mutateMode = 13;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
    // Reentransi: sink memanggil klaim bersarang
    // ATOMIC1 old null (pulih DEFAULTCB); luar pulih
    // CB1, kembali luar ATOMIC0.
    script(c,
           {"reentransi-shcam(mode=12)",
            "atomic=ATOMIC1,cb=DEFAULTCB",
            "reentransi-shcam-kembali=ATOMIC1",
            "kembali=ATOMIC0", "cb0=CB1 cb1=DEFAULTCB",
            "state render=2"},
           {"BADPTR"},
           "w128 render reentransi sink",
           [&](int side) {
               setAtomic(side, 0, 0x04, 3);
               setAtomic(side, 1, 0x00, 0);
               g_pre.mutateMode = 12;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
}

void runVehicle(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar: bit2 terpasang, lane CB1 bukan LOWDETAIL:
    // render sekali, sink melihat lane asal CB1 (tidak
    // ditukar), lane tetap CB1, hasil sink dibuang.
    script(c,
           {"AtomicDefaultRenderCallBack[sink](atomic=ATOMIC0,"
            "cb=CB1,flags=0x04)",
            "kembali=ATOMIC0", "state render=1 cb0=CB1"},
           {"BADPTR", "cb=DEFAULTCB"},
           "w128 vehicle render bit2 cb1",
           [&](int side) {
               setAtomic(side, 0, 0x04, 3);
               g_pre.sinkRetTag = 3;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
    // Bit2 mati (bit lain apa pun): tidak render,
    // kembali atomic, lane utuh.
    script(c,
           {"kembali=ATOMIC0", "state render=0 cb0=CB1",
            "flags0=0xfb"},
           {"BADPTR", "AtomicDefaultRenderCallBack[sink]"},
           "w128 vehicle bit2 mati",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 0, 0x00, 3);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0xFB, 3);
               call(side, F.atomic[0], F.dataObj);
           });
    // Lane LOWDETAIL: tidak render walau bit2
    // terpasang (gate eq), juga saat bit2 mati.
    script(c,
           {"kembali=ATOMIC0", "state render=0 cb0=LOWDETAIL"},
           {"BADPTR", "AtomicDefaultRenderCallBack[sink]"},
           "w128 vehicle lane lowdetail",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 0, 0x04, 2);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0xFF, 2);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0x00, 2);
               call(side, F.atomic[0], F.dataObj);
           });
    // Lane null / DEFAULTCB / CB2 bukan LOWDETAIL:
    // render, sink melihat lane asal, lane utuh.
    script(c,
           {"cb=null", "cb=DEFAULTCB", "cb=CB2",
            "state render=3 cb0=CB2"},
           {"BADPTR"},
           "w128 vehicle lane lain render",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 0, 0x04, 0);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0x04, 1);
               call(side, F.atomic[0], F.dataObj);
               setAtomic(side, 0, 0x04, 4);
               call(side, F.atomic[0], F.dataObj);
           });
    // Data diabaikan + atomic kedua + flags 0xFF.
    script(c,
           {"atomic=ATOMIC1,cb=CB1,flags=0xff",
            "kembali=ATOMIC1", "state render=3"},
           {"BADPTR"},
           "w128 vehicle data diabaikan atomic1",
           [&](int side) {
               Fixture& F = g_fix[side];
               setAtomic(side, 1, 0xFF, 3);
               call(side, F.atomic[1], nullptr);
               call(side, F.atomic[1],
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side, F.atomic[1], F.atomic[1]);
           });
    // Mutasi perekam: bit2 dimatikan + lane LOWDETAIL
    // sesudah render pertama; panggilan kedua tidak
    // render (state baru terbaca klaim).
    script(c,
           {"mutasi-vehicle(mode=21)", "panggil-kedua",
            "state render=1 cb0=LOWDETAIL", "flags0=0x00"},
           {"BADPTR", "state render=2"},
           "w128 vehicle mutasi perekam",
           [&](int side) {
               setAtomic(side, 0, 0x04, 3);
               g_pre.mutateMode = 21;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
               out("panggil-kedua");
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
    // Reentransi: sink memanggil klaim bersarang
    // ATOMIC1 (bit2, CB2) yang ikut render; luar
    // kembali ATOMIC0, lane keduanya utuh.
    script(c,
           {"reentransi-shcam(mode=22)",
            "atomic=ATOMIC1,cb=CB2",
            "reentransi-shcam-kembali=ATOMIC1",
            "kembali=ATOMIC0", "cb0=CB1 cb1=CB2",
            "state render=2"},
           {"BADPTR"},
           "w128 vehicle reentransi sink",
           [&](int side) {
               setAtomic(side, 0, 0x04, 3);
               setAtomic(side, 1, 0x04, 4);
               g_pre.mutateMode = 22;
               call(side, g_fix[side].atomic[0],
                    g_fix[side].dataObj);
           });
}

} // namespace wave128

// ------------------------------------------------------------- case
DT_TEST(wave128, w128_shcamrender,
        "_ZL21ShCamStdClumpRenderCBP8RpAtomicPv") {
    using namespace wave128;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runRender(c, fn);
}
DT_TEST(wave128, w128_shcamvehicle,
        "_ZL28ShCamStdClumpRenderVehicleCBP8RpAtomicPv") {
    using namespace wave128;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runVehicle(c, fn);
}
