// L29_nv_libs — reversed (maks) dari libGTASA.so ab39a4ce… (52 fungsi).
// Sumber: nv_log.cpp, nv_file.cpp, nv_apk_file.cpp, nv_hhdds.cpp, nv_syscaps.cpp
// (AndNSight/OSWrapper). Quirk diberi label TERAMATI/INFERENSI/BELUM TERBUKTI.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>

// ---- eksternal Android/EGL/zlib (stub hanya di tes) ----
struct AAsset;
struct AAssetManager;
struct _jobject;
struct JNIEnvLike { void** functions; }; // vtable JNI; [21]=NewGlobalRef (offset 0xa8 TERAMATI)
extern "C" {
AAsset* AAssetManager_open(AAssetManager*, const char*, int);
AAssetManager* AAssetManager_fromJava(JNIEnvLike*, _jobject*);
void AAsset_close(AAsset*);
int AAsset_read(AAsset*, void*, std::size_t);
long AAsset_getLength(AAsset*);
long AAsset_getRemainingLength(AAsset*);
long AAsset_seek(AAsset*, long, int);
void* eglGetDisplay(void*);
const char* eglQueryString(void*, int);
void* eglGetProcAddress(const char*);
const unsigned char* glGetString(unsigned int);
int __android_log_print(int, const char*, const char*, ...);
void* gzopen(const char*, const char*);
char* gzgets(void*, char*, int);
int gzclose(void*);
}
JNIEnvLike* NVThreadGetCurrentJNIEnv();
// Buffer root storage milik game (TERAMATI via GOT StorageRootBuffer/StorageBaseRootBuffer).
extern char StorageRootBuffer[];
extern char StorageBaseRootBuffer[];

// ---- nv_file ----
struct NvFile { int type; int pad; void* handle; }; // type 1=FILE*, lain=AAsset* (TERAMATI)
bool NvFIsApkFile(void* f);
void* NvFOpen(const char* path, const char* filename, bool a3, bool a4);
void NvFClose(void* f);
long NvFTell(void* f);
std::size_t NvFRead(void* ptr, std::size_t size, std::size_t count, void* f);
int NvFEOF(void* f);
long NvFSize(void* f);
long NvFSeek(void* f, long offset, int whence);
void NvFInit();
int NvFGetc(void* f);
char* NvFGets(char* s, int n, void* f);

// ---- nv_apk_file ----
void NvAPKInit(_jobject* assetManagerObj);
void* NvAPKOpen(const char* filename);
long NvAPKSize(void* a);
std::size_t NvAPKRead(void* ptr, std::size_t size, std::size_t count, void* a);
const char* FindFileName(const char* filename);
void NvAPKClose(void* a);
int NvAPKGetc(void* a);
char* NvAPKGets(char* s, int n, void* a);
int NvAPKEOF(void* a);
long NvAPKSeek(void* a, long offset, int whence);
long NvAPKTell(void* a);

// ---- nv_log ----
enum ENVLogLevel : int {
    NV_LOG_DEBUG = 1, NV_LOG_TRACE = 2, NV_LOG_INFO = 4,
    NV_LOG_WARN = 8, NV_LOG_ERROR = 16, NV_LOG_FATAL = 32,
};
extern long g_NVLogMask; // init 255 (TERAMATI .data)
extern std::FILE* g_NVLogFile;
using NVLogFn = void (*)(const char*, const char*, ...);
extern NVLogFn NVLogDebug, NVLogWarn, NVLogError;
extern const char* (*NVLogMessage)(ENVLogLevel, const char*, const char*, const char*);
extern void (*NVLogOutput)(const char*);
void NVDefaultLog(ENVLogLevel level, const char* tag, const char* message, const char* fmt, ...);
const char* NVDefaultLogMessage(ENVLogLevel level, const char* tag, const char* message, const char* details);
void NVDefaultLogOutput(const char* s);
void NVDefaultLogDebug(const char* tag, const char* fmt, ...);
void NVDefaultLogInfo(const char* tag, const char* fmt, ...);
void NVDefaultLogWarn(const char* tag, const char* fmt, ...);
void NVDefaultLogError(const char* tag, const char* fmt, ...);
void NVDefaultLogFatal(const char* tag, const char* fmt, ...);
void NVDefaultLogTrace(const char* tag, const char* fmt, ...);
void NVLogFile(const char* filename);
void NVLogEnable(ENVLogLevel level, unsigned char enable);
const char* NVLogLevelString(ENVLogLevel level);

// ---- nv_syscaps ----
struct _NvSysCaps { // 0x32c byte (TERAMATI memset 0x32c + offset store)
    char vendor[256];        // +0x000 GL_VENDOR
    char version[256];       // +0x100 GL_VERSION
    char renderer[256];      // +0x200 GL_RENDERER
    unsigned char hasTimer;  // +0x300 eglGetSystemTimeNV berubah
    unsigned char hasS3TC;   // +0x301
    unsigned char hasDepthNonlinear; // +0x302
    unsigned char hasCoverageSample; // +0x303
    unsigned char hasPVRTC;  // +0x304
    unsigned char hasATC;    // +0x305
    unsigned char pad306[2];
    int nvmapTotalMB;        // +0x308
    int nvmapFreeMB;         // +0x30c
    int cpuCount;            // +0x310
    int cpuFreqMHz;          // +0x314
    int vfpVersion;          // +0x318 (3/4)
    int cpuArchitecture;     // +0x31c
    int cpuPart;             // +0x320
    unsigned char hasNeon;   // +0x324
    unsigned char isTegra;   // +0x325
    unsigned char tegraNeon; // +0x326 INFERENSI nama
    unsigned char tegraFast; // +0x327 INFERENSI nama
    int memTotalMB;          // +0x328
};
static_assert(sizeof(_NvSysCaps) == 0x32c, "NvSysCaps layout");
void nvGetSystemCapabilities(_NvSysCaps* caps, bool queryGL);
int charIsSeparator(char c);
const char* findDataNextToken(const char* data);
const char* findDataMatch(const char* data, const char* needle);
const char* findDataString(const char* data, const char* needle, int length);
const char* findDataStringEOL(const char* data, const char* needle);
int readDataFile(const char* filename, char* buffer, std::size_t size);
void logExtensionsStrings(const char* extensions); // asli static (_ZL)

// ---- nv_hhdds ----
struct NVHHDDSImage { // 0x7b0 byte (TERAMATI)
    int width, height;       // +0x00
    int components;          // +0x08
    int type;                // +0x0c GL type
    int bytesPerPixel;       // +0x10 (DXT: 1)
    int compressed;          // +0x14
    int numMipmaps;          // +0x18
    int cubemap;             // +0x1c
    int format;              // +0x20 GL format
    int hasAlpha;            // +0x24 INFERENSI nama
    unsigned char* data;     // +0x28 blok tunggal
    unsigned char* mipData[96]; // +0x30 [face*numMips+mip], 6*16
    int mipSize[96];         // +0x330
    int mipWidth[96];        // +0x4b0
    int mipHeight[96];       // +0x630
};
static_assert(sizeof(NVHHDDSImage) == 0x7b0, "NVHHDDSImage layout");
struct DXTColBlock { unsigned char bytes[16]; };
NVHHDDSImage* NVHHDDSLoad(const char* filename, int flip);
void NVHHDDSFree(NVHHDDSImage* image);
NVHHDDSImage* NVHHDDSAlloc();
unsigned char* NVHHDDSAllocData(NVHHDDSImage* image);
NVHHDDSImage* NVCompressToDXT(NVHHDDSImage* src, int format, int generateMipmaps);
std::uint32_t TexelToColor8888(void* texel); // asli static; pakai s_srcFormat/s_srcType global
void NVCompressFlush();
void flip_blocks_dxtc1(DXTColBlock* blocks, int count); // asli static, blok 8B
void flip_blocks_dxtc3(DXTColBlock* blocks, int count); // asli static, blok 16B
void flip_blocks_dxtc5(DXTColBlock* blocks, int count); // asli static, blok 16B
