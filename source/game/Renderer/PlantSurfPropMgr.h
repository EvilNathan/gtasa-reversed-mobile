#pragma once

#include "../../core/Types.h"
#include "PPTriPlantBuffer.h" // bool8, RwRGBA (canonical copies)

// CPlantSurfPropMgr + CPlantSurfProp + CPlantSurfPropPlantData —
// original VU/CustomGrassPipe/PlantSurfPropMgr.{h,cpp} (DWARF decl
// PlantSurfPropMgr.h:53/:85/:100), with Initialise/AllocSurfProperties/
// LoadPlantsDat bodies in Pipes/PC_PlantsMgr_overlay.cpp (TERAMATI,
// DWARF compile units). All 9 ledger CPlantSurfPropMgr symbols
// (6 unique addresses; C1/C2 and D1/D2 share bodies) reimplemented
// in PlantSurfPropMgr.cpp from the arm64 disassembly of the locked
// target:
//   Initialise        0x390F1C
//   AllocSurfProperties 0x391028
//   LoadPlantsDat     0x39108C (returns 1, argument ignored)
//   ctor              0x6C0874 (empty)
//   dtor              0x6C0878 (empty)
//   Shutdown          0x6C087C (empty)
//   GetSurfProperties 0x6C0880
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/GrassRenderer.h carries its own bool8/RwRGBA (and a
//   duplicate CPPTriPlantBuffer); PPTriPlantBuffer.h is the
//   canonical source used here. Including GrassRenderer.h in the
//   same TU is a redefinition error until deduped.
// - Renderer/PlantMgr.cpp and tests/test_plant_mgr.cpp declare
//   Initialise through an asm-label external / strong stub;
//   tests/collision_stubs.cpp weak-stubs it. The strong
//   definition here wins over the weak stub; the strong test
//   stub must go when that test links this TU.
// - The statics carry no DW_AT_accessibility in DWARF (private
//   by default, INFERENSI); they are public here for host tests.
//   Access does not affect the ABI/mangling.
//
// Quirks preserved (TERAMATI):
// - Initialise resets the count, memsets only the pointer tab,
//   then rewrites the 57 pool entries field by field: the
//   padding bytes (entry +0x02..0x03, plant data +0x0A..0x0B)
//   are never written, so stale padding survives. Each plant
//   data colour is built by a fresh CRGBA(255,255,255,255)
//   external ctor call (3 per entry, 171 total) and copied
//   into the RwRGBA field. Always returns 1.
// - AllocSurfProperties(id, flag): a nonzero flag does NOT
//   allocate — it resets m_countSurfPropsAllocated to 0 and
//   returns nullptr, leaving the pointer tab untouched. With
//   flag == 0 it fails (nullptr, count unchanged) only when
//   the count, read unsigned, is > 56; otherwise it stores
//   &m_SurfPropTab[count] into m_SurfPropPtrTab[id] with NO
//   bounds check on id, increments the count and returns the
//   entry. The entry contents are not (re)initialised.
// - GetSurfProperties(id) returns nullptr for id > 177
//   (unsigned), else m_SurfPropPtrTab[id] as-is (may be null).
// - LoadPlantsDat ignores its path (nullptr included) and
//   returns 1; Shutdown/ctor/dtor are empty. Shutdown does
//   not clear the tabs or the count.

// CPlantSurfPropPlantData (PlantSurfPropMgr.h:53, size 0x28, DWARF).
struct CPlantSurfPropPlantData {
    uint16 m_nModelID;       // 0x00
    uint16 m_nTextureID;     // 0x02
    RwRGBA m_rgbaColor;      // 0x04
    uint8 m_nIntensity;      // 0x08
    uint8 m_nIntensityVar;   // 0x09
    // 0x0A..0x0B padding (never written by Initialise)
    float m_fScaleXY;        // 0x0C
    float m_fScaleZ;         // 0x10
    float m_fScaleVarXY;     // 0x14
    float m_fScaleVarZ;      // 0x18
    float m_fDensity;        // 0x1C
    float m_fWindBendScale;  // 0x20
    float m_fWindBendVar;    // 0x24
};
VALIDATE_SIZE(CPlantSurfPropPlantData, 0x28);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_nModelID, 0x0);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_nTextureID, 0x2);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_rgbaColor, 0x4);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_nIntensity, 0x8);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_nIntensityVar, 0x9);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fScaleXY, 0xC);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fScaleZ, 0x10);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fScaleVarXY, 0x14);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fScaleVarZ, 0x18);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fDensity, 0x1C);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fWindBendScale, 0x20);
VALIDATE_OFFSET(CPlantSurfPropPlantData, m_fWindBendVar, 0x24);

// CPlantSurfProp (PlantSurfPropMgr.h:85, size 0x7C, DWARF).
struct CPlantSurfProp {
    uint16 m_nPlantSlotID;                // 0x00
    // 0x02..0x03 padding (never written by Initialise)
    CPlantSurfPropPlantData m_PlantData[3]; // 0x04
};
VALIDATE_SIZE(CPlantSurfProp, 0x7C);
VALIDATE_OFFSET(CPlantSurfProp, m_nPlantSlotID, 0x0);
VALIDATE_OFFSET(CPlantSurfProp, m_PlantData, 0x4);

// CPlantSurfPropMgr (PlantSurfPropMgr.h:100, size 1, all static,
// DWARF). Static addresses (TERAMATI, nm/DWARF):
// m_SurfPropPtrTab 0xCBE8D0 (178 pointers, 1424 bytes),
// m_SurfPropTab 0xCBEE60 (57 entries, 7068 bytes; DWARF decl is
// the unsized CPlantSurfProp[], the definition is [57]),
// m_countSurfPropsAllocated 0xCC09FC (uint32).
class CPlantSurfPropMgr {
public:
    static CPlantSurfProp* m_SurfPropPtrTab[178];
    static CPlantSurfProp m_SurfPropTab[57];
    static uint32 m_countSurfPropsAllocated;

    CPlantSurfPropMgr();  // 0x6C0874, empty
    ~CPlantSurfPropMgr(); // 0x6C0878, empty

    static bool8 Initialise(); // 0x390F1C, always 1
    static void Shutdown();    // 0x6C087C, empty

    // id > 177: nullptr; else m_SurfPropPtrTab[id].
    // Parameter name INFERENSI (DWARF carries no names).
    static CPlantSurfProp* GetSurfProperties(uint16 surfaceId);

    // flag != 0: count = 0, return nullptr (quirk, see above).
    // flag == 0 and count <= 56 (unsigned): allocate the next
    // pool entry for surfaceId (unchecked) and return it.
    // Parameter names INFERENSI.
    static CPlantSurfProp* AllocSurfProperties(uint16 surfaceId,
                                               bool8 flag);

    // Ignores the path, returns 1. Parameter name INFERENSI.
    static bool8 LoadPlantsDat(const char* path);
};
VALIDATE_SIZE(CPlantSurfPropMgr, 0x1);
