// RpPipeWorld.cpp — RWMBR/SDK/world/pipe/p2/bapipew.cpp in
// the original. All 9 ledger symbols (0x2C8F00..0x2C9978)
// from the arm64 disassembly/DWARF of the locked target.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI (see
// RpPipeWorld.h for layouts, quirks and conflicts).

#include "RpPipeWorld.h"

#include <cstdlib> // qsort (PLT, TERAMATI)
#include <cstring> // memcpy (PLT, TERAMATI)

namespace {

// RwGlobals memory slots (offsets TERAMATI, names
// INFERENSI): +0x248 malloc, +0x250 free.
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);

void* EngineMalloc(uint64 size) {
    return (*reinterpret_cast<MallocFn*>(
        static_cast<char*>(RwEngineInstance) + 0x248))(size);
}
void EngineFree(void* ptr) {
    (*reinterpret_cast<FreeFn*>(
        static_cast<char*>(RwEngineInstance) + 0x250))(ptr);
}

// rwPipeGlobals slot access (canonical struct in
// Renderer/P2Core.h; offsets TERAMATI, see header).
RxPipeline*& PipeSlot(int32 offset) {
    return *reinterpret_cast<RxPipeline**>(
        static_cast<char*>(RwEngineInstance) +
        _rxPipelineGlobalsOffset + offset);
}

RxPipeline* SetDefaultPipeline(RxPipeline* pipeline,
                               int32 currentOffset,
                               int32 platformOffset) {
    if (!pipeline)
        pipeline = PipeSlot(platformOffset);
    PipeSlot(currentOffset) = pipeline;
    return pipeline;
}

// RwPluginRegEntry view (batkreg.h:222, size 0x70; canonical
// definition Renderer/RwTkReg.h, which cannot be included
// next to RwGeometry.h — only offset/size/next are read).
struct PluginRegEntryView {
    int32 offset; // 0x00
    int32 size;   // 0x04
    uint8 pad08[0x50];
    PluginRegEntryView* nextRegEntry; // 0x58
    uint8 pad60[0x10];
};
VALIDATE_SIZE(PluginRegEntryView, 0x70);
VALIDATE_OFFSET(PluginRegEntryView, size, 0x4);
VALIDATE_OFFSET(PluginRegEntryView, nextRegEntry, 0x58);

} // namespace

// ---- externals (owning TUs reversed in flight unless noted;
// mangling TERAMATI) -----------------------------------------
// _rpMaterialListCopy: bamatlst.cpp (Renderer/RwMatList.h,
// not includable here). Platform pipelines: wrldpipe.cpp,
// not yet reversed; create returns RwBool (tested at the
// call site), destroy return INFERENSI void.
RpMaterialList* _rpMaterialListCopy(RpMaterialList* dstMatList,
                                    const RpMaterialList* srcMatList);
RwBool _rpCreatePlatformMaterialPipelines();
RwBool _rpCreatePlatformAtomicPipelines();
RwBool _rpCreatePlatformWorldSectorPipelines();
void _rpDestroyPlatformMaterialPipelines();
void _rpDestroyPlatformAtomicPipelines();
void _rpDestroyPlatformWorldSectorPipelines();

// 0x2C8F00 — native geometries skip the scan (sum stays 0,
// always sorted); bounds alloc failure returns nullptr
// without writing *result (quirks).
const RpGeometry* RpGeometryIsCorrectlySorted(
    const RpGeometry* geometry, RwBool* result) {
    int32 sumOfMeshVertIndexRanges = 0;
    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        RxMatIndexBounds* matIndexBounds =
            static_cast<RxMatIndexBounds*>(EngineMalloc(
                static_cast<uint32>(geometry->numMaterials << 2)));
        if (!matIndexBounds)
            return nullptr;
        for (int32 i = 0; i < geometry->numMaterials; i++) {
            matIndexBounds[i].minIndex = 0xFFFF;
            matIndexBounds[i].maxIndex = 0;
        }
        for (int32 i = 0; i < geometry->numTriangles; i++) {
            const RpTriangle& triangle = geometry->triangles[i];
            RxMatIndexBounds& bounds =
                matIndexBounds[triangle.matIndex];
            for (int32 j = 0; j < 3; j++) {
                uint16 vertIndex = triangle.vertIndex[j];
                if (vertIndex > bounds.maxIndex)
                    bounds.maxIndex = vertIndex;
                if (vertIndex < bounds.minIndex)
                    bounds.minIndex = vertIndex;
            }
        }
        for (int32 i = 0; i < geometry->numMaterials; i++)
            sumOfMeshVertIndexRanges +=
                matIndexBounds[i].maxIndex + 1 -
                matIndexBounds[i].minIndex;
        EngineFree(matIndexBounds);
    }
    *result = sumOfMeshVertIndexRanges <= geometry->numVertices;
    return geometry;
}

// 0x2C9840 — static in the original. Signed matIndex first,
// then unsigned origIndex; faceIndex ignored (quirk).
static int32 SortVertsByMaterialCB(const void* a, const void* b) {
    const SortVert* sortVertA = static_cast<const SortVert*>(a);
    const SortVert* sortVertB = static_cast<const SortVert*>(b);
    if (sortVertA->matIndex > sortVertB->matIndex)
        return 1;
    if (sortVertA->matIndex < sortVertB->matIndex)
        return -1;
    if (sortVertA->origIndex > sortVertB->origIndex)
        return 1;
    if (sortVertA->origIndex < sortVertB->origIndex)
        return -1;
    return 0;
}

// 0x2C9124 — see header for the allocation/leak quirks.
RpGeometry* RpGeometrySortByMaterial(
    const RpGeometry* source,
    RpGeometrySortByMaterialCallBack callback) {
    const uint32 flags = source->flags;
    const int64 morphBytes =
        static_cast<int64>(source->numMorphTargets) << 3;
    RwV3d** normalsSrc =
        static_cast<RwV3d**>(EngineMalloc(morphBytes));
    RwV3d** normalsDest =
        static_cast<RwV3d**>(EngineMalloc(morphBytes));
    RwV3d** posSrc = static_cast<RwV3d**>(EngineMalloc(morphBytes));
    RwV3d** posDest =
        static_cast<RwV3d**>(EngineMalloc(morphBytes));
    SortVert* sortVerts = static_cast<SortVert*>(EngineMalloc(
        (static_cast<int64>(source->numTriangles) * 3) << 3));

    // Without NORMALS the normals arrays may be null (quirk).
    if ((flags & rpGEOMETRYNORMALS)
            ? (!normalsSrc || !normalsDest || !posSrc || !posDest ||
               !sortVerts)
            : (!posSrc || !posDest || !sortVerts)) {
        if (sortVerts)
            EngineFree(sortVerts);
        if (posDest)
            EngineFree(posDest);
        if (posSrc)
            EngineFree(posSrc);
        if (normalsDest)
            EngineFree(normalsDest);
        if (normalsSrc)
            EngineFree(normalsSrc);
        return nullptr;
    }

    for (int32 i = 0; i < source->numTriangles; i++) {
        const RpTriangle& triangle = source->triangles[i];
        for (int32 j = 0; j < 3; j++) {
            SortVert& sortVert = sortVerts[i * 3 + j];
            sortVert.faceIndex =
                i | (static_cast<int32>(j) << 30);
            sortVert.matIndex = triangle.matIndex;
            sortVert.origIndex = triangle.vertIndex[j];
        }
    }
    std::qsort(sortVerts, source->numTriangles * 3,
               sizeof(SortVert), SortVertsByMaterialCB);

    int32 numNewVerts = 0;
    for (int32 i = 0; i < source->numTriangles * 3; i++) {
        if (i == 0 ||
            sortVerts[i].matIndex != sortVerts[i - 1].matIndex ||
            sortVerts[i].origIndex != sortVerts[i - 1].origIndex)
            numNewVerts++;
    }

    uint16* vertexMap = static_cast<uint16*>(EngineMalloc(
        static_cast<uint32>(numNewVerts << 1)));
    const uint32 format =
        flags | ((static_cast<uint32>(source->numTexCoordSets) &
                  0xFF)
                 << 16);
    // Lock runs even on a null Create result, and replaces
    // newGeom (quirks).
    RpGeometry* newGeom = RpGeometryLock(
        RpGeometryCreate(numNewVerts, source->numTriangles,
                         format),
        0xFFF);
    if (!vertexMap || !newGeom) {
        // normalsSrc/normalsDest leak here (quirk).
        EngineFree(sortVerts);
        EngineFree(posDest);
        EngineFree(posSrc);
        if (vertexMap)
            EngineFree(vertexMap);
        if (newGeom)
            RpGeometryDestroy(newGeom);
        return nullptr;
    }

    int32 currentIndex = -1;
    for (int32 i = 0; i < source->numTriangles * 3; i++) {
        const SortVert& sortVert = sortVerts[i];
        if (i == 0 ||
            sortVert.matIndex != sortVerts[i - 1].matIndex ||
            sortVert.origIndex != sortVerts[i - 1].origIndex)
            currentIndex++;
        const int32 faceIndex = sortVert.faceIndex & 0x3FFFFFFF;
        const uint32 triVert =
            static_cast<uint32>(sortVert.faceIndex) >> 30;
        newGeom->triangles[faceIndex].vertIndex[triVert] =
            static_cast<uint16>(currentIndex);
        newGeom->triangles[faceIndex].matIndex =
            source->triangles[faceIndex].matIndex;
        vertexMap[currentIndex] = sortVert.origIndex;
    }
    EngineFree(sortVerts);

    if (source->numMorphTargets > 1) {
        for (int32 i = 0; i < source->numMorphTargets - 1; i++)
            RpGeometryAddMorphTarget(newGeom);
    }
    if (newGeom->numMorphTargets != source->numMorphTargets) {
        // normalsSrc/normalsDest leak here (quirk).
        RpGeometryDestroy(newGeom);
        EngineFree(posDest);
        EngineFree(posSrc);
        EngineFree(vertexMap);
        return nullptr;
    }

    for (int32 i = 0; i < source->numMorphTargets; i++) {
        posSrc[i] = source->morphTarget[i].verts;
        posDest[i] = newGeom->morphTarget[i].verts;
    }
    const RwBool normals = (flags & rpGEOMETRYNORMALS) != 0;
    if (normals) {
        for (int32 i = 0; i < source->numMorphTargets; i++) {
            normalsSrc[i] = source->morphTarget[i].normals;
            normalsDest[i] = newGeom->morphTarget[i].normals;
        }
    }
    const RwBool preLit = (flags & rpGEOMETRYPRELIT) != 0;
    RwRGBA* preLitSrc = preLit ? source->preLitLum : nullptr;
    RwRGBA* preLitDest = preLit ? newGeom->preLitLum : nullptr;

    for (int32 i = 0; i < numNewVerts; i++) {
        const uint32 origVertex = vertexMap[i];
        if (preLit)
            preLitDest[i] = preLitSrc[origVertex];
        for (int32 j = 0; j < source->numMorphTargets; j++) {
            posDest[j][i] = posSrc[j][origVertex];
            if (normals)
                normalsDest[j][i] = normalsSrc[j][origVertex];
        }
    }

    for (int32 i = 0; i < source->numTexCoordSets; i++) {
        RwTexCoords* uvSrc = source->texCoords[i];
        RwTexCoords* uvDest = newGeom->texCoords[i];
        for (int32 j = 0; j < numNewVerts; j++)
            uvDest[j] = uvSrc[vertexMap[j]];
    }

    for (int32 i = 0; i < newGeom->numMorphTargets; i++) {
        RwSphere sphere;
        RpMorphTargetCalcBoundingSphere(&newGeom->morphTarget[i],
                                        &sphere);
        newGeom->morphTarget[i].boundingSphere = sphere;
    }

    // Unconditional, even when the normals arrays are null
    // (quirk; the engine free is expected to accept it).
    EngineFree(posDest);
    EngineFree(posSrc);
    EngineFree(normalsDest);
    EngineFree(normalsSrc);

    // matList sits at geometry+0x28 (the materials field).
    if (!_rpMaterialListCopy(
            reinterpret_cast<RpMaterialList*>(&newGeom->materials),
            reinterpret_cast<const RpMaterialList*>(
                &source->materials))) {
        EngineFree(vertexMap);
        RpGeometryDestroy(newGeom);
        return nullptr;
    }

    for (PluginRegEntryView* entry =
             static_cast<PluginRegEntryView*>(
                 _rpGeometryGetTKListFirstRegEntry());
         entry; entry = entry->nextRegEntry) {
        if (entry->size >= 1) {
            std::memcpy(
                reinterpret_cast<char*>(newGeom) + entry->offset,
                reinterpret_cast<const char*>(source) +
                    entry->offset,
                entry->size);
        }
    }

    if (callback)
        callback(source, newGeom, vertexMap,
                 static_cast<uint16>(numNewVerts));
    EngineFree(vertexMap);

    // The pre-Unlock pointer is returned; Unlock's result
    // is only tested (quirk).
    if (!RpGeometryUnlock(newGeom)) {
        RpGeometryDestroy(newGeom);
        return nullptr;
    }
    return newGeom;
}

// 0x2C9884 — nullptr selects the platform pipeline.
RxPipeline* RpWorldSetDefaultSectorPipeline(RxPipeline* pipeline) {
    return SetDefaultPipeline(pipeline, 0x58, 0x88);
}

// 0x2C98B4
RxPipeline* RpAtomicSetDefaultPipeline(RxPipeline* pipeline) {
    return SetDefaultPipeline(pipeline, 0x50, 0x80);
}

// 0x2C98E4
RxPipeline* RpMaterialSetDefaultPipeline(RxPipeline* pipeline) {
    return SetDefaultPipeline(pipeline, 0x60, 0x90);
}

// 0x2C9914 — world-sector, atomic, material order.
void _rpWorldPipelineClose() {
    _rpDestroyPlatformWorldSectorPipelines();
    _rpDestroyPlatformAtomicPipelines();
    _rpDestroyPlatformMaterialPipelines();
}

// 0x2C992C — material -> atomic -> world-sector, short
// circuit; any failure destroys all three (quirk).
RwBool _rpWorldPipelineOpen() {
    if (!_rpCreatePlatformMaterialPipelines() ||
        !_rpCreatePlatformAtomicPipelines() ||
        !_rpCreatePlatformWorldSectorPipelines()) {
        _rpWorldPipelineClose();
        return 0;
    }
    return 1;
}

// 0x2C9970
RwBool _rpWorldPipeAttach() { return 1; }
