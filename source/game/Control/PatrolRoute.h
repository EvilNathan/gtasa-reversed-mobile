#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CPatrolRoute — original in Control/Route.h (DWARF decl
// Route.h:178, size 0x1A4). All 4 ledger CPatrolRoute symbols
// are reimplemented in PatrolRoute.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11): operator new 0x3EF604,
// operator delete 0x3EF688, ~CPatrolRoute D2 0x63E154,
// Reverse 0x63E158. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The default/copy constructors have no out-of-line symbol
// (inlined in the original, TERAMATI: DWARF Route.h:187/196,
// inlined instances in TaskGoTo.cpp); they are not declared
// here, so the implicit ones apply. Note the implicit
// default constructor does NOT reproduce the original
// inline body (m_iRouteSize = 0, both anim strings of every
// descriptor emptied, route points untouched — TERAMATI via
// the inlined instance; cf. InitRoute in
// TaskComplexFollowPatrolRoute.cpp). BELUM TERBUKTI whether
// any caller relies on that initialisation through this
// header.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/TaskComplexFollowPatrolRoute.h defines its own
//   minimal CPatrolRoute and CAnimNameDescriptor (same
//   layout, bodies external via asm labels); the two headers
//   cannot be included in one TU. Replace those definitions
//   with an include of this header. Its local/static
//   CPatrolRoute objects will then reference the complete
//   destructor D1, which the original binary does not have
//   (only weak D2, TERAMATI) — see the destructor note below.
// - Core/Pools.h only forward-declares CPatrolRoute and
//   typedefs CPatrolRoutePool = CPool<CPatrolRoute>;
//   including it together with this header is fine.

// CAnimNameDescriptor (DWARF Task/TaskAnims.h:15, size 0x28,
// TERAMATI; layout as in TaskComplexFollowPatrolRoute.h).
class CAnimNameDescriptor {
public:
    char m_animName[24];      // 0x00
    char m_animGroupName[16]; // 0x18
};
VALIDATE_SIZE(CAnimNameDescriptor, 0x28);
VALIDATE_OFFSET(CAnimNameDescriptor, m_animName, 0x0);
VALIDATE_OFFSET(CAnimNameDescriptor, m_animGroupName, 0x18);

class CPatrolRoute {
public:
    int32 m_iRouteSize;              // 0x000
    CAnimNameDescriptor m_anims[8];  // 0x004
    CVector m_routePoints[8];        // 0x144

    // D2 only in the original (weak, bare ret at 0x63E154,
    // TERAMATI; no D1/D0 symbol). Declared here and defined
    // as D2 only in PatrolRoute.cpp, so destroying a
    // CPatrolRoute through the normal complete-destructor
    // path does not link — as in the original, where the
    // destructor is only ever reached as a base/member
    // subobject destructor (INFERENSI).
    ~CPatrolRoute(); // D2 0x63E154

    // Pool allocation (Pools.h macro in the original, ledger
    // decl AndNSight/.../Core/Pools.h): operator new scans
    // CPools::ms_pPatrolRoutePool from m_nFreeIndex + 1,
    // wrapping once, and returns nullptr when the pool is
    // full — the size argument is ignored and no exception
    // is thrown (quirks TERAMATI). operator delete only
    // marks the slot free; no null/bounds check (quirk
    // TERAMATI).
    static void* operator new(std::size_t size) noexcept; // 0x3EF604
    static void operator delete(void* ptr);               // 0x3EF688

    // Reverses the first m_iRouteSize route points and anim
    // descriptors in place (pairwise swap i <-> size-1-i).
    // No-op when m_iRouteSize < 2; no cap at 8 (quirk
    // TERAMATI). Anim strings are swapped with strcpy, not
    // by copying the whole descriptor (quirk TERAMATI).
    void Reverse(); // 0x63E158
};
VALIDATE_SIZE(CPatrolRoute, 0x1A4);
VALIDATE_OFFSET(CPatrolRoute, m_iRouteSize, 0x0);
VALIDATE_OFFSET(CPatrolRoute, m_anims, 0x4);
VALIDATE_OFFSET(CPatrolRoute, m_routePoints, 0x144);
