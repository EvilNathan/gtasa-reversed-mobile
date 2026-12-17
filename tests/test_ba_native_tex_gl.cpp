// Host tests for BaNativeTexGl (bantexgl.cpp). No device, no
// game process. Already-reversed / external functions get
// weak recording stubs up front so this TU links standalone;
// the strong definitions in their own TUs win when linked
// into the library.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "../source/game/Renderer/BaNativeTexGl.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed / external -----------------
static int32 g_levelsSeq[8];
static int g_levelsCalls = 0;
__attribute__((weak)) int32 RwRasterGetNumLevels(RwRaster*) {
    int32 v = g_levelsSeq[g_levelsCalls < 8 ? g_levelsCalls : 7];
    ++g_levelsCalls;
    return v;
}

static NativeTextureInfo g_info;
static RwPlatformID g_createType;
static RwRaster* g_createRaster = nullptr;
__attribute__((weak)) NativeTextureInfo
CreateTextureData(RwPlatformID withType, RwRaster* forRaster) {
    g_createType = withType;
    g_createRaster = forRaster;
    return g_info;
}

static RwStream* g_stream = (RwStream*)(uintptr_t)0x1000;
static int32 g_hdrType, g_hdrSize;
static uint32 g_hdrVersion, g_hdrBuild;
static bool g_hdrFail = false;
__attribute__((weak)) RwStream*
_rwStreamWriteVersionedChunkHeader(RwStream* stream, int32 type,
                                   int32 size, uint32 version,
                                   uint32 buildNum) {
    g_hdrType = type;
    g_hdrSize = size;
    g_hdrVersion = version;
    g_hdrBuild = buildNum;
    return g_hdrFail ? nullptr : stream;
}

RwStream* RwStreamWrite(RwStream*, const void*, uint32);
static uint8 g_written[512];
static uint32 g_writtenLen = 0;
static int g_writeCalls = 0;
static int g_writeFailAt = -1; // call index to fail, -1 = never
__attribute__((weak)) RwStream*
RwStreamWrite(RwStream* stream, const void* buffer,
              uint32 length) {
    if (g_writeCalls++ == g_writeFailAt)
        return nullptr;
    std::memcpy(g_written + g_writtenLen, buffer, length);
    g_writtenLen += length;
    return stream;
}

static bool g_findOk = true;
static uint32 g_findVersion = 0x36003;
__attribute__((weak)) RwBool RwStreamFindChunk(RwStream*,
                                               uint32 type,
                                               uint32* length,
                                               uint32* version) {
    CHECK(type == 1);
    if (length)
        *length = 0x1234;
    if (version)
        *version = g_findVersion;
    return g_findOk ? 1 : 0;
}

static const uint8* g_readData = nullptr;
static uint32 g_readLen = 0, g_readPos = 0;
__attribute__((weak)) uint32 RwStreamRead(RwStream*, void* data,
                                          uint32 length) {
    uint32 avail = g_readLen - g_readPos;
    uint32 n = length < avail ? length : avail;
    std::memcpy(data, g_readData + g_readPos, n);
    g_readPos += n;
    return n;
}

static RwRaster g_raster;
static RwTexture g_texture;
static uint32 g_rtdId;
static RwBool g_rtdCube;
static bool g_rtdNull = false, g_createTexNull = false;
static int g_destroyCalls = 0;
__attribute__((weak)) RwRaster*
ReadTextureDataRaster(uint32 id, RwStream*, RwBool makeCubeMap) {
    g_rtdId = id;
    g_rtdCube = makeCubeMap;
    return g_rtdNull ? nullptr : &g_raster;
}
__attribute__((weak)) RwTexture* RwTextureCreate(RwRaster* raster) {
    CHECK(raster == &g_raster);
    return g_createTexNull ? nullptr : &g_texture;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster* raster) {
    CHECK(raster == &g_raster);
    ++g_destroyCalls;
    return 1;
}
static char g_setName[64], g_setMask[64];
__attribute__((weak)) RwTexture*
RwTextureSetName(RwTexture* texture, const char* name) {
    std::strncpy(g_setName, name, sizeof(g_setName) - 1);
    return texture;
}
__attribute__((weak)) RwTexture*
RwTextureSetMaskName(RwTexture* texture, const char* name) {
    std::strncpy(g_setMask, name, sizeof(g_setMask) - 1);
    return texture;
}

RwBool _rwOpenGLNativeTextureReadD3D8(void*, void*);
RwBool _rwOpenGLNativeTextureReadXBOX(void*, void*);
static int g_delegate = 0; // 5/8/9 of the last delegate call
__attribute__((weak)) RwBool
_rwOpenGLNativeTextureReadXBOX(void*, void*) {
    g_delegate = 5;
    return 55;
}
__attribute__((weak)) RwBool
_rwOpenGLNativeTextureReadD3D8(void*, void*) {
    g_delegate = 8;
    return 88;
}
__attribute__((weak)) RwBool
_rwOpenGLNativeTextureReadD3D9(void*, void*) {
    g_delegate = 9;
    return 99;
}

// Engine table with the strcpy slot at +0x1E0.
static int g_strcpyCalls = 0;
static char* fakeStrcpy(char* dst, const char* src) {
    ++g_strcpyCalls;
    return std::strcpy(dst, src);
}
static void* g_engine[0x40];
__attribute__((weak)) void* RwEngineInstance = g_engine;

static void resetWrite() {
    g_writtenLen = 0;
    g_writeCalls = 0;
    g_writeFailAt = -1;
    g_hdrFail = false;
    g_strcpyCalls = 0;
    std::memset(g_written, 0xA5, sizeof(g_written));
}

int main() {
    g_engine[0x1E0 / sizeof(void*)] = (void*)&fakeStrcpy;

    // TU globals: .data init values.
    CHECK(es2TextureType == rwID_ES2_UNC);
    CHECK(UncompressedRead == 1 && ClearAfterSwap == 1);
    CHECK(_rwGetES2TextureType() == rwID_ES2_UNC);

    // SetES2TextureType: argument ignored, current global
    // decides. Non-PVR: both cleared, type unchanged.
    _rwSetES2TextureType(rwID_ES2_PVR);
    CHECK(es2TextureType == rwID_ES2_UNC);
    CHECK(UncompressedRead == 0 && ClearAfterSwap == 0);
    // PVR current: only UncompressedRead cleared.
    es2TextureType = rwID_ES2_PVR;
    UncompressedRead = ClearAfterSwap = 1;
    _rwSetES2TextureType(rwID_ES2_DXT);
    CHECK(es2TextureType == rwID_ES2_PVR);
    CHECK(UncompressedRead == 0 && ClearAfterSwap == 1);
    es2TextureType = rwID_ES2_UNC;

    // GetSize: null raster -> 0x6C, no level query.
    RwTexture tex{};
    int32 size = -1;
    g_levelsCalls = 0;
    CHECK(_rwOpenGLNativeTextureGetSize(&size, &tex, 7) == 1);
    CHECK(size == 0x6C && g_levelsCalls == 0);
    // Levels < 1 -> 0x78.
    RwRaster raster{};
    raster.stride = 256;
    raster.height = 128;
    tex.raster = &raster;
    g_levelsSeq[0] = 0;
    g_levelsCalls = 0;
    CHECK(_rwOpenGLNativeTextureGetSize(&size, &tex, 0) == 1);
    CHECK(size == 0x78 && g_levelsCalls == 1);
    g_levelsSeq[0] = -1;
    g_levelsCalls = 0;
    CHECK(_rwOpenGLNativeTextureGetSize(&size, &tex, 0) == 1);
    CHECK(size == 0x78);
    // 3 levels, stride x height halving:
    // 0x78 + 12 + (256*128 + 128*64 + 64*32) = 43148.
    // Level count re-queried after every level (1 + 3 calls).
    for (int i = 0; i < 8; ++i)
        g_levelsSeq[i] = 3;
    g_levelsCalls = 0;
    CHECK(_rwOpenGLNativeTextureGetSize(&size, &tex, 0) == 1);
    CHECK(size == 0x78 + 12 + (256 * 128 + 128 * 64 + 64 * 32));
    CHECK(g_levelsCalls == 4);
    // Count shrinking mid-loop ends the loop early.
    g_levelsSeq[0] = 5;
    g_levelsSeq[1] = 5;
    g_levelsSeq[2] = 2;
    g_levelsCalls = 0;
    CHECK(_rwOpenGLNativeTextureGetSize(&size, &tex, 0) == 1);
    CHECK(size == 0x78 + 8 + (256 * 128 + 128 * 64));
    CHECK(g_levelsCalls == 3);

    // Write: full success path and byte layout.
    std::memset(&tex, 0, sizeof(tex));
    tex.raster = &raster;
    std::strcpy(tex.name, "diffuse");
    std::strcpy(tex.mask, "maskname");
    tex.filterAddressing = 0x12345678;
    g_info = NativeTextureInfo{};
    g_info.numLevels = 3;
    g_info.width = 256;
    g_info.height = 128;
    g_info.format = 0xAABBCCDD;
    g_info.allPixelSize = 5;
    g_info.allPixelData = (uint8*)std::malloc(5);
    std::memcpy(g_info.allPixelData, "PIXEL", 5);
    resetWrite();
    CHECK(_rwOpenGLNativeTextureWrite(g_stream, &tex, 9) == 1);
    CHECK(g_createType == rwID_ES2_UNC);
    CHECK(g_createRaster == &raster);
    CHECK(g_hdrType == 1 && g_hdrSize == 5 + 0x78);
    CHECK(g_hdrVersion == 0x36003 && g_hdrBuild == 0xFFFF);
    CHECK(g_writeCalls == 4 && g_strcpyCalls == 2);
    CHECK(g_writtenLen == 0x20 + 0x40 + 0x18 + 5);
    _rwOpenGLNativeTexture native;
    std::memcpy(&native, g_written, sizeof(native));
    CHECK(native.id == rwID_ES2_UNC);
    CHECK(native.filterMode == 0x78);
    CHECK(native.addressModeU == 6);
    CHECK(native.addressModeV == 5);
    // unused[4] is uninitialised stack in the original: not
    // asserted here.
    CHECK(std::strcmp((char*)g_written + 0x20, "diffuse") == 0);
    CHECK(std::strcmp((char*)g_written + 0x40, "maskname") == 0);
    NativeTextureInfo writtenInfo;
    std::memcpy(&writtenInfo, g_written + 0x60,
                sizeof(writtenInfo));
    CHECK(writtenInfo.numLevels == 3 && writtenInfo.width == 256);
    CHECK(writtenInfo.allPixelSize == 5);
    // The allPixelData pointer value itself is serialised.
    CHECK(writtenInfo.allPixelData == g_info.allPixelData);
    CHECK(std::memcmp(g_written + 0x78, "PIXEL", 5) == 0);
    // allPixelData was freed on success (not reused below).

    // Write: header failure and each write failure return 0
    // and stop at that point (pixel data leaked, as original).
    for (int failAt : {-2, 0, 1, 2, 3}) {
        g_info.allPixelData = (uint8*)std::malloc(5);
        std::memcpy(g_info.allPixelData, "PIXEL", 5);
        resetWrite();
        if (failAt == -2)
            g_hdrFail = true;
        else
            g_writeFailAt = failAt;
        CHECK(_rwOpenGLNativeTextureWrite(g_stream, &tex, 0) == 0);
        CHECK(g_writeCalls == (failAt < 0 ? 0 : failAt + 1));
    }

    // Read: FindChunk failure / version gate.
    RwTexture* outTex = (RwTexture*)(uintptr_t)0xDEAD;
    g_findOk = false;
    CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) == 0);
    CHECK(outTex == (RwTexture*)(uintptr_t)0xDEAD);
    g_findOk = true;
    for (uint32 v : {0x33FFFu, 0x36004u, 0u, 0xFFFFFFFFu}) {
        g_findVersion = v;
        CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) ==
              0);
    }
    g_findVersion = 0x34000; // low edge passes the gate

    // Read: delegation for ids 5/8/9, result verbatim, and
    // only the 4-byte id is consumed before delegating.
    for (int id : {5, 8, 9}) {
        uint8 buf[4];
        std::memcpy(buf, &id, 4);
        g_readData = buf;
        g_readLen = 4;
        g_readPos = 0;
        g_delegate = 0;
        CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) ==
              id * 11);
        CHECK(g_delegate == id && g_readPos == 4);
    }
    g_findVersion = 0x36003; // high edge passes too

    // Read: full ES2 path. filterMode/unused ignored, filter
    // forced to 6, address modes masked to 4 bits, high half
    // of the created texture's filterAddressing preserved.
    uint8 buf[0x20 + 0x40];
    std::memset(buf, 0x5A, sizeof(buf));
    _rwOpenGLNativeTexture in;
    in.id = rwID_ES2_DXT;
    in.filterMode = 0x77;
    in.addressModeU = 0x1A;
    in.addressModeV = 0x23;
    in.unused[0] = in.unused[1] = in.unused[2] = in.unused[3] = 9;
    std::memcpy(buf, &in, sizeof(in));
    std::memset(buf + 0x20, 0, 0x40);
    std::strcpy((char*)buf + 0x20, "texname");
    std::strcpy((char*)buf + 0x40, "texmask");
    g_readData = buf;
    g_readLen = sizeof(buf);
    g_readPos = 0;
    std::memset(&g_texture, 0, sizeof(g_texture));
    g_texture.filterAddressing = 0xABCD0000;
    g_rtdNull = g_createTexNull = false;
    outTex = nullptr;
    CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 3) == 1);
    CHECK(outTex == &g_texture);
    CHECK(g_rtdId == (uint32)rwID_ES2_DXT && g_rtdCube == 0);
    CHECK(g_texture.filterAddressing ==
          (0xABCD0000u | (0xAu << 8) | (3u << 12) | 6u));
    CHECK(std::strcmp(g_setName, "texname") == 0);
    CHECK(std::strcmp(g_setMask, "texmask") == 0);

    // Read: short reads at each stage return 0.
    for (uint32 len : {0u, 3u, 4u, 0x1Fu, 0x20u, 0x5Fu}) {
        g_readData = buf;
        g_readLen = len;
        g_readPos = 0;
        outTex = (RwTexture*)(uintptr_t)0xDEAD;
        CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) ==
              0);
        CHECK(outTex == (RwTexture*)(uintptr_t)0xDEAD);
    }
    // Read: raster failure -> 0; texture-create failure ->
    // raster destroyed, 0.
    g_readLen = sizeof(buf);
    g_readPos = 0;
    g_rtdNull = true;
    CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) == 0);
    g_rtdNull = false;
    g_createTexNull = true;
    g_destroyCalls = 0;
    g_readPos = 0;
    CHECK(_rwOpenGLNativeTextureRead(g_stream, &outTex, 0) == 0);
    CHECK(g_destroyCalls == 1);

    if (failures == 0)
        std::printf("test_ba_native_tex_gl: all checks passed\n");
    return failures ? 1 : 0;
}
