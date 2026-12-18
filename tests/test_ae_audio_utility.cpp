// Host tests for CAEAudioUtility. No device, no game
// process. Stubbed externals (FindPlayerPed/Vehicle,
// OS_TimeMS, CWorld::PlayerInFocus, gScriptBanksLookup) are
// not yet reversed and have weak inert stubs in
// collision_stubs.cpp (gScriptBanksLookup has none), so the
// stubs here are strong. No libc/libm/std::/new/delete/
// vtable/typeinfo symbols are stubbed; rand/log10f/powf are
// the real libc/libm ones, made deterministic with srand.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Audio/AEAudioUtility.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// --- stub state -------------------------------------------------
static struct {
    void* vehicle = nullptr;
    void* ped = nullptr;
    int vehicleCalls = 0;
    int pedCalls = 0;
    int lastVehiclePlayer = -99;
    bool lastVehicleFlag = false;
    int lastPedPlayer = -99;
    uint32 timeMs = 0;
} S;

void* stub_FindPlayerVehicle(int player, bool flag)
    asm("_Z17FindPlayerVehicleib");
void* stub_FindPlayerVehicle(int player, bool flag) {
    ++S.vehicleCalls;
    S.lastVehiclePlayer = player;
    S.lastVehicleFlag = flag;
    return S.vehicle;
}
void* stub_FindPlayerPed(int player) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int player) {
    ++S.pedCalls;
    S.lastPedPlayer = player;
    return S.ped;
}
uint32 stub_OS_TimeMS() asm("_Z9OS_TimeMSv");
uint32 stub_OS_TimeMS() { return S.timeMs; }

uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
// Sized past the original int[30] so the event >= 1830
// out-of-bounds read quirk can be exercised safely here.
int32 stub_gScriptBanksLookup[200] asm("gScriptBanksLookup");

int main() {
    // StaticInitialise: seeds, descending powers, dead column.
    for (auto& pair : CAEAudioUtility::m_sfLogLookup)
        pair[0] = pair[1] = 777.0f;
    CAEAudioUtility::StaticInitialise();
    CHECK(CAEAudioUtility::m_sfLogLookup[0][0] == 0.0f);
    CHECK(CAEAudioUtility::m_sfLogLookup[0][1] == -100.0f);
    CHECK(CAEAudioUtility::m_sfLogLookup[1][0] == 1.0e-5f);
    CHECK_NEAR(CAEAudioUtility::m_sfLogLookup[1][1], 1.0f);
    CHECK_NEAR(CAEAudioUtility::m_sfLogLookup[49][0], 10.0f);
    CHECK_NEAR(CAEAudioUtility::m_sfLogLookup[48][0],
               10.0f / 1.2f);
    CHECK_NEAR(CAEAudioUtility::m_sfLogLookup[2][0],
               10.0f / std::pow(1.2f, 47.0f));
    // [1] column of pairs 2..49 untouched by the original.
    CHECK(CAEAudioUtility::m_sfLogLookup[2][1] == 777.0f);
    CHECK(CAEAudioUtility::m_sfLogLookup[49][1] == 777.0f);

    // GetRandomNumberInRange(int): 16-bit masked rand.
    std::srand(42);
    const int expectedRand = std::rand();
    std::srand(42);
    const float frac =
        static_cast<float>(expectedRand & 0xFFFF) / 65536.0f;
    CHECK(CAEAudioUtility::GetRandomNumberInRange(5, 15) ==
          static_cast<int>(frac * 11.0f) + 5);
    for (int i = 0; i < 1000; ++i) {
        const int v = CAEAudioUtility::GetRandomNumberInRange(-3, 7);
        CHECK(v >= -3 && v <= 7);
    }
    CHECK(CAEAudioUtility::GetRandomNumberInRange(9, 9) == 9);

    // GetRandomNumberInRange(float): full rand * 2^-31.
    std::srand(1234);
    const int expectedRandF = std::rand();
    std::srand(1234);
    CHECK_NEAR(CAEAudioUtility::GetRandomNumberInRange(2.0f, 4.0f),
               2.0f + 2.0f * static_cast<float>(expectedRandF) /
                          2147483648.0f);
    for (int i = 0; i < 1000; ++i) {
        const float v =
            CAEAudioUtility::GetRandomNumberInRange(-1.0f, 1.0f);
        CHECK(v >= -1.0f && v < 1.0f);
    }

    // ResolveProbability.
    CHECK(CAEAudioUtility::ResolveProbability(1.0f) == 1);
    CHECK(CAEAudioUtility::ResolveProbability(2.5f) == 1);
    CHECK(CAEAudioUtility::ResolveProbability(0.0f) == 0);
    CHECK(CAEAudioUtility::ResolveProbability(-1.0f) == 0);
    // NaN probability: fcmp/b.ge not taken, cset lt after
    // fcmp roll vs NaN gives 1 (TERAMATI 0x46DC74/0x46DC94).
    CHECK(CAEAudioUtility::ResolveProbability(
              std::nanf("")) == 1);
    std::srand(7);
    const float roll =
        static_cast<float>(std::rand()) / 2147483648.0f;
    std::srand(7);
    CHECK(CAEAudioUtility::ResolveProbability(roll + 0.01f) == 1);
    std::srand(7);
    CHECK(CAEAudioUtility::ResolveProbability(roll) == 0);

    // GetBankAndSoundFromScriptSlotAudioEvent.
    for (int i = 0; i < 200; ++i)
        stub_gScriptBanksLookup[i] = 1000 + i;
    int32 event = 1799, bank = -77, sound = -88;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 0);
    CHECK(bank == -77 && sound == -88); // nothing written
    event = -5;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 0);
    event = 1800;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 1);
    CHECK(bank == 1000 && sound == -1);
    event = 1999; // reads lookup[199], past the original [30]
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 1);
    CHECK(bank == 1199 && sound == -1);
    event = 2000;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 1);
    CHECK(bank == 147 && sound == 0);
    event = 2345;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 1);
    CHECK(bank == 148 && sound == 145);
    event = 0xFFFF;
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 0) == 1);
    CHECK(bank == 291 && sound == 0);
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 1) == 1);
    CHECK(bank == 291 && sound == 2);
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 3) == 1);
    CHECK(sound == 2);
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, 4) == 1);
    CHECK(sound == 0);
    CHECK(CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
              &event, &bank, &sound, -1) == 1);
    CHECK(sound == 0); // unsigned slot compare

    // GetPiecewiseLinear.
    float points[][2] = {{0.0f, 0.0f}, {1.0f, 10.0f},
                         {3.0f, 20.0f}, {4.0f, 20.0f}};
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(-1.0f, 4, points),
               0.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(0.0f, 4, points),
               0.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(0.5f, 4, points),
               5.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(1.0f, 4, points),
               10.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(2.0f, 4, points),
               15.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(3.5f, 4, points),
               20.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(99.0f, 4, points),
               20.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(
                   std::nanf(""), 4, points),
               20.0f); // NaN x: first fcmp/b.ge not taken,
                       // returns last y (TERAMATI 0x46DD74)
    float single[][2] = {{2.0f, 42.0f}};
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(0.0f, 1, single),
               42.0f);
    CHECK_NEAR(CAEAudioUtility::GetPiecewiseLinear(9.0f, 1, single),
               42.0f);

    // FindVehicleOfPlayer.
    alignas(16) static char fakeVehicle[0x200];
    alignas(16) static char fakePed[0x200];
    alignas(16) static char fakeAttached[0x200];
    stub_PlayerInFocus = 3;
    S.vehicle = fakeVehicle;
    S.ped = fakePed;
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() ==
          reinterpret_cast<CVehicle*>(fakeVehicle));
    CHECK(S.lastVehiclePlayer == 3 && S.lastVehicleFlag);
    CHECK(S.lastPedPlayer == -1); // called unconditionally
    S.vehicle = nullptr;
    std::memset(fakePed, 0, sizeof(fakePed));
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() == nullptr);
    // Attached entity of vehicle type (2) at ped+0x150.
    void* attachedPtr = fakeAttached;
    std::memcpy(fakePed + 0x150, &attachedPtr, sizeof(attachedPtr));
    std::memset(fakeAttached, 0, sizeof(fakeAttached));
    fakeAttached[0x5A] = 2;
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() ==
          reinterpret_cast<CVehicle*>(fakeAttached));
    fakeAttached[0x5A] = 3; // ped type: rejected
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() == nullptr);
    fakeAttached[0x5A] = static_cast<char>(0xA2); // status bits set
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() ==
          reinterpret_cast<CVehicle*>(fakeAttached));
    S.ped = nullptr;
    CHECK(CAEAudioUtility::FindVehicleOfPlayer() == nullptr);

    // AudioLog10.
    CHECK(CAEAudioUtility::AudioLog10(0.0f) == -5.0f);
    CHECK(CAEAudioUtility::AudioLog10(-10.0f) == -5.0f);
    CHECK(CAEAudioUtility::AudioLog10(9.0e-6f) == -5.0f);
    CHECK_NEAR(CAEAudioUtility::AudioLog10(1.0e-5f), -5.0f);
    CHECK_NEAR(CAEAudioUtility::AudioLog10(1.0f), 0.0f);
    CHECK_NEAR(CAEAudioUtility::AudioLog10(100.0f), 2.0f);
    // NaN: fcmp/b.ge to log10f not taken, returns -5
    // (TERAMATI 0x46DE6C).
    CHECK(CAEAudioUtility::AudioLog10(std::nanf("")) == -5.0f);

    // GetCurrentTimeInMilliseconds: 32-bit zero-extension.
    S.timeMs = 0xDEADBEEFu;
    CHECK(CAEAudioUtility::GetCurrentTimeInMilliseconds() ==
          0xDEADBEEFull);

    // ConvertFromBytesToMS / ConvertFromMSToBytes.
    // 44100 Hz stereo: 176.4 bytes/ms in float, so 17640
    // bytes is 99.99999 ms and floors to 99 (float quirk).
    CHECK(CAEAudioUtility::ConvertFromBytesToMS(17640, 44100, 2) ==
          99);
    CHECK(CAEAudioUtility::ConvertFromBytesToMS(176, 44100, 2) == 0);
    CHECK(CAEAudioUtility::ConvertFromBytesToMS(0, 44100, 2) == 0);
    CHECK(CAEAudioUtility::ConvertFromBytesToMS(100, 0, 2) ==
          INT32_MAX); // fcvtms saturation on +inf
    CHECK(CAEAudioUtility::ConvertFromBytesToMS(0, 0, 0) == 0);
    CHECK(CAEAudioUtility::ConvertFromMSToBytes(100, 44100, 2) ==
          17640); // 17640 % 4 == 0, quirk invisible
    // 22050 Hz mono: 44.1 bytes/ms; 10 ms -> floor 441,
    // + 441 % 2 = 442 (remainder added, not subtracted).
    CHECK(CAEAudioUtility::ConvertFromMSToBytes(10, 22050, 1) == 442);
    CHECK(CAEAudioUtility::ConvertFromMSToBytes(0, 44100, 2) == 0);
    // channels == 0: zero bytes/ms, no sdiv-by-zero crash.
    CHECK(CAEAudioUtility::ConvertFromMSToBytes(100, 44100, 0) == 0);

    if (failures == 0)
        std::printf("all CAEAudioUtility tests passed\n");
    return failures == 0 ? 0 : 1;
}
