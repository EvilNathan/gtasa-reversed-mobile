// Host tests for SkinMBR (skinmbr.cpp). No device, no game
// process. Externals already reversed in other TUs
// (RpSkin.cpp, P2Core/P2Define.cpp, OpenGLPipe.cpp,
// RwBinary.cpp, ImplArrays.cpp) get weak recording fakes so
// the real definitions win when linked; not-yet-reversed
// externals get strong recording fakes. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/SkinMBR.h"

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

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct RwError;
struct RxNodeDefinition;
struct RxPipelineNode;

// ---- recording state ----
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }

// ---- globals + engine block ----
int32 RQMaxBones = 64;
uint8 RwHackNoCompressedTexCoords = 0;
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;
static void* FakeEngineMalloc(uint32 size) {
    Call("engineMalloc");
    return std::malloc(size ? size : 1);
}
static void* FakeFreeListAlloc(RwFreeList*) {
    Call("freeListAlloc");
    void* entry = std::malloc(sizeof(RpSkin));
    std::memset(entry, 0xAB, sizeof(RpSkin));
    return entry;
}

// ---- fake stream ----
struct FakeStream {
    std::vector<uint8> in;
    std::vector<uint8> out;
    size_t pos = 0;
};
static RwStream* AsStream(FakeStream* s) {
    return reinterpret_cast<RwStream*>(s);
}
static FakeStream* AsFake(RwStream* s) {
    return reinterpret_cast<FakeStream*>(s);
}
template <typename T>
static void PutT(FakeStream* s, T v) {
    const uint8* b = reinterpret_cast<const uint8*>(&v);
    s->in.insert(s->in.end(), b, b + sizeof(v));
}
static bool Take(FakeStream* s, void* p, uint32 n) {
    if (s->pos + n > s->in.size())
        return false;
    std::memcpy(p, s->in.data() + s->pos, n);
    s->pos += n;
    return true;
}

// ---- captured arguments ----
static RpSkin* g_setSkinSkin;
static RpHAnimHierarchy* g_hierarchy;
static RxOpenGLAllInOneInstanceCallBack g_instanceCB;
static RxOpenGLAllInOneReinstanceCallBack g_reinstanceCB;
static RxOpenGLAllInOneRenderCallBack g_renderCB;
static void* g_pipe = std::malloc(0x100);
static bool g_pipeCreateNull, g_lockNull, g_unlockNull;
static const char* g_nodeName = "skinNode";
static char g_nodeDef[0x40];
static char g_node[0x40];
static uint32 g_findChunkVersion = 0x36003;
static bool g_findChunkOk = true;
static int32 g_chunkType, g_chunkSize;
static uint32 g_chunkVersion, g_chunkBuild;
static int32 g_rwerrorCode;
static int32 g_errorSet[2];
static uint8* g_vertexData;
static int32 g_vertexArrayFlags, g_vertexArrayReinstance;
static std::vector<std::vector<int32>> g_attribs;
static uint8 g_storeArgs[2];
static void* g_lockBuffer;
static void* g_arraysVertexBuffer;
static uint32 g_arraysVertexArgs[3];
static int32 g_prepareCalls;
static float g_boneMatrices[128][12];
static int32 g_boneCount = -1;
static int32 g_blendCalls;
static int32 g_blendNumVertices;
static const RwMatrixWeights* g_blendWeights;
static const uint32* g_blendIndices;
static uint8* g_blendDst;
static const RwV3d* g_blendVerts;
static uint8* g_blendDstNormals;
static const RwV3d* g_blendNormals;
static uint32 g_blendStride;
static int32 g_defaultReinstanceCalls;

static RwBool FakeDefaultReinstanceCB(
    void*, RwResEntry*, const RpMeshHeader*, int32,
    RxOpenGLAllInOneInstanceCallBack) {
    g_defaultReinstanceCalls++;
    return 0; // result must be ignored by the skin CB
}
static void FakeRenderCB(RwResEntry*, void*, uint8, uint32) {}

// ---- weak fakes: reversed in other TUs ----
__attribute__((weak)) RpSkin* RpSkinGeometryGetSkin(
    RpGeometry* geometry) {
    Call("getSkin");
    return At<RpSkin*>(geometry, _rpSkinGlobals.geometryOffset);
}
__attribute__((weak)) RpGeometry* RpSkinGeometrySetSkin(
    RpGeometry* geometry, RpSkin* skin) {
    Call("setSkin");
    g_setSkinSkin = skin;
    At<RpSkin*>(geometry, _rpSkinGlobals.geometryOffset) = skin;
    return geometry;
}
__attribute__((weak)) RpHAnimHierarchy*
RpSkinAtomicGetHAnimHierarchy(RpAtomic*) {
    Call("getHierarchy");
    return g_hierarchy;
}
__attribute__((weak)) RwMatrixWeights*
RpSkinGetVertexBoneWeights(RpSkin* skin) {
    return skin->vertexMaps.matrixWeights;
}
__attribute__((weak)) uint32* RpSkinGetVertexBoneIndices(
    RpSkin* skin) {
    return skin->vertexMaps.matrixIndices;
}
__attribute__((weak)) RxPipeline* RxPipelineCreate() {
    Call("pipeCreate");
    return g_pipeCreateNull
               ? nullptr
               : static_cast<RxPipeline*>(g_pipe);
}
__attribute__((weak)) void _rxPipelineDestroy(RxPipeline*) {
    Call("pipeDestroy");
}
__attribute__((weak)) RxPipeline* RxPipelineLock(RxPipeline* p) {
    Call("pipeLock");
    return g_lockNull ? nullptr : p;
}
__attribute__((weak)) RxPipeline* RxLockedPipeUnlock(
    RxPipeline* p) {
    Call("pipeUnlock");
    return g_unlockNull ? nullptr : p;
}
__attribute__((weak)) RxPipeline* RxLockedPipeAddFragment(
    RxPipeline* p, uint32*, RxNodeDefinition*, ...) {
    Call("addFragment");
    return p;
}
__attribute__((weak)) RxPipelineNode* RxPipelineFindNodeByName(
    RxPipeline*, const char* name, RxPipelineNode*, int32*) {
    Call("findNode");
    CHECK(std::strcmp(name, g_nodeName) == 0);
    return reinterpret_cast<RxPipelineNode*>(g_node);
}
__attribute__((weak)) void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode*, RxOpenGLAllInOneInstanceCallBack cb) {
    g_instanceCB = cb;
}
__attribute__((weak)) void RxOpenGLAllInOneSetReinstanceCallBack(
    RxPipelineNode*, RxOpenGLAllInOneReinstanceCallBack cb) {
    g_reinstanceCB = cb;
}
__attribute__((weak)) RxOpenGLAllInOneReinstanceCallBack
RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode*) {
    return FakeDefaultReinstanceCB;
}
__attribute__((weak)) void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode*, RxOpenGLAllInOneRenderCallBack cb) {
    Call("setRenderCB");
    g_renderCB = cb;
}
__attribute__((weak)) RwBool RwStreamFindChunk(RwStream*, uint32,
                                               uint32* length,
                                               uint32* version) {
    Call("findChunk");
    if (!g_findChunkOk)
        return 0;
    *length = 100;
    *version = g_findChunkVersion;
    return 1;
}
__attribute__((weak)) uint32 RwStreamRead(RwStream* stream,
                                          void* buffer,
                                          uint32 length) {
    return Take(AsFake(stream), buffer, length) ? length : 0;
}
__attribute__((weak)) RwStream* RwStreamWrite(RwStream* stream,
                                              const void* buffer,
                                              uint32 length) {
    FakeStream* s = AsFake(stream);
    const uint8* b = static_cast<const uint8*>(buffer);
    s->out.insert(s->out.end(), b, b + length);
    return stream;
}
__attribute__((weak)) RwStream* RwStreamReadInt32(RwStream* stream,
                                                  int32* ints,
                                                  uint32 numBytes) {
    return Take(AsFake(stream), ints, numBytes) ? stream : nullptr;
}
__attribute__((weak)) RwStream* RwStreamWriteInt32(
    RwStream* stream, const int32* ints, uint32 numBytes) {
    return RwStreamWrite(stream, ints, numBytes);
}
__attribute__((weak)) RwStream*
_rwStreamWriteVersionedChunkHeader(RwStream* stream, int32 type,
                                   int32 size, uint32 version,
                                   uint32 buildNum) {
    Call("chunkHeader");
    g_chunkType = type;
    g_chunkSize = size;
    g_chunkVersion = version;
    g_chunkBuild = buildNum;
    return stream;
}
__attribute__((weak)) void* RwMemNative32(void* mem, uint32) {
    Call("memNative32");
    return mem;
}
__attribute__((weak)) void emu_ArraysReset() { Call("arraysReset"); }
__attribute__((weak)) void* emu_ArraysLock(unsigned long long) {
    Call("arraysLock");
    return g_lockBuffer;
}
__attribute__((weak)) void emu_ArraysUnlock(unsigned long long) {
    Call("arraysUnlock");
}
__attribute__((weak)) void emu_ArraysVertexAttrib(uint32 index,
                                                 int32 size,
                                                 uint32 type,
                                                 uint8 normalized,
                                                 int32 offset) {
    g_attribs.push_back({static_cast<int32>(index), size,
                         static_cast<int32>(type), normalized,
                         offset});
}
__attribute__((weak)) void emu_ArraysVertex(void* vertexData,
                                            uint32 a, uint32 b,
                                            uint32 stride) {
    Call("arraysVertex");
    g_arraysVertexBuffer = vertexData;
    g_arraysVertexArgs[0] = a;
    g_arraysVertexArgs[1] = b;
    g_arraysVertexArgs[2] = stride;
}
__attribute__((weak)) void emu_ArraysIndices(void*, uint32,
                                             uint32) {
    Call("arraysIndices");
}
__attribute__((weak)) unsigned long long emu_ArraysStore(
    uint8 a, uint8 b) {
    Call("arraysStore");
    g_storeArgs[0] = a;
    g_storeArgs[1] = b;
    return 0x1234;
}

// ---- strong fakes: not yet reversed ----
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne() {
    Call("nodeDef");
    At<const char*>(g_nodeDef, 0) = g_nodeName;
    return reinterpret_cast<RxNodeDefinition*>(g_nodeDef);
}
int32 _rwerror(int32 code, ...) {
    g_rwerrorCode = code;
    return code;
}
void RwErrorSet(RwError* error) {
    Call("errorSet");
    std::memcpy(g_errorSet, error, sizeof(g_errorSet));
}
void _rpSkinPrepareAtomicMatrix(RpAtomic*, RpSkin*,
                                RpHAnimHierarchy*) {
    g_prepareCalls++;
}
void _rpSkinGenericMatrixBlend(int32 numVertices,
                               const RwMatrixWeights* weights,
                               const uint32* indices,
                               const RwMatrixTag*, uint8* dst,
                               const RwV3d* verts,
                               uint8* dstNormals,
                               const RwV3d* normals,
                               uint32 stride) {
    g_blendCalls++;
    g_blendNumVertices = numVertices;
    g_blendWeights = weights;
    g_blendIndices = indices;
    g_blendDst = dst;
    g_blendVerts = verts;
    g_blendDstNormals = dstNormals;
    g_blendNormals = normals;
    g_blendStride = stride;
}
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData*, const RpAtomic*, const RpGeometry*,
    int32 flags, int32, int32 reinstance, uint8* vertexData,
    RwRGBA*, RwRGBA*) asm(
    "_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGL"
    "MeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlag"
    "iiPhP6RwRGBASA_");
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData*, const RpAtomic*, const RpGeometry*,
    int32 flags, int32, int32 reinstance, uint8* vertexData,
    RwRGBA*, RwRGBA*) {
    Call("vertexArray");
    g_vertexData = vertexData;
    g_vertexArrayFlags = flags;
    g_vertexArrayReinstance = reinstance;
}
void emu_SkinSetMatrices(float* matrices, int32 numBones) {
    Call("setMatrices");
    g_boneCount = numBones;
    if (numBones > 0)
        std::memcpy(g_boneMatrices, matrices,
                    numBones * sizeof(g_boneMatrices[0]));
}

// ---- fixtures ----
alignas(16) static unsigned char g_geometryBuf[0x200];
alignas(16) static unsigned char g_atomicBuf[0x200];
static RpGeometry* g_geometry =
    reinterpret_cast<RpGeometry*>(g_geometryBuf);
static RpAtomic* g_atomic =
    reinterpret_cast<RpAtomic*>(g_atomicBuf);
static RpSkin g_skin;
static RpHAnimHierarchy g_hierarchyObj;
static RwMatrixWeights g_weights[8];
static uint32 g_indices[8];
alignas(16) static unsigned char g_aligned[0x40 * 4];

static void ResetFixture() {
    std::memset(g_geometryBuf, 0, sizeof(g_geometryBuf));
    std::memset(g_atomicBuf, 0, sizeof(g_atomicBuf));
    std::memset(&g_skin, 0, sizeof(g_skin));
    std::memset(&g_hierarchyObj, 0, sizeof(g_hierarchyObj));
    std::memset(&_rpSkinGlobals, 0, sizeof(_rpSkinGlobals));
    _rpSkinGlobals.geometryOffset = 0xB0;
    _rpSkinGlobals.atomicOffset = 0xB0;
    _rpSkinGlobals.matrixCache.aligned =
        reinterpret_cast<RwMatrixTag*>(g_aligned);
    g_atomic->geometry = g_geometry;
    g_skin.vertexMaps.matrixWeights = g_weights;
    g_skin.vertexMaps.matrixIndices = g_indices;
    g_hierarchy = &g_hierarchyObj;
    g_hierarchyObj.numNodes = 2;
    UseGpuSkinning = 1;
    RQMaxBones = 64;
    RwHackNoCompressedTexCoords = 0;
    At<uint16>(g_engine, 0x10) = 7; // renderFrame
}
static void SetSkin(RpSkin* skin) {
    At<RpSkin*>(g_geometry, 0xB0) = skin;
}

int main() {
    At<void*>(g_engine, 0x248) =
        reinterpret_cast<void*>(&FakeEngineMalloc);
    At<void*>(g_engine, 0x268) =
        reinterpret_cast<void*>(&FakeFreeListAlloc);

    // UseSkinning
    ResetFixture();
    CHECK(!UseSkinning(g_geometry));
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 65;
    CHECK(!UseSkinning(g_geometry));
    g_skin.boneData.numBones = 64;
    CHECK(UseSkinning(g_geometry));
    UseGpuSkinning = 0;
    CHECK(!UseSkinning(g_geometry));

    // PipelinesDestroy
    ResetFixture();
    _rpSkinGlobals.platform.pipelines[0] =
        static_cast<RxPipeline*>(g_pipe);
    _rpSkinGlobals.platform.pipelines[2] =
        static_cast<RxPipeline*>(g_pipe);
    CHECK(_rpSkinPipelinesDestroy() == 1);
    CHECK(Calls("pipeDestroy") == 2);
    CHECK(_rpSkinGlobals.platform.pipelines[0] == nullptr);
    CHECK(_rpSkinGlobals.platform.pipelines[2] == nullptr);

    // Initialize: sort + raise, w0~1 skip, min raise 2
    ResetFixture();
    SetSkin(&g_skin);
    g_geometry->numVertices = 2;
    g_weights[0] = {0.1f, 0.5f, 0.3f, 0.1f};
    g_indices[0] = 0x04030201;
    g_weights[1] = {1.0f, 0.5f, 0.0f, 0.0f};
    g_indices[1] = 0x08070605;
    CHECK(_rpSkinInitialize(g_geometry) == g_geometry);
    CHECK(g_weights[0].w0 == 0.5f && g_weights[0].w1 == 0.3f);
    CHECK(g_indices[0] == 0x04010302); // 2,3,1,4 stable
    CHECK(g_weights[1].w0 == 1.0f && g_weights[1].w1 == 0.5f);
    CHECK(g_indices[1] == 0x08070605);
    CHECK(g_skin.platformData.maxWeights == 4);
    CHECK(_rpSkinOpenGLSkinPlatformGetMaxWeights(&g_skin) == 4);

    ResetFixture();
    SetSkin(&g_skin);
    g_geometry->numVertices = 1;
    g_weights[0] = {0.0f, 0.0f, 0.0f, 0.0f};
    g_indices[0] = 0;
    _rpSkinInitialize(g_geometry);
    CHECK(g_skin.platformData.maxWeights == 2); // quirk
    g_weights[0] = {0.4f, 0.3f, 0.2f, 0.0f};
    _rpSkinInitialize(g_geometry);
    CHECK(g_skin.platformData.maxWeights == 3);
    // Native: untouched.
    g_geometry->flags = 0x1000000;
    g_skin.platformData.maxWeights = 7;
    _rpSkinInitialize(g_geometry);
    CHECK(g_skin.platformData.maxWeights == 7);
    // No skin: still returns geometry.
    SetSkin(nullptr);
    CHECK(_rpSkinInitialize(g_geometry) == g_geometry);

    // Deinitialize
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.invBoneToSkinMat =
        static_cast<RwMatrixTag*>(std::malloc(0x40));
    CHECK(_rpSkinDeinitialize(g_geometry) == g_geometry);
    CHECK(g_skin.boneData.invBoneToSkinMat != nullptr);
    g_geometry->flags = 0x1000000;
    _rpSkinDeinitialize(g_geometry);
    CHECK(g_skin.boneData.invBoneToSkinMat == nullptr);

    // Native size/write
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 3;
    static unsigned char matrices[0x40 * 3];
    std::memset(matrices, 0x5A, sizeof(matrices));
    g_skin.boneData.invBoneToSkinMat =
        reinterpret_cast<RwMatrixTag*>(matrices);
    CHECK(_rpSkinGeometryNativeSize(g_geometry) == 0x14 + 192);
    FakeStream writeStream;
    CHECK(_rpSkinGeometryNativeWrite(AsStream(&writeStream),
                                     g_geometry) ==
          AsStream(&writeStream));
    CHECK(g_chunkType == 1 && g_chunkSize == 0x14 + 192 - 12);
    CHECK(g_chunkVersion == 0x36003 && g_chunkBuild == 0xFFFF);
    CHECK(writeStream.out.size() == 8 + sizeof(matrices));
    int32 writtenVersion, writtenBones;
    std::memcpy(&writtenVersion, writeStream.out.data(), 4);
    std::memcpy(&writtenBones, writeStream.out.data() + 4, 4);
    CHECK(writtenVersion == 2 && writtenBones == 3);
    CHECK(writeStream.out[8] == 0x5A);

    // Native read
    ResetFixture();
    FakeStream readStream;
    PutT<int32>(&readStream, 2);
    PutT<int32>(&readStream, 2);
    for (int32 i = 0; i < 128; i++)
        PutT<uint8>(&readStream, static_cast<uint8>(i));
    CHECK(_rpSkinGeometryNativeRead(AsStream(&readStream),
                                    g_geometry) ==
          AsStream(&readStream));
    CHECK(g_setSkinSkin != nullptr);
    CHECK(g_setSkinSkin->boneData.numBones == 2);
    CHECK(g_setSkinSkin->platformData.maxWeights == 0);
    CHECK(At<uint8>(g_setSkinSkin->boneData.invBoneToSkinMat,
                    127) == 127);
    std::free(g_setSkinSkin->boneData.invBoneToSkinMat);
    std::free(g_setSkinSkin);
    // Bad chunk version: error reported.
    g_findChunkVersion = 0;
    FakeStream badVersion;
    CHECK(_rpSkinGeometryNativeRead(AsStream(&badVersion),
                                    g_geometry) == nullptr);
    CHECK(Calls("errorSet") == 1);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000004));
    CHECK(g_errorSet[0] == 0 && g_errorSet[1] == g_rwerrorCode);
    g_findChunkVersion = 0x36003;
    // Bad native version / missing chunk.
    FakeStream badNative;
    PutT<int32>(&badNative, 3);
    CHECK(_rpSkinGeometryNativeRead(AsStream(&badNative),
                                    g_geometry) == nullptr);
    g_findChunkOk = false;
    CHECK(_rpSkinGeometryNativeRead(AsStream(&badNative),
                                    g_geometry) == nullptr);
    g_findChunkOk = true;

    // PipelineCreate (+ capture the instance/reinstance CBs)
    ResetFixture();
    std::memset(g_pipe, 0, 0x100);
    CHECK(_rpSkinOpenGLPipelineCreate(rpSKINTYPEGENERIC,
                                      FakeRenderCB) ==
          static_cast<RxPipeline*>(g_pipe));
    CHECK(At<int32>(g_pipe, 0x40) == 0x116);
    CHECK(At<int32>(g_pipe, 0x44) == rpSKINTYPEGENERIC);
    CHECK(g_instanceCB != nullptr && g_reinstanceCB != nullptr);
    CHECK(g_renderCB == FakeRenderCB);
    const int32 destroysBefore = Calls("pipeDestroy");
    g_lockNull = true;
    CHECK(_rpSkinOpenGLPipelineCreate(rpSKINTYPEGENERIC,
                                      nullptr) == nullptr);
    g_lockNull = false;
    g_unlockNull = true;
    CHECK(_rpSkinOpenGLPipelineCreate(rpSKINTYPEGENERIC,
                                      nullptr) == nullptr);
    g_unlockNull = false;
    CHECK(Calls("pipeDestroy") == destroysBefore + 2);
    g_pipeCreateNull = true;
    CHECK(_rpSkinOpenGLPipelineCreate(rpSKINTYPEGENERIC,
                                      nullptr) == nullptr);
    g_pipeCreateNull = false;
    const int32 renderSetsBefore = Calls("setRenderCB");
    CHECK(_rpSkinOpenGLPipelineCreate(rpSKINTYPEMATFX, nullptr) ==
          static_cast<RxPipeline*>(g_pipe));
    CHECK(Calls("setRenderCB") == renderSetsBefore);

    // PrepareAtomicMatrix cache
    ResetFixture();
    _rpSkinGlobals.platform.lastHierarchyUsed = &g_hierarchyObj;
    _rpSkinGlobals.platform.lastRenderFrame = 7;
    g_prepareCalls = 0;
    CHECK(_rpSkinOpenGLPrepareAtomicMatrix(g_atomic, &g_skin,
                                           &g_hierarchyObj) ==
          reinterpret_cast<RwMatrixTag*>(g_aligned));
    CHECK(g_prepareCalls == 0);
    At<uint16>(g_engine, 0x10) = 8;
    At<float>(g_aligned, 0xC) = 1.0f;
    At<float>(g_aligned, 0x40 + 0xC) = 2.0f;
    _rpSkinOpenGLPrepareAtomicMatrix(g_atomic, &g_skin,
                                     &g_hierarchyObj);
    CHECK(g_prepareCalls == 1);
    CHECK(At<float>(g_aligned, 0xC) == 0.0f);
    CHECK(At<float>(g_aligned, 0x40 + 0xC) == 0.0f);
    CHECK(_rpSkinGlobals.platform.lastRenderFrame == 8);

    // InstanceCB fresh, byte weights
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 2;
    g_skin.vertexMaps.maxWeights = 3;
    g_geometry->flags = 0x10 | 0x8;
    g_geometry->numTexCoordSets = 1;
    g_weights[0] = {0.5f, 0.25f, 0.25f, 0.0f};
    g_indices[0] = 0x00030201;
    g_weights[1] = {0.2f, 0.2f, 0.2f, 0.4f};
    g_indices[1] = 0x07060504;
    // Aligned matrices with recognisable words for SetBones.
    for (int32 i = 0; i < 32; i++)
        At<uint32>(g_aligned, i * 4) = static_cast<uint32>(i);
    RxOpenGLMeshInstanceData mesh{};
    mesh.numVertices = 2;
    mesh.numIndices = 3;
    static uint16 indexData[3];
    mesh.indexData = indexData;
    g_attribs.clear();
    CHECK(g_instanceCB(g_atomic, &mesh, 0, 0) == 1);
    CHECK(mesh.vertexDesc == (0x10 | 0x8));
    CHECK(mesh.vertexStride == 40);
    CHECK(mesh.vertexDataSize == 80);
    CHECK(g_attribs.size() == 6);
    CHECK(g_attribs[4] ==
          std::vector<int32>({4, 3, 0x1401, 1, 32}));
    CHECK(g_attribs[5] ==
          std::vector<int32>({5, 3, 0x1401, 0, 36}));
    const uint8* v0 = g_vertexData + 32;
    CHECK(v0[0] == 127 && v0[1] == 63 && v0[2] == 63 &&
          v0[3] == 0);
    CHECK(v0[4] == 1 && v0[5] == 2 && v0[6] == 3 && v0[7] == 0);
    const uint8* v1 = g_vertexData + 40 + 32;
    CHECK(v1[0] == 84 && v1[1] == 84 && v1[2] == 84 &&
          v1[3] == 0);
    CHECK(v1[4] == 4 && v1[5] == 5 && v1[6] == 6 && v1[7] == 7);
    CHECK(g_arraysVertexArgs[0] == 2 &&
          g_arraysVertexArgs[1] == 80 &&
          g_arraysVertexArgs[2] == 40);
    CHECK(g_storeArgs[0] == 0 && g_storeArgs[1] == 1);
    CHECK(mesh.emuArrayRef == 0x1234);
    // SetBones transpose of matrix 0: words 0,4,8,12,1,5,...
    CHECK(g_boneCount == 2);
    CHECK(At<uint32>(g_boneMatrices, 0) == 0);
    CHECK(At<uint32>(g_boneMatrices, 4) == 4);
    CHECK(At<uint32>(g_boneMatrices, 12) == 12);
    CHECK(At<uint32>(g_boneMatrices, 16) == 1);
    CHECK(At<uint32>(g_boneMatrices, 44) == 14);
    CHECK(At<uint32>(g_boneMatrices, 48) == 16);
    std::free(g_vertexData);

    // InstanceCB fresh, ushort weights (maxWeights 4, big w3)
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 2;
    g_skin.vertexMaps.maxWeights = 4;
    g_geometry->flags = 0;
    g_geometry->numTexCoordSets = 0;
    g_weights[0] = {0.5f, 0.25f, 0.125f, 0.125f};
    g_indices[0] = 0x04030201;
    RxOpenGLMeshInstanceData mesh2{};
    mesh2.numVertices = 1;
    g_attribs.clear();
    CHECK(g_instanceCB(g_atomic, &mesh2, 0, 0) == 1);
    CHECK(mesh2.vertexStride == 24);
    CHECK(g_attribs.back() ==
          std::vector<int32>({5, 4, 0x1401, 0, 20}));
    const uint16* dstWeights =
        reinterpret_cast<const uint16*>(g_vertexData + 12);
    CHECK(dstWeights[0] == 32767); // 0.5 * 65535 truncated
    CHECK(dstWeights[1] == 16383);
    CHECK(dstWeights[3] == 8191);
    CHECK(g_vertexData[12 + 8] == 1 && g_vertexData[12 + 11] == 4);
    std::free(g_vertexData);

    // InstanceCB reinstance: byte path at stride - 8
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 2;
    g_skin.vertexMaps.maxWeights = 4;
    g_geometry->lockedSinceLastInst = 1;
    g_weights[0] = {1.0f, 0.0f, 0.0f, 0.0f};
    g_indices[0] = 0x00000009;
    static uint8 lockBuffer[128];
    std::memset(lockBuffer, 0, sizeof(lockBuffer));
    g_lockBuffer = lockBuffer;
    RxOpenGLMeshInstanceData mesh3{};
    mesh3.numVertices = 1;
    mesh3.vertexStride = 40;
    mesh3.emuArrayRef = 0x99;
    const int32 unlocksBefore = Calls("arraysUnlock");
    CHECK(g_instanceCB(g_atomic, &mesh3, 0, 1) == 1);
    CHECK(lockBuffer[32] == 255 && lockBuffer[36] == 9);
    CHECK(Calls("arraysUnlock") == unlocksBefore + 1);
    // lockedSinceLastInst == 0: instancing skipped entirely.
    g_geometry->lockedSinceLastInst = 0;
    const int32 locksBefore = Calls("arraysLock");
    const int32 matricesBefore = Calls("setMatrices");
    CHECK(g_instanceCB(g_atomic, &mesh3, 0, 1) == 1);
    CHECK(Calls("arraysLock") == locksBefore);
    CHECK(Calls("setMatrices") == matricesBefore + 1);

    // InstanceCB native geometry
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 2;
    g_geometry->flags = 0x1000000;
    g_geometry->vertexBuffer =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0xABC));
    RxOpenGLMeshInstanceData mesh4{};
    mesh4.emuArrayRef = 0x77;
    const int32 vertexArrayBefore = Calls("vertexArray");
    CHECK(g_instanceCB(g_atomic, &mesh4, 0, 0) == 1);
    CHECK(mesh4.emuArrayRef == 0);
    CHECK(mesh4.vertexBufferRef == 0xABC);
    CHECK(Calls("vertexArray") == vertexArrayBefore);

    // ReinstanceCB GPU path
    ResetFixture();
    SetSkin(&g_skin);
    g_skin.boneData.numBones = 2;
    static unsigned char resEntryBuf[0x34 + 0x58 * 2];
    std::memset(resEntryBuf, 0, sizeof(resEntryBuf));
    RpMeshHeader meshHeader{};
    meshHeader.numMeshes = 2;
    g_defaultReinstanceCalls = 0;
    g_blendCalls = 0;
    CHECK(g_reinstanceCB(g_atomic,
                         reinterpret_cast<RwResEntry*>(resEntryBuf),
                         &meshHeader, 0, g_instanceCB) == 1);
    CHECK(g_defaultReinstanceCalls == 1);
    CHECK(g_blendCalls == 0);

    // ReinstanceCB CPU path
    UseGpuSkinning = 0;
    static RwV3d verts[8], normals[8];
    static RpMorphTarget morphTarget;
    morphTarget.verts = verts;
    morphTarget.normals = normals;
    g_geometry->morphTarget = &morphTarget;
    RxOpenGLMeshInstanceData* meshes =
        reinterpret_cast<RxOpenGLMeshInstanceData*>(resEntryBuf +
                                                    0x34);
    meshes[0].numVertices = 3;
    meshes[0].minVertexIdx = 1;
    meshes[0].vertexStride = 24;
    meshes[1].numVertices = 2;
    meshes[1].minVertexIdx = 4;
    meshes[1].vertexStride = 24;
    g_lockBuffer = lockBuffer;
    CHECK(g_reinstanceCB(g_atomic,
                         reinterpret_cast<RwResEntry*>(resEntryBuf),
                         &meshHeader, 0, g_instanceCB) == 1);
    CHECK(g_blendCalls == 2);
    CHECK(g_blendNumVertices == 2);
    CHECK(g_blendWeights == g_weights + 4);
    CHECK(g_blendIndices == g_indices + 4);
    CHECK(g_blendVerts == verts + 4);
    CHECK(g_blendNormals == normals + 4);
    CHECK(g_blendDst == lockBuffer);
    CHECK(g_blendDstNormals == lockBuffer + 12);
    CHECK(g_blendStride == 24);
    // No hierarchy: default CB still runs, no blend.
    g_hierarchy = nullptr;
    g_blendCalls = 0;
    CHECK(g_reinstanceCB(g_atomic,
                         reinterpret_cast<RwResEntry*>(resEntryBuf),
                         &meshHeader, 0, g_instanceCB) == 1);
    CHECK(g_blendCalls == 0);
    // No skin.
    ResetFixture();
    g_blendCalls = 0;
    CHECK(g_reinstanceCB(g_atomic,
                         reinterpret_cast<RwResEntry*>(resEntryBuf),
                         &meshHeader, 0, g_instanceCB) == 1);
    CHECK(g_blendCalls == 0);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all checks passed\n");
    return failures != 0;
}
