// Host tests for CRealTimeShadow (reversed, not device-verified).
// RW/engine externals are stubbed strong here only; symbols
// already reversed elsewhere (CShadowCamera, CPed::IsPlayer)
// are weak so a strong definition wins when linked together.

#include "../source/game/Renderer/RealTimeShadow.h"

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
static Fake g_light, g_lightFrame, g_camera, g_raster, g_texture;
static Fake g_physical, g_rwObject, g_rwFrame;
static bool g_lightCreateFails;
static bool g_shadowCreateFails;
static bool g_isPlayer;
static int g_calls[64];
static float g_colour[4];
static int g_createSize;
static float g_frustum;
static float g_center[3];
static float g_rotateAngle[2];
static int g_rotateMode[2];
static float g_rotateAxis[2][3];
static void* g_gradientThis;
static void* g_gradientRaster;
static float g_renderCoords[4];
static RwRGBA g_borderColour;
static bool g_updateVehicle;
static void* g_updatePed;
static void* g_updateObject;

enum Call {
    kLightCreate, kLightColour, kFrameCreate, kSetFrame, kFrameDestroy,
    kLightDestroy, kClumpSphere, kAtomicResync, kTransformPoints,
    kFrameRotate, kTransformVector, kShadowCtor, kShadowDtor,
    kShadowCreate, kSetLight, kSetFrustum, kSetCenter, kUpdateAtomic,
    kUpdateClump, kGradient, kBorder, kRasterRender, kIsPlayer,
};

// Globals reached through asm labels in RealTimeShadow.cpp.
alignas(16) char stub_settings[0x1000]
    asm("_ZN14MobileSettings8settingsE");
alignas(16) char stub_shadowMan[0x170] asm("g_realTimeShadowMan");
static int32& settingsQuality() {
    return *reinterpret_cast<int32*>(stub_settings + 0xD8);
}

// ---- strong stubs (RW engine, not yet reversed) ----------------------
void* stub_lightCreate(int type) asm("_Z13RpLightCreatei");
void* stub_lightCreate(int type) {
    g_calls[kLightCreate]++;
    CHECK(type == 1);
    return g_lightCreateFails ? nullptr : &g_light;
}
void stub_lightColour(void*, const float* c)
    asm("_Z15RpLightSetColorP7RpLightPK10RwRGBAReal");
void stub_lightColour(void*, const float* c) {
    g_calls[kLightColour]++;
    std::memcpy(g_colour, c, sizeof(g_colour));
}
void* stub_frameCreate() asm("_Z13RwFrameCreatev");
void* stub_frameCreate() {
    g_calls[kFrameCreate]++;
    return &g_lightFrame;
}
void stub_setFrame(void* obj, void* frame)
    asm("_Z25_rwObjectHasFrameSetFramePvP7RwFrame");
void stub_setFrame(void* obj, void* frame) {
    g_calls[kSetFrame]++;
    *reinterpret_cast<void**>(static_cast<char*>(obj) + 0x8) = frame;
}
void stub_frameDestroy(void*) asm("_Z14RwFrameDestroyP7RwFrame");
void stub_frameDestroy(void*) { g_calls[kFrameDestroy]++; }
void stub_lightDestroy(void*) asm("_Z14RpLightDestroyP7RpLight");
void stub_lightDestroy(void*) { g_calls[kLightDestroy]++; }
void stub_clumpSphere(void*, void* sphere, bool)
    asm("_Z24RpClumpGetBoundingSphereP7RpClumpP8RwSphereb");
void stub_clumpSphere(void*, void* sphere, bool) {
    g_calls[kClumpSphere]++;
    float* s = static_cast<float*>(sphere);
    s[0] = 1.0f; s[1] = 2.0f; s[2] = 3.0f; s[3] = 4.0f;
}
void stub_atomicResync(void*)
    asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
void stub_atomicResync(void*) { g_calls[kAtomicResync]++; }
void stub_transformPoints(void* out, const void* in, int count,
                          const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void stub_transformPoints(void* out, const void* in, int count,
                          const void*) {
    g_calls[kTransformPoints]++;
    CHECK(count == 1);
    float* o = static_cast<float*>(out);
    const float* i = static_cast<const float*>(in);
    o[0] = i[0] + 10.0f; o[1] = i[1] + 20.0f; o[2] = i[2] + 30.0f;
}
void stub_frameRotate(void*, const float* axis, float angle, int mode)
    asm("_Z13RwFrameRotateP7RwFramePK5RwV3df15RwOpCombineType");
void stub_frameRotate(void*, const float* axis, float angle, int mode) {
    const int n = g_calls[kFrameRotate]++;
    if (n < 2) {
        g_rotateAngle[n] = angle;
        g_rotateMode[n] = mode;
        std::memcpy(g_rotateAxis[n], axis, sizeof(g_rotateAxis[n]));
    }
}
void stub_transformVector(void* out, const float* in, const void*)
    asm("_Z20RwV3dTransformVectorP5RwV3dPKS_PK11RwMatrixTag");
void stub_transformVector(void* out, const float* in, const void*) {
    g_calls[kTransformVector]++;
    float* o = static_cast<float*>(out);
    o[0] = in[1]; o[1] = in[2]; o[2] = in[0]; // recognisable shuffle
}

// ---- weak stubs (already reversed elsewhere) --------------------------
__attribute__((weak)) CShadowCamera::CShadowCamera()
    : m_pShadowCamera(reinterpret_cast<RwCamera*>(&g_camera)),
      m_pShadowTexture(reinterpret_cast<RwTexture*>(&g_texture)) {
    g_calls[kShadowCtor]++;
    g_camera.at<void*>(0x80) = &g_raster;
}
__attribute__((weak)) CShadowCamera::~CShadowCamera() {
    g_calls[kShadowDtor]++;
}
__attribute__((weak)) RwCamera* CShadowCamera::Create(int32 sizePow2) {
    g_calls[kShadowCreate]++;
    g_createSize = sizePow2;
    return g_shadowCreateFails ? nullptr : m_pShadowCamera;
}
__attribute__((weak)) RwCamera* CShadowCamera::SetLight(RpLight*) {
    g_calls[kSetLight]++;
    return m_pShadowCamera;
}
__attribute__((weak)) RwCamera* CShadowCamera::SetFrustum(float f) {
    g_calls[kSetFrustum]++;
    g_frustum = f;
    return m_pShadowCamera;
}
__attribute__((weak)) RwCamera* CShadowCamera::SetCenter(RwV3d* c) {
    g_calls[kSetCenter]++;
    std::memcpy(g_center, c, sizeof(g_center));
    return m_pShadowCamera;
}
__attribute__((weak)) RwCamera* CShadowCamera::Update(RpAtomic* a) {
    g_calls[kUpdateAtomic]++;
    g_updateObject = a;
    return m_pShadowCamera;
}
__attribute__((weak)) RwCamera* CShadowCamera::Update(RpClump* c,
                                                      bool isVehicle,
                                                      CPed* ped) {
    g_calls[kUpdateClump]++;
    g_updateObject = c;
    g_updateVehicle = isVehicle;
    g_updatePed = ped;
    return m_pShadowCamera;
}
__attribute__((weak)) RwRaster* CShadowCamera::RasterGradient(
    RwRaster* raster) {
    g_calls[kGradient]++;
    g_gradientThis = this;
    g_gradientRaster = raster;
    return raster;
}
__attribute__((weak)) RwRaster* CShadowCamera::DrawOutlineBorder(
    const RwRGBA& colour) {
    g_calls[kBorder]++;
    g_borderColour = colour;
    return nullptr;
}
__attribute__((weak)) RwRaster* CShadowCamera::ShadowRasterRender(
    RwV2d* coords) {
    g_calls[kRasterRender]++;
    std::memcpy(g_renderCoords, coords, sizeof(g_renderCoords));
    return nullptr;
}
__attribute__((weak)) bool stub_isPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool stub_isPlayer(const void*) {
    g_calls[kIsPlayer]++;
    return g_isPlayer;
}

static void reset() {
    std::memset(g_calls, 0, sizeof(g_calls));
    std::memset(stub_settings, 0, sizeof(stub_settings));
    std::memset(stub_shadowMan, 0, sizeof(stub_shadowMan));
    g_light = Fake(); g_lightFrame = Fake(); g_camera = Fake();
    g_physical = Fake(); g_rwObject = Fake(); g_rwFrame = Fake();
    g_lightCreateFails = g_shadowCreateFails = g_isPlayer = false;
    g_physical.at<void*>(0x20) = &g_rwObject;
    g_rwObject.at<void*>(0x8) = &g_rwFrame;
}

int main() {
    // Ctor defaults; spheres untouched.
    reset();
    {
        CRealTimeShadow s;
        s.m_ClumpBoundingSphere.radius = 7.0f;
        CRealTimeShadow t;
        CHECK(t.m_pPhysical == nullptr);
        CHECK(t.m_usedThisFrame == 0 && t.m_fadeVal == 0);
        CHECK(t.m_ShadowCamera == nullptr);
        CHECK(!t.m_bAAResample && t.m_nNumBlurPass == 0);
        CHECK(!t.m_bGradientDistDisappear);
        CHECK(t.m_rpObjectType == 0xFFFFFFFFu);
        CHECK(t.m_pDirectionalLight == nullptr);
        CHECK(s.GetClumpBoundingSphere() == &s.m_ClumpBoundingSphere);
        CHECK(s.GetClumpWorldBoundingSphere() ==
              &s.m_ClumpWorldBoundingSphere);
        CHECK(s.GetShadowCamera() == nullptr);
    }

    // Create: size mapping, colour, fields stored on success.
    for (int type = 0; type < 3; type++) {
        reset();
        CRealTimeShadow s;
        CHECK(s.Create(type, true, 3, true));
        CHECK(g_createSize == (type == 0 ? 9 : type == 1 ? 8 : 4));
        CHECK_F(g_colour[0], 0.8f); CHECK_F(g_colour[3], 0.0f);
        CHECK(s.m_bAAResample && s.m_nNumBlurPass == 3);
        CHECK(s.m_bGradientDistDisappear);
        CHECK(g_calls[kSetLight] == 1);
        CHECK(s.GetShadowCamera() == s.m_ShadowCamera);
        CHECK(s.GetShadowRwTexture() ==
              reinterpret_cast<RwTexture*>(&g_texture));
        s.Destroy();
        CHECK(s.m_ShadowCamera == nullptr);
        CHECK(s.m_pDirectionalLight == nullptr);
        CHECK(g_calls[kShadowDtor] == 1);
        CHECK(g_calls[kFrameDestroy] == 1);
        CHECK(g_calls[kLightDestroy] == 1);
        s.Destroy(); // idempotent on empty
        CHECK(g_calls[kLightDestroy] == 1);
    }

    // Create: light failure touches nothing else.
    reset();
    g_lightCreateFails = true;
    {
        CRealTimeShadow s;
        s.m_nNumBlurPass = 5;
        CHECK(!s.Create(0, true, 3, true));
        CHECK(s.m_ShadowCamera == nullptr);
        CHECK(s.m_nNumBlurPass == 5); // not stored (quirk)
        CHECK(g_calls[kShadowCtor] == 0);
    }

    // Create: shadow-camera failure destroys light + camera.
    reset();
    g_shadowCreateFails = true;
    {
        CRealTimeShadow s;
        CHECK(!s.Create(1, false, 0, false));
        CHECK(s.m_ShadowCamera == nullptr);
        CHECK(s.m_pDirectionalLight == nullptr);
        CHECK(g_calls[kShadowDtor] == 1);
        CHECK(g_calls[kLightDestroy] == 1);
    }

    // SetShadowedObject: null RwObject keeps m_pPhysical (quirk).
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        g_physical.at<void*>(0x20) = nullptr;
        CHECK(!s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        CHECK(s.m_pPhysical ==
              reinterpret_cast<CPhysical*>(&g_physical));
        CHECK(s.m_rpObjectType == 0xFFFFFFFFu);
    }

    // SetShadowedObject: bad type destroys itself.
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        g_rwObject.at<uint8>(0) = 7;
        CHECK(!s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        CHECK(s.m_pPhysical == nullptr);
        CHECK(s.m_ShadowCamera == nullptr);
        CHECK(s.m_rpObjectType == 0xFFFFFFFFu);
    }

    // SetShadowedObject: clump (2) and atomic (1) and other (3).
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        g_rwObject.at<uint8>(0) = 2;
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        CHECK(s.m_rpObjectType == 2);
        CHECK_F(s.m_ClumpBoundingSphere.radius, 4.0f);
        CHECK_F(s.m_ClumpWorldBoundingSphere.radius, 4.0f);
        CHECK_F(s.m_ClumpWorldBoundingSphere.centre[0], 11.0f);
        CHECK_F(g_frustum, 4.4f);
        CHECK_F(g_center[1], 22.0f);

        g_rwObject.at<uint8>(0) = 1;
        g_rwObject.at<uint8>(0x78) = 2;
        float* sphere = reinterpret_cast<float*>(
            g_rwObject.bytes + 0x38);
        sphere[0] = 5; sphere[1] = 6; sphere[2] = 7; sphere[3] = 2;
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        CHECK(g_calls[kAtomicResync] == 1);
        CHECK_F(s.m_ClumpBoundingSphere.radius, 2.0f);
        CHECK_F(g_frustum, 2.2f);

        // Type 3: stale spheres, no transform (quirk).
        const int transforms = g_calls[kTransformPoints];
        g_rwObject.at<uint8>(0) = 3;
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        CHECK(g_calls[kTransformPoints] == transforms);
        CHECK_F(g_frustum, 2.2f);
    }

    // SetLightProperties: rotations, optional camera copy, null frame.
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        RwFrame* frame = s.SetLightProperties(30.0f, -45.0f, true);
        CHECK(frame == reinterpret_cast<RwFrame*>(&g_lightFrame));
        CHECK_F(g_rotateAngle[0], -30.0f);
        CHECK(g_rotateMode[0] == 0);
        CHECK_F(g_rotateAxis[0][1], 1.0f);
        CHECK_F(g_rotateAngle[1], -45.0f);
        CHECK(g_rotateMode[1] == 2);
        CHECK_F(g_rotateAxis[1][2], 1.0f); // shuffled axisX
        CHECK(g_calls[kSetLight] == 2);    // Create + copy
        CHECK(s.SetLightProperties(1.0f, 2.0f, false) == frame);
        CHECK(g_calls[kSetLight] == 2);
        g_light.at<void*>(0x8) = nullptr;
        CHECK(s.SetLightProperties(1.0f, 2.0f, true) == nullptr);
    }

    // Update: clump + vehicle, gradient on (quality != 2).
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 2, true));
        g_rwObject.at<uint8>(0) = 2;
        g_physical.at<uint8>(0x5A) = 2; // vehicle
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        RwTexture* tex = s.Update();
        CHECK(tex == reinterpret_cast<RwTexture*>(&g_texture));
        CHECK(g_calls[kUpdateClump] == 1 && g_updateVehicle);
        CHECK(g_updatePed == nullptr);
        CHECK(g_calls[kGradient] == 1);
        CHECK(g_gradientThis == stub_shadowMan + 0x160);
        // Blur passes set + MB camera absent -> null raster (quirk).
        CHECK(g_gradientRaster == nullptr);
        // MB camera present -> real raster.
        *reinterpret_cast<void**>(stub_shadowMan + 0x150) = &g_camera;
        s.Update();
        CHECK(g_gradientRaster == &g_raster);
        // Quality 2 skips gradient entirely.
        settingsQuality() = 2;
        const int grad = g_calls[kGradient];
        s.Update();
        CHECK(g_calls[kGradient] == grad);
    }

    // Update: atomic, player ped passed only at quality 2.
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        g_rwObject.at<uint8>(0) = 2;
        g_physical.at<uint8>(0x5A) = 3; // ped
        g_isPlayer = true;
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        settingsQuality() = 2;
        s.Update();
        CHECK(g_updatePed == &g_physical);
        CHECK(!g_updateVehicle);
        settingsQuality() = 1;
        s.Update();
        CHECK(g_updatePed == nullptr);
        // Atomic path.
        g_rwObject.at<uint8>(0) = 1;
        float* sphere = reinterpret_cast<float*>(
            g_rwObject.bytes + 0x38);
        sphere[3] = 1.0f;
        CHECK(s.SetShadowedObject(
            reinterpret_cast<CPhysical*>(&g_physical)));
        s.Update();
        CHECK(g_calls[kUpdateAtomic] == 1);
        CHECK(g_calls[kGradient] == 0); // gradient off
    }

    // DrawBorder + Render coords (incl. negative floor division).
    reset();
    {
        CRealTimeShadow s;
        CHECK(s.Create(0, false, 0, false));
        const RwRGBA colour = {1, 2, 3, 4};
        s.DrawBorderAroundTexture(colour);
        CHECK(g_calls[kBorder] == 1);
        CHECK(g_borderColour.red == 1 && g_borderColour.alpha == 4);
        s.Render(6, 99.0f); // float ignored
        CHECK_F(g_renderCoords[0], 0.42f);
        CHECK_F(g_renderCoords[1], 0.22f);
        CHECK_F(g_renderCoords[2], 0.62f);
        CHECK_F(g_renderCoords[3], 0.42f);
        s.Render(-1, 0.0f); // quot -1, rem 3
        CHECK_F(g_renderCoords[0], 0.62f);
        CHECK_F(g_renderCoords[1], -0.18f);
        CHECK_F(g_renderCoords[2], 0.82f);
        CHECK_F(g_renderCoords[3], 0.02f);
    }

    if (failures == 0)
        std::printf("test_real_time_shadow: all checks passed\n");
    return failures ? 1 : 0;
}
