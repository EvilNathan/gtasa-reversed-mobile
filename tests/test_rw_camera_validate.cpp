// Host tests for RwCameraValidate (bacamval.cpp). No device,
// no game process. Already-reversed externals get weak
// recording stubs up front so this TU links standalone; the
// strong definitions in their own TUs win in the library.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Renderer/RwCameraValidate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed -------------------------------
static std::string g_log;
static RwImage g_imgA{}, g_imgB{}, g_imgC{};
static RwRaster g_raster{}, g_fb{}, g_oldTex{};
static RwImage* g_createQueue[4];
static int g_createCount = 0, g_createIdx = 0;
static int32 g_createArgs[4][3];
static bool g_allocOk = true;
static int32 g_firstDepth = -1; // force depth of 1st create
static int32 g_findW = 128, g_findH = 64, g_findD = 32,
             g_findF = 0x104;
static RwRaster* g_rasterCreateRet = &g_raster;
static int32 g_rasterCreateArgs[4];
static RwImage* g_lastDestroyed = nullptr;
static int g_destroyNulls = 0;
static RwRaster* g_lastRasterDestroyed = nullptr;
static int16 g_offX = 0, g_offY = 0;
static int g_getOffsetCalls = 0;
static float g_nearZ = 0.123f;
// Render-state stub storage: Get returns these, Set records.
static int32 g_stateIn[32];
static void* g_setValues[64];
static int32 g_setStates[64];
static int g_setCount = 0, g_getCount = 0;
static int32 g_primType = -1, g_primCount = -1;
static RwOpenGLVertex g_verts[4];

static char Id(const RwImage* p) {
    return p == &g_imgA ? 'A' : p == &g_imgB ? 'B'
           : p == &g_imgC ? 'C' : p ? '?' : '0';
}

__attribute__((weak)) RwImage* RwImageCreate(int32 w, int32 h,
                                             int32 d) {
    g_createArgs[g_createCount][0] = w;
    g_createArgs[g_createCount][1] = h;
    g_createArgs[g_createCount][2] = d;
    ++g_createCount;
    RwImage* img = g_createQueue[g_createIdx++];
    if (img) {
        img->width = w;
        img->height = h;
        img->depth = d;
        if (g_createCount == 1 && g_firstDepth >= 0)
            img->depth = g_firstDepth;
    }
    g_log += 'c';
    g_log += Id(img);
    return img;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage* img) {
    g_lastDestroyed = img;
    if (!img)
        ++g_destroyNulls;
    g_log += 'd';
    g_log += Id(img);
    return 1;
}
__attribute__((weak)) RwImage* RwImageAllocatePixels(
    RwImage* img) {
    g_log += 'a';
    g_log += Id(img);
    return g_allocOk ? img : nullptr;
}
__attribute__((weak)) RwImage* RwImageCopy(RwImage* dst,
                                           const RwImage* src) {
    g_log += 'k';
    g_log += Id(dst);
    g_log += Id(src);
    return dst;
}
__attribute__((weak)) RwImage* RwImageResample(
    RwImage* dst, const RwImage* src) {
    g_log += 'r';
    g_log += Id(dst);
    g_log += Id(src);
    return dst;
}
__attribute__((weak)) RwImage* RwImageGammaCorrect(
    RwImage* img) {
    g_log += 'g';
    g_log += Id(img);
    return img;
}
__attribute__((weak)) RwImage* RwImageFindRasterFormat(
    RwImage* img, int32 type, int32* w, int32* h, int32* d,
    int32* f) {
    CHECK(type == 4);
    *w = g_findW;
    *h = g_findH;
    *d = g_findD;
    *f = g_findF;
    g_log += 'f';
    g_log += Id(img);
    return img;
}
__attribute__((weak)) RwRaster* RwRasterCreate(int32 w, int32 h,
                                               int32 d,
                                               int32 f) {
    g_rasterCreateArgs[0] = w;
    g_rasterCreateArgs[1] = h;
    g_rasterCreateArgs[2] = d;
    g_rasterCreateArgs[3] = f;
    g_log += 'R';
    return g_rasterCreateRet;
}
__attribute__((weak)) RwRaster* RwRasterSetFromImage(
    RwRaster* raster, RwImage* img) {
    CHECK(raster == &g_raster);
    g_log += 'S';
    g_log += Id(img);
    return raster;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster* raster) {
    g_lastRasterDestroyed = raster;
    g_log += 'X';
    return 1;
}
__attribute__((weak)) RwRaster* RwRasterGetOffset(RwRaster* r,
                                                  int16* x,
                                                  int16* y) {
    CHECK(r == &g_fb);
    *x = g_offX;
    *y = g_offY;
    ++g_getOffsetCalls;
    return r;
}
__attribute__((weak)) float RwIm2DGetNearScreenZ() {
    return g_nearZ;
}
__attribute__((weak)) RwBool RwRenderStateGet(
    RwRenderState state, void* value) {
    ++g_getCount;
    if (state == rwRENDERSTATETEXTURERASTER)
        *static_cast<RwRaster**>(value) = &g_oldTex;
    else
        *static_cast<int32*>(value) = g_stateIn[state];
    return 1;
}
__attribute__((weak)) RwBool RwRenderStateSet(
    RwRenderState state, void* value) {
    g_setStates[g_setCount] = state;
    g_setValues[g_setCount] = value;
    ++g_setCount;
    return 1;
}
__attribute__((weak)) RwBool RwIm2DRenderPrimitive(
    RwPrimitiveType primType, RwOpenGLVertex* verts,
    int32 numVerts) {
    g_primType = primType;
    g_primCount = numVerts;
    std::memcpy(g_verts, verts, sizeof(g_verts));
    return 1;
}

static void Reset() {
    g_log.clear();
    g_createCount = g_createIdx = 0;
    g_allocOk = true;
    g_firstDepth = -1;
    g_findW = 128;
    g_findH = 64;
    g_findD = 32;
    g_findF = 0x104;
    g_rasterCreateRet = &g_raster;
    g_destroyNulls = 0;
    g_imgA = g_imgB = g_imgC = RwImage{};
    g_setCount = g_getCount = 0;
    g_getOffsetCalls = 0;
    g_primType = g_primCount = -1;
}

static RwCamera* MakeCamera(uint8* buf, int32 fbW, int32 fbH,
                            float vwX, float vwY,
                            float nearPlane) {
    std::memset(buf, 0, 0x1B0);
    g_fb.width = fbW;
    g_fb.height = fbH;
    RwRaster* fb = &g_fb;
    std::memcpy(buf + 0x80, &fb, sizeof(fb));
    std::memcpy(buf + 0x90, &vwX, 4);
    std::memcpy(buf + 0x94, &vwY, 4);
    std::memcpy(buf + 0xA8, &nearPlane, 4);
    return reinterpret_cast<RwCamera*>(buf);
}

int main() {
    // Open, format size matches: no resample, image gamma'd,
    // raster created from it, image destroyed. LogoData is
    // wired in with stride 512 before the format query.
    Reset();
    g_createQueue[0] = &g_imgA;
    _rwCameraValOpen();
    CHECK(g_log == "cAfAgARSAdA");
    CHECK(g_createArgs[0][0] == 128 && g_createArgs[0][1] == 64 &&
          g_createArgs[0][2] == 32);
    CHECK(g_imgA.stride == 512 && g_imgA.cpPixels != nullptr);
    CHECK(g_rasterCreateArgs[0] == 128 &&
          g_rasterCreateArgs[1] == 64 &&
          g_rasterCreateArgs[2] == 32 &&
          g_rasterCreateArgs[3] == 0x104);
    // Second Open is a no-op while LogoRaster exists.
    Reset();
    _rwCameraValOpen();
    CHECK(g_log.empty());
    // Close destroys once, then no-ops.
    _rwCameraValClose();
    CHECK(g_log == "X" && g_lastRasterDestroyed == &g_raster);
    Reset();
    _rwCameraValClose();
    CHECK(g_log.empty());

    // Open, size mismatch at depth 32: resample straight
    // from the source, then destroy it.
    Reset();
    g_createQueue[0] = &g_imgA;
    g_createQueue[1] = &g_imgB;
    g_findW = 256;
    g_findH = 128;
    _rwCameraValOpen();
    CHECK(g_log == "cAfAcBaBrBAdAgBRSBdB");
    CHECK(g_createArgs[1][0] == 256 && g_createArgs[1][1] == 128);
    _rwCameraValClose();

    // Open, size mismatch at depth 8: copy to a 32bpp image
    // of the source size first, destroy the source, then
    // resample from the copy and destroy it.
    Reset();
    g_createQueue[0] = &g_imgA;
    g_createQueue[1] = &g_imgC;
    g_createQueue[2] = &g_imgB;
    g_findW = 256;
    g_findH = 128;
    g_firstDepth = 8;
    _rwCameraValOpen();
    CHECK(g_log == "cAfAcCaCkCAdAcBaBrBCdCgBRSBdB");
    CHECK(g_createArgs[1][0] == 128 && g_createArgs[1][1] == 64 &&
          g_createArgs[1][2] == 32);
    CHECK(g_createArgs[2][0] == 256 && g_createArgs[2][1] == 128);
    _rwCameraValClose();

    // Open, resample-destination allocation fails: source
    // destroyed, destination leaked (never destroyed),
    // nullptr gamma'd / set-from / destroyed.
    Reset();
    g_createQueue[0] = &g_imgA;
    g_createQueue[1] = &g_imgB;
    g_findW = 256;
    g_findH = 128;
    g_allocOk = false;
    _rwCameraValOpen();
    CHECK(g_log == "cAfAcBaBdAg0RS0d0");
    CHECK(g_destroyNulls == 1);
    _rwCameraValClose();

    // Open, raster creation fails: no SetFromImage, image
    // still destroyed, LogoRaster stays null (Close no-op,
    // next Open retries).
    Reset();
    g_createQueue[0] = &g_imgA;
    g_rasterCreateRet = nullptr;
    _rwCameraValOpen();
    CHECK(g_log == "cAfAgARdA");
    Reset();
    _rwCameraValClose();
    CHECK(g_log.empty());

    // Render, normal: fb 1000x500, viewWindow 0.5/0.5 ->
    // ratio 0.25, logo 100x25 at (16, 451).
    Reset();
    g_createQueue[0] = &g_imgA;
    _rwCameraValOpen(); // LogoRaster = &g_raster
    g_setCount = g_getCount = 0;
    for (int i = 0; i < 32; ++i)
        g_stateIn[i] = 100 + i;
    g_stateIn[rwRENDERSTATEZTESTENABLE] = -5; // sign-extended
    g_stateIn[rwRENDERSTATECULLMODE] = -7;    // zero-extended
    alignas(8) uint8 camBuf[0x1B0];
    RwCamera* cam = MakeCamera(camBuf, 1000, 500, 0.5f, 0.5f,
                               2.0f);
    g_offX = 0;
    g_offY = 0;
    _rwCameraValRender(cam);
    CHECK(g_getOffsetCalls == 1 && g_getCount == 9);
    CHECK(g_primType == 5 && g_primCount == 4);
    CHECK(g_verts[0].x == 16 && g_verts[0].y == 451);
    CHECK(g_verts[1].x == 16 && g_verts[1].y == 476);
    CHECK(g_verts[2].x == 116 && g_verts[2].y == 476);
    CHECK(g_verts[3].x == 116 && g_verts[3].y == 451);
    CHECK(g_verts[0].s == 0 && g_verts[0].t == 0);
    CHECK(g_verts[1].s == 0 && g_verts[1].t == 1);
    CHECK(g_verts[2].s == 1 && g_verts[2].t == 1);
    CHECK(g_verts[3].s == 1); // t uninitialised in original
    for (int i = 0; i < 4; ++i) {
        CHECK(g_verts[i].z == g_nearZ);
        CHECK(g_verts[i].rhw == 0.5f);
        CHECK(g_verts[i].r == 0xFF && g_verts[i].a == 0xFF);
    }
    // 9 sets before, 8 restores after; texture address (2)
    // is set but never restored.
    CHECK(g_setCount == 17);
    const int32 wantStates[17] = {6, 8, 12, 10, 11, 1, 9, 20, 2,
                                  6, 8, 12, 10, 11, 1, 9, 20};
    CHECK(std::memcmp(g_setStates, wantStates,
                      sizeof(wantStates)) == 0);
    auto val = [](int i) {
        return reinterpret_cast<intptr_t>(g_setValues[i]);
    };
    CHECK(val(0) == 0 && val(1) == 0 && val(2) == 0);
    CHECK(val(3) == rwBLENDSRCALPHA &&
          val(4) == rwBLENDINVSRCALPHA);
    CHECK(g_setValues[5] == &g_raster);
    CHECK(val(6) == rwFILTERLINEAR &&
          val(7) == rwCULLMODECULLNONE &&
          val(8) == rwTEXTUREADDRESSWRAP);
    CHECK(val(9) == -5); // sign-extended restore
    CHECK(g_setValues[14] == &g_oldTex);
    CHECK(val(16) ==
          static_cast<intptr_t>(0xFFFFFFF9u)); // zero-extended

    // Render, height clamp: fb 1000x100, ratio 1 -> logo
    // 100x100 clamped to 52x52 at (16, 24).
    g_setCount = g_getCount = 0;
    g_primType = -1;
    cam = MakeCamera(camBuf, 1000, 100, 1.0f, 0.05f, 1.0f);
    _rwCameraValRender(cam);
    CHECK(g_primType == 5);
    CHECK(g_verts[0].x == 16 && g_verts[0].y == 24);
    CHECK(g_verts[2].x == 68 && g_verts[2].y == 76);

    // Render guards: GetOffset still runs, nothing drawn,
    // no state touched.
    g_setCount = g_getCount = 0;
    g_primType = -1;
    cam = MakeCamera(camBuf, 5, 500, 0.5f, 0.5f, 1.0f);
    _rwCameraValRender(cam); // logoWidth trunc(0.5) == 0
    CHECK(g_primType == -1 && g_setCount == 0 && g_getCount == 0);
    cam = MakeCamera(camBuf, 1000, 500, 0.5f, 0.5f, 1.0f);
    g_offX = -16;
    _rwCameraValRender(cam);
    CHECK(g_primType == -1 && g_setCount == 0);
    g_offX = -15; // boundary: x == 1, draws
    _rwCameraValRender(cam);
    CHECK(g_primType == 5 && g_verts[0].x == 1);
    g_offX = 0;
    g_offY = -451; // fbH - logoH + yOff == 24 < 25
    g_primType = -1;
    _rwCameraValRender(cam);
    CHECK(g_primType == -1);
    g_offY = -450; // == 25, y == 1, draws
    _rwCameraValRender(cam);
    CHECK(g_primType == 5 && g_verts[0].y == 1);
    g_offY = 0;

    _rwCameraValClose();
    if (failures == 0)
        std::printf("test_rw_camera_validate: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
