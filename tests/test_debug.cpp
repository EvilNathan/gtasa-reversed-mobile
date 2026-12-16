// Host tests for CDebug. No device, no stubs: the class has
// no external dependencies (TERAMATI: no calls in any of
// the four bodies; the only global touched is its own
// ms_nCurrentTextLine).
#undef NDEBUG
#include <cstdio>

#include "../source/game/Core/Debug.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    CHECK(sizeof(CDebug) == 0x04);

    // Statics are .bss in the original: zero/false at start.
    CHECK(CDebug::ms_nCurrentTextLine == 0);
    CHECK(CDebug::m_bUseZTestOnDebugStuff == false);

    // The one instance member is plain storage; no ctor in
    // the original ledger, so nothing initialises it for us.
    CDebug d;
    d.NumMessagesInReleaseMode = 42;
    CHECK(d.NumMessagesInReleaseMode == 42);

    // DebugAddText is a bare ret: text ignored, line counter
    // does not advance, even past the 15-line buffer size.
    CDebug::ms_nCurrentTextLine = 7;
    CDebug::DebugAddText("hello");
    CDebug::DebugAddText("");
    CDebug::DebugAddText(nullptr);
    CHECK(CDebug::ms_nCurrentTextLine == 7);

    // DebugDisplayTextBuffer is a bare ret: no state change.
    CDebug::DebugDisplayTextBuffer();
    CHECK(CDebug::ms_nCurrentTextLine == 7);

    // DebugLog ignores format and arguments of every kind
    // and changes no state.
    CDebug::DebugLog("plain");
    CDebug::DebugLog("%d %s %f", 42, "text", 1.5);
    CDebug::DebugLog(nullptr);
    CHECK(CDebug::ms_nCurrentTextLine == 7);
    CHECK(d.NumMessagesInReleaseMode == 42);

    // DebugInitTextBuffer zeroes only the line counter
    // (strh wzr): m_bUseZTestOnDebugStuff is untouched.
    CDebug::m_bUseZTestOnDebugStuff = true;
    CDebug::DebugInitTextBuffer();
    CHECK(CDebug::ms_nCurrentTextLine == 0);
    CHECK(CDebug::m_bUseZTestOnDebugStuff == true);

    // Reset also clears a negative / wrapped counter, and is
    // idempotent.
    CDebug::ms_nCurrentTextLine = -3;
    CDebug::DebugInitTextBuffer();
    CDebug::DebugInitTextBuffer();
    CHECK(CDebug::ms_nCurrentTextLine == 0);

    if (failures == 0)
        std::printf("test_debug: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
