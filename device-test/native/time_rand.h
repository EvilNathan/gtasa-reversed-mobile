// Perekam GOT generik waktu+rand deterministik (header-only).
//
// Diintegrasikan batch19 dari draft batch17
// (proposals/batch17/time-rand-recorder-draft.cpp + desain/risiko
// di proposals/batch17/time-rand-recorder.md). Basis: infra-cd
// batch14 §3 (pembekuan waktu + rand deterministik) + mekanisme
// GOT patch wave26/wave37 (DT_JMPREL -> mprotect RW di fork child
// -> perekam -> pulihkan nilai lama, halaman dibiarkan RW di
// child yang akan _exit).
//
// BELUM ADA case yang memakai header ini dan TIDAK ADA klaim
// verified dari integrasi ini. BELUM TERBUKTI di perangkat:
// prasyarat run wave26 (bukti mprotect GOT RELRO + parse ELF
// in-memory di perangkat) dan cek slot impor kedua DSO di
// time-rand-recorder.md tetap berlaku sebelum case pertama
// didaftarkan/diklaim. Adapter masa depan: #include
// "../time_rand.h" dari native/tests/ (link libdtrev sudah
// -ldl); perubahan header ini memicu recompile adapter lewat
// cek stale build_apk.sh.
//
// Yang digeneralisasi dari perekam ad-hoc yang sudah ada:
//  - batch3 rec_Rand/rec_Srand: rand preset per urutan, tapi
//    dimask 0x7FFF (rentang RAND_MAX bionic 2^31-1, jadi nilai
//    besar tak pernah teruji) dan srand hanya dicatat, tidak
//    mengubah urutan berikutnya.
//  - wave70 rec_ClockGettime: preset sec tetap + nsec=999,
//    satu fungsi saja, tanpa hitungan per sisi yang bisa
//    dibandingkan generik.
// Modul ini: keenam fungsi berbagi SATU garis waktu virtual +
// SATU urutan PRNG skrip per sisi; tiap panggilan dihitung per
// jenis + di-hash berurutan (jenis+argumen+nilai kembali), jadi
// beda jumlah/urutan/argumen antar sisi = beda hasil banding,
// bukan disamakan diam-diam. State `inline` variable C++17 =
// satu instans di libdtrev walau header di-include banyak TU;
// perekam `extern "C" inline` agar header-only tanpa definisi
// ganda saat link (simbol tr_* tetap local via exports.map).
//
// Aturan pakai (adapter masa depan):
//  1. Install() kedua DSO (orig: fn apa pun di libGTASA.so;
//     rev: fn apa pun di libdtrev.so) dengan expectMask fungsi
//     yang menurut disasm/import memang dipakai target. Slot
//     yang ada tapi tak diharapkan TETAP di-patch+direkam
//     (jalur tak ter-patch = kebocoran nondeterminisme);
//     slot yang diharapkan tapi tidak ada = Install gagal
//     (fail-closed), patch parsial dipulihkan.
//  2. BeginSide(skenario) -> panggil sisi orig -> EndSide().
//     Ulangi skenario yang sama persis untuk rev. Jendela
//     patch sesempit mungkin: kode adapter sendiri di
//     libdtrev.so ikut terintersep GOT-nya, jadi adapter tidak
//     boleh memanggil time/rand di dalam jendela.
//  3. Compare(orig, rev) wajib true DAN hasil fungsi/efek
//     memori dibandingkan seperti biasa; perekam saja bukan
//     bukti. Minimal 2 skenario (mis. kAdvance16ms + kJump)
//     per klaim — jam beku saja menyembunyikan cabang delta.
//  4. Restore() kedua DSO sesudahnya (fork child per case,
//     pola loader existing).
//
// Selftest host (satu TU saja, dari root repo):
//   echo '#include "device-test/native/time_rand.h"' |
//     g++ -std=c++17 -Wall -Wextra -DDT_TIMERAND_SELFTEST
//       -x c++ - -ldl -o /tmp/tr && /tmp/tr
#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 // dladdr (host glibc); include header ini
#endif                // sebelum <dlfcn.h> bila di host
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <sys/mman.h>
#include <unistd.h>

namespace dt::timerand {

// Urutan tetap; bit mask = 1u << kind.
enum Kind : int {
    kClockGettime = 0,
    kGettimeofday = 1,
    kTime = 2,
    kClock = 3,
    kRand = 4,
    kSrand = 5,
    kKindCount = 6,
};
inline constexpr const char* kNames[kKindCount] = {
    "clock_gettime", "gettimeofday", "time",
    "clock",         "rand",         "srand",
};

// ABI arm64 bionic = host LP64: time_t/clock_t/suseconds_t
// 64-bit. Struct sendiri agar draft tak bergantung header libc
// target; static_assert menjaga asumsi itu eksplisit.
struct TrTimespec { int64_t tv_sec; long tv_nsec; };
struct TrTimeval { int64_t tv_sec; long tv_usec; };
static_assert(sizeof(TrTimespec) == 16 && sizeof(TrTimeval) == 16,
              "asumsi LP64 arm64/host");

// Skenario skrip. Delta diterapkan SESUDAH panggilan waktu
// ke-i (panggilan pertama mengembalikan base persis); delta
// terakhir berulang. Satu garis waktu untuk semua fungsi
// waktu: urutan campur (mis. gettimeofday 2x berurutan ala
// Telemetry) ikut menentukan nilai, seperti jam asli.
struct Scenario {
    int64_t baseNs;          // ns epoch panggilan pertama
    int64_t monoOffsetNs;    // CLOCK_MONOTONIC = garis - offset
    const int64_t* deltasNs; // per panggilan waktu
    int nDeltas;
    uint64_t randSeed;       // seed PRNG awal tiap sisi
};
inline constexpr int64_t kMs = 1000000LL;
inline constexpr int64_t kDeltasFrozen[] = {0};
inline constexpr int64_t kDeltas16ms[] = {16 * kMs};
inline constexpr int64_t kDeltasJump[] = {
    0, 16 * kMs, 16 * kMs, 5000 * kMs, 16 * kMs, 250 * kMs};
// 2023-11-14T22:13:20Z; mono mulai ~1 jam sesudah boot.
inline constexpr Scenario kFrozen = {1700000000LL * 1000000000LL,
                                     1699996400LL * 1000000000LL,
                                     kDeltasFrozen, 1, 0x5EED1234ull};
inline constexpr Scenario kAdvance16ms = {kFrozen.baseNs,
                                          kFrozen.monoOffsetNs,
                                          kDeltas16ms, 1,
                                          0x5EED1234ull};
inline constexpr Scenario kJump = {kFrozen.baseNs, kFrozen.monoOffsetNs,
                                   kDeltasJump, 6, 0x5EED9876ull};

struct Entry {
    int kind = -1;
    int64_t arg = 0;  // clockid / seed srand / tz!=null
    int64_t ret = 0;  // ns / nilai rand / detik time / clock
};
inline constexpr int kLogCap = 512;

struct SideResult {
    int counts[kKindCount] = {};
    int total = 0;
    int stray = 0;      // panggilan saat tak ada sisi aktif
    bool logOverflow = false;
    uint64_t hash = 1469598103934665603ull; // FNV-1a urutan
    Entry log[kLogCap];
    int nLog = 0;
};

struct State {
    const Scenario* sc = nullptr;
    bool active = false;
    int64_t nowNs = 0;
    int timeCalls = 0;
    uint64_t rng = 1;
    SideResult cur;
};
inline State g; // satu instans per DSO (inline var C++17)

inline void HashMix(uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        g.cur.hash ^= (v >> (i * 8)) & 0xFF;
        g.cur.hash *= 1099511628211ull;
    }
}
inline void Record(int kind, int64_t arg, int64_t ret) {
    if (!g.active) { ++g.cur.stray; return; }
    ++g.cur.counts[kind];
    ++g.cur.total;
    HashMix((uint64_t)(kind + 1));
    HashMix((uint64_t)arg);
    HashMix((uint64_t)ret);
    if (g.cur.nLog < kLogCap)
        g.cur.log[g.cur.nLog++] = Entry{kind, arg, ret};
    else
        g.cur.logOverflow = true;
}
// Nilai garis waktu saat ini lalu majukan skrip.
inline int64_t TickNs() {
    int64_t now = g.nowNs;
    if (g.sc && g.sc->nDeltas > 0) {
        int i = g.timeCalls < g.sc->nDeltas ? g.timeCalls
                                            : g.sc->nDeltas - 1;
        g.nowNs += g.sc->deltasNs[i];
    }
    ++g.timeCalls;
    return now;
}
// xorshift64*: deterministik lintas platform, rentang penuh
// RAND_MAX bionic [0, 2^31-1] (bukan mask 0x7FFF batch3).
inline int NextRand() {
    uint64_t x = g.rng ? g.rng : 0x9E3779B97F4A7C15ull;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    g.rng = x;
    return (int)((x * 0x2545F4914F6CDD1Dull) >> 33); // 31 bit
}
inline void SeedRand(uint64_t seed) {
    // srand(arg) mengubah urutan berikutnya: arg beda antar
    // sisi => urutan rand sesudahnya ikut beda (terdeteksi),
    // bukan hanya tercatat seperti batch3.
    g.rng = seed ^ 0xA0761D6478BD642Full;
    if (!g.rng) g.rng = 0x9E3779B97F4A7C15ull;
    (void)NextRand(); // buang keluaran pertama (seed lemah)
}

inline void BeginSide(const Scenario& sc) {
    g.sc = &sc;
    g.active = true;
    g.nowNs = sc.baseNs;
    g.timeCalls = 0;
    g.cur = SideResult{};
    SeedRand(sc.randSeed);
}
inline SideResult EndSide() {
    g.active = false;
    return g.cur;
}

// --- Perekam (tanda tangan = ABI libc arm64) -----------------
// Tak aktif (di luar jendela sisi): tetap deterministik +
// dihitung stray; TIDAK meneruskan ke fungsi asli karena slot
// lama libdtrev (RTLD_LAZY) bisa menunjuk resolver PLT, bukan
// fungsi. Stray>0 dalam hasil = banding gagal.
extern "C" inline int tr_clock_gettime(int clk, TrTimespec* ts) {
    // CLOCK_REALTIME=0, MONOTONIC=1; lain (BOOTTIME=7,
    // MONOTONIC_RAW=4, ...) diperlakukan sebagai mono dan
    // clockid-nya direkam, jadi beda clockid antar sisi
    // tetap terdeteksi walau nilainya sama-sama skrip.
    int64_t ns = TickNs();
    if (clk != 0 && g.sc) ns -= g.sc->monoOffsetNs;
    if (!ts) { Record(kClockGettime, clk, -1); return -1; }
    ts->tv_sec = ns / 1000000000LL;
    ts->tv_nsec = (long)(ns % 1000000000LL);
    Record(kClockGettime, clk, ns);
    return 0;
}
extern "C" inline int tr_gettimeofday(TrTimeval* tv, void* tz) {
    int64_t ns = TickNs();
    if (tv) {
        tv->tv_sec = ns / 1000000000LL;
        tv->tv_usec = (long)((ns % 1000000000LL) / 1000);
    }
    Record(kGettimeofday, tz ? 1 : 0, ns);
    return 0;
}
extern "C" inline int64_t tr_time(int64_t* t) {
    int64_t sec = TickNs() / 1000000000LL;
    if (t) *t = sec;
    Record(kTime, t ? 1 : 0, sec);
    return sec;
}
extern "C" inline int64_t tr_clock() {
    // CLOCKS_PER_SEC bionic = 1e6; dari garis yang sama
    // (offset mono) agar urutan campur tetap konsisten.
    int64_t ns = TickNs();
    if (g.sc) ns -= g.sc->monoOffsetNs;
    int64_t v = ns / 1000;
    Record(kClock, 0, v);
    return v;
}
extern "C" inline int tr_rand() {
    int v = NextRand();
    Record(kRand, 0, v);
    return v;
}
extern "C" inline void tr_srand(unsigned seed) {
    Record(kSrand, (int64_t)seed, 0);
    SeedRand(seed);
}
inline void* RecorderPtr(int kind) {
    switch (kind) {
    case kClockGettime: return (void*)&tr_clock_gettime;
    case kGettimeofday: return (void*)&tr_gettimeofday;
    case kTime: return (void*)&tr_time;
    case kClock: return (void*)&tr_clock;
    case kRand: return (void*)&tr_rand;
    default: return (void*)&tr_srand;
    }
}

// --- GOT patch satu DSO (pola wave26/wave37) -----------------
struct GotSet {
    void** slot[kKindCount] = {};
    void* old[kKindCount] = {};
    bool patched[kKindCount] = {};
    unsigned presentMask = 0;

    // anyFnInDso: alamat fungsi apa pun di DSO target (dladdr
    // -> base). expectMask: fungsi yang wajib ada slotnya.
    bool Install(void* anyFnInDso, unsigned expectMask) {
        if (!FindSlots(anyFnInDso)) return false;
        if ((presentMask & expectMask) != expectMask)
            return false; // fail-closed: jangan jalan parsial
        long ps = sysconf(_SC_PAGESIZE);
        if (ps <= 0) return false;
        for (int k = 0; k < kKindCount; ++k) {
            if (!slot[k]) continue;
            uintptr_t page = reinterpret_cast<uintptr_t>(slot[k]) &
                             ~(uintptr_t)(ps - 1);
            // +sizeof(void*): slot bisa menyeberang halaman.
            if (mprotect(reinterpret_cast<void*>(page),
                         (size_t)ps + sizeof(void*),
                         PROT_READ | PROT_WRITE) != 0) {
                Restore();
                return false;
            }
            old[k] = *slot[k];
            *slot[k] = RecorderPtr(k);
            patched[k] = true;
        }
        return true;
    }
    void Restore() {
        for (int k = 0; k < kKindCount; ++k)
            if (patched[k] && slot[k]) *slot[k] = old[k];
        // Halaman dibiarkan RW: fork child per case (wave26).
        for (int k = 0; k < kKindCount; ++k) patched[k] = false;
    }

  private:
    // Slot DT_JMPREL per nama; hanya jalur PLT. GLOB_DAT /
    // copy-reloc / pointer fungsi dari dlsym TIDAK tercakup
    // (lihat .md risiko). ELF64 saja (target arm64).
    bool FindSlots(void* fnPtr) {
        Dl_info info{};
        if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
            return false;
        uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
        const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
        if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
            return false;
        const Elf64_Dyn* dyn = nullptr;
        for (int i = 0; i < eh->e_phnum; ++i) {
            const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
                base + eh->e_phoff + i * eh->e_phentsize);
            if (ph->p_type == PT_DYNAMIC)
                dyn = reinterpret_cast<const Elf64_Dyn*>(
                    base + ph->p_vaddr);
        }
        if (!dyn) return false;
        uintptr_t jmprel = 0, symtab = 0, strtab = 0;
        size_t pltrelsz = 0;
        for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
            if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
            if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
            if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
            if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
        }
        if (!jmprel || !symtab || !strtab) return false;
        presentMask = 0;
        for (int k = 0; k < kKindCount; ++k) slot[k] = nullptr;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(jmprel + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* name =
                reinterpret_cast<const char*>(strtab + s->st_name);
            for (int k = 0; k < kKindCount; ++k)
                if (std::strcmp(name, kNames[k]) == 0) {
                    slot[k] = reinterpret_cast<void**>(
                        base + rel->r_offset);
                    presentMask |= 1u << k;
                }
        }
        return true;
    }
};

// Banding dua sisi: jumlah per jenis + urutan hash + log
// (bila tak overflow) + stray nol. firstBadKind = jenis
// pertama yang jumlahnya beda (-1 bila bukan soal jumlah).
inline bool Compare(const SideResult& a, const SideResult& b,
                    int* firstBadKind = nullptr) {
    if (firstBadKind) *firstBadKind = -1;
    if (a.stray || b.stray) return false;
    for (int k = 0; k < kKindCount; ++k)
        if (a.counts[k] != b.counts[k]) {
            if (firstBadKind) *firstBadKind = k;
            return false;
        }
    if (a.total != b.total || a.hash != b.hash) return false;
    if (a.logOverflow != b.logOverflow) return false;
    if (!a.logOverflow) {
        if (a.nLog != b.nLog) return false;
        for (int i = 0; i < a.nLog; ++i)
            if (a.log[i].kind != b.log[i].kind ||
                a.log[i].arg != b.log[i].arg ||
                a.log[i].ret != b.log[i].ret)
                return false;
    }
    return true;
}

} // namespace dt::timerand

#if defined(DT_TIMERAND_SELFTEST) || defined(BATCH17_TR_SELFTEST)
#include <cstdio>
#include <initializer_list>
int main() {
    using namespace dt::timerand;
    int fails = 0;
    auto expect = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "OK  " : "FAIL", what);
        if (!ok) ++fails;
    };
    // Sisi A vs B urutan identik (termasuk gettimeofday 2x +
    // srand di tengah): harus sama persis di 2 skenario.
    for (const Scenario* sc : {&kAdvance16ms, &kJump}) {
        SideResult r[2];
        for (int side = 0; side < 2; ++side) {
            BeginSide(*sc);
            TrTimespec ts{}; TrTimeval tv{}; int64_t t = 0;
            tr_clock_gettime(1, &ts);
            tr_gettimeofday(&tv, nullptr);
            tr_gettimeofday(&tv, nullptr);
            tr_time(&t);
            (void)tr_clock();
            (void)tr_rand(); (void)tr_rand();
            tr_srand(42);
            (void)tr_rand();
            r[side] = EndSide();
        }
        expect(Compare(r[0], r[1]), "urutan identik 2 sisi");
        expect(r[0].counts[kGettimeofday] == 2 &&
                   r[0].counts[kRand] == 3 &&
                   r[0].counts[kSrand] == 1 && r[0].total == 9,
               "hitungan per jenis");
    }
    // Beda jumlah panggilan = gagal + jenis teridentifikasi.
    {
        BeginSide(kAdvance16ms); (void)tr_rand();
        SideResult a = EndSide();
        BeginSide(kAdvance16ms); (void)tr_rand(); (void)tr_rand();
        SideResult b = EndSide();
        int bad = -1;
        expect(!Compare(a, b, &bad) && bad == kRand,
               "beda jumlah rand terdeteksi");
    }
    // Urutan tertukar (rand sebelum waktu vs sesudah) gagal
    // walau jumlah per jenis sama: hash urutan menangkapnya.
    {
        BeginSide(kAdvance16ms);
        TrTimeval tv{}; tr_gettimeofday(&tv, nullptr); (void)tr_rand();
        SideResult a = EndSide();
        BeginSide(kAdvance16ms);
        (void)tr_rand(); tr_gettimeofday(&tv, nullptr);
        SideResult b = EndSide();
        expect(!Compare(a, b), "urutan tertukar terdeteksi");
    }
    // srand arg beda -> urutan rand berikutnya beda.
    {
        BeginSide(kFrozen); tr_srand(1); int x = tr_rand();
        SideResult a = EndSide();
        BeginSide(kFrozen); tr_srand(2); int y = tr_rand();
        SideResult b = EndSide();
        expect(x != y && !Compare(a, b), "srand arg beda terdeteksi");
    }
    // Jam maju: nilai kedua = pertama + 16ms persis; beku: sama.
    {
        BeginSide(kAdvance16ms);
        TrTimespec a{}, b{};
        tr_clock_gettime(0, &a); tr_clock_gettime(0, &b);
        EndSide();
        expect(b.tv_nsec - a.tv_nsec == 16 * kMs, "delta 16ms persis");
        BeginSide(kFrozen);
        tr_clock_gettime(0, &a); tr_clock_gettime(0, &b);
        EndSide();
        expect(a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec,
               "skenario beku diam");
    }
    // Rand rentang penuh: ada nilai > 0x7FFF dalam 64 tarikan.
    {
        BeginSide(kAdvance16ms);
        bool big = false;
        for (int i = 0; i < 64; ++i) big |= tr_rand() > 0x7FFF;
        EndSide();
        expect(big, "rand melewati 0x7FFF (rentang bionic)");
    }
    std::printf(fails ? "SELFTEST GAGAL %d\n" : "SELFTEST LULUS\n",
                fails);
    return fails ? 1 : 0;
}
#endif
