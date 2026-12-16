#pragma once

#include "../Core/Vector.h"

// CGridRef — original in Renderer/gridref.cpp (DWARF decl
// Renderer/gridref.h:43, byte_size 0x01: empty class, all
// members static). All 5 ledger CGridRef functions
// reimplemented in GridRef.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256 12527bfd...) at
// 0x6D27B8..0x6D2A10. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Layout (TERAMATI): GridRefList @ 0xCE31E4 is
// sGridRefList[10] (DWARF gridref.cpp:22; sGridRefList
// typedef gridref.h:37), 0xC80 bytes total up to
// displayWalls @ 0xCE3E64, i.e. 0x140 per row = 10 entries
// of 0x20 bytes. The member name inside sGridRefList is
// INFERENSI (DWARF anonymous struct).
//
// Quirks preserved (TERAMATI):
// - GetAreaName never returns a stored name: in-range
//   (x<=9, y<=9) it returns "" and out-of-range nullptr.
//   The x==0xFF / y==0xFF test compiled into it is dead
//   code, unreachable after the >9 bounds check.
// - GetArtistBugstarID has the same dead 0xFF tests, but
//   otherwise returns atoi() of the stored entry.
// - GetGridRefPositions(uint8*, uint8*) calls
//   FindPlayerCoors(-1) twice and discards the first result.
// - No clamping in GetGridRefPositions: out-of-world
//   coordinates wrap through the uint8 truncation.
// - Init does not bounds-check the parsed letter/number
//   before indexing GridRefList, and sscanf's %s writes
//   unbounded into a 32-byte stack buffer.

struct sGridRefList {
    char name[10][32]; // 0x00, member name INFERENSI
};

VALIDATE_SIZE(sGridRefList, 0x140);
VALIDATE_OFFSET(sGridRefList, name, 0x0);

extern sGridRefList GridRefList[10]; // 0xCE31E4

class CGridRef {
public:
    // bool8 in DWARF (typedef of unsigned char), hence uint8
    // here, not bool. Addresses TERAMATI via nm/DWARF.
    static uint8 displayWalls;       // 0xCE3E64, gridref.h:47
    static uint8 displayAllTheWalls; // 0xCE3E65
    static uint8 displayCamCords;    // 0xCE3E66
    static uint8 displayGridRef;     // 0xCE3E67, gridref.h:50

    static void Init(); // 0x6D27B8
    static void GetGridRefPositions(CVector pos, uint8* x,
                                    uint8* y); // 0x6D28D0
    static void GetGridRefPositions(uint8* x,
                                    uint8* y); // 0x6D290C
    static char* GetAreaName(uint8 x, uint8 y); // 0x6D2974
    static int32 GetArtistBugstarID(uint8 x,
                                    uint8 y); // 0x6D29B8
};

VALIDATE_SIZE(CGridRef, 0x1);
