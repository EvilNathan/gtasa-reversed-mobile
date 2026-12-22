// Batch64 slice DORMAN — sisa batch63 (events 75/78, models
// 23/25; 33 simbol reversed ter-veto case lama wave25).
// Rincian: device-test/proposals/batch64/dorman.md.
// - chat_partner fail 2: orig mengosongkan slot64
//   (m_pTaskEventResponse) saat partner null DAN saat task
//   chat sudah ada (disasm 0x456078/0x456090 -> STR xzr
//   0x456094); source EventHandler.cpp diperbaiki, ekspektasi
//   skrip slot64=null, + skenario event null (slot tetap
//   sentinel, membedakan clear-di-awal).
// - fire_nearby fail 3: nama sink salah panjang mangling
//   25CTaskComplexExtinguishFires (kelasnya 27 huruf) jadi
//   slot GOT tak ketemu di kedua DSO; diperbaiki ke 27...C1/C2.
// - veto wave25: 3 case lama dihapus teksnya di
//   test_wave25.cpp (pagar if-0 batch62 tetap terdaftar
//   regex gen_includes.py -> "case symbol missing" memveto
//   21 events + 10 models yang sudah pass batch63).
//
// Batch63 slice DORMAN — triase sisa batch62 (events crash 23,
// models max_passengers fail, move_objects crash; 8 simbol models
// b62 lain pass). Rincian: device-test/proposals/batch63/dorman.md.
//
// Events: driver A/B nyata batch62 (fake pool + ctor asli) crash
// signal 11 di SEMUA 23 case, sama seperti case gabungan lama
// sejak batch59, walau dummy type-1/RefGuard/modelInfo/global
// SmartFlee sudah ditambah. Badan Compute* paling sederhana
// (InWater/DontJoinGroup/Death: alokasi + ctor trivial) ikut
// crash, jadi akar ada di jalur bersama alokasi/ctor asli atau
// driver, bukan per fungsi (INFERENSI; jsonl tanpa PC). Batch63
// memakai pola GOT-recorder yang sudah terbukti untuk keluarga
// Compute*Response yang sama di test_wave92..97: sink
// (CTask::operator new, ctor task, rand, FindTaskByType,
// IsPlayer, GetTaskSecondary, RegisterReference) diganti perekam
// preset lewat slot GOT kedua DSO, global SmartFlee/vtable task
// dialihkan ke storage fabrikasi, log sink + state handler/ped/
// arena dibandingkan persis. Klaim tetap hanya badan Compute*
// yang dipanggil literal; perilaku di seberang sink (isi ctor
// task asli) tidak diklaim di sini. Model-check hadir+absen per
// skrip memastikan kedua sisi sama-sama no-op tidak lulus diam.
// Cabang VehicleDied -> ComputeKnockOffBikeResponse (panggilan
// internal TU yang sama, bukan sink GOT) sengaja tidak dimasuki:
// vehicle fabrikasi type bukan 9/2; cabang itu BELUM TERBUKTI
// lewat case ini.
//
// Models: move_objects_cb crash karena frame fabrikasi root
// (+0xC0) nol -> RwFrameUpdateObjects/MarkDirty menderef root
// null (TERAMATI source RwTypeHf.cpp/RwFrame.cpp); fixture kini
// root=self + privateFlags 0x03 (sudah di dirty list, jalur
// engine dirty list dilewati) + varian pindah frame/ke null.
// max_passengers fail orig=0 rev=1 dua kali dari 14 skenario:
// kandidat mekanisme tunggal cek posisi FRONTSEAT (orig hanya
// komponen x, atau slot posisi beda) vs dua divergensi
// (508 doors + fallback doors0). Batch63 memberi label per
// skenario, men-seed vektor posisi ke semua slot m_positions,
// dan menambah skenario diskriminator; source tidak diubah
// sebelum mekanisme teridentifikasi dari label rerun.
#include "../framework.h"
#include <cmath>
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

namespace b63_dorman {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;

template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
};
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}

// ================= events: GOT recorder =================

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
struct Vec3 {
    float x, y, z;
};
std::string vnum(Vec3 v) {
    return "(" + fnum(v.x) + "," + fnum(v.y) + "," + fnum(v.z) + ")";
}
std::string cstr(const char* p) {
    return p ? std::string(p) : std::string("null");
}

struct Fixture {
    alignas(16) unsigned char handler[0x60];
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char intel[0x100];
    alignas(16) unsigned char event[0xC0];
    alignas(16) unsigned char entA[0x800];
    alignas(16) unsigned char entB[0x800];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char arena[4][0xA8];
    alignas(16) unsigned char vtbl[4][0x40];
    void* eventVtable[16];
    float safeDist;
    int32_t fleeTime;
    int32_t checkPeriod;
    float threshold;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    int32_t randVal = 0;
    int32_t findTask = 0;      // 1 = sentinel
    int32_t isPlayer = 0;
    int32_t getSecondary = 0;  // 1 = sentinel
    int32_t sourceEnt = 1;     // 1 = entA, 0 = null
    int32_t arenaIdx = 0;
};
Preset g_pre;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    struct Named {
        const unsigned char* base;
        size_t size;
        const char* name;
    };
    const Named named[] = {
        {F.handler, sizeof F.handler, "handler"},
        {F.ped, sizeof F.ped, "ped"},
        {F.intel, sizeof F.intel, "intel"},
        {F.event, sizeof F.event, "event"},
        {F.entA, sizeof F.entA, "entA"},
        {F.entB, sizeof F.entB, "entB"},
        {F.sentinel, sizeof F.sentinel, "sentinel"},
    };
    for (const Named& n : named) {
        auto d = static_cast<const unsigned char*>(p) - n.base;
        if (d >= 0 && (size_t)d < n.size)
            return d == 0 ? std::string(n.name)
                          : std::string(n.name) + "+" + num(d);
    }
    for (int i = 0; i < 4; ++i) {
        auto d = static_cast<const unsigned char*>(p) - F.arena[i];
        if (d >= 0 && (size_t)d < sizeof F.arena[i])
            return "arena" + num(i) + (d ? "+" + num(d) : "");
        d = static_cast<const unsigned char*>(p) - F.vtbl[i];
        if (d >= 0 && (size_t)d < sizeof F.vtbl[i])
            return "vtbl" + num(i) + (d ? "+" + num(d) : "");
    }
    return "other";
}

// ---- recorders ----
int32_t rec_BadVirtual(void* obj) {
    out("BadVirtual(" + tagPtr(obj) + ")");
    return 0;
}
void* rec_SourceEnt(void* ev) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.sourceEnt ? (void*)F.entA : nullptr;
    out("GetSourceEntity(" + tagPtr(ev) + ")->" + tagPtr(r));
    return r;
}
void* rec_TaskNew(uint64_t size) {
    Fixture& F = g_fix[g_side];
    int32_t idx = g_pre.arenaIdx < 4 ? g_pre.arenaIdx++ : 3;
    void* slot = F.arena[idx];
    out("NewTask(" + num((long long)size) + ")->" + tagPtr(slot));
    return slot;
}
int32_t rec_Rand() {
    out("rand()->" + num(g_pre.randVal));
    return g_pre.randVal;
}
// Ctor trivial satu argumen: recorder terpisah per sink agar
// log membuktikan ctor mana yang dipanggil.
#define REC_CTOR0(name)                                              \
    void* rec_##name(void* t) {                                      \
        out(#name "(" + tagPtr(t) + ")");                            \
        return t;                                                    \
    }
void* rec_WaitAreaCtor(void* t, void* a) {
    out("WaitAreaCtor(" + tagPtr(t) + "," + tagPtr(a) + ")");
    return t;
}
void* rec_StealCarCtor(void* t, void* a) {
    out("StealCarCtor(" + tagPtr(t) + "," + tagPtr(a) + ")");
    return t;
}
void* rec_LeaveCarCtor(void* t, void* veh, int32_t a, int32_t b,
                       bool c, bool d) {
    out("LeaveCarCtor(" + tagPtr(t) + "," + tagPtr(veh) + "," +
        num(a) + "," + num(b) + "," + num(c ? 1 : 0) + "," +
        num(d ? 1 : 0) + ")");
    return t;
}
void* rec_FindTaskByType(void* intel, int32_t type) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.findTask ? (void*)F.sentinel : nullptr;
    out("FindTaskByType(" + tagPtr(intel) + "," + num(type) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_PartnerChatCtor(void* t, char* name, void* partner,
                          uint8_t a, float b, int32_t c, uint8_t d,
                          uint8_t e, Vec3 v) {
    out("PartnerChatCtor(" + tagPtr(t) + ",\"" + cstr(name) + "\"," +
        tagPtr(partner) + "," + num(a) + "," + fnum(b) + "," +
        num(c) + "," + num(d) + "," + num(e) + "," + vnum(v) + ")");
    return t;
}
void* rec_PartnerDealCtor(void* t, char* name, void* partner,
                          uint8_t a, float b, Vec3 v) {
    out("PartnerDealCtor(" + tagPtr(t) + ",\"" + cstr(name) + "\"," +
        tagPtr(partner) + "," + num(a) + "," + fnum(b) + "," +
        vnum(v) + ")");
    return t;
}
void* rec_PartnerGreetCtor(void* t, char* name, void* partner,
                           uint8_t a, float b, int32_t c, Vec3 v) {
    out("PartnerGreetCtor(" + tagPtr(t) + ",\"" + cstr(name) +
        "\"," + tagPtr(partner) + "," + num(a) + "," + fnum(b) +
        "," + num(c) + "," + vnum(v) + ")");
    return t;
}
void* rec_DeadCtor(void* t, int32_t a, bool b) {
    out("DeadCtor(" + tagPtr(t) + "," + num(a) + "," +
        num(b ? 1 : 0) + ")");
    return t;
}
void* rec_GangJoinCtor(void* t, uint8_t a) {
    out("GangJoinCtor(" + tagPtr(t) + "," + num(a) + ")");
    return t;
}
REC_CTOR0(ExtinguishCtor)
REC_CTOR0(InWaterCtor)
REC_CTOR0(PolicePursuitCtor)
REC_CTOR0(PlayerOnFireCtor)
REC_CTOR0(OnFireCtor)
REC_CTOR0(TaskComplexCtor)
void* rec_InteriorUseCtor(void* t, void* a, void* b, int32_t c,
                          uint8_t d) {
    out("InteriorUseCtor(" + tagPtr(t) + "," + tagPtr(a) + "," +
        tagPtr(b) + "," + num(c) + "," + num(d) + ")");
    return t;
}
void* rec_EvasiveDiveCtor(void* t, void* veh, int32_t a,
                          const Vec3* v, bool b) {
    out("EvasiveDiveCtor(" + tagPtr(t) + "," + tagPtr(veh) + "," +
        num(a) + "," + (v ? vnum(*v) : std::string("null")) + "," +
        num(b ? 1 : 0) + ")");
    return t;
}
void* rec_StandStillCtor(void* t, int32_t dur, bool a, bool b,
                         float c) {
    out("StandStillCtor(" + tagPtr(t) + "," + num(dur) + "," +
        num(a ? 1 : 0) + "," + num(b ? 1 : 0) + "," + fnum(c) +
        ")");
    return t;
}
int32_t rec_IsPlayer(void* ped) {
    out("IsPlayer(" + tagPtr(ped) + ")->" + num(g_pre.isPlayer));
    return g_pre.isPlayer;
}
void* rec_GetTaskSecondary(void* mgr, int32_t slot) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.getSecondary ? (void*)F.sentinel : nullptr;
    out("GetTaskSecondary(" + tagPtr(mgr) + "," + num(slot) +
        ")->" + tagPtr(r));
    return r;
}
void* rec_PassObjectCtor(void* t, void* a, uint8_t b) {
    out("PassObjectCtor(" + tagPtr(t) + "," + tagPtr(a) + "," +
        num(b) + ")");
    return t;
}
void* rec_InvestigateCtor(void* t, const Vec3* v, void* ent) {
    out("InvestigateCtor(" + tagPtr(t) + "," +
        (v ? vnum(*v) : std::string("null")) + "," + tagPtr(ent) +
        ")");
    return t;
}
void rec_RegisterReference(void* ent, void* ref) {
    out("RegisterReference(" + tagPtr(ent) + "," + tagPtr(ref) +
        ")");
}
void* rec_SmartFleeCtor(void* t, void* ent, bool away, float dist,
                        int32_t time, int32_t period, float thr) {
    out("SmartFleeCtor(" + tagPtr(t) + "," + tagPtr(ent) + "," +
        num(away ? 1 : 0) + "," + fnum(dist) + "," + num(time) +
        "," + num(period) + "," + fnum(thr) + ")");
    return t;
}
void* rec_KillCtor(void* t, void* ped, int32_t a, uint32_t b,
                   uint32_t c, uint32_t d, int32_t e) {
    out("KillPedOnFootCtor(" + tagPtr(t) + "," + tagPtr(ped) +
        "," + num(a) + "," + num(b) + "," + num(c) + "," + num(d) +
        "," + num(e) + ")");
    return t;
}
void* rec_GangHassleCtor(void* t, void* a, int32_t b, int32_t c,
                         int32_t d) {
    out("GangHassleCtor(" + tagPtr(t) + "," + tagPtr(a) + "," +
        num(b) + "," + num(c) + "," + num(d) + ")");
    return t;
}
void* rec_SignalCtor(void* t, void* a, int32_t b, uint8_t c) {
    out("SignalCtor(" + tagPtr(t) + "," + tagPtr(a) + "," +
        num(b) + "," + num(c) + ")");
    return t;
}
void* rec_DieCtor(void* t, int32_t a, int32_t b, int32_t c,
                  float d, float e, bool f, bool g, int32_t h,
                  bool i) {
    out("DieCtor(" + tagPtr(t) + "," + num(a) + "," + num(b) +
        "," + num(c) + "," + fnum(d) + "," + fnum(e) + "," +
        num(f ? 1 : 0) + "," + num(g ? 1 : 0) + "," + num(h) +
        "," + num(i ? 1 : 0) + ")");
    return t;
}

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    for (int i = 0; i < 16; ++i)
        F.eventVtable[i] =
            reinterpret_cast<void*>(&rec_BadVirtual);
    F.eventVtable[11] = reinterpret_cast<void*>(&rec_SourceEnt);
    put<void*>(F.handler, 0x00, F.ped);
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u})
        put<void*>(F.handler, off, F.sentinel);
    put<void*>(F.ped, 0x538, F.intel);
    put<float>(F.ped, 0x6AC, 100.f);
    put<int32_t>(F.ped, 0x720, 2);
    put<void*>(F.event, 0x00, F.eventVtable);
    F.event[0x0D] = 1;
    put<int16_t>(F.event, 0x0E, 200);
    put<void*>(F.event, 0x10, F.entA);
    put<void*>(F.event, 0x18, F.entA);
    put<void*>(F.event, 0x20, F.entA);
    put<float>(F.event, 0x24, 1.f);
    put<float>(F.event, 0x28, 2.f);
    put<float>(F.event, 0x2C, 3.f);
    put<int32_t>(F.event, 0x30, 0x11223344);
    F.safeDist = 61.5f;
    F.fleeTime = 4321;
    F.checkPeriod = 777;
    F.threshold = 2.25f;
}

void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string s = "state";
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u})
        s += " slot" + num((long long)off) + "=" +
             tagPtr(get<void*>(F.handler, off));
    s += " health=" + fnum(get<float>(F.ped, 0x6AC));
    s += " pedflags=" + num(get<uint32_t>(F.ped, 0x584));
    s += " physflags=" + num(get<uint32_t>(F.ped, 0x64));
    // Arena0: lane yang ditulis badan inline (vtable SeekEntity/
    // OnEscalator/DiveAttached + field SeekEntity) sebagai tag
    // atau hex; lane lain nol fabrikasi.
    s += " arena0=[";
    for (size_t off = 0; off < 0x68; off += 8) {
        uintptr_t v = get<uintptr_t>(F.arena[0], off);
        if (off) s += ",";
        std::string tag = tagPtr(reinterpret_cast<void*>(v));
        if (tag != "other" && v)
            s += tag;
        else {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%llx",
                          (unsigned long long)v);
            s += buf;
        }
    }
    s += "]";
    out(s);
}

// ---- GOT patch (pola test_wave92.cpp) ----
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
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

// Indeks case events (bit mask sink per case).
enum EvCase {
    kArea = 0, kCarUp, kChat, kCreate, kDeath, kDontJoin, kFire,
    kInWater, kInterior, kLowHealth, kEscalator, kOnFire, kPass,
    kPedSound, kPedThreat, kPedToChase, kWanted, kReallyLow,
    kSeenCop, kSexy, kSignal, kVehDied, kVehSteal
};
constexpr uint32_t bit(int i) { return 1u << i; }
constexpr uint32_t kAllEv = (1u << 23) - 1;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CTasknwEm", nullptr,
     reinterpret_cast<void*>(&rec_TaskNew), kAllEv},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand),
     bit(kCarUp) | bit(kChat)},
    {"_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed",
     "_ZN34CTaskSimpleWaitUntilAreaCodesMatchC2EP4CPed",
     reinterpret_cast<void*>(&rec_WaitAreaCtor), bit(kArea)},
    {"_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     "_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb",
     reinterpret_cast<void*>(&rec_LeaveCarCtor), bit(kCarUp)},
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", nullptr,
     reinterpret_cast<void*>(&rec_FindTaskByType), bit(kChat)},
    {"_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector",
     "_ZN23CTaskComplexPartnerChatC2EPcP4CPedhfihh7CVector",
     reinterpret_cast<void*>(&rec_PartnerChatCtor), bit(kChat)},
    {"_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector",
     "_ZN23CTaskComplexPartnerDealC2EPcP4CPedhf7CVector",
     reinterpret_cast<void*>(&rec_PartnerDealCtor), bit(kCreate)},
    {"_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector",
     "_ZN24CTaskComplexPartnerGreetC2EPcP4CPedhfi7CVector",
     reinterpret_cast<void*>(&rec_PartnerGreetCtor), bit(kCreate)},
    {"_ZN15CTaskSimpleDeadC1Eib", "_ZN15CTaskSimpleDeadC2Eib",
     reinterpret_cast<void*>(&rec_DeadCtor), bit(kDeath)},
    {"_ZN27CTaskComplexGangJoinRespondC1Eh",
     "_ZN27CTaskComplexGangJoinRespondC2Eh",
     reinterpret_cast<void*>(&rec_GangJoinCtor), bit(kDontJoin)},
    {"_ZN27CTaskComplexExtinguishFiresC1Ev",
     "_ZN27CTaskComplexExtinguishFiresC2Ev",
     reinterpret_cast<void*>(&rec_ExtinguishCtor), bit(kFire)},
    {"_ZN19CTaskComplexInWaterC1Ev",
     "_ZN19CTaskComplexInWaterC2Ev",
     reinterpret_cast<void*>(&rec_InWaterCtor), bit(kInWater)},
    {"_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih",
     "_ZN20CTaskInteriorUseInfoC2EP14InteriorInfo_tP10Interior_cih",
     reinterpret_cast<void*>(&rec_InteriorUseCtor), bit(kInterior)},
    {"_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb",
     "_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb",
     reinterpret_cast<void*>(&rec_EvasiveDiveCtor),
     bit(kLowHealth) | bit(kReallyLow)},
    {"_ZN21CTaskSimpleStandStillC1Eibbf",
     "_ZN21CTaskSimpleStandStillC2Eibbf",
     reinterpret_cast<void*>(&rec_StandStillCtor), bit(kEscalator)},
    {"_ZNK4CPed8IsPlayerEv", nullptr,
     reinterpret_cast<void*>(&rec_IsPlayer), bit(kOnFire)},
    {"_ZNK12CTaskManager16GetTaskSecondaryEi", nullptr,
     reinterpret_cast<void*>(&rec_GetTaskSecondary), bit(kOnFire)},
    {"_ZN23CTaskSimplePlayerOnFireC1Ev",
     "_ZN23CTaskSimplePlayerOnFireC2Ev",
     reinterpret_cast<void*>(&rec_PlayerOnFireCtor), bit(kOnFire)},
    {"_ZN18CTaskComplexOnFireC1Ev", "_ZN18CTaskComplexOnFireC2Ev",
     reinterpret_cast<void*>(&rec_OnFireCtor), bit(kOnFire)},
    {"_ZN22CTaskComplexPassObjectC1EP4CPedh",
     "_ZN22CTaskComplexPassObjectC2EP4CPedh",
     reinterpret_cast<void*>(&rec_PassObjectCtor), bit(kPass)},
    {"_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity",
     "_ZN34CTaskComplexInvestigateDisturbanceC2ERK7CVectorP7CEntity",
     reinterpret_cast<void*>(&rec_InvestigateCtor),
     bit(kPedSound) | bit(kPedThreat)},
    {"_ZN12CTaskComplexC2Ev", "_ZN12CTaskComplexC1Ev",
     reinterpret_cast<void*>(&rec_TaskComplexCtor),
     bit(kPedToChase)},
    {"_ZN7CEntity17RegisterReferenceEPPS_", nullptr,
     reinterpret_cast<void*>(&rec_RegisterReference),
     bit(kPedToChase)},
    {"_ZN25CTaskComplexPolicePursuitC1Ev",
     "_ZN25CTaskComplexPolicePursuitC2Ev",
     reinterpret_cast<void*>(&rec_PolicePursuitCtor), bit(kWanted)},
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     reinterpret_cast<void*>(&rec_SmartFleeCtor), bit(kSeenCop)},
    {"_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     "_ZN25CTaskComplexKillPedOnFootC2EP4CPedijjji",
     reinterpret_cast<void*>(&rec_KillCtor), bit(kSeenCop)},
    {"_ZN18CTaskGangHasslePedC1EP4CPediii",
     "_ZN18CTaskGangHasslePedC2EP4CPediii",
     reinterpret_cast<void*>(&rec_GangHassleCtor), bit(kSexy)},
    {"_ZN23CTaskComplexSignalAtPedC1EP4CPedih",
     "_ZN23CTaskComplexSignalAtPedC2EP4CPedih",
     reinterpret_cast<void*>(&rec_SignalCtor), bit(kSignal)},
    {"_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     "_ZN15CTaskComplexDieC2E11eWeaponType12AssocGroupId11AnimationIdffbbib",
     reinterpret_cast<void*>(&rec_DieCtor), bit(kVehDied)},
    {"_ZN20CTaskComplexStealCarC1EP8CVehicle",
     "_ZN20CTaskComplexStealCarC2EP8CVehicle",
     reinterpret_cast<void*>(&rec_StealCarCtor), bit(kVehSteal)},
};

using RespFn = void (*)(void*, void*, void*, void*);

bool setupCase(dt::Ctx& c, Sides& s, const char* mangled,
               int caseIdx, RespFn fns[2]) {
    if (!c.pair(mangled, fns[0], fns[1])) return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(fns[side]);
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
            if (!(sink.mask & bit(caseIdx))) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
                if (sink.alt)
                    patchSlots(side, std::string("rev_") + sink.alt,
                               sink.fn, found);
            }
            patchSlots(side, sink.name, sink.fn, found);
            if (sink.alt) patchSlots(side, sink.alt, sink.fn, found);
            c.check(found,
                    (std::string("b63 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
             (void*)&F.safeDist, bit(kSeenCop)},
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             (void*)&F.fleeTime, bit(kSeenCop)},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             (void*)&F.checkPeriod, bit(kSeenCop)},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             (void*)&F.threshold, bit(kSeenCop)},
            {"_ZTV22CTaskSimpleOnEscalator", (void*)F.vtbl[0],
             bit(kEscalator)},
            {"_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp",
             (void*)F.vtbl[0], bit(kLowHealth) | bit(kReallyLow)},
            {"_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE",
             (void*)F.vtbl[0], bit(kPedToChase)},
            {"_ZTV32CEntitySeekPosCalculatorStandard",
             (void*)F.vtbl[1], bit(kPedToChase)},
        };
        for (const Global& g : globals) {
            if (!(g.mask & bit(caseIdx))) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("b63 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "b63 GOT patch sink+global");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, RespFn fns[2],
            const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        seedBase(side);
        fn(side, g_fix[side]);
        fns[side](g_fix[side].handler, g_fix[side].event, nullptr,
                  nullptr);
        dumpState();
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
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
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

// Helper skrip umum: taskType + varian dasar.
void setTaskType(Fixture& F, int16_t t) {
    put<int16_t>(F.event, 0x0E, t);
}

} // namespace b63_dorman


DT_TEST(events, b63_ev_area_codes,
        "_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_", kArea, fns)) return;
    script(c, fns, {"NewTask(48)->arena0", "WaitAreaCtor(arena0,entA)",
                    "slot64=arena0"},
           {}, "area target", [](int, Fixture&) {});
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "area target null", [](int, Fixture& F) {
               put<void*>(F.event, 0x10, nullptr);
           });
}

DT_TEST(events, b63_ev_car_upside_down,
        "_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_", kCarUp, fns)) return;
    script(c, fns, {"slot64=sentinel"}, {"NewTask", "rand()"},
           "carup tak di kendaraan", [](int, Fixture&) {});
    script(c, fns,
           {"rand()->0", "LeaveCarCtor(arena0,entA,0,100,1,0)"},
           {}, "carup di kendaraan rand0", [](int, Fixture& F) {
               put<uint32_t>(F.ped, 0x584, 1u << 8);
               put<void*>(F.ped, 0x708, F.entA);
               g_pre.randVal = 0;
           });
    script(c, fns, {"rand()->65535", "LeaveCarCtor(arena0,entA,0,399,1,0)"},
           {}, "carup rand max", [](int, Fixture& F) {
               put<uint32_t>(F.ped, 0x584, 1u << 8);
               put<void*>(F.ped, 0x708, F.entA);
               g_pre.randVal = 65535;
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "carup kendaraan beda", [](int, Fixture& F) {
               put<uint32_t>(F.ped, 0x584, 1u << 8);
               put<void*>(F.ped, 0x708, F.entB);
           });
}

DT_TEST(events, b63_ev_chat_partner,
        "_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_", kChat, fns)) return;
    script(c, fns,
           {"FindTaskByType(intel,1204)->null", "rand()->7",
            "PartnerChatCtor(arena0,\"EventChatPartnerResponse\",entA,1,0.500000,4,1,0,(0.000000,0.000000,0.000000))"},
           {}, "chat dasar", [](int, Fixture&) { g_pre.randVal = 7; });
    script(c, fns, {"FindTaskByType(intel,1204)->sentinel",
                    "slot64=null"},
           {"NewTask", "rand()"}, "chat sudah ada task",
           [](int, Fixture&) { g_pre.findTask = 1; });
    script(c, fns, {"slot64=null"}, {"NewTask", "FindTaskByType"},
           "chat partner null", [](int, Fixture& F) {
               put<void*>(F.event, 0x10, nullptr);
           });
    // Event null: orig cbz x1 langsung epilogue (0x456070),
    // slot64 TIDAK dikosongkan -- diskriminator clear-di-awal.
    {
        std::vector<std::string> logs[2];
        for (int side = 0; side < 2; ++side) {
            g_side = side;
            g_out.clear();
            seedBase(side);
            fns[side](g_fix[side].handler, nullptr, nullptr,
                      nullptr);
            dumpState();
            logs[side] = g_out;
        }
        c.check(logs[0] == logs[1] &&
                    logs[0].size() == 1 &&
                    logs[0][0].find("slot64=sentinel") !=
                        std::string::npos,
                "chat event null");
    }
}

DT_TEST(events, b63_ev_create_partner,
        "_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_", kCreate, fns)) return;
    for (int type : {0, 1, 3, 6, 7, -1}) {
        script(c, fns,
               type == 0
                   ? std::vector<std::string>{
                         "PartnerDealCtor(arena0,\"CompPartnerTaskResp\",entA,1,0.500000,(0.000000,0.000000,0.000000))"}
                   : (type >= 1 && type <= 6)
                         ? std::vector<std::string>{
                               "PartnerGreetCtor(arena0,\"CompPartnerTaskResp\",entA,1,0.500000," +
                               num(type - 1) +
                               ",(0.000000,0.000000,0.000000))"}
                         : std::vector<std::string>{"slot64=sentinel"},
               (type >= 0 && type <= 6)
                   ? std::vector<std::string>{}
                   : std::vector<std::string>{"NewTask"},
               "create partner type", [type](int, Fixture& F) {
                   put<int32_t>(F.event, 0x10, type);
                   F.event[0x20] = 1;
                   put<float>(F.event, 0x24, 0.5f);
               });
    }
    script(c, fns, {"slot64=null"}, {"NewTask"},
           "create partner null", [](int, Fixture& F) {
               put<void*>(F.event, 0x18, nullptr);
           });
}

DT_TEST(events, b63_ev_death,
        "_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_", kDeath, fns)) return;
    script(c, fns, {"NewTask(24)->arena0", "DeadCtor(arena0,12345,1)"},
           {}, "death dasar", [](int, Fixture& F) {
               put<int32_t>(F.event, 0x10, 12345);
           });
    script(c, fns, {"DeadCtor(arena0,-7,0)"}, {}, "death byte0",
           [](int, Fixture& F) {
               put<int32_t>(F.event, 0x10, -7);
               F.event[0x0D] = 0;
           });
}

DT_TEST(events, b63_ev_dont_join,
        "_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_", kDontJoin, fns)) return;
    script(c, fns, {"NewTask(32)->arena0", "GangJoinCtor(arena0,0)"},
           {}, "dontjoin", [](int, Fixture&) {});
}

DT_TEST(events, b63_ev_fire_nearby,
        "_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_", kFire, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "fire 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns, {"ExtinguishCtor(arena0)", "slot64=arena0"}, {},
           "fire aktif", [](int, Fixture& F) { setTaskType(F, 0x25C); });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"}, "fire asing",
           [](int, Fixture& F) { setTaskType(F, 999); });
}

DT_TEST(events, b63_ev_in_water,
        "_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_", kInWater, fns)) return;
    script(c, fns, {"NewTask(24)->arena0", "InWaterCtor(arena0)"},
           {}, "inwater", [](int, Fixture&) {});
}

DT_TEST(events, b63_ev_interior_use,
        "_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_", kInterior, fns)) return;
    script(c, fns,
           {"InteriorUseCtor(arena0,entA,entB,7,1)"}, {},
           "interior dasar", [](int, Fixture& F) {
               put<void*>(F.event, 0x18, F.entB);
               put<int32_t>(F.event, 0x20, 7);
               F.event[0x24] = 1;
           });
}

DT_TEST(events, b63_ev_low_health,
        "_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_", kLowHealth, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "lowhealth 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns,
           {"NewTask(56)->arena0",
            "EvasiveDiveCtor(arena0,null,0,(0.000000,0.000000,0.000000),1)",
            "vtbl0+16"},
           {}, "lowhealth aktif",
           [](int, Fixture& F) { setTaskType(F, 0x201); });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"}, "lowhealth asing",
           [](int, Fixture& F) { setTaskType(F, 999); });
}

DT_TEST(events, b63_ev_on_escalator,
        "_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_", kEscalator, fns)) return;
    script(c, fns,
           {"StandStillCtor(arena0,0,1,0,8.000000)", "vtbl0+16"}, {},
           "escalator", [](int, Fixture&) {});
}

DT_TEST(events, b63_ev_on_fire,
        "_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_", kOnFire, fns)) return;
    script(c, fns,
           {"IsPlayer(ped)->0", "OnFireCtor(arena0)", "slot64=arena0"},
           {"GetTaskSecondary"}, "onfire npc", [](int, Fixture&) {});
    script(c, fns,
           {"IsPlayer(ped)->1", "GetTaskSecondary(intel+8,4)->null",
            "PlayerOnFireCtor(arena0)", "slot88=arena0"},
           {}, "onfire player", [](int, Fixture&) {
               g_pre.isPlayer = 1;
           });
    script(c, fns,
           {"GetTaskSecondary(intel+8,4)->sentinel",
            "slot88=sentinel"},
           {"NewTask"}, "onfire player sibuk", [](int, Fixture&) {
               g_pre.isPlayer = 1;
               g_pre.getSecondary = 1;
           });
}

DT_TEST(events, b63_ev_pass_object,
        "_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_", kPass, fns)) return;
    script(c, fns, {"PassObjectCtor(arena0,entA,1)"}, {},
           "pass dasar", [](int, Fixture& F) {
               put<void*>(F.event, 0x18, nullptr);
               F.event[0x18] = 1;
           });
}

DT_TEST(events, b63_ev_ped_sound_quiet,
        "_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_", kPedSound, fns)) return;
    script(c, fns,
           {"GetSourceEntity(event)->entA", "slot64=null"},
           {"NewTask"}, "pedsound 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns,
           {"InvestigateCtor(arena0,(2.000000,3.000000,0.000000),entA)"},
           {}, "pedsound aktif", [](int, Fixture& F) {
               setTaskType(F, 0x3A7);
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "pedsound source null", [](int, Fixture& F) {
               setTaskType(F, 0x3A7);
               g_pre.sourceEnt = 0;
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"}, "pedsound asing",
           [](int, Fixture& F) { setTaskType(F, 999); });
}

DT_TEST(events, b63_ev_ped_threat_badly_lit,
        "_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_", kPedThreat, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "pedthreat 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns,
           {"InvestigateCtor(arena0,(1.000000,2.000000,3.000000),entA)"},
           {}, "pedthreat aktif",
           [](int, Fixture& F) { setTaskType(F, 0x3A7); });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "pedthreat threat null", [](int, Fixture& F) {
               setTaskType(F, 0x3A7);
               put<void*>(F.event, 0x18, nullptr);
           });
}

DT_TEST(events, b63_ev_ped_to_chase,
        "_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_", kPedToChase, fns)) return;
    script(c, fns,
           {"NewTask(96)->arena0", "TaskComplexCtor(arena0)",
            "RegisterReference(entA,arena0+24)", "vtbl0+16",
            "vtbl1+16"},
           {}, "pedtochase dasar", [](int, Fixture&) {});
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "pedtochase target null", [](int, Fixture& F) {
               put<void*>(F.event, 0x10, nullptr);
           });
}

DT_TEST(events, b63_ev_player_wanted,
        "_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_", kWanted, fns)) return;
    script(c, fns, {"PolicePursuitCtor(arena0)"}, {}, "wanted",
           [](int, Fixture&) {});
}

DT_TEST(events, b63_ev_really_low_health,
        "_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_", kReallyLow, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "reallylow 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns, {"EvasiveDiveCtor(arena0,null,0,(0.000000,0.000000,0.000000),1)"},
           {}, "reallylow aktif",
           [](int, Fixture& F) { setTaskType(F, 0x201); });
}

DT_TEST(events, b63_ev_seen_cop,
        "_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_", kSeenCop, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "seencop 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns,
           {"KillPedOnFootCtor(arena0,entA,-1,0,0,0,1)"}, {},
           "seencop kill", [](int, Fixture& F) {
               setTaskType(F, 0x3E8);
           });
    script(c, fns,
           {"SmartFleeCtor(arena0,entA,0,61.500000,4321,777,2.250000)"},
           {}, "seencop flee", [](int, Fixture& F) {
               setTaskType(F, 0x38F);
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "seencop cop null", [](int, Fixture& F) {
               setTaskType(F, 0x3E8);
               put<void*>(F.event, 0x18, nullptr);
           });
}

DT_TEST(events, b63_ev_sexy_ped,
        "_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_", kSexy, fns)) return;
    script(c, fns, {"slot64=null"}, {"NewTask"}, "sexy 200",
           [](int, Fixture& F) { setTaskType(F, 200); });
    script(c, fns, {"GangHassleCtor(arena0,entA,0,10000,30000)"},
           {}, "sexy aktif", [](int, Fixture& F) {
               setTaskType(F, 0x4BC);
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"}, "sexy asing",
           [](int, Fixture& F) { setTaskType(F, 999); });
}

DT_TEST(events, b63_ev_signal_at_ped,
        "_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_", kSignal, fns)) return;
    script(c, fns, {"SignalCtor(arena0,entA,5,1)"}, {},
           "signal dasar", [](int, Fixture& F) {
               put<int32_t>(F.event, 0x18, 5);
               F.event[0x1C] = 1;
           });
}

DT_TEST(events, b63_ev_vehicle_died,
        "_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_", kVehDied, fns)) return;
    script(c, fns,
           {"DieCtor(arena0,51,0,15,4.000000,0.000000,0,0,0,0)",
            "health=0.000000"},
           {}, "vehdied dasar", [](int, Fixture&) {});
    script(c, fns, {"slot64=sentinel", "health=100.000000"},
           {"NewTask"}, "vehdied event null", [](int, Fixture& F) {
               put<void*>(F.event, 0x10, nullptr);
           });
    // Di kendaraan, vehicle type bukan 9/2: tetap jalur Die
    // (cabang KnockOffBike tidak dimasuki, lihat header).
    script(c, fns, {"DieCtor(arena0,51,0,15,4.000000,0.000000,0,0,0,0)"},
           {}, "vehdied di kendaraan", [](int, Fixture& F) {
               put<uint32_t>(F.ped, 0x584, 1u << 8);
               put<void*>(F.ped, 0x708, F.entB);
           });
}

DT_TEST(events, b63_ev_vehicle_to_steal,
        "_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_") {
    using namespace b63_dorman;
    Sides sides;
    RespFn fns[2];
    if (!setupCase(c, sides, "_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_", kVehSteal, fns)) return;
    script(c, fns, {"StealCarCtor(arena0,entA)"}, {}, "vehsteal dasar",
           [](int, Fixture&) {});
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "vehsteal di kendaraan", [](int, Fixture& F) {
               put<uint32_t>(F.ped, 0x584, 1u << 8);
           });
    script(c, fns, {"slot64=sentinel"}, {"NewTask"},
           "vehsteal vehicle null", [](int, Fixture& F) {
               put<void*>(F.event, 0x10, nullptr);
           });
}


// ================= models split =================
namespace b63_dorman {
namespace {
// CVehicleModelInfo: vehType 0x6C, handlingId 0x7A, numDoors 0x7C,
// structure 0x90; structure m_positions[4] (FRONTSEAT) +0x30.
constexpr size_t kVehType = 0x6C, kHandlingId = 0x7A;
constexpr size_t kNumDoors = 0x7C, kStructure = 0x90;

void seedAtomic(Buf<0x100>& at, u16 id, u8 objFlags) {
    at.zero();
    at.b[0x02] = objFlags;
    put<u16>(at.b, 0x82, id); // plugin offset 0x80 + id +0x02
}
bool seedPluginOffset(dt::Ctx& c, i32*& offO, i32*& offR, i32& savedO,
                      i32& savedR) {
    offO = c.orig<i32*>("_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    offR = c.rev<i32*>("_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    if (!offO || !offR) {
        c.check(false, "ms_atomicPluginOffset");
        return false;
    }
    savedO = *offO;
    savedR = *offR;
    *offO = *offR = 0x80;
    return true;
}
} // namespace
} // namespace b63_dorman

// STATIC: satu argumen modelId saja (akar crash adapter lama).
DT_TEST(models, b62_models_max_passengers,
        "_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi") {
    using namespace b63_dorman;
    using Fn = i32 (*)(i32);
    Fn o, r;
    if (!c.pair("_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi",
                o, r))
        return;
    void** modelO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    void** modelR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    u8* handlingO = c.orig<u8*>("mod_HandlingManager");
    u8* handlingR = c.rev<u8*>("mod_HandlingManager");
    if (!modelO || !modelR || !handlingO || !handlingR) {
        c.check(false, "passengers globals");
        return;
    }
    struct Scen {
        const char* label;
        i32 modelId, vehType;
        i8 doors;
        u8 handlingByte;
        float frontX, frontY, frontZ;
    };
    // Batch62: 2 fail orig=0 rev=1 dari 14 skenario pertama di
    // bawah. Label per skenario + diskriminator sesudahnya
    // membedakan mekanisme cek posisi (x-saja/slot beda) dari
    // divergensi 508-doors/fallback-doors0 pada rerun batch63.
    const Scen scens[] = {
        {"boat", 400, 5, 4, 0, 0, 0, 0},
        {"trailer", 400, 11, 4, 0, 0, 0, 0},
        {"425-doors1", 425, 0, 4, 0, 0, 0, 0},
        {"407-handling", 407, 0, 4, 2, 0, 0, 0},
        {"508-doors", 508, 0, 4, 0, 0, 0, 0},
        {"431-bus", 431, 0, 4, 0, 0, 0, 0},
        {"437-coach", 437, 0, 2, 0, 0, 0, 0},
        {"doors4", 400, 0, 4, 0, 0, 0, 0},
        {"fallback-posX", 400, 0, 0, 0, 1.f, 0, 0},
        {"handling-posY", 400, 0, 0, 2, 0, 1.f, 0},
        {"441-pos0", 441, 0, 0, 0, 0, 0, 0},
        {"564-mask-posZ", 564, 2, 0, 0, 0, 0, 1.f},
        {"doors1-handling", 400, 0, 1, 2, 0, 0, 0},
        {"mask-pos0", 400, 9, 0, 0, 0, 0, 0},
        // Diskriminator batch63.
        {"407-doors", 407, 0, 4, 0, 0, 0, 0},
        {"mask-posX", 400, 2, 0, 0, 1.f, 0, 0},
        {"mask-posY", 400, 9, 0, 0, 0, 1.f, 0},
        {"mask-posZ", 400, 10, 0, 0, 0, 0, 1.f},
        {"fallback-pos0", 400, 0, 0, 0, 0, 0, 0},
        {"441-posX", 441, 0, 0, 0, 1.f, 0, 0},
        {"564-posX", 564, 0, 0, 0, 1.f, 0, 0},
        {"508-mask-posX", 508, 2, 0, 0, 1.f, 0, 0},
    };
    for (const Scen& s : scens) {
        Buf<0xA0> infoA, infoB;
        Buf<0x360> structA, structB;
        infoA.zero(); infoB.zero(); structA.zero(); structB.zero();
        for (int side = 0; side < 2; ++side) {
            u8* info = side ? infoB.b : infoA.b;
            u8* st = side ? structB.b : structA.b;
            put<i32>(info, kVehType, s.vehType);
            put<i16>(info, kHandlingId, 3);
            info[kNumDoors] = (u8)s.doors;
            put<void*>(info, kStructure, st);
            // Vektor posisi ke semua slot m_positions[15]:
            // cabang posisi-nol vs nonzero tetap teruji, indeks
            // slot persis tidak jadi variabel (batch63).
            for (int i = 0; i < 15; ++i) {
                put<float>(st, i * 12 + 0, s.frontX);
                put<float>(st, i * 12 + 4, s.frontY);
                put<float>(st, i * 12 + 8, s.frontZ);
            }
        }
        void* savedO = modelO[s.modelId];
        void* savedR = modelR[s.modelId];
        modelO[s.modelId] = infoA.b;
        modelR[s.modelId] = infoB.b;
        size_t hOff = 3 * 0xE0 + 0xE0 + 1;
        u8 savedHO = handlingO[hOff], savedHR = handlingR[hOff];
        handlingO[hOff] = handlingR[hOff] = s.handlingByte;
        i32 ov = o(s.modelId);
        i32 rv = r(s.modelId);
        c.expectEq<i32>(ov, rv, s.label);
        modelO[s.modelId] = savedO;
        modelR[s.modelId] = savedR;
        handlingO[hOff] = savedHO;
        handlingR[hOff] = savedHR;
    }
}

DT_TEST(models, b62_models_atomic_flag_cb,
        "_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
        "_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv") {
    using namespace b63_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oClear, rClear, oSet, rSet;
    if (!c.pair("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
                oClear, rClear) ||
        !c.pair("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
                oSet, rSet))
        return;
    i32 *offO, *offR, savedO, savedR;
    if (!seedPluginOffset(c, offO, offR, savedO, savedR)) return;
    for (u16 id : {0, 1, 2, 3, 0x2000, 0xFFFF}) {
        for (uintptr_t flag : {0u, 2u, 0x2000u, 0xFFFFu}) {
            Buf<0x100> a, b;
            seedAtomic(a, id, 0x5A);
            seedAtomic(b, id, 0x5A);
            void* data = reinterpret_cast<void*>(flag);
            c.check(oSet(a.b, data) == a.b, "SetAtomicFlagCB ret A");
            c.check(rSet(b.b, data) == b.b, "SetAtomicFlagCB ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "SetAtomicFlagCB");
            c.check(oClear(a.b, data) == a.b, "ClearAtomicFlagCB ret A");
            c.check(rClear(b.b, data) == b.b, "ClearAtomicFlagCB ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "ClearAtomicFlagCB");
        }
    }
    *offO = savedO;
    *offR = savedR;
}

DT_TEST(models, b62_models_hide_ok_cb,
        "_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
        "_Z23GetOkAndDamagedAtomicCBP8RwObjectPv") {
    using namespace b63_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oHide, rHide, oOk, rOk;
    if (!c.pair("_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
                oHide, rHide) ||
        !c.pair("_Z23GetOkAndDamagedAtomicCBP8RwObjectPv", oOk, rOk))
        return;
    i32 *offO, *offR, savedO, savedR;
    if (!seedPluginOffset(c, offO, offR, savedO, savedR)) return;
    for (u16 id : {0, 1, 2, 3, 0x2000, 0xFFFF}) {
        for (uintptr_t mask : {0u, 1u, 2u, 0x2000u, 0xFFFFu}) {
            Buf<0x100> a, b;
            seedAtomic(a, id, 0x5A);
            seedAtomic(b, id, 0x5A);
            void* d = reinterpret_cast<void*>(mask);
            c.check(oHide(a.b, d) == a.b, "HideAll ret A");
            c.check(rHide(b.b, d) == b.b, "HideAll ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "HideAllComponentsAtomicCB");
        }
        Buf<0x100> a, b;
        seedAtomic(a, id, 0);
        seedAtomic(b, id, 0);
        void* outA[2] = {nullptr, nullptr};
        void* outB[2] = {nullptr, nullptr};
        c.check(oOk(a.b, outA) == a.b, "GetOk ret A");
        c.check(rOk(b.b, outB) == b.b, "GetOk ret B");
        c.check((outA[0] == a.b) == (outB[0] == b.b), "GetOk slot0");
        c.check((outA[1] == a.b) == (outB[1] == b.b), "GetOk slot1");
        c.expectMem(a.b, b.b, sizeof a.b, "GetOkAndDamagedAtomicCB");
    }
    *offO = savedO;
    *offR = savedR;
}

// MoveObjectsCB -> RpAtomicSetFrame -> _rwObjectHasFrameSetFrame
// -> RwFrameUpdateObjects/MarkDirty: root frame (+0xC0) wajib
// menunjuk dirinya dan privateFlags (+0x03) bit 0x03 ter-set agar
// jalur engine dirty list dilewati; fixture batch62 root nol
// sehingga MarkDirty menderef null (akar crash, TERAMATI source
// RwTypeHf.cpp:41-55 + RwFrame.cpp MarkDirty). Varian: parent
// null -> frame baru, pindah antar-frame, pindah ke null.
DT_TEST(models, b62_models_move_objects_cb,
        "_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv") {
    using namespace b63_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oMove, rMove;
    if (!c.pair("_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv",
                oMove, rMove))
        return;
    auto seedFrame = [](Buf<0xC8>& frame) {
        frame.zero();
        frame.b[0x03] = 0x03; // privateFlags: sudah di dirty list
        // RwLinkList objectList head (+0xA0) self-linked (kosong).
        put<void*>(frame.b, 0xA0, frame.b + 0xA0);
        put<void*>(frame.b, 0xA8, frame.b + 0xA0);
        put<void*>(frame.b, 0xC0, frame.b); // root = diri sendiri
    };
    // Relasi link sesudah atomic menaut ke frame: lFrame
    // next/prev = head, head next/prev = lFrame, parent = frame,
    // privateFlags frame |= 0x0C (MarkDirty).
    auto checkLinked = [&](Buf<0x100>& at, Buf<0xC8>& frame,
                           const char* what) {
        c.check(get<void*>(at.b, 0x08) == frame.b, what);
        c.check(get<void*>(at.b, 0x10) == frame.b + 0xA0, what);
        c.check(get<void*>(at.b, 0x18) == frame.b + 0xA0, what);
        c.check(get<void*>(frame.b, 0xA0) == at.b + 0x10, what);
        c.check(get<void*>(frame.b, 0xA8) == at.b + 0x10, what);
        c.expectEq<int>(frame.b[0x03], 0x0F, what);
    };
    auto checkEmpty = [&](Buf<0xC8>& frame, const char* what) {
        c.check(get<void*>(frame.b, 0xA0) == frame.b + 0xA0, what);
        c.check(get<void*>(frame.b, 0xA8) == frame.b + 0xA0, what);
    };
    for (int variant = 0; variant < 3; ++variant) {
        Buf<0x100> a, b;
        Buf<0xC8> frameA, frameB, oldA, oldB;
        seedAtomic(a, 7, 0);
        seedAtomic(b, 7, 0);
        seedFrame(frameA);
        seedFrame(frameB);
        seedFrame(oldA);
        seedFrame(oldB);
        if (variant > 0) {
            // Atomic sudah menaut ke frame lama di kedua sisi.
            for (int side = 0; side < 2; ++side) {
                u8* at = side ? b.b : a.b;
                u8* old = side ? oldB.b : oldA.b;
                put<void*>(at, 0x08, old);
                put<void*>(at, 0x10, old + 0xA0);
                put<void*>(at, 0x18, old + 0xA0);
                put<void*>(old, 0xA0, at + 0x10);
                put<void*>(old, 0xA8, at + 0x10);
            }
        }
        void* dataA = variant == 2 ? nullptr : (void*)frameA.b;
        void* dataB = variant == 2 ? nullptr : (void*)frameB.b;
        c.check(oMove(a.b, dataA) == a.b, "MoveObjectsCB ret A");
        c.check(rMove(b.b, dataB) == b.b, "MoveObjectsCB ret B");
        if (variant == 2) {
            c.check(get<void*>(a.b, 0x08) == nullptr,
                    "MoveObjects null parent A");
            c.check(get<void*>(b.b, 0x08) == nullptr,
                    "MoveObjects null parent B");
            checkEmpty(oldA, "MoveObjects null old kosong A");
            checkEmpty(oldB, "MoveObjects null old kosong B");
        } else {
            checkLinked(a, frameA, "MoveObjects linked A");
            checkLinked(b, frameB, "MoveObjects linked B");
            if (variant == 1) {
                checkEmpty(oldA, "MoveObjects pindah old kosong A");
                checkEmpty(oldB, "MoveObjects pindah old kosong B");
            }
        }
        c.expectEq<int>(a.b[0x02], b.b[0x02], "MoveObjects objFlags");
        c.expectEq<int>(a.b[0x03], b.b[0x03],
                        "MoveObjects privFlags");
    }
}

DT_TEST(models, b62_models_alpha_cb,
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
        "_Z19RemoveWindowAlphaCBP10RpMaterialPv") {
    using namespace b63_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oAlpha, rAlpha, oRemove, rRemove;
    if (!c.pair("_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
                oAlpha, rAlpha) ||
        !c.pair("_Z19RemoveWindowAlphaCBP10RpMaterialPv", oRemove, rRemove))
        return;
    struct Stored { void* ptr; uint64_t size; uint64_t value; };
    for (u32 color : {0xFF112233u, 0x00112233u, 0x7F000000u, 0u}) {
        Buf<0x40> a, b;
        a.zero(); b.zero();
        put<u32>(a.b, 0x08, color);
        put<u32>(b.b, 0x08, color);
        u8 hasA = 0, hasB = 0;
        void* ra = oAlpha(a.b, &hasA);
        void* rb = rAlpha(b.b, &hasB);
        c.expectEq<int>(hasA, hasB, "HasAlpha flag");
        c.check((ra == nullptr) == (rb == nullptr), "HasAlpha ret null");
        c.check((ra == a.b) == (rb == b.b), "HasAlpha ret self");
        Stored storeA[2]{}, storeB[2]{};
        Stored* cursorA = storeA;
        Stored* cursorB = storeB;
        c.check(oRemove(a.b, &cursorA) == a.b, "RemoveWindowAlpha ret A");
        c.check(rRemove(b.b, &cursorB) == b.b, "RemoveWindowAlpha ret B");
        c.expectMem(a.b, b.b, sizeof a.b, "RemoveWindowAlpha material");
        c.expectEq<long>(cursorA - storeA, cursorB - storeB,
                         "RemoveWindowAlpha cursor");
        if (cursorA > storeA && cursorB > storeB) {
            c.check(storeA[0].ptr == a.b + 0x08, "stored ptr A");
            c.check(storeB[0].ptr == b.b + 0x08, "stored ptr B");
            c.check(storeA[0].size == storeB[0].size, "stored size");
            c.check(storeA[0].value == storeB[0].value, "stored value");
        }
    }
}

DT_TEST(models, b62_models_render_pipe_light,
        "_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
        "_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle") {
    using namespace b63_dorman;
    using CbFn = void* (*)(void*, void*);
    using LightFn = void (*)(void*);
    CbFn oPipe, rPipe;
    LightFn oLight, rLight;
    if (!c.pair("_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
                oPipe, rPipe) ||
        !c.pair("_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle",
                oLight, rLight))
        return;
    u8* lightsO = c.orig<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    u8* lightsR = c.rev<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    if (!lightsO || !lightsR) {
        c.check(false, "ms_lightsOn");
        return;
    }
    u8 savedO[4], savedR[4];
    std::memcpy(savedO, lightsO, 4);
    std::memcpy(savedR, lightsR, 4);
    Buf<0x100> a, b;
    seedAtomic(a, 7, 0);
    seedAtomic(b, 7, 0);
    c.check(oPipe(a.b, nullptr) == a.b, "SetRenderPipelinesCB A");
    c.check(rPipe(b.b, nullptr) == b.b, "SetRenderPipelinesCB B");
    c.expectMem(a.b, b.b, sizeof a.b, "SetRenderPipelinesCB utuh");
    for (int v = 0; v < 256; ++v) {
        Buf<0x730> veh;
        veh.zero();
        veh.b[0x720] = (u8)v;
        std::memset(lightsO, 0xEE, 4);
        std::memset(lightsR, 0xEE, 4);
        oLight(veh.b);
        rLight(veh.b);
        c.expectMem(lightsO, lightsR, 4, "SetupLightFlags");
    }
    std::memcpy(lightsO, savedO, 4);
    std::memcpy(lightsR, savedR, 4);
}

// ================= batch65: split fclass dorman =================
// Grup fclass (test_wave25.cpp) crash 2026-12-19 pada driver
// pool/ctor asli (events_object_collision/danger/ped_friend)
// dan fail models_common_texd (gDefaultFindCB lokal orig tak
// terjangkau nama). Split ke grup run events/models dengan
// GOT-recorder pola b63; case fclass lama dihapus teksnya
// agar tidak memveto. Klaim hanya badan yang dipanggil
// literal; sink di seberang recorder tidak diklaim.
namespace b65_dorman {
using namespace b63_dorman;
std::vector<std::string> g_out65;
void out65(const std::string& s) { g_out65.push_back(s); }
struct Fix {
    alignas(16) unsigned char handler[0x60];
    alignas(16) unsigned char ped[0x800];
    alignas(16) unsigned char intel[0x100];
    alignas(16) unsigned char event[0xC0];
    alignas(16) unsigned char simplest[0x40];
    alignas(16) unsigned char entA[0x100];
    alignas(16) unsigned char entB[0x100];
    alignas(16) unsigned char sentinel[0x40];
    alignas(16) unsigned char arena[2][0xA8];
    alignas(16) unsigned char vtbl[2][0x40];
    int32_t fleeTime;
    int32_t checkPeriod;
    float threshold;
};
Fix g_fix65[2];
int g_side65 = 0;
struct Pre {
    int32_t isGoTo = 1;
    int32_t headOn = 0;
    int32_t isDriver = 1;
    int32_t findTask = 0;
    int32_t arenaIdx = 0;
};
Pre g_pre65;
void* g_findTex[2] = {nullptr, nullptr};

std::string tag(const void* p) {
    if (!p) return "null";
    Fix& F = g_fix65[g_side65];
    struct N { const unsigned char* b; size_t n; const char* s; };
    const N ns[] = {{F.handler, sizeof F.handler, "handler"},
                    {F.ped, sizeof F.ped, "ped"},
                    {F.intel, sizeof F.intel, "intel"},
                    {F.event, sizeof F.event, "event"},
                    {F.simplest, sizeof F.simplest, "simplest"},
                    {F.entA, sizeof F.entA, "entA"},
                    {F.entB, sizeof F.entB, "entB"},
                    {F.sentinel, sizeof F.sentinel, "sentinel"}};
    for (const N& n : ns) {
        auto d = static_cast<const unsigned char*>(p) - n.b;
        if (d >= 0 && (size_t)d < n.n)
            return d ? std::string(n.s) + "+" + num(d) : n.s;
    }
    for (int i = 0; i < 2; ++i) {
        auto d = static_cast<const unsigned char*>(p) - F.arena[i];
        if (d >= 0 && (size_t)d < sizeof F.arena[i])
            return "arena" + num(i) + (d ? "+" + num(d) : "");
        d = static_cast<const unsigned char*>(p) - F.vtbl[i];
        if (d >= 0 && (size_t)d < sizeof F.vtbl[i])
            return "vtbl" + num(i) + (d ? "+" + num(d) : "");
    }
    if (p == g_findTex[g_side65]) return "FindTextureCB";
    return "other";
}
void seed65(int side) {
    Fix& F = g_fix65[side];
    std::memset(&F, 0, sizeof F);
    g_pre65 = Pre{};
    put<void*>(F.handler, 0x00, F.ped);
    put<void*>(F.handler, 0x40, F.sentinel);
    put<void*>(F.ped, 0x538, F.intel);
    put<void*>(F.event, 0x18, F.entA);
    put<float>(F.simplest, 0x14, 1.f);
    put<float>(F.simplest, 0x18, 2.f);
    put<float>(F.simplest, 0x1C, 3.f);
    F.fleeTime = 4321;
    F.checkPeriod = 777;
    F.threshold = 2.25f;
}
void dump65() {
    Fix& F = g_fix65[g_side65];
    out65("state slot40=" + tag(get<void*>(F.handler, 0x40)) +
          " arena0vt=" + tag(get<void*>(F.arena[0], 0)) +
          " arena0f18=" + num(get<int32_t>(F.arena[0], 0x18)));
}
// recorders
void* rec_New(uint64_t sz) {
    Fix& F = g_fix65[g_side65];
    int32_t i = g_pre65.arenaIdx < 2 ? g_pre65.arenaIdx++ : 1;
    out65("NewTask(" + num((long long)sz) + ")->arena" + num(i));
    return F.arena[i];
}
int32_t rec_IsGoTo(void* t) {
    out65("IsGoToTask(" + tag(t) + ")->" + num(g_pre65.isGoTo));
    return g_pre65.isGoTo;
}
int32_t rec_HeadOn(void* ev, void* ped) {
    out65("IsHeadOnCollision(" + tag(ev) + "," + tag(ped) + ")->" +
          num(g_pre65.headOn));
    return g_pre65.headOn;
}
void* rec_WalkObj(void* t, int32_t m, const Vec3* v, void* o) {
    out65("WalkRoundObjectCtor(" + tag(t) + "," + num(m) + "," +
          (v ? vnum(*v) : std::string("null")) + "," + tag(o) + ")");
    return t;
}
int32_t rec_IsDriver(void* veh, void* ped) {
    out65("IsDriver(" + tag(veh) + "," + tag(ped) + ")->" +
          num(g_pre65.isDriver));
    return g_pre65.isDriver;
}
void* rec_DriveMission(void* t, void* veh, void* ent, int32_t a,
                       int32_t b, float sp) {
    out65("CarDriveMissionCtor(" + tag(t) + "," + tag(veh) + "," +
          tag(ent) + "," + num(a) + "," + num(b) + "," + fnum(sp) +
          ")");
    return t;
}
void* rec_SmartFlee(void* t, void* e, bool away, float d, int32_t tm,
                    int32_t per, float thr) {
    out65("SmartFleeCtor(" + tag(t) + "," + tag(e) + "," +
          num(away ? 1 : 0) + "," + fnum(d) + "," + num(tm) + "," +
          num(per) + "," + fnum(thr) + ")");
    return t;
}
void* rec_FindTask(void* intel, int32_t type) {
    Fix& F = g_fix65[g_side65];
    void* r = g_pre65.findTask ? (void*)F.sentinel : nullptr;
    out65("FindTaskByType(" + tag(intel) + "," + num(type) + ")->" +
          tag(r));
    return r;
}
void* rec_Solicit(void* t, void* ped) {
    out65("ProstituteSolicitCtor(" + tag(t) + "," + tag(ped) + ")");
    return t;
}
void* rec_Attractor(void* t, bool b) {
    out65("UseClosestFreeScriptedAttractorCtor(" + tag(t) + "," +
          num(b ? 1 : 0) + ")");
    return t;
}
void* rec_GetFindCB() {
    Fix& F = g_fix65[g_side65];
    out65("RwTextureGetFindCallBack()->sentinel");
    return F.sentinel;
}
void rec_SetFindCB(void* cb) {
    out65("RwTextureSetFindCallBack(" + tag(cb) + ")");
}

enum Case65 { kObj, kObjPass, kDanger, kFriend, kTexd };
struct Sink65 { const char* name; const char* alt; void* fn; uint32_t mask; };
constexpr uint32_t bit65(int i) { return 1u << i; }
const Sink65 kSinks65[] = {
    {"_ZN5CTasknwEm", nullptr, (void*)&rec_New, 0x1Fu},
    {"_ZN5CTask10IsGoToTaskEPKS_", nullptr, (void*)&rec_IsGoTo,
     bit65(kObj) | bit65(kObjPass)},
    {"_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed", nullptr,
     (void*)&rec_HeadOn, bit65(kObj)},
    {"_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity",
     "_ZN27CTaskComplexWalkRoundObjectC2EiRK7CVectorP7CEntity",
     (void*)&rec_WalkObj, bit65(kObj) | bit65(kObjPass)},
    {"_ZNK8CVehicle8IsDriverEPK4CPed", nullptr, (void*)&rec_IsDriver,
     bit65(kDanger)},
    {"_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif",
     "_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif",
     (void*)&rec_DriveMission, bit65(kDanger)},
    {"_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif",
     "_ZN27CTaskComplexSmartFleeEntityC2EP7CEntitybfiif",
     (void*)&rec_SmartFlee, bit65(kDanger)},
    {"_ZNK16CPedIntelligence14FindTaskByTypeEi", nullptr,
     (void*)&rec_FindTask, bit65(kFriend)},
    {"_ZN29CTaskComplexProstituteSolicitC1EP4CPed",
     "_ZN29CTaskComplexProstituteSolicitC2EP4CPed",
     (void*)&rec_Solicit, bit65(kFriend)},
    {"_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb",
     "_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb",
     (void*)&rec_Attractor, bit65(kFriend)},
    {"_Z24RwTextureGetFindCallBackv", nullptr, (void*)&rec_GetFindCB,
     bit65(kTexd)},
    {"_Z24RwTextureSetFindCallBackPFP9RwTexturePKcE", nullptr,
     (void*)&rec_SetFindCB, bit65(kTexd)},
};
using Resp65 = void (*)(void*, void*, void*, void*);
bool setup65(dt::Ctx& c, Sides& s, const char* mangled, int caseIdx,
             Resp65 fns[2]) {
    if (!c.pair(mangled, fns[0], fns[1])) return false;
    bool ok = true;
    auto patch = [&](int side, const std::string& name, void* v,
                     bool& found) {
        for (void** slot : findGotSlots((void*)fns[side], name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches) if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, v)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink65& sink : kSinks65) {
            if (!(sink.mask & bit65(caseIdx))) continue;
            bool found = false;
            if (side) {
                patch(side, std::string("rev_") + sink.name, sink.fn, found);
                if (sink.alt)
                    patch(side, std::string("rev_") + sink.alt, sink.fn, found);
            }
            patch(side, sink.name, sink.fn, found);
            if (sink.alt) patch(side, sink.alt, sink.fn, found);
            c.check(found, (std::string("b65 slot GOT ") +
                            (side ? "rev " : "orig ") + sink.name).c_str());
            if (!found) ok = false;
        }
        Fix& F = g_fix65[side];
        struct G { const char* name; void* v; uint32_t mask; };
        const G gs[] = {
            {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE",
             &F.fleeTime, bit65(kDanger)},
            {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
             &F.checkPeriod, bit65(kDanger)},
            {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
             &F.threshold, bit65(kDanger)},
            {"_ZTV36CTaskComplexCarDriveMissionFleeScene", F.vtbl[0],
             bit65(kDanger)},
            {"_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun",
             F.vtbl[0], bit65(kFriend)},
            {"_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint",
             F.vtbl[1], bit65(kFriend)},
        };
        for (const G& g : gs) {
            if (!(g.mask & bit65(caseIdx))) continue;
            bool found = false;
            if (side) patch(side, std::string("rev_") + g.name, g.v, found);
            patch(side, g.name, g.v, found);
            c.check(found, (std::string("b65 slot GOT data ") +
                            (side ? "rev " : "orig ") + g.name).c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "b65 GOT patch");
    return ok;
}
template <typename Fn>
void script65(dt::Ctx& c, Resp65 fns[2],
              const std::vector<std::string>& want,
              const std::vector<std::string>& absent, const char* what,
              Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side65 = side;
        g_out65.clear();
        seed65(side);
        fn(side, g_fix65[side], fns[side]);
        logs[side] = g_out65;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i]) ++i;
        c.check(false, (std::string(what) + " log beda @" + num((long long)i) +
                        " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
                        " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>"))
                           .c_str());
        return;
    }
    std::string joined;
    for (auto& l : logs[0]) joined += l + "\n";
    for (auto& w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    for (auto& w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) + " model absen dilanggar: " + w).c_str());
            return;
        }
    c.check(true, what);
}
} // namespace b65_dorman

DT_TEST(events, b65_ev_object_collision,
        "_ZN13CEventHandler30ComputeObjectCollisionResponseEP6CEventP5CTaskS3_") {
    using namespace b65_dorman;
    Sides s; Resp65 fns[2];
    if (!setup65(c, s, "_ZN13CEventHandler30ComputeObjectCollisionResponseEP6CEventP5CTaskS3_", kObj, fns)) return;
    script65(c, fns,
             {"IsGoToTask(simplest)->0", "IsGoToTask(simplest)->1",
              "IsHeadOnCollision(event,ped)->1",
              "WalkRoundObjectCtor(arena0,4,(1.000000,2.000000,3.000000),entA)",
              "state slot40=sentinel", "state slot40=arena0"},
             {"SmartFleeCtor"},
             "b65 objectcollision goto+movestate+object",
             [&](int side, Fix& F, Resp65 fn) {
                 auto run = [&]() { fn(F.handler, F.event, nullptr, F.simplest); dump65(); };
                 seed65(side); g_pre65.isGoTo = 0; put<int16_t>(F.event, 0x10, 4); run();
                 seed65(side); put<int16_t>(F.event, 0x10, 1); run();
                 seed65(side); put<int16_t>(F.event, 0x10, 4);
                 put<void*>(F.event, 0x18, nullptr); run();
                 seed65(side); g_pre65.headOn = 1; put<int16_t>(F.event, 0x10, 4); run();
             });
}

DT_TEST(events, b65_ev_object_collision_passive,
        "_ZN13CEventHandler37ComputeObjectCollisionPassiveResponseEP6CEventP5CTaskS3_") {
    using namespace b65_dorman;
    Sides s; Resp65 fns[2];
    if (!setup65(c, s, "_ZN13CEventHandler37ComputeObjectCollisionPassiveResponseEP6CEventP5CTaskS3_", kObjPass, fns)) return;
    script65(c, fns,
             {"IsGoToTask(simplest)->0",
              "WalkRoundObjectCtor(arena0,4,(1.000000,2.000000,3.000000),entA)",
              "state slot40=sentinel", "state slot40=arena0"},
             {"IsHeadOnCollision"},
             "b65 objectpassive object+flag+movestate+goto",
             [&](int side, Fix& F, Resp65 fn) {
                 auto run = [&]() { fn(F.handler, F.event, nullptr, F.simplest); dump65(); };
                 seed65(side); put<void*>(F.event, 0x18, nullptr);
                 put<int32_t>(F.event, 0x20, 4); run();
                 seed65(side); put<uint32_t>(F.ped, 0x584, 1u << 8);
                 put<int32_t>(F.event, 0x20, 4); run();
                 seed65(side); put<int32_t>(F.event, 0x20, 1); run();
                 seed65(side); g_pre65.isGoTo = 0; put<int32_t>(F.event, 0x20, 4); run();
                 seed65(side); put<int32_t>(F.event, 0x20, 4); run();
             });
}

DT_TEST(events, b65_ev_danger,
        "_ZN13CEventHandler21ComputeDangerResponseEP6CEventP5CTaskS3_") {
    using namespace b65_dorman;
    Sides s; Resp65 fns[2];
    if (!setup65(c, s, "_ZN13CEventHandler21ComputeDangerResponseEP6CEventP5CTaskS3_", kDanger, fns)) return;
    script65(c, fns,
             {"IsDriver(entB,ped)->0", "IsDriver(entB,ped)->1",
              "CarDriveMissionCtor(arena0,entB,null,1,2,40.000000)",
              "SmartFleeCtor(arena0,entA,1,100000.000000,4321,777,2.250000)",
              "state slot40=null", "state slot40=arena0",
              "state slot40=sentinel"},
             {"WalkRoundObjectCtor"},
             "b65 danger null+kendaraan+flee+asing",
             [&](int side, Fix& F, Resp65 fn) {
                 auto run = [&]() { fn(F.handler, F.event, nullptr, nullptr); dump65(); };
                 auto inVeh = [&]() {
                     put<uint32_t>(F.ped, 0x584, 1u << 8);
                     put<void*>(F.ped, 0x708, F.entB);
                     // Diskriminator: orig mengabaikan field ini,
                     // kecepatan ctor konstanta 40.0 (batch66).
                     put<float>(F.entB, 0xB4, 12.5f);
                 };
                 seed65(side); put<void*>(F.event, 0x18, nullptr);
                 put<int16_t>(F.event, 0x0E, 0x38F); run();
                 seed65(side); inVeh(); g_pre65.isDriver = 0;
                 put<int16_t>(F.event, 0x0E, 0x2D6); run();
                 seed65(side); inVeh(); put<int16_t>(F.event, 0x0E, 0x2D6); run();
                 seed65(side); put<int16_t>(F.event, 0x0E, 0x2D6); run();
                 seed65(side); put<int16_t>(F.event, 0x0E, 0x38F); run();
                 seed65(side); put<int16_t>(F.event, 0x0E, 999); run();
             });
}

DT_TEST(events, b65_ev_ped_friend,
        "_ZN13CEventHandler24ComputePedFriendResponseEP6CEventP5CTaskS3_") {
    using namespace b65_dorman;
    Sides s; Resp65 fns[2];
    if (!setup65(c, s, "_ZN13CEventHandler24ComputePedFriendResponseEP6CEventP5CTaskS3_", kFriend, fns)) return;
    script65(c, fns,
             {"FindTaskByType(intel,1309)->sentinel",
              "FindTaskByType(intel,1309)->null",
              "ProstituteSolicitCtor(arena0,entA)",
              "UseClosestFreeScriptedAttractorCtor(arena0,0)",
              "arena0vt=vtbl0+16 arena0f18=6",
              "arena0vt=vtbl1+16 arena0f18=7",
              "state slot40=null", "state slot40=arena0",
              "state slot40=sentinel"},
             {"SmartFleeCtor"},
             "b65 pedfriend 200+attractor+solicit+default",
             [&](int side, Fix& F, Resp65 fn) {
                 auto run = [&]() { fn(F.handler, F.event, nullptr, nullptr); dump65(); };
                 for (int16_t t : {(int16_t)200, (int16_t)0x102, (int16_t)0x105,
                                   (int16_t)0x106, (int16_t)999}) {
                     seed65(side); put<int16_t>(F.event, 0x0E, t); run();
                 }
                 seed65(side); g_pre65.findTask = 1;
                 put<int16_t>(F.event, 0x0E, 0x51D); run();
                 seed65(side); F.ped[0x585] = 1;
                 put<int16_t>(F.event, 0x0E, 0x51D); run();
                 seed65(side); put<int16_t>(F.event, 0x0E, 0x51D); run();
             });
}

DT_TEST(models, b65_models_common_texd,
        "_ZN17CVehicleModelInfo30UseCommonVehicleTexDicationaryEv",
        "_ZN17CVehicleModelInfo36StopUsingCommonVehicleTexDicationaryEv") {
    using namespace b65_dorman;
    Sides s; Resp65 useFns[2], stopFns[2];
    if (!setup65(c, s, "_ZN17CVehicleModelInfo30UseCommonVehicleTexDicationaryEv", kTexd, useFns)) return;
    if (!c.pair("_ZN17CVehicleModelInfo36StopUsingCommonVehicleTexDicationaryEv",
                stopFns[0], stopFns[1])) return;
    void* findO = c.origFn("_ZN17CVehicleModelInfo13FindTextureCBEPKc");
    void* findR = c.revFn("_ZN17CVehicleModelInfo13FindTextureCBEPKc");
    c.check(findO && findR, "b65 FindTextureCB ada");
    if (!findO || !findR) return;
    g_findTex[0] = findO;
    g_findTex[1] = findR;
    // Urutan Use->Stop->Stop membuktikan gDefaultFindCB lokal
    // kedua DSO tanpa mengakses static-nya langsung: Stop
    // pertama harus memasang sentinel hasil Get saat Use,
    // Stop kedua memasang null.
    script65(c, useFns,
             {"RwTextureGetFindCallBack()->sentinel",
              "RwTextureSetFindCallBack(FindTextureCB)",
              "RwTextureSetFindCallBack(sentinel)",
              "RwTextureSetFindCallBack(null)"},
             {"NewTask"},
             "b65 commontexd use+stop+stop",
             [&](int side, Fix& F, Resp65 fn) {
                 fn(F.entA, nullptr, nullptr, nullptr);
                 stopFns[side](F.entA, nullptr, nullptr, nullptr);
                 stopFns[side](F.entA, nullptr, nullptr, nullptr);
             });
}
