#include "NodeOpenGLAtomicAllInOne.h"

#include <cstdlib>
#include <cstring>

// NodeOpenGLAtomicAllInOne.cpp — see the header for layouts,
// quirks and labels. Status: reversed, NOT verified.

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

_rxOpenGLAllInOnePrivateData* PrivateData(RxPipelineNode* node) {
    return At<_rxOpenGLAllInOnePrivateData*>(node, 0x28);
}

void CopyVec3(uint8* dst, const RwV3d* src, uint32 numVertices,
              uint32 stride) {
    for (uint32 i = 0; i < numVertices; i++) {
        std::memcpy(dst, src, sizeof(RwV3d));
        src++;
        dst += stride;
    }
}

void LerpVec3(uint8* dst, const RwV3d* v1, const RwV3d* v2,
              float scale, uint32 numVertices, uint32 stride) {
    for (uint32 i = 0; i < numVertices; i++) {
        RwV3d out;
        out.x = v1->x + scale * (v2->x - v1->x);
        out.y = v1->y + scale * (v2->y - v1->y);
        out.z = v1->z + scale * (v2->z - v1->z);
        std::memcpy(dst, &out, sizeof(out));
        v1++;
        v2++;
        dst += stride;
    }
}

} // namespace

// 0x2CB5D4
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne() {
    static char openglAtomicAllInOne_csl[25] =
        "OpenGLAtomicAllInOne.csl";
    static NodeDefinitionLayout nodeOpenGLAtomicAllInOneCSL = {
        openglAtomicAllInOne_csl,
        reinterpret_cast<void*>(
            &_rxOpenGLDefaultAtomicAllInOneNode),
        nullptr,
        nullptr,
        reinterpret_cast<void*>(
            &openglAtomicAllInOnePipelineInit),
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
        &nodeOpenGLAtomicAllInOneCSL);
}

// 0x2CB5E0
RwBool _rxOpenGLDefaultAtomicAllInOneNode(
    RxPipelineNode* self, const RxPipelineNodeParam* params) {
    RpAtomic* atomic = At<RpAtomic*>(params, 0x00);
    RpGeometry* geometry = atomic->geometry;
    if (geometry->numVertices < 1)
        return 1;
    RpMeshHeader* meshHeader =
        static_cast<RpMeshHeader*>(geometry->mesh);
    if (!meshHeader->numMeshes)
        return 1;

    const int32 numMorphTargets = geometry->numMorphTargets;
    RwResEntry** resEntryPtr =
        numMorphTargets == 1
            ? reinterpret_cast<RwResEntry**>(&geometry->repEntry)
            : &At<RwResEntry*>(atomic, 0x28);
    RwResEntry* resEntry = *resEntryPtr;
    _rxOpenGLAllInOnePrivateData* privateData;

    if (resEntry &&
        At<RxOpenGLResEntryHeader>(resEntry, 0x30).serialNumber ==
            meshHeader->serialNum) {
        privateData = PrivateData(self);
        if (privateData->reinstanceCB &&
            !privateData->reinstanceCB(
                atomic, resEntry, meshHeader,
                privateData->instanceDLandVA,
                privateData->instanceCB)) {
            RwResourcesFreeResEntry(resEntry);
            return 0;
        }
        // Move to the head of usedEntries (inlined; skipped
        // entirely when link.next is null — TERAMATI quirk).
        if (resEntry->link.next) {
            resEntry->link.prev->next = resEntry->link.next;
            resEntry->link.next->prev = resEntry->link.prev;
            RwLinkList* usedEntries = At<RwLinkList*>(
                static_cast<char*>(RwEngineInstance) +
                    resourcesModuleGlobalsOffset,
                0x40);
            resEntry->link.next = usedEntries->link.next;
            resEntry->link.prev = &usedEntries->link;
            usedEntries->link.next->prev = &resEntry->link;
            usedEntries->link.next = &resEntry->link;
        }
    } else {
        if (resEntry)
            RwResourcesFreeResEntry(resEntry);
        privateData = PrivateData(self);
        void* owner = numMorphTargets == 1
                          ? static_cast<void*>(geometry)
                          : static_cast<void*>(atomic);
        resEntry = _rxOpenGLInstance(
            atomic, owner, resEntryPtr, meshHeader,
            privateData->instanceDLandVA,
            privateData->instanceCB);
        if (!resEntry)
            return 0;
        geometry->lockedSinceLastInst = 0;
    }

    if (privateData->renderCB) {
        if (privateData->lightingCB)
            privateData->lightingCB(atomic);
        RwMatrixTag* atomicLTM = RwFrameGetLTM(atomic->frame);
        const bool atomicLTMIsIdentity =
            (At<uint8>(atomicLTM, 0x0E) & 0x02) != 0;
        if (!atomicLTMIsIdentity)
            emu_glPushAndLoadMatrix(
                reinterpret_cast<float*>(atomicLTM));
        privateData->renderCB(resEntry, atomic, 1,
                              geometry->flags);
        if (!atomicLTMIsIdentity)
            emu_glPopMatrix();
    }
    if (_rwOpenGLLightingEnabled) {
        emu_glDisable(0xB50); // GL_LIGHTING (INFERENSI name)
        _rwOpenGLLightingEnabled = 0;
    }
    return 1;
}

// 0x2CB7C8
static RwBool openglAtomicAllInOnePipelineInit(
    RxPipelineNode* node) {
    if (!_rxOpenGLAllInOnePipelineInit(node))
        return 0;
    _rxOpenGLAllInOnePrivateData* privateData = PrivateData(node);
    privateData->instanceDLandVA = 0;
    privateData->instanceCB = &openglDefaultAtomicInstanceCB;
    privateData->reinstanceCB = &openglDefaultAtomicReinstanceCB;
    privateData->lightingCB =
        &_rxOpenGLDefaultAllInOneAtomicLightingCB;
    privateData->renderCB = &_rxOpenGLDefaultAllInOneRenderCB;
    return 1;
}

// 0x2CB820
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData* instanceData,
    const RpAtomic* atomic, const RpGeometry* geometry,
    RpGeometryFlag geomFlags, int32 numTexCoords,
    const RwBool reinstance, uint8* baseVertexMem,
    RwRGBA* vertexColor, RwRGBA* secondVertexColor) {
    const RpInterpolator* interp =
        &At<RpInterpolator>(atomic, 0x78);
    const int32 startMT = interp->startMorphTarget;
    const int32 endMT = interp->endMorphTarget;
    const uint32 numVertices = instanceData->numVertices;
    const uint32 stride = instanceData->vertexStride;
    const uint32 minVertexIdx = instanceData->minVertexIdx;
    uint32 offset;

    if (startMT == endMT) {
        if (!reinstance ||
            (geometry->lockedSinceLastInst & 0x02)) {
            if (numVertices)
                CopyVec3(baseVertexMem,
                         geometry->morphTarget[startMT].verts +
                             minVertexIdx,
                         numVertices, stride);
        }
        if (!(geomFlags & rpGEOMETRYNORMALS)) {
            offset = 12;
            goto colours;
        }
        offset = 24;
        if (reinstance &&
            !(geometry->lockedSinceLastInst & 0x04))
            goto colours;
        if (numVertices)
            CopyVec3(baseVertexMem + 12,
                     geometry->morphTarget[startMT].normals +
                         minVertexIdx,
                     numVertices, stride);
    } else {
        // Morph interpolation: reinstance/lock bits are not
        // consulted on this path (TERAMATI quirk).
        const float morphScale =
            interp->recipTime * interp->position;
        const RwV3d* vertex1 =
            geometry->morphTarget[startMT].verts + minVertexIdx;
        const RwV3d* vertex2 =
            geometry->morphTarget[endMT].verts + minVertexIdx;
        if (geomFlags & rpGEOMETRYNORMALS) {
            offset = 24;
            if (numVertices) {
                LerpVec3(baseVertexMem, vertex1, vertex2,
                         morphScale, numVertices, stride);
                LerpVec3(baseVertexMem + 12,
                         geometry->morphTarget[startMT].normals +
                             minVertexIdx,
                         geometry->morphTarget[endMT].normals +
                             minVertexIdx,
                         morphScale, numVertices, stride);
            }
        } else {
            offset = 12;
            if (numVertices)
                LerpVec3(baseVertexMem, vertex1, vertex2,
                         morphScale, numVertices, stride);
        }
    }

colours:
    if (!(geomFlags & rpGEOMETRYPRELIT)) {
        instanceData->vertexAlpha = 0;
        if (!numTexCoords)
            return;
        goto texCoords;
    }
    if (reinstance && !(geometry->lockedSinceLastInst & 0x08)) {
        instanceData->vertexAlpha = 0;
    } else {
        const RwRGBA* color = vertexColor
                                  ? vertexColor + minVertexIdx
                                  : geometry->preLitLum +
                                        minVertexIdx;
        const RwRGBA* color2 =
            secondVertexColor ? secondVertexColor + minVertexIdx
                              : nullptr;
        uint8* vertexData = baseVertexMem + offset;
        uint8 alpha = 0xFF;
        // The second-colour loop is also skipped when
        // color2 happens to be null (TERAMATI).
        if (color2) {
            for (uint32 i = 0; i < numVertices; i++) {
                std::memcpy(vertexData, color, 4);
                std::memcpy(vertexData + 4, color2, 4);
                alpha &= color->a;
                color++;
                color2++;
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
    }
    offset += secondVertexColor ? 8 : 4;
    if (!numTexCoords)
        return;

texCoords:
    if (reinstance && !(geometry->lockedSinceLastInst & 0xFF0))
        return;
    for (int32 idx = 0; idx < numTexCoords; idx++) {
        if (!reinstance ||
            (geometry->lockedSinceLastInst & (0x10 << idx))) {
            const RwTexCoords* texCoord =
                geometry->texCoords[idx] + minVertexIdx;
            uint8* vertexData = baseVertexMem + offset;
            if (RwHackNoCompressedTexCoords) {
                for (uint32 i = 0; i < numVertices; i++) {
                    std::memcpy(vertexData, texCoord, 8);
                    texCoord++;
                    vertexData += stride;
                }
            } else {
                for (uint32 i = 0; i < numVertices; i++) {
                    // fcvtzs fixed-point #9: trunc(coord*512)
                    At<int16>(vertexData, 0) =
                        static_cast<int16>(texCoord->u * 512.0f);
                    At<int16>(vertexData, 2) =
                        static_cast<int16>(texCoord->v * 512.0f);
                    texCoord++;
                    vertexData += stride;
                }
            }
        }
        offset += 8;
    }
}

// 0x2CBC2C
void _rxOpenGLDefaultAllInOneAtomicLightingCB(void* object) {
    const RpAtomic* atomic = static_cast<const RpAtomic*>(object);
    const RpGeometry* geometry = atomic->geometry;
    const RpGeometryFlag geomFlags =
        static_cast<RpGeometryFlag>(geometry->flags);
    RwBool lightingEnabled = 0;

    if ((geomFlags & rpGEOMETRYLIGHT) &&
        At<void*>(RwEngineInstance, 0x08)) {
        lightingEnabled =
            _rwOpenGLLightsGlobalLightsEnable(rpLIGHTATOMICS);
        const uint16 lightFrame =
            ++At<uint16>(RwEngineInstance, 0x12);
        const RwLLLink* endSector = &At<RwLLLink>(atomic, 0x90);
        for (const RwLLLink* curSector = endSector->next;
             curSector != endSector; curSector = curSector->next) {
            // RpTie: lWorldSectorInAtomic 0x18, worldSector
            // 0x28; RpWorldSector lightsInWorldSector 0x90.
            const void* sector = At<void*>(curSector, 0x10);
            const RwLLLink* endLight = &At<RwLLLink>(sector, 0x90);
            for (const RwLLLink* curLight = endLight->next;
                 curLight != endLight; curLight = curLight->next) {
                // RpLightTie light 0x10.
                const RpLight* light = At<RpLight*>(curLight, 0x10);
                if (!light)
                    continue;
                if (At<uint16>(light, 0x60) == lightFrame)
                    continue;
                if (!(At<uint8>(light, 0x02) & 0x01))
                    continue;
                At<uint16>(const_cast<RpLight*>(light), 0x60) =
                    lightFrame;
                const RwFrame* lightFramePtr =
                    At<RwFrame*>(light, 0x08);
                const RwMatrixTag* lightLTM = reinterpret_cast<
                    const RwMatrixTag*>(RwFrameGetLTM(
                    const_cast<RwFrame*>(lightFramePtr)));
                const RwV3d* lightPos = &At<RwV3d>(lightLTM, 0x30);
                const RwSphere* atomicWorldBSphere =
                    RpAtomicGetWorldBoundingSphere(
                        const_cast<RpAtomic*>(atomic));
                RwV3d lightToAtomicVector;
                lightToAtomicVector.x =
                    atomicWorldBSphere->center.x - lightPos->x;
                lightToAtomicVector.y =
                    atomicWorldBSphere->center.y - lightPos->y;
                lightToAtomicVector.z =
                    atomicWorldBSphere->center.z - lightPos->z;
                const float atomicLightRadius =
                    atomicWorldBSphere->radius +
                    At<float>(light, 0x28);
                const float lightToAtomicDistSq =
                    lightToAtomicVector.x *
                        lightToAtomicVector.x +
                    lightToAtomicVector.y *
                        lightToAtomicVector.y +
                    lightToAtomicVector.z *
                        lightToAtomicVector.z;
                if (lightToAtomicDistSq <
                    atomicLightRadius * atomicLightRadius)
                    lightingEnabled |=
                        _rwOpenGLLightsLocalLightEnable(light);
            }
        }
    }
    _rwOpenGLLightsEnable(lightingEnabled);
}

// 0x2CBD80. instanceDLandVA is ignored (TERAMATI).
static RwBool openglDefaultAtomicInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instanceData,
    const RwBool /*instanceDLandVA*/, const RwBool reinstance) {
    const RpAtomic* atomic = static_cast<const RpAtomic*>(object);
    const RpGeometry* geometry = atomic->geometry;
    const RpGeometryFlag geomFlags =
        static_cast<RpGeometryFlag>(geometry->flags);
    const int32 numTexCoords = geometry->numTexCoordSets;
    instanceData->vertexDesc = geometry->flags;

    if (reinstance &&
        !(geometry->lockedSinceLastInst & 0xFFF))
        return 1;

    if (geomFlags & rpGEOMETRYNATIVE) {
        instanceData->vertexBufferRef =
            reinterpret_cast<u_native>(geometry->vertexBuffer);
        return 1;
    }

    if (reinstance && instanceData->emuArrayRef)
        emu_ArraysDelete(instanceData->emuArrayRef);

    uint32 vertexDataSize;
    if (reinstance) {
        vertexDataSize = instanceData->vertexDataSize;
    } else {
        uint32 stride = (geomFlags & rpGEOMETRYNORMALS) ? 24 : 12;
        if (geomFlags & rpGEOMETRYPRELIT)
            stride += 4;
        stride += static_cast<uint32>(numTexCoords)
                  << (RwHackNoCompressedTexCoords ? 3 : 2);
        instanceData->vertexStride = stride;
        vertexDataSize = stride * instanceData->numVertices;
        instanceData->vertexDataSize = vertexDataSize;
    }

    // No null check, never freed here (TERAMATI quirks).
    uint8* baseVertexMem = static_cast<uint8*>(
        std::malloc(vertexDataSize));
    _rxOpenGLAllInOneAtomicInstanceVertexArray(
        instanceData, atomic, geometry, geomFlags, numTexCoords,
        reinstance, baseVertexMem, nullptr, nullptr);

    emu_ArraysReset();
    if (instanceData->indexData)
        emu_ArraysIndices(instanceData->indexData, 0x1403,
                          instanceData->numIndices);
    emu_ArraysVertex(baseVertexMem, instanceData->numVertices,
                     instanceData->vertexDataSize,
                     instanceData->vertexStride);
    // GL_FLOAT 0x1406, GL_UNSIGNED_BYTE 0x1401,
    // GL_UNSIGNED_SHORT 0x1403 (INFERENSI names).
    emu_ArraysVertexAttrib(0, 3, 0x1406, 0, 0);
    uint32 curOffset = 12;
    if (geomFlags & rpGEOMETRYNORMALS) {
        emu_ArraysVertexAttrib(2, 3, 0x1406, 0, 12);
        curOffset = 24;
    }
    if (geomFlags & rpGEOMETRYPRELIT) {
        emu_ArraysVertexAttrib(3, 4, 0x1401, 1,
                               static_cast<int32>(curOffset));
        curOffset += 4;
    }
    if (numTexCoords >= 1)
        emu_ArraysVertexAttrib(
            1, 2, RwHackNoCompressedTexCoords ? 0x1406 : 0x1403,
            0, static_cast<int32>(curOffset));
    instanceData->emuArrayRef =
        emu_ArraysStore(reinstance != 0, 1);
    return 1;
}

// 0x2CBF78
static RwBool openglDefaultAtomicReinstanceCB(
    void* object, RwResEntry* resEntry,
    const RpMeshHeader* meshHeader,
    const RwBool instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack instanceCB) {
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpGeometry* geometry = atomic->geometry;
    if (!geometry->lockedSinceLastInst)
        return 1;
    RxOpenGLMeshInstanceData* instanceData =
        reinterpret_cast<RxOpenGLMeshInstanceData*>(
            reinterpret_cast<char*>(resEntry) + 0x34);
    if (!_rxOpenGLReinstance(object, meshHeader, instanceData,
                             instanceDLandVA, instanceCB))
        return 0;
    geometry->lockedSinceLastInst = 0;
    return 1;
}
