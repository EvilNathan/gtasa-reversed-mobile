#pragma once

#include "RwGeometry.h" // RpMesh / RpMeshHeader / RpMaterial /
                        // RwTexture / RwRaster / RwLLLink layouts
#include "RxOpenGLMeshInstanceData.h" // canonical instance layout,
                                      // skip*Render / emu draw decls

// OpenGLPipe — original RWMBR/SDK/world/pipe/p2/mbr/
// openglpipe.cpp (openglpipe.h). The 19 not-yet-reversed ledger
// symbols of that TU (0x2CD0F0..0x2CDB44; DrawStored at
// 0x2CD634 was already reversed in RxOpenGLMeshInstanceData.*)
// reimplemented in OpenGLPipe.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CONFLICT for the coordinator: RxPipelineNode's canonical
// layout lives in Renderer/P2Core.h (privateData at 0x28), but
// P2Core.h cannot be included next to RwGeometry.h (both define
// RwLLLink), so RxPipelineNode stays incomplete here and
// privateData is reached by offset 0x28. RwResEntry has no full
// definition anywhere in the repo yet, so it is defined here
// (baresour.h:61, DWARF size 0x30).
//
// Layouts (TERAMATI, DWARF):
// - RxOpenGLResEntryHeader (openglpipe.h:33, size 0x04):
//   serialNumber RwUInt16 0x00, numMeshes RwUInt16 0x02. It sits
//   right after the RwResEntry (resEntry + 0x30), followed by
//   numMeshes RxOpenGLMeshInstanceData (0x58 each) at +0x34.
// - _rxOpenGLAllInOnePrivateData (openglpipe.cpp:166, size
//   0x28): instanceDLandVA RwBool 0x00, instanceCB 0x08,
//   reinstanceCB 0x10, lightingCB 0x18, renderCB 0x20.
// - _rwOpenGLPrimConvTbl GLenum[7] at 0x89B320 (this TU,
//   openglpipe.cpp:97); skipBlendRender/skipNonblendRender are
//   the adjacent bools at 0x89B350/0x89B351 (defined in
//   OpenGLPipe.cpp, declared in RxOpenGLMeshInstanceData.h).
//   openglAllInOneInitRefCount RwUInt32 static at 0x89B354.
//
// Quirks preserved verbatim (TERAMATI):
// - _rpSkipNonblendRender ignores its argument and always
//   clears skipNonblendRender.
// - _rxOpenGLInstance allocation size is (numMeshes * 0x58) | 4
//   (orr, not add; equal here only because 0x58 is 8-aligned),
//   the engine malloc for indexData is not null-checked, and a
//   failing instanceCB frees the whole resEntry.
// - _rxOpenGLDefaultAllInOneRenderCB returns from the whole
//   function when a mesh material is null (later meshes are
//   not drawn), skips alpha==0 meshes without touching render
//   state, and the raster privateFlags bit-0 path skips the
//   draw after render states were already set.
// - _rxOpenGLAllInOnePipelineTerm decrements the refcount
//   before testing it, so terminating at 0 wraps it and does
//   nothing; on the last reference it dereferences
//   _rwOpenGLTexCoordArrayEnabled without a null check.
// - PipelineInit/Term and the render CB ignore their node /
//   object / type arguments.
//
// BELUM TERBUKTI: the mesh-globals field at
// RwEngineInstance + meshModule.globalsOffset + primTypeByte +
// 0x10 that indexes _rwOpenGLPrimConvTbl (offset expression is
// TERAMATI, field name/meaning is not), and the GL/RW enum
// names for the numeric constants (values TERAMATI, names
// INFERENSI from the standard RenderWare/OpenGL enums).

using RwUInt8 = uint8;
using RwInt32 = int32;
using GLenum = uint32;

struct RxPipelineNode; // p2core.h, size 0x50 (Renderer/P2Core.h);
                       // privateData at 0x28, reached by offset

enum RwRenderState : int32; // batypes.h; values used: 1 texture
                            // raster, 9 texture filter, 12 vertex
                            // alpha enable (INFERENSI names)

// RwResEntry (baresour.h:61, size 0x30, DWARF).
struct RwResEntry {
    RwLLLink link;          // 0x00
    RwInt32 size;           // 0x10
    uint32 pad14;           // 0x14
    void* owner;            // 0x18
    RwResEntry** ownerRef;  // 0x20
    void (*destroyNotify)(RwResEntry*); // 0x28
};
VALIDATE_SIZE(RwResEntry, 0x30);
VALIDATE_OFFSET(RwResEntry, size, 0x10);
VALIDATE_OFFSET(RwResEntry, owner, 0x18);
VALIDATE_OFFSET(RwResEntry, ownerRef, 0x20);
VALIDATE_OFFSET(RwResEntry, destroyNotify, 0x28);

// RxOpenGLResEntryHeader (openglpipe.h:33, size 0x04, DWARF).
struct RxOpenGLResEntryHeader {
    RwUInt16 serialNumber; // 0x00
    RwUInt16 numMeshes;    // 0x02
};
VALIDATE_SIZE(RxOpenGLResEntryHeader, 0x4);
VALIDATE_OFFSET(RxOpenGLResEntryHeader, numMeshes, 0x2);

// Callback types (openglpipe.h:103ff, DWARF).
using RxOpenGLAllInOneInstanceCallBack =
    RwBool (*)(void* object, RxOpenGLMeshInstanceData* instancedMesh,
               RwBool instanceDLandVA, RwBool reinstance);
using RxOpenGLAllInOneReinstanceCallBack =
    RwBool (*)(void* object, RwResEntry* resEntry,
               const RpMeshHeader* meshHeader, RwBool instanceDLandVA,
               RxOpenGLAllInOneInstanceCallBack instanceCB);
using RxOpenGLAllInOneLightingCallBack = void (*)(void* object);
using RxOpenGLAllInOneRenderCallBack =
    void (*)(RwResEntry* resEntry, void* object, RwUInt8 type,
             RwUInt32 flags);

// _rxOpenGLAllInOnePrivateData (openglpipe.cpp:166, size 0x28).
struct _rxOpenGLAllInOnePrivateData {
    RwBool instanceDLandVA; // 0x00
    uint32 pad04;           // 0x04
    RxOpenGLAllInOneInstanceCallBack instanceCB;     // 0x08
    RxOpenGLAllInOneReinstanceCallBack reinstanceCB; // 0x10
    RxOpenGLAllInOneLightingCallBack lightingCB;     // 0x18
    RxOpenGLAllInOneRenderCallBack renderCB;         // 0x20
};
VALIDATE_SIZE(_rxOpenGLAllInOnePrivateData, 0x28);
VALIDATE_OFFSET(_rxOpenGLAllInOnePrivateData, instanceCB, 0x8);
VALIDATE_OFFSET(_rxOpenGLAllInOnePrivateData, reinstanceCB, 0x10);
VALIDATE_OFFSET(_rxOpenGLAllInOnePrivateData, lightingCB, 0x18);
VALIDATE_OFFSET(_rxOpenGLAllInOnePrivateData, renderCB, 0x20);

// Globals defined in OpenGLPipe.cpp (this TU).
extern GLenum _rwOpenGLPrimConvTbl[7]; // 0x89B320

// Externals (TERAMATI addresses/types; defined elsewhere).
extern RwBool _rwOpenGLVertexArrayEnabled;   // 0x89B33C
extern RwBool _rwOpenGLNormalArrayEnabled;   // 0x89B340
extern RwBool _rwOpenGLColorArrayEnabled;    // 0x89B344
extern RwBool* _rwOpenGLTexCoordArrayEnabled; // 0x89B348, array
extern RwBool _rwOpenGLLightingEnabled;      // 0x89B2E0
extern RwBool _rwOpenGLColorMaterialEnabled; // 0x89B2E4
extern float _rwOpenGLOpaqueBlack[4];        // 0x89B2D0
extern "C" void* RwEngineInstance;           // 0x89A358
// meshModule.globalsOffset (RwModuleInfo at 0x89B1A8, bamesh.cpp;
// the struct is defined in RpUvAnim.h/RwWorldObj.h/RpSkin.h, so
// only its first field is reached here, by asm label).
extern "C" int32 meshModuleGlobalsOffset asm("meshModule");

// 0x28035C
RwResEntry* RwResourcesAllocateResEntry(
    void* owner, RwResEntry** resEntryPtr, RwInt32 size,
    void (*destroyNotify)(RwResEntry*));
// 0x28021C
void RwResourcesFreeResEntry(RwResEntry* resEntry);
// 0x2505D8
void emu_ArraysDelete(unsigned long long arrayRef);
// 0x24D834 / 0x24D804
void emu_EnableAlphaModulate(float alpha);
void emu_DisableAlphaModulate();
// 0x24E890 / 0x24E5F8 / 0x24997C
uint32 emu_glIsEnabled(GLenum cap);
void emu_glDisable(GLenum cap);
void emu_glColor4fv(const float* v);
// 0x2406FC / 0x2405B8 / 0x24049C
void _rwOpenGLSetRenderState(RwRenderState state, void* value);
void _rwOpenGLSetRenderStateNoExtras(RwRenderState state, void* value);
void _rwOpenGLSetActiveTextureUnit(RwUInt8 unit); // mangled 'h'
// 0x2CCED0
void _rwOpenGLLightsSetMaterialProperties(const RpMaterial* material,
                                          RwUInt32 flags);

// ---- the 19 functions of this TU -------------------------------

// 0x2CD0F0
RwResEntry* _rxOpenGLInstance(void* object, void* owner,
                              RwResEntry** resEntryPtr,
                              RpMeshHeader* meshHeader,
                              RwBool instanceDLandVA,
                              RxOpenGLAllInOneInstanceCallBack instanceCB);
// 0x2CD518
void _rxOpenGLMeshGetNumVerticesAndMinIndex(RwUInt16* indices,
                                            RwUInt32 numIndices,
                                            RwUInt32* numVertices,
                                            RwUInt32* minIndex);
// 0x2CD6A8 / 0x2CD6BC
void _rpSkipBlendRender(bool skip);
void _rpSkipNonblendRender(bool skip);
// 0x2CD6CC
RwBool _rxOpenGLReinstance(void* object,
                           const RpMeshHeader* meshHeader,
                           RxOpenGLMeshInstanceData* instancedMesh,
                           RwBool instanceDLandVA,
                           RxOpenGLAllInOneInstanceCallBack instanceCB);
// 0x2CD73C
void _rxOpenGLDefaultAllInOneRenderCB(RwResEntry* resEntry,
                                      void* object, RwUInt8 type,
                                      RwUInt32 flags);
// 0x2CD92C / 0x2CDA24
RwBool _rxOpenGLAllInOnePipelineInit(RxPipelineNode* node);
void _rxOpenGLAllInOnePipelineTerm(RxPipelineNode* node);
// 0x2CDACC..0x2CDB44: privateData accessors
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneInstanceCallBack instanceCB);
RxOpenGLAllInOneInstanceCallBack RxOpenGLAllInOneGetInstanceCallBack(
    RxPipelineNode* node);
void RxOpenGLAllInOneSetReinstanceCallBack(
    RxPipelineNode* node,
    RxOpenGLAllInOneReinstanceCallBack reinstanceCB);
RxOpenGLAllInOneReinstanceCallBack
RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode* node);
void RxOpenGLAllInOneSetLightingCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneLightingCallBack lightingCB);
RxOpenGLAllInOneLightingCallBack RxOpenGLAllInOneGetLightingCallBack(
    RxPipelineNode* node);
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode* node, RxOpenGLAllInOneRenderCallBack renderCB);
RxOpenGLAllInOneRenderCallBack RxOpenGLAllInOneGetRenderCallBack(
    RxPipelineNode* node);
void RxOpenGLAllInOneSetInstanceDLandVA(RxPipelineNode* node,
                                        RwBool instanceDLandVA);
RwBool RxOpenGLAllInOneGetInstanceDLandVA(RxPipelineNode* node);
