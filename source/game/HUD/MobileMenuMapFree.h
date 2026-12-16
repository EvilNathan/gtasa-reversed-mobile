#pragma once

#include "MobileMenu.h" // MobileMenu, gMobileMenu, CRGBA,
                        // CVector2D, CRect (via Sprite2d.h)

// MobileMenuMapFree — free functions of original
// FrontEnd/MobileMenuMap.cpp (DWARF decl lines 30..623). All 8
// ledger symbols of that file reimplemented in
// MobileMenuMapFree.cpp from the arm64 disassembly at
// 0x368718..0x36A984 (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// NOTE (integration/dedupe, coordinator):
// - mapScroll (DWARF MobileMenuMap.cpp:46) is defined in the
//   .cpp; no other TU defines it yet.
// - Radar.h/Zones.h/Font.h/TouchInterface.h carry minimal
//   CRGBA/CRect/CVector2D copies that conflict with Sprite2d.h
//   in one TU, so the .cpp reaches CRadar/CFont/CSprite2d/
//   CHID/CTouchInterface/CTheZones/CText/CAudioEngine/
//   CPlaceName through asm-labelled externs (repo convention).
//   Their signatures/offsets are TERAMATI from the calls here.
// - Menu_MapInitPause tail-calls Menu_MapUpdate(0) after
//   clamping the offsets; it does not reset scale/area itself
//   (CRadar::SetMapCentreToPlayerCoords does that part).

extern float mapScroll; // 0x8BEAF8 in the locked build

bool IsWideScreen(); // 0x368718 (line 30)
void UpdateMapArea(bool bForceTouch); // 0x368744 (line 56)
// pTop/pBottom from MAP_OFFSET_Y, pLeft/pRight from
// MAP_OFFSET_X (line 80); right uses the aspect-scaled width
// only when not widescreen.
void CalculateMapLimits(float* pTop, float* pBottom,
                        float* pLeft, float* pRight); // 0x368824
bool ProcessMapTeleport(bool bClicked, float fElapsedTime);
                                                // 0x368898 (line 96)
void PlaceRedMarker(bool bClicked); // 0x3688A0 (line 216)
void Menu_MapInitPause();           // 0x368994 (line ~245)
void Menu_MapRender();              // 0x3699C0 (line 284)
void Menu_MapUpdate(float deltaTime); // 0x368A58 (line 623)
