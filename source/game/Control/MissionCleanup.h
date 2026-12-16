#pragma once

#include "../../core/Types.h"

// CMissionCleanup — Control/script.cpp in the original (DWARF decl
// Control/script.h:179, byte_size 0x25C). All 9 ledger rows
// (C1/C2 alias at one address + 7 methods, 0x3EF7AC..0x3F0940)
// reimplemented in MissionCleanup.cpp from the arm64 disassembly
// of the locked target build (SHA-256 12527bfd...c6af11).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The single instance is CTheScripts::MissionCleanUp (0x9F5C70,
// declared as uint8[604] in Scripts/TheScripts.h, which is the
// canonical header reused by MissionCleanup.cpp; its
// CRunningScript is a layout placeholder and is not redefined
// here). Integration conflicts (do not edit those files from
// here; dedupe when integrating): Scripts/TheScripts.cpp,
// Vehicles/CarCtrl.cpp, Peds/DecisionMakerTypes.cpp and
// tests/test_the_scripts.cpp carry local placeholder
// `class CMissionCleanup` declarations, and Core/Pools.cpp,
// Collision/ColStore.cpp, Buildings/IplStore.cpp reach the
// entries by raw offset/asm label. The definition below
// supersedes all of them; CTheScripts::MissionCleanUp should
// become CMissionCleanup (604 == 0x25C bytes).

// cleanup_entity_struct (Control/script.h:144, size 0x08, DWARF).
// Type values TERAMATI from Process/CheckIfCollision...:
// 1 vehicle, 2 ped, 3 object, 4 effect system, 5 ped group,
// 7 scripted 2d effect, 8 task sequence, 9 decision maker,
// 11 searchlight, 12 checkpoint, 13 script sprites/txd;
// 0 = free slot, 6 and 10 have no action in Process (the entry
// is still removed). Id is a pool handle (index<<8 | flag) for
// types 1..3 and a script-thing id for the rest (INFERENSI
// naming; the handle arithmetic is TERAMATI).
struct cleanup_entity_struct {
    uint8 Type; // 0x00
    // 0x01..0x03 padding (never written by ctor/Init/Add)
    int32 Id;   // 0x04
};

VALIDATE_SIZE(cleanup_entity_struct, 0x8);
VALIDATE_OFFSET(cleanup_entity_struct, Type, 0x0);
VALIDATE_OFFSET(cleanup_entity_struct, Id, 0x4);

class CMissionCleanup {
    // FindFree has no DWARF accessibility attribute, unlike the
    // public methods below: private in the original (TERAMATI).
    cleanup_entity_struct* FindFree(); // 0x3EF7F4

public:
    cleanup_entity_struct cleanup_entities[75]; // 0x000
    uint8 Count;                                // 0x258
    // 0x259..0x25B tail padding

    CMissionCleanup(); // 0x3EF7AC (C1/C2)
    void Init();       // 0x3EF7D0
    void Process();    // 0x3EFC7C
    void CheckIfCollisionHasLoadedForMissionObjects(); // 0x3EF81C
    void AddEntityToList(int32 id, uint8 type);        // 0x3EFAAC
    void RemoveEntityFromList(int32 id, uint8 type);   // 0x3EFAF0
    // Declared in DWARF (script.h:209) with no out-of-line
    // symbol in the target: inlined there. Body INFERENSI.
    cleanup_entity_struct* GetMissionEntities() {
        return cleanup_entities;
    }
    void DoFadeScrewUpCheck(); // 0x3F08D8
};

VALIDATE_SIZE(CMissionCleanup, 0x25C);
VALIDATE_OFFSET(CMissionCleanup, cleanup_entities, 0x0);
VALIDATE_OFFSET(CMissionCleanup, Count, 0x258);
