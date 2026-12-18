// Batch25 S6c: case DIAGNOSTIK time-rand TANPA KLAIM.
// Basis: proposals/batch24/remaining-queue.md S6 urutan (c),
// proposals/batch19/time-rand-integrate.md "Langkah
// berikutnya", desain+risiko proposals/batch17/
// time-rand-recorder.md. Header: native/time_rand.h
// (dt::timerand, batch19, sampai file ini belum ada case
// yang memakainya).
//
// Kedua case di file ini sengaja TANPA daftar simbol klaim:
// lulus/gagal/crash di perangkat TIDAK menaikkan verified
// apa pun (apply_verified hanya menaikkan simbol yang
// terdaftar di makro case; di sini nol). SendTelemetry
// dipanggil hanya sebagai pemicu gettimeofday 2x yang sudah
// teramati (source/game/HUD/Telemetry.cpp quirk), bukan
// sebagai klaim atas fungsi itu -- klaimnya tetap milik
// case hud_wave15 yang sudah ada.
//
// Yang dibuktikan case ini BILA lulus di perangkat
// (BELUM TERBUKTI sampai run itu ada):
//  1. timerand_diag_slots: slot GOT keenam fungsi ada/tidak
//     di kedua DSO (presentMask dicetak ke stderr/logcat
//     lewat fprintf child), Install fail-closed untuk
//     gettimeofday, slot benar-benar menunjuk perekam, dan
//     Restore mengembalikan nilai lama persis. Ini cek
//     prasyarat batch17 butir 3 + bukti mprotect GOT RELRO
//     jalur time_rand.h, terpisah dari wave26.
//  2. timerand_diag_telemetry: SendTelemetry kedua sisi di
//     bawah skenario kAdvance16ms dan kJump menghasilkan
//     hitungan gettimeofday 2/2, Compare() perekam sama
//     antar sisi per skenario, log sink sama antar sisi,
//     dan hash perekam BEDA antar skenario (sensitivitas:
//     delta 16ms vs 0 pada panggilan kedua terlihat di
//     nilai kembali perekam). Output fungsi sendiri
//     diekspektasikan SAMA antar skenario karena
//     SendTelemetry hanya membaca tv_sec panggilan kedua
//     (tv_usec dibuang, base skenario tepat di batas detik,
//     +16ms tidak menyeberang detik) -- kesamaan output itu
//     bukan bukti jalur tak ter-patch; hash perekam yang
//     membedakannya. Bila hash sama antar skenario, jalur
//     gettimeofday target TIDAK melewati slot yang
//     di-patch (atau perekam tidak terpanggil) dan klaim
//     masa depan lewat modul ini dilarang sampai sebabnya
//     dijelaskan (batch17 integrasi butir 2).
//
// Fail-closed di mana-mana: simbol/global/slot sink hilang
// = check gagal berlabel, target TIDAK dipanggil, tidak
// ada lulus parsial. Sink TelemetryDataSend/Flush +
// OS_SystemGetBuildinfo di-patch GOT kedua DSO ke perekam
// adapter; slot sink absen di satu sisi = abort sebelum
// panggilan (sink asli tidak boleh jalan: bisa menyentuh
// jaringan/file). Global firstStartTime/DailyUse/
// TimeInBackground/strforjson di-seed identik kedua sisi
// dan dipulihkan sesudahnya; fork child per case (loader)
// membatasi sisa efek.
//
// Batas yang tetap berlaku (batch17 risiko): hanya slot
// PLT DT_JMPREL yang tertutup; adapter ikut terintersep
// selama jendela patch (file ini tidak memanggil keenam
// fungsi di dalam jendela; perekam sink menulis buffer
// tetap tanpa alokasi/snprintf); errno/clockid tak
// dimodelkan; satu thread. Lulus diagnostik ini BUKAN
// izin klaim: klaim per target tetap butuh >=2 skenario
// maju + notes "waktu+rand skrip GOT" (batch17 butir 3-4).
#define _GNU_SOURCE 1
#include "../framework.h"
#include "../time_rand.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace batch25timerand {

using namespace dt::timerand;

// Target pemicu saja (tanpa klaim): gettimeofday 2x.
constexpr const char* kTarget = "_ZN9Telemetry13SendTelemetryEv";

// --- Perekam sink (buffer tetap, tanpa alokasi) -------------
// Dipanggil dari dalam jendela patch: tidak boleh memanggil
// keenam fungsi waktu/rand, termasuk lewat alokasi/snprintf.
char g_sinkLog[4096];
int g_sinkLen = 0;
bool g_sinkOverflow = false;

void sinkAppend(const char* s) {
    if (!s) s = "(null)";
    while (*s) {
        if (g_sinkLen < (int)sizeof(g_sinkLog) - 1)
            g_sinkLog[g_sinkLen++] = *s;
        else
            g_sinkOverflow = true;
        ++s;
    }
    g_sinkLog[g_sinkLen] = '\0';
}
void sinkReset() {
    g_sinkLen = 0;
    g_sinkLog[0] = '\0';
    g_sinkOverflow = false;
}
void rec_TelemetryDataSend(const char* key, const char* value) {
    sinkAppend("Send(");
    sinkAppend(key);
    sinkAppend("=");
    sinkAppend(value);
    sinkAppend(");");
}
void rec_TelemetryDataFlush() { sinkAppend("Flush();"); }
const char* rec_OS_SystemGetBuildinfo(int index) {
    // Urutan panggilan ikut tercatat (0,0,1,2 teramati).
    sinkAppend(index == 0   ? "Info(0);"
               : index == 1 ? "Info(1);"
               : index == 2 ? "Info(2);"
                            : "Info(?);");
    return index == 0 ? "info0" : index == 1 ? "info1" : "info2";
}

// --- GOT patch sink (pola minimal beach/wave113) ------------
// time_rand.h hanya mem-patch keenam fungsi waktu/rand;
// sink target butuh patch sendiri. JMPREL+RELA, alamat
// dinormalisasi (d_ptr bisa vaddr atau sudah ter-relokasi).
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

// Patch satu sink di satu DSO; nama rev_ dicoba juga di sisi
// rev (pola beach). Return jumlah slot ditemukan.
int patchSink(void* anchorFn, const char* mangled, void* recorder,
              bool revSide, std::vector<GotPatch>& patches) {
    int found = 0;
    auto tryName = [&](const char* name) {
        for (void** slot : findGotSlots(anchorFn, name)) {
            ++found;
            bool dup = false;
            for (auto& p : patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            patches.emplace_back();
            if (!patches.back().apply(slot, recorder)) found = -1;
        }
    };
    if (revSide) {
        char revName[128];
        std::snprintf(revName, sizeof revName, "rev_%s", mangled);
        tryName(revName);
    }
    if (found >= 0) tryName(mangled);
    return found;
}

struct Global {
    unsigned char* ptr[2] = {nullptr, nullptr}; // orig, rev
    size_t n = 0;
    unsigned char saved[2][5120];
    bool savedOk = false;
    void save() {
        for (int i = 0; i < 2; ++i)
            std::memcpy(saved[i], ptr[i], n);
        savedOk = true;
    }
    void restore() {
        if (!savedOk) return;
        for (int i = 0; i < 2; ++i)
            std::memcpy(ptr[i], saved[i], n);
        savedOk = false;
    }
};

bool resolveGlobal(dt::Ctx& c, const char* mangled, size_t n,
                   Global& g, const char* label) {
    g.ptr[0] = static_cast<unsigned char*>(c.origFn(mangled));
    g.ptr[1] = static_cast<unsigned char*>(c.revFn(mangled));
    g.n = n;
    bool ok = g.ptr[0] && g.ptr[1];
    c.check(ok, label);
    return ok;
}

// Seed identik kedua sisi. firstStartTime dipilih agar
// days=5 pada base skenario (1700000000 detik): count=6,
// avgUse=(10+..+60)/6=35, avgBg=(100+..+600)/6=350, jadi
// string sink yang diekspektasikan diketahui persis dan
// seed yang tidak sampai ke satu sisi langsung terlihat.
void seedGlobals(Global& first, Global& daily, Global& bg,
                 Global& json) {
    const int64_t firstMs = 1700000000LL * 1000 - 5LL * 86400000LL;
    for (int side = 0; side < 2; ++side) {
        std::memcpy(first.ptr[side], &firstMs, 8);
        for (int i = 0; i < 30; ++i) {
            int32_t u = i < 6 ? (i + 1) * 10 : 777;
            int32_t b = i < 6 ? (i + 1) * 100 : 888;
            std::memcpy(daily.ptr[side] + i * 4, &u, 4);
            std::memcpy(bg.ptr[side] + i * 4, &b, 4);
        }
        std::memset(json.ptr[side], 0, json.n);
    }
}

} // namespace batch25timerand

// Diagnostik 1: slot + Install/Restore kedua DSO, tanpa
// memanggil target. expectMask hanya gettimeofday (satu-
// satunya yang wajib untuk diagnostik 2); slot lain yang
// ada tetap di-patch+direkam presentMask-nya, absennya
// dicatat bukan digagalkan -- expectMask realistis per
// target adalah keputusan klaim masa depan (batch17-3).
DT_TEST(batch25, timerand_diag_slots) {
    using namespace batch25timerand;
    void* anchor[2] = {c.origFn(kTarget), c.revFn(kTarget)};
    c.check(anchor[0] != nullptr, "timerand diag anchor orig ada");
    c.check(anchor[1] != nullptr, "timerand diag anchor rev ada");
    if (!anchor[0] || !anchor[1]) return;
    const char* sideName[2] = {"orig", "rev"};
    for (int side = 0; side < 2; ++side) {
        GotSet got;
        bool installed =
            got.Install(anchor[side], 1u << kGettimeofday);
        char label[128];
        std::snprintf(label, sizeof label,
                      "timerand diag Install %s (mask=0x%x)",
                      sideName[side], got.presentMask);
        c.check(installed, label);
        std::fprintf(stderr,
                     "timerand_diag_slots %s presentMask=0x%x "
                     "(bit: clock_gettime=%d gettimeofday=%d "
                     "time=%d clock=%d rand=%d srand=%d)\n",
                     sideName[side], got.presentMask,
                     !!(got.presentMask & (1u << kClockGettime)),
                     !!(got.presentMask & (1u << kGettimeofday)),
                     !!(got.presentMask & (1u << kTime)),
                     !!(got.presentMask & (1u << kClock)),
                     !!(got.presentMask & (1u << kRand)),
                     !!(got.presentMask & (1u << kSrand)));
        if (!installed) continue;
        // Slot yang ada wajib menunjuk perekam persis.
        for (int k = 0; k < kKindCount; ++k) {
            if (!got.slot[k]) continue;
            std::snprintf(label, sizeof label,
                          "timerand diag slot %s %s=perekam",
                          sideName[side], kNames[k]);
            c.check(*got.slot[k] == RecorderPtr(k), label);
        }
        got.Restore();
        for (int k = 0; k < kKindCount; ++k) {
            if (!got.slot[k]) continue;
            std::snprintf(label, sizeof label,
                          "timerand diag Restore %s %s=nilai lama",
                          sideName[side], kNames[k]);
            c.check(*got.slot[k] == got.old[k], label);
        }
    }
}

// Diagnostik 2: SendTelemetry A/B di bawah kAdvance16ms +
// kJump. Tanpa klaim; yang diuji jalur perekamnya.
DT_TEST(batch25, timerand_diag_telemetry) {
    using namespace batch25timerand;
    void* anchor[2] = {c.origFn(kTarget), c.revFn(kTarget)};
    c.check(anchor[0] != nullptr, "timerand diag anchor orig ada");
    c.check(anchor[1] != nullptr, "timerand diag anchor rev ada");
    if (!anchor[0] || !anchor[1]) return;

    Global first, daily, bg, json;
    bool globalsOk =
        resolveGlobal(c, "_Z14firstStartTime", 8, first,
                      "timerand diag global firstStartTime") &&
        resolveGlobal(c, "_Z8DailyUse", 30 * 4, daily,
                      "timerand diag global DailyUse") &&
        resolveGlobal(c, "_Z16TimeInBackground", 30 * 4, bg,
                      "timerand diag global TimeInBackground") &&
        resolveGlobal(c, "_Z10strforjson", 5120, json,
                      "timerand diag global strforjson");
    if (!globalsOk) return;
    first.save();
    daily.save();
    bg.save();
    json.save();

    // Sink GOT kedua DSO dulu, fail-closed sebelum panggilan.
    std::vector<GotPatch> sinkPatches;
    struct SinkSpec {
        const char* mangled;
        void* recorder;
        const char* label;
    };
    const SinkSpec sinks[] = {
        {"_Z17TelemetryDataSendPKcS0_",
         reinterpret_cast<void*>(&rec_TelemetryDataSend),
         "TelemetryDataSend"},
        {"_Z18TelemetryDataFlushv",
         reinterpret_cast<void*>(&rec_TelemetryDataFlush),
         "TelemetryDataFlush"},
        {"_Z21OS_SystemGetBuildinfoi",
         reinterpret_cast<void*>(&rec_OS_SystemGetBuildinfo),
         "OS_SystemGetBuildinfo"},
    };
    bool sinksOk = true;
    for (int side = 0; side < 2; ++side) {
        for (const auto& s : sinks) {
            int found = patchSink(anchor[side], s.mangled,
                                  s.recorder, side == 1,
                                  sinkPatches);
            char label[128];
            std::snprintf(label, sizeof label,
                          "timerand diag slot sink %s %s",
                          side ? "rev" : "orig", s.label);
            c.check(found >= 1, label);
            if (found < 1) sinksOk = false;
        }
    }

    GotSet got[2];
    bool gotOk = sinksOk;
    if (sinksOk) {
        for (int side = 0; side < 2; ++side) {
            bool installed =
                got[side].Install(anchor[side], 1u << kGettimeofday);
            char label[128];
            std::snprintf(label, sizeof label,
                          "timerand diag Install %s (mask=0x%x)",
                          side ? "rev" : "orig",
                          got[side].presentMask);
            c.check(installed, label);
            if (!installed) gotOk = false;
        }
    }

    if (gotOk) {
        const Scenario* scenarios[2] = {&kAdvance16ms, &kJump};
        const char* scName[2] = {"kAdvance16ms", "kJump"};
        uint64_t hashByScenario[2] = {0, 0};
        // Log sink ekspektasi persis dari seed di atas.
        const char* wantLog =
            "Send(usage={\"u\":35,\"i\":350});"
            "Info(0);Info(0);Info(1);Info(2);"
            "Send(device={\"and_info0_info1_info2\"});"
            "Flush();";
        for (int sc = 0; sc < 2; ++sc) {
            SideResult result[2];
            char sinkLog[2][4096];
            char jsonAfter[2][128];
            for (int side = 0; side < 2; ++side) {
                seedGlobals(first, daily, bg, json);
                sinkReset();
                // Jendela sesempit panggilan target: di antara
                // BeginSide/EndSide adapter tidak memanggil
                // apa pun selain target (sink = buffer tetap).
                BeginSide(*scenarios[sc]);
                // Member function: beri this dummy persis ABI
                // (badan teramati tidak membaca member, tapi
                // x0 sampah tidak boleh jadi variabel bebas).
                static unsigned char dummyThis[256] = {};
                reinterpret_cast<void (*)(void*)>(anchor[side])(
                    dummyThis);
                result[side] = EndSide();
                std::snprintf(sinkLog[side], sizeof sinkLog[side],
                              "%s", g_sinkLog);
                std::snprintf(jsonAfter[side],
                              sizeof jsonAfter[side], "%s",
                              reinterpret_cast<const char*>(
                                  json.ptr[side]));
                c.check(!g_sinkOverflow,
                        "timerand diag log sink tidak overflow");
            }
            char label[160];
            std::snprintf(label, sizeof label,
                          "timerand diag %s gettimeofday 2/2",
                          scName[sc]);
            c.check(result[0].counts[kGettimeofday] == 2 &&
                        result[1].counts[kGettimeofday] == 2,
                    label);
            std::snprintf(label, sizeof label,
                          "timerand diag %s total panggilan=2",
                          scName[sc]);
            c.check(result[0].total == 2 && result[1].total == 2,
                    label);
            int badKind = -1;
            bool same = Compare(result[0], result[1], &badKind);
            std::snprintf(label, sizeof label,
                          "timerand diag %s Compare perekam "
                          "(badKind=%d)",
                          scName[sc], badKind);
            c.check(same, label);
            std::snprintf(label, sizeof label,
                          "timerand diag %s log sink sama antar "
                          "sisi",
                          scName[sc]);
            c.check(std::strcmp(sinkLog[0], sinkLog[1]) == 0, label);
            std::snprintf(label, sizeof label,
                          "timerand diag %s log sink = ekspektasi "
                          "seed",
                          scName[sc]);
            c.check(std::strcmp(sinkLog[0], wantLog) == 0, label);
            std::snprintf(label, sizeof label,
                          "timerand diag %s strforjson akhir sama",
                          scName[sc]);
            c.check(std::strcmp(jsonAfter[0], jsonAfter[1]) == 0,
                    label);
            hashByScenario[sc] = result[0].hash;
            std::fprintf(stderr,
                         "timerand_diag_telemetry %s "
                         "counts[gettimeofday]=%d/%d total=%d/%d "
                         "stray=%d/%d hash=%016llx/%016llx\n",
                         scName[sc],
                         result[0].counts[kGettimeofday],
                         result[1].counts[kGettimeofday],
                         result[0].total, result[1].total,
                         result[0].stray, result[1].stray,
                         (unsigned long long)result[0].hash,
                         (unsigned long long)result[1].hash);
        }
        // Sensitivitas: delta panggilan kedua 16ms vs 0 wajib
        // terlihat di hash perekam walau output fungsi sama
        // (tv_sec saja yang dibaca target).
        c.check(hashByScenario[0] != hashByScenario[1],
                "timerand diag sensitivitas hash kAdvance16ms "
                "!= kJump");
    }

    got[0].Restore();
    got[1].Restore();
    for (auto& p : sinkPatches) p.restore();
    first.restore();
    daily.restore();
    bg.restore();
    json.restore();
}
