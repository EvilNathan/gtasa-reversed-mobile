#pragma once

#include "MobileSettings.h" // MobileSettings::settings, MS_* enum
                            // (canonical, via SelectScreen.h)

// MobileSettingsFree2 — the 2 remaining ledger free functions
// declared in original FrontEnd/MobileSettings.h, reimplemented
// in MobileSettingsFree2.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims TERAMATI (DWARF/disassembly)
// unless marked otherwise. Both read MobileSettings::settings
// (0x8BEB38) through the inlined MobileSettings::Get(setting)
// (DWARF inlined_subroutine, TERAMATI); no other state.
//
// NOTE (integration/dedupe, coordinator):
// - RwRenderState.cpp already declares AllowDistanceFog()
//   locally; it can include this header instead. Its test stub
//   (tests/test_rw_render_state.cpp) then collides if this TU
//   is linked there.
// - UseAdvancedShadows has no declaration in the repo yet
//   (Renderer/Shadows.cpp is its original home, DWARF).

bool AllowDistanceFog();               // 0x4F4200
bool UseAdvancedShadows(int32 type);   // 0x6DDDF4
