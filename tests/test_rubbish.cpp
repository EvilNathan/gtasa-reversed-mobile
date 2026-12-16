// Host tests for CRubbish (reversed, not device-verified).
// SetVisibility is a no-op in the locked target (single ret,
// argument ignored, no statics defined), so there is no
// observable state to check beyond the signature/layout and
// that both argument values return normally. No stubs needed:
// the function has no externals.

#include "../source/game/Renderer/Rubbish.h"

#include <cstdio>
#include <type_traits>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

int main() {
    // All-static class, size 0x01 (DWARF), exact signature
    // void(bool) — bool, not uint8 (mangling ...Eb).
    static_assert(sizeof(CRubbish) == 0x1, "sizeof CRubbish");
    static_assert(std::is_same<decltype(&CRubbish::SetVisibility),
                               void (*)(bool)>::value,
                  "SetVisibility signature");

    // Both values (and repeats) are accepted and ignored.
    CRubbish::SetVisibility(true);
    CRubbish::SetVisibility(false);
    CRubbish::SetVisibility(false);
    CRubbish::SetVisibility(true);
    CHECK(true); // reached: no crash/abort on any call

    if (failures == 0)
        std::printf("test_rubbish: all checks passed\n");
    return failures != 0;
}
