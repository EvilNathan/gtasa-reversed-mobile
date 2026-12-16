#pragma once

#include <cstddef>

#include "../Core/Pools.h"  // CPool<CPointRoute> / ms_pPointRoutePool
#include "../Core/Vector.h" // CVector

// CPointRoute — original in Control/Route.h (DWARF decl
// Route.h:9, byte_size 0x64, TERAMATI). Both ledger symbols
// are reimplemented in PointRoute.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11): operator new 0x3EF530,
// operator delete 0x3EF5B4. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF, TERAMATI): m_iRouteSize int +0x00
// (Route.h:168), m_routePoints CVector[8] +0x04
// (Route.h:169). No vtable, no base class. The rest of
// the Route.h API (ctor Route.h:15, copy ctor :19, dtor
// :23, operator= :25, operator== :39, operator!= :57,
// From :62, Clear :74, Add :81, Insert :93, Get :112,
// GetSize :121, SetSize :128, Reverse :139, Remove :153)
// is inline-only in the original — no out-of-line symbol
// exists (TERAMATI, nm: only the 2 pool operators) — so
// only the default ctor is mirrored inline below; the
// other bodies stay with their call sites until a batch
// owns them. The inlined ctor only stores m_iRouteSize = 0
// and leaves the points stale (TERAMATI, e.g. 0x452160);
// here CVector's default member initialisers also zero
// the points, a benign divergence of the canonical
// CVector header.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - Task/TaskComplexFollowNodeRoute.h defines its own
//   CPointRoute (same DWARF layout/names, operator
//   new/delete declared external); Peds/
//   PedGeometryAnalyser.h defines another with different
//   member names (m_nNumPoints/m_aPoints) and no pool
//   operators. Neither can be included with this header;
//   replace both with an include of this one.
// - tests/collision_stubs.cpp weak-stubs both symbols
//   (stub_fnr__3/__4); the strong definitions in
//   PointRoute.cpp win over them.

class CPointRoute {
public:
    int32 m_iRouteSize;       // 0x00
    CVector m_routePoints[8]; // 0x04

    CPointRoute() : m_iRouteSize(0) {} // Route.h:15, inlined

    // Pool allocation (Pools.h macro in the original,
    // ledger decl AndNSight/.../Core/Pools.h; DWARF decl
    // Route.h:31/:32): operator new scans
    // CPools::ms_pPointRoutePool (0xBC3BF8, TERAMATI from
    // the GOT relocation) from m_nFreeIndex + 1, wrapping
    // once, and returns nullptr when the pool is full —
    // the size argument is ignored and no exception is
    // thrown (quirks TERAMATI). operator delete only
    // marks the slot free; no null/bounds check (quirk
    // TERAMATI).
    static void* operator new(std::size_t size) noexcept; // 0x3EF530
    static void operator delete(void* ptr);               // 0x3EF5B4
};

VALIDATE_SIZE(CPointRoute, 0x64);
VALIDATE_OFFSET(CPointRoute, m_iRouteSize, 0x0);
VALIDATE_OFFSET(CPointRoute, m_routePoints, 0x4);
