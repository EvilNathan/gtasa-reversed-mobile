// OpenGLPipe — see OpenGLPipe.h. Reimplemented from the arm64
// disassembly at 0x2CD0F0..0x2CDB44 of the locked target.
// Status: reversed, NOT verified on device.

#include "OpenGLPipe.h"

#include <cstdint>

// Globals owned by this TU (TERAMATI addresses in the header).
GLenum _rwOpenGLPrimConvTbl[7]; // 0x89B320, filled by PipelineInit
bool skipBlendRender;           // 0x89B350
bool skipNonblendRender;        // 0x89B351
static RwUInt32 openglAllInOneInitRefCount; // 0x89B354

namespace {

// Engine memory functions reached through RwEngineInstance
// (TERAMATI offsets +0x248/+0x250, INFERENSI names malloc/free).
void* EngineMalloc(std::size_t size) {
    using Fn = void* (*)(std::size_t);
    return reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance))[0x248 / 8](size);
}
void EngineFree(void* ptr) {
    using Fn = void (*)(void*);
    reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance))[0x250 / 8](ptr);
}

RxOpenGLResEntryHeader* ResEntryHeader(RwResEntry* resEntry) {
    return reinterpret_cast<RxOpenGLResEntryHeader*>(
        reinterpret_cast<char*>(resEntry) + sizeof(RwResEntry));
}
RxOpenGLMeshInstanceData* Instances(RwResEntry* resEntry) {
    return reinterpret_cast<RxOpenGLMeshInstanceData*>(
        reinterpret_cast<char*>(ResEntryHeader(resEntry)) +
        sizeof(RxOpenGLResEntryHeader));
}
_rxOpenGLAllInOnePrivateData* PrivateData(RxPipelineNode* node) {
    // RxPipelineNode::privateData at 0x28 (P2Core.h layout).
    return *reinterpret_cast<_rxOpenGLAllInOnePrivateData**>(
        reinterpret_cast<char*>(node) + 0x28);
}

} // namespace

// 0x2CD4B0: static, passed to RwResourcesAllocateResEntry.
// Frees each mesh's emu array and index data; emuArrayRef is
// not cleared, indexData is (TERAMATI).
static void openglResEntryDestructor(RwResEntry* resEntry) {
    RwUInt16 numMeshes = ResEntryHeader(resEntry)->numMeshes;
    if (!numMeshes)
        return;
    RxOpenGLMeshInstanceData* inst = Instances(resEntry);
    for (;;) {
        if (inst->emuArrayRef)
            emu_ArraysDelete(inst->emuArrayRef);
        if (inst->indexData) {
            EngineFree(inst->indexData);
            inst->indexData = nullptr;
        }
        inst++;
        if (!--numMeshes)
            break;
    }
}

// 0x2CD0F0
RwResEntry* _rxOpenGLInstance(void* object, void* owner,
                              RwResEntry** resEntryPtr,
                              RpMeshHeader* meshHeader,
                              RwBool instanceDLandVA,
                              RxOpenGLAllInOneInstanceCallBack instanceCB) {
    // orr, not add (TERAMATI quirk; equal only because the
    // instance size 0x58 is 8-aligned).
    const RwUInt32 size =
        (meshHeader->numMeshes *
         static_cast<RwUInt32>(sizeof(RxOpenGLMeshInstanceData))) |
        static_cast<RwUInt32>(sizeof(RxOpenGLResEntryHeader));
    RwResEntry* resEntry = RwResourcesAllocateResEntry(
        owner, resEntryPtr, static_cast<RwInt32>(size),
        openglResEntryDestructor);
    if (!resEntry)
        return nullptr;

    RxOpenGLResEntryHeader* header = ResEntryHeader(resEntry);
    header->serialNumber = meshHeader->serialNum;
    header->numMeshes = meshHeader->numMeshes;
    if (!meshHeader->numMeshes)
        return resEntry;

    RxOpenGLMeshInstanceData* inst = Instances(resEntry);
    const RpMesh* mesh =
        reinterpret_cast<const RpMesh*>(meshHeader + 1);
    RwUInt32 runningVertexCount = 0;
    RwUInt16 remaining = meshHeader->numMeshes;
    for (;;) {
        // primType conversion index from the mesh globals
        // (offset expression TERAMATI, field BELUM TERBUKTI).
        const RwUInt8 convIndex = static_cast<const RwUInt8*>(
            RwEngineInstance)[meshModuleGlobalsOffset +
                              static_cast<RwUInt8>(meshHeader->flags) +
                              0x10];
        inst->primType = _rwOpenGLPrimConvTbl[convIndex];
        inst->vertexDesc = 0;
        inst->vertexStride = 0;
        inst->numVertices = 0;
        inst->vertexDataSize = 0;
        inst->emuArrayRef = 0;
        inst->minVertexIdx = 0;
        inst->vertexBufferRef = 0;
        inst->indexBufferRef = 0;
        inst->indexOffset = 0;
        inst->numIndices = 0;
        inst->indexData = nullptr;
        inst->material = mesh->material;
        inst->vertexAlpha = 0;

        if (meshHeader->flags & 0x100) {
            // Non-indexed path: vertices are the running range.
            inst->numIndices = 0;
            inst->indexData = nullptr;
            inst->minVertexIdx = runningVertexCount;
            inst->numVertices = mesh->numIndices;
            runningVertexCount += mesh->numIndices;
        } else if (!mesh->indices) {
            // Pre-instanced index buffer on the mesh header.
            inst->numIndices = mesh->numIndices;
            inst->indexData = nullptr;
            inst->indexBufferRef =
                reinterpret_cast<u_native>(meshHeader->indexBuffer);
            inst->numVertices = 0;
            inst->indexOffset = mesh->indexOffset;
        } else {
            inst->numIndices = mesh->numIndices;
            _rxOpenGLMeshGetNumVerticesAndMinIndex(
                mesh->indices, mesh->numIndices, &inst->numVertices,
                &inst->minVertexIdx);
            // Not null-checked (TERAMATI quirk).
            inst->indexData = static_cast<RwUInt16*>(
                EngineMalloc(mesh->numIndices * sizeof(RwUInt16)));
            for (RwUInt32 i = 0; i < mesh->numIndices; i++)
                inst->indexData[i] = static_cast<RwUInt16>(
                    mesh->indices[i] - inst->minVertexIdx);
        }

        if (instanceCB &&
            !instanceCB(object, inst, instanceDLandVA, 0)) {
            RwResourcesFreeResEntry(resEntry);
            return nullptr;
        }
        mesh++;
        inst++;
        if (!--remaining)
            break;
    }
    return resEntry;
}

// 0x2CD518
void _rxOpenGLMeshGetNumVerticesAndMinIndex(RwUInt16* indices,
                                            RwUInt32 numIndices,
                                            RwUInt32* numVertices,
                                            RwUInt32* minIndex) {
    *numVertices = 0;
    if (minIndex)
        *minIndex = 0;
    if (!numIndices)
        return;
    RwUInt32 min = 0xFFFFFFFF;
    RwUInt32 max = 0;
    for (RwUInt32 i = 0; i < numIndices; i++) {
        if (indices[i] < min)
            min = indices[i];
        if (indices[i] > max)
            max = indices[i];
    }
    if (minIndex) {
        *numVertices = 1 - min + max;
        *minIndex = min;
    } else {
        *numVertices = max + 1;
    }
}

// 0x2CD6A8
void _rpSkipBlendRender(bool skip) { skipBlendRender = skip; }

// 0x2CD6BC: argument ignored, always clears (TERAMATI quirk).
void _rpSkipNonblendRender(bool) { skipNonblendRender = false; }

// 0x2CD6CC
RwBool _rxOpenGLReinstance(void* object,
                           const RpMeshHeader* meshHeader,
                           RxOpenGLMeshInstanceData* instancedMesh,
                           RwBool instanceDLandVA,
                           RxOpenGLAllInOneInstanceCallBack instanceCB) {
    if (!instanceCB)
        return 1;
    RwUInt16 remaining = meshHeader->numMeshes;
    if (!remaining)
        return 1;
    for (;;) {
        if (!instanceCB(object, instancedMesh, instanceDLandVA, 1))
            return 0;
        instancedMesh++;
        if (!--remaining)
            break;
    }
    return 1;
}

// 0x2CD73C. object/type are ignored (TERAMATI).
void _rxOpenGLDefaultAllInOneRenderCB(RwResEntry* resEntry, void*,
                                      RwUInt8, RwUInt32 flags) {
    RwUInt16 numMeshes = ResEntryHeader(resEntry)->numMeshes;
    if (!numMeshes)
        return;
    RxOpenGLMeshInstanceData* inst = Instances(resEntry);
    const RwUInt32 alphaModulate = flags & 0x84;
    RwBool modulate = 0; // set before every read (TERAMATI)
    for (;;) {
        RpMaterial* material = inst->material;
        if (!material)
            return; // whole function, not just this mesh
        const RwUInt8 alpha = material->color.a;
        const RwBool vertexAlpha = inst->vertexAlpha;
        numMeshes--;

        if (!vertexAlpha && alpha == 0xFF) {
            modulate = 0;
        } else if (alpha == 0) {
            inst++;
            if (numMeshes)
                continue;
            return;
        } else {
            emu_EnableAlphaModulate(alpha / 255.0f);
            modulate = 1;
        }
        _rwOpenGLSetRenderState(
            static_cast<RwRenderState>(12),
            reinterpret_cast<void*>(
                static_cast<std::uintptr_t>(modulate)));

        bool textured = false;
        if (_rwOpenGLLightingEnabled) {
            _rwOpenGLLightsSetMaterialProperties(material, flags);
            textured = alphaModulate != 0;
        } else {
            if (_rwOpenGLColorMaterialEnabled) {
                emu_glDisable(0x0B57); // GL_COLOR_MATERIAL
                _rwOpenGLColorMaterialEnabled = 0;
            }
            if (!(flags & 8))
                emu_glColor4fv(_rwOpenGLOpaqueBlack);
            textured = alphaModulate != 0;
        }

        if (textured && material->texture) {
            RwTexture* texture = material->texture;
            RwRaster* raster = texture->raster;
            if (raster->privateFlags & 1) {
                // Skip the draw entirely (TERAMATI).
                inst++;
                if (modulate)
                    emu_DisableAlphaModulate();
                if (numMeshes)
                    continue;
                return;
            }
            _rwOpenGLSetRenderStateNoExtras(
                static_cast<RwRenderState>(1), raster);
            _rwOpenGLSetRenderState(
                static_cast<RwRenderState>(9),
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                    static_cast<RwUInt8>(texture->filterAddressing))));
        } else {
            _rwOpenGLSetRenderState(static_cast<RwRenderState>(1),
                                    nullptr);
        }

        const bool skipBlend = skipBlendRender;
        const bool blendEnabled = emu_InternalBlendEnabled;
        const bool skipDraw =
            (skipBlend && blendEnabled) ||
            (!blendEnabled && skipNonblendRender);
        if (!skipDraw) {
            if (!inst->vertexBufferRef) {
                emu_ArraysDrawStored(inst->emuArrayRef,
                                     inst->primType);
            } else if (!inst->indexBufferRef) {
                emu_ArraysDrawStored(inst->vertexBufferRef,
                                     inst->primType);
            } else {
                emu_ArraysDrawStoredSeparate(
                    inst->indexBufferRef, inst->vertexBufferRef,
                    inst->primType, inst->indexOffset,
                    inst->numIndices);
            }
        }
        inst++;
        if (modulate)
            emu_DisableAlphaModulate();
        if (!numMeshes)
            return;
    }
}

// 0x2CD92C. node is ignored (TERAMATI).
RwBool _rxOpenGLAllInOnePipelineInit(RxPipelineNode*) {
    if (!openglAllInOneInitRefCount) {
        // GL_POINTS, GL_LINES, GL_LINE_STRIP, GL_TRIANGLES,
        // GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN, 0 (values
        // TERAMATI batch65 snapx g0@16 orig=05/rev=00 untuk
        // indeks 4; sama seperti openGLPrimConvTbl
        // NodeOpenGLSubmitNoLight).
        _rwOpenGLPrimConvTbl[0] = 0;
        _rwOpenGLPrimConvTbl[1] = 1;
        _rwOpenGLPrimConvTbl[2] = 3;
        _rwOpenGLPrimConvTbl[3] = 4;
        _rwOpenGLPrimConvTbl[4] = 5;
        _rwOpenGLPrimConvTbl[5] = 6;
        _rwOpenGLPrimConvTbl[6] = 0;
        _rwOpenGLVertexArrayEnabled =
            (emu_glIsEnabled(0x8074) & 0xFF) != 0; // GL_VERTEX_ARRAY
        _rwOpenGLNormalArrayEnabled =
            (emu_glIsEnabled(0x8075) & 0xFF) != 0; // GL_NORMAL_ARRAY
        _rwOpenGLColorArrayEnabled =
            (emu_glIsEnabled(0x8076) & 0xFF) != 0; // GL_COLOR_ARRAY
        _rwOpenGLTexCoordArrayEnabled =
            static_cast<RwBool*>(EngineMalloc(0x20));
        _rwOpenGLSetActiveTextureUnit(0);
        _rwOpenGLTexCoordArrayEnabled[0] =
            (emu_glIsEnabled(0x8078) & 0xFF) != 0; // GL_TEXTURE_COORD_ARRAY
        _rwOpenGLSetActiveTextureUnit(0);
    }
    openglAllInOneInitRefCount++;
    return 1;
}

// 0x2CDA24. node is ignored (TERAMATI).
void _rxOpenGLAllInOnePipelineTerm(RxPipelineNode*) {
    if (--openglAllInOneInitRefCount)
        return;
    if (_rwOpenGLColorMaterialEnabled) {
        emu_glDisable(0x0B57); // GL_COLOR_MATERIAL
        _rwOpenGLColorMaterialEnabled = 0;
    }
    if (_rwOpenGLLightingEnabled) {
        emu_glDisable(0x0B50); // GL_LIGHTING
        _rwOpenGLLightingEnabled = 0;
    }
    // No null check on the array pointer (TERAMATI quirk).
    if (_rwOpenGLTexCoordArrayEnabled[0])
        _rwOpenGLSetActiveTextureUnit(0);
    _rwOpenGLSetActiveTextureUnit(0);
    EngineFree(_rwOpenGLTexCoordArrayEnabled);
    _rwOpenGLTexCoordArrayEnabled = nullptr;
}

// 0x2CDACC..0x2CDB44: privateData accessors (TERAMATI offsets).
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneInstanceCallBack instanceCB) {
    PrivateData(node)->instanceCB = instanceCB;
}
RxOpenGLAllInOneInstanceCallBack RxOpenGLAllInOneGetInstanceCallBack(
    RxPipelineNode* node) {
    return PrivateData(node)->instanceCB;
}
void RxOpenGLAllInOneSetReinstanceCallBack(
    RxPipelineNode* node,
    RxOpenGLAllInOneReinstanceCallBack reinstanceCB) {
    PrivateData(node)->reinstanceCB = reinstanceCB;
}
RxOpenGLAllInOneReinstanceCallBack
RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode* node) {
    return PrivateData(node)->reinstanceCB;
}
void RxOpenGLAllInOneSetLightingCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneLightingCallBack lightingCB) {
    PrivateData(node)->lightingCB = lightingCB;
}
RxOpenGLAllInOneLightingCallBack RxOpenGLAllInOneGetLightingCallBack(
    RxPipelineNode* node) {
    return PrivateData(node)->lightingCB;
}
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneRenderCallBack renderCB) {
    PrivateData(node)->renderCB = renderCB;
}
RxOpenGLAllInOneRenderCallBack RxOpenGLAllInOneGetRenderCallBack(
    RxPipelineNode* node) {
    return PrivateData(node)->renderCB;
}
void RxOpenGLAllInOneSetInstanceDLandVA(RxPipelineNode* node,
                                        RwBool instanceDLandVA) {
    PrivateData(node)->instanceDLandVA = instanceDLandVA;
}
RwBool RxOpenGLAllInOneGetInstanceDLandVA(RxPipelineNode* node) {
    return PrivateData(node)->instanceDLandVA;
}
