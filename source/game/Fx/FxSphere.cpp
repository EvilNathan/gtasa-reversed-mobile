#include "FxSphere.h"

#include <cmath>

#include "../Core/MemoryMgr.h" // CMemoryMgr (canonical, reversed)
#include "FxMemoryPool.h"      // FxMemoryPool_c (canonical, reversed)

// FxSphere_c — see FxSphere.h. Reimplemented from the arm64
// disassembly at 0x43EC18..0x43ECBC of the locked target.
// Status: reversed, NOT verified on device.

// Global FxManager_c (reversed, Fx/FxManager.cpp; its header
// cannot be included here, see FxSphere.h conflicts). Only its
// m_fxMemPool at +0x100 is touched.
extern uint8 g_fxMan[] asm("g_fxMan"); // 0xA06380

FxSphere_c::FxSphere_c() : m_lastPlaneRejected(0) {
    // Original leaves m_center/m_radius uninitialised
    // (TERAMATI); m_radius still is, but RwV3d's NSDMI in
    // Maths/Quaternion.h zeroes m_center before this body
    // runs — documented deviation in FxSphere.h.
}

void* FxSphere_c::operator new(unsigned long size, int32 flag) {
    if (flag != 0)
        return CMemoryMgr::Malloc(size);
    FxMemoryPool_c* pool =
        reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
    return pool->GetMem(static_cast<int32>(size), 4);
}

void FxSphere_c::operator delete(void* ptr) {
    CMemoryMgr::Free(ptr);
}

uint8 FxSphere_c::IsCollision(FxSphere_c* other) {
    const float dx = other->m_center.x - m_center.x;
    const float dy = other->m_center.y - m_center.y;
    const float dz = other->m_center.z - m_center.z;
    // Original order (TERAMATI): fmadd dx*dx + dy*dy, then + dz*dz.
    float distSq = std::fma(dx, dx, dy * dy);
    distSq += dz * dz;
    const float radiusSum = m_radius + other->m_radius;
    // fcmp + cset lt: unordered (NaN) also returns 1 (TERAMATI
    // device A/B); !(a >= b) preserves that, a < b does not.
    return !(distSq >= radiusSum * radiusSum) ? 1 : 0;
}

float FxSphere_c::GetDistToPlane(FxPlane_c* plane) {
    // Original order (TERAMATI): nx*cx + ny*cy, then + nz*cz,
    // then - m_dist. m_radius is not subtracted.
    float dist = std::fma(plane->m_normal.x, m_center.x,
                          plane->m_normal.y * m_center.y);
    dist += plane->m_normal.z * m_center.z;
    return dist - plane->m_dist;
}
