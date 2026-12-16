#pragma once

#include "../../core/Types.h"

class CPad;

// CPlayerCrossHair — original in Core/player.cpp (DWARF decl
// player.h:188, size 0x0C). Both ledger symbols (Update
// 0x4EFF18, Render 0x4F0CBC) reimplemented in
// PlayerCrossHair.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11, verified
// before starting). Status: reversed, NOT yet verified on
// device. Layout/names/signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating — this header is canonical):
// - Core/PlayerInfo.h carries an opaque CPlayerCrossHair
//   (uint8 m_bytes[0xC], Update decl only) embedded in
//   CPlayerInfo at +0x194. Replace it with this header; the
//   size/offset agree (0xC at 0x194, TERAMATI).
// - Weapons/WeaponEffects.cpp reaches Render through an
//   asm-labelled alias; tests/test_player_info.cpp and
//   tests/test_weapon_effects.cpp stub Update/Render. All
//   superseded by the real declarations below.
//
// Quirks kept (TERAMATI, see .cpp): no PlayerIndex bounds
// check in either function; clamp sends NaN to -0.9f; Render's
// OldTime history shift reads row [2] of a [2][5] array and
// its pulse scale always reads OldTime[PlayerIndex][0].
class CPlayerCrossHair {
public:
    bool bActivated;  // 0x00
    // 0x01..0x03 padding
    float TargetX;    // 0x04
    float TargetY;    // 0x08

    // Declared in DWARF (player.h:195/196) but no symbol in
    // the ledger (inlined in the original, INFERENSI);
    // declarations only, bodies BELUM TERBUKTI.
    void SwitchCrossHairOn();
    void SwitchCrossHairOff();

    void Update(int32 PlayerIndex, CPad* pPad); // 0x4EFF18
    void Render(int32 PlayerIndex);             // 0x4F0CBC
};

VALIDATE_SIZE(CPlayerCrossHair, 0xC);
VALIDATE_OFFSET(CPlayerCrossHair, bActivated, 0x00);
VALIDATE_OFFSET(CPlayerCrossHair, TargetX, 0x04);
VALIDATE_OFFSET(CPlayerCrossHair, TargetY, 0x08);
