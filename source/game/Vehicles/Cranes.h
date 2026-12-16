#pragma once

#include "../../core/Types.h"

class CVehicle;

// CCranes — original in Vehicles/cranes.cpp (DWARF decl
// Vehicles/cranes.h:89, byte_size 0x01, no instance members, no
// vtable). All 6 ledger CCranes rows reimplemented in Cranes.cpp
// from the arm64 disassembly at 0x690878..0x69089C of the locked
// target build (libGTASA.so SHA-256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// QUIRK (TERAMATI, the whole class): in this build every emitted
// CCranes function is an empty stub — the cranes.cpp compile unit
// spans only 0x690878..0x6908A0 and contains nothing else.
// InitCranes/UpdateCranes/Save are a bare `ret` (Save writes
// nothing and does not touch *size, not even to zero it), and the
// three IsThisCar* queries are `mov w0, wzr; ret`, i.e. always
// false for any arguments, including a null vehicle. Why the
// bodies were stubbed out in the mobile build is BELUM TERBUKTI
// (INFERENSI: cranes cut/disabled on mobile); the stub behaviour
// above is what is preserved, not the PC crane logic.
//
// DWARF also declares (cranes.h:92..115) statics aCranes
// (CCrane[8]), NumCranes and CarsCollectedMilitaryCrane (Int32)
// and methods AddThisOneCrane, ActivateCrane, DeActivateCrane,
// FindNumCarsDroppedOff, DoesMilitaryCraneHaveThisOneAlready,
// RegisterCarForMilitaryCrane and
// HaveAllCarsBeenCollectedByMilitaryCrane, but NONE of those
// symbols exist in the locked binary (nm: only the 6 functions
// below; CCrane itself is only forward-declared in DWARF), so
// they are deliberately NOT declared here — declaring them would
// invent undefined references with no layout to pin. Parameter
// names are INFERENSI (DWARF carries no parameter names).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Core/PlayerInfo.cpp and
// Vehicles/CarCtrl.cpp each declare a local shadow CCranes with
// one of the IsThisCar* methods, and Core/Game.cpp reaches
// InitCranes/UpdateCranes via asm aliases; replace all three
// with this header. tests/collision_stubs.cpp carries weak inert
// stubs for InitCranes/UpdateCranes/IsThisCarBeingCarriedByAny-
// Crane/IsThisCarBeingTargettedByAnyCrane; the strong definitions
// in Cranes.cpp win once linked.
//
// Out of scope for this batch (separate ledger row, class empty):
// the free function CranesLoad(uint8*, uint32) at 0x69089C is
// likewise a bare `ret`; it is NOT defined here.

class CCranes {
public:
    static void InitCranes();   // 0x690878, cranes.h:97
    static bool IsThisCarPickedUp(float x, float y,
                                  CVehicle* vehicle); // 0x69087C, :117
    static void UpdateCranes(); // 0x690884, cranes.h:101
    static bool IsThisCarBeingCarriedByAnyCrane(
        CVehicle* vehicle);    // 0x690888, cranes.h:119
    static bool IsThisCarBeingTargettedByAnyCrane(
        CVehicle* vehicle);    // 0x690890, cranes.h:121
    static void Save(uint8* data, uint32* size); // 0x690898, :123
};
VALIDATE_SIZE(CCranes, 0x1);
