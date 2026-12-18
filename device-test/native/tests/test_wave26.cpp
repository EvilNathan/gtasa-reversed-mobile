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
// didukung Spec::exps.
//
// Tier ctor-eksternal/vtable/mutable-read (49 klaim lagi, total
// 145 dari 147): panggilan eksternal kedua sisi di-patch slot GOT
// PLT-nya (asli: nama mangled; rev: rev_<nama>, atau hook L03)
// ke trampolin perekam yang mencatat urutan panggilan (indeks +
// alamat objek ternormalisasi ke vaddr asli + argumen) sebagai
// hash+jumlah, lalu memanggil fungsi ASLI yang sama pada objek
// sisi itu — dependensi eksternal ditahan konstan persis, yang
// diuji badan chunk-nya (pola CRGBA, digeneralisasi). Store
// vtable chunk dinormalisasi PtrCheck (asli = base+vtable+0x10
// dari disasm, rev = rev__ZTV...+0x10, lalu byte di-nol-kan
// sebelum banding); pointer-ke-objek-sendiri (PedGroup) dicek
// identitasnya per sisi. Baca state mutable chunk (Widget/
// LoadMonitor/boat/PostEffects/Shadows) di-seed: byte input
// disalin dari alamat asli ke storage rev sebelum sisi rev.
// malloc (AEStreamingChannel) di-patch ke perekam yang
// mengembalikan sentinel yang sama kedua sisi + mencatat ukuran.
// Ctor eksternal yang read-modify-write byte objeknya
// (CColModel/CCollisionData/CPlayerInfo/CInterestingEvents, dan
// chunk Fire) memakai run ketiga seed 0 (keadaan BSS awal) untuk
// byte efektif. Snapshot segmen RW kini kedua DSO tiap run,
// jadi store eksternal ke global DSO lain ikut tertangkap diff.
// Syarat per ctor (bukti disasm asli + badan eksternal + source
// rev): eksternal hanya menulis di dalam objek terpetakan
// (atau membaca global yang ditahan konstan oleh trampolin),
// tanpa alloc/thread/rand/global-write. Sisa 2 tidak diklaim:
// Camera (CCam::Init menulis gIdleCam/currentPad/global lain +
// rand + GetPad) dan Frontend (CMenuManager ctor menulis
// global audio/camera/vehicle + GetRandomNumberInRange).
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
// Perekam panggilan eksternal (tier ctor-eksternal): trampolin
// per indeks mencatat hash urutan panggilan lalu memanggil
// fungsi asli yang sama. maps = rentang objek sisi yang sedang
// jalan, untuk normalisasi alamat objek ke vaddr asli.
struct ExtState {
    void* target[8] = {};
    int kind[8] = {}; // 0=void(void*), 1=malloc, 2=void(void*,float)
    int count = 0;
    int per[8] = {};
    uint64_t hash = 1469598103934665603ull;
    struct Map {
        uintptr_t lo = 0;
        unsigned vaddr = 0;
        size_t size = 0;
    };
    Map maps[24];
    int nmaps = 0;
    uintptr_t base = 0;
};
// Satu-satunya state adapter yang ditulis selama panggilan ctor;
// rentangnya dikecualikan dari diff segmen rev.
struct Recorder {
    Reg regs[64];
    int nregs = 0;
    CrgbaCall crgba[64];
    int ncrgba = 0;
    ExtState ext;
};
Recorder g_rec;

void RecordExt(int idx, void* obj, uint64_t arg) {
    ExtState& e = g_rec.ext;
    uint64_t norm = 0;
    if (obj) {
        uintptr_t p = reinterpret_cast<uintptr_t>(obj);
        norm = 0x8000000000000000ull | (p - e.base);
        for (int i = 0; i < e.nmaps; ++i)
            if (p >= e.maps[i].lo && p < e.maps[i].lo + e.maps[i].size)
                norm = e.maps[i].vaddr + (p - e.maps[i].lo);
    }
    uint64_t mix = norm ^ (arg + 0x9E3779B97F4A7C15ull) ^
                   (uint64_t)(idx + 1) * 0xBF58476D1CE4E5B9ull;
    for (int i = 0; i < 8; ++i) {
        e.hash ^= (mix >> (i * 8)) & 0xFF;
        e.hash *= 1099511628211ull;
    }
    ++e.count;
    if (idx >= 0 && idx < 8) ++e.per[idx];
}
template <int N>
void ExtTramp(void* obj) {
    RecordExt(N, obj, 0);
    auto fn = reinterpret_cast<void (*)(void*)>(g_rec.ext.target[N]);
    if (fn) fn(obj);
}
template <int N>
void ExtTrampF(void* obj, float f) {
    uint32_t bits = 0;
    std::memcpy(&bits, &f, 4);
    RecordExt(N, obj, bits);
    auto fn = reinterpret_cast<void (*)(void*, float)>(g_rec.ext.target[N]);
    if (fn) fn(obj, f);
}
template <int N>
void* ExtTrampMalloc(size_t n) {
    RecordExt(N, nullptr, n);
    alignas(16) static char sentinel[64];
    return sentinel;
}
void* ExtTrampPtr(int idx, int kind) {
    switch (idx) {
    case 0: return kind == 1 ? (void*)&ExtTrampMalloc<0>
                  : kind == 2 ? (void*)&ExtTrampF<0> : (void*)&ExtTramp<0>;
    case 1: return kind == 1 ? (void*)&ExtTrampMalloc<1>
                  : kind == 2 ? (void*)&ExtTrampF<1> : (void*)&ExtTramp<1>;
    case 2: return kind == 1 ? (void*)&ExtTrampMalloc<2>
                  : kind == 2 ? (void*)&ExtTrampF<2> : (void*)&ExtTramp<2>;
    case 3: return kind == 1 ? (void*)&ExtTrampMalloc<3>
                  : kind == 2 ? (void*)&ExtTrampF<3> : (void*)&ExtTramp<3>;
    case 4: return kind == 1 ? (void*)&ExtTrampMalloc<4>
                  : kind == 2 ? (void*)&ExtTrampF<4> : (void*)&ExtTramp<4>;
    case 5: return kind == 1 ? (void*)&ExtTrampMalloc<5>
                  : kind == 2 ? (void*)&ExtTrampF<5> : (void*)&ExtTramp<5>;
    case 6: return kind == 1 ? (void*)&ExtTrampMalloc<6>
                  : kind == 2 ? (void*)&ExtTrampF<6> : (void*)&ExtTramp<6>;
    default: return kind == 1 ? (void*)&ExtTrampMalloc<7>
                  : kind == 2 ? (void*)&ExtTrampF<7> : (void*)&ExtTramp<7>;
    }
}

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
    // Slot GOT per nama simbol JMPREL (patch perekam eksternal).
    std::vector<std::pair<std::string, void**>> jmpByName;
    void** Slot(const char* name) const {
        for (const auto& kv : jmpByName)
            if (kv.first == name) return kv.second;
        return nullptr;
    }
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
        out.jmpByName.push_back(
            {name, reinterpret_cast<void**>(out.base + rel->r_offset)});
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
// Panggilan eksternal yang di-patch ke trampolin perekam.
// Sisi asli: slot GOT origName; sisi rev: slot GOT
// revName (nullptr = "rev_"+origName) atau hook L03 pada
// offset l03Hook (>=0). Trampolin memanggil fungsi asli di
// origAddr (0 untuk malloc: sentinel + catat ukuran).
struct ExtSpec {
    const char* origName;
    unsigned origAddr;
    const char* revName = nullptr;
    int kind = 0; // 0=void(void*), 1=malloc, 2=void(void*,float)
    int l03Hook = -1;
};
// Store pointer yang nilainya beda base antar sisi: vtable
// (origVtable != 0: asli base+origVtable+0x10, rev
// revVtable+0x10) atau pointer ke objek sendiri
// (selfObj >= 0: nilai = base objek selfObj + i*stride).
// Dicek identitasnya lalu byte di-nol-kan sebelum banding.
struct PtrCheck {
    int obj;
    size_t offset;
    size_t stride = 0;
    int count = 1;
    unsigned origVtable = 0;
    const char* revVtable = nullptr;
    int selfObj = -1;
};
// Input mutable-read: salin size byte dari alamat asli ke
// storage rev sebelum sisi rev (dipulihkan sesudahnya).
struct SeedSpec {
    unsigned origAddr;
    const char* revName;
    size_t revOffset = 0;
    size_t size = 4;
};
struct Spec {
    const char* ctor; // mangled _GLOBAL__sub_I_*
    std::vector<ObjSpec> objs;
    ExpReg exp;
    std::vector<ExtSpec> exts;
    std::vector<PtrCheck> ptrs;
    std::vector<SeedSpec> seeds;
    // Hook vtable L03: (offset di Hooks, vaddr vtable asli).
    std::vector<std::pair<int, unsigned>> l03Vtables;
    // Run ketiga seed 0; byte efektif = final seed 0 (keadaan
    // BSS awal) untuk ctor read-modify-write byte objeknya.
    bool zeroSeed = false;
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
    int extCount = 0;
    uint64_t extHash = 0;
    int extPer[8] = {};
    bool ok = false;
};

// Jalankan ctor satu sisi dua seed poison (+ seed 0 bila
// zeroSeed). objPtrs = alamat runtime objek sisi ini.
// Snapshot segmen RW kedua DSO: store ke global DSO lain
// (mis. ctor eksternal asli yang menulis global asli saat
// sisi rev) ikut tertangkap diff. Mengembalikan byte efektif
// + registrasi/panggilan eksternal seed pertama.
SideResult RunSide(dt::Ctx& c, const Spec& spec, void (*ctor)(),
                   const Dso& dso, const Dso& otherDso, bool isRev,
                   const std::vector<uint8_t*>& objPtrs,
                   const char* sideName) {
    SideResult res;
    // Simpan keadaan warisan fork objek+guard untuk dipulihkan.
    std::vector<std::vector<uint8_t>> saved;
    for (size_t i = 0; i < spec.objs.size(); ++i) {
        std::vector<uint8_t> s(spec.objs[i].size + kGuard);
        std::memcpy(s.data(), objPtrs[i], s.size());
        saved.push_back(std::move(s));
    }
    const int nruns = spec.zeroSeed ? 3 : 2;
    std::vector<std::vector<uint8_t>> finals[3];
    for (int seedIdx = 0; seedIdx < nruns; ++seedIdx) {
        uint8_t seed = seedIdx == 0 ? 0xA5 : seedIdx == 1 ? 0x5A : 0x00;
        for (size_t i = 0; i < spec.objs.size(); ++i)
            std::memset(objPtrs[i], seed, spec.objs[i].size + kGuard);
        g_rec.nregs = 0;
        g_rec.ncrgba = 0;
        g_rec.ext.count = 0;
        g_rec.ext.hash = 1469598103934665603ull;
        for (int i = 0; i < 8; ++i) g_rec.ext.per[i] = 0;
        g_rec.ext.base = dso.base;
        g_rec.ext.nmaps = 0;
        for (size_t i = 0; i < spec.objs.size() && g_rec.ext.nmaps < 24;
             ++i) {
            auto& m = g_rec.ext.maps[g_rec.ext.nmaps++];
            m.lo = reinterpret_cast<uintptr_t>(objPtrs[i]);
            m.vaddr = spec.objs[i].origVaddr;
            m.size = spec.objs[i].size;
        }
        std::vector<GotPatch> patches;
        bool patchOk = true;
        patches.emplace_back();
        if (!patches.back().Apply(dso.cxaSlot)) patchOk = false;
        for (size_t ei = 0; patchOk && ei < spec.exts.size(); ++ei) {
            const ExtSpec& e = spec.exts[ei];
            if (isRev && e.l03Hook >= 0) continue; // hook L03 = trampolin
            std::string slotName =
                isRev ? (e.revName ? e.revName
                                   : std::string("rev_") + e.origName)
                      : e.origName;
            void** slot = dso.Slot(slotName.c_str());
            if (!slot) {
                char buf[256];
                std::snprintf(buf, sizeof buf,
                              "%s: slot GOT eksternal tak ditemukan: %s",
                              sideName, slotName.c_str());
                c.check(false, buf);
                patchOk = false;
                break;
            }
            patches.emplace_back();
            GotPatch& p = patches.back();
            if (!p.Apply(slot)) {
                patchOk = false;
                break;
            }
            *slot = ExtTrampPtr((int)ei, e.kind);
        }
        if (!patchOk) {
            for (auto& p : patches) p.Restore();
            c.check(false, "GOT patch gagal (mprotect/slot)");
            return res;
        }
        Snapshot snap, snapOther;
        snap.Take(dso.rw);
        snapOther.Take(otherDso.rw);
        ctor();
        std::vector<Range> excl;
        for (size_t i = 0; i < spec.objs.size(); ++i)
            excl.push_back({reinterpret_cast<uintptr_t>(objPtrs[i]),
                            reinterpret_cast<uintptr_t>(objPtrs[i]) +
                                spec.objs[i].size});
        excl.insert(excl.end(), dso.jmpSlots.begin(), dso.jmpSlots.end());
        excl.push_back({reinterpret_cast<uintptr_t>(&g_rec),
                        reinterpret_cast<uintptr_t>(&g_rec) + sizeof(g_rec)});
        intptr_t diff = snap.FirstDiffOutside(excl);
        std::vector<Range> exclOther = otherDso.jmpSlots;
        exclOther.push_back({reinterpret_cast<uintptr_t>(&g_rec),
                             reinterpret_cast<uintptr_t>(&g_rec) +
                                 sizeof(g_rec)});
        intptr_t diffOther = snapOther.FirstDiffOutside(exclOther);
        for (auto& p : patches) p.Restore();
        if (diff >= 0 || diffOther >= 0) {
            char buf[256];
            if (diff >= 0)
                std::snprintf(buf, sizeof buf,
                              "%s: store tak-terpetakan di segmen RW @base+%#zx",
                              sideName, (size_t)(diff - (intptr_t)dso.base));
            else
                std::snprintf(buf, sizeof buf,
                              "%s: store tak-terpetakan di segmen RW DSO lain @base+%#zx",
                              sideName,
                              (size_t)(diffOther - (intptr_t)otherDso.base));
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
            res.extCount = g_rec.ext.count;
            res.extHash = g_rec.ext.hash;
            for (int i = 0; i < 8; ++i) res.extPer[i] = g_rec.ext.per[i];
        } else {
            c.check(g_rec.nregs == (int)res.regs.size(),
                    "jumlah registrasi beda antar seed");
            c.check(g_rec.ext.count == res.extCount &&
                        g_rec.ext.hash == res.extHash,
                    "panggilan eksternal beda antar seed");
        }
    }
    for (size_t i = 0; i < spec.objs.size(); ++i) {
        std::memcpy(objPtrs[i], saved[i].data(), saved[i].size());
        std::vector<uint8_t> eff(spec.objs[i].size);
        if (spec.zeroSeed) {
            eff = finals[2][i];
        } else {
            for (size_t j = 0; j < eff.size(); ++j)
                eff[j] = finals[0][i][j] == finals[1][i][j]
                             ? finals[0][i][j]
                             : 0; // tak ditulis ctor: inisial BSS
        }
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
        for (size_t ei = 0; ei < spec.exts.size(); ++ei)
            if (spec.exts[ei].l03Hook >= 0) {
                void* tramp = ExtTrampPtr((int)ei, spec.exts[ei].kind);
                std::memcpy(hooks + spec.exts[ei].l03Hook, &tramp,
                            sizeof tramp);
            }
        for (const auto& vt : spec.l03Vtables) {
            void* vtable =
                reinterpret_cast<void*>(origDso.base + vt.second);
            std::memcpy(hooks + vt.first, &vtable, sizeof vtable);
        }
    }

    // Target trampolin eksternal = fungsi asli yang sama.
    c.check(spec.exts.size() <= 8, "jumlah eksternal <= 8");
    for (size_t ei = 0; ei < spec.exts.size() && ei < 8; ++ei) {
        g_rec.ext.target[ei] =
            spec.exts[ei].origAddr
                ? reinterpret_cast<void*>(origDso.base +
                                          spec.exts[ei].origAddr)
                : nullptr;
        g_rec.ext.kind[ei] = spec.exts[ei].kind;
    }

    SideResult orig =
        RunSide(c, spec, origCtor, origDso, revDso, false, origObjs, "orig");
    // Seed input mutable-read ke storage rev sebelum sisi rev.
    struct SeedState {
        uint8_t* dst;
        std::vector<uint8_t> saved;
    };
    std::vector<SeedState> seedStates;
    for (const SeedSpec& sd : spec.seeds) {
        void* p = c.revNamedFn(sd.revName);
        c.check(p != nullptr, sd.revName);
        if (!p) continue;
        uint8_t* dst = static_cast<uint8_t*>(p) + sd.revOffset;
        seedStates.push_back(
            {dst, std::vector<uint8_t>(dst, dst + sd.size)});
        std::memcpy(dst,
                    reinterpret_cast<const void*>(origDso.base + sd.origAddr),
                    sd.size);
    }
    SideResult rev =
        RunSide(c, spec, revCtor, revDso, origDso, true, revObjs, "rev");
    for (size_t i = 0; i < seedStates.size(); ++i)
        std::memcpy(seedStates[i].dst, seedStates[i].saved.data(),
                    seedStates[i].saved.size());
    if (hooks) std::memcpy(hooks, savedHooks, sizeof savedHooks);
    if (!orig.ok || !rev.ok) return;

    // Panggilan eksternal: urutan/jumlah/argumen kedua sisi sama.
    c.check(orig.extCount == rev.extCount && orig.extHash == rev.extHash,
            "urutan panggilan eksternal orig vs rev");
    for (size_t ei = 0; ei < spec.exts.size() && ei < 8; ++ei)
        c.check(orig.extPer[ei] == rev.extPer[ei],
                "jumlah panggilan per eksternal orig vs rev");

    // Normalisasi store pointer (vtable/self) sebelum banding byte.
    for (const PtrCheck& pc : spec.ptrs) {
        c.check(pc.obj >= 0 && pc.obj < (int)spec.objs.size(),
                "PtrCheck objek valid");
        if (pc.obj < 0 || pc.obj >= (int)spec.objs.size()) continue;
        void* revVtable = pc.revVtable ? c.revNamedFn(pc.revVtable) : nullptr;
        if (pc.origVtable) c.check(revVtable != nullptr, pc.revVtable);
        for (int i = 0; i < pc.count; ++i) {
            size_t off = pc.offset + (size_t)i * pc.stride;
            if (off + 8 > spec.objs[pc.obj].size) {
                c.check(false, "PtrCheck di dalam objek");
                break;
            }
            uint64_t ov = 0, rv = 0;
            std::memcpy(&ov, orig.effective[pc.obj].data() + off, 8);
            std::memcpy(&rv, rev.effective[pc.obj].data() + off, 8);
            uint64_t expO, expR;
            if (pc.origVtable) {
                expO = origDso.base + pc.origVtable + 0x10;
                expR = reinterpret_cast<uintptr_t>(revVtable) + 0x10;
            } else {
                expO = reinterpret_cast<uintptr_t>(origObjs[pc.selfObj]) +
                       (size_t)i * pc.stride;
                expR = reinterpret_cast<uintptr_t>(revObjs[pc.selfObj]) +
                       (size_t)i * pc.stride;
            }
            c.check(ov == expO, "orig store pointer (vtable/self)");
            c.check(rv == expR, "rev store pointer (vtable/self)");
            std::memset(orig.effective[pc.obj].data() + off, 0, 8);
            std::memset(rev.effective[pc.obj].data() + off, 0, 8);
        }
    }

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
// Eksternal via GOT kedua sisi (rev slot rev_<nama>).
ExtSpec Ext(const char* name, unsigned origAddr) {
    ExtSpec e;
    e.origName = name;
    e.origAddr = origAddr;
    return e;
}
// Eksternal L03: sisi rev lewat hook pada offset Hooks
// (colModelCtor+8, sprite2dCtor+16, pedClothesDescCtor+24,
// scriptsForBrainsCtor+32, mobileMenuInitGameVars+40).
ExtSpec L03Ext(const char* name, unsigned origAddr, int hookOffset) {
    ExtSpec e = Ext(name, origAddr);
    e.l03Hook = hookOffset;
    return e;
}
PtrCheck VPtr(int obj, size_t offset, unsigned origVtable,
              const char* revVtable) {
    PtrCheck p;
    p.obj = obj;
    p.offset = offset;
    p.origVtable = origVtable;
    p.revVtable = revVtable;
    return p;
}
PtrCheck VPtrPat(int obj, size_t offset, size_t stride, int count,
                 unsigned origVtable, const char* revVtable) {
    PtrCheck p = VPtr(obj, offset, origVtable, revVtable);
    p.stride = stride;
    p.count = count;
    return p;
}
PtrCheck SelfPtrPat(int obj, size_t offset, size_t stride, int count) {
    PtrCheck p;
    p.obj = obj;
    p.offset = offset;
    p.stride = stride;
    p.count = count;
    p.selfObj = obj;
    return p;
}
SeedSpec Seed(unsigned origAddr, const char* revName, size_t revOffset,
              size_t size) {
    SeedSpec s;
    s.origAddr = origAddr;
    s.revName = revName;
    s.revOffset = revOffset;
    s.size = size;
    return s;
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
    s.exps = {w26::RevReg(0x33682C, 0x8B4FF8, "rev__ZN7OSArrayIP18LeaderboardQueryStED2Ev", "rev_queries"), w26::RevReg(0x336860, 0x8B5010, "rev__ZN7OSArrayIP7ZIPFileED2Ev", "rev__ZN7ZIPFile12storageFilesE"), w26::RevReg(0x232464, 0x0, "rev__ZN13gtasa_lib_l4424GlobalArrayDtor_pointersEv", nullptr), w26::RevReg(0x336894, 0x8B5208, "rev__ZN15ButtonContainerILi100EED2Ev", "rev_keys"), w26::RevReg(0x2324E4, 0x0, "rev__ZN13gtasa_lib_l4428GlobalArrayDtor_OSWrapperIntEv", nullptr), w26::RevReg(0x336FC4, 0x8B6098, "rev__ZN7OSArrayIPcED2Ev", "rev__ZL11assetsFiles")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_events_queues,
        "_GLOBAL__sub_I_Events.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Events.cpp";
    s.objs = {{0xA064A0, "rev__ZN24CInformFriendsEventQueue22ms_informFriendsEventsE", 0, 192}, {0xA06560, "rev__ZN22CInformGroupEventQueue20ms_informGroupEventsE", 0, 256}};
    s.exps = {w26::RevReg(0x233CD4, 0x0, "rev__ZN13gtasa_lib_l0430GlobalArrayDtor_Events_friendsEv", nullptr), w26::RevReg(0x233E94, 0x0, "rev__ZN13gtasa_lib_l0428GlobalArrayDtor_Events_groupEv", nullptr)};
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
    s.exps = {w26::RevReg(0x234F80, 0x0, "rev__ZN13gtasa_lib_l0419GlobalArrayDtor_PadEv", nullptr)};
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
    s.exps = {w26::RevReg(0x2398D4, 0x0, "rev__ZN13gtasa_lib_l0625GlobalArrayDtor_specialfxEv", nullptr)};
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
// --- Tier ctor-eksternal/vtable/mutable-read (49 klaim) --------------
// Bukti per ctor: disassembly asli (objek/atexit/panggilan PLT),
// disassembly badan eksternal (hanya tulis di dalam objek ini;
// baca global ditahan konstan trampolin), source rev chunk.
// Alamat objek/dtor/vtable dari symtab ab39a4ce; offset L03 dari
// layout Globals. Perekam eksternal: lihat header file.

// L03: vtable hook di-bind ke vtable asli, jadi store vptr rev
// sama persis byte-nya dengan asli; identitas vtable dari disasm.
DT_TEST(globalctor, w26_rqes2texture_vtable,
        "_GLOBAL__sub_I_RQES2Texture.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_RQES2Texture.cpp";
    s.bindL03Hooks = true;
    s.l03Vtables = {{56, 0x8221B0}}; // _ZTV19ES2TextureContainer
    s.objs = {w26::L03Obj(0x89A1C0, 3848, 32),
              w26::L03Obj(0x89A200, 3880, 16)};
    s.exps = {w26::L03Reg(0x266998, 0x89A1C0, 2, 3848)};
    w26::RunCase(c, s);
}
// InitGameVars asli 0x367A34: str wzr +0x68, strb wzr +0x6C saja.
DT_TEST(globalctor, w26_mobilemenu_ext,
        "_GLOBAL__sub_I_MobileMenu.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_MobileMenu.cpp";
    s.bindL03Hooks = true;
    s.exts = {w26::L03Ext("_ZN10MobileMenu12InitGameVarsEv", 0x367A34, 40)};
    s.objs = {w26::L03Obj(0x8BE780, 4024, 208)};
    s.exps = {w26::L03Reg(0x357C60, 0x8BE780, 9, 4024)};
    w26::RunCase(c, s);
}
// Baca RsGlobal+8 (int) -> SWIPE_DISTANCE; input di-seed ke rev.
DT_TEST(globalctor, w26_widget_mutable, "_GLOBAL__sub_I_Widget.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Widget.cpp";
    s.objs = {w26::L03Obj(0x8D8E68, 6504, 32),
              w26::L03Obj(0x8D8E88, 6536, 4)};
    s.seeds = {w26::Seed(0xC9B328, "rev__ZN13gtasa_lib_l039g_globalsE",
                         6540, 4)};
    w26::RunCase(c, s);
}
// CSprite2d ctor asli: str xzr [x0] saja.
DT_TEST(globalctor, w26_widgetbutton_sprite,
        "_GLOBAL__sub_I_WidgetButton.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WidgetButton.cpp";
    s.bindL03Hooks = true;
    s.exts = {w26::L03Ext("_ZN9CSprite2dC1Ev", 0x6ECC84, 16)};
    s.objs = {w26::L03Obj(0x8D8E90, 6544, 8)};
    s.exps = {w26::L03Reg(0x6ECC8C, 0x8D8E90, 11, 6544)};
    w26::RunCase(c, s);
}
// CColModel ctor x32; RMW byte +0x29 -> zeroSeed.
DT_TEST(globalctor, w26_tempcolmodels_ext,
        "_GLOBAL__sub_I_TempColModels.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TempColModels.cpp";
    s.bindL03Hooks = true;
    s.zeroSeed = true;
    s.exts = {w26::L03Ext("_ZN9CColModelC1Ev", 0x3A45A4, 8)};
    s.objs = {w26::L03Obj(0x9760C8, 80560, 56),
              w26::L03Obj(0x976100, 80616, 1120),
              w26::L03Obj(0x976560, 81736, 56),
              w26::L03Obj(0x976598, 81792, 56),
              w26::L03Obj(0x9765D0, 81848, 56),
              w26::L03Obj(0x976608, 81904, 56),
              w26::L03Obj(0x976640, 81960, 56),
              w26::L03Obj(0x976678, 82016, 56),
              w26::L03Obj(0x9766B0, 82072, 56),
              w26::L03Obj(0x9766E8, 82128, 56),
              w26::L03Obj(0x976720, 82184, 56),
              w26::L03Obj(0x976758, 82240, 56),
              w26::L03Obj(0x976790, 82296, 56)};
    s.exps = {w26::L03Reg(0x3A45D4, 0x9760C8, 15, 80560),
              w26::L03RegNull(0x232E84, 16),
              w26::L03Reg(0x3A45D4, 0x976560, 15, 81736),
              w26::L03Reg(0x3A45D4, 0x976598, 15, 81792),
              w26::L03Reg(0x3A45D4, 0x9765D0, 15, 81848),
              w26::L03Reg(0x3A45D4, 0x976608, 15, 81904),
              w26::L03Reg(0x3A45D4, 0x976640, 15, 81960),
              w26::L03Reg(0x3A45D4, 0x976678, 15, 82016),
              w26::L03Reg(0x3A45D4, 0x9766B0, 15, 82072),
              w26::L03Reg(0x3A45D4, 0x9766E8, 15, 82128),
              w26::L03Reg(0x3A45D4, 0x976720, 15, 82184),
              w26::L03Reg(0x3A45D4, 0x976758, 15, 82240),
              w26::L03Reg(0x3A45D4, 0x976790, 15, 82296)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_garages_vtable, "_GLOBAL__sub_I_garages.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_garages.cpp";
    s.bindL03Hooks = true;
    s.l03Vtables = {{64, 0x82F5B0}}; // _ZTV18CAEDoorAudioEntity
    s.objs = {w26::L03Obj(0x9825B8, 82996, 12200)};
    s.exps = {w26::L03RegNull(0x2333EC, 18)};
    w26::RunCase(c, s);
}
// Colours + MissionCleanUp + CScriptsForBrains ctor (store
// konstanta loop 0x578) + CSprite2d x128.
DT_TEST(globalctor, w26_script_ext, "_GLOBAL__sub_I_script.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_script.cpp";
    s.bindL03Hooks = true;
    s.expColMissionSeq = true;
    s.exts = {w26::L03Ext("_ZN17CScriptsForBrainsC1Ev", 0x3F91C8, 32),
              w26::L03Ext("_ZN9CSprite2dC1Ev", 0x6ECC84, 16)};
    s.objs = {w26::L03Obj(0x99AE0C, 77032, 16),
              w26::L03Obj(0x9F5C70, 120668, 604),
              w26::L03Obj(0x9F613C, 121272, 1400),
              w26::L03Obj(0x9FE848, 122672, 1024)};
    s.exps = {w26::L03RegNull(0x233650, 20),
              w26::L03RegNull(0x233654, 21),
              w26::L03RegNull(0x233658, 22)};
    w26::RunCase(c, s);
}
// CPedClothesDesc ctor asli: tail memset(obj,0,0x78).
DT_TEST(globalctor, w26_shopping_ext, "_GLOBAL__sub_I_shopping.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_shopping.cpp";
    s.bindL03Hooks = true;
    s.exts = {w26::L03Ext("_ZN15CPedClothesDescC1Ev", 0x5409FC, 24)};
    s.objs = {w26::L03Obj(0xA057E8, 130416, 120)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_watercannon_vtable,
        "_GLOBAL__sub_I_watercannon.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_watercannon.cpp";
    s.bindL03Hooks = true;
    s.l03Vtables = {{72, 0x82F860}}; // _ZTV25CAEWaterCannonAudioEntity
    s.objs = {w26::L03Obj(0xD20880, 136160, 3048)};
    s.exps = {w26::L03RegNull(0x239BCC, 25)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_explosion_vtable,
        "_GLOBAL__sub_I_Explosion.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Explosion.cpp";
    s.bindL03Hooks = true;
    s.l03Vtables = {{80, 0x82F5C8}}; // _ZTV23CAEExplosionAudioEntity
    s.objs = {w26::L03Obj(0xD28BE0, 139208, 152)};
    s.exps = {w26::L03Reg(0x6F2FA4, 0xD28BE0, 26, 139208)};
    w26::RunCase(c, s);
}
// L04: eksternal via GOT kedua sisi, trampolin memanggil asli.
// List_c ctor: stp xzr,xzr + str xzr +0x10. ListItem_c: stp 0.
DT_TEST(globalctor, w26_fx_list, "_GLOBAL__sub_I_fx.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_fx.cpp";
    s.exts = {w26::Ext("_ZN6List_cC1Ev", 0x43D7C4)};
    s.objs = {{0xA062A8, "rev_g_fx", 0, 168}};
    s.exps = {w26::RevReg(0x433AAC, 0xA062A8, "rev__ZN4Fx_cD2Ev",
                          "rev_g_fx")};
    w26::RunCase(c, s);
}
// FxSphere_c: str xzr +0x10. FxMemoryPool_c: bare ret.
DT_TEST(globalctor, w26_fxmanager_ext, "_GLOBAL__sub_I_fxManager.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_fxManager.cpp";
    s.exts = {w26::Ext("_ZN6List_cC1Ev", 0x43D7C4),
              w26::Ext("_ZN10FxSphere_cC1Ev", 0x43EC18),
              w26::Ext("_ZN14FxMemoryPool_cC1Ev", 0x43E928)};
    s.objs = {{0xA06380, "rev_g_fxMan", 0, 280}};
    s.exps = {w26::RevReg(0x43DBE8, 0xA06380, "rev__ZN11FxManager_cD2Ev",
                          "rev_g_fxMan")};
    w26::RunCase(c, s);
}
// CBaseModelInfo ctor (vptr base + word +0x22) x14662 lalu chunk
// menimpa vptr turunan (PtrCheck pola); CVehicleModelInfo ctor
// x212 (vptr asli kedua sisi via trampolin, internal base ctor
// ikut terekam lewat slot GOT yang sama).
DT_TEST(globalctor, w26_modelinfo_stores, "_GLOBAL__sub_I_ModelInfo.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ModelInfo.cpp";
    s.exts = {w26::Ext("_ZN14CBaseModelInfoC2Ev", 0x45B3BC),
              w26::Ext("_ZN17CVehicleModelInfoC1Ev", 0x45DF50)};
    s.objs = {
        {0xA06668, "rev__ZN13gtasa_lib_l0419ms_atomicModelStoreE", 0, 1008008},
        {0xAFC7F0, "rev__ZN13gtasa_lib_l0425ms_damageAtomicModelStoreE", 0, 5608},
        {0xAFDDD8, "rev__ZN13gtasa_lib_l0416ms_lodModelStoreE", 0, 88},
        {0xAFDE30, "rev__ZN13gtasa_lib_l0417ms_timeModelStoreE", 0, 13528},
        {0xB01308, "rev__ZN13gtasa_lib_l0420ms_lodTimeModelStoreE", 0, 88},
        {0xB01360, "rev__ZN13gtasa_lib_l0419ms_weaponModelStoreE", 0, 4496},
        {0xB024F0, "rev__ZN13gtasa_lib_l0418ms_clumpModelStoreE", 0, 7368},
        {0xB041B8, "rev__ZN13gtasa_lib_l0420ms_vehicleModelStoreE", 0, 362952},
        {0xB5CB80, "rev__ZN13gtasa_lib_l0416ms_pedModelStoreE", 0, 33368},
        {0xB64DD8, "rev__ZN13gtasa_lib_l0416ms_2dEffectStoreE", 0, 6408},
    };
    s.ptrs = {
        w26::VPtrPat(0, 8, 0x48, 14000, 0x82EED8, "rev__ZTV16CAtomicModelInfo"),
        w26::VPtrPat(1, 8, 0x50, 70, 0x82EF70, "rev__ZTV22CDamageAtomicModelInfo"),
        w26::VPtrPat(2, 8, 0x50, 1, 0x82F138, "rev__ZTV19CLodAtomicModelInfo"),
        w26::VPtrPat(3, 8, 0x50, 169, 0x82F1D0, "rev__ZTV14CTimeModelInfo"),
        w26::VPtrPat(4, 8, 0x50, 1, 0x82F268, "rev__ZTV17CLodTimeModelInfo"),
        w26::VPtrPat(5, 8, 0x58, 51, 0x82F440, "rev__ZTV16CWeaponModelInfo"),
        w26::VPtrPat(6, 8, 0x50, 92, 0x82F098, "rev__ZTV15CClumpModelInfo"),
        w26::VPtrPat(8, 8, 0x78, 278, 0x82F300, "rev__ZTV13CPedModelInfo"),
    };
    s.exps = {
        w26::RevReg(0x45D124, 0xA06668, "rev__ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev", "rev__ZN13gtasa_lib_l0419ms_atomicModelStoreE"),
        w26::RevReg(0x45D128, 0xAFC7F0, "rev__ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev", "rev__ZN13gtasa_lib_l0425ms_damageAtomicModelStoreE"),
        w26::RevReg(0x45D12C, 0xAFDDD8, "rev__ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev", "rev__ZN13gtasa_lib_l0416ms_lodModelStoreE"),
        w26::RevReg(0x45D130, 0xAFDE30, "rev__ZN6CStoreI14CTimeModelInfoLi169EED2Ev", "rev__ZN13gtasa_lib_l0417ms_timeModelStoreE"),
        w26::RevReg(0x45D134, 0xB01308, "rev__ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev", "rev__ZN13gtasa_lib_l0420ms_lodTimeModelStoreE"),
        w26::RevReg(0x45D138, 0xB01360, "rev__ZN6CStoreI16CWeaponModelInfoLi51EED2Ev", "rev__ZN13gtasa_lib_l0419ms_weaponModelStoreE"),
        w26::RevReg(0x45D13C, 0xB024F0, "rev__ZN6CStoreI15CClumpModelInfoLi92EED2Ev", "rev__ZN13gtasa_lib_l0418ms_clumpModelStoreE"),
        w26::RevReg(0x45D140, 0xB041B8, "rev__ZN6CStoreI17CVehicleModelInfoLi212EED2Ev", "rev__ZN13gtasa_lib_l0420ms_vehicleModelStoreE"),
        w26::RevReg(0x45D144, 0xB5CB80, "rev__ZN6CStoreI13CPedModelInfoLi278EED2Ev", "rev__ZN13gtasa_lib_l0416ms_pedModelStoreE"),
    };
    w26::RunCase(c, s);
}
// CAnimBlendHierarchy ctor x2500: store konstanta di dalam elemen.
DT_TEST(globalctor, w26_animmanager_ext,
        "_GLOBAL__sub_I_AnimManager.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AnimManager.cpp";
    s.exts = {w26::Ext("_ZN19CAnimBlendHierarchyC1Ev", 0x462210)};
    s.objs = {{0xB8EB80, "rev__ZN12CAnimManager14ms_aAnimationsE", 0, 100000},
              {0xBA7220, "rev__ZN12CAnimManager14ms_aAnimBlocksE", 0, 5760},
              {0xBA88B0, "rev__ZN12CAnimManager12ms_animCacheE", 0, 104}};
    s.exps = {w26::RevReg(0x23445C, 0,
                          "rev__ZN13gtasa_lib_l0427GlobalArrayDtor_AnimManagerEv",
                          nullptr)};
    w26::RunCase(c, s);
}
// CAEStreamThread ctor bare ret; CAESmoothFadeThread store 0.
DT_TEST(globalctor, w26_aeaudiohardware_ext,
        "_GLOBAL__sub_I_AEAudioHardwarePC.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEAudioHardwarePC.cpp";
    s.exts = {w26::Ext("_ZN15CAEStreamThreadC1Ev", 0x486A54),
              w26::Ext("_ZN19CAESmoothFadeThreadC1Ev", 0x482C74)};
    s.objs = {{0xBA9640, "rev_AEAudioHardware", 0, 3480},
              {0xBAA3D8, "rev_AESmoothFadeThread", 0, 2592}};
    s.exps = {w26::RevReg(0x46DBC8, 0xBA9640,
                          "rev__ZN16CAEAudioHardwareD2Ev",
                          "rev_AEAudioHardware"),
              w26::RevReg(0x482C8C, 0xBAA3D8,
                          "rev__ZN19CAESmoothFadeThreadD1Ev",
                          "rev_AESmoothFadeThread")};
    w26::RunCase(c, s);
}
// Initialise: ldr q0 .rodata, str q0 [x0] (16B).
DT_TEST(globalctor, w26_aedatastream_ext,
        "_GLOBAL__sub_I_AEDataStream.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEDataStream.cpp";
    s.exts = {w26::Ext("_ZN20CAEStreamTransformer10InitialiseEv", 0x4870F8)};
    s.objs = {{0xBAAF88, "rev_AEStreamTransformer", 0, 16}};
    w26::RunCase(c, s);
}
// writeBuf = malloc(0x90000): perekam sentinel + ukuran tercatat.
DT_TEST(globalctor, w26_aestreamingchannel_malloc,
        "_GLOBAL__sub_I_AEStreamingChannel.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEStreamingChannel.cpp";
    w26::ExtSpec mallocExt;
    mallocExt.origName = "malloc";
    mallocExt.origAddr = 0;
    mallocExt.revName = "malloc";
    mallocExt.kind = 1;
    s.exts = {mallocExt};
    s.objs = {{0xBB63E0, "rev__ZN13gtasa_lib_l048writeBufE", 0, 8}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_aeweather_vtable,
        "_GLOBAL__sub_I_AEWeatherAudioEntity.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AEWeatherAudioEntity.cpp";
    s.objs = {{0xBB6448, "rev__ZN21CAEWeatherAudioEntity13m_sRainSoundLE", 0, 200},
              {0xBB6510, "rev__ZN21CAEWeatherAudioEntity13m_sRainSoundRE", 0, 200}};
    s.ptrs = {w26::VPtr(0, 0, 0x82F830, "rev__ZTV22CAETwinLoopSoundEntity"),
              w26::VPtr(1, 0, 0x82F830, "rev__ZTV22CAETwinLoopSoundEntity")};
    s.exps = {w26::RevReg(0x487184, 0xBB6448,
                          "rev__ZN22CAETwinLoopSoundEntityD1Ev",
                          "rev__ZN21CAEWeatherAudioEntity13m_sRainSoundLE"),
              w26::RevReg(0x487184, 0xBB6510,
                          "rev__ZN22CAETwinLoopSoundEntityD1Ev",
                          "rev__ZN21CAEWeatherAudioEntity13m_sRainSoundRE")};
    w26::RunCase(c, s);
}
// Vtable subobjek chunk (PtrCheck) + CAEPedlessSpeech ctor
// trampolin (vptr asli kedua sisi di +0x2D50).
DT_TEST(globalctor, w26_audioengine_vtable_ext,
        "_GLOBAL__sub_I_AudioEngine.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_AudioEngine.cpp";
    s.exts = {w26::Ext("_ZN27CAEPedlessSpeechAudioEntityC1Ev", 0x47907C)};
    s.objs = {{0xBB65F8, "rev_AudioEngine", 0, 12112}};
    s.ptrs = {w26::VPtr(0, 0xB8, 0x82F5F8, "rev__ZTV22CAEFrontendAudioEntity"),
              w26::VPtr(0, 0x170, 0x82F830, "rev__ZTV22CAETwinLoopSoundEntity"),
              w26::VPtr(0, 0x238, 0x82F830, "rev__ZTV22CAETwinLoopSoundEntity"),
              w26::VPtr(0, 0x300, 0x82F6F8, "rev__ZTV20CAEScriptAudioEntity"),
              w26::VPtr(0, 0x470, 0x82F5B0, "rev__ZTV18CAEDoorAudioEntity"),
              w26::VPtr(0, 0x510, 0x82F5C8, "rev__ZTV23CAEExplosionAudioEntity"),
              w26::VPtr(0, 0x5A8, 0x82F598, "rev__ZTV23CAECollisionAudioEntity"),
              w26::VPtr(0, 0x2EB0, 0x82F5B0, "rev__ZTV18CAEDoorAudioEntity")};
    s.exps = {w26::RevReg(0x49BB2C, 0xBB65F8, "rev__ZN12CAudioEngineD2Ev",
                          "rev_AudioEngine")};
    w26::RunCase(c, s);
}
// Tiga metode trampolin asli: hanya tulis di dalam ControlsManager
// (InitDefault baca FrontEndMenuManager+0x44, ditahan konstan;
// NameArray AsciiToGxtChar/GxtStringCopy internal asli).
DT_TEST(globalctor, w26_controllerconfig_ext,
        "_GLOBAL__sub_I_ControllerConfig.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ControllerConfig.cpp";
    s.exts = {
        w26::Ext("_ZN24CControllerConfigManager26MakeControllerActionsBlankEv", 0x4C241C),
        w26::Ext("_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv", 0x4C3EF0),
        w26::Ext("_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv", 0x4C5D6C)};
    s.objs = {{0xBBBC28, "rev_ControlsManager", 0, 20452}};
    w26::RunCase(c, s);
}
// Chunk RMW byte0 tiap CFire (loop ganda) -> zeroSeed.
DT_TEST(globalctor, w26_fire_rmw, "_GLOBAL__sub_I_Fire.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Fire.cpp";
    s.zeroSeed = true;
    s.objs = {{0xBC12D8, "rev_gFireManager", 0, 3368}};
    s.exps = {w26::RevReg(0x4D313C, 0xBC12D8, "rev__ZN12CFireManagerD2Ev",
                          "rev_gFireManager")};
    w26::RunCase(c, s);
}
// Baca m_snTimeInMilliseconds -> +0x20; input di-seed ke rev.
DT_TEST(globalctor, w26_loadmonitor_mutable,
        "_GLOBAL__sub_I_LoadMonitor.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_LoadMonitor.cpp";
    s.objs = {{0xBC24B0, "rev_g_LoadMonitor", 0, 688}};
    s.seeds = {w26::Seed(0xBDC558,
                         "rev__ZN6CTimer22m_snTimeInMillisecondsE", 0, 4)};
    w26::RunCase(c, s);
}
// CMatrix::SetScale(this,1.0f) trampolin + argumen float tercatat.
DT_TEST(globalctor, w26_placeable_setscale,
        "_GLOBAL__sub_I_Placeable.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Placeable.cpp";
    w26::ExtSpec setScale =
        w26::Ext("_ZN7CMatrix8SetScaleEf", 0x537818);
    setScale.kind = 2;
    s.exts = {setScale};
    s.objs = {{0xBC3808, "rev_gDummyMatrix", 0, 80},
              {0xBC3858, "rev_gMatrixList", 0, 632}};
    s.exps = {w26::RevReg(0x537438, 0xBC3808, "rev__ZN7CMatrixD1Ev",
                          "rev_gDummyMatrix"),
              w26::RevReg(0x4ED504, 0xBC3858,
                          "rev__ZN15CMatrixLinkListD2Ev", "rev_gMatrixList")};
    w26::RunCase(c, s);
}
// CPlayerInfo ctor x2 trampolin (RMW halfword +0x50 -> zeroSeed;
// GetFatAndMuscleModifier internal asli baca stats asli kedua
// sisi) + memset sektor/list.
DT_TEST(globalctor, w26_world_ext, "_GLOBAL__sub_I_World.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_World.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN11CPlayerInfoC1Ev", 0x4ED54C)};
    s.objs = {{0xBDC738, "rev__ZN6CWorld7PlayersE", 0, 944},
              {0xBDCB08, "rev__ZN6CWorld15SnookerTableMaxE", 0, 12},
              {0xBDCB14, "rev__ZN6CWorld15SnookerTableMinE", 0, 12},
              {0xBDCB20, "rev__ZN6CWorld11ms_aSectorsE", 0, 230400},
              {0xC14F20, "rev__ZN6CWorld17ms_aRepeatSectorsE", 0, 6144},
              {0xC16720, "rev__ZN6CWorld15ms_aLodPtrListsE", 0, 7200},
              {0xC18340, "rev__ZN6CWorld23ms_listMovingEntityPtrsE", 0, 8},
              {0xC18348, "rev__ZN6CWorld29ms_listObjectsWithControlCodeE", 0, 8}};
    s.exps = {
        w26::RevReg(0x235AA8, 0, "rev__ZN13gtasa_lib_l0429GlobalArrayDtor_World_playersEv", nullptr),
        w26::RevReg(0x235AD4, 0, "rev__ZN13gtasa_lib_l0429GlobalArrayDtor_World_sectorsEv", nullptr),
        w26::RevReg(0x235B24, 0, "rev__ZN13gtasa_lib_l0435GlobalArrayDtor_World_repeatSectorsEv", nullptr),
        w26::RevReg(0x235B74, 0, "rev__ZN13gtasa_lib_l0433GlobalArrayDtor_World_lodPtrListsEv", nullptr),
        w26::RevReg(0x512054, 0xC18340, "rev__ZN18CPtrListDoubleLinkD2Ev",
                    "rev__ZN6CWorld23ms_listMovingEntityPtrsE"),
        w26::RevReg(0x512054, 0xC18348, "rev__ZN18CPtrListDoubleLinkD2Ev",
                    "rev__ZN6CWorld29ms_listObjectsWithControlCodeE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_hud_sprite, "_GLOBAL__sub_I_hud.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_hud.cpp";
    s.exts = {w26::Ext("_ZN9CSprite2dC1Ev", 0x6ECC84)};
    s.objs = {{0xC1FA18, "rev__ZN4CHud7SpritesE", 0, 48}};
    s.exps = {w26::RevReg(0x235D58, 0,
                          "rev__ZN13gtasa_lib_l0419GlobalArrayDtor_hudEv",
                          nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_loadingscreen_sprite,
        "_GLOBAL__sub_I_loadingscreen.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_loadingscreen.cpp";
    s.exts = {w26::Ext("_ZN9CSprite2dC1Ev", 0x6ECC84)};
    s.objs = {{0xC20EE0, "rev__ZN14CLoadingScreen11m_aSplashesE", 0, 16}};
    s.exps = {w26::RevReg(0x235EC4, 0,
                          "rev__ZN13gtasa_lib_l0429GlobalArrayDtor_loadingscreenEv",
                          nullptr)};
    w26::RunCase(c, s);
}
// Colours + CSprite2d circleTex/blips x64.
DT_TEST(globalctor, w26_radar_sprite, "_GLOBAL__sub_I_Radar.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Radar.cpp";
    s.exts = {w26::Ext("_ZN9CSprite2dC1Ev", 0x6ECC84)};
    s.objs = {
        {0xC21080, "rev__ZN13gtasa_lib_l0422COLMISSIONMARKER_RadarE", 0, 4},
        {0xC21084, "rev__ZN13gtasa_lib_l0421COLMISSIONARROW_RadarE", 0, 4},
        {0xC21088, "rev__ZN13gtasa_lib_l0420COLMISSIONTUBE_RadarE", 0, 4},
        {0xC2108C, "rev__ZN13gtasa_lib_l0421COLMISSIONTORUS_RadarE", 0, 4},
        {0xC21510, "rev_circleTex", 0, 8},
        {0xC24614, "rev__ZN6CRadar11m_radarRectE", 0, 16},
        {0xC24630, "rev__ZN6CRadar16RadarBlipSpritesE", 0, 512}};
    s.exps = {w26::RevReg(0x6ECC8C, 0xC21510, "rev__ZN9CSprite2dD1Ev",
                          "rev_circleTex"),
              w26::RevReg(0x235F34, 0,
                          "rev__ZN13gtasa_lib_l0429GlobalArrayDtor_Radar_trivialEv",
                          nullptr),
              w26::RevReg(0x235F38, 0,
                          "rev__ZN13gtasa_lib_l0427GlobalArrayDtor_Radar_blipsEv",
                          nullptr)};
    w26::RunCase(c, s);
}
// FurnitureManager_c ctor trampolin (internal List/ListItem ikut
// terekam slot yang sama) + loop ListItem/List chunk.
DT_TEST(globalctor, w26_furnituremanager_ext,
        "_GLOBAL__sub_I_FurnitureManager.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_FurnitureManager.cpp";
    s.exts = {w26::Ext("_ZN18FurnitureManager_cC2Ev", 0x52ACC4),
              w26::Ext("_ZN10ListItem_cC2Ev", 0x43D7B8),
              w26::Ext("_ZN6List_cC1Ev", 0x43D7C4)};
    s.objs = {{0xC24888, "rev_g_furnitureMan", 0, 16624},
              {0xC28980, "rev_g_subGroupStore", 0, 7168},
              {0xC2A588, "rev_g_furnitureStore", 0, 8192}};
    s.exps = {w26::RevReg(0x52AD50, 0xC24888,
                          "rev__ZN18FurnitureManager_cD2Ev",
                          "rev_g_furnitureMan"),
              w26::RevReg(0x236448, 0,
                          "rev__ZN13gtasa_lib_l0434GlobalArrayDtor_Furniture_subGroupEv",
                          nullptr),
              w26::RevReg(0x236490, 0,
                          "rev__ZN13gtasa_lib_l0431GlobalArrayDtor_Furniture_storeEv",
                          nullptr)};
    w26::RunCase(c, s);
}
// InteriorManager_c ctor trampolin (internal Interior_c/List/
// ListItem asli, hanya tulis di dalam g_interiorMan).
DT_TEST(globalctor, w26_interiormanager_ext,
        "_GLOBAL__sub_I_InteriorManager.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_InteriorManager.cpp";
    s.exts = {w26::Ext("_ZN17InteriorManager_cC2Ev", 0x534CF0)};
    s.objs = {{0xC2C588, "rev_g_interiorMan", 0, 21312}};
    s.exps = {w26::RevReg(0x534DF4, 0xC2C588,
                          "rev__ZN17InteriorManager_cD2Ev",
                          "rev_g_interiorMan")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_procobjects_list,
        "_GLOBAL__sub_I_ProcObjects.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ProcObjects.cpp";
    s.exts = {w26::Ext("_ZN6List_cC1Ev", 0x43D7C4),
              w26::Ext("_ZN10ListItem_cC2Ev", 0x43D7B8)};
    s.objs = {{0xC36618, "rev_g_procObjMan", 0, 31776}};
    s.exps = {w26::RevReg(0x5403C8, 0xC36618,
                          "rev__ZN15ProcObjectMan_cD2Ev", "rev_g_procObjMan")};
    w26::RunCase(c, s);
}
// COctTreeBase ctor trampolin (vptr asli kedua sisi) + CDirectory.
DT_TEST(globalctor, w26_clothesbuilder_ext,
        "_GLOBAL__sub_I_ClothesBuilder.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_ClothesBuilder.cpp";
    s.exts = {w26::Ext("_ZN12COctTreeBaseC1Ev", 0x5472EC),
              w26::Ext("_ZN10CDirectoryC1Ev", 0x4CA0B8)};
    s.objs = {{0xC3EC18, "rev__ZN13gtasa_lib_l048gOctTreeE", 0, 56},
              {0xC3EC50, "rev__ZN13gtasa_lib_l0415gPlayerImageDirE", 0, 24}};
    s.exps = {w26::RevReg(0x54660C, 0xC3EC18, "rev__ZN8COctTreeD2Ev",
                          "rev__ZN13gtasa_lib_l048gOctTreeE"),
              w26::RevReg(0x4CA108, 0xC3EC50, "rev__ZN10CDirectoryD1Ev",
                          "rev__ZN13gtasa_lib_l0415gPlayerImageDirE")};
    w26::RunCase(c, s);
}
// L05: registrasi via L05RegisterAtexit (perekam existing),
// eksternal via GOT kedua sisi seperti L04.
DT_TEST(globalctor, w26_cutscenemgr_ext,
        "_GLOBAL__sub_I_CutsceneMgr_overlay.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_CutsceneMgr_overlay.cpp";
    s.exts = {w26::Ext("_ZN20CAnimBlendAssocGroupC1Ev", 0x460C28)};
    s.objs = {{0xC43688, "rev__ZN12CCutsceneMgr23ms_cutsceneAssociationsE", 0, 32}};
    s.exps = {w26::L05Reg(0x460C3C, 0xC43688,
                          "_ZN20CAnimBlendAssocGroupD1Ev",
                          "rev__ZN12CCutsceneMgr23ms_cutsceneAssociationsE")};
    w26::RunCase(c, s);
}
// Vtable allocator chunk (PtrCheck) + CPedGroupIntelligence ctor
// x8 trampolin (store ptr standStillAllocator asli kedua sisi)
// + pointer-ke-grup-sendiri +0x10/+0x60 (SelfPtrPat).
DT_TEST(globalctor, w26_pedgroup_vtable_ext,
        "_GLOBAL__sub_I_PedGroup.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PedGroup.cpp";
    s.exts = {w26::Ext("_ZN21CPedGroupIntelligenceC2Ev", 0x5AC824)};
    s.objs = {
        {0xC8C120, "rev__ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE", 0, 8},
        {0xC8C128, "rev__ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE", 0, 8},
        {0xC8C130, "rev__ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE", 0, 8},
        {0xC8C138, "rev__ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE", 0, 8},
        {0xC8C140, "rev__ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE", 0, 8},
        {0xC8C148, "rev__ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE", 0, 8},
        {0xC89C20, "rev__ZN10CPedGroups9ms_groupsE", 0, 9472}};
    s.ptrs = {
        w26::VPtr(0, 0, 0x832730, "rev__ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans"),
        w26::VPtr(1, 0, 0x832750, "rev__ZTV42CPedGroupDefaultTaskAllocatorFollowLimited"),
        w26::VPtr(2, 0, 0x832770, "rev__ZTV39CPedGroupDefaultTaskAllocatorStandStill"),
        w26::VPtr(3, 0, 0x832790, "rev__ZTV33CPedGroupDefaultTaskAllocatorChat"),
        w26::VPtr(4, 0, 0x8327B0, "rev__ZTV35CPedGroupDefaultTaskAllocatorRandom"),
        w26::VPtr(5, 0, 0x8327D0, "rev__ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar"),
        w26::SelfPtrPat(6, 0x10, 0x4A0, 8),
        w26::SelfPtrPat(6, 0x60, 0x4A0, 8)};
    s.exps = {w26::L05Reg(0x236ED8, 0, "__cxx_global_array_dtor@0x236ed8",
                          nullptr)};
    w26::RunCase(c, s);
}
// CInterestingEvents ctor trampolin: RMW byte +0x14c (zeroSeed),
// baca m_FrameCounter asli kedua sisi (ditahan konstan).
DT_TEST(globalctor, w26_pedintelligence_ext,
        "_GLOBAL__sub_I_PedIntelligence.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PedIntelligence.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN18CInterestingEventsC2Ev", 0x5BE93C)};
    s.objs = {{0xC8C180, "rev_g_InterestingEvents", 0, 376}};
    s.exps = {w26::L05Reg(0x5BEA5C, 0xC8C180,
                          "_ZN18CInterestingEventsD2Ev",
                          "rev_g_InterestingEvents")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_bonenode_list, "_GLOBAL__sub_I_BoneNode.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_BoneNode.cpp";
    s.exts = {w26::Ext("_ZN10ListItem_cC2Ev", 0x43D7B8),
              w26::Ext("_ZN6List_cC1Ev", 0x43D7C4)};
    s.objs = {{0xC92328, "rev_g_boneNodeMan", 0, 24600}};
    s.exps = {w26::L05Reg(0x5D237C, 0xC92328, "_ZN17BoneNodeManager_cD2Ev",
                          "rev_g_boneNodeMan")};
    w26::RunCase(c, s);
}
// IKChainManager_c ctor trampolin (internal ListItem/List asli).
DT_TEST(globalctor, w26_ikchain_ext, "_GLOBAL__sub_I_IKChain.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_IKChain.cpp";
    s.exts = {w26::Ext("_ZN16IKChainManager_cC2Ev", 0x5D2FAC)};
    s.objs = {{0xC98340, "rev_g_ikChainMan", 0, 3888}};
    s.exps = {w26::L05Reg(0x5D30D0, 0xC98340, "_ZN16IKChainManager_cD2Ev",
                          "rev_g_ikChainMan")};
    w26::RunCase(c, s);
}
// CColModel + CCollisionData (RMW byte) -> zeroSeed.
DT_TEST(globalctor, w26_taskattack_ext, "_GLOBAL__sub_I_TaskAttack.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskAttack.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN9CColModelC1Ev", 0x3A45A4),
              w26::Ext("_ZN14CCollisionDataC1Ev", 0x3A3DDC)};
    s.objs = {{0xC9C358, "rev__ZN13gtasa_lib_l0517L05Col_TaskAttackE", 0, 16},
              {0xC9CAA8, "rev__ZN16CTaskSimpleFight17m_sStrikeColModelE", 0, 56},
              {0xC9CAE0, "rev__ZN16CTaskSimpleFight16m_sStrikeColDataE", 0, 88}};
    s.exps = {w26::L05Reg(0x3A45D4, 0xC9CAA8, "_ZN9CColModelD1Ev",
                          "rev__ZN16CTaskSimpleFight17m_sStrikeColModelE")};
    w26::RunCase(c, s);
}
// CTaskComplex ctor x64 trampolin (vptr base asli) lalu chunk
// menimpa vptr CTaskComplexSequence (PtrCheck pola).
DT_TEST(globalctor, w26_taskbasic_vtable_ext,
        "_GLOBAL__sub_I_TaskBasic.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskBasic.cpp";
    s.exts = {w26::Ext("_ZN12CTaskComplexC2Ev", 0x5D7500)};
    s.objs = {{0xC9CB90, "rev__ZN14CTaskSequences15ms_taskSequenceE", 0, 7168},
              {0xC9E790, "rev__ZN23CScriptedBrainTaskStore10ms_entriesE", 0, 1152}};
    s.ptrs = {w26::VPtrPat(0, 0, 0x70, 64, 0x835108,
                           "rev__ZTV20CTaskComplexSequence")};
    s.exps = {w26::L05Reg(0x23755C, 0, "__cxx_global_array_dtor@0x23755c",
                          nullptr),
              w26::L05Reg(0x2375C0, 0, "__cxx_global_array_dtor.16@0x2375c0",
                          nullptr)};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_taskjumpfall_ext,
        "_GLOBAL__sub_I_TaskJumpFall.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_TaskJumpFall.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN9CColModelC1Ev", 0x3A45A4)};
    s.objs = {{0xC9F410, "rev__ZN16CTaskSimpleClimb16ms_ClimbColModelE", 0, 56},
              {0xC9F448, "rev__ZN16CTaskSimpleClimb18ms_StandupColModelE", 0, 56},
              {0xC9F480, "rev__ZN16CTaskSimpleClimb16ms_VaultColModelE", 0, 56},
              {0xC9F4B8, "rev__ZN16CTaskSimpleClimb19ms_FindEdgeColModelE", 0, 56}};
    s.exps = {w26::L05Reg(0x3A45D4, 0xC9F410, "_ZN9CColModelD1Ev",
                          "rev__ZN16CTaskSimpleClimb16ms_ClimbColModelE"),
              w26::L05Reg(0x3A45D4, 0xC9F448, "_ZN9CColModelD1Ev",
                          "rev__ZN16CTaskSimpleClimb18ms_StandupColModelE"),
              w26::L05Reg(0x3A45D4, 0xC9F480, "_ZN9CColModelD1Ev",
                          "rev__ZN16CTaskSimpleClimb16ms_VaultColModelE"),
              w26::L05Reg(0x3A45D4, 0xC9F4B8, "_ZN9CColModelD1Ev",
                          "rev__ZN16CTaskSimpleClimb19ms_FindEdgeColModelE")};
    w26::RunCase(c, s);
}
// fTimeMult = 1.2f / WAKE_LIFETIME (.data); input di-seed ke rev.
DT_TEST(globalctor, w26_boat_mutable, "_GLOBAL__sub_I_boat.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_boat.cpp";
    s.objs = {{0xCA279C, "rev_fTimeMult", 0, 4}};
    s.seeds = {w26::Seed(0x88CF78, "rev__ZN5CBoat13WAKE_LIFETIMEE", 0, 4)};
    w26::RunCase(c, s);
}
// cTransmission ctor (bare ret) x210 terekam, lalu memset seluruh
// manager: panggilan tidak vakum karena urutan/jumlah terekam.
DT_TEST(globalctor, w26_handlingmgr_ext,
        "_GLOBAL__sub_I_handlingMgr.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_handlingMgr.cpp";
    s.exts = {w26::Ext("_ZN13cTransmissionC1Ev", 0x6A4BAC)};
    s.objs = {{0xCA6844, "rev_mod_HandlingManager", 0, 50724}};
    w26::RunCase(c, s);
}
// Colours + CColModel x5 + CCollisionData + vec statis.
DT_TEST(globalctor, w26_vehicle_ext, "_GLOBAL__sub_I_Vehicle.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Vehicle.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN9CColModelC1Ev", 0x3A45A4),
              w26::Ext("_ZN14CCollisionDataC1Ev", 0x3A3DDC)};
    s.objs = {
        {0xCB3080, "rev__ZN13gtasa_lib_l0514L05Col_VehicleE", 0, 16},
        {0xCB3098, "rev__ZN8CVehicle18m_aSpecialColModelE", 0, 224},
        {0xCB3250, "rev__ZN13gtasa_lib_l0515L05TestBladeColE", 0, 56},
        {0xCB3288, "rev__ZN13gtasa_lib_l0519L05TestBladeColDataE", 0, 88},
        {0xCB3310, "rev__ZN13gtasa_lib_l0517L05S_HunterGunPosE", 0, 12},
        {0xCB331C, "rev__ZN13gtasa_lib_l0519L05S_MaverickGunPosE", 0, 12},
        {0xCB3328, "rev__ZN13gtasa_lib_l0525L05S_PoliceMaverickGunPosE", 0, 12},
        {0xCB3334, "rev__ZN13gtasa_lib_l0521L05S_SeaSparrowGunPosE", 0, 12},
        {0xCB3340, "rev__ZN13gtasa_lib_l0519L05S_CargoBobGunPosE", 0, 12},
        {0xCB334C, "rev__ZN13gtasa_lib_l0519L05S_MustangGunPos1E", 0, 12},
        {0xCB3358, "rev__ZN13gtasa_lib_l0521L05S_MustangGunOffsetE", 0, 12},
        {0xCB3364, "rev__ZN13gtasa_lib_l0518L05S_HarrierGunPosE", 0, 12},
        {0xCB3370, "rev__ZN13gtasa_lib_l0518L05S_TornadoGunPosE", 0, 12},
        {0xCB337C, "rev__ZN13gtasa_lib_l0518L05S_RCBaronGunPosE", 0, 12},
        {0xCB3388, "rev__ZN13gtasa_lib_l0522L05S_HunterOrdnancePosE", 0, 12},
        {0xCB3394, "rev__ZN13gtasa_lib_l0526L05S_SeaSparrowOrdnancePosE", 0, 12},
        {0xCB33A0, "rev__ZN13gtasa_lib_l0523L05S_MustangOrdnancePosE", 0, 12},
        {0xCB33AC, "rev__ZN13gtasa_lib_l0524L05S_HarrierOrdnancePos1E", 0, 12},
        {0xCB33B8, "rev__ZN13gtasa_lib_l0524L05S_HarrierOrdnancePos2E", 0, 12},
        {0xCB33C4, "rev__ZN13gtasa_lib_l0523L05S_TornadoOrdnancePosE", 0, 12},
        {0xCB33D0, "rev__ZN13gtasa_lib_l0523L05S_RCBaronOrdnancePosE", 0, 12}};
    s.exps = {w26::L05Reg(0x237F7C, 0, "__cxx_global_array_dtor@0x237f7c",
                          nullptr),
              w26::L05Reg(0x3A45D4, 0xCB3250, "_ZN9CColModelD1Ev",
                          "rev__ZN13gtasa_lib_l0515L05TestBladeColE")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_watercreatures_list,
        "_GLOBAL__sub_I_WaterCreatures.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_WaterCreatures.cpp";
    s.exts = {w26::Ext("_ZN10ListItem_cC2Ev", 0x43D7B8),
              w26::Ext("_ZN6List_cC1Ev", 0x43D7C4)};
    s.objs = {{0xCB4540, "rev_g_waterCreatureMan", 0, 9272}};
    s.exps = {w26::L05Reg(0x6B7F44, 0xCB4540,
                          "_ZN22WaterCreatureManager_cD2Ev",
                          "rev_g_waterCreatureMan")};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_font_sprite, "_GLOBAL__sub_I_font.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_font.cpp";
    s.exts = {w26::Ext("_ZN9CSprite2dC1Ev", 0x6ECC84)};
    s.objs = {{0xCCC398, "rev__ZN5CFont6SpriteE", 0, 24},
              {0xCCC3B0, "rev__ZN5CFont9PS2SpriteE", 0, 120}};
    s.exps = {w26::L05Reg(0x239094, 0, "__cxx_global_array_dtor@0x239094",
                          nullptr),
              w26::L05Reg(0x2390C8, 0, "__cxx_global_array_dtor.4@0x2390c8",
                          nullptr)};
    w26::RunCase(c, s);
}
// Baca FXTime/DarknessDefault (.data) + RsGlobal+8/+0xC; semua
// input di-seed ke rev, output dibandingkan byte per byte.
DT_TEST(globalctor, w26_posteffects_mutable,
        "_GLOBAL__sub_I_PostEffects.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_PostEffects.cpp";
    s.objs = {
        {0xCEA528, "rev__ZN13gtasa_lib_l0518L05Col_PostEffectsE", 0, 16},
        {0xCEA6A5, "rev__ZN12CPostEffects20m_NightVisionMainColE", 0, 4},
        {0xCEA6AC, "rev__ZN12CPostEffects29m_fNightVisionSwitchOnFXCountE", 0, 4},
        {0xCEA6B0, "rev__ZN12CPostEffects32m_fInfraredVisionSwitchOnFXCountE", 0, 4},
        {0xCEA6B5, "rev__ZN12CPostEffects19m_InfraredVisionColE", 0, 4},
        {0xCEA6B9, "rev__ZN12CPostEffects23m_InfraredVisionMainColE", 0, 4},
        {0xCEA6C8, "rev__ZN12CPostEffects21m_HeatHazeFXScanSizeXE", 0, 4},
        {0xCEA6CC, "rev__ZN12CPostEffects21m_HeatHazeFXScanSizeYE", 0, 4},
        {0xCEA6D0, "rev__ZN12CPostEffects23m_HeatHazeFXRenderSizeXE", 0, 4},
        {0xCEA6D4, "rev__ZN12CPostEffects23m_HeatHazeFXRenderSizeYE", 0, 4},
        {0xCEA6DC, "rev__ZN12CPostEffects21m_DarknessFilterAlphaE", 0, 4},
        {0xCEA6E1, "rev__ZN12CPostEffects9m_CCTVcolE", 0, 4},
        {0xCEA6F0, "rev__ZN12CPostEffects18m_RadiosityPixelsXE", 0, 4},
        {0xCEA6F4, "rev__ZN12CPostEffects18m_RadiosityPixelsYE", 0, 4},
        {0xCEA6FF, "rev__ZN12CPostEffects10m_waterColE", 0, 4}};
    s.seeds = {
        w26::Seed(0x88EB98, "rev__ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE", 0, 4),
        w26::Seed(0x88EBD4, "rev__ZN12CPostEffects28m_DarknessFilterAlphaDefaultE", 0, 4),
        w26::Seed(0xC9B328, "rev_RsGlobal", 8, 8)};
    w26::RunCase(c, s);
}
// Baca MobileSettings::settings+0xD8; input di-seed ke rev.
DT_TEST(globalctor, w26_shadows_mutable, "_GLOBAL__sub_I_Shadows.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Shadows.cpp";
    s.objs = {{0xCEB1B0, "rev__ZN13gtasa_lib_l0514L05Col_ShadowsE", 0, 16},
              {0xCF76E0, "rev__ZL24MAX_DISTANCE_PED_SHADOWS", 0, 4},
              {0xCF76E4, "rev__ZL28MAX_DISTANCE_PED_SHADOWS_SQR", 0, 4}};
    s.seeds = {w26::Seed(0x8BEC10, "rev__ZN14MobileSettings8settingsE",
                         0xD8, 4)};
    w26::RunCase(c, s);
}
// L06.
DT_TEST(globalctor, w26_weather_vtable, "_GLOBAL__sub_I_weather.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_weather.cpp";
    s.objs = {
        {0xD21648, "rev__ZN13gtasa_lib_l0624COLMISSIONMARKER_weatherE", 0, 4},
        {0xD2164C, "rev__ZN13gtasa_lib_l0623COLMISSIONARROW_weatherE", 0, 4},
        {0xD21650, "rev__ZN13gtasa_lib_l0622COLMISSIONTUBE_weatherE", 0, 4},
        {0xD21654, "rev__ZN13gtasa_lib_l0623COLMISSIONTORUS_weatherE", 0, 4},
        {0xD21658, "rev__ZN8CWeather20m_WeatherAudioEntityE", 0, 152}};
    s.ptrs = {w26::VPtr(4, 0, 0x82F8F0, "rev__ZTV21CAEWeatherAudioEntity")};
    s.exps = {w26::RevReg(0x6F2FA4, 0xD21658, "rev__ZN14CAEAudioEntityD2Ev",
                          "rev__ZN8CWeather20m_WeatherAudioEntityE")};
    w26::RunCase(c, s);
}
// CMemoryHeap ctor: str xzr [x0] saja, x3.
DT_TEST(globalctor, w26_memorymgr_ext, "_GLOBAL__sub_I_MemoryMgr.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_MemoryMgr.cpp";
    s.exts = {w26::Ext("_ZN11CMemoryHeapC1Ev", 0x6F6B2C)};
    s.objs = {{0xD28370, "rev__ZN12_GLOBAL__N_19gMainHeapE", 0, 120},
              {0xD283E8, "rev__ZN12_GLOBAL__N_110gSmallHeapE", 0, 120},
              {0xD28460, "rev__ZN12_GLOBAL__N_115gScratchPadHeapE", 0, 120},
              {0xD284E8, "rev__ZN10CMemoryMgr9m_idStackE", 0, 68}};
    w26::RunCase(c, s);
}
DT_TEST(globalctor, w26_weapon_ext, "_GLOBAL__sub_I_Weapon.cpp") {
    w26::Spec s;
    s.ctor = "_GLOBAL__sub_I_Weapon.cpp";
    s.zeroSeed = true;
    s.exts = {w26::Ext("_ZN9CColModelC1Ev", 0x3A45A4)};
    s.objs = {
        {0xD2B018, "rev__ZN13gtasa_lib_l0623COLMISSIONMARKER_WeaponE", 0, 4},
        {0xD2B01C, "rev__ZN13gtasa_lib_l0622COLMISSIONARROW_WeaponE", 0, 4},
        {0xD2B020, "rev__ZN13gtasa_lib_l0621COLMISSIONTUBE_WeaponE", 0, 4},
        {0xD2B024, "rev__ZN13gtasa_lib_l0622COLMISSIONTORUS_WeaponE", 0, 4},
        {0xD2B030, "rev__ZN7CWeapon16ms_PelletTestColE", 0, 56}};
    s.exps = {w26::RevReg(0x3A45D4, 0xD2B030, "rev__ZN9CColModelD1Ev",
                          "rev__ZN7CWeapon16ms_PelletTestColE")};
    w26::RunCase(c, s);
}
