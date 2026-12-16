#pragma once

#include <cstddef>

#include "../Core/PathFind.h" // CNodeRoute (canonical layout)

// CNodeRoute pool allocation — original class in
// Control/Route.h (DWARF decl Route.h:361, size 0x24;
// m_iRouteSize int @0x00 Route.h:500, m_routePoints
// CNodeAddress[8] @0x04 Route.h:501, TERAMATI). The
// canonical layout lives in Core/PathFind.h (reused here,
// not redefined); its inline Clear/Add/Get/GetSize/SetSize
// bodies are INFERENSI there. Both ledger CNodeRoute
// symbols are reimplemented in NodeRoute.cpp from the
// arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11):
// operator new 0x3EF6D8, operator delete 0x3EF75C
// (Pools.h macro in the original, ledger decl
// AndNSight/.../Core/Pools.h). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflict (do not edit PathFind.h from here;
// fix when integrating): Core/PathFind.h's CNodeRoute does
// not declare the pool operator new/delete, and a member
// cannot be declared outside the class, so NodeRoute.cpp
// defines both bodies under their exact mangled names via
// asm labels and this header exposes them as free
// functions. Symbol set is identical to the original
// (TERAMATI, nm: only nwEm/dlEPv, no ctor/dtor/vtable
// symbols — ctors Route.h:365/369 and ~CNodeRoute
// Route.h:373 are declaration-only/inlined in DWARF).
// Until the integrator adds
//   static void* operator new(std::size_t) noexcept;
//   static void operator delete(void*);
// to PathFind.h's CNodeRoute (and converts the definitions
// to member form, dropping the free declarations below),
// `new CNodeRoute` through PathFind.h uses the global
// operator new instead of the pool — BELUM TERBUKTI
// whether any current caller does that.

VALIDATE_OFFSET(CNodeRoute, m_iRouteSize, 0x0);
// VALIDATE_SIZE(CNodeRoute, 0x24) and
// VALIDATE_OFFSET(CNodeRoute, m_routePoints, 0x4) are
// already pinned in Core/PathFind.h.

// 0x3EF6D8: scans CPools::ms_pNodeRoutePool (0xBC3C08,
// GOT reloc TERAMATI) from m_nFreeIndex + 1, wrapping
// once, nullptr when full; size argument ignored, no
// exception (quirks TERAMATI).
void* CNodeRouteOperatorNew(std::size_t size) noexcept
    asm("_ZN10CNodeRoutenwEm");
// 0x3EF75C: marks the slot free only; no null/bounds
// check (quirk TERAMATI).
void CNodeRouteOperatorDelete(void* ptr)
    asm("_ZN10CNodeRoutedlEPv");
