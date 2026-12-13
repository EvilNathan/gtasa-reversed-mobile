#pragma once

#include "../../core/Types.h"

// CClock — Core/Clock.cpp in the original (DWARF Clock.h:12,
// byte_size 1, all-static). All 9 ledger symbols reimplemented in
// Clock.cpp from the arm64 disassembly at 0x4C1D18..0x4C241C.
// Status: reversed, NOT yet verified on device.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types from DWARF where checked
// (ms_nMillisecondsPerGameMinute uint32, ms_nGameClockSeconds
// uint16, CurrentDay uint8, daysInMonth uint8[12]) and from access
// width elsewhere (INFERENSI).

// External game globals/functions touched by CClock::Update.
// Declared here until CCheat/CStats are reversed; m_aCheatsActive is
// also defined in Clock.cpp so host tests can drive the cheat gates.
class CCheat {
public:
    static uint8 m_aCheatsActive[111];  // libGTASA+0x9768E0, size 111
};

class CStats {
public:
    // libGTASA+0x4FAED0, called via PLT 0x224570 as
    // IncrementStat(134, 1.0f) on day rollover in CClock::Update.
    // NOT defined in this repo — host test provides a stub.
    static void IncrementStat(uint16 stat, float value);
};

class CClock {
public:
    static uint8 daysInMonth[12];                 // libGTASA+0x885CC8 (.data)
    static uint32 ms_nMillisecondsPerGameMinute;  // libGTASA+0xBBBC10
    static uint32 ms_nLastClockTick;              // libGTASA+0xBBBC14
    static uint8 ms_nGameClockMonths;             // libGTASA+0xBBBC18
    static uint8 ms_nGameClockDays;               // libGTASA+0xBBBC19
    static uint8 ms_nGameClockHours;              // libGTASA+0xBBBC1A
    static uint8 ms_nGameClockMinutes;            // libGTASA+0xBBBC1B
    static uint16 ms_nGameClockSeconds;           // libGTASA+0xBBBC1C
    static uint8 CurrentDay;                      // libGTASA+0xBBBC1E (1..7)
    static uint8 ms_Stored_nGameClockMonths;      // libGTASA+0xBBBC1F
    static uint8 ms_Stored_nGameClockDays;        // libGTASA+0xBBBC20
    static uint8 ms_Stored_nGameClockHours;       // libGTASA+0xBBBC21
    static uint8 ms_Stored_nGameClockMinutes;     // libGTASA+0xBBBC22
    static uint16 ms_Stored_nGameClockSeconds;    // libGTASA+0xBBBC24
    static uint8 bClockHasBeenStored;             // libGTASA+0xBBBC26

    static void Initialise(uint32 millisecondsPerGameMinute);
    // Third argument (INFERENSI name): if nonzero, days++ and
    // CurrentDay := day before normalising (TERAMATI 0x4C1DD4).
    static void SetGameClock(uint8 hours, uint8 minutes, uint8 day);
    static void NormaliseGameClock();
    static uint32 GetGameClockMinutesUntil(uint8 hours, uint8 minutes);
    static bool GetIsTimeInRange(uint8 fromHour, uint8 toHour);
    static void Update();
    static void StoreClock();
    static void RestoreClock();
    static void OffsetClockByADay(uint32 forward);
};

VALIDATE_SIZE(CClock, 0x1);
