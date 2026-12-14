// CRealTimeShadow — reimplemented from the arm64 disassembly of
// the locked target (0x6DC18C..0x6DC990). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.
//
// Raw layouts used (TERAMATI):
// - CPhysical/CEntity: RwObject* +0x20, type/status byte +0x5A
//   (low 3 bits: 2 = vehicle, 3 = ped).
// - RwObject (RpAtomic/RpClump): type byte +0x00 (1 = atomic,
//   2 = clump, 3 = other), frame +0x08; RpAtomic bounding
//   sphere +0x38, resync flag byte +0x78 bit 1.
// - RwFrame: matrix +0x20. RpLight: frame +0x08.
// - RwCamera: raster +0x80 (via CShadowCamera::m_pShadowCamera).
// - MobileSettings::settings int32 +0xD8 (quality; 2 = high).
// - CRealTimeShadowManager (g_realTimeShadowMan, size 0x170):
//   m_IPCameraMB CShadowCamera +0x150, m_IPCameraGradient
//   CShadowCamera +0x160 (DWARF member names/offsets).
//
// The frustum/center/light-matrix blocks the original inlines
// are exactly CShadowCamera::SetFrustum/SetCenter/SetLight
// (already reversed in ShadowCamera.cpp), so they are called
// here instead of duplicated.

#include "RealTimeShadow.h"

#include <cstddef>
#include <cstring>

// ---- externals (asm-label = original mangled name) -----------------
void* ext_rpLightCreate(int32) asm("_Z13RpLightCreatei");
void ext_rpLightSetColor(void*, const float*)
    asm("_Z15RpLightSetColorP7RpLightPK10RwRGBAReal");
void* ext_rwFrameCreate() asm("_Z13RwFrameCreatev");
void ext_setFrame(void*, void*)
    asm("_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
void ext_rwFrameDestroy(void*) asm("_Z14RwFrameDestroyP7RwFrame");
void ext_rpLightDestroy(void*) asm("_Z14RpLightDestroyP7RpLight");
void ext_clumpBoundingSphere(void*, void*, bool)
    asm("_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb");
void ext_atomicResyncSphere(void*)
    asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
void ext_transformPoints(void*, const void*, int32, const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void ext_frameRotate(void*, const float*, float, int32)
    asm("_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType");
void ext_transformVector(void*, const float*, const void*)
    asm("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag");
bool ext_pedIsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");

extern char ext_settings[] asm("_ZN14MobileSettings8settingsE");
extern char ext_shadowMan[] asm("g_realTimeShadowMan");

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

static void* rwObjectOf(const CPhysical* physical) {
    return at<void*>(physical, 0x20);
}
static void* frameOf(const void* rwObject) {
    return at<void*>(rwObject, 0x8);
}
static const void* frameMatrixOf(const void* rwObject) {
    return raw(frameOf(rwObject)) + 0x20;
}

// ---- ctor / dtor / Destroy ------------------------------------------
// Spheres intentionally untouched (TERAMATI).
CRealTimeShadow::CRealTimeShadow()
    : m_pPhysical(nullptr), m_usedThisFrame(0), m_fadeVal(0),
      m_ShadowCamera(nullptr), m_bAAResample(false), m_nNumBlurPass(0),
      m_bGradientDistDisappear(false), m_rpObjectType(0xFFFFFFFFu),
      m_pDirectionalLight(nullptr) {}

CRealTimeShadow::~CRealTimeShadow() { Destroy(); }

void CRealTimeShadow::Destroy() {
    if (m_ShadowCamera) {
        // ~CShadowCamera tail-calls its Destroy() (TERAMATI in
        // ShadowCamera.cpp), matching the original sequence.
        delete m_ShadowCamera;
        m_ShadowCamera = nullptr;
    }
    void* light = m_pDirectionalLight;
    m_pPhysical = nullptr;
    m_rpObjectType = 0xFFFFFFFFu;
    if (light) {
        void* frame = frameOf(light);
        ext_setFrame(light, nullptr);
        ext_rwFrameDestroy(frame); // even when frame is null
        ext_rpLightDestroy(light);
        m_pDirectionalLight = nullptr;
    }
}

// ---- Create ----------------------------------------------------------
bool CRealTimeShadow::Create(int32 type, bool aaResample,
                             int32 numBlurPass,
                             bool gradientDistDisappear) {
    m_pDirectionalLight =
        static_cast<RpLight*>(ext_rpLightCreate(1));
    if (!m_pDirectionalLight)
        return false;
    const float colour[4] = {0.8f, 0.8f, 0.8f, 0.0f};
    ext_rpLightSetColor(m_pDirectionalLight, colour);
    ext_setFrame(m_pDirectionalLight, ext_rwFrameCreate());

    const int32 sizePow2 = type == 0 ? 9 : type == 1 ? 8 : 4;
    m_ShadowCamera = new CShadowCamera();
    if (!m_ShadowCamera->Create(sizePow2)) {
        Destroy();
        return false;
    }
    m_ShadowCamera->SetLight(m_pDirectionalLight);
    m_nNumBlurPass = static_cast<uint32>(numBlurPass);
    m_bAAResample = aaResample;
    m_bGradientDistDisappear = gradientDistDisappear;
    return true;
}

// ---- SetShadowedObject ------------------------------------------------
bool CRealTimeShadow::SetShadowedObject(CPhysical* physical) {
    m_pPhysical = physical;
    void* rwObject = rwObjectOf(physical);
    if (!rwObject)
        return false; // m_pPhysical stays set (quirk)
    const uint32 type = at<uint8>(rwObject, 0x0);
    m_rpObjectType = type;
    if (type - 1 > 2) { // not 1/2/3
        Destroy();
        return false;
    }
    if (type == 1) { // RpAtomic
        if (at<uint8>(rwObject, 0x78) & 2)
            ext_atomicResyncSphere(rwObject);
        std::memcpy(&m_ClumpBoundingSphere, raw(rwObject) + 0x38,
                    sizeof(RwSphere));
    } else if (type == 2) { // RpClump
        ext_clumpBoundingSphere(rwObject, &m_ClumpBoundingSphere, true);
    }
    if (type != 3) {
        m_ClumpWorldBoundingSphere.radius = m_ClumpBoundingSphere.radius;
        ext_transformPoints(m_ClumpWorldBoundingSphere.centre,
                            m_ClumpBoundingSphere.centre, 1,
                            frameMatrixOf(rwObject));
    }
    // Type 3 reaches here with stale spheres (quirk).
    const float frustum = m_ClumpBoundingSphere.radius * 1.1f;
    m_ShadowCamera->SetFrustum(frustum);
    m_ShadowCamera->SetCenter(
        reinterpret_cast<RwV3d*>(m_ClumpWorldBoundingSphere.centre));
    return true;
}

// ---- SetLightProperties -----------------------------------------------
RwFrame* CRealTimeShadow::SetLightProperties(float angleX, float angleY,
                                             bool copyToCamera) {
    void* frame = frameOf(m_pDirectionalLight); // light unchecked
    if (!frame)
        return nullptr;
    const float axisY[3] = {0.0f, 1.0f, 0.0f};
    ext_frameRotate(frame, axisY, -angleX, 0);
    const float axisX[3] = {1.0f, 0.0f, 0.0f};
    float rotated[3];
    ext_transformVector(rotated, axisX, raw(frame) + 0x20);
    ext_frameRotate(frame, rotated, angleY, 2);
    if (copyToCamera)
        m_ShadowCamera->SetLight(m_pDirectionalLight);
    return static_cast<RwFrame*>(frame);
}

CShadowCamera* CRealTimeShadow::GetShadowCamera() {
    return m_ShadowCamera;
}

// ---- Update -------------------------------------------------------------
RwTexture* CRealTimeShadow::Update() {
    if (m_rpObjectType == 1 || m_rpObjectType == 2) {
        ext_transformPoints(m_ClumpWorldBoundingSphere.centre,
                            m_ClumpBoundingSphere.centre, 1,
                            frameMatrixOf(rwObjectOf(m_pPhysical)));
    }
    CPed* ped = nullptr;
    if (at<int32>(ext_settings, 0xD8) == 2 &&
        (at<uint8>(m_pPhysical, 0x5A) & 7) == 3 &&
        ext_pedIsPlayer(m_pPhysical)) {
        ped = reinterpret_cast<CPed*>(m_pPhysical);
    }
    const float frustum = m_ClumpBoundingSphere.radius * 1.1f;
    m_ShadowCamera->SetFrustum(frustum);
    m_ShadowCamera->SetCenter(
        reinterpret_cast<RwV3d*>(m_ClumpWorldBoundingSphere.centre));

    if (m_rpObjectType == 1) {
        m_ShadowCamera->Update(
            static_cast<RpAtomic*>(rwObjectOf(m_pPhysical)));
    } else if (m_rpObjectType == 2) {
        const bool isVehicle =
            (at<uint8>(m_pPhysical, 0x5A) & 7) == 2;
        m_ShadowCamera->Update(
            static_cast<RpClump*>(rwObjectOf(m_pPhysical)), isVehicle,
            ped);
    }

    // No blur is ever performed (quirk): the pass count only
    // decides whether the gradient camera gets a null raster
    // when the manager MB camera has no RwCamera.
    void* raster = at<void*>(m_ShadowCamera->m_pShadowCamera, 0x80);
    if (m_nNumBlurPass != 0 &&
        at<void*>(ext_shadowMan, 0x150) == nullptr) {
        raster = nullptr;
    }
    if (at<int32>(ext_settings, 0xD8) != 2 &&
        m_bGradientDistDisappear) {
        CShadowCamera* gradient =
            reinterpret_cast<CShadowCamera*>(ext_shadowMan + 0x160);
        gradient->RasterGradient(static_cast<RwRaster*>(raster));
    }
    return m_ShadowCamera->m_pShadowTexture;
}

RwTexture* CRealTimeShadow::GetShadowRwTexture() {
    return m_ShadowCamera->m_pShadowTexture; // unchecked (quirk)
}

void CRealTimeShadow::DrawBorderAroundTexture(const RwRGBA& colour) {
    m_ShadowCamera->DrawOutlineBorder(colour); // unchecked (quirk)
}

// ---- Render ---------------------------------------------------------------
void CRealTimeShadow::Render(int32 index, float /*scale*/) {
    // Floor division by 4, as the original's add-3/mask/shift
    // sequence computes it (TERAMATI; the a+3 overflow edge for
    // index near INT32_MAX is BELUM TERBUKTI / not reproduced).
    int32 quot = index / 4;
    int32 rem = index % 4;
    if (rem < 0) {
        quot--;
        rem += 4;
    }
    float coords[4];
    coords[0] = static_cast<float>(rem) * 0.2f + 0.02f;
    coords[1] = static_cast<float>(quot) * 0.2f + 0.02f;
    coords[2] = static_cast<float>(rem) * 0.2f + 0.22f;
    coords[3] = static_cast<float>(quot) * 0.2f + 0.22f;
    m_ShadowCamera->ShadowRasterRender(
        reinterpret_cast<RwV2d*>(coords));
}
