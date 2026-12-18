// Differential A/B wave 121: saudara TU terlewat label
// blanket fluff -- CEscalator::SwitchOff 172 byte
// 0x6CA8DC = 1 simbol, 172 byte, 1 badan, 1 case.
// HEAD 927e8c9 (wave120), verified 12.636/18.265
// (69,18%), cases 15.279.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.385 baris / 1.361 nama unik /
// 897.192 byte, semuanya `reversed`; sesudah file ini
// 1.384 / 1.360 / 897.020, cases 15.279 -> 15.280.
// Rekonsiliasi: klaim DT_TEST menutup 16.880 baris
// (12.636 verified + 4.244 reversed menunggu lulus
// perangkat); sesudah file ini 16.881 (12.636 +
// 4.245). Simbol file ini dari World/Streaming
// (206/141.764 -> 205/141.592). Kantong wave92-120
// tuntas per simbol diambil.
//
// Kenapa kantong ini terlewat: baris ledger SwitchOff
// ber-DWARF Renderer/fluff.cpp sehingga bersembunyi di
// balik label blanket "fluff" daftar hindari, padahal
// semua saudaranya sudah diklaim per badan --
// CEscalators::Init/Shutdown/AddOne verified,
// CEscalators::Update wave63, CEscalator::AddThisOne
// wave79 -- dan SwitchOff satu-satunya saudara murah
// tersisa di TU Escalator.cpp (CEscalator::Update
// 1.988 byte tetap mahal, tidak diambil). Badannya
// jujur, bukan gate/orkestrasi murni: state machine
// miliknya sendiri -- gate bActive byte mentah, bound
// = NumNormal+NumBigger1+NumBigger2 int32 wrap yang
// hanya dibaca ulang sesudah delete sungguhan (slot
// null mempertahankan bound basi), flag global
// deletingEscalator dipasang sesudah sink
// CWorld::Remove dan dibersihkan sesudah virtual
// deleting-dtor vtable[1], slot di-null-kan, bActive
// dibersihkan di akhir, bUsed tidak disentuh.
// CWorld sebagai KLAIM tetap daftar hindari; di sini
// CWorld::Remove hanya sink perekam GOT kedua DSO,
// dan D0 virtual hanya perekam fabrikasi vtable,
// bukan klaim D0. Tidak ada helper direct-bl: satu-
// satunya panggilan keluar adalah sink PLT itu +
// blr vtable fabrikasi.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// Escalator.cpp, relokasi sink/global rev
// terkonfirmasi, badan rev instruksi-setara modulo
// frame + cek bound ganda tak teramati):
// - bActive [this+0x81] ldrb+cbz: byte nonzero apa
//   pun (0x80/0xFF) aktif; nol -> kembali tanpa sink,
//   flag global dan semua field utuh. Counts ldp
//   [this+0x84] + ldr [this+0x8C], jumlah add w11
//   32-bit wrap, cmp signed <1 -> hanya bActive=0.
// - deletingEscalator lewat GOT (asli GLOB_DAT
//   0x850358 -> 0xCCC31C; rev ADR_GOT_PAGE
//   deletingEscalator tak-terdefinisi di TU ini,
//   definisi di Escalators.cpp), basis ditahan
//   register sepanjang loop. CWorld::Remove sink PLT
//   (asli JUMP_SLOT 0x848400 ke PLT 0x22E6A0, rev
//   CALL26 tak-terdefinisi di TU Escalator.cpp).
// - Loop i int64 vs bound sign-extend: pSteps
//   [this+0xB8+i*8] null -> i++ tanpa baca ulang
//   counts; non-null -> Remove(step), strb 1 ke
//   flag, pSteps[i] dimuat ulang, non-null ->
//   vtable[1](step), strb 0 ke flag, pSteps[i]=null,
//   counts dibaca ulang. Tanpa clamp 42: bound 44
//   membaca slot guard 42/43 di fabrikasi bawah.
//   Ekor: bActive=0 (juga bila bound<1), bUsed utuh.
// Perilaku di seberang sink (isi CWorld::Remove/D0
// sungguhan) bukan badan fungsi ini dan tidak
// diklaim.
//
// Fabrikasi per sisi: CEscalator 0x208 + guard 0x40
// (slot pSteps 42..49), 8 step 0x40 bervtable
// fabrikasi [trap D1, perekam D0], byte flag
// deletingEscalator dialihkan lewat slot GOT kedua
// DSO ke fabrikasi per sisi (seed pola sama, hash
// ternormalisasi pointer + field di-oracle). Setup
// gagal eksplisit bila ekspor rev_ SwitchOff hilang
// atau slot GOT sink/global wajib hilang di salah
// satu DSO (nama polos + awalan rev_ di sisi rev).
// Oracle log+state persis + model-check hadir/absen
// per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// skrip mutasi di bawah -- Remove men-null-kan/
// menukar slotnya sendiri, Remove/D0 mengubah counts
// (bound menyusut/membesar), D0 mengubah flag/slot/
// bActive, Remove membersihkan bActive + menulis
// flag -- semuanya teramati sah dari disasm (reload
// slot + baca ulang counts + flag ditulis badan
// sesudah sink). Perekam lain hanya mencatat argumen
// + flag/bActive/counts yang terlihat saat dipanggil.
//
// Yang ditolak gelombang ini: ES2BindActiveTextures
// 4 (gate RQES2Texture), customCarPipelineSetup-
// AtomicCB 4 (callback traversal), IdleThread 4 +
// CMovingThings::Render_BeforeClouds 4 (gate/clouds),
// RxHeapGetGlobalHeap 16 (gate p2core),
// RwRasterSetKeepCPU 20 (baintogl), ResetBlend 20 +
// _rwOpenGLInvalidateRStateCachedTexture 24
// (RwRenderState sebagai klaim), PerformanceWarning
// 40 (printf saja, wave66), BreakableDestructor/
// PluginAttach/StreamWrite (BreakObject),
// HasLoadTask/AddLoaderTask (MP3Bank, wave119),
// RenderBuffer::RenderStuffInBuffer 164 +
// CPlaneTrails::Render 248 (render, lebih mahal dari
// cluster ini), CEscalator::Update 1.988 (mahal),
// dan sisa daftar hindari wave39-120 utuh (CCheat,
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
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-120 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong berikutnya dari
// sisa 1.384 ala wave92/111/114/117-120 (saudara TU
// terlewat label blanket/subsystem ledger beda, sink
// keluarga hindari perekam murni, helper direct-bl
// jalan asli tidak diklaim, state machine murni tanpa
// sink); jangan paksa bila gate/orkestrasi murni.
// Simbol besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152.
//
// Unchecked: urutan strb flag vs reload pSteps[i]
// (asli strb dulu, rev hasil kompilasi reload dulu)
// dan urutan baca-ulang counts vs strb0/null di ekor
// loop berbeda antar jadwal build -- tidak ada
// panggilan di antaranya sehingga tak teramati dari
// perekam satu thread, dan mutasi yang membedakan
// urutan itu tidak diskrip; penggantian pointer GOT
// deletingEscalator di tengah loop (basis ditahan
// register kedua sisi, tidak diskrip); bound sangat
// besar membaca jauh melewati guard fabrikasi tidak
// diuji; aliasing step menunjuk CEscalator sendiri
// tidak diuji; slot GOT di libdtrev.so hasil build
// penuh + DSO terkunci 12527bfd belum teruji (setup
// gagal eksplisit bila hilang); dynamic-init
// libdtrev dineuter infra, storage rev di-seed
// fabrikasi per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w121_escalator_switchoff
//     CEscalator::SwitchOff 0x6CA8DC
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

namespace wave121 {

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

constexpr size_t kEscSize = 0x208;
constexpr size_t kEscGuard = 0x40; // slot pSteps 42..49
constexpr int kSlots = 50;
constexpr int kSteps = 8;
struct Fixture {
    alignas(8) unsigned char esc[kEscSize + kEscGuard];
    alignas(8) unsigned char steps[kSteps][0x40];
    alignas(8) void* vtable[2];
    alignas(8) unsigned char flag[8];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;

unsigned char* stepPtr(int side, int i) {
    return g_fix[side].steps[i];
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.esc) return "ESC";
    for (int i = 0; i < kSteps; ++i)
        if (p == F.steps[i]) return "step" + num(i);
    return "BADPTR";
}
void* slotVal(int side, int i) {
    return rd<void*>(g_fix[side].esc, 0xB8 + i * 8);
}
void setSlot(int side, int i, void* v) {
    wr<void*>(g_fix[side].esc, 0xB8 + i * 8, v);
}
void setCounts(int side, int32_t n, int32_t b1, int32_t b2) {
    wr<int32_t>(g_fix[side].esc, 0x84, n);
    wr<int32_t>(g_fix[side].esc, 0x88, b1);
    wr<int32_t>(g_fix[side].esc, 0x8C, b2);
}
std::string countsStr(int side) {
    const unsigned char* e = g_fix[side].esc;
    return num(rd<int32_t>(e, 0x84)) + "," +
           num(rd<int32_t>(e, 0x88)) + "," +
           num(rd<int32_t>(e, 0x8C));
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_removeCount = 0;
int g_d0Count = 0;

void rec_D1Trap(void* self);
void rec_D0(void* self);

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.esc, 0xA5, sizeof F.esc);
    F.esc[0x80] = 1; // bUsed
    F.esc[0x81] = 0; // bActive
    F.esc[0x82] = 0; // bGoingDown; 0x83 pad tetap 0xA5
    setCounts(side, 0, 0, 0);
    for (int i = 0; i < kSlots; ++i) setSlot(side, i, nullptr);
    F.vtable[0] = reinterpret_cast<void*>(&rec_D1Trap);
    F.vtable[1] = reinterpret_cast<void*>(&rec_D0);
    for (int i = 0; i < kSteps; ++i) {
        std::memset(F.steps[i], 0x30 + i, 0x40);
        wr<void*>(F.steps[i], 0, F.vtable);
        wr<uint32_t>(F.steps[i], 0x08, 0x1000 + i);
    }
    std::memset(F.flag, 0xEE, sizeof F.flag);
    F.flag[0] = 0x55; // deletingEscalator preset
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string slots;
    for (int i = 0; i < 12; ++i) {
        if (i) slots += ",";
        slots += num(i) + ":" + tagPtr(slotVal(g_side, i));
    }
    std::string guard;
    for (int i = 42; i < kSlots; ++i) {
        if (i > 42) guard += ",";
        guard += num(i) + ":" + tagPtr(slotVal(g_side, i));
    }
    // Hash ternormalisasi: pointer slot/vtable diganti
    // tag agar alamat fabrikasi per sisi tidak bocor.
    unsigned char norm[kEscSize + kEscGuard];
    std::memcpy(norm, F.esc, sizeof norm);
    for (int i = 0; i < kSlots; ++i) {
        void* v = slotVal(g_side, i);
        uint64_t t = 0;
        if (v) {
            t = 0xBAD;
            for (int j = 0; j < kSteps; ++j)
                if (v == F.steps[j]) t = (uint64_t)(j + 1);
        }
        wr<uint64_t>(norm, 0xB8 + i * 8, t);
    }
    unsigned char stepNorm[kSteps][0x40];
    std::memcpy(stepNorm, F.steps, sizeof stepNorm);
    for (int i = 0; i < kSteps; ++i)
        wr<uint64_t>(stepNorm[i], 0, 0x17AB1E);
    out("state used=" + num(F.esc[0x80]) +
        " active=" + num(F.esc[0x81]) +
        " down=" + num(F.esc[0x82]) +
        " pad83=" + hex32(F.esc[0x83]) +
        " counts=" + countsStr(g_side) +
        " flag=" + hex32(F.flag[0]) + "/" + hex32(F.flag[1]) +
        " remove=" + num(g_removeCount) +
        " d0=" + num(g_d0Count) + " slots=[" + slots +
        "] guard=[" + guard + "]" +
        " hashEsc=" + hashBytes(norm, sizeof norm) +
        " hashSteps=" +
        hashBytes(&stepNorm[0][0], sizeof stepNorm));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali, panggilan
// pertama yang relevan):
//  1 Remove men-null-kan slot argumennya
//  2 Remove menukar slot argumennya ke step7
//  3 Remove menyusutkan counts ke (2,0,0)
//  4 Remove membesarkan counts ke (3,0,0)
//  5 D0 membesarkan counts ke (3,0,0)
//  6 D0 menulis flag=0x77, slotnya=step7, bActive=1
//  7 Remove membersihkan bActive + menulis flag=0x66
int findSlotOf(int side, const void* p) {
    for (int i = 0; i < kSlots; ++i)
        if (slotVal(side, i) == p) return i;
    return -1;
}
void rec_Remove(void* self) {
    ++g_removeCount;
    Fixture& F = g_fix[g_side];
    out("CWorld::Remove[sink](" + tagPtr(self) +
        ",flag=" + hex32(F.flag[0]) +
        ",active=" + num(F.esc[0x81]) +
        ",counts=" + countsStr(g_side) + ")");
    if (g_pre.mutated) return;
    int slot = findSlotOf(g_side, self);
    switch (g_pre.mutateMode) {
    case 1:
        if (slot >= 0) setSlot(g_side, slot, nullptr);
        break;
    case 2:
        if (slot >= 0) setSlot(g_side, slot, stepPtr(g_side, 7));
        break;
    case 3:
        setCounts(g_side, 2, 0, 0);
        break;
    case 4:
        setCounts(g_side, 3, 0, 0);
        break;
    case 7:
        F.esc[0x81] = 0;
        F.flag[0] = 0x66;
        break;
    default:
        return;
    }
    g_pre.mutated = true;
    out("mutasi-remove(mode=" + num(g_pre.mutateMode) + ")");
}
void rec_D1Trap(void* self) {
    out("D1-TRAP(" + tagPtr(self) + ")");
}
void rec_D0(void* self) {
    ++g_d0Count;
    Fixture& F = g_fix[g_side];
    out("D0[sink](" + tagPtr(self) +
        ",flag=" + hex32(F.flag[0]) +
        ",slot=" + num(findSlotOf(g_side, self)) +
        ",active=" + num(F.esc[0x81]) +
        ",counts=" + countsStr(g_side) + ")");
    if (g_pre.mutated) return;
    switch (g_pre.mutateMode) {
    case 5:
        setCounts(g_side, 3, 0, 0);
        break;
    case 6: {
        F.flag[0] = 0x77;
        int slot = findSlotOf(g_side, self);
        if (slot >= 0) setSlot(g_side, slot, stepPtr(g_side, 7));
        F.esc[0x81] = 1;
        break;
    }
    default:
        return;
    }
    g_pre.mutated = true;
    out("mutasi-d0(mode=" + num(g_pre.mutateMode) + ")");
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
    fn[0] = c.origFn("_ZN10CEscalator9SwitchOffEv");
    fn[1] = c.revFn("_ZN10CEscalator9SwitchOffEv");
    if (!fn[0] || !fn[1]) {
        c.check(false, "_ZN10CEscalator9SwitchOffEv");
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
    // Sink perekam murni kedua DSO.
    for (int side = 0; side < 2; ++side) {
        bool found = false;
        if (side)
            patchName(side, "rev__ZN6CWorld6RemoveEP7CEntity",
                      reinterpret_cast<void*>(&rec_Remove), found);
        patchName(side, "_ZN6CWorld6RemoveEP7CEntity",
                  reinterpret_cast<void*>(&rec_Remove), found);
        c.check(found, side ? "w121 slot GOT rev Remove"
                            : "w121 slot GOT orig Remove");
        if (!found) ok = false;
    }
    // Global flag fabrikasi lewat GOT kedua DSO (nilai
    // per sisi, jadi patch per sisi terpisah).
    for (int side = 0; side < 2; ++side) {
        bool found = false;
        if (side)
            patchName(side, "rev_deletingEscalator",
                      (void*)g_fix[side].flag, found);
        patchName(side, "deletingEscalator",
                  (void*)g_fix[side].flag, found);
        c.check(found, side ? "w121 slot GOT rev deletingEscalator"
                            : "w121 slot GOT orig deletingEscalator");
        if (!found) ok = false;
    }
    c.check(ok, "w121 GOT patch sink+global escalator-switchoff");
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
        g_removeCount = g_d0Count = 0;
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

void runScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(fn[side])(g_fix[side].esc);
        dumpState();
    };
    auto arm = [&](int side, uint8_t active, int32_t n, int32_t b1,
                   int32_t b2) {
        g_fix[side].esc[0x81] = active;
        setCounts(side, n, b1, b2);
    };

    // Tidak aktif: nol sink, flag/slot/counts utuh,
    // panggilan kedua sama diamnya.
    script(c,
           {"state used=1 active=0", "counts=3,0,0 flag=00000055",
            "remove=0 d0=0",
            "slots=[0:step0,1:step1,2:step2,3:null"},
           {"CWorld::Remove", "D0[sink]", "BADPTR", "D1-TRAP"},
           "w121 switchoff tidak aktif nol sink",
           [&](int side) {
               arm(side, 0, 3, 0, 0);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 1, stepPtr(side, 1));
               setSlot(side, 2, stepPtr(side, 2));
               call(side);
               out("panggil-kedua");
               call(side);
           });
    // Aktif tapi bound 0/negatif/wrap int32: hanya
    // bActive dibersihkan (byte 0x80/0xFF aktif),
    // flag preset dan slot utuh, bUsed tidak disentuh.
    script(c,
           {"bound-nol", "bound-negatif", "bound-wrap",
            "active=0", "flag=00000055", "remove=0 d0=0",
            "0:step0"},
           {"CWorld::Remove", "D0[sink]", "BADPTR", "D1-TRAP",
            "active=128", "active=255"},
           "w121 switchoff bound tak positif hanya active",
           [&](int side) {
               setSlot(side, 0, stepPtr(side, 0));
               out("bound-nol");
               arm(side, 0x80, 0, 0, 0);
               call(side);
               out("bound-negatif");
               arm(side, 0xFF, 2, -5, 1);
               call(side);
               out("bound-wrap");
               arm(side, 1, INT32_MAX, 1, 0);
               call(side);
           });
    // Dasar: bound 2+1+0=3, slot null di tengah,
    // step3 di luar bound utuh; flag 0x55 terlihat di
    // Remove, 1 di D0, 0 sesudahnya; bUsed=0 utuh;
    // panggilan kedua no-op.
    script(c,
           {"CWorld::Remove[sink](step0,flag=00000055,active=1,"
            "counts=2,1,0)",
            "D0[sink](step0,flag=00000001,slot=0,active=1",
            "CWorld::Remove[sink](step2,flag=00000000,active=1",
            "D0[sink](step2,flag=00000001,slot=2,active=1",
            "state used=0 active=0", "flag=00000000",
            "remove=2 d0=2",
            "slots=[0:null,1:null,2:null,3:step3"},
           {"BADPTR", "D1-TRAP", "Remove[sink](step3"},
           "w121 switchoff dasar null tengah luar bound",
           [&](int side) {
               g_fix[side].esc[0x80] = 0;
               arm(side, 1, 2, 1, 0);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 2, stepPtr(side, 2));
               setSlot(side, 3, stepPtr(side, 3));
               call(side);
               out("panggil-kedua");
               call(side);
           });
    // Komponen negatif jumlah positif: -2+5-1=2.
    script(c,
           {"counts=-2,5,-1", "remove=2 d0=2",
            "slots=[0:null,1:null,2:step2"},
           {"BADPTR", "D1-TRAP", "Remove[sink](step2"},
           "w121 switchoff komponen negatif jumlah positif",
           [&](int side) {
               arm(side, 1, -2, 5, -1);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 1, stepPtr(side, 1));
               setSlot(side, 2, stepPtr(side, 2));
               call(side);
           });
    // Bound menyusut oleh Remove sesudah slot null:
    // bound awal 3, delete di i=1 membaca ulang
    // counts (2,0,0) sehingga slot2 tidak disentuh.
    script(c,
           {"mutasi-remove(mode=3)", "counts=2,0,0",
            "remove=1 d0=1", "2:step2"},
           {"BADPTR", "D1-TRAP", "Remove[sink](step2"},
           "w121 switchoff bound menyusut remove",
           [&](int side) {
               g_pre.mutateMode = 3;
               arm(side, 1, 3, 0, 0);
               setSlot(side, 1, stepPtr(side, 1));
               setSlot(side, 2, stepPtr(side, 2));
               call(side);
           });
    // Bound membesar oleh Remove: bound awal 1,
    // counts jadi 3, slot1/2 ikut diproses.
    script(c,
           {"mutasi-remove(mode=4)", "remove=3 d0=3",
            "slots=[0:null,1:null,2:null,3:step3"},
           {"BADPTR", "D1-TRAP", "Remove[sink](step3"},
           "w121 switchoff bound membesar remove",
           [&](int side) {
               g_pre.mutateMode = 4;
               arm(side, 1, 1, 0, 0);
               for (int i = 0; i < 4; ++i)
                   setSlot(side, i, stepPtr(side, i));
               call(side);
           });
    // Bound membesar oleh D0: baca ulang counts
    // sesudah D0 juga teramati.
    script(c,
           {"mutasi-d0(mode=5)", "remove=3 d0=3",
            "D0[sink](step0,flag=00000001,slot=0,active=1,"
            "counts=1,0,0)"},
           {"BADPTR", "D1-TRAP"},
           "w121 switchoff bound membesar d0",
           [&](int side) {
               g_pre.mutateMode = 5;
               arm(side, 1, 1, 0, 0);
               for (int i = 0; i < 3; ++i)
                   setSlot(side, i, stepPtr(side, i));
               call(side);
           });
    // Remove men-null-kan slotnya: D0 step0 ditekan
    // (reload sesudah Remove), flag tetap dibersihkan,
    // slot1 normal.
    script(c,
           {"mutasi-remove(mode=1)", "remove=2 d0=1",
            "D0[sink](step1", "flag=00000000"},
           {"BADPTR", "D1-TRAP", "D0[sink](step0"},
           "w121 switchoff remove null slot tekan d0",
           [&](int side) {
               g_pre.mutateMode = 1;
               arm(side, 1, 2, 0, 0);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 1, stepPtr(side, 1));
               call(side);
           });
    // Remove menukar slot ke step7: D0 dipanggil pada
    // step7 (reload), bukan argumen Remove.
    script(c,
           {"mutasi-remove(mode=2)",
            "CWorld::Remove[sink](step0",
            "D0[sink](step7,flag=00000001,slot=0",
            "remove=1 d0=1", "slots=[0:null"},
           {"BADPTR", "D1-TRAP", "D0[sink](step0"},
           "w121 switchoff remove tukar slot d0 reload",
           [&](int side) {
               g_pre.mutateMode = 2;
               arm(side, 1, 2, 0, 0);
               setSlot(side, 0, stepPtr(side, 0));
               call(side);
           });
    // D0 memutasi flag/slot/bActive: badan tetap
    // membersihkan flag, men-null-kan slot, memproses
    // slot berikutnya, dan bActive akhir 0.
    script(c,
           {"mutasi-d0(mode=6)", "remove=2 d0=2",
            "state used=1 active=0", "flag=00000000",
            "slots=[0:null,1:null"},
           {"BADPTR", "D1-TRAP", "flag=00000077/"},
           "w121 switchoff d0 mutasi flag slot active",
           [&](int side) {
               g_pre.mutateMode = 6;
               arm(side, 1, 2, 0, 0);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 1, stepPtr(side, 1));
               call(side);
           });
    // Remove membersihkan bActive + menulis flag:
    // loop tidak mengecek ulang bActive, flag
    // ditimpa 1 sebelum D0.
    script(c,
           {"mutasi-remove(mode=7)",
            "D0[sink](step0,flag=00000001,slot=0,active=0",
            "CWorld::Remove[sink](step1,flag=00000000,active=0",
            "remove=2 d0=2", "active=0"},
           {"BADPTR", "D1-TRAP", "flag=00000066"},
           "w121 switchoff remove bersih active loop lanjut",
           [&](int side) {
               g_pre.mutateMode = 7;
               arm(side, 1, 2, 0, 0);
               setSlot(side, 0, stepPtr(side, 0));
               setSlot(side, 1, stepPtr(side, 1));
               call(side);
           });
    // Tanpa clamp 42: bound 44 membaca slot guard
    // 42/43 (pointer sama step5 dua kali), slot44 di
    // luar bound utuh.
    script(c,
           {"CWorld::Remove[sink](step5", "remove=2 d0=2",
            "guard=[42:null,43:null,44:step6"},
           {"BADPTR", "D1-TRAP", "Remove[sink](step6"},
           "w121 switchoff bound 44 tanpa clamp guard",
           [&](int side) {
               arm(side, 1, 44, 0, 0);
               setSlot(side, 42, stepPtr(side, 5));
               setSlot(side, 43, stepPtr(side, 5));
               setSlot(side, 44, stepPtr(side, 6));
               call(side);
           });
}

} // namespace wave121

// ------------------------------------------------------------- case
DT_TEST(wave121, w121_escalator_switchoff,
        "_ZN10CEscalator9SwitchOffEv") {
    using namespace wave121;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runScripts(c, fn);
}
