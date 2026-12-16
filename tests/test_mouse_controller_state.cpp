// Host tests for CMouseControllerState (reversed, not
// device-verified). No externals to stub: all four bodies
// touch only `self`. libc/libm/std::/new/delete are never
// stubbed.

#undef NDEBUG

#include "../source/game/Core/MouseControllerState.h"

#include <cstdint>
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

static unsigned char* bytes(CMouseControllerState& m) {
    return reinterpret_cast<unsigned char*>(&m);
}

static void poison(CMouseControllerState& m) {
    std::memset(bytes(m), 0xAA, sizeof(m));
}

static float fromBits(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof(f));
    return f;
}

int main() {
    CMouseControllerState m;

    // Ctor (C1): everything zero except padding byte 0x07.
    poison(m);
    CMouseControllerState_Ctor(&m);
    for (int i = 0; i < 0x14; i++)
        CHECK(bytes(m)[i] == (i == 0x07 ? 0xAA : 0));
    CHECK(!CMouseControllerState_CheckForInput(&m));

    // Ctor (C2): same behaviour.
    poison(m);
    CMouseControllerState_CtorBase(&m);
    for (int i = 0; i < 0x14; i++)
        CHECK(bytes(m)[i] == (i == 0x07 ? 0xAA : 0));

    // Clear: only the seven button bytes; padding, wheel and
    // amount survive (quirk), so input can still be reported.
    poison(m);
    m.m_fWheelMoved = 3.0f;
    m.m_AmountMoved.x = 1.5f;
    m.m_AmountMoved.y = -2.5f;
    CMouseControllerState_Clear(&m);
    for (int i = 0; i < 7; i++)
        CHECK(bytes(m)[i] == 0);
    CHECK(bytes(m)[0x07] == 0xAA);
    CHECK(m.m_fWheelMoved == 3.0f);
    CHECK(m.m_AmountMoved.x == 1.5f && m.m_AmountMoved.y == -2.5f);
    CHECK(CMouseControllerState_CheckForInput(&m));

    // CheckForInput: each button byte, any nonzero value.
    for (int i = 0; i < 7; i++) {
        poison(m);
        CMouseControllerState_Ctor(&m);
        bytes(m)[i] = 0x80;
        CHECK(CMouseControllerState_CheckForInput(&m));
    }

    // Quirk: m_fWheelMoved alone is not input; padding byte
    // alone is not input either.
    poison(m);
    CMouseControllerState_Ctor(&m);
    m.m_fWheelMoved = -1.0f;
    CHECK(!CMouseControllerState_CheckForInput(&m));
    bytes(m)[0x07] = 0xFF;
    CHECK(!CMouseControllerState_CheckForInput(&m));

    // Amount moved: x or y, either sign; -0.0f is no input,
    // NaN is input (fcmp semantics).
    m.m_AmountMoved.x = 0.25f;
    CHECK(CMouseControllerState_CheckForInput(&m));
    m.m_AmountMoved.x = fromBits(0x80000000u); // -0.0f
    CHECK(!CMouseControllerState_CheckForInput(&m));
    m.m_AmountMoved.y = -0.25f;
    CHECK(CMouseControllerState_CheckForInput(&m));
    m.m_AmountMoved.y = fromBits(0x80000000u); // -0.0f
    CHECK(!CMouseControllerState_CheckForInput(&m));
    m.m_AmountMoved.x = fromBits(0x7FC00000u); // NaN
    CHECK(CMouseControllerState_CheckForInput(&m));
    m.m_AmountMoved.x = 0.0f;
    m.m_AmountMoved.y = fromBits(0xFFC00000u); // -NaN
    CHECK(CMouseControllerState_CheckForInput(&m));

    if (failures == 0)
        std::printf("test_mouse_controller_state: all OK\n");
    return failures ? 1 : 0;
}
