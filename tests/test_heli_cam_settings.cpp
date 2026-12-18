// Host tests for CHeliCamSettings (HeliCamSettings.cpp).
// Pure-logic and quirk checks only; no device. No stubs needed:
// the only external is libc rand(), which must not be stubbed.
#undef NDEBUG
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/HeliCamSettings.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            return 1;                                                   \
        }                                                               \
    } while (0)

static bool ByteIs(const CHeliCamSettings& s, std::size_t off,
                   unsigned char v) {
    return reinterpret_cast<const unsigned char*>(&s)[off] == v;
}

int main() {
    // Ctor runs SetDefault (gHCM global-init in the original).
    CHECK(gHCM.m_fDistEnd == 50.0f);
    CHECK(gHCM.m_zoomDuration == 4000);

    CHeliCamSettings s;
    CHECK(s.m_fDistEnd == 50.0f && s.m_fDistStart == 30.0f);
    CHECK(s.m_fHeightOffset == 55.0f && s.m_fSideOffset == 50.0f);
    CHECK(s.m_field28 == 0.05f);
    CHECK(s.m_fFovStart == 70.0f && s.m_fFovEnd == 22.0f);
    CHECK(s.m_field34 == 1.0f && s.m_field38 == 0.0f);
    CHECK(s.m_field3C == 10.0f);
    CHECK(!s.m_bField40 && !s.m_bField5C && !s.m_bField80);
    CHECK(!s.m_bNoFovZoom && !s.m_bZoomTriggered);
    CHECK(s.m_counter44 == 30 && s.m_counterMax48 == 30);
    CHECK(s.m_numAttempts58 == 8);
    CHECK(s.m_counterMax60 == 60 && s.m_counter64 == 60);
    CHECK(s.m_fDistZoomStart == 100.0f && s.m_fDistZoomEnd == 110.0f);
    CHECK(s.m_fZoomAmount == 10.0f && s.m_fMinDist == 5.0f); // stp @0x68 (0x4C0B34)
    CHECK(s.m_field78 == 12.0f && s.m_field7C == 48.0f);
    CHECK(s.m_fZoomThreshold == 0.75f && s.m_zoomDuration == 4000);

    // SetDefault quirk: vectors, m_fFovZoomFrom, zoom times and
    // padding are NOT written (sentinel bytes survive).
    std::memset(static_cast<void*>(&s), 0xAB, sizeof(s));
    s.SetDefault();
    CHECK(s.m_fDistEnd == 50.0f && s.m_zoomDuration == 4000);
    for (std::size_t i = 0x00; i < 0x18; i++)
        CHECK(ByteIs(s, i, 0xAB)); // m_vecEnd + m_vecStart
    for (std::size_t i = 0x41; i < 0x44; i++)
        CHECK(ByteIs(s, i, 0xAB));
    for (std::size_t i = 0x4C; i < 0x58; i++)
        CHECK(ByteIs(s, i, 0xAB)); // m_vecSaved
    for (std::size_t i = 0x5D; i < 0x60; i++)
        CHECK(ByteIs(s, i, 0xAB));
    for (std::size_t i = 0x82; i < 0x88; i++)
        CHECK(ByteIs(s, i, 0xAB)); // pad + m_fFovZoomFrom
    for (std::size_t i = 0x89; i < 0x94; i++)
        CHECK(ByteIs(s, i, 0xAB)); // pad + zoom times

    // Reset: only the seven writes; everything else survives.
    s.SetDefault();
    s.m_bField40 = s.m_bField5C = s.m_bField80 = true;
    s.m_bNoFovZoom = s.m_bZoomTriggered = true;
    s.m_counter44 = 7;
    s.m_counterMax48 = 31;
    s.m_counter64 = 9;
    s.m_counterMax60 = 61;
    s.m_fFovStart = 80.0f;
    s.m_fFovEnd = 25.0f;
    s.m_field7C = -1.0f;
    s.m_fDistEnd = 123.0f; // randomised value must survive
    s.m_vecEnd = CVector(1.0f, 2.0f, 3.0f);
    s.m_fFovZoomFrom = 66.0f;
    s.m_timeZoomStart = 111;
    s.Reset();
    CHECK(!s.m_bField40 && !s.m_bField5C && !s.m_bField80);
    CHECK(!s.m_bNoFovZoom && !s.m_bZoomTriggered);
    CHECK(s.m_counter44 == 31); // copied from m_counterMax48
    CHECK(s.m_counter64 == 61); // copied from m_counterMax60
    CHECK(s.m_field7C == 55.0f); // 80 - 25
    CHECK(s.m_fDistEnd == 123.0f);
    CHECK(s.m_vecEnd.x == 1.0f && s.m_vecEnd.z == 3.0f);
    CHECK(s.m_fFovZoomFrom == 66.0f && s.m_timeZoomStart == 111);

    // RandomiseABit: exact factor sequence for a fixed seed.
    // Re-seeding and replaying rand() must reproduce each field
    // bit-for-bit (fma(rand * 2^-31, scale, base), offset order).
    s.SetDefault();
    std::srand(12345);
    s.RandomiseABit();
    std::srand(12345);
    auto factor = [](float scale, float base) {
        return std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f,
                         scale, base);
    };
    CHECK(s.m_fDistEnd == 50.0f * factor(1.4f, 0.1f));
    CHECK(s.m_fDistStart == 30.0f * factor(0.5f, 0.5f));
    CHECK(s.m_fHeightOffset == 55.0f * factor(0.5f, 0.5f));
    CHECK(s.m_fSideOffset == 50.0f * factor(0.5f, 0.5f));
    CHECK(s.m_field28 == 0.05f * factor(1.5f, 0.5f));
    // Untouched by RandomiseABit.
    CHECK(s.m_fFovStart == 70.0f && s.m_counter44 == 30);
    CHECK(s.m_zoomDuration == 4000);

    // Factor ranges over many seeds (top end never reached:
    // divisor is 2^31, not RAND_MAX).
    for (unsigned seed = 1; seed <= 200; seed++) {
        s.SetDefault();
        std::srand(seed);
        s.RandomiseABit();
        CHECK(s.m_fDistEnd >= 5.0f && s.m_fDistEnd < 75.0f);
        CHECK(s.m_fDistStart >= 15.0f && s.m_fDistStart < 30.0f);
        CHECK(s.m_fHeightOffset >= 27.5f && s.m_fHeightOffset < 55.0f);
        CHECK(s.m_fSideOffset >= 25.0f && s.m_fSideOffset < 50.0f);
        CHECK(s.m_field28 >= 0.025f && s.m_field28 < 0.1f);
    }

    std::printf("test_heli_cam_settings: OK\n");
    return 0;
}
