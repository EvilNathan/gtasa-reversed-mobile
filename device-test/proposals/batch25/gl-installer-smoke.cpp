// Smoke host batch25 S6a: hash tertunda vertex-attrib +
// installer GOT atas DSO sintetis. BUKAN case, di luar
// native/tests/, tidak di-glob build_apk.sh, 0 klaim.
// Bukti host saja; perangkat tetap gerbang gl_installer_diag.
//
// Bangun+jalan (dari device-test/, DSO sintetis di /tmp):
//   python3 - <<'PY'  (lihat gl-installer.md untuk generator)
//   g++ -std=c++17 -Wall -Wextra -Werror -O2
//     proposals/batch25/gl-installer-smoke.cpp -ldl -pthread
//     -o /tmp/glsmoke && /tmp/glsmoke /tmp/gldso
#define _GNU_SOURCE 1
#include "../../native/gl_installer.h"

#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <string>
#include <vector>

static int g_checks = 0, g_fails = 0;
static void expect(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        ++g_fails;
        std::printf("FAIL %s\n", what);
    }
}
static bool hasLine(const glrec::State& s, const char* sub) {
    for (auto& l : s.log)
        if (l.find(sub) != std::string::npos) return true;
    return false;
}

// Satu sisi: attrib0 packed 2f, attrib1 strided 3ubyte/stride8.
static glrec::State sideArrays(const float* v, const unsigned char* c,
                               int32_t first, int32_t count) {
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::rec_glVertexAttribPointer(1, 3, 0x1401, 1, 8, c);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glEnableVertexAttribArray(1);
    glrec::rec_glDrawArrays(0x0004, first, count);
    glrec::rec_glDisableVertexAttribArray(0);
    glrec::rec_glDisableVertexAttribArray(1);
    glrec::EndWindow();
    return glrec::Snapshot();
}

static void recorderTests() {
    std::string why;
    float v[8] = {0, 0, 1, 0, 0, 1, 1, 1};
    unsigned char c[32] = {};
    for (int i = 0; i < 32; ++i) c[i] = (unsigned char)(i * 7 + 1);

    // 1. Identik dua sisi: Compare lulus, token hash ada.
    auto a = sideArrays(v, c, 0, 3);
    auto b = sideArrays(v, c, 0, 3);
    expect(a.flags == 0 && b.flags == 0, "arrays flags 0");
    expect(glrec::Compare(a, b, &why), "arrays identik Compare");
    expect(hasLine(a, "|va[0:buf[24]#0x"), "token va attrib0");
    expect(hasLine(a, ",1:buf[9]#0x"), "token va attrib1 strided");
    expect(hasLine(a, "cpu-deferred"), "token cpu-deferred");

    // 2. Satu byte vertex beda -> Compare gagal.
    float v2[8];
    std::memcpy(v2, v, sizeof v);
    v2[3] = 2.f;
    auto d = sideArrays(v2, c, 0, 3);
    expect(!glrec::Compare(a, d, &why), "vertex beda terdeteksi");

    // 3. Beda hanya di vertex tak terujuk (first=1): rentang
    //    hash persis, Compare tetap lulus.
    float v3[8];
    std::memcpy(v3, v, sizeof v);
    v3[0] = 99.f;
    auto e1 = sideArrays(v, c, 1, 2);
    auto e2 = sideArrays(v3, c, 1, 2);
    expect(glrec::Compare(e1, e2, &why), "vertex tak terujuk diabaikan");

    // 4. Mutasi SESUDAH VertexAttribPointer, sebelum draw:
    //    hash tertunda menangkap isi saat draw.
    float vm[8];
    std::memcpy(vm, v, sizeof v);
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, vm);
    glrec::rec_glEnableVertexAttribArray(0);
    vm[0] = 42.f;  // fungsi pengisi vertex bekerja di sini
    glrec::rec_glDrawArrays(0x0004, 0, 3);
    glrec::rec_glDisableVertexAttribArray(0);
    glrec::EndWindow();
    auto mut = glrec::Snapshot();
    float vexp[8];
    std::memcpy(vexp, v, sizeof v);
    vexp[0] = 42.f;
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, vexp);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawArrays(0x0004, 0, 3);
    glrec::rec_glDisableVertexAttribArray(0);
    glrec::EndWindow();
    auto mutExp = glrec::Snapshot();
    expect(glrec::Compare(mut, mutExp, &why),
           "mutasi pra-draw tertangkap hash tertunda");

    // 5. DrawElements indeks CPU ushort: urutan+multiplisitas.
    auto sideElem = [&](const float* vv, const unsigned short* idx,
                        int32_t n) {
        glrec::Reset(glrec::Scenario::kOk);
        glrec::BeginWindow();
        glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, vv);
        glrec::rec_glEnableVertexAttribArray(0);
        glrec::rec_glDrawElements(0x0004, n, 0x1403, idx);
        glrec::rec_glDisableVertexAttribArray(0);
        glrec::EndWindow();
        return glrec::Snapshot();
    };
    unsigned short idx[4] = {2, 0, 2, 1};
    auto g1 = sideElem(v, idx, 4);
    auto g2 = sideElem(v, idx, 4);
    expect(g1.flags == 0 && glrec::Compare(g1, g2, &why),
           "elements CPU identik");
    expect(hasLine(g1, "|va[0:buf[32]#0x"),
           "elements hash 4 indeks x 8B");
    unsigned short idxRev[4] = {1, 2, 0, 2};
    auto g3 = sideElem(v, idxRev, 4);
    expect(!glrec::Compare(g1, g3, &why),
           "urutan indeks beda terdeteksi");

    // 6. DrawElements indices offset + attrib CPU: flag.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawElements(0x0004, 3, 0x1403,
                              (const void*)(uintptr_t)0x40);
    glrec::rec_glDisableVertexAttribArray(0);
    glrec::EndWindow();
    auto off = glrec::Snapshot();
    expect((off.flags & glrec::kFlagNoHash) != 0,
           "elements offset + attrib CPU = kFlagNoHash");
    expect(hasLine(off, "cpu-unhashed"), "token cpu-unhashed");

    // 7. Enabled CPU tanpa draw: EndWindow flag; snapshot
    //    tanpa EndWindow pun Compare menolak.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::rec_glEnableVertexAttribArray(0);
    auto noEnd = glrec::Snapshot();
    expect(!glrec::Compare(noEnd, noEnd, &why),
           "Compare menolak attrib belum ter-hash");
    glrec::EndWindow();
    auto noDraw = glrec::Snapshot();
    expect((noDraw.flags & glrec::kFlagNoHash) != 0,
           "tanpa draw = kFlagNoHash di EndWindow");

    // 8. Disabled CPU tanpa draw: bersih.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::EndWindow();
    expect(glrec::Snapshot().flags == 0, "disabled tanpa draw bersih");

    // 9. Draw count 0 tidak menandai ter-hash.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawArrays(0x0004, 0, 0);
    glrec::EndWindow();
    expect((glrec::Snapshot().flags & glrec::kFlagNoHash) != 0,
           "draw 0 tetap belum ter-hash");

    // 10. Attrib GPU (buffer seed): token gpu, flags 0;
    //     offset beda = log beda.
    auto sideGpu = [&](uintptr_t offset) {
        glrec::Reset(glrec::Scenario::kOk);
        glrec::RegisterSeed("buffer", 0x777, "seedBuf");
        glrec::SeedBoundBuffers(0x777, 0);
        glrec::BeginWindow();
        glrec::rec_glVertexAttribPointer(
            0, 2, 0x1406, 0, 0, (const void*)offset);
        glrec::rec_glEnableVertexAttribArray(0);
        glrec::rec_glDrawArrays(0x0004, 0, 3);
        glrec::rec_glDisableVertexAttribArray(0);
        glrec::EndWindow();
        return glrec::Snapshot();
    };
    auto gpu1 = sideGpu(0x20), gpu2 = sideGpu(0x20), gpu3 = sideGpu(0x28);
    expect(gpu1.flags == 0 && glrec::Compare(gpu1, gpu2, &why),
           "attrib GPU identik");
    expect(hasLine(gpu1, "va[0:gpu(buffer@seedBuf,off:32)]"),
           "token gpu seed ternormalisasi");
    expect(!glrec::Compare(gpu1, gpu3, &why), "offset GPU beda");

    // 11. Seed CPU attrib + draw.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::SeedVertexAttribCpu(0, 2, 0x1406, false, 0, v, true);
    glrec::BeginWindow();
    glrec::rec_glDrawArrays(0x0004, 0, 3);
    glrec::EndWindow();
    auto seeded = glrec::Snapshot();
    expect(seeded.flags == 0 && hasLine(seeded, "va[0:buf[24]#0x"),
           "seed CPU attrib ter-hash saat draw");

    // 12. Format invalid + enable-unset + oversize span.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 5, 0x1406, 0, 0, v);
    glrec::EndWindow();
    expect((glrec::Snapshot().flags & glrec::kFlagNoHash) != 0,
           "size 5 = kFlagNoHash");
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glEnableVertexAttribArray(3);
    glrec::rec_glDrawArrays(0x0004, 0, 3);
    glrec::EndWindow();
    auto unset = glrec::Snapshot();
    expect((unset.flags & glrec::kFlagNoHash) != 0 &&
               hasLine(unset, "3:unset"),
           "enable unset saat draw = flag");
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 100000000, v);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawArrays(0x0004, 0, 2);
    glrec::EndWindow();
    auto over = glrec::Snapshot();
    expect((over.flags & glrec::kFlagOversize) != 0 &&
               hasLine(over, "0:oversize"),
           "span raksasa = kFlagOversize tanpa deref liar");

    // 13. Jendela kedua: hash jendela pertama tidak menutup
    //     mutasi tanpa draw di jendela kedua.
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    glrec::rec_glVertexAttribPointer(0, 2, 0x1406, 0, 0, v);
    glrec::rec_glEnableVertexAttribArray(0);
    glrec::rec_glDrawArrays(0x0004, 0, 3);
    glrec::EndWindow();
    expect(glrec::Snapshot().flags == 0, "jendela1 bersih");
    glrec::BeginWindow();
    glrec::EndWindow();
    expect((glrec::Snapshot().flags & glrec::kFlagNoHash) != 0,
           "jendela2 tanpa draw = flag");
}

static void* anchorOf(const std::string& path) {
    // RTLD_LAZY: simbol gl* DSO sintetis sengaja undefined
    // (tidak ada libGL di host smoke); slot PLT tetap ada.
    void* h = dlopen(path.c_str(), RTLD_LAZY | RTLD_LOCAL);
    if (!h) {
        std::printf("dlopen %s gagal: %s\n", path.c_str(), dlerror());
        return nullptr;
    }
    return dlsym(h, "anchor_fn");
}

static void installerTests(const std::string& dir) {
    void* good1 = anchorOf(dir + "/good1.so");
    void* good2 = anchorOf(dir + "/good2.so");
    void* missing = anchorOf(dir + "/missing.so");
    void* extra = anchorOf(dir + "/extra.so");
    void* dynamic = anchorOf(dir + "/dynamic.so");
    expect(good1 && good2 && missing && extra && dynamic,
           "DSO sintetis ter-dlopen");
    if (!good1 || !good2) return;
    std::string why;
    glrec::GotInstaller inst;

    // Sukses 148 + identitas + panggilan lewat slot + restore.
    expect(inst.InstallBoth(good1, good2, &why), "install 148 sukses");
    expect(inst.PatchedCount() == 148, "patched 148");
    expect(inst.present[0] == 74 && inst.present[1] == 74,
           "present 74+74");
    int bad = 0;
    std::size_t gi = 0;
    void* olds[2][74];
    for (std::size_t e = 0; e < glrec::kEntryPointCount; ++e) {
        if (glrec::kEntryPoints[e].dynamic) continue;
        for (int d = 0; d < 2; ++d) {
            if (!inst.Slot(d, gi) ||
                *inst.Slot(d, gi) != glrec::kEntryPoints[e].fn)
                ++bad;
            olds[d][gi] = inst.OldValue(d, gi);
        }
        ++gi;
    }
    expect(bad == 0, "identitas slot sintetis = rec_*");
    glrec::Reset(glrec::Scenario::kOk);
    glrec::BeginWindow();
    using ClearFn = void (*)(uint32_t);
    // glClear = indeks GOT ke-? cari dari tabel.
    gi = 0;
    ClearFn clearViaSlot = nullptr;
    for (std::size_t e = 0; e < glrec::kEntryPointCount; ++e) {
        if (glrec::kEntryPoints[e].dynamic) continue;
        if (std::strcmp(glrec::kEntryPoints[e].name, "glClear") == 0)
            clearViaSlot =
                reinterpret_cast<ClearFn>(*inst.Slot(0, gi));
        ++gi;
    }
    expect(clearViaSlot != nullptr, "slot glClear ada");
    if (clearViaSlot) clearViaSlot(0x4000);
    glrec::EndWindow();
    auto snap = glrec::Snapshot();
    expect(snap.flags == 0 && hasLine(snap, "glClear(0x4000)"),
           "panggilan lewat slot tercatat");

    // Install ganda ditolak, patch lama utuh.
    expect(!inst.InstallBoth(good1, good2, &why),
           "install ganda ditolak");
    expect(inst.PatchedCount() == 148, "patch utuh sesudah tolak ganda");

    inst.Restore();
    expect(inst.PatchedCount() == 0, "restore 0 patch");
    bad = 0;
    for (int d = 0; d < 2; ++d)
        for (std::size_t i = 0; i < 74; ++i)
            if (*inst.Slot(d, i) != olds[d][i]) ++bad;
    expect(bad == 0, "slot pulih ke nilai lama");

    // Fail-closed: satu slot absen di DSO kedua = gagal total,
    // DSO pertama tidak terpatch (install ulang sukses).
    if (missing) {
        expect(!inst.InstallBoth(good1, missing, &why),
               "slot absen = install gagal");
        expect(why.find("glClear") != std::string::npos,
               "why menyebut slot absen glClear");
        expect(inst.PatchedCount() == 0, "gagal = 0 patch tersisa");
        expect(inst.InstallBoth(good1, good2, &why),
               "install ulang sesudah gagal sukses");
        inst.Restore();
    }
    // Import GL ekstra di luar tabel = gagal.
    if (extra) {
        expect(!inst.InstallBoth(extra, good2, &why),
               "import GL ekstra = install gagal");
        expect(why.find("glZzExtra") != std::string::npos,
               "why menyebut glZzExtra");
        expect(inst.PatchedCount() == 0, "ekstra: 0 patch");
    }
    // Entry dinamis punya slot GOT = tabel stale, gagal.
    if (dynamic) {
        expect(!inst.InstallBoth(good1, dynamic, &why),
               "dinamis berslot = install gagal");
        expect(why.find("glAlphaFuncQCOM") != std::string::npos,
               "why menyebut glAlphaFuncQCOM");
        expect(inst.PatchedCount() == 0, "dinamis: 0 patch");
    }
    // Anchor null = gagal bersih.
    expect(!inst.InstallBoth(nullptr, good2, &why), "anchor null gagal");
    expect(inst.PatchedCount() == 0, "anchor null: 0 patch");
}

int main(int argc, char** argv) {
    recorderTests();
    if (argc > 1) installerTests(argv[1]);
    else std::printf("(installer dilewati: tanpa dir DSO sintetis)\n");
    std::printf("smoke batch25: %d/%d lulus\n", g_checks - g_fails,
                g_checks);
    return g_fails ? 1 : 0;
}
