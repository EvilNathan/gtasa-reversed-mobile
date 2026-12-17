// Host tests for MobileSettingsFree2 (AllowDistanceFog /
// UseAdvancedShadows). Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_mobile_settings_free2.cpp
//       source/game/HUD/MobileSettingsFree2.cpp
//       -o /tmp/test_mobile_settings_free2
// MobileSettings::settings (already reversed, defined in
// MobileSettings.cpp) is a weak stub here; nothing else is
// stubbed. No libc/libm/std::/vtable stubs.
#include "../source/game/HUD/MobileSettingsFree2.h"

#include <cstdio>
#include <initializer_list>

#define WEAK __attribute__((weak))
WEAK MobileSettings::Setting MobileSettings::settings[MS_MAX];

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);   \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main() {
    auto& s = MobileSettings::settings;

    // AllowDistanceFog: settings[MS_Visuals].value != 0 only.
    s[MS_Visuals].value = 0;
    CHECK(!AllowDistanceFog());
    for (int32 v : {1, 2, 3, 4, 100, -1, -100}) {
        s[MS_Visuals].value = v; // quirk: no threshold/clamp
        CHECK(AllowDistanceFog());
    }
    // Neighbouring settings do not leak in.
    s[MS_Visuals].value = 0;
    s[MS_Resolution].value = 100;
    s[MS_Shadows].value = 2;
    CHECK(!AllowDistanceFog());

    // UseAdvancedShadows: Shadows==2 and type in {0,1,9,10,11}.
    for (int32 shadows : {0, 1, 2, 3, -1}) {
        s[MS_Shadows].value = shadows;
        for (int32 type = -2; type <= 14; type++) {
            const bool want = shadows == 2 &&
                (type == 0 || type == 1 || type == 9 ||
                 type == 10 || type == 11);
            CHECK(UseAdvancedShadows(type) == want);
        }
    }
    // Visuals value is irrelevant to shadows.
    s[MS_Shadows].value = 2;
    s[MS_Visuals].value = 0;
    CHECK(UseAdvancedShadows(9));
    CHECK(!UseAdvancedShadows(2));

    std::printf(failures ? "%d FAILURES\n" : "ALL PASS\n", failures);
    return failures != 0;
}
