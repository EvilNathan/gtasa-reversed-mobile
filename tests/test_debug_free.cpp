// Host tests for the Core/Debug.cpp free functions
// (DebugFree, reversed, not device-verified). The three
// functions reference no externals (TERAMATI disassembly:
// bare ret / mov x0, xzr; ret), so no stubs are needed at
// all — in particular no libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Core/DebugFree.h"

#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    // SetupExceptionHandler installs nothing and is a no-op;
    // repeated calls are equally inert.
    SetupExceptionHandler();
    SetupExceptionHandler();

    // Quirk: both always return nullptr, never a real return
    // address / stack pointer, and stay nullptr across calls
    // (including after SetupExceptionHandler).
    CHECK(GetReturnAddress() == nullptr);
    CHECK(GetStackPointer() == nullptr);
    SetupExceptionHandler();
    CHECK(GetReturnAddress() == nullptr);
    CHECK(GetStackPointer() == nullptr);
    CHECK(GetReturnAddress() == GetStackPointer());

    if (failures == 0)
        std::printf("test_debug_free: all checks passed\n");
    return failures ? 1 : 0;
}
