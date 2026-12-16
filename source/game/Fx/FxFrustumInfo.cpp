#include "FxFrustumInfo.h"

// FxFrustumInfo_c — see FxFrustumInfo.h. Reimplemented from
// the arm64 disassembly at 0x43ECBC..0x43ECC8 of the locked
// target. Status: reversed, NOT verified on device.
// No external calls: the bounding-sphere and plane tests are
// inlined in the original (FxSphere_c::IsCollision /
// GetDistToPlane), reproduced inline here to keep their exact
// branch sense and accumulation order (see header quirks).

int32 FxFrustumInfo_c::IsCollision(FxSphere_c* sphere) {
    const float dx = sphere->m_center.x - m_boundingSphere.m_center.x;
    const float dy = sphere->m_center.y - m_boundingSphere.m_center.y;
    const float dz = sphere->m_center.z - m_boundingSphere.m_center.z;
    // Original order (TERAMATI): dx*dx + dy*dy, then + dz*dz.
    float distSq = dx * dx + dy * dy;
    distSq += dz * dz;
    const float radiusSum = m_boundingSphere.m_radius + sphere->m_radius;
    // b.ge: NaN comparisons fall through to the plane tests.
    if (distSq >= radiusSum * radiusSum)
        return 0;

    // Start at the last rejecting plane, wrapping over all 4.
    // uint32 arithmetic mirrors the original 32-bit adds/ands
    // (no signed overflow for extreme m_lastPlaneRejected).
    const uint32 start =
        static_cast<uint32>(sphere->m_lastPlaneRejected);
    for (uint32 i = 0; i < 4; ++i) {
        const uint32 index = (start + i) & 3;
        const FxPlane_c& plane = m_planes[index];
        // Original order (TERAMATI): ny*cy, + nx*cx, + nz*cz,
        // then - m_dist. m_radius is compared, not subtracted.
        float dist = plane.m_normal.y * sphere->m_center.y;
        dist += plane.m_normal.x * sphere->m_center.x;
        dist += plane.m_normal.z * sphere->m_center.z;
        dist -= plane.m_dist;
        if (dist > sphere->m_radius) {
            sphere->m_lastPlaneRejected = static_cast<int32>(index);
            return 0;
        }
    }
    return 1;
}
