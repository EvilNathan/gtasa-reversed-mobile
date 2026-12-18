// DRAFT batch22 -- TIDAK terdaftar, TIDAK di native/tests/,
// gen_includes.py tidak memindai proposals/. Jangan pindah ke
// native/tests/ sebelum source fix di beachtoys.md diterapkan
// dan nm libgtarev.a membuktikan guard rev ada (setup di bawah
// gagal eksplisit bila guard rev hilang, jadi case tidak bisa
// lulus vakum di source sekarang).
//
// Klaim yang dimaksud (hanya sesudah source fix + lulus
// perangkat): _ZN11CWaterLevel20HandleBeachToysStuffEv
// 0x6BB94C, 72 byte. Badan orig (disasm ab39a4ce):
// FindPlayerPed(-1) hasil dibuang, LALU guard statik
// prevBeachBallCreatedPos di 0xCBE8C8 (ldarb/tbnz bit0,
// __cxa_guard_acquire, cbz, tail __cxa_guard_release);
// storage CVector tidak ada di kedua sisi sesudah fix.
// Yang dibandingkan: log FindPlayerPed (arg + byte0 guard
// saat sink dipanggil, membuktikan urutan sink-sebelum-
// guard) + byte0 guard sesudah tiap panggilan. Guard
// acquire/release jalan asli libc kedua sisi (pola
// wave113/136), tidak dipatch; byte guard selain byte0
// internal libc++abi, tidak dibandingkan. Isi seberang
// sink FindPlayerPed tidak diklaim. Cabang acquire==0
// (kontensi thread lain) tidak diskrip: unchecked.
#define _GNU_SOURCE 1
#include "../../native/framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace batch22beach {

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }

int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};
unsigned char* g_guard[2] = {nullptr, nullptr};
void* g_pedRet = nullptr; // preset return FindPlayerPed
bool g_reenter = false;   // reentransi sekali di sink pertama
bool g_reentered = false;

void* rec_FindPlayerPed(int player) {
    out("FindPlayerPed[sink](player=" + num(player) +
        ",guard=" + num(g_guard[g_side][0]) + ")");
    if (g_reenter && !g_reentered) {
        g_reentered = true;
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
        out("reentransi-kembali");
    }
    return g_pedRet;
}

// GOT patch: salinan minimal pola wave113/136 (helper TU-local
// di sana, tidak bisa dipakai lintas TU).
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
    unsigned char savedGuard[2][8];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved)
            for (int i = 0; i < 2; ++i)
                std::memcpy(g_guard[i], savedGuard[i], 8);
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    const char* mangled = "_ZN11CWaterLevel20HandleBeachToysStuffEv";
    g_claimFn[0] = c.origFn(mangled);
    g_claimFn[1] = c.revFn(mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, mangled);
        return false;
    }
    uintptr_t base = dsoBase(g_claimFn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  base + 0x6BB94Cu;
    c.check(ok, "beach orig alamat ledger 0x6BB94C");
    if (!ok) return false;
    g_guard[0] = reinterpret_cast<unsigned char*>(base + 0xCBE8C8u);
    g_guard[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZGVZN11CWaterLevel20HandleBeachToysStuffEvE23"
        "prevBeachBallCreatedPos"));
    // Source sekarang: guard rev TIDAK ADA -> gagal eksplisit
    // di sini, bukan lulus parsial. Sesudah source fix guard
    // ini wajib ada (lokal unik, ter-globalize build_apk.sh).
    c.check(g_guard[1] != nullptr, "beach guard rev ada");
    if (!g_guard[1]) return false;
    for (int i = 0; i < 2; ++i)
        std::memcpy(s.savedGuard[i], g_guard[i], 8);
    s.saved = true;
    for (int side = 0; side < 2; ++side) {
        int found = 0;
        auto patchName = [&](const std::string& name) {
            for (void** slot : findGotSlots(g_claimFn[side],
                                            name.c_str())) {
                ++found;
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(
                        slot,
                        reinterpret_cast<void*>(&rec_FindPlayerPed)))
                    ok = false;
            }
        };
        if (side) patchName("rev__Z13FindPlayerPedi");
        patchName("_Z13FindPlayerPedi");
        c.check(found >= 1, "beach slot GOT FindPlayerPed");
        if (found < 1) ok = false;
    }
    c.check(ok, "beach GOT patch");
    return ok;
}

// Seed jujur: guard=0 hanya keadaan bss awal (storage tidak
// ada, jadi tidak ada pola storage yang menyertainya);
// guard=1 keadaan sudah-init. Nilai lain tidak terjangkau.
void seedGuard(int side, int byte0) {
    std::memset(g_guard[side], 0, 8);
    g_guard[side][0] = (unsigned char)byte0;
}
void callClaim(int side) {
    reinterpret_cast<void (*)()>(g_claimFn[side])();
    out("state guard=" + num(g_guard[side][0]));
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_reentered = false;
        fn(side);
        logs[side] = g_out;
    }
    c.check(logs[0] == logs[1], what);
    if (logs[0] != logs[1]) return;
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want)
        c.check(joined.find(w) != std::string::npos, what);
}

} // namespace batch22beach

// Baris DT_TEST ini hanya aktif bila integrator memindahkan
// file ini ke native/tests/ (include path disesuaikan ke
// "../framework.h"); di proposals/ tidak ada yang memindainya.
DT_TEST(batch22, beach_toys,
        "_ZN11CWaterLevel20HandleBeachToysStuffEv") {
    using namespace batch22beach;
    Sides sides;
    if (!setup(c, sides)) return;
    // 1: guard 0 -> panggilan pertama meng-init sesudah sink
    // (sink melihat guard=0), kedua melihat guard=1. Return
    // sink sentinel bukan-null dibuang.
    script(c,
           {"FindPlayerPed[sink](player=-1,guard=0)",
            "state guard=1",
            "FindPlayerPed[sink](player=-1,guard=1)"},
           "beach guard0 dua panggilan", [](int side) {
               seedGuard(side, 0);
               g_pedRet = reinterpret_cast<void*>(uintptr_t(0x1000));
               g_reenter = false;
               callClaim(side);
               callClaim(side);
           });
    // 2: guard 1 preset, return sink null dibuang, tidak ada
    // transisi.
    script(c,
           {"FindPlayerPed[sink](player=-1,guard=1)",
            "state guard=1"},
           "beach guard1 null", [](int side) {
               seedGuard(side, 1);
               g_pedRet = nullptr;
               g_reenter = false;
               callClaim(side);
           });
    // 3: reentransi di sink saat guard masih 0: panggilan
    // bersarang meng-init (guard 0->1), panggilan luar lalu
    // melihat guard=1 dan tidak acquire lagi. Membuktikan
    // sink mendahului cek guard di kedua sisi.
    script(c,
           {"FindPlayerPed[sink](player=-1,guard=0)",
            "reentransi-kembali", "state guard=1"},
           "beach reentransi guard0", [](int side) {
               seedGuard(side, 0);
               g_pedRet = reinterpret_cast<void*>(uintptr_t(0x1000));
               g_reenter = true;
               callClaim(side);
           });
}
