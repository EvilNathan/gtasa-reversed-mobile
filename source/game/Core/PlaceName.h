#pragma once

#include "../../core/Types.h"
#include "Zones.h" // CZone, CTheZones (canonical)

// CPlaceName — Core/user.cpp in the original (DWARF decl
// Core/user.h:14, byte_size 0x10). All 7 ledger symbols (ctor
// C1/C2 aliases counted separately) reimplemented in
// PlaceName.cpp from the arm64 disassembly at
// 0x504958..0x504BBC of the locked target build
// (SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device (verified only after Farhan's real-device
// A/B test). Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF user.h:21-22, TERAMATI): pNavZone is the zone
// currently being announced (not a name string — Display and
// Process call CZone::GetTranslatedName on it), Timer counts
// down in Process while the same zone stays current. Bytes
// 0x0A..0x0F are padding; the ctor/Init do not touch them
// (TERAMATI: only an 8-byte and a 2-byte store).
//
// NOTE (integration/dedupe, coordinator): Zones.h defines
// eLevelName (also defined by Game.h, forward-declared by
// World.h) and CZone without GetTranslatedName (that single
// CZone ledger symbol, 0x512058, is still unmapped).
// HUD/Hud.h cannot be included next to
// Control/EntryExitManager.h (both define CRect/CVector2D via
// Renderer/Sprite2d.h resp. Core/Range.h), and Core/World.h
// cannot either (its Entity.h also defines CRect), so
// PlaceName.cpp reaches CHud/CWorld/CGame statics and
// CZone::GetTranslatedName through asm-labelled externals
// with the original mangled names instead of redefining any
// class. GxtChar is spelled uint16 (same mangling 't').

class CPlaceName {
public:
    CZone* pNavZone; // 0x00
    uint16 Timer;    // 0x08, UInt16 in DWARF

    CPlaceName(); // 0x504958, pNavZone=nullptr, Timer=0
    void Init();  // 0x504964, identical body to the ctor
    // Translated name of the smallest zone at (x, y, playerZ);
    // z comes from the player ped (or its vehicle), 0 when
    // there is no ped. Does not touch pNavZone/Timer.
    uint16* GetForMap(float x, float y); // 0x504970
    // Recompute the current zone from the player position and
    // push its translated name to CHud every call; see
    // PlaceName.cpp for the switch/decrement rules.
    void Process(); // 0x504A40
    // Timer=250, CHud zone state/last name cleared;
    // pNavZone is NOT cleared (quirk, TERAMATI).
    void ProcessAfterFrontEndShutDown(); // 0x504B98
    // CHud::SetZoneName(pNavZone ? translated : nullptr, 0);
    // Timer untouched.
    void Display(); // 0x504B78
};
VALIDATE_SIZE(CPlaceName, 0x10);
VALIDATE_OFFSET(CPlaceName, pNavZone, 0x0);
VALIDATE_OFFSET(CPlaceName, Timer, 0x8);
