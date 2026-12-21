// RwMeshOp.cpp — see RwMeshOp.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/bameshop.cpp in the locked
// target (0x2C02EC..0x2C56F0). Status: reversed, NOT verified.

#include "RwMeshOp.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// --- externals (not yet reversed; exact original mangling) ---
extern RwModuleInfo meshModule; // bamesh.cpp, 0x89B1A8
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);
RwFreeList* RwFreeListCreate(int32 entrySize, int32 entriesPerBlock,
                             int32 alignment);
RwBool RwFreeListDestroy(RwFreeList* freeList);
RpMeshHeader* _rpMeshHeaderCreate(uint32 size);
RwBool _rpBuildMeshDestroy(RpBuildMesh* buildMesh);
RpMeshHeader* _rpMeshHeaderForAllMeshes(RpMeshHeader* mesh,
                                        RpMeshCallBack callBack,
                                        void* data);

namespace {

// rpMeshGlobals (bamesh.h:109, size 0x38, DWARF); only the
// first two fields are touched by this TU.
struct RpMeshGlobals {
    int16 nextSerialNum;                       // 0x00
    uint8 pad02[6];                            // 0x02
    RwFreeList* triStripListEntryFreeList;     // 0x08
    uint8 meshFlagsToPrimType[31];             // 0x10
    uint8 primTypeToMeshFlags[7];              // 0x2F
    uint8 pad36[2];                            // 0x36
};
VALIDATE_SIZE(RpMeshGlobals, 0x38);
VALIDATE_OFFSET(RpMeshGlobals, triStripListEntryFreeList, 0x8);

RpMeshGlobals& MeshGlobals() {
    return *reinterpret_cast<RpMeshGlobals*>(
        static_cast<char*>(RwEngineInstance) +
        meshModule.globalsOffset);
}

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* mem);
using ReallocFn = void* (*)(void* mem, uint64 size);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);

void* EngineMalloc(uint64 size) {
    return EngineFn<MallocFn>(0x248)(size);
}
void EngineFree(void* mem) { EngineFn<FreeFn>(0x250)(mem); }
void* EngineRealloc(void* mem, uint64 size) {
    return EngineFn<ReallocFn>(0x258)(mem, size);
}
void* FreeListAlloc(RwFreeList* freeList) {
    return EngineFn<FreeListAllocFn>(0x268)(freeList);
}
void FreeListFree(RwFreeList* freeList, void* entry) {
    EngineFn<FreeListFreeFn>(0x270)(freeList, entry);
}

// RpMeshopStatic (bameshop.cpp:85, size 0x28, DWARF).
struct RpMeshopStatic {
    RpMeshHeader nullMeshHeader;             // 0x00
    RpTriStripMeshCallBack meshTristripMethod;  // 0x18
    void* data;                              // 0x20
};
VALIDATE_SIZE(RpMeshopStatic, 0x28);
VALIDATE_OFFSET(RpMeshopStatic, meshTristripMethod, 0x18);

// Original static: meshTristripMethod initialised to
// RpBuildMeshGenerateDefaultTriStrip by an ABS64
// relocation at MeshopStatic+0x18 (TERAMATI .rela.dyn
// 0x85BF58 -> 0x2C03B8; batch44 rw15_world_02 orig
// ptrLane=foreign rev=null). The .data bytes alone read
// zero -- the relocation is the initializer.
RpMeshopStatic MeshopStatic = {
    {}, RpBuildMeshGenerateDefaultTriStrip, nullptr};

// Original static inside _rpTriStripTunnelCost, initial 1
// (TERAMATI .data).
uint32 tunnelTestFrame = 1;

void LinkListInit(RwLinkList& list) {
    list.link.next = &list.link;
    list.link.prev = &list.link;
}
void LinkAddHead(RwLinkList& list, RwLLLink* link) {
    link->next = list.link.next;
    link->prev = &list.link;
    list.link.next->prev = link;
    list.link.next = link;
}
void LinkRemove(RwLLLink* link) {
    link->next->prev = link->prev;
    link->prev->next = link->next;
    link->next = nullptr;
    link->prev = nullptr;
}

RpTriStripPolygon* OtherPolygon(RpTriStripEdge* edge,
                                RpTriStripPolygon* polygon) {
    return edge->poly1 == polygon ? edge->poly2 : edge->poly1;
}

} // namespace

// --- trivial / default wrappers ----------------------------------

RpMeshHeader* RpBuildMeshGenerateTrivialTriStrip(RpBuildMesh* mesh,
                                                  void* /*data*/) {
    const int32 numTriangles =
        static_cast<int32>(mesh->numTriangles);
    const uint32 meshSize = 0x18 + numTriangles * 0x20 +
                            numTriangles * 6;
    RpMeshHeader* result = _rpMeshHeaderCreate(meshSize);
    // Quirk (TERAMATI): no null check; 0xCD fill leaves
    // indexBuffer/indexOffset as 0xCDCDCDCD.
    std::memset(result, 0xCD, meshSize);
    result->flags = 1; // rpMESHHEADERTRISTRIP
    result->numMeshes = static_cast<uint16>(numTriangles);
    result->serialNum = 0;
    result->totalIndicesInMesh = 3 * numTriangles;
    result->firstMeshOffset = 0;
    RpMesh* meshEl = reinterpret_cast<RpMesh*>(result + 1);
    uint16* indices = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(result) + 0x18 +
        numTriangles * 0x20);
    for (int32 i = 0; i < numTriangles; i++) {
        meshEl[i].indices = indices + i * 3;
        meshEl[i].numIndices = 3;
        meshEl[i].material = mesh->meshTriangles[i].material;
        indices[i * 3 + 0] = mesh->meshTriangles[i].vertIndex[0];
        indices[i * 3 + 1] = mesh->meshTriangles[i].vertIndex[1];
        indices[i * 3 + 2] = mesh->meshTriangles[i].vertIndex[2];
    }
    return result;
}

static __attribute__((used, noinline)) RpMeshHeader* TriStripMeshGenerate(RpBuildMesh* mesh,
                                          RwBool preprocess,
                                          RwBool maintainWinding);
static __attribute__((used, noinline)) RpMeshHeader* BuildMeshGenerateExhaustiveTriStrip(
    RpBuildMesh* mesh, void* data, int32 maintainWinding);

RpMeshHeader* RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh* mesh,
                                                  void* /*data*/) {
    return TriStripMeshGenerate(mesh, 0, 1);
}
RpMeshHeader* RpBuildMeshGenerateDefaultIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* /*data*/) {
    return TriStripMeshGenerate(mesh, 0, 0);
}
RpMeshHeader* RpBuildMeshGeneratePreprocessTriStrip(
    RpBuildMesh* mesh, void* /*data*/) {
    return TriStripMeshGenerate(mesh, 1, 1);
}
RpMeshHeader* RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* /*data*/) {
    return TriStripMeshGenerate(mesh, 1, 0);
}
RpMeshHeader* RpBuildMeshGenerateExhaustiveTriStrip(
    RpBuildMesh* mesh, void* /*data*/) {
    // Quirk (TERAMATI): maintainWinding travels in the void*
    // argument; the int argument is garbage/ignored.
    return BuildMeshGenerateExhaustiveTriStrip(
        mesh, reinterpret_cast<void*>(static_cast<uintptr_t>(1)), 0);
}
RpMeshHeader* RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip(
    RpBuildMesh* mesh, void* /*data*/) {
    return BuildMeshGenerateExhaustiveTriStrip(mesh, nullptr, 0);
}

// --- tristrip method registry ------------------------------------

RwBool RpMeshSetTriStripMethod(RpTriStripMeshCallBack callback,
                               void* data) {
    if (!callback) {
        MeshopStatic.meshTristripMethod =
            RpBuildMeshGenerateDefaultTriStrip;
        MeshopStatic.data = nullptr;
    } else {
        MeshopStatic.meshTristripMethod = callback;
        MeshopStatic.data = data;
    }
    return 1;
}

RwBool RpMeshGetTriStripMethod(RpTriStripMeshCallBack* callback,
                               void** data) {
    if (callback)
        *callback = MeshopStatic.meshTristripMethod;
    if (data)
        *data = MeshopStatic.data;
    return 1;
}

RpMeshHeader* _rpMeshOptimise(RpBuildMesh* mesh, uint32 flags) {
    if (!mesh)
        return nullptr;
    if (mesh->numTriangles == 0) {
        _rpBuildMeshDestroy(mesh);
        return &MeshopStatic.nullMeshHeader;
    }
    RpTriStripMeshCallBack func = MeshopStatic.meshTristripMethod;
    void* data = MeshopStatic.data;
    if (!(flags & 1)) {
        func = _rpTriListMeshGenerate;
        data = nullptr;
    }
    RpMeshHeader* newMesh = func(mesh, data);
    if (newMesh)
        _rpBuildMeshDestroy(mesh);
    return newMesh;
}

// --- polygon sorting ---------------------------------------------

static int32 SortPolygons(const void* a, const void* b) {
    const RpMaterial* materialA =
        (*static_cast<RpBuildMeshTriangle* const*>(a))->material;
    const RpMaterial* materialB =
        (*static_cast<RpBuildMeshTriangle* const*>(b))->material;
    if (materialA == materialB)
        return 0;
    const RwTexture* textureA = materialA ? materialA->texture : nullptr;
    const RwTexture* textureB = materialB ? materialB->texture : nullptr;
    const RwRaster* rasterA = textureA ? textureA->raster : nullptr;
    const RwRaster* rasterB = textureB ? textureB->raster : nullptr;
    const void* pipelineA = materialA ? materialA->pipeline : nullptr;
    const void* pipelineB = materialB ? materialB->pipeline : nullptr;
    uint32 orderA = 0;
    uint32 orderB = 0;
    // Transparent formats (1555/8888/4444) and translucent
    // materials sort last (transBIT 0x10).
    if (rasterA) {
        const uint32 format = rasterA->cFormat & 0xF;
        if (format == 1 || format == 5 || format == 3)
            orderA = 0x10;
    }
    if (materialA && materialA->color.a != 0xFF)
        orderA = 0x10;
    if (rasterB) {
        const uint32 format = rasterB->cFormat & 0xF;
        if (format == 1 || format == 5 || format == 3)
            orderB = 0x10;
    }
    if (materialB && materialB->color.a != 0xFF)
        orderB = 0x10;
    orderA |= (rasterA > rasterB) << 3 | (pipelineA > pipelineB) << 2 |
              (textureA > textureB) << 1 | (materialA > materialB);
    orderB |= (rasterA < rasterB) << 3 | (pipelineA < pipelineB) << 2 |
              (textureA < textureB) << 1 | (materialA < materialB);
    return static_cast<int32>(orderA - orderB);
}

namespace {

// Shared prologue of the generate functions: triangle pointer
// array sorted by material, material run count. Returns
// nullptr when the pointer array allocation fails.
RpBuildMeshTriangle** SortedTriangles(RpBuildMesh* mesh,
                                      uint32& numMaterials) {
    const uint32 numTriangles = mesh->numTriangles;
    auto* triangles = static_cast<RpBuildMeshTriangle**>(
        EngineMalloc(numTriangles * sizeof(void*)));
    if (!triangles)
        return nullptr;
    for (uint32 i = 0; i < numTriangles; i++)
        triangles[i] = &mesh->meshTriangles[i];
    std::qsort(triangles, numTriangles, sizeof(void*), SortPolygons);
    numMaterials = 1;
    for (uint32 i = 1; i < numTriangles; i++) {
        if (triangles[i]->material != triangles[i - 1]->material)
            numMaterials++;
    }
    return triangles;
}

void SetNoMemError(uint32 size) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(static_cast<int32>(0x80000013), size);
    RwErrorSet(&error);
}

} // namespace

static RpMesh* SortPolygonsInTriListMesh(RpMesh* mesh,
                                         RpMeshHeader* /*meshHeader*/,
                                         void* /*pData*/) {
    uint16* indices = mesh->indices;
    const uint32 numIndices = mesh->numIndices;
    // Quirk (TERAMATI): maxVertex is the OR of all indices and
    // the tag buffer can end up too small for the highest bit.
    uint32 maxVertex = 0;
    for (uint32 i = 0; i < numIndices; i++)
        maxVertex |= indices[i];
    const uint32 arraySize =
        numIndices == 0 ? 3 : (maxVertex + 31) >> 3;
    auto* vertexTagBuffer =
        static_cast<uint32*>(EngineMalloc(arraySize));
    if (!vertexTagBuffer)
        return mesh;
    auto* oldIndices =
        static_cast<uint16*>(EngineMalloc(numIndices * 2));
    if (!oldIndices) {
        EngineFree(vertexTagBuffer);
        return mesh;
    }
    std::memcpy(oldIndices, indices, numIndices * 2);
    const uint32 numTriangles = numIndices / 3;
    uint32 count = 0;
    uint16* out = indices;
    while (count < numTriangles) {
        std::memset(vertexTagBuffer, 0, arraySize);
        for (uint32 i = 0; i < numTriangles; i++) {
            uint16* tri = oldIndices + i * 3;
            if ((tri[0] & tri[1] & tri[2]) == 0xFFFF)
                continue;
            if ((vertexTagBuffer[tri[0] >> 5] & (1u << (tri[0] & 31))) ||
                (vertexTagBuffer[tri[1] >> 5] & (1u << (tri[1] & 31))) ||
                (vertexTagBuffer[tri[2] >> 5] & (1u << (tri[2] & 31))))
                continue;
            vertexTagBuffer[tri[0] >> 5] |= 1u << (tri[0] & 31);
            vertexTagBuffer[tri[1] >> 5] |= 1u << (tri[1] & 31);
            vertexTagBuffer[tri[2] >> 5] |= 1u << (tri[2] & 31);
            out[0] = tri[0];
            out[1] = tri[1];
            out[2] = tri[2];
            out += 3;
            tri[0] = tri[1] = tri[2] = 0xFFFF;
            count++;
        }
    }
    EngineFree(oldIndices);
    EngineFree(vertexTagBuffer);
    return mesh;
}

RpMeshHeader* _rpTriListMeshGenerate(RpBuildMesh* buildMesh,
                                     void* /*data*/) {
    const uint32 numTriangles = buildMesh->numTriangles;
    uint32 numMaterials;
    RpBuildMeshTriangle** triangles =
        SortedTriangles(buildMesh, numMaterials);
    if (!triangles) {
        SetNoMemError(numTriangles * sizeof(void*));
        return nullptr;
    }
    const uint32 meshSize =
        0x18 + numMaterials * 0x20 + numTriangles * 6;
    RpMeshHeader* result = _rpMeshHeaderCreate(meshSize);
    if (!result) {
        EngineFree(triangles);
        SetNoMemError(meshSize);
        return nullptr;
    }
    result->flags = 0;
    result->numMeshes = 1;
    result->serialNum =
        static_cast<uint16>(MeshGlobals().nextSerialNum++);
    result->firstMeshOffset = 0;
    result->totalIndicesInMesh = 3 * numTriangles;
    RpMesh* meshEl = reinterpret_cast<RpMesh*>(result + 1);
    uint16* meshTriInds = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(meshEl) + numMaterials * 0x20);
    meshEl->numIndices = 0;
    meshEl->indices = meshTriInds;
    // Quirk (TERAMATI): dereferenced even for 0 triangles.
    meshEl->material = triangles[0]->material;
    for (uint32 i = 0; i < numTriangles; i++) {
        if (triangles[i]->material != meshEl->material) {
            meshEl++;
            meshEl->numIndices = 0;
            meshEl->indices = meshTriInds;
            meshEl->material = triangles[i]->material;
            result->numMeshes++;
        }
        meshTriInds[0] = triangles[i]->vertIndex[0];
        meshTriInds[1] = triangles[i]->vertIndex[1];
        meshTriInds[2] = triangles[i]->vertIndex[2];
        meshTriInds += 3;
        meshEl->numIndices += 3;
    }
    _rpMeshHeaderForAllMeshes(result, SortPolygonsInTriListMesh,
                              nullptr);
    EngineFree(triangles);
    return result;
}

// --- strip walking ------------------------------------------------

RpTriStripPolygon* RpTriStripPolygonFollowStrip(
    RpTriStripPolygon* currPolygon, RpTriStripPolygon* prevPolygon) {
    for (uint32 i = 0; i < currPolygon->numEdges; i++) {
        RpTriStripEdge* edge = currPolygon->edges[i];
        if (edge->strip && edge->poly1 != prevPolygon &&
            edge->poly2 != prevPolygon) {
            return OtherPolygon(edge, currPolygon);
        }
    }
    return nullptr;
}

static __attribute__((used, noinline)) RpTriStripEdge*
_rpTriStripEdgeFindNext(
    RpTriStripEdge* edge, RpTriStripPolygon* polygon,
    uint16 otherIndex, uint32 testFrame) {
    for (int32 pass = 0; pass < 2; pass++) {
        for (int32 i = 0; i < 3; i++) {
            RpTriStripEdge* testEdge = polygon->edges[i];
            if (testEdge == edge)
                continue;
            if (pass == 0 && (testEdge->vert1 == otherIndex ||
                              testEdge->vert2 == otherIndex))
                continue;
            RpTriStripPolygon* testPolygon =
                OtherPolygon(testEdge, polygon);
            if (testPolygon &&
                testPolygon->testFrame != testFrame &&
                testPolygon->inFreeLink.next)
                return testEdge;
        }
    }
    return nullptr;
}

namespace {

// _rpTriStripPolygonSharedVertex4 (inlined). Quirk (TERAMATI):
// the innermost loop bound is poly2->numEdges, not poly4's.
RwBool SharedVertex4(RpTriStripPolygon* poly1, RpTriStripPolygon* poly2,
                     RpTriStripPolygon* poly3, RpTriStripPolygon* poly4) {
    for (uint32 i = 0; i < poly1->numEdges; i++) {
        for (uint32 j = 0; j < poly2->numEdges; j++) {
            if (poly1->vertIndex[i] != poly2->vertIndex[j])
                continue;
            for (uint32 k = 0; k < poly3->numEdges; k++) {
                if (poly1->vertIndex[i] != poly3->vertIndex[k])
                    continue;
                for (uint32 l = 0; l < poly2->numEdges; l++) {
                    if (poly1->vertIndex[i] == poly4->vertIndex[l])
                        return 1;
                }
            }
        }
    }
    return 0;
}

uint16 SharedVertex3(RpTriStripPolygon* poly1, RpTriStripPolygon* poly2,
                     RpTriStripPolygon* poly3) {
    uint32 i = 0;
    for (; i < poly1->numEdges; i++) {
        uint32 j = 0;
        for (; j < poly2->numEdges; j++) {
            if (poly1->vertIndex[i] == poly2->vertIndex[j])
                break;
        }
        if (j == poly2->numEdges)
            continue;
        uint32 k = 0;
        for (; k < poly3->numEdges; k++) {
            if (poly1->vertIndex[i] == poly3->vertIndex[k])
                break;
        }
        if (k != poly3->numEdges)
            break;
    }
    // Quirk (TERAMATI): i == numEdges reads vertIndex[3].
    return poly1->vertIndex[i];
}

uint16 SharedVertex2(RpTriStripPolygon* poly1,
                     RpTriStripPolygon* poly2) {
    uint32 i = 0;
    for (; i < poly1->numEdges; i++) {
        uint32 j = 0;
        for (; j < poly2->numEdges; j++) {
            if (poly1->vertIndex[i] == poly2->vertIndex[j])
                break;
        }
        if (j != poly2->numEdges)
            break;
    }
    return poly1->vertIndex[i];
}

uint16 OtherSharedVertex2(RpTriStripPolygon* poly1,
                          RpTriStripPolygon* poly2, uint16 index) {
    uint32 i = 0;
    for (; i < poly1->numEdges; i++) {
        if (poly1->vertIndex[i] == index)
            continue;
        uint32 j = 0;
        for (; j < poly2->numEdges; j++) {
            if (poly1->vertIndex[i] == poly2->vertIndex[j])
                break;
        }
        if (j != poly2->numEdges)
            break;
    }
    return poly1->vertIndex[i];
}

uint16 OtherVertex(RpTriStripPolygon* polygon, uint16 index1,
                   uint16 index2) {
    uint32 i = 0;
    for (; i < polygon->numEdges; i++) {
        if (polygon->vertIndex[i] != index1 &&
            polygon->vertIndex[i] != index2)
            break;
    }
    return polygon->vertIndex[i];
}

// _rpTriStripPolygonWindingCorrect (inlined).
RwBool WindingCorrect(RpTriStripPolygon* polygon, uint16 index1,
                      uint16 index2, uint32 winding) {
    uint32 i = 0;
    for (; i < polygon->numEdges; i++) {
        if (polygon->vertIndex[i] == index1)
            break;
    }
    const uint16 next =
        polygon->vertIndex[(i + 1) % polygon->numEdges];
    return (next == index2 ? 1u : 2u) == winding;
}

// _rpTriStripPolygonStripIndex (inlined, TERAMATI): index ends
// as the last vertex outside {index1,index2,index3} (or index1);
// the result is the count of vertices != index2, as a boolean.
RwBool StripIndex(RpTriStripPolygon* polygon, uint16 index1,
                  uint16 index2, uint16 index3, uint16* index) {
    *index = index1;
    uint32 count = 0;
    for (uint32 i = 0; i < polygon->numEdges; i++) {
        const uint16 vert = polygon->vertIndex[i];
        if (vert != index1 && vert != index2 && vert != index3)
            *index = vert;
        if (vert != index2)
            count++;
    }
    return count != 0;
}

uint32 SharedVertices(RpTriStripPolygon* poly1,
                      RpTriStripPolygon* poly2) {
    uint32 count = 0;
    for (uint32 i = 0; i < poly1->numEdges; i++)
        for (uint32 j = 0; j < poly2->numEdges; j++)
            if (poly1->vertIndex[i] == poly2->vertIndex[j])
                count++;
    return count;
}

uint32 NumStripEdges(RpTriStripPolygon* polygon) {
    uint32 count = 0;
    for (uint32 i = 0; i < polygon->numEdges; i++)
        if (polygon->edges[i]->strip)
            count++;
    return count;
}

// _rpTriStripPolygonAdjCount (inlined).
uint32 AdjCount(RpTriStripPolygon* polygon) {
    uint32 count = 0;
    for (uint32 i = 0; i < polygon->numEdges; i++) {
        RpTriStripPolygon* test = polygon->edges[i]->poly1;
        if (test && test != polygon) {
            if (test->inUsedLink.next)
                count++;
        } else {
            test = polygon->edges[i]->poly2;
            if (test && test != polygon && test->inUsedLink.next)
                count++;
        }
    }
    return count;
}

} // namespace

static void _rpTriStripGetStrip(RwLLLink* link,
                                RpTriStripPolygon** polygon1,
                                RpTriStripPolygon** polygon2,
                                RpTriStripPolygon** polygon3,
                                uint16* index1, uint16* index2,
                                uint16* index3) {
    *polygon1 = reinterpret_cast<RpTriStripPolygon*>(link);
    *polygon2 = RpTriStripPolygonFollowStrip(*polygon1, nullptr);
    if (!*polygon2) {
        *index1 = (*polygon1)->vertIndex[0];
        *index2 = (*polygon1)->vertIndex[1];
        *index3 = (*polygon1)->vertIndex[2];
        *polygon3 = nullptr;
        return;
    }
    *polygon3 = RpTriStripPolygonFollowStrip(*polygon2, *polygon1);
    *index3 = *polygon3
                  ? SharedVertex3(*polygon1, *polygon2, *polygon3)
                  : SharedVertex2(*polygon1, *polygon2);
    *index2 = OtherSharedVertex2(*polygon1, *polygon2, *index3);
    *index1 = OtherVertex(*polygon1, *index2, *index3);
}

uint32 RpTriStripDefaultCost(RpTriStripPolygon* startPolygon,
                             uint32 testFrame, void* /*data*/) {
    uint32 cost = 40000;
    uint32 beforeFan = 0;
    uint32 afterFan = 1;
    RpTriStripPolygon* polygon = startPolygon;
    polygon->testFrame = testFrame;
    RpTriStripPolygon* next1 =
        RpTriStripPolygonFollowStrip(polygon, nullptr);
    if (!next1)
        return cost + (beforeFan < afterFan ? beforeFan : afterFan);
    next1->testFrame = testFrame;
    RpTriStripPolygon* next2 =
        RpTriStripPolygonFollowStrip(next1, polygon);
    if (!next2)
        return cost + (beforeFan < afterFan ? beforeFan : afterFan);
    next2->testFrame = testFrame;
    RpTriStripPolygon* next3 =
        RpTriStripPolygonFollowStrip(next2, next1);
    while (next3) {
        next3->testFrame = testFrame;
        if (SharedVertex4(polygon, next1, next2, next3)) {
            cost += 10000;
            beforeFan = 1;
        } else if (beforeFan) {
            beforeFan++;
        } else {
            afterFan++;
        }
        polygon = next1;
        next1 = next2;
        next2 = next3;
        next3 = RpTriStripPolygonFollowStrip(next2, next1);
    }
    return cost + (beforeFan < afterFan ? beforeFan : afterFan);
}

// --- RpTriStripMesh construction / output -------------------------

namespace {

// _rpTriStripVertex (size 0x18, DWARF).
struct TriStripVertex {
    uint32 numEdges;        // 0x00
    uint32 pad04;           // 0x04
    RwLinkList triangleList;  // 0x08
};
VALIDATE_SIZE(TriStripVertex, 0x18);

// _rpTriStripEdge (size 0x18, DWARF).
struct TriStripVertexEdge {
    RpTriStripEdge* edge;   // 0x00
    RwLLLink inVertexLink;  // 0x08
};
VALIDATE_SIZE(TriStripVertexEdge, 0x18);

} // namespace

static __attribute__((used, noinline)) RpTriStripMesh* _rpTriStripMeshCreate(
    RpBuildMeshTriangle** triangles, uint32 numTriangles) {
    // Quirk (TERAMATI): numVertices is the max index, not +1;
    // only the min vertex of each edge is ever indexed.
    uint32 numVertices = 0;
    for (uint32 i = 0; i < numTriangles; i++)
        for (int32 j = 0; j < 3; j++)
            if (triangles[i]->vertIndex[j] > numVertices)
                numVertices = triangles[i]->vertIndex[j];
    auto* vertices = static_cast<TriStripVertex*>(
        EngineMalloc(numVertices * sizeof(TriStripVertex)));
    for (uint32 i = 0; i < numVertices; i++)
        LinkListInit(vertices[i].triangleList);
    auto* vertexEdges = static_cast<TriStripVertexEdge*>(
        EngineMalloc(3 * numTriangles * sizeof(TriStripVertexEdge)));
    TriStripVertexEdge* nextVertexEdge = vertexEdges;
    // One block: mesh, then polygon pool, then edge pool.
    auto* mesh = static_cast<RpTriStripMesh*>(EngineMalloc(
        numTriangles * 0x108 + sizeof(RpTriStripMesh)));
    auto* polygons = reinterpret_cast<RpTriStripPolygon*>(mesh + 1);
    auto* edges = reinterpret_cast<RpTriStripEdge*>(
        polygons + numTriangles);
    mesh->numPolygons = numTriangles;
    LinkListInit(mesh->polygonEndList);
    LinkListInit(mesh->polygonUsedList);
    LinkListInit(mesh->polygonFreeList);
    LinkListInit(mesh->edgeUsedList);
    LinkListInit(mesh->edgeFreeList);
    RpTriStripPolygon* polygon = polygons;
    RpTriStripEdge* nextEdge = edges;
    for (uint32 i = 0; i < numTriangles; i++, polygon++) {
        polygon->vertIndex[0] = triangles[i]->vertIndex[0];
        polygon->vertIndex[1] = triangles[i]->vertIndex[1];
        polygon->vertIndex[2] = triangles[i]->vertIndex[2];
        // Quirk (TERAMATI): degenerate triangles are skipped
        // entirely but still counted in numPolygons.
        if (polygon->vertIndex[0] == polygon->vertIndex[1] ||
            polygon->vertIndex[1] == polygon->vertIndex[2] ||
            polygon->vertIndex[2] == polygon->vertIndex[0])
            continue;
        LinkAddHead(mesh->polygonUsedList, &polygon->inUsedLink);
        LinkAddHead(mesh->polygonEndList, &polygon->inEndLink);
        polygon->numEdges = 3;
        polygon->testFrame = 0;
        for (int32 j = 0; j < 3; j++) {
            uint16 index1 = polygon->vertIndex[j];
            uint16 index2 = polygon->vertIndex[(j + 1) % 3];
            if (index1 > index2) {
                const uint16 temp = index1;
                index1 = index2;
                index2 = temp;
            }
            RpTriStripEdge* edge = nullptr;
            RwLinkList& list = vertices[index1].triangleList;
            for (RwLLLink* link = list.link.next; link != &list.link;
                 link = link->next) {
                auto* vertexEdge = reinterpret_cast<TriStripVertexEdge*>(
                    reinterpret_cast<char*>(link) -
                    offsetof(TriStripVertexEdge, inVertexLink));
                RpTriStripEdge* testEdge = vertexEdge->edge;
                if (testEdge->vert2 == index2 && !testEdge->poly2 &&
                    SharedVertices(polygon, testEdge->poly1) == 2) {
                    edge = testEdge;
                    break;
                }
            }
            if (edge) {
                polygon->edges[j] = edge;
                edge->poly2 = polygon;
            } else {
                edge = nextEdge++;
                LinkAddHead(mesh->edgeUsedList, &edge->inUsedLink);
                polygon->edges[j] = edge;
                edge->poly1 = polygon;
                edge->poly2 = nullptr;
                edge->vert1 = index1;
                edge->vert2 = index2;
                edge->strip = 0;
                nextVertexEdge->edge = edge;
                LinkAddHead(list, &nextVertexEdge->inVertexLink);
                nextVertexEdge++;
            }
        }
    }
    EngineFree(vertexEdges);
    EngineFree(vertices);
    return mesh;
}

static __attribute__((used, noinline)) void _rpTriStripMeshCreateOutput(RpTriStripMesh* inMesh,
                                        RpMesh* outMesh,
                                        RpTriStripData* data) {
    uint32 winding = data->ignoreWinding ? 0 : 1;
    uint16* indices = outMesh->indices;
    RwLinkList& endList = inMesh->polygonEndList;
    RwLLLink* curr = &endList.link;
    RpTriStripPolygon *polygon1 = nullptr, *polygon2 = nullptr,
                      *polygon3 = nullptr;
    uint16 index1 = 0, index2 = 0, index3 = 0;
    for (;;) {
        if (curr == &endList.link) {
            // Find a strip whose winding matches.
            for (curr = endList.link.next; curr != &endList.link;
                 curr = curr->next) {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2,
                                    &polygon3, &index1, &index2,
                                    &index3);
                if (!winding ||
                    WindingCorrect(polygon1, index1, index2, winding))
                    break;
            }
            if (curr != &endList.link) {
                winding = winding ? winding ^ 3 : 0;
                if (indices != outMesh->indices) {
                    indices[0] = indices[-1];
                    indices++;
                    *indices++ = index1;
                }
            } else {
                curr = endList.link.next;
                if (curr == &endList.link)
                    break;
                _rpTriStripGetStrip(curr, &polygon1, &polygon2,
                                    &polygon3, &index1, &index2,
                                    &index3);
                if (indices != outMesh->indices) {
                    indices[0] = indices[-1];
                    indices++;
                    *indices++ = index1;
                } else {
                    *indices++ = index1;
                }
            }
        }
        *indices++ = index1;
        *indices++ = index2;
        *indices++ = index3;
        while (polygon2) {
            RpTriStripPolygon* oldPolygon2 = polygon2;
            RpTriStripPolygon* oldPolygon3 = polygon3;
            polygon1 = oldPolygon2;
            polygon2 = oldPolygon3;
            polygon3 = oldPolygon3
                           ? RpTriStripPolygonFollowStrip(oldPolygon3,
                                                          oldPolygon2)
                           : nullptr;
            if (oldPolygon2->inEndLink.next)
                LinkRemove(&oldPolygon2->inEndLink);
            const uint16 a = indices[-3];
            const uint16 b = indices[-2];
            const uint16 c = indices[-1];
            uint16 index;
            if (StripIndex(oldPolygon2, a, b, c, &index)) {
                if (winding &&
                    !WindingCorrect(oldPolygon2, b, c, winding)) {
                    *indices++ = b;
                    *indices++ = b;
                    *indices++ = c;
                } else if (winding) {
                    winding ^= 3;
                }
                *indices++ = index;
            } else if (oldPolygon3 &&
                       StripIndex(oldPolygon3, a, c, index, &index2)) {
                *indices++ = c;
                indices[-2] = a;
                if (winding &&
                    !WindingCorrect(polygon1, a, c, winding ^ 3)) {
                    indices[-1] = c;
                    indices[0] = c;
                    indices[1] = a;
                    indices[2] = c;
                    indices += 3;
                    winding ^= 3;
                }
                *indices++ = index;
            } else if (polygon3 &&
                       StripIndex(polygon3, a, index, index2,
                                  &index3)) {
                index1 = a;
                *indices++ = c;
                if (winding) {
                    if (WindingCorrect(polygon1, c, index1, winding))
                        winding ^= 3;
                    else
                        *indices++ = c;
                }
                *indices++ = index1;
                *indices++ = index2;
            } else {
                index1 = a;
                *indices++ = c;
                if (winding) {
                    if (WindingCorrect(polygon1, c, index, winding))
                        winding ^= 3;
                    else
                        *indices++ = c;
                }
                *indices++ = index;
                *indices++ = index1;
            }
        }
        LinkRemove(curr);
        curr = endList.link.next;
        // Try to join the next strip onto this one.
        bool joined = false;
        for (; curr != &endList.link; curr = curr->next) {
            _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3,
                                &index1, &index2, &index3);
            if (index1 != indices[-1])
                continue;
            if (!winding ||
                WindingCorrect(polygon1, index1, index2, winding)) {
                winding = winding ? winding ^ 3 : 0;
                joined = true;
                break;
            }
        }
        if (joined)
            continue;
        const bool windingFlag = winding != 0;
        if (winding) {
            for (curr = endList.link.next; curr != &endList.link;
                 curr = curr->next) {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2,
                                    &polygon3, &index1, &index2,
                                    &index3);
                if (index1 == indices[-1]) {
                    *indices++ = index1;
                    joined = true;
                    break;
                }
            }
            if (joined)
                continue;
        }
        for (curr = endList.link.next; curr != &endList.link;
             curr = curr->next) {
            _rpTriStripGetStrip(curr, &polygon1, &polygon2, &polygon3,
                                &index1, &index2, &index3);
            if (index1 == indices[-2] &&
                (!windingFlag ||
                 WindingCorrect(polygon1, index1, index2,
                                winding ^ 3))) {
                *indices++ = index1;
                joined = true;
                break;
            }
            if (index2 == indices[-1] &&
                (!windingFlag ||
                 WindingCorrect(polygon1, index1, index2,
                                winding ^ 3))) {
                *indices++ = index2;
                joined = true;
                break;
            }
        }
        if (joined && windingFlag)
            continue;
        if (curr != &endList.link)
            continue;
        // Last resort (TERAMATI): any strip touching the tail,
        // winding ignored, one degenerate index inserted.
        if (windingFlag) {
            for (curr = endList.link.next; curr != &endList.link;
                 curr = curr->next) {
                _rpTriStripGetStrip(curr, &polygon1, &polygon2,
                                    &polygon3, &index1, &index2,
                                    &index3);
                if (index1 == indices[-2]) {
                    *indices++ = index1;
                    *indices++ = index2;
                    winding ^= 3;
                    joined = true;
                    break;
                }
                if (index2 == indices[-1]) {
                    *indices++ = index2;
                    *indices++ = index1;
                    winding ^= 3;
                    joined = true;
                    break;
                }
            }
            if (joined)
                continue;
        }
        curr = &endList.link;
    }
    outMesh->numIndices =
        static_cast<uint32>(indices - outMesh->indices);
}

RpMeshHeader* RpBuildMeshGenerateTriStrip(RpBuildMesh* buildMesh,
                                          void* dataPtr) {
    auto* data = static_cast<RpTriStripData*>(dataPtr);
    const uint32 numTriangles = buildMesh->numTriangles;
    uint32 numMaterials;
    // Quirk (TERAMATI): no null checks anywhere in this function.
    RpBuildMeshTriangle** triangles =
        SortedTriangles(buildMesh, numMaterials);
    auto** meshes = static_cast<RpTriStripMesh**>(
        EngineMalloc(numMaterials * sizeof(void*)));
    uint32 start = 0;
    for (uint32 i = 0; i < numMaterials; i++) {
        uint32 count = 1;
        while (start + count < numTriangles &&
               triangles[start + count]->material ==
                   triangles[start]->material)
            count++;
        meshes[i] = _rpTriStripMeshCreate(&triangles[start], count);
        // Quirk (TERAMATI): callback return value ignored.
        data->stripCB(meshes[i], data->data);
        start += count;
    }
    // Over-allocated index space (2x), shrunk by realloc below.
    auto* header = static_cast<RpMeshHeader*>(EngineMalloc(
        0x18 + numMaterials * 0x20 + numTriangles * 12));
    header->flags = 1;
    header->numMeshes = static_cast<uint16>(numMaterials);
    header->serialNum = 0;
    header->totalIndicesInMesh = 0;
    header->firstMeshOffset = 0;
    RpMesh* mesh = reinterpret_cast<RpMesh*>(header + 1);
    uint16* indices = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(mesh) + numMaterials * 0x20);
    start = 0;
    for (uint32 i = 0; i < numMaterials; i++, mesh++) {
        uint32 count = 1;
        while (start + count < numTriangles &&
               triangles[start + count]->material ==
                   triangles[start]->material)
            count++;
        mesh->indices = indices;
        mesh->material = triangles[start]->material;
        _rpTriStripMeshCreateOutput(meshes[i], mesh, data);
        indices += mesh->numIndices;
        header->totalIndicesInMesh += mesh->numIndices;
        start += count;
    }
    const uint64 headerSize =
        reinterpret_cast<char*>(indices) -
        reinterpret_cast<char*>(header);
    header = static_cast<RpMeshHeader*>(
        EngineRealloc(header, headerSize));
    mesh = reinterpret_cast<RpMesh*>(header + 1);
    indices = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(mesh) + numMaterials * 0x20);
    for (uint32 i = 0; i < numMaterials; i++, mesh++) {
        mesh->indices = indices;
        indices += mesh->numIndices;
        EngineFree(meshes[i]);
    }
    EngineFree(meshes);
    // Quirk (TERAMATI): triangles array is leaked.
    return header;
}

// --- RpTriStripMeshQuick ------------------------------------------

RpTriStripMesh* RpTriStripMeshQuick(RpTriStripMesh* mesh,
                                    void* /*data*/) {
    RwLinkList adjList[4];
    for (auto& list : adjList)
        LinkListInit(list);
    for (RwLLLink* link = mesh->polygonUsedList.link.next;
         link != &mesh->polygonUsedList.link; link = link->next) {
        auto* polygon = reinterpret_cast<RpTriStripPolygon*>(
            reinterpret_cast<char*>(link) -
            offsetof(RpTriStripPolygon, inUsedLink));
        uint32 adj = 0;
        for (uint32 i = 0; i < polygon->numEdges; i++) {
            RpTriStripPolygon* other =
                OtherPolygon(polygon->edges[i], polygon);
            if (other)
                adj++;
        }
        LinkAddHead(adjList[adj], &polygon->inFreeLink);
    }
    uint32 testFrame = 0;
    for (;;) {
        RpTriStripPolygon* polygon = nullptr;
        for (auto& list : adjList) {
            if (list.link.next != &list.link) {
                polygon = reinterpret_cast<RpTriStripPolygon*>(
                    reinterpret_cast<char*>(list.link.next) -
                    offsetof(RpTriStripPolygon, inFreeLink));
                break;
            }
        }
        if (!polygon)
            break;
        uint32 bestLength = 0;
        uint32 bestDir = 0;
        for (uint32 j = 0; j < 6; j++) {
            RpTriStripEdge* edge = polygon->edges[j % 3];
            RpTriStripPolygon* test = OtherPolygon(edge, polygon);
            uint32 length = 1;
            if (test && test->inUsedLink.next) {
                uint16 oldIndex = j < 3 ? edge->vert1 : edge->vert2;
                testFrame = testFrame == 0xFFFFFFFFu ? 2 : testFrame + 1;
                polygon->testFrame = testFrame;
                RpTriStripPolygon* curr = test;
                while (curr && curr->testFrame != testFrame) {
                    curr->testFrame = testFrame;
                    length++;
                    RpTriStripEdge* nextEdge = _rpTriStripEdgeFindNext(
                        edge, curr, oldIndex, testFrame);
                    if (!nextEdge)
                        break;
                    oldIndex = edge->vert1;
                    if (oldIndex == nextEdge->vert1)
                        oldIndex = nextEdge->vert2;
                    else if (oldIndex == nextEdge->vert2)
                        oldIndex = nextEdge->vert1;
                    edge = nextEdge;
                    curr = OtherPolygon(edge, curr);
                }
            }
            if (length > bestLength) {
                bestLength = length;
                bestDir = j;
            }
        }
        LinkRemove(&polygon->inFreeLink);
        RpTriStripEdge* edge = polygon->edges[bestDir % 3];
        RpTriStripPolygon* test = OtherPolygon(edge, polygon);
        if (test && test->inUsedLink.next) {
            uint16 oldIndex = bestDir < 3 ? edge->vert1 : edge->vert2;
            RpTriStripPolygon* curr = test;
            while (curr && curr->testFrame) {
                edge->strip = 1;
                curr->testFrame = 0;
                LinkRemove(&curr->inUsedLink);
                RpTriStripEdge* nextEdge =
                    _rpTriStripEdgeFindNext(edge, curr, oldIndex, 0);
                if (!nextEdge)
                    break;
                oldIndex = edge->vert1;
                if (oldIndex == nextEdge->vert1)
                    oldIndex = nextEdge->vert2;
                else if (oldIndex == nextEdge->vert2)
                    oldIndex = nextEdge->vert1;
                edge = nextEdge;
                curr = OtherPolygon(edge, curr);
            }
        }
        // Re-bin neighbours of every polygon in the new strip.
        RpTriStripPolygon* prev = nullptr;
        RpTriStripPolygon* curr = polygon;
        while (curr) {
            RpTriStripPolygon* next =
                RpTriStripPolygonFollowStrip(curr, prev);
            for (uint32 i = 0; i < curr->numEdges; i++) {
                RpTriStripPolygon* neighbour =
                    OtherPolygon(curr->edges[i], curr);
                if (neighbour && neighbour->inUsedLink.next) {
                    LinkRemove(&neighbour->inUsedLink);
                    LinkAddHead(adjList[AdjCount(neighbour)],
                                &neighbour->inFreeLink);
                }
            }
            prev = curr;
            curr = next;
        }
    }
    return mesh;
}

// --- RpTriStripMeshTunnel -----------------------------------------

namespace {

// _rpTriStripTunnelStack (bameshop.cpp:93, size 0x18, DWARF).
struct TunnelStackEntry {
    RpTriStripEdge* edge;        // 0x00
    RpTriStripPolygon* polygon;  // 0x08
    uint32 length;               // 0x10
    uint32 pad14;                // 0x14
};
VALIDATE_SIZE(TunnelStackEntry, 0x18);

// _rpTriStripTunnelEdges (inlined): flip every tunnel edge.
void TunnelEdges(RpTriStripTunnel* tunnel) {
    for (uint32 i = 0; i < tunnel->length; i++)
        tunnel->edges[i]->strip = tunnel->edges[i]->strip == 0;
}

// _rpTriStripTunnelCheckStrips (inlined).
RwBool TunnelCheckStrips(RpTriStripTunnel* tunnel) {
    for (uint32 i = 0; i + 1 < tunnel->length; i += 2) {
        RpTriStripPolygon* curr = tunnel->polygons[i];
        RpTriStripPolygon* polygon = tunnel->polygons[i + 1];
        RpTriStripPolygon* next =
            RpTriStripPolygonFollowStrip(polygon, curr);
        while (next && next != curr) {
            RpTriStripPolygon* temp = next;
            next = RpTriStripPolygonFollowStrip(next, polygon);
            polygon = temp;
        }
        if (next)
            return 0;
    }
    return 1;
}

// _rpTriStripTunnelCost (inlined).
uint32 TunnelCost(RpTriStripTunnel* tunnel,
                  RpTriStripTunnelData* tunnelData) {
    uint32 cost = 0;
    for (uint32 i = 0; i <= tunnel->length; i++) {
        RpTriStripPolygon* polygon = tunnel->polygons[i];
        if (polygon->testFrame == tunnelTestFrame)
            continue;
        RpTriStripPolygon* prev = nullptr;
        RpTriStripPolygon* next =
            RpTriStripPolygonFollowStrip(polygon, nullptr);
        while (next) {
            prev = polygon;
            polygon = next;
            next = RpTriStripPolygonFollowStrip(polygon, prev);
        }
        cost += tunnelData->costCB(polygon, tunnelTestFrame,
                                   tunnelData->data);
    }
    tunnelTestFrame++;
    return cost;
}

// _rpTriStripTunnelValid (inlined).
RwBool TunnelValid(RpTriStripTunnel* tunnel,
                   RpTriStripTunnelData* tunnelData) {
    if (tunnel->length < 2) {
        TunnelEdges(tunnel);
        return 1;
    }
    const uint32 oldCost = TunnelCost(tunnel, tunnelData);
    TunnelEdges(tunnel);
    const uint32 newCost = TunnelCost(tunnel, tunnelData);
    if (newCost > oldCost) {
        TunnelEdges(tunnel);
        return 0;
    }
    return 1;
}

// _rpTriStripMeshComplementTunnel (inlined).
void ComplementTunnel(RpTriStripMesh* mesh, RpTriStripTunnel* tunnel) {
    for (uint32 i = 0; i <= tunnel->length; i++) {
        RpTriStripPolygon* polygon = tunnel->polygons[i];
        const uint32 numStripEdges = NumStripEdges(polygon);
        if (polygon->inEndLink.next) {
            if (numStripEdges >= 2)
                LinkRemove(&polygon->inEndLink);
        } else if (numStripEdges <= 1) {
            LinkAddHead(mesh->polygonEndList, &polygon->inEndLink);
        }
    }
}

// _rpTriStripTunnelFind (inlined).
RwBool TunnelFind(RpTriStripTunnel* tunnel,
                  RpTriStripTunnelData* tunnelData,
                  TunnelStackEntry* stack) {
    TunnelStackEntry* top = stack;
    RpTriStripPolygon* start = tunnel->polygons[0];
    for (uint32 i = 0; i < start->numEdges; i++) {
        RpTriStripEdge* edge = start->edges[i];
        if (edge->strip)
            continue;
        RpTriStripPolygon* other = OtherPolygon(edge, start);
        if (!other)
            continue;
        top->edge = edge;
        top->polygon = other;
        top->length = 1;
        top++;
    }
    while (top > stack) {
        top--;
        tunnel->length = top->length;
        if (tunnel->length > tunnel->maxLength)
            continue;
        tunnel->edges[tunnel->length - 1] = top->edge;
        tunnel->polygons[tunnel->length] = top->polygon;
        bool valid;
        if (tunnel->length & 1) {
            if (tunnel->polygons[tunnel->length]->inEndLink.next) {
                valid = TunnelValid(tunnel, tunnelData);
                if (valid)
                    return 1;
            } else {
                TunnelEdges(tunnel);
                valid = TunnelCheckStrips(tunnel);
                TunnelEdges(tunnel);
                if (!valid)
                    continue;
                valid = TunnelValid(tunnel, tunnelData);
                if (valid)
                    return 1;
            }
        } else {
            TunnelEdges(tunnel);
            valid = TunnelCheckStrips(tunnel);
            if (!valid) {
                TunnelEdges(tunnel);
                continue;
            }
            valid = TunnelValid(tunnel, tunnelData);
            if (valid)
                return 1;
            TunnelEdges(tunnel);
        }
        // Expand the tunnel by one polygon.
        if (tunnel->length >= tunnel->maxLength)
            continue;
        RpTriStripPolygon* polygon = tunnel->polygons[tunnel->length];
        for (uint32 i = 0; i < polygon->numEdges; i++) {
            RpTriStripEdge* edge = polygon->edges[i];
            if (static_cast<uint32>(edge->strip) !=
                (tunnel->length & 1))
                continue;
            if (edge == tunnel->edges[tunnel->length - 1])
                continue;
            RpTriStripPolygon* other = OtherPolygon(edge, polygon);
            if (!other)
                continue;
            bool seen = false;
            for (uint32 j = 0; j <= tunnel->length; j++) {
                if (tunnel->polygons[j] == other) {
                    seen = true;
                    break;
                }
            }
            if (seen)
                continue;
            top->edge = edge;
            top->polygon = other;
            top->length = tunnel->length + 1;
            top++;
        }
    }
    return 0;
}

} // namespace

RpTriStripMesh* RpTriStripMeshTunnel(RpTriStripMesh* mesh,
                                     void* dataPtr) {
    auto* tunnelData = static_cast<RpTriStripTunnelData*>(dataPtr);
    if (tunnelData->lengthLimit == 0)
        return mesh;
    const uint32 lengthLimit = tunnelData->lengthLimit;
    auto* tunnel = static_cast<RpTriStripTunnel*>(EngineMalloc(
        sizeof(RpTriStripTunnel) + (2 * lengthLimit + 1) *
                                       sizeof(void*)));
    tunnel->length = 0;
    tunnel->maxLength = 1;
    tunnel->edges = reinterpret_cast<RpTriStripEdge**>(tunnel + 1);
    tunnel->polygons = reinterpret_cast<RpTriStripPolygon**>(
        tunnel->edges + lengthLimit);
    auto* stack = static_cast<TunnelStackEntry*>(
        EngineMalloc(3 * lengthLimit * sizeof(TunnelStackEntry)));
    // 0.001f from .rodata 0x71A1E0 (TERAMATI).
    const float coeff = std::pow(0.001f, tunnelData->quality);
    float minCoeff = 0.0f;
    do {
        uint32 numTunnels = 0;
        RwLLLink* curr = mesh->polygonEndList.link.next;
        while (curr != &mesh->polygonEndList.link) {
            tunnel->polygons[0] =
                reinterpret_cast<RpTriStripPolygon*>(curr);
            tunnel->length = 0;
            if (TunnelFind(tunnel, tunnelData, stack)) {
                ComplementTunnel(mesh, tunnel);
                tunnel->length = 0;
                numTunnels++;
                curr = mesh->polygonEndList.link.next;
            } else {
                curr = curr->next;
            }
        }
        minCoeff = minCoeff * 0.5f +
                   static_cast<float>(numTunnels) /
                       static_cast<float>(mesh->numPolygons);
        tunnel->maxLength++;
    } while (minCoeff < coeff && tunnel->maxLength < lengthLimit);
    EngineFree(stack);
    EngineFree(tunnel);
    return mesh;
}

// --- TriBinEntry strip building -----------------------------------

namespace {

// TriStripAddEdge (inlined).
Edge* TriStripAddEdge(RwFreeList* edgeFreeList, Edge** edgelist,
                      uint16 v1, uint16 v2, uint32 tri,
                      TriBinEntry** binEntryArray) {
    for (Edge* temp = *edgelist; temp; temp = temp->next) {
        if (temp->v2 == v1 && temp->v1 == v2 && !temp->tri2) {
            temp->tri1->adjCount++;
            binEntryArray[tri]->adjCount++;
            temp->tri2 = binEntryArray[tri];
            return temp;
        }
    }
    auto* newEdge = static_cast<Edge*>(FreeListAlloc(edgeFreeList));
    newEdge->v1 = v1;
    newEdge->v2 = v2;
    newEdge->tri1 = binEntryArray[tri];
    newEdge->tri2 = nullptr;
    newEdge->next = *edgelist;
    *edgelist = newEdge;
    return newEdge;
}

// TriStripBinEntryArrayDestroy (inlined).
TriBinEntry** TriStripBinEntryArrayDestroy(
    uint32 numTris, MeshOpFreeLists* meshOpFreeLists, Edge** edgelist,
    TriBinEntry** binEntryArray) {
    Edge* edge = *edgelist;
    while (edge) {
        Edge* next = edge->next;
        FreeListFree(meshOpFreeLists->edgeFreeList, edge);
        edge = next;
    }
    RwFreeListDestroy(meshOpFreeLists->edgeFreeList);
    meshOpFreeLists->edgeFreeList = nullptr;
    for (uint32 i = 0; i < numTris; i++) {
        FreeListFree(meshOpFreeLists->binEntryFreeList,
                     binEntryArray[i]);
        binEntryArray[i] = nullptr;
    }
    RwFreeListDestroy(meshOpFreeLists->binEntryFreeList);
    meshOpFreeLists->binEntryFreeList = nullptr;
    EngineFree(binEntryArray);
    return nullptr;
}

// TriStripGetTriEdge (inlined).
Edge* TriStripGetTriEdge(TriBinEntry* binEntry, uint16 v1, uint16 v2) {
    for (int32 i = 0; i < 3; i++) {
        Edge* edge = binEntry->edge[i];
        if ((edge->v1 == v1 && edge->v2 == v2) ||
            (edge->v1 == v2 && edge->v2 == v1))
            return edge;
    }
    return nullptr;
}

bool EdgeAsymmetric(Edge* edge, int32 currentAttempt) {
    auto unused = [currentAttempt](TriBinEntry* tri) {
        return tri && !(currentAttempt <= 3 ? tri->used2 : tri->used);
    };
    return unused(edge->tri1) != unused(edge->tri2);
}

void BinListInsert(TriBinList* binListArray, TriBinEntry* tri) {
    TriBinList& list = binListArray[tri->adjCount];
    tri->next = list.head;
    if (list.head)
        list.head->prev = tri;
    list.head = tri;
    tri->prev = nullptr;
}

void BinListRemove(TriBinList* binListArray, TriBinEntry* tri) {
    TriBinList& list = binListArray[tri->adjCount];
    if (list.head == tri) {
        list.head = tri->next;
        if (list.head)
            list.head->prev = nullptr;
    } else {
        if (tri->next)
            tri->next->prev = tri->prev;
        if (tri->prev)
            tri->prev->next = tri->next;
    }
}

} // namespace

static __attribute__((used, noinline)) TriBinEntry** TriStripBinEntryArrayCreate(
    uint32 numTris, MeshOpFreeLists* meshOpFreeLists, Edge** edgelist,
    RpBuildMeshTriangle* triList) {
    auto** binEntryArray = static_cast<TriBinEntry**>(
        EngineMalloc(numTris * sizeof(void*)));
    meshOpFreeLists->binEntryFreeList =
        RwFreeListCreate(0x40, static_cast<int32>(numTris), 4);
    meshOpFreeLists->edgeFreeList = RwFreeListCreate(
        0x20, static_cast<int32>(numTris / 2 + 1), 4);
    for (uint32 i = 0; i < numTris; i++) {
        auto* entry = static_cast<TriBinEntry*>(
            FreeListAlloc(meshOpFreeLists->binEntryFreeList));
        binEntryArray[i] = entry;
        entry->adjCount = 0;
        entry->tri = i;
        entry->prev = nullptr;
        entry->next = nullptr;
        entry->used = 0;
        // Quirk (TERAMATI): used2 is never initialised.
        entry->edge[0] = TriStripAddEdge(
            meshOpFreeLists->edgeFreeList, edgelist,
            triList[i].vertIndex[0], triList[i].vertIndex[1], i,
            binEntryArray);
        entry->edge[1] = TriStripAddEdge(
            meshOpFreeLists->edgeFreeList, edgelist,
            triList[i].vertIndex[1], triList[i].vertIndex[2], i,
            binEntryArray);
        entry->edge[2] = TriStripAddEdge(
            meshOpFreeLists->edgeFreeList, edgelist,
            triList[i].vertIndex[2], triList[i].vertIndex[0], i,
            binEntryArray);
    }
    return binEntryArray;
}

static __attribute__((used, noinline)) void TriStripMarkTriUsed(TriBinEntry* tri,
                                TriBinList* binListArray,
                                int32 currentAttempt) {
    if (currentAttempt <= 3) {
        tri->used2 = 1;
        return;
    }
    tri->used = 1;
    BinListRemove(binListArray, tri);
    for (int32 i = 0; i < 3; i++) {
        TriBinEntry* newTri = tri->edge[i]->tri1;
        if (!newTri || newTri == tri || newTri->used)
            newTri = tri->edge[i]->tri2;
        if (!newTri || newTri->used)
            continue;
        BinListRemove(binListArray, newTri);
        // Quirk (TERAMATI): adjCount 0 wraps to 255 (OOB bin).
        newTri->adjCount--;
        BinListInsert(binListArray, newTri);
    }
}

static uint32 TriStripFollow(TriStripListEntry* strip, Edge* nextEdge,
                             TriBinList* binListArray,
                             RpBuildMeshTriangle* triList,
                             int32 currentAttempt) {
    uint32 addedTris = 0;
    Edge* prevEdge = nullptr;
    while (nextEdge) {
        const uint32 len = strip->stripLen;
        uint16 v1, v2;
        if (len & 1) {
            v1 = strip->strip[len - 2];
            v2 = strip->strip[len - 1];
        } else {
            v1 = strip->strip[len - 1];
            v2 = strip->strip[len - 2];
        }
        auto isUsed = [currentAttempt](TriBinEntry* tri) {
            return currentAttempt <= 3 ? tri->used2 : tri->used;
        };
        TriBinEntry* bestTri = nextEdge->tri1;
        if (!bestTri || isUsed(bestTri))
            bestTri = nextEdge->tri2;
        if (!bestTri || isUsed(bestTri))
            break;
        TriStripMarkTriUsed(bestTri, binListArray, currentAttempt);
        addedTris++;
        uint16 v3 = 0;
        for (int32 i = 0; i < 3; i++) {
            const uint16 vert = triList[bestTri->tri].vertIndex[i];
            if (vert != v1 && vert != v2)
                v3 = vert;
        }
        Edge* otherEdge =
            TriStripGetTriEdge(bestTri, strip->strip[len - 1], v3);
        if (otherEdge && EdgeAsymmetric(otherEdge, currentAttempt)) {
            nextEdge = otherEdge;
            strip->strip[strip->stripLen++] = v3;
            continue;
        }
        Edge* newPrevEdge = prevEdge;
        for (int32 i = 0; i < 3; i++) {
            Edge* edge = bestTri->edge[i];
            if (edge != nextEdge && edge != otherEdge) {
                newPrevEdge = edge;
                break;
            }
        }
        if (newPrevEdge &&
            EdgeAsymmetric(newPrevEdge, currentAttempt) &&
            !(len & 1)) {
            strip->strip[strip->stripLen] = strip->strip[len - 2];
            strip->stripLen++;
            nextEdge = newPrevEdge;
        } else {
            nextEdge = nullptr;
        }
        strip->strip[strip->stripLen++] = v3;
        prevEdge = newPrevEdge;
    }
    return addedTris;
}

static __attribute__((used, noinline)) RwBool TriStripJoin(TriStripList* stripList,
                           RwBool maintainWinding) {
    TriStripListEntry* head = stripList->head;
    if (!head)
        return 0; // original returns garbage; caller ignores it
    auto* newStrip = static_cast<TriStripListEntry*>(
        FreeListAlloc(MeshGlobals().triStripListEntryFreeList));
    newStrip->stripLen = 0;
    uint32 stripSize = 0;
    for (TriStripListEntry* entry = head; entry; entry = entry->next)
        stripSize += entry->stripLen + 6;
    newStrip->stripSize = stripSize;
    // Quirk (TERAMATI): buffer over-allocated 2x.
    newStrip->strip =
        static_cast<uint16*>(EngineMalloc(stripSize * 4));
    std::memcpy(newStrip->strip, head->strip, head->stripLen * 2);
    newStrip->stripLen = head->stripLen;
    TriStripListEntry* remaining = head->next;
    EngineFree(head->strip);
    head->strip = nullptr;
    FreeListFree(MeshGlobals().triStripListEntryFreeList, head);
    while (remaining) {
        const uint32 len = newStrip->stripLen;
        TriStripListEntry* temp = nullptr;
        uint32 offset = 0;
        for (TriStripListEntry* entry = remaining; entry;
             entry = entry->next) {
            if (entry->strip[0] == newStrip->strip[len - 1]) {
                temp = entry;
                offset = 0;
                if (maintainWinding && (len & 1)) {
                    newStrip->strip[len] = newStrip->strip[len - 1];
                    offset = 1;
                }
                break;
            }
        }
        if (!temp) {
            for (TriStripListEntry* entry = remaining; entry;
                 entry = entry->next) {
                if (entry->strip[0] == newStrip->strip[len - 2]) {
                    temp = entry;
                    newStrip->strip[len] = newStrip->strip[len - 2];
                    offset = 1;
                    if (maintainWinding && !(len & 1)) {
                        newStrip->strip[len + 1] = temp->strip[0];
                        offset = 2;
                    }
                    break;
                }
            }
        }
        if (!temp) {
            temp = remaining;
            newStrip->strip[len] = newStrip->strip[len - 1];
            newStrip->strip[len + 1] = temp->strip[0];
            offset = 2;
            if (maintainWinding && (len & 1)) {
                newStrip->strip[len + 2] = temp->strip[0];
                offset = 3;
            }
        }
        newStrip->stripLen += offset;
        std::memcpy(newStrip->strip + newStrip->stripLen, temp->strip,
                    temp->stripLen * 2);
        newStrip->stripLen += temp->stripLen;
        EngineFree(temp->strip);
        temp->strip = nullptr;
        if (remaining == temp) {
            remaining = temp->next;
        } else {
            TriStripListEntry* prev = remaining;
            while (prev->next != temp)
                prev = prev->next;
            prev->next = temp->next;
        }
        FreeListFree(MeshGlobals().triStripListEntryFreeList, temp);
    }
    stripList->head = newStrip;
    newStrip->next = nullptr;
    return 1;
}

// --- TriStripStripTris / exhaustive -------------------------------

namespace {

struct StripBuild {
    TriBinEntry** binEntryArray;
    MeshOpFreeLists freeLists;
    Edge* edgelist;
    TriBinList binListArray[4];
    TriStripListEntry* buildStrip;
    TriStripListEntry* revBuildStrip;
    TriStripList stripList;
};

void StripBuildInit(StripBuild& build, uint32 numTris,
                    RpBuildMeshTriangle* triList) {
    build.edgelist = nullptr;
    for (auto& list : build.binListArray)
        list.head = nullptr;
    build.stripList.head = nullptr;
    build.binEntryArray = TriStripBinEntryArrayCreate(
        numTris, &build.freeLists, &build.edgelist, triList);
    for (uint32 i = 0; i < numTris; i++)
        BinListInsert(build.binListArray, build.binEntryArray[i]);
    auto makeStrip = [numTris]() {
        auto* entry = static_cast<TriStripListEntry*>(
            FreeListAlloc(MeshGlobals().triStripListEntryFreeList));
        entry->stripLen = 0;
        entry->stripSize = 2 * numTris + 2;
        // Quirk (TERAMATI): buffer over-allocated 2x.
        entry->strip = static_cast<uint16*>(
            EngineMalloc(entry->stripSize * 4));
        return entry;
    };
    build.buildStrip = makeStrip();
    build.revBuildStrip = makeStrip();
}

void StripBuildDestroy(StripBuild& build, uint32 numTris) {
    EngineFree(build.revBuildStrip->strip);
    build.revBuildStrip->strip = nullptr;
    FreeListFree(MeshGlobals().triStripListEntryFreeList,
                 build.revBuildStrip);
    EngineFree(build.buildStrip->strip);
    build.buildStrip->strip = nullptr;
    FreeListFree(MeshGlobals().triStripListEntryFreeList,
                 build.buildStrip);
    TriStripBinEntryArrayDestroy(numTris, &build.freeLists,
                                 &build.edgelist,
                                 build.binEntryArray);
}

void FreeStripEntry(TriStripListEntry* entry) {
    EngineFree(entry->strip);
    entry->strip = nullptr;
    FreeListFree(MeshGlobals().triStripListEntryFreeList, entry);
}

// One trial/commit strip build. Returns triangles consumed.
uint32 BuildStripAttempt(StripBuild& build, uint32 numTris,
                         RpBuildMeshTriangle* triList,
                         TriBinEntry* tri, uint32 offset,
                         int32 currentAttempt, bool& combined) {
    for (uint32 i = 0; i < numTris; i++)
        build.binEntryArray[i]->used2 =
            build.binEntryArray[i]->used;
    TriStripListEntry* strip = build.buildStrip;
    for (int32 i = 0; i < 3; i++)
        strip->strip[i] =
            triList[tri->tri].vertIndex[(offset + i) % 3];
    strip->stripLen = 3;
    TriStripMarkTriUsed(tri, build.binListArray, currentAttempt);
    const uint32 forward = TriStripFollow(
        strip, tri->edge[(offset + 1) % 3], build.binListArray,
        triList, currentAttempt);
    Edge* reverseEdge = tri->edge[offset % 3];
    combined = EdgeAsymmetric(reverseEdge, currentAttempt);
    uint32 reverse = 0;
    if (combined) {
        TriStripListEntry* rev = build.revBuildStrip;
        rev->strip[0] = strip->strip[1];
        rev->strip[1] = strip->strip[0];
        rev->stripLen = 2;
        reverse = TriStripFollow(rev, reverseEdge,
                                 build.binListArray, triList,
                                 currentAttempt);
        if (rev->stripLen & 1) {
            rev->strip[rev->stripLen] = rev->strip[rev->stripLen - 2];
            rev->stripLen++;
        }
    }
    return 1 + forward + reverse;
}

void CommitStrip(StripBuild& build, bool combined) {
    auto* entry = static_cast<TriStripListEntry*>(
        FreeListAlloc(MeshGlobals().triStripListEntryFreeList));
    entry->next = build.stripList.head;
    build.stripList.head = entry;
    TriStripListEntry* strip = build.buildStrip;
    if (combined) {
        TriStripListEntry* rev = build.revBuildStrip;
        const uint32 size = strip->stripLen + rev->stripLen - 2;
        entry->stripLen = 0;
        entry->stripSize = size;
        entry->strip =
            static_cast<uint16*>(EngineMalloc(size * 4));
        while (rev->stripLen > 2)
            entry->strip[entry->stripLen++] =
                rev->strip[--rev->stripLen];
        std::memcpy(entry->strip + entry->stripLen, strip->strip,
                    strip->stripLen * 4);
        entry->stripLen = entry->stripSize;
    } else {
        entry->stripSize = strip->stripLen;
        entry->stripLen = strip->stripLen;
        entry->strip = static_cast<uint16*>(
            EngineMalloc(strip->stripLen * 4));
        std::memcpy(entry->strip, strip->strip, strip->stripLen * 4);
    }
}

uint32 UnusedNeighbours(Edge* edge) {
    uint32 count = 0;
    if (edge->tri1 && !edge->tri1->used)
        count++;
    if (edge->tri2 && !edge->tri2->used)
        count++;
    return count;
}

// TriStripStripTris (inlined).
TriStripList TriStripStripTris(uint32 numTris,
                               RpBuildMeshTriangle* triList,
                               RwBool preprocess) {
    StripBuild build;
    StripBuildInit(build, numTris, triList);
    uint32 trisUsed = 0;
    while (trisUsed < numTris) {
        if (build.binListArray[0].head) {
            TriBinEntry* tri = build.binListArray[0].head;
            auto* entry = static_cast<TriStripListEntry*>(
                FreeListAlloc(
                    MeshGlobals().triStripListEntryFreeList));
            entry->stripLen = 3;
            entry->stripSize = 3;
            entry->next = build.stripList.head;
            build.stripList.head = entry;
            entry->strip =
                static_cast<uint16*>(EngineMalloc(12));
            entry->strip[0] = triList[tri->tri].vertIndex[0];
            entry->strip[1] = triList[tri->tri].vertIndex[1];
            entry->strip[2] = triList[tri->tri].vertIndex[2];
            tri->used = 1;
            tri->used2 = 1;
            build.binListArray[0].head = tri->next;
            if (build.binListArray[0].head)
                build.binListArray[0].head->prev = nullptr;
            trisUsed++;
            continue;
        }
        TriBinEntry* tri = nullptr;
        for (int32 i = 1; i < 4 && !tri; i++)
            tri = build.binListArray[i].head;
        const uint32 e0 = UnusedNeighbours(tri->edge[0]);
        const uint32 e1 = UnusedNeighbours(tri->edge[1]);
        const uint32 e2 = UnusedNeighbours(tri->edge[2]);
        uint32 startOffset;
        if (e2 == 2 && e1 > 1)
            startOffset = 1;
        else if (e0 == 2 && e2 > 1)
            startOffset = 2;
        else if (e1 == 2 && e0 > 1)
            startOffset = 0;
        else if (e0 > e1)
            startOffset = e0 > e2 ? 2 : 1;
        else
            startOffset = e1 <= e2 ? 1 : 0;
        uint32 bestSize = 0;
        uint32 bestOffset = startOffset;
        bool combined = false;
        uint32 used = 0;
        const int32 firstAttempt = preprocess ? 0 : 3;
        for (int32 attempt = firstAttempt; attempt <= 3; attempt++) {
            const uint32 offset =
                attempt == 3 ? bestOffset
                             : (startOffset + attempt) % 3;
            used = BuildStripAttempt(build, numTris, triList, tri,
                                     offset, attempt + 1, combined);
            if (used > bestSize) {
                bestSize = used;
                bestOffset = offset;
            }
        }
        CommitStrip(build, combined);
        trisUsed += used;
    }
    StripBuildDestroy(build, numTris);
    return build.stripList;
}

// TriStripStripTrisExhaustive (inlined).
TriStripList TriStripStripTrisExhaustive(
    uint32 numTris, RpBuildMeshTriangle* triList) {
    StripBuild build;
    StripBuildInit(build, numTris, triList);
    uint32 trisUsed = 0;
    while (trisUsed < numTris) {
        if (build.binListArray[0].head) {
            TriBinEntry* tri = build.binListArray[0].head;
            auto* entry = static_cast<TriStripListEntry*>(
                FreeListAlloc(
                    MeshGlobals().triStripListEntryFreeList));
            entry->stripLen = 3;
            entry->stripSize = 3;
            entry->next = build.stripList.head;
            build.stripList.head = entry;
            entry->strip =
                static_cast<uint16*>(EngineMalloc(12));
            entry->strip[0] = triList[tri->tri].vertIndex[0];
            entry->strip[1] = triList[tri->tri].vertIndex[1];
            entry->strip[2] = triList[tri->tri].vertIndex[2];
            tri->used = 1;
            build.binListArray[0].head = tri->next;
            if (build.binListArray[0].head)
                build.binListArray[0].head->prev = nullptr;
            trisUsed++;
            continue;
        }
        int32 bestLength = INT32_MIN;
        TriBinEntry* bestTri = nullptr;
        uint32 bestOffset = 0;
        for (int32 bin = 1; bin < 4; bin++) {
            for (TriBinEntry* tri = build.binListArray[bin].head; tri;
                 tri = tri->next) {
                for (uint32 j = 1; j <= 3; j++) {
                    if (!EdgeAsymmetric(tri->edge[j % 3], 1))
                        continue;
                    const uint32 offset = j - 1;
                    for (uint32 i = 0; i < numTris; i++)
                        build.binEntryArray[i]->used2 =
                            build.binEntryArray[i]->used;
                    TriStripListEntry* strip = build.buildStrip;
                    for (int32 k = 0; k < 3; k++)
                        strip->strip[k] = triList[tri->tri]
                                              .vertIndex[(offset + k) %
                                                         3];
                    strip->stripLen = 3;
                    tri->used2 = 1;
                    const uint32 added = TriStripFollow(
                        strip, tri->edge[(offset + 1) % 3],
                        build.binListArray, triList, 1);
                    const int32 length =
                        2 * static_cast<int32>(added + 1) -
                        static_cast<int32>(strip->stripLen);
                    if (length > bestLength) {
                        bestLength = length;
                        bestTri = tri;
                        bestOffset = offset;
                    }
                }
            }
        }
        bool combined = false;
        const uint32 used = BuildStripAttempt(
            build, numTris, triList, bestTri, bestOffset, 4,
            combined);
        CommitStrip(build, combined);
        trisUsed += used;
    }
    StripBuildDestroy(build, numTris);
    return build.stripList;
}

// OutMeshInfo (bameshop.cpp, size 0x20, DWARF; last field
// untouched by this TU).
struct OutMeshInfo {
    TriStripList stripList;   // 0x00
    uint32 numTriangles;      // 0x08
    uint32 pad0C;             // 0x0C
    RpMaterial* material;     // 0x10
    void* pad18;              // 0x18
};
VALIDATE_SIZE(OutMeshInfo, 0x20);
VALIDATE_OFFSET(OutMeshInfo, material, 0x10);

RpMeshHeader* GenerateCommon(RpBuildMesh* mesh, RwBool preprocess,
                             RwBool maintainWinding, bool exhaustive) {
    const uint32 numTriangles = mesh->numTriangles;
    uint32 numMaterials;
    RpBuildMeshTriangle** triangles =
        SortedTriangles(mesh, numMaterials);
    if (!triangles)
        return nullptr;
    auto** outMeshes = static_cast<RpMesh**>(
        EngineMalloc(numMaterials * sizeof(void*)));
    auto* outMeshInfo = static_cast<OutMeshInfo*>(
        EngineMalloc(numMaterials * sizeof(OutMeshInfo)));
    outMeshInfo[0].stripList.head = nullptr;
    outMeshInfo[0].numTriangles = 0;
    outMeshInfo[0].material = triangles[0]->material;
    uint32 infoCount = 1;
    for (uint32 i = 1; i < numTriangles; i++) {
        if (triangles[i]->material == triangles[i - 1]->material)
            continue;
        outMeshInfo[infoCount].stripList.head = nullptr;
        outMeshInfo[infoCount].numTriangles = i;
        outMeshInfo[infoCount].material = triangles[i]->material;
        outMeshInfo[infoCount - 1].numTriangles =
            i - outMeshInfo[infoCount - 1].numTriangles;
        infoCount++;
    }
    outMeshInfo[infoCount - 1].numTriangles =
        numTriangles - outMeshInfo[infoCount - 1].numTriangles;
    MeshGlobals().triStripListEntryFreeList = RwFreeListCreate(
        0x18, static_cast<int32>(numTriangles / 10 + 5), 4);
    uint32 outMeshCount = 0;
    RpBuildMeshTriangle** cursor = triangles;
    for (uint32 i = 0; i < numMaterials; i++) {
        const uint32 count = outMeshInfo[i].numTriangles;
        auto* triList = static_cast<RpBuildMeshTriangle*>(
            EngineMalloc(count * sizeof(RpBuildMeshTriangle)));
        for (uint32 j = 0; j < count; j++)
            triList[j] = **cursor++;
        TriStripList stripList =
            exhaustive
                ? TriStripStripTrisExhaustive(count, triList)
                : TriStripStripTris(count, triList, preprocess);
        TriStripJoin(&stripList, maintainWinding);
        for (TriStripListEntry* entry = stripList.head; entry;
             entry = entry->next) {
            auto* outMesh = static_cast<RpMesh*>(EngineMalloc(
                sizeof(RpMesh) + entry->stripLen * 2));
            outMesh->indices =
                reinterpret_cast<uint16*>(outMesh + 1);
            outMesh->numIndices = entry->stripLen;
            outMesh->material = outMeshInfo[i].material;
            std::memcpy(outMesh->indices, entry->strip,
                        entry->stripLen * 2);
            // Quirk (TERAMATI): index truncated to 16 bits.
            outMeshes[outMeshCount & 0xFFFF] = outMesh;
            outMeshCount++;
        }
        while (stripList.head) {
            TriStripListEntry* entry = stripList.head;
            stripList.head = entry->next;
            FreeStripEntry(entry);
        }
        EngineFree(triList);
    }
    RwFreeListDestroy(MeshGlobals().triStripListEntryFreeList);
    MeshGlobals().triStripListEntryFreeList = nullptr;
    const uint32 meshCount16 = outMeshCount & 0xFFFF;
    uint32 meshSize = 0x18;
    uint32 totalIndices = 0;
    for (uint32 i = 0; i < meshCount16; i++) {
        meshSize += 0x20 + outMeshes[i]->numIndices * 2;
        totalIndices += outMeshes[i]->numIndices;
    }
    RpMeshHeader* result = _rpMeshHeaderCreate(meshSize);
    result->flags = 1;
    result->numMeshes = static_cast<uint16>(outMeshCount);
    result->serialNum =
        static_cast<uint16>(MeshGlobals().nextSerialNum++);
    result->totalIndicesInMesh = totalIndices;
    result->firstMeshOffset = 0;
    RpMesh* meshEl = reinterpret_cast<RpMesh*>(result + 1);
    uint16* indices = reinterpret_cast<uint16*>(
        reinterpret_cast<char*>(meshEl) + meshCount16 * 0x20);
    for (uint32 i = 0; i < meshCount16; i++, meshEl++) {
        meshEl->indices = indices;
        meshEl->numIndices = outMeshes[i]->numIndices;
        meshEl->material = outMeshes[i]->material;
        std::memcpy(indices, outMeshes[i]->indices,
                    meshEl->numIndices * 2);
        indices += meshEl->numIndices;
        // Batch48: free the outMesh allocation itself, not
        // its interior indices lane (outMesh + 1). Orig
        // TriStripMeshGenerate 0x2C135C loads outMeshes[i]
        // into x0 before the engine-free call (TERAMATI
        // disasm); freeing indices aborted every
        // GenerateCommon entry (wave15 world_06..11,
        // handy TS via RpGeometryUnlock -> _rpMeshOptimise).
        EngineFree(outMeshes[i]);
        outMeshes[i] = nullptr;
    }
    EngineFree(triangles);
    EngineFree(outMeshes);
    EngineFree(outMeshInfo);
    return result;
}

} // namespace

static __attribute__((used, noinline)) RpMeshHeader* TriStripMeshGenerate(RpBuildMesh* mesh,
                                          RwBool preprocess,
                                          RwBool maintainWinding) {
    return GenerateCommon(mesh, preprocess, maintainWinding, false);
}

static __attribute__((used, noinline)) RpMeshHeader* BuildMeshGenerateExhaustiveTriStrip(
    RpBuildMesh* mesh, void* data, int32 /*maintainWinding*/) {
    // Quirk (TERAMATI): maintainWinding is read from data.
    const RwBool maintainWinding =
        static_cast<RwBool>(reinterpret_cast<uintptr_t>(data));
    return GenerateCommon(mesh, 0, maintainWinding, true);
}
