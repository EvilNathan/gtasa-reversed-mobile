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
//     semua objek subset ini di .bss asli 0x88F8C0..0xD2DE90 dan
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
constexpr unsigned kBssLo = 0x88F8C0, kBssHi = 0xD2DE90;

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
    // disassembly/source (dan karenanya satu sama lain).
    const ExpReg& e = spec.exp;
    size_t expCount = e.origDtorVaddr ? 1 : 0;
    c.check(orig.regs.size() == expCount, "jumlah registrasi orig");
    c.check(rev.regs.size() == expCount, "jumlah registrasi rev");
    if (expCount == 1 && orig.regs.size() == 1 && rev.regs.size() == 1) {
        const Reg& o = orig.regs[0];
        const Reg& r = rev.regs[0];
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
