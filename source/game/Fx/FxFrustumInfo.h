#pragma once

#include "FxSphere.h" // FxSphere_c, FxPlane_c (canonical owner)

// FxFrustumInfo_c — canonical owner (original decl
// Effects/fxSystem.h:161, body Effects/fxSystem.cpp). The sole
// ledger symbol, IsCollision at 0x43ECBC (268 bytes), is
// reimplemented in FxFrustumInfo.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF fxSystem.h:161-179): no vtable, no
// base. m_boundingSphere (FxSphere_c) at 0x00, m_planes
// (FxPlane_c[4]) at 0x14, size 0x54. The ctor is artificial/
// implicit in DWARF and has no out-of-line symbol (nm shows
// only IsCollision), so it is defaulted here: it runs
// FxSphere_c's ctor (zeroing m_boundingSphere.
// m_lastPlaneRejected) and leaves m_planes uninitialised.
// DEVIATION (inherited, see FxSphere.h): canonical RwV3d in
// Maths/Quaternion.h carries NSDMI (= 0.0f), so here the ctor
// also zeroes m_boundingSphere.m_center and every plane's
// m_normal; m_radius/m_dist stay uninitialised as in the
// original. Removing the NSDMI restores exact behaviour.
//
// QUIRKS preserved (TERAMATI):
// - Bounding-sphere gate first, strict: distSq >= (bounding
//   radius + sphere radius)^2 returns 0, so exactly tangent
//   spheres do not collide, and m_lastPlaneRejected is NOT
//   updated on this path. It is the inlined
//   FxSphere_c::IsCollision test but with the branch inverted
//   (b.ge), so a NaN distSq/radius sum does NOT return 0
//   here — it falls through to the plane tests (unlike
//   FxSphere_c::IsCollision, which returns 0 on NaN).
// - Planes are then tested starting at
//   sphere->m_lastPlaneRejected & 3, wrapping through all 4
//   (coherence cache, INFERENSI). A plane rejects when
//   dot(m_normal, sphere centre) - m_dist > sphere radius
//   (strict >, so tangent passes; NaN distance/radius never
//   rejects). On rejection the rejecting plane's index
//   (0..3, masked) is stored back into
//   sphere->m_lastPlaneRejected and 0 is returned; on full
//   pass 1 is returned and m_lastPlaneRejected is unchanged,
//   even if it held an out-of-range value (only & 3 is read).
// - Return type is int32 (DWARF), not bool8.
// - Plane distance is accumulated ny*cy + nx*cx + nz*cz -
//   m_dist (fmadd chain), a different rounding order than
//   FxSphere_c::GetDistToPlane; reproduced as-is.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxSystem.h defines its own FxFrustumInfo_c
// stand-in (m_planes as uint8[0x40], ctor declared external —
// DWARF/nm contradict that) plus its own FxSphere_c stand-in,
// and Fx/FxManager.h pulls FxSystem.h in for the embedded
// m_frustumInfo. This header is the canonical owner; replace
// that stand-in with an include of this file at integration.
// tests/test_fx_system.cpp, tests/test_fx_manager.cpp and
// tests/collision_stubs.cpp stub IsCollision (and a ctor that
// does not exist in the original); the real symbol here wins
// over the weak collision_stubs one.

class FxFrustumInfo_c {
public:
    FxSphere_c m_boundingSphere; // 0x00
    FxPlane_c m_planes[4];       // 0x14

    FxFrustumInfo_c() = default; // implicit in original, no symbol

    int32 IsCollision(FxSphere_c* sphere); // 0x43ECBC
};
VALIDATE_SIZE(FxFrustumInfo_c, 0x54);
VALIDATE_OFFSET(FxFrustumInfo_c, m_boundingSphere, 0x0);
VALIDATE_OFFSET(FxFrustumInfo_c, m_planes, 0x14);
