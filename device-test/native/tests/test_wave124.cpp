// Differential A/B wave 124: dua saudara TU terlewat
// label blanket -- _rwOpenGLApplyRwMatrix 132 byte
// 0x242DB4 (bautilgl.cpp, selama ini hanya sink
// perekam wave123 dkk, 5/6 baris TU sudah terklaim) +
// CEntitySeekPosCalculatorDriving::
// ComputeEntitySeekPos 36 byte 0x6627AC (saudara
// XYOffset/RadiusAngleOffset/VehicleId/EntitySurface/
// FixedPos/Standard yang diklaim wave11, varian
// Driving terlewat) = 2 simbol, 168 byte, 2 badan,
// 2 case. HEAD a280ea5 (wave123), verified
// 12.636/18.265 (69,18%), cases 15.284.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.380 baris / 1.356 nama unik /
// 896.548 byte, semuanya `reversed`; sesudah file ini
// 1.378 / 1.354 / 896.380, cases 15.284 -> 15.286.
// Rekonsiliasi: klaim DT_TEST menutup 16.885 baris
// (12.636 verified + 4.249 reversed menunggu lulus
// perangkat); sesudah file ini 16.887 (12.636 +
// 4.251). RenderWare 227/99.880 -> 226/99.748,
// Entity/Physics 36/16.216 -> 35/16.180. Kantong
// wave92-123 tuntas per simbol diambil.
//
// Kenapa jujur, bukan gate/orkestrasi murni:
// _rwOpenGLApplyRwMatrix membangun matrix stack 16
// lane persis dari RwMatrixTag: right/up/at/pos
// disalin bit-persis, lane flags/pad [3]/[7]/[11]
// DIBUANG dan dipaksa 0, lane [15] dipaksa 1.0f
// apa pun isi input, lalu satu sink
// emu_glMultMatrixf(stack). ComputeEntitySeekPos
// memilih penunjuk posisi hidup entity tanpa salinan:
// m_pMat != null -> &m_pMat->tx (+0x30), null ->
// &m_transform.m_translate (entity+0x08), `this`
// (termasuk m_vOffset +0x08) dan ped tidak pernah
// dibaca/didereferensi, lalu tail-call sink
// CPedGeometryAnalyser::ComputeClearTarget(ped,
// target, out) -- aliasing out==target diteruskan
// apa adanya. Kedua sink hanya perekam GOT kedua
// DSO; perilaku di seberang sink (emu_* keluarga
// hindari, ComputeClearTarget sudah terklaim
// wave13) tidak diklaim di sini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// BaUtilGl.cpp dan EntitySeekPosCalculatorDriving.cpp,
// kedua badan rev setara instruksi modulo
// penjadwalan/ldr d-s vs ldr w):
// - ApplyRwMatrix: ldr w [x0+0x00..0x38] lane
//   0,1,2,4,5,6,8,9,10,12,13,14 ke stack sp, stp
//   wzr lane 3/7/11, lane 15 = 0x3F800000; lane
//   input 3/7/11/15 tidak pernah dimuat. bl PLT
//   0x221920 emu_glMultMatrixf (JUMP_SLOT 0x841D40
//   _Z17emu_glMultMatrixfPKf; rev CALL26
//   tak-terdefinisi ke nama sama/rev_).
// - Driving: ldr x8 [x2+0x18] (m_pMat), add x9
//   x2+0x08, add x10 x8+0x30, cmp x8 #0, csel x8
//   x9/x10 eq, x0=ped x1=target x2=out, b PLT
//   0x22DD20 ComputeClearTarget (JUMP_SLOT 0x847F40
//   _ZN20CPedGeometryAnalyser18ComputeClearTarget-
//   ERK4CPedRK7CEntityR7CVector; rev JUMP26
//   tak-terdefinisi ke nama sama/rev_). x0 `this`
//   ditimpa ped sebelum dibaca.
// Setup gagal eksplisit bila ekspor rev_ fungsi atau
// slot GOT sink wajib hilang di salah satu DSO (nama
// polos + awalan rev_ di sisi rev). Tidak ada global
// fabrikasi: kedua badan tanpa state global/static.
//
// Fabrikasi per sisi: matrix 0x50 (16 lane + guard),
// thisObj/ped/out 0x20, entity 0x40 (translate +0x08,
// m_pMat +0x18), matObj 0x50 (tx +0x30 + guard);
// seed pola sama kedua sisi, oracle log+state persis
// (lane bit-persis, hash ternormalisasi penunjuk) +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// perekam ComputeClearTarget SELALU menulis pola tetap
// ke out sesudah mencatat (kecuali out null: hanya
// mencatat, tidak menulis -- perilaku seberang sink
// tidak diklaim); target BADPTR lane-nya tidak dibaca
// perekam. Skrip mutasi: emu_glMultMatrixf mengubah
// lane 0/3/15 matrix input sesudah mencatat (badan
// tidak membaca ulang; panggilan kedua melihat lane 0
// termutasi, lane 3/15 tetap dipaksa); ComputeClear-
// Target menukar m_pMat nonnull->null + mengubah lane
// translate/tx sesudah mencatat (argumen target sudah
// terpilih MATTX; panggilan kedua memilih TRANSLATE
// lane baru). Perekam lain hanya mencatat.
//
// Yang ditolak gelombang ini: emu_Shutdown 24 (tiga
// sink orkestrasi murni), RQ_CheckError 32 +
// OS_DebugBreak 36 (gate trap), CGrassRenderer::
// AddTriPlant 364 + setMatColourAndTextureCB 68
// (flush direct-bl DrawTriPlants 1000 di jalur
// index>=32, mahal -- kandidat berikut dinilai per
// sink), CCustomCarEnvMapPipeline::
// pluginSpecMatStreamReadCB 312 (TextureDatabase-
// Runtime keluarga hindari di seberang sink) +
// CreateCustomOpenGLObjPipe 188 (orkestrasi pipe),
// CEntity::RemoveEscalatorsForEntity 300 (Entity
// sebagai klaim hindari + dtor virtual),
// _rwRenderPipelineOpen 52/Close 36 (gate p2),
// CSkidmarks::Shutdown 40, SurfaceInfos_c::Init 64,
// Fx_c::Init 100, GetModelFromName 20,
// CCollisionPlugin::SetModelInfo 12,
// CCustomBuildingRenderer::Initialise 36/Shutdown 20,
// dan sisa daftar hindari wave39-123 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler, RwIm2D/
// CFont render-print, jpeg controller/wrapper,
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
// hindari, kantong wave92-123 tuntas per simbol
// diambil).
// Kandidat berikutnya: AddTriPlant/setMatColourAnd-
// TextureCB dinilai per sink (flush direct-bl), atau
// audit kantong berikutnya dari sisa 1.378 ala
// wave92/111/114/117-123; jangan paksa bila
// gate/orkestrasi murni. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::GenerateOneRandomCar
// 7656, CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: matrix null (deref tanpa guard kedua
// sisi, tidak diskrip); entity null (ldr [entity+
// 0x18] tanpa guard, tidak diskrip); m_pMat sentinel
// tak-valid diskrip hanya sebagai aritmetika alamat
// (perekam tidak membaca lane target BADPTR, badan
// memang tidak mendereferensinya); out null/ped
// null/this null diskrip karena badan tidak
// mendereferensinya (tulis out null adalah perilaku
// seberang sink, tidak diklaim); slot GOT sink di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang); dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip jadi
// tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w124_applyrwmatrix  _rwOpenGLApplyRwMatrix
//                       0x242DB4
//   w124_seekdriving    CEntitySeekPosCalculator-
//                       Driving::ComputeEntitySeekPos
//                       0x6627AC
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

namespace wave124 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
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
std::string lanes(const void* p, int n) {
    std::string s = "[";
    for (int i = 0; i < n; ++i) {
        if (i) s += ",";
        s += hex32(rd<uint32_t>(p, (size_t)i * 4));
    }
    return s + "]";
}

struct Fixture {
    alignas(8) unsigned char matrix[0x50];
    alignas(8) unsigned char thisObj[0x20];
    alignas(8) unsigned char ped[0x20];
    alignas(8) unsigned char entity[0x40];
    alignas(8) unsigned char matObj[0x50];
    alignas(8) unsigned char outVec[0x20];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.matrix) return "MATRIX";
    if (p == F.thisObj) return "THIS";
    if (p == F.ped) return "PED";
    if (p == F.entity) return "ENTITY";
    if (p == F.entity + 0x08) return "TRANSLATE";
    if (p == F.matObj) return "MATOBJ";
    if (p == F.matObj + 0x30) return "MATTX";
    if (p == F.outVec) return "OUT";
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_multCount = 0;
int g_clearCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 16; ++i)
        wr<uint32_t>(F.matrix, (size_t)i * 4,
                     0x3F000000u + (uint32_t)i * 0x00100000u);
    std::memset(F.matrix + 0x40, 0xEE, 0x10);
    std::memset(F.thisObj, 0x44, sizeof F.thisObj);
    wr<uint32_t>(F.thisObj, 0x08, 0x11111111u);
    wr<uint32_t>(F.thisObj, 0x0C, 0x22222222u);
    wr<uint32_t>(F.thisObj, 0x10, 0x33333333u);
    std::memset(F.ped, 0x77, sizeof F.ped);
    std::memset(F.entity, 0x5A, sizeof F.entity);
    wr<uint32_t>(F.entity, 0x08, 0x3F800000u);
    wr<uint32_t>(F.entity, 0x0C, 0x40000000u);
    wr<uint32_t>(F.entity, 0x10, 0x40400000u);
    wr<void*>(F.entity, 0x18, nullptr);
    std::memset(F.matObj, 0xC3, sizeof F.matObj);
    wr<uint32_t>(F.matObj, 0x30, 0x40800000u);
    wr<uint32_t>(F.matObj, 0x34, 0x40A00000u);
    wr<uint32_t>(F.matObj, 0x38, 0x40C00000u);
    std::memset(F.outVec, 0x99, sizeof F.outVec);
    wr<uint32_t>(F.outVec, 0x00, 0xAAAAAAAAu);
    wr<uint32_t>(F.outVec, 0x04, 0xBBBBBBBBu);
    wr<uint32_t>(F.outVec, 0x08, 0xCCCCCCCCu);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    unsigned char normE[sizeof F.entity];
    std::memcpy(normE, F.entity, sizeof normE);
    wr<uint64_t>(normE, 0x18, 0xE77ull);
    out("state mult=" + num(g_multCount) +
        " clear=" + num(g_clearCount) +
        " m_pMat=" + tagPtr(rd<void*>(F.entity, 0x18)) +
        " translate=" + lanes(F.entity + 0x08, 3) +
        " tx=" + lanes(F.matObj + 0x30, 3) +
        " out=" + lanes(F.outVec, 3) +
        " hash=" + hashBytes(F.matrix, sizeof F.matrix) + "/" +
        hashBytes(F.thisObj, sizeof F.thisObj) + "/" +
        hashBytes(F.ped, sizeof F.ped) + "/" +
        hashBytes(normE, sizeof normE) + "/" +
        hashBytes(F.matObj, sizeof F.matObj) + "/" +
        hashBytes(F.outVec, sizeof F.outVec));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 emu_glMultMatrixf: matrix input lane 0/3/15
//    diubah sesudah mencatat
// 12 ComputeClearTarget: m_pMat=null, lane
//    translate/tx diubah sesudah mencatat
// Perekam ComputeClearTarget selalu menulis pola
// 3dcccccd/3e4ccccd/3f4ccccd ke out sesudah mencatat
// (out null: tidak menulis).
void rec_MultMatrix(const float* m) {
    ++g_multCount;
    std::string tag = tagPtr(m);
    if (tag == "BADPTR") tag = "STACK";
    out("emu_glMultMatrixf[sink](" + tag + lanes(m, 16) + ")");
    if (g_pre.mutated || g_pre.mutateMode != 11) return;
    Fixture& F = g_fix[g_side];
    wr<uint32_t>(F.matrix, 0x00, 0x0BADF00Du);
    wr<uint32_t>(F.matrix, 0x0C, 0xDEADBEEFu);
    wr<uint32_t>(F.matrix, 0x3C, 0xBF800000u);
    g_pre.mutated = true;
    out("mutasi-multmatrix(mode=11)");
}
void rec_ClearTarget(void* ped, const void* target, void* outVec) {
    ++g_clearCount;
    std::string tTag = tagPtr(target);
    std::string tLanes =
        tTag == "BADPTR" ? "[unread]" : lanes(target, 3);
    std::string oLanes =
        outVec ? lanes(outVec, 3) : std::string("[null]");
    out("ComputeClearTarget[sink](ped=" + tagPtr(ped) +
        ",target=" + tTag + tLanes + ",out=" + tagPtr(outVec) +
        oLanes + ")");
    if (outVec) {
        wr<uint32_t>(outVec, 0x00, 0x3DCCCCCDu);
        wr<uint32_t>(outVec, 0x04, 0x3E4CCCCDu);
        wr<uint32_t>(outVec, 0x08, 0x3F4CCCCDu);
    }
    if (g_pre.mutated || g_pre.mutateMode != 12) return;
    Fixture& F = g_fix[g_side];
    wr<void*>(F.entity, 0x18, nullptr);
    wr<uint32_t>(F.entity, 0x08, 0x41000000u);
    wr<uint32_t>(F.entity, 0x0C, 0x41100000u);
    wr<uint32_t>(F.entity, 0x10, 0x41200000u);
    wr<uint32_t>(F.matObj, 0x30, 0x42000000u);
    g_pre.mutated = true;
    out("mutasi-cleartarget(mode=12)");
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
        which == 0
            ? "_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag"
            : "_ZNK31CEntitySeekPosCalculatorDriving20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector";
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
        patchBoth("_Z17emu_glMultMatrixfPKf",
                  reinterpret_cast<void*>(&rec_MultMatrix),
                  "w124 slot GOT emu_glMultMatrixf");
    } else {
        patchBoth("_ZN20CPedGeometryAnalyser18ComputeClearTargetERK4CPedRK7CVectorRS3_",
                  reinterpret_cast<void*>(&rec_ClearTarget),
                  "w124 slot GOT ComputeClearTarget");
    }
    c.check(ok, which == 0 ? "w124 GOT patch applyrwmatrix"
                           : "w124 GOT patch seekdriving");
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
        g_multCount = g_clearCount = 0;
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

void runApply(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].matrix);
        dumpState();
    };
    // Dasar: lane flags/pad input dibuang dipaksa 0,
    // lane 15 dipaksa 1.0, lane salinan bit-persis
    // termasuk -0/NaN payload/Inf/denormal.
    script(c,
           {"emu_glMultMatrixf[sink](STACK[80000000,7fc00001,"
            "7f800000,00000000,3f400000,00000001,3f600000,"
            "00000000,3f800000,3f900000,3fa00000,00000000,"
            "3fc00000,3fd00000,3fe00000,3f800000])",
            "state mult=1 clear=0"},
           {"BADPTR", "deadbeef", "12345678", "bf800000"},
           "w124 apply dasar w dipaksa bit persis",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.matrix, 0x00, 0x80000000u);
               wr<uint32_t>(F.matrix, 0x04, 0x7FC00001u);
               wr<uint32_t>(F.matrix, 0x08, 0x7F800000u);
               wr<uint32_t>(F.matrix, 0x0C, 0xDEADBEEFu);
               wr<uint32_t>(F.matrix, 0x14, 0x00000001u);
               wr<uint32_t>(F.matrix, 0x1C, 0x12345678u);
               wr<uint32_t>(F.matrix, 0x2C, 0xFFFFFFFFu);
               wr<uint32_t>(F.matrix, 0x3C, 0xBF800000u);
               call(side);
           });
    // Semua lane 0 lalu semua lane FF: w tetap dipaksa.
    script(c,
           {"STACK[00000000,00000000,00000000,00000000,"
            "00000000,00000000,00000000,00000000,00000000,"
            "00000000,00000000,00000000,00000000,00000000,"
            "00000000,3f800000]",
            "STACK[ffffffff,ffffffff,ffffffff,00000000,"
            "ffffffff,ffffffff,ffffffff,00000000,ffffffff,"
            "ffffffff,ffffffff,00000000,ffffffff,ffffffff,"
            "ffffffff,3f800000]",
            "state mult=2"},
           {"BADPTR"},
           "w124 apply nol ff w dipaksa",
           [&](int side) {
               Fixture& F = g_fix[side];
               std::memset(F.matrix, 0x00, 0x40);
               call(side);
               std::memset(F.matrix, 0xFF, 0x40);
               call(side);
           });
    // Mutasi perekam lane input 0/3/15: log pertama
    // snapshot sebelum mutasi, panggilan kedua lane 0
    // termutasi terlihat, 3/15 tetap dipaksa.
    script(c,
           {"emu_glMultMatrixf[sink](STACK[3f000000,3f100000,"
            "3f200000,00000000,",
            "mutasi-multmatrix(mode=11)",
            "panggil-kedua",
            "emu_glMultMatrixf[sink](STACK[0badf00d,3f100000,"
            "3f200000,00000000,",
            "3fe00000,3f800000])", "state mult=2"},
           {"BADPTR", "deadbeef", "bf800000"},
           "w124 apply mutasi input panggilan kedua",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side);
               out("panggil-kedua");
               call(side);
           });
}

void runDriving(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* thisObj, void* ped,
                    void* outVec) {
        reinterpret_cast<void (*)(void*, void*, void*, void*)>(
            fn[side])(thisObj, ped, g_fix[side].entity, outVec);
        dumpState();
    };
    auto callStd = [&](int side) {
        call(side, g_fix[side].thisObj, g_fix[side].ped,
             g_fix[side].outVec);
    };
    // Dasar m_pMat nonnull: target &matObj+0x30,
    // m_vOffset this tidak berpengaruh, out ditulis
    // perekam, translate utuh.
    script(c,
           {"ComputeClearTarget[sink](ped=PED,target=MATTX"
            "[40800000,40a00000,40c00000],out=OUT"
            "[aaaaaaaa,bbbbbbbb,cccccccc])",
            "state mult=0 clear=1 m_pMat=MATOBJ",
            "translate=[3f800000,40000000,40400000]",
            "out=[3dcccccd,3e4ccccd,3f4ccccd]"},
           {"BADPTR", "TRANSLATE"},
           "w124 driving mat target tx",
           [&](int side) {
               wr<void*>(g_fix[side].entity, 0x18,
                         g_fix[side].matObj);
               callStd(side);
           });
    // m_pMat null: target entity+0x08.
    script(c,
           {"target=TRANSLATE[3f800000,40000000,40400000]",
            "m_pMat=null", "clear=1"},
           {"BADPTR", "MATTX"},
           "w124 driving null target translate",
           [&](int side) { callStd(side); });
    // this null + ped null: tidak didereferensi badan.
    script(c,
           {"ped=null,target=MATTX", "clear=1"},
           {"BADPTR", "PED"},
           "w124 driving this ped null",
           [&](int side) {
               wr<void*>(g_fix[side].entity, 0x18,
                         g_fix[side].matObj);
               call(side, nullptr, nullptr, g_fix[side].outVec);
           });
    // out null: diteruskan apa adanya, perekam tidak
    // menulis, state out seed utuh.
    script(c,
           {"target=TRANSLATE", "out=null[null]",
            "out=[aaaaaaaa,bbbbbbbb,cccccccc]", "clear=1"},
           {"BADPTR"},
           "w124 driving out null",
           [&](int side) {
               call(side, g_fix[side].thisObj, g_fix[side].ped,
                    nullptr);
           });
    // Alias out==translate (m_pMat null): tulisan
    // perekam menimpa translate, panggilan kedua
    // target membaca pola tulisan.
    script(c,
           {"target=TRANSLATE[3f800000,40000000,40400000],"
            "out=TRANSLATE[3f800000,40000000,40400000]",
            "translate=[3dcccccd,3e4ccccd,3f4ccccd]",
            "panggil-kedua",
            "target=TRANSLATE[3dcccccd,3e4ccccd,3f4ccccd]",
            "clear=2"},
           {"BADPTR", "MATTX"},
           "w124 driving alias out translate",
           [&](int side) {
               void* tr = g_fix[side].entity + 0x08;
               call(side, g_fix[side].thisObj, g_fix[side].ped,
                    tr);
               out("panggil-kedua");
               callStd(side);
           });
    // Alias out==tx (m_pMat nonnull).
    script(c,
           {"target=MATTX[40800000,40a00000,40c00000],"
            "out=MATTX[40800000,40a00000,40c00000]",
            "tx=[3dcccccd,3e4ccccd,3f4ccccd]",
            "translate=[3f800000,40000000,40400000]",
            "clear=1"},
           {"BADPTR", "TRANSLATE"},
           "w124 driving alias out tx",
           [&](int side) {
               wr<void*>(g_fix[side].entity, 0x18,
                         g_fix[side].matObj);
               call(side, g_fix[side].thisObj, g_fix[side].ped,
                    g_fix[side].matObj + 0x30);
           });
    // Mutasi perekam m_pMat->null + lane: argumen
    // pertama sudah MATTX, panggilan kedua TRANSLATE
    // lane baru.
    script(c,
           {"target=MATTX[40800000,40a00000,40c00000]",
            "mutasi-cleartarget(mode=12)",
            "m_pMat=null",
            "panggil-kedua",
            "target=TRANSLATE[41000000,41100000,41200000]",
            "tx=[42000000,40a00000,40c00000]", "clear=2"},
           {"BADPTR"},
           "w124 driving mutasi m_pmat panggilan kedua",
           [&](int side) {
               g_pre.mutateMode = 12;
               wr<void*>(g_fix[side].entity, 0x18,
                         g_fix[side].matObj);
               callStd(side);
               out("panggil-kedua");
               callStd(side);
           });
    // m_pMat sentinel tak-valid: badan hanya
    // aritmetika +0x30, target BADPTR lane tak dibaca.
    script(c,
           {"target=BADPTR[unread]", "m_pMat=BADPTR",
            "out=[3dcccccd,3e4ccccd,3f4ccccd]", "clear=1"},
           {"MATTX", "TRANSLATE"},
           "w124 driving m_pmat sentinel",
           [&](int side) {
               wr<void*>(g_fix[side].entity, 0x18,
                         reinterpret_cast<void*>(uintptr_t(0x1000)));
               callStd(side);
           });
}

} // namespace wave124

// ------------------------------------------------------------- case
DT_TEST(wave124, w124_applyrwmatrix,
        "_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag") {
    using namespace wave124;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runApply(c, fn);
}
DT_TEST(wave124, w124_seekdriving,
        "_ZNK31CEntitySeekPosCalculatorDriving20ComputeEntitySeekPosERK4CPedRK7CEntityR7CVector") {
    using namespace wave124;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runDriving(c, fn);
}
