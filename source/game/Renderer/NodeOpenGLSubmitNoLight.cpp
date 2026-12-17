#include "NodeOpenGLSubmitNoLight.h"

// NodeOpenGLSubmitNoLight.cpp — see the header for layouts,
// quirks and labels. Status: reversed, NOT verified.

// 0x89A780 / 0x89A788 (TERAMATI); see the header.
static rwIm3DPool* openGLImmPool;
static uint32 openGLPrimConvTbl[7];

namespace {

void EmitVertex(const RxObjSpace3DVertex& vertex,
                bool texCoords) {
    emu_glColor4ubv(
        reinterpret_cast<const uint8*>(&vertex.colour));
    if (texCoords)
        emu_glTexCoord2fv(&vertex.u);
    emu_glVertex3fv(reinterpret_cast<const float*>(&vertex.pos));
}

} // namespace

// 0x276B00
RxNodeDefinition* RxNodeDefinitionGetOpenGLImmInstance() {
    static char openglImmInstance_csl[22] =
        "OpenGLImmInstance.csl";
    static RxNodeDefinition nodeOpenGLImmInstanceCSL = {
        openglImmInstance_csl,
        {&openGLImmInstanceNode, nullptr, nullptr, nullptr,
         nullptr, nullptr, nullptr},
        {},
        0,
        rxNODEDEFCONST,
        0,
        0,
    };
    return &nodeOpenGLImmInstanceCSL;
}

// 0x276B0C. self is ignored (TERAMATI).
static RwBool openGLImmInstanceNode(
    RxPipelineNode* /*self*/,
    const RxPipelineNodeParam* params) {
    openGLImmPool =
        static_cast<rwIm3DPool*>(params->dataParam);
    return 1;
}

// 0x276B20
RxNodeDefinition* RxNodeDefinitionGetOpenGLSubmitNoLight() {
    static char openglSubmitNoLight_csl[24] =
        "OpenGLSubmitNoLight.csl";
    static RxNodeDefinition nodeOpenGLSubmitNoLight = {
        openglSubmitNoLight_csl,
        {&openGLSubmitNoLightNode,
         &openGLSubmitNoLightNodeInit, nullptr, nullptr,
         nullptr, nullptr, nullptr},
        {},
        0,
        rxNODEDEFCONST,
        0,
        0,
    };
    return &nodeOpenGLSubmitNoLight;
}

// 0x276B2C. self/params are ignored; the pool comes from
// openGLImmPool (TERAMATI). Always returns TRUE.
static RwBool openGLSubmitNoLightNode(
    RxPipelineNode* /*self*/,
    const RxPipelineNodeParam* /*params*/) {
    rwIm3DPool* pool = openGLImmPool;
    const RxObjSpace3DVertex* vertices =
        static_cast<const RxObjSpace3DVertex*>(pool->elements);
    emu_glMatrixMode(0x1700); // GL_MODELVIEW (INFERENSI name)

    RwMatrixTag* ltm = pool->stash.ltm;
    const bool pushLtm =
        ltm && !(ltm->flags & 0x20000); // identity bit
    if (pushLtm)
        emu_glPushAndLoadMatrix(
            reinterpret_cast<float*>(ltm));

    const uint16* indices = pool->stash.indices;
    // Unchecked table index, before primType is validated
    // (TERAMATI quirk).
    emu_glBegin(openGLPrimConvTbl[pool->stash.primType]);
    const bool texCoords = pool->stash.flags & 0x01;

    if (indices) {
        const uint32 numIndices = pool->stash.numIndices;
        switch (pool->stash.primType) {
        case rwPRIMTYPELINELIST:
            for (uint16 i =
                     static_cast<uint16>(numIndices >> 1);
                 i; i--, indices += 2) {
                EmitVertex(vertices[indices[0]], texCoords);
                EmitVertex(vertices[indices[1]], texCoords);
            }
            break;
        case rwPRIMTYPETRILIST:
            for (uint16 i =
                     static_cast<uint16>(numIndices / 3);
                 i; i--, indices += 3) {
                EmitVertex(vertices[indices[0]], texCoords);
                EmitVertex(vertices[indices[1]], texCoords);
                EmitVertex(vertices[indices[2]], texCoords);
            }
            break;
        case rwPRIMTYPEPOLYLINE:
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
            for (uint16 i = static_cast<uint16>(numIndices);
                 i; i--, indices++)
                EmitVertex(vertices[indices[0]], texCoords);
            break;
        default: {
            RwError error = {0, _rwerror(0x25)};
            RwErrorSet(&error);
            break;
        }
        }
    } else {
        const uint16 numElements = pool->numElements;
        switch (pool->stash.primType) {
        case rwPRIMTYPELINELIST:
            for (uint16 i = numElements >> 1; i;
                 i--, vertices += 2) {
                EmitVertex(vertices[0], texCoords);
                EmitVertex(vertices[1], texCoords);
            }
            break;
        case rwPRIMTYPETRILIST:
            for (uint16 i = numElements / 3; i;
                 i--, vertices += 3) {
                EmitVertex(vertices[0], texCoords);
                EmitVertex(vertices[1], texCoords);
                EmitVertex(vertices[2], texCoords);
            }
            break;
        case rwPRIMTYPEPOLYLINE:
        case rwPRIMTYPETRISTRIP:
        case rwPRIMTYPETRIFAN:
            for (uint16 i = numElements; i; i--, vertices++)
                EmitVertex(vertices[0], texCoords);
            break;
        default: {
            RwError error = {0, _rwerror(0x25)};
            RwErrorSet(&error);
            break;
        }
        }
    }

    emu_glEnd();
    if (pushLtm)
        emu_glPopMatrix();
    return 1;
}

// 0x27703C. nodeDef is ignored (TERAMATI).
static RwBool openGLSubmitNoLightNodeInit(
    RxNodeDefinition* /*nodeDef*/) {
    openGLPrimConvTbl[0] = 0;
    openGLPrimConvTbl[1] = 1;
    openGLPrimConvTbl[2] = 3;
    openGLPrimConvTbl[3] = 4;
    openGLPrimConvTbl[4] = 5;
    openGLPrimConvTbl[5] = 6;
    openGLPrimConvTbl[6] = 0;
    return 1;
}
