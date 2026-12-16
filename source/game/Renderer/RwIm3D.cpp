#include "RwIm3D.h"

#include <cstring>

// RwIm3D.cpp — see RwIm3D.h. Addresses in comments are the
// locked target's; behaviour including quirks follows the
// disassembly exactly where observable.

// Externals (not yet reversed / other TUs; mangling TERAMATI
// from the PLT relocations of the locked build).
// RxPipelineExecute / RxHeapGetGlobalHeap are declared in
// P2Core.h (reversed there).
void* RxHeapAlloc(RxHeap* heap, uint32 size); // 0x27B74C, p2heap.cpp
void RxHeapFree(RxHeap* heap, void* mem);     // 0x27B4E0, p2heap.cpp
int32 _rwerror(int32 code, ...);              // 0x27D308, baerr.cpp
void RwErrorSet(RwError* error);              // 0x27D274, baerr.cpp
RwBool _rwIm3DCreatePlatformTransformPipeline(
    RxPipeline** pipeline);                   // 0x276908, im3dpipe.cpp
RwBool _rwIm3DCreatePlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines);        // 0x276990, im3dpipe.cpp
void _rwIm3DDestroyPlatformTransformPipeline(
    RxPipeline** pipeline);                   // 0x276A5C, im3dpipe.cpp
void _rwIm3DDestroyPlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines);        // 0x276A90, im3dpipe.cpp

extern "C" {
RwModuleInfo _rwIm3DModule;      // 0x89A768
rwImmediGlobals* _rwIm3DGlobals; // 0x89A770
}

namespace {

// Every function in the TU recomputes the globals address
// this way (TERAMATI); _rwIm3DGlobals is never read back.
rwImmediGlobals* Globals() {
    return (rwImmediGlobals*)((char*)RwEngineInstance +
                              _rwIm3DModule.globalsOffset);
}

void SetError(int32 code) {
    RwError error{0, _rwerror(code)};
    RwErrorSet(&error);
}

void SetPrimTypeError(RwPrimitiveType primType) {
    RwError error{0, _rwerror(0x25, primType)};
    RwErrorSet(&error);
}

// Prim type -> pipeline slot. Callers validate the range
// first (1..6 for Get/Set, 1..5 for the render calls).
RxPipeline*& PipelineSlot(rwIm3DRenderPipelines& pipelines,
                          RwPrimitiveType primType) {
    switch (primType) {
    case rwPRIMTYPELINELIST:  return pipelines.lineList;
    case rwPRIMTYPEPOLYLINE:  return pipelines.polyLine;
    case rwPRIMTYPETRILIST:   return pipelines.triList;
    case rwPRIMTYPETRISTRIP:  return pipelines.triStrip;
    case rwPRIMTYPETRIFAN:    return pipelines.triFan;
    default:                  return pipelines.pointList;
    }
}

bool ValidRenderPrimType(RwPrimitiveType primType) {
    return (uint32)(primType - 1) <= 4; // point list excluded
}

bool ValidPrimType(RwPrimitiveType primType) {
    return (uint32)(primType - 1) <= 5;
}

} // namespace

// 0x275D54
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 numVertices,
                                    RwMatrixTag* ltm,
                                    uint32 flags) {
    if (numVertices > 0x10000) {
        SetError(0x32);
        return nullptr;
    }
    rwIm3DPool& pool = Globals()->curPool;
    pool.numElements = (uint16)numVertices; // 0x10000 -> 0
    pool.elements = vertices;
    pool.stride = 0x24; // sizeof(RxObjSpace3DVertex)
    pool.stash.ltm = ltm;
    pool.stash.flags = flags | 0x18;
    if (!RxPipelineExecute(Globals()->im3DTransformPipeline,
                           &pool, 1))
        return nullptr;
    return vertices;
}

// 0x275E20
RwBool RwIm3DEnd() {
    rwIm3DPool& pool = Globals()->curPool;
    if (!pool.elements)
        return 0;
    std::memset(&pool, 0, sizeof(pool));
    return 1;
}

// 0x275E70. No RxHeapGetGlobalHeap call in this one.
RwBool RwIm3DRenderIndexedPrimitive(RwPrimitiveType primType,
                                    uint16* indices,
                                    int32 numIndices) {
    _rwIm3DPoolStash& stash = Globals()->curPool.stash;
    if (!Globals()->curPool.elements) {
        SetError(0x23);
        return 0;
    }
    stash.pipeline = nullptr;
    stash.primType = primType;
    stash.indices = indices;
    stash.numIndices = (uint32)numIndices;
    if (!ValidRenderPrimType(primType)) {
        SetPrimTypeError(primType);
        // stash.pipeline stays null and is executed as-is.
    } else {
        if (primType == rwPRIMTYPELINELIST)
            stash.numIndices = (uint32)(numIndices / 2 * 2);
        else if (primType == rwPRIMTYPETRILIST)
            stash.numIndices = (uint32)(numIndices / 3 * 3);
        stash.pipeline =
            PipelineSlot(Globals()->im3DRenderPipelines, primType);
    }
    return RxPipelineExecute(stash.pipeline, &stash, 0) ? 1 : 0;
}

// 0x275FD8
RwBool RwIm3DRenderPrimitive(RwPrimitiveType primType) {
    void* elements = Globals()->curPool.elements;
    RxHeapGetGlobalHeap(); // result discarded (quirk)
    if (!elements) {
        SetError(0x23);
        return 0;
    }
    _rwIm3DPoolStash& stash = Globals()->curPool.stash;
    stash.pipeline = nullptr;
    stash.primType = primType;
    stash.indices = nullptr;
    stash.numIndices = Globals()->curPool.numElements;
    if (!ValidRenderPrimType(primType)) {
        SetPrimTypeError(primType);
    } else {
        stash.pipeline =
            PipelineSlot(Globals()->im3DRenderPipelines, primType);
    }
    return RxPipelineExecute(stash.pipeline, &stash, 0) ? 1 : 0;
}

// 0x27613C
RwBool RwIm3DRenderTriangle(int32 vert1, int32 vert2, int32 vert3) {
    void* elements = Globals()->curPool.elements;
    RxHeap* heap = RxHeapGetGlobalHeap();
    if (!elements) {
        SetError(0x23);
        return 0;
    }
    _rwIm3DPoolStash& stash = Globals()->curPool.stash;
    stash.primType = rwPRIMTYPETRILIST;
    stash.indices = nullptr;
    stash.pipeline = Globals()->im3DRenderPipelines.triList;
    stash.numIndices = 3;
    stash.indices = (uint16*)RxHeapAlloc(heap, 6);
    stash.indices[0] = (uint16)vert1; // no null check (quirk)
    Globals()->curPool.stash.indices[1] = (uint16)vert2;
    Globals()->curPool.stash.indices[2] = (uint16)vert3;
    RxPipeline* result =
        RxPipelineExecute(stash.pipeline, &stash, 0);
    RxHeapFree(heap, Globals()->curPool.stash.indices);
    return result ? 1 : 0;
}

// 0x276238
RwBool RwIm3DRenderLine(int32 vert1, int32 vert2) {
    RxHeap* heap = RxHeapGetGlobalHeap();
    if (!Globals()->curPool.elements) {
        SetError(0x23);
        return 0;
    }
    _rwIm3DPoolStash& stash = Globals()->curPool.stash;
    stash.indices = nullptr;
    stash.primType = rwPRIMTYPELINELIST;
    stash.pipeline = Globals()->im3DRenderPipelines.lineList;
    stash.numIndices = 2;
    stash.indices = (uint16*)RxHeapAlloc(heap, 4);
    stash.indices[0] = (uint16)vert1; // no null check (quirk)
    Globals()->curPool.stash.indices[1] = (uint16)vert2;
    RxPipeline* result =
        RxPipelineExecute(stash.pipeline, &stash, 0);
    RxHeapFree(heap, Globals()->curPool.stash.indices);
    return result ? 1 : 0;
}

// 0x276324
RxPipeline* RwIm3DGetTransformPipeline() {
    return Globals()->im3DTransformPipeline;
}

// 0x276344
RxPipeline* RwIm3DGetRenderPipeline(RwPrimitiveType primType) {
    if (!ValidPrimType(primType)) {
        SetPrimTypeError(primType);
        return nullptr;
    }
    return PipelineSlot(Globals()->im3DRenderPipelines, primType);
}

// 0x276478. Null restores the platform pipeline.
RxPipeline* RwIm3DSetTransformPipeline(RxPipeline* pipeline) {
    if (!pipeline)
        pipeline = Globals()->platformIm3DTransformPipeline;
    Globals()->im3DTransformPipeline = pipeline;
    return Globals()->im3DTransformPipeline;
}

// 0x2764B0. Null restores the platform pipeline for the
// prim type; the return value is the pipeline now set
// (the platform one, re-read, in the null case).
RxPipeline* RwIm3DSetRenderPipeline(RxPipeline* pipeline,
                                    RwPrimitiveType primType) {
    if (!ValidPrimType(primType)) {
        SetPrimTypeError(primType);
        return nullptr;
    }
    if (pipeline) {
        PipelineSlot(Globals()->im3DRenderPipelines, primType) =
            pipeline;
        return pipeline;
    }
    PipelineSlot(Globals()->im3DRenderPipelines, primType) =
        PipelineSlot(Globals()->platformIm3DRenderPipelines,
                     primType);
    return PipelineSlot(Globals()->platformIm3DRenderPipelines,
                        primType);
}

// 0x276748
rwIm3DPool* _rwIm3DGetPool() {
    return &Globals()->curPool;
}

// 0x27676C. offset/numInstances arguments ignored.
void* _rwIm3DClose(void* instance, int32, int32) {
    _rwIm3DDestroyPlatformRenderPipelines(
        &Globals()->platformIm3DRenderPipelines);
    _rwIm3DDestroyPlatformTransformPipeline(
        &Globals()->platformIm3DTransformPipeline);
    _rwIm3DModule.numInstances--;
    return instance;
}

// 0x2767D8. Third argument ignored.
void* _rwIm3DOpen(void* instance, int32 offset, int32) {
    _rwIm3DModule.globalsOffset = offset;
    _rwIm3DModule.numInstances++;
    _rwIm3DGlobals =
        (rwImmediGlobals*)((char*)RwEngineInstance + offset);
    std::memset(_rwIm3DGlobals, 0, sizeof(rwImmediGlobals));
    if (_rwIm3DCreatePlatformTransformPipeline(
            &Globals()->platformIm3DTransformPipeline) &&
        _rwIm3DCreatePlatformRenderPipelines(
            &Globals()->platformIm3DRenderPipelines))
        return instance;
    _rwIm3DDestroyPlatformRenderPipelines(
        &Globals()->platformIm3DRenderPipelines);
    _rwIm3DDestroyPlatformTransformPipeline(
        &Globals()->platformIm3DTransformPipeline);
    _rwIm3DModule.numInstances--;
    return nullptr;
}
