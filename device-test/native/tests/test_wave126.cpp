// Differential A/B wave 126: pasangan callback
// kandidat wave125 yang sink-nya semua GOT --
// MoveTexturesCB 44 byte 0x55469C (TU
// Core/FileLoader_overlay.cpp) + SetAtomicPipeCB
// 72 byte 0x45BA04 (TU ModelInfo/ClumpModelInfo.cpp)
// = 2 simbol, 116 byte, 2 badan, 2 case. HEAD
// 1e3fccc (wave125), verified 12.636/18.265
// (69,18%), cases 15.288.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.376 baris / 1.352 nama unik /
// 895.948 byte, semuanya `reversed`; sesudah file ini
// 1.374 / 1.350 / 895.832, cases 15.288 -> 15.290.
// Rekonsiliasi: klaim DT_TEST menutup 16.889 baris
// (12.636 verified + 4.253 reversed menunggu lulus
// perangkat); sesudah file ini 16.891 (12.636 +
// 4.255). Core/Math 244/246.520 -> 243/246.476,
// Models 32/6.980 -> 31/6.908. Kantong wave92-125
// tuntas per simbol diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// traversal RwTexDictionaryForAllTextures/
// RpClumpForAllAtomics, yang tidak diklaim/dipakai),
// dan seluruh perilaku badannya teramati persis di
// sink GOT kedua DSO. MoveTexturesCB menukar urutan
// argumen -- sink RwTexDictionaryAddTexture(data,
// texture), hasil sink dibuang, kembali texture apa
// pun hasil sink, tanpa deref/guard. SetAtomicPipeCB
// dispatch bercabang yang urutan+short-circuit-nya
// teramati: IsCBPCPipelineAttached(atomic) benar ->
// AtomicSetup(atomic) saja; salah ->
// IsCCPCPipelineAttached(atomic), benar ->
// CustomCarPipeAtomicSetup(atomic); data tidak pernah
// dibaca, kembali atomic, hasil setup dibuang.
// Perilaku di seberang sink (isi dict, pipeline
// CustomBuilding/CarFX) tidak diklaim di sini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// FileLoaderOverlay.cpp dan ClumpModelInfo.cpp,
// kedua badan rev setara modulo penjadwalan dan
// asimetri gate di bawah):
// - MoveTexturesCB: x19=texture, x0=data, x1=texture,
//   bl PLT 0x22BEE0 RwTexDictionaryAddTexture
//   (JUMP_SLOT 0x847020
//   _Z25RwTexDictionaryAddTextureP15RwTexDictionary-
//   P9RwTexture; rev CALL26 tak-terdefinisi nama
//   sama/rev_), x0=x19, ret. Rev badan sama persis.
//   Catatan duplikat rev: FileLoader.cpp juga punya
//   static MoveTexturesCB badan identik (lokal _ZL
//   sama) di samping definisi global asm-label
//   FileLoaderOverlay.cpp; aturan globalize build
//   (lokal hanya bila tepat satu definisi) membuat
//   rev__ZL14... deterministik menunjuk salinan
//   global Overlay, badan kedua salinan identik jadi
//   tidak ada asimetri perilaku.
// - SetAtomicPipeCB: x19=atomic, bl PLT 0x22C0A0
//   IsCBPCPipelineAttached (JUMP_SLOT 0x847100),
//   cbz w0 -> jalur CarFX, AtomicSetup PLT 0x22EF50
//   (JUMP_SLOT 0x848858), lompat akhir;
//   IsCCPCPipelineAttached PLT 0x21E440 (JUMP_SLOT
//   0x8402D0), cbz w0 -> akhir,
//   CustomCarPipeAtomicSetup PLT 0x2223B0
//   (JUMP_SLOT 0x842288); x0=x19, ret. Rev CALL26
//   tak-terdefinisi ke empat nama sama/rev_.
//   ASIMETRI GATE dinyatakan: orig cbz w0 (kata
//   penuh, RwBool), rev tbz w0,#0 (deklarasi bool di
//   ClumpModelInfo.h) -- nilai kembali sink genap
//   bukan-nol (mis. 2) akan bercabang beda. Sink
//   aslinya TERAMATI hanya kembali 0/1 persis
//   (IsCBPC 0x38B5A8: orr w0,#1 / mov w0,wzr;
//   IsCCPC 0x38B238: cset w0,eq), jadi skrip memakai
//   preset 0/1 saja agar divergensi di luar domain
//   sink tidak mengaburkan klaim; nilai mentah genap
//   bukan-nol masuk unchecked, bukan diklaim sama.
//   Hasil AtomicSetup/CustomCarPipeAtomicSetup
//   dibuang kedua sisi (deklarasi rev void vs orig
//   penunjuk tidak teramati di badan klaim).
// Setup gagal eksplisit bila ekspor rev_ klaim atau
// slot GOT sink wajib hilang di salah satu DSO (nama
// polos + awalan rev_ di sisi rev). Orig _ZL lokal
// lewat base+alamat ledger (origFn fail-closed nama
// unik), rev rev__ZL... terglobalisasi build. Tidak
// ada global fabrikasi: kedua badan tanpa state
// global/static.
//
// Fabrikasi per sisi: texture[2]/dict[2]/atomic[2]
// 0x40, dataObj 0x20; seed pola sama kedua sisi,
// oracle log+state persis (hash ternormalisasi
// penunjuk, lane penunjuk tidak di-seed ke fixture)
// + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// perekam AddTexture/AtomicSetup/CustomCarPipe-
// AtomicSetup kembali penunjuk preset yang dibuang
// klaim; perekam Is* kembali preset 0/1 berurutan
// per skrip (antrean, habis = 0). Mode mutasi sekali:
// 11 AddTexture mengubah lane texture/dict sesudah
// mencatat (panggilan kedua melihatnya, kembali
// tetap texture); 12 AddTexture reentransi memanggil
// klaim sekali bersarang (texture/dict kedua);
// 21 AtomicSetup mengubah lane atomic sesudah
// mencatat; 22 IsCBPC reentransi memanggil klaim
// sekali bersarang sebelum kembali preset-nya.
// Perekam lain hanya mencatat + nilai preset.
//
// Yang ditolak gelombang ini: stub e843419 8 byte
// (TERAMATI fragmen displaced, mis. 0x26A2C4:
// ldrb w8,[x8,#7]; b ke tengah RQTexture::SetAniso
// -- bukan entry yang bisa dipanggil, x8 tak
// terdefinisi di titik masuk), GetGTA3ImgSize 12
// (CdStream sebagai klaim hindari; tail OS_FileSize
// atas gImgHandleArray[0] adrp), RemoveRefsForAtomic
// 16 (traversal murni: tail RpClumpForAllAtomics
// (clump,RemoveRefsCB,nullptr) tanpa cabang/state
// sendiri, callback-nya sudah terklaim wave23),
// SetCarPlateMatCB 240 (jujur potensial tapi mahal:
// helper direct-bl CreatePlateTexture 580 + global
// design/pPlateMaterial/plateback/WeatherRegion --
// kandidat berikut, bukan termurah), dan sisa daftar
// hindari wave39-125 utuh (CCheat, NVEvent/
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
// keluarga hindari, kantong wave92-125 tuntas per
// simbol diambil).
// Kandidat berikutnya: SetCarPlateMatCB 240 dinilai
// per sink/state (helper CreatePlateTexture jalan
// asli, sink raster/texture GOT, global adrp
// simpan-pulihkan; saudara SetCustomCarPlateCB 56/
// AfterUpgradeCB 52 traversal murni, SetCarPlateMat-
// AfterUpgradeCB 208 sekeluarga), atau audit kantong
// berikutnya dari sisa 1.374 ala wave92/111/114/
// 117-125; jangan paksa bila gate/orkestrasi murni.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: nilai kembali Is* genap bukan-nol
// (asimetri cbz/tbz di atas, di luar domain 0/1 sink
// asli); texture/dict/atomic sentinel tak-valid
// diskrip hanya sebagai penunjuk diteruskan (badan
// tidak mendereferensinya, perekam tidak membaca
// lane-nya); isi seberang sink tidak diklaim; slot
// GOT sink di DSO terkunci 12527bfd belum teruji
// (setup gagal eksplisit bila hilang); dynamic-init
// libdtrev dineuter infra, fabrikasi di-seed per
// skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w126_movetextures   MoveTexturesCB 0x55469C
//   w126_setatomicpipe  SetAtomicPipeCB 0x45BA04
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

namespace wave126 {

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
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}

struct Fixture {
    alignas(8) unsigned char texture[2][0x40];
    alignas(8) unsigned char dict[2][0x40];
    alignas(8) unsigned char atomic[2][0x40];
    alignas(8) unsigned char dataObj[0x20];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 2; ++i) {
        if (p == F.texture[i]) return "TEX" + num(i);
        if (p == F.dict[i]) return "DICT" + num(i);
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
    }
    if (p == F.dataObj) return "DATA";
    return "BADPTR";
}
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.texture[0];
    case 2: return F.dict[0];
    case 3: return F.atomic[0];
    case 4: return F.dataObj;
    default: return nullptr;
    }
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int addRetTag = 0;    // hasil sink AddTexture (dibuang)
    int setupRetTag = 0;  // hasil sink setup (dibuang)
    int cbpcSeq[4] = {0, 0, 0, 0};
    int ccpcSeq[4] = {0, 0, 0, 0};
};
Preset g_pre;
int g_addCount = 0;
int g_cbpcCount = 0;
int g_ccpcCount = 0;
int g_atomicSetupCount = 0;
int g_carSetupCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 2; ++i) {
        std::memset(F.texture[i], 0x10 + i, sizeof F.texture[i]);
        std::memset(F.dict[i], 0x30 + i, sizeof F.dict[i]);
        std::memset(F.atomic[i], 0x50 + i, sizeof F.atomic[i]);
        wr<uint32_t>(F.texture[i], 0x00, 0x7E570000u + (uint32_t)i);
        wr<uint32_t>(F.dict[i], 0x00, 0xD1C70000u + (uint32_t)i);
        wr<uint32_t>(F.atomic[i], 0x00, 0xA7000000u + (uint32_t)i);
    }
    std::memset(F.dataObj, 0x77, sizeof F.dataObj);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state add=" + num(g_addCount) +
        " cbpc=" + num(g_cbpcCount) +
        " ccpc=" + num(g_ccpcCount) +
        " atomicSetup=" + num(g_atomicSetupCount) +
        " carSetup=" + num(g_carSetupCount) +
        " hash=" + hashBytes(F.texture[0], sizeof F.texture) +
        "/" + hashBytes(F.dict[0], sizeof F.dict) + "/" +
        hashBytes(F.atomic[0], sizeof F.atomic) + "/" +
        hashBytes(F.dataObj, sizeof F.dataObj));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 AddTexture: lane TEX0/DICT0 diubah sesudah catat
// 12 AddTexture: reentransi klaim (TEX1,DICT1) bersarang
// 21 AtomicSetup: lane ATOMIC0 diubah sesudah catat
// 22 IsCBPC: reentransi klaim (ATOMIC1,DATA) bersarang
void* rec_AddTexture(void* dict, void* texture) {
    ++g_addCount;
    out("RwTexDictionaryAddTexture[sink](dict=" + tagPtr(dict) +
        ",texture=" + tagPtr(texture) + ")");
    if (!g_pre.mutated && g_pre.mutateMode == 11) {
        Fixture& F = g_fix[g_side];
        wr<uint32_t>(F.texture[0], 0x00, 0x0BADF00Du);
        wr<uint32_t>(F.dict[0], 0x00, 0xDEADBEEFu);
        g_pre.mutated = true;
        out("mutasi-addtexture(mode=11)");
    } else if (!g_pre.mutated && g_pre.mutateMode == 12) {
        g_pre.mutated = true;
        Fixture& F = g_fix[g_side];
        out("reentransi-move(mode=12)");
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.texture[1], F.dict[1]);
        out("reentransi-move-kembali=" + tagPtr(inner));
    }
    return ptrByTag(g_pre.addRetTag);
}
int rec_IsCBPC(void* atomic) {
    int idx = g_cbpcCount++;
    int v = idx < 4 ? g_pre.cbpcSeq[idx] : 0;
    out("IsCBPCPipelineAttached[sink](atomic=" + tagPtr(atomic) +
        ")->" + num(v));
    if (!g_pre.mutated && g_pre.mutateMode == 22) {
        g_pre.mutated = true;
        Fixture& F = g_fix[g_side];
        out("reentransi-pipe(mode=22)");
        void* inner = reinterpret_cast<void* (*)(void*, void*)>(
            g_claimFn[g_side])(F.atomic[1], F.dataObj);
        out("reentransi-pipe-kembali=" + tagPtr(inner));
    }
    return v;
}
int rec_IsCCPC(void* atomic) {
    int idx = g_ccpcCount++;
    int v = idx < 4 ? g_pre.ccpcSeq[idx] : 0;
    out("IsCCPCPipelineAttached[sink](atomic=" + tagPtr(atomic) +
        ")->" + num(v));
    return v;
}
void* rec_AtomicSetup(void* atomic) {
    ++g_atomicSetupCount;
    out("AtomicSetup[sink](atomic=" + tagPtr(atomic) + ")");
    if (!g_pre.mutated && g_pre.mutateMode == 21) {
        Fixture& F = g_fix[g_side];
        wr<uint32_t>(F.atomic[0], 0x00, 0x0BADF00Du);
        F.atomic[0][0x08] = 0xEE;
        g_pre.mutated = true;
        out("mutasi-atomicsetup(mode=21)");
    }
    return ptrByTag(g_pre.setupRetTag);
}
void* rec_CarSetup(void* atomic) {
    ++g_carSetupCount;
    out("CustomCarPipeAtomicSetup[sink](atomic=" +
        tagPtr(atomic) + ")");
    return ptrByTag(g_pre.setupRetTag);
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
    const char* mangled =
        which == 0 ? "_ZL14MoveTexturesCBP9RwTexturePv"
                   : "_ZL15SetAtomicPipeCBP8RpAtomicPv";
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
    if (which == 0) {
        patchBoth("_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture",
                  reinterpret_cast<void*>(&rec_AddTexture),
                  "w126 slot GOT RwTexDictionaryAddTexture");
    } else {
        patchBoth("_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_IsCBPC),
                  "w126 slot GOT IsCBPCPipelineAttached");
        patchBoth("_ZN23CCustomBuildingRenderer11AtomicSetupEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_AtomicSetup),
                  "w126 slot GOT AtomicSetup");
        patchBoth("_ZN14CCarFXRenderer22IsCCPCPipelineAttachedEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_IsCCPC),
                  "w126 slot GOT IsCCPCPipelineAttached");
        patchBoth("_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic",
                  reinterpret_cast<void*>(&rec_CarSetup),
                  "w126 slot GOT CustomCarPipeAtomicSetup");
    }
    c.check(ok, which == 0 ? "w126 GOT patch movetextures"
                           : "w126 GOT patch setatomicpipe");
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
        g_addCount = g_cbpcCount = g_ccpcCount = 0;
        g_atomicSetupCount = g_carSetupCount = 0;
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

void runMove(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* texture, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(texture, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    // Dasar: urutan sink tertukar (dict dulu), hasil
    // sink DICT dibuang, kembali TEX0.
    script(c,
           {"RwTexDictionaryAddTexture[sink](dict=DICT0,"
            "texture=TEX0)",
            "kembali=TEX0", "state add=1 cbpc=0"},
           {"BADPTR", "IsCBPC"},
           "w126 move dasar tukar argumen",
           [&](int side) {
               g_pre.addRetTag = 2;
               call(side, g_fix[side].texture[0],
                    g_fix[side].dict[0]);
           });
    // Hasil sink null/TEX/DATA bergantian dibuang;
    // pasangan kedua TEX1/DICT1.
    script(c,
           {"dict=DICT1,texture=TEX1", "kembali=TEX1",
            "dict=DICT0,texture=TEX0", "state add=3"},
           {"BADPTR"},
           "w126 move hasil sink dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.addRetTag = 0;
               call(side, F.texture[1], F.dict[1]);
               g_pre.addRetTag = 1;
               call(side, F.texture[0], F.dict[1]);
               g_pre.addRetTag = 4;
               call(side, F.texture[1], F.dict[0]);
           });
    // Null di kedua posisi: diteruskan apa adanya,
    // kembali texture (termasuk null), tanpa guard.
    script(c,
           {"dict=null,texture=null", "kembali=null",
            "dict=DICT0,texture=null",
            "dict=null,texture=TEX0", "kembali=TEX0",
            "state add=3"},
           {"BADPTR"},
           "w126 move null diteruskan",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, nullptr, nullptr);
               call(side, nullptr, F.dict[0]);
               call(side, F.texture[0], nullptr);
           });
    // Alias dict==texture dan data=DATA bukan dict:
    // penunjuk diteruskan persis, badan tak membedakan.
    script(c,
           {"dict=TEX0,texture=TEX0", "kembali=TEX0",
            "dict=DATA,texture=TEX1", "kembali=TEX1",
            "state add=2"},
           {"BADPTR"},
           "w126 move alias data bebas",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side, F.texture[0], F.texture[0]);
               call(side, F.texture[1], F.dataObj);
           });
    // Sentinel tak-valid sebagai dict: hanya
    // diteruskan, perekam tidak membaca lane-nya.
    script(c,
           {"dict=BADPTR,texture=TEX0", "kembali=TEX0",
            "state add=1"},
           {"DICT0"},
           "w126 move dict sentinel",
           [&](int side) {
               call(side, g_fix[side].texture[0],
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
           });
    // Mutasi perekam lane TEX0/DICT0: log pertama
    // sebelum mutasi, state panggilan kedua memuat
    // lane termutasi (hash berubah), kembali tetap.
    script(c,
           {"mutasi-addtexture(mode=11)", "panggil-kedua",
            "kembali=TEX0", "state add=2"},
           {"BADPTR"},
           "w126 move mutasi perekam",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.mutateMode = 11;
               call(side, F.texture[0], F.dict[0]);
               out("panggil-kedua");
               call(side, F.texture[0], F.dict[0]);
           });
    // Reentransi: sink memanggil klaim bersarang
    // TEX1/DICT1; kembali luar tetap TEX0.
    script(c,
           {"dict=DICT0,texture=TEX0",
            "reentransi-move(mode=12)",
            "dict=DICT1,texture=TEX1",
            "reentransi-move-kembali=TEX1",
            "kembali=TEX0", "state add=2"},
           {"BADPTR"},
           "w126 move reentransi sink",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side, g_fix[side].texture[0],
                    g_fix[side].dict[0]);
           });
}

void runPipe(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* atomic, void* data) {
        void* r = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(atomic, data);
        out("kembali=" + tagPtr(r));
        dumpState();
    };
    auto callStd = [&](int side) {
        call(side, g_fix[side].atomic[0], g_fix[side].dataObj);
    };
    // CBPC benar: AtomicSetup saja, CCPC tidak
    // ditanya (short-circuit), hasil setup dibuang.
    script(c,
           {"IsCBPCPipelineAttached[sink](atomic=ATOMIC0)->1",
            "AtomicSetup[sink](atomic=ATOMIC0)",
            "kembali=ATOMIC0",
            "state add=0 cbpc=1 ccpc=0 atomicSetup=1 "
            "carSetup=0"},
           {"BADPTR", "IsCCPC", "CustomCarPipe"},
           "w126 pipe cbpc setup saja",
           [&](int side) {
               g_pre.cbpcSeq[0] = 1;
               g_pre.ccpcSeq[0] = 1;
               g_pre.setupRetTag = 2;
               callStd(side);
           });
    // CBPC salah, CCPC benar: CustomCarPipe saja.
    script(c,
           {"IsCBPCPipelineAttached[sink](atomic=ATOMIC0)->0",
            "IsCCPCPipelineAttached[sink](atomic=ATOMIC0)->1",
            "CustomCarPipeAtomicSetup[sink](atomic=ATOMIC0)",
            "kembali=ATOMIC0",
            "cbpc=1 ccpc=1 atomicSetup=0 carSetup=1"},
           {"BADPTR", "AtomicSetup[sink]"},
           "w126 pipe ccpc setup saja",
           [&](int side) {
               g_pre.cbpcSeq[0] = 0;
               g_pre.ccpcSeq[0] = 1;
               g_pre.setupRetTag = 3;
               callStd(side);
           });
    // Keduanya salah: tidak ada setup, kembali atomic.
    script(c,
           {"IsCBPCPipelineAttached[sink](atomic=ATOMIC0)->0",
            "IsCCPCPipelineAttached[sink](atomic=ATOMIC0)->0",
            "kembali=ATOMIC0",
            "cbpc=1 ccpc=1 atomicSetup=0 carSetup=0"},
           {"BADPTR", "Setup[sink]"},
           "w126 pipe tanpa setup",
           [&](int side) { callStd(side); });
    // Atomic null + data null/BADPTR: diteruskan ke
    // sink apa adanya, data tidak pernah dibaca.
    script(c,
           {"IsCBPCPipelineAttached[sink](atomic=null)->1",
            "AtomicSetup[sink](atomic=null)", "kembali=null",
            "IsCBPCPipelineAttached[sink](atomic=ATOMIC1)->0",
            "IsCCPCPipelineAttached[sink](atomic=ATOMIC1)->0",
            "kembali=ATOMIC1",
            "cbpc=2 ccpc=1 atomicSetup=1 carSetup=0"},
           {"DATA"},
           "w126 pipe null data diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.cbpcSeq[0] = 1;
               g_pre.cbpcSeq[1] = 0;
               call(side, nullptr, nullptr);
               call(side, F.atomic[1],
                    reinterpret_cast<void*>(uintptr_t(0x1000)));
           });
    // Urutan preset antar panggilan: CBPC, lalu CCPC,
    // lalu tanpa setup; atomic kedua ikut teramati.
    script(c,
           {"atomicSetup=1 carSetup=0",
            "atomicSetup=1 carSetup=1",
            "cbpc=3 ccpc=2 atomicSetup=1 carSetup=1",
            "kembali=ATOMIC1"},
           {"BADPTR"},
           "w126 pipe urutan tiga panggilan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.cbpcSeq[0] = 1;
               g_pre.cbpcSeq[1] = 0;
               g_pre.cbpcSeq[2] = 0;
               g_pre.ccpcSeq[0] = 1;
               g_pre.ccpcSeq[1] = 0;
               callStd(side);
               call(side, F.atomic[1], F.dataObj);
               callStd(side);
           });
    // Mutasi AtomicSetup lane atomic: panggilan kedua
    // beralih CCPC, state memuat lane termutasi.
    script(c,
           {"mutasi-atomicsetup(mode=21)", "panggil-kedua",
            "CustomCarPipeAtomicSetup[sink](atomic=ATOMIC0)",
            "cbpc=2 ccpc=1 atomicSetup=1 carSetup=1"},
           {"BADPTR"},
           "w126 pipe mutasi setup",
           [&](int side) {
               g_pre.mutateMode = 21;
               g_pre.cbpcSeq[0] = 1;
               g_pre.cbpcSeq[1] = 0;
               g_pre.ccpcSeq[0] = 1;
               callStd(side);
               out("panggil-kedua");
               callStd(side);
           });
    // Reentransi IsCBPC: klaim bersarang ATOMIC1
    // mengambil jalur AtomicSetup, luar lanjut CCPC.
    script(c,
           {"IsCBPCPipelineAttached[sink](atomic=ATOMIC0)->0",
            "reentransi-pipe(mode=22)",
            "IsCBPCPipelineAttached[sink](atomic=ATOMIC1)->1",
            "AtomicSetup[sink](atomic=ATOMIC1)",
            "reentransi-pipe-kembali=ATOMIC1",
            "IsCCPCPipelineAttached[sink](atomic=ATOMIC0)->1",
            "CustomCarPipeAtomicSetup[sink](atomic=ATOMIC0)",
            "kembali=ATOMIC0",
            "cbpc=2 ccpc=1 atomicSetup=1 carSetup=1"},
           {"BADPTR"},
           "w126 pipe reentransi iscbpc",
           [&](int side) {
               g_pre.mutateMode = 22;
               g_pre.cbpcSeq[0] = 0;
               g_pre.cbpcSeq[1] = 1;
               g_pre.ccpcSeq[0] = 1;
               callStd(side);
           });
}

} // namespace wave126

// ------------------------------------------------------------- case
DT_TEST(wave126, w126_movetextures,
        "_ZL14MoveTexturesCBP9RwTexturePv") {
    using namespace wave126;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runMove(c, fn);
}
DT_TEST(wave126, w126_setatomicpipe,
        "_ZL15SetAtomicPipeCBP8RpAtomicPv") {
    using namespace wave126;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runPipe(c, fn);
}
