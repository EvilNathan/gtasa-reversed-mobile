// Batch6 OpenAL mixer: klaim 5 simbol sisa batch5
// (HEAD 11f1e1d saat port; ADB offline -- file ini BELUM
// jalan di perangkat, BELUM TERBUKTI).
// Pola batch1-5: GOT-recorder, global fabrikasi per sisi,
// oracle log+state orig-vs-rev, model-check anti no-op,
// setup gagal eksplisit bila slot GOT/global rev hilang.
//
// Klaim: aluMixData 0x2ffe3c, CalcSourceParams 0x30e584,
// CalcNonAttnSourceParams 0x30f884, MixSource 0x3127e0,
// opensl_callback 0x31b35c.
// Fix rev (disasm+DWARF ab39a4ce): layout ALsource 0x59e0 /
// ALCcontext 0xb8 / ALCdevice 0x16220 / ALlistener 0x84 /
// ALbuffer 0x50 / ALeffectslot 0x2110; tidak ada ALvoice
// terpisah (Hrtf+Params embedded); Calc* ABI
// (source,context); resampler point/linear/cubic via
// function pointer (bukan polyphase); MixSource queue/
// loop/pre-padding/filter direct+send; aluMixData lock/
// unlock, listener matrix, compaction swap-last, effect
// slot+default slot click-removal, bs2b stereo, konversi
// output semua DevFmtType; ComputeAngleGains ABI
// (device,angle,hwidth,ingain,gains); GetLerped/GetMoving
// ABI DWARF; aluMixData L37 3-arg; aluHandleDisconnect
// layout DWARF. Host: test_lib_l37/l38 hijau (host saja).
//
// Fabrikasi: device/context/listener/source/buffer queue/
// effect slot/Hrtf/bs2b/BackendFuncs per sisi di arena,
// pola awal identik, pointer dinormalisasi (arena offset +
// named function/global). GOT memset/math (powf/acosf/
// atan2f/cosf/asinf/log10f) direkam+hasil libm asli,
// fegetround/fesetround direkam dengan state rounding
// fabrikasi. Callback lock/unlock/Update/EffectState
// Update/Process/Enqueue perekam. Direct/function-pointer
// callee jalan asli kedua sisi, klaim hanya caller:
// Resample_* verified; ComputeAngleGains, GetLerped/
// GetMovingHrtfCoeffs, MixDirect_C, MixSend_C,
// MixDirect_Hrtf_C, al_print reversed/terklaim terpisah,
// TIDAK diklaim di case ini. Snapshot hash state penuh
// ternormalisasi (source/device/context/listener/slot/
// output) + field kunci; float dibandingkan bit-exact
// lewat hash -- beda ULP antar DSO akan gagal, tidak
// disembunyikan dengan toleransi.
//
// Skenario: CalcNonAttn mono/stereo(flag+fmt)/rear/quad/
// 5.1/6.1/7.1/invalid/no-buffer/DirectChannels/HRTF
// (termasuk LFE)/send+filter; CalcSource semua distance
// model, cone dalam/antara/luar, air absorption,
// Wet/DryGainAuto, doppler, head-relative vs matrix,
// HRTF moving/delta kecil/tidak moving, panning spread,
// send reverb/non-reverb; MixSource static float/short/
// byte/format lain, loop static, streaming pre-padding
// prev+wrap, queue advance/stop, step copy/point/linear/
// cubic, direct+send filter; aluMixData size<1, chunk
// >2048, mono/stereo+bs2b/format lain, semua DevFmtType,
// buffer null, invalid fmt, DeferUpdates, UpdateSources
// matrix, NeedsUpdate, compaction, effect/default slot;
// opensl_callback Enqueue sukses/error 1/16/99 +
// LogLevel 0/1.
//
// UNCHECKED (jalur UB orig, tidak difabrikasi): numAuxSends
// >4, Resampler di luar 0..2, Step=0, queue null pada
// static, loopEnd==loopStart saat wrap, Samples=0 loop
// tak hingga, NumChan negatif/>9, ChannelOffsets di luar
// -1..channels-1, buffer data alias SampleData1, NaN pada
// click-removal/cone, Hrtf null saat EnableHrtf, slot
// EffectState null. ResamplerPadding/PrePadding rev tabel
// lokal {0,1,2}/{0,0,1} sama isi tabel orig.
// Mutasi: tiap skrip satu mutasi eksplisit di sink/callback
// pemilik mode bila ada + reentransi g_inClaim.
// Bukti disasm dari libGTASA.so ab39a4ce di samptest
// (hanya dibaca); hash terkunci 12527bfd di docs/TARGET.md
// BELUM TERBUKTI untuk rincian slot. BELUM TERBUKTI di
// perangkat: integrator regen + build + run +
// apply_verified hanya yang lulus.
#include <cfenv>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

#include "../framework.h"

namespace batch6mix {
constexpr size_t kArenaSize = 0x400000;
alignas(16) static unsigned char g_arena[2][kArenaSize];
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
uintptr_t g_origBase = 0;
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string fbits(float v) {
    uint32_t u; std::memcpy(&u, &v, 4);
    char b[16]; std::snprintf(b, sizeof b, "%08x", u); return b;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    char b[24]; std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}
void fillPattern(unsigned char* p, size_t n, int seed = 7) {
    for (size_t i = 0; i < n; ++i) p[i] = (unsigned char)((i * 31 + seed * 17 + 5) & 0xFF);
}
struct Fab {
    int side = 0; size_t cur = 0;
    void* alloc(size_t n, size_t al = 8) {
        cur = (cur + al - 1) & ~(al - 1);
        void* p = g_arena[side] + cur; cur += n; return p;
    }
    unsigned char* bytes(size_t n, bool zero = false) {
        auto* p = static_cast<unsigned char*>(alloc(n, 1));
        if (zero) std::memset(p, 0, n);
        return p;
    }
    void* zeroObj(size_t n) { void* p = alloc(n, 16); std::memset(p, 0, n); return p; }
};
void resetSide(int side) { fillPattern(g_arena[side], kArenaSize, 7); }
struct NamedPtr { void* p[2]; size_t size; const char* name; };
std::vector<NamedPtr> g_named;
void registerNamed(void* o, void* r, const char* name, size_t size = 0) {
    for (auto& e : g_named) if (e.p[0] == o && e.p[1] == r) return;
    g_named.push_back({{o, r}, size, name});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (int s = 0; s < 2; ++s)
        if (q >= g_arena[s] && q < g_arena[s] + kArenaSize)
            return std::string(s == g_side ? "A+" : "Aasing+") + num((long long)(q - g_arena[s]));
    for (const auto& e : g_named) {
        const unsigned char* b = static_cast<const unsigned char*>(e.p[g_side]);
        if (b && q >= b && q < b + (e.size ? e.size : 1))
            return std::string("fn:") + e.name + "+" + num((long long)(q - b));
    }
    return "asing";
}
std::string hashNorm(const void* ptr, size_t n) {
    std::vector<unsigned char> buf(static_cast<const unsigned char*>(ptr),
                                   static_cast<const unsigned char*>(ptr) + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v; std::memcpy(&v, buf.data() + off, 8);
        const unsigned char* q = reinterpret_cast<const unsigned char*>((uintptr_t)v);
        uint64_t code = 0; bool hit = false;
        for (int s = 0; s < 2 && !hit; ++s)
            if (q >= g_arena[s] && q < g_arena[s] + kArenaSize) {
                code = 0xA0000000ull + (uint64_t)(q - g_arena[s]) +
                       (s == g_side ? 0 : 0x80000000ull); hit = true;
            }
        if (!hit)
            for (size_t i = 0; i < g_named.size(); ++i) {
                const unsigned char* b = static_cast<const unsigned char*>(g_named[i].p[g_side]);
                size_t sz = g_named[i].size ? g_named[i].size : 1;
                if (b && q >= b && q < b + sz) {
                    code = 0xC0000000ull + i * 0x100000 + (uint64_t)(q - b); hit = true; break;
                }
                b = static_cast<const unsigned char*>(g_named[i].p[1 - g_side]);
                if (b && q >= b && q < b + sz) {
                    code = 0xC8000000ull + i * 0x100000 + (uint64_t)(q - b); hit = true; break;
                }
            }
        if (hit) std::memcpy(buf.data() + off, &code, 8);
    }
    return hashBytes(buf.data(), n);
}
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + off);
}
template <typename T> T atc(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + off);
}
struct Preset { int mutateMode = 0; bool mutated = false; int enqueueRet = 0; };
Preset g_pre;
std::function<void(int)> g_mutateHook;
int g_round = 0;
void tryMutate(std::initializer_list<int> modes) {
    if (!g_pre.mutateMode || g_pre.mutated) return;
    for (int m : modes) if (m == g_pre.mutateMode) {
        g_pre.mutated = true;
        bool saved = g_inRecorder; g_inRecorder = true;
        out("mutasi(mode=" + num(m) + ",inClaim=" + num(g_inClaim ? 1 : 0) + ")");
        g_inRecorder = saved;
        if (g_mutateHook) g_mutateHook(m);
        return;
    }
}
void callClaimVoid(const std::function<void()>& fn) {
    bool saved = g_inClaim; g_inClaim = true; fn(); g_inClaim = saved;
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void recOut(const std::string& s) {
    if (!recActive()) return;
    g_inRecorder = true; out(s); g_inRecorder = false;
}
template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const std::string& what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side; g_out.clear(); g_pre = Preset{};
        g_mutateHook = nullptr; g_inClaim = false; g_inRecorder = false;
        g_round = 0; resetSide(side); fn(side); logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() && logs[0][i] == logs[1][i]) ++i;
        c.check(false, (what + " log beda @" + num((long long)i) +
                        " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
                        " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>")).c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const auto& w : want) if (joined.find(w) == std::string::npos) {
        c.check(false, (what + " model hilang: " + w).c_str()); return;
    }
    for (const auto& w : absent) if (joined.find(w) != std::string::npos) {
        c.check(false, (what + " model absen dilanggar: " + w).c_str()); return;
    }
    c.check(true, what.c_str());
}
// GOT patch (pola batch5)
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots; Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC) dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0}; size_t sizes[2] = {0, 0};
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
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r]; off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(symtab + sym * sizeof(Elf64_Sym));
            if (std::strcmp(reinterpret_cast<const char*>(strtab + s->st_name), name) == 0)
                slots.push_back(reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{}; if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
struct GotPatch {
    void** slot = nullptr; void* old = nullptr; bool ok = false;
    bool apply(void** s, void* value) {
        slot = s; long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page), (size_t)ps + sizeof(void*),
                     PROT_READ | PROT_WRITE) != 0) return false;
        old = *slot; *slot = value; ok = true; return true;
    }
    void restore() { if (ok && slot) *slot = old; ok = false; }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() { for (auto& p : patches) p.restore(); }
};
bool patchSink(dt::Ctx& c, Sides& s, void* fnOrig, void* fnRev,
               std::initializer_list<const char*> aliases, void* value,
               bool requireOrig, bool requireRev, const char* what) {
    int found[2] = {0, 0}; bool ok = true; void* fns[2] = {fnOrig, fnRev};
    for (const char* name : aliases)
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {name, std::string("rev_") + name};
            for (const auto& n : names)
                for (void** slot : findGotSlots(fns[side], n.c_str())) {
                    ++found[side]; bool dup = false;
                    for (auto& p : s.patches) if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value)) ok = false;
                }
        }
    bool good = ok && (!requireOrig || found[0] >= 1) && (!requireRev || found[1] >= 1);
    c.check(good, what); return good;
}
bool claimFn(dt::Ctx& c, const char* mangled, uintptr_t addr, void*& o, void*& r) {
    o = c.origFn(mangled); r = c.revFn(mangled);
    if (!o || !r) { c.check(false, mangled); return false; }
    if (!g_origBase) g_origBase = dsoBase(o);
    bool ok = g_origBase && reinterpret_cast<uintptr_t>(o) == g_origBase + addr;
    c.check(ok, (std::string(mangled) + " alamat ledger").c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
bool setupFn(dt::Ctx& c, const char* mangled, void*& o, void*& r) {
    o = c.origFn(mangled); r = c.revFn(mangled);
    bool ok = o && r;
    c.check(ok, (std::string("setup ") + mangled).c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
struct GlobalSlot {
    void* p[2] = {nullptr, nullptr}; size_t size = 0;
    std::vector<unsigned char> saved[2];
    void save() { for (int s = 0; s < 2; ++s)
        saved[s].assign(static_cast<unsigned char*>(p[s]), static_cast<unsigned char*>(p[s]) + size); }
    void restore() { for (int s = 0; s < 2; ++s)
        if (p[s] && saved[s].size() == size) std::memcpy(p[s], saved[s].data(), size); }
    template <typename T> T& v(int side) { return *static_cast<T*>(p[side]); }
};
struct GlobalGuard {
    std::vector<GlobalSlot*> slots;
    ~GlobalGuard() { for (auto* s : slots) s->restore(); }
};
bool resolveGlobal(dt::Ctx& c, uintptr_t origAddr,
                   std::initializer_list<const char*> revNames, size_t size,
                   const char* name, GlobalSlot& g, GlobalGuard& guard) {
    g.p[0] = reinterpret_cast<void*>(g_origBase + origAddr); g.p[1] = nullptr;
    for (const char* n : revNames) { g.p[1] = c.revNamedFn(n); if (g.p[1]) break; }
    g.size = size;
    bool ok = g_origBase && g.p[1] != nullptr;
    c.check(ok, (std::string("global ") + name).c_str());
    if (!ok) return false;
    g.save(); guard.slots.push_back(&g); registerNamed(g.p[0], g.p[1], name, size);
    return true;
}
// GOT recorders: math/memset hasil asli, tanpa log (jumlah call
// bisa beda inline/konstanta antar compiler; state oracle yang
// membandingkan). feget/fesetround dilog.
void* rec_memset(void* dst, int v, size_t n) {
    void* r = std::memset(dst, v, n); tryMutate({600}); return r;
}
float rec_powf(float a, float b) { float r = std::pow(a, b); tryMutate({601}); return r; }
float rec_acosf(float a) { float r = std::acos(a); tryMutate({602}); return r; }
float rec_atan2f(float a, float b) { float r = std::atan2(a, b); tryMutate({603}); return r; }
float rec_cosf(float a) { float r = std::cos(a); tryMutate({604}); return r; }
float rec_asinf(float a) { float r = std::asin(a); tryMutate({605}); return r; }
float rec_log10f(float a) { float r = std::log10(a); tryMutate({606}); return r; }
int rec_fegetround() { recOut("fegetround()=" + num(g_round)); tryMutate({607}); return g_round; }
int rec_fesetround(int r) {
    recOut("fesetround(" + num(r) + ")"); g_round = r; tryMutate({608}); return 0;
}
// Callback recorders
void cb_lock(void* dev) { recOut("lock(" + ptrTag(dev) + ")"); tryMutate({610}); }
void cb_unlock(void* dev) { recOut("unlock(" + ptrTag(dev) + ")"); tryMutate({611}); }
void cb_update(void* src, const void* ctx) {
    recOut("update(src=" + ptrTag(src) + ",ctx=" + ptrTag(ctx) + ")"); tryMutate({612});
}
void cb_effect_update(void* st, void* dev, const void* props) {
    recOut("effectUpdate(st=" + ptrTag(st) + ",dev=" + ptrTag(dev) +
           ",props=" + ptrTag(props) + ")"); tryMutate({613});
}
void cb_effect_process(void* st, unsigned samples, const float* in, float* outBuf) {
    recOut("effectProcess(st=" + ptrTag(st) + ",samples=" + num(samples) +
           ",in=" + ptrTag(in) + ",inHash=" + hashBytes((const unsigned char*)in, samples * 4) +
           ",out=" + ptrTag(outBuf) + ")");
    // Deterministik: tambahkan wet ke dry channel 0.
    for (unsigned i = 0; i < samples; ++i) outBuf[i] += in[i] * 0.5f;
    tryMutate({614});
}
int cb_enqueue(void* bq, const void* data, unsigned size) {
    recOut("enqueue(bq=" + ptrTag(bq) + ",data=" + ptrTag(data) +
           ",size=" + num(size) + ",hash=" + hashBytes((const unsigned char*)data, size) +
           ")=" + num(g_pre.enqueueRet));
    tryMutate({615});
    return g_pre.enqueueRet;
}

// Fabrikasi mixer
struct MixFab {
    unsigned char* device; unsigned char* context; unsigned char* listener;
    unsigned char* source; unsigned char* buffer; unsigned char* item;
    unsigned char* slot; unsigned char* defaultSlot; unsigned char* hrtf;
    unsigned char* bs2b; unsigned char* funcs;
    float* data;
};
MixFab makeFab(Fab& fab, int side, void* resampleCopy, void* dryMix, void* wetMix) {
    MixFab f;
    f.device = (unsigned char*)fab.zeroObj(0x16220);
    f.context = (unsigned char*)fab.zeroObj(0xb8);
    f.listener = (unsigned char*)fab.zeroObj(0x84);
    f.source = (unsigned char*)fab.zeroObj(0x59e0);
    f.buffer = (unsigned char*)fab.zeroObj(0x50);
    f.item = (unsigned char*)fab.zeroObj(0x18);
    f.slot = (unsigned char*)fab.zeroObj(0x2110);
    f.defaultSlot = (unsigned char*)fab.zeroObj(0x2110);
    f.hrtf = (unsigned char*)fab.zeroObj(0x38);
    f.bs2b = (unsigned char*)fab.zeroObj(104);
    f.funcs = (unsigned char*)fab.zeroObj(0x70);
    f.data = (float*)fab.alloc(8192 * sizeof(float), 16);
    for (int i = 0; i < 8192; ++i) f.data[i] = (float)((i % 97) - 48) / 64.0f;
    // device
    at<unsigned char>(f.device, 0x04) = 1;
    at<unsigned>(f.device, 0x34) = 48000;
    at<unsigned>(f.device, 0x38) = 1024;
    at<int>(f.device, 0x40) = 0x1501; // FmtChans stereo
    at<int>(f.device, 0x44) = 0x1406; // FmtType float
    at<unsigned>(f.device, 0x64) = 2; // NumAuxSends
    at<void*>(f.device, 0xe0) = f.hrtf;
    for (int i = 0; i < 9; ++i) at<int>(f.device, 0xf8 + i * 4) = -1;
    at<int>(f.device, 0xf8) = 0; at<int>(f.device, 0xfc) = 1;
    at<int>(f.device, 0x11c) = 0; at<int>(f.device, 0x120) = 1;
    at<float>(f.device, 0x140) = -1.5707963705062866f;
    at<float>(f.device, 0x144) = 1.5707963705062866f;
    at<unsigned>(f.device, 0x164) = 2;
    at<void*>(f.device, 0x161e8) = f.defaultSlot;
    at<void*>(f.device, 0x161f0) = f.context;
    at<void*>(f.device, 0x161f8) = f.funcs;
    at<void*>(f.funcs, 0x58) = (void*)cb_lock;
    at<void*>(f.funcs, 0x60) = (void*)cb_unlock;
    // context/listener
    at<void*>(f.context, 0x08) = f.listener;
    at<int>(f.context, 0x68) = 0xd002;
    at<float>(f.context, 0x70) = 1.0f;
    at<float>(f.context, 0x74) = 1.0f;
    at<float>(f.context, 0x78) = 343.3f;
    at<void*>(f.context, 0xa0) = f.device;
    at<float>(f.listener, 0x18) = 0; at<float>(f.listener, 0x1c) = 0;
    at<float>(f.listener, 0x20) = -1;
    at<float>(f.listener, 0x28) = 1;
    at<float>(f.listener, 0x30) = 0.9f;
    at<float>(f.listener, 0x34) = 1.0f;
    at<float>(f.listener, 0x38) = 1; at<float>(f.listener, 0x4c) = 1;
    at<float>(f.listener, 0x60) = 1; at<float>(f.listener, 0x74) = 1;
    // buffer/item
    at<void*>(f.buffer, 0) = f.data;
    at<int>(f.buffer, 0x08) = 48000;
    at<int>(f.buffer, 0x10) = 4096;
    at<int>(f.buffer, 0x14) = 0x1500;
    at<int>(f.buffer, 0x18) = 0x1406;
    at<int>(f.buffer, 0x2c) = 4096;
    at<void*>(f.item, 0) = f.buffer;
    // slots: effect type 1 (reverb), AuxSendAuto=1, state recorder
    for (unsigned char* slot : {f.slot, f.defaultSlot}) {
        at<int>(slot, 0) = 1;
        at<float>(slot, 0x14) = 2.0f;
        at<float>(slot, 0x2c) = 0.5f;
        at<float>(slot, 0x30) = 0.25f;
        at<float>(slot, 0xe0) = 1.0f;
        slot[0xe4] = 1;
        unsigned char* st = (unsigned char*)fab.zeroObj(0x20);
        at<void*>(st, 0x10) = (void*)cb_effect_update;
        at<void*>(st, 0x18) = (void*)cb_effect_process;
        at<void*>(slot, 0xf0) = st;
    }
    // hrtf tables kecil deterministik
    at<unsigned>(f.hrtf, 0) = 48000;
    at<unsigned>(f.hrtf, 0x04) = 32;
    f.hrtf[0x08] = 5;
    unsigned char* az = fab.bytes(5, true);
    unsigned short* ev = (unsigned short*)fab.alloc(5 * 2, 2);
    short* coeffs = (short*)fab.alloc(20 * 32 * 2, 2);
    unsigned char* delays = fab.bytes(20, true);
    for (int i = 0; i < 5; ++i) { az[i] = 4; ev[i] = (unsigned short)(i * 4); }
    for (int i = 0; i < 20 * 32; ++i) coeffs[i] = (short)(8000 + (i % 500));
    for (int i = 0; i < 20; ++i) delays[i] = (unsigned char)(5 + i);
    at<void*>(f.hrtf, 0x10) = az; at<void*>(f.hrtf, 0x18) = ev;
    at<void*>(f.hrtf, 0x20) = coeffs; at<void*>(f.hrtf, 0x28) = delays;
    // bs2b state
    at<double>(f.bs2b, 0x08) = 0.1; at<double>(f.bs2b, 0x10) = 0.2;
    at<double>(f.bs2b, 0x18) = 0.3; at<double>(f.bs2b, 0x20) = -0.3;
    at<double>(f.bs2b, 0x28) = 0.4; at<float>(f.bs2b, 0x30) = 0.8f;
    // source defaults
    at<float>(f.source, 0x00) = 1.0f;  // Pitch
    at<float>(f.source, 0x04) = 0.8f;  // Gain
    at<float>(f.source, 0x08) = 0.2f;  // OuterGain
    at<float>(f.source, 0x0c) = 0.0f;
    at<float>(f.source, 0x10) = 1.0f;
    at<float>(f.source, 0x14) = 180.0f;
    at<float>(f.source, 0x18) = 360.0f;
    at<float>(f.source, 0x1c) = 1.0f;
    at<float>(f.source, 0x20) = 100.0f;
    at<float>(f.source, 0x24) = 1.0f;
    at<float>(f.source, 0x28) = 1.0f;
    at<float>(f.source, 0x30) = -2.0f;
    at<float>(f.source, 0x40) = -1.0f; // Orientation x? (z at +0x48)
    at<float>(f.source, 0x48) = -1.0f;
    at<int>(f.source, 0x50) = 0xd002;
    at<float>(f.source, 0x58) = 0.5f;  // OuterGainHF
    at<float>(f.source, 0x64) = 1.0f;  // DopplerFactor
    at<int>(f.source, 0x68) = 1;       // Resampler linear
    at<int>(f.source, 0x7c) = 0x1028;  // static
    at<int>(f.source, 0x80) = 0x1012;  // playing
    at<void*>(f.source, 0x90) = f.item;
    at<unsigned>(f.source, 0x98) = 1;
    at<unsigned>(f.source, 0xa0) = 1;  // NumChannels
    at<unsigned>(f.source, 0xa4) = 4;  // SampleSize
    at<float>(f.source, 0xa8) = 1.0f;
    at<float>(f.source, 0xac) = 0.7f;
    for (int i = 0; i < 4; ++i) {
        at<void*>(f.source, 0xb0 + i * 0x10) = i == 1 ? (void*)f.slot : nullptr;
        at<float>(f.source, 0xb8 + i * 0x10) = 0.5f;
        at<float>(f.source, 0xbc + i * 0x10) = 0.6f;
    }
    at<void*>(f.source, 0x2e10) = resampleCopy;
    at<void*>(f.source, 0x2e18) = dryMix;
    at<void*>(f.source, 0x2e20) = wetMix;
    at<int>(f.source, 0x2e28) = 0x4000;
    at<void*>(f.source, 0x59c8) = (void*)cb_update;
    (void)side;
    return f;
}
std::string snapSource(const MixFab& f) {
    return "srcHash=" + hashNorm(f.source, 0x59e0) +
           " state=" + num(atc<int>(f.source, 0x80)) +
           " pos=" + num(atc<unsigned>(f.source, 0x88)) + "/" +
           num(atc<unsigned>(f.source, 0x8c)) +
           " played=" + num(atc<unsigned>(f.source, 0x9c)) +
           " step=" + num(atc<int>(f.source, 0x2e28)) +
           " resample=" + ptrTag(atc<void*>(f.source, 0x2e10)) +
           " dry=" + ptrTag(atc<void*>(f.source, 0x2e18)) +
           " wet=" + ptrTag(atc<void*>(f.source, 0x2e20)) +
           " gain00=" + fbits(atc<float>(f.source, 0x56d0)) +
           " gain01=" + fbits(atc<float>(f.source, 0x56d4)) +
           " directCoeff=" + fbits(atc<float>(f.source, 0x5814)) +
           " send0=" + ptrTag(atc<void*>(f.source, 0x5860)) + "/" +
           fbits(atc<float>(f.source, 0x5868)) +
           " send1=" + ptrTag(atc<void*>(f.source, 0x58b8)) + "/" +
           fbits(atc<float>(f.source, 0x58c0));
}
std::string snapDevice(const MixFab& f) {
    return "devHash=" + hashNorm(f.device, 0x16220) +
           " ctxHash=" + hashNorm(f.context, 0xb8) +
           " lisHash=" + hashNorm(f.listener, 0x84) +
           " slotHash=" + hashNorm(f.slot, 0x2110) +
           " defHash=" + hashNorm(f.defaultSlot, 0x2110);
}

void case_batch6_mixer(dt::Ctx& c) {
    void *oAlu, *rAlu, *oCalc, *rCalc, *oNon, *rNon, *oMix, *rMix, *oSl, *rSl;
    bool ok = true;
    ok &= claimFn(c, "aluMixData", 0x2FFE3C, oAlu, rAlu);
    ok &= claimFn(c, "CalcSourceParams", 0x30E584, oCalc, rCalc);
    ok &= claimFn(c, "CalcNonAttnSourceParams", 0x30F884, oNon, rNon);
    ok &= claimFn(c, "MixSource", 0x3127E0, oMix, rMix);
    ok &= claimFn(c, "opensl_callback", 0x31B35C, oSl, rSl);
    void *oCopy, *rCopy, *oPoint, *rPoint, *oLerp, *rLerp, *oCubic, *rCubic;
    void *oDry, *rDry, *oWet, *rWet, *oHrtfMix, *rHrtfMix;
    ok &= setupFn(c, "Resample_copy32_C", oCopy, rCopy);
    ok &= setupFn(c, "Resample_point32_C", oPoint, rPoint);
    ok &= setupFn(c, "Resample_lerp32_C", oLerp, rLerp);
    ok &= setupFn(c, "Resample_cubic32_C", oCubic, rCubic);
    ok &= setupFn(c, "MixDirect_C", oDry, rDry);
    ok &= setupFn(c, "MixSend_C", oWet, rWet);
    ok &= setupFn(c, "MixDirect_Hrtf_C", oHrtfMix, rHrtfMix);
    void *oAngle, *rAngle, *oLerped, *rLerped, *oMoving, *rMoving;
    ok &= setupFn(c, "ComputeAngleGains", oAngle, rAngle);
    ok &= setupFn(c, "GetLerpedHrtfCoeffs", oLerped, rLerped);
    ok &= setupFn(c, "GetMovingHrtfCoeffs", oMoving, rMoving);
    if (!ok) return;
    using CalcFn = void (*)(void*, const void*);
    using MixFn = void (*)(void*, void*, unsigned);
    using AluFn = void (*)(void*, void*, int);
    using SlFn = void (*)(void*, void*);
    CalcFn calc[2] = {(CalcFn)oCalc, (CalcFn)rCalc};
    CalcFn non[2] = {(CalcFn)oNon, (CalcFn)rNon};
    MixFn mix[2] = {(MixFn)oMix, (MixFn)rMix};
    AluFn alu[2] = {(AluFn)oAlu, (AluFn)rAlu};
    SlFn sl[2] = {(SlFn)oSl, (SlFn)rSl};
    void* copyFn[2] = {oCopy, rCopy};
    void* dryFn[2] = {oDry, rDry};
    void* wetFn[2] = {oWet, rWet};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oAlu, rAlu, n, v, ro, rr, w);
    };
    patch({"memset"}, (void*)rec_memset, true, false, "got memset");
    patch({"powf"}, (void*)rec_powf, true, false, "got powf");
    patch({"acosf"}, (void*)rec_acosf, true, false, "got acosf");
    patch({"atan2f"}, (void*)rec_atan2f, true, false, "got atan2f");
    patch({"cosf"}, (void*)rec_cosf, true, false, "got cosf");
    patch({"asinf"}, (void*)rec_asinf, true, false, "got asinf");
    patch({"log10f"}, (void*)rec_log10f, true, false, "got log10f");
    patch({"fegetround"}, (void*)rec_fegetround, true, true, "got fegetround");
    patch({"fesetround"}, (void*)rec_fesetround, true, true, "got fesetround");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot coneScale, zScale, logLevel;
    ok &= resolveGlobal(c, 0x85D95C, {"rev_ConeScale"}, 4, "ConeScale", coneScale, guard);
    ok &= resolveGlobal(c, 0x85D960, {"rev_ZScale"}, 4, "ZScale", zScale, guard);
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4, "LogLevel", logLevel, guard);
    if (!ok) return;
    auto seedGlobals = [&](int side, float cone = 1.0f, float z = 1.0f, int log = 0) {
        coneScale.v<float>(side) = cone;
        zScale.v<float>(side) = z;
        logLevel.v<int>(side) = log;
    };

    // CalcNonAttnSourceParams
    auto nonScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; seedGlobals(side);
            MixFab f = makeFab(fab, side, copyFn[side], dryFn[side], wetFn[side]);
            static const int kChans[] = {0x1500,0x1501,0x1501,0x1502,0x1503,
                                         0x1504,0x1505,0x1506,0x9999,0x1500,
                                         0x1504,0x1501,0x1500};
            at<int>(f.buffer, 0x14) = kChans[kind];
            if (kind == 2) at<unsigned>(f.device, 0xf4) = 0x10000;
            if (kind == 9) at<void*>(f.item, 0) = nullptr; // no buffer
            if (kind == 10) f.device[0x16208] = 1;         // HRTF + LFE
            if (kind == 11) { f.device[0x16208] = 1; at<int>(f.device, 0x40) = 0x1500; }
            if (kind == 12) f.source[0x54] = 1;           // DirectChannels
            if (kind == 1) at<float>(f.source, 0) = 0.5f; // step lerp
            if (kind == 3) { at<int>(f.source, 0x68) = 2; at<float>(f.source, 0) = 2; }
            if (kind == 4) { at<int>(f.source, 0x68) = 0; at<float>(f.source, 0) = 100; }
            g_pre.mutateMode = 600;
            g_mutateHook = [&](int) { at<float>(f.source, 0x04) = 0.1f; };
            callClaimVoid([&] { non[side](f.source, f.context); });
            out("non kind=" + num(kind) + " " + snapSource(f));
        };
    };
    for (int k = 0; k < 13; ++k)
        script(c, {"non kind=" + num(k)}, {}, "CalcNonAttn " + num(k), nonScript(k));

    // CalcSourceParams
    auto calcScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; seedGlobals(side, kind == 12 ? 0.5f : 1.0f,
                                       kind == 13 ? -1.0f : 1.0f);
            MixFab f = makeFab(fab, side, copyFn[side], dryFn[side], wetFn[side]);
            static const int kModels[] = {0,0xd001,0xd002,0xd003,0xd004,
                                          0xd005,0xd006,0x9999};
            if (kind < 8) at<int>(f.context, 0x68) = kModels[kind];
            if (kind == 8) { // cone antara + autos + air
                at<float>(f.source, 0x14) = 90; at<float>(f.source, 0x18) = 270;
                at<float>(f.source, 0x5c) = 1.0f; at<float>(f.source, 0x60) = 0.5f;
                f.source[0x55] = f.source[0x56] = f.source[0x57] = 1;
            }
            if (kind == 9) { // cone luar + doppler + velocity
                at<float>(f.source, 0x14) = 10; at<float>(f.source, 0x18) = 20;
                at<float>(f.source, 0x34) = 10; at<float>(f.listener, 0x78) = 5;
            }
            if (kind == 10) { // head relative
                f.source[0x4c] = 1; at<float>(f.listener, 0x78) = 3;
            }
            if (kind == 11) { // matrix transform non-trivial
                at<float>(f.listener, 0x38) = 0; at<float>(f.listener, 0x3c) = 1;
                at<float>(f.listener, 0x48) = -1; at<float>(f.listener, 0x4c) = 0;
                at<float>(f.listener, 0x68) = 1; at<float>(f.listener, 0x6c) = 2;
            }
            if (kind == 12 || kind == 13) f.device[0x16208] = 1; // HRTF
            if (kind == 14) { // HRTF moving delta besar
                f.device[0x16208] = 1; f.source[0xf0] = 1;
                at<int>(f.source, 0xf4) = 100;
                at<float>(f.source, 0x2e50) = 0.01f;
            }
            if (kind == 15) { // HRTF moving delta kecil (skip store)
                f.device[0x16208] = 1; f.source[0xf0] = 1;
                at<int>(f.source, 0xf4) = 100;
                // Gain/Dir sama dengan hasil hitung pendekatan:
                // directGain ~0.8*att(1/(1+sqrt5-1))*0.9
                at<float>(f.source, 0x2e50) = 0.321f;
                at<float>(f.source, 0x2e54) = 0.4472136f;
                at<float>(f.source, 0x2e58) = 0;
                at<float>(f.source, 0x2e5c) = -0.8944272f;
            }
            if (kind == 16) { // no buffer + source distance model
                at<void*>(f.item, 0) = nullptr;
                f.context[0x6c] = 1; at<int>(f.source, 0x50) = 0xd005;
            }
            g_pre.mutateMode = 601;
            g_mutateHook = [&](int) { at<float>(f.source, 0x04) = 0.1f; };
            callClaimVoid([&] { calc[side](f.source, f.context); });
            out("calc kind=" + num(kind) + " moving=" + num(f.source[0xf0]) +
                " counter=" + num(atc<int>(f.source, 0xf4)) + " " + snapSource(f));
        };
    };
    for (int k = 0; k < 17; ++k)
        script(c, {"calc kind=" + num(k)}, {}, "CalcSource " + num(k), calcScript(k));

    // MixSource
    auto mixScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; seedGlobals(side);
            MixFab f = makeFab(fab, side, copyFn[side], dryFn[side], wetFn[side]);
            // Params send slot/gain seperti hasil Calc
            at<void*>(f.source, 0x5860) = f.defaultSlot;
            at<float>(f.source, 0x5868) = 0.3f;
            at<void*>(f.source, 0x58b8) = f.slot;
            at<float>(f.source, 0x58c0) = 0.2f;
            at<float>(f.source, 0x56d0) = 0.5f;
            at<float>(f.source, 0x56d4) = 0.25f;
            at<float>(f.source, 0x5814) = 0.1f;
            unsigned todo = 256;
            if (kind == 1) { // short stereo step lerp
                at<int>(f.buffer, 0x18) = 0x1402;
                at<unsigned>(f.source, 0xa0) = 2; at<unsigned>(f.source, 0xa4) = 2;
                at<int>(f.source, 0x2e28) = 0x2000;
                at<void*>(f.source, 0x2e10) = side ? rLerp : oLerp;
                at<float>(f.source, 0x56d8) = 0.4f;
            }
            if (kind == 2) { // byte cubic pre-padding
                at<int>(f.buffer, 0x18) = 0x1400;
                at<unsigned>(f.source, 0xa4) = 1;
                at<int>(f.source, 0x68) = 2; at<int>(f.source, 0x2e28) = 0x6000;
                at<void*>(f.source, 0x2e10) = side ? rCubic : oCubic;
                at<unsigned>(f.source, 0x88) = 0;
            }
            if (kind == 3) { // format lain + point
                at<int>(f.buffer, 0x18) = 0x1404;
                at<int>(f.source, 0x68) = 0; at<int>(f.source, 0x2e28) = 0x8000;
                at<void*>(f.source, 0x2e10) = side ? rPoint : oPoint;
            }
            if (kind == 4) { // static looping wrap
                f.source[0x4d] = 1;
                at<int>(f.buffer, 0x10) = 300; at<int>(f.buffer, 0x28) = 50;
                at<int>(f.buffer, 0x2c) = 250;
                at<unsigned>(f.source, 0x88) = 240;
            }
            if (kind == 5) { // static stop di akhir
                at<int>(f.buffer, 0x10) = 300; at<int>(f.buffer, 0x2c) = 300;
                at<unsigned>(f.source, 0x88) = 290;
            }
            if (kind == 6 || kind == 7) { // streaming queue 2 buffer
                at<int>(f.source, 0x7c) = 0x1029;
                unsigned char* buf2 = (unsigned char*)fab.zeroObj(0x50);
                unsigned char* item2 = (unsigned char*)fab.zeroObj(0x18);
                at<void*>(buf2, 0) = f.data + 4096;
                at<int>(buf2, 0x10) = 200; at<int>(buf2, 0x14) = 0x1500;
                at<int>(buf2, 0x18) = 0x1406; at<int>(buf2, 0x2c) = 200;
                at<void*>(item2, 0) = buf2; at<void*>(item2, 0x10) = f.item;
                at<void*>(f.item, 0x08) = item2;
                at<int>(f.buffer, 0x10) = 200; at<int>(f.buffer, 0x2c) = 200;
                at<unsigned>(f.source, 0x98) = 2;
                if (kind == 6) { // advance ke buffer kedua
                    at<unsigned>(f.source, 0x88) = 190;
                } else { // pre-padding dari prev (cubic), di buffer kedua
                    at<int>(f.source, 0x68) = 2; at<int>(f.source, 0x2e28) = 0x4000;
                    at<void*>(f.source, 0x2e10) = side ? rCubic : oCubic;
                    at<unsigned>(f.source, 0x88) = 0;
                    at<unsigned>(f.source, 0x9c) = 1;
                    at<int>(f.source, 0x2e28) = 0x6000;
                }
            }
            if (kind == 8) { // NumChannels 0 + todo besar
                at<unsigned>(f.source, 0xa0) = 0; todo = 3000;
            }
            if (kind == 9) { // tidak playing: iterasi pertama tetap jalan
                at<int>(f.source, 0x80) = 0x1014; todo = 64;
            }
            g_pre.mutateMode = 610;
            g_mutateHook = [&](int) { at<float>(f.source, 0x56d0) = 0.9f; };
            callClaimVoid([&] { mix[side](f.source, f.device, todo); });
            out("mix kind=" + num(kind) + " " + snapSource(f) + " " + snapDevice(f));
        };
    };
    for (int k = 0; k < 10; ++k)
        script(c, {"mix kind=" + num(k)}, {}, "MixSource " + num(k), mixScript(k));

    // aluMixData
    auto aluScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side}; seedGlobals(side);
            MixFab f = makeFab(fab, side, copyFn[side], dryFn[side], wetFn[side]);
            // source siap mix
            at<float>(f.source, 0x56d0) = 0.5f;
            at<float>(f.source, 0x56d4) = 0.25f;
            at<void*>(f.source, 0x5860) = f.defaultSlot;
            at<float>(f.source, 0x5868) = 0.3f;
            unsigned char* srcArr = (unsigned char*)fab.alloc(8 * 4, 8);
            unsigned char* slotArr = (unsigned char*)fab.alloc(8 * 2, 8);
            at<void*>(srcArr, 0) = f.source;
            at<void*>(f.context, 0x80) = srcArr;
            at<int>(f.context, 0x88) = 1;
            at<void*>(slotArr, 0) = f.slot;
            at<void*>(f.context, 0x90) = slotArr;
            at<int>(f.context, 0x98) = 1;
            at<int>(f.slot, 0xe8) = 1;
            at<int>(f.defaultSlot, 0xe8) = 1;
            at<float>(f.slot, 0x2100) = 0.1f;
            at<float>(f.defaultSlot, 0x2104) = 0.05f;
            at<float>(f.device, 0x16190) = 0.02f;
            at<float>(f.device, 0x16194) = 0.03f;
            unsigned char* outBuf = fab.bytes(65536, true);
            int size = 256;
            if (kind == 0) size = 0;
            if (kind == 1) size = -5;
            if (kind == 2) { at<int>(f.device, 0x40) = 0x1500; // mono
                             at<int>(f.device, 0xf8) = -1; at<int>(f.device, 0x100) = 0; }
            if (kind == 3) at<void*>(f.device, 0xe8) = f.bs2b; // stereo bs2b
            if (kind >= 4 && kind <= 10) {
                static const int kTypes[] = {0x1400,0x1401,0x1402,0x1403,0x1404,0x1405,0x1406};
                at<int>(f.device, 0x44) = kTypes[kind - 4];
            }
            if (kind == 11) { // quad + chunk >2048
                at<int>(f.device, 0x40) = 0x1503; size = 3000;
                at<int>(f.device, 0x108) = 2; at<int>(f.device, 0x10c) = 3;
            }
            if (kind == 12) { // invalid fmt/type
                at<int>(f.device, 0x40) = 0x9999; at<int>(f.device, 0x44) = 0x9999;
            }
            if (kind == 13) { // defer + compaction + update
                at<int>(f.context, 0x7c) = 1;
                unsigned char* dead = (unsigned char*)fab.zeroObj(0x59e0);
                at<int>(dead, 0x80) = 0x1014;
                at<void*>(srcArr, 8) = dead;
                at<void*>(srcArr, 16) = f.source;
                at<int>(f.context, 0x88) = 3;
            }
            if (kind == 14) { // UpdateSources matrix + NeedsUpdate
                at<int>(f.context, 0x64) = 1;
                at<int>(f.source, 0x59c0) = 1;
                at<float>(f.listener, 0x00) = 1; at<float>(f.listener, 0x08) = 2;
                at<float>(f.listener, 0x0c) = 3;
            }
            if (kind == 15) { // buffer null
                outBuf = nullptr; size = 512;
            }
            if (kind == 16) { // 5.1 side + no default slot
                at<int>(f.device, 0x40) = (int)0x80000000;
                at<void*>(f.device, 0x161e8) = nullptr;
                for (int i = 0; i < 6; ++i) at<int>(f.device, 0xf8 + i * 4) = i;
            }
            g_pre.mutateMode = 610;
            g_mutateHook = [&](int) { at<float>(f.device, 0x16190) = 0.5f; };
            callClaimVoid([&] { alu[side](f.device, outBuf, size); });
            out("alu kind=" + num(kind) + " round=" + num(g_round) +
                " active=" + num(atc<int>(f.context, 0x88)) +
                " outHash=" + (outBuf ? hashBytes(outBuf, 32768) : std::string("NULL")) +
                " " + snapSource(f) + " " + snapDevice(f));
        };
    };
    for (int k = 0; k < 17; ++k) {
        std::vector<std::string> want = {"alu kind=" + num(k), "lock(", "unlock(",
                                         "fegetround", "fesetround(3)"};
        if (k < 2) want = {"alu kind=" + num(k), "fegetround", "fesetround(3)"};
        script(c, want, {}, "aluMixData " + num(k), aluScript(k));
    }

    // opensl_callback
    auto slScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedGlobals(side, 1.0f, 1.0f, kind == 3 ? 0 : 1);
            MixFab f = makeFab(fab, side, copyFn[side], dryFn[side], wetFn[side]);
            at<float>(f.source, 0x56d0) = 0.5f;
            at<float>(f.source, 0x56d4) = 0.25f;
            unsigned char* srcArr = (unsigned char*)fab.alloc(8, 8);
            at<void*>(srcArr, 0) = f.source;
            at<void*>(f.context, 0x80) = srcArr;
            at<int>(f.context, 0x88) = 1;
            unsigned char* extra = (unsigned char*)fab.zeroObj(0x30);
            unsigned char* buf = fab.bytes(4096, true);
            at<void*>(extra, 0x20) = buf;
            at<unsigned>(extra, 0x28) = 1024;
            at<unsigned>(extra, 0x2c) = 8; // 128 frame stereo float
            at<void*>(f.device, 0x16200) = extra;
            unsigned char* vtable = (unsigned char*)fab.zeroObj(8);
            at<void*>(vtable, 0) = (void*)cb_enqueue;
            unsigned char* bq = (unsigned char*)fab.zeroObj(8);
            at<void*>(bq, 0) = vtable;
            static const int kRet[] = {0, 1, 16, 99, 99};
            g_pre.enqueueRet = kRet[kind];
            g_pre.mutateMode = 615;
            g_mutateHook = [&](int) { buf[0] ^= 0xff; };
            callClaimVoid([&] { sl[side](bq, f.device); });
            out("sl kind=" + num(kind) + " bufHash=" + hashBytes(buf, 1024) +
                " " + snapSource(f) + " " + snapDevice(f));
        };
    };
    for (int k = 0; k < 5; ++k)
        script(c, {"sl kind=" + num(k), "enqueue(", "lock("}, {},
               "opensl_callback " + num(k), slScript(k));
}
} // namespace batch6mix

DT_TEST(batch6, case_batch6_mixer, "aluMixData", "CalcSourceParams",
        "CalcNonAttnSourceParams", "MixSource", "opensl_callback") {
    batch6mix::case_batch6_mixer(c);
}
