#include "Date.h"

// Reimplemented from arm64 disassembly of the locked target
// build (TERAMATI, no external calls or globals in any body):
//   CDate()            0x5D3EBC (12 bytes: stp xzr,xzr,[x0,#8]
//                      + str xzr,[x0] — zeroes all 0x18 bytes)
//   operator>          0x5D3EC8 (172 bytes)
//   operator<          0x5D3F74 (172 bytes)
//   operator==         0x5D4020 (112 bytes)
//   PopulateDateFields 0x5D4090 (48 bytes)
//
// The three operators compare Year, Month, Day, Hour, Min,
// Sec in that order (offsets 0x14 down to 0x00), each as
// uint32: operator> falls through on b.ls (unsigned <=) and
// bails to false on b.ne, operator< mirrors it with b.hs
// (unsigned >=), operator== bails on the first b.ne. So the
// first differing field, most significant first, decides.
//
// PopulateDateFields quirks (TERAMATI): the five char refs
// are read with ldrb and stored as-is, i.e. zero-extended
// bytes 0..255 regardless of char signedness; the short year
// goes through sxth, i.e. it is sign-extended before the
// 32-bit store, so Year = (uint32)(int32)year and a negative
// year wraps to a huge value that then wins every unsigned
// comparison. Nothing is range-checked or normalised.

CDate::CDate() : Sec(0), Min(0), Hour(0), Day(0), Month(0), Year(0) {}

void CDate::PopulateDateFields(const char& sec, const char& min,
                               const char& hour, const char& day,
                               const char& month, const short year) {
    Sec = static_cast<uint8>(sec);
    Min = static_cast<uint8>(min);
    Hour = static_cast<uint8>(hour);
    Day = static_cast<uint8>(day);
    Month = static_cast<uint8>(month);
    Year = static_cast<uint32>(static_cast<int32>(year));
}

bool CDate::operator>(const CDate& other) const {
    if (Year != other.Year)
        return Year > other.Year;
    if (Month != other.Month)
        return Month > other.Month;
    if (Day != other.Day)
        return Day > other.Day;
    if (Hour != other.Hour)
        return Hour > other.Hour;
    if (Min != other.Min)
        return Min > other.Min;
    return Sec > other.Sec;
}

bool CDate::operator<(const CDate& other) const {
    if (Year != other.Year)
        return Year < other.Year;
    if (Month != other.Month)
        return Month < other.Month;
    if (Day != other.Day)
        return Day < other.Day;
    if (Hour != other.Hour)
        return Hour < other.Hour;
    if (Min != other.Min)
        return Min < other.Min;
    return Sec < other.Sec;
}

bool CDate::operator==(const CDate& other) const {
    return Year == other.Year && Month == other.Month &&
           Day == other.Day && Hour == other.Hour &&
           Min == other.Min && Sec == other.Sec;
}
