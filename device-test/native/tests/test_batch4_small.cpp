// Differential A/B batch4 kecil: slice eksklusif
// Tasks+Collision+HUD/UI+Ped+FX, HEAD 937a7a8,
// verified 12.636/18.265, ADB offline saat file
// ditulis. Audit ledger + regex DT_TEST
// gen_includes.py (klaim qualified per baris):
// sisa pool slice ini tepat 13 baris `reversed`
// belum terklaim (Tasks 3, Collision 4, HUD/UI 2,
// Ped 2, FX 2; taksiran tugas +-4/4/3/2/2).
// File ini mengklaim 4 simbol, 4 case, `reversed`,
// tepat 1 baris ledger tiap simbol, belum
// terklaim regex, dipanggil literal (mangled+
// alamat ledger di body case-nya); alamat orig
// dicek base+alamat persis, log sink/state
// memuat tag klaim, model-check hadir/absen
// per skrip.
//
// Klaim (4): D0 trap divergen rev gelombang
// lalu, kini diperbaiki di header kanonis:
// FxPrimBP_c 0x43EA70, CTaskSimple 0x5D74FC,
// CTaskComplexEnterCar 0x5FD8E8,
// CTaskSimpleGoTo 0x6316D8. Badan orig keempatnya
// satu instruksi `brk #1` (4 byte, TERAMATI
// disasm libGTASA.so ab39a4ce, hash terverifikasi
// sha256sum di samptest baca-saja; alamat+ukuran
// sama ledger). Target terkunci docs 12527bfd
// berbeda: kesetaraan di target terkunci BELUM
// TERBUKTI.
//
// Bukti header (ab39a4ce, relokasi vtable):
// _ZTV10FxPrimBP_c 0x82CAC0 kedelapan slot
// __cxa_pure_virtual (dtor+Load+LoadTextures+
// CreateInstance+Update+Render+FreePrtFromPrim
// pure); _ZTV11CTaskSimple 0x833430 slot
// Clone/GetTaskType/MakeAbortable/ProcessPed
// pure, slot0/1 D2/D0; _ZTV15CTaskSimpleGoTo
// 0x838F08 sama; _ZTV20CTaskComplexEnterCar
// 0x835DE8 slot Clone/GetTaskType pure, slot0/1
// D2/D0, CreateNext/First/Control+AfterAlign
// badan nyata. Dedupe jujur gelombang ini:
// TaskAttack.h CTask Clone/GetSubTask/
// IsSimpleTask/GetTaskType/MakeAbortable +
// CTaskSimple::ProcessPed jadi pure;
// TaskComplexFollowNodeRoute.h+TaskManager.h
// CTaskComplex CreateNext/First/Control jadi
// pure; FxEmitter.h FxPrimBP_c kedelapan
// virtual jadi pure; Task.h ~CTask pure->non-
// pure (slot0/1 vtable D2/D0, bukan pure).
// TU pendefinisi keempatnya dikompilasi NDK
// android26 -O2 saat file ini ditulis: D0 rev
// semuanya brk #1, tanpa C1, slot pure vtable
// rev sama offsetnya dengan orig. Test host
// terkait (test_task_simple, test_task_simple_
// go_to, test_task_complex_enter_car,
// test_fx_prim_bp) diubah mengkonstruksi
// subclass konkret; cascade abstrak lain yang
// terbukti dari sweep syntax (shell NoneTask di
// 3 TaskAllocatorKillThreats*, stand-in
// CTaskSimpleGoToPoint, FakeSubTask/FakeChain
// di 3 test) diperbaiki seperlunya. Isi seberang
// sink tidak diklaim: badan trap tidak punya
// sink, gate/skeleton tidak diklaim -- skrip
// memanggil badan penuh (satu instruksi) dengan
// fabrikasi pola A/B dan nullptr di bawah
// handler SIGTRAP; si_addr wajib == alamat fn
// sisi itu, fabrikasi wajib utuh sesudah trap,
// opcode kedua sisi wajib 0xD4200020, dan bentuk
// vtable slot0/1 dicek per sisi (Fx: slot0==
// slot1!=D0, keduanya pure; Tasks: slot1==D0,
// slot0!=D0). Itu cakupan badan penuh: tidak ada
// instruksi lain yang bisa berefek.
//
// Yang TIDAK diklaim dari pool 13 (9):
// __cxx_global_array_dtor x4 (HUD 0x2329C4,
// 0x232C34; Ped 0x236B80, 0x237320; ditolak per
// simbol wave30: badan rev callable tidak ada,
// tetap ditolak), ditolak per simbol wave171 x5
// (SortOutCollisionAfterLoad 0x39C3DC,
// ClumpCollisionStreamRead 0x3A3C98,
// CCollisionPlugin::SetModelInfo 0x3A3DB4,
// CTempColModels::Shutdown 0x3A67A4, Fx_c::Init
// 0x433AB4; tetap ditolak).
//
// Setup gagal eksplisit bila fn orig/rev hilang,
// fn orig bukan base+alamat ledger, opcode
// salah satu sisi bukan brk #1, vtable orig/rev
// hilang, atau bentuk slot0/1 vtable beda dari
// model di atas. Tidak ada perekam GOT/global:
// badan trap tidak membaca argumen, global,
// atau GOT (satu instruksi, TERAMATI), jadi
// tidak ada sink yang bisa direkam; hitungan
// sink di state wajib 0. Flag reentransi
// g_inClaim disimpan/dipulihkan di invokeTrap
// (pelajaran wave167-171). Mutasi eksplisit:
// skrip mutasi mengubah fabrikasi+preset pola
// antar panggilan (objek wajib utuh per
// panggilan trap); skrip reentransi memanggil
// klaim yang sama bersarang di dalam flag
// reentransi luar (badan trap tidak punya
// callback, jadi reentransi dari dalam badan
// tidak mungkin -- yang diuji pemulihan flag/
// depth harness + trap berulang argumen sama).
// Oracle log+state (hitungan sink + hash
// fabrikasi ternormalisasi) persis +
// model-check hadir/absen per skrip.
//
// Unchecked: isi seberang sink (tidak ada sink),
// reentransi lintas klaim, alias fabrikasi,
// dynamic-init libdtrev dineuter infra
// (fabrikasi di-seed per skrip), kesetaraan di
// target terkunci 12527bfd.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline); verified tidak naik
// karena file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <string>
#include <vector>

namespace batch4_small {

constexpr size_t kObjSize = 0x400;

struct ClaimInfo {
    const char* mangled;
    uint32_t addr;
    const char* vtable;
    uint32_t vtableAddr;
    bool pureDtor; // FxPrimBP_c: slot0/1 pure, bukan D2/D0
};

const ClaimInfo kClaims[] = {
    {"_ZN10FxPrimBP_cD0Ev", 0x43EA70, "_ZTV10FxPrimBP_c",
     0x82CAC0, true},
    {"_ZN11CTaskSimpleD0Ev", 0x5D74FC, "_ZTV11CTaskSimple",
     0x833430, false},
    {"_ZN20CTaskComplexEnterCarD0Ev", 0x5FD8E8,
     "_ZTV20CTaskComplexEnterCar", 0x835DE8, false},
    {"_ZN15CTaskSimpleGoToD0Ev", 0x6316D8,
     "_ZTV15CTaskSimpleGoTo", 0x838F08, false},
};

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }

alignas(8) static unsigned char g_obj[2][kObjSize];
int g_side = 0;
const ClaimInfo* g_claim = nullptr;
void* g_claimFn[2] = {};
bool g_inClaim = false;
int g_depth = 0;
int g_sinkTotal = 0; // badan trap: wajib tetap 0

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
std::string objHash(const unsigned char* p) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < kObjSize; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}
std::string snap() {
    return "objHash=" + objHash(g_obj[g_side]);
}
void dumpState() {
    out("state sinks=" + num(g_sinkTotal) + " " + snap());
}

// ------------------------------------------------------------ trap
sigjmp_buf g_trapJmp;
volatile sig_atomic_t g_trapArmed = 0;
void* volatile g_trapAddr = nullptr;
void trapHandler(int, siginfo_t* info, void*) {
    if (g_trapArmed) {
        g_trapAddr = info ? info->si_addr : nullptr;
        g_trapArmed = 0;
        siglongjmp(g_trapJmp, 1);
    }
    std::signal(SIGTRAP, SIG_DFL);
    std::raise(SIGTRAP);
}
// Panggil fn(thisPtr) di bawah handler SIGTRAP;
// kembalikan true bila trap di alamat fn persis.
bool callTrap(void* fn, void* thisPtr) {
    struct sigaction sa {};
    sa.sa_sigaction = &trapHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction old {};
    if (sigaction(SIGTRAP, &sa, &old) != 0) return false;
    g_trapAddr = nullptr;
    bool trapped = false;
    if (sigsetjmp(g_trapJmp, 1) == 0) {
        g_trapArmed = 1;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn)(thisPtr);
        g_trapArmed = 0;
    } else {
        trapped = true;
    }
    sigaction(SIGTRAP, &old, nullptr);
    return trapped && g_trapAddr == fn;
}

void invokeTrap(void* thisPtr, const char* label) {
    bool saved = g_inClaim;
    g_inClaim = true;
    ++g_depth;
    std::string before = objHash(g_obj[g_side]);
    bool ok = callTrap(g_claimFn[g_side], thisPtr);
    std::string after = objHash(g_obj[g_side]);
    out(std::string("trap[") + g_claim->mangled + "](" +
        label + ",si=CLAIMFN,objUtuh=" +
        (before == after ? "1" : "0") + ",depth=" +
        num(g_depth) + ",inClaim=" + (g_inClaim ? "1" : "0") +
        "," + snap() + ")");
    if (!ok) out("trap-gagal");
    --g_depth;
    g_inClaim = saved;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_sinkTotal = 0;
        g_inClaim = false;
        g_depth = 0;
        fillPattern(g_obj[side], kObjSize, 3);
        fn(side);
        logs[side] = g_out;
    }
    std::string tag = std::string(g_claim->mangled) + " " + what;
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            tag + " log beda @" + num((long long)i) +
            " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" +
            (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (tag + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (tag + " model absen dilanggar: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, tag.c_str());
}

bool setup(dt::Ctx& c, const char* mangled, uint32_t addr) {
    g_claim = nullptr;
    for (const ClaimInfo& info : kClaims)
        if (std::strcmp(info.mangled, mangled) == 0 &&
            info.addr == addr)
            g_claim = &info;
    if (!g_claim) {
        c.check(false, "batch4_small klaim tak dikenal");
        return false;
    }
    g_claimFn[0] = c.origFn(g_claim->mangled);
    g_claimFn[1] = c.revFn(g_claim->mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "batch4_small fn orig/rev hilang");
        return false;
    }
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(g_claimFn[0], &info))
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  base + g_claim->addr;
    c.check(ok, "batch4_small orig alamat ledger");
    if (!ok) return false;
    // Opcode kedua sisi wajib brk #1.
    for (int side = 0; side < 2; ++side) {
        uint32_t word;
        std::memcpy(&word, g_claimFn[side], 4);
        ok = word == 0xD4200020u;
        c.check(ok, (std::string(g_claim->mangled) +
                     " opcode brk sisi " + num(side))
                        .c_str());
        if (!ok) return false;
    }
    // Bentuk vtable slot0/1 per sisi.
    void* vt[2] = {reinterpret_cast<void*>(base +
                                            g_claim->vtableAddr),
                   c.revNamedFn((std::string("rev_") +
                                 g_claim->vtable)
                                    .c_str())};
    if (!vt[1]) {
        c.check(false, "batch4_small vtable rev hilang");
        return false;
    }
    for (int side = 0; side < 2; ++side) {
        void** slots = reinterpret_cast<void**>(
            static_cast<unsigned char*>(vt[side]) + 0x10);
        bool shape = g_claim->pureDtor
                         ? (slots[0] == slots[1] &&
                            slots[1] != g_claimFn[side])
                         : (slots[1] == g_claimFn[side] &&
                            slots[0] != g_claimFn[side]);
        c.check(shape, (std::string(g_claim->mangled) +
                        " vtable slot0/1 sisi " + num(side))
                           .c_str());
        if (!shape) return false;
    }
    return true;
}

void runClaim(dt::Ctx& c, const char* mangled, uint32_t addr) {
    if (!setup(c, mangled, addr)) return;
    script(c,
           {"(objA,si=CLAIMFN,objUtuh=1",
            "(null,si=CLAIMFN,objUtuh=1",
            "(objB,si=CLAIMFN,objUtuh=1",
            "state sinks=0"},
           {"trap-gagal", "asing"}, "trap dasar",
           [&](int side) {
               invokeTrap(g_obj[side], "objA");
               invokeTrap(nullptr, "null");
               fillPattern(g_obj[side], kObjSize, 7);
               invokeTrap(g_obj[side], "objB");
               dumpState();
           });
    // Mutasi fabrikasi+preset antar panggilan: pola
    // diubah eksplisit, objek wajib utuh per trap.
    script(c,
           {"mutasi(mode=1)", "(objA,si=CLAIMFN,objUtuh=1",
            "(objB,si=CLAIMFN,objUtuh=1", "state sinks=0"},
           {"trap-gagal", "asing"}, "mutasi fabrikasi",
           [&](int side) {
               invokeTrap(g_obj[side], "objA");
               out("mutasi(mode=1)");
               fillPattern(g_obj[side], kObjSize, 123);
               g_obj[side][0x18] ^= 0x5A;
               invokeTrap(g_obj[side], "objB");
               invokeTrap(g_obj[side], "objB");
               dumpState();
           });
    // Reentransi: klaim sama bersarang di dalam flag
    // luar; flag/depth wajib pulih, trap tetap persis.
    script(c,
           {"reentransi-luar", "depth=2", "reentransi-selesai",
            "(objA,si=CLAIMFN,objUtuh=1", "state sinks=0"},
           {"trap-gagal", "asing"}, "reentransi",
           [&](int side) {
               bool saved = g_inClaim;
               g_inClaim = true;
               ++g_depth;
               out("reentransi-luar depth=" + num(g_depth));
               invokeTrap(g_obj[side], "objA");
               out("reentransi-selesai inClaim=" +
                   num(g_inClaim ? 1 : 0) +
                   " depth=" + num(g_depth));
               --g_depth;
               g_inClaim = saved;
               invokeTrap(g_obj[side], "objA");
               dumpState();
           });
}

} // namespace batch4_small

DT_TEST(batch4_small, b4_fx_prim_bp_d0, "_ZN10FxPrimBP_cD0Ev") {
    batch4_small::runClaim(c, "_ZN10FxPrimBP_cD0Ev", 0x43EA70);
}
DT_TEST(batch4_small, b4_ctask_simple_d0,
        "_ZN11CTaskSimpleD0Ev") {
    batch4_small::runClaim(c, "_ZN11CTaskSimpleD0Ev", 0x5D74FC);
}
DT_TEST(batch4_small, b4_ctask_complex_enter_car_d0,
        "_ZN20CTaskComplexEnterCarD0Ev") {
    batch4_small::runClaim(c, "_ZN20CTaskComplexEnterCarD0Ev",
                           0x5FD8E8);
}
DT_TEST(batch4_small, b4_ctask_simple_go_to_d0,
        "_ZN15CTaskSimpleGoToD0Ev") {
    batch4_small::runClaim(c, "_ZN15CTaskSimpleGoToD0Ev",
                           0x6316D8);
}
