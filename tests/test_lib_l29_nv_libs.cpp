// Tes L29_nv_libs — stub eksternal Android/EGL/zlib hanya di sini.
#include "../source/library/nv_libs/L29NvFileLog.h"
#include <cassert>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <iostream>

char StorageRootBuffer[512] = {};
char StorageBaseRootBuffer[512] = {};

// ---- stub AAsset ----
struct AAsset { std::string data; long pos = 0; };
struct AAssetManager { int dummy; };
static std::map<std::string, std::string> g_assets;
static AAssetManager g_manager;
extern "C" {
AAsset* AAssetManager_open(AAssetManager*, const char* name, int) {
    auto it = g_assets.find(name);
    if (it == g_assets.end()) return nullptr;
    return new AAsset{it->second, 0};
}
AAssetManager* AAssetManager_fromJava(JNIEnvLike*, _jobject*) { return &g_manager; }
void AAsset_close(AAsset* a) { delete a; }
int AAsset_read(AAsset* a, void* buf, std::size_t n) {
    long avail = (long)a->data.size() - a->pos;
    if (avail <= 0) return 0;
    long r = std::min<long>(avail, (long)n);
    std::memcpy(buf, a->data.data() + a->pos, r);
    a->pos += r;
    return (int)r;
}
long AAsset_getLength(AAsset* a) { return (long)a->data.size(); }
long AAsset_getRemainingLength(AAsset* a) { return (long)a->data.size() - a->pos; }
long AAsset_seek(AAsset* a, long off, int whence) {
    long np = whence == SEEK_SET ? off : whence == SEEK_CUR ? a->pos + off : (long)a->data.size() + off;
    if (np < 0) return -1;
    a->pos = np;
    return np;
}
void* eglGetDisplay(void*) { return (void*)1; }
const char* eglQueryString(void*, int) { return "EGL_KHR_image EGL_NV_system_time"; }
static std::uint64_t fakeFreq() { return 1000000; }
static std::uint64_t fakeTime() { static std::uint64_t t = 0; return t += 5000; }
void* eglGetProcAddress(const char* name) {
    if (!std::strcmp(name, "eglGetSystemTimeFrequencyNV")) return (void*)fakeFreq;
    if (!std::strcmp(name, "eglGetSystemTimeNV")) return (void*)fakeTime;
    return nullptr;
}
const unsigned char* glGetString(unsigned int name) {
    switch (name) {
        case 0x1f00: return (const unsigned char*)"TestVendor";
        case 0x1f01: return (const unsigned char*)"TestRenderer";
        case 0x1f02: return (const unsigned char*)"OpenGL ES 3.0";
        case 0x1f03: return (const unsigned char*)"GL_EXT_texture_compression_s3tc GL_IMG_texture_compression_pvrtc";
    }
    return nullptr;
}
static int g_androidLogs = 0;
int __android_log_print(int, const char*, const char*, ...) { g_androidLogs++; return 0; }
void* gzopen(const char*, const char*) { return nullptr; }
char* gzgets(void*, char*, int) { return nullptr; }
int gzclose(void*) { return 0; }
}
static _jobject* fakeNewGlobalRef(JNIEnvLike*, _jobject* o) { return o; }
JNIEnvLike* NVThreadGetCurrentJNIEnv() {
    static void* fns[32] = {};
    fns[21] = (void*)fakeNewGlobalRef;
    static JNIEnvLike env{fns};
    return &env;
}

static std::string g_logCapture;
static void captureOutput(const char* s) { g_logCapture += s; }

static void writeDds(const char* path, int w, int h, std::uint32_t pfFlags, std::uint32_t fourcc,
                     std::uint32_t bitCount, const std::uint32_t masks[4],
                     const std::vector<unsigned char>& data, std::uint32_t mipCount = 1) {
    std::FILE* fp = std::fopen(path, "wb");
    auto put32 = [&](std::uint32_t v) { std::fwrite(&v, 4, 1, fp); };
    std::fwrite("DDS ", 1, 4, fp);
    put32(124); put32(mipCount > 1 ? 0x20000 : 0); put32(h); put32(w);
    put32(0); put32(0); put32(mipCount);
    for (int i = 0; i < 11; i++) put32(0);
    put32(32); put32(pfFlags); put32(fourcc); put32(bitCount);
    for (int i = 0; i < 4; i++) put32(masks[i]);
    put32(0x1000); put32(0); put32(0); put32(0); put32(0);
    std::fwrite(data.data(), 1, data.size(), fp);
    std::fclose(fp);
}

int main() {
    // ---- nv_apk_file / NvAPKInit ----
    g_assets["assetfile.txt"] = "Tex/A.dds\r\n\r\nB.txt\nlast-no-newline";
    g_assets["Tex/A.dds"] = "hello\nworld";
    g_assets["B.txt"] = "B!";
    NvAPKInit(nullptr);
    assert(!std::strcmp(FindFileName("tex/a.DDS"), "Tex/A.dds"));
    assert(!std::strcmp(FindFileName("b.txt"), "B.txt"));
    // quirk TERAMATI: baris terakhir tanpa newline tidak masuk daftar
    assert(!std::strcmp(FindFileName("last-no-newline"), "last-no-newline"));
    void* apk = NvAPKOpen("TEX/A.DDS");
    assert(apk && NvAPKSize(apk) == 11 && NvAPKTell(apk) == 0 && !NvAPKEOF(apk));
    char line[32];
    assert(!std::strcmp(NvAPKGets(line, 32, apk), "hello\n"));
    assert(NvAPKGetc(apk) == 'w');
    assert(NvAPKSeek(apk, 0, SEEK_SET) == 0);
    char buf[16] = {};
    assert(NvAPKRead(buf, 1, 5, apk) == 5 && !std::memcmp(buf, "hello", 5));
    assert(NvAPKSeek(apk, -1, SEEK_SET) == -1);
    NvAPKSeek(apk, 0, SEEK_END);
    assert(NvAPKEOF(apk) == 1);
    NvAPKClose(apk);

    // ---- nv_file ----
    NvFInit();
    std::strcpy(StorageRootBuffer, "/tmp/l29test");
    std::system("mkdir -p /tmp/l29test");
    { std::FILE* fp = std::fopen("/tmp/l29test/plain.txt", "wb"); std::fputs("filedata\n", fp); std::fclose(fp); }
    void* f = NvFOpen("", "plain.txt", false, false); // a4=false -> fopen
    assert(f && !NvFIsApkFile(f));
    assert(NvFSize(f) == 9);
    assert(NvFRead(buf, 1, 4, f) == 4 && NvFTell(f) == 4);
    assert(NvFSeek(f, 0, SEEK_SET) == 0 && NvFGetc(f) == 'f');
    assert(!std::strcmp(NvFGets(line, 32, f), "iledata\n"));
    assert(NvFEOF(f) == 0);
    NvFClose(f);
    void* af = NvFOpen("", "B.txt", false, true); // asset
    assert(af && NvFIsApkFile(af));
    assert(NvFSize(af) == 2 && NvFRead(buf, 1, 2, af) == 2 && !std::memcmp(buf, "B!", 2));
    assert(NvFEOF(af) == 1 && NvFTell(af) == 2);
    assert(NvFSeek(af, 0, SEEK_SET) == 0 && NvFGetc(af) == 'B');
    assert(!std::strcmp(NvFGets(line, 32, af), "!"));
    NvFClose(af);
    assert(NvFOpen("", "tidak-ada.bin", false, false) == nullptr);

    // ---- nv_log ----
    assert(!std::strcmp(NVLogLevelString(NV_LOG_DEBUG), "DEBUG"));
    assert(!std::strcmp(NVLogLevelString(NV_LOG_FATAL), "FATAL"));
    assert(!std::strcmp(NVLogLevelString((ENVLogLevel)3), "???"));
    auto* savedOutput = NVLogOutput;
    NVLogOutput = captureOutput;
    g_logCapture.clear();
    NVDefaultLog(NV_LOG_INFO, "Tag", "Msg", "x=%d", 42);
    assert(g_logCapture == "INFO(Tag): Msg - x=42\n");
    g_logCapture.clear();
    NVDefaultLogDebug("D", "dbg %d", 1);
    NVDefaultLogTrace("T", "trc");
    NVDefaultLogInfo("I", "inf");
    NVDefaultLogWarn("W", "wrn");
    NVDefaultLogError("E", "err");
    NVDefaultLogFatal("F", "ftl");
    assert(g_logCapture.find("DEBUG(Log): D - dbg 1") != std::string::npos);
    assert(g_logCapture.find("FATAL(Log): F - ftl") != std::string::npos);
    NVLogEnable(NV_LOG_DEBUG, 0);
    g_logCapture.clear();
    NVDefaultLogDebug("D", "hidden");
    assert(g_logCapture.empty());
    NVLogEnable(NV_LOG_DEBUG, 1);
    const char* msg = NVDefaultLogMessage(NV_LOG_WARN, "T", "M", "details");
    assert(std::strstr(msg, "WARN(T): M - details"));
    NVLogOutput = savedOutput;
    NVDefaultLogOutput(""); // printf kosong + tanpa file
    NVLogFile("/tmp/l29test/log.txt");
    NVDefaultLogOutput("halo\n");
    NVLogFile("/tmp/l29test/log2.txt"); // tutup lama, buka baru
    NVDefaultLogOutput("kedua\n");
    { std::FILE* fp = std::fopen("/tmp/l29test/log.txt", "r"); char b[16] = {}; std::fread(b, 1, 15, fp); std::fclose(fp);
      assert(!std::strcmp(b, "halo\n")); }

    // ---- nv_syscaps helpers ----
    assert(charIsSeparator(' ') && charIsSeparator(':') && charIsSeparator('\0') && !charIsSeparator('x'));
    assert(!std::strcmp(findDataNextToken("  abc def"), "abc"));
    assert(findDataMatch("hello world", "world") != nullptr);
    assert(findDataMatch("hello", "") == nullptr);
    const char* cpuinfo = "Features : neon vfpv4\nCPU architecture: 8\n";
    assert(findDataString(cpuinfo, "Features", (int)std::strlen(cpuinfo)) == cpuinfo);
    assert(findDataString(cpuinfo, "neon", (int)std::strlen(cpuinfo)) != nullptr);
    // prev bukan separator, tapi quirk batas asli (disasm 0x331cb8):
    // match ditolak hanya dilanjutkan bila (after-data)+nlen <= length;
    // di sini (5)+4=9 > 6, jadi match yang ditolak tetap dikembalikan.
    const char* xneon = "xneon ";
    assert(findDataString(xneon, "neon", 6) == xneon + 1);
    // length cukup (9): pencarian lanjut, strstr berikutnya null ->
    // prev bukan separator benar-benar ditolak.
    assert(findDataString(xneon, "neon", 9) == nullptr);
    assert(findDataStringEOL(cpuinfo, "vfpv4") != nullptr);
    assert(findDataStringEOL(cpuinfo, "architecture") == nullptr);
    { char rb[64]; assert(readDataFile("/tmp/l29test/plain.txt", rb, 64) == 9);
      assert(readDataFile(nullptr, rb, 64) == -1);
      assert(readDataFile("/tmp/l29test/tidak-ada", rb, 64) == -1); }
    int logsBefore = g_androidLogs;
    logExtensionsStrings("GL_A GL_B  GL_C");
    assert(g_androidLogs == logsBefore + 3);
    logExtensionsStrings(nullptr);
    _NvSysCaps caps;
    nvGetSystemCapabilities(&caps, true);
    assert(!std::strcmp(caps.vendor, "TestVendor"));
    assert(!std::strcmp(caps.renderer, "TestRenderer"));
    assert(!std::strcmp(caps.version, "OpenGL ES 3.0"));
    assert(caps.hasS3TC == 1 && caps.hasPVRTC == 1 && caps.hasATC == 0);
    assert(caps.hasTimer == 1);
    nvGetSystemCapabilities(&caps, false);
    assert(caps.vendor[0] == 0);
    nvGetSystemCapabilities(nullptr, true);

    // ---- nv_hhdds ----
    std::uint32_t rgbaMasks[4] = {0xff, 0xff00, 0xff0000, 0xff000000};
    std::vector<unsigned char> rgba(4 * 4 * 4);
    for (int i = 0; i < 16; i++) { rgba[i*4] = 255; rgba[i*4+1] = 0; rgba[i*4+2] = 0; rgba[i*4+3] = 255; }
    writeDds("/tmp/l29test/red.dds", 4, 4, 0x41, 0, 32, rgbaMasks, rgba);
    NVHHDDSImage* img = NVHHDDSLoad("red.dds", 1);
    assert(img && img->width == 4 && img->height == 4 && img->format == 0x1908);
    assert(img->numMipmaps == 1 && img->mipSize[0] == 64 && img->data[0] == 255);
    NVHHDDSImage* dxt1 = NVCompressToDXT(img, 0x83f1, 1);
    assert(dxt1 && dxt1->compressed == 1 && dxt1->numMipmaps == 3); // 4,2,1
    assert(dxt1->mipSize[0] == 8);
    std::uint16_t c0; std::memcpy(&c0, dxt1->mipData[0], 2);
    assert(c0 == 0xf800); // merah murni
    NVHHDDSImage* dxt3 = NVCompressToDXT(img, 0x83f2, 0);
    assert(dxt3 && dxt3->numMipmaps == 1 && dxt3->mipSize[0] == 16);
    assert(dxt3->mipData[0][0] == 0xff); // alpha 4-bit penuh
    NVHHDDSImage* dxt5 = NVCompressToDXT(img, 0x83f3, 0);
    assert(dxt5 && dxt5->mipData[0][0] == 255 && dxt5->mipData[0][1] == 255);
    // s_srcFormat/Type kini RGBA/UNSIGNED_BYTE dari compress terakhir
    unsigned char texel[4] = {10, 20, 30, 40};
    assert(TexelToColor8888(texel) == 0x281e140au);
    NVCompressFlush();
    NVHHDDSFree(dxt1); NVHHDDSFree(dxt3); NVHHDDSFree(dxt5);
    assert(NVCompressToDXT(nullptr, 0x83f1, 0) == nullptr);
    // DXT1 DDS langsung
    std::uint32_t noMasks[4] = {};
    std::vector<unsigned char> dxtData = {0x00, 0xf8, 0x1f, 0x00, 0, 0, 0, 0};
    writeDds("/tmp/l29test/dxt1.dds", 4, 4, 0x4, 0x31545844, 0, noMasks, dxtData);
    NVHHDDSImage* dimg = NVHHDDSLoad("dxt1.dds", 1);
    assert(dimg && dimg->compressed == 1 && dimg->format == 0x83f1 && dimg->mipSize[0] == 8);
    NVHHDDSFree(dimg);
    assert(NVHHDDSLoad("tidak-ada.dds", 0) == nullptr);
    NVHHDDSImage* alloc = NVHHDDSAlloc();
    alloc->width = 8; alloc->height = 8; alloc->numMipmaps = 2;
    alloc->compressed = 1; alloc->format = 0x83f1;
    assert(NVHHDDSAllocData(alloc) == alloc->data);
    assert(alloc->mipSize[0] == 32 && alloc->mipSize[1] == 8);
    assert(alloc->mipData[1] == alloc->data + 32);
    NVHHDDSFree(alloc);
    NVHHDDSFree(nullptr);
    assert(NVHHDDSAllocData(nullptr) == nullptr);
    // flip blocks
    DXTColBlock b1{}; b1.bytes[4] = 1; b1.bytes[5] = 2; b1.bytes[6] = 3; b1.bytes[7] = 4;
    flip_blocks_dxtc1(&b1, 1);
    assert(b1.bytes[4] == 4 && b1.bytes[5] == 3 && b1.bytes[6] == 2 && b1.bytes[7] == 1);
    DXTColBlock b3{}; b3.bytes[0] = 0x11; b3.bytes[6] = 0x66; b3.bytes[12] = 0xaa; b3.bytes[15] = 0xbb;
    flip_blocks_dxtc3(&b3, 1);
    assert(b3.bytes[0] == 0x66 && b3.bytes[6] == 0x11 && b3.bytes[12] == 0xbb && b3.bytes[15] == 0xaa);
    DXTColBlock b5{}; // alpha indeks baris0 = 1, baris3 = 2
    std::uint64_t alphaIdx = 1 | (std::uint64_t(2) << (3 * 12));
    std::uint64_t alpha = 0x8040 | (alphaIdx << 16);
    std::memcpy(b5.bytes, &alpha, 8);
    b5.bytes[12] = 0xaa; b5.bytes[15] = 0xbb;
    flip_blocks_dxtc5(&b5, 1);
    std::memcpy(&alpha, b5.bytes, 8);
    assert((alpha & 0xffff) == 0x8040);
    assert(((alpha >> 16) & 7) == 2);                       // baris3 -> baris0
    assert(((alpha >> (16 + 3 * 12)) & 7) == 1);            // baris0 -> baris3
    assert(b5.bytes[12] == 0xbb && b5.bytes[15] == 0xaa);
    NVHHDDSFree(img);
    std::cout << "L29 nv_libs: semua tes hijau\n";
    return 0;
}
