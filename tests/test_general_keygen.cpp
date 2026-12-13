// Host tests for CGeneral + CKeyGen. Expected values computed by
// emulating the disassembly (float32) in Python; hash values from
// the CRC-32 table extracted from the locked binary at 0x885dac
// (= ~zlib_crc32, no final xor). No device, no game process.
#include <cmath>
#include <cstdio>
#include <limits>

#include "../source/game/Core/General.h"
#include "../source/game/Core/KeyGen.h"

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
    constexpr float kPi = 3.1415927f;
    constexpr float kTwoPi = 6.2831855f;

    // GetRadianAngleBetweenPoints / GetAngleBetweenPoints quadrants.
    CHECK(Near(CGeneral::GetRadianAngleBetweenPoints(0, 0, 1, 1),
               2.3561945f));   // 3pi/4
    CHECK(Near(CGeneral::GetRadianAngleBetweenPoints(0, 0, -1, 1),
               -2.3561945f));
    CHECK(Near(CGeneral::GetRadianAngleBetweenPoints(0, 0, 1, -1),
               0.7853982f));   // pi/4
    CHECK(Near(CGeneral::GetRadianAngleBetweenPoints(0, 0, -1, -1),
               -0.7853982f));
    CHECK(Near(CGeneral::GetAngleBetweenPoints(0, 0, 1, 1), 135.0f));
    CHECK(Near(CGeneral::GetAngleBetweenPoints(0, 0, 1, -1), 45.0f));
    // dy == 0 -> 0.0001f quirk: same point gives -180 deg, and a
    // purely horizontal delta overshoots 90 deg slightly.
    CHECK(Near(CGeneral::GetAngleBetweenPoints(5, 5, 5, 5), -180.0f));
    CHECK(Near(CGeneral::GetRadianAngleBetweenPoints(0, 0, 0, 1), -kPi));
    CHECK(Near(CGeneral::GetAngleBetweenPoints(0, 0, 1, 0),
               90.00573f));

    // LimitAngle wraps into [-180, 180).
    CHECK(CGeneral::LimitAngle(0.0f) == 0.0f);
    CHECK(CGeneral::LimitAngle(180.0f) == -180.0f);
    CHECK(CGeneral::LimitAngle(-180.0f) == -180.0f);
    CHECK(CGeneral::LimitAngle(540.0f) == -180.0f);
    CHECK(CGeneral::LimitAngle(-270.0f) == 90.0f);
    CHECK(std::isnan(CGeneral::LimitAngle(
        std::numeric_limits<float>::quiet_NaN())));

    // LimitRadianAngle wraps into [-pi, pi); input clamped to
    // [-25, 25] first, NaN becomes -25 then wraps to ~0.1327.
    CHECK(Near(CGeneral::LimitRadianAngle(0.5f), 0.5f));
    CHECK(Near(CGeneral::LimitRadianAngle(kPi), -kPi));
    CHECK(Near(CGeneral::LimitRadianAngle(4.0f), 4.0f - kTwoPi));
    CHECK(Near(CGeneral::LimitRadianAngle(-4.0f), -4.0f + kTwoPi));
    CHECK(Near(CGeneral::LimitRadianAngle(100.0f),
               25.0f - 4.0f * kTwoPi));
    CHECK(Near(CGeneral::LimitRadianAngle(
                   std::numeric_limits<float>::quiet_NaN()),
               -25.0f + 4.0f * kTwoPi));

    // GetATanOfXY: [0, 2pi], (0,0) -> 0 but (+x,0) -> 2pi quirk.
    CHECK(CGeneral::GetATanOfXY(0.0f, 0.0f) == 0.0f);
    CHECK(Near(CGeneral::GetATanOfXY(1.0f, 0.0f), kTwoPi));
    CHECK(Near(CGeneral::GetATanOfXY(1.0f, 1.0f), 0.7853982f));
    CHECK(Near(CGeneral::GetATanOfXY(0.0f, 1.0f), 1.5707964f));
    CHECK(Near(CGeneral::GetATanOfXY(-1.0f, 1.0f), 2.3561945f));
    CHECK(Near(CGeneral::GetATanOfXY(-1.0f, 0.0f), kPi));
    CHECK(Near(CGeneral::GetATanOfXY(-1.0f, -1.0f), 3.926991f));
    CHECK(Near(CGeneral::GetATanOfXY(0.0f, -1.0f), 4.712389f));
    CHECK(Near(CGeneral::GetATanOfXY(1.0f, -1.0f), 5.4977875f));
    CHECK(Near(CGeneral::GetATanOfXY(2.0f, 1.0f), 0.4636476f));
    CHECK(Near(CGeneral::GetATanOfXY(1.0f, 2.0f), 1.1071488f));

    // GetNodeHeadingFromVector: 8 compass points, (0,0) -> 4.
    CHECK(CGeneral::GetNodeHeadingFromVector(0.0f, 1.0f) == 0);
    CHECK(CGeneral::GetNodeHeadingFromVector(1.0f, 1.0f) == 1);
    CHECK(CGeneral::GetNodeHeadingFromVector(1.0f, 0.0f) == 2);
    CHECK(CGeneral::GetNodeHeadingFromVector(1.0f, -1.0f) == 3);
    CHECK(CGeneral::GetNodeHeadingFromVector(0.0f, -1.0f) == 4);
    CHECK(CGeneral::GetNodeHeadingFromVector(-1.0f, -1.0f) == 5);
    CHECK(CGeneral::GetNodeHeadingFromVector(-1.0f, 0.0f) == 6);
    CHECK(CGeneral::GetNodeHeadingFromVector(-1.0f, 1.0f) == 7);
    CHECK(CGeneral::GetNodeHeadingFromVector(0.0f, 0.0f) == 4);

    // SolveQuadratic: x^2-3x+2 -> out1=1, out2=2; no real roots
    // leaves outputs untouched; NaN discriminant returns false.
    {
        float r1 = -9.0f, r2 = -9.0f;
        CHECK(CGeneral::SolveQuadratic(1.0f, -3.0f, 2.0f, r1, r2));
        CHECK(Near(r1, 1.0f) && Near(r2, 2.0f));
        r1 = r2 = -9.0f;
        CHECK(!CGeneral::SolveQuadratic(1.0f, 0.0f, 1.0f, r1, r2));
        CHECK(r1 == -9.0f && r2 == -9.0f);
        CHECK(!CGeneral::SolveQuadratic(
            std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f,
            r1, r2));
        CHECK(CGeneral::SolveQuadratic(2.0f, 0.0f, -8.0f, r1, r2));
        CHECK(Near(r1, -2.0f) && Near(r2, 2.0f));
    }

    // CKeyGen: seed/no-final-xor CRC-32. Known values from the
    // extracted table (GetKey(s) == ~zlib_crc32(s)).
    CHECK(CKeyGen::GetKey("") == 0xFFFFFFFFu);
    CHECK(CKeyGen::GetKey("a") == 0x174841BCu);
    CHECK(CKeyGen::GetKey("A") == 0x2C266174u);
    CHECK(CKeyGen::GetKey("test") == 0x278081F3u);
    CHECK(CKeyGen::GetKey("TEST") == 0x11156C47u);
    CHECK(CKeyGen::GetKey("landstal") == 0x7C84D5FFu);
    CHECK(CKeyGen::GetKey("infernus") == 0x19B49BCCu);
    // Length overload: exact byte count, embedded NULs hashed,
    // length < 1 returns the seed.
    CHECK(CKeyGen::GetKey("testXYZ", 4) == CKeyGen::GetKey("test"));
    CHECK(CKeyGen::GetKey("a\0b", 3) != CKeyGen::GetKey("a"));
    CHECK(CKeyGen::GetKey("test", 0) == 0xFFFFFFFFu);
    CHECK(CKeyGen::GetKey("test", -5) == 0xFFFFFFFFu);
    // Uppercase variant folds case before hashing.
    CHECK(CKeyGen::GetUppercaseKey("test") == CKeyGen::GetKey("TEST"));
    CHECK(CKeyGen::GetUppercaseKey("TeSt123") ==
          CKeyGen::GetKey("TEST123"));
    CHECK(CKeyGen::GetUppercaseKey("") == 0xFFFFFFFFu);
    // Append continues a key; empty append is identity, and
    // split hashing equals whole-string hashing.
    CHECK(CKeyGen::AppendStringToKey(0x12345678u, "") == 0x12345678u);
    CHECK(CKeyGen::AppendStringToKey(CKeyGen::GetKey("te"), "st") ==
          CKeyGen::GetKey("test"));

    if (failures == 0) {
        std::printf("all general/keygen tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
