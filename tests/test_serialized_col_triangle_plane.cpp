// Host tests for CSerializedColTrianglePlane::Fixup (0x4D2780).
// No device, no game process, no external stubs needed: the only
// external is malloc (TERAMATI via PLT 0x224150).
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "../source/game/Core/SerializedColTrianglePlane.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

int main() {
    // Normal xyz scaled by 1/4096; offset int16 stored UNSCALED
    // as float (quirk TERAMATI: no fmul for the offset store);
    // principal axis copied; stride 0x0A in, 0x14 out.
    {
        CSerializedColTrianglePlane in[2] = {
            {{4096, -2048, 8192}, 12345, 5},
            {{-4096, 0, 1024}, -7, 0},
        };
        CColTrianglePlane* out =
            CSerializedColTrianglePlane::Fixup(in, 2);
        CHECK(out != nullptr);
        CHECK(Near(out[0].m_compressedNormal.x, 1.0f));
        CHECK(Near(out[0].m_compressedNormal.y, -0.5f));
        CHECK(Near(out[0].m_compressedNormal.z, 2.0f));
        CHECK(Near(out[0].m_compressedNormalOffset, 12345.0f));
        CHECK(out[0].m_nPrincipalAxis == 5);
        CHECK(Near(out[1].m_compressedNormal.x, -1.0f));
        CHECK(Near(out[1].m_compressedNormal.y, 0.0f));
        CHECK(Near(out[1].m_compressedNormal.z, 0.25f));
        CHECK(Near(out[1].m_compressedNormalOffset, -7.0f));
        CHECK(out[1].m_nPrincipalAxis == 0);
        std::free(out);
    }

    // count 0: malloc(0) still called, loop skipped, result is
    // freeable (null or a unique pointer, host-dependent).
    {
        CColTrianglePlane* out =
            CSerializedColTrianglePlane::Fixup(nullptr, 0);
        std::free(out);
    }

    // Negative count: sign-extended count * 0x14 is a huge
    // malloc request, loop skipped (cmp count < 1, TERAMATI);
    // on this host malloc fails and nullptr is returned as-is.
    {
        CColTrianglePlane* out =
            CSerializedColTrianglePlane::Fixup(nullptr, -1);
        CHECK(out == nullptr);
        std::free(out);
    }

    if (failures == 0)
        std::printf("test_serialized_col_triangle_plane: OK\n");
    return failures == 0 ? 0 : 1;
}
