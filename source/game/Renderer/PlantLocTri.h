#pragma once

#include "../Objects/ProcObjects.h" // CPlantLocTri layout, bool8, RwV3d

// CPlantLocTri::Add / ::Release — originals in
// Pipes/PC_PlantsMgr.cpp, DWARF decl Pipes/PC_PlantsMgr.h:208
// (class, size 0x60), Add :218, Release :219. Both ledger
// symbols reimplemented in PlantLocTri.cpp from the arm64
// disassembly of the locked target: Release 0x390888 (268 B),
// Add 0x390994 (700 B). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The layout is canonical in Objects/ProcObjects.h and reused
// here, not redefined: m_V1/m_V2/m_V3 0x00/0x0C/0x18,
// m_Center 0x24, m_SphereRadius 0x30, m_Seed[3] 0x34,
// m_nMaxNumPlants[3] 0x40, m_nSurfaceType 0x46, m_nLighting
// 0x47, createsPlants/createsObjects/createdObjects/m_pad
// bitfields at 0x48 (bits 0/1/2/3..7), m_pNextTri 0x50,
// m_pPrevTri 0x58.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Objects/ProcObjects.h defines CPlantLocTri with no
//   Add/Release declarations, and a member cannot be declared
//   after the class, so both bodies are free functions carrying
//   the exact original mangled names via asm labels. When the
//   declarations land in ProcObjects.h, convert these to member
//   definitions; the symbols do not change.
// - Renderer/PlantMgr.cpp reaches Add/Release through asm-label
//   externals (compatible), tests/test_plant_mgr.cpp has strong
//   stubs for both (must go when that test links this TU), and
//   tests/collision_stubs.cpp weak-stubs both (the strong
//   definitions here win).
// - Renderer/PlantSurfPropMgr.h cannot be included together
//   with Objects/ProcObjects.h (both define RwRGBA, with
//   different member names), so PlantLocTri.cpp reaches
//   CPlantSurfPropMgr::GetSurfProperties through an asm-label
//   external and a layout-only view of CPlantSurfProp. Include
//   the canonical header once RwRGBA is deduped.
//
// Quirks preserved (TERAMATI, see PlantLocTri.cpp):
// - Add overwrites the vertices/centre/radius/surface/lighting
//   and the creates* bits before it can fail; on failure
//   (no surface properties, or zero total plant count for a
//   plants-only triangle) it returns nullptr with the triangle
//   still linked in the unused list and m_Seed/m_nMaxNumPlants
//   left stale.
// - createsPlants/createsObjects are truncated to bit 0 each.
// - m_SphereRadius is 1.75 * distance(centre, V1) only, not the
//   farthest vertex.
// - Objects-only triangles (createsObjects && !createsPlants)
//   skip the surface-property lookup entirely and live on
//   m_CloseLocTriListHead[3]; Release marks them with surface
//   type 0xFE instead of 0xFF. A plants+objects triangle whose
//   plant count comes out zero is demoted to that path
//   (createsPlants cleared), still without writing seeds/counts.
// - The plant-slot id from the surface properties indexes
//   m_CloseLocTriListHead[4] unchecked, in both Add and Release.
// - Release dereferences the surface properties only when the
//   triangle is the head of its close list (m_pPrevTri ==
//   nullptr); a null result is otherwise harmless there, and
//   fatal for a head triangle. It zeroes m_nMaxNumPlants and
//   the three flag bits (m_pad survives) but leaves vertices,
//   centre, radius, seeds and m_nLighting untouched.
// - Both functions assume a triangle with m_pPrevTri == nullptr
//   is the head of the expected list (unused for Add, the
//   matching close list for Release) and overwrite that head
//   pointer without checking it points at the triangle.

// Extra offset checks beyond ProcObjects.h's, for the fields
// this TU writes that it does not already validate.
VALIDATE_OFFSET(CPlantLocTri, m_SphereRadius, 0x30);
VALIDATE_OFFSET(CPlantLocTri, m_Seed, 0x34);
VALIDATE_OFFSET(CPlantLocTri, m_nMaxNumPlants, 0x40);

// CPlantLocTri::Add (0x390994). Moves tri from the unused list
// to a close list and returns tri, or returns nullptr leaving
// tri in the unused list (see quirks above). Parameter names
// INFERENSI (DWARF carries no names).
CPlantLocTri* PlantLocTriAdd(CPlantLocTri* tri, const RwV3d& v1,
                             const RwV3d& v2, const RwV3d& v3,
                             uint8 surfaceType, uint8 lighting,
                             bool8 createsPlants, bool8 createsObjects)
    asm("_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh");

// CPlantLocTri::Release (0x390888). Removes spawned objects if
// any were created, unlinks tri from its close list and pushes
// it on the unused list.
void PlantLocTriRelease(CPlantLocTri* tri)
    asm("_ZN12CPlantLocTri7ReleaseEv");
