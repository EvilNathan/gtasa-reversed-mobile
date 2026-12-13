#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../../core/Types.h"
#include "../Core/World.h"              // CEntity, CWorld, CColModel
#include "../ModelInfo/BaseModelInfo.h" // CAtomicModelInfo
#include "../Objects/ProcObjects.h"     // CPlantLocTri, bool8, g_procObjMan
#pragma GCC diagnostic pop

// CPlantMgr + CPlantColEntEntry — originals in
// Pipes/PC_PlantsMgr.cpp (+ PC_PlantsMgr_overlay.cpp for
// Initialise/ReloadConfig), DWARF decl Pipes/PC_PlantsMgr.h:152
// (CPlantColEntEntry, size 0x28) and :256 (CPlantMgr, size 1, all
// members static). All 27 ledger CPlantMgr symbols (incl. C1/C2,
// D1/D2 aliases) reimplemented in PlantMgr.cpp from the arm64
// disassembly of the locked target at 0x38F368..0x390F1C.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CPlantLocTri comes from Objects/ProcObjects.h, which declares
//   no Add/Release; PlantMgr.cpp reaches them through asm-label
//   externals (0x390994 / 0x390888, separate ledger class, still
//   unmapped). Add the declarations there when that batch lands.
// - CPlantColEntEntry::AddEntry/ReleaseEntry (0x38FFD8 /
//   0x38F5E0) are a separate ledger class, still unmapped; only
//   their layout and declarations are given here, bodies external.
// - CRGBA is defined locally (size 4, r/g/b/a); Renderer/Sprite2d.h
//   and others carry their own copies. One definition must win.
// - Core/FileLoader.cpp calls SetPlantFriendlyFlagInAtomicMI
//   through a mis-mangled asm label (31Set... instead of
//   30Set...), which matches no symbol; fix there on integration.
// - tests/collision_stubs.cpp weak-stubs
//   PreUpdateOnceForNewCameraPos (strong definition here wins)
//   and carries SetPlantFriendlyFlagInAtomicMI as a mis-mangled
//   data stub (31Set...), matching nothing.
//
// Quirks preserved (TERAMATI):
// - Render is empty; the four Dbg* functions return 1 and ignore
//   their arguments (outputs untouched).
// - UpdateAmbientColor clamps only above: value =
//   (int)(ambient * 2.5f * 255.0f) + 64, stored as 0xFF when
//   (uint16)value > 0xFF; negative values wrap through the
//   uint16 test. Alpha is never written.
// - CalculateWindBending: below wind 0.5 a sine of the frame
//   clock, at/above it a WindTabel interpolation seeded once
//   from rand(); the two branches share no smoothing.
// - _CalcDistanceSqrToEntity returns dist^2 unchanged when the
//   camera is inside the bounding sphere (no clamp to 0).
// - _ColEntityCache_Update stamps the world scan code on sector
//   entities before the area/model checks, and returns 0 only
//   when the unused-entry pool runs dry mid-scan.
// - _ProcessEntryCollisionDataSections_RemoveLocTris retries
//   ProcObjectMan_c::ProcessTriangleAdded for triangles whose
//   objects were never created, before the distance test.
// - ReloadConfig does not clear m_nLighting/m_creates* bits of
//   the LocTri pool, nor m_scanCode/m_AmbientColor/textures.
// - Update processes collision sections with skip counter
//   0xFAFAFAFA (all sections) from PreUpdateOnceForNewCameraPos,
//   but only every 32nd call rescans sectors; the other calls
//   just release cache entries whose entity pointer went null.

struct RwTexture; // RenderWare, incomplete here
struct RpAtomic;  // RenderWare, incomplete here (BaseModelInfo.h)

// CRGBA (Renderer/color.h, size 4). Local copy, see header note.
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CPlantColEntEntry (PC_PlantsMgr.h:152, size 0x28, DWARF).
// AddEntry/ReleaseEntry bodies external (separate ledger class);
// semantics INFERENSI from the call sites here plus their
// disassembly: AddEntry registers the entity reference, allocates
// m_LocTriArray sized by the collision triangle count, moves the
// entry from the unused list to the close list, and returns
// nullptr (entry left in place, entity reference kept) when the
// model has no collision data or no triangles. ReleaseEntry
// releases every LocTri, frees the array, cleans up the entity
// reference and moves the entry back to the unused list.
class CPlantColEntEntry {
public:
    CEntity* m_pEntity;           // 0x00
    CPlantLocTri** m_LocTriArray; // 0x08
    uint16 m_nNumTris;            // 0x10
    // 0x12..0x17 padding
    CPlantColEntEntry* m_pNextEntry; // 0x18
    CPlantColEntEntry* m_pPrevEntry; // 0x20

    CPlantColEntEntry* AddEntry(CEntity* entity); // 0x38FFD8, external
    void ReleaseEntry();                           // 0x38F5E0, external
};
VALIDATE_SIZE(CPlantColEntEntry, 0x28);
VALIDATE_OFFSET(CPlantColEntEntry, m_pEntity, 0x0);
VALIDATE_OFFSET(CPlantColEntEntry, m_LocTriArray, 0x8);
VALIDATE_OFFSET(CPlantColEntEntry, m_nNumTris, 0x10);
VALIDATE_OFFSET(CPlantColEntEntry, m_pNextEntry, 0x18);
VALIDATE_OFFSET(CPlantColEntEntry, m_pPrevEntry, 0x20);

// CPlantMgr (PC_PlantsMgr.h:256, size 1, all static, DWARF).
// Static addresses (TERAMATI, nm): m_scanCode 0x8EB988,
// m_AmbientColor 0x8EB98A, m_UnusedLocTriListHead 0x8EB990,
// m_CloseLocTriListHead 0x8EB998, m_LocTrisTab 0x8EB9B8,
// m_UnusedColEntListHead 0x8F19B8, m_CloseColEntListHead
// 0x8F19C0, m_ColEntCacheTab 0x8F19C8, PC_PlantTextureTab0..3
// 0x8F2008/28/48/68, PC_PlantSlotTextureTab 0x8F2088,
// PC_PlantModelsTab0..3 0x8F20A8/C8/E8/108,
// PC_PlantModelSlotTab 0x8F2128. The slot tabs are BSS-zero in
// this build and are filled outside this TU (BELUM TERBUKTI
// where); Shutdown never touches them.
class CPlantMgr {
public:
    static CPlantColEntEntry* m_UnusedColEntListHead;
    static CPlantColEntEntry* m_CloseColEntListHead;
    static CPlantColEntEntry m_ColEntCacheTab[40];
    static CPlantLocTri* m_UnusedLocTriListHead;
    static CPlantLocTri* m_CloseLocTriListHead[4];
    static CPlantLocTri m_LocTrisTab[256];
    static uint16 m_scanCode;
    static CRGBA m_AmbientColor;
    static RwTexture* PC_PlantTextureTab0[4];
    static RwTexture* PC_PlantTextureTab1[4];
    static RwTexture* PC_PlantTextureTab2[4];
    static RwTexture* PC_PlantTextureTab3[4];
    static RwTexture** PC_PlantSlotTextureTab[4];
    static RpAtomic* PC_PlantModelsTab0[4];
    static RpAtomic* PC_PlantModelsTab1[4];
    static RpAtomic* PC_PlantModelsTab2[4];
    static RpAtomic* PC_PlantModelsTab3[4];
    static RpAtomic** PC_PlantModelSlotTab[4];

    CPlantMgr();  // 0x38F368, empty
    ~CPlantMgr(); // 0x38F36C, empty

    static bool8 Initialise();   // 0x390DC0, ReloadConfig + 1
    static void Shutdown();      // 0x38F370
    static bool8 ReloadConfig(); // 0x390DD8
    static bool8 Update(const CVector& cameraPos); // 0x38FCF4
    static bool8 PreUpdateOnceForNewCameraPos(
        const CVector& cameraPos);          // 0x38F6B0
    static void Render();                   // 0x38FE80, empty
    static void UpdateAmbientColor();       // 0x38F7C0
    static float CalculateWindBending();    // 0x38F860
    // Clear isPlantFriendly, then set it (and return 1) when any
    // collision triangle surface creates plants or objects.
    static bool8 SetPlantFriendlyFlagInAtomicMI(
        CAtomicModelInfo* modelInfo); // 0x390D00

    // force != 0: release close entries with a null entity only.
    // Otherwise prune far/wrong-area entries, then scan the
    // 340-unit sector window for plant-friendly buildings.
    // Returns 0 only when the unused pool empties mid-scan.
    static bool8 _ColEntityCache_Update(const CVector& cameraPos,
                                        bool8 force); // 0x38F97C
    static CPlantColEntEntry* _ColEntityCache_FindInCache(
        CEntity* entity); // 0x38FF3C
    static CPlantColEntEntry* _ColEntityCache_Add(
        CEntity* entity, bool8 checkExisting); // 0x38FF68
    static void _ColEntityCache_Remove(CEntity* entity); // 0x3900B4

    static bool8 _UpdateLocTris(const CVector& cameraPos,
                                int32 skipCounter); // 0x38FCA0
    // skipCounter 0xFAFAFAFA processes every triangle; otherwise
    // only triangles with (index & 7) == skipCounter. Returns 0
    // when the entry's triangle count no longer matches the
    // collision data (or there is none).
    static bool8 _ProcessEntryCollisionDataSections(
        CPlantColEntEntry* entry, const CVector& cameraPos,
        int32 skipCounter); // 0x3900E4
    static void _ProcessEntryCollisionDataSections_AddLocTris(
        CPlantColEntEntry* entry, const CVector& cameraPos,
        int32 skipCounter, int32 firstTri,
        int32 lastTri); // 0x3904C0
    static void _ProcessEntryCollisionDataSections_RemoveLocTris(
        CPlantColEntEntry* entry, const CVector& cameraPos,
        int32 skipCounter, int32 firstTri,
        int32 lastTri); // 0x39029C

    static bool8 DbgRenderLocTris(); // 0x390C50, returns 1
    static bool8 DbgRenderCachedEntities(uint32* out); // 0x390C58
    static bool8 DbgCountLocTrisAndPlants(
        uint32 slot, uint32* outTris, uint32* outPlants); // 0x390C60
    static bool8 DbgCountCachedEntities(uint32* out);     // 0x390C68

    // Unlink tri/entry from *fromHead and push it on *toHead.
    static CPlantLocTri* MoveLocTriToList(CPlantLocTri** fromHead,
                                          CPlantLocTri** toHead,
                                          CPlantLocTri* tri); // 0x390C70
    static CPlantColEntEntry* MoveColEntToList(
        CPlantColEntEntry** fromHead, CPlantColEntEntry** toHead,
        CPlantColEntEntry* entry); // 0x390CB8
};
VALIDATE_SIZE(CPlantMgr, 0x1);
