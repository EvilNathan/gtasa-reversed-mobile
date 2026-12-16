// Host tests for CAudioZones. No device, no game process.
// CTimer::m_FrameCounter is already reversed (Core/Timer.cpp),
// so it is stubbed weak here and the real definition wins when
// linked. No libc/libm/std::/new/delete/vtable/typeinfo symbols
// are stubbed.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Audio/AudioZones.h"
#include "../source/game/Core/Timer.h" // CTimer::m_FrameCounter

extern CVector LastUpdateCoors; // defined in AudioZones.cpp

__attribute__((weak)) uint32 CTimer::m_FrameCounter;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static void Reset() {
    std::memset(static_cast<void*>(CAudioZones::m_aSpheres), 0,
                sizeof(CAudioZones::m_aSpheres));
    std::memset(static_cast<void*>(CAudioZones::m_aBoxes), 0,
                sizeof(CAudioZones::m_aBoxes));
    std::memset(CAudioZones::m_aActiveSpheres, 0,
                sizeof(CAudioZones::m_aActiveSpheres));
    std::memset(CAudioZones::m_aActiveBoxes, 0,
                sizeof(CAudioZones::m_aActiveBoxes));
    CAudioZones::m_bRenderAudioZones = false;
    LastUpdateCoors = CVector(0.0f, 0.0f, 0.0f);
    CTimer::m_FrameCounter = 0;
    CAudioZones::Init();
}

// Register*/Switch* take char*; test literals are never written.
static char* Mut(const char* s) { return const_cast<char*>(s); }

int main() {

    // Init zeroes only the four counters.
    Reset();
    CAudioZones::m_NumSpheres = 2;
    CAudioZones::m_NumBoxes = 3;
    CAudioZones::m_NumActiveSpheres = 1;
    CAudioZones::m_NumActiveBoxes = 1;
    CAudioZones::m_bRenderAudioZones = true;
    LastUpdateCoors = CVector(1.0f, 2.0f, 3.0f);
    CAudioZones::Init();
    CHECK(CAudioZones::m_NumSpheres == 0);
    CHECK(CAudioZones::m_NumBoxes == 0);
    CHECK(CAudioZones::m_NumActiveSpheres == 0);
    CHECK(CAudioZones::m_NumActiveBoxes == 0);
    CHECK(CAudioZones::m_bRenderAudioZones); // quirk: untouched
    CHECK(LastUpdateCoors.x == 1.0f && LastUpdateCoors.z == 3.0f);

    // Register sphere/box field stores.
    Reset();
    CAudioZones::RegisterAudioSphere(Mut("SPH1"), 0x12345, true,
                                     10.0f, 20.0f, 30.0f, 5.0f);
    CHECK(CAudioZones::m_NumSpheres == 1);
    CHECK(std::strcmp(CAudioZones::m_aSpheres[0].m_Name, "SPH1") == 0);
    CHECK(CAudioZones::m_aSpheres[0].m_Sound == 0x2345); // trunc
    CHECK(CAudioZones::m_aSpheres[0].m_bActive != 0);
    CHECK(CAudioZones::m_aSpheres[0].m_Coors.x == 10.0f);
    CHECK(CAudioZones::m_aSpheres[0].m_Coors.y == 20.0f);
    CHECK(CAudioZones::m_aSpheres[0].m_Coors.z == 30.0f);
    CHECK(CAudioZones::m_aSpheres[0].m_Range == 5.0f);

    // Box fixed-point: trunc(value * 8), read back * 0.125.
    CAudioZones::RegisterAudioBox(Mut("BOX1"), 7, true, 1.1f, -1.1f,
                                  0.0f, 10.0f, 10.0f, 10.0f);
    CHECK(CAudioZones::m_NumBoxes == 1);
    CHECK(CAudioZones::m_aBoxes[0].m_iMinX == 8);   // 8.8 -> 8
    CHECK(CAudioZones::m_aBoxes[0].m_iMinY == -8);  // -8.8 -> -8
    CHECK(CAudioZones::m_aBoxes[0].m_iMaxX == 80);
    CHECK(CAudioZones::m_aBoxes[0].GetMinX() == 1.0f);
    CHECK(CAudioZones::m_aBoxes[0].GetMaxZ() == 10.0f);

    // Update (forced): inside sphere + box, inactive skipped.
    Reset();
    CAudioZones::RegisterAudioSphere(Mut("A"), 1, true, 0, 0, 0, 5);
    CAudioZones::RegisterAudioSphere(Mut("B"), 2, false, 0, 0, 0, 5);
    CAudioZones::RegisterAudioSphere(Mut("C"), 3, true, 100, 0, 0, 5);
    CAudioZones::RegisterAudioBox(Mut("D"), 4, true, -1, -1, -1, 1, 1, 1);
    CAudioZones::RegisterAudioBox(Mut("E"), 5, true, 10, 10, 10, 20, 20, 20);
    CAudioZones::Update(true, CVector(0, 0, 0));
    CHECK(CAudioZones::m_NumActiveSpheres == 1);
    CHECK(CAudioZones::m_aActiveSpheres[0] == 0);
    CHECK(CAudioZones::m_NumActiveBoxes == 1);
    CHECK(CAudioZones::m_aActiveBoxes[0] == 0);
    CHECK(LastUpdateCoors.x == 0.0f);

    // Strict boundaries: dist == range is out, x == min/max out.
    CAudioZones::Update(true, CVector(5, 0, 0));
    CHECK(CAudioZones::m_NumActiveSpheres == 0);
    CAudioZones::Update(true, CVector(1, 0, 0)); // x == maxX of D
    CHECK(CAudioZones::m_NumActiveBoxes == 0);
    CAudioZones::Update(true, CVector(-1, 0, 0)); // x == minX of D
    CHECK(CAudioZones::m_NumActiveBoxes == 0);
    CAudioZones::Update(true, CVector(0.5f, 0, 0));
    CHECK(CAudioZones::m_NumActiveBoxes == 1);

    // Throttle: frame & 0xF != 6 and moved < 20 -> no recompute.
    Reset();
    CAudioZones::RegisterAudioSphere(Mut("A"), 1, true, 0, 0, 0, 5);
    CAudioZones::Update(true, CVector(0, 0, 0));
    CHECK(CAudioZones::m_NumActiveSpheres == 1);
    CTimer::m_FrameCounter = 0x15; // & 0xF == 5
    CAudioZones::Update(false, CVector(100, 0, 0)); // moved >= 20
    CHECK(CAudioZones::m_NumActiveSpheres == 0);    // recomputed
    CHECK(LastUpdateCoors.x == 100.0f);
    CAudioZones::Update(false, CVector(0, 0, 0)); // moved 100
    CHECK(CAudioZones::m_NumActiveSpheres == 1);
    CAudioZones::Update(false, CVector(10, 0, 0)); // moved 10 < 20
    CHECK(CAudioZones::m_NumActiveSpheres == 1);   // stale list kept
    CHECK(LastUpdateCoors.x == 0.0f);              // not updated
    CTimer::m_FrameCounter = 0x16;                 // & 0xF == 6
    CAudioZones::Update(false, CVector(10, 0, 0));
    CHECK(CAudioZones::m_NumActiveSpheres == 0); // recomputed anyway
    CHECK(LastUpdateCoors.x == 10.0f);

    // Box active cap is 10.
    Reset();
    for (int i = 0; i < 12; ++i) {
        CAudioZones::RegisterAudioBox(Mut("CAP"), i, true, -1, -1, -1,
                                      1, 1, 1);
    }
    CAudioZones::Update(true, CVector(0, 0, 0));
    CHECK(CAudioZones::m_NumActiveBoxes == 10);
    CHECK(CAudioZones::m_aActiveBoxes[9] == 9);

    // SwitchAudioZone: strcasecmp, every match, bit preserved.
    Reset();
    CAudioZones::RegisterAudioSphere(Mut("ZoneA"), 1, true, 0, 0, 0, 5);
    CAudioZones::RegisterAudioBox(Mut("ZONEA"), 2, true, -1, -1, -1, 1, 1, 1);
    CAudioZones::RegisterAudioBox(Mut("other"), 3, true, -1, -1, -1, 1, 1, 1);
    // Poke the spare bits of the m_bActive container byte.
    unsigned char* raw =
        reinterpret_cast<unsigned char*>(&CAudioZones::m_aBoxes[0]);
    raw[0xA] = 0xFE;
    CAudioZones::SwitchAudioZone(Mut("zonea"), false);
    CHECK(CAudioZones::m_aSpheres[0].m_bActive == 0);
    CHECK(CAudioZones::m_aBoxes[0].m_bActive == 0);
    CHECK(raw[0xA] == 0xFE); // other bits preserved
    CHECK(CAudioZones::m_aBoxes[1].m_bActive != 0);
    CAudioZones::SwitchAudioZone(Mut("ZONEA"), true);
    CHECK(CAudioZones::m_aSpheres[0].m_bActive != 0);
    CHECK(raw[0xA] == 0xFF);

    // NaN quirks (fcmp branch polarity in the original).
    Reset();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CAudioZones::RegisterAudioSphere(Mut("A"), 1, true, 0, 0, 0, 5);
    CAudioZones::RegisterAudioBox(Mut("D"), 4, true, -1, -1, -1, 1, 1, 1);
    CAudioZones::Update(true, CVector(nan, 0, 0));
    CHECK(CAudioZones::m_NumActiveSpheres == 1); // NaN dist passes
    CHECK(CAudioZones::m_NumActiveBoxes == 0);   // NaN > minX fails
    CTimer::m_FrameCounter = 0;                  // & 0xF != 6
    CAudioZones::Update(false, CVector(nan, nan, nan));
    CHECK(CAudioZones::m_NumActiveSpheres == 1); // early-out, stale

    if (failures == 0) {
        std::printf("test_audio_zones: all checks passed\n");
        return 0;
    }
    std::printf("test_audio_zones: %d failures\n", failures);
    return 1;
}
