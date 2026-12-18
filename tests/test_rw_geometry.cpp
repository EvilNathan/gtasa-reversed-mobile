// Host tests for RwGeometry (bageomet.cpp). No device, no game
// process. None of the RenderWare externals this TU calls are
// reversed yet (ledger: unmapped), so they get strong recording
// fakes with the original mangled names.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwGeometry.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// ---- recording state ----
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }
static std::vector<std::string> g_order;
static bool g_failMalloc;
static bool g_failRealloc;
static bool g_failMatListInit;
static bool g_failBuildMeshCreate;
static bool g_failMeshOptimise;
static bool g_failAppendMaterial;
static bool g_failMeshHeaderForAll;
static bool g_failMatListStreamWrite;
static bool g_failMatListStreamRead;
static bool g_failPluginWrite;
static bool g_failPluginRead;
static int g_failChunkHeaderAt; // 1-based, 0 = never
static int g_failStreamWriteAt;
static int g_failStreamWriteRealAt;
static int32 g_pluginSize;
static int32 g_matListStreamSize;
static int32 g_lastErrorCode;
static int32 g_lastRwErrorArg;
static int32 g_lastRwErrorCode;
static void* g_lastRegistry;
static int32 g_lastRegistrySizeOfStruct;
static std::vector<uint64> g_mallocSizes;
static std::map<void*, uint64> g_allocSizes;
static void* g_lastFreedGeometryFields; // snapshot buffer below
static uint16 g_freedLocked;
static int16 g_freedRefCount;
static unsigned long long g_lastEmuDelete;
static std::vector<std::vector<int32>> g_addTriangles;
static uint32 g_lastOptimiseFlags;
static int32 g_lastBuildMeshTriangles;
static std::vector<std::vector<int64>> g_chunkHeaders;
static std::vector<unsigned char> g_written;
static std::vector<unsigned char> g_readSource;
static size_t g_readPos;
struct ChunkScript {
    RwBool result;
    uint32 length;
    uint32 version;
};
static std::vector<ChunkScript> g_chunks;
static size_t g_chunkPos;
static std::vector<std::pair<void*, uint32>> g_readRealCalls;
static const void* g_lastSurfaceProps;
static float g_lastSurfacePropsValues[3];
static uint32 g_lastSkip;

// ---- engine block ----
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;

static void* FakeMalloc(uint64 size) {
    Call("malloc");
    g_mallocSizes.push_back(size);
    if (g_failMalloc)
        return nullptr;
    void* mem = std::malloc(size ? size : 1);
    std::memset(mem, 0xAB, size ? size : 1);
    g_allocSizes[mem] = size;
    return mem;
}
static void* FakeFree(void* mem) {
    Call("free");
    if (mem == g_lastFreedGeometryFields) {
        g_freedLocked = At<uint16>(mem, 0x14);
        g_freedRefCount = At<int16>(mem, 0x16);
    }
    g_allocSizes.erase(mem);
    std::free(mem);
    return reinterpret_cast<void*>(static_cast<uint64>(7));
}
static void* FakeRealloc(void* mem, uint64 size) {
    Call("realloc");
    g_mallocSizes.push_back(size);
    if (g_failRealloc)
        return nullptr;
    void* next = std::malloc(size ? size : 1);
    std::memset(next, 0xAB, size ? size : 1);
    uint64 oldSize = g_allocSizes[mem];
    std::memcpy(next, mem, oldSize < size ? oldSize : size);
    g_allocSizes.erase(mem);
    std::free(mem);
    g_allocSizes[next] = size;
    return next;
}
static void InstallEngine() {
    At<void*>(g_engine, 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(g_engine, 0x250) =
        reinterpret_cast<void*>(&FakeFree);
    At<void*>(g_engine, 0x258) =
        reinterpret_cast<void*>(&FakeRealloc);
}
static void Reset() {
    g_calls.clear();
    g_order.clear();
    g_failMalloc = g_failRealloc = g_failMatListInit = false;
    g_failBuildMeshCreate = g_failMeshOptimise = false;
    g_failAppendMaterial = g_failMeshHeaderForAll = false;
    g_failMatListStreamWrite = g_failMatListStreamRead = false;
    g_failPluginWrite = g_failPluginRead = false;
    g_failChunkHeaderAt = g_failStreamWriteAt = 0;
    g_failStreamWriteRealAt = 0;
    g_pluginSize = 0;
    g_matListStreamSize = 0;
    g_lastErrorCode = g_lastRwErrorArg = g_lastRwErrorCode = 0;
    g_mallocSizes.clear();
    g_addTriangles.clear();
    g_chunkHeaders.clear();
    g_written.clear();
    g_readSource.clear();
    g_readPos = 0;
    g_chunks.clear();
    g_chunkPos = 0;
    g_readRealCalls.clear();
    g_lastSurfaceProps = nullptr;
    InstallEngine();
}

// ---- external fakes (original mangling) ----
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 num, const RwMatrixTag*) {
    Call("TransformPoints");
    for (int32 i = 0; i < num; i++)
        out[i] = {in[i].x + 1.0f, in[i].y, in[i].z};
    return out;
}
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in,
                             int32 num, const RwMatrixTag*) {
    Call("TransformVectors");
    for (int32 i = 0; i < num; i++)
        out[i] = in[i];
    return out;
}
RwV3d* _rwV3dNormalize(RwV3d* out, const RwV3d*) {
    Call("Normalize");
    return out;
}
RwBBox* RwBBoxCalculate(RwBBox* bbox, const RwV3d* verts,
                        int32 num) {
    Call("BBoxCalculate");
    RwV3d sup = {0, 0, 0}, inf = {0, 0, 0};
    if (num > 0) {
        sup = inf = verts[0];
        for (int32 i = 1; i < num; i++) {
            if (verts[i].x > sup.x) sup.x = verts[i].x;
            if (verts[i].y > sup.y) sup.y = verts[i].y;
            if (verts[i].z > sup.z) sup.z = verts[i].z;
            if (verts[i].x < inf.x) inf.x = verts[i].x;
            if (verts[i].y < inf.y) inf.y = verts[i].y;
            if (verts[i].z < inf.z) inf.z = verts[i].z;
        }
    }
    At<RwV3d>(bbox, 0x0) = sup;
    At<RwV3d>(bbox, 0xC) = inf;
    return bbox;
}
float _rwSqrt(float num) {
    Call("Sqrt");
    return std::sqrt(num);
}
void RwResourcesFreeResEntry(RwResEntry*) {
    Call("FreeResEntry");
    g_order.push_back("resEntry");
}
void emu_ArraysDelete(unsigned long long arrays) {
    Call("EmuArraysDelete");
    g_lastEmuDelete = arrays;
    g_order.push_back("emuDelete");
}
static unsigned char g_buildMeshStorage[16];
static unsigned char g_meshStorage[16];
RpBuildMesh* _rpBuildMeshCreate(uint32 numTriangles) {
    Call("BuildMeshCreate");
    g_lastBuildMeshTriangles = static_cast<int32>(numTriangles);
    if (g_failBuildMeshCreate)
        return nullptr;
    return reinterpret_cast<RpBuildMesh*>(g_buildMeshStorage);
}
RpMaterial* _rpMaterialListGetMaterial(
    const RpMaterialList* matList, int32 matIndex) {
    Call("GetMaterial");
    return At<RpMaterial* const*>(matList, 0x0)[matIndex];
}
RpBuildMesh* _rpBuildMeshAddTriangle(RpBuildMesh* buildMesh,
                                     RpMaterial* material,
                                     int32 v1, int32 v2, int32 v3) {
    Call("AddTriangle");
    g_addTriangles.push_back(
        {static_cast<int32>(
             reinterpret_cast<uint64>(material) & 0xFFFF),
         v1, v2, v3});
    return buildMesh;
}
RpMeshHeader* _rpMeshOptimise(RpBuildMesh*, uint32 flags) {
    Call("MeshOptimise");
    g_lastOptimiseFlags = flags;
    if (g_failMeshOptimise)
        return nullptr;
    return reinterpret_cast<RpMeshHeader*>(g_meshStorage);
}
RwBool _rpBuildMeshDestroy(RpBuildMesh*) {
    Call("BuildMeshDestroy");
    return 1;
}
RwBool _rpMeshDestroy(RpMeshHeader*) {
    Call("MeshDestroy");
    g_order.push_back("meshDestroy");
    return 1;
}
RpMaterialList* _rpMaterialListInitialize(
    RpMaterialList* matList) {
    Call("MatListInit");
    if (g_failMatListInit)
        return nullptr;
    std::memset(matList, 0, 0x10);
    return matList;
}
void _rpMaterialListDeinitialize(RpMaterialList*) {
    Call("MatListDeinit");
    g_order.push_back("matListDeinit");
}
int32 _rpMaterialListFindMaterialIndex(
    const RpMaterialList* matList, const RpMaterial* material) {
    Call("FindMaterial");
    int32 num = At<int32>(matList, 0x8);
    RpMaterial** materials = At<RpMaterial**>(matList, 0x0);
    for (int32 i = 0; i < num; i++)
        if (materials[i] == material)
            return i;
    return -1;
}
int32 _rpMaterialListAppendMaterial(RpMaterialList* matList,
                                    RpMaterial* material) {
    Call("AppendMaterial");
    if (g_failAppendMaterial)
        return -1;
    int32 num = At<int32>(matList, 0x8);
    At<RpMaterial**>(matList, 0x0)[num] = material;
    At<int32>(matList, 0x8) = num + 1;
    return num;
}
RpMeshHeader* _rpMeshHeaderForAllMeshes(RpMeshHeader* mesh,
                                        RpMeshCallBack,
                                        void*) {
    Call("MeshHeaderForAllMeshes");
    if (g_failMeshHeaderForAll)
        return nullptr;
    return mesh;
}
static void RecordRegistry(const RwPluginRegistry* registry) {
    g_lastRegistry = const_cast<RwPluginRegistry*>(registry);
    g_lastRegistrySizeOfStruct = At<int32>(registry, 0x0);
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32, uint32,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Call("RegistryAddPlugin");
    RecordRegistry(registry);
    return 0x40;
}
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32,
    RwPluginDataChunkReadCallBack,
    RwPluginDataChunkWriteCallBack,
    RwPluginDataChunkGetSizeCallBack) {
    Call("RegistryAddPluginStream");
    RecordRegistry(registry);
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32,
    RwPluginDataChunkAlwaysCallBack) {
    Call("RegistryAddAlwaysCB");
    RecordRegistry(registry);
    return 1;
}
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32) {
    Call("RegistryGetOffset");
    RecordRegistry(registry);
    return 0x50;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void*) {
    Call("RegistryInitObject");
    RecordRegistry(registry);
}
void _rwPluginRegistryDeInitObject(
    const RwPluginRegistry* registry, void*) {
    Call("RegistryDeInitObject");
    RecordRegistry(registry);
    g_order.push_back("registryDeInit");
}
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void*) {
    Call("RegistryGetSize");
    RecordRegistry(registry);
    return g_pluginSize;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void*) {
    Call("RegistryWriteChunks");
    RecordRegistry(registry);
    return g_failPluginWrite ? nullptr : stream;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void*) {
    Call("RegistryReadChunks");
    RecordRegistry(registry);
    return g_failPluginRead ? nullptr : stream;
}
int32 _rpMaterialListStreamGetSize(const RpMaterialList*) {
    Call("MatListStreamGetSize");
    return g_matListStreamSize;
}
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream*) {
    Call("MatListStreamWrite");
    return g_failMatListStreamWrite ? nullptr : matList;
}
RpMaterialList* _rpMaterialListStreamRead(RwStream*,
                                          RpMaterialList* matList) {
    Call("MatListStreamRead");
    if (g_failMatListStreamRead)
        return nullptr;
    static RpMaterial* materials[4] = {
        reinterpret_cast<RpMaterial*>(static_cast<uint64>(0x1001)),
        nullptr, nullptr, nullptr};
    At<RpMaterial**>(matList, 0x0) = materials;
    At<int32>(matList, 0x8) = 1;
    return matList;
}
void _rpMaterialSetDefaultSurfaceProperties(
    const RwSurfaceProperties* props) {
    Call("SetDefaultSurfaceProps");
    g_lastSurfaceProps = props;
    if (props)
        std::memcpy(g_lastSurfacePropsValues, props, 12);
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Call("WriteChunkHeader");
    g_chunkHeaders.push_back({type, size, version, buildNum});
    if (g_failChunkHeaderAt == Calls("WriteChunkHeader"))
        return nullptr;
    return stream;
}
RwBool RwStreamFindChunk(RwStream*, uint32, uint32* length,
                         uint32* version) {
    Call("FindChunk");
    if (g_chunkPos >= g_chunks.size())
        return 0;
    ChunkScript script = g_chunks[g_chunkPos++];
    if (length)
        *length = script.length;
    if (version)
        *version = script.version;
    return script.result;
}
uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    Call("StreamRead");
    size_t avail = g_readSource.size() - g_readPos;
    size_t n = avail < length ? avail : length;
    std::memcpy(buffer, g_readSource.data() + g_readPos, n);
    g_readPos += n;
    return static_cast<uint32>(n);
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Call("StreamWrite");
    if (g_failStreamWriteAt == Calls("StreamWrite"))
        return nullptr;
    const unsigned char* bytes =
        static_cast<const unsigned char*>(buffer);
    g_written.insert(g_written.end(), bytes, bytes + length);
    return stream;
}
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes) {
    Call("StreamReadReal");
    g_readRealCalls.push_back({reals, numBytes});
    size_t avail = g_readSource.size() - g_readPos;
    if (avail < numBytes)
        return nullptr;
    // The last morph target's verts/normals are uninitialized
    // heap bytes (quirk); never dereference the 0xAB pattern.
    if (reinterpret_cast<uint64>(reals) !=
        0xABABABABABABABABu)
        std::memcpy(reals, g_readSource.data() + g_readPos,
                    numBytes);
    g_readPos += numBytes;
    return stream;
}
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 numBytes) {
    Call("StreamWriteReal");
    if (g_failStreamWriteRealAt == Calls("StreamWriteReal"))
        return nullptr;
    if (reinterpret_cast<uint64>(reals) ==
        0xABABABABABABABABu) {
        // Uninitialized morph-target pointer (quirk).
        g_written.insert(g_written.end(), numBytes, 0);
        return stream;
    }
    const unsigned char* bytes =
        reinterpret_cast<const unsigned char*>(reals);
    g_written.insert(g_written.end(), bytes, bytes + numBytes);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    Call("StreamSkip");
    g_lastSkip = offset;
    g_readPos += offset;
    return stream;
}
void* RwMemLittleEndian32(void* mem, uint32) {
    Call("MemLittleEndian32");
    return mem;
}
void* RwMemNative32(void* mem, uint32) {
    Call("MemNative32");
    return mem;
}
void* RwMemRealToFloat32(void* mem, uint32) {
    Call("MemRealToFloat32");
    return mem;
}
void* RwMemFloat32ToReal(void* mem, uint32) {
    Call("MemFloat32ToReal");
    return mem;
}
void RwErrorSet(RwError* error) {
    Call("ErrorSet");
    g_lastErrorCode = At<int32>(error, 0x4);
    CHECK(At<int32>(error, 0x0) == 0);
}
int32 _rwerror(int32 code, ...) {
    Call("rwerror");
    g_lastRwErrorCode = code;
    va_list args;
    va_start(args, code);
    g_lastRwErrorArg = va_arg(args, int32);
    va_end(args);
    return code ^ 0x5A5A;
}

static RpMaterial* FakeMaterial(int32 id) {
    return reinterpret_cast<RpMaterial*>(
        static_cast<uint64>(0x1000 + id));
}
static void AppendBytes(const void* data, size_t size) {
    const unsigned char* bytes =
        static_cast<const unsigned char*>(data);
    g_readSource.insert(g_readSource.end(), bytes, bytes + size);
}
template <typename T>
static void AppendValue(T value) {
    AppendBytes(&value, sizeof(T));
}

int main() {
    Reset();
    // Open/Close/GetTKListFirstRegEntry.
    int32 instance = 0;
    CHECK(_rpGeometryOpen(&instance, 0, 0) == &instance);
    CHECK(_rpGeometryClose(&instance, 0, 0) == &instance);
    CHECK(_rpGeometryGetTKListFirstRegEntry() == nullptr);

    // Create: prelit + normals + 1 texcoord set.
    RpGeometry* geo = RpGeometryCreate(4, 2, 0x8 | 0x10 | 0x4);
    CHECK(geo != nullptr);
    CHECK(geo->object.type == 8);
    CHECK(geo->refCount == 1);
    CHECK(geo->lockedSinceLastInst == 0);
    CHECK(geo->flags == (0x8u | 0x10u | 0x4u));
    CHECK(geo->numVertices == 4 && geo->numTriangles == 2);
    CHECK(geo->numTexCoordSets == 1);
    CHECK(geo->numMorphTargets == 1);
    char* base = reinterpret_cast<char*>(geo);
    CHECK(reinterpret_cast<char*>(geo->preLitLum) == base + 0xA8);
    CHECK(reinterpret_cast<char*>(geo->texCoords[0]) ==
          base + 0xA8 + 16);
    CHECK(reinterpret_cast<char*>(geo->triangles) ==
          base + 0xA8 + 16 + 32);
    CHECK(geo->triangles[0].matIndex == -1);
    CHECK(geo->triangles[1].matIndex == -1);
    CHECK(g_mallocSizes.size() == 2);
    CHECK(g_mallocSizes[0] == 0xA8 + 16 + 32 + 16);
    CHECK(g_mallocSizes[1] == 0x28 + 4 * 12 * 2);
    CHECK(geo->morphTarget[0].parentGeom == geo);
    CHECK_F(geo->morphTarget[0].boundingSphere.radius, 0.0f);
    // Fixup covers the only morph target too (TERAMATI disasm
    // 0x2BC9E4; koreksi r9 off-by-one lama).
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].verts) ==
          reinterpret_cast<char*>(geo->morphTarget) + 0x28);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].normals) ==
          reinterpret_cast<char*>(geo->morphTarget) + 0x28 + 48);
    CHECK(Calls("RegistryInitObject") == 1);
    CHECK(g_lastRegistrySizeOfStruct == 0xA8);

    // AddMorphTarget: fixup now covers entry 0, data shifted.
    char* morphBlock =
        reinterpret_cast<char*>(geo->morphTarget);
    std::memset(morphBlock + 0x28, 0x11, 4 * 12 * 2);
    CHECK(RpGeometryAddMorphTarget(geo) == 1);
    CHECK(geo->numMorphTargets == 2);
    morphBlock = reinterpret_cast<char*>(geo->morphTarget);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].verts) ==
          morphBlock + 2 * 0x28);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].normals) ==
          morphBlock + 2 * 0x28 + 48);
    CHECK(static_cast<unsigned char>(morphBlock[2 * 0x28]) ==
          0x11);
    CHECK(geo->morphTarget[1].parentGeom == geo);
    // Fixup covers the last entry too (koreksi r9).
    CHECK(reinterpret_cast<char*>(geo->morphTarget[1].verts) ==
          morphBlock + 2 * 0x28 + 96);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[1].normals) ==
          morphBlock + 2 * 0x28 + 144);

    // RemoveMorphTarget(0): entry 1 header/data kept.
    geo->morphTarget[1].boundingSphere.radius = 3.0f;
    CHECK(RpGeometryRemoveMorphTarget(geo, 0) == geo);
    CHECK(geo->numMorphTargets == 1);
    CHECK_F(geo->morphTarget[0].boundingSphere.radius, 3.0f);
    // Fixup recomputes the single remaining target (koreksi r9).
    morphBlock = reinterpret_cast<char*>(geo->morphTarget);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].verts) ==
          morphBlock + 0x28);
    CHECK(reinterpret_cast<char*>(geo->morphTarget[0].normals) ==
          morphBlock + 0x28 + 48);

    // Lock/Unlock build mesh from triangles.
    Reset();
    RpMaterial* materials[4] = {FakeMaterial(1), nullptr,
                                nullptr, nullptr};
    geo->materials = materials;
    geo->numMaterials = 1;
    geo->triangles[0].vertIndex[0] = 0;
    geo->triangles[0].vertIndex[1] = 1;
    geo->triangles[0].vertIndex[2] = 2;
    geo->triangles[0].matIndex = 0;
    geo->triangles[1].vertIndex[0] = 3;
    geo->triangles[1].vertIndex[1] = 2;
    geo->triangles[1].vertIndex[2] = 1;
    geo->triangles[1].matIndex = -1;
    geo->flags |= 0x1u;
    CHECK(RpGeometryUnlock(geo) == geo);
    CHECK(geo->mesh ==
          static_cast<void*>(g_meshStorage));
    CHECK(g_lastBuildMeshTriangles == 2);
    CHECK(g_addTriangles.size() == 2);
    CHECK(g_addTriangles[0][0] == 0x1001);
    CHECK(g_addTriangles[0][1] == 0 &&
          g_addTriangles[0][3] == 2);
    CHECK(g_addTriangles[1][0] == 0); // matIndex -1 -> nullptr
    CHECK(g_lastOptimiseFlags == 1);
    // Unlock again: mesh present, no-op.
    CHECK(RpGeometryUnlock(geo) == geo);
    CHECK(Calls("BuildMeshCreate") == 1);
    // Lock with mode 1 destroys mesh; mode 2 does not.
    CHECK(RpGeometryLock(geo, 2) == geo);
    CHECK(geo->mesh != nullptr);
    CHECK(geo->lockedSinceLastInst == 2);
    CHECK(RpGeometryLock(geo, 1) == geo);
    CHECK(geo->mesh == nullptr);
    CHECK(Calls("MeshDestroy") == 1);
    CHECK(geo->lockedSinceLastInst == 3);
    // Unlock failure: optimise fails, build mesh destroyed.
    g_failMeshOptimise = true;
    CHECK(RpGeometryUnlock(geo) == nullptr);
    CHECK(Calls("BuildMeshDestroy") == 1);
    g_failMeshOptimise = false;

    // Triangle material/index helpers.
    RpTriangle triangle = {{5, 6, 7}, -1};
    uint16 v1 = 0, v2 = 0, v3 = 0;
    RpGeometryTriangleGetVertexIndices(geo, &triangle, &v1, &v2,
                                       &v3);
    CHECK(v1 == 5 && v2 == 6 && v3 == 7);
    RpGeometryTriangleGetVertexIndices(geo, &triangle, nullptr,
                                       &v2, nullptr);
    RpGeometryTriangleSetVertexIndices(geo, &triangle, 1, 2, 3);
    CHECK(triangle.vertIndex[0] == 1 &&
          triangle.vertIndex[2] == 3);
    CHECK(RpGeometryTriangleGetMaterial(geo, &triangle) ==
          nullptr);
    CHECK(RpGeometryTriangleSetMaterial(geo, &triangle,
                                        FakeMaterial(1)) == geo);
    CHECK(triangle.matIndex == 0);
    CHECK(RpGeometryTriangleGetMaterial(geo, &triangle) ==
          FakeMaterial(1));
    CHECK(RpGeometryTriangleSetMaterial(geo, &triangle,
                                        FakeMaterial(2)) == geo);
    CHECK(triangle.matIndex == 1); // appended
    CHECK(geo->numMaterials == 2);
    g_failAppendMaterial = true;
    CHECK(RpGeometryTriangleSetMaterial(geo, &triangle,
                                        FakeMaterial(3)) ==
          nullptr);
    CHECK(triangle.matIndex == 1); // untouched on failure
    g_failAppendMaterial = false;
    CHECK(RpGeometryTriangleSetMaterial(geo, &triangle,
                                        nullptr) == geo);
    CHECK(triangle.matIndex == -1);

    // ForAllMaterials early stop / ForAllMeshes.
    static int seen;
    seen = 0;
    auto stopSecond = [](RpMaterial* material,
                         void*) -> RpMaterial* {
        seen++;
        return seen < 2 ? material : nullptr;
    };
    CHECK(RpGeometryForAllMaterials(geo, stopSecond, nullptr) ==
          geo);
    CHECK(seen == 2);
    CHECK(RpGeometryForAllMeshes(geo, nullptr, nullptr) ==
          nullptr); // no mesh
    geo->mesh = g_meshStorage;
    CHECK(RpGeometryForAllMeshes(geo, nullptr, nullptr) == geo);
    g_failMeshHeaderForAll = true;
    CHECK(RpGeometryForAllMeshes(geo, nullptr, nullptr) ==
          nullptr);
    g_failMeshHeaderForAll = false;
    geo->mesh = nullptr;

    // AddRef / ValidatePlugins / plugin registration forwarding.
    CHECK(_rpGeometryAddRef(geo) == geo);
    CHECK(geo->refCount == 2);
    CHECK(RpGeometryValidatePlugins(geo) == 1);
    CHECK(RpGeometryRegisterPlugin(8, 0x123, nullptr, nullptr,
                                   nullptr) == 0x40);
    CHECK(g_lastRegistrySizeOfStruct == 0xA8);
    CHECK(RpGeometryRegisterPluginStream(0x123, nullptr, nullptr,
                                         nullptr) == 1);
    CHECK(RpGeometrySetStreamAlwaysCallBack(0x123, nullptr) ==
          1);
    CHECK(RpGeometryGetPluginOffset(0x123) == 0x50);

    // Destroy with refCount 2: just decrements.
    CHECK(RpGeometryDestroy(geo) == 1);
    CHECK(geo->refCount == 1);
    // Full destroy: order + free return passthrough (7).
    Reset();
    geo->repEntry = reinterpret_cast<void*>(0x2000);
    geo->mesh = g_meshStorage;
    geo->vertexBuffer = reinterpret_cast<void*>(0x3000);
    g_lastFreedGeometryFields = geo;
    CHECK(RpGeometryDestroy(geo) == 7);
    CHECK(g_order.size() == 5);
    CHECK(g_order[0] == "resEntry");
    CHECK(g_order[1] == "meshDestroy");
    CHECK(g_order[2] == "registryDeInit");
    CHECK(g_order[3] == "matListDeinit");
    CHECK(g_order[4] == "emuDelete");
    CHECK(g_lastEmuDelete == 0x3000);
    CHECK((g_freedLocked & 0xFFF) == 0xFFF);
    CHECK(g_freedRefCount == 0);
    g_lastFreedGeometryFields = nullptr;

    // Create validation + texcoord-set derivation + native.
    Reset();
    CHECK(RpGeometryCreate(0x10000, 0, 0) == nullptr);
    CHECK(g_lastRwErrorCode == 6);
    CHECK(Calls("ErrorSet") == 1);
    CHECK(RpGeometryCreate(-1, 0, 0) == nullptr);
    CHECK(RpGeometryCreate(1, -1, 0) == nullptr);
    CHECK(Calls("ErrorSet") == 1); // silent failures
    RpGeometry* geo2 = RpGeometryCreate(2, 1, 0x80);
    CHECK(geo2->numTexCoordSets == 2);
    CHECK(geo2->flags == 0x80u);
    RpGeometryDestroy(geo2);
    geo2 = RpGeometryCreate(2, 1, 0x30000);
    CHECK(geo2->numTexCoordSets == 3);
    CHECK(geo2->flags == 0x80u); // count bits masked out
    RpGeometryDestroy(geo2);
    geo2 = RpGeometryCreate(2, 1, 0x1000000 | 0x8);
    CHECK(geo2->flags == (0x1000000u | 0x8u));
    CHECK(geo2->triangles == nullptr);
    CHECK(geo2->preLitLum == nullptr);
    CHECK(g_mallocSizes.back() == 0x28);
    RpGeometryDestroy(geo2);
    g_failMalloc = true;
    CHECK(RpGeometryCreate(2, 1, 0) == nullptr);
    g_failMalloc = false;
    g_failMatListInit = true;
    int freesBefore = Calls("free");
    CHECK(RpGeometryCreate(2, 1, 0) == nullptr);
    CHECK(Calls("free") == freesBefore); // leaked (quirk)
    g_failMatListInit = false;

    // AddMorphTargets realloc failure.
    Reset();
    geo2 = RpGeometryCreate(2, 0, 0x10);
    g_failRealloc = true;
    CHECK(RpGeometryAddMorphTargets(geo2, 1) == -1);
    CHECK(g_lastRwErrorCode ==
          static_cast<int32>(0x80000013u));
    CHECK(g_lastRwErrorArg == 2 * (0x28 + 2 * 12 * 2));
    g_failRealloc = false;
    // RemoveMorphTarget malloc failure leaves geometry alone.
    g_failMalloc = true;
    CHECK(RpGeometryRemoveMorphTarget(geo2, 0) == nullptr);
    CHECK(geo2->numMorphTargets == 1);
    g_failMalloc = false;
    RpGeometryDestroy(geo2);

    // CalcBoundingSphere + Transform + CreateSpace.
    Reset();
    geo2 = RpGeometryCreate(2, 0, 0x10);
    RpGeometryAddMorphTarget(geo2); // entry 0 verts now valid
    geo2->morphTarget[0].verts[0] = {-1, -2, -3};
    geo2->morphTarget[0].verts[1] = {3, 2, 1};
    geo2->morphTarget[0].normals[0] = {0, 0, 1};
    geo2->morphTarget[0].normals[1] = {0, 1, 0};
    RwSphere sphere;
    CHECK(RpMorphTargetCalcBoundingSphere(
              &geo2->morphTarget[0], &sphere) ==
          &geo2->morphTarget[0]);
    CHECK_F(sphere.center.x, 1.0f);
    CHECK_F(sphere.center.y, 0.0f);
    CHECK_F(sphere.center.z, -1.0f);
    CHECK_F(sphere.radius, std::sqrt(12.0f) * 1.001f);
    // Entry 1 verts/normals are uninitialized (quirk); point
    // them at entry 0's buffers before transforming.
    geo2->morphTarget[1].verts = geo2->morphTarget[0].verts;
    geo2->morphTarget[1].normals = geo2->morphTarget[0].normals;
    geo2->mesh = g_meshStorage; // Unlock no-op
    CHECK(RpGeometryTransform(geo2, nullptr) == geo2);
    CHECK((geo2->lockedSinceLastInst & 0x6) == 0x6);
    CHECK(Calls("TransformPoints") == 2);
    CHECK(Calls("TransformVectors") == 2);
    CHECK(Calls("Normalize") == 4);
    geo2->mesh = nullptr;
    RpGeometryDestroy(geo2);
    geo2 = RpGeometryCreateSpace(5.0f);
    CHECK(geo2 != nullptr);
    CHECK_F(geo2->morphTarget[0].boundingSphere.radius, 5.0f);
    CHECK_F(geo2->morphTarget[0].boundingSphere.center.x, 0.0f);
    CHECK(geo2->mesh != nullptr); // Unlock built it
    RpGeometryDestroy(geo2);

    // StreamGetSize.
    Reset();
    geo2 = RpGeometryCreate(4, 2, 0x8 | 0x10 | 0x4);
    RpGeometryAddMorphTarget(geo2);
    g_pluginSize = 100;
    g_matListStreamSize = 50;
    // struct: 0x10 + prelit 16 + (1*4 + 2)*8 = 80
    // morph: entry0 0x18+48+48, entry1 0x18 (bogus verts count
    // as present! 0xAB pattern is non-null)
    int32 expected = 80 + (0x18 + 48 + 48) + (0x18 + 48 + 48) +
                     50 + 100 + 0x24;
    CHECK(RpGeometryStreamGetSize(geo2) == expected);
    geo2->flags |= 0x1000000u;
    CHECK(RpGeometryStreamGetSize(geo2) ==
          0x28 + 50 + 100 + 0x24);
    geo2->flags &= ~0x1000000u;

    // StreamWrite capture.
    Reset();
    g_pluginSize = 100;
    g_matListStreamSize = 50;
    geo2->triangles[0] = {{1, 2, 3}, 0};
    geo2->triangles[1] = {{4, 5, 6}, -1};
    RwStream* stream =
        reinterpret_cast<RwStream*>(static_cast<uint64>(0x4000));
    CHECK(RpGeometryStreamWrite(geo2, stream) == geo2);
    CHECK(g_chunkHeaders.size() == 2);
    CHECK(g_chunkHeaders[0][0] == 0xF);
    CHECK(g_chunkHeaders[0][1] == expected);
    CHECK(g_chunkHeaders[0][2] == 0x36003); // disasm 0x2BD154 mov w3,#0x6003+movk 3
    CHECK(g_chunkHeaders[0][3] == 0xFFFF);
    CHECK(g_chunkHeaders[1][0] == 0x1);
    // Struct chunk ikut menghitung morph (disasm loop
    // 0x2BD1C0..): total - matlist - plugin - 0x24.
    CHECK(g_chunkHeaders[1][1] == expected - 50 - 100 - 0x24);
    // chunkInfo at start of written bytes.
    int32 writtenFormat;
    std::memcpy(&writtenFormat, g_written.data(), 4);
    CHECK(writtenFormat ==
          static_cast<int32>(geo2->flags | (1u << 16)));
    // Packed triangle words after chunkInfo+prelit+texcoords.
    size_t triOffset = 0x10 + 16 + 32;
    uint32 packed[2];
    std::memcpy(packed, g_written.data() + triOffset, 8);
    CHECK(packed[0] == (2u | (1u << 16)));
    CHECK(packed[1] == (0u | (3u << 16)));
    std::memcpy(packed, g_written.data() + triOffset + 8, 8);
    CHECK(packed[1] == (0xFFFFu | (6u << 16)));
    CHECK(Calls("MatListStreamWrite") == 1);
    CHECK(Calls("RegistryWriteChunks") == 1);
    // Header failure + plugin write failure.
    Reset();
    g_failChunkHeaderAt = 1;
    CHECK(RpGeometryStreamWrite(geo2, stream) == nullptr);
    Reset();
    g_failPluginWrite = true;
    CHECK(RpGeometryStreamWrite(geo2, stream) == nullptr);
    RpGeometryDestroy(geo2);

    // StreamRead: version gate + full read with 2 morph targets.
    Reset();
    g_chunks.push_back({1, 0, 0x10000});
    CHECK(RpGeometryStreamRead(stream) == nullptr);
    CHECK(g_lastRwErrorCode ==
          static_cast<int32>(0x80000004u));
    Reset();
    g_chunks.push_back({0, 0, 0});
    CHECK(RpGeometryStreamRead(stream) == nullptr);
    CHECK(Calls("rwerror") == 0);
    Reset();
    // format: prelit|normals|1 texcoord set; nv=2 nt=1 mt=2.
    AppendValue<int32>(0x8 | 0x10 | 0x4);
    AppendValue<int32>(1);
    AppendValue<int32>(2);
    AppendValue<int32>(2);
    AppendBytes("\x01\x02\x03\x04\x05\x06\x07\x08", 8); // prelit
    float tex[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    AppendBytes(tex, sizeof(tex));
    uint32 triPacked[2] = {1u | (0u << 16), 0u | (2u << 16)};
    AppendBytes(triPacked, 8);
    // morph 0: sphere + hasVerts + hasNormals.
    float sphere0[4] = {1, 2, 3, 4};
    AppendBytes(sphere0, 16);
    AppendValue<uint32>(1);
    AppendValue<uint32>(1);
    float vertsNormals[12] = {10, 11, 12, 13, 14, 15,
                              16, 17, 18, 19, 20, 21};
    // hasVerts+hasNormals: SATU baca nv*24 ke verts, normals
    // adalah paruh kedua buffer itu (disasm 0x2BD76C lompat
    // melewati baca normals terpisah).
    AppendBytes(vertsNormals, sizeof(vertsNormals)); // nv*24
    // morph 1: sphere only.
    float sphere1[4] = {5, 6, 7, 8};
    AppendBytes(sphere1, 16);
    AppendValue<uint32>(0);
    AppendValue<uint32>(0);
    g_chunks.push_back({1, 0, 0x35000});
    g_chunks.push_back({1, 0, 0x35000});
    RpGeometry* read = RpGeometryStreamRead(stream);
    CHECK(read != nullptr);
    CHECK(read->numVertices == 2 && read->numTriangles == 1);
    CHECK(read->numMorphTargets == 2);
    CHECK(read->triangles[0].vertIndex[0] == 0);
    CHECK(read->triangles[0].vertIndex[1] == 1);
    CHECK(read->triangles[0].vertIndex[2] == 2);
    CHECK(read->triangles[0].matIndex == 0);
    CHECK_F(read->morphTarget[0].boundingSphere.radius, 4.0f);
    CHECK_F(read->morphTarget[0].verts[0].x, 10.0f);
    CHECK_F(read->morphTarget[0].normals[0].x, 16.0f);
    CHECK_F(read->morphTarget[1].boundingSphere.radius, 8.0f);
    CHECK(g_readRealCalls.size() == 2); // tex, verts+normals
    CHECK(g_readRealCalls[1].second == 2 * 24);
    CHECK(Calls("MatListStreamRead") == 1);
    CHECK(Calls("RegistryReadChunks") == 1);
    CHECK(read->mesh != nullptr); // Unlock at the end
    RpGeometryDestroy(read);

    // StreamRead old version: surface props round-trip.
    Reset();
    AppendValue<int32>(0); // format
    AppendValue<int32>(0); // numTriangles
    AppendValue<int32>(0); // numVertices
    AppendValue<int32>(1); // numMorphTargets
    float props[3] = {0.5f, 0.25f, 0.75f};
    AppendBytes(props, sizeof(props));
    float sphere2[4] = {0, 0, 0, 1};
    AppendBytes(sphere2, 16);
    AppendValue<uint32>(0);
    AppendValue<uint32>(0);
    g_chunks.push_back({1, 0, 0x34000});
    g_chunks.push_back({1, 0, 0x34000});
    read = RpGeometryStreamRead(stream);
    CHECK(read != nullptr);
    CHECK(Calls("SetDefaultSurfaceProps") == 2);
    CHECK_F(g_lastSurfacePropsValues[0], 0.5f);
    CHECK(g_lastSurfaceProps == nullptr); // reset after read
    RpGeometryDestroy(read);

    // StreamRead missing material chunk leaks (no destroy).
    Reset();
    AppendValue<int32>(0);
    AppendValue<int32>(0);
    AppendValue<int32>(0);
    AppendValue<int32>(1);
    AppendBytes(sphere2, 16);
    AppendValue<uint32>(0);
    AppendValue<uint32>(0);
    g_chunks.push_back({1, 0, 0x35000});
    g_chunks.push_back({0, 0, 0});
    int frees = Calls("free");
    CHECK(RpGeometryStreamRead(stream) == nullptr);
    CHECK(Calls("free") == frees); // leaked (quirk)

    // _rpGeometryChunkInfoRead.
    Reset();
    AppendValue<int32>(0x1234);
    AppendValue<int32>(7);
    AppendValue<int32>(8);
    AppendValue<int32>(9);
    AppendBytes("abcdefgh", 8);
    g_chunks.push_back({1, 0x18, 0x35000});
    RpGeometryChunkInfo info;
    int32 size = 0;
    CHECK(_rpGeometryChunkInfoRead(stream, &info, &size) ==
          &info);
    CHECK(info.format == 0x1234 && info.numMorphTargets == 9);
    CHECK(size == 0x18 + 0xC);
    CHECK(g_lastSkip == 0x18 - 0x10);
    Reset();
    g_chunks.push_back({0, 0, 0});
    CHECK(_rpGeometryChunkInfoRead(stream, &info, &size) ==
          nullptr);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all RwGeometry tests passed\n");
    return failures ? 1 : 0;
}
