// Host tests for CSerializedColTriangle::Fixup (0x4D1EF4).
// No device, no game process. The only external is libc malloc
// (TERAMATI PLT target), so no stubs are needed.
#include <cstdio>
#include <cstdlib>

#include "../source/game/Core/SerializedColTriangle.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Expansion: uint16 indices zero-extend to int32 (0x8000 and
    // 0xFFFF stay positive), surface/lighting bytes copy across,
    // and the source array is left untouched.
    {
        CSerializedColTriangle src[3] = {
            {0, 1, 2, 0, 0},
            {0x8000, 0xFFFF, 0x1234, 0xAB, 0xFF},
            {65535, 0, 32768, 255, 1},
        };
        CColTriangle* out = CSerializedColTriangle::Fixup(src, 3);
        CHECK(out != nullptr);
        if (out) {
            CHECK(out[0].m_nIndex1 == 0 && out[0].m_nIndex2 == 1 &&
                  out[0].m_nIndex3 == 2 &&
                  out[0].m_nSurfaceType == 0 &&
                  out[0].m_nLighting == 0);
            CHECK(out[1].m_nIndex1 == 0x8000 &&
                  out[1].m_nIndex2 == 0xFFFF &&
                  out[1].m_nIndex3 == 0x1234 &&
                  out[1].m_nSurfaceType == 0xAB &&
                  out[1].m_nLighting == 0xFF);
            CHECK(out[2].m_nIndex1 == 65535 &&
                  out[2].m_nIndex2 == 0 &&
                  out[2].m_nIndex3 == 32768 &&
                  out[2].m_nSurfaceType == 255 &&
                  out[2].m_nLighting == 1);
            // Distinct allocation: writing the result must not
            // alias the source. (Tail padding 0x0E..0x0F of each
            // CColTriangle is uninitialised malloc memory in the
            // original, so it is deliberately not checked.)
            out[0].m_nIndex1 = 42;
            CHECK(src[0].m_nIndex1 == 0);
            std::free(out);
        }
        CHECK(src[1].m_nIndex1 == 0x8000 &&
              src[1].m_nSurfaceType == 0xAB);
    }

    // num < 1: loop is skipped (fromArray never dereferenced,
    // nullptr is fine) and the raw malloc result is returned
    // as-is, so it is only freed, never asserted on.
    {
        CColTriangle* out = CSerializedColTriangle::Fixup(nullptr, 0);
        std::free(out);
        out = CSerializedColTriangle::Fixup(nullptr, -1);
        std::free(out);
    }

    if (failures == 0)
        std::printf("test_serialized_col_triangle: OK\n");
    return failures ? 1 : 0;
}
