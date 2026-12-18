// DRAFT batch8 slice B — satu-satunya klaim sah dari 35 baris
// duplikat/fragmen sisa: __cxx_global_array_dtor.42@0x2324E4
// (OSWrapperInt gamepads[4] array dtor, 128B). Lihat
// B-gdtor-fragmen.md untuk bukti 34 baris lain TIDAK diklaim
// (6 bare-ret tanpa badan rev callable, 0x232464 pointers badan
// rev undefined/.comm stub, 27 fragmen e843419@ bukan fungsi).
// UPDATE batch16: badan rev pointers kini terdefinisi di source
// (gtasa_lib_l44::GlobalArrayDtor_pointers) dan 6 bare-ret
// berbadan asm-sufiks, jadi file ini menambah case pointers
// __cxx_global_array_dtor@0x232464 pola yang sama persis di
// bawah (klaim .42 tidak diubah); 6 bare-ret diklaim di
// wave30/w30_array_dtor_bare_ret (19 klaim).
//
// Integrator: pindahkan ke device-test/native/tests/ (include
// "../framework.h" sudah sesuai posisi itu), regen
// gen_includes.py, run terfilter batch8. Klaim qualified
// "mangled@0xADDR" tepat 1 baris ledger (gen_includes.py +
// apply_verified.py); orig via pairAt(alamat ledger), rev via
// nama ekspor penuh gtasa_lib_l44 (T di libgtarev.a, TERAMATI
// llvm-nm). Verified TIDAK naik dari file ini; hanya A/B
// perangkat yang menaikkannya. BELUM di-build APK / dijalankan
// di perangkat (ADB tidak terjangkau saat draft ditulis).
//
// Bukti badan (disasm libGTASA.so ab39a4ce @0x2324E4, TERAMATI):
// gamepads[3..0] (elem 0x188, base GOT->0x8B5A70), per elemen
// hanya OSArray member +0x58/+0x5C (int32) di-nol-kan dan
// free(ptr@+0x60) bila non-null lalu ptr di-nol-kan; urutan
// store interleaved persis seperti source rev
// L44LibStringUtils.cpp GlobalArrayDtor_OSWrapperInt. Satu-
// satunya panggilan keluar: PLT free (GOT 0x847F38 free@LIBC).
//
// Metode: seed gamepads kedua sisi pola identik + field OSArray
// nonzero + ptr sentinel per elemen; slot GOT "free" kedua DSO
// di-patch ke perekam (pola wave26/batch4) yang mencatat urutan
// argumen ternormalisasi indeks elemen + mask field-yang-sudah-
// nol saat free dipanggil (membuktikan urutan interleaved,
// bukan hanya hasil akhir). free asli TIDAK dipanggil (sentinel
// bukan heap); yang diuji badan gdtor, isi free bukan klaim.
// Snapshot-diff segmen RW kedua DSO di luar gamepads+slot
// DT_JMPREL harus nol (tidak ada store lain). Skenario ptr
// hadir/absen per elemen + mutasi perekam (scribble byte non-
// OSArray dan field a[0] yang wajib di-nol-kan terakhir).
// Setup gagal eksplisit (fail closed, badan tidak dipanggil)
// bila pairAt/storage/slot GOT free tidak resolvable — tanpa
// patch free, sentinel tidak boleh dibebaskan free asli dan
// urutan free tidak teramati, jadi klaim akan parsial.
#include "../framework.h"

#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch8b {

constexpr size_t kElem = 0x188;
constexpr size_t kSize = 4 * kElem; // 1568, gamepads @0x8B5A70
constexpr size_t kOffA = 0x58, kOffB = 0x5C, kOffP = 0x60;

struct Range {
    uintptr_t lo = 0, hi = 0;
};
struct Dso {
    uintptr_t base = 0;
    std::vector<Range> rw;
    std::vector<Range> jmpSlots;
    void** freeSlot = nullptr;
};

// Parse ELF in-memory (pola wave26): segmen RW + slot GOT free.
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
        const char* name =
            reinterpret_cast<const char*>(strtab + s->st_name);
        out.jmpSlots.push_back({out.base + rel->r_offset,
                                out.base + rel->r_offset + sizeof(void*)});
        if (std::strcmp(name, "free") == 0)
            out.freeSlot =
                reinterpret_cast<void**>(out.base + rel->r_offset);
    }
    return out.freeSlot != nullptr;
}

struct Snapshot {
    std::vector<Range> ranges;
    std::vector<std::vector<uint8_t>> bytes;
    void Take(const std::vector<Range>& rw) {
        ranges = rw;
        bytes.clear();
        for (const Range& r : ranges) {
            std::vector<uint8_t> b(r.hi - r.lo);
            std::memcpy(b.data(), reinterpret_cast<const void*>(r.lo),
                        b.size());
            bytes.push_back(std::move(b));
        }
    }
    bool CleanOutside(const std::vector<Range>& excl) const {
        for (size_t i = 0; i < ranges.size(); ++i) {
            const uint8_t* now =
                reinterpret_cast<const uint8_t*>(ranges[i].lo);
            for (size_t j = 0; j < bytes[i].size(); ++j) {
                if (now[j] == bytes[i][j]) continue;
                uintptr_t addr = ranges[i].lo + j;
                bool excluded = false;
                for (const Range& e : excl)
                    if (addr >= e.lo && addr < e.hi) {
                        excluded = true;
                        break;
                    }
                if (!excluded) return false;
            }
        }
        return true;
    }
};

// Perekam free: state per sisi di-set sebelum panggilan badan.
struct FreeLog {
    int elem[4];        // indeks elemen per panggilan, urutan panggil
    unsigned zeroMask[4]; // bit (i*2+0)=a[i] nol, (i*2+1)=b[i] nol
    int n = 0;
};
FreeLog* g_log = nullptr;
unsigned char* g_base = nullptr; // gamepads sisi aktif
void* g_tokens[4] = {};
bool g_mutate = false;
// Geometri array aktif untuk perekam (batch16: case pointers
// memakai perekam yang sama dengan elemen/offset-nya sendiri;
// default = gamepads, perilaku case .42 tidak berubah).
size_t g_recElem = kElem, g_recOffA = kOffA, g_recOffB = kOffB;

uint32_t Get32(const unsigned char* p, size_t off) {
    uint32_t v;
    std::memcpy(&v, p + off, 4);
    return v;
}
void Put32(unsigned char* p, size_t off, uint32_t v) {
    std::memcpy(p + off, &v, 4);
}
void PutPtr(unsigned char* p, size_t off, void* v) {
    std::memcpy(p + off, &v, sizeof v);
}

extern "C" void RecFree(void* ptr) {
    if (!g_log || g_log->n >= 4) return;
    int idx = -1;
    for (int i = 0; i < 4; ++i)
        if (ptr == g_tokens[i]) idx = i;
    unsigned mask = 0;
    for (int i = 0; i < 4; ++i) {
        if (Get32(g_base, i * g_recElem + g_recOffA) == 0)
            mask |= 1u << (i * 2);
        if (Get32(g_base, i * g_recElem + g_recOffB) == 0)
            mask |= 1u << (i * 2 + 1);
    }
    g_log->elem[g_log->n] = idx; // -1 = argumen asing -> gagal banding
    g_log->zeroMask[g_log->n] = mask;
    ++g_log->n;
    if (g_mutate && g_log->n == 1) {
        g_base[0x10] = 0xEE; // byte non-OSArray: wajib tak disentuh badan
        Put32(g_base, g_recOffA, 0xDEADBEEFu); // a[0]: wajib di-nol-kan terakhir
    }
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool Apply(void** s) {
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
        *slot = reinterpret_cast<void*>(&RecFree);
        ok = true;
        return true;
    }
    void Restore() {
        if (ok && slot) *slot = old; // halaman tetap RW di fork child
        ok = false;
    }
};

// Mask nol yang diharapkan saat free(elem) menurut jadwal store
// disasm (simulasi urutan: b3,free3,a3, b2,free2,a2, b1,free1,a1,
// b0,free0,a0; free dilewati bila ptr elemen itu null, store
// tetap jalan). Hanya untuk assert absolut; bukti utama adalah
// log orig == log rev.
unsigned ExpectedMask(int presentMask, int atElem) {
    unsigned mask = 0;
    for (int i = 3; i >= 0; --i) {
        mask |= 1u << (i * 2 + 1); // b[i]
        if ((presentMask >> i) & 1) {
            if (i == atElem) return mask;
        }
        mask |= 1u << (i * 2); // a[i]
    }
    return mask;
}

} // namespace batch8b

DT_TEST(batch8, b_gdtor_oswrapperint,
        "__cxx_global_array_dtor.42@0x2324E4") {
    using namespace batch8b;
    using Fn = void (*)();
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt<Fn>(0x2324E4,
                      "rev__ZN13gtasa_lib_l4428GlobalArrayDtor_"
                      "OSWrapperIntEv",
                      o, r))
        return;
    auto* oPad = c.orig<unsigned char*>("gamepads");
    auto* rPad = c.rev<unsigned char*>("gamepads");
    c.check(oPad && rPad, "gamepads resolvable both sides");
    if (!oPad || !rPad) return;

    Dso oDso, rDso;
    bool parsed = ParseDso((void*)o, oDso) && ParseDso((void*)r, rDso);
    c.check(parsed, "ParseDso + GOT free slot both sides");
    if (!parsed) return;
    GotPatch oPatch, rPatch;
    bool patched = oPatch.Apply(oDso.freeSlot) &&
                   rPatch.Apply(rDso.freeSlot);
    c.check(patched, "GOT free patch both sides (fail closed)");
    if (!patched) {
        oPatch.Restore();
        rPatch.Restore();
        return;
    }

    unsigned char savedO[kSize], savedR[kSize];
    std::memcpy(savedO, oPad, kSize);
    std::memcpy(savedR, rPad, kSize);

    // bit i = ptr elemen i hadir (non-null sentinel)
    const int kScenarios[] = {0xF, 0x0, 0xA, 0x5, 0x8, 0x1, 0x6};
    for (int present : kScenarios) {
        for (int mutate = 0; mutate < 2; ++mutate) {
            if (mutate && present == 0) continue; // tak ada free pertama
            unsigned char finalBuf[2][kSize];
            FreeLog logs[2];
            for (int side = 0; side < 2; ++side) {
                unsigned char* pad = side ? rPad : oPad;
                for (size_t i = 0; i < kSize; ++i)
                    pad[i] = (unsigned char)(0x5A + i * 37);
                void* tokens[4];
                for (int i = 0; i < 4; ++i) {
                    Put32(pad, i * kElem + kOffA, 0xA0000000u + i);
                    Put32(pad, i * kElem + kOffB, 0xB0000000u + i);
                    tokens[i] = reinterpret_cast<void*>(
                        (uintptr_t)(0xB80000 + i * 0x100));
                    PutPtr(pad, i * kElem + kOffP,
                           ((present >> i) & 1) ? tokens[i] : nullptr);
                }
                FreeLog log{};
                g_log = &log;
                g_base = pad;
                for (int i = 0; i < 4; ++i) g_tokens[i] = tokens[i];
                g_mutate = mutate != 0;
                Snapshot snap;
                snap.Take(side ? rDso.rw : oDso.rw);
                (side ? r : o)();
                std::vector<Range> excl =
                    side ? rDso.jmpSlots : oDso.jmpSlots;
                excl.push_back({reinterpret_cast<uintptr_t>(pad),
                                reinterpret_cast<uintptr_t>(pad) + kSize});
                c.check(snap.CleanOutside(excl),
                        "no stores outside gamepads");
                logs[side] = log;
                std::memcpy(finalBuf[side], pad, kSize);
            }
            g_log = nullptr;
            g_mutate = false;
            // Log free: urutan elemen 3..0 yang hadir, mask sama
            // antar sisi dan sama dengan jadwal disasm.
            c.expectEq(logs[0].n, logs[1].n, "free count orig==rev");
            int expectN = 0;
            for (int i = 3; i >= 0; --i)
                if ((present >> i) & 1) ++expectN;
            c.expectEq(logs[0].n, expectN, "free count == present ptrs");
            for (int k = 0; k < logs[0].n && k < 4; ++k) {
                c.expectEq(logs[0].elem[k], logs[1].elem[k],
                           "free order orig==rev");
                c.expectEq(logs[0].zeroMask[k], logs[1].zeroMask[k],
                           "zero-mask at free orig==rev");
                if (logs[0].elem[k] >= 0)
                    c.expectEq(logs[0].zeroMask[k],
                               ExpectedMask(present, logs[0].elem[k]),
                               "zero-mask == disasm schedule");
            }
            // Hasil akhir: seluruh 1568B identik antar sisi
            // (field OSArray nol, ptr nol, pola lain utuh,
            // mutasi 0xEE bertahan sama).
            c.expectMem(finalBuf[0], finalBuf[1], kSize,
                        "gamepads final orig==rev");
            for (int i = 0; i < 4; ++i) {
                c.check(Get32(finalBuf[0], i * kElem + kOffA) == 0 &&
                            Get32(finalBuf[0], i * kElem + kOffB) == 0,
                        "OSArray fields zeroed");
                void* p;
                std::memcpy(&p, finalBuf[0] + i * kElem + kOffP,
                            sizeof p);
                c.check(p == nullptr, "OSArray ptr zeroed");
            }
        }
    }

    std::memcpy(oPad, savedO, kSize);
    std::memcpy(rPad, savedR, kSize);
    oPatch.Restore();
    rPatch.Restore();
}

// batch16: pointers[4] array dtor 0x232464 (128B), pola sama
// persis case .42 di atas (seed identik, GOT free dipatch
// perekam, mask jadwal store, segment-diff di luar pointers).
// Badan rev gtasa_lib_l44::GlobalArrayDtor_pointers baru
// terdefinisi di source batch16 (sebelumnya deklarasi saja ->
// stub .comm, tidak bisa diklaim). Elemen 0x78, OSArray
// +0x28/+0x2C/+0x30, pointers @0x8B5028 (TERAMATI disasm,
// B-gdtor-fragmen.md). Jadwal store rev dicerminkan dari badan
// .42 (INFERENSI); mask orig==rev + ExpectedMask di bawah yang
// membuktikannya di perangkat, gagal tertutup bila beda.
DT_TEST(batch8, b_gdtor_pointers,
        "__cxx_global_array_dtor@0x232464") {
    using namespace batch8b;
    constexpr size_t kPElem = 0x78;
    constexpr size_t kPSize = 4 * kPElem; // 480, pointers @0x8B5028
    constexpr size_t kPOffA = 0x28, kPOffB = 0x2C, kPOffP = 0x30;
    using Fn = void (*)();
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt<Fn>(0x232464,
                      "rev__ZN13gtasa_lib_l4424GlobalArrayDtor_"
                      "pointersEv",
                      o, r))
        return;
    auto* oPtr = c.orig<unsigned char*>("pointers");
    auto* rPtr = c.rev<unsigned char*>("pointers");
    c.check(oPtr && rPtr, "pointers resolvable both sides");
    if (!oPtr || !rPtr) return;

    Dso oDso, rDso;
    bool parsed = ParseDso((void*)o, oDso) && ParseDso((void*)r, rDso);
    c.check(parsed, "ParseDso + GOT free slot both sides");
    if (!parsed) return;
    GotPatch oPatch, rPatch;
    bool patched = oPatch.Apply(oDso.freeSlot) &&
                   rPatch.Apply(rDso.freeSlot);
    c.check(patched, "GOT free patch both sides (fail closed)");
    if (!patched) {
        oPatch.Restore();
        rPatch.Restore();
        return;
    }
    g_recElem = kPElem;
    g_recOffA = kPOffA;
    g_recOffB = kPOffB;

    unsigned char savedO[kPSize], savedR[kPSize];
    std::memcpy(savedO, oPtr, kPSize);
    std::memcpy(savedR, rPtr, kPSize);

    const int kScenarios[] = {0xF, 0x0, 0xA, 0x5, 0x8, 0x1, 0x6};
    for (int present : kScenarios) {
        for (int mutate = 0; mutate < 2; ++mutate) {
            if (mutate && present == 0) continue;
            unsigned char finalBuf[2][kPSize];
            FreeLog logs[2];
            for (int side = 0; side < 2; ++side) {
                unsigned char* ptr = side ? rPtr : oPtr;
                for (size_t i = 0; i < kPSize; ++i)
                    ptr[i] = (unsigned char)(0x5A + i * 37);
                void* tokens[4];
                for (int i = 0; i < 4; ++i) {
                    Put32(ptr, i * kPElem + kPOffA, 0xA0000000u + i);
                    Put32(ptr, i * kPElem + kPOffB, 0xB0000000u + i);
                    tokens[i] = reinterpret_cast<void*>(
                        (uintptr_t)(0xB80000 + i * 0x100));
                    PutPtr(ptr, i * kPElem + kPOffP,
                           ((present >> i) & 1) ? tokens[i] : nullptr);
                }
                FreeLog log{};
                g_log = &log;
                g_base = ptr;
                for (int i = 0; i < 4; ++i) g_tokens[i] = tokens[i];
                g_mutate = mutate != 0;
                Snapshot snap;
                snap.Take(side ? rDso.rw : oDso.rw);
                (side ? r : o)();
                std::vector<Range> excl =
                    side ? rDso.jmpSlots : oDso.jmpSlots;
                excl.push_back({reinterpret_cast<uintptr_t>(ptr),
                                reinterpret_cast<uintptr_t>(ptr) + kPSize});
                c.check(snap.CleanOutside(excl),
                        "no stores outside pointers");
                logs[side] = log;
                std::memcpy(finalBuf[side], ptr, kPSize);
            }
            g_log = nullptr;
            g_mutate = false;
            c.expectEq(logs[0].n, logs[1].n, "free count orig==rev");
            int expectN = 0;
            for (int i = 3; i >= 0; --i)
                if ((present >> i) & 1) ++expectN;
            c.expectEq(logs[0].n, expectN, "free count == present ptrs");
            for (int k = 0; k < logs[0].n && k < 4; ++k) {
                c.expectEq(logs[0].elem[k], logs[1].elem[k],
                           "free order orig==rev");
                c.expectEq(logs[0].zeroMask[k], logs[1].zeroMask[k],
                           "zero-mask at free orig==rev");
                if (logs[0].elem[k] >= 0)
                    c.expectEq(logs[0].zeroMask[k],
                               ExpectedMask(present, logs[0].elem[k]),
                               "zero-mask == disasm schedule");
            }
            c.expectMem(finalBuf[0], finalBuf[1], kPSize,
                        "pointers final orig==rev");
            for (int i = 0; i < 4; ++i) {
                c.check(Get32(finalBuf[0], i * kPElem + kPOffA) == 0 &&
                            Get32(finalBuf[0], i * kPElem + kPOffB) == 0,
                        "OSArray fields zeroed");
                void* p;
                std::memcpy(&p, finalBuf[0] + i * kPElem + kPOffP,
                            sizeof p);
                c.check(p == nullptr, "OSArray ptr zeroed");
            }
        }
    }

    std::memcpy(oPtr, savedO, kPSize);
    std::memcpy(rPtr, savedR, kPSize);
    g_recElem = kElem;
    g_recOffA = kOffA;
    g_recOffB = kOffB;
    oPatch.Restore();
    rPatch.Restore();
}
