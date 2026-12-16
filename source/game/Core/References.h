#pragma once

#include "../../core/Types.h"
#include "Entity.h" // CReference (0x10), CEntity::pReferences

// CReferences — original in Core/references.cpp, decl
// Core/references.h:40 (DWARF, byte_size 1: all-static).
// All 4 ledger CReferences symbols reimplemented in
// References.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly/nm of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// CReference itself lives in Entity.h (size 0x10, pNext +0x00,
// ppReferenceAddress +0x08); the node pool below is the only
// storage. aRefs is 0xBB80 bytes in .bss (nm -S), i.e. exactly
// 3000 nodes; the constant's original name (MAX_REFERENCES?)
// is BELUM TERBUKTI from this binary.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp, Core/World.cpp and Core/GameLogic.cpp
//   each carry a local minimal `class CReferences` (pEmptyList
//   only / PruneAllReferencesInWorld only /
//   RemoveReferencesToPlayer only); replace with this header.
// - Core/Game.cpp reaches Init through an asm-labelled EXT
//   alias; the real method below supersedes it.
// - tests/collision_stubs.cpp weak-stubs pEmptyList,
//   PruneAllReferencesInWorld and RemoveReferencesToPlayer,
//   and tests/test_entity.cpp weak-defines pEmptyList; the
//   strong definitions in References.cpp win at link time.
// - The free function CheckReferences(CEntity*) 0x4F3EC0 in
//   the same TU (ledger class empty) is NOT part of this
//   class and is not reversed here; TERAMATI it just walks
//   entity->pReferences to the null terminator with no body.

class CReferences {
public:
    static CReference* pEmptyList;   // 0xBC3D18
    static CReference aRefs[3000];   // 0xBC3D20, 0xBB80 bytes

    static void Init();                    // 0x4F3B04
    static int32 ListSize(CReference* list); // 0x4F3B3C
    static void RemoveReferencesToPlayer();  // 0x4F3ED0
    static void PruneAllReferencesInWorld(); // 0x4F404C
};

VALIDATE_SIZE(CReferences, 0x1);
