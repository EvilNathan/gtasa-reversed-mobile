#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CRenderer — original in Core/Renderer.cpp / Core/Renderer.h
// (DWARF decl Renderer.h:51, size 0x01, static-only; ledger
// source_file_dwarf Core/Renderer.cpp, so this lives in Core/,
// not Renderer/). All 34 ledger CRenderer symbols
// (0x4F4218..0x4F78C8, SetupMapEntityVisibility weak) are
// reimplemented in Renderer.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF also declares RenderVehiclesButNotBoats, RenderBoats,
// RenderOneFadingObject, SetupVehiclePedLights,
// IsLoadingPriority, SetIsLoadingPriority, GetFadeDistance,
// SetLodDistanceScale, GetLodDistanceScale,
// GetLowLodDistanceScale and ConstructPtrList, but none has a
// symbol in the binary (inlined / dead); they are not declared
// here (ponytail: only the 34 ledger symbols).
//
// Static addresses (TERAMATI, nm): ms_vecCameraPosition
// 0xBCF8D0, ms_fCameraHeading 0xBCF8DC, ms_fFarClipPlane
// 0xBCF8E0, ms_nNoOfVisibleEntities 0xBCF8E4,
// ms_nNoOfVisibleLods 0xBCF8E8, ms_nNoOfInVisibleEntities
// 0xBCF8EC, ms_nNoOfVisibleSuperLods 0xBCF8F0,
// ms_aVisibleEntityPtrs 0xBCF900 (1000), ms_aVisibleLodPtrs
// 0xBD1840 (1000), ms_aVisibleSuperLodPtrs 0xBD3780 (50),
// ms_aInVisibleEntityPtrs 0xBD3940 (150), m_loadingPriority
// 0xBD3DF0, ms_bInTheSky 0xBD3DF1, m_pFirstPersonVehicle
// 0xBD3DF8, ms_pLodRenderList 0xBD3E00, ms_pLodDontRenderList
// 0xBD3E08, ms_bRenderOutsideTunnels 0xBD3E10,
// ms_bRenderTunnels 0xBD3E11, ms_lodDistScale 0x886364
// (initial 1.2f), ms_lowLodDistScale 0x886368 (initial 1.0f).
// The visible-pointer arrays are u_native[1000/50/150] in DWARF
// (arch64define u_native = unsigned long long); they hold
// CEntity* values.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/VisibilityPlugins.cpp defines a partial CRenderer
//   (ms_fFarClipPlane, ms_lowLodDistScale, RenderOneNonRoad);
//   Core/Streaming.cpp, Core/Camera.cpp and HUD/MenuManager.cpp
//   reach CRenderer statics / ShouldModelBeStreamed through
//   asm-label aliases. Replace with this header.
// - EntityInfo below is defined in the original Renderer.cpp
//   (DWARF Renderer.cpp:67); it is in the header here because
//   GetLodRenderListBase/GetLodDontRenderListBase return it.

class CEntity;
class CPhysical;
class CBaseModelInfo;
class CPtrList;
struct RwMatrixTag;

// EntityInfo (Renderer.cpp:67, size 0x10, DWARF): one entry of
// the LOD render / dont-render lists that live in PC_Scratch
// (render list at PC_Scratch+0x60, dont-render at +0x8000;
// ms_pLodRenderList/ms_pLodDontRenderList are the write cursors).
struct EntityInfo {
    CEntity* pEntity; // 0x00
    float dist;       // 0x08
    // 0x0C..0x0F padding
};
VALIDATE_SIZE(EntityInfo, 0x10);
VALIDATE_OFFSET(EntityInfo, pEntity, 0x0);
VALIDATE_OFFSET(EntityInfo, dist, 0x8);

class CRenderer {
public:
    // VisibilityState (Renderer.h:54, DWARF).
    enum VisibilityState {
        ENTITY_INVISIBLE = 0,
        ENTITY_VISIBLE = 1,
        ENTITY_OFFSCREEN = 2,
        ENTITY_STREAM_MODEL = 3,
    };

    static CVector ms_vecCameraPosition; // 0xBCF8D0
    static float ms_fCameraHeading;      // 0xBCF8DC
    static float ms_fFarClipPlane;       // 0xBCF8E0
    static bool ms_bRenderOutsideTunnels; // 0xBD3E10
    static bool ms_bRenderTunnels;        // 0xBD3E11
    static int32 ms_nNoOfVisibleEntities;    // 0xBCF8E4
    static int32 ms_nNoOfVisibleLods;        // 0xBCF8E8
    static int32 ms_nNoOfVisibleSuperLods;   // 0xBCF8F0
    static int32 ms_nNoOfInVisibleEntities;  // 0xBCF8EC
    static unsigned long long ms_aVisibleEntityPtrs[1000];   // 0xBCF900
    static unsigned long long ms_aVisibleLodPtrs[1000];      // 0xBD1840
    static unsigned long long ms_aVisibleSuperLodPtrs[50];   // 0xBD3780
    static unsigned long long ms_aInVisibleEntityPtrs[150];  // 0xBD3940
    static bool m_loadingPriority;           // 0xBD3DF0
    static bool ms_bInTheSky;                // 0xBD3DF1
    static CEntity* m_pFirstPersonVehicle;   // 0xBD3DF8
    static float ms_lodDistScale;            // 0x886364, init 1.2f
    static float ms_lowLodDistScale;         // 0x886368, init 1.0f
    static EntityInfo* ms_pLodRenderList;      // 0xBD3E00, cursor
    static EntityInfo* ms_pLodDontRenderList;  // 0xBD3E08, cursor

    static void Init();     // 0x4F4218, empty
    static void Shutdown(); // 0x4F421C, empty
    static void ConstructReflectionList(); // 0x4F4220
    static void ConstructRenderList();     // 0x4F4A48
    static void PreRender();               // 0x4F4CCC
    static void RenderRoads();             // 0x4F4F38
    static void RenderEverythingBarRoads(); // 0x4F51AC
    static void RenderFadingInEntities();  // 0x4F506C
    static void RenderFadingInUnderwaterEntities(); // 0x4F50A8
    static void RenderFirstPersonVehicle();         // 0x4F5838
    static void RenderOneRoad(CEntity* entity);     // 0x4F501C
    static void RenderOneNonRoad(CEntity* entity);  // 0x4F56E0
    // bool argument is ignored in the original (TERAMATI).
    static void RemoveVehiclePedLights(CPhysical* physical,
                                       bool reset); // 0x4F5B04
    // int argument is ignored; always requests with flags 0x20
    // (TERAMATI quirk).
    static void RequestObjectsInDirection(const CVector& posn,
                                          float angle,
                                          int32 flags); // 0x4F6F2C
    static void RequestObjectsInFrustum(RwMatrixTag* matrix,
                                        int32 flags); // 0x4F7014
    static int32 GetObjectsInFrustum(CEntity** entities, float farClip,
                                     RwMatrixTag* matrix); // 0x4F76AC
    static VisibilityState SetupEntityVisibility(CEntity* entity,
                                                 float& dist); // 0x4F6490
    static VisibilityState
    SetupBigBuildingVisibility(CEntity* entity, float& dist); // 0x4F6948
    // Weak symbol in the original (0x4F78C8).
    static VisibilityState
    SetupMapEntityVisibility(CEntity* entity, CBaseModelInfo* modelInfo,
                             float dist, bool flag); // 0x4F78C8
    static bool ShouldModelBeStreamed(CEntity* entity,
                                      const CVector& posn,
                                      float farClip); // 0x4F6E24

protected:
    static void AddEntityToRenderList(CEntity* entity,
                                      float dist); // 0x4F63DC
    static void ScanWorld();                       // 0x4F43BC
    static void ScanSectorList(int32 x, int32 y);  // 0x4F5E50
    static void ScanSectorList_RequestModels(int32 x, int32 y); // 0x4F6BE0
    static void ScanPtrList_RequestModels(CPtrList& list);      // 0x4F6D9C
    static void ScanSectorList_ListModels(int32 x, int32 y);    // 0x4F7258
    static void ScanSectorList_ListModelsVisible(int32 x,
                                                 int32 y); // 0x4F752C
    static void ScanBigBuildingList(int32 x, int32 y);     // 0x4F6248
    static EntityInfo* GetLodRenderListBase();     // 0x4F7884
    static EntityInfo* GetLodDontRenderListBase(); // 0x4F7894
    static void ResetLodRenderLists();             // 0x4F4390
    static void AddToLodRenderList(CEntity* entity, float dist); // 0x4F6BBC
    static void AddToLodDontRenderList(CEntity* entity,
                                       float dist); // 0x4F78A4
    static void ProcessLodRenderLists();            // 0x4F47F4
};

VALIDATE_SIZE(CRenderer, 0x1);
