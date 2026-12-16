#pragma once

#include "Object.h" // CObject (canonical base, incl. CPhysical/CEntity)

// CProjectile — original in Objects/Projectile.cpp (DWARF decl
// Objects/Projectile.h:11, size 0x1F8). All 5 ledger CProjectile
// rows (C1/C2 alias pair, D1/D2 alias pair, D0) are reimplemented
// in Projectile.cpp from the arm64 disassembly of the locked
// target build (ctor 0x54093C, D1/D2 0x5409D4, D0 0x5409D8).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout TERAMATI: public CObject at offset 0, NO data members of
// its own (DWARF class DIE has only the inheritance, ctor and
// dtor children), so sizeof == sizeof(CObject) == 0x1F8 and pool
// allocation inherits CObject::operator new/delete (stride 0x220
// quirk, see Object.h). The only virtual is the destructor
// (slot 0); every other vtable slot is inherited unchanged —
// TERAMATI from the _ZTV11CProjectile relocations (0x830470,
// size 0xD0): slots point at CPhysical/CObject/CEntity bodies,
// including slot 23 CPhysical::ProcessEntityCollision, which the
// CPhysical stand-in in Object.h does not declare yet
// (integration conflict, see below).
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - Weapons/ProjectileInfo.h carries a stand-in definition of
//   this class (same base/size/ctor/dtor); replace it with an
//   include of this header.
// - Object.h's minimal CPhysical stand-in lacks the slot-23
//   virtual ProcessEntityCollision (real Core/Physical.h has it
//   but cannot be included together with Object.h), so the
//   vtable emitted from Projectile.cpp has 23 slots vs the
//   original 24 until Object.h switches to Core/Physical.h.
// - The original binary has no RTTI (_ZTI11CProjectile absent);
//   host tests are built -fno-rtti to match.

class CProjectile : public CObject {
public:
    CProjectile(int32 nModelIndex); // C1/C2 0x54093C
    ~CProjectile() override;        // D1/D2 0x5409D4, D0 0x5409D8
};

VALIDATE_SIZE(CProjectile, 0x1F8);
