#include "NodeOpenGLWorldSectorAllInOne.h"

#include <cstdlib>
#include <cstring>

// NodeOpenGLWorldSectorAllInOne.cpp — see the header for
// layouts, quirks and labels. Status: reversed, NOT verified.

namespace {

// Offset access for the incomplete canonical layouts.
template <typename T>
T& At(void* base, uint32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}
template <typename T>
const T& At(const void* base, uint32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// RxNodeDefinition mirror (p2core.h, size 0x78, P2Core.h);
// only used for the static definition below.
struct NodeDefinitionLayout {
    char* name;                              // 0x00
    void* nodeBody;                          // 0x08
    void* nodeInit;                          // 0x10
    void* nodeTerm;                          // 0x18
    void* pipelineNodeInit;                  // 0x20
    void* pipelineNodeTerm;                  // 0x28
    void* pipelineNodeConfig;                // 0x30
    void* configMsgHandler;                  // 0x38
    uint8 io[0x28];                          // 0x40
    uint32 pipelineNodePrivateDataSize;      // 0x68
    int32 editable;                          // 0x6C
    int32 inputPipesCnt;                     // 0x70
    uint32 pad74;                            // 0x74
};
VALIDATE_SIZE(NodeDefinitionLayout, 0x78);
VALIDATE_OFFSET(NodeDefinitionLayout,
                pipelineNodePrivateDataSize, 0x68);

// RpWorldSector mirror (basector.h, size 0xE8, RwWorldObj.h);
// only the fields this TU touches.
struct WorldSectorLayout {
    uint8 pad00[0x10];                       // 0x00
    const RwV3d* vertices;                   // 0x10
    const int8* normals;                     // 0x18, int8[4]/vtx
    const RwTexCoords* texCoords[8];         // 0x20
    const RwRGBA* preLitLum;                 // 0x60
    RwResEntry* repEntry;                    // 0x68
    uint8 pad70[0x20];                       // 0x70
    RwLLLink lightsInWorldSector;            // 0x90
    uint8 padA0[0x30];                       // 0xA0
    RpMeshHeader* mesh;                      // 0xD0
    uint8 padD8[0x0A];                       // 0xD8
    uint16 numVertices;                      // 0xE2
    uint16 padE4[2];                         // 0xE4
};
VALIDATE_SIZE(WorldSectorLayout, 0xE8);
VALIDATE_OFFSET(WorldSectorLayout, vertices, 0x10);
VALIDATE_OFFSET(WorldSectorLayout, normals, 0x18);
VALIDATE_OFFSET(WorldSectorLayout, texCoords, 0x20);
VALIDATE_OFFSET(WorldSectorLayout, preLitLum, 0x60);
VALIDATE_OFFSET(WorldSectorLayout, repEntry, 0x68);
VALIDATE_OFFSET(WorldSectorLayout, lightsInWorldSector, 0x90);
VALIDATE_OFFSET(WorldSectorLayout, mesh, 0xD0);
VALIDATE_OFFSET(WorldSectorLayout, numVertices, 0xE2);

_rxOpenGLAllInOnePrivateData* PrivateData(RxPipelineNode* node) {
    return At<_rxOpenGLAllInOnePrivateData*>(node, 0x28);
}

// RwGlobals.curWorld (0x08) -> RpWorld.flags (0x10).
uint32 CurWorldFlags() {
    const void* curWorld = At<void*>(RwEngineInstance, 0x08);
    return At<uint32>(curWorld, 0x10);
}

} // namespace

// 0x2CBFB8
RxNodeDefinition* RxNodeDefinitionGetOpenGLWorldSectorAllInOne() {
    static char openglWorldSectorAllInOne_csl[30] =
        "OpenGLWorldSectorAllInOne.csl";
    static NodeDefinitionLayout nodeOpenGLWorldSectorAllInOneCSL = {
        openglWorldSectorAllInOne_csl,
        reinterpret_cast<void*>(&openglWorldSectorAllInOneNode),
        nullptr,
        nullptr,
        reinterpret_cast<void*>(
            &openglWorldSectorAllInOnePipelineInit),
        reinterpret_cast<void*>(&_rxOpenGLAllInOnePipelineTerm),
        nullptr,
        nullptr,
        {},
        0x28,
        0,
        0,
        0,
    };
    return reinterpret_cast<RxNodeDefinition*>(
        &nodeOpenGLWorldSectorAllInOneCSL);
}

// 0x2CBFC4. reinstanceCB is never consulted (TERAMATI quirk).
static RwBool openglWorldSectorAllInOneNode(
    RxPipelineNode* self, const RxPipelineNodeParam* params) {
    WorldSectorLayout* sector =
        At<WorldSectorLayout*>(params, 0x00);
    if (!sector->numVertices)
        return 1;
    RpMeshHeader* meshHeader = sector->mesh;
    if (!meshHeader->numMeshes)
        return 1;

    RwResEntry* resEntry = sector->repEntry;
    _rxOpenGLAllInOnePrivateData* privateData;

    if (resEntry &&
        At<RxOpenGLResEntryHeader>(resEntry, 0x30).serialNumber ==
            meshHeader->serialNum) {
        privateData = PrivateData(self);
        // Move to the head of usedEntries (inlined; skipped
        // entirely when link.next is null — TERAMATI quirk).
        if (resEntry->link.next) {
            resEntry->link.prev->next = resEntry->link.next;
            resEntry->link.next->prev = resEntry->link.prev;
            RwLLLink* usedEntries = At<RwLLLink*>(
                static_cast<char*>(RwEngineInstance) +
                    resourcesModuleGlobalsOffset,
                0x40);
            resEntry->link.next = usedEntries->next;
            resEntry->link.prev = usedEntries;
            usedEntries->next->prev = &resEntry->link;
            usedEntries->next = &resEntry->link;
        }
    } else {
        if (resEntry)
            RwResourcesFreeResEntry(resEntry);
        privateData = PrivateData(self);
        resEntry = _rxOpenGLInstance(
            sector, sector, &sector->repEntry, meshHeader,
            privateData->instanceDLandVA,
            privateData->instanceCB);
        if (!resEntry)
            return 0;
    }

    if (privateData->lightingCB)
        privateData->lightingCB(sector);
    if (_rwOpenGLNormalizeEnabled) {
        emu_glDisable(0xBA1); // GL_NORMALIZE (INFERENSI name)
        _rwOpenGLNormalizeEnabled = 0;
    }
    if (privateData->renderCB)
        privateData->renderCB(resEntry, sector, 0xFF,
                              CurWorldFlags());
    if (_rwOpenGLLightingEnabled) {
        emu_glDisable(0xB50); // GL_LIGHTING (INFERENSI name)
        _rwOpenGLLightingEnabled = 0;
    }
    return 1;
}

// 0x2CC144
static RwBool openglWorldSectorAllInOnePipelineInit(
    RxPipelineNode* node) {
    if (!_rxOpenGLAllInOnePipelineInit(node))
        return 0;
    _rxOpenGLAllInOnePrivateData* privateData = PrivateData(node);
    privateData->instanceDLandVA = 1;
    privateData->instanceCB =
        &openglDefaultWorldSectorInstanceCB;
    privateData->reinstanceCB = nullptr;
    privateData->lightingCB =
        &openglDefaultWorldSectorLightingCB;
    privateData->renderCB = &_rxOpenGLDefaultAllInOneRenderCB;
    return 1;
}

// 0x2CC194. Both int arguments are ignored (TERAMATI).
static RwBool openglDefaultWorldSectorInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instanceData,
    int32 /*instanceDLandVA*/, int32 /*reinstance*/) {
    const WorldSectorLayout* sector =
        static_cast<const WorldSectorLayout*>(object);
    const uint32 worldFlags = CurWorldFlags();
    instanceData->vertexDesc = worldFlags;
    const int32 numTexCoords =
        (worldFlags & rpGEOMETRYTEXTURED2)
            ? 2
            : static_cast<int32>((worldFlags >> 2) & 1);
    const uint32 numVertices = instanceData->numVertices;
    const uint32 minVertexIdx = instanceData->minVertexIdx;

    // Attributes are registered before the vertex buffer is
    // malloc'd (TERAMATI order). GL_FLOAT 0x1406 (INFERENSI).
    emu_ArraysReset();
    emu_ArraysVertexAttrib(0, 3, 0x1406, 0, 0);
    uint32 stride = 12;
    instanceData->vertexStride = stride;
    if (worldFlags & rpGEOMETRYNORMALS) {
        emu_ArraysVertexAttrib(2, 3, 0x1406, 0, 12);
        stride += 12;
        instanceData->vertexStride = stride;
    }
    if (worldFlags & rpGEOMETRYPRELIT) {
        // Colour as GL_FLOAT size 4 normalized (TERAMATI;
        // the atomic node uses GL_UNSIGNED_BYTE here).
        emu_ArraysVertexAttrib(3, 4, 0x1406, 1,
                               static_cast<int32>(stride));
        stride += 4;
        instanceData->vertexStride = stride;
    }
    if (numTexCoords)
        emu_ArraysVertexAttrib(1, 2, 0x1406, 0,
                               static_cast<int32>(stride));
    stride += static_cast<uint32>(numTexCoords) * 8;
    instanceData->vertexStride = stride;
    instanceData->vertexDataSize = numVertices * stride;

    // No null check, never freed here (TERAMATI quirks).
    uint8* baseVertexMem = static_cast<uint8*>(
        std::malloc(instanceData->vertexDataSize));

    const RwV3d* vertex = sector->vertices + minVertexIdx;
    uint8* vertexData = baseVertexMem;
    for (uint32 i = 0; i < numVertices; i++) {
        std::memcpy(vertexData, vertex, sizeof(RwV3d));
        vertex++;
        vertexData += stride;
    }

    uint32 offset = 12;
    if (worldFlags & rpGEOMETRYNORMALS) {
        const int8* normal =
            sector->normals + minVertexIdx * 4;
        vertexData = baseVertexMem + offset;
        for (uint32 i = 0; i < numVertices; i++) {
            // Packed int8 normals, scale 1/128 (0x71A244).
            float* dst = reinterpret_cast<float*>(vertexData);
            dst[0] = normal[0] * 0.0078125f;
            dst[1] = normal[1] * 0.0078125f;
            dst[2] = normal[2] * 0.0078125f;
            normal += 4;
            vertexData += stride;
        }
        offset = 24;
    }

    if (worldFlags & rpGEOMETRYPRELIT) {
        const RwRGBA* color = sector->preLitLum + minVertexIdx;
        vertexData = baseVertexMem + offset;
        uint8 alpha = 0xFF;
        const uint32 materialColor =
            (worldFlags & rpGEOMETRYMODULATEMATERIALCOLOR)
                ? At<uint32>(instanceData->material, 0x08)
                : 0xFFFFFFFF;
        if (materialColor != 0xFFFFFFFF) {
            const uint8* mat =
                reinterpret_cast<const uint8*>(&materialColor);
            for (uint32 i = 0; i < numVertices; i++) {
                const uint8* src =
                    reinterpret_cast<const uint8*>(color);
                // Asymmetric packing, bit-exact (TERAMATI
                // quirk): low bytes for prod0/prod1, high
                // bytes for prod2/prod3.
                const uint32 prod0 = src[0] * (mat[0] + 1);
                const uint32 prod1 = src[1] * (mat[1] + 1);
                const uint32 prod2 = src[2] * (mat[2] + 1);
                const uint32 prod3 = src[3] * (mat[3] + 1);
                const uint32 out = (prod1 & 0xFF) |
                                   ((prod0 & 0xFF) << 8) |
                                   ((prod2 >> 8) << 16) |
                                   ((prod3 >> 8) << 24);
                std::memcpy(vertexData, &out, 4);
                alpha &= src[3];
                color++;
                vertexData += stride;
            }
        } else {
            for (uint32 i = 0; i < numVertices; i++) {
                std::memcpy(vertexData, color, 4);
                alpha &= color->a;
                color++;
                vertexData += stride;
            }
        }
        instanceData->vertexAlpha = alpha != 0xFF;
        offset += 4;
    } else {
        instanceData->vertexAlpha = 0;
    }

    for (int32 idx = 0; idx < numTexCoords; idx++) {
        const RwTexCoords* texCoord =
            sector->texCoords[idx] + minVertexIdx;
        vertexData = baseVertexMem + offset;
        for (uint32 i = 0; i < numVertices; i++) {
            std::memcpy(vertexData, texCoord, 8);
            texCoord++;
            vertexData += stride;
        }
        offset += 8;
    }

    if (instanceData->indexData)
        emu_ArraysIndices(instanceData->indexData, 0x1403,
                          instanceData->numIndices);
    emu_ArraysVertex(baseVertexMem, numVertices,
                     instanceData->vertexDataSize, stride);
    instanceData->emuArrayRef = emu_ArraysStore(0, 1);
    return 1;
}

// 0x2CC4F0
static void openglDefaultWorldSectorLightingCB(void* object) {
    WorldSectorLayout* sector =
        static_cast<WorldSectorLayout*>(object);
    RwBool lightingEnabled = 0;

    if (CurWorldFlags() & rpGEOMETRYLIGHT) {
        lightingEnabled =
            _rwOpenGLLightsGlobalLightsEnable(rpLIGHTWORLD);
        // Incremented but never compared/stamped in this CB
        // (TERAMATI quirk).
        ++At<uint16>(RwEngineInstance, 0x12);
        const RwLLLink* end = &sector->lightsInWorldSector;
        for (const RwLLLink* cur = end->next; cur != end;
             cur = cur->next) {
            // RpLightTie light at 0x10, flags byte at 0x02.
            const RpLight* light = At<RpLight*>(cur, 0x10);
            if (light && (At<uint8>(light, 0x02) & 0x02))
                lightingEnabled |=
                    _rwOpenGLLightsLocalLightEnable(light);
        }
    }
    _rwOpenGLLightsEnable(lightingEnabled);
}
