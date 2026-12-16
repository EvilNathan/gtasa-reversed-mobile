#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D

// CSetPiece — original in Control/setpieces.cpp/.h (DWARF decl
// setpieces.h:30, byte_size 0x20). All 3 ledger symbols of class
// CSetPiece reimplemented in SetPiece.cpp from the arm64
// disassembly at 0x42CDDC..0x42DDAC of the locked target build
// (SHA-256 12527bfd...c6af11). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. CSetPieces (plural) is already reversed
// separately in SetPieces.h/.cpp.
//
// Integration conflicts (do not edit those files from here):
// - SetPieces.h carries its own definition of CSetPiece (same
//   layout, only Update declared); the two headers cannot be
//   included in one TU until that copy is replaced by an
//   include of this header.
// - tests/test_set_pieces.cpp defines a strong CSetPiece::Update
//   stub; it will collide with SetPiece.cpp once both are linked
//   into one test binary.
// - Core/Game.cpp / Core/GenericGameStorage.cpp reach the
//   CSetPieces entry points through asm-label externs (noted in
//   SetPieces.h); unaffected by this header.

class CAutomobile;
class CCopPed;

class CSetPiece {
public:
    // Anonymous enum, DWARF setpieces.h:34, byte_size 4 (TERAMATI).
    enum {
        SP_NONE = 0,
        SP_TWOCOPCARSINALLEY = 1,
        SP_CARBLOCKINGPLAYERFROMSIDE = 2,
        SP_CARRAMMINGPLAYERFROMSIDE = 3,
        SP_CREATECOPPERONFOOT = 4,
        SP_CREATETWOCOPPERSONFOOT = 5,
        SP_TWOCARSBLOCKINGPLAYERFROMSIDE = 6,
        SP_TWOCARSRAMMINGPLAYERFROMSIDE = 7,
        SP_TWOFASTCOPCARSINALLEY = 8,
    };

    uint32 LastActivationTime;   // 0x00
    int16 iActivationAreaMinX;   // 0x04, fixed point: value * 4
    int16 iActivationAreaMinY;   // 0x06
    int16 iActivationAreaMaxX;   // 0x08
    int16 iActivationAreaMaxY;   // 0x0A
    int16 iGenerationCoors1X;    // 0x0C
    int16 iGenerationCoors1Y;    // 0x0E
    int16 iGenerationCoors2X;    // 0x10
    int16 iGenerationCoors2Y;    // 0x12
    int16 iHelperPoint1X;        // 0x14
    int16 iHelperPoint1Y;        // 0x16
    int16 iHelperPoint2X;        // 0x18
    int16 iHelperPoint2Y;        // 0x1A
    uint8 Type;                  // 0x1C
    uint8 m_pad1D[3];            // 0x1D

    void Update(); // 0x42CDDC
    // Parameter names Coors/DirectionPoint from DWARF
    // (setpieces.cpp:488/547, TERAMATI).
    CAutomobile* TryToGenerateCopCar(CVector2D Coors,
                                     CVector2D DirectionPoint);
    // 0x42DAC8
    CCopPed* TryToGenerateCopPed(CVector2D Coors); // 0x42DCB0
};

VALIDATE_SIZE(CSetPiece, 0x20);
VALIDATE_OFFSET(CSetPiece, LastActivationTime, 0x00);
VALIDATE_OFFSET(CSetPiece, iActivationAreaMinX, 0x04);
VALIDATE_OFFSET(CSetPiece, iActivationAreaMinY, 0x06);
VALIDATE_OFFSET(CSetPiece, iActivationAreaMaxX, 0x08);
VALIDATE_OFFSET(CSetPiece, iActivationAreaMaxY, 0x0A);
VALIDATE_OFFSET(CSetPiece, iGenerationCoors1X, 0x0C);
VALIDATE_OFFSET(CSetPiece, iGenerationCoors1Y, 0x0E);
VALIDATE_OFFSET(CSetPiece, iGenerationCoors2X, 0x10);
VALIDATE_OFFSET(CSetPiece, iGenerationCoors2Y, 0x12);
VALIDATE_OFFSET(CSetPiece, iHelperPoint1X, 0x14);
VALIDATE_OFFSET(CSetPiece, iHelperPoint1Y, 0x16);
VALIDATE_OFFSET(CSetPiece, iHelperPoint2X, 0x18);
VALIDATE_OFFSET(CSetPiece, iHelperPoint2Y, 0x1A);
VALIDATE_OFFSET(CSetPiece, Type, 0x1C);
