#pragma once

#include "../../core/Types.h"
#include "Camera.h"   // CCamera/TheCamera, CEntity, CRect, CPlaceable
#include "Debug.h"    // CDebug
#include "Game.h"     // CGame
#include "Pad.h"      // CPad, CVector2D
#include "Renderer.h" // CRenderer
#include "Skeleton.h" // RsEvent, RsEventStatus, RsGlobal, RsCamera*
#include "Timer.h"    // CTimer (also a minimal CSpecialFX, see below)
#include "World.h"    // CWorld::Players
#include "../Renderer/Draw.h" // CDraw

// MainFree — the 31 free functions of the original Core/Main.cpp
// that were not yet reversed (ledger source_file_dwarf =
// Core/Main.cpp, status != reversed), reimplemented in
// MainFree.cpp from the arm64 disassembly of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/DWARF/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. Return types are DWARF
// (Main.cpp decl lines in the .cpp comments).
//
// Canonical Core headers above are reused as-is. The minimal
// external declarations below exist only where including the
// canonical header redefines a type already pulled in above
// (CRGBA/CRect/CCamera copies in HUD/Font.h, Renderer/
// Sprite2d.h, Renderer/VisibilityPlugins.h via BaseModelInfo.h,
// Core/TimeCycle.h whose CRGBA has no user dtor and would pass
// by register instead of by invisible reference — the original
// passes CRGBA by pointer, TERAMATI in DisplayFPS). Dedupe
// those copies at integration and replace the local views with
// the canonical headers (HUD/Font.h, Renderer/Sprite2d.h,
// Renderer/VisibilityPlugins.h, Core/TimeCycle.h, HUD/
// MobileMenu.h, HUD/MobileSettings.h, HUD/MenuManager.h, HUD/
// TouchInterface.h, Peds/Ped.h, Peds/PlayerPed.h).
//
// Integration conflicts (do not edit those files from here):
// - Core/Skeleton.h RsEvent enumerators rsPLUGINATTACH=2,
//   rsIDLE=9, rsFRONTENDIDLE=10 are wrong: DWARF enumerators are
//   rsCAMERASIZE=0, rsPLUGINATTACH=9, rsIDLE=26,
//   rsFRONTENDIDLE=27 (TERAMATI), matching the AppEventHandler
//   jump table. MainFree.cpp therefore compares against the
//   numeric DWARF values, not the Skeleton.h names. Skeleton.h
//   also declares RsGrabScreen returning int32; the original
//   returns RwImage* (TERAMATI), so it is reached through the
//   asm-labelled alias RsGrabScreenImage below.
// - Core/Timer.h defines CSpecialFX with only bSnapShotActive,
//   so CSpecialFX::Render/Render2DFXs are asm-labelled free
//   aliases below instead of member declarations.

struct RwImage; // RenderWare
struct RwRect;  // RenderWare
struct RpWorld; // RenderWare

using RwBool = int32; // bacore.h; RwGrabScreen DWARF return

// RwRGBA (batypes.h, size 4). gColourTop/gColourBottom and the
// RwCameraClear colour argument.
struct RwRGBA {
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

// CRGBA (Renderer/color.h:13, size 4). User ctor+dtor declared
// like the original so by-value CRGBA arguments pass by
// invisible reference (TERAMATI).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA();                                       // external (inlined)
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external 0x6C5998
    // batch54: dtor terdefinisi inline kosong (pola
    // Font.h). Deklarasi external lama membuat rev
    // DisplayFPS memanggil _ZN5CRGBAD1Ev yang di
    // libdtrev hanya simbol BSS undefined (TERAMATI
    // nm type b + bl langsung ke alamat BSS) ->
    // crash sig11 rev sesudah SetBackgroundColor
    // (A/B batch53 batch4 render, orig lanjut
    // SetScale). User-provided tetap: ABI by-value
    // invisible-reference tidak berubah.
    ~CRGBA() {}
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CColourSet view (Core/TimeCycle.h canonical, size 0xDC): only
// the fields Main.cpp touches. Sky colours are uint16 in the
// original; Main.cpp reads their low bytes (ldrb) except the
// fog colour pack in NewTileRendererCB, which reads the full
// uint16s (ldrh, TERAMATI).
class CColourSet {
public:
    uint8 _pad00[0x24];       // 0x00
    uint16 m_nSkyTopRed;      // 0x24
    uint16 m_nSkyTopGreen;    // 0x26
    uint16 m_nSkyTopBlue;     // 0x28
    uint16 m_nSkyBottomRed;   // 0x2A
    uint16 m_nSkyBottomGreen; // 0x2C
    uint16 m_nSkyBottomBlue;  // 0x2E
    uint8 _pad30[0x48 - 0x30]; // 0x30
    int16 m_nShadowStrength;  // 0x48
    uint8 _pad4A[0x50 - 0x4A]; // 0x4A
    float m_fFarClip;         // 0x50
    float m_fFogStart;        // 0x54
    uint8 _pad58[0xDC - 0x58]; // 0x58
};
VALIDATE_SIZE(CColourSet, 0xDC);
VALIDATE_OFFSET(CColourSet, m_nSkyTopRed, 0x24);
VALIDATE_OFFSET(CColourSet, m_nSkyBottomBlue, 0x2E);
VALIDATE_OFFSET(CColourSet, m_nShadowStrength, 0x48);
VALIDATE_OFFSET(CColourSet, m_fFarClip, 0x50);
VALIDATE_OFFSET(CColourSet, m_fFogStart, 0x54);

class CTimeCycle {
public:
    static CColourSet m_CurrentColours;
};

// CPed/CPlayerPed minimal views (Peds/Ped.h + Peds/PlayerPed.h
// canonical). FindPlayerPed returns CPed* (Core/Physical.h);
// Main.cpp calls CPlayerPed methods on the result without a
// check, exactly as the original does.
class CPed : public CEntity {
public:
    bool IsAlive() const; // external
};

class CPlayerPed : public CPed {
public:
    static bool bDebugTargetting;
    static bool bDebugTapToTarget;

    void DrawTriangleForMouseRecruitPed() const; // external
    void DisplayTargettingDebug();               // external
    void HandleTapToTarget(float x, float y, bool down); // external
};

CPed* FindPlayerPed(int32 player);    // external
CVector FindPlayerCoors(int32 player); // external

// CFont statics (HUD/Font.h canonical).
class CFont {
public:
    static void InitPerFrame();
    static void RenderFontBuffer();
    static void PrintString(float x, float y, uint16* str);
    static float GetHeight(bool useRenderState);
    static void SetProportional(uint8 on);
    static void SetBackground(uint8 on, uint8 outline);
    static void SetScale(float scale);
    static void SetColor(CRGBA colour);
    static void SetWrapx(float wrap);
    static void SetFontStyle(uint8 style);
    static void SetAlphaFade(float fade);
    static void SetDropColor(CRGBA colour);
    static void SetEdge(int8 amount);
    static void SetBackgroundColor(CRGBA colour);
    static void SetJustify(uint8 on);
    static void SetOrientation(uint8 orientation);
};

// CSprite2d statics (Renderer/Sprite2d.h canonical).
class CSprite2d {
public:
    static void InitPerFrame();
    static void SetRecipNearClip();
    static void DrawRect(CRect const& rect, CRGBA const& colour);
    static void DrawRect(CRect const& rect, CRGBA const& c1,
                         CRGBA const& c2, CRGBA const& c3,
                         CRGBA const& c4);
};

// CLink/CLinkList view (Renderer/VisibilityPlugins.h canonical,
// Templates/LinkList.h): only Clear(), which Idle inlines on
// ms_weaponPedsForPC (TERAMATI loop shape).
template <typename T>
class CLink {
public:
    T item;         // 0x00
    CLink* m_pPrev; // 0x08
    CLink* m_pNext; // 0x10
};

template <typename T>
class CLinkList {
public:
    CLink<T> m_firstLink;     // 0x00 sentinel, used head
    CLink<T> m_lastLink;      // 0x18 sentinel, used tail
    CLink<T> m_firstFreeLink; // 0x30 sentinel, free head
    CLink<T> m_lastFreeLink;  // 0x48 sentinel, free tail
    CLink<T>* m_pStore;       // 0x60

    // Move every used link back to the free list head.
    void Clear() {
        while (m_firstLink.m_pNext != &m_lastLink) {
            CLink<T>* link = m_firstLink.m_pNext;
            link->m_pPrev->m_pNext = link->m_pNext;
            link->m_pNext->m_pPrev = link->m_pPrev;
            link->m_pPrev = &m_firstFreeLink;
            link->m_pNext = m_firstFreeLink.m_pNext;
            m_firstFreeLink.m_pNext->m_pPrev = link;
            m_firstFreeLink.m_pNext = link;
        }
    }
};
VALIDATE_SIZE(CLink<CPed*>, 0x18);
VALIDATE_OFFSET(CLink<CPed*>, m_pPrev, 0x8);
VALIDATE_OFFSET(CLink<CPed*>, m_pNext, 0x10);
VALIDATE_SIZE(CLinkList<CPed*>, 0x68);
VALIDATE_OFFSET(CLinkList<CPed*>, m_lastLink, 0x18);
VALIDATE_OFFSET(CLinkList<CPed*>, m_firstFreeLink, 0x30);
VALIDATE_OFFSET(CLinkList<CPed*>, m_pStore, 0x60);

class CVisibilityPlugins {
public:
    static CLinkList<CPed*> ms_weaponPedsForPC;

    static RwBool PluginAttach();
    static void SetRenderWareCamera(RwCamera* camera);
    static void RenderReallyDrawLastObjects();
    static void RenderWeaponPedsForPC();
};

// MobileMenu view (HUD/MobileMenu.h canonical): the menu is
// "active" in Main.cpp iff screenStack.numEntries (+0x24) or
// pendingScreen (+0x30) is nonzero (TERAMATI check shape).
class MobileMenu {
public:
    uint8 _pad00[0x24];            // 0x00
    uint32 screenStackNumEntries;  // 0x24 (OSArray numEntries)
    uint8 _pad28[0x30 - 0x28];     // 0x28
    void* pendingScreen;           // 0x30 (MenuScreen*)
    uint8 _pad38[0x6C - 0x38];     // 0x38
    uint8 m_WantsToRestartGame;    // 0x6C (bool8)
    bool WantsToLoad;              // 0x6D
    uint8 _pad6E[2];               // 0x6E

    void InitForPause();
    void Render();
    void Update();
};
VALIDATE_OFFSET(MobileMenu, screenStackNumEntries, 0x24);
VALIDATE_OFFSET(MobileMenu, pendingScreen, 0x30);
VALIDATE_OFFSET(MobileMenu, m_WantsToRestartGame, 0x6C);
VALIDATE_OFFSET(MobileMenu, WantsToLoad, 0x6D);

extern MobileMenu gMobileMenu asm("gMobileMenu");

// MobileSettings view (HUD/MobileSettings.h canonical): Setting
// stride 0x28, value at +0x10. Main.cpp reads settings[0]
// (effects quality), [1] (resolution scale), [5] (shadows) and
// [7] (INFERENSI names; indices TERAMATI from offsets 0x10,
// 0x38, 0xD8, 0x128).
class MobileSettings {
public:
    struct Setting {
        uint8 _pad00[0x10]; // 0x00
        int32 value;        // 0x10
        uint8 _pad14[0x28 - 0x14]; // 0x14
    };
    static Setting settings[];
    static int32 GetMaxResWidth();
};
VALIDATE_SIZE(MobileSettings::Setting, 0x28);
VALIDATE_OFFSET(MobileSettings::Setting, value, 0x10);

// CMenuManager view (HUD/MenuManager.h canonical).
class CMenuManager {
public:
    uint8 _pad00[0xC1];    // 0x00
    uint8 m_PrefsShowFPS;  // 0xC1 (bool8)
};
VALIDATE_OFFSET(CMenuManager, m_PrefsShowFPS, 0xC1);

extern CMenuManager FrontEndMenuManager asm("FrontEndMenuManager");

// CTouchInterface view (HUD/TouchInterface.h canonical).
class CWidget;
class CWidgetPlayerInfo {
public:
    bool PassesDisplayConditions();
};

class CTouchInterface {
public:
    enum WidgetIDs : int32;
    static CWidget* m_pWidgets[];

    static void Update();
    static void DrawAll(bool alt);
    static bool IsTouched(WidgetIDs id, CVector2D* coords,
                          int32 finger);
};

// Remaining external classes: only the statics/methods Main.cpp
// calls. Canonical homes are the like-named headers under
// source/game (Renderer/HUD/Audio/Fx/Scripts/Vehicles).
class CAudioEngine {
public:
    void Service();
    void Restart();
    void DisplayRadioStationName();
};
extern CAudioEngine AudioEngine asm("AudioEngine");

class COnscreenTimer {
public:
    void ProcessForDisplay();
};
class CUserDisplay {
public:
    static COnscreenTimer OnscnTimer;
};

class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void Render(RwCamera* camera, uint8 flush);
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx asm("g_fx");

class BreakManager_c {
public:
    void Render(uint8 after);
};
extern BreakManager_c g_breakMan asm("g_breakMan");

class CRealTimeShadowManager {
public:
    void Update();
};
extern CRealTimeShadowManager g_realTimeShadowMan
    asm("g_realTimeShadowMan");

class CLoadingScreen {
public:
    static bool m_bActive;
    static void SetLoadingBarMsg(const char* msg, const char* msg2);
    static void NewChunkLoaded();
};

class CWeapon {
public:
    static bool ms_bTakePhoto;
};

class CSprite {
public:
    static float CalcHorizonCoors();
};

class CClouds {
public:
    static void Render();
    static void RenderSkyPolys();
    static void RenderBottomFromHeight();
};

class CCoronas {
public:
    static void Render();
    static void RenderReflections();
    static void RenderSunReflection();
};

class CShadows {
public:
    static void UpdateStaticShadows();
    static void RenderStaticShadows(bool after);
    static void RenderStoredShadows(bool after);
};

class CMirrors {
public:
    static int32 TypeOfMirror;
    static bool bRenderingReflection;
    static void RenderReflections();
    static void BeforeMainRender();
    static void RenderMirrorBuffer(bool after);
    static void RenderReflBuffer(bool after);
};

class CWeather {
public:
    static float UnderWaterness;
    static bool LightningFlash;
    static void RenderRainStreaks();
};

class CWaterLevel {
public:
    static void RenderWater();
};

class CMovingThings {
public:
    static void Render_BeforeClouds();
    static void Render();
};

class CHeli {
public:
    static int32 NumberOfSearchLights;
    static void Pre_SearchLightCone();
    static void RenderAllHeliSearchLights();
    static void Post_SearchLightCone();
};

class CTheScripts {
public:
    static uint16 NumberOfScriptSearchLights;
    static void RenderAllSearchLights();
};

class CCarFXRenderer {
public:
    static RwBool RegisterPlugins();
    static void PreRenderUpdate();
};

class CCustomBuildingRenderer {
public:
    static RwBool PluginAttach();
};

class CCollisionPlugin {
public:
    static bool PluginAttach();
};

class C2dEffect {
public:
    static bool PluginAttach();
};

class CTxdStore {
public:
    static bool PluginAttach();
};

class CBirds { public: static void Render(); };
class CGlass { public: static void Render(); };
class CRopes { public: static void Render(); };
class CSkidmarks { public: static void Render(); };
class CWeaponEffects { public: static void Render(); };
class CWaterCannons { public: static void Render(); };
class CVehicleRecording { public: static void Render(); };
class CPlantMgr { public: static void Render(); };

class CPointLights {
public:
    static int32 NumLights;
    static void RenderFogEffect();
};

class CPostEffects {
public:
    static void MobileRender();
};

class CHud {
public:
    static void Draw();
    static void DrawAfterFade();
};

class CMessages {
public:
    static void Display(uint8 immediate);
};

class CDarkel { public: static void DrawMessages(); };
class CGarages { public: static void PrintMessages(); };
class CPopCycle { public: static void Display(); };
class CPickups { public: static void RenderPickUpText(); };

class CCredits {
public:
    static void Render();
    static void Update();
};

class CHID {
public:
    static void FlushQueuedText();
    static void CheckForInputChange();
};

// CDraw::ms_fFOV/ms_fAspectRatio are protected in Draw.h; reach
// them through asm-labelled externs (the pattern Draw.h itself
// documents for other TUs).
extern float CDraw_ms_fFOV asm("_ZN5CDraw7ms_fFOVE");
extern float CDraw_ms_fAspectRatio asm("_ZN5CDraw15ms_fAspectRatioE");

// CSpecialFX aliases (see conflict note at the top).
void CSpecialFX_Render() asm("_ZN10CSpecialFX6RenderEv");
void CSpecialFX_Render2DFXs() asm("_ZN10CSpecialFX11Render2DFXsEv");

// Free-function externals (RenderWare / skeleton / OS / emu).
enum RwRenderState : int32;
RwBool RwRenderStateSet(RwRenderState state, void* value);
void RwCameraClear(RwCamera* camera, RwRGBA* colour, int32 mode);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
void RwCameraSetNearClipPlane(RwCamera* camera, float nearClip);
void RwCameraSetFarClipPlane(RwCamera* camera, float farClip);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
void RwImageDestroy(RwImage* image);
RwBool RtBMPImageWrite(RwImage* image, const char* filename);
RwImage* RsGrabScreenImage(RwCamera* camera)
    asm("_Z12RsGrabScreenP8RwCamera");

RwBool RpWorldPluginAttach();
extern "C" RwBool RpSkinPluginAttach();
RwBool RtAnimInitialize();
RwBool RpHAnimPluginAttach();
RwBool NodeNamePluginAttach();
RwBool RpAnimBlendPluginAttach();
RwBool RpMatFXPluginAttach();
RwBool RpUVAnimPluginAttach();
RwBool BreakablePluginAttach();
RwBool PipelinePluginAttach();

void CameraSize(RwCamera* camera, RwRect* rect, float tanHalfFov,
                float aspect);
void DefinedState();
RwBool Initialise3D(void* param);
void AsciiToGxtChar(const char* ascii, uint16* gxt);
void FlushObrsPrintfs();
void SetLightsWithTimeOfDayColour(RpWorld* world);
void ProcessShaderCache();
bool NeedsAmazonDownload();
void SecuromStateDisplay();

int32 OS_TimeMS();
int32 OS_ScreenGetWidth();
int32 OS_ScreenGetHeight();
void OS_ThreadSleep(int32 ms);

void emu_GammaSet(uint8 on);
bool emu_IsAltRenderTarget();
void emu_FlushAltRenderTarget();
void emu_SetAltRenderTarget(int32 width, int32 height);
void emu_SetCameraPosition(float* pos);
void emu_BindShadowRenderTarget();
void emu_ResolveShadowTarget(float strength);

// Globals Main.cpp owns or shares (C symbols, TERAMATI via GOT).
// Scene layout: world +0x00, camera +0x08 (TERAMATI); the
// original struct name is BELUM TERBUKTI.
struct SceneGlobals {
    RpWorld* world;   // 0x00
    RwCamera* camera; // 0x08
};
VALIDATE_SIZE(SceneGlobals, 0x10);
VALIDATE_OFFSET(SceneGlobals, camera, 0x8);
extern SceneGlobals Scene asm("Scene");

extern RwRGBA gColourTop asm("gColourTop");
extern RwRGBA gColourBottom asm("gColourBottom");
extern float gHorZ asm("gHorZ");
extern int32 curMS asm("curMS");
extern int32 msCollected[] asm("msCollected"); // ring of 40 (INFERENSI size)
extern int32 extraOffset asm("extraOffset");
extern const char* versionString asm("versionString");
extern bool pumpHack asm("pumpHack");
extern bool bPendingPause asm("bPendingPause");
extern int32 RwInitialized asm("RwInitialized");
extern bool JustLoadedDontFadeInYet asm("JustLoadedDontFadeInYet");
extern bool StillToFadeOut asm("StillToFadeOut");
extern uint32 TimeStartedCountingForFade
    asm("TimeStartedCountingForFade");
extern uint32 TimeToStayFadedBeforeFadeOut
    asm("TimeToStayFadedBeforeFadeOut");

// --- Core/Main.cpp free functions (this TU) -------------------
void ToggleDebugFPS();              // 0x4D7954
float Diag_GetFPS();                // 0x4D7968
void DisplayFPS();                  // 0x4D79C4
void IdleThread(void* param);       // 0x4D7B84, never returns
void CreateIdleThread();            // 0x4D7B88, empty
RwBool RwGrabScreen(RwCamera* camera, char* filename); // 0x4D7B8C
bool TakeJPegPhoto(RwCamera* camera);                  // 0x4D7C18
bool DoRWStuffStartOfFrame(int16 r1, int16 g1, int16 b1, int16 r2,
                           int16 g2, int16 b2, int16 a); // 0x4D7C28
bool DoRWStuffStartOfFrame_Horizon(int16, int16, int16, int16,
                                   int16, int16, int16); // 0x4D7D54, args unused
void DoFade();                      // 0x4D7E98
void PrintMetrics();                // 0x4D8054, empty
void DoRWStuffEndOfFrame(bool noSwap); // 0x4D8058
bool PluginAttach();                // 0x4D80A0
RwCamera* NewTileRendererCB(RwCamera* camera, int32, int32 type,
                            void*); // 0x4D8158
char* GetLevelSplashScreen(int32 level); // 0x4D859C
void LoadingScreen(const char* msg, const char* msg2,
                   const char* msg3);    // 0x4D85AC, msg3 unused
void PrintRwUsageInfo();            // 0x4D85C4, empty
void MemoryCardVersionCheck();      // 0x4D85C8, empty
void TheGame();                     // 0x4D85CC
void RenderScene(bool setCamPos);   // 0x4D85FC
void RenderDebugShit();             // 0x4D88A4, empty
void RenderEffects();               // 0x4D88A8
void Render2dStuff();               // 0x4D8994
void RenderMenus();                 // 0x4D8ABC
void Render2dStuffAfterFade();      // 0x4D8B00
void TemporaryFPSVisualization();   // 0x4D8B34
void Idle(void* param, bool noSwap); // 0x4D8E60
void Pump_SwapBuffers();            // 0x4D926C
void FrontendIdle();                // 0x4D92C4
void InitialiseGame();              // 0x4D93F4
RsEventStatus AppEventHandler(RsEvent event, void* param); // 0x4D9438
