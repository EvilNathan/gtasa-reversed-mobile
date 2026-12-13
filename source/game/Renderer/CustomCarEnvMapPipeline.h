#pragma once

#include "../../core/Types.h"

// CCustomCarEnvMapPipeline — original in
// Pipes/MBR/CustomCarEnvMapPipeline.cpp (DWARF decl
// CustomCarEnvMapPipeline.h:102, size 0x01, static-only).
// Bodies in CustomCarEnvMapPipeline.cpp from the arm64
// disassembly of the locked target at 0x38CCA4..0x38EA2C:
// all 46 ledger CCustomCarEnvMapPipeline symbols (44 unique;
// C1/C2 and D1/D2 share bodies).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Plugin data (all size 0x08 pointer slots in the host object):
// - RpMaterial env-map data (ms_envMapPluginOffset, plugin id
//   0x253F2FC): CustomEnvMapPipeMaterialData* from a 4096-entry
//   pool, or &fakeEnvMapPipeMatData when unmodified (copy-on-
//   write via DuplicateCustomEnvMapPipeMaterialData).
// - RpAtomic env-map data (ms_envMapAtmPluginOffset, id
//   0x253F2F4): CustomEnvMapPipeAtomicData* from a 1024-entry
//   pool, null until AllocEnvMapPipeAtomicData.
// - RpMaterial specular data (ms_specularMapPluginOffset, id
//   0x253F2F6): CustomSpecMapPipeMaterialData* from a
//   4096-entry pool, null when absent.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/CustomBuildingDNPipeline.h/.cpp define their own
//   RwV2d and a partial CustomEnvMapPipeMaterialData and reach
//   ms_envMapPluginOffset / Duplicate... through asm labels.
//   Replace with an include of this header.
// - tests/test_custom_building_dn_pipeline.cpp strong-stubs
//   ms_envMapPluginOffset and Duplicate...; the definitions
//   here win once that test includes this header.
// - tests/collision_stubs.cpp may weak-stub statics of this
//   class; the strong definitions in the .cpp win.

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

// DWARF CustomCarEnvMapPipeline.h:36, size 0x10. The
// CompressedFloat8 fields are int8 fixed point x8 (value =
// field * 0.125f, TERAMATI in the getters); cfShininess is
// 0..255. Defaults (SetCustomEnvMapPipeMaterialDataDefaults):
// scales/trans 8 (= 1.0f), shininess 0xFF, frame 0, no texture;
// __pad0 is never written by the defaults (quirk, kept).
struct CustomEnvMapPipeMaterialData {
    int8 cfEnvScaleX;     // 0x00
    int8 cfEnvScaleY;     // 0x01
    int8 cfEnvTransSclX;  // 0x02
    int8 cfEnvTransSclY;  // 0x03
    uint8 cfShininess;    // 0x04
    uint8 __pad0;         // 0x05
    uint16 nCurrentRenderFrame; // 0x06
    RwTexture* pEnvTexture;     // 0x08
};
VALIDATE_SIZE(CustomEnvMapPipeMaterialData, 0x10);
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, cfShininess, 0x4);
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, nCurrentRenderFrame, 0x6);
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, pEnvTexture, 0x8);

// DWARF CustomCarEnvMapPipeline.h:63, size 0x0C.
struct CustomEnvMapPipeAtomicData {
    float fOffsetU;     // 0x00
    float fPrevMapPosX; // 0x04
    float fPrevMapPosY; // 0x08
};
VALIDATE_SIZE(CustomEnvMapPipeAtomicData, 0xC);
VALIDATE_OFFSET(CustomEnvMapPipeAtomicData, fPrevMapPosY, 0x8);

// DWARF CustomCarEnvMapPipeline.h:76, size 0x10 (padding at
// 0x04..0x07 is not copied by the copy callback, TERAMATI).
struct CustomSpecMapPipeMaterialData {
    float fSpecularity;        // 0x00
    RwTexture* pSpecularTexture; // 0x08
};
VALIDATE_SIZE(CustomSpecMapPipeMaterialData, 0x10);
VALIDATE_OFFSET(CustomSpecMapPipeMaterialData, pSpecularTexture, 0x8);

// CPool<T, T> layout (DWARF pool.h, size 0x20; TERAMATI in the
// inlined pool operations of this TU): flag byte bit 7 = free,
// low 7 bits = generation counter incremented on allocation.
template <typename T>
struct CustomCarEnvMapPool {
    T* m_pObjects;         // 0x00
    uint8* m_aFlags;       // 0x08
    int32 m_nSize;         // 0x10
    int32 m_nFreeIndex;    // 0x14, scan start, init -1
    bool m_bOwnsArrays;    // 0x18
    bool m_bDealWithNoMemory; // 0x19, never written in this TU
    uint8 pad1A[6];        // 0x1A
};
VALIDATE_SIZE(CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>, 0x20);
VALIDATE_OFFSET(CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>,
                m_aFlags, 0x8);
VALIDATE_OFFSET(CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>,
                m_nSize, 0x10);
VALIDATE_OFFSET(CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>,
                m_nFreeIndex, 0x14);
VALIDATE_OFFSET(CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>,
                m_bOwnsArrays, 0x18);

using CustomEnvMapPipeMaterialDataPool =
    CustomCarEnvMapPool<CustomEnvMapPipeMaterialData>;
using CustomEnvMapPipeAtomicDataPool =
    CustomCarEnvMapPool<CustomEnvMapPipeAtomicData>;
using CustomSpecMapPipeMaterialDataPool =
    CustomCarEnvMapPool<CustomSpecMapPipeMaterialData>;

class CCustomCarEnvMapPipeline {
public:
    static RxPipeline* ObjPipeline; // 0x8EAC08
    static int32 ms_envMapPluginOffset; // 0x85EBC0, init -1
    static CustomEnvMapPipeMaterialDataPool* m_gEnvMapPipeMatDataPool; // 0x8EAC10
    static CustomEnvMapPipeMaterialData fakeEnvMapPipeMatData; // 0x8EAC28
    static float m_EnvMapLightingMult; // 0x85EBCC, init 1.0f;
                                       // never read in this TU
    static int32 ms_envMapAtmPluginOffset; // 0x85EBC4, init -1
    static CustomEnvMapPipeAtomicDataPool* m_gEnvMapPipeAtmDataPool; // 0x8EAC18
    static int32 ms_specularMapPluginOffset; // 0x85EBC8, init -1
    static CustomSpecMapPipeMaterialDataPool* m_gSpecMapPipeMatDataPool; // 0x8EAC20

    CCustomCarEnvMapPipeline();
    ~CCustomCarEnvMapPipeline();

    static RwBool CreatePipe();
    static void DestroyPipe();
    static RxPipeline* CreateCustomOpenGLObjPipe();
    static RwBool RegisterPlugin();
    static void PreRenderUpdate(); // empty body (TERAMATI)

    static RpMaterial* CustomPipeMaterialSetup(RpMaterial* material,
                                               void* data);
    static RpAtomic* CustomPipeAtomicSetup(RpAtomic* atomic);
    static RwBool CustomPipeInstanceCB(void* object,
                                       RxOpenGLMeshInstanceData* instance,
                                       int32 a, int32 b);
    static void CustomPipeRenderCB(RwResEntry* resEntry, void* object,
                                   uint8 type, uint32 flags);

    static CustomEnvMapPipeMaterialData*
    DuplicateCustomEnvMapPipeMaterialData(
        CustomEnvMapPipeMaterialData** data);
    static void SetCustomEnvMapPipeMaterialDataDefaults(
        CustomEnvMapPipeMaterialData* data);
    static void SetCustomEnvMapPipeAtomicDataDefaults(
        CustomEnvMapPipeAtomicData* data);
    static CustomEnvMapPipeAtomicData* AllocEnvMapPipeAtomicData(
        RpAtomic* atomic);

    static void SetFxEnvTexture(RpMaterial* material,
                                RwTexture* texture);
    static RwTexture* GetFxEnvTexture(RpMaterial* material);
    static void SetFxEnvShininess(RpMaterial* material, float shininess);
    static float GetFxEnvShininess(RpMaterial* material);
    static void SetFxEnvScale(RpMaterial* material, float x, float y);
    static float GetFxEnvScaleX(RpMaterial* material);
    static float GetFxEnvScaleY(RpMaterial* material);
    static void SetFxEnvTransScl(RpMaterial* material, float x, float y);
    static float GetFxEnvTransSclX(RpMaterial* material);
    static float GetFxEnvTransSclY(RpMaterial* material);
    static void SetFxSpecTexture(RpMaterial* material,
                                 RwTexture* texture);
    static RwTexture* GetFxSpecTexture(RpMaterial* material);
    static void SetFxSpecSpecularity(RpMaterial* material,
                                     float specularity);
    static float GetFxSpecSpecularity(RpMaterial* material);

    static void* pluginEnvMatConstructorCB(void* material, int32 offset,
                                           int32 size);
    static void* pluginEnvMatDestructorCB(void* material, int32 offset,
                                          int32 size);
    static void* pluginEnvMatCopyConstructorCB(void* dst, const void* src,
                                               int32 offset, int32 size);
    static RwStream* pluginEnvMatStreamReadCB(RwStream* stream,
                                              int32 length, void* material,
                                              int32 offset, int32 size);
    static RwStream* pluginEnvMatStreamWriteCB(RwStream* stream,
                                               int32 length,
                                               const void* material,
                                               int32 offset, int32 size);
    static int32 pluginEnvMatStreamGetSizeCB(const void* material,
                                             int32 offset, int32 size);

    static void* pluginEnvAtmConstructorCB(void* atomic, int32 offset,
                                           int32 size);
    static void* pluginEnvAtmDestructorCB(void* atomic, int32 offset,
                                          int32 size);
    static void* pluginEnvAtmCopyConstructorCB(void* dst, const void* src,
                                               int32 offset, int32 size);

    static void* pluginSpecMatConstructorCB(void* material, int32 offset,
                                            int32 size);
    static void* pluginSpecMatDestructorCB(void* material, int32 offset,
                                           int32 size);
    static void* pluginSpecMatCopyConstructorCB(void* dst,
                                                const void* src,
                                                int32 offset, int32 size);
    static RwStream* pluginSpecMatStreamReadCB(RwStream* stream,
                                               int32 length,
                                               void* material,
                                               int32 offset, int32 size);
    static RwStream* pluginSpecMatStreamWriteCB(RwStream* stream,
                                                int32 length,
                                                const void* material,
                                                int32 offset, int32 size);
    static int32 pluginSpecMatStreamGetSizeCB(const void* material,
                                              int32 offset, int32 size);
};
VALIDATE_SIZE(CCustomCarEnvMapPipeline, 0x1);
