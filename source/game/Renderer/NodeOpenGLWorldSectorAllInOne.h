#pragma once

#include "OpenGLPipe.h"  // RwResEntry / RxOpenGLResEntryHeader /
                         // _rxOpenGLAllInOnePrivateData / callback
                         // types / _rxOpenGLInstance (canonical)
#include "RpPipeWorld.h" // RpGeometryFlag values; the world
                         // flags word uses the same bit positions
                         // (bits TERAMATI, names INFERENSI)

// NodeOpenGLWorldSectorAllInOne — original RWMBR/SDK/world/
// pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp. All 5 ledger
// symbols of that TU (0x2CBFB8..0x2CC584) reimplemented in
// NodeOpenGLWorldSectorAllInOne.cpp from the arm64
// disassembly / DWARF of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd
// 661da4edc6af11, verified before starting). Status: reversed,
// NOT verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layouts reached by byte offset (TERAMATI; canonical
// definitions live in headers that cannot be included next
// to OpenGLPipe.h — RwWorldObj.h/P2Core.h redefine RwLLLink):
// - RxNodeDefinition (p2core.h, size 0x78, P2Core.h): name
//   0x00, nodeMethods.nodeBody 0x08, nodeInit 0x10, nodeTerm
//   0x18, pipelineNodeInit 0x20, pipelineNodeTerm 0x28,
//   pipelineNodeConfig 0x30, configMsgHandler 0x38, io 0x40,
//   pipelineNodePrivateDataSize 0x68, editable 0x6C,
//   InputPipesCnt 0x70. The static definition
//   nodeOpenGLWorldSectorAllInOneCSL (0x85C080, .data) holds
//   only name="OpenGLWorldSectorAllInOne.csl" (0x85C060,
//   RwChar[30]), nodeBody=openglWorldSectorAllInOneNode,
//   pipelineNodeInit=openglWorldSectorAllInOnePipelineInit,
//   pipelineNodeTerm=_rxOpenGLAllInOnePipelineTerm and
//   pipelineNodePrivateDataSize=0x28; every other field is
//   zero (TERAMATI .data + relocations).
// - RxPipelineNode privateData at 0x28 (size 0x50, P2Core.h);
//   RxPipelineNodeParam dataParam at 0x00 (size 0x10).
// - RpWorldSector (basector.h, size 0xE8, RwWorldObj.h):
//   vertices 0x10, normals 0x18 (packed int8[4] per vertex,
//   TERAMATI from InstanceCB), texCoords[8] 0x20, preLitLum
//   0x60, repEntry 0x68, lightsInWorldSector 0x90, mesh 0xD0,
//   numVertices 0xE2. RpMeshHeader numMeshes 0x04 / serialNum
//   0x06 (RwGeometry.h). RpMaterial color word at 0x08.
//   RpLightTie light at 0x10; RpLight object.flags byte 0x02.
// - RwGlobals (RwDevice.h): curWorld 0x08, lightFrame 0x12;
//   RpWorld flags 0x10 (RwWorldObj.h); rwResources
//   usedEntries at RwEngineInstance +
//   resourcesModule.globalsOffset + 0x40 (RwResource.h).
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - The node body never calls reinstanceCB (PipelineInit
//   leaves it null), returns TRUE early (numVertices == 0 or
//   numMeshes == 0) and FALSE on instance failure, in both
//   cases without touching GL state; on the render path it
//   disables GL_NORMALIZE (0xBA1) before renderCB and
//   GL_LIGHTING (0xB50) after it, whether or not renderCB
//   is set. renderCB gets type 0xFF and the curWorld flags.
// - A serial-matching resEntry is moved to the head of
//   usedEntries only when link.next is non-null.
// - PipelineInit sets instanceDLandVA = 1 (the atomic node
//   uses 0) and reinstanceCB = null.
// - InstanceCB ignores both int arguments, registers the
//   vertex attributes (colour as GL_FLOAT size 4 normalized,
//   unlike the atomic node's GL_UNSIGNED_BYTE) before
//   malloc'ing without a null check and never frees the
//   buffer, always stores with emu_ArraysStore(0, 1), and
//   derives numTexCoords from the world flags (TEXTURED2
//   bit => 2, else TEXTURED bit => 1, else 0) with plain
//   float texcoords (no compression hack). Normals are
//   int8 * 0.0078125f (1/128). Prelit colours are modulated
//   by material colour only when the MODULATE bit is set
//   and the colour word != 0xFFFFFFFF, with the asymmetric
//   packing out = [prod1&0xFF, prod0&0xFF, prod2>>8,
//   prod3>>8] (prod_i = src[i] * (mat[i] + 1)); vertexAlpha
//   tracks the original (unmodulated) alpha. Without PRELIT
//   vertexAlpha is forced 0.
// - LightingCB gates on the curWorld flags LIGHT bit,
//   increments RwGlobals.lightFrame (uint16 wrap) but never
//   compares or stamps it, enables every sector light whose
//   flags byte has bit 1 (no distance check), and tail-calls
//   _rwOpenGLLightsEnable on every path.
//
// CONFLICTS / DEDUPE for the coordinator: RpLightFlag is
// defined here because OpenGLLights.h (its other definition)
// cannot be included next to OpenGLPipe.h (same as
// NodeOpenGLAtomicAllInOne.h — including both headers in one
// TU would clash). RwResourcesFreeResEntry is void in
// OpenGLPipe.h where DWARF says RwBool (same mangling).
// EffectPipesMBR.cpp and WorldPipe.cpp already declare
// RxNodeDefinitionGetOpenGLWorldSectorAllInOne compatibly.
//
// BELUM TERBUKTI: the source spelling of the inlined
// usedEntries move, of the modulated-colour packing, and of
// the RwGlobals/RpWorld field names (offsets TERAMATI, names
// INFERENSI from RwDevice.h/RwWorldObj.h).

struct RxNodeDefinition;    // p2core.h, size 0x78 (P2Core.h)
struct RxPipelineNode;      // p2core.h, size 0x50 (P2Core.h)
struct RxPipelineNodeParam; // p2core.h, size 0x10 (P2Core.h)
struct RpLight;             // balight.h, size 0x68 (RwWorldObj.h)

// balight.h (values INFERENSI, see OpenGLLights.h; only the
// rpLIGHTWORLD argument 2 is TERAMATI here).
enum RpLightFlag : int32 {
    rpNALIGHTFLAG = 0,
    rpLIGHTATOMICS = 1,
    rpLIGHTWORLD = 2,
    rpLIGHTFLAGFORCEENUMSIZEINT = 2147483647,
};

// Externals (TERAMATI addresses/types; defined elsewhere).
extern RwBool _rwOpenGLNormalizeEnabled; // 0x89B2E8
// resourcesModule.globalsOffset (RwModuleInfo at 0x89A8D0,
// RwResource.h; reached by asm label like meshModule).
extern "C" int32 resourcesModuleGlobalsOffset
    asm("resourcesModule");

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

// ---- the 5 nodeOpenGLWorldSectorAllInOne.cpp functions ----
// Decl lines TERAMATI (DWARF).

RxNodeDefinition* RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
    // 0x2CBFB8, decl line 71
static RwBool openglWorldSectorAllInOneNode(
    RxPipelineNode* self,
    const RxPipelineNodeParam* params);     // 0x2CBFC4, line 169
static RwBool openglWorldSectorAllInOnePipelineInit(
    RxPipelineNode* node);                  // 0x2CC144, line 127
static RwBool openglDefaultWorldSectorInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instanceData,
    int32 instanceDLandVA, int32 reinstance);
    // 0x2CC194, line 302 (both ints ignored, TERAMATI)
static void openglDefaultWorldSectorLightingCB(void* object);
    // 0x2CC4F0, line 396
