// Host tests for C3dMarkers (reversed, not device-verified).
// Weak stubs first for already-reversed symbols (CMatrix/CVector/
// CrossProduct/matrix operator*), strong stubs for the rest.

#include "../source/game/Renderer/3dMarkers.h"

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
WEAK_FN(void, stub_matCtor, "_ZN7CMatrixC1EP11RwMatrixTagb",
        (CMatrix* self, RwMatrixTag* rw, bool owner)) {
    self->m_pRwMat = rw;
    self->m_owner = owner ? 1u : 0u;
    copyFromRw(*self, rw);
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
    if (!self->m_pRwMat)
        return;
    float* f = reinterpret_cast<float*>(self->m_pRwMat);
    f[0] = self->xx; f[1] = self->yx; f[2] = self->zx;
    f[4] = self->xy; f[5] = self->yy; f[6] = self->zy;
    f[8] = self->xz; f[9] = self->yz; f[10] = self->zz;
    f[12] = self->tx; f[13] = self->ty; f[14] = self->tz;
}
WEAK_FN(CMatrix&, stub_matAssign, "_ZN7CMatrixaSERKS_",
        (CMatrix* self, const CMatrix& other)) {
    float* dst = reinterpret_cast<float*>(self);
    const float* src = reinterpret_cast<const float*>(&other);
    for (int i = 0; i < 16; i++)
        dst[i] = src[i];
    stub_matUpdateRW(self);
    return *self;
}
WEAK_FN(void, stub_matSetTranslate, "_ZN7CMatrix12SetTranslateEfff",
        (CMatrix* self, float x, float y, float z)) {
    stub_matUnity(self);
    self->tx = x; self->ty = y; self->tz = z;
}
WEAK_FN(void, stub_matRotateZ, "_ZN7CMatrix7RotateZEf",
        (CMatrix* self, float angle)) {
    const float c = std::cos(angle), s = std::sin(angle);
    float* cols[4] = {&self->xx, &self->xy, &self->xz, &self->tx};
    for (float* col : cols) {
        const float x = col[0], y = col[1];
        col[0] = s * y - c * x;
        col[1] = s * x + c * y;
    }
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
WEAK_FN(void, stub_matMul, "_ZmlRK7CMatrixS1_",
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
    r.m_pRwMat = out->m_pRwMat;
    r.m_owner = out->m_owner;
    *out = r;
}

// ---- strong stub state --------------------------------------------------
static int g_getRgbaCalls;
static int g_renderCalls;
static int g_clumpRenders;
static int g_stateGets, g_stateSets;
static int g_saveCalls, g_loadCalls;
static int g_addMarkerCalls;
static int16 g_addRotate;
static uint8 g_addAlpha;
static int g_updateZCalls;
static bool g_waterHit;
static float g_waterLevel;
static bool g_losHit;
static float g_losZ;
static CVector g_centre(0.0f, 0.0f, 0.0f);
static float g_timeStep = 1.0f;
static uint32 g_timeMs = 100000;

struct FakeMaterial { char pad[8]; uint32 colour; };
static FakeMaterial g_material;
static void* g_matList[1] = {&g_material};
struct FakeGeometry { char pad[0x28]; void** mats; };
static FakeGeometry g_geometry = {{}, g_matList};
struct FakeAtomic {
    char pad0[8];
    void* frame;       // +0x8
    char pad1[0x30 - 0x10];
    void* geometry;    // +0x30
    char pad2[0x44 - 0x38];
    float field44;     // +0x44
};
static char g_frameBuf[0x80];
static FakeAtomic g_atomic = {{}, g_frameBuf, {}, &g_geometry, {}, 2.0f};
struct FakeClump { void* pad; void* frame; };
static FakeClump g_clumps[8];
static int g_clumpIndex;

extern "C" {
char HudColour[0x100];
char TheCamera[0x1000];
}
char stub_ms_imf[0x200] asm("_ZN12CPostEffects6ms_imfE");
float stub_timeStepVar asm("_ZN6CTimer12ms_fTimeStepE");
uint32 stub_timeMsVar asm("_ZN6CTimer22m_snTimeInMillisecondsE");
float stub_nearClip asm("_ZN5CDraw13ms_fNearClipZE");
float stub_farClip asm("_ZN5CDraw12ms_fFarClipZE");

#define STUB_FN(ret, name, mangled, args)                                  \
    ret name args asm(mangled);                                            \
    ret name args
STUB_FN(void, stub_load, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
        (void*, int)) { g_loadCalls++; }
STUB_FN(void, stub_save, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
        (void*, int)) { g_saveCalls++; }
STUB_FN(void, stub_getRgba, "_ZN11CHudColours7GetRGBAEh",
        (void* out, void*, unsigned char)) {
    g_getRgbaCalls++;
    unsigned char* c = static_cast<unsigned char*>(out);
    c[0] = 10; c[1] = 20; c[2] = 30; c[3] = 40;
}
STUB_FN(void, stub_stateGet, "_Z16RwRenderStateGet13RwRenderStatePv",
        (int, void* out)) {
    g_stateGets++;
    *static_cast<int*>(out) = 7;
}
STUB_FN(void, stub_stateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
        (int, void*)) { g_stateSets++; }
STUB_FN(void, stub_frameIdentity, "_Z18RwFrameSetIdentityP7RwFrame",
        (void* frame)) {
    float* f = reinterpret_cast<float*>(static_cast<char*>(frame) + 0x20);
    for (int i = 0; i < 16; i++)
        f[i] = 0.0f;
    f[0] = f[5] = f[10] = f[15] = 1.0f;
}
STUB_FN(void, stub_frameTranslate,
        "_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
        (void* frame, const CVector* pos, int)) {
    float* f = reinterpret_cast<float*>(static_cast<char*>(frame) + 0x20);
    f[12] = pos->x; f[13] = pos->y; f[14] = pos->z;
}
STUB_FN(void, stub_frameUpdate, "_Z20RwFrameUpdateObjectsP7RwFrame",
        (void*)) {}
STUB_FN(void, stub_frameDestroy, "_Z14RwFrameDestroyP7RwFrame", (void*)) {}
STUB_FN(void, stub_forAll,
        "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
        (void*, void* cb, void* data)) {
    auto fn = reinterpret_cast<void* (*)(void*, void*)>(cb);
    fn(&g_atomic, data);
}
STUB_FN(void, stub_clumpRender, "_Z13RpClumpRenderP7RpClump", (void*)) {
    g_clumpRenders++;
}
STUB_FN(void*, stub_clumpCreate, "_Z13RpClumpCreatev", ()) {
    FakeClump* c = &g_clumps[g_clumpIndex++ % 8];
    c->frame = nullptr;
    return c;
}
STUB_FN(void, stub_clumpAdd, "_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
        (void*, void*)) {}
STUB_FN(void, stub_clumpDestroy, "_Z14RpClumpDestroyP7RpClump", (void*)) {}
STUB_FN(void, stub_atomicDestroy, "_Z15RpAtomicDestroyP8RpAtomic",
        (void*)) {}
STUB_FN(void*, stub_removeRefs, "_Z12RemoveRefsCBP8RpAtomicPv",
        (void* atomic, void*)) { return atomic; }
STUB_FN(void, stub_pushTxd, "_ZN9CTxdStore14PushCurrentTxdEv", ()) {}
STUB_FN(void, stub_popTxd, "_ZN9CTxdStore13PopCurrentTxdEv", ()) {}
STUB_FN(int, stub_findTxd, "_ZN9CTxdStore11FindTxdSlotEPKc",
        (const char*)) { return 3; }
STUB_FN(void, stub_setTxd, "_ZN9CTxdStore13SetCurrentTxdEiPKc",
        (int, const char*)) {}
STUB_FN(void, stub_changeDir, "_ZN8CFileMgr9ChangeDirEPKc",
        (const char*)) {}
static void* fakeCreate(void*) { return &g_atomic; }
static void* g_vtable[16];
static void* g_modelInfo = g_vtable;
STUB_FN(void*, stub_getModel, "_ZN10CModelInfo12GetModelInfoEPKcPi",
        (const char*, int* id)) {
    *id = 7;
    g_vtable[0x58 / 8] = reinterpret_cast<void*>(&fakeCreate);
    return &g_modelInfo;
}
STUB_FN(void, stub_request, "_ZN10CStreaming12RequestModelEii",
        (int, int)) {}
STUB_FN(void, stub_loadAll, "_ZN10CStreaming22LoadAllRequestedModelsEb",
        (bool)) {}
STUB_FN(void, stub_addRef, "_ZN14CBaseModelInfo6AddRefEv", (void*)) {}
STUB_FN(void, stub_activateDir, "_Z19ActivateDirectionalv", ()) {}
STUB_FN(void, stub_ambient, "_Z17SetAmbientColoursP10RwRGBAReal",
        (void*)) {}
STUB_FN(void, stub_directional, "_Z21SetDirectionalColoursP10RwRGBAReal",
        (void*)) {}
STUB_FN(void, stub_transform,
        "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
        (CVector*, const CVector*, int, const void*)) {}
STUB_FN(const CVector&, stub_centre, "_Z23FindPlayerCentreOfWorldi",
        (int)) { return g_centre; }
STUB_FN(bool, stub_los,
        "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntity"
        "bbbbbbbb",
        (const CVector&, const CVector&, void* colPoint, void**,
         bool, bool, bool, bool, bool, bool, bool, bool)) {
    *reinterpret_cast<float*>(static_cast<char*>(colPoint) + 8) = g_losZ;
    return g_losHit;
}
STUB_FN(bool, stub_water, "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
        (float, float, float, float* level, float*, float*)) {
    *level = g_waterLevel;
    return g_waterHit;
}
STUB_FN(unsigned char, stub_addMarker,
        "_ZN9C3dMarker9AddMarkerEytfhhhhtfs",
        (C3dMarker* self, unsigned long long id, unsigned short type,
         float size, unsigned char r, unsigned char g, unsigned char b,
         unsigned char a, unsigned short pulse, float fraction,
         short rotate)) {
    g_addMarkerCalls++;
    g_addRotate = rotate;
    g_addAlpha = a;
    self->m_nIdentifier = id;
    self->m_nType = type;
    self->m_fStdSize = size;
    self->rwColour = RwRGBA{r, g, b, a};
    self->m_nPulsePeriod = pulse;
    self->m_fPulseFraction = fraction;
    self->m_nRotateRate = rotate;
    self->m_pRwObject = reinterpret_cast<RwObject*>(&g_atomic);
    return 1;
}
STUB_FN(void, stub_markerRender, "_ZN9C3dMarker6RenderEv", (C3dMarker*)) {
    g_renderCalls++;
}
STUB_FN(void, stub_updateZ, "_ZN9C3dMarker17UpdateZCoordinateE7CVectorf",
        (C3dMarker*, CVector, float)) { g_updateZCalls++; }

int main() {
    stub_timeStepVar = g_timeStep;
    stub_timeMsVar = g_timeMs;
    stub_nearClip = 0.1f;
    stub_farClip = 1000.0f;
    std::memset(TheCamera, 0, sizeof(TheCamera));

    // Init: sentinel defaults + clump slots (diamond shared 0/5/6).
    C3dMarkers::Init();
    CHECK(C3dMarkers::m_aMarkerArray[0].m_nType == 0x101);
    CHECK(!C3dMarkers::m_aMarkerArray[0].m_bIsUsed);
    CHECK(C3dMarkers::m_aMarkerArray[0].m_nPulsePeriod == 1024);
    CHECK(C3dMarkers::m_aMarkerArray[0].m_nRotateRate == 5);
    CHECK_F(C3dMarkers::m_aMarkerArray[0].m_roofHeight, 65535.0f);
    CHECK(C3dMarkers::m_pRpClumpArray[2] == nullptr);
    CHECK(C3dMarkers::m_pRpClumpArray[0] ==
          C3dMarkers::m_pRpClumpArray[5]);
    CHECK(C3dMarkers::m_pRpClumpArray[5] ==
          C3dMarkers::m_pRpClumpArray[6]);
    CHECK(C3dMarkers::NumActiveMarkers == 0);

    // User markers.
    CHECK(C3dMarkers::User3dMarkerFindFirstFreeSlot() == 0);
    CHECK(C3dMarkers::User3dMarkerSet(1, 2, 3, 5) == 0);
    CHECK(g_getRgbaCalls == 3); // quirk
    CHECK(C3dMarkers::ms_user3dMarkers[0].r == 10);
    CHECK(C3dMarkers::ms_user3dMarkers[0].g == 20);
    CHECK(C3dMarkers::ms_user3dMarkers[0].b == 30);
    CHECK(C3dMarkers::SaveUser3dMarkers());
    CHECK(g_saveCalls == 5);
    CHECK(C3dMarkers::LoadUser3dMarkers());
    CHECK(g_loadCalls == 5);
    C3dMarkers::User3dMarkersDraw();
    CHECK(g_clumpRenders == 1);
    CHECK(g_material.colour == 0xFF1E140Au);
    C3dMarkers::User3dMarkerDelete(0);
    CHECK(!C3dMarkers::ms_user3dMarkers[0].bActive);
    C3dMarkers::User3dMarkerDelete(9); // out of range: no-op
    C3dMarkers::User3dMarkerDeleteAll();

    // Direction arrows: one-shot draw, black then coloured pass.
    C3dMarkers::DirectionArrowsInit();
    C3dMarkers::DirectionArrowSet(CVector(0, 0, 0), 2.0f, 1, 2, 3, 4,
                                  0.0f, 0.0f, 1.0f);
    CHECK(C3dMarkers::ms_directionArrows[0].bActive);
    CHECK_F(C3dMarkers::ms_directionArrows[0].pos.z, 3.0f);
    const int rendersBefore = g_clumpRenders;
    C3dMarkers::DirectionArrowsDraw();
    CHECK(g_clumpRenders == rendersBefore + 2);
    CHECK(!C3dMarkers::ms_directionArrows[0].bActive);
    CHECK(g_material.colour == 0x04030201u);

    // PlaceMarker new (type 3, far): stdSize scaled, alpha kept.
    CVector pos(100.0f, 0.0f, 10.0f);
    C3dMarker* m = C3dMarkers::PlaceMarker(42, 3, pos, 2.0f, 1, 2, 3,
                                           200, 100, 0.25f, 5, 0, 0, 1,
                                           false);
    CHECK(m != nullptr);
    CHECK(m->m_nIdentifier == 42 && m->m_bIsUsed);
    CHECK_F(m->m_fCameraRange, 100.0f);
    CHECK_F(m->m_fStdSize, 2.0f);
    CHECK(m->rwColour.a == 200);
    CHECK(g_addRotate == 5);

    // Existing marker update: type 3, near: stdSize shrinks, no Add.
    const int addsBefore = g_addMarkerCalls;
    m->m_bIsUsed = false; // Render clears this each frame
    CVector pos2(3.0f, 0.0f, 10.0f);
    C3dMarker* m2 = C3dMarkers::PlaceMarker(42, 3, pos2, 2.0f, 1, 2, 3,
                                            200, 100, 0.25f, 5, 0, 0, 1,
                                            false);
    CHECK(m2 == m);
    CHECK(g_addMarkerCalls == addsBefore);
    CHECK_F(m->m_fStdSize, 1.4f); // 2 + 2*-0.3
    CHECK_F(m->m_fSize, 1.4f);    // pulse term is -0.0f in original

    // PlaceMarkerSet quirks: alpha/3, rotate forced 1.
    CVector pos3(50.0f, 0.0f, 0.0f);
    C3dMarker* m3 = C3dMarkers::PlaceMarkerSet(43, 3, pos3, 1.0f, 0, 0,
                                               0, 90, 0, 0.0f, 9);
    CHECK(m3 != nullptr);
    CHECK(g_addAlpha == 30);
    CHECK(g_addRotate == 1);

    // PlaceMarkerCone: too close -> nothing; far -> type 6, alpha
    // from m_colDiamond.a.
    C3dMarkers::m_colDiamond.a = 77;
    CVector nearPos(1.0f, 0.0f, 0.0f);
    const int adds2 = g_addMarkerCalls;
    C3dMarkers::PlaceMarkerCone(44, nearPos, 1.0f, 0, 0, 0, 255, 0,
                                0.0f, 0, 0);
    CHECK(g_addMarkerCalls == adds2);
    CVector farPos(50.0f, 0.0f, 0.0f);
    C3dMarkers::PlaceMarkerCone(44, farPos, 1.0f, 0, 0, 0, 255, 0, 0.0f,
                                0, 0);
    CHECK(g_addMarkerCalls == adds2 + 1);
    CHECK(g_addAlpha == 77);
    CHECK(g_addRotate == 0);

    // Type > 6 rejected.
    CVector pos4(0, 0, 0);
    CHECK(C3dMarkers::PlaceMarker(45, 7, pos4, 1.0f, 0, 0, 0, 0, 0,
                                  0.0f, 0, 0, 0, 1, false) == nullptr);

    // Update + Render gate.
    C3dMarkers::m_angleDiamond = 0.0f;
    C3dMarkers::Update();
    CHECK_F(C3dMarkers::m_angleDiamond, 5.0f);
    CHECK(m->m_bIsActive);
    m->m_fCameraRange = 200.0f; // far, type 3: gated out
    for (auto& other : C3dMarkers::m_aMarkerArray)
        if (&other != m)
            other.m_bIsActive = false;
    const int renders2 = g_renderCalls;
    C3dMarkers::Render();
    CHECK(g_renderCalls == renders2);
    CHECK(C3dMarkers::NumActiveMarkers >= 1);
    CHECK(!m->m_bIsUsed && !m->m_bIsActive);
    C3dMarkers::ForceRender(1);
    CHECK(C3dMarkers::IgnoreRenderLimit == 1);
    C3dMarkers::ForceRender(0);

    // Shutdown clears clumps (shared diamond destroyed once).
    C3dMarkers::Shutdown();
    for (auto* clump : C3dMarkers::m_pRpClumpArray)
        CHECK(clump == nullptr);

    if (failures == 0)
        std::printf("test_3d_markers: all checks passed\n");
    return failures ? 1 : 0;
}
