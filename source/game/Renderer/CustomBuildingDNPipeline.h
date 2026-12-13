#pragma once

#include "../../core/Types.h"

// CCustomBuildingDNPipeline — original in
// Pipes/MBR/CustomBuildingDNPipeline.cpp (DWARF decl
// CustomBuildingDNPipeline.h:21, size 0x01, static-only).
// Bodies in CustomBuildingDNPipeline.cpp from the arm64
// disassembly of the locked target at 0x38B7A8..0x38C69C:
// all 29 ledger CCustomBuildingDNPipeline symbols plus the 6
// free functions of the same TU (SetEnvMapTexture 0x38BF50,
// ResetEnvMap 0x38BFC8, SwapColors 0x38C354, GetExtraColorPtr
// 0x38C3C0, SetNormalMatrix 0x38C56C, SetReflMap 0x38C650).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Plugin data:
// - RpGeometry extra-vert-colour plugin, 0x18 bytes, id
//   0x253F2F9 (TERAMATI ExtraVertColourPluginAttach 0x38BFF8):
//   uint8* day colours +0, uint8* night colours +8, float +0x10
//   (set to 1.0f by StreamRead, never read in this TU).
// - RpMaterial env-map data belongs to CCustomCarEnvMapPipeline
//   (ms_envMapPluginOffset); this TU touches int8 scaleX +0,
//   scaleY +1, transSclX +2, transSclY +3, uint8 shininess +4
//   and RwTexture* +8, all through
//   DuplicateCustomEnvMapPipeMaterialData for the setters.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Vehicle.cpp carries a partial
//   CCustomBuildingDNPipeline declaration (m_fDNBalanceParam);
//   Building.cpp, Object.cpp, PostEffects.cpp, Train.cpp,
//   Ped.cpp and Weapon.cpp reach m_fDNBalanceParam through asm
//   labels. Replace with an include of this header.
// - tests/collision_stubs.cpp weak-stubs m_fDNBalanceParam;
//   the strong definition in the .cpp wins.

using RwBool = int32; // RenderWare boolean

struct RpAtomic;   // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here
struct RpMaterial; // RenderWare, incomplete here
struct RwResEntry; // RenderWare, incomplete here
struct RwStream;   // RenderWare, incomplete here
struct RwTexture;  // RenderWare, incomplete here
struct RxPipeline; // RenderWare, incomplete here
struct RxOpenGLMeshInstanceData; // RenderWare, incomplete here

// DWARF RwV2d (bavector.h), size 0x08.
struct RwV2d {
    float x; // 0x00
    float y; // 0x04
};
VALIDATE_SIZE(RwV2d, 0x8);
VALIDATE_OFFSET(RwV2d, y, 0x4);

class CCustomBuildingDNPipeline {
public:
    static RxPipeline* ObjPipeline;          // 0x8EABE0
    static float m_fDNBalanceParam;          // 0x85EBBC, init 1.0f
    static uint32 m_AtmDNWorkingIndex;       // 0x8EABD8
    static RwBool m_bCameraChange;           // 0x8EABDC
    static RwBool m_bDeviceSupportsVS11;     // 0x8EABE8
    static int32 ms_extraVertColourPluginOffset; // 0x85EBB8, init -1

    CCustomBuildingDNPipeline();
    ~CCustomBuildingDNPipeline();

    static RwBool CreatePipe();
    static void DestroyPipe();
    static RxPipeline* CreateCustomObjPipe();

    static RpMaterial* CustomPipeMaterialSetup(RpMaterial* material,
                                               void* data);
    static RpAtomic* CustomPipeAtomicSetup(RpAtomic* atomic);
    static RwBool UsesThisPipeline(RpAtomic* atomic);
    static RwBool CustomPipeInstanceCB(void* object,
                                       RxOpenGLMeshInstanceData* instance,
                                       const RwBool a, const RwBool b);
    static void CustomPipeRenderCB(RwResEntry* resEntry, void* object,
                                   uint8 type, uint32 flags);

    static RwBool ExtraVertColourPluginAttach();
    static void* pluginExtraVertColourConstructorCB(void* geometry,
                                                    int32 offset,
                                                    int32 size);
    static void* pluginExtraVertColourDestructorCB(void* geometry,
                                                   int32 offset,
                                                   int32 size);
    static RwStream* pluginExtraVertColourStreamReadCB(RwStream* stream,
                                                       int32 length,
                                                       void* geometry,
                                                       int32 offset,
                                                       int32 size);
    static RwStream* pluginExtraVertColourStreamWriteCB(
        RwStream* stream, int32 length, const void* geometry,
        int32 offset, int32 size);
    static int32 pluginExtraVertColourStreamGetSizeCB(const void* geometry,
                                                      int32 offset,
                                                      int32 size);
    static uint8* GetExtraVertColourPtr(RpGeometry* geometry);

    // Inline in the original (DWARF decl lines 59-60, no symbols).
    static void SetDNBalanceParam(float value) {
        m_fDNBalanceParam = value;
    }
    static float GetDNBalanceParam() { return m_fDNBalanceParam; }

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
VALIDATE_SIZE(CCustomBuildingDNPipeline, 0x1);

// Free functions of the same TU.
void SetEnvMapTexture(RwTexture* texture, float shininess, float scaleX,
                      float scaleY, RwV2d trans);
void ResetEnvMap();
void SwapColors(RpAtomic* atomic);
uint8* GetExtraColorPtr(RpGeometry* geometry);
void SetNormalMatrix(float scaleX, float scaleY, RwV2d trans);
void SetReflMap(float shininess);
