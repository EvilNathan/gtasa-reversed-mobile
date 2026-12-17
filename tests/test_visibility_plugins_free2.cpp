// Host tests for VisibilityPluginsFree2 (reversed, not
// device-verified). Both callbacks are static (_ZL...) in
// the original TU, so this test includes the .cpp to reach
// them — do NOT also link VisibilityPluginsFree2.cpp into
// the test executable. CVisibilityPlugins::
// ms_atomicPluginOffset (already reversed in
// Renderer/VisibilityPlugins.cpp) gets a weak definition so
// the test can set it; the strong definition wins when
// integrated. No libc/libm/std::/vtable/typeinfo stubs.

#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/VisibilityPluginsFree2.h"

__attribute__((weak)) int32
    CVisibilityPlugins::ms_atomicPluginOffset = 0x20;

#include "../source/game/Renderer/VisibilityPluginsFree2.cpp"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static void* Data(std::uintptr_t value) {
    return reinterpret_cast<void*>(value);
}

int main() {
    alignas(16) static unsigned char buf[0x40];
    std::memset(buf, 0xEE, sizeof(buf));
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(buf);
    // Plugin info at buf + 0x20: index -3, id 0x0F0F.
    auto* info = reinterpret_cast<VisibilityPluginsFree2AtomicInfo*>(
        buf + 0x20);
    info->modelInfoIndex = -3;
    info->id = 0x0F0F;
    info->unknown = 0xDEADBEEF;

    // Set: only the low 16 bits of data are ORed in.
    CHECK(setClumpForAllAtomicsFlagCB(atomic, Data(0xFFFF0000F000)) ==
          atomic);
    CHECK(info->id == 0xFF0F);
    CHECK(info->modelInfoIndex == -3);
    CHECK(info->unknown == 0xDEADBEEF);
    CHECK(buf[0] == 0xEE && buf[0x20 + 8] == 0xEE);

    // Set with a sign-extended negative flag (caller shape):
    // data = -1 sets every bit.
    CHECK(setClumpForAllAtomicsFlagCB(
              atomic, Data(static_cast<std::uintptr_t>(-1))) == atomic);
    CHECK(info->id == 0xFFFF);

    // Clear: BIC with the low 16 bits only.
    CHECK(clearClumpForAllAtomicsFlagCB(atomic, Data(0x12340FF0)) ==
          atomic);
    CHECK(info->id == 0xF00F);
    CHECK(info->modelInfoIndex == -3);
    CHECK(info->unknown == 0xDEADBEEF);

    // Zero data is a no-op for both, return still atomic.
    CHECK(setClumpForAllAtomicsFlagCB(atomic, nullptr) == atomic);
    CHECK(clearClumpForAllAtomicsFlagCB(atomic, nullptr) == atomic);
    CHECK(info->id == 0xF00F);

    // The plugin offset is honoured (and sign-extended):
    // move it to 0 and check the id lands at buf + 2.
    CVisibilityPlugins::ms_atomicPluginOffset = 0;
    *reinterpret_cast<uint16*>(buf + 2) = 0x0001;
    CHECK(setClumpForAllAtomicsFlagCB(atomic, Data(0x8000)) == atomic);
    CHECK(*reinterpret_cast<uint16*>(buf + 2) == 0x8001);
    CHECK(info->id == 0xF00F); // old slot untouched
    CVisibilityPlugins::ms_atomicPluginOffset = 0x20;

    if (failures == 0)
        std::printf("test_visibility_plugins_free2: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
