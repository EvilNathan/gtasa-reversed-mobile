// Host tests for CMousePointerStateHelper (reversed, not
// device-verified). No externals to stub: GetMouseSetUp touches
// only its return storage, and the global instance is defined
// by MousePointerStateHelper.cpp itself. libc/libm/std::/
// new/delete are never stubbed.

#undef NDEBUG

#include "../source/game/Core/MousePointerStateHelper.h"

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

#if defined(__x86_64__)
// SysV x86_64 passes the sret pointer as the first argument, so
// this declaration reaches the exact same symbol with explicit
// return storage and lets the test poison it first (on arm64
// sret travels in x8 instead; this is host-test-only).
extern "C" void GetMouseSetUpSret(CMouseControllerState* out,
                                  CMousePointerStateHelper* self)
    asm("_ZN24CMousePointerStateHelper13GetMouseSetUpEv");
#endif

static void checkZeroed(CMouseControllerState& m) {
    for (int i = 0; i < 7; i++)
        CHECK(bytes(m)[i] == 0);
    CHECK(m.m_fWheelMoved == 0.0f);
    CHECK(m.m_AmountMoved.x == 0.0f && m.m_AmountMoved.y == 0.0f);
    // Bit-exact +0.0f, not -0.0f.
    uint32_t bits;
    std::memcpy(&bits, &m.m_fWheelMoved, sizeof(bits));
    CHECK(bits == 0);
    std::memcpy(&bits, &m.m_AmountMoved.x, sizeof(bits));
    CHECK(bits == 0);
    std::memcpy(&bits, &m.m_AmountMoved.y, sizeof(bits));
    CHECK(bits == 0);
}

int main() {
    // Global instance: zero-initialised (.bss in the original).
    CHECK(!MousePointerStateHelper.m_bLeftAndRightInverted);
    CHECK(!MousePointerStateHelper.m_bUpAndDownInverted);

    // Every flag combination returns the same zeroed setup and
    // leaves `this` untouched (quirk: flags/`this` ignored).
    for (int lr = 0; lr <= 1; lr++) {
        for (int ud = 0; ud <= 1; ud++) {
            CMousePointerStateHelper helper;
            helper.m_bLeftAndRightInverted = lr != 0;
            helper.m_bUpAndDownInverted = ud != 0;
            CMouseControllerState setup = helper.GetMouseSetUp();
            checkZeroed(setup);
            CHECK(helper.m_bLeftAndRightInverted == (lr != 0));
            CHECK(helper.m_bUpAndDownInverted == (ud != 0));
            // Repeat call: still zeroed, still no side effects.
            CMouseControllerState again = helper.GetMouseSetUp();
            checkZeroed(again);
            CHECK(std::memcmp(bytes(setup), bytes(again), 7) == 0);
        }
    }

    // Via the global instance, as ControllerConfig does.
    MousePointerStateHelper.m_bUpAndDownInverted = true;
    CMouseControllerState fromGlobal =
        MousePointerStateHelper.GetMouseSetUp();
    checkZeroed(fromGlobal);
    CHECK(MousePointerStateHelper.m_bUpAndDownInverted);
    MousePointerStateHelper.m_bUpAndDownInverted = false;

#if defined(__x86_64__)
    // Quirk: padding byte 0x07 of the return storage is never
    // written; every other byte is zeroed.
    CMousePointerStateHelper helper{true, true};
    CMouseControllerState out;
    std::memset(bytes(out), 0xAA, sizeof(out));
    GetMouseSetUpSret(&out, &helper);
    for (int i = 0; i < 0x14; i++)
        CHECK(bytes(out)[i] == (i == 0x07 ? 0xAA : 0));
    CHECK(helper.m_bLeftAndRightInverted &&
          helper.m_bUpAndDownInverted);
#endif

    if (failures == 0)
        std::printf("test_mouse_pointer_state_helper: all OK\n");
    return failures ? 1 : 0;
}
