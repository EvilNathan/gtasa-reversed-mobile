// Differential A/B wave 39: upgrade parsial gelombang 9 --
// statik jpeg JDATASRC.C + JERROR.C (9 simbol). HEAD 374454d,
// verified 12.636/18.265.
//
// Asal parsial: proposals/library1/jpeg-decompress.md tier B
// ("Stdio statics init_source/fill_input_buffer/skip_input_data/
// term_source: via slot sesudah jpeg_stdio_src + tmpfile" dan
// "Error statics: error_exit (sub-fork), emit_message,
// output_message (capture stderr), format_message (tanpa
// msg_code=1), reset_error_mgr"). Wave20 sudah menyentuh
// kesembilannya lewat slot vtable di jpegd_error_mgr /
// jpegd_internal_controllers tapi sengaja tidak mengklaim:
// waktu itu statik _ZL belum bisa di-resolve langsung kedua
// sisi. Infra alias _ZL wave22/24 + loader OrigSym (alamat
// ledger untuk _ZL, fail-closed untuk nama duplikat; kesembilan
// nama ini unik di ledger) membuat panggilan langsung jujur
// sekarang. Gelombang ini membayar klaimnya dengan oracle
// yang lebih kuat dari sentuhan wave20: tiap simbol case
// sendiri, dipanggil literal (bukan hanya lewat slot), slot
// vtable jpeg_std_error/jpeg_stdio_src dicek identitasnya ==
// fungsi yang diklaim per sisi (setup, bukan klaim; kedua
// fungsi setup itu sudah diklaim gelombang lama), dan hasil
// dibandingkan terhadap model, bukan hanya orig-vs-rev --
// kedua sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Alasan termurah sesudah wave38: fixture fabrikasi jpeg
// (offset TERAMATI source/library/jpeg/L09Jpeg.h: error_mgr
// 0xa8, source_mgr pub 0x38, my_src_mgr 0x50, infile +0x38,
// buffer +0x40, start_of_file +0x48) + tmpfile + perekam slot
// err (error_exit longjmp, emit_message, output_message,
// format_message) + capture stderr + sub-fork, semuanya pola
// wave20/31/37 yang sudah ada; tanpa infra baru, payoff 9.
// Pembanding yang ditolak: CCheat kendaraan 8-byte x16
// (TankCheat dkk = mov model + tail-branch internal ke
// VehicleCheat; tidak ada slot GOT/PLT untuk dipatch perekam,
// efeknya hanya lewat dunia hidup VehicleCheat -- klaim dari
// panggilan saja vakum), NVEvent EGL/GetThiz/AND_GetObj
// (alasan wave37: nama storage slot rev belum terverifikasi,
// seeding menebak), RwIm2D/CFont (alasan wave32/33: panggilan
// render/font bersama tidak teramati), dan sisa jpeg
// controller (JDCOEFCT/JDINPUT/JDMARKER/JDMASTER/JDPOSTCT/
// JDSAMPLE + kompresor: butuh checkpoint pipeline hidup,
// lebih mahal per simbol dari cluster ini).
//
// Klaim file ini: 9 simbol, 9 case. Semua `reversed`, belum
// diklaim DT_TEST mana pun (dicek ledger + seluruh
// native/tests/*.cpp saat file ini ditulis), dipanggil
// literal di body case-nya pada cabang pembentuk badannya:
//   w39_jpeg_init_source    init_source        0x56BCF4
//   w39_jpeg_fill_input     fill_input_buffer  0x56BD04
//   w39_jpeg_skip_input     skip_input_data    0x56BDAC
//   w39_jpeg_term_source    term_source        0x56BEA8
//   w39_jpeg_format_message format_message     0x571B84
//   w39_jpeg_emit_message   emit_message       0x571AB4
//   w39_jpeg_output_message output_message     0x571B18
//   w39_jpeg_reset_error    reset_error_mgr    0x571C54
//   w39_jpeg_error_exit     error_exit         0x571A88
//
// Cakupan cabang:
// - init_source: start_of_file awal 0/1/2/255 -> selalu 1,
//   sisa byte cinfo+src+err utuh (snapshot penuh). Identitas
//   4 slot stdio jpeg_stdio_src (alloc_small perekam adapter)
//   == fungsi klaim cluster ini, per sisi.
// - fill_input_buffer: total file 1/100/4095/4096/4097/9000
//   di-fill berulang sampai fake-EOI + satu fill lagi; tiap
//   fill dicek return/bytes_in_buffer/next==buffer/
//   start_of_file/ftell/isi buffer 4096 penuh terhadap model
//   chunk 4096. File kosong start_of_file=1 -> error 42 lewat
//   perekam error_exit (longjmp; state src/buffer utuh, kode
//   + parm tercatat). File kosong start_of_file=0 -> fake EOI
//   FF D9, bytes=2, emit warn (level -1, kode 120) tercatat;
//   trace_level -2 menekan emit itu (gerbang TRACEMS).
// - skip_input_data: skip 0/negatif (utuh termasuk posisi
//   file), di dalam buffer, tepat bytes_in_buffer, bytes+1
//   (refill), lintas beberapa chunk, dari bytes=0, dan
//   melewati EOF (fake-EOI berulang + jumlah emit model);
//   skip di file kosong start_of_file=1 -> error 42. Oracle:
//   next offset/bytes/ftell/emit + isi sisa buffer terhadap
//   model posisi stream, bukan hanya samanya kedua sisi.
// - term_source: snapshot cinfo+src+err utuh sesudah panggilan
//   berulang, plus argumen nullptr kedua sisi (badan 4-byte
//   ret tidak men-deref; itu seluruh perilaku teramatinya).
// - format_message: tabel kustom (entri %d/%s/%%/trailing-%/
//   nullptr), kode di dalam/di luar rentang, addon table
//   %d/%s, addon null, prioritas tabel jpeg atas addon,
//   msg_parm.i[0] ditimpa kode pada pesan tak dikenal,
//   sentinel sesudah NUL utuh. msg_code=1 atas tabel std
//   TIDAK disapu: tabel std terpotong {"No errors"} dengan
//   last_jpeg_message=1, table[1] sampah/absen (fakta 6
//   proposal) -- UB, bukan bukti. Identitas 5 slot
//   jpeg_std_error == fungsi klaim cluster ini, per sisi.
// - emit_message: perekam output_message; sapu trace_level
//   -1/0/1/3/10 x level -2/-1/-1/0/1/2/3/11 x num_warnings
//   awal 0/1/5; jumlah panggilan output per level + akhir
//   num_warnings terhadap model (warn: cetak bila
//   num_warnings==0 atau trace>=3, lalu hitung; trace: cetak
//   bila trace>=level), identitas cinfo perekam dicek.
// - output_message: perekam format_message menulis teks
//   dikenal (termasuk % mentah, kosong, 199 char); stderr
//   tertangkap harus persis teks + "\n", format terpanggil
//   tepat sekali dengan cinfo yang sama. Plus end-to-end
//   slot std asli msg_code=0 -> "No errors\n" (setup).
// - reset_error_mgr: hanya num_warnings + msg_code yang
//   di-nol-kan, sisa err utuh, panggilan kedua idempoten.
// - error_exit: sub-fork per sisi. Varian perekam:
//   output_message menulis penanda ke stderr, mem fabrikasi
//   dengan self_destruct perekam menulis penanda kedua --
//   urutan penanda + exit code 1 membuktikan
//   output -> jpeg_destroy -> exit(1). Varian mem=nullptr
//   (tanpa penanda destroy) dan varian slot std asli
//   msg_code=0 -> "No errors\n" + exit 1. Perilaku di
//   seberang output/destroy bukan badan error_exit dan
//   tidak diklaim di sini.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit).
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace wave39 {

using u8 = uint8_t;
using i32 = int32_t;

// Offset TERAMATI L09Jpeg.h (lihat header file).
constexpr int E_ERREXIT = 0x00, E_EMIT = 0x08, E_OUTPUT = 0x10,
              E_FORMAT = 0x18, E_RESET = 0x20, E_MSGCODE = 0x28,
              E_MSGPARM = 0x2c, E_TRACE = 0x7c, E_NUMWARN = 0x80,
              E_MSGTABLE = 0x88, E_LASTMSG = 0x90,
              E_ADDONTABLE = 0x98, E_FIRSTADDON = 0xa0,
              E_LASTADDON = 0xa4, E_SIZE = 0xa8;
constexpr int D_ERR = 0x00, D_MEM = 0x08, D_SRC = 0x28,
              D_SIZE = 0x258;
constexpr int S_NEXT = 0x00, S_BYTES = 0x08, S_INIT = 0x10,
              S_FILL = 0x18, S_SKIP = 0x20, S_RESYNC = 0x28,
              S_TERM = 0x30, S_INFILE = 0x38, S_BUFFER = 0x40,
              S_START = 0x48, S_SIZE = 0x50;
constexpr int M_SELFDESTRUCT = 0x50, M_SIZE = 0x68;
constexpr size_t kBufSize = 4096; // INPUT_BUF_SIZE JDATASRC

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> T rd(const void* base, int off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(base) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* base, int off, T v) {
    std::memcpy(static_cast<char*>(base) + off, &v, sizeof v);
}

u8 pat(long i) {
    return static_cast<u8>((i * 37 + (i >> 3) * 11 + 7) & 0xff);
}

// Fixture fabrikasi satu sisi. Buffer src terpisah agar isi
// 4096 penuh bisa dibandingkan tanpa pointer mentah.
struct Side {
    alignas(16) u8 cinfo[D_SIZE];
    alignas(16) u8 err[E_SIZE];
    alignas(16) u8 src[S_SIZE];
    alignas(16) u8 mem[M_SIZE];
    alignas(16) u8 buffer[kBufSize];
    Side() {
        std::memset(cinfo, 0, sizeof cinfo);
        std::memset(err, 0, sizeof err);
        std::memset(src, 0, sizeof src);
        std::memset(mem, 0, sizeof mem);
        std::memset(buffer, 0xA5, sizeof buffer);
        wr<void*>(cinfo, D_ERR, err);
        wr<void*>(cinfo, D_SRC, src);
        wr<void*>(src, S_BUFFER, buffer);
    }
};

// ------------------------------------------------ perekam slot err
struct Rec {
    int errorCalls = 0;
    int errorCode = -999;
    int errorParm0 = -999;
    int emitCalls = 0;
    int emitLevel = -999;
    int emitCode = -999;
    int emitParm0 = -999;
    int outputCalls = 0;
    int formatCalls = 0;
    bool idOk = true;
};
Rec g_rec;
void* g_expectCommon = nullptr;
const char* g_formatText = "";
std::jmp_buf g_jmp;
bool g_jmpArmed = false;

void recErrorExit(void* cinfo) {
    ++g_rec.errorCalls;
    if (cinfo != g_expectCommon) g_rec.idOk = false;
    void* err = rd<void*>(cinfo, D_ERR);
    g_rec.errorCode = rd<i32>(err, E_MSGCODE);
    g_rec.errorParm0 = rd<i32>(err, E_MSGPARM);
    if (g_jmpArmed) std::longjmp(g_jmp, 1);
    _exit(99); // error_exit perekam tanpa guard = bug adapter
}
void recEmit(void* cinfo, int level) {
    ++g_rec.emitCalls;
    if (cinfo != g_expectCommon) g_rec.idOk = false;
    void* err = rd<void*>(cinfo, D_ERR);
    g_rec.emitLevel = level;
    g_rec.emitCode = rd<i32>(err, E_MSGCODE);
    g_rec.emitParm0 = rd<i32>(err, E_MSGPARM);
}
void recOutput(void* cinfo) {
    ++g_rec.outputCalls;
    if (cinfo != g_expectCommon) g_rec.idOk = false;
}
void recOutputStderr(void* cinfo) {
    ++g_rec.outputCalls;
    const char* s = (cinfo == g_expectCommon) ? "OUT-MARK\n"
                                              : "OUT-BADID\n";
    ssize_t w = ::write(2, s, std::strlen(s));
    (void)w;
}
void recFormat(void* cinfo, char* buffer) {
    ++g_rec.formatCalls;
    if (cinfo != g_expectCommon) g_rec.idOk = false;
    std::strcpy(buffer, g_formatText);
}
void recSelfDestruct(void* cinfo) {
    const char* s = (cinfo == g_expectCommon) ? "DESTROY-MARK\n"
                                              : "DESTROY-BADID\n";
    ssize_t w = ::write(2, s, std::strlen(s));
    (void)w;
}

void seedRecorders(Side& s) {
    g_rec = Rec{};
    g_expectCommon = s.cinfo;
    wr<void*>(s.err, E_ERREXIT, reinterpret_cast<void*>(&recErrorExit));
    wr<void*>(s.err, E_EMIT, reinterpret_cast<void*>(&recEmit));
    wr<void*>(s.err, E_OUTPUT, reinterpret_cast<void*>(&recOutput));
    wr<void*>(s.err, E_FORMAT, reinterpret_cast<void*>(&recFormat));
}

using VoidFn = void (*)(void*);
using FillFn = u8 (*)(void*);
using SkipFn = void (*)(void*, long);
using EmitFn = void (*)(void*, int);
using FormatFn = void (*)(void*, char*);

bool guardedFill(FillFn fn, void* cinfo, u8& ret) {
    if (setjmp(g_jmp)) {
        g_jmpArmed = false;
        return false;
    }
    g_jmpArmed = true;
    ret = fn(cinfo);
    g_jmpArmed = false;
    return true;
}
bool guardedSkip(SkipFn fn, void* cinfo, long n) {
    if (setjmp(g_jmp)) {
        g_jmpArmed = false;
        return false;
    }
    g_jmpArmed = true;
    fn(cinfo, n);
    g_jmpArmed = false;
    return true;
}

std::FILE* makeTmp(long total) {
    std::FILE* f = std::tmpfile();
    if (!f) return nullptr;
    for (long i = 0; i < total; ++i) std::fputc(pat(i), f);
    std::rewind(f);
    return f;
}

std::string captureStderr(const std::function<void()>& fn, bool& ok) {
    ok = false;
    int pipefd[2];
    if (::pipe(pipefd) != 0) return {};
    int saved = ::dup(2);
    if (saved < 0) {
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return {};
    }
    std::fflush(stderr);
    ::dup2(pipefd[1], 2);
    fn();
    std::fflush(stderr);
    ::dup2(saved, 2);
    ::close(saved);
    ::close(pipefd[1]);
    std::string out;
    char buf[512];
    ssize_t n;
    while ((n = ::read(pipefd[0], buf, sizeof buf)) > 0)
        out.append(buf, static_cast<size_t>(n));
    ::close(pipefd[0]);
    ok = true;
    return out;
}

// Identitas slot stdio: jpeg_stdio_src (setup, sudah diklaim
// gelombang lama) harus memasang tepat 4 fungsi klaim cluster
// ini per sisi. alloc_small adapter memberi blok bump.
u8 g_allocPool[8192];
size_t g_allocUsed = 0;
void* recAllocSmall(void*, int, size_t n) {
    n = (n + 15) & ~static_cast<size_t>(15);
    if (g_allocUsed + n > sizeof g_allocPool) return nullptr;
    void* p = g_allocPool + g_allocUsed;
    g_allocUsed += n;
    return p;
}
bool checkStdioSlots(dt::Ctx& c, int side, VoidFn init, FillFn fill,
                     SkipFn skip, VoidFn term) {
    using StdioSrcFn = void (*)(void*, std::FILE*);
    StdioSrcFn fn = side ? c.rev<StdioSrcFn>(
                               "_Z14jpeg_stdio_srcP22jpeg_decompress_"
                               "structP7__sFILE")
                         : c.orig<StdioSrcFn>(
                               "_Z14jpeg_stdio_srcP22jpeg_decompress_"
                               "structP7__sFILE");
    if (!fn) {
        c.check(false, "jpeg_stdio_src resolve");
        return false;
    }
    Side s;
    g_allocUsed = 0;
    std::memset(g_allocPool, 0x5A, sizeof g_allocPool);
    wr<void*>(s.mem, 0, reinterpret_cast<void*>(&recAllocSmall));
    wr<void*>(s.cinfo, D_MEM, s.mem);
    wr<void*>(s.cinfo, D_SRC, nullptr);
    std::FILE* tmp = makeTmp(10);
    if (!tmp) {
        c.check(false, "tmpfile");
        return false;
    }
    fn(s.cinfo, tmp);
    void* src = rd<void*>(s.cinfo, D_SRC);
    bool ok = src != nullptr;
    c.check(ok, "stdio_src sets src");
    if (ok) {
        c.check(rd<void*>(src, S_INIT) ==
                    reinterpret_cast<void*>(init),
                "slot init_source identity");
        c.check(rd<void*>(src, S_FILL) ==
                    reinterpret_cast<void*>(fill),
                "slot fill_input_buffer identity");
        c.check(rd<void*>(src, S_SKIP) ==
                    reinterpret_cast<void*>(skip),
                "slot skip_input_data identity");
        c.check(rd<void*>(src, S_TERM) ==
                    reinterpret_cast<void*>(term),
                "slot term_source identity");
        c.check(rd<void*>(src, S_INFILE) == tmp,
                "stdio_src infile");
        c.check(rd<size_t>(src, S_BYTES) == 0 &&
                    rd<void*>(src, S_NEXT) == nullptr,
                "stdio_src empty buffer state");
    }
    std::fclose(tmp);
    return ok;
}

// Identitas slot error: jpeg_std_error (setup) harus memasang
// tepat 5 fungsi klaim cluster ini per sisi.
bool checkStdErrorSlots(dt::Ctx& c, int side, VoidFn errorExit,
                        EmitFn emit, VoidFn output, FormatFn format,
                        VoidFn reset) {
    using StdErrFn = void* (*)(void*);
    StdErrFn fn = side ? c.rev<StdErrFn>(
                             "_Z14jpeg_std_errorP14jpeg_error_mgr")
                       : c.orig<StdErrFn>(
                             "_Z14jpeg_std_errorP14jpeg_error_mgr");
    if (!fn) {
        c.check(false, "jpeg_std_error resolve");
        return false;
    }
    alignas(16) u8 err[E_SIZE];
    std::memset(err, 0x5A, sizeof err);
    void* ret = fn(err);
    c.check(ret == err, "std_error returns err");
    c.check(rd<void*>(err, E_ERREXIT) ==
                reinterpret_cast<void*>(errorExit),
            "slot error_exit identity");
    c.check(rd<void*>(err, E_EMIT) ==
                reinterpret_cast<void*>(emit),
            "slot emit_message identity");
    c.check(rd<void*>(err, E_OUTPUT) ==
                reinterpret_cast<void*>(output),
            "slot output_message identity");
    c.check(rd<void*>(err, E_FORMAT) ==
                reinterpret_cast<void*>(format),
            "slot format_message identity");
    c.check(rd<void*>(err, E_RESET) ==
                reinterpret_cast<void*>(reset),
            "slot reset_error_mgr identity");
    c.check(rd<i32>(err, E_LASTMSG) == 1,
            "last_jpeg_message quirk =1");
    return true;
}

struct Out {
    std::vector<long> seq;
    std::vector<u8> bytes;
    std::string text;
};
void expectOut(dt::Ctx& c, const Out& a, const Out& b,
               const char* what) {
    c.check(a.seq == b.seq, what);
    c.check(a.bytes == b.bytes, what);
    c.check(a.text == b.text, what);
}

} // namespace wave39

DT_TEST(wave39, w39_jpeg_init_source,
        "_ZL11init_sourceP22jpeg_decompress_struct") {
    using namespace wave39;
    VoidFn oFn, rFn;
    if (!c.pair("_ZL11init_sourceP22jpeg_decompress_struct", oFn, rFn))
        return;
    // Identitas slot stdio cluster ini (4 fungsi) per sisi.
    FillFn oFill, rFill;
    SkipFn oSkip, rSkip;
    VoidFn oTerm, rTerm;
    if (!c.pair("_ZL17fill_input_bufferP22jpeg_decompress_struct",
                oFill, rFill) ||
        !c.pair("_ZL15skip_input_dataP22jpeg_decompress_structl",
                oSkip, rSkip) ||
        !c.pair("_ZL11term_sourceP22jpeg_decompress_struct", oTerm,
                rTerm))
        return;
    checkStdioSlots(c, 0, oFn, oFill, oSkip, oTerm);
    checkStdioSlots(c, 1, rFn, rFill, rSkip, rTerm);

    for (int start : {0, 1, 2, 255}) {
        std::vector<u8> snap[2];
        for (int side = 0; side < 2; ++side) {
            Side s;
            // Pola deterministik di seluruh fixture, pointer
            // fixture dipasang sesudahnya.
            for (size_t i = 0; i < sizeof s.cinfo; ++i)
                s.cinfo[i] = pat(static_cast<long>(i));
            for (size_t i = 0; i < sizeof s.src; ++i)
                s.src[i] = pat(1000 + static_cast<long>(i));
            for (size_t i = 0; i < sizeof s.err; ++i)
                s.err[i] = pat(2000 + static_cast<long>(i));
            wr<void*>(s.cinfo, D_ERR, s.err);
            wr<void*>(s.cinfo, D_SRC, s.src);
            wr<void*>(s.src, S_BUFFER, s.buffer);
            s.src[S_START] = static_cast<u8>(start);
            std::vector<u8> before;
            before.insert(before.end(), s.cinfo,
                          s.cinfo + sizeof s.cinfo);
            before.insert(before.end(), s.src, s.src + sizeof s.src);
            before.insert(before.end(), s.err, s.err + sizeof s.err);
            (side ? rFn : oFn)(s.cinfo);
            c.check(s.src[S_START] == 1,
                    "init_source start_of_file=1");
            snap[side].insert(snap[side].end(), s.cinfo,
                              s.cinfo + sizeof s.cinfo);
            snap[side].insert(snap[side].end(), s.src,
                              s.src + sizeof s.src);
            snap[side].insert(snap[side].end(), s.err,
                              s.err + sizeof s.err);
            // Model: hanya byte start_of_file yang berubah.
            std::vector<u8> want = before;
            want[sizeof s.cinfo + S_START] = 1;
            c.check(snap[side] == want,
                    "init_source only start byte changes");
            // Pointer fixture tidak dibandingkan antar sisi:
            // nol-kan lane pointer sebelum banding orig/rev.
            auto zeroPtr = [&](std::vector<u8>& v, size_t off) {
                std::memset(v.data() + off, 0, sizeof(void*));
            };
            zeroPtr(snap[side], D_ERR);
            zeroPtr(snap[side], D_SRC);
            zeroPtr(snap[side], sizeof s.cinfo + S_BUFFER);
        }
        c.check(snap[0] == snap[1], "init_source orig==rev");
    }
}

DT_TEST(wave39, w39_jpeg_fill_input,
        "_ZL17fill_input_bufferP22jpeg_decompress_struct") {
    using namespace wave39;
    FillFn oFn, rFn;
    if (!c.pair("_ZL17fill_input_bufferP22jpeg_decompress_struct",
                oFn, rFn))
        return;

    // Sapu ukuran file: fill berulang sampai fake-EOI + 1 lagi.
    for (long total : {1L, 100L, 4095L, 4096L, 4097L, 9000L}) {
        Out out[2];
        for (int side = 0; side < 2; ++side) {
            Side s;
            seedRecorders(s);
            std::FILE* tmp = makeTmp(total);
            if (!tmp) {
                c.check(false, "tmpfile");
                return;
            }
            wr<void*>(s.src, S_INFILE, tmp);
            wr<void*>(s.src, S_NEXT, nullptr);
            wr<size_t>(s.src, S_BYTES, 777);
            s.src[S_START] = 1;
            // Model buffer 4096 penuh.
            u8 wantBuf[kBufSize];
            std::memset(wantBuf, 0xA5, sizeof wantBuf);
            long filePos = 0;
            int fakeSeen = 0;
            for (int iter = 0; iter < 8 && fakeSeen < 2; ++iter) {
                u8 ret = 0xEE;
                bool ok = guardedFill(side ? rFn : oFn, s.cinfo, ret);
                long chunk = total - filePos;
                if (chunk > static_cast<long>(kBufSize))
                    chunk = static_cast<long>(kBufSize);
                bool fake = chunk == 0;
                if (fake) {
                    wantBuf[0] = 0xFF;
                    wantBuf[1] = 0xD9;
                    chunk = 2;
                    ++fakeSeen;
                } else {
                    for (long i = 0; i < chunk; ++i)
                        wantBuf[i] = pat(filePos + i);
                    filePos += chunk;
                }
                c.check(ok && ret == 1, "fill returns TRUE");
                c.check(rd<size_t>(s.src, S_BYTES) ==
                            static_cast<size_t>(chunk),
                        "fill bytes_in_buffer model");
                c.check(rd<void*>(s.src, S_NEXT) == s.buffer,
                        "fill next_input_byte=buffer");
                c.check(s.src[S_START] == 0,
                        "fill clears start_of_file");
                c.check(std::ftell(tmp) == filePos,
                        "fill file position model");
                c.check(std::memcmp(s.buffer, wantBuf, kBufSize) ==
                            0,
                        "fill buffer content model");
                out[side].seq.push_back(ret);
                out[side].seq.push_back(
                    static_cast<long>(rd<size_t>(s.src, S_BYTES)));
                out[side].seq.push_back(std::ftell(tmp));
                out[side].bytes.insert(out[side].bytes.end(),
                                       s.buffer,
                                       s.buffer + kBufSize);
            }
            c.check(fakeSeen == 2, "fill reached fake EOI twice");
            c.check(g_rec.errorCalls == 0, "fill no error_exit");
            // Emit warn hanya pada fill fake (trace 0 >= -1).
            c.check(g_rec.emitCalls == 2 &&
                        g_rec.emitLevel == -1 &&
                        g_rec.emitCode == 120 &&
                        g_rec.emitParm0 == 0 && g_rec.idOk,
                    "fill fake-EOI emit warn 120");
            out[side].seq.push_back(g_rec.emitCalls);
            std::fclose(tmp);
        }
        expectOut(c, out[0], out[1], "fill sweep orig==rev");
    }

    // Kosong + start_of_file=1 -> error 42, state utuh.
    for (int side = 0; side < 2; ++side) {
        Side s;
        seedRecorders(s);
        std::FILE* tmp = makeTmp(0);
        if (!tmp) {
            c.check(false, "tmpfile");
            return;
        }
        wr<void*>(s.src, S_INFILE, tmp);
        wr<void*>(s.src, S_NEXT, s.buffer + 13);
        wr<size_t>(s.src, S_BYTES, 777);
        s.src[S_START] = 1;
        u8 ret = 0xEE;
        bool ok = guardedFill(side ? rFn : oFn, s.cinfo, ret);
        c.check(!ok && g_rec.errorCalls == 1 &&
                    g_rec.errorCode == 42 && g_rec.idOk,
                "fill empty start err42");
        c.check(rd<void*>(s.src, S_NEXT) == s.buffer + 13 &&
                    rd<size_t>(s.src, S_BYTES) == 777 &&
                    s.src[S_START] == 1,
                "fill err42 state intact");
        bool bufIntact = true;
        for (size_t i = 0; i < kBufSize; ++i)
            if (s.buffer[i] != 0xA5) bufIntact = false;
        c.check(bufIntact, "fill err42 buffer intact");
        std::fclose(tmp);
    }

    // Kosong + start_of_file=0, trace -2: fake EOI tanpa emit.
    for (int side = 0; side < 2; ++side) {
        Side s;
        seedRecorders(s);
        wr<i32>(s.err, E_TRACE, -2);
        std::FILE* tmp = makeTmp(0);
        if (!tmp) {
            c.check(false, "tmpfile");
            return;
        }
        wr<void*>(s.src, S_INFILE, tmp);
        s.src[S_START] = 0;
        u8 ret = 0;
        bool ok = guardedFill(side ? rFn : oFn, s.cinfo, ret);
        c.check(ok && ret == 1 &&
                    rd<size_t>(s.src, S_BYTES) == 2 &&
                    s.buffer[0] == 0xFF && s.buffer[1] == 0xD9 &&
                    s.buffer[2] == 0xA5,
                "fill empty non-start fake EOI");
        c.check(g_rec.emitCalls == 0,
                "fill fake EOI emit suppressed trace -2");
        std::fclose(tmp);
    }
}

DT_TEST(wave39, w39_jpeg_skip_input,
        "_ZL15skip_input_dataP22jpeg_decompress_structl") {
    using namespace wave39;
    SkipFn oFn, rFn;
    if (!c.pair("_ZL15skip_input_dataP22jpeg_decompress_structl",
                oFn, rFn))
        return;

    struct Scen {
        long total;
        long segStart; // pat index di buffer[0]
        long nextOff;
        long bytes;
        long filePos; // byte berikutnya yang belum dibaca
        long skip;
        int start;
        int trace;
    };
    const Scen scens[] = {
        {9000, 0, 0, 4096, 4096, 0, 0, 0},
        {9000, 0, 0, 4096, 4096, -5, 0, 0},
        {9000, 0, 0, 4096, 4096, 10, 0, 0},
        {9000, 0, 0, 4096, 4096, 4096, 0, 0},
        {9000, 0, 0, 4096, 4096, 4097, 0, 0},
        {9000, 0, 0, 4096, 4096, 5000, 0, 0},
        {9000, 0, 100, 3996, 4096, 3996, 0, 0},
        {9000, 0, 0, 0, 0, 5, 1, 0},
        {100, 0, 0, 100, 100, 50, 0, 0},
        {100, 0, 0, 100, 100, 101, 0, 0},
        {100, 0, 0, 100, 100, 103, 0, -2},
        {0, 0, 0, 0, 0, 3, 0, 0},
    };
    for (const Scen& sc : scens) {
        Out out[2];
        for (int side = 0; side < 2; ++side) {
            Side s;
            seedRecorders(s);
            wr<i32>(s.err, E_TRACE, sc.trace);
            std::FILE* tmp = makeTmp(sc.total);
            if (!tmp) {
                c.check(false, "tmpfile");
                return;
            }
            std::fseek(tmp, sc.filePos, SEEK_SET);
            for (long i = 0; i < static_cast<long>(kBufSize); ++i)
                s.buffer[i] = pat(sc.segStart + i);
            wr<void*>(s.src, S_INFILE, tmp);
            wr<void*>(s.src, S_NEXT, s.buffer + sc.nextOff);
            wr<size_t>(s.src, S_BYTES,
                       static_cast<size_t>(sc.bytes));
            s.src[S_START] = static_cast<u8>(sc.start);

            // Model posisi stream + chunking refill.
            long mNext = sc.nextOff, mBytes = sc.bytes,
                 mPos = sc.filePos, mSeg = sc.segStart;
            int mEmit = 0;
            if (sc.skip > 0) {
                long n = sc.skip;
                while (n > mBytes) {
                    n -= mBytes;
                    long chunk = sc.total - mPos;
                    if (chunk > static_cast<long>(kBufSize))
                        chunk = static_cast<long>(kBufSize);
                    if (chunk == 0) {
                        chunk = 2; // fake EOI
                        if (sc.trace >= -1) ++mEmit;
                        mSeg = -2; // penanda fake
                    } else {
                        mSeg = mPos;
                        mPos += chunk;
                    }
                    mNext = 0;
                    mBytes = chunk;
                }
                mNext += n;
                mBytes -= n;
            }
            bool ok = guardedSkip(side ? rFn : oFn, s.cinfo, sc.skip);
            c.check(ok && g_rec.errorCalls == 0, "skip no error");
            long gotNext = static_cast<long>(
                static_cast<u8*>(rd<void*>(s.src, S_NEXT)) -
                s.buffer);
            c.check(gotNext == mNext, "skip next offset model");
            c.check(static_cast<long>(rd<size_t>(s.src, S_BYTES)) ==
                        mBytes,
                    "skip bytes model");
            c.check(std::ftell(tmp) == mPos,
                    "skip file position model");
            c.check(g_rec.emitCalls == mEmit && g_rec.idOk,
                    "skip emit count model");
            if (mEmit > 0)
                c.check(g_rec.emitLevel == -1 &&
                            g_rec.emitCode == 120,
                        "skip fake-EOI emit warn 120");
            // Isi sisa buffer terhadap model.
            bool contentOk = true;
            for (long i = 0; i < mBytes; ++i) {
                u8 want = (mSeg == -2)
                              ? ((mNext + i == 0) ? 0xFF : 0xD9)
                              : pat(mSeg + mNext + i);
                if (s.buffer[mNext + i] != want) contentOk = false;
            }
            c.check(contentOk, "skip remaining content model");
            out[side].seq = {gotNext, mBytes, std::ftell(tmp),
                             g_rec.emitCalls};
            out[side].bytes.assign(s.buffer, s.buffer + kBufSize);
            std::fclose(tmp);
        }
        expectOut(c, out[0], out[1], "skip scenario orig==rev");
    }

    // Kosong + start_of_file=1 + skip>0 -> error 42 (fill di
    // dalam skip), state sesudah error: bytes sudah dikurangi
    // loop sebelum fill gagal? Loop: n>bytes(0) -> n-=0 ->
    // fill err42; next/bytes belum disentuh sesudahnya.
    for (int side = 0; side < 2; ++side) {
        Side s;
        seedRecorders(s);
        std::FILE* tmp = makeTmp(0);
        if (!tmp) {
            c.check(false, "tmpfile");
            return;
        }
        wr<void*>(s.src, S_INFILE, tmp);
        wr<void*>(s.src, S_NEXT, s.buffer + 7);
        wr<size_t>(s.src, S_BYTES, 0);
        s.src[S_START] = 1;
        bool ok = guardedSkip(side ? rFn : oFn, s.cinfo, 1);
        c.check(!ok && g_rec.errorCode == 42 && g_rec.idOk,
                "skip empty start err42");
        c.check(rd<void*>(s.src, S_NEXT) == s.buffer + 7 &&
                    rd<size_t>(s.src, S_BYTES) == 0 &&
                    s.src[S_START] == 1,
                "skip err42 state intact");
        std::fclose(tmp);
    }
}

DT_TEST(wave39, w39_jpeg_term_source,
        "_ZL11term_sourceP22jpeg_decompress_struct") {
    using namespace wave39;
    VoidFn oFn, rFn;
    if (!c.pair("_ZL11term_sourceP22jpeg_decompress_struct", oFn, rFn))
        return;
    std::vector<u8> snap[2];
    for (int side = 0; side < 2; ++side) {
        Side s;
        for (size_t i = 0; i < sizeof s.cinfo; ++i)
            s.cinfo[i] = pat(static_cast<long>(i));
        for (size_t i = 0; i < sizeof s.src; ++i)
            s.src[i] = pat(1000 + static_cast<long>(i));
        for (size_t i = 0; i < sizeof s.err; ++i)
            s.err[i] = pat(2000 + static_cast<long>(i));
        wr<void*>(s.cinfo, D_ERR, s.err);
        wr<void*>(s.cinfo, D_SRC, s.src);
        wr<void*>(s.src, S_BUFFER, s.buffer);
        std::vector<u8> before;
        before.insert(before.end(), s.cinfo,
                      s.cinfo + sizeof s.cinfo);
        before.insert(before.end(), s.src, s.src + sizeof s.src);
        before.insert(before.end(), s.err, s.err + sizeof s.err);
        VoidFn fn = side ? rFn : oFn;
        fn(s.cinfo);
        fn(s.cinfo);
        fn(nullptr); // badan ret: tidak men-deref argumen
        snap[side].insert(snap[side].end(), s.cinfo,
                          s.cinfo + sizeof s.cinfo);
        snap[side].insert(snap[side].end(), s.src,
                          s.src + sizeof s.src);
        snap[side].insert(snap[side].end(), s.err,
                          s.err + sizeof s.err);
        c.check(snap[side] == before,
                "term_source fixture intact");
        auto zeroPtr = [&](std::vector<u8>& v, size_t off) {
            std::memset(v.data() + off, 0, sizeof(void*));
        };
        zeroPtr(snap[side], D_ERR);
        zeroPtr(snap[side], D_SRC);
        zeroPtr(snap[side], sizeof s.cinfo + S_BUFFER);
    }
    c.check(snap[0] == snap[1], "term_source orig==rev");
}

DT_TEST(wave39, w39_jpeg_format_message,
        "_ZL14format_messageP18jpeg_common_structPc") {
    using namespace wave39;
    FormatFn oFn, rFn;
    if (!c.pair("_ZL14format_messageP18jpeg_common_structPc", oFn,
                rFn))
        return;
    // Identitas slot std error cluster ini (5 fungsi) per sisi.
    VoidFn oExit, rExit, oOut, rOut, oReset, rReset;
    EmitFn oEmit, rEmit;
    if (!c.pair("_ZL10error_exitP18jpeg_common_struct", oExit,
                rExit) ||
        !c.pair("_ZL12emit_messageP18jpeg_common_structi", oEmit,
                rEmit) ||
        !c.pair("_ZL14output_messageP18jpeg_common_struct", oOut,
                rOut) ||
        !c.pair("_ZL15reset_error_mgrP18jpeg_common_struct", oReset,
                rReset))
        return;
    checkStdErrorSlots(c, 0, oExit, oEmit, oOut, oFn, oReset);
    checkStdErrorSlots(c, 1, rExit, rEmit, rOut, rFn, rReset);

    static const char* table[] = {"zero %d %d", "one %s",
                                  "two %% %d", "three %",
                                  "four %d"};
    static const char* tableNull[] = {"zero %d %d", nullptr,
                                      "two %% %d"};
    static const char* addon[] = {"addon %d", "addon %s !"};
    struct Scen {
        i32 code;
        const char* const* tbl;
        i32 last;
        const char* const* add;
        i32 firstAdd;
        i32 lastAdd;
        const char* want; // nullptr = hanya banding antar sisi
    };
    const Scen scens[] = {
        {0, table, 4, nullptr, 0, 0, "zero 100 101"},
        {1, table, 4, nullptr, 0, 0, "one hello"},
        {2, table, 4, nullptr, 0, 0, "two % 100"},
        {3, table, 4, nullptr, 0, 0, nullptr}, // trailing %
        {4, table, 4, nullptr, 0, 0, "four 100"},
        {5, table, 4, nullptr, 0, 0, "zero 5 101"},
        {-1, table, 4, nullptr, 0, 0, "zero -1 101"},
        {999, table, 4, nullptr, 0, 0, "zero 999 101"},
        {100, table, 4, addon, 100, 101, "addon 100"},
        {101, table, 4, addon, 100, 101, "addon hello !"},
        {102, table, 4, addon, 100, 101, "zero 102 101"},
        {99, table, 4, addon, 100, 101, "zero 99 101"},
        // Prioritas tabel jpeg: kode 2 di dalam rentang addon
        // 2..3 tetap memakai tabel jpeg.
        {2, table, 4, addon, 2, 3, "two % 100"},
        // Entri nullptr -> fallback table[0], parm0=code.
        {1, tableNull, 2, nullptr, 0, 0, "zero 1 101"},
        // Addon terpasang tapi rentang kosong (first>last).
        {100, table, 4, addon, 101, 100, "zero 100 101"},
    };
    for (const Scen& sc : scens) {
        Out out[2];
        for (int side = 0; side < 2; ++side) {
            Side s;
            wr<i32>(s.err, E_MSGCODE, sc.code);
            for (int i = 0; i < 8; ++i)
                wr<i32>(s.err, E_MSGPARM + 4 * i, 100 + i);
            // %s membaca msg_parm.s; pasang sesudah i[] agar
            // skenario %s deterministik. Skenario %d dengan
            // parm0=100.. tetap memakai i[0] yang tertimpa
            // "hell" -- hindari: hanya pasang s bila teks
            // tujuan memang %s (kode 1 tabel / 101 addon).
            bool stringForm =
                (sc.code == 1 && sc.tbl == table) ||
                (sc.code == 101 && sc.add == addon);
            if (stringForm)
                std::strcpy(reinterpret_cast<char*>(s.err) +
                                E_MSGPARM,
                            "hello");
            wr<const char* const*>(s.err, E_MSGTABLE, sc.tbl);
            wr<i32>(s.err, E_LASTMSG, sc.last);
            wr<const char* const*>(s.err, E_ADDONTABLE, sc.add);
            wr<i32>(s.err, E_FIRSTADDON, sc.firstAdd);
            wr<i32>(s.err, E_LASTADDON, sc.lastAdd);
            char buf[256];
            std::memset(buf, 0x5A, sizeof buf);
            (side ? rFn : oFn)(s.cinfo, buf);
            out[side].text = buf;
            out[side].seq.push_back(rd<i32>(s.err, E_MSGPARM));
            out[side].seq.push_back(rd<i32>(s.err, E_MSGCODE));
            // Sentinel sesudah NUL utuh.
            size_t len = std::strlen(buf);
            bool sentinel = len + 1 < sizeof buf &&
                            static_cast<u8>(buf[len + 1]) == 0x5A;
            c.check(sentinel, "format sentinel after NUL");
            if (sc.want)
                c.check(out[side].text == sc.want,
                        "format text model");
        }
        expectOut(c, out[0], out[1], "format scenario orig==rev");
    }
}

DT_TEST(wave39, w39_jpeg_emit_message,
        "_ZL12emit_messageP18jpeg_common_structi") {
    using namespace wave39;
    EmitFn oFn, rFn;
    if (!c.pair("_ZL12emit_messageP18jpeg_common_structi", oFn, rFn))
        return;
    const int levels[] = {-2, -1, -1, 0, 1, 2, 3, 11};
    for (int trace : {-1, 0, 1, 3, 10}) {
        for (long warn0 : {0L, 1L, 5L}) {
            Out out[2];
            for (int side = 0; side < 2; ++side) {
                Side s;
                seedRecorders(s);
                wr<i32>(s.err, E_TRACE, trace);
                wr<long>(s.err, E_NUMWARN, warn0);
                wr<i32>(s.err, E_MSGCODE, 77);
                long mWarn = warn0;
                for (int level : levels) {
                    int before = g_rec.outputCalls;
                    (side ? rFn : oFn)(s.cinfo, level);
                    int printed = g_rec.outputCalls - before;
                    int mPrint;
                    if (level < 0) {
                        mPrint = (mWarn == 0 || trace >= 3) ? 1 : 0;
                        ++mWarn;
                    } else {
                        mPrint = (trace >= level) ? 1 : 0;
                    }
                    c.check(printed == mPrint,
                            "emit print decision model");
                    out[side].seq.push_back(printed);
                }
                c.check(rd<long>(s.err, E_NUMWARN) == mWarn,
                        "emit num_warnings model");
                c.check(rd<i32>(s.err, E_MSGCODE) == 77 &&
                            rd<i32>(s.err, E_TRACE) == trace &&
                            g_rec.idOk,
                        "emit other fields intact");
                out[side].seq.push_back(mWarn);
            }
            expectOut(c, out[0], out[1], "emit sweep orig==rev");
        }
    }
}

DT_TEST(wave39, w39_jpeg_output_message,
        "_ZL14output_messageP18jpeg_common_struct") {
    using namespace wave39;
    VoidFn oFn, rFn;
    if (!c.pair("_ZL14output_messageP18jpeg_common_struct", oFn, rFn))
        return;
    std::string longText(199, 'x');
    const char* texts[] = {"fmt %s %d %%", "", "halo",
                           longText.c_str()};
    for (const char* text : texts) {
        std::string captured[2];
        for (int side = 0; side < 2; ++side) {
            Side s;
            seedRecorders(s);
            g_formatText = text;
            bool ok = false;
            captured[side] = captureStderr(
                [&] { (side ? rFn : oFn)(s.cinfo); }, ok);
            c.check(ok, "output stderr capture");
            c.check(captured[side] == std::string(text) + "\n",
                    "output stderr = format text + newline");
            c.check(g_rec.formatCalls == 1 && g_rec.idOk,
                    "output calls format once, same cinfo");
        }
        c.check(captured[0] == captured[1],
                "output orig==rev");
    }
    // End-to-end slot std asli (setup): msg_code=0.
    using StdErrFn = void* (*)(void*);
    StdErrFn oStd, rStd;
    if (!c.pair("_Z14jpeg_std_errorP14jpeg_error_mgr", oStd, rStd))
        return;
    for (int side = 0; side < 2; ++side) {
        Side s;
        (side ? rStd : oStd)(s.err);
        wr<i32>(s.err, E_MSGCODE, 0);
        bool ok = false;
        std::string cap = captureStderr(
            [&] { (side ? rFn : oFn)(s.cinfo); }, ok);
        c.check(ok && cap == "No errors\n",
                "output std end-to-end");
    }
}

DT_TEST(wave39, w39_jpeg_reset_error,
        "_ZL15reset_error_mgrP18jpeg_common_struct") {
    using namespace wave39;
    VoidFn oFn, rFn;
    if (!c.pair("_ZL15reset_error_mgrP18jpeg_common_struct", oFn,
                rFn))
        return;
    std::vector<u8> snap[2];
    for (int side = 0; side < 2; ++side) {
        Side s;
        for (size_t i = 0; i < sizeof s.err; ++i)
            s.err[i] = pat(3000 + static_cast<long>(i));
        wr<i32>(s.err, E_MSGCODE, 12345);
        wr<long>(s.err, E_NUMWARN, 987654321L);
        std::vector<u8> before(s.err, s.err + sizeof s.err);
        VoidFn fn = side ? rFn : oFn;
        fn(s.cinfo);
        fn(s.cinfo); // idempoten
        snap[side].assign(s.err, s.err + sizeof s.err);
        std::vector<u8> want = before;
        std::memset(want.data() + E_MSGCODE, 0, 4);
        std::memset(want.data() + E_NUMWARN, 0, 8);
        c.check(snap[side] == want,
                "reset only msg_code+num_warnings zeroed");
    }
    c.check(snap[0] == snap[1], "reset orig==rev");
}

DT_TEST(wave39, w39_jpeg_error_exit,
        "_ZL10error_exitP18jpeg_common_struct") {
    using namespace wave39;
    VoidFn oFn, rFn;
    if (!c.pair("_ZL10error_exitP18jpeg_common_struct", oFn, rFn))
        return;
    using StdErrFn = void* (*)(void*);
    StdErrFn oStd, rStd;
    if (!c.pair("_Z14jpeg_std_errorP14jpeg_error_mgr", oStd, rStd))
        return;

    // variant: 0 perekam output+destroy, 1 perekam output
    // mem=nullptr, 2 slot std asli msg_code=0 mem=nullptr.
    const char* wantText[] = {"OUT-MARK\nDESTROY-MARK\n",
                              "OUT-MARK\n", "No errors\n"};
    for (int variant = 0; variant < 3; ++variant) {
        std::string captured[2];
        int exitCode[2] = {-1, -1};
        for (int side = 0; side < 2; ++side) {
            int pipefd[2];
            if (::pipe(pipefd) != 0) {
                c.check(false, "pipe");
                return;
            }
            pid_t pid = ::fork();
            if (pid == 0) {
                ::close(pipefd[0]);
                ::dup2(pipefd[1], 2);
                ::close(pipefd[1]);
                Side s;
                g_expectCommon = s.cinfo;
                if (variant == 2) {
                    (side ? rStd : oStd)(s.err);
                    wr<i32>(s.err, E_MSGCODE, 0);
                    wr<void*>(s.cinfo, D_MEM, nullptr);
                } else {
                    wr<void*>(s.err, E_OUTPUT,
                              reinterpret_cast<void*>(
                                  &recOutputStderr));
                    if (variant == 0) {
                        wr<void*>(s.mem, M_SELFDESTRUCT,
                                  reinterpret_cast<void*>(
                                      &recSelfDestruct));
                        wr<void*>(s.cinfo, D_MEM, s.mem);
                    } else {
                        wr<void*>(s.cinfo, D_MEM, nullptr);
                    }
                }
                (side ? rFn : oFn)(s.cinfo);
                _exit(42); // error_exit tidak boleh kembali
            }
            ::close(pipefd[1]);
            std::string cap;
            char buf[512];
            ssize_t n;
            while ((n = ::read(pipefd[0], buf, sizeof buf)) > 0)
                cap.append(buf, static_cast<size_t>(n));
            ::close(pipefd[0]);
            int status = 0;
            ::waitpid(pid, &status, 0);
            captured[side] = cap;
            exitCode[side] =
                WIFEXITED(status) ? WEXITSTATUS(status) : -2;
            c.check(exitCode[side] == 1, "error_exit exit(1)");
            c.check(captured[side] == wantText[variant],
                    "error_exit stderr order model");
        }
        c.check(captured[0] == captured[1] &&
                    exitCode[0] == exitCode[1],
                "error_exit orig==rev");
    }
}
