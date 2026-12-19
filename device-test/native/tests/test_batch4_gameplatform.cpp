// Batch4 Game/Other + Platform/Input — gdtor qualified
// pairAt, sink seberang direkam (pengungkapan penuh).
//
// Basis audit: HEAD 937a7a8 (verified 12.636/18.265, ADB
// offline). Pool reversed belum terklaim regex DT_TEST di
// slice ini: hitungan naif nama polos Game/Other 63 +
// Platform/Input 6; sesudah klaim qualified gdtor batch1/2
// (nama@alamat) dihitung, sisa sejati 46 + 4 = 50 baris,
// semuanya kategori yang ditolak per simbol di batch1-3:
// 27 fragmen e843419@ (bukan fungsi: 1 instruksi + b ke
// tengah badan induk, tidak pernah ret), 6 thunk Rs 4 byte
// skeleton (b PLT: RsTimer, RsWindowSetText,
// RsCameraShowRaster, RsCameraBeginUpdate,
// RsPathnameDestroy, RsPathnameCreate), 6 D0 brk#1/delete-
// only (CWidgetList, CBugstarInterface, CNetworkPC, CHID,
// CHIDJoystick, CHIDKeyboard), __on_dlclose + atexit
// (teardown/registrasi tak teramati asimetris), gdtor bare-
// ret gamelogic 0x2332A0, dan 8 gdtor tanpa body rev
// beralamat eksplisit. Ditolak per simbol tetap ditolak:
// gate/skeleton/seberang sink tidak diklaim di sini.
//
// Sudut baru batch4: 8 gdtor terakhir itu kini punya body
// rev beralamat terbukti — diimplementasikan dari disasm
// ab39a4ce di L03/L05 GlobalCtors (GlobalArrayDtor_*,
// host test test_lib_l03/l05_global_ctors hijau: urutan
// sink terbalik + offset + vptr persis). Badan daun PLT:
// semua sink direct PLT/GOT ke callee verified
// (CAESoundD1, CPedGroupIntelligence/Membership Flush,
// CTaskComplexSequence Flush, CTaskComplexD2, CMatrixD1,
// CAEWaterCannonAudioEntity Terminate) atau terklaim
// batch1-3 (CColModelD1, reversed) dan sink seberang itu
// direkam identik di kedua sisi; isi sink TIDAK diklaim.
// File ini mengklaim tepat 8 simbol itu, qualified
// nama@alamat, tepat 1 baris ledger per klaim, literal di
// DT_TEST, pairAt orig base+alamat ledger / rev nama
// gtasa_lib_l03/l05. Verified TIDAK naik dari file ini;
// hanya A/B perangkat yang menaikkannya.
//
// Recorder: GOT sink dipatch kedua DSO (nama polos + rev_),
// log argumen ternormalisasi tag array+offset; recorder
// khusus membaca vptr yang baru ditulis badan sebelum sink
// (Terminate: vptr watercannon; CAESoundD1: vptr audio di
// arg-0x10; TaskSequence Flush: vptr sequence) sehingga
// urutan tulis-vptr->sink ikut terbedakan. Setup gagal
// eksplisit bila fn orig != base+alamat ledger, storage
// rev hilang, slot GOT data orig/rev tidak menunjuk
// storage sisi yang benar, atau slot sink <1 per sisi.
// Array di-seed pola identik per sisi, disimpan/dipulihkan
// utuh sesudah case. Mutasi: hook perekam menimpa vptr
// elemen berikutnya (badan wajib menimpanya lagi sebelum
// sink berikutnya) + mengubah byte isi array. Reentransi:
// hook memanggil gdtor lain bersarang sekali.
//
// BELUM TERBUKTI: belum dibangun APK, belum jalan perangkat
// (ADB offline), verified tetap 12.636. Resolusi nama rev
// body/global/vtable/sink di libdtrev (redefine rev_)
// belum terbukti sampai build integrator; setup di atas
// gagal eksplisit bila tidak sesuai, bukan false-pass.
// Cabang tak terjangkau skrip dan isi sink tidak diklaim.
// Integrator: regen cases/ledger lalu run batch4.
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <map>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace b4 {

// ------------------------------------------------ outcome
std::vector<std::string> g_out;
bool g_inClaim = false;
bool g_inRec = false;
// Meyers (batch34 cluster B): .init_array libdtrev dineuter,
// jadi global std::map ter-nol tidak valid (rb-tree header
// harus menunjuk dirinya); function-local static guard-init jalan.
auto& countMap() {
    static std::map<std::string, int> m;
    return m;
}
std::string g_hookSink;
int g_hookOcc = 0;
std::function<void()> g_hook;
bool g_hookDone = true;

std::string num(long long v) { return std::to_string(v); }
void out(const std::string& s) { g_out.push_back(s); }
bool active() { return g_inClaim && !g_inRec; }
struct ClaimScope {
    bool saved;
    ClaimScope() : saved(g_inClaim) { g_inClaim = true; }
    ~ClaimScope() { g_inClaim = saved; }
};

struct Fab {
    const unsigned char* base;
    size_t size;
    std::string tag;
};
std::vector<Fab> g_fabs;
void regFab(const void* p, size_t n, const std::string& tag) {
    g_fabs.push_back({static_cast<const unsigned char*>(p), n, tag});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (const Fab& f : g_fabs)
        if (q >= f.base && q < f.base + f.size)
            return f.tag + "+" + num((long long)(q - f.base));
    return "asing";
}
template <typename T> T atc(const void* p, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}
void logSink(const std::string& s) {
    g_inRec = true;
    out(s);
    g_inRec = false;
}
int nextCount(const std::string& name) { return ++countMap()[name]; }
void maybeHook(const std::string& name, int occ) {
    if (g_hookDone || name != g_hookSink || occ != g_hookOcc || !g_hook)
        return;
    g_hookDone = true;
    logSink("mutasi(" + name + "#" + num(occ) + ")");
    bool savedRec = g_inRec;
    g_inRec = false;
    g_hook();
    g_inRec = savedRec;
    logSink("mutasi-selesai");
}
void setHook(const std::string& sink, int occ,
             std::function<void()> fn) {
    g_hookSink = sink;
    g_hookOcc = occ;
    g_hook = std::move(fn);
    g_hookDone = false;
}
void resetScript() {
    g_out.clear();
    countMap().clear();
    g_fabs.clear();
    g_hook = nullptr;
    g_hookDone = true;
    g_inClaim = false;
    g_inRec = false;
}

// ------------------------------------------------ GOT patch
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
            // Hanya slot GOT asli; ABS64 entri vtable
            // (mis. CTaskComplexD2) bukan slot GOT dan
            // tidak di-patch/validasi (cluster C
            // crash-lapis2 batch35).
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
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
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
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
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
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

struct Claim {
    uintptr_t addr;
    void* fn[2] = {nullptr, nullptr};
};
struct Glob {
    const char* name;    // nama polos (slot GOT orig)
    uintptr_t origAddr;  // alamat symtab orig
    const char* revName; // rev_<nama> storage rev
    size_t size;
    bool saveRestore;    // array: ya; vtable: tidak
    const char* tag;
    void* storage[2] = {nullptr, nullptr};
    std::vector<unsigned char> saved[2] = {};
};
struct Sink {
    const char* mangled;
    const char* label;
    void* rec;
};

// Setup: fn orig = base+alamat ledger persis, global orig
// in-place + rev revNamed, slot GOT data menunjuk storage
// sisi yang benar, sink dipatch perekam kedua DSO (wajib
// >=1 slot per sisi). Gagal = check eksplisit, bukan skip.
bool setup(dt::Ctx& c, Sides& s, std::vector<Claim>& claims,
           std::vector<Glob>& globs,
           const std::vector<Sink>& sinks, const char* what) {
    bool ok = true;
    for (auto& cl : claims)
        if (!cl.fn[0] || !cl.fn[1]) ok = false;
    c.check(ok, (std::string(what) + " fn orig/rev").c_str());
    if (!ok) return false;
    uintptr_t base = dsoBase(claims[0].fn[0]);
    ok = base != 0;
    for (auto& cl : claims)
        ok = ok &&
             reinterpret_cast<uintptr_t>(cl.fn[0]) == base + cl.addr;
    c.check(ok, (std::string(what) + " orig alamat ledger").c_str());
    if (!ok) return false;
    for (auto& g : globs) {
        g.storage[0] = reinterpret_cast<void*>(base + g.origAddr);
        g.storage[1] = c.revNamedFn(g.revName);
        if (!g.storage[1]) ok = false;
    }
    for (auto& g : globs) {
        int foundOrig = 0, foundRev = 0;
        for (void** slot : findGotSlots(claims[0].fn[0], g.name)) {
            ++foundOrig;
            if (*slot != g.storage[0]) ok = false;
        }
        for (void** slot : findGotSlots(claims[0].fn[1], g.revName)) {
            ++foundRev;
            if (*slot != g.storage[1]) ok = false;
        }
        for (void** slot : findGotSlots(claims[0].fn[1], g.name)) {
            ++foundRev;
            if (*slot != g.storage[1]) ok = false;
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    c.check(ok, (std::string(what) + " global+slot GOT data").c_str());
    if (!ok) return false;
    for (const Sink& sk : sinks) {
        int found[2] = {0, 0};
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                sk.mangled, std::string("rev_") + sk.mangled};
            for (const std::string& n : names)
                for (void** slot :
                     findGotSlots(claims[0].fn[side], n.c_str())) {
                    ++found[side];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, sk.rec))
                        ok = false;
                }
        }
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, (std::string(what) + " slot GOT sink " +
                       sk.label)
                          .c_str());
        if (!good) ok = false;
    }
    if (!ok) return false;
    for (auto& g : globs)
        if (g.saveRestore)
            for (int side = 0; side < 2; ++side)
                g.saved[side].assign(
                    static_cast<unsigned char*>(g.storage[side]),
                    static_cast<unsigned char*>(g.storage[side]) +
                        g.size);
    return true;
}
void restoreGlobs(std::vector<Glob>& globs) {
    for (auto& g : globs)
        if (g.saveRestore)
            for (int side = 0; side < 2; ++side)
                if (!g.saved[side].empty())
                    std::memcpy(g.storage[side], g.saved[side].data(),
                                g.size);
}

// Oracle: log kedua sisi identik + want hadir + absent absen.
template <typename Seed, typename Run, typename Snap>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Seed&& seed, Run&& run, Snap&& snap) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        resetScript();
        seed(side);
        run(side);
        snap(side);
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
    for (const std::string& w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    for (const std::string& w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    c.check(true, what);
}

// Seed per sisi: pola identik di array + fabrikasi tag
// (array + vtable) agar arg/vptr ternormalisasi offset.
void seedGlobs(std::vector<Glob>& globs, int side) {
    for (auto& g : globs) {
        regFab(g.storage[side], g.size, g.tag);
        if (!g.saveRestore) continue;
        auto* p = static_cast<unsigned char*>(g.storage[side]);
        for (size_t j = 0; j < g.size; ++j)
            p[j] = (unsigned char)((j * 17 + 9) & 0xFF);
    }
}

// ------------------------------------------------ perekam
// Semua sink void(void*). Di luar klaim: no-op.
template <const char* L> void recV_P(void* p) {
    if (!active()) return;
    int occ = nextCount(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + ")");
    maybeHook(L, occ);
}
// CAESoundD1: vptr audio entity di arg-0x10 (garages elem+0,
// watercannon sub+0) wajib sudah ditulis badan.
void recSound(void* p) {
    if (!active()) return;
    int occ = nextCount("CAESoundD1");
    const void* v = atc<const void*>(p, -0x10);
    logSink("CAESoundD1[sink](" + ptrTag(p) + ",vptr=" + ptrTag(v) +
            ")");
    maybeHook("CAESoundD1", occ);
}
// Terminate: vptr watercannon di arg+0 wajib sudah ditulis.
void recTerminate(void* p) {
    if (!active()) return;
    int occ = nextCount("Terminate");
    const void* v = atc<const void*>(p, 0);
    logSink("Terminate[sink](" + ptrTag(p) + ",vptr=" + ptrTag(v) +
            ")");
    maybeHook("Terminate", occ);
}
// CTaskComplexSequence Flush: vptr sequence di arg+0.
void recTaskFlush(void* p) {
    if (!active()) return;
    int occ = nextCount("TaskSeqFlush");
    const void* v = atc<const void*>(p, 0);
    logSink("TaskSeqFlush[sink](" + ptrTag(p) + ",vptr=" + ptrTag(v) +
            ")");
    maybeHook("TaskSeqFlush", occ);
}

extern const char kCColModelD1[] = "CColModelD1";
extern const char kCMatrixD1[] = "CMatrixD1";
extern const char kIntelFlush[] = "IntelFlush";
extern const char kMemberFlush[] = "MemberFlush";
extern const char kTaskComplexD2[] = "TaskComplexD2";

#define SINK(mangled, label, rec) \
    { mangled, label, reinterpret_cast<void*>(rec) }

} // namespace b4

DT_TEST(batch4_gameplatform, batch4_gdtor_l03,
        "__cxx_global_array_dtor@0x232E84",
        "__cxx_global_array_dtor@0x2333EC",
        "__cxx_global_array_dtor@0x239240",
        "__cxx_global_array_dtor@0x239BCC") {
    using namespace b4;
    using Fn = void (*)();
    Fn o[4] = {}, r[4] = {};
    if (!c.pairAt<Fn>(0x232E84,
                      "rev__ZN13gtasa_lib_l0329GlobalArrayDtor_"
                      "TempColModelsEv",
                      o[0], r[0]))
        return;
    if (!c.pairAt<Fn>(0x2333EC,
                      "rev__ZN13gtasa_lib_l0323GlobalArrayDtor_"
                      "GaragesEv",
                      o[1], r[1]))
        return;
    if (!c.pairAt<Fn>(0x239240,
                      "rev__ZN13gtasa_lib_l0321GlobalArrayDtor_"
                      "GlassEv",
                      o[2], r[2]))
        return;
    if (!c.pairAt<Fn>(0x239BCC,
                      "rev__ZN13gtasa_lib_l0327GlobalArrayDtor_"
                      "WaterCannonEv",
                      o[3], r[3]))
        return;
    std::vector<Claim> claims = {
        {0x232E84, {reinterpret_cast<void*>(o[0]),
                    reinterpret_cast<void*>(r[0])}},
        {0x2333EC, {reinterpret_cast<void*>(o[1]),
                    reinterpret_cast<void*>(r[1])}},
        {0x239240, {reinterpret_cast<void*>(o[2]),
                    reinterpret_cast<void*>(r[2])}},
        {0x239BCC, {reinterpret_cast<void*>(o[3]),
                    reinterpret_cast<void*>(r[3])}},
    };
    std::vector<Glob> globs = {
        {"_ZN14CTempColModels17ms_colModelCutObjE", 0x976100,
         "rev__ZN14CTempColModels17ms_colModelCutObjE", 20 * 0x38,
         true, "ms_colModelCutObj"},
        {"_ZN8CGarages8aGaragesE", 0x9825B8,
         "rev__ZN8CGarages8aGaragesE", 50 * 0xF4, true, "aGarages"},
        {"_ZN6CGlass11aGlassPanesE", 0xCE1C88,
         "rev__ZN6CGlass11aGlassPanesE", 45 * 0x78, true,
         "aGlassPanes"},
        {"_ZN13CWaterCannons8aCannonsE", 0xD20880,
         "rev__ZN13CWaterCannons8aCannonsE", 3 * 0x3F8, true,
         "aCannons"},
        {"_ZTV14CAEAudioEntity", 0x82F580,
         "rev__ZTV14CAEAudioEntity", 0x40, false,
         "vtableCAEAudioEntity"},
        {"_ZTV25CAEWaterCannonAudioEntity", 0x82F860,
         "rev__ZTV25CAEWaterCannonAudioEntity", 0x40, false,
         "vtableCAEWaterCannonAudioEntity"},
    };
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN9CColModelD1Ev", "CColModelD1",
                     &recV_P<kCColModelD1>),
                SINK("_ZN8CAESoundD1Ev", "CAESoundD1", &recSound),
                SINK("_ZN7CMatrixD1Ev", "CMatrixD1",
                     &recV_P<kCMatrixD1>),
                SINK("_ZN25CAEWaterCannonAudioEntity9TerminateEv",
                     "Terminate", &recTerminate)},
               "batch4_gdtor_l03"))
        return;
    auto snap = [&](int side) {
        out("state l03 col=" + num(countMap()["CColModelD1"]) +
            ",sound=" + num(countMap()["CAESoundD1"]) +
            ",matrix=" + num(countMap()["CMatrixD1"]) +
            ",term=" + num(countMap()["Terminate"]));
        // vptr akhir: garages elem0/49 + water sub0 = audio.
        // Audio subobject garage di elem+0x54 (disasm
        // orig gdtor 0x2333EC; batch36).
        const void* v0 =
            atc<const void*>(globs[1].storage[side], 0x54);
        const void* v49 = atc<const void*>(
            globs[1].storage[side], 49 * 0xF4 + 0x54);
        const void* vw =
            atc<const void*>(globs[3].storage[side], 0x330);
        out("state vptr garage0=" + ptrTag(v0) +
            ",garage49=" + ptrTag(v49) + ",water0=" + ptrTag(vw));
    };
    script(c,
           {"CColModelD1[sink](ms_colModelCutObj+1064)",
            "CColModelD1[sink](ms_colModelCutObj+0)",
            "CAESoundD1[sink](aGarages+12056,vptr="
            "vtableCAEAudioEntity+16)",
            "CAESoundD1[sink](aGarages+100,vptr="
            "vtableCAEAudioEntity+16)",
            "CMatrixD1[sink](aGlassPanes+5280)",
            "CMatrixD1[sink](aGlassPanes+0)",
            "Terminate[sink](aCannons+2848,vptr="
            "vtableCAEWaterCannonAudioEntity+16)",
            "CAESoundD1[sink](aCannons+2864,vptr="
            "vtableCAEAudioEntity+16)",
            "Terminate[sink](aCannons+816,vptr="
            "vtableCAEWaterCannonAudioEntity+16)",
            "state l03 col=20,sound=53,matrix=45,term=3",
            "state vptr garage0=vtableCAEAudioEntity+16,"
            "garage49=vtableCAEAudioEntity+16,"
            "water0=vtableCAEAudioEntity+16"},
           {"asing"}, "b4 gdtor_l03 semua",
           [&](int side) { seedGlobs(globs, side); },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 4; ++i) (side ? r[i] : o[i])();
           },
           snap);
    // Mutasi: di CAESoundD1#1 (garage49) timpa vptr garage48
    // + byte isi aGlassPanes; badan garages wajib menulis
    // ulang vptr garage48 sebelum CAESoundD1#2.
    script(c,
           {"mutasi(CAESoundD1#1)",
            "CAESoundD1[sink](aGarages+11812,vptr="
            "vtableCAEAudioEntity+16)",
            "state mutasi byte=90"},
           {"asing"}, "b4 gdtor_l03 mutasi-vptr",
           [&](int side) {
               seedGlobs(globs, side);
               setHook("CAESoundD1", 1, [&, side] {
                   auto* g = static_cast<unsigned char*>(
                       globs[1].storage[side]);
                   void* marker = nullptr;
                   std::memcpy(g + 48 * 0xF4 + 0x54, &marker,
                               sizeof(marker));
                   static_cast<unsigned char*>(
                       globs[2].storage[side])[8] = 0x5A;
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[1] : o[1])();
               out("state mutasi byte=" +
                   num(static_cast<unsigned char*>(
                       globs[2].storage[side])[8]));
           },
           snap);
    // Reentransi: gdtor Glass bersarang di CColModelD1#1.
    script(c,
           {"mutasi(CColModelD1#1)",
            "CMatrixD1[sink](aGlassPanes+5280)",
            "state l03 col=20,sound=0,matrix=45,term=0"},
           {"asing"}, "b4 gdtor_l03 reentransi",
           [&](int side) {
               seedGlobs(globs, side);
               setHook("CColModelD1", 1, [&, side] {
                   ClaimScope sc;
                   (side ? r[2] : o[2])();
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[0] : o[0])();
           },
           snap);
    restoreGlobs(globs);
}

DT_TEST(batch4_gameplatform, batch4_gdtor_l05,
        "__cxx_global_array_dtor@0x236ED8",
        "__cxx_global_array_dtor@0x23755C",
        "__cxx_global_array_dtor@0x237F7C",
        "__cxx_global_array_dtor@0x238EB4") {
    using namespace b4;
    using Fn = void (*)();
    Fn o[4] = {}, r[4] = {};
    if (!c.pairAt<Fn>(0x236ED8,
                      "rev__ZN13gtasa_lib_l0524GlobalArrayDtor_"
                      "PedGroupEv",
                      o[0], r[0]))
        return;
    if (!c.pairAt<Fn>(0x23755C,
                      "rev__ZN13gtasa_lib_l0525GlobalArrayDtor_"
                      "TaskBasicEv",
                      o[1], r[1]))
        return;
    if (!c.pairAt<Fn>(0x237F7C,
                      "rev__ZN13gtasa_lib_l0523GlobalArrayDtor_"
                      "VehicleEv",
                      o[2], r[2]))
        return;
    if (!c.pairAt<Fn>(0x238EB4,
                      "rev__ZN13gtasa_lib_l0521GlobalArrayDtor_"
                      "FluffEv",
                      o[3], r[3]))
        return;
    std::vector<Claim> claims = {
        {0x236ED8, {reinterpret_cast<void*>(o[0]),
                    reinterpret_cast<void*>(r[0])}},
        {0x23755C, {reinterpret_cast<void*>(o[1]),
                    reinterpret_cast<void*>(r[1])}},
        {0x237F7C, {reinterpret_cast<void*>(o[2]),
                    reinterpret_cast<void*>(r[2])}},
        {0x238EB4, {reinterpret_cast<void*>(o[3]),
                    reinterpret_cast<void*>(r[3])}},
    };
    std::vector<Glob> globs = {
        {"_ZN10CPedGroups9ms_groupsE", 0xC89C20,
         "rev__ZN10CPedGroups9ms_groupsE", 8 * 0x4A0, true,
         "ms_groups"},
        {"_ZN14CTaskSequences15ms_taskSequenceE", 0xC9CB90,
         "rev__ZN14CTaskSequences15ms_taskSequenceE", 64 * 0x70,
         true, "ms_taskSequence"},
        {"_ZN8CVehicle18m_aSpecialColModelE", 0xCB3098,
         "rev__ZN8CVehicle18m_aSpecialColModelE", 4 * 0x38, true,
         "m_aSpecialColModel"},
        {"_ZN11CEscalators6aArrayE", 0xCC7F18,
         "rev__ZN11CEscalators6aArrayE", 32 * 0x208, true,
         "aArray"},
        {"_ZTV20CTaskComplexSequence", 0x835108,
         "rev__ZTV20CTaskComplexSequence", 0x40, false,
         "vtableCTaskComplexSequence"},
    };
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN21CPedGroupIntelligence5FlushEv",
                     "IntelFlush", &recV_P<kIntelFlush>),
                SINK("_ZN19CPedGroupMembership5FlushEv",
                     "MemberFlush", &recV_P<kMemberFlush>),
                SINK("_ZN20CTaskComplexSequence5FlushEv",
                     "TaskSeqFlush", &recTaskFlush),
                SINK("_ZN12CTaskComplexD2Ev", "TaskComplexD2",
                     &recV_P<kTaskComplexD2>),
                SINK("_ZN9CColModelD1Ev", "CColModelD1",
                     &recV_P<kCColModelD1>),
                SINK("_ZN7CMatrixD1Ev", "CMatrixD1",
                     &recV_P<kCMatrixD1>)},
               "batch4_gdtor_l05"))
        return;
    auto snap = [&](int side) {
        (void)side;
        out("state l05 intel=" + num(countMap()["IntelFlush"]) +
            ",member=" + num(countMap()["MemberFlush"]) +
            ",flush=" + num(countMap()["TaskSeqFlush"]) +
            ",taskd2=" + num(countMap()["TaskComplexD2"]) +
            ",col=" + num(countMap()["CColModelD1"]) +
            ",matrix=" + num(countMap()["CMatrixD1"]));
    };
    script(c,
           {"IntelFlush[sink](ms_groups+8384)",
            "MemberFlush[sink](ms_groups+8304)",
            "IntelFlush[sink](ms_groups+96)",
            "MemberFlush[sink](ms_groups+16)",
            "TaskSeqFlush[sink](ms_taskSequence+7056,vptr="
            "vtableCTaskComplexSequence+16)",
            "TaskComplexD2[sink](ms_taskSequence+7056)",
            "TaskSeqFlush[sink](ms_taskSequence+0,vptr="
            "vtableCTaskComplexSequence+16)",
            "CColModelD1[sink](m_aSpecialColModel+168)",
            "CColModelD1[sink](m_aSpecialColModel+0)",
            "CMatrixD1[sink](aArray+16168)",
            "CMatrixD1[sink](aArray+48)",
            "state l05 intel=8,member=8,flush=64,taskd2=64,"
            "col=4,matrix=32"},
           {"asing"}, "b4 gdtor_l05 semua",
           [&](int side) { seedGlobs(globs, side); },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 4; ++i) (side ? r[i] : o[i])();
           },
           snap);
    // Mutasi: di TaskSeqFlush#1 (elem63) timpa vptr elem62 +
    // byte isi ms_groups; badan wajib menulis ulang vptr
    // elem62 sebelum TaskSeqFlush#2.
    script(c,
           {"mutasi(TaskSeqFlush#1)",
            "TaskSeqFlush[sink](ms_taskSequence+6944,vptr="
            "vtableCTaskComplexSequence+16)",
            "state mutasi byte=90"},
           {"asing"}, "b4 gdtor_l05 mutasi-vptr",
           [&](int side) {
               seedGlobs(globs, side);
               setHook("TaskSeqFlush", 1, [&, side] {
                   auto* e = static_cast<unsigned char*>(
                       globs[1].storage[side]);
                   void* marker = nullptr;
                   std::memcpy(e + 62 * 0x70, &marker,
                               sizeof(marker));
                   static_cast<unsigned char*>(
                       globs[0].storage[side])[8] = 0x5A;
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[1] : o[1])();
               out("state mutasi byte=" +
                   num(static_cast<unsigned char*>(
                       globs[0].storage[side])[8]));
           },
           snap);
    // Reentransi: gdtor Vehicle bersarang di IntelFlush#1.
    script(c,
           {"mutasi(IntelFlush#1)",
            "CColModelD1[sink](m_aSpecialColModel+168)",
            "state l05 intel=8,member=8,flush=0,taskd2=0,"
            "col=4,matrix=0"},
           {"asing"}, "b4 gdtor_l05 reentransi",
           [&](int side) {
               seedGlobs(globs, side);
               setHook("IntelFlush", 1, [&, side] {
                   ClaimScope sc;
                   (side ? r[2] : o[2])();
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[0] : o[0])();
           },
           snap);
    restoreGlobs(globs);
}
