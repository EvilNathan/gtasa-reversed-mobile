// CShadowCamera — reimplemented from the arm64 disassembly of
// the locked target (0x6DB11C..0x6DC18C). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.
//
// Raw layouts used (TERAMATI):
// - RwCamera: frame +0x08, raster +0x80, 1/rhw denominator
//   float +0xA8 (INFERENSI far clip), far clip float +0xAC.
// - RwFrame/RpLight frame: matrix +0x20 (0x30 bytes), pos +0x50.
// - RwRaster: width int32 +0x18, height int32 +0x1C.
// - RwTexture: bytes +0x60/+0x61 poked by Create.
// - RpAtomic: flags byte +0x02, geometry +0x30 (flags +0x10),
//   render callback +0x70. RpClump frame +0x08.
// - CPed: skin clump +0x20, intelligence +0x538, clump +0x650,
//   anim entries +0x730 (stride 0x20), entry index int8 +0x8DC.

#include "ShadowCamera.h"

#include <cstdint>
#include <cstring>

// ---- externals (asm-label = original mangled name) -----------------
void* ext_rwCameraCreate() asm("_Z14RwCameraCreatev");
void ext_rwCameraDestroy(void*) asm("_Z15RwCameraDestroyP8RwCamera");
void* ext_rwFrameCreate() asm("_Z13RwFrameCreatev");
void ext_rwFrameDestroy(void*) asm("_Z14RwFrameDestroyP7RwFrame");
void ext_setFrame(void*, void*)
    asm("_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
void* ext_rwRasterCreate(int32, int32, int32, int32)
    asm("_Z14RwRasterCreateiiii");
void ext_rwRasterDestroy(void*) asm("_Z15RwRasterDestroyP8RwRaster");
void* ext_rwTextureCreate(void*) asm("_Z15RwTextureCreateP8RwRaster");
void ext_rwTextureDestroy(void*) asm("_Z16RwTextureDestroyP9RwTexture");
void ext_rwTextureSetRaster(void*, void*)
    asm("_Z18RwTextureSetRasterP9RwTextureP8RwRaster");
void ext_rwCameraSetProjection(void*, int32)
    asm("_Z21RwCameraSetProjectionP8RwCamera18RwCameraProjection");
void ext_rwCameraSetFarClip(void*, float)
    asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf");
void ext_rwCameraSetNearClip(void*, float)
    asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
void ext_rwCameraSetViewWindow(void*, const float*)
    asm("_Z21RwCameraSetViewWindowP8RwCameraPK5RwV2d");
void ext_rwMatrixUpdate(void*) asm("_Z14RwMatrixUpdateP11RwMatrixTag");
void ext_rwFrameUpdateObjects(void*) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void ext_rwFrameOrthoNormalize(void*) asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
void ext_crgbaCtor(void*, uint8, uint8, uint8, uint8)
    asm("_ZN5CRGBAC1Ehhhh");
void ext_rwCameraClear(void*, void*, int32)
    asm("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
void* ext_rwCameraBeginUpdate(void*) asm("_Z19RwCameraBeginUpdateP8RwCamera");
void ext_rwCameraEndUpdate(void*) asm("_Z17RwCameraEndUpdateP8RwCamera");
void ext_renderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void ext_setupVehicleVariables(void*)
    asm("_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump");
void* ext_getFirstAtomic(void*) asm("_Z14GetFirstAtomicP7RpClump");
void* ext_clumpForAllAtomics(void*, void* (*)(void*, void*), void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void* ext_getAnimHierarchy(void*) asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* ext_hanimMatrixArray(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
int32 ext_hanimIdGetIndex(void*, int32)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void ext_rwMatrixTranslate(void*, const float*, int32)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void ext_rwMatrixRotate(void*, const void*, float, int32)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
void* ext_getTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void ext_renderJetPack(void*, void*)
    asm("_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed");
void* ext_atomicDefaultRender(void*) asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
float ext_rwIm2DGetNearScreenZ() asm("_Z20RwIm2DGetNearScreenZv");
void ext_im2dRenderPrimitive(int32, void*, int32)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void ext_im2dRenderIndexedPrimitive(int32, void*, int32, const uint16*, int32)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void ext_im2dRenderLine(void*, int32, int32, int32)
    asm("_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii");
void* ext_rwImageCreate(int32, int32, int32) asm("_Z13RwImageCreateiii");
void ext_rwImageAllocatePixels(void*) asm("_Z21RwImageAllocatePixelsP7RwImage");
void ext_rwImageSetFromRaster(void*, void*)
    asm("_Z20RwImageSetFromRasterP7RwImageP8RwRaster");
void ext_rwImageMakeMask(void*) asm("_Z15RwImageMakeMaskP7RwImage");
void ext_rwRasterSetFromImage(void*, void*)
    asm("_Z20RwRasterSetFromImageP8RwRasterP7RwImage");
void ext_rwImageDestroy(void*) asm("_Z14RwImageDestroyP7RwImage");

extern float ext_carLodLerp asm("carLodLerp");
extern char ext_yaxisIK[] asm("_ZN6CPedIK7YaxisIKE");
extern char ext_renderVehicleLowDetailCB[]
    asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
extern void* ext_rwEngineInstance asm("RwEngineInstance");

// ---- raw access helpers --------------------------------------------
static char* raw(void* p) { return static_cast<char*>(p); }
static const char* raw(const void* p) { return static_cast<const char*>(p); }
template <typename T>
static T& at(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(raw(p) + off);
}
template <typename T>
static T at(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(raw(p) + off);
}

static void* cameraFrame(void* cam) { return at<void*>(cam, 0x8); }
static void*& cameraRaster(void* cam) { return at<void*>(cam, 0x80); }
static float cameraInvRhw(void* cam) { return 1.0f / at<float>(cam, 0xA8); }
static int32 rasterWidth(const void* r) { return at<int32>(r, 0x18); }
static int32 rasterHeight(const void* r) { return at<int32>(r, 0x1C); }

static void state(int32 id, std::uintptr_t value) {
    ext_renderStateSet(id, reinterpret_cast<void*>(value));
}

// RwOpenGLVertex (stride 0x1C, TERAMATI).
struct Vertex {
    float x, y, z, rhw;
    uint32 colour;
    float u, v;
};
VALIDATE_SIZE(Vertex, 0x1C);

static void setVertex(Vertex& vtx, float x, float y, float z, float rhw,
                      uint32 colour) {
    vtx.x = x;
    vtx.y = y;
    vtx.z = z;
    vtx.rhw = rhw;
    vtx.colour = colour;
    // u/v intentionally left unwritten where the original does.
}

// ---- ctor / dtor / Destroy / Create --------------------------------
CShadowCamera::CShadowCamera() : m_pShadowCamera(nullptr),
                                 m_pShadowTexture(nullptr) {}

CShadowCamera::~CShadowCamera() { Destroy(); }

void CShadowCamera::Destroy() {
    if (!m_pShadowCamera)
        return;
    if (void* frame = cameraFrame(m_pShadowCamera)) {
        ext_setFrame(m_pShadowCamera, nullptr);
        ext_rwFrameDestroy(frame);
    }
    if (void* raster = cameraRaster(m_pShadowCamera)) {
        cameraRaster(m_pShadowCamera) = nullptr;
        ext_rwRasterDestroy(raster);
    }
    if (m_pShadowTexture) {
        ext_rwTextureSetRaster(m_pShadowTexture, nullptr);
        ext_rwTextureDestroy(m_pShadowTexture);
        m_pShadowTexture = nullptr;
    }
    ext_rwCameraDestroy(m_pShadowCamera);
    m_pShadowCamera = nullptr;
}

RwCamera* CShadowCamera::Create(int32 sizePow2) {
    m_pShadowCamera = static_cast<RwCamera*>(ext_rwCameraCreate());
    if (m_pShadowCamera) {
        ext_setFrame(m_pShadowCamera, ext_rwFrameCreate());
        if (cameraFrame(m_pShadowCamera)) {
            const int32 size = 1 << sizePow2;
            void* raster = ext_rwRasterCreate(size, size, 0, 5);
            if (raster) {
                cameraRaster(m_pShadowCamera) = raster;
                m_pShadowTexture =
                    static_cast<RwTexture*>(ext_rwTextureCreate(raster));
                if (m_pShadowTexture) {
                    at<uint8>(m_pShadowTexture, 0x61) = 0x33;
                    at<uint8>(m_pShadowTexture, 0x60) = 2;
                    ext_rwCameraSetProjection(m_pShadowCamera, 2);
                    return m_pShadowCamera;
                }
            }
        }
    }
    Destroy();
    return nullptr;
}

void CShadowCamera::ReInitRasters() {
    void* raster = cameraRaster(m_pShadowCamera);
    const int32 width = rasterWidth(raster);
    cameraRaster(m_pShadowCamera) = nullptr;
    ext_rwRasterDestroy(raster);
    void* fresh = ext_rwRasterCreate(width, width, 0, 5);
    cameraRaster(m_pShadowCamera) = fresh;
    ext_rwTextureSetRaster(m_pShadowTexture, fresh);
}

// ---- frustum / light / center --------------------------------------
RwCamera* CShadowCamera::SetFrustum(float frustum) {
    ext_rwCameraSetFarClip(m_pShadowCamera, frustum + frustum);
    ext_rwCameraSetNearClip(m_pShadowCamera, frustum * 0.001f);
    const float window[2] = {frustum, -frustum};
    ext_rwCameraSetViewWindow(m_pShadowCamera, window);
    return m_pShadowCamera;
}

RwCamera* CShadowCamera::SetLight(RpLight* light) {
    void* frame = cameraFrame(m_pShadowCamera);
    const void* lightFrame = at<const void*>(light, 0x8);
    std::memcpy(raw(frame) + 0x20, raw(lightFrame) + 0x20, 0x30);
    ext_rwMatrixUpdate(raw(frame) + 0x20);
    ext_rwFrameUpdateObjects(frame);
    return m_pShadowCamera;
}

RwCamera* CShadowCamera::SetCenter(RwV3d* center) {
    void* frame = cameraFrame(m_pShadowCamera);
    float* pos = reinterpret_cast<float*>(raw(frame) + 0x50);
    std::memcpy(pos, center, 0xC);
    const float* matrix = reinterpret_cast<const float*>(raw(frame) + 0x20);
    const float back = at<float>(m_pShadowCamera, 0xAC) * -0.5f;
    pos[0] = matrix[0x20 / 4] * back + pos[0];
    pos[1] = matrix[0x24 / 4] * back + pos[1];
    pos[2] = matrix[0x28 / 4] * back + pos[2];
    ext_rwMatrixUpdate(raw(frame) + 0x20);
    ext_rwFrameUpdateObjects(frame);
    ext_rwFrameOrthoNormalize(frame);
    return m_pShadowCamera;
}

// ---- Update ---------------------------------------------------------
static void* shCamStdClumpRenderCB(void* atomic, void*) {
    void* old = at<void*>(atomic, 0x70);
    at<void*>(atomic, 0x70) =
        reinterpret_cast<void*>(&ext_atomicDefaultRender);
    ext_atomicDefaultRender(atomic);
    at<void*>(atomic, 0x70) =
        old ? old : reinterpret_cast<void*>(&ext_atomicDefaultRender);
    return atomic;
}

static void* shCamStdClumpRenderVehicleCB(void* atomic, void*) {
    if ((at<uint8>(atomic, 0x2) & 4) &&
        at<void*>(atomic, 0x70) !=
            reinterpret_cast<void*>(ext_renderVehicleLowDetailCB))
        ext_atomicDefaultRender(atomic);
    return atomic;
}

static void clearWhite(void* camera) {
    alignas(4) char colour[4];
    ext_crgbaCtor(colour, 0xFF, 0xFF, 0xFF, 0);
    ext_rwCameraClear(camera, colour, 3);
}

RwCamera* CShadowCamera::Update(RpClump* clump, bool isVehicle, CPed* ped) {
    clearWhite(m_pShadowCamera);
    if (!ext_rwCameraBeginUpdate(m_pShadowCamera))
        return m_pShadowCamera;
    state(14, 0);
    if (isVehicle) {
        state(20, 1);
        ext_setupVehicleVariables(clump);
        ext_carLodLerp = 1.0f;
    }
    void* geometry = at<void*>(ext_getFirstAtomic(clump), 0x30);
    const uint32 savedFlags = at<uint32>(geometry, 0x10);
    at<uint32>(geometry, 0x10) = savedFlags & 0xFFFFFF13u;
    ext_clumpForAllAtomics(
        clump,
        isVehicle ? &shCamStdClumpRenderVehicleCB : &shCamStdClumpRenderCB,
        nullptr);
    if (ped) {
        void* pedClump = at<void*>(ped, 0x650);
        if (pedClump) {
            const int8 entryIndex = at<int8>(ped, 0x8DC);
            const uint32 animId = at<uint32>(
                raw(ped) + 0x730 + static_cast<int32>(entryIndex) * 0x20, 0);
            const int32 boneId = animId == 0x2E ? 3 : 0x18;
            void* hierarchy = ext_getAnimHierarchy(at<void*>(ped, 0x20));
            char* matrices = raw(ext_hanimMatrixArray(hierarchy));
            const int32 index = ext_hanimIdGetIndex(hierarchy, boneId);
            void* frame = at<void*>(pedClump, 0x8);
            std::memcpy(raw(frame) + 0x20, matrices + index * 0x40, 0x40);
            if (animId == 0x2E) {
                const float offset[3] = {0.1f, -0.15f, 0.0f};
                ext_rwMatrixTranslate(raw(frame) + 0x20, offset, 1);
                ext_rwMatrixRotate(raw(frame) + 0x20, ext_yaxisIK, 90.0f, 1);
            }
            ext_rwFrameUpdateObjects(frame);
        }
        void* intelligence = at<void*>(ped, 0x538);
        if (ext_getTaskJetPack(intelligence))
            ext_renderJetPack(ext_getTaskJetPack(intelligence), ped);
        if (pedClump)
            ext_clumpForAllAtomics(pedClump, &shCamStdClumpRenderCB, nullptr);
    }
    InvertRaster();
    const RwRGBA black = {0, 0, 0, 0xFF};
    DrawOutlineBorder(black);
    if (isVehicle)
        state(20, 2);
    at<uint32>(geometry, 0x10) = savedFlags;
    ext_rwCameraEndUpdate(m_pShadowCamera);
    return m_pShadowCamera;
}

RwCamera* CShadowCamera::Update(RpAtomic* atomic) {
    clearWhite(m_pShadowCamera);
    if (!ext_rwCameraBeginUpdate(m_pShadowCamera))
        return m_pShadowCamera;
    void* geometry = at<void*>(atomic, 0x30);
    const uint32 savedFlags = at<uint32>(geometry, 0x10);
    at<uint32>(geometry, 0x10) = savedFlags & 0xFFFFFF03u;
    shCamStdClumpRenderCB(atomic, nullptr);
    at<uint32>(geometry, 0x10) = savedFlags;
    InvertRaster();
    ext_rwCameraEndUpdate(m_pShadowCamera);
    return m_pShadowCamera;
}

// ---- raster quads ---------------------------------------------------
void CShadowCamera::InvertRaster() {
    void* raster = cameraRaster(m_pShadowCamera);
    const float rhw = cameraInvRhw(m_pShadowCamera);
    const float w = static_cast<float>(rasterWidth(raster)) + 10.0f;
    const float h = static_cast<float>(rasterHeight(raster)) + 10.0f;
    Vertex verts[4];
    setVertex(verts[0], -10.0f, -10.0f, ext_rwIm2DGetNearScreenZ(), rhw,
              0xFFFFFFFFu);
    setVertex(verts[1], -10.0f, h, ext_rwIm2DGetNearScreenZ(), rhw,
              0xFFFFFFFFu);
    setVertex(verts[2], w, -10.0f, ext_rwIm2DGetNearScreenZ(), rhw,
              0xFFFFFFFFu);
    setVertex(verts[3], w, h, ext_rwIm2DGetNearScreenZ(), rhw, 0xFFFFFFFFu);
    state(6, 0);
    state(1, 0);
    state(12, 1);
    state(10, 10);
    state(11, 1);
    ext_im2dRenderPrimitive(4, verts, 4);
    state(6, 1);
    state(10, 5);
    state(11, 6);
}

RwRaster* CShadowCamera::DrawOutlineBorder(const RwRGBA& colour) {
    void* raster = cameraRaster(m_pShadowCamera);
    const float size = static_cast<float>(rasterWidth(raster));
    const float nearZ = ext_rwIm2DGetNearScreenZ();
    const float rhw = cameraInvRhw(m_pShadowCamera);
    const uint32 packed = static_cast<uint32>(colour.red) |
                          (static_cast<uint32>(colour.green) << 8) |
                          (static_cast<uint32>(colour.blue) << 16) |
                          (static_cast<uint32>(colour.alpha) << 24);
    const float hi = size + 1.5f;
    const float lo = size - 1.5f;
    const float quads[4][4][2] = {
        {{-1.5f, -1.5f}, {hi, -1.5f}, {hi, 1.5f}, {-1.5f, 1.5f}},
        {{-1.5f, -1.5f}, {1.5f, -1.5f}, {1.5f, hi}, {-1.5f, hi}},
        {{lo, -1.5f}, {hi, -1.5f}, {hi, hi}, {lo, hi}},
        {{-1.5f, lo}, {hi, lo}, {hi, hi}, {-1.5f, hi}},
    };
    Vertex verts[4];
    for (int i = 0; i < 4; i++)
        setVertex(verts[i], 0, 0, nearZ, rhw, packed);
    state(6, 0);
    state(12, 0);
    state(1, 0);
    static const uint16 indices[6] = {0, 1, 2, 0, 2, 3};
    for (const auto& quad : quads) {
        for (int i = 0; i < 4; i++) {
            verts[i].x = quad[i][0];
            verts[i].y = quad[i][1];
        }
        ext_im2dRenderIndexedPrimitive(3, verts, 4, indices, 6);
    }
    state(6, 1);
    state(12, 1);
    return static_cast<RwRaster*>(raster);
}

RwRaster* CShadowCamera::MakeGradientRaster() {
    if (!m_pShadowCamera)
        return nullptr;
    const float rhw = cameraInvRhw(m_pShadowCamera);
    const float nearZ = ext_rwIm2DGetNearScreenZ();
    void* raster = cameraRaster(m_pShadowCamera);
    const int32 height = rasterHeight(raster);
    if (height < 1)
        return nullptr;
    const float width = static_cast<float>(rasterWidth(raster));
    if (!ext_rwCameraBeginUpdate(m_pShadowCamera))
        return static_cast<RwRaster*>(raster);
    state(1, 0);
    state(6, 0);
    state(12, 0);
    state(11, 1);
    state(10, 10);
    state(7, 1);
    float alpha = 128.0f;
    const float step = 64.0f / static_cast<float>(height);
    for (int32 i = 0; i <= height; i++) {
        const uint32 grey =
            static_cast<uint32>(static_cast<uint8>(
                static_cast<int32>(alpha) & 0xFF)) *
            0x01010101u;
        Vertex verts[2];
        setVertex(verts[0], 0.0f, static_cast<float>(i), nearZ, rhw, grey);
        setVertex(verts[1], width, static_cast<float>(i), nearZ, rhw, grey);
        ext_im2dRenderLine(verts, 2, 0, 1);
        alpha -= step;
    }
    state(6, 1);
    state(11, 6);
    state(10, 5);
    state(7, 2);
    ext_rwCameraEndUpdate(m_pShadowCamera);
    return static_cast<RwRaster*>(raster);
}

RwRaster* CShadowCamera::GetRwRenderRaster() {
    return static_cast<RwRaster*>(cameraRaster(m_pShadowCamera));
}

RwTexture* CShadowCamera::GetRwRenderTexture() { return m_pShadowTexture; }

void CShadowCamera::ApplyAlphaMapToRaster() {
    void* raster = cameraRaster(m_pShadowCamera);
    if (!raster)
        return;
    void* image =
        ext_rwImageCreate(rasterWidth(raster), rasterHeight(raster), 32);
    if (!image)
        return;
    ext_rwImageAllocatePixels(image);
    InvertRaster();
    ext_rwImageSetFromRaster(image, raster);
    ext_rwImageMakeMask(image);
    ext_rwRasterSetFromImage(raster, image);
    ext_rwImageDestroy(image);
}

RwRaster* CShadowCamera::ShadowRasterRender(RwV2d* coords) {
    float x0, y0, x1, y1;
    if (coords) {
        const float* c = reinterpret_cast<const float*>(coords);
        x0 = c[0];
        y0 = c[1];
        x1 = c[2];
        y1 = c[3];
    } else {
        x0 = 0.83f;
        y0 = 0.02f;
        x1 = 0.98f;
        y1 = 0.17f;
    }
    // Global camera chain, not this (quirk): **RwEngineInstance.
    void* globalCamera = *reinterpret_cast<void**>(ext_rwEngineInstance);
    void* raster = cameraRaster(globalCamera);
    const float rhw = cameraInvRhw(globalCamera);
    const float w = static_cast<float>(rasterWidth(raster));
    const float h = static_cast<float>(rasterHeight(raster));
    state(11, 1);
    state(10, 2);
    state(9, 2);
    state(1, reinterpret_cast<std::uintptr_t>(
                 cameraRaster(m_pShadowCamera)));
    x0 *= w;
    y0 *= h;
    x1 *= w;
    y1 *= h;
    const float nearZ = ext_rwIm2DGetNearScreenZ();
    Vertex verts[4];
    setVertex(verts[0], x0, y0, nearZ, rhw, 0xFFFFFFFFu);
    verts[0].u = 0.0f;
    std::memset(&verts[0].u, 0xFF, sizeof(float)); // 0xFFFFFFFF bits
    verts[0].v = 0.0f;
    setVertex(verts[1], x0, y1, nearZ, rhw, 0xFFFFFFFFu);
    verts[1].u = 0.0f;
    verts[1].v = 1.0f;
    setVertex(verts[2], x1, y0, nearZ, rhw, 0xFFFFFFFFu);
    verts[2].u = 1.0f;
    verts[2].v = 0.0f;
    setVertex(verts[3], x1, y1, nearZ, rhw, 0xFFFFFFFFu);
    verts[3].u = 1.0f;
    verts[3].v = 1.0f;
    ext_im2dRenderPrimitive(4, verts, 4);
    state(11, 6);
    state(10, 5);
    return static_cast<RwRaster*>(raster);
}

RwRaster* CShadowCamera::RasterResample(RwRaster* source) {
    if (!m_pShadowCamera)
        return nullptr;
    void* raster = cameraRaster(m_pShadowCamera);
    const float rhw = cameraInvRhw(m_pShadowCamera);
    const float size = static_cast<float>(rasterWidth(raster));
    if (!ext_rwCameraBeginUpdate(m_pShadowCamera))
        return static_cast<RwRaster*>(raster);
    state(10, 2);
    state(11, 1);
    state(6, 0);
    state(9, 2);
    state(1, reinterpret_cast<std::uintptr_t>(source));
    const float nearZ = ext_rwIm2DGetNearScreenZ();
    const float u0 = 0.0f / size; // original: 0/width
    Vertex verts[4];
    setVertex(verts[0], 0.0f, 0.0f, nearZ, rhw, 0xFFFFFFFFu);
    verts[0].u = u0;
    verts[0].v = u0;
    setVertex(verts[1], 0.0f, size, nearZ, rhw, 0xFFFFFFFFu);
    verts[1].u = u0;
    verts[1].v = u0 + 1.0f;
    setVertex(verts[2], size, 0.0f, nearZ, rhw, 0xFFFFFFFFu);
    verts[2].u = u0 + 1.0f;
    verts[2].v = u0;
    setVertex(verts[3], size, size, nearZ, rhw, 0xFFFFFFFFu);
    verts[3].u = u0 + 1.0f;
    verts[3].v = u0 + 1.0f;
    ext_im2dRenderPrimitive(4, verts, 4);
    state(6, 1);
    state(10, 5);
    state(11, 6);
    ext_rwCameraEndUpdate(m_pShadowCamera);
    return static_cast<RwRaster*>(raster);
}

RwRaster* CShadowCamera::RasterBlur(RwRaster* raster, int32) {
    return m_pShadowCamera ? raster : nullptr;
}

RwRaster* CShadowCamera::RasterGradient(RwRaster* raster) {
    const float size = static_cast<float>(rasterWidth(raster));
    void* oldRaster = cameraRaster(m_pShadowCamera);
    cameraRaster(m_pShadowCamera) = raster;
    const float rhw = cameraInvRhw(m_pShadowCamera);
    if (ext_rwCameraBeginUpdate(m_pShadowCamera)) {
        state(10, 1);
        state(11, 3);
        state(6, 0);
        state(9, 2);
        state(1, reinterpret_cast<std::uintptr_t>(oldRaster));
        const float nearZ = ext_rwIm2DGetNearScreenZ();
        Vertex verts[4];
        setVertex(verts[0], 0.0f, 0.0f, nearZ, rhw, 0xFFFFFFFFu);
        verts[0].u = 0.0f;
        // verts[0].v and verts[1].x unwritten in the original.
        verts[1].y = size;
        verts[1].z = nearZ;
        verts[1].rhw = rhw;
        verts[1].colour = 0xFFFFFFFFu;
        verts[1].u = 0.0f;
        verts[1].v = 1.0f;
        setVertex(verts[2], size, 0.0f, nearZ, rhw, 0xFFFFFFFFu);
        verts[2].u = 0.0f; // quirk: not 1.0f
        verts[2].v = 1.0f;
        setVertex(verts[3], size, size, nearZ, rhw, 0xFFFFFFFFu);
        verts[3].u = 1.0f;
        verts[3].v = 1.0f;
        ext_im2dRenderPrimitive(4, verts, 4);
        state(6, 1);
        state(10, 5);
        state(11, 6);
        ext_rwCameraEndUpdate(m_pShadowCamera);
    }
    cameraRaster(m_pShadowCamera) = oldRaster;
    return raster;
}
