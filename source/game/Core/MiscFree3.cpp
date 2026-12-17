// MiscFree3 — see MiscFree3.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// function by function; addresses in comments are the
// original entry points. Status: reversed, NOT verified.
#include "MiscFree3.h"

#include <cmath>
#include <cstring>

#include "../Renderer/CarFXRenderer.h" // RpAtomic layout +
                                       // CCustomCarEnvMapPipeline
#include "Camera.h"                    // CCamera layout
#include "Timer.h"                     // CTimer::m_snTimeInMilliseconds
#include "World.h"                     // CWorld sphere/LOS tests

// 0x38B210: tail-call, data ignored (see header).
RpAtomic* customCarPipelineSetupAtomicCB(RpAtomic* atomic,
                                         void*) {
    return CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(
        atomic);
}

// 0x3CCD20: sphere at the destination first, then LOS.
bool IsTeleportPointValid(const CVector& start,
                          const CVector& end) {
    if (CWorld::TestSphereAgainstWorld(end, 0.35f, nullptr,
                                       true, true, true,
                                       true, true, false))
        return false;
    return CWorld::GetIsLineOfSightClear(
        start, end, true, true, false, true, true, false,
        false);
}

// 0x3E6E94: "_x" ending becomes "_L" (see header).
void ModifyStringLabelForControlSetting(char* label) {
    const int32 len =
        static_cast<int32>(std::strlen(label));
    if (len < 3)
        return;
    if (label[len - 2] == '_')
        label[len - 1] = 'L';
}

// 0x432370: cross-product sign tests in the original
// fnmsub form (std::fmaf), <= 0 inclusive, NaN -> false.
bool DoesLineSegmentIntersect(float x1, float y1, float x2,
                              float y2, float x3, float y3,
                              float x4, float y4) {
    const float c1 = std::fmaf(-(x2 - x1), y3 - y1,
                               (y2 - y1) * (x3 - x1));
    const float c2 = std::fmaf(-(x2 - x1), y4 - y1,
                               (y2 - y1) * (x4 - x1));
    if (!(c1 * c2 <= 0.0f))
        return false;
    const float c3 = std::fmaf(-(y1 - y3), x4 - x3,
                               (x1 - x3) * (y4 - y3));
    const float c4 = std::fmaf(-(y2 - y3), x4 - x3,
                               (x2 - x3) * (y4 - y3));
    return c3 * c4 <= 0.0f;
}

// 0x439B10: clamped projection; fmax/fmin give t = 0 for
// the NaN ratio of a zero-length segment, as fmaxnm/
// fminnm do. Components are re-read after each store.
void FindClosestPtOnLine(RwV3d* out, RwV3d* start,
                         RwV3d* end, RwV3d* point) {
    const float dx = end->x - start->x;
    const float dy = end->y - start->y;
    const float dz = end->z - start->z;
    const float len2 =
        std::fmaf(dx, dx, dy * dy) + dz * dz;
    const float dot =
        std::fmaf(dx, point->x - start->x,
                  dy * (point->y - start->y)) +
        dz * (point->z - start->z);
    const float t =
        std::fmin(std::fmax(dot / len2, 0.0f), 1.0f);
    out->x = std::fmaf(end->x - start->x, t, start->x);
    out->y = std::fmaf(end->y - start->y, t, start->y);
    out->z = std::fmaf(end->z - start->z, t, start->z);
}

// 0x4B4818: decayed-force gate; skip on >=, so a NaN
// force is stored (see header).
void CamShakeNoPos(CCamera* camera, float force) {
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    const float decayed = std::fmax(
        std::fmin(std::fmaf(
                      static_cast<float>(
                          now - camera->m_uiCamShakeStart),
                      -0.001f, camera->m_fCamShakeForce),
                  2.0f),
        0.0f);
    if (!(decayed >= force)) {
        camera->m_fCamShakeForce = force;
        camera->m_uiCamShakeStart = now;
    }
}
