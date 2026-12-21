// Host tests for CAdjustableHUD (reversed, not device-verified).
// Stubs live only here. Symbols already reversed in the repo
// (CSprite2d, CWidget, CTouchInterface, CFont, CHID, CFileMgr)
// are weak; CRGBA/CText and the OS/LIB/Play externals are not
// reversed yet, so their stubs are plain.

#include "../source/game/HUD/AdjustableHUD.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

// ---- stub control state -------------------------------------------
static uint32 osW = 640, osH = 448;
static int32 systemForm = 1;
static bool touchDown;
static int32 pointerX, pointerY;
static bool keyPressed[256];
static int32 keyboardState = 1; // nonzero: back not pressed
static bool hidReleased;
static void* playerPed;
static int navSounds, selectSounds, errorSounds, backSounds;
static int loadDbCount, unloadDbCount, loadDefaultCount;
static int loadFromFileCount, repositionCount;
static int drawRectCount, spriteDrawCount, printCount;
static int setDirDocsCount, setDirCount, openWriteCount;
static int closeFileCount;
static std::string fileWrites;
static std::map<void*, std::string> spriteTexture;
static float lastFontScale;

struct FakeTexture {
    char pad[0x20];
    char name[32];
};
static FakeTexture fakeTextures[256];

// ---- plain stubs (not reversed yet) -------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

static uint16 fakeText[4] = {'x', 0, 0, 0};
uint16* CText::Get(char const*) { return fakeText; }
CText TheText;

uint32 StubOSWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 StubOSWidth() { return osW; }
uint32 StubOSHeight() asm("_Z18OS_ScreenGetHeightv");
uint32 StubOSHeight() { return osH; }
int32 StubSystemForm() asm("_Z13OS_SystemFormv");
int32 StubSystemForm() { return systemForm; }
void StubPointer(int32, int32* x, int32* y, float*)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void StubPointer(int32, int32* x, int32* y, float*) {
    *x = pointerX;
    *y = pointerY;
}
int32 StubKeyPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
int32 StubKeyPressed(int32 key) {
    return key >= 0 && key < 256 && keyPressed[key] ? 1 : 0;
}
int32 StubKeyState(int32) asm("_Z17LIB_KeyboardState13OSKeyboardKey");
int32 StubKeyState(int32) { return keyboardState; }
void StubNav() asm("_Z12PlayNavSoundv");
void StubNav() { navSounds++; }
void StubSelect() asm("_Z15PlaySelectSoundv");
void StubSelect() { selectSounds++; }
void StubError() asm("_Z14PlayErrorSoundv");
void StubError() { errorSounds++; }
void StubBack() asm("_Z13PlayBackSoundv");
void StubBack() { backSounds++; }
void* StubFindPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPed(int32) { return playerPed; }

struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalType rsGlobal asm("RsGlobal");
uint8 mobileSettings[37 * 0x28]
    asm("_ZN14MobileSettings8settingsE");
int32 lastDeviceStub asm("lastDevice");

static void SetSetting(int32 index, int32 value) {
    std::memcpy(mobileSettings + index * 0x28 + 0x10, &value,
                sizeof(value));
}

// ---- weak stubs (already reversed in the repo) --------------------
__attribute__((weak)) CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
__attribute__((weak)) CSprite2d::~CSprite2d() {}
__attribute__((weak)) void CSprite2d::SetTexture(char* name) {
    spriteTexture[this] = name ? name : "(null)";
    m_pTexture = name ? (void*)&fakeTextures[0] : nullptr;
}
__attribute__((weak)) void CSprite2d::Draw(CRect const&,
                                           CRGBA const&) {
    spriteDrawCount++;
}
__attribute__((weak)) void CSprite2d::DrawRect(CRect const&,
                                               CRGBA const&,
                                               CRGBA const&,
                                               CRGBA const&,
                                               CRGBA const&) {
    drawRectCount++;
}

__attribute__((weak)) bool CWidget::IsInsideRect(CVector2D coords,
                                                 CRect rect) {
    return coords.y > rect.bottom && coords.x > rect.left &&
           coords.x < rect.right && coords.y < rect.top;
}
__attribute__((weak)) void CWidget::DrawTitleSafeArea() {}

__attribute__((weak)) CWidget* CTouchInterface::m_pWidgets[190];
__attribute__((weak)) char
    CTouchInterface::m_pszWidgetTextures[190][128];
__attribute__((weak)) char const*
    CTouchInterface::m_pszWidgetPositionNames[138];
__attribute__((weak)) TextureDatabaseRuntime*
CTouchInterface::LoadTextureDB() {
    loadDbCount++;
    return (TextureDatabaseRuntime*)1;
}
__attribute__((weak)) void CTouchInterface::UnloadTextureDB(
    TextureDatabaseRuntime*) {
    unloadDbCount++;
}
__attribute__((weak)) void CTouchInterface::LoadDefaultConfigFile() {
    loadDefaultCount++;
}
__attribute__((weak)) void CTouchInterface::LoadFromFile(char const*,
                                                         bool) {
    loadFromFileCount++;
}
__attribute__((weak)) void
CTouchInterface::RepositionAdjustableWidgets() {
    repositionCount++;
}
__attribute__((weak)) bool CTouchInterface::IsTouchDown(int32) {
    return touchDown;
}
__attribute__((weak)) void CTouchInterface::GetWidgetPosition(
    WidgetPositionIDs id, float& x, float& y, float& sx, float& sy) {
    if ((int32)id == 112) {
        x = 320.0f;
        y = 10.0f;
        sx = 5.0f;
        sy = 5.0f;
    } else {
        x = 100.0f + (float)id * 10.0f;
        y = 100.0f;
        sx = 20.0f;
        sy = 20.0f;
    }
}

__attribute__((weak)) bool CHID::IsReleased(HIDMapping) {
    return hidReleased;
}

__attribute__((weak)) void CFont::SetBackground(uint8, uint8) {}
__attribute__((weak)) void CFont::SetOrientation(uint8) {}
__attribute__((weak)) void CFont::SetCentreSize(float) {}
__attribute__((weak)) void CFont::SetProportional(uint8) {}
__attribute__((weak)) void CFont::SetEdge(int8) {}
__attribute__((weak)) void CFont::SetFontStyle(uint8) {}
__attribute__((weak)) void CFont::SetScale(float s) {
    lastFontScale = s;
}
__attribute__((weak)) void CFont::SetColor(CRGBA) {}
__attribute__((weak)) void CFont::SetDropColor(CRGBA) {}
__attribute__((weak)) float CFont::GetStringWidth(uint16*, uint8,
                                                 uint8) {
    return 10.0f;
}
__attribute__((weak)) float CFont::GetHeight(bool) { return 10.0f; }
__attribute__((weak)) void CFont::PrintString(float, float, uint16*) {
    printCount++;
}
__attribute__((weak)) void CFont::RenderFontBuffer() {}

__attribute__((weak)) void CFileMgr::SetDirMyDocuments() {
    setDirDocsCount++;
}
__attribute__((weak)) void CFileMgr::SetDir(char const*) {
    setDirCount++;
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFileForWriting(char const*) {
    openWriteCount++;
    return 42;
}
__attribute__((weak)) int32 CFileMgr::Write(unsigned long long,
                                            char* buf, int32 size) {
    fileWrites.append(buf, size);
    return size;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(unsigned long long) {
    closeFileCount++;
    return 0;
}

// ---- helpers -------------------------------------------------------
static CWidget fakeWidgets[190];
static void SetWidget(int32 id, bool cached) {
    CWidget* w = &fakeWidgets[id];
    std::memset((void*)w, 0, sizeof(*w));
    w->m_bCachedEnabled = cached;
    std::snprintf(fakeTextures[id].name,
                  sizeof(fakeTextures[id].name), "tex%d", id);
    w->m_Sprite.m_pTexture = &fakeTextures[id];
    CTouchInterface::m_pWidgets[id] = w;
}
static void ClearWidgets() {
    std::memset(CTouchInterface::m_pWidgets, 0,
                sizeof(CTouchInterface::m_pWidgets));
}
static void IsolateButton(CAdjustableHUD* hud, int32 keep) {
    for (int32 i = 0; i < 19; i++) {
        hud->m_AdjustableButtons[i].m_bEnabled = i == keep;
        hud->m_AdjustableButtons[i].m_nAdjustmentModeFlags = 3;
    }
}
static void ParkRects(CAdjustableHUD* hud) {
    hud->m_RectOnFoot = CRect(0, 20, 40, 0);
    hud->m_RectInCar = CRect(50, 20, 90, 0);
    hud->m_RectSave = CRect(600, 448, 640, 400);
    hud->m_RectCancel = CRect(0, 448, 40, 400);
    hud->m_RectRestoreDefaults = CRect(300, 20, 340, 0);
    hud->m_vecDragAnchor = CVector2D(0, 0);
    hud->m_vecCoords = CVector2D(0, 0);
}

int main() {
    rsGlobal.maximumWidth = 640;
    rsGlobal.maximumHeight = 448;
    for (int32 i = 0; i < 190; i++)
        std::snprintf(CTouchInterface::m_pszWidgetTextures[i], 128,
                      "wtex%d", i);
    for (int32 i = 0; i < 138; i++)
        CTouchInterface::m_pszWidgetPositionNames[i] = "POS";
    CTouchInterface::m_pszWidgetPositionNames[0] = "POS0";

    // Toggle on: ctor + Update with no touch.
    CAdjustableHUD::Toggle();
    CAdjustableHUD* hud = CAdjustableHUD::GetInstance();
    CHECK(hud != nullptr);
    CHECK(hud->GetMode() == 1);
    CHECK(hud->m_nSelectedButton == -1);
    CHECK(hud->m_nInitialTouchID == -1);
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.left, 80.0f);
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.top, 120.0f);
    CHECK(hud->m_AdjustableButtons[0].m_bEnabled);
    CHECK(!hud->m_AdjustableButtons[0].m_bShownAsRed);
    CHECK(hud->m_AdjustableButtons[2].m_bShownAsRed); // no widgets
    CHECK_F(hud->GetTopAreaHeight(), 15.0f);

    // Constrain.
    CVector2D pos(-10.0f, 1000.0f);
    hud->ConstrainToDraggableRegion(pos, 20.0f);
    CHECK_F(pos.x, 20.0f);
    CHECK_F(pos.y, 397.984f);
    pos = CVector2D(100.0f, 0.0f);
    hud->ConstrainToDraggableRegion(pos, 20.0f);
    CHECK_F(pos.y, 35.0f);

    // IsValidPosition.
    IsolateButton(hud, 0);
    hud->m_AdjustableButtons[0].m_RectScreen =
        CRect(80, 120, 120, 80);
    CVector2D out(0, 0);
    CHECK(!hud->IsValidPosition(CVector2D(130, 100), 40.0f, &out));
    CHECK_F(out.x, 100.0f);
    CHECK_F(out.y, 100.0f);
    CHECK(hud->IsValidPosition(CVector2D(200, 100), 40.0f, nullptr));

    // EnableButtons.
    ClearWidgets();
    SetWidget(21, true);
    SetWidget(22, true);
    SetSetting(3, 1);
    SetSetting(9, 1);
    hud->EnableButtons();
    CHECK(!hud->m_AdjustableButtons[2].m_bShownAsRed);
    CHECK(!hud->m_AdjustableButtons[3].m_bShownAsRed);
    CHECK(hud->m_AdjustableButtons[4].m_bShownAsRed);
    CHECK(!hud->m_AdjustableButtons[9].m_bShownAsRed);
    CHECK(hud->m_AdjustableButtons[6].m_bShownAsRed);
    SetSetting(3, 0);
    hud->EnableButtons();
    CHECK(hud->m_AdjustableButtons[13].m_bShownAsRed);
    CHECK(hud->m_AdjustableButtons[9].m_bShownAsRed);

    // SetTextures.
    ClearWidgets();
    SetSetting(3, 1);
    hud->SetTextures();
    CHECK(spriteTexture[&hud->m_AdjustableButtons[16].m_Sprite] ==
          "sprint");
    CHECK(spriteTexture[&hud->m_AdjustableButtons[9].m_Sprite] ==
          "hud_left");
    SetWidget(34, true);
    hud->SetTextures();
    CHECK(spriteTexture[&hud->m_AdjustableButtons[16].m_Sprite] ==
          "hud_swim");
    ClearWidgets();

    // SaveToDisk with one moved button.
    for (int32 i = 0; i < 19; i++) {
        float cx = 100.0f + (float)hud->m_AdjustableButtons[i]
                                 .m_WidgetPositionID *
                             10.0f;
        hud->m_AdjustableButtons[i].m_RectScreen =
            CRect(cx - 20, 120, cx + 20, 80);
    }
    hud->m_AdjustableButtons[0].m_RectScreen =
        CRect(176, 224, 224, 176);
    fileWrites.clear();
    hud->SaveToDisk();
    CHECK(fileWrites.find(";User defined touch control") == 0);
    CHECK(fileWrites.find(
              // Orig format has a space before ';' (batch46).
              "PositionAndScale 200, 200, SCALE_MEDIUM ; POS0\n") !=
          std::string::npos);
    CHECK(loadFromFileCount > 0);

    // RestoreDefaults recomputes current-mode rects.
    hud->m_nAdjustmentMode = 1;
    hud->RestoreDefaults();
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.left, 80.0f);
    CHECK(openWriteCount > 0 && closeFileCount > 0);

    // Selection, drag, tap-resize.
    IsolateButton(hud, 0);
    hud->m_AdjustableButtons[0].m_RectScreen =
        CRect(180, 220, 220, 180);
    ParkRects(hud);
    touchDown = true;
    pointerX = 200;
    pointerY = 200;
    hud->Update();
    CHECK(hud->m_nSelectedButton == 0);
    CHECK(!hud->m_bMovedButton);
    pointerX = 260;
    hud->Update();
    CHECK(hud->m_bMovedButton);
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.left, 240.0f);
    touchDown = false;
    hud->Update();
    CHECK(hud->m_nSelectedButton == -1);
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.left, 240.0f);
    touchDown = true;
    hud->Update();
    CHECK(hud->m_nSelectedButton == 0);
    touchDown = false;
    hud->Update(); // tap: scale 20 -> MEDIUM 24, half 24
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.left, 236.0f);
    CHECK_F(hud->m_AdjustableButtons[0].m_RectScreen.right, 284.0f);

    // Mode switch via InCar tab (rect parked at 50..90 x 0..20).
    touchDown = true;
    pointerX = 70;
    pointerY = 10;
    hud->Update();
    CHECK(hud->m_nInitialTouchID == 1);
    touchDown = false;
    hud->Update();
    CHECK(hud->GetMode() == 2);
    CHECK(navSounds > 0);

    // Draw.
    drawRectCount = 0;
    printCount = 0;
    spriteDrawCount = 0;
    hud->m_bOverlappingDialog = false;
    hud->Draw();
    CHECK_F(hud->m_RectOnFoot.left, 103.0f);
    CHECK_F(hud->m_RectOnFoot.right, 313.0f);
    CHECK_F(hud->m_RectSave.left, 576.0f);
    CHECK(drawRectCount == 1);
    CHECK(printCount == 5);
    CHECK(spriteDrawCount >= 2);
    hud->m_bOverlappingDialog = true;
    hud->Draw();
    CHECK(drawRectCount == 3);
    CHECK(printCount == 11);
    hud->m_bOverlappingDialog = false;

    // Queued exit with overlapping buttons: error, stays open.
    IsolateButton(hud, 0);
    hud->m_AdjustableButtons[1].m_bEnabled = true;
    hud->m_AdjustableButtons[0].m_RectScreen =
        CRect(180, 220, 220, 180);
    hud->m_AdjustableButtons[1].m_RectScreen =
        CRect(180, 220, 220, 180);
    ParkRects(hud);
    touchDown = true;
    pointerX = 620;
    pointerY = 420;
    hud->Update();
    CHECK(hud->m_nInitialTouchID == 2);
    touchDown = false;
    hud->Update();
    CHECK(hud->m_bOverlappingDialog);
    CHECK(hud->m_bQueuedExit);
    CHECK(errorSounds > 0);
    CHECK(CAdjustableHUD::GetInstance() == hud);

    // Fix overlap, queued exit succeeds and deletes the instance.
    hud->m_AdjustableButtons[1].m_bEnabled = false;
    hud->m_bQueuedExit = false;
    ParkRects(hud);
    touchDown = true;
    hud->Update();
    touchDown = false;
    hud->Update();
    CHECK(CAdjustableHUD::GetInstance() == nullptr);
    CHECK(backSounds > 0);

    if (failures == 0)
        std::printf("all adjustable hud tests passed\n");
    return failures ? 1 : 0;
}
