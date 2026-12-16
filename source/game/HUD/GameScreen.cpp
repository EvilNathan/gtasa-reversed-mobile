// GameScreen — FrontEnd/MobileMenu.cpp (class defined in the
// .cpp at line 2202). Reversed from the arm64 disassembly of
// the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Title tag is FEH_LOA (the same tag SettingsScreen puts on
//   its game-options item), withBack true.
// - Four SettingSelections in the order MS_Traffic (4),
//   MS_Targeting (6), MS_CamHeight (10), MS_FrameLimiter
//   (30); each tag is settings[setting].name read at
//   construction time, slider fields zeroed, sliding false.
// - The MOB_SCI Social Club action is only added when
//   hasTouchScreen is set; MOB_RTD restore-defaults is
//   always added after it. Both ActionSelections carry
//   data 0, which both callbacks ignore.
// - renderLastAtBottom is set true only after every item has
//   been added (last write in the ctor).
// - The implicit deleting destructor calls
//   SelectScreen::~SelectScreen directly: CharSelectScreen's
//   curCharTex/newCharTex are not destroyed (inherited
//   quirk).
#include "GameScreen.h"

extern bool hasTouchScreen; // byte global, read with ldrb

// 0x36334C
GameScreen::GameScreen() : CharSelectScreen("FEH_LOA", true) {
    AddItem(new SettingSelection(MS_Traffic));
    AddItem(new SettingSelection(MS_Targeting));
    AddItem(new SettingSelection(MS_CamHeight));
    AddItem(new SettingSelection(MS_FrameLimiter));
    if (hasTouchScreen)
        AddItem(new ActionSelection("MOB_SCI", &OnSocialClub, 0));
    AddItem(new ActionSelection("MOB_RTD", &OnRestoreDefaults, 0));
    renderLastAtBottom = true;
}
