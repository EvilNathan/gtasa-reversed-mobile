// SelectScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 1401). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - GetMenuLeft/GetMenuRight keep the original arithmetic
//   sequence (including the w * -0.0f term in GetMenuRight);
//   algebraically 320 -/+ 240 * width / height, clamped to
//   [20, 630] on the respective side.
// - Render calls GetMenuLeft twice for the title width and
//   three times per item; the int argument is unused.
// - Update: after a pointer hover change it writes
//   pointerState[device] (not pointerPress) 0 -> 1; the
//   scissor test treats the item centre outside the rect as
//   hover-blocking; opacity is stored before clamping to 1.
// - SettingSelection::HandleInput: increment and decrement
//   can both fire in one frame; the slider report fires when
//   curMoveReq starts from 0, not when the value changes.
// - OnSocialClub discards the IsSCCloudAvailable() result;
//   OnRestoreDefaults picks the telemetry stat by titleTag
//   string compare and does nothing for other tags.
// - The highlight quad alpha uses 255 for the top colours and
//   127 for the bottom colours, then scales by opacity.
#include "SelectScreen.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// ---- external types/functions (minimal, asm-labelled) ----
struct RsGlobalType {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};

namespace {

extern "C" {
bool BackPressed() asm("_Z11BackPressedv");
bool DownPressed() asm("_Z11DownPressedv");
bool UpPressed() asm("_Z9UpPressedv");
bool LeftPressed() asm("_Z11LeftPressedv");
bool RightPressed() asm("_Z12RightPressedv");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
bool IsSCCloudAvailable() asm("_Z18IsSCCloudAvailablev");
void AddMenuStat(int32 stat, int32 value)
    asm("_Z11AddMenuStat8MenuStati");
void SetAndroidPaused(int32 paused) asm("_Z16SetAndroidPausedi");
// Import from libSCAnd.so (UND in libGTASA; spelling CLub
// is the original dynsym name in both libraries).
void EnterSocialCLub() asm("_Z15EnterSocialCLubv");
void MenuApplyAudioSettings() asm("_Z23Menu_ApplyAudioSettingsv");
int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
double OSTimeAccurate() asm("_Z15OS_TimeAccuratev");
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool CHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool CHIDIsPressedPositive(int32 mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
bool CHIDIsPressedNegative(int32 mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
void CTouchInterfaceSetupLayoutObjects()
    asm("_ZN15CTouchInterface18SetupLayoutObjectsEv");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void CAudioEngineRetuneRadio(void* self, int8 station)
    asm("_ZN12CAudioEngine11RetuneRadioEa");
void CAEAudioHardwareSetHRTF(void* self, int32 value)
    asm("_ZN16CAEAudioHardware7SetHRTFEi");
void CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void CWidgetSetScissor(CRect& rect)
    asm("_ZN7CWidget10SetScissorER5CRect");
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
// MenuScreen methods not yet declared in MobileMenu.h; the
// TextAlign argument is passed as its int value (0 or 2).
void MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                              int32 align, int32 font, CRGBA* colour,
                              bool shadow, CVector2D pos,
                              CVector2D size, bool a, int32* b)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
void MenuScreenDrawSlider(void* screen, CVector2D pos, CVector2D size,
                          float frac, bool a, uint8 alpha, bool b)
    asm("_ZN10MenuScreen10DrawSliderE9CVector2DS0_fbhb");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwIm2DRenderPrimitiveBugfix(int32 type, RwOpenGLVertex* verts,
                                 int32 count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi");
} // extern "C"
} // namespace

extern RsGlobalType RsGlobal asm("RsGlobal");       // 0xC9B320
extern int32 lastDevice asm("lastDevice");          // 0x8BE850
extern uint8 AudioEngine[] asm("AudioEngine");      // 0xBB65F8
extern uint8 AEAudioHardware[] asm("AEAudioHardware");
extern uint8 TheText[] asm("TheText");              // 0xCA0888
extern RwOpenGLVertex maVertices[8] asm("maVertices"); // 0x8BE868
extern bool bInputDialogActive asm("_ZL18bInputDialogActive");
extern bool SigningOutfromApp asm("SigningOutfromApp"); // import libSCAnd.so (1 B)

namespace {

// Frontend audio event, suppressed while an Amazon download is
// pending (TERAMATI at every call site in this TU).
void ReportEvent(int32 event) {
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(AudioEngine, event, 0.0f,
                                             1.0f);
}

// OSArray<T>::pushBack inlined (growth TERAMATI, see
// MobileMenu.h): newCap = 4 * (numEntries + 1) / 3 + 3.
template <typename T>
void PushBack(OSArray<T>& array, T value) {
    if (array.numAlloced < array.numEntries + 1) {
        uint32 newCap = 4 * (array.numEntries + 1) / 3 + 3;
        T* newData = static_cast<T*>(std::malloc(newCap * sizeof(T)));
        if (array.dataPtr) {
            std::memcpy(newData, array.dataPtr,
                        array.numEntries * sizeof(T));
            std::free(array.dataPtr);
        }
        array.numAlloced = newCap;
        array.dataPtr = newData;
    }
    array.dataPtr[array.numEntries] = value;
    array.numEntries++;
}

float Clamp01(float v) { // fminnm + fcsel lt, TERAMATI form
    float m = std::fmin(v, 1.0f);
    return v < 0.0f ? 0.0f : m;
}

} // namespace

// 0x35B298
void SelectScreen::AddItem(MenuSelection* item) {
    PushBack(items, item);
    PushBack(selected, 0.0f);
}

// 0x35B428. Stat ids by titleTag (TERAMATI); data unused.
void SelectScreen::OnRestoreDefaults(SelectScreen* screen, int32) {
    int32 stat;
    if (std::strcmp(screen->titleTag, "FEH_LOA") == 0)
        stat = 0x19;
    else if (std::strcmp(screen->titleTag, "FEC_RED") == 0)
        stat = 0x1A;
    else if (std::strcmp(screen->titleTag, "FEH_DIS") == 0)
        stat = 0x18;
    else if (std::strcmp(screen->titleTag, "FEH_AUD") == 0)
        stat = 0x17;
    else
        stat = -1;
    if (stat >= 0)
        AddMenuStat(stat, 1);
    for (uint32 i = 0; i < screen->items.numEntries; i++)
        screen->items.dataPtr[i]->SetDefault();
}

// 0x3634FC. Both arguments unused (TERAMATI).
void SelectScreen::OnSocialClub(SelectScreen*, int32) {
    AddMenuStat(0x16, 1);
    SetAndroidPaused(1);
    SigningOutfromApp = true;
    IsSCCloudAvailable(); // result discarded (quirk)
    EnterSocialCLub();
}

// 0x35C4D4
float SelectScreen::GetMenuLeft() {
    float w = static_cast<float>(RsGlobal.maximumWidth);
    float h = static_cast<float>(RsGlobal.maximumHeight);
    float v = ((w * 0.0f) * 480.0f + w * -240.0f) / h + 320.0f;
    return std::fmax(v, 20.0f);
}

// 0x35B8F4
float SelectScreen::GetMenuRight() {
    float w = static_cast<float>(RsGlobal.maximumWidth);
    float h = static_cast<float>(RsGlobal.maximumHeight);
    float v = ((w + w * -0.0f) * 480.0f + w * -240.0f) / h + 320.0f;
    return std::fmin(v, 630.0f);
}

// 0x35B94C
bool SelectScreen::LoopSelections() { return true; }

// 0x35B954
float SelectScreen::GetScrollY() { return 0.0f; }

// 0x35B95C
float SelectScreen::GetStartY() { return 70.0f; }

// 0x35B968. Index unused (TERAMATI).
float SelectScreen::GetYSize(int) {
    float endY = GetEndY();
    float startY = GetStartY();
    float count = static_cast<float>(items.numEntries);
    // TERAMATI disasm 0x35B968: fcsel hi picks numEntries,
    // else 9.0f -- clamp is a minimum of 9, not a maximum.
    if (items.numEntries < 9)
        count = 9.0f;
    return (endY - startY) / count;
}

// 0x35B9C8
float SelectScreen::GetEndY() { return 430.0f; }

// 0x35B9D4
CRect SelectScreen::GetScissorRect() { return CRect(0, 0, 0, 0); }

// 0x35B9E8
bool SelectScreen::IsScrolling() { return false; }

// 0x366B5C (D2; D0 at 0x35BA14 adds operator delete). The
// MenuScreen base dtor (arrowTex destroy) is inlined in the
// original; here the external base dtor runs instead.
SelectScreen::~SelectScreen() {
    for (uint32 i = 0; i < items.numEntries; i++)
        delete items.dataPtr[i];
    selected.numEntries = 0;
    std::free(selected.dataPtr);
    selected.dataPtr = nullptr;
    selected.numAlloced = 0;
    items.numEntries = 0;
    std::free(items.dataPtr);
    items.dataPtr = nullptr;
    items.numAlloced = 0;
}

// 0x35BA38
void SelectScreen::Update(float dt) {
    if (hasBack && BackPressed()) {
        OnBack();
        ReportEvent(2);
        return;
    }
    if (items.numEntries == 0)
        goto opacity;

    if (DownPressed()) {
        bool loop = LoopSelections();
        int32 next = selectedItem + 1;
        if (loop)
            next = static_cast<int32>(
                static_cast<uint32>(next) % items.numEntries);
        else
            next = static_cast<int32>(std::fmin(
                static_cast<float>(next),
                static_cast<float>(items.numEntries - 1)));
        selectedItem = next;
        ReportEvent(3);
    }
    if (UpPressed()) {
        bool loop = LoopSelections();
        int32 next = selectedItem;
        if (loop)
            next = static_cast<int32>(
                static_cast<uint32>(next + items.numEntries - 1) %
                items.numEntries);
        else
            next = static_cast<int32>(
                std::fmax(static_cast<float>(next - 1), 0.0f));
        selectedItem = next;
        ReportEvent(3);
    }

    if (selectedItem != -1)
        selected.dataPtr[selectedItem] += dt * 2.0f;
    for (uint32 i = 0; i < selected.numEntries; i++) {
        float v = selected.dataPtr[i] - dt * 0.5f;
        selected.dataPtr[i] = v < 0.0f ? 0.0f : std::fmin(v, 0.4f);
    }

    if (!gMobileMenu.pointerMode)
        goto opacity;
    if (gMobileMenu.pointerState[lastDevice] == 3)
        goto opacity;
    {
        float y = GetStartY() + GetScrollY();
        int32 newSelected = -1;
        for (uint32 i = 0; i < items.numEntries; i++) {
            float itemH = GetYSize(static_cast<int>(i));
            if (i == items.numEntries - 1 && i <= 7 &&
                renderLastAtBottom)
                y = GetEndY() + itemH * -1.5f;
            CRect rect = GetScissorRect();
            bool blocked = false;
            if (rect.left != 0.0f || rect.top != 0.0f ||
                rect.right != 0.0f || rect.bottom != 0.0f) {
                float centre = GetYSize(static_cast<int>(i)) * 0.5f + y;
                float scale =
                    480.0f / static_cast<float>(OSScreenGetHeight());
                if (centre < rect.bottom * scale)
                    blocked = true;
                else {
                    centre = GetYSize(static_cast<int>(i)) * 0.5f + y;
                    blocked = centre > rect.top * scale;
                }
            }
            if (blocked || IsScrolling()) {
                y += itemH;
                continue;
            }
            CVector2D pointer = gMobileMenu.pointerCoords[lastDevice];
            float left = GetMenuLeft();
            float right = GetMenuRight();
            if (left <= pointer.x && pointer.x <= right &&
                y <= pointer.y && pointer.y <= y + itemH)
                newSelected = static_cast<int32>(i);
            y += itemH;
        }
        if (gMobileMenu.pointerMode && selectedItem != newSelected) {
            if (newSelected != -1) {
                ReportEvent(3);
                if (selectedItem != -1)
                    items.dataPtr[selectedItem]->Deselected();
            }
            selectedItem = newSelected;
            // Quirk: pointerState, not pointerPress (TERAMATI).
            if (gMobileMenu.pointerState[lastDevice] == 0)
                gMobileMenu.pointerState[lastDevice] =
                    OSPointerState_1;
        }
    }

opacity:
    if (opacity < 1.0f) {
        opacity += dt * 5.0f;
        if (opacity > 1.0f)
            opacity = 1.0f;
    }
    if (items.numEntries != 0 && selectedItem != -1)
        items.dataPtr[selectedItem]->HandleInput(this, dt);
}

// 0x35BF40. Argument unused (TERAMATI).
void SelectScreen::Render(int) {
    CRGBA colour(240, 240, 240, 255);
    float left = GetMenuLeft();
    float width = GetMenuRight() - GetMenuLeft();
    GxtChar* title = CTextGet(TheText, titleTag);
    MenuScreenDrawTextDirect(this, title, 0, 0, &colour, true,
                             CVector2D(left, 30.0f),
                             CVector2D(width, 38.0f), false, nullptr);
    CFontRenderFontBuffer();
    CRect rect = GetScissorRect();
    CWidgetSetScissor(rect);

    float y = GetStartY() + GetScrollY();
    for (uint32 i = 0; i < items.numEntries; i++) {
        float itemH = GetYSize(static_cast<int>(i));
        if (i == items.numEntries - 1 && i <= 7 && renderLastAtBottom)
            y = GetEndY() + itemH * -1.5f;

        float pulse = 1.0f;
        if (bInputDialogActive == 1 &&
            static_cast<int32>(i) == selectedItem) {
            float s = std::sin(
                static_cast<float>(OSTimeAccurate() * 4.0));
            pulse = (s * 0.5f + 0.5f) * 0.67f + 0.33f;
        }

        if (selected.dataPtr[i] != 0.0f) {
            CRGBA colours[4] = {
                CRGBA(240, 240, 240,
                      static_cast<uint8>(static_cast<int32>(
                          pulse * (selected.dataPtr[i] * 255.0f)))),
                CRGBA(240, 240, 240,
                      static_cast<uint8>(static_cast<int32>(
                          pulse * (selected.dataPtr[i] * 255.0f)))),
                CRGBA(240, 240, 240,
                      static_cast<uint8>(static_cast<int32>(
                          pulse * (selected.dataPtr[i] * 127.0f)))),
                CRGBA(240, 240, 240,
                      static_cast<uint8>(static_cast<int32>(
                          pulse * (selected.dataPtr[i] * 127.0f)))),
            };
            float x1 = GetMenuLeft() - 5.0f;
            float top = y + 4.0f;
            float x2 = GetMenuRight();
            for (int c = 0; c < 4; c++)
                colours[c].a = static_cast<uint8>(static_cast<int32>(
                    opacity * static_cast<float>(colours[c].a)));
            float w = static_cast<float>(RsGlobal.maximumWidth);
            float h = static_cast<float>(RsGlobal.maximumHeight);
            float vx1 = w * 0.5f + (x1 - 320.0f) * h / 480.0f;
            float vx2 = w * 0.5f + (x2 - 320.0f) * h / 480.0f;
            float vy1 = top * h / 480.0f;
            float vy2 = (y + itemH - 4.0f) * h / 480.0f;
            RwRenderStateSet(1, nullptr);
            const float xs[4] = {vx1, vx2, vx1, vx2};
            const float ys[4] = {vy1, vy1, vy2, vy2};
            const float us[4] = {0.0f, 1.0f, 0.0f, 1.0f};
            const float vs[4] = {0.0f, 0.0f, 1.0f, 1.0f};
            for (int c = 0; c < 4; c++) {
                maVertices[c].x = xs[c];
                maVertices[c].y = ys[c];
                maVertices[c].z = 1.0f;
                maVertices[c].rhw = 1.0f;
                maVertices[c].r = colours[c].r;
                maVertices[c].g = colours[c].g;
                maVertices[c].b = colours[c].b;
                maVertices[c].a = colours[c].a;
                maVertices[c].s = us[c];
                maVertices[c].t = vs[c];
            }
            RwIm2DRenderPrimitiveBugfix(4, maVertices, 4);
        }

        float itemLeft = GetMenuLeft();
        float itemWidth = GetMenuRight() - GetMenuLeft() - 10.0f;
        float alpha = static_cast<int32>(i) == selectedItem ? 1.0f
                                                             : 0.0f;
        items.dataPtr[i]->Render(this, CVector2D(itemLeft, y),
                                 CVector2D(itemWidth, itemH), alpha);
        y += itemH;
    }

    CFontRenderFontBuffer();
    CRect empty(0, 0, 0, 0);
    CWidgetSetScissor(empty);
    if (hasBack)
        DrawBack(true);
}

namespace {

// Shared MenuSelection/SettingSelection title draw (TERAMATI
// identical head in 0x3612CC and 0x361C3C). Returns the text
// width (size.x * GetTextPercent()) and centre Y.
float DrawSelectionTitle(SelectScreen::MenuSelection* item,
                         SelectScreen* screen, CVector2D pos,
                         CVector2D size, float alpha, float& centreY) {
    centreY = pos.y + size.y * 0.5f;
    float textY = centreY - 8.0f - alpha;
    float textWidth = size.x * item->GetTextPercent();
    GxtChar* title = item->GetTitle();
    CRGBA colour = item->GetColor();
    MenuScreenDrawTextDirect(screen, title, 0, 2, &colour, true,
                             CVector2D(pos.x, textY),
                             CVector2D(textWidth, alpha * 2.0f + 16.0f),
                             false, nullptr);
    return textWidth;
}

} // namespace

// 0x3662A0 (D2; empty, TERAMATI)
SelectScreen::MenuSelection::~MenuSelection() {}

// 0x3612CC
void SelectScreen::MenuSelection::Render(SelectScreen* screen,
                                         CVector2D pos, CVector2D size,
                                         float alpha) {
    float centreY;
    DrawSelectionTitle(this, screen, pos, size, alpha, centreY);
}

// 0x3611BC
float SelectScreen::MenuSelection::GetTextPercent() { return 0.6f; }

// 0x3611C8
CRGBA SelectScreen::MenuSelection::GetColor() {
    return CRGBA(255, 255, 255, 255);
}

// 0x3611E0
GxtChar* SelectScreen::MenuSelection::GetTitle() {
    const char* tagToUse = tag;
    if (std::strcmp(tag, "MOB_SCI") == 0)
        tagToUse = IsSCCloudAvailable() ? "MOB_SCO" : "MOB_SCI";
    return CTextGet(TheText, tagToUse);
}

// 0x3612C4
void SelectScreen::MenuSelection::SetDefault() {}

// 0x3612C8
void SelectScreen::MenuSelection::Deselected() {}

// 0x361BA0
float SelectScreen::ActionSelection::GetTextPercent() { return 1.0f; }

// 0x361BA8
void SelectScreen::ActionSelection::HandleInput(SelectScreen* screen,
                                                float) {
    bool select = CHIDImplements(0x40) && CHIDIsReleased(0x40);
    if (!select && gMobileMenu.pointerState[lastDevice] != 0)
        return;
    ReportEvent(1);
    OnSelect(screen, data);
}

// 0x361C3C
void SelectScreen::SettingSelection::Render(SelectScreen* screen,
                                            CVector2D pos,
                                            CVector2D size,
                                            float alpha) {
    float centreY;
    float textWidth =
        DrawSelectionTitle(this, screen, pos, size, alpha, centreY);
    const MobileSettingsEntry& entry =
        MobileSettings_settings[forSetting];
    if (entry.type == 1) {
        float frac = Clamp01(
            (static_cast<float>(entry.value) -
             static_cast<float>(entry.min)) /
            (static_cast<float>(entry.max) -
             static_cast<float>(entry.min)));
        float textY = centreY - 8.0f - alpha;
        MenuScreenDrawSlider(screen, CVector2D(textY, centreY - 9.0f),
                             CVector2D(size.x, centreY + 9.0f), frac,
                             true, 255, false);
        sliderX1 = pos.x + textWidth;
        sliderX2 = pos.x + size.x;
    } else if (entry.type == 0) {
        int32 index = entry.value - entry.min;
        if (index >= 0 && entry.value <= entry.max) {
            CRGBA colour(240, 240, 240, 255);
            GxtChar* text = CTextGet(TheText, entry.values[index]);
            float textY = centreY - 8.0f - alpha;
            MenuScreenDrawTextDirect(
                screen, text, 2, 2, &colour, true,
                CVector2D(pos.x + textWidth, textY),
                CVector2D(size.x - textWidth, alpha * 2.0f + 16.0f),
                false, nullptr);
        }
    }
}

// 0x3632E0
void SelectScreen::SettingSelection::SetDefault() {
    MobileSettingsEntry& entry = MobileSettings_settings[forSetting];
    entry.value = entry.defaultValue;
    if (forSetting == MS_TouchLayout)
        CTouchInterfaceSetupLayoutObjects();
}

// 0x363310
void SelectScreen::SettingSelection::Deselected() {
    if (sliding) {
        sliding = false;
        ReportEvent(1);
    }
}

// 0x361E70 (+ out-of-line chunk at 0x3622E4)
void SelectScreen::SettingSelection::HandleInput(SelectScreen*,
                                                 float dt) {
    // Function-local static (TERAMATI symbol name).
    static bool WaitingForScreenRecordingResponse;
    MobileSettingsEntry& entry = MobileSettings_settings[forSetting];
    bool changed = false;

    if (entry.type == 1) {
        float dir = 0.0f;
        if ((CHIDImplements(0x3E) || CHIDImplements(0x1E)) &&
            (CHIDIsPressed(0x3E, nullptr) ||
             CHIDIsPressedNegative(0x1E)))
            dir = -1.0f;
        if ((CHIDImplements(0x3F) || CHIDImplements(0x1E)) &&
            (CHIDIsPressed(0x3F, nullptr) ||
             CHIDIsPressedPositive(0x1E)))
            dir = 1.0f;
        else if (dir == 0.0f)
            goto applyMove;
        if (curMoveReq == 0.0f)
            ReportEvent(1);
    applyMove:
        curMoveReq += dir * dt * 20.0f;
        while (curMoveReq > 1.0f) {
            if (entry.value != entry.max)
                entry.value++;
            curMoveReq -= 1.0f;
            changed = true;
        }
        while (curMoveReq < -1.0f) {
            if (entry.value != entry.min)
                entry.value--;
            curMoveReq += 1.0f;
            changed = true;
        }

        if (!gMobileMenu.pointerMode) {
            if (sliding)
                sliding = false;
            goto apply;
        }
        {
            float frac = (gMobileMenu.pointerCoords[lastDevice].x -
                          sliderX1) /
                         (sliderX2 - sliderX1);
            if (frac < 1.0f &&
                gMobileMenu.pointerState[lastDevice] == 2 &&
                frac > 0.0f) {
                sliding = true;
                ReportEvent(1);
            }
            if (!sliding)
                goto apply;
            if (gMobileMenu.pointerState[lastDevice] == 0) {
                Deselected();
                goto apply;
            }
            if (gMobileMenu.pointerState[lastDevice] == 3) {
                int32 newValue =
                    entry.min +
                    static_cast<int32>(Clamp01(frac) *
                                       static_cast<float>(entry.max -
                                                          entry.min));
                if (newValue != entry.value) {
                    entry.value = newValue;
                    changed = true;
                }
            }
        }
    } else {
        bool increment = (CHIDImplements(0x40) &&
                          CHIDIsReleased(0x40)) ||
                         RightPressed() ||
                         gMobileMenu.pointerState[lastDevice] == 0;
        if (increment) {
            int32 old = entry.value;
            entry.value = old + 1;
            if (old >= entry.max)
                entry.value = entry.min;
            ReportEvent(1);
            changed = true;
        }
        if (LeftPressed()) {
            entry.value = entry.value > entry.min ? entry.value - 1
                                                  : entry.max;
            ReportEvent(1);
            changed = true;
        }
    }

apply:
    if (changed) {
        switch (forSetting) {
        case MS_TouchLayout:
            CTouchInterfaceSetupLayoutObjects();
            break;
        case MS_SFXVolume:
        case MS_MusicVolume:
            MenuApplyAudioSettings();
            break;
        case MS_DefaultStation:
            CAudioEngineRetuneRadio(
                AudioEngine,
                static_cast<int8>(
                    MobileSettings_settings[MS_DefaultStation].value));
            break;
        case MS_HRTF:
            CAEAudioHardwareSetHRTF(
                AEAudioHardware,
                MobileSettings_settings[MS_HRTF].value);
            break;
        default:
            break;
        }
    }
    if (WaitingForScreenRecordingResponse) {
        MobileSettings_settings[MS_ReplayKit].value = 0;
        WaitingForScreenRecordingResponse = false;
    }
}
