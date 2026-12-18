// Differential A/B wave 26: kebijakan global-ctor, subset MURNI saja.
// Desain + bukti per kandidat: device-test/proposals/GLOBAL-CTOR.md.
//
// Masalah umum (TERAMATI, loader.cpp/build_apk.sh/neuter_init.py):
// ctor asli sudah jalan saat dlopen(libGTASA.so) (init_array 148
// relokasi: 147 _GLOBAL__sub_I_* + alc_init), ctor rev belum pernah
// jalan (init_array libdtrev di-neuter ke dt_noop). Panggil-ulang
// generik BUKAN A/B first-run yang jujur. File ini hanya mengklaim
// 8 ctor yang badan aslinya (disassembly) + badan rev-nya (source
// L03/L04/L05/L06) terbukti hanya: store konstanta/memset/CRGBA ke
// objek yang alamatnya diketahui kedua sisi, dan/atau satu
// registrasi __cxa_atexit, tanpa baca state mutable lain. Untuk
// kelas itu run-kedua asli == run-pertama pada state teramati,
// karena setiap byte yang ditulis ditimpa nilai konstanta yang
// sama dan tidak ada yang dibaca.
//
// Metode per case (fork child, pola loader existing):
//  1. Objek terpetakan di-poison dua seed (0xA5, 0x5A) + guard 16B
//     sesudahnya; ctor dipanggil eksplisit kedua sisi. Byte yang
//     finalnya sama di dua seed = ditulis ctor; byte yang mengikuti
//     seed = tidak ditulis, nilai efektifnya = inisial BSS (0,
//     semua objek subset ini di .bss asli 0x88F8C0..0xD3DE90 dan
//     BSS rev). Bandingkan byte efektif orig vs rev.
//  2. Snapshot seluruh segmen RW (PT_LOAD PF_W) kedua sisi sebelum
//     panggilan; sesudahnya diff di luar objek terpetakan, slot GOT
//     yang di-patch, dan state perekam adapter harus NOL. Ini yang
//     membuktikan tidak ada store lain (termasuk OOB guard).
//  3. Registrasi atexit diamati, bukan diabaikan: slot GOT
//     __cxa_atexit (DT_JMPREL) kedua DSO di-patch ke perekam selama
//     panggilan (mprotect RW di fork child saja, nilai lama
//     dipulihkan; halaman dibiarkan RW di child yang akan _exit).
//     Jalur hook L03 (g_hooks.cxaAtexit/crgbaCtor) dan
//     L05RegisterAtexit direkam dengan perekam yang sama.
//     Definisi L05RegisterAtexit di file ini sekaligus menutup
//     jebakan gen_stubs (.comm 64B yang akan dilompati sebagai
//     kode bila ctor L05 mana pun dipanggil); tepat satu definisi
//     se-build, jangan definisikan lagi di adapter lain.
//  4. Objek+guard dipulihkan ke keadaan warisan fork sesudahnya.
//
// Klaim DT_TEST: 32 _GLOBAL__sub_I_* di bawah (8 awal + ekspansi
// colours-only COLMISSION* 23 + VehicleModelInfo), semuanya
// status `reversed`, nama unik di ledger, dipanggil kedua sisi.
// VehicleModelInfo: asli str wzr di ms_linkedUpgrades+0x78 (objek
// 0x7C); rev L04 semula Put64 (4B melewati objek), diperbaiki ke
// Put32 di source/library/global_ctors/L04GlobalCtors.cpp, jadi
// case-nya kini berklaim seperti yang lain.
//
// Tier berikutnya (store-skalar/container/registrasi, metode sama,
// bukti disasm per ctor: panggilan hanya __cxa_atexit/memset/CRGBA
// atau tidak ada, tanpa baca state mutable, tanpa store vtable,
// tanpa ctor eksternal kelas game): 64 klaim tambahan di akhir
// file (L03 20, os_base 4, L04 9, L05 29, L06 2), termasuk
// registrasi ganda (container16 L03/L05, array-dtor) yang kini
// didukung Spec::exps. Total klaim file ini 96 dari 147.
// Sisa 51 tidak diklaim: ctor eksternal (sprite/colmodel/list/
// menu/dll), store vtable, baca state mutable (boat/Widget/
// LoadMonitor/PostEffects/Shadows), alloc (AEStreamingChannel),
// dan campuran ketiganya — lihat laporan worker.
//
// BELUM TERBUKTI: belum di-build APK/dijalankan di perangkat.
// mprotect GOT RELRO, parse ELF in-memory, dan snapshot segmen
// baru terbukti dari file/ELF offline, bukan dari run perangkat.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace w26 {

struct Reg {
    void* dtor = nullptr;
    void* arg = nullptr;
    void* dso = nullptr;
    int kind = -1; // 0=GOT __cxa_atexit, 1=hook L03, 2=L05RegisterAtexit
    int dtorId = -1;
    const char* dtorName = nullptr;
};
struct CrgbaCall {
    void* obj = nullptr;
    int r = 0, g = 0, b = 0, a = 0;
};
// Satu-satunya state adapter yang ditulis selama panggilan ctor;
// rentangnya dikecualikan dari diff segmen rev.
struct Recorder {
    Reg regs[64];
    int nregs = 0;
    CrgbaCall crgba[64];
    int ncrgba = 0;
};
Recorder g_rec;

extern "C" int RecCxaAtexit(void (*fn)(void*), void* arg, void* dso) {
    if (g_rec.nregs < 64) {
        Reg& r = g_rec.regs[g_rec.nregs++];
        r = Reg{};
        r.dtor = reinterpret_cast<void*>(fn);
        r.arg = arg;
        r.dso = dso;
        r.kind = 0;
    }
    return 0;
}
void RecL03Atexit(int dtorId, void* obj) {
    if (g_rec.nregs < 64) {
        Reg& r = g_rec.regs[g_rec.nregs++];
        r = Reg{};
        r.arg = obj;
        r.kind = 1;
        r.dtorId = dtorId;
    }
}
// Padanan CRGBA::CRGBA(uchar,uchar,uchar,uchar) asli @0x6C5998:
// strb w1..w4 ke +0..+3, tidak ada efek lain (TERAMATI disasm).
void RecCrgbCtor(void* obj, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (g_rec.ncrgba < 64) {
        CrgbaCall& c = g_rec.crgba[g_rec.ncrgba++];
        c = CrgbaCall{obj, r, g, b, a};
    }
    uint8_t* p = static_cast<uint8_t*>(obj);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
}

struct Range {
    uintptr_t lo = 0, hi = 0;
};
struct Dso {
    uintptr_t base = 0;
    std::vector<Range> rw; // PT_LOAD PF_W, alamat runtime
    void** cxaSlot = nullptr;
    // Semua slot DT_JMPREL: resolusi PLT malas (RTLD_LAZY libdtrev)
    // menulis slot saat panggilan pertama; itu bookkeeping loader,
    // bukan store ctor, jadi dikecualikan dari diff segmen.
    std::vector<Range> jmpSlots;
};

// Parse ELF in-memory dari base dladdr: segmen RW + slot GOT
// __cxa_atexit dari DT_JMPREL. Gagal = false (fail closed).
bool ParseDso(void* fnPtr, Dso& out) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return false;
    out.base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(out.base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return false;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            out.base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_LOAD && (ph->p_flags & PF_W))
            out.rw.push_back({out.base + ph->p_vaddr,
                              out.base + ph->p_vaddr + ph->p_memsz});
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(out.base + ph->p_vaddr);
    }
    if (out.rw.empty() || !dyn) return false;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = out.base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = out.base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = out.base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return false;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel = reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* name = reinterpret_cast<const char*>(strtab + s->st_name);
        out.jmpSlots.push_back({out.base + rel->r_offset,
                                out.base + rel->r_offset + sizeof(void*)});
        if (std::strcmp(name, "__cxa_atexit") == 0)
            out.cxaSlot = reinterpret_cast<void**>(out.base + rel->r_offset);
    }
    return out.cxaSlot != nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool Apply(void** s) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = reinterpret_cast<void*>(&RecCxaAtexit);
        ok = true;
        return true;
    }
    void Restore() {
        if (ok && slot) *slot = old; // halaman tetap RW di fork child
        ok = false;
    }
};

struct Snapshot {
    std::vector<Range> ranges;
    std::vector<std::vector<uint8_t>> bytes;
    void Take(const std::vector<Range>& rw) {
        ranges = rw;
        bytes.clear();
        for (const Range& r : ranges) {
            std::vector<uint8_t> b(r.hi - r.lo);
            std::memcpy(b.data(), reinterpret_cast<const void*>(r.lo), b.size());
            bytes.push_back(std::move(b));
        }
    }
    // Byte berubah di luar rentang pengecualian; -1 bila bersih,
    // selain itu alamat runtime byte pertama yang berubah.
    intptr_t FirstDiffOutside(const std::vector<Range>& excl) const {
        for (size_t i = 0; i < ranges.size(); ++i) {
            const uint8_t* now = reinterpret_cast<const uint8_t*>(ranges[i].lo);
            for (size_t j = 0; j < bytes[i].size(); ++j) {
                if (now[j] == bytes[i][j]) continue;
                uintptr_t addr = ranges[i].lo + j;
                bool excluded = false;
                for (const Range& e : excl)
                    if (addr >= e.lo && addr < e.hi) { excluded = true; break; }
                if (!excluded) return (intptr_t)addr;
            }
        }
        return -1;
    }
};

struct ObjSpec {
    unsigned origVaddr;      // alamat symtab asli (LOAD pertama vaddr 0)
    const char* revName;     // nama ekspor penuh rev_... di libdtrev
    size_t revOffset;        // offset di dalam objek rev (g_globals L03)
    size_t size;
};
struct ExpReg {
    unsigned origDtorVaddr = 0; // 0 = tidak ada registrasi
    unsigned origArgVaddr = 0;  // 0 = arg nullptr
    const char* revDtorName = nullptr; // revNamed; nullptr bila hook L03/L05
    const char* revArgName = nullptr;  // nullptr = arg nullptr
    size_t revArgOffset = 0;
    int l03DtorId = -1;                // >=0: sisi rev lewat hook L03
    const char* l05DtorName = nullptr; // !=nullptr: sisi rev lewat L05
};
struct Spec {
    const char* ctor; // mangled _GLOBAL__sub_I_*
    std::vector<ObjSpec> objs;
    ExpReg exp;
    // Registrasi ganda (tier container/array): bila tidak kosong,
    // daftar ini yang dipakai dan exp diabaikan. Urutan = urutan
    // registrasi di disassembly asli = urutan hook/source rev.
    std::vector<ExpReg> exps;
    bool bindL03Hooks = false;
    int expCrgbaCalls = -1; // -1 = jangan periksa; selain itu jumlah+argumen di bawah
    int crgbaArgs[4] = {0, 0, 0, 0};
    // true: hook CRGBA rev harus persis urutan COLMISSION*
    // (255,0,0,255),(255,255,0,255),(255,0,0,100),(255,0,0,255)
    // ke revObjs[0]+0/+4/+8/+12 (pola InitColMission L03).
    bool expColMissionSeq = false;
};

constexpr size_t kGuard = 16;
// .bss asli (section header lib ab39a4ce): inisial byte tak-tertulis = 0.
// .bss section header: 0x88F8C0 + size 0x4AE5D0 = 0xD3DE90
// (koreksi dari 0xD2DE90; objek osw 0xD3D644 membuktikannya).
constexpr unsigned kBssLo = 0x88F8C0, kBssHi = 0xD3DE90;

struct SideResult {
    std::vector<std::vector<uint8_t>> effective; // per objek
    std::vector<Reg> regs;
    std::vector<CrgbaCall> crgba;
    bool ok = false;
};

// Jalankan ctor satu sisi dua seed. objPtrs = alamat runtime objek
// sisi ini. Mengembalikan byte efektif + registrasi seed pertama.
SideResult RunSide(dt::Ctx& c, const Spec& spec, void (*ctor)(),
                   const Dso& dso, const std::vector<uint8_t*>& objPtrs,
                   const char* sideName) {
    SideResult res;
    // Simpan keadaan warisan fork objek+guard untuk dipulihkan.
    std::vector<std::vector<uint8_t>> saved;
    for (size_t i = 0; i < spec.objs.size(); ++i) {
        std::vector<uint8_t> s(spec.objs[i].size + kGuard);
        std::memcpy(s.data(), objPtrs[i], s.size());
        saved.push_back(std::move(s));
    }
    std::vector<std::vector<uint8_t>> finals[2];
    for (int seedIdx = 0; seedIdx < 2; ++seedIdx) {
        uint8_t seed = seedIdx == 0 ? 0xA5 : 0x5A;
        for (size_t i = 0; i < spec.objs.size(); ++i)
            std::memset(objPtrs[i], seed, spec.objs[i].size + kGuard);
        g_rec.nregs = 0;
        g_rec.ncrgba = 0;
        GotPatch patch;
        if (!patch.Apply(dso.cxaSlot)) {
            c.check(false, "GOT patch __cxa_atexit gagal (mprotect/slot)");
            return res;
        }
        Snapshot snap;
        snap.Take(dso.rw);
        ctor();
        std::vector<Range> excl;
        for (size_t i = 0; i < spec.objs.size(); ++i)
            excl.push_back({reinterpret_cast<uintptr_t>(objPtrs[i]),
                            reinterpret_cast<uintptr_t>(objPtrs[i]) +
                                spec.objs[i].size});
        excl.push_back({reinterpret_cast<uintptr_t>(dso.cxaSlot),
                        reinterpret_cast<uintptr_t>(dso.cxaSlot) + sizeof(void*)});
        excl.insert(excl.end(), dso.jmpSlots.begin(), dso.jmpSlots.end());
        excl.push_back({reinterpret_cast<uintptr_t>(&g_rec),
                        reinterpret_cast<uintptr_t>(&g_rec) + sizeof(g_rec)});
        intptr_t diff = snap.FirstDiffOutside(excl);
        patch.Restore();
        if (diff >= 0) {
            char buf[256];
            std::snprintf(buf, sizeof buf,
                          "%s: store tak-terpetakan di segmen RW @base+%#zx",
                          sideName, (size_t)(diff - (intptr_t)dso.base));
            c.check(false, buf);
            return res;
        }
        for (size_t i = 0; i < spec.objs.size(); ++i) {
            std::vector<uint8_t> f(objPtrs[i], objPtrs[i] + spec.objs[i].size);
            finals[seedIdx].push_back(std::move(f));
        }
        if (seedIdx == 0) {
            res.regs.assign(g_rec.regs, g_rec.regs + g_rec.nregs);
            res.crgba.assign(g_rec.crgba, g_rec.crgba + g_rec.ncrgba);
        } else {
            c.check(g_rec.nregs == (int)res.regs.size(),
                    "jumlah registrasi beda antar seed");
        }
    }
    for (size_t i = 0; i < spec.objs.size(); ++i) {
        std::memcpy(objPtrs[i], saved[i].data(), saved[i].size());
        std::vector<uint8_t> eff(spec.objs[i].size);
        for (size_t j = 0; j < eff.size(); ++j)
            eff[j] = finals[0][i][j] == finals[1][i][j]
                         ? finals[0][i][j]
                         : 0; // tak ditulis ctor: inisial BSS
        res.effective.push_back(std::move(eff));
    }
    res.ok = true;
    return res;
}

void RunCase(dt::Ctx& c, const Spec& spec) {
    using Fn = void (*)();
    Fn origCtor = nullptr, revCtor = nullptr;
    if (!c.pair<Fn>(spec.ctor, origCtor, revCtor)) return;
    Dso origDso, revDso;
    c.check(ParseDso(reinterpret_cast<void*>(origCtor), origDso),
            "parse ELF libGTASA.so");
    c.check(ParseDso(reinterpret_cast<void*>(revCtor), revDso),
            "parse ELF libdtrev.so");
    if (!origDso.base || !revDso.base) return;

    std::vector<uint8_t*> origObjs, revObjs;
    for (const ObjSpec& o : spec.objs) {
        c.check(o.origVaddr >= kBssLo && o.origVaddr + o.size <= kBssHi,
                "objek asli di .bss (inisial 0)");
        origObjs.push_back(reinterpret_cast<uint8_t*>(origDso.base + o.origVaddr));
        void* revObj = c.revNamedFn(o.revName);
        c.check(revObj != nullptr, o.revName);
        if (!revObj) return;
        revObjs.push_back(static_cast<uint8_t*>(revObj) + o.revOffset);
    }

    // Bind hook L03 (g_hooks: crgbaCtor@+0, cxaAtexit@+48, ukuran 88;
    // offset TERAMATI dari L03GlobalCtors.h) selama case ini saja.
    uint8_t* hooks = nullptr;
    uint8_t savedHooks[88];
    if (spec.bindL03Hooks) {
        hooks = static_cast<uint8_t*>(
            c.revNamedFn("rev__ZN13gtasa_lib_l037g_hooksE"));
        c.check(hooks != nullptr, "rev g_hooks L03");
        if (!hooks) return;
        std::memcpy(savedHooks, hooks, sizeof savedHooks);
        void* crgba = reinterpret_cast<void*>(&RecCrgbCtor);
        void* atexit = reinterpret_cast<void*>(&RecL03Atexit);
        std::memcpy(hooks + 0, &crgba, sizeof crgba);
        std::memcpy(hooks + 48, &atexit, sizeof atexit);
    }

    SideResult orig = RunSide(c, spec, origCtor, origDso, origObjs, "orig");
    SideResult rev = RunSide(c, spec, revCtor, revDso, revObjs, "rev");
    if (hooks) std::memcpy(hooks, savedHooks, sizeof savedHooks);
    if (!orig.ok || !rev.ok) return;

    for (size_t i = 0; i < spec.objs.size(); ++i)
        c.expectMem(orig.effective[i].data(), rev.effective[i].data(),
                    spec.objs[i].size, spec.ctor);

    // Registrasi: kedua sisi harus cocok dengan harapan dari
    // disassembly/source (dan karenanya satu sama lain), urutan
    // registrasi ikut dibandingkan.
    std::vector<ExpReg> exps = spec.exps;
    if (exps.empty() && spec.exp.origDtorVaddr) exps.push_back(spec.exp);
    c.check(orig.regs.size() == exps.size(), "jumlah registrasi orig");
    c.check(rev.regs.size() == exps.size(), "jumlah registrasi rev");
    if (orig.regs.size() == exps.size() &&
        rev.regs.size() == exps.size()) {
      for (size_t ri = 0; ri < exps.size(); ++ri) {
        const ExpReg& e = exps[ri];
        const Reg& o = orig.regs[ri];
        const Reg& r = rev.regs[ri];
        c.check(o.kind == 0, "orig registrasi via __cxa_atexit");
        c.check(reinterpret_cast<uintptr_t>(o.dtor) ==
                    origDso.base + e.origDtorVaddr,
                "orig dtor terdaftar");
        c.check(reinterpret_cast<uintptr_t>(o.arg) ==
                    (e.origArgVaddr ? origDso.base + e.origArgVaddr : 0),
                "orig arg registrasi");
        c.check(o.dso != nullptr, "orig __dso_handle");
        void* expRevArg = nullptr;
        if (e.revArgName) {
            void* p = c.revNamedFn(e.revArgName);
            c.check(p != nullptr, e.revArgName);
            expRevArg = static_cast<uint8_t*>(p) + e.revArgOffset;
        }
        c.check(r.arg == expRevArg, "rev arg registrasi");
        if (e.l03DtorId >= 0) {
            c.check(r.kind == 1 && r.dtorId == e.l03DtorId,
                    "rev registrasi hook L03 + DtorId");
        } else if (e.l05DtorName) {
            c.check(r.kind == 2 && r.dtorName &&
                        std::strcmp(r.dtorName, e.l05DtorName) == 0,
                    "rev registrasi L05RegisterAtexit + nama dtor");
        } else {
            void* expRevDtor = c.revNamedFn(e.revDtorName);
            c.check(expRevDtor != nullptr, e.revDtorName);
            c.check(r.kind == 0 && r.dtor == expRevDtor,
                    "rev dtor terdaftar via __cxa_atexit");
            c.check(r.dso != nullptr, "rev __dso_handle");
        }
      }
    }
    if (spec.expCrgbaCalls >= 0) {
        c.check((int)rev.crgba.size() == spec.expCrgbaCalls,
                "jumlah panggilan CRGBA hook rev");
        for (const CrgbaCall& call : rev.crgba) {
            c.check(call.r == spec.crgbaArgs[0] && call.g == spec.crgbaArgs[1] &&
                        call.b == spec.crgbaArgs[2] && call.a == spec.crgbaArgs[3],
                    "argumen CRGBA hook rev");
            c.check(!revObjs.empty() && call.obj == revObjs[0],
                    "objek CRGBA hook rev");
        }
    }
    if (spec.expColMissionSeq) {
        static const int kSeq[4][4] = {{255, 0, 0, 255},
                                       {255, 255, 0, 255},
                                       {255, 0, 0, 100},
                                       {255, 0, 0, 255}};
        c.check(rev.crgba.size() == 4, "jumlah panggilan CRGBA hook rev (4)");
        for (size_t i = 0; i < rev.crgba.size() && i < 4; ++i) {
            const CrgbaCall& call = rev.crgba[i];
            c.check(call.r == kSeq[i][0] && call.g == kSeq[i][1] &&
                        call.b == kSeq[i][2] && call.a == kSeq[i][3],
                    "argumen urutan COLMISSION hook rev");
            c.check(!revObjs.empty() && call.obj == revObjs[0] + 4 * i,
                    "objek urutan COLMISSION hook rev");
        }
    }
}

// Colours-only COLMISSION* (bukti disasm: 23 ctor 124B berbentuk
// identik — 4x CRGBA ctor PLT 0x227980->GOT 0x844D70->_ZN5CRGBAC1Ehhhh
// 0x6C5998, argumen urutan di atas, objek _ZL16COLMISSIONMARKER
// kontigu 16B di .bss, 3 bl + tail b, tanpa store/registrasi lain).
// L03: satu objek 16B di g_globals + hook CRGBA direkam.
// L04: 4 objek CRGBA bernama TU-suffix (urutan link tak dijamin
// kontigu di sisi rev, jadi 4 ObjSpec 4B), CRGBA ctor rev_ langsung.
void RunColMissionL03(dt::Ctx& c, const char* ctor, unsigned origAddr,
                      size_t globalsOffset) {
    Spec s;
    s.ctor = ctor;
    s.bindL03Hooks = true;
    s.objs = {{origAddr, "rev__ZN13gtasa_lib_l039g_globalsE",
               globalsOffset, 16}};
    s.expColMissionSeq = true;
    RunCase(c, s);
}
void RunColMissionL04(dt::Ctx& c, const char* ctor, unsigned origAddr,
                      const char* marker, const char* arrow,
                      const char* tube, const char* torus) {
    Spec s;
    s.ctor = ctor;
    s.objs = {{origAddr, marker, 0, 4},
              {origAddr + 4, arrow, 0, 4},
              {origAddr + 8, tube, 0, 4},
              {origAddr + 12, torus, 0, 4}};
    RunCase(c, s);
}

// --- Pembantu tier store/container/registrasi ------------------------
// Objek L03 di g_globals pada offset offsetof Globals (dihitung
// dari layout struct L03GlobalCtors.h; total 139360 dan offset
// drunkColor/gPhoneInfo/COLMISSION* cocok case lama di atas).
ObjSpec L03Obj(unsigned origAddr, size_t globalsOffset, size_t size) {
    return {origAddr, "rev__ZN13gtasa_lib_l039g_globalsE",
            globalsOffset, size};
}
ExpReg L03Reg(unsigned origDtor, unsigned origArg, int dtorId,
              size_t globalsArgOffset) {
    ExpReg e;
    e.origDtorVaddr = origDtor;
    e.origArgVaddr = origArg;
    e.revArgName = "rev__ZN13gtasa_lib_l039g_globalsE";
    e.revArgOffset = globalsArgOffset;
    e.l03DtorId = dtorId;
    return e;
}
ExpReg L03RegNull(unsigned origDtor, int dtorId) {
    ExpReg e;
    e.origDtorVaddr = origDtor;
    e.l03DtorId = dtorId;
    return e;
}
// Registrasi __cxa_atexit langsung (L04/L06/os_base): dtor+arg rev
// sebagai nama ekspor rev_ penuh; revArg nullptr = arg nullptr.
ExpReg RevReg(unsigned origDtor, unsigned origArg,
              const char* revDtor, const char* revArg) {
    ExpReg e;
    e.origDtorVaddr = origDtor;
    e.origArgVaddr = origArg;
    e.revDtorName = revDtor;
    e.revArgName = revArg;
    return e;
}
// Registrasi hook L05RegisterAtexit: identitas dtor = string nama
// yang diteruskan source L05 (mangled, atau
// "__cxx_global_array_dtor[@.N]@0xADDR" untuk array dtor).
ExpReg L05Reg(unsigned origDtor, unsigned origArg,
              const char* dtorName, const char* revArg) {
    ExpReg e;
    e.origDtorVaddr = origDtor;
    e.origArgVaddr = origArg;
    e.revArgName = revArg;
    e.l05DtorName = dtorName;
    return e;
}

} // namespace w26

// Definisi tunggal se-build (lihat header file). Perekam saja:
// destruktor yang diregistrasi tidak pernah dipanggil di sini.
extern "C" int L05RegisterAtexit(void (*fn)(void*), void* obj,
                                 const char* dtorName) {
    if (w26::g_rec.nregs < 64) {
        w26::Reg& r = w26::g_rec.regs[w26::g_rec.nregs++];
        r = w26::Reg{};
        r.dtor = reinterpret_cast<void*>(fn);
        r.arg = obj;
        r.kind = 2;
        r.dtorName = dtorName;
    }
    return 0;
}

// --- Atexit saja, dtor bare-ret, arg nullptr -------------------------
// Asli: adrp/add dtor, x1=xzr, tail __cxa_atexit (disasm).
DT_TEST(globalctor, w26_aepedspeech_atexit_only,
        "_GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp";
    s.exp.origDtorVaddr = 0x234678;
    s.exp.revDtorName = "rev__ZN13gtasa_lib_l0427GlobalArrayDtor_AEPedSpeechEv";
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_weaponeffects_atexit_only,
        "_GLOBAL__sub_I_WeaponEffects.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WeaponEffects.cpp";
    s.exp.origDtorVaddr = 0x239EEC;
    s.exp.revDtorName = "rev__ZN13gtasa_lib_l0629GlobalArrayDtor_WeaponEffectsEv";
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_weaponinfo_atexit_only,
        "_GLOBAL__sub_I_WeaponInfo.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WeaponInfo.cpp";
    s.exp.origDtorVaddr = 0x239F08;
    s.exp.revDtorName = "rev__ZN13gtasa_lib_l0626GlobalArrayDtor_WeaponInfoEv";
    w26::RunCase(c, s);
}
// Asli: __cxa_atexit(CPhoneInfo::~CPhoneInfo 0x3E3730, gPhoneInfo
// 0x990B00) via GOT, tanpa store. Rev L03: hook DtorId::CPhoneInfo
// (=19) + &g_globals.gPhoneInfo (offset 115360 di Globals).
DT_TEST(globalctor, w26_phones_atexit_only, "_GLOBAL__sub_I_phones.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_phones.cpp";
    s.bindL03Hooks = true;
    s.exp.origDtorVaddr = 0x3E3730;
    s.exp.origArgVaddr = 0x990B00;
    s.exp.l03DtorId = 19;
    s.exp.revArgName = "rev__ZN13gtasa_lib_l039g_globalsE";
    s.exp.revArgOffset = 115360;
    w26::RunCase(c, s);
}

// --- Store konstanta saja, tanpa registrasi --------------------------
// Asli: 4x CRGBA ctor ke _ZL16COLMISSION* kontigu 0xD294F8..+0x10.
// Rev L06: 4 objek bernama TU-suffix, CRGBA ctor rev_ yang sama.
DT_TEST(globalctor, w26_projectileinfo_colours,
        "_GLOBAL__sub_I_ProjectileInfo.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ProjectileInfo.cpp";
    s.objs = {
        {0xD294F8, "rev__ZN13gtasa_lib_l0631COLMISSIONMARKER_ProjectileInfoE", 0, 4},
        {0xD294FC, "rev__ZN13gtasa_lib_l0630COLMISSIONARROW_ProjectileInfoE", 0, 4},
        {0xD29500, "rev__ZN13gtasa_lib_l0629COLMISSIONTUBE_ProjectileInfoE", 0, 4},
        {0xD29504, "rev__ZN13gtasa_lib_l0630COLMISSIONTORUS_ProjectileInfoE", 0, 4},
    };
    w26::RunCase(c, s);
}
// Asli: tail memset(_ZL16gOldClothesState 0xC3EBA0, 0, 120).
// Rev L04: memset storage namespaced-nya sendiri, 120B.
DT_TEST(globalctor, w26_clothes_memset, "_GLOBAL__sub_I_clothes.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_clothes.cpp";
    s.objs = {{0xC3EBA0, "rev__ZN13gtasa_lib_l0416gOldClothesStateE", 0, 120}};
    w26::RunCase(c, s);
}
// Asli: tail memset(CPlantSurfPropMgr::m_SurfPropTab 0xCBEE60, 0,
// 0x1B9C). Rev L05: memset extern yang sama (definisi game TU rev_).
DT_TEST(globalctor, w26_plantsurf_memset,
        "_GLOBAL__sub_I_PlantSurfPropMgr.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PlantSurfPropMgr.cpp";
    s.objs = {{0xCBEE60, "rev__ZN17CPlantSurfPropMgr13m_SurfPropTabE", 0, 0x1B9C}};
    w26::RunCase(c, s);
}
// Asli: tail CRGBA ctor(_ZL10drunkColor 0x8F2174, 128,128,128,255).
// Rev L03: hook crgbaCtor(&g_globals.drunkColor offset 80556, ...).
DT_TEST(globalctor, w26_mblur_colour, "_GLOBAL__sub_I_mblur.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_mblur.cpp";
    s.bindL03Hooks = true;
    s.objs = {{0x8F2174, "rev__ZN13gtasa_lib_l039g_globalsE", 80556, 4}};
    s.expCrgbaCalls = 1;
    s.crgbaArgs[0] = s.crgbaArgs[1] = s.crgbaArgs[2] = 128;
    s.crgbaArgs[3] = 255;
    w26::RunCase(c, s);
}

// --- Ekspansi colours-only COLMISSION* (23) ---------------------------
// Alamat objek asli dari target adrp/add disassembly tiap ctor
// (nama _ZL* ganda antar-TU); offset g_globals L03 dari offsetof
// Globals (tervalidasi: drunkColor 80556, gPhoneInfo 115360 cocok
// case di atas). Tanpa registrasi atexit kedua sisi (exp kosong;
// GOT patch membuktikan nol registrasi).
DT_TEST(globalctor, w26_custombuildingdn_colours,
        "_GLOBAL__sub_I_CustomBuildingDNPipeline.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_CustomBuildingDNPipeline.cpp", 0x8EABC8, 76952);
}
DT_TEST(globalctor, w26_customcarenvmap_colours,
        "_GLOBAL__sub_I_CustomCarEnvMapPipeline.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_CustomCarEnvMapPipeline.cpp", 0x8EABF8, 76968);
}
DT_TEST(globalctor, w26_carctrl_colours,
        "_GLOBAL__sub_I_carctrl.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_carctrl.cpp", 0x976800, 76984);
}
DT_TEST(globalctor, w26_entryexits_colours,
        "_GLOBAL__sub_I_entryexits.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_entryexits.cpp", 0x981F48, 77000);
}
DT_TEST(globalctor, w26_pickups_colours,
        "_GLOBAL__sub_I_pickups.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_pickups.cpp", 0x991AA8, 77016);
}
DT_TEST(globalctor, w26_script11_colours,
        "_GLOBAL__sub_I_script11.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script11.cpp", 0xA00231, 77048);
}
DT_TEST(globalctor, w26_script12_colours,
        "_GLOBAL__sub_I_script12.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script12.cpp", 0xA00241, 77064);
}
DT_TEST(globalctor, w26_script13_colours,
        "_GLOBAL__sub_I_script13.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script13.cpp", 0xA00254, 77080);
}
DT_TEST(globalctor, w26_script4_colours,
        "_GLOBAL__sub_I_script4.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script4.cpp", 0xA00274, 77096);
}
DT_TEST(globalctor, w26_script6_colours,
        "_GLOBAL__sub_I_script6.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script6.cpp", 0xA00810, 77112);
}
DT_TEST(globalctor, w26_script7_colours,
        "_GLOBAL__sub_I_script7.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script7.cpp", 0xA00820, 77128);
}
DT_TEST(globalctor, w26_script8_colours,
        "_GLOBAL__sub_I_script8.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script8.cpp", 0xA00830, 77144);
}
DT_TEST(globalctor, w26_script9_colours,
        "_GLOBAL__sub_I_script9.cpp") {
    w26::RunColMissionL03(c, "_GLOBAL__sub_I_script9.cpp", 0xA00840, 77160);
}
DT_TEST(globalctor, w26_trafficlights_colours,
        "_GLOBAL__sub_I_trafficlights.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_trafficlights.cpp", 0xA06238,
                          "rev__ZN13gtasa_lib_l0430COLMISSIONMARKER_trafficlightsE",
                          "rev__ZN13gtasa_lib_l0429COLMISSIONARROW_trafficlightsE",
                          "rev__ZN13gtasa_lib_l0428COLMISSIONTUBE_trafficlightsE",
                          "rev__ZN13gtasa_lib_l0429COLMISSIONTORUS_trafficlightsE");
}
DT_TEST(globalctor, w26_entity_colours,
        "_GLOBAL__sub_I_Entity.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Entity.cpp", 0xBC0FAC,
                          "rev__ZN13gtasa_lib_l0423COLMISSIONMARKER_EntityE",
                          "rev__ZN13gtasa_lib_l0422COLMISSIONARROW_EntityE",
                          "rev__ZN13gtasa_lib_l0421COLMISSIONTUBE_EntityE",
                          "rev__ZN13gtasa_lib_l0422COLMISSIONTORUS_EntityE");
}
DT_TEST(globalctor, w26_game_colours,
        "_GLOBAL__sub_I_Game.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Game.cpp", 0xBC2400,
                          "rev__ZN13gtasa_lib_l0421COLMISSIONMARKER_GameE",
                          "rev__ZN13gtasa_lib_l0420COLMISSIONARROW_GameE",
                          "rev__ZN13gtasa_lib_l0419COLMISSIONTUBE_GameE",
                          "rev__ZN13gtasa_lib_l0420COLMISSIONTORUS_GameE");
}
DT_TEST(globalctor, w26_main_colours,
        "_GLOBAL__sub_I_Main.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Main.cpp", 0xBC2764,
                          "rev__ZN13gtasa_lib_l0421COLMISSIONMARKER_MainE",
                          "rev__ZN13gtasa_lib_l0420COLMISSIONARROW_MainE",
                          "rev__ZN13gtasa_lib_l0419COLMISSIONTUBE_MainE",
                          "rev__ZN13gtasa_lib_l0420COLMISSIONTORUS_MainE");
}
DT_TEST(globalctor, w26_renderer_colours,
        "_GLOBAL__sub_I_Renderer.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Renderer.cpp", 0xBCF8C0,
                          "rev__ZN13gtasa_lib_l0425COLMISSIONMARKER_RendererE",
                          "rev__ZN13gtasa_lib_l0424COLMISSIONARROW_RendererE",
                          "rev__ZN13gtasa_lib_l0423COLMISSIONTUBE_RendererE",
                          "rev__ZN13gtasa_lib_l0424COLMISSIONTORUS_RendererE");
}
DT_TEST(globalctor, w26_timer_colours,
        "_GLOBAL__sub_I_Timer.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Timer.cpp", 0xBDC548,
                          "rev__ZN13gtasa_lib_l0422COLMISSIONMARKER_TimerE",
                          "rev__ZN13gtasa_lib_l0421COLMISSIONARROW_TimerE",
                          "rev__ZN13gtasa_lib_l0420COLMISSIONTUBE_TimerE",
                          "rev__ZN13gtasa_lib_l0421COLMISSIONTORUS_TimerE");
}
DT_TEST(globalctor, w26_netmessages_colours,
        "_GLOBAL__sub_I_NetMessages.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_NetMessages.cpp", 0xC31CCC,
                          "rev__ZN13gtasa_lib_l0428COLMISSIONMARKER_NetMessagesE",
                          "rev__ZN13gtasa_lib_l0427COLMISSIONARROW_NetMessagesE",
                          "rev__ZN13gtasa_lib_l0426COLMISSIONTUBE_NetMessagesE",
                          "rev__ZN13gtasa_lib_l0427COLMISSIONTORUS_NetMessagesE");
}
DT_TEST(globalctor, w26_network_colours,
        "_GLOBAL__sub_I_network.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_network.cpp", 0xC31CDC,
                          "rev__ZN13gtasa_lib_l0424COLMISSIONMARKER_networkE",
                          "rev__ZN13gtasa_lib_l0423COLMISSIONARROW_networkE",
                          "rev__ZN13gtasa_lib_l0422COLMISSIONTUBE_networkE",
                          "rev__ZN13gtasa_lib_l0423COLMISSIONTORUS_networkE");
}
DT_TEST(globalctor, w26_handobject_colours,
        "_GLOBAL__sub_I_HandObject.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_HandObject.cpp", 0xC326F4,
                          "rev__ZN13gtasa_lib_l0427COLMISSIONMARKER_HandObjectE",
                          "rev__ZN13gtasa_lib_l0426COLMISSIONARROW_HandObjectE",
                          "rev__ZN13gtasa_lib_l0425COLMISSIONTUBE_HandObjectE",
                          "rev__ZN13gtasa_lib_l0426COLMISSIONTORUS_HandObjectE");
}
DT_TEST(globalctor, w26_object_colours,
        "_GLOBAL__sub_I_Object.cpp") {
    w26::RunColMissionL04(c, "_GLOBAL__sub_I_Object.cpp", 0xC32704,
                          "rev__ZN13gtasa_lib_l0423COLMISSIONMARKER_ObjectE",
                          "rev__ZN13gtasa_lib_l0422COLMISSIONARROW_ObjectE",
                          "rev__ZN13gtasa_lib_l0421COLMISSIONTUBE_ObjectE",
                          "rev__ZN13gtasa_lib_l0422COLMISSIONTORUS_ObjectE");
}
// --- VehicleModelInfo (fix Put32, berklaim) ---------------------------
// Asli 0x23444C: ldr x8 GOT 0x84CDC8 (GLOB_DAT ms_linkedUpgrades
// 0xB8DAB8, ukuran symtab 124=0x7C), str wzr [x8+0x78], ret.
// Rev L04: Put32 di +0x78 sesudah fix (semula Put64 OOB 4B).
DT_TEST(globalctor, w26_vehicle_model_info,
        "_GLOBAL__sub_I_VehicleModelInfo.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_VehicleModelInfo.cpp";
    s.objs = {{0xB8DAB8, "rev__ZN17CVehicleModelInfo17ms_linkedUpgradesE", 0, 0x7C}};
    w26::RunCase(c, s);
}
// --- Tier store-skalar/container/registrasi (64 klaim) ---------------
// Bukti per ctor (disasm asli + source rev): panggilan hanya
// __cxa_atexit/memset/CRGBA atau tidak ada; store konstanta ke
// objek .bss terpetakan di bawah; registrasi persis urutan
// disasm. Alamat/ukuran objek dari symtab/relokasi GOT asli;
// offset L03 dari layout Globals; nama rev dari asm-label/
// namespace chunk (L03 g_globals, L04/L05/L06 storage, os_base).
// Container16 = stp xzr,xzr 16B + satu registrasi dtor container.
DT_TEST(globalctor, w26_emuimmrendering_desc,
        "_GLOBAL__sub_I_EmuImmRendering.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_EmuImmRendering.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x890260, 0, 140), w26::L03Obj(0x8902EC, 140, 16)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_emulighting_floats,
        "_GLOBAL__sub_I_EmuLighting.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_EmuLighting.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x890300, 436, 864), w26::L03Obj(0x890720, 1300, 16), w26::L03Obj(0x890730, 1316, 16), w26::L03Obj(0x890740, 1332, 16), w26::L03Obj(0x890750, 1348, 16), w26::L03Obj(0x890760, 1364, 16)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_emumatrices_stacks,
        "_GLOBAL__sub_I_EmuMatrices.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_EmuMatrices.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x89077C, 1380, 548), w26::L03Obj(0x8909A0, 1928, 548), w26::L03Obj(0x890BC4, 2476, 548), w26::L03Obj(0x890DE8, 3024, 548)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_implarrays_container,
        "_GLOBAL__sub_I_ImplArrays.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ImplArrays.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x891088, 3572, 224)};
    s.exps = {w26::L03Reg(0x2508E0, 0x891088, 0, 3572)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_rqes2buffer_desc,
        "_GLOBAL__sub_I_RQES2Buffer.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_RQES2Buffer.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8960A4, 156, 140)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_rqes2shader_containers,
        "_GLOBAL__sub_I_RQES2Shader.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_RQES2Shader.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x896158, 3796, 20), w26::L03Obj(0x896170, 3816, 16), w26::L03Obj(0x896180, 3832, 16)};
    s.exps = {w26::L03Reg(0x263144, 0x896170, 1, 3816), w26::L03Reg(0x263144, 0x896180, 1, 3832)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_rqbuffer_desc,
        "_GLOBAL__sub_I_RQBuffer.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_RQBuffer.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x89A258, 296, 140)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_batexdb_containers,
        "_GLOBAL__sub_I_batexdb_runtime.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_batexdb_runtime.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x89AA08, 3896, 16), w26::L03Obj(0x89AA18, 3912, 16), w26::L03Obj(0x89AA70, 3928, 16)};
    s.exps = {w26::L03Reg(0x287CAC, 0x89AA08, 3, 3896), w26::L03Reg(0x287CAC, 0x89AA18, 3, 3912), w26::L03Reg(0x287CE0, 0x89AA70, 4, 3928)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_aemp3_containers,
        "_GLOBAL__sub_I_AEMP3BankLoader.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEMP3BankLoader.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8BE308, 3944, 16), w26::L03Obj(0x8BE348, 3960, 16), w26::L03Obj(0x8BE358, 3976, 16)};
    s.exps = {w26::L03Reg(0x338878, 0x8BE308, 5, 3944), w26::L03Reg(0x3388AC, 0x8BE348, 6, 3960), w26::L03Reg(0x3388AC, 0x8BE358, 6, 3976)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_oal_containers,
        "_GLOBAL__sub_I_OALManagement.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_OALManagement.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8BE378, 3992, 16), w26::L03Obj(0x8BE398, 4008, 16)};
    s.exps = {w26::L03Reg(0x33A90C, 0x8BE378, 7, 3992), w26::L03Reg(0x33A940, 0x8BE398, 8, 4008)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_touchinterface_array,
        "_GLOBAL__sub_I_TouchInterface.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TouchInterface.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8D2600, 4232, 2208), w26::L03Obj(0x8D2EA8, 6440, 32), w26::L03Obj(0x8D2EC8, 6472, 32)};
    s.exps = {w26::L03RegNull(0x2329C4, 10)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_widgetlistshop_array,
        "_GLOBAL__sub_I_WidgetListShop.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WidgetListShop.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8D8EDC, 6552, 70400)};
    s.exps = {w26::L03RegNull(0x232C34, 12)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pcgrassrenderer_scalar,
        "_GLOBAL__sub_I_PC_GrassRenderer.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PC_GrassRenderer.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8EAC50, 77176, 3376)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pcplantsmgr_colour_regs,
        "_GLOBAL__sub_I_PC_PlantsMgr.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PC_PlantsMgr.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x8EB98A, 80552, 4)};
    s.exps = {w26::L03RegNull(0x232E00, 13), w26::L03RegNull(0x232E04, 14)};
    s.expCrgbaCalls = 1;
    s.crgbaArgs[0] = s.crgbaArgs[1] = s.crgbaArgs[2] = s.crgbaArgs[3] = 255;
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_gamelogic_slots_areas,
        "_GLOBAL__sub_I_gamelogic.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_gamelogic.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x982278, 82352, 416), w26::L03Obj(0x982420, 82768, 108), w26::L03Obj(0x982490, 82876, 120)};
    s.exps = {w26::L03RegNull(0x2332A0, 17)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pathfind_nodes,
        "_GLOBAL__sub_I_pathfind.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_pathfind.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x98B688, 95196, 4), w26::L03Obj(0x98B698, 95200, 20000), w26::L03Obj(0x9904BC, 115200, 128), w26::L03Obj(0x990ABC, 115328, 32)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_roadblocks_nodes,
        "_GLOBAL__sub_I_roadblocks.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_roadblocks.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0x99A5E4, 119368, 1300)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_setpieces_array,
        "_GLOBAL__sub_I_setpieces.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_setpieces.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0xA00858, 123696, 6720)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_floater_buoyancy,
        "_GLOBAL__sub_I_Floater.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Floater.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0xCA6760, 130536, 224)};
    s.exps = {w26::L03Reg(0x693258, 0xCA6760, 23, 130536)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_glass_panes,
        "_GLOBAL__sub_I_glass.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_glass.cpp";
    s.bindL03Hooks = true;
    s.objs = {w26::L03Obj(0xCE1C88, 130760, 5400)};
    s.exps = {w26::L03RegNull(0x239240, 24)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_native_container,
        "_GLOBAL__sub_I_native.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_native.cpp";
    s.objs = {{0x89B288, "rev_streams", 0, 16}};
    s.exps = {w26::RevReg(0x2CB4C4, 0x89B288, "rev__ZN7OSArrayI24_rpGeometryStreamBuilderED2Ev", "rev_streams")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_hid_container,
        "_GLOBAL__sub_I_HID.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_HID.cpp";
    s.objs = {{0x8BE718, "rev__ZN4CHID14m_MappingPairsE", 0, 16}};
    s.exps = {w26::RevReg(0x3472F4, 0x8BE718, "rev__ZN7OSArrayI11MappingPairED2Ev", "rev__ZN4CHID14m_MappingPairsE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_hidkeyboard_container,
        "_GLOBAL__sub_I_HIDKeyboard.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_HIDKeyboard.cpp";
    s.objs = {{0x8BE730, "rev__ZN12CHIDKeyboard10m_KeyPairsE", 0, 16}};
    s.exps = {w26::RevReg(0x351590, 0x8BE730, "rev__ZN7OSArrayI7KeyPairED2Ev", "rev__ZN12CHIDKeyboard10m_KeyPairsE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_oswrapperint_containers,
        "_GLOBAL__sub_I_OSWrapperInt.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_OSWrapperInt.cpp";
    s.objs = {{0x8B4EBC, "rev_Points", 0, 56}, {0x8B4FF8, "rev_queries", 0, 16}, {0x8B5010, "rev__ZN7ZIPFile12storageFilesE", 0, 16}, {0x8B5028, "rev_pointers", 0, 480}, {0x8B5208, "rev_keys", 0, 2152}, {0x8B5A70, "rev_gamepads", 0, 1568}, {0x8B6098, "rev__ZL11assetsFiles", 0, 16}};
    s.exps = {w26::RevReg(0x33682C, 0x8B4FF8, "rev__ZN7OSArrayIP18LeaderboardQueryStED2Ev", "rev_queries"), w26::RevReg(0x336860, 0x8B5010, "rev__ZN7OSArrayIP7ZIPFileED2Ev", "rev__ZN7ZIPFile12storageFilesE"), w26::RevReg(0x232464, 0x0, "rev__ZN13gtasa_lib_l4424GlobalArrayDtor_pointersE", nullptr), w26::RevReg(0x336894, 0x8B5208, "rev__ZN15ButtonContainerILi100EED2Ev", "rev_keys"), w26::RevReg(0x2324E4, 0x0, "rev__ZN13gtasa_lib_l4428GlobalArrayDtor_OSWrapperIntE", nullptr), w26::RevReg(0x336FC4, 0x8B6098, "rev__ZN7OSArrayIPcED2Ev", "rev__ZL11assetsFiles")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_events_queues,
        "_GLOBAL__sub_I_Events.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Events.cpp";
    s.objs = {{0xA064A0, "rev__ZN24CInformFriendsEventQueue22ms_informFriendsEventsE", 0, 192}, {0xA06560, "rev__ZN22CInformGroupEventQueue20ms_informGroupEventsE", 0, 256}};
    s.exps = {w26::RevReg(0x233CD4, 0x0, "rev__ZN13gtasa_lib_l0430GlobalArrayDtor_Events_friendsE", nullptr), w26::RevReg(0x233E94, 0x0, "rev__ZN13gtasa_lib_l0428GlobalArrayDtor_Events_groupE", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_modelinfoaccel_scalar,
        "_GLOBAL__sub_I_ModelInfoAccel.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ModelInfoAccel.cpp";
    s.objs = {{0xB8D7E8, "rev_gModelInfoAccelerator", 0, 32}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_aesoundmanager_array,
        "_GLOBAL__sub_I_AESoundManager.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AESoundManager.cpp";
    s.objs = {{0xBAC900, "rev_AESoundManager", 0, 39648}};
    s.exps = {w26::RevReg(0x484EF4, 0xBAC900, "rev__ZN15CAESoundManagerD2Ev", "rev_AESoundManager")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pad_states,
        "_GLOBAL__sub_I_Pad.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Pad.cpp";
    s.objs = {{0xBC2994, "rev__ZN4CPad13vecMouseDeltaE", 0, 8}, {0xBC299C, "rev__ZN4CPad12vecLastMouseE", 0, 8}, {0xBC29A4, "rev__ZN4CPad26PCTempMouseControllerStateE", 0, 20}, {0xBC29B8, "rev__ZN4CPad23NewMouseControllerStateE", 0, 20}, {0xBC29CC, "rev__ZN4CPad23OldMouseControllerStateE", 0, 20}, {0xBC29E0, "rev_Pads", 0, 688}, {0xBC2CEC, "rev__ZN13gtasa_lib_l048vecDebugE", 0, 8}};
    s.exps = {w26::RevReg(0x234F80, 0x0, "rev__ZN13gtasa_lib_l0419GlobalArrayDtor_PadE", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_player_colours_nullvec,
        "_GLOBAL__sub_I_player.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_player.cpp";
    s.objs = {{0xBC3AD8, "rev__ZN13gtasa_lib_l0423COLMISSIONMARKER_playerE", 0, 4}, {0xBC3ADC, "rev__ZN13gtasa_lib_l0422COLMISSIONARROW_playerE", 0, 4}, {0xBC3AE0, "rev__ZN13gtasa_lib_l0421COLMISSIONTUBE_playerE", 0, 4}, {0xBC3AE4, "rev__ZN13gtasa_lib_l0422COLMISSIONTORUS_playerE", 0, 4}, {0xBC3B00, "rev__ZN13gtasa_lib_l047NullVecE", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_timecycle_grades,
        "_GLOBAL__sub_I_TimeCycle.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TimeCycle.cpp";
    s.objs = {{0xBD75C8, "rev__ZN10CTimeCycle16m_CurrentColoursE", 0, 220}, {0xBDA050, "rev__ZN10CTimeCycle11m_vRedGradeE", 0, 2944}, {0xBDABD0, "rev__ZN10CTimeCycle13m_vGreenGradeE", 0, 2944}, {0xBDB750, "rev__ZN10CTimeCycle12m_vBlueGradeE", 0, 2944}, {0xBDC528, "rev__ZN10CTimeCycle18m_BelowHorizonGreyE", 0, 4}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_hudcolour_scalar,
        "_GLOBAL__sub_I_hud_colour.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_hud_colour.cpp";
    s.objs = {{0xC20E91, "rev_HudColour", 0, 64}};
    s.exps = {w26::RevReg(0x51FF4C, 0xC20E91, "rev__ZN11CHudColoursD2Ev", "rev_HudColour")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_breakobject_array,
        "_GLOBAL__sub_I_BreakObject.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_BreakObject.cpp";
    s.objs = {{0xC31CF0, "rev_g_breakMan", 0, 2560}};
    s.exps = {w26::RevReg(0x53AFCC, 0xC31CF0, "rev__ZN14BreakManager_cD2Ev", "rev_g_breakMan")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_octtree_pool,
        "_GLOBAL__sub_I_OctTree.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_OctTree.cpp";
    s.objs = {{0xC43638, "rev__ZN13gtasa_lib_l0412gOctTreePoolE", 0, 32}};
    s.exps = {w26::RevReg(0x54790C, 0xC43638, "rev__ZN5CPoolI8COctTreeS0_ED2Ev", "rev__ZN13gtasa_lib_l0412gOctTreePoolE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_initoverlay_colours,
        "_GLOBAL__sub_I_Init_overlay.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Init_overlay.cpp";
    s.objs = {{0xC55B78, "rev__ZN13gtasa_lib_l0519L05Col_Init_overlayE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_genericgamestorage_colours,
        "_GLOBAL__sub_I_GenericGameStorage_overlap.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_GenericGameStorage_overlap.cpp";
    s.objs = {{0xC885C4, "rev__ZN13gtasa_lib_l0533L05Col_GenericGameStorage_overlapE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pedfight_colours,
        "_GLOBAL__sub_I_PedFight.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PedFight.cpp";
    s.objs = {{0xC89C00, "rev__ZN13gtasa_lib_l0515L05Col_PedFightE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_population_colours,
        "_GLOBAL__sub_I_Population.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Population.cpp";
    s.objs = {{0xC90A50, "rev__ZN13gtasa_lib_l0517L05Col_PopulationE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_taskcar_colours,
        "_GLOBAL__sub_I_TaskCar.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskCar.cpp";
    s.objs = {{0xC9EC10, "rev__ZN13gtasa_lib_l0514L05Col_TaskCarE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_birds_colours,
        "_GLOBAL__sub_I_birds.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_birds.cpp";
    s.objs = {{0xCC4B08, "rev__ZN13gtasa_lib_l0512L05Col_birdsE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_clouds_colours,
        "_GLOBAL__sub_I_clouds.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_clouds.cpp";
    s.objs = {{0xCC4CC8, "rev__ZN13gtasa_lib_l0513L05Col_cloudsE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_coronas_colours,
        "_GLOBAL__sub_I_Coronas.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Coronas.cpp";
    s.objs = {{0xCC6A08, "rev__ZN13gtasa_lib_l0514L05Col_CoronasE", 0, 16}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_savegame_colours_duppos,
        "_GLOBAL__sub_I_savegame_overlay.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_savegame_overlay.cpp";
    s.objs = {{0xC885E0, "rev__ZN13gtasa_lib_l0523L05Col_savegame_overlayE", 0, 16}, {0xC88630, "rev__ZN13gtasa_lib_l059L05DupPosE", 0, 276}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_gangs_array,
        "_GLOBAL__sub_I_Gangs.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Gangs.cpp";
    s.objs = {{0xC88744, "rev__ZN6CGangs4GangE", 0, 160}};
    s.exps = {w26::L05Reg(0x236B80, 0x0, "__cxx_global_array_dtor@0x236b80", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_ped_colours_bones,
        "_GLOBAL__sub_I_Ped.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Ped.cpp";
    s.objs = {{0xC887F0, "rev__ZN13gtasa_lib_l0510L05Col_PedE", 0, 16}, {0xC88D98, "rev_aStdBonePosisions", 0, 3636}, {0xC88D8C, "rev_vecTestTemp", 0, 12}, {0xC88800, "rev__ZN13gtasa_lib_l0526L05VecVehicleSeatPosOffsetE", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pedattractor_containers,
        "_GLOBAL__sub_I_PedAttractor.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PedAttractor.cpp";
    s.objs = {{0xC89BD0, "rev__ZN13CPedAttractor8ms_tasksE", 0, 16}, {0xC89BE0, "rev__ZN20CPedShelterAttractor16ms_displacementsE", 0, 16}};
    s.exps = {w26::L05Reg(0x5A4DFC, 0xC89BD0, "_ZN6SArrayIPK5CTaskED2Ev", "rev__ZN13CPedAttractor8ms_tasksE"), w26::L05Reg(0x5A4E30, 0xC89BE0, "_ZN6SArrayI7CVectorED2Ev", "rev__ZN20CPedShelterAttractor16ms_displacementsE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_pedtaskrecord_array,
        "_GLOBAL__sub_I_PedTaskRecord.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PedTaskRecord.cpp";
    s.objs = {{0xC8C8D8, "rev__ZN22CPedScriptedTaskRecord16ms_scriptedTasksE", 0, 5120}};
    s.exps = {w26::L05Reg(0x237320, 0x0, "__cxx_global_array_dtor@0x237320", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_cover_list,
        "_GLOBAL__sub_I_cover.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_cover.cpp";
    s.objs = {{0xC9C338, "rev__ZN6CCover26m_ListOfProcessedBuildingsE", 0, 8}};
    s.exps = {w26::L05Reg(0x512054, 0xC9C338, "_ZN18CPtrListDoubleLinkD2Ev", "rev__ZN6CCover26m_ListOfProcessedBuildingsE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_taskgoto_routes,
        "_GLOBAL__sub_I_TaskGoTo.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskGoTo.cpp";
    s.objs = {{0xC9EC70, "rev__ZN13gtasa_lib_l0516L05GPedIkDiffDotE", 0, 4}, {0xC9EC74, "rev__ZN28CTaskComplexFollowPointRoute13ms_pointRouteE", 0, 100}, {0xC9ECE8, "rev__ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE", 0, 420}};
    s.exps = {w26::L05Reg(0x63E154, 0xC9ECE8, "_ZN12CPatrolRouteD2Ev", "rev__ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_taskseekentity_offsets,
        "_GLOBAL__sub_I_TaskSeekEntity.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskSeekEntity.cpp";
    s.objs = {{0xC9F594, "rev__ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE", 0, 132}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_formation_arrays,
        "_GLOBAL__sub_I_formation.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_formation.cpp";
    s.objs = {{0xC9F618, "rev__ZN10CFormation14m_DestinationsE", 0, 316}, {0xC9F758, "rev__ZN10CFormation17m_DestinationPedsE", 0, 248}, {0xC9F850, "rev__ZN10CFormation6m_PedsE", 0, 248}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_messages_briefs,
        "_GLOBAL__sub_I_messages.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_messages.cpp";
    s.objs = {{0xCA04C8, "rev__ZN9CMessages14PreviousBriefsE", 0, 960}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_text_scalar,
        "_GLOBAL__sub_I_text.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_text.cpp";
    s.objs = {{0xCA0888, "rev_TheText", 0, 2736}, {0xCA1BD0, "rev_GxtErrorString", 0, 50}};
    s.exps = {w26::L05Reg(0x66E484, 0xCA0888, "_ZN5CTextD2Ev", "rev_TheText")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_automobile_colours_vecs,
        "_GLOBAL__sub_I_Automobile.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Automobile.cpp";
    s.objs = {{0xCA1E08, "rev__ZN13gtasa_lib_l0517L05Col_AutomobileE", 0, 16}, {0xCA1E28, "rev_DOZER_COL_PIVOT", 0, 12}, {0xCA20B0, "rev__ZN13gtasa_lib_l0518L05VecTurretCentreE", 0, 12}, {0xCA20BC, "rev__ZN13gtasa_lib_l0515L05VecBarrelEndE", 0, 12}, {0xCA20C8, "rev__ZN13gtasa_lib_l0512L05VecTurbarE", 0, 12}, {0xCA1E1C, "rev_PACKER_COL_PIVOT", 0, 12}, {0xCA20D4, "rev_TIGER_GUN_POS", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_bike_colours_vecs,
        "_GLOBAL__sub_I_Bike.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Bike.cpp";
    s.objs = {{0xCA20E0, "rev__ZN13gtasa_lib_l0511L05Col_BikeE", 0, 16}, {0xCA20F0, "rev_vecTestResistance", 0, 12}, {0xCA2698, "rev_vecBmxHandleBarPos", 0, 12}, {0xCA26A4, "rev_vecMtbHandleBarPos", 0, 12}, {0xCA26B0, "rev_vecChopperHandleBarPos", 0, 12}, {0xCA26BC, "rev_vecTweakHandleBarPos", 0, 12}, {0xCA26C8, "rev_vecTweakHandleBarPos2", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_heli_vec,
        "_GLOBAL__sub_I_Heli.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Heli.cpp";
    s.objs = {{0xCB2FB4, "rev__ZN11CAutomobile15vecHunterGunPosE", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_planes_colours_vec,
        "_GLOBAL__sub_I_Planes.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Planes.cpp";
    s.objs = {{0xCB2FC0, "rev__ZN13gtasa_lib_l0513L05Col_PlanesE", 0, 16}, {0xCB2FDC, "rev__ZN13gtasa_lib_l0526L05VecRCBaronGunPos_PlanesE", 0, 12}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_vehicleanimgroup_array,
        "_GLOBAL__sub_I_VehicleAnimGroupData.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_VehicleAnimGroupData.cpp";
    s.objs = {{0xCB33E8, "rev__ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE", 0, 4440}};
    s.exps = {w26::L05Reg(0x238280, 0x0, "__cxx_global_array_dtor@0x238280", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_waterlevel_colours,
        "_GLOBAL__sub_I_WaterLevel.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WaterLevel.cpp";
    s.objs = {{0xCBCD0C, "rev__ZN11CWaterLevel13m_WaterFogColE", 0, 4}, {0xCBCD10, "rev__ZN11CWaterLevel19m_WaterFogInsideColE", 0, 4}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_2deffect_arrays,
        "_GLOBAL__sub_I_2dEffect.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_2dEffect.cpp";
    s.objs = {{0xCC0BC4, "rev__ZN18CScripted2dEffects12ms_userListsE", 0, 2304}, {0xCC24C8, "rev__ZN18CScripted2dEffects14ms_effectPairsE", 0, 9472}};
    s.exps = {w26::L05Reg(0x2385E8, 0x0, "__cxx_global_array_dtor@0x2385e8", nullptr), w26::L05Reg(0x2385EC, 0x0, "__cxx_global_array_dtor.3@0x2385ec", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_fluff_escalators,
        "_GLOBAL__sub_I_fluff.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_fluff.cpp";
    s.objs = {{0xCC7F18, "rev__ZN11CEscalators6aArrayE", 0, 16640}};
    s.exps = {w26::L05Reg(0x238EB4, 0x0, "__cxx_global_array_dtor@0x238eb4", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_realtimeshadow_scalar,
        "_GLOBAL__sub_I_RealTimeShadow.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_RealTimeShadow.cpp";
    s.objs = {{0xCEB040, "rev_g_realTimeShadowMan", 0, 368}};
    s.exps = {w26::L05Reg(0x6DC9C8, 0xCEB040, "_ZN22CRealTimeShadowManagerD2Ev", "rev_g_realTimeShadowMan")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_skidmarks_colours,
        "_GLOBAL__sub_I_skidmarks.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_skidmarks.cpp";
    s.objs = {{0xCFA418, "rev_SKID_COLOR_DEFAULT", 0, 4}, {0xCFA41C, "rev_SKID_COLOR_SAND", 0, 4}, {0xCFA420, "rev_SKID_COLOR_MUD", 0, 4}, {0xCFA424, "rev_SKID_COLOR_BLOOD", 0, 4}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_specialfx_markers,
        "_GLOBAL__sub_I_specialfx.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_specialfx.cpp";
    s.objs = {{0xCFA4F0, "rev__ZN13gtasa_lib_l0626COLMISSIONMARKER_specialfxE", 0, 4}, {0xCFA4F4, "rev__ZN13gtasa_lib_l0625COLMISSIONARROW_specialfxE", 0, 4}, {0xCFA4F8, "rev__ZN13gtasa_lib_l0624COLMISSIONTUBE_specialfxE", 0, 4}, {0xCFA4FC, "rev__ZN13gtasa_lib_l0625COLMISSIONTORUS_specialfxE", 0, 4}, {0xCFBB60, "rev__ZN10C3dMarkers14m_aMarkerArrayE", 0, 5888}, {0xCFD264, "rev__ZN10C3dMarkers12m_colDiamondE", 0, 4}};
    s.exps = {w26::RevReg(0x2398D4, 0x0, "rev__ZN13gtasa_lib_l0625GlobalArrayDtor_specialfxE", nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_osw_scalar,
        "_GLOBAL__sub_I_osw.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_osw.cpp";
    s.objs = {{0xD3D644, "rev_AllValidWinJoys", 0, 32}, {0xD3D6B8, "rev_MarketingCamBaseRotation", 0, 80}};
    s.exps = {w26::RevReg(0x537438, 0xD3D6B8, "rev__ZN7CMatrixD1Ev", "rev_MarketingCamBaseRotation")};
    w26::RunCase(c, s);
}
