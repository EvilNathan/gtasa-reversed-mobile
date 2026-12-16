#pragma once

#include "../../core/Types.h"
#include "../Core/PlayerInfo.h" // CPlayerInfo (canonical layout)

// CPlayerInfoSaveStructure — original declared in Core/player.h:373
// (DWARF, byte_size 0x28), bodies in SaveLoad/savegame_overlay.cpp
// (ledger). Both ledger symbols (Construct 0x576D38, 148 bytes;
// Extract 0x576DCC, 156 bytes) are reimplemented in
// PlayerInfoSaveStructure.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// Int32/UInt16/UInt8 are int32/uint16/uint8 here (same ABI).
//
// Integration conflict (do not edit that file from here; dedupe
// when integrating): Core/PlayerInfo.cpp carries an anonymous
// duplicate of this layout (PlayerInfoSave) inlined into
// CPlayerInfo::Save/Load; this header is canonical and those
// bodies should use Construct/Extract instead.

class CPlayerInfoSaveStructure {
public:
    int32 m_Score;                      // 0x00 (player.h:377)
    uint16 m_CarDensityForCurrentZone;  // 0x04 (player.h:379)
    uint8 m_PlayerState;                // 0x06 (player.h:380)
    // 0x07 padding (never written by Construct, TERAMATI)
    float m_RoadDensityAroundPlayer;    // 0x08 (player.h:381)
    int32 m_DisplayScore;               // 0x0C (player.h:382)
    uint8 m_TimeLastEaten;              // 0x10 (player.h:383)
    // 0x11..0x13 padding (never written by Construct)
    int32 m_CollectablesPickedUp;       // 0x14 (player.h:384)
    int32 m_TotalNumCollectables;       // 0x18 (player.h:385)
    bool m_DoesNotGetTired;             // 0x1C (player.h:386)
    bool m_FastReload;                  // 0x1D (player.h:387)
    bool m_FireProof;                   // 0x1E (player.h:388)
    uint8 m_MaxHealth;                  // 0x1F (player.h:389)
    uint8 m_MaxArmour;                  // 0x20 (player.h:390)
    bool m_bGetOutOfJailFree;           // 0x21 (player.h:391)
    bool m_bFreeHealthCare;             // 0x22 (player.h:392)
    bool m_bCanDoDriveBy;               // 0x23 (player.h:393)
    uint8 m_nBustedAudioStatus;         // 0x24 (player.h:395)
    // 0x25 padding (never written by Construct)
    uint16 m_nLastBustMessageNumber;    // 0x26 (player.h:396)

    // 0x576D38 (player.h:398). Copies the 18 fields above out of
    // *info in declaration order; padding bytes are left as-is.
    // Quirk TERAMATI: TimeLastEaten (int16 in CPlayerInfo) is
    // saved as its low byte only (ldrb at info+0x180).
    void Construct(CPlayerInfo* info);

    // 0x576DCC (player.h:399). Copies the 18 fields back into
    // *info; every other CPlayerInfo field is left untouched.
    // Quirks TERAMATI: m_CarDensityForCurrentZone is stored into
    // info twice (before and after PlayerState), and
    // m_TimeLastEaten is zero-extended into the int16 field
    // (ldrb + strh), so values >= 0x80 come back positive.
    void Extract(CPlayerInfo* info);
};

VALIDATE_SIZE(CPlayerInfoSaveStructure, 0x28);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_Score, 0x00);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_CarDensityForCurrentZone, 0x04);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_PlayerState, 0x06);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_RoadDensityAroundPlayer, 0x08);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_DisplayScore, 0x0C);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_TimeLastEaten, 0x10);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_CollectablesPickedUp, 0x14);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_TotalNumCollectables, 0x18);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_DoesNotGetTired, 0x1C);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_FastReload, 0x1D);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_FireProof, 0x1E);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_MaxHealth, 0x1F);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_MaxArmour, 0x20);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_bGetOutOfJailFree, 0x21);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_bFreeHealthCare, 0x22);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_bCanDoDriveBy, 0x23);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_nBustedAudioStatus, 0x24);
VALIDATE_OFFSET(CPlayerInfoSaveStructure, m_nLastBustMessageNumber, 0x26);
