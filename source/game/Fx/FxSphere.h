#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d (canonical)

// FxSphere_c / FxPlane_c — canonical owner (original decl
// Effects/fxSystem.h:126 / :108, bodies Effects/fxSystem.cpp).
// All 6 ledger FxSphere_c symbols (ctor C1/C2 aliases counted
// separately) are reimplemented in FxSphere.cpp from the arm64
// disassembly at 0x43EC18..0x43ECBC of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b).
//
// Layout (TERAMATI, DWARF): neither class has a vtable or base.
// FxPlane_c is 0x10 (m_normal 0x00, m_dist 0x0C) and declares
// no methods in DWARF / no ledger symbols of its own.
// FxSphere_c is 0x14 (m_center 0x00, m_radius 0x0C,
// m_lastPlaneRejected 0x10).
//
// QUIRKS preserved (TERAMATI):
// - Ctor only zeroes m_lastPlaneRejected; m_center/m_radius
//   are left uninitialised (0x43EC18 is str wzr,[x0,#0x10];
//   ret — NOT a bare ret). DEVIATION (see conflicts): the
//   canonical RwV3d in Maths/Quaternion.h carries NSDMI
//   (= 0.0f), so this reimplementation's ctor also zeroes
//   m_center; m_radius stays uninitialised as in the
//   original. Removing the NSDMI restores exact behaviour.
// - operator new(size, flag): flag != 0 allocates via
//   CMemoryMgr::Malloc(size); flag == 0 allocates from the
//   GLOBAL g_fxMan memory pool (+0x100) with align 4 and the
//   size truncated to int32. The flag's original name/meaning
//   beyond that branch is BELUM TERBUKTI.
// - operator delete always tail-calls CMemoryMgr::Free, even
//   for pool-allocated (flag == 0) memory.
// - IsCollision uses a strict <: exactly tangent spheres do
//   not collide, and a NaN distance/radius yields 0. Negative
//   radii are not sanitised; only the squared sum matters.
// - GetDistToPlane returns dot(m_normal, m_center) - m_dist;
//   m_radius is NOT subtracted, so it is the centre's signed
//   distance (for a unit normal, INFERENSI), not the surface's.
// - No destructor symbol exists in the original; the implicit
//   trivial dtor here matches that.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxSystem.h and Fx/FxSystemBP.h each define
// their own FxSphere_c stand-in (fields only, ctor defaulted
// inline with a "bare ret" comment that the disassembly
// contradicts), and Fx/FxManager.h pulls in FxSystem.h. This
// header is the canonical owner; replace those stand-ins with
// an include of this file at integration. Maths/Quaternion.h
// RwV3d NSDMI (= 0.0f) makes FxSphere_c's ctor zero m_center
// where the original leaves it uninitialised — drop the NSDMI
// at integration if exact ctor behaviour is required (it
// affects every RwV3d member in the tree). FxSystem.h also
// stores FxFrustumInfo_c's planes as uint8[0x40] instead of
// FxPlane_c[4] (same layout).

// FxPlane_c — Effects/fxSystem.h:108 (DWARF size 0x10).
class FxPlane_c {
public:
    RwV3d m_normal; // 0x00
    float m_dist;   // 0x0C
};
VALIDATE_SIZE(FxPlane_c, 0x10);
VALIDATE_OFFSET(FxPlane_c, m_normal, 0x0);
VALIDATE_OFFSET(FxPlane_c, m_dist, 0xC);

// FxSphere_c — Effects/fxSystem.h:126 (DWARF size 0x14).
class FxSphere_c {
public:
    RwV3d m_center;            // 0x00
    float m_radius;            // 0x0C
    int32 m_lastPlaneRejected; // 0x10

    FxSphere_c(); // 0x43EC18 (C1/C2): zeroes m_lastPlaneRejected only

    // 0x43EC20: flag != 0 -> CMemoryMgr::Malloc(size);
    // flag == 0 -> g_fxMan pool GetMem((int32)size, 4)
    static void* operator new(unsigned long size, int32 flag);
    static void operator delete(void* ptr); // 0x43EC48: CMemoryMgr::Free

    uint8 IsCollision(FxSphere_c* other);        // 0x43EC4C, bool8
    float GetDistToPlane(FxPlane_c* plane);      // 0x43EC90
};
VALIDATE_SIZE(FxSphere_c, 0x14);
VALIDATE_OFFSET(FxSphere_c, m_center, 0x0);
VALIDATE_OFFSET(FxSphere_c, m_radius, 0xC);
VALIDATE_OFFSET(FxSphere_c, m_lastPlaneRejected, 0x10);
