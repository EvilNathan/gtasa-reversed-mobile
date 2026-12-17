// Host tests for ImplSkinning (reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_impl_skinning.cpp
//            source/game/Renderer/ImplSkinning.cpp
// No external calls besides memcpy, so no stubs at all (no
// libc/libm/std::/new/delete/vtable/typeinfo stubs either).
#undef NDEBUG
#include "../source/game/Renderer/ImplSkinning.h"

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

int main() {
    // .bss initial state: empty, clean, zeroed buffer.
    CHECK(!emu_InternalSkinMatricesDirty());
    CHECK(skin_num == 0);
    CHECK(emu_InternalSkinGetVectorCount() == 0);
    CHECK(emu_InternalSkinGetMatrices() == &skin_map[0][0]);
    bool allZero = true;
    for (int i = 0; i < 128; i++)
        for (int j = 0; j < 12; j++)
            allZero = allZero && skin_map[i][j] == 0.0f;
    CHECK(allZero);

    // Set 2 matrices: exact copy, rest untouched, dirty set,
    // vector count = 2 * 3.
    float mats[2][12];
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 12; j++)
            mats[i][j] = i * 100.0f + j + 0.5f;
    emu_SkinSetMatrices(&mats[0][0], 2);
    CHECK(emu_InternalSkinMatricesDirty());
    CHECK(skin_dirty);
    CHECK(skin_num == 2);
    CHECK(emu_InternalSkinGetVectorCount() == 6);
    CHECK(std::memcmp(skin_map, mats, sizeof(mats)) == 0);
    CHECK(skin_map[2][0] == 0.0f);
    CHECK(emu_InternalSkinGetMatrices()[12] == mats[1][0]);

    // ClearDirty only clears the flag.
    emu_InternalSkinClearDirty();
    CHECK(!emu_InternalSkinMatricesDirty());
    CHECK(skin_num == 2);
    CHECK(skin_map[1][11] == mats[1][11]);

    // A smaller overwrite leaves the stale tail in place.
    float one[12];
    for (int j = 0; j < 12; j++)
        one[j] = -1.0f - j;
    emu_SkinSetMatrices(one, 1);
    CHECK(skin_num == 1);
    CHECK(emu_InternalSkinGetVectorCount() == 3);
    CHECK(std::memcmp(skin_map[0], one, sizeof(one)) == 0);
    CHECK(skin_map[1][0] == mats[1][0]); // stale, quirk kept

    // Zero count: copies nothing, still stores 0 and sets
    // dirty (quirk kept).
    emu_InternalSkinClearDirty();
    emu_SkinSetMatrices(one, 0);
    CHECK(emu_InternalSkinMatricesDirty());
    CHECK(skin_num == 0);
    CHECK(emu_InternalSkinGetVectorCount() == 0);
    CHECK(skin_map[0][0] == one[0]);

    // Full 128-matrix buffer, the largest in-bounds count.
    static float full[128][12];
    for (int i = 0; i < 128; i++)
        for (int j = 0; j < 12; j++)
            full[i][j] = i + j / 16.0f;
    emu_SkinSetMatrices(&full[0][0], 128);
    CHECK(skin_num == 128);
    CHECK(emu_InternalSkinGetVectorCount() == 384);
    CHECK(std::memcmp(skin_map, full, sizeof(full)) == 0);

    // Vector count wraps in int32 (skin_num poked directly;
    // setting it through emu_SkinSetMatrices would need an
    // out-of-bounds copy, which is the unclamped quirk).
    skin_num = -1;
    CHECK(emu_InternalSkinGetVectorCount() == -3);
    skin_num = 0x55555556; // * 3 == 0x100000002, wraps to 2
    CHECK(emu_InternalSkinGetVectorCount() == 2);
    skin_num = 0;

    if (failures == 0)
        std::printf("test_impl_skinning: all checks passed\n");
    return failures ? 1 : 0;
}
