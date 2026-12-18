// Installer GOT perekam GL (batch25, S6a): memasang rec_*
// gl_recorder.h ke 74 slot DT_JMPREL x 2 DSO (libGTASA.so +
// libdtrev.so) = 148 slot, fail-closed.
//
// Pola: GotPatch wave26/wave37 + GotSet batch17/time_rand.h
// (parse ELF in-memory dari dladdr -> slot DT_JMPREL per nama
// -> mprotect RW di fork child -> tulis perekam -> pulihkan
// nilai lama; halaman dibiarkan RW di child yang akan _exit).
// Yang baru di sini: preflight KEDUA DSO sebelum patch apa
// pun, dan penolakan atas slot absen/duplikat/ekstra.
//
// Fail-closed, persisnya:
//  - Preflight per DSO: ELF64 LSB, PT_DYNAMIC, DT_JMPREL/
//    DT_PLTRELSZ/DT_SYMTAB/DT_STRTAB ada, DT_PLTREL=DT_RELA
//    bila ada, pltrelsz kelipatan Elf64_Rela. Ke-74 nama GOT
//    tabel kEntryPoints wajib tepat satu slot masing-masing;
//    nama dinamis (3, hanya eglGetProcAddress) TIDAK boleh
//    punya slot; nama gl[A-Z]*/egl[A-Z]* lain di JMPREL =
//    tabel stale/jalur tak terekam -> gagal. Slot yang sama
//    untuk dua nama, atau slot sudah berisi rec_* (install
//    ganda/sisa patch) -> gagal. Semua itu SEBELUM satu byte
//    GOT ditulis, jadi gagal preflight = 0 patch.
//  - Patch: mprotect per slot (halaman slot + 1 pointer untuk
//    slot menyeberang halaman). Gagal di tengah -> semua patch
//    parsial KEDUA DSO dipulihkan, InstallBoth false.
//  - Restore(): nilai lama dikembalikan, idempoten; halaman
//    tetap RW (fork child per case, pola loader existing).
//    Destruktor memanggil Restore() sebagai jaring pengaman,
//    tapi adapter wajib Restore() eksplisit + verifikasi.
//
// Batas jujur:
//  - Hanya jalur PLT (DT_JMPREL). GLOB_DAT/copy-reloc/pointer
//    fungsi hasil dlsym/eglGetProcAddress asli TIDAK tercakup;
//    eglGetProcAddress perekam menutup nama dinamis dikenal
//    dan men-flag sisanya, tapi pointer GL yang sudah diambil
//    kode sebelum install tidak bisa ditarik kembali.
//  - d_ptr DT_* dinormalisasi dua konvensi loader: vaddr
//    mentah (bias+vaddr, pola wave26/time_rand di bionic)
//    atau sudah direlokasi in-place oleh loader (glibc host,
//    terbukti segfault smoke batch25 sebelum normalisasi).
//    Hasil normalisasi + r_offset + st_name dicek terhadap
//    rentang PT_LOAD/DT_STRSZ; di luar rentang = preflight
//    gagal, bukan deref membabi buta. Konvensi bionic di
//    perangkat nyata tetap BELUM TERBUKTI.
//  - BELUM TERBUKTI di perangkat: mprotect halaman GOT RELRO
//    libGTASA.so/libdtrev.so di fork child Android, parse ELF
//    kedua DSO asli, dan panggilan PLT nyata fungsi target.
//    Bukti host (smoke batch25 atas DSO sintetis) bukan bukti
//    perangkat. Case diagnostik gl_installer_diag (0 klaim)
//    adalah gerbangnya; sebelum lulus di perangkat, tidak
//    ada klaim verified dari perekam ini.
//  - Jendela patch sesempit mungkin: GOT libdtrev ikut
//    terpatch, jadi kode adapter sendiri tidak boleh
//    memanggil gl*/egl* asli di dalam jendela (panggil lewat
//    rec_* atau slot secara eksplisit bila memang diagnostik).
#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1  // dladdr (host glibc)
#endif
#include "gl_recorder.h"

#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

namespace glrec {

struct GotInstaller {
    // Indeks DSO: 0 = orig (libGTASA.so), 1 = rev (libdtrev.so).
    static constexpr int kDsoCount = 2;
    static constexpr std::size_t kSlotCount = kGotEntryPointCount;
    static_assert(kSlotCount == 74, "tabel GOT berubah: perbarui dokumen");

    void** slot[kDsoCount][kSlotCount] = {};
    void* old[kDsoCount][kSlotCount] = {};
    bool patched[kDsoCount][kSlotCount] = {};
    uintptr_t base[kDsoCount] = {};
    int present[kDsoCount] = {0, 0};
    bool installed = false;

    GotInstaller() = default;
    GotInstaller(const GotInstaller&) = delete;
    GotInstaller& operator=(const GotInstaller&) = delete;
    ~GotInstaller() { Restore(); }

    int PatchedCount() const {
        int n = 0;
        for (int d = 0; d < kDsoCount; ++d)
            for (std::size_t i = 0; i < kSlotCount; ++i)
                if (patched[d][i]) ++n;
        return n;
    }
    // Slot entry ke-i (urutan kEntryPoints, hanya non-dinamis
    // yang punya slot; i dihitung di antara 74 GOT saja).
    void** Slot(int dso, std::size_t i) const {
        return (dso >= 0 && dso < kDsoCount && i < kSlotCount)
                   ? slot[dso][i]
                   : nullptr;
    }
    void* OldValue(int dso, std::size_t i) const {
        return (dso >= 0 && dso < kDsoCount && i < kSlotCount)
                   ? old[dso][i]
                   : nullptr;
    }

    // anyFnOrig/anyFnRev: alamat fungsi apa pun di masing-
    // masing DSO (dladdr -> base). Sukses hanya bila tepat
    // 148 slot terpatch ke rec_* tabel.
    bool InstallBoth(void* anyFnOrig, void* anyFnRev,
                     std::string* why) {
        auto fail = [&](const std::string& msg) {
            if (why) *why = msg;
            Restore();
            return false;
        };
        // Tolak ganda TANPA Restore: patch yang sudah terpasang
        // bukan milik percobaan ini (smoke batch25 menangkap
        // versi yang ikut memulihkannya).
        if (installed) {
            if (why) *why = "installer sudah terpasang";
            return false;
        }
        void* anchors[kDsoCount] = {anyFnOrig, anyFnRev};
        const char* labels[kDsoCount] = {"orig", "rev"};
        // Preflight kedua DSO dulu: 0 patch bila ada yang gagal.
        for (int d = 0; d < kDsoCount; ++d) {
            std::string w;
            if (!Preflight(d, anchors[d], &w))
                return fail(std::string(labels[d]) + ": " + w);
        }
        long ps = sysconf(_SC_PAGESIZE);
        if (ps <= 0) return fail("sysconf(_SC_PAGESIZE) gagal");
        for (int d = 0; d < kDsoCount; ++d) {
            std::size_t gi = 0;
            for (std::size_t e = 0; e < kEntryPointCount; ++e) {
                if (kEntryPoints[e].dynamic) continue;
                void** s = slot[d][gi];
                uintptr_t page = reinterpret_cast<uintptr_t>(s) &
                                 ~(uintptr_t)(ps - 1);
                // +sizeof(void*): slot bisa menyeberang halaman.
                if (mprotect(reinterpret_cast<void*>(page),
                             (size_t)ps + sizeof(void*),
                             PROT_READ | PROT_WRITE) != 0)
                    return fail(std::string(labels[d]) +
                                ": mprotect slot " +
                                kEntryPoints[e].name + " gagal");
                old[d][gi] = *s;
                *s = kEntryPoints[e].fn;
                patched[d][gi] = true;
                ++gi;
            }
        }
        if (PatchedCount() != 148)
            return fail("jumlah patch != 148: " +
                        std::to_string(PatchedCount()));
        installed = true;
        if (why) *why = "";
        return true;
    }

    void Restore() {
        for (int d = 0; d < kDsoCount; ++d)
            for (std::size_t i = 0; i < kSlotCount; ++i)
                if (patched[d][i] && slot[d][i])
                    *slot[d][i] = old[d][i];
        for (int d = 0; d < kDsoCount; ++d)
            for (std::size_t i = 0; i < kSlotCount; ++i)
                patched[d][i] = false;
        installed = false;
        // Halaman dibiarkan RW: fork child per case (wave26).
    }

  private:
    static bool IsGlLike(const char* name) {
        // gl[A-Z]* / egl[A-Z]*; "globalVM" dsb. bukan GL.
        if (name[0] == 'g' && name[1] == 'l' &&
            name[2] >= 'A' && name[2] <= 'Z')
            return true;
        return name[0] == 'e' && name[1] == 'g' && name[2] == 'l' &&
               name[3] >= 'A' && name[3] <= 'Z';
    }
    // Indeks GOT (0..73) nama di tabel, -1 dinamis, -2 asing.
    static int TableIndex(const char* name) {
        int gi = 0;
        for (std::size_t e = 0; e < kEntryPointCount; ++e) {
            if (std::strcmp(name, kEntryPoints[e].name) == 0)
                return kEntryPoints[e].dynamic ? -1 : gi;
            if (!kEntryPoints[e].dynamic) ++gi;
        }
        return -2;
    }

    bool Preflight(int dso, void* anyFn, std::string* why) {
        auto fail = [&](const std::string& msg) {
            if (why) *why = msg;
            return false;
        };
        for (std::size_t i = 0; i < kSlotCount; ++i) {
            slot[dso][i] = nullptr;
            old[dso][i] = nullptr;
            patched[dso][i] = false;
        }
        present[dso] = 0;
        base[dso] = 0;
        Dl_info info{};
        if (!anyFn || !dladdr(anyFn, &info) || !info.dli_fbase)
            return fail("dladdr anchor gagal");
        uintptr_t b = reinterpret_cast<uintptr_t>(info.dli_fbase);
        base[dso] = b;
        const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(b);
        if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 ||
            eh->e_ident[EI_CLASS] != ELFCLASS64 ||
            eh->e_ident[EI_DATA] != ELFDATA2LSB)
            return fail("bukan ELF64 LSB di base dladdr");
        if (eh->e_phoff == 0 || eh->e_phentsize < sizeof(Elf64_Phdr) ||
            eh->e_phnum == 0 || eh->e_phnum > 128)
            return fail("program header tak masuk akal");
        // Rentang vaddr PT_LOAD + bias muat: runtime = bias+vaddr.
        uintptr_t minVaddr = ~uintptr_t(0), span = 0;
        uintptr_t dynVaddr = 0;
        for (int i = 0; i < eh->e_phnum; ++i) {
            const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
                b + eh->e_phoff + (size_t)i * eh->e_phentsize);
            if (ph->p_type == PT_LOAD) {
                if (ph->p_vaddr < minVaddr) minVaddr = ph->p_vaddr;
                uintptr_t hi = ph->p_vaddr + ph->p_memsz;
                if (hi > span) span = hi;
            }
            if (ph->p_type == PT_DYNAMIC) dynVaddr = ph->p_vaddr;
        }
        if (span == 0 || minVaddr == ~uintptr_t(0) || dynVaddr == 0 ||
            dynVaddr >= span)
            return fail("PT_LOAD/PT_DYNAMIC tak masuk akal");
        uintptr_t bias = b - (minVaddr & ~uintptr_t(0xFFF));
        auto inRange = [&](uintptr_t rt) {
            return rt >= bias + (minVaddr & ~uintptr_t(0xFFF)) &&
                   rt < bias + span;
        };
        // d_ptr: vaddr mentah ATAU sudah direlokasi loader.
        auto normPtr = [&](uintptr_t v) -> uintptr_t {
            if (v < span) return bias + v;
            if (inRange(v)) return v;
            return 0;
        };
        const Elf64_Dyn* dyn =
            reinterpret_cast<const Elf64_Dyn*>(bias + dynVaddr);
        uintptr_t jmprel = 0, symtab = 0, strtab = 0;
        size_t pltrelsz = 0, strsz = 0;
        bool havePltrel = false;
        uint64_t pltrel = 0;
        for (int i = 0; i < 256; ++i) {
            const Elf64_Dyn* d = dyn + i;
            if (d->d_tag == DT_NULL) break;
            if (i == 255) return fail("DT_DYNAMIC tak berujung");
            if (d->d_tag == DT_JMPREL) jmprel = normPtr(d->d_un.d_ptr);
            if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
            if (d->d_tag == DT_PLTREL) {
                havePltrel = true;
                pltrel = d->d_un.d_val;
            }
            if (d->d_tag == DT_SYMTAB) symtab = normPtr(d->d_un.d_ptr);
            if (d->d_tag == DT_STRTAB) strtab = normPtr(d->d_un.d_ptr);
            if (d->d_tag == DT_STRSZ) strsz = d->d_un.d_val;
        }
        if (!jmprel || !symtab || !strtab || pltrelsz == 0 ||
            !inRange(jmprel) || !inRange(symtab) || !inRange(strtab) ||
            jmprel + pltrelsz < jmprel ||
            !inRange(jmprel + pltrelsz - 1))
            return fail("DT_JMPREL/SYMTAB/STRTAB/PLTRELSZ absen/"
                        "di luar rentang PT_LOAD");
        if (havePltrel && pltrel != DT_RELA)
            return fail("DT_PLTREL bukan DT_RELA");
        if (pltrelsz % sizeof(Elf64_Rela) != 0)
            return fail("DT_PLTRELSZ bukan kelipatan Rela");
        for (size_t off = 0; off < pltrelsz;
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(jmprel + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            uintptr_t symAddr = symtab + (size_t)sym * sizeof(Elf64_Sym);
            if (!inRange(symAddr) ||
                !inRange(symAddr + sizeof(Elf64_Sym) - 1))
                return fail("indeks simbol JMPREL di luar rentang");
            const auto* s =
                reinterpret_cast<const Elf64_Sym*>(symAddr);
            if (strsz != 0 && s->st_name >= strsz)
                return fail("st_name di luar DT_STRSZ");
            const char* name =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (!inRange(reinterpret_cast<uintptr_t>(name)) ||
                strnlen(name, 256) == 256)
                return fail("nama simbol JMPREL tak berujung");
            int ti = TableIndex(name);
            if (ti == -1)
                return fail(std::string("entry dinamis punya slot "
                                        "GOT (tabel stale): ") +
                            name);
            if (ti == -2) {
                if (IsGlLike(name))
                    return fail(std::string("import GL di luar "
                                            "tabel perekam: ") +
                                name);
                continue;  // import non-GL: bukan urusan installer
            }
            if (slot[dso][ti] != nullptr)
                return fail(std::string("slot duplikat: ") + name);
            if (rel->r_offset >= span ||
                !inRange(bias + rel->r_offset))
                return fail(std::string("r_offset slot di luar "
                                        "rentang: ") +
                            name);
            void** sptr =
                reinterpret_cast<void**>(bias + rel->r_offset);
            for (std::size_t i = 0; i < kSlotCount; ++i)
                if (slot[dso][i] == sptr)
                    return fail(std::string("alamat slot dipakai "
                                            "dua nama: ") +
                                name);
            slot[dso][ti] = sptr;
            ++present[dso];
        }
        if (present[dso] != (int)kSlotCount) {
            std::string missing;
            int gi = 0;
            for (std::size_t e = 0; e < kEntryPointCount; ++e) {
                if (kEntryPoints[e].dynamic) continue;
                if (!slot[dso][gi])
                    missing += (missing.empty() ? "" : ",") +
                               std::string(kEntryPoints[e].name);
                ++gi;
            }
            return fail("slot absen " +
                        std::to_string((int)kSlotCount - present[dso]) +
                        "/74: " + missing);
        }
        // Slot sudah berisi perekam = install ganda/sisa patch
        // case sebelumnya; old[] akan merekam rec_* sebagai
        // "asli" dan Restore tidak pernah memulihkan driver.
        int gi = 0;
        for (std::size_t e = 0; e < kEntryPointCount; ++e) {
            if (kEntryPoints[e].dynamic) continue;
            if (*slot[dso][gi] == kEntryPoints[e].fn)
                return fail(std::string("slot sudah berisi perekam "
                                        "(install ganda?): ") +
                            kEntryPoints[e].name);
            ++gi;
        }
        return true;
    }
};

}  // namespace glrec
