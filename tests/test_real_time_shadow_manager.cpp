// Host tests for CRealTimeShadowManager (reversed, not
// device-verified). Symbols already reversed elsewhere
// (CRealTimeShadow, CShadowCamera, CShadows::StoreRealTimeShadow,
// CTimeCycle statics, TheCamera) are weak so a strong definition
// wins when linked together; MobileSettings::settings (not yet
// reversed) is strong. libc/libstdc++ (qsort, new/delete) real.

#include "../source/game/Renderer/RealTimeShadowManager.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- fake objects ---------------------------------------------------
struct Fake {
    char bytes[0x800];
    Fake() { std::memset(bytes, 0, sizeof(bytes)); }
    template <typename T>
    T& at(std::size_t off) {
        return *reinterpret_cast<T*>(bytes + off);
    }
    void setPos(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(bytes + 0x8);
        p[0] = x; p[1] = y; p[2] = z;
    }
    CPhysical* phys() { return reinterpret_cast<CPhysical*>(this); }
};

static int g_calls[32];
enum Call {
    kShadowCtor, kShadowDtor, kShadowCreate, kSetShadowed, kShadowUpdate,
    kCamCtor, kCamDtor, kCamCreate, kCamDestroy, kGradient, kReInit,
    kStore,
};
static int g_createType[64];
static bool g_createAa[64];
static int g_createBlur[64];
static bool g_createGrad[64];
static bool g_shadowCreateFails;
static int g_camCreateSize[8];
static void* g_camCreateThis[8];
static void* g_gradientThis;
static void* g_reinitThis[64];
static void* g_destroyThis[8];
static void* g_camDtorThis[8];
static void* g_setShadowedThis;
static void* g_setShadowedPhys;
static void* g_shadowUpdateThis;
static void* g_storePhys;
static float g_storeFloats[6];
static bool g_storeResult = true;
static Fake g_fakeRwCamera, g_fakeRaster;

// Globals reached through asm labels in RealTimeShadowManager.cpp.
alignas(16) char stub_settings[0x1000]
    asm("_ZN14MobileSettings8settingsE"); // strong: not reversed yet
__attribute__((weak)) alignas(16) char stub_theCamera[0x100]
    asm("TheCamera");
__attribute__((weak)) uint32 stub_currentStoredValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
__attribute__((weak)) float stub_dispX[16]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementXE");
__attribute__((weak)) float stub_dispY[16]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementYE");
__attribute__((weak)) float stub_frontX[16]
    asm("_ZN10CTimeCycle15m_fShadowFrontXE");
__attribute__((weak)) float stub_frontY[16]
    asm("_ZN10CTimeCycle15m_fShadowFrontYE");
__attribute__((weak)) float stub_sideX[16]
    asm("_ZN10CTimeCycle14m_fShadowSideXE");
__attribute__((weak)) float stub_sideY[16]
    asm("_ZN10CTimeCycle14m_fShadowSideYE");
static int32& settingsQuality() {
    return *reinterpret_cast<int32*>(stub_settings + 0xD8);
}

// ---- weak stubs (already reversed elsewhere) --------------------------
__attribute__((weak)) CRealTimeShadow::CRealTimeShadow()
    : m_pPhysical(nullptr), m_usedThisFrame(0), m_fadeVal(0),
      m_ShadowCamera(nullptr), m_bAAResample(false), m_nNumBlurPass(0),
      m_bGradientDistDisappear(false), m_rpObjectType(0xFFFFFFFFu),
      m_pDirectionalLight(nullptr) {
    g_calls[kShadowCtor]++;
}
__attribute__((weak)) CRealTimeShadow::~CRealTimeShadow() {
    g_calls[kShadowDtor]++;
    delete m_ShadowCamera;
    m_ShadowCamera = nullptr;
    m_pPhysical = nullptr;
}
__attribute__((weak)) bool CRealTimeShadow::Create(int32 type, bool aa,
                                                   int32 blur, bool grad) {
    const int n = g_calls[kShadowCreate]++;
    if (n < 64) {
        g_createType[n] = type;
        g_createAa[n] = aa;
        g_createBlur[n] = blur;
        g_createGrad[n] = grad;
    }
    m_ShadowCamera = new CShadowCamera();
    return !g_shadowCreateFails;
}
__attribute__((weak)) bool CRealTimeShadow::SetShadowedObject(
    CPhysical* physical) {
    g_calls[kSetShadowed]++;
    g_setShadowedThis = this;
    g_setShadowedPhys = physical;
    m_pPhysical = physical;
    return true;
}
__attribute__((weak)) RwTexture* CRealTimeShadow::Update() {
    g_calls[kShadowUpdate]++;
    g_shadowUpdateThis = this;
    return nullptr;
}
__attribute__((weak)) CShadowCamera::CShadowCamera()
    : m_pShadowCamera(nullptr), m_pShadowTexture(nullptr) {
    g_calls[kCamCtor]++;
}
__attribute__((weak)) CShadowCamera::~CShadowCamera() {
    const int n = g_calls[kCamDtor]++;
    if (n < 8)
        g_camDtorThis[n] = this;
}
__attribute__((weak)) RwCamera* CShadowCamera::Create(int32 sizePow2) {
    const int n = g_calls[kCamCreate]++;
    if (n < 8) {
        g_camCreateSize[n] = sizePow2;
        g_camCreateThis[n] = this;
    }
    m_pShadowCamera = reinterpret_cast<RwCamera*>(&g_fakeRwCamera);
    return m_pShadowCamera;
}
__attribute__((weak)) void CShadowCamera::Destroy() {
    const int n = g_calls[kCamDestroy]++;
    if (n < 8)
        g_destroyThis[n] = this;
}
__attribute__((weak)) RwRaster* CShadowCamera::MakeGradientRaster() {
    g_calls[kGradient]++;
    g_gradientThis = this;
    return nullptr;
}
__attribute__((weak)) void CShadowCamera::ReInitRasters() {
    const int n = g_calls[kReInit]++;
    if (n < 64)
        g_reinitThis[n] = this;
}
__attribute__((weak)) bool stub_store(void* physical, float a, float b,
                                      float c, float d, float e, float f)
    asm("_ZN8CShadows19StoreRealTimeShadowEP9CPhysicalffffff");
__attribute__((weak)) bool stub_store(void* physical, float a, float b,
                                      float c, float d, float e, float f) {
    g_calls[kStore]++;
    g_storePhys = physical;
    g_storeFloats[0] = a; g_storeFloats[1] = b; g_storeFloats[2] = c;
    g_storeFloats[3] = d; g_storeFloats[4] = e; g_storeFloats[5] = f;
    return g_storeResult;
}

static void reset() {
    std::memset(g_calls, 0, sizeof(g_calls));
    std::memset(stub_settings, 0, sizeof(stub_settings));
    std::memset(stub_theCamera, 0, sizeof(stub_theCamera));
    stub_currentStoredValue = 0;
    g_shadowCreateFails = false;
    g_storeResult = true;
    g_gradientThis = nullptr;
    g_setShadowedThis = g_setShadowedPhys = nullptr;
    g_shadowUpdateThis = g_storePhys = nullptr;
}

// Manager with 40 manual shadows; camera widths follow the Init
// pattern (512 x4, 256 x8, 16 x28). Caller owns cleanup via Exit
// after setting m_initialised, or manual delete.
struct Rig {
    CRealTimeShadowManager mgr;
    Fake rwCameras[40];
    Fake rasters[40];
    Rig() {
        for (int i = 0; i < 40; i++) {
            CRealTimeShadow* s = new CRealTimeShadow();
            CShadowCamera* cam = new CShadowCamera();
            const int width = i < 4 ? 512 : i < 12 ? 256 : 16;
            rasters[i].at<int32>(0x18) = width;
            rwCameras[i].at<void*>(0x80) = &rasters[i];
            cam->m_pShadowCamera =
                reinterpret_cast<RwCamera*>(&rwCameras[i]);
            s->m_ShadowCamera = cam;
            mgr.m_pRealTimeShadows[i] = s;
        }
        mgr.m_initialised = 1;
    }
    std::set<CShadowCamera*> cameraSet() {
        std::set<CShadowCamera*> out;
        for (int i = 0; i < 40; i++)
            out.insert(mgr.m_pRealTimeShadows[i]->m_ShadowCamera);
        return out;
    }
    int widthOf(CRealTimeShadow* s) {
        void* raster = *reinterpret_cast<void**>(
            reinterpret_cast<char*>(s->m_ShadowCamera->m_pShadowCamera) +
            0x80);
        return *reinterpret_cast<int32*>(static_cast<char*>(raster) +
                                         0x18);
    }
};

int main() {
    // Ctor defaults + dtor destroys gradient before MB.
    reset();
    {
        CRealTimeShadowManager mgr;
        CHECK(mgr.m_initialised == 0);
        CHECK(!mgr.m_updatingShadows);
        for (int i = 0; i < 40; i++)
            CHECK(mgr.m_pRealTimeShadows[i] == nullptr);
        CHECK(mgr.m_IPCameraMB.m_pShadowCamera == nullptr);
        CHECK(mgr.m_IPCameraGradient.m_pShadowCamera == nullptr);
        g_calls[kCamDtor] = 0;
        // dtor runs at scope exit; checked via a nested manager:
        {
            CRealTimeShadowManager inner;
            g_calls[kCamDtor] = 0;
            (void)inner;
        }
        CHECK(g_calls[kCamDtor] == 2);
    }

    // Init: type pattern, args, cameras, idempotent; failure ignored.
    reset();
    {
        CRealTimeShadowManager mgr;
        mgr.Init();
        CHECK(mgr.m_initialised == 1);
        CHECK(g_calls[kShadowCreate] == 40);
        for (int i = 0; i < 40; i++) {
            CHECK(g_createType[i] == (i < 4 ? 0 : i < 12 ? 1 : 2));
            CHECK(!g_createAa[i] && g_createBlur[i] == 4 &&
                  g_createGrad[i]);
            CHECK(mgr.m_pRealTimeShadows[i] != nullptr);
        }
        CHECK(g_calls[kCamCreate] == 2);
        CHECK(g_camCreateSize[0] == 7 && g_camCreateSize[1] == 7);
        CHECK(g_camCreateThis[0] == &mgr.m_IPCameraMB);
        CHECK(g_camCreateThis[1] == &mgr.m_IPCameraGradient);
        CHECK(g_calls[kGradient] == 1);
        CHECK(g_gradientThis == &mgr.m_IPCameraGradient);
        mgr.Init(); // no-op
        CHECK(g_calls[kShadowCreate] == 40);
        // Exit: deletes shadows, MB destroyed before gradient.
        mgr.Exit();
        CHECK(mgr.m_initialised == 0);
        CHECK(g_calls[kShadowDtor] == 40);
        for (int i = 0; i < 40; i++)
            CHECK(mgr.m_pRealTimeShadows[i] == nullptr);
        CHECK(g_calls[kCamDestroy] == 2);
        CHECK(g_destroyThis[0] == &mgr.m_IPCameraMB);
        CHECK(g_destroyThis[1] == &mgr.m_IPCameraGradient);
        mgr.Exit(); // no-op
        CHECK(g_calls[kShadowDtor] == 40);
    }
    reset();
    g_shadowCreateFails = true;
    {
        CRealTimeShadowManager mgr;
        mgr.Init();
        CHECK(mgr.m_initialised == 1); // failure ignored (quirk)
        mgr.Exit();
    }

    // CamDistComp: nulls, closer=0, farther/equal=1 (quirk),
    // matrix and simple-transform positions.
    reset();
    {
        Fake camPos;
        camPos.setPos(0, 0, 0);
        std::memcpy(stub_theCamera, camPos.bytes, 0x20);
        Fake physA, physB;
        physA.setPos(3, 4, 0);  // distSq 25
        physB.setPos(0, 0, 10); // distSq 100
        CRealTimeShadow a, b;
        a.m_pPhysical = physA.phys();
        b.m_pPhysical = physB.phys();
        CRealTimeShadow* pa = &a;
        CRealTimeShadow* pb = &b;
        CHECK(CRealTimeShadowManager::CamDistComp(&pa, &pb) == 0);
        CHECK(CRealTimeShadowManager::CamDistComp(&pb, &pa) == 1);
        CHECK(CRealTimeShadowManager::CamDistComp(&pa, &pa) == 1);
        CRealTimeShadow empty;
        CRealTimeShadow* pe = &empty;
        CHECK(CRealTimeShadowManager::CamDistComp(&pe, &pb) == 1);
        CHECK(CRealTimeShadowManager::CamDistComp(&pa, &pe) == -1);
        CHECK(CRealTimeShadowManager::CamDistComp(&pe, &pe) == 0);
        // Matrix position wins over simple transform.
        Fake matrix;
        float* mp = reinterpret_cast<float*>(matrix.bytes + 0x30);
        mp[0] = 100; mp[1] = 0; mp[2] = 0;
        physA.at<void*>(0x18) = &matrix;
        CHECK(CRealTimeShadowManager::CamDistComp(&pa, &pb) == 1);
    }

    // ReturnRealTimeShadow: gated on m_initialised.
    reset();
    {
        CRealTimeShadowManager mgr;
        Fake phys;
        CRealTimeShadow s;
        s.m_pPhysical = phys.phys();
        phys.at<void*>(0x190) = &s;
        mgr.ReturnRealTimeShadow(&s); // not initialised: no-op
        CHECK(s.m_pPhysical == phys.phys());
        mgr.m_initialised = 1;
        mgr.ReturnRealTimeShadow(&s);
        CHECK(s.m_pPhysical == nullptr);
        CHECK(phys.at<void*>(0x190) == nullptr);
    }

    // DoShadowThisFrame / GetRealTimeShadow allocation.
    reset();
    {
        Rig rig;
        Fake player, npc, vehicle;
        player.at<uint8>(0x5A) = 3;
        player.at<int32>(0x720) = 0; // player ped
        npc.at<uint8>(0x5A) = 3;
        npc.at<int32>(0x720) = 7;
        vehicle.at<uint8>(0x5A) = 2;

        // Quality 0: non-player ignored, player allocates slot 0.
        settingsQuality() = 0;
        rig.mgr.DoShadowThisFrame(npc.phys());
        CHECK(g_calls[kSetShadowed] == 0);
        rig.mgr.m_pRealTimeShadows[0]->m_fadeVal = 77;
        rig.mgr.DoShadowThisFrame(player.phys());
        CHECK(g_calls[kSetShadowed] == 1);
        CHECK(g_setShadowedThis == rig.mgr.m_pRealTimeShadows[0]);
        CHECK(player.at<void*>(0x190) ==
              rig.mgr.m_pRealTimeShadows[0]);
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_usedThisFrame == 1);
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_fadeVal == 0); // strh
        // Existing shadow: only used flag set, fade untouched.
        rig.mgr.m_pRealTimeShadows[0]->m_usedThisFrame = 0;
        rig.mgr.m_pRealTimeShadows[0]->m_fadeVal = 55;
        rig.mgr.DoShadowThisFrame(player.phys());
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_usedThisFrame == 1);
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_fadeVal == 55);
        CHECK(g_calls[kSetShadowed] == 1);

        // Quality 2: non-player allocates LAST free slot (39
        // occupied -> 38), Get ignores existing link.
        settingsQuality() = 2;
        Fake occupant;
        rig.mgr.m_pRealTimeShadows[39]->m_pPhysical = occupant.phys();
        rig.mgr.DoShadowThisFrame(vehicle.phys());
        CHECK(g_setShadowedThis == rig.mgr.m_pRealTimeShadows[38]);
        CHECK(vehicle.at<void*>(0x190) ==
              rig.mgr.m_pRealTimeShadows[38]);
        CRealTimeShadow* got = rig.mgr.GetRealTimeShadow(vehicle.phys());
        CHECK(got == rig.mgr.m_pRealTimeShadows[37]); // new alloc
        CHECK(vehicle.at<void*>(0x190) == got);
        // Player via Get picks slot 0 even though occupied.
        CHECK(rig.mgr.GetRealTimeShadow(player.phys()) ==
              rig.mgr.m_pRealTimeShadows[0]);
        // Uninitialised: Get returns null, Do does nothing.
        rig.mgr.m_initialised = 0;
        CHECK(rig.mgr.GetRealTimeShadow(npc.phys()) == nullptr);
        const int before = g_calls[kSetShadowed];
        Fake fresh;
        fresh.at<uint8>(0x5A) = 3; // player, but not initialised
        rig.mgr.DoShadowThisFrame(fresh.phys());
        CHECK(g_calls[kSetShadowed] == before);
        rig.mgr.m_initialised = 1;
        rig.mgr.Exit();
    }

    // ReInit: non-null shadow cameras + both embedded, gradient last.
    reset();
    {
        Rig rig;
        delete rig.mgr.m_pRealTimeShadows[5]->m_ShadowCamera;
        rig.mgr.m_pRealTimeShadows[5]->m_ShadowCamera = nullptr;
        rig.mgr.ReInit();
        CHECK(g_calls[kReInit] == 39 + 2);
        CHECK(g_reinitThis[39] == &rig.mgr.m_IPCameraMB);
        CHECK(g_reinitThis[40] == &rig.mgr.m_IPCameraGradient);
        CHECK(g_calls[kGradient] == 1);
        CHECK(g_gradientThis == &rig.mgr.m_IPCameraGradient);
        rig.mgr.Exit();
    }

    // Update: quality 0 early-out keeps used flags.
    reset();
    {
        Rig rig;
        settingsQuality() = 0;
        rig.mgr.m_pRealTimeShadows[0]->m_usedThisFrame = 1;
        rig.mgr.m_pRealTimeShadows[0]->m_fadeVal = 50;
        rig.mgr.Update();
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_usedThisFrame == 1);
        CHECK(rig.mgr.m_pRealTimeShadows[0]->m_fadeVal == 50);
        rig.mgr.Exit();
    }

    // Update: slot-0 fade rise, Store floats, shadow Update,
    // camera set preserved, used cleared; then fade-to-zero return.
    reset();
    {
        Rig rig;
        settingsQuality() = 1;
        stub_currentStoredValue = 3;
        stub_dispX[3] = 1; stub_dispY[3] = 2; stub_frontX[3] = 3;
        stub_frontY[3] = 4; stub_sideX[3] = 5; stub_sideY[3] = 6;
        Fake phys;
        phys.at<uint8>(0x5A) = 3;
        CRealTimeShadow* s0 = rig.mgr.m_pRealTimeShadows[0];
        s0->m_pPhysical = phys.phys();
        phys.at<void*>(0x190) = s0;
        s0->m_usedThisFrame = 1;
        s0->m_fadeVal = 85;
        const std::set<CShadowCamera*> before = rig.cameraSet();
        rig.mgr.Update();
        CHECK(s0->m_fadeVal == 95); // slot 0 <= 11 and used
        CHECK(g_calls[kStore] == 1 && g_storePhys == &phys);
        for (int i = 0; i < 6; i++)
            CHECK(g_storeFloats[i] == static_cast<float>(i + 1));
        CHECK(g_calls[kShadowUpdate] == 1);
        CHECK(g_shadowUpdateThis == s0);
        CHECK(!rig.mgr.m_updatingShadows);
        for (int i = 0; i < 40; i++)
            CHECK(rig.mgr.m_pRealTimeShadows[i]->m_usedThisFrame == 0);
        CHECK(rig.cameraSet() == before); // permutation only
        // Fade falls to zero -> shadow returned, no Store.
        s0->m_fadeVal = 5;
        rig.mgr.Update();
        CHECK(s0->m_fadeVal == 0);
        CHECK(s0->m_pPhysical == nullptr);
        CHECK(phys.at<void*>(0x190) == nullptr);
        CHECK(g_calls[kStore] == 1);
        rig.mgr.Exit();
    }

    // Update: first 4 vehicles get 512-class cameras.
    reset();
    {
        Rig rig;
        settingsQuality() = 2;
        Fake vehicles[6];
        for (int i = 0; i < 6; i++) {
            vehicles[i].at<uint8>(0x5A) = 2;
            vehicles[i].setPos(static_cast<float>(i + 1), 0, 0);
            CRealTimeShadow* s = rig.mgr.m_pRealTimeShadows[i + 1];
            s->m_pPhysical = vehicles[i].phys();
            s->m_usedThisFrame = 1;
            s->m_fadeVal = 100;
        }
        const std::set<CShadowCamera*> before = rig.cameraSet();
        rig.mgr.Update();
        int vehicle512 = 0, total512 = 0;
        for (int i = 0; i < 40; i++) {
            CRealTimeShadow* s = rig.mgr.m_pRealTimeShadows[i];
            if (rig.widthOf(s) == 512) {
                total512++;
                if (s->m_pPhysical)
                    vehicle512++;
            }
        }
        CHECK(total512 == 4);
        CHECK(vehicle512 == 4); // all 512s on vehicle shadows
        CHECK(rig.cameraSet() == before);
        rig.mgr.Exit();
    }

    if (failures == 0)
        std::printf("test_real_time_shadow_manager: all checks passed\n");
    return failures ? 1 : 0;
}
