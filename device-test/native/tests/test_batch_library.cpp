// Differential A/B batch Library/CRT: 57 simbol,
// 21948 byte, 11 case. Slice eksklusif subsystem
// Library/CRT (fan-out besar Farhan), HEAD awal
// 19e95df. Audit ledger + regex DT_TEST
// gen_includes.py + status-overrides.csv saat
// file ditulis: Library/CRT reversed belum
// terklaim regex 196 baris / 164532 byte
// (termasuk trio tak-terlihat regex di bawah);
// sesudah file ini 139 baris / 142584 byte.
// Tiap simbol di bawah tepat 1 baris ledger,
// status reversed, belum terklaim regex, dan
// tidak ada di 4 case tak-terlihat regex
// (jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture).
// Trio mahal jpeg_fdct_float 444 /
// jpeg_make_c_derived_tbl 644 /
// NvCreateTextureFromHHDDSImage 432 TIDAK
// diklaim: sudah ada di case tak-terlihat itu
// dan tidak dipaksa di sini.
//
// Kelompok per pola oracle:
// 1 batch_jpeg_decomp_leaf (8): fabrikasi
//   cinfo/controller + callback perekam
//   error/emit/reset/quantize/upsample/access.
// 2 batch_jpeg_decomp_main (6): fabrikasi
//   buffer/xbuffer + callback coef/post/idct/
//   entropy/method/color_convert; jcopy/jzero
//   seberang sink tidak diklaim (orig PLT,
//   rev inline memcpy/memset), efeknya
//   teramati di hash baris/MCU_buffer.
// 3 batch_jpeg_marker (5): stream fabrikasi
//   src fill/skip perekam + emit/error/alloc.
// 4 batch_jpeg_comp (6): fabrikasi compress
//   + callback prep/coef/cconvert/downsample/
//   alloc/do_float_dct perekam.
// 5 batch_openal_process (4): fabrikasi state
//   pure + sinf GOT-recorder (Modulator).
// 6 batch_openal_mixdirect (2): fabrikasi
//   voice/device pure, badan identik dibedakan
//   skrip+model per simbol.
// 7 batch_openal_release (4): fabrikasi map +
//   free/sched_yield/memset GOT-recorder +
//   thunk global di-seed in-place; FreeThunk
//   Entry rev eksternal tidak di-patch (orig
//   inline), efeknya teramati di thunk state.
// 8 batch_openal_thread_backend (8): GOT
//   recorder malloc/free/pthread/mutex/assert/
//   getspecific + global ListLock/LocalContext/
//   LoadedHrtfs di-seed in-place.
// 9 batch_openal_jni_print (5): GOT recorder
//   snprintf/vsnprintf/fputs/fflush/log/
//   GetJavaVM + global LogFile/javaVM/
//   apportable di-seed in-place.
// 10 batch_nv (5): global thiz/globalVM/queue
//   di-seed in-place + log/malloc/strncpy/
//   pthread_create GOT-recorder.
// 11 batch_mpg123 (4): tabel global di-seed
//   in-place + stream fabrikasi + malloc/free/
//   memcpy GOT-recorder; memset rev sf2
//   seberang sink tidak diklaim (orig tanpa
//   panggilan memset), efek di scf dump.
//
// Oracle tiap skrip: log perekam persis sama
// kedua sisi (argumen ternormalisasi tag
// fabrikasi/heap/identitas fungsi/global,
// bukan alamat mentah) + snapshot state
// ternormalisasi + model-check substring wajib
// hadir/absen per simbol. Float buffer
// diringkas kuantisasi 1e-5 + sum/min/max/
// ujung (toleransi ala framework NearF, bukan
// bit-exact; FMA/ULP beda jadwal tidak
// diklaim). Setup gagal eksplisit bila fn
// orig bukan base+alamat ledger, fn rev
// hilang, slot GOT sink tidak ada di salah
// satu DSO yang disyaratkan, atau global rev
// tidak ditemukan. Global di-seed in-place
// kedua sisi dan dipulihkan utuh sesudah
// case. Mutasi perekam eksplisit per mode
// sekali per skrip di sink pemilik mode;
// hasil sink ditangkap sebelum mutasi;
// reentransi menyimpan/memulihkan flag
// g_inClaim agar sink luar tetap terekam.
// Isi seberang sink tidak diklaim; direct-bl
// tidak diklaim (consume_markers ditolak:
// direct-bl start_input_pass 0x56dc7c).
//
// Fix source terbukti disasm ab39a4ce:
// prepare_for_output_pass 0x5708c0 dummy-pass:
// orig Errexit(48) lalu langsung blok progress
// + return, start_pass tidak dijalankan; rev
// lama lanjut start_pass. Fix L10Jpeg.cpp
// (was_dummy ditangkap di awal; jalur 2pass
// yang menyetel is_dummy tetap start_pass) +
// host test test_lib_l10_jpeg lulus.
// Divergensi lain yang dinyatakan, tidak
// di-fix: ReleaseALBuffers/Filters rev cek
// null entry (orig deref tanpa cek) -- skrip
// tidak memakai entry null, jalur itu
// unchecked. aluHandleDisconnect contexts
// offset orig 0x161f0 vs rev modelled 0x1c0
// di-seed per sisi, snapshot logis.
// android_stop_playback return register jalur
// !running tidak dilog (orig sisa ptr, rev 0).
// __assert2 file/line/func string tidak
// dilog (path build), hanya expr. Batch34
// cluster D: slot GOT __assert2 hanya ada di
// orig (rev ter-build NDEBUG, assert LeaveCS
// ter-compile-out, TERAMATI relokasi ELF), jadi
// sink ini TIDAK bisa dikeluarkan kedua-asli
// (orig abort, rev diam). Perekam dipasang
// orig-saja; skrip A/B UnlockLists memakai
// ret==0 (+reentransi), jalur assert gagal
// dicek eksplisit per sisi di luar script()
// sebagai divergensi flag build yang dinyatakan,
// bukan bukti A/B.
//
// Ditolak/tidak diklaim gelombang ini: trio
// tak-terlihat di atas; per simbol lama
// (NvAPKSize/Close, HDSkipInputData,
// JPegCompress*/DecompressToVram,
// Verify/ReleaseContext, MOB_ConfigValueStr,
// android_sigaction, load_file,
// TexelToColor8888, Flow/Menu OnBack,
// OS_DebugBreak, NativeNotifyNetworkChange,
// AND_SystemInitialize, nvGetSystemCapab.,
// NVEventEGL*/GetOrientation/ReleaseTexture,
// read_restart_marker, start_pass_huff_decoder,
// read_markers, alc_cleanup/SetRTPriority/
// opensl_*, EchoUpdate, null_start_playback,
// alc_deinit, decode_the_frame,
// consume_markers); png_image_*/png_write_*
// direct-bl; zlib deflate/trees layout rev
// tidak kompatibel + delegasi platform;
// global ctor Frontend/Camera + array_dtor
// duplikat; badan besar orkestrasi/state-hidup
// (NVEventJNIInit, alcOpenDevice,
// alc_initconfig, aluMixData, GetHrtf,
// MixSource, CalcSourceParams, mpg123 layer
// besar, png_image_read_colormap, dst).
//
// BELUM TERBUKTI: file ini belum jalan di
// perangkat; verified tidak naik karena file
// ditulis. Integrator regen cases.inc/
// ledger.inc, build APK, run, lalu
// apply_verified hanya untuk yang lulus.
// Hash terkunci 12527bfd di docs/TARGET.md
// BELUM TERBUKTI untuk rincian slot; bukti
// disasm dari libGTASA.so ab39a4ce di
// samptest (hanya dibaca).
#include "../framework.h"

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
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

namespace batchlib {

// ---------------------------------------------------------- arena/fab
constexpr size_t kArenaSize = 0x80000;
constexpr size_t kHeapSize = 0x10000;
alignas(16) static unsigned char g_arena[2][kArenaSize];
alignas(16) static unsigned char g_heap[2][kHeapSize];
size_t g_heapCur[2] = {0, 0};
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
// Guard perekam (pola cluster A batch34): dipasang SEBELUM
// string log dibangun dan dilepas sesudah lokal string
// hancur (dideklarasikan pertama di perekam), agar
// alokasi/dealokasi perekam sendiri passthrough ke
// allocator asli, bukan arena/nullptr/rekursi.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
// Implementasi asli allocator/libc per DSO: nilai slot GOT
// lama saat patch (GotPatch.old di patchSink), bukan dlsym
// RTLD_NEXT. Passthrough memakai old sisi rev bila ada:
// kode adapter hidup di DSO rev, jadi pasangan alloc/free
// adapter harus memakai allocator yang sama walau g_side
// sedang menunjuk sisi orig; alokasi badan klaim hanya
// terjadi di dalam claim (arena preset + log).
void* g_realMalloc[2] = {};
void* g_realFree[2] = {};
void* g_realMemcpy[2] = {};
void* g_realMemset[2] = {};
void* g_realStrncpy[2] = {};
void* g_realSnprintf[2] = {};
void* g_realVsnprintf[2] = {};
void* g_realPthreadCreate[2] = {};
void* g_realPthreadJoin[2] = {};
void* g_realAttrInit[2] = {};
void* g_realAttrSetstacksize[2] = {};
void* g_realAttrDestroy[2] = {};
void* g_realMutexUnlock[2] = {};
void* g_realGetspecific[2] = {};
void* realFn(void* perSide[2]) {
    return perSide[1] ? perSide[1] : perSide[0];
}
void captureReal(const std::string& name, int side, void* old) {
    if (!old) return;
    struct Ent {
        const char* plain;
        const char* rev;
        void** slot;
    };
    const Ent ents[] = {
        {"malloc", "rev_malloc", g_realMalloc},
        {"free", "rev_free", g_realFree},
        {"memcpy", "rev_memcpy", g_realMemcpy},
        {"memset", "rev_memset", g_realMemset},
        {"strncpy", "rev_strncpy", g_realStrncpy},
        {"snprintf", "rev_snprintf", g_realSnprintf},
        {"vsnprintf", "rev_vsnprintf", g_realVsnprintf},
        {"pthread_create", "rev_pthread_create",
         g_realPthreadCreate},
        {"pthread_join", "rev_pthread_join", g_realPthreadJoin},
        {"pthread_attr_init", "rev_pthread_attr_init",
         g_realAttrInit},
        {"pthread_attr_setstacksize",
         "rev_pthread_attr_setstacksize",
         g_realAttrSetstacksize},
        {"pthread_attr_destroy", "rev_pthread_attr_destroy",
         g_realAttrDestroy},
        {"pthread_mutex_unlock", "rev_pthread_mutex_unlock",
         g_realMutexUnlock},
        {"pthread_getspecific", "rev_pthread_getspecific",
         g_realGetspecific},
    };
    for (const Ent& e : ents) {
        // Nama polos menang atas rev_: slot polos DSO rev
        // dipakai adapter sendiri.
        if (name == e.plain)
            e.slot[side] = old;
        else if (name == e.rev && !e.slot[side])
            e.slot[side] = old;
    }
}
uintptr_t g_origBase = 0;
std::vector<std::string> g_out;
void out(const std::string& s) {
    RecGuard recGuard;
    g_out.push_back(s);
}
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%08x", v);
    return b;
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
void fillPattern(unsigned char* p, size_t n, int seed = 7) {
    for (size_t i = 0; i < n; ++i)
        p[i] = (unsigned char)((i * 31 + seed * 17 + 5) & 0xFF);
}
struct Fab {
    int side = 0;
    size_t cur = 0;
    void* alloc(size_t n, size_t al = 8) {
        cur = (cur + al - 1) & ~(al - 1);
        void* p = g_arena[side] + cur;
        cur += n;
        return p;
    }
    unsigned char* bytes(size_t n) {
        return static_cast<unsigned char*>(alloc(n, 1));
    }
    template <typename T> T* obj(size_t n = 1) {
        return static_cast<T*>(alloc(sizeof(T) * n, alignof(T)));
    }
};
void resetSide(int side) {
    fillPattern(g_arena[side], kArenaSize, 7);
    fillPattern(g_heap[side], kHeapSize, 13);
    g_heapCur[side] = 0;
}
void* heapAlloc(size_t n) {
    size_t cur = (g_heapCur[g_side] + 15) & ~size_t(15);
    if (cur + n > kHeapSize) return nullptr;
    g_heapCur[g_side] = cur + n;
    return g_heap[g_side] + cur;
}

// ---------------------------------------------------------- ptr tag
struct NamedPtr {
    void* p[2];
    const char* name;
};
std::vector<NamedPtr> g_named;
void registerNamed(void* o, void* r, const char* name) {
    g_named.push_back({{o, r}, name});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (int s = 0; s < 2; ++s) {
        if (q >= g_arena[s] && q < g_arena[s] + kArenaSize)
            return std::string(s == g_side ? "A+" : "Aasing+") +
                   num((long long)(q - g_arena[s]));
        if (q >= g_heap[s] && q < g_heap[s] + kHeapSize)
            return std::string(s == g_side ? "H+" : "Hasing+") +
                   num((long long)(q - g_heap[s]));
    }
    for (const auto& e : g_named)
        if (e.p[g_side] == p) return std::string("fn:") + e.name;
    for (const auto& e : g_named)
        if (e.p[1 - g_side] == p)
            return std::string("fnasing:") + e.name;
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 96 && s[i]; ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\n') r += "\\n";
        else if (c >= 32 && c < 127) r += (char)c;
        else {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02x", c);
            r += b;
        }
    }
    return r + "\"";
}
// Hash ternormalisasi: pointer arena/heap/terdaftar
// diganti kode offset/indeks sebelum hash.
std::string hashNorm(const void* ptr, size_t n) {
    std::vector<unsigned char> buf(
        static_cast<const unsigned char*>(ptr),
        static_cast<const unsigned char*>(ptr) + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v;
        std::memcpy(&v, buf.data() + off, 8);
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>((uintptr_t)v);
        uint64_t code = 0;
        bool hit = false;
        for (int s = 0; s < 2 && !hit; ++s) {
            if (q >= g_arena[s] && q < g_arena[s] + kArenaSize) {
                code = 0xA0000000ull + (uint64_t)(q - g_arena[s]) +
                       (s == g_side ? 0 : 0x80000000ull);
                hit = true;
            } else if (q >= g_heap[s] &&
                       q < g_heap[s] + kHeapSize) {
                code = 0xB0000000ull + (uint64_t)(q - g_heap[s]) +
                       (s == g_side ? 0 : 0x80000000ull);
                hit = true;
            }
        }
        if (!hit) {
            for (size_t i = 0; i < g_named.size(); ++i) {
                if (g_named[i].p[g_side] ==
                    reinterpret_cast<void*>((uintptr_t)v)) {
                    code = 0xC0000000ull + i;
                    hit = true;
                    break;
                }
                if (g_named[i].p[1 - g_side] ==
                    reinterpret_cast<void*>((uintptr_t)v)) {
                    code = 0xC8000000ull + i;
                    hit = true;
                    break;
                }
            }
        }
        if (hit) std::memcpy(buf.data() + off, &code, 8);
    }
    return hashBytes(buf.data(), n);
}
std::string floatDump(const float* p, size_t n) {
    double sum = 0, sq = 0;
    float mn = n ? p[0] : 0, mx = mn;
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        sum += p[i];
        sq += (double)p[i] * p[i];
        if (p[i] < mn) mn = p[i];
        if (p[i] > mx) mx = p[i];
        long long q = std::llround((double)p[i] * 100000.0);
        h ^= (uint64_t)(q + 0x9e3779b97f4a7c15ull);
        h *= 1099511628211ull;
    }
    char b[256];
    std::snprintf(b, sizeof b,
                  "n=%zu sum=%.9g sq=%.9g min=%.7g max=%.7g "
                  "qh=%016llx head=%.7g,%.7g tail=%.7g,%.7g",
                  n, sum, sq, (double)mn, (double)mx,
                  (unsigned long long)h, n ? (double)p[0] : 0,
                  n > 1 ? (double)p[1] : 0,
                  n > 1 ? (double)p[n - 2] : 0,
                  n ? (double)p[n - 1] : 0);
    return b;
}

// ---------------------------------------------------------- preset
struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int cbRet[16] = {};
    int fillRet[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    int mallocNullAt = -1; // hitungan malloc yang null
    int allocNullAt = -1;
    int pthreadCreateRet[4] = {};
    int pthreadJoinRet = 0;
    int attrInitRet = 0;
    int attrSetRet = 0;
    int mutexUnlockRet = 0;
    void* getspecificRet = nullptr;
    int snprintfRet = -999; // -999 = hasil format asli
    int vsnprintfRet = -999;
    int cbOutDelta = 0; // mutasi *out_ctr callback upsample
    int cbOutSet = -1;
};
Preset g_pre;
struct Counts {
    int cb = 0, fill = 0, malloc_ = 0, free_ = 0, create = 0,
        join = 0, error = 0, emit = 0, log = 0, yield = 0,
        memcpy_ = 0, memset_ = 0, sinf_ = 0, alloc = 0;
};
Counts g_cnt;
std::function<void(int)> g_mutateHook;
void tryMutate(std::initializer_list<int> modes) {
    if (!g_pre.mutateMode || g_pre.mutated) return;
    for (int m : modes) {
        if (m == g_pre.mutateMode) {
            g_pre.mutated = true;
            bool saved = g_inRecorder;
            g_inRecorder = true;
            out("mutasi(mode=" + num(m) + ")");
            g_inRecorder = saved;
            if (g_mutateHook) g_mutateHook(m);
            return;
        }
    }
}
template <typename Fn> auto callClaim(Fn&& fn) -> decltype(fn()) {
    bool saved = g_inClaim;
    g_inClaim = true;
    auto r = fn();
    g_inClaim = saved;
    return r;
}
void callClaimVoid(const std::function<void()>& fn) {
    bool saved = g_inClaim;
    g_inClaim = true;
    fn();
    g_inClaim = saved;
}
bool recActive() { return g_inClaim && !g_inRecorder; }

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        g_mutateHook = nullptr;
        g_inClaim = false;
        g_inRecorder = false;
        resetSide(side);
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
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const auto& w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) +
                            " model hilang: " + w).c_str());
            return;
        }
    for (const auto& w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w).c_str());
            return;
        }
    c.check(true, what);
}

// ---------------------------------------------------------- GOT patch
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            // Hanya slot GOT asli; ABS64 .data.rel.ro bukan
            // slot GOT dan tidak di-patch (batch35/36).
            unsigned relType = ELF64_R_TYPE(rel->r_info);
            if (relType != R_AARCH64_JUMP_SLOT &&
                relType != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    norm(rel->r_offset)));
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
// Patch sink di kedua DSO (nama polos + rev_).
// requireOrig/requireRev: setup gagal eksplisit
// bila slot tidak ditemukan di sisi itu.
bool patchSink(dt::Ctx& c, Sides& s, void* fnOrig, void* fnRev,
               std::initializer_list<const char*> aliases,
               void* value, bool requireOrig, bool requireRev,
               const char* what) {
    int found[2] = {0, 0};
    bool ok = true;
    void* fns[2] = {fnOrig, fnRev};
    for (const char* name : aliases) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (const auto& n : names) {
                for (void** slot :
                     findGotSlots(fns[side], n.c_str())) {
                    ++found[side];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value))
                        ok = false;
                    // Simpan implementasi asli per DSO untuk
                    // passthrough di luar claim (cluster A).
                    captureReal(n, side, s.patches.back().old);
                }
            }
        }
    }
    bool good = ok && (!requireOrig || found[0] >= 1) &&
                (!requireRev || found[1] >= 1);
    c.check(good, what);
    return good;
}
bool claimFn(dt::Ctx& c, const char* mangled, uintptr_t addr,
             void*& o, void*& r) {
    o = c.origFn(mangled);
    r = c.revFn(mangled);
    if (!o || !r) {
        c.check(false, mangled);
        return false;
    }
    if (!g_origBase) g_origBase = dsoBase(o);
    bool ok = g_origBase &&
              reinterpret_cast<uintptr_t>(o) == g_origBase + addr;
    c.check(ok, (std::string(mangled) + " alamat ledger").c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
// Global di-seed in-place, dipulihkan utuh.
struct GlobalSlot {
    void* p[2] = {nullptr, nullptr};
    size_t size = 0;
    std::vector<unsigned char> saved[2];
    void save() {
        for (int s = 0; s < 2; ++s) {
            saved[s].assign(
                static_cast<unsigned char*>(p[s]),
                static_cast<unsigned char*>(p[s]) + size);
        }
    }
    void restore() {
        for (int s = 0; s < 2; ++s)
            if (p[s] && saved[s].size() == size)
                std::memcpy(p[s], saved[s].data(), size);
    }
};
struct GlobalGuard {
    std::vector<GlobalSlot*> slots;
    ~GlobalGuard() {
        for (auto* s : slots) s->restore();
    }
};
bool resolveGlobal(dt::Ctx& c, uintptr_t origAddr,
                   std::initializer_list<const char*> revNames,
                   size_t size, const char* name, GlobalSlot& g,
                   GlobalGuard& guard) {
    g.p[0] = reinterpret_cast<void*>(g_origBase + origAddr);
    g.p[1] = nullptr;
    for (const char* n : revNames) {
        g.p[1] = c.revNamedFn(n);
        if (g.p[1]) break;
    }
    g.size = size;
    bool ok = g_origBase && g.p[1] != nullptr;
    c.check(ok, (std::string("global ") + name).c_str());
    if (!ok) return false;
    g.save();
    guard.slots.push_back(&g);
    registerNamed(g.p[0], g.p[1], name);
    return true;
}
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) +
                                 off);
}
template <typename T> T atc(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + off);
}

// ---------------------------------------------------------- perekam GOT
// Passthrough cluster A (batch35 save-wave31.md §5):
// di luar claim (!recActive: seeding/script adapter atau
// perekam sendiri) panggil implementasi asli dari slot
// GOT lama; arena/preset/log/counter hanya di dalam
// claim. Sebelumnya alokasi adapter sesudah patch
// menerima arena heapAlloc/null dan free tidak pernah
// membebaskan.
void* rec_malloc(size_t n) {
    if (!recActive()) {
        if (void* real = realFn(g_realMalloc))
            return reinterpret_cast<void* (*)(size_t)>(real)(n);
        return nullptr; // setup gagal eksplisit, old belum ada
    }
    int idx = g_cnt.malloc_++;
    void* r = (idx == g_pre.mallocNullAt) ? nullptr : heapAlloc(n);
    {
        RecGuard recGuard;
        out("malloc(n=" + num((long long)n) + ")=" + ptrTag(r));
    }
    tryMutate({900, 901});
    return r;
}
void rec_free(void* p) {
    if (!recActive()) {
        // Pointer arena/heap fabrikasi klaim jangan di-free
        // asli (bocor seperti sebelumnya); sisanya dealokasi
        // adapter sendiri passthrough.
        const unsigned char* q =
            static_cast<const unsigned char*>(p);
        for (int s = 0; s < 2; ++s)
            if ((q >= g_arena[s] && q < g_arena[s] + kArenaSize) ||
                (q >= g_heap[s] && q < g_heap[s] + kHeapSize))
                return;
        if (void* real = realFn(g_realFree))
            reinterpret_cast<void (*)(void*)>(real)(p);
        return;
    }
    ++g_cnt.free_;
    {
        RecGuard recGuard;
        out("free(" + ptrTag(p) + ")");
    }
    tryMutate({910, 911, 912});
}
void* rec_memcpy(void* dst, const void* src, size_t n) {
    if (!recActive()) {
        if (void* real = realFn(g_realMemcpy))
            return reinterpret_cast<void* (*)(void*, const void*,
                                               size_t)>(real)(
                dst, src, n);
        auto* d = static_cast<unsigned char*>(dst);
        const auto* s = static_cast<const unsigned char*>(src);
        for (size_t i = 0; i < n; ++i) d[i] = s[i];
        return dst;
    }
    ++g_cnt.memcpy_;
    {
        RecGuard recGuard;
        out("memcpy(dst=" + ptrTag(dst) + ",src=" + ptrTag(src) +
            ",n=" + num((long long)n) + ",srcHash=" +
            hashBytes(static_cast<const unsigned char*>(src), n) +
            ")");
        std::memcpy(dst, src, n);
    }
    tryMutate({920});
    return dst;
}
void* rec_memset(void* dst, int v, size_t n) {
    if (!recActive()) {
        if (void* real = realFn(g_realMemset))
            return reinterpret_cast<void* (*)(void*, int, size_t)>(
                real)(dst, v, n);
        auto* d = static_cast<unsigned char*>(dst);
        for (size_t i = 0; i < n; ++i) d[i] = (unsigned char)v;
        return dst;
    }
    ++g_cnt.memset_;
    {
        RecGuard recGuard;
        out("memset(dst=" + ptrTag(dst) + ",v=" + num(v) +
            ",n=" + num((long long)n) + ")");
        std::memset(dst, v, n);
    }
    tryMutate({921});
    return dst;
}
char* rec_strncpy(char* dst, const char* src, size_t n) {
    if (!recActive()) {
        if (void* real = realFn(g_realStrncpy))
            return reinterpret_cast<char* (*)(char*, const char*,
                                              size_t)>(real)(
                dst, src, n);
        size_t i = 0;
        for (; i < n && src[i]; ++i) dst[i] = src[i];
        for (; i < n; ++i) dst[i] = '\0';
        return dst;
    }
    char* r;
    {
        RecGuard recGuard;
        out("strncpy(dst=" + ptrTag(dst) + ",src=" + strTag(src) +
            ",n=" + num((long long)n) + ")");
        r = std::strncpy(dst, src, n);
    }
    tryMutate({922});
    return r;
}
float rec_sinf(float x) {
    ++g_cnt.sinf_;
    float r = std::sin(x);
    if (recActive()) {
        g_inRecorder = true;
        uint32_t xb, rb;
        std::memcpy(&xb, &x, 4);
        std::memcpy(&rb, &r, 4);
        out("sinf(x=" + hex32(xb) + ")=" + hex32(rb));
        g_inRecorder = false;
    }
    tryMutate({930, 931});
    return r;
}
int rec_sched_yield() {
    ++g_cnt.yield;
    if (recActive()) {
        g_inRecorder = true;
        out("sched_yield()");
        g_inRecorder = false;
    }
    tryMutate({940, 941});
    return 0;
}
int rec_pthread_create(void* thread, const void* attr,
                       void* (*start)(void*), void* arg) {
    if (!recActive()) {
        if (void* real = realFn(g_realPthreadCreate))
            return reinterpret_cast<int (*)(void*, const void*,
                                            void* (*)(void*),
                                            void*)>(real)(
                thread, attr, start, arg);
        return 0;
    }
    int idx = g_cnt.create++;
    int r = g_pre.pthreadCreateRet[idx < 4 ? idx : 3];
    {
        RecGuard recGuard;
        out("pthread_create(thread=" + ptrTag(thread) +
            ",attr=" + ptrTag(attr) +
            (attr ? ",attrHash=" + hashNorm(attr, 56) : "") +
            ",start=" + ptrTag(reinterpret_cast<void*>(start)) +
            ",arg=" + ptrTag(arg) + ")=" + num(r));
    }
    if (r == 0 && thread)
        *static_cast<uint64_t*>(thread) = 0xABC000 + idx;
    tryMutate({950, 951});
    return r;
}
int rec_pthread_join(uint64_t thread, void** retval) {
    if (!recActive()) {
        if (void* real = realFn(g_realPthreadJoin))
            return reinterpret_cast<int (*)(uint64_t, void**)>(
                real)(thread, retval);
        return 0;
    }
    ++g_cnt.join;
    int r = g_pre.pthreadJoinRet;
    {
        RecGuard recGuard;
        out("pthread_join(thread=" + hex32((uint32_t)thread) +
            ",retval=" + ptrTag(retval) + ")=" + num(r));
    }
    tryMutate({960, 961});
    return r;
}
int rec_attr_init(void* attr) {
    if (!recActive()) {
        if (void* real = realFn(g_realAttrInit))
            return reinterpret_cast<int (*)(void*)>(real)(attr);
        return 0;
    }
    int r = g_pre.attrInitRet;
    {
        RecGuard recGuard;
        out("pthread_attr_init(attr=" + ptrTag(attr) + ")=" +
            num(r));
        if (attr) std::memset(attr, 0x5A, 56);
    }
    tryMutate({970});
    return r;
}
int rec_attr_setstacksize(void* attr, size_t n) {
    if (!recActive()) {
        if (void* real = realFn(g_realAttrSetstacksize))
            return reinterpret_cast<int (*)(void*, size_t)>(real)(
                attr, n);
        return 0;
    }
    int r = g_pre.attrSetRet;
    {
        RecGuard recGuard;
        out("pthread_attr_setstacksize(attr=" + ptrTag(attr) +
            ",n=" + num((long long)n) + ")=" + num(r));
    }
    tryMutate({971});
    return r;
}
int rec_attr_destroy(void* attr) {
    if (!recActive()) {
        if (void* real = realFn(g_realAttrDestroy))
            return reinterpret_cast<int (*)(void*)>(real)(attr);
        return 0;
    }
    {
        RecGuard recGuard;
        out("pthread_attr_destroy(attr=" + ptrTag(attr) +
            ",attrHash=" + hashNorm(attr, 56) + ")=0");
    }
    tryMutate({972});
    return 0;
}
int rec_mutex_unlock(void* m) {
    if (!recActive()) {
        if (void* real = realFn(g_realMutexUnlock))
            return reinterpret_cast<int (*)(void*)>(real)(m);
        return 0;
    }
    int r = g_pre.mutexUnlockRet;
    {
        RecGuard recGuard;
        out("pthread_mutex_unlock(" + ptrTag(m) + ")=" + num(r));
    }
    tryMutate({980, 981});
    return r;
}
void rec_assert2(const char* file, int line, const char* func,
                 const char* expr) {
    (void)file;
    (void)line;
    (void)func;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("__assert2(expr=") + strTag(expr) + ")");
        g_inRecorder = false;
    }
    tryMutate({982});
}
void* rec_getspecific(unsigned key) {
    if (!recActive()) {
        if (void* real = realFn(g_realGetspecific))
            return reinterpret_cast<void* (*)(unsigned)>(real)(
                key);
        return nullptr;
    }
    void* r = g_pre.getspecificRet;
    {
        RecGuard recGuard;
        out("pthread_getspecific(key=" + num(key) + ")=" +
            ptrTag(r));
    }
    tryMutate({983, 984});
    return r;
}
int rec_snprintf(char* dst, size_t n, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (!recActive()) {
        // Teruskan ke vsnprintf asli (variadic tidak bisa
        // diteruskan apa adanya).
        int r;
        if (void* real = realFn(g_realVsnprintf))
            r = reinterpret_cast<int (*)(char*, size_t,
                                         const char*, va_list)>(
                real)(dst, n, fmt, ap);
        else
            r = std::vsnprintf(dst, n, fmt, ap);
        va_end(ap);
        return r;
    }
    int r;
    {
        // Guard sebelum format: std::vsnprintf adapter bisa
        // masuk rec_vsnprintf lewat GOT yang sama; di dalam
        // guard ia passthrough, bukan log/preset ganda.
        RecGuard recGuard;
        int real = std::vsnprintf(dst, n, fmt, ap);
        r = g_pre.snprintfRet == -999 ? real : g_pre.snprintfRet;
        out("snprintf(dst=" + ptrTag(dst) +
            ",n=" + num((long long)n) + ",fmt=" + strTag(fmt) +
            ",isi=" + strTag(dst) + ")=" + num(r));
    }
    va_end(ap);
    tryMutate({990, 991});
    return r;
}
int rec_vsnprintf(char* dst, size_t n, const char* fmt,
                  va_list ap) {
    if (!recActive()) {
        if (void* real = realFn(g_realVsnprintf))
            return reinterpret_cast<int (*)(char*, size_t,
                                            const char*,
                                            va_list)>(real)(
                dst, n, fmt, ap);
        return std::vsnprintf(dst, n, fmt, ap);
    }
    int r;
    {
        RecGuard recGuard;
        int real = std::vsnprintf(dst, n, fmt, ap);
        r = g_pre.vsnprintfRet == -999 ? real : g_pre.vsnprintfRet;
        out("vsnprintf(dst=" + ptrTag(dst) +
            ",n=" + num((long long)n) + ",fmt=" + strTag(fmt) +
            ",isi=" + strTag(dst) + ")=" + num(r));
    }
    tryMutate({992});
    return r;
}
int rec_fputs(const char* s, void* f) {
    if (recActive()) {
        g_inRecorder = true;
        out("fputs(" + strTag(s) + "," + ptrTag(f) + ")");
        g_inRecorder = false;
    }
    tryMutate({993, 994});
    return 1;
}
int rec_fflush(void* f) {
    if (recActive()) {
        g_inRecorder = true;
        out("fflush(" + ptrTag(f) + ")");
        g_inRecorder = false;
    }
    tryMutate({995});
    return 0;
}
int rec_android_log(int prio, const char* tag, const char* fmt,
                    ...) {
    // Guard sebelum args string dibangun (batch36).
    RecGuard recGuard;
    ++g_cnt.log;
    va_list ap;
    va_start(ap, fmt);
    std::string args;
    // Format yang dipakai klaim file ini saja.
    if (std::strcmp(fmt, "%s") == 0) {
        args = " arg=" + strTag(va_arg(ap, const char*));
    } else if (std::strstr(fmt, "[%d]: %s")) {
        int i = va_arg(ap, int);
        args = " arg=" + num(i) + "," +
               strTag(va_arg(ap, const char*));
    } else if (std::strstr(fmt, "event %s")) {
        args = " arg=" + strTag(va_arg(ap, const char*));
    }
    va_end(ap);
    if (recActive()) {
        g_inRecorder = true;
        out("__android_log_print(prio=" + num(prio) +
            ",tag=" + strTag(tag) + ",fmt=" + strTag(fmt) + args +
            ")");
        g_inRecorder = false;
    }
    g_inRecorder = recGuard.saved;
    tryMutate({996, 997});
    return 0;
}
void* g_getJavaVmRet[2] = {nullptr, nullptr};
void* rec_getJavaVM() {
    void* r = g_getJavaVmRet[g_side];
    if (recActive()) {
        g_inRecorder = true;
        out("GetJavaVM()=" + ptrTag(r));
        g_inRecorder = false;
    }
    tryMutate({998, 999});
    return r;
}

// ---------------------------------------------------------- callback jpeg
enum CbId {
    kCbError = 0, kCbEmit, kCbResetErr, kCbFill, kCbSkip,
    kCbAllocSmall, kCbAccessVirt, kCbResetMarker,
    kCbFinishInput, kCbQuantize, kCbUpsample, kCbColorConvert,
    kCbMethod0, kCbMethod1, kCbMethod2, kCbMethod3,
    kCbDecodeMcu, kCbDecompressData, kCbCompressData,
    kCbPrep, kCbPost, kCbIdct0, kCbIdct1, kCbIdct2, kCbIdct3,
    kCbStartIdct, kCbStartCoefOut, kCbStartCconvert,
    kCbStartUpsample, kCbStartCquant, kCbStartPost,
    kCbStartMain, kCbDoFloatDct, kCbDestroy, kCbSetJavaVM,
    kCbDownsample, kCbCconvertComp, kCbUserFunc
};
const char* kCbNames[] = {
    "error_exit", "emit_message", "reset_error_mgr",
    "fill_input_buffer", "skip_input_data", "alloc_small",
    "access_virt_sarray", "reset_marker_reader",
    "finish_input_pass", "color_quantize", "upsample",
    "color_convert", "method0", "method1", "method2",
    "method3", "decode_mcu", "decompress_data",
    "compress_data", "pre_process_data", "post_process_data",
    "idct0", "idct1", "idct2", "idct3", "idct.start_pass",
    "coef.start_output_pass", "cconvert.start_pass",
    "upsample.start_pass", "cquantize.start_pass",
    "post.start_pass", "main.start_pass", "do_float_dct",
    "Destroy", "setJavaVM", "downsample", "cconvert_comp",
    "user_func"};
std::string errSnap(void* cinfo) {
    void* err = at<void*>(cinfo, 0);
    if (!err) return "err=NULL";
    return "msg=" + num(at<int>(err, 40)) + ",parm=" +
           num(at<int>(err, 44)) + "," + num(at<int>(err, 48)) +
           "," + num(at<int>(err, 52)) + "," +
           num(at<int>(err, 56)) + "," + num(at<int>(err, 60));
}
void rec_error_exit(void* cinfo) {
    ++g_cnt.error;
    if (recActive()) {
        g_inRecorder = true;
        out("cb error_exit(cinfo=" + ptrTag(cinfo) + "," +
            errSnap(cinfo) + ")");
        g_inRecorder = false;
    }
    tryMutate({100, 101, 102, 103});
}
void rec_emit_message(void* cinfo, int level) {
    ++g_cnt.emit;
    if (recActive()) {
        g_inRecorder = true;
        out("cb emit_message(level=" + num(level) + "," +
            errSnap(cinfo) + ")");
        g_inRecorder = false;
    }
    tryMutate({110, 111});
}
template <int ID> void recCbVoid(void* cinfo) {
    int idx = g_cnt.cb++;
    (void)idx;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ")");
        g_inRecorder = false;
    }
    tryMutate({120 + ID, 200 + ID});
}
template <int ID> void recCbVoidMode(void* cinfo, int mode) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",mode=" + num(mode) +
            ")");
        g_inRecorder = false;
    }
    tryMutate({120 + ID, 200 + ID});
}
template <int ID> int recCbInt(void* cinfo) {
    int idx = g_cnt.cb++;
    int r = g_pre.cbRet[idx < 16 ? idx : 15];
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ")=" + num(r));
        g_inRecorder = false;
    }
    tryMutate({120 + ID, 200 + ID});
    return r;
}
int rec_fill(void* cinfo) {
    int idx = g_cnt.fill++;
    int r = g_pre.fillRet[idx < 8 ? idx : 7];
    void* src = at<void*>(cinfo, 40);
    if (recActive()) {
        g_inRecorder = true;
        out("cb fill_input_buffer(srcNext=" +
            ptrTag(at<void*>(src, 0)) + ",bytes=" +
            num((long long)at<size_t>(src, 8)) + ")=" + num(r));
        g_inRecorder = false;
    }
    tryMutate({300, 301});
    return r;
}
void rec_skip(void* cinfo, long n) {
    (void)cinfo;
    if (recActive()) {
        g_inRecorder = true;
        out("cb skip_input_data(n=" + num(n) + ")");
        g_inRecorder = false;
    }
    tryMutate({310, 311});
}
void* rec_alloc_small(void* cinfo, int pool, size_t n) {
    int idx = g_cnt.alloc++;
    void* r = (idx == g_pre.allocNullAt) ? nullptr : heapAlloc(n);
    if (recActive()) {
        g_inRecorder = true;
        out("cb alloc_small(cinfo=" + ptrTag(cinfo) +
            ",pool=" + num(pool) + ",n=" + num((long long)n) +
            ")=" + ptrTag(r));
        g_inRecorder = false;
    }
    tryMutate({320, 321});
    return r;
}
void* rec_access_virt(void* cinfo, void* ctl, unsigned start,
                      unsigned rows, int writable) {
    int idx = g_cnt.alloc++;
    void* r = (idx == g_pre.allocNullAt) ? nullptr
                                         : heapAlloc(0x400);
    if (recActive()) {
        g_inRecorder = true;
        out("cb access_virt_sarray(cinfo=" + ptrTag(cinfo) +
            ",ctl=" + ptrTag(ctl) + ",start=" + num(start) +
            ",rows=" + num(rows) +
            ",writable=" + num(writable) + ")=" + ptrTag(r));
        g_inRecorder = false;
    }
    tryMutate({330, 331});
    return r;
}
// color_quantize(cinfo, input, output, num_rows)
void rec_quantize(void* cinfo, void* in, void* outp,
                  unsigned rows) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out("cb color_quantize(cinfo=" + ptrTag(cinfo) +
            ",in=" + ptrTag(in) + ",out=" + ptrTag(outp) +
            ",rows=" + num(rows) + ")");
        g_inRecorder = false;
    }
    tryMutate({340, 341});
}
// upsample/post/prep(cinfo, in, in_ctr, in_avail,
// out, out_ctr, out_avail): preset menggerakkan ctr.
template <int ID>
void recCbRows(void* cinfo, void* in, unsigned* inCtr,
               unsigned inAvail, void* outp, unsigned* outCtr,
               unsigned outAvail) {
    int idx = g_cnt.cb++;
    unsigned inBefore = inCtr ? *inCtr : 0;
    unsigned outBefore = outCtr ? *outCtr : 0;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",in=" + ptrTag(in) +
            ",inCtr=" + num(inBefore) +
            ",inAvail=" + num(inAvail) + ",out=" + ptrTag(outp) +
            ",outCtr=" + num(outBefore) +
            ",outAvail=" + num(outAvail) + ")");
        g_inRecorder = false;
    }
    int delta = g_pre.cbRet[idx < 16 ? idx : 15];
    if (ID == kCbUpsample && g_pre.cbOutSet >= 0 && outCtr)
        *outCtr = (unsigned)g_pre.cbOutSet;
    else if (outCtr)
        *outCtr += (unsigned)delta;
    if (g_pre.cbOutDelta && inCtr)
        *inCtr += (unsigned)g_pre.cbOutDelta;
    tryMutate({350 + ID, 400 + ID});
}
// color_convert decomp(cinfo, color_buf, row, out, rows)
// color_convert comp(cinfo, in, color_buf, row, rows)
// downsample(cinfo, color_buf, row, out, out_ctr)
// color_convert decomp(cinfo, color_buf, row, out, rows)
template <int ID>
void recCbConvert(void* cinfo, void* a, int row, void* outp,
                  int rows) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",a=" + ptrTag(a) +
            ",row=" + num(row) + ",out=" + ptrTag(outp) +
            ",rows=" + num(rows) + ")");
        g_inRecorder = false;
    }
    tryMutate({350 + ID, 400 + ID});
}
// color_convert comp(cinfo, in, color_buf, row, rows) /
// downsample(cinfo, color_buf, row, out, out_ctr):
// dibedakan ID, argumen ketiga/keempat ditag apa adanya.
template <int ID>
void recCbConvertComp(void* cinfo, void* a, void* b, int c,
                      int d) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",a=" + ptrTag(a) +
            ",b=" + ptrTag(b) + ",c=" + num(c) +
            ",d=" + num(d) + ")");
        g_inRecorder = false;
    }
    tryMutate({350 + ID, 400 + ID});
}
void recCbDownsample(void* cinfo, void* colorBuf, int row,
                     void* outp, unsigned outCtr) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out("cb downsample(cinfo=" + ptrTag(cinfo) +
            ",colorBuf=" + ptrTag(colorBuf) +
            ",row=" + num(row) + ",out=" + ptrTag(outp) +
            ",outCtr=" + num(outCtr) + ")");
        g_inRecorder = false;
    }
    tryMutate({350 + kCbDownsample, 400 + kCbDownsample});
}
template <int ID>
void recCbMethod(void* cinfo, void* comp, void* input,
                 void** output) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",comp=" + ptrTag(comp) +
            ",input=" + ptrTag(input) +
            ",outSlot=" + ptrTag(output) +
            ",outBefore=" + ptrTag(output ? *output : nullptr) +
            ")");
        g_inRecorder = false;
    }
    tryMutate({350 + ID, 400 + ID});
}
// decode_mcu(cinfo, MCU_buffer) / decompress_data /
// compress_data(cinfo, buffer)
template <int ID> int recCbData(void* cinfo, void* buf) {
    int idx = g_cnt.cb++;
    int r = g_pre.cbRet[idx < 16 ? idx : 15];
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",buf=" + ptrTag(buf) +
            ")=" + num(r));
        g_inRecorder = false;
    }
    tryMutate({350 + ID, 400 + ID});
    return r;
}
template <int ID>
void recCbIdct(void* cinfo, void* comp, int16_t* coef,
               void* outp, unsigned col) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out(std::string("cb ") + kCbNames[ID] +
            "(cinfo=" + ptrTag(cinfo) + ",comp=" + ptrTag(comp) +
            ",coef=" + ptrTag(coef) +
            ",coefHash=" +
            hashBytes(reinterpret_cast<unsigned char*>(coef), 128) +
            ",out=" + ptrTag(outp) + ",col=" + num(col) + ")");
        g_inRecorder = false;
    }
    tryMutate({350 + ID, 400 + ID});
}
void rec_do_float_dct(float* ws) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out("cb do_float_dct(ws=" + floatDump(ws, 64) + ")");
        g_inRecorder = false;
    }
    // Transformasi deterministik perekam (seberang
    // sink jpeg_fdct_float tidak diklaim).
    for (int i = 0; i < 64; ++i)
        ws[i] = ws[i] * (1.0f + (i % 7) * 0.25f) +
                (float)((i % 5) - 2);
    tryMutate({500, 501});
}
void rec_destroy(void* state) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out("cb Destroy(state=" + ptrTag(state) +
            ",hash=" + hashNorm(state, 0x100) + ")");
        g_inRecorder = false;
    }
    tryMutate({510, 511});
}
void rec_setJavaVM(void* vm) {
    ++g_cnt.cb;
    if (recActive()) {
        g_inRecorder = true;
        out("cb setJavaVM(vm=" + ptrTag(vm) + ")");
        g_inRecorder = false;
    }
    tryMutate({520, 521});
}
int rec_user_func(void* arg) {
    if (recActive()) {
        g_inRecorder = true;
        out("cb user_func(arg=" + ptrTag(arg) + ")");
        g_inRecorder = false;
    }
    return 7;
}

// ---------------------------------------------------------- fabrikasi jpeg
// Offset ABI dari header rev VALIDATE_OFFSET +
// disasm orig (lihat header file).
struct JpegFab {
    Fab fab;
    unsigned char *cinfo, *err, *mem, *progress, *src;
    unsigned char *comp;   // 4 x 96
    unsigned char *master, *mainc, *coef, *post, *inputctl;
    unsigned char *marker, *entropy, *idct, *upsample;
    unsigned char *cconvert, *cquantize;
    unsigned char *qtbl[4];
    unsigned char *stream;
    // baris sampel: rows[ci] = JSAMPARRAY 24 baris
    unsigned char* rowPtrs[4];
    unsigned char* rowData[4];
    unsigned char* outPtrs;
    unsigned char* outData;
    explicit JpegFab(int side) : fab{side, 0} {
        cinfo = fab.bytes(600);
        err = fab.bytes(168);
        mem = fab.bytes(104);
        progress = fab.bytes(32);
        src = fab.bytes(56);
        comp = fab.bytes(4 * 96);
        master = fab.bytes(48);
        mainc = fab.bytes(88);
        coef = fab.bytes(136);
        post = fab.bytes(48);
        inputctl = fab.bytes(48);
        marker = fab.bytes(264);
        entropy = fab.bytes(64);
        idct = fab.bytes(56);
        upsample = fab.bytes(120);
        cconvert = fab.bytes(64);
        cquantize = fab.bytes(64);
        for (int i = 0; i < 4; ++i) qtbl[i] = fab.bytes(132);
        stream = fab.bytes(512);
        for (int ci = 0; ci < 4; ++ci) {
            rowPtrs[ci] = fab.bytes(32 * 8);
            rowData[ci] = fab.bytes(32 * 64);
            for (int r = 0; r < 32; ++r)
                at<void*>(rowPtrs[ci], r * 8) =
                    rowData[ci] + r * 64;
        }
        // Struct asli ter-nol dari jpeg_Create*; blok
        // fabrikasi di-nol-kan agar field tak ter-seed
        // bukan pola arena (pointer sampah -> crash
        // leaf/main/comp, batch36). rowData/outData tetap
        // pola untuk hash baris.
        {
            unsigned char* blocks[] = {
                cinfo, err, mem, progress, src, comp, master,
                mainc, coef, post, inputctl, marker, entropy,
                idct, upsample, cconvert, cquantize};
            size_t sizes[] = {600, 168, 104, 32, 56, 4 * 96, 48,
                              88, 136, 48, 48, 264, 64, 56, 120,
                              64, 64};
            for (size_t i = 0; i < sizeof(blocks) / sizeof(*blocks);
                 ++i)
                std::memset(blocks[i], 0, sizes[i]);
            for (int i = 0; i < 4; ++i)
                std::memset(qtbl[i], 0, 132);
            std::memset(stream, 0, 512);
        }
        outPtrs = fab.bytes(32 * 8);
        outData = fab.bytes(32 * 64);
        for (int r = 0; r < 32; ++r)
            at<void*>(outPtrs, r * 8) = outData + r * 64;
    }
    void seedCommon() {
        at<void*>(cinfo, 0) = err;
        at<void*>(cinfo, 8) = mem;
        at<void*>(cinfo, 16) = progress;
        at<void*>(err, 0) =
            reinterpret_cast<void*>(&rec_error_exit);
        at<void*>(err, 8) =
            reinterpret_cast<void*>(&rec_emit_message);
        at<void*>(err, 32) =
            reinterpret_cast<void*>(&recCbVoid<kCbResetErr>);
        at<void*>(mem, 0) =
            reinterpret_cast<void*>(&rec_alloc_small);
        at<void*>(mem, 56) =
            reinterpret_cast<void*>(&rec_access_virt);
        at<int>(err, 40) = -7;
        for (int i = 0; i < 5; ++i) at<int>(err, 44 + i * 4) = -100 - i;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 64; ++j)
                at<uint16_t>(qtbl[i], j * 2) =
                    (uint16_t)(1 + ((j * 7 + i * 13) % 29));
    }
    void seedDecomp() {
        seedCommon();
        at<void*>(cinfo, 40) = src;
        at<void*>(src, 24) =
            reinterpret_cast<void*>(&rec_fill);
        at<void*>(src, 32) =
            reinterpret_cast<void*>(&rec_skip);
        at<void*>(src, 0) = stream;
        at<size_t>(src, 8) = 0;
        at<unsigned>(cinfo, 48) = 64;  // image_width
        at<unsigned>(cinfo, 52) = 48;  // image_height
        at<int>(cinfo, 56) = 3;        // num_components
        at<int>(cinfo, 92) = 2;        // dct_method float
        at<unsigned>(cinfo, 116) = 64;
        at<unsigned>(cinfo, 120) = 48;
        at<void*>(cinfo, 288) = comp;
        at<int>(cinfo, 376) = 2; // max_h
        at<int>(cinfo, 380) = 2; // max_v
        at<int>(cinfo, 384) = 8; // min_DCT_scaled_size
        at<unsigned>(cinfo, 388) = 2; // total_iMCU_rows
        at<int>(cinfo, 400) = 3;      // comps_in_scan
        for (int i = 0; i < 4; ++i)
            at<void*>(cinfo, 408 + i * 8) = comp + i * 96;
        at<unsigned>(cinfo, 440) = 2; // MCUs_per_row
        at<int>(cinfo, 448) = 6;      // blocks_in_MCU
        at<void*>(cinfo, 512) = master;
        at<void*>(cinfo, 520) = mainc;
        at<void*>(cinfo, 528) = coef;
        at<void*>(cinfo, 536) = post;
        at<void*>(cinfo, 544) = inputctl;
        at<void*>(cinfo, 552) = marker;
        at<void*>(cinfo, 560) = entropy;
        at<void*>(cinfo, 568) = idct;
        at<void*>(cinfo, 576) = upsample;
        at<void*>(cinfo, 584) = cconvert;
        at<void*>(cinfo, 592) = cquantize;
        for (int i = 0; i < 4; ++i) {
            unsigned char* cp = comp + i * 96;
            at<int>(cp, 0) = i + 1;
            at<int>(cp, 4) = i;
            at<int>(cp, 8) = i == 0 ? 2 : 1;
            at<int>(cp, 12) = i == 0 ? 2 : 1;
            at<int>(cp, 16) = i % 2;
            at<unsigned>(cp, 28) = 4;
            at<unsigned>(cp, 32) = 3;
            at<int>(cp, 36) = 8;
            at<unsigned char>(cp, 48) = 1;
            at<int>(cp, 52) = i == 0 ? 2 : 1;
            at<int>(cp, 56) = i == 0 ? 2 : 1;
            at<int>(cp, 60) = i == 0 ? 4 : 1;
            at<int>(cp, 64) = i == 0 ? 16 : 8;
            at<int>(cp, 68) = 1;
            at<int>(cp, 72) = 1;
            at<void*>(cp, 80) = qtbl[i % 2];
            at<void*>(cp, 88) = fab.bytes(256);
            at<void*>(cinfo, 184 + i * 8) = qtbl[i];
        }
        // controller callback perekam
        at<void*>(master, 24) = (void*)(uintptr_t)2; // pass_number di +24 (int)
        at<int>(master, 24) = 2;
        at<void*>(coef, 24) =
            reinterpret_cast<void*>(&recCbData<kCbDecompressData>);
        at<void*>(post, 8) =
            reinterpret_cast<void*>(&recCbRows<kCbPost>);
        at<unsigned>(post, 32) = 2; // strip_height
        at<void*>(inputctl, 0) =
            reinterpret_cast<void*>(&recCbInt<kCbFinishInput>);
        at<void*>(marker, 0) =
            reinterpret_cast<void*>(&recCbVoid<kCbResetMarker>);
        at<void*>(entropy, 8) =
            reinterpret_cast<void*>(&recCbData<kCbDecodeMcu>);
        at<void*>(idct, 0) =
            reinterpret_cast<void*>(&recCbVoid<kCbStartIdct>);
        at<void*>(idct, 8) =
            reinterpret_cast<void*>(&recCbIdct<kCbIdct0>);
        at<void*>(idct, 16) =
            reinterpret_cast<void*>(&recCbIdct<kCbIdct1>);
        at<void*>(idct, 24) =
            reinterpret_cast<void*>(&recCbIdct<kCbIdct2>);
        at<void*>(idct, 32) =
            reinterpret_cast<void*>(&recCbIdct<kCbIdct3>);
        for (int i = 0; i < 4; ++i) at<int>(idct, 40 + i * 4) = -1;
        at<void*>(upsample, 8) =
            reinterpret_cast<void*>(&recCbRows<kCbUpsample>);
        at<void*>(cconvert, 8) =
            reinterpret_cast<void*>(&recCbConvert<kCbColorConvert>);
        at<void*>(cquantize, 8) =
            reinterpret_cast<void*>(&rec_quantize);
        // main buffer/xbuffer
        for (int ci = 0; ci < 4; ++ci)
            at<void*>(mainc, 16 + ci * 8) = rowPtrs[ci];
        // coef MCU_buffer
        unsigned char* mcu = fab.bytes(10 * 128);
        for (int i = 0; i < 10; ++i)
            at<void*>(coef, 56 + i * 8) = mcu + i * 128;
    }
    void seedComp() {
        seedCommon();
        at<unsigned>(cinfo, 48) = 64;
        at<unsigned>(cinfo, 52) = 48;
        at<int>(cinfo, 76) = 3; // num_components
        at<void*>(cinfo, 88) = comp;
        for (int i = 0; i < 4; ++i)
            at<void*>(cinfo, 96 + i * 8) = qtbl[i];
        at<int>(cinfo, 264) = 2; // dct_method
        at<int>(cinfo, 296) = 2; // max_h
        at<int>(cinfo, 300) = 2; // max_v
        at<unsigned>(cinfo, 304) = 2; // total_iMCU_rows
        // main/prep/coef/marker/cconvert/downsample/fdct
        // memakai blok controller yang sama bentuknya
        at<void*>(cinfo, 424) = mainc;
        at<void*>(cinfo, 432) = post;    // prep (56B di blok post 48+pad arena)
        at<void*>(cinfo, 440) = coef;
        at<void*>(cinfo, 456) = cconvert;
        at<void*>(cinfo, 464) = upsample; // downsample
        at<void*>(cinfo, 472) = idct;     // fdct mgr 96B (blok idct+pad)
        for (int i = 0; i < 4; ++i) {
            unsigned char* cp = comp + i * 96;
            at<int>(cp, 0) = i + 1;
            at<int>(cp, 4) = i;
            at<int>(cp, 8) = i == 0 ? 2 : 1;
            at<int>(cp, 12) = i == 0 ? 2 : 1;
            at<int>(cp, 16) = i % 2;
            at<unsigned>(cp, 28) = 4;
            at<unsigned>(cp, 32) = 3;
            at<int>(cp, 36) = 8;
        }
        for (int ci = 0; ci < 4; ++ci) {
            at<void*>(mainc, 32 + ci * 8) = rowPtrs[ci];
            at<void*>(post, 16 + ci * 8) = rowPtrs[ci];
        }
        at<void*>(post, 8) =
            reinterpret_cast<void*>(&recCbRows<kCbPrep>);
        at<void*>(coef, 8) =
            reinterpret_cast<void*>(&recCbData<kCbCompressData>);
        at<void*>(cconvert, 8) =
            reinterpret_cast<void*>(&recCbConvertComp<kCbCconvertComp>);
        at<void*>(upsample, 8) =
            reinterpret_cast<void*>(&recCbDownsample);
        at<void*>(idct, 56) =
            reinterpret_cast<void*>(&rec_do_float_dct);
        for (int i = 0; i < 4; ++i)
            at<void*>(idct, 64 + i * 8) = nullptr;
    }
    std::string snapDecomp() {
        return "cinfoHash=" + hashNorm(cinfo, 600) +
               ",masterHash=" + hashNorm(master, 48) +
               ",mainHash=" + hashNorm(mainc, 88) +
               ",coefHash=" + hashNorm(coef, 136) +
               ",postHash=" + hashNorm(post, 48) +
               ",inputctlHash=" + hashNorm(inputctl, 48) +
               ",markerHash=" + hashNorm(marker, 264) +
               ",idctHash=" + hashNorm(idct, 56) +
               ",upsampleHash=" + hashNorm(upsample, 120) +
               ",errHash=" + hashNorm(err, 168) +
               ",progress=" + num(at<int>(progress, 24)) + "/" +
               num(at<int>(progress, 28));
    }
};
using FnCinfo = void (*)(void*);
using FnCinfoInt = int (*)(void*);
using FnCinfoMode = void (*)(void*, int);

} // namespace batchlib

DT_TEST(batch, batch_jpeg_decomp_leaf,
        "_ZL17start_output_passP22jpeg_decompress_struct",
        "_ZL18dummy_consume_dataP22jpeg_decompress_struct",
        "_ZL17finish_input_passP22jpeg_decompress_struct",
        "_ZL19reset_marker_readerP22jpeg_decompress_struct",
        "_ZL18finish_output_passP22jpeg_decompress_struct",
        "_ZL22reset_input_controllerP22jpeg_decompress_struct",
        "_ZL16start_pass_dpostP22jpeg_decompress_struct10J_BUF_MODE",
        "_ZL18post_process_1passP22jpeg_decompress_structPPPhPjjS2_S4_j") {
    using namespace batchlib;
    g_named.clear();
    void *oStartOut, *rStartOut, *oDummy, *rDummy, *oFinIn,
        *rFinIn, *oResetMarker, *rResetMarker, *oFinOut,
        *rFinOut, *oResetInput, *rResetInput, *oDpost, *rDpost,
        *o1pass, *r1pass, *oConsume, *rConsume;
    bool ok = true;
    ok &= claimFn(c, "_ZL17start_output_passP22jpeg_decompress_struct",
                  0x56BFF0, oStartOut, rStartOut);
    ok &= claimFn(c, "_ZL18dummy_consume_dataP22jpeg_decompress_struct",
                  0x56BFF8, oDummy, rDummy);
    ok &= claimFn(c, "_ZL17finish_input_passP22jpeg_decompress_struct",
                  0x56DEFC, oFinIn, rFinIn);
    ok &= claimFn(c, "_ZL19reset_marker_readerP22jpeg_decompress_struct",
                  0x56EBCC, oResetMarker, rResetMarker);
    ok &= claimFn(c, "_ZL18finish_output_passP22jpeg_decompress_struct",
                  0x570A7C, oFinOut, rFinOut);
    ok &= claimFn(c, "_ZL22reset_input_controllerP22jpeg_decompress_struct",
                  0x56DC24, oResetInput, rResetInput);
    ok &= claimFn(c, "_ZL16start_pass_dpostP22jpeg_decompress_struct10J_BUF_MODE",
                  0x570B70, oDpost, rDpost);
    ok &= claimFn(c, "_ZL18post_process_1passP22jpeg_decompress_structPPPhPjjS2_S4_j",
                  0x570BFC, o1pass, r1pass);
    // identitas consume_markers (tidak diklaim)
    oConsume = c.origFn("_ZL15consume_markersP22jpeg_decompress_struct");
    rConsume = c.revFn("_ZL15consume_markersP22jpeg_decompress_struct");
    c.check(oConsume && rConsume, "identitas consume_markers");
    if (!ok || !oConsume || !rConsume) return;
    registerNamed(oConsume, rConsume, "consume_markers");
    void* fnStartOut[2] = {oStartOut, rStartOut};
    void* fnDummy[2] = {oDummy, rDummy};
    void* fnFinIn[2] = {oFinIn, rFinIn};
    void* fnResetMarker[2] = {oResetMarker, rResetMarker};
    void* fnFinOut[2] = {oFinOut, rFinOut};
    void* fnResetInput[2] = {oResetInput, rResetInput};
    void* fnDpost[2] = {oDpost, rDpost};
    void* fn1pass[2] = {o1pass, r1pass};

    script(c, {"call start_output_pass outRow=0"},
           {"cb "}, "start_output_pass", [&](int side) {
               JpegFab f(side);
               f.seedDecomp();
               at<unsigned>(f.cinfo, 168) = 7;
               callClaimVoid([&] {
                   reinterpret_cast<FnCinfo>(fnStartOut[side])(
                       f.cinfo);
               });
               out("call start_output_pass outRow=" +
                   num(at<unsigned>(f.cinfo, 168)) + " " +
                   f.snapDecomp());
               at<unsigned>(f.cinfo, 168) = 3;
               callClaimVoid([&] {
                   reinterpret_cast<FnCinfo>(fnStartOut[side])(
                       f.cinfo);
               });
               out("call2 start_output_pass outRow=" +
                   num(at<unsigned>(f.cinfo, 168)));
           });
    script(c, {"call dummy_consume_data ret=0"}, {"cb "},
           "dummy_consume_data", [&](int side) {
               JpegFab f(side);
               f.seedDecomp();
               int r = callClaim([&] {
                   return reinterpret_cast<FnCinfoInt>(
                       fnDummy[side])(f.cinfo);
               });
               out("call dummy_consume_data ret=" + num(r) + " " +
                   f.snapDecomp());
           });
    script(c, {"call finish_input_pass consume=fn:consume_markers"},
           {"cb "}, "finish_input_pass", [&](int side) {
               JpegFab f(side);
               f.seedDecomp();
               callClaimVoid([&] {
                   reinterpret_cast<FnCinfo>(fnFinIn[side])(
                       f.cinfo);
               });
               out("call finish_input_pass consume=" +
                   ptrTag(at<void*>(f.inputctl, 0)) + " " +
                   f.snapDecomp());
           });
    script(c, {"call reset_marker_reader comp=NULL scan=0 unread=0"},
           {"cb "}, "reset_marker_reader", [&](int side) {
               JpegFab f(side);
               f.seedDecomp();
               at<int>(f.cinfo, 156) = 5;
               at<int>(f.cinfo, 508) = 0xC0;
               at<unsigned char>(f.marker, 24) = 1;
               at<unsigned char>(f.marker, 25) = 1;
               at<unsigned>(f.marker, 32) = 9;
               at<void*>(f.marker, 248) = f.stream;
               callClaimVoid([&] {
                   reinterpret_cast<FnCinfo>(
                       fnResetMarker[side])(f.cinfo);
               });
               out("call reset_marker_reader comp=" +
                   ptrTag(at<void*>(f.cinfo, 288)) +
                   " scan=" + num(at<int>(f.cinfo, 156)) +
                   " unread=" + num(at<int>(f.cinfo, 508)) +
                   " saw=" +
                   num(at<unsigned char>(f.marker, 24)) + "/" +
                   num(at<unsigned char>(f.marker, 25)) +
                   " discarded=" + num(at<unsigned>(f.marker, 32)) +
                   " cur=" + ptrTag(at<void*>(f.marker, 248)) +
                   " " + f.snapDecomp());
           });
    // finish_output_pass: quantize 0/1, mutasi, reentransi
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call finish_output_pass pass=3"}
                         : std::vector<std::string>{
                               "cb color_quantize"},
               mode == 0
                   ? std::vector<std::string>{"color_quantize"}
                   : std::vector<std::string>{},
               "finish_output_pass", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<unsigned char>(f.cinfo, 98) = mode != 0;
                   if (mode == 2) {
                       g_pre.mutateMode = 340;
                       g_mutateHook = [&](int) {
                           at<int>(f.master, 24) = 10;
                       };
                   }
                   if (mode == 3) {
                       g_pre.mutateMode = 341;
                       g_mutateHook = [&](int) {
                           callClaimVoid([&] {
                               reinterpret_cast<FnCinfo>(
                                   fnFinOut[side])(f.cinfo);
                           });
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnFinOut[side])(
                           f.cinfo);
                   });
                   out("call finish_output_pass pass=" +
                       num(at<int>(f.master, 24)) + " " +
                       f.snapDecomp());
               });
    }
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               {"cb reset_error_mgr", "cb reset_marker_reader",
                "call reset_input_controller consume=fn:consume_markers"},
               {}, "reset_input_controller", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<unsigned char>(f.inputctl, 32) = 1;
                   at<unsigned char>(f.inputctl, 33) = 1;
                   at<unsigned char>(f.inputctl, 40) = 0;
                   at<void*>(f.cinfo, 176) = f.stream;
                   if (mode == 1) {
                       g_pre.mutateMode = 120 + kCbResetErr;
                       g_mutateHook = [&](int) {
                           at<unsigned char>(f.inputctl, 32) = 1;
                           at<void*>(f.cinfo, 176) = f.stream;
                       };
                   }
                   if (mode == 2) {
                       g_pre.mutateMode = 200 + kCbResetMarker;
                       g_mutateHook = [&](int) {
                           callClaimVoid([&] {
                               reinterpret_cast<FnCinfo>(
                                   fnResetInput[side])(f.cinfo);
                           });
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(
                           fnResetInput[side])(f.cinfo);
                   });
                   out("call reset_input_controller consume=" +
                       ptrTag(at<void*>(f.inputctl, 0)) +
                       " has=" +
                       num(at<unsigned char>(f.inputctl, 32)) +
                       " eoi=" +
                       num(at<unsigned char>(f.inputctl, 33)) +
                       " inheaders=" +
                       num(at<unsigned char>(f.inputctl, 40)) +
                       " coefBits=" +
                       ptrTag(at<void*>(f.cinfo, 176)) + " " +
                       f.snapDecomp());
               });
    }
    // start_pass_dpost
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb error_exit", "msg=4"}
               : mode == 1 ? std::vector<std::string>{
                                 "cb access_virt_sarray"}
                           : std::vector<std::string>{
                                 "call start_pass_dpost"},
               mode == 2 ? std::vector<std::string>{
                               "access_virt_sarray"}
                         : std::vector<std::string>{},
               "start_pass_dpost", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<unsigned>(f.post, 36) = 9; // next_row
                   at<void*>(f.post, 8) = f.stream;
                   if (mode == 1 || mode == 2 || mode == 4)
                       at<unsigned char>(f.cinfo, 98) = 1;
                   if (mode == 2)
                       at<void*>(f.post, 24) = f.rowPtrs[0];
                   if (mode == 4) {
                       g_pre.mutateMode = 330;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.post, 32) = 5;
                           at<unsigned>(f.post, 36) = 7;
                       };
                   }
                   int passMode = mode == 0 ? 1 : 0;
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfoMode>(fnDpost[side])(
                           f.cinfo, passMode);
                   });
                   out("call start_pass_dpost postFn=" +
                       ptrTag(at<void*>(f.post, 8)) +
                       " buffer=" + ptrTag(at<void*>(f.post, 24)) +
                       " strip=" + num(at<unsigned>(f.post, 32)) +
                       " nextRow=" + num(at<unsigned>(f.post, 36)) +
                       " " + f.snapDecomp());
               });
    }
    // post_process_1pass
    for (int mode = 0; mode < 4; ++mode) {
        script(c, {"cb upsample", "cb color_quantize",
                   "call post_process_1pass"},
               {}, "post_process_1pass", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<void*>(f.post, 24) = f.rowPtrs[0];
                   at<unsigned>(f.post, 32) = 2;
                   unsigned inCtr = 1, outCtr = 1;
                   unsigned maxRows = mode == 1 ? 2 : 6;
                   if (mode == 2) g_pre.cbOutSet = 1;
                   if (mode == 3) {
                       g_pre.mutateMode = 350 + kCbUpsample;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.post, 32) = 9;
                       };
                   }
                   using Fn = void (*)(void*, void*, unsigned*,
                                       unsigned, void*,
                                       unsigned*, unsigned);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fn1pass[side])(
                           f.cinfo, f.rowPtrs, &inCtr, 4,
                           f.outPtrs, &outCtr, maxRows);
                   });
                   out("call post_process_1pass inCtr=" +
                       num(inCtr) + " outCtr=" + num(outCtr) +
                       " " + f.snapDecomp());
               });
    }
}

DT_TEST(batch, batch_jpeg_decomp_main,
        "_ZL24process_data_simple_mainP22jpeg_decompress_structPPhPjj",
        "_ZL25process_data_context_mainP22jpeg_decompress_structPPhPjj",
        "_ZL15start_pass_mainP22jpeg_decompress_struct10J_BUF_MODE",
        "_ZL23prepare_for_output_passP22jpeg_decompress_struct",
        "_ZL12sep_upsampleP22jpeg_decompress_structPPPhPjjS2_S4_j",
        "_ZL18decompress_onepassP22jpeg_decompress_structPPPh") {
    using namespace batchlib;
    g_named.clear();
    void *oSimple, *rSimple, *oContext, *rContext, *oStartMain,
        *rStartMain, *oPrepare, *rPrepare, *oSep, *rSep,
        *oOnepass, *rOnepass;
    bool ok = true;
    ok &= claimFn(c, "_ZL24process_data_simple_mainP22jpeg_decompress_structPPhPjj",
                  0x56E7C8, oSimple, rSimple);
    ok &= claimFn(c, "_ZL25process_data_context_mainP22jpeg_decompress_structPPhPjj",
                  0x56E4A4, oContext, rContext);
    ok &= claimFn(c, "_ZL15start_pass_mainP22jpeg_decompress_struct10J_BUF_MODE",
                  0x56E0F8, oStartMain, rStartMain);
    ok &= claimFn(c, "_ZL23prepare_for_output_passP22jpeg_decompress_struct",
                  0x5708C0, oPrepare, rPrepare);
    ok &= claimFn(c, "_ZL12sep_upsampleP22jpeg_decompress_structPPPhPjjS2_S4_j",
                  0x570F14, oSep, rSep);
    ok &= claimFn(c, "_ZL18decompress_onepassP22jpeg_decompress_structPPPh",
                  0x56C000, oOnepass, rOnepass);
    if (!ok) return;
    void* fnSimple[2] = {oSimple, rSimple};
    void* fnContext[2] = {oContext, rContext};
    void* fnStartMain[2] = {oStartMain, rStartMain};
    void* fnPrepare[2] = {oPrepare, rPrepare};
    void* fnSep[2] = {oSep, rSep};
    void* fnOnepass[2] = {oOnepass, rOnepass};
    using FnMain = void (*)(void*, void*, unsigned*, unsigned);
    auto seedXbuffer = [](JpegFab& f) {
        // xbuffer[2] = array 4 JSAMPARRAY, tiap
        // JSAMPARRAY punya ruang indeks negatif.
        unsigned char* xb = f.fab.bytes(2 * 4 * 8);
        for (int w = 0; w < 2; ++w) {
            at<void*>(f.mainc, 56 + w * 8) = xb + w * 32;
            for (int ci = 0; ci < 4; ++ci) {
                unsigned char* rows = f.fab.bytes(40 * 8);
                at<void*>(xb + w * 32, ci * 8) = rows + 4 * 8;
                for (int r = -4; r < 28; ++r)
                    at<void*>(rows + 4 * 8, r * 8) =
                        f.rowData[ci] + ((r + 32) % 32) * 64;
            }
        }
    };

    // process_data_simple_main
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb decompress_data",
                               "call process_data_simple_main"}
                         : std::vector<std::string>{
                               "cb post_process_data"},
               mode == 0 ? std::vector<std::string>{
                               "post_process_data"}
                         : std::vector<std::string>{},
               "process_data_simple_main",
               [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<int>(f.cinfo, 384) = 2; // min_DCT
                   unsigned outCtr = 0;
                   if (mode == 0) g_pre.cbRet[0] = 0;
                   if (mode >= 1) {
                       g_pre.cbRet[0] = 3;
                       g_pre.cbRet[1] = 2; // post delta out
                       g_pre.cbRet[2] = 3;
                       g_pre.cbRet[3] = 2;
                   }
                   if (mode == 2)
                       at<unsigned char>(f.mainc, 48) = 1;
                   if (mode == 3) {
                       // post menggerakkan rowgroup lewat
                       // inCtr callback (cbOutDelta)
                       g_pre.cbOutDelta = 2;
                   }
                   if (mode == 4) {
                       g_pre.mutateMode = 400 + kCbPost;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.cinfo, 388) = 1;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnMain>(fnSimple[side])(
                           f.cinfo, f.outPtrs, &outCtr, 4);
                   });
                   out("call process_data_simple_main outCtr=" +
                       num(outCtr) + " bufferFull=" +
                       num(at<unsigned char>(f.mainc, 48)) +
                       " rowgroup=" +
                       num(at<unsigned>(f.mainc, 52)) +
                       " iMCU=" + num(at<unsigned>(f.mainc, 84)) +
                       " " + f.snapDecomp());
               });
    }
    // process_data_context_main
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb decompress_data",
                               "call process_data_context_main"}
                         : std::vector<std::string>{
                               "cb post_process_data"},
               {}, "process_data_context_main",
               [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   seedXbuffer(f);
                   at<int>(f.cinfo, 384) = 2;
                   at<int>(f.cinfo, 56) = 2;
                   unsigned outCtr = 0;
                   if (mode == 0) g_pre.cbRet[0] = 0;
                   if (mode >= 1) {
                       g_pre.cbRet[0] = 3;
                       g_pre.cbRet[1] = 2;
                       g_pre.cbRet[2] = 3;
                       g_pre.cbRet[3] = 2;
                       g_pre.cbOutDelta = 2;
                   }
                   if (mode == 2) at<int>(f.mainc, 76) = 1;
                   if (mode == 3) {
                       g_pre.mutateMode = 350 + kCbDecompressData;
                       g_mutateHook = [&](int) {
                           at<int>(f.mainc, 72) = 1;
                           at<int>(f.mainc, 76) = 0;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnMain>(fnContext[side])(
                           f.cinfo, f.outPtrs, &outCtr, 4);
                   });
                   out("call process_data_context_main outCtr=" +
                       num(outCtr) +
                       " whichptr=" + num(at<int>(f.mainc, 72)) +
                       " contextState=" +
                       num(at<int>(f.mainc, 76)) +
                       " iMCU=" + num(at<unsigned>(f.mainc, 84)) +
                       " rowsHash=" +
                       hashBytes(f.rowData[0], 32 * 64) + "," +
                       hashBytes(f.rowData[1], 32 * 64) + " " +
                       f.snapDecomp());
               });
    }
    // start_pass_main decomp
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb error_exit", "msg=4"}
                         : std::vector<std::string>{
                               "call start_pass_main_decomp"},
               {}, "start_pass_main_decomp",
               [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   seedXbuffer(f);
                   at<int>(f.cinfo, 56) = 2;
                   at<int>(f.cinfo, 384) = 2;
                   at<unsigned char>(f.upsample, 16) =
                       mode >= 2 ? 1 : 0; // need_context_rows
                   at<unsigned char>(f.mainc, 48) = 1;
                   at<unsigned>(f.mainc, 52) = 5;
                   at<unsigned>(f.mainc, 84) = 6;
                   at<int>(f.mainc, 72) = 1;
                   at<int>(f.mainc, 76) = 2;
                   if (mode == 3) {
                       g_pre.mutateMode = 100;
                       g_mutateHook = [&](int) {
                           at<unsigned char>(f.upsample, 16) = 0;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfoMode>(
                           fnStartMain[side])(
                           f.cinfo, mode == 0 || mode == 3 ? 1 : 0);
                   });
                   std::string xb;
                   for (int w = 0; w < 2; ++w) {
                       void* xbw = at<void*>(f.mainc, 56 + w * 8);
                       for (int ci = 0; ci < 2; ++ci) {
                           void* rows =
                               at<void*>(xbw, ci * 8);
                           for (int r = -2; r < 8; ++r)
                               xb += ptrTag(at<void*>(
                                         rows, r * 8)) +
                                     ",";
                       }
                   }
                   out("call start_pass_main_decomp process=" +
                       ptrTag(at<void*>(f.mainc, 8)) +
                       " whichptr=" + num(at<int>(f.mainc, 72)) +
                       " contextState=" +
                       num(at<int>(f.mainc, 76)) +
                       " xbuffer=" + xb + " " + f.snapDecomp());
               });
    }
    // prepare_for_output_pass
    for (int mode = 0; mode < 7; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb error_exit", "msg=48",
                               "call prepare_for_output_pass"}
               : mode == 3 ? std::vector<std::string>{
                                 "cb error_exit", "msg=46"}
                           : std::vector<std::string>{
                                 "cb idct.start_pass",
                                 "cb coef.start_output_pass"},
               mode == 0 ? std::vector<std::string>{
                               "idct.start_pass"}
                         : std::vector<std::string>{},
               "prepare_for_output_pass", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   unsigned char* q1 = f.fab.bytes(64);
                   unsigned char* q2 = f.fab.bytes(64);
                   at<void*>(f.master, 32) = q1;
                   at<void*>(f.master, 40) = q2;
                   at<void*>(f.coef, 16) =
                       reinterpret_cast<void*>(
                           &recCbVoid<kCbStartCoefOut>);
                   at<void*>(f.cconvert, 0) =
                       reinterpret_cast<void*>(
                           &recCbVoid<kCbStartCconvert>);
                   at<void*>(f.upsample, 0) =
                       reinterpret_cast<void*>(
                           &recCbVoid<kCbStartUpsample>);
                   at<void*>(f.cquantize, 0) =
                       reinterpret_cast<void*>(
                           &recCbVoidMode<kCbStartCquant>);
                   at<void*>(f.post, 0) =
                       reinterpret_cast<void*>(
                           &recCbVoidMode<kCbStartPost>);
                   at<void*>(f.mainc, 0) =
                       reinterpret_cast<void*>(
                           &recCbVoidMode<kCbStartMain>);
                   if (mode == 0)
                       at<unsigned char>(f.master, 16) = 1;
                   if (mode == 1 || mode == 2 || mode == 3 ||
                       mode == 5)
                       at<unsigned char>(f.cinfo, 98) = 1;
                   if (mode == 1) {
                       at<unsigned char>(f.cinfo, 104) = 1;
                       at<unsigned char>(f.cinfo, 114) = 1;
                   }
                   if (mode == 2)
                       at<unsigned char>(f.cinfo, 112) = 1;
                   if (mode == 4)
                       at<unsigned char>(f.cinfo, 89) = 1; // raw
                   if (mode == 5) {
                       at<unsigned char>(f.master, 28) = 1;
                       at<unsigned char>(f.cinfo, 88) = 1;
                       at<unsigned char>(f.cinfo, 114) = 1;
                   }
                   if (mode == 6) {
                       g_pre.mutateMode = 120 + kCbStartIdct;
                       g_mutateHook = [&](int) {
                           at<unsigned char>(f.cinfo, 89) = 1;
                           at<unsigned char>(f.master, 28) = 1;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnPrepare[side])(
                           f.cinfo);
                   });
                   out("call prepare_for_output_pass cquantize=" +
                       ptrTag(at<void*>(f.cinfo, 592)) +
                       " dummy=" +
                       num(at<unsigned char>(f.master, 16)) +
                       " " + f.snapDecomp());
               });
    }
    // sep_upsample
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb method0", "cb method1",
                               "cb color_convert"}
                         : std::vector<std::string>{
                               "cb color_convert",
                               "call sep_upsample"},
               mode == 1 ? std::vector<std::string>{"cb method"}
                         : std::vector<std::string>{},
               "sep_upsample", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<int>(f.cinfo, 56) = 2;
                   at<int>(f.cinfo, 380) = 2;
                   for (int ci = 0; ci < 4; ++ci) {
                       at<void*>(f.upsample, 24 + ci * 8) =
                           f.rowPtrs[ci];
                       at<int>(f.upsample, 96 + ci * 4) =
                           ci == 0 ? 2 : 1; // row_expand
                   }
                   at<void*>(f.upsample, 56) =
                       reinterpret_cast<void*>(
                           &recCbMethod<kCbMethod0>);
                   at<void*>(f.upsample, 64) =
                       reinterpret_cast<void*>(
                           &recCbMethod<kCbMethod1>);
                   at<void*>(f.upsample, 72) =
                       reinterpret_cast<void*>(
                           &recCbMethod<kCbMethod2>);
                   at<void*>(f.upsample, 80) =
                       reinterpret_cast<void*>(
                           &recCbMethod<kCbMethod3>);
                   at<int>(f.upsample, 88) = mode == 1 ? 1 : 2;
                   at<unsigned>(f.upsample, 92) =
                       mode == 2 ? 1 : 5; // rows_to_go
                   unsigned inCtr = 1, outCtr = 0;
                   if (mode == 3) {
                       g_pre.mutateMode = 350 + kCbMethod0;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.upsample, 92) = 1;
                       };
                   }
                   using Fn = void (*)(void*, void*, unsigned*,
                                       unsigned, void*,
                                       unsigned*, unsigned);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnSep[side])(
                           f.cinfo, f.rowPtrs, &inCtr, 4,
                           f.outPtrs, &outCtr,
                           mode == 2 ? 6 : 1);
                   });
                   out("call sep_upsample inCtr=" + num(inCtr) +
                       " outCtr=" + num(outCtr) +
                       " nextRowOut=" +
                       num(at<int>(f.upsample, 88)) +
                       " rowsToGo=" +
                       num(at<unsigned>(f.upsample, 92)) + " " +
                       f.snapDecomp());
               });
    }
    // decompress_onepass
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb decode_mcu",
                               "call decompress_onepass ret=0"}
               : mode == 3 ? std::vector<std::string>{
                                 "cb finish_input_pass",
                                 "ret=4"}
                           : std::vector<std::string>{
                                 "cb idct0"},
               mode == 0 ? std::vector<std::string>{"cb idct"}
                         : std::vector<std::string>{},
               "decompress_onepass", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<void*>(f.inputctl, 24) =
                       reinterpret_cast<void*>(
                           &recCbVoid<kCbFinishInput>);
                   at<int>(f.cinfo, 400) = 2;
                   at<unsigned>(f.cinfo, 440) = 1;
                   at<int>(f.cinfo, 448) = 5;
                   at<unsigned>(f.cinfo, 388) = 2;
                   at<unsigned>(f.cinfo, 160) =
                       mode == 3 ? 1 : 0;
                   at<unsigned>(f.coef, 40) = 0;
                   at<int>(f.coef, 44) = 0;
                   at<int>(f.coef, 48) = 1;
                   if (mode == 0) g_pre.cbRet[0] = 0;
                   if (mode >= 1) g_pre.cbRet[0] = 1;
                   if (mode == 2)
                       at<unsigned char>(f.comp + 96, 48) = 0;
                   if (mode == 4) {
                       g_pre.mutateMode = 350 + kCbDecodeMcu;
                       g_mutateHook = [&](int) {
                           unsigned char* mcu =
                               static_cast<unsigned char*>(
                                   at<void*>(f.coef, 56));
                           for (int i = 0; i < 128; ++i)
                               mcu[i] = (unsigned char)(i + 3);
                       };
                   }
                   using Fn = int (*)(void*, void*);
                   unsigned char* outImg[4] = {
                       f.rowPtrs[0], f.rowPtrs[1], f.rowPtrs[2],
                       f.rowPtrs[3]};
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnOnepass[side])(
                           f.cinfo, outImg);
                   });
                   out("call decompress_onepass ret=" + num(r) +
                       " inputRow=" +
                       num(at<unsigned>(f.cinfo, 160)) +
                       " outputRow=" +
                       num(at<unsigned>(f.cinfo, 168)) +
                       " mcuCtr=" + num(at<unsigned>(f.coef, 40)) +
                       " vertOff=" + num(at<int>(f.coef, 44)) +
                       " rowsPer=" + num(at<int>(f.coef, 48)) +
                       " mcuHash=" +
                       hashBytes(static_cast<unsigned char*>(
                                     at<void*>(f.coef, 56)),
                                 5 * 128) +
                       " " + f.snapDecomp());
               });
    }
}

DT_TEST(batch, batch_jpeg_marker,
        "_ZL11next_markerP22jpeg_decompress_struct",
        "_ZL13skip_variableP22jpeg_decompress_struct",
        "_ZL20get_interesting_appnP22jpeg_decompress_struct",
        "_ZL7get_sofP22jpeg_decompress_structhh",
        "_ZL10start_passP22jpeg_decompress_struct") {
    using namespace batchlib;
    g_named.clear();
    void *oNext, *rNext, *oSkip, *rSkip, *oAppn, *rAppn,
        *oSof, *rSof, *oIdct, *rIdct, *oIdctFloat, *rIdctFloat;
    bool ok = true;
    ok &= claimFn(c, "_ZL11next_markerP22jpeg_decompress_struct",
                  0x56E9EC, oNext, rNext);
    ok &= claimFn(c, "_ZL13skip_variableP22jpeg_decompress_struct",
                  0x56FA70, oSkip, rSkip);
    ok &= claimFn(c, "_ZL20get_interesting_appnP22jpeg_decompress_struct",
                  0x56FB6C, oAppn, rAppn);
    ok &= claimFn(c, "_ZL7get_sofP22jpeg_decompress_structhh",
                  0x570074, oSof, rSof);
    ok &= claimFn(c, "_ZL10start_passP22jpeg_decompress_struct",
                  0x56CA10, oIdct, rIdct);
    oIdctFloat = c.origFn(
        "_Z15jpeg_idct_floatP22jpeg_decompress_structP19jpeg_component_infoPsPPhj");
    rIdctFloat = c.revFn(
        "_Z15jpeg_idct_floatP22jpeg_decompress_structP19jpeg_component_infoPsPPhj");
    c.check(oIdctFloat && rIdctFloat, "identitas jpeg_idct_float");
    if (!ok || !oIdctFloat || !rIdctFloat) return;
    registerNamed(oIdctFloat, rIdctFloat, "jpeg_idct_float");
    void* fnNext[2] = {oNext, rNext};
    void* fnSkip[2] = {oSkip, rSkip};
    void* fnAppn[2] = {oAppn, rAppn};
    void* fnSof[2] = {oSof, rSof};
    void* fnIdct[2] = {oIdct, rIdct};
    auto seedStream = [](JpegFab& f,
                         std::initializer_list<int> bytes,
                         size_t initial) {
        size_t i = 0;
        for (int b : bytes) f.stream[i++] = (unsigned char)b;
        at<void*>(f.src, 0) = f.stream;
        at<size_t>(f.src, 8) = initial;
    };
    auto streamSnap = [](JpegFab& f) {
        return "srcNext=" + ptrTag(at<void*>(f.src, 0)) +
               " bytes=" + num((long long)at<size_t>(f.src, 8)) +
               " unread=" + num(at<int>(f.cinfo, 508)) +
               " discarded=" + num(at<unsigned>(f.marker, 32));
    };

    // next_marker
    struct NextCase {
        std::initializer_list<int> bytes;
        size_t initial;
        int fill0;
    };
    const NextCase nextCases[] = {
        {{0xFF, 0xC0}, 2, 1},
        {{1, 2, 0xFF, 0x00, 3, 0xFF, 0xFF, 0xDA}, 8, 1},
        {{1, 2, 3}, 3, 0},
        {{0xFF}, 1, 0},
        {{9, 0xFF, 0xD9}, 1, 1},
    };
    for (int mode = 0; mode < 6; ++mode) {
        const auto& nc = nextCases[mode < 5 ? mode : 1];
        script(c,
               mode == 1 || mode == 5
                   ? std::vector<std::string>{
                         "cb emit_message", "msg=116"}
                   : std::vector<std::string>{
                         "call next_marker"},
               // Mode 0: log A/B sama tetapi emit_message
               // muncul kedua sisi (run 58cd5be); model
               // absent lama salah, bukan divergensi rev.
               std::vector<std::string>{},
               "next_marker", [&, mode, nc](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   seedStream(f, nc.bytes, nc.initial);
                   g_pre.fillRet[0] = nc.fill0;
                   // fill sukses: sediakan sisa stream
                   if (mode == 4) {
                       g_pre.mutateMode = 300;
                       g_mutateHook = [&](int) {
                           at<void*>(f.src, 0) = f.stream + 1;
                           at<size_t>(f.src, 8) = 2;
                       };
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 110;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.marker, 32) = 77;
                           at<int>(f.cinfo, 508) = 0x11;
                       };
                   }
                   int r = callClaim([&] {
                       return reinterpret_cast<FnCinfoInt>(
                           fnNext[side])(f.cinfo) &
                              0xFF;
                   });
                   out("call next_marker ret=" + num(r) + " " +
                       streamSnap(f) + " " + f.snapDecomp());
               });
    }
    // skip_variable
    const int skipLens[] = {0, 2, 3, 10, 1};
    for (int mode = 0; mode < 6; ++mode) {
        int len = skipLens[mode < 5 ? mode : 3];
        script(c,
               mode == 4 ? std::vector<std::string>{
                               "call skip_variable ret=0"}
                         : std::vector<std::string>{
                               "cb emit_message", "msg=91"},
               mode == 1 || mode == 4
                   ? std::vector<std::string>{"skip_input_data"}
                   : std::vector<std::string>{},
               "skip_variable", [&, mode, len](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<int>(f.cinfo, 508) = 0xE1;
                   if (mode == 4) {
                       seedStream(f, {0}, 1);
                       g_pre.fillRet[0] = 0;
                   } else {
                       seedStream(f, {(len >> 8) & 0xFF, len & 0xFF},
                                  2);
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 310;
                       g_mutateHook = [&](int) {
                           callClaimVoid([&] {
                               reinterpret_cast<FnCinfoInt>(
                                   fnSkip[side])(f.cinfo);
                           });
                       };
                       // panggilan dalam membaca stream
                       // sesudah length: sediakan lagi
                       at<size_t>(f.src, 8) = 2;
                   }
                   int r = callClaim([&] {
                       return reinterpret_cast<FnCinfoInt>(
                           fnSkip[side])(f.cinfo) &
                              0xFF;
                   });
                   out("call skip_variable ret=" + num(r) + " " +
                       streamSnap(f) + " " + f.snapDecomp());
               });
    }
    // get_interesting_appn
    for (int mode = 0; mode < 8; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "msg=87", "call get_interesting_appn"}
               : mode == 6 ? std::vector<std::string>{
                                 "cb error_exit", "msg=68"}
                           : std::vector<std::string>{
                                 "cb emit_message"},
               {}, "get_interesting_appn", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   std::vector<int> b;
                   auto put16 = [&](int v) {
                       b.push_back((v >> 8) & 0xFF);
                       b.push_back(v & 0xFF);
                   };
                   if (mode == 0 || mode == 1) {
                       at<int>(f.cinfo, 508) = 0xE0;
                       put16(16);
                       const char* s = "JFIF";
                       for (int i = 0; i < 4; ++i) b.push_back(s[i]);
                       b.insert(b.end(),
                                {0, mode == 1 ? 2 : 1, 1, 1, 0, 72,
                                 0, 72, mode == 1 ? 1 : 0, 0});
                   } else if (mode == 2) {
                       at<int>(f.cinfo, 508) = 0xE0;
                       put16(8);
                       const char* s = "JFXX";
                       for (int i = 0; i < 4; ++i) b.push_back(s[i]);
                       b.insert(b.end(), {0, 0x11});
                   } else if (mode == 3) {
                       at<int>(f.cinfo, 508) = 0xE0;
                       put16(6);
                       b.insert(b.end(), {'X', 'Y', 'Z', 'W'});
                   } else if (mode == 4 || mode == 5) {
                       at<int>(f.cinfo, 508) = 0xEE;
                       put16(14);
                       const char* s = mode == 4 ? "Adobe" : "Xdob";
                       for (int i = 0; i < 5; ++i) b.push_back(s[i]);
                       b.insert(b.end(),
                                {0, 100, 0, 0, 0, 0, 1});
                   } else if (mode == 6) {
                       at<int>(f.cinfo, 508) = 0xE1;
                       put16(4);
                       b.insert(b.end(), {7, 8});
                   } else {
                       at<int>(f.cinfo, 508) = 0xE0;
                       put16(20);
                       const char* s = "JFIF";
                       for (int i = 0; i < 4; ++i) b.push_back(s[i]);
                       b.insert(b.end(),
                                {0, 1, 2, 0, 0, 1, 0, 1, 0, 0,
                                 9, 9, 9, 9});
                       g_pre.mutateMode = 110;
                       g_mutateHook = [&](int) {
                           at<int>(f.cinfo, 508) = 0x55;
                       };
                   }
                   for (size_t i = 0; i < b.size(); ++i)
                       f.stream[i] = (unsigned char)b[i];
                   at<void*>(f.src, 0) = f.stream;
                   at<size_t>(f.src, 8) = b.size();
                   int r = callClaim([&] {
                       return reinterpret_cast<FnCinfoInt>(
                           fnAppn[side])(f.cinfo) &
                              0xFF;
                   });
                   out("call get_interesting_appn ret=" + num(r) +
                       " sawJFIF=" +
                       num(at<unsigned char>(f.cinfo, 352)) +
                       " ver=" +
                       num(at<unsigned char>(f.cinfo, 353)) +
                       "." +
                       num(at<unsigned char>(f.cinfo, 354)) +
                       " dens=" +
                       num(at<uint16_t>(f.cinfo, 356)) + "x" +
                       num(at<uint16_t>(f.cinfo, 358)) +
                       " sawAdobe=" +
                       num(at<unsigned char>(f.cinfo, 360)) +
                       " transform=" +
                       num(at<unsigned char>(f.cinfo, 361)) +
                       " " + streamSnap(f) + " " +
                       f.snapDecomp());
               });
    }
    // get_sof
    for (int mode = 0; mode < 7; ++mode) {
        script(c,
               mode == 1 ? std::vector<std::string>{
                               "cb error_exit", "msg=58"}
               : mode == 2 ? std::vector<std::string>{
                                 "cb error_exit", "msg=32"}
               : mode == 3 ? std::vector<std::string>{
                                 "cb error_exit", "msg=11"}
               : mode == 4 ? std::vector<std::string>{
                                 "cb alloc_small"}
                           : std::vector<std::string>{
                                 "msg=100", "msg=101"},
               {}, "get_sof", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   at<int>(f.cinfo, 508) = 0xC0;
                   int ncomp = mode == 2 ? 0 : 3;
                   int len = 8 + ncomp * 3 + (mode == 3 ? 1 : 0);
                   std::vector<int> b = {(len >> 8) & 0xFF,
                                         len & 0xFF, 8,
                                         0, mode == 2 ? 0 : 48,
                                         0, 64, ncomp};
                   for (int i = 0; i < 3; ++i) {
                       b.push_back(i + 1);
                       b.push_back(i == 0 ? 0x22 : 0x11);
                       b.push_back(i % 2);
                   }
                   if (mode == 5) b.resize(10);
                   for (size_t i = 0; i < b.size(); ++i)
                       f.stream[i] = (unsigned char)b[i];
                   at<void*>(f.src, 0) = f.stream;
                   at<size_t>(f.src, 8) = b.size();
                   if (mode == 1)
                       at<unsigned char>(f.marker, 25) = 1;
                   if (mode == 4) at<void*>(f.cinfo, 288) = nullptr;
                   if (mode == 5) g_pre.fillRet[0] = 0;
                   if (mode == 6) {
                       g_pre.mutateMode = 110;
                       g_mutateHook = [&](int) {
                           at<unsigned char>(f.marker, 25) = 0;
                       };
                       at<unsigned char>(f.marker, 25) = 1;
                   }
                   using Fn = int (*)(void*, int, int);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnSof[side])(
                                  f.cinfo, mode == 6 ? 1 : 0,
                                  mode == 6 ? 1 : 0) &
                              0xFF;
                   });
                   out("call get_sof ret=" + num(r) +
                       " prog=" +
                       num(at<unsigned char>(f.cinfo, 296)) +
                       " arith=" +
                       num(at<unsigned char>(f.cinfo, 297)) +
                       " prec=" + num(at<int>(f.cinfo, 280)) +
                       " dim=" + num(at<unsigned>(f.cinfo, 116 - 68)) +
                       "x" + num(at<unsigned>(f.cinfo, 52)) +
                       " ncomp=" + num(at<int>(f.cinfo, 56)) +
                       " sawSOF=" +
                       num(at<unsigned char>(f.marker, 25)) +
                       " comp=" + ptrTag(at<void*>(f.cinfo, 288)) +
                       " compHash=" +
                       (at<void*>(f.cinfo, 288)
                            ? hashNorm(at<void*>(f.cinfo, 288),
                                       3 * 96)
                            : std::string("NULL")) +
                       " " + streamSnap(f) + " " +
                       f.snapDecomp());
               });
    }
    // idct start_pass
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 1 ? std::vector<std::string>{
                               "cb error_exit", "msg=7"}
               : mode == 2 ? std::vector<std::string>{
                                 "cb error_exit", "msg=48"}
                           : std::vector<std::string>{
                                 "call idct_start_pass",
                                 "fn:jpeg_idct_float"},
               {}, "idct_start_pass", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedDecomp();
                   if (mode == 1) at<int>(f.comp + 96, 36) = 12;
                   if (mode == 2) at<int>(f.cinfo, 92) = 0;
                   if (mode == 3) {
                       at<unsigned char>(f.comp, 48) = 0;
                       at<int>(f.idct, 44) = 2;
                       at<void*>(f.comp + 192, 80) = nullptr;
                   }
                   if (mode == 4) {
                       g_pre.mutateMode = 100;
                       g_mutateHook = [&](int) {
                           at<int>(f.cinfo, 92) = 2;
                       };
                       at<int>(f.cinfo, 92) = 0;
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnIdct[side])(
                           f.cinfo);
                   });
                   std::string tables;
                   for (int i = 0; i < 3; ++i)
                       tables += floatDump(
                                     static_cast<float*>(
                                         at<void*>(f.comp + i * 96,
                                                   88)),
                                     64) +
                                 ";";
                   out("call idct_start_pass fn0=" +
                       ptrTag(at<void*>(f.idct, 8)) +
                       " fn1=" + ptrTag(at<void*>(f.idct, 16)) +
                       " fn2=" + ptrTag(at<void*>(f.idct, 24)) +
                       " cur=" + num(at<int>(f.idct, 40)) + "," +
                       num(at<int>(f.idct, 44)) + "," +
                       num(at<int>(f.idct, 48)) +
                       " tables=" + tables + " " +
                       f.snapDecomp());
               });
    }
}

DT_TEST(batch, batch_jpeg_comp,
        "_ZL15start_pass_mainP20jpeg_compress_struct10J_BUF_MODE",
        "_ZL15start_pass_prepP20jpeg_compress_struct10J_BUF_MODE",
        "_ZL24process_data_simple_mainP20jpeg_compress_structPPhPjj",
        "_ZL16pre_process_dataP20jpeg_compress_structPPhPjjPS2_S3_j",
        "_ZL18start_pass_fdctmgrP20jpeg_compress_struct",
        "_ZL17forward_DCT_floatP20jpeg_compress_structP19jpeg_component_infoPPhPA64_sjjj") {
    using namespace batchlib;
    g_named.clear();
    void *oStartMain, *rStartMain, *oStartPrep, *rStartPrep,
        *oSimple, *rSimple, *oPre, *rPre, *oFdct, *rFdct,
        *oForward, *rForward;
    bool ok = true;
    ok &= claimFn(c, "_ZL15start_pass_mainP20jpeg_compress_struct10J_BUF_MODE",
                  0x565FD8, oStartMain, rStartMain);
    ok &= claimFn(c, "_ZL15start_pass_prepP20jpeg_compress_struct10J_BUF_MODE",
                  0x569F84, oStartPrep, rStartPrep);
    ok &= claimFn(c, "_ZL24process_data_simple_mainP20jpeg_compress_structPPhPjj",
                  0x566020, oSimple, rSimple);
    ok &= claimFn(c, "_ZL16pre_process_dataP20jpeg_compress_structPPhPjjPS2_S3_j",
                  0x569FCC, oPre, rPre);
    ok &= claimFn(c, "_ZL18start_pass_fdctmgrP20jpeg_compress_struct",
                  0x5643A8, oFdct, rFdct);
    ok &= claimFn(c, "_ZL17forward_DCT_floatP20jpeg_compress_structP19jpeg_component_infoPPhPA64_sjjj",
                  0x564628, oForward, rForward);
    if (!ok) return;
    void* fnStartMain[2] = {oStartMain, rStartMain};
    void* fnStartPrep[2] = {oStartPrep, rStartPrep};
    void* fnSimple[2] = {oSimple, rSimple};
    void* fnPre[2] = {oPre, rPre};
    void* fnFdct[2] = {oFdct, rFdct};
    void* fnForward[2] = {oForward, rForward};
    auto snapComp = [](JpegFab& f) {
        return "cinfoHash=" + hashNorm(f.cinfo, 504) +
               ",mainHash=" + hashNorm(f.mainc, 64) +
               ",prepHash=" + hashNorm(f.post, 56) +
               ",errHash=" + hashNorm(f.err, 168);
    };

    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 1 ? std::vector<std::string>{
                               "cb error_exit", "msg=4"}
                         : std::vector<std::string>{
                               "call start_pass_main_comp"},
               mode == 0 ? std::vector<std::string>{
                               "error_exit"}
                         : std::vector<std::string>{},
               "start_pass_main_comp", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   at<unsigned>(f.mainc, 16) = 5;
                   at<unsigned>(f.mainc, 20) = 6;
                   at<unsigned char>(f.mainc, 24) = 1;
                   at<int>(f.mainc, 28) = 9;
                   at<void*>(f.mainc, 8) = f.stream;
                   if (mode == 0)
                       at<unsigned char>(f.cinfo, 256) = 1;
                   if (mode == 3) {
                       g_pre.mutateMode = 100;
                       g_mutateHook = [&](int) {
                           at<unsigned char>(f.cinfo, 256) = 1;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfoMode>(
                           fnStartMain[side])(
                           f.cinfo,
                           mode == 1 || mode == 3 ? 2 : 0);
                   });
                   out("call start_pass_main_comp process=" +
                       ptrTag(at<void*>(f.mainc, 8)) +
                       " cur=" + num(at<unsigned>(f.mainc, 16)) +
                       " rowgroup=" +
                       num(at<unsigned>(f.mainc, 20)) +
                       " suspended=" +
                       num(at<unsigned char>(f.mainc, 24)) +
                       " passMode=" + num(at<int>(f.mainc, 28)) +
                       " " + snapComp(f));
               });
    }
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call start_pass_prep rowsToGo=48"}
                         : std::vector<std::string>{
                               "cb error_exit", "msg=4"},
               {}, "start_pass_prep", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   at<unsigned>(f.post, 48) = 99;
                   at<int>(f.post, 52) = 7;
                   if (mode == 2) {
                       g_pre.mutateMode = 100;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.cinfo, 52) = 12;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfoMode>(
                           fnStartPrep[side])(f.cinfo,
                                              mode == 0 ? 0 : 3);
                   });
                   out("call start_pass_prep rowsToGo=" +
                       num(at<unsigned>(f.post, 48)) +
                       " nextBufRow=" + num(at<int>(f.post, 52)) +
                       " " + snapComp(f));
               });
    }
    // process_data_simple_main compress
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb pre_process_data",
                               "cb compress_data"}
                         : std::vector<std::string>{
                               "call process_data_simple_main_comp"},
               {}, "process_data_simple_main_comp",
               [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   unsigned inCtr = 0;
                   // prep callback: cbRet delta outCtr
                   // (rowgroup), cbOutDelta delta inCtr
                   g_pre.cbRet[0] = 8;
                   g_pre.cbOutDelta = 8;
                   g_pre.cbRet[1] = mode == 1 ? 0 : 1;
                   g_pre.cbRet[2] = 8;
                   g_pre.cbRet[3] = 1;
                   if (mode == 2)
                       at<unsigned char>(f.mainc, 24) = 1;
                   if (mode == 3) {
                       at<unsigned>(f.mainc, 20) = 8;
                       g_pre.cbRet[0] = 1; // compress langsung
                   }
                   if (mode == 4) {
                       g_pre.mutateMode = 350 + kCbCompressData;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.cinfo, 304) = 1;
                       };
                   }
                   using Fn = void (*)(void*, void*, unsigned*,
                                       unsigned);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnSimple[side])(
                           f.cinfo, f.outPtrs, &inCtr, 16);
                   });
                   out("call process_data_simple_main_comp inCtr=" +
                       num(inCtr) +
                       " cur=" + num(at<unsigned>(f.mainc, 16)) +
                       " rowgroup=" +
                       num(at<unsigned>(f.mainc, 20)) +
                       " suspended=" +
                       num(at<unsigned char>(f.mainc, 24)) +
                       " " + snapComp(f));
               });
    }
    // pre_process_data
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb cconvert_comp", "cb downsample"}
                         : std::vector<std::string>{
                               "call pre_process_data"},
               mode == 1 ? std::vector<std::string>{
                               "downsample"}
                         : std::vector<std::string>{},
               "pre_process_data", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   at<int>(f.cinfo, 300) = 1; // max_v
                   at<unsigned>(f.post, 48) =
                       mode == 2 ? 3 : 20;
                   at<int>(f.post, 52) = mode == 3 ? 6 : 0;
                   unsigned inCtr = 0, outCtr = 0;
                   if (mode == 3) {
                       g_pre.mutateMode = 350 + kCbCconvertComp;
                       g_mutateHook = [&](int) {
                           at<unsigned>(f.post, 48) = 2;
                       };
                   }
                   using Fn = void (*)(void*, void*, unsigned*,
                                       unsigned, void*,
                                       unsigned*, unsigned);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnPre[side])(
                           f.cinfo, f.outPtrs, &inCtr,
                           mode == 1 ? 3 : 16, f.rowPtrs,
                           &outCtr, 8);
                   });
                   out("call pre_process_data inCtr=" +
                       num(inCtr) + " outCtr=" + num(outCtr) +
                       " rowsToGo=" + num(at<unsigned>(f.post, 48)) +
                       " nextBufRow=" + num(at<int>(f.post, 52)) +
                       " rowsHash=" +
                       hashBytes(f.rowData[0], 32 * 64) + "," +
                       hashBytes(f.rowData[1], 32 * 64) + " " +
                       snapComp(f));
               });
    }
    // start_pass_fdctmgr
    for (int mode = 0; mode < 5; ++mode) {
        script(c,
               mode == 1 ? std::vector<std::string>{
                               "cb error_exit", "msg=48"}
               : mode == 2 ? std::vector<std::string>{
                                 "cb error_exit", "msg=52"}
                           : std::vector<std::string>{
                                 "cb alloc_small"},
               mode == 3 ? std::vector<std::string>{
                               "alloc_small"}
                         : std::vector<std::string>{},
               "start_pass_fdctmgr", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   if (mode == 1) at<int>(f.cinfo, 264) = 0;
                   if (mode == 2) {
                       at<void*>(f.cinfo, 96) = nullptr;
                       g_pre.mutateMode = 100;
                       g_mutateHook = [&](int) {
                           at<void*>(f.cinfo, 96) = f.qtbl[0];
                       };
                   }
                   if (mode == 3) {
                       for (int i = 0; i < 4; ++i)
                           at<void*>(f.idct, 64 + i * 8) =
                               f.fab.bytes(256);
                   }
                   if (mode == 4)
                       at<uint16_t>(f.qtbl[0], 0) = 0;
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnFdct[side])(
                           f.cinfo);
                   });
                   std::string divs;
                   for (int i = 0; i < 2; ++i) {
                       void* d = at<void*>(f.idct, 64 + i * 8);
                       divs += ptrTag(d) + ":" +
                               (d ? floatDump(
                                        static_cast<float*>(d), 64)
                                  : std::string("NULL")) +
                               ";";
                   }
                   out("call start_pass_fdctmgr divisors=" + divs +
                       " " + snapComp(f));
               });
    }
    // forward_DCT_float
    for (int mode = 0; mode < 4; ++mode) {
        script(c, {"cb do_float_dct", "call forward_DCT_float"},
               {}, "forward_DCT_float", [&, mode](int side) {
                   JpegFab f(side);
                   f.seedComp();
                   float* div = f.fab.obj<float>(64);
                   for (int i = 0; i < 64; ++i)
                       div[i] = 0.01f * (1 + (i % 9));
                   at<void*>(f.idct, 64) = div;
                   int16_t* coef = f.fab.obj<int16_t>(2 * 64);
                   for (int r = 0; r < 16; ++r)
                       for (int x = 0; x < 64; ++x)
                           f.rowData[0][r * 64 + x] =
                               (unsigned char)((r * 37 + x * 11 +
                                                mode * 53) &
                                               0xFF);
                   if (mode == 3) {
                       g_pre.mutateMode = 501;
                       g_mutateHook = [&](int) {
                           using Fn = void (*)(void*, void*,
                                               void*, void*,
                                               unsigned, unsigned,
                                               unsigned);
                           callClaimVoid([&] {
                               reinterpret_cast<Fn>(
                                   fnForward[side])(
                                   f.cinfo, f.comp, f.rowPtrs[0],
                                   coef + 64, 8, 16, 1);
                           });
                       };
                   }
                   using Fn = void (*)(void*, void*, void*,
                                       void*, unsigned, unsigned,
                                       unsigned);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnForward[side])(
                           f.cinfo, f.comp, f.rowPtrs[0], coef,
                           mode == 1 ? 8 : 0, mode == 2 ? 8 : 0,
                           mode == 0 ? 2 : 1);
                   });
                   out("call forward_DCT_float coefHash=" +
                       hashBytes(reinterpret_cast<unsigned char*>(
                                     coef),
                                 2 * 128) +
                       " coef0=" + num(coef[0]) + "," +
                       num(coef[1]) + "," + num(coef[63]) + " " +
                       snapComp(f));
               });
    }
}

DT_TEST(batch, batch_openal_process,
        "aluHandleDisconnect", "EchoProcess",
        "ModulatorProcess", "DedicatedProcess") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    void *oAlu, *rAlu, *oEcho, *rEcho, *oMod, *rMod, *oDed,
        *rDed;
    bool ok = true;
    ok &= claimFn(c, "aluHandleDisconnect", 0x2FCB0C, oAlu, rAlu);
    ok &= claimFn(c, "EchoProcess", 0x303650, oEcho, rEcho);
    ok &= claimFn(c, "ModulatorProcess", 0x3038F8, oMod, rMod);
    ok &= claimFn(c, "DedicatedProcess", 0x3142E0, oDed, rDed);
    if (!ok) return;
    ok &= patchSink(c, sides, oMod, rMod, {"sinf"},
                    reinterpret_cast<void*>(&rec_sinf), true, true,
                    "batch sinf GOT");
    if (!ok) return;
    void* fnAlu[2] = {oAlu, rAlu};
    void* fnEcho[2] = {oEcho, rEcho};
    void* fnMod[2] = {oMod, rMod};
    void* fnDed[2] = {oDed, rDed};
    using FnProcess = void (*)(void*, unsigned, const float*,
                               float*);
    auto seedProcess = [](Fab& fab, float*& in, float*& outp,
                          unsigned char*& state) {
        state = fab.bytes(0x90);
        in = fab.obj<float>(64);
        outp = fab.obj<float>(9 * 2048);
        for (int i = 0; i < 64; ++i)
            in[i] = (float)((i % 13) - 6) * 0.125f;
        for (int i = 0; i < 9 * 2048; ++i)
            outp[i] = (float)((i % 7) - 3) * 0.01f;
    };

    // aluHandleDisconnect: contexts offset orig
    // 0x161f0, rev modelled 0x1c0 (dinyatakan).
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"call aluHandleDisconnect connected=0"}, {},
               "aluHandleDisconnect", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* dev = fab.bytes(0x16220);
                   unsigned char* ctx1 = fab.bytes(0x100);
                   unsigned char* ctx2 = fab.bytes(0x100);
                   unsigned char* srcs[3];
                   for (int i = 0; i < 3; ++i)
                       srcs[i] = fab.bytes(0x100);
                   void** arr1 = fab.obj<void*>(3);
                   void** arr2 = fab.obj<void*>(2);
                   at<unsigned char>(dev, 4) = 1;
                   size_t ctxOff = side == 0 ? 0x161F0 : 0x1C0;
                   at<void*>(dev, ctxOff) =
                       mode == 0 ? nullptr : (void*)ctx1;
                   at<void*>(ctx1, 0x80) = arr1;
                   at<int>(ctx1, 0x88) = mode == 2 ? -1 : 3;
                   at<void*>(ctx1, 0xB0) = ctx2;
                   at<void*>(ctx2, 0x80) = arr2;
                   at<int>(ctx2, 0x88) = 2;
                   at<void*>(ctx2, 0xB0) = nullptr;
                   arr1[0] = srcs[0];
                   arr1[1] = srcs[1];
                   arr1[2] = srcs[2];
                   arr2[0] = srcs[1];
                   arr2[1] = srcs[0];
                   const int states[3] = {0x1012, 0x1014, 0x1012};
                   for (int i = 0; i < 3; ++i) {
                       at<int>(srcs[i], 0x80) = states[i];
                       at<int>(srcs[i], 0x88) = 11 + i;
                       at<int>(srcs[i], 0x8C) = 22 + i;
                       at<int>(srcs[i], 0x98) = 100 + i;
                       at<int>(srcs[i], 0x9C) = -5;
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnAlu[side])(dev);
                   });
                   std::string s;
                   for (int i = 0; i < 3; ++i)
                       s += "src" + num(i) + "=" +
                            hex32(at<uint32_t>(srcs[i], 0x80)) +
                            "/" + num(at<int>(srcs[i], 0x88)) +
                            "/" + num(at<int>(srcs[i], 0x8C)) +
                            "/" + num(at<int>(srcs[i], 0x98)) +
                            "/" + num(at<int>(srcs[i], 0x9C)) +
                            " ";
                   out("call aluHandleDisconnect connected=" +
                       num(at<unsigned char>(dev, 4)) +
                       " num1=" + num(at<int>(ctx1, 0x88)) +
                       " num2=" + num(at<int>(ctx2, 0x88)) +
                       " " + s);
                   // panggilan kedua: numSources sudah 0
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnAlu[side])(dev);
                   });
                   out("call2 aluHandleDisconnect connected=" +
                       num(at<unsigned char>(dev, 4)));
               });
    }
    // EchoProcess
    for (int mode = 0; mode < 4; ++mode) {
        script(c, {"call EchoProcess"}, {"sinf"}, "EchoProcess",
               [&, mode](int side) {
                   Fab fab{side, 0};
                   float *in, *outp;
                   unsigned char* state;
                   seedProcess(fab, in, outp, state);
                   float* buf = fab.obj<float>(16);
                   for (int i = 0; i < 16; ++i)
                       buf[i] = (float)((i % 5) - 2) * 0.2f;
                   at<void*>(state, 0x20) = buf;
                   at<int>(state, 0x28) = 16;
                   at<int>(state, 0x2C) = mode == 3 ? 0 : 3;
                   at<int>(state, 0x30) = mode == 3 ? 15 : 7;
                   at<int>(state, 0x34) = mode == 2 ? 14 : 0;
                   for (int t = 0; t < 2; ++t)
                       for (int ch = 0; ch < 9; ++ch)
                           at<float>(state, 0x38 + (t * 9 + ch) * 4) =
                               (float)((ch + t) % 4 - 1) * 0.1f;
                   at<float>(state, 0x80) = 0.5f;
                   at<float>(state, 0x84) = 0.25f;
                   at<float>(state, 0x88) = 0.1f;
                   at<float>(state, 0x8C) = -0.2f;
                   unsigned samples = mode == 0 ? 0 : 5;
                   callClaimVoid([&] {
                       reinterpret_cast<FnProcess>(fnEcho[side])(
                           state, samples, in, outp);
                   });
                   out("call EchoProcess offset=" +
                       num(at<int>(state, 0x34)) +
                       " lp=" +
                       floatDump(
                           reinterpret_cast<float*>(state + 0x88),
                           2) +
                       " buf=" + floatDump(buf, 16) +
                       " out=" + floatDump(outp, 9 * 2048));
               });
    }
    // ModulatorProcess
    for (int mode = 0; mode < 6; ++mode) {
        script(c,
               mode == 0 || mode == 4 || mode == 5
                   ? std::vector<std::string>{"sinf("}
                   : std::vector<std::string>{
                         "call ModulatorProcess"},
               mode == 3 ? std::vector<std::string>{"sinf("}
                         : std::vector<std::string>{},
               "ModulatorProcess", [&, mode](int side) {
                   Fab fab{side, 0};
                   float *in, *outp;
                   unsigned char* state;
                   seedProcess(fab, in, outp, state);
                   at<int>(state, 0x20) =
                       mode == 3 ? 7 : mode % 3;
                   at<unsigned>(state, 0x24) =
                       mode == 2 ? 0xFFF0 : 1000;
                   at<unsigned>(state, 0x28) = 3000;
                   for (int ch = 0; ch < 9; ++ch)
                       at<float>(state, 0x2C + ch * 4) =
                           (float)(ch - 4) * 0.05f;
                   at<float>(state, 0x50) = 0.3f;
                   at<float>(state, 0x54) = 0.05f;
                   if (mode == 4) {
                       g_pre.mutateMode = 930;
                       g_mutateHook = [&](int) {
                           at<int>(state, 0x20) = 2;
                           at<unsigned>(state, 0x28) = 100;
                       };
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 931;
                       g_mutateHook = [&](int) {
                           callClaimVoid([&] {
                               reinterpret_cast<FnProcess>(
                                   fnMod[side])(state, 2, in,
                                                outp);
                           });
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnProcess>(fnMod[side])(
                           state, 5, in, outp);
                   });
                   out("call ModulatorProcess waveform=" +
                       num(at<int>(state, 0x20)) +
                       " index=" + num(at<unsigned>(state, 0x24)) +
                       " lp=" +
                       floatDump(
                           reinterpret_cast<float*>(state + 0x54),
                           1) +
                       " out=" + floatDump(outp, 9 * 2048));
               });
    }
    // DedicatedProcess
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"call DedicatedProcess"}, {"sinf"},
               "DedicatedProcess", [&, mode](int side) {
                   Fab fab{side, 0};
                   float *in, *outp;
                   unsigned char* state;
                   seedProcess(fab, in, outp, state);
                   for (int ch = 0; ch < 9; ++ch)
                       at<float>(state, 0x20 + ch * 4) =
                           mode == 2 && ch % 2
                               ? 0.0f
                               : (float)(ch - 3) * 0.2f;
                   callClaimVoid([&] {
                       reinterpret_cast<FnProcess>(fnDed[side])(
                           state, mode == 0 ? 0 : 4, in, outp);
                   });
                   out("call DedicatedProcess out=" +
                       floatDump(outp, 9 * 2048) +
                       " stateHash=" + hashNorm(state, 0x90));
               });
    }
}

DT_TEST(batch, batch_openal_mixdirect, "MixDirect_Hrtf_C",
        "MixDirect_Hrtf_SUFFIX") {
    using namespace batchlib;
    g_named.clear();
    void *oC, *rC, *oS, *rS;
    bool ok = true;
    ok &= claimFn(c, "MixDirect_Hrtf_C", 0x3148E4, oC, rC);
    ok &= claimFn(c, "MixDirect_Hrtf_SUFFIX", 0x315020, oS, rS);
    if (!ok) return;
    void* fns[2][2] = {{oC, rC}, {oS, rS}};
    const char* names[2] = {"MixDirect_Hrtf_C",
                            "MixDirect_Hrtf_SUFFIX"};
    using Fn = void (*)(void*, const float*, unsigned, unsigned,
                        unsigned, unsigned);
    for (int sym = 0; sym < 2; ++sym) {
        for (int mode = 0; mode < 4; ++mode) {
            script(c,
                   {std::string("call ") + names[sym]}, {},
                   names[sym], [&, sym, mode](int side) {
                       Fab fab{side, 0};
                       unsigned char* voice = fab.bytes(0x2898);
                       unsigned char* device = fab.bytes(0x2D18);
                       float* data = fab.obj<float>(64);
                       float* outL = fab.obj<float>(64);
                       float* outR = fab.obj<float>(64);
                       float* tail = fab.obj<float>(8);
                       for (int i = 0; i < 64; ++i) {
                           data[i] = (float)((i % 11) - 5) * 0.1f;
                           outL[i] = 0.01f * i;
                           outR[i] = -0.01f * i;
                       }
                       for (int i = 0; i < 8; ++i)
                           tail[i] = 0.5f + i;
                       at<void*>(voice, 0) =
                           mode == 2 ? nullptr : (void*)outL;
                       at<void*>(voice, 8) =
                           mode == 2 ? nullptr : (void*)outR;
                       at<void*>(voice, 16) =
                           mode == 3 ? nullptr : (void*)tail;
                       unsigned chan = mode == 1 ? 1 : 0;
                       for (int i = 0; i < 256; ++i) {
                           at<float>(voice,
                                     0x30 + chan * 0x400 + i * 4) =
                               (float)((i % 9) - 4) * 0.02f;
                           at<float>(voice, 0x2430 + i * 4) =
                               (float)((i % 5) - 2) * 0.001f;
                       }
                       at<int>(voice, 0x2830 + chan * 8) =
                           (2 << 20) + 0x80000;
                       at<int>(voice, 0x2834 + chan * 8) =
                           (1 << 20) + 0x40000;
                       at<int>(voice, 0x2878) = 0x10000;
                       at<int>(voice, 0x287C) = -0x8000;
                       at<unsigned>(voice, 0x2880) = 8;
                       at<void*>(voice, 0x2890) = device;
                       at<unsigned>(device, 4) = 8;
                       for (int i = 0; i < 64; ++i)
                           at<float>(device,
                                     0x10 + chan * 0x100 + i * 4) =
                               (float)((i % 7) - 3) * 0.05f;
                       for (int i = 0; i < 256; ++i)
                           at<float>(device,
                                     0x910 + chan * 0x400 + i * 4) =
                               (float)((i % 3) - 1) * 0.01f;
                       at<unsigned>(device, 0x2D10) = 60;
                       unsigned offset = mode == 0 ? 0 : 3;
                       unsigned total = mode == 0 ? 4 : 6;
                       callClaimVoid([&] {
                           reinterpret_cast<Fn>(fns[sym][side])(
                               voice, data, chan, offset, total,
                               5);
                       });
                       out(std::string("call ") + names[sym] +
                           " outL=" + floatDump(outL, 64) +
                           " outR=" + floatDump(outR, 64) +
                           " tail=" + floatDump(tail, 8) +
                           " history=" +
                           floatDump(reinterpret_cast<float*>(
                                         device + 0x10 +
                                         chan * 0x100),
                                     64) +
                           " accum=" +
                           floatDump(reinterpret_cast<float*>(
                                         device + 0x910 +
                                         chan * 0x400),
                                     256));
                   });
        }
    }
}

DT_TEST(batch, batch_openal_release, "ReleaseALEffects",
        "ReleaseALFilters", "ReleaseALBuffers",
        "ReleaseALAuxiliaryEffectSlots") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    GlobalGuard guard;
    void *oEff, *rEff, *oFlt, *rFlt, *oBuf, *rBuf, *oAux, *rAux;
    bool ok = true;
    ok &= claimFn(c, "ReleaseALEffects", 0x306434, oEff, rEff);
    ok &= claimFn(c, "ReleaseALFilters", 0x3079DC, oFlt, rFlt);
    ok &= claimFn(c, "ReleaseALBuffers", 0x2F8E48, oBuf, rBuf);
    ok &= claimFn(c, "ReleaseALAuxiliaryEffectSlots", 0x2EE07C,
                  oAux, rAux);
    if (!ok) return;
    ok &= patchSink(c, sides, oEff, rEff, {"free"},
                    reinterpret_cast<void*>(&rec_free), true, true,
                    "batch free GOT release");
    ok &= patchSink(c, sides, oEff, rEff, {"sched_yield"},
                    reinterpret_cast<void*>(&rec_sched_yield), true,
                    true, "batch sched_yield GOT release");
    ok &= patchSink(c, sides, oAux, rAux, {"memset"},
                    reinterpret_cast<void*>(&rec_memset), true,
                    true, "batch memset GOT release");
    GlobalSlot thunkLock, thunkSize, thunkArray;
    ok &= resolveGlobal(c, 0x8B4600, {"rev_ThunkLock"}, 20,
                        "ThunkLock", thunkLock, guard);
    ok &= resolveGlobal(c, 0x8B4614, {"rev_ThunkArraySize"}, 4,
                        "ThunkArraySize", thunkSize, guard);
    ok &= resolveGlobal(c, 0x8B4618, {"rev_ThunkArray"}, 8,
                        "ThunkArray", thunkArray, guard);
    if (!ok) return;
    void* fns[4][2] = {{oEff, rEff}, {oFlt, rFlt},
                       {oBuf, rBuf}, {oAux, rAux}};
    const char* names[4] = {"ReleaseALEffects",
                            "ReleaseALFilters", "ReleaseALBuffers",
                            "ReleaseALAuxiliaryEffectSlots"};
    // map offset entries/size, id offset per simbol
    const size_t mapOff[4] = {0x90, 0xB8, 0x68, 0x38};
    const size_t idOff[4] = {0xD8, 0x50, 0x48, 0x210C};
    for (int sym = 0; sym < 4; ++sym) {
        for (int mode = 0; mode < 5; ++mode) {
            script(c,
                   mode == 0 ? std::vector<std::string>{
                                   std::string("call ") +
                                   names[sym]}
                             : std::vector<std::string>{
                                   "free("},
                   mode == 0 ? std::vector<std::string>{"free("}
                             : std::vector<std::string>{},
                   names[sym], [&, sym, mode](int side) {
                       Fab fab{side, 0};
                       unsigned char* dev = fab.bytes(0x16220);
                       unsigned char* entries = fab.bytes(4 * 16);
                       unsigned char* objs[3];
                       for (int i = 0; i < 3; ++i) {
                           // padding 0x55 + penanda untuk
                           // al_free slot aux
                           unsigned char* raw = fab.bytes(0x2200);
                           raw[0] = 0;
                           raw[1] = 0x55;
                           raw[2] = 0x55;
                           raw[3] = 0x55;
                           objs[i] = raw + 4;
                           at<unsigned>(objs[i], idOff[sym]) =
                               (unsigned)(i + 1);
                           if (sym == 2)
                               at<void*>(objs[i], 0) =
                                   fab.bytes(64);
                           if (sym == 3) {
                               unsigned char* state =
                                   fab.bytes(0x100);
                               at<void*>(state, 0) =
                                   reinterpret_cast<void*>(
                                       &rec_destroy);
                               at<void*>(objs[i], 0xF0) = state;
                           }
                           at<void*>(entries, i * 16 + 8) = objs[i];
                       }
                       at<void*>(dev, mapOff[sym]) = entries;
                       at<int>(dev, mapOff[sym] + 8) =
                           mode == 0 ? 0 : mode == 4 ? -2 : 3;
                       // thunk global di-seed in-place
                       int* lock = static_cast<int*>(
                           thunkLock.p[side]);
                       for (int i = 0; i < 5; ++i) lock[i] = 0;
                       if (mode == 3) lock[3] = 1; // contended
                       *static_cast<unsigned*>(thunkSize.p[side]) =
                           8;
                       int* tarr = fab.obj<int>(8);
                       for (int i = 0; i < 8; ++i) tarr[i] = 1;
                       *static_cast<void**>(thunkArray.p[side]) =
                           tarr;
                       if (mode == 1) {
                           g_pre.mutateMode = 910;
                           g_mutateHook = [&](int) {
                               at<int>(dev, mapOff[sym] + 8) = 2;
                           };
                       }
                       if (mode == 2) {
                           g_pre.mutateMode = 911;
                           g_mutateHook = [&](int) {
                               at<void*>(entries, 16 + 8) =
                                   objs[2];
                           };
                       }
                       if (mode == 3) {
                           g_pre.mutateMode = 940;
                           g_mutateHook = [&](int) {
                               lock[3] = 0;
                               tarr[1] = 9;
                           };
                       }
                       callClaimVoid([&] {
                           reinterpret_cast<FnCinfo>(
                               fns[sym][side])(dev);
                       });
                       std::string vals;
                       for (int i = 0; i < 3; ++i)
                           vals += ptrTag(at<void*>(
                                       entries, i * 16 + 8)) +
                                   ",";
                       out(std::string("call ") + names[sym] +
                           " values=" + vals +
                           " size=" +
                           num(at<int>(dev, mapOff[sym] + 8)) +
                           " thunkLock=" + num(lock[0]) + "," +
                           num(lock[1]) + "," + num(lock[2]) +
                           "," + num(lock[3]) + "," + num(lock[4]) +
                           " thunkSize=" +
                           num(*static_cast<unsigned*>(
                               thunkSize.p[side])) +
                           " thunkArray=" +
                           hashBytes(reinterpret_cast<
                                         unsigned char*>(tarr),
                                     32) +
                           " objHash=" +
                           hashNorm(objs[0], 0x100));
                   });
        }
    }
    // reentransi di free untuk ReleaseALEffects
    script(c, {"mutasi(mode=912)", "free("}, {},
           "ReleaseALEffects reentransi", [&](int side) {
               Fab fab{side, 0};
               unsigned char* dev = fab.bytes(0x16220);
               unsigned char* entries = fab.bytes(4 * 16);
               for (int i = 0; i < 3; ++i) {
                   unsigned char* obj = fab.bytes(0x100);
                   at<unsigned>(obj, 0xD8) = (unsigned)(i + 1);
                   at<void*>(entries, i * 16 + 8) = obj;
               }
               at<void*>(dev, 0x90) = entries;
               at<int>(dev, 0x98) = 3;
               int* lock = static_cast<int*>(thunkLock.p[side]);
               for (int i = 0; i < 5; ++i) lock[i] = 0;
               *static_cast<unsigned*>(thunkSize.p[side]) = 8;
               int* tarr = fab.obj<int>(8);
               for (int i = 0; i < 8; ++i) tarr[i] = 1;
               *static_cast<void**>(thunkArray.p[side]) = tarr;
               g_pre.mutateMode = 912;
               g_mutateHook = [&](int) {
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fns[0][side])(
                           dev);
                   });
               };
               callClaimVoid([&] {
                   reinterpret_cast<FnCinfo>(fns[0][side])(dev);
               });
               out("call ReleaseALEffects reentransi thunkArray=" +
                   hashBytes(
                       reinterpret_cast<unsigned char*>(tarr), 32));
           });
}

DT_TEST(batch, batch_openal_thread_backend, "UnlockLists",
        "alcGetThreadContext", "StartThread", "StopThread",
        "null_stop_playback", "android_start_playback",
        "android_stop_playback", "FreeHrtfs") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    GlobalGuard guard;
    void *oUnlock, *rUnlock, *oGetCtx, *rGetCtx, *oStart,
        *rStart, *oStop, *rStop, *oNullStop, *rNullStop,
        *oAndStart, *rAndStart, *oAndStop, *rAndStop, *oFreeH,
        *rFreeH, *oStarter, *rStarter, *oThreadFn, *rThreadFn;
    bool ok = true;
    ok &= claimFn(c, "UnlockLists", 0x2FA33C, oUnlock, rUnlock);
    ok &= claimFn(c, "alcGetThreadContext", 0x2FCE24, oGetCtx,
                  rGetCtx);
    ok &= claimFn(c, "StartThread", 0x3051F0, oStart, rStart);
    ok &= claimFn(c, "StopThread", 0x3052E0, oStop, rStop);
    ok &= claimFn(c, "null_stop_playback", 0x319E4C, oNullStop,
                  rNullStop);
    ok &= claimFn(c, "android_start_playback", 0x31A380,
                  oAndStart, rAndStart);
    ok &= claimFn(c, "android_stop_playback", 0x31A3C0, oAndStop,
                  rAndStop);
    ok &= claimFn(c, "FreeHrtfs", 0x315B38, oFreeH, rFreeH);
    oStarter = c.origFn("StarterFunc");
    rStarter = c.revFn("StarterFunc");
    oThreadFn = c.origFn("thread_function");
    rThreadFn = c.revFn("thread_function");
    c.check(oStarter && rStarter && oThreadFn && rThreadFn,
            "identitas StarterFunc/thread_function");
    if (!ok || !oStarter || !rStarter || !oThreadFn ||
        !rThreadFn)
        return;
    registerNamed(oStarter, rStarter, "StarterFunc");
    registerNamed(oThreadFn, rThreadFn, "thread_function");
    ok &= patchSink(c, sides, oStart, rStart, {"malloc"},
                    reinterpret_cast<void*>(&rec_malloc), true,
                    true, "batch malloc GOT thread");
    ok &= patchSink(c, sides, oStart, rStart, {"free"},
                    reinterpret_cast<void*>(&rec_free), true, true,
                    "batch free GOT thread");
    ok &= patchSink(c, sides, oStart, rStart, {"pthread_create"},
                    reinterpret_cast<void*>(&rec_pthread_create),
                    true, true, "batch pthread_create GOT");
    ok &= patchSink(c, sides, oStop, rStop, {"pthread_join"},
                    reinterpret_cast<void*>(&rec_pthread_join),
                    true, true, "batch pthread_join GOT");
    ok &= patchSink(c, sides, oStart, rStart,
                    {"pthread_attr_init"},
                    reinterpret_cast<void*>(&rec_attr_init), true,
                    true, "batch attr_init GOT");
    ok &= patchSink(c, sides, oStart, rStart,
                    {"pthread_attr_setstacksize"},
                    reinterpret_cast<void*>(&rec_attr_setstacksize),
                    true, true, "batch attr_setstacksize GOT");
    ok &= patchSink(c, sides, oStart, rStart,
                    {"pthread_attr_destroy"},
                    reinterpret_cast<void*>(&rec_attr_destroy),
                    true, true, "batch attr_destroy GOT");
    ok &= patchSink(c, sides, oUnlock, rUnlock,
                    {"pthread_mutex_unlock"},
                    reinterpret_cast<void*>(&rec_mutex_unlock),
                    true, true, "batch mutex_unlock GOT");
    // Orig-saja: rev tidak punya slot __assert2
    // (NDEBUG); requireRev=false dinyatakan eksplisit.
    ok &= patchSink(c, sides, oUnlock, rUnlock, {"__assert2"},
                    reinterpret_cast<void*>(&rec_assert2), true,
                    false, "batch assert2 GOT orig-saja");
    ok &= patchSink(c, sides, oGetCtx, rGetCtx,
                    {"pthread_getspecific"},
                    reinterpret_cast<void*>(&rec_getspecific),
                    true, true, "batch getspecific GOT");
    GlobalSlot listLock, localCtx, loadedHrtfs;
    ok &= resolveGlobal(c, 0x8B3F74, {"rev_ListLock"}, 40,
                        "ListLock", listLock, guard);
    ok &= resolveGlobal(c, 0x8B3F70, {"rev_LocalContext"}, 4,
                        "LocalContext", localCtx, guard);
    ok &= resolveGlobal(
        c, 0x8B4640, {"rev__ZN12_GLOBAL__N_19gHrtfListE"}, 8,
        "LoadedHrtfs/gHrtfList", loadedHrtfs, guard);
    if (!ok) return;
    void* fnUnlock[2] = {oUnlock, rUnlock};
    void* fnGetCtx[2] = {oGetCtx, rGetCtx};
    void* fnStart[2] = {oStart, rStart};
    void* fnStop[2] = {oStop, rStop};
    void* fnNullStop[2] = {oNullStop, rNullStop};
    void* fnAndStart[2] = {oAndStart, rAndStart};
    void* fnAndStop[2] = {oAndStop, rAndStop};
    void* fnFreeH[2] = {oFreeH, rFreeH};

    // A/B UnlockLists hanya jalur ret==0: jalur assert
    // gagal tidak sebanding (orig __assert2/abort vs
    // rev NDEBUG diam), dicek per sisi sesudah loop ini.
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"pthread_mutex_unlock(fn:ListLock)=0"},
               {"__assert2"}, "UnlockLists", [&, mode](int side) {
                   g_pre.mutexUnlockRet = 0;
                   if (mode == 1) {
                       g_pre.mutateMode = 980;
                       g_mutateHook = [&](int) {
                           callClaimVoid([&] {
                               reinterpret_cast<void (*)()>(
                                   fnUnlock[side])();
                           });
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<void (*)()>(
                           fnUnlock[side])();
                   });
                   if (mode == 2)
                       callClaimVoid([&] {
                           reinterpret_cast<void (*)()>(
                               fnUnlock[side])();
                       });
                   out("call UnlockLists");
               });
    }
    // Jalur assert gagal, per sisi, dinyatakan eksplisit:
    // orig memanggil __assert2 (direkam, expr saja),
    // rev tidak (assert ter-compile-out). Ini divergensi
    // flag build, bukan klaim A/B UnlockLists.
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        g_mutateHook = nullptr;
        g_inClaim = false;
        g_inRecorder = false;
        resetSide(side);
        g_pre.mutexUnlockRet = 5;
        callClaimVoid([&] {
            reinterpret_cast<void (*)()>(fnUnlock[side])();
        });
        bool sawAssert = false;
        for (const std::string& line : g_out)
            if (line.find("__assert2") != std::string::npos)
                sawAssert = true;
        c.check(side == 0 ? sawAssert : !sawAssert,
                side == 0
                    ? "UnlockLists assert orig __assert2"
                    : "UnlockLists assert rev NDEBUG diam");
    }
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"pthread_getspecific(key=4242)"}, {},
               "alcGetThreadContext", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* ctx = fab.bytes(64);
                   *static_cast<unsigned*>(localCtx.p[side]) =
                       4242;
                   g_pre.getspecificRet =
                       mode == 0 ? nullptr : (void*)ctx;
                   if (mode == 2) {
                       g_pre.mutateMode = 983;
                       g_mutateHook = [&](int) {
                           *static_cast<unsigned*>(
                               localCtx.p[side]) = 99;
                       };
                   }
                   void* r = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fnGetCtx[side])();
                   });
                   out("call alcGetThreadContext ret=" + ptrTag(r) +
                       " key=" +
                       num(*static_cast<unsigned*>(
                           localCtx.p[side])));
                   void* r2 = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fnGetCtx[side])();
                   });
                   out("call2 alcGetThreadContext ret=" +
                       ptrTag(r2));
               });
    }
    // StartThread
    for (int mode = 0; mode < 6; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "malloc(n=32)=NULL",
                               "call StartThread ret=NULL"}
               : mode == 5 ? std::vector<std::string>{
                                 "pthread_create", "StarterFunc"}
                           : std::vector<std::string>{
                                 "call StartThread"},
               mode == 0 ? std::vector<std::string>{
                               "pthread_attr_init"}
                         : std::vector<std::string>{},
               "StartThread", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* arg = fab.bytes(64);
                   if (mode == 0) g_pre.mallocNullAt = 0;
                   if (mode == 1) g_pre.attrInitRet = 3;
                   if (mode == 2) g_pre.attrSetRet = 4;
                   if (mode == 3) g_pre.pthreadCreateRet[0] = 11;
                   if (mode == 4) {
                       g_pre.mutateMode = 950;
                       g_mutateHook = [&](int) {
                           // ubah arg di heap thread struct
                           unsigned char* t =
                               g_heap[side];
                           at<void*>(t, 8) = arg;
                       };
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 900;
                       g_mutateHook = [&](int) {
                           using Fn = void* (*)(void*, void*);
                           void* inner = callClaim([&] {
                               return reinterpret_cast<Fn>(
                                   fnStart[side])(
                                   reinterpret_cast<void*>(
                                       &rec_user_func),
                                   arg);
                           });
                           out("inner StartThread ret=" +
                               ptrTag(inner));
                       };
                   }
                   using Fn = void* (*)(void*, void*);
                   void* r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnStart[side])(
                           reinterpret_cast<void*>(&rec_user_func),
                           arg);
                   });
                   out("call StartThread ret=" + ptrTag(r) +
                       (r ? " structHash=" + hashNorm(r, 32) +
                                " func=" +
                                ptrTag(at<void*>(r, 0)) +
                                " arg=" + ptrTag(at<void*>(r, 8)) +
                                " thread=" +
                                hex32((uint32_t)at<uint64_t>(r, 24))
                          : ""));
               });
    }
    // StopThread
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"pthread_join", "free(", "call StopThread"}, {},
               "StopThread", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* t = fab.bytes(32);
                   at<int>(t, 16) = 42;
                   at<uint64_t>(t, 24) = 0xABC123;
                   g_pre.pthreadJoinRet = mode == 1 ? 9 : 0;
                   if (mode == 2) {
                       g_pre.mutateMode = 960;
                       g_mutateHook = [&](int) {
                           at<int>(t, 16) = 77;
                       };
                   }
                   int r = callClaim([&] {
                       return reinterpret_cast<int (*)(void*)>(
                           fnStop[side])(t);
                   });
                   out("call StopThread ret=" + num(r));
               });
    }
    // null_stop_playback / android start/stop
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call null_stop_playback"}
                         : std::vector<std::string>{
                               "pthread_join", "free("},
               mode == 0 ? std::vector<std::string>{
                               "pthread_join"}
                         : std::vector<std::string>{},
               "null_stop_playback", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* dev = fab.bytes(0x16220);
                   unsigned char* extra = fab.bytes(64);
                   unsigned char* thread = fab.bytes(32);
                   at<void*>(dev, 0x16200) = extra;
                   at<int>(extra, 0) = 5;
                   at<void*>(extra, 8) =
                       mode == 0 ? nullptr : (void*)thread;
                   at<uint64_t>(thread, 24) = 0xDEF456;
                   if (mode == 2) {
                       g_pre.mutateMode = 961;
                       g_mutateHook = [&](int) {
                           at<int>(extra, 0) = 9;
                           at<void*>(extra, 8) = fab.bytes(32);
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnNullStop[side])(
                           dev);
                   });
                   out("call null_stop_playback killNow=" +
                       num(at<int>(extra, 0)) +
                       " thread=" + ptrTag(at<void*>(extra, 8)));
               });
    }
    for (int mode = 0; mode < 3; ++mode) {
        script(c, {"pthread_create", "thread_function",
                   "call android_start_playback ret=1"},
               {}, "android_start_playback",
               [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* dev = fab.bytes(0x16220);
                   unsigned char* extra = fab.bytes(64);
                   at<void*>(dev, 0x16200) = extra;
                   at<int>(extra, 8) = 0;
                   g_pre.pthreadCreateRet[0] =
                       mode == 1 ? 13 : 0;
                   if (mode == 2) {
                       g_pre.mutateMode = 951;
                       g_mutateHook = [&](int) {
                           at<int>(extra, 8) = 9;
                       };
                   }
                   int r = callClaim([&] {
                       return reinterpret_cast<int (*)(void*)>(
                           fnAndStart[side])(dev);
                   });
                   out("call android_start_playback ret=" + num(r) +
                       " running=" + num(at<int>(extra, 8)) +
                       " thread=" +
                       hex32((uint32_t)at<uint64_t>(extra, 0)));
               });
    }
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call android_stop_playback"}
                         : std::vector<std::string>{
                               "pthread_join"},
               mode == 0 ? std::vector<std::string>{
                               "pthread_join"}
                         : std::vector<std::string>{},
               "android_stop_playback", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* dev = fab.bytes(0x16220);
                   unsigned char* extra = fab.bytes(64);
                   at<void*>(dev, 0x16200) = extra;
                   at<uint64_t>(extra, 0) = 0x123ABC;
                   at<int>(extra, 8) = mode == 0 ? 0 : 1;
                   if (mode == 2) {
                       g_pre.mutateMode = 960;
                       g_mutateHook = [&](int) {
                           at<int>(extra, 8) = 1;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<FnCinfo>(fnAndStop[side])(
                           dev);
                   });
                   out("call android_stop_playback running=" +
                       num(at<int>(extra, 8)));
               });
    }
    // FreeHrtfs
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call FreeHrtfs head=NULL"}
                         : std::vector<std::string>{"free("},
               mode == 0 ? std::vector<std::string>{"free("}
                         : std::vector<std::string>{},
               "FreeHrtfs", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* nodes[2] = {fab.bytes(0x38),
                                              fab.bytes(0x38)};
                   for (int i = 0; i < 2; ++i) {
                       at<void*>(nodes[i], 0x10) = fab.bytes(16);
                       at<void*>(nodes[i], 0x18) = fab.bytes(16);
                       at<void*>(nodes[i], 0x20) = fab.bytes(16);
                       at<void*>(nodes[i], 0x28) = fab.bytes(16);
                       at<void*>(nodes[i], 0x30) =
                           i == 0 ? (void*)nodes[1] : nullptr;
                   }
                   *static_cast<void**>(loadedHrtfs.p[side]) =
                       mode == 0 ? nullptr
                       : mode == 1 ? (void*)nodes[1]
                                   : (void*)nodes[0];
                   if (mode == 1)
                       at<void*>(nodes[1], 0x30) = nullptr;
                   if (mode == 3) {
                       // head dibaca ulang tiap iterasi:
                       // mutasi head=NULL di free pertama
                       // menghentikan loop sesudah node0.
                       g_pre.mutateMode = 910;
                       g_mutateHook = [&](int) {
                           *static_cast<void**>(
                               loadedHrtfs.p[side]) = nullptr;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<void (*)()>(
                           fnFreeH[side])();
                   });
                   out("call FreeHrtfs head=" +
                       ptrTag(*static_cast<void**>(
                           loadedHrtfs.p[side])));
               });
    }
}

DT_TEST(batch, batch_openal_jni_print, "al_print",
        "android_JNI_OnLoad", "OpenAL_Android_Init",
        "alcGetJavaVM", "JNI_OnUnload") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    GlobalGuard guard;
    void *oPrint, *rPrint, *oOnLoad, *rOnLoad, *oInit, *rInit,
        *oGetVm, *rGetVm, *oOnUnload, *rOnUnload;
    bool ok = true;
    ok &= claimFn(c, "al_print", 0x2F9044, oPrint, rPrint);
    ok &= claimFn(c, "android_JNI_OnLoad", 0x3136A0, oOnLoad,
                  rOnLoad);
    ok &= claimFn(c, "OpenAL_Android_Init", 0x3136E4, oInit,
                  rInit);
    ok &= claimFn(c, "alcGetJavaVM", 0x313728, oGetVm, rGetVm);
    ok &= claimFn(c, "JNI_OnUnload", 0x313778, oOnUnload,
                  rOnUnload);
    if (!ok) return;
    ok &= patchSink(c, sides, oPrint, rPrint, {"snprintf"},
                    reinterpret_cast<void*>(&rec_snprintf), true,
                    true, "batch snprintf GOT");
    ok &= patchSink(c, sides, oPrint, rPrint, {"vsnprintf"},
                    reinterpret_cast<void*>(&rec_vsnprintf), true,
                    true, "batch vsnprintf GOT");
    ok &= patchSink(c, sides, oPrint, rPrint, {"fputs"},
                    reinterpret_cast<void*>(&rec_fputs), true,
                    true, "batch fputs GOT");
    ok &= patchSink(c, sides, oPrint, rPrint, {"fflush"},
                    reinterpret_cast<void*>(&rec_fflush), true,
                    true, "batch fflush GOT");
    ok &= patchSink(c, sides, oPrint, rPrint,
                    {"__android_log_print"},
                    reinterpret_cast<void*>(&rec_android_log),
                    true, true, "batch android_log GOT print");
    ok &= patchSink(c, sides, oInit, rInit, {"GetJavaVM"},
                    reinterpret_cast<void*>(&rec_getJavaVM), true,
                    true, "batch GetJavaVM GOT");
    GlobalSlot logFile, javaVm, apportable;
    ok &= resolveGlobal(
        c, 0xD3DE70, {"rev__ZN5gtasa3lib6openal7LogFileE"}, 8,
        "LogFile", logFile, guard);
    ok &= resolveGlobal(c, 0x8B4620,
                        {"rev__ZN12_GLOBAL__N_17gJavaVME"}, 8,
                        "javaVM/gJavaVM", javaVm, guard);
    ok &= resolveGlobal(c, 0xD3DE58, {"rev_L37AndroidCb"}, 24,
                        "apportableOpenALFuncs/L37AndroidCb",
                        apportable, guard);
    if (!ok) return;
    void* fnPrint[2] = {oPrint, rPrint};
    void* fnOnLoad[2] = {oOnLoad, rOnLoad};
    void* fnInit[2] = {oInit, rInit};
    void* fnGetVm[2] = {oGetVm, rGetVm};
    void* fnOnUnload[2] = {oOnUnload, rOnUnload};
    auto seedCb = [&](int side, bool present) {
        unsigned char* cb =
            static_cast<unsigned char*>(apportable.p[side]);
        std::memset(cb, 0, 24);
        if (present)
            at<void*>(cb, 16) =
                reinterpret_cast<void*>(&rec_setJavaVM);
    };

    // al_print
    for (int mode = 0; mode < 6; ++mode) {
        script(c,
               mode == 1 || mode == 2
                   ? std::vector<std::string>{"fputs(",
                                              "__android_log_print"}
                   : std::vector<std::string>{"snprintf(",
                                              "vsnprintf(",
                                              "fputs("},
               mode == 1 || mode == 2
                   ? std::vector<std::string>{"vsnprintf("}
                   : std::vector<std::string>{},
               "al_print", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* file = fab.bytes(64);
                   unsigned char* file2 = fab.bytes(64);
                   *static_cast<void**>(logFile.p[side]) = file;
                   if (mode == 1) g_pre.snprintfRet = 0;
                   if (mode == 2) g_pre.snprintfRet = 256;
                   if (mode == 3) g_pre.snprintfRet = 10;
                   if (mode == 4) {
                       g_pre.mutateMode = 990;
                       g_mutateHook = [&](int) {
                           *static_cast<void**>(
                               logFile.p[side]) = file2;
                       };
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 994;
                       g_mutateHook = [&](int) {
                           using Fn = void (*)(const char*,
                                               const char*,
                                               const char*, ...);
                           callClaimVoid([&] {
                               reinterpret_cast<Fn>(
                                   fnPrint[side])(
                                   "(II)", "inner", "x=%d", 3);
                           });
                       };
                   }
                   using Fn = void (*)(const char*, const char*,
                                       const char*, ...);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnPrint[side])(
                           "(EE)", "FuncName", "nilai %s %d %u\n",
                           "abc", -7, 42u);
                   });
                   out("call al_print logFile=" +
                       ptrTag(*static_cast<void**>(
                           logFile.p[side])));
               });
    }
    // android_JNI_OnLoad
    for (int mode = 0; mode < 4; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb setJavaVM",
                               "call android_JNI_OnLoad ret=65540"}
                         : std::vector<std::string>{
                               "call android_JNI_OnLoad"},
               mode == 1 ? std::vector<std::string>{"setJavaVM"}
                         : std::vector<std::string>{},
               "android_JNI_OnLoad", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* vm = fab.bytes(64);
                   unsigned char* vm2 = fab.bytes(64);
                   seedCb(side, mode != 1);
                   *static_cast<void**>(javaVm.p[side]) = vm2;
                   if (mode == 2) {
                       g_pre.mutateMode = 520;
                       g_mutateHook = [&](int) {
                           *static_cast<void**>(
                               javaVm.p[side]) = vm2;
                       };
                   }
                   if (mode == 3) {
                       g_pre.mutateMode = 521;
                       g_mutateHook = [&](int) {
                           using Fn = int (*)(void*, void*);
                           int inner = callClaim([&] {
                               return reinterpret_cast<Fn>(
                                   fnOnLoad[side])(vm2, nullptr);
                           });
                           out("inner android_JNI_OnLoad ret=" +
                               num(inner));
                       };
                   }
                   using Fn = int (*)(void*, void*);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnOnLoad[side])(
                           vm, nullptr);
                   });
                   out("call android_JNI_OnLoad ret=" + num(r) +
                       " javaVM=" +
                       ptrTag(*static_cast<void**>(
                           javaVm.p[side])));
               });
    }
    // OpenAL_Android_Init
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "GetJavaVM()=", "cb setJavaVM"}
                         : std::vector<std::string>{
                               "call OpenAL_Android_Init"},
               mode == 1 ? std::vector<std::string>{"setJavaVM"}
                         : std::vector<std::string>{},
               "OpenAL_Android_Init", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* vm = fab.bytes(64);
                   unsigned char* vm2 = fab.bytes(64);
                   seedCb(side, mode != 1);
                   g_getJavaVmRet[side] = vm;
                   *static_cast<void**>(javaVm.p[side]) = nullptr;
                   if (mode == 2) {
                       g_pre.mutateMode = 520;
                       g_mutateHook = [&](int) {
                           *static_cast<void**>(
                               javaVm.p[side]) = vm2;
                       };
                   }
                   callClaimVoid([&] {
                       reinterpret_cast<void (*)()>(
                           fnInit[side])();
                   });
                   out("call OpenAL_Android_Init javaVM=" +
                       ptrTag(*static_cast<void**>(
                           javaVm.p[side])));
               });
    }
    // alcGetJavaVM
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call alcGetJavaVM"}
                         : std::vector<std::string>{
                               "GetJavaVM()=", "cb setJavaVM"},
               mode == 0 ? std::vector<std::string>{
                               "GetJavaVM()="}
                         : std::vector<std::string>{},
               "alcGetJavaVM", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* vm = fab.bytes(64);
                   unsigned char* vm2 = fab.bytes(64);
                   seedCb(side, true);
                   g_getJavaVmRet[side] = vm;
                   *static_cast<void**>(javaVm.p[side]) =
                       mode == 0 ? (void*)vm2 : nullptr;
                   if (mode == 2) {
                       g_pre.mutateMode = 998;
                       g_mutateHook = [&](int) {
                           g_getJavaVmRet[side] = vm2;
                       };
                   }
                   void* r = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fnGetVm[side])();
                   });
                   out("call alcGetJavaVM ret=" + ptrTag(r) +
                       " javaVM=" +
                       ptrTag(*static_cast<void**>(
                           javaVm.p[side])));
               });
    }
    // JNI_OnUnload
    for (int mode = 0; mode < 3; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "cb setJavaVM(vm=NULL)"}
                         : std::vector<std::string>{
                               "call JNI_OnUnload"},
               mode == 1 ? std::vector<std::string>{"setJavaVM"}
                         : std::vector<std::string>{},
               "JNI_OnUnload", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* vm = fab.bytes(64);
                   seedCb(side, mode != 1);
                   *static_cast<void**>(javaVm.p[side]) = vm;
                   if (mode == 2) {
                       g_pre.mutateMode = 520;
                       g_mutateHook = [&](int) {
                           *static_cast<void**>(
                               javaVm.p[side]) = nullptr;
                       };
                   }
                   using Fn = void (*)(void*, void*);
                   callClaimVoid([&] {
                       reinterpret_cast<Fn>(fnOnUnload[side])(
                           vm, nullptr);
                   });
                   out("call JNI_OnUnload javaVM=" +
                       ptrTag(*static_cast<void**>(
                           javaVm.p[side])));
               });
    }
}

DT_TEST(batch, batch_nv, "_Z7GetThizv", "_Z10AND_GetObjv",
        "GetJavaVM", "_ZL13scanForEventsP12NVEventQueue",
        "_Z22NVThreadSpawnJNIThreadPlPK14pthread_attr_tPKcPFPvS5_ES5_") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    GlobalGuard guard;
    void *oThiz, *rThiz, *oObj, *rObj, *oVm, *rVm, *oScan,
        *rScan, *oSpawn, *rSpawn, *oProc, *rProc;
    bool ok = true;
    ok &= claimFn(c, "_Z7GetThizv", 0x31DFF0, oThiz, rThiz);
    ok &= claimFn(c, "_Z10AND_GetObjv", 0x332688, oObj, rObj);
    ok &= claimFn(c, "GetJavaVM", 0x327EA0, oVm, rVm);
    ok &= claimFn(c, "_ZL13scanForEventsP12NVEventQueue",
                  0x327C70, oScan, rScan);
    ok &= claimFn(
        c, "_Z22NVThreadSpawnJNIThreadPlPK14pthread_attr_tPKcPFPvS5_ES5_",
        0x321D4C, oSpawn, rSpawn);
    oProc = c.origFn("_ZL17NVThreadSpawnProcPv");
    rProc = c.revFn("_ZL17NVThreadSpawnProcPv");
    c.check(oProc && rProc, "identitas NVThreadSpawnProc");
    if (!ok || !oProc || !rProc) return;
    registerNamed(oProc, rProc, "NVThreadSpawnProc");
    ok &= patchSink(c, sides, oScan, rScan,
                    {"__android_log_print"},
                    reinterpret_cast<void*>(&rec_android_log),
                    true, true, "batch android_log GOT nv");
    ok &= patchSink(c, sides, oSpawn, rSpawn, {"malloc"},
                    reinterpret_cast<void*>(&rec_malloc), true,
                    true, "batch malloc GOT nv");
    ok &= patchSink(c, sides, oSpawn, rSpawn, {"free"},
                    reinterpret_cast<void*>(&rec_free), true, true,
                    "batch free GOT nv");
    ok &= patchSink(c, sides, oSpawn, rSpawn, {"strncpy"},
                    reinterpret_cast<void*>(&rec_strncpy), true,
                    true, "batch strncpy GOT nv");
    ok &= patchSink(c, sides, oSpawn, rSpawn, {"pthread_create"},
                    reinterpret_cast<void*>(&rec_pthread_create),
                    true, true, "batch pthread_create GOT nv");
    GlobalSlot thiz, globalVm, queue;
    ok &= resolveGlobal(
        c, 0x8B60C0,
        {"rev__ZN12_GLOBAL__N_118s_event_globalThizE",
         "rev__ZL18s_event_globalThiz"},
        8, "s_event_globalThiz", thiz, guard);
    ok &= resolveGlobal(c, 0x8B79D0, {"rev_globalVM"}, 8,
                        "globalVM", globalVm, guard);
    ok &= resolveGlobal(
        c, 0x8B6108,
        {"rev__ZN12_GLOBAL__N_112s_eventQueueE",
         "rev__ZL12s_eventQueue"},
        0xA8 + 256 * 0x18, "s_eventQueue", queue, guard);
    if (!ok) return;
    void* fnThiz[2] = {oThiz, rThiz};
    void* fnObj[2] = {oObj, rObj};
    void* fnVm[2] = {oVm, rVm};
    void* fnScan[2] = {oScan, rScan};
    void* fnSpawn[2] = {oSpawn, rSpawn};

    for (int sym = 0; sym < 2; ++sym) {
        const char* name = sym == 0 ? "GetThiz" : "AND_GetObj";
        script(c, {std::string("call ") + name}, {}, name,
               [&, sym, name](int side) {
                   Fab fab{side, 0};
                   unsigned char* a = fab.bytes(64);
                   unsigned char* b = fab.bytes(64);
                   void** fns = sym == 0 ? fnThiz : fnObj;
                   *static_cast<void**>(thiz.p[side]) = a;
                   void* r1 = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fns[side])();
                   });
                   *static_cast<void**>(thiz.p[side]) = b;
                   void* r2 = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fns[side])();
                   });
                   *static_cast<void**>(thiz.p[side]) = nullptr;
                   void* r3 = callClaim([&] {
                       return reinterpret_cast<void* (*)()>(
                           fns[side])();
                   });
                   out(std::string("call ") + name +
                       " ret=" + ptrTag(r1) + "," + ptrTag(r2) +
                       "," + ptrTag(r3));
               });
    }
    script(c, {"call GetJavaVM ret="}, {}, "GetJavaVM",
           [&](int side) {
               Fab fab{side, 0};
               unsigned char* a = fab.bytes(64);
               *static_cast<void**>(globalVm.p[side]) = a;
               void* r1 = callClaim([&] {
                   return reinterpret_cast<void* (*)()>(
                       fnVm[side])();
               });
               *static_cast<void**>(globalVm.p[side]) = nullptr;
               void* r2 = callClaim([&] {
                   return reinterpret_cast<void* (*)()>(
                       fnVm[side])();
               });
               out("call GetJavaVM ret=" + ptrTag(r1) + "," +
                   ptrTag(r2));
           });
    // scanForEvents: parameter diabaikan, global queue
    for (int mode = 0; mode < 6; ++mode) {
        script(c,
               mode == 2 ? std::vector<std::string>{
                               "event matched",
                               "call scanForEvents ret=1"}
                         : std::vector<std::string>{
                               "call scanForEvents"},
               mode == 1 ? std::vector<std::string>{
                               "examining event"}
                         : std::vector<std::string>{},
               "scanForEvents", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* q =
                       static_cast<unsigned char*>(queue.p[side]);
                   std::memset(q, 0, 0xA8 + 256 * 0x18);
                   int* wait = fab.obj<int>(4);
                   wait[0] = 7;
                   wait[1] = 8;
                   wait[2] = 1;
                   at<void*>(q, 0x98) = wait;
                   at<int>(q, 0xA0) = mode == 4 ? 0 : 2;
                   at<int>(q, 0x00) = mode == 1 ? 5 : 8;
                   at<int>(q, 0x04) = mode == 5 ? 254 : 5;
                   if (mode == 5) at<int>(q, 0x00) = 1;
                   // events stride 0x18, m_type +0
                   at<int>(q, 0xA8 + 5 * 0x18) = 1;
                   at<int>(q, 0xA8 + 6 * 0x18) = 2;
                   at<int>(q, 0xA8 + 7 * 0x18) =
                       mode == 2 ? 8 : 3;
                   at<int>(q, 0xA8 + 254 * 0x18) = 4;
                   at<int>(q, 0xA8 + 255 * 0x18) = 7;
                   at<int>(q, 0xA8 + 0 * 0x18) = 9;
                   if (mode == 3) {
                       g_pre.mutateMode = 996;
                       g_mutateHook = [&](int) {
                           at<int>(q, 0xA0) = 1;
                           wait[0] = 1;
                       };
                   }
                   if (mode == 4) {
                       // wait count 0: tidak ada match,
                       // lalu reentransi lewat log
                       g_pre.mutateMode = 997;
                       g_mutateHook = [&](int) {
                           int inner = callClaim([&] {
                               return reinterpret_cast<
                                          int (*)(void*)>(
                                          fnScan[side])(
                                          nullptr) &
                                      0xFF;
                           });
                           out("inner scanForEvents ret=" +
                               num(inner));
                       };
                   }
                   unsigned char* dummy = fab.bytes(64);
                   int r = callClaim([&] {
                       return reinterpret_cast<int (*)(void*)>(
                                  fnScan[side])(dummy) &
                              0xFF;
                   });
                   out("call scanForEvents ret=" + num(r) +
                       " head=" + num(at<int>(q, 4)) +
                       " next=" + num(at<int>(q, 0)) +
                       " waitCount=" + num(at<int>(q, 0xA0)));
               });
    }
    // NVThreadSpawnJNIThread
    for (int mode = 0; mode < 6; ++mode) {
        script(c,
               mode == 0 ? std::vector<std::string>{
                               "call NVThreadSpawnJNIThread ret=-1"}
               : mode == 3 ? std::vector<std::string>{
                                 "pthread_create", "free("}
                           : std::vector<std::string>{
                                 "pthread_create",
                                 "NVThreadSpawnProc"},
               mode == 0 ? std::vector<std::string>{"malloc("}
                         : std::vector<std::string>{},
               "NVThreadSpawnJNIThread", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* data = fab.bytes(64);
                   unsigned char* attr = fab.bytes(56);
                   uint64_t thread = 0;
                   const char* name =
                       mode == 2
                           ? "nama-thread-yang-sangat-panjang-"
                             "sekali-123456789"
                           : "worker";
                   if (mode == 3) g_pre.pthreadCreateRet[0] = 17;
                   if (mode == 4) {
                       g_pre.mutateMode = 922;
                       g_mutateHook = [&](int) {
                           // nama di heap args sesudah
                           // strncpy: ubah byte pertama
                           g_heap[side][16] = 'X';
                       };
                   }
                   if (mode == 5) {
                       g_pre.mutateMode = 900;
                       g_mutateHook = [&](int) {
                           using Fn = int (*)(void*, const void*,
                                              const char*, void*,
                                              void*);
                           int inner = callClaim([&] {
                               return reinterpret_cast<Fn>(
                                   fnSpawn[side])(
                                   &thread, nullptr, "inner",
                                   reinterpret_cast<void*>(
                                       &rec_user_func),
                                   data);
                           });
                           out("inner NVThreadSpawnJNIThread ret=" +
                               num(inner));
                       };
                   }
                   using Fn = int (*)(void*, const void*,
                                      const char*, void*, void*);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnSpawn[side])(
                           &thread,
                           mode == 1 ? (const void*)attr
                                     : nullptr,
                           name,
                           mode == 0
                               ? nullptr
                               : reinterpret_cast<void*>(
                                     &rec_user_func),
                           data);
                   });
                   out("call NVThreadSpawnJNIThread ret=" + num(r) +
                       " thread=" + hex32((uint32_t)thread) +
                       " heapHash=" +
                       hashNorm(g_heap[side], 0x60));
               });
    }
}

DT_TEST(batch, batch_mpg123, "INT123_init_layer12",
        "III_get_scale_factors_1", "III_get_scale_factors_2",
        "bc_add") {
    using namespace batchlib;
    g_named.clear();
    Sides sides;
    GlobalGuard guard;
    void *oInit, *rInit, *oSf1, *rSf1, *oSf2, *rSf2, *oBc,
        *rBc;
    bool ok = true;
    ok &= claimFn(c, "INT123_init_layer12", 0x2D501C, oInit,
                  rInit);
    ok &= claimFn(c, "III_get_scale_factors_1", 0x2D99B0, oSf1,
                  rSf1);
    ok &= claimFn(c, "III_get_scale_factors_2", 0x2D97D8, oSf2,
                  rSf2);
    ok &= claimFn(c, "bc_add", 0x2E26C4, oBc, rBc);
    if (!ok) return;
    ok &= patchSink(c, sides, oBc, rBc, {"malloc"},
                    reinterpret_cast<void*>(&rec_malloc), true,
                    true, "batch malloc GOT mpg");
    ok &= patchSink(c, sides, oBc, rBc, {"free"},
                    reinterpret_cast<void*>(&rec_free), true, true,
                    "batch free GOT mpg");
    ok &= patchSink(c, sides, oBc, rBc, {"memcpy"},
                    reinterpret_cast<void*>(&rec_memcpy), true,
                    true, "batch memcpy GOT mpg");
    GlobalSlot grp3, grp5, grp9, nSlen, iSlen;
    ok &= resolveGlobal(c, 0x89B360,
                        {"rev__ZN12_GLOBAL__N_18grp_3tabE"},
                        96 * 4, "grp_3tab", grp3, guard);
    ok &= resolveGlobal(c, 0x89B4E0,
                        {"rev__ZN12_GLOBAL__N_18grp_5tabE"},
                        384 * 4, "grp_5tab", grp5, guard);
    ok &= resolveGlobal(c, 0x89BAE0,
                        {"rev__ZN12_GLOBAL__N_18grp_9tabE"},
                        3072 * 4, "grp_9tab", grp9, guard);
    ok &= resolveGlobal(c, 0x8B3638,
                        {"rev__ZN12_GLOBAL__N_17n_slen2E"},
                        512 * 4, "n_slen2", nSlen, guard);
    ok &= resolveGlobal(c, 0x8B3238,
                        {"rev__ZN12_GLOBAL__N_17i_slen2E"},
                        256 * 4, "i_slen2", iSlen, guard);
    if (!ok) return;
    void* fnInit[2] = {oInit, rInit};
    void* fnSf1[2] = {oSf1, rSf1};
    void* fnSf2[2] = {oSf2, rSf2};
    void* fnBc[2] = {oBc, rBc};

    script(c, {"call INT123_init_layer12"}, {},
           "INT123_init_layer12", [&](int side) {
               auto poison = [&](GlobalSlot& g, int seed) {
                   int* p = static_cast<int*>(g.p[side]);
                   for (size_t i = 0; i < g.size / 4; ++i)
                       p[i] = 1000 + seed + (int)i;
               };
               poison(grp3, 1);
               poison(grp5, 2);
               poison(grp9, 3);
               callClaimVoid([&] {
                   reinterpret_cast<void (*)()>(fnInit[side])();
               });
               out("call INT123_init_layer12 grp3=" +
                   hashBytes(static_cast<unsigned char*>(grp3.p[side]),
                             grp3.size) +
                   " grp5=" +
                   hashBytes(static_cast<unsigned char*>(grp5.p[side]),
                             grp5.size) +
                   " grp9=" +
                   hashBytes(static_cast<unsigned char*>(grp9.p[side]),
                             grp9.size));
               callClaimVoid([&] {
                   reinterpret_cast<void (*)()>(fnInit[side])();
               });
               out("call2 INT123_init_layer12 grp9=" +
                   hashBytes(static_cast<unsigned char*>(grp9.p[side]),
                             grp9.size));
           });
    // III_get_scale_factors_1: sweep parameter
    for (int mode = 0; mode < 8; ++mode) {
        script(c, {"call III_get_scale_factors_1"}, {},
               "III_get_scale_factors_1", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* fr = fab.bytes(0x94C8);
                   unsigned char* stream = fab.bytes(256);
                   for (int i = 0; i < 256; ++i)
                       stream[i] =
                           (unsigned char)((i * 73 + 19) & 0xFF);
                   at<int>(fr, 0x94B0) = mode % 3;
                   at<void*>(fr, 0x94B8) = stream;
                   at<uint64_t>(fr, 0x94C0) = 0xDEAD;
                   int* scf = fab.obj<int>(40);
                   for (int i = 0; i < 40; ++i) scf[i] = -77;
                   unsigned char* gr = fab.bytes(128);
                   at<int>(gr, 0) = mode == 4 ? -1
                                    : mode == 5 ? 0xF
                                                : 0;
                   at<unsigned>(gr, 12) =
                       (unsigned)(mode * 2 % 16);
                   at<unsigned>(gr, 16) = mode >= 6 ? 2 : 0;
                   at<unsigned>(gr, 20) = mode == 7 ? 1 : 0;
                   using Fn = int (*)(void*, int*, void*, int,
                                      int);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnSf1[side])(
                           fr, scf, gr, 0, 0);
                   });
                   std::string scfs;
                   for (int i = 0; i < 40; ++i)
                       scfs += num(scf[i]) + ",";
                   out("call III_get_scale_factors_1 ret=" +
                       num(r) + " scf=" + scfs +
                       " bitindex=" + num(at<int>(fr, 0x94B0)) +
                       " wordOff=" +
                       num((long long)(static_cast<unsigned char*>(
                                           at<void*>(fr, 0x94B8)) -
                                       stream)) +
                       " ultmp=" +
                       num((long long)at<uint64_t>(fr, 0x94C0)));
               });
    }
    // III_get_scale_factors_2
    for (int mode = 0; mode < 6; ++mode) {
        script(c, {"call III_get_scale_factors_2"}, {},
               "III_get_scale_factors_2", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* fr = fab.bytes(0x94C8);
                   unsigned char* stream = fab.bytes(256);
                   for (int i = 0; i < 256; ++i)
                       stream[i] =
                           (unsigned char)((i * 41 + 7) & 0xFF);
                   at<int>(fr, 0x94B0) = 1;
                   at<void*>(fr, 0x94B8) = stream;
                   int* scf = fab.obj<int>(40);
                   for (int i = 0; i < 40; ++i) scf[i] = -55;
                   unsigned char* gr = fab.bytes(128);
                   at<unsigned>(gr, 12) = (unsigned)(mode * 37);
                   at<unsigned>(gr, 16) = mode >= 4 ? 2 : 0;
                   at<unsigned>(gr, 20) = mode == 5 ? 1 : 0;
                   at<unsigned>(gr, 64) = 9; // preflag awal
                   // tabel slen di-seed nilai skrip sama
                   unsigned* nt =
                       static_cast<unsigned*>(nSlen.p[side]);
                   unsigned* it =
                       static_cast<unsigned*>(iSlen.p[side]);
                   for (int i = 0; i < 512; ++i)
                       nt[i] = (unsigned)((i % 8) |
                                          ((i % 5) << 3) |
                                          ((i % 3) << 6) |
                                          ((i % 6) << 12) |
                                          (i % 2 ? 1u << 15 : 0));
                   for (int i = 0; i < 256; ++i)
                       it[i] = (unsigned)(((i + 1) % 8) |
                                          ((i % 4) << 3) |
                                          ((i % 6) << 6) |
                                          ((i % 6) << 12));
                   using Fn = int (*)(void*, int*, void*, int);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnSf2[side])(
                           fr, scf, gr, mode % 2);
                   });
                   std::string scfs;
                   for (int i = 0; i < 40; ++i)
                       scfs += num(scf[i]) + ",";
                   out("call III_get_scale_factors_2 ret=" +
                       num(r) + " scf=" + scfs +
                       " preflag=" + num(at<unsigned>(gr, 64)) +
                       " bitindex=" + num(at<int>(fr, 0x94B0)) +
                       " wordOff=" +
                       num((long long)(static_cast<unsigned char*>(
                                           at<void*>(fr, 0x94B8)) -
                                       stream)));
               });
    }
    // bc_add
    for (int mode = 0; mode < 8; ++mode) {
        script(c,
               mode == 4 ? std::vector<std::string>{
                               "call bc_add ret=-2"}
               : mode == 5 ? std::vector<std::string>{
                                 "call bc_add ret=-3", "free("}
                           : std::vector<std::string>{
                                 "call bc_add"},
               mode == 0 ? std::vector<std::string>{"malloc("}
                         : std::vector<std::string>{},
               "bc_add", [&, mode](int side) {
                   Fab fab{side, 0};
                   unsigned char* bc = fab.bytes(48);
                   unsigned char* buf = fab.bytes(8192);
                   for (int i = 0; i < 8192; ++i)
                       buf[i] = (unsigned char)((i * 13 + 1) & 0xFF);
                   unsigned char* last = fab.bytes(32);
                   unsigned char* lastData = fab.bytes(4096);
                   at<void*>(last, 0) = lastData;
                   at<int64_t>(last, 8) = 4000;
                   at<int64_t>(last, 16) = 4096;
                   at<void*>(last, 24) = nullptr;
                   if (mode == 0 || mode == 1 || mode == 7) {
                       at<void*>(bc, 0) = last;
                       at<void*>(bc, 8) = last;
                       at<int64_t>(bc, 16) = 4000;
                   }
                   if (mode == 6) {
                       at<void*>(bc, 0) = last;
                       at<void*>(bc, 8) = nullptr;
                       at<int64_t>(bc, 16) = 4000;
                   }
                   if (mode == 4) g_pre.mallocNullAt = 0;
                   if (mode == 5) g_pre.mallocNullAt = 1;
                   if (mode == 7) {
                       g_pre.mutateMode = 920;
                       g_mutateHook = [&](int) {
                           at<int64_t>(bc, 16) = 1;
                       };
                   }
                   int64_t size = mode == 0 ? 50
                                  : mode == 1 ? 200
                                  : mode == 2 ? 5000
                                  : mode == 3 ? 0
                                              : 100;
                   using Fn = int (*)(void*, const unsigned char*,
                                      int64_t);
                   int r = callClaim([&] {
                       return reinterpret_cast<Fn>(fnBc[side])(
                           bc, buf, size);
                   });
                   out("call bc_add ret=" + num(r) +
                       " first=" + ptrTag(at<void*>(bc, 0)) +
                       " last=" + ptrTag(at<void*>(bc, 8)) +
                       " size=" + num(at<int64_t>(bc, 16)) +
                       " lastSize=" +
                       (at<void*>(bc, 8)
                            ? num(at<int64_t>(at<void*>(bc, 8), 8))
                            : std::string("NULL")) +
                       " lastAlloc=" +
                       (at<void*>(bc, 8)
                            ? num(at<int64_t>(at<void*>(bc, 8), 16))
                            : std::string("NULL")) +
                       " lastNext=" +
                       (at<void*>(bc, 8)
                            ? ptrTag(at<void*>(at<void*>(bc, 8),
                                               24))
                            : std::string("NULL")) +
                       " heapHash=" +
                       hashNorm(g_heap[side], 0x2000) +
                       " lastDataHash=" +
                       hashBytes(lastData, 4096));
               });
    }
}
