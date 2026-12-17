// RwGeometry.cpp — see RwGeometry.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/bageomet.cpp in the locked
// target (0x2BC29C..0x2BD900). Status: reversed, NOT verified.

#include "RwGeometry.h"

#include <cstring>

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358

RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn,
                            int32 numPoints,
                            const RwMatrixTag* matrix);
RwV3d* RwV3dTransformVectors(RwV3d* vectorsOut,
                             const RwV3d* vectorsIn,
                             int32 numVectors,
                             const RwMatrixTag* matrix);
RwV3d* _rwV3dNormalize(RwV3d* out, const RwV3d* in);
RwBBox* RwBBoxCalculate(RwBBox* bbox, const RwV3d* verts,
                        int32 numVerts);
float _rwSqrt(float num);
void RwResourcesFreeResEntry(RwResEntry* entry);
void emu_ArraysDelete(unsigned long long arrays); // 'y' in original
RpBuildMesh* _rpBuildMeshCreate(uint32 numTriangles);
RpMaterial* _rpMaterialListGetMaterial(
    const RpMaterialList* matList, int32 matIndex);
RpBuildMesh* _rpBuildMeshAddTriangle(RpBuildMesh* buildMesh,
                                     RpMaterial* material,
                                     int32 vert1, int32 vert2,
                                     int32 vert3);
RpMeshHeader* _rpMeshOptimise(RpBuildMesh* buildMesh, uint32 flags);
RwBool _rpBuildMeshDestroy(RpBuildMesh* buildMesh);
RwBool _rpMeshDestroy(RpMeshHeader* mesh);
RpMaterialList* _rpMaterialListInitialize(RpMaterialList* matList);
void _rpMaterialListDeinitialize(RpMaterialList* matList);
int32 _rpMaterialListFindMaterialIndex(
    const RpMaterialList* matList, const RpMaterial* material);
int32 _rpMaterialListAppendMaterial(RpMaterialList* matList,
                                    RpMaterial* material);
RpMeshHeader* _rpMeshHeaderForAllMeshes(RpMeshHeader* mesh,
                                        RpMeshCallBack callBack,
                                        void* data);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32 size, uint32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB,
                                 RwPluginObjectCopy copyCB);
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void* object);
int32 _rpMaterialListStreamGetSize(const RpMaterialList* matList);
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream* stream);
RpMaterialList* _rpMaterialListStreamRead(RwStream* stream,
                                          RpMaterialList* matList);
void _rpMaterialSetDefaultSurfaceProperties(
    const RwSurfaceProperties* surfaceProps);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes);
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 numBytes);
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);

// --- module state (TERAMATI addresses/initial values) ---
namespace {
struct PluginRegistryStorage { // RwPluginRegistry, size 0x20
    int32 sizeOfStruct;
    int32 origSizeOfStruct;
    int32 maxSizeOfStruct;
    int32 staticAlloc;
    void* firstRegEntry;
    void* lastRegEntry;
};
VALIDATE_SIZE(PluginRegistryStorage, 0x20);
struct RwModuleInfo { // split into .0/.1 in the binary
    int32 globalsOffset;
    int32 numInstances;
};
struct BBoxStorage { // RwBBox, size 0x18
    RwV3d sup; // 0x00
    RwV3d inf; // 0x0C
};
VALIDATE_SIZE(BBoxStorage, 0x18);
VALIDATE_OFFSET(BBoxStorage, inf, 0xC);
} // namespace
static PluginRegistryStorage geometryTKList = {0xA8, 0xA8, 0, 0,
                                               nullptr, nullptr};
static RwModuleInfo geometryModule;

static RwPluginRegistry* GeometryRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&geometryTKList);
}
static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void* (*)(void* mem); // return value observable
using ReallocFn = void* (*)(void* mem, uint64 size);
static void* EngineMalloc(uint64 size) {
    return EngineFn<MallocFn>(0x248)(size);
}
static void* EngineFree(void* mem) {
    return EngineFn<FreeFn>(0x250)(mem);
}
static void* EngineRealloc(void* mem, uint64 size) {
    return EngineFn<ReallocFn>(0x258)(mem, size);
}

static RpMaterialList* MatList(RpGeometry* geometry) {
    return reinterpret_cast<RpMaterialList*>(
        reinterpret_cast<char*>(geometry) + 0x28);
}
static const RpMaterialList* MatList(const RpGeometry* geometry) {
    return reinterpret_cast<const RpMaterialList*>(
        reinterpret_cast<const char*>(geometry) + 0x28);
}
static void SetError(int32 code) {
    int32 error[2] = {0, code}; // RwError {pluginID, errorCode}
    RwErrorSet(reinterpret_cast<RwError*>(error));
}
// Inlined geometry struct-size computation (TERAMATI in
// StreamGetSize/StreamWrite): native geometries report 0x28,
// empty ones 0x10, otherwise the chunk-info/prelit/texcoord/
// triangle payload.
static int32 GeometryStructSize(const RpGeometry* geometry) {
    if (geometry->flags & 0x1000000u)
        return 0x28;
    if (!geometry->numVertices)
        return 0x10;
    int32 size = 0x10;
    if (geometry->flags & 0x8u)
        size += geometry->numVertices * 4;
    size += (geometry->numTexCoordSets * geometry->numVertices +
             geometry->numTriangles) *
            8;
    return size;
}
// Inlined morph-target fixup (TERAMATI disasm AddMorphTargets
// 0x2BC9E4 / RemoveMorphTarget 0x2BCBB4): SEMUA entry
// [0, numMorphTargets) get verts/normals recomputed into the
// trailing data block (loop counter starts at 1, target index
// counter-1, exit when counter == numMorphTargets -- the last
// entry IS fixed; transkripsi lama off-by-one melewatkannya,
// r9 geometry/clump stream read crash di verts garbage).
// AddMorphTargets skips the pointer assignment for native
// geometries, Remove does not check the native flag at all.
static void FixupMorphTargets(RpGeometry* geometry, bool checkNative) {
    char* data = reinterpret_cast<char*>(geometry->morphTarget) +
                 geometry->numMorphTargets * 0x28;
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        RpMorphTarget* target = &geometry->morphTarget[i];
        target->verts = nullptr;
        target->normals = nullptr;
        if (checkNative && (geometry->flags & 0x1000000u))
            continue;
        if (!geometry->numVertices)
            continue;
        target->verts = reinterpret_cast<RwV3d*>(data);
        data += geometry->numVertices * 12;
        if (geometry->flags & 0x10u) {
            target->normals = reinterpret_cast<RwV3d*>(data);
            data += geometry->numVertices * 12;
        }
    }
}

// --- bageomet.cpp ---------------------------------------------------
void* _rpGeometryOpen(void* instance, int32, int32) { // 0x2BC29C
    geometryModule.numInstances++;
    return instance;
}

void* _rpGeometryClose(void* instance, int32, int32) { // 0x2BC2B0
    geometryModule.numInstances--;
    return instance;
}

void* _rpGeometryGetTKListFirstRegEntry() { // 0x2BC2C4
    return geometryTKList.firstRegEntry;
}

RpGeometry* RpGeometryTransform(RpGeometry* geometry, // 0x2BC2D4
                                const RwMatrixTag* matrix) {
    // Stored before the null check (quirk): a null geometry
    // faults here, exactly as in the original.
    geometry->lockedSinceLastInst =
        static_cast<uint16>(geometry->lockedSinceLastInst | 0x6);
    if (!geometry)
        return nullptr;
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        RpMorphTarget* target = &geometry->morphTarget[i];
        RwV3dTransformPoints(target->verts, target->verts,
                             geometry->numVertices, matrix);
        if (target->normals) {
            RwV3dTransformVectors(target->normals, target->normals,
                                  geometry->numVertices, matrix);
            for (int32 j = 0; j < geometry->numVertices; j++)
                _rwV3dNormalize(&target->normals[j],
                                &target->normals[j]);
        }
        RpMorphTargetCalcBoundingSphere(target,
                                        &target->boundingSphere);
    }
    if (RpGeometryUnlock(geometry))
        return geometry;
    RpGeometryDestroy(geometry);
    return nullptr;
}

RpGeometry* RpGeometryLock(RpGeometry* geometry, // 0x2BC3C0
                           int32 lockMode) {
    geometry->lockedSinceLastInst = static_cast<uint16>(
        geometry->lockedSinceLastInst | lockMode);
    if ((lockMode & 0x1) && geometry->mesh) {
        _rpMeshDestroy(
            static_cast<RpMeshHeader*>(geometry->mesh));
        geometry->mesh = nullptr;
    }
    return geometry;
}

const RpMorphTarget* RpMorphTargetCalcBoundingSphere( // 0x2BC400
    const RpMorphTarget* morphTarget, RwSphere* boundingSphere) {
    BBoxStorage bbox;
    RwBBoxCalculate(reinterpret_cast<RwBBox*>(&bbox),
                    morphTarget->verts,
                    morphTarget->parentGeom->numVertices);
    RwV3d center = {(bbox.inf.x + bbox.sup.x) * 0.5f,
                    (bbox.inf.y + bbox.sup.y) * 0.5f,
                    (bbox.inf.z + bbox.sup.z) * 0.5f};
    float maxDistSq = 0.0f;
    for (int32 i = 0; i < morphTarget->parentGeom->numVertices;
         i++) {
        const RwV3d& vert = morphTarget->verts[i];
        float dx = vert.x - center.x;
        float dy = vert.y - center.y;
        float dz = vert.z - center.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > maxDistSq)
            maxDistSq = distSq;
    }
    float radius = maxDistSq;
    if (!(maxDistSq <= 0.0f))
        radius = _rwSqrt(maxDistSq);
    boundingSphere->center = center;
    boundingSphere->radius = radius * 1.001f;
    return morphTarget;
}

RpGeometry* RpGeometryUnlock(RpGeometry* geometry) { // 0x2BC590
    if (geometry->mesh)
        return geometry;
    RpBuildMesh* buildMesh =
        _rpBuildMeshCreate(geometry->numTriangles);
    if (!buildMesh)
        return nullptr;
    for (int32 i = 0; i < geometry->numTriangles; i++) {
        const RpTriangle& triangle = geometry->triangles[i];
        RpMaterial* material =
            triangle.matIndex == -1
                ? nullptr
                : _rpMaterialListGetMaterial(MatList(geometry),
                                             triangle.matIndex);
        _rpBuildMeshAddTriangle(buildMesh, material,
                                triangle.vertIndex[0],
                                triangle.vertIndex[1],
                                triangle.vertIndex[2]);
    }
    RpMeshHeader* mesh =
        _rpMeshOptimise(buildMesh, geometry->flags & 0x1u);
    if (!mesh) {
        _rpBuildMeshDestroy(buildMesh);
        return nullptr;
    }
    geometry->mesh = mesh;
    return geometry;
}

RwBool RpGeometryDestroy(RpGeometry* geometry) { // 0x2BC668
    int16 refCount = static_cast<int16>(geometry->refCount - 1);
    geometry->refCount = static_cast<int16>(refCount);
    if (refCount > 0)
        return 1;
    if (geometry->repEntry)
        RwResourcesFreeResEntry(
            static_cast<RwResEntry*>(geometry->repEntry));
    geometry->lockedSinceLastInst =
        static_cast<uint16>(geometry->lockedSinceLastInst | 0xFFF);
    geometry->refCount =
        static_cast<int16>(geometry->refCount + 1);
    if (geometry->mesh) {
        _rpMeshDestroy(
            static_cast<RpMeshHeader*>(geometry->mesh));
        geometry->mesh = nullptr;
    }
    _rwPluginRegistryDeInitObject(GeometryRegistry(), geometry);
    if (geometry->morphTarget) {
        EngineFree(geometry->morphTarget);
        geometry->morphTarget = nullptr;
    }
    _rpMaterialListDeinitialize(MatList(geometry));
    if (geometry->vertexBuffer) {
        emu_ArraysDelete(reinterpret_cast<uint64>(
            geometry->vertexBuffer));
        geometry->vertexBuffer = nullptr;
    }
    geometry->refCount =
        static_cast<int16>(geometry->refCount - 1);
    // The engine free's return value is passed through (quirk).
    return static_cast<RwBool>(
        reinterpret_cast<uint64>(EngineFree(geometry)));
}

RpGeometry* RpGeometryCreateSpace(float radius) { // 0x2BC740
    RpGeometry* geometry = RpGeometryCreate(0, 0, 0);
    if (geometry) {
        RwSphere& sphere =
            geometry->morphTarget->boundingSphere;
        sphere.center = {0.0f, 0.0f, 0.0f};
        sphere.radius = radius;
    }
    // Unlock is called even when Create failed (quirk).
    if (RpGeometryUnlock(geometry))
        return geometry;
    RpGeometryDestroy(geometry);
    return nullptr;
}

RpGeometry* RpGeometryCreate(int32 numVertices, // 0x2BC7A8
                             int32 numTriangles, uint32 format) {
    if ((static_cast<uint32>(numVertices) >> 16) ||
        numTriangles < 0) {
        if (numVertices >= 0x10000)
            SetError(_rwerror(6));
        return nullptr;
    }
    int32 numTexCoordSets;
    if (format & 0xFF0000u)
        numTexCoordSets =
            static_cast<int32>((format & 0xFF0000u) >> 16);
    else if (format & 0x80u)
        numTexCoordSets = 2;
    else
        numTexCoordSets = static_cast<int32>((format >> 2) & 0x1u);
    uint32 texCoordFlag = numTexCoordSets == 1
                              ? 0x4u
                              : (numTexCoordSets ? 0x80u : 0x0u);
    int32 size = geometryTKList.sizeOfStruct;
    if (!(format & 0x1000000u)) {
        if (format & 0x8u)
            size += numVertices * 4;
        if (numTexCoordSets)
            size += numVertices * numTexCoordSets * 8;
        size += numTriangles * 8;
    }
    RpGeometry* geometry =
        static_cast<RpGeometry*>(EngineMalloc(size));
    if (!geometry)
        return nullptr;
    if (!_rpMaterialListInitialize(MatList(geometry)))
        return nullptr; // block leaked (quirk)
    std::memset(reinterpret_cast<char*>(geometry) + 0x38, 0, 0x50);
    geometry->repEntry = nullptr;
    geometry->morphTarget = nullptr;
    geometry->object.parent = nullptr;
    geometry->mesh = nullptr;
    geometry->numMorphTargets = 0;
    geometry->numTexCoordSets = numTexCoordSets;
    *reinterpret_cast<uint32*>(&geometry->object) = 8;
    geometry->lockedSinceLastInst = 0;
    geometry->refCount = 1;
    geometry->vertexBuffer = nullptr;
    geometry->flags = (format & 0x0F000F7Bu) | texCoordFlag;
    geometry->numTriangles = numTriangles;
    geometry->numVertices = numVertices;
    if (!(format & 0x1000000u)) {
        char* ptr = reinterpret_cast<char*>(geometry) +
                    geometryTKList.sizeOfStruct;
        if (numVertices && (format & 0x8u)) {
            geometry->preLitLum =
                reinterpret_cast<RwRGBA*>(ptr);
            ptr += numVertices * 4;
        }
        if (numVertices && numTexCoordSets) {
            for (int32 i = 0; i < numTexCoordSets; i++) {
                geometry->texCoords[i] =
                    reinterpret_cast<RwTexCoords*>(ptr);
                ptr += numVertices * 8;
            }
        }
        if (numTriangles) {
            geometry->triangles =
                reinterpret_cast<RpTriangle*>(ptr);
            for (int32 i = 0; i < numTriangles; i++)
                geometry->triangles[i].matIndex = -1;
        }
    }
    if (RpGeometryAddMorphTargets(geometry, 1) < 0) {
        _rpMaterialListDeinitialize(MatList(geometry));
        EngineFree(geometry);
        return nullptr;
    }
    _rwPluginRegistryInitObject(GeometryRegistry(), geometry);
    return geometry;
}

int32 RpGeometryAddMorphTargets(RpGeometry* geometry, // 0x2BC9E4
                                int32 numToAdd) {
    int32 entrySize;
    if (geometry->flags & 0x1000000u) {
        entrySize = 0x28;
    } else {
        entrySize = 0x28 + geometry->numVertices * 12;
        if (geometry->flags & 0x10u)
            entrySize += geometry->numVertices * 12;
    }
    int32 oldCount = geometry->numMorphTargets;
    int32 size = (oldCount + numToAdd) * entrySize;
    RpMorphTarget* morphTarget;
    if (geometry->morphTarget) {
        morphTarget = static_cast<RpMorphTarget*>(
            EngineRealloc(geometry->morphTarget, size));
        if (!morphTarget) {
            SetError(_rwerror(static_cast<int32>(0x80000013u),
                              size));
            return -1;
        }
        // Shift the trailing vertex/normal data past the new
        // headers (byte copy backwards in the original).
        int32 dataSize = oldCount * (entrySize - 0x28);
        if (dataSize) {
            char* block = reinterpret_cast<char*>(morphTarget);
            std::memmove(block + numToAdd * 0x28 +
                             oldCount * 0x28,
                         block + oldCount * 0x28, dataSize);
        }
    } else {
        morphTarget =
            static_cast<RpMorphTarget*>(EngineMalloc(size));
        if (!morphTarget) {
            SetError(_rwerror(static_cast<int32>(0x80000013u),
                              size));
            return -1;
        }
    }
    geometry->morphTarget = morphTarget;
    geometry->numMorphTargets = oldCount + numToAdd;
    FixupMorphTargets(geometry, true);
    for (int32 i = oldCount; i < geometry->numMorphTargets; i++) {
        morphTarget[i].parentGeom = geometry;
        std::memset(&morphTarget[i].boundingSphere, 0,
                    sizeof(RwSphere));
    }
    return oldCount;
}

int32 RpGeometryAddMorphTarget(RpGeometry* geometry) { // 0x2BCBAC
    return RpGeometryAddMorphTargets(geometry, 1);
}

RpGeometry* RpGeometryRemoveMorphTarget( // 0x2BCBB4
    RpGeometry* geometry, int32 morphTarget) {
    // No native-flag check here, unlike AddMorphTargets.
    int32 entrySize = 0x28 + geometry->numVertices * 12;
    if (geometry->flags & 0x10u)
        entrySize += geometry->numVertices * 12;
    int32 size = (geometry->numMorphTargets - 1) * entrySize;
    RpMorphTarget* newBlock =
        static_cast<RpMorphTarget*>(EngineMalloc(size));
    if (!newBlock) {
        SetError(
            _rwerror(static_cast<int32>(0x80000013u), size));
        return nullptr;
    }
    int32 kept = 0;
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        if (i == morphTarget)
            continue;
        newBlock[kept++] = geometry->morphTarget[i];
    }
    if (geometry->numMorphTargets >= 1) {
        int32 chunkSize = (entrySize & ~3) - 0x28;
        char* dst = reinterpret_cast<char*>(newBlock) +
                    kept * 0x28;
        char* src = reinterpret_cast<char*>(
                        geometry->morphTarget) +
                    geometry->numMorphTargets * 0x28;
        for (int32 i = 0; i < geometry->numMorphTargets; i++) {
            if (i != morphTarget) {
                std::memcpy(dst, src, chunkSize);
                dst += chunkSize;
            }
            src += chunkSize;
        }
    }
    EngineFree(geometry->morphTarget);
    geometry->morphTarget = newBlock;
    geometry->numMorphTargets--;
    FixupMorphTargets(geometry, false);
    return geometry;
}

void RpGeometryTriangleSetVertexIndices( // 0x2BCDB8
    const RpGeometry*, RpTriangle* triangle, uint16 vert1,
    uint16 vert2, uint16 vert3) {
    triangle->vertIndex[0] = vert1;
    triangle->vertIndex[1] = vert2;
    triangle->vertIndex[2] = vert3;
}

RpGeometry* RpGeometryTriangleSetMaterial( // 0x2BCDC8
    RpGeometry* geometry, RpTriangle* triangle,
    RpMaterial* material) {
    if (!material) {
        triangle->matIndex = -1;
        return geometry;
    }
    int32 matIndex = _rpMaterialListFindMaterialIndex(
        MatList(geometry), material);
    if (matIndex < 0) {
        matIndex = _rpMaterialListAppendMaterial(
            MatList(geometry), material);
        if (matIndex < 0)
            return nullptr; // matIndex left untouched
    }
    triangle->matIndex = static_cast<int16>(matIndex);
    return geometry;
}

void RpGeometryTriangleGetVertexIndices( // 0x2BCE30
    const RpGeometry*, const RpTriangle* triangle, uint16* vert1,
    uint16* vert2, uint16* vert3) {
    if (vert1)
        *vert1 = triangle->vertIndex[0];
    if (vert2)
        *vert2 = triangle->vertIndex[1];
    if (vert3)
        *vert3 = triangle->vertIndex[2];
}

RpMaterial* RpGeometryTriangleGetMaterial( // 0x2BCE58
    const RpGeometry* geometry, const RpTriangle* triangle) {
    if (triangle->matIndex == -1)
        return nullptr;
    return geometry->materials[triangle->matIndex];
}

RpGeometry* RpGeometryForAllMaterials( // 0x2BCE78
    RpGeometry* geometry, RpMaterialCallBack callBack, void* data) {
    int32 numMaterials = geometry->numMaterials;
    for (int32 i = 0; i < numMaterials; i++) {
        if (!callBack(geometry->materials[i], data))
            break;
    }
    return geometry;
}

const RpGeometry* RpGeometryForAllMeshes( // 0x2BCEE0
    const RpGeometry* geometry, RpMeshCallBack callBack,
    void* data) {
    if (geometry->mesh &&
        _rpMeshHeaderForAllMeshes(
            static_cast<RpMeshHeader*>(geometry->mesh), callBack,
            data))
        return geometry;
    return nullptr;
}

RpGeometry* _rpGeometryAddRef(RpGeometry* geometry) { // 0x2BCF14
    geometry->refCount =
        static_cast<int16>(geometry->refCount + 1);
    return geometry;
}

int32 RpGeometryRegisterPlugin( // 0x2BCF24
    int32 size, uint32 pluginID,
    RwPluginObjectConstructor constructCB,
    RwPluginObjectDestructor destructCB,
    RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(GeometryRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}

RwBool RpGeometryRegisterPluginStream( // 0x2BCF5C
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(
        GeometryRegistry(), pluginID, readCB, writeCB, getSizeCB);
}

RwBool RpGeometrySetStreamAlwaysCallBack( // 0x2BCF8C
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(
        GeometryRegistry(), pluginID, alwaysCB);
}

int32 RpGeometryGetPluginOffset(uint32 pluginID) { // 0x2BCFAC
    return _rwPluginRegistryGetPluginOffset(GeometryRegistry(),
                                            pluginID);
}

RwBool RpGeometryValidatePlugins(const RpGeometry*) { // 0x2BCFC4
    return 1;
}

// Struct chunk length as written by StreamWrite (TERAMATI
// disasm 0x2BD174..0x2BD28C + r12 rw2 geometry/clump stream
// diff @16/@64): GeometryStructSize PLUS the morph-target
// payload (0x18 header + verts/normals per target), except
// native geometries which report 0x28 flat. The morph
// buffers are written after the struct payload but counted
// in its chunk length; StreamGetSize uses the same total.
static int32 GeometryStructChunkSize(const RpGeometry* geometry) {
    int32 size = GeometryStructSize(geometry);
    if (!(geometry->flags & 0x1000000u)) {
        for (int32 i = 0; i < geometry->numMorphTargets; i++) {
            const RpMorphTarget& target =
                geometry->morphTarget[i];
            size += 0x18;
            if (target.verts)
                size += geometry->numVertices * 12;
            if (target.normals)
                size += geometry->numVertices * 12;
        }
    }
    return size;
}

int32 RpGeometryStreamGetSize(const RpGeometry* geometry) { // 0x2BCFCC
    int32 size = GeometryStructChunkSize(geometry);
    size += _rpMaterialListStreamGetSize(MatList(geometry));
    size += _rwPluginRegistryGetSize(GeometryRegistry(), geometry);
    return size + 0x24;
}

const RpGeometry* RpGeometryStreamWrite( // 0x2BD130
    const RpGeometry* geometry, RwStream* stream) {
    // Version 0x36003 (not 0x360003): encoded chunk word
    // 0x1803FFFF, TERAMATI r11 geometry stream diff @11
    // (orig 1803ffff vs rev c003ffff).
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 0xF, RpGeometryStreamGetSize(geometry),
            0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 0x1, GeometryStructChunkSize(geometry),
            0x36003, 0xFFFF))
        return nullptr;
    RpGeometryChunkInfo chunkInfo;
    chunkInfo.format = static_cast<int32>(
        geometry->flags |
        (static_cast<uint32>(geometry->numTexCoordSets) << 16));
    chunkInfo.numTriangles = geometry->numTriangles;
    chunkInfo.numVertices = geometry->numVertices;
    chunkInfo.numMorphTargets = geometry->numMorphTargets;
    RwMemLittleEndian32(&chunkInfo, 0x10);
    if (!RwStreamWrite(stream, &chunkInfo, 0x10))
        return nullptr;
    if (!(geometry->flags & 0x1000000u) &&
        geometry->numVertices) {
        if (geometry->flags & 0x8u) {
            if (!RwStreamWrite(stream, geometry->preLitLum,
                               geometry->numVertices * 4))
                return nullptr;
        }
        for (int32 i = 0; i < geometry->numTexCoordSets; i++) {
            if (!RwStreamWriteReal(
                    stream,
                    reinterpret_cast<const float*>(
                        geometry->texCoords[i]),
                    geometry->numVertices * 8))
                return nullptr;
        }
        for (int32 i = 0; i < geometry->numTriangles; i++) {
            const RpTriangle& triangle = geometry->triangles[i];
            uint32 packed[2] = {
                static_cast<uint32>(triangle.vertIndex[1]) |
                    (static_cast<uint32>(triangle.vertIndex[0])
                     << 16),
                static_cast<uint16>(triangle.matIndex) |
                    (static_cast<uint32>(triangle.vertIndex[2])
                     << 16)};
            RwMemLittleEndian32(packed, 0x8);
            if (!RwStreamWrite(stream, packed, 0x8))
                return nullptr;
        }
    }
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        const RpMorphTarget& target = geometry->morphTarget[i];
        uint32 buffer[6];
        std::memcpy(buffer, &target.boundingSphere, 0x10);
        if (geometry->flags & 0x1000000u) {
            buffer[4] = 0;
            buffer[5] = 0;
        } else {
            buffer[4] = target.verts ? 1 : 0;
            buffer[5] = target.normals ? 1 : 0;
        }
        RwMemRealToFloat32(buffer, 0x10);
        RwMemLittleEndian32(buffer, 0x18);
        if (!RwStreamWrite(stream, buffer, 0x18))
            return nullptr;
        if (buffer[4]) {
            if (!RwStreamWriteReal(
                    stream,
                    reinterpret_cast<const float*>(target.verts),
                    geometry->numVertices * 12))
                return nullptr;
        }
        if (buffer[5]) {
            if (!RwStreamWriteReal(
                    stream,
                    reinterpret_cast<const float*>(
                        target.normals),
                    geometry->numVertices * 12))
                return nullptr;
        }
    }
    if (!_rpMaterialListStreamWrite(MatList(geometry), stream))
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(GeometryRegistry(),
                                          stream, geometry))
        return nullptr;
    return geometry;
}

RpGeometry* RpGeometryStreamRead(RwStream* stream) { // 0x2BD4F8
    uint32 version;
    if (!RwStreamFindChunk(stream, 0x1, nullptr, &version))
        return nullptr;
    if (((version - 0x34000u) >> 2) > 0x800u) {
        SetError(_rwerror(static_cast<int32>(0x80000004u)));
        return nullptr;
    }
    RpGeometryChunkInfo chunkInfo;
    uint32 read = RwStreamRead(stream, &chunkInfo, 0x10);
    float surfaceProps[3];
    if (version <= 0x34000u) {
        if (read != 0x10)
            return nullptr;
        if (RwStreamRead(stream, surfaceProps, 0xC) != 0xC)
            return nullptr;
        RwMemNative32(surfaceProps, 0xC);
        RwMemRealToFloat32(surfaceProps, 0xC);
    } else if (read != 0x10) {
        return nullptr;
    }
    RwMemNative32(&chunkInfo, 0x10);
    RpGeometry* geometry = RpGeometryCreate(
        chunkInfo.numVertices, chunkInfo.numTriangles,
        static_cast<uint32>(chunkInfo.format));
    if (!geometry)
        return nullptr;
    if (chunkInfo.numMorphTargets >= 2 &&
        RpGeometryAddMorphTargets(
            geometry, chunkInfo.numMorphTargets - 1) < 0) {
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    if (!(geometry->flags & 0x1000000u) &&
        geometry->numVertices) {
        if (chunkInfo.format & 0x8) {
            uint32 size = geometry->numVertices * 4;
            if (RwStreamRead(stream, geometry->preLitLum, size) !=
                size) {
                RpGeometryDestroy(geometry);
                return nullptr;
            }
            RwMemNative32(geometry->preLitLum, size);
        }
        for (int32 i = 0; i < geometry->numTexCoordSets; i++) {
            if (!RwStreamReadReal(
                    stream,
                    reinterpret_cast<float*>(
                        geometry->texCoords[i]),
                    geometry->numVertices * 8)) {
                RpGeometryDestroy(geometry);
                return nullptr;
            }
        }
        if (geometry->numTriangles) {
            uint32 size = geometry->numTriangles * 8;
            if (RwStreamRead(stream, geometry->triangles, size) !=
                size) {
                RpGeometryDestroy(geometry);
                return nullptr;
            }
            RwMemNative32(geometry->triangles, size);
            for (int32 i = 0; i < geometry->numTriangles; i++) {
                uint32 packed[2];
                std::memcpy(packed, &geometry->triangles[i], 0x8);
                geometry->triangles[i].vertIndex[0] =
                    static_cast<uint16>(packed[0] >> 16);
                geometry->triangles[i].vertIndex[1] =
                    static_cast<uint16>(packed[0]);
                geometry->triangles[i].vertIndex[2] =
                    static_cast<uint16>(packed[1] >> 16);
                geometry->triangles[i].matIndex =
                    static_cast<int16>(packed[1]);
            }
        }
    }
    for (int32 i = 0; i < geometry->numMorphTargets; i++) {
        RpMorphTarget& target = geometry->morphTarget[i];
        uint32 buffer[6];
        if (RwStreamRead(stream, buffer, 0x18) != 0x18) {
            RpGeometryDestroy(geometry);
            return nullptr;
        }
        RwMemNative32(buffer, 0x18);
        RwMemFloat32ToReal(buffer, 0xC);
        RwMemFloat32ToReal(&buffer[3], 0x4);
        std::memcpy(&target.boundingSphere, buffer, 0x10);
        if (buffer[4]) {
            // Both flags set: one read of verts+normals sized
            // data into verts (normals trail verts in the
            // allocation) and the normals read below is
            // skipped (TERAMATI branch at 0x2BD76C: the
            // double-size read jumps straight to the next
            // morph target). Reading normals again over-reads
            // the stream and the material-list FindChunk then
            // fails (r11 geometry/clump read rev).
            uint32 size = geometry->numVertices * 12 *
                          (buffer[5] ? 2 : 1);
            if (!RwStreamReadReal(
                    stream,
                    reinterpret_cast<float*>(target.verts),
                    size)) {
                RpGeometryDestroy(geometry);
                return nullptr;
            }
        } else if (buffer[5]) {
            if (!RwStreamReadReal(
                    stream,
                    reinterpret_cast<float*>(target.normals),
                    geometry->numVertices * 12)) {
                RpGeometryDestroy(geometry);
                return nullptr;
            }
        }
    }
    if (!RwStreamFindChunk(stream, 0x8, nullptr, &version))
        return nullptr; // geometry leaked (quirk)
    if (((version - 0x34000u) >> 2) > 0x800u) {
        RpGeometryDestroy(geometry);
        SetError(_rwerror(static_cast<int32>(0x80000004u)));
        return nullptr;
    }
    if (version < 0x34001u)
        _rpMaterialSetDefaultSurfaceProperties(
            reinterpret_cast<const RwSurfaceProperties*>(
                surfaceProps));
    if (!_rpMaterialListStreamRead(stream, MatList(geometry))) {
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    if (version < 0x34001u)
        _rpMaterialSetDefaultSurfaceProperties(nullptr);
    if (!_rwPluginRegistryReadDataChunks(GeometryRegistry(),
                                         stream, geometry)) {
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    if (RpGeometryUnlock(geometry))
        return geometry;
    RpGeometryDestroy(geometry);
    return nullptr;
}

RpGeometryChunkInfo* _rpGeometryChunkInfoRead( // 0x2BD870
    RwStream* stream, RpGeometryChunkInfo* chunkInfo,
    int32* size) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 0x1, &length, &version))
        return nullptr;
    std::memset(chunkInfo, 0, sizeof(*chunkInfo));
    if (RwStreamRead(stream, chunkInfo, 0x10) != 0x10)
        return nullptr;
    RwStreamSkip(stream, length - 0x10);
    *size = static_cast<int32>(length + 0xC);
    RwMemNative32(chunkInfo, 0x10);
    return chunkInfo;
}
