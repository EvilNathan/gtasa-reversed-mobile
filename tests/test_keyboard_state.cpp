// Host tests for CKeyboardState (reversed, not
// device-verified). No externals to stub: Clear touches only
// `self` (memset is libc and is never stubbed).

#undef NDEBUG

#include "../source/game/Core/KeyboardState.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static unsigned char* bytes(CKeyboardState& k) {
    return reinterpret_cast<unsigned char*>(&k);
}

int main() {
    CKeyboardState k;
    CHECK(sizeof(k) == 0x270);

    // Poison every byte: Clear zeroes all except
    // kNUMPAD_ENTER (0x23C..0x23D), the retained quirk.
    std::memset(bytes(k), 0xAA, sizeof(k));
    CKeyboardState_Clear(&k);
    for (int i = 0; i < 0x270; i++)
        CHECK(bytes(k)[i] == ((i == 0x23C || i == 0x23D) ? 0xAA : 0));
    CHECK(k.kNUMPAD_ENTER == static_cast<int16>(0xAAAA));

    // Named neighbours of the quirk are cleared.
    std::memset(bytes(k), 0xFF, sizeof(k));
    CKeyboardState_Clear(&k);
    CHECK(k.kFunc[0] == 0 && k.kFunc[11] == 0);
    CHECK(k.kAscii[0] == 0 && k.kAscii[255] == 0);
    CHECK(k.kESC == 0);
    CHECK(k.kNUMPAD_PLUS == 0);  // just before kNUMPAD_ENTER
    CHECK(k.kNUMPAD_ENTER == -1); // quirk: survives
    CHECK(k.kNUMPAD_DOT == 0);   // just after kNUMPAD_ENTER
    CHECK(k.kWINDOW_RIGHT_CLICK_KEY == 0);

    // Clearing an already-clear state keeps the stale
    // kNUMPAD_ENTER value indefinitely.
    k.kNUMPAD_ENTER = 1;
    CKeyboardState_Clear(&k);
    CKeyboardState_Clear(&k);
    CHECK(k.kNUMPAD_ENTER == 1);

    // Guard bytes outside the object are untouched.
    struct {
        unsigned char pre[8];
        CKeyboardState state;
        unsigned char post[8];
    } guarded;
    std::memset(&guarded, 0x5A, sizeof(guarded));
    CKeyboardState_Clear(&guarded.state);
    for (int i = 0; i < 8; i++) {
        CHECK(guarded.pre[i] == 0x5A);
        CHECK(guarded.post[i] == 0x5A);
    }

    if (failures == 0)
        std::printf("test_keyboard_state: all OK\n");
    return failures ? 1 : 0;
}
