#pragma once

#include "RwWorldObj.h" // canonical RpSector / RpPlaneSector /
                        // RpWorldSector (0xE8) / RpWorld /
                        // RwModuleInfo / RwBool layouts

// RpSector — original RWMBR/SDK/world/basector.cpp
// (basector.h). All 12 ledger symbols of that TU
// (0x2C5970..0x2C5ABC) reimplemented in RpSector.cpp from the
// arm64 disassembly / DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts: RpWorldSector itself is defined in RwWorldObj.h
// (size 0xE8; mesh 0xD0, numVertices 0xE2, numPolygons
// 0xE4). RpMesh / RpMeshHeader stay incomplete here (defined
// in RwGeometry.h); only pointers cross this API. Module
// state (TERAMATI): sectorTKList RwPluginRegistry at
// 0x85BF70 (sizeOfStruct = origSizeOfStruct = 0xE8, rest
// zero, .data bytes), defined in RpSector.cpp; static
// sectorModule {globalsOffset, numInstances} split .0/.1 in
// the binary, numInstances at 0x89B1B8. Engine field
// (TERAMATI offset, INFERENSI name): RwEngineInstance+0x08
// currentWorld, whose renderCallBack (+0x98) is the sector
// render callback RpWorldSectorRender tail-calls.
//
// Quirks preserved (TERAMATI, details in RpSector.cpp):
// - _rpSectorOpen/_rpSectorClose ignore offset and size
//   entirely (globalsOffset is never stored by either) and
//   only ++/-- numInstances, returning the instance
//   argument unchanged; Close decrements even if never
//   opened.
// - RpWorldSectorRender dereferences the current world and
//   its renderCallBack with no null check on either.
// - RpWorldSectorForAllMeshes returns nullptr without
//   calling anything when sector->mesh is null, and
//   collapses _rpMeshHeaderForAllMeshes' result to
//   sector-or-nullptr (the mesh header result is dropped).
// - RpWorldSectorValidatePlugins ignores its argument and
//   always returns 1 (even for nullptr).
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwWorld.h declares sectorTKList identically (extern "C",
//   incomplete RwPluginRegistry) and RwBinWorld.cpp /
//   RwWorld.cpp use it; the definition lives here.
//   RwPluginRegistry (size 0x20, RwTexture.h) is completed
//   locally in RpSector.cpp because RwTexture.h cannot be
//   included next to RwWorldObj.h — dedupe at integration.
// - RpMatFx.cpp / RwWorldObj.cpp declare
//   RpWorldSectorRegisterPlugin{,Stream} locally,
//   compatibly; tests/collision_stubs.cpp weak-stubs both
//   names, the strong definitions here win where linked.
//
// BELUM TERBUKTI: whether anything else ever writes
// sectorModule.globalsOffset (no writer in this TU); exact
// DWARF spelling of the mesh callback typedef (spelled
// inline below, mangling TERAMATI).

struct RpMesh;          // bamesh.h, size 0x20 (RwGeometry.h)
struct RwPluginRegistry; // batkreg.h, size 0x20 (RwTexture.h)

extern "C" RwPluginRegistry sectorTKList; // 0x85BF70, this TU

VALIDATE_OFFSET(RpWorldSector, numPolygons, 0xE4);

// ---- basector.cpp API (addresses TERAMATI) ------------------
void* _rpSectorOpen(void* instance, int32 offset,
                    int32 size);                        // 0x2C5970
void* _rpSectorClose(void* instance, int32 offset,
                     int32 size);                       // 0x2C5984
int32 RpWorldSectorGetNumVertices(
    const RpWorldSector* sector);                       // 0x2C5998
int32 RpWorldSectorGetNumPolygons(
    const RpWorldSector* sector);                       // 0x2C59A0
RpWorldSector* RpWorldSectorRender(
    RpWorldSector* sector);                             // 0x2C59A8
RpWorldSector* RpWorldSectorForAllMeshes(
    const RpWorldSector* sector,
    RpMesh* (*callBack)(RpMesh*, RpMeshHeader*, void*),
    void* data);                                        // 0x2C59C0
int32 RpWorldSectorRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32,
                    int32));                            // 0x2C59F4
int32 RpWorldSectorRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32,
                        int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*,
                         int32, int32),
    int32 (*getSizeCB)(const void*, int32,
                       int32));                         // 0x2C5A2C
int32 RpWorldSectorSetStreamAlwaysCallBack(
    uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32));            // 0x2C5A5C
int32 RpWorldSectorSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32,
                      uint32));                         // 0x2C5A7C
int32 RpWorldSectorGetPluginOffset(uint32 pluginID);    // 0x2C5A9C
RwBool RpWorldSectorValidatePlugins(
    const RpWorldSector* sector);                       // 0x2C5AB4
