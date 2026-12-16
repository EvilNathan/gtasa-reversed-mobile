#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D

// CSetPieces + CSetPiece layout — original in
// Control/setpieces.cpp/.h (DWARF decl setpieces.h:30 / :103).
// All 5 ledger symbols of class CSetPieces reimplemented in
// SetPieces.cpp from the arm64 disassembly at 0x42CC80..0x42CDDC
// and 0x580934..0x5809E0 of the locked target build
// (SHA-256 12527bfd...c6af11). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// CSetPiece::Update (0x42CDDC) belongs to class CSetPiece, not
// CSetPieces, so it is only declared here; its body is another
// worker's ledger rows. The CSetPiece ctor (DWARF setpieces.h:71)
// has no out-of-line symbol (inlined into the static initializer)
// and is not declared; what it writes is BELUM TERBUKTI from these
// 5 functions (AddOne never touches LastActivationTime or the
// 0x1D..0x1F pad).
//
// Integration conflicts (do not edit those files from here):
// Core/Game.cpp reaches Init/Update and Core/GenericGameStorage.cpp
// reaches Save/Load through asm-label externs; once this header is
// included there those placeholders must go. Save/Load return bool
// (DWARF + w0=1), which the ledger demangling omits.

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
    uint8 m_pad1D[3];            // 0x1D, never written by AddOne

    void Update(); // 0x42CDDC, class CSetPiece (not reversed here)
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

class CSetPieces {
public:
    enum {
        MAXNUMSETPIECES = 210, // DWARF aSetPieces[210] (TERAMATI);
                               // enumerator name INFERENSI
    };

    static int32 NumSetPieces;                    // 0xA00850
    static bool bDebug;                           // 0xA00854
    static CSetPiece aSetPieces[MAXNUMSETPIECES]; // 0xA00858

    static void Init(); // 0x42CC80
    // Parameter order/names INFERENSI from where each vector lands
    // (TERAMATI): the first two are unordered activation-area
    // corners (component-wise min/max is stored), then generation
    // coors and helper points interleaved 1,1,2,2. All coordinates
    // are stored as int16 fixed point (value * 4, truncated).
    static void AddOne(uint8 Type, CVector2D ActivationAreaCorner1,
                       CVector2D ActivationAreaCorner2,
                       CVector2D GenerationCoors1,
                       CVector2D HelperPoint1,
                       CVector2D GenerationCoors2,
                       CVector2D HelperPoint2); // 0x42CC9C
    static void Update();                       // 0x42CD30
    static bool Save();                         // 0x580934
    static bool Load();                         // 0x5809AC
};

VALIDATE_SIZE(CSetPieces, 0x1);
