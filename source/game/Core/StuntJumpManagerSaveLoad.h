#pragma once

#include "../Control/StuntJumpManager.h" // CStuntJumpManager (canonical)
#include "GenericGameStorage.h"          // CGenericGameStorage (canonical)

// CStuntJumpManager::Save / ::Load — bodies in
// SaveLoad/savegame_overlay.cpp (DWARF compile unit, TERAMATI),
// declared in Control/stuntjump.h with the rest of the class.
// The other 7 CStuntJumpManager functions already live in
// source/game/Control/StuntJumpManager.cpp, so these two are
// reimplemented in StuntJumpManagerSaveLoad.cpp instead of
// editing that file. Addresses/sizes (ledger, locked target
// libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting): Save 0x581440 (184 bytes), Load 0x5814F8 (232
// bytes). Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (disassembly + GOT/PLT relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Save format (TERAMATI, no header/tag of its own):
//   int32 m_iNumJumps, then one raw 0x44-byte CStuntJump image
//   per occupied pool slot, in slot order. The count is the
//   m_iNumJumps static, NOT the number of records actually
//   written; the two can disagree (quirk, see .cpp).
// Load reads the int32 count, then that many raw 0x44-byte
// images into freshly allocated pool slots, and finally stores
// the count back into m_iNumJumps. m_iNumCompleted is neither
// saved nor restored (TERAMATI: no reference in either body).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/GenericGameStorage.cpp declares Save/Load as void EXT
//   (original returns bool, value ignored there).
// - tests/collision_stubs.cpp carries weak stubs for Save/Load
//   and m_iNumJumps storage; tests/test_generic_game_storage.cpp
//   stubs Save/Load too. Both yield to these definitions.
// - CMakeLists.txt does not list StuntJumpManagerSaveLoad.cpp
//   yet (coordinator adds it next to Control/StuntJumpManager.cpp).

// Record layout revalidated here (canonical definitions and the
// full offset list are in Control/StuntJumpManager.h).
VALIDATE_SIZE(CStuntJump, 0x44);
VALIDATE_OFFSET(CStuntJump, m_iScore, 0x3C);
VALIDATE_OFFSET(CStuntJump, m_bPassed, 0x40);
VALIDATE_OFFSET(CStuntJump, m_bFound, 0x41);
VALIDATE_SIZE(CStuntJumpManager, 0x1);
