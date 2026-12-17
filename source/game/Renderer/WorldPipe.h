#pragma once

#include "P2Define.h" // canonical RxPipeline (0x48, pluginId
                      // +0x40) / RxNodeDefinition /
                      // rwPipeGlobals (0x98) layouts and the
                      // RxPipelineLock / RxLockedPipeUnlock /
                      // RxLockedPipeAddFragment declarations,
                      // reused as-is; P2Core.h (via P2Define.h)
                      // brings RxPipelineCreate /
                      // _rxPipelineDestroy and the
                      // RwEngineInstance /
                      // _rxPipelineGlobalsOffset globals

// WorldPipe — original
// RWMBR/SDK/world/pipe/p2/mbr/wrldpipe.cpp. All 7 ledger
// symbols of that TU (0x2CDB44..0x2CDD3C) reimplemented in
// WorldPipe.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The platform pipelines live in the rwPipeGlobals block at
// RwEngineInstance + _rxPipelineGlobalsOffset:
// platformAtomicPipeline +0x80, platformWorldSectorPipeline
// +0x88 (TERAMATI here); platformMaterialPipeline +0x90 is
// never touched by this TU — the material pair is a stub
// (create returns 1, destroy is empty). Both real creators
// stamp RxPipeline::pluginId = 2 before locking.
//
// Quirks preserved (TERAMATI, details in WorldPipe.cpp):
// - _rxWorldDevicePluginAttach is a bare tail branch to
//   _rpOpenGLLightPluginAttach; its RwBool is the result.
// - The creators pass the RxLockedPipeAddFragment result
//   (unchecked, possibly nullptr) straight to
//   RxLockedPipeUnlock, and only the Unlock result is
//   tested. The pipeline stored in the globals / handed to
//   the default-pipeline setter is the RxPipelineCreate
//   pointer, not the Lock/Unlock result. An existing
//   platform pipeline is overwritten without being
//   destroyed.
// - _rpCreatePlatformAtomicPipelines stores the platform
//   pipeline and sets it as the atomic default BEFORE
//   _rwOpenGLLightsOpen; when lights-open fails the pipeline
//   is destroyed but both slots keep pointing at it
//   (dangling, not cleared).
// - The destroyers call the default-pipeline setter with
//   nullptr first — which, per RpPipeWorld.cpp, substitutes
//   the platform pipeline, so the current slot ends up
//   holding the pipeline that is then destroyed — and only
//   then destroy + clear the platform slot (skipped when it
//   is already nullptr). _rpDestroyPlatformAtomicPipelines
//   tail-calls _rwOpenGLLightsClose last, after the
//   destroy; its RwBool result is discarded (DWARF: void).
//
// CONFLICTS / DEDUPE for the coordinator:
// - RpPipeWorld.cpp declares the six _rpCreate/_rpDestroy
//   Platform*Pipelines functions compatibly (create RwBool,
//   destroy void — matching the DWARF here) and
//   RwWorld.cpp declares _rxWorldDevicePluginAttach as
//   RwBool; tests/collision_stubs.cpp weak-stubs
//   _rxWorldDevicePluginAttach, the strong definitions here
//   win where linked.
// - The default-pipeline setters (RpPipeWorld.h, which
//   cannot be included next to P2Define.h — both define
//   RwLLLink), the OpenGL lights trio (OpenGLLights.h, via
//   RpLight.h) and the node-definition getters
//   (nodeOpenGL*AllInOne.cpp, not yet reversed) are declared
//   locally in the .cpp with their TERAMATI mangling.
//
// BELUM TERBUKTI: the symbolic name of pluginId value 2;
// exact DWARF local names (none survive in the optimized
// build).

VALIDATE_OFFSET(rwPipeGlobals, platformAtomicPipeline, 0x80);
VALIDATE_OFFSET(rwPipeGlobals, platformWorldSectorPipeline,
                0x88);
VALIDATE_OFFSET(rwPipeGlobals, platformMaterialPipeline, 0x90);

// ---- wrldpipe.cpp API (addresses/decl lines TERAMATI) -------
RwBool _rxWorldDevicePluginAttach();            // 0x2CDB44, :26
RwBool _rpCreatePlatformMaterialPipelines();    // 0x2CDB48, :62
void _rpDestroyPlatformMaterialPipelines();     // 0x2CDB50, :70
RwBool _rpCreatePlatformWorldSectorPipelines(); // 0x2CDB54, :111
void _rpDestroyPlatformWorldSectorPipelines();  // 0x2CDBEC, :154
RwBool _rpCreatePlatformAtomicPipelines();      // 0x2CDC44, :202
void _rpDestroyPlatformAtomicPipelines();       // 0x2CDCE4, :248
