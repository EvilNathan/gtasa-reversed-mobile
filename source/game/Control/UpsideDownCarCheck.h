#pragma once

#include "../../core/Types.h"

class CVehicle;

// CUpsideDownCarCheck + upsidedown_car_data — original in
// Control/script.cpp (DWARF decl Control/script.h:317/:325).
// All 8 ledger symbols reimplemented in UpsideDownCarCheck.cpp
// from the arm64 disassembly at 0x3F0940..0x3F0EBC of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless
// marked otherwise.
//
// One instance lives inside CTheScripts::UpsideDownCars
// (0x30 bytes); Scripts/TheScripts.cpp, Task/TaskCarUtils.cpp
// etc. still carry placeholder declarations / asm-label calls —
// dedupe those when integrating this header there. Cars and
// IsCarUpsideDown(int) are private in the original (no DWARF
// accessibility attribute before line 333's public); they are
// public here for tests, layout/mangling unaffected. Return
// type Bool8 = uint8 (DWARF), not bool.

struct upsidedown_car_data {
    int32 CarID;            // 0x00, pool handle, -1 = empty
    uint32 UpsideDownTimer; // 0x04, ms accumulated upside down
};

VALIDATE_SIZE(upsidedown_car_data, 0x08);
VALIDATE_OFFSET(upsidedown_car_data, CarID, 0x00);
VALIDATE_OFFSET(upsidedown_car_data, UpsideDownTimer, 0x04);

class CUpsideDownCarCheck {
public:
    upsidedown_car_data Cars[6]; // 0x00

    // 0x3F0A08. No handle validation at all: pool storage is
    // indexed by handle>>8 directly (quirk, see .cpp).
    uint8 IsCarUpsideDown(int32 carId);
    uint8 IsCarUpsideDown(const CVehicle* vehicle); // 0x3F0AC4
    void Init();                                    // 0x3F0940
    void UpdateTimers();                            // 0x3F0B4C
    uint8 AreAnyCarsUpsideDown();                   // 0x3F0CA0
    // No duplicate check, no pool validation (TERAMATI).
    void AddCarToCheck(int32 carId);                // 0x3F0D28
    void RemoveCarFromCheck(int32 carId);           // 0x3F0DB0, all matches
    uint8 HasCarBeenUpsideDownForAWhile(int32 carId); // 0x3F0E2C, first match
};

VALIDATE_SIZE(CUpsideDownCarCheck, 0x30);
VALIDATE_OFFSET(CUpsideDownCarCheck, Cars, 0x00);
