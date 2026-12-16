// Host tests for CDate. No device, no stubs: the class has
// no external dependencies (TERAMATI: no calls/globals in
// any of the six bodies), so nothing needs stubbing here.
#undef NDEBUG
#include <cstdio>

#include "../source/game/Core/Date.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

CDate Make(uint32 sec, uint32 min, uint32 hour, uint32 day,
           uint32 month, uint32 year) {
    CDate d;
    d.Sec = sec;
    d.Min = min;
    d.Hour = hour;
    d.Day = day;
    d.Month = month;
    d.Year = year;
    return d;
}

} // namespace

int main() {
    CHECK(sizeof(CDate) == 0x18);

    // Ctor zeroes every field; two fresh dates are equal and
    // neither less nor greater.
    CDate a;
    CDate b;
    CHECK(a.Sec == 0 && a.Min == 0 && a.Hour == 0 && a.Day == 0 &&
          a.Month == 0 && a.Year == 0);
    CHECK(a == b);
    CHECK(!(a < b));
    CHECK(!(a > b));

    // PopulateDateFields maps arguments in field order
    // Sec, Min, Hour, Day, Month, Year.
    const char sec = 58, min = 59, hour = 23, day = 31, month = 12;
    a.PopulateDateFields(sec, min, hour, day, month, 2004);
    CHECK(a.Sec == 58 && a.Min == 59 && a.Hour == 23 && a.Day == 31 &&
          a.Month == 12 && a.Year == 2004);

    // Quirk: char fields zero-extend (ldrb) — a 0xFF byte is
    // 255, not sign-extended to 0xFFFFFFFF; no validation, so
    // out-of-range values are stored as-is.
    const char ff = static_cast<char>(0xFF);
    const char big = static_cast<char>(200);
    b.PopulateDateFields(ff, big, ff, big, ff, 2005);
    CHECK(b.Sec == 255 && b.Min == 200 && b.Hour == 255 &&
          b.Day == 200 && b.Month == 255 && b.Year == 2005);

    // Quirk: the short year sign-extends (sxth) — a negative
    // year wraps to a huge uint32.
    CDate neg;
    neg.PopulateDateFields(sec, min, hour, day, month, -1);
    CHECK(neg.Year == 0xFFFFFFFFu);
    CDate neg2;
    neg2.PopulateDateFields(sec, min, hour, day, month, -2004);
    CHECK(neg2.Year == static_cast<uint32>(-2004));

    // Lexicographic order, Year most significant down to Sec
    // least: each field decides only when all more
    // significant fields tie, and beats every less
    // significant field maxed out the other way.
    const CDate base = Make(30, 30, 12, 15, 6, 2004);
    CHECK(base == Make(30, 30, 12, 15, 6, 2004));
    CHECK(Make(0, 0, 0, 1, 1, 2005) > base);   // Year wins
    CHECK(Make(59, 59, 23, 31, 12, 2003) < base);
    CHECK(Make(0, 0, 0, 1, 7, 2004) > base);   // Month wins
    CHECK(Make(59, 59, 23, 31, 5, 2004) < base);
    CHECK(Make(0, 0, 0, 16, 6, 2004) > base);  // Day wins
    CHECK(Make(59, 59, 23, 14, 6, 2004) < base);
    CHECK(Make(0, 0, 13, 15, 6, 2004) > base); // Hour wins
    CHECK(Make(59, 59, 11, 15, 6, 2004) < base);
    CHECK(Make(0, 31, 12, 15, 6, 2004) > base); // Min wins
    CHECK(Make(59, 29, 12, 15, 6, 2004) < base);
    CHECK(Make(31, 30, 12, 15, 6, 2004) > base); // Sec decides
    CHECK(Make(29, 30, 12, 15, 6, 2004) < base);

    // > and < are exact mirrors; == is all-fields.
    CHECK((base > a) == (a < base));
    CHECK((base < a) == (a > base));
    CHECK(!(base == a));

    // Unsigned compares: the wrapped negative year is
    // greater than any normal year (and than a less-wrapped
    // one), never less.
    CHECK(neg > base);
    CHECK(!(neg < base));
    CHECK(neg > neg2);
    CHECK(neg2 > base);
    // Same at the low end: Sec 255 beats Sec 58 unsigned.
    CHECK(b > Make(58, 200, 255, 200, 255, 2005));

    // Populate overwrites every field of a dirty object.
    CDate dirty = Make(1, 2, 3, 4, 5, 6);
    dirty.PopulateDateFields(sec, min, hour, day, month, 2004);
    CHECK(dirty == a);

    if (failures == 0)
        std::printf("test_date: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
