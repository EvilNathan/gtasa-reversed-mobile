#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CPedGeometryAnalyser — original in Peds/PedGeometryAnalyser.cpp
// (DWARF decl PedGeometryAnalyser.h:284, size 0x01: all-static
// utility class, no instances). All 39 ledger symbols
// reimplemented in PedGeometryAnalyser.cpp from the arm64
// disassembly at 0x5A6F1C..0x5AAD04 of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (see ledger). Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CPointRoute has no header yet (its own batch owns it);
//   the layout below is TERAMATI from use in
//   ComputeRouteRoundEntityBoundingBox (count at +0x00, points
//   at +0x04, appends capped at 8 points) and the pool stride
//   is BELUM TERBUKTI. EventHandler.cpp reaches the route
//   function through an asm label; switch it to this header.
// - InteriorManager_c::GetBoundingBox / g_interiorMan,
//   CPedGroups::IsInPlayersGroup, CTaskManager task getters,
//   CPedIntelligence::GetTaskSwim/GetTaskJetPack and
//   CPools::ms_pPedPool are reached via asm labels in the .cpp
//   (their classes are not reversed yet / Ped.h's stand-in
//   CPedIntelligence cannot coexist with PedIntelligence.h).

class CPed;
class CPhysical;
class CEntity;
class CColSphere;

// CPointRoute (DWARF decl line BELUM TERBUKTI; layout TERAMATI
// from ComputeRouteRoundEntityBoundingBox 0x5A80DC: m_nNumPoints
// reset to 0, points appended at +0x04 + 12*n while n <= 7).
class CPointRoute {
public:
    int32 m_nNumPoints;    // 0x00
    CVector m_aPoints[8];  // 0x04
};

VALIDATE_SIZE(CPointRoute, 0x64);
VALIDATE_OFFSET(CPointRoute, m_nNumPoints, 0x0);
VALIDATE_OFFSET(CPointRoute, m_aPoints, 0x4);

class CPedGeometryAnalyser {
public:
    // Statics (values TERAMATI from .rodata/.data of the locked
    // build; the three bools and three floats are const there,
    // ms_fPedNominalRadius is writable and is temporarily
    // overwritten by ComputeRouteRoundEntityBoundingBox).
    static const bool ms_bUseEntityBoundsCaching;   // 0x75D42C, false
    static const bool ms_bUseLineOfSightCaching;    // 0x75D42D, false
    static const bool ms_bDisplayProfilingInfo;     // 0x75D42E, false
    static const float ms_fTargetRange;             // 0x75D430, 40
    static const float ms_fInAirOffset;             // 0x75D434, 1.5
    static const float ms_fClearTargetSearchDistance; // 0x75D438, 5
    static float ms_fPedNominalRadius;              // 0x88C1B0, 0.35

    // Side indices 0..3 (TERAMATI): 0 = up/forward, 1 = -right,
    // 2 = -up, 3 = right for the ped/entity dirs; the bounding
    // box variants walk the four corners in order.
    static int32 ComputePedShotSide(const CPed& ped,
                                    const CVector& vec); // 0x5A6F1C
    static int32 ComputePedHitSide(const CPed& ped,
                                   const CPhysical& physical); // 0x5A6F9C
    static int32 ComputePedHitSide(const CPed& ped,
                                   const CVector& vec); // 0x5A6FA4
    static void ComputeEntityDirs(const CEntity& entity,
                                  CVector* dirs); // 0x5A70A8, dirs[4]
    static int32 ComputeEntityHitSide(const CPed& ped,
                                      CEntity& entity); // 0x5A7148
    static int32 ComputeEntityHitSide(const CVector& vec,
                                      CEntity& entity); // 0x5A7160
    static void ComputeEntityBoundingBoxSegmentPlanes(
        float z, CEntity& entity, CVector* dirs,
        float* planes); // 0x5A72E8, tail-calls UncachedAll
    static int32 ComputeEntityHitSide(const CVector& vec,
                                      const CVector* dirs,
                                      const float* planes); // 0x5A72EC
    static void ComputeEntityBoundingBoxCentre(
        float z, CEntity& entity, CVector& centre); // 0x5A73D4
    static void ComputeEntityBoundingBoxCentreUncachedAll(
        float z, CEntity& entity, CVector& centre); // 0x5A7454
    static bool ComputeEntityBoundingBoxCorners(
        float z, CEntity& entity, CVector* corners); // 0x5A74D4
    static void ComputeEntityBoundingBoxCentreUncached(
        float z, const CVector* corners,
        CVector& centre); // 0x5A74D8
    // corners[4] at height z, expanded by ms_fPedNominalRadius.
    // Always returns true in this build (TERAMATI).
    static bool ComputeEntityBoundingBoxCornersUncached(
        float z, CEntity& entity, CVector* corners); // 0x5A7554
    static void ComputeEntityBoundingBoxPlanes(
        float z, CEntity& entity, CVector* dirs,
        float* planes); // 0x5A7B38
    static void ComputeEntityBoundingBoxPlanesUncachedAll(
        float z, CEntity& entity, CVector* dirs,
        float* planes); // 0x5A7B78
    static void ComputeEntityBoundingBoxPlanesUncached(
        float z, const CVector* corners, CVector* dirs,
        float* planes); // 0x5A7BB8
    static void ComputeEntityBoundingBoxSegmentPlanesUncachedAll(
        float z, CEntity& entity, CVector* dirs,
        float* planes); // 0x5A7D54
    static void ComputeEntityBoundingBoxSegmentPlanesUncached(
        const CVector* corners, CVector& centre, CVector* dirs,
        float* planes); // 0x5A7E64
    static void ComputeEntityBoundingSphere(
        const CPed& ped, CEntity& entity,
        CColSphere& sphere); // 0x5A7F3C
    // Returns 0 (no route), 1 (route A) or 2 (route B).
    // mode: 0 = validate both and pick, 1 = force A,
    // other nonzero = force B (TERAMATI).
    static int32 ComputeRouteRoundEntityBoundingBox(
        const CPed& ped, CEntity& entity, const CVector& target,
        CPointRoute& route, int32 mode); // 0x5A80A0
    static int32 ComputeRouteRoundEntityBoundingBox(
        const CPed& ped, const CVector& start, CEntity& entity,
        const CVector& target, CPointRoute& route,
        int32 mode); // 0x5A80DC
    static bool ComputeRouteRoundSphere(
        const CPed& ped, const CColSphere& sphere,
        const CVector& start, const CVector& target,
        CVector& outTarget, CVector& outPoint); // 0x5A92D0
    static bool ComputeClosestSurfacePoint(
        const CPed& ped, CEntity& entity,
        CVector& point); // 0x5A9554
    static bool ComputeClosestSurfacePoint(
        const CVector& vec, CEntity& entity,
        CVector& point); // 0x5A95B4
    static bool ComputeClosestSurfacePoint(
        const CVector& vec, const CVector* corners,
        CVector& point); // 0x5A9604
    static bool GetIsLineOfSightClear(const CPed& ped,
                                      const CVector& target,
                                      CEntity& entity,
                                      float& dist); // 0x5A9868
    static bool GetIsLineOfSightClear(const CVector& start,
                                      const CVector& end,
                                      CEntity& entity); // 0x5A9AE0
    // Returns 0..4 (TERAMATI): 0 height diff, 1 line of sight,
    // 2 water/vertical, 3 ground step, 4 clear.
    static int32 IsWanderPathClear(const CVector& start,
                                   const CVector& target,
                                   float maxHeightDiff,
                                   int32 maxSteps); // 0x5A9B68
    static void ComputeMoveDirToAvoidEntity(
        const CPed& ped, CEntity& entity,
        CVector& dir); // 0x5A9DFC
    static bool CanPedJumpObstacle(const CPed& ped,
                                   const CEntity& entity,
                                   const CVector& vec,
                                   const CVector& vec2); // 0x5A9EF8
    static bool CanPedJumpObstacle(const CPed& ped,
                                   const CEntity& entity); // 0x5AA128
    static bool CanPedTargetPoint(const CPed& ped,
                                  const CVector& point,
                                  bool checkDir); // 0x5AA1C0
    static bool CanPedTargetPed(CPed& ped, CPed& targetPed,
                                bool checkDir); // 0x5AA2A0
    static bool IsInAir(const CPed& ped); // 0x5AA3E0
    static const CPed* GetNearestPed(const CVector& vec); // 0x5AA544
    static void ComputeClearTarget(const CPed& ped,
                                   const CVector& target,
                                   CVector& clearTarget); // 0x5AA608
    static bool LiesInsideBoundingBox(const CPed& ped,
                                      const CVector& vec,
                                      CEntity& entity); // 0x5AA9E0
    static int32 ComputeBuildingHitPoints(
        const CVector& start, const CVector& end); // 0x5AAB3C
    static bool IsEntityBlockingTarget(CEntity* entity,
                                       const CVector& target,
                                       float radius); // 0x5AAB90
};

VALIDATE_SIZE(CPedGeometryAnalyser, 0x1);
