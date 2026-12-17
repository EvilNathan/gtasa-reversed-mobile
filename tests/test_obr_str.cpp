// Host tests for ObrStr.cpp (Core/obrstr.cpp, 7 functions).
// The only external is CDebug::DebugAddText, already reversed
// in Core/Debug.cpp (bare ret there), so the single stub below
// is weak and recording (out-of-line, so the real TU wins when
// linked into gtarev); strlen/strcat are libc, used for real.
// No libm/std:: container/global new/delete or vtable/typeinfo
// stubs.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_obr_str.cpp source/game/Core/ObrStr.cpp
//       -o /tmp/test_obr_str
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/ObrStr.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- recording state for CDebug::DebugAddText -------------------
static int addTextCalls = 0;
static const char* addTextPtr = nullptr;
static char addTextCopy[128];

// --- weak stub: already reversed --------------------------------
// CDebug::DebugAddText(const char*) (real body is a bare ret).
extern "C" __attribute__((weak)) void
stub_CDebugDebugAddText(const char* text)
    asm("_ZN6CDebug12DebugAddTextEPKc");
extern "C" __attribute__((weak)) void
stub_CDebugDebugAddText(const char* text) {
    ++addTextCalls;
    addTextPtr = text;
    std::strncpy(addTextCopy, text, sizeof(addTextCopy) - 1);
    addTextCopy[sizeof(addTextCopy) - 1] = '\0';
}

static void CheckIntToStr(int32 n, const char* expected) {
    char buf[32];
    std::memset(buf, '#', sizeof(buf));
    IntToStr(n, buf);
    if (std::strcmp(buf, expected) != 0) {
        std::printf("FAIL IntToStr(%d) = \"%s\", want \"%s\"\n", n, buf,
                    expected);
        ++failures;
    }
    // Nothing past the NUL is touched.
    CHECK(buf[std::strlen(expected) + 1] == '#');
}

static void CheckObr(const char* expectedObrstr,
                     const char* expectedObrstr2, int expectedCalls) {
    CHECK(std::strcmp(obrstr, expectedObrstr) == 0);
    if (expectedObrstr2 != nullptr) {
        CHECK(std::strcmp(obrstr2, expectedObrstr2) == 0);
    }
    CHECK(addTextCalls == expectedCalls);
    CHECK(addTextPtr == obrstr);
    CHECK(std::strcmp(addTextCopy, expectedObrstr) == 0);
}

int main() {
    // Layout: two adjacent char[128] globals (also pinned by
    // VALIDATE_SIZE in the header).
    CHECK(sizeof(obrstr) == 128);
    CHECK(sizeof(obrstr2) == 128);

    // IntToStr, ordinary range (digit count exact up to 32767).
    CheckIntToStr(0, "0");
    CheckIntToStr(9, "9");
    CheckIntToStr(10, "10");
    CheckIntToStr(99, "99");
    CheckIntToStr(100, "100");
    CheckIntToStr(12345, "12345");
    CheckIntToStr(32767, "32767");
    CheckIntToStr(-1, "-1");
    CheckIntToStr(-10, "-10");
    CheckIntToStr(-32767, "-32767");

    // IntToStr quirk: digit count from the 16-bit truncation
    // of |n|, digits from the full int (disasm TERAMATI).
    CheckIntToStr(32768, "8");
    CheckIntToStr(40000, "0");
    CheckIntToStr(65535, "5");
    CheckIntToStr(65536, "6");
    CheckIntToStr(70000, "0000");   // low 16 bits 4464 -> 4 digits
    CheckIntToStr(100000, "0");     // low 16 bits negative -> 1
    CheckIntToStr(131082, "82");    // low 16 bits 10 -> 2 digits
    CheckIntToStr(2147483647, "7"); // INT_MAX
    CheckIntToStr(-32768, "-8");
    CheckIntToStr(-40000, "-0");
    CheckIntToStr(-2147483647 - 1, "-("); // INT_MIN: wrap + rem -8

    // ObrInt: obrstr only, obrstr2 untouched, one DebugAddText.
    std::strcpy(obrstr2, "sentinel");
    ObrInt(-42);
    CheckObr("-42", "sentinel", 1);

    // ObrInt2..6: two-space separators, last value left in
    // obrstr2, exactly one DebugAddText(obrstr) each.
    ObrInt2(1, -2);
    CheckObr("1  -2", "-2", 2);
    ObrInt3(0, 10, 32767);
    CheckObr("0  10  32767", "32767", 3);
    ObrInt4(-1, -22, -333, -4444);
    CheckObr("-1  -22  -333  -4444", "-4444", 4);
    ObrInt5(5, 4, 3, 2, 1);
    CheckObr("5  4  3  2  1", "1", 5);
    ObrInt6(100, 200, 300, 400, 500, 600);
    CheckObr("100  200  300  400  500  600", "600", 6);

    // Quirk propagates through ObrInt* (shared IntToStr).
    ObrInt2(70000, 32768);
    CheckObr("0000  8", "8", 7);

    if (failures == 0) {
        std::printf("test_obr_str: all checks passed\n");
        return 0;
    }
    std::printf("test_obr_str: %d failure(s)\n", failures);
    return 1;
}
