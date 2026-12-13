#pragma once

#include "../../core/Types.h"
#include "BaseModelInfo.h" // CBaseModelInfo, CAtomicModelInfo,
                           // CLodAtomicModelInfo, CTimeInfo, CColModel
#include "ClumpModelInfo.h" // CClumpModelInfo, RwObjectNameIdAssocation,
                            // CVisibilityPlugins

// CPedModelInfo + CWeaponModelInfo + CTimeModelInfo +
// CLodTimeModelInfo — originals in ModelInfo/PedModelInfo.cpp,
// WeaponModelInfo.cpp and (inline) TimeModelInfo.h (DWARF decl
// PedModelInfo.h:67, WeaponModelInfo.h:11, TimeModelInfo.h:43/57).
// Layouts/vtables from DWARF + relocations of the locked target;
// bodies in PedWeaponTimeModelInfo.cpp from the arm64 disassembly
// at 0x45D1A0..0x45D1C8, 0x45D514..0x45DD34 and 0x460B7C..0x460C28
// (21 ledger symbols + 5 free callbacks of PedModelInfo.cpp).
// Status: reversed, NOT yet verified on device (see ledger).
//
// Vtables (TERAMATI relocations, address point = vtable + 0x10):
//   CPedModelInfo     _ZTV @ 0x82F300, 18 slots (16 GetBoundingBox
//                     = CClumpModelInfo's, 17 SetClump = Ped's)
//   CWeaponModelInfo  _ZTV @ 0x82F440, 18 slots (same shape)
//   CTimeModelInfo    _ZTV @ 0x82F1D0, 17 slots (atomic layout)
//   CLodTimeModelInfo _ZTV @ 0x82F268, 17 slots (atomic layout)
// Slots 0-15 as in BaseModelInfo.h; 16 is SetAtomic for the atomic
// branch and GetBoundingBox for the clump branch.
//

struct RwFrame;   // RenderWare, incomplete here
struct RwTexture; // RenderWare, incomplete here
struct RpHAnimHierarchy; // RenderWare, incomplete here

// Enums whose owning headers are not includable here yet
// (AnimManager.h pulls the CMemoryMgr clash; PedType.h is not
// reversed). Fixed underlying type keeps layout/mangling exact;
// dedupe against the real definitions at integration.
enum AssocGroupId : int32; // AnimManagerData.h:28
enum ePedType : int32;     // Peds/PedType.h:22
enum ePedStats : int32;    // Peds/PedType.h:197
enum RwOpCombineType : int32; // RenderWare bamatrix.h

// External dependencies, not yet reversed in this repo; declared
// only so these classes link (addresses TERAMATI via PLT/GOT):
//   GetAnimHierarchyFromSkinClump
//     _Z29GetAnimHierarchyFromSkinClumpP7RpClump @ 0x6F54CC
//   GetAnimHierarchyFromClump
//     _Z25GetAnimHierarchyFromClumpP7RpClump @ 0x6F55D4
//   RpHAnimHierarchyGetMatrixArray
//     _Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy
//     @ 0x255B68
//   RpHAnimIDGetIndex _Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi
//     @ 0x255BE8
//   RwMatrixInvert _Z14RwMatrixInvertP11RwMatrixTagPKS_ @ 0x27E7C8
//   RwMatrixTransform
//     _Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType
//     @ 0x27EDE0
//   RwV3dTransformPoints
//     _Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag
//     @ 0x28235C
//   RpClumpForAllAtomics
//     _Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_
//     @ 0x2BA020
//   RwFrameForAllChildren
//     _Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_ @ 0x26FFCC
//   GetFrameNodeName _Z16GetFrameNodeNameP7RwFrame @ 0x574218
//   RpAtomicSetFrame _Z16RpAtomicSetFrameP8RpAtomicP7RwFrame
//     @ 0x2BA5C8
//   RpClumpRemoveAtomic _Z19RpClumpRemoveAtomicP7RpClumpP8RpAtomic
//     @ 0x2BAC94
//   RpClumpAddAtomic _Z16RpClumpAddAtomicP7RpClumpP8RpAtomic
//     @ 0x2BA680
//   _rpAtomicResyncInterpolatedSphere
//     _Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic @ 0x2B9B60
//   GetFirstObject _Z14GetFirstObjectP7RwFrame @ 0x6F5108
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump);
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump* clump);
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy);
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id);
RwMatrixTag* RwMatrixInvert(RwMatrixTag* out, const RwMatrixTag* in);
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combine);
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                            const RwMatrixTag* matrix);
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data);
RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrame* (*callback)(RwFrame*, void*),
                               void* data);
const char* GetFrameNodeName(RwFrame* frame);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic);
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic);
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RpAtomic* GetFirstObject(RwFrame* frame);

// CVehicle::SetComponentAtomicAlpha _ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici
// @ 0x6ADB28 — asm label: CVehicle itself is not reversed yet and
// Collision.h carries a placeholder CVehicle : CEntity.
void CVehicle_SetComponentAtomicAlpha(RpAtomic* atomic, int32 alpha)
    asm("_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici");

class CGame {
public:
    // _ZN5CGame17m_pWorkingMatrix1E @ 0xBC2458
    static RwMatrixTag* m_pWorkingMatrix1;
    // _ZN5CGame17m_pWorkingMatrix2E @ 0xBC2460
    static RwMatrixTag* m_pWorkingMatrix2;
};


// colModelNodeInfo (PedModelInfo.h:54, size 0x20). pName is null
// in every entry of the locked build (TERAMATI data at 0x85FA20);
// only boneId/nPieceType/offsets/radius are read.
typedef struct {
    char* pName;       // 0x00
    uint32 boneId;     // 0x08
    int32 nPieceType;  // 0x0C
    float xOffset;     // 0x10
    float yOffset;     // 0x14
    float zOffset;     // 0x18
    float fRadius;     // 0x1C
} colModelNodeInfo;

VALIDATE_SIZE(colModelNodeInfo, 0x20);
VALIDATE_OFFSET(colModelNodeInfo, pName, 0x0);
VALIDATE_OFFSET(colModelNodeInfo, boneId, 0x8);
VALIDATE_OFFSET(colModelNodeInfo, nPieceType, 0xC);
VALIDATE_OFFSET(colModelNodeInfo, xOffset, 0x10);
VALIDATE_OFFSET(colModelNodeInfo, yOffset, 0x14);
VALIDATE_OFFSET(colModelNodeInfo, zOffset, 0x18);
VALIDATE_OFFSET(colModelNodeInfo, fRadius, 0x1C);

// CPedModelInfo (PedModelInfo.h:67, size 0x78). Members are
// protected in the original (DWARF); public here, same as the rest
// of this repo. m_flags shadows CBaseModelInfo::m_flags (0x2C) —
// that is the original naming (DWARF PedModelInfo.h:127).
class CPedModelInfo : public CClumpModelInfo {
public:
    // _ZN13CPedModelInfo9m_pPedIdsE @ 0x85F950, 13 entries
    // (0xD0 bytes), last one {nullptr, 0, 0} (TERAMATI data).
    static RwObjectNameIdAssocation m_pPedIds[];
    // _ZN13CPedModelInfo15m_pColNodeInfosE @ 0x85FA20, 12 entries
    // (0x180 bytes, TERAMATI data).
    static colModelNodeInfo m_pColNodeInfos[];

    AssocGroupId m_motionAnimGroup; // 0x50
    ePedType m_defaultPedType;      // 0x54
    ePedStats m_defaultPedStats;    // 0x58
    uint16 m_drivesWhichCars;       // 0x5C
    uint16 m_flags;                 // 0x5E
    CColModel* m_pHitColModel;      // 0x60
    int8 m_radio1;                  // 0x68
    int8 m_radio2;                  // 0x69
    uint8 m_Race;                   // 0x6A
    int16 m_AudioPedType;           // 0x6C
    int16 m_FirstVoice;             // 0x6E
    int16 m_LastVoice;              // 0x70
    int16 m_NextVoice;              // 0x72

    // No ctor symbol: base ctor + vtable store only, members left
    // uninitialised (TERAMATI, no C1/C2 in binary).
    CPedModelInfo() = default;
    // D2 0x45DC9C / D0 0x45DCE4: deletes m_pHitColModel only; the
    // base destructor is trivial and inlined away (TERAMATI).
    ~CPedModelInfo() override;

    uint8 GetModelType() override;       // 0x45DD2C, returns 7
    void SetClump(RpClump* clump) override; // 0x45D514
    void DeleteRwObject() override;      // 0x45D744
    // No symbol (inlined); body INFERENSI from the PC reference.
    void SetLowDetailClump(RpClump* clump) {
        CClumpModelInfo::SetClump(clump);
    }
    // 0x45D88C: bare ret in the locked build (mobile stub).
    void AddXtraAtomics(RpClump* clump);
    // 0x45D890: bare ret in the locked build (mobile stub).
    void SetFaceTexture(RwTexture* texture);
    // No symbol; BELUM TERBUKTI — no static texture storage was
    // found in the binary, so this returns nullptr.
    static RwTexture* GetLastFaceTexture() { return nullptr; }

    void CreateHitColModelSkinned(RpClump* clump); // 0x45D578
    // 0x45D8D0. Creates the hit model when missing and returns it
    // un-animated in that case (TERAMATI quirk).
    CColModel* AnimatePedColModelSkinned(RpClump* clump);
    // 0x45DAD8. World-space variant: creates the hit model when
    // missing and still animates it (TERAMATI).
    CColModel* AnimatePedColModelSkinnedWorld(RpClump* clump);
    void IncrementVoice(); // 0x45DC50

    // Inline in the original (no symbols); bodies INFERENSI from
    // the DWARF declarations (PedModelInfo.h:78-115).
    void SetMotionAnimGroup(AssocGroupId group) {
        m_motionAnimGroup = group;
    }
    AssocGroupId GetMotionAnimGroup() { return m_motionAnimGroup; }
    void SetDefaultPedType(ePedType type) { m_defaultPedType = type; }
    ePedType GetDefaultPedType() { return m_defaultPedType; }
    void SetDefaultPedStats(ePedStats stats) {
        m_defaultPedStats = stats;
    }
    ePedStats GetDefaultPedStats() { return m_defaultPedStats; }
    void SetCanDriveCars(uint32 mask) {
        m_drivesWhichCars = static_cast<uint16>(mask);
    }
    bool CanPedDriveCars(uint32 mask) {
        return (m_drivesWhichCars & mask) != 0;
    }
    void SetRace(uint8 race) { m_Race = race; }
    uint8 GetRace() { return m_Race; }
    void SetFlags(uint32 flags) {
        m_flags = static_cast<uint16>(flags);
    }
    bool GetFlag(uint32 flag) { return (m_flags & flag) != 0; }
    CColModel* GetHitColModel() { return m_pHitColModel; }
    void SetRadioStations(int32 radio1, int32 radio2) {
        m_radio1 = static_cast<int8>(radio1);
        m_radio2 = static_cast<int8>(radio2);
    }
    int32 GetFirstRadioStation() { return m_radio1; }
    int32 GetSecondRadioStation() { return m_radio2; }
    void SetAudioPedType(int16 type) { m_AudioPedType = type; }
    int16 GetAudioPedType() { return m_AudioPedType; }
    void SetFirstVoice(int16 voice) { m_FirstVoice = voice; }
    int16 GetFirstVoice() { return m_FirstVoice; }
    void SetLastVoice(int16 voice) { m_LastVoice = voice; }
    int16 GetLastVoice() { return m_LastVoice; }
    void SetNextVoice(int16 voice) { m_NextVoice = voice; }
    int16 GetNextVoice() { return m_NextVoice; }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CPedModelInfo, 0x78);
VALIDATE_OFFSET(CPedModelInfo, m_motionAnimGroup, 0x50);
VALIDATE_OFFSET(CPedModelInfo, m_defaultPedType, 0x54);
VALIDATE_OFFSET(CPedModelInfo, m_defaultPedStats, 0x58);
VALIDATE_OFFSET(CPedModelInfo, m_drivesWhichCars, 0x5C);
VALIDATE_OFFSET(CPedModelInfo, m_flags, 0x5E);
VALIDATE_OFFSET(CPedModelInfo, m_pHitColModel, 0x60);
VALIDATE_OFFSET(CPedModelInfo, m_radio1, 0x68);
VALIDATE_OFFSET(CPedModelInfo, m_radio2, 0x69);
VALIDATE_OFFSET(CPedModelInfo, m_Race, 0x6A);
VALIDATE_OFFSET(CPedModelInfo, m_AudioPedType, 0x6C);
VALIDATE_OFFSET(CPedModelInfo, m_FirstVoice, 0x6E);
VALIDATE_OFFSET(CPedModelInfo, m_LastVoice, 0x70);
VALIDATE_OFFSET(CPedModelInfo, m_NextVoice, 0x72);
#pragma GCC diagnostic pop

// Free callbacks of PedModelInfo.cpp (ledger symbols, not class
// members). data shapes TERAMATI from the disassembly.
RpAtomic* GetAtomicListCB(RpAtomic* atomic, void* data); // 0x45D780
RpAtomic* AttachAtomicsFromListCB(RpAtomic* atomic,
                                  void* data); // 0x45D798
RpAtomic* CountAtomicsCB(RpAtomic* atomic, void* data); // 0x45D80C
RwFrame* FindPedFrameFromNameCB(RwFrame* frame, void* data);
// 0x45D81C
RpAtomic* FindHeadRadiusCB(RwObject* object, void* data);
// 0x45D894; ledger type is RpAtomic* return (x0 = nullptr).

// CWeaponModelInfo (WeaponModelInfo.h:11, size 0x58).
class CWeaponModelInfo : public CClumpModelInfo {
public:
    int32 m_weaponInfo; // 0x50

    CWeaponModelInfo() = default;
    ~CWeaponModelInfo() override = default; // D0 0x460C1C

    void Init() override; // 0x460B7C
    uint8 GetModelType() override;          // 0x460C20, returns 4
    void SetClump(RpClump* clump) override; // 0x460BA0

    // Inline in the original; INFERENSI (WeaponModelInfo.h:24-25).
    void SetWeaponInfo(int32 info) { m_weaponInfo = info; }
    int32 GetWeaponInfo() { return m_weaponInfo; }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CWeaponModelInfo, 0x58);
VALIDATE_OFFSET(CWeaponModelInfo, m_weaponInfo, 0x50);
#pragma GCC diagnostic pop

// CTimeModelInfo (TimeModelInfo.h:43, size 0x50).
class CTimeModelInfo : public CAtomicModelInfo {
public:
    CTimeInfo m_time; // 0x48

    CTimeModelInfo() = default;
    ~CTimeModelInfo() override = default; // D0 0x45D1A0

    uint8 GetModelType() override;   // 0x45D1A4, returns 3
    CTimeInfo* GetTimeInfo() override; // 0x45D1AC, &m_time
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CTimeModelInfo, 0x50);
VALIDATE_OFFSET(CTimeModelInfo, m_time, 0x48);
#pragma GCC diagnostic pop

// CLodTimeModelInfo (TimeModelInfo.h:57, size 0x50). m_time sits
// in the tail padding of CLodAtomicModelInfo (0x4C).
class CLodTimeModelInfo : public CLodAtomicModelInfo {
public:
    CTimeInfo m_time; // 0x4C

    CLodTimeModelInfo() = default;
    ~CLodTimeModelInfo() override = default; // D0 0x45D1B4

    uint8 GetModelType() override;   // 0x45D1B8, returns 3
    CTimeInfo* GetTimeInfo() override; // 0x45D1C0, &m_time
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CLodTimeModelInfo, 0x50);
VALIDATE_OFFSET(CLodTimeModelInfo, m_time, 0x4C);
#pragma GCC diagnostic pop
