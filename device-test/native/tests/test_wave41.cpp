// Differential A/B wave 41: upgrade parsial gelombang 11 --
// cluster nv_file/nv_apk_file L29 (NvF* 8 + NvAPK* 7 = 15
// simbol). HEAD 5d1bb21, verified 12.636/18.265.
//
// Asal parsial: proposals/library2/04-nv-libs.md memberi
// tier Parsial ke kedelapan NvF* ("cabang FILE* via
// tmpfile; cabang AAsset/APK tidak") dan risiko 5-nya
// menyatakan "AAsset tidak bisa difake ... 8 fungsi
// NvAPK + cabang asset NvF* tetap tak teruji tanpa
// AssetManager dari APK asli". Draft cabang FILE*-nya
// memang ada tapi tidak pernah diklaim
// (dropped_w20_nv_file_filebranch di test_wave20.cpp):
// separuh badan tiap NvF* (dispatch type!=1 ke
// AAsset_*) dan seluruh badan NvAPK* tidak teramati,
// jadi badan yang salah dispatch / salah clamp / salah
// urutan panggilan AAsset akan lulus diam-diam.
// Upgrade gelombang ini: sink AAsset diganti perekam
// model lewat slot GOT keenam impor libandroid
// (AAssetManager_open/AAsset_close/AAsset_read/
// AAsset_getLength/AAsset_getRemainingLength/
// AAsset_seek) di kedua DSO (pola wave37/38/40).
// Dengan itu kedua cabang NvF* teramati penuh: cabang
// FILE* lewat tmpfile/pipe per sisi (return, buffer,
// posisi, feof, fd tertutup sesudah NvFClose), cabang
// AAsset lewat log perekam persis (urutan
// getLength/getRemainingLength/read/seek/close,
// argumen count hasil clamp 32-bit assetClamp, offset/
// whence, nama+mode AAssetManager_open) ditambah
// return/buffer/posisi fake-asset. Perilaku di seberang
// sink (isi APK asli, AAsset libandroid sungguhan)
// bukan badan fungsi-fungsi ini dan tidak diklaim di
// sini; semantik fake-asset (read=min(count,sisa),
// seek clamp ke [0,len], whence tak dikenal -> -1,
// preset read/seek gagal) adalah definisi sink
// adapter, dinyatakan eksplisit, dan model-check per
// skrip memastikan kedua sisi yang sama-sama no-op /
// gagal seeding tidak lulus diam-diam.
//
// Alasan termurah sesudah wave40: fixture-nya tmpfile
// wave20/39 + GOT-patch wave37/38/40, tanpa infra
// baru, payoff 15 simbol sekaligus menutup sisa
// nv_file/nv_apk_file yang bisa diklaim. Pembanding
// yang ditolak: NvAPKInit (butuh JNIEnv hidup +
// AAssetManager_fromJava + seeding assetsFiles orig
// _ZL; badan parsing assetfile-nya tidak teramati
// tanpa itu), NvAPKSize/NvAPKClose (stub 4-byte bare
// ret divergen dari reversed yang memanggil AAsset_*,
// sudah dibuang wave20/21/23 -- mengklaimnya di sini
// akan mengunci divergensi, bukan membuktikan badan),
// CCheat kendaraan (tail-branch tanpa slot GOT, alasan
// wave39/40), NVEvent (nama storage slot rev belum
// terverifikasi, alasan wave37), RwIm2D/CFont (alasan
// wave32/33), sisa jpeg controller (checkpoint
// pipeline hidup, alasan wave39), deflate/trees zlib
// (layout DeflateState rev tak kompatibel ABI),
// png_image_read_*/png_image_write_* (pipeline
// simplified-API + longjmp), layer1/2/3 mpg123 +
// OpenAL capture/source-v (state decoder/context
// hidup, jauh lebih mahal per simbol).
//
// Klaim file ini: 15 simbol, 15 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// seluruh native/tests/*.cpp saat file ini ditulis:
// sisa belum-terklaim 1.964 nama unik / 2.002 baris),
// dipanggil literal di body case-nya pada cabang
// pembentuk badannya:
//   w41_nvf_close    NvFClose    0x31C154
//   w41_nvf_tell     NvFTell     0x31C3E4
//   w41_nvf_read     NvFRead     0x31C434
//   w41_nvf_eof      NvFEOF      0x31C4E8
//   w41_nvf_size     NvFSize     0x31C790
//   w41_nvf_seek     NvFSeek     0x31C814
//   w41_nvf_getc     NvFGetc     0x32B0D4
//   w41_nvf_gets     NvFGets     0x32B110
//   w41_nvapk_open   NvAPKOpen   0x327598
//   w41_nvapk_read   NvAPKRead   0x327618
//   w41_nvapk_getc   NvAPKGetc   0x327714
//   w41_nvapk_gets   NvAPKGets   0x32773C
//   w41_nvapk_eof    NvAPKEOF    0x327808
//   w41_nvapk_seek   NvAPKSeek   0x327848
//   w41_nvapk_tell   NvAPKTell   0x327864
//
// Cakupan cabang:
// - Dispatch type: 1 = FILE*, 0/2/-1 = AAsset (dirotasi
//   antar skrip; type selain 1 persis yang diuji,
//   bukan hanya 0).
// - NvFClose: FILE* dari pipe (fd terbukti tertutup
//   EBADF sesudahnya), AAsset type 0/2/-1 (log
//   AAsset_close id persis, sekali). free(NvFile)
//   sendiri tidak teramati langsung dan tidak diklaim
//   terbukti terpisah dari dispatch-nya.
// - NvFTell/NvAPKTell: posisi awal/tengah/akhir/kosong;
//   asset = getLength-getRemainingLength (urutan log).
// - NvFRead/NvAPKRead: FILE fread utuh/sebagian elemen/
//   size 0/count 0/melewati EOF; asset clamp
//   min((int32)(size*count), sisa) termasuk pembagian
//   truncating read/size, size 0 (pembagi 1), produk
//   overflow 32-bit (0x40000000 x 8 -> want 0), dan
//   AAsset_read gagal -1 -> return (size_t)-1/size.
// - NvFEOF/NvAPKEOF: sebelum/tepat di/sesudah ujung
//   (FILE feof baru menyala sesudah baca melewati
//   ujung; asset pos>=len termasuk asset kosong).
// - NvFSize: FILE ukuran + posisi dipertahankan
//   (termasuk posisi di luar EOF), file kosong; asset
//   hanya AAsset_getLength.
// - NvFSeek/NvAPKSeek: SET/CUR/END, negatif gagal,
//   whence tak dikenal, melewati ujung (asset: clamp
//   sink; FILE: posisi di luar EOF sah), pemetaan
//   AAsset_seek -1 -> -1 dan sukses -> 0 (bukan posisi
//   mentah), preset seek gagal.
// - NvFGetc/NvAPKGetc: byte biasa, 0x00, 0xFF (nilai
//   unsigned), byte terakhir; FILE EOF -> -1. Asset
//   EOF SENGAJA tidak dipanggil: return-nya byte stack
//   tak terinisialisasi di orig (quirk TERAMATI di
//   source L29; rev menginisialisasi 0), jadi nilai
//   itu bukan perilaku badan yang terdefinisi untuk
//   dibandingkan -- mengklaimnya akan menguji isi
//   stack, bukan fungsi. Cabang dispatch+read-nya
//   tetap teramati lewat byte sah.
// - NvFGets/NvAPKGets: baris utuh, tanpa newline di
//   ujung, n memotong di tengah baris, n=1 (hanya
//   NUL), n<=0 asset (hanya NUL, return s, tanpa
//   read), asset kosong (return s bukan nullptr,
//   quirk TERAMATI), FILE EOF -> nullptr, sisa buffer
//   sentinel utuh. Log asset membuktikan loop
//   EOF+read-1-byte per karakter.
// - NvAPKOpen: nama diteruskan persis (polos, path,
//   huruf besar, kosong), mode 0, return preset
//   asset/null diteruskan apa adanya. Asumsi
//   dinyatakan: s_manager kedua sisi nullptr dan
//   assetsFiles orig kosong di harness (canonical-
//   AssetName = identitas); log perekam mencatat
//   mgr=null/nonnull + nama persis, jadi bila asumsi
//   salah case gagal eksplisit, bukan lulus diam-diam.
//
// Kalau slot GOT AAsset_* mana pun tidak ada di salah
// satu DSO (panggilan BL langsung / impor tak ada),
// setup gagal eksplisit: klaim tidak diturunkan ke
// cabang FILE* saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT keenam impor
// AAsset_* di kedua DSO belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan
// tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <initializer_list>
#include <memory>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave41 {

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ---------------------------------------------------- outcome + fake
// Satu log gabungan per run sisi: baris perekam AAsset
// dan baris hasil skrip berselang-seling sesuai urutan
// panggilan, jadi urutan dispatch ikut teramati.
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
std::string esc(const std::string& s) {
    std::string r;
    for (unsigned char ch : s) {
        if (ch >= 0x20 && ch < 0x7f && ch != '\\')
            r += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            r += buf;
        }
    }
    return r;
}

struct FakeAsset {
    int id = 0;
    std::string data;
    long pos = 0;
    int closed = 0;
};
std::vector<std::unique_ptr<FakeAsset>> g_assets;
void* g_openReturn = nullptr; // preset AAssetManager_open
bool g_readFail = false;      // preset AAsset_read -> -1
bool g_seekFail = false;      // preset AAsset_seek -> -1

FakeAsset* makeAsset(const std::string& data, long pos = 0) {
    auto a = std::make_unique<FakeAsset>();
    a->id = (int)g_assets.size() + 1;
    a->data = data;
    a->pos = pos;
    g_assets.push_back(std::move(a));
    return g_assets.back().get();
}
FakeAsset* findAsset(void* p) {
    for (auto& a : g_assets)
        if (a.get() == p) return a.get();
    return nullptr;
}
std::string assetTag(void* p) {
    FakeAsset* a = findAsset(p);
    return a ? "id=" + num(a->id) : std::string("BADPTR");
}
void resetRun() {
    g_out.clear();
    g_assets.clear();
    g_openReturn = nullptr;
    g_readFail = false;
    g_seekFail = false;
}

// Perekam sink AAsset (semantik di header file).
void* recManagerOpen(void* mgr, const char* name, int mode) {
    out("AAssetManager_open mgr=" +
        std::string(mgr ? "nonnull" : "null") + " name=" +
        esc(name ? name : "(null)") + " mode=" + num(mode) +
        " -> " + (g_openReturn ? assetTag(g_openReturn)
                                : std::string("null")));
    return g_openReturn;
}
void recClose(void* a) {
    FakeAsset* fa = findAsset(a);
    if (fa) ++fa->closed;
    out("AAsset_close " + assetTag(a));
}
int recRead(void* a, void* buf, size_t count) {
    FakeAsset* fa = findAsset(a);
    if (!fa) {
        out("AAsset_read BADPTR count=" + num((long long)count));
        return -1;
    }
    if (g_readFail) {
        out("AAsset_read " + assetTag(a) +
            " count=" + num((long long)count) + " -> -1");
        return -1;
    }
    long rem = (long)fa->data.size() - fa->pos;
    if (rem < 0) rem = 0;
    size_t n = count < (size_t)rem ? count : (size_t)rem;
    if (n) std::memcpy(buf, fa->data.data() + fa->pos, n);
    fa->pos += (long)n;
    out("AAsset_read " + assetTag(a) +
        " count=" + num((long long)count) + " -> " + num((long long)n));
    return (int)n;
}
long recGetLength(void* a) {
    FakeAsset* fa = findAsset(a);
    long v = fa ? (long)fa->data.size() : -1;
    out("AAsset_getLength " + assetTag(a) + " -> " + num(v));
    return v;
}
long recGetRemaining(void* a) {
    FakeAsset* fa = findAsset(a);
    long v = fa ? (long)fa->data.size() - fa->pos : -1;
    out("AAsset_getRemainingLength " + assetTag(a) + " -> " + num(v));
    return v;
}
long recSeek(void* a, long off, int whence) {
    FakeAsset* fa = findAsset(a);
    long v = -1;
    if (fa && !g_seekFail) {
        long base = whence == SEEK_SET   ? 0
                    : whence == SEEK_CUR ? fa->pos
                    : whence == SEEK_END ? (long)fa->data.size()
                                         : -1;
        if (base >= 0) {
            long np = base + off;
            if (np >= 0) {
                if (np > (long)fa->data.size())
                    np = (long)fa->data.size(); // clamp sink
                fa->pos = np;
                v = np;
            }
        }
    }
    out("AAsset_seek " + assetTag(a) + " off=" + num(off) +
        " whence=" + num(whence) + " -> " + num(v));
    return v;
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave37/38/40).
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

// Patch keenam slot AAsset_* kedua DSO; anchor = NvFRead
// per sisi (setup, klaimnya di case w41_nvf_read).
bool setup(dt::Ctx& c, Sides& s) {
    using ReadFn = size_t (*)(void*, size_t, size_t, void*);
    ReadFn anchor[2];
    if (!c.pair("_Z7NvFReadPvmmS_", anchor[0], anchor[1]))
        return false;
    struct Sink {
        const char* name;
        void* fn;
    };
    const Sink sinks[] = {
        {"AAssetManager_open",
         reinterpret_cast<void*>(&recManagerOpen)},
        {"AAsset_close", reinterpret_cast<void*>(&recClose)},
        {"AAsset_read", reinterpret_cast<void*>(&recRead)},
        {"AAsset_getLength",
         reinterpret_cast<void*>(&recGetLength)},
        {"AAsset_getRemainingLength",
         reinterpret_cast<void*>(&recGetRemaining)},
        {"AAsset_seek", reinterpret_cast<void*>(&recSeek)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void** slot = findGotSlot(
                reinterpret_cast<void*>(anchor[side]), sink.name);
            c.check(slot != nullptr,
                    (std::string("w41 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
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
    c.check(ok, "w41 GOT patch AAsset_*");
    return ok;
}

// ------------------------------------------------------------ fixture
// Layout NvFile TERAMATI L29NvFileLog.h: type +0x0,
// pad +0x4, handle +0x8, ukuran 0x10.
struct NvFile {
    int type;
    int pad;
    void* handle;
};
NvFile* makeNvFile(int type, void* handle) {
    auto* f = static_cast<NvFile*>(std::malloc(sizeof(NvFile)));
    f->type = type;
    f->pad = 0x5a5a5a5a;
    f->handle = handle;
    return f;
}
std::FILE* makeTmp(const std::string& data, long pos = 0) {
    std::FILE* fp = std::tmpfile();
    if (!fp) return nullptr;
    if (!data.empty())
        std::fwrite(data.data(), 1, data.size(), fp);
    std::fseek(fp, pos, SEEK_SET);
    return fp;
}
const std::string kData = "0123456789ABCDEF\nsecond line\nthird";
const std::string kBin =
    std::string("A\0\xff\x80Z", 5) + std::string("\x01\x02", 2);

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& f) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        resetRun();
        f(side);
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

using CloseFn = void (*)(void*);
using TellFn = long (*)(void*);
using ReadFn = size_t (*)(void*, size_t, size_t, void*);
using EofFn = int (*)(void*);
using SizeFn = long (*)(void*);
using SeekFn = long (*)(void*, long, int);
using GetcFn = int (*)(void*);
using GetsFn = char* (*)(char*, int, void*);
using OpenFn = void* (*)(const char*);

} // namespace wave41

// ------------------------------------------------------------- cases
DT_TEST(wave41, w41_nvf_close, "_Z8NvFClosePv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    CloseFn fn[2];
    PAIR("_Z8NvFClosePv", fn[0], fn[1]);

    // Cabang FILE*: pipe fd terbukti tertutup.
    script(c, {"close file fdclosed=1"}, "w41 nvf_close file",
           [&](int side) {
               int fds[2];
               if (pipe(fds) != 0) {
                   out("pipe gagal");
                   return;
               }
               std::FILE* fp = fdopen(fds[0], "r");
               fn[side](makeNvFile(1, fp));
               errno = 0;
               int r = fcntl(fds[0], F_GETFD);
               out("close file fdclosed=" +
                   num(r == -1 && errno == EBADF ? 1 : 0));
               close(fds[1]);
           });
    // Cabang AAsset type 0/2/-1: log close persis sekali.
    for (int type : {0, 2, -1}) {
        script(c, {"AAsset_close id=1", "closed=1"},
               "w41 nvf_close asset", [&](int side) {
                   FakeAsset* a = makeAsset(kData);
                   fn[side](makeNvFile(type, a));
                   out("type=" + num(type) +
                       " closed=" + num(a->closed));
               });
    }
}

DT_TEST(wave41, w41_nvf_tell, "_Z7NvFTellPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    TellFn fn[2];
    PAIR("_Z7NvFTellPv", fn[0], fn[1]);

    script(c, {"tell file=0,7,34"}, "w41 nvf_tell file",
           [&](int side) {
               std::FILE* fp = makeTmp(kData);
               NvFile* f = makeNvFile(1, fp);
               std::string r = "tell file=" + num(fn[side](f));
               std::fseek(fp, 7, SEEK_SET);
               r += "," + num(fn[side](f));
               std::fseek(fp, 0, SEEK_END);
               r += "," + num(fn[side](f));
               out(r);
               std::fclose(fp);
               std::free(f);
           });
    script(c,
           {"AAsset_getLength id=1 -> 34",
            "AAsset_getRemainingLength id=1 -> 27",
            "tell asset=0,7,34"},
           "w41 nvf_tell asset", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               std::string r = "tell asset=" + num(fn[side](f));
               a->pos = 7;
               r += "," + num(fn[side](f));
               a->pos = 34;
               r += "," + num(fn[side](f));
               out(r);
               std::free(f);
           });
    script(c, {"tell kosong file=0 asset=0"},
           "w41 nvf_tell kosong", [&](int side) {
               std::FILE* fp = makeTmp("");
               NvFile* ff = makeNvFile(1, fp);
               FakeAsset* a = makeAsset("");
               NvFile* fa = makeNvFile(2, a);
               out("tell kosong file=" + num(fn[side](ff)) +
                   " asset=" + num(fn[side](fa)));
               std::fclose(fp);
               std::free(ff);
               std::free(fa);
           });
}

DT_TEST(wave41, w41_nvf_read, "_Z7NvFReadPvmmS_") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    ReadFn fn[2];
    PAIR("_Z7NvFReadPvmmS_", fn[0], fn[1]);

    // FILE: utuh, sebagian elemen, size/count 0, EOF.
    script(c, {"read file ret=4,10,0,0,0"},
           "w41 nvf_read file", [&](int side) {
               std::FILE* fp = makeTmp(kData);
               NvFile* f = makeNvFile(1, fp);
               unsigned char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               std::string r = "read file ret=";
               r += num((long long)fn[side](buf, 1, 4, f));
               out("buf=" + hexBytes(buf, 8));
               r += "," + num((long long)fn[side](buf, 3, 10, f));
               out("buf=" + hexBytes(buf, 32));
               out("tell=" + num(std::ftell(fp)));
               r += "," + num((long long)fn[side](buf, 0, 5, f));
               r += "," + num((long long)fn[side](buf, 5, 0, f));
               r += "," + num((long long)fn[side](buf, 1, 4, f));
               out(r);
               std::fclose(fp);
               std::free(f);
           });
    // Asset: clamp ke sisa + pembagian truncating.
    script(c,
           {"AAsset_read id=1 count=30 -> 30",
            "read asset ret=10 pos=30",
            "AAsset_read id=1 count=4 -> 4",
            "read asset2 ret=4 pos=34"},
           "w41 nvf_read asset clamp", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               unsigned char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               size_t r1 = fn[side](buf, 3, 10, f); // want 30 < 34
               out("buf=" + hexBytes(buf, 32));
               out("read asset ret=" + num((long long)r1) +
                   " pos=" + num(a->pos));
               size_t r2 = fn[side](buf, 1, 100, f); // clamp sisa 4
               out("read asset2 ret=" + num((long long)r2) +
                   " pos=" + num(a->pos));
               std::free(f);
           });
    // Asset: size 0, count 0, overflow produk, read gagal.
    script(c,
           {"read asset edge=0,0,0",
            "AAsset_read id=1 count=0 -> 0"},
           "w41 nvf_read asset edge", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(-1, a);
               unsigned char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               std::string r = "read asset edge=";
               r += num((long long)fn[side](buf, 0, 5, f));
               r += "," + num((long long)fn[side](buf, 5, 0, f));
               r += "," + num((long long)fn[side](
                                 buf, (size_t)0x40000000, 8, f));
               out(r + " pos=" + num(a->pos));
               out("buf=" + hexBytes(buf, 8));
               std::free(f);
           });
    script(c, {"AAsset_read id=1 count=4 -> -1"},
           "w41 nvf_read asset gagal", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               unsigned char buf[64];
               g_readFail = true;
               size_t r1 = fn[side](buf, 1, 4, f);
               size_t r3 = fn[side](buf, 3, 4, f);
               out("read gagal ret1=" +
                   num(r1 == (size_t)-1 ? 1 : 0) +
                   " ret3ok=" +
                   num(r3 == (size_t)-1 / 3 ? 1 : 0) +
                   " pos=" + num(a->pos));
               std::free(f);
           });
}

DT_TEST(wave41, w41_nvf_eof, "_Z6NvFEOFPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    EofFn fn[2];
    PAIR("_Z6NvFEOFPv", fn[0], fn[1]);

    script(c, {"eof file=0,0,1"}, "w41 nvf_eof file",
           [&](int side) {
               std::FILE* fp = makeTmp(kData);
               NvFile* f = makeNvFile(1, fp);
               std::string r = "eof file=" + num(fn[side](f));
               std::fseek(fp, 0, SEEK_END);
               r += "," + num(fn[side](f)); // tepat ujung: belum
               std::fgetc(fp);
               r += "," + num(fn[side](f) ? 1 : 0);
               out(r);
               std::fclose(fp);
               std::free(f);
           });
    script(c, {"eof asset=0,0,1,1"}, "w41 nvf_eof asset",
           [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               std::string r = "eof asset=" + num(fn[side](f));
               a->pos = 33;
               r += "," + num(fn[side](f));
               a->pos = 34;
               r += "," + num(fn[side](f));
               FakeAsset* e = makeAsset("");
               NvFile* fe = makeNvFile(2, e);
               r += "," + num(fn[side](fe));
               out(r);
               std::free(f);
               std::free(fe);
           });
}

DT_TEST(wave41, w41_nvf_size, "_Z7NvFSizePv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    SizeFn fn[2];
    PAIR("_Z7NvFSizePv", fn[0], fn[1]);

    script(c, {"size file=34 pos=7", "size file2=34 pos=40",
               "size kosong=0"},
           "w41 nvf_size file", [&](int side) {
               std::FILE* fp = makeTmp(kData, 7);
               NvFile* f = makeNvFile(1, fp);
               out("size file=" + num(fn[side](f)) +
                   " pos=" + num(std::ftell(fp)));
               std::fseek(fp, 40, SEEK_SET); // di luar EOF
               out("size file2=" + num(fn[side](f)) +
                   " pos=" + num(std::ftell(fp)));
               std::FILE* e = makeTmp("");
               NvFile* fe = makeNvFile(1, e);
               out("size kosong=" + num(fn[side](fe)));
               std::fclose(fp);
               std::fclose(e);
               std::free(f);
               std::free(fe);
           });
    script(c,
           {"AAsset_getLength id=1 -> 34", "size asset=34,0"},
           "w41 nvf_size asset", [&](int side) {
               FakeAsset* a = makeAsset(kData, 7);
               NvFile* f = makeNvFile(0, a);
               FakeAsset* e = makeAsset("");
               NvFile* fe = makeNvFile(-1, e);
               out("size asset=" + num(fn[side](f)) + "," +
                   num(fn[side](fe)) + " pos=" + num(a->pos));
               std::free(f);
               std::free(fe);
           });
}

DT_TEST(wave41, w41_nvf_seek, "_Z7NvFSeekPvli") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    SeekFn fn[2];
    PAIR("_Z7NvFSeekPvli", fn[0], fn[1]);

    script(c, {"seek file ret=0 pos=5", "seek file neg=-1"},
           "w41 nvf_seek file", [&](int side) {
               std::FILE* fp = makeTmp(kData);
               NvFile* f = makeNvFile(1, fp);
               out("seek file ret=" + num(fn[side](f, 5, SEEK_SET)) +
                   " pos=" + num(std::ftell(fp)));
               out("seek cur ret=" + num(fn[side](f, 3, SEEK_CUR)) +
                   " pos=" + num(std::ftell(fp)));
               out("seek end ret=" +
                   num(fn[side](f, -1, SEEK_END)) +
                   " pos=" + num(std::ftell(fp)));
               out("seek beyond ret=" +
                   num(fn[side](f, 100, SEEK_SET)) +
                   " pos=" + num(std::ftell(fp)));
               out("seek file neg=" +
                   num(fn[side](f, -5, SEEK_SET) ? -1 : 0) +
                   " whence=" +
                   num(fn[side](f, 0, 99) ? -1 : 0));
               std::fclose(fp);
               std::free(f);
           });
    script(c,
           {"AAsset_seek id=1 off=5 whence=0 -> 5",
            "seek asset ret=0,0,0 pos=33",
            "seek asset neg=-1 whence=-1 gagal=-1"},
           "w41 nvf_seek asset", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               std::string r = "seek asset ret=";
               r += num(fn[side](f, 5, SEEK_SET));
               r += "," + num(fn[side](f, 3, SEEK_CUR));
               r += "," + num(fn[side](f, -1, SEEK_END));
               out(r + " pos=" + num(a->pos));
               out("seek beyond ret=" +
                   num(fn[side](f, 100, SEEK_SET)) +
                   " pos=" + num(a->pos)); // clamp sink 34
               long neg = fn[side](f, -5, SEEK_SET);
               long bad = fn[side](f, 0, 99);
               g_seekFail = true;
               long fail = fn[side](f, 0, SEEK_SET);
               out("seek asset neg=" + num(neg) +
                   " whence=" + num(bad) +
                   " gagal=" + num(fail) + " pos=" + num(a->pos));
               std::free(f);
           });
}

DT_TEST(wave41, w41_nvf_getc, "_Z7NvFGetcPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    GetcFn fn[2];
    PAIR("_Z7NvFGetcPv", fn[0], fn[1]);

    script(c, {"getc file=65,0,255,128,90,1,2,-1"},
           "w41 nvf_getc file", [&](int side) {
               std::FILE* fp = makeTmp(kBin);
               NvFile* f = makeNvFile(1, fp);
               std::string r = "getc file=";
               for (int i = 0; i < 8; ++i) {
                   if (i) r += ",";
                   r += num(fn[side](f));
               }
               out(r);
               std::fclose(fp);
               std::free(f);
           });
    // Asset EOF sengaja tidak dipanggil (header file).
    script(c,
           {"AAsset_read id=1 count=1 -> 1",
            "getc asset=65,0,255,128,90,1,2 pos=7"},
           "w41 nvf_getc asset", [&](int side) {
               FakeAsset* a = makeAsset(kBin);
               NvFile* f = makeNvFile(2, a);
               std::string r = "getc asset=";
               for (int i = 0; i < 7; ++i) {
                   if (i) r += ",";
                   r += num(fn[side](f));
               }
               out(r + " pos=" + num(a->pos));
               std::free(f);
           });
}

DT_TEST(wave41, w41_nvf_gets, "_Z7NvFGetsPciPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    GetsFn fn[2];
    PAIR("_Z7NvFGetsPciPv", fn[0], fn[1]);

    script(c, {"gets file1=0123456789ABCDEF\\x0a",
               "gets file null=1"},
           "w41 nvf_gets file", [&](int side) {
               std::FILE* fp = makeTmp(kData);
               NvFile* f = makeNvFile(1, fp);
               char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               char* p = fn[side](buf, 64, f);
               out("gets file1=" + esc(buf) +
                   " retbuf=" + num(p == buf ? 1 : 0));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 5, f); // potong "seco"
               out("gets file2=" + esc(buf) +
                   " sisa=" + hexBytes((unsigned char*)buf + 5, 3));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 1, f); // hanya NUL
               out("gets file3=" + esc(buf) +
                   " sisa=" + hexBytes((unsigned char*)buf + 1, 3) +
                   " tell=" + num(std::ftell(fp)));
               while (fn[side](buf, 64, f)) {
               }
               out("gets file null=1 tell=" + num(std::ftell(fp)));
               std::fclose(fp);
               std::free(f);
           });
    script(c, {"gets asset1=0123456789ABCDEF\\x0a",
               "gets asset kosong retbuf=1 isi="},
           "w41 nvf_gets asset", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               NvFile* f = makeNvFile(0, a);
               char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               char* p = fn[side](buf, 64, f);
               out("gets asset1=" + esc(buf) +
                   " retbuf=" + num(p == buf ? 1 : 0) +
                   " pos=" + num(a->pos));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 5, f);
               out("gets asset2=" + esc(buf) +
                   " sisa=" + hexBytes((unsigned char*)buf + 5, 3) +
                   " pos=" + num(a->pos));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 1, f);
               out("gets asset3=" + esc(buf) +
                   " pos=" + num(a->pos));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 0, f);
               fn[side](buf, -3, f);
               out("gets asset n<=0=" + esc(buf) +
                   " pos=" + num(a->pos));
               FakeAsset* e = makeAsset("");
               NvFile* fe = makeNvFile(-1, e);
               std::memset(buf, 0xee, sizeof buf);
               char* pe = fn[side](buf, 64, fe);
               out("gets asset kosong retbuf=" +
                   num(pe == buf ? 1 : 0) + " isi=" + esc(buf));
               std::free(f);
               std::free(fe);
           });
}

DT_TEST(wave41, w41_nvapk_open, "_Z9NvAPKOpenPKc") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    OpenFn fn[2];
    PAIR("_Z9NvAPKOpenPKc", fn[0], fn[1]);

    script(c,
           {"AAssetManager_open mgr=null name=data.txt mode=0 -> id=1",
            "AAssetManager_open mgr=null name=Dir/File.TXT mode=0 -> id=1",
            "open ret=preset,preset,null"},
           "w41 nvapk_open", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               g_openReturn = a;
               void* r1 = fn[side]("data.txt");
               void* r2 = fn[side]("Dir/File.TXT");
               g_openReturn = nullptr;
               void* r3 = fn[side]("");
               out("open ret=" +
                   std::string(r1 == a ? "preset" : "lain") + "," +
                   (r2 == a ? "preset" : "lain") + "," +
                   (r3 == nullptr ? "null" : "lain"));
           });
}

DT_TEST(wave41, w41_nvapk_read, "_Z9NvAPKReadPvmmS_") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    ReadFn fn[2];
    PAIR("_Z9NvAPKReadPvmmS_", fn[0], fn[1]);

    script(c,
           {"AAsset_read id=1 count=30 -> 30",
            "apkread ret=10 pos=30",
            "AAsset_read id=1 count=4 -> 4",
            "apkread2 ret=1 pos=34"},
           "w41 nvapk_read clamp", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               unsigned char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               size_t r1 = fn[side](buf, 3, 10, a);
               out("buf=" + hexBytes(buf, 32));
               out("apkread ret=" + num((long long)r1) +
                   " pos=" + num(a->pos));
               // want 300, clamp sisa 4, ret 4/3 = 1
               size_t r2 = fn[side](buf, 3, 100, a);
               out("apkread2 ret=" + num((long long)r2) +
                   " pos=" + num(a->pos));
           });
    script(c, {"apkread edge=0,0,0", "AAsset_read id=1 count=0 -> 0"},
           "w41 nvapk_read edge", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               unsigned char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               std::string r = "apkread edge=";
               r += num((long long)fn[side](buf, 0, 5, a));
               r += "," + num((long long)fn[side](buf, 5, 0, a));
               r += "," + num((long long)fn[side](
                                 buf, (size_t)0x40000000, 8, a));
               out(r + " pos=" + num(a->pos));
               out("buf=" + hexBytes(buf, 8));
               g_readFail = true;
               size_t rf = fn[side](buf, 1, 4, a);
               out("apkread gagal=" + num(rf == (size_t)-1 ? 1 : 0));
           });
}

DT_TEST(wave41, w41_nvapk_getc, "_Z9NvAPKGetcPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    GetcFn fn[2];
    PAIR("_Z9NvAPKGetcPv", fn[0], fn[1]);

    // Asset EOF sengaja tidak dipanggil (header file).
    script(c,
           {"AAsset_read id=1 count=1 -> 1",
            "apkgetc=65,0,255,128,90,1,2 pos=7"},
           "w41 nvapk_getc", [&](int side) {
               FakeAsset* a = makeAsset(kBin);
               std::string r = "apkgetc=";
               for (int i = 0; i < 7; ++i) {
                   if (i) r += ",";
                   r += num(fn[side](a));
               }
               out(r + " pos=" + num(a->pos));
           });
}

DT_TEST(wave41, w41_nvapk_gets, "_Z9NvAPKGetsPciPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    GetsFn fn[2];
    PAIR("_Z9NvAPKGetsPciPv", fn[0], fn[1]);

    script(c,
           {"apkgets1=0123456789ABCDEF\\x0a",
            "apkgets kosong retbuf=1 isi=",
            "apkgets ujung=third retbuf=1"},
           "w41 nvapk_gets", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               char buf[64];
               std::memset(buf, 0xee, sizeof buf);
               char* p = fn[side](buf, 64, a);
               out("apkgets1=" + esc(buf) +
                   " retbuf=" + num(p == buf ? 1 : 0) +
                   " pos=" + num(a->pos));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 5, a); // "seco" terpotong n
               out("apkgets2=" + esc(buf) +
                   " sisa=" + hexBytes((unsigned char*)buf + 5, 3) +
                   " pos=" + num(a->pos));
               std::memset(buf, 0xee, sizeof buf);
               fn[side](buf, 1, a);
               fn[side](buf, 0, a);
               fn[side](buf, -3, a);
               out("apkgets n<=1=" + esc(buf) +
                   " pos=" + num(a->pos));
               a->pos = 29; // "third" tanpa newline
               std::memset(buf, 0xee, sizeof buf);
               char* pu = fn[side](buf, 64, a);
               out("apkgets ujung=" + esc(buf) +
                   " retbuf=" + num(pu == buf ? 1 : 0) +
                   " pos=" + num(a->pos));
               FakeAsset* e = makeAsset("");
               std::memset(buf, 0xee, sizeof buf);
               char* pe = fn[side](buf, 64, e);
               out("apkgets kosong retbuf=" +
                   num(pe == buf ? 1 : 0) + " isi=" + esc(buf));
           });
}

DT_TEST(wave41, w41_nvapk_eof, "_Z8NvAPKEOFPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    EofFn fn[2];
    PAIR("_Z8NvAPKEOFPv", fn[0], fn[1]);

    script(c, {"apkeof=0,0,1,1"}, "w41 nvapk_eof",
           [&](int side) {
               FakeAsset* a = makeAsset(kData);
               std::string r = "apkeof=" + num(fn[side](a));
               a->pos = 33;
               r += "," + num(fn[side](a));
               a->pos = 34;
               r += "," + num(fn[side](a));
               FakeAsset* e = makeAsset("");
               r += "," + num(fn[side](e));
               out(r);
           });
}

DT_TEST(wave41, w41_nvapk_seek, "_Z9NvAPKSeekPvli") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    SeekFn fn[2];
    PAIR("_Z9NvAPKSeekPvli", fn[0], fn[1]);

    script(c,
           {"AAsset_seek id=1 off=5 whence=0 -> 5",
            "apkseek ret=0,0,0 pos=33",
            "apkseek neg=-1 whence=-1 gagal=-1"},
           "w41 nvapk_seek", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               std::string r = "apkseek ret=";
               r += num(fn[side](a, 5, SEEK_SET));
               r += "," + num(fn[side](a, 3, SEEK_CUR));
               r += "," + num(fn[side](a, -1, SEEK_END));
               out(r + " pos=" + num(a->pos));
               out("apkseek beyond ret=" +
                   num(fn[side](a, 100, SEEK_SET)) +
                   " pos=" + num(a->pos)); // clamp sink 34
               long neg = fn[side](a, -5, SEEK_SET);
               long bad = fn[side](a, 0, 99);
               g_seekFail = true;
               long fail = fn[side](a, 0, SEEK_SET);
               out("apkseek neg=" + num(neg) +
                   " whence=" + num(bad) +
                   " gagal=" + num(fail) + " pos=" + num(a->pos));
           });
}

DT_TEST(wave41, w41_nvapk_tell, "_Z9NvAPKTellPv") {
    using namespace wave41;
    Sides s;
    if (!setup(c, s)) return;
    TellFn fn[2];
    PAIR("_Z9NvAPKTellPv", fn[0], fn[1]);

    script(c,
           {"AAsset_getLength id=1 -> 34",
            "AAsset_getRemainingLength id=1 -> 27",
            "apktell=0,7,34,0"},
           "w41 nvapk_tell", [&](int side) {
               FakeAsset* a = makeAsset(kData);
               std::string r = "apktell=" + num(fn[side](a));
               a->pos = 7;
               r += "," + num(fn[side](a));
               a->pos = 34;
               r += "," + num(fn[side](a));
               FakeAsset* e = makeAsset("");
               r += "," + num(fn[side](e));
               out(r);
           });
}
