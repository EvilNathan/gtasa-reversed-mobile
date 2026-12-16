// DisplayScreen — FrontEnd/MobileMenu.cpp (class defined in
// the .cpp at line 3076). Reversed from the arm64 disassembly
// of the locked target; NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Item order is not enum order: Brightness first, then
//   Visuals, Resolution, DrawDistance, Shadows,
//   CarReflections, Subtitles, and finally the MOB_RTD
//   ActionSelection bound directly to
//   SelectScreen::OnRestoreDefaults (no DisplayScreen
//   wrapper, unlike AudioScreen/ControlsScreen) with data 0.
// - renderLastAtBottom is set true only after all eight
//   AddItem calls, so the restore item renders at the bottom.
// - No Update/Render/OnBack override: the vtable reuses
//   CharSelectScreen::Update/Render and MenuScreen::OnBack.
// - The implicit destructor (D0 0x363744) runs only
//   SelectScreen::~SelectScreen + operator delete; the
//   CharSelectScreen textures are not destroyed there.
#include "DisplayScreen.h"

// 0x363560
DisplayScreen::DisplayScreen() : CharSelectScreen("FEH_DIS", true) {
    AddItem(new SettingSelection(MS_Brightness));
    AddItem(new SettingSelection(MS_Visuals));
    AddItem(new SettingSelection(MS_Resolution));
    AddItem(new SettingSelection(MS_DrawDistance));
    AddItem(new SettingSelection(MS_Shadows));
    AddItem(new SettingSelection(MS_CarReflections));
    AddItem(new SettingSelection(MS_Subtitles));
    AddItem(new ActionSelection("MOB_RTD", &OnRestoreDefaults, 0));
    renderLastAtBottom = true;
}
