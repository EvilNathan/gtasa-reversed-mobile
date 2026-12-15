// CRealTimeShadowManager — reimplemented from the arm64
// disassembly of the locked target (0x6DC990..0x6DD16C).
// Reversed, NOT verified. All offsets/constants TERAMATI
// unless marked otherwise.
//
// Raw layouts used (TERAMATI):
// - CPhysical/CEntity: position via matrix ptr +0x18 (translate
//   at matrix+0x30) else translate at +0x08 (CPlaceable::
//   GetPosition inlined, DWARF); type/status byte +0x5A (low
//   3 bits: 2 = vehicle, 3 = ped); m_pRealTimeShadow +0x190;
//   ped field +0x720 == 0 marks the player ped (INFERENSI:
//   name/meaning; the test itself is TERAMATI).
// - RwCamera: raster +0x80; RwRaster: width int32 +0x18.
// - MobileSettings::settings int32 +0xD8 (quality).
// - TheCamera is a CPlaceable for position purposes here.
//
// CRealTimeShadow/CShadowCamera methods already reversed in
// RealTimeShadow.cpp/ShadowCamera.cpp are called, not
// duplicated (the original inlines several of them).

#include "RealTimeShadowManager.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// ---- externals (asm-label = original mangled name) -----------------
bool ext_storeRealTimeShadow(void*, float, float, float, float,
                             float, float)
    asm("_ZN8CShadows19StoreRealTimeShadowEP9CPhysicalffffff");

extern char ext_settings[] asm("_ZN14MobileSettings8settingsE");
extern char ext_theCamera[] asm("TheCamera");
extern uint32 ext_currentStoredValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
extern float ext_shadowDisplacementX[]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementXE");
extern float ext_shadowDisplacementY[]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementYE");
extern float ext_shadowFrontX[] asm("_ZN10CTimeCycle15m_fShadowFrontXE");
extern float ext_shadowFrontY[] asm("_ZN10CTimeCycle15m_fShadowFrontYE");
extern float ext_shadowSideX[] asm("_ZN10CTimeCycle14m_fShadowSideXE");
extern float ext_shadowSideY[] asm("_ZN10CTimeCycle14m_fShadowSideYE");

// ---- raw access helpers --------------------------------------------
static char* raw(void* p) { return static_cast<char*>(p); }
template <typename T>
static T& at(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(raw(p) + off);
}
template <typename T>
static T at(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(raw(const_cast<void*>(p)) + off);
}

static int32 settingsQuality() { return at<int32>(ext_settings, 0xD8); }

// CPlaceable::GetPosition, inlined in the original (DWARF).
static const float* positionOf(const void* placeable) {
    const void* matrix = at<void*>(placeable, 0x18);
    if (matrix)
        return reinterpret_cast<const float*>(raw(const_cast<void*>(matrix)) + 0x30);
    return reinterpret_cast<const float*>(raw(const_cast<void*>(placeable)) + 0x8);
}

// Player-ped test shared by DoShadowThisFrame/GetRealTimeShadow;
// the +0x720 load only happens for peds (TERAMATI).
static __attribute__((always_inline)) inline bool
isPlayerPed(const CPhysical* physical) {
    return (at<uint8>(physical, 0x5A) & 7) == 3 &&
           at<int32>(physical, 0x720) == 0;
}

// Allocation tail shared by DoShadowThisFrame/GetRealTimeShadow.
static __attribute__((always_inline)) inline CRealTimeShadow*
allocShadow(CRealTimeShadowManager* manager, CPhysical* physical,
            bool playerPed) {
    if (!manager->m_initialised)
        return nullptr;
    CRealTimeShadow* shadow = nullptr;
    if (playerPed) {
        shadow = manager->m_pRealTimeShadows[0];
    } else {
        // Last free slot in 1..39 wins (quirk).
        for (int32 i = 1; i < 40; i++) {
            if (!manager->m_pRealTimeShadows[i]->m_pPhysical)
                shadow = manager->m_pRealTimeShadows[i];
        }
    }
    if (!shadow)
        return nullptr;
    shadow->SetShadowedObject(physical); // result ignored (quirk)
    at<void*>(physical, 0x190) = shadow;
    // uint16 store: m_usedThisFrame = 1 and m_fadeVal = 0.
    *reinterpret_cast<uint16*>(raw(shadow) + 0x8) = 1;
    return shadow;
}

// ---- ctor / dtor -----------------------------------------------------
// Original: m_initialised = 0, memset(&m_pRealTimeShadows, 0,
// 0x141) (slots + m_updatingShadows), both cameras zeroed.
// Member initialisation below is the same observable state.
// Dtor body is empty: the embedded cameras are destroyed in
// reverse declaration order (gradient, then MB), and
// ~CShadowCamera tail-calls Destroy() (TERAMATI), matching
// the original's direct Destroy() calls.
CRealTimeShadowManager::CRealTimeShadowManager()
    : m_initialised(0), m_pRealTimeShadows{},
      m_updatingShadows(false), m_IPCameraMB(), m_IPCameraGradient() {}

CRealTimeShadowManager::~CRealTimeShadowManager() {}

// ---- Init / Exit -------------------------------------------------------
void CRealTimeShadowManager::Init() {
    if (m_initialised)
        return;
    for (int32 i = 0; i < 40; i++) {
        CRealTimeShadow* shadow = new CRealTimeShadow();
        m_pRealTimeShadows[i] = shadow; // stored before Create
        const int32 type = i < 4 ? 0 : i < 12 ? 1 : 2;
        shadow->Create(type, false, 4, true); // result ignored
    }
    m_IPCameraMB.Create(7);       // result ignored
    m_IPCameraGradient.Create(7); // result ignored
    m_IPCameraGradient.MakeGradientRaster();
    m_initialised = 1;
}

void CRealTimeShadowManager::Exit() {
    if (!m_initialised)
        return;
    for (int32 i = 0; i < 40; i++) {
        // ~CRealTimeShadow (= Destroy()) inlined in original.
        delete m_pRealTimeShadows[i];
        m_pRealTimeShadows[i] = nullptr;
    }
    m_IPCameraMB.Destroy(); // MB before gradient here (quirk)
    m_IPCameraGradient.Destroy();
    m_initialised = 0;
}

// ---- CamDistComp ---------------------------------------------------------
int32 CRealTimeShadowManager::CamDistComp(const void* a, const void* b) {
    const CRealTimeShadow* shadowA =
        *static_cast<CRealTimeShadow* const*>(a);
    const CRealTimeShadow* shadowB =
        *static_cast<CRealTimeShadow* const*>(b);
    const CPhysical* physicalA = shadowA->m_pPhysical;
    const CPhysical* physicalB = shadowB->m_pPhysical;
    if (!physicalA)
        return physicalB ? 1 : 0;
    if (!physicalB)
        return -1;
    const float* cam = positionOf(ext_theCamera);
    const float* posA = positionOf(physicalA);
    const float* posB = positionOf(physicalB);
    // fmul/fmla order of the original NEON sequence.
    const float dxA = cam[0] - posA[0];
    const float dyA = cam[1] - posA[1];
    const float dzA = cam[2] - posA[2];
    const float dxB = cam[0] - posB[0];
    const float dyB = cam[1] - posB[1];
    const float dzB = cam[2] - posB[2];
    const float distSqA =
        std::fma(dzA, dzA, std::fma(dxA, dxA, dyA * dyA));
    const float distSqB =
        std::fma(dzB, dzB, std::fma(dxB, dxB, dyB * dyB));
    // Never -1 here (quirk).
    return distSqA < distSqB ? 0 : 1;
}

// ---- Update ----------------------------------------------------------------
void CRealTimeShadowManager::Update() {
    if (settingsQuality() == 0)
        return; // m_usedThisFrame not cleared (quirk)

    // Collect shadow cameras into width buckets: >=257 -> 0..,
    // 16 -> 12.., anything else -> 4... Counters unchecked;
    // a null camera leaves its stack slot uninitialised.
    CShadowCamera* cameras[40];
    int32 next[3] = {0, 4, 12};
    for (int32 i = 0; i < 40; i++) {
        CShadowCamera* camera =
            m_pRealTimeShadows[i]->m_ShadowCamera; // slot unchecked
        if (!camera)
            continue;
        void* raster = at<void*>(camera->m_pShadowCamera, 0x80);
        const int32 width = at<int32>(raster, 0x18);
        const int32 bucket = width == 16 ? 2 : width >= 257 ? 0 : 1;
        cameras[next[bucket]++] = camera;
    }

    // Slot 0 is excluded from the sort (quirk).
    std::qsort(&m_pRealTimeShadows[1], 39,
               sizeof(CRealTimeShadow*), CamDistComp);

    // First 4 vehicle shadows get the 512-class cameras;
    // everyone else is temporarily nulled, then refilled
    // from the remaining collected cameras in order.
    int32 assigned = 0;
    for (int32 i = 0; i < 40; i++) {
        CRealTimeShadow* shadow = m_pRealTimeShadows[i];
        CPhysical* physical = shadow->m_pPhysical;
        CShadowCamera* camera = nullptr;
        if (physical && assigned <= 3 &&
            (at<uint8>(physical, 0x5A) & 7) == 2)
            camera = cameras[assigned++];
        shadow->m_ShadowCamera = camera;
    }
    for (int32 i = 0; i < 40; i++) {
        CRealTimeShadow* shadow = m_pRealTimeShadows[i];
        if (!shadow->m_ShadowCamera)
            shadow->m_ShadowCamera = cameras[assigned++];
    }

    m_updatingShadows = true;
    for (int32 i = 0; i < 40; i++) {
        CRealTimeShadow* shadow = m_pRealTimeShadows[i];
        CPhysical* physical = shadow->m_pPhysical;
        if (!physical)
            continue;
        int32 fade = shadow->m_fadeVal;
        if (i <= 11 && shadow->m_usedThisFrame)
            fade = fade < 90 ? fade + 10 : 100;
        else
            fade = fade - 10 > 0 ? fade - 10 : 0;
        shadow->m_fadeVal = static_cast<int8>(fade);
        if (static_cast<uint8>(shadow->m_fadeVal) == 0) {
            ReturnRealTimeShadow(shadow); // inlined in original
            continue;
        }
        if (!shadow->m_ShadowCamera)
            continue;
        const uint32 stored = ext_currentStoredValue; // unchecked
        if (ext_storeRealTimeShadow(physical,
                                    ext_shadowDisplacementX[stored],
                                    ext_shadowDisplacementY[stored],
                                    ext_shadowFrontX[stored],
                                    ext_shadowFrontY[stored],
                                    ext_shadowSideX[stored],
                                    ext_shadowSideY[stored]))
            shadow->Update();
    }
    m_updatingShadows = false;
    for (int32 i = 0; i < 40; i++)
        m_pRealTimeShadows[i]->m_usedThisFrame = 0; // unchecked
}

// ---- ReturnRealTimeShadow / ReInit -----------------------------------------
void CRealTimeShadowManager::ReturnRealTimeShadow(
    CRealTimeShadow* shadow) {
    if (!m_initialised)
        return;
    at<void*>(shadow->m_pPhysical, 0x190) = nullptr; // unchecked
    shadow->m_pPhysical = nullptr;
}

void CRealTimeShadowManager::ReInit() {
    for (int32 i = 0; i < 40; i++) {
        CShadowCamera* camera = m_pRealTimeShadows[i]->m_ShadowCamera;
        if (camera)
            camera->ReInitRasters(); // inlined in original
    }
    m_IPCameraMB.ReInitRasters();       // unchecked (quirk)
    m_IPCameraGradient.ReInitRasters(); // unchecked (quirk)
    m_IPCameraGradient.MakeGradientRaster();
}

// ---- DoShadowThisFrame / GetRealTimeShadow ----------------------------------
void CRealTimeShadowManager::DoShadowThisFrame(CPhysical* physical) {
    const bool playerPed = isPlayerPed(physical);
    if (!playerPed && settingsQuality() != 2)
        return;
    CRealTimeShadow* shadow = at<CRealTimeShadow*>(physical, 0x190);
    if (shadow) {
        shadow->m_usedThisFrame = 1;
        return;
    }
    allocShadow(this, physical, playerPed);
}

CRealTimeShadow* CRealTimeShadowManager::GetRealTimeShadow(
    CPhysical* physical) {
    // Existing link at physical+0x190 is ignored (quirk).
    return allocShadow(this, physical, isPlayerPed(physical));
}
