// MainFree — reimplemented from the arm64 disassembly of the
// locked target (0x4D7954..0x4D9530). Reversed, NOT verified on
// device. Quirks are preserved and marked; see MainFree.h for
// the external-declaration and conflict notes.

#include "MainFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
int32 curMS asm("curMS");             // 0xBC2870 .bss
int32 msCollected[40] asm("msCollected"); // 0xBC27D0 .bss 160 B

namespace {

// File-local statics of the original TU (TERAMATI symbols
// _ZL16displayFrameRate, _ZZ25TemporaryFPSVisualizationvE*,
// _ZZ15AppEventHandler7RsEventPvE10firstFrame,
// _ZZ20GetLevelSplashScreeniE13splashScreens).
bool displayFrameRate;

bool MenuActive() {
    return gMobileMenu.screenStackNumEntries != 0 ||
           gMobileMenu.pendingScreen != nullptr;
}

// CPlaceable position inline the original open-codes: matrix
// translation when allocated, else the simple transform.
const CVector& PlaceablePos(const CPlaceable& p) {
    return p.m_pMat ? *reinterpret_cast<const CVector*>(&p.m_pMat->tx)
                    : p.m_transform.m_translate;
}

// RwCamera near/far/fog planes at +0xA8/+0xAC/+0xB0 (TERAMATI
// accesses; RwCamera layout is RenderWare scope, reached by
// byte offset like Skeleton.cpp does).
float& CamNear(RwCamera* c) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8*>(c) + 0xA8);
}
float& CamFar(RwCamera* c) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8*>(c) + 0xAC);
}
float& CamFog(RwCamera* c) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8*>(c) + 0xB0);
}

void RenderState(int32 state, int32 value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(
                         static_cast<uintptr_t>(
                             static_cast<uint32>(value))));
}

// tan(CDraw_ms_fFOV * pi/360) camera-size idiom repeated in
// this TU (constant TERAMATI from .rodata).
float TanHalfFov() {
    return std::tan(CDraw_ms_fFOV * 0.008726646192371845f);
}

void SizeSceneCamera() {
    CameraSize(Scene.camera, nullptr, TanHalfFov(),
               CDraw_ms_fAspectRatio);
    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
}

} // namespace

// 0x4D7954 (Main.cpp:372). Plain byte toggle of the file-local.
void ToggleDebugFPS() {
    displayFrameRate = !displayFrameRate;
}

// 0x4D7968 (Main.cpp:980). 39 frames over the ring delta:
// 39000 / (msCollected[(curMS-1)%40] - msCollected[curMS%40]).
// The modulo is unsigned in the original (magic-number udiv
// shape, TERAMATI), and a zero delta yields inf, unchecked.
float Diag_GetFPS() {
    int32 latest = msCollected[static_cast<uint32>(curMS - 1) % 40];
    int32 oldest = msCollected[static_cast<uint32>(curMS) % 40];
    return 39000.0f / static_cast<float>(latest - oldest);
}

// 0x4D79C4 (Main.cpp:986). Records this frame's time into the
// ring, then draws "FPS: %.2f" with the same 39-frame delta.
// Buffer sizes INFERENSI from the stack frame (char[208] at
// sp+0x1A0, uint16[200] at sp+0x10).
void DisplayFPS() {
    int32 now = OS_TimeMS();
    int32 cur = curMS;
    curMS = cur + 1;
    msCollected[static_cast<uint32>(cur) % 40] = now;

    CFont::SetBackground(0, 0);
    CFont::SetBackgroundColor(CRGBA(0, 0, 0, 128));
    CFont::SetScale(1.12f);
    CFont::SetOrientation(1);
    CFont::SetJustify(0);
    CFont::SetWrapx(640.0f);
    CFont::SetProportional(0);
    CFont::SetFontStyle(1);
    CFont::SetEdge(0);
    CFont::SetColor(CRGBA(255, 255, 255, 255));

    char buf[208];
    int32 latest = msCollected[static_cast<uint32>(curMS - 1) % 40];
    int32 oldest = msCollected[static_cast<uint32>(curMS) % 40];
    std::sprintf(buf, "FPS: %.2f",
                 static_cast<double>(39000.0f /
                                     static_cast<float>(latest -
                                                        oldest)));
    uint16 gxt[200];
    AsciiToGxtChar(buf, gxt);
    CFont::PrintString(
        static_cast<float>(RsGlobal.maximumWidth) / 640.0f * 4.0f,
        static_cast<float>(RsGlobal.maximumHeight) / 448.0f * 200.0f,
        gxt);
}

// 0x4D7B84 (Main.cpp:1022). Single self-branch: spins forever,
// param unused (TERAMATI). Never called by this TU.
void IdleThread(void*) {
    for (;;) {
    }
}

// 0x4D7B88 (Main.cpp:1027). Empty.
void CreateIdleThread() {}

// 0x4D7B8C (Main.cpp:1049). Grab, copy the filename through a
// 264-byte stack buffer (INFERENSI size from the frame; strcpy
// unchecked, as the original), write BMP, destroy the image.
// Returns whether the write succeeded; 0 when the grab failed.
RwBool RwGrabScreen(RwCamera* camera, char* filename) {
    RwImage* image = RsGrabScreenImage(camera);
    if (!image)
        return 0;
    char buf[264];
    std::strcpy(buf, filename);
    RwBool ok = RtBMPImageWrite(image, buf) != 0;
    RwImageDestroy(image);
    return ok;
}

// 0x4D7C18 (Main.cpp:1077). Quirk: the camera argument is
// ignored entirely; this just returns the weapon photo flag.
bool TakeJPegPhoto(RwCamera*) {
    return CWeapon::ms_bTakePhoto;
}

// 0x4D7C28 (Main.cpp:1099). Two clear colours are built from
// the shorts (low bytes only): (r1,g1,b1,a) clears the camera,
// (r2,g2,b2,a) is the gradient colour. When a != 0 a full
// screen gradient rect is drawn after begin-update. Returns
// false when RsCameraBeginUpdate fails (its 0 is returned
// as-is), true otherwise.
bool DoRWStuffStartOfFrame(int16 r1, int16 g1, int16 b1, int16 r2,
                           int16 g2, int16 b2, int16 a) {
    CDraw::CalculateAspectRatio();
    CFont::SetAlphaFade(255.0f);
    // Built byte-wise on the stack in the original (no ctor).
    RwRGBA clear{static_cast<uint8>(r1), static_cast<uint8>(g1),
                 static_cast<uint8>(b1), static_cast<uint8>(a)};
    RwRGBA grad{static_cast<uint8>(r2), static_cast<uint8>(g2),
                static_cast<uint8>(b2), static_cast<uint8>(a)};
    SizeSceneCamera();
    RwCameraClear(Scene.camera, &clear, 2);
    if (!RsCameraBeginUpdate(Scene.camera))
        return false;
    CSprite2d::InitPerFrame();
    if (a != 0) {
        CRect rect(0.0f, static_cast<float>(RsGlobal.maximumHeight),
                   static_cast<float>(RsGlobal.maximumWidth), 0.0f);
        CSprite2d::DrawRect(rect,
                            reinterpret_cast<CRGBA&>(grad),
                            reinterpret_cast<CRGBA&>(grad),
                            reinterpret_cast<CRGBA&>(clear),
                            reinterpret_cast<CRGBA&>(clear));
    }
    return true;
}

// 0x4D7D54 (Main.cpp:1164). All seven shorts are ignored
// (TERAMATI; Idle calls it with leftover registers). Clear mode
// is 3 (colour+depth... mode value TERAMATI) when the player is
// above z=500, the camera below z=0.1, or the player is dead;
// 2 otherwise. Note the tan is computed BEFORE
// CalculateAspectRatio here, the reverse of
// DoRWStuffStartOfFrame (quirk preserved).
bool DoRWStuffStartOfFrame_Horizon(int16, int16, int16, int16,
                                   int16, int16, int16) {
    float tanHalf = TanHalfFov();
    CDraw::CalculateAspectRatio();
    CameraSize(Scene.camera, nullptr, tanHalf,
               CDraw_ms_fAspectRatio);
    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);

    CPed* ped = FindPlayerPed(-1);
    int32 clearMode;
    if (ped && ped->GetPosition().z > 500.0f) {
        clearMode = 3;
    } else if (PlaceablePos(TheCamera).z < 0.1f) {
        clearMode = 3;
    } else if (ped && !ped->IsAlive()) {
        clearMode = 3;
    } else {
        clearMode = 2;
    }

    const CColourSet& colours = CTimeCycle::m_CurrentColours;
    CRGBA sky(static_cast<uint8>(colours.m_nSkyTopRed),
              static_cast<uint8>(colours.m_nSkyTopGreen),
              static_cast<uint8>(colours.m_nSkyTopBlue), 255);
    RwCameraClear(Scene.camera, reinterpret_cast<RwRGBA*>(&sky),
                  clearMode);
    if (!RsCameraBeginUpdate(Scene.camera))
        return false;
    DefinedState();
    TheCamera.m_viewMatrix.Update();
    CClouds::RenderSkyPolys();
    return true;
}

// 0x4D7E98 (Main.cpp:1219). Fade state machine plus the
// full-screen fade rect. Quirk: when the fade target is the
// splash screen (m_FadeTargetIsSplashScreen) the rect colour
// is all-zero INCLUDING alpha, not FadeValue (TERAMATI: the
// alpha register is zeroed with the rest).
void DoFade() {
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    if (JustLoadedDontFadeInYet) {
        JustLoadedDontFadeInYet = false;
        TimeStartedCountingForFade = CTimer::m_snTimeInMilliseconds;
    }
    if (StillToFadeOut) {
        uint32 elapsed = CTimer::m_snTimeInMilliseconds -
                         TimeStartedCountingForFade;
        if (elapsed > TimeToStayFadedBeforeFadeOut) {
            StillToFadeOut = false;
            TheCamera.Fade(3.0f, 1);
            TheCamera.ProcessFade();
            TheCamera.ProcessMusicFade();
        } else {
            TheCamera.SetFadeColour(0, 0, 0);
            TheCamera.Fade(0.0f, 0);
            TheCamera.ProcessFade();
        }
    }
    if (CDraw::FadeValue) {
        RwRGBA colour;
        if (TheCamera.m_FadeTargetIsSplashScreen) {
            colour.r = colour.g = colour.b = colour.a = 0;
        } else {
            colour.r = CDraw::FadeRed;
            colour.g = CDraw::FadeGreen;
            colour.b = CDraw::FadeBlue;
            colour.a = CDraw::FadeValue;
        }
        CRect rect(-5.0f, -5.0f,
                   static_cast<float>(RsGlobal.maximumWidth + 5),
                   static_cast<float>(RsGlobal.maximumHeight + 5));
        CSprite2d::DrawRect(rect,
                            reinterpret_cast<CRGBA&>(colour));
    }
}

// 0x4D8054 (Main.cpp:1312). Empty.
void PrintMetrics() {}

// 0x4D8058 (Main.cpp:1404).
void DoRWStuffEndOfFrame(bool noSwap) {
    CDebug::DebugDisplayTextBuffer();
    FlushObrsPrintfs();
    RwCameraEndUpdate(Scene.camera);
    if (!noSwap)
        RsCameraShowRaster(Scene.camera);
}

// 0x4D80A0 (Main.cpp:1404-ish; decl 2DEffect.h:448 in DWARF).
// Short-circuit chain: first failure returns false at once.
// CTxdStore/CCollisionPlugin/C2dEffect return bool (tbz in the
// original), the rest RwBool (cbz) — TERAMATI.
bool PluginAttach() {
    if (!RpWorldPluginAttach())
        return false;
    if (!RpSkinPluginAttach())
        return false;
    if (!RtAnimInitialize())
        return false;
    if (!RpHAnimPluginAttach())
        return false;
    if (!NodeNamePluginAttach())
        return false;
    if (!CVisibilityPlugins::PluginAttach())
        return false;
    if (!RpAnimBlendPluginAttach())
        return false;
    if (!CTxdStore::PluginAttach())
        return false;
    if (!RpMatFXPluginAttach())
        return false;
    if (!RpUVAnimPluginAttach())
        return false;
    if (!CCustomBuildingRenderer::PluginAttach())
        return false;
    if (!CCarFXRenderer::RegisterPlugins())
        return false;
    if (!BreakablePluginAttach())
        return false;
    if (!CCollisionPlugin::PluginAttach())
        return false;
    if (!C2dEffect::PluginAttach())
        return false;
    return PipelinePluginAttach() != 0;
}

// 0x4D8158 (Main.cpp:1845). Tile/mirror render callback: swaps
// Scene.camera for the tile camera, draws the sky gradient
// rect from the horizon height, renders the world, restores
// Scene.camera and returns the tile camera. The first int and
// the void* are unused; type==1 flips the gradient rect bottom
// to -height (quirk). RsCameraBeginUpdate's result is ignored
// (TERAMATI). The gradient top is clamped by the screen WIDTH,
// not height (quirk, fminnm against maximumWidth).
RwCamera* NewTileRendererCB(RwCamera* camera, int32, int32 type,
                            void*) {
    RwCamera* oldCamera = Scene.camera;
    Scene.camera = camera;
    CDraw::CalculateAspectRatio();
    RpWorldAddCamera(Scene.world, Scene.camera);
    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
    RwCameraClear(Scene.camera, &gColourTop, 2);
    RsCameraBeginUpdate(Scene.camera);

    const CColourSet& colours = CTimeCycle::m_CurrentColours;
    float horZ = CSprite::CalcHorizonCoors();
    gHorZ = horZ;
    float width = static_cast<float>(RsGlobal.maximumWidth);
    float height = static_cast<float>(RsGlobal.maximumHeight);
    auto setTop = [&](bool bottom) {
        gColourTop.r = static_cast<uint8>(
            bottom ? colours.m_nSkyBottomRed : colours.m_nSkyTopRed);
        gColourTop.g = static_cast<uint8>(bottom
                                              ? colours.m_nSkyBottomGreen
                                              : colours.m_nSkyTopGreen);
        gColourTop.b = static_cast<uint8>(
            bottom ? colours.m_nSkyBottomBlue : colours.m_nSkyTopBlue);
        gColourTop.a = 255;
    };
    auto setBottom = [&]() {
        gColourBottom.r = static_cast<uint8>(colours.m_nSkyBottomRed);
        gColourBottom.g = static_cast<uint8>(colours.m_nSkyBottomGreen);
        gColourBottom.b = static_cast<uint8>(colours.m_nSkyBottomBlue);
        gColourBottom.a = 255;
    };
    const CRGBA& top = reinterpret_cast<CRGBA&>(gColourTop);
    const CRGBA& bottom = reinterpret_cast<CRGBA&>(gColourBottom);

    if (horZ < 0.0f) {
        setTop(true);
        setBottom();
        CRect rect(0.0f, height, width, 0.0f);
        CSprite2d::DrawRect(rect, bottom, bottom, top, top);
    } else if (horZ > height) {
        setTop(false);
        setBottom();
        CRect rect(0.0f, horZ, width, 0.0f);
        CSprite2d::DrawRect(rect, bottom, bottom, top, top);
    } else {
        setTop(false);
        setBottom();
        float gradTop = horZ + 4.0f;
        if (gradTop > width)
            gradTop = width;
        // batch62 (lane batch61 render #3): orig rect
        // bottom +0 saat height=0, rev -0 dari -height
        // float; negasi int dulu baru konversi.
        CRect rect(0.0f, gradTop, width,
                   type == 1
                       ? static_cast<float>(
                             -RsGlobal.maximumHeight)
                       : 0.0f);
        CSprite2d::DrawRect(rect, bottom, bottom, top, top);
        // Both globals become the bottom colour (rgb only; the
        // alpha bytes keep their previous values, TERAMATI).
        gColourTop.r = gColourBottom.r =
            static_cast<uint8>(colours.m_nSkyBottomRed);
        gColourTop.g = gColourBottom.g =
            static_cast<uint8>(colours.m_nSkyBottomGreen);
        gColourTop.b = gColourBottom.b =
            static_cast<uint8>(colours.m_nSkyBottomBlue);
    }

    DefinedState();
    RwCameraSetFarClipPlane(Scene.camera, colours.m_fFarClip);
    CamFog(Scene.camera) = colours.m_fFogStart;
    CMovingThings::Render_BeforeClouds();
    CClouds::Render();
    CRenderer::RenderRoads();
    CCoronas::RenderReflections();
    DefinedState();
    RwCameraSetFarClipPlane(Scene.camera, colours.m_fFarClip);
    CamFog(Scene.camera) = colours.m_fFogStart;
    RenderState(14, 1);
    RenderState(16, 1);
    // Fog colour packed from the full uint16 sky-bottom fields
    // (TERAMATI ldrh; values above 255 bleed into the next
    // channel, quirk preserved).
    uint32 fogColour = 0xFF000000u |
                       (static_cast<uint32>(colours.m_nSkyBottomRed)
                        << 16) |
                       (static_cast<uint32>(colours.m_nSkyBottomGreen)
                        << 8) |
                       static_cast<uint32>(colours.m_nSkyBottomBlue);
    RenderState(15, static_cast<int32>(fogColour));
    CRenderer::RenderEverythingBarRoads();
    DefinedState();
    CWaterLevel::RenderWater();

    // Nudge near/far clip by a fraction of the depth range,
    // render shadows, restore. The fraction depends on the
    // active cam's Front.z sign (TERAMATI arithmetic).
    float nearClip = CamNear(Scene.camera);
    float farClip = CamFar(Scene.camera);
    float frontZ = TheCamera.Cams[TheCamera.ActiveCam].Front.z;
    float eps = frontZ > 0.0f
                    ? 1.1920928955078125e-07f
                    : frontZ * 8.940696716308594e-08f +
                          1.1920928955078125e-07f;
    float shift = (farClip - nearClip) * eps;
    RwCameraSetNearClipPlane(Scene.camera, nearClip + shift);
    RwCameraSetFarClipPlane(Scene.camera, farClip + shift);
    CShadows::UpdateStaticShadows();
    if (!CMirrors::bRenderingReflection) {
        CShadows::RenderStaticShadows(true);
        CShadows::RenderStaticShadows(false);
        if (!CMirrors::bRenderingReflection) {
            CShadows::RenderStoredShadows(false);
            CShadows::RenderStoredShadows(true);
        }
    }
    RwCameraSetNearClipPlane(Scene.camera, nearClip);
    RwCameraSetFarClipPlane(Scene.camera, farClip);

    CBirds::Render();
    CGlass::Render();
    CWaterCannons::Render();
    CSpecialFX_Render();
    CRopes::Render();
    CVehicleRecording::Render();
    if (CHeli::NumberOfSearchLights != 0 ||
        CTheScripts::NumberOfScriptSearchLights != 0) {
        CHeli::Pre_SearchLightCone();
        CHeli::RenderAllHeliSearchLights();
        CTheScripts::RenderAllSearchLights();
        CHeli::Post_SearchLightCone();
    }
    CSkidmarks::Render();
    CWeaponEffects::Render();
    CPointLights::RenderFogEffect();
    CMovingThings::Render();
    g_fx.Render(TheCamera.m_pRwCamera, 0);
    RwCameraEndUpdate(Scene.camera);
    RpWorldRemoveCamera(Scene.world, Scene.camera);
    Scene.camera = oldCamera;
    return camera;
}

// 0x4D859C (Main.cpp:2075). No bounds check (TERAMATI);
// splashScreens contents from relocations: {nullptr, "splash1",
// "splash2", "splash3"}.
char* GetLevelSplashScreen(int32 level) {
    static char* splashScreens[] = {
        nullptr,
        const_cast<char*>("splash1"),
        const_cast<char*>("splash2"),
        const_cast<char*>("splash3"),
    };
    return splashScreens[level];
}

// 0x4D85AC (Main.cpp:2089). The third message is unused
// (TERAMATI); NewChunkLoaded always runs.
void LoadingScreen(const char* msg, const char* msg2, const char*) {
    if (msg)
        CLoadingScreen::SetLoadingBarMsg(msg, msg2);
    CLoadingScreen::NewChunkLoaded();
}

// 0x4D85C4 (Main.cpp:2106). Empty.
void PrintRwUsageInfo() {}

// 0x4D85C8 (Main.cpp:2662). Empty.
void MemoryCardVersionCheck() {}

// 0x4D85CC (Main.cpp:2771).
void TheGame() {
    CTimer::Initialise();
    CGame::Initialise("DATA\\GTA.DAT");
    CLoadingScreen::SetLoadingBarMsg("Starting Game", nullptr);
    CLoadingScreen::NewChunkLoaded();
}

// 0x4D85FC (Main.cpp:3263). Main scene render. Ends and
// re-begins the camera update with a nudged near clip
// (near + (far-near)*2^-14, TERAMATI constant); both results
// ignored. Mirror type 3 skips most passes; the fading-in
// entities pass is skipped only when mirror==3 AND
// settings[7]!=3 (TERAMATI branch shape).
void RenderScene(bool setCamPos) {
    if (setCamPos) {
        const CVector& pos = PlaceablePos(TheCamera);
        emu_SetCameraPosition(const_cast<float*>(&pos.x));
    }
    float nearClip = CamNear(Scene.camera);
    float farClip = CamFar(Scene.camera);
    float underWaterness = CWeather::UnderWaterness;
    RwCameraEndUpdate(Scene.camera);
    RwCameraSetNearClipPlane(
        Scene.camera,
        nearClip + (farClip - nearClip) * 6.103515625e-05f);
    RwCameraBeginUpdate(Scene.camera);
    RenderState(1, 0);
    RenderState(6, 0);
    RenderState(8, 0);
    RenderState(12, 0);
    if (CMirrors::TypeOfMirror == 0) {
        CMovingThings::Render_BeforeClouds();
        CClouds::Render();
    }
    RenderState(6, 1);
    RenderState(8, 1);
    RenderState(7, 2);
    if (CMirrors::TypeOfMirror != 3)
        CCarFXRenderer::PreRenderUpdate();
    CRenderer::RenderRoads();
    if (CMirrors::TypeOfMirror != 3)
        CCoronas::RenderReflections();
    CRenderer::RenderEverythingBarRoads();
    if (CMirrors::TypeOfMirror != 3) {
        CRenderer::RenderFadingInUnderwaterEntities();
        if (underWaterness <= 0.0f && CMirrors::TypeOfMirror != 3) {
            RenderState(20, 1);
            CWaterLevel::RenderWater();
            RenderState(20, 2);
        }
    }
    if (!(CMirrors::TypeOfMirror == 3 &&
          MobileSettings::settings[7].value != 3))
        CRenderer::RenderFadingInEntities();
    g_breakMan.Render(0);
    if (!CMirrors::bRenderingReflection) {
        CShadows::UpdateStaticShadows();
        int32 shadowSetting = MobileSettings::settings[5].value;
        if (shadowSetting == 2) {
            emu_BindShadowRenderTarget();
            shadowSetting = MobileSettings::settings[5].value;
        }
        if (shadowSetting != 0) {
            CShadows::RenderStaticShadows(false);
            CShadows::RenderStoredShadows(false);
            if (shadowSetting == 2) {
                emu_ResolveShadowTarget(
                    static_cast<float>(
                        CTimeCycle::m_CurrentColours
                            .m_nShadowStrength) /
                        255.0f * 0.45f);
            }
        }
        CShadows::RenderStaticShadows(true);
        CShadows::RenderStoredShadows(true);
    }
    g_breakMan.Render(1);
    if (CMirrors::TypeOfMirror != 3)
        CPlantMgr::Render();
    RenderState(20, 1);
    if (CMirrors::TypeOfMirror == 0) {
        CClouds::RenderBottomFromHeight();
        CWeather::RenderRainStreaks();
        if (MobileSettings::settings[0].value == 3)
            CCoronas::RenderSunReflection();
    }
    if (underWaterness > 0.0f && CMirrors::TypeOfMirror != 3) {
        RenderState(20, 1);
        CWaterLevel::RenderWater();
        RenderState(20, 2);
    }
}

// 0x4D88A4 (Main.cpp:3559). Empty.
void RenderDebugShit() {}

// 0x4D88A8 (Main.cpp:3678). Effects pass; settings[0] gates
// birds (>1), skidmarks/glass (>=1) — TERAMATI comparisons.
void RenderEffects() {
    if (MobileSettings::settings[0].value > 1)
        CBirds::Render();
    RenderState(2, 1);
    if (MobileSettings::settings[0].value >= 1)
        CSkidmarks::Render();
    CRopes::Render();
    if (MobileSettings::settings[0].value >= 1)
        CGlass::Render();
    CMovingThings::Render();
    CVisibilityPlugins::RenderReallyDrawLastObjects();
    CCoronas::Render();
    g_fx.Render(TheCamera.m_pRwCamera, 0);
    CWaterCannons::Render();
    if (CHeli::NumberOfSearchLights != 0 ||
        CTheScripts::NumberOfScriptSearchLights != 0) {
        CHeli::Pre_SearchLightCone();
        CHeli::RenderAllHeliSearchLights();
        CTheScripts::RenderAllSearchLights();
        CHeli::Post_SearchLightCone();
    }
    CWeaponEffects::Render();
    if (CPad::GetPad(0)->DisablePlayerControls == 0) {
        CPlayerPed* ped =
            static_cast<CPlayerPed*>(FindPlayerPed(-1));
        ped->DrawTriangleForMouseRecruitPed();
    }
    CSpecialFX_Render();
    CVehicleRecording::Render();
    CPointLights::RenderFogEffect();
    CRenderer::RenderFirstPersonVehicle();
    CPostEffects::MobileRender();
}

// 0x4D8994 (Main.cpp:3855). 2D/HUD pass.
void Render2dStuff() {
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();
    RenderState(6, 0);
    RenderState(8, 0);
    RenderState(12, 1);
    RenderState(10, 5);
    RenderState(11, 6);
    RenderState(14, 0);
    RenderState(20, 1);
    CPopCycle::Display();
    CPickups::RenderPickUpText();
    if (TheCamera.m_WideScreenOn)
        TheCamera.DrawBordersForWideScreen();
    AudioEngine.DisplayRadioStationName();
    CHud::Draw();
    CTouchInterface::DrawAll(false);
    emu_GammaSet(1);
    CSpecialFX_Render2DFXs();
    CUserDisplay::OnscnTimer.ProcessForDisplay();
    CMessages::Display(1);
    CDarkel::DrawMessages();
    CGarages::PrintMessages();
    CFont::RenderFontBuffer();
    emu_GammaSet(0);
    if (CPlayerPed::bDebugTargetting) {
        CPlayerPed* ped =
            static_cast<CPlayerPed*>(FindPlayerPed(-1));
        ped->DisplayTargettingDebug();
    }
    if (CPlayerPed::bDebugTapToTarget) {
        CPlayerPed* ped =
            static_cast<CPlayerPed*>(FindPlayerPed(-1));
        ped->HandleTapToTarget(0.0f, 0.0f, true);
    }
}

// 0x4D8ABC (Main.cpp:3966).
void RenderMenus() {
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();
    if (MenuActive())
        gMobileMenu.Render();
}

// 0x4D8B00 (Main.cpp:4007).
void Render2dStuffAfterFade() {
    CHud::DrawAfterFade();
    TemporaryFPSVisualization();
    emu_GammaSet(1);
    CMessages::Display(0);
    CFont::RenderFontBuffer();
    CCredits::Render();
    emu_GammaSet(0);
}

// 0x4D8B34 (Main.cpp:5175). Debug FPS/player/version overlay.
// Function-local statics TERAMATI (FramesPerSecond initialised
// 30.0 in .data). Quirks: SetWrapx(width/640*640) identity,
// SetDropColor called twice (second wins), the version line
// ignores extraOffset while the other two subtract it, and the
// sample counter resets only after reaching 31.
void TemporaryFPSVisualization() {
    static float FramesPerSecondCounter;
    static int32 FrameSamples;
    static float FramesPerSecond = 30.0f;

    if (MenuActive())
        return;
    if (!displayFrameRate)
        return;
    if (!CWorld::Players[0].pPed)
        return;

    float step = CTimer::ms_fTimeStepNonClipped;
    if (static_cast<uint32>(step / 50.0f * 1000.0f) != 0) {
        FramesPerSecondCounter += 50.0f / step;
        FrameSamples++;
        FramesPerSecond = FramesPerSecondCounter /
                              static_cast<float>(FrameSamples) +
                          0.05f;
    } else {
        FramesPerSecond = 0.0f;
    }
    if (FrameSamples >= 31) {
        FrameSamples = 0;
        FramesPerSecondCounter = 0.0f;
    }

    CFont::SetFontStyle(1);
    CFont::SetBackground(0, 0);
    CFont::SetWrapx(static_cast<float>(RsGlobal.maximumWidth) /
                    640.0f * 640.0f);
    CFont::SetScale(static_cast<float>(
        static_cast<double>(static_cast<float>(
            RsGlobal.maximumHeight) /
                            448.0f) *
        0.66));
    CFont::SetOrientation(1);
    CFont::SetProportional(1);
    CFont::SetColor(CRGBA(255, 255, 0, 200));
    CFont::SetDropColor(CRGBA(64, 64, 64, 255));
    CFont::SetEdge(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetScale(0.77f);
    CFont::SetOrientation(0);

    char buf[208];
    uint16 gxt[200];
    std::sprintf(buf, "FrameRate: %.1f",
                 static_cast<double>(FramesPerSecond));
    AsciiToGxtChar(buf, gxt);
    CFont::PrintString(
        88.0f,
        static_cast<float>(RsGlobal.maximumHeight - extraOffset) -
            CFont::GetHeight(false) * 0.8f,
        gxt);

    CVector coors = FindPlayerCoors(-1);
    std::sprintf(buf, "Player: X:%4.0f Y:%4.0f Z:%.1f",
                 static_cast<double>(coors.x),
                 static_cast<double>(coors.y),
                 static_cast<double>(coors.z));
    AsciiToGxtChar(buf, gxt);
    CFont::PrintString(
        static_cast<float>(RsGlobal.maximumWidth) * 0.5f,
        static_cast<float>(RsGlobal.maximumHeight - extraOffset) -
            CFont::GetHeight(false) * 0.8f,
        gxt);

    std::sprintf(buf, "Version: %s", versionString);
    AsciiToGxtChar(buf, gxt);
    CFont::PrintString(
        static_cast<float>(RsGlobal.maximumWidth - 0x58),
        static_cast<float>(RsGlobal.maximumHeight) -
            CFont::GetHeight(false) * 0.8f,
        gxt);
}

// 0x4D8E60 (Main.cpp:4045). The frame: alt-render-target
// sizing, game process, scene render (or the menu/fade clear
// path when the alt target is 0x0), 2D, fade, credits.
// Quirks preserved: param is null-tested on its low 32 bits
// only (cbz w21, TERAMATI) and a null param returns after the
// audio/light update, before any rendering; CCredits::Render
// runs twice on the alt-target path; pumpHack suppresses
// CTimer::Update, CGame::Process and RenderEffects.
void Idle(void* param, bool noSwap) {
    if (bPendingPause) {
        gMobileMenu.InitForPause();
        bPendingPause = false;
    }

    int32 altWidth;
    if (static_cast<uint32>(OS_ScreenGetWidth()) >= 0x281) {
        altWidth = 640 + (MobileSettings::GetMaxResWidth() - 640) *
                             MobileSettings::settings[1].value / 100;
    } else {
        altWidth = OS_ScreenGetWidth();
    }
    int32 screenHeight = OS_ScreenGetHeight();
    int32 screenWidth = OS_ScreenGetWidth();
    int32 altHeight;
    if (MenuActive() || TheCamera.GetScreenFadeStatus() == 2) {
        altWidth = 0;
        altHeight = 0;
    } else {
        altHeight = static_cast<int32>(
            (static_cast<uint32>(screenHeight * altWidth) /
                 static_cast<uint32>(screenWidth) +
             3) &
            ~3u);
        altWidth = (altWidth + 3) & ~3;
    }
    emu_SetAltRenderTarget(altWidth, altHeight);

    if (!pumpHack)
        CTimer::Update();
    CSprite2d::InitPerFrame();
    CFont::InitPerFrame();
    CPointLights::NumLights = 0;
    if (!pumpHack)
        CGame::Process();
    AudioEngine.Service();
    SetLightsWithTimeOfDayColour(Scene.world);

    if ((reinterpret_cast<uintptr_t>(param) & 0xFFFFFFFFu) == 0)
        return;

    CWidgetPlayerInfo* widget = reinterpret_cast<CWidgetPlayerInfo*>(
        CTouchInterface::m_pWidgets[160]);
    if (widget && widget->PassesDisplayConditions()) {
        CTouchInterface::IsTouched(
            static_cast<CTouchInterface::WidgetIDs>(160), nullptr, 1);
    }
    CTouchInterface::Update();
    CCredits::Update();

    if (altWidth != 0) {
        if (!noSwap)
            RsCameraShowRaster(Scene.camera);
        CMirrors::RenderReflections();
        CRenderer::ConstructRenderList();
        CRenderer::PreRender();
        CWorld::ProcessPedsAfterPreRender();
        g_realTimeShadowMan.Update();
        CMirrors::BeforeMainRender();
        if (CWeather::LightningFlash) {
            CColourSet& colours = CTimeCycle::m_CurrentColours;
            colours.m_nSkyBottomRed = 255;
            colours.m_nSkyBottomGreen = 255;
            colours.m_nSkyBottomBlue = 255;
        }
        if (!DoRWStuffStartOfFrame_Horizon(0, 0, 0, 0, 0, 0, 0))
            return;
        DefinedState();
        const CColourSet& colours = CTimeCycle::m_CurrentColours;
        RwCameraSetFarClipPlane(Scene.camera, colours.m_fFarClip);
        CamFog(Scene.camera) = colours.m_fFogStart;
        CMirrors::RenderMirrorBuffer(false);
        RenderScene(true);
        CMirrors::RenderMirrorBuffer(true);
        CVisibilityPlugins::RenderWeaponPedsForPC();
        CVisibilityPlugins::ms_weaponPedsForPC.Clear();
        if (!pumpHack)
            RenderEffects();
        if ((TheCamera.m_BlurType == 0 || TheCamera.m_BlurType == 2) &&
            TheCamera.m_ScreenReductionPercentage > 0.0f)
            TheCamera.SetMotionBlurAlpha(150);
        TheCamera.RenderMotionBlur();
        Render2dStuff();
    } else {
        if (!noSwap && !CLoadingScreen::m_bActive)
            RsCameraShowRaster(Scene.camera);
        CDraw::CalculateAspectRatio();
        SizeSceneCamera();
        RwCameraClear(Scene.camera, &gColourTop, 2);
        if (!RsCameraBeginUpdate(Scene.camera))
            return;
    }

    CMirrors::RenderReflBuffer(true);
    if (emu_IsAltRenderTarget())
        emu_FlushAltRenderTarget();
    if (MenuActive())
        gMobileMenu.Render();
    RenderState(1, 0); // A/B batch43 pump: orig (1,null)
    DoFade();
    CHud::DrawAfterFade();
    if (altWidth != 0) {
        TemporaryFPSVisualization();
        emu_GammaSet(1);
        CMessages::Display(0);
        CFont::RenderFontBuffer();
        CCredits::Render();
        emu_GammaSet(0);
        CCredits::Render(); // twice on this path (quirk)
    } else {
        emu_GammaSet(1);
        CFont::RenderFontBuffer();
        CCredits::Render();
        emu_GammaSet(0);
    }
    CHID::FlushQueuedText();
    if (FrontEndMenuManager.m_PrefsShowFPS) {
        DisplayFPS();
        CFont::RenderFontBuffer();
    }
    CDebug::DebugDisplayTextBuffer();
    FlushObrsPrintfs();
    RwCameraEndUpdate(Scene.camera);
    CHID::CheckForInputChange();
}

// 0x4D926C (Main.cpp:4633). During a fade, pump one Idle frame
// with pumpHack set so the game state does not advance.
void Pump_SwapBuffers() {
    if (CDraw::FadeValue && RwInitialized) {
        pumpHack = true;
        Idle(reinterpret_cast<void*>(1), false);
        pumpHack = false;
    }
}

// 0x4D92C4 (Main.cpp:4658). Frontend frame; returns early
// (before sleeping/rendering) when RsGlobal.quit is set, and
// sleeps 16000 (units of OS_ThreadSleep, BELUM TERBUKTI)
// otherwise. RenderFontBuffer runs twice (quirk).
void FrontendIdle() {
    CDraw::CalculateAspectRatio();
    CTimer::Update();
    CSprite2d::SetRecipNearClip();
    CSprite2d::InitPerFrame();
    CFont::InitPerFrame();
    CPad::UpdatePads();
    gMobileMenu.Update();
    if (RsGlobal.quit)
        return;
    OS_ThreadSleep(16000);
    if (!NeedsAmazonDownload())
        AudioEngine.Service();
    SizeSceneCamera();
    RwCameraClear(Scene.camera, &gColourTop, 2);
    if (!RsCameraBeginUpdate(Scene.camera))
        return;
    DefinedState();
    gMobileMenu.Render();
    SecuromStateDisplay();
    DoFade();
    CHud::DrawAfterFade();
    TemporaryFPSVisualization();
    emu_GammaSet(1);
    CMessages::Display(0);
    CFont::RenderFontBuffer();
    CCredits::Render();
    emu_GammaSet(0);
    CFont::RenderFontBuffer(); // twice (quirk)
    CDebug::DebugDisplayTextBuffer();
    FlushObrsPrintfs();
    RwCameraEndUpdate(Scene.camera);
    RsCameraShowRaster(Scene.camera);
}

// 0x4D93F4 (Main.cpp:4736).
void InitialiseGame() {
    ProcessShaderCache();
    CGame::Initialise("DATA\\GTA.DAT");
    AudioEngine.Restart();
    if (gMobileMenu.WantsToLoad)
        gMobileMenu.m_WantsToRestartGame = 1;
}

// 0x4D9438 (Main.cpp:4816). Event values are the DWARF
// enumerators (TERAMATI): rsCAMERASIZE=0, rsPLUGINATTACH=9,
// rsRWINITIALIZE=21, rsRWTERMINATE=22, rsINITIALIZE=24,
// rsTERMINATE=25, rsIDLE=26, rsFRONTENDIDLE=27. They are
// compared numerically because Core/Skeleton.h carries wrong
// values for three of them (see MainFree.h conflict note).
// firstFrame makes the first rsIDLE after any other event run
// Idle with noSwap=true, later ones with noSwap=false; every
// non-rsIDLE event clears it, even unhandled ones (quirk).
// Unhandled events return rsEVENTNOTPROCESSED (2).
RsEventStatus AppEventHandler(RsEvent event, void* param) {
    static bool firstFrame;
    if (event == static_cast<RsEvent>(26)) { // rsIDLE
        Idle(param, !firstFrame);
        firstFrame = true;
        return rsEVENTPROCESSED;
    }
    firstFrame = false;
    switch (static_cast<int32>(event)) {
    case 0: // rsCAMERASIZE
        CameraSize(Scene.camera, static_cast<RwRect*>(param),
                   TanHalfFov(), 1.3333333730697632f);
        return rsEVENTPROCESSED;
    case 9: // rsPLUGINATTACH
        return PluginAttach() ? rsEVENTPROCESSED : rsEVENTERROR;
    case 21: // rsRWINITIALIZE
        return Initialise3D(param) ? rsEVENTPROCESSED
                                    : rsEVENTERROR;
    case 22: // rsRWTERMINATE
        CGame::ShutdownRenderWare();
        RsRwTerminate();
        return rsEVENTPROCESSED;
    case 24: // rsINITIALIZE
        CGame::InitialiseOnceBeforeRW();
        return RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;
    case 25: // rsTERMINATE
        CGame::FinalShutdown();
        return rsEVENTPROCESSED;
    case 27: // rsFRONTENDIDLE
        FrontendIdle();
        return rsEVENTPROCESSED;
    default:
        return rsEVENTNOTPROCESSED;
    }
}
