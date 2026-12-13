#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag

// BoneNode_c / BoneInfo_t — original in Ragdoll/BoneNode.cpp
// (DWARF decl Ragdoll/BoneNode.h:75 size 0xC0, BoneInfo_t :64
// size 0x28). All 19 ledger symbols reimplemented in
// BoneNode.cpp from the arm64 disassembly at
// 0x5D1990..0x5D2330 of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (see ledger). Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// This header is the canonical owner of BoneNode_c /
// BoneInfo_t / BoneNodeManager_c::ms_boneInfos. Integration
// conflicts (do not edit those files from here; dedupe when
// integrating):
// - Peds/IKChain.h has stand-in definitions of BoneNode_c
//   (same 0xC0 layout), BoneInfo_t, BoneNodeManager_c,
//   ListItem_c, List_c, RtQuat and bool8; do not include
//   both headers in one TU until IKChain.h switches to this
//   header.
// - ListItem_c/List_c also duplicate Core/Interior.h and
//   Objects/ProcObjects.h (Effects/fxList.h originals).
// - RtQuat duplicates Animation/RpAnimBlend.h (and Ped.h);
//   RpHAnimBlendInterpFrame is only forward-declared here
//   (its q/t layout is mirrored in BoneNode.cpp).

using bool8 = uint8; // DWARF typedef of unsigned char

struct RpHAnimBlendInterpFrame; // Animation/RpAnimBlend.h

// RtQuat (RenderWare rtquat.h, DWARF size 0x10): imaginary
// part then real part. No member initialisers: the original
// BoneNode_c ctor leaves its quats/vectors uninitialised
// (TERAMATI 0x5D1990); RwV3d/RwMatrixTag from Quaternion.h
// do zero-initialise, a noted deviation (Init overwrites
// everything except m_wldMat, which CalcWldMat overwrites
// before any read).
struct RtQuat {
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08
    float w; // 0x0C
};
VALIDATE_SIZE(RtQuat, 0x10);
VALIDATE_OFFSET(RtQuat, w, 0xC);

// RtQuatSlerpCache (RWMBR rtslerp.h:82, DWARF size 0x28).
// Field names INFERENSI from BlendKeyframe's use
// (0x5D219C): result = q1*sin((1-t)*theta) + q2*sin(t*theta)
// when flag == 0, plain q1*(1-t) + q2*t when flag != 0
// (TERAMATI weights; q1/q2 pre-scaling by the external
// RtQuatSetupSlerpCache is BELUM TERBUKTI).
struct RtQuatSlerpCache {
    RtQuat q1;    // 0x00
    RtQuat q2;    // 0x10
    float theta;  // 0x20
    int32 flag;   // 0x24
};
VALIDATE_SIZE(RtQuatSlerpCache, 0x28);
VALIDATE_OFFSET(RtQuatSlerpCache, theta, 0x20);
VALIDATE_OFFSET(RtQuatSlerpCache, flag, 0x24);

// ListItem_c (Effects/fxList.h:70, DWARF size 0x10, no
// vtable). Ctor/dtor are externals (List batch).
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();  // 0x43D7B8
    ~ListItem_c(); // 0x43D7C0
};
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

// List_c (Effects/fxList.h:102, DWARF size 0x18). Only the
// layout + the methods BoneNode_c calls; bodies are
// externals (List batch).
class List_c {
public:
    ListItem_c* m_head; // 0x00
    ListItem_c* m_tail; // 0x08
    int32 m_numItems;   // 0x10
    uint32 pad0;        // 0x14

    List_c();  // 0x43D7C4
    ~List_c(); // 0x43D7D0
    void AddItem(ListItem_c* item); // 0x43D7D4
    void RemoveAll();               // 0x43D884
};
VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// BoneInfo_t (Ragdoll/BoneNode.h:64, DWARF size 0x28).
struct BoneInfo_t {
    int16 boneTag;       // 0x00
    int16 parentBoneTag; // 0x02
    float poseRots[3];   // 0x04 (degrees, INFERENSI)
    float xLimits[2];    // 0x10
    float yLimits[2];    // 0x18
    float zLimits[2];    // 0x20
};
VALIDATE_SIZE(BoneInfo_t, 0x28);
VALIDATE_OFFSET(BoneInfo_t, parentBoneTag, 0x2);
VALIDATE_OFFSET(BoneInfo_t, poseRots, 0x4);
VALIDATE_OFFSET(BoneInfo_t, xLimits, 0x10);
VALIDATE_OFFSET(BoneInfo_t, yLimits, 0x18);
VALIDATE_OFFSET(BoneInfo_t, zLimits, 0x20);

class BoneNode_c : public ListItem_c {
public:
    int32 m_boneTag;                          // 0x10
    uint32 pad0;                              // 0x14
    RpHAnimBlendInterpFrame* m_pAnimKeyFrame; // 0x18
    RtQuat m_keyFrameQuat;                    // 0x20
    RwV3d m_keyFrameTrans;                    // 0x30
    uint32 pad1;                              // 0x3C
    BoneNode_c* m_parent;                     // 0x40
    List_c m_childList;                       // 0x48
    RwMatrixTag m_wldMat;                     // 0x60
    RwV3d m_minLimit;                         // 0xA0
    RwV3d m_maxLimit;                         // 0xAC
    float m_speed;                            // 0xB8
    uint32 pad2;                              // 0xBC

    // Only the ListItem_c base and m_childList are
    // constructed; every other member is left
    // uninitialised (TERAMATI, modulo the RwV3d deviation
    // noted above).
    BoneNode_c();  // 0x5D1990
    ~BoneNode_c(); // 0x5D19B4

    // Stores tag/keyframe, snapshots keyframe q/t, clears
    // parent + child list, InitLimits, speed = 1. Always
    // returns 1. An unknown tag indexes ms_boneInfos[-1]
    // (TERAMATI quirk, kept).
    bool8 Init(int32 boneTag,
               RpHAnimBlendInterpFrame* keyFrame); // 0x5D19DC
    // min = poseRots - {x,y,z}Limits[0],
    // max = poseRots + {x,y,z}Limits[1] (TERAMATI).
    void InitLimits();                             // 0x5D1AA4
    void AddChild(BoneNode_c* child);              // 0x5D1B1C
    // Linear scan of the 32-entry table; -1 if absent.
    static int32 GetIdFromBoneTag(int32 boneTag);  // 0x5D1B2C
    // Both are a bare ret in the binary (TERAMATI).
    void ClampLimitsDefault(bool8 x, bool8 y, bool8 z); // 0x5D1B64
    void ClampLimitsCurrent(bool8 x, bool8 y, bool8 z); // 0x5D1B68
    // Euler angles in degrees. Singular when
    // 2*x*z - 2*y*w is exactly +-1: z = 0 (TERAMATI).
    static void QuatToEuler(RtQuat* quat, RwV3d* euler); // 0x5D1B6C
    // axis 0/1/2 = x/y/z; any other axis is a no-op.
    void GetLimits(int32 axis, float* min, float* max);  // 0x5D1CCC
    void SetLimits(int32 axis, float min, float max);    // 0x5D1D18
    // blend is unused (TERAMATI). Clamps the keyframe
    // quat's Euler angles to [m_minLimit, m_maxLimit];
    // for boneTag 5 the z limits first shrink toward
    // poseRots[2] by max(0, 1 - |euler.x|/45). The result
    // quat is divided by its squared length, not its
    // length (TERAMATI quirk, kept).
    void Limit(float blend);                             // 0x5D1D54
    // Euler degrees -> quat, same squared-length division.
    static void EulerToQuat(RwV3d* euler, RtQuat* quat); // 0x5D1F70
    float GetSpeed();                                    // 0x5D2080
    void SetSpeed(float speed);                          // 0x5D2088
    // m_wldMat = local(quat, trans) * parentMat via
    // RwMatrixMultiply, then recurses into children.
    void CalcWldMat(RwMatrixTag* parentMat);             // 0x5D2090
    // blend >= 1: keyframe q = m_keyFrameQuat (t untouched);
    // blend <= 0 (or NaN): no-op; else slerp keyframe q
    // toward m_keyFrameQuat (TERAMATI).
    void BlendKeyframe(float blend);                     // 0x5D219C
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

// BoneNodeManager_c (Ragdoll/BoneNode.h; object size BELUM
// TERBUKTI). Only the static table BoneNode_c reads is
// declared here; the manager's own methods belong to its
// batch (0x5D23xx) and are declared as externals for
// IKChain_c's sake.
class BoneNodeManager_c {
public:
    static BoneInfo_t ms_boneInfos[32]; // 0x88C5F8

    BoneNode_c* GetBoneNode();                 // 0x5D2464
    void ReturnBoneNode(BoneNode_c* boneNode); // 0x5D246C
};
