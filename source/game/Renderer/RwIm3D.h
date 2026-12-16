#pragma once

#include "P2Core.h" // RxPipeline / RxHeap / RwError / RwBool /
                    // RxRenderStateVector / RwEngineInstance /
                    // RxPipelineExecute / RxHeapGetGlobalHeap
                    // (canonical, reused as-is)

// RwIm3D — original RWMBR/SDK/src/pipe/p2/baim3d.cpp
// (baim3d.h). All 13 ledger symbols of that TU
// (0x275D54..0x2768A4) reimplemented in RwIm3D.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layouts below are TERAMATI from the baim3d.cpp DWARF CU
// (baim3d.h:65-134, baimmedi.h:447-473, balibtyp.h:130-134).
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RwPrimitiveType is only forward-declared elsewhere
//   (Handy.h, Sprite2d.h, several .cpp); this is its
//   definition. RxObjSpace3DVertex is defined in Mirrors.h
//   (size 0x24) and RwMatrixTag in Maths/Quaternion.h
//   (size 0x40); both are only forward-declared here since
//   this TU passes pointers through. RwModuleInfo is also
//   defined in RpSkin.h / RwWorldObj.h with the same layout;
//   do not include those next to this header.
// - WaterLevel.cpp declares these functions with asm labels
//   and wrong return types (void); Rope.cpp / Mirrors.cpp /
//   Clouds.cpp etc. declare them via asm labels too. The
//   definitions here are the real symbols.
//
// Quirks preserved (TERAMATI, details in RwIm3D.cpp):
// - RwIm3DTransform accepts numVertices == 0x10000 (only
//   > 0x10000 errors, code 0x32) and truncates it to the
//   uint16 numElements, i.e. 0. It ORs 0x18 into the
//   caller's flags and never touches curPool.pad.
// - RwIm3DRenderPrimitive/Triangle/Line call
//   RxHeapGetGlobalHeap() even when no transform is active
//   (Primitive discards the result); RenderIndexedPrimitive
//   does not call it at all. All render calls execute with
//   &curPool.stash as the packet data, Transform with
//   &curPool; stash.flags/ltm survive from Transform.
// - RenderPrimitive/IndexedPrimitive accept prim types
//   1..5 only: rwPRIMTYPEPOINTLIST (6), which Get/SetRender
//   Pipeline accept, is an error there (code 0x25) and the
//   pipeline executed is the null just stored in
//   stash.pipeline. IndexedPrimitive truncates numIndices
//   down to a multiple of 2 (line list) or 3 (tri list),
//   toward zero for negatives; other types keep it as-is,
//   including negative values in the uint32 stash field.
// - _rwIm3DOpen zeroes the whole globals block and creates
//   only the platform (default) pipelines; the current
//   pipelines stay null until Set*Pipeline is called. On
//   failure both platform destroys run even if the
//   transform create was the one that failed, and
//   globalsOffset/_rwIm3DGlobals are not rolled back.
//   Every function reaches the globals through
//   RwEngineInstance + _rwIm3DModule.globalsOffset, never
//   through _rwIm3DGlobals (only Open writes that pointer).
//
// BELUM TERBUKTI: the enumerator spellings of the transform
// flags (only the forced 0x18 bits are TERAMATI), and
// whether _rwIm3DOpen/Close's third argument had a name or
// use in other builds (ignored here).

// baimmedi.h:447 RwPrimitiveType (DWARF values TERAMATI).
enum RwPrimitiveType : int32 {
    rwPRIMTYPENAPRIMTYPE = 0,
    rwPRIMTYPELINELIST = 1,
    rwPRIMTYPEPOLYLINE = 2,
    rwPRIMTYPETRILIST = 3,
    rwPRIMTYPETRISTRIP = 4,
    rwPRIMTYPETRIFAN = 5,
    rwPRIMTYPEPOINTLIST = 6,
    rwPRIMITIVETYPEFORCEENUMSIZEINT = 2147483647,
};

struct RxObjSpace3DVertex; // pip2model.h, size 0x24 (Mirrors.h)
struct RwMatrixTag;        // bamatrix.h, size 0x40 (Quaternion.h)
using RwMatrix = RwMatrixTag;
struct RxCamSpace3DVertex; // incomplete here
struct RxScrSpace2DVertex; // incomplete here
struct RxMeshStateVector;  // incomplete here
using RxVertexIndex = uint16;

// balibtyp.h:131 RwModuleInfo (DWARF size 0x08).
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x4);

// baim3d.h:77 _rwIm3DPoolStash (DWARF size 0x60). This is
// the packet data handed to the render pipelines.
struct _rwIm3DPoolStash {
    uint32 flags;                    // 0x00
    uint32 pad04;                    // 0x04
    RwMatrix* ltm;                   // 0x08
    uint32 numVerts;                 // 0x10
    uint32 pad14;                    // 0x14
    RxObjSpace3DVertex* objVerts;    // 0x18
    RxCamSpace3DVertex* camVerts;    // 0x20
    RxScrSpace2DVertex* devVerts;    // 0x28
    RxMeshStateVector* meshState;    // 0x30
    RxRenderStateVector* renderState; // 0x38
    RxPipeline* pipeline;            // 0x40
    RwPrimitiveType primType;        // 0x48
    uint32 pad4C;                    // 0x4C
    RxVertexIndex* indices;          // 0x50
    uint32 numIndices;               // 0x58
    uint32 pad5C;                    // 0x5C
};
VALIDATE_SIZE(_rwIm3DPoolStash, 0x60);
VALIDATE_OFFSET(_rwIm3DPoolStash, ltm, 0x8);
VALIDATE_OFFSET(_rwIm3DPoolStash, objVerts, 0x18);
VALIDATE_OFFSET(_rwIm3DPoolStash, pipeline, 0x40);
VALIDATE_OFFSET(_rwIm3DPoolStash, primType, 0x48);
VALIDATE_OFFSET(_rwIm3DPoolStash, indices, 0x50);
VALIDATE_OFFSET(_rwIm3DPoolStash, numIndices, 0x58);

// baim3d.h:94 rwIm3DPool (DWARF size 0x78). Packet data
// handed to the transform pipeline; _rwIm3DGetPool returns
// the globals' curPool.
struct rwIm3DPool {
    uint16 numElements;   // 0x00
    uint16 pad;           // 0x02
    uint32 pad04;         // 0x04
    void* elements;       // 0x08
    int32 stride;         // 0x10
    uint32 pad14;         // 0x14
    _rwIm3DPoolStash stash; // 0x18
};
VALIDATE_SIZE(rwIm3DPool, 0x78);
VALIDATE_OFFSET(rwIm3DPool, elements, 0x8);
VALIDATE_OFFSET(rwIm3DPool, stride, 0x10);
VALIDATE_OFFSET(rwIm3DPool, stash, 0x18);

// baim3d.h:103 rwIm3DRenderPipelines (DWARF size 0x30).
// Field order is NOT prim-type order (TERAMATI).
struct rwIm3DRenderPipelines {
    RxPipeline* triList;   // 0x00, rwPRIMTYPETRILIST
    RxPipeline* triFan;    // 0x08, rwPRIMTYPETRIFAN
    RxPipeline* triStrip;  // 0x10, rwPRIMTYPETRISTRIP
    RxPipeline* lineList;  // 0x18, rwPRIMTYPELINELIST
    RxPipeline* polyLine;  // 0x20, rwPRIMTYPEPOLYLINE
    RxPipeline* pointList; // 0x28, rwPRIMTYPEPOINTLIST
};
VALIDATE_SIZE(rwIm3DRenderPipelines, 0x30);
VALIDATE_OFFSET(rwIm3DRenderPipelines, triFan, 0x8);
VALIDATE_OFFSET(rwIm3DRenderPipelines, lineList, 0x18);
VALIDATE_OFFSET(rwIm3DRenderPipelines, pointList, 0x28);

// baim3d.h:115 rwImmediGlobals (DWARF size 0xE8), at
// RwEngineInstance + _rwIm3DModule.globalsOffset.
struct rwImmediGlobals {
    RxPipeline* im3DTransformPipeline;              // 0x00
    rwIm3DRenderPipelines im3DRenderPipelines;      // 0x08
    RxPipeline* platformIm3DTransformPipeline;      // 0x38
    rwIm3DRenderPipelines platformIm3DRenderPipelines; // 0x40
    rwIm3DPool curPool;                             // 0x70
};
VALIDATE_SIZE(rwImmediGlobals, 0xE8);
VALIDATE_OFFSET(rwImmediGlobals, im3DRenderPipelines, 0x8);
VALIDATE_OFFSET(rwImmediGlobals, platformIm3DTransformPipeline, 0x38);
VALIDATE_OFFSET(rwImmediGlobals, platformIm3DRenderPipelines, 0x40);
VALIDATE_OFFSET(rwImmediGlobals, curPool, 0x70);

// TU globals (plain symbols TERAMATI via nm, defined in
// RwIm3D.cpp).
extern "C" {
extern RwModuleInfo _rwIm3DModule;        // 0x89A768
extern rwImmediGlobals* _rwIm3DGlobals;   // 0x89A770
}

// The 13 baim3d.cpp functions (mangling TERAMATI).
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 numVertices,
                                    RwMatrixTag* ltm,
                                    uint32 flags); // 0x275D54
RwBool RwIm3DEnd();                                // 0x275E20
RwBool RwIm3DRenderIndexedPrimitive(RwPrimitiveType primType,
                                    uint16* indices,
                                    int32 numIndices); // 0x275E70
RwBool RwIm3DRenderPrimitive(RwPrimitiveType primType); // 0x275FD8
RwBool RwIm3DRenderTriangle(int32 vert1, int32 vert2,
                            int32 vert3);          // 0x27613C
RwBool RwIm3DRenderLine(int32 vert1, int32 vert2); // 0x276238
RxPipeline* RwIm3DGetTransformPipeline();          // 0x276324
RxPipeline* RwIm3DGetRenderPipeline(RwPrimitiveType primType); // 0x276344
RxPipeline* RwIm3DSetTransformPipeline(RxPipeline* pipeline);  // 0x276478
RxPipeline* RwIm3DSetRenderPipeline(RxPipeline* pipeline,
                                    RwPrimitiveType primType); // 0x2764B0
rwIm3DPool* _rwIm3DGetPool();                      // 0x276748
void* _rwIm3DClose(void* instance, int32 offset,
                   int32 numInstances);            // 0x27676C
void* _rwIm3DOpen(void* instance, int32 offset,
                  int32 numInstances);             // 0x2767D8
