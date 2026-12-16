// Host tests for CRegisteredCorona::Update (reversed, not
// device-verified). All externals are reversed in other TUs,
// so their stubs here are weak: strong definitions there win
// when linked into the full build.

#include "../source/game/Renderer/RegisteredCorona.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                \
        }                                                              \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- weak stubs (reversed elsewhere) --------------------------------
__attribute__((weak)) int32 CCoronas::NumCoronas;
__attribute__((weak)) bool CCoronas::SunBlockedByClouds;
__attribute__((weak)) float CCoronas::ScreenMult = 1.0f;
__attribute__((weak)) int32 CCoronas::bChangeBrightnessImmediately;

__attribute__((weak)) float stub_timeStep
    asm("_ZN6CTimer12ms_fTimeStepE");
alignas(16) __attribute__((weak)) char stub_theCamera[0x100]
    asm("TheCamera");

static bool g_losClear = true;
static int g_losCalls;
static CVector g_losStart, g_losEnd;
static bool g_losFlags[7];

__attribute__((weak)) bool stub_getIsLineOfSightClear(
    const CVector& start, const CVector& end, bool buildings,
    bool vehicles, bool peds, bool objects, bool dummies,
    bool seeThrough, bool shootThrough)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool stub_getIsLineOfSightClear(
    const CVector& start, const CVector& end, bool buildings,
    bool vehicles, bool peds, bool objects, bool dummies,
    bool seeThrough, bool shootThrough) {
    g_losCalls++;
    g_losStart = start;
    g_losEnd = end;
    g_losFlags[0] = buildings;
    g_losFlags[1] = vehicles;
    g_losFlags[2] = peds;
    g_losFlags[3] = objects;
    g_losFlags[4] = dummies;
    g_losFlags[5] = seeThrough;
    g_losFlags[6] = shootThrough;
    return g_losClear;
}

// ---- setup -----------------------------------------------------------
alignas(16) static char g_cameraMat[0x50];

static void Reset() {
    std::memset(stub_theCamera, 0, sizeof(stub_theCamera));
    std::memset(g_cameraMat, 0, sizeof(g_cameraMat));
    // Camera simple-transform position (matrix null).
    fieldAt<CVector>(stub_theCamera, 0x08) = CVector(10.0f, 20.0f, 5.0f);
    CCoronas::NumCoronas = 7;
    CCoronas::SunBlockedByClouds = false;
    CCoronas::ScreenMult = 1.0f;
    CCoronas::bChangeBrightnessImmediately = 3; // gradual fade
    stub_timeStep = 1.0f;
    g_losClear = true;
    g_losCalls = 0;
}

static CRegisteredCorona Make() {
    CRegisteredCorona c{};
    c.Coordinates = CVector(1.0f, 2.0f, 3.0f);
    c.Identifier = 42;
    c.FadeSpeed = 10.0f;
    c.Intensity = 200;
    c.FadedIntensity = 100;
    c.RegisteredThisFrame = 1;
    c.JustCreated = 0;
    return c;
}

int main() {
    // Fade-in upward, gradual (bChangeBrightnessImmediately != 0).
    Reset();
    {
        CRegisteredCorona c = Make();
        c.JustCreated = 1;
        c.Update();
        CHECK(c.FadedIntensity == 110);
        CHECK(c.Identifier == 42);
        CHECK(CCoronas::NumCoronas == 7);
        CHECK(c.RegisteredThisFrame == 0);
        CHECK(c.JustCreated == 0);
        CHECK(g_losCalls == 0); // no LOSCheck
    }
    // Fade-in snaps to Intensity when bChange... == 0 (quirk).
    Reset();
    CCoronas::bChangeBrightnessImmediately = 0;
    {
        CRegisteredCorona c = Make();
        c.Update();
        CHECK(c.FadedIntensity == 200);
    }
    // Fade-in downward toward a lower Intensity, capped there.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.Intensity = 95;
        c.Update();
        CHECK(c.FadedIntensity == 95);
        c.RegisteredThisFrame = 1;
        c.Intensity = 50;
        c.Update();
        CHECK(c.FadedIntensity == 85);
    }
    // Equal intensities: untouched.
    Reset();
    CCoronas::bChangeBrightnessImmediately = 0;
    {
        CRegisteredCorona c = Make();
        c.FadedIntensity = 200;
        c.Update();
        CHECK(c.FadedIntensity == 200);
        CHECK(c.Identifier == 42);
    }
    // Unregistered: Intensity zeroed, then fades down to 0 and
    // is killed unless JustCreated.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.RegisteredThisFrame = 0;
        c.FadedIntensity = 5;
        c.Update();
        CHECK(c.Intensity == 0);
        CHECK(c.FadedIntensity == 0);
        CHECK(c.Identifier == 0);
        CHECK(CCoronas::NumCoronas == 6);

        Reset();
        c = Make();
        c.RegisteredThisFrame = 0;
        c.FadedIntensity = 5;
        c.JustCreated = 1;
        c.Update();
        CHECK(c.Identifier == 42);
        CHECK(CCoronas::NumCoronas == 7);
        CHECK(c.JustCreated == 0);
    }
    // Fade-out via OffScreen; reaching 0 kills.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.OffScreen = 1;
        c.Update();
        CHECK(c.FadedIntensity == 90);
        CHECK(c.Intensity == 200);
        CHECK(c.Identifier == 42);

        Reset();
        c = Make();
        c.OffScreen = 1;
        c.FadedIntensity = 10;
        c.Update();
        CHECK(c.FadedIntensity == 0);
        CHECK(c.Identifier == 0);
        CHECK(CCoronas::NumCoronas == 6);
    }
    // LOSCheck blocked: fade out, buildings-only flags, camera
    // position passed as the end point.
    Reset();
    g_losClear = false;
    {
        CRegisteredCorona c = Make();
        c.LOSCheck = 1;
        c.Update();
        CHECK(g_losCalls == 1);
        CHECK_F(g_losStart.x, 1.0f);
        CHECK_F(g_losStart.z, 3.0f);
        CHECK_F(g_losEnd.x, 10.0f);
        CHECK_F(g_losEnd.y, 20.0f);
        CHECK_F(g_losEnd.z, 5.0f);
        CHECK(g_losFlags[0] && !g_losFlags[1] && !g_losFlags[2] &&
              !g_losFlags[3] && !g_losFlags[4] && !g_losFlags[5] &&
              !g_losFlags[6]);
        CHECK(c.FadedIntensity == 90);
    }
    // LOSCheck clear: fade in.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.LOSCheck = 1;
        c.Update();
        CHECK(g_losCalls == 1);
        CHECK(c.FadedIntensity == 110);
    }
    // Sun corona blocked by clouds (inside LOSCheck): fade out
    // without an LOS call, ScreenMult untouched.
    Reset();
    CCoronas::SunBlockedByClouds = true;
    {
        CRegisteredCorona c = Make();
        c.Identifier = 2;
        c.LOSCheck = 1;
        c.Update();
        CHECK(g_losCalls == 0);
        CHECK(c.FadedIntensity == 90);
        CHECK_F(CCoronas::ScreenMult, 1.0f);
    }
    // Same but without LOSCheck: clouds do not fade it; the
    // sun fade-in lowers ScreenMult by 0.06 * timeStep.
    Reset();
    CCoronas::SunBlockedByClouds = true;
    {
        CRegisteredCorona c = Make();
        c.Identifier = 2;
        c.Update();
        CHECK(c.FadedIntensity == 110);
        CHECK_F(CCoronas::ScreenMult, 0.94f);
    }
    // ScreenMult floor at 0.6; non-sun coronas leave it alone.
    Reset();
    CCoronas::ScreenMult = 0.61f;
    {
        CRegisteredCorona c = Make();
        c.Identifier = 2;
        c.Update();
        CHECK_F(CCoronas::ScreenMult, 0.6f);

        Reset();
        c = Make();
        c.Update();
        CHECK_F(CCoronas::ScreenMult, 1.0f);
    }
    // OnlyFromBelow: camera above (z 5 > 3) fades out, camera
    // at/below fades in. Matrix position wins over the simple
    // transform.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.OnlyFromBelow = 1;
        c.Update();
        CHECK(c.FadedIntensity == 90);

        Reset();
        fieldAt<CVector>(stub_theCamera, 0x08) =
            CVector(0.0f, 0.0f, 3.0f);
        c = Make();
        c.OnlyFromBelow = 1;
        c.Update();
        CHECK(c.FadedIntensity == 110);

        Reset();
        fieldAt<void*>(stub_theCamera, 0x18) = g_cameraMat;
        fieldAt<CVector>(g_cameraMat, 0x30) = CVector(0.0f, 0.0f, 1.0f);
        c = Make();
        c.OnlyFromBelow = 1;
        c.Update();
        CHECK(c.FadedIntensity == 110); // matrix z 1, not simple z 5
    }
    // Attached with a nulled entity: killed immediately, flags
    // NOT cleared (quirk), NumCoronas decremented even below 0.
    Reset();
    CCoronas::NumCoronas = 0;
    {
        CRegisteredCorona c = Make();
        c.bIsAttachedToEntity = 1;
        c.pEntityAttachedTo = nullptr;
        c.JustCreated = 1;
        c.Update();
        CHECK(c.Identifier == 0);
        CHECK(CCoronas::NumCoronas == -1);
        CHECK(c.RegisteredThisFrame == 1);
        CHECK(c.JustCreated == 1);
        CHECK(c.FadedIntensity == 100);
    }
    // Attached with a live entity, and unattached with null:
    // both update normally.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.bIsAttachedToEntity = 1;
        c.pEntityAttachedTo =
            reinterpret_cast<CEntity*>(static_cast<uintptr_t>(0x1000));
        c.Update();
        CHECK(c.FadedIntensity == 110);
        CHECK(c.Identifier == 42);

        Reset();
        c = Make();
        c.Update();
        CHECK(c.FadedIntensity == 110);
    }
    // Negative FadeSpeed quirk: the stored byte truncates but
    // the kill test sees the full int32, so no kill.
    Reset();
    {
        CRegisteredCorona c = Make();
        c.OffScreen = 1;
        c.FadedIntensity = 200;
        c.FadeSpeed = -100.0f;
        c.Update(); // 200 - (1 * -100) = 300 -> byte 44
        CHECK(c.FadedIntensity == 44);
        CHECK(c.Identifier == 42);
        CHECK(CCoronas::NumCoronas == 7);

        Reset();
        c = Make();
        c.FadeSpeed = -200.0f;
        c.Update(); // min(100 - 200, 200) = -100 -> byte 156
        CHECK(c.FadedIntensity == 156);
        CHECK(c.Identifier == 42);
    }
    // timeStep scales the fade.
    Reset();
    stub_timeStep = 0.5f;
    {
        CRegisteredCorona c = Make();
        c.Update();
        CHECK(c.FadedIntensity == 105);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
