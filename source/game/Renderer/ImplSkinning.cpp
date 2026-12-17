#include "ImplSkinning.h"

#include <cstring>

// ImplSkinning.cpp -- see ImplSkinning.h. Every body below is
// TERAMATI from the arm64 disassembly at the address in its
// comment. The only external call is memcpy (PLT 0x21BD80).

// TU globals, in original address order (.bss, zero-init).
float skin_map[128][12]; // :19, 0x892CA0, 0x1800 bytes
int32 skin_num;          // :20, 0x8944A0
bool skin_dirty;         // :21, 0x8944A4

static_assert(sizeof(skin_map) == 0x1800, "skin_map size");
static_assert(sizeof(skin_map[0]) == 0x30, "matrix stride");
static_assert(sizeof(skin_num) == 4, "skin_num size");
static_assert(sizeof(skin_dirty) == 1, "skin_dirty size");

// 0x2549B4 (:23)
bool emu_InternalSkinMatricesDirty() { return skin_dirty; }

// 0x2549C4 (:27)
void emu_InternalSkinClearDirty() { skin_dirty = false; }

// 0x2549D4 (:31)
float* emu_InternalSkinGetMatrices() { return &skin_map[0][0]; }

// 0x2549E0 (:35). add w0, w8, w8, lsl #1: skin_num * 3 with
// int32 wrap (quirk kept). The unsigned detour only avoids UB
// in our build; the bit pattern is the original's.
int32 emu_InternalSkinGetVectorCount() {
    return static_cast<int32>(static_cast<uint32>(skin_num) * 3u);
}

// 0x2549F4 (:39). smull x2, w19, #0x30: the byte count is the
// signed numMatrices * 48 sign-extended to 64 bits, with no
// clamp against the 128-matrix skin_map (quirk kept: >128
// overruns the buffer, <0 is a huge memcpy). skin_num and
// skin_dirty are stored only after the copy, in that order.
void emu_SkinSetMatrices(float* matrices, int32 numMatrices) {
    std::memcpy(skin_map, matrices,
                static_cast<std::size_t>(
                    static_cast<int64>(numMatrices) * 0x30));
    skin_num = numMatrices;
    skin_dirty = true;
}
