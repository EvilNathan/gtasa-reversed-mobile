// Host tests for CShadowCamera (reversed, not device-verified).
// RW/engine externals are stubbed here only; the three class
// symbols that may already be reversed elsewhere are weak so a
// strong definition wins when linked together.

#include "../source/game/Renderer/ShadowCamera.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- fake objects ---------------------------------------------------
struct Fake {
    char bytes[0xC0];
    Fake() { std::memset(bytes, 0, sizeof(bytes)); }
    template <typename T>
    T& at(std::size_t off) {
        return *reinterpret_cast<T*>(bytes + off);
    }
};
static Fake g_camera, g_frame, g_raster, g_texture, g_image;
static Fake g_globalCamera, g_globalRaster;
static void* g_engineSlot = &g_globalCamera;
static bool g_beginOk = true;
static bool g_failRasterCreate;
static int g_calls[64];
static float g_floatArg;
static float g_window[2];
static int g_stateIds[64];
static void* g_stateVals[64];
static int g_stateCount;
static float g_verts[4][7];
static int g_vertCount;
static int g_primType;
static int g_lineCount;
static uint32 g_lineColour;
static void* g_lastRasterArg;
static int g_jetPackCalls;
static void* g_jetPackTask;

enum Call {
    kCameraCreate, kCameraDestroy, kFrameCreate, kFrameDestroy, kSetFrame,
    kRasterCreate, kRasterDestroy, kTextureCreate, kTextureDestroy,
    kTextureSetRaster, kProjection, kFar, kNear, kViewWindow,
    kMatrixUpdate, kFrameUpdate, kOrtho, kClear, kBegin, kEnd,
    kSetupVehicle, kForAll, kAtomicRender, kImageCreate, kImageDestroy,
};

static uint32 vertBits(int v, int f) { uint32 b; std::memcpy(&b, &g_verts[v][f], 4); return b; }
static void recordVerts(const void* verts, int count) {
    g_vertCount = count;
    std::memcpy(g_verts, verts, sizeof(float) * 7 * count);
}

// ---- strong stubs (RW engine) ---------------------------------------
void* stub_cameraCreate() asm("_Z14RwCameraCreatev");
void* stub_cameraCreate() { g_calls[kCameraCreate]++; return &g_camera; }
void stub_cameraDestroy(void*) asm("_Z15RwCameraDestroyP8RwCamera");
void stub_cameraDestroy(void*) { g_calls[kCameraDestroy]++; }
void* stub_frameCreate() asm("_Z13RwFrameCreatev");
void* stub_frameCreate() { g_calls[kFrameCreate]++; return &g_frame; }
void stub_frameDestroy(void*) asm("_Z14RwFrameDestroyP7RwFrame");
void stub_frameDestroy(void*) { g_calls[kFrameDestroy]++; }
void stub_setFrame(void* obj, void* frame)
    asm("_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
void stub_setFrame(void* obj, void* frame) {
    g_calls[kSetFrame]++;
    *reinterpret_cast<void**>(static_cast<char*>(obj) + 0x8) = frame;
}
void* stub_rasterCreate(int w, int h, int, int)
    asm("_Z14RwRasterCreateiiii");
void* stub_rasterCreate(int w, int h, int, int) {
    g_calls[kRasterCreate]++;
    if (g_failRasterCreate)
        return nullptr;
    g_raster.at<int>(0x18) = w;
    g_raster.at<int>(0x1C) = h;
    return &g_raster;
}
void stub_rasterDestroy(void*) asm("_Z15RwRasterDestroyP8RwRaster");
void stub_rasterDestroy(void*) { g_calls[kRasterDestroy]++; }
void* stub_textureCreate(void*) asm("_Z15RwTextureCreateP8RwRaster");
void* stub_textureCreate(void*) {
    g_calls[kTextureCreate]++;
    return &g_texture;
}
void stub_textureDestroy(void*) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_textureDestroy(void*) { g_calls[kTextureDestroy]++; }
void stub_textureSetRaster(void*, void* raster)
    asm("_Z18RwTextureSetRasterP9RwTextureP8RwRaster");
void stub_textureSetRaster(void*, void* raster) {
    g_calls[kTextureSetRaster]++;
    g_lastRasterArg = raster;
}
void stub_projection(void*, int v)
    asm("_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection");
void stub_projection(void*, int v) { g_calls[kProjection]++; g_floatArg = v; }
void stub_far(void*, float v) asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf");
void stub_far(void*, float v) { g_calls[kFar]++; g_floatArg = v; }
void stub_near(void*, float v)
    asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
void stub_near(void*, float v) { g_calls[kNear]++; g_floatArg = v; }
void stub_viewWindow(void*, const float* w)
    asm("_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d");
void stub_viewWindow(void*, const float* w) {
    g_calls[kViewWindow]++;
    g_window[0] = w[0];
    g_window[1] = w[1];
}
void stub_matrixUpdate(void*) asm("_Z14RwMatrixUpdateP11RwMatrixTag");
void stub_matrixUpdate(void*) { g_calls[kMatrixUpdate]++; }
void stub_frameUpdate(void*) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void stub_frameUpdate(void*) { g_calls[kFrameUpdate]++; }
void stub_ortho(void*) asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
void stub_ortho(void*) { g_calls[kOrtho]++; }
void stub_crgba(void* p, unsigned char r, unsigned char g, unsigned char b,
                unsigned char a) asm("_ZN5CRGBAC1Ehhhh");
void stub_crgba(void* p, unsigned char r, unsigned char g, unsigned char b,
                unsigned char a) {
    unsigned char* c = static_cast<unsigned char*>(p);
    c[0] = r; c[1] = g; c[2] = b; c[3] = a;
}
void stub_clear(void*, void* colour, int mode)
    asm("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
void stub_clear(void*, void* colour, int mode) {
    g_calls[kClear]++;
    CHECK(mode == 3);
    const unsigned char* c = static_cast<const unsigned char*>(colour);
    CHECK(c[0] == 255 && c[3] == 0);
}
void* stub_begin(void* cam) asm("_Z19RwCameraBeginUpdateP8RwCamera");
void* stub_begin(void* cam) { g_calls[kBegin]++; return g_beginOk ? cam : nullptr; }
void stub_end(void*) asm("_Z17RwCameraEndUpdateP8RwCamera");
void stub_end(void*) { g_calls[kEnd]++; }
void stub_state(int id, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_state(int id, void* value) {
    g_stateIds[g_stateCount] = id;
    g_stateVals[g_stateCount] = value;
    g_stateCount++;
}
void* stub_getFirstAtomic(void* clump) asm("_Z14GetFirstAtomicP7RpClump");
static Fake g_atomic, g_geometry;
void* stub_getFirstAtomic(void*) { return &g_atomic; }
void* stub_forAll(void* clump, void* (*cb)(void*, void*), void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void* stub_forAll(void* clump, void* (*cb)(void*, void*), void* data) {
    g_calls[kForAll]++;
    cb(&g_atomic, data);
    return clump;
}
void* stub_hierarchy(void*) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* stub_hierarchy(void*) { return &g_frame; }
static char g_matrices[0x40 * 32];
void* stub_matrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void* stub_matrixArray(void*) { return g_matrices; }
int stub_idIndex(void*, int id) asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int stub_idIndex(void*, int id) { return id; }
void stub_translate(void*, const float*, int)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void stub_translate(void*, const float*, int) {}
void stub_rotate(void*, const void*, float, int)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
void stub_rotate(void*, const void*, float, int) {}
void* stub_atomicRender(void* atomic)
    asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
void* stub_atomicRender(void* atomic) {
    g_calls[kAtomicRender]++;
    return atomic;
}
float stub_nearZ() asm("_Z20RwIm2DGetNearScreenZv");
float stub_nearZ() { return 0.5f; }
void stub_prim(int type, void* verts, int count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void stub_prim(int type, void* verts, int count) {
    g_primType = type;
    recordVerts(verts, count);
}
void stub_indexed(int type, void* verts, int count, const unsigned short* idx,
                  int idxCount)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void stub_indexed(int type, void* verts, int count, const unsigned short* idx,
                  int idxCount) {
    g_primType = type;
    CHECK(idxCount == 6 && idx[0] == 0 && idx[5] == 3);
    recordVerts(verts, count);
}
void stub_line(void* verts, int, int, int)
    asm("_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii");
void stub_line(void* verts, int, int, int) {
    g_lineCount++;
    recordVerts(verts, 2);
    g_lineColour = *reinterpret_cast<uint32*>(static_cast<char*>(verts) + 0x10);
}
void* stub_imageCreate(int, int, int depth) asm("_Z13RwImageCreateiii");
void* stub_imageCreate(int, int, int depth) {
    g_calls[kImageCreate]++;
    CHECK(depth == 32);
    return &g_image;
}
void stub_imageAlloc(void*) asm("_Z21RwImageAllocatePixelsP7RwImage");
void stub_imageAlloc(void*) {}
void stub_imageFromRaster(void*, void*)
    asm("_Z20RwImageSetFromRasterP7RwImageP8RwRaster");
void stub_imageFromRaster(void*, void*) {}
void stub_imageMask(void*) asm("_Z15RwImageMakeMaskP7RwImage");
void stub_imageMask(void*) {}
void stub_rasterFromImage(void*, void*)
    asm("_Z20RwRasterSetFromImageP8RwRasterP7RwImage");
void stub_rasterFromImage(void*, void*) {}
void stub_imageDestroy(void*) asm("_Z14RwImageDestroyP7RwImage");
void stub_imageDestroy(void*) { g_calls[kImageDestroy]++; }

float stub_carLodLerp asm("carLodLerp");
char stub_yaxis[12] asm("_ZN6CPedIK7YaxisIKE");
char stub_lowDetailCB[4]
    asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
void* stub_engine asm("RwEngineInstance");

// ---- weak stubs (may already be reversed elsewhere) -----------------
__attribute__((weak)) void stub_setupVehicle(void*)
    asm("_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump");
__attribute__((weak)) void stub_setupVehicle(void*) {
    g_calls[kSetupVehicle]++;
}
__attribute__((weak)) void* stub_jetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
__attribute__((weak)) void* stub_jetPack(const void*) {
    g_jetPackCalls++;
    return g_jetPackTask;
}
__attribute__((weak)) void stub_renderJetPack(void*, void*)
    asm("_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed");
__attribute__((weak)) void stub_renderJetPack(void*, void*) {}

int main() {
    stub_engine = &g_engineSlot;
    g_globalCamera.at<void*>(0x80) = &g_globalRaster;
    g_globalCamera.at<float>(0xA8) = 2.0f;
    g_globalRaster.at<int>(0x18) = 100;
    g_globalRaster.at<int>(0x1C) = 200;
    g_camera.at<float>(0xA8) = 4.0f;
    g_camera.at<float>(0xAC) = 10.0f;
    g_atomic.at<void*>(0x30) = &g_geometry;
    g_geometry.at<uint32>(0x10) = 0xFFFFFFFFu;

    CShadowCamera sc;
    CHECK(sc.m_pShadowCamera == nullptr && sc.m_pShadowTexture == nullptr);
    CHECK(sc.RasterBlur(reinterpret_cast<RwRaster*>(&g_raster), 3) == nullptr);

    // Create success: 1<<7 raster, texture bytes, projection 2.
    CHECK(sc.Create(7) == reinterpret_cast<RwCamera*>(&g_camera));
    CHECK(g_raster.at<int>(0x18) == 128 && g_raster.at<int>(0x1C) == 128);
    CHECK(g_texture.at<unsigned char>(0x60) == 2);
    CHECK(g_texture.at<unsigned char>(0x61) == 0x33);
    CHECK(g_calls[kProjection] == 1 && g_floatArg == 2.0f);
    CHECK(sc.GetRwRenderRaster() == reinterpret_cast<RwRaster*>(&g_raster));
    CHECK(sc.GetRwRenderTexture() == reinterpret_cast<RwTexture*>(&g_texture));
    CHECK(sc.RasterBlur(reinterpret_cast<RwRaster*>(&g_raster), 9) ==
          reinterpret_cast<RwRaster*>(&g_raster));

    // SetFrustum: far 2f, near f*0.001, window {f,-f}.
    sc.SetFrustum(50.0f);
    CHECK(g_calls[kFar] == 1);
    CHECK_F(g_window[0], 50.0f);
    CHECK_F(g_window[1], -50.0f);

    // SetCenter: pos -= row(0x40..) * far/2.
    g_frame.at<float>(0x40) = 1.0f;
    g_frame.at<float>(0x44) = 0.0f;
    g_frame.at<float>(0x48) = 0.0f;
    float center[3] = {10.0f, 20.0f, 30.0f};
    sc.SetCenter(reinterpret_cast<RwV3d*>(center));
    CHECK_F(g_frame.at<float>(0x50), 5.0f);
    CHECK_F(g_frame.at<float>(0x54), 20.0f);
    CHECK(g_calls[kOrtho] == 1);

    // SetLight copies the 0x30-byte matrix.
    Fake light, lightFrame;
    light.at<void*>(0x8) = &lightFrame;
    lightFrame.at<float>(0x20) = 7.0f;
    sc.SetLight(reinterpret_cast<RpLight*>(&light));
    CHECK_F(g_frame.at<float>(0x20), 7.0f);

    // InvertRaster quad extends 10px past the raster.
    g_stateCount = 0;
    sc.InvertRaster();
    CHECK(g_primType == 4 && g_vertCount == 4);
    CHECK_F(g_verts[0][0], -10.0f);
    CHECK_F(g_verts[3][0], 138.0f);
    CHECK_F(g_verts[3][1], 138.0f);
    CHECK_F(g_verts[0][3], 0.25f); // rhw = 1/4
    CHECK(g_stateIds[0] == 6 && g_stateVals[0] == nullptr);
    CHECK(g_stateIds[7] == 11);

    // DrawOutlineBorder last quad + colour packing.
    const RwRGBA red = {255, 0, 0, 255};
    CHECK(sc.DrawOutlineBorder(red) ==
          reinterpret_cast<RwRaster*>(&g_raster));
    CHECK(g_primType == 3);
    CHECK_F(g_verts[0][0], -1.5f);
    CHECK_F(g_verts[0][1], 126.5f);
    CHECK_F(g_verts[2][0], 129.5f);
    CHECK(vertBits(0, 4) == 0xFF0000FFu);

    // MakeGradientRaster: height+1 lines, alpha 128 -> 64.
    g_lineCount = 0;
    sc.MakeGradientRaster();
    CHECK(g_lineCount == 129);
    CHECK(g_lineColour == 0x40404040u);

    // ShadowRasterRender uses the global camera (100x200), defaults.
    void* out = sc.ShadowRasterRender(nullptr);
    CHECK(out == &g_globalRaster);
    CHECK_F(g_verts[0][0], 83.0f);
    CHECK_F(g_verts[0][1], 4.0f);
    CHECK_F(g_verts[3][0], 98.0f);
    CHECK_F(g_verts[3][1], 34.0f);
    CHECK(vertBits(0, 5) == 0xFFFFFFFFu);

    // RasterResample / RasterGradient restore + return values.
    Fake other;
    other.at<int>(0x18) = 64;
    CHECK(sc.RasterResample(reinterpret_cast<RwRaster*>(&other)) ==
          reinterpret_cast<RwRaster*>(&g_raster));
    CHECK_F(g_verts[3][0], 128.0f);
    CHECK_F(g_verts[2][5], 1.0f); // v2.u
    CHECK(sc.RasterGradient(reinterpret_cast<RwRaster*>(&other)) ==
          reinterpret_cast<RwRaster*>(&other));
    CHECK(g_camera.at<void*>(0x80) == &g_raster); // restored
    CHECK_F(g_verts[2][5], 0.0f);                 // quirk v2.u

    // Update(atomic): flags masked then restored, callback swapped.
    g_atomic.at<void*>(0x70) = nullptr;
    const int rendersBefore = g_calls[kAtomicRender];
    sc.Update(reinterpret_cast<RpAtomic*>(&g_atomic));
    CHECK(g_calls[kAtomicRender] == rendersBefore + 1);
    CHECK(g_geometry.at<uint32>(0x10) == 0xFFFFFFFFu);
    CHECK(g_atomic.at<void*>(0x70) ==
          reinterpret_cast<void*>(&stub_atomicRender));

    // Update(clump, vehicle, no ped): carLodLerp + state 20.
    stub_carLodLerp = 0.0f;
    g_stateCount = 0;
    sc.Update(reinterpret_cast<RpClump*>(&g_atomic), true, nullptr);
    CHECK_F(stub_carLodLerp, 1.0f);
    CHECK(g_calls[kSetupVehicle] == 1);
    bool saw20to2 = false;
    for (int i = 0; i < g_stateCount; i++)
        if (g_stateIds[i] == 20 && g_stateVals[i] == reinterpret_cast<void*>(2))
            saw20to2 = true;
    CHECK(saw20to2);

    // BeginUpdate failure: no EndUpdate, camera still returned.
    g_beginOk = false;
    const int endsBefore = g_calls[kEnd];
    CHECK(sc.Update(reinterpret_cast<RpAtomic*>(&g_atomic)) ==
          reinterpret_cast<RwCamera*>(&g_camera));
    CHECK(g_calls[kEnd] == endsBefore);
    g_beginOk = true;

    // ApplyAlphaMapToRaster round-trips through an image.
    sc.ApplyAlphaMapToRaster();
    CHECK(g_calls[kImageCreate] == 1 && g_calls[kImageDestroy] == 1);

    // ReInitRasters recreates at the same width.
    const int rasterCreates = g_calls[kRasterCreate];
    sc.ReInitRasters();
    CHECK(g_calls[kRasterCreate] == rasterCreates + 1);
    CHECK(g_lastRasterArg == &g_raster);

    // Destroy clears everything; second Destroy is a no-op.
    sc.Destroy();
    CHECK(sc.m_pShadowCamera == nullptr && sc.m_pShadowTexture == nullptr);
    const int camDestroys = g_calls[kCameraDestroy];
    sc.Destroy();
    CHECK(g_calls[kCameraDestroy] == camDestroys);

    // Create failure path destroys and returns null.
    g_failRasterCreate = true;
    CHECK(sc.Create(7) == nullptr);
    CHECK(sc.m_pShadowCamera == nullptr);
    g_failRasterCreate = false;

    if (failures == 0)
        std::printf("test_shadow_camera: all checks passed\n");
    return failures ? 1 : 0;
}
