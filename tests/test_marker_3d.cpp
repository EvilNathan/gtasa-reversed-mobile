// Host tests for C3dMarker (reversed, not device-verified).
// Weak stubs first for already-reversed symbols (CMatrix/CVector/
// CrossProduct/CColStore/CWorld/CTimer/C3dMarkers array), strong
// stubs for RenderWare/emu/free functions not yet reversed.

#undef NDEBUG
#include "../source/game/Renderer/Marker3d.h"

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

// ---- weak stubs: already reversed elsewhere ---------------------------
#define WEAK_FN(ret, name, mangled, args)                                  \
    __attribute__((weak)) ret name args asm(mangled);                      \
    __attribute__((weak)) ret name args

static void copyFromRw(CMatrix& m, const RwMatrixTag* rw) {
    const float* f = reinterpret_cast<const float*>(rw);
    m.xx = f[0]; m.yx = f[1]; m.zx = f[2];
    m.xy = f[4]; m.yy = f[5]; m.zy = f[6];
    m.xz = f[8]; m.yz = f[9]; m.zz = f[10];
    m.tx = f[12]; m.ty = f[13]; m.tz = f[14];
}
static void copyToRw(const CMatrix& m, RwMatrixTag* rw) {
    float* f = reinterpret_cast<float*>(rw);
    f[0] = m.xx; f[1] = m.yx; f[2] = m.zx;
    f[4] = m.xy; f[5] = m.yy; f[6] = m.zy;
    f[8] = m.xz; f[9] = m.yz; f[10] = m.zz;
    f[12] = m.tx; f[13] = m.ty; f[14] = m.tz;
}
WEAK_FN(void, stub_matDtor, "_ZN7CMatrixD1Ev", (CMatrix*)) {}
WEAK_FN(void, stub_matAttach, "_ZN7CMatrix6AttachEP11RwMatrixTagb",
        (CMatrix* self, RwMatrixTag* rw, bool owner)) {
    self->m_pRwMat = rw;
    self->m_owner = owner ? 1u : 0u;
    copyFromRw(*self, rw);
}
WEAK_FN(void, stub_matUnity, "_ZN7CMatrix8SetUnityEv", (CMatrix* self)) {
    self->xx = self->yy = self->zz = 1.0f;
    self->yx = self->zx = self->xy = self->zy = self->xz = self->yz = 0.0f;
    self->tx = self->ty = self->tz = 0.0f;
}
WEAK_FN(void, stub_matUpdateRW, "_ZNK7CMatrix8UpdateRWEv",
        (const CMatrix* self)) {
    if (self->m_pRwMat)
        copyToRw(*self, self->m_pRwMat);
}
WEAK_FN(CMatrix&, stub_matAssign, "_ZN7CMatrixaSERKS_",
        (CMatrix* self, const CMatrix& other)) {
    RwMatrixTag* rw = self->m_pRwMat;
    uint32 owner = self->m_owner;
    float* dst = reinterpret_cast<float*>(self);
    const float* src = reinterpret_cast<const float*>(&other);
    for (int i = 0; i < 16; i++)
        dst[i] = src[i];
    self->m_pRwMat = rw;
    self->m_owner = owner;
    stub_matUpdateRW(self);
    return *self;
}
WEAK_FN(void, stub_normalise, "_ZN7CVector9NormaliseEv", (CVector* self)) {
    const float len = std::sqrt(self->x * self->x + self->y * self->y +
                                self->z * self->z);
    if (len > 0.0f) {
        self->x /= len; self->y /= len; self->z /= len;
    } else {
        self->x = 1.0f;
    }
}
WEAK_FN(CVector, stub_cross, "_Z12CrossProductRK7CVectorS1_",
        (const CVector& a, const CVector& b)) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
static bool g_collisionLoaded = true;
static CVector g_collisionPos;
static int g_collisionArea = -1;
WEAK_FN(bool, stub_hasCollision,
        "_ZN9CColStore18HasCollisionLoadedERK7CVectori",
        (const CVector& pos, int area)) {
    g_collisionPos = pos;
    g_collisionArea = area;
    return g_collisionLoaded;
}
static bool g_groundFound = true;
static float g_groundZ = 10.0f;
static float g_groundArgs[3];
WEAK_FN(float, stub_findGround,
        "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
        (float x, float y, float z, bool* found, void** entity)) {
    g_groundArgs[0] = x; g_groundArgs[1] = y; g_groundArgs[2] = z;
    CHECK(entity == nullptr);
    *found = g_groundFound;
    return g_groundZ;
}
__attribute__((weak)) uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) RpClump* C3dMarkers::m_pRpClumpArray[7];

// ---- strong stubs: not yet reversed -----------------------------------
#define STUB_FN(ret, name, mangled, args)                                  \
    ret name args asm(mangled);                                            \
    ret name args

struct FakeMaterial { char pad[8]; uint32 colour; };
static FakeMaterial g_material;
static void* g_matList[1] = {&g_material};
struct FakeGeometry {
    char pad0[0x10];
    uint32 flags; // +0x10
    char pad1[0x28 - 0x14];
    void** mats;  // +0x28
};
static FakeGeometry g_geometry = {{}, 0, {}, g_matList};
struct FakeAtomic {
    char pad0[8];
    void* frame;    // +0x8
    char pad1[0x30 - 0x10];
    void* geometry; // +0x30
    char pad2[0x70 - 0x38];
    void (*renderCB)(void*); // +0x70
};
static char g_srcFrame[0x80];
static char g_cloneFrame[0x80];
static int g_renderCBCalls;
static void fakeRenderCB(void*) { g_renderCBCalls++; }
static FakeAtomic g_srcAtomic = {{}, g_srcFrame, {}, &g_geometry, {},
                                 &fakeRenderCB};
static FakeAtomic g_cloneAtomic = {{}, nullptr, {}, &g_geometry, {},
                                   &fakeRenderCB};
static void* g_forAllClump;
static void* g_cloneSrc;
static void* g_setFrameAtomic;
static void* g_setFrameFrame;
static void* g_callbackAtomic;
static void* g_callbackFn;
static int g_atomicDestroyCalls, g_frameDestroyCalls;
static void* g_destroyedAtomic;
static void* g_destroyedFrame;
static int g_stateSets[32][2];
static int g_stateSetCount;
static void* g_frameUpdated;
static float g_alphaModulate = -1.0f;
static int g_disableAlphaCalls, g_resetColoursCalls;
static float g_bright = -1.0f;

STUB_FN(void, stub_forAll,
        "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
        (void* clump, void* cb, void* data)) {
    g_forAllClump = clump;
    auto fn = reinterpret_cast<void* (*)(void*, void*)>(cb);
    fn(&g_srcAtomic, data);
}
STUB_FN(void*, stub_markerCB, "_Z14MarkerAtomicCBP8RpAtomicPv",
        (void* atomic, void* data)) {
    *static_cast<void**>(data) = atomic;
    return atomic;
}
STUB_FN(void*, stub_clone, "_Z13RpAtomicCloneP8RpAtomic", (void* atomic)) {
    g_cloneSrc = atomic;
    return &g_cloneAtomic;
}
STUB_FN(void*, stub_frameCreate, "_Z13RwFrameCreatev", ()) {
    std::memset(g_cloneFrame, 0, sizeof(g_cloneFrame));
    float* f = reinterpret_cast<float*>(g_cloneFrame + 0x20);
    f[0] = f[5] = f[10] = f[15] = 1.0f;
    return g_cloneFrame;
}
STUB_FN(void, stub_setFrame, "_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
        (void* atomic, void* frame)) {
    g_setFrameAtomic = atomic;
    g_setFrameFrame = frame;
    static_cast<FakeAtomic*>(atomic)->frame = frame;
}
STUB_FN(void, stub_setCallback,
        "_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E",
        (void* atomic, void* cb)) {
    g_callbackAtomic = atomic;
    g_callbackFn = cb;
}
STUB_FN(void, stub_atomicDestroy, "_Z15RpAtomicDestroyP8RpAtomic",
        (void* atomic)) {
    g_atomicDestroyCalls++;
    g_destroyedAtomic = atomic;
}
STUB_FN(void, stub_frameDestroy, "_Z14RwFrameDestroyP7RwFrame",
        (void* frame)) {
    g_frameDestroyCalls++;
    g_destroyedFrame = frame;
}
STUB_FN(void, stub_stateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
        (int state, void* value)) {
    g_stateSets[g_stateSetCount][0] = state;
    g_stateSets[g_stateSetCount][1] =
        static_cast<int>(reinterpret_cast<intptr_t>(value));
    g_stateSetCount++;
}
STUB_FN(void, stub_frameUpdate, "_Z20RwFrameUpdateObjectsP7RwFrame",
        (void* frame)) {
    g_frameUpdated = frame;
}
STUB_FN(void, stub_enableAlpha, "_Z23emu_EnableAlphaModulatef",
        (float alpha)) {
    g_alphaModulate = alpha;
}
STUB_FN(void, stub_disableAlpha, "_Z24emu_DisableAlphaModulatev", ()) {
    g_disableAlphaCalls++;
}
STUB_FN(void, stub_bright, "_Z22SetBrightMarkerColoursf", (float b)) {
    g_bright = b;
}
STUB_FN(void, stub_reset, "_Z33ReSetAmbientAndDirectionalColoursv", ()) {
    g_resetColoursCalls++;
}
STUB_FN(void, stub_matMul, "_ZmlRK7CMatrixS1_",
        (CMatrix* out, const CMatrix& a, const CMatrix& b)) {
    CMatrix r;
    r.xx = a.xx * b.xx + a.xy * b.yx + a.xz * b.zx;
    r.yx = a.yx * b.xx + a.yy * b.yx + a.yz * b.zx;
    r.zx = a.zx * b.xx + a.zy * b.yx + a.zz * b.zx;
    r.xy = a.xx * b.xy + a.xy * b.yy + a.xz * b.zy;
    r.yy = a.yx * b.xy + a.yy * b.yy + a.yz * b.zy;
    r.zy = a.zx * b.xy + a.zy * b.yy + a.zz * b.zy;
    r.xz = a.xx * b.xz + a.xy * b.yz + a.xz * b.zz;
    r.yz = a.yx * b.xz + a.yy * b.yz + a.yz * b.zz;
    r.zz = a.zx * b.xz + a.zy * b.yz + a.zz * b.zz;
    r.tx = a.xx * b.tx + a.xy * b.ty + a.xz * b.tz + a.tx;
    r.ty = a.yx * b.tx + a.yy * b.ty + a.yz * b.tz + a.ty;
    r.tz = a.zx * b.tx + a.zy * b.ty + a.zz * b.tz + a.tz;
    *out = r;
}

static void resetRenderLog() {
    g_stateSetCount = 0;
    g_renderCBCalls = 0;
    g_disableAlphaCalls = 0;
    g_resetColoursCalls = 0;
    g_alphaModulate = -1.0f;
    g_bright = -1.0f;
    g_frameUpdated = nullptr;
}

int main() {
    stub_timeMs = 424242;
    // ---- AddMarker: type remap + field stamps ----
    for (int i = 0; i < 7; i++)
        C3dMarkers::m_pRpClumpArray[i] =
            reinterpret_cast<RpClump*>(intptr_t(0x1000 + i));
    {
        C3dMarker m{};
        m.m_bIsUsed = true;
        m.m_fBrightness = 0.5f;
        m.m_LastMapReadX = 77;
        g_geometry.flags = 0x1;
        const uint8 ok = m.AddMarker(0x1122334455667788ull, 3, 2.5f, 10,
                                     20, 30, 40, 1000, 0.25f, -3);
        CHECK(ok == 1);
        CHECK(g_forAllClump == C3dMarkers::m_pRpClumpArray[0]); // 3->0
        CHECK(g_cloneSrc == &g_srcAtomic);
        CHECK(g_setFrameAtomic == &g_cloneAtomic);
        CHECK(g_setFrameFrame == g_cloneFrame);
        CHECK(g_callbackAtomic == &g_cloneAtomic);
        CHECK(g_callbackFn == nullptr);
        CHECK(m.m_nIdentifier == 0x1122334455667788ull);
        CHECK(m.m_pRwObject == reinterpret_cast<RwObject*>(&g_cloneAtomic));
        CHECK(m.m_pMaterial == reinterpret_cast<RpMaterial*>(&g_material));
        CHECK((g_geometry.flags & 0x41) == 0x41);
        CHECK(m.m_mat.m_pRwMat ==
              reinterpret_cast<RwMatrixTag*>(g_cloneFrame + 0x20));
        CHECK(m.m_mat.m_owner == 0);
        CHECK(m.rwColour.r == 10 && m.rwColour.g == 20 &&
              m.rwColour.b == 30 && m.rwColour.a == 40);
        CHECK_F(m.m_fPulseFraction, 0.25f);
        CHECK_F(m.m_fStdSize, 2.5f);
        CHECK_F(m.m_fSize, 2.5f);
        CHECK(m.m_nPulsePeriod == 1000);
        CHECK(m.m_nRotateRate == -3);
        CHECK(m.m_nType == 3);
        CHECK_F(m.m_roofHeight, 65535.0f);
        CHECK_F(m.m_lastPosition.x, 0.0f);
        CHECK(m.m_nStartTime == 424242);
        CHECK(m.m_OnScreenTestTime == 424242);
        // Untouched by AddMarker (quirk).
        CHECK(m.m_bIsUsed);
        CHECK_F(m.m_fBrightness, 0.5f);
        CHECK(m.m_LastMapReadX == 77);
    }
    {
        C3dMarker m{};
        m.AddMarker(1, 2, 1.0f, 0, 0, 0, 0, 0, 0.0f, 0);
        CHECK(g_forAllClump == C3dMarkers::m_pRpClumpArray[1]); // 2->1
        m.AddMarker(1, 5, 1.0f, 0, 0, 0, 0, 0, 0.0f, 0);
        CHECK(g_forAllClump == C3dMarkers::m_pRpClumpArray[5]); // else [t]
    }

    // ---- DeleteMarkerObject ----
    {
        C3dMarker m{};
        m.m_pRwObject = reinterpret_cast<RwObject*>(&g_cloneAtomic);
        m.m_nIdentifier = 99;
        m.m_nStartTime = 5;
        m.m_nType = 3;
        m.m_bIsUsed = true;
        m.m_bIsActive = true;
        m.DeleteMarkerObject();
        CHECK(m.m_nIdentifier == 0);
        CHECK(m.m_nStartTime == 0);
        CHECK(m.m_nType == 0x101);
        CHECK(!m.m_bIsUsed && !m.m_bIsActive);
        CHECK(g_destroyedAtomic == &g_cloneAtomic);
        CHECK(g_destroyedFrame == g_cloneFrame);
        CHECK(m.m_pRwObject == nullptr);
    }

    // ---- Render: null object is a no-op ----
    {
        C3dMarker m{};
        resetRenderLog();
        m.Render();
        CHECK(g_stateSetCount == 0);
        CHECK(g_renderCBCalls == 0);
    }

    // ---- Render: type 1, alpha from colour, scaled basis ----
    {
        C3dMarker m{};
        m.m_pRwObject = reinterpret_cast<RwObject*>(&g_cloneAtomic);
        m.m_pMaterial = reinterpret_cast<RpMaterial*>(&g_material);
        m.m_nType = 1;
        m.m_fSize = 2.0f;
        m.m_fBrightness = 0.75f;
        m.rwColour = {1, 2, 3, 128};
        m.m_mat.SetUnity();
        m.m_mat.tx = 10.0f;
        float* rw = reinterpret_cast<float*>(g_cloneFrame + 0x20);
        std::memset(rw, 0, 16 * sizeof(float));
        rw[0] = rw[5] = rw[10] = rw[15] = 1.0f;
        m.m_mat.m_pRwMat = reinterpret_cast<RwMatrixTag*>(rw);
        resetRenderLog();
        m.Render();
        CHECK(g_stateSetCount == 3);
        CHECK(g_stateSets[0][0] == 20 && g_stateSets[0][1] == 1);
        CHECK(g_stateSets[1][0] == 8 && g_stateSets[1][1] == 0);
        CHECK(g_stateSets[2][0] == 8 && g_stateSets[2][1] == 1);
        CHECK_F(rw[0], 2.0f);  // xx scaled by size
        CHECK_F(rw[10], 2.0f); // zz scaled, no x20 for type 1
        CHECK_F(rw[12], 10.0f);
        CHECK(g_frameUpdated == g_cloneFrame);
        CHECK_F(g_alphaModulate, 128.0f / 255.0f);
        CHECK(m.rwColour.a == 128);
        CHECK(g_material.colour == 0x80030201u);
        CHECK_F(g_bright, 0.75f);
        CHECK(g_renderCBCalls == 1);
        CHECK(g_disableAlphaCalls == 1);
        CHECK(g_resetColoursCalls == 1);
    }

    // ---- Render: type 2 stretches at-column, type 5 forces alpha ----
    {
        C3dMarker m{};
        m.m_pRwObject = reinterpret_cast<RwObject*>(&g_cloneAtomic);
        m.m_pMaterial = reinterpret_cast<RpMaterial*>(&g_material);
        m.m_nType = 2;
        m.m_fSize = 1.0f;
        m.rwColour = {0, 0, 0, 7};
        m.m_mat.SetUnity();
        float* rw = reinterpret_cast<float*>(g_cloneFrame + 0x20);
        std::memset(rw, 0, 16 * sizeof(float));
        rw[0] = rw[5] = rw[10] = rw[15] = 1.0f;
        m.m_mat.m_pRwMat = reinterpret_cast<RwMatrixTag*>(rw);
        resetRenderLog();
        m.Render();
        CHECK(g_stateSets[0][0] == 20 && g_stateSets[0][1] == 2);
        CHECK_F(rw[10], 20.0f); // zz * size * 20
        CHECK_F(g_alphaModulate, 7.0f / 255.0f);

        m.m_nType = 5;
        resetRenderLog();
        m.Render();
        CHECK(m.rwColour.a == 0xFF);
        CHECK_F(g_alphaModulate, 1.0f);
    }

    // ---- Render: type 3 orient from normal (1,0,0) ----
    {
        C3dMarker m{};
        m.m_pRwObject = reinterpret_cast<RwObject*>(&g_cloneAtomic);
        m.m_pMaterial = reinterpret_cast<RpMaterial*>(&g_material);
        m.m_nType = 3;
        m.m_fSize = 1.0f;
        m.m_normal = CVector(1.0f, 0.0f, 0.0f);
        m.rwColour = {0, 0, 0, 255};
        m.m_mat.SetUnity();
        float* rw = reinterpret_cast<float*>(g_cloneFrame + 0x20);
        std::memset(rw, 0, 16 * sizeof(float));
        rw[0] = rw[5] = rw[10] = rw[15] = 1.0f;
        m.m_mat.m_pRwMat = reinterpret_cast<RwMatrixTag*>(rw);
        resetRenderLog();
        m.Render();
        // right = (0,0,1)x(1,0,0) = (0,1,0); up = n x right = (0,0,1)
        CHECK_F(rw[0], 0.0f);  // xx = right.x
        CHECK_F(rw[1], 1.0f);  // yx = right.y
        CHECK_F(rw[6], 1.0f);  // zy = up.z
        CHECK_F(rw[8], 1.0f);  // xz = normal.x
        // type 3 re-sets state 20 to 1 before the callback
        CHECK(g_stateSetCount == 4);
        CHECK(g_stateSets[2][0] == 20 && g_stateSets[2][1] == 1);
    }

    // ---- Z-coordinate trio ----
    {
        C3dMarker m{};
        m.m_mat.tx = 10.9f;
        m.m_mat.ty = -3.2f;
        m.m_mat.tz = 5.0f;
        m.m_LastMapReadX = 10;
        m.m_LastMapReadY = -3;
        CHECK(m.IsZCoordinateUpToDate());
        m.SetZCoordinateIfNotUpToDate(99.0f);
        CHECK_F(m.m_mat.tz, 5.0f); // up to date: unchanged

        m.m_LastMapReadX = 9;
        CHECK(!m.IsZCoordinateUpToDate());
        m.SetZCoordinateIfNotUpToDate(7.5f);
        CHECK_F(m.m_mat.tz, 7.5f);
    }
    {
        // UpdateZCoordinate: probes at matrix pos, stamps X/Y.
        C3dMarker m{};
        m.m_mat.tx = 100.0f;
        m.m_mat.ty = 200.0f;
        m.m_mat.tz = 50.0f;
        m.m_LastMapReadX = 0;
        m.m_LastMapReadY = 0;
        g_collisionLoaded = true;
        g_groundFound = true;
        g_groundZ = 40.0f;
        m.UpdateZCoordinate(CVector(110.0f, 200.0f, -999.0f), 2.0f);
        CHECK_F(g_collisionPos.x, 100.0f); // matrix pos, not pos arg
        CHECK_F(g_collisionPos.y, 200.0f);
        CHECK(g_collisionArea == 0);
        CHECK_F(g_groundArgs[0], 100.0f);
        CHECK_F(g_groundArgs[2], 51.0f); // tz + 1
        CHECK_F(m.m_mat.tz, 40.0f + 2.0f * -0.05f);
        CHECK(m.m_LastMapReadX == 100 && m.m_LastMapReadY == 200);
        CHECK(m.IsZCoordinateUpToDate());

        // Far away: no probe, no stamp.
        m.m_mat.tx = 500.0f;
        m.UpdateZCoordinate(CVector(0.0f, 200.0f, 0.0f), 2.0f);
        CHECK(m.m_LastMapReadX == 100);

        // No collision loaded: no stamp.
        g_collisionLoaded = false;
        m.UpdateZCoordinate(CVector(510.0f, 200.0f, 0.0f), 2.0f);
        CHECK(m.m_LastMapReadX == 100);

        // Ground not found: tz kept, X/Y still stamped (quirk).
        g_collisionLoaded = true;
        g_groundFound = false;
        const float tzBefore = m.m_mat.tz;
        m.UpdateZCoordinate(CVector(510.0f, 200.0f, 0.0f), 2.0f);
        CHECK_F(m.m_mat.tz, tzBefore);
        CHECK(m.m_LastMapReadX == 500);
    }

    if (failures == 0)
        std::printf("test_marker_3d: all checks passed\n");
    return failures ? 1 : 0;
}
