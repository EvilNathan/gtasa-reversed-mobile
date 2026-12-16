#pragma once

#include "../../core/Types.h"

// CBridge — original in Control/bridge.cpp (DWARF decl
// bridge.h:21, byte_size 1, all-static; members bridge.h:26-35,
// methods bridge.h:38-46). All 5 ledger CBridge rows are
// reimplemented in Bridge.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11),
// 0x3A6BA8..0x3A6BC4. Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device test).
// Claims are TERAMATI (DWARF/disassembly/symbol table of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// QUIRK (TERAMATI): in this build the whole bridge system is
// stubbed out — Init/Update/FindBridgeEntities are a bare `ret`
// and ShouldLightsBeFlashing/ThisIsABridgeObjectMovingUp return
// false unconditionally (argument and statics never read). The
// 10 statics below still exist in .bss (zero-initialised) but
// nothing in these 5 functions touches them. INFERENSI: the
// lift-bridge logic was disabled for this port (no lift bridge
// in the mobile map set); BELUM TERBUKTI whether other code
// writes the statics directly.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp and Core/PlayerInfo.cpp carry local
//   placeholder declarations of this class (one method each,
//   signatures agree with this header); Core/Game.cpp reaches
//   Init/Update through asm-labelled externs. This header
//   supersedes all three.
// - tests/collision_stubs.cpp weak-stubs Init, Update,
//   ShouldLightsBeFlashing and ThisIsABridgeObjectMovingUp;
//   the strong definitions in Bridge.cpp win. FindBridge-
//   Entities has no stub there.

class CEntity; // canonical definition in Core/Entity.h

class CBridge {
public:
    static uint32 TimeOfBridgeBecomingOperational; // 0x9767C8
    static int32 State;                            // 0x9767CC
    static int32 OldState;                         // 0x9767D0
    static float OldLift;                          // 0x9767D4
    static CEntity* pLiftPart;                     // 0x9767D8
    static CEntity* pLiftRoad;                     // 0x9767E0
    static CEntity* pWeight;                       // 0x9767E8
    static float DefaultZLiftPart;                 // 0x9767F0
    static float DefaultZLiftRoad;                 // 0x9767F4
    static float DefaultZLiftWeight;               // 0x9767F8

    static void Init();                 // 0x3A6BA8
    static void Update();               // 0x3A6BAC
    static bool ShouldLightsBeFlashing(); // 0x3A6BB0
    static void FindBridgeEntities();   // 0x3A6BB8
    // Parameter name INFERENSI (PlayerInfo.cpp passes a model
    // index); DWARF type is UInt32, never read by the body.
    static bool ThisIsABridgeObjectMovingUp(uint32 modelIndex);
    // 0x3A6BBC
};

VALIDATE_SIZE(CBridge, 0x1);
