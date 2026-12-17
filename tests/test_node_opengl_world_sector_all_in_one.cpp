// Host tests for NodeOpenGLWorldSectorAllInOne
// (nodeOpenGLWorldSectorAllInOne.cpp, 5 functions; reversed,
// NOT verified on device). Externals are stubbed weak here,
// ahead of the out-of-line definitions under test, so the
// real definitions win when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; the
// malloc'd vertex buffer is captured and freed by the test.

#undef NDEBUG
#include "../source/game/Renderer/NodeOpenGLWorldSectorAllInOne.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) RwBool _rwOpenGLNormalizeEnabled;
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
static void* instanceObject;
static void* instanceOwner;
static RwBool instanceDLandVAArg;
static int instanceCalls;
__attribute__((weak)) RwResEntry* _rxOpenGLInstance(
    void* object, void* owner, RwResEntry** resEntryPtr,
    RpMeshHeader*, RwBool instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack) {
    instanceCalls++;
    instanceObject = object;
    instanceOwner = owner;
    instanceDLandVAArg = instanceDLandVA;
    *resEntryPtr = instanceResult;
    return instanceResult;
}

static char events[64];
static int eventLen;
static void LogEvent(char c) { events[eventLen++] = c; }
__attribute__((weak)) void emu_glDisable(uint32 cap) {
    LogEvent(cap == 0xBA1 ? 'N' : cap == 0xB50 ? 'L' : '?');
}

static int arraysResetCalls;
__attribute__((weak)) void emu_ArraysReset() {
    arraysResetCalls++;
}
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

static int lightsEnableArg;
static int lightsEnableCalls;
__attribute__((weak)) void _rwOpenGLLightsEnable(int32 enable) {
    lightsEnableArg = enable;
    lightsEnableCalls++;
}
static RpLightFlag globalFlagsArg;
static RwBool globalResult;
__attribute__((weak)) RwBool _rwOpenGLLightsGlobalLightsEnable(
    RpLightFlag flags) {
    globalFlagsArg = flags;
    return globalResult;
}
static const RpLight* localLights[8];
static int localCalls;
__attribute__((weak)) RwBool _rwOpenGLLightsLocalLightEnable(
    const RpLight* light) {
    localLights[localCalls++] = light;
    return localCalls == 2; // second light turns lighting on
}

// ---- fixtures ----------------------------------------------------

template <typename T>
static T& At(void* base, uint32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

static uint8 globalsBuf[0x200];
static uint8 worldBuf[0xA8];
static RwLLLink usedHead;

static void SetupGlobals(uint32 worldFlags) {
    std::memset(globalsBuf, 0, sizeof(globalsBuf));
    std::memset(worldBuf, 0, sizeof(worldBuf));
    At<void*>(globalsBuf, 0x08) = worldBuf;   // curWorld
    At<uint32>(worldBuf, 0x10) = worldFlags;  // RpWorld.flags
    RwEngineInstance = globalsBuf;
    resourcesModuleStub = 0x80;
    // usedEntries pointer at globals + offset + 0x40
    At<RwLLLink*>(globalsBuf, 0x80 + 0x40) = &usedHead;
    usedHead.next = &usedHead;
    usedHead.prev = &usedHead;
}

static uint8 sectorBuf[0xE8];
static RpMeshHeader meshHeader;
static uint8 nodeBuf[0x50];
static _rxOpenGLAllInOnePrivateData privateData;
static void* paramsBuf[2];

using NodeBody = RwBool (*)(RxPipelineNode*,
                            const RxPipelineNodeParam*);
using PipelineInit = RwBool (*)(RxPipelineNode*);

static NodeBody GetNodeBody() {
    void* def = RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
    return At<NodeBody>(def, 0x08);
}
static PipelineInit GetPipelineInit() {
    void* def = RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
    return At<PipelineInit>(def, 0x20);
}

static void SetupSector(uint16 numVertices, uint16 numMeshes,
                        uint16 serialNum) {
    std::memset(sectorBuf, 0, sizeof(sectorBuf));
    std::memset(&meshHeader, 0, sizeof(meshHeader));
    meshHeader.numMeshes = numMeshes;
    meshHeader.serialNum = serialNum;
    At<RpMeshHeader*>(sectorBuf, 0xD0) = &meshHeader;
    At<uint16>(sectorBuf, 0xE2) = numVertices;
    At<RwLLLink>(sectorBuf, 0x90).next =
        &At<RwLLLink>(sectorBuf, 0x90);
    At<RwLLLink>(sectorBuf, 0x90).prev =
        &At<RwLLLink>(sectorBuf, 0x90);
    std::memset(nodeBuf, 0, sizeof(nodeBuf));
    std::memset(&privateData, 0, sizeof(privateData));
    At<_rxOpenGLAllInOnePrivateData*>(nodeBuf, 0x28) =
        &privateData;
    paramsBuf[0] = sectorBuf;
    paramsBuf[1] = nullptr;
}

static void* renderObject;
static RwResEntry* renderResEntry;
static uint32 renderType, renderFlags;
static void TestRenderCB(RwResEntry* resEntry, void* object,
                         RwUInt8 type, RwUInt32 flags) {
    LogEvent('R');
    renderResEntry = resEntry;
    renderObject = object;
    renderType = type;
    renderFlags = flags;
}
static void* lightingObject;
static void TestLightingCB(void* object) {
    LogEvent('C');
    lightingObject = object;
}
static int reinstanceCalls;
static RwBool TestReinstanceCB(void*, RwResEntry*,
                               const RpMeshHeader*, RwBool,
                               RxOpenGLAllInOneInstanceCallBack) {
    reinstanceCalls++;
    return 0; // would fail the node if it were ever called
}

int main() {
    // -- definition ----------------------------------------------
    void* def = RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
    assert(def == RxNodeDefinitionGetOpenGLWorldSectorAllInOne());
    assert(std::strcmp(At<char*>(def, 0x00),
                       "OpenGLWorldSectorAllInOne.csl") == 0);
    assert(At<void*>(def, 0x08) != nullptr);  // nodeBody
    assert(At<void*>(def, 0x10) == nullptr);  // nodeInit
    assert(At<void*>(def, 0x18) == nullptr);  // nodeTerm
    assert(At<void*>(def, 0x20) != nullptr);  // pipelineNodeInit
    assert(At<void*>(def, 0x28) ==
           reinterpret_cast<void*>(
               &_rxOpenGLAllInOnePipelineTerm));
    assert(At<void*>(def, 0x30) == nullptr);
    assert(At<void*>(def, 0x38) == nullptr);
    assert(At<uint32>(def, 0x68) == 0x28);
    assert(At<int32>(def, 0x6C) == 0);
    assert(At<int32>(def, 0x70) == 0);

    // -- pipeline init -------------------------------------------
    SetupGlobals(0);
    SetupSector(3, 1, 7);
    pipelineInitResult = 0;
    assert(GetPipelineInit()(
               reinterpret_cast<RxPipelineNode*>(nodeBuf)) == 0);
    pipelineInitResult = 1;
    assert(GetPipelineInit()(
               reinterpret_cast<RxPipelineNode*>(nodeBuf)) == 1);
    assert(privateData.instanceDLandVA == 1);
    assert(privateData.instanceCB != nullptr);
    assert(privateData.reinstanceCB == nullptr);
    assert(privateData.lightingCB != nullptr);
    assert(privateData.renderCB ==
           &_rxOpenGLDefaultAllInOneRenderCB);
    auto instanceCB = privateData.instanceCB;
    auto lightingCB = privateData.lightingCB;

    // -- node: early returns touch no GL state -------------------
    SetupGlobals(0x1234);
    _rwOpenGLNormalizeEnabled = 1;
    _rwOpenGLLightingEnabled = 1;
    eventLen = 0;
    SetupSector(0, 1, 7);
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 1);
    SetupSector(3, 0, 7);
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 1);
    assert(eventLen == 0);
    assert(_rwOpenGLNormalizeEnabled == 1);
    assert(_rwOpenGLLightingEnabled == 1);

    // -- node: serial match, move to head, no reinstance ---------
    SetupSector(3, 1, 7);
    static uint8 resBuf[0x40];
    std::memset(resBuf, 0, sizeof(resBuf));
    RwResEntry* resEntry =
        reinterpret_cast<RwResEntry*>(resBuf);
    At<uint16>(resBuf, 0x30) = 7; // serialNumber
    At<RwResEntry*>(sectorBuf, 0x68) = resEntry;
    static RwLLLink other1, other2;
    usedHead.next = &other1;
    usedHead.prev = &other2;
    other1.next = &resEntry->link;
    other1.prev = &usedHead;
    resEntry->link.next = &other2;
    resEntry->link.prev = &other1;
    other2.next = &usedHead;
    other2.prev = &resEntry->link;
    privateData.lightingCB = &TestLightingCB;
    privateData.renderCB = &TestRenderCB;
    privateData.reinstanceCB = &TestReinstanceCB;
    reinstanceCalls = 0;
    freeResEntryCalls = 0;
    instanceCalls = 0;
    eventLen = 0;
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 1);
    assert(reinstanceCalls == 0); // quirk: never consulted
    assert(freeResEntryCalls == 0 && instanceCalls == 0);
    assert(usedHead.next == &resEntry->link);
    assert(resEntry->link.prev == &usedHead);
    assert(resEntry->link.next == &other1);
    assert(other1.prev == &resEntry->link);
    assert(other2.next == &usedHead);
    // lighting CB, then GL_NORMALIZE off, render, GL_LIGHTING off
    assert(eventLen == 4 && std::memcmp(events, "CNRL", 4) == 0);
    assert(lightingObject == sectorBuf);
    assert(renderResEntry == resEntry);
    assert(renderObject == sectorBuf);
    assert(renderType == 0xFF);
    assert(renderFlags == 0x1234);
    assert(_rwOpenGLNormalizeEnabled == 0);
    assert(_rwOpenGLLightingEnabled == 0);

    // serial match with link.next null: move skipped, and with
    // no callbacks the GL disables still happen
    resEntry->link.next = nullptr;
    privateData.lightingCB = nullptr;
    privateData.renderCB = nullptr;
    _rwOpenGLNormalizeEnabled = 1;
    _rwOpenGLLightingEnabled = 1;
    eventLen = 0;
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 1);
    assert(eventLen == 2 && std::memcmp(events, "NL", 2) == 0);

    // -- node: serial mismatch frees and instances ---------------
    SetupSector(3, 1, 9);
    At<uint16>(resBuf, 0x30) = 7;
    At<RwResEntry*>(sectorBuf, 0x68) = resEntry;
    privateData.instanceDLandVA = 1;
    privateData.lightingCB = &TestLightingCB;
    privateData.renderCB = &TestRenderCB;
    static uint8 newResBuf[0x40];
    instanceResult = reinterpret_cast<RwResEntry*>(newResBuf);
    freeResEntryCalls = 0;
    instanceCalls = 0;
    eventLen = 0;
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 1);
    assert(freeResEntryCalls == 1);
    assert(instanceCalls == 1);
    assert(instanceObject == sectorBuf);
    assert(instanceOwner == sectorBuf);
    assert(instanceDLandVAArg == 1);
    assert(At<RwResEntry*>(sectorBuf, 0x68) == instanceResult);
    assert(renderResEntry == instanceResult);
    assert(eventLen == 2 && std::memcmp(events, "CR", 2) == 0);

    // instance failure: FALSE, no GL state touched
    SetupSector(3, 1, 9);
    privateData.lightingCB = &TestLightingCB;
    privateData.renderCB = &TestRenderCB;
    instanceResult = nullptr;
    _rwOpenGLNormalizeEnabled = 1;
    _rwOpenGLLightingEnabled = 1;
    eventLen = 0;
    assert(GetNodeBody()(reinterpret_cast<RxPipelineNode*>(nodeBuf),
                         reinterpret_cast<RxPipelineNodeParam*>(
                             paramsBuf)) == 0);
    assert(eventLen == 0);
    assert(_rwOpenGLNormalizeEnabled == 1);
    assert(_rwOpenGLLightingEnabled == 1);

    // -- instance CB: full flags, modulated colour ---------------
    // TEXTURED2|MODULATE|LIGHT|NORMALS|PRELIT = 0x80|0x40|0x20|0x10|0x08
    SetupGlobals(0xF8);
    SetupSector(2, 1, 7);
    static RwV3d verts[3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    static int8 normals[12] = {0, 0, 0, 0, 127, -128, 64, 9,
                               -64, 32, -32, 0};
    static RwRGBA preLit[3] = {{0, 0, 0, 0},
                               {100, 50, 200, 255},
                               {255, 128, 10, 128}};
    static RwTexCoords tex0[3] = {{0, 0}, {0.5f, 0.25f}, {1, 1}};
    static RwTexCoords tex1[3] = {{0, 0}, {0.125f, 0.75f}, {2, 3}};
    At<const RwV3d*>(sectorBuf, 0x10) = verts;
    At<const int8*>(sectorBuf, 0x18) = normals;
    At<const RwTexCoords*>(sectorBuf, 0x20) = tex0;
    At<const RwTexCoords*>(sectorBuf, 0x28) = tex1;
    At<const RwRGBA*>(sectorBuf, 0x60) = preLit;
    static uint8 materialBuf[0x20];
    std::memset(materialBuf, 0, sizeof(materialBuf));
    // material colour bytes [10, 20, 30, 40] at +0x08
    materialBuf[0x08] = 10;
    materialBuf[0x09] = 20;
    materialBuf[0x0A] = 30;
    materialBuf[0x0B] = 40;
    static uint16 indices[3] = {0, 1, 2};
    RxOpenGLMeshInstanceData inst;
    std::memset(&inst, 0, sizeof(inst));
    inst.numVertices = 2;
    inst.minVertexIdx = 1;
    inst.numIndices = 3;
    inst.indexData = indices;
    inst.material =
        reinterpret_cast<RpMaterial*>(materialBuf);
    arraysResetCalls = 0;
    attribCalls = 0;
    vertexPtr = nullptr;
    assert(instanceCB(sectorBuf, &inst, 123, 456) == 1);
    assert(inst.vertexDesc == 0xF8);
    // stride 12 + 12 normals + 4 colour + 2*8 tex = 44
    assert(inst.vertexStride == 44);
    assert(inst.vertexDataSize == 88);
    assert(arraysResetCalls == 1);
    assert(attribCalls == 4);
    assert(attribs[0].index == 0 && attribs[0].size == 3 &&
           attribs[0].type == 0x1406 && attribs[0].offset == 0);
    assert(attribs[1].index == 2 && attribs[1].size == 3 &&
           attribs[1].type == 0x1406 && attribs[1].offset == 12);
    // colour attrib is GL_FLOAT (quirk), normalized
    assert(attribs[2].index == 3 && attribs[2].size == 4 &&
           attribs[2].type == 0x1406 &&
           attribs[2].normalized == 1 && attribs[2].offset == 24);
    assert(attribs[3].index == 1 && attribs[3].size == 2 &&
           attribs[3].type == 0x1406 && attribs[3].offset == 28);
    assert(indicesPtr == indices && indicesType == 0x1403 &&
           indicesCount == 3);
    assert(vertexArgs[0] == 2 && vertexArgs[1] == 88 &&
           vertexArgs[2] == 44);
    assert(storeArgs[0] == 0 && storeArgs[1] == 1);
    assert(inst.emuArrayRef == 0xABC);
    assert(inst.vertexAlpha == 1); // second alpha 128
    assert(vertexPtr != nullptr);
    float f[3];
    std::memcpy(f, vertexPtr, 12);
    assert(f[0] == 4 && f[1] == 5 && f[2] == 6);
    std::memcpy(f, vertexPtr + 12, 12);
    assert(f[0] == 127 * 0.0078125f);
    assert(f[1] == -1.0f);
    assert(f[2] == 0.5f);
    // modulated packing quirk: [prod1&FF, prod0&FF, prod2>>8, prod3>>8]
    // src [100,50,200,255], mat [10,20,30,40]
    uint8 col[4];
    std::memcpy(col, vertexPtr + 24, 4);
    assert(col[0] == ((50 * 21) & 0xFF));
    assert(col[1] == ((100 * 11) & 0xFF));
    assert(col[2] == ((200 * 31) >> 8));
    assert(col[3] == ((255 * 41) >> 8));
    std::memcpy(f, vertexPtr + 28, 8);
    assert(f[0] == 0.5f && f[1] == 0.25f);
    std::memcpy(f, vertexPtr + 36, 8);
    assert(f[0] == 0.125f && f[1] == 0.75f);
    std::memcpy(f, vertexPtr + 44, 12);
    assert(f[0] == 7 && f[1] == 8 && f[2] == 9);
    std::free(vertexPtr);

    // -- instance CB: white material colour => plain copy --------
    std::memset(materialBuf + 0x08, 0xFF, 4);
    attribCalls = 0;
    assert(instanceCB(sectorBuf, &inst, 0, 0) == 1);
    std::memcpy(col, vertexPtr + 24, 4);
    assert(col[0] == 100 && col[1] == 50 && col[2] == 200 &&
           col[3] == 255);
    std::free(vertexPtr);

    // -- instance CB: no prelit/normals, TEXTURED only -----------
    SetupGlobals(0x04);
    std::memset(&inst, 0, sizeof(inst));
    inst.numVertices = 2;
    inst.minVertexIdx = 1;
    inst.vertexAlpha = 77;
    attribCalls = 0;
    indicesPtr = reinterpret_cast<void*>(1);
    assert(instanceCB(sectorBuf, &inst, 0, 0) == 1);
    assert(inst.vertexStride == 20); // 12 + 8
    assert(inst.vertexAlpha == 0);
    assert(attribCalls == 2);
    assert(attribs[1].index == 1 && attribs[1].offset == 12);
    assert(indicesPtr == reinterpret_cast<void*>(1)); // untouched
    std::memcpy(f, vertexPtr + 12, 8);
    assert(f[0] == 0.5f && f[1] == 0.25f);
    std::free(vertexPtr);

    // -- lighting CB ---------------------------------------------
    SetupGlobals(0x00); // LIGHT bit clear
    SetupSector(3, 1, 7);
    At<uint16>(globalsBuf, 0x12) = 0xFFFF;
    lightsEnableCalls = 0;
    localCalls = 0;
    lightingCB(sectorBuf);
    assert(lightsEnableCalls == 1 && lightsEnableArg == 0);
    assert(localCalls == 0);
    assert(At<uint16>(globalsBuf, 0x12) == 0xFFFF);

    SetupGlobals(0x20); // LIGHT bit set
    SetupSector(3, 1, 7);
    At<uint16>(globalsBuf, 0x12) = 0xFFFF;
    globalResult = 0;
    static uint8 lightBufs[3][0x68];
    static uint8 tieBufs[3][0x20];
    RwLLLink* head = &At<RwLLLink>(sectorBuf, 0x90);
    for (int i = 0; i < 3; i++) {
        std::memset(lightBufs[i], 0, sizeof(lightBufs[i]));
        std::memset(tieBufs[i], 0, sizeof(tieBufs[i]));
        At<void*>(tieBufs[i], 0x10) = lightBufs[i];
    }
    lightBufs[0][0x02] = 0x01; // bit 0 only: skipped
    lightBufs[1][0x02] = 0x02; // bit 1: enabled
    lightBufs[2][0x02] = 0x03; // both: enabled
    head->next = reinterpret_cast<RwLLLink*>(tieBufs[0]);
    At<RwLLLink*>(tieBufs[0], 0x00) =
        reinterpret_cast<RwLLLink*>(tieBufs[1]);
    At<RwLLLink*>(tieBufs[1], 0x00) =
        reinterpret_cast<RwLLLink*>(tieBufs[2]);
    At<RwLLLink*>(tieBufs[2], 0x00) = head;
    lightsEnableCalls = 0;
    localCalls = 0;
    lightingCB(sectorBuf);
    assert(globalFlagsArg == rpLIGHTWORLD);
    assert(At<uint16>(globalsBuf, 0x12) == 0); // wrap, unused
    assert(localCalls == 2);
    assert(localLights[0] ==
           reinterpret_cast<RpLight*>(lightBufs[1]));
    assert(localLights[1] ==
           reinterpret_cast<RpLight*>(lightBufs[2]));
    assert(lightsEnableCalls == 1 && lightsEnableArg == 1);

    std::printf("test_node_opengl_world_sector_all_in_one: OK\n");
    return 0;
}
