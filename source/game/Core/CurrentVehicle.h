#pragma once

#include "../../core/Types.h"

class CVehicle;

// CCurrentVehicle — original in Core/user.h (DWARF decl
// user.h:35, member user.h:38, methods user.h:41-44) and
// Core/user.cpp (ctor user.cpp:214). All 5 ledger
// CCurrentVehicle rows are reimplemented in CurrentVehicle.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting): ctor C1/C2 0x504BBC (one body, two symbols),
// Init 0x504BC4, Process 0x504BCC, Display 0x504C40. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF byte_size 0x08, TERAMATI): a single
// CVehicle* at +0x00, no vtable, no other members. The sole
// instance in the original is the static
// CUserDisplay::CurrentVehicle @ 0xBDC728 (TERAMATI, nm);
// CUserDisplay itself is not declared here (no canonical
// header yet — BELUM TERBUKTI integration point, see
// CurrentVehicle.cpp).
//
// Behaviour summary (TERAMATI): Process() refreshes
// pCurrentVehicle from the focused player's ped (only while
// its bInVehicle flag is set) and pushes the vehicle's game
// name through TheText into CHud::SetVehicleName, or nullptr
// when there is no current vehicle. Display() re-pushes the
// name for the already-stored vehicle (or nullptr) without
// re-reading the ped. Quirks are preserved in the .cpp.

class CCurrentVehicle {
public:
    // 0x00. Private in DWARF (no accessibility attr, TERAMATI);
    // exposed here like the other reversed classes so
    // VALIDATE_OFFSET and integrators can reach it — layout
    // and mangling are unaffected.
    CVehicle* pCurrentVehicle;

    CCurrentVehicle(); // C1/C2 0x504BBC: inlines Init()
    void Init();       // 0x504BC4: pCurrentVehicle = nullptr
    void Process();    // 0x504BCC
    void Display();    // 0x504C40
};

VALIDATE_SIZE(CCurrentVehicle, 0x8);
VALIDATE_OFFSET(CCurrentVehicle, pCurrentVehicle, 0x0);
