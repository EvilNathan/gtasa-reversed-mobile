#include "Transmission.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#include "../Core/Timer.h" // CTimer::ms_fTimeStep (reversed there)

// cTransmission bodies — see Transmission.h. Status: reversed,
// NOT verified on device. TERAMATI unless marked otherwise.

// Original .data initial values (0x88DCC0..0x88DCD4).
float TRANSMISSION_FREE_ACCELERATION = 0.1f;
float TRANSMISSION_SMOOTHER_FRAC = 0.85f;
float TRANSMISSION_AI_CHEAT_MULT = 1.2f;
float TRANSMISSION_NITROS_MULT = 2.0f;
float TRANSMISSION_AI_CHEAT_INERTIA_MULT = 0.75f;
float TRANSMISSION_NITROS_INERTIA_MULT = 0.5f;

// 0x6A4BAC (4 bytes, bare ret). Quirk: nothing is initialised;
// callers (cHandlingDataMgr) memset the storage themselves.
cTransmission::cTransmission() {}

// 0x6A4BB0
void cTransmission::InitGearRatios() {
    // Function-local statics in the original (BSS 0xCB3060 /
    // 0xCB3068); written after the loop, never read here.
    [[maybe_unused]] static tGearRatio* pGearRatio0;
    [[maybe_unused]] static tGearRatio* pGearRatio1;

    // Only the gear-ratio array is zeroed, not the whole
    // object (memset(this, 0, 0x48) via PLT).
    std::memset(m_GearRatio, 0, sizeof(m_GearRatio));

    if (m_nNumberOfGears != 0) {
        const float invGears = 1.0f / m_nNumberOfGears;
        const float halfStep = m_fMaxVelocity * (invGears * 0.5f);
        const float range = m_fMaxVelocity - halfStep;

        uint8 gear = 1;
        tGearRatio* pGear = nullptr;
        tGearRatio* pPrevGear = nullptr;
        do {
            float maxVel = halfStep + range * (invGears * gear);
            pGear = &m_GearRatio[gear];
            pGear->fMaxVelocity = maxVel;
            pPrevGear = &m_GearRatio[gear - 1];
            const float prevMaxVel = pPrevGear->fMaxVelocity;
            if (gear < m_nNumberOfGears) {
                const float diff = maxVel - prevMaxVel;
                m_GearRatio[gear + 1].fChangeDownVel =
                    prevMaxVel + diff * 0.42f;
                maxVel = prevMaxVel + diff * 0.6667f;
            } else {
                maxVel = m_fMaxVelocity;
            }
            pGear->fChangeUpVel = maxVel;
            gear = static_cast<uint8>(gear + 1);
        } while (gear <= m_nNumberOfGears);
        // Quirk: pGearRatio1 points at the last forward gear,
        // pGearRatio0 at the one before it. With more than 5
        // gears the loop writes past m_GearRatio[6] exactly as
        // the original does (no bounds check).
        pGearRatio1 = pGear;
        pGearRatio0 = pPrevGear;
    }

    // Reverse gear is set up unconditionally, even with
    // m_nNumberOfGears == 0.
    m_GearRatio[1].fChangeDownVel = -0.01f;
    m_GearRatio[0].fMaxVelocity = m_fMaxReverseVelocity;
    m_GearRatio[0].fChangeUpVel = -0.01f;
    m_GearRatio[0].fChangeDownVel = m_fMaxReverseVelocity;
}

// 0x6A4CB0
float cTransmission::CalculateDriveAcceleration(
    const float& gasPedal, uint8& currentGear,
    float& gearChangeCount, const float& speed,
    float* pEngineRevs, float* pEngineForce,
    uint8 driveWheelsOnGround, uint8 cheatType) {
    // Function-local statics in the original (BSS 0xCB3070 /
    // 0xCB3074 / 0xCB3078), shared by every instance.
    // volatile so the write-only static is not optimised away
    // (the original keeps it in BSS).
    [[maybe_unused]] static volatile float fAcceleration;
    static float fVelocity;
    static float fCheat;

    // TERAMATI: x3 is never read; the parameter is ignored.
    (void)gearChangeCount;

    fVelocity = speed;
    if (fVelocity < m_fMaxReverseVelocity)
        return 0.0f;

    // The original tail-recurses after a gear change with
    // pEngineRevs/pEngineForce = nullptr and
    // driveWheelsOnGround/cheatType = 0; the loop below is
    // that recursion unrolled the way the compiler emitted it
    // (fVelocity is not rewritten on re-entry).
    for (;;) {
        if (speed > m_fMaxVelocity)
            return 0.0f;
        m_fVelocity = speed;

        const uint8 gear = currentGear;
        int gearDelta = 0;
        // Branch shapes preserve the original NaN behaviour:
        // fcmp + b.le/b.ge fall into the gear-change side on
        // unordered compares.
        if (!(speed <= m_GearRatio[gear].fChangeUpVel)) {
            // Above the change-up speed: shift up, unless in
            // reverse with the gas released.
            if (gear != 0 || gasPedal > 0.0f)
                gearDelta = 1;
        } else if (gear != 0 &&
                   !(speed >= m_GearRatio[gear].fChangeDownVel)) {
            // Below the change-down speed: shift down, unless
            // dropping into reverse with the gas pressed.
            if (gear != 1 || !(gasPedal >= 0.0f))
                gearDelta = -1;
        }
        if (gearDelta != 0) {
            currentGear = static_cast<uint8>(gear + gearDelta);
            pEngineRevs = nullptr;
            pEngineForce = nullptr;
            driveWheelsOnGround = 0;
            cheatType = 0;
            if (!(fVelocity >= m_fMaxReverseVelocity))
                return 0.0f;
            continue;
        }

        float gearFactor;
        if (m_nNumberOfGears == 1) {
            gearFactor = 1.0f;
        } else if (gear == 0) {
            gearFactor = 4.5f;
        } else {
            const float t = 1.0f - (static_cast<float>(gear) - 1.0f) /
                                       (static_cast<float>(
                                            m_nNumberOfGears) -
                                        1.0f);
            const float k = (m_nFlags & 1) ? 5.0f
                            : (m_nFlags & 2) ? 4.0f
                                             : 3.0f;
            gearFactor = 1.0f + t * (t * k);
        }

        fCheat = 1.0f;
        float cheatMult;
        if (cheatType == 1) {
            fCheat = TRANSMISSION_AI_CHEAT_MULT;
            cheatMult = 1.0f;
        } else {
            cheatMult = cheatType == 2 ? TRANSMISSION_NITROS_MULT
                                        : 1.0f;
        }

        float acceleration =
            gearFactor * (cheatMult * m_fEngineAcceleration);
        acceleration = fCheat * acceleration;
        acceleration /= 2.5f;
        acceleration = gasPedal * acceleration;
        acceleration = CTimer::ms_fTimeStep * acceleration;
        fAcceleration = acceleration;

        if (pEngineRevs != nullptr && pEngineForce != nullptr) {
            if (driveWheelsOnGround == 0) {
                float freeAccel =
                    TRANSMISSION_FREE_ACCELERATION *
                    std::fabs(gasPedal);
                freeAccel = CTimer::ms_fTimeStep * freeAccel;
                freeAccel /= m_fEngineInertia;
                *pEngineRevs =
                    std::fmin(*pEngineRevs + freeAccel, 1.0f);
                *pEngineForce = 0.1f;
            } else {
                float ratio;
                float denom;
                if (gear == 1) {
                    const float step = (m_fMaxVelocity /
                                        m_nNumberOfGears) *
                                       0.3333f;
                    ratio = speed + step;
                    denom = m_GearRatio[1].fMaxVelocity + step;
                } else if (gear == 0) {
                    const float step = (m_fMaxVelocity /
                                        m_nNumberOfGears) *
                                       0.3333f;
                    ratio = step - speed;
                    denom = step - m_GearRatio[0].fChangeDownVel;
                } else {
                    const float down =
                        m_GearRatio[gear].fChangeDownVel;
                    ratio = speed - down;
                    denom = m_GearRatio[gear].fChangeUpVel - down;
                }
                ratio /= denom;

                float force = ratio - *pEngineRevs;
                if (cheatType == 1)
                    force *= TRANSMISSION_AI_CHEAT_INERTIA_MULT;
                else if (cheatType == 2)
                    force *= TRANSMISSION_NITROS_INERTIA_MULT;
                force = 1.0f - force * m_fEngineInertia;
                // Clamp to [0.1, 1]; NaN passes through, as in
                // the original csel chain.
                if (force < 0.1f)
                    force = 0.1f;
                else if (force > 1.0f)
                    force = 1.0f;
                force = force - TRANSMISSION_SMOOTHER_FRAC * force +
                        TRANSMISSION_SMOOTHER_FRAC * *pEngineForce;
                acceleration *= force;
                fAcceleration = acceleration;
                *pEngineForce = force;
                *pEngineRevs = ratio;
            }
        }

        // Overspeed taper against the current gear's max
        // velocity (scaled by fCheat). Branch shapes preserve
        // the original NaN behaviour (a NaN gear max velocity
        // tapers the result to 0 via fmin).
        const float gearMaxVel =
            m_GearRatio[currentGear].fMaxVelocity;
        if (!(gearMaxVel >= 0.0f)) {
            const float limit = gearMaxVel * fCheat;
            if (!(fVelocity >= limit)) {
                const float taper =
                    std::fmin((limit - fVelocity) / 0.05f, 1.0f);
                acceleration = acceleration - taper * acceleration;
                fAcceleration = acceleration;
            }
        } else if (gearMaxVel > 0.0f) {
            const float limit = gearMaxVel * fCheat;
            if (!(fVelocity <= limit)) {
                const float taper =
                    std::fmin((fVelocity - limit) / 0.05f, 1.0f);
                acceleration = acceleration - taper * acceleration;
                fAcceleration = acceleration;
            }
        }
        return acceleration;
    }
}

// 0x6A5030. At most one gear step per call (no loop).
void cTransmission::CalculateGearForSimpleCar(float speed,
                                              uint8& gear) {
    m_fVelocity = speed;
    const uint8 current = gear;
    // Branch shapes preserve the original NaN behaviour.
    if (!(m_GearRatio[current].fChangeUpVel >= speed)) {
        gear = current < m_nNumberOfGears
                   ? static_cast<uint8>(current + 1)
                   : m_nNumberOfGears;
    } else if (!(m_GearRatio[current].fChangeDownVel <= speed)) {
        gear = current == 0 ? uint8(0)
                            : static_cast<uint8>(current - 1);
    }
}

// 0x6A5084 (4 bytes, bare ret).
void cTransmission::DisplayGearRatios() {}
