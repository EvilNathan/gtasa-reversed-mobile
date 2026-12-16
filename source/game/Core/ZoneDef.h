#pragma once

// CZoneDef — canonical layout/declarations live in Renderer/CullZones.h
// (DWARF Renderer/zonecull.h:42, byte_size 0x10, TERAMATI); reused here
// instead of redefining the class. The 3 ledger definitions are in
// ZoneDef.cpp, reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...): FindCenter 0x6F3D40,
// FindBoundingBox 0x6F3DB4, IsPointWithin 0x6F3E68.
// Status: reversed, NOT yet verified on device.
#include "../Renderer/CullZones.h"

// Full offset pinning (canonical header validates a subset).
VALIDATE_SIZE(CZoneDef, 0x10);
VALIDATE_OFFSET(CZoneDef, CornerX, 0x0);
VALIDATE_OFFSET(CZoneDef, CornerY, 0x2);
VALIDATE_OFFSET(CZoneDef, Vec1X, 0x4);
VALIDATE_OFFSET(CZoneDef, Vec1Y, 0x6);
VALIDATE_OFFSET(CZoneDef, Vec2X, 0x8);
VALIDATE_OFFSET(CZoneDef, Vec2Y, 0xA);
VALIDATE_OFFSET(CZoneDef, MinZ, 0xC);
VALIDATE_OFFSET(CZoneDef, MaxZ, 0xE);
