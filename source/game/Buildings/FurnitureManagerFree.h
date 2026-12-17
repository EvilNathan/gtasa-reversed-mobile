#pragma once

#include "FurnitureGroup.h"    // g_subGroupStore[128] (canonical)
#include "FurnitureSubGroup.h" // g_furnitureStore[256] (canonical)

// FurnitureManagerFree -- the 2 game-scope ledger symbols of
// the original Interiors/FurnitureManager.cpp not yet
// reversed (ledger filter exact: source_file_dwarf=
// 'AndNSight/C:/Projects/GTASANew/Code/Interiors/'
// 'FurnitureManager.cpp', scope='game', status != reversed),
// reimplemented in FurnitureManagerFree.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11, verified). The third ledger row for that
// file, _GLOBAL__sub_I_FurnitureManager.cpp (0x2364C8, size
// 184), is scope='library' and is NOT part of this batch.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (disassembly/relocations/symbols/DWARF of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Both bodies are compiler-generated array destructors for
// the two file-scope pools defined in FurnitureManager.cpp:
// g_subGroupStore (FurnitureSubGroup_c[128] at 0xC28980,
// DWARF decl line 37, symbol size 0x1C00) and
// g_furnitureStore (Furniture_c[256] at 0xC2A588, decl
// line 40, symbol size 0x2000). The pools are NOT redefined
// here (defining them would also emit the library-scope
// _GLOBAL__sub_I_... registrar); they are declared by the
// canonical headers above. Element layouts and
// VALIDATE_SIZE/VALIDATE_OFFSET live in FurnitureManager.h
// (FurnitureSubGroup_c size 0x38, ListItem_c base +0x00,
// m_id +0x10, m_furnitureList +0x18; Furniture_c size 0x20,
// ListItem_c base +0x00) and Fx/FxList.h (ListItem_c size
// 0x10, List_c size 0x18); no new struct is defined here.
//
// _GLOBAL__sub_I_FurnitureManager.cpp context (TERAMATI,
// library scope, not implemented here): constructs
// g_furnitureMan (0xC24888, FurnitureManager_c C2) and
// registers its D2 with __cxa_atexit, constructs
// g_subGroupStore[0..127] (ListItem_c C2, then List_c C1 at
// +0x18), registers the first destructor below with
// __cxa_atexit(dtor, nullptr, __dso_handle), constructs
// g_furnitureStore[0..255] (ListItem_c C2), and tail-calls
// __cxa_atexit for the second destructor. So at exit the
// furniture pool is destroyed before the subgroup pool,
// and both before g_furnitureMan (reverse registration).
//
// Integration conflicts (do not edit those files from here):
// - No TU in tree defines g_subGroupStore/g_furnitureStore
//   yet (only weak tests/collision_stubs.cpp placeholders
//   and test-local definitions); the coordinator must give
//   the pools exactly one strong definition when
//   integrating, without letting the compiler emit a second
//   pair of __cxx_global_array_dtor symbols clashing with
//   the two below.
// - The originals are local (t) symbols; these are declared
//   under invented extern "C" names bound to the exact
//   original symbol names (global T) so tests/other TUs
//   can link them, as in EventsFree/CameraFree.

static_assert(sizeof(g_subGroupStore) == 0x1C00,
              "g_subGroupStore symbol size");
static_assert(sizeof(g_furnitureStore) == 0x2000,
              "g_furnitureStore symbol size");

// 0x236448, size 72 (__cxx_global_array_dtor, DWARF decl
// FurnitureManager.cpp:37). Destroys g_subGroupStore in
// reverse order 127..0 (stride 0x38, first element touched
// at base+0x1BE0 == &g_subGroupStore[127].m_furnitureList):
// per element List_c::~List_c (D1, 0x43D7D0) on
// m_furnitureList (+0x18) runs before ListItem_c::
// ~ListItem_c (D2, 0x43D7C0) on the base (+0x00), the
// reverse of construction. Quirk: no other member (m_id,
// the bool8 flags, tail padding) is touched, there is no
// null/once guard, and the __cxa_atexit argument (nullptr)
// is ignored -- calling it twice destroys twice.
extern "C" void FurnitureManagerFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.FurnitureManagerFree");

// 0x236490, size 56 (__cxx_global_array_dtor.3, DWARF decl
// FurnitureManager.cpp:40). Destroys g_furnitureStore in
// reverse order 255..0 (stride 0x20, offsets 0x1FE0 down
// to 0): per element only ListItem_c::~ListItem_c (D2,
// 0x43D7C0) on the base (+0x00) runs. Quirk: every
// Furniture_c field (+0x10..0x1B) is left untouched, there
// is no null/once guard, and the __cxa_atexit argument
// (nullptr) is ignored -- calling it twice destroys twice.
extern "C" void FurnitureManagerFreeGlobalArrayDtor3()
    asm("__cxx_global_array_dtor.3.FurnitureManagerFree");
