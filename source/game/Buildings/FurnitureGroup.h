#pragma once

// FurnitureGroup_c — original in Interiors/FurnitureManager.h
// (DWARF decl line 247, byte size 0x18, TERAMATI). The class
// definition itself lives in Buildings/FurnitureManager.h and
// is reused here, NOT redefined; this header only adds the
// subgroup pool global the bodies use. The 6 ledger symbols
// (Init/Exit/AddSubGroup/GetFurniture/GetRandomId in
// FurnitureManager.cpp, AddFurniture in the InteriorInit
// overlay) are reimplemented in FurnitureGroup.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + disasm): no vtable, no ctor/dtor
// symbols; the sole member is List_c m_subGroupList at 0x00
// (head 0x00, tail 0x08, count 0x10), total size 0x18.
// DWARF bool8 is a typedef for uint8, so the bool8 params and
// returns mangle as 'h', never 'b' (TERAMATI symbol table).

#include "FurnitureManager.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FurnitureGroup_c, 0x18);
VALIDATE_OFFSET(FurnitureGroup_c, m_subGroupList, 0x0);
#pragma GCC diagnostic pop

// Subgroup pool (TERAMATI: DWARF FurnitureSubGroup_c[128] at
// 0xC28980, symbol size 0x1C00 == 128 * 0x38). AddSubGroup
// hands out slots via g_currSubGroupId (declared in
// FurnitureManager.h, 0xC28978); the pool itself is not
// defined here.
extern FurnitureSubGroup_c g_subGroupStore[128];
