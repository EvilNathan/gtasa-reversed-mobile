#pragma once

#include "OpenGLPipe.h"  // RwResEntry / RxOpenGLResEntryHeader /
                         // _rxOpenGLAllInOnePrivateData / callback
                         // types / _rxOpenGLInstance /
                         // _rxOpenGLReinstance (canonical)
#include "RpPipeWorld.h" // RpGeometryFlag (canonical values)
#include "RwClump.h"     // RpInterpolator / RpAtomicGetWorld-
                         // BoundingSphere; RpAtomic/RpGeometry
                         // layouts via ClothesBuilder.h

// NodeOpenGLAtomicAllInOne — original RWMBR/SDK/world/pipe/p2/
// mbr/nodeOpenGLAtomicAllInOne.cpp. All 7 ledger symbols of
// that TU (0x2CB5D4..0x2CBFB8) reimplemented in
// NodeOpenGLAtomicAllInOne.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layouts reached by byte offset (TERAMATI; canonical
// definitions live in headers that cannot be included next
// to OpenGLPipe.h — P2Core.h and RwWorldObj.h redefine
// RwLLLink/RwLinkList):
// - RxNodeDefinition (p2core.h, size 0x78, P2Core.h): name
//   0x00, nodeMethods.nodeBody 0x08, nodeInit 0x10, nodeTerm
//   0x18, pipelineNodeInit 0x20, pipelineNodeTerm 0x28,
//   pipelineNodeConfig 0x30, configMsgHandler 0x38, io 0x40,
//   pipelineNodePrivateDataSize 0x68, editable 0x6C,
//   InputPipesCnt 0x70. The static definition
//   nodeOpenGLAtomicAllInOneCSL (0x85BFE0, .data) holds only
//   name="OpenGLAtomicAllInOne.csl" (0x85BFC0, RwChar[25]),
//   nodeBody=_rxOpenGLDefaultAtomicAllInOneNode,
//   pipelineNodeInit=openglAtomicAllInOnePipelineInit,
//   pipelineNodeTerm=_rxOpenGLAllInOnePipelineTerm and
//   pipelineNodePrivateDataSize=0x28; every other field is
//   zero (TERAMATI .data + relocations).
// - RxPipelineNode privateData at 0x28 (size 0x50, P2Core.h);
//   RxPipelineNodeParam dataParam at 0x00 (size 0x10).
// - RpAtomic (size 0xA8): frame 0x08 and geometry 0x30 are
//   pinned by ClothesBuilder.h; repEntry 0x28, interpolator
//   0x78 (RpInterpolator, RwClump.h), llWorldSectorsInAtomic
//   0x90 are offset-reached. RpTie lWorldSectorInAtomic
//   0x18 / worldSector 0x28; RpWorldSector
//   lightsInWorldSector 0x90; RpLightTie light 0x10;
//   RpLight object.flags byte 0x02, radius 0x28, lightFrame
//   0x60 (RwWorldObj.h layouts).
// - RwGlobals (RwDevice.h): curWorld 0x08, lightFrame 0x12;
//   rwResources usedEntries at RwEngineInstance +
//   resourcesModule.globalsOffset + 0x40 (RwResource.h).
// - RwMatrixTag flags byte 0x0E (bit 1 = identity,
//   INFERENSI name), pos 0x30.
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - The node body returns TRUE early (numVertices < 1 or
//   numMeshes == 0) without disabling GL lighting, and
//   returns FALSE on reinstance/instance failure also
//   without disabling it; only the render path clears
//   _rwOpenGLLightingEnabled (emu_glDisable(0xB50)).
// - A serial-matching resEntry is moved to the head of
//   usedEntries only when link.next is non-null.
// - Vertex instancing: the morph-interpolation path ignores
//   reinstance/lockedSinceLastInst entirely; the static
//   path copies positions only when !reinstance or lock
//   bit 1, normals only when !reinstance or lock bit 2,
//   colours only when !reinstance or lock bit 3 (else
//   vertexAlpha is forced 0), texcoords only when
//   !reinstance or any of lock bits 0xFF0 (per-set bit
//   0x10<<idx). vertexAlpha comes from the first colour
//   array's alpha only, never the second. Compressed
//   texcoords are (int16)(coord * 512) truncating.
// - InstanceCB ignores instanceDLandVA, stores geomFlags
//   into vertexDesc before the reinstance early-out,
//   mallocs without a null check and never frees the
//   buffer, registers only texcoord set 0 as an attribute
//   however many sets were instanced, and the native path
//   (rpGEOMETRYNATIVE) only copies geometry->vertexBuffer.
// - LightingCB increments RwGlobals.lightFrame (uint16
//   wrap) before walking sector light ties, marks each
//   candidate light's lightFrame even when out of range,
//   and tail-calls _rwOpenGLLightsEnable on every path.
// - ReinstanceCB passes resEntry + 0x34 (first instance)
//   and its own instanceDLandVA/instanceCB arguments
//   through unchanged; lockedSinceLastInst is cleared
//   only on success.
//
// CONFLICTS / DEDUPE for the coordinator: RpLightFlag is
// defined here because OpenGLLights.h (its other definition)
// cannot be included next to OpenGLPipe.h; RwResources-
// FreeResEntry is void in OpenGLPipe.h where DWARF says
// RwBool (same mangling). EffectPipesMBR.cpp already
// declares RxNodeDefinitionGetOpenGLAtomicAllInOne
// compatibly.
//
// BELUM TERBUKTI: the source spelling of the inlined
// usedEntries move and of the RwGlobals/RwMatrixTag field
// names (offsets TERAMATI, names INFERENSI from RwDevice.h).

struct RxNodeDefinition; // p2core.h, size 0x78 (P2Core.h)
struct RxPipelineNode;   // p2core.h, size 0x50 (P2Core.h)
struct RxPipelineNodeParam; // p2core.h, size 0x10 (P2Core.h)
struct RpLight;          // balight.h, size 0x68 (RwWorldObj.h)
struct RwMatrixTag;      // bamatrix.h, size 0x40

// balight.h (values INFERENSI, see OpenGLLights.h; only the
// rpLIGHTATOMICS argument 1 is TERAMATI here).
enum RpLightFlag : int32 {
    rpNALIGHTFLAG = 0,
    rpLIGHTATOMICS = 1,
    rpLIGHTWORLD = 2,
    rpLIGHTFLAGFORCEENUMSIZEINT = 2147483647,
};

// Externals (TERAMATI addresses/types; defined elsewhere).
extern uint8 RwHackNoCompressedTexCoords; // 0x85C058
// resourcesModule.globalsOffset (RwModuleInfo at 0x89A8D0,
// RwResource.h; reached by asm label like meshModule).
extern "C" int32 resourcesModuleGlobalsOffset
    asm("resourcesModule");

RwMatrixTag* RwFrameGetLTM(RwFrame* frame); // 0x26FE10
void emu_glPushAndLoadMatrix(float* m);     // 0x24D960
void emu_glPopMatrix();                     // 0x24DA00
void emu_ArraysReset();                     // 0x25022C
void emu_ArraysIndices(void* indices, uint32 type,
                       uint32 count);       // 0x250240
void emu_ArraysVertex(void* vertices, uint32 numVertices,
                      uint32 vertexDataSize,
                      uint32 vertexStride); // 0x250288
void emu_ArraysVertexAttrib(uint32 index, int32 size,
                            uint32 type, uint8 normalized,
                            int32 offset);  // 0x2502BC
unsigned long long emu_ArraysStore(uint8 skipGPU,
                                   uint8 shareVertex); // 0x250324
void _rwOpenGLLightsEnable(int32 enable);   // 0x2CC850
RwBool _rwOpenGLLightsGlobalLightsEnable(
    RpLightFlag flags);                     // 0x2CC8D8
RwBool _rwOpenGLLightsLocalLightEnable(
    const RpLight* light);                  // 0x2CCC48

// ---- the 7 nodeOpenGLAtomicAllInOne.cpp functions -----------
// Parameter names TERAMATI (DWARF).

RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne();
    // 0x2CB5D4, decl line 78
RwBool _rxOpenGLDefaultAtomicAllInOneNode(
    RxPipelineNode* self,
    const RxPipelineNodeParam* params);     // 0x2CB5E0, line 576
static RwBool openglAtomicAllInOnePipelineInit(
    RxPipelineNode* node);                  // 0x2CB7C8, line 759
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData* instanceData,
    const RpAtomic* atomic, const RpGeometry* geometry,
    RpGeometryFlag geomFlags, int32 numTexCoords,
    const RwBool reinstance, uint8* baseVertexMem,
    RwRGBA* vertexColor,
    RwRGBA* secondVertexColor);             // 0x2CB820, line 129
void _rxOpenGLDefaultAllInOneAtomicLightingCB(void* object);
    // 0x2CBC2C, line 426
static RwBool openglDefaultAtomicInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instanceData,
    const RwBool instanceDLandVA,
    const RwBool reinstance);               // 0x2CBD80, line 807
static RwBool openglDefaultAtomicReinstanceCB(
    void* object, RwResEntry* resEntry,
    const RpMeshHeader* meshHeader,
    const RwBool instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack instanceCB);
    // 0x2CBF78, line 949
