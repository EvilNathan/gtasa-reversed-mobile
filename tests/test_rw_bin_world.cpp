// Host tests for RwBinWorld (babinwor.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance + the baworld.cpp API + worldTKList from
// RwWorld.cpp) get weak out-of-line stubs at the front so the
// strong definitions win when linked together. Every other
// external is not reversed yet, so its recording stub below
// is strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwBinWorld.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <vector>

struct RwStream { int dummy; };
static RwStream g_streamObj;
static RwStream* const S = &g_streamObj;

// ---- weak stubs (already reversed elsewhere) ----------------
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;
__attribute__((weak)) alignas(8) unsigned char stub_worldTKList[0x20]
    asm("worldTKList") = {0xA8, 0, 0, 0, 0xA8, 0, 0, 0};

static int g_registerWorld = 0, g_unregisterWorld = 0;
static uint32 g_registerSize = 0;
static int g_destroyWorld = 0, g_unlockWorld = 0;
static bool g_unlockOk = true;
static int g_findBBox = 0, g_setupBBox = 0, g_setRenderCb = 0;
__attribute__((weak)) void _rpWorldRegisterWorld(RpWorld*,
                                                 uint32 size) {
    ++g_registerWorld;
    g_registerSize = size;
}
__attribute__((weak)) void _rpWorldUnregisterWorld(RpWorld*) {
    ++g_unregisterWorld;
}
__attribute__((weak)) RwBool RpWorldDestroy(RpWorld*) {
    ++g_destroyWorld;
    return 1;
}
__attribute__((weak)) RpWorld* RpWorldUnlock(RpWorld* world) {
    ++g_unlockWorld;
    return g_unlockOk ? world : nullptr;
}
__attribute__((weak)) RwBool _rpWorldFindBBox(RpWorld*,
                                              RwBBox* bbox) {
    ++g_findBBox;
    bbox->sup = {9, 9, 9};
    bbox->inf = {-9, -9, -9};
    return 1;
}
__attribute__((weak)) RpWorld* _rpWorldSetupSectorBoundingBoxes(
    RpWorld* world) {
    ++g_setupBBox;
    return world;
}
__attribute__((weak)) RpWorld* RpWorldSetSectorRenderCallBack(
    RpWorld* world, RpSectorRenderCallBack) {
    ++g_setRenderCb;
    return world;
}

// ---- strong recording stubs (not yet reversed) --------------
alignas(8) unsigned char stub_sectorTKList[0x20]
    asm("sectorTKList") = {0xE8, 0, 0, 0, 0xE8, 0, 0, 0};

struct FindResult { bool ok; uint32 length; uint32 version; };
static std::vector<FindResult> g_findQueue;
static std::vector<uint32> g_findTypes;
static std::vector<std::vector<uint8>> g_readQueue;
static std::vector<int32> g_readIntQueue;
static std::vector<int32> g_writtenInts;
static std::vector<std::vector<uint8>> g_writes;
static std::vector<uint32> g_writeRealSizes, g_readRealSizes;
static std::vector<uint32> g_writeInt16Sizes, g_skipSizes;
struct Header { int32 type; int32 size; uint32 version; uint32 build; };
static std::vector<Header> g_headers;
static int g_failHeaderAt = -1, g_failWriteAt = -1;
static int g_headerCalls = 0, g_writeCalls = 0;
static bool g_readIntFail = false, g_writeIntFail = false;
static bool g_readRealFail = false, g_writeRealFail = false;
static int32 g_pluginSizeWorld = 0, g_pluginSizeSector = 0;
static bool g_pluginWriteOk = true, g_pluginReadOk = true;
static std::function<void(const void*)> g_pluginReadHook;
struct RightsCall { const void* registry; uint32 id; void* object; uint32 extra; };
static std::vector<RightsCall> g_rightsCalls;
static int32 g_matListSize = 0;
static bool g_matListWriteOk = true, g_matListReadOk = true;
static RpMaterial** g_matListMaterials = nullptr;
static int32 g_matListNum = 0;
static int g_setTexture = 0;
static int32 g_rwerrorCode = 0, g_rwerrorArg = 0, g_rwerrorCalls = 0;
static RwError g_lastError{};
static int g_engineMalloc = 0, g_engineFree = 0;
static std::vector<void*> g_engineAllocd;

static void* EngineMalloc(uint64 size) {
    ++g_engineMalloc;
    void* p = std::malloc(size ? size : 1);
    g_engineAllocd.push_back(p);
    return p;
}
static void EngineFree(void* p) {
    ++g_engineFree;
    std::free(p);
}
alignas(8) static unsigned char g_engine[0x280];
static void Reset() {
    g_findQueue.clear(); g_findTypes.clear(); g_readQueue.clear();
    g_readIntQueue.clear(); g_writtenInts.clear(); g_writes.clear();
    g_writeRealSizes.clear(); g_readRealSizes.clear();
    g_writeInt16Sizes.clear(); g_skipSizes.clear();
    g_headers.clear(); g_rightsCalls.clear();
    g_failHeaderAt = g_failWriteAt = -1;
    g_headerCalls = g_writeCalls = 0;
    g_readIntFail = g_writeIntFail = false;
    g_readRealFail = g_writeRealFail = false;
    g_pluginSizeWorld = g_pluginSizeSector = 0;
    g_pluginWriteOk = g_pluginReadOk = true;
    g_pluginReadHook = nullptr;
    g_matListSize = 0;
    g_matListWriteOk = g_matListReadOk = true;
    g_matListMaterials = nullptr; g_matListNum = 0;
    g_setTexture = 0;
    g_rwerrorCode = g_rwerrorArg = g_rwerrorCalls = 0;
    g_lastError = {};
    g_registerWorld = g_unregisterWorld = 0; g_registerSize = 0;
    g_destroyWorld = g_unlockWorld = 0; g_unlockOk = true;
    g_findBBox = g_setupBBox = g_setRenderCb = 0;
    g_engineMalloc = g_engineFree = 0;
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&EngineMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&EngineFree);
    stub_RwEngineInstance = g_engine;
}

RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32* length,
                         uint32* version) {
    g_findTypes.push_back(type);
    assert(!g_findQueue.empty());
    FindResult r = g_findQueue.front();
    g_findQueue.erase(g_findQueue.begin());
    if (length) *length = r.length;
    if (version) *version = r.version;
    return r.ok;
}
uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    assert(!g_readQueue.empty());
    auto blob = g_readQueue.front();
    g_readQueue.erase(g_readQueue.begin());
    uint32 n = blob.size() < length ? (uint32)blob.size() : length;
    std::memcpy(buffer, blob.data(), n);
    return n == length ? length : n;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    if (g_writeCalls++ == g_failWriteAt)
        return nullptr;
    const auto* p = static_cast<const uint8*>(buffer);
    g_writes.emplace_back(p, p + length);
    return stream;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes) {
    assert(numBytes == 4);
    if (g_readIntFail || g_readIntQueue.empty())
        return nullptr;
    *ints = g_readIntQueue.front();
    g_readIntQueue.erase(g_readIntQueue.begin());
    return stream;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes) {
    assert(numBytes == 4);
    if (g_writeIntFail)
        return nullptr;
    g_writtenInts.push_back(*ints);
    return stream;
}
RwStream* RwStreamWriteInt16(RwStream* stream, const int16*,
                             uint32 numBytes) {
    g_writeInt16Sizes.push_back(numBytes);
    return stream;
}
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes) {
    g_readRealSizes.push_back(numBytes);
    if (g_readRealFail)
        return nullptr;
    for (uint32 i = 0; i < numBytes / 4; ++i)
        reals[i] = 100.0f + (float)i;
    return stream;
}
RwStream* RwStreamWriteReal(RwStream* stream, const float*,
                            uint32 numBytes) {
    g_writeRealSizes.push_back(numBytes);
    return g_writeRealFail ? nullptr : stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    g_skipSizes.push_back(offset);
    return stream;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 build) {
    g_headers.push_back({type, size, version, build});
    if (g_headerCalls++ == g_failHeaderAt)
        return nullptr;
    return stream;
}
void* RwMemNative16(void* mem, uint32) { return mem; }
void* RwMemNative32(void* mem, uint32) { return mem; }
void* RwMemLittleEndian32(void* mem, uint32) { return mem; }
void* RwMemRealToFloat32(void* mem, uint32) { return mem; }
void* RwMemFloat32ToReal(void* mem, uint32) { return mem; }
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void*) {
    return registry == reinterpret_cast<const RwPluginRegistry*>(
                           stub_worldTKList)
               ? g_pluginSizeWorld
               : g_pluginSizeSector;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry*, RwStream* stream, const void*) {
    return g_pluginWriteOk ? stream : nullptr;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void*) {
    if (g_pluginReadHook)
        g_pluginReadHook(registry);
    return g_pluginReadOk ? stream : nullptr;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry*, void*) {}
void _rwPluginRegistryInvokeRights(const RwPluginRegistry* registry,
                                   uint32 pluginID, void* object,
                                   uint32 extraData) {
    g_rightsCalls.push_back({registry, pluginID, object, extraData});
}
int32 _rpMaterialListStreamGetSize(const RpMaterialList*) {
    return g_matListSize;
}
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream*) {
    return g_matListWriteOk ? matList : nullptr;
}
RpMaterialList* _rpMaterialListStreamRead(RwStream*,
                                          RpMaterialList* matList) {
    if (!g_matListReadOk)
        return nullptr;
    matList->materials = g_matListMaterials;
    matList->numMaterials = g_matListNum;
    matList->space = g_matListNum;
    return matList;
}
RpMaterial* RpMaterialSetTexture(RpMaterial* material, RwTexture*) {
    ++g_setTexture;
    return material;
}
int32 _rwerror(int32 code, ...) {
    va_list args;
    va_start(args, code);
    g_rwerrorArg = va_arg(args, int32);
    va_end(args);
    g_rwerrorCode = code;
    ++g_rwerrorCalls;
    return code;
}
void RwErrorSet(RwError* error) { g_lastError = *error; }

// ---- fixtures -------------------------------------------------
static RpWorldSector g_sector;
static RpWorld g_world;
static RwV3d g_verts[4];
static uint8 g_normals[16];
static RwRGBA g_prelit[4];
static RwTexCoords g_tex[4];
static RpPolygon g_polys[2];
alignas(8) static unsigned char g_pipeline[0x48];

static void MakeWorld(uint32 flags = 0x1Cu) {
    std::memset(&g_sector, 0, sizeof(g_sector));
    std::memset(&g_world, 0, sizeof(g_world));
    std::memset(g_pipeline, 0, sizeof(g_pipeline));
    g_sector.type = -1;
    g_sector.vertices = g_verts;
    g_sector.normals = reinterpret_cast<RwV3d*>(g_normals);
    g_sector.preLitLum = g_prelit;
    g_sector.texCoords[0] = g_tex;
    g_sector.polygons = g_polys;
    g_sector.numVertices = 4;
    g_sector.numPolygons = 2;
    g_sector.matListWindowBase = 3;
    g_sector.tightBoundingBox.sup = {1, 2, 3};
    g_sector.tightBoundingBox.inf = {-1, -2, -3};
    g_sector.pipeline =
        reinterpret_cast<RxPipeline*>(g_pipeline);
    g_world.flags = flags;
    g_world.numTexCoordSets = 1;
    g_world.rootSector = reinterpret_cast<RpSector*>(&g_sector);
    g_world.worldOrigin = {10, 20, 30};
    g_world.boundingBox.sup = {5, 6, 7};
    g_world.boundingBox.inf = {-5, -6, -7};
    g_world.pipeline = reinterpret_cast<RxPipeline*>(g_pipeline);
    *reinterpret_cast<int32*>(g_pipeline + 0x40) = 0x509;
    *reinterpret_cast<int32*>(g_pipeline + 0x44) = 0x77;
}
template <typename T>
static std::vector<uint8> Blob(const T& v) {
    const auto* p = reinterpret_cast<const uint8*>(&v);
    return {p, p + sizeof(T)};
}

int main() {
    // Rights: read (length 4 vs 8, failure), write, size.
    Reset(); MakeWorld();
    g_readIntQueue = {0x111};
    assert(_rpReadWorldRights(S, 4, &g_world, 0, 8) == S);
    assert(g_readIntQueue.empty());
    g_readIntQueue = {0x222, 0x333};
    assert(_rpReadSectRights(S, 8, &g_sector, 0, 8) == S);
    g_readIntFail = true;
    assert(_rpReadWorldRights(S, 8, &g_world, 0, 8) == nullptr);
    Reset(); MakeWorld();
    assert(_rpWriteWorldRights(S, 8, &g_world, 0, 8) == S);
    assert((g_writtenInts == std::vector<int32>{0x509, 0x77}));
    assert(_rpWriteSectRights(S, 8, &g_sector, 0, 8) == S);
    assert(_rpSizeWorldRights(&g_world, 0, 8) == 8);
    assert(_rpSizeSectRights(&g_sector, 0, 8) == 8);
    *reinterpret_cast<int32*>(g_pipeline + 0x40) = 0;
    assert(_rpSizeWorldRights(&g_world, 0, 8) == 0);
    g_world.pipeline = nullptr;
    assert(_rpSizeWorldRights(&g_world, 0, 8) == 0);
    g_sector.pipeline = nullptr;
    assert(_rpSizeSectRights(&g_sector, 0, 8) == 0);

    // StreamGetSize: single sector, then native, then plane.
    Reset(); MakeWorld(); // flags 0x1C: tex+prelit+normals
    g_matListSize = 100; g_pluginSizeWorld = 7; g_pluginSizeSector = 5;
    // inner = 0x2C + 4*12 + (1*4+2)*8 + 4*4 + 4*4 = 172
    assert(RpWorldStreamGetSize(&g_world) == 100 + 172 + 0x18 + 5 + 7 + 0x70);
    MakeWorld(0x0100001Cu);
    assert(RpWorldStreamGetSize(&g_world) == 100 + 0x44 + 5 + 7 + 0x70);
    RpPlaneSector plane{};
    RpWorldSector sector2 = g_sector;
    plane.type = 0;
    plane.leftSubTree = reinterpret_cast<RpSector*>(&g_sector);
    plane.rightSubTree = reinterpret_cast<RpSector*>(&sector2);
    MakeWorld();
    g_world.rootSector = reinterpret_cast<RpSector*>(&plane);
    assert(RpWorldStreamGetSize(&g_world) ==
           100 + 2 * (172 + 0x18 + 5) + 0x3C + 7 + 0x70);

    // StreamWrite single sector.
    Reset(); MakeWorld();
    g_matListSize = 100; g_pluginSizeWorld = 7; g_pluginSizeSector = 5;
    assert(RpWorldStreamWrite(&g_world, S) == &g_world);
    assert(g_headers.size() == 4);
    assert(g_headers[0].type == 0x0B &&
           g_headers[0].version == 0x00036003u &&
           g_headers[0].build == 0xFFFFu);
    assert(g_headers[1].type == 1 && g_headers[1].size == 0x40);
    assert(g_headers[2].type == 9 &&
           g_headers[2].size == 172 + 0x18 + 5);
    assert(g_headers[3].type == 1 && g_headers[3].size == 172);
    assert(g_writes.size() == 4); // chunkInfo, sectorInfo, normals, prelit
    RpWorldChunkInfo info;
    std::memcpy(&info, g_writes[0].data(), sizeof(info));
    assert(info.rootIsWorldSector == 1);
    assert(info.invWorldOrigin.x == -10 && info.invWorldOrigin.z == -30);
    assert(info.numPolygons == 2 && info.numVertices == 4);
    assert(info.numPlaneSectors == 0 && info.numWorldSectors == 1);
    assert(info.colSectorSize == 0);
    assert(info.format == (int32)(0x1Cu | (1u << 16) | 0x40000000u));
    assert(info.boundingBox.sup.y == 6 && info.boundingBox.inf.z == -7);
    RpWorldChunkInfoSector sinfo;
    std::memcpy(&sinfo, g_writes[1].data(), sizeof(sinfo));
    assert(sinfo.matListWindowBase == 3 && sinfo.numPolygons == 2);
    assert(sinfo.inf.x == -1 && sinfo.sup.z == 3);
    assert(sinfo.collSectorPresent == 0 && sinfo.unused == 0);
    assert((g_writeRealSizes == std::vector<uint32>{48, 32}));
    assert((g_writeInt16Sizes == std::vector<uint32>{16}));
    // Header failure and plugin failure return null.
    Reset(); MakeWorld(); g_failHeaderAt = 0;
    assert(RpWorldStreamWrite(&g_world, S) == nullptr);
    Reset(); MakeWorld(); g_pluginWriteOk = false;
    assert(RpWorldStreamWrite(&g_world, S) == nullptr);
    // Native sector: no payload writes.
    Reset(); MakeWorld(0x0100001Cu);
    assert(RpWorldStreamWrite(&g_world, S) == &g_world);
    assert(g_writes.size() == 2 && g_writeRealSizes.empty());
    assert(g_headers[3].size == 0x2C);

    // StreamWrite plane tree.
    Reset(); MakeWorld();
    plane = {}; sector2 = g_sector;
    plane.type = 4; plane.value = 1.5f;
    plane.leftValue = 1.0f; plane.rightValue = 2.0f;
    plane.leftSubTree = reinterpret_cast<RpSector*>(&g_sector);
    plane.rightSubTree = reinterpret_cast<RpSector*>(&sector2);
    g_world.rootSector = reinterpret_cast<RpSector*>(&plane);
    assert(RpWorldStreamWrite(&g_world, S) == &g_world);
    assert(g_headers[2].type == 0x0A && g_headers[3].size == 0x18);
    RpWorldChunkInfo pinfo;
    std::memcpy(&pinfo, g_writes[0].data(), sizeof(pinfo));
    assert(pinfo.rootIsWorldSector == 0);
    assert(pinfo.numPlaneSectors == 1 && pinfo.numWorldSectors == 2);
    assert(pinfo.numVertices == 8 && pinfo.numPolygons == 4);
    RpPlaneSectorChunkInfo plinfo;
    std::memcpy(&plinfo, g_writes[1].data(), sizeof(plinfo));
    assert(plinfo.type == 4 && plinfo.value == 1.5f);
    assert(plinfo.leftIsWorldSector == 1 &&
           plinfo.rightIsWorldSector == 1);
    assert(plinfo.leftValue == 1.0f && plinfo.rightValue == 2.0f);

    // StreamRead happy path, single sector, current version.
    Reset();
    RpWorldChunkInfo rinfo{};
    rinfo.rootIsWorldSector = 1;
    rinfo.invWorldOrigin = {-10, -20, -30};
    rinfo.numPolygons = 2; rinfo.numVertices = 4;
    rinfo.numPlaneSectors = 0; rinfo.numWorldSectors = 1;
    rinfo.format = (int32)(0x1Cu | (1u << 16) | 0x40000000u);
    rinfo.boundingBox.sup = {5, 6, 7};
    rinfo.boundingBox.inf = {-5, -6, -7};
    RpWorldChunkInfoSector rsinfo{};
    rsinfo.matListWindowBase = 3; rsinfo.numPolygons = 2;
    rsinfo.numVertices = 4;
    rsinfo.inf = {-1, -2, -3}; rsinfo.sup = {1, 2, 3};
    RpMaterial material{};
    material.texture = reinterpret_cast<RwTexture*>(0x1234);
    RpMaterial* materials[1] = {&material};
    g_matListMaterials = materials; g_matListNum = 1;
    g_findQueue = {{true, 0x40, 0x36003}, {true, 0, 0x36003},
                   {true, 0, 0x36003}, {true, 0, 0x36003}};
    g_readQueue = {Blob(rinfo), Blob(rsinfo),
                   std::vector<uint8>(16, 0xAB),
                   std::vector<uint8>(16, 0xCD),
                   std::vector<uint8>(16, 0x01)};
    g_readIntQueue = {0x509, 0x77};
    g_pluginReadHook = [](const void* registry) {
        // Simulate the registry dispatching the rights chunk
        // (world registry only; the sector read comes first).
        if (registry == stub_worldTKList)
            _rpReadWorldRights(S, 8, nullptr, 0, 8);
    };
    RpWorld* world = RpWorldStreamRead(S);
    assert(world != nullptr);
    assert((g_findTypes == std::vector<uint32>{1, 8, 9, 1}));
    assert(world->flags == (uint32)rinfo.format);
    assert(world->renderOrder == 2 && world->numTexCoordSets == 1);
    assert(world->worldOrigin.x == 10 && world->worldOrigin.z == 30);
    assert(world->boundingBox.sup.y == 6 && g_findBBox == 0);
    assert(g_registerWorld == 1 && g_setupBBox == 1 &&
           g_setRenderCb == 1 && g_setTexture == 1);
    assert(world->clumpList.link.next == &world->clumpList.link);
    assert(world->currentClumpLink == &world->clumpList.link);
    auto* rsector = reinterpret_cast<RpWorldSector*>(world->rootSector);
    assert(rsector->type == -1 && rsector->numVertices == 4);
    assert(rsector->numPolygons == 2 &&
           rsector->matListWindowBase == 3);
    assert(rsector->tightBoundingBox.sup.z == 3);
    assert(rsector->vertices[0].x == 100.0f);
    assert(reinterpret_cast<uint8*>(rsector->normals)[0] == 0xAB);
    assert(rsector->preLitLum[0].r == 0xCD);
    assert(rsector->texCoords[0][0].u == 100.0f);
    assert(reinterpret_cast<uint8*>(rsector->polygons)[0] == 0x01);
    assert(rsector->collAtomicsInWorldSector.link.next ==
           &rsector->collAtomicsInWorldSector.link);
    assert(g_rightsCalls.size() == 1 &&
           g_rightsCalls[0].id == 0x509 &&
           g_rightsCalls[0].extra == 0x77 &&
           g_rightsCalls[0].object == world);
    assert(g_unlockWorld == 1 && g_destroyWorld == 0);
    std::free(world);

    // StreamRead old version: 0x34 chunk, FindBBox, old polygons.
    Reset();
    int32 old[13] = {};
    old[0] = 1;
    float inv[3] = {-1, -2, -3};
    std::memcpy(old + 1, inv, 12);
    old[7] = 1; old[8] = 2; old[9] = 0; old[10] = 1;
    old[11] = 0; old[12] = 0x04; // textured, ntc from bit2 = 1
    RpWorldChunkInfoSector osinfo{};
    osinfo.numPolygons = 1; osinfo.numVertices = 2;
    g_findQueue = {{true, 0x34, 0x34000}, {true, 0, 0x34000},
                   {true, 0, 0x34000}, {true, 0, 0x34000}};
    std::vector<uint8> oldBlob((uint8*)old, (uint8*)old + 0x34);
    g_readQueue = {oldBlob, Blob(osinfo),
                   std::vector<uint8>{7, 8, 9, 10, 0, 0, 0, 0}}; // read np*8, expand first np*4
    world = RpWorldStreamRead(S);
    assert(world != nullptr);
    assert(world->numTexCoordSets == 1 && g_findBBox == 1);
    assert(world->boundingBox.sup.x == 9);
    rsector = reinterpret_cast<RpWorldSector*>(world->rootSector);
    auto* opoly = reinterpret_cast<uint16*>(rsector->polygons);
    assert(opoly[0] == 7 && opoly[1] == 8 && opoly[2] == 9 &&
           opoly[3] == 10);
    std::free(world);

    // StreamRead failures.
    Reset();
    g_findQueue = {{false, 0, 0}};
    assert(RpWorldStreamRead(S) == nullptr && g_rwerrorCalls == 0);
    Reset();
    g_findQueue = {{true, 0x40, 0x10000}};
    assert(RpWorldStreamRead(S) == nullptr);
    assert(g_lastError.errorCode == (int32)0x80000004);
    Reset();
    rinfo.colSectorSize = 1;
    g_findQueue = {{true, 0x40, 0x36003}};
    g_readQueue = {Blob(rinfo)};
    assert(RpWorldStreamRead(S) == nullptr);
    assert(g_lastError.errorCode == (int32)0x80000004);
    rinfo.colSectorSize = 0;
    // MatList chunk version error: world leaked (no free/unregister).
    Reset();
    g_findQueue = {{true, 0x40, 0x36003}, {true, 0, 0x10000}};
    g_readQueue = {Blob(rinfo)};
    assert(RpWorldStreamRead(S) == nullptr);
    assert(g_unregisterWorld == 0 && g_engineFree == 0);
    std::free(g_engineAllocd.back());
    // MatList read failure: unregister + free.
    Reset(); g_matListReadOk = false;
    g_findQueue = {{true, 0x40, 0x36003}, {true, 0, 0x36003}};
    g_readQueue = {Blob(rinfo)};
    assert(RpWorldStreamRead(S) == nullptr);
    assert(g_unregisterWorld == 1 && g_engineFree == 1);
    // Unlock failure: destroy, return null.
    Reset(); g_unlockOk = false;
    g_findQueue = {{true, 0x40, 0x36003}, {true, 0, 0x36003},
                   {true, 0, 0x36003}, {true, 0, 0x36003}};
    g_readQueue = {Blob(rinfo), Blob(rsinfo),
                   std::vector<uint8>(16, 0), std::vector<uint8>(16, 0),
                   std::vector<uint8>(16, 0)};
    assert(RpWorldStreamRead(S) == nullptr && g_destroyWorld == 1);
    std::free(g_engineAllocd.front()); // the world block

    // StreamRead plane root, format without 0x40000000.
    Reset();
    RpWorldChunkInfo prinfo{};
    prinfo.rootIsWorldSector = 0;
    prinfo.numPlaneSectors = 1; prinfo.numWorldSectors = 2;
    prinfo.format = 0; // no payload flags, ntc 0
    RpPlaneSectorChunkInfo prplane{};
    prplane.type = 8; prplane.value = 2.5f;
    prplane.leftIsWorldSector = 1; prplane.rightIsWorldSector = 1;
    prplane.leftValue = 9; prplane.rightValue = 10;
    RpWorldChunkInfoSector emptySector{};
    g_findQueue = {{true, 0x40, 0x36003}, {true, 0, 0x36003},
                   {true, 0, 0x36003}, {true, 0x18, 0x36003},
                   {true, 0, 0x36003}, {true, 0, 0x36003},
                   {true, 0, 0x36003}, {true, 0, 0x36003}};
    g_readQueue = {Blob(prinfo), Blob(prplane), Blob(emptySector),
                   Blob(emptySector)};
    world = RpWorldStreamRead(S);
    assert(world != nullptr);
    auto* rplane = reinterpret_cast<RpPlaneSector*>(world->rootSector);
    assert(rplane->type == 8 && rplane->value == 2.5f);
    assert(rplane->leftValue == 2.5f && rplane->rightValue == 2.5f);
    assert(rplane->leftSubTree->type == -1 &&
           rplane->rightSubTree->type == -1);
    std::free(world);

    // ChunkInfo reads.
    Reset();
    RpWorldChunkInfoSector cinfo{};
    int32 bytesRead = 0;
    g_findQueue = {{true, 0x40, 0}};
    g_readQueue = {Blob(rsinfo)};
    assert(_rpWorldSectorChunkInfoRead(S, &cinfo, &bytesRead) ==
           &cinfo);
    assert(bytesRead == 0x40 + 12);
    assert((g_skipSizes == std::vector<uint32>{0x40 - 0x2C}));
    assert(cinfo.numVertices == 4 && cinfo.sup.z == 3);
    Reset();
    RpPlaneSectorChunkInfo cpinfo{};
    g_findQueue = {{true, 0x18, 0}};
    g_readQueue = {Blob(prplane)};
    assert(_rpPlaneSectorChunkInfoRead(S, &cpinfo, &bytesRead) ==
           &cpinfo);
    assert(bytesRead == 0x18 + 12 && cpinfo.leftValue == 9);
    Reset();
    RpWorldChunkInfo cwinfo{};
    g_findQueue = {{true, 0x40, 0x36003}};
    g_readQueue = {Blob(rinfo)};
    assert(_rpWorldChunkInfoRead(S, &cwinfo, &bytesRead) == &cwinfo);
    assert(bytesRead == 0x40 + 12 && cwinfo.numVertices == 4);
    Reset();
    g_findQueue = {{true, 0x34, 0x34000}};
    g_readQueue = {oldBlob};
    assert(_rpWorldChunkInfoRead(S, &cwinfo, &bytesRead) == &cwinfo);
    assert(cwinfo.numPolygons == 1 && cwinfo.boundingBox.sup.x == 0);
    Reset();
    g_findQueue = {{false, 0, 0}};
    assert(_rpWorldChunkInfoRead(S, &cwinfo, &bytesRead) == nullptr);

    // Module open/close return the instance unchanged.
    int marker = 0;
    assert(_rpBinaryWorldOpen(&marker, 0, 0) == &marker);
    assert(_rpBinaryWorldClose(&marker, 0, 0) == &marker);

    std::printf("test_rw_bin_world: all passed\n");
    return 0;
}
