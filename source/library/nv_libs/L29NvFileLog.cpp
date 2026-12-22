// L29_nv_libs — implementasi dari disassembly (lihat header).
#include "L29NvFileLog.h"
#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include <unistd.h>

namespace {
// assetsFiles: {int capacity; int count; const char** names} @0x8b6098 (TERAMATI)
struct AssetsFiles { int capacity = 0; int count = 0; const char** names = nullptr; };
// asm label = nama lokal asli: chunk L44 (OSWrapperInt ctor)
// dan adapter wave26 (rev__ZL11assetsFiles) mengikat storage
// yang sama ini; tanpa label definisi anonymous-namespace
// terpecah compiler jadi .0/.1/.2 dan referensi L44 menjadi
// stub .comm terpisah.
AssetsFiles assetsFiles asm("_ZL11assetsFiles");
AAssetManager* s_manager = nullptr; // @0x8b60b0
bool ReadApkAsZip = false;         // static lokal NvFOpen @0x8b8280
char baseRoot[128] = {};           // static lokal NvFOpen @0x8b8200 (128B s.d. ReadApkAsZip)
int baseRootIndex = -1;            // static lokal NvFOpen, init -1 (.data TERAMATI)
char foundToken[128] = {};         // @0x8bc4a0, sebelum findStringTempData
char findStringTempData[4096] = {};// @0x8bc520 INFERENSI ukuran
const char separators[] = " \t\n\r\0:"; // 6 char termasuk NUL+':' (TERAMATI .data)
// asm label = nama lokal asli (@0x8b8488/@0x8b8490); volatile pada
// size agar store s_tempStorageSize=0 di NVCompressFlush (orig 52B,
// str wzr sesudah delete[]) tidak tereliminasi compiler -- tanpa
// volatile rev hanya 44B dan size lama tertinggal (wave137).
unsigned char* s_tempStorage asm("_ZL13s_tempStorage");
volatile int s_tempStorageSize asm("_ZL17s_tempStorageSize");
int s_srcFormat = 0, s_srcType = 0;

const char* canonicalAssetName(const char* name) {
    for (int i = 0; i < assetsFiles.count; i++)
        if (!strcasecmp(name, assetsFiles.names[i])) return assetsFiles.names[i];
    return name;
}
void assetsPush(const char* name) {
    // pertumbuhan TERAMATI: cap baru = ((count+1)*4)/3 + 3
    if (assetsFiles.capacity < assetsFiles.count + 1) {
        int cap = ((assetsFiles.count + 1) * 4) / 3 + 3;
        auto* nn = (const char**)std::malloc(cap * sizeof(char*));
        if (assetsFiles.names) {
            std::memcpy(nn, assetsFiles.names, assetsFiles.count * sizeof(char*));
            std::free(assetsFiles.names);
        }
        assetsFiles.capacity = cap;
        assetsFiles.names = nn;
    }
    assetsFiles.names[assetsFiles.count++] = name;
}
// min(bytes, remaining) dengan perbandingan 32-bit.
// TERAMATI disasm ab39a4ce NvFRead 0x31C488/NvAPKRead
// 0x327640/NvAPKInit 0x3273D4: urutan panggilan persis
// getLength, getLength, getRemainingLength dengan
// avail = remaining - b + a (batch42: rev lama hanya
// getLength+getRemaining, log beda @7 NvAPKInit).
long assetClamp(AAsset* a, std::size_t bytes) {
    long first = AAsset_getLength(a);
    long second = AAsset_getLength(a);
    long rem = AAsset_getRemainingLength(a);
    std::int32_t want = (std::int32_t)bytes;
    std::int32_t avail = (std::int32_t)(rem - second + first);
    return (std::int32_t)(want > avail ? avail : want);
}
} // namespace

// ================= nv_file =================
bool NvFIsApkFile(void* f) { return ((NvFile*)f)->type != 1; }

void* NvFOpen(const char* path, const char* filename, bool a3, bool a4) {
    auto* file = (NvFile*)std::malloc(16);
    char buf[512];
    if (path) {
        std::sprintf(buf, "%s/%s%s", StorageRootBuffer, path, filename);
        file->type = 0;
        // asset hanya bila !ReadApkAsZip && a4 && !a3 (TERAMATI)
        if (!ReadApkAsZip && a4 && !a3) {
            file->handle = AAssetManager_open(s_manager, canonicalAssetName(filename), 0);
            if (file->handle) return file;
        }
    } else if (filename[0] == '/') {
        if (std::strstr(filename, "/data/app")) {
            ReadApkAsZip = true;
            std::memcpy(buf, filename, std::strlen(filename) + 1);
        } else {
            if (baseRootIndex == -1) {
                const char* p = std::strstr(StorageRootBuffer, "/Android");
                if (!p) p = std::strstr(StorageRootBuffer, "/android");
                if (p) {
                    baseRootIndex = int(p - StorageRootBuffer);
                    std::strncpy(baseRoot, StorageRootBuffer, baseRootIndex);
                    baseRoot[baseRootIndex] = 0;
                } else {
                    std::strcpy(baseRoot, StorageBaseRootBuffer);
                    baseRootIndex = int(std::strlen(baseRoot));
                }
            }
            std::sprintf(buf, "%s/%s", baseRoot, filename);
        }
        file->type = 0;
    } else {
        std::sprintf(buf, "%s%s", StorageRootBuffer, filename);
        file->type = 0;
        // Batch52 koreksi batch51: disasm orig NvFOpen
        // 0x31bbe4 membuktikan cabang relatif tanpa path
        // langsung fopen storage, TANPA percobaan asset.
        // Asset attempt batch50 berasal dari panggilan
        // kedua OS_FileOpen NvFOpen(BasePath,...) cabang
        // path!=nullptr di atas; akar bedanya kondisi
        // panggilan pertama OS_FileOpen yang terbalik.
    }
    file->handle = std::fopen(buf, "rb");
    if (file->handle) { file->type = 1; return file; }
    std::free(file);
    return nullptr;
}

void NvFClose(void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) std::fclose((std::FILE*)file->handle);
    else AAsset_close((AAsset*)file->handle);
    std::free(file);
}
long NvFTell(void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return std::ftell((std::FILE*)file->handle);
    auto* a = (AAsset*)file->handle;
    return AAsset_getLength(a) - AAsset_getRemainingLength(a);
}
std::size_t NvFRead(void* ptr, std::size_t size, std::size_t count, void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return std::fread(ptr, size, count, (std::FILE*)file->handle);
    auto* a = (AAsset*)file->handle;
    int read = AAsset_read(a, ptr, (std::size_t)assetClamp(a, size * count));
    return (std::size_t)(std::int32_t)read / (size ? size : 1); // size 0 -> pembagi 1 (TERAMATI)
}
int NvFEOF(void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return std::feof((std::FILE*)file->handle);
    auto* a = (AAsset*)file->handle;
    long pos = AAsset_getLength(a) - AAsset_getRemainingLength(a);
    return (unsigned long)pos >= (unsigned long)AAsset_getLength(a) ? 1 : 0;
}
long NvFSize(void* f) {
    auto* file = (NvFile*)f;
    if (file->type != 1) return AAsset_getLength((AAsset*)file->handle);
    auto* fp = (std::FILE*)file->handle;
    long pos = std::ftell(fp);
    std::fseek(fp, 0, SEEK_END);
    long size = std::ftell(fp);
    std::fseek(fp, (std::int32_t)pos, SEEK_SET); // sxtw pos (TERAMATI)
    return (std::int32_t)size;
}
long NvFSeek(void* f, long offset, int whence) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return (std::int32_t)std::fseek((std::FILE*)file->handle, offset, whence);
    return AAsset_seek((AAsset*)file->handle, offset, whence) == -1 ? -1 : 0;
}
void NvFInit() {} // ret kosong (TERAMATI)
int NvFGetc(void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return std::fgetc((std::FILE*)file->handle);
    unsigned char c = 0; // asli: byte stack tak terinisialisasi bila EOF (quirk TERAMATI)
    AAsset_read((AAsset*)file->handle, &c, 1);
    return c;
}
char* NvFGets(char* s, int n, void* f) {
    auto* file = (NvFile*)f;
    if (file->type == 1) return std::fgets(s, n, (std::FILE*)file->handle);
    return NvAPKGets(s, n, file->handle);
}

// ================= nv_apk_file =================
void NvAPKInit(_jobject* assetManagerObj) {
    JNIEnvLike* env = NVThreadGetCurrentJNIEnv();
    using NewGlobalRefFn = _jobject* (*)(JNIEnvLike*, _jobject*);
    _jobject* global = ((NewGlobalRefFn)env->functions[21])(env, assetManagerObj);
    s_manager = AAssetManager_fromJava(env, global);
    AAsset* asset = AAssetManager_open(s_manager, canonicalAssetName("assetfile.txt"), 0);
    if (!asset) return;
    long len = AAsset_getLength(asset);
    char* buf = (char*)std::malloc(len + 1);
    AAsset_read(asset, buf, (std::size_t)assetClamp(asset, (std::size_t)len));
    assetsFiles.count = 0;
    const char* lineStart = buf;
    bool lastWasSep = false;
    for (long i = 0; i < len; i++) {
        if (buf[i] == '\r' || buf[i] == '\n') {
            buf[i] = 0;
            if (!lastWasSep) assetsPush(lineStart);
            lineStart = buf + i + 1;
            lastWasSep = true;
        } else lastWasSep = false;
    }
    // TERAMATI quirk: syarat baris terakhir `buf - lineStart < 3` selalu benar
    // untuk lineStart>=buf, jadi baris tanpa newline penutup tidak pernah masuk.
    if (buf - lineStart >= 3) { buf[len] = 0; assetsPush(lineStart); }
}
void* NvAPKOpen(const char* filename) {
    return AAssetManager_open(s_manager, canonicalAssetName(filename), 0);
}
long NvAPKSize(void* a) { return AAsset_getLength((AAsset*)a); }
std::size_t NvAPKRead(void* ptr, std::size_t size, std::size_t count, void* a) {
    auto* asset = (AAsset*)a;
    int read = AAsset_read(asset, ptr, (std::size_t)assetClamp(asset, size * count));
    return (std::size_t)(std::int32_t)read / (size ? size : 1);
}
const char* FindFileName(const char* filename) { return canonicalAssetName(filename); }
void NvAPKClose(void* a) { AAsset_close((AAsset*)a); }
int NvAPKGetc(void* a) {
    unsigned char c = 0; // quirk EOF sama seperti NvFGetc
    AAsset_read((AAsset*)a, &c, 1);
    return c;
}
char* NvAPKGets(char* s, int n, void* a) {
    char* p = s;
    while (n > 1 && !NvAPKEOF(a)) {
        AAsset_read((AAsset*)a, p, 1);
        char c = *p++;
        n = (c == '\n') ? 0 : n - 1;
    }
    *p = 0;
    return s; // tidak pernah nullptr (TERAMATI)
}
int NvAPKEOF(void* a) {
    auto* asset = (AAsset*)a;
    long pos = AAsset_getLength(asset) - AAsset_getRemainingLength(asset);
    return (unsigned long)pos >= (unsigned long)AAsset_getLength(asset) ? 1 : 0;
}
long NvAPKSeek(void* a, long offset, int whence) {
    return AAsset_seek((AAsset*)a, offset, whence) == -1 ? -1 : 0;
}
long NvAPKTell(void* a) {
    auto* asset = (AAsset*)a;
    return AAsset_getLength(asset) - AAsset_getRemainingLength(asset);
}

// ================= nv_log =================
long g_NVLogMask = 255;
std::FILE* g_NVLogFile = nullptr;
NVLogFn NVLogDebug = NVDefaultLogDebug;
NVLogFn NVLogWarn = NVDefaultLogWarn;
NVLogFn NVLogError = NVDefaultLogError;
const char* (*NVLogMessage)(ENVLogLevel, const char*, const char*, const char*) = NVDefaultLogMessage;
void (*NVLogOutput)(const char*) = NVDefaultLogOutput;

const char* NVLogLevelString(ENVLogLevel level) {
    switch (level) {
        case NV_LOG_DEBUG: return "DEBUG";
        case NV_LOG_TRACE: return "TRACE";
        case NV_LOG_INFO: return "INFO";
        case NV_LOG_WARN: return "WARN";
        case NV_LOG_ERROR: return "ERROR";
        case NV_LOG_FATAL: return "FATAL";
        default: return "???";
    }
}
const char* NVDefaultLogMessage(ENVLogLevel level, const char* tag, const char* message, const char* details) {
    static char s_FormattedMesage[16384]; // ejaan asli (simbol TERAMATI)
    const std::size_t limit = 0x3f9c;
    std::size_t tagLen = std::strlen(tag);
    if (tagLen > limit) tag = "(Tag too big)";
    std::size_t msgLen = std::strlen(message) + tagLen;
    if (msgLen > limit) message = "(Message too long)";
    if (msgLen + std::strlen(details) > limit) details = "(Details too long)";
    std::sprintf(s_FormattedMesage, "%s(%s): %s - %s\n",
                 NVLogLevelString(level), tag, message, details);
    NVLogOutput(s_FormattedMesage);
    return s_FormattedMesage;
}
void NVDefaultLogOutput(const char* s) {
    std::printf("%s", s);
    if (g_NVLogFile) { std::fputs(s, g_NVLogFile); std::fflush(g_NVLogFile); }
}
namespace {
void defaultLogV(ENVLogLevel level, const char* tag, const char* message, const char* fmt, va_list ap) {
    char buf[16384] = {};
    if (g_NVLogMask & level) {
        std::vsprintf(buf, fmt, ap); // asli vsprintf tanpa batas (TERAMATI)
        NVLogMessage(level, tag, message, buf);
    }
}
void levelLogV(ENVLogLevel level, const char* tag, const char* fmt, va_list ap) {
    char buf[16384] = {};
    if (g_NVLogMask & level) {
        std::vsprintf(buf, fmt, ap);
        NVLogMessage(level, "Log", tag, buf);
    }
}
} // namespace
void NVDefaultLog(ENVLogLevel level, const char* tag, const char* message, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); defaultLogV(level, tag, message, fmt, ap); va_end(ap);
}
#define LEVEL_LOG(name, level) \
    void name(const char* tag, const char* fmt, ...) { \
        va_list ap; va_start(ap, fmt); levelLogV(level, tag, fmt, ap); va_end(ap); }
LEVEL_LOG(NVDefaultLogDebug, NV_LOG_DEBUG)
LEVEL_LOG(NVDefaultLogTrace, NV_LOG_TRACE)
LEVEL_LOG(NVDefaultLogInfo, NV_LOG_INFO)
LEVEL_LOG(NVDefaultLogWarn, NV_LOG_WARN)
LEVEL_LOG(NVDefaultLogError, NV_LOG_ERROR)
LEVEL_LOG(NVDefaultLogFatal, NV_LOG_FATAL)
#undef LEVEL_LOG
void NVLogFile(const char* filename) {
    if (g_NVLogFile) std::fclose(g_NVLogFile);
    // TERAMATI quirk: filename nullptr -> g_NVLogFile tidak di-nol-kan (dangling).
    if (filename) g_NVLogFile = std::fopen(filename, "w");
}
void NVLogEnable(ENVLogLevel level, unsigned char enable) {
    if (enable) g_NVLogMask |= level;
    else g_NVLogMask &= ~(long)level;
}

// ================= nv_syscaps helpers =================
int charIsSeparator(char c) {
    for (int i = 0; i < 6; i++) if (separators[i] == c) return 1;
    return 0;
}
const char* findDataNextToken(const char* data) {
    const char* p = data;
    // shortcut berkomentar: asli membaca melewati NUL (NUL termasuk separator);
    // di sini berhenti di NUL agar tidak out-of-bounds.
    while (*p && charIsSeparator(*p)) p++;
    const char* start = p;
    while (*p && !charIsSeparator(*p)) p++;
    std::size_t len = std::size_t(p - start);
    std::strncpy(foundToken, start, len);
    foundToken[len] = 0;
    return foundToken;
}
const char* findDataMatch(const char* data, const char* needle) {
    if (!*data || !*needle) return nullptr; // needle kosong -> nullptr (TERAMATI)
    const char* m = std::strstr(data, needle);
    return m;
}
const char* findDataString(const char* data, const char* needle, int length) {
    // TERAMATI disasm 0x331cb8 persis:
    // - (int)strlen(needle) > length: null.
    // - strstr dari search; null -> null. Match boleh jauh di
    //   luar length (NVIDIA len=6 hit).
    // - match diterima bila (m==data atau separator sebelum)
    //   DAN separator sesudah.
    // - match ditolak: lanjut dari m+nlen hanya bila
    //   (int)(m+nlen-data)+nlen <= length; bila tidak, match
    //   yang ditolak itu TETAP dikembalikan (x0=m di jalur
    //   ret 0x331dd0). Ini menjelaskan r10 bounds: "abc"
    //   len=4 (after='X', 3+3>4) dan "xyz" len=14 orig hit,
    //   serta GL_ len=3/6/64 hit tapi len=1000 null
    //   (lanjut -> strstr berikutnya null).
    int nlen = (int)std::strlen(needle);
    if (nlen == 0) return nullptr; // needle kosong: search tak maju (loop)
    if (nlen > length) return nullptr;
    const char* search = data;
    for (;;) {
        const char* m = std::strstr(search, needle);
        if (!m) return nullptr;
        bool prevOk = (m == data) || charIsSeparator(m[-1]);
        const char* after = m + nlen;
        if (prevOk && charIsSeparator(*after)) return m;
        if ((int)(after - data) + nlen > length) return m;
        search = after;
    }
}
namespace {
std::size_t lineLength(const char* s) { // sampai \0/\n/\r (mask 0x2401 TERAMATI)
    std::size_t n = 0;
    while (s[n] && s[n] != '\n' && s[n] != '\r') n++;
    return n;
}
} // namespace
const char* findDataStringEOL(const char* data, const char* needle) {
    std::size_t len = lineLength(data);
    std::strncpy(findStringTempData, data, len);
    findStringTempData[len] = 0;
    return findDataString(findStringTempData, needle, (int)len);
}
int readDataFile(const char* filename, char* buffer, std::size_t size) {
    if (!filename || !buffer || !size) return -1;
    std::FILE* fp = std::fopen(filename, "r");
    if (!fp) return -1;
    std::size_t read = std::fread(buffer, 1, size, fp);
    std::fclose(fp);
    buffer[size - 1] = 0;
    return (int)read;
}
void logExtensionsStrings(const char* extensions) {
    // Batch63 TERAMATI orig 0x331eec: panjang token
    // diinkremen SEBELUM cek separator, jadi token yang
    // disalin+di-log ikut memuat karakter separatornya
    // (mis. "..> EGL_KHR_image " dengan spasi akhir);
    // token terakhir tanpa separator apa adanya, dan
    // separator di posisi pertama jadi token 1 char.
    if (!extensions) return;
    const char* p = extensions;
    char token[4096];
    while (*p) {
        const char* start = p;
        std::size_t len = 0;
        while (p[len]) {
            ++len;
            if (charIsSeparator(p[len - 1])) break;
        }
        if (len >= sizeof token) len = sizeof token - 1;
        std::strncpy(token, start, len);
        token[len] = 0;
        __android_log_print(2, "nv_syscaps", "..> %s", token);
        p += len;
    }
}

namespace {
// fopen+fread(4096)+fclose pola berulang syscaps; -1 bila fopen gagal.
long readSysFile(const char* path, char* buf) {
    std::FILE* fp = std::fopen(path, "r");
    if (!fp) return -1;
    std::size_t n = std::fread(buf, 1, 4096, fp);
    std::fclose(fp);
    buf[4095] = 0;
    return (long)n;
}
bool lenIn(long n, long lo, long hi) { // (unsigned)(n-lo) <= hi-lo (TERAMATI)
    return (unsigned long)(n - lo) <= (unsigned long)(hi - lo);
}
int ceilDivPow2(int v, int shift) { // (v + 2^s-1)>>s untuk v>=0, v>>s untuk v<0
    int add = (1 << shift) - 1;
    return (v < 0 ? v : v + add) >> shift;
}
} // namespace

void nvGetSystemCapabilities(_NvSysCaps* caps, bool queryGL) {
    if (!caps) return;
    std::memset(caps, 0, sizeof(*caps));
    char buf[4096];
    if (queryGL) {
        void* display = eglGetDisplay(nullptr);
        __android_log_print(2, "nv_syscaps", "!!> EGL_EXTENSIONS:\n");
        logExtensionsStrings(eglQueryString(display, 0x3055));
        __android_log_print(2, "nv_syscaps", "!!> GL_EXTENSIONS:\n");
        const char* extensions = (const char*)glGetString(0x1f03);
        logExtensionsStrings(extensions);
        // shortcut: asli strncpy dari hasil glGetString tanpa cek nullptr.
        auto copyGL = [](char* dst, unsigned int name) {
            const char* s = (const char*)glGetString(name);
            std::strncpy(dst, s ? s : "", 255);
            dst[255] = 0;
        };
        copyGL(caps->vendor, 0x1f00);
        copyGL(caps->renderer, 0x1f01);
        copyGL(caps->version, 0x1f02);
        using TimeFn = std::uint64_t (*)();
        auto freqFn = (TimeFn)eglGetProcAddress("eglGetSystemTimeFrequencyNV");
        auto timeFn = (TimeFn)eglGetProcAddress("eglGetSystemTimeNV");
        if (freqFn && timeFn && freqFn()) {
            std::uint64_t t1 = timeFn();
            usleep(2000);
            if (timeFn() != t1) caps->hasTimer = 1;
        }
        if (extensions) {
            if (std::strstr(extensions, "GL_EXT_texture_compression_s3tc")) caps->hasS3TC = 1;
            if (std::strstr(extensions, "GL_NV_depth_nonlinear")) caps->hasDepthNonlinear = 1;
            if (std::strstr(extensions, "GL_NV_coverage_sample")) caps->hasCoverageSample = 1;
            if (std::strstr(extensions, "GL_IMG_texture_compression_pvrtc")) caps->hasPVRTC = 1;
            if (std::strstr(extensions, "GL_AMD_compressed_ATC_texture")) caps->hasATC = 1;
        }
    }
    long n = readSysFile("/sys/devices/system/cpu/present", buf);
    if (n >= 0 && lenIn(n, 2, 15)) {
        const char* token = findDataNextToken(buf);
        if (std::strlen(token) == 1) caps->cpuCount = 1;
        else {
            int v = std::atoi(token + 2); // lewati "0-" (TERAMATI)
            caps->cpuCount = (v + 1 <= 1) ? 1 : v + 1;
        }
    }
    n = readSysFile("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", buf);
    if (n >= 0 && lenIn(n, 4, 15)) {
        int khz = std::atoi(buf);
        caps->cpuFreqMHz = khz < 1000 ? 0 : khz / 1000;
    }
    n = readSysFile("/proc/cpuinfo", buf);
    if (n >= 11) {
        if (const char* features = findDataString(buf, "Features", (int)n)) {
            if (findDataStringEOL(features, "neon")) caps->hasNeon = 1;
            if (findDataStringEOL(features, "vfpv4")) caps->vfpVersion = 4;
            else if (findDataStringEOL(features, "vfpv3")) caps->vfpVersion = 3;
        }
        // shortcut: asli deref hasil findDataString tanpa cek nullptr di sini.
        char arch[32] = {}, part[32] = {};
        if (const char* p = findDataString(buf, "CPU architecture", (int)n))
            std::strcpy(arch, findDataNextToken(p + 16));
        if (const char* p = findDataString(buf, "CPU part", (int)n))
            std::strcpy(part, findDataNextToken(p + 8));
        if (arch[0] && part[0]) {
            caps->cpuArchitecture = (int)std::strtol(arch, nullptr, 0);
            caps->cpuPart = (int)std::strtol(part, nullptr, 0);
        }
    }
    n = readSysFile("/proc/meminfo", buf);
    if (n >= 11) {
        if (const char* p = findDataString(buf, "MemTotal:", (int)n))
            caps->memTotalMB = ceilDivPow2(std::atoi(findDataNextToken(p + 9)), 10);
    }
    if (void* gz = gzopen("/proc/config.gz", "r")) {
        char line[512];
        int archTegra = 0, tegra = 0;
        while (gzgets(gz, line, 512)) {
            if (line[0] == '#' || !std::strstr(line, "=y")) continue;
            if (std::strstr(line, "CONFIG_ARCH_TEGRA")) archTegra++;
            if (std::strstr(line, "CONFIG_TEGRA")) tegra++;
        }
        if (tegra >= 3 && archTegra >= 1) caps->isTegra = 1;
        gzclose(gz);
    }
    if (caps->isTegra) {
        if (caps->hasNeon) caps->tegraNeon = 1;
        if (caps->vfpVersion > 3 ||
            ((unsigned)(caps->cpuPart & ~1) <= 9 && caps->cpuArchitecture >= 8))
            caps->tegraFast = 1;
    }
    auto nvmapMB = [&](const char* platform, const char* virt, int& dst) {
        long m = readSysFile(platform, buf);
        if (m < 0) m = readSysFile(virt, buf);
        if (m >= 0 && lenIn(m, 4, 15)) {
            int v = std::atoi(buf);
            dst = v < 0x100000 ? 0 : ceilDivPow2(v, 20);
        }
    };
    nvmapMB("/sys/devices/platform/tegra-nvmap/misc/nvmap/heap-generic-0/total_size",
            "/sys/devices/virtual/misc/nvmap/heap-generic-0/total_size", caps->nvmapTotalMB);
    nvmapMB("/sys/devices/platform/tegra-nvmap/misc/nvmap/heap-generic-0/free_size",
            "/sys/devices/virtual/misc/nvmap/heap-generic-0/free_size", caps->nvmapFreeMB);
}

// ================= nv_hhdds =================
NVHHDDSImage* NVHHDDSAlloc() {
    auto* image = new NVHHDDSImage;
    std::memset(image, 0, sizeof(*image));
    return image;
}
void NVHHDDSFree(NVHHDDSImage* image) {
    if (!image) return;
    delete[] image->data;
    delete image;
}
unsigned char* NVHHDDSAllocData(NVHHDDSImage* image) {
    if (!image) return nullptr;
    int faces = image->cubemap ? 6 : 1;
    int total = 0, index = 0;
    for (int face = 0; face < faces; face++) {
        int w = image->width, h = image->height;
        for (int mip = 0; mip < image->numMipmaps; mip++, index++) {
            int size;
            if (image->compressed) {
                int bw = ((w < 0 ? w + 6 : w + 3) >> 2); // ceil(w/4) pola asli
                int bh = ((h < 0 ? h + 6 : h + 3) >> 2);
                size = bw * bh * (image->format == 0x83f1 ? 8 : 16);
            } else size = w * h * image->bytesPerPixel;
            image->mipSize[index] = size;
            image->mipWidth[index] = w;
            image->mipHeight[index] = h;
            total += size;
            w = (w == 1) ? 1 : w >> 1;
            h = (h == 1) ? 1 : h >> 1;
        }
    }
    image->data = new unsigned char[total];
    image->mipData[0] = image->data;
    int count = faces * image->numMipmaps;
    for (int i = 1; i < count; i++)
        image->mipData[i] = image->mipData[i - 1] + image->mipSize[i - 1];
    return image->data;
}
// flip vertikal per blok: tukar baris indeks 2-bit (DXT1, blok 8B)
void flip_blocks_dxtc1(DXTColBlock* blocks, int count) {
    for (int i = 0; i < count; i++) {
        unsigned char* b = blocks[i].bytes;
        std::swap(b[4], b[7]); std::swap(b[5], b[6]);
    }
}
// DXT3: tukar baris alpha 16-bit + baris indeks (blok 16B)
void flip_blocks_dxtc3(DXTColBlock* blocks, int count) {
    for (int i = 0; i < count; i++) {
        unsigned char* b = blocks[i].bytes;
        auto swap16 = [&](int x, int y) {
            std::uint16_t t; std::memcpy(&t, b + x, 2);
            std::memcpy(b + x, b + y, 2); std::memcpy(b + y, &t, 2);
        };
        swap16(0, 6); swap16(2, 4);
        std::swap(b[12], b[15]); std::swap(b[13], b[14]);
    }
}
// DXT5: balik urutan 4 baris indeks alpha 3-bit + baris indeks warna.
// Implementasi semantik dari bit-twiddle asli (TERAMATI pola bfi/bfxil).
void flip_blocks_dxtc5(DXTColBlock* blocks, int count) {
    for (int i = 0; i < count; i++) {
        unsigned char* b = blocks[i].bytes;
        std::uint64_t alpha;
        std::memcpy(&alpha, b, 8);
        std::uint64_t idx = alpha >> 16; // 16 indeks 3-bit
        std::uint64_t flipped = 0;
        for (int row = 0; row < 4; row++)
            for (int col = 0; col < 4; col++) {
                std::uint64_t v = (idx >> (3 * (row * 4 + col))) & 7;
                flipped |= v << (3 * ((3 - row) * 4 + col));
            }
        alpha = (alpha & 0xffff) | (flipped << 16);
        std::memcpy(b, &alpha, 8);
        std::swap(b[12], b[15]); std::swap(b[13], b[14]);
    }
}
std::uint32_t TexelToColor8888(void* texel) {
    // hasil 0xAABBGGRR (TERAMATI packing bfi); format/type dari global s_src*
    unsigned int r = 0, g = 0, b = 0, a = 0;
    auto* p = (unsigned char*)texel;
    if (s_srcType == 0x1401) { // UNSIGNED_BYTE
        switch (s_srcFormat) {
            case 0x1906: a = p[0]; break;                              // ALPHA
            case 0x1907: r = p[0]; g = p[1]; b = p[2]; a = 0xff; break; // RGB
            case 0x1908: r = p[0]; g = p[1]; b = p[2]; a = p[3]; break; // RGBA
            case 0x1909: r = g = b = p[0]; a = 0xff; break;            // LUMINANCE
            case 0x190a: r = g = b = p[0]; a = p[1]; break;            // LUMINANCE_ALPHA
            default: NVLogError("TexelToColor8888", "Unsupported format/type pair [0x%x 0x%x]", s_srcFormat, s_srcType);
        }
    } else if (s_srcType == 0x8033 && s_srcFormat == 0x1908) { // 4444
        std::uint16_t v; std::memcpy(&v, p, 2);
        r = (v >> 8) & 0xf0; g = (v >> 4) & 0xf0; b = v & 0xf0; a = (v << 4) & 0xff;
    } else if (s_srcType == 0x8363 && s_srcFormat == 0x1907) { // 565
        std::uint16_t v; std::memcpy(&v, p, 2);
        r = (v >> 8) & 0xf8; g = (v >> 3) & 0xfc; b = (v << 3) & 0xff; a = 0xff;
    } else if (s_srcType == 0x8034 && s_srcFormat == 0x1908) { // 5551
        std::uint16_t v; std::memcpy(&v, p, 2);
        r = (v >> 8) & 0xf8; g = (v >> 3) & 0xf8; b = (v << 2) & 0xf8; a = (v & 1) ? 0xff : 0; // batch65: mask pre-shift orig 0x3fff8, bit alpha tak masuk blue
    } else {
        NVLogError("TexelToColor8888", "Unsupported format/type pair [0x%x 0x%x]", s_srcFormat, s_srcType);
    }
    return (a << 24) | (b << 16) | (g << 8) | r;
}
void NVCompressFlush() {
    delete[] s_tempStorage;
    s_tempStorage = nullptr;
    s_tempStorageSize = 0;
}

namespace {
std::uint32_t rd32(const unsigned char* p) { std::uint32_t v; std::memcpy(&v, p, 4); return v; }
void flipVertical(NVHHDDSImage* image, int index, int w, int h) {
    unsigned char* data = image->mipData[index];
    if (image->compressed) {
        int bw = (w + 3) >> 2, bh = (h + 3) >> 2;
        int blockSize = image->format == 0x83f1 ? 8 : 16;
        auto* tmp = new unsigned char[bw * blockSize];
        using FlipFn = void (*)(DXTColBlock*, int);
        FlipFn flip = image->format == 0x83f1 ? flip_blocks_dxtc1
                    : image->format == 0x83f2 ? flip_blocks_dxtc3 : flip_blocks_dxtc5;
        for (int row = 0; row < bh / 2; row++) {
            unsigned char* top = data + row * bw * blockSize;
            unsigned char* bottom = data + (bh - 1 - row) * bw * blockSize;
            flip((DXTColBlock*)top, bw);
            flip((DXTColBlock*)bottom, bw);
            std::memcpy(tmp, top, bw * blockSize);
            std::memcpy(top, bottom, bw * blockSize);
            std::memcpy(bottom, tmp, bw * blockSize);
        }
        if (bh & 1) flip((DXTColBlock*)(data + (bh / 2) * bw * blockSize), bw);
        delete[] tmp;
    } else {
        int rowSize = w * image->bytesPerPixel;
        auto* tmp = new unsigned char[rowSize];
        for (int row = 0; row < h / 2; row++) {
            unsigned char* top = data + row * rowSize;
            unsigned char* bottom = data + (h - 1 - row) * rowSize;
            std::memcpy(tmp, top, rowSize);
            std::memcpy(top, bottom, rowSize);
            std::memcpy(bottom, tmp, rowSize);
        }
        delete[] tmp;
    }
}
} // namespace

NVHHDDSImage* NVHHDDSLoad(const char* filename, int flip) {
    NVLogDebug("NVHHDDSLoad", "NVHHDDSLoad file: %s", filename);
    void* file = NvFOpen("", filename, false, true);
    if (!file) {
        NVLogWarn("NVHHDDSLoad", "Could not open file: %s", filename);
        return nullptr;
    }
    auto fail = [&](NVHHDDSImage* image) {
        NvFClose(file);
        if (image) NVHHDDSFree(image);
        return (NVHHDDSImage*)nullptr;
    };
    unsigned char magic[4] = {}, header[124] = {};
    NvFRead(magic, 1, 4, file);
    if (rd32(magic) != 0x20534444) { // "DDS "
        NVLogError("NVHHDDSLoad", "!> No DDS marker in file header: %s", filename);
        return fail(nullptr);
    }
    auto* image = NVHHDDSAlloc();
    NvFRead(header, 124, 1, file);
    std::uint32_t flags = rd32(header + 4), height = rd32(header + 8), width = rd32(header + 12);
    std::uint32_t pitch = rd32(header + 16), depth = rd32(header + 20), mipCount = rd32(header + 24);
    std::uint32_t pfFlags = rd32(header + 76), fourcc = rd32(header + 80), bitCount = rd32(header + 84);
    std::uint32_t maskR = rd32(header + 88), maskG = rd32(header + 92);
    std::uint32_t maskB = rd32(header + 96), maskA = rd32(header + 100);
    std::uint32_t caps2 = rd32(header + 108);
    int originFlag = 0; // w24: cubemap / penanda pitch ajaib (TERAMATI)
    if (caps2 & 0x200) {
        if (~caps2 & 0xfc00) {
            NVLogError("NVHHDDSLoad", "Attempt to load cubemap that doesn't contain all faces (unsupported..) from: %s", filename);
            return fail(image);
        }
        originFlag = 1;
        image->cubemap = 1;
    }
    if ((caps2 & 0x200000) && depth) {
        NVLogError("NVHHDDSLoad", "Attempt to load a volume image (currently not supported..) from: %s", filename);
        return fail(image);
    }
    int swapRB = 0;
    bool supported = true;
    if (pfFlags & 0x4) { // FOURCC
        image->compressed = 1;
        // +0x10/+0x0c tetap 0 untuk DXT (TERAMATI)
        image->components = 4;
        if (fourcc == 0x31545844) { image->format = 0x83f1; image->hasAlpha = 0; }      // DXT1
        else if (fourcc == 0x33545844) { image->format = 0x83f2; image->hasAlpha = 1; } // DXT3
        else if (fourcc == 0x35545844) { image->format = 0x83f3; image->hasAlpha = 1; } // DXT5
        else {
            NVLogError("NVHHDDSLoad", "Unsupported FOURCC code = [0x%x], from file: %s", fourcc, filename);
            return fail(image);
        }
    } else if (bitCount == 32) {
        image->components = 4; image->type = 0x1401; image->bytesPerPixel = 4;
        image->format = 0x1908; image->hasAlpha = 1;
        if (maskR == 0xff && maskG == 0xff00 && maskB == 0xff0000 && maskA == 0xff000000) swapRB = 0;
        else if (maskR == 0xff0000 && maskG == 0xff00 && maskB == 0xff && maskA == 0xff000000) swapRB = 1;
        else supported = false;
    } else if (bitCount == 8) {
        image->components = 1; image->type = 0x1401; image->bytesPerPixel = 1;
        if (maskR == 0xff && !maskG && !maskB && !maskA) { image->format = 0x1909; image->hasAlpha = 0; }
        else if (!maskR && !maskG && !maskB && maskA == 0xff) { image->format = 0x1906; image->hasAlpha = 1; }
        else supported = false;
    } else if (bitCount == 16) {
        image->bytesPerPixel = 2;
        if (maskR == 0xf800 && maskG == 0x7e0 && maskB == 0x1f && !maskA) {
            image->components = 3; image->type = 0x8363; image->format = 0x1907; image->hasAlpha = 0;
        } else if (maskA == 0xff00 && maskR == 0xff && maskB == 0xff && (maskG == 0xff || !maskG)) {
            // dua kombinasi mask LA diterima (TERAMATI)
            image->components = 2; image->type = 0x1401; image->format = 0x190a; image->hasAlpha = 1;
        } else supported = false;
    } else supported = false;
    if (!supported) {
        NVLogError("NVHHDDSLoad", "Image data is not DXTC or supported RGB(A) format: %s", filename);
        return fail(image);
    }
    if (!(flags & 0x80000))
        originFlag = (pitch == 0x0f71f66ed) ? 1 : originFlag + 1;
    image->width = (int)width;
    image->height = (int)height;
    image->numMipmaps = (flags & 0x20000) ? (int)mipCount : 1;
    if (image->numMipmaps >= 17) {
        NVLogError("NVHHDDSLoad", "Too many mipmaps (image->numMipmaps = %d) in file: %s\nIncrease NVHHDDS_MAX_MIPMAPS (== %d) in nvhhdds.h",
                   image->numMipmaps, filename, 16);
        return fail(image);
    }
    NVHHDDSAllocData(image);
    if (!image->data) {
        NVLogError("NVHHDDSLoad", "Failed to allocate memory block for image data storage: %s", filename);
        return fail(image);
    }
    int faces = image->cubemap ? 6 : 1;
    for (int face = 0; face < faces; face++) {
        int w = image->width, h = image->height;
        for (int mip = 0; mip < image->numMipmaps; mip++) {
            int index = face * image->numMipmaps + mip;
            NvFRead(image->mipData[index], image->mipSize[index], 1, file);
            if (originFlag != (flip != 0)) flipVertical(image, index, w, h);
            w = std::max(w >> 1, 1);
            h = std::max(h >> 1, 1);
            if (image->compressed) { w = std::max(w, 4); h = std::max(h, 4); }
        }
    }
    if (swapRB) {
        for (int face = 0; face < faces; face++) {
            int w = image->width, h = image->height;
            for (int mip = 0; mip < image->numMipmaps; mip++) {
                unsigned char* data = image->mipData[face * image->numMipmaps + mip];
                for (int i = 0; i < w * h; i++) std::swap(data[i * 4], data[i * 4 + 2]);
                w = std::max(w >> 1, 1); h = std::max(h >> 1, 1);
            }
        }
    }
    NvFClose(file);
    return image;
}

namespace {
// Encoder DXT standar (shortcut berkomentar: pemilihan endpoint asli
// 8996B tidak direplikasi bit-exact; format blok & alur mip TERAMATI).
std::uint16_t to565(unsigned int r, unsigned int g, unsigned int b) {
    return std::uint16_t(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
void from565(std::uint16_t v, int& r, int& g, int& b) {
    r = ((v >> 11) & 31) << 3; g = ((v >> 5) & 63) << 2; b = (v & 31) << 3;
}
void encodeColorBlock(const std::uint32_t px[16], unsigned char* out, bool dxt1) {
    int minR = 255, minG = 255, minB = 255, maxR = 0, maxG = 0, maxB = 0;
    for (int i = 0; i < 16; i++) {
        int r = px[i] & 0xff, g = (px[i] >> 8) & 0xff, b = (px[i] >> 16) & 0xff;
        minR = std::min(minR, r); maxR = std::max(maxR, r);
        minG = std::min(minG, g); maxG = std::max(maxG, g);
        minB = std::min(minB, b); maxB = std::max(maxB, b);
    }
    std::uint16_t c0 = to565(maxR, maxG, maxB), c1 = to565(minR, minG, minB);
    if (dxt1 && c0 <= c1) std::swap(c0, c1);
    int pal[4][3];
    from565(c0, pal[0][0], pal[0][1], pal[0][2]);
    from565(c1, pal[1][0], pal[1][1], pal[1][2]);
    for (int k = 0; k < 3; k++) {
        pal[2][k] = (2 * pal[0][k] + pal[1][k]) / 3;
        pal[3][k] = (pal[0][k] + 2 * pal[1][k]) / 3;
    }
    std::memcpy(out, &c0, 2); std::memcpy(out + 2, &c1, 2);
    std::uint32_t indices = 0;
    for (int i = 0; i < 16; i++) {
        int r = px[i] & 0xff, g = (px[i] >> 8) & 0xff, b = (px[i] >> 16) & 0xff;
        int best = 0, bestDist = 1 << 30;
        for (int k = 0; k < 4; k++) {
            int dr = r - pal[k][0], dg = g - pal[k][1], db = b - pal[k][2];
            int d = dr * dr + dg * dg + db * db;
            if (d < bestDist) { bestDist = d; best = k; }
        }
        indices |= std::uint32_t(best) << (2 * i);
    }
    std::memcpy(out + 4, &indices, 4);
}
void encodeBlock(const std::uint32_t px[16], unsigned char* out, int format) {
    if (format == 0x83f1) { encodeColorBlock(px, out, true); return; }
    if (format == 0x83f2) { // DXT3 alpha 4-bit eksplisit
        for (int i = 0; i < 8; i++)
            out[i] = (unsigned char)(((px[i * 2] >> 28) & 0xf) | ((px[i * 2 + 1] >> 24) & 0xf0));
        encodeColorBlock(px, out + 8, false);
        return;
    }
    // DXT5 alpha endpoint + indeks 3-bit
    int minA = 255, maxA = 0;
    for (int i = 0; i < 16; i++) {
        int a = int(px[i] >> 24);
        minA = std::min(minA, a); maxA = std::max(maxA, a);
    }
    out[0] = (unsigned char)(maxA); out[1] = (unsigned char)(minA);
    int pal[8] = {maxA, minA};
    for (int k = 1; k <= 6; k++) pal[k + 1] = ((7 - k) * maxA + k * minA) / 7;
    std::uint64_t indices = 0;
    for (int i = 0; i < 16; i++) {
        int a = int(px[i] >> 24), best = 0, bestDist = 1 << 30;
        for (int k = 0; k < 8; k++) {
            int d = std::abs(a - pal[k]);
            if (d < bestDist) { bestDist = d; best = k; }
        }
        indices |= std::uint64_t(best) << (3 * i);
    }
    std::memcpy(out + 2, &indices, 6);
    encodeColorBlock(px, out + 8, false);
}
int texelStride() { // GetTexelAddress inlined (TERAMATI)
    if (s_srcType == 0x8033 || s_srcType == 0x8034 || s_srcType == 0x8363) return 2;
    if (s_srcType != 0x1401) return 0;
    switch (s_srcFormat) {
        case 0x1906: case 0x1909: return 1;
        case 0x190a: return 2;
        case 0x1907: return 3;
        case 0x1908: return 4;
        default: return 0;
    }
}
} // namespace

NVHHDDSImage* NVCompressToDXT(NVHHDDSImage* src, int format, int generateMipmaps) {
    if (!src) return nullptr;
    if (src->cubemap) {
        NVLogError("NVCompressToDXT", "!> Error: cubemap compression not yet supported.");
        return nullptr;
    }
    s_srcFormat = src->format;
    s_srcType = src->type;
    auto* dst = NVHHDDSAlloc();
    dst->width = src->width;
    dst->height = src->height;
    dst->components = 4; dst->type = 0x1401; dst->bytesPerPixel = 1; dst->compressed = 1;
    dst->format = format;
    if (src->numMipmaps >= 2) dst->numMipmaps = src->numMipmaps;
    else if (generateMipmaps) {
        int m = std::max(src->width, src->height), levels = 0;
        while (m) { levels++; m >>= 1; }
        dst->numMipmaps = levels ? levels : 1;
    } else dst->numMipmaps = 1;
    if (!src->mipData[0]) { NVHHDDSFree(dst); return nullptr; }
    NVHHDDSAllocData(dst);
    if (!dst->data) {
        NVLogError("NVCompressToDXT", "!> Error allocating DXT conversion buffer");
        NVHHDDSFree(dst);
        return nullptr;
    }
    int stride = texelStride();
    int w = src->width, h = src->height;
    // sumber mip berjalan sebagai RGBA8888 hasil decode (shortcut: asli
    // downsample dalam format sumber ke s_tempStorage).
    std::uint32_t* current = nullptr;
    for (int mip = 0; mip < dst->numMipmaps; mip++) {
        NVLogDebug("NVCompressToDXT", "processing mip level %d, %dx%d", mip, w, h);
        if (!current) {
            const unsigned char* srcData = (mip == 0 || !generateMipmaps || src->numMipmaps >= 2)
                ? src->mipData[mip] : nullptr;
            if (!srcData) break;
            current = new std::uint32_t[w * h];
            for (int i = 0; i < w * h; i++)
                current[i] = stride ? TexelToColor8888((void*)(srcData + i * stride)) : 0;
        }
        int bw = (w + 3) >> 2, bh = (h + 3) >> 2;
        int blockSize = format == 0x83f1 ? 8 : 16;
        for (int by = 0; by < bh; by++)
            for (int bx = 0; bx < bw; bx++) {
                std::uint32_t px[16];
                for (int y = 0; y < 4; y++)
                    for (int x = 0; x < 4; x++) {
                        int sx = std::min(bx * 4 + x, w - 1), sy = std::min(by * 4 + y, h - 1);
                        px[y * 4 + x] = current[sy * w + sx];
                    }
                encodeBlock(px, dst->mipData[mip] + (by * bw + bx) * blockSize, format);
            }
        NVLogDebug("NVCompressToDXT", "Finished dxt mipmap %d (finish size %d)", mip, dst->mipSize[mip]);
        if (mip + 1 >= dst->numMipmaps) break;
        int nw = std::max(w >> 1, 1), nh = std::max(h >> 1, 1);
        if (generateMipmaps && src->numMipmaps < 2) {
            auto* next = new std::uint32_t[nw * nh];
            for (int y = 0; y < nh; y++)
                for (int x = 0; x < nw; x++) {
                    unsigned int sum[4] = {};
                    for (int dy = 0; dy < 2; dy++)
                        for (int dx = 0; dx < 2; dx++) {
                            std::uint32_t c = current[std::min(y * 2 + dy, h - 1) * w + std::min(x * 2 + dx, w - 1)];
                            sum[0] += c & 0xff; sum[1] += (c >> 8) & 0xff;
                            sum[2] += (c >> 16) & 0xff; sum[3] += c >> 24;
                        }
                    next[y * nw + x] = (sum[3] / 4 << 24) | (sum[2] / 4 << 16) | (sum[1] / 4 << 8) | (sum[0] / 4);
                }
            // s_tempStorage dipakai sebagai penampung mip hasil generate (TERAMATI)
            delete[] s_tempStorage;
            s_tempStorageSize = nw * nh * 4;
            s_tempStorage = new unsigned char[s_tempStorageSize];
            std::memcpy(s_tempStorage, next, s_tempStorageSize);
            delete[] current;
            current = next;
        } else {
            delete[] current;
            current = nullptr;
            if (src->numMipmaps <= mip + 1 || !src->mipData[mip + 1]) break;
        }
        w = nw; h = nh;
    }
    delete[] current;
    NVLogDebug("NVCompressToDXT", "Finished DXT compression.");
    return dst;
}
