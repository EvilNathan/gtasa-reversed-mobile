// Differential A/B wave 103: upgrade parsial gelombang 73 --
// kantong blanket-avoid CIdleCam yang terlewat: 2 simbol,
// 232 byte (Run 136, GetLookAtPositionOnTarget 96; 116
// byte/simbol, termurah di antara kantong >=2 simbol yang
// belum ter-cover sesudah wave102). HEAD cae17a7 (wave102),
// verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.435 baris / 1.411 nama unik, semuanya
// `reversed`; sesudah file ini 1.433 / 1.409. Worker
// wave102 menunjuk nilai ulang ProcObjectMan_c 5/1280
// (256/simbol) sebelum CCredits::RenderCredits 24804.
// Penilaian ulang per kelas menemukan kantong lebih
// murah yang terlewat daftar kandidat wave99-102:
// CIdleCam 2/232, satu-satunya sisa kelas itu (14 simbol
// lain sudah verified/diklaim adapter lama). ProcObjectMan_c
// dinilai dan ditolak lagi gelombang ini dengan alasan
// wave101/102 yang tetap berlaku: Init memanggil
// LoadDataFile internal + pool AddItem 512x, Exit
// mengiterasi ProcSurfaceInfo_c::Exit internal,
// ProcessTriangleAdded/Removed menjalankan
// AddObjects/list/destroyEntity internal -- permukaan
// internal tak-diklaimnya jauh lebih besar per simbol
// daripada CIdleCam; ia tetap kandidat berikutnya sebelum
// CCredits::RenderCredits 24804.
// Asal parsial: proposals/coremath/g05-cworld.md memberi
// Run tier B ("orkestrasi target-selection+slerp+FOV+
// finalise; subset target=player, shake clamp; hand-shaker
// callee") dan mencatat GetLookAtPositionOnTarget sebagai
// simbol ke-16 di luar grupnya (subsystem Game/Other,
// tanpa tier); daftar hindari wave69/99-101 memuatnya
// sebagai blanket "CIdleCam::Run (sisa CCam)" /
// "CIdleCam (Camera)". Alasan itu gugur per simbol oleh
// infra GOT-recorder/fake-VM wave37-102, dengan alasan
// baru eksplisit: (1) Run bukan lagi orkestrasi tak
// terpisah -- keempat callee badannya sudah diklaim
// adapter sendiri (ProcessSlerp/ProcessFOVZoom wave21,
// ProcessTargetSelection wave79, FinaliseIdleCamera
// wave80) dan di case ini diganti perekam lewat slot GOT
// kedua DSO, jadi yang tersisa sebagai badan Run persis
// teramati: baca CTimer::m_snTimeInMilliseconds (global
// dialihkan ke storage fabrikasi per sisi), dispatch
// ProcessTargetSelection, hitung elapsed/shake dari
// timeIdleCamStarted+0x30/shakeBuildUpTime+0x90 instance
// fabrikasi 0xA8, dispatch ProcessSlerp (perekam menulis
// rotX/rotZ preset + mengembalikan t preset), simpan
// slerpTime+0x28 = t, dispatch ProcessFOVZoom(t) dan
// FinaliseIdleCamera(rotX,rotZ,shake) -- urutan + argumen
// persis adalah oracle; hand-shaker yang dulu menghalangi
// ada di seberang FinaliseIdleCamera, bukan badan Run,
// dan tidak diklaim. Urutan baca-waktu-vs-dispatch
// dibuktikan model mutasi eksplisit: perekam
// ProcessTargetSelection pada satu skrip mengubah
// timeIdleCamStarted/shakeBuildUpTime instance + global
// timer fabrikasi, sehingga shake akhir hanya cocok bila
// `now` dibaca sebelum dispatch dan elapsed dihitung
// sesudahnya. (2) GetLookAtPositionOnTarget tidak punya
// sink/global sama sekali: badannya hanya membaca entity
// fabrikasi per sisi -- m_pMat+0x18 (null = posisi
// m_transform+0x08, non-null = tx/ty/tz matrix+0x30),
// bitfield nType di m_info+0x5A (3 bit rendah; status di
// bit atas ikut diuji agar mask terbukti), dan untuk ped
// (nType==3) field int32+0x720 memilih offset z 0.1
// (nilai 5/0x16) vs 0.5 (lainnya); non-ped tidak kena
// offset walau field+0x720 bernilai pemicu. Itu A/B
// langsung jujur atas fixture, bukan gate: kedua cabang
// posisi dan ketiga cabang offset terjangkau penuh.
// Sink/global wajib Run diganti perekam/dialihkan lewat
// slot GOT di kedua DSO (nama mangled ledger + awalan
// "rev_" untuk sisi rev). Setup per case hanya mematch
// sink/global mask case itu; case GetLookAtPositionOnTarget
// tidak menuntut slot GOT apa pun karena badannya memang
// tanpa sink/global. Klaim hanya simbol yang dipanggil
// literal pada cabang pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-102 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
// CFont render/print di luar wave102, deflate/trees,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/clouds/fluff, baintogl/
// basprigl, RQES2Texture/Shader, C3dMarkers sebagai
// klaim, im3dpipe sebagai klaim, CustomBuilding di luar
// wave100, RwRenderState sebagai klaim, OpenGLLights,
// CShadowCamera/RealTimeShadow/specialfx sebagai klaim,
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// CarPlate/Grass/BreakObject/CCollision/FileMgrInit di
// luar wave99, CAEAudioHardware sebagai klaim, p2core,
// ProcObjects, MP3Bank, AEStream sebagai klaim, ColStore/
// IplStore, Shopping, CRope/CRopes, CAEPedSpeech,
// CPlayerInfo, Fire/Projectile/Coronas sebagai klaim,
// Main/Entity/Renderer/World sebagai klaim, PedModelInfo/
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Vehicle/Audio/Radio, LoadPathSplines,
// CWeapon/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc, CGridRef::
// Init, CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, gate/skeleton kecil wave61-102,
// dtor 4/8-byte + D0/gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/
// CShadows render hidup, callback traversal Ped/Models
// lain, CHandObject D0 di luar wave101). Yang setara/lebih
// murah dari kantong ini ditolak per simbol:
// CCustomBuildingRenderer Initialise/Shutdown (gate
// delegasi CustomBuilding), MenuScreen dtor+OnBack
// (dtor/MobileMenu), CTaskComplexProstituteSolicit hanya
// dtor duplikat, CProjectile ctor/D0 (dtor/Projectile),
// RenderQueue (RQ), CPlayerSkin Shutdown skeleton +
// RenderFrontendSkinEdit trap clump, CAEStreamThread
// (AEStream), CCheat, OALSource/OALBuffer (OpenAL state),
// TextureDatabaseEntry, ES2Texture, CAEStaticChannel
// (AE), CPlantColEntEntry (PlantMgr),
// CTaskComplexPlayHandSignalAnim hanya dtor,
// ProcObjectMan_c (dinilai di atas, kandidat berikutnya).
// Penolakan "CIdleCam/Camera" sebagai keluarga gugur hanya
// per simbol dengan alasan di atas; sisa CCamera/CCam
// besar tetap di daftar hindari. CCredits::RenderCredits
// 24804 tetap jauh lebih mahal per simbol -- kandidat
// berikutnya nilai ulang ProcObjectMan_c 5/1280 per simbol
// sebelum CCredits.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// ProcessSlerp perekam menulis *rotX/*rotZ preset dan
// mengembalikan t preset; ProcessTargetSelection perekam
// hanya mencatat, kecuali skrip mutasi yang dinyatakan di
// atas (mengubah +0x30/+0x90 instance + timer fabrikasi
// untuk membuktikan urutan baca/hitung badan);
// ProcessFOVZoom/FinaliseIdleCamera perekam hanya mencatat
// argumen persis (this ditag identitas fixture). Tidak ada
// kamera/pad/target/hand-shaker hidup: semua yang disentuh
// badan adalah log perekam + instance/entity/matrix/timer
// fabrikasi. Perilaku di seberang sink (isi
// ProcessTargetSelection/ProcessSlerp/ProcessFOVZoom/
// FinaliseIdleCamera asli, termasuk CHandShaker di dalam
// Finalise) bukan badan kedua fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op tidak lulus diam-diam.
// Cabang yang sengaja tidak dibandingkan: target null di
// GetLookAtPositionOnTarget (deref tanpa cek di kedua sisi,
// TERAMATI di source), shakeBuildUpTime nol dengan elapsed
// negatif (pembagian nol), timer uint32 yang cast float-nya
// kehilangan presisi di atas 2^24.
//
// Klaim file ini: 2 simbol, 2 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.435 baris / 1.411 nama unik; sesudah
// file ini 1.433 baris / 1.409 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w103_idle_run   CIdleCam::Run 0x4B1A94
//   w103_idle_look  CIdleCam::GetLookAtPositionOnTarget
//                   0x4B1C80
//
// Cakupan cabang:
// - Run: shake clamp elapsed>buildup, rasio
//   elapsed<buildup, elapsed nol, elapsed negatif (shake
//   negatif), batas elapsed==buildup, buildup NaN
//   (perbandingan false -> clamp), mutasi perekam
//   membuktikan now dibaca sebelum dispatch dan elapsed
//   dihitung sesudahnya; slerpTime=t preset tiap skrip.
// - Look: non-ped matrix/transform tanpa offset z walau
//   field pemicu, ped field 5/0x16 offset 0.1, ped field
//   lain/0 offset 0.5, bit status m_info tidak mengacaukan
//   nType, entity/instance tak berubah.
//
// Kalau slot GOT sink/global wajib Run mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat), setup case Run gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO dan
// nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave103 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char idle[0xA8];
    alignas(16) unsigned char entity[0x800];
    alignas(16) unsigned char matrix[0x50];
    uint32_t timer;
    float look[3];
};
Fixture g_fix[2];
int g_side = 0;

float g_slerpRet = 0.25f;
float g_rotX = 0.5f;
float g_rotZ = -1.5f;
bool g_mutateTarget = false;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.idle) return "idle";
    if (p == F.entity) return "entity";
    if (p == F.matrix) return "matrix";
    return "other";
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
void rec_TargetSelection(void* self) {
    out("CIdleCam::ProcessTargetSelection[sink](" + tagPtr(self) +
        ")");
    if (g_mutateTarget) {
        // Model mutasi eksplisit: buktikan `now` dibaca
        // sebelum dispatch ini dan elapsed dihitung dari
        // field sesudah dispatch.
        wr<float>(self, 0x30, 7000.0f);
        wr<float>(self, 0x90, 6000.0f);
        g_fix[g_side].timer = 99999;
    }
}
float rec_ProcessSlerp(void* self, float* rotX, float* rotZ) {
    out("CIdleCam::ProcessSlerp[sink](" + tagPtr(self) + ")->" +
        fnum(g_slerpRet));
    *rotX = g_rotX;
    *rotZ = g_rotZ;
    return g_slerpRet;
}
void rec_FOVZoom(void* self, float t) {
    out("CIdleCam::ProcessFOVZoom[sink](" + tagPtr(self) + "," +
        fnum(t) + ")");
}
void rec_Finalise(void* self, float rotX, float rotZ, float shake) {
    out("CIdleCam::FinaliseIdleCamera[sink](" + tagPtr(self) + "," +
        fnum(rotX) + "," + fnum(rotZ) + "," + fnum(shake) + ")");
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    std::memset(F.idle, 0xA5, sizeof F.idle);
    std::memset(F.entity, 0xA5, sizeof F.entity);
    std::memset(F.matrix, 0xA5, sizeof F.matrix);
    F.timer = 10000;
    wr<float>(F.idle, 0x28, -7.0f);   // slerpTime sentinel
    wr<float>(F.idle, 0x30, 4000.0f); // timeIdleCamStarted
    wr<float>(F.idle, 0x90, 3000.0f); // shakeBuildUpTime
    wr<float>(F.entity, 0x08, 1.5f);  // m_transform.m_translate
    wr<float>(F.entity, 0x0C, -2.5f);
    wr<float>(F.entity, 0x10, 3.5f);
    wr<void*>(F.entity, 0x18, nullptr); // m_pMat
    F.entity[0x5A] = 0xFA; // m_info: status 31, nType 2 vehicle
    wr<int32_t>(F.entity, 0x720, 5);
    wr<float>(F.matrix, 0x30, 10.0f); // tx
    wr<float>(F.matrix, 0x34, 20.0f); // ty
    wr<float>(F.matrix, 0x38, 30.0f); // tz
    F.look[0] = F.look[1] = F.look[2] = -99.0f;
    g_slerpRet = 0.25f;
    g_rotX = 0.5f;
    g_rotZ = -1.5f;
    g_mutateTarget = false;
}
void dumpRun() {
    Fixture& F = g_fix[g_side];
    out("state slerpTime=" + fnum(rd<float>(F.idle, 0x28)) +
        " started=" + fnum(rd<float>(F.idle, 0x30)) +
        " buildup=" + fnum(rd<float>(F.idle, 0x90)) +
        " timer=" + num(F.timer));
}
void dumpLook() {
    Fixture& F = g_fix[g_side];
    out("state look=" + fnum(F.look[0]) + "," + fnum(F.look[1]) +
        "," + fnum(F.look[2]) +
        " info=" + num(F.entity[0x5A]) +
        " field720=" + num(rd<int32_t>(F.entity, 0x720)) +
        " slerpTime=" + fnum(rd<float>(F.idle, 0x28)));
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
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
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
                    reinterpret_cast<void**>(base + rel->r_offset));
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
    ~Sides() { for (auto& p : patches) p.restore(); }
};

constexpr uint32_t kM_run = 1u << 0;
constexpr uint32_t kM_look = 1u << 1;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN8CIdleCam22ProcessTargetSelectionEv",
     reinterpret_cast<void*>(&rec_TargetSelection), kM_run},
    {"_ZN8CIdleCam12ProcessSlerpEPfS0_",
     reinterpret_cast<void*>(&rec_ProcessSlerp), kM_run},
    {"_ZN8CIdleCam14ProcessFOVZoomEf",
     reinterpret_cast<void*>(&rec_FOVZoom), kM_run},
    {"_ZN8CIdleCam18FinaliseIdleCameraEfff",
     reinterpret_cast<void*>(&rec_Finalise), kM_run},
};

struct Fns {
    void* fn[2][2];
};
const char* const kClaimNames[2] = {
    "_ZN8CIdleCam3RunEv",
    "_ZN8CIdleCam25GetLookAtPositionOnTargetEP7CEntityP7CVector",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 2; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchName = [&](int side, const char* name, void* value,
                         bool& found) {
        if (!name) return;
        if (side)
            patchSlots(side, std::string("rev_") + name, value,
                       found);
        patchSlots(side, name, value, found);
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            patchName(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w103 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        if (want & kM_run) {
            bool found = false;
            patchName(side, "_ZN6CTimer22m_snTimeInMillisecondsE",
                      (void*)&F.timer, found);
            c.check(found,
                    (std::string("w103 slot GOT data ") +
                     (side ? "rev " : "orig ") +
                     "_ZN6CTimer22m_snTimeInMillisecondsE")
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w103 GOT patch sink+global CIdleCam");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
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

} // namespace wave103

// ------------------------------------------------------------- cases
DT_TEST(wave103, w103_idle_run, "_ZN8CIdleCam3RunEv") {
    using namespace wave103;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_run)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].idle);
        dumpRun();
    };
    const char* head =
        "CIdleCam::ProcessTargetSelection[sink](idle)\n"
        "CIdleCam::ProcessSlerp[sink](idle)->";
    script(c,
           {std::string(head) + "0.250000\n"
            "CIdleCam::ProcessFOVZoom[sink](idle,0.250000)\n"
            "CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,1.000000)",
            "state slerpTime=0.250000 started=4000.000000 "
            "buildup=3000.000000 timer=10000"},
           {"-1.500000,0.500000", "slerpTime=-7"},
           "w103 run shake clamp elapsed besar",
           [&](int side) { call(side); });
    script(c,
           {"CIdleCam::ProcessFOVZoom[sink](idle,0.750000)",
            "CIdleCam::FinaliseIdleCamera[sink](idle,-0.250000,"
            "2.500000,0.500000)",
            "state slerpTime=0.750000"},
           {"2.500000,1.000000"}, "w103 run shake rasio",
           [&](int side) {
               g_fix[side].timer = 5500;
               g_slerpRet = 0.75f;
               g_rotX = -0.25f;
               g_rotZ = 2.5f;
               call(side);
           });
    script(c,
           {"CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,0.000000)",
            "state slerpTime=0.000000"},
           {"-1.500000,1.000000"}, "w103 run elapsed nol",
           [&](int side) {
               g_fix[side].timer = 4000;
               g_slerpRet = 0.0f;
               call(side);
           });
    script(c,
           {"CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,-1.000000)",
            "state slerpTime=1.000000"},
           {"-1.500000,1.000000)"}, "w103 run elapsed negatif",
           [&](int side) {
               g_fix[side].timer = 1000;
               g_slerpRet = 1.0f;
               call(side);
           });
    script(c,
           {"CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,1.000000)"},
           {"-1.500000,0.500000"}, "w103 run batas elapsed buildup",
           [&](int side) {
               g_fix[side].timer = 7000;
               call(side);
           });
    script(c,
           {"CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,1.000000)",
            "buildup=nan"},
           {"-1.500000,0.500000"}, "w103 run buildup nan clamp",
           [&](int side) {
               wr<float>(g_fix[side].idle, 0x90,
                         std::numeric_limits<float>::quiet_NaN());
               call(side);
           });
    script(c,
           {"CIdleCam::FinaliseIdleCamera[sink](idle,0.500000,"
            "-1.500000,0.500000)",
            "state slerpTime=0.250000 started=7000.000000 "
            "buildup=6000.000000 timer=99999"},
           {"-1.500000,1.000000"},
           "w103 run mutasi perekam urutan baca hitung",
           [&](int side) {
               g_mutateTarget = true;
               call(side);
           });
}

DT_TEST(wave103, w103_idle_look,
        "_ZN8CIdleCam25GetLookAtPositionOnTargetEP7CEntityP7CVector") {
    using namespace wave103;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_look)) return;
    using Fn = void (*)(void*, void*, float*);
    auto call = [&](int side) {
        Fixture& F = g_fix[side];
        reinterpret_cast<Fn>(f.fn[1][side])(F.idle, F.entity, F.look);
        dumpLook();
    };
    auto seedPed = [&](int side, int32_t field, bool withMatrix) {
        Fixture& F = g_fix[side];
        F.entity[0x5A] = 0x23; // status 4, nType 3 ped
        wr<int32_t>(F.entity, 0x720, field);
        wr<void*>(F.entity, 0x18,
                  withMatrix ? (void*)F.matrix : nullptr);
    };
    script(c,
           {"state look=1.500000,-2.500000,3.500000 info=250 "
            "field720=5 slerpTime=-7.000000"},
           {"3.600000", "4.000000", "10.000000"},
           "w103 look nonped transform tanpa offset",
           [&](int side) { call(side); });
    script(c,
           {"state look=10.000000,20.000000,30.000000"},
           {"30.100000", "30.500000", "1.500000"},
           "w103 look nonped matrix tanpa offset",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.entity[0x5A] = 0xF9; // status 31, nType 1
               wr<int32_t>(F.entity, 0x720, 0x16);
               wr<void*>(F.entity, 0x18, (void*)F.matrix);
               call(side);
           });
    script(c,
           {"state look=10.000000,20.000000,30.100000 info=35 "
            "field720=5"},
           {"30.500000", "1.500000"},
           "w103 look ped field5 matrix offset 0.1",
           [&](int side) {
               seedPed(side, 5, true);
               call(side);
           });
    script(c,
           {"state look=1.500000,-2.500000,3.600000 info=35 "
            "field720=22"},
           {"4.000000", "10.000000"},
           "w103 look ped field16 transform offset 0.1",
           [&](int side) {
               seedPed(side, 0x16, false);
               call(side);
           });
    script(c,
           {"state look=10.000000,20.000000,30.500000 info=35 "
            "field720=7"},
           {"30.100000"}, "w103 look ped field lain offset 0.5",
           [&](int side) {
               seedPed(side, 7, true);
               call(side);
           });
    script(c,
           {"state look=1.500000,-2.500000,4.000000 info=35 "
            "field720=0"},
           {"3.600000", "10.000000"},
           "w103 look ped field nol offset 0.5",
           [&](int side) {
               seedPed(side, 0, false);
               call(side);
           });
}
