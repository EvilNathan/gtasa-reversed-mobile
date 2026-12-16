#pragma once

#include "PlantMgr.h" // CPlantColEntEntry / CPlantMgr (canonical)

// CPlantColEntEntry — original in Pipes/PC_PlantsMgr.cpp (DWARF
// decl Pipes/PC_PlantsMgr.h:152, size 0x28). The layout and the
// CPlantMgr list heads are canonical in Renderer/PlantMgr.h and
// reused here, not redefined. This TU implements the 2 ledger
// CPlantColEntEntry symbols from the arm64 disassembly of the
// locked target: ReleaseEntry (0x38F5E0, 208 bytes) and
// AddEntry (0x38FFD8, 220 bytes). Status: reversed, NOT
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PlantMgr.h still documents AddEntry/ReleaseEntry as
//   external; they are defined in PlantColEntEntry.cpp now.
// - CPlantLocTri::Release (0x390888) is not declared in
//   Objects/ProcObjects.h; PlantColEntEntry.cpp reaches it
//   through an asm-label external, like PlantMgr.cpp does.
//   Add the declaration there when that batch lands.
// - tests/collision_stubs.cpp weak-stubs both symbols here
//   (stub_plant__6/__7) and CPlantLocTri::Release
//   (stub_plant__2); the strong definitions here / in the
//   test win when linked together.
//
// Quirks preserved (TERAMATI, see PlantColEntEntry.cpp):
// - AddEntry stores m_pEntity and registers the reference
//   BEFORE checking collision data; on failure (no col data
//   or triangle count < 1) it returns nullptr with the entity
//   reference kept and the entry still on the unused list, so
//   a retry overwrites m_pEntity and registers a second
//   reference without cleaning up the first. A null entity
//   is dereferenced unchecked. m_nNumTris is written before
//   the allocation, whose result is dereferenced unchecked.
// - ReleaseEntry only clears m_nNumTris when m_LocTriArray
//   is non-null; with a null array the stale count survives.
//   The release loop re-reads m_nNumTris and m_LocTriArray
//   every iteration. Neither function guards against being
//   called on an entry already on the destination list: the
//   unlink always assumes the source list, so a double
//   ReleaseEntry re-pushes the entry onto the unused list.

VALIDATE_SIZE(CPlantColEntEntry, 0x28);
VALIDATE_OFFSET(CPlantColEntEntry, m_pEntity, 0x0);
VALIDATE_OFFSET(CPlantColEntEntry, m_LocTriArray, 0x8);
VALIDATE_OFFSET(CPlantColEntEntry, m_nNumTris, 0x10);
VALIDATE_OFFSET(CPlantColEntEntry, m_pNextEntry, 0x18);
VALIDATE_OFFSET(CPlantColEntEntry, m_pPrevEntry, 0x20);
