#pragma once

// FurnitureSubGroup_c — original in
// Interiors/FurnitureManager.h (DWARF decl line 200, byte
// size 0x38, TERAMATI). The class definition itself lives in
// Buildings/FurnitureManager.h and is reused here, NOT
// redefined; this header only adds the furniture pool global
// the bodies use. The 3 ledger symbols (GetFurniture/
// GetRandomId in FurnitureManager.cpp, AddFurniture in the
// InteriorInit overlay) are reimplemented in
// FurnitureSubGroup.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + disasm): no vtable, no ctor/dtor
// symbols (implicit ctor inlines to ListItem_c/List_c);
// ListItem_c base 0x00, m_id 0x10, m_furnitureList 0x18,
// m_onWindowTile/m_isTall/m_isStealable 0x30/0x31/0x32,
// size 0x38. DWARF bool8 is a typedef for uint8, so bool8
// params/returns mangle as 'h', never 'b' (TERAMATI).
//
// CONFLICT (do not edit those files from here; rename when
// integrating): FurnitureManager.h / FurnitureGroup.h name
// AddFurniture's last three uint8 params width/depth/rating,
// but the disassembly stores them to Furniture_c
// m_ratingMin (0x16) / m_ratingMax (0x17) / m_maxAngle
// (0x1B) and computes m_width/m_depth from the model's
// collision bounding box (TERAMATI 0x562884..0x5628AC). The
// .cpp definition uses the corrected names; mangling is
// unaffected.

#include "FurnitureManager.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FurnitureSubGroup_c, 0x38);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_id, 0x10);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_furnitureList, 0x18);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_onWindowTile, 0x30);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_isTall, 0x31);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_isStealable, 0x32);
#pragma GCC diagnostic pop

// Furniture pool (TERAMATI: g_furnitureStore at 0xC2A588,
// symbol size 0x2000 == 256 * 0x20). AddFurniture hands out
// slots via g_currFurnitureId (declared in
// FurnitureManager.h, 0xC2A580); the pool itself is not
// defined here.
extern Furniture_c g_furnitureStore[256];
