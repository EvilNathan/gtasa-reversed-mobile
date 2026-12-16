#pragma once

#include "../Objects/Garage.h" // CGarage/CGarageFlags (canonical)

// CSaveGarage — original in Control/Garages.h:370 (DWARF decl,
// size 0x50, no base/vtable TERAMATI: no _ZTV11CSaveGarage /
// _ZTI11CSaveGarage symbol). Both ledger CSaveGarage rows are
// reimplemented in SaveGarage.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256 12527bfd...):
// CopyGarageIntoSaveGarage 0x57CCA0,
// CopyGarageOutOfSaveGarage 0x57CD6C. Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Member names are INFERENSI from the CGarage fields copied
// to/from each offset; DWARF carries no member list for this
// class (TERAMATI). Offsets/types are TERAMATI from the two
// bodies: byte copies at 0x00/0x01/0x02/0x4C, 16 word copies
// 0x04..0x40, strcpy into Name at 0x44.
//
// Quirks preserved (TERAMATI):
// - Pad byte 0x03 and tail 0x4D..0x4F are never written by
//   either function (stale bytes survive a round trip).
// - Name is copied with unbounded strcpy (PLT 0x22B850 ->
//   strcpy@LIBC), not a bounded 8-byte copy: bytes after the
//   NUL in the destination stay stale, and a Name with no NUL
//   in its 8 bytes overflows into what follows.
// - CopyGarageOutOfSaveGarage nulls CGarage::pCarToCollect
//   (0x40); CopyGarageIntoSaveGarage has no slot for it (nor
//   for the door audio entity) and drops both.
//
// Integration conflicts (do not edit those files from here):
// - Objects/Garages.cpp keeps a file-local SaveGarageRecord
//   with this exact layout for CGarages::Save/Load; dedupe
//   onto CSaveGarage when integrating.
// - Ledger places the class under SaveLoad
//   (SaveLoad/savegame_overlay.cpp) and DWARF decl is
//   Control/Garages.h; this header sits in Buildings/ per
//   the worker assignment.

class CSaveGarage {
public:
    uint8 Type;             // 0x00
    uint8 State;            // 0x01
    CGarageFlags Flags;     // 0x02
    uint8 m_pad;            // 0x03, never written (quirk)
    float BaseX;            // 0x04
    float BaseY;            // 0x08
    float BaseZ;            // 0x0C
    float Delta1X;          // 0x10
    float Delta1Y;          // 0x14
    float Delta2X;          // 0x18
    float Delta2Y;          // 0x1C
    float CeilingZ;         // 0x20
    float Delta1Length;     // 0x24
    float Delta2Length;     // 0x28
    float MinX;             // 0x2C
    float MaxX;             // 0x30
    float MinY;             // 0x34
    float MaxY;             // 0x38
    float Openness;         // 0x3C
    uint32 TimeOfNextEvent; // 0x40
    char Name[8];           // 0x44
    uint8 OriginalType;     // 0x4C
    // 0x4D..0x4F tail padding, never written (quirk)

    void CopyGarageIntoSaveGarage(CGarage* garage);  // 0x57CCA0
    void CopyGarageOutOfSaveGarage(CGarage* garage); // 0x57CD6C
};

VALIDATE_SIZE(CSaveGarage, 0x50);
VALIDATE_OFFSET(CSaveGarage, Type, 0x00);
VALIDATE_OFFSET(CSaveGarage, State, 0x01);
VALIDATE_OFFSET(CSaveGarage, Flags, 0x02);
VALIDATE_OFFSET(CSaveGarage, BaseX, 0x04);
VALIDATE_OFFSET(CSaveGarage, CeilingZ, 0x20);
VALIDATE_OFFSET(CSaveGarage, Delta1Length, 0x24);
VALIDATE_OFFSET(CSaveGarage, MinX, 0x2C);
VALIDATE_OFFSET(CSaveGarage, Openness, 0x3C);
VALIDATE_OFFSET(CSaveGarage, TimeOfNextEvent, 0x40);
VALIDATE_OFFSET(CSaveGarage, Name, 0x44);
VALIDATE_OFFSET(CSaveGarage, OriginalType, 0x4C);
