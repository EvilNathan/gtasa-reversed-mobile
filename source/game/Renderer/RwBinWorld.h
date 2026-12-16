#pragma once

#include "RwWorld.h" // canonical RpWorld / RpWorldSector /
                     // RpPlaneSector / RpPolygon / RwBBox /
                     // RwError layouts, worldTKList /
                     // sectorTKList, baworld.cpp API

// RwBinWorld — original RWMBR/SDK/world/babinwor.cpp
// (babinwor.h; the task brief's "RWMBR/SDK/src/babinwor.cpp"
// is the same TU — the ledger source_file_dwarf is
// RWMBR/SDK/world/babinwor.cpp, 19 symbols
// 0x2B814C..0x2B9A3C). All 19 reimplemented in
// RwBinWorld.cpp from the arm64 disassembly / DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/nm of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// File statics (TERAMATI addresses): lastSeenWorldRights-
// PluginId 0x89B084, lastSeenWorldExtraData 0x89B088,
// lastSeenSectRightsPluginId 0x89B08C, lastSeenSectExtraData
// 0x89B090, binWorldModule.numInstances 0x89B094 (the
// module's globalsOffset half is not present in the binary —
// split .1 only, TERAMATI via nm). Engine fields (TERAMATI
// offsets, INFERENSI names): RwEngineInstance+0x248 malloc,
// +0x250 free. The pipeline rights words are pipeline+0x40
// (pluginID) and pipeline+0x44 (pluginData) (TERAMATI use).
//
// Stream format notes (TERAMATI): chunk headers are written
// with version 0x00036003 / build 0xFFFF; readers accept a
// chunk version v iff ((v - 0x34000) >> 2) < 0x801 unsigned,
// else error 0x80000004. World format word = world flags |
// (numTexCoordSets & 0xFF) << 16 | 0x40000000; on read,
// numTexCoordSets comes from format bits 16..23 if nonzero,
// else 2 if format & 0x80, else (format >> 2) & 1. Flag
// 0x01000000 (byte at world+0x13) selects the "native"
// sector form: sector chunk data is only the 0x2C chunk
// info (outer size 0x44 + plugin size) and no vertex /
// normal / prelit / texcoord / polygon payload is read or
// written. Normals are 4 bytes per vertex on the wire
// (raw RwStreamWrite/Read, not RwStreamWriteReal).
//
// Quirks preserved (TERAMATI, details in RwBinWorld.cpp):
// - _rpWriteWorldRights/_rpWriteSectRights dereference the
//   pipeline without a null check (only the size functions
//   check); read-rights only reads the extra-data word when
//   length == 8 exactly.
// - RpWorldStreamRead returns null with NO error set when
//   the struct chunk is missing or short, and leaks the
//   allocated world (no unregister/free) on the matList /
//   root-sector chunk version-error paths, while other
//   failures unregister + free it.
// - RpWorldStreamRead rejects colSectorSize >= 1 with error
//   0x80000004, checked on the raw (pre-RwMemNative32) word.
// - WorldSectorStreamRead advances the caller's cursor
//   before every null check; the prelit read only checks
//   for a zero return, not a short read; the polygon
//   expansion malloc is unchecked before memcpy. For every
//   version the chunk check accepts, the polygon read size
//   is numPolygons*8 yet the uint8->uint16 expansion still
//   runs (version < 0x300400), expanding only the first
//   numPolygons*4 bytes (TERAMATI arithmetic).
// - PlaneSectorStreamRead reads the chunk length into the
//   0x18 chunk-info struct unchecked; without format bit
//   0x40000000 both left/right values are set to value.
// - The counting walk in RpWorldStreamWrite uses a fixed
//   64-entry stack starting at index 1 (deeper trees
//   overrun in the original too).
// - _rpBinaryWorldOpen/Close only bump numInstances and
//   return the instance pointer unchanged.
//
// BELUM TERBUKTI: the DWARF spellings of the RwGlobals
// malloc/free field names and of the pipeline pluginID /
// pluginData fields (INFERENSI from use), and whether the
// 0x01000000 flag has a named rpWORLD* constant in this
// build (no DWARF enum found in the targeted lookups).

// RpWorldChunkInfoSector (babinwor.h:35, size 0x2C, DWARF).
struct RpWorldChunkInfoSector {
    int32 matListWindowBase; // 0x00
    int32 numPolygons;       // 0x04
    int32 numVertices;       // 0x08
    RwV3d inf;               // 0x0C
    RwV3d sup;               // 0x18
    RwBool collSectorPresent; // 0x24
    RwBool unused;           // 0x28
};
VALIDATE_SIZE(RpWorldChunkInfoSector, 0x2C);
VALIDATE_OFFSET(RpWorldChunkInfoSector, inf, 0xC);
VALIDATE_OFFSET(RpWorldChunkInfoSector, sup, 0x18);
VALIDATE_OFFSET(RpWorldChunkInfoSector, collSectorPresent, 0x24);

// RpPlaneSectorChunkInfo (babinwor.h:50, size 0x18, DWARF).
struct RpPlaneSectorChunkInfo {
    int32 type;              // 0x00
    float value;             // 0x04
    RwBool leftIsWorldSector;  // 0x08
    RwBool rightIsWorldSector; // 0x0C
    float leftValue;         // 0x10
    float rightValue;        // 0x14
};
VALIDATE_SIZE(RpPlaneSectorChunkInfo, 0x18);
VALIDATE_OFFSET(RpPlaneSectorChunkInfo, leftIsWorldSector, 0x8);
VALIDATE_OFFSET(RpPlaneSectorChunkInfo, leftValue, 0x10);

// RpWorldChunkInfo (babinwor.h:63, size 0x40, DWARF).
struct RpWorldChunkInfo {
    RwBool rootIsWorldSector; // 0x00
    RwV3d invWorldOrigin;     // 0x04
    int32 numPolygons;        // 0x10
    int32 numVertices;        // 0x14
    int32 numPlaneSectors;    // 0x18
    int32 numWorldSectors;    // 0x1C
    int32 colSectorSize;      // 0x20
    int32 format;             // 0x24
    RwBBox boundingBox;       // 0x28
};
VALIDATE_SIZE(RpWorldChunkInfo, 0x40);
VALIDATE_OFFSET(RpWorldChunkInfo, invWorldOrigin, 0x4);
VALIDATE_OFFSET(RpWorldChunkInfo, numPolygons, 0x10);
VALIDATE_OFFSET(RpWorldChunkInfo, format, 0x24);
VALIDATE_OFFSET(RpWorldChunkInfo, boundingBox, 0x28);

// ---- babinwor.cpp API (addresses TERAMATI) ------------------
// The 5 file-static symbols (PlaneSectorStreamGetSize,
// WorldSectorStreamWrite, PlaneSectorStreamWrite,
// WorldSectorStreamRead, PlaneSectorStreamRead) are declared
// only in RwBinWorld.cpp.
RwStream* _rpReadWorldRights(RwStream* stream, int32 length,
                             void* world, int32 offset,
                             int32 size);               // 0x2B814C
RwStream* _rpWriteWorldRights(RwStream* stream, int32 length,
                              const void* world, int32 offset,
                              int32 size);              // 0x2B81A8
int32 _rpSizeWorldRights(const void* world, int32 offset,
                         int32 size);                   // 0x2B81F8
RwStream* _rpReadSectRights(RwStream* stream, int32 length,
                            void* sector, int32 offset,
                            int32 size);                // 0x2B8218
RwStream* _rpWriteSectRights(RwStream* stream, int32 length,
                             const void* sector, int32 offset,
                             int32 size);               // 0x2B8274
int32 _rpSizeSectRights(const void* sector, int32 offset,
                        int32 size);                    // 0x2B82C4
int32 RpWorldStreamGetSize(const RpWorld* world);       // 0x2B82E4
const RpWorld* RpWorldStreamWrite(const RpWorld* world,
                                  RwStream* stream);    // 0x2B84FC
RpWorld* RpWorldStreamRead(RwStream* stream);           // 0x2B8AF0
RpWorldChunkInfoSector* _rpWorldSectorChunkInfoRead(
    RwStream* stream, RpWorldChunkInfoSector* chunkInfo,
    int32* bytesRead);                                  // 0x2B9758
RpPlaneSectorChunkInfo* _rpPlaneSectorChunkInfoRead(
    RwStream* stream, RpPlaneSectorChunkInfo* chunkInfo,
    int32* bytesRead);                                  // 0x2B980C
RpWorldChunkInfo* _rpWorldChunkInfoRead(
    RwStream* stream, RpWorldChunkInfo* chunkInfo,
    int32* bytesRead);                                  // 0x2B98C4
void* _rpBinaryWorldClose(void* instance, int32 offset,
                          int32 size);                  // 0x2B9A14
void* _rpBinaryWorldOpen(void* instance, int32 offset,
                         int32 size);                   // 0x2B9A28
