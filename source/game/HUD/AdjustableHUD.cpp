#include "AdjustableHUD.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CAdjustableHUD — FrontEnd/AdjustableHUD.cpp in the original.
// Reimplemented from the arm64 disassembly of the locked target
// build (SHA-256 12527bfd...): Toggle 0x33D350, ctor 0x33D3A4,
// Update 0x33DA60, dtor 0x33F790, SaveToDisk 0x33F8DC,
// EnableButtons 0x340270, SetTextures 0x340440,
// ConstrainToDraggableRegion 0x34085C, IsValidPosition 0x34094C,
// RestoreButtonPositions 0x340A08, RestoreDefaults 0x340AF0,
// Draw 0x340EA8, GetTopAreaHeight 0x341BAC.
// Status: reversed, NOT yet verified on device.
//
// Quirks kept (TERAMATI):
// - EnableButtons writes m_bShownAsRed (+0x2C), never m_bEnabled;
//   only a subset of buttons is touched.
// - The ctor leaves m_vecDragAnchor/m_vecCoords uninitialised.
// - The OS aspect (for the 30px wide-screen offset) and the
//   RsGlobal aspect (for the 1.8 scale averaging) are different
//   quantities; both are used as in the original. The original
//   re-evaluates OS_ScreenGetWidth/Height many times per rect
//   (and discards two pairs in GetTopAreaHeight/Constrain and in
//   the inlined copies inside Update); the discarded pairs are
//   kept, the repeated aspect evaluations are folded into one
//   per helper (call-count deviation only, values identical
//   while the OS size is constant within a frame).
// - Tap-to-resize clamps the centre x only from above.
// - Draw's font scale shrink is cumulative for the first labels
//   and non-cumulative for the last of each group.
// - Update uses the tab/save/cancel rects computed by the
//   previous Draw (default huge rects before the first Draw).

namespace adjext {
// External symbols not reversed in this TU (asm labels are the
// original mangled names, TERAMATI from the PLT/GOT).
uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 OS_ScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
int32 OS_SystemForm() asm("_Z13OS_SystemFormv");
void LIB_PointerGetCoordinates(int32 device, int32* x, int32* y,
                               float* z)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
int32 LIB_KeyboardPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
int32 LIB_KeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
void PlayNavSound() asm("_Z12PlayNavSoundv");
void PlaySelectSound() asm("_Z15PlaySelectSoundv");
void PlayErrorSound() asm("_Z14PlayErrorSoundv");
void PlayBackSound() asm("_Z13PlayBackSoundv");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");

// RsGlobal: only the screen size fields are claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
// MobileSettings::settings: Setting[37], size 0x28, value int32
// at +0x10 (TERAMATI). Setting 3 at +0x88, setting 9 at +0x178.
extern uint8 mobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern int32 lastDevice asm("lastDevice");
} // namespace adjext

// TU globals from .data in the original (values TERAMATI).
int32 WidgetIDs[19] = {0, 1, 21, 22, 29, 69, 2,  3,  4, 5,
                       6, 7, 18, 16, 17, 11, 31, 8, 12};
int32 PositionIDs[19] = {0, 14, 15, 16, 17, 38, 2,  4,  12, 5,
                         6, 7,  13, 10, 11, 1,  3,  9,  110};
int32 nAdjustmentModeFlags[19] = {3, 1, 1, 1, 1, 3, 2, 2, 2, 2,
                                  2, 2, 2, 2, 2, 2, 1, 1, 2};

CAdjustableHUD* CAdjustableHUD::m_pInstance = nullptr;

static bool bUsedKeyboard; // _ZL13bUsedKeyboard

namespace {

float ScreenW() { return (float)adjext::RsGlobal.maximumWidth; }
float ScreenH() { return (float)adjext::RsGlobal.maximumHeight; }

// (W - A) / 640 with A = 30 on very wide OS screens.
float PlainX() {
    float aspect = (float)adjext::OS_ScreenGetWidth() /
                   (float)adjext::OS_ScreenGetHeight();
    float a = aspect > 1.9f ? 30.0f : 0.0f;
    return (ScreenW() - a) / 640.0f;
}

// Button half-size factor: averaged with H/448 on wide
// RsGlobal aspects (note: different aspect than PlainX's).
float ScaleFactor() {
    float plain = PlainX();
    if (ScreenW() / ScreenH() > 1.8f)
        return (plain + ScreenH() / 448.0f) * 0.5f;
    return plain;
}

CRect RectFromOriginScale(float originX, float originY, float scaleX,
                          float scaleY) {
    float cx = originX * PlainX();
    float cy = originY * (ScreenH() / 448.0f);
    float f = ScaleFactor();
    return CRect(cx - scaleX * f, cy + scaleY * f, cx + scaleX * f,
                 cy - scaleY * f);
}

CRect DefaultButtonRect(int32 positionID) {
    float ox = 0.0f, oy = 0.0f, sx = 0.0f, sy = 0.0f;
    CTouchInterface::GetWidgetPosition(
        (CTouchInterface::WidgetPositionIDs)positionID, ox, oy, sx,
        sy);
    return RectFromOriginScale(ox, oy, sx, sy);
}

bool WidgetCached(int32 id) {
    CWidget* w = CTouchInterface::m_pWidgets[id];
    return w != nullptr && w->m_bCachedEnabled;
}

// RwTexture name at +0x20 (TERAMATI, cf. Widget.cpp).
char* WidgetTextureName(CWidget* w) {
    void* tex = w->m_Sprite.m_pTexture;
    return tex ? (char*)tex + 0x20 : nullptr;
}
char* CachedTextureName(int32 id) {
    return WidgetTextureName(CTouchInterface::m_pWidgets[id]);
}

int32 SettingValue(int32 index) {
    int32 v;
    std::memcpy(&v, adjext::mobileSettings + index * 0x28 + 0x10,
                sizeof(v));
    return v;
}

float CenterX(CRect const& r) { return (r.left + r.right) * 0.5f; }
float CenterY(CRect const& r) { return (r.top + r.bottom) * 0.5f; }

// Scale table (wide / narrow), descending.
struct ScaleEntry {
    float wide;
    float narrow;
    char const* name;
};
ScaleEntry const kScales[8] = {
    {35.7f, 42.0f, "SCALE_LARGEST_PHONE"},
    {30.6f, 36.0f, "SCALE_LARGEST"},
    {27.2f, 32.0f, "SCALE_LARGER"},
    {24.65f, 29.0f, "SCALE_LARGE"},
    {20.4f, 24.0f, "SCALE_MEDIUM"},
    {14.45f, 17.0f, "SCALE_SMALL"},
    {11.9f, 14.0f, "SCALE_SMALLER"},
    {9.775f, 11.5f, "SCALE_SMALLEST"},
};
float ScaleValue(ScaleEntry const& e) {
    float aspect = (float)adjext::OS_ScreenGetWidth() /
                   (float)adjext::OS_ScreenGetHeight();
    return aspect > 1.9f ? e.wide : e.narrow;
}

} // namespace

// 0x33D350.
void CAdjustableHUD::Toggle() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    } else {
        m_pInstance = new CAdjustableHUD();
    }
}

// 0x33D3A4. Member rects/sprites are default-constructed first
// (38 CSprite2d ctors), then the body below. m_vecDragAnchor and
// m_vecCoords are deliberately not initialised (quirk).
CAdjustableHUD::CAdjustableHUD() {
    int32 mode = 1;
    if (adjext::FindPlayerPed(-1)) {
        void* ped = adjext::FindPlayerPed(-1);
        // ped+0x54C == 50 means in a vehicle (INFERENSI).
        if (*(int32*)((uint8*)ped + 0x54C) == 50)
            mode = 2;
    }
    m_nAdjustmentMode = mode;
    m_nSelectedButton = -1;
    m_nInitialTouchID = -1;
    m_vecDragOffset = CVector2D(0.0f, 0.0f);
    m_bMovedButton = false;
    m_bOverlappingDialog = false;
    m_bQueuedExit = false;

    TextureDatabaseRuntime* db = CTouchInterface::LoadTextureDB();
    for (int32 i = 0; i < 19; i++) {
        AdjustableButton& b = m_AdjustableButtons[i];
        b.m_RectScreen = DefaultButtonRect(PositionIDs[i]);
        m_SavedButtonPositions[i] = b.m_RectScreen;
        b.m_WidgetID = (CTouchInterface::WidgetIDs)WidgetIDs[i];
        b.m_WidgetPositionID =
            (CTouchInterface::WidgetPositionIDs)PositionIDs[i];
        b.m_bShownAsRed = false;
        b.m_bEnabled = true;
        b.m_nAdjustmentModeFlags = nAdjustmentModeFlags[i];
        b.m_Sprite.SetTexture(
            CTouchInterface::m_pszWidgetTextures[WidgetIDs[i]]);
    }
    CTouchInterface::UnloadTextureDB(db);
    Update();
}

// 0x33F790. Member sprites destruct in reverse order after this.
CAdjustableHUD::~CAdjustableHUD() { SaveToDisk(); }

// 0x340A08.
void CAdjustableHUD::RestoreButtonPositions() {
    for (int32 i = 0; i < 19; i++)
        m_AdjustableButtons[i].m_RectScreen = m_SavedButtonPositions[i];
}

// 0x341BAC. Returns scaleX + originY * H/448 for the player-info
// widget position (112); the two OS size pairs are discarded in
// the original (quirk kept).
float CAdjustableHUD::GetTopAreaHeight() {
    float ox = 0.0f, oy = 0.0f, sx = 0.0f, sy = 0.0f;
    CTouchInterface::GetWidgetPosition(
        CTouchInterface::WIDGET_POSITION_PLAYER_INFO, ox, oy, sx, sy);
    (void)adjext::OS_ScreenGetWidth();
    (void)adjext::OS_ScreenGetHeight();
    (void)adjext::OS_ScreenGetWidth();
    (void)adjext::OS_ScreenGetHeight();
    return sx + oy * (ScreenH() / 448.0f);
}

// 0x34085C. half is the button half-width. The x clamp uses the
// full width (no wide-screen offset, TERAMATI).
void CAdjustableHUD::ConstrainToDraggableRegion(CVector2D& pos,
                                                float half) {
    float w = ScreenW();
    float h = ScreenH();
    pos.x = std::fmin(std::fmax(pos.x, half), w - half);
    float upper = std::fmin((h - half) + h * -0.067f, h - half);
    float lower = GetTopAreaHeight() + half;
    pos.y = std::fmin(std::fmax(pos.y, lower), upper);
}

// 0x34094C. width is the full button width; out (if given) gets
// the centre of the nearest overlapping button.
bool CAdjustableHUD::IsValidPosition(CVector2D const& center,
                                     float width, CVector2D* out) {
    float best = 999999.875f;
    for (int32 i = 0; i < 19; i++) {
        if (i == m_nSelectedButton)
            continue;
        AdjustableButton const& b = m_AdjustableButtons[i];
        if (!b.m_bEnabled)
            continue;
        if (!(b.m_nAdjustmentModeFlags & m_nAdjustmentMode))
            continue;
        CVector2D other(CenterX(b.m_RectScreen),
                        CenterY(b.m_RectScreen));
        float dx = other.x - center.x;
        float dy = other.y - center.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        float threshold =
            std::fabs(b.m_RectScreen.right - b.m_RectScreen.left) *
                0.5f +
            width * 0.5f;
        if (dist < threshold && dist < best) {
            best = dist;
            if (out)
                *out = other;
        }
    }
    return best == 999999.875f;
}

// 0x340270. Writes m_bShownAsRed for a subset of buttons based
// on which real widgets are currently cached-enabled (quirk:
// the name says enable, the byte is the red flag).
void CAdjustableHUD::EnableButtons() {
    AdjustableButton* b = m_AdjustableButtons;
    b[2].m_bShownAsRed = !WidgetCached(21) && !WidgetCached(33);
    b[3].m_bShownAsRed = !WidgetCached(22);
    b[4].m_bShownAsRed = !WidgetCached(29);
    b[5].m_bShownAsRed = !WidgetCached(69) && !WidgetCached(71) &&
                         !WidgetCached(70) && !WidgetCached(72) &&
                         !WidgetCached(28);
    bool red13 = !WidgetCached(16) && !WidgetCached(26);
    b[13].m_bShownAsRed = red13;
    bool red14 = !WidgetCached(17) && !WidgetCached(27);
    b[14].m_bShownAsRed = red14;
    int32 setting3 = SettingValue(3);
    b[9].m_bShownAsRed = setting3 != 1;
    b[10].m_bShownAsRed = setting3 != 1;
    if (WidgetCached(50))
        b[9].m_bShownAsRed = false;
    if (WidgetCached(51))
        b[10].m_bShownAsRed = false;
    b[18].m_bShownAsRed = !WidgetCached(12);
    bool redSteer = SettingValue(9) != 0;
    b[6].m_bShownAsRed = redSteer;
    b[7].m_bShownAsRed = redSteer;
    b[16].m_bShownAsRed = redSteer;
    if (setting3 != 1) {
        b[9].m_bShownAsRed = red13;
        b[10].m_bShownAsRed = red14;
        b[13].m_bShownAsRed = true;
        b[14].m_bShownAsRed = true;
    }
}

// 0x340440. Overwrites a subset of button sprites each Update;
// button 2 is left untouched when neither widget is cached, and
// button 0's first two branches both require mode 1 (TERAMATI).
void CAdjustableHUD::SetTextures() {
    TextureDatabaseRuntime* db = CTouchInterface::LoadTextureDB();
    AdjustableButton* b = m_AdjustableButtons;
    char (*textures)[128] = CTouchInterface::m_pszWidgetTextures;

    if (WidgetCached(1))
        b[1].m_Sprite.SetTexture(CachedTextureName(1));
    else if (WidgetCached(15))
        b[1].m_Sprite.SetTexture(CachedTextureName(15));
    else
        b[1].m_Sprite.SetTexture(textures[19]);

    if (WidgetCached(33))
        b[2].m_Sprite.SetTexture(CachedTextureName(33));
    else if (WidgetCached(21))
        b[2].m_Sprite.SetTexture(CachedTextureName(21));

    b[4].m_Sprite.SetTexture(textures[29]);

    if (WidgetCached(28))
        b[5].m_Sprite.SetTexture(CachedTextureName(28));
    else if (WidgetCached(71))
        b[5].m_Sprite.SetTexture(CachedTextureName(71));
    else if (WidgetCached(72))
        b[5].m_Sprite.SetTexture(CachedTextureName(72));
    else
        b[5].m_Sprite.SetTexture(textures[69]);

    b[15].m_Sprite.SetTexture(textures[11]);
    if (WidgetCached(30))
        b[15].m_Sprite.SetTexture(textures[30]);
    if (WidgetCached(24))
        b[15].m_Sprite.SetTexture(textures[24]);
    if (WidgetCached(44))
        b[15].m_Sprite.SetTexture(textures[44]);

    b[8].m_Sprite.SetTexture(textures[4]);
    if (WidgetCached(45))
        b[8].m_Sprite.SetTexture(textures[45]);
    if (WidgetCached(67))
        b[8].m_Sprite.SetTexture(textures[67]);

    if (WidgetCached(14) && m_nAdjustmentMode == 1)
        b[0].m_Sprite.SetTexture(CachedTextureName(14));
    else if (WidgetCached(73) && m_nAdjustmentMode == 1)
        b[0].m_Sprite.SetTexture(CachedTextureName(73));
    else if (CTouchInterface::m_pWidgets[0])
        b[0].m_Sprite.SetTexture(
            WidgetTextureName(CTouchInterface::m_pWidgets[0]));

    b[16].m_SpriteBackground.SetTexture((char*)"hud_circle");
    b[16].m_Sprite.SetTexture(
        (char*)(WidgetCached(34) ? "hud_swim" : "sprint"));

    if (WidgetCached(26))
        b[13].m_Sprite.SetTexture(CachedTextureName(26));
    else if (CTouchInterface::m_pWidgets[16])
        b[13].m_Sprite.SetTexture(
            WidgetTextureName(CTouchInterface::m_pWidgets[16]));

    if (WidgetCached(27))
        b[14].m_Sprite.SetTexture(CachedTextureName(27));
    else if (CTouchInterface::m_pWidgets[17])
        b[14].m_Sprite.SetTexture(
            WidgetTextureName(CTouchInterface::m_pWidgets[17]));

    if (SettingValue(3) == 1) {
        b[9].m_Sprite.SetTexture((char*)"hud_left");
        b[10].m_Sprite.SetTexture((char*)"hud_right");
        b[13].m_Sprite.SetTexture((char*)"leftshoot");
        b[14].m_Sprite.SetTexture((char*)"shoot");
    } else {
        b[9].m_Sprite.SetTexture((char*)"leftshoot");
        b[10].m_Sprite.SetTexture((char*)"shoot");
        b[13].m_Sprite.SetTexture((char*)"hud_tank_left");
        b[14].m_Sprite.SetTexture((char*)"hud_tank_right");
    }

    if (WidgetCached(50)) {
        b[9].m_SpriteBackground.SetTexture((char*)"");
        b[9].m_Sprite.SetTexture((char*)"hud_plus");
    }
    if (WidgetCached(51)) {
        b[10].m_SpriteBackground.SetTexture((char*)"");
        b[10].m_Sprite.SetTexture((char*)"hud_minus");
    }

    CTouchInterface::UnloadTextureDB(db);
}

// 0x340AF0. Truncates Adjustable.cfg, reloads defaults, and
// recomputes the rects of buttons in the current mode (saved
// positions are not updated, quirk).
void CAdjustableHUD::RestoreDefaults() {
    CFileMgr::SetDirMyDocuments();
    unsigned long long file =
        CFileMgr::OpenFileForWriting("Adjustable.cfg");
    CFileMgr::CloseFile(file);
    CFileMgr::SetDir("");
    CTouchInterface::LoadDefaultConfigFile();
    CTouchInterface::LoadFromFile("Adjustable.cfg", false);
    for (int32 i = 0; i < 19; i++) {
        AdjustableButton& b = m_AdjustableButtons[i];
        if (b.m_nAdjustmentModeFlags & m_nAdjustmentMode)
            b.m_RectScreen = DefaultButtonRect(PositionIDs[i]);
    }
}

// 0x33F8DC. Writes only buttons whose rect differs (exact float
// compare) from the default rect, then reloads the file.
void CAdjustableHUD::SaveToDisk() {
    CTouchInterface::LoadDefaultConfigFile();
    CFileMgr::SetDirMyDocuments();
    unsigned long long file =
        CFileMgr::OpenFileForWriting("Adjustable.cfg");
    char buf[512];
    std::strcpy(buf,
                ";User defined touch control placement. This file "
                "contains only positions that have\n; been modified "
                "by the user and is loaded on top of the defaults "
                "file.\n");
    CFileMgr::Write(file, buf, (int32)std::strlen(buf));

    for (int32 i = 0; i < 19; i++) {
        AdjustableButton const& b = m_AdjustableButtons[i];
        CRect def = DefaultButtonRect(b.m_WidgetPositionID);
        CRect const& r = b.m_RectScreen;
        if (r.left == def.left && r.bottom == def.bottom &&
            r.right == def.right && r.top == def.top)
            continue;
        float scale =
            std::fabs(r.right - r.left) / PlainX() * 0.5f;
        float bestDiff = 999.9f;
        char const* scaleName = "ERROR";
        for (ScaleEntry const& e : kScales) {
            float diff = std::fabs(scale - ScaleValue(e));
            if (diff < bestDiff) {
                bestDiff = diff;
                scaleName = e.name;
            }
        }
        int32 centerX =
            (int32)(((r.left + r.right) * 0.5f) / PlainX());
        int32 centerY = (int32)(((r.top + r.bottom) * 0.5f) /
                                (ScreenH() / 448.0f));
        std::sprintf(buf, "PositionAndScale %d, %d, %s ; %s\n",
                     centerX, centerY, scaleName,
                     CTouchInterface::m_pszWidgetPositionNames
                         [b.m_WidgetPositionID]);
        CFileMgr::Write(file, buf, (int32)std::strlen(buf));
    }

    CFileMgr::CloseFile(file);
    CFileMgr::SetDir("");
    CTouchInterface::LoadFromFile("Adjustable.cfg", false);
    if (CTouchInterface::m_pWidgets[0])
        CTouchInterface::RepositionAdjustableWidgets();
}

namespace {

// Push-away search shared by the resize and drag paths (inlined
// three times in the original): step from the overlapping
// button's centre towards target in W*0.002 increments, up to
// 100 attempts, applying the first valid centre.
bool PushAway(CAdjustableHUD* hud, CVector2D other, CVector2D target,
              float half, CVector2D& result) {
    float dx = target.x - other.x;
    float dy = target.y - other.y;
    float len2 = dx * dx + dy * dy;
    if (len2 > 0.0f) {
        float inv = 1.0f / std::sqrt(len2);
        dx *= inv;
        dy *= inv;
    } else {
        dx = 1.0f; // dy left as-is (TERAMATI in the drag copy)
    }
    for (int32 iter = 0; iter <= 99; iter++) {
        float step = ScreenW() * 0.002f * (float)iter;
        CVector2D candidate(other.x + dx * step,
                            other.y + dy * step);
        hud->ConstrainToDraggableRegion(candidate, half);
        if (hud->IsValidPosition(candidate, half * 2.0f, nullptr)) {
            result = candidate;
            return true;
        }
    }
    return false;
}

void ApplyCenter(AdjustableButton& b, CVector2D center, float half) {
    b.m_RectScreen = CRect(center.x - half, center.y + half,
                           center.x + half, center.y - half);
}

bool Inside(CVector2D coords, CRect const& rect) {
    return CWidget::IsInsideRect(coords, rect);
}

} // namespace

// 0x33DA60.
void CAdjustableHUD::Update() {
    EnableButtons();
    SetTextures();

    if (CTouchInterface::IsTouchDown(adjext::lastDevice)) {
        m_bOverlappingDialog = false;
        int32 ix = 0, iy = 0;
        adjext::LIB_PointerGetCoordinates(adjext::lastDevice, &ix,
                                          &iy, nullptr);
        m_vecCoords = CVector2D((float)ix, (float)iy);
        if (m_nInitialTouchID == -1) {
            if (Inside(m_vecCoords, m_RectSave))
                m_nInitialTouchID = 2;
            else if (Inside(m_vecCoords, m_RectCancel))
                m_nInitialTouchID = 3;
            else if (Inside(m_vecCoords, m_RectRestoreDefaults))
                m_nInitialTouchID = 4;
            else if (Inside(m_vecCoords, m_RectOnFoot))
                m_nInitialTouchID = 0;
            else if (Inside(m_vecCoords, m_RectInCar))
                m_nInitialTouchID = 1;
        }

        if (m_nSelectedButton == -1) {
            m_vecDragAnchor = m_vecCoords;
            for (int32 i = 0; i < 19; i++) {
                AdjustableButton const& b = m_AdjustableButtons[i];
                if (!(b.m_nAdjustmentModeFlags & m_nAdjustmentMode))
                    continue;
                CVector2D center(CenterX(b.m_RectScreen),
                                 CenterY(b.m_RectScreen));
                float dx = center.x - m_vecCoords.x;
                float dy = center.y - m_vecCoords.y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist < std::fabs(b.m_RectScreen.right -
                                     b.m_RectScreen.left) *
                               0.5f) {
                    m_nSelectedButton = i;
                    m_vecDragOffset =
                        CVector2D(center.x - m_vecCoords.x,
                                  center.y - m_vecCoords.y);
                    m_bMovedButton = false;
                    break;
                }
            }
        } else {
            AdjustableButton& b =
                m_AdjustableButtons[m_nSelectedButton];
            CRect rect = b.m_RectScreen;
            if (adjext::LIB_KeyboardPressed(0x51) ||
                adjext::LIB_KeyboardPressed(0x2A)) {
                rect.left -= 1.0f;
                rect.right -= 1.0f;
                bUsedKeyboard = true;
            }
            if (adjext::LIB_KeyboardPressed(0x52) ||
                adjext::LIB_KeyboardPressed(0x2C)) {
                rect.left += 1.0f;
                rect.right += 1.0f;
                bUsedKeyboard = true;
            }
            if (adjext::LIB_KeyboardPressed(0x4F) ||
                adjext::LIB_KeyboardPressed(0x1D)) {
                rect.top -= 1.0f;
                rect.bottom -= 1.0f;
                bUsedKeyboard = true;
            }
            bool lastKey = adjext::LIB_KeyboardPressed(0x50) ||
                           adjext::LIB_KeyboardPressed(0x2B);
            if (lastKey) {
                rect.top += 1.0f;
                rect.bottom += 1.0f;
                bUsedKeyboard = true;
            }
            if (lastKey || bUsedKeyboard) {
                float half =
                    std::fabs(rect.right - rect.left) * 0.5f;
                CVector2D center(CenterX(rect), CenterY(rect));
                ConstrainToDraggableRegion(center, half);
                if (IsValidPosition(center, half * 2.0f, nullptr))
                    ApplyCenter(b, center, half);
            }

            float dx = m_vecCoords.x - m_vecDragAnchor.x;
            float dy = m_vecCoords.y - m_vecDragAnchor.y;
            if (std::sqrt(dx * dx + dy * dy) > ScreenW() * 0.0025f)
                m_bMovedButton = true;
            if (m_bMovedButton) {
                float half = std::fabs(b.m_RectScreen.right -
                                       b.m_RectScreen.left) *
                             0.5f;
                CVector2D target(m_vecCoords.x + m_vecDragOffset.x,
                                 m_vecCoords.y + m_vecDragOffset.y);
                CVector2D center = target;
                ConstrainToDraggableRegion(center, half);
                CVector2D other(0.0f, 0.0f);
                if (IsValidPosition(center, half * 2.0f, &other)) {
                    ApplyCenter(b, center, half);
                } else if (PushAway(this, other, target, half,
                                    center)) {
                    ApplyCenter(b, center, half);
                }
            }
        }
    } else {
        // Touch released (coords are from the last touch-down).
        if (m_nInitialTouchID == 2 &&
            Inside(m_vecCoords, m_RectSave)) {
            m_bQueuedExit = true;
        } else if ((m_nInitialTouchID == 3 &&
                    Inside(m_vecCoords, m_RectCancel)) ||
                   CHID::IsReleased(HID_MAPPING_MENU_BACK)) {
            RestoreButtonPositions();
            m_bQueuedExit = true;
        } else if (m_nInitialTouchID == 4 &&
                   Inside(m_vecCoords, m_RectRestoreDefaults)) {
            RestoreDefaults();
            adjext::PlaySelectSound();
        } else if (m_nInitialTouchID == 0) {
            if (Inside(m_vecCoords, m_RectOnFoot) &&
                m_nAdjustmentMode != 1) {
                adjext::PlayNavSound();
                m_nAdjustmentMode = 1;
            }
        } else if (m_nInitialTouchID == 1) {
            if (Inside(m_vecCoords, m_RectInCar) &&
                m_nAdjustmentMode != 2) {
                adjext::PlayNavSound();
                m_nAdjustmentMode = 2;
            }
        }

        int32 selected = m_nSelectedButton;
        m_nInitialTouchID = -1;
        if (selected != -1 && !m_bMovedButton) {
            if (bUsedKeyboard) {
                bUsedKeyboard = false;
            } else {
                // Tap: cycle to the next larger scale, wrapping
                // from the largest back to the smallest. Phones
                // (form 1) include SCALE_LARGEST_PHONE.
                AdjustableButton& b = m_AdjustableButtons[selected];
                float scale = std::fabs(b.m_RectScreen.right -
                                        b.m_RectScreen.left) /
                              PlainX() * 0.5f;
                int32 start =
                    adjext::OS_SystemForm() == 1 ? 0 : 1;
                float bestDiff = 999.9f;
                float newScale = 0.0f;
                for (int32 i = start; i < 8; i++) {
                    float diff =
                        std::fabs(scale - ScaleValue(kScales[i]));
                    if (diff < bestDiff) {
                        bestDiff = diff;
                        newScale = ScaleValue(
                            i == start ? kScales[7] : kScales[i - 1]);
                    }
                }
                float half = newScale * PlainX();
                CVector2D center(CenterX(b.m_RectScreen),
                                 CenterY(b.m_RectScreen));
                center.x = std::fmin(center.x, ScreenW() - half);
                float upper = std::fmin(
                    (ScreenH() - half) + ScreenH() * -0.067f,
                    ScreenH() - half);
                center.y = std::fmin(
                    std::fmax(center.y, GetTopAreaHeight() + half),
                    upper);
                CVector2D other(0.0f, 0.0f);
                if (IsValidPosition(center, half * 2.0f, &other)) {
                    ApplyCenter(b, center, half);
                } else if (PushAway(this, other, m_vecCoords, half,
                                    center)) {
                    ApplyCenter(b, center, half);
                }
            }
        }
        m_nSelectedButton = -1;
    }

    if (m_bQueuedExit) {
        for (int32 mode = 1; mode <= 2; mode++) {
            m_nAdjustmentMode = mode;
            for (int32 i = 0; i < 19; i++) {
                m_nSelectedButton = i;
                AdjustableButton const& b = m_AdjustableButtons[i];
                if (!b.m_bEnabled)
                    continue;
                if (!(b.m_nAdjustmentModeFlags & (1 << (mode - 1))))
                    continue;
                CVector2D center(CenterX(b.m_RectScreen),
                                 CenterY(b.m_RectScreen));
                float width =
                    std::fabs(b.m_RectScreen.right -
                              b.m_RectScreen.left);
                if (!IsValidPosition(center, width, nullptr)) {
                    m_nSelectedButton = -1;
                    m_bOverlappingDialog = true;
                    m_bQueuedExit = true;
                    adjext::PlayErrorSound();
                    return;
                }
            }
        }
        Toggle();
        adjext::PlayBackSound();
    }

    if (adjext::LIB_KeyboardState(0) == 0) {
        RestoreButtonPositions();
        m_bQueuedExit = true;
    }
}

namespace {

void ShrinkScale(char const* key, CRect const& rect, float& scale,
                 bool cumulative) {
    uint16* text = TheText.Get(key);
    if (!text)
        return;
    float width = CFont::GetStringWidth(text, 1, 0);
    float limit = std::fabs(rect.right - rect.left) * 0.875f;
    if (width > limit) {
        if (cumulative) {
            scale *= limit / width;
            CFont::SetScale(scale);
        } else {
            CFont::SetScale(scale * (limit / width));
        }
    }
}

void PrintLabel(char const* key, CRect const& rect) {
    float x = CenterX(rect);
    float y = CenterY(rect) - CFont::GetHeight(false) * 0.5f;
    CFont::PrintString(x, y, TheText.Get(key));
    CFont::RenderFontBuffer();
}

} // namespace

// 0x340EA8.
void CAdjustableHUD::Draw() {
    float plain = PlainX();
    float yFactor = ScreenH() / 448.0f;
    m_RectOnFoot = CRect(320.0f * plain - 217.0f * plain,
                         70.0f * yFactor + 18.0f * plain,
                         320.0f * plain - 7.0f * plain,
                         70.0f * yFactor - 18.0f * plain);
    m_RectInCar = CRect(320.0f * plain + 7.0f * plain,
                        70.0f * yFactor + 18.0f * plain,
                        320.0f * plain + 217.0f * plain,
                        70.0f * yFactor - 18.0f * plain);
    m_RectRestoreDefaults =
        CRect(320.0f * plain - 105.0f * plain,
              30.0f * yFactor + 18.0f * plain,
              320.0f * plain + 105.0f * plain,
              30.0f * yFactor - 18.0f * plain);

    CSprite2d::DrawRect(
        m_nAdjustmentMode == 1 ? m_RectOnFoot : m_RectInCar,
        CRGBA(240, 240, 240, 102), CRGBA(153, 204, 153, 102),
        CRGBA(153, 204, 153, 50), CRGBA(153, 204, 153, 50));
    CWidget::DrawTitleSafeArea();

    CFont::SetBackground(0, 0);
    CFont::SetOrientation(0);
    CFont::SetCentreSize(
        std::fabs(m_RectOnFoot.right - m_RectOnFoot.left) * 0.875f);
    CFont::SetProportional(1);
    CFont::SetEdge(1);
    CFont::SetFontStyle(2);
    float scale =
        std::fabs(m_RectOnFoot.top - m_RectOnFoot.bottom) * 0.03f;
    CFont::SetScale(scale);
    ShrinkScale("HUD_FOT", m_RectOnFoot, scale, true);
    ShrinkScale("HUD_VEH", m_RectInCar, scale, true);
    ShrinkScale("HUD_DEF", m_RectRestoreDefaults, scale, false);
    CFont::SetColor(CRGBA(255, 255, 255, 255));
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    PrintLabel("HUD_FOT", m_RectOnFoot);
    PrintLabel("HUD_VEH", m_RectInCar);
    PrintLabel("HUD_DEF", m_RectRestoreDefaults);

    float w = ScreenW();
    float h = ScreenH();
    float bottom = h + h * -0.067f;
    m_RectCancel = CRect(0.0f, h, w * 0.1f, bottom);
    m_RectSave = CRect(w - w * 0.1f, h, w, bottom);
    CFont::SetFontStyle(0);
    scale = std::fabs(m_RectSave.top - m_RectSave.bottom) * 0.0375f;
    CFont::SetScale(scale);
    ShrinkScale("HUD_SAV", m_RectSave, scale, true);
    ShrinkScale("HUD_CAN", m_RectCancel, scale, false);
    PrintLabel("HUD_SAV", m_RectSave);
    PrintLabel("HUD_CAN", m_RectCancel);

    static CRGBA offColor(255, 80, 80, 255);
    static CRGBA highlightColor(240, 240, 240, 255);
    for (int32 i = 0; i < 19; i++) {
        AdjustableButton& b = m_AdjustableButtons[i];
        if (!b.m_bEnabled)
            continue;
        if (!(b.m_nAdjustmentModeFlags & m_nAdjustmentMode))
            continue;
        CRect shifted(b.m_RectScreen.left + 2.0f,
                      b.m_RectScreen.top + 2.0f,
                      b.m_RectScreen.right + 2.0f,
                      b.m_RectScreen.bottom + 2.0f);
        CRGBA color = b.m_bShownAsRed
                          ? offColor
                          : (i == m_nSelectedButton
                                 ? highlightColor
                                 : CRGBA(255, 255, 255, 255));
        if (b.m_SpriteBackground.m_pTexture) {
            b.m_SpriteBackground.Draw(shifted,
                                      CRGBA(0, 0, 0, 255));
            b.m_SpriteBackground.Draw(b.m_RectScreen, color);
        }
        b.m_Sprite.Draw(shifted, CRGBA(0, 0, 0, 255));
        b.m_Sprite.Draw(b.m_RectScreen, color);
    }

    if (m_bOverlappingDialog) {
        float p = PlainX();
        m_RectOverlapDialog =
            CRect(w * 0.5f - 120.0f * p, h * 0.5f + 35.7f * p,
                  w * 0.5f + 120.0f * p, h * 0.5f - 35.7f * p);
        CSprite2d::DrawRect(m_RectOverlapDialog,
                            CRGBA(0, 0, 0, 64), CRGBA(0, 0, 0, 64),
                            CRGBA(0, 0, 0, 192), CRGBA(0, 0, 0, 192));
        CFont::SetFontStyle(2);
        CFont::SetCentreSize(
            std::fabs(m_RectOverlapDialog.right -
                      m_RectOverlapDialog.left) *
            0.875f);
        CFont::SetColor(CRGBA(240, 240, 240, 255));
        CFont::SetDropColor(CRGBA(0, 0, 0, 255));
        scale = std::fabs(m_RectOverlapDialog.top -
                          m_RectOverlapDialog.bottom) *
                0.00625f;
        CFont::SetScale(scale);
        // Width check uses HUD_FOT, not HUD_OVR (quirk).
        ShrinkScale("HUD_FOT", m_RectOverlapDialog, scale, false);
        float x = w * 0.5f;
        float y = h * 0.5f - CFont::GetHeight(false) * 2.5f;
        CFont::PrintString(x, y, TheText.Get("HUD_OVR"));
        CFont::RenderFontBuffer();
    }
}
