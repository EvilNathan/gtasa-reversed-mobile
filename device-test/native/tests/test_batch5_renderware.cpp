// Differential A/B BATCH5 RenderWare: 4 simbol, 4 case.
// HEAD e5fcd87 saat ditulis; verified 12.636/18.265,
// ADB offline (host saja). Sisa RenderWare sesudah batch4
// tepat 13 baris `reversed` belum terklaim; file ini
// mengklaim 4, menolak 9 (di bawah). Tiap klaim tepat 1
// baris ledger, literal mangled di DT_TEST + body case,
// dipanggil literal, alamat orig base+alamat ledger
// persis, oracle log sink + return/trap/fault + snapshot
// hash ternormalisasi + model-check hadir/absen per
// skrip. Setup gagal eksplisit bila fn klaim/callee orig
// bukan base+alamat persis, fn rev/callee rev hilang,
// slot GOT sink orig tidak menunjuk target ledger (atau
// null untuk UND/libc), slot sink/global hilang di salah
// satu DSO, global rev hilang, atau storage global
// tumpang-tindih. Slot GOT disaring
// R_AARCH64_JUMP_SLOT/GLOB_DAT, dipatch perekam identik
// kedua DSO, dipulihkan utuh; global di-seed in-place
// per sisi (orig base+alamat, rev rev_<nama>), disimpan
// + dipulihkan utuh. Isi seberang sink TIDAK diklaim.
// Mutasi perekam sekali per skrip dan/atau reentransi
// di sink yang dinyatakan; hasil sink ditangkap sebelum
// mutasi.
//
// Alasan BARU per klaim (ditolak batch4 tetap ditolak
// tanpa alasan baru):
// (1) RQ_CheckError 0x261134 32 B: dulu ditolak
//     "trap/OS_DebugBreak belum terklaim". Teramati
//     disasm ab39a4ce: glGetError DAN OS_DebugBreak
//     keduanya PLT (bukan direct-bl), jadi perekam GOT
//     menggantikannya di kedua DSO; brk #1 sesudah
//     OS_DebugBreak return di-oracle handler SIGTRAP
//     (pola batch4_small D0), si_addr wajib di dalam
//     badan klaim. Kedua cabang (error 0 return; error
//     != 0 DebugBreak lalu trap) + argumen diabaikan
//     (termasuk nullptr) dibedakan; reentransi klaim
//     sama dari dalam perekam OS_DebugBreak.
// (2) RQ_Command_rqBuildShader 0x262D08 368 B: dulu
//     ditolak "jalur trap brk, hanya parsial". Kini
//     jalur brk di-oracle SIGTRAP yang sama, jadi
//     seluruh badan ter-cover: parse stream 0x1C,
//     ES2Shader::Build direct-bl terklaim batch2 jalan
//     ASLI kedua sisi (CheckCompile/InitializeAfter-
//     Compile direct terklaim di seberangnya juga asli;
//     sink PLT GL/HashString/RQ_CheckThread/OS_DebugOut
//     + libc strcpy/strncat/strstr/strlen/free/malloc
//     direkam dengan semantik tulis dinyatakan), patch
//     /*ATBEGIN*//*ATEND*/ via strreplace inlined,
//     cache shader global fabrikasi (miss + hit),
//     link-fail tetap sukses (quirk), free kedua
//     source, store flags shader+0x3F0, kursor p maju
//     0x1C sebelum Build pertama. Klaim hanya caller;
//     Build tidak diklaim di case ini.
// (3) RQTexture::~RQTexture D0 0x26B2C4 4 B: dulu
//     ditolak "4 B trap". Alasan baru: pola trap-oracle
//     batch4_small (ter-commit di HEAD ini) + bukti
//     compile TU RQTexture.cpp NDK -O2 bahwa D0 rev
//     juga bare brk #1 karena kelas abstrak
//     (UploadMip/Select pure) -- komentar source lama
//     yang mengklaim operator-delete diperbaiki.
//     Opcode kedua sisi wajib 0xD4200020, si_addr ==
//     alamat fn sisi itu, fabrikasi utuh sesudah trap,
//     bentuk vtable slot D2/D0/pure dicek per sisi
//     (orig _ZTV9RQTexture 0x822210). Badan penuh satu
//     instruksi; tidak ada sink/global yang bisa
//     disentuh.
// (4) textureCompare 0x286338 40 B: dulu ditolak
//     "orig fault: dataPtr dibaca dari 0x8,
//     staticOffsets terlipat null". Fix source terbukti
//     disasm: deviasi extern staticOffsets yang bisa
//     di-assign (testability host) dihapus, kini
//     file-static const null di RwTexDbTemplate.cpp
//     sehingga badan rev terlipat sama seperti orig
//     (mov w8,#8; ldr w9,[x0]; ...; ldr x8,[x8]) dan
//     fault SIGSEGV si_addr=0x8 di-oracle handler;
//     a=nullptr fault si=0 dan a=0x1000 fault si=0x1000
//     membedakan urutan baca indeks a. Nilai return
//     comparator adalah dead code di kedua badan
//     terlipat, bukan parsial yang disembunyikan.
//     Host test terkait diperbarui (logika comparator
//     tak lagi dieksekusi host). Unchecked dinyatakan:
//     b invalid dengan a valid -- orig fault 0x8
//     sebelum membaca b, rev hasil jadwal clang membaca
//     b dulu sehingga alamat fault bisa beda; skrip
//     tidak mengklaim kasus itu.
//
// Ditolak tetap ditolak, TIDAK diklaim (9), gate/
// skeleton tanpa alasan baru: _rwOpenGLRasterRenderFast
// 0x2423DC 12 B forwarding konstan (w2=0,w3=1) ke
// OpenGLRasterRenderFunc terklaim; RQ_Command_
// rqSwapBuffers 0x26150C 4 B tail PLT OS_ScreenSwap-
// Buffers terklaim; RQ_Command_rqDebugMarker 0x261510
// 12 B glHint konstan; ES2RQShaderBinding::Setup
// 0x26151C 44 B forwarding glGetUniformLocation +
// store; ES2BindActiveTextures 0x265434 4 B tail PLT
// ES2Texture::BindActiveTextures terklaim;
// RxRenderStateVectorGetDefaultRenderStateVector
// 0x27C014 104 B gate engineStatus + error;
// customCarPipelineSetupAtomicCB 0x38B210 4 B tail PLT
// CustomPipeAtomicSetup terklaim; CCustomBuilding-
// Renderer::Initialise 0x38B4FC 36 B + Shutdown
// 0x38B520 20 B gate dua panggilan CreatePipe/
// DestroyPipe terklaim. Gate/skeleton/parsial tidak
// diklaim di file ini.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd867
// 72ab720e30eb4f50ce38fb79a073355, samptest baca-saja),
// alamat+ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini. Fix source
// hanya dua di atas (staticOffsets fold + komentar
// D0), keduanya terbukti disasm/compile TU.
//
// Unchecked: isi seberang sink, alias fabrikasi/global
// selain yang diskrip, reentransi lintas klaim selain
// yang diskrip, b-invalid textureCompare (di atas),
// dynamic-init libdtrev dineuter infra (fabrikasi/
// global di-seed per skrip), kesetaraan di target
// terkunci 12527bfd.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline); verified tidak naik karena
// file ini ditulis. Integrator: regen cases.inc/
// ledger.inc lewat device-test/tools/gen_includes.py;
// case yang lulus menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"
#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>
namespace batch5rw {

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }

constexpr int kNumFab = 16;
constexpr size_t kFabSize = 0x1000;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
constexpr int kMaxClaim = 4;
void* g_claimFn[2][kMaxClaim] = {};
int g_nClaim = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
std::function<void(int)> g_mutFn;
int g_mutSink = -1;
int g_mutAt = 1;
int g_mutMode = 0;
bool g_mutated = false;
uintptr_t g_base[3] = {};

unsigned char* fab(int side, int i) { return g_fab[side][i]; }

struct GDesc {
    const char* name;
    uintptr_t addr;
    size_t size;
    const char* revName;
};
constexpr int kMaxGlob = 8;
const GDesc* g_gdesc = nullptr;
int g_nGlob = 0;
void* g_glob[2][kMaxGlob] = {};
unsigned char* glob(int side, int i) {
    return reinterpret_cast<unsigned char*>(g_glob[side][i]);
}
template <typename T> T& gAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(glob(side, i) + off);
}
template <typename T> T& fAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(fab(side, i) + off);
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return "int" + num((long long)v);
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < kNumFab; ++i) {
        const unsigned char* base = g_fab[g_side][i];
        if (q >= base && q < base + kFabSize)
            return "F" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    for (int i = 0; i < g_nGlob; ++i) {
        const unsigned char* base = glob(g_side, i);
        if (q >= base && q < base + g_gdesc[i].size)
            return "G" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    for (int i = 0; i < g_nClaim; ++i)
        if (p == g_claimFn[g_side][i])
            return "claim" + num(i);
    for (int s = 0; s < 3; ++s)
        if (g_base[s] && v >= g_base[s] &&
            v < g_base[s] + 0xE00000)
            return "DSO";
    return "asing";
}
// Buffer stack pemanggil (patched source, line log):
// bukan fabrikasi/global, ditandai eksplisit.
std::string bufTag(const void* p) {
    std::string t = ptrTag(p);
    return t == "asing" ? std::string("stack") : t;
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 96 && s[i]; ++i)
        r += (s[i] >= 32 && s[i] < 127) ? s[i] : '?';
    return r + "\"";
}
std::string hashTag(const unsigned char* p, size_t n) {
    std::vector<unsigned char> buf(p, p + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uintptr_t v;
        std::memcpy(&v, buf.data() + off, 8);
        uint64_t tag = 0;
        for (int i = 0; i < kNumFab && !tag; ++i) {
            uintptr_t base =
                reinterpret_cast<uintptr_t>(g_fab[g_side][i]);
            if (v >= base && v < base + kFabSize)
                tag = 0xF000000000000000ull |
                      ((uint64_t)(i + 1) << 32) |
                      (uint32_t)(v - base);
        }
        for (int i = 0; i < g_nGlob && !tag; ++i) {
            uintptr_t base =
                reinterpret_cast<uintptr_t>(glob(g_side, i));
            if (v >= base && v < base + g_gdesc[i].size)
                tag = 0x6000000000000000ull |
                      ((uint64_t)(i + 1) << 32) |
                      (uint32_t)(v - base);
        }
        for (int s = 0; s < 3 && !tag; ++s)
            if (g_base[s] && v >= g_base[s] &&
                v < g_base[s] + 0xE00000)
                tag = 0xD000000000000000ull | (uint64_t)(s + 1);
        if (tag) std::memcpy(buf.data() + off, &tag, 8);
    }
    uint64_t h = 1469598103934665603ull;
    for (unsigned char b : buf) {
        h ^= b;
        h *= 1099511628211ull;
    }
    char tmp[24];
    std::snprintf(tmp, sizeof tmp, "%016llx",
                  (unsigned long long)h);
    return tmp;
}
std::string snap() {
    std::string s = "g[";
    for (int i = 0; i < g_nGlob; ++i) {
        if (i) s += ",";
        s += hashTag(glob(g_side, i), g_gdesc[i].size);
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], kFabSize);
    }
    return s + "]";
}

// ------------------------------------------------------------ sinks
enum Sink {
    kGlGetError, kDebugBreak, kGlCreateProgram, kHashString,
    kGlCreateShader, kStrlen, kGlShaderSource,
    kGlCompileShader, kGlGetShaderiv, kGlGetShaderInfoLog,
    kDebugOut, kStrcpy, kStrncat, kStrstr, kFree,
    kGlAttachShader, kGlBindAttribLoc, kGlLinkProgram,
    kGlGetProgramiv, kCheckThread, kGlUseProgram,
    kGlGetUniformLoc, kGlUniform1i, kMalloc, kMemcpy,
    kMemmove, kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "glGetError", "OS_DebugBreak", "glCreateProgram",
    "HashString", "glCreateShader", "strlen",
    "glShaderSource", "glCompileShader", "glGetShaderiv",
    "glGetShaderInfoLog", "OS_DebugOut", "strcpy",
    "strncat", "strstr", "free", "glAttachShader",
    "glBindAttribLocation", "glLinkProgram",
    "glGetProgramiv", "RQ_CheckThread", "glUseProgram",
    "glGetUniformLocation", "glUniform1i", "malloc",
    "memcpy", "memmove"};
int g_count[kNumSinks] = {};
struct Preset {
    int retInt[kNumSinks][16];
    Preset() {
        for (int i = 0; i < kNumSinks; ++i)
            for (int j = 0; j < 16; ++j) retInt[i][j] = 7;
    }
};
Preset g_pre;
int callIdx(int sink) {
    int i = g_count[sink] - 1;
    return i < 0 ? 0 : (i > 15 ? 15 : i);
}
int retInt(int sink) { return g_pre.retInt[sink][callIdx(sink)]; }
bool recActive() { return g_inClaim && !g_inRecorder; }
template <typename Fn> void invokeClaim(int idx, Fn&& fn) {
    // Batch63 breadcrumb crash: baris terakhir di logcat
    // menamai entry+side yang fault (agregat multi-simbol).
    std::fprintf(stderr, "b63crumb claim=%d side=%d\n", idx,
                 g_side);
    std::fflush(stderr);
    bool saved = g_inClaim;
    g_inClaim = true;
    fn(g_claimFn[g_side][idx]);
    g_inClaim = saved;
}
void maybeMutate(int sink) {
    if (g_mutated || !g_mutMode || sink != g_mutSink ||
        g_count[sink] != g_mutAt || !g_mutFn)
        return;
    g_mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(g_mutMode) + ")");
    g_inRecorder = false;
    g_mutFn(g_mutMode);
}
void logSink(int sink, const std::string& args) {
    g_inRecorder = true;
    out(std::string(kSinkName[sink]) + "[sink](" + args + "," +
        snap() + ")");
    g_inRecorder = false;
}
void dumpState() {
    std::string s = "state";
    for (int i = 0; i < kNumSinks; ++i)
        if (g_count[i])
            s += " " + std::string(kSinkName[i]) + "=" +
                 num(g_count[i]);
    out(s + " " + snap());
}
void setMutate(int sink, int at, int mode,
               std::function<void(int)> fn) {
    // Batch63: arm ulang wajib reset; tanpa ini mutasi kedua
    // dalam satu script tidak pernah terpicu (checkerror mode=2).
    g_mutated = false;
    g_mutSink = sink;
    g_mutAt = at;
    g_mutMode = mode;
    g_mutFn = std::move(fn);
}
void setPre(int sink, std::initializer_list<int> vals) {
    int i = 0;
    for (int v : vals) {
        if (i < 16) g_pre.retInt[sink][i++] = v;
    }
}

template <int S> void recV0() {
    if (!recActive()) return;
    ++g_count[S];
    logSink(S, "");
    maybeMutate(S);
}
template <int S> void recVU(uint32_t a) {
    if (!recActive()) return;
    ++g_count[S];
    logSink(S, "a=" + num(a));
    maybeMutate(S);
}
template <int S> void recVUU(uint32_t a, uint32_t b) {
    if (!recActive()) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b));
    maybeMutate(S);
}
template <int S> void recVII(int a, int b) {
    if (!recActive()) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b));
    maybeMutate(S);
}
template <int S> void recVP(void* p) {
    if (!recActive()) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p));
    maybeMutate(S);
}
template <int S> int recI0() {
    if (!recActive()) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int recIU(uint32_t a) {
    if (!recActive()) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "a=" + num(a) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
// Semantik libc manual: slot GOT libc yang dipatch juga
// dipakai kode test sendiri di libdtrev (seed/snap/
// string), jadi saat perekam tidak aktif wajib perilaku
// nyata, dan di dalam perekam tidak boleh memanggil
// PLT yang sama (rekursi/log semu).
// Batch63: loop manual di bawah bisa diubah compiler jadi
// panggilan memmove/memcpy PLT (loop-idiom), yang GOT-nya
// ter-patch ke perekam di libdtrev yang sama -> log semu
// (buildshader patch: memmove n=1 orig vs n=21 rev). Guard
// mematikan perekam selama semantik nyata berjalan.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
size_t realStrlen(const char* s) {
    RecGuard guard;
    size_t n = 0;
    if (s) while (s[n]) ++n;
    return n;
}
char* realStrcpy(char* d, const char* s) {
    RecGuard guard;
    if (d && s) {
        size_t i = 0;
        while (s[i]) { d[i] = s[i]; ++i; }
        d[i] = 0;
    }
    return d;
}
char* realStrncat(char* d, const char* s, size_t n) {
    RecGuard guard;
    if (d && s) {
        size_t i = realStrlen(d), j = 0;
        while (j < n && s[j]) d[i++] = s[j++];
        d[i] = 0;
    }
    return d;
}
char* realStrstr(const char* a, const char* b) {
    RecGuard guard;
    if (!a || !b) return nullptr;
    if (!b[0]) return const_cast<char*>(a);
    for (size_t i = 0; a[i]; ++i) {
        size_t j = 0;
        while (b[j] && a[i + j] == b[j]) ++j;
        if (!b[j]) return const_cast<char*>(a + i);
    }
    return nullptr;
}
void realMemcpyMove(void* d, const void* s, size_t n,
                    bool move) {
    RecGuard guard;
    if (!d || !s || !n) return;
    unsigned char* dd = (unsigned char*)d;
    const unsigned char* ss = (const unsigned char*)s;
    if (move && dd > ss && dd < ss + n) {
        for (size_t i = n; i-- > 0;) dd[i] = ss[i];
    } else {
        for (size_t i = 0; i < n; ++i) dd[i] = ss[i];
    }
}
// Recorder semantik tulis dinyatakan: HashString preset;
// strlen/strcpy/strncat/strstr/memcpy/memmove semantik
// libc nyata; glGetShaderiv/glGetProgramiv menulis
// preset; glGetShaderInfoLog menulis len=4 + "log!";
// malloc mengembalikan fabrikasi F6; free no-op log tag.
uint32_t rec_HashString(const char* s) {
    if (!recActive()) return 0;
    ++g_count[kHashString];
    uint32_t ret = (uint32_t)retInt(kHashString);
    logSink(kHashString,
            "s=" + strTag(s) + ",ret=" + num(ret));
    maybeMutate(kHashString);
    return ret;
}
size_t rec_Strlen(const char* s) {
    if (!recActive()) return realStrlen(s);
    ++g_count[kStrlen];
    size_t ret = realStrlen(s);
    logSink(kStrlen, "s=" + strTag(s) +
                         ",ret=" + num((long long)ret));
    maybeMutate(kStrlen);
    return ret;
}
void rec_GlShaderSource(uint32_t a, int b,
                        const char* const* p, const int* q) {
    if (!recActive()) return;
    ++g_count[kGlShaderSource];
    logSink(kGlShaderSource,
            "a=" + num(a) + ",b=" + num(b) +
                ",src=" + (p ? strTag(*p) : std::string("NULL")) +
                ",len=" + num(q ? *q : -999));
    maybeMutate(kGlShaderSource);
}
template <int S>
void rec_GlGetiv(uint32_t a, uint32_t b, int* p) {
    if (!recActive()) return;
    ++g_count[S];
    if (p) *p = retInt(S);
    logSink(S, "a=" + num(a) + ",b=" + num(b) +
                   ",val=" + num(p ? *p : -999));
    maybeMutate(S);
}
void rec_GlGetShaderInfoLog(uint32_t a, int b, int* len,
                            char* log) {
    if (!recActive()) return;
    ++g_count[kGlGetShaderInfoLog];
    if (len) *len = 4;
    if (log) realStrcpy(log, "log!");
    logSink(kGlGetShaderInfoLog,
            "a=" + num(a) + ",b=" + num(b));
    maybeMutate(kGlGetShaderInfoLog);
}
void rec_DebugOut(const char* s) {
    if (!recActive()) return;
    ++g_count[kDebugOut];
    logSink(kDebugOut, "s=" + strTag(s));
    maybeMutate(kDebugOut);
}
char* rec_Strcpy(char* d, const char* s) {
    if (!recActive()) return realStrcpy(d, s);
    ++g_count[kStrcpy];
    realStrcpy(d, s);
    logSink(kStrcpy, "d=" + bufTag(d) + ",s=" + strTag(s));
    maybeMutate(kStrcpy);
    return d;
}
char* rec_Strncat(char* d, const char* s, size_t n) {
    if (!recActive()) return realStrncat(d, s, n);
    ++g_count[kStrncat];
    realStrncat(d, s, n);
    logSink(kStrncat, "d=" + bufTag(d) + ",s=" + strTag(s) +
                          ",n=" + num((long long)n));
    maybeMutate(kStrncat);
    return d;
}
char* rec_Strstr(const char* a, const char* b) {
    if (!recActive()) return realStrstr(a, b);
    ++g_count[kStrstr];
    char* ret = realStrstr(a, b);
    logSink(kStrstr, "a=" + strTag(a) + ",b=" + strTag(b) +
                         ",hit=" + num(ret ? 1 : 0));
    maybeMutate(kStrstr);
    return ret;
}
void rec_GlBindAttribLoc(uint32_t a, uint32_t b,
                         const char* s) {
    if (!recActive()) return;
    ++g_count[kGlBindAttribLoc];
    logSink(kGlBindAttribLoc, "a=" + num(a) + ",b=" + num(b) +
                                  ",s=" + strTag(s));
    maybeMutate(kGlBindAttribLoc);
}
int rec_GlGetUniformLoc(uint32_t a, const char* s) {
    if (!recActive()) return -1;
    ++g_count[kGlGetUniformLoc];
    int ret = retInt(kGlGetUniformLoc);
    logSink(kGlGetUniformLoc,
            "a=" + num(a) + ",s=" + strTag(s) +
                ",ret=" + num(ret));
    maybeMutate(kGlGetUniformLoc);
    return ret;
}
void* rec_Malloc(size_t n) {
    if (!recActive()) return nullptr;
    ++g_count[kMalloc];
    void* ret = fab(g_side, 6);
    logSink(kMalloc, "n=" + num((long long)n) +
                         ",ret=" + ptrTag(ret));
    maybeMutate(kMalloc);
    return ret;
}
template <int S> void* rec_MemcpyMove(void* d, const void* s,
                                       size_t n) {
    if (!recActive()) {
        realMemcpyMove(d, s, n, S == kMemmove);
        return d;
    }
    ++g_count[S];
    realMemcpyMove(d, s, n, S == kMemmove);
    logSink(S, "d=" + bufTag(d) + ",s=" + bufTag(s) +
                   ",n=" + num((long long)n));
    maybeMutate(S);
    return d;
}

// Batch63: rev TU fortify memanggil __strcpy_chk/__strncat_chk
// (dest size diketahui, mis. OutputShaderCode line[512] di
// ES2Shader.cpp; TERAMATI bl __strcpy_chk/__strncat_chk di
// libdtrev CheckCompile, orig bl strcpy/strncat). Tanpa alias
// ini panggilan rev lolos perekam dan log asimetris. Log
// identik sink polosnya; destlen diabaikan (semantik nyata
// sama selama tidak overflow, sama seperti orig).
char* rec_StrcpyChk(char* d, const char* s, size_t) {
    if (!recActive()) return realStrcpy(d, s);
    ++g_count[kStrcpy];
    realStrcpy(d, s);
    logSink(kStrcpy, "d=" + bufTag(d) + ",s=" + strTag(s));
    maybeMutate(kStrcpy);
    return d;
}
char* rec_StrncatChk(char* d, const char* s, size_t n, size_t) {
    if (!recActive()) return realStrncat(d, s, n);
    ++g_count[kStrncat];
    realStrncat(d, s, n);
    logSink(kStrncat, "d=" + bufTag(d) + ",s=" + strTag(s) +
                          ",n=" + num((long long)n));
    maybeMutate(kStrncat);
    return d;
}
template <int S>
void* rec_MemcpyMoveChk(void* d, const void* s, size_t n,
                        size_t) {
    if (!recActive()) {
        realMemcpyMove(d, s, n, S == kMemmove);
        return d;
    }
    ++g_count[S];
    realMemcpyMove(d, s, n, S == kMemmove);
    logSink(S, "d=" + bufTag(d) + ",s=" + bufTag(s) +
                   ",n=" + num((long long)n));
    maybeMutate(S);
    return d;
}

// ------------------------------------------------------------ trap/fault
sigjmp_buf g_trapJmp;
volatile sig_atomic_t g_trapArmed = 0;
void* volatile g_trapAddr = nullptr;
volatile sig_atomic_t g_trapSig = 0;
void trapHandler(int sig, siginfo_t* info, void*) {
    if (g_trapArmed) {
        g_trapAddr = info ? info->si_addr : nullptr;
        g_trapSig = sig;
        g_trapArmed = 0;
        siglongjmp(g_trapJmp, 1);
    }
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}
// Panggil fn di bawah handler sinyal; kembalikan true
// bila trap/fault tertangkap. g_inClaim disimpan +
// dipulihkan di sini (longjmp melewati lambda).
template <typename Fn>
bool invokeSignal(int idx, const int* sigs, int nSig,
                  Fn&& fn) {
    struct sigaction sa {};
    sa.sa_sigaction = &trapHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction old[3] {};
    for (int i = 0; i < nSig; ++i)
        if (sigaction(sigs[i], &sa, &old[i]) != 0)
            return false;
    g_trapAddr = nullptr;
    g_trapSig = 0;
    bool saved = g_inClaim;
    bool trapped = false;
    if (sigsetjmp(g_trapJmp, 1) == 0) {
        g_trapArmed = 1;
        g_inClaim = true;
        fn(g_claimFn[g_side][idx]);
        g_trapArmed = 0;
    } else {
        trapped = true;
    }
    g_inClaim = saved;
    for (int i = 0; i < nSig; ++i)
        sigaction(sigs[i], &old[i], nullptr);
    return trapped;
}
template <typename Fn> bool invokeTrap(int idx, Fn&& fn) {
    static const int sigs[] = {SIGTRAP};
    return invokeSignal(idx, sigs, 1, fn);
}
template <typename Fn> bool invokeFault(int idx, Fn&& fn) {
    static const int sigs[] = {SIGSEGV, SIGBUS};
    return invokeSignal(idx, sigs, 2, fn);
}

// ------------------------------------------------------------ GOT/setup
std::vector<void**> findGotSlots(void* fnPtr,
                                 const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base =
        reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh =
        reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(
                base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    auto norm = [&](uintptr_t p) {
        return p >= base ? p : base + p;
    };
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
        for (size_t off = 0;
             off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(
                    ranges[r] + off);
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab +
                                             s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    norm(rel->r_offset)));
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};
struct CDesc {
    const char* mangled;
    uintptr_t addr;
};
struct SDesc {
    const char* name;
    void* recorder;
    uintptr_t origTarget; // 0 = UND/libc
};
struct RDesc {
    const char* mangled;
    uintptr_t addr;
};
struct SavedGlobals {
    std::vector<unsigned char> bytes[2][kMaxGlob];
    bool active = false;
    void save() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i)
                bytes[side][i].assign(
                    glob(side, i),
                    glob(side, i) + g_gdesc[i].size);
        active = true;
    }
    void restore() {
        if (!active) return;
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i)
                std::memcpy(glob(side, i),
                            bytes[side][i].data(),
                            g_gdesc[i].size);
        active = false;
    }
    ~SavedGlobals() { restore(); }
};

bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const CDesc* claims, int nClaim,
           const GDesc* gdesc, int nGlob,
           const SDesc* sdesc, int nSink,
           const RDesc* rdesc, int nReal, const char* what) {
    // Batch43 triage: number the setup stages in
    // firstFail ("<case> setup#N"); the 2026-12-19
    // renderware run left 13 cases at bare "setup"
    // with no way to tell claim resolution from
    // GOT-global/sink patching. Stage order:
    // 1 claims resolve, 2 orig base/ledger addr,
    // then real-callee/globals/overlap/GOT checks
    // in file order, last = sink GOT patching.
    char stageBuf[256];
    auto stage = [&](int n) -> const char* {
        std::snprintf(stageBuf, sizeof stageBuf,
                      "%s#%d", what, n);
        return stageBuf;
    };
    g_gdesc = gdesc;
    g_nGlob = nGlob;
    g_nClaim = nClaim;
    bool ok = nClaim > 0 && nClaim <= kMaxClaim &&
              nGlob <= kMaxGlob;
    for (int i = 0; i < nClaim && ok; ++i) {
        g_claimFn[0][i] = c.origFn(claims[i].mangled);
        g_claimFn[1][i] = c.revFn(claims[i].mangled);
        if (!g_claimFn[0][i] || !g_claimFn[1][i]) ok = false;
    }
    c.check(ok, stage(1));
    if (!ok) return false;
    g_base[0] = dsoBase(g_claimFn[0][0]);
    g_base[1] = dsoBase(g_claimFn[1][0]);
    g_base[2] = dsoBase(reinterpret_cast<void*>(&setup));
    ok = g_base[0] != 0 && g_base[1] != 0;
    for (int i = 0; i < nClaim && ok; ++i)
        if (reinterpret_cast<uintptr_t>(g_claimFn[0][i]) !=
            g_base[0] + claims[i].addr)
            ok = false;
    c.check(ok, stage(2));
    if (!ok) return false;
    // Callee direct-bl terklaim jalan asli: wajib ada di
    // kedua sisi, orig di alamat ledger persis.
    for (int i = 0; i < nReal && ok; ++i) {
        void* o = c.origFn(rdesc[i].mangled);
        void* r = c.revFn(rdesc[i].mangled);
        if (!o || !r ||
            reinterpret_cast<uintptr_t>(o) !=
                g_base[0] + rdesc[i].addr)
            ok = false;
    }
    c.check(ok, stage(3));
    if (!ok) return false;
    for (int i = 0; i < nGlob; ++i) {
        g_glob[0][i] =
            reinterpret_cast<void*>(g_base[0] + gdesc[i].addr);
        g_glob[1][i] = c.revNamedFn(gdesc[i].revName);
        if (!g_glob[1][i]) ok = false;
    }
    for (int side = 0; side < 2 && ok; ++side)
        for (int i = 0; i < nGlob; ++i)
            for (int j = i + 1; j < nGlob; ++j) {
                uintptr_t a =
                    reinterpret_cast<uintptr_t>(g_glob[side][i]);
                uintptr_t b =
                    reinterpret_cast<uintptr_t>(g_glob[side][j]);
                if (a < b + gdesc[j].size &&
                    b < a + gdesc[i].size)
                    ok = false;
            }
    c.check(ok, stage(4));
    if (!ok) return false;
    for (int i = 0; i < nGlob && ok; ++i) {
        int foundOrig = 0, foundRev = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0][0], gdesc[i].name)) {
            ++foundOrig;
            if (*slot != g_glob[0][i]) ok = false;
        }
        for (void** slot :
             findGotSlots(g_claimFn[1][0], gdesc[i].revName)) {
            ++foundRev;
            if (*slot != g_glob[1][i]) ok = false;
        }
        for (void** slot :
             findGotSlots(g_claimFn[1][0], gdesc[i].name)) {
            ++foundRev;
            if (*slot != g_glob[1][i]) ok = false;
        }
        if (foundOrig < 1 || foundRev < 1) ok = false;
    }
    c.check(ok, stage(5));
    if (!ok) return false;
    saved.save();
    for (int i = 0; i < nSink; ++i) {
        int found[2] = {0, 0};
        const std::string names[2] = {
            sdesc[i].name, std::string("rev_") + sdesc[i].name};
        for (int side = 0; side < 2; ++side) {
            for (const std::string& n : names) {
                for (void** slot : findGotSlots(
                         g_claimFn[side][0], n.c_str())) {
                    ++found[side];
                    if (side == 0) {
                        if (sdesc[i].origTarget) {
                            if (*slot !=
                                reinterpret_cast<void*>(
                                    g_base[0] +
                                    sdesc[i].origTarget))
                                ok = false;
                        } else if (!*slot) {
                            ok = false;
                        }
                    }
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(
                            slot, sdesc[i].recorder))
                        ok = false;
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) ok = false;
    }
    // Batch63 alias fortify: patch __<sink>_chk di sisi mana pun
    // yang punya slotnya (orig tidak punya, rev punya), hanya
    // untuk sink polos yang memang dideklarasikan case ini.
    {
        struct ChkAlias { const char* plain; void* rec; };
        const ChkAlias aliases[] = {
            {"strcpy", (void*)&rec_StrcpyChk},
            {"strncat", (void*)&rec_StrncatChk},
            {"memcpy", (void*)&rec_MemcpyMoveChk<kMemcpy>},
            {"memmove", (void*)&rec_MemcpyMoveChk<kMemmove>}};
        for (const ChkAlias& al : aliases) {
            bool declared = false;
            for (int i = 0; i < nSink; ++i)
                if (std::strcmp(sdesc[i].name, al.plain) == 0)
                    declared = true;
            if (!declared) continue;
            std::string chk =
                std::string("__") + al.plain + "_chk";
            for (int side = 0; side < 2; ++side) {
                for (void** slot : findGotSlots(
                         g_claimFn[side][0], chk.c_str())) {
                    bool dup = false;
                    for (auto& patch : s.patches)
                        if (patch.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, al.rec))
                        ok = false;
                }
            }
        }
    }
    c.check(ok, stage(6));
    return ok;
}

void seedAll(int side) {
    for (int i = 0; i < g_nGlob; ++i) {
        unsigned char* p = glob(side, i);
        for (size_t j = 0; j < g_gdesc[i].size; ++j)
            p[j] = (unsigned char)((j * 31 + i * 17 + 9) & 0xFF);
    }
    for (int i = 0; i < kNumFab; ++i)
        for (size_t j = 0; j < kFabSize; ++j)
            g_fab[side][i][j] =
                (unsigned char)((j * 13 + i * 41 + 5) & 0xFF);
}

// Batch63 diag: firstFail terpotong 511 char oleh hash snap
// sehingga sisi rev tidak pernah terbaca. stripSnap membuang
// g[... ]f[... ] dari pesan; snapDiff menamai indeks global/fab
// pertama yang hash-nya beda (state divergen, bukan arg sink).
std::string stripSnap(const std::string& s) {
    size_t a = s.find(",g[");
    if (a == std::string::npos) a = s.find(" g[");
    if (a == std::string::npos) return s;
    size_t b = s.rfind(']');
    std::string tail =
        (b != std::string::npos && b + 1 < s.size())
            ? s.substr(b + 1) : "";
    return s.substr(0, a) + tail;
}
std::string snapDiff(const std::string& x, const std::string& y) {
    auto hashes = [](const std::string& s, const char* tag) {
        std::vector<std::string> out;
        size_t a = s.find(tag);
        if (a == std::string::npos) return out;
        a += 2;
        size_t b = s.find(']', a);
        if (b == std::string::npos) return out;
        size_t p = a;
        while (p < b) {
            size_t q = s.find(',', p);
            if (q == std::string::npos || q > b) q = b;
            out.push_back(s.substr(p, q - p));
            p = q + 1;
        }
        return out;
    };
    const char* tags[2] = {"g[", "f["};
    for (int t = 0; t < 2; ++t) {
        auto hx = hashes(x, tags[t]), hy = hashes(y, tags[t]);
        size_t n = hx.size() < hy.size() ? hx.size() : hy.size();
        for (size_t i = 0; i < n; ++i)
            if (hx[i] != hy[i])
                return std::string(" snapdiff=") + tags[t][0] +
                       num((long long)i);
        if (hx.size() != hy.size())
            return std::string(" snapdiff=") + tags[t][0] +
                   num((long long)n) + "len";
    }
    return " snapdiff=none";
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        for (int i = 0; i < kNumSinks; ++i) g_count[i] = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_mutSink = -1;
        g_mutAt = 1;
        g_mutMode = 0;
        g_mutated = false;
        g_mutFn = nullptr;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string lo =
            i < logs[0].size() ? logs[0][i] : "<habis>";
        std::string lr =
            i < logs[1].size() ? logs[1][i] : "<habis>";
        std::string msg =
            std::string(what) + " log beda @" +
            num((long long)i) + " orig=" + stripSnap(lo) +
            " rev=" + stripSnap(lr) + snapDiff(lo, lr);
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            std::string line;
            for (const std::string& l : logs[0])
                if (l.find(w) != std::string::npos) {
                    line = stripSnap(l);
                    break;
                }
            if (line.size() > 160) line = line.substr(0, 160);
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w +
                            " @ " + line)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

// ------------------------------------------------------------ case 1
void runCheckError(dt::Ctx& c, const char* mangled,
                   uintptr_t addr) {
    const CDesc claims[] = {{mangled, addr}};
    const SDesc sd[] = {
        {"glGetError", (void*)&recI0<kGlGetError>, 0},
        {"_Z13OS_DebugBreakv", (void*)&recV0<kDebugBreak>,
         0x31B438}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 1, nullptr, 0, sd, 2,
               nullptr, 0, "b5rw checkerror setup"))
        return;
    auto call = [](const char* file, const char* fn, int line,
                   const char* label) {
        bool trapped = invokeTrap(0, [&](void* f) {
            reinterpret_cast<void (*)(const char*, const char*,
                                      int)>(f)(file, fn, line);
        });
        uintptr_t si =
            reinterpret_cast<uintptr_t>(g_trapAddr);
        uintptr_t base =
            reinterpret_cast<uintptr_t>(g_claimFn[g_side][0]);
        bool siInBody = trapped && si >= base && si < base + 0x20;
        out(std::string("call RQ_CheckError ") + label +
            " trap=" + num(trapped ? 1 : 0) +
            " siBadan=" + num(siInBody ? 1 : 0) + " " + snap());
        if (trapped && !siInBody) out("trap-gagal");
    };
    script(c,
           {"call RQ_CheckError nol trap=0",
            "glGetError[sink](ret=1280",
            "OS_DebugBreak[sink](",
            "call RQ_CheckError error trap=1 siBadan=1",
            "call RQ_CheckError null trap=0",
            "state glGetError=3 OS_DebugBreak=1"},
           {"trap-gagal", "asing"}, "b5rw checkerror dasar",
           [&](int side) {
               (void)side;
               setPre(kGlGetError, {0, 0x500, 0});
               call("f.cpp", "fn", 10, "nol");
               call("lain.cpp", "lain", -3, "error");
               call(nullptr, nullptr, 0, "null");
               dumpState();
           });
    // Mutasi fabrikasi di glGetError pertama + reentransi
    // klaim sama dari perekam OS_DebugBreak (preset
    // berikutnya 0: panggilan dalam return, luar trap).
    script(c,
           {"mutasi(mode=1)", "mutasi(mode=2)",
            "call RQ_CheckError dalam trap=0",
            "call RQ_CheckError luar trap=1 siBadan=1",
            "state glGetError=3 OS_DebugBreak=1"},
           {"trap-gagal", "asing"},
           "b5rw checkerror mutasi-reentransi",
           [&](int side) {
               setPre(kGlGetError, {0, 0x502, 0});
               setMutate(kGlGetError, 1, 1, [side](int) {
                   g_fab[side][0][0x40] ^= 0x5A;
               });
               call("f.cpp", "fn", 1, "awal");
               setMutate(kDebugBreak, 1, 2, [&](int) {
                   call("dalam.cpp", "dalam", 2, "dalam");
               });
               call("f.cpp", "fn", 3, "luar");
               dumpState();
           });
}

// ------------------------------------------------------------ case 2
void runBuildShader(dt::Ctx& c, const char* mangled,
                    uintptr_t addr) {
    const CDesc claims[] = {{mangled, addr}};
    const GDesc gd[] = {
        {"pixelShaders", 0x896170, 16, "rev_pixelShaders"},
        {"vertexShaders", 0x896180, 16, "rev_vertexShaders"},
        {"_ZN9ES2Shader12activeShaderE", 0x896190, 8,
         "rev__ZN9ES2Shader12activeShaderE"}};
    const SDesc sd[] = {
        {"glCreateProgram", (void*)&recI0<kGlCreateProgram>, 0},
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"glCreateShader", (void*)&recIU<kGlCreateShader>, 0},
        {"strlen", (void*)&rec_Strlen, 0},
        {"glShaderSource", (void*)&rec_GlShaderSource, 0},
        {"glCompileShader", (void*)&recVU<kGlCompileShader>, 0},
        {"glGetShaderiv",
         (void*)&rec_GlGetiv<kGlGetShaderiv>, 0},
        {"glGetShaderInfoLog",
         (void*)&rec_GlGetShaderInfoLog, 0},
        {"_Z11OS_DebugOutPKc", (void*)&rec_DebugOut, 0x31B418},
        {"strcpy", (void*)&rec_Strcpy, 0},
        {"strncat", (void*)&rec_Strncat, 0},
        {"strstr", (void*)&rec_Strstr, 0},
        {"free", (void*)&recVP<kFree>, 0},
        {"glAttachShader", (void*)&recVUU<kGlAttachShader>, 0},
        {"glBindAttribLocation",
         (void*)&rec_GlBindAttribLoc, 0},
        {"glLinkProgram", (void*)&recVU<kGlLinkProgram>, 0},
        {"glGetProgramiv",
         (void*)&rec_GlGetiv<kGlGetProgramiv>, 0},
        {"_Z14RQ_CheckThreadv", (void*)&recV0<kCheckThread>,
         0x267D58},
        {"glUseProgram", (void*)&recVU<kGlUseProgram>, 0},
        {"glGetUniformLocation",
         (void*)&rec_GlGetUniformLoc, 0},
        {"glUniform1i", (void*)&recVII<kGlUniform1i>, 0},
        {"malloc", (void*)&rec_Malloc, 0},
        {"memcpy", (void*)&rec_MemcpyMove<kMemcpy>, 0},
        {"memmove", (void*)&rec_MemcpyMove<kMemmove>, 0}};
    const RDesc rd[] = {
        {"_ZN9ES2Shader5BuildEPKcS1_", 0x261C60},
        {"_ZN9ES2Shader12CheckCompileEjjPKc", 0x2616A0},
        {"_ZN9ES2Shader22InitializeAfterCompileEv", 0x2617E4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 1, gd, 3, sd, 24, rd, 3,
               "b5rw buildshader setup"))
        return;
    // F0 shader (0x400 nol), F1 stream, F2 pixel, F3
    // vertex, F4/F5 data cache, F6 arena malloc.
    auto seed = [](int side, const char* pixel,
                   const char* vertex, uint32_t flags) {
        std::memset(fab(side, 0), 0, 0x400);
        std::memset(fab(side, 4), 0, 0x100);
        std::memset(fab(side, 5), 0, 0x100);
        std::strcpy((char*)fab(side, 2), pixel);
        std::strcpy((char*)fab(side, 3), vertex);
        fAt<void*>(side, 1, 0) = fab(side, 0);
        fAt<void*>(side, 1, 8) = fab(side, 2);
        fAt<void*>(side, 1, 0x10) = fab(side, 3);
        fAt<uint32_t>(side, 1, 0x18) = flags;
        for (int g = 0; g < 2; ++g) {
            gAt<uint32_t>(side, g, 0) = 16;
            gAt<uint32_t>(side, g, 4) = 0;
            gAt<void*>(side, g, 8) = fab(side, 4 + g);
        }
        gAt<void*>(side, 2, 0) = nullptr;
    };
    auto call = [](int side, const char* label) {
        char* p = (char*)fab(side, 1);
        bool trapped = invokeTrap(0, [&](void* f) {
            reinterpret_cast<void (*)(char**)>(f)(&p);
        });
        out(std::string("call rqBuildShader ") + label +
            " trap=" + num(trapped ? 1 : 0) +
            " pOff=" + num((long long)(p - (char*)fab(side, 1))) +
            " flags=" + num(fAt<uint32_t>(side, 0, 0x3F0)) +
            " " + snap());
    };
    auto presetsOk = []() {
        setPre(kGlCreateProgram, {77, 78});
        setPre(kGlCreateShader, {21, 22, 23, 24});
        setPre(kGlGetShaderiv, {1, 1, 1, 1});
        setPre(kGlGetProgramiv, {1, 1});
        setPre(kHashString, {111, 111, 222, 222, 333, 333,
                             444, 444});
        setPre(kGlGetUniformLoc,
               {5, -1, 10, 11, 12, 13, 14, 15, 16, 17, 18,
                19, 20, 21, 22, 99});
    };
    script(c,
           {"call rqBuildShader sukses trap=0 pOff=28 "
            "flags=4660",
            "free[sink](p=F2+0x0", "free[sink](p=F3+0x0",
            "glUniform1i[sink](a=5,b=0"},
           {"trap=1", "asing", "OS_DebugBreak"},
           "b5rw buildshader sukses", [&](int side) {
               seed(side, "void main(){gl_FragColor=vec4(1.0);}",
                    "void main(){gl_Position=vec4(0.0);}",
                    0x1234);
               presetsOk();
               call(side, "sukses");
               dumpState();
           });
    script(c,
           {"glGetShaderInfoLog[sink](a=21,b=512",
            "strstr[sink](a=\"/*ATBEGIN*/void f(){}/*ATEND*/"
            "void main(){}\"",
            "HashString[sink](s=\"/*ATBEGIN  void f(){}  "
            "ATEND*/void main(){}\"",
            "call rqBuildShader patch trap=0 pOff=28 "
            "flags=4661"},
           {"trap=1", "asing"}, "b5rw buildshader patch",
           [&](int side) {
               seed(side,
                    "/*ATBEGIN*/void f(){}/*ATEND*/void "
                    "main(){}",
                    "void main(){}", 0x1235);
               presetsOk();
               setPre(kGlGetShaderiv, {0, 1, 1});
               call(side, "patch");
               dumpState();
           });
    script(c,
           {"call rqBuildShader trap trap=1 pOff=28",
            "state glCreateProgram=2"},
           {"free[sink]", "asing"},
           "b5rw buildshader trap-gagal-dua-kali",
           [&](int side) {
               seed(side, "/*ATBEGIN*/x;/*ATEND*/y;", "v;",
                    0x1236);
               presetsOk();
               setPre(kGlGetShaderiv, {0, 0});
               call(side, "trap");
               dumpState();
           });
    // Vertex gagal sesudah pixel sukses; Build kedua
    // pixel kena cache (hash preset sama dengan entri).
    script(c,
           {"call rqBuildShader cache trap=0 pOff=28 "
            "flags=4663", "glCreateShader=3"},
           {"trap=1", "asing"}, "b5rw buildshader cache-hit",
           [&](int side) {
               seed(side, "/*ATBEGIN*/p;/*ATEND*/q;", "v;",
                    0x1237);
               presetsOk();
               setPre(kGlGetShaderiv, {1, 0, 1});
               setPre(kHashString,
                      {111, 111, 222, 111, 333, 333});
               call(side, "cache");
               dumpState();
           });
    script(c,
           {"OS_DebugOut[sink](s=\"void main(){}\"",
            "call rqBuildShader linkfail trap=0 pOff=28 "
            "flags=4664"},
           {"trap=1", "asing"}, "b5rw buildshader link-fail",
           [&](int side) {
               seed(side, "void main(){}", "void v(){}",
                    0x1238);
               presetsOk();
               setPre(kGlGetProgramiv, {0});
               call(side, "linkfail");
               dumpState();
           });
    // Mutasi source vertex di glCompileShader pertama:
    // hash/shader-source vertex sesudahnya wajib melihat
    // isi mutasi yang sama di kedua sisi.
    script(c,
           {"mutasi(mode=1)",
            "HashString[sink](s=\"mutasi();\"",
            "call rqBuildShader mutasi trap=0"},
           {"trap=1", "asing"}, "b5rw buildshader mutasi",
           [&](int side) {
               seed(side, "void main(){}", "void v(){}",
                    0x1239);
               presetsOk();
               setMutate(kGlCompileShader, 1, 1, [side](int) {
                   const char* m = "mutasi();";
                   for (int i = 0; m[i]; ++i)
                       fab(side, 3)[i] = (unsigned char)m[i];
                   fab(side, 3)[9] = 0;
               });
               call(side, "mutasi");
               dumpState();
           });
}

// ------------------------------------------------------------ case 3
void runRQTextureD0(dt::Ctx& c, const char* mangled,
                    uintptr_t addr) {
    const CDesc claims[] = {{mangled, addr}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 1, nullptr, 0, nullptr,
               0, nullptr, 0, "b5rw rqtexture-d0 setup"))
        return;
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        uint32_t word;
        std::memcpy(&word, g_claimFn[side][0], 4);
        if (word != 0xD4200020u) ok = false;
    }
    c.check(ok, "b5rw rqtexture-d0 opcode brk kedua sisi");
    if (!ok) return;
    void* vt[2] = {
        reinterpret_cast<void*>(g_base[0] + 0x822210),
        c.revNamedFn("rev__ZTV9RQTexture")};
    ok = vt[1] != nullptr;
    c.check(ok, "b5rw rqtexture-d0 vtable rev ada");
    if (!ok) return;
    for (int side = 0; side < 2 && ok; ++side) {
        void** slots = reinterpret_cast<void**>(
            static_cast<unsigned char*>(vt[side]) + 0x10);
        // Slot: D2, D0, SetAniso, SetWrap, SetMipMode,
        // UploadMip (pure), Select (pure).
        ok = slots[1] == g_claimFn[side][0] &&
             slots[0] != g_claimFn[side][0] &&
             slots[5] == slots[6] &&
             slots[5] != g_claimFn[side][0] &&
             slots[2] != slots[5] && slots[3] != slots[5] &&
             slots[4] != slots[5];
    }
    c.check(ok, "b5rw rqtexture-d0 bentuk vtable");
    if (!ok) return;
    auto call = [](void* obj, const char* label) {
        std::string before = snap();
        bool trapped = invokeTrap(0, [&](void* f) {
            reinterpret_cast<void (*)(void*)>(f)(obj);
        });
        bool siExact = trapped &&
                       g_trapAddr == g_claimFn[g_side][0];
        out(std::string("call RQTextureD0 ") + label +
            " trap=" + num(trapped ? 1 : 0) +
            " siFn=" + num(siExact ? 1 : 0) +
            " utuh=" + num(before == snap() ? 1 : 0) + " " +
            snap());
        if (!siExact) out("trap-gagal");
    };
    script(c,
           {"call RQTextureD0 obj trap=1 siFn=1 utuh=1",
            "call RQTextureD0 null trap=1 siFn=1 utuh=1",
            "state"},
           {"trap-gagal", "asing"}, "b5rw rqtexture-d0 dasar",
           [&](int side) {
               call(fab(side, 0), "obj");
               call(nullptr, "null");
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)",
            "call RQTextureD0 objB trap=1 siFn=1 utuh=1",
            "reentransi-luar", "reentransi-selesai"},
           {"trap-gagal", "asing"},
           "b5rw rqtexture-d0 mutasi-reentransi",
           [&](int side) {
               call(fab(side, 0), "objA");
               out("mutasi(mode=1)");
               g_fab[side][0][0x18] ^= 0x5A;
               bool savedFlag = g_inClaim;
               g_inClaim = true;
               out("reentransi-luar");
               call(fab(side, 0), "objB");
               out("reentransi-selesai inClaim=" +
                   num(g_inClaim ? 1 : 0));
               g_inClaim = savedFlag;
               dumpState();
           });
}

// ------------------------------------------------------------ case 4
void runTextureCompare(dt::Ctx& c, const char* mangled,
                       uintptr_t addr) {
    const CDesc claims[] = {{mangled, addr}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 1, nullptr, 0, nullptr,
               0, nullptr, 0, "b5rw texturecompare setup"))
        return;
    auto call = [](const void* a, const void* b,
                   const char* label) {
        int ret = -777;
        bool faulted = invokeFault(0, [&](void* f) {
            ret = reinterpret_cast<int (*)(const void*,
                                           const void*)>(f)(a, b);
        });
        uintptr_t si =
            reinterpret_cast<uintptr_t>(g_trapAddr);
        std::string siTag = !faulted ? "none"
                            : si == 0x8 ? "8"
                            : si == 0   ? "0"
                            : si == 0x1000 ? "4096"
                                           : "asing";
        out(std::string("call textureCompare ") + label +
            " fault=" + num(faulted ? 1 : 0) + " si=" + siTag +
            " ret=" + num(ret) + " " + snap());
        if (!faulted || siTag == "asing") out("fault-gagal");
    };
    script(c,
           {"call textureCompare valid fault=1 si=8 ret=-777",
            "call textureCompare a-null fault=1 si=0",
            "call textureCompare a-4096 fault=1 si=4096",
            "state"},
           {"fault-gagal", "asing"},
           "b5rw texturecompare dasar", [&](int side) {
               fAt<uint32_t>(side, 0, 0) = 1;
               fAt<uint32_t>(side, 1, 0) = 2;
               call(fab(side, 0), fab(side, 1), "valid");
               call(nullptr, fab(side, 1), "a-null");
               call(reinterpret_cast<const void*>(
                        (uintptr_t)0x1000),
                    fab(side, 1), "a-4096");
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)",
            "call textureCompare mutasi fault=1 si=8",
            "reentransi-luar", "reentransi-selesai"},
           {"fault-gagal", "asing"},
           "b5rw texturecompare mutasi-reentransi",
           [&](int side) {
               fAt<uint32_t>(side, 0, 0) = 0;
               fAt<uint32_t>(side, 1, 0) = 0;
               call(fab(side, 0), fab(side, 1), "awal");
               out("mutasi(mode=1)");
               fAt<uint32_t>(side, 0, 0) = 0xFFFFFFFFu;
               fAt<uint32_t>(side, 1, 0) = 7;
               bool savedFlag = g_inClaim;
               g_inClaim = true;
               out("reentransi-luar");
               call(fab(side, 0), fab(side, 1), "mutasi");
               out("reentransi-selesai inClaim=" +
                   num(g_inClaim ? 1 : 0));
               g_inClaim = savedFlag;
               dumpState();
           });
}

} // namespace batch5rw

DT_TEST(renderware, brw5_checkerror, "_Z13RQ_CheckErrorPKcS0_i") {
    batch5rw::runCheckError(c, "_Z13RQ_CheckErrorPKcS0_i",
                            0x261134);
}
DT_TEST(renderware, brw5_buildshader,
        "_Z24RQ_Command_rqBuildShaderRPc") {
    batch5rw::runBuildShader(c,
                             "_Z24RQ_Command_rqBuildShaderRPc",
                             0x262D08);
}
DT_TEST(renderware, brw5_rqtexture_d0, "_ZN9RQTextureD0Ev") {
    batch5rw::runRQTextureD0(c, "_ZN9RQTextureD0Ev", 0x26B2C4);
}
DT_TEST(renderware, brw5_texturecompare,
        "_Z14textureComparePKvS0_") {
    batch5rw::runTextureCompare(c, "_Z14textureComparePKvS0_",
                                0x286338);
}
