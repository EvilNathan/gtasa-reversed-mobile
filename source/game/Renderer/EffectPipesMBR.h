#pragma once

#include "RpMatFx.h"    // MatFX*Data / rpMatFXMaterialData /
                        // RwRenderState / RwBlendFunction
#include "OpenGLPipe.h" // RwResEntry / RxOpenGLResEntryHeader /
                        // RxOpenGLMeshInstanceData / RpMaterial /
                        // RwTexture / RwRaster (canonical chain)

// EffectPipesMBR — original
// RWMBR/SDK/plugin/matfx/mbr/effectPipesMBR.cpp. The 14 ledger
// functions (0x2570B4..0x257B14) reimplemented in
// EffectPipesMBR.cpp from the arm64 disassembly + DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/nm of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts reached by byte offset (TERAMATI, canonical
// definitions live in headers that cannot be included next to
// RpMatFx.h/OpenGLPipe.h — P2Core.h redefines RwFreeList/
// RwError, Maths/Quaternion.h redefines RwV3d):
// - RxPipeline pluginId uint32 at +0x40 (size 0x48, P2Core.h).
// - RpAtomic pipeline (RxPipeline*) at +0xA0 (size 0xA8).
// - RpWorldSector pipeline (RxPipeline*) at +0xD8.
// - RxNodeDefinition name (const char*) at +0x00 (size 0x78).
// - RwMatrixTag (size 0x40): right +0x00, flags +0x0C,
//   up +0x10, at +0x20, pos +0x30 (Maths/Quaternion.h).
// - RwEngineInstance (extern "C" void*, OpenGLPipe.h): the
//   engine function pointers malloc/free at +0x248/+0x250,
//   and *engine -> +0x08 is the camera frame in ApplyEnvMap
//   (field names INFERENSI).
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - _rpMatFXPipelinesCreate returns 1 even when either
//   pipeline creation fails (the globals then hold nullptr);
//   the world-sector path re-queries the node definition for
//   its name instead of reusing the first result, and the
//   AddFragment/Unlock results are ignored in both paths.
// - Bump-map render ignores its envMapData argument entirely
//   (BUMPENVMAP therefore never applies the env map here), and
//   the inlined openglMatFXCalcBumpUVs computes no UVs at all
//   in this build: it only (re)allocates the bump UV buffer.
// - _rpMatFXPipelinesDestroy frees the bump UV buffer but does
//   not reset lastBumpUVDataSize, so a later smaller bump mesh
//   reuses a null buffer pointer without reallocating.
// - _rpMatFXSetupDualRenderState ignores both arguments and
//   returns 1. DUALUVTRANSFORM (6) has no case in the render
//   callback and falls through to the default render.
// - Env-map render only calls emu_SetEnvMap when
//   GetMobileEffectSetting() != 0, but still pushes/pops the
//   texture matrix and resets the env map either way.
//
// CONFLICTS for the coordinator (not edited here):
// - RpMatFx.cpp declares _rpMatFXPipelinesDestroy and
//   _rpMatFXSetupDualRenderState as returning void; DWARF says
//   RwBool (mangling is unaffected). Its other declarations of
//   this TU's functions match the signatures below.
// - OpenGLPipe.h declares _rwOpenGLSetRenderState(NoExtras) as
//   void where RwRenderState.h declares RwBool; same mangling.
//
// BELUM TERBUKTI: the exact source spelling of the inlined
// helpers (openglMatFXApplyEnvMapES2, openglMatFXCalcBumpUVs,
// the world-sector pipeline creator inside PipelinesCreate);
// the RwMatrixTag flags bit tested by the UV-anim render
// (byte +0x0E bit 1, i.e. flags & 0x20000, TERAMATI offset).

struct RxPipeline;       // p2core.h, size 0x48 (P2Core.h)
struct RxPipelineNode;   // p2core.h, size 0x50 (P2Core.h)
struct RxNodeDefinition; // p2core.h, size 0x78 (P2Core.h)

// matfxplatform.h:43 (DWARF values TERAMATI).
enum RpMatFXOpenGLPipeline : int32 {
    rpNAMATFXOPENGLPIPELINE = 0,
    rpMATFXOPENGLATOMICPIPELINE = 1,
    rpMATFXOPENGLWORLDSECTORPIPELINE = 2,
    rpMATFXOPENGLPIPELINEMAX = 3,
    rpMATFXOPENGLPIPELINEFORCEENUMSIZEINT = 2147483647,
};

// effectPipesMBR.h:70ff callback types (DWARF).
using _rpMatFXOpenGLEnvMapRenderCB =
    void (*)(RxOpenGLMeshInstanceData* instanceData,
             RwTexture* baseTexture, const RwUInt32 flags,
             const void* envMapDataVoid);
using _rpMatFXOpenGLBumpMapRenderCB =
    void (*)(RxOpenGLMeshInstanceData* instanceData,
             RwTexture* baseTexture, const RwUInt32 flags,
             const void* bumpMapDataVoid,
             const void* envMapDataVoid);
using _rpMatFXOpenGLDualRenderCB =
    void (*)(RxOpenGLMeshInstanceData* instanceData,
             RwTexture* baseTexture, const RwUInt32 flags,
             const void* dualDataVoid);
using _rpMatFXOpenGLUVAnimRenderCB =
    void (*)(RxOpenGLMeshInstanceData* instanceData,
             RwTexture* baseTexture, const RwUInt32 flags,
             const void* uvanimDataVoid);

// Globals defined in EffectPipesMBR.cpp (addresses TERAMATI).
extern _rpMatFXOpenGLEnvMapRenderCB _rpMatFXOpenGLEnvMapRender;     // 0x8944F8
extern _rpMatFXOpenGLBumpMapRenderCB _rpMatFXOpenGLBumpMapRender;   // 0x894500
extern _rpMatFXOpenGLDualRenderCB _rpMatFXOpenGLDualRender;         // 0x894508
extern _rpMatFXOpenGLUVAnimRenderCB _rpMatFXOpenGLUVAnimRender;     // 0x894510

// ---- the 14 effectPipesMBR.cpp functions ---------------------

RwBool _rpMatFXPipelinesCreate();                    // 0x2570B4
RxPipeline* _rpMatFXOpenGLAtomicPipelineCreate();    // 0x2571B8
RwBool _rpMatFXPipelinesDestroy();                   // 0x25780C
RpAtomic* _rpMatFXPipelineAtomicSetup(
    RpAtomic* atomic);                               // 0x257874
RpWorldSector* _rpMatFXPipelineWorldSectorSetup(
    RpWorldSector* worldSector);                     // 0x257884
RwTexture* _rpMatFXSetupBumpMapTexture(
    const RwTexture* baseTexture,
    const RwTexture* effectTexture);                 // 0x257894
RwBool _rpMatFXSetupDualRenderState(
    MatFXDualData* dualData, RwRenderState nState);  // 0x257898
RxPipeline* RpMatFXGetOpenGLPipeline(
    RpMatFXOpenGLPipeline openglPipeline);           // 0x2578A0
void _rpMatFXOpenGLAllInOneRenderCB(
    RwResEntry* repEntry, void* object,
    const uint8 type, const RwUInt32 flags);         // 0x2578D0
void _rpMatFXOpenGLDefaultRender(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags);   // 0x257ABC
