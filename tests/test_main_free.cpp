// Host tests for the Core/Main.cpp free functions (MainFree,
// reversed, not device-verified). Weak out-of-line stubs first
// for already-reversed symbols, strong inert stubs for the
// not-yet-reversed ones (ledger status at writing). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: sprintf,
// strcpy and tanf are the real ones.

#undef NDEBUG
#include "../source/game/Core/MainFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static std::map<std::string, int> hits;
static std::vector<std::string> callLog;
static void Hit(const char* name) {
    hits[name]++;
    callLog.emplace_back(name);
}
static int Hits(const char* name) {
    auto it = hits.find(name);
    return it == hits.end() ? 0 : it->second;
}

// Controllable stub state.
static int32 ctlBeginUpdate = 1;
static int32 ctlTimeMS = 1000;
static int32 ctlScreenW = 1920;
static int32 ctlScreenH = 1080;
static int32 ctlMaxResW = 1920;
static int32 ctlFadeStatus = 0;
static float ctlHorZ = 100.0f;
static float ctlFontHeight = 10.0f;
static bool ctlWidgetPass = true;
static bool ctlAltTarget = false;
static bool ctlNeedsDownload = false;
static bool ctlPedAlive = true;
static RwImage* ctlGrabImage = nullptr;
static int32 ctlBmpWrite = 1;
static std::map<std::string, int> pluginResult; // default 1
static CPed* ctlPed = nullptr;
static CVector ctlCoors{1.0f, 2.0f, 3.0f};
static float lastPrintX, lastPrintY;
static std::string lastAscii;
static int32 lastClearMode;
static RwRGBA lastClearColour;
static CRect lastRect;
static RwRGBA lastRectColours[4];
static int32 lastAltW, lastAltH;
static std::string lastBmpName;
static float lastFadeDuration;
static int32 lastFadeDir;

#define WSTUB(sig, name)                                           \
    __attribute__((weak)) sig { Hit(name); }
#define WSTUB_R(sig, name, ret)                                    \
    __attribute__((weak)) sig {                                    \
        Hit(name);                                                 \
        return ret;                                                \
    }
#define SSTUB(sig, name)                                           \
    sig { Hit(name); }
#define SSTUB_R(sig, name, ret)                                    \
    sig {                                                          \
        Hit(name);                                                 \
        return ret;                                                \
    }
#define PLUGIN_R(sig, name)                                        \
    sig {                                                          \
        Hit(name);                                                 \
        auto it = pluginResult.find(name);                         \
        return it == pluginResult.end() ? 1 : it->second;          \
    }

// ---- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
__attribute__((weak)) CRGBA::~CRGBA() {}

WSTUB(void CFont::InitPerFrame(), "CFont::InitPerFrame")
WSTUB(void CFont::RenderFontBuffer(), "CFont::RenderFontBuffer")
__attribute__((weak)) void CFont::PrintString(float x, float y,
                                              uint16*) {
    Hit("CFont::PrintString");
    lastPrintX = x;
    lastPrintY = y;
}
WSTUB_R(float CFont::GetHeight(bool), "CFont::GetHeight",
        ctlFontHeight)
WSTUB(void CFont::SetProportional(uint8), "CFont::SetProportional")
WSTUB(void CFont::SetBackground(uint8, uint8), "CFont::SetBackground")
WSTUB(void CFont::SetScale(float), "CFont::SetScale")
WSTUB(void CFont::SetColor(CRGBA), "CFont::SetColor")
WSTUB(void CFont::SetWrapx(float), "CFont::SetWrapx")
WSTUB(void CFont::SetFontStyle(uint8), "CFont::SetFontStyle")
WSTUB(void CFont::SetAlphaFade(float), "CFont::SetAlphaFade")
WSTUB(void CFont::SetDropColor(CRGBA), "CFont::SetDropColor")
WSTUB(void CFont::SetEdge(int8), "CFont::SetEdge")
WSTUB(void CFont::SetBackgroundColor(CRGBA),
      "CFont::SetBackgroundColor")
WSTUB(void CFont::SetJustify(uint8), "CFont::SetJustify")
WSTUB(void CFont::SetOrientation(uint8), "CFont::SetOrientation")

WSTUB(void CSprite2d::InitPerFrame(), "CSprite2d::InitPerFrame")
WSTUB(void CSprite2d::SetRecipNearClip(),
      "CSprite2d::SetRecipNearClip")
__attribute__((weak)) void CSprite2d::DrawRect(CRect const& rect,
                                               CRGBA const& c) {
    Hit("CSprite2d::DrawRect2");
    lastRect = rect;
    std::memcpy(&lastRectColours[0], &c, 4);
}
__attribute__((weak)) void CSprite2d::DrawRect(
    CRect const& rect, CRGBA const& c1, CRGBA const& c2,
    CRGBA const& c3, CRGBA const& c4) {
    Hit("CSprite2d::DrawRect5");
    lastRect = rect;
    std::memcpy(&lastRectColours[0], &c1, 4);
    std::memcpy(&lastRectColours[1], &c2, 4);
    std::memcpy(&lastRectColours[2], &c3, 4);
    std::memcpy(&lastRectColours[3], &c4, 4);
}

WSTUB_R(float CDraw::CalculateAspectRatio(),
        "CDraw::CalculateAspectRatio", 1.777f)
WSTUB(void CTimer::Initialise(), "CTimer::Initialise")
WSTUB(void CTimer::Update(), "CTimer::Update")
WSTUB_R(bool CGame::Initialise(const char*), "CGame::Initialise",
        true)
WSTUB(void CGame::Process(), "CGame::Process")
WSTUB_R(bool CGame::InitialiseOnceBeforeRW(),
        "CGame::InitialiseOnceBeforeRW", true)
WSTUB(void CGame::ShutdownRenderWare(), "CGame::ShutdownRenderWare")
WSTUB(void CGame::FinalShutdown(), "CGame::FinalShutdown")
WSTUB(void CDebug::DebugDisplayTextBuffer(),
      "CDebug::DebugDisplayTextBuffer")
WSTUB(void CPad::UpdatePads(), "CPad::UpdatePads")
alignas(16) static unsigned char padStorage[sizeof(CPad)];
__attribute__((weak)) CPad* CPad::GetPad(int32) {
    Hit("CPad::GetPad");
    return reinterpret_cast<CPad*>(padStorage);
}
WSTUB(void CRenderer::ConstructRenderList(),
      "CRenderer::ConstructRenderList")
WSTUB(void CRenderer::PreRender(), "CRenderer::PreRender")
WSTUB(void CRenderer::RenderRoads(), "CRenderer::RenderRoads")
WSTUB(void CRenderer::RenderEverythingBarRoads(),
      "CRenderer::RenderEverythingBarRoads")
WSTUB(void CRenderer::RenderFadingInEntities(),
      "CRenderer::RenderFadingInEntities")
WSTUB(void CRenderer::RenderFadingInUnderwaterEntities(),
      "CRenderer::RenderFadingInUnderwaterEntities")
WSTUB(void CRenderer::RenderFirstPersonVehicle(),
      "CRenderer::RenderFirstPersonVehicle")
WSTUB(void CWorld::ProcessPedsAfterPreRender(),
      "CWorld::ProcessPedsAfterPreRender")

__attribute__((weak)) void CCamera::Fade(float duration,
                                         int16 direction) {
    Hit("CCamera::Fade");
    lastFadeDuration = duration;
    lastFadeDir = direction;
}
WSTUB(void CCamera::ProcessFade(), "CCamera::ProcessFade")
WSTUB(void CCamera::ProcessMusicFade(), "CCamera::ProcessMusicFade")
WSTUB(void CCamera::SetFadeColour(uint8, uint8, uint8),
      "CCamera::SetFadeColour")
WSTUB_R(int32 CCamera::GetScreenFadeStatus(),
        "CCamera::GetScreenFadeStatus", ctlFadeStatus)
WSTUB(void CCamera::SetMotionBlurAlpha(int32),
      "CCamera::SetMotionBlurAlpha")
WSTUB(void CCamera::RenderMotionBlur(), "CCamera::RenderMotionBlur")
WSTUB(void CCamera::DrawBordersForWideScreen(),
      "CCamera::DrawBordersForWideScreen")
WSTUB(void CMatrix::Update(), "CMatrix::Update")

WSTUB_R(bool CPed::IsAlive() const, "CPed::IsAlive", ctlPedAlive)
WSTUB(void CPlayerPed::DrawTriangleForMouseRecruitPed() const,
      "CPlayerPed::DrawTriangleForMouseRecruitPed")
WSTUB(void CPlayerPed::DisplayTargettingDebug(),
      "CPlayerPed::DisplayTargettingDebug")
WSTUB(void CPlayerPed::HandleTapToTarget(float, float, bool),
      "CPlayerPed::HandleTapToTarget")

WSTUB(void MobileMenu::InitForPause(), "MobileMenu::InitForPause")
WSTUB(void MobileMenu::Render(), "MobileMenu::Render")
WSTUB(void MobileMenu::Update(), "MobileMenu::Update")
WSTUB_R(int32 MobileSettings::GetMaxResWidth(),
        "MobileSettings::GetMaxResWidth", ctlMaxResW)
WSTUB(void CTouchInterface::Update(), "CTouchInterface::Update")
WSTUB(void CTouchInterface::DrawAll(bool), "CTouchInterface::DrawAll")
WSTUB_R(bool CTouchInterface::IsTouched(WidgetIDs, CVector2D*,
                                       int32),
        "CTouchInterface::IsTouched", true)
WSTUB_R(bool CWidgetPlayerInfo::PassesDisplayConditions(),
        "CWidgetPlayerInfo::PassesDisplayConditions", ctlWidgetPass)

WSTUB(void CAudioEngine::Service(), "CAudioEngine::Service")
WSTUB(void CAudioEngine::Restart(), "CAudioEngine::Restart")
WSTUB(void CAudioEngine::DisplayRadioStationName(),
      "CAudioEngine::DisplayRadioStationName")
WSTUB(void COnscreenTimer::ProcessForDisplay(),
      "COnscreenTimer::ProcessForDisplay")
WSTUB(void Fx_c::Render(RwCamera*, uint8), "Fx_c::Render")
WSTUB(void BreakManager_c::Render(uint8), "BreakManager_c::Render")
WSTUB(void CRealTimeShadowManager::Update(),
      "CRealTimeShadowManager::Update")
WSTUB(void CLoadingScreen::SetLoadingBarMsg(const char*,
                                            const char*),
      "CLoadingScreen::SetLoadingBarMsg")
WSTUB(void CLoadingScreen::NewChunkLoaded(),
      "CLoadingScreen::NewChunkLoaded")
WSTUB_R(float CSprite::CalcHorizonCoors(), "CSprite::CalcHorizonCoors",
        ctlHorZ)
WSTUB(void CClouds::Render(), "CClouds::Render")
WSTUB(void CClouds::RenderSkyPolys(), "CClouds::RenderSkyPolys")
WSTUB(void CClouds::RenderBottomFromHeight(),
      "CClouds::RenderBottomFromHeight")
WSTUB(void CCoronas::Render(), "CCoronas::Render")
WSTUB(void CCoronas::RenderReflections(),
      "CCoronas::RenderReflections")
WSTUB(void CCoronas::RenderSunReflection(),
      "CCoronas::RenderSunReflection")
WSTUB(void CShadows::UpdateStaticShadows(),
      "CShadows::UpdateStaticShadows")
WSTUB(void CShadows::RenderStaticShadows(bool),
      "CShadows::RenderStaticShadows")
WSTUB(void CShadows::RenderStoredShadows(bool),
      "CShadows::RenderStoredShadows")
WSTUB(void CMirrors::RenderReflections(),
      "CMirrors::RenderReflections")
WSTUB(void CMirrors::BeforeMainRender(), "CMirrors::BeforeMainRender")
WSTUB(void CMirrors::RenderMirrorBuffer(bool),
      "CMirrors::RenderMirrorBuffer")
WSTUB(void CMirrors::RenderReflBuffer(bool),
      "CMirrors::RenderReflBuffer")
WSTUB(void CWeather::RenderRainStreaks(),
      "CWeather::RenderRainStreaks")
WSTUB(void CWaterLevel::RenderWater(), "CWaterLevel::RenderWater")
WSTUB(void CMovingThings::Render_BeforeClouds(),
      "CMovingThings::Render_BeforeClouds")
WSTUB(void CMovingThings::Render(), "CMovingThings::Render")
WSTUB(void CHeli::Pre_SearchLightCone(), "CHeli::Pre_SearchLightCone")
WSTUB(void CHeli::RenderAllHeliSearchLights(),
      "CHeli::RenderAllHeliSearchLights")
WSTUB(void CHeli::Post_SearchLightCone(),
      "CHeli::Post_SearchLightCone")
WSTUB(void CTheScripts::RenderAllSearchLights(),
      "CTheScripts::RenderAllSearchLights")
WSTUB_R(RwBool CCarFXRenderer::RegisterPlugins(),
        "CCarFXRenderer::RegisterPlugins", 1)
WSTUB(void CCarFXRenderer::PreRenderUpdate(),
      "CCarFXRenderer::PreRenderUpdate")
__attribute__((weak)) PLUGIN_R(RwBool CCustomBuildingRenderer::
                                   PluginAttach(),
                               "CCustomBuildingRenderer::PluginAttach")
__attribute__((weak)) PLUGIN_R(bool CCollisionPlugin::PluginAttach(),
                               "CCollisionPlugin::PluginAttach")
__attribute__((weak)) PLUGIN_R(bool C2dEffect::PluginAttach(),
                               "C2dEffect::PluginAttach")
__attribute__((weak)) PLUGIN_R(bool CTxdStore::PluginAttach(),
                               "CTxdStore::PluginAttach")
__attribute__((weak)) PLUGIN_R(RwBool CVisibilityPlugins::
                                   PluginAttach(),
                               "CVisibilityPlugins::PluginAttach")
WSTUB(void CVisibilityPlugins::SetRenderWareCamera(RwCamera*),
      "CVisibilityPlugins::SetRenderWareCamera")
WSTUB(void CVisibilityPlugins::RenderReallyDrawLastObjects(),
      "CVisibilityPlugins::RenderReallyDrawLastObjects")
WSTUB(void CVisibilityPlugins::RenderWeaponPedsForPC(),
      "CVisibilityPlugins::RenderWeaponPedsForPC")
WSTUB(void CBirds::Render(), "CBirds::Render")
WSTUB(void CGlass::Render(), "CGlass::Render")
WSTUB(void CRopes::Render(), "CRopes::Render")
WSTUB(void CSkidmarks::Render(), "CSkidmarks::Render")
WSTUB(void CWeaponEffects::Render(), "CWeaponEffects::Render")
WSTUB(void CWaterCannons::Render(), "CWaterCannons::Render")
WSTUB(void CVehicleRecording::Render(), "CVehicleRecording::Render")
WSTUB(void CPlantMgr::Render(), "CPlantMgr::Render")
WSTUB(void CPointLights::RenderFogEffect(),
      "CPointLights::RenderFogEffect")
WSTUB(void CPostEffects::MobileRender(), "CPostEffects::MobileRender")
WSTUB(void CHud::Draw(), "CHud::Draw")
WSTUB(void CHud::DrawAfterFade(), "CHud::DrawAfterFade")
WSTUB(void CMessages::Display(uint8), "CMessages::Display")
WSTUB(void CDarkel::DrawMessages(), "CDarkel::DrawMessages")
WSTUB(void CGarages::PrintMessages(), "CGarages::PrintMessages")
WSTUB(void CPopCycle::Display(), "CPopCycle::Display")
WSTUB(void CPickups::RenderPickUpText(), "CPickups::RenderPickUpText")
WSTUB(void CCredits::Render(), "CCredits::Render")
WSTUB(void CCredits::Update(), "CCredits::Update")
WSTUB(void CHID::FlushQueuedText(), "CHID::FlushQueuedText")
WSTUB(void CHID::CheckForInputChange(), "CHID::CheckForInputChange")
__attribute__((weak)) void CSpecialFX_Render() {
    Hit("CSpecialFX::Render");
}
__attribute__((weak)) void CSpecialFX_Render2DFXs() {
    Hit("CSpecialFX::Render2DFXs");
}
__attribute__((weak)) PLUGIN_R(RwBool RpAnimBlendPluginAttach(),
                               "RpAnimBlendPluginAttach")

// ---- strong inert stubs: not yet reversed --------------------
SSTUB_R(RwBool RwRenderStateSet(RwRenderState, void*),
        "RwRenderStateSet", 1)
void RwCameraClear(RwCamera*, RwRGBA* colour, int32 mode) {
    Hit("RwCameraClear");
    lastClearMode = mode;
    lastClearColour = *colour;
}
SSTUB_R(RwCamera* RwCameraBeginUpdate(RwCamera* cam),
        "RwCameraBeginUpdate", ctlBeginUpdate ? cam : nullptr)
SSTUB_R(RwCamera* RwCameraEndUpdate(RwCamera* cam),
        "RwCameraEndUpdate", cam)
SSTUB(void RwCameraSetNearClipPlane(RwCamera*, float),
      "RwCameraSetNearClipPlane")
SSTUB(void RwCameraSetFarClipPlane(RwCamera*, float),
      "RwCameraSetFarClipPlane")
SSTUB_R(RpWorld* RpWorldAddCamera(RpWorld* w, RwCamera*),
        "RpWorldAddCamera", w)
SSTUB_R(RpWorld* RpWorldRemoveCamera(RpWorld* w, RwCamera*),
        "RpWorldRemoveCamera", w)
SSTUB(void RwImageDestroy(RwImage*), "RwImageDestroy")
RwBool RtBMPImageWrite(RwImage*, const char* filename) {
    Hit("RtBMPImageWrite");
    lastBmpName = filename;
    return ctlBmpWrite;
}
RwImage* RsGrabScreenImage(RwCamera*) {
    Hit("RsGrabScreen");
    return ctlGrabImage;
}
PLUGIN_R(RwBool RpWorldPluginAttach(), "RpWorldPluginAttach")
extern "C" PLUGIN_R(RwBool RpSkinPluginAttach(),
                    "RpSkinPluginAttach")
PLUGIN_R(RwBool RtAnimInitialize(), "RtAnimInitialize")
PLUGIN_R(RwBool RpHAnimPluginAttach(), "RpHAnimPluginAttach")
PLUGIN_R(RwBool NodeNamePluginAttach(), "NodeNamePluginAttach")
PLUGIN_R(RwBool RpMatFXPluginAttach(), "RpMatFXPluginAttach")
PLUGIN_R(RwBool RpUVAnimPluginAttach(), "RpUVAnimPluginAttach")
PLUGIN_R(RwBool BreakablePluginAttach(), "BreakablePluginAttach")
PLUGIN_R(RwBool PipelinePluginAttach(), "PipelinePluginAttach")

SSTUB(void CameraSize(RwCamera*, RwRect*, float, float), "CameraSize")
SSTUB(void DefinedState(), "DefinedState")
SSTUB_R(RwBool Initialise3D(void*), "Initialise3D", 1)
void AsciiToGxtChar(const char* ascii, uint16* gxt) {
    Hit("AsciiToGxtChar");
    lastAscii = ascii;
    int i = 0;
    for (; ascii[i]; i++)
        gxt[i] = static_cast<uint8>(ascii[i]);
    gxt[i] = 0;
}
SSTUB(void FlushObrsPrintfs(), "FlushObrsPrintfs")
SSTUB(void SetLightsWithTimeOfDayColour(RpWorld*),
      "SetLightsWithTimeOfDayColour")
SSTUB(void ProcessShaderCache(), "ProcessShaderCache")
SSTUB_R(bool NeedsAmazonDownload(), "NeedsAmazonDownload",
        ctlNeedsDownload)
SSTUB(void SecuromStateDisplay(), "SecuromStateDisplay")
SSTUB_R(CPed* FindPlayerPed(int32), "FindPlayerPed", ctlPed)
SSTUB_R(CVector FindPlayerCoors(int32), "FindPlayerCoors", ctlCoors)

SSTUB_R(int32 OS_TimeMS(), "OS_TimeMS", ctlTimeMS)
SSTUB_R(int32 OS_ScreenGetWidth(), "OS_ScreenGetWidth", ctlScreenW)
SSTUB_R(int32 OS_ScreenGetHeight(), "OS_ScreenGetHeight", ctlScreenH)
SSTUB(void OS_ThreadSleep(int32), "OS_ThreadSleep")

SSTUB(void emu_GammaSet(uint8), "emu_GammaSet")
SSTUB_R(bool emu_IsAltRenderTarget(), "emu_IsAltRenderTarget",
        ctlAltTarget)
SSTUB(void emu_FlushAltRenderTarget(), "emu_FlushAltRenderTarget")
void emu_SetAltRenderTarget(int32 w, int32 h) {
    Hit("emu_SetAltRenderTarget");
    lastAltW = w;
    lastAltH = h;
}
SSTUB(void emu_SetCameraPosition(float*), "emu_SetCameraPosition")
SSTUB(void emu_BindShadowRenderTarget(), "emu_BindShadowRenderTarget")
SSTUB(void emu_ResolveShadowTarget(float), "emu_ResolveShadowTarget")

SSTUB_R(int32 RsCameraBeginUpdate(RwCamera*), "RsCameraBeginUpdate",
        ctlBeginUpdate)
SSTUB_R(int32 RsCameraShowRaster(RwCamera*), "RsCameraShowRaster", 1)
SSTUB_R(int32 RsInitialize(), "RsInitialize", 1)
SSTUB(void RsRwTerminate(), "RsRwTerminate")

// ---- data definitions ----------------------------------------
// Weak for globals owned by already-reversed TUs, strong for
// Main.cpp/shared globals without a reversed owner yet.
#define WDATA(type, name, mangled)                                 \
    alignas(16) extern type name asm(mangled);                                        \
    alignas(16) type name __attribute__((weak));
#define SDATA(type, name, mangled)                                 \
    alignas(16) extern type name asm(mangled);                                        \
    alignas(16) type name;

WDATA(unsigned char, theCameraStorage[sizeof(CCamera)],
      "TheCamera")
WDATA(unsigned char, rsGlobalStorage[sizeof(RsGlobalType)],
      "RsGlobal")
WDATA(unsigned char, gMobileMenuStorage[sizeof(MobileMenu)],
      "gMobileMenu")
WDATA(unsigned char,
      frontEndStorage[sizeof(CMenuManager)], "FrontEndMenuManager")
WDATA(unsigned char, audioEngineStorage[16], "AudioEngine")
WDATA(unsigned char, gFxStorage[16], "g_fx")
WDATA(unsigned char, gBreakManStorage[16], "g_breakMan")
WDATA(unsigned char, gShadowManStorage[16],
      "g_realTimeShadowMan")
WDATA(unsigned char,
      playersStorage[sizeof(CPlayerInfo) * 2], "_ZN6CWorld7PlayersE")
WDATA(unsigned char,
      settingsStorage[sizeof(MobileSettings::Setting) * 37],
      "_ZN14MobileSettings8settingsE")
WDATA(void*, widgetsStorage[256], "_ZN15CTouchInterface10m_pWidgetsE")
WDATA(unsigned char,
      weaponPedsStorage[sizeof(CLinkList<CPed*>)],
      "_ZN18CVisibilityPlugins18ms_weaponPedsForPCE")
WDATA(unsigned char, coloursStorage[sizeof(CColourSet)],
      "_ZN10CTimeCycle16m_CurrentColoursE")
WDATA(unsigned char, onscnTimerStorage[16],
      "_ZN12CUserDisplay10OnscnTimerE")
WDATA(uint8, fadeRedStorage, "_ZN5CDraw7FadeRedE")
WDATA(uint8, fadeGreenStorage, "_ZN5CDraw9FadeGreenE")
WDATA(uint8, fadeBlueStorage, "_ZN5CDraw8FadeBlueE")
WDATA(uint8, fadeValueStorage, "_ZN5CDraw9FadeValueE")
WDATA(float, msFFOVStorage, "_ZN5CDraw7ms_fFOVE")
WDATA(float, msFAspectStorage, "_ZN5CDraw15ms_fAspectRatioE")
WDATA(bool, userPauseStorage, "_ZN6CTimer11m_UserPauseE")
WDATA(bool, codePauseStorage, "_ZN6CTimer11m_CodePauseE")
WDATA(uint32, timeMsStorage, "_ZN6CTimer22m_snTimeInMillisecondsE")
WDATA(float, timeStepStorage, "_ZN6CTimer22ms_fTimeStepNonClippedE")
WDATA(bool, takePhotoStorage, "_ZN7CWeapon13ms_bTakePhotoE")
WDATA(int32, typeOfMirrorStorage, "_ZN8CMirrors12TypeOfMirrorE")
WDATA(bool, renderingReflectionStorage,
      "_ZN8CMirrors20bRenderingReflectionE")
WDATA(float, underWaternessStorage, "_ZN8CWeather14UnderWaternessE")
WDATA(bool, lightningStorage, "_ZN8CWeather14LightningFlashE")
WDATA(int32, heliLightsStorage, "_ZN5CHeli20NumberOfSearchLightsE")
WDATA(uint16, scriptLightsStorage,
      "_ZN11CTheScripts26NumberOfScriptSearchLightsE")
WDATA(int32, numLightsStorage, "_ZN12CPointLights9NumLightsE")
WDATA(bool, loadingActiveStorage, "_ZN14CLoadingScreen9m_bActiveE")
WDATA(bool, debugTargettingStorage,
      "_ZN10CPlayerPed16bDebugTargettingE")
WDATA(bool, debugTapStorage, "_ZN10CPlayerPed17bDebugTapToTargetE")

SDATA(unsigned char, sceneStorage[sizeof(SceneGlobals)],
      "Scene")
SDATA(RwRGBA, gColourTopStorage, "gColourTop")
SDATA(RwRGBA, gColourBottomStorage, "gColourBottom")
SDATA(float, gHorZStorage, "gHorZ")
SDATA(int32, curMSStorage, "curMS")
SDATA(int32, msCollectedStorage[40], "msCollected")
SDATA(int32, extraOffsetStorage, "extraOffset")
SDATA(const char*, versionStringStorage, "versionString")
SDATA(bool, pumpHackStorage, "pumpHack")
SDATA(bool, bPendingPauseStorage, "bPendingPause")
SDATA(int32, rwInitializedStorage, "RwInitialized")
SDATA(bool, justLoadedStorage, "JustLoadedDontFadeInYet")
SDATA(bool, stillToFadeStorage, "StillToFadeOut")
SDATA(uint32, timeStartedStorage, "TimeStartedCountingForFade")
SDATA(uint32, timeToStayStorage, "TimeToStayFadedBeforeFadeOut")

// ---- test scaffolding ----------------------------------------
alignas(16) static unsigned char camStorage[0x200];
alignas(16) static unsigned char tileCamStorage[0x200];
alignas(16) static unsigned char pedStorage[0x100];
alignas(16) static unsigned char widgetStorage[0x40];

static RwCamera* FakeCam() {
    return reinterpret_cast<RwCamera*>(camStorage);
}
static float& CamFloat(unsigned char* base, int off) {
    return *reinterpret_cast<float*>(base + off);
}

static void Reset() {
    hits.clear();
    callLog.clear();
    pluginResult.clear();
    ctlBeginUpdate = 1;
    ctlTimeMS = 1000;
    ctlScreenW = 1920;
    ctlScreenH = 1080;
    ctlMaxResW = 1920;
    ctlFadeStatus = 0;
    ctlHorZ = 100.0f;
    ctlFontHeight = 10.0f;
    ctlWidgetPass = true;
    ctlAltTarget = false;
    ctlNeedsDownload = false;
    ctlPedAlive = true;
    ctlGrabImage = nullptr;
    ctlBmpWrite = 1;
    ctlPed = nullptr;
    lastAscii.clear();
    std::memset(camStorage, 0, sizeof(camStorage));
    std::memset(tileCamStorage, 0, sizeof(tileCamStorage));
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(padStorage, 0, sizeof(padStorage));
    std::memset(theCameraStorage, 0, sizeof(theCameraStorage));
    std::memset(rsGlobalStorage, 0, sizeof(rsGlobalStorage));
    std::memset(gMobileMenuStorage, 0, sizeof(gMobileMenuStorage));
    std::memset(frontEndStorage, 0, sizeof(frontEndStorage));
    std::memset(playersStorage, 0, sizeof(playersStorage));
    std::memset(settingsStorage, 0, sizeof(settingsStorage));
    std::memset(widgetsStorage, 0, sizeof(widgetsStorage));
    std::memset(coloursStorage, 0, sizeof(coloursStorage));
    std::memset(sceneStorage, 0, sizeof(sceneStorage));
    std::memset(msCollectedStorage, 0, sizeof(msCollectedStorage));
    RsGlobal.maximumWidth = 1920;
    RsGlobal.maximumHeight = 1080;
    Scene.camera = FakeCam();
    Scene.world = reinterpret_cast<RpWorld*>(tileCamStorage);
    CamFloat(camStorage, 0xA8) = 0.1f;  // near
    CamFloat(camStorage, 0xAC) = 100.0f; // far
    CamFloat(tileCamStorage, 0xA8) = 0.1f;
    CamFloat(tileCamStorage, 0xAC) = 100.0f;
    CDraw_ms_fFOV = 70.0f;
    CDraw_ms_fAspectRatio = 1.777f;
    CDraw::FadeValue = 0;
    CTimer::m_UserPause = false;
    CTimer::m_CodePause = false;
    CTimer::m_snTimeInMilliseconds = 10000;
    CTimer::ms_fTimeStepNonClipped = 1.0f;
    CMirrors::TypeOfMirror = 0;
    CMirrors::bRenderingReflection = false;
    CWeather::UnderWaterness = 0.0f;
    CWeather::LightningFlash = false;
    CHeli::NumberOfSearchLights = 0;
    CTheScripts::NumberOfScriptSearchLights = 0;
    CLoadingScreen::m_bActive = false;
    CPlayerPed::bDebugTargetting = false;
    CPlayerPed::bDebugTapToTarget = false;
    pumpHack = false;
    bPendingPause = false;
    RwInitialized = 1;
    JustLoadedDontFadeInYet = false;
    StillToFadeOut = false;
    curMS = 0;
    extraOffset = 0;
    versionString = "1.0-test";
    auto& list = CVisibilityPlugins::ms_weaponPedsForPC;
    list.m_firstLink.m_pNext = &list.m_lastLink;
    list.m_lastLink.m_pPrev = &list.m_firstLink;
    list.m_firstFreeLink.m_pNext = &list.m_lastFreeLink;
    list.m_lastFreeLink.m_pPrev = &list.m_firstFreeLink;
    list.m_pStore = nullptr;
}

static CPed* FakePed(float z) {
    auto* ped = reinterpret_cast<CEntity*>(pedStorage);
    ped->m_pMat = nullptr;
    ped->m_transform.m_translate = CVector(0.0f, 0.0f, z);
    ctlPed = reinterpret_cast<CPed*>(pedStorage);
    return ctlPed;
}

int main() {
    // Diag_GetFPS / DisplayFPS ring math.
    Reset();
    curMS = 41;
    msCollected[0] = 3900; // (41-1)%40 = 0 latest
    msCollected[1] = 0;    // 41%40 = 1 oldest
    CHECK_F(Diag_GetFPS(), 10.0f);
    Reset();
    curMS = 39;
    ctlTimeMS = 3900;
    DisplayFPS();
    CHECK(curMS == 40);
    CHECK(msCollected[39] == 3900);
    CHECK(lastAscii.rfind("FPS: ", 0) == 0);
    CHECK_F(lastPrintX, 1920.0f / 640.0f * 4.0f);
    CHECK_F(lastPrintY, 1080.0f / 448.0f * 200.0f);

    // RwGrabScreen paths; TakeJPegPhoto ignores the camera.
    Reset();
    char name[] = "shot.bmp";
    CHECK(RwGrabScreen(FakeCam(), name) == 0);
    CHECK(Hits("RtBMPImageWrite") == 0);
    ctlGrabImage = reinterpret_cast<RwImage*>(tileCamStorage);
    CHECK(RwGrabScreen(FakeCam(), name) == 1);
    CHECK(lastBmpName == "shot.bmp");
    CHECK(Hits("RwImageDestroy") == 1);
    ctlBmpWrite = 0;
    CHECK(RwGrabScreen(FakeCam(), name) == 0);
    CWeapon::ms_bTakePhoto = true;
    CHECK(TakeJPegPhoto(nullptr) == true);
    CWeapon::ms_bTakePhoto = false;
    CHECK(TakeJPegPhoto(FakeCam()) == false);

    // DoRWStuffStartOfFrame: alpha gate + begin-update failure.
    Reset();
    CHECK(DoRWStuffStartOfFrame(10, 20, 30, 40, 50, 60, 0));
    CHECK(lastClearMode == 2);
    CHECK(lastClearColour.r == 10 && lastClearColour.a == 0);
    CHECK(Hits("CSprite2d::DrawRect5") == 0);
    CHECK(DoRWStuffStartOfFrame(10, 20, 30, 40, 50, 60, 200));
    CHECK(Hits("CSprite2d::DrawRect5") == 1);
    CHECK(lastRectColours[0].r == 40 && lastRectColours[2].r == 10);
    CHECK_F(lastRect.top, 1080.0f);
    CHECK_F(lastRect.right, 1920.0f);
    ctlBeginUpdate = 0;
    CHECK(!DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255));

    // Horizon clear modes.
    Reset();
    CTimeCycle::m_CurrentColours.m_nSkyTopRed = 300; // low byte 44
    FakePed(600.0f);
    CHECK(DoRWStuffStartOfFrame_Horizon(1, 2, 3, 4, 5, 6, 7));
    CHECK(lastClearMode == 3);
    CHECK(lastClearColour.r == 44 && lastClearColour.a == 255);
    Reset();
    FakePed(10.0f);
    TheCamera.m_transform.m_translate = CVector(0, 0, 50.0f);
    CHECK(DoRWStuffStartOfFrame_Horizon(0, 0, 0, 0, 0, 0, 0));
    CHECK(lastClearMode == 2);
    ctlPedAlive = false;
    CHECK(DoRWStuffStartOfFrame_Horizon(0, 0, 0, 0, 0, 0, 0));
    CHECK(lastClearMode == 3);
    Reset(); // no ped, camera at z=0 < 0.1
    CHECK(DoRWStuffStartOfFrame_Horizon(0, 0, 0, 0, 0, 0, 0));
    CHECK(lastClearMode == 3);
    ctlBeginUpdate = 0;
    CHECK(!DoRWStuffStartOfFrame_Horizon(0, 0, 0, 0, 0, 0, 0));

    // DoFade: pause gate, just-loaded, still-to-fade timing,
    // splash colour quirk.
    Reset();
    CTimer::m_UserPause = true;
    JustLoadedDontFadeInYet = true;
    DoFade();
    CHECK(JustLoadedDontFadeInYet);
    CTimer::m_UserPause = false;
    DoFade();
    CHECK(!JustLoadedDontFadeInYet);
    CHECK(TimeStartedCountingForFade == 10000);
    StillToFadeOut = true;
    TimeStartedCountingForFade = 9000;
    TimeToStayFadedBeforeFadeOut = 2000;
    DoFade(); // elapsed 1000 <= 2000: hold black
    CHECK(StillToFadeOut);
    CHECK_F(lastFadeDuration, 0.0f);
    CHECK(lastFadeDir == 0);
    TimeToStayFadedBeforeFadeOut = 500;
    DoFade(); // elapsed > stay: fade in
    CHECK(!StillToFadeOut);
    CHECK_F(lastFadeDuration, 3.0f);
    CHECK(lastFadeDir == 1);
    CHECK(Hits("CCamera::ProcessMusicFade") == 1);
    CDraw::FadeValue = 128;
    CDraw::FadeRed = 10;
    CDraw::FadeGreen = 20;
    CDraw::FadeBlue = 30;
    DoFade();
    CHECK(lastRectColours[0].r == 10 && lastRectColours[0].a == 128);
    CHECK_F(lastRect.left, -5.0f);
    CHECK_F(lastRect.right, 1925.0f);
    TheCamera.m_FadeTargetIsSplashScreen = true;
    DoFade();
    CHECK(lastRectColours[0].r == 0 && lastRectColours[0].a == 0);

    // DoRWStuffEndOfFrame / empty functions.
    Reset();
    DoRWStuffEndOfFrame(true);
    CHECK(Hits("RsCameraShowRaster") == 0);
    DoRWStuffEndOfFrame(false);
    CHECK(Hits("RsCameraShowRaster") == 1);
    CreateIdleThread();
    PrintMetrics();
    PrintRwUsageInfo();
    MemoryCardVersionCheck();
    RenderDebugShit();

    // PluginAttach short-circuit.
    Reset();
    CHECK(PluginAttach());
    CHECK(Hits("PipelinePluginAttach") == 1);
    Reset();
    pluginResult["CTxdStore::PluginAttach"] = 0;
    CHECK(!PluginAttach());
    CHECK(Hits("RpMatFXPluginAttach") == 0);
    Reset();
    pluginResult["PipelinePluginAttach"] = 0;
    CHECK(!PluginAttach());

    // Splash screens / loading / TheGame / InitialiseGame.
    CHECK(GetLevelSplashScreen(0) == nullptr);
    CHECK(std::strcmp(GetLevelSplashScreen(1), "splash1") == 0);
    CHECK(std::strcmp(GetLevelSplashScreen(3), "splash3") == 0);
    Reset();
    LoadingScreen(nullptr, "b", "c");
    CHECK(Hits("CLoadingScreen::SetLoadingBarMsg") == 0);
    CHECK(Hits("CLoadingScreen::NewChunkLoaded") == 1);
    LoadingScreen("a", "b", "c");
    CHECK(Hits("CLoadingScreen::SetLoadingBarMsg") == 1);
    Reset();
    TheGame();
    CHECK(Hits("CTimer::Initialise") == 1);
    CHECK(Hits("CGame::Initialise") == 1);
    Reset();
    gMobileMenu.WantsToLoad = true;
    InitialiseGame();
    CHECK(gMobileMenu.m_WantsToRestartGame == 1);
    CHECK(Hits("ProcessShaderCache") == 1);

    // RenderScene branches.
    Reset();
    RenderScene(true);
    CHECK(Hits("emu_SetCameraPosition") == 1);
    CHECK(Hits("CClouds::Render") == 1);
    CHECK(Hits("CWaterLevel::RenderWater") == 1); // underwaterness 0
    CHECK(Hits("CRenderer::RenderFadingInEntities") == 1);
    Reset();
    CMirrors::TypeOfMirror = 3;
    MobileSettings::settings[7].value = 0;
    RenderScene(false);
    CHECK(Hits("CClouds::Render") == 0);
    CHECK(Hits("CRenderer::RenderFadingInEntities") == 0);
    MobileSettings::settings[7].value = 3;
    RenderScene(false);
    CHECK(Hits("CRenderer::RenderFadingInEntities") == 1);
    Reset();
    CWeather::UnderWaterness = 0.5f;
    RenderScene(false);
    CHECK(Hits("CWaterLevel::RenderWater") == 1); // late pass only
    Reset();
    MobileSettings::settings[5].value = 2;
    CTimeCycle::m_CurrentColours.m_nShadowStrength = 255;
    RenderScene(false);
    CHECK(Hits("emu_BindShadowRenderTarget") == 1);
    CHECK(Hits("emu_ResolveShadowTarget") == 1);
    CMirrors::bRenderingReflection = true;
    RenderScene(false);
    CHECK(Hits("emu_BindShadowRenderTarget") == 1); // unchanged

    // RenderEffects gates.
    Reset();
    MobileSettings::settings[0].value = 0;
    FakePed(0.0f);
    RenderEffects();
    CHECK(Hits("CBirds::Render") == 0);
    CHECK(Hits("CSkidmarks::Render") == 0);
    CHECK(Hits("CPlayerPed::DrawTriangleForMouseRecruitPed") == 1);
    MobileSettings::settings[0].value = 2;
    reinterpret_cast<CPad*>(padStorage)->DisablePlayerControls = 1;
    RenderEffects();
    CHECK(Hits("CBirds::Render") == 1);
    CHECK(Hits("CSkidmarks::Render") == 1);
    CHECK(Hits("CPlayerPed::DrawTriangleForMouseRecruitPed") == 1);

    // Render2dStuff / RenderMenus / AfterFade.
    Reset();
    ctlAltTarget = true;
    TheCamera.m_WideScreenOn = true;
    CPlayerPed::bDebugTargetting = true;
    FakePed(0.0f);
    Render2dStuff();
    CHECK(Hits("emu_FlushAltRenderTarget") == 1);
    CHECK(Hits("CCamera::DrawBordersForWideScreen") == 1);
    CHECK(Hits("CPlayerPed::DisplayTargettingDebug") == 1);
    Reset();
    RenderMenus();
    CHECK(Hits("MobileMenu::Render") == 0);
    gMobileMenu.pendingScreen = widgetStorage;
    RenderMenus();
    CHECK(Hits("MobileMenu::Render") == 1);
    Reset();
    Render2dStuffAfterFade();
    CHECK(Hits("CHud::DrawAfterFade") == 1);
    CHECK(Hits("CCredits::Render") == 1);

    // TemporaryFPSVisualization: displayFrameRate starts false.
    Reset();
    CWorld::Players[0].pPed = FakePed(0.0f);
    TemporaryFPSVisualization();
    CHECK(Hits("CFont::PrintString") == 0);
    ToggleDebugFPS(); // on
    TemporaryFPSVisualization();
    CHECK(Hits("CFont::PrintString") == 3);
    CHECK(lastAscii == "Version: 1.0-test");
    ToggleDebugFPS(); // off again
    TemporaryFPSVisualization();
    CHECK(Hits("CFont::PrintString") == 3);

    // NewTileRendererCB horizon branches + camera swap.
    Reset();
    ctlHorZ = -5.0f;
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 11;
    RwCamera* tile = reinterpret_cast<RwCamera*>(tileCamStorage);
    CHECK(NewTileRendererCB(tile, 0, 0, nullptr) == tile);
    CHECK(Scene.camera == FakeCam());
    CHECK_F(gHorZ, -5.0f);
    CHECK(gColourTop.r == 11 && gColourBottom.r == 11);
    CHECK_F(lastRect.top, 1080.0f);
    Reset();
    ctlHorZ = 2000.0f;
    NewTileRendererCB(tile, 0, 0, nullptr);
    CHECK_F(lastRect.top, 2000.0f);
    Reset();
    ctlHorZ = 500.0f;
    NewTileRendererCB(tile, 0, 1, nullptr);
    CHECK_F(lastRect.top, 504.0f);
    CHECK_F(lastRect.bottom, -1080.0f); // type==1 quirk
    CHECK(Hits("CShadows::RenderStaticShadows") == 2);
    CHECK(Hits("CShadows::RenderStoredShadows") == 2);

    // Idle: null param early return; alt sizing; menu path.
    Reset();
    Idle(nullptr, false);
    CHECK(Hits("CTouchInterface::Update") == 0);
    CHECK(Hits("CGame::Process") == 1);
    Reset();
    MobileSettings::settings[1].value = 50;
    ctlMaxResW = 2560;
    Idle(reinterpret_cast<void*>(1), false);
    // 640 + (2560-640)*50/100 = 1600; height 1080*1600/1920=900
    CHECK(lastAltW == 1600);
    CHECK(lastAltH == 900);
    CHECK(Hits("CRenderer::ConstructRenderList") == 1);
    CHECK(Hits("CCredits::Render") == 2); // double-render quirk
    Reset();
    gMobileMenu.screenStackNumEntries = 1;
    Idle(reinterpret_cast<void*>(1), true);
    CHECK(lastAltW == 0 && lastAltH == 0);
    CHECK(Hits("CRenderer::ConstructRenderList") == 0);
    CHECK(Hits("MobileMenu::Render") == 1);
    CHECK(Hits("CCredits::Render") == 1);
    Reset();
    bPendingPause = true;
    pumpHack = true;
    Idle(reinterpret_cast<void*>(1), false);
    CHECK(Hits("MobileMenu::InitForPause") == 1);
    CHECK(!bPendingPause);
    CHECK(Hits("CTimer::Update") == 0);
    CHECK(Hits("CGame::Process") == 0);

    // Pump_SwapBuffers gates.
    Reset();
    Pump_SwapBuffers();
    CHECK(Hits("CGame::Process") == 0);
    CDraw::FadeValue = 10;
    Pump_SwapBuffers();
    CHECK(Hits("emu_SetAltRenderTarget") == 1);
    CHECK(!pumpHack);

    // FrontendIdle quit gate + sleep.
    Reset();
    RsGlobal.quit = 1;
    FrontendIdle();
    CHECK(Hits("OS_ThreadSleep") == 0);
    RsGlobal.quit = 0;
    FrontendIdle();
    CHECK(Hits("OS_ThreadSleep") == 1);
    CHECK(Hits("MobileMenu::Render") == 1);
    CHECK(Hits("CFont::RenderFontBuffer") == 2); // quirk

    // AppEventHandler dispatch (DWARF event values).
    Reset();
    CHECK(AppEventHandler(static_cast<RsEvent>(0), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(Hits("CameraSize") == 1);
    CHECK(AppEventHandler(static_cast<RsEvent>(9), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(Hits("RpWorldPluginAttach") == 1);
    CHECK(AppEventHandler(static_cast<RsEvent>(21), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(AppEventHandler(static_cast<RsEvent>(22), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(Hits("RsRwTerminate") == 1);
    CHECK(AppEventHandler(static_cast<RsEvent>(24), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(AppEventHandler(static_cast<RsEvent>(25), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(AppEventHandler(static_cast<RsEvent>(27), nullptr) ==
          rsEVENTPROCESSED);
    CHECK(Hits("OS_ThreadSleep") == 1); // FrontendIdle ran
    CHECK(AppEventHandler(static_cast<RsEvent>(3), nullptr) ==
          rsEVENTNOTPROCESSED);
    CHECK(AppEventHandler(static_cast<RsEvent>(100), nullptr) ==
          rsEVENTNOTPROCESSED);
    // firstFrame: first rsIDLE does not swap (noSwap=true),
    // the next one does; any other event re-arms firstFrame.
    Reset();
    AppEventHandler(static_cast<RsEvent>(26),
                    reinterpret_cast<void*>(1));
    CHECK(Hits("RsCameraShowRaster") == 0);
    AppEventHandler(static_cast<RsEvent>(26),
                    reinterpret_cast<void*>(1));
    CHECK(Hits("RsCameraShowRaster") >= 1);
    int rasterAfterSecond = Hits("RsCameraShowRaster");
    AppEventHandler(static_cast<RsEvent>(3), nullptr); // clears
    AppEventHandler(static_cast<RsEvent>(26),
                    reinterpret_cast<void*>(1));
    CHECK(Hits("RsCameraShowRaster") == rasterAfterSecond);

    if (failures == 0)
        std::printf("test_main_free: all checks passed\n");
    return failures ? 1 : 0;
}
