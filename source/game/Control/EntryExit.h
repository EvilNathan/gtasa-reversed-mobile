#pragma once

#include "EntryExitManager.h" // CEntryExit layout (0x40, DWARF
                              // entryexits.h:61), CRect, manager

// CEntryExit — original in Control/entryexits.cpp (DWARF decl
// entryexits.h:61, size 0x40, no vtable). All 11 ledger
// CEntryExit symbols are reimplemented in EntryExit.cpp from
// the arm64 disassembly of the locked target build
// (0x3CA600..0x3CCC68). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout lives in EntryExitManager.h (VALIDATE_SIZE/OFFSET
// there) and is reused, not duplicated. That header declares
// four of the eleven methods (IsInArea, TransitionStarted,
// TransitionFinished, GetPositionRelativeToOutsideWorld) plus
// the three statics; those are defined as members in
// EntryExit.cpp. The remaining seven methods cannot be added
// to the already-defined class from here, so they are declared
// below as free functions carrying the original mangled name
// via asm label (first parameter is `this`). Integration
// conflict: move these seven declarations into the class in
// EntryExitManager.h and drop the asm labels / explicit self
// parameter; symbol names stay identical.
//
// Declared in DWARF (entryexits.h:83/89 + implicit ctor) but
// with NO symbol in the locked build (inlined at call sites,
// TERAMATI); declared only, deliberately not defined so no
// extra symbols appear. BELUM TERBUKTI bodies:
//   void CEntryExit::SetFlag(uint16 flag);
//   void CEntryExit::GetCentre(CVector& centre);
//   CEntryExit::CEntryExit();
//
// Flag bits TERAMATI from the bodies below (names INFERENSI
// where not already in EntryExitManager.h): 0x0001 rubbish
// visible, 0x0002, 0x0008 shop, 0x0010 shop loaded, 0x0020 /
// 0x0040 vehicle entry allowed (type 0 / type 9), 0x0100,
// 0x0200, 0x0400 random hours, 0x0800 no on-foot entry, 0x1000
// burglary, 0x2000 transition in progress, 0x4000 enabled,
// 0x8000 delete after use.

class CPed;

// 0x3CC2FC. Null when the spawn point is outdoors
// (areacode 0) or this title is empty; the entry below the
// stack top when the top is the spawn point, else this
// (TERAMATI).
CEntryExit* CEntryExit_GetEntryExitToDisplayNameOf(CEntryExit* self)
    asm("_ZN10CEntryExit27GetEntryExitToDisplayNameOfEv");
// 0x3CC368. Requests objects toward the *spawn point* (not
// this) along this->spawnrot, range 0x20 (TERAMATI quirk).
void CEntryExit_RequestObjectsInFrustum(CEntryExit* self)
    asm("_ZN10CEntryExit23RequestObjectsInFrustumEv");
// 0x3CC46C. Title-matched ped model slots; outdoors
// (currArea 0) removes dodgy peds instead (TERAMATI).
void CEntryExit_RequestAmbientPeds(CEntryExit* self)
    asm("_ZN10CEntryExit18RequestAmbientPedsEv");
// 0x3CC58C. Indoors populates ambient peds (casino titles
// force 40), outdoors creates waiting coppers (TERAMATI).
void CEntryExit_GenerateAmbientPeds(CEntryExit* self,
                                    const CVector& pos)
    asm("_ZN10CEntryExit19GenerateAmbientPedsERK7CVector");
// 0x3CC6E8. Starts from ms_spawnPoint's spawn (not this);
// rings of 8 probes at radius 1.25 then 2.0 (TERAMATI).
void CEntryExit_FindValidTeleportPoint(CEntryExit* self, CVector& pos)
    asm("_ZN10CEntryExit22FindValidTeleportPointER7CVector");
// 0x3CC900. Warps group members to formation offsets around
// the leader; first unplaceable member aborts the rest
// (TERAMATI quirk).
void CEntryExit_WarpGangWithPlayer(CEntryExit* self, CPed* ped)
    asm("_ZN10CEntryExit18WarpGangWithPlayerEP4CPed");
// 0x3CCC68. Marks the held stealable object stolen / sets
// its area code from ms_spawnPoint (TERAMATI).
void CEntryExit_ProcessStealableObjects(CEntryExit* self, CPed* ped)
    asm("_ZN10CEntryExit23ProcessStealableObjectsEP4CPed");
