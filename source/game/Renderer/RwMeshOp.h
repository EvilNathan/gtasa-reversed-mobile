#pragma once

#include "RwGeometry.h" // RpMesh / RpMeshHeader (bamesh.h)
#include "RwWorldObj.h" // RwError / RwLinkList / RwFreeList /
                        // RwModuleInfo; both reuse the canonical
                        // ClothesBuilder.h RwLLLink / RpMaterial /
                        // RwTexture / RwRaster layouts

// RwMeshOp — original RWMBR/SDK/world/bameshop.cpp (bameshop.h).
// All 28 ledger symbols of that TU (0x2C02EC..0x2C56F0)
// reimplemented in RwMeshOp.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts below are DWARF (arm64). File-static helpers of the
// original TU (TriStripStripTris, _rpTriStripTunnelFind, ...)
// stay file-static in RwMeshOp.cpp; only the 28 ledger symbols
// are declared/defined, with exact mangling. The original
// statics MeshopStatic (zero-initialised, .data) and the
// tunnel-cost testFrame (initial value 1) are file-static too.
//
// Module state (TERAMATI): meshModule {globalsOffset,
// numInstances} is external (bamesh.cpp, not yet reversed);
// the globals block at RwEngineInstance + meshModule.globalsOffset
// is rpMeshGlobals {int16 nextSerialNum; RwFreeList*
// triStripListEntryFreeList; ...}. Engine function pointers
// (TERAMATI offsets, INFERENSI names): +0x248 malloc, +0x250
// free, +0x258 realloc, +0x268 freeListAlloc, +0x270
// freeListFree.
//
// Quirks preserved verbatim (TERAMATI, details in RwMeshOp.cpp):
// - BuildMeshGenerateExhaustiveTriStrip reads maintainWinding
//   from its void* data argument; the int argument is ignored.
//   The two public exhaustive wrappers pass (void*)1 / (void*)0.
// - RpBuildMeshGenerateTrivialTriStrip memsets the fresh mesh
//   header with 0xCD and never null-checks it.
// - _rpTriStripMeshCreate skips degenerate triangles entirely
//   but numPolygons still counts them; numVertices is the max
//   vertex index, not max+1.
// - RpBuildMeshGenerateTriStrip leaks its triangle-pointer
//   array and ignores the strip callback's return value.
// - SortPolygonsInTriListMesh sizes its vertex-tag buffer from
//   the OR of all indices, which can be too small.
// - TriStripBinEntryArrayCreate never initialises used2.
// - TriStripJoin over-allocates the joined strip buffer 2x and
//   returns an undefined value for an empty list (ignored).
// - The generate functions free outMesh->indices, an interior
//   pointer of the outMesh block, and leak the block itself.
//
// BELUM TERBUKTI: exact source spellings of the inlined helper
// bodies where the compiler merged branches; behaviour follows
// the disassembly.

// RpBuildMeshTriangle (bamesh.h, size 0x10, DWARF).
struct RpBuildMeshTriangle {
    uint16 vertIndex[3];   // 0x00
    uint16 pad06;          // 0x06
    RpMaterial* material;  // 0x08
};
VALIDATE_SIZE(RpBuildMeshTriangle, 0x10);
VALIDATE_OFFSET(RpBuildMeshTriangle, material, 0x8);

// RpBuildMesh (bamesh.h:160, size 0x10, DWARF). Completes the
// forward declaration in RwGeometry.h.
struct RpBuildMesh {
    uint32 triangleBufferSize;           // 0x00
    uint32 numTriangles;                 // 0x04
    RpBuildMeshTriangle* meshTriangles;  // 0x08
};
VALIDATE_SIZE(RpBuildMesh, 0x10);
VALIDATE_OFFSET(RpBuildMesh, numTriangles, 0x4);
VALIDATE_OFFSET(RpBuildMesh, meshTriangles, 0x8);

struct RpTriStripPolygon;
struct RpTriStripMesh;

// RpTriStripEdge (bameshop.h, size 0x38, DWARF).
struct RpTriStripEdge {
    RwLLLink inUsedLink;        // 0x00
    RwLLLink inFreeLink;        // 0x10
    RpTriStripPolygon* poly1;   // 0x20
    RpTriStripPolygon* poly2;   // 0x28
    uint16 vert1;               // 0x30
    uint16 vert2;               // 0x32
    RwBool strip;               // 0x34
};
VALIDATE_SIZE(RpTriStripEdge, 0x38);
VALIDATE_OFFSET(RpTriStripEdge, poly1, 0x20);
VALIDATE_OFFSET(RpTriStripEdge, vert1, 0x30);
VALIDATE_OFFSET(RpTriStripEdge, strip, 0x34);

// RpTriStripPolygon (bameshop.h:60, size 0x60, DWARF).
struct RpTriStripPolygon {
    RwLLLink inEndLink;          // 0x00
    RwLLLink inUsedLink;         // 0x10
    RwLLLink inFreeLink;         // 0x20
    uint32 numEdges;             // 0x30
    uint32 pad34;                // 0x34
    RpTriStripEdge* edges[3];    // 0x38
    uint16 vertIndex[3];         // 0x50
    uint16 pad56;                // 0x56
    uint32 testFrame;            // 0x58
    uint32 pad5C;                // 0x5C
};
VALIDATE_SIZE(RpTriStripPolygon, 0x60);
VALIDATE_OFFSET(RpTriStripPolygon, inUsedLink, 0x10);
VALIDATE_OFFSET(RpTriStripPolygon, numEdges, 0x30);
VALIDATE_OFFSET(RpTriStripPolygon, edges, 0x38);
VALIDATE_OFFSET(RpTriStripPolygon, vertIndex, 0x50);
VALIDATE_OFFSET(RpTriStripPolygon, testFrame, 0x58);

// RpTriStripMesh (bameshop.h, size 0x58, DWARF).
struct RpTriStripMesh {
    uint32 numPolygons;          // 0x00
    uint32 pad04;                // 0x04
    RwLinkList polygonEndList;   // 0x08
    RwLinkList polygonUsedList;  // 0x18
    RwLinkList polygonFreeList;  // 0x28
    RwLinkList edgeUsedList;     // 0x38
    RwLinkList edgeFreeList;     // 0x48
};
VALIDATE_SIZE(RpTriStripMesh, 0x58);
VALIDATE_OFFSET(RpTriStripMesh, polygonEndList, 0x8);
VALIDATE_OFFSET(RpTriStripMesh, polygonUsedList, 0x18);
VALIDATE_OFFSET(RpTriStripMesh, edgeFreeList, 0x48);

using RpTriStripMeshStripCallBack =
    RpTriStripMesh* (*)(RpTriStripMesh*, void*);
using RpTriStripCostCallBack =
    uint32 (*)(RpTriStripPolygon*, uint32, void*);
using RpTriStripMeshCallBack =
    RpMeshHeader* (*)(RpBuildMesh*, void*);

// RpTriStripData (bameshop.h, size 0x18, DWARF).
struct RpTriStripData {
    RwBool ignoreWinding;                  // 0x00
    uint32 pad04;                          // 0x04
    RpTriStripMeshStripCallBack stripCB;   // 0x08
    void* data;                            // 0x10
};
VALIDATE_SIZE(RpTriStripData, 0x18);
VALIDATE_OFFSET(RpTriStripData, stripCB, 0x8);
VALIDATE_OFFSET(RpTriStripData, data, 0x10);

// RpTriStripTunnelData (bameshop.h, size 0x18, DWARF).
struct RpTriStripTunnelData {
    float quality;                    // 0x00
    uint32 lengthLimit;               // 0x04
    RpTriStripCostCallBack costCB;    // 0x08
    void* data;                       // 0x10
};
VALIDATE_SIZE(RpTriStripTunnelData, 0x18);
VALIDATE_OFFSET(RpTriStripTunnelData, costCB, 0x8);

// RpTriStripTunnel (bameshop.h, size 0x18, DWARF).
struct RpTriStripTunnel {
    uint32 length;                    // 0x00
    uint32 maxLength;                 // 0x04
    RpTriStripEdge** edges;           // 0x08
    RpTriStripPolygon** polygons;     // 0x10
};
VALIDATE_SIZE(RpTriStripTunnel, 0x18);
VALIDATE_OFFSET(RpTriStripTunnel, edges, 0x8);
VALIDATE_OFFSET(RpTriStripTunnel, polygons, 0x10);

// TriStripListEntry (bameshop.cpp, size 0x18, DWARF).
struct TriStripListEntry {
    uint16* strip;            // 0x00
    uint32 stripLen;          // 0x08
    uint32 stripSize;         // 0x0C
    TriStripListEntry* next;  // 0x10
};
VALIDATE_SIZE(TriStripListEntry, 0x18);
VALIDATE_OFFSET(TriStripListEntry, stripLen, 0x8);
VALIDATE_OFFSET(TriStripListEntry, next, 0x10);

// TriStripList (bameshop.cpp, size 0x08, DWARF).
struct TriStripList {
    TriStripListEntry* head;  // 0x00
};
VALIDATE_SIZE(TriStripList, 0x8);

struct TriBinEntry;

// Edge (bameshop.cpp, size 0x20, DWARF).
struct Edge {
    uint16 v1;          // 0x00
    uint16 v2;          // 0x02
    uint32 pad04;       // 0x04
    TriBinEntry* tri1;  // 0x08
    TriBinEntry* tri2;  // 0x10
    Edge* next;         // 0x18
};
VALIDATE_SIZE(Edge, 0x20);
VALIDATE_OFFSET(Edge, tri1, 0x8);
VALIDATE_OFFSET(Edge, next, 0x18);

// TriBinEntry (bameshop.cpp, size 0x40, DWARF).
struct TriBinEntry {
    uint32 tri;           // 0x00
    uint32 pad04;         // 0x04
    Edge* edge[3];        // 0x08
    TriBinEntry* next;    // 0x20
    TriBinEntry* prev;    // 0x28
    RwBool used;          // 0x30
    RwBool used2;         // 0x34
    uint8 adjCount;       // 0x38
    uint8 pad39[7];       // 0x39
};
VALIDATE_SIZE(TriBinEntry, 0x40);
VALIDATE_OFFSET(TriBinEntry, edge, 0x8);
VALIDATE_OFFSET(TriBinEntry, next, 0x20);
VALIDATE_OFFSET(TriBinEntry, used, 0x30);
VALIDATE_OFFSET(TriBinEntry, adjCount, 0x38);

// TriBinList (bameshop.cpp, size 0x08, DWARF).
struct TriBinList {
    TriBinEntry* head;  // 0x00
};
VALIDATE_SIZE(TriBinList, 0x8);

// MeshOpFreeLists (bameshop.cpp, size 0x10, DWARF).
struct MeshOpFreeLists {
    RwFreeList* binEntryFreeList;  // 0x00
    RwFreeList* edgeFreeList;      // 0x08
};
VALIDATE_SIZE(MeshOpFreeLists, 0x10);
VALIDATE_OFFSET(MeshOpFreeLists, edgeFreeList, 0x8);

// --- bameshop.cpp -------------------------------------------------
// Public (non-static) ledger symbols; the file-static ones are
// defined in RwMeshOp.cpp only, to keep their mangling exact.
RpMeshHeader* RpBuildMeshGenerateTrivialTriStrip(RpBuildMesh* mesh,
                                                  void* data);
RpMeshHeader* RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh* mesh,
                                                  void* data);
RpMeshHeader* RpBuildMeshGenerateDefaultIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* data);
RpMeshHeader* RpBuildMeshGeneratePreprocessTriStrip(RpBuildMesh* mesh,
                                                     void* data);
RpMeshHeader* RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* data);
RpMeshHeader* RpBuildMeshGenerateExhaustiveTriStrip(RpBuildMesh* mesh,
                                                     void* data);
RpMeshHeader* RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* data);
uint32 RpTriStripDefaultCost(RpTriStripPolygon* startPolygon,
                             uint32 testFrame, void* data);
RpTriStripPolygon* RpTriStripPolygonFollowStrip(
    RpTriStripPolygon* currPolygon, RpTriStripPolygon* prevPolygon);
RpTriStripMesh* RpTriStripMeshTunnel(RpTriStripMesh* mesh, void* data);
RpTriStripMesh* RpTriStripMeshQuick(RpTriStripMesh* mesh, void* data);
RpMeshHeader* RpBuildMeshGenerateTriStrip(RpBuildMesh* buildMesh,
                                          void* data);
RwBool RpMeshSetTriStripMethod(RpTriStripMeshCallBack callback,
                               void* data);
RwBool RpMeshGetTriStripMethod(RpTriStripMeshCallBack* callback,
                               void** data);
RpMeshHeader* _rpTriListMeshGenerate(RpBuildMesh* buildMesh, void* data);
RpMeshHeader* _rpMeshOptimise(RpBuildMesh* mesh, uint32 flags);
