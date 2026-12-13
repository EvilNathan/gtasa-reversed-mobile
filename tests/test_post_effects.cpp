// Host tests for CPostEffects (reversed, not verified on device).
// Strong stubs for unmapped externals; weak stubs for symbols
// already reversed in the ledger (CFileMgr::SetDir,
// CFileMgr::SetDirMyDocuments, CPhysical::GetLightingFromCol,
// CVisibilityPlugins::RenderWeaponPedsForPC).
#include "../source/game/Renderer/PostEffects.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

static std::vector<std::string> calls;
static RwRaster fakeFront{nullptr, nullptr, nullptr, 64, 64, 32, 256, 0, 0, {}};
static RwRaster fakeCamRaster{nullptr, nullptr, nullptr, 1280, 720, 32, 5120, 0, 0, {}};
static char fakeCamera[0x100];

// ---- globals ----
extern "C" {
char Scene[64];
char RsGlobal[64];
char TheCamera[0x1000];
char TempVertexBuffer[0x40000];
int32 TempBufferVerticesStored;
int32 TempBufferIndicesStored;
uint16 TempBufferRenderIndexList[8192];
char FX_SPEED_VARS[7 * 16];
char FrontEndMenuManager[0x100];
char gMobileMenu[0x100];
char gString[512];
char g_fx[64];
char g_fxMan[0x200];
float gfLaRiotsLightMult = 1.0f;
}
extern float stubRain __asm__("_ZN8CWeather4RainE");
float stubRain;
extern float stubHeat __asm__("_ZN8CWeather8HeatHazeE");
float stubHeat;
extern float stubHeatCtl __asm__("_ZN8CWeather17HeatHazeFXControlE");
float stubHeatCtl;
extern float stubUnder __asm__("_ZN8CWeather14UnderWaternessE");
float stubUnder;
extern float stubDepth __asm__("_ZN8CWeather10WaterDepthE");
float stubDepth;
extern float stubTimeStep __asm__("_ZN6CTimer12ms_fTimeStepE");
float stubTimeStep = 1.0f;
extern uint32 stubTimeMs __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stubTimeMs = 1000;
extern bool stubUserPause __asm__("_ZN6CTimer11m_UserPauseE");
bool stubUserPause;
extern bool stubCodePause __asm__("_ZN6CTimer11m_CodePauseE");
bool stubCodePause;
extern char stubColours[] __asm__("_ZN10CTimeCycle16m_CurrentColoursE");
char stubColours[0x100];
extern char stubClouds[] __asm__("_ZN7CClouds5ms_vcE");
char stubClouds[0x2000];
extern bool stubRunning __asm__("_ZN12CCutsceneMgr10ms_runningE");
bool stubRunning;
extern bool stubProcessing __asm__("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
bool stubProcessing;
extern bool stubWaterFog __asm__("_ZN11CWaterLevel17m_bWaterFogScriptE");
bool stubWaterFog;
extern float stubDN __asm__("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
float stubDN = 0.25f;
extern bool stubTakePhoto __asm__("_ZN7CWeapon13ms_bTakePhotoE");
bool stubTakePhoto;
extern bool stubSnap __asm__("_ZN10CSpecialFX15bSnapShotActiveE");
bool stubSnap;
extern int32 stubSnapFrames __asm__("_ZN10CSpecialFX14SnapShotFramesE");
int32 stubSnapFrames;
extern char stubMobileSettings[] __asm__("_ZN14MobileSettings8settingsE");
char stubMobileSettings[0x400];
extern char stubWeaponPeds[] __asm__("_ZN18CVisibilityPlugins18ms_weaponPedsForPCE");
char stubWeaponPeds[0x60];

// ---- function stubs ----
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_) : r(r_), g(g_), b(b_), a(a_) {}

RwRaster* s_RwRasterCreate(int, int, int, int) __asm__("_Z14RwRasterCreateiiii");
RwRaster* s_RwRasterCreate(int, int, int, int) { calls.push_back("RasterCreate"); return &fakeFront; }
void s_RwRasterDestroy(RwRaster*) __asm__("_Z15RwRasterDestroyP8RwRaster");
void s_RwRasterDestroy(RwRaster*) { calls.push_back("RasterDestroy"); }
void s_Set(int, void*) __asm__("_Z16RwRenderStateSet13RwRenderStatePv");
void s_Set(int s, void*) { calls.push_back("Set" + std::to_string(s)); }
void s_Get(int, void*) __asm__("_Z16RwRenderStateGet13RwRenderStatePv");
void s_Get(int s, void* p) { calls.push_back("Get" + std::to_string(s)); *static_cast<int*>(p) = s; }
float s_NearZ() __asm__("_Z20RwIm2DGetNearScreenZv");
float s_NearZ() { return 0.5f; }
void s_Prim(int, RwIm2DVertex*, int) __asm__("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void s_Prim(int, RwIm2DVertex*, int n) { calls.push_back("Prim" + std::to_string(n)); }
void s_Indexed(int, RwIm2DVertex*, int, uint16*, int) __asm__("_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void s_Indexed(int, RwIm2DVertex*, int, uint16*, int) { calls.push_back("Indexed"); }
void s_IndexedB(int, RwIm2DVertex*, int, uint16*, int) __asm__("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void s_IndexedB(int, RwIm2DVertex*, int n, uint16*, int ni) {
    calls.push_back("IndexedB" + std::to_string(n) + "/" + std::to_string(ni));
}
void s_EndUpdate(RwCamera*) __asm__("_Z17RwCameraEndUpdateP8RwCamera");
void s_EndUpdate(RwCamera*) { calls.push_back("EndUpdate"); }
void s_BeginUpdate(RwCamera*) __asm__("_Z19RsCameraBeginUpdateP8RwCamera");
void s_BeginUpdate(RwCamera*) { calls.push_back("BeginUpdate"); }
void s_Push(RwRaster*) __asm__("_Z19RwRasterPushContextP8RwRaster");
void s_Push(RwRaster*) { calls.push_back("Push"); }
void s_Pop() __asm__("_Z18RwRasterPopContextv");
void s_Pop() { calls.push_back("Pop"); }
void s_RenderFast(RwRaster*, int, int) __asm__("_Z18RwRasterRenderFastP8RwRasterii");
void s_RenderFast(RwRaster*, int, int) { calls.push_back("RenderFast"); }
void s_Clear(RwCamera*, RwRGBA*, int) __asm__("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
void s_Clear(RwCamera*, RwRGBA*, int) { calls.push_back("Clear"); }
void s_SaveData(void*, int) __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void s_SaveData(void*, int n) { calls.push_back("Save" + std::to_string(n)); }
void s_LoadData(void*, int) __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void s_LoadData(void*, int n) { calls.push_back("Load" + std::to_string(n)); }
void s_CopyValues(void*, bool) __asm__("_ZN25CPostEffectsSaveStructure10CopyValuesEb");
void s_CopyValues(void*, bool load) { calls.push_back(load ? "CopyLoad" : "CopySave"); }
__attribute__((weak)) float s_Lighting(const void*, bool) __asm__("_ZNK9CPhysical18GetLightingFromColEb");
float s_Lighting(const void*, bool) { return 0.35f; }
void* s_FindPed(int) __asm__("_Z13FindPlayerPedi");
void* s_FindPed(int) { return nullptr; }
void* s_FindVeh(int, bool) __asm__("_Z17FindPlayerVehicleib");
void* s_FindVeh(int, bool) { return nullptr; }
float s_speed[3] = {0, 0, 0};
float* s_FindSpeed(int) __asm__("_Z15FindPlayerSpeedi");
float* s_FindSpeed(int) { return s_speed; }
bool s_CamNoRain() __asm__("_ZN10CCullZones9CamNoRainEv");
bool s_CamNoRain() { return true; }
bool s_PlayerNoRain() __asm__("_ZN10CCullZones12PlayerNoRainEv");
bool s_PlayerNoRain() { calls.push_back("PlayerNoRain"); return false; }
void s_LightsNV() __asm__("_Z23SetLightsForNightVisionv");
void s_LightsNV() { calls.push_back("LightsNV"); }
void s_LightsIRHeat() __asm__("_Z37SetLightsForInfraredVisionHeatObjectsv");
void s_LightsIRHeat() { calls.push_back("LightsIRHeat"); }
void s_StoreIRHeat() __asm__("_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv");
void s_StoreIRHeat() { calls.push_back("StoreIRHeat"); }
void s_RestoreIRHeat() __asm__("_Z41RestoreLightsForInfraredVisionHeatObjectsv");
void s_RestoreIRHeat() { calls.push_back("RestoreIRHeat"); }
void s_LightsIRDef() __asm__("_Z40SetLightsForInfraredVisionDefaultObjectsv");
void s_LightsIRDef() { calls.push_back("LightsIRDef"); }
void s_FxRender(void*, RwCamera*, uint8) __asm__("_ZN4Fx_c6RenderEP8RwCamerah");
void s_FxRender(void*, RwCamera*, uint8) { calls.push_back("FxRender"); }
__attribute__((weak)) __attribute__((weak)) void s_RenderWeaponPeds() __asm__("_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv");
__attribute__((weak)) void s_RenderWeaponPeds() { calls.push_back("WeaponPeds"); }
void s_Suspend() __asm__("_ZN6CTimer7SuspendEv");
void s_Suspend() { calls.push_back("Suspend"); }
void s_Resume() __asm__("_ZN6CTimer6ResumeEv");
void s_Resume() { calls.push_back("Resume"); }
__attribute__((weak)) __attribute__((weak)) void s_SetDirDocs() __asm__("_ZN8CFileMgr17SetDirMyDocumentsEv");
__attribute__((weak)) void s_SetDirDocs() { calls.push_back("SetDirDocs"); }
__attribute__((weak)) __attribute__((weak)) void s_SetDir(const char*) __asm__("_ZN8CFileMgr6SetDirEPKc");
__attribute__((weak)) void s_SetDir(const char*) { calls.push_back("SetDir"); }
void s_JPeg(RwCamera*, const char*) __asm__("_Z24JPegCompressScreenToFileP8RwCameraPKc");
void s_JPeg(RwCamera*, const char*) { calls.push_back("JPeg"); }
void s_Contrast(float, float, float, float, float, float) __asm__("_Z20emu_SetAltRTContrastffffff");
void s_Contrast(float, float, float, float, float, float) { calls.push_back("Contrast"); }
struct RQV { float v[4]; };
void s_Grading(const RQV&, const RQV&, const RQV&) __asm__("_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_");
void s_Grading(const RQV&, const RQV&, const RQV&) { calls.push_back("Grading"); }
void s_Blur(float) __asm__("_Z17emu_SetAltBlurAmtf");
void s_Blur(float) { calls.push_back("Blur"); }
namespace {
bool has(const char* s) {
    for (auto& c : calls)
        if (c == s) return true;
    return false;
}
int countOf(const char* s) {
    int n = 0;
    for (auto& c : calls)
        if (c == s) n++;
    return n;
}
} // namespace

int main() {
    std::memset(fakeCamera, 0, sizeof(fakeCamera));
    *reinterpret_cast<RwRaster**>(fakeCamera + 0x80) = &fakeCamRaster;
    *reinterpret_cast<float*>(fakeCamera + 0xA8) = 0.5f;
    *reinterpret_cast<char**>(Scene + 8) = fakeCamera;
    *reinterpret_cast<int32*>(RsGlobal + 8) = 1280;
    *reinterpret_cast<int32*>(RsGlobal + 0xC) = 720;
    CPostEffects::pRasterFrontBuffer = &fakeFront;
    // FX_SPEED_VARS
    struct SV { float t; int32 p, w, j; };
    SV vars[7] = {{0.6f,1,4,0},{0.7f,2,4,0},{0.8f,3,4,0},{0.9f,3,4,0},
                  {0.93f,4,4,1},{0.96f,4,4,2},{1.0f,5,4,3}};
    std::memcpy(FX_SPEED_VARS, vars, sizeof(vars));
    *reinterpret_cast<int32*>(stubMobileSettings + 0x290) = 60;

    // script switches
    CPostEffects::ScriptNightVisionSwitch(true);
    CHECK(CPostEffects::m_bNightVision && !CPostEffects::m_bInfraredVision);
    CPostEffects::ScriptInfraredVisionSwitch(true);
    CHECK(CPostEffects::m_bInfraredVision && !CPostEffects::m_bNightVision);
    CPostEffects::ScriptDarknessFilterSwitch(true, -1);
    CHECK(CPostEffects::m_DarknessFilterAlpha == 170);
    CPostEffects::ScriptDarknessFilterSwitch(true, 999);
    CHECK(CPostEffects::m_DarknessFilterAlpha == 255);
    CPostEffects::ScriptDarknessFilterSwitch(false, -5);
    CHECK(CPostEffects::m_DarknessFilterAlpha == 0);
    CPostEffects::ScriptResetForEffects();
    CHECK(!CPostEffects::m_bInfraredVision && stubWaterFog);
    CPostEffects::m_bNightVision = true;
    CHECK(CPostEffects::IsVisionFXActive());
    CPostEffects::m_bInCutscene = true;
    CHECK(!CPostEffects::IsVisionFXActive());
    CPostEffects::m_bInCutscene = false;
    CPostEffects::m_bNightVision = false;

    // UV helpers (quirk order)
    CPostEffects::DrawQuadSetUVs(1, 2, 3, 4, 5, 6, 7, 8);
    auto& q = CPostEffects::ms_imf.quad;
    CHECK_F(q[0].s, 1); CHECK_F(q[1].s, 3); CHECK_F(q[2].s, 7); CHECK_F(q[3].s, 5);
    CPostEffects::ms_imf.sizeDrawBufferX = 64;
    CPostEffects::ms_imf.sizeDrawBufferY = 32;
    CPostEffects::DrawQuadSetPixelUVs(64, 32, 0, 0, 0, 0, 0, 0);
    CHECK_F(q[0].s, 1.0f); CHECK_F(q[0].t, 1.0f);
    CPostEffects::DrawQuadSetDefaultUVs();
    CHECK_F(q[3].s, 1.0f); CHECK_F(q[3].t, 1.0f);

    // HeatHazeFXInit table (type 3)
    CPostEffects::m_HeatHazeFXType = 3;
    CPostEffects::m_HeatHazeFXTypeLast = -1;
    CPostEffects::HeatHazeFXInit();
    CHECK(CPostEffects::m_HeatHazeFXIntensity == 150);
    CHECK(CPostEffects::m_HeatHazeFXScanSizeX == 120); // 60*1280/640
    CHECK(CPostEffects::m_HeatHazeFXRenderSizeY == 38); // 24*720/448=38.57
    CHECK(CPostEffects::m_HeatHazeFXTypeLast == 3);

    // SpeedFX below threshold: no render
    calls.clear();
    CPostEffects::SpeedFX(0.5f);
    CHECK(calls.empty());
    CPostEffects::SpeedFX(0.65f);
    CHECK(countOf("Prim4") == 1);

    // FilterFX balance
    stubDN = 0.25f;
    CPostEffects::m_VisionFXDayNightBalance = 1.0f;
    CPostEffects::FilterFX_StoreAndSetDayNightBalance();
    CHECK_F(stubDN, 1.0f);
    CPostEffects::FilterFX_RestoreDayNightBalance();
    CHECK_F(stubDN, 0.25f);

    // Save/Load order
    calls.clear();
    CPostEffects::Save();
    CHECK(calls.size() == 3 && calls[0] == "CopySave" && calls[1] == "Save4" &&
          calls[2] == "Save348");
    calls.clear();
    CPostEffects::Load();
    CHECK(calls.size() == 3 && calls[0] == "Load4" && calls[1] == "Load348" &&
          calls[2] == "CopyLoad");

    // Update rain flag
    stubRain = 0.5f;
    CPostEffects::Update();
    CHECK(CPostEffects::m_bRainEnable);
    stubRain = 0.0f;
    CPostEffects::Update();
    CHECK(!CPostEffects::m_bRainEnable);

    // Radiosity resets stored vertices
    CPostEffects::m_RadiosityPixelsX = 64;
    CPostEffects::m_RadiosityPixelsY = 64;
    calls.clear();
    CPostEffects::Radiosity(220, 2, 1, 35);
    CHECK(TempBufferVerticesStored == 0);
    CHECK(has("Prim4"));

    // ColourFilter: two indexed draws
    calls.clear();
    CPostEffects::ColourFilter({1, 2, 3, 4}, {5, 6, 7, 8});
    CHECK(countOf("Indexed") == 2);

    // HeatHazeFX particles
    calls.clear();
    CPostEffects::HeatHazeFX(1.0f, false);
    CHECK(has("IndexedB720/1080"));

    // Render disabled: early return
    CPostEffects::m_bDisableAllPostEffect = true;
    calls.clear();
    CPostEffects::Render();
    CHECK(calls.empty());
    CPostEffects::m_bDisableAllPostEffect = false;

    // MobileRender reaches contrast output
    calls.clear();
    CPostEffects::MobileRender();
    CHECK(has("Contrast"));

    // Grain / fade are empty
    calls.clear();
    CPostEffects::Grain(64, true);
    CPostEffects::UnderWaterRippleFadeToFX();
    CHECK(calls.empty());

    if (failures == 0)
        std::printf("all post_effects tests passed\n");
    return failures ? 1 : 0;
}
