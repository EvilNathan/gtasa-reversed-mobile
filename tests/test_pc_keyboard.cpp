// Host tests for CPCKeyboard. No device, no stubs: the
// class has no external dependencies (TERAMATI: no calls,
// no globals touched in any of the four bodies — each is
// `mov w0, wzr; ret`). GetKeyJustUp/GetKeyUp/ms_bDebugOn
// are declared-only in the original and deliberately not
// referenced here, so this links exactly like the locked
// build.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/HUD/PCKeyboard.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    CHECK(sizeof(CPCKeyboard) == 0x01);

    // The one member is plain storage; no ctor in the
    // original ledger, so nothing initialises it for us.
    CPCKeyboard kb;
    kb.CurrentKeyboardMode = 3;
    CHECK(kb.CurrentKeyboardMode == 3);

    // GetKeyJustDown/GetKeyDown always return false and
    // never write through the char* (quirk kept), whatever
    // the key/mode arguments; nullptr is equally safe.
    char buf[8];
    std::memset(buf, 'x', sizeof(buf));
    CHECK(kb.GetKeyJustDown(0, 0, buf) == 0);
    CHECK(kb.GetKeyJustDown(0xFFFF, 0xFF, buf) == 0);
    CHECK(kb.GetKeyDown(0, 0, buf) == 0);
    CHECK(kb.GetKeyDown(65, 1, buf) == 0);
    CHECK(kb.GetKeyJustDown(65, 1, nullptr) == 0);
    CHECK(kb.GetKeyDown(65, 1, nullptr) == 0);
    for (char c : buf)
        CHECK(c == 'x');

    // GetCurrentKeyPressed always returns 0.
    CHECK(kb.GetCurrentKeyPressed(0) == 0);
    CHECK(kb.GetCurrentKeyPressed(1) == 0);
    CHECK(kb.GetCurrentKeyPressed(0xFF) == 0);

    // KeyToAscii always returns 0, even for printable keys
    // and extreme modifier arguments.
    CHECK(kb.KeyToAscii(0, 0, 0) == 0);
    CHECK(kb.KeyToAscii('A', 0, 0) == 0);
    CHECK(kb.KeyToAscii(0xFF, -1, 2147483647) == 0);

    // No call reads or writes CurrentKeyboardMode, and the
    // results do not depend on it.
    CHECK(kb.CurrentKeyboardMode == 3);
    kb.CurrentKeyboardMode = 0;
    CHECK(kb.GetKeyDown(65, 1, buf) == 0);
    CHECK(kb.GetCurrentKeyPressed(1) == 0);
    CHECK(kb.KeyToAscii('A', 1, 1) == 0);
    CHECK(kb.CurrentKeyboardMode == 0);

    if (failures == 0)
        std::printf("test_pc_keyboard: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
