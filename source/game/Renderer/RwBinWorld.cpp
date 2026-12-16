// RwBinWorld.cpp — see RwBinWorld.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/babinwor.cpp in the locked
// target (0x2B814C..0x2B9A3C). Status: reversed, NOT verified.

#include "RwBinWorld.h"

#include <cstring>

#if defined(__GNUC__) && !defined(__clang__)
#define RWBINWORLD_NOINLINE __attribute__((noinline, noclone))
#else
#define RWBINWORLD_NOINLINE __attribute__((noinline))
#endif

// ---- externals (owning TUs not reversed yet; exact original
// mangling TERAMATI, return types INFERENSI from call sites
// unless the owning header already declares them) -----------
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryInvokeRights(const RwPluginRegistry* registry,
                                   uint32 pluginID, void* object,
                                   uint32 extraData);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes);
RwStream* RwStreamWriteInt16(RwStream* stream, const int16* ints,
                             uint32 numBytes);
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes);
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 numBytes);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemNative16(void* mem, uint32 size);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
int32 _rpMaterialListStreamGetSize(const RpMaterialList* matList);
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream* stream);
RpMaterialList* _rpMaterialListStreamRead(RwStream* stream,
                                          RpMaterialList* matList);
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);

// ---- file statics (addresses TERAMATI) ----------------------
static int32 lastSeenWorldRightsPluginId; // 0x89B084
static int32 lastSeenWorldExtraData;      // 0x89B088
static int32 lastSeenSectRightsPluginId;  // 0x89B08C
static int32 lastSeenSectExtraData;       // 0x89B090
static RwModuleInfo binWorldModule;       // .1 at 0x89B094

// ---- file-static forward declarations -----------------------
static int32 RWBINWORLD_NOINLINE PlaneSectorStreamGetSize(const RpPlaneSector* plane,
                                      const RpWorld* world,
                                      uint32 flags);
static const RpWorldSector* RWBINWORLD_NOINLINE WorldSectorStreamWrite(
    const RpWorldSector* sector, RwStream* stream,
    const RpWorld* world, uint32 flags);
static const RpPlaneSector* RWBINWORLD_NOINLINE PlaneSectorStreamWrite(
    const RpPlaneSector* plane, RwStream* stream,
    const RpWorld* world, uint32 flags);
static RpWorldSector* RWBINWORLD_NOINLINE WorldSectorStreamRead(RwStream* stream,
                                            uint8** nextFree,
                                            RpWorld* world,
                                            uint32 format);
static RpPlaneSector* RWBINWORLD_NOINLINE PlaneSectorStreamRead(RwStream* stream,
                                            uint8** nextFree,
                                            RpWorld* world,
                                            uint32 format);

// ---- helpers -------------------------------------------------
namespace {

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64);
using FreeFn = void (*)(void*);

void SetError(int32 code) {
    RwError error = {0, code};
    RwErrorSet(&error);
}
bool BadChunkVersion(uint32 version) {
    return ((version - 0x34000u) >> 2) > 0x800u;
}
RwStream* WriteChunkHeader(RwStream* stream, int32 type,
                           int32 size) {
    return _rwStreamWriteVersionedChunkHeader(stream, type, size,
                                              0x00036003u, 0xFFFFu);
}
int32 RegistrySizeOfStruct(const RwPluginRegistry* registry) {
    // RwPluginRegistry.sizeOfStruct at +0x00 (TERAMATI); the
    // full layout lives in RwTexture.h / RwWorld.cpp.
    return *reinterpret_cast<const int32*>(registry);
}
bool IsNative(const RpWorld* world) {
    return (world->flags & 0x01000000u) != 0;
}
// Inner (struct-chunk) size of a world sector; the outer
// chunk adds 0x18 of headers (TERAMATI formula, inlined in
// the original at every use).
int32 WorldSectorInnerSize(const RpWorldSector* sector,
                           const RpWorld* world, uint32 flags) {
    if (IsNative(world))
        return 0x2C;
    const int32 numVertices = sector->numVertices;
    int32 size = 0x2C + numVertices * 12 +
                 (world->numTexCoordSets * numVertices +
                  sector->numPolygons) *
                     8;
    if (flags & 0x10u)
        size += numVertices * 4; // normals, 4 bytes each
    if (flags & 0x8u)
        size += numVertices * 4; // preLitLum
    return size;
}
int32 WorldSectorStreamGetSize(const RpWorldSector* sector,
                               const RpWorld* world, uint32 flags) {
    return WorldSectorInnerSize(sector, world, flags) + 0x18 +
           _rwPluginRegistryGetSize(&sectorTKList, sector);
}
int32 SectorStreamGetSize(const RpSector* sector,
                          const RpWorld* world, uint32 flags) {
    if (sector->type < 0)
        return WorldSectorStreamGetSize(
            reinterpret_cast<const RpWorldSector*>(sector), world,
            flags);
    return PlaneSectorStreamGetSize(
        reinterpret_cast<const RpPlaneSector*>(sector), world,
        flags);
}
// Old (pre-0x34000) world chunk info is 0x34 bytes with no
// boundingBox; map it onto the current struct (TERAMATI).
void MapOldWorldChunkInfo(const int32* old, RpWorldChunkInfo* info) {
    info->rootIsWorldSector = old[0];
    std::memcpy(&info->invWorldOrigin, old + 1, 12);
    info->numPolygons = old[7];
    info->numVertices = old[8];
    info->numPlaneSectors = old[9];
    info->numWorldSectors = old[10];
    info->colSectorSize = old[11];
    info->format = old[12];
}

} // namespace

// ---- rights callbacks ----------------------------------------
// 0x2B814C
RwStream* _rpReadWorldRights(RwStream* stream, int32 length,
                             void* /*world*/, int32 /*offset*/,
                             int32 /*size*/) {
    if (!RwStreamReadInt32(stream, &lastSeenWorldRightsPluginId, 4))
        return nullptr;
    if (length == 8 &&
        !RwStreamReadInt32(stream, &lastSeenWorldExtraData, 4))
        return nullptr;
    return stream;
}

// 0x2B81A8. Quirk: pipeline dereferenced unchecked.
RwStream* _rpWriteWorldRights(RwStream* stream, int32 /*length*/,
                              const void* world, int32 /*offset*/,
                              int32 /*size*/) {
    const RxPipeline* pipeline =
        static_cast<const RpWorld*>(world)->pipeline;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(
                reinterpret_cast<const char*>(pipeline) + 0x40),
            4))
        return nullptr;
    pipeline = static_cast<const RpWorld*>(world)->pipeline;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(
                reinterpret_cast<const char*>(pipeline) + 0x44),
            4))
        return nullptr;
    return stream;
}

// 0x2B81F8
int32 _rpSizeWorldRights(const void* world, int32 /*offset*/,
                         int32 /*size*/) {
    const RxPipeline* pipeline =
        static_cast<const RpWorld*>(world)->pipeline;
    if (pipeline && *reinterpret_cast<const int32*>(
                        reinterpret_cast<const char*>(pipeline) +
                        0x40))
        return 8;
    return 0;
}

// 0x2B8218
RwStream* _rpReadSectRights(RwStream* stream, int32 length,
                            void* /*sector*/, int32 /*offset*/,
                            int32 /*size*/) {
    if (!RwStreamReadInt32(stream, &lastSeenSectRightsPluginId, 4))
        return nullptr;
    if (length == 8 &&
        !RwStreamReadInt32(stream, &lastSeenSectExtraData, 4))
        return nullptr;
    return stream;
}

// 0x2B8274. Quirk: pipeline dereferenced unchecked.
RwStream* _rpWriteSectRights(RwStream* stream, int32 /*length*/,
                             const void* sector, int32 /*offset*/,
                             int32 /*size*/) {
    const RxPipeline* pipeline =
        static_cast<const RpWorldSector*>(sector)->pipeline;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(
                reinterpret_cast<const char*>(pipeline) + 0x40),
            4))
        return nullptr;
    pipeline = static_cast<const RpWorldSector*>(sector)->pipeline;
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(
                reinterpret_cast<const char*>(pipeline) + 0x44),
            4))
        return nullptr;
    return stream;
}

// 0x2B82C4
int32 _rpSizeSectRights(const void* sector, int32 /*offset*/,
                        int32 /*size*/) {
    const RxPipeline* pipeline =
        static_cast<const RpWorldSector*>(sector)->pipeline;
    if (pipeline && *reinterpret_cast<const int32*>(
                        reinterpret_cast<const char*>(pipeline) +
                        0x40))
        return 8;
    return 0;
}

// ---- stream sizes ---------------------------------------------
// 0x2B82E4
int32 RpWorldStreamGetSize(const RpWorld* world) {
    const int32 matListSize =
        _rpMaterialListStreamGetSize(&world->matList);
    const int32 sectorSize =
        SectorStreamGetSize(world->rootSector, world, world->flags);
    return matListSize + sectorSize +
           _rwPluginRegistryGetSize(&worldTKList, world) + 0x70;
}

// 0x2B83BC (file-static)
static int32 RWBINWORLD_NOINLINE PlaneSectorStreamGetSize(const RpPlaneSector* plane,
                                      const RpWorld* world,
                                      uint32 flags) {
    return SectorStreamGetSize(plane->leftSubTree, world, flags) +
           SectorStreamGetSize(plane->rightSubTree, world, flags) +
           0x3C;
}

// ---- stream write ---------------------------------------------
// 0x2B84FC
const RpWorld* RpWorldStreamWrite(const RpWorld* world,
                                  RwStream* stream) {
    const uint32 flags = world->flags;
    if (!WriteChunkHeader(stream, 0x0B, RpWorldStreamGetSize(world)))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, 0x40))
        return nullptr;

    // Count sectors/polygons/vertices with the original's
    // fixed 64-entry stack (first push at index 1).
    int32 numPolygons = 0, numVertices = 0;
    int32 numPlaneSectors = 0, numWorldSectors = 0;
    const RpSector* stack[64] = {};
    int32 sp = 0;
    const RpSector* sector = world->rootSector;
    for (;;) {
        if (sector->type >= 0) {
            const auto* plane =
                reinterpret_cast<const RpPlaneSector*>(sector);
            ++numPlaneSectors;
            stack[++sp] = plane->rightSubTree;
            sector = plane->leftSubTree;
            if (sp >= 0)
                continue;
            break;
        }
        const auto* worldSector =
            reinterpret_cast<const RpWorldSector*>(sector);
        ++numWorldSectors;
        numPolygons += worldSector->numPolygons;
        numVertices += worldSector->numVertices;
        sector = stack[sp--];
        if (sp >= 0)
            continue;
        break;
    }

    RpWorldChunkInfo chunkInfo;
    chunkInfo.rootIsWorldSector =
        static_cast<int32>(
            static_cast<uint32>(world->rootSector->type) >> 31);
    chunkInfo.invWorldOrigin = {-world->worldOrigin.x,
                                -world->worldOrigin.y,
                                -world->worldOrigin.z};
    chunkInfo.numPolygons = numPolygons;
    chunkInfo.numVertices = numVertices;
    chunkInfo.numPlaneSectors = numPlaneSectors;
    chunkInfo.numWorldSectors = numWorldSectors;
    chunkInfo.colSectorSize = 0;
    chunkInfo.format = static_cast<int32>(
        flags |
        ((static_cast<uint32>(world->numTexCoordSets) & 0xFFu)
         << 16) |
        0x40000000u);
    chunkInfo.boundingBox = world->boundingBox;
    RwMemRealToFloat32(&chunkInfo.invWorldOrigin, 12);
    RwMemRealToFloat32(&chunkInfo.boundingBox, 0x18);
    RwMemLittleEndian32(&chunkInfo, 0x40);
    if (!RwStreamWrite(stream, &chunkInfo, 0x40))
        return nullptr;
    if (!_rpMaterialListStreamWrite(&world->matList, stream))
        return nullptr;
    if (world->rootSector->type < 0) {
        if (!WorldSectorStreamWrite(
                reinterpret_cast<const RpWorldSector*>(
                    world->rootSector),
                stream, world, flags))
            return nullptr;
    } else {
        if (!PlaneSectorStreamWrite(
                reinterpret_cast<const RpPlaneSector*>(
                    world->rootSector),
                stream, world, flags))
            return nullptr;
    }
    if (!_rwPluginRegistryWriteDataChunks(&worldTKList, stream,
                                          world))
        return nullptr;
    return world;
}

// 0x2B86E4 (file-static)
static const RpWorldSector* RWBINWORLD_NOINLINE WorldSectorStreamWrite(
    const RpWorldSector* sector, RwStream* stream,
    const RpWorld* world, uint32 flags) {
    const int32 innerSize = WorldSectorInnerSize(sector, world, flags);
    if (!WriteChunkHeader(
            stream, 9,
            innerSize + 0x18 +
                _rwPluginRegistryGetSize(&sectorTKList, sector)))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, innerSize))
        return nullptr;

    RpWorldChunkInfoSector chunkInfo;
    chunkInfo.matListWindowBase = sector->matListWindowBase;
    chunkInfo.numPolygons = sector->numPolygons;
    chunkInfo.numVertices = sector->numVertices;
    chunkInfo.inf = sector->tightBoundingBox.inf;
    chunkInfo.sup = sector->tightBoundingBox.sup;
    chunkInfo.collSectorPresent = 0;
    chunkInfo.unused = 0;
    RwMemRealToFloat32(&chunkInfo.inf, 12);
    RwMemRealToFloat32(&chunkInfo.sup, 12);
    RwMemLittleEndian32(&chunkInfo, 0x2C);
    if (!RwStreamWrite(stream, &chunkInfo, 0x2C))
        return nullptr;

    if (!IsNative(world)) {
        const int32 numVertices = sector->numVertices;
        if (numVertices) {
            if (!RwStreamWriteReal(
                    stream,
                    reinterpret_cast<const float*>(sector->vertices),
                    static_cast<uint32>(numVertices * 12)))
                return nullptr;
            if (flags & 0x10u) {
                if (!RwStreamWrite(
                        stream, sector->normals,
                        static_cast<uint32>(numVertices * 4)))
                    return nullptr;
            }
            if (flags & 0x8u) {
                if (!RwStreamWrite(
                        stream, sector->preLitLum,
                        static_cast<uint32>(numVertices * 4)))
                    return nullptr;
            }
            for (int32 i = 0; i < world->numTexCoordSets; ++i) {
                if (!RwStreamWriteReal(
                        stream,
                        reinterpret_cast<const float*>(
                            sector->texCoords[i]),
                        static_cast<uint32>(numVertices * 8)))
                    return nullptr;
            }
        }
        if (sector->numPolygons) {
            if (!RwStreamWriteInt16(
                    stream,
                    reinterpret_cast<const int16*>(sector->polygons),
                    static_cast<uint32>(sector->numPolygons * 8)))
                return nullptr;
        }
    }
    if (!_rwPluginRegistryWriteDataChunks(&sectorTKList, stream,
                                          sector))
        return nullptr;
    return sector;
}

// 0x2B895C (file-static)
static const RpPlaneSector* RWBINWORLD_NOINLINE PlaneSectorStreamWrite(
    const RpPlaneSector* plane, RwStream* stream,
    const RpWorld* world, uint32 flags) {
    if (!WriteChunkHeader(stream, 0x0A,
                          PlaneSectorStreamGetSize(plane, world,
                                                   flags)))
        return nullptr;
    if (!WriteChunkHeader(stream, 1, 0x18))
        return nullptr;

    RpPlaneSectorChunkInfo chunkInfo;
    chunkInfo.type = plane->type;
    chunkInfo.value = plane->value;
    chunkInfo.leftIsWorldSector = static_cast<int32>(
        static_cast<uint32>(plane->leftSubTree->type) >> 31);
    chunkInfo.rightIsWorldSector = static_cast<int32>(
        static_cast<uint32>(plane->rightSubTree->type) >> 31);
    chunkInfo.leftValue = plane->leftValue;
    chunkInfo.rightValue = plane->rightValue;
    RwMemRealToFloat32(&chunkInfo.value, 4);
    RwMemRealToFloat32(&chunkInfo.leftValue, 4);
    RwMemRealToFloat32(&chunkInfo.rightValue, 4);
    RwMemLittleEndian32(&chunkInfo, 0x18);
    if (!RwStreamWrite(stream, &chunkInfo, 0x18))
        return nullptr;

    if (plane->leftSubTree->type < 0) {
        if (!WorldSectorStreamWrite(
                reinterpret_cast<const RpWorldSector*>(
                    plane->leftSubTree),
                stream, world, flags))
            return nullptr;
    } else {
        if (!PlaneSectorStreamWrite(
                reinterpret_cast<const RpPlaneSector*>(
                    plane->leftSubTree),
                stream, world, flags))
            return nullptr;
    }
    if (plane->rightSubTree->type < 0) {
        if (!WorldSectorStreamWrite(
                reinterpret_cast<const RpWorldSector*>(
                    plane->rightSubTree),
                stream, world, flags))
            return nullptr;
    } else {
        if (!PlaneSectorStreamWrite(
                reinterpret_cast<const RpPlaneSector*>(
                    plane->rightSubTree),
                stream, world, flags))
            return nullptr;
    }
    return plane;
}

// ---- stream read ----------------------------------------------
// 0x2B8AF0
RpWorld* RpWorldStreamRead(RwStream* stream) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr; // quirk: no error set
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }

    RpWorldChunkInfo chunkInfo;
    std::memset(&chunkInfo, 0, sizeof(chunkInfo));
    if (version > 0x34000u) {
        if (RwStreamRead(stream, &chunkInfo, length) != length)
            return nullptr; // quirk: no error set
    } else {
        int32 old[13];
        std::memset(old, 0, sizeof(old));
        if (RwStreamRead(stream, old, length) != length)
            return nullptr;
        MapOldWorldChunkInfo(old, &chunkInfo);
    }
    // Quirk: checked on the raw word, before RwMemNative32.
    if (chunkInfo.colSectorSize >= 1) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    RwMemNative32(&chunkInfo, 0x40);
    RwMemFloat32ToReal(&chunkInfo.boundingBox, 0x18);
    RwMemFloat32ToReal(&chunkInfo.invWorldOrigin, 12);

    const uint32 format = static_cast<uint32>(chunkInfo.format);
    int32 numTexCoordSets;
    if (format & 0xFF0000u)
        numTexCoordSets = static_cast<int32>((format & 0xFF0000u) >> 16);
    else if (format & 0x80u)
        numTexCoordSets = 2;
    else
        numTexCoordSets = static_cast<int32>((format >> 2) & 1u);

    int32 allocSize = RegistrySizeOfStruct(&worldTKList) +
                      chunkInfo.numPlaneSectors * 0x20 +
                      RegistrySizeOfStruct(&sectorTKList) *
                          chunkInfo.numWorldSectors;
    if (!(format & 0x01000000u)) {
        allocSize += chunkInfo.numVertices * 12;
        if (format & 0x10u)
            allocSize += chunkInfo.numVertices * 4;
        if (format & 0x8u)
            allocSize += chunkInfo.numVertices * 4;
        if (numTexCoordSets)
            allocSize += numTexCoordSets * chunkInfo.numVertices * 8;
        allocSize += chunkInfo.numPolygons * 8;
    }

    auto* world = static_cast<RpWorld*>(
        EngineFn<MallocFn>(0x248)(static_cast<uint64>(
            static_cast<int64>(allocSize))));
    if (!world) {
        SetError(_rwerror(0x80000013, allocSize));
        return nullptr;
    }
    std::memset(world, 0, static_cast<uint32>(allocSize));
    // object: type 7, privateFlags 1 (single malloc block).
    *reinterpret_cast<uint32*>(&world->object) = 0x01000007u;
    world->object.parent = nullptr;
    uint8* nextFree = reinterpret_cast<uint8*>(world) +
                      RegistrySizeOfStruct(&worldTKList);
    _rpWorldRegisterWorld(world, static_cast<uint32>(allocSize));
    world->flags = format;
    world->renderOrder = 2;
    world->worldOrigin = {-chunkInfo.invWorldOrigin.x,
                          -chunkInfo.invWorldOrigin.y,
                          -chunkInfo.invWorldOrigin.z};
    world->numTexCoordSets = numTexCoordSets;
    world->rootSector = nullptr;
    world->pipeline = nullptr;

    uint32 chunkVersion;
    if (!RwStreamFindChunk(stream, 8, nullptr, &chunkVersion))
        goto fail;
    if (BadChunkVersion(chunkVersion)) {
        // Quirk: error path leaks the world (no unregister/free).
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    if (!_rpMaterialListStreamRead(stream, &world->matList))
        goto fail;

    if (chunkInfo.rootIsWorldSector) {
        if (!RwStreamFindChunk(stream, 9, nullptr, &chunkVersion))
            goto fail;
        if (BadChunkVersion(chunkVersion)) {
            SetError(_rwerror(0x80000004));
            return nullptr; // leak, as above
        }
        world->rootSector = reinterpret_cast<RpSector*>(
            WorldSectorStreamRead(stream, &nextFree, world, format));
        if (!world->rootSector)
            goto fail;
    } else {
        if (!RwStreamFindChunk(stream, 0x0A, nullptr, &chunkVersion))
            goto fail;
        if (BadChunkVersion(chunkVersion)) {
            SetError(_rwerror(0x80000004));
            return nullptr; // leak, as above
        }
        world->rootSector = reinterpret_cast<RpSector*>(
            PlaneSectorStreamRead(stream, &nextFree, world, format));
        if (!world->rootSector)
            goto fail;
    }

    world->numClumpsInWorld = 0;
    world->currentClumpLink = &world->clumpList.link;
    world->clumpList.link.next = &world->clumpList.link;
    world->clumpList.link.prev = &world->clumpList.link;
    world->lightList.link.next = &world->lightList.link;
    world->lightList.link.prev = &world->lightList.link;
    world->directionalLightList.link.next =
        &world->directionalLightList.link;
    world->directionalLightList.link.prev =
        &world->directionalLightList.link;

    if (version >= 0x34003u)
        world->boundingBox = chunkInfo.boundingBox;
    else
        _rpWorldFindBBox(world, &world->boundingBox);
    _rpWorldSetupSectorBoundingBoxes(world);
    RpWorldSetSectorRenderCallBack(world, nullptr);

    for (int32 i = 0; i < world->matList.numMaterials; ++i) {
        RpMaterial* material = world->matList.materials[i];
        if (material->texture)
            RpMaterialSetTexture(material, material->texture);
    }

    _rwPluginRegistryInitObject(&worldTKList, world);
    lastSeenWorldRightsPluginId = 0;
    lastSeenWorldExtraData = 0;
    if (!_rwPluginRegistryReadDataChunks(&worldTKList, stream, world))
        goto fail;
    if (lastSeenWorldRightsPluginId)
        _rwPluginRegistryInvokeRights(
            &worldTKList,
            static_cast<uint32>(lastSeenWorldRightsPluginId), world,
            static_cast<uint32>(lastSeenWorldExtraData));

    if (RpWorldUnlock(world))
        return world;
    RpWorldDestroy(world);
    return nullptr;

fail:
    _rpWorldUnregisterWorld(world);
    EngineFn<FreeFn>(0x250)(world);
    return nullptr;
}

// 0x2B8FF0 (file-static)
static RpWorldSector* RWBINWORLD_NOINLINE WorldSectorStreamRead(RwStream* stream,
                                            uint8** nextFree,
                                            RpWorld* world,
                                            uint32 format) {
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, nullptr, &version))
        return nullptr;
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    RpWorldChunkInfoSector chunkInfo;
    if (RwStreamRead(stream, &chunkInfo, 0x2C) != 0x2C)
        return nullptr;
    RwMemNative32(&chunkInfo, 0x2C);
    RwMemFloat32ToReal(&chunkInfo.inf, 12);
    RwMemFloat32ToReal(&chunkInfo.sup, 12);

    // Quirk: cursor advanced before the null check.
    auto* sector = reinterpret_cast<RpWorldSector*>(*nextFree);
    *nextFree += RegistrySizeOfStruct(&sectorTKList);
    if (!sector) {
        SetError(_rwerror(0x80000013,
                          RegistrySizeOfStruct(&sectorTKList)));
        return nullptr;
    }
    sector->type = -1;
    sector->tightBoundingBox.inf = chunkInfo.inf;
    sector->tightBoundingBox.sup = chunkInfo.sup;
    sector->matListWindowBase =
        static_cast<uint16>(chunkInfo.matListWindowBase);
    sector->numPolygons = static_cast<uint16>(chunkInfo.numPolygons);
    sector->numVertices = static_cast<uint16>(chunkInfo.numVertices);
    std::memset(&sector->polygons, 0, 0x68);
    sector->mesh = nullptr;
    sector->pipeline = nullptr;
    sector->collAtomicsInWorldSector.link.next =
        &sector->collAtomicsInWorldSector.link;
    sector->collAtomicsInWorldSector.link.prev =
        &sector->collAtomicsInWorldSector.link;
    sector->noCollAtomicsInWorldSector.link.next =
        &sector->noCollAtomicsInWorldSector.link;
    sector->noCollAtomicsInWorldSector.link.prev =
        &sector->noCollAtomicsInWorldSector.link;
    sector->lightsInWorldSector.link.next =
        &sector->lightsInWorldSector.link;
    sector->lightsInWorldSector.link.prev =
        &sector->lightsInWorldSector.link;

    if (!IsNative(world)) {
        const int32 numVertices = chunkInfo.numVertices;
        if (numVertices) {
            auto* vertices = reinterpret_cast<RwV3d*>(*nextFree);
            *nextFree += numVertices * 12;
            sector->vertices = vertices;
            if (!vertices) {
                SetError(_rwerror(0x80000013, numVertices * 12));
                return nullptr;
            }
            if (!RwStreamReadReal(
                    stream, reinterpret_cast<float*>(vertices),
                    static_cast<uint32>(numVertices * 12)))
                return nullptr;
            if (format & 0x10u) {
                auto* normals = reinterpret_cast<RwV3d*>(*nextFree);
                *nextFree += numVertices * 4;
                sector->normals = normals;
                if (!normals) {
                    SetError(_rwerror(0x80000013, numVertices * 4));
                    return nullptr;
                }
                if (RwStreamRead(stream, normals,
                                 static_cast<uint32>(
                                     numVertices * 4)) !=
                    static_cast<uint32>(numVertices * 4))
                    return nullptr;
            }
            if (format & 0x8u) {
                auto* preLit = reinterpret_cast<RwRGBA*>(*nextFree);
                *nextFree += numVertices * 4;
                sector->preLitLum = preLit;
                if (!preLit) {
                    SetError(_rwerror(0x80000013, numVertices * 4));
                    return nullptr;
                }
                // Quirk: only a zero return is an error here.
                if (!RwStreamRead(stream, preLit,
                                  static_cast<uint32>(
                                      numVertices * 4)))
                    return nullptr;
            }
            for (int32 i = 0; i < world->numTexCoordSets; ++i) {
                auto* texCoords =
                    reinterpret_cast<RwTexCoords*>(*nextFree);
                *nextFree += static_cast<int64>(sector->numVertices) * 8;
                sector->texCoords[i] = texCoords;
                if (!texCoords) {
                    SetError(_rwerror(0x80000013,
                                      sector->numVertices * 8));
                    return nullptr;
                }
                if (!RwStreamReadReal(
                        stream, reinterpret_cast<float*>(texCoords),
                        static_cast<uint32>(sector->numVertices * 8)))
                    return nullptr;
            }
        }
        const int32 numPolygons = chunkInfo.numPolygons;
        if (numPolygons) {
            auto* polygons = reinterpret_cast<RpPolygon*>(*nextFree);
            *nextFree += numPolygons * 8;
            sector->polygons = polygons;
            if (!polygons) {
                SetError(_rwerror(0x80000013, numPolygons * 8));
                return nullptr;
            }
            // Old versions store 4 bytes per polygon.
            const uint32 readSize =
                (version >> 10) < 0xC1u
                    ? static_cast<uint32>(numPolygons * 4)
                    : static_cast<uint32>(numPolygons * 8);
            if (RwStreamRead(stream, polygons, readSize) != readSize)
                return nullptr;
            if (version >= 0x300400u) {
                RwMemNative16(polygons,
                              static_cast<uint32>(numPolygons * 8));
            } else {
                // Expand uint8 indices to uint16. Quirk: the
                // malloc result is not checked before memcpy.
                auto* temp = static_cast<uint8*>(EngineFn<MallocFn>(
                    0x248)(static_cast<uint64>(sector->numPolygons) *
                           4));
                std::memcpy(temp, polygons,
                            static_cast<uint32>(sector->numPolygons) *
                                4);
                auto* dst = reinterpret_cast<uint16*>(polygons);
                for (int32 i = 0; i < sector->numPolygons; ++i)
                    for (int32 j = 0; j < 4; ++j)
                        dst[i * 4 + j] = temp[i * 4 + j];
                EngineFn<FreeFn>(0x250)(temp);
            }
        }
    }

    _rwPluginRegistryInitObject(&sectorTKList, sector);
    lastSeenSectRightsPluginId = 0;
    lastSeenSectExtraData = 0;
    if (!_rwPluginRegistryReadDataChunks(&sectorTKList, stream,
                                         sector))
        return nullptr;
    if (lastSeenSectRightsPluginId)
        _rwPluginRegistryInvokeRights(
            &sectorTKList,
            static_cast<uint32>(lastSeenSectRightsPluginId), sector,
            static_cast<uint32>(lastSeenSectExtraData));
    return sector;
}

// 0x2B949C (file-static)
static RpPlaneSector* RWBINWORLD_NOINLINE PlaneSectorStreamRead(RwStream* stream,
                                            uint8** nextFree,
                                            RpWorld* world,
                                            uint32 format) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    RpPlaneSectorChunkInfo chunkInfo;
    std::memset(&chunkInfo, 0, sizeof(chunkInfo));
    // Quirk: length read into the 0x18 struct unchecked.
    if (RwStreamRead(stream, &chunkInfo, length) != length)
        return nullptr;
    RwMemNative32(&chunkInfo, 0x18);
    RwMemFloat32ToReal(&chunkInfo.value, 4);
    RwMemFloat32ToReal(&chunkInfo.leftValue, 4);
    RwMemFloat32ToReal(&chunkInfo.rightValue, 4);

    auto* plane = reinterpret_cast<RpPlaneSector*>(*nextFree);
    *nextFree += 0x20;
    if (!plane) {
        SetError(_rwerror(0x80000013, 0x20));
        return nullptr;
    }
    plane->type = chunkInfo.type;
    plane->value = chunkInfo.value;
    if (format & 0x40000000u) {
        plane->leftValue = chunkInfo.leftValue;
        plane->rightValue = chunkInfo.rightValue;
    } else {
        plane->leftValue = chunkInfo.value;
        plane->rightValue = chunkInfo.value;
    }

    const RwBool isWorld[2] = {chunkInfo.leftIsWorldSector,
                               chunkInfo.rightIsWorldSector};
    RpSector** subTree[2] = {&plane->leftSubTree,
                             &plane->rightSubTree};
    for (int32 i = 0; i < 2; ++i) {
        if (!RwStreamFindChunk(stream, isWorld[i] ? 9 : 0x0A, nullptr,
                               &version))
            return nullptr;
        if (BadChunkVersion(version)) {
            SetError(_rwerror(0x80000004));
            return nullptr;
        }
        *subTree[i] = isWorld[i]
            ? reinterpret_cast<RpSector*>(WorldSectorStreamRead(
                  stream, nextFree, world, format))
            : reinterpret_cast<RpSector*>(PlaneSectorStreamRead(
                  stream, nextFree, world, format));
        if (!*subTree[i])
            return nullptr;
    }
    return plane;
}

// ---- chunk info read ------------------------------------------
// 0x2B9758
RpWorldChunkInfoSector* _rpWorldSectorChunkInfoRead(
    RwStream* stream, RpWorldChunkInfoSector* chunkInfo,
    int32* bytesRead) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    std::memset(chunkInfo, 0, sizeof(*chunkInfo));
    if (RwStreamRead(stream, chunkInfo, 0x2C) != 0x2C)
        return nullptr;
    *bytesRead = static_cast<int32>(length) + 12;
    RwStreamSkip(stream, length - 0x2C);
    RwMemNative32(chunkInfo, 0x2C);
    RwMemFloat32ToReal(&chunkInfo->inf, 12);
    RwMemFloat32ToReal(&chunkInfo->sup, 12);
    return chunkInfo;
}

// 0x2B980C
RpPlaneSectorChunkInfo* _rpPlaneSectorChunkInfoRead(
    RwStream* stream, RpPlaneSectorChunkInfo* chunkInfo,
    int32* bytesRead) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    std::memset(chunkInfo, 0, sizeof(*chunkInfo));
    if (RwStreamRead(stream, chunkInfo, 0x18) != 0x18)
        return nullptr;
    *bytesRead = static_cast<int32>(length) + 12;
    RwStreamSkip(stream, length - 0x18);
    RwMemNative32(chunkInfo, 0x18);
    RwMemFloat32ToReal(&chunkInfo->value, 4);
    RwMemFloat32ToReal(&chunkInfo->leftValue, 4);
    RwMemFloat32ToReal(&chunkInfo->rightValue, 4);
    return chunkInfo;
}

// 0x2B98C4
RpWorldChunkInfo* _rpWorldChunkInfoRead(RwStream* stream,
                                        RpWorldChunkInfo* chunkInfo,
                                        int32* bytesRead) {
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    std::memset(chunkInfo, 0, sizeof(*chunkInfo));
    if (version > 0x34000u) {
        if (RwStreamRead(stream, chunkInfo, length) != length)
            return nullptr;
    } else {
        int32 old[13];
        std::memset(old, 0, sizeof(old));
        if (RwStreamRead(stream, old, length) != length)
            return nullptr;
        MapOldWorldChunkInfo(old, chunkInfo);
    }
    RwMemNative32(chunkInfo, 0x40);
    RwMemFloat32ToReal(&chunkInfo->boundingBox, 0x18);
    RwMemFloat32ToReal(&chunkInfo->invWorldOrigin, 12);
    *bytesRead = static_cast<int32>(length) + 12;
    return chunkInfo;
}

// ---- module open/close ----------------------------------------
// 0x2B9A14
void* _rpBinaryWorldClose(void* instance, int32 /*offset*/,
                          int32 /*size*/) {
    --binWorldModule.numInstances;
    return instance;
}

// 0x2B9A28
void* _rpBinaryWorldOpen(void* instance, int32 /*offset*/,
                         int32 /*size*/) {
    ++binWorldModule.numInstances;
    return instance;
}
