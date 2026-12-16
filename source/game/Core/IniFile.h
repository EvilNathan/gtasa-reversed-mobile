#pragma once

#include "../../core/Types.h"

// CIniFile -- Core/inifile.cpp in the original (DWARF decl
// Core/inifile.h:12, byte_size 0x01: empty class, all members
// static, TERAMATI). The single ledger symbol, LoadIniFile
// 0x4D70FC, is reimplemented in IniFile.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// No canonical CIniFile definition exists elsewhere in this
// repo (Game.cpp reaches LoadIniFile through an asm-labelled
// alias, same mangled name, so it dedupes at link time), so
// the class is defined here. No instance layout, no vtable,
// no base; VALIDATE_SIZE pins the DWARF size. There are no
// instance members, so no VALIDATE_OFFSET applies.
//
// CONFLICTS (do not edit those files from here; dedupe when
// integrating):
// - tests/collision_stubs.cpp weak-stubs LoadIniFile; the
//   strong definition here wins at link time.

class CIniFile {
public:
    static float PedNumberMultiplier; // 0x885DA4, init 1.0f
    static float CarNumberMultiplier; // 0x885DA8, init 1.0f

    static void LoadIniFile(); // 0x4D70FC
};

VALIDATE_SIZE(CIniFile, 0x1);
