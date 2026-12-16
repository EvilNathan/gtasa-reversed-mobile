#pragma once

#include "../../core/Types.h"

// CDate — original in SaveLoad/GenericGameStorage.h (DWARF decl
// GenericGameStorage.h:268, byte_size 0x18, members :271-276,
// methods :278-285; definitions GenericGameStorage.cpp, ctor
// :115) and reimplemented in Date.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified before starting). All 6 ledger
// CDate symbols: ctor C1/C2 0x5D3EBC (one body, two symbols),
// operator> 0x5D3EC8, operator< 0x5D3F74, operator== 0x5D4020,
// PopulateDateFields 0x5D4090. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Layout (TERAMATI): six public UInt32 members (DWARF typedef
// UInt32 = unsigned int, Core/dma.h:97; uint32 here), no
// vtable, no padding. Field order is Sec..Year, but the
// comparison operators walk it in reverse (Year first, Sec
// last) with unsigned compares (b.ls/b.hs), i.e. plain
// lexicographic date-time order. There are no >=, <= or !=
// symbols in the original (TERAMATI, nm), so none are declared
// here.

class CDate {
public:
    uint32 Sec;   // 0x00
    uint32 Min;   // 0x04
    uint32 Hour;  // 0x08
    uint32 Day;   // 0x0C
    uint32 Month; // 0x10
    uint32 Year;  // 0x14

    CDate(); // 0x5D3EBC: zeroes all six fields

    // 0x5D4090. Arguments land in field order Sec, Min, Hour,
    // Day, Month, Year (TERAMATI store offsets); the DWARF
    // formal parameters are unnamed, so the names here are
    // INFERENSI from that mapping. Quirks kept (see Date.cpp):
    // each char is loaded with ldrb, so it zero-extends (a
    // 0xFF byte becomes 255, never sign-extended), while the
    // short year is sign-extended (sxth), so a negative year
    // becomes a huge uint32 and compares greater than any
    // normal year. No range validation anywhere.
    void PopulateDateFields(const char& sec, const char& min,
                            const char& hour, const char& day,
                            const char& month, const short year);

    bool operator<(const CDate& other) const;  // 0x5D3F74
    bool operator>(const CDate& other) const;  // 0x5D3EC8
    bool operator==(const CDate& other) const; // 0x5D4020
};

VALIDATE_SIZE(CDate, 0x18);
VALIDATE_OFFSET(CDate, Sec, 0x00);
VALIDATE_OFFSET(CDate, Min, 0x04);
VALIDATE_OFFSET(CDate, Hour, 0x08);
VALIDATE_OFFSET(CDate, Day, 0x0C);
VALIDATE_OFFSET(CDate, Month, 0x10);
VALIDATE_OFFSET(CDate, Year, 0x14);
