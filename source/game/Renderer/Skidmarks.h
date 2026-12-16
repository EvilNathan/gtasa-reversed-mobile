#pragma once

#include "../Core/SurfaceInfos.h" // eSkidmarkType (canonical)
#include "../Core/Vector.h"       // CVector (canonical)

// CSkidmarks + CActiveSkidmark — original in Renderer/skidmarks.cpp
// (DWARF decl Renderer/skidmarks.h:44/77, CActiveSkidmark size
// 0x158, CSkidmarks size 0x01 all-static). All 7 ledger CSkidmarks
// functions reimplemented in Skidmarks.cpp from the arm64
// disassembly of the locked target at 0x6E2E1C..0x6E371C.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Game.cpp reaches Init/Shutdown/Clear/Update through EXT
//   asm-label declarations; tests/collision_stubs.cpp weak-stubs
//   the same four, so the strong definitions here win.
// - eSkidmarkType lives in Core/SurfaceInfos.h (its DWARF home is
//   Renderer/Skidmarks.h:28); included, not redefined.
// - Sprite2d.h's CRGBA declares an external destructor that has
//   no symbol in the locked build (only the ctor at 0x6C5998);
//   Skidmarks.cpp therefore references ~CRGBA where the original
//   TU called no destructor (see Skidmarks.cpp).
//
// Quirks preserved (TERAMATI, details in Skidmarks.cpp):
// - Clear/Init only zero Status+bUpdatedThisFrame per slot (one
//   16-bit store); ID/NumPoints/points stay stale.
// - RegisterOne's bool* overload reads the first bool as a raw
//   byte eSkidmarkType (0/1 in practice) unless *pBloody forces
//   BLOODY; the type overload still lets *pBloody override the
//   passed type on slot creation, and a bloody-flag mismatch on
//   an existing slot deactivates it without setting
//   bUpdatedThisFrame.
// - A point arriving <101 ms after LastPointStoredTime only
//   overwrites aPoints[NumPoints]; the timestamp is not moved.
// - Render dereferences gpSkidTex unconditionally, sets render
//   state 6 only on exit, calls LittleTest per drawn skidmark,
//   and leaves vertex normals untouched in TempVertexBuffer.

// CActiveSkidmark (Renderer/skidmarks.h:44, size 0x158).
class CActiveSkidmark {
public:
    // Status values (unnamed enum, skidmarks.h:60, DWARF).
    enum {
        EMPTY = 0,
        ACTIVE = 1,
        INACTIVE = 2,
    };

    CVector aPoints[16];       // 0x00
    float SidesX[16];          // 0xC0
    float SidesY[16];          // 0x100
    uint32 ID;                 // 0x140
    uint32 LastPointStoredTime;// 0x144
    uint32 FadeOutTime;        // 0x148
    uint32 RemoveTime;         // 0x14C
    eSkidmarkType Type;        // 0x150
    int16 NumPoints;           // 0x154
    uint8 Status;              // 0x156
    bool bUpdatedThisFrame;    // 0x157
};
VALIDATE_SIZE(CActiveSkidmark, 0x158);
VALIDATE_OFFSET(CActiveSkidmark, aPoints, 0x0);
VALIDATE_OFFSET(CActiveSkidmark, SidesX, 0xC0);
VALIDATE_OFFSET(CActiveSkidmark, SidesY, 0x100);
VALIDATE_OFFSET(CActiveSkidmark, ID, 0x140);
VALIDATE_OFFSET(CActiveSkidmark, LastPointStoredTime, 0x144);
VALIDATE_OFFSET(CActiveSkidmark, FadeOutTime, 0x148);
VALIDATE_OFFSET(CActiveSkidmark, RemoveTime, 0x14C);
VALIDATE_OFFSET(CActiveSkidmark, Type, 0x150);
VALIDATE_OFFSET(CActiveSkidmark, NumPoints, 0x154);
VALIDATE_OFFSET(CActiveSkidmark, Status, 0x156);
VALIDATE_OFFSET(CActiveSkidmark, bUpdatedThisFrame, 0x157);

class CSkidmarks {
public:
    static CActiveSkidmark aSkidmarks[32]; // 0xCF7918

    static void Init();     // 0x6E2E1C
    static void Shutdown(); // 0x6E2EBC
    static void Clear();    // 0x6E2EE4
    static void Update();   // 0x6E2F08
    static void Render();   // 0x6E2FB4
    // Parameter names INFERENSI from use (dirX/dirY normalised
    // into the side-width factor, width scaled by 0.5); the
    // first bool* name is BELUM TERBUKTI — only its byte value
    // is read, as the eSkidmarkType when *pBloody is false.
    static void RegisterOne(uint32 id, const CVector& pos,
                            float dirX, float dirY, bool* pTypeFlag,
                            bool* pBloody, float width); // 0x6E3324
    static void RegisterOne(uint32 id, const CVector& pos,
                            float dirX, float dirY,
                            eSkidmarkType type, bool* pBloody,
                            float width); // 0x6E333C
};
VALIDATE_SIZE(CSkidmarks, 0x1);
