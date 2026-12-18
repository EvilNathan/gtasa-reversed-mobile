// Differential A/B wave 63: upgrade parsial gelombang 33 --
// cluster World/Streaming sisa kecil lintas slice (8 simbol,
// 624 byte: CEscalators::Update, CMovingThings::Update,
// CPlayerSkin::Initialise, CCheckpoints::Render,
// CSprite2d::SetTexture(char*,char*), CCredits::Render,
// CCredits::Update, CWaterCannons::Render).
// HEAD b62b6cb (wave62), verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/02-world-interior.md
// memberi CEscalators::Update delegasi aArray[32] bUsed;
// 05-world-markers-fx.md memberi CMovingThings::Update
// (gate PlaneTrails + escalator/corona hidup),
// CCheckpoints::Render + CWaterCannons::Render (loop
// m_bIsUsed/ID + tail render-state, semua tak terpakai =
// lemah); 03-world-postfx-sprite.md memberi
// CSprite2d::SetTexture(char*,char*) P (RwTextureRead butuh
// texture dict/TXD), CCredits::Render/Update P (gate +
// RenderCredits/widget touch hidup), CPlayerSkin::
// Initialise P (AddTxdSlot/Create/AddRef fake TXD pool).
// Alasan itu gugur dengan perekam GOT pola wave37-62: 12
// sink diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk
// sisi rev; semua slot yang ditemukan dipatch), dan 7
// global data (CEscalators::aArray, CPlayerSkin::m_txdSlot,
// CCredits::bCreditsGoing, gMobileMenu, printingCredits,
// CWaterCannons::aCannons, CCheckpoints::m_aCheckPtArray)
// dialihkan lewat slot GOT-nya ke storage fabrikasi per
// sisi. Setup per case hanya mematch sink/global mask case
// itu, jadi slot yang hilang hanya menggagalkan case
// terkait. Tidak ada TXD/texture/widget/menu/escalator/
// checkpoint/cannon hidup: semua yang disentuh badan adalah
// log perekam + storage fabrikasi (escalators 32x0x208
// bUsed+0x80/bActive+0x81, menu 0x40 numEntries+0x24/
// pending+0x30, sprite mpTexture+0, cannons 3x0x3F8 ID+0,
// checkpoints 32x0x38 m_bIsUsed+0x02). Semantik perekam
// yang memutasi dinyatakan eksplisit: CSprite2d::Delete
// mengosongkan mpTexture (efek Delete sungguhan pada
// fixture), CCredits::RenderCredits menulis
// printingCredits=9 (membuktikan badan mengosongkannya
// sesudah sink), AddTxdSlot/IsReleased/RwTextureRead
// mengembalikan queue preset. Perekam lain hanya mencatat.
// Perilaku di seberang sink (isi CEscalator/CPlaneTrails/
// CCheckpoint/CWaterCannon sesudah Update/Render sungguhan,
// TXD pool sungguhan, texture dict sungguhan, isi
// RenderCredits, state touch sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-62 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate, png_image,
// mpg123, OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init,
// loader Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle besar, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, DoFade/AppEvent/Pump/TemporaryFPS,
// MaterialUpdateUVAnimCB, LoadPedStats, CloseFile gate,
// SurfaceInfos/UserDisplay/FileMgrInit/PedStatsInit,
// GetNearestDistance, SetupLighting, LoadIniFile/
// PlaceNameProcess mahal. (RwRenderStateSet di sini hanya
// sink perekam CCheckpoints::Render, bukan klaim cluster
// RwRenderState.) Di pool World/Streaming yang sama juga
// ditolak yang lebih murah dari cluster ini:
// CMovingThings::Render_BeforeClouds 4 (tail skeleton),
// CPostEffects/CShadowCamera/CStreaming/CRealTimeShadow
// 4-48 (daftar hindari), CPlayerSkin::Shutdown 16 +
// CSkidmarks::Shutdown 40 (satu sink tanpa cabang
// pembentuk, skeleton/gate), RemoveRefsForAtomic 16
// (specialfx), InteriorGroup/Interior/CarPlate/CGlass/
// CMirrors/CClouds/Roadsign 48-92 (daftar hindari),
// ShCamStdClumpRender*CB 68/72 (CShadowCamera),
// C3dMarker::DeleteMarkerObject 68 (keluarga C3dMarkers).
// Pembanding termurah dinilai ulang dari ledger: subset 8
// simbol terkecil per class (>=8 sisa, tanpa D0, di luar
// daftar hindari) berikutnya tetap CAERadioTrackManager
// 8/5.212 -- semua class di antaranya daftar hindari.
// Preseden wave50/59/60/61/62 menggabungkan cluster kecil
// satu subsistem: sisa parsial World/Streaming di luar
// yang ditolak di atas adalah cluster ini 8/624
// (64+68+68+72+84+88+88+92), jauh di bawah
// CAERadioTrackManager.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.745 baris / 1.721 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.737 baris / 1.713 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w63_esc_update     CEscalators::Update 0x6CA494
//   w63_moving_update  CMovingThings::Update 0x6CA130
//   w63_skin_init      CPlayerSkin::Initialise 0x6D5970
//   w63_checkpoint_render CCheckpoints::Render 0x6E5A30
//   w63_sprite_settexture CSprite2d::SetTexture 0x6ECE54
//   w63_credits_render CCredits::Render 0x54796C
//   w63_credits_update CCredits::Update 0x6C85E4
//   w63_cannon_render  CWaterCannons::Render 0x6F054C
//
// Cakupan cabang:
// - CEscalators::Update: slot bUsed 0/1/31 -> CEscalator::
//   Update per slot urut stride 0x208; bActive dibalik
//   (used+inactive dipanggil, unused+active tidak: gate
//   bUsed bukan bActive); tak ada yang used -> tanpa sink;
//   semua 32 used -> 32 panggilan urut.
// - CMovingThings::Update: CPlaneTrails::Update dulu, lalu
//   loop escalator bUsed yang sama (slot 2/30); tak ada
//   yang used -> hanya PlaneTrails.
// - CPlayerSkin::Initialise: AddTxdSlot("skin","player",0)
//   -> slot queue disimpan m_txdSlot (uint32), Create(slot),
//   AddRef(slot dibaca balik int32); slot 7, -3 (tersimpan
//   4294967293, Create/AddRef tetap -3), 0.
// - CCheckpoints::Render: m_bIsUsed slot 0/5/31 ->
//   CCheckpoint::Render urut stride 0x38, lalu tail
//   RwRenderStateSet(20,2); tak ada yang used -> hanya
//   tail render-state.
// - CSprite2d::SetTexture: Delete selalu dulu (mp lama
//   dikosongkan perekam); name+mask -> RwTextureRead
//   hasilnya mpTexture; name null / mask null / keduanya
//   null -> tanpa read, mp null; read mengembalikan null
//   -> mp null.
// - CCredits::Render: bCreditsGoing + menu bersih
//   (numEntries 0, pending null) -> printingCredits=1,
//   RenderCredits (perekam melihat 1, menulis 9),
//   printingCredits=0; going 0 / numEntries!=0 / pending
//   non-null -> tanpa sink, printing preset utuh.
// - CCredits::Update: going + menu bersih + IsReleased(41,
//   null,2) true -> bCreditsGoing=0; released false ->
//   tetap 1; going 0 / numEntries!=0 / pending non-null
//   -> IsReleased tidak dipanggil (short-circuit).
// - CWaterCannons::Render: ID slot 0/2 nonzero -> Render
//   urut stride 0x3F8, slot ID 0 dilewati; semua ID 0 ->
//   tanpa sink; semua nonzero (termasuk 0xFFFFFFFF) -> 3
//   panggilan.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-12 sink + 7 global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave63 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kEscStride = 0x208,    // CEscalator
    kEscUsed = 0x80,       // CEscalator::bUsed
    kEscActive = 0x81,     // CEscalator::bActive
    kMenuEntries = 0x24,   // gMobileMenu screenStack.numEntries
    kMenuPending = 0x30,   // gMobileMenu pendingScreen
    kSpriteTexture = 0x00, // CSprite2d::mpTexture
    kCannonStride = 0x3F8, // CWaterCannon
    kCannonId = 0x00,      // CWaterCannon::ID
    kCpStride = 0x38,      // CCheckpoint
    kCpUsed = 0x02,        // CCheckpoint::m_bIsUsed
};

struct Fixture {
    alignas(16) unsigned char escalators[32 * 0x208];
    alignas(16) unsigned char menu[0x40];
    alignas(16) unsigned char sprite[0x10];
    alignas(16) unsigned char oldTexture[0x40];
    alignas(16) unsigned char texture[0x40];
    alignas(16) unsigned char cannons[3 * 0x3F8];
    alignas(16) unsigned char checkpoints[32 * 0x38];
    uint32_t txdSlot = 0;
    uint8_t creditsGoing = 0;
    uint8_t printing = 0;
};
Fixture g_fix[2];
int g_side = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.escalators, sizeof F.escalators, "ESCALATORS"},
        {F.menu, sizeof F.menu, "MENU"},
        {F.sprite, sizeof F.sprite, "SPRITE"},
        {F.oldTexture, sizeof F.oldTexture, "OLDTEXTURE"},
        {F.texture, sizeof F.texture, "TEXTURE"},
        {F.cannons, sizeof F.cannons, "CANNONS"},
        {F.checkpoints, sizeof F.checkpoints, "CHECKPOINTS"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "+0x%zx", sub);
            t += buf;
        }
        return t;
    }
    return "BADPTR";
}
std::string tagStr(const char* s) {
    if (!s) return "null";
    return std::string("\"") + s + "\"";
}
std::string tagIndex(const void* p, const unsigned char* base,
                     size_t stride, size_t count,
                     const char* prefix) {
    const unsigned char* q = static_cast<const unsigned char*>(p);
    if (q >= base && q < base + stride * count &&
        (q - base) % stride == 0)
        return prefix + num((long long)((q - base) / stride));
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<long long> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<long long> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue slot;     // AddTxdSlot return
    Queue released; // IsReleased return
    Queue texPick;  // 0=null, 1=TEXTURE
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}

// ---------------------------------------------------------- perekam
void rec_EscalatorUpdate(void* self) {
    Fixture& F = g_fix[g_side];
    out("CEscalator::Update(" +
        tagIndex(self, F.escalators, kEscStride, 32, "esc") + ")");
}
void rec_PlaneTrailsUpdate() { out("CPlaneTrails::Update()"); }
int32_t rec_AddTxdSlot(const char* name, const char* db, bool b) {
    std::string mark;
    long long ret = g_pre.slot.next(0, mark);
    out("CTxdStore::AddTxdSlot(" + tagStr(name) + "," + tagStr(db) +
        "," + num(b) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void rec_TxdCreate(int32_t slot) {
    out("CTxdStore::Create(" + num(slot) + ")");
}
void rec_TxdAddRef(int32_t slot) {
    out("CTxdStore::AddRef(" + num(slot) + ")");
}
void rec_CheckpointRender(void* self) {
    Fixture& F = g_fix[g_side];
    out("CCheckpoint::Render(" +
        tagIndex(self, F.checkpoints, kCpStride, 32, "cp") + ")");
}
int32_t rec_RenderStateSet(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," +
        num((long long)reinterpret_cast<intptr_t>(value)) + ")->1");
    return 1;
}
void rec_SpriteDelete(void* self) {
    void* mp = rd<void*>(self, kSpriteTexture);
    wr<void*>(self, kSpriteTexture, nullptr);
    out("CSprite2d::Delete(" + tagPtr(self) +
        ",mp=" + tagPtr(mp) + ")->mp=null");
}
void* rec_TextureRead(const char* name, const char* mask) {
    std::string mark;
    long long pick = g_pre.texPick.next(0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].texture : nullptr;
    out("RwTextureRead(" + tagStr(name) + "," + tagStr(mask) +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_RenderCredits() {
    Fixture& F = g_fix[g_side];
    out("CCredits::RenderCredits(printing=" + num(F.printing) + ")");
    F.printing = 9;
}
bool rec_IsReleased(int32_t id, void* coords, int32_t priority) {
    std::string mark;
    long long ret = g_pre.released.next(0, mark);
    out("CTouchInterface::IsReleased(" + num(id) + "," +
        tagPtr(coords) + "," + num(priority) + ")->" + num(ret) +
        mark);
    return ret != 0;
}
void rec_CannonRender(void* self) {
    Fixture& F = g_fix[g_side];
    out("CWaterCannon::Render(" +
        tagIndex(self, F.cannons, kCannonStride, 3, "cannon") + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 32; ++i) {
        wr<uint8_t>(F.escalators, i * kEscStride + kEscUsed, 0);
        wr<uint8_t>(F.escalators, i * kEscStride + kEscActive, 0);
        wr<uint8_t>(F.checkpoints, i * kCpStride + kCpUsed, 0);
    }
    wr<int32_t>(F.menu, kMenuEntries, 0);
    wr<void*>(F.menu, kMenuPending, nullptr);
    wr<void*>(F.sprite, kSpriteTexture, F.oldTexture);
    for (int i = 0; i < 3; ++i)
        wr<uint32_t>(F.cannons, i * kCannonStride + kCannonId, 0);
    F.txdSlot = 999;
    F.creditsGoing = 0;
    F.printing = 7;
}

// ------------------------------------------------------- GOT perekam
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

constexpr uint32_t kM_esc = 1u << 0;
constexpr uint32_t kM_moving = 1u << 1;
constexpr uint32_t kM_skin = 1u << 2;
constexpr uint32_t kM_checkpoint = 1u << 3;
constexpr uint32_t kM_sprite = 1u << 4;
constexpr uint32_t kM_creditsRender = 1u << 5;
constexpr uint32_t kM_creditsUpdate = 1u << 6;
constexpr uint32_t kM_cannon = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN10CEscalator6UpdateEv",
     reinterpret_cast<void*>(&rec_EscalatorUpdate),
     kM_esc | kM_moving},
    {"_ZN12CPlaneTrails6UpdateEv",
     reinterpret_cast<void*>(&rec_PlaneTrailsUpdate), kM_moving},
    {"_ZN9CTxdStore10AddTxdSlotEPKcS1_b",
     reinterpret_cast<void*>(&rec_AddTxdSlot), kM_skin},
    {"_ZN9CTxdStore6CreateEi",
     reinterpret_cast<void*>(&rec_TxdCreate), kM_skin},
    {"_ZN9CTxdStore6AddRefEi",
     reinterpret_cast<void*>(&rec_TxdAddRef), kM_skin},
    {"_ZN11CCheckpoint6RenderEv",
     reinterpret_cast<void*>(&rec_CheckpointRender), kM_checkpoint},
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_checkpoint},
    {"_ZN9CSprite2d6DeleteEv",
     reinterpret_cast<void*>(&rec_SpriteDelete), kM_sprite},
    {"_Z13RwTextureReadPKcS0_",
     reinterpret_cast<void*>(&rec_TextureRead), kM_sprite},
    {"_ZN8CCredits13RenderCreditsEv",
     reinterpret_cast<void*>(&rec_RenderCredits), kM_creditsRender},
    {"_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
     reinterpret_cast<void*>(&rec_IsReleased), kM_creditsUpdate},
    {"_ZN12CWaterCannon6RenderEv",
     reinterpret_cast<void*>(&rec_CannonRender), kM_cannon},
};

struct DataSlot {
    const char* name;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"_ZN11CEscalators6aArrayE",
     {g_fix[0].escalators, g_fix[1].escalators},
     kM_esc | kM_moving},
    {"_ZN11CPlayerSkin9m_txdSlotE",
     {&g_fix[0].txdSlot, &g_fix[1].txdSlot}, kM_skin},
    {"_ZN8CCredits13bCreditsGoingE",
     {&g_fix[0].creditsGoing, &g_fix[1].creditsGoing},
     kM_creditsRender | kM_creditsUpdate},
    {"gMobileMenu", {g_fix[0].menu, g_fix[1].menu},
     kM_creditsRender | kM_creditsUpdate},
    {"printingCredits",
     {&g_fix[0].printing, &g_fix[1].printing}, kM_creditsRender},
    {"_ZN13CWaterCannons8aCannonsE",
     {g_fix[0].cannons, g_fix[1].cannons}, kM_cannon},
    {"_ZN12CCheckpoints14m_aCheckPtArrayE",
     {g_fix[0].checkpoints, g_fix[1].checkpoints}, kM_checkpoint},
};

using VoidFn = void (*)();
using SpriteFn = void (*)(void*, char*, char*);
struct Fns {
    VoidFn escUpdate[2];
    VoidFn movingUpdate[2];
    VoidFn skinInit[2];
    VoidFn checkpointRender[2];
    SpriteFn spriteSetTexture[2];
    VoidFn creditsRender[2];
    VoidFn creditsUpdate[2];
    VoidFn cannonRender[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN11CEscalators6UpdateEv", f.escUpdate[0],
                f.escUpdate[1]) ||
        !c.pair("_ZN13CMovingThings6UpdateEv", f.movingUpdate[0],
                f.movingUpdate[1]) ||
        !c.pair("_ZN11CPlayerSkin10InitialiseEv", f.skinInit[0],
                f.skinInit[1]) ||
        !c.pair("_ZN12CCheckpoints6RenderEv",
                f.checkpointRender[0], f.checkpointRender[1]) ||
        !c.pair("_ZN9CSprite2d10SetTextureEPcS0_",
                f.spriteSetTexture[0], f.spriteSetTexture[1]) ||
        !c.pair("_ZN8CCredits6RenderEv", f.creditsRender[0],
                f.creditsRender[1]) ||
        !c.pair("_ZN8CCredits6UpdateEv", f.creditsUpdate[0],
                f.creditsUpdate[1]) ||
        !c.pair("_ZN13CWaterCannons6RenderEv", f.cannonRender[0],
                f.cannonRender[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.escUpdate[side]);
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
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found, (std::string("w63 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name)
                               .c_str());
            if (!found) ok = false;
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.name,
                           d.value[side], found);
            patchSlots(side, d.name, d.value[side], found);
            c.check(found, (std::string("w63 slot GOT data ") +
                            (side ? "rev " : "orig ") + d.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w63 GOT patch sink+global world sisa");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            F&& fn) {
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

void setEscUsed(int side, int idx, uint8_t used, uint8_t active) {
    Fixture& F = g_fix[side];
    wr<uint8_t>(F.escalators, idx * kEscStride + kEscUsed, used);
    wr<uint8_t>(F.escalators, idx * kEscStride + kEscActive, active);
}
std::string escState(int side) {
    Fixture& F = g_fix[side];
    int used = 0;
    for (int i = 0; i < 32; ++i)
        if (F.escalators[i * kEscStride + kEscUsed]) ++used;
    return "state(escUsed=" + num(used) + ")";
}
std::string creditsState(int side) {
    Fixture& F = g_fix[side];
    return "state(going=" + num(F.creditsGoing) +
           ",printing=" + num(F.printing) + ")";
}

} // namespace wave63

// ------------------------------------------------------------- cases
DT_TEST(wave63, w63_esc_update, "_ZN11CEscalators6UpdateEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_esc)) return;
    script(c,
           {"CEscalator::Update(esc0)\nCEscalator::Update(esc1)\n"
            "CEscalator::Update(esc31)",
            "state(escUsed=3)"},
           {"esc2", "esc30"}, "w63 esc gate bUsed bukan bActive",
           [&](int side) {
               setEscUsed(side, 0, 1, 0);
               setEscUsed(side, 1, 1, 1);
               setEscUsed(side, 2, 0, 1);
               setEscUsed(side, 30, 0, 1);
               setEscUsed(side, 31, 1, 0);
               f.escUpdate[side]();
               out(escState(side));
           });
    script(c, {"state(escUsed=0)"}, {"CEscalator::Update"},
           "w63 esc tak ada yang used", [&](int side) {
               setEscUsed(side, 7, 0, 1);
               f.escUpdate[side]();
               out(escState(side));
           });
    script(c,
           {"CEscalator::Update(esc17)",
            "CEscalator::Update(esc31)", "state(escUsed=32)"},
           {}, "w63 esc semua used", [&](int side) {
               for (int i = 0; i < 32; ++i)
                   setEscUsed(side, i, 1, 0);
               f.escUpdate[side]();
               out(escState(side));
           });
}

DT_TEST(wave63, w63_moving_update, "_ZN13CMovingThings6UpdateEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_moving)) return;
    script(c,
           {"CPlaneTrails::Update()\nCEscalator::Update(esc2)\n"
            "CEscalator::Update(esc30)"},
           {"esc0", "esc31"}, "w63 moving trails lalu escalator",
           [&](int side) {
               setEscUsed(side, 0, 0, 1);
               setEscUsed(side, 2, 1, 0);
               setEscUsed(side, 30, 1, 1);
               setEscUsed(side, 31, 0, 1);
               f.movingUpdate[side]();
               out(escState(side));
           });
    script(c, {"CPlaneTrails::Update()", "state(escUsed=0)"},
           {"CEscalator::Update"}, "w63 moving hanya trails",
           [&](int side) {
               f.movingUpdate[side]();
               out(escState(side));
           });
}

DT_TEST(wave63, w63_skin_init, "_ZN11CPlayerSkin10InitialiseEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_skin)) return;
    script(c,
           {"CTxdStore::AddTxdSlot(\"skin\",\"player\",0)->7\n"
            "CTxdStore::Create(7)\nCTxdStore::AddRef(7)",
            "state(txdSlot=7)"},
           {}, "w63 skin slot 7", [&](int side) {
               g_pre.slot.set({7});
               f.skinInit[side]();
               out("state(txdSlot=" + unum(g_fix[side].txdSlot) + ")");
           });
    script(c,
           {"CTxdStore::AddTxdSlot(\"skin\",\"player\",0)->-3\n"
            "CTxdStore::Create(-3)\nCTxdStore::AddRef(-3)",
            "state(txdSlot=4294967293)"},
           {}, "w63 skin slot negatif quirk", [&](int side) {
               g_pre.slot.set({-3});
               f.skinInit[side]();
               out("state(txdSlot=" + unum(g_fix[side].txdSlot) + ")");
           });
    script(c,
           {"CTxdStore::Create(0)", "state(txdSlot=0)"}, {},
           "w63 skin slot nol", [&](int side) {
               g_pre.slot.set({0});
               f.skinInit[side]();
               out("state(txdSlot=" + unum(g_fix[side].txdSlot) + ")");
           });
}

DT_TEST(wave63, w63_checkpoint_render,
        "_ZN12CCheckpoints6RenderEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_checkpoint)) return;
    auto setUsed = [&](int side, int idx) {
        wr<uint8_t>(g_fix[side].checkpoints,
                    idx * kCpStride + kCpUsed, 1);
    };
    script(c,
           {"CCheckpoint::Render(cp0)\nCCheckpoint::Render(cp5)\n"
            "CCheckpoint::Render(cp31)\nRwRenderStateSet(20,2)->1"},
           {"cp1", "cp30"}, "w63 checkpoint used+tail state",
           [&](int side) {
               setUsed(side, 0);
               setUsed(side, 5);
               setUsed(side, 31);
               f.checkpointRender[side]();
           });
    script(c, {"RwRenderStateSet(20,2)->1"},
           {"CCheckpoint::Render"}, "w63 checkpoint hanya tail",
           [&](int side) { f.checkpointRender[side](); });
    script(c,
           {"CCheckpoint::Render(cp17)",
            "CCheckpoint::Render(cp31)"},
           {}, "w63 checkpoint semua used", [&](int side) {
               for (int i = 0; i < 32; ++i) setUsed(side, i);
               f.checkpointRender[side]();
           });
}

DT_TEST(wave63, w63_sprite_settexture,
        "_ZN9CSprite2d10SetTextureEPcS0_") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sprite)) return;
    auto state = [&](int side) {
        out("state(mp=" +
            tagPtr(rd<void*>(g_fix[side].sprite, kSpriteTexture)) +
            ")");
    };
    script(c,
           {"CSprite2d::Delete(SPRITE,mp=OLDTEXTURE)->mp=null\n"
            "RwTextureRead(\"tex\",\"mask\")->TEXTURE",
            "state(mp=TEXTURE)"},
           {}, "w63 sprite name+mask", [&](int side) {
               g_pre.texPick.set({1});
               f.spriteSetTexture[side](
                   g_fix[side].sprite,
                   const_cast<char*>("tex"),
                   const_cast<char*>("mask"));
               state(side);
           });
    script(c,
           {"CSprite2d::Delete(SPRITE,mp=OLDTEXTURE)->mp=null",
            "state(mp=null)"},
           {"RwTextureRead"}, "w63 sprite name null",
           [&](int side) {
               f.spriteSetTexture[side](
                   g_fix[side].sprite, nullptr,
                   const_cast<char*>("mask"));
               state(side);
           });
    script(c, {"state(mp=null)"}, {"RwTextureRead"},
           "w63 sprite mask null", [&](int side) {
               f.spriteSetTexture[side](
                   g_fix[side].sprite,
                   const_cast<char*>("tex"), nullptr);
               state(side);
           });
    script(c,
           {"CSprite2d::Delete(SPRITE,mp=null)->mp=null",
            "state(mp=null)"},
           {"RwTextureRead"}, "w63 sprite keduanya null mp null",
           [&](int side) {
               wr<void*>(g_fix[side].sprite, kSpriteTexture,
                         nullptr);
               f.spriteSetTexture[side](g_fix[side].sprite,
                                        nullptr, nullptr);
               state(side);
           });
    script(c,
           {"RwTextureRead(\"tex\",\"mask\")->null",
            "state(mp=null)"},
           {}, "w63 sprite read null", [&](int side) {
               g_pre.texPick.set({0});
               f.spriteSetTexture[side](
                   g_fix[side].sprite,
                   const_cast<char*>("tex"),
                   const_cast<char*>("mask"));
               state(side);
           });
}

DT_TEST(wave63, w63_credits_render, "_ZN8CCredits6RenderEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_creditsRender)) return;
    script(c,
           {"CCredits::RenderCredits(printing=1)",
            "state(going=1,printing=0)"},
           {}, "w63 credits render jalan", [&](int side) {
               g_fix[side].creditsGoing = 1;
               f.creditsRender[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=0,printing=7)"}, {"RenderCredits"},
           "w63 credits render going 0", [&](int side) {
               f.creditsRender[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=1,printing=7)"}, {"RenderCredits"},
           "w63 credits render menu entries", [&](int side) {
               g_fix[side].creditsGoing = 1;
               wr<int32_t>(g_fix[side].menu, kMenuEntries, 2);
               f.creditsRender[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=1,printing=7)"}, {"RenderCredits"},
           "w63 credits render menu pending", [&](int side) {
               g_fix[side].creditsGoing = 1;
               wr<void*>(g_fix[side].menu, kMenuPending,
                         g_fix[side].menu);
               f.creditsRender[side]();
               out(creditsState(side));
           });
}

DT_TEST(wave63, w63_credits_update, "_ZN8CCredits6UpdateEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_creditsUpdate)) return;
    script(c,
           {"CTouchInterface::IsReleased(41,null,2)->1",
            "state(going=0,printing=7)"},
           {}, "w63 credits update released", [&](int side) {
               g_fix[side].creditsGoing = 1;
               g_pre.released.set({1});
               f.creditsUpdate[side]();
               out(creditsState(side));
           });
    script(c,
           {"CTouchInterface::IsReleased(41,null,2)->0",
            "state(going=1,printing=7)"},
           {}, "w63 credits update belum released",
           [&](int side) {
               g_fix[side].creditsGoing = 1;
               g_pre.released.set({0});
               f.creditsUpdate[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=0,printing=7)"}, {"IsReleased"},
           "w63 credits update going 0", [&](int side) {
               g_pre.released.set({1});
               f.creditsUpdate[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=1,printing=7)"}, {"IsReleased"},
           "w63 credits update menu entries", [&](int side) {
               g_fix[side].creditsGoing = 1;
               wr<int32_t>(g_fix[side].menu, kMenuEntries, -1);
               g_pre.released.set({1});
               f.creditsUpdate[side]();
               out(creditsState(side));
           });
    script(c, {"state(going=1,printing=7)"}, {"IsReleased"},
           "w63 credits update menu pending", [&](int side) {
               g_fix[side].creditsGoing = 1;
               wr<void*>(g_fix[side].menu, kMenuPending,
                         g_fix[side].menu);
               g_pre.released.set({1});
               f.creditsUpdate[side]();
               out(creditsState(side));
           });
}

DT_TEST(wave63, w63_cannon_render, "_ZN13CWaterCannons6RenderEv") {
    using namespace wave63;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_cannon)) return;
    auto setId = [&](int side, int idx, uint32_t id) {
        wr<uint32_t>(g_fix[side].cannons,
                     idx * kCannonStride + kCannonId, id);
    };
    script(c,
           {"CWaterCannon::Render(cannon0)\n"
            "CWaterCannon::Render(cannon2)"},
           {"cannon1"}, "w63 cannon ID campuran", [&](int side) {
               setId(side, 0, 5);
               setId(side, 1, 0);
               setId(side, 2, 9);
               f.cannonRender[side]();
           });
    script(c, {"state(cannonIds=0,0,0)"},
           {"CWaterCannon::Render"}, "w63 cannon semua ID nol",
           [&](int side) {
               f.cannonRender[side]();
               out("state(cannonIds=0,0,0)");
           });
    script(c,
           {"CWaterCannon::Render(cannon0)\n"
            "CWaterCannon::Render(cannon1)\n"
            "CWaterCannon::Render(cannon2)"},
           {}, "w63 cannon semua ID nonzero", [&](int side) {
               setId(side, 0, 1);
               setId(side, 1, 0xFFFFFFFFu);
               setId(side, 2, 3);
               f.cannonRender[side]();
           });
}
