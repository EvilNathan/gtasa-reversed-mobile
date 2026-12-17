// Host tests for TextFree (source/game/HUD/TextFree.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG -Isource
//       tests/test_text_free.cpp source/game/HUD/TextFree.cpp
//       -o /tmp/test_text_free
// Pure functions with no external calls: no stubs needed (no
// libc/libm/std/new/delete/vtable doubles; only <cstdio>/
// <cstring> for the checks themselves).
#include "../source/game/HUD/TextFree.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static unsigned char Byte(char c) {
    return static_cast<unsigned char>(c);
}

int main() {
    // GxtCharToAscii: null / empty / plain ASCII.
    CHECK(std::strcmp(GxtCharToAscii(nullptr, 0), "") == 0);
    uint16 empty[] = {0};
    CHECK(std::strcmp(GxtCharToAscii(empty, 0), "") == 0);
    uint16 hello[] = {'H', 'e', 'l', 'l', 'o', 0x7F, '~', 0};
    CHECK(std::strcmp(GxtCharToAscii(hello, 0), "Hello\x7F~") == 0);

    // Every mapping range edge (TERAMATI disassembly chain).
    struct {
        uint16 in;
        unsigned char out;
    } cases[] = {
        {0x01, 0x01}, {0x7F, 0x7F}, {0x80, 0xC0}, {0x83, 0xC3},
        {0x84, 0xC6}, {0x8D, 0xCF}, {0x8E, 0xD2}, {0x91, 0xD5},
        {0x92, 0xD9}, {0x95, 0xDC}, {0x96, 0xDF}, {0x9A, 0xE3},
        {0x9B, 0xE6}, {0xA4, 0xEF}, {0xA5, 0xF2}, {0xA8, 0xF5},
        {0xA9, 0xF9}, {0xAF, 0xFF}, {0xB0, 0x00}, {0xB1, 0x01},
        {0xCC, 0x1C}, {0xCD, 0xD1}, {0xCE, 0xF1}, {0xCF, 0xBF},
        {0xD0, '#'},  {0xD1, '#'},  {0xFFFF, '#'},
    };
    for (auto& tc : cases) {
        uint16 in[] = {tc.in, 'X', 0};
        char* out = GxtCharToAscii(in, 0);
        CHECK(Byte(out[0]) == tc.out);
        CHECK(out[1] == 'X' && out[2] == '\0'); // embedded NUL kept
    }

    // skip advances by that many GxtChars before converting.
    uint16 skipStr[] = {'a', 'b', 'c', 'd', 0};
    CHECK(std::strcmp(GxtCharToAscii(skipStr, 1), "bcd") == 0);
    CHECK(std::strcmp(GxtCharToAscii(skipStr, 3), "d") == 0);
    CHECK(std::strcmp(GxtCharToAscii(skipStr, 4), "") == 0);
    static uint16 big[300];
    for (int i = 0; i < 299; i++)
        big[i] = 'A';
    big[299] = 0;
    CHECK(std::strlen(GxtCharToAscii(big, 255)) == 44);

    // Truncation: at most 255 chars, NUL at index 255; the
    // same static buffer is returned (and overwritten) per call.
    char* longOut = GxtCharToAscii(big, 0);
    CHECK(std::strlen(longOut) == 255);
    CHECK(longOut[254] == 'A' && longOut[255] == '\0');
    uint16 exact[256];
    for (int i = 0; i < 255; i++)
        exact[i] = 'B';
    exact[255] = 0;
    CHECK(std::strlen(GxtCharToAscii(exact, 0)) == 255);
    CHECK(GxtCharToAscii(hello, 0) == longOut);
    CHECK(std::strcmp(longOut, "Hello\x7F~") == 0);

    // GxtCharToAsciiForSaveLoad: null / empty / sanitising.
    CHECK(std::strcmp(GxtCharToAsciiForSaveLoad(nullptr), "") == 0);
    CHECK(std::strcmp(GxtCharToAsciiForSaveLoad(empty), "") == 0);
    uint16 save[] = {'A', '*', '/', '?', '~', 0x7F, 0x80,
                     0xFFFF, 0x01, 0x1F, ' ', 'z', 0};
    char* saveOut = GxtCharToAsciiForSaveLoad(save);
    const char want[] = {'A', ' ', ' ', ' ', '~', ' ', ' ',
                         ' ', 0x01, 0x1F, ' ', 'z'};
    CHECK(std::memcmp(saveOut, want, 12) == 0 && saveOut[12] == '\0');
    // Distinct buffer from GxtCharToAscii's.
    CHECK(saveOut != GxtCharToAscii(hello, 0));
    CHECK(std::memcmp(saveOut, want, 12) == 0);

    // Truncation quirk: 256 chars kept, NUL one past aStr[256].
    char* saveLong = GxtCharToAsciiForSaveLoad(big);
    CHECK(saveLong == saveOut);
    CHECK(std::strlen(saveLong) == 256);
    CHECK(saveLong[255] == 'A' && saveLong[256] == '\0');
    uint16 exactSave[257];
    for (int i = 0; i < 256; i++)
        exactSave[i] = 'C';
    exactSave[256] = 0;
    CHECK(std::strlen(GxtCharToAsciiForSaveLoad(exactSave)) == 256);

    // TextCopy: empty, normal (terminator overwritten), source
    // untouched, longer destination fully replaced at the NUL.
    uint16 dst[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    TextCopy(dst, empty);
    CHECK(dst[0] == 0 && dst[1] == 9);
    uint16 src[] = {'M', 'i', 's', 's', 'i', 'o', 'n', 0};
    TextCopy(dst, src);
    CHECK(std::memcmp(dst, src, sizeof(src)) == 0);
    uint16 shortSrc[] = {'X', 0};
    TextCopy(dst, shortSrc);
    CHECK(dst[0] == 'X' && dst[1] == 0 && dst[2] == 's');
    CHECK(src[0] == 'M' && src[7] == 0);

    if (failures == 0)
        std::printf("test_text_free: all checks passed\n");
    return failures ? 1 : 0;
}
