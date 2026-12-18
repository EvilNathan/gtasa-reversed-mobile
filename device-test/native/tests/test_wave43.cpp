// Differential A/B wave 43: upgrade parsial gelombang 13 --
// cluster shim file RenderWare es2bafsys.inl (9 simbol
// _rwES2f*). HEAD 26fda2a, verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi tier P ke kesembilan simbol ini ("shim OS_File:
// perlu file temp nyata + lastError global") dan wave24
// hanya mengambil rwES2fopen-nya (sudah diklaim di sana,
// tidak diambil ulang). Dengan file temp nyata saja badan
// shim tidak teramati penuh: argumen persis ke OS_File*
// (produk 32-bit size*nmemb yang terpotong, posisi hasil
// hitung fseek, bacaan 1-byte fgets), pemetaan error ->
// return, dan asimetri lastError (fread/fgets/fseek
// menulis, fwrite/fclose/fputs/fflush tidak, feof hanya
// membaca) semuanya bisa salah diam-diam di balik hasil
// file yang kebetulan sama. Upgrade gelombang ini: sink
// OS_File* diganti perekam model lewat slot GOT kelima
// impor internal (OS_FileClose/OS_FileRead/OS_FileWrite/
// OS_FileGetPosition/OS_FileSetPosition; panggilan PLT
// TERAMATI di source/game/Renderer/Es2BaFsys.cpp) di
// kedua DSO (pola wave37/38/40/41/42; slot rev
// "rev_<mangled>", fallback nama mangled polos). Dengan
// itu seluruh badan teramati: urutan+argumen panggilan
// sink persis, return per preset error, isi buffer,
// dan lastError lewat probe _rwES2feof (diklaim di
// case-nya sendiri) sesudah lastError di-set ke nilai
// dikenal lewat probe _rwES2fread berpreset error --
// storage _ZL9lastError tidak perlu di-seed langsung
// dan nilai awalnya tidak diasumsikan. Perilaku di
// seberang sink (OS_File* asli, file/storage sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim di
// sini; semantik perekam (preset error per panggilan,
// data sajian + posisi untuk bacaan, pola byte untuk
// bacaan sukses non-sajian, SetPosition sukses menggeser
// posisi preset) adalah definisi sink adapter,
// dinyatakan eksplisit, dan model-check per skrip
// memastikan kedua sisi yang sama-sama no-op / gagal
// seeding tidak lulus diam-diam.
//
// Alasan termurah sesudah wave42: fixture-nya hanya
// perekam GOT wave42 + stream sentinel + preset error,
// tanpa file temp, tanpa seeding global, tanpa infra
// baru, payoff 9 simbol sekaligus menutup sisa
// es2bafsys.inl yang belum diklaim. Pembanding yang
// ditolak: CdStream eecdstream_osw 10 (thread/state
// cdstream + sink OS_File yang sama tapi badan jauh
// lebih besar per simbol), EmuRenderTarget 14 dan
// barstate render-state (state GL/cache _ZL hidup,
// sink GL lebih banyak per simbol), OALSource/OALBuffer
// (context OpenAL hidup), InteriorShop/BreakObject/
// clouds/fluff 8-9 (dunia/render hidup, bukan sink
// tunggal yang bisa dipatch), CCheat kendaraan
// (tail-branch tanpa slot GOT, alasan wave39-42),
// NVEvent (nama storage slot rev belum terverifikasi,
// alasan wave37), RwIm2D/CFont (alasan wave32/33), sisa
// jpeg controller (checkpoint pipeline hidup, alasan
// wave39), deflate/trees zlib (layout DeflateState rev
// tak kompatibel ABI), png_image_* (pipeline
// simplified-API + longjmp), layer mpg123 + OpenAL
// capture/source-v (state decoder/context hidup),
// NvAPKInit/Size/Close (JNIEnv hidup / stub divergen,
// alasan wave41), dan RQ Draw*/SetVertexDescription/
// handler texture-target-shader/rqInit-Shutdown/
// SwapBuffers (alasan wave42).
//
// Klaim file ini: 9 simbol, 9 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// seluruh native/tests/*.cpp saat file ini ditulis:
// sisa belum-terklaim 1.925 nama unik / 1.963 baris),
// dipanggil literal di body case-nya pada cabang
// pembentuk badannya:
//   w43_es2_fclose  _rwES2fclose  0x27D348
//   w43_es2_fread   _rwES2fread   0x27D364
//   w43_es2_fwrite  _rwES2fwrite  0x27D3A8
//   w43_es2_fgets   _rwES2fgets   0x27D3E0
//   w43_es2_fputs   _rwES2fputs   0x27D484
//   w43_es2_feof    _rwES2feof    0x27D48C
//   w43_es2_fseek   _rwES2fseek   0x27D4A0
//   w43_es2_ftell   _rwES2ftell   0x27D4FC
//   w43_es2_fflush  _rwES2fflush  0x27D500
//
// Cakupan cabang:
// - fclose: preset error 0/1/2/3/-1 -> return 0/1/1/1/1
//   (1 = error, quirk), stream sentinel + nullptr
//   diteruskan persis, lastError utuh (probe feof
//   sesudah preset EOF).
// - fread: sukses (return nmemb, size sink = produk,
//   buffer pola perekam), error 1/2 (return 0, buffer
//   sentinel utuh, lastError = error via probe feof),
//   sukses membersihkan lastError EOF, produk 32-bit
//   terpotong (65537x65537 -> size 131073, return tetap
//   nmemb; 65536x65536 -> size 0; 0x80000000x1 -> size
//   -2147483648), size 0 / nmemb 0.
// - fwrite: cermin fread (termasuk produk terpotong +
//   byte data persis di log sink) plus asimetri
//   lastError TIDAK ditulis: sukses sesudah preset EOF
//   feof tetap 1, error sesudah preset sukses feof
//   tetap 0.
// - fgets: sajian byte perekam -- baris '\n' disimpan,
//   '\r' dibuang (termasuk "\r\n" dan '\r' ganda),
//   EOF di tengah baris (baris parsial dikembalikan,
//   lastError EOF), EOF kosong -> nullptr buffer utuh,
//   hanya '\r' lalu EOF -> nullptr, batas n=2, limit
//   persis sebelum '\n', n=1/0/-5 -> nullptr tanpa
//   bacaan sink sama sekali, error tengah baris preset
//   (baris parsial, lastError bukan EOF), sentinel di
//   luar terminator utuh, return == buffer / nullptr.
// - fputs/fflush: badan utuhnya memang no-op return 0
//   (8 byte); dibuktikan dengan perekam terpasang:
//   nol panggilan sink, return 0 untuk argumen
//   null/kosong/panjang + stream null/sentinel, dan
//   lastError utuh dua arah. Ini membuktikan quirk
//   fputs tidak pernah menulis, bukan klaim vakum.
// - feof: lastError di-set lewat probe fread berpreset
//   0/1/2/3/6/-1, feof = 1 hanya untuk 2, stream
//   diabaikan (sentinel A/B/null hasil sama), panggilan
//   berulang stabil.
// - fseek: whence 0 (tanpa GetPosition), whence 1
//   (GetPosition + offset, termasuk negatif), whence 2
//   dan whence lain (-1/99) diperlakukan seperti
//   SEEK_SET (quirk), error preset -> -1 + lastError,
//   sukses -> 0 + lastError bersih, posisi 32-bit
//   wrap (0x7fffffff + 2), offset long terpotong
//   (0x100000005 -> 5).
// - ftell: tail-call GetPosition, return persis preset
//   0/42/-1/INT32_MAX, stream null/sentinel diteruskan.
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / nama slot rev beda dari
// dua kandidat), setup gagal eksplisit: klaim tidak
// diturunkan ke bukti file-temp saja dan simbol tetap
// reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT kelima
// OS_File* di kedua DSO dan nama slot rev-nya belum
// terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat tools/gen_includes.py.
// Case yang lulus menaikkan tepat simbol daftarnya;
// tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave43 {

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexBytes(const unsigned char* p, size_t n) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        s += d[p[i] >> 4];
        s += d[p[i] & 15];
    }
    return s;
}
int countSink(const char* needle) {
    int n = 0;
    for (const auto& line : g_out)
        if (line.find(needle) != std::string::npos) ++n;
    return n;
}

// Stream sentinel: perekam hanya membaca identitasnya.
void* const kStreamA = reinterpret_cast<void*>(uintptr_t(0xA000));
void* const kStreamB = reinterpret_cast<void*>(uintptr_t(0xB000));
std::string streamTag(void* p) {
    if (!p) return "null";
    if (p == kStreamA) return "A";
    if (p == kStreamB) return "B";
    return "BADPTR";
}

// Preset sink (definisi di header file). OSFileError:
// 0 NoError, 1 FileNotFound, 2 EndOfFile, 3 UnknownError.
int g_closeErr = 0;
std::vector<int> g_readErrQ; // antrean; kosong = sajian/pola
int g_writeErr = 0;
int g_setErr = 0;
int g_pos = 0;
bool g_serve = false;
std::string g_data;
void resetRun() {
    g_out.clear();
    g_closeErr = 0;
    g_readErrQ.clear();
    g_writeErr = 0;
    g_setErr = 0;
    g_pos = 0;
    g_serve = false;
    g_data.clear();
}

// Perekam sink OS_File* (semantik di header file).
int recClose(void* file) {
    out("OS_FileClose(" + streamTag(file) + ")->" +
        num(g_closeErr));
    return g_closeErr;
}
int recRead(void* file, void* buf, int size) {
    std::string head = "OS_FileRead(" + streamTag(file) +
                       ",size=" + num(size) + ")->";
    if (!g_readErrQ.empty()) {
        int err = g_readErrQ.front();
        g_readErrQ.erase(g_readErrQ.begin());
        if (err != 0) {
            out(head + num(err));
            return err;
        }
        // err 0: lanjut ke sajian/pola di bawah.
    }
    if (g_serve) {
        if (size < 0) {
            out(head + "3");
            return 3;
        }
        long rem = (long)g_data.size() - g_pos;
        if (rem <= 0) {
            out(head + "2");
            return 2;
        }
        long n = size < rem ? size : rem;
        if (n > 0 && buf)
            std::memcpy(buf, g_data.data() + g_pos, (size_t)n);
        g_pos += (int)n;
        int err = n < size ? 2 : 0;
        out(head + num(err));
        return err;
    }
    // Non-sajian sukses: pola byte hanya untuk size kecil;
    // size besar/negatif hanya dicatat (batas sink adapter).
    if (buf && size > 0 && size <= 256) {
        auto* p = static_cast<unsigned char*>(buf);
        for (int i = 0; i < size; ++i)
            p[i] = (unsigned char)(i * 3 + 1);
    }
    out(head + "0");
    return 0;
}
int recWrite(void* file, const void* buf, int size) {
    std::string data = "null";
    if (buf && size > 0)
        data = hexBytes(static_cast<const unsigned char*>(buf),
                        size <= 64 ? (size_t)size : 64);
    else if (buf)
        data = "-";
    out("OS_FileWrite(" + streamTag(file) +
        ",size=" + num(size) + ",data=" + data + ")->" +
        num(g_writeErr));
    return g_writeErr;
}
int recGetPosition(void* file) {
    out("OS_FileGetPosition(" + streamTag(file) + ")->" +
        num(g_pos));
    return g_pos;
}
int recSetPosition(void* file, int pos) {
    out("OS_FileSetPosition(" + streamTag(file) +
        ",pos=" + num(pos) + ")->" + num(g_setErr));
    if (g_setErr == 0) g_pos = pos;
    return g_setErr;
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave41/42).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return nullptr;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel =
            reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* symName =
            reinterpret_cast<const char*>(strtab + s->st_name);
        if (std::strcmp(symName, name) == 0)
            return reinterpret_cast<void**>(base + rel->r_offset);
    }
    return nullptr;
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

using CloseFn = int (*)(void*);
using ReadFn = size_t (*)(void*, size_t, size_t, void*);
using WriteFn = size_t (*)(const void*, size_t, size_t, void*);
using GetsFn = char* (*)(char*, int, void*);
using PutsFn = int (*)(const char*, void*);
using EofFn = int (*)(void*);
using SeekFn = int (*)(void*, long, int);
using TellFn = int (*)(void*);
using FlushFn = int (*)(void*);

struct Fns {
    CloseFn close[2];
    ReadFn read[2];
    WriteFn write[2];
    GetsFn gets[2];
    PutsFn puts[2];
    EofFn eof[2];
    SeekFn seek[2];
    TellFn tell[2];
    FlushFn flush[2];
};

// Patch kelima slot OS_File* kedua DSO; anchor =
// _rwES2fread per sisi (setup, klaimnya di case
// w43_es2_fread). Nama slot orig = mangled OS_File*;
// rev = "rev_<mangled>", fallback mangled polos.
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_Z12_rwES2fclosePv", f.close[0], f.close[1]) ||
        !c.pair("_Z11_rwES2freadPvmmS_", f.read[0], f.read[1]) ||
        !c.pair("_Z12_rwES2fwritePKvmmPv", f.write[0],
                f.write[1]) ||
        !c.pair("_Z11_rwES2fgetsPciPv", f.gets[0], f.gets[1]) ||
        !c.pair("_Z11_rwES2fputsPKcPv", f.puts[0], f.puts[1]) ||
        !c.pair("_Z10_rwES2feofPv", f.eof[0], f.eof[1]) ||
        !c.pair("_Z11_rwES2fseekPvli", f.seek[0], f.seek[1]) ||
        !c.pair("_Z11_rwES2ftellPv", f.tell[0], f.tell[1]) ||
        !c.pair("_Z12_rwES2fflushPv", f.flush[0], f.flush[1]))
        return false;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_Z12OS_FileClosePv",
         reinterpret_cast<void*>(&recClose)},
        {"_Z11OS_FileReadPvS_i",
         reinterpret_cast<void*>(&recRead)},
        {"_Z12OS_FileWritePvPKvi",
         reinterpret_cast<void*>(&recWrite)},
        {"_Z18OS_FileGetPositionPv",
         reinterpret_cast<void*>(&recGetPosition)},
        {"_Z18OS_FileSetPositionPvi",
         reinterpret_cast<void*>(&recSetPosition)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void* anchor = reinterpret_cast<void*>(f.read[side]);
            void** slot = nullptr;
            if (side) {
                std::string revName =
                    std::string("rev_") + sink.mangled;
                slot = findGotSlot(anchor, revName.c_str());
                if (!slot) slot = findGotSlot(anchor, sink.mangled);
            } else {
                slot = findGotSlot(anchor, sink.mangled);
            }
            c.check(slot != nullptr,
                    (std::string("w43 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (!slot) {
                ok = false;
                continue;
            }
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, sink.fn)) ok = false;
        }
    }
    c.check(ok, "w43 GOT patch OS_File*");
    return ok;
}

// Set lastError sisi ini ke nilai dikenal lewat probe
// fread berpreset error (setup; log-nya ikut teramati).
void setLastError(Fns& f, int side, int err) {
    g_readErrQ = {err};
    unsigned char b[4] = {};
    size_t r = f.read[side](b, 1, 1, kStreamA);
    out("setLastError err=" + num(err) +
        " fread=" + num((long long)r));
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        resetRun();
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const char* w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

} // namespace wave43

// ------------------------------------------------------------- cases
DT_TEST(wave43, w43_es2_fclose, "_Z12_rwES2fclosePv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    for (int err : {0, 1, 2, 3, -1}) {
        script(c,
               {err == 0 ? "fclose=0" : "fclose=1",
                "OS_FileClose(A)"},
               "w43 es2_fclose err", [&](int side) {
                   g_closeErr = err;
                   out("fclose=" + num(f.close[side](kStreamA)));
               });
    }
    script(c, {"OS_FileClose(null)->0", "fclose=0"},
           "w43 es2_fclose null", [&](int side) {
               out("fclose=" + num(f.close[side](nullptr)));
           });
    // lastError utuh: preset EOF, fclose sukses, feof=1.
    script(c, {"fclose=0 feof=1"}, "w43 es2_fclose lastError",
           [&](int side) {
               setLastError(f, side, 2);
               int r = f.close[side](kStreamB);
               out("fclose=" + num(r) +
                   " feof=" + num(f.eof[side](kStreamB)));
           });
}

DT_TEST(wave43, w43_es2_fread, "_Z11_rwES2freadPvmmS_") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Sukses: return nmemb, size sink = produk, pola buffer.
    script(c, {"OS_FileRead(A,size=12)->0", "fread=3 buf="},
           "w43 es2_fread ok", [&](int side) {
               unsigned char buf[16];
               std::memset(buf, 0x5A, sizeof buf);
               size_t r = f.read[side](buf, 4, 3, kStreamA);
               out("fread=" + num((long long)r) + " buf=" +
                   hexBytes(buf, sizeof buf));
           });
    // Error: return 0, buffer sentinel utuh, lastError=err.
    for (int err : {1, 2, 3}) {
        script(c, {"fread=0", err == 2 ? "feof=1" : "feof=0"},
               "w43 es2_fread err", [&](int side) {
                   g_readErrQ = {err};
                   unsigned char buf[8];
                   std::memset(buf, 0x5A, sizeof buf);
                   size_t r = f.read[side](buf, 2, 4, kStreamA);
                   out("fread=" + num((long long)r) + " buf=" +
                       hexBytes(buf, sizeof buf) +
                       " feof=" + num(f.eof[side](kStreamA)));
               });
    }
    // Sukses membersihkan lastError EOF.
    script(c, {"fread=2 feof=0"}, "w43 es2_fread clear",
           [&](int side) {
               setLastError(f, side, 2);
               unsigned char buf[8] = {};
               size_t r = f.read[side](buf, 2, 2, kStreamA);
               out("fread=" + num((long long)r) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    // Produk 32-bit terpotong: 65537^2 mod 2^32 = 131073.
    script(c, {"OS_FileRead(A,size=131073)->0", "fread=65537"},
           "w43 es2_fread trunc", [&](int side) {
               unsigned char buf[8] = {};
               size_t r =
                   f.read[side](buf, 65537, 65537, kStreamA);
               out("fread=" + num((long long)r));
           });
    // Produk wrap ke 0 dan ke negatif.
    script(c, {"OS_FileRead(A,size=0)->0", "fread=65536"},
           "w43 es2_fread wrap0", [&](int side) {
               unsigned char buf[8] = {};
               size_t r =
                   f.read[side](buf, 65536, 65536, kStreamA);
               out("fread=" + num((long long)r));
           });
    script(c,
           {"OS_FileRead(A,size=-2147483648)->3", "fread=0"},
           "w43 es2_fread neg", [&](int side) {
               g_readErrQ = {3};
               unsigned char buf[8] = {};
               size_t r = f.read[side](
                   buf, size_t(0x80000000u), 1, kStreamA);
               out("fread=" + num((long long)r));
           });
    // size 0 / nmemb 0 tetap memanggil sink size 0.
    script(c, {"OS_FileRead(A,size=0)->0", "fread=5,0"},
           "w43 es2_fread zero", [&](int side) {
               unsigned char buf[8] = {};
               size_t a = f.read[side](buf, 0, 5, kStreamA);
               size_t b = f.read[side](buf, 7, 0, kStreamA);
               out("fread=" + num((long long)a) + "," +
                   num((long long)b));
           });
    // Sajian parsial: sink EOF, return 0, byte terisi.
    script(c, {"OS_FileRead(A,size=10)->2", "fread=0 feof=1"},
           "w43 es2_fread partial", [&](int side) {
               g_serve = true;
               g_data = "abc";
               unsigned char buf[16];
               std::memset(buf, 0x5A, sizeof buf);
               size_t r = f.read[side](buf, 10, 1, kStreamA);
               out("fread=" + num((long long)r) + " buf=" +
                   hexBytes(buf, 8) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
}

DT_TEST(wave43, w43_es2_fwrite, "_Z12_rwES2fwritePKvmmPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Sukses: return nmemb, data persis di log sink.
    script(c,
           {"OS_FileWrite(A,size=6,data=48656c6c6f21)->0",
            "fwrite=3"},
           "w43 es2_fwrite ok", [&](int side) {
               size_t r = f.write[side]("Hello!", 2, 3, kStreamA);
               out("fwrite=" + num((long long)r));
           });
    for (int err : {1, 2, 3}) {
        script(c, {"fwrite=0"}, "w43 es2_fwrite err",
               [&](int side) {
                   g_writeErr = err;
                   size_t r =
                       f.write[side]("Hello!", 2, 3, kStreamA);
                   out("fwrite=" + num((long long)r));
               });
    }
    // Asimetri: lastError TIDAK ditulis fwrite, dua arah.
    script(c, {"fwrite=3 feof=1"}, "w43 es2_fwrite keep-eof",
           [&](int side) {
               setLastError(f, side, 2);
               size_t r = f.write[side]("Hello!", 2, 3, kStreamA);
               out("fwrite=" + num((long long)r) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    script(c, {"fwrite=0 feof=0"}, "w43 es2_fwrite keep-ok",
           [&](int side) {
               setLastError(f, side, 0);
               g_writeErr = 2;
               size_t r = f.write[side]("Hello!", 2, 3, kStreamA);
               out("fwrite=" + num((long long)r) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    // Produk terpotong + nol, cermin fread.
    script(c, {"OS_FileWrite(A,size=131073", "fwrite=65537"},
           "w43 es2_fwrite trunc", [&](int side) {
               unsigned char buf[8] = {};
               size_t r =
                   f.write[side](buf, 65537, 65537, kStreamA);
               out("fwrite=" + num((long long)r));
           });
    script(c, {"OS_FileWrite(A,size=0", "fwrite=5,0"},
           "w43 es2_fwrite zero", [&](int side) {
               unsigned char buf[8] = {};
               size_t a = f.write[side](buf, 0, 5, kStreamA);
               size_t b = f.write[side](buf, 7, 0, kStreamA);
               out("fwrite=" + num((long long)a) + "," +
                   num((long long)b));
           });
    script(c, {"OS_FileWrite(null,size=3,data=616263)->0"},
           "w43 es2_fwrite null-stream", [&](int side) {
               size_t r = f.write[side]("abc", 3, 1, nullptr);
               out("fwrite=" + num((long long)r));
           });
}

DT_TEST(wave43, w43_es2_fgets, "_Z11_rwES2fgetsPciPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](const char* what, const std::string& data,
                   int n, std::initializer_list<const char*> want,
                   std::vector<int> errQ = {}) {
        script(c, want, what, [&](int side) {
            // lastError dikenal dulu (reads di bawah termasuk
            // bacaan probe ini); nilai awal tak diasumsikan.
            setLastError(f, side, 0);
            g_serve = true;
            g_data = data;
            g_readErrQ = errQ;
            char buf[32];
            std::memset(buf, 0x5A, sizeof buf);
            char* r = f.gets[side](buf, n, kStreamA);
            out(std::string("fgets=") +
                (r == buf ? "buf" : r ? "BADPTR" : "null") +
                " hex=" +
                hexBytes(reinterpret_cast<unsigned char*>(buf),
                         16) +
                " reads=" + num(countSink("OS_FileRead")) +
                " feof=" + num(f.eof[side](kStreamA)));
        });
    };
    // Baris normal: '\n' disimpan, 4 bacaan 1-byte.
    run("w43 es2_fgets line", "abc\ndef", 16,
        {"fgets=buf hex=6162630a00", "reads=5 feof=0"});
    // '\r' dibuang: CRLF dan '\r' ganda.
    run("w43 es2_fgets crlf", "ab\r\ncd", 16,
        {"fgets=buf hex=61620a00", "reads=5"});
    run("w43 es2_fgets cr-cr", "a\r\rb\n", 16,
        {"fgets=buf hex=61620a00", "reads=6"});
    // EOF tengah baris: parsial + lastError EOF.
    run("w43 es2_fgets eof-partial", "abc", 16,
        {"fgets=buf hex=61626300", "reads=5 feof=1"});
    // EOF kosong / hanya '\r': nullptr, buffer utuh.
    run("w43 es2_fgets eof-empty", "", 16,
        {"fgets=null hex=5a5a5a5a", "reads=2 feof=1"});
    run("w43 es2_fgets cr-eof", "\r", 16,
        {"fgets=null hex=5a5a5a5a", "reads=3 feof=1"});
    // Batas n: n=2 satu char; limit persis sebelum '\n'.
    run("w43 es2_fgets n2", "abcd\n", 2,
        {"fgets=buf hex=6100", "reads=2"});
    run("w43 es2_fgets limit", "abcd\n", 5,
        {"fgets=buf hex=6162636400", "reads=5"});
    // n<2: nullptr tanpa bacaan sink.
    for (int n : {1, 0, -5}) {
        run("w43 es2_fgets small-n", "abc\n", n,
            {"fgets=null hex=5a5a5a5a", "reads=1"});
    }
    // Error tengah baris preset: parsial, bukan EOF.
    run("w43 es2_fgets mid-err", "abcdef", 16,
        {"fgets=buf hex=616200", "reads=4 feof=0"},
        {0, 0, 3});
    // Baris tepat '\n' saja.
    run("w43 es2_fgets just-nl", "\nxyz", 16,
        {"fgets=buf hex=0a00", "reads=2"});
}

DT_TEST(wave43, w43_es2_fputs, "_Z11_rwES2fputsPKcPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // No-op terbukti perekam: nol sink, lastError utuh.
    script(c, {"fputs=0,0,0 writes=0 feof=1"},
           "w43 es2_fputs noop", [&](int side) {
               setLastError(f, side, 2);
               int a = f.puts[side]("hello\n", kStreamA);
               int b = f.puts[side]("", kStreamB);
               int d = f.puts[side](nullptr, nullptr);
               out("fputs=" + num(a) + "," + num(b) + "," +
                   num(d) + " writes=" +
                   num(countSink("OS_FileWrite")) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    script(c, {"fputs=0 writes=0 feof=0"},
           "w43 es2_fputs keep-ok", [&](int side) {
               setLastError(f, side, 0);
               std::string big(500, 'x');
               int a = f.puts[side](big.c_str(), kStreamA);
               out("fputs=" + num(a) + " writes=" +
                   num(countSink("OS_FileWrite")) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
}

DT_TEST(wave43, w43_es2_feof, "_Z10_rwES2feofPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    for (int err : {0, 1, 2, 3, 6, -1}) {
        script(c, {err == 2 ? "feof=1,1,1,1" : "feof=0,0,0,0"},
               "w43 es2_feof err", [&](int side) {
                   setLastError(f, side, err);
                   // Stream diabaikan; berulang stabil.
                   out("feof=" + num(f.eof[side](kStreamA)) +
                       "," + num(f.eof[side](kStreamB)) + "," +
                       num(f.eof[side](nullptr)) + "," +
                       num(f.eof[side](kStreamA)));
               });
    }
    // Transisi lewat probe fread sukses sesudah EOF.
    script(c, {"feof=1,0"}, "w43 es2_feof transition",
           [&](int side) {
               setLastError(f, side, 2);
               int a = f.eof[side](kStreamA);
               setLastError(f, side, 0);
               int b = f.eof[side](kStreamA);
               out("feof=" + num(a) + "," + num(b));
           });
}

DT_TEST(wave43, w43_es2_fseek, "_Z11_rwES2fseekPvli") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // SEEK_SET: tanpa GetPosition.
    script(c,
           {"OS_FileSetPosition(A,pos=100)->0", "fseek=0 gets=0"},
           "w43 es2_fseek set", [&](int side) {
               g_pos = 50;
               int r = f.seek[side](kStreamA, 100, 0);
               out("fseek=" + num(r) + " gets=" +
                   num(countSink("OS_FileGetPosition")));
           });
    // SEEK_CUR: GetPosition + offset (positif/negatif).
    script(c,
           {"OS_FileGetPosition(A)->50",
            "OS_FileSetPosition(A,pos=30)->0", "fseek=0"},
           "w43 es2_fseek cur-neg", [&](int side) {
               g_pos = 50;
               int r = f.seek[side](kStreamA, -20, 1);
               out("fseek=" + num(r));
           });
    script(c, {"OS_FileSetPosition(A,pos=57)->0", "fseek=0"},
           "w43 es2_fseek cur-pos", [&](int side) {
               g_pos = 50;
               int r = f.seek[side](kStreamA, 7, 1);
               out("fseek=" + num(r));
           });
    // SEEK_END + whence lain = SEEK_SET (quirk).
    for (int whence : {2, -1, 99}) {
        script(c,
               {"OS_FileSetPosition(A,pos=10)->0",
                "fseek=0 gets=0"},
               "w43 es2_fseek end-quirk", [&](int side) {
                   g_pos = 50;
                   int r = f.seek[side](kStreamA, 10, whence);
                   out("fseek=" + num(r) + " gets=" +
                       num(countSink("OS_FileGetPosition")));
               });
    }
    // Error preset -> -1 + lastError; sukses -> bersih.
    script(c, {"fseek=-1 feof=1"}, "w43 es2_fseek err",
           [&](int side) {
               g_setErr = 2;
               int r = f.seek[side](kStreamA, 10, 0);
               out("fseek=" + num(r) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    script(c, {"fseek=0 feof=0"}, "w43 es2_fseek clear",
           [&](int side) {
               setLastError(f, side, 2);
               int r = f.seek[side](kStreamA, 10, 0);
               out("fseek=" + num(r) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    // Posisi 32-bit wrap + offset long terpotong.
    script(c,
           {"OS_FileSetPosition(A,pos=-2147483647)->0",
            "fseek=0"},
           "w43 es2_fseek wrap", [&](int side) {
               g_pos = 2147483647;
               int r = f.seek[side](kStreamA, 2, 1);
               out("fseek=" + num(r));
           });
    script(c, {"OS_FileSetPosition(A,pos=5)->0", "fseek=0"},
           "w43 es2_fseek trunc", [&](int side) {
               int r = f.seek[side](kStreamA, 0x100000005L, 0);
               out("fseek=" + num(r));
           });
    script(c, {"OS_FileSetPosition(null,pos=-3)->0"},
           "w43 es2_fseek null", [&](int side) {
               int r = f.seek[side](nullptr, -3, 0);
               out("fseek=" + num(r));
           });
}

DT_TEST(wave43, w43_es2_ftell, "_Z11_rwES2ftellPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    for (int pos : {0, 42, -1, 2147483647}) {
        script(c, {"OS_FileGetPosition(A)", "ftell="},
               "w43 es2_ftell pos", [&](int side) {
                   g_pos = pos;
                   out("ftell=" + num(f.tell[side](kStreamA)));
               });
    }
    script(c, {"OS_FileGetPosition(null)->7", "ftell=7"},
           "w43 es2_ftell null", [&](int side) {
               g_pos = 7;
               out("ftell=" + num(f.tell[side](nullptr)));
           });
    // Posisi bergerak sesudah fseek probe (setup bersama).
    script(c, {"ftell=50,30"}, "w43 es2_ftell after-seek",
           [&](int side) {
               g_pos = 50;
               int a = f.tell[side](kStreamA);
               f.seek[side](kStreamA, -20, 1);
               int b = f.tell[side](kStreamA);
               out("ftell=" + num(a) + "," + num(b));
           });
}

DT_TEST(wave43, w43_es2_fflush, "_Z12_rwES2fflushPv") {
    using namespace wave43;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"fflush=0,0,0 sinks=0 feof=1"},
           "w43 es2_fflush noop", [&](int side) {
               setLastError(f, side, 2);
               int before = (int)g_out.size();
               int a = f.flush[side](kStreamA);
               int b = f.flush[side](kStreamB);
               int d = f.flush[side](nullptr);
               out("fflush=" + num(a) + "," + num(b) + "," +
                   num(d) + " sinks=" +
                   num((long long)g_out.size() - before) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
    script(c, {"fflush=0 sinks=0 feof=0"},
           "w43 es2_fflush keep-ok", [&](int side) {
               setLastError(f, side, 0);
               int before = (int)g_out.size();
               int a = f.flush[side](kStreamA);
               out("fflush=" + num(a) + " sinks=" +
                   num((long long)g_out.size() - before) +
                   " feof=" + num(f.eof[side](kStreamA)));
           });
}
