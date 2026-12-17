// Host tests for NodeOpenGLAtomicAllInOne
// (nodeOpenGLAtomicAllInOne.cpp, 7 functions; reversed, NOT
// verified on device). Externals are stubbed weak here,
// ahead of the out-of-line definitions under test, so the
// real definitions win when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; the
// malloc'd vertex buffer is captured and freed by the test.

#undef NDEBUG
#include "../source/game/Renderer/NodeOpenGLAtomicAllInOne.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) uint8 RwHackNoCompressedTexCoords;
__attribute__((weak)) RwBool _rwOpenGLLightingEnabled;
__attribute__((weak)) void* RwEngineInstance;
__attribute__((weak)) int32 resourcesModuleStub
    asm("resourcesModule");

static RwBool pipelineInitResult = 1;
__attribute__((weak)) RwBool _rxOpenGLAllInOnePipelineInit(
    RxPipelineNode*) {
    return pipelineInitResult;
}
__attribute__((weak)) void _rxOpenGLAllInOnePipelineTerm(
    RxPipelineNode*) {}
__attribute__((weak)) void _rxOpenGLDefaultAllInOneRenderCB(
    RwResEntry*, void*, RwUInt8, RwUInt32) {}

static int freeResEntryCalls;
__attribute__((weak)) void RwResourcesFreeResEntry(RwResEntry*) {
    freeResEntryCalls++;
}

static RwResEntry* instanceResult;
static void* instanceOwner;
static int instanceCalls;
__attribute__((weak)) RwResEntry* _rxOpenGLInstance(
    void*, void* owner, RwResEntry** resEntryPtr, RpMeshHeader*,
    RwBool, RxOpenGLAllInOneInstanceCallBack) {
    instanceCalls++;
    instanceOwner = owner;
    *resEntryPtr = instanceResult;
    return instanceResult;
}

static RwBool reinstanceResult = 1;
static void* reinstanceMesh;
static int reinstanceCalls;
__attribute__((weak)) RwBool _rxOpenGLReinstance(
    void*, const RpMeshHeader*,
    RxOpenGLMeshInstanceData* instancedMesh, RwBool,
    RxOpenGLAllInOneInstanceCallBack) {
    reinstanceCalls++;
    reinstanceMesh = instancedMesh;
    return reinstanceResult;
}

static uint8 ltmBuffer[0x40];
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(ltmBuffer);
}
static int pushCalls, popCalls;
__attribute__((weak)) void emu_glPushAndLoadMatrix(float*) {
    pushCalls++;
}
__attribute__((weak)) void emu_glPopMatrix() { popCalls++; }
static uint32 disabledCap;
__attribute__((weak)) void emu_glDisable(uint32 cap) {
    disabledCap = cap;
}

static int arraysDeleteCalls, arraysResetCalls;
__attribute__((weak)) void emu_ArraysDelete(unsigned long long) {
    arraysDeleteCalls++;
}
__attribute__((weak)) void emu_ArraysReset() { arraysResetCalls++; }
static void* indicesPtr;
static uint32 indicesType, indicesCount;
__attribute__((weak)) void emu_ArraysIndices(void* indices,
                                              uint32 type,
                                              uint32 count) {
    indicesPtr = indices;
    indicesType = type;
    indicesCount = count;
}
static uint8* vertexPtr;
static uint32 vertexArgs[3];
__attribute__((weak)) void emu_ArraysVertex(void* vertices,
                                             uint32 a, uint32 b,
                                             uint32 c) {
    vertexPtr = static_cast<uint8*>(vertices);
    vertexArgs[0] = a;
    vertexArgs[1] = b;
    vertexArgs[2] = c;
}
struct Attrib {
    uint32 index;
    int32 size;
    uint32 type;
    uint8 normalized;
    int32 offset;
};
static Attrib attribs[8];
static int attribCalls;
__attribute__((weak)) void emu_ArraysVertexAttrib(
    uint32 index, int32 size, uint32 type, uint8 normalized,
    int32 offset) {
    attribs[attribCalls++] = {index, size, type, normalized,
                              offset};
}
static uint8 storeArgs[2];
__attribute__((weak)) unsigned long long emu_ArraysStore(
    uint8 a, uint8 b) {
    storeArgs[0] = a;
    storeArgs[1] = b;
    return 0xABC;
}

static int lightsEnableArg = -1, globalLightsCalls,
           localLightsCalls;
__attribute__((weak)) void _rwOpenGLLightsEnable(int32 enable) {
    lightsEnableArg = enable;
}
__attribute__((weak)) RwBool _rwOpenGLLightsGlobalLightsEnable(
    RpLightFlag flags) {
    globalLightsCalls++;
    assert(flags == rpLIGHTATOMICS);
    return 1;
}
__attribute__((weak)) RwBool _rwOpenGLLightsLocalLightEnable(
    const RpLight*) {
    localLightsCalls++;
    return 2;
}
static RwSphere worldSphere = {{1, 2, 3}, 4};
__attribute__((weak)) RwSphere* RpAtomicGetWorldBoundingSphere(
    RpAtomic*) {
    return &worldSphere;
}

// ---- helpers -----------------------------------------------------

template <typename T>
static T& At(void* base, uint32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

static float FloatAt(const uint8* p, uint32 off) {
    float f;
    std::memcpy(&f, p + off, 4);
    return f;
}

int main() {
    // Node definition static.
    RxNodeDefinition* def =
        RxNodeDefinitionGetOpenGLAtomicAllInOne();
    assert(std::strcmp(At<char*>(def, 0),
                       "OpenGLAtomicAllInOne.csl") == 0);
    assert(At<void*>(def, 0x08) ==
           reinterpret_cast<void*>(
               &_rxOpenGLDefaultAtomicAllInOneNode));
    assert(At<void*>(def, 0x10) == nullptr);
    assert(At<void*>(def, 0x18) == nullptr);
    assert(At<uint32>(def, 0x68) == 0x28);
    using PipelineInitFn = RwBool (*)(RxPipelineNode*);
    auto pipelineInit = reinterpret_cast<PipelineInitFn>(
        At<void*>(def, 0x20));
    assert(pipelineInit);
    assert(At<void*>(def, 0x28) ==
           reinterpret_cast<void*>(
               &_rxOpenGLAllInOnePipelineTerm));

    // PipelineInit fills privateData; failure leaves it alone.
    alignas(8) uint8 nodeBuffer[0x50] = {};
    _rxOpenGLAllInOnePrivateData privateData = {};
    At<_rxOpenGLAllInOnePrivateData*>(nodeBuffer, 0x28) =
        &privateData;
    pipelineInitResult = 0;
    assert(pipelineInit(
               reinterpret_cast<RxPipelineNode*>(nodeBuffer)) ==
           0);
    assert(!privateData.instanceCB);
    pipelineInitResult = 1;
    privateData.instanceDLandVA = 7;
    assert(pipelineInit(
               reinterpret_cast<RxPipelineNode*>(nodeBuffer)) ==
           1);
    assert(privateData.instanceDLandVA == 0);
    assert(privateData.instanceCB && privateData.reinstanceCB);
    assert(privateData.lightingCB ==
           &_rxOpenGLDefaultAllInOneAtomicLightingCB);
    assert(privateData.renderCB ==
           &_rxOpenGLDefaultAllInOneRenderCB);

    // Geometry/atomic fixtures.
    RpGeometry geometry = {};
    RpAtomic atomic = {};
    atomic.geometry = &geometry;
    RpMeshHeader meshHeader = {};
    meshHeader.numMeshes = 1;
    meshHeader.serialNum = 5;
    geometry.mesh = &meshHeader;
    geometry.numVertices = 2;
    geometry.numMorphTargets = 1;
    geometry.numTexCoordSets = 1;
    geometry.flags = rpGEOMETRYNORMALS | rpGEOMETRYPRELIT |
                     rpGEOMETRYTEXTURED;
    RpMorphTarget morph[2] = {};
    RwV3d verts[2] = {{1, 2, 3}, {4, 5, 6}};
    RwV3d verts2[2] = {{3, 4, 5}, {8, 9, 10}};
    RwV3d normals[2] = {{0, 1, 0}, {0, 0, 1}};
    RwV3d normals2[2] = {{2, 1, 0}, {0, 2, 1}};
    morph[0].verts = verts;
    morph[0].normals = normals;
    morph[1].verts = verts2;
    morph[1].normals = normals2;
    geometry.morphTarget = morph;
    RwRGBA preLit[2] = {{10, 20, 30, 255}, {40, 50, 60, 128}};
    geometry.preLitLum = preLit;
    RwTexCoords tex[2] = {{0.5f, 1.0f}, {-0.25f, 2.0f}};
    geometry.texCoords[0] = tex;

    // InstanceCB: stride 24+4+4=32, compressed texcoords.
    RxOpenGLMeshInstanceData inst = {};
    inst.numVertices = 2;
    uint16 indexData[3] = {0, 1, 0};
    inst.indexData = indexData;
    inst.numIndices = 3;
    attribCalls = 0;
    assert(privateData.instanceCB(&atomic, &inst, 0, 0) == 1);
    assert(inst.vertexDesc == geometry.flags);
    assert(inst.vertexStride == 32 && inst.vertexDataSize == 64);
    assert(vertexArgs[0] == 2 && vertexArgs[1] == 64 &&
           vertexArgs[2] == 32);
    assert(indicesPtr == indexData && indicesType == 0x1403 &&
           indicesCount == 3);
    assert(attribCalls == 4);
    assert(attribs[0].index == 0 && attribs[0].offset == 0);
    assert(attribs[1].index == 2 && attribs[1].offset == 12);
    assert(attribs[2].index == 3 && attribs[2].type == 0x1401 &&
           attribs[2].normalized == 1 && attribs[2].offset == 24);
    assert(attribs[3].index == 1 && attribs[3].type == 0x1403 &&
           attribs[3].offset == 28);
    assert(inst.emuArrayRef == 0xABC && storeArgs[0] == 0 &&
           storeArgs[1] == 1);
    assert(inst.vertexAlpha == 1); // second alpha 128
    assert(FloatAt(vertexPtr, 0) == 1 && FloatAt(vertexPtr, 8) == 3);
    assert(FloatAt(vertexPtr, 32 + 4) == 5);
    assert(FloatAt(vertexPtr, 12) == 0 && FloatAt(vertexPtr, 16) == 1);
    assert(vertexPtr[24] == 10 && vertexPtr[27] == 255);
    assert(vertexPtr[32 + 24] == 40 && vertexPtr[32 + 27] == 128);
    int16 uv[2];
    std::memcpy(uv, vertexPtr + 28, 4);
    assert(uv[0] == 256 && uv[1] == 512);
    std::memcpy(uv, vertexPtr + 32 + 28, 4);
    assert(uv[0] == -128 && uv[1] == 1024);
    std::free(vertexPtr);

    // Reinstance with no lock bits: early-out, desc still set.
    inst.vertexDesc = 0;
    attribCalls = 0;
    geometry.lockedSinceLastInst = 0;
    assert(privateData.instanceCB(&atomic, &inst, 0, 1) == 1);
    assert(inst.vertexDesc == geometry.flags && attribCalls == 0);

    // Native geometry: only vertexBufferRef is copied.
    geometry.flags |= rpGEOMETRYNATIVE;
    geometry.vertexBuffer = reinterpret_cast<void*>(0x1234);
    inst.vertexBufferRef = 0;
    assert(privateData.instanceCB(&atomic, &inst, 0, 0) == 1);
    assert(inst.vertexBufferRef == 0x1234);
    geometry.flags &= ~static_cast<uint32>(rpGEOMETRYNATIVE);

    // VertexArray morph interpolation + second colour.
    RpInterpolator& interp = At<RpInterpolator>(&atomic, 0x78);
    interp.startMorphTarget = 0;
    interp.endMorphTarget = 1;
    interp.recipTime = 0.5f;
    interp.position = 1.0f; // scale 0.5
    RwRGBA second[2] = {{1, 2, 3, 0}, {4, 5, 6, 0}};
    uint8 buffer[128] = {};
    geometry.lockedSinceLastInst = 0x18; // colour + texcoord 0
    inst.vertexStride = 40;
    inst.minVertexIdx = 0;
    _rxOpenGLAllInOneAtomicInstanceVertexArray(
        &inst, &atomic, &geometry,
        static_cast<RpGeometryFlag>(geometry.flags), 1, 1, buffer,
        nullptr, second);
    assert(FloatAt(buffer, 0) == 2 && FloatAt(buffer, 4) == 3);
    assert(FloatAt(buffer, 12) == 1 && FloatAt(buffer, 16) == 1);
    assert(buffer[24] == 10 && buffer[28] == 1);
    assert(inst.vertexAlpha == 1); // first array alpha, not second
    std::memcpy(uv, buffer + 32, 4);
    assert(uv[0] == 256);
    interp.endMorphTarget = 0;

    // ReinstanceCB lock handling.
    alignas(8) uint8 resBuffer[0x34 + sizeof(inst)] = {};
    geometry.lockedSinceLastInst = 0;
    reinstanceCalls = 0;
    assert(privateData.reinstanceCB(
               &atomic,
               reinterpret_cast<RwResEntry*>(resBuffer),
               &meshHeader, 0, privateData.instanceCB) == 1);
    assert(reinstanceCalls == 0);
    geometry.lockedSinceLastInst = 0x10;
    reinstanceResult = 0;
    assert(privateData.reinstanceCB(
               &atomic,
               reinterpret_cast<RwResEntry*>(resBuffer),
               &meshHeader, 0, privateData.instanceCB) == 0);
    assert(geometry.lockedSinceLastInst == 0x10);
    assert(reinstanceMesh == resBuffer + 0x34);
    reinstanceResult = 1;
    assert(privateData.reinstanceCB(
               &atomic,
               reinterpret_cast<RwResEntry*>(resBuffer),
               &meshHeader, 0, privateData.instanceCB) == 1);
    assert(geometry.lockedSinceLastInst == 0);

    // LightingCB: no light flag, then no world, then in range.
    alignas(8) uint8 engine[0x400] = {};
    RwEngineInstance = engine;
    _rxOpenGLDefaultAllInOneAtomicLightingCB(&atomic);
    assert(lightsEnableArg == 0 && globalLightsCalls == 0);
    geometry.flags |= rpGEOMETRYLIGHT;
    _rxOpenGLDefaultAllInOneAtomicLightingCB(&atomic);
    assert(lightsEnableArg == 0 && globalLightsCalls == 0);
    At<void*>(engine, 0x08) = engine; // curWorld non-null
    // Sector tie: atomic list head at +0x90, tie link at +0x18
    // of RpTie, worldSector at tie+0x28.
    alignas(8) uint8 tie[0x30] = {};
    alignas(8) uint8 sector[0xE8] = {};
    alignas(8) uint8 lightTie[0x30] = {};
    alignas(8) uint8 light[0x68] = {};
    RwLLLink* atomicHead = &At<RwLLLink>(&atomic, 0x90);
    RwLLLink* tieLink = &At<RwLLLink>(tie, 0x18);
    atomicHead->next = atomicHead->prev = tieLink;
    tieLink->next = tieLink->prev = atomicHead;
    At<void*>(tie, 0x28) = sector;
    RwLLLink* sectorHead = &At<RwLLLink>(sector, 0x90);
    RwLLLink* lightTieLink = &At<RwLLLink>(lightTie, 0x00);
    sectorHead->next = sectorHead->prev = lightTieLink;
    lightTieLink->next = lightTieLink->prev = sectorHead;
    At<void*>(lightTie, 0x10) = light;
    At<uint8>(light, 0x02) = 1;    // rpLIGHTATOMICS
    At<float>(light, 0x28) = 10;   // radius
    std::memset(ltmBuffer, 0, sizeof(ltmBuffer));
    At<RwV3d>(ltmBuffer, 0x30) = {1, 2, 3}; // light at centre
    _rxOpenGLDefaultAllInOneAtomicLightingCB(&atomic);
    assert(globalLightsCalls == 1 && localLightsCalls == 1);
    assert(lightsEnableArg == (1 | 2));
    assert(At<uint16>(engine, 0x12) == 1);
    assert(At<uint16>(light, 0x60) == 1);
    // Out of range: marked, but local light not enabled.
    At<RwV3d>(ltmBuffer, 0x30) = {100, 2, 3};
    _rxOpenGLDefaultAllInOneAtomicLightingCB(&atomic);
    assert(localLightsCalls == 1 && lightsEnableArg == 1);
    assert(At<uint16>(light, 0x60) == 2);
    geometry.flags &= ~static_cast<uint32>(rpGEOMETRYLIGHT);

    // Node body early-out keeps lighting enabled.
    alignas(8) uint8 paramBuffer[0x10] = {};
    At<RpAtomic*>(paramBuffer, 0) = &atomic;
    auto* params =
        reinterpret_cast<RxPipelineNodeParam*>(paramBuffer);
    auto* node = reinterpret_cast<RxPipelineNode*>(nodeBuffer);
    _rwOpenGLLightingEnabled = 1;
    disabledCap = 0;
    geometry.numVertices = 0;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 1);
    assert(_rwOpenGLLightingEnabled == 1 && disabledCap == 0);
    geometry.numVertices = 2;

    // Serial match: MRU move + render + lighting disable.
    alignas(8) uint8 entryBuffer[0x40] = {};
    auto* entry = reinterpret_cast<RwResEntry*>(entryBuffer);
    At<RxOpenGLResEntryHeader>(entry, 0x30).serialNumber = 5;
    geometry.repEntry = entry;
    RwLLLink otherA = {}, otherB = {}, usedHead = {};
    entry->link.next = &otherA;
    entry->link.prev = &otherB;
    otherA.prev = &entry->link;
    otherB.next = &entry->link;
    usedHead.next = usedHead.prev = &usedHead;
    resourcesModuleStub = 0x300;
    At<RwLinkList*>(engine + 0x300, 0x40) =
        reinterpret_cast<RwLinkList*>(&usedHead);
    static int renderCalls;
    static RwResEntry* renderEntry;
    static uint32 renderFlags;
    privateData.reinstanceCB = nullptr;
    privateData.lightingCB = nullptr;
    privateData.renderCB = [](RwResEntry* e, void*, RwUInt8 type,
                              RwUInt32 flags) {
        renderCalls++;
        renderEntry = e;
        assert(type == 1);
        renderFlags = flags;
    };
    At<uint8>(ltmBuffer, 0x0E) = 0x02; // identity
    pushCalls = popCalls = 0;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 1);
    assert(renderCalls == 1 && renderEntry == entry);
    assert(renderFlags == geometry.flags);
    assert(pushCalls == 0 && popCalls == 0);
    assert(usedHead.next == &entry->link);
    assert(entry->link.prev == &usedHead);
    assert(otherA.prev == &otherB && otherB.next == &otherA);
    assert(disabledCap == 0xB50 && _rwOpenGLLightingEnabled == 0);

    // Non-identity LTM pushes/pops around the render.
    At<uint8>(ltmBuffer, 0x0E) = 0;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 1);
    assert(pushCalls == 1 && popCalls == 1);

    // Serial mismatch: free + instance, lock cleared.
    At<RxOpenGLResEntryHeader>(entry, 0x30).serialNumber = 9;
    geometry.lockedSinceLastInst = 0xFFF;
    instanceResult = entry;
    freeResEntryCalls = instanceCalls = 0;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 1);
    assert(freeResEntryCalls == 1 && instanceCalls == 1);
    assert(instanceOwner == &geometry); // numMorphTargets == 1
    assert(geometry.lockedSinceLastInst == 0);

    // Instance failure returns FALSE.
    At<RxOpenGLResEntryHeader>(entry, 0x30).serialNumber = 9;
    geometry.repEntry = entry;
    instanceResult = nullptr;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 0);

    // Reinstance failure frees and returns FALSE.
    At<RxOpenGLResEntryHeader>(entry, 0x30).serialNumber = 5;
    geometry.repEntry = entry;
    privateData.reinstanceCB =
        [](void*, RwResEntry*, const RpMeshHeader*, RwBool,
           RxOpenGLAllInOneInstanceCallBack) -> RwBool {
        return 0;
    };
    freeResEntryCalls = 0;
    assert(_rxOpenGLDefaultAtomicAllInOneNode(node, params) == 0);
    assert(freeResEntryCalls == 1);

    std::printf("test_node_opengl_atomic_all_in_one: ok\n");
    return 0;
}
