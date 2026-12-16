// Host tests for RwStringFree (rwstring.cpp). No device, no
// game process. RwEngineInstance is defined by RwTexture.cpp
// (already reversed) in the full build, so this standalone
// test provides it weak at the front and points it at a fake
// RwGlobals block; the 5 file-static helpers are exercised
// only through the stringFuncs slots _rwStringOpen installs,
// exactly as callers reach them. Libc is not stubbed.
#undef NDEBUG
#include "../source/game/Renderer/RwStringFree.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed elsewhere -----------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// Fake RwGlobals (0x288): stringFuncs at +0x1D0, size 0x78.
alignas(16) static unsigned char g_globals[0x288];
static RwStringFunctions* Funcs() {
    return reinterpret_cast<RwStringFunctions*>(g_globals + 0x1D0);
}

static int32 CallVsprintf(char* dst, const char* fmt, ...) {
    std::va_list ap;
    va_start(ap, fmt);
    const int32 n = Funcs()->vecVsprintf(dst, fmt, ap);
    va_end(ap);
    return n;
}

int main() {
    RwEngineInstance = g_globals;
    std::memset(g_globals, 0xA5, sizeof(g_globals));

    // ---- _rwStringOpen installs all 15 slots, returns 1 ----------
    CHECK(_rwStringOpen() == 1);
    RwStringFunctions* f = Funcs();
    CHECK(f->vecSprintf == ::sprintf);
    CHECK(f->vecVsprintf == ::vsprintf);
    CHECK(f->vecStrcpy == ::strcpy);
    CHECK(f->vecStrncpy == ::strncpy);
    CHECK(f->vecStrcat == ::strcat);
    CHECK(f->vecStrncat == ::strncat);
    CHECK(f->vecStrrchr != nullptr);
    CHECK(f->vecStrchr != nullptr);
    CHECK(f->vecStrrchr != f->vecStrchr);
    CHECK(f->vecStrcmp == ::strcmp);
    CHECK(f->vecStricmp != nullptr);
    CHECK(f->vecStrlen == ::strlen);
    CHECK(f->vecStrupr != nullptr);
    CHECK(f->vecStrlwr != nullptr);
    CHECK(f->vecStrupr != f->vecStrlwr);
    CHECK(f->vecStrtok == ::strtok);
    CHECK(f->vecSscanf == ::sscanf);
    // Nothing outside stringFuncs (+0x1D0..+0x248) is touched.
    for (int i = 0; i < 0x1D0; ++i)
        CHECK(g_globals[i] == 0xA5);
    for (int i = 0x248; i < 0x288; ++i)
        CHECK(g_globals[i] == 0xA5);

    // ---- libc slots actually work through the table --------------
    {
        char buf[64];
        CHECK(f->vecSprintf(buf, "%s-%d", "rw", 7) == 4);
        CHECK(std::strcmp(buf, "rw-7") == 0);
        CHECK(CallVsprintf(buf, "%d+%d", 2, 3) == 3);
        CHECK(std::strcmp(buf, "2+3") == 0);
        CHECK(f->vecStrcpy(buf, "abc") == buf);
        CHECK(f->vecStrcat(buf, "def") == buf);
        CHECK(std::strcmp(buf, "abcdef") == 0);
        CHECK(f->vecStrncpy(buf, "xy", 4) == buf);
        CHECK(buf[0] == 'x' && buf[1] == 'y' && buf[2] == '\0' &&
              buf[3] == '\0');
        std::strcpy(buf, "ab");
        CHECK(f->vecStrncat(buf, "cdef", 2) == buf);
        CHECK(std::strcmp(buf, "abcd") == 0);
        CHECK(f->vecStrcmp("abc", "abd") < 0);
        CHECK(f->vecStrcmp("abc", "abc") == 0);
        CHECK(f->vecStrlen("hello") == 5);
        int32 value = 0;
        CHECK(f->vecSscanf("42", "%d", &value) == 1 && value == 42);
        std::strcpy(buf, "a,b,c");
        CHECK(std::strcmp(f->vecStrtok(buf, ","), "a") == 0);
        CHECK(std::strcmp(f->vecStrtok(nullptr, ","), "b") == 0);
        CHECK(std::strcmp(f->vecStrtok(nullptr, ","), "c") == 0);
        CHECK(f->vecStrtok(nullptr, ",") == nullptr);
    }

    // ---- StrChr (vecStrchr): first, low byte, NUL included -------
    {
        const char* s = "banana";
        CHECK(f->vecStrchr(s, 'b') == s);
        CHECK(f->vecStrchr(s, 'a') == s + 1); // first, not last
        CHECK(f->vecStrchr(s, 'z') == nullptr);
        CHECK(f->vecStrchr(s, '\0') == s + 6); // terminator found
        CHECK(f->vecStrchr("", '\0') != nullptr);
        CHECK(f->vecStrchr("", 'a') == nullptr);
        // Only the low byte of c is compared (uxtb quirk).
        CHECK(f->vecStrchr(s, 'a' + 0x100) == s + 1);
        CHECK(f->vecStrchr(s, 'a' - 0x100) == s + 1);
        const char high[] = {'x', static_cast<char>(0xFF), '\0'};
        CHECK(f->vecStrchr(high, -1) == high + 1);
        CHECK(f->vecStrchr(high, 0x1FF) == high + 1);
    }

    // ---- StrRChr (vecStrrchr): last, low byte, NUL included ------
    {
        const char* s = "banana";
        CHECK(f->vecStrrchr(s, 'a') == s + 5); // last, not first
        CHECK(f->vecStrrchr(s, 'b') == s);
        CHECK(f->vecStrrchr(s, 'z') == nullptr);
        CHECK(f->vecStrrchr(s, '\0') == s + 6);
        CHECK(f->vecStrrchr("", 'a') == nullptr);
        CHECK(f->vecStrrchr(s, 'n' + 0x200) == s + 4);
        const char high[] = {static_cast<char>(0x80), 'y',
                             static_cast<char>(0x80), '\0'};
        CHECK(f->vecStrrchr(high, 0x180) == high + 2);
    }

    // ---- StrICmp (vecStricmp): null -> 0, ASCII fold, exact diff -
    {
        CHECK(f->vecStricmp(nullptr, nullptr) == 0);
        CHECK(f->vecStricmp(nullptr, "abc") == 0); // quirk
        CHECK(f->vecStricmp("abc", nullptr) == 0); // quirk
        CHECK(f->vecStricmp("", "") == 0);
        CHECK(f->vecStricmp("AbC", "aBc") == 0);
        CHECK(f->vecStricmp("Z", "z") == 0);
        CHECK(f->vecStricmp("a", "B") == -1);  // 'a' - 'b'
        CHECK(f->vecStricmp("B", "a") == 1);
        CHECK(f->vecStricmp("abc", "abd") == -1);
        CHECK(f->vecStricmp("abd", "abc") == 1);
        CHECK(f->vecStricmp("", "a") == -97);
        CHECK(f->vecStricmp("a", "") == 97);
        CHECK(f->vecStricmp("ab", "abc") == -99); // NUL vs 'c'
        // Only A-Z folds: neighbours of the alphabet do not.
        CHECK(f->vecStricmp("[", "{") == -32);
        CHECK(f->vecStricmp("@", "`") == -32);
        CHECK(f->vecStricmp("Z", "[") == 31); // 'z' - '['
        // High bytes compare unsigned, unfolded.
        const char ff[] = {static_cast<char>(0xFF), '\0'};
        const char c1[] = {static_cast<char>(0xC1), '\0'};
        const char e1[] = {static_cast<char>(0xE1), '\0'};
        CHECK(f->vecStricmp(ff, "") == 255);
        CHECK(f->vecStricmp("", ff) == -255);
        CHECK(f->vecStricmp(c1, e1) == -32); // not case-folded
    }

    // ---- StrUpr / StrLwr: in place, ASCII only, arg returned -----
    {
        CHECK(f->vecStrupr(nullptr) == nullptr);
        CHECK(f->vecStrlwr(nullptr) == nullptr);
        char empty[] = "";
        CHECK(f->vecStrupr(empty) == empty && empty[0] == '\0');
        CHECK(f->vecStrlwr(empty) == empty && empty[0] == '\0');

        char up[] = "aZz09[{`~";
        CHECK(f->vecStrupr(up) == up);
        CHECK(std::strcmp(up, "AZZ09[{`~") == 0);
        char lo[] = "AzZ09[{`~";
        CHECK(f->vecStrlwr(lo) == lo);
        CHECK(std::strcmp(lo, "azz09[{`~") == 0);

        // Bytes >= 0x80 are left alone by both.
        char highUp[] = {'a', static_cast<char>(0xE1),
                         static_cast<char>(0xC1), 'z', '\0'};
        CHECK(f->vecStrupr(highUp) == highUp);
        CHECK(highUp[0] == 'A' &&
              static_cast<unsigned char>(highUp[1]) == 0xE1 &&
              static_cast<unsigned char>(highUp[2]) == 0xC1 &&
              highUp[3] == 'Z');
        char highLo[] = {'A', static_cast<char>(0xC1),
                         static_cast<char>(0xE1), 'Z', '\0'};
        CHECK(f->vecStrlwr(highLo) == highLo);
        CHECK(highLo[0] == 'a' &&
              static_cast<unsigned char>(highLo[1]) == 0xC1 &&
              static_cast<unsigned char>(highLo[2]) == 0xE1 &&
              highLo[3] == 'z');
    }

    // ---- _rwStringClose leaves the slots installed (quirk) -------
    {
        RwStringFunctions before = *f;
        _rwStringClose();
        CHECK(std::memcmp(&before, f, sizeof(before)) == 0);
        CHECK(f->vecStricmp("a", "A") == 0); // still callable
    }

    // ---- reopening overwrites poisoned slots ----------------------
    {
        std::memset(f, 0, sizeof(*f));
        CHECK(_rwStringOpen() == 1);
        CHECK(f->vecStrcpy == ::strcpy);
        CHECK(f->vecStrchr != nullptr && f->vecStricmp != nullptr);
        CHECK(f->vecStricmp("a", "A") == 0);
        _rwStringClose();
    }

    if (failures == 0)
        std::printf("test_rw_string_free: all checks passed\n");
    return failures ? 1 : 0;
}
