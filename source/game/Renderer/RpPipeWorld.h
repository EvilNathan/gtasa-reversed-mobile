#pragma once

#include "RwGeometry.h" // canonical RpGeometry (0xA8) /
                        // RpMorphTarget / RpTriangle /
                        // RwSphere / RwV3d / RwRGBA /
                        // RwTexCoords / RwBool layouts

// RpPipeWorld — original RWMBR/SDK/world/pipe/p2/bapipew.cpp
// (bapipew.h). All 9 ledger symbols of that TU
// (0x2C8F00..0x2C9978) reimplemented in RpPipeWorld.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts: RpGeometry/RpMorphTarget/RpTriangle come from
// RwGeometry.h (via Peds/ClothesBuilder.h). RxPipeline stays
// incomplete here (canonical definition Renderer/P2Core.h,
// size 0x48; that header cannot be included next to
// RwGeometry.h — both define RwLLLink — dedupe at
// integration). The default-pipeline setters reach the
// rwPipeGlobals block (P2Core.h, size 0x98) at
// RwEngineInstance + _rxPipelineGlobalsOffset by TERAMATI
// slot offsets: currentAtomic 0x50 / currentWorldSector
// 0x58 / currentMaterial 0x60, platformAtomic 0x80 /
// platformWorldSector 0x88 / platformMaterial 0x90.
// Allocation goes through the RwMemoryFuncs table at
// RwEngineInstance+0x248 malloc / +0x250 free (offsets
// TERAMATI, names INFERENSI). SortVert/RxMatIndexBounds
// below are this TU's DWARF types (decl lines 62/46).
//
// Quirks preserved (TERAMATI, details in RpPipeWorld.cpp):
// - RpGeometryIsCorrectlySorted: a native geometry
//   (rpGEOMETRYNATIVE) skips the bounds scan entirely and
//   always reports sorted (sum 0); a bounds allocation
//   failure returns nullptr WITHOUT writing *result; an
//   unused material contributes max+1-min = -65534 to the
//   sum; *result/geometry are dereferenced unchecked.
// - RpGeometrySortByMaterial allocates all five scratch
//   arrays before any check; without rpGEOMETRYNORMALS the
//   two normals arrays may be null and sorting proceeds
//   (they are still freed, unchecked, on the success path).
//   The vertexMap/newGeom failure and morph-target-count
//   mismatch paths leak normalsSrc/normalsDest.
//   RpGeometryLock is called even when RpGeometryCreate
//   returned nullptr, and its result replaces newGeom (a
//   null Lock result leaks the created geometry). The
//   return value is the pre-Unlock pointer; Unlock's
//   result is only tested for null. SortVertsByMaterialCB
//   (0x2C9840, static in the original, defined in the .cpp)
//   compares signed matIndex then unsigned origIndex and
//   ignores faceIndex, so equal (material, vertex) corners
//   keep qsort's order.
// - The SetDefaultPipeline trio substitutes the platform
//   pipeline when passed nullptr and returns the pipeline
//   actually stored. _rpWorldPipelineOpen short-circuits
//   material -> atomic -> world-sector creation but runs
//   all three destroys (world-sector, atomic, material)
//   on any failure. _rpWorldPipeAttach always returns 1.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwWorld.cpp declares _rpWorldPipelineOpen/Close and
//   RwWorldObj.cpp _rpWorldPipeAttach compatibly;
//   tests/collision_stubs.cpp weak-stubs all three, the
//   strong definitions here win where linked.
// - _rpMaterialListCopy (RwMatList.h) and the platform
//   pipeline create/destroy set (wrldpipe.cpp, not yet
//   reversed) are declared locally in the .cpp because
//   RwMatList.h cannot be included next to RwGeometry.h.
//
// BELUM TERBUKTI: exact DWARF spelling of the inlined
// bounds-sum loop; whether pluginData (DWARF local) had
// any observable role beyond the entry walk.

struct RxPipeline; // p2core.h, size 0x48 (Renderer/P2Core.h)

// RpGeometryFlag (bageomet.h:51, DWARF values TERAMATI).
enum RpGeometryFlag : int32 {
    rpGEOMETRYTRISTRIP = 1,
    rpGEOMETRYPOSITIONS = 2,
    rpGEOMETRYTEXTURED = 4,
    rpGEOMETRYPRELIT = 8,
    rpGEOMETRYNORMALS = 16,
    rpGEOMETRYLIGHT = 32,
    rpGEOMETRYMODULATEMATERIALCOLOR = 64,
    rpGEOMETRYTEXTURED2 = 128,
    rpGEOMETRYPRELIT2 = 512,
    rpGEOMETRYISLOD = 1024,
    rpGEOMETRYHASLOD = 2048,
    rpGEOMETRYNATIVE = 16777216,
    rpGEOMETRYNATIVEINSTANCE = 33554432,
    rpGEOMETRYFLAGSMASK = 4095,
    rpGEOMETRYNATIVEFLAGSMASK = 251658240,
    rpGEOMETRYFLAGFORCEENUMSIZEINT = 2147483647,
};

// RxMatIndexBounds (bapipew.cpp:47, DWARF size 0x04).
struct RxMatIndexBounds {
    uint16 minIndex; // 0x00
    uint16 maxIndex; // 0x02
};
VALIDATE_SIZE(RxMatIndexBounds, 0x4);
VALIDATE_OFFSET(RxMatIndexBounds, maxIndex, 0x2);

// SortVert (bapipew.cpp:63, DWARF size 0x08). faceIndex
// packs the corner in its top two bits (triVert << 30).
struct SortVert {
    int32 faceIndex;  // 0x00
    int16 matIndex;   // 0x04
    uint16 origIndex; // 0x06
};
VALIDATE_SIZE(SortVert, 0x8);
VALIDATE_OFFSET(SortVert, matIndex, 0x4);
VALIDATE_OFFSET(SortVert, origIndex, 0x6);

// RpGeometrySortByMaterialCallBack (DWARF typedef).
using RpGeometrySortByMaterialCallBack =
    void (*)(const RpGeometry* source, RpGeometry* newGeom,
             uint16* vertexMap, uint16 numNewVerts);

extern "C" {
extern void* RwEngineInstance;        // 0x89A358
extern int32 _rxPipelineGlobalsOffset; // 0x89A778
}

// ---- bapipew.cpp API (addresses TERAMATI) -------------------
const RpGeometry* RpGeometryIsCorrectlySorted(
    const RpGeometry* geometry, RwBool* result); // 0x2C8F00
RpGeometry* RpGeometrySortByMaterial(
    const RpGeometry* source,
    RpGeometrySortByMaterialCallBack callback);  // 0x2C9124
// static SortVertsByMaterialCB(const void*, const void*)
//                                                // 0x2C9840
RxPipeline* RpWorldSetDefaultSectorPipeline(
    RxPipeline* pipeline);                       // 0x2C9884
RxPipeline* RpAtomicSetDefaultPipeline(
    RxPipeline* pipeline);                       // 0x2C98B4
RxPipeline* RpMaterialSetDefaultPipeline(
    RxPipeline* pipeline);                       // 0x2C98E4
void _rpWorldPipelineClose();                    // 0x2C9914
RwBool _rpWorldPipelineOpen();                   // 0x2C992C
RwBool _rpWorldPipeAttach();                     // 0x2C9970
