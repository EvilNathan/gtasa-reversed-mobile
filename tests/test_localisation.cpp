// Host tests for CLocalisation (source/game/Core/Localisation.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_localisation.cpp
//       source/game/Core/Localisation.cpp -o /tmp/test_localisation
// FrontEndMenuManager is already reversed (HUD/MenuManager.cpp), so
// its stub here is weak; no libc/std/new/delete/vtable stubs.
#include "../source/game/Core/Localisation.h"

#include <cstdio>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// Weak stub for the already-reversed CMenuManager global (0xC1DE40,
// size 0x1B60); Metric() reads the m_PrefsLanguage byte at +0x48.
__attribute__((weak)) uint8 FrontEndMenuManagerStub[0x1B60]
    asm("FrontEndMenuManager");

static void CheckNastyGetters(bool8 want) {
    CHECK(CLocalisation::KickingWhenDown() == want);
    CHECK(CLocalisation::ShootLimbs() == want);
    CHECK(CLocalisation::KnockDownPeds() == want);
    CHECK(CLocalisation::KillFrenzy() == want);
    CHECK(CLocalisation::StealFromDeadPed() == want);
    CHECK(CLocalisation::KillPeds() == want);
    CHECK(CLocalisation::PedsOnFire() == want);
}

static void CheckConstants() {
    CHECK(CLocalisation::Blood() == 1);
    CHECK(CLocalisation::Porn() == 1);
    CHECK(CLocalisation::Prostitutes() == 1);
}

int main() {
    // Poison the flags first: setters must overwrite all three.
    CLocalisation::frenchGame = 0xFF;
    CLocalisation::germanGame = 0xFF;
    CLocalisation::nastyGame = 0xFF;
    // Getters normalise any nonzero byte to 1.
    CHECK(CLocalisation::FrenchGame() == 1);
    CHECK(CLocalisation::GermanGame() == 1);
    CHECK(CLocalisation::ScreamsFromKills() == 0);
    CheckNastyGetters(1);
    CheckConstants();

    CLocalisation::Initialise();
    CHECK(CLocalisation::frenchGame == 0);
    CHECK(CLocalisation::germanGame == 0);
    CHECK(CLocalisation::nastyGame == 1);
    CHECK(CLocalisation::FrenchGame() == 0);
    CHECK(CLocalisation::GermanGame() == 0);
    CHECK(CLocalisation::ScreamsFromKills() == 1);
    CheckNastyGetters(1);
    CheckConstants();

    CLocalisation::SetGermanGame();
    CHECK(CLocalisation::frenchGame == 0);
    CHECK(CLocalisation::germanGame == 1);
    CHECK(CLocalisation::nastyGame == 0);
    CHECK(CLocalisation::GermanGame() == 1);
    CHECK(CLocalisation::ScreamsFromKills() == 0);
    CheckNastyGetters(0);
    CheckConstants(); // constants ignore the German censoring

    // Quirk: French keeps nastyGame = 1.
    CLocalisation::SetFrenchGame();
    CHECK(CLocalisation::frenchGame == 1);
    CHECK(CLocalisation::germanGame == 0);
    CHECK(CLocalisation::nastyGame == 1);
    CHECK(CLocalisation::FrenchGame() == 1);
    CHECK(CLocalisation::GermanGame() == 0);
    CHECK(CLocalisation::ScreamsFromKills() == 1);
    CheckNastyGetters(1);

    CLocalisation::SetNormalGame();
    CHECK(CLocalisation::frenchGame == 0);
    CHECK(CLocalisation::germanGame == 0);
    CHECK(CLocalisation::nastyGame == 1);

    // Metric: m_PrefsLanguage byte (+0x48), 0 = English.
    FrontEndMenuManagerStub[0x48] = 0;
    CHECK(CLocalisation::Metric() == 0);
    FrontEndMenuManagerStub[0x48] = 1; // French
    CHECK(CLocalisation::Metric() == 1);
    FrontEndMenuManagerStub[0x48] = 7; // Korean
    CHECK(CLocalisation::Metric() == 1);
    FrontEndMenuManagerStub[0x48] = 0xFF; // negative int8 still metric
    CHECK(CLocalisation::Metric() == 1);
    // Neighbouring bytes must not leak into the result.
    FrontEndMenuManagerStub[0x48] = 0;
    FrontEndMenuManagerStub[0x47] = 1;
    FrontEndMenuManagerStub[0x49] = 1;
    CHECK(CLocalisation::Metric() == 0);

    if (failures == 0)
        std::printf("test_localisation: all checks passed\n");
    return failures != 0;
}
