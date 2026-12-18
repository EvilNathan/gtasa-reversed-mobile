#include "Clock.h"

#include "Timer.h"

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md). GOT relocations resolved every global
// (see Clock.h for addresses); PLT 0x224570 = CStats::IncrementStat.
// daysInMonth contents read from .data at 0x885CC8. Everything below
// is TERAMATI (transcribed); quirks are kept as-is.

uint8 CClock::daysInMonth[12] = {31, 29, 31, 30, 31, 30,
                                 31, 31, 30, 31, 30, 31};
uint32 CClock::ms_nMillisecondsPerGameMinute = 0;
uint32 CClock::ms_nLastClockTick = 0;
uint8 CClock::ms_nGameClockMonths = 0;
uint8 CClock::ms_nGameClockDays = 0;
uint8 CClock::ms_nGameClockHours = 0;
uint8 CClock::ms_nGameClockMinutes = 0;
uint16 CClock::ms_nGameClockSeconds = 0;
uint8 CClock::CurrentDay = 0;
uint8 CClock::ms_Stored_nGameClockMonths = 0;
uint8 CClock::ms_Stored_nGameClockDays = 0;
uint8 CClock::ms_Stored_nGameClockHours = 0;
uint8 CClock::ms_Stored_nGameClockMinutes = 0;
uint16 CClock::ms_Stored_nGameClockSeconds = 0;
uint8 CClock::bClockHasBeenStored = 0;


namespace {

// Shared tail of SetGameClock (0x4C1DF8) and NormaliseGameClock
// (0x4C1F2C), transcribed at register width: the compiler's
// division-by-constant formulas are only equivalent to plain
// /60, %60, /24, %24 inside the ranges the game actually feeds
// them, and the out-of-range behaviour is preserved verbatim.
// Notably hours 24..46 take the t = 23 - hours path while
// hours >= 47 add q = (hours - 24) / 24 extra days, and the
// day limit here is a fixed 31,
// not daysInMonth (unlike Update/OffsetClockByADay).
void NormaliseMinutesHoursDays(uint32 minutes, uint32 hours) {
    if ((minutes & 0xFF) >= 60) {
        const uint32 q = ((minutes - 60) & 0xFF) / 60;
        minutes = (minutes - 60) - 60 * q;
        hours = hours + q + 1;
        CClock::ms_nGameClockMinutes = static_cast<uint8>(minutes);
        CClock::ms_nGameClockHours = static_cast<uint8>(hours);
    }
    uint32 days = CClock::ms_nGameClockDays;
    if ((hours & 0xFF) >= 24) {
        const int32 t = 23 - static_cast<int32>(hours);
        // csel sel, t, -24, hi after cmp (t & 0xFF), 0xE8
        // (TERAMATI 0x4C1E68): t itself when the low byte is
        // > 0xE8 (hours 24..46), else -24 (hours >= 47, where
        // q = (hours - 24) / 24 extra days are added).
        const int32 sel =
            ((static_cast<uint32>(t) & 0xFF) > 0xE8) ? t : -24;
        const uint32 q =
            ((hours + static_cast<uint32>(sel)) & 0xFF) / 24;
        days = days + q + 1;
        hours = hours - 24 * q - 24;
        CClock::ms_nGameClockDays = static_cast<uint8>(days);
        CClock::ms_nGameClockHours = static_cast<uint8>(hours);
    }
    if ((days & 0xFF) > 31) {
        CClock::ms_nGameClockMonths =
            static_cast<uint8>(CClock::ms_nGameClockMonths + 1);
        CClock::ms_nGameClockDays = 1;
    }
    if ((CClock::ms_nGameClockMonths & 0xFF) > 12)
        CClock::ms_nGameClockMonths = 1;
}

}  // namespace

// 0x4C1D18. Starts 12:00 on day 1, month 1, CurrentDay 4.
void CClock::Initialise(uint32 millisecondsPerGameMinute) {
    ms_nMillisecondsPerGameMinute = millisecondsPerGameMinute;
    ms_nGameClockMonths = 1;
    ms_nGameClockDays = 1;
    ms_nGameClockHours = 12;
    ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
    ms_nGameClockMinutes = 0;
    ms_nGameClockSeconds = 0;
    bClockHasBeenStored = 0;
    CurrentDay = 4;
}

// 0x4C1DA0.
void CClock::SetGameClock(uint8 hours, uint8 minutes, uint8 day) {
    ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
    ms_nGameClockHours = hours;
    ms_nGameClockMinutes = minutes;
    if (day != 0) {
        CurrentDay = day;
        ms_nGameClockDays = static_cast<uint8>(ms_nGameClockDays + 1);
    }
    ms_nGameClockSeconds = 0;
    NormaliseMinutesHoursDays(minutes, hours);
}

// 0x4C1EE0.
void CClock::NormaliseGameClock() {
    uint32 minutes = ms_nGameClockMinutes;
    const uint32 seconds = ms_nGameClockSeconds;
    if (seconds >= 60) {
        const uint32 q = ((seconds - 60) & 0xFFFF) / 60;
        minutes = minutes + q + 1;
        ms_nGameClockSeconds =
            static_cast<uint16>((seconds - 60) - 60 * q);
        ms_nGameClockMinutes = static_cast<uint8>(minutes);
    }
    NormaliseMinutesHoursDays(minutes, ms_nGameClockHours);
}

// 0x4C2014.
uint32 CClock::GetGameClockMinutesUntil(uint8 hours, uint8 minutes) {
    uint32 target = hours * 60u + minutes;
    const uint32 now = ms_nGameClockHours * 60u + ms_nGameClockMinutes;
    if (target < now) target += 1440;
    return target - now;
}

// 0x4C2054. Hour granularity only; [from, to), wrapping past
// midnight when from > to. from == to is always false.
bool CClock::GetIsTimeInRange(uint8 fromHour, uint8 toHour) {
    const uint8 hours = ms_nGameClockHours;
    if (fromHour <= toHour) return hours >= fromHour && hours < toHour;
    return hours >= fromHour || hours < toHour;
}

// 0x4C20A4. Advances one game minute when the tick is due, or every
// call while cheat[0x12] is active; cheat[0x3F]/[0x40] freeze the
// minute advance entirely. Seconds are always recomputed from the
// tick remainder (unsigned; per-minute 0 gives 0, as arm64 udiv).
void CClock::Update() {
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    const uint32 last = ms_nLastClockTick;
    const uint32 perMinute = ms_nMillisecondsPerGameMinute;
    const uint8 cheatFast = CCheat::m_aCheatsActive[0x12];

    const bool due =
        cheatFast != 0 ||
        static_cast<int32>(now - last) > static_cast<int32>(perMinute);
    if (due && (CCheat::m_aCheatsActive[0x3F] |
                CCheat::m_aCheatsActive[0x40]) == 0) {
        ms_nLastClockTick = (cheatFast == 0) ? last + perMinute : now;
        ms_nGameClockMinutes =
            static_cast<uint8>(ms_nGameClockMinutes + 1);
        if (ms_nGameClockMinutes >= 60) {
            ms_nGameClockMinutes = 0;
            ms_nGameClockHours =
                static_cast<uint8>(ms_nGameClockHours + 1);
            if (ms_nGameClockHours >= 24) {
                ms_nGameClockHours = 0;
                ms_nGameClockDays =
                    static_cast<uint8>(ms_nGameClockDays + 1);
                CurrentDay = (CurrentDay == 7)
                                 ? 1
                                 : static_cast<uint8>(CurrentDay + 1);
                CStats::IncrementStat(134, 1.0f);
                // Quirk: >= daysInMonth wraps here, so the last day
                // of a month is never reached via Update (contrast
                // OffsetClockByADay, which uses >).
                if (static_cast<uint32>(ms_nGameClockDays) >=
                        daysInMonth[ms_nGameClockMonths - 1] ||
                    ms_nGameClockDays == 0) {  // 255+1 wraps in asm cmp
                    ms_nGameClockDays = 1;
                    ms_nGameClockMonths =
                        (((ms_nGameClockMonths + 1) & 0xFF) > 12)
                            ? 1
                            : static_cast<uint8>(ms_nGameClockMonths + 1);
                }
            }
        }
    }

    const uint32 elapsed = CTimer::m_snTimeInMilliseconds -
                           ms_nLastClockTick;
    ms_nGameClockSeconds = static_cast<uint16>(
        perMinute == 0 ? 0 : (elapsed * 60u) / perMinute);
}

// 0x4C221C. CurrentDay is not stored.
void CClock::StoreClock() {
    ms_Stored_nGameClockMonths = ms_nGameClockMonths;
    ms_Stored_nGameClockDays = ms_nGameClockDays;
    ms_Stored_nGameClockHours = ms_nGameClockHours;
    ms_Stored_nGameClockMinutes = ms_nGameClockMinutes;
    ms_Stored_nGameClockSeconds = ms_nGameClockSeconds;
    bClockHasBeenStored = 1;
}

// 0x4C22A8. Quirk: bClockHasBeenStored is not cleared.
void CClock::RestoreClock() {
    ms_nGameClockMonths = ms_Stored_nGameClockMonths;
    ms_nGameClockDays = ms_Stored_nGameClockDays;
    ms_nGameClockHours = ms_Stored_nGameClockHours;
    ms_nGameClockMinutes = ms_Stored_nGameClockMinutes;
    ms_nGameClockSeconds = ms_Stored_nGameClockSeconds;
}

// 0x4C2324. forward != 0 steps one day ahead, 0 steps back.
void CClock::OffsetClockByADay(uint32 forward) {
    if (forward != 0) {
        ms_nGameClockDays = static_cast<uint8>(ms_nGameClockDays + 1);
        if (ms_nGameClockDays > daysInMonth[ms_nGameClockMonths - 1]) {
            ms_nGameClockDays = 1;
            ms_nGameClockMonths =
                (((ms_nGameClockMonths + 1) & 0xFF) > 12)
                    ? 1
                    : static_cast<uint8>(ms_nGameClockMonths + 1);
        }
        CurrentDay = (((CurrentDay + 1) & 0xFF) > 7)
                         ? 1
                         : static_cast<uint8>(CurrentDay + 1);
    } else {
        ms_nGameClockDays = static_cast<uint8>(ms_nGameClockDays - 1);
        if (ms_nGameClockDays == 0) {
            ms_nGameClockMonths =
                (ms_nGameClockMonths - 1 == 0)
                    ? 12
                    : static_cast<uint8>(ms_nGameClockMonths - 1);
            ms_nGameClockDays = daysInMonth[ms_nGameClockMonths - 1];
        }
        CurrentDay = (CurrentDay - 1 == 0)
                         ? 7
                         : static_cast<uint8>(CurrentDay - 1);
    }
}
