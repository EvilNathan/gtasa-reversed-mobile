// Differential A/B wave 118: penilaian ulang per sink
// kandidat wave117 -- CAEPoliceScannerAudioEntity::
// LoadSlots 296 byte 0x47AD0C = 1 simbol, 296 byte,
// 1 badan, 1 case. Sink PLT perekam GOT kedua DSO,
// global statik scanner + AEAudioHardware dialihkan
// lewat slot GOT data ke fabrikasi per sisi. HEAD
// 422d90b (wave117), verified 12.636/18.265
// (69,18%), cases 15.275.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.389 baris / 1.365 nama unik /
// 898.004 byte, semuanya `reversed`; sesudah file
// ini 1.388 / 1.364 / 897.708, cases 15.275 ->
// 15.276. Rekonsiliasi: klaim DT_TEST menutup 16.876
// baris (12.636 verified + 4.240 reversed menunggu
// lulus perangkat); sesudah file ini 16.877
// (12.636 + 4.241). Simbol file ini dari Audio
// (106/76.420 -> 105/76.124 pada hitungan wave117).
// Kantong wave92-117 tuntas per simbol diambil.
//
// Penilaian ulang sink LoadSlots (gugur penolakan
// blanket wave117 "sink keluarga AEAudioHardware"):
// ketiga sink-nya panggilan PLT biasa yang bisa
// diganti perekam GOT persis pola wave50/84 (di sana
// CAEAudioHardware::LoadSound/IsSoundLoaded sudah
// jadi sink perekam, bukan klaim), dan badan ini
// tidak membaca state hardware live apa pun:
// AEAudioHardware hanya diteruskan sebagai `this`
// (x19 dimuat sekali dari GOT, tidak pernah
// didereference badan; guard hw fabrikasi di bawah
// membuktikan byte-nya utuh). Yang teramati adalah
// state machine slot milik fungsi ini sendiri:
// s_pCurrentSlots, s_SlotState[5],
// s_nScannerPlaybackState. Jadi CAEAudioHardware
// sebagai klaim tetap daftar hindari; di sini hanya
// perekam. CStreaming::IsVeryBusy juga hanya
// perekam (CStreaming sebagai klaim tetap hindari).
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian
// slot ini + kompilasi NDK clang -O2 -fPIC TU rev
// AEPoliceScannerAudioEntity.cpp, relokasi GOT
// sink+global rev terkonfirmasi):
// - s_pCurrentSlots (0xBAB9D8, GLOB_DAT 0x84CFD8)
//   null -> kembali tanpa sink, state utuh.
// - Loop i=0..4, slot argumen 33+i; s_SlotState
//   (0xBAB9C8, GLOB_DAT 0x84AD30) dibaca per i,
//   s_pCurrentSlots dimuat ulang per cabang.
//   state==2: IsSoundLoaded(AEAudioHardware
//   0xBA9640 GLOB_DAT 0x84BE30, (uint16)BankID,
//   (uint16)SoundID, 33+i) (JUMP_SLOT 0x849078);
//   (ret & 0xff)!=0 -> state=3, ret&0xff==0 ->
//   allLoaded=false, state tidak ditulis. BankID/
//   SoundID negatif di state 2 TIDAK dicek: cast
//   uint16 apa adanya (0xffff dst).
//   state==0: BankID<0 atau SoundID<0 -> state=1
//   (allLoaded tetap, IsVeryBusy tidak dipanggil);
//   selain itu CStreaming::IsVeryBusy() (JUMP_SLOT
//   0x846B78), bit0 ret menyala -> allLoaded=false,
//   state tetap 0; bit0 mati (termasuk ret 2/256)
//   -> LoadSound(AEAudioHardware, (uint16)BankID,
//   (uint16)SoundID, 33+i) (JUMP_SLOT 0x842640,
//   BankID/SoundID dimuat ulang sesudah IsVeryBusy),
//   state=2, allLoaded=false.
//   state lain (1/3/5/negatif/dst): tidak ada sink,
//   allLoaded tetap (quirk: semua state asing ->
//   playback tetap maju).
// - allLoaded akhir -> s_nScannerPlaybackState
//   (0xBAB996, GLOB_DAT 0x8505C8) = 4; selain itu
//   tidak ditulis.
// Perilaku di seberang sink (isi LoadSound/
// IsSoundLoaded/IsVeryBusy asli) bukan badan fungsi
// ini dan tidak diklaim.
//
// Global per sisi: slot GOT data kedua DSO
// dialihkan ke fabrikasi (current ptr, slotState+
// guard, playback+pad, hw); array slot + alt di
// fabrikasi yang sama. Setup gagal eksplisit bila
// slot GOT sink/data hilang di salah satu DSO
// (nama rev_ + polos dicoba, keduanya dipatch bila
// ada; alt panjang-21 s_nScannerPlaybackState dari
// preseden wave50 ikut dicoba).
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (mutasi pada panggilan ke-n sink tsb,
// dilog ",mut"): IsVeryBusy mengotori isi slot
// berjalan (argumen LoadSound wajib nilai BARU --
// bukti reload) dan slotState berjalan (bertahan
// di jalur busy); LoadSound mengotori slotState
// sendiri (ditulis ulang 2 oleh badan) +
// slotState indeks berikut (teramati iterasi
// berikut); IsSoundLoaded mengotori slotState
// sendiri (loaded -> ditimpa 3, tidak loaded ->
// bertahan), s_pCurrentSlots -> array alt
// (iterasi berikut membaca alt), dan playback
// (allLoaded -> ditimpa 4, selain itu bertahan).
// Perekam lain hanya mencatat argumen persis
// (this ditag HW fabrikasi) + return antrean
// preset. Model-check hadir+absen per skrip
// memastikan no-op bersama tidak lulus diam-diam.
//
// Yang ditolak gelombang ini: tidak ada kandidat
// baru yang dinilai selain LoadSlots (penolakan
// blanket-nya gugur per sink di atas); sisa daftar
// hindari wave39-117 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg controller/wrapper, deflate/
// trees, png_image, mpg123, OpenAL/OAL, NvAPKInit/
// Size/Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe
// sebagai klaim, callback traversal Clump/Ped/
// Models, CustomBuilding renderer gate,
// RwRenderState, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware sebagai klaim, p2core, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World, Roadsign/MobileMenu,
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
// Process orkestrasi murni, CTempColModels::Shutdown,
// CAEPedAudioEntity::HandleSwimWake mahal,
// CSkidmarks::Shutdown/SurfaceInfos_c::Init/Fx_c::
// Init/GetModelFromName/RemoveRefsForAtomic,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-117 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong berikutnya
// dari sisa 1.388 ala wave92/111/114/117 (saudara
// TU sama sink sama yang ditolak label blanket);
// jangan paksa bila gate/orkestrasi murni.
//
// Unchecked: mutasi s_pCurrentSlots OLEH IsVeryBusy
// tidak diuji -- TERAMATI disasm: asli memuat ulang
// pointer sesudah IsVeryBusy (0x47AD90) sedangkan
// rev mengikat reference slot sebelum IsVeryBusy
// (x25/x26 dipertahankan), jadi mutasi pointer di
// titik itu berpotensi beda; IsVeryBusy asli tidak
// memutasi pointer scanner, dan isi slot yang
// dimutasi IsVeryBusy tetap diuji (kedua sisi
// reload). Juga belum teruji: slot GOT di DSO
// terkunci 12527bfd + libdtrev.so hasil build
// penuh (setup gagal eksplisit bila hilang).
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w118_police_loadslots
//     CAEPoliceScannerAudioEntity::LoadSlots
//     0x47AD0C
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
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave118 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex16(uint16_t v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%04x", v);
    return buf;
}
std::string hex8(uint8_t v) {
    char buf[4];
    std::snprintf(buf, sizeof buf, "%02x", v);
    return buf;
}

struct Fixture {
    alignas(8) unsigned char hw[0x40];
    alignas(8) int16_t slots[6][2]; // 5 slot + guard
    alignas(8) int16_t alt[6][2];
    alignas(8) int16_t slotState[8]; // 5 + 3 guard
    alignas(8) int16_t playbackPad[3]; // guard, playback, guard
    void* current = nullptr;
};
Fixture g_fix[2];
int g_side = 0;

int g_counts[3] = {0}; // busy, load, loaded
std::vector<int> g_busyQ;
std::vector<int> g_loadedQ;
size_t g_busyIdx = 0;
size_t g_loadedIdx = 0;

// Mutasi perekam: sink 0 busy, 1 load, 2 loaded;
// nth = indeks panggilan sink itu (0-based).
// action 1: slots[idx]=(a,b); 2: slotState[idx]=a;
// 3: current=alt; 4: playback=a.
struct Mut {
    int sink;
    int nth;
    int action;
    int idx;
    int a;
    int b;
};
std::vector<Mut> g_muts;

std::string tagPtr(const void* p) {
    const Fixture& F = g_fix[g_side];
    if (!p) return "null";
    if (p == F.hw) return "HW";
    if (p == F.slots) return "slots";
    if (p == F.alt) return "alt";
    return "otherPtr";
}
bool applyMuts(int sink, int nth) {
    bool any = false;
    Fixture& F = g_fix[g_side];
    for (const Mut& m : g_muts) {
        if (m.sink != sink || m.nth != nth) continue;
        any = true;
        switch (m.action) {
        case 1: {
            auto* arr = static_cast<int16_t (*)[2]>(F.current);
            if (arr) {
                arr[m.idx][0] = (int16_t)m.a;
                arr[m.idx][1] = (int16_t)m.b;
            }
            break;
        }
        case 2:
            F.slotState[m.idx] = (int16_t)m.a;
            break;
        case 3:
            F.current = F.alt;
            break;
        case 4:
            F.playbackPad[1] = (int16_t)m.a;
            break;
        }
    }
    return any;
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
    g_busyQ.clear();
    g_loadedQ.clear();
    g_busyIdx = 0;
    g_loadedIdx = 0;
    g_muts.clear();
}

// ---------------------------------------------------------- recorders
int rec_isVeryBusy() {
    int nth = g_counts[0]++;
    int ret = g_busyIdx < g_busyQ.size() ? g_busyQ[g_busyIdx++]
                                         : -777;
    bool mut = applyMuts(0, nth);
    out("IsVeryBusy[sink]()->" + num(ret) + (mut ? ",mut" : ""));
    return ret;
}
void rec_loadSound(void* self, uint32_t bank, uint32_t sound,
                   int32_t slot) {
    int nth = g_counts[1]++;
    bool mut = applyMuts(1, nth);
    out("CAEAudioHardware::LoadSound[sink](" + tagPtr(self) +
        "," + num(bank) + "," + num(sound) + "," + num(slot) +
        ")" + (mut ? ",mut" : ""));
}
int rec_isSoundLoaded(void* self, uint32_t bank, uint32_t sound,
                      int32_t slot) {
    int nth = g_counts[2]++;
    int ret = g_loadedIdx < g_loadedQ.size()
                  ? g_loadedQ[g_loadedIdx++]
                  : -777;
    bool mut = applyMuts(2, nth);
    out("CAEAudioHardware::IsSoundLoaded[sink](" + tagPtr(self) +
        "," + num(bank) + "," + num(sound) + "," + num(slot) +
        ")->" + num(ret) + (mut ? ",mut" : ""));
    return ret;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (size_t i = 0; i < sizeof F.hw; ++i)
        F.hw[i] = (unsigned char)(0xA0 + i);
    for (int i = 0; i < 5; ++i) {
        F.slots[i][0] = (int16_t)(10 + 2 * i);
        F.slots[i][1] = (int16_t)(11 + 2 * i);
        F.alt[i][0] = (int16_t)(50 + 2 * i);
        F.alt[i][1] = (int16_t)(51 + 2 * i);
        F.slotState[i] = 1;
    }
    F.slots[5][0] = 0x4444;
    F.slots[5][1] = 0x5555;
    F.alt[5][0] = 0x4444;
    F.alt[5][1] = 0x5555;
    F.slotState[5] = 0x1111;
    F.slotState[6] = 0x2222;
    F.slotState[7] = 0x3333;
    F.playbackPad[0] = 0x6666;
    F.playbackPad[1] = 2;
    F.playbackPad[2] = 0x7777;
    F.current = F.slots;
}
void setStates(std::initializer_list<int> states) {
    int i = 0;
    for (int s : states) g_fix[g_side].slotState[i++] = (int16_t)s;
}
void setSlot(int i, int bank, int sound) {
    g_fix[g_side].slots[i][0] = (int16_t)bank;
    g_fix[g_side].slots[i][1] = (int16_t)sound;
}
std::string slotList(const int16_t arr[6][2]) {
    std::string s;
    for (int i = 0; i < 5; ++i)
        s += "(" + num(arr[i][0]) + "," + num(arr[i][1]) + ")";
    return s;
}
void dumpState() {
    const Fixture& F = g_fix[g_side];
    std::string states;
    for (int i = 0; i < 5; ++i) {
        if (i) states += ",";
        states += num(F.slotState[i]);
    }
    out("playback=" + num(F.playbackPad[1]) +
        " pads=" + hex16((uint16_t)F.playbackPad[0]) + "," +
        hex16((uint16_t)F.playbackPad[2]) + " states=" + states +
        " guards=" + hex16((uint16_t)F.slotState[5]) + "," +
        hex16((uint16_t)F.slotState[6]) + "," +
        hex16((uint16_t)F.slotState[7]) +
        " slots=" + slotList(F.slots) +
        " guardSlot=" + hex16((uint16_t)F.slots[5][0]) + "," +
        hex16((uint16_t)F.slots[5][1]) +
        " alt=" + slotList(F.alt) +
        " current=" + tagPtr(F.current) +
        " hw=" + hex8(F.hw[0]) + "," + hex8(F.hw[0x3F]) +
        " counts busy=" + num(g_counts[0]) +
        " load=" + num(g_counts[1]) +
        " loaded=" + num(g_counts[2]));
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

struct Sink {
    const char* name;
    void* fn;
};
const Sink kSinks[] = {
    {"_ZN10CStreaming10IsVeryBusyEv",
     reinterpret_cast<void*>(&rec_isVeryBusy)},
    {"_ZN16CAEAudioHardware9LoadSoundEtts",
     reinterpret_cast<void*>(&rec_loadSound)},
    {"_ZN16CAEAudioHardware13IsSoundLoadedEtts",
     reinterpret_cast<void*>(&rec_isSoundLoaded)},
};

bool setup(dt::Ctx& c, Sides& s, const char* claim, void* fn[2]) {
    fn[0] = c.origFn(claim);
    fn[1] = c.revFn(claim);
    if (!fn[0] || !fn[1]) {
        c.check(false, claim);
        return false;
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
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
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w118 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        struct Global {
            const char* name;
            const char* alt;
            void* value;
        };
        const Global globals[] = {
            {"_ZN27CAEPoliceScannerAudioEntity15s_pCurrentSlotsE",
             nullptr, (void*)&F.current},
            {"_ZN27CAEPoliceScannerAudioEntity11s_SlotStateE",
             nullptr, (void*)F.slotState},
            {"_ZN27CAEPoliceScannerAudioEntity23s_nScanner"
             "PlaybackStateE",
             "_ZN27CAEPoliceScannerAudioEntity21s_nScanner"
             "PlaybackStateE",
             (void*)&F.playbackPad[1]},
            {"AEAudioHardware", nullptr, (void*)F.hw},
        };
        for (const Global& g : globals) {
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
                if (g.alt)
                    patchSlots(side, std::string("rev_") + g.alt,
                               g.value, found);
            }
            patchSlots(side, g.name, g.value, found);
            if (g.alt) patchSlots(side, g.alt, g.value, found);
            c.check(found,
                    (std::string("w118 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w118 GOT patch sink+global LoadSlots");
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

void runScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = void (*)();
    auto call = [&](int side) {
        out("call CAEPoliceScannerAudioEntity::LoadSlots()");
        reinterpret_cast<Fn>(fn[side])();
        dumpState();
    };
    const std::vector<std::string> kNoSink = {
        "IsVeryBusy[sink]", "LoadSound[sink]",
        "IsSoundLoaded[sink]"};

    // Current null: kembali tanpa sink, state utuh.
    script(c,
           {"playback=7", "states=0,2,0,2,0", "current=null",
            "counts busy=0 load=0 loaded=0"},
           kNoSink, "w118 current null tanpa sink",
           [&](int side) {
               setStates({0, 2, 0, 2, 0});
               g_fix[side].playbackPad[1] = 7;
               g_fix[side].current = nullptr;
               call(side);
           });
    // State asing semua: tanpa sink, allLoaded tetap
    // true -> playback maju ke 4 (quirk).
    script(c,
           {"playback=4", "states=1,3,5,-1,7",
            "counts busy=0 load=0 loaded=0",
            "guards=1111,2222,3333", "pads=6666,7777",
            "guardSlot=4444,5555", "hw=a0,df"},
           kNoSink, "w118 state asing playback tetap maju",
           [&](int side) {
               setStates({1, 3, 5, -1, 7});
               call(side);
           });
    // State 0 invalid: state=1 tanpa IsVeryBusy,
    // playback maju.
    script(c,
           {"playback=4", "states=1,1,1,1,3",
            "counts busy=0 load=0 loaded=0"},
           kNoSink, "w118 slot invalid jadi skip",
           [&](int side) {
               setStates({0, 0, 0, 0, 3});
               setSlot(0, -1, 10);
               setSlot(1, 10, -5);
               setSlot(2, -32768, -1);
               setSlot(3, 0, -32768);
               call(side);
           });
    // Load semua: busy bit0 mati (0/256/2) -> LoadSound
    // argumen persis slot 33..37, state=2, playback
    // tidak maju.
    script(c,
           {"IsVeryBusy[sink]()->256",
            "CAEAudioHardware::LoadSound[sink](HW,0,0,33)",
            "CAEAudioHardware::LoadSound[sink](HW,32767,32766,35)",
            "CAEAudioHardware::LoadSound[sink](HW,33,37,37)",
            "playback=2", "states=2,2,2,2,2",
            "counts busy=5 load=5 loaded=0"},
           {"IsSoundLoaded[sink]"},
           "w118 load semua slot argumen persis",
           [&](int side) {
               setStates({0, 0, 0, 0, 0});
               setSlot(0, 0, 0);
               setSlot(1, 1, 2);
               setSlot(2, 32767, 32766);
               setSlot(3, 100, 200);
               setSlot(4, 33, 37);
               g_busyQ = {0, 256, 2, 0, 0};
               call(side);
           });
    // Busy: bit0 menyala (1/257/255) -> tanpa LoadSound,
    // state tetap 0, playback tidak maju.
    script(c,
           {"IsVeryBusy[sink]()->257", "playback=2",
            "states=0,0,1,3,0", "counts busy=3 load=0 loaded=0"},
           {"LoadSound[sink]", "IsSoundLoaded[sink]"},
           "w118 busy tanpa load",
           [&](int side) {
               setStates({0, 0, 1, 3, 0});
               g_busyQ = {1, 257, 255};
               call(side);
           });
    // Cek loaded: ret&0xff (1/0/2/256/257), bank/sound
    // negatif cast uint16 apa adanya di state 2.
    script(c,
           {"CAEAudioHardware::IsSoundLoaded[sink](HW,65535,65534,33)->1",
            "CAEAudioHardware::IsSoundLoaded[sink](HW,32767,1,35)->2",
            "playback=2", "states=3,2,3,2,3",
            "counts busy=0 load=0 loaded=5"},
           {"IsVeryBusy[sink]", "LoadSound[sink]"},
           "w118 cek loaded cast dan mask ret",
           [&](int side) {
               setStates({2, 2, 2, 2, 2});
               setSlot(0, -1, -2);
               setSlot(1, 0, 0);
               setSlot(2, 32767, 1);
               setSlot(3, 5, 6);
               setSlot(4, 7, 8);
               g_loadedQ = {1, 0, 2, 256, 257};
               call(side);
           });
    // Semua beres campuran: loaded + skip + invalid
    // -> playback 4 tanpa busy/load.
    script(c,
           {"playback=4", "states=3,1,3,1,3",
            "counts busy=0 load=0 loaded=2"},
           {"IsVeryBusy[sink]", "LoadSound[sink]"},
           "w118 semua beres playback maju",
           [&](int side) {
               setStates({2, 1, 2, 0, 3});
               setSlot(3, -1, 5);
               g_loadedQ = {1, 255};
               call(side);
           });
    // Urutan campuran per indeks persis.
    script(c,
           {"CAEAudioHardware::LoadSound[sink](HW,10,11,33)",
            "CAEAudioHardware::IsSoundLoaded[sink](HW,12,13,34)->0",
            "CAEAudioHardware::IsSoundLoaded[sink](HW,16,17,36)->1",
            "playback=2", "states=2,2,0,3,1",
            "counts busy=2 load=1 loaded=2"},
           {}, "w118 urutan campuran per indeks",
           [&](int side) {
               setStates({0, 2, 0, 2, 1});
               g_busyQ = {0, 1};
               g_loadedQ = {0, 1};
               call(side);
           });
    // Mutasi IsVeryBusy atas isi slot: argumen
    // LoadSound wajib nilai baru (reload sesudah busy).
    script(c,
           {"IsVeryBusy[sink]()->0,mut",
            "CAEAudioHardware::LoadSound[sink](HW,99,98,33)",
            "states=2,1,1,1,1", "slots=(99,98)"},
           {}, "w118 mutasi busy isi slot reload",
           [&](int side) {
               setStates({0, 1, 1, 1, 1});
               g_busyQ = {0};
               g_muts = {{0, 0, 1, 0, 99, 98}};
               call(side);
           });
    // Mutasi IsVeryBusy atas slotState di jalur busy:
    // bertahan (badan tidak menulis state).
    script(c,
           {"IsVeryBusy[sink]()->1,mut", "states=6,1,1,1,1",
            "playback=2"},
           {"LoadSound[sink]"},
           "w118 mutasi busy slotState bertahan",
           [&](int side) {
               setStates({0, 1, 1, 1, 1});
               g_busyQ = {1};
               g_muts = {{0, 0, 2, 0, 6, 0}};
               call(side);
           });
    // Mutasi LoadSound: slotState sendiri ditimpa 2,
    // slotState berikut teramati iterasi berikut.
    script(c,
           {"CAEAudioHardware::LoadSound[sink](HW,10,11,33),mut",
            "CAEAudioHardware::LoadSound[sink](HW,12,13,34)",
            "states=2,2,1,1,1", "counts busy=2 load=2 loaded=0"},
           {}, "w118 mutasi load slotState berikut",
           [&](int side) {
               setStates({0, 1, 1, 1, 1});
               g_busyQ = {0, 0};
               g_muts = {{1, 0, 2, 0, 9, 0}, {1, 0, 2, 1, 0, 0}};
               call(side);
           });
    // Mutasi IsSoundLoaded atas slotState+playback:
    // loaded -> ditimpa badan (3 dan 4); tidak loaded
    // -> mutasi bertahan.
    script(c,
           {"CAEAudioHardware::IsSoundLoaded[sink](HW,10,11,33)->1,mut",
            "playback=4", "states=3,1,1,1,1",
            "CAEAudioHardware::IsSoundLoaded[sink](HW,10,11,33)->0,mut",
            "playback=8", "states=9,1,1,1,1"},
           {}, "w118 mutasi loaded timpa dan bertahan",
           [&](int side) {
               setStates({2, 1, 1, 1, 1});
               g_loadedQ = {1, 0};
               g_muts = {{2, 0, 2, 0, 9, 0},
                         {2, 0, 4, 0, 9, 0},
                         {2, 1, 2, 0, 9, 0},
                         {2, 1, 4, 0, 8, 0}};
               call(side);
               g_fix[side].slotState[0] = 2;
               g_fix[side].playbackPad[1] = 2;
               out("reseed state0=2 playback=2");
               call(side);
           });
    // Mutasi IsSoundLoaded atas s_pCurrentSlots:
    // iterasi berikut membaca array alt.
    script(c,
           {"CAEAudioHardware::IsSoundLoaded[sink](HW,10,11,33)->1,mut",
            "CAEAudioHardware::LoadSound[sink](HW,52,53,34)",
            "states=3,2,1,1,1", "current=alt"},
           {}, "w118 mutasi loaded ganti current alt",
           [&](int side) {
               setStates({2, 0, 1, 1, 1});
               g_loadedQ = {1};
               g_busyQ = {0};
               g_muts = {{2, 0, 3, 0, 0, 0}};
               call(side);
           });
    // Progresi dua panggilan: load semua lalu loaded
    // semua -> playback 4.
    script(c,
           {"states=2,2,2,2,2", "playback=2",
            "states=3,3,3,3,3", "playback=4",
            "counts busy=5 load=5 loaded=5"},
           {}, "w118 progresi load lalu loaded",
           [&](int side) {
               setStates({0, 0, 0, 0, 0});
               g_busyQ = {0, 0, 0, 0, 0};
               g_loadedQ = {1, 1, 1, 1, 1};
               call(side);
               call(side);
           });
}

} // namespace wave118

// ------------------------------------------------------------- cases
DT_TEST(wave118, w118_police_loadslots,
        "_ZN27CAEPoliceScannerAudioEntity9LoadSlotsEv") {
    using namespace wave118;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides,
               "_ZN27CAEPoliceScannerAudioEntity9LoadSlotsEv", fn))
        return;
    runScripts(c, fn);
}
