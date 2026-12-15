#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"        // CVector
#include "../Maths/Quaternion.h"   // RwV3d, RwMatrixTag

// CPedIK — original in Peds/PedIK.cpp (DWARF decl Peds/PedIK.h:52,
// size 0x28, no vtable). All 11 ledger rows (10 unique addresses;
// C1/C2 ctor share 0x5B4324) reimplemented in PedIK.cpp from the
// arm64 disassembly at 0x5B4324..0x5B53E4 of the locked target
// build (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (see ledger). Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h carries a minimal CPedIK + LimbOrientation layout
//   copy (no methods/statics) and Vehicles/Bike.h a minimal
//   CPedIK with only XaxisIK/YaxisIK (typed CVector there; DWARF
//   says RwV3d, same layout/mangling). This header is the full
//   original definition; do NOT include it together with Ped.h
//   or Bike.h until those copies are removed.
// - CPed stays forward-declared; PedIK.cpp reaches its fields by
//   DWARF offset and its methods through asm labels, so this
//   header can coexist with the other Peds headers.
// - RtQuat / RwFrame / AnimBlendFrameData are the canonical
//   Animation/RpAnimBlend.h + AnimBlendHierarchy.h definitions,
//   included by PedIK.cpp only (pointers here).

class CPed;
struct RwFrame;
struct AnimBlendFrameData;

// MoveLimbResult (DWARF PedIK.h:31, size 0x4).
enum MoveLimbResult : int32 {
    CANT_REACH_TARGET = 0,
    HAVENT_REACHED_TARGET = 1,
    REACHED_TARGET = 2,
};

// LimbOrientation (DWARF PedIK.h:46, size 0x8).
struct LimbOrientation {
    float yaw;   // 0x00
    float pitch; // 0x04
};
VALIDATE_SIZE(LimbOrientation, 0x8);
VALIDATE_OFFSET(LimbOrientation, yaw, 0x0);
VALIDATE_OFFSET(LimbOrientation, pitch, 0x4);

// LimbMovementInfo (DWARF PedIK.h:38, size 0x18): yaw/pitch
// limits and per-call step sizes for MoveLimb.
struct LimbMovementInfo {
    float maxYaw;   // 0x00
    float minYaw;   // 0x04
    float yawD;     // 0x08
    float maxPitch; // 0x0C
    float minPitch; // 0x10
    float pitchD;   // 0x14
};
VALIDATE_SIZE(LimbMovementInfo, 0x18);
VALIDATE_OFFSET(LimbMovementInfo, maxYaw, 0x0);
VALIDATE_OFFSET(LimbMovementInfo, minYaw, 0x4);
VALIDATE_OFFSET(LimbMovementInfo, yawD, 0x8);
VALIDATE_OFFSET(LimbMovementInfo, maxPitch, 0xC);
VALIDATE_OFFSET(LimbMovementInfo, minPitch, 0x10);
VALIDATE_OFFSET(LimbMovementInfo, pitchD, 0x14);

class CPedIK {
public:
    CPed* m_pPed;                  // 0x00
    LimbOrientation m_torsoOrien;  // 0x08
    float m_fSlopePitch;           // 0x10
    float m_fSlopePitchLimitMult;  // 0x14
    float m_fSlopeRoll;            // 0x18
    float m_fBodyRoll;             // 0x1C
    uint32 m_flags;                // 0x20
    // 0x24..0x27 tail padding

    // Static limb limits (DWARF PedIK.h:65..69; .data values
    // TERAMATI, defined in PedIK.cpp). No ledger rows (data).
    static LimbMovementInfo ms_headInfo;        // 0x88C1B4
    static LimbMovementInfo ms_headRestoreInfo; // 0x88C1CC
    static LimbMovementInfo ms_torsoInfo;       // 0x88C1E4
    static LimbMovementInfo ms_upperArmInfo;    // 0x88C1FC
    static LimbMovementInfo ms_lowerArmInfo;    // 0x88C214
    static RwV3d XaxisIK; // 0x88C22C, (1,0,0)
    static RwV3d YaxisIK; // 0x88C238, (0,1,0)
    static RwV3d ZaxisIK; // 0x88C244, (0,0,1)

    // Zeroes everything except m_pPed (TERAMATI 0x5B4324: the
    // 0x10..0x1F and 0x08..0x0F qwords and m_flags; the 0x24 tail
    // padding is left untouched).
    CPedIK(CPed* ped); // 0x5B4324

    // Copies frame->modelling into out, then folds in every
    // ancestor frame's modelling matrix (RwMatrixTransform with
    // combine 2) walking object.parent; returns out. Static in
    // DWARF (no this). A null frame is dereferenced (quirk).
    static RwMatrixTag* GetWorldMatrix(RwFrame* frame,
                                       RwMatrixTag* out); // 0x5B4334

    // yaw = acos(clamp(matrix->up.y)), negated if up.x > 0;
    // pitch = acos(clamp(matrix->right.z)), negated if up.z > 0
    // (TERAMATI; the names are DWARF, the axes are as read).
    void ExtractYawAndPitchWorld(RwMatrixTag* matrix, float& yaw,
                                 float& pitch); // 0x5B4394

    // Steps limb toward (yaw, pitch) by info.yawD/pitchD, then
    // clamps to the info limits. Quirks kept (TERAMATI): the
    // pitch step overwrites a CANT_REACH_TARGET from the yaw
    // clamp with HAVENT_REACHED_TARGET; exact yaw equality with
    // yawD <= 0 reports HAVENT, exact pitch equality leaves the
    // yaw result standing. this is unused.
    MoveLimbResult MoveLimb(LimbOrientation& limb, float yaw,
                            float pitch,
                            LimbMovementInfo& info); // 0x5B4464
    // limb = (yaw, pitch) * scale, clamped to the info limits;
    // REACHED only when unclamped and scale > 0.9f. this unused.
    MoveLimbResult MoveLimb(LimbOrientation& limb, float yaw,
                            float pitch, LimbMovementInfo& info,
                            float scale); // 0x5B4530

    // Aims the torso at a world position: gun origin is the ped
    // position offset by the current weapon's aim offsets
    // (ducking selects the crouch pair), then forwards the two
    // radian angles to PointGunInDirection(..., false, scale).
    bool PointGunAtPosition(const CVector& pos,
                            float scale); // 0x5B45A0
    // Moves m_torsoOrien toward (yaw - ped heading, pitch)
    // (scale < 0: stepped MoveLimb, else scaled MoveLimb, both
    // against ms_torsoInfo), sets flag bit 1 (and bit 0 when the
    // target was reached), rotates ped frame 1's keyframe quat,
    // and returns whether the torso could move at all. The
    // bool selects the rotation axis pair (exact axis formulas
    // in PedIK.cpp; parameter name INFERENSI). Quirk: a bone
    // matrix is created, copied into, and destroyed unused at
    // the head of the function (TERAMATI).
    bool PointGunInDirection(float yaw, float pitch, bool flag,
                             float scale); // 0x5B46D4

    // RtQuatRotate(frame keyframe quat, XaxisIK, limb.yaw in
    // degrees, flag ? 1 : 0), then ZaxisIK / limb.pitch /
    // combine 1; sets the ped's bUpdateMatricesRequired.
    void RotateTorso(AnimBlendFrameData* frame,
                     LimbOrientation& limb, bool flag); // 0x5B4A0C
    // Rotates ped frames 5 and 1 about XaxisIK by half the
    // heading error to pos, but only outside the asymmetric
    // dead zone [-1.0471976, 0.7853982] rad (TERAMATI quirk);
    // does not set bUpdateMatricesRequired.
    void RotateTorsoForArm(const CVector& pos); // 0x5B4AC0

    // Applies m_fSlopePitch/m_fSlopeRoll (clamped first, see
    // PedIK.cpp) to the torso/leg keyframe quats and, for
    // dead/fallen peds or the general case, to the clump frame
    // matrix via CMatrix; clears flag bit 3 at the end.
    void PitchForSlope(); // 0x5B4C1C

    // Header-inline in the original (DWARF decls, no ledger
    // symbols); bodies INFERENSI from the names/fields, except
    // StopUsingTorso whose body is BELUM TERBUKTI (declared
    // only, deliberately not defined here).
    __attribute__((always_inline)) void SetFlag(uint32 flag) {
        m_flags |= flag;
    }
    __attribute__((always_inline)) void ClearFlag(uint32 flag) {
        m_flags &= ~flag;
    }
    __attribute__((always_inline)) bool IsFlagSet(uint32 flag) {
        return (m_flags & flag) != 0;
    }
    void StopUsingTorso(); // PedIK.h:91, body BELUM TERBUKTI
    __attribute__((always_inline)) float GetSlopeAngle() {
        return m_fSlopePitch;
    }
    __attribute__((always_inline)) void SetSlopeAngle(float angle) {
        m_fSlopePitch = angle;
    }
    __attribute__((always_inline)) float GetSlopeRollAngle() {
        return m_fSlopeRoll;
    }
    __attribute__((always_inline)) void
    SetSlopeRollAngle(float angle) {
        m_fSlopeRoll = angle;
    }
    __attribute__((always_inline)) float GetBodyRollAngle() {
        return m_fBodyRoll;
    }
    __attribute__((always_inline)) void
    SetBodyRollAngle(float angle) {
        m_fBodyRoll = angle;
    }
};
VALIDATE_SIZE(CPedIK, 0x28);
VALIDATE_OFFSET(CPedIK, m_pPed, 0x0);
VALIDATE_OFFSET(CPedIK, m_torsoOrien, 0x8);
VALIDATE_OFFSET(CPedIK, m_fSlopePitch, 0x10);
VALIDATE_OFFSET(CPedIK, m_fSlopePitchLimitMult, 0x14);
VALIDATE_OFFSET(CPedIK, m_fSlopeRoll, 0x18);
VALIDATE_OFFSET(CPedIK, m_fBodyRoll, 0x1C);
VALIDATE_OFFSET(CPedIK, m_flags, 0x20);
