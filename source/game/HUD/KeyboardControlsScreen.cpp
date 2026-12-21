// KeyboardControlsScreen — FrontEnd/MobileMenu.cpp (class
// defined in the .cpp at line 2288). Reversed from the arm64
// disassembly of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - The ctor calls FindPlayerPed(-1) twice and picks vehicle
//   mappings only when ped->[0x54C] == 50.
// - DoOnFoot/DoVehicleMappings leak the old items (only
//   items.numEntries is reset; selected keeps growing) and
//   every KeyboardMappingSelection gets data = 0 and a tag
//   pointer into m_MappingStructs.
// - WhitelistAdd whitelists the LAST struct with each mapping
//   and does nothing when either mapping is absent.
// - IsConflictedControl compares GetMappingFromTag pointer
//   equality, recomputes it for every pair, and only ever
//   sets m_bConflicts (Render clears it).
// - Update: static LastSelectedItem is a float; in the input
//   dialog, key 0 is never keyboard-polled, mouse buttons are
//   re-polled for every key, and 0 means "pressed" for both
//   LIB_KeyboardState and LIB_PointerGetButton. The dialog
//   path skips ManageScrolling/SelectScreen::Update but still
//   runs the tab-rect pointer handling; pointer coordinates
//   come back swapped (x from the second out-param).
// - RemapKey cascades extra ReplaceMapping calls for a few
//   mappings and always clears the dialog + reports audio,
//   even with no keyboard instance.
// - Render: help/conflict text alpha is opacity*255*opacityX
//   truncated to uint8; the HUD_DEF width rescale does not
//   update the running font scale; tab rects are recomputed
//   (in screen pixels) every Render.
#include "KeyboardControlsScreen.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// ---- external types/functions (minimal, asm-labelled) ----
struct RsGlobalType {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};

// FindPlayerPed result; only the field the ctor reads.
struct RawPed {
    uint8 pad[0x54C];
    int32 field54C; // == 50 selects vehicle mappings
};

namespace {

extern "C" {
bool BackPressed() asm("_Z11BackPressedv");
bool DownPressed() asm("_Z11DownPressedv");
bool UpPressed() asm("_Z9UpPressedv");
bool NeedsAmazonDownload() asm("_Z19NeedsAmazonDownloadv");
int32 OSScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
RawPed* FindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
float LIBPointerGetWheel(int32 device) asm("_Z19LIB_PointerGetWheeli");
int32 LIBPointerGetButton(int32 device, int32 button)
    asm("_Z20LIB_PointerGetButtonii");
void LIBPointerGetCoordinates(int32 device, int32* a, int32* b,
                              float* c)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
int32 LIBKeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
int32 CHIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
GxtChar* CHIDKeyboardGetMappingString(void* self, int32 mapping,
                                      bool negate)
    asm("_ZN12CHIDKeyboard16GetMappingStringE10HIDMappingb");
GxtChar* CHIDKeyboardGetMappingStringKey(int32 key)
    asm("_ZN12CHIDKeyboard16GetMappingStringE13OSKeyboardKey");
void CHIDKeyboardReplaceMapping(void* self, int32 mapping, int32 key,
                                bool negate, int32 mouse)
    asm("_ZN12CHIDKeyboard14ReplaceMappingE10HIDMapping"
        "13OSKeyboardKeyb12MouseButtons");
void CHIDKeyboardSaveMappingsToDisk(void* self)
    asm("_ZN12CHIDKeyboard18SaveMappingsToDiskEv");
void CHIDKeyboardRestoreDefaultMappings()
    asm("_ZN12CHIDKeyboard22RestoreDefaultMappingsEv");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
GxtChar* CTextGet(void* self, const char* tag)
    asm("_ZN5CText3GetEPKc");
void CFontSetBackground(uint8 a, uint8 b)
    asm("_ZN5CFont13SetBackgroundEhh");
void CFontSetOrientation(uint8 a) asm("_ZN5CFont14SetOrientationEh");
void CFontSetCentreSize(float size) asm("_ZN5CFont13SetCentreSizeEf");
void CFontSetProportional(uint8 a)
    asm("_ZN5CFont15SetProportionalEh");
void CFontSetEdge(int8 edge) asm("_ZN5CFont7SetEdgeEa");
void CFontSetFontStyle(uint8 style) asm("_ZN5CFont12SetFontStyleEh");
void CFontSetWrapx(float w) asm("_ZN5CFont8SetWrapxEf");
void CFontSetColor(CRGBA* colour) asm("_ZN5CFont8SetColorE5CRGBA");
void CFontSetDropColor(CRGBA* colour)
    asm("_ZN5CFont12SetDropColorE5CRGBA");
void CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
float CFontGetStringWidth(GxtChar* text, uint8 a, uint8 b)
    asm("_ZN5CFont14GetStringWidthEPthh");
float CFontGetHeight(bool a) asm("_ZN5CFont9GetHeightEb");
void CFontPrintString(float x, float y, GxtChar* text)
    asm("_ZN5CFont11PrintStringEffPt");
void CFontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
bool CWidgetIsInsideRect(CVector2D pos, CRect rect)
    asm("_ZN7CWidget12IsInsideRectE9CVector2D5CRect");
void CSprite2dDrawRect(CRect* rect, CRGBA* c0, CRGBA* c1, CRGBA* c2,
                       CRGBA* c3)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
void MobileMenuRemoveTopScreen(void* self, bool onlyTop,
                               bool keepPending)
    asm("_ZN10MobileMenu15RemoveTopScreenEbb");
// MenuScreen methods not declared on the minimal MenuScreen in
// MobileMenu.h; TextAlign is passed as its int value.
void MenuScreenDrawTextDirect(void* screen, GxtChar* text,
                              int32 align, int32 font, CRGBA* colour,
                              bool shadow, CVector2D pos,
                              CVector2D size, bool wrap,
                              int32* numLines)
    asm("_ZN10MenuScreen14DrawTextDirectEPt9TextAligni5CRGBAb"
        "9CVector2DS3_bPi");
void SelectScreenAddItem(void* screen, void* item)
    asm("_ZN12SelectScreen7AddItemEPNS_13MenuSelectionE");
void MenuScreenDrawQuad(void* screen, CVector2D a, CVector2D b,
                        CRGBA* colours)
    asm("_ZN10MenuScreen8DrawQuadE9CVector2DS0_P5CRGBA");
} // extern "C"

} // namespace

extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320
extern int32 lastDevice asm("lastDevice");    // 0x8BE850
extern uint8 AudioEngine[] asm("AudioEngine"); // 0xBB65F8
extern uint8 TheText[] asm("TheText");         // 0xCA0888
extern bool bInputDialogActive asm("_ZL18bInputDialogActive");
// CHID statics (0x8BE6F0 / currentInstanceIndex).
extern void* CHID_m_pInstance[4] asm("_ZN4CHID11m_pInstanceE");
extern int32 CHID_currentInstanceIndex
    asm("_ZN4CHID20currentInstanceIndexE");

namespace {

// Frontend audio event, suppressed while an Amazon download is
// pending (TERAMATI at every call site in this TU).
void ReportEvent(int32 event) {
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(AudioEngine, event, 0.0f,
                                             1.0f);
}

// OSArray<T> pushBack inlined (growth TERAMATI, see
// MobileMenu.h): newCap = 4 * (numEntries + 1) / 3 + 3,
// malloc + memcpy + free of the old buffer (not realloc).
template <typename T>
void PushBack(OSArray<T>& array, const T& value) {
    if (array.numAlloced < array.numEntries + 1) {
        uint32 newCap = 4 * (array.numEntries + 1) / 3 + 3;
        T* newData = static_cast<T*>(
            std::malloc(newCap * sizeof(T)));
        if (array.dataPtr) {
            std::memcpy(newData, array.dataPtr,
                        array.numEntries * sizeof(T));
            std::free(array.dataPtr);
        }
        array.numAlloced = newCap;
        array.dataPtr = newData;
    }
    array.dataPtr[array.numEntries++] = value;
}

// ~OSArray<int> inlined (TERAMATI in the dtor/clear loops).
void DestroyWhitelist(OSArray<int32>& whitelist) {
    whitelist.numEntries = 0;
    if (whitelist.dataPtr) {
        std::free(whitelist.dataPtr);
        whitelist.dataPtr = nullptr;
    }
    whitelist.numAlloced = 0;
}

// File-local OnSelectKey (0x357C50): opens the input dialog;
// both arguments unused.
void OnSelectKey(SelectScreen*, int32) { bInputDialogActive = true; }

// CHID keyboard instance, or nullptr (TERAMATI pattern in
// GetMappingFromTag/RemapKey/RestoreDefaults).
void* KeyboardInstance() {
    void* instance = CHID_m_pInstance[CHID_currentInstanceIndex];
    if (instance && CHIDGetInputType() == 2) // HID_INPUT_TYPE_KEYBOARD
        return instance;
    return nullptr;
}

} // namespace

// 0x35C524. The SelectScreen/MenuScreen base ctors are inlined
// in the original (arrow texture + refcount, opacity 0,
// hasBack true, titleTag ""); here the external base ctor runs
// instead. Rects start as the empty {1e6,-1e6,-1e6,1e6}.
KeyboardControlsScreen::KeyboardControlsScreen()
    : SelectScreen("", true), m_MappingStructs{0, 0, nullptr},
      m_fAnchorY(0.0f), m_fScrollY(0.0f),
      m_RectOnFoot(1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f),
      m_RectInCar(1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f),
      m_RectRestoreDefaults(1000000.0f, -1000000.0f, -1000000.0f,
                            1000000.0f),
      m_bAutoScroll(false), m_nAdjustmentMode(0),
      m_nInitialTouchID(-1), m_fHelpOpacityTop(0.0f),
      m_fHelpOpacityBottom(0.0f), m_fConflictedOpacity(0.0f),
      m_bConflicts(false), m_szHelpTop{}, m_szHelpBottom{} {
    bInputDialogActive = false;
    // FindPlayerPed is called twice in the original (quirk).
    if (FindPlayerPed(-1) && FindPlayerPed(-1)->field54C == 50) {
        m_nAdjustmentMode = 2;
        DoVehicleMappings();
    } else {
        m_nAdjustmentMode = 1;
        DoOnFootMappings();
    }
}

// 0x35FB20 (D2; D0 at 0x35FBC8 adds operator delete). The
// SelectScreen base dtor runs after this body.
KeyboardControlsScreen::~KeyboardControlsScreen() {
    for (uint32 i = 0; i < m_MappingStructs.numEntries; i++)
        DestroyWhitelist(m_MappingStructs.dataPtr[i].m_Whitelist);
    std::free(m_MappingStructs.dataPtr);
    m_MappingStructs.dataPtr = nullptr;
    m_MappingStructs.numEntries = 0;
    m_MappingStructs.numAlloced = 0;
}

namespace {

struct MappingEntry {
    const char* tag;
    const char* helpTag;
    HIDMapping mapping;
    bool negate;
};

// Shared DoOnFoot/DoVehicleMappings body: clear the old
// structs (items are leaked, only the count resets), push the
// table, then one KeyboardMappingSelection per struct.
void BuildMappings(KeyboardControlsScreen& screen,
                   const MappingEntry* entries, uint32 count) {
    for (uint32 i = 0; i < screen.m_MappingStructs.numEntries; i++)
        DestroyWhitelist(
            screen.m_MappingStructs.dataPtr[i].m_Whitelist);
    screen.m_MappingStructs.numEntries = 0;
    // items is protected in SelectScreen; +0x20 (TERAMATI).
    reinterpret_cast<OSArray<void*>*>(
        reinterpret_cast<uint8*>(&screen) + 0x20)
        ->numEntries = 0;
    for (uint32 i = 0; i < count; i++) {
        MappingStruct entry{};
        std::strcpy(entry.m_szTag, entries[i].tag);
        std::strcpy(entry.m_szHelpTag, entries[i].helpTag);
        entry.m_Mapping = entries[i].mapping;
        entry.m_bNegate = entries[i].negate;
        PushBack(screen.m_MappingStructs, entry);
    }
}

void AddMappingItems(KeyboardControlsScreen& screen) {
    for (uint32 i = 0; i < screen.m_MappingStructs.numEntries; i++)
        SelectScreenAddItem(
            &screen,
            new KeyboardControlsScreen::KeyboardMappingSelection(
                screen.m_MappingStructs.dataPtr[i].m_szTag,
                OnSelectKey, 0));
}

} // namespace

// 0x35C634
void KeyboardControlsScreen::DoOnFootMappings() {
    static const MappingEntry entries[] = {
        {"MOB_KMP", "MOB_X57", HID_MAPPING_PED_MOVE_Y, true},
        {"MOB_KML", "MOB_X55", HID_MAPPING_PED_MOVE_X, true},
        {"MOB_KMB", "MOB_X58", HID_MAPPING_PED_MOVE_Y, false},
        {"MOB_KMR", "MOB_X56", HID_MAPPING_PED_MOVE_X, false},
        {"MOB_KAT", "MOB_X00", HID_MAPPING_ATTACK, false},
        {"MOB_KEC", "MOB_X01", HID_MAPPING_ENTER_CAR, false},
        {"MOB_KSP", "MOB_X02", HID_MAPPING_SPRINT, false},
        {"MOB_KJU", "MOB_X03", HID_MAPPING_JUMP, false},
        {"MOB_KPW", "MOB_X04", HID_MAPPING_PREV_WEAPON, false},
        {"MOB_KNW", "MOB_X05", HID_MAPPING_NEXT_WEAPON, false},
        {"MOB_KCR", "MOB_X06", HID_MAPPING_CROUCH, false},
        {"MOB_KCC", "MOB_X07", HID_MAPPING_CAMERA_CLOSER, false},
        {"MOB_KCF", "MOB_X08", HID_MAPPING_CAMERA_FARTHER, false},
        {"MOB_KST", "MOB_X09", HID_MAPPING_VITAL_STATS, false},
        {"MOB_KLB", "MOB_X10", HID_MAPPING_PED_LOOK_BACK, false},
        {"MOB_KTA", "MOB_X11", HID_MAPPING_ENTER_AND_EXIT_TARGETING,
         false},
        {"MOB_KZI", "MOB_X12", HID_MAPPING_WEAPON_ZOOM_IN, false},
        {"MOB_KZO", "MOB_X13", HID_MAPPING_WEAPON_ZOOM_OUT, false},
        {"MOB_KPH", "MOB_X14", HID_MAPPING_PHONE, false},
        {"MOB_KMS", "MOB_X15", HID_MAPPING_MISSION_START_AND_CANCEL,
         false},
        {"MOB_KGR", "MOB_X19", HID_MAPPING_GANG_RECRUIT, false},
        {"MOB_KGI", "MOB_X20", HID_MAPPING_GANG_IGNORE, false},
    };
    BuildMappings(*this, entries,
                  sizeof(entries) / sizeof(entries[0]));
    WhitelistAdd(HID_MAPPING_CAMERA_CLOSER,
                 HID_MAPPING_WEAPON_ZOOM_IN);
    WhitelistAdd(HID_MAPPING_CAMERA_FARTHER,
                 HID_MAPPING_WEAPON_ZOOM_OUT);
    WhitelistAdd(HID_MAPPING_PHONE, HID_MAPPING_GANG_RECRUIT);
    WhitelistAdd(HID_MAPPING_MISSION_START_AND_CANCEL,
                 HID_MAPPING_GANG_IGNORE);
    AddMappingItems(*this);
}

// 0x35DCBC
void KeyboardControlsScreen::DoVehicleMappings() {
    static const MappingEntry entries[] = {
        {"MOB_KAC", "MOB_X61", HID_MAPPING_ACCELERATE, false},
        {"MOB_KSL", "MOB_X59", HID_MAPPING_VEHICLE_STEER_X, true},
        {"MOB_KBR", "MOB_X62", HID_MAPPING_BRAKE, false},
        {"MOB_KSR", "MOB_X60", HID_MAPPING_VEHICLE_STEER_X, false},
        {"MOB_KEC", "MOB_X25", HID_MAPPING_ENTER_CAR, false},
        {"MOB_KCC", "MOB_X26", HID_MAPPING_CAMERA_CLOSER, false},
        {"MOB_KCF", "MOB_X27", HID_MAPPING_CAMERA_FARTHER, false},
        {"MOB_KRP", "MOB_X28", HID_MAPPING_RADIO_PREV_STATION, false},
        {"MOB_KRN", "MOB_X29", HID_MAPPING_RADIO_NEXT_STATION, false},
        {"MOB_KST", "MOB_X30", HID_MAPPING_VITAL_STATS, false},
        {"MOB_KHB", "MOB_X31", HID_MAPPING_HANDBRAKE, false},
        {"MOB_KHN", "MOB_X32", HID_MAPPING_HORN, false},
        {"MOB_KLL", "MOB_X33", HID_MAPPING_VEHICLE_LOOK_LEFT, false},
        {"MOB_KLR", "MOB_X34", HID_MAPPING_VEHICLE_LOOK_RIGHT, false},
        {"MOB_KVB", "MOB_X35", HID_MAPPING_VEHICLE_LOOK_BACK, false},
        {"MOB_KEQ", "MOB_X36", HID_MAPPING_AUTO_HYDRAULICS, false},
        {"MOB_KVM", "MOB_X37",
         HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE, false},
        {"MOB_KFA", "MOB_X38", HID_MAPPING_FLIGHT_ASCEND, false},
        {"MOB_KFD", "MOB_X39", HID_MAPPING_FLIGHT_DESCEND, false},
        {"MOB_KFP", "MOB_X40", HID_MAPPING_FLIGHT_PRIMARY_ATTACK,
         false},
        {"MOB_KFS", "MOB_X41", HID_MAPPING_FLIGHT_SECONDARY_ATTACK,
         false},
        {"MOB_KNI", "MOB_X44", HID_MAPPING_NITRO, false},
        {"MOB_KLH", "MOB_X45", HID_MAPPING_LOCK_HYDRAULICS, false},
        {"MOB_KCU", "MOB_X47", HID_MAPPING_CRANE_UP, false},
        {"MOB_KCD", "MOB_X48", HID_MAPPING_CRANE_DOWN, false},
        {"MOB_KDC", "MOB_X49", HID_MAPPING_DROP_CRANE, false},
        {"MOB_KPL", "MOB_X63", HID_MAPPING_FLIGHT_ALT_LEFT, false},
        {"MOB_KPR", "MOB_X64", HID_MAPPING_FLIGHT_ALT_RIGHT, false},
        {"MOB_KPU", "MOB_X65", HID_MAPPING_FLIGHT_ALT_UP, false},
        {"MOB_KPD", "MOB_X66", HID_MAPPING_FLIGHT_ALT_DOWN, false},
    };
    BuildMappings(*this, entries,
                  sizeof(entries) / sizeof(entries[0]));
    WhitelistAdd(HID_MAPPING_HANDBRAKE, HID_MAPPING_FLIGHT_DESCEND);
    WhitelistAdd(HID_MAPPING_VEHICLE_LOOK_LEFT,
                 HID_MAPPING_FLIGHT_SECONDARY_ATTACK);
    WhitelistAdd(HID_MAPPING_VEHICLE_LOOK_RIGHT,
                 HID_MAPPING_FLIGHT_PRIMARY_ATTACK);
    WhitelistAdd(HID_MAPPING_VEHICLE_LOOK_RIGHT,
                 HID_MAPPING_DROP_CRANE);
    WhitelistAdd(HID_MAPPING_AUTO_HYDRAULICS, HID_MAPPING_CRANE_UP);
    WhitelistAdd(HID_MAPPING_FLIGHT_PRIMARY_ATTACK,
                 HID_MAPPING_DROP_CRANE);
    AddMappingItems(*this);
}

// 0x360C48. The search keeps the last match for each mapping.
void KeyboardControlsScreen::WhitelistAdd(HIDMapping a,
                                          HIDMapping b) {
    int32 indexA = -1;
    int32 indexB = -1;
    for (uint32 i = 0; i < m_MappingStructs.numEntries; i++) {
        if (m_MappingStructs.dataPtr[i].m_Mapping == a)
            indexA = static_cast<int32>(i);
        if (m_MappingStructs.dataPtr[i].m_Mapping == b)
            indexB = static_cast<int32>(i);
    }
    if (indexA == -1 || indexB == -1)
        return;
    PushBack(m_MappingStructs.dataPtr[indexA].m_Whitelist, indexB);
    PushBack(m_MappingStructs.dataPtr[indexB].m_Whitelist, indexA);
}

// 0x361498. Without a keyboard instance (or an unknown tag)
// the string for key 100 is returned instead. noinline:
// orig Render calls both this and IsConflictedControl via
// PLT (0x361060/0x360fec); rev inlined them into Render,
// so the mode-19 GOT fakes never saw the rev calls
// (batch57 _an: rev TextGet(KEY_UNK), orig
// GetMappingFromTag(FEH_BRI)).
__attribute__((noinline)) GxtChar*
KeyboardControlsScreen::GetMappingFromTag(const char* tag) {
    if (void* instance = KeyboardInstance()) {
        for (uint32 i = 0; i < m_MappingStructs.numEntries; i++) {
            const MappingStruct& entry = m_MappingStructs.dataPtr[i];
            if (strcasecmp(entry.m_szTag, tag) == 0)
                return CHIDKeyboardGetMappingString(
                    instance, entry.m_Mapping, entry.m_bNegate);
        }
    }
    return CHIDKeyboardGetMappingStringKey(100);
}

// 0x361398. Items and mapping structs are indexed in parallel.
__attribute__((noinline)) bool
KeyboardControlsScreen::IsConflictedControl(const char* tag) {
    for (uint32 i = 0; i < items.numEntries; i++) {
        if (strcasecmp(items.dataPtr[i]->tag, tag) != 0)
            continue;
        for (uint32 j = 0; j < items.numEntries; j++) {
            if (i == j)
                continue;
            if (GetMappingFromTag(tag) !=
                GetMappingFromTag(m_MappingStructs.dataPtr[j].m_szTag))
                continue;
            const OSArray<int32>& whitelist =
                m_MappingStructs.dataPtr[i].m_Whitelist;
            bool whitelisted = false;
            for (uint32 k = 0; k < whitelist.numEntries; k++)
                if (whitelist.dataPtr[k] == static_cast<int32>(j))
                    whitelisted = true;
            if (!whitelisted) {
                m_bConflicts = true;
                return true;
            }
        }
    }
    return false;
}

// 0x360ABC
float KeyboardControlsScreen::GetMenuLeft() { return 20.0f; }

// 0x360AC4
bool KeyboardControlsScreen::LoopSelections() { return false; }

// 0x360ACC
float KeyboardControlsScreen::GetScrollY() { return m_fScrollY; }

// 0x360AD4
float KeyboardControlsScreen::GetStartY() { return 120.0f; }

// 0x360AE0. Index unused.
float KeyboardControlsScreen::GetYSize(int) {
    float endY = GetEndY();
    float startY = GetStartY();
    return (endY - startY) / 10.5f;
}

// 0x360B30
float KeyboardControlsScreen::GetEndY() { return 410.0f; }

// 0x360B3C. CRect top/bottom are the scaled end/start Y.
CRect KeyboardControlsScreen::GetScissorRect() {
    float start = GetStartY() / 480.0f *
                  static_cast<float>(OSScreenGetHeight());
    float endY = GetEndY();
    float startY = GetStartY();
    float height = (endY - startY) / 480.0f *
                   static_cast<float>(OSScreenGetHeight());
    return CRect(0.0f, start + height,
                 static_cast<float>(OSScreenGetWidth()), start);
}

// 0x360BD8
bool KeyboardControlsScreen::IsScrolling() {
    if (m_fAnchorY == 0.0f)
        return false;
    float dy = gMobileMenu.pointerCoords[lastDevice].y - m_fAnchorY;
    return std::fabs(dy) > GetYSize(0) * 0.5f;
}

// 0x360A58. Closing the dialog eats the back press; otherwise
// the previous screen is told about this one (vtable slot
// SetPreviousScreen) and the top screen is removed.
void KeyboardControlsScreen::OnBack() {
    if (bInputDialogActive) {
        bInputDialogActive = false;
        return;
    }
    OSArray<MenuScreen*>& stack =
        *reinterpret_cast<OSArray<MenuScreen*>*>(
            reinterpret_cast<uint8*>(&gMobileMenu) + 0x20);
    if (stack.numEntries >= 2)
        stack.dataPtr[stack.numEntries - 2]->SetPreviousScreen(
            stack.dataPtr[stack.numEntries - 1]);
    MobileMenuRemoveTopScreen(&gMobileMenu, false, false);
}

// 0x36154C
void KeyboardControlsScreen::RemapKey(OSKeyboardKey key,
                                      MouseButtons mouse) {
    if (void* instance = KeyboardInstance()) {
        const MappingStruct& selected =
            m_MappingStructs.dataPtr[selectedItem];
        CHIDKeyboardReplaceMapping(instance, selected.m_Mapping, key,
                                   selected.m_bNegate, mouse);
        // Cascaded remaps (negate always false). The mapping is
        // re-read for every test in the original.
        auto replace = [&](HIDMapping mapping) {
            CHIDKeyboardReplaceMapping(instance, mapping, key, false,
                                       mouse);
        };
        if (selected.m_Mapping == HID_MAPPING_PHONE) {
            replace(HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE);
            replace(HID_MAPPING_DROP_ITEM);
        }
        if (selected.m_Mapping ==
            HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE) {
            replace(HID_MAPPING_VEHICLE_BOMB);
            replace(HID_MAPPING_STINGER);
            replace(HID_MAPPING_GRAB);
        }
        if (selected.m_Mapping == HID_MAPPING_CRANE_UP)
            replace(HID_MAPPING_HELICOPTER_MAGNET_UP);
        if (selected.m_Mapping == HID_MAPPING_CRANE_DOWN)
            replace(HID_MAPPING_HELICOPTER_MAGNET_DOWN);
        if (selected.m_Mapping == HID_MAPPING_DROP_CRANE)
            replace(HID_MAPPING_MAGNET);
        if (selected.m_Mapping == HID_MAPPING_GANG_RECRUIT)
            replace(HID_MAPPING_GANG_FOLLOW);
        if (selected.m_Mapping == HID_MAPPING_GANG_IGNORE)
            replace(HID_MAPPING_GANG_HOLD_POSITION);
        if (selected.m_Mapping == HID_MAPPING_VEHICLE_STEER_X)
            replace(selected.m_bNegate
                        ? HID_MAPPING_VEHICLE_STEER_LEFT
                        : HID_MAPPING_VEHICLE_STEER_RIGHT);
        CHIDKeyboardSaveMappingsToDisk(instance);
    }
    bInputDialogActive = false;
    ReportEvent(1);
}

// 0x361850
void KeyboardControlsScreen::ManageScrolling(float dt) {
    m_fScrollY += LIBPointerGetWheel(0) * GetYSize(0) * 0.5f;
    if (DownPressed() || UpPressed())
        m_bAutoScroll = true;
    if (gMobileMenu.pointerState[lastDevice] == 2)
        m_bAutoScroll = false;
    CRect scissor = GetScissorRect();
    if (m_bAutoScroll && selectedItem != -1) {
        float y = GetStartY() + GetScrollY() +
                  GetYSize(0) * static_cast<float>(selectedItem);
        if (y < scissor.bottom * 480.0f /
                    static_cast<float>(OSScreenGetHeight()))
            m_fScrollY += GetYSize(0) * dt * 7.5f;
        y += GetYSize(0);
        if (y > scissor.top * 480.0f /
                    static_cast<float>(OSScreenGetHeight()))
            m_fScrollY += GetYSize(0) * dt * -7.5f;
    }
    static CVector2D lastMouseCoords =
        gMobileMenu.pointerCoords[lastDevice];
    int32 state = gMobileMenu.pointerState[lastDevice];
    if (state == 2) {
        float pointerY = gMobileMenu.pointerCoords[lastDevice].y;
        if (pointerY > scissor.bottom * 480.0f /
                           static_cast<float>(OSScreenGetHeight()) &&
            pointerY < scissor.top * 480.0f /
                           static_cast<float>(OSScreenGetHeight()))
            m_fAnchorY = pointerY;
    } else if (state == 1) {
        m_fAnchorY = 0.0f;
    } else if (state == 3 && m_fAnchorY != 0.0f) {
        m_fScrollY += gMobileMenu.pointerCoords[lastDevice].y -
                      lastMouseCoords.y;
    }
    float ySize = GetYSize(0);
    float endY = GetEndY();
    float startY = GetStartY();
    m_fScrollY = std::fmax(
        std::fmin(m_fScrollY, 0.0f),
        (endY - startY) -
            ySize * static_cast<float>(m_MappingStructs.numEntries));
    lastMouseCoords = gMobileMenu.pointerCoords[lastDevice];
}

namespace {

// RestoreDefaults (DWARF line 2773, inlined into Update).
void RestoreDefaults() {
    CHIDKeyboardRestoreDefaultMappings();
    if (void* instance = KeyboardInstance())
        CHIDKeyboardSaveMappingsToDisk(instance);
    ReportEvent(1);
}

} // namespace

// 0x35FC78
void KeyboardControlsScreen::Update(float dt) {
    static float LastSelectedItem = -1.0f;
    if (LastSelectedItem != static_cast<float>(selectedItem)) {
        std::strcpy(m_szHelpBottom, m_szHelpTop);
        m_fHelpOpacityBottom = m_fHelpOpacityTop;
        m_fHelpOpacityTop = 0.0f;
        LastSelectedItem = static_cast<float>(selectedItem);
    }
    if (selectedItem != -1) {
        std::strcpy(m_szHelpTop,
                    m_MappingStructs.dataPtr[selectedItem].m_szHelpTag);
        m_fHelpOpacityTop =
            std::fmin(m_fHelpOpacityTop + dt * 3.0f, 1.0f);
    } else {
        m_fHelpOpacityTop =
            std::fmax(m_fHelpOpacityTop - dt * 3.0f, 0.0f);
    }
    if (m_bConflicts)
        m_fConflictedOpacity =
            std::fmin(m_fConflictedOpacity + dt * 3.0f, 1.0f);
    else
        m_fConflictedOpacity =
            std::fmax(m_fConflictedOpacity - dt * 3.0f, 0.0f);
    m_fHelpOpacityBottom =
        std::fmax(m_fHelpOpacityBottom - dt * 3.0f, 0.0f);

    if (bInputDialogActive == 1) {
        // Poll for the new binding; 0 means pressed.
        for (int32 key = 0; key < 100; key++) {
            if (key != 0 && LIBKeyboardState(key) == 0) {
                RemapKey(static_cast<OSKeyboardKey>(key),
                         static_cast<MouseButtons>(-1));
                return;
            }
            if (LIBPointerGetButton(0, 0) == 0) {
                RemapKey(static_cast<OSKeyboardKey>(100),
                         LEFT_MOUSE_BUTTON);
                return;
            }
            if (LIBPointerGetButton(0, 1) == 0) {
                RemapKey(static_cast<OSKeyboardKey>(100),
                         RIGHT_MOUSE_BUTTON);
                return;
            }
            if (LIBPointerGetButton(0, 2) == 0) {
                RemapKey(static_cast<OSKeyboardKey>(100),
                         MIDDLE_MOUSE_BUTTON);
                return;
            }
        }
        float wheel = LIBPointerGetWheel(0);
        if (wheel != 0.0f) {
            RemapKey(static_cast<OSKeyboardKey>(100),
                     wheel > 0.0f ? MOUSE_WHEEL_FORWARD
                                  : MOUSE_WHEEL_BACKWARD);
            return;
        }
        if (hasBack && BackPressed()) {
            OnBack();
            ReportEvent(2);
            return;
        }
        if (opacity < 1.0f) {
            opacity += dt * 5.0f;
            if (opacity > 1.0f)
                opacity = 1.0f;
        }
    } else {
        ManageScrolling(dt);
        SelectScreen::Update(dt);
    }

    int32 coordA = 0;
    int32 coordB = 0;
    LIBPointerGetCoordinates(lastDevice, &coordA, &coordB, nullptr);
    CVector2D pos(static_cast<float>(coordB),
                  static_cast<float>(coordA));
    if (gMobileMenu.pointerState[lastDevice] == 2 &&
        !bInputDialogActive) {
        m_nInitialTouchID = -1;
        if (CWidgetIsInsideRect(pos, m_RectRestoreDefaults))
            m_nInitialTouchID = 2;
        else if (CWidgetIsInsideRect(pos, m_RectOnFoot))
            m_nInitialTouchID = 0;
        else if (CWidgetIsInsideRect(pos, m_RectInCar))
            m_nInitialTouchID = 1;
    }
    if (gMobileMenu.pointerState[lastDevice] != 0)
        return;
    if (m_nInitialTouchID == 2) {
        if (CWidgetIsInsideRect(pos, m_RectRestoreDefaults))
            RestoreDefaults();
        return;
    }
    if (m_nInitialTouchID == 0) {
        if (CWidgetIsInsideRect(pos, m_RectOnFoot) &&
            m_nAdjustmentMode != 1) {
            ReportEvent(3);
            DoOnFootMappings();
            m_nAdjustmentMode = 1;
            m_fScrollY = 0.0f;
        }
        return;
    }
    if (m_nInitialTouchID == 1) {
        if (CWidgetIsInsideRect(pos, m_RectInCar) &&
            m_nAdjustmentMode != 2) {
            ReportEvent(3);
            DoVehicleMappings();
            m_nAdjustmentMode = 2;
            m_fScrollY = 0.0f;
        }
    }
}

// 0x3600F8
void KeyboardControlsScreen::Render(int arg) {
    m_bConflicts = false;
    SelectScreen::Render(arg);

    auto drawHelp = [&](const char* tag, float helpOpacity, float y,
                        CRGBA colour) {
        colour.a = static_cast<uint8>(opacity * 255.0f * helpOpacity);
        MenuScreenDrawTextDirect(
            this, CTextGet(TheText, tag), 0, 2, &colour, true,
            CVector2D(30.0f, y), CVector2D(490.0f, 12.0f), false,
            nullptr);
    };
    drawHelp(m_szHelpBottom, m_fHelpOpacityBottom, 460.0f,
             CRGBA(240, 240, 240, 0));
    drawHelp(m_szHelpTop, m_fHelpOpacityTop, 460.0f,
             CRGBA(240, 240, 240, 0));
    drawHelp("MOB_X98", m_fConflictedOpacity, 445.0f,
             CRGBA(255, 0, 0, 0));

    if (bInputDialogActive == 1) {
        CRGBA colours[4] = {CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128),
                            CRGBA(128, 128, 128, 192),
                            CRGBA(128, 128, 128, 192)};
        MenuScreenDrawQuad(this, CVector2D(200.0f, 174.0f),
                           CVector2D(440.0f, 274.0f), colours);
        CRGBA colour(240, 240, 240, 255);
        MenuScreenDrawTextDirect(
            this, CTextGet(TheText, "MOB_DLG"), 0, 1, &colour, true,
            CVector2D(210.0f, 180.0f), CVector2D(220.0f, 18.0f),
            true, nullptr);
        CRGBA colour2(240, 240, 240, 255);
        MenuScreenDrawTextDirect(
            this, CTextGet(TheText, "MOB_ESC"), 0, 1, &colour2, true,
            CVector2D(210.0f, 240.0f), CVector2D(220.0f, 18.0f),
            true, nullptr);
    }

    // Tab rects, in screen pixels.
    float scaleX = static_cast<float>(RsGlobal.maximumWidth) / 640.0f;
    float scaleY =
        static_cast<float>(RsGlobal.maximumHeight) / 448.0f;
    float tabW = scaleX * 70.0f;
    float tabH = scaleX * 18.0f;
    float centreX = scaleX * 320.0f;
    float gap = tabW * 0.1f;
    m_RectOnFoot = CRect(centreX - tabW * 3.1f, scaleY * 70.0f + tabH,
                         centreX - gap, scaleY * 70.0f - tabH);
    m_RectInCar = CRect(centreX + gap, scaleY * 70.0f + tabH,
                        centreX + tabW * 3.1f, scaleY * 70.0f - tabH);
    m_RectRestoreDefaults =
        CRect(centreX - tabW * 1.5f, scaleY * 30.0f + tabH,
              centreX + tabW * 1.5f, scaleY * 30.0f - tabH);

    CRGBA c0(240, 240, 240, static_cast<uint8>(opacity * 102.0f));
    CRGBA c1(153, 204, 153, static_cast<uint8>(opacity * 102.0f));
    CRGBA c2(153, 204, 153, static_cast<uint8>(opacity * 50.8f));
    CRGBA c3(153, 204, 153, static_cast<uint8>(opacity * 50.8f));
    CSprite2dDrawRect(m_nAdjustmentMode == 1 ? &m_RectOnFoot
                                             : &m_RectInCar,
                      &c0, &c1, &c2, &c3);

    float centreSize =
        std::fabs(m_RectOnFoot.right - m_RectOnFoot.left) * 0.95f;
    CFontSetBackground(0, 0);
    CFontSetOrientation(0);
    CFontSetCentreSize(centreSize);
    CFontSetProportional(1);
    CFontSetEdge(1);
    CFontSetFontStyle(2);
    CFontSetWrapx(static_cast<float>(RsGlobal.maximumWidth));
    CRGBA white(255, 255, 255, static_cast<uint8>(opacity * 255.0f));
    CFontSetColor(&white);
    CRGBA black(0, 0, 0, static_cast<uint8>(opacity * 255.0f));
    CFontSetDropColor(&black);
    float scale = std::fabs(m_RectOnFoot.top - m_RectOnFoot.bottom) *
                  0.03f;
    CFontSetScale(scale);
    // Shrink the scale until both tab labels fit; the restore
    // label only rescales once and does not update `scale`.
    const char* fitTags[2] = {"HUD_FOT", "HUD_VEH"};
    for (const char* tag : fitTags) {
        if (GxtChar* text = CTextGet(TheText, tag)) {
            float width = CFontGetStringWidth(text, 1, 0);
            if (width > centreSize) {
                scale *= centreSize / width;
                CFontSetScale(scale);
            }
        }
    }
    if (GxtChar* text = CTextGet(TheText, "HUD_DEF")) {
        float width = CFontGetStringWidth(text, 1, 0);
        if (width > centreSize)
            CFontSetScale(scale * centreSize / width);
    }
    const CRect* rects[3] = {&m_RectOnFoot, &m_RectInCar,
                             &m_RectRestoreDefaults};
    const char* tags[3] = {"HUD_FOT", "HUD_VEH", "HUD_DEF"};
    for (int i = 0; i < 3; i++) {
        float x = (rects[i]->left + rects[i]->right) * 0.5f;
        float y = (rects[i]->top + rects[i]->bottom) * 0.5f -
                  CFontGetHeight(false) * 0.5f;
        CFontPrintString(x, y, CTextGet(TheText, tags[i]));
        CFontRenderFontBuffer();
    }
}

// 0x360F30
void KeyboardControlsScreen::KeyboardMappingSelection::Render(
    SelectScreen* screen, CVector2D pos, CVector2D size, float alpha) {
    CRGBA colour(255, 255, 255, 255);
    if (bInputDialogActive == 1) {
        uint8 grey = alpha > 0.0f ? 255 : 128;
        colour = CRGBA(grey, grey, grey, grey);
    }
    float y = pos.y + size.y * 0.5f - 8.0f - alpha;
    float height = alpha * 2.0f + 16.0f;
    auto* controls = static_cast<KeyboardControlsScreen*>(screen);
    bool conflicted = controls->IsConflictedControl(tag);
    GxtChar* title = GetTitle();
    if (conflicted) {
        CRGBA titleColour = colour;
        MenuScreenDrawTextDirect(screen, title, 0, 2, &titleColour,
                                 true, CVector2D(35.0f, y),
                                 CVector2D(300.0f, height), false,
                                 nullptr);
        CRGBA red(255, 0, 0, 255);
        MenuScreenDrawTextDirect(
            screen, controls->GetMappingFromTag(tag), 2, 2, &red,
            true, CVector2D(345.0f, y), CVector2D(280.0f, height),
            false, nullptr);
        CRGBA red2(255, 0, 0, 255);
        MenuScreenDrawTextDirect(screen, CTextGet(TheText, "MOB_X99"),
                                 0, 2, &red2, true,
                                 CVector2D(20.0f, y),
                                 CVector2D(10.0f, height), false,
                                 nullptr);
    } else {
        CRGBA titleColour = colour;
        MenuScreenDrawTextDirect(screen, title, 0, 2, &titleColour,
                                 true, CVector2D(20.0f, y),
                                 CVector2D(300.0f, height), false,
                                 nullptr);
        CRGBA mappingColour = colour;
        MenuScreenDrawTextDirect(
            screen, controls->GetMappingFromTag(tag), 2, 2,
            &mappingColour, true, CVector2D(345.0f, y),
            CVector2D(280.0f, height), false, nullptr);
    }
}

// 0x361234. dt unused.
void KeyboardControlsScreen::KeyboardMappingSelection::HandleInput(
    SelectScreen* screen, float) {
    if (CHIDImplements(HID_MAPPING_MENU_ACCEPT) &&
        CHIDIsReleased(HID_MAPPING_MENU_ACCEPT)) {
        ReportEvent(1);
        OnSelect(screen, data);
        return;
    }
    if (gMobileMenu.pointerState[lastDevice] != 0)
        return;
    ReportEvent(1);
    OnSelect(screen, data);
}
