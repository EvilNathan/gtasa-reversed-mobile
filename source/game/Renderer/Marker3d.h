#pragma once

// C3dMarker — original in Renderer/specialfx.cpp (DWARF decl
// Renderer/specialfx.h:208, size 0xB8). All 6 ledger C3dMarker
// symbols are reimplemented in Marker3d.cpp from the arm64
// disassembly of the locked target (0x6E72E0..0x6E78A8):
//   AddMarker 0x6E72E0, DeleteMarkerObject 0x6E7460,
//   Render 0x6E74A4, UpdateZCoordinate 0x6E776C,
//   IsZCoordinateUpToDate 0x6E7840,
//   SetZCoordinateIfNotUpToDate 0x6E7878.
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// The class layout is NOT redefined here: the canonical definition
// (with VALIDATE_SIZE 0xB8 and VALIDATE_OFFSET for every member)
// lives in Renderer/3dMarkers.h, shared with C3dMarkers whose
// m_aMarkerArray[32] embeds it. That header declares the 6 methods
// below as external; Marker3d.cpp now defines them (integration:
// the "defined elsewhere" comment there is stale once this TU is
// linked, and tests/test_3d_markers.cpp stubs these symbols strong,
// so it must drop those stubs when Marker3d.cpp joins its link).
//
// Layout (TERAMATI, DWARF + disassembly offsets agree):
//   0x00 CMatrix m_mat          0x50 RwObject* m_pRwObject
//   0x58 RpMaterial* m_pMaterial 0x60 uint16 m_nType (0x101=free)
//   0x62 bool m_bIsUsed         0x63 bool m_bIsActive
//   0x68 uint64 m_nIdentifier   0x70 RwRGBA rwColour
//   0x74 uint16 m_nPulsePeriod  0x76 int16 m_nRotateRate
//   0x78 uint32 m_nStartTime    0x7C float m_fPulseFraction
//   0x80 float m_fStdSize       0x84 float m_fSize
//   0x88 float m_fBrightness    0x8C float m_fCameraRange
//   0x90 CVector m_normal       0x9C int16 m_LastMapReadX
//   0x9E int16 m_LastMapReadY   0xA0 float m_LastMapReadResultZ
//   0xA4 float m_roofHeight     0xA8 CVector m_lastPosition
//   0xB4 uint32 m_OnScreenTestTime
// Note m_mat.tx/ty/tz (+0x30/+0x34/+0x38) double as the marker
// position for the Z-coordinate functions (TERAMATI).
//
// Quirks preserved (TERAMATI, see .cpp): AddMarker remaps type
// 3->clump[0], 2->clump[1], else clump[type] with no bounds check,
// and leaves m_bIsUsed/m_bIsActive/m_fBrightness/m_fCameraRange/
// m_normal/LastMapRead* untouched for the caller; DeleteMarkerObject
// dereferences m_pRwObject with no null check; Render forces alpha
// 0xFF for types 0/5/6 and scales the at-column by an extra 20 for
// type 2; UpdateZCoordinate ignores pos.z, tests collision at the
// matrix position (not pos), and stamps LastMapReadX/Y even when no
// ground was found.

#include "3dMarkers.h"

// The one member the canonical header does not validate.
VALIDATE_OFFSET(C3dMarker, m_pad64, 0x64);
