// Host tests for CRenderer (Core/Renderer.cpp). Externals are
// weak stubs with original mangled names; fake entities/models
// are byte buffers with fields/vtables at TERAMATI offsets.
// Reversed, NOT verified on device.
#define protected public
#include "../source/game/Core/Renderer.h"
#undef protected

#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        g_checks++;                                                     \
        if (!(cond)) {                                                  \
            g_failures++;                                               \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)
#define CHECK_FLOAT(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* base, std::ptrdiff_t off) {
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(base) + off);
}

// --- Stub state ---
static int g_tunnelAttrs = 0x80;
static void* g_playerPed = nullptr;
static void* g_playerVehicle = nullptr;
static bool g_remotePlane = false;
static bool g_visionFx = false;
static bool g_insertSorted = true;
static bool g_insertUnderwater = true;
static int g_clumpAlpha = 255;
static bool g_onScreen = true;
static bool g_occluded = false;
static bool g_isVisible = true;
static bool g_timeInRange = true;
static void* g_playerEntity = nullptr;
static std::vector<std::pair<int, int>> g_requests;
static std::vector<std::pair<int, intptr_t>> g_states;
static int g_renderCount = 0, g_preRenderCount = 0;
static int g_setupLighting = 0, g_removeLighting = 0;
static int g_createRw = 0, g_deleteRw = 0;
static int g_scanCount = 0, g_scanPoints = 0;
static void (*g_scanCallback)(int, int) = nullptr;
static bool g_invokeScan = false;
static int g_scanX = 60, g_scanY = 60;
static int g_rotateCount = 0, g_translateCount = 0;
static int g_fading = 0, g_fadingUnderwater = 0, g_shadows = 0;
static int g_removeLights = 0, g_clearScanCodes = 0;
static int g_vehicleRender = 0;

// --- External data stubs (weak) ---
alignas(16) __attribute__((weak)) char stub_TheCamera[0x1000] asm("TheCamera");
alignas(16) __attribute__((weak)) char stub_PC_Scratch[0x10000] asm("PC_Scratch");
__attribute__((weak)) float FadeDistMult asm("FadeDistMult") = 1.0f;
__attribute__((weak)) uint8 stub_RQCaps[0x20] asm("RQCaps");
alignas(16) __attribute__((weak)) char stub_Scene[0x100] asm("Scene");
alignas(16) __attribute__((weak)) char stub_settings[0x100]
    asm("_ZN14MobileSettings8settingsE");
__attribute__((weak)) int32 stub_currArea asm("_ZN5CGame8currAreaE") = 0;
__attribute__((weak)) void* stub_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) __attribute__((weak)) char stub_colours[0x100]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
__attribute__((weak)) int32 stub_TypeOfMirror
    asm("_ZN8CMirrors12TypeOfMirrorE") = 0;
__attribute__((weak)) bool stub_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE") = false;
__attribute__((weak)) int32 stub_numModelsRequested
    asm("_ZN10CStreaming21ms_numModelsRequestedE") = 0;
alignas(16) __attribute__((weak)) char stub_infoForModel[0x1000]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
__attribute__((weak)) bool stub_nightVision
    asm("_ZN12CPostEffects14m_bNightVisionE") = false;
__attribute__((weak)) bool stub_infraredVision
    asm("_ZN12CPostEffects17m_bInfraredVisionE") = false;
alignas(16) __attribute__((weak)) char stub_alphaList[0x100]
    asm("_ZN18CVisibilityPlugins17m_alphaEntityListE");
alignas(16) __attribute__((weak)) char stub_alphaUnderwaterList[0x100]
    asm("_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE");
__attribute__((weak)) bool gbFirstPersonRunThisFrame
    asm("gbFirstPersonRunThisFrame") = false;
alignas(16) __attribute__((weak)) char stub_Players[0x400]
    asm("_ZN6CWorld7PlayersE");
alignas(16) __attribute__((weak)) char stub_sectors[14400 * 0x10]
    asm("_ZN6CWorld11ms_aSectorsE");
alignas(16) __attribute__((weak)) char stub_repeatSectors[256 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
alignas(16) __attribute__((weak)) char stub_lodPtrLists[900 * 8]
    asm("_ZN6CWorld15ms_aLodPtrListsE");
__attribute__((weak)) uint16 stub_scanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE") = 1;

// --- External function stubs (weak, original mangled names) ---
__attribute__((weak)) int32 stub_FindTunnel(CVector)
    asm("_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector");
int32 stub_FindTunnel(CVector) { return g_tunnelAttrs; }
__attribute__((weak)) void stub_Noop1()
    asm("_ZN10COcclusion22ProcessBeforeRenderingEv");
void stub_Noop1() {}
__attribute__((weak)) void stub_Noop2()
    asm("_ZN8CMirrors25BeforeConstructRenderListEv");
void stub_Noop2() {}
__attribute__((weak)) void stub_Noop3()
    asm("_ZN10CStreaming19StartRenderEntitiesEv");
void stub_Noop3() {}
__attribute__((weak)) void* stub_FindPlayerPed(int)
    asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int) { return g_playerPed; }
__attribute__((weak)) void* stub_FindPlayerVehicle(int, bool)
    asm("_Z17FindPlayerVehicleib");
void* stub_FindPlayerVehicle(int, bool) { return g_playerVehicle; }
__attribute__((weak)) bool stub_RemotePlane() asm("_Z19IsPlayerRemotePlanev");
bool stub_RemotePlane() { return g_remotePlane; }
__attribute__((weak)) float stub_GroundHeight(void*, unsigned)
    asm("_ZN7CCamera21CalculateGroundHeightEj");
float stub_GroundHeight(void*, unsigned) { return 0.0f; }
__attribute__((weak)) int32 stub_LookDirection(void*)
    asm("_ZN7CCamera16GetLookDirectionEv");
int32 stub_LookDirection(void*) { return 0; }
__attribute__((weak)) void stub_Noop4()
    asm("_ZN18CVisibilityPlugins19InitAlphaEntityListEv");
void stub_Noop4() {}
__attribute__((weak)) void stub_Noop5()
    asm("_ZN18CVisibilityPlugins19InitAlphaAtomicListEv");
void stub_Noop5() {}
__attribute__((weak)) bool stub_InsertSorted(void*, float)
    asm("_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf");
bool stub_InsertSorted(void*, float) { return g_insertSorted; }
__attribute__((weak)) bool stub_InsertUnderwater(void*, float)
    asm("_ZN18CVisibilityPlugins30InsertEntityIntoUnderwaterListEP7CEntityf");
bool stub_InsertUnderwater(void*, float) { return g_insertUnderwater; }
__attribute__((weak)) int32 stub_ClumpAlpha(void*)
    asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
int32 stub_ClumpAlpha(void*) { return g_clumpAlpha; }
__attribute__((weak)) void stub_Noop6(void*)
    asm("_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump");
void stub_Noop6(void*) {}
__attribute__((weak)) void stub_Noop7()
    asm("_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv");
void stub_Noop7() {}
__attribute__((weak)) void stub_RenderFading()
    asm("_ZN18CVisibilityPlugins20RenderFadingEntitiesEv");
void stub_RenderFading() { g_fading++; }
__attribute__((weak)) void stub_RenderFadingUnder()
    asm("_ZN18CVisibilityPlugins30RenderFadingUnderwaterEntitiesEv");
void stub_RenderFadingUnder() { g_fadingUnderwater++; }
__attribute__((weak)) void stub_RenderEntity(void*, float)
    asm("_ZN18CVisibilityPlugins12RenderEntityEPvf");
void stub_RenderEntity(void*, float) {}
__attribute__((weak)) bool stub_VisionFx()
    asm("_ZN12CPostEffects16IsVisionFXActiveEv");
bool stub_VisionFx() { return g_visionFx; }
__attribute__((weak)) void stub_Noop8()
    asm("_ZN12CPostEffects35FilterFX_StoreAndSetDayNightBalanceEv");
void stub_Noop8() {}
__attribute__((weak)) void stub_Noop9()
    asm("_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv");
void stub_Noop9() {}
__attribute__((weak)) void stub_Noop10()
    asm("_ZN12CPostEffects20NightVisionSetLightsEv");
void stub_Noop10() {}
__attribute__((weak)) void stub_Noop11()
    asm("_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv");
void stub_Noop11() {}
__attribute__((weak)) void stub_Shadows()
    asm("_ZN8CShadows24RenderExtraPlayerShadowsEv");
void stub_Shadows() { g_shadows++; }
__attribute__((weak)) void stub_RequestModel(int model, int flags)
    asm("_ZN10CStreaming12RequestModelEii");
void stub_RequestModel(int model, int flags) {
    g_requests.emplace_back(model, flags);
}
__attribute__((weak)) bool stub_TimeInRange(uint8, uint8)
    asm("_ZN6CClock16GetIsTimeInRangeEhh");
bool stub_TimeInRange(uint8, uint8) { return g_timeInRange; }
__attribute__((weak)) float stub_LimitAngle(float a)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
float stub_LimitAngle(float a) { return a; }
__attribute__((weak)) bool stub_IsPlayer(const void* p)
    asm("_ZNK4CPed8IsPlayerEv");
bool stub_IsPlayer(const void* p) { return p == g_playerEntity; }
__attribute__((weak)) void stub_VehRender(void*)
    asm("_ZN8CVehicle25RenderDriverAndPassengersEv");
void stub_VehRender(void*) { g_vehicleRender++; }
__attribute__((weak)) void stub_VehSetup(void*)
    asm("_ZN8CVehicle11SetupRenderEv");
void stub_VehSetup(void*) {}
__attribute__((weak)) void stub_VehReset(void*)
    asm("_ZN8CVehicle16ResetAfterRenderEv");
void stub_VehReset(void*) {}
__attribute__((weak)) void stub_RemoveLights()
    asm("_ZN12CPointLights27RemoveLightsAffectingObjectEv");
void stub_RemoveLights() { g_removeLights++; }
struct RwV2dStub { float x, y; };
__attribute__((weak)) void stub_ScanWorld(RwV2dStub*, int,
                                           void (*cb)(int, int))
    asm("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE");
void stub_ScanWorld(RwV2dStub*, int count, void (*cb)(int, int)) {
    g_scanCount++;
    g_scanPoints = count;
    g_scanCallback = cb;
    if (g_invokeScan)
        cb(g_scanX, g_scanY);
}
enum RwRenderStateStub : int32;
enum RwOpCombineStub : int32;
__attribute__((weak)) int32 stub_RenderState(RwRenderStateStub, void* v)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RenderState(RwRenderStateStub s, void* v) {
    g_states.emplace_back(int(s), reinterpret_cast<intptr_t>(v));
    return 1;
}
__attribute__((weak)) void stub_DeActivate() asm("_Z21DeActivateDirectionalv");
void stub_DeActivate() {}
__attribute__((weak)) void stub_Ambient() asm("_Z17SetAmbientColoursv");
void stub_Ambient() {}
__attribute__((weak)) void* stub_TransformPoints(void* out, const void* in,
                                                  int, const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void* stub_TransformPoints(void* out, const void* in, int, const void*) {
    if (out != in)
        std::memcpy(out, in, 13 * 12);
    return out;
}
__attribute__((weak)) void* stub_MatrixRotate(void* m, const void*, float,
                                               RwOpCombineStub)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
void* stub_MatrixRotate(void* m, const void*, float, RwOpCombineStub) {
    g_rotateCount++;
    return m;
}
__attribute__((weak)) void* stub_MatrixTranslate(void* m, const void*,
                                                  RwOpCombineStub)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void* stub_MatrixTranslate(void* m, const void*, RwOpCombineStub) {
    g_translateCount++;
    return m;
}
__attribute__((weak)) void* stub_CamEnd(void* c)
    asm("_Z17RwCameraEndUpdateP8RwCamera");
void* stub_CamEnd(void* c) { return c; }
__attribute__((weak)) void* stub_CamBegin(void* c)
    asm("_Z19RwCameraBeginUpdateP8RwCamera");
void* stub_CamBegin(void* c) { return c; }
__attribute__((weak)) void* stub_FrameUpdate(void* f)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void* stub_FrameUpdate(void* f) { return f; }
__attribute__((weak)) void* stub_FrameOrtho(void* f)
    asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
void* stub_FrameOrtho(void* f) { return f; }
__attribute__((weak)) int32 stub_SortLods(const void*, const void*)
    asm("_Z8sortLODsPKvS0_");
int32 stub_SortLods(const void*, const void*) { return 0; }
__attribute__((weak)) void* stub_MatrixUpdate(void* m)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
void* stub_MatrixUpdate(void* m) { return m; }
__attribute__((weak)) void stub_ClearScanCodes()
    asm("_ZN6CWorld14ClearScanCodesEv");
void stub_ClearScanCodes() { g_clearScanCodes++; }
__attribute__((weak)) bool stub_OnScreen(void*) asm("_ZN7CEntity13GetIsOnScreenEv");
bool stub_OnScreen(void*) { return g_onScreen; }
__attribute__((weak)) bool stub_Occluded(void*)
    asm("_ZN7CEntity16IsEntityOccludedEv");
bool stub_Occluded(void*) { return g_occluded; }
__attribute__((weak)) bool stub_IsVisible(void*) asm("_ZN7CEntity9IsVisibleEv");
bool stub_IsVisible(void*) { return g_isVisible; }

// --- Fake entity / model ---
static char g_dummyRw[16];
static void FakeCreateRw(void* e) {
    g_createRw++;
    At<void*>(e, 0x20) = g_dummyRw;
}
static void FakeDeleteRw(void*) { g_deleteRw++; }
static void FakePreRender(void*) { g_preRenderCount++; }
static void FakeRender(void*) { g_renderCount++; }
static bool FakeSetupLighting(void*) { g_setupLighting++; return true; }
static void FakeRemoveLighting(void*, bool) { g_removeLighting++; }
static void* g_entityVtable[32];
struct FakeEntity {
    alignas(16) char buf[0x900];
    FakeEntity() { Reset(); }
    void Reset() {
        std::memset(buf, 0, sizeof(buf));
        At<void*>(buf, 0) = g_entityVtable;
        At<uint64>(buf, 0x28) = uint64(1) << 7; // visible
        At<int16>(buf, 0x32) = 10;              // model index
        At<uint8>(buf, 0x4B) = 0;               // area
        At<uint8>(buf, 0x5A) = 1;               // type building
        At<void*>(buf, 0x20) = g_dummyRw;
    }
    CEntity* Get() { return reinterpret_cast<CEntity*>(buf); }
    void SetPos(float x, float y, float z) {
        At<float>(buf, 8) = x;
        At<float>(buf, 12) = y;
        At<float>(buf, 16) = z;
    }
    void SetFlag(int bit, bool v = true) {
        uint64& f = At<uint64>(buf, 0x28);
        f = v ? f | (uint64(1) << bit) : f & ~(uint64(1) << bit);
    }
};
static void* g_atomicResult = nullptr;
static uint8 g_modelType = 1;
static void* g_timeInfo = nullptr;
static void* FakeAsAtomic(void*) { return g_atomicResult; }
static uint8 FakeModelType(void*) { return g_modelType; }
static void* FakeTimeInfo(void*) { return g_timeInfo; }
static void* g_modelVtable[16];
alignas(16) static char g_colModel[0x40];
struct FakeModel {
    alignas(16) char buf[0x100];
    FakeModel() { Reset(); }
    void Reset() {
        std::memset(buf, 0, sizeof(buf));
        At<void*>(buf, 0) = g_modelVtable;
        At<uint8>(buf, 0x26) = 255;
        At<void*>(buf, 0x30) = g_colModel;
        At<float>(g_colModel, 0x24) = 5.0f;
        At<float>(buf, 0x38) = 100.0f;
        At<void*>(buf, 0x40) = g_dummyRw;
    }
    CBaseModelInfo* Get() {
        return reinterpret_cast<CBaseModelInfo*>(buf);
    }
};
alignas(16) static char g_rwCamera[0x100];
alignas(16) static char g_frame[0x100];
alignas(16) static char g_sceneCamera[0x100];
alignas(16) static char g_sceneFrame[0x100];
static FakeModel g_model;
static FakeEntity g_ped;

static void ResetWorld() {
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    At<float>(stub_TheCamera, 0xF4) = 1.0f;
    At<void*>(stub_TheCamera, 0x930) = g_rwCamera;
    std::memset(g_rwCamera, 0, sizeof(g_rwCamera));
    At<void*>(g_rwCamera, 8) = g_frame;
    At<float>(g_rwCamera, 0x90) = 0.5f;
    At<float>(g_rwCamera, 0x94) = 0.5f;
    At<float>(g_rwCamera, 0xAC) = 300.0f;
    std::memset(g_frame, 0, sizeof(g_frame));
    std::memset(stub_Scene, 0, sizeof(stub_Scene));
    At<void*>(stub_Scene, 8) = g_sceneCamera;
    At<void*>(g_sceneCamera, 8) = g_sceneFrame;
    std::memset(g_sceneFrame, 0, sizeof(g_sceneFrame));
    std::memset(stub_settings, 0, sizeof(stub_settings));
    std::memset(stub_RQCaps, 0, sizeof(stub_RQCaps));
    std::memset(stub_colours, 0, sizeof(stub_colours));
    At<float>(stub_colours, 0xA8) = 1.0f;
    std::memset(stub_sectors, 0, sizeof(stub_sectors));
    std::memset(stub_repeatSectors, 0, sizeof(stub_repeatSectors));
    std::memset(stub_lodPtrLists, 0, sizeof(stub_lodPtrLists));
    std::memset(stub_alphaList, 0, sizeof(stub_alphaList));
    std::memset(stub_alphaUnderwaterList, 0,
                sizeof(stub_alphaUnderwaterList));
    At<void*>(stub_alphaList, 0x20) = stub_alphaList + 0x28;
    At<void*>(stub_alphaUnderwaterList, 0x20) =
        stub_alphaUnderwaterList + 0x28;
    g_model.Reset();
    stub_modelInfoPtrs[10] = g_model.buf;
    g_ped.Reset();
    At<uint8>(g_ped.buf, 0x5A) = 3;
    g_playerPed = g_ped.buf;
    At<void*>(stub_Players, 0) = g_ped.buf;
    CRenderer::ms_vecCameraPosition = CVector(0, 0, 0);
    CRenderer::ms_fCameraHeading = 0;
    CRenderer::ms_fFarClipPlane = 300.0f;
    CRenderer::ms_bRenderTunnels = true;
    CRenderer::ms_bRenderOutsideTunnels = true;
    CRenderer::ms_nNoOfVisibleEntities = 0;
    CRenderer::ms_nNoOfVisibleLods = 0;
    CRenderer::ms_nNoOfVisibleSuperLods = 0;
    CRenderer::ms_nNoOfInVisibleEntities = 0;
    CRenderer::m_loadingPriority = false;
    CRenderer::ms_bInTheSky = false;
    CRenderer::m_pFirstPersonVehicle = nullptr;
    CRenderer::ms_lodDistScale = 1.2f;
    CRenderer::ms_lowLodDistScale = 1.0f;
    CRenderer::ResetLodRenderLists();
    FadeDistMult = 1.0f;
    stub_currArea = 0;
    stub_scanCode = 1;
    stub_disableStreaming = false;
    stub_numModelsRequested = 0;
    g_tunnelAttrs = 0x80;
    g_playerVehicle = nullptr;
    g_remotePlane = false;
    g_visionFx = false;
    g_insertSorted = true;
    g_insertUnderwater = true;
    g_clumpAlpha = 255;
    g_onScreen = true;
    g_occluded = false;
    g_isVisible = true;
    g_timeInRange = true;
    g_atomicResult = g_model.buf;
    g_modelType = 1;
    g_timeInfo = nullptr;
    g_requests.clear();
    g_states.clear();
    g_renderCount = g_preRenderCount = 0;
    g_setupLighting = g_removeLighting = 0;
    g_createRw = g_deleteRw = 0;
    g_scanCount = 0;
    g_invokeScan = false;
    g_rotateCount = g_translateCount = 0;
    g_fading = g_fadingUnderwater = g_shadows = 0;
    g_removeLights = g_clearScanCodes = 0;
    g_vehicleRender = 0;
}

int main() {
    g_entityVtable[8] = reinterpret_cast<void*>(&FakeCreateRw);
    g_entityVtable[9] = reinterpret_cast<void*>(&FakeDeleteRw);
    g_entityVtable[18] = reinterpret_cast<void*>(&FakePreRender);
    g_entityVtable[19] = reinterpret_cast<void*>(&FakeRender);
    g_entityVtable[20] = reinterpret_cast<void*>(&FakeSetupLighting);
    g_entityVtable[21] = reinterpret_cast<void*>(&FakeRemoveLighting);
    g_modelVtable[2] = reinterpret_cast<void*>(&FakeAsAtomic);
    g_modelVtable[5] = reinterpret_cast<void*>(&FakeModelType);
    g_modelVtable[6] = reinterpret_cast<void*>(&FakeTimeInfo);

    ResetWorld();
    CRenderer::Init();
    CRenderer::Shutdown();
    CHECK_FLOAT(CRenderer::ms_lodDistScale, 1.2f);
    CHECK(CRenderer::GetLodRenderListBase() ==
          reinterpret_cast<EntityInfo*>(stub_PC_Scratch + 0x60));
    CHECK(CRenderer::GetLodDontRenderListBase() ==
          reinterpret_cast<EntityInfo*>(stub_PC_Scratch + 0x8000));
    {
        FakeEntity e;
        CRenderer::AddToLodRenderList(e.Get(), 42.0f);
        CHECK(CRenderer::ms_pLodRenderList ==
              CRenderer::GetLodRenderListBase() + 1);
        CHECK(CRenderer::GetLodRenderListBase()[0].pEntity == e.Get());
        CHECK_FLOAT(CRenderer::GetLodRenderListBase()[0].dist, 42.0f);
        CRenderer::AddToLodDontRenderList(e.Get(), 7.0f);
        CHECK(CRenderer::GetLodDontRenderListBase()[0].pEntity ==
              e.Get());
    }

    // AddEntityToRenderList routing.
    ResetWorld();
    {
        FakeEntity plain, lod, drawLast, fade;
        CRenderer::AddEntityToRenderList(plain.Get(), 1);
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 1);
        At<uint8>(lod.buf, 0x58) = 2;
        CRenderer::AddEntityToRenderList(lod.Get(), 1);
        CHECK(CRenderer::ms_nNoOfVisibleLods == 1);
        drawLast.SetFlag(14);
        drawLast.SetFlag(15);
        CRenderer::AddEntityToRenderList(drawLast.Get(), 1);
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 1); // sorted
        fade.SetFlag(15);
        g_insertSorted = false;
        CRenderer::AddEntityToRenderList(fade.Get(), 1);
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 2); // appended
    }

    // SetupMapEntityVisibility states.
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(10, 0, 0);
        CHECK(CRenderer::SetupMapEntityVisibility(e.Get(), g_model.Get(),
                                                  10, true) ==
              CRenderer::ENTITY_VISIBLE);
        g_onScreen = false;
        CHECK(CRenderer::SetupMapEntityVisibility(e.Get(), g_model.Get(),
                                                  10, true) ==
              CRenderer::ENTITY_OFFSCREEN);
        g_onScreen = true;
        At<void*>(e.buf, 0x20) = nullptr;
        CHECK(CRenderer::SetupMapEntityVisibility(e.Get(), g_model.Get(),
                                                  500, true) ==
              CRenderer::ENTITY_INVISIBLE); // beyond limit+fade
        CHECK(CRenderer::SetupMapEntityVisibility(e.Get(), g_model.Get(),
                                                  130, true) ==
              CRenderer::ENTITY_STREAM_MODEL);
        CHECK(g_createRw == 1);
        e.SetFlag(19);
        At<void*>(g_model.buf, 0x40) = nullptr;
        CHECK(CRenderer::SetupMapEntityVisibility(e.Get(), g_model.Get(),
                                                  10, true) ==
              CRenderer::ENTITY_INVISIBLE); // dontStream, no model RW
    }

    // SetupEntityVisibility / SetupBigBuildingVisibility.
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(10, 0, 0);
        float dist = 0;
        CHECK(CRenderer::SetupEntityVisibility(e.Get(), dist) ==
              CRenderer::ENTITY_VISIBLE);
        CHECK_FLOAT(dist, 10.0f);
        At<uint8>(e.buf, 0x4B) = 5; // wrong area
        CHECK(CRenderer::SetupBigBuildingVisibility(e.Get(), dist) ==
              CRenderer::ENTITY_INVISIBLE);
        At<uint8>(e.buf, 0x4B) = 0;
        CHECK(CRenderer::SetupBigBuildingVisibility(e.Get(), dist) ==
              CRenderer::ENTITY_VISIBLE);
        // Vehicle in tunnel while tunnels not rendered.
        At<uint8>(e.buf, 0x5A) = 2;
        e.SetFlag(30);
        CRenderer::ms_bRenderTunnels = false;
        CHECK(CRenderer::SetupEntityVisibility(e.Get(), dist) ==
              CRenderer::ENTITY_INVISIBLE);
    }

    // ShouldModelBeStreamed.
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(50, 0, 0);
        CHECK(CRenderer::ShouldModelBeStreamed(e.Get(), CVector(0, 0, 0),
                                               300));
        e.SetPos(500, 0, 0);
        CHECK(!CRenderer::ShouldModelBeStreamed(e.Get(), CVector(0, 0, 0),
                                                300));
    }

    // ProcessLodRenderLists.
    ResetWorld();
    {
        FakeEntity done, ready, hidden;
        At<uint8>(done.buf, 0x58) = 2;
        At<int8>(done.buf, 0x59) = 2;
        CRenderer::AddToLodRenderList(done.Get(), 1);
        CRenderer::AddToLodRenderList(ready.Get(), 2);
        hidden.SetFlag(7, false);
        CRenderer::AddToLodRenderList(hidden.Get(), 3);
        CRenderer::ProcessLodRenderLists();
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 1);
        CHECK(reinterpret_cast<CEntity*>(
                  CRenderer::ms_aVisibleEntityPtrs[0]) == ready.Get());
        CHECK(At<uint64>(ready.buf, 0x28) & (uint64(1) << 25));
        CHECK(At<int8>(done.buf, 0x59) == 0);
    }

    // ScanSectorList: visible entity in sector (60,60).
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(25, 25, 0);
        static void* node[2];
        node[0] = e.buf;
        node[1] = nullptr;
        void* sector = stub_sectors + (60 * 120 + 60) * 0x10;
        At<void*>(sector, 0) = node;
        CRenderer::ScanSectorList(60, 60);
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 1);
        CHECK(At<uint16>(e.buf, 0x48) == stub_scanCode);
    }

    // ScanBigBuildingList.
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(100, 100, 0);
        CRenderer::ms_vecCameraPosition = CVector(100, 100, 0);
        static void* node[2];
        node[0] = e.buf;
        node[1] = nullptr;
        At<void*>(stub_lodPtrLists + (15 * 30 + 15) * 8, 0) = node;
        CRenderer::ScanBigBuildingList(15, 15);
        CHECK(CRenderer::ms_nNoOfVisibleEntities == 1);
        CRenderer::ScanBigBuildingList(-1, 0); // out of range, no crash
    }

    // Request scans.
    ResetWorld();
    {
        FakeEntity e;
        e.SetPos(10, 0, 0);
        static void* node[2];
        node[0] = e.buf;
        node[1] = nullptr;
        void* sector = stub_sectors + (60 * 120 + 60) * 0x10;
        At<void*>(sector, 0) = node;
        CRenderer::RequestObjectsInFrustum(nullptr, 0x20);
        CHECK(g_scanCount == 1 && g_scanPoints == 3);
        CHECK_FLOAT(CRenderer::ms_fFarClipPlane, 300.0f);
        g_scanCallback(60, 60);
        CHECK(g_requests.size() == 1);
        CHECK(g_requests[0] == std::make_pair(10, 0x20));
        // Direction ignores its flags argument (quirk).
        g_requests.clear();
        At<uint16>(e.buf, 0x48) = 0;
        CRenderer::RequestObjectsInDirection(CVector(0, 0, 0), 0.0f, 99);
        CHECK(g_rotateCount == 2 && g_translateCount == 1);
        g_scanCallback(60, 60);
        CHECK(g_requests.size() == 1 && g_requests[0].second == 0x20);
    }

    // GetObjectsInFrustum / ListModels.
    ResetWorld();
    {
        FakeEntity e;
        static void* node[2];
        node[0] = e.buf;
        node[1] = nullptr;
        void* sector = stub_sectors + (60 * 120 + 60) * 0x10;
        At<void*>(sector, 0) = node;
        CEntity* out[4] = {};
        g_invokeScan = true;
        int32 n = CRenderer::GetObjectsInFrustum(out, 300, nullptr);
        CHECK(n == 1 && out[0] == e.Get());
    }

    // Construct lists.
    ResetWorld();
    CRenderer::ms_nNoOfVisibleSuperLods = 3;
    CRenderer::ConstructRenderList();
    CHECK(CRenderer::ms_nNoOfVisibleEntities == 0);
    CHECK(CRenderer::ms_nNoOfVisibleSuperLods == 3); // not reset
    CHECK_FLOAT(CRenderer::ms_fFarClipPlane, 300.0f);
    CHECK(g_scanCount == 2);
    ResetWorld();
    At<float>(stub_colours, 0xA8) = 0.5f;
    CRenderer::ConstructReflectionList();
    CHECK_FLOAT(CRenderer::ms_lowLodDistScale, 5.0f);

    // PreRender fade multiplier + alpha list.
    ResetWorld();
    At<int32>(stub_settings, 0x10) = 1;
    CRenderer::PreRender();
    CHECK_FLOAT(FadeDistMult, 0.5f);
    stub_RQCaps[4] = 1;
    CRenderer::PreRender();
    CHECK_FLOAT(FadeDistMult, 0.25f);
    {
        FakeEntity e;
        e.SetFlag(17);
        alignas(16) static char link[0x28];
        std::memset(link, 0, sizeof(link));
        At<void*>(link, 0) = e.buf;
        At<void*>(link, 8) =
            reinterpret_cast<void*>(&stub_RenderEntity);
        At<void*>(link, 0x20) = stub_alphaList + 0x28;
        At<void*>(stub_alphaList, 0x20) = link;
        CRenderer::PreRender();
        CHECK(!(At<uint64>(e.buf, 0x28) & (uint64(1) << 17)));
        CHECK(g_preRenderCount >= 1);
    }

    // Render paths.
    ResetWorld();
    {
        FakeEntity road, building;
        At<uint16>(g_model.buf, 0x2C) = 0x100; // wet road reflection
        CRenderer::ms_aVisibleEntityPtrs[0] =
            reinterpret_cast<unsigned long long>(road.buf);
        CRenderer::ms_nNoOfVisibleEntities = 1;
        CRenderer::RenderRoads();
        CHECK(g_renderCount == 1);
        At<uint16>(g_model.buf, 0x2C) = 0;
        CRenderer::ms_aVisibleEntityPtrs[0] =
            reinterpret_cast<unsigned long long>(building.buf);
        CRenderer::RenderEverythingBarRoads();
        CHECK(g_renderCount == 2);
        CRenderer::RenderFadingInEntities();
        CRenderer::RenderFadingInUnderwaterEntities();
        CHECK(g_fading == 1 && g_fadingUnderwater == 1);
        // Ped with field 50 is skipped in RenderOneNonRoad.
        FakeEntity ped;
        At<uint8>(ped.buf, 0x5A) = 3;
        At<int32>(ped.buf, 0x54C) = 50;
        CRenderer::RenderOneNonRoad(ped.Get());
        CHECK(g_renderCount == 2);
        FakeEntity vehicle;
        At<uint8>(vehicle.buf, 0x5A) = 2;
        CRenderer::RenderOneNonRoad(vehicle.Get());
        CHECK(g_renderCount == 3 && g_vehicleRender == 1);
        CHECK(g_setupLighting == g_removeLighting);
        CRenderer::m_pFirstPersonVehicle = vehicle.Get();
        CRenderer::RenderFirstPersonVehicle();
        CHECK(g_renderCount == 4);
        CRenderer::RemoveVehiclePedLights(
            reinterpret_cast<CPhysical*>(vehicle.buf), true);
        CHECK(g_removeLights == 1);
        At<uint8>(vehicle.buf, 0x67) = 0x20;
        CRenderer::RemoveVehiclePedLights(
            reinterpret_cast<CPhysical*>(vehicle.buf), true);
        CHECK(g_removeLights == 1);
    }

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
