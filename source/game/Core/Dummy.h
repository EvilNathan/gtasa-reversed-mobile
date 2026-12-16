#pragma once

#include <cstddef>

#include "Entity.h" // CEntity
#include "Pools.h"  // CPool<CDummy> / CPools::ms_pDummyPool

// CDummy — original in Core/Dummy.h (DWARF decl Dummy.h:12,
// ctor decl Dummy.h:31) and Core/Dummy.cpp (ctor Dummy.cpp:13).
// All 7 ledger CDummy rows are reimplemented in Dummy.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11): ctor C1/C2 0x4CA468,
// dtor D1/D2 0x4CA4AC, deleting dtor D0 0x4CA4B0, operator
// delete 0x4CA514, operator new 0x4CA55C. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF byte_size 0x60, TERAMATI): CDummy derives from
// CEntity and adds NO members and NO virtuals of its own —
// sizeof(CDummy) == sizeof(CEntity) == 0x60. The vtable
// _ZTV6CDummy @ 0x82FE08 (size 0xC8, address point +0x10,
// TERAMATI from relocations) is the plain CEntity vtable with
// only slots 0/1 replaced by CDummy D2/D0; slots 2..22 are the
// CEntity implementations unchanged. A dummy is therefore a
// bare entity tagged type 5 (see ctor), allocated from the
// dummy pool (CPools::ms_pDummyPool @ 0xBC3BD8, stride 0x60
// TERAMATI in operator new).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Buildings/Building.h defines a minimal stand-in CDummy
//   (same layout, bodies external) because this header had
//   not landed; CDummyObject there derives from it. Its
//   operator new lacks the noexcept the nullptr-on-full
//   return requires (cf. CBuilding there). Replace that
//   stand-in with an include of this header.
// - Objects/Object.h defines its own CDummyObject stand-in
//   derived straight from CEntity; DWARF/Building.h say the
//   real base is CDummy. Dedupe to one definition each.

class CDummy : public CEntity {
public:
    CDummy();           // C1/C2 0x4CA468: CEntity(), SetType(5)
    ~CDummy() override; // D1/D2 0x4CA4AC (tail to CEntity D2),
                        // D0 0x4CA4B0 (+ pool free)

    // Pool allocation (Pools.h macro in the original, ledger
    // decl AndNSight/.../Core/Pools.h): operator new scans
    // CPools::ms_pDummyPool from m_nFreeIndex + 1, wrapping
    // once, and returns nullptr when the pool is full — the
    // size argument is ignored and no exception is thrown
    // (quirks TERAMATI). operator delete only marks the slot
    // free; no null/bounds check (quirk TERAMATI).
    static void* operator new(std::size_t size) noexcept; // 0x4CA55C
    static void operator delete(void* ptr);      // 0x4CA514
};

VALIDATE_SIZE(CDummy, 0x60);
