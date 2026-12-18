// Batch25 S6a: case DIAGNOSTIK installer GOT GL + hash
// tertunda vertex-attrib. TANPA KLAIM: DT_TEST di bawah
// sengaja tanpa daftar simbol (0 klaim, verified tidak
// bergerak oleh file ini, lulus/gagal sekalipun).
//
// Tujuan satu-satunya: gerbang perangkat untuk infra
// batch19/batch25 (proposals/batch25/gl-installer.md) —
// membuktikan di perangkat nyata bahwa (1) preflight+patch
// fail-closed 74 slot x 2 DSO = 148 jalan di fork child
// (parse ELF in-memory + mprotect halaman GOT RELRO kedua
// DSO), (2) slot terpatch benar-benar berisi rec_* tabel,
// (3) panggilan lewat slot kedua DSO tercatat perekam,
// (4) hash tertunda vertex-attrib CPU muncul di baris draw
// dan flags 0, (5) Restore mengembalikan nilai lama persis
// dan install ulang sesudah restore jalan.
//
// Yang TIDAK dibuktikan case ini (jangan dibaca lebih):
// panggilan PLT dari badan fungsi game/rev nyata (di sini
// slot dipanggil langsung oleh adapter), urutan GL fungsi
// target mana pun, hasil render, dan klaim fungsi apa pun.
// Case pertama yang mengklaim tetap wajib >=2 skenario +
// efek non-GL + notes batas klaim (batch18/batch19).
//
// Anchor dladdr: HandleBeachToysStuff hanya dipakai alamatnya
// untuk menemukan base kedua DSO, TIDAK dipanggil dan TIDAK
// diklaim di sini (klaimnya milik batch23/beach_toys).
#define _GNU_SOURCE 1
#include "../framework.h"
#include "../gl_installer.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace batch25gldiag {

const char* kAnchor = "_ZN11CWaterLevel20HandleBeachToysStuffEv";

// Satu siklus install -> verifikasi -> panggil -> restore.
// Mengembalikan false sesudah mencatat check gagal pertama
// yang relevan; installer selalu di-Restore sebelum kembali.
bool RunCycle(dt::Ctx& c, void* anchorOrig, void* anchorRev,
              const char* label) {
    glrec::GotInstaller inst;
    std::string why;
    bool ok = inst.InstallBoth(anchorOrig, anchorRev, &why);
    std::string msg = std::string(label) + " InstallBoth 148: " + why;
    c.check(ok, msg.c_str());
    if (!ok) {
        c.check(inst.PatchedCount() == 0,
                "gagal install = 0 patch tersisa (fail-closed)");
        return false;
    }
    c.expectEq((long)inst.present[0], 74L, "slot orig 74");
    c.expectEq((long)inst.present[1], 74L, "slot rev 74");
    c.expectEq((long)inst.PatchedCount(), 148L, "patch total 148");

    // Identitas slot: tiap slot = rec_* tabelnya, nilai lama
    // bukan perekam (preflight sudah menolak, verifikasi ulang).
    int identityBad = 0;
    std::size_t gi = 0;
    for (std::size_t e = 0; e < glrec::kEntryPointCount; ++e) {
        if (glrec::kEntryPoints[e].dynamic) continue;
        for (int d = 0; d < 2; ++d) {
            void** s = inst.Slot(d, gi);
            if (!s || *s != glrec::kEntryPoints[e].fn ||
                inst.OldValue(d, gi) == glrec::kEntryPoints[e].fn)
                ++identityBad;
        }
        ++gi;
    }
    c.expectEq((long)identityBad, 0L, "identitas 148 slot = rec_*");

    // Panggilan lewat slot kedua DSO + hash tertunda.
    // glClearColor slot orig, glViewport slot rev: keduanya
    // harus tercatat perekam yang sama. Lalu attrib CPU
    // (2 float x 3 vertex, stride 0) + enable + draw arrays
    // lewat rec_* langsung: baris draw wajib memuat va[...]
    // hash dan EndWindow tidak men-flag.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    using ClearColorFn = void (*)(float, float, float, float);
    using ViewportFn = void (*)(int32_t, int32_t, int32_t, int32_t);
    // Indeks GOT glClearColor/glViewport dari tabel (jangan
    // hardcode angka: tabel bisa berubah urutan).
    auto slotFor = [&](int dso, const char* name) -> void* {
        std::size_t g = 0;
        for (std::size_t e = 0; e < glrec::kEntryPointCount; ++e) {
            if (glrec::kEntryPoints[e].dynamic) continue;
            if (std::strcmp(glrec::kEntryPoints[e].name, name) == 0) {
                void** s = inst.Slot(dso, g);
                return s ? *s : nullptr;
            }
            ++g;
        }
        return nullptr;
    };
    auto clearColor =
        reinterpret_cast<ClearColorFn>(slotFor(0, "glClearColor"));
    auto viewport =
        reinterpret_cast<ViewportFn>(slotFor(1, "glViewport"));
    c.check(clearColor != nullptr && viewport != nullptr,
            "slot glClearColor orig + glViewport rev ada");
    if (clearColor) clearColor(0.25f, 0.5f, 0.75f, 1.0f);
    if (viewport) viewport(0, 0, 640, 480);
    static const float kVerts[6] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f};
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406 /*FLOAT*/,
                                     0, 0, kVerts);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawArrays(0x0004 /*TRIANGLES*/, 0, 3);
    glrec::rec_glDisableVertexAttribArray(0);
    glrec::EndWindow();
    glrec::State snap = glrec::Snapshot();
    c.expectEq((long)snap.flags, 0L, "flags perekam 0");
    c.expectEq((long)snap.log.size(), 6L, "log 6 panggilan");
    bool sawHash = false;
    for (const std::string& line : snap.log)
        if (line.rfind("glDrawArrays(", 0) == 0 &&
            line.find("|va[0:buf[24]#0x") != std::string::npos)
            sawHash = true;
    c.check(sawHash, "hash tertunda va[0:buf[24]#...] di draw");

    // Restore: nilai lama persis kembali di 148 slot.
    void* olds[2][74];
    for (int d = 0; d < 2; ++d)
        for (std::size_t i = 0; i < 74; ++i)
            olds[d][i] = inst.OldValue(d, i);
    inst.Restore();
    c.expectEq((long)inst.PatchedCount(), 0L, "sesudah Restore 0 patch");
    int restoreBad = 0;
    for (int d = 0; d < 2; ++d)
        for (std::size_t i = 0; i < 74; ++i) {
            void** s = inst.Slot(d, i);
            if (!s || *s != olds[d][i]) ++restoreBad;
        }
    c.expectEq((long)restoreBad, 0L, "148 slot pulih ke nilai lama");
    return c.failures == 0;
}

}  // namespace batch25gldiag

// Tanpa simbol = tanpa klaim (pola diag lib2/wave15).
DT_TEST(batch25, gl_installer_diag) {
    using namespace batch25gldiag;
    void* anchorOrig = c.origFn(kAnchor);
    void* anchorRev = c.revFn(kAnchor);
    c.check(anchorOrig != nullptr, "anchor orig untuk dladdr ada");
    c.check(anchorRev != nullptr, "anchor rev untuk dladdr ada");
    if (!anchorOrig || !anchorRev) return;
    if (!RunCycle(c, anchorOrig, anchorRev, "siklus1")) return;
    // Install ulang sesudah Restore (objek installer baru,
    // pola case berikutnya di fork child yang sama tidak ada —
    // ini membuktikan Restore benar-benar bersih, bukan sisa
    // rec_* yang ditolak preflight install ganda).
    RunCycle(c, anchorOrig, anchorRev, "siklus2");
}
