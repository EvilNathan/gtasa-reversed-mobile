#pragma once

#include "../../core/Types.h"
#include "../Core/Pools.h"  // CPool<T, U>
#include "../Core/Vector.h" // CVector

// CBoundBox + CStuntJump + CStuntJumpManager — originals in
// Control/stuntjump.h/.cpp (DWARF decl stuntjump.h:20/43/72).
// All 8 ledger rows with source_file_dwarf Control/stuntjump.cpp
// are reimplemented in StuntJumpManager.cpp from the arm64
// disassembly at 0x43029C..0x430C0C of the locked target build
// (SHA-256 12527bfd...c6af11, verified before starting): 7
// CStuntJumpManager symbols + CBoundBox::IsPointWithin.
// Save/Load (0x581440/0x5814F8) live in
// SaveLoad/savegame_overlay.cpp and are only declared here;
// GetNumStuntJumps is declared in DWARF (stuntjump.h:92) but has
// no out-of-line symbol (inlined), so its body is INFERENSI.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked otherwise.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/FileLoader.cpp defines a local `struct CBoundBox`
//   (float[6], same layout) and declares AddOne via asm label
//   returning void (original returns int32, value ignored there).
// - Core/Stats.cpp reaches m_iNumJumps via asm label; Core/Game.cpp
//   declares Init/Shutdown/ShutdownForRestart/Update as void EXT;
//   Core/GenericGameStorage.cpp declares Save/Load as void EXT
//   (original returns bool, value ignored there).
// - tests/collision_stubs.cpp carries weak stubs for AddOne,
//   Init, Shutdown, ShutdownForRestart, Update, Save, Load and
//   m_iNumJumps storage.

// CBoundBox (stuntjump.h:20, size 0x18, DWARF). The two ctors
// (stuntjump.h:23/24) have no out-of-line symbol (inlined);
// bodies INFERENSI. Note CVector's default member initialisers
// zero m_vecMin/m_vecMax here; whether the original default ctor
// did is BELUM TERBUKTI (every observed use overwrites both).
class CBoundBox {
public:
    CVector m_vecMin; // 0x00
    CVector m_vecMax; // 0x0C

    CBoundBox() = default;
    CBoundBox(CVector vecMin, CVector vecMax)
        : m_vecMin(vecMin), m_vecMax(vecMax) {}

    // 0x43029C. Inclusive on every side. NaN quirk (TERAMATI
    // branch order): a NaN in x/y (point or bound) passes its
    // check, but a NaN z or m_vecMax.z makes the final
    // point.z <= m_vecMax.z false, so the result is false.
    // Non-const in the original (DWARF this is CBoundBox*).
    bool IsPointWithin(const CVector& point);
};

VALIDATE_SIZE(CBoundBox, 0x18);
VALIDATE_OFFSET(CBoundBox, m_vecMin, 0x0);
VALIDATE_OFFSET(CBoundBox, m_vecMax, 0xC);

// CStuntJump (stuntjump.h:43, size 0x44, DWARF).
class CStuntJump {
public:
    CBoundBox m_bbStart;   // 0x00
    CBoundBox m_bbEnd;     // 0x18
    CVector m_vecCamera;   // 0x30
    int32 m_iScore;        // 0x3C
    bool m_bPassed;        // 0x40
    bool m_bFound;         // 0x41
    // 0x42..0x43 tail padding
};

VALIDATE_SIZE(CStuntJump, 0x44);
VALIDATE_OFFSET(CStuntJump, m_bbStart, 0x0);
VALIDATE_OFFSET(CStuntJump, m_bbEnd, 0x18);
VALIDATE_OFFSET(CStuntJump, m_vecCamera, 0x30);
VALIDATE_OFFSET(CStuntJump, m_iScore, 0x3C);
VALIDATE_OFFSET(CStuntJump, m_bPassed, 0x40);
VALIDATE_OFFSET(CStuntJump, m_bFound, 0x41);

// stuntjump.h:67 (DWARF typedef).
using CStuntJumpPool = CPool<CStuntJump, CStuntJump>;

VALIDATE_SIZE(CStuntJumpPool, 0x20);
VALIDATE_OFFSET(CStuntJumpPool, m_aStorage, 0x0);
VALIDATE_OFFSET(CStuntJumpPool, m_aFlags, 0x8);
VALIDATE_OFFSET(CStuntJumpPool, m_nSize, 0x10);
VALIDATE_OFFSET(CStuntJumpPool, m_nFreeIndex, 0x14);
VALIDATE_OFFSET(CStuntJumpPool, m_bOwnsArrays, 0x18);
VALIDATE_OFFSET(CStuntJumpPool, m_bDealWithNoMemory, 0x19);

// CStuntJumpManager (stuntjump.h:72, byte_size 1, all-static).
// Static addresses are the original globals (libGTASA+offset,
// TERAMATI via nm/GOT relocations); note the BSS order differs
// from declaration order for the last three int32/enum statics.
class CStuntJumpManager {
public:
    // stuntjump.h:78 (DWARF, byte_size 4).
    enum JumpState : int32 {
        JUMP_INACTIVE = 0,
        JUMP_JUMPING = 1,
        JUMP_LANDED = 2,
    };

    static CStuntJumpPool* mp_poolStuntJumps; // 0xA058A8
    static CStuntJump* mp_Active;             // 0xA058B0
    static bool m_bActive;                    // 0xA058B8
    static bool m_bHitReward;                 // 0xA058B9
    static int32 m_iTimer;                    // 0xA058BC
    static JumpState m_jumpState;             // 0xA058C0
    static int32 m_iNumJumps;                 // 0xA058C4
    static int32 m_iNumCompleted;             // 0xA058C8

    static void Init();               // 0x430300
    static void Shutdown();           // 0x4303BC
    static void ShutdownForRestart(); // 0x430438
    static void Update();             // 0x4304D0
    static void Render();             // 0x430AE8, empty body
    // 0x430AEC. Returns the pool index, or -1 when there is no
    // pool / the pool is full (TERAMATI; FileLoader ignores it).
    static int32 AddOne(const CBoundBox& bbStart,
                        const CBoundBox& bbEnd,
                        const CVector& vecCamera, int32 iScore);
    static void SetActive(bool active); // 0x430BF8

    // No out-of-line symbol (inlined); body INFERENSI.
    static int32 GetNumStuntJumps() { return m_iNumJumps; }

    static bool Save(); // 0x581440, SaveLoad/savegame_overlay.cpp
    static bool Load(); // 0x5814F8, SaveLoad/savegame_overlay.cpp
};

VALIDATE_SIZE(CStuntJumpManager, 0x1);
VALIDATE_SIZE(CStuntJumpManager::JumpState, 0x4);
