// Differential A/B wave 122: saudara TU terlewat label
// blanket CustomBuilding -- SetReflMap 76 byte 0x38C650
// + ResetEnvMap 48 byte 0x38BFC8 = 2 simbol,
// 124 byte, 2 badan, 2 case. HEAD 84400e3 (wave121),
// verified 12.636/18.265 (69,18%), cases 15.280.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.384 baris / 1.360 nama unik /
// 897.020 byte, semuanya `reversed`; sesudah file ini
// 1.382 / 1.358 / 896.896, cases 15.280 -> 15.282.
// Rekonsiliasi: klaim DT_TEST menutup 16.881 baris
// (12.636 verified + 4.245 reversed menunggu lulus
// perangkat); sesudah file ini 16.883 (12.636 +
// 4.247). Kedua simbol dari RenderWare
// (231/100.352 -> 229/100.228).
// Kantong wave92-121 tuntas per simbol diambil.
//
// Kenapa kantong ini terlewat: TU DWARF
// Pipes/MBR/CustomBuildingDNPipeline.cpp punya 35
// baris ledger, 31 sudah diklaim (kelas DN wave100 +
// plugin/fx-env verified/reversed), dan tepat 4 yang
// belum: fungsi bebas envmap SetEnvMapTexture 120,
// ResetEnvMap 48, SetNormalMatrix 228, SetReflMap 76.
// Wave67-71 menolak ResetEnvMap/SetReflMap di bawah
// blanket "CustomBuilding"; wave100 menggugurkan
// blanket itu per simbol untuk kelas DN tetapi
// meninggalkan keempat fungsi bebas ini. Pasangan
// termurah yang berbagi state doPop diambil di sini;
// SetEnvMapTexture+SetNormalMatrix (helper direct-bl
// rantai engine/frame/matrix) ditunda sebagai
// kandidat berikut, bukan dipaksa. Kedua badan jujur,
// bukan gate/orkestrasi murni: SetReflMap bercabang
// atas CMirrors::reflBuffer null, mengikuti rantai
// deref reflBuffer+RasterExtOffset+0x20 -> [ptr]
// tanpa cek null perantara, meneruskan shininess
// bit-persis ke sink, dan selalu menulis doPop=1
// (juga jalur null, sesudah sink); ResetEnvMap
// membaca doPop SESUDAH sink emu_ResetEnvMap dengan
// gate bit0 mentah (tbz: byte 0x02/0xFE/0x80 masuk
// jalur pop, 0x01/0x03/0xFF tidak) lalu
// emu_glPopMatrix + tail emu_glMatrixMode(0x1700),
// tanpa menulis doPop. CMirrors/CustomBuilding/Emu
// sebagai KLAIM tetap daftar hindari; di sini
// reflBuffer/RasterExtOffset hanya global fabrikasi
// lewat GOT dan emu_* hanya sink perekam GOT kedua
// DSO. Tidak ada helper direct-bl di kedua badan.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// CustomBuildingDNPipeline.cpp, badan rev instruksi-
// identik modulo frame SetReflMap yang selalu
// dipasang rev):
// - SetReflMap: reflBuffer lewat GOT (asli GLOB_DAT
//   0x850A28 -> 0xCFE650; rev ADR_GOT_PAGE
//   _ZN8CMirrors10reflBufferE tak-terdefinisi di TU
//   ini), cbz null -> langsung strb doPop=1.
//   Non-null: RasterExtOffset lewat GOT (asli
//   GLOB_DAT 0x84E330 -> 0x890108; rev ADR_GOT_PAGE
//   RasterExtOffset), ldrsw sign-extend int32,
//   [reflBuffer+offset+0x20] dimuat, [[ptr]] jadi
//   argumen x0 emu_SetEnvMap (asli PLT 0x229D80,
//   JUMP_SLOT 0x845F70; rev CALL26 tak-terdefinisi),
//   s0 shininess diteruskan tak disentuh, w1=1.
//   Ekor kedua jalur: strb 1 ke doPop adrp langsung
//   0x8EABEC, tanpa slot GOT.
// - ResetEnvMap: emu_ResetEnvMap PLT 0x2280B0
//   (JUMP_SLOT 0x845108) lebih dulu, lalu ldrb doPop
//   0x8EABEC + tbz bit0; bit0=1 -> ret; bit0=0 ->
//   emu_glPopMatrix PLT 0x22EA00 (JUMP_SLOT
//   0x8485B0), w0=0x1700, tail b emu_glMatrixMode
//   PLT 0x22C000 (JUMP_SLOT 0x8470B0). doPop tidak
//   ditulis badan ini.
// - doPop rev: bool anonim-namespace .bss+0x14 di TU
//   rev (simbol lokal _ZN12_GLOBAL__N_15doPopE,
//   adrp langsung tanpa GOT, tbz bit0 sama persis);
//   di libdtrev ia ter-prefix rev_ dan ter-globalize
//   bila unik (build_apk.sh), jadi sisi rev diakses
//   revNamedFn rev__ZN12_GLOBAL__N_15doPopE dan sisi
//   asli in-place base+0x8EABEC -- asimetri alamat
//   dinyatakan eksplisit, keduanya disimpan/dipulihkan
//   utuh per case. Setup gagal eksplisit bila ekspor
//   rev_ fungsi/doPop atau slot GOT sink/global wajib
//   hilang di salah satu DSO (nama polos + awalan
//   rev_ di sisi rev).
// Perilaku di seberang sink (isi emu_* asli) bukan
// badan kedua fungsi ini dan tidak diklaim.
//
// Fabrikasi per sisi: buffer refl 0x120 (reflBuffer
// menunjuk +0x40, slot rantai di +0x00/+0x40/+0x60/
// +0xA0 untuk offset -0x60/-0x20/0/+0x40), objek ext
// 0x40, envA/envB penanda argumen sink; seed pola
// sama kedua sisi, oracle log+state persis (hash
// ternormalisasi pointer slot/ext) + model-check
// hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// skrip mutasi di bawah -- emu_SetEnvMap menulis
// doPop=0xFE (badan menimpanya 1 sesudah sink),
// men-null-kan reflBuffer + mengubah RasterExtOffset
// (tidak dibaca ulang; panggilan kedua jalur null),
// menukar ext[0] ke envB (argumen sink sudah dimuat
// envA); emu_ResetEnvMap menulis doPop 0->1
// (menekan pop) dan 1->0 (memicu pop, bukti baca
// sesudah sink); emu_glPopMatrix/emu_glMatrixMode
// menulis doPop (mode tetap dipanggil, nilai akhir
// mutasi bertahan). Perekam lain hanya mencatat
// argumen + doPop yang terlihat saat dipanggil.
//
// Yang ditolak gelombang ini: CSkidmarks::Shutdown
// 40 (satu sink tanpa cabang, ditolak wave63),
// SurfaceInfos_c::Init 64 (memset + 3 helper loader
// direct-bl, orkestrasi nested Init), Fx_c::Init 100
// (nested Fx Init), GetModelFromName 20 (store +
// tail-call helper Models), CCollisionPlugin::
// SetModelInfo 12 (store global saja, CCollision
// sisa), CCustomBuildingRenderer::Initialise 36/
// Shutdown 20 (gate CustomBuilding), SetEnvMapTexture
// 120 + SetNormalMatrix 228 (pasangan helper
// direct-bl rantai engine/frame/matrix, kandidat
// berikut), dan sisa daftar hindari wave39-121 utuh
// (CCheat, NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont render-print, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai klaim,
// callback traversal Clump/Ped/Models, CustomBuilding
// renderer gate, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera D1/D2,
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
// ES2BindActiveTextures, customCarPipelineSetup-
// AtomicCB, IdleThread/Render_BeforeClouds,
// RxHeapGetGlobalHeap, RwRasterSetKeepCPU,
// ResetBlend/InvalidateRState, PerformanceWarning,
// Breakable*, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render mahal,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-121 tuntas per simbol
// diambil).
// Kandidat berikutnya: SetEnvMapTexture 120 +
// SetNormalMatrix 228 (helper direct-bl jalan asli
// tidak diklaim, fabrikasi rantai engine/frame/
// matrix ala wave100), lalu audit kantong berikutnya
// dari sisa 1.382 ala wave92/111/114/117-121; jangan
// paksa bila gate/orkestrasi murni. Simbol besar
// berikut tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::Process
// 7420, CCam::Process_FollowPed_SA 7152,
// CEscalator::Update 1988.
//
// Unchecked: ptr perantara null pada rantai SetReflMap
// (deref [[ptr]] tanpa guard kedua sisi, tidak
// diskrip); RasterExtOffset sangat besar/negatif
// membaca jauh melewati guard fabrikasi tidak diuji;
// byte tetangga doPop asli/rev tidak di-oracle (hanya
// byte doPop disimpan/dipulihkan); keunikan ekspor
// rev__ZN12_GLOBAL__N_15doPopE di libdtrev hasil build
// penuh + slot GOT di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang);
// dynamic-init libdtrev dineuter infra, storage rev
// di-seed fabrikasi per skrip jadi tidak bergantung
// padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w122_envmap_setrefl  SetReflMap 0x38C650
//   w122_envmap_reset    ResetEnvMap 0x38BFC8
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

namespace wave122 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex8(uint32_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFF);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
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
float floatFromBits(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}

struct Fixture {
    alignas(8) unsigned char refl[0x120];
    alignas(8) unsigned char ext[0x40];
    alignas(8) unsigned char envA[0x20];
    alignas(8) unsigned char envB[0x20];
    alignas(8) void* reflBufferVal;
    alignas(8) int32_t rasterExtOffset;
    int32_t pad;
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
// doPop per sisi: asli in-place base+0x8EABEC, rev
// ekspor revNamedFn; keduanya adrp langsung tanpa GOT.
unsigned char* g_doPop[2] = {nullptr, nullptr};
unsigned char g_savedDoPop[2] = {0, 0};
bool g_doPopSaved = false;

unsigned char* reflPtr(int side) { return g_fix[side].refl + 0x40; }
std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == reflPtr(g_side)) return "REFL";
    if (p == F.refl) return "REFLBASE";
    if (p == F.ext) return "EXT";
    if (p == F.envA) return "ENVA";
    if (p == F.envB) return "ENVB";
    return "BADPTR";
}
std::string tagQword(uint64_t v) {
    if (v == 0) return "null";
    if (v == 0xA5A5A5A5A5A5A5A5ull) return "pat";
    return tagPtr(reinterpret_cast<const void*>(v));
}

struct Preset {
    int mutateMode = 0;
    uint8_t mutateByte = 0;
    bool mutated = false;
};
Preset g_pre;
int g_setCount = 0;
int g_resetCount = 0;
int g_popCount = 0;
int g_modeCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.refl, 0xA5, sizeof F.refl);
    std::memset(F.ext, 0x5A, sizeof F.ext);
    std::memset(F.envA, 0x11, sizeof F.envA);
    std::memset(F.envB, 0x22, sizeof F.envB);
    F.reflBufferVal = nullptr;
    F.rasterExtOffset = 0x40;
    F.pad = 0x12345678;
    wr<void*>(F.ext, 0, nullptr);
    *g_doPop[side] = 0;
}
// Pasang rantai reflBuffer+offset+0x20 -> ext -> env.
void armRefl(int side, int32_t offset, void* env) {
    Fixture& F = g_fix[side];
    F.reflBufferVal = reflPtr(side);
    F.rasterExtOffset = offset;
    wr<void*>(F.refl, (size_t)(0x40 + offset + 0x20), F.ext);
    wr<void*>(F.ext, 0, env);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    static const int kSlots[4] = {0x00, 0x40, 0x60, 0xA0};
    std::string slots;
    unsigned char norm[sizeof F.refl];
    std::memcpy(norm, F.refl, sizeof norm);
    for (int i = 0; i < 4; ++i) {
        if (i) slots += ",";
        uint64_t v = rd<uint64_t>(F.refl, kSlots[i]);
        slots += hex8((uint32_t)kSlots[i]) + ":" + tagQword(v);
        wr<uint64_t>(norm, kSlots[i],
                     v == 0xA5A5A5A5A5A5A5A5ull ? v : 0xE77ull);
    }
    unsigned char extNorm[sizeof F.ext];
    std::memcpy(extNorm, F.ext, sizeof extNorm);
    wr<uint64_t>(extNorm, 0, 0xE77ull);
    out("state doPop=" + hex8(*g_doPop[g_side]) +
        " refl=" + tagPtr(F.reflBufferVal) +
        " offset=" + num(F.rasterExtOffset) +
        " set=" + num(g_setCount) +
        " reset=" + num(g_resetCount) +
        " pop=" + num(g_popCount) +
        " mode=" + num(g_modeCount) + " slots=[" + slots +
        "] ext0=" + tagPtr(rd<void*>(F.ext, 0)) +
        " hash=" + hashBytes(norm, sizeof norm) + "/" +
        hashBytes(extNorm, sizeof extNorm) + "/" +
        hashBytes(F.envA, sizeof F.envA) + "/" +
        hashBytes(F.envB, sizeof F.envB));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
//  1 emu_SetEnvMap menulis doPop=mutateByte
//  2 emu_SetEnvMap men-null-kan reflBuffer, offset=0x7F
//  3 emu_SetEnvMap menukar ext[0] ke envB
// 11 emu_ResetEnvMap menulis doPop=mutateByte
// 12 emu_glPopMatrix menulis doPop=mutateByte
// 13 emu_glMatrixMode menulis doPop=mutateByte
void rec_SetEnvMap(void* arg, float shininess, int32_t refl) {
    ++g_setCount;
    uint32_t bits;
    std::memcpy(&bits, &shininess, sizeof bits);
    out("emu_SetEnvMap[sink](" + tagPtr(arg) +
        ",shin=" + hex32(bits) + ",refl=" + num(refl) +
        ",doPop=" + hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated) return;
    Fixture& F = g_fix[g_side];
    switch (g_pre.mutateMode) {
    case 1:
        *g_doPop[g_side] = g_pre.mutateByte;
        break;
    case 2:
        F.reflBufferVal = nullptr;
        F.rasterExtOffset = 0x7F;
        break;
    case 3:
        wr<void*>(F.ext, 0, F.envB);
        break;
    default:
        return;
    }
    g_pre.mutated = true;
    out("mutasi-setenvmap(mode=" + num(g_pre.mutateMode) + ")");
}
void rec_ResetEnvMap() {
    ++g_resetCount;
    out("emu_ResetEnvMap[sink](doPop=" +
        hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 11) return;
    *g_doPop[g_side] = g_pre.mutateByte;
    g_pre.mutated = true;
    out("mutasi-resetenmap(mode=11)");
}
void rec_glPopMatrix() {
    ++g_popCount;
    out("emu_glPopMatrix[sink](doPop=" +
        hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 12) return;
    *g_doPop[g_side] = g_pre.mutateByte;
    g_pre.mutated = true;
    out("mutasi-glpopmatrix(mode=12)");
}
void rec_glMatrixMode(uint32_t mode) {
    ++g_modeCount;
    out("emu_glMatrixMode[sink](mode=" + hex32(mode) +
        ",doPop=" + hex8(*g_doPop[g_side]) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 13) return;
    *g_doPop[g_side] = g_pre.mutateByte;
    g_pre.mutated = true;
    out("mutasi-glmatrixmode(mode=13)");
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
        if (g_doPopSaved) {
            for (int side = 0; side < 2; ++side)
                if (g_doPop[side]) *g_doPop[side] = g_savedDoPop[side];
            g_doPopSaved = false;
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    const char* mangled =
        which == 0 ? "_Z10SetReflMapf" : "_Z11ResetEnvMapv";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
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
        // Sink perekam + global fabrikasi per sisi.
        patchBoth("_Z13emu_SetEnvMapPvfi",
                  reinterpret_cast<void*>(&rec_SetEnvMap),
                  "w122 slot GOT emu_SetEnvMap");
        for (int side = 0; side < 2; ++side) {
            bool found = false;
            if (side)
                patchName(side, "rev__ZN8CMirrors10reflBufferE",
                          (void*)&g_fix[side].reflBufferVal, found);
            patchName(side, "_ZN8CMirrors10reflBufferE",
                      (void*)&g_fix[side].reflBufferVal, found);
            c.check(found, "w122 slot GOT reflBuffer");
            if (!found) ok = false;
            found = false;
            if (side)
                patchName(side, "rev_RasterExtOffset",
                          (void*)&g_fix[side].rasterExtOffset, found);
            patchName(side, "RasterExtOffset",
                      (void*)&g_fix[side].rasterExtOffset, found);
            c.check(found, "w122 slot GOT RasterExtOffset");
            if (!found) ok = false;
        }
    } else {
        patchBoth("_Z15emu_ResetEnvMapv",
                  reinterpret_cast<void*>(&rec_ResetEnvMap),
                  "w122 slot GOT emu_ResetEnvMap");
        patchBoth("_Z15emu_glPopMatrixv",
                  reinterpret_cast<void*>(&rec_glPopMatrix),
                  "w122 slot GOT emu_glPopMatrix");
        patchBoth("_Z16emu_glMatrixModej",
                  reinterpret_cast<void*>(&rec_glMatrixMode),
                  "w122 slot GOT emu_glMatrixMode");
    }
    // doPop adrp langsung: asli in-place, rev ekspor.
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(fn[0], &info) && info.dli_fbase)
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    g_doPop[0] = base ? reinterpret_cast<unsigned char*>(base + 0x8EABEC)
                      : nullptr;
    g_doPop[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN12_GLOBAL__N_15doPopE"));
    c.check(g_doPop[0] != nullptr, "w122 doPop asli base+0x8EABEC");
    c.check(g_doPop[1] != nullptr,
            "w122 doPop rev rev__ZN12_GLOBAL__N_15doPopE");
    if (!g_doPop[0] || !g_doPop[1]) ok = false;
    if (ok) {
        g_savedDoPop[0] = *g_doPop[0];
        g_savedDoPop[1] = *g_doPop[1];
        g_doPopSaved = true;
    }
    c.check(ok, which == 0 ? "w122 GOT patch envmap-setrefl"
                           : "w122 GOT patch envmap-reset");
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
        g_setCount = g_resetCount = g_popCount = g_modeCount = 0;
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

void runSetRefl(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, uint32_t shinBits) {
        reinterpret_cast<void (*)(float)>(fn[side])(
            floatFromBits(shinBits));
        dumpState();
    };
    // reflBuffer null: nol sink, doPop tetap ditulis 1
    // (preset 0xFE), panggilan kedua sama.
    script(c,
           {"state doPop=01 refl=null offset=64 set=0",
            "panggil-kedua"},
           {"emu_SetEnvMap", "BADPTR"},
           "w122 setrefl null nol sink dopop satu",
           [&](int side) {
               *g_doPop[side] = 0xFE;
               call(side, 0x3FC00000u); // 1.5f
               out("panggil-kedua");
               call(side, 0x3FC00000u);
           });
    // Dasar offset +0x40: rantai ke envA, shininess
    // 1.5 bit-persis, refl=1, doPop 0 -> 1.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=3fc00000,refl=1,"
            "doPop=00)",
            "state doPop=01 refl=REFL offset=64 set=1",
            "a0:EXT", "ext0=ENVA"},
           {"BADPTR", "ENVB"},
           "w122 setrefl dasar offset positif",
           [&](int side) {
               armRefl(side, 0x40, g_fix[side].envA);
               call(side, 0x3FC00000u);
           });
    // Offset 0 envB shininess -0.0, lalu offset -0x20
    // env null shininess NaN: bit diteruskan persis,
    // argumen sink null tanpa cek.
    script(c,
           {"emu_SetEnvMap[sink](ENVB,shin=80000000,refl=1",
            "emu_SetEnvMap[sink](null,shin=7fc00001,refl=1",
            "set=2", "60:EXT", "40:EXT", "ext0=null"},
           {"BADPTR", "ENVA"},
           "w122 setrefl offset nol negatif nan",
           [&](int side) {
               armRefl(side, 0, g_fix[side].envB);
               call(side, 0x80000000u); // -0.0f
               armRefl(side, -0x20, nullptr);
               call(side, 0x7FC00001u); // NaN
           });
    // Offset -0x60: slot rantai di pangkal buffer,
    // shininess Inf, doPop preset 0xFF ditimpa 1.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=7f800000,refl=1,"
            "doPop=ff)",
            "state doPop=01", "offset=-96", "00:EXT"},
           {"BADPTR"},
           "w122 setrefl offset negatif jauh inf",
           [&](int side) {
               *g_doPop[side] = 0xFF;
               armRefl(side, -0x60, g_fix[side].envA);
               call(side, 0x7F800000u); // +Inf
           });
    // Shininess denormal bit terkecil diteruskan persis.
    script(c,
           {"emu_SetEnvMap[sink](ENVA,shin=00000001,refl=1",
            "state doPop=01"},
           {"BADPTR"},
           "w122 setrefl shininess denormal",
           [&](int side) {
               armRefl(side, 0x40, g_fix[side].envA);
               call(side, 0x00000001u);
           });
    // Mutasi sink doPop=0xFE: badan menulis 1 sesudah
    // sink, nilai mutasi tidak bertahan.
    script(c,
           {"mutasi-setenvmap(mode=1)", "state doPop=01",
            "set=1"},
           {"BADPTR", "doPop=fe refl"},
           "w122 setrefl mutasi dopop ditimpa",
           [&](int side) {
               g_pre.mutateMode = 1;
               g_pre.mutateByte = 0xFE;
               armRefl(side, 0x40, g_fix[side].envA);
               call(side, 0x3FC00000u);
           });
    // Mutasi sink reflBuffer null + offset 0x7F: tidak
    // dibaca ulang dalam panggilan ini; panggilan
    // kedua jalur null nol sink.
    script(c,
           {"mutasi-setenvmap(mode=2)",
            "state doPop=01 refl=null offset=127 set=1",
            "panggil-kedua", "set=1 reset=0"},
           {"BADPTR"},
           "w122 setrefl mutasi refl null panggilan kedua",
           [&](int side) {
               g_pre.mutateMode = 2;
               armRefl(side, 0x40, g_fix[side].envA);
               call(side, 0x3FC00000u);
               out("panggil-kedua");
               call(side, 0x3FC00000u);
           });
    // Mutasi sink ext[0]=envB: argumen sink sudah
    // dimuat envA sebelum sink.
    script(c,
           {"emu_SetEnvMap[sink](ENVA", "mutasi-setenvmap(mode=3)",
            "ext0=ENVB", "set=1"},
           {"BADPTR", "emu_SetEnvMap[sink](ENVB"},
           "w122 setrefl mutasi ext argumen lama",
           [&](int side) {
               g_pre.mutateMode = 3;
               armRefl(side, 0x40, g_fix[side].envA);
               call(side, 0x3FC00000u);
           });
}

void runReset(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        dumpState();
    };
    // doPop 0: reset + pop + mode 0x1700, doPop utuh,
    // panggilan kedua sama.
    script(c,
           {"emu_ResetEnvMap[sink](doPop=00)",
            "emu_glPopMatrix[sink](doPop=00)",
            "emu_glMatrixMode[sink](mode=00001700,doPop=00)",
            "state doPop=00", "reset=2 pop=2 mode=2"},
           {"BADPTR", "emu_SetEnvMap"},
           "w122 reset dopop nol pop mode",
           [&](int side) {
               call(side);
               out("panggil-kedua");
               call(side);
           });
    // Byte bit0=1 (01/03/FF): reset saja, tanpa pop,
    // doPop tidak ditulis badan.
    script(c,
           {"emu_ResetEnvMap[sink](doPop=01)",
            "emu_ResetEnvMap[sink](doPop=03)",
            "emu_ResetEnvMap[sink](doPop=ff)",
            "state doPop=ff", "reset=3 pop=0 mode=0"},
           {"BADPTR", "emu_glPopMatrix", "emu_glMatrixMode"},
           "w122 reset bit0 satu tanpa pop",
           [&](int side) {
               for (uint8_t b : {(uint8_t)0x01, (uint8_t)0x03,
                                 (uint8_t)0xFF}) {
                   *g_doPop[side] = b;
                   call(side);
               }
           });
    // Byte bit0=0 bukan nol (02/FE/80): gate tbz bit0
    // mentah, jalur pop tetap masuk.
    script(c,
           {"emu_glPopMatrix[sink](doPop=02)",
            "emu_glPopMatrix[sink](doPop=fe)",
            "emu_glPopMatrix[sink](doPop=80)",
            "state doPop=80", "reset=3 pop=3 mode=3"},
           {"BADPTR"},
           "w122 reset bit0 nol byte nonzero pop",
           [&](int side) {
               for (uint8_t b : {(uint8_t)0x02, (uint8_t)0xFE,
                                 (uint8_t)0x80}) {
                   *g_doPop[side] = b;
                   call(side);
               }
           });
    // Mutasi emu_ResetEnvMap doPop 0->1: baca sesudah
    // sink, pop ditekan.
    script(c,
           {"mutasi-resetenmap(mode=11)", "state doPop=01",
            "reset=1 pop=0 mode=0"},
           {"BADPTR", "emu_glPopMatrix"},
           "w122 reset mutasi dopop tekan pop",
           [&](int side) {
               g_pre.mutateMode = 11;
               g_pre.mutateByte = 0x01;
               call(side);
           });
    // Mutasi emu_ResetEnvMap doPop 1->0: pop terpicu
    // walau preset bit0=1.
    script(c,
           {"emu_ResetEnvMap[sink](doPop=01)",
            "mutasi-resetenmap(mode=11)",
            "emu_glPopMatrix[sink](doPop=00)",
            "state doPop=00", "reset=1 pop=1 mode=1"},
           {"BADPTR"},
           "w122 reset mutasi dopop picu pop",
           [&](int side) {
               g_pre.mutateMode = 11;
               g_pre.mutateByte = 0x00;
               *g_doPop[side] = 0x01;
               call(side);
           });
    // Mutasi emu_glPopMatrix doPop=0xFF: mode tetap
    // dipanggil (tail), nilai akhir mutasi bertahan.
    script(c,
           {"mutasi-glpopmatrix(mode=12)",
            "emu_glMatrixMode[sink](mode=00001700,doPop=ff)",
            "state doPop=ff", "reset=1 pop=1 mode=1"},
           {"BADPTR"},
           "w122 reset mutasi pop mode lanjut",
           [&](int side) {
               g_pre.mutateMode = 12;
               g_pre.mutateByte = 0xFF;
               call(side);
           });
    // Mutasi emu_glMatrixMode doPop=0x02: nilai akhir
    // mutasi, badan tidak menulis doPop sesudahnya.
    script(c,
           {"mutasi-glmatrixmode(mode=13)", "state doPop=02",
            "reset=1 pop=1 mode=1"},
           {"BADPTR"},
           "w122 reset mutasi mode dopop akhir",
           [&](int side) {
               g_pre.mutateMode = 13;
               g_pre.mutateByte = 0x02;
               call(side);
           });
}

} // namespace wave122

// ------------------------------------------------------------- case
DT_TEST(wave122, w122_envmap_setrefl, "_Z10SetReflMapf") {
    using namespace wave122;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runSetRefl(c, fn);
}
DT_TEST(wave122, w122_envmap_reset, "_Z11ResetEnvMapv") {
    using namespace wave122;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runReset(c, fn);
}
