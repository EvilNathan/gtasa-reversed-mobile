// Host tests for CTouchInterface (reversed, not device-verified).
// Stubs live only here. Symbols already reversed in the repo
// (CWidget methods, CPad::GetPad/GetSteeringMode,
// CPlayerPed::GetPadFromPlayer, CFileMgr, CFileLoader) are weak.

#include "../source/game/HUD/TouchInterface.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>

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

// ---- stub control state -------------------------------------------
struct FakeState {
    bool isButton = true;
    bool touched = false;
    bool released = false;
    bool doubleTapped = false;
    bool inside = true;
    bool insidePadded = true;
    float value = 0.0f;
    int drawCount = 0;
    int visualizeCount = 0;
    int updateCount = 0;
    int helpCount = 0;
    int setValueCount = 0;
    int holdEffectCount = 0;
    int clearTapCount = 0;
    int decrementCount = 0;
};
static std::map<void*, FakeState> fake;
static FakeState& FS(CWidget* w) { return fake[(void*)w]; }

struct FakeWidget : CWidget {
    FakeWidget()
        : CWidget(nullptr, WidgetPosition(), 0,
                  HID_MAPPING_UNKNOWN) {}
    char const* GetName() override { return "fake"; }
    bool CoordsAreInsideWidget(CVector2D const&, bool padded)
        override {
        return padded ? FS(this).insidePadded : FS(this).inside;
    }
    void DrawHelpIcon(char const*, float, float, float, int32)
        override {
        FS(this).helpCount++;
    }
    void Draw() override { FS(this).drawCount++; }
    float GetPinchDistance() override { return 0.0f; }
    float GetWidgetValue() override { return FS(this).value; }
    void GetWidgetValue2(float* a, float* b) override {
        *a = 3.0f;
        *b = 4.0f;
    }
    bool IsButton() override { return FS(this).isButton; }
    bool IsDoubleTapped() override { return FS(this).doubleTapped; }
    bool IsHeldDown() override { return FS(this).touched; }
    bool IsPinchZooming(CVector2D*) override {
        return FS(this).touched;
    }
    bool IsReleased(CVector2D*) override {
        return FS(this).released;
    }
    bool IsRegion() override { return !FS(this).isButton; }
    bool IsSwiped() override { return FS(this).touched; }
    bool IsSwipedDown() override { return FS(this).touched; }
    bool IsSwipedLeft() override { return FS(this).touched; }
    bool IsSwipedRight() override { return FS(this).touched; }
    bool IsSwipedUp() override { return FS(this).touched; }
    bool IsTouched(CVector2D*) override { return FS(this).touched; }
    void OnInitialTouch() override {}
    void OnPinchZoomStart() override {}
    void OnReleasedTouch() override {}
    void OnSwipeTouch() override {}
    void Pulsate() override {}
    void SetEquippedItem(int32) override { FS(this).setValueCount++; }
    void SetSliderRange(float, float) override {
        FS(this).setValueCount++;
    }
    void SetWidgetValue(float v) override {
        FS(this).value = v;
        FS(this).setValueCount++;
    }
    void SetWidgetValue2(float, float) override {
        FS(this).setValueCount++;
    }
    void SetWidgetValue3(float, float, float) override {
        FS(this).setValueCount++;
    }
    void SetWidgetInfo(char*, float, bool, bool, bool, bool, int32)
        override {
        FS(this).setValueCount++;
    }
    void SetWidgetInfo2(int32, int32, int32, int32, char*, char*)
        override {
        FS(this).setValueCount++;
    }
    void Update() override { FS(this).updateCount++; }
    void Visualize() override { FS(this).visualizeCount++; }
};

static void InitFake(void* mem) {
    FakeWidget* w = new (mem) FakeWidget();
    fake[mem] = FakeState();
    w->m_bEnabled = true;
    w->m_bCachedEnabled = false;
    w->m_nFlags = 0;
    w->m_nFrameCount = 0;
    w->m_nTouchIndex = 0;
    w->m_fFadeRate = 0.0f;
    w->m_fExtraPaddingScale = 0.0f;
    *reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) + 0xA4) = 0;
}

// ---- external variable stubs --------------------------------------
struct RsGlobalType {
    uint8 pad[8];
    int32 w, h;
};
RsGlobalType stubRsGlobal = {{0}, 1920, 1080};
extern "C" RsGlobalType RsGlobal asm("RsGlobal");
RsGlobalType RsGlobal = {{0}, 1920, 1080};
uint8 stubMobileMenu[0x40];
extern uint8 gMobileMenu[] asm("gMobileMenu");
uint8 gMobileMenu[0x40];
extern bool ms_bTakePhoto asm("_ZN7CWeapon13ms_bTakePhotoE");
bool ms_bTakePhoto;
extern uint8 fontRenderState[] asm("_ZN5CFont11RenderStateE");
uint8 fontRenderState[0x20];
extern uint8 mobileSettings[] asm("_ZN14MobileSettings8settingsE");
uint8 mobileSettings[37 * 0x28];

// ---- control state -------------------------------------------------
static int32 systemForm = 0;
static int32 pointerNumber = 4;
static uint32 screenW = 1920, screenH = 1080;
static int32 pointerButton[4];
static int32 pointerX[4], pointerY[4];
static bool hidReplaces = false;
static bool hidImplements = false;
static int hidHelpCount, explicitHelpCount, tapDrawCount,
    holdDrawCount, tapUpdateCount, holdUpdateCount, tapCtorCount;
static int dbGetCount, dbRegisterCount, dbUnregisterCount;
static char lastDbName[32];
static int steeringMode = 1;
static bool playerPedPresent = true;
static int shopLoadCount;
static uint16 disablePlayerControls;
struct FakePad {
    uint8 pad[0x110];
    uint16 disable;
};
static FakePad fakePad;
static char fileLines[16][512];
static int fileLineCount, fileLineIndex;
static bool fileOpenFails;
static char lastOpenedFile[128];
static char lastSetDir[128];
static int closeFileCount;

// ---- CWidget / CRGBA / CSprite2d weak stubs (already reversed) ----
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
CSprite2d::~CSprite2d() {}

float CWidget::SWIPE_DISTANCE = 10.0f;
CWidget* CWidget::m_pInitialTouchWidget[4];
CWidget* CWidget::m_pReleasedWidget[4];
CWidget* CWidget::m_pSwipedWidget[4];
CWidget* CWidget::m_pPinchZoomWidget;
CVector2D CWidget::m_vecTouchAnchor[4];
double CWidget::m_fTime;
double CWidget::m_fElapsedTime;
bool CWidget::m_bInsidePause;

__attribute__((weak)) CWidget::CWidget(char const*,
                                       WidgetPosition const&, uint32,
                                       HIDMapping) {}
__attribute__((weak)) CWidget::~CWidget() {}
__attribute__((weak)) void CWidget::ClearTapHistory() {
    FS(this).clearTapCount++;
}
__attribute__((weak)) void CWidget::SetEnabled(bool enabled) {
    m_bEnabled = enabled;
}
__attribute__((weak)) bool CWidget::GetEnabled() {
    return m_bEnabled;
}
__attribute__((weak)) void CWidget::SetTexture(CSprite2d&, char*,
                                                bool) {}
__attribute__((weak)) void CWidget::DecrementFrameCount() {
    FS(this).decrementCount++;
    if (m_nFrameCount > 0)
        m_nFrameCount--;
}
__attribute__((weak)) void CWidget::CreateHoldEffect(char const*,
                                                     bool, CRGBA,
                                                     bool) {
    FS(this).holdEffectCount++;
}
__attribute__((weak)) void CWidget::DrawTitleSafeArea() {}
__attribute__((weak)) void CWidget::UpdateTiming() {}
__attribute__((weak)) void CWidget::SetInitialTouchWidget(
    int32 i, CWidget* w) {
    m_pInitialTouchWidget[i] = w;
}
__attribute__((weak)) void CWidget::SetReleasedWidget(int32 i,
                                                       CWidget* w) {
    m_pReleasedWidget[i] = w;
}
__attribute__((weak)) void CWidget::SetSwipedWidget(int32 i,
                                                     CWidget* w) {
    m_pSwipedWidget[i] = w;
}
__attribute__((weak)) void CWidget::SetPinchZoomWidget(CWidget* w) {
    m_pPinchZoomWidget = w;
}


// CWidget virtuals: weak stubs (already reversed in Widget.cpp);
// only needed so the CWidget vtable links in this host test.
__attribute__((weak)) bool CWidget::CoordsAreInsideWidget(
    CVector2D const&, bool) { return false; }
__attribute__((weak)) void CWidget::DrawHelpIcon(char const*, float,
                                                  float, float,
                                                  int32) {}
__attribute__((weak)) void CWidget::Draw() {}
__attribute__((weak)) float CWidget::GetPinchDistance() { return 0; }
__attribute__((weak)) float CWidget::GetWidgetValue() { return 0; }
__attribute__((weak)) void CWidget::GetWidgetValue2(float*, float*) {}
__attribute__((weak)) bool CWidget::IsButton() { return false; }
__attribute__((weak)) bool CWidget::IsDoubleTapped() { return false; }
__attribute__((weak)) bool CWidget::IsHeldDown() { return false; }
__attribute__((weak)) bool CWidget::IsPinchZooming(CVector2D*) {
    return false;
}
__attribute__((weak)) bool CWidget::IsReleased(CVector2D*) {
    return false;
}
__attribute__((weak)) bool CWidget::IsRegion() { return false; }
__attribute__((weak)) bool CWidget::IsSwiped() { return false; }
__attribute__((weak)) bool CWidget::IsSwipedDown() { return false; }
__attribute__((weak)) bool CWidget::IsSwipedLeft() { return false; }
__attribute__((weak)) bool CWidget::IsSwipedRight() { return false; }
__attribute__((weak)) bool CWidget::IsSwipedUp() { return false; }
__attribute__((weak)) bool CWidget::IsTouched(CVector2D*) {
    return false;
}
__attribute__((weak)) void CWidget::OnInitialTouch() {}
__attribute__((weak)) void CWidget::OnPinchZoomStart() {}
__attribute__((weak)) void CWidget::OnReleasedTouch() {}
__attribute__((weak)) void CWidget::OnSwipeTouch() {}
__attribute__((weak)) void CWidget::Pulsate() {}
__attribute__((weak)) void CWidget::SetEquippedItem(int32) {}
__attribute__((weak)) void CWidget::SetSliderRange(float, float) {}
__attribute__((weak)) void CWidget::SetWidgetValue(float) {}
__attribute__((weak)) void CWidget::SetWidgetValue2(float, float) {}
__attribute__((weak)) void CWidget::SetWidgetValue3(float, float,
                                                     float) {}
__attribute__((weak)) void CWidget::SetWidgetInfo(char*, float, bool,
                                                   bool, bool, bool,
                                                   int32) {}
__attribute__((weak)) void CWidget::SetWidgetInfo2(int32, int32,
                                                    int32, int32,
                                                    char*, char*) {}
__attribute__((weak)) void CWidget::Update() {}
__attribute__((weak)) void CWidget::Visualize() {}

// CHID strong stubs (not reversed yet)
int32 CHID::currentInstanceIndex;
bool CHID::Replaces(HIDMapping) { return hidReplaces; }
bool CHID::Implements(HIDMapping) { return hidImplements; }
void CHID::DrawHelpIcon(char const*, HIDMapping, float, float, float,
                        int32, bool) {
    hidHelpCount++;
}

// CPad / player weak stubs (already reversed)
extern "C" void* StubGetPad(int32) asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32) {
    fakePad.disable = disablePlayerControls;
    return &fakePad;
}
extern "C" int32 StubGetSteeringMode(void*)
    asm("_ZN4CPad15GetSteeringModeEv");
__attribute__((weak)) int32 StubGetSteeringMode(void*) {
    return steeringMode;
}
extern "C" void* StubGetPadFromPlayer(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
__attribute__((weak)) void* StubGetPadFromPlayer(void*) {
    return &fakePad;
}
extern "C" void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPed(int32) {
    return playerPedPresent ? (void*)&fakePad : nullptr;
}

// CFileMgr / CFileLoader weak stubs (already reversed)
extern "C" void StubSetDir(char const*) asm("_ZN8CFileMgr6SetDirEPKc");
__attribute__((weak)) void StubSetDir(char const* dir) {
    std::strncpy(lastSetDir, dir, sizeof(lastSetDir) - 1);
}
extern "C" void StubSetDirMyDocuments()
    asm("_ZN8CFileMgr17SetDirMyDocumentsEv");
__attribute__((weak)) void StubSetDirMyDocuments() {
    std::strcpy(lastSetDir, "<docs>");
}
extern "C" uint64 StubOpenFile(char const*, char const*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
__attribute__((weak)) uint64 StubOpenFile(char const* name,
                                           char const*) {
    std::strncpy(lastOpenedFile, name, sizeof(lastOpenedFile) - 1);
    fileLineIndex = 0;
    return fileOpenFails ? 0 : 1;
}
extern "C" void StubCloseFile(uint64) asm("_ZN8CFileMgr9CloseFileEy");
__attribute__((weak)) void StubCloseFile(uint64) { closeFileCount++; }
extern "C" char* StubLoadLine(uint64)
    asm("_ZN11CFileLoader8LoadLineEy");
__attribute__((weak)) char* StubLoadLine(uint64) {
    if (fileLineIndex >= fileLineCount)
        return nullptr;
    return fileLines[fileLineIndex++];
}

// OS / LIB strong stubs
extern "C" int32 OS_SystemForm() asm("_Z13OS_SystemFormv");
int32 OS_SystemForm() { return systemForm; }
extern "C" int32 OS_PointerGetNumber() asm("_Z19OS_PointerGetNumberv");
int32 OS_PointerGetNumber() { return pointerNumber; }
extern "C" uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 OS_ScreenGetWidth() { return screenW; }
extern "C" uint32 OS_ScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
uint32 OS_ScreenGetHeight() { return screenH; }
extern "C" int32 LIB_PointerGetButton(int32, int32)
    asm("_Z20LIB_PointerGetButtonii");
int32 LIB_PointerGetButton(int32 i, int32) {
    return pointerButton[i];
}
extern "C" void LIB_PointerGetCoordinates(int32, int32*, int32*,
                                          float*)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void LIB_PointerGetCoordinates(int32 i, int32* x, int32* y, float*) {
    *x = pointerX[i];
    *y = pointerY[i];
}

// Texture DB / effects strong stubs
extern "C" void* TexGetDatabase(char const*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void* TexGetDatabase(char const* name) {
    dbGetCount++;
    std::strncpy(lastDbName, name, sizeof(lastDbName) - 1);
    return (void*)0x1234;
}
extern "C" void TexRegister(void*)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void TexRegister(void*) { dbRegisterCount++; }
extern "C" void TexUnregister(void*)
    asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
void TexUnregister(void*) { dbUnregisterCount++; }
extern "C" void TapUpdateAll() asm("_ZN10CTapEffect9UpdateAllEv");
void TapUpdateAll() { tapUpdateCount++; }
extern "C" void TapDrawAll() asm("_ZN10CTapEffect7DrawAllEv");
void TapDrawAll() { tapDrawCount++; }
extern "C" void HoldUpdateAll() asm("_ZN11CHoldEffect9UpdateAllEv");
void HoldUpdateAll() { holdUpdateCount++; }
extern "C" void HoldDrawAll() asm("_ZN11CHoldEffect7DrawAllEv");
void HoldDrawAll() { holdDrawCount++; }
extern "C" void TapCtor(void*, char const*, CVector2D)
    asm("_ZN10CTapEffectC1EPKc9CVector2D");
void TapCtor(void*, char const*, CVector2D) { tapCtorCount++; }
extern "C" void ExplicitHelp(HIDMapping, char const*, float, float,
                             float, int32)
    asm("_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi");
void ExplicitHelp(HIDMapping, char const*, float, float, float,
                  int32) {
    explicitHelpCount++;
}
extern "C" void ShopLoad() asm("_ZN15CWidgetListShop12LoadFromFileEv");
void ShopLoad() { shopLoadCount++; }

void StubCtor_CWidgetButton(void* self, char const*, WidgetPosition const&, unsigned int, unsigned int, HIDMapping) asm("_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping");
void StubCtor_CWidgetButton(void* self, char const*, WidgetPosition const&, unsigned int, unsigned int, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonAnimated(void* self, char const*, char const*, WidgetPosition const&, unsigned int, unsigned int, char const*, HIDMapping) asm("_ZN21CWidgetButtonAnimatedC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping");
void StubCtor_CWidgetButtonAnimated(void* self, char const*, char const*, WidgetPosition const&, unsigned int, unsigned int, char const*, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonAnimatedArcade(void* self, char const*, char const*, WidgetPosition const&, unsigned int, unsigned int, char const*, HIDMapping) asm("_ZN27CWidgetButtonAnimatedArcadeC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping");
void StubCtor_CWidgetButtonAnimatedArcade(void* self, char const*, char const*, WidgetPosition const&, unsigned int, unsigned int, char const*, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonAttack(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonAttackC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonAttack(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonAutoHydraulics(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetButtonAutoHydraulicsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonAutoHydraulics(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonBasketballShoot(void* self, char const*, WidgetPosition const&) asm("_ZN28CWidgetButtonBasketballShootC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonBasketballShoot(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonDrop(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN17CWidgetButtonDropC1EPKcRK14WidgetPosition10HIDMapping");
void StubCtor_CWidgetButtonDrop(void* self, char const*, WidgetPosition const&, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonEnterCar(void* self, char const*, WidgetPosition const&) asm("_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonEnterCar(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonHydraulics(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonHydraulics(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonMissionCancel(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN26CWidgetButtonMissionCancelC1EPKcRK14WidgetPosition10HIDMapping");
void StubCtor_CWidgetButtonMissionCancel(void* self, char const*, WidgetPosition const&, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonMissionStart(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN25CWidgetButtonMissionStartC1EPKcRK14WidgetPosition10HIDMapping");
void StubCtor_CWidgetButtonMissionStart(void* self, char const*, WidgetPosition const&, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonRocket(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonRocketC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonRocket(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonSchool(void* self, char const*, WidgetPosition const&, char const*, int, HIDMapping) asm("_ZN19CWidgetButtonSchoolC1EPKcRK14WidgetPositionS1_i10HIDMapping");
void StubCtor_CWidgetButtonSchool(void* self, char const*, WidgetPosition const&, char const*, int, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonSkipCutscene(void* self, char const*, WidgetPosition const&) asm("_ZN25CWidgetButtonSkipCutsceneC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonSkipCutscene(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonSprint(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonSprint(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonSwapWeapons(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetButtonSwapWeaponsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonSwapWeapons(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonSwim(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonSwim(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonTargeting(void* self, char const*, WidgetPosition const&) asm("_ZN22CWidgetButtonTargetingC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonTargeting(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonVCShoot(void* self, char const*, WidgetPosition const&) asm("_ZN20CWidgetButtonVCShootC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetButtonVCShoot(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetButtonVehicleShoot(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN25CWidgetButtonVehicleShootC1EPKcRK14WidgetPosition10HIDMapping");
void StubCtor_CWidgetButtonVehicleShoot(void* self, char const*, WidgetPosition const&, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetButtonZoom(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN17CWidgetButtonZoomC1EPKcRK14WidgetPosition10HIDMapping");
void StubCtor_CWidgetButtonZoom(void* self, char const*, WidgetPosition const&, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetHelpText(void* self, char const*, WidgetPosition const&) asm("_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetHelpText(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetHorseResults(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetHorseResultsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetHorseResults(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetInfoFrame(void* self, char const*, WidgetPosition const&) asm("_ZN16CWidgetInfoFrameC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetInfoFrame(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetListShop(void* self, char const*, char const*, WidgetPosition const&, char const**, int, bool) asm("_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib");
void StubCtor_CWidgetListShop(void* self, char const*, char const*, WidgetPosition const&, char const**, int, bool) { InitFake(self); }
void StubCtor_CWidgetListText(void* self, char const*, WidgetPosition const&, char const**, int, bool, bool, bool) asm("_ZN15CWidgetListTextC1EPKcRK14WidgetPositionPS1_ibbb");
void StubCtor_CWidgetListText(void* self, char const*, WidgetPosition const&, char const**, int, bool, bool, bool) { InitFake(self); }
void StubCtor_CWidgetMap(void* self, char const*, WidgetPosition const&) asm("_ZN10CWidgetMapC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetMap(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetMissionTimers(void* self, char const*, WidgetPosition const&) asm("_ZN20CWidgetMissionTimersC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetMissionTimers(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetPlayerInfo(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetPlayerInfo(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetPool(void* self, char const*, WidgetPosition const&) asm("_ZN11CWidgetPoolC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetPool(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRaceResults(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRaceResults(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRacing(void* self, char const*, WidgetPosition const&) asm("_ZN13CWidgetRacingC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRacing(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRadar(void* self, char const*, WidgetPosition const&) asm("_ZN12CWidgetRadarC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRadar(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegion(void* self, char const*, WidgetPosition const&, int, HIDMapping) asm("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping");
void StubCtor_CWidgetRegion(void* self, char const*, WidgetPosition const&, int, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetRegionArcadeStick(void* self, char const*, WidgetPosition const&, int, HIDMapping) asm("_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping");
void StubCtor_CWidgetRegionArcadeStick(void* self, char const*, WidgetPosition const&, int, HIDMapping) { InitFake(self); }
void StubCtor_CWidgetRegionBasketBallJump(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetRegionBasketBallJumpC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionBasketBallJump(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionColorPicker(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionColorPickerC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionColorPicker(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionDriveHybrid(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionDriveHybrid(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionFlick(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionFlick(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionGang(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionGang(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionLook(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionLook(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionMove(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionMove(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionPoolBallInHand(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetRegionPoolBallInHandC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionPoolBallInHand(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionPoolEnglish(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionPoolEnglishC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionPoolEnglish(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionResponse(void* self, char const*, WidgetPosition const&) asm("_ZN21CWidgetRegionResponseC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionResponse(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionSprint(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionSprint(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionSteer(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionSteer(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionSteeringSelection(void* self, char const*, WidgetPosition const&) asm("_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionSteeringSelection(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionSwipeRadio(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetRegionSwipeRadioC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionSwipeRadio(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRegionTouchLayoutSelection(void* self, char const*, WidgetPosition const&) asm("_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetRegionTouchLayoutSelection(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetReplay(void* self, char const*, WidgetPosition const&) asm("_ZN13CWidgetReplayC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetReplay(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetRouletteSpin(void* self) asm("_ZN19CWidgetRouletteSpinC1Ev");
void StubCtor_CWidgetRouletteSpin(void* self) { InitFake(self); }
void StubCtor_CWidgetSaveNotification(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetSaveNotificationC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetSaveNotification(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetTapMeter(void* self, char const*, WidgetPosition const&) asm("_ZN15CWidgetTapMeterC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetTapMeter(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetThumbCircle(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetThumbCircle(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetVitalStats(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetVitalStatsC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetVitalStats(void* self, char const*, WidgetPosition const&) { InitFake(self); }
void StubCtor_CWidgetWager(void* self, char const*, WidgetPosition const&) asm("_ZN12CWidgetWagerC1EPKcRK14WidgetPosition");
void StubCtor_CWidgetWager(void* self, char const*, WidgetPosition const&) { InitFake(self); }


static void ResetWidgets() {
    CTouchInterface::DeleteAll();
    fake.clear();
    disablePlayerControls = 0;
    hidReplaces = false;
    hidImplements = false;
    ms_bTakePhoto = false;
    std::memset(gMobileMenu, 0, sizeof(gMobileMenu));
    std::memset(mobileSettings, 0, sizeof(mobileSettings));
    std::memset(fontRenderState, 0, sizeof(fontRenderState));
    fontRenderState[0x14] = 255;
    for (int i = 0; i < 4; i++) {
        pointerButton[i] = 0;
        pointerX[i] = pointerY[i] = 0;
        CTouchInterface::m_bTouchDown[i] = false;
        CTouchInterface::m_vecCachedPos[i] = CVector2D(0, 0);
        CTouchInterface::m_vecCachedDelta[i] = CVector2D(0, 0);
        CWidget::m_pInitialTouchWidget[i] = nullptr;
        CWidget::m_pReleasedWidget[i] = nullptr;
        CWidget::m_pSwipedWidget[i] = nullptr;
    }
    CWidget::m_pPinchZoomWidget = nullptr;
    CTouchInterface::m_bPinchZoom = false;
    CTouchInterface::m_nMaxTouches = 4;
}

static CWidget* PutWidget(int32 id) {
    void* mem = ::operator new(0xC8);
    InitFake(mem);
    CTouchInterface::m_pWidgets[id] = (CWidget*)mem;
    return (CWidget*)mem;
}

int main() {
    using TI = CTouchInterface;
    // Layout / statics
    CHECK(sizeof(WidgetPosition) == 0x10);
    CHECK(sizeof(CWidget) == 0xA8);
    CHECK(TI::m_nMaxTouches == 4);
    CHECK(std::strcmp(TI::GetWidgetPositionName(
                          TI::WIDGET_POSITION_RADAR),
                      "WIDGET_POSITION_RADAR") == 0);
    CHECK(std::strcmp(TI::m_pszWidgetPositionNames[0],
                      "WIDGET_POSITION_ENTER_CAR") == 0);

    // Gate behaviour
    ResetWidgets();
    CHECK(!TI::IsTouched(TI::WIDGET_ATTACK, nullptr, 1));
    CWidget* w = PutWidget(TI::WIDGET_ATTACK);
    FS(w).touched = true;
    FS(w).value = 2.5f;
    CHECK(TI::IsTouched(TI::WIDGET_ATTACK, nullptr, 3));
    CHECK(w->m_bEnabled && w->m_nFrameCount == 3);
    disablePlayerControls = 1;
    CHECK(!TI::IsTouched(TI::WIDGET_ATTACK, nullptr, 1));
    CHECK_F(TI::GetWidgetValue(TI::WIDGET_ATTACK), 0.0f);
    w->m_nFlags |= 0x4;
    CHECK(TI::IsTouched(TI::WIDGET_ATTACK, nullptr, 1));
    CHECK_F(TI::GetWidgetValue(TI::WIDGET_ATTACK), 2.5f);
    // GetWidgetValue2 quirk: zeroed but still called
    w->m_nFlags &= ~0x4u;
    float a = 9, b = 9;
    TI::GetWidgetValue2(TI::WIDGET_ATTACK, &a, &b);
    CHECK_F(a, 3.0f);
    CHECK_F(b, 4.0f);
    TI::GetWidgetValue2(TI::WIDGET_ATTACK, nullptr, &b);
    // Set* gate
    int before = FS(w).setValueCount;
    TI::SetWidgetValue(TI::WIDGET_ATTACK, 7.0f);
    CHECK(FS(w).setValueCount == before);
    TI::SetWidgetInfo(TI::WIDGET_ATTACK, nullptr, 0, false, false,
                      false, false, 0);
    CHECK(FS(w).setValueCount == before + 1);
    // Flags
    disablePlayerControls = 0;
    TI::AddWidgetFlag(TI::WIDGET_ATTACK, 0x2000);
    CHECK(TI::AnyWidgetsUsingAltBack());
    TI::RemoveWidgetFlag(TI::WIDGET_ATTACK, 0x2000);
    CHECK(!TI::AnyWidgetsUsingAltBack());
    TI::AddButtonFlag(TI::WIDGET_ATTACK, 0x10);
    CHECK((*reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) +
                                       0xA4) &
           0x10) != 0);
    TI::RemoveButtonFlag(TI::WIDGET_ATTACK, 0x10);
    CHECK((*reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) +
                                       0xA4) &
           0x10) == 0);
    FS(w).isButton = false;
    TI::AddButtonFlag(TI::WIDGET_ATTACK, 0x10);
    CHECK((*reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) +
                                       0xA4) &
           0x10) == 0);
    // Double tap effect
    FS(w).doubleTapped = true;
    tapCtorCount = 0;
    CHECK(TI::IsDoubleTapped(TI::WIDGET_ATTACK, true, 1));
    CHECK(tapCtorCount == 1);
    hidImplements = true;
    CHECK(TI::IsDoubleTapped(TI::WIDGET_ATTACK, true, 1));
    CHECK(tapCtorCount == 1);
    // Position getters
    w->m_fOriginX = 1; w->m_fOriginY = 2;
    w->m_fScaleX = 3; w->m_fScaleY = 4;
    float x, y, sx, sy;
    CHECK(TI::GetWidgetPosition(TI::WIDGET_ATTACK, x, y, sx, sy));
    CHECK_F(x, 1); CHECK_F(sy, 4);
    CHECK(!TI::GetWidgetPosition(TI::WIDGET_BRAKE, x, y, sx, sy));
    TI::m_WidgetPosition[5] = WidgetPosition(5, 6, 7, 8);
    TI::GetWidgetPosition((TI::WidgetPositionIDs)5, x, y, sx, sy);
    CHECK_F(x, 5); CHECK_F(sy, 8);
    // MarketingHack
    w->m_nFrameCount = 5;
    TI::MarketingHack(9);
    CHECK(w->m_nFrameCount == 9);

    // DrawAll / VisualizeAll
    ResetWidgets();
    CWidget* w0 = PutWidget(0);
    CWidget* w1 = PutWidget(1);
    w1->m_nFlags = 0x10;
    TI::DrawAll(false);
    CHECK(FS(w0).drawCount == 1);
    CHECK(FS(w1).drawCount == 0);
    CHECK(w0->m_bCachedEnabled);
    TI::DrawAll(true);
    CHECK(FS(w1).drawCount == 1);
    hidReplaces = true;
    TI::DrawAll(false);
    CHECK(FS(w0).drawCount == 1); // replaced, no bit10: skipped
    w0->m_nFlags |= 0x400;
    TI::DrawAll(false);
    CHECK(FS(w0).drawCount == 2);
    ms_bTakePhoto = true;
    TI::DrawAll(false);
    CHECK(FS(w0).drawCount == 2);
    ms_bTakePhoto = false;
    TI::VisualizeAll(true);
    CHECK(FS(w0).visualizeCount == 0); // widget 0 quirk
    CHECK(FS(w1).visualizeCount == 1);

    // Update disables non-exempt widgets
    ResetWidgets();
    CWidget* w2 = PutWidget(2);
    CWidget* w3 = PutWidget(3);
    w3->m_nFlags = 0x4;
    disablePlayerControls = 1;
    playerPedPresent = false;
    TI::Update();
    CHECK(!w2->m_bEnabled);
    CHECK(w3->m_bEnabled);
    CHECK(FS(w2).updateCount == 1);

    // Clear: press, release, swipe, pinch
    ResetWidgets();
    CWidget* wp = PutWidget(10);
    wp->m_nFlags = 0x8;
    pointerButton[0] = 2;
    pointerX[0] = 100; pointerY[0] = 100;
    TI::Clear();
    CHECK(TI::m_bTouchDown[0]);
    CHECK(CWidget::m_pInitialTouchWidget[0] == wp);
    CHECK(TI::GetNumTouches() == 1);
    CHECK(TI::IsTouchDown(0));
    pointerX[0] = 200;
    pointerButton[0] = 3; // down, but not the delta-zeroing 2
    TI::Clear();
    CHECK_F(TI::GetTouchDelta(0).x, 100.0f);
    pointerButton[0] = 0;
    TI::Clear();
    CHECK(!TI::m_bTouchDown[0]);
    CHECK(CWidget::m_pSwipedWidget[0] == wp);
    // pinch: two touches down
    pointerButton[0] = 2; pointerButton[1] = 2;
    pointerX[0] = 100; pointerY[0] = 100;
    pointerX[1] = 110; pointerY[1] = 110;
    TI::Clear();
    CHECK(TI::m_bPinchZoom);
    CHECK(CWidget::m_pPinchZoomWidget == wp);
    pointerButton[1] = 0;
    TI::Clear();
    CHECK(!TI::m_bPinchZoom);

    // LoadFromFile: numeric + SCALE formats
    ResetWidgets();
    fileOpenFails = false;
    fileLineCount = 3;
    std::strcpy(fileLines[0],
                "PositionAndScale 10 20 30 40 x "
                "WIDGET_POSITION_ENTER_CAR");
    std::strcpy(fileLines[1],
                "PositionAndScale 50 60 SCALE_LARGE x "
                "WIDGET_POSITION_RADAR");
    std::strcpy(fileLines[2],
                "PositionAndScale 1 2 3 4 x WIDGET_POSITION_NOPE");
    screenW = 1920; screenH = 1080; // aspect 1.78 <= 1.9
    TI::LoadFromFile("test.cfg", false);
    CHECK_F(TI::m_WidgetPosition[0].m_fOriginX, 10.0f);
    CHECK_F(TI::m_WidgetPosition[0].m_fScaleY, 40.0f);
    CHECK_F(TI::m_WidgetPosition[TI::WIDGET_POSITION_RADAR]
                .m_fScaleX,
            29.0f);
    screenW = 2560; // aspect 2.37 > 1.9: smaller scale
    fileLineCount = 1;
    std::strcpy(fileLines[0],
                "PositionAndScale 50 60 SCALE_LARGE x "
                "WIDGET_POSITION_RADAR");
    TI::LoadFromFile("test.cfg", true);
    CHECK_F(TI::m_WidgetPosition[TI::WIDGET_POSITION_RADAR]
                .m_fScaleX,
            24.65f);
    fileOpenFails = true;
    TI::LoadFromFile("missing.cfg", false);
    CHECK(std::strcmp(lastSetDir, "") == 0);

    // LoadTouchControls / default config choice
    ResetWidgets();
    fileOpenFails = true;
    pointerNumber = 7;
    systemForm = 0;
    RsGlobal.w = 1920; RsGlobal.h = 1080;
    TI::LoadTouchControls();
    CHECK(TI::m_nMaxTouches == 4);
    CHECK(std::strcmp(TI::m_pszWidgetTextures[0], "hud_car") == 0);
    CHECK(std::strcmp(TI::m_pszWidgetTextures[164], "hud_circle") ==
          0);
    CHECK(std::strcmp(lastOpenedFile, "Adjustable.cfg") == 0);
    TI::LoadDefaultConfigFile();
    CHECK(std::strcmp(lastOpenedFile,
                      "TouchDefaultPhoneWidescreen.cfg") == 0);
    systemForm = 1;
    RsGlobal.w = 1024; RsGlobal.h = 768;
    TI::LoadDefaultConfigFile();
    CHECK(std::strcmp(lastOpenedFile, "TouchDefaultTablet4x3.cfg") ==
          0);

    // CreateAll + layout/steering
    ResetWidgets();
    *reinterpret_cast<int32*>(mobileSettings + 0x178) = 0;
    steeringMode = 1;
    playerPedPresent = true;
    TI::CreateAll();
    CHECK(TI::m_pWidgets[0] != nullptr);
    CHECK(TI::m_pWidgets[3] != nullptr);
    CHECK(TI::m_pWidgets[5] != nullptr);  // digital steer
    CHECK(TI::m_pWidgets[31] != nullptr); // classic sprint
    CHECK(TI::m_pWidgets[158] == nullptr);
    CHECK_F(TI::m_pWidgets[80]->m_fFadeRate, 9999.0f);
    CHECK((TI::m_pWidgets[80]->m_nFlags & 0x10) == 0);
    CHECK_F(TI::m_pWidgets[75]->m_fExtraPaddingScale, 1.75f);
    CHECK_F(TI::m_pWidgets[121]->m_fFadeRate, 9999.900390625f);
    CHECK(FS(TI::m_pWidgets[109]).holdEffectCount == 1);
    int filled = 0;
    for (int i = 0; i < TI::NUM_WIDGETS; i++)
        if (TI::m_pWidgets[i])
            filled++;
    CHECK(filled >= 167);
    // adapted layout
    *reinterpret_cast<int32*>(mobileSettings + 0x178) = 1;
    TI::SetupLayoutObjects();
    CHECK(TI::m_pWidgets[158] != nullptr);
    CHECK(TI::m_pWidgets[168] != nullptr);
    CHECK(TI::m_pWidgets[31] == nullptr);
    // analog steering
    steeringMode = 0;
    TI::SetupSteeringMode();
    CHECK(TI::m_pWidgets[172] != nullptr);
    CHECK(TI::m_pWidgets[5] == nullptr);
    steeringMode = 2;
    TI::SetupSteeringMode();
    CHECK(TI::m_pWidgets[173] != nullptr);
    CHECK(TI::m_pWidgets[172] == nullptr);
    // list/shop/thumb/tap creation
    char const* list[] = {"a", "b"};
    TI::CreateListTextWidget(list, 2, TI::WIDGET_CAR_CHEATS, false,
                             false, false);
    CHECK(TI::m_pWidgets[TI::WIDGET_CAR_CHEATS] != nullptr);
    WidgetPosition pos(1, 2, 3, 4);
    TI::CreateShopWidget("title", list, 2, pos, false);
    CHECK(TI::m_pWidgets[TI::WIDGET_SHOP] != nullptr);
    TI::CreateThumbCircleWidget();
    TI::CreateTapMeterWidget();
    CHECK(TI::m_pWidgets[TI::WIDGET_THUMB_CIRCLE] != nullptr);
    CHECK(TI::m_pWidgets[TI::WIDGET_TAP_METER] != nullptr);
    TI::DeleteWidget(TI::WIDGET_SHOP);
    CHECK(TI::m_pWidgets[TI::WIDGET_SHOP] == nullptr);
    // Reposition
    TI::m_WidgetPosition[0] = WidgetPosition(11, 12, 13, 14);
    TI::RepositionAdjustableWidgets();
    CHECK_F(TI::m_pWidgets[0]->m_fOriginX, 11.0f);
    // Texture DB helpers
    dbGetCount = dbRegisterCount = dbUnregisterCount = 0;
    TI::LoadAllTextureDBs();
    CHECK(dbRegisterCount == 2);
    TI::UnloadAllTextureDBs();
    CHECK(dbUnregisterCount == 2);
    CHECK(TI::LoadTextureDB() != nullptr);
    TI::UnloadTextureDB(nullptr);

    // DrawHelpIcon kinds
    explicitHelpCount = hidHelpCount = 0;
    TI::DrawHelpIcon("~widget_explicit_punch~", 0, 0, 1, 255);
    CHECK(explicitHelpCount == 1);
    TI::DrawHelpIcon("~widget_explicit_jump~", 0, 0, 1, 255);
    CHECK(hidHelpCount == 1);
    int helpBefore = FS(TI::m_pWidgets[0]).helpCount;
    TI::DrawHelpIcon("~widget_enter_car~", 0, 0, 1, 255);
    CHECK(FS(TI::m_pWidgets[0]).helpCount == helpBefore + 1);
    TI::DrawHelpIcon("no icon here", 0, 0, 1, 255);
    TI::DrawHelpIcon(nullptr, 0, 0, 1, 255);
    // steer right fallback to ped move (167)
    int pedHelp = FS(TI::m_pWidgets[167]).helpCount;
    TI::DrawHelpIcon("~widget_vehicle_steer_right~", 0, 0, 1, 255);
    CHECK(FS(TI::m_pWidgets[167]).helpCount == pedHelp + 1);
    // accelerate special, adapted layout
    int hybridHelp = FS(TI::m_pWidgets[158]).helpCount;
    TI::DrawHelpIcon("~widget_accelerate~", 0, 0, 1, 255);
    CHECK(FS(TI::m_pWidgets[158]).helpCount == hybridHelp + 1);
    // DebugReload
    shopLoadCount = 0;
    fileOpenFails = true;
    TI::DebugReload();
    CHECK(shopLoadCount == 1);
    CHECK(TI::m_pWidgets[0] != nullptr);

    ResetWidgets();
    if (failures == 0)
        std::printf("test_touch_interface: all checks passed\n");
    return failures ? 1 : 0;
}
