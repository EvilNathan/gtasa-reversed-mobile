#pragma once

#include "../../core/Types.h"

// CCarGenerator — original in Vehicles/cargen.cpp (DWARF decl
// Vehicles/cargen.h:63, size 0x20). All 8 ledger symbols
// reimplemented in CarGenerator.cpp from the arm64 disassembly
// at 0x68F524..0x690560 of the locked target build (SHA-256
// 12527bfd...c6af11). Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked otherwise.
//
// The header lives in Control/ per task scope even though the
// original TU is Vehicles/cargen.cpp (INFERENSI: integrator may
// move it). CTheCarGenerators / CSpecialPlateHandler (same TU,
// 4 + 4 ledger rows) are NOT reversed here; only their data
// symbols are reached by asm label in the .cpp. Inline-only
// DWARF declarations with no ledger symbol (GetX/GetY/GetZ/
// SetX/SetY/SetZ/GetRot/SetRot/GenerateNumber/SetCarModelType/
// GetCarModelType/SetPlayerHasAlreadyOwnedCar/IsUsed) are not
// declared here; their bodies are BELUM TERBUKTI from this
// binary (only the inlined field accesses below are TERAMATI).
//
// Position is fixed point: nX/nY/nZ = trunc(coord * 8), read
// back as n * 0.125f. rot is a byte: trunc(wrapped degrees *
// pi/180 * 256/(2pi)). VisibleModel < 0 means "random model":
// -1 = pick any, <= -2 = -(picked model) cached by
// DoInternalProcessing. Bool8 fields/returns are uint8 (same
// ABI, mangling h, not bool b).

class CCarGenerator {
public:
    int16 VisibleModel;             // 0x00
    uint8 car_remap1;               // 0x02, 0xFF = unset
    uint8 car_remap2;               // 0x03, 0xFF = unset
    int16 nX;                       // 0x04, x * 8
    int16 nY;                       // 0x06, y * 8
    int16 nZ;                       // 0x08, z * 8
    uint8 rot;                      // 0x0A, heading * 256/(2pi)
    uint8 ChanceOfCarAlarm;         // 0x0B, percent
    uint8 ChanceOfCarLocked;        // 0x0C, percent
    uint8 bWaitUntilFarFromPlayer : 1;  // 0x0D bit 0
    uint8 bHighPriority : 1;            // 0x0D bit 1
    uint8 bActive : 1;                  // 0x0D bit 2
    uint8 bPlayerHasAlreadyOwnedCar : 1; // 0x0D bit 3
    uint8 bIgnorePopulationLimit : 1;   // 0x0D bit 4
    uint8 m_pad0D : 3;              // 0x0D bits 5..7, preserved
    uint16 MinDelay;                // 0x0E, unused (TERAMATI)
    uint16 MaxDelay;                // 0x10, unused (TERAMATI)
    uint16 m_pad12;                 // 0x12, never written
    uint32 NextGen;                 // 0x14, CTimer ms
    int16 LatestCarID;              // 0x18, pool handle, -1 none
    uint16 GenerateCount;           // 0x1A, 0xFFFF = infinite
    uint8 m_level;                  // 0x1C
    uint8 m_used;                   // 0x1D
    uint8 m_pad1E[2];               // 0x1E, never written

    uint32 CalcNextGen();           // 0x68F54C, CTimer + 4
    uint8 CheckForBlockage(int32 model); // 0x68FF24, Bool8
    uint8 CheckIfWithinRangeOfAnyPlayers(); // 0x69021C, Bool8

    // Parameter names INFERENSI from the fields they fill;
    // types/const-ness TERAMATI from DWARF.
    void Setup(const float x, const float y, const float z,
               const float heading, const int32 model,
               const int16 remap1, const int16 remap2,
               const uint8 highPriority,
               const uint8 chanceOfAlarm,
               const uint8 chanceOfLocked,
               const uint16 minDelay, const uint16 maxDelay,
               const uint8 level,
               const uint8 ignorePopulationLimit); // 0x690458
    void SwitchOff();               // 0x68F524, GenerateCount = 0
    void SwitchOn();                // 0x68F52C, count = 0xFFFF
    void Process();                 // 0x690100
    void DoInternalProcessing();    // 0x68F560
};

VALIDATE_SIZE(CCarGenerator, 0x20);
VALIDATE_OFFSET(CCarGenerator, VisibleModel, 0x00);
VALIDATE_OFFSET(CCarGenerator, car_remap1, 0x02);
VALIDATE_OFFSET(CCarGenerator, car_remap2, 0x03);
VALIDATE_OFFSET(CCarGenerator, nX, 0x04);
VALIDATE_OFFSET(CCarGenerator, nY, 0x06);
VALIDATE_OFFSET(CCarGenerator, nZ, 0x08);
VALIDATE_OFFSET(CCarGenerator, rot, 0x0A);
VALIDATE_OFFSET(CCarGenerator, ChanceOfCarAlarm, 0x0B);
VALIDATE_OFFSET(CCarGenerator, ChanceOfCarLocked, 0x0C);
VALIDATE_OFFSET(CCarGenerator, MinDelay, 0x0E);
VALIDATE_OFFSET(CCarGenerator, MaxDelay, 0x10);
VALIDATE_OFFSET(CCarGenerator, NextGen, 0x14);
VALIDATE_OFFSET(CCarGenerator, LatestCarID, 0x18);
VALIDATE_OFFSET(CCarGenerator, GenerateCount, 0x1A);
VALIDATE_OFFSET(CCarGenerator, m_level, 0x1C);
VALIDATE_OFFSET(CCarGenerator, m_used, 0x1D);
