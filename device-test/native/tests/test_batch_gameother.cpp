// Differential A/B batch besar: subsystem Game/Other saja.
// HEAD 19e95df. Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris): sisa Game/Other
// belum-terklaim tepat 98 baris / 12.584 byte, semua
// `reversed`, tepat 1 baris ledger per simbol klaim di bawah
// (gdtor nama duplikat diklaim qualified + pairAt). Case
// tak-terlihat regex (jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture) diperiksa: simbol
// belum-terklaimnya hanya jpeg_fdct_float/jpeg_make_c_derived
// _tbl/NvCreateTextureFromHHDDSImage, tidak ada yang diklaim
// di sini dan tidak ada klaim di bawah yang ada di 4 case itu.
//
// Klaim file ini: 35 simbol, 10 case (daftar literal di
// header bawah). Pola sama dikelompokkan, tiap simbol
// dipanggil literal di body case-nya dan dibedakan oracle
// log+state+model-check (want/absent) per skrip:
//   Rs message/init/preset/load/model-path (10),
//   CdStreamClose+InitThread (2), D0 deleting-dtor (6),
//   __cxx_global_array_dtor daun (15), SecuromStateDisplay
//   (1), PadHandler (1).
//
// Alasan baru terhadap label blanket wave39-171 (Rs*/skeleton,
// CdStream selain Sync, D0 deleting-dtor, gdtor non-bare-ret,
// Securom): badan-badan ini terbukti daun di disasm ab39a4ce
// -- semua sink lewat PLT/GOT (perekam GOT kedua DSO), tanpa
// direct-bl ke badan tak-terintersepsi, global di-seed
// in-place per sisi, fabrikasi per sisi. Isi seberang sink
// tidak diklaim; sink string/file/engine yang harus
// berperilaku agar badan lanjut (strcpy/strcat/strlen/
// sprintf/sscanf-model/fgets/isprint/memset/malloc-fabrikasi)
// adalah semantik perekam yang dinyatakan, bukan klaim.
// Ditolak per simbol tetap ditolak, TIDAK diklaim di sini:
// CdStreamOpen/RemoveImages/Shutdown/Read, SetIfInteriorIpl
// IsRequired, DoGameRestart/DoGameState, GetGTA3ImgSize,
// GetModelFromName (wave171). Juga tidak diklaim: gate/
// skeleton 4-byte Rs* stub + CNetworkPC D0 delete-only,
// D0 brk#1 (CWidgetList/CBugstarInterface), e843419@* 27
// fragmen (bukan fungsi, lanjut badan induk), gdtor lain
// (Events baca isi+delete vtable, TempColModels/garages/
// glass/watercannon tanpa badan rev teralamat, PedGroup/
// TaskBasic/Vehicle/fluff nama rev belum terbukti),
// RsEventHandler/RsSetNext/RsSetPrevious/RsSavePresetView/
// CdStreamInit/CdStreamThread (direct-bl), atexit/
// __on_dlclose (registrasi/teardown tak teramati asimetris).
//
// Bukti badan TERAMATI disasm/relokasi libGTASA.so ab39a4ce
// (sha256 cocok, samptest jniLibs; alamat+ukuran = ledger;
// hash terkunci 12527bfd BELUM TERBUKTI untuk rincian ini):
// tiap klaim diverifikasi setup = base+alamat ledger persis,
// slot GOT data orig menunjuk storage orig, slot GOT fungsi
// dipatch perekam kedua DSO (nama polos + rev_), setup gagal
// eksplisit bila fn/global/slot hilang atau slot polos di DSO
// rev menunjuk storage selain rev. Global disimpan/
// dipulihkan utuh sesudah case (gdtor: array tidak di-seed,
// hash kepala array dicatat; badan terbukti tidak menulis
// isi array selain sink perekam). Flag reentransi
// disimpan/dipulihkan di ClaimScope agar sink luar sesudah
// reentransi tetap terekam. Mutasi perekam eksplisit per
// skrip (sekali, sink+hitungan dinyatakan, hasil sink
// ditangkap sebelum mutasi) + reentransi klaim di sink.
// Asimetri dinyatakan: alamat storage/fabrikasi/stack dan
// string literal berbeda antar sisi; perekam mencatat tag
// fabrikasi/offset global/isi string/bit float persis.
//
// Source fix gelombang ini (terbukti disasm): L06
// GlobalArrayDtor_specialfx melewatkan base elemen, orig
// 0x2398D4 arg pertama base+0x1648=31*0xB8+0x40 (subobjek
// CMatrix) -- diperbaiki +0x40, host test L06 disesuaikan.
// Divergensi lain tidak ditemukan dari source/disasm;
// BELUM TERBUKTI di perangkat (belum build APK/run;
// verified tidak naik karena file ini ditulis). Integrator:
// regen cases.inc/ledger.inc lewat gen_includes.py.
//
// Klaim literal:
//  bgo_rs_message: _Z14RsErrorMessagePKc 0x5D4838,
//    _Z16RsWarningMessagePKc 0x5D48A4
//  bgo_rs_init_term: _Z12RsInitializev 0x5D4BA4,
//    _Z13RsRwTerminatev 0x5D4AB4, _Z14RsRwInitializePv 0x5D4ACC
//  bgo_rs_preset_core: _Z15RsSetPresetViewP8RwCamerai
//    0x5D4D80, _Z20RsDestroyPresetViewsv 0x5D4F04,
//    _Z26RsGetPresetViewDescriptionv 0x5D526C
//  bgo_rs_load_preset: _Z17RsLoadPresetViewsv 0x5D4F5C
//  bgo_rs_model_texture_path: _Z21RsSetModelTexturePathPKc
//    0x5D4BE4
//  bgo_cdstream: _Z13CdStreamClosei 0x38B030,
//    _Z18CdStreamInitThreadv 0x38A900
//  bgo_d0_deleters: _ZN10CBugstarPCD0Ev 0x49E8DC,
//    _ZN11CHandObjectD0Ev 0x53B804,
//    _ZN13CEmergencyPedD0Ev 0x594AA4,
//    _ZN17CWidgetPlayerInfoD0Ev 0x37E73C,
//    _ZN19CWidgetRouletteSpinD0Ev 0x3877B0,
//    _ZN15CWidgetListShopD0Ev 0x37BCCC
//  bgo_gdtor_a: __cxx_global_array_dtor.12@0x233658,
//    __cxx_global_array_dtor@0x235AA8,
//    __cxx_global_array_dtor.4@0x235AD4,
//    __cxx_global_array_dtor.6@0x235B24,
//    __cxx_global_array_dtor.8@0x235B74,
//    __cxx_global_array_dtor.10@0x235F38,
//    __cxx_global_array_dtor@0x236448,
//    __cxx_global_array_dtor.3@0x236490
//  bgo_gdtor_b: __cxx_global_array_dtor@0x239094,
//    __cxx_global_array_dtor.4@0x2390C8,
//    __cxx_global_array_dtor@0x23445C,
//    __cxx_global_array_dtor@0x234884,
//    __cxx_global_array_dtor@0x235D58,
//    __cxx_global_array_dtor@0x235EC4,
//    __cxx_global_array_dtor@0x2398D4
//  bgo_securom_pad: _Z19SecuromStateDisplayv 0x70BB28,
//    _ZL10PadHandler7RsEventPv 0x709D5C

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace bgo {

// ------------------------------------------------------------- outcome
std::vector<std::string> g_out;
int g_side = 0;
bool g_inClaim = false;
bool g_inRec = false;
// Meyers (batch34 cluster B): .init_array libdtrev dineuter,
// jadi global std::map ter-nol tidak valid (rb-tree header
// harus menunjuk dirinya); function-local static guard-init jalan.
auto& countMap() {
    static std::map<std::string, int> m;
    return m;
}
auto& retIMap() {
    static std::map<std::string, std::vector<long long>> m;
    return m;
}
auto& retPMap() {
    static std::map<std::string, std::vector<void*>> m;
    return m;
}
auto& retIdxIMap() {
    static std::map<std::string, size_t> m;
    return m;
}
auto& retIdxPMap() {
    static std::map<std::string, size_t> m;
    return m;
}
std::string g_hookSink;
int g_hookOcc = 0;
std::function<void()> g_hook;
bool g_hookDone = true;

std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%08x", v);
    return b;
}
std::string fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return hex32(u);
}
void out(const std::string& s) { g_out.push_back(s); }
bool active() { return g_inClaim && !g_inRec; }
struct ClaimScope {
    bool saved;
    ClaimScope() : saved(g_inClaim) { g_inClaim = true; }
    ~ClaimScope() { g_inClaim = saved; }
};

// Fabrikasi terdaftar per skrip: ptr -> tag+offset.
struct Fab {
    const unsigned char* base;
    size_t size;
    std::string tag;
};
std::vector<Fab> g_fabs;
auto& fnTagsMap() { // Meyers, lihat countMap di atas
    static std::map<const void*, std::string> m;
    return m;
}
void regFab(const void* p, size_t n, const std::string& tag) {
    g_fabs.push_back({static_cast<const unsigned char*>(p), n, tag});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    auto it = fnTagsMap().find(p);
    if (it != fnTagsMap().end()) return it->second;
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (const Fab& f : g_fabs)
        if (q >= f.base && q < f.base + f.size)
            return f.tag + "+" + num((long long)(q - f.base));
    return "asing";
}
std::string cstrTag(const char* p) {
    if (!p) return "NULL";
    std::string s = "\"";
    for (size_t i = 0; i < 240 && p[i]; ++i) {
        unsigned char ch = (unsigned char)p[i];
        if (ch >= 0x20 && ch < 0x7f && ch != '"' && ch != '\\')
            s += (char)ch;
        else {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02x", ch);
            s += b;
        }
    }
    return s + "\"";
}
std::string vecTag(const float* p) {
    if (!p) return "NULL";
    return "(" + fbits(p[0]) + "," + fbits(p[1]) + "," +
           fbits(p[2]) + ")";
}
void logSink(const std::string& s) {
    g_inRec = true;
    out(s);
    g_inRec = false;
}
int nextCount(const std::string& name) { return ++countMap()[name]; }
long long presetI(const std::string& name, long long def = 0) {
    auto it = retIMap().find(name);
    if (it == retIMap().end() || it->second.empty()) return def;
    size_t& i = retIdxIMap()[name];
    long long v = it->second[i < it->second.size() ? i : it->second.size() - 1];
    ++i;
    return v;
}
void* presetP(const std::string& name) {
    auto it = retPMap().find(name);
    if (it == retPMap().end() || it->second.empty()) return nullptr;
    size_t& i = retIdxPMap()[name];
    void* v = it->second[i < it->second.size() ? i : it->second.size() - 1];
    ++i;
    return v;
}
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
void setHook(const std::string& sink, int occ, std::function<void()> fn) {
    g_hookSink = sink;
    g_hookOcc = occ;
    g_hook = std::move(fn);
    g_hookDone = false;
}
void resetScript() {
    g_out.clear();
    countMap().clear();
    retIMap().clear();
    retPMap().clear();
    retIdxIMap().clear();
    retIdxPMap().clear();
    g_fabs.clear();
    fnTagsMap().clear();
    g_hook = nullptr;
    g_hookDone = true;
    g_inClaim = false;
    g_inRec = false;
}

// ------------------------------------------------------------- GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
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
    const char* mangled;
    uintptr_t addr;
    void* fn[2] = {nullptr, nullptr};
};
struct Glob {
    const char* name;      // nama polos (slot GOT orig/rev)
    uintptr_t origAddr;    // alamat ledger/symtab orig
    const char* revName;   // rev_<nama> storage rev
    size_t size;
    bool requireGot;       // slot GOT data orig wajib ada
    bool saveRestore;      // simpan/pulihkan isi utuh
    const char* tag = nullptr; // label fabrikasi (default name)
    void* storage[2] = {nullptr, nullptr};
    std::vector<unsigned char> saved[2] = {};
};
struct Sink {
    const char* mangled;
    const char* label;
    void* rec;
};

// Setup bersama: fn orig = base+alamat ledger persis, global
// orig in-place + rev revNamed, slot GOT data menunjuk storage
// sisi yang benar, sink dipatch perekam kedua DSO (wajib
// ditemukan >=1 slot per sisi). Gagal = check eksplisit.
bool setup(dt::Ctx& c, Sides& s, std::vector<Claim>& claims,
           std::vector<Glob>& globs, const std::vector<Sink>& sinks,
           const char* what) {
    bool ok = true;
    for (auto& cl : claims)
        if (!cl.fn[0] || !cl.fn[1]) ok = false;
    c.check(ok, (std::string(what) + " fn orig/rev").c_str());
    if (!ok) return false;
    uintptr_t base = dsoBase(claims[0].fn[0]);
    ok = base != 0;
    for (auto& cl : claims)
        ok = ok && reinterpret_cast<uintptr_t>(cl.fn[0]) == base + cl.addr;
    c.check(ok, (std::string(what) + " orig alamat ledger").c_str());
    if (!ok) return false;
    for (auto& g : globs) {
        g.storage[0] = reinterpret_cast<void*>(base + g.origAddr);
        g.storage[1] = c.revNamedFn(g.revName);
        if (!g.storage[1]) ok = false;
    }
    // Slot GOT data: orig nama polos -> storage orig; rev nama
    // rev_ -> storage rev; rev nama polos (bila ada) -> storage
    // rev juga, selain itu badan rev membaca global orig.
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
        int foundRevPlain = 0;
        for (void** slot : findGotSlots(claims[0].fn[1], g.name)) {
            ++foundRevPlain;
            if (*slot != g.storage[1]) ok = false;
        }
        if (g.requireGot &&
            (foundOrig < 1 || (foundRev < 1 && foundRevPlain < 1)))
            ok = false;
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
                    if (!s.patches.back().apply(slot, sk.rec)) ok = false;
                }
        }
        bool good = found[0] >= 1 && found[1] >= 1;
        c.check(good, (std::string(what) + " slot GOT sink " + sk.label)
                          .c_str());
        if (!good) ok = false;
    }
    if (!ok) return false;
    for (auto& g : globs)
        if (g.saveRestore)
            for (int side = 0; side < 2; ++side) {
                g.saved[side].assign(
                    static_cast<unsigned char*>(g.storage[side]),
                    static_cast<unsigned char*>(g.storage[side]) + g.size);
            }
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
        g_side = side;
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
void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char b[24];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}

// ------------------------------------------------------------- perekam
// Kategori sink generik; ID = label log. Hasil preset ditangkap
// sebelum mutasi perekam. Sink di luar klaim: no-op/preset
// (libc: passthrough nyata).
#define REC_HEAD(label)                                                \
    if (!active()) return;                                             \
    int occ = nextCount(label)
template <const char* L> void recV() {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink]()");
    maybeHook(L, occ);
}
template <const char* L> void recV_P(void* p) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + ")");
    maybeHook(L, occ);
}
template <const char* L> void recV_C(const char* p) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + cstrTag(p) + ")");
    maybeHook(L, occ);
}
template <const char* L> void recV_I(int32_t a) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + num(a) + ")");
    maybeHook(L, occ);
}
template <const char* L> void recV_F(float a) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + fbits(a) + ")");
    maybeHook(L, occ);
}
template <const char* L> void recV_PI(void* p, int32_t a) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + "," + num(a) + ")");
    maybeHook(L, occ);
}
template <const char* L> void recV_PII(void* p, int32_t a, int32_t b) {
    REC_HEAD(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + "," + num(a) +
            "," + num(b) + ")");
    maybeHook(L, occ);
}
template <const char* L> int32_t recI() {
    if (!active()) return 0;
    int occ = nextCount(L);
    int32_t r = (int32_t)presetI(L);
    logSink(std::string(L) + "[sink](ret=" + num(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> void* recP() {
    if (!active()) return nullptr;
    int occ = nextCount(L);
    void* r = presetP(L);
    logSink(std::string(L) + "[sink](ret=" + ptrTag(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> int32_t recI_P(void* p) {
    if (!active()) return 0;
    int occ = nextCount(L);
    int32_t r = (int32_t)presetI(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + ",ret=" + num(r) +
            ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> int32_t recI_IP(int32_t a, void* p) {
    if (!active()) return 0;
    int occ = nextCount(L);
    int32_t r = (int32_t)presetI(L);
    logSink(std::string(L) + "[sink](" + num(a) + "," + ptrTag(p) +
            ",ret=" + num(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> int32_t recI_PII(void* p, int32_t a, int32_t b) {
    if (!active()) return 0;
    int occ = nextCount(L);
    int32_t r = (int32_t)presetI(L);
    logSink(std::string(L) + "[sink](" + ptrTag(p) + "," + num(a) +
            "," + num(b) + ",ret=" + num(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> void* recP_C(const char* p) {
    if (!active()) return nullptr;
    int occ = nextCount(L);
    void* r = presetP(L);
    logSink(std::string(L) + "[sink](" + cstrTag(p) + ",ret=" +
            ptrTag(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> void* recP_P(void* p) {
    if (!active()) return p;
    int occ = nextCount(L);
    void* r = presetP(L);
    if (!r) r = p;
    logSink(std::string(L) + "[sink](" + ptrTag(p) + ",ret=" +
            ptrTag(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> void* recP_PF(void* p, float a) {
    if (!active()) return p;
    int occ = nextCount(L);
    void* r = presetP(L);
    if (!r) r = p;
    logSink(std::string(L) + "[sink](" + ptrTag(p) + "," + fbits(a) +
            ",ret=" + ptrTag(r) + ")");
    maybeHook(L, occ);
    return r;
}
template <const char* L> void* recP_I(int32_t a) {
    if (!active()) return nullptr;
    int occ = nextCount(L);
    void* r = presetP(L);
    logSink(std::string(L) + "[sink](" + num(a) + ",ret=" + ptrTag(r) +
            ")");
    maybeHook(L, occ);
    return r;
}
// RwFrameRotate/Translate: axis/pos = 3 float fabrikasi/global.
void* recFrameRotate(void* frame, const float* axis, float angle,
                     int32_t combine) {
    if (!active()) return frame;
    int occ = nextCount("RwFrameRotate");
    logSink("RwFrameRotate[sink](" + ptrTag(frame) + ",axis=" +
            vecTag(axis) + ",angle=" + fbits(angle) + ",combine=" +
            num(combine) + ")");
    maybeHook("RwFrameRotate", occ);
    return frame;
}
void* recFrameTranslate(void* frame, const float* pos, int32_t combine) {
    if (!active()) return frame;
    int occ = nextCount("RwFrameTranslate");
    logSink("RwFrameTranslate[sink](" + ptrTag(frame) + ",pos=" +
            vecTag(pos) + ",combine=" + num(combine) + ")");
    maybeHook("RwFrameTranslate", occ);
    return frame;
}
// CRGBA ctor + SetColor/SetDropColor (by-value = ptr temp).
void recCRGBA(void* self, uint32_t r, uint32_t g, uint32_t b,
              uint32_t a) {
    if (!active()) return;
    int occ = nextCount("CRGBA");
    unsigned char bytes[4] = {(unsigned char)r, (unsigned char)g,
                              (unsigned char)b, (unsigned char)a};
    std::memcpy(self, bytes, 4);
    logSink("CRGBA[sink](" + ptrTag(self) + "," + num(r & 0xff) + "," +
            num(g & 0xff) + "," + num(b & 0xff) + "," + num(a & 0xff) +
            ")");
    maybeHook("CRGBA", occ);
}
template <const char* L> void recV_RGBA(const unsigned char* p) {
    REC_HEAD(L);
    char b[16];
    std::snprintf(b, sizeof b, "%02x%02x%02x%02x", p[0], p[1], p[2],
                  p[3]);
    logSink(std::string(L) + "[sink](rgba=" + b + ")");
    maybeHook(L, occ);
}
void recAsciiToGxt(const char* ascii, uint16_t* gxt) {
    if (!active()) return;
    int occ = nextCount("AsciiToGxtChar");
    size_t i = 0;
    for (; ascii && ascii[i] && i < 255; ++i)
        gxt[i] = (unsigned char)ascii[i];
    gxt[i] = 0;
    logSink("AsciiToGxtChar[sink](" + cstrTag(ascii) + ")");
    maybeHook("AsciiToGxtChar", occ);
}
void recPrintString(float x, float y, const uint16_t* str) {
    if (!active()) return;
    int occ = nextCount("PrintString");
    std::string s;
    for (size_t i = 0; str && str[i] && i < 240; ++i)
        s += (char)(str[i] & 0xff);
    logSink("PrintString[sink](" + fbits(x) + "," + fbits(y) + ",\"" +
            s + "\")");
    maybeHook("PrintString", occ);
}
int recSprintf(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = std::vsnprintf(buf, 256, fmt, ap);
    va_end(ap);
    if (!active()) return r;
    int occ = nextCount("sprintf");
    logSink("sprintf[sink](fmt=" + cstrTag(fmt) + ",out=" +
            cstrTag(buf) + ",ret=" + num(r) + ")");
    maybeHook("sprintf", occ);
    return r;
}
int recIsprint(int ch) {
    int r = std::isprint(ch);
    if (!active()) return r;
    int occ = nextCount("isprint");
    logSink("isprint[sink](" + num(ch) + ",ret=" + num(r != 0) + ")");
    maybeHook("isprint", occ);
    return r;
}
// Alokasi fabrikasi: preset ptr per panggilan (NULL = gagal).
// Isi tidak diinisialisasi perekam (skrip mengisi pola bila
// badan membacanya; Malloc preset view ditulis badan).
template <const char* L> void* recAlloc(size_t n) {
    if (!active()) return std::malloc(n);
    int occ = nextCount(L);
    void* r = presetP(L);
    logSink(std::string(L) + "[sink](size=" + num((long long)n) +
            ",ret=" + ptrTag(r) + ")");
    maybeHook(L, occ);
    return r;
}
void* recMemset(void* dst, int v, size_t n) {
    void* r = std::memset(dst, v, n);
    if (!active()) return r;
    int occ = nextCount("memset");
    logSink("memset[sink](" + ptrTag(dst) + "," + num(v) + "," +
            num((long long)n) + ")");
    maybeHook("memset", occ);
    return r;
}
void* recThreadLaunch(void* fn, void* param, uint32_t stack,
                      const char* name, int32_t field, int32_t prio) {
    if (!active()) return nullptr;
    int occ = nextCount("OS_ThreadLaunch");
    void* r = presetP("OS_ThreadLaunch");
    logSink("OS_ThreadLaunch[sink](fn=" + ptrTag(fn) + ",param=" +
            ptrTag(param) + ",stack=" + num(stack) + ",name=" +
            cstrTag(name) + ",field=" + num(field) + ",prio=" +
            num(prio) + ",ret=" + ptrTag(r) + ")");
    maybeHook("OS_ThreadLaunch", occ);
    return r;
}
int32_t recEngineOpen(void* params) {
    if (!active()) return 0;
    int occ = nextCount("RwEngineOpen");
    int32_t r = (int32_t)presetI("RwEngineOpen");
    void* inner = params ? *static_cast<void**>(params) : nullptr;
    logSink("RwEngineOpen[sink](param=" + ptrTag(inner) + ",ret=" +
            num(r) + ")");
    maybeHook("RwEngineOpen", occ);
    return r;
}
// Handler keyboard fabrikasi (RsGlobal.keyboard.handler).
int32_t recHandler(int32_t event, void* param) {
    if (!active()) return 0;
    int occ = nextCount("handler");
    int32_t r = (int32_t)presetI("handler", 1);
    int32_t v = param ? *static_cast<int32_t*>(param) : -1;
    logSink("handler[sink](event=" + num(event) + ",param=" +
            ptrTag(param) + ",*param=" + num(v) + ",ret=" + num(r) +
            ")");
    maybeHook("handler", occ);
    return r;
}
int32_t recHandler2(int32_t event, void* param) {
    if (!active()) return 0;
    int occ = nextCount("handler2");
    int32_t v = param ? *static_cast<int32_t*>(param) : -1;
    logSink("handler2[sink](event=" + num(event) + ",*param=" + num(v) +
            ")");
    maybeHook("handler2", occ);
    return 7;
}

// Engine string table fabrikasi (RwEngineInstance+offset):
// semantik libc nyata + log; sscanf = model dinyatakan.
char* engStrcpy(char* dst, const char* src) {
    char* r = std::strcpy(dst, src);
    if (!active()) return r;
    int occ = nextCount("engStrcpy");
    logSink("engStrcpy[sink](dst=" + ptrTag(dst) + ",src=" +
            cstrTag(src) + ")");
    maybeHook("engStrcpy", occ);
    return r;
}
char* engStrcat(char* dst, const char* src) {
    char* r = std::strcat(dst, src);
    if (!active()) return r;
    int occ = nextCount("engStrcat");
    logSink("engStrcat[sink](dst=" + ptrTag(dst) + ",src=" +
            cstrTag(src) + ",out=" + cstrTag(dst) + ")");
    maybeHook("engStrcat", occ);
    return r;
}
size_t engStrlen(const char* s) {
    size_t r = std::strlen(s);
    if (!active()) return r;
    int occ = nextCount("engStrlen");
    logSink("engStrlen[sink](" + cstrTag(s) + ",ret=" +
            num((long long)r) + ")");
    maybeHook("engStrlen", occ);
    return r;
}
int engSprintf(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int r = std::vsnprintf(buf, 256, fmt, ap);
    va_end(ap);
    if (!active()) return r;
    int occ = nextCount("engSprintf");
    logSink("engSprintf[sink](fmt=" + cstrTag(fmt) + ",out=" +
            cstrTag(buf) + ",ret=" + num(r) + ")");
    maybeHook("engSprintf", occ);
    return r;
}
// Model sscanf "%f%f%f%f%f%f%f %[^": 7 float lalu sisa string
// sebagai deskripsi; konversi = float terparse + (sisa?1:0).
int engSscanf(const char* line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    float* outs[7];
    for (int i = 0; i < 7; ++i) outs[i] = va_arg(ap, float*);
    char* desc = va_arg(ap, char*);
    va_end(ap);
    const char* p = line;
    int conv = 0;
    for (int i = 0; i < 7; ++i) {
        char* end = nullptr;
        float v = std::strtof(p, &end);
        if (end == p) break;
        *outs[i] = v;
        p = end;
        ++conv;
    }
    std::string rest;
    if (conv == 7) {
        while (*p == ' ' || *p == '\t') ++p;
        rest = p;
        if (!rest.empty()) {
            std::strncpy(desc, rest.c_str(), 63);
            desc[63] = 0;
            ++conv;
        }
    }
    if (!active()) return conv;
    int occ = nextCount("engSscanf");
    std::string vals;
    for (int i = 0; i < conv && i < 7; ++i)
        vals += (i ? "," : "") + fbits(*outs[i]);
    logSink("engSscanf[sink](line=" + cstrTag(line) + ",fmt=" +
            cstrTag(fmt) + ",conv=" + num(conv) + ",vals=" + vals +
            ",desc=" + (conv == 8 ? cstrTag(desc) : std::string("-")) +
            ")");
    maybeHook("engSscanf", occ);
    return conv;
}
// File interface fabrikasi (RwFileFunctions slot).
std::vector<std::string> g_fileLines;
size_t g_filePos = 0;
void* fileFopen(const char* name, const char* mode) {
    if (!active()) return nullptr;
    int occ = nextCount("fopen");
    void* r = presetP("fopen");
    logSink("fopen[sink](" + cstrTag(name) + "," + cstrTag(mode) +
            ",ret=" + ptrTag(r) + ")");
    maybeHook("fopen", occ);
    return r;
}
int32_t fileFclose(void* stream) {
    if (!active()) return 0;
    int occ = nextCount("fclose");
    int32_t r = (int32_t)presetI("fclose");
    logSink("fclose[sink](" + ptrTag(stream) + ",ret=" + num(r) + ")");
    maybeHook("fclose", occ);
    return r;
}
char* fileFgets(char* buf, int32_t size, void* stream) {
    if (!active()) return nullptr;
    int occ = nextCount("fgets");
    char* r = nullptr;
    std::string line;
    if (g_filePos < g_fileLines.size()) {
        line = g_fileLines[g_filePos++];
        std::strncpy(buf, line.c_str(), (size_t)size - 1);
        buf[size - 1] = 0;
        r = buf;
    }
    logSink("fgets[sink](size=" + num(size) + ",stream=" +
            ptrTag(stream) + ",ret=" +
            (r ? cstrTag(buf) : std::string("NULL")) + ")");
    maybeHook("fgets", occ);
    return r;
}
int32_t fileFputs(const char* s, void* stream) {
    if (!active()) return 0;
    int occ = nextCount("fputs");
    logSink("fputs[sink](" + cstrTag(s) + "," + ptrTag(stream) + ")");
    maybeHook("fputs", occ);
    return 1;
}

#define LBL(x) static const char kLbl_##x[] = #x
LBL(psErrorMessage); LBL(psWarningMessage); LBL(psInitialize);
LBL(RwEngineStop); LBL(RwEngineClose); LBL(RwEngineTerm);
LBL(psGetMemoryFunctions); LBL(RwEngineInit); LBL(AppEventHandler);
LBL(psInstallFileSystem); LBL(psSelectDevice);
LBL(RwEngineStart); LBL(psNativeTextureSupport);
LBL(RwTextureSetMipmapping); LBL(RwTextureSetAutoMipmapping);
LBL(psPathGetSeparator); LBL(RwImageSetPath);
LBL(RwFrameSetIdentity); LBL(RwFrameUpdateObjects);
LBL(RwCameraSetNearClipPlane); LBL(RwCameraSetFarClipPlane);
LBL(CMemoryMgrFree); LBL(CMemoryMgrMalloc);
LBL(RwOsGetFileInterface); LBL(psPathnameCreate);
LBL(psPathnameDestroy); LBL(OS_FileClose);
LBL(OS_SemaphoreCreate); LBL(OS_MutexCreate); LBL(malloc);
LBL(StartTexdbThread); LBL(operatorDelete);
LBL(CBugstarInterfaceD2); LBL(CObjectD2); LBL(CObjectDelete);
LBL(CPedD2); LBL(CPedDelete); LBL(CSprite2dD1); LBL(CWidgetD2);
LBL(SetColor); LBL(SetDropColor); LBL(SetFontStyle); LBL(SetScale);
LBL(SetEdge); LBL(SetProportional); LBL(SetWrapx);
LBL(SetRightJustifyWrap); LBL(SetOrientation);
LBL(CPadGetPad); LBL(UpdateJoyButtonState);
LBL(ButtonDown); LBL(ButtonUp);
LBL(CPlayerPedDataD1); LBL(CPtrListDoubleLinkFlush);
LBL(CPtrListSingleLinkFlush); LBL(List_cD1); LBL(ListItem_cD2);
LBL(CAnimBlendHierarchyD1); LBL(CMatrixD1);
#undef LBL
#define SINK(mangled, label, rec)                                      \
    { mangled, #label, reinterpret_cast<void*>(rec) }

// ------------------------------------------------------------- fabrikasi
alignas(16) unsigned char g_fab[2][10][0x800];
alignas(16) unsigned char g_big[2][0x13000];
void seedFab(int side) {
    for (int i = 0; i < 10; ++i) {
        fillPattern(g_fab[side][i], 0x800, 31 + i);
        regFab(g_fab[side][i], 0x800, "T" + num(i));
    }
    fillPattern(g_big[side], sizeof g_big[side], 77);
    regFab(g_big[side], sizeof g_big[side], "BIG");
}
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
std::string rsGlobalSnap(void* g) {
    std::string s = "state rsGlobal appName=" +
                    cstrTag(at<const char*>(g, 0)) +
                    ",maxW=" + num(at<int32_t>(g, 8)) +
                    ",maxH=" + num(at<int32_t>(g, 12)) +
                    ",maxFPS=" + num(at<int32_t>(g, 16)) +
                    ",quit=" + num(at<int32_t>(g, 20)) +
                    ",ps=" + ptrTag(at<void*>(g, 24));
    const char* names[3] = {"kb", "mouse", "pad"};
    for (int i = 0; i < 3; ++i) {
        size_t o = 0x20 + i * 0x10;
        s += "," + std::string(names[i]) + "=(" +
             num(at<int32_t>(g, o)) + "," + num(at<int32_t>(g, o + 4)) +
             "," + ptrTag(at<void*>(g, o + 8)) + ")";
    }
    return s;
}
Glob rsGlobalGlob() {
    return {"RsGlobal", 0xC9B320, "rev_RsGlobal", 0x50, true, true};
}
void seedRsGlobal(void* g, int side) {
    fillPattern(static_cast<unsigned char*>(g), 0x50, 55);
    at<void*>(g, 24) = g_fab[side][9]; // ps: tak disentuh Initialize
    fnTagsMap()[reinterpret_cast<void*>(&recHandler)] = "handler";
    fnTagsMap()[reinterpret_cast<void*>(&recHandler2)] = "handler2";
}

} // namespace bgo

DT_TEST(gameother, bgo_rs_message, "_Z14RsErrorMessagePKc",
        "_Z16RsWarningMessagePKc") {
    using namespace bgo;
    using Fn = void (*)(const char*);
    Fn oErr = nullptr, rErr = nullptr, oWarn = nullptr, rWarn = nullptr;
    if (!c.pair<Fn>("_Z14RsErrorMessagePKc", oErr, rErr)) return;
    if (!c.pair<Fn>("_Z16RsWarningMessagePKc", oWarn, rWarn)) return;
    std::vector<Claim> claims = {
        {"_Z14RsErrorMessagePKc", 0x5D4838,
         {reinterpret_cast<void*>(oErr), reinterpret_cast<void*>(rErr)}},
        {"_Z16RsWarningMessagePKc", 0x5D48A4,
         {reinterpret_cast<void*>(oWarn),
          reinterpret_cast<void*>(rWarn)}}};
    std::vector<Glob> globs = {rsGlobalGlob()};
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_Z14psErrorMessagePKc", psErrorMessage,
                     &recV_C<kLbl_psErrorMessage>),
                SINK("_Z16psWarningMessagePKc", psWarningMessage,
                     &recV_C<kLbl_psWarningMessage>)},
               "bgo_rs_message"))
        return;
    Fn fns[2][2] = {{oErr, oWarn}, {rErr, rWarn}};
    auto seed = [&](int side, int32_t attached, void* handler) {
        seedFab(side);
        void* g = globs[0].storage[side];
        seedRsGlobal(g, side);
        at<int32_t>(g, 0x24) = attached;
        at<void*>(g, 0x28) = handler;
    };
    auto snap = [&](int side) {
        out(rsGlobalSnap(globs[0].storage[side]));
    };
    // Terpasang: handler(29,&0x420) lalu ps* per simbol.
    script(c,
           {"handler[sink](event=29,param=asing,*param=1056,ret=1)",
            "psErrorMessage[sink](\"boom\")",
            "psWarningMessage[sink](\"careful\")"},
           {"asing\""}, "bgo rs_message attached",
           [&](int side) {
               seed(side, 1, reinterpret_cast<void*>(&recHandler));
           },
           [&](int side) {
               ClaimScope sc;
               fns[side][0]("boom");
               fns[side][1]("careful");
           },
           snap);
    // Tak terpasang (0 dan negatif-nol? attached int32: 0 saja
    // yang melewati; -1 tetap memanggil) + pesan NULL.
    script(c, {"psErrorMessage[sink](NULL)",
               "handler[sink](event=29"},
           {}, "bgo rs_message detached+negatif",
           [&](int side) {
               seed(side, 0, reinterpret_cast<void*>(&recHandler));
           },
           [&](int side) {
               ClaimScope sc;
               fns[side][0](nullptr);
               at<int32_t>(globs[0].storage[side], 0x24) = -1;
               fns[side][1]("neg");
           },
           snap);
    // Mutasi di handler: attached dimatikan + handler ditukar;
    // panggilan kedua memakai handler2, ps tetap jalan.
    // Reentransi: handler memanggil RsWarningMessage sekali.
    script(c,
           {"mutasi(handler#1)", "handler2[sink](event=29,*param=1056)",
            "psWarningMessage[sink](\"inner\")",
            "psErrorMessage[sink](\"outer\")"},
           {}, "bgo rs_message mutasi+reentransi",
           [&](int side) {
               seed(side, 1, reinterpret_cast<void*>(&recHandler));
               setHook("handler", 1, [&, side] {
                   at<void*>(globs[0].storage[side], 0x28) =
                       reinterpret_cast<void*>(&recHandler2);
                   ClaimScope sc;
                   fns[side][1]("inner");
               });
           },
           [&](int side) {
               ClaimScope sc;
               fns[side][0]("outer");
               fns[side][0]("again");
           },
           snap);
    restoreGlobs(globs);
}

DT_TEST(gameother, bgo_rs_init_term, "_Z12RsInitializev",
        "_Z13RsRwTerminatev", "_Z14RsRwInitializePv") {
    using namespace bgo;
    using FnI = int32_t (*)();
    using FnV = void (*)();
    using FnP = int32_t (*)(void*);
    FnI oInit = nullptr, rInit = nullptr;
    FnV oTerm = nullptr, rTerm = nullptr;
    FnP oRw = nullptr, rRw = nullptr;
    if (!c.pair<FnI>("_Z12RsInitializev", oInit, rInit)) return;
    if (!c.pair<FnV>("_Z13RsRwTerminatev", oTerm, rTerm)) return;
    if (!c.pair<FnP>("_Z14RsRwInitializePv", oRw, rRw)) return;
    std::vector<Claim> claims = {
        {"_Z12RsInitializev", 0x5D4BA4,
         {reinterpret_cast<void*>(oInit), reinterpret_cast<void*>(rInit)}},
        {"_Z13RsRwTerminatev", 0x5D4AB4,
         {reinterpret_cast<void*>(oTerm), reinterpret_cast<void*>(rTerm)}},
        {"_Z14RsRwInitializePv", 0x5D4ACC,
         {reinterpret_cast<void*>(oRw), reinterpret_cast<void*>(rRw)}}};
    std::vector<Glob> globs = {rsGlobalGlob()};
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_Z12psInitializev", psInitialize,
                     &recI<kLbl_psInitialize>),
                SINK("_Z12RwEngineStopv", RwEngineStop,
                     &recV<kLbl_RwEngineStop>),
                SINK("_Z13RwEngineClosev", RwEngineClose,
                     &recV<kLbl_RwEngineClose>),
                SINK("_Z12RwEngineTermv", RwEngineTerm,
                     &recV<kLbl_RwEngineTerm>),
                SINK("_Z20psGetMemoryFunctionsv", psGetMemoryFunctions,
                     &recP<kLbl_psGetMemoryFunctions>),
                SINK("_Z12RwEngineInitPK17RwMemoryFunctionsjj",
                     RwEngineInit, &recI_PII<kLbl_RwEngineInit>),
                SINK("_Z15AppEventHandler7RsEventPv", AppEventHandler,
                     &recI_IP<kLbl_AppEventHandler>),
                SINK("_Z19psInstallFileSystemv", psInstallFileSystem,
                     &recV<kLbl_psInstallFileSystem>),
                {"_Z12RwEngineOpenP18RwEngineOpenParams",
                 "RwEngineOpen",
                 reinterpret_cast<void*>(&recEngineOpen)},
                SINK("_Z14psSelectDevicev", psSelectDevice,
                     &recI<kLbl_psSelectDevice>),
                SINK("_Z13RwEngineStartv", RwEngineStart,
                     &recI<kLbl_RwEngineStart>),
                SINK("_Z22psNativeTextureSupportv",
                     psNativeTextureSupport,
                     &recV<kLbl_psNativeTextureSupport>),
                SINK("_Z22RwTextureSetMipmappingi",
                     RwTextureSetMipmapping,
                     &recV_I<kLbl_RwTextureSetMipmapping>),
                SINK("_Z26RwTextureSetAutoMipmappingi",
                     RwTextureSetAutoMipmapping,
                     &recV_I<kLbl_RwTextureSetAutoMipmapping>)},
               "bgo_rs_init_term"))
        return;
    auto seed = [&](int side) {
        seedFab(side);
        seedRsGlobal(globs[0].storage[side], side);
        retPMap()["psGetMemoryFunctions"] = {g_fab[side][0]};
    };
    auto snap = [&](int side) {
        out(rsGlobalSnap(globs[0].storage[side]));
    };
    // Initialize: field persis (ps tak disentuh), ret psInitialize.
    // Terminate: Stop,Close,Term berurutan.
    script(c,
           {"psInitialize[sink](ret=5)",
            "RwEngineStop[sink]()", "RwEngineClose[sink]()",
            "RwEngineTerm[sink]()",
            "appName=\"GTA: San Andreas\",maxW=640,maxH=480,maxFPS=30,"
            "quit=0,ps=T9+0",
            "kb=(0,0,NULL),mouse=(1,0,NULL),pad=(2,0,NULL)"},
           {"asing"}, "bgo rs_initialize+terminate",
           [&](int side) {
               seed(side);
               retIMap()["psInitialize"] = {5};
           },
           [&](int side) {
               ClaimScope sc;
               int32_t r = (side ? rInit : oInit)();
               out("ret Initialize=" + num(r));
               (side ? rTerm : oTerm)();
           },
           snap);
    // RwInitialize jalur penuh: event 3,9,4, Open(param di stack),
    // event 23 ret 2 -> psSelectDevice, Start, event 10, native,
    // mipmap 1/0, ret 1.
    script(c,
           {"RwEngineInit[sink](T0+0,0,4194304,ret=1)",
            "AppEventHandler[sink](3,NULL,ret=1)",
            "psInstallFileSystem[sink]()",
            "AppEventHandler[sink](9,NULL,ret=1)",
            "AppEventHandler[sink](4,NULL,ret=1)",
            "AppEventHandler[sink](23,T1+0,ret=2)",
            "psSelectDevice[sink](ret=1)",
            "RwEngineStart[sink](ret=1)",
            "AppEventHandler[sink](10,NULL,ret=1)",
            "psNativeTextureSupport[sink]()",
            "RwTextureSetMipmapping[sink](1)",
            "RwTextureSetAutoMipmapping[sink](0)",
            "ret RwInitialize=1"},
           {"RwEngineClose[sink]", "RwEngineTerm[sink]", "asing"},
           "bgo rs_rwinit penuh",
           [&](int side) {
               seed(side);
               retIMap()["RwEngineInit"] = {1};
               retIMap()["AppEventHandler"] = {1, 1, 1, 2, 1};
               retIMap()["RwEngineOpen"] = {1};
               retIMap()["psSelectDevice"] = {1};
               retIMap()["RwEngineStart"] = {1};
           },
           [&](int side) {
               ClaimScope sc;
               int32_t r = (side ? rRw : oRw)(g_fab[side][1]);
               out("ret RwInitialize=" + num(r));
           },
           snap);
    // Kegagalan tiap gerbang: Init 0; event9 0 -> Close+Term;
    // Open 0 -> Term saja; event23 ret 0 -> Close+Term tanpa
    // psSelectDevice; Start 0 -> Close+Term.
    script(c, {"ret RwInitialize=0"},
           {"psNativeTextureSupport[sink]"},
           "bgo rs_rwinit gagal-gerbang",
           [&](int side) {
               seed(side);
               retIMap()["RwEngineInit"] = {0, 1, 1, 1, 1};
               retIMap()["AppEventHandler"] = {1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1};
               retIMap()["RwEngineOpen"] = {0, 1, 1};
               retIMap()["RwEngineStart"] = {0};
           },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 5; ++i) {
                   int32_t r = (side ? rRw : oRw)(nullptr);
                   out("ret RwInitialize=" + num(r));
               }
           },
           snap);
    // Mutasi preset di AppEventHandler#4 (event23): hasil
    // pertama ditangkap, panggilan kedua membaca preset baru.
    // Reentransi RwTerminate di psInstallFileSystem.
    script(c,
           {"mutasi(psInstallFileSystem#1)", "RwEngineStop[sink]()",
            "mutasi(AppEventHandler#4)"},
           {"asing"}, "bgo rs_rwinit mutasi+reentransi",
           [&](int side) {
               seed(side);
               retIMap()["RwEngineInit"] = {1, 1};
               retIMap()["AppEventHandler"] = {1, 1, 1, 2, 1, 1, 1, 1, 1, 1};
               retIMap()["RwEngineOpen"] = {1, 1};
               retIMap()["psSelectDevice"] = {1};
               retIMap()["RwEngineStart"] = {1, 1};
               setHook("psInstallFileSystem", 1, [&, side] {
                   ClaimScope sc;
                   (side ? rTerm : oTerm)();
               });
           },
           [&](int side) {
               ClaimScope sc;
               out("ret RwInitialize=" +
                   num((side ? rRw : oRw)(g_fab[side][2])));
               // hook kedua tidak bisa: satu hook per skrip;
               // mutasi preset dibuktikan skrip gerbang di atas.
               out("ret RwInitialize=" +
                   num((side ? rRw : oRw)(g_fab[side][2])));
           },
           snap);
    restoreGlobs(globs);
}

namespace bgo {
// Preset view globals: orig alamat langsung (adrp, bukan GOT
// untuk PresetViews/Num/Current/Xaxis/Yaxis), rev _ZL*.
std::vector<Glob> presetGlobs() {
    return {
        {"_ZL11PresetViews", 0xC9B388, "rev__ZL11PresetViews", 8,
         false, true},
        {"_ZL14NumPresetViews", 0xC9B380, "rev__ZL14NumPresetViews",
         4, false, true},
        {"_ZL17CurrentPresetView", 0x88CD2C,
         "rev__ZL17CurrentPresetView", 4, false, true},
        {"_ZL5Xaxis", 0x88CD30, "rev__ZL5Xaxis", 12, false, true},
        {"_ZL5Yaxis", 0x88CD3C, "rev__ZL5Yaxis", 12, false, true},
    };
}
// Node preset fabrikasi di T3..T5 (0x30): pos,rotX,rotY,near,
// far,pad,desc,next. Daftar head = T3 -> T4 -> T5.
void seedPresetList(std::vector<Glob>& globs, int side, int32_t num,
                    int32_t current) {
    const float vals[3][7] = {
        {1, 2, 3, 10, 20, 0.5f, 500},
        {4, 5, 6, 30, 40, 1.5f, 600},
        {7, 8, 9, 50, 60, 2.5f, 700}};
    const char* descs[3] = {"head", "mid", "tail"};
    for (int i = 0; i < 3; ++i) {
        unsigned char* n = g_fab[side][3 + i];
        std::memset(n, 0, 0x30);
        for (int j = 0; j < 7; ++j)
            at<float>(n, j * 4) = vals[i][j];
        std::strcpy(reinterpret_cast<char*>(g_fab[side][6 + i]),
                    descs[i]);
        at<void*>(n, 0x20) = g_fab[side][6 + i];
        at<void*>(n, 0x28) = i < 2 ? (void*)g_fab[side][4 + i]
                                   : nullptr;
    }
    at<void*>(globs[0].storage[side], 0) = g_fab[side][3];
    at<int32_t>(globs[1].storage[side], 0) = num;
    at<int32_t>(globs[2].storage[side], 0) = current;
    float x[3] = {1, 0, 0}, y[3] = {0, 1, 0};
    std::memcpy(globs[3].storage[side], x, 12);
    std::memcpy(globs[4].storage[side], y, 12);
}
std::string presetSnap(std::vector<Glob>& globs, int side) {
    return "state preset head=" +
           ptrTag(at<void*>(globs[0].storage[side], 0)) +
           ",num=" + num(at<int32_t>(globs[1].storage[side], 0)) +
           ",current=" + num(at<int32_t>(globs[2].storage[side], 0));
}
} // namespace bgo

DT_TEST(gameother, bgo_rs_preset_core,
        "_Z15RsSetPresetViewP8RwCamerai", "_Z20RsDestroyPresetViewsv",
        "_Z26RsGetPresetViewDescriptionv") {
    using namespace bgo;
    using FnSet = int32_t (*)(void*, int32_t);
    using FnI = int32_t (*)();
    using FnC = char* (*)();
    FnSet oSet = nullptr, rSet = nullptr;
    FnI oDestroy = nullptr, rDestroy = nullptr;
    FnC oDesc = nullptr, rDesc = nullptr;
    if (!c.pair<FnSet>("_Z15RsSetPresetViewP8RwCamerai", oSet, rSet))
        return;
    if (!c.pair<FnI>("_Z20RsDestroyPresetViewsv", oDestroy, rDestroy))
        return;
    if (!c.pair<FnC>("_Z26RsGetPresetViewDescriptionv", oDesc, rDesc))
        return;
    std::vector<Claim> claims = {
        {"_Z15RsSetPresetViewP8RwCamerai", 0x5D4D80,
         {reinterpret_cast<void*>(oSet), reinterpret_cast<void*>(rSet)}},
        {"_Z20RsDestroyPresetViewsv", 0x5D4F04,
         {reinterpret_cast<void*>(oDestroy),
          reinterpret_cast<void*>(rDestroy)}},
        {"_Z26RsGetPresetViewDescriptionv", 0x5D526C,
         {reinterpret_cast<void*>(oDesc), reinterpret_cast<void*>(rDesc)}}};
    std::vector<Glob> globs = presetGlobs();
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_Z18RwFrameSetIdentityP7RwFrame",
                     RwFrameSetIdentity,
                     &recP_P<kLbl_RwFrameSetIdentity>),
                {"_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType",
                 "RwFrameRotate", reinterpret_cast<void*>(&recFrameRotate)},
                {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
                 "RwFrameTranslate",
                 reinterpret_cast<void*>(&recFrameTranslate)},
                SINK("_Z20RwFrameUpdateObjectsP7RwFrame",
                     RwFrameUpdateObjects,
                     &recP_P<kLbl_RwFrameUpdateObjects>),
                SINK("_Z24RwCameraSetNearClipPlaneP8RwCameraf",
                     RwCameraSetNearClipPlane,
                     &recP_PF<kLbl_RwCameraSetNearClipPlane>),
                SINK("_Z23RwCameraSetFarClipPlaneP8RwCameraf",
                     RwCameraSetFarClipPlane,
                     &recP_PF<kLbl_RwCameraSetFarClipPlane>),
                SINK("_ZN10CMemoryMgr4FreeEPv", CMemoryMgrFree,
                     &recV_P<kLbl_CMemoryMgrFree>)},
               "bgo_rs_preset_core"))
        return;
    auto seedCam = [&](int side) {
        seedFab(side);
        std::memset(g_fab[side][0], 0, 0x1B0);
        at<void*>(g_fab[side][0], 8) = g_fab[side][1]; // frame
        regFab(globs[3].storage[side], 12, "Xaxis");
        regFab(globs[4].storage[side], 12, "Yaxis");
    };
    auto snap = [&](int side) { out(presetSnap(globs, side)); };
    // SetPresetView indeks 0/1/2: jalan Num-1-index link dari
    // head (T3,T4,T5), rotX dinegasikan, combine 0 lalu 2.
    script(c,
           {"RwFrameSetIdentity[sink](T1+0,ret=T1+0)",
            "RwFrameRotate[sink](T1+0,axis=(3f800000,00000000,"
            "00000000),angle=c2480000,combine=0)",
            "RwFrameRotate[sink](T1+0,axis=(00000000,3f800000,"
            "00000000),angle=42700000,combine=2)",
            "RwFrameTranslate[sink](T1+0,pos=(40e00000,41000000,"
            "41100000),combine=2)",
            "RwCameraSetNearClipPlane[sink](T0+0,40200000,ret=T0+0)",
            "RwCameraSetFarClipPlane[sink](T0+0,442f0000,ret=T0+0)",
            "ret Set=1", "state preset head=T3+0,num=3,current=2"},
           {"asing"}, "bgo rs_set_preset indeks",
           [&](int side) {
               seedCam(side);
               seedPresetList(globs, side, 3, -1);
           },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 3; ++i)
                   out("ret Set=" +
                       num((side ? rSet : oSet)(g_fab[side][0], i)));
           },
           snap);
    // Gerbang: kamera NULL, num 0, indeks negatif, indeks>=num.
    // GetDesc: current -1/num 0 -> NULL; current 0/1/2 -> desc
    // node hasil jalan yang sama.
    script(c,
           {"ret Set=0", "ret Desc=NULL", "ret Desc=\"tail\"",
            "ret Desc=\"mid\"", "ret Desc=\"head\""},
           {"RwFrameSetIdentity[sink]", "asing"},
           "bgo rs_preset gerbang+desc",
           [&](int side) {
               seedCam(side);
               seedPresetList(globs, side, 3, -1);
           },
           [&](int side) {
               ClaimScope sc;
               FnSet set = side ? rSet : oSet;
               FnC desc = side ? rDesc : oDesc;
               out("ret Set=" + num(set(nullptr, 0)));
               out("ret Set=" + num(set(g_fab[side][0], -1)));
               out("ret Set=" + num(set(g_fab[side][0], 3)));
               char* d = desc();
               out(std::string("ret Desc=") + (d ? cstrTag(d) : "NULL"));
               for (int cur = 0; cur < 3; ++cur) {
                   at<int32_t>(globs[2].storage[side], 0) = cur;
                   d = desc();
                   out(std::string("ret Desc=") +
                       (d ? cstrTag(d) : "NULL"));
               }
               at<int32_t>(globs[1].storage[side], 0) = 0;
               out("ret Set=" + num(set(g_fab[side][0], 0)));
               d = desc();
               out(std::string("ret Desc=") + (d ? cstrTag(d) : "NULL"));
           },
           snap);
    // Destroy: Free(desc),Free(node) per node head->tail, lalu
    // head=NULL,num=0,ret 1; kedua kali tanpa Free. Desc NULL
    // di node tengah: Free desc dilewati.
    script(c,
           {"CMemoryMgrFree[sink](T6+0)",
            "CMemoryMgrFree[sink](T3+0)",
            "CMemoryMgrFree[sink](T4+0)",
            "CMemoryMgrFree[sink](T8+0)",
            "CMemoryMgrFree[sink](T5+0)", "ret Destroy=1",
            "state preset head=NULL,num=0,current=1"},
           {"asing"}, "bgo rs_destroy_preset",
           [&](int side) {
               seedCam(side);
               seedPresetList(globs, side, 3, 1);
               at<void*>(g_fab[side][4], 0x20) = nullptr;
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Destroy=" + num((side ? rDestroy : oDestroy)()));
               out("ret Destroy=" + num((side ? rDestroy : oDestroy)()));
           },
           snap);
    // Mutasi di RwFrameRotate#1: rotY/near/far node ditukar
    // (dibaca sesudah sink), current ditukar (tidak dibaca
    // ulang). Reentransi GetDesc di Free#1 saat Destroy.
    script(c,
           {"mutasi(RwFrameRotate#1)", "angle=42480000",
            "RwCameraSetNearClipPlane[sink](T0+0,40a00000,ret=T0+0)"},
           {"asing"}, "bgo rs_preset mutasi",
           [&](int side) {
               seedCam(side);
               seedPresetList(globs, side, 3, -1);
               setHook("RwFrameRotate", 1, [&, side] {
                   at<float>(g_fab[side][5], 0x10) = 50.0f;
                   at<float>(g_fab[side][5], 0x14) = 5.0f;
                   at<int32_t>(globs[2].storage[side], 0) = 9;
               });
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Set=" +
                   num((side ? rSet : oSet)(g_fab[side][0], 0)));
           },
           snap);
    script(c, {"mutasi(CMemoryMgrFree#1)", "ret Desc=\"head\""},
           {"asing"}, "bgo rs_destroy reentransi-desc",
           [&](int side) {
               seedCam(side);
               seedPresetList(globs, side, 3, 2);
               setHook("CMemoryMgrFree", 1, [&, side] {
                   ClaimScope sc;
                   char* d = (side ? rDesc : oDesc)();
                   out(std::string("ret Desc=") +
                       (d ? cstrTag(d) : "NULL"));
               });
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Destroy=" + num((side ? rDestroy : oDestroy)()));
           },
           snap);
    restoreGlobs(globs);
}

namespace bgo {
Glob engineGlob() {
    return {"RwEngineInstance", 0x89A358, "rev_RwEngineInstance", 8,
            true, true};
}
void seedEngine(std::vector<Glob>& globs, size_t idx, int side) {
    unsigned char* t = g_fab[side][2];
    std::memset(t, 0, 0x400);
    at<void*>(t, 0x1D0) = reinterpret_cast<void*>(&engSprintf);
    at<void*>(t, 0x1E0) = reinterpret_cast<void*>(&engStrcpy);
    at<void*>(t, 0x1F0) = reinterpret_cast<void*>(&engStrcat);
    at<void*>(t, 0x220) = reinterpret_cast<void*>(&engStrlen);
    at<void*>(t, 0x240) = reinterpret_cast<void*>(&engSscanf);
    at<void*>(globs[idx].storage[side], 0) = t;
    fnTagsMap()[reinterpret_cast<void*>(&engSprintf)] = "engSprintf";
    fnTagsMap()[reinterpret_cast<void*>(&engStrcpy)] = "engStrcpy";
    fnTagsMap()[reinterpret_cast<void*>(&engStrcat)] = "engStrcat";
    fnTagsMap()[reinterpret_cast<void*>(&engStrlen)] = "engStrlen";
    fnTagsMap()[reinterpret_cast<void*>(&engSscanf)] = "engSscanf";
}
} // namespace bgo

DT_TEST(gameother, bgo_rs_load_preset, "_Z17RsLoadPresetViewsv") {
    using namespace bgo;
    using FnI = int32_t (*)();
    FnI oLoad = nullptr, rLoad = nullptr;
    if (!c.pair<FnI>("_Z17RsLoadPresetViewsv", oLoad, rLoad)) return;
    std::vector<Claim> claims = {
        {"_Z17RsLoadPresetViewsv", 0x5D4F5C,
         {reinterpret_cast<void*>(oLoad), reinterpret_cast<void*>(rLoad)}}};
    std::vector<Glob> globs = presetGlobs();
    globs.push_back(rsGlobalGlob());   // 5
    globs.push_back(engineGlob());     // 6
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN10CMemoryMgr4FreeEPv", CMemoryMgrFree,
                     &recV_P<kLbl_CMemoryMgrFree>),
                SINK("_ZN10CMemoryMgr6MallocEm", CMemoryMgrMalloc,
                     &recAlloc<kLbl_CMemoryMgrMalloc>),
                SINK("_Z20RwOsGetFileInterfacev", RwOsGetFileInterface,
                     &recP<kLbl_RwOsGetFileInterface>),
                SINK("_Z16psPathnameCreatePKc", psPathnameCreate,
                     &recP_C<kLbl_psPathnameCreate>),
                SINK("_Z17psPathnameDestroyPc", psPathnameDestroy,
                     &recV_P<kLbl_psPathnameDestroy>),
                {"isprint", "isprint",
                 reinterpret_cast<void*>(&recIsprint)},
                SINK("_Z14psErrorMessagePKc", psErrorMessage,
                     &recV_C<kLbl_psErrorMessage>)},
               "bgo_rs_load_preset"))
        return;
    auto seed = [&](int side) {
        seedFab(side);
        seedPresetList(globs, side, 3, 2);
        seedRsGlobal(globs[5].storage[side], side);
        at<int32_t>(globs[5].storage[side], 0x24) = 0;
        seedEngine(globs, 6, side);
        // File interface fabrikasi T9.
        unsigned char* fi = g_fab[side][9];
        std::memset(fi, 0, 0x40);
        at<void*>(fi, 0x08) = reinterpret_cast<void*>(&fileFopen);
        at<void*>(fi, 0x10) = reinterpret_cast<void*>(&fileFclose);
        at<void*>(fi, 0x28) = reinterpret_cast<void*>(&fileFgets);
        at<void*>(fi, 0x30) = reinterpret_cast<void*>(&fileFputs);
        std::strcpy(reinterpret_cast<char*>(g_fab[side][1]),
                    "./views.txt");
        retPMap()["RwOsGetFileInterface"] = {fi};
        retPMap()["psPathnameCreate"] = {g_fab[side][1]};
        retPMap()["fopen"] = {g_fab[side][0]};
        g_filePos = 0;
    };
    auto snap = [&](int side) {
        out(presetSnap(globs, side));
        void* node = at<void*>(globs[0].storage[side], 0);
        for (int i = 0; node && i < 6; ++i) {
            out("node " + ptrTag(node) + " pos=" +
                vecTag(reinterpret_cast<float*>(node)) + " rotX=" +
                fbits(at<float>(node, 0x0C)) + " rotY=" +
                fbits(at<float>(node, 0x10)) + " near=" +
                fbits(at<float>(node, 0x14)) + " far=" +
                fbits(at<float>(node, 0x18)) + " desc=" +
                ptrTag(at<void*>(node, 0x20)) + ":" +
                cstrTag(at<const char*>(node, 0x20)) + " next=" +
                ptrTag(at<void*>(node, 0x28)));
            node = at<void*>(node, 0x28);
        }
    };
    // Daftar lama dihancurkan dulu; baris 8-konversi, 7-konversi
    // (desc View<num>), <=6 dilewati, nonprint disaring.
    // Node baru head-insert: urutan terbalik dari file.
    script(c,
           {"psPathnameCreate[sink](\"./views.txt\",ret=T1+0)",
            "fopen[sink](\"./views.txt\",\"r\",ret=T0+0)",
            "psPathnameDestroy[sink](T1+0)",
            "engSscanf[sink](line=\"1 2 3 4 5 6 7 first\",fmt="
            "\"%f%f%f%f%f%f%f %[^\",conv=8",
            "engSprintf[sink](fmt=\"%s%d\",out=\"View1\"",
            "fclose[sink](T0+0,ret=0)", "ret Load=1",
            "state preset head=T4+0,num=2,current=-1",
            "desc=T7+0:\"View1\"", "desc=T6+0:\"first\""},
           {"asing", "psErrorMessage[sink]"},
           "bgo rs_load_preset dasar",
           [&](int side) {
               seed(side);
               g_fileLines = {"1 2 3 4 5 6 7 first",
                              "8 9 10 11 12 13 14",
                              "1 2 3 short",
                              std::string("bad\x01\x7f line")};
               // Malloc: node,desc,node,desc (T3/T6,T4/T7).
               retPMap()["CMemoryMgrMalloc"] = {
                   g_fab[side][3], g_fab[side][6], g_fab[side][4],
                   g_fab[side][7]};
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    // Interface NULL / fopen NULL: ret 0 sesudah daftar lama
    // dihancurkan, tanpa fclose.
    script(c, {"ret Load=0", "state preset head=NULL,num=0,current=-1"},
           {"fclose[sink]", "asing"}, "bgo rs_load_preset tanpa-file",
           [&](int side) {
               seed(side);
               retPMap()["RwOsGetFileInterface"] = {nullptr,
                                                g_fab[side][9]};
               retPMap()["fopen"] = {nullptr};
               g_fileLines = {};
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
               seedPresetList(globs, side, 3, 2);
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    // Malloc node gagal: error, ret 0, file TIDAK ditutup.
    // Malloc desc gagal: Free(node), error, ret 0.
    script(c,
           {"psErrorMessage[sink](\"Out of memory - not all preset "
            "views loaded\")",
            "ret Load=0"},
           {"fclose[sink]", "asing"}, "bgo rs_load_preset oom",
           [&](int side) {
               seed(side);
               g_fileLines = {"1 2 3 4 5 6 7 first"};
               retPMap()["CMemoryMgrMalloc"] = {nullptr};
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    script(c, {"CMemoryMgrFree[sink](T3+0)", "ret Load=0"},
           {"fclose[sink]", "asing"}, "bgo rs_load_preset oom-desc",
           [&](int side) {
               seed(side);
               g_fileLines = {"1 2 3 4 5 6 7 first"};
               retPMap()["CMemoryMgrMalloc"] = {g_fab[side][3], nullptr};
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    // Mutasi di fgets#1: baris kedua diganti sebelum dibaca.
    // Reentransi: handler keyboard terpasang, error OOM
    // memanggil handler(29) dulu.
    script(c, {"mutasi(fgets#1)", "desc=T7+0:\"second\""},
           {"asing"}, "bgo rs_load_preset mutasi-baris",
           [&](int side) {
               seed(side);
               g_fileLines = {"1 2 3 4 5 6 7 first",
                              "0 0 0 0 0 0 0 orig"};
               retPMap()["CMemoryMgrMalloc"] = {
                   g_fab[side][3], g_fab[side][6], g_fab[side][4],
                   g_fab[side][7]};
               setHook("fgets", 1, [&] {
                   g_fileLines[1] = "8 9 10 11 12 13 14 second";
               });
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    script(c, {"handler[sink](event=29,param=asing,*param=1056,ret=1)",
               "psErrorMessage[sink]"},
           {}, "bgo rs_load_preset oom-handler",
           [&](int side) {
               seed(side);
               at<int32_t>(globs[5].storage[side], 0x24) = 1;
               at<void*>(globs[5].storage[side], 0x28) =
                   reinterpret_cast<void*>(&recHandler);
               g_fileLines = {"1 2 3 4 5 6 7 first"};
               retPMap()["CMemoryMgrMalloc"] = {nullptr};
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Load=" + num((side ? rLoad : oLoad)()));
           },
           snap);
    restoreGlobs(globs);
}

DT_TEST(gameother, bgo_rs_model_texture_path,
        "_Z21RsSetModelTexturePathPKc") {
    using namespace bgo;
    using Fn = int32_t (*)(const char*);
    Fn oFn = nullptr, rFn = nullptr;
    if (!c.pair<Fn>("_Z21RsSetModelTexturePathPKc", oFn, rFn)) return;
    std::vector<Claim> claims = {
        {"_Z21RsSetModelTexturePathPKc", 0x5D4BE4,
         {reinterpret_cast<void*>(oFn), reinterpret_cast<void*>(rFn)}}};
    std::vector<Glob> globs = {engineGlob()};
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_Z18psPathGetSeparatorv", psPathGetSeparator,
                     &recI<kLbl_psPathGetSeparator>),
                SINK("_Z14RwImageSetPathPKc", RwImageSetPath,
                     &recV_C<kLbl_RwImageSetPath>)},
               "bgo_rs_model_texture_path"))
        return;
    auto seed = [&](int side) {
        seedFab(side);
        seedEngine(globs, 0, side);
    };
    auto snap = [&](int side) {
        (void)side;
        out("state selesai");
    };
    // Quirk titik terakhir: "models/gta3.img" -> texture
    // "models/gta3/i;" + model "models/" + "textures/".
    script(c,
           {"RwImageSetPath[sink](\"models/gta3/i;models/textures/\")",
            "RwImageSetPath[sink](\"noextnoexttextures/\")",
            "RwImageSetPath[sink](\"a/b;a.b/textures/\")",
            "ret Path=1"},
           {}, "bgo rs_model_path dasar",
           [&](int side) {
               seed(side);
               retIMap()["psPathGetSeparator"] = {'/'};
           },
           [&](int side) {
               ClaimScope sc;
               Fn fn = side ? rFn : oFn;
               out("ret Path=" + num(fn("models/gta3.img")));
               out("ret Path=" + num(fn("noext")));
               out("ret Path=" + num(fn("a.b/c")));
           },
           snap);
    // Separator backslash + titik di awal/akhir.
    script(c,
           {"engSprintf[sink](fmt=\"textures%c\",out=\"textures\\\\\""},
           {}, "bgo rs_model_path separator-lain",
           [&](int side) {
               seed(side);
               retIMap()["psPathGetSeparator"] = {'\\'};
           },
           [&](int side) {
               ClaimScope sc;
               Fn fn = side ? rFn : oFn;
               out("ret Path=" + num(fn("models\\gta3.img")));
               out("ret Path=" + num(fn(".hidden")));
               out("ret Path=" + num(fn("dir/file.")));
           },
           snap);
    // Mutasi preset separator di panggilan pertama (hasil
    // ditangkap), reentransi di RwImageSetPath.
    script(c, {"mutasi(RwImageSetPath#1)",
               "RwImageSetPath[sink](\"innerinnertextures/\")"},
           {}, "bgo rs_model_path reentransi",
           [&](int side) {
               seed(side);
               retIMap()["psPathGetSeparator"] = {'/'};
               setHook("RwImageSetPath", 1, [&, side] {
                   ClaimScope sc;
                   out("ret Path=" +
                       num((side ? rFn : oFn)("inner")));
               });
           },
           [&](int side) {
               ClaimScope sc;
               out("ret Path=" +
                   num((side ? rFn : oFn)("models/gta3.img")));
           },
           snap);
    restoreGlobs(globs);
}

DT_TEST(gameother, bgo_cdstream, "_Z13CdStreamClosei",
        "_Z18CdStreamInitThreadv") {
    using namespace bgo;
    using FnClose = bool (*)(int32_t);
    using FnInit = int32_t (*)();
    FnClose oClose = nullptr, rClose = nullptr;
    FnInit oInit = nullptr, rInit = nullptr;
    if (!c.pair<FnClose>("_Z13CdStreamClosei", oClose, rClose)) return;
    if (!c.pair<FnInit>("_Z18CdStreamInitThreadv", oInit, rInit)) return;
    std::vector<Claim> claims = {
        {"_Z13CdStreamClosei", 0x38B030,
         {reinterpret_cast<void*>(oClose),
          reinterpret_cast<void*>(rClose)}},
        {"_Z18CdStreamInitThreadv", 0x38A900,
         {reinterpret_cast<void*>(oInit), reinterpret_cast<void*>(rInit)}}};
    std::vector<Glob> globs = {
        {"gCdImageNames", 0x8EA208, "rev_gCdImageNames", 2048, true,
         true},
        {"_ZL15gImgHandleArray", 0x8EAA40, "rev__ZL15gImgHandleArray",
         256, false, true},
        {"_ZL12gNumChannels", 0x8EAA10, "rev__ZL12gNumChannels", 4,
         false, true},
        {"_ZL10gpReadInfo", 0x8EAA18, "rev__ZL10gpReadInfo", 8, false,
         true},
        {"_ZL16gChannelRequestQ", 0x8EAA20, "rev__ZL16gChannelRequestQ",
         0x18, false, true},
        {"_ZL8cdThread", 0x8EAA38, "rev__ZL8cdThread", 8, false, true},
        {"cdSemaphore", 0x8EAA08, "rev_cdSemaphore", 8, true, true},
    };
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_Z12OS_FileClosePv", OS_FileClose,
                     &recI_P<kLbl_OS_FileClose>),
                SINK("_Z18OS_SemaphoreCreatev", OS_SemaphoreCreate,
                     &recP<kLbl_OS_SemaphoreCreate>),
                SINK("_Z14OS_MutexCreatePKc", OS_MutexCreate,
                     &recP_C<kLbl_OS_MutexCreate>),
                SINK("malloc", malloc, &recAlloc<kLbl_malloc>),
                {"memset", "memset",
                 reinterpret_cast<void*>(&recMemset)},
                {"_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority",
                 "OS_ThreadLaunch",
                 reinterpret_cast<void*>(&recThreadLaunch)},
                SINK("_Z16StartTexdbThreadv", StartTexdbThread,
                     &recV<kLbl_StartTexdbThread>)},
               "bgo_cdstream"))
        return;
    // Tag fn CdStreamThread per sisi (arg ThreadLaunch).
    void* threadFn[2] = {c.origFn("_Z14CdStreamThreadPv"),
                         c.revFn("_Z14CdStreamThreadPv")};
    c.check(threadFn[0] && threadFn[1], "bgo cdstream thread fn");
    auto seed = [&](int side, int32_t channels) {
        seedFab(side);
        fnTagsMap()[threadFn[side]] = "CdStreamThread";
        std::memset(globs[0].storage[side], 0, 2048);
        std::memset(globs[1].storage[side], 0, 256);
        at<int32_t>(globs[2].storage[side], 0) = channels;
        std::memset(g_fab[side][3], 0x5A, 0x90);
        std::memset(g_fab[side][8], 0xA5, 0x90);
        for (int i = 0; i < 3; ++i) {
            at<void*>(g_fab[side][3] + i * 0x30, 0x18) = nullptr;
            at<void*>(g_fab[side][3] + i * 0x30, 0x20) = nullptr;
            at<void*>(g_fab[side][8] + i * 0x30, 0x18) = nullptr;
            at<void*>(g_fab[side][8] + i * 0x30, 0x20) = nullptr;
        }
        at<void*>(globs[3].storage[side], 0) = g_fab[side][3];
        at<void*>(globs[4].storage[side], 0) = nullptr;
        at<int32_t>(globs[4].storage[side], 8) = 7;
        at<int32_t>(globs[4].storage[side], 12) = 8;
        at<int32_t>(globs[4].storage[side], 16) = 9;
        at<void*>(globs[5].storage[side], 0) = nullptr;
        at<void*>(globs[6].storage[side], 0) = nullptr;
    };
    auto retTag = [&](int side, int32_t r) {
        const void* fabs[4] = {g_fab[side][5], g_fab[side][6],
                               g_fab[side][7], nullptr};
        const char* names[4] = {"semFab", "mutexFab", "threadFab",
                                "null"};
        for (int i = 0; i < 4; ++i)
            if (r == (int32_t)(uintptr_t)fabs[i]) return names[i];
        return "lain";
    };
    auto snap = [&](int side) {
        void* q = globs[4].storage[side];
        std::string s =
            "state cd channels=" +
            num(at<int32_t>(globs[2].storage[side], 0)) +
            ",readInfo=" + ptrTag(at<void*>(globs[3].storage[side], 0)) +
            ",queueMem=" + ptrTag(at<void*>(q, 0)) +
            ",qFirst=" + num(at<int32_t>(q, 8)) +
            ",qLast=" + num(at<int32_t>(q, 12)) +
            ",qSize=" + num(at<int32_t>(q, 16)) +
            ",cdSem=" + ptrTag(at<void*>(globs[6].storage[side], 0)) +
            ",cdThread=" + ptrTag(at<void*>(globs[5].storage[side], 0));
        for (int i = 0; i < 3; ++i) {
            unsigned char* info = g_fab[side][3] + i * 0x30;
            s += ",info" + num(i) + "Sem=" +
                 ptrTag(at<void*>(info, 0x18)) + ",info" + num(i) +
                 "Mutex=" + ptrTag(at<void*>(info, 0x20));
        }
        s += ",handle0=" +
             ptrTag(at<void*>(globs[1].storage[side], 0)) +
             ",handle31=" +
             ptrTag(at<void*>(globs[1].storage[side], 31 * 8)) +
             ",name0=" +
             cstrTag(static_cast<const char*>(globs[0].storage[side])) +
             ",name31=" +
             cstrTag(static_cast<const char*>(globs[0].storage[side]) +
                     31 * 64);
        out(s);
    };
    // Close slot 0/31 terisi, slot kosong: FileClose sekali per
    // slot terisi, handle+nama dibersihkan, ret bool.
    script(c,
           {"OS_FileClose[sink](T5+0,ret=0)",
            "OS_FileClose[sink](T6+0,ret=0)", "ret Close=1",
            "ret Close=0", "handle0=NULL,handle31=NULL",
            "name0=\"\",name31=\"\""},
           {"asing"}, "bgo cdstream close",
           [&](int side) {
               seed(side, 2);
               at<void*>(globs[1].storage[side], 0) = g_fab[side][5];
               at<void*>(globs[1].storage[side], 31 * 8) =
                   g_fab[side][6];
               std::strcpy(static_cast<char*>(globs[0].storage[side]),
                           "gta3.img");
               std::strcpy(static_cast<char*>(globs[0].storage[side]) +
                               31 * 64,
                           "last.img");
           },
           [&](int side) {
               ClaimScope sc;
               FnClose fn = side ? rClose : oClose;
               out("ret Close=" + num(fn(0)));
               out("ret Close=" + num(fn(31 << 24)));
               out("ret Close=" + num(fn(5 << 24)));
               out("ret Close=" + num(fn(0)));
           },
           snap);
    // InitThread 2 channel penuh: sem/mutex per channel,
    // malloc+memset queue (3 int), cdSemaphore, launch
    // CdStreamThread stack 3 nama CdStream prio 3, StartTexdb,
    // ret = thread terpotong.
    script(c,
           {"OS_SemaphoreCreate[sink](ret=T5+0)",
            "OS_MutexCreate[sink](NULL,ret=T6+0)",
            "malloc[sink](size=12,ret=T4+0)",
            "memset[sink](T4+0,0,12)",
            "OS_ThreadLaunch[sink](fn=CdStreamThread,param=NULL,"
            "stack=3,name=\"CdStream\",field=0,prio=3,ret=T7+0)",
            "StartTexdbThread[sink]()", "ret InitThread=threadFab",
            "queueMem=T4+0,qFirst=0,qLast=0,qSize=3",
            "cdSem=T5+0,cdThread=T7+0"},
           {"asing"}, "bgo cdstream initthread penuh",
           [&](int side) {
               seed(side, 2);
               retPMap()["OS_SemaphoreCreate"] = {g_fab[side][5],
                                               g_fab[side][5],
                                               g_fab[side][5]};
               retPMap()["OS_MutexCreate"] = {g_fab[side][6],
                                           g_fab[side][6]};
               retPMap()["malloc"] = {g_fab[side][4]};
               retPMap()["OS_ThreadLaunch"] = {g_fab[side][7]};
           },
           [&](int side) {
               ClaimScope sc;
               int32_t r = (side ? rInit : oInit)();
               out(std::string("ret InitThread=") + retTag(side, r));
           },
           snap);
    // Gerbang gagal: mutex NULL (ret 0), semaphore NULL (ret
    // mutex terpotong), cdSemaphore NULL, thread NULL,
    // channels 0 (queue size 1).
    script(c, {"ret InitThread=null", "ret InitThread=mutexFab"},
           {"asing"}, "bgo cdstream initthread gagal",
           [&](int side) {
               seed(side, 1);
               retPMap()["OS_SemaphoreCreate"] = {g_fab[side][5], nullptr,
                                               g_fab[side][5],
                                               nullptr,
                                               g_fab[side][5]};
               retPMap()["OS_MutexCreate"] = {nullptr, g_fab[side][6],
                                           g_fab[side][6],
                                           g_fab[side][6],
                                           g_fab[side][6]};
               retPMap()["malloc"] = {g_fab[side][4], g_fab[side][4],
                                   g_fab[side][4]};
               retPMap()["OS_ThreadLaunch"] = {nullptr, g_fab[side][7]};
           },
           [&](int side) {
               ClaimScope sc;
               FnInit fn = side ? rInit : oInit;
               for (int i = 0; i < 4; ++i) {
                   seed(side, 1);
                   // preset bertahan dari seed? resetScript hanya
                   // di awal skrip; seed ulang fabrikasi saja.
                   int32_t r = fn();
                   out(std::string("ret InitThread=") +
                       retTag(side, r));
               }
               seed(side, 0);
               int32_t r = fn();
               out(std::string("ret InitThread=") + retTag(side, r));
           },
           snap);
    // Mutasi di OS_MutexCreate#1: gpReadInfo ditukar ke T8
    // (tulis mutex/semaphore channel berikutnya ke sana;
    // snap T3 tetap pola). Reentransi Close di StartTexdb.
    script(c, {"mutasi(OS_MutexCreate#1)"},
           {"asing"}, "bgo cdstream mutasi+reentransi",
           [&](int side) {
               seed(side, 2);
               at<void*>(globs[1].storage[side], 0) = g_fab[side][5];
               retPMap()["OS_SemaphoreCreate"] = {g_fab[side][5],
                                               g_fab[side][5],
                                               g_fab[side][5]};
               retPMap()["OS_MutexCreate"] = {g_fab[side][6],
                                           g_fab[side][6]};
               retPMap()["malloc"] = {g_fab[side][4]};
               retPMap()["OS_ThreadLaunch"] = {g_fab[side][7]};
               setHook("OS_MutexCreate", 1, [&, side] {
                   at<void*>(globs[3].storage[side], 0) =
                       g_fab[side][8];
               });
           },
           [&](int side) {
               ClaimScope sc;
               int32_t r = (side ? rInit : oInit)();
               out(std::string("ret InitThread=") + retTag(side, r));
               out("infoT8Sem=" +
                   ptrTag(at<void*>(g_fab[side][8] + 0x30, 0x18)) +
                   ",infoT8Mutex=" +
                   ptrTag(at<void*>(g_fab[side][8] + 0x30, 0x20)));
           },
           snap);
    script(c, {"mutasi(StartTexdbThread#1)", "ret Close=1"},
           {"asing"}, "bgo cdstream reentransi-close",
           [&](int side) {
               seed(side, 0);
               at<void*>(globs[1].storage[side], 0) = g_fab[side][5];
               retPMap()["OS_SemaphoreCreate"] = {g_fab[side][5]};
               retPMap()["malloc"] = {g_fab[side][4]};
               retPMap()["OS_ThreadLaunch"] = {g_fab[side][7]};
               setHook("StartTexdbThread", 1, [&, side] {
                   ClaimScope sc;
                   out("ret Close=" +
                       num((side ? rClose : oClose)(0)));
               });
           },
           [&](int side) {
               ClaimScope sc;
               int32_t r = (side ? rInit : oInit)();
               out(std::string("ret InitThread=") + retTag(side, r));
           },
           snap);
    restoreGlobs(globs);
}

DT_TEST(gameother, bgo_d0_deleters, "_ZN10CBugstarPCD0Ev",
        "_ZN11CHandObjectD0Ev", "_ZN13CEmergencyPedD0Ev",
        "_ZN17CWidgetPlayerInfoD0Ev",
        "_ZN19CWidgetRouletteSpinD0Ev", "_ZN15CWidgetListShopD0Ev") {
    using namespace bgo;
    using Fn = void (*)(void*);
    Fn o[6] = {}, r[6] = {};
    if (!c.pair<Fn>("_ZN10CBugstarPCD0Ev", o[0], r[0])) return;
    if (!c.pair<Fn>("_ZN11CHandObjectD0Ev", o[1], r[1])) return;
    if (!c.pair<Fn>("_ZN13CEmergencyPedD0Ev", o[2], r[2])) return;
    if (!c.pair<Fn>("_ZN17CWidgetPlayerInfoD0Ev", o[3], r[3])) return;
    if (!c.pair<Fn>("_ZN19CWidgetRouletteSpinD0Ev", o[4], r[4]))
        return;
    if (!c.pair<Fn>("_ZN15CWidgetListShopD0Ev", o[5], r[5])) return;
    const uintptr_t addrs[6] = {0x49E8DC, 0x53B804, 0x594AA4,
                                0x37E73C, 0x3877B0, 0x37BCCC};
    const char* names[6] = {"CBugstarPC", "CHandObject",
                            "CEmergencyPed", "CWidgetPlayerInfo",
                            "CWidgetRouletteSpin", "CWidgetListShop"};
    std::vector<Claim> claims;
    for (int i = 0; i < 6; ++i)
        claims.push_back({names[i], addrs[i],
                          {reinterpret_cast<void*>(o[i]),
                           reinterpret_cast<void*>(r[i])}});
    std::vector<Glob> globs = {
        {"_ZTV17CWidgetPlayerInfo", 0x829258,
         "rev__ZTV17CWidgetPlayerInfo", 0x40, true, false},
        {"_ZTV19CWidgetRouletteSpin", 0x82AF40,
         "rev__ZTV19CWidgetRouletteSpin", 0x40, true, false},
        {"_ZTV11CWidgetList", 0x828C78, "rev__ZTV11CWidgetList", 0x40,
         true, false},
    };
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN17CBugstarInterfaceD2Ev", CBugstarInterfaceD2,
                     &recV_P<kLbl_CBugstarInterfaceD2>),
                SINK("_ZN7CObjectD2Ev", CObjectD2,
                     &recV_P<kLbl_CObjectD2>),
                SINK("_ZN7CObjectdlEPv", CObjectDelete,
                     &recV_P<kLbl_CObjectDelete>),
                SINK("_ZN4CPedD2Ev", CPedD2, &recV_P<kLbl_CPedD2>),
                SINK("_ZN4CPeddlEPv", CPedDelete,
                     &recV_P<kLbl_CPedDelete>),
                SINK("_ZN9CSprite2dD1Ev", CSprite2dD1,
                     &recV_P<kLbl_CSprite2dD1>),
                SINK("_ZN7CWidgetD2Ev", CWidgetD2,
                     &recV_P<kLbl_CWidgetD2>),
                SINK("_ZdlPv", operatorDelete,
                     &recV_P<kLbl_operatorDelete>)},
               "bgo_d0_deleters"))
        return;
    auto seed = [&](int side) {
        seedFab(side);
        regFab(globs[0].storage[side], 0x40, "vtablePlayerInfo");
        regFab(globs[1].storage[side], 0x40, "vtableRoulette");
        regFab(globs[2].storage[side], 0x40, "vtableWidgetList");
        at<void*>(g_big[side], 0) = g_fab[side][9];
    };
    auto snap = [&](int side) {
        out("state d0 vptr=" + ptrTag(at<void*>(g_big[side], 0)) +
            ",hash=" + hashBytes(g_big[side], 0x200));
    };
    // Tiap D0: D2 basis/member ter-inline via PLT lalu delete
    // kelasnya; widget menulis vptr=vtable+0x10 dulu, member
    // CSprite2d di +0xC8/+0xA8, ListShop loop 257 sprite dari
    // +0x12088 turun 0x120 s.d. +0x88.
    script(c,
           {"CBugstarInterfaceD2[sink](BIG+0)",
            "operatorDelete[sink](BIG+0)",
            "CObjectD2[sink](BIG+0)", "CObjectDelete[sink](BIG+0)",
            "CPedD2[sink](BIG+0)", "CPedDelete[sink](BIG+0)",
            "CSprite2dD1[sink](BIG+200)",
            "CWidgetD2[sink](BIG+0)",
            "state d0 vptr=vtablePlayerInfo+16"},
           {"asing"}, "bgo d0 dasar",
           [&](int side) { seed(side); },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 4; ++i) {
                   seed(side);
                   (side ? r[i] : o[i])(g_big[side]);
                   out(std::string("selesai ") + names[i] + " vptr=" +
                       ptrTag(at<void*>(g_big[side], 0)));
               }
           },
           snap);
    script(c,
           {"CSprite2dD1[sink](BIG+168)",
            "state d0 vptr=vtableRoulette+16"},
           {"asing"}, "bgo d0 roulette",
           [&](int side) { seed(side); },
           [&](int side) {
               ClaimScope sc;
               (side ? r[4] : o[4])(g_big[side]);
           },
           snap);
    script(c,
           {"CSprite2dD1[sink](BIG+73864)",
            "CSprite2dD1[sink](BIG+136)",
            "state d0 vptr=vtableWidgetList+16"},
           {"asing"}, "bgo d0 listshop-loop",
           [&](int side) { seed(side); },
           [&](int side) {
               ClaimScope sc;
               (side ? r[5] : o[5])(g_big[side]);
               out("spriteCalls=" + num(countMap()["CSprite2dD1"]));
           },
           snap);
    // Mutasi di CWidgetD2: vptr ditukar (delete tetap BIG).
    // Reentransi D0 lain di operatorDelete#1.
    script(c, {"mutasi(CWidgetD2#1)", "state d0 vptr=T9+0"},
           {"asing"}, "bgo d0 mutasi-vptr",
           [&](int side) {
               seed(side);
               setHook("CWidgetD2", 1, [&, side] {
                   at<void*>(g_big[side], 0) = g_fab[side][9];
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[3] : o[3])(g_big[side]);
           },
           snap);
    script(c, {"mutasi(operatorDelete#1)", "CPedD2[sink](T0+0)"},
           {"asing"}, "bgo d0 reentransi",
           [&](int side) {
               seed(side);
               setHook("operatorDelete", 1, [&, side] {
                   ClaimScope sc;
                   (side ? r[2] : o[2])(g_fab[side][0]);
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[0] : o[0])(g_big[side]);
           },
           snap);
}

namespace bgo {
// gdtor daun: badan = urutan sink PLT di base array+offset,
// isi array tidak dibaca (TERAMATI disasm). Array di-register
// sebagai fabrikasi tag agar arg ternormalisasi offset.
void seedGdtorArrays(std::vector<Glob>& globs, int side) {
    seedFab(side);
    for (auto& g : globs)
        regFab(g.storage[side], g.size, g.tag ? g.tag : g.name);
}
} // namespace bgo

DT_TEST(gameother, bgo_gdtor_a,
        "__cxx_global_array_dtor.12@0x233658",
        "__cxx_global_array_dtor@0x235AA8",
        "__cxx_global_array_dtor.4@0x235AD4",
        "__cxx_global_array_dtor.6@0x235B24",
        "__cxx_global_array_dtor.8@0x235B74",
        "__cxx_global_array_dtor.10@0x235F38",
        "__cxx_global_array_dtor@0x236448",
        "__cxx_global_array_dtor.3@0x236490") {
    using namespace bgo;
    using Fn = void (*)();
    Fn o[8] = {}, r[8] = {};
    if (!c.pairAt<Fn>(0x233658,
                      "rev___cxx_global_array_dtor.12.ScriptFree", o[0],
                      r[0]))
        return;
    if (!c.pairAt<Fn>(0x235AA8, "rev___cxx_global_array_dtor.WorldFree2",
                      o[1], r[1]))
        return;
    if (!c.pairAt<Fn>(0x235AD4,
                      "rev___cxx_global_array_dtor.4.WorldFree2", o[2],
                      r[2]))
        return;
    if (!c.pairAt<Fn>(0x235B24,
                      "rev___cxx_global_array_dtor.6.WorldFree2", o[3],
                      r[3]))
        return;
    if (!c.pairAt<Fn>(0x235B74,
                      "rev___cxx_global_array_dtor.8.WorldFree2", o[4],
                      r[4]))
        return;
    if (!c.pairAt<Fn>(0x235F38,
                      "rev___cxx_global_array_dtor.10.RadarFree", o[5],
                      r[5]))
        return;
    if (!c.pairAt<Fn>(0x236448,
                      "rev___cxx_global_array_dtor.FurnitureManagerFree",
                      o[6], r[6]))
        return;
    if (!c.pairAt<Fn>(0x236490,
                      "rev___cxx_global_array_dtor.3.FurnitureManagerFree",
                      o[7], r[7]))
        return;
    const uintptr_t addrs[8] = {0x233658, 0x235AA8, 0x235AD4, 0x235B24,
                                0x235B74, 0x235F38, 0x236448, 0x236490};
    std::vector<Claim> claims;
    for (int i = 0; i < 8; ++i)
        claims.push_back({"gdtor_a", addrs[i],
                          {reinterpret_cast<void*>(o[i]),
                           reinterpret_cast<void*>(r[i])}});
    std::vector<Glob> globs = {
        {"_ZN11CTheScripts13ScriptSpritesE", 0x9FE848,
         "rev__ZN11CTheScripts13ScriptSpritesE", 1024, true, false},
        {"_ZN6CWorld7PlayersE", 0xBDC738, "rev__ZN6CWorld7PlayersE", 944, true,
         false},
        {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, "rev__ZN6CWorld11ms_aSectorsE",
         230400, true, false},
        {"_ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20,
         "rev__ZN6CWorld17ms_aRepeatSectorsE", 6144, true, false},
        {"_ZN6CWorld15ms_aLodPtrListsE", 0xC16720,
         "rev__ZN6CWorld15ms_aLodPtrListsE", 7200, true, false},
        {"_ZN6CRadar16RadarBlipSpritesE", 0xC24630,
         "rev__ZN6CRadar16RadarBlipSpritesE", 512, true, false},
        {"g_subGroupStore", 0xC28980, "rev_g_subGroupStore", 7168,
         true, false},
        {"g_furnitureStore", 0xC2A588, "rev_g_furnitureStore", 8192,
         true, false},
    };
    const char* tagsA[8] = {"ScriptSprites", "Players", "ms_aSectors",
                            "ms_aRepeatSectors", "ms_aLodPtrLists",
                            "RadarBlipSprites", "g_subGroupStore",
                            "g_furnitureStore"};
    for (int i = 0; i < 8; ++i) globs[i].tag = tagsA[i];
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN9CSprite2dD1Ev", CSprite2dD1,
                     &recV_P<kLbl_CSprite2dD1>),
                SINK("_ZN14CPlayerPedDataD1Ev", CPlayerPedDataD1,
                     &recV_P<kLbl_CPlayerPedDataD1>),
                SINK("_ZN18CPtrListDoubleLink5FlushEv",
                     CPtrListDoubleLinkFlush,
                     &recV_P<kLbl_CPtrListDoubleLinkFlush>),
                SINK("_ZN18CPtrListSingleLink5FlushEv",
                     CPtrListSingleLinkFlush,
                     &recV_P<kLbl_CPtrListSingleLinkFlush>),
                SINK("_ZN6List_cD1Ev", List_cD1,
                     &recV_P<kLbl_List_cD1>),
                SINK("_ZN10ListItem_cD2Ev", ListItem_cD2,
                     &recV_P<kLbl_ListItem_cD2>)},
               "bgo_gdtor_a"))
        return;
    auto snap = [&](int side) {
        (void)side;
        out("state gdtor_a sprite=" + num(countMap()["CSprite2dD1"]) +
            ",player=" + num(countMap()["CPlayerPedDataD1"]) +
            ",dbl=" + num(countMap()["CPtrListDoubleLinkFlush"]) +
            ",sgl=" + num(countMap()["CPtrListSingleLinkFlush"]) +
            ",list=" + num(countMap()["List_cD1"]) +
            ",item=" + num(countMap()["ListItem_cD2"]));
    };
    // Tiap gdtor sekali; offset pertama/terakhir + hitungan
    // membedakan badan (urutan penuh dibandingkan antar sisi).
    script(c,
           {"CSprite2dD1[sink](ScriptSprites+1016)",
            "CSprite2dD1[sink](ScriptSprites+0)",
            "CPlayerPedDataD1[sink](Players+480)",
            "CPlayerPedDataD1[sink](Players+8)",
            "CPtrListSingleLinkFlush[sink](ms_aSectors+230392)",
            "CPtrListDoubleLinkFlush[sink](ms_aSectors+230384)",
            "CPtrListDoubleLinkFlush[sink](ms_aRepeatSectors+6136)",
            "CPtrListSingleLinkFlush[sink](ms_aLodPtrLists+7192)",
            "CSprite2dD1[sink](RadarBlipSprites+504)",
            "List_cD1[sink](g_subGroupStore+7144)",
            "ListItem_cD2[sink](g_subGroupStore+7120)",
            "ListItem_cD2[sink](g_furnitureStore+8160)",
            "state gdtor_a sprite=192,player=2,dbl=15168,sgl=15300,"
            "list=128,item=384"},
           {"asing"}, "bgo gdtor_a semua",
           [&](int side) { seedGdtorArrays(globs, side); },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 8; ++i) (side ? r[i] : o[i])();
           },
           snap);
    // Mutasi isi array di sink pertama (badan tidak membaca
    // isi; urutan offset tak berubah), pulihkan sesudahnya.
    // Reentransi gdtor Radar di sink ScriptSprites.
    void* savedHead[2] = {nullptr, nullptr};
    script(c, {"mutasi(CSprite2dD1#1)", "head=T9+0"},
           {"asing"}, "bgo gdtor_a mutasi-isi",
           [&](int side) {
               seedGdtorArrays(globs, side);
               savedHead[side] =
                   at<void*>(globs[0].storage[side], 0);
               setHook("CSprite2dD1", 1, [&, side] {
                   at<void*>(globs[0].storage[side], 0) =
                       g_fab[side][9];
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[0] : o[0])();
               out("head=" +
                   ptrTag(at<void*>(globs[0].storage[side], 0)));
               at<void*>(globs[0].storage[side], 0) = savedHead[side];
           },
           snap);
    script(c, {"mutasi(CPlayerPedDataD1#1)",
               "CSprite2dD1[sink](RadarBlipSprites+504)"},
           {"asing"}, "bgo gdtor_a reentransi",
           [&](int side) {
               seedGdtorArrays(globs, side);
               setHook("CPlayerPedDataD1", 1, [&, side] {
                   ClaimScope sc;
                   (side ? r[5] : o[5])();
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[1] : o[1])();
           },
           snap);
}

DT_TEST(gameother, bgo_gdtor_b, "__cxx_global_array_dtor@0x239094",
        "__cxx_global_array_dtor.4@0x2390C8",
        "__cxx_global_array_dtor@0x23445C",
        "__cxx_global_array_dtor@0x234884",
        "__cxx_global_array_dtor@0x235D58",
        "__cxx_global_array_dtor@0x235EC4",
        "__cxx_global_array_dtor@0x2398D4") {
    using namespace bgo;
    using Fn = void (*)();
    Fn o[7] = {}, r[7] = {};
    if (!c.pairAt<Fn>(0x239094, "rev___cxx_global_array_dtor.FontFree2",
                      o[0], r[0]))
        return;
    if (!c.pairAt<Fn>(0x2390C8,
                      "rev___cxx_global_array_dtor.4.FontFree2", o[1],
                      r[1]))
        return;
    if (!c.pairAt<Fn>(0x23445C,
                      "rev__ZN13gtasa_lib_l0427GlobalArrayDtor_"
                      "AnimManagerEv",
                      o[2], r[2]))
        return;
    if (!c.pairAt<Fn>(0x234884,
                      "rev__ZN13gtasa_lib_l0433GlobalArrayDtor_Camera_"
                      "handShakerEv",
                      o[3], r[3]))
        return;
    if (!c.pairAt<Fn>(0x235D58,
                      "rev__ZN13gtasa_lib_l0419GlobalArrayDtor_hudEv",
                      o[4], r[4]))
        return;
    if (!c.pairAt<Fn>(0x235EC4,
                      "rev__ZN13gtasa_lib_l0429GlobalArrayDtor_"
                      "loadingscreenEv",
                      o[5], r[5]))
        return;
    if (!c.pairAt<Fn>(0x2398D4,
                      "rev__ZN13gtasa_lib_l0625GlobalArrayDtor_"
                      "specialfxEv",
                      o[6], r[6]))
        return;
    const uintptr_t addrs[7] = {0x239094, 0x2390C8, 0x23445C, 0x234884,
                                0x235D58, 0x235EC4, 0x2398D4};
    std::vector<Claim> claims;
    for (int i = 0; i < 7; ++i)
        claims.push_back({"gdtor_b", addrs[i],
                          {reinterpret_cast<void*>(o[i]),
                           reinterpret_cast<void*>(r[i])}});
    std::vector<Glob> globs = {
        {"_ZN5CFont6SpriteE", 0xCCC398, "rev__ZN5CFont6SpriteE", 24, true, false},
        {"_ZN5CFont9PS2SpriteE", 0xCCC3B0, "rev__ZN5CFont9PS2SpriteE", 120, true,
         false},
        {"_ZN12CAnimManager14ms_aAnimationsE", 0xB8EB80,
         "rev__ZN12CAnimManager14ms_aAnimationsE", 100000, true,
         false},
        {"gHandShaker", 0xBBA4F8, "rev_gHandShaker", 960, true, false},
        {"_ZN4CHud7SpritesE", 0xC1FA18, "rev__ZN4CHud7SpritesE", 48, true,
         false},
        {"_ZN14CLoadingScreen11m_aSplashesE", 0xC20EE0,
         "rev__ZN14CLoadingScreen11m_aSplashesE", 16, true, false},
        {"_ZN10C3dMarkers14m_aMarkerArrayE", 0xCFBB60,
         "rev__ZN10C3dMarkers14m_aMarkerArrayE", 5888, true, false},
    };
    const char* tagsB[7] = {"Sprite", "PS2Sprite", "ms_aAnimations",
                            "gHandShaker", "HudSprites", "m_aSplashes",
                            "m_aMarkerArray"};
    for (int i = 0; i < 7; ++i) globs[i].tag = tagsB[i];
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {SINK("_ZN9CSprite2dD1Ev", CSprite2dD1,
                     &recV_P<kLbl_CSprite2dD1>),
                SINK("_ZN19CAnimBlendHierarchyD1Ev",
                     CAnimBlendHierarchyD1,
                     &recV_P<kLbl_CAnimBlendHierarchyD1>),
                SINK("_ZN7CMatrixD1Ev", CMatrixD1,
                     &recV_P<kLbl_CMatrixD1>)},
               "bgo_gdtor_b"))
        return;
    auto snap = [&](int side) {
        (void)side;
        out("state gdtor_b sprite=" + num(countMap()["CSprite2dD1"]) +
            ",anim=" + num(countMap()["CAnimBlendHierarchyD1"]) +
            ",matrix=" + num(countMap()["CMatrixD1"]));
    };
    script(c,
           {"CSprite2dD1[sink](Sprite+16)",
            "CSprite2dD1[sink](PS2Sprite+112)",
            "CAnimBlendHierarchyD1[sink](ms_aAnimations+99960)",
            "CMatrixD1[sink](gHandShaker+864)",
            "CMatrixD1[sink](gHandShaker+64)",
            "CSprite2dD1[sink](HudSprites+40)",
            "CSprite2dD1[sink](m_aSplashes+8)",
            "CMatrixD1[sink](m_aMarkerArray+5768)",
            "CMatrixD1[sink](m_aMarkerArray+64)",
            "state gdtor_b sprite=26,anim=2500,matrix=38"},
           {"asing"}, "bgo gdtor_b semua",
           [&](int side) { seedGdtorArrays(globs, side); },
           [&](int side) {
               ClaimScope sc;
               for (int i = 0; i < 7; ++i) (side ? r[i] : o[i])();
           },
           snap);
    void* savedHead[2] = {nullptr, nullptr};
    script(c, {"mutasi(CMatrixD1#1)", "head=T9+0"},
           {"asing"}, "bgo gdtor_b mutasi-isi",
           [&](int side) {
               seedGdtorArrays(globs, side);
               savedHead[side] =
                   at<void*>(globs[6].storage[side], 0);
               setHook("CMatrixD1", 1, [&, side] {
                   at<void*>(globs[6].storage[side], 0) =
                       g_fab[side][9];
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[6] : o[6])();
               out("head=" +
                   ptrTag(at<void*>(globs[6].storage[side], 0)));
               at<void*>(globs[6].storage[side], 0) = savedHead[side];
           },
           snap);
    script(c, {"mutasi(CSprite2dD1#1)",
               "CMatrixD1[sink](gHandShaker+864)"},
           {"asing"}, "bgo gdtor_b reentransi",
           [&](int side) {
               seedGdtorArrays(globs, side);
               setHook("CSprite2dD1", 1, [&, side] {
                   ClaimScope sc;
                   (side ? r[3] : o[3])();
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? r[0] : o[0])();
           },
           snap);
}

DT_TEST(gameother, bgo_securom_pad, "_Z19SecuromStateDisplayv",
        "_ZL10PadHandler7RsEventPv") {
    using namespace bgo;
    using FnV = void (*)();
    using FnPad = int32_t (*)(int32_t, void*);
    FnV oSec = nullptr, rSec = nullptr;
    FnPad oPad = nullptr, rPad = nullptr;
    if (!c.pair<FnV>("_Z19SecuromStateDisplayv", oSec, rSec)) return;
    if (!c.pair<FnPad>("_ZL10PadHandler7RsEventPv", oPad, rPad))
        return;
    std::vector<Claim> claims = {
        {"_Z19SecuromStateDisplayv", 0x70BB28,
         {reinterpret_cast<void*>(oSec), reinterpret_cast<void*>(rSec)}},
        {"_ZL10PadHandler7RsEventPv", 0x709D5C,
         {reinterpret_cast<void*>(oPad), reinterpret_cast<void*>(rPad)}}};
    std::vector<Glob> globs = {
        {"triggerDisplay", 0xD3DCC0, "rev_triggerDisplay", 128, true,
         true},
        {"trapDisplay", 0xD3DD40, "rev_trapDisplay", 128, true, true},
        {"ControlsManager", 0xBBBC28, "rev_ControlsManager", 0x3900,
         true, false},
        {"_ZN4CPad20m_bMapPadOneToPadTwoE", 0xBC2990,
         "rev__ZN4CPad20m_bMapPadOneToPadTwoE", 4, true, true},
    };
    globs[2].tag = "ControlsManager";
    Sides sides;
    if (!setup(c, sides, claims, globs,
               {{"_ZN5CRGBAC1Ehhhh", "CRGBA",
                 reinterpret_cast<void*>(&recCRGBA)},
                SINK("_ZN5CFont8SetColorE5CRGBA", SetColor,
                     &recV_RGBA<kLbl_SetColor>),
                SINK("_ZN5CFont12SetFontStyleEh", SetFontStyle,
                     &recV_I<kLbl_SetFontStyle>),
                SINK("_ZN5CFont8SetScaleEf", SetScale,
                     &recV_F<kLbl_SetScale>),
                SINK("_ZN5CFont7SetEdgeEa", SetEdge,
                     &recV_I<kLbl_SetEdge>),
                SINK("_ZN5CFont12SetDropColorE5CRGBA", SetDropColor,
                     &recV_RGBA<kLbl_SetDropColor>),
                SINK("_ZN5CFont15SetProportionalEh", SetProportional,
                     &recV_I<kLbl_SetProportional>),
                SINK("_ZN5CFont8SetWrapxEf", SetWrapx,
                     &recV_F<kLbl_SetWrapx>),
                SINK("_ZN5CFont19SetRightJustifyWrapEf",
                     SetRightJustifyWrap,
                     &recV_F<kLbl_SetRightJustifyWrap>),
                SINK("_ZN5CFont14SetOrientationEh", SetOrientation,
                     &recV_I<kLbl_SetOrientation>),
                {"sprintf", "sprintf",
                 reinterpret_cast<void*>(&recSprintf)},
                {"_Z14AsciiToGxtCharPKcPt", "AsciiToGxtChar",
                 reinterpret_cast<void*>(&recAsciiToGxt)},
                {"_ZN5CFont11PrintStringEffPt", "PrintString",
                 reinterpret_cast<void*>(&recPrintString)},
                SINK("_ZN4CPad6GetPadEi", CPadGetPad,
                     &recP_I<kLbl_CPadGetPad>),
                SINK("_ZN24CControllerConfigManager20UpdateJoyButton"
                     "StateEi",
                     UpdateJoyButtonState,
                     &recV_PI<kLbl_UpdateJoyButtonState>),
                SINK("_ZN24CControllerConfigManager33UpdateJoyInConfig"
                     "Menus_ButtonDownEii",
                     ButtonDown, &recV_PII<kLbl_ButtonDown>),
                SINK("_ZN24CControllerConfigManager31UpdateJoyInConfig"
                     "Menus_ButtonUpEii",
                     ButtonUp, &recV_PII<kLbl_ButtonUp>)},
               "bgo_securom_pad"))
        return;
    // Region state pad ControlsManager+0x38EC bool[2][17]:
    // simpan/pulihkan manual (objek utuh tidak di-seed).
    unsigned char savedPad[2][34];
    for (int side = 0; side < 2; ++side)
        std::memcpy(savedPad[side],
                    static_cast<char*>(globs[2].storage[side]) + 0x38EC,
                    34);
    auto seed = [&](int side) {
        seedFab(side);
        regFab(globs[2].storage[side], 0x3900, "ControlsManager");
        std::memset(globs[0].storage[side], 0, 128);
        std::memset(globs[1].storage[side], 0, 128);
        unsigned char* state =
            static_cast<unsigned char*>(globs[2].storage[side]) +
            0x38EC;
        for (int i = 0; i < 34; ++i) state[i] = (i % 3 == 0) ? 1 : 0;
        at<uint32_t>(globs[3].storage[side], 0) = 0;
        retPMap()["CPadGetPad"] = {g_fab[side][0]};
    };
    auto snap = [&](int side) {
        std::string s = "state securom trigger=";
        for (int i = 0; i < 32; ++i)
            s += (i ? "," : "") +
                 num(at<uint32_t>(globs[0].storage[side], i * 4));
        s += " trap=";
        for (int i = 0; i < 32; ++i)
            s += (i ? "," : "") +
                 num(at<uint32_t>(globs[1].storage[side], i * 4));
        out(s);
    };
    // Setter font persis, lalu trigger/trap: baris i kiri
    // x=30/350, kanan i+16 x=160/450, y=140+12i, counter--.
    script(c,
           {"CRGBA[sink](asing,200,200,200,255)",
            "SetColor[sink](rgba=c8c8c8ff)",
            "SetFontStyle[sink](1)", "SetScale[sink](3f4ccccd)",
            "SetEdge[sink](2)", "SetDropColor[sink](rgba=000000ff)",
            "SetProportional[sink](1)", "SetWrapx[sink](44200000)",
            "SetRightJustifyWrap[sink](00000000)",
            "SetOrientation[sink](1)",
            "sprintf[sink](fmt=\"Trigger: %d\",out=\"Trigger: 0\"",
            "PrintString[sink](41f00000,430c0000,\"Trigger: 0\")",
            "PrintString[sink](43200000,430c0000,\"Trigger: 16\")",
            "PrintString[sink](43af0000,430c0000,\"Trap: 0\")",
            "PrintString[sink](43e10000,430c0000,\"Trap: 16\")"},
           {}, "bgo securom dasar",
           [&](int side) {
               seed(side);
               at<uint32_t>(globs[0].storage[side], 0) = 2;
               at<uint32_t>(globs[0].storage[side], 16 * 4) = 1;
               at<uint32_t>(globs[1].storage[side], 0) = 3;
               at<uint32_t>(globs[1].storage[side], 16 * 4) = 1;
               at<uint32_t>(globs[1].storage[side], 31 * 4) = 5;
           },
           [&](int side) {
               ClaimScope sc;
               (side ? rSec : oSec)();
               (side ? rSec : oSec)();
           },
           snap);
    // Semua counter nol: hanya setter, tanpa sprintf/print.
    script(c, {"SetOrientation[sink](1)"},
           {"sprintf[sink]", "PrintString[sink]"},
           "bgo securom nol",
           [&](int side) { seed(side); },
           [&](int side) {
               ClaimScope sc;
               (side ? rSec : oSec)();
           },
           snap);
    // Pad: event lain -> 2 tanpa sink; down pad0 map0 -> pad1;
    // down pad1 map1 -> pad1 (quirk csinc); up pad0 map0.
    // i=0 mentah, i>0 ? i+1:0 (down) / ? 0:i+1 (up).
    script(c,
           {"ret Pad=2", "CPadGetPad[sink](0,ret=T0+0)",
            "UpdateJoyButtonState[sink](ControlsManager+0,1)",
            "ButtonDown[sink](ControlsManager+0,1,1)",
            "ButtonDown[sink](ControlsManager+0,0,1)",
            "ButtonUp[sink](ControlsManager+0,0,1)",
            "ret Pad=1"},
           {"asing"}, "bgo pad dasar",
           [&](int side) { seed(side); },
           [&](int side) {
               ClaimScope sc;
               FnPad fn = side ? rPad : oPad;
               int32_t pad = 0;
               out("ret Pad=" + num(fn(30, &pad)));
               out("ret Pad=" + num(fn(31, &pad)));
               pad = 1;
               at<uint32_t>(globs[3].storage[side], 0) = 1;
               out("ret Pad=" + num(fn(31, &pad)));
               pad = 0;
               at<uint32_t>(globs[3].storage[side], 0) = 0;
               out("ret Pad=" + num(fn(32, &pad)));
           },
           snap);
    // Mutasi counter di PrintString#1 (reload lalu --):
    // 2 -> mutasi 10 -> 9. Mutasi state pad di
    // UpdateJoyButtonState (dibaca sesudah sink).
    script(c, {"mutasi(PrintString#1)"}, {}, "bgo securom mutasi",
           [&](int side) {
               seed(side);
               at<uint32_t>(globs[0].storage[side], 0) = 2;
               setHook("PrintString", 1, [&, side] {
                   at<uint32_t>(globs[0].storage[side], 0) = 10;
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? rSec : oSec)();
           },
           snap);
    script(c, {"mutasi(UpdateJoyButtonState#1)",
               "ButtonDown[sink](ControlsManager+0,7,1)"},
           {"asing"}, "bgo pad mutasi-state",
           [&](int side) {
               seed(side);
               setHook("UpdateJoyButtonState", 1, [&, side] {
                   unsigned char* state =
                       static_cast<unsigned char*>(
                           globs[2].storage[side]) +
                       0x38EC;
                   std::memset(state, 0, 34);
                   state[17 + 6] = 1; // pad1 i=6 -> 7
               });
           },
           [&](int side) {
               ClaimScope sc;
               int32_t pad = 0;
               out("ret Pad=" + num((side ? rPad : oPad)(31, &pad)));
           },
           snap);
    // Reentransi Pad di PrintString#1.
    script(c, {"mutasi(PrintString#1)", "ret Pad=1"}, {},
           "bgo securom reentransi-pad",
           [&](int side) {
               seed(side);
               at<uint32_t>(globs[0].storage[side], 0) = 1;
               setHook("PrintString", 1, [&, side] {
                   ClaimScope sc;
                   int32_t pad = 0;
                   out("ret Pad=" +
                       num((side ? rPad : oPad)(31, &pad)));
               });
           },
           [&](int side) {
               ClaimScope sc;
               (side ? rSec : oSec)();
           },
           snap);
    for (int side = 0; side < 2; ++side)
        std::memcpy(static_cast<char*>(globs[2].storage[side]) +
                        0x38EC,
                    savedPad[side], 34);
    restoreGlobs(globs);
}
