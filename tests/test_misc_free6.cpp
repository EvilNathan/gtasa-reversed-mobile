// Host tests for MiscFree6 (6 free functions). No device.
// Externals already reversed elsewhere (CClock statics in
// Clock.cpp, TheCamera in Camera.cpp) are stubbed weak so the
// strong real definitions win if linked in. TheCamera is raw
// storage (CPlaceable base layout only); nothing is
// constructed and no vptr is asserted.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/MiscFree6.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(actual, expected)                                       \
    do {                                                                \
        const float a_ = (actual), e_ = (expected);                     \
        if (!(std::fabs(a_ - e_) < 1e-6f)) {                            \
            std::printf("FAIL %s:%d: %s = %f, want %f\n", __FILE__,     \
                        __LINE__, #actual, a_, e_);                     \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- weak stubs: reversed externals --------------------------
__attribute__((weak)) uint8 CClock::ms_nGameClockHours = 0;
__attribute__((weak)) uint8 CClock::ms_nGameClockMinutes = 0;
__attribute__((weak)) uint16 CClock::ms_nGameClockSeconds = 0;
__attribute__((weak, aligned(8))) char TheCamera[0x20]
    asm("TheCamera");

namespace {

void SetClock(int32 h, int32 m, int32 s) {
    CClock::ms_nGameClockHours = static_cast<uint8>(h);
    CClock::ms_nGameClockMinutes = static_cast<uint8>(m);
    CClock::ms_nGameClockSeconds = static_cast<uint16>(s);
}

// Camera at (x, y) via simple transform (m_pMat = null), or
// via a matrix (tx/ty at +0x30) when useMatrix. Transform is
// deliberately set elsewhere in the matrix case.
alignas(8) char g_matrix[0x50];
void SetCamera(float x, float y, bool useMatrix) {
    std::memset(TheCamera, 0, 0x20);
    std::memset(g_matrix, 0, sizeof(g_matrix));
    float* transform = reinterpret_cast<float*>(TheCamera + 0x08);
    transform[0] = useMatrix ? 9999.0f : x;
    transform[1] = useMatrix ? 9999.0f : y;
    float* matPos = reinterpret_cast<float*>(g_matrix + 0x30);
    matPos[0] = x;
    matPos[1] = y;
    void* mat = useMatrix ? static_cast<void*>(g_matrix) : nullptr;
    std::memcpy(TheCamera + 0x18, &mat, sizeof(mat));
}

} // namespace

int main() {
    // TaskIsFighting: mask-selected 1020..1029, plus 1101/1502.
    const bool kMask[10] = {true,  false, true,  true,  true,
                            false, true,  false, true,  true};
    for (int32 i = 0; i < 10; ++i)
        CHECK(TaskIsFighting(1020 + i) == kMask[i]);
    CHECK(!TaskIsFighting(1019));
    CHECK(!TaskIsFighting(1030));
    CHECK(TaskIsFighting(1101));
    CHECK(!TaskIsFighting(1100));
    CHECK(!TaskIsFighting(1102));
    CHECK(TaskIsFighting(1502));
    CHECK(!TaskIsFighting(1501));
    CHECK(!TaskIsFighting(1503));
    CHECK(!TaskIsFighting(0));
    CHECK(!TaskIsFighting(-1));
    CHECK(!TaskIsFighting(-1020));

    // Atomic CBs: bit 2 of flags byte +0x02 gates the store;
    // return is always the object; other bits do not count.
    for (int32 which = 0; which < 2; ++which) {
        auto cb = which == 0 ? GetBikeAtomicObjectCB
                             : GetBoatAtomicObjectCB;
        alignas(8) uint8 raw[0x10] = {};
        RwObject* object = reinterpret_cast<RwObject*>(raw);
        RwObject* sentinel = reinterpret_cast<RwObject*>(raw + 8);
        RwObject* out = sentinel;
        raw[2] = 0x04;
        CHECK(cb(object, &out) == object);
        CHECK(out == object);
        out = sentinel;
        raw[2] = 0xFB; // every bit except bit 2
        CHECK(cb(object, &out) == object);
        CHECK(out == sentinel); // untouched
        raw[2] = 0xFF;
        CHECK(cb(object, &out) == object);
        CHECK(out == object);
        raw[2] = 0x00;
        out = sentinel;
        CHECK(cb(object, &out) == object);
        CHECK(out == sentinel);
        // Unflagged path never dereferences data.
        CHECK(cb(object, nullptr) == object);
    }

    // CranesLoad: bare ret, writes nothing, null-safe.
    uint8 buf[4] = {1, 2, 3, 4};
    CranesLoad(buf, 4);
    CHECK(buf[0] == 1 && buf[1] == 2 && buf[2] == 3 && buf[3] == 4);
    CranesLoad(nullptr, 0);
    CranesLoad(nullptr, 0xFFFFFFFFu);

    // FadeVectorLocation: 2D, z ignored, both camera paths.
    for (int32 useMatrix = 0; useMatrix < 2; ++useMatrix) {
        SetCamera(0.0f, 0.0f, useMatrix != 0);
        CHECK_F(FadeVectorLocation(CVector(0, 0, 500), 10), 0.0f);
        CHECK_F(FadeVectorLocation(CVector(10, 0, 0), 10), 0.0f);
        CHECK_F(FadeVectorLocation(CVector(60, 0, 0), 10), 0.5f);
        CHECK_F(FadeVectorLocation(CVector(30, 40, 0), 0), 0.5f);
        CHECK_F(FadeVectorLocation(CVector(110, 0, 0), 10), 1.0f);
        CHECK_F(FadeVectorLocation(CVector(1000, 0, 0), 10), 1.0f);
        // Negative range: dist 0 is inside the ramp.
        CHECK_F(FadeVectorLocation(CVector(0, 0, 0), -50), 0.5f);
    }
    SetCamera(100.0f, 200.0f, false);
    CHECK_F(FadeVectorLocation(CVector(100, 260, 0), 10), 0.5f);
    CHECK(std::isnan(FadeVectorLocation(
        CVector(std::nanf(""), 0, 0), 10)));

    // GetDayNightBalance: night 1, dawn ramp, day 0, dusk ramp.
    SetClock(0, 0, 0);
    CHECK_F(GetDayNightBalance(), 1.0f);
    SetClock(5, 59, 0);
    CHECK_F(GetDayNightBalance(), 1.0f);
    SetClock(6, 0, 0);
    CHECK_F(GetDayNightBalance(), 1.0f);
    SetClock(6, 30, 0);
    CHECK_F(GetDayNightBalance(), 0.5f);
    SetClock(6, 59, 30); // seconds count: (420-419.5)/60
    CHECK_F(GetDayNightBalance(), 0.5f / 60.0f);
    SetClock(7, 0, 0);
    CHECK_F(GetDayNightBalance(), 0.0f);
    SetClock(12, 0, 0);
    CHECK_F(GetDayNightBalance(), 0.0f);
    SetClock(19, 59, 59);
    CHECK_F(GetDayNightBalance(), 0.0f);
    SetClock(20, 0, 0);
    CHECK_F(GetDayNightBalance(), 0.0f);
    SetClock(20, 30, 0);
    CHECK_F(GetDayNightBalance(), 0.5f);
    SetClock(20, 59, 30);
    CHECK_F(GetDayNightBalance(), 59.5f / 60.0f);
    SetClock(21, 0, 0);
    CHECK_F(GetDayNightBalance(), 1.0f);
    SetClock(23, 59, 59);
    CHECK_F(GetDayNightBalance(), 1.0f);

    if (failures == 0)
        std::printf("test_misc_free6: OK\n");
    return failures ? 1 : 0;
}
