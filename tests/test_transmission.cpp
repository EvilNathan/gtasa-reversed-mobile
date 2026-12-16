// Host tests for cTransmission (Vehicles/Transmission.cpp).
// CTimer::ms_fTimeStep is already reversed elsewhere
// (Core/Timer.cpp) and is stubbed weak at the front,
// out-of-line. No base class exists; no libc/std::/new/delete
// or vtable/typeinfo stubs, no vptr asserts. Reversed, NOT
// verified.
#undef NDEBUG
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Core/Timer.h"
#include "../source/game/Vehicles/Transmission.h"

__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(actual, expected)                                        \
    do {                                                                \
        const float a_ = (actual);                                      \
        const float e_ = (expected);                                    \
        if (!(std::fabs(a_ - e_) <= 1e-5f * (1.0f + std::fabs(e_)))) { \
            std::printf("FAIL %s:%d: %s = %g, expected %g\n",           \
                        __FILE__, __LINE__, #actual, a_, e_);           \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// m_GearRatio is private; reach it by offset like the other
// reversed TUs do for opaque layouts.
static float& Ratio(cTransmission& t, int gear, int field) {
    return reinterpret_cast<float*>(&t)[gear * 3 + field];
}

static cTransmission MakeTrans(uint8 gears = 5) {
    alignas(cTransmission) unsigned char buf[sizeof(cTransmission)];
    std::memset(buf, 0, sizeof(buf));
    cTransmission t;
    std::memcpy(&t, buf, sizeof(t));
    t.m_nDriveType = 'R';
    t.m_nEngineType = 'P';
    t.m_nNumberOfGears = gears;
    t.m_nFlags = 0;
    t.m_fEngineAcceleration = 2.5f;
    t.m_fEngineInertia = 1.0f;
    t.m_fMaxVelocity = 1.0f;
    t.m_fMaxFlatVelocity = 0.9f;
    t.m_fMaxReverseVelocity = -0.3f;
    t.m_fVelocity = 0.0f;
    t.InitGearRatios();
    return t;
}

int main() {
    CHECK(sizeof(cTransmission) == 0x68);
    CHECK(offsetof(cTransmission, m_nDriveType) == 0x48);
    CHECK(offsetof(cTransmission, m_fMaxVelocity) == 0x58);
    CHECK(offsetof(cTransmission, m_fVelocity) == 0x64);
    CHECK(sizeof(tGearRatio) == 0xC);

    // Globals keep their original .data initial values.
    CHECKF(TRANSMISSION_FREE_ACCELERATION, 0.1f);
    CHECKF(TRANSMISSION_SMOOTHER_FRAC, 0.85f);
    CHECKF(TRANSMISSION_AI_CHEAT_MULT, 1.2f);
    CHECKF(TRANSMISSION_NITROS_MULT, 2.0f);
    CHECKF(TRANSMISSION_AI_CHEAT_INERTIA_MULT, 0.75f);
    CHECKF(TRANSMISSION_NITROS_INERTIA_MULT, 0.5f);

    // Ctor is a bare ret: storage is left untouched.
    {
        alignas(cTransmission) unsigned char buf[sizeof(cTransmission)];
        std::memset(buf, 0xAA, sizeof(buf));
        cTransmission* t = new (buf) cTransmission();
        CHECK(buf[0] == 0xAA && buf[sizeof(buf) - 1] == 0xAA);
        t->DisplayGearRatios(); // bare ret, no-op
        CHECK(buf[0] == 0xAA);
    }

    // InitGearRatios: 5 gears, max velocity 1.
    {
        cTransmission t = MakeTrans();
        CHECKF(t.GetGearMaxVel(1), 0.28f);
        CHECKF(t.GetGearChangeUpVel(1), 0.28f * 0.6667f);
        CHECKF(t.GetGearChangeDownVel(1), -0.01f);
        CHECKF(t.GetGearMaxVel(2), 0.46f);
        CHECKF(t.GetGearChangeDownVel(2), 0.28f * 0.42f);
        CHECKF(t.GetGearChangeUpVel(2), 0.28f + 0.18f * 0.6667f);
        CHECKF(t.GetGearMaxVel(3), 0.64f);
        CHECKF(t.GetGearChangeDownVel(3), 0.46f - 0.18f + 0.18f * 0.42f);
        CHECKF(t.GetGearMaxVel(5), 1.0f);
        CHECKF(t.GetGearChangeUpVel(5), 1.0f);
        // Reverse gear.
        CHECKF(t.GetGearMaxVel(0), -0.3f);
        CHECKF(t.GetGearChangeUpVel(0), -0.01f);
        CHECKF(t.GetGearChangeDownVel(0), -0.3f);
        // Fields outside the ratio array are not zeroed.
        CHECK(t.m_nDriveType == 'R');
        CHECKF(t.m_fMaxVelocity, 1.0f);
    }

    // InitGearRatios with 0 gears still sets up reverse only.
    {
        cTransmission t = MakeTrans(0);
        CHECKF(t.GetGearMaxVel(0), -0.3f);
        CHECKF(t.GetGearChangeDownVel(1), -0.01f);
        CHECKF(t.GetGearMaxVel(1), 0.0f);
        CHECKF(t.GetGearMaxVel(3), 0.0f);
    }

    // CalculateGearForSimpleCar: one step at most.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 2;
        t.CalculateGearForSimpleCar(0.5f, gear);
        CHECK(gear == 3);
        CHECKF(t.m_fVelocity, 0.5f);
        gear = 5;
        t.CalculateGearForSimpleCar(2.0f, gear);
        CHECK(gear == 5); // clamped to m_nNumberOfGears
        gear = 3;
        t.CalculateGearForSimpleCar(0.3f, gear);
        CHECK(gear == 2);
        gear = 0;
        t.CalculateGearForSimpleCar(-0.5f, gear);
        CHECK(gear == 0);
        gear = 2;
        t.CalculateGearForSimpleCar(0.3f, gear);
        CHECK(gear == 2); // inside the band, untouched
    }

    // CalculateDriveAcceleration: out of range returns 0 and
    // does not touch m_fVelocity.
    {
        cTransmission t = MakeTrans();
        t.m_fVelocity = 7.0f;
        uint8 gear = 3;
        float unused = 0.0f;
        const float fast = 1.5f, slow = -0.5f, gas = 1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, fast,
                                            nullptr, nullptr, 4, 0),
               0.0f);
        CHECKF(t.m_fVelocity, 7.0f);
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, slow,
                                            nullptr, nullptr, 4, 0),
               0.0f);
        CHECKF(t.m_fVelocity, 7.0f);
        CHECK(gear == 3);
    }

    // Normal drive: gear 3, factor 1 + 0.5 * (0.5 * 3) = 1.75,
    // accel = 1.75 * 2.5 / 2.5 = 1.75 at time step 1.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 3;
        float unused = 123.0f;
        const float speed = 0.5f, gas = 1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               1.75f);
        CHECK(gear == 3);
        CHECKF(t.m_fVelocity, 0.5f);
        CHECKF(unused, 123.0f); // gearChangeCount ignored

        // AI cheat multiplies by TRANSMISSION_AI_CHEAT_MULT.
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 1),
               1.75f * 1.2f);
        // Nitros multiplies engine acceleration by 2.
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 2),
               3.5f);
        // Unknown cheat types behave like 0.
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 7),
               1.75f);
    }

    // m_nFlags selects the gear-factor curve.
    {
        const float speed = 0.5f, gas = 1.0f;
        float unused = 0.0f;
        uint8 gear = 3;
        cTransmission t = MakeTrans();
        t.m_nFlags = 1;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               2.25f);
        t.m_nFlags = 2;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               2.0f);
        t.m_nFlags = 3; // bit 0 wins over bit 1
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               2.25f);
    }

    // Single-gear transmission: factor 1.
    {
        cTransmission t = MakeTrans(1);
        uint8 gear = 1;
        float unused = 0.0f;
        const float speed = 0.5f, gas = 1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               1.0f);
    }

    // Reverse: gear 0 factor 4.5, gas negative.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 0;
        float unused = 0.0f;
        const float speed = -0.1f, gas = -1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               -4.5f);
        CHECK(gear == 0);
    }

    // Upshift recurses with null revs/force pointers: the
    // caller's floats stay untouched, cheat is dropped.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 1;
        float unused = 0.0f, revs = 9.0f, force = 9.0f;
        const float speed = 0.3f, gas = 1.0f;
        // Gear 2 factor: 1 + 0.75 * (0.75 * 3) = 2.6875.
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            &revs, &force, 4, 2),
               2.6875f);
        CHECK(gear == 2);
        CHECKF(revs, 9.0f);
        CHECKF(force, 9.0f);
    }

    // Downshift, and the blocked drop into reverse.
    {
        cTransmission t = MakeTrans();
        float unused = 0.0f;
        const float gas = 1.0f;
        uint8 gear = 3;
        const float speed = 0.3f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               2.6875f);
        CHECK(gear == 2);
        gear = 1;
        const float creep = -0.05f;
        t.CalculateDriveAcceleration(gas, gear, unused, creep,
                                     nullptr, nullptr, 4, 0);
        CHECK(gear == 1); // gas pressed: no drop into reverse
    }

    // Revs/force smoothing with drive wheels on the ground.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 3;
        float unused = 0.0f;
        const float speed = 0.5f, gas = 1.0f;
        const float down = t.GetGearChangeDownVel(3);
        const float up = t.GetGearChangeUpVel(3);
        const float ratio = (speed - down) / (up - down);
        float revs = ratio, force = 1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            &revs, &force, 2, 0),
               1.75f);
        CHECKF(revs, ratio);
        CHECKF(force, 1.0f);

        // Revs lagging: force = 1 - (ratio - 0) * inertia,
        // clamped, then smoothed towards the old force.
        revs = 0.0f;
        force = 0.0f;
        float expectedForce = 1.0f - ratio * 1.0f;
        if (expectedForce < 0.1f)
            expectedForce = 0.1f;
        expectedForce = expectedForce - 0.85f * expectedForce;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            &revs, &force, 2, 0),
               1.75f * expectedForce);
        CHECKF(force, expectedForce);
        CHECKF(revs, ratio);
    }

    // No drive wheels: free-acceleration revs climb, force
    // pinned to 0.1, acceleration itself unchanged.
    {
        cTransmission t = MakeTrans();
        uint8 gear = 3;
        float unused = 0.0f, revs = 0.5f, force = 9.0f;
        const float speed = 0.5f, gas = 1.0f;
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            &revs, &force, 0, 0),
               1.75f);
        CHECKF(revs, 0.6f); // + 0.1 * |gas| * step / inertia
        CHECKF(force, 0.1f);
        revs = 0.99f;
        t.CalculateDriveAcceleration(gas, gear, unused, speed, &revs,
                                     &force, 0, 0);
        CHECKF(revs, 1.0f); // clamped by fmin
    }

    // Overspeed taper past the gear's max velocity.
    {
        cTransmission t = MakeTrans();
        Ratio(t, 3, 0) = 0.48f;
        uint8 gear = 3;
        float unused = 0.0f;
        const float speed = 0.5f, gas = 1.0f;
        // taper = min((0.5 - 0.48) / 0.05, 1) = 0.4
        CHECKF(t.CalculateDriveAcceleration(gas, gear, unused, speed,
                                            nullptr, nullptr, 4, 0),
               1.75f * 0.6f);
    }

    if (failures == 0)
        std::printf("test_transmission: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
