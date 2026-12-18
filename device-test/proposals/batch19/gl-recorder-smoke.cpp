// Smoke host perekam GL batch19 — BUKAN case perangkat, tanpa
// DT_TEST/klaim. Bukti host saja: header-only bisa di-include
// (2x, bareng framework.h), log ternormalisasi deterministik,
// flag lifecycle/proc/stray/multi-thread, skenario gagal.
// Jalan dari device-test/:
//   g++ -std=c++17 -Wall -Wextra -Werror -pthread
//     proposals/batch19/gl-recorder-smoke.cpp -o /tmp/glsmoke
//   /tmp/glsmoke
#include "../../native/framework.h"
#include "../../native/gl_recorder.h"
#include "../../native/gl_recorder.h"  // #pragma once
#include <cstdio>
#include <set>
#include <string>
#include <thread>

static int g_checks = 0, g_fails = 0;
static void expect(bool ok, const char* what) {
    ++g_checks;
    if (!ok) { ++g_fails; std::printf("FAIL %s\n", what); }
}

// Urutan mirip jalur shader+tekstur; drawCount pembeda sisi.
static glrec::State runSequence(int drawCount) {
    glrec::Reset(glrec::Scenario::kOk);
    glrec::RegisterSeed("texture", 0x777, "seedTex");
    glrec::BeginWindow();
    uint32_t tex = 0;
    glrec::rec_glGenTextures(1, &tex);
    glrec::rec_glBindTexture(0x0DE1, 0x777);  // seed
    glrec::rec_glBindTexture(0x0DE1, tex);
    unsigned char px[16] = {1, 2, 3, 4, 5, 6, 7, 8,
                            9, 10, 11, 12, 13, 14, 15, 16};
    glrec::rec_glTexImage2D(0x0DE1, 0, 0x1908, 2, 2, 0, 0x1908,
                            0x1401, px);
    uint32_t sh = glrec::rec_glCreateShader(0x8B31);
    const char* src = "void main(){}";
    glrec::rec_glShaderSource(sh, 1, &src, nullptr);
    glrec::rec_glCompileShader(sh);
    int32_t ok = -1;
    glrec::rec_glGetShaderiv(sh, 0x8B81, &ok);  // COMPILE_STATUS
    expect(ok == 1, "compile ok skenario kOk");
    uint32_t prog = glrec::rec_glCreateProgram();
    glrec::rec_glAttachShader(prog, sh);
    glrec::rec_glLinkProgram(prog);
    glrec::rec_glUseProgram(prog);
    int32_t loc = glrec::rec_glGetUniformLocation(prog, "uTex");
    glrec::rec_glUniform1i(loc, 0);
    glrec::rec_glDrawArrays(0x0004, 0, drawCount);
    glrec::rec_glDeleteTextures(1, &tex);
    glrec::rec_glDeleteShader(sh);
    glrec::rec_glDeleteProgram(prog);
    glrec::EndWindow();
    return glrec::Snapshot();
}

int main() {
    // Tabel: 74 GOT + 3 dinamis, nama unik.
    expect(glrec::kEntryPointCount == 77, "77 entry point");
    expect(glrec::kGotEntryPointCount == 74, "74 GOT");
    expect(glrec::kDynamicEntryPointCount == 3, "3 dinamis");
    std::set<std::string> names;
    int dyn = 0;
    for (auto& e : glrec::kEntryPoints) {
        names.insert(e.name);
        if (e.dynamic) ++dyn;
        expect(e.fn != nullptr, "fn non-null");
    }
    expect(names.size() == 77 && dyn == 3, "nama unik + 3 dynamic");

    // Deterministik: urutan sama -> Compare lulus, flags 0.
    glrec::State a = runSequence(3), b = runSequence(3);
    std::string why;
    expect(a.flags == 0 && b.flags == 0, "flags 0 urutan bersih");
    expect(glrec::Compare(a, b, &why), "Compare urutan sama");
    bool seedNamed = false;
    for (auto& line : a.log)
        if (line.find("texture@seedTex") != std::string::npos)
            seedNamed = true;
    expect(seedNamed, "seed tampil texture@seedTex");

    // Beda satu argumen -> Compare gagal dengan indeks.
    glrec::State c = runSequence(6);
    expect(!glrec::Compare(a, c, &why) &&
           why.find("beda di #") == 0, "Compare beda terdeteksi");

    // Handle asing tak terdaftar -> UNREG, bukan disamakan.
    glrec::Reset(); glrec::BeginWindow();
    glrec::rec_glBindTexture(0x0DE1, 0x9999);
    glrec::EndWindow();
    expect(glrec::Snapshot().flags & glrec::kFlagUnregHandle,
           "flag UNREG");

    // Pakai sesudah delete + delete ganda.
    glrec::Reset(); glrec::BeginWindow();
    uint32_t t = 0;
    glrec::rec_glGenTextures(1, &t);
    glrec::rec_glDeleteTextures(1, &t);
    glrec::rec_glBindTexture(0x0DE1, t);
    glrec::rec_glDeleteTextures(1, &t);
    glrec::EndWindow();
    uint32_t f = glrec::Snapshot().flags;
    expect(f & glrec::kFlagDeletedUse, "flag deleted-use");
    expect(f & glrec::kFlagDoubleDelete, "flag double-delete");

    // eglGetProcAddress: dinamis dikenal jalan, asing nullptr+flag.
    glrec::Reset(); glrec::BeginWindow();
    void* p = glrec::rec_eglGetProcAddress("glAlphaFuncQCOM");
    expect(p != nullptr, "proc dinamis dikenal");
    if (p) ((void (*)(uint32_t, float))p)(0x0204, 0.5f);
    expect(glrec::rec_eglGetProcAddress("glBogusXYZ") == nullptr,
           "proc asing nullptr");
    glrec::EndWindow();
    expect(glrec::Snapshot().flags & glrec::kFlagUnknownProc,
           "flag unknown-proc");

    // Skenario proc-null: dikenal pun nullptr, tanpa flag.
    glrec::Reset(glrec::Scenario::kProcNull); glrec::BeginWindow();
    expect(glrec::rec_eglGetProcAddress("glAlphaFuncQCOM") == nullptr,
           "procNull -> nullptr");
    glrec::EndWindow();
    expect(glrec::Snapshot().flags == 0, "procNull flags 0");

    // Skenario compile-fail: status 0 + info log skrip.
    glrec::Reset(glrec::Scenario::kCompileFail); glrec::BeginWindow();
    uint32_t sh = glrec::rec_glCreateShader(0x8B31);
    int32_t st = -1, len = 0;
    glrec::rec_glGetShaderiv(sh, 0x8B81, &st);
    char logbuf[64] = {};
    glrec::rec_glGetShaderInfoLog(sh, sizeof logbuf, &len, logbuf);
    glrec::EndWindow();
    expect(st == 0 && len > 0 && logbuf[0] != 0, "compileFail skrip");

    // Skenario error-once: antrean 0x0502 lalu NO_ERROR.
    glrec::Reset(glrec::Scenario::kErrorOnce); glrec::BeginWindow();
    expect(glrec::rec_glGetError() == 0x0502, "errorOnce pertama");
    expect(glrec::rec_glGetError() == 0, "errorOnce habis");
    glrec::EndWindow();

    // Di luar jendela -> stray.
    glrec::Reset();
    glrec::rec_glClear(0x4000);
    expect(glrec::Snapshot().flags & glrec::kFlagStray, "flag stray");

    // Thread kedua -> multi-thread (mutex tetap menjaga log utuh).
    glrec::Reset(); glrec::BeginWindow();
    glrec::rec_glClear(0x4000);
    std::thread th([] { glrec::rec_glClear(0x0100); });
    th.join();
    glrec::EndWindow();
    glrec::State mt = glrec::Snapshot();
    expect(mt.flags & glrec::kFlagMultiThread, "flag multi-thread");
    expect(mt.log.size() == 2, "log 2 baris utuh antar-thread");

    // BufferData nullptr != buffer kosong.
    glrec::Reset(); glrec::BeginWindow();
    glrec::rec_glBufferData(0x8892, 16, nullptr, 0x88E4);
    unsigned char empty[1] = {0};
    glrec::rec_glBufferData(0x8892, 0, empty, 0x88E4);
    glrec::EndWindow();
    glrec::State bd = glrec::Snapshot();
    expect(bd.log.size() == 2 && bd.log[0] != bd.log[1] &&
           bd.log[0].find("null/16") != std::string::npos,
           "nullptr buffer token beda");

    // ReadPixels mengisi pola deterministik.
    glrec::Reset(); glrec::BeginWindow();
    unsigned char rp[16] = {};
    glrec::rec_glReadPixels(0, 0, 2, 2, 0x1908, 0x1401, rp);
    glrec::EndWindow();
    expect(rp[0] == 7 && rp[1] == 38, "ReadPixels pola byte");

    std::printf("gl-recorder-smoke: %d/%d lulus\n",
                g_checks - g_fails, g_checks);
    return g_fails ? 1 : 0;
}
