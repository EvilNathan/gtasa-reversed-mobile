// Host tests for OsIntf.cpp (RWMBR/SDK/os/mbr/osintf.cpp,
// 2 functions). RwEngineInstance is defined by RwTexture.cpp
// (already reversed) in the full build, so this standalone
// test provides it weak and points it at fake RwGlobals
// blocks with recording vecStrlen/vecStrcpy slots; time/ctime
// (@LIBC in the original) get weak recording stubs so the
// ctime-null and boundary paths are deterministic. No libm,
// std:: container, global new/delete or vtable/typeinfo stubs.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_os_intf.cpp source/game/Core/OsIntf.cpp
//       -o /tmp/test_os_intf
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "../source/game/Core/OsIntf.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed elsewhere -----------------------
// RwEngineInstance (plain symbol, defined by RwTexture.cpp).
__attribute__((weak)) void* RwEngineInstance = nullptr;

// ---- weak recording stubs: libc time/ctime -----------------------
static int timeCalls = 0;
static std::time_t* timeArg = nullptr;
static std::time_t timeValue = 1234567890;
static int ctimeCalls = 0;
static std::time_t* ctimeArg = nullptr;
static std::time_t ctimeSeen = 0;
static char ctimeBuffer[64] = "Wed Jun 30 21:49:08 1993\n"; // 25 chars
static char* ctimeResult = ctimeBuffer;

extern "C" __attribute__((weak)) std::time_t stub_time(std::time_t*)
    asm("time");
extern "C" __attribute__((weak)) std::time_t
stub_time(std::time_t* t) {
    ++timeCalls;
    timeArg = t;
    if (t != nullptr)
        *t = timeValue;
    return static_cast<std::time_t>(-1); // return must be ignored
}
extern "C" __attribute__((weak)) char* stub_ctime(const std::time_t*)
    asm("ctime");
extern "C" __attribute__((weak)) char*
stub_ctime(const std::time_t* t) {
    ++ctimeCalls;
    ctimeArg = const_cast<std::time_t*>(t);
    ctimeSeen = *t;
    return ctimeResult;
}

// ---- fake RwGlobals blocks (0x288, stringFuncs at +0x1D0) --------
alignas(16) static unsigned char g_globals[0x288];
alignas(16) static unsigned char g_globals2[0x288];
static RwStringFunctions* Funcs(unsigned char* base) {
    return reinterpret_cast<RwStringFunctions*>(base + 0x1D0);
}

static int strlenCalls = 0;
static const char* strlenArg = nullptr;
static bool swapInstanceOnStrlen = false;
static std::size_t FakeStrlen(const char* s) {
    ++strlenCalls;
    strlenArg = s;
    if (swapInstanceOnStrlen)
        RwEngineInstance = g_globals2;
    return std::strlen(s);
}
static int strcpyCalls = 0;
static char* strcpyDst = nullptr;
static const char* strcpySrc = nullptr;
static char strcpySentinel[] = "not the buffer";
static char* FakeStrcpy(char* dst, const char* src) {
    ++strcpyCalls;
    strcpyDst = dst;
    strcpySrc = src;
    std::strcpy(dst, src);
    return strcpySentinel; // return must be ignored
}
static int strcpy2Calls = 0;
static char* FakeStrcpy2(char* dst, const char* src) {
    ++strcpy2Calls;
    std::strcpy(dst, src);
    return dst;
}

static void Reset() {
    timeCalls = ctimeCalls = strlenCalls = strcpyCalls = strcpy2Calls = 0;
    timeArg = ctimeArg = nullptr;
    strlenArg = strcpySrc = nullptr;
    strcpyDst = nullptr;
    swapInstanceOnStrlen = false;
    ctimeResult = ctimeBuffer;
    std::strcpy(ctimeBuffer, "Wed Jun 30 21:49:08 1993\n");
    std::memset(g_globals, 0xA5, sizeof(g_globals));
    std::memset(g_globals2, 0xA5, sizeof(g_globals2));
    Funcs(g_globals)->vecStrlen = FakeStrlen;
    Funcs(g_globals)->vecStrcpy = FakeStrcpy;
    Funcs(g_globals2)->vecStrlen = FakeStrlen;
    Funcs(g_globals2)->vecStrcpy = FakeStrcpy2;
    RwEngineInstance = g_globals;
}

int main() {
    // Layout pins (also VALIDATE_* in OsIntf.cpp/RwStringFree.h).
    CHECK(sizeof(RwStringFunctions) == 0x78);
    CHECK(offsetof(RwStringFunctions, vecStrcpy) == 0x10);
    CHECK(offsetof(RwStringFunctions, vecStrlen) == 0x50);

    // ---- _rwpathisabsolute ---------------------------------------
    CHECK(_rwpathisabsolute("\\server\\share") == 1);
    CHECK(_rwpathisabsolute("\\") == 1);
    CHECK(_rwpathisabsolute("C:\\game") == 1);
    CHECK(_rwpathisabsolute("c:/game") == 1);
    CHECK(_rwpathisabsolute("Z:") == 1);
    CHECK(_rwpathisabsolute("a:") == 1);
    // Quirks: '/' is not absolute; bare drive letter is not.
    CHECK(_rwpathisabsolute("/etc/passwd") == 0);
    CHECK(_rwpathisabsolute("/") == 0);
    CHECK(_rwpathisabsolute("C") == 0);
    CHECK(_rwpathisabsolute("Cgame") == 0);
    CHECK(_rwpathisabsolute("relative/path") == 0);
    CHECK(_rwpathisabsolute("") == 0);
    CHECK(_rwpathisabsolute("1:") == 0);
    CHECK(_rwpathisabsolute(":") == 0);
    CHECK(_rwpathisabsolute("::") == 0);
    CHECK(_rwpathisabsolute("@:") == 0); // just below 'A'
    CHECK(_rwpathisabsolute("[:") == 0); // just above 'Z'
    CHECK(_rwpathisabsolute("`:") == 0); // just below 'a'
    CHECK(_rwpathisabsolute("{:") == 0); // just above 'z'
    CHECK(_rwpathisabsolute("\xC1:") == 0);
    CHECK(_rwpathisabsolute("\xE1:") == 0);
    CHECK(_rwpathisabsolute("CC:") == 0); // ':' must be at [1]

    // ---- _rwgetcurrenttime: success ------------------------------
    // ctime string is 25 chars; needs bufSiz >= 27 (quirk below).
    Reset();
    char buf[64];
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, sizeof(buf)) == buf);
    CHECK(std::strcmp(buf, "Wed Jun 30 21:49:08 1993\n") == 0);
    CHECK(buf[26] == '#'); // nothing past the NUL
    CHECK(timeCalls == 1 && ctimeCalls == 1);
    CHECK(timeArg != nullptr && timeArg == ctimeArg); // same local t
    CHECK(ctimeSeen == timeValue); // time's -1 return ignored
    CHECK(strlenCalls == 1 && strlenArg == ctimeBuffer);
    CHECK(strcpyCalls == 1 && strcpyDst == buf);
    CHECK(strcpySrc == ctimeBuffer);
    // Slots outside vecStrcpy/vecStrlen are untouched.
    for (int i = 0; i < 0x288; ++i) {
        const bool inStrcpy = i >= 0x1E0 && i < 0x1E8;
        const bool inStrlen = i >= 0x220 && i < 0x228;
        if (!inStrcpy && !inStrlen)
            CHECK(g_globals[i] == 0xA5);
    }

    // Boundary: bufSiz == strlen + 2 succeeds, strlen + 1 (exact
    // fit including NUL) is rejected and buffer left untouched.
    Reset();
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, 27) == buf);
    CHECK(std::strcmp(buf, ctimeBuffer) == 0);
    Reset();
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, 26) == nullptr);
    CHECK(buf[0] == '#' && buf[63] == '#');
    CHECK(strlenCalls == 1 && strcpyCalls == 0);
    // bufSiz == 1 always fails; small positive sizes fail.
    Reset();
    CHECK(_rwgetcurrenttime(buf, 1) == nullptr);
    CHECK(_rwgetcurrenttime(buf, 2) == nullptr);
    CHECK(strcpyCalls == 0);
    // Quirk: bufSiz <= 0 wraps the unsigned threshold huge and
    // the copy proceeds (test buffer is really big enough).
    Reset();
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, 0) == buf);
    CHECK(std::strcmp(buf, ctimeBuffer) == 0);
    Reset();
    CHECK(_rwgetcurrenttime(buf, -5) == buf);
    CHECK(std::strcmp(buf, ctimeBuffer) == 0);
    Reset();
    CHECK(_rwgetcurrenttime(buf, -2147483647 - 1) == buf);

    // Empty ctime string: len 0, bufSiz 2 succeeds, 1 fails.
    Reset();
    ctimeBuffer[0] = '\0';
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, 2) == buf);
    CHECK(buf[0] == '\0' && buf[1] == '#');
    Reset();
    ctimeBuffer[0] = '\0';
    CHECK(_rwgetcurrenttime(buf, 1) == nullptr);
    CHECK(strcpyCalls == 0);

    // ctime null: nullptr, buffer untouched, RwEngineInstance
    // never dereferenced (null instance must not crash).
    Reset();
    ctimeResult = nullptr;
    RwEngineInstance = nullptr;
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, sizeof(buf)) == nullptr);
    CHECK(buf[0] == '#');
    CHECK(timeCalls == 1 && ctimeCalls == 1);
    CHECK(strlenCalls == 0 && strcpyCalls == 0);

    // RwEngineInstance is re-read for vecStrcpy after vecStrlen.
    Reset();
    swapInstanceOnStrlen = true;
    std::memset(buf, '#', sizeof(buf));
    CHECK(_rwgetcurrenttime(buf, sizeof(buf)) == buf);
    CHECK(std::strcmp(buf, ctimeBuffer) == 0);
    CHECK(strcpyCalls == 0 && strcpy2Calls == 1);

    if (failures == 0)
        std::printf("test_os_intf: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
