// Differential A/B wave 37: upgrade parsial gelombang 7 --
// cluster nv_log L29 (NVDefaultLog* + NVLogFile) +
// logExtensionsStrings. HEAD 06eb802, verified
// 12.636/18.265.
//
// Asal parsial: proposals/library2/04-nv-libs.md memberi
// tier Parsial ke 9 simbol ini ("capture file log;
// stdout/logcat tak tertangkap harness", logExtensions-
// Strings "observasi lemah: logcat saja"), dan draft
// file-capture-nya di test_wave20.cpp
// (dropped_w20_nv_log_file_capture) memang tidak pernah
// diklaim: isi file log membuktikan format+mask, tapi
// sink-nya sendiri (NVLogMessage/NVLogOutput/__android_
// log_print) tidak teramati, jadi badan yang hanya
// menulis ke stdout/logcat akan lulus diam-diam.
// Upgrade gelombang ini: sink diganti perekam lewat
// mekanisme yang memang disediakan desainnya --
// NVLogMessage/NVLogOutput adalah pointer fungsi global
// (orig plain dynsym TERAMATI llvm-nm lib ab39a4ce:
// NVLogMessage 0x85dcb8, NVLogOutput 0x85dcc0,
// g_NVLogMask 0x85dca8, g_NVLogFile 0x8b8498; rev
// storage ter-mangle C++ L29 _Z12NVLogMessage/
// _Z11NVLogOutput/_Z11g_NVLogMask/_Z11g_NVLogFile,
// salinan plain/mangled lain ikut di-seed bila ter-
// resolve) -- dan slot GOT __android_log_print kedua
// DSO di-patch ke perekam (pola wave26). Dengan itu
// seluruh badan native teramati: gate mask
// (g_NVLogMask & level), vsprintf format, pemetaan
// (level, tag, message, details) ke NVLogMessage,
// fopen/fclose/truncate NVLogFile termasuk quirk
// nullptr-dangling, dan tokenisasi logExtensions-
// Strings per panggilan logcat (prio/tag/fmt/token).
// Perilaku di seberang sink (printf NVDefaultLogOutput,
// format NVDefaultLogMessage, logcat Android) bukan
// badan fungsi-fungsi ini dan tidak diklaim di sini;
// NVDefaultLogMessage/NVDefaultLogOutput/NVLogEnable/
// NVLogLevelString sudah verified terpisah dan hanya
// dipakai sebagai setup/probe.
//
// Alasan termurah sesudah wave36: draft parsial sudah
// ada (wave20), fixture-nya hanya seeding 4 global +
// perekam + GOT-patch wave26 yang disederhanakan,
// tanpa infra baru, payoff 9 simbol. Pembanding yang
// ditolak: ZIPFile/APKFile L43 sisa 8 + Menu_Show* 2
// (fixture file sintetis wave31/33 + storageFiles
// wave35 bisa, tapi normalisasi graf entri/mutex/
// OS_File retry lebih mahal per simbol), NVEvent EGL/
// GetThiz/AND_GetObj/GetOrientation/LoadFile (slot
// methodID+thiz orig _ZL lokal 0x8b60c0..0x8b79c8
// TERAMATI symtab, nama storage slot rev anon-
// namespace L28 belum terverifikasi tanpa build --
// seeding-nya menebak nama, bukan A/B jujur), dan
// sisa L29 lain (NvF/NvAPK cabang AAsset butuh
// AssetManager hidup, nvGetSystemCapabilities baca
// perangkat asli, NVHHDDSLoad/TexelToColor8888/
// NVCompressFlush/NVHHDDSFree state _ZL tak ter-seed).
//
// Klaim file ini: 9 simbol, 4 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// seluruh native/tests/*.cpp saat ditulis), dipanggil
// literal di body case-nya pada cabang pembentuk
// badannya:
//   w37_nvlog_default  NVDefaultLog                  1
//   w37_nvlog_levels   NVDefaultLogDebug/Trace/Info/
//                      Warn/Error/Fatal              6
//   w37_nvlog_file     NVLogFile                     1
//   w37_log_extensions logExtensionsStrings (_ZL)    1
//
// Kejujuran bukti: log perekam orig vs rev harus
// identik persis (urutan, level, tag, message, details
// hasil vsprintf, output sink), ditambah model-check
// entri kunci + jumlah entri per skrip agar kedua sisi
// yang sama-sama no-op (seeding gagal) tidak lulus
// diam-diam: mask disapu 255/0/bit tunggal/64/-1,
// level 0/3/64/999/-1, format %d/%s/%08x/%.3f/%c/%ld/
// %lld/%zu/%%/%-8s/%p/string 2000 char. NVLogFile
// diprobe lewat nilai global g_NVLogFile + isi file
// per sisi (truncate junk, tutup file lama, nullptr
// menutup tapi pointer dangling tidak di-nol-kan --
// hanya nilai pointer dibandingkan, tidak di-deref,
// lalu global di-reset adapter -- fopen gagal =
// nullptr, reopen path sama men-truncate), plus
// capture end-to-end sink default (pointer awal kedua
// sisi dicek = NVDefaultLogMessage/NVDefaultLogOutput
// masing-masing sebelum di-seed; isi file dibandingkan
// persis + model). logExtensionsStrings disapu
// nullptr/kosong/separator " \t\n\r\0:" di awal/tengah/
// akhir/berurutan, token % dan token 500 char; yang
// dibandingkan = tiap panggilan __android_log_print
// (prio, tag, fmt, argumen token), bukan logcat-nya.
// Format dijaga di bawah buf vsprintf 16K asli;
// overflow vsprintf sengaja tidak disapu (UB).
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit).
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena
// ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave37 {

using MsgFn = const char* (*)(int, const char*, const char*,
                              const char*);
using OutFn = void (*)(const char*);
using DefaultFn = void (*)(int, const char*, const char*,
                           const char*, ...);
using LevelFn = void (*)(const char*, const char*, ...);
using LogFileFn = void (*)(const char*);
using EnableFn = void (*)(int, unsigned char);
using ExtFn = void (*)(const char*);

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return false;                      \
    } while (0)

// ------------------------------------------------ perekam sink
struct Entry {
    int level = 0;
    std::string tag, msg, details;
};
std::vector<Entry> g_entries;
std::vector<std::string> g_outputs;

const char* RecMessage(int level, const char* tag,
                       const char* msg, const char* details) {
    g_entries.push_back({level, tag ? tag : "<null>",
                         msg ? msg : "<null>",
                         details ? details : "<null>"});
    return "REC";
}
void RecOutput(const char* s) {
    g_outputs.emplace_back(s ? s : "<null>");
}

// ------------------------------------------------ sisi + global
struct Side {
    DefaultFn def = nullptr;
    LevelFn dbg = nullptr, trace = nullptr, info = nullptr,
            warn = nullptr, err = nullptr, fatal = nullptr;
    LogFileFn logFile = nullptr;
    EnableFn enable = nullptr;
    long* mask = nullptr;
    std::FILE** file = nullptr;
    MsgFn* msg = nullptr;
    OutFn* out = nullptr;
    // Salinan storage lain (plain vs mangled) bila ada:
    // ikut di-seed nilai yang sama, probe tetap storage
    // utama sisi itu.
    long* maskAlt = nullptr;
    std::FILE** fileAlt = nullptr;
    MsgFn* msgAlt = nullptr;
    OutFn* outAlt = nullptr;
    long savedMask = 0;
    std::FILE* savedFile = nullptr;
    MsgFn savedMsg = nullptr;
    OutFn savedOut = nullptr;
};

void setMask(Side& s, long v) {
    *s.mask = v;
    if (s.maskAlt) *s.maskAlt = v;
}
void setFile(Side& s, std::FILE* v) {
    *s.file = v;
    if (s.fileAlt) *s.fileAlt = v;
}
void setMsg(Side& s, MsgFn v) {
    *s.msg = v;
    if (s.msgAlt) *s.msgAlt = v;
}
void setOut(Side& s, OutFn v) {
    *s.out = v;
    if (s.outAlt) *s.outAlt = v;
}
void installRecorder(Side& s) {
    setMsg(s, &RecMessage);
    setOut(s, &RecOutput);
}
void restoreSide(Side& s) {
    setMask(s, s.savedMask);
    setMsg(s, s.savedMsg);
    setOut(s, s.savedOut);
    // file tidak di-restore di sini: case file menutup/
    // me-reset globalnya sendiri sebelum restore.
}

bool resolve(dt::Ctx& c, Side& o, Side& r) {
    PAIR("_Z12NVDefaultLog11ENVLogLevelPKcS1_S1_z", o.def, r.def);
    PAIR("_Z17NVDefaultLogDebugPKcS0_z", o.dbg, r.dbg);
    PAIR("_Z17NVDefaultLogTracePKcS0_z", o.trace, r.trace);
    PAIR("_Z16NVDefaultLogInfoPKcS0_z", o.info, r.info);
    PAIR("_Z16NVDefaultLogWarnPKcS0_z", o.warn, r.warn);
    PAIR("_Z17NVDefaultLogErrorPKcS0_z", o.err, r.err);
    PAIR("_Z17NVDefaultLogFatalPKcS0_z", o.fatal, r.fatal);
    PAIR("_Z9NVLogFilePKc", o.logFile, r.logFile);
    PAIR("_Z11NVLogEnable11ENVLogLevelh", o.enable, r.enable);

    o.mask = c.orig<long*>("g_NVLogMask");
    o.file = c.orig<std::FILE**>("g_NVLogFile");
    o.msg = c.orig<MsgFn*>("NVLogMessage");
    o.out = c.orig<OutFn*>("NVLogOutput");
    o.maskAlt = c.orig<long*>("_Z11g_NVLogMask");
    o.fileAlt = c.orig<std::FILE**>("_Z11g_NVLogFile");
    o.msgAlt = c.orig<MsgFn*>("_Z12NVLogMessage");
    o.outAlt = c.orig<OutFn*>("_Z11NVLogOutput");
    if (o.maskAlt == o.mask) o.maskAlt = nullptr;
    if (o.fileAlt == o.file) o.fileAlt = nullptr;
    if (o.msgAlt == o.msg) o.msgAlt = nullptr;
    if (o.outAlt == o.out) o.outAlt = nullptr;

    r.mask = c.rev<long*>("_Z11g_NVLogMask");
    r.file = c.rev<std::FILE**>("_Z11g_NVLogFile");
    r.msg = c.rev<MsgFn*>("_Z12NVLogMessage");
    r.out = c.rev<OutFn*>("_Z11NVLogOutput");
    r.maskAlt = c.rev<long*>("g_NVLogMask");
    r.fileAlt = c.rev<std::FILE**>("g_NVLogFile");
    r.msgAlt = c.rev<MsgFn*>("NVLogMessage");
    r.outAlt = c.rev<OutFn*>("NVLogOutput");
    if (r.maskAlt == r.mask) r.maskAlt = nullptr;
    if (r.fileAlt == r.file) r.fileAlt = nullptr;
    if (r.msgAlt == r.msg) r.msgAlt = nullptr;
    if (r.outAlt == r.out) r.outAlt = nullptr;

    if (!o.mask || !o.file || !o.msg || !o.out) {
        c.check(false, "w37 global nv_log orig tidak ter-resolve");
        return false;
    }
    if (!r.mask || !r.file || !r.msg || !r.out) {
        c.check(false, "w37 global nv_log rev tidak ter-resolve");
        return false;
    }
    for (Side* s : {&o, &r}) {
        s->savedMask = *s->mask;
        s->savedFile = *s->file;
        s->savedMsg = *s->msg;
        s->savedOut = *s->out;
    }
    return true;
}

// ------------------------------------------------ banding log
void expectEntry(dt::Ctx& c, const std::vector<Entry>& v,
                 size_t idx, int level, const char* tag,
                 const char* msg, const char* details,
                 const char* what) {
    if (idx >= v.size()) {
        c.check(false, what);
        return;
    }
    const Entry& e = v[idx];
    c.check(e.level == level && e.tag == tag && e.msg == msg &&
                e.details == details,
            what);
}
void compareLog(dt::Ctx& c, const std::vector<Entry>& eo,
                const std::vector<Entry>& er,
                const std::vector<std::string>& oo,
                const std::vector<std::string>& orr,
                const char* what) {
    c.expectEq((long)eo.size(), (long)er.size(), what);
    size_t n = eo.size() < er.size() ? eo.size() : er.size();
    for (size_t i = 0; i < n; ++i) {
        c.check(eo[i].level == er[i].level &&
                    eo[i].tag == er[i].tag &&
                    eo[i].msg == er[i].msg &&
                    eo[i].details == er[i].details,
                what);
    }
    c.expectEq((long)oo.size(), (long)orr.size(), what);
    size_t m = oo.size() < orr.size() ? oo.size() : orr.size();
    for (size_t i = 0; i < m; ++i)
        c.check(oo[i] == orr[i], what);
}

// ------------------------------------------------ skrip default
struct LogResult {
    std::vector<Entry> entries;
    std::vector<std::string> outputs;
};

LogResult runDefault(Side& s) {
    installRecorder(s);
    g_entries.clear();
    g_outputs.clear();
    std::string longStr(2000, 'a');
    longStr += "END";
    setMask(s, 255);
    s.def(1, "TAG", "dbg", "v=%d", 42);
    s.def(2, "TAG", "trc", "s=%s", "hello");
    s.def(4, "", "info", "");
    s.def(8, "warn-tag", "w", "%08x %.3f %c", 0xdead, 1.5, 'z');
    s.def(16, "TAG", "err", "%ld %lld %zu", -123L,
          9876543210LL, (size_t)77);
    s.def(32, "TAG", "fatal", "%% %-8s|%+d", "pad", 7);
    s.def(3, "TAG", "bits", "both bits");
    s.def(0, "TAG", "zero", "no bit");
    s.def(64, "TAG", "bit64", "mask255 no");
    s.def(999, "TAG", "big", "999 and 255");
    s.def(-1, "TAG", "neg", "neg and 255");
    setMask(s, 0);
    s.def(1, "TAG", "masked", "mask0");
    s.def(-1, "TAG", "masked", "mask0 neg");
    setMask(s, 4);
    s.def(4, "TAG", "only-info", "yes");
    s.def(1, "TAG", "only-info", "no");
    s.def(5, "TAG", "info-plus", "yes");
    s.def(2, "TAG", "only-info", "no2");
    setMask(s, 64);
    s.def(64, "TAG", "bit64", "yes64");
    s.def(1, "TAG", "bit64", "no1");
    setMask(s, -1L);
    s.def(0, "TAG", "zero", "still no");
    s.def(64, "TAG", "bit64", "yes negmask");
    setMask(s, 255);
    s.def(4, "TAG", "long", "%s", longStr.c_str());
    s.def(4, "TAG", "ptr", "p=%p", (void*)&g_entries);
    LogResult res{g_entries, g_outputs};
    restoreSide(s);
    return res;
}

LogResult runLevels(Side& s, dt::Ctx& c, long* maskProbe) {
    installRecorder(s);
    g_entries.clear();
    g_outputs.clear();
    setMask(s, 255);
    s.dbg("", "");
    s.dbg("t1", "debug %d", 1);
    s.trace("t6", "trace %c", 'z');
    s.info("t2", "info %s", "two");
    s.warn("t3", "warn");
    s.err("t4", "error %x", 0xdead);
    s.fatal("t5", "fatal");
    setMask(s, 0);
    s.dbg("t1", "hidden");
    s.trace("t6", "hidden");
    s.info("t2", "hidden");
    s.warn("t3", "hidden");
    s.err("t4", "hidden");
    s.fatal("t5", "hidden");
    setMask(s, 1 | 16);
    s.dbg("t1", "dbg on");
    s.info("t2", "info off");
    s.err("t4", "err on");
    s.fatal("t5", "fatal off");
    setMask(s, 2);
    s.trace("t6", "trace on");
    s.dbg("t1", "dbg off");
    LogResult res{g_entries, g_outputs};
    // Probe storage mask lewat NVLogEnable (verified,
    // setup saja): membuktikan global yang di-seed
    // adalah storage yang sama dengan yang dibaca
    // gate NVDefaultLog* di atas.
    setMask(s, 0);
    s.enable(4, 1);
    maskProbe[0] = *s.mask;
    s.enable(8, 1);
    maskProbe[1] = *s.mask;
    s.enable(4, 0);
    maskProbe[2] = *s.mask;
    s.enable(999, 1);
    maskProbe[3] = *s.mask;
    s.enable(999, 0);
    maskProbe[4] = *s.mask;
    c.check(maskProbe[0] == 4 && maskProbe[1] == 12 &&
                maskProbe[2] == 8 && maskProbe[3] == (8 | 999) &&
                maskProbe[4] == 8,
            "w37 probe mask NVLogEnable");
    restoreSide(s);
    return res;
}

// ------------------------------------------------ file fixture
const char* kDir =
    "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files";

bool writeAll(const std::string& path, const std::string& data) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = data.empty() ||
              std::fwrite(data.data(), 1, data.size(), f) ==
                  data.size();
    std::fclose(f);
    return ok;
}
std::string readAll(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return "<missing>";
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        out.append(buf, n);
    std::fclose(f);
    return out;
}

struct FileObs {
    std::string capture;
    bool capOpen = false;
    bool openA = false, openB = false;
    std::string contentA, contentB, contentA2;
    bool nullKeeps = false, failNull = false;
    bool reopen = false, truncZero = false;
};

FileObs runFile(dt::Ctx& c, Side& s, const char* tag) {
    FileObs obs;
    std::string base = std::string(kDir) + "/w37_nvlog_" + tag;
    std::string capPath = base + "_cap.txt";
    std::string pathA = base + "_a.txt";
    std::string pathB = base + "_b.txt";
    if (!writeAll(capPath, "junk-capture-junk") ||
        !writeAll(pathA, "junk-a-junk-a-junk-a") ||
        !writeAll(pathB, "junk-b")) {
        c.check(false, "w37 dir eksternal tidak bisa ditulis");
        return obs;
    }
    // Capture end-to-end sink default: pointer awal
    // (tersimpan di resolve) dipasang lagi apa adanya.
    setMsg(s, s.savedMsg);
    setOut(s, s.savedOut);
    setFile(s, nullptr);
    setMask(s, 255);
    s.logFile(capPath.c_str());
    obs.capOpen = *s.file != nullptr;
    s.def(4, "TAG", "message", "detail %d %s", 42, "x");
    s.dbg("t1", "debug %d", 1);
    s.trace("t6", "trace %c", 'z');
    s.info("t2", "info %s", "two");
    s.warn("t3", "warn");
    s.err("t4", "error %x", 0xdead);
    s.fatal("t5", "fatal");
    s.enable(4, 0);
    s.info("t2", "hidden");
    s.enable(4, 1);
    s.def(999, "", "", "kosong");
    s.def(0, "TAG", "level0", "no bit");
    s.logFile(nullptr); // menutup capture, pointer dangling
    setFile(s, nullptr);
    obs.capture = readAll(capPath);

    // Probe pointer global + truncate/close/fail.
    s.logFile(pathA.c_str());
    obs.openA = *s.file != nullptr;
    if (obs.openA) {
        std::fputs("one\n", *s.file);
        std::fflush(*s.file);
    }
    obs.contentA = readAll(pathA);
    s.logFile(pathB.c_str());
    obs.openB = *s.file != nullptr;
    if (obs.openB) {
        std::fputs("two\n", *s.file);
        std::fflush(*s.file);
    }
    std::FILE* beforeNull = *s.file;
    s.logFile(nullptr);
    obs.nullKeeps = *s.file == beforeNull && beforeNull != nullptr;
    setFile(s, nullptr); // buang dangling, jangan di-deref
    obs.contentB = readAll(pathB);
    s.logFile("/nonexistent-dir-w37/log.txt");
    obs.failNull = *s.file == nullptr;
    writeAll(pathA, std::string(100, 'J'));
    s.logFile(pathA.c_str());
    obs.reopen = *s.file != nullptr;
    obs.truncZero = readAll(pathA).empty();
    if (obs.reopen) std::fputs("again\n", *s.file);
    s.logFile(nullptr);
    setFile(s, nullptr);
    obs.contentA2 = readAll(pathA);
    restoreSide(s);
    return obs;
}

// ------------------------------------------------ GOT recorder
struct ExtEntry {
    int prio = 0;
    std::string tag, fmt, arg;
};
std::vector<ExtEntry> g_ext;

extern "C" int RecAndroidLogPrint(int prio, const char* tag,
                                  const char* fmt, ...) {
    const char* arg = nullptr;
    if (fmt && std::strstr(fmt, "%s")) {
        va_list ap;
        va_start(ap, fmt);
        arg = va_arg(ap, const char*);
        va_end(ap);
    }
    g_ext.push_back({prio, tag ? tag : "<null>",
                     fmt ? fmt : "<null>",
                     arg ? arg : "<null>"});
    return 4242;
}

// Slot GOT DT_JMPREL per nama simbol (pola wave26,
// disederhanakan ke satu nama). Gagal = nullptr.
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
        if (ok && slot) *slot = old; // halaman tetap RW di fork child
        ok = false;
    }
};

std::vector<ExtEntry> runExtensions(ExtFn fn) {
    g_ext.clear();
    std::string longTok(500, 'x');
    std::string withLong = longTok + " short";
    fn(nullptr);
    fn("");
    fn("GL_OES_texture");
    fn("  GL_A  GL_B\tGL_C\nGL_D\rGL_E:GL_F ");
    fn(":");
    fn("a:b:c");
    fn("one\ttwo\nthree");
    fn(withLong.c_str());
    fn("%s%d%n");
    fn("trailing ");
    fn(" leading");
    return g_ext;
}

} // namespace wave37

DT_TEST(wave37, w37_nvlog_default,
        "_Z12NVDefaultLog11ENVLogLevelPKcS1_S1_z") {
    using namespace wave37;
    Side o, r;
    if (!resolve(c, o, r)) return;
    LogResult ro = runDefault(o);
    LogResult rr = runDefault(r);
    compareLog(c, ro.entries, rr.entries, ro.outputs, rr.outputs,
               "w37 NVDefaultLog log perekam");
    // Model: 9 (mask255) + 0 + 2 + 1 + 1 + 2 = 15 entri.
    c.expectEq((long)ro.entries.size(), 15L,
               "w37 NVDefaultLog jumlah entri model");
    expectEntry(c, ro.entries, 0, 1, "TAG", "dbg", "v=42",
                "w37 model dbg");
    expectEntry(c, ro.entries, 3, 8, "warn-tag", "w",
                "0000dead 1.500 z", "w37 model warn");
    expectEntry(c, ro.entries, 8, -1, "TAG", "neg",
                "neg and 255", "w37 model neg");
    expectEntry(c, ro.entries, 9, 4, "TAG", "only-info", "yes",
                "w37 model mask4");
    expectEntry(c, ro.entries, 11, 64, "TAG", "bit64", "yes64",
                "w37 model mask64");
    c.check(ro.entries.size() > 13 &&
                ro.entries[13].details.size() == 2003,
            "w37 model long details");
}

DT_TEST(wave37, w37_nvlog_levels,
        "_Z17NVDefaultLogDebugPKcS0_z",
        "_Z17NVDefaultLogTracePKcS0_z",
        "_Z16NVDefaultLogInfoPKcS0_z",
        "_Z16NVDefaultLogWarnPKcS0_z",
        "_Z17NVDefaultLogErrorPKcS0_z",
        "_Z17NVDefaultLogFatalPKcS0_z") {
    using namespace wave37;
    Side o, r;
    if (!resolve(c, o, r)) return;
    long probeO[5] = {}, probeR[5] = {};
    LogResult ro = runLevels(o, c, probeO);
    LogResult rr = runLevels(r, c, probeR);
    compareLog(c, ro.entries, rr.entries, ro.outputs, rr.outputs,
               "w37 NVDefaultLog level log perekam");
    for (int i = 0; i < 5; ++i)
        c.expectEq(probeO[i], probeR[i], "w37 probe mask A/B");
    // Model: 1 kosong + 6 level + 0 mask0 + 2 + 1 = 10.
    c.expectEq((long)ro.entries.size(), 10L,
               "w37 level jumlah entri model");
    expectEntry(c, ro.entries, 0, 1, "Log", "", "",
                "w37 model dbg kosong");
    expectEntry(c, ro.entries, 1, 1, "Log", "t1", "debug 1",
                "w37 model debug");
    expectEntry(c, ro.entries, 2, 2, "Log", "t6", "trace z",
                "w37 model trace");
    expectEntry(c, ro.entries, 3, 4, "Log", "t2", "info two",
                "w37 model info");
    expectEntry(c, ro.entries, 4, 8, "Log", "t3", "warn",
                "w37 model warn");
    expectEntry(c, ro.entries, 5, 16, "Log", "t4",
                "error dead", "w37 model error");
    expectEntry(c, ro.entries, 6, 32, "Log", "t5", "fatal",
                "w37 model fatal");
    expectEntry(c, ro.entries, 9, 2, "Log", "t6", "trace on",
                "w37 model trace mask2");
}

DT_TEST(wave37, w37_nvlog_file, "_Z9NVLogFilePKc") {
    using namespace wave37;
    Side o, r;
    if (!resolve(c, o, r)) return;
    // Pointer sink awal = default masing-masing sisi
    // (keadaan fork segar); bila tidak, capture di bawah
    // bukan sink default dan case gagal eksplisit.
    c.check((void*)o.savedMsg ==
                c.origFn("_Z19NVDefaultLogMessage11ENVLogLevel"
                         "PKcS1_S1_"),
            "w37 orig NVLogMessage awal = default");
    c.check((void*)r.savedMsg ==
                c.revFn("_Z19NVDefaultLogMessage11ENVLogLevel"
                        "PKcS1_S1_"),
            "w37 rev NVLogMessage awal = default");
    c.check((void*)o.savedOut ==
                c.origFn("_Z18NVDefaultLogOutputPKc"),
            "w37 orig NVLogOutput awal = default");
    c.check((void*)r.savedOut ==
                c.revFn("_Z18NVDefaultLogOutputPKc"),
            "w37 rev NVLogOutput awal = default");
    FileObs oo = runFile(c, o, "orig");
    FileObs orr = runFile(c, r, "rev");
    c.check(oo.capture == orr.capture, "w37 capture file A/B");
    c.check(oo.capOpen == orr.capOpen && oo.openA == orr.openA &&
                oo.openB == orr.openB &&
                oo.nullKeeps == orr.nullKeeps &&
                oo.failNull == orr.failNull &&
                oo.reopen == orr.reopen &&
                oo.truncZero == orr.truncZero,
            "w37 NVLogFile probe A/B");
    c.check(oo.contentA == orr.contentA &&
                oo.contentB == orr.contentB &&
                oo.contentA2 == orr.contentA2,
            "w37 NVLogFile isi file A/B");
    // Model capture sink default (format NVDefaultLog-
    // Message verified: "%s(%s): %s - %s\n").
    const char* wantCapture =
        "INFO(TAG): message - detail 42 x\n"
        "DEBUG(Log): t1 - debug 1\n"
        "TRACE(Log): t6 - trace z\n"
        "INFO(Log): t2 - info two\n"
        "WARN(Log): t3 - warn\n"
        "ERROR(Log): t4 - error dead\n"
        "FATAL(Log): t5 - fatal\n"
        "???():  - kosong\n";
    c.check(oo.capture == wantCapture, "w37 capture model");
    c.check(oo.capOpen && oo.openA && oo.openB && oo.nullKeeps &&
                oo.failNull && oo.reopen && oo.truncZero,
            "w37 NVLogFile probe model");
    c.check(oo.contentA == "one\n" && oo.contentB == "two\n" &&
                oo.contentA2 == "again\n",
            "w37 NVLogFile isi model");
}

DT_TEST(wave37, w37_log_extensions,
        "_ZL20logExtensionsStringsPKc") {
    using namespace wave37;
    ExtFn oFn, rFn;
    if (!c.pair("_ZL20logExtensionsStringsPKc", oFn, rFn)) return;
    void** oSlot = findGotSlot((void*)oFn, "__android_log_print");
    void** rSlot = findGotSlot((void*)rFn, "__android_log_print");
    c.check(oSlot != nullptr, "w37 slot GOT orig __android_log_print");
    c.check(rSlot != nullptr, "w37 slot GOT rev __android_log_print");
    if (!oSlot || !rSlot) return;
    GotPatch po, pr;
    bool okO = po.apply(oSlot, (void*)&RecAndroidLogPrint);
    bool okR = pr.apply(rSlot, (void*)&RecAndroidLogPrint);
    c.check(okO && okR, "w37 GOT patch __android_log_print");
    if (!okO || !okR) {
        po.restore();
        pr.restore();
        return;
    }
    std::vector<ExtEntry> eo = runExtensions(oFn);
    std::vector<ExtEntry> er = runExtensions(rFn);
    po.restore();
    pr.restore();
    c.expectEq((long)eo.size(), (long)er.size(),
               "w37 logExtensionsStrings jumlah panggilan");
    size_t n = eo.size() < er.size() ? eo.size() : er.size();
    for (size_t i = 0; i < n; ++i)
        c.check(eo[i].prio == er[i].prio && eo[i].tag == er[i].tag &&
                    eo[i].fmt == er[i].fmt && eo[i].arg == er[i].arg,
                "w37 logExtensionsStrings panggilan A/B");
    // Model: 1 + 6 + 3 + 3 + 2 + 1 + 1 + 1 = 18 token.
    c.expectEq((long)eo.size(), 18L,
               "w37 logExtensionsStrings jumlah model");
    if (!eo.empty())
        c.check(eo[0].prio == 2 && eo[0].tag == "nv_syscaps" &&
                    eo[0].fmt == "..> %s" &&
                    eo[0].arg == "GL_OES_texture",
                "w37 logExtensionsStrings model pertama");
    bool sawGlF = false, sawPct = false;
    for (const ExtEntry& e : eo) {
        if (e.arg == "GL_F") sawGlF = true;
        if (e.arg == "%s%d%n") sawPct = true;
    }
    c.check(sawGlF && sawPct, "w37 logExtensionsStrings model token");
}
