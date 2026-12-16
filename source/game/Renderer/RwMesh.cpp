// RwMesh.cpp — see RwMesh.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/bamesh.cpp in the locked
// target (0x2BF67C..0x2C02C4). Status: reversed, NOT verified.

#include "RwMesh.h"

#include <cstdlib>

// --- externals (not yet reversed; exact original mangling) ---
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);
RwFreeList* RwFreeListCreate(int32 entrySize, int32 entriesPerBlock,
                             int32 alignment);
RwBool RwFreeListDestroy(RwFreeList* freeList);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length);
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);
int32 _rpMaterialListFindMaterialIndex(const RpMaterialList* matList,
                                       const RpMaterial* material);
RpMaterial* _rpMaterialListGetMaterial(const RpMaterialList* matList,
                                       int32 index);
void emu_ArraysDelete(unsigned long long arrays); // 'y' in original
void emu_ArraysReset();
void emu_ArraysIndices(void* indices, uint32 type, uint32 count);
void* emu_ArraysStore(uint8 a, uint8 b);

// Module state (TERAMATI addresses; free-list name INFERENSI).
RwModuleInfo meshModule;              // 0x89B1A8
static RwFreeList* buildMeshFreeList; // 0x89B1B0

namespace {

// rpMeshGlobals (bamesh.h:109, size 0x38, DWARF).
struct RpMeshGlobals {
    int16 nextSerialNum;                  // 0x00
    uint8 pad02[6];                       // 0x02
    RwFreeList* triStripListEntryFreeList; // 0x08
    uint8 meshFlagsToPrimType[31];        // 0x10
    uint8 primTypeToMeshFlags[7];         // 0x2F
    uint8 pad36[2];                       // 0x36
};
VALIDATE_SIZE(RpMeshGlobals, 0x38);
VALIDATE_OFFSET(RpMeshGlobals, triStripListEntryFreeList, 0x8);
VALIDATE_OFFSET(RpMeshGlobals, meshFlagsToPrimType, 0x10);
VALIDATE_OFFSET(RpMeshGlobals, primTypeToMeshFlags, 0x2F);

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

void ReportAllocError(uint32 size) {
    RwError error{0, _rwerror(static_cast<int32>(0x80000013), size)};
    RwErrorSet(&error);
}

// Object type byte / native-storage bit (TERAMATI offsets).
uint8 ObjectType(const void* object) {
    return static_cast<const uint8*>(object)[0];
}
bool ObjectNative(const void* object) {
    return (static_cast<const uint8*>(object)[0x13] & 1) != 0;
}

} // namespace

void _rpMeshHeaderDestroy(RpMeshHeader* meshHeader) {
    if (meshHeader->indexBuffer) {
        emu_ArraysDelete(reinterpret_cast<unsigned long long>(
            meshHeader->indexBuffer));
        meshHeader->indexBuffer = nullptr;
    }
    EngineFree(meshHeader); // tail call in the original
}

RpMeshHeader* _rpMeshHeaderCreate(uint32 size) {
    auto* meshHeader =
        static_cast<RpMeshHeader*>(EngineMalloc(size));
    // Quirk (TERAMATI): stored before any null check.
    meshHeader->indexBuffer = nullptr;
    return meshHeader;
}

void* _rpMeshClose(void* instance, int32 /*offset*/,
                   int32 /*size*/) {
    if (--meshModule.numInstances == 0 && buildMeshFreeList) {
        RwFreeListDestroy(buildMeshFreeList);
        buildMeshFreeList = nullptr;
    }
    return instance;
}

void* _rpMeshOpen(void* instance, int32 offset, int32 /*size*/) {
    meshModule.globalsOffset = offset;
    if (meshModule.numInstances == 0) {
        buildMeshFreeList = RwFreeListCreate(0x10, 0x32, 4);
        if (!buildMeshFreeList)
            return nullptr; // quirk: instance not returned
    }
    RpMeshGlobals& globals = MeshGlobals();
    globals.nextSerialNum = 1;
    ++meshModule.numInstances;
    // Only these table bytes are written (TERAMATI); the rest
    // of the globals block is left as-is.
    globals.meshFlagsToPrimType[0] = 3;
    globals.meshFlagsToPrimType[1] = 4;
    globals.meshFlagsToPrimType[2] = 5;
    globals.meshFlagsToPrimType[4] = 1;
    globals.meshFlagsToPrimType[8] = 2;
    globals.meshFlagsToPrimType[16] = 6;
    globals.primTypeToMeshFlags[1] = 4;
    globals.primTypeToMeshFlags[2] = 8;
    globals.primTypeToMeshFlags[3] = 0;
    globals.primTypeToMeshFlags[4] = 1;
    globals.primTypeToMeshFlags[5] = 2;
    globals.primTypeToMeshFlags[6] = 0x10;
    return instance;
}

RpBuildMesh* _rpBuildMeshCreate(uint32 numTriangles) {
    auto* buildMesh =
        static_cast<RpBuildMesh*>(FreeListAlloc(buildMeshFreeList));
    if (!buildMesh) {
        ReportAllocError(0x10);
        return nullptr;
    }
    buildMesh->numTriangles = 0;
    if (numTriangles == 0) {
        buildMesh->meshTriangles = nullptr;
        buildMesh->triangleBufferSize = 0;
        return buildMesh;
    }
    buildMesh->meshTriangles = static_cast<RpBuildMeshTriangle*>(
        EngineMalloc(numTriangles * sizeof(RpBuildMeshTriangle)));
    if (!buildMesh->meshTriangles) {
        FreeListFree(buildMeshFreeList, buildMesh);
        ReportAllocError(
            numTriangles * sizeof(RpBuildMeshTriangle));
        return nullptr;
    }
    buildMesh->triangleBufferSize = numTriangles;
    return buildMesh;
}

RwBool _rpBuildMeshDestroy(RpBuildMesh* buildMesh) {
    if (buildMesh->meshTriangles) {
        EngineFree(buildMesh->meshTriangles);
        buildMesh->meshTriangles = nullptr;
    }
    FreeListFree(buildMeshFreeList, buildMesh);
    return 1;
}

RwBool _rpMeshDestroy(RpMeshHeader* meshHeader) {
    // Quirk (TERAMATI): an all-zero header (the shared null
    // mesh header) is never freed.
    if (meshHeader->flags || meshHeader->numMeshes ||
        meshHeader->serialNum || meshHeader->totalIndicesInMesh ||
        meshHeader->firstMeshOffset) {
        if (meshHeader->indexBuffer) {
            emu_ArraysDelete(reinterpret_cast<unsigned long long>(
                meshHeader->indexBuffer));
            meshHeader->indexBuffer = nullptr;
        }
        EngineFree(meshHeader);
    }
    return 1;
}

RpBuildMesh* _rpBuildMeshAddTriangle(RpBuildMesh* buildMesh,
                                     RpMaterial* material,
                                     int32 vert1, int32 vert2,
                                     int32 vert3) {
    if (buildMesh->numTriangles >= buildMesh->triangleBufferSize) {
        // Quirk (TERAMATI): grows by exactly one triangle.
        const uint32 newSize =
            (buildMesh->numTriangles + 1) *
            sizeof(RpBuildMeshTriangle);
        void* triangles =
            buildMesh->numTriangles == 0
                ? EngineMalloc(newSize)
                : EngineRealloc(buildMesh->meshTriangles, newSize);
        if (!triangles) {
            ReportAllocError(newSize);
            return nullptr;
        }
        buildMesh->meshTriangles =
            static_cast<RpBuildMeshTriangle*>(triangles);
        buildMesh->triangleBufferSize = buildMesh->numTriangles + 1;
    }
    RpBuildMeshTriangle& triangle =
        buildMesh->meshTriangles[buildMesh->numTriangles];
    triangle.material = material;
    triangle.vertIndex[0] = static_cast<uint16>(vert1);
    triangle.vertIndex[1] = static_cast<uint16>(vert2);
    triangle.vertIndex[2] = static_cast<uint16>(vert3);
    ++buildMesh->numTriangles;
    return buildMesh;
}

RpMeshHeader* _rpMeshHeaderForAllMeshes(RpMeshHeader* meshHeader,
                                        RpMeshCallBack callBack,
                                        void* data) {
    auto* mesh = reinterpret_cast<RpMesh*>(
        reinterpret_cast<char*>(meshHeader) +
        meshHeader->firstMeshOffset + sizeof(RpMeshHeader));
    for (uint32 i = 0; i < meshHeader->numMeshes; ++i, ++mesh) {
        if (!callBack(mesh, meshHeader, data))
            break;
    }
    return meshHeader;
}

RwStream* _rpMeshWrite(const RpMeshHeader* meshHeader,
                       const void* object, RwStream* stream,
                       const RpMaterialList* matList) {
    const int32 header[3] = {
        static_cast<int32>(meshHeader->flags),
        meshHeader->numMeshes,
        static_cast<int32>(meshHeader->totalIndicesInMesh)};
    if (!RwStreamWriteInt32(stream, header, sizeof(header)))
        return nullptr;
    // Quirk (TERAMATI): firstMeshOffset is ignored here.
    const RpMesh* mesh =
        reinterpret_cast<const RpMesh*>(meshHeader + 1);
    for (uint32 i = 0; i < meshHeader->numMeshes; ++i, ++mesh) {
        const int32 index =
            _rpMaterialListFindMaterialIndex(matList, mesh->material);
        // Negative indices (material not found) become 0.
        const int32 pair[2] = {static_cast<int32>(mesh->numIndices),
                               index < 0 ? 0 : index};
        if (!RwStreamWriteInt32(stream, pair, sizeof(pair)))
            return nullptr;
        const uint8 type = ObjectType(object);
        if (type == 8 && ObjectNative(object)) {
            // Return value ignored (TERAMATI).
            RwStreamWrite(stream, mesh->indices,
                          mesh->numIndices * sizeof(uint16));
            continue;
        }
        if (type != 8 && !(type == 7 && !ObjectNative(object)))
            continue; // indices not written at all
        uint32 remaining = mesh->numIndices;
        const uint16* indices = mesh->indices;
        while (remaining) {
            const uint32 chunk = remaining < 256 ? remaining : 256;
            int32 buffer[256];
            for (uint32 j = 0; j < chunk; ++j)
                buffer[j] = indices[j];
            if (!RwStreamWriteInt32(stream, buffer,
                                    chunk * sizeof(int32)))
                return nullptr;
            indices += chunk;
            remaining -= chunk;
        }
    }
    return stream;
}

int32 GetMeshPriority(const RpMesh* mesh) {
    const RpMaterial* material = mesh->material;
    if (!material)
        return 0;
    const bool opaque = material->color.a == 0xFF;
    if (!material->texture)
        return opaque ? 2 : 4;
    if ((material->texture->raster->cFormat & 0xF) == 6)
        return opaque ? 0 : 4;
    return opaque ? 5 : 6;
}

int32 MeshSorter(const void* mesh1, const void* mesh2) {
    return GetMeshPriority(static_cast<const RpMesh*>(mesh1)) -
           GetMeshPriority(static_cast<const RpMesh*>(mesh2));
}

RpMeshHeader* _rpMeshRead(RwStream* stream, const void* object,
                          const RpMaterialList* matList) {
    int32 header[3];
    if (!RwStreamReadInt32(stream, header, sizeof(header)))
        return nullptr;
    const bool native = ObjectType(object) == 8 && ObjectNative(object);
    // Quirk (TERAMATI): 0x28 bytes allocated per 0x20 mesh.
    uint32 size = sizeof(RpMeshHeader) + header[1] * 0x28;
    if (!native)
        size += header[2] * sizeof(uint16);
    auto* meshHeader =
        static_cast<RpMeshHeader*>(EngineMalloc(size));
    // Quirk (TERAMATI): stored before the null check.
    meshHeader->indexBuffer = nullptr;
    if (!meshHeader)
        return nullptr;
    uint16* indices;
    if (native) {
        // Plain libc malloc/free here, not the engine table.
        indices = static_cast<uint16*>(
            std::malloc(header[2] * sizeof(uint16)));
    } else {
        indices = reinterpret_cast<uint16*>(
            reinterpret_cast<char*>(meshHeader) +
            sizeof(RpMeshHeader) + header[1] * sizeof(RpMesh));
    }
    meshHeader->flags = static_cast<uint32>(header[0]);
    meshHeader->numMeshes = static_cast<uint16>(header[1]);
    meshHeader->serialNum =
        static_cast<uint16>(MeshGlobals().nextSerialNum);
    ++MeshGlobals().nextSerialNum;
    meshHeader->totalIndicesInMesh = static_cast<uint32>(header[2]);
    meshHeader->firstMeshOffset = 0;

    RpMesh* mesh = reinterpret_cast<RpMesh*>(meshHeader + 1);
    uint16* indicesBase = indices;
    uint32 indexOffset = 0;
    for (uint32 i = 0; i < meshHeader->numMeshes; ++i, ++mesh) {
        int32 pair[2];
        if (!RwStreamReadInt32(stream, pair, sizeof(pair)))
            return nullptr; // quirk: header leaked
        mesh->numIndices = static_cast<uint32>(pair[0]);
        mesh->material = _rpMaterialListGetMaterial(matList, pair[1]);
        if (native) {
            mesh->indices = nullptr;
            mesh->indexOffset = indexOffset;
            // Return value ignored (TERAMATI).
            RwStreamRead(stream, indices,
                         mesh->numIndices * sizeof(uint16));
            indices += mesh->numIndices;
            indexOffset += mesh->numIndices;
            continue;
        }
        mesh->indices = indices;
        mesh->indexOffset = 0;
        const uint8 type = ObjectType(object);
        if (type != 8 && !(type == 7 && !ObjectNative(object)))
            continue; // quirk: indices neither read nor skipped
        uint32 remaining = mesh->numIndices;
        while (remaining) {
            const uint32 chunk = remaining < 256 ? remaining : 256;
            int32 buffer[256];
            if (!RwStreamReadInt32(stream, buffer,
                                   chunk * sizeof(int32)))
                return nullptr; // quirk: header leaked
            for (uint32 j = 0; j < chunk; ++j)
                indices[j] = static_cast<uint16>(buffer[j]);
            indices += chunk;
            remaining -= chunk;
        }
    }
    if (native) {
        std::qsort(meshHeader + 1, meshHeader->numMeshes,
                   sizeof(RpMesh), MeshSorter);
        emu_ArraysReset();
        emu_ArraysIndices(indicesBase, 0x1403,
                          meshHeader->totalIndicesInMesh);
        meshHeader->indexBuffer = emu_ArraysStore(0, 0);
        std::free(indicesBase);
    } else {
        meshHeader->indexBuffer = nullptr;
    }
    return meshHeader;
}

int32 _rpMeshSize(const RpMeshHeader* meshHeader,
                  const void* object) {
    const uint8 type = ObjectType(object);
    if (type == 7 && ObjectNative(object))
        return 12 + meshHeader->numMeshes * 8;
    const uint32 indexSize =
        (type == 8 && ObjectNative(object)) ? sizeof(uint16)
                                            : sizeof(int32);
    return 12 + meshHeader->numMeshes * 8 +
           meshHeader->totalIndicesInMesh * indexSize;
}

int16 _rpMeshGetNextSerialNumber() {
    const int16 serialNum = MeshGlobals().nextSerialNum;
    ++MeshGlobals().nextSerialNum;
    return serialNum;
}
