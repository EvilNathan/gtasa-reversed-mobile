#pragma once

#include "../../core/Types.h"

// COnscreenTimer — Control/onsctime.cpp in the original (DWARF
// onsctime.h:89, byte_size 0x154; Save/Load in
// SaveLoad/savegame_overlay.cpp). All 13 ledger COnscreenTimer
// symbols plus the 4 COnscreenTimerEntry/COnscreenCounterEntry
// symbols it inlines/calls, reimplemented in OnscreenTimer.cpp from
// the arm64 disassembly of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device A/B test).
//
// Layout/types/offsets are DWARF (TERAMATI) unless marked
// INFERENSI / BELUM TERBUKTI. Bool8 in DWARF is uint8 here (same
// ABI/mangling); plain bool stays bool. Script variables are read
// as int32 at CTheScripts::ScriptSpace + index (byte offset, not
// scaled — TERAMATI).

// DWARF onsctime.h:26, size 0x44 (TERAMATI).
class COnscreenCounterEntry {
public:
    uint32 CounterIndex;         // 0x00 script var offset, 0 = unused
    uint32 CounterIndex2;        // 0x04 second var (display method 2)
    char CounterTextKey[10];     // 0x08
    uint16 CounterDisplayMethod; // 0x12
    char CounterString[42];      // 0x14
    uint8 Counter;               // 0x3E (Bool8) set by ProcessForDisplay
    uint8 bFlashWhenFirstDisplayed; // 0x3F (Bool8)
    uint8 iColour_id;            // 0x40
    uint8 _pad41[3];             // 0x41

    void ProcessForDisplayCounter(uint16 displayMethod); // 0x3DACA0
    void SetColourID(uint8 colourId);                    // 0x3DACF0
    // DWARF onsctime.h:48 declares GetColourID but it has no symbol
    // in the locked build/ledger (inlined only, TERAMATI); defined
    // inline here, BELUM TERBUKTI that no other TU needs it emitted.
    uint8 GetColourID() { return iColour_id; }
};
VALIDATE_SIZE(COnscreenCounterEntry, 0x44);
VALIDATE_OFFSET(COnscreenCounterEntry, CounterIndex, 0x00);
VALIDATE_OFFSET(COnscreenCounterEntry, CounterIndex2, 0x04);
VALIDATE_OFFSET(COnscreenCounterEntry, CounterTextKey, 0x08);
VALIDATE_OFFSET(COnscreenCounterEntry, CounterDisplayMethod, 0x12);
VALIDATE_OFFSET(COnscreenCounterEntry, CounterString, 0x14);
VALIDATE_OFFSET(COnscreenCounterEntry, Counter, 0x3E);
VALIDATE_OFFSET(COnscreenCounterEntry, bFlashWhenFirstDisplayed, 0x3F);
VALIDATE_OFFSET(COnscreenCounterEntry, iColour_id, 0x40);

// DWARF onsctime.h:62, size 0x40 (TERAMATI).
class COnscreenTimerEntry {
public:
    uint32 ClockIndex;      // 0x00 script var offset, 0 = unused
    char ClockTextKey[10];  // 0x04
    char ClockString[42];   // 0x0E
    bool Clock;             // 0x38 set by ProcessForDisplay
    bool bCountDown;        // 0x39
    uint8 _pad3A[2];        // 0x3A
    uint32 SecsToStartBeeping; // 0x3C

    void ProcessForDisplayClock(); // 0x3DAC10
    void Process();                // 0x3DACF8
};
VALIDATE_SIZE(COnscreenTimerEntry, 0x40);
VALIDATE_OFFSET(COnscreenTimerEntry, ClockIndex, 0x00);
VALIDATE_OFFSET(COnscreenTimerEntry, ClockTextKey, 0x04);
VALIDATE_OFFSET(COnscreenTimerEntry, ClockString, 0x0E);
VALIDATE_OFFSET(COnscreenTimerEntry, Clock, 0x38);
VALIDATE_OFFSET(COnscreenTimerEntry, bCountDown, 0x39);
VALIDATE_OFFSET(COnscreenTimerEntry, SecsToStartBeeping, 0x3C);

// DWARF onsctime.h:89, size 0x154 (TERAMATI).
class COnscreenTimer {
public:
    COnscreenTimerEntry TimerEntry[1];     // 0x000
    COnscreenCounterEntry CounterEntry[4]; // 0x040
    uint8 ClockOrCountersToDisplay;        // 0x150 (Bool8)
    uint8 FreezeTimers;                    // 0x151 (Bool8)
    uint8 _pad152[2];                      // 0x152

    void Init();              // 0x3DADBC
    void ProcessForDisplay(); // 0x3DAE30
    void Process();           // 0x3DB098
    void AddClock(uint32 var, char* text, bool countDown); // 0x3DB168
    void AddCounter(uint32 var, uint16 displayMethod, char* text,
                    uint16 counter);                       // 0x3DB1A0
    void AddCounterCounter(uint32 var, uint32 var2, char* text,
                           uint16 counter);                // 0x3DB21C
    void ClearClock(uint32 var);                           // 0x3DB290
    void ClearCounter(uint32 var);                         // 0x3DB2B4
    void SetCounterFlashWhenFirstDisplayed(uint32 var,
                                           uint8 flash);   // 0x3DB338
    void SetClockBeepCountdownSecs(uint32 var, uint32 secs); // 0x3DB37C
    void SetCounterColourID(uint32 var, uint8 colourId);   // 0x3DB390
    void Save(); // 0x57B4FC
    void Load(); // 0x57C4B8
};
VALIDATE_SIZE(COnscreenTimer, 0x154);
VALIDATE_OFFSET(COnscreenTimer, TimerEntry, 0x000);
VALIDATE_OFFSET(COnscreenTimer, CounterEntry, 0x040);
VALIDATE_OFFSET(COnscreenTimer, ClockOrCountersToDisplay, 0x150);
VALIDATE_OFFSET(COnscreenTimer, FreezeTimers, 0x151);
