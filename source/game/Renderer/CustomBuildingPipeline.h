#pragma once

#include "../../core/Types.h"

// CCustomBuildingPipeline — original in
// Pipes/MBR/CustomBuildingPipeline.cpp (DWARF decl
// CustomBuildingPipeline.h:10, size 0x01, static-only).
// Bodies in CustomBuildingPipeline.cpp from the arm64
// disassembly of the locked target at 0x38C69C..0x38CCA4:
// all 20 ledger CCustomBuildingPipeline symbols (18 unique;
// C1/C2 and D1/D2 share bodies).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No plugin of its own: the RpMaterial env-map data belongs to
// CCustomCarEnvMapPipeline (ms_envMapPluginOffset, plugin id
// 0x253F2FC); this TU touches int8 scaleX +0, scaleY +1,
// transSclX +2, transSclY +3, uint8 shininess +4 and
// RwTexture* +8, setters through
// DuplicateCustomEnvMapPipeMaterialData. Unlike the DN
// pipeline there is no instance callback and the render
// callback does no env-map / second-vertex-colour work
// (TERAMATI); pipeline id 0x53F2009C.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/CustomBuildingDNPipeline.h and
//   CustomCarEnvMapPipeline.h also declare RwBool and the
//   incomplete RenderWare structs below (compatible
//   redeclarations), and the .cpp carries its own partial
//   CustomEnvMapPipeMaterialData / RxOpenGLMeshInstanceData
//   like the DN TU. Replace with an include of
//   CustomCarEnvMapPipeline.h when integrating.

using RwBool = int32; // RenderWare boolean

struct RpAtomic;   // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here
struct RpMaterial; // RenderWare, incomplete here
struct RwResEntry; // RenderWare, incomplete here
struct RwTexture;  // RenderWare, incomplete here
struct RxPipeline; // RenderWare, incomplete here

class CCustomBuildingPipeline {
public:
    static RxPipeline* ObjPipeline; // 0x8EABF0

    CCustomBuildingPipeline();
    ~CCustomBuildingPipeline();

    static RwBool CreatePipe();
    static RxPipeline* CreateCustomObjPipe();
    static void DestroyPipe();

    static RpMaterial* CustomPipeMaterialSetup(RpMaterial* material,
                                               void* data);
    static RpAtomic* CustomPipeAtomicSetup(RpAtomic* atomic);
    static void CustomPipeRenderCB(RwResEntry* resEntry, void* object,
                                   uint8 type, uint32 flags);

    static void SetFxEnvTexture(RpMaterial* material, RwTexture* texture);
    static RwTexture* GetFxEnvTexture(RpMaterial* material);
    static void SetFxEnvShininess(RpMaterial* material, float shininess);
    static float GetFxEnvShininess(RpMaterial* material);
    static void SetFxEnvScale(RpMaterial* material, float x, float y);
    static float GetFxEnvScaleX(RpMaterial* material);
    static float GetFxEnvScaleY(RpMaterial* material);
    static void SetFxEnvTransScl(RpMaterial* material, float x, float y);
    static float GetFxEnvTransSclX(RpMaterial* material);
    static float GetFxEnvTransSclY(RpMaterial* material);
};
VALIDATE_SIZE(CCustomBuildingPipeline, 0x1);
