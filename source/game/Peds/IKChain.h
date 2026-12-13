#pragma once

#include "../../core/Types.h"
#include "../Animation/AnimBlendHierarchy.h" // AnimBlendFrameData, RwV3d
#include "../Maths/Quaternion.h"             // RwMatrixTag

// IKChain_c — original in Ragdoll/IKChain.cpp (DWARF decl
// Ragdoll/IKChain.h:58, size 0x78, public ListItem_c base).
// All 24 ledger symbols reimplemented in IKChain.cpp from the
// arm64 disassembly at 0x5D247C..0x5D2FAC of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (see ledger). Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - BoneNode_c / BoneNodeManager_c / BoneInfo_t have no header
//   yet (their own Ragdoll/BoneNode.cpp batch owns them); the
//   layouts below are DWARF (BoneNode.h:75 size 0xC0,
//   BoneNode.h:64 size 0x28) and only the methods this class
//   calls are declared, as externals. IKChain_c::ms_boneInfos
//   is declared in DWARF (IKChain.h:130) but the only symbol
//   in the binary is BoneNodeManager_c::ms_boneInfos
//   @ 0x88C5F8, which is what the code reads (TERAMATI).
// - ListItem_c/List_c duplicate Core/Interior.h and
//   Objects/ProcObjects.h (Effects/fxList.h originals).
// - RtQuat duplicates Animation/RpAnimBlend.h (and Ped.h).
// - CPed/CEntity are forward-declared; IKChain.cpp reaches
//   their fields by DWARF offset and their methods through
//   asm labels, so this header can coexist with Ped.h/Entity.h.

using bool8 = uint8; // DWARF typedef of unsigned char

class CPed;
class CEntity;
struct RpHAnimBlendInterpFrame; // Animation/RpAnimBlend.h

// RtQuat (RenderWare rtquat.h, DWARF size 0x10): imaginary
// part then real part.
struct RtQuat {
    float x = 0.0f; // 0x00
    float y = 0.0f; // 0x04
    float z = 0.0f; // 0x08
    float w = 0.0f; // 0x0C
};
VALIDATE_SIZE(RtQuat, 0x10);
VALIDATE_OFFSET(RtQuat, w, 0xC);

// ListItem_c (Effects/fxList.h:70, DWARF size 0x10, no vtable).
// Ctor/dtor are externals (List batch); IKChain_c's ctor/dtor
// are exactly tail calls to them (TERAMATI 0x5D247C/0x5D2480),
// so no member of IKChain_c itself is initialised there.
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();
    ~ListItem_c();
};
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

// List_c (Effects/fxList.h:102, DWARF size 0x18). Only the
// layout, for BoneNode_c::m_childList below.
class List_c {
public:
    ListItem_c* m_head; // 0x00
    ListItem_c* m_tail; // 0x08
    int32 m_numItems;   // 0x10
    uint32 pad0;        // 0x14
};
VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// BoneInfo_t (Ragdoll/BoneNode.h:64, DWARF size 0x28).
struct BoneInfo_t {
    int16 boneTag;       // 0x00
    int16 parentBoneTag; // 0x02
    float poseRots[3];   // 0x04
    float xLimits[2];    // 0x10
    float yLimits[2];    // 0x18
    float zLimits[2];    // 0x20
};
VALIDATE_SIZE(BoneInfo_t, 0x28);
VALIDATE_OFFSET(BoneInfo_t, parentBoneTag, 0x2);
VALIDATE_OFFSET(BoneInfo_t, xLimits, 0x10);
VALIDATE_OFFSET(BoneInfo_t, zLimits, 0x20);

// BoneNode_c (Ragdoll/BoneNode.h:75, DWARF size 0xC0, public
// ListItem_c base). Layout + called methods only; bodies are
// externals of the BoneNode batch (addresses from the ledger).
class BoneNode_c : public ListItem_c {
public:
    int32 m_boneTag;                          // 0x10
    uint32 pad0;                              // 0x14
    RpHAnimBlendInterpFrame* m_pAnimKeyFrame; // 0x18
    RtQuat m_keyFrameQuat;                    // 0x20
    RwV3d m_keyFrameTrans;                    // 0x30
    uint32 pad1;                              // 0x3C
    BoneNode_c* m_parent;                     // 0x40
    List_c m_childList;   // 0x48
    RwMatrixTag m_wldMat; // 0x60
    RwV3d m_minLimit;     // 0xA0
    RwV3d m_maxLimit;     // 0xAC
    float m_speed;        // 0xB8
    uint32 pad2;          // 0xBC

    BoneNode_c();  // 0x5D1990
    ~BoneNode_c(); // 0x5D19B4
    bool8 Init(int32 boneTag, RpHAnimBlendInterpFrame* keyFrame); // 0x5D19DC
    void AddChild(BoneNode_c* child);                             // 0x5D1B1C
    static int32 GetIdFromBoneTag(int32 boneTag);                 // 0x5D1B2C
    void ClampLimitsDefault(bool8 x, bool8 y, bool8 z);           // 0x5D1B64 (ret)
    void ClampLimitsCurrent(bool8 x, bool8 y, bool8 z);           // 0x5D1B68 (ret)
    void GetLimits(int32 axis, float* min, float* max);           // 0x5D1CCC
    void SetLimits(int32 axis, float min, float max);             // 0x5D1D18
    void Limit(float blend);                                      // 0x5D1D54
    float GetSpeed();                                             // 0x5D2080
    void SetSpeed(float speed);                                   // 0x5D2088
    void CalcWldMat(RwMatrixTag* parentMat);                      // 0x5D2090
    void BlendKeyframe(float blend);                              // 0x5D219C
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(BoneNode_c, 0xC0);
VALIDATE_OFFSET(BoneNode_c, m_boneTag, 0x10);
VALIDATE_OFFSET(BoneNode_c, m_pAnimKeyFrame, 0x18);
VALIDATE_OFFSET(BoneNode_c, m_keyFrameQuat, 0x20);
VALIDATE_OFFSET(BoneNode_c, m_keyFrameTrans, 0x30);
VALIDATE_OFFSET(BoneNode_c, m_parent, 0x40);
VALIDATE_OFFSET(BoneNode_c, m_childList, 0x48);
VALIDATE_OFFSET(BoneNode_c, m_wldMat, 0x60);
VALIDATE_OFFSET(BoneNode_c, m_minLimit, 0xA0);
VALIDATE_OFFSET(BoneNode_c, m_maxLimit, 0xAC);
VALIDATE_OFFSET(BoneNode_c, m_speed, 0xB8);
#pragma GCC diagnostic pop

// BoneNodeManager_c (Ragdoll/BoneNode.h; size BELUM TERBUKTI,
// only pointed to / the global below). Methods + the static
// table are externals of the BoneNode batch.
class BoneNodeManager_c {
public:
    static BoneInfo_t ms_boneInfos[32]; // 0x88C5F8

    BoneNode_c* GetBoneNode();                 // 0x5D2464
    void ReturnBoneNode(BoneNode_c* boneNode); // 0x5D246C
};

extern BoneNodeManager_c g_boneNodeMan; // 0xC92328

class IKChain_c : public ListItem_c {
public:
    CPed* m_pPed;               // 0x10
    int32 m_numBoneNodes;       // 0x18
    uint32 pad0;                // 0x1C
    BoneNode_c** m_ppBoneNodes; // 0x20
    RwMatrixTag* m_pPivotWldMat; // 0x28 (RwMatrix* in DWARF)
    float m_blend;              // 0x30
    int16 m_effectorBoneTag;    // 0x34
    uint16 pad1;                // 0x36
    RwV3d m_effectorVec;        // 0x38
    int16 m_pivotBoneTag;       // 0x44
    uint16 pad2;                // 0x46
    CEntity* m_pEntity;         // 0x48
    int32 m_offsetBoneTag;      // 0x50
    RwV3d m_offsetPos;          // 0x54
    float m_speed;              // 0x60
    RwV3d m_targetPos;          // 0x64
    bool8 m_updateTarget;       // 0x70
    uint8 m_slotId;             // 0x71
    int8 m_priority;            // 0x72
    uint8 pad3[5];              // 0x73..0x77

    IKChain_c();  // 0x5D247C, ListItem_c ctor only
    ~IKChain_c(); // 0x5D2480, ListItem_c dtor only

    // name is unused (TERAMATI). Returns 0 without registering
    // anything when the ped clump's frame 0 was not updated /
    // was offscreen, the ped has not been rendered, or the
    // effector keyframe translation is exactly (0,0,0);
    // m_pPed is stored before those checks either way.
    bool8 Init(char* name, int32 slotId, CPed* ped,
               int32 effectorBoneTag, RwV3d effectorVec,
               int32 pivotBoneTag, CEntity* entity,
               int32 offsetBoneTag, RwV3d offsetPos, float speed,
               int32 priority); // 0x5D2484
    void Exit();                // 0x5D27E0
    // timeStep is unused (TERAMATI).
    void Update(float timeStep); // 0x5D284C
    void SetBlend(float blend);  // 0x5D2C28
    void SetOffsetBoneTag(int32 boneTag); // 0x5D2C30
    void SetOffsetPos(RwV3d offsetPos);   // 0x5D2C38
    // The node lookup is inlined in the original; a missing
    // tag forwards a null this to the BoneNode_c method
    // (TERAMATI quirk, kept).
    void ClampLimits(int32 boneTag, bool8 x, bool8 y, bool8 z,
                     int32 current); // 0x5D2C44
    void GetLimits(int32 boneTag, int32 axis, float* min,
                   float* max); // 0x5D2CD4
    void SetLimits(int32 boneTag, int32 axis, float min,
                   float max); // 0x5D2D18
    float GetBoneSpeed(int32 boneTag);           // 0x5D2D68
    void SetBoneSpeed(int32 boneTag, float speed); // 0x5D2DAC
    int32 GetPriority();                         // 0x5D2DF0
    void UpdateEntity(CEntity* entity);          // 0x5D2DF8
    void UpdateOffset(int32 boneTag, RwV3d offsetPos); // 0x5D2E14
    void UpdateTarget(bool8 update);                   // 0x5D2E24
    bool8 IsFacingTarget();                            // 0x5D2E2C
    bool8 IsAtTarget(float dist, float* outDist);      // 0x5D2F0C
    // Declared in DWARF (IKChain.h:98) with no symbol in the
    // binary: header-inline in the original (INFERENSI body).
    CPed* GetParentPed() { return m_pPed; }

    // effectorVec is unused (TERAMATI).
    void SetupBones(int32 effectorBoneTag, RwV3d effectorVec,
                    int32 pivotBoneTag,
                    AnimBlendFrameData* frameData); // 0x5D25F8
    void MoveBonesToTarget();                       // 0x5D28EC
    BoneNode_c* GetBoneNodeFromTag(int32 boneTag);  // 0x5D2C90
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(IKChain_c, 0x78);
VALIDATE_OFFSET(IKChain_c, m_pPed, 0x10);
VALIDATE_OFFSET(IKChain_c, m_numBoneNodes, 0x18);
VALIDATE_OFFSET(IKChain_c, m_ppBoneNodes, 0x20);
VALIDATE_OFFSET(IKChain_c, m_pPivotWldMat, 0x28);
VALIDATE_OFFSET(IKChain_c, m_blend, 0x30);
VALIDATE_OFFSET(IKChain_c, m_effectorBoneTag, 0x34);
VALIDATE_OFFSET(IKChain_c, m_effectorVec, 0x38);
VALIDATE_OFFSET(IKChain_c, m_pivotBoneTag, 0x44);
VALIDATE_OFFSET(IKChain_c, m_pEntity, 0x48);
VALIDATE_OFFSET(IKChain_c, m_offsetBoneTag, 0x50);
VALIDATE_OFFSET(IKChain_c, m_offsetPos, 0x54);
VALIDATE_OFFSET(IKChain_c, m_speed, 0x60);
VALIDATE_OFFSET(IKChain_c, m_targetPos, 0x64);
VALIDATE_OFFSET(IKChain_c, m_updateTarget, 0x70);
VALIDATE_OFFSET(IKChain_c, m_slotId, 0x71);
VALIDATE_OFFSET(IKChain_c, m_priority, 0x72);
#pragma GCC diagnostic pop
