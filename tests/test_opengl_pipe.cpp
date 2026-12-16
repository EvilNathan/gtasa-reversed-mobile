// Host tests for OpenGLPipe (openglpipe.cpp, 19 functions;
// reversed, NOT verified on device). Externals are stubbed
// weak here, ahead of the out-of-line definitions under test,
// so the real definitions win when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/OpenGLPipe.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) RwBool _rwOpenGLVertexArrayEnabled;
__attribute__((weak)) RwBool _rwOpenGLNormalArrayEnabled;
__attribute__((weak)) RwBool _rwOpenGLColorArrayEnabled;
__attribute__((weak)) RwBool* _rwOpenGLTexCoordArrayEnabled;
__attribute__((weak)) RwBool _rwOpenGLLightingEnabled;
__attribute__((weak)) RwBool _rwOpenGLColorMaterialEnabled;
__attribute__((weak)) float _rwOpenGLOpaqueBlack[4] = {0, 0, 0, 1};
__attribute__((weak)) bool emu_InternalBlendEnabled;
__attribute__((weak)) void* RwEngineInstance;
__attribute__((weak)) int32 meshModuleGlobalsOffset
    asm("meshModule");

static int allocCalls, allocSize, freeResEntryCalls;
static void (*capturedDestroy)(RwResEntry*);
static bool allocFail;

__attribute__((weak)) RwResEntry* RwResourcesAllocateResEntry(
    void*, RwResEntry** resEntryPtr, RwInt32 size,
    void (*destroyNotify)(RwResEntry*)) {
    allocCalls++;
    allocSize = size;
    capturedDestroy = destroyNotify;
    if (allocFail)
        return nullptr;
    auto* entry = static_cast<RwResEntry*>(
        std::calloc(1, sizeof(RwResEntry) + size));
    *resEntryPtr = entry;
    return entry;
}
__attribute__((weak)) void RwResourcesFreeResEntry(RwResEntry* entry) {
    freeResEntryCalls++;
    if (entry && capturedDestroy)
        capturedDestroy(entry);
    std::free(entry);
}

static int arraysDeleteCalls;
static unsigned long long arraysDeleteRef;
__attribute__((weak)) void emu_ArraysDelete(unsigned long long ref) {
    arraysDeleteCalls++;
    arraysDeleteRef = ref;
}

static int enableModCalls, disableModCalls;
static float enableModAlpha;
__attribute__((weak)) void emu_EnableAlphaModulate(float alpha) {
    enableModCalls++;
    enableModAlpha = alpha;
}
__attribute__((weak)) void emu_DisableAlphaModulate() {
    disableModCalls++;
}

static uint32 glEnabledCaps[16];
static int glEnabledCount;
__attribute__((weak)) uint32 emu_glIsEnabled(GLenum cap) {
    glEnabledCaps[glEnabledCount++] = cap;
    return cap == 0x8074 || cap == 0x8078 ? 0x101 : 0; // & 0xFF quirk
}
static uint32 glDisableCaps[16];
static int glDisableCount;
__attribute__((weak)) void emu_glDisable(GLenum cap) {
    glDisableCaps[glDisableCount++] = cap;
}
static int color4fvCalls;
__attribute__((weak)) void emu_glColor4fv(const float*) {
    color4fvCalls++;
}

struct StateCall {
    int state;
    void* value;
    bool noExtras;
};
static StateCall stateCalls[32];
static int stateCount;
__attribute__((weak)) void _rwOpenGLSetRenderState(RwRenderState state,
                                                    void* value) {
    stateCalls[stateCount++] = {static_cast<int>(state), value, false};
}
__attribute__((weak)) void _rwOpenGLSetRenderStateNoExtras(
    RwRenderState state, void* value) {
    stateCalls[stateCount++] = {static_cast<int>(state), value, true};
}
static int activeUnitCalls;
__attribute__((weak)) void _rwOpenGLSetActiveTextureUnit(RwUInt8) {
    activeUnitCalls++;
}
static int lightsMatCalls;
static RwUInt32 lightsMatFlags;
__attribute__((weak)) void _rwOpenGLLightsSetMaterialProperties(
    const RpMaterial*, RwUInt32 flags) {
    lightsMatCalls++;
    lightsMatFlags = flags;
}

static int storedCalls, separateCalls;
static unsigned long long storedRef, sepIndexRef, sepVertexRef;
__attribute__((weak)) void emu_ArraysDrawStored(
    unsigned long long ref, unsigned int) {
    storedCalls++;
    storedRef = ref;
}
__attribute__((weak)) void emu_ArraysDrawStoredSeparate(
    unsigned long long indexRef, unsigned long long vertexRef,
    unsigned int, unsigned int, unsigned int) {
    separateCalls++;
    sepIndexRef = indexRef;
    sepVertexRef = vertexRef;
}

// ---- helpers ------------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

alignas(16) static char engine[0x400];
static int engineMallocCalls, engineFreeCalls;
static void* FakeMalloc(std::size_t size) {
    engineMallocCalls++;
    return std::malloc(size ? size : 1);
}
static void FakeFree(void* ptr) {
    engineFreeCalls++;
    std::free(ptr);
}

static int instanceCbCalls, instanceCbReinstance;
static RwBool instanceCbResult = 1;
static RxOpenGLMeshInstanceData* instanceCbMesh;
static RwBool RecordingInstanceCB(void*, RxOpenGLMeshInstanceData* mesh,
                                  RwBool, RwBool reinstance) {
    instanceCbCalls++;
    instanceCbMesh = mesh;
    instanceCbReinstance = reinstance;
    return instanceCbResult;
}

static RxOpenGLMeshInstanceData* InstancesOf(RwResEntry* entry) {
    return reinterpret_cast<RxOpenGLMeshInstanceData*>(
        reinterpret_cast<char*>(entry) + sizeof(RwResEntry) +
        sizeof(RxOpenGLResEntryHeader));
}

int main() {
    RwEngineInstance = engine;
    meshModuleGlobalsOffset = 0x100;
    auto** engineFns = reinterpret_cast<void**>(engine);
    engineFns[0x248 / 8] = reinterpret_cast<void*>(&FakeMalloc);
    engineFns[0x250 / 8] = reinterpret_cast<void*>(&FakeFree);
    // primType byte 1 -> conversion index 3 -> primTbl[3] = 4
    engine[0x100 + 1 + 0x10] = 3;

    // PipelineInit: prim table, enabled flags, texcoord array.
    CHECK(_rxOpenGLAllInOnePipelineInit(nullptr) == 1);
    CHECK(_rwOpenGLPrimConvTbl[0] == 0 && _rwOpenGLPrimConvTbl[1] == 1 &&
          _rwOpenGLPrimConvTbl[2] == 3 && _rwOpenGLPrimConvTbl[3] == 4 &&
          _rwOpenGLPrimConvTbl[4] == 0 && _rwOpenGLPrimConvTbl[5] == 6 &&
          _rwOpenGLPrimConvTbl[6] == 0);
    CHECK(_rwOpenGLVertexArrayEnabled == 1);
    CHECK(_rwOpenGLNormalArrayEnabled == 0);
    CHECK(_rwOpenGLColorArrayEnabled == 0);
    CHECK(_rwOpenGLTexCoordArrayEnabled != nullptr);
    CHECK(_rwOpenGLTexCoordArrayEnabled[0] == 1);
    CHECK(glEnabledCount == 4 && activeUnitCalls == 2);
    // Second init only bumps the refcount.
    CHECK(_rxOpenGLAllInOnePipelineInit(nullptr) == 1);
    CHECK(glEnabledCount == 4);

    // MeshGetNumVerticesAndMinIndex.
    RwUInt16 idx[] = {5, 9, 7};
    RwUInt32 numVertices = 99, minIndex = 99;
    _rxOpenGLMeshGetNumVerticesAndMinIndex(idx, 3, &numVertices,
                                           &minIndex);
    CHECK(numVertices == 5 && minIndex == 5);
    _rxOpenGLMeshGetNumVerticesAndMinIndex(idx, 3, &numVertices,
                                           nullptr);
    CHECK(numVertices == 10);
    numVertices = minIndex = 99;
    _rxOpenGLMeshGetNumVerticesAndMinIndex(idx, 0, &numVertices,
                                           &minIndex);
    CHECK(numVertices == 0 && minIndex == 0);

    // Skip flags, including the nonblend quirk.
    _rpSkipBlendRender(true);
    CHECK(skipBlendRender);
    _rpSkipBlendRender(false);
    CHECK(!skipBlendRender);
    skipNonblendRender = true;
    _rpSkipNonblendRender(true); // argument ignored
    CHECK(!skipNonblendRender);

    // Instance: indexed mesh, rebased index data.
    RpMaterial material{};
    material.color.a = 0xFF;
    struct {
        RpMeshHeader header;
        RpMesh meshes[2];
    } meshHeader{};
    meshHeader.header.flags = 1;
    meshHeader.header.numMeshes = 1;
    meshHeader.header.serialNum = 42;
    RwUInt16 meshIdx[] = {10, 12, 11};
    meshHeader.meshes[0].indices = meshIdx;
    meshHeader.meshes[0].numIndices = 3;
    meshHeader.meshes[0].material = &material;
    RwResEntry* resEntry = nullptr;
    instanceCbCalls = 0;
    RwResEntry* result = _rxOpenGLInstance(
        nullptr, nullptr, &resEntry, &meshHeader.header, 1,
        RecordingInstanceCB);
    CHECK(result == resEntry && result != nullptr);
    CHECK(allocSize == (0x58 | 4));
    auto* hdr = reinterpret_cast<RxOpenGLResEntryHeader*>(
        reinterpret_cast<char*>(result) + sizeof(RwResEntry));
    CHECK(hdr->serialNumber == 42 && hdr->numMeshes == 1);
    RxOpenGLMeshInstanceData* inst = InstancesOf(result);
    CHECK(inst->primType == 4);
    CHECK(inst->numVertices == 3 && inst->minVertexIdx == 10);
    CHECK(inst->numIndices == 3 && inst->material == &material);
    CHECK(inst->indexData && inst->indexData[0] == 0 &&
          inst->indexData[1] == 2 && inst->indexData[2] == 1);
    CHECK(instanceCbCalls == 1 && instanceCbReinstance == 0);
    // Destructor via the captured notify frees indexData + emu array.
    inst->emuArrayRef = 0x777;
    int freesBefore = engineFreeCalls;
    RwResourcesFreeResEntry(result);
    CHECK(arraysDeleteCalls == 1 && arraysDeleteRef == 0x777);
    CHECK(engineFreeCalls == freesBefore + 1);

    // Instance: non-indexed (flags & 0x100) running vertex count.
    meshHeader.header.flags = 0x101;
    meshHeader.header.numMeshes = 2;
    meshHeader.meshes[0].indices = nullptr;
    meshHeader.meshes[0].numIndices = 7;
    meshHeader.meshes[1] = meshHeader.meshes[0];
    meshHeader.meshes[1].numIndices = 5;
    result = _rxOpenGLInstance(nullptr, nullptr, &resEntry,
                               &meshHeader.header, 0, nullptr);
    inst = InstancesOf(result);
    CHECK(inst[0].minVertexIdx == 0 && inst[0].numVertices == 7 &&
          inst[0].numIndices == 0 && !inst[0].indexData);
    CHECK(inst[1].minVertexIdx == 7 && inst[1].numVertices == 5);
    RwResourcesFreeResEntry(result);

    // Instance: pre-instanced index buffer path.
    meshHeader.header.flags = 1;
    meshHeader.header.numMeshes = 1;
    meshHeader.header.indexBuffer = reinterpret_cast<void*>(0x999);
    meshHeader.meshes[0].indices = nullptr;
    meshHeader.meshes[0].numIndices = 9;
    meshHeader.meshes[0].indexOffset = 13;
    result = _rxOpenGLInstance(nullptr, nullptr, &resEntry,
                               &meshHeader.header, 0, nullptr);
    inst = InstancesOf(result);
    CHECK(inst->indexBufferRef == 0x999 && inst->indexOffset == 13 &&
          inst->numIndices == 9 && inst->numVertices == 0);
    RwResourcesFreeResEntry(result);

    // Instance: failing callback frees and returns null; alloc
    // failure and zero meshes.
    instanceCbResult = 0;
    int freeBefore = freeResEntryCalls;
    CHECK(_rxOpenGLInstance(nullptr, nullptr, &resEntry,
                            &meshHeader.header, 0,
                            RecordingInstanceCB) == nullptr);
    CHECK(freeResEntryCalls == freeBefore + 1);
    instanceCbResult = 1;
    allocFail = true;
    CHECK(_rxOpenGLInstance(nullptr, nullptr, &resEntry,
                            &meshHeader.header, 0, nullptr) == nullptr);
    allocFail = false;
    meshHeader.header.numMeshes = 0;
    result = _rxOpenGLInstance(nullptr, nullptr, &resEntry,
                               &meshHeader.header, 0, nullptr);
    CHECK(result != nullptr);
    RwResourcesFreeResEntry(result);
    meshHeader.header.numMeshes = 2;

    // Reinstance.
    RxOpenGLMeshInstanceData instData[2]{};
    instanceCbCalls = 0;
    CHECK(_rxOpenGLReinstance(nullptr, &meshHeader.header, instData,
                              1, nullptr) == 1);
    CHECK(_rxOpenGLReinstance(nullptr, &meshHeader.header, instData,
                              1, RecordingInstanceCB) == 1);
    CHECK(instanceCbCalls == 2 && instanceCbReinstance == 1);
    instanceCbResult = 0;
    CHECK(_rxOpenGLReinstance(nullptr, &meshHeader.header, instData,
                              1, RecordingInstanceCB) == 0);
    instanceCbResult = 1;

    // RenderCB setup: one opaque mesh, no lighting.
    meshHeader.header.numMeshes = 1;
    meshHeader.meshes[0].indices = meshIdx;
    meshHeader.meshes[0].numIndices = 3;
    meshHeader.meshes[0].material = &material;
    material.color.a = 0xFF;
    material.texture = nullptr;
    result = _rxOpenGLInstance(nullptr, nullptr, &resEntry,
                               &meshHeader.header, 0, nullptr);
    inst = InstancesOf(result);
    inst->emuArrayRef = 0x555;
    stateCount = storedCalls = enableModCalls = color4fvCalls = 0;
    _rwOpenGLLightingEnabled = 0;
    _rwOpenGLColorMaterialEnabled = 1;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0);
    CHECK(storedCalls == 1 && storedRef == 0x555);
    CHECK(enableModCalls == 0 && color4fvCalls == 1);
    CHECK(glDisableCount == 1 && glDisableCaps[0] == 0x0B57);
    CHECK(_rwOpenGLColorMaterialEnabled == 0);
    CHECK(stateCount == 2 && stateCalls[0].state == 12 &&
          stateCalls[0].value == nullptr &&
          stateCalls[1].state == 1 &&
          stateCalls[1].value == nullptr);

    // Alpha modulate + texture path (flags & 0x84).
    RwRaster raster{};
    RwTexture texture{};
    texture.raster = &raster;
    texture.filterAddressing = 0x102;
    material.texture = &texture;
    material.color.a = 128;
    stateCount = storedCalls = enableModCalls = disableModCalls = 0;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0x84);
    CHECK(enableModCalls == 1 && disableModCalls == 1);
    CHECK(enableModAlpha > 0.501f && enableModAlpha < 0.503f);
    CHECK(storedCalls == 1);
    CHECK(stateCount == 3 && stateCalls[1].state == 1 &&
          stateCalls[1].noExtras && stateCalls[1].value == &raster &&
          stateCalls[2].state == 9 &&
          stateCalls[2].value == reinterpret_cast<void*>(2));

    // Raster privateFlags bit 0 skips the draw.
    raster.privateFlags = 1;
    stateCount = storedCalls = disableModCalls = 0;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0x84);
    CHECK(storedCalls == 0 && disableModCalls == 1);
    raster.privateFlags = 0;

    // Alpha 0 mesh is skipped without render state.
    material.color.a = 0;
    stateCount = storedCalls = 0;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0);
    CHECK(stateCount == 0 && storedCalls == 0);

    // Null material returns from the whole function.
    inst->material = nullptr;
    material.color.a = 0xFF;
    stateCount = storedCalls = 0;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0);
    CHECK(stateCount == 0 && storedCalls == 0);
    inst->material = &material;

    // Lighting path + blend gate.
    _rwOpenGLLightingEnabled = 1;
    lightsMatCalls = 0;
    storedCalls = 0;
    skipBlendRender = true;
    emu_InternalBlendEnabled = true;
    _rxOpenGLDefaultAllInOneRenderCB(result, nullptr, 0, 0x10);
    CHECK(lightsMatCalls == 1 && lightsMatFlags == 0x10);
    CHECK(storedCalls == 0);
    skipBlendRender = false;
    emu_InternalBlendEnabled = false;
    _rwOpenGLLightingEnabled = 0;
    RwResourcesFreeResEntry(result);

    // Accessors round-trip through privateData at node + 0x28.
    alignas(16) char node[0x50] = {};
    _rxOpenGLAllInOnePrivateData privateData{};
    *reinterpret_cast<void**>(node + 0x28) = &privateData;
    auto* nodePtr = reinterpret_cast<RxPipelineNode*>(node);
    RxOpenGLAllInOneSetInstanceCallBack(nodePtr, RecordingInstanceCB);
    CHECK(RxOpenGLAllInOneGetInstanceCallBack(nodePtr) ==
          RecordingInstanceCB);
    RxOpenGLAllInOneSetReinstanceCallBack(nodePtr, nullptr);
    CHECK(RxOpenGLAllInOneGetReinstanceCallBack(nodePtr) == nullptr);
    RxOpenGLAllInOneSetLightingCallBack(nodePtr, nullptr);
    CHECK(RxOpenGLAllInOneGetLightingCallBack(nodePtr) == nullptr);
    RxOpenGLAllInOneSetRenderCallBack(
        nodePtr, _rxOpenGLDefaultAllInOneRenderCB);
    CHECK(RxOpenGLAllInOneGetRenderCallBack(nodePtr) ==
          _rxOpenGLDefaultAllInOneRenderCB);
    RxOpenGLAllInOneSetInstanceDLandVA(nodePtr, 1);
    CHECK(RxOpenGLAllInOneGetInstanceDLandVA(nodePtr) == 1);

    // PipelineTerm: first only decrements, second cleans up.
    _rwOpenGLColorMaterialEnabled = 1;
    _rwOpenGLLightingEnabled = 1;
    glDisableCount = 0;
    int unitBefore = activeUnitCalls;
    _rxOpenGLAllInOnePipelineTerm(nullptr);
    CHECK(_rwOpenGLTexCoordArrayEnabled != nullptr);
    _rxOpenGLAllInOnePipelineTerm(nullptr);
    CHECK(_rwOpenGLTexCoordArrayEnabled == nullptr);
    CHECK(glDisableCount == 2 && glDisableCaps[0] == 0x0B57 &&
          glDisableCaps[1] == 0x0B50);
    CHECK(_rwOpenGLColorMaterialEnabled == 0 &&
          _rwOpenGLLightingEnabled == 0);
    CHECK(activeUnitCalls == unitBefore + 2); // [0] set + final

    if (failures == 0)
        std::printf("test_opengl_pipe: all checks passed\n");
    return failures ? 1 : 0;
}
