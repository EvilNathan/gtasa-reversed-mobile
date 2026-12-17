// Host tests for RwColorFree (bacolor.cpp). No device, no game
// process. The only observable behaviour of _rwColorOpen /
// _rwColorClose is returning instance verbatim (the static
// numInstances count has no reader), so that is what is
// checked, plus the canonical RwRGBA / RwRGBAReal layout.
// No stubs: RwColorFree.cpp references nothing external.
#undef NDEBUG
#include "../source/game/Renderer/RwColorFree.h"

#include <cstddef>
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

int main() {
    // ---- canonical layout (bacolor.h, DWARF) --------------------
    CHECK(sizeof(RwRGBA) == 0x4);
    CHECK(offsetof(RwRGBA, red) == 0x00);
    CHECK(offsetof(RwRGBA, green) == 0x01);
    CHECK(offsetof(RwRGBA, blue) == 0x02);
    CHECK(offsetof(RwRGBA, alpha) == 0x03);
    CHECK(sizeof(RwRGBAReal) == 0x10);
    CHECK(offsetof(RwRGBAReal, red) == 0x00);
    CHECK(offsetof(RwRGBAReal, green) == 0x04);
    CHECK(offsetof(RwRGBAReal, blue) == 0x08);
    CHECK(offsetof(RwRGBAReal, alpha) == 0x0C);
    // Member order in memory: red, green, blue, alpha.
    RwRGBA c{0x11, 0x22, 0x33, 0x44};
    unsigned char bytes[4];
    std::memcpy(bytes, &c, 4);
    CHECK(bytes[0] == 0x11 && bytes[1] == 0x22 &&
          bytes[2] == 0x33 && bytes[3] == 0x44);

    // ---- Open/Close return instance verbatim --------------------
    int dummy = 0;
    CHECK(_rwColorOpen(&dummy, 0, 0) == &dummy);
    CHECK(_rwColorClose(&dummy, 0, 0) == &dummy);
    // nullptr is returned as-is; nothing is dereferenced.
    CHECK(_rwColorOpen(nullptr, 0x40, 8) == nullptr);
    CHECK(_rwColorClose(nullptr, 0x40, 8) == nullptr);
    // offset/size are ignored, including negative extremes.
    CHECK(_rwColorOpen(&dummy, -1, -12345) == &dummy);
    CHECK(_rwColorClose(&dummy, 0x7FFFFFFF,
                        static_cast<int32>(0x80000000u)) == &dummy);
    // The instance block itself is untouched.
    unsigned char block[16];
    std::memset(block, 0xA5, sizeof(block));
    CHECK(_rwColorOpen(block, 4, 16) == block);
    CHECK(_rwColorClose(block, 4, 16) == block);
    for (unsigned char b : block)
        CHECK(b == 0xA5);

    // ---- unbalanced / repeated cycles are harmless --------------
    // Close without a matching Open (count goes negative in the
    // original; not observable, must not crash or alter returns).
    for (int i = 0; i < 100; ++i)
        CHECK(_rwColorClose(&dummy, i, i) == &dummy);
    for (int i = 0; i < 100; ++i)
        CHECK(_rwColorOpen(&dummy, i, i) == &dummy);
    for (int i = 0; i < 1000; ++i) {
        CHECK(_rwColorOpen(nullptr, 0, 0) == nullptr);
        CHECK(_rwColorClose(nullptr, 0, 0) == nullptr);
    }

    if (failures == 0)
        std::printf("test_rw_color_free: all checks passed\n");
    return failures ? 1 : 0;
}
