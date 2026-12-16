// Host tests for CStuntJumpManager/CBoundBox (reversed, NOT
// verified on device). Externals already reversed elsewhere in
// the repo (CCamera, CStats, CTimer, CText, CWorld data,
// FindPlayerPed/Vehicle, CVehicle/CPed/CMessages/CHud/
// CAudioEngine entry points) are stubbed weak, attribute in
// front of the out-of-line definition, so a real TU wins at
// integration time. No base class is involved (all-static).
#include "../source/game/Control/StuntJumpManager.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/PlayerInfo.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Text.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording stubs ----
static void* g_ped;
static void* g_vehicleForSay;
static void* g_passenger;
static int g_findPedCalls;
static int g_findVehicleCalls;
static int g_appearance;
static int g_appearanceCalls;
static std::vector<uint16> g_stats;
static float g_timeScaleAtCamSet;
static int g_camSetCalls;
static CVector g_camSetPos;
static int g_takeControlCalls;
static void* g_takeControlEntity;
static int g_restoreCalls;
static std::vector<std::string> g_textKeys;
static bool g_textNullUsj;
static bool g_textNullReward;
static uint16 g_textBuf[4] = {1, 2, 0, 0};
static int g_bigQCalls;
static uint32 g_bigQTime;
static int g_bigNumCalls;
static int32 g_bigNumNumber;
static int g_helpCalls;
static std::string g_helpKey;
static int g_audioCalls;
static int32 g_audioEvent;
static int g_sayCalls;
static uint16 g_sayPhrase;

class CPed;
class CVehicle;
WEAK CPed* FindPlayerPed(int32 player) {
    CHECK(player == -1);
    g_findPedCalls++;
    return static_cast<CPed*>(g_ped);
}
WEAK CVehicle* FindPlayerVehicle(int32 player, bool) {
    CHECK(player == -1);
    g_findVehicleCalls++;
    return static_cast<CVehicle*>(g_vehicleForSay);
}
WEAK int32 stub_appearance(const void*) asm(
    "_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK int32 stub_appearance(const void*) {
    g_appearanceCalls++;
    return g_appearance;
}
WEAK void* stub_passenger(void*) asm(
    "_ZN8CVehicle19PickRandomPassengerEv");
WEAK void* stub_passenger(void*) { return g_passenger; }
WEAK void stub_say(void*, uint16 phrase, uint32, float, uint8, uint8,
                   uint8) asm("_ZN4CPed3SayEtjfhhh");
WEAK void stub_say(void*, uint16 phrase, uint32, float, uint8, uint8,
                   uint8) {
    g_sayCalls++;
    g_sayPhrase = phrase;
}
WEAK void CStats::IncrementStat(uint16 stat, float value) {
    CHECK(value == 1.0f);
    g_stats.push_back(stat);
}
WEAK void CCamera::SetCamPositionForFixedMode(const CVector& source,
                                              const CVector& up) {
    CHECK(up.x == 0.0f && up.y == 0.0f && up.z == 0.0f);
    g_camSetCalls++;
    g_camSetPos = source;
    g_timeScaleAtCamSet = CTimer::ms_fTimeScale;
}
WEAK void CCamera::TakeControl(CEntity* entity, int16 mode,
                               int16 switchType, int32 unk) {
    CHECK(mode == 15 && switchType == 2 && unk == 1);
    g_takeControlCalls++;
    g_takeControlEntity = entity;
}
WEAK void CCamera::RestoreWithJumpCut() { g_restoreCalls++; }
WEAK uint16* CText::Get(const char* key) {
    g_textKeys.emplace_back(key);
    if (g_textNullUsj && std::strcmp(key, "USJ") == 0)
        return nullptr;
    if (g_textNullReward && std::strcmp(key, "REWARD") == 0)
        return nullptr;
    return g_textBuf;
}
WEAK void stub_bigq(uint16*, uint32 time, uint16 style) asm(
    "_ZN9CMessages14AddBigMessageQEPtjt");
WEAK void stub_bigq(uint16*, uint32 time, uint16 style) {
    CHECK(style == 4);
    g_bigQCalls++;
    g_bigQTime = time;
}
WEAK void stub_bignum(uint16*, uint32 time, uint16 style, int32 number,
                      int32 a, int32 b, int32 c, int32 d, int32 e) asm(
    "_ZN9CMessages23AddBigMessageWithNumberEPtjtiiiiii");
WEAK void stub_bignum(uint16*, uint32 time, uint16 style, int32 number,
                      int32 a, int32 b, int32 c, int32 d, int32 e) {
    CHECK(time == 6000 && style == 5);
    CHECK(a == -1 && b == -1 && c == -1 && d == -1 && e == -1);
    g_bigNumCalls++;
    g_bigNumNumber = number;
}
WEAK void stub_help(const char* key, uint16*, bool, bool, bool,
                    uint32) asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
WEAK void stub_help(const char* key, uint16*, bool, bool, bool, uint32) {
    g_helpCalls++;
    g_helpKey = key;
}
WEAK void stub_audio(void*, int32 event, float a, float b) asm(
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
WEAK void stub_audio(void*, int32 event, float a, float b) {
    CHECK(a == 0.0f && b == 1.0f);
    g_audioCalls++;
    g_audioEvent = event;
}

// ---- weak storage for the externals' globals ----
WEAK alignas(16) char stub_players[2 * 0x1D8] asm(
    "_ZN6CWorld7PlayersE");
WEAK uint8 stub_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
WEAK alignas(16) char stub_theCamera[0xDB0] asm("TheCamera");
WEAK alignas(16) char stub_theText[0xAB0] asm("TheText");
WEAK alignas(16) char stub_audioEngine[0x100] asm("AudioEngine");
WEAK float CTimer::ms_fTimeScale;
WEAK float CTimer::ms_fTimeStep;

static CPlayerInfo& Player(int i) {
    return reinterpret_cast<CPlayerInfo*>(stub_players)[i];
}

template <typename T>
static T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Fake ped/vehicle/matrix blocks, sized past the highest offset
// Update touches (ped +0x708, vehicle +0x56B).
alignas(16) static char g_pedBuf[0x800];
alignas(16) static char g_vehicleBuf[0x800];
alignas(16) static char g_matrixBuf[0x40];

static void SetVehiclePos(float x, float y, float z) {
    Field<CVector>(g_matrixBuf, 0x30) = CVector(x, y, z);
}

static void Reset() {
    CStuntJumpManager::Shutdown();
    CStuntJumpManager::mp_Active = nullptr;
    CStuntJumpManager::m_bHitReward = false;
    CStuntJumpManager::m_iTimer = 0;
    CStuntJumpManager::m_jumpState =
        CStuntJumpManager::JUMP_INACTIVE;
    CStuntJumpManager::m_iNumJumps = 0;
    CStuntJumpManager::m_iNumCompleted = 0;
    CStuntJumpManager::Init();

    std::memset(stub_players, 0, sizeof(stub_players));
    stub_playerInFocus = 0;
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_vehicleBuf, 0, sizeof(g_vehicleBuf));
    std::memset(g_matrixBuf, 0, sizeof(g_matrixBuf));
    g_ped = g_pedBuf;
    Field<void*>(g_pedBuf, 0x708) = g_vehicleBuf;
    Field<uint64>(g_pedBuf, 0x584) = 0x100; // bit 8 (+0x585 bit 0)
    Field<char*>(g_vehicleBuf, 0x18) = g_matrixBuf;
    Field<void*>(g_vehicleBuf, 0x5A0) = g_pedBuf; // pDriver
    Field<CVector>(g_vehicleBuf, 0x68) = CVector(1.0f, 0, 0);
    SetVehiclePos(0, 0, 0);

    g_vehicleForSay = g_vehicleBuf;
    g_passenger = g_pedBuf;
    g_findPedCalls = g_findVehicleCalls = 0;
    g_appearance = 0;
    g_appearanceCalls = 0;
    g_stats.clear();
    g_camSetCalls = g_takeControlCalls = g_restoreCalls = 0;
    g_takeControlEntity = nullptr;
    g_textKeys.clear();
    g_textNullUsj = g_textNullReward = false;
    g_bigQCalls = g_bigNumCalls = g_helpCalls = 0;
    g_audioCalls = g_sayCalls = 0;
    CTimer::ms_fTimeScale = 1.0f;
    CTimer::ms_fTimeStep = 2.5f; // 50 ms per Update
}

static CBoundBox Box(float lo, float hi) {
    return CBoundBox(CVector(lo, lo, lo), CVector(hi, hi, hi));
}

// One jump whose start and end boxes both contain the origin.
static int32 AddOriginJump(int32 score = 500) {
    return CStuntJumpManager::AddOne(Box(-1, 1), Box(-2, 2),
                                     CVector(9, 8, 7), score);
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // IsPointWithin: inclusive, outside, NaN branch quirks.
    {
        CBoundBox box = Box(0, 10);
        CHECK(box.IsPointWithin(CVector(0, 0, 0)));
        CHECK(box.IsPointWithin(CVector(10, 10, 10)));
        CHECK(!box.IsPointWithin(CVector(-1, 5, 5)));
        CHECK(!box.IsPointWithin(CVector(5, 11, 5)));
        CHECK(!box.IsPointWithin(CVector(5, 5, -1)));
        CHECK(box.IsPointWithin(CVector(nan, 5, 5)));  // NaN x passes
        CHECK(!box.IsPointWithin(CVector(5, 5, nan))); // NaN z fails
        CBoundBox nanMax(CVector(0, 0, 0), CVector(10, 10, nan));
        CHECK(!nanMax.IsPointWithin(CVector(5, 5, 5)));
    }

    // Init: 256-entry pool, flags 0x80, m_bActive set, other
    // statics untouched.
    Reset();
    CStuntJumpManager::m_iNumJumps = 7;
    CStuntJumpManager::m_iTimer = 42;
    CStuntJumpManager::Shutdown();
    CStuntJumpManager::Init();
    CHECK(CStuntJumpManager::mp_poolStuntJumps != nullptr);
    CHECK(CStuntJumpManager::mp_poolStuntJumps->m_nSize == 256);
    CHECK(CStuntJumpManager::mp_poolStuntJumps->m_nFreeIndex == -1);
    CHECK(CStuntJumpManager::mp_poolStuntJumps->m_bOwnsArrays);
    CHECK(CStuntJumpManager::m_bActive);
    CHECK(CStuntJumpManager::m_iNumJumps == 7); // not reset
    CHECK(CStuntJumpManager::m_iTimer == 42);   // not reset
    for (int i = 0; i < 256; ++i)
        CHECK(CStuntJumpManager::mp_poolStuntJumps->m_aFlags[i] ==
              0x80);

    // AddOne: indices, field copies, generation bump, counts.
    Reset();
    CHECK(AddOriginJump() == 0);
    CHECK(CStuntJumpManager::AddOne(Box(3, 4), Box(5, 6),
                                    CVector(1, 2, 3), 250) == 1);
    CHECK(CStuntJumpManager::m_iNumJumps == 2);
    CHECK(CStuntJumpManager::GetNumStuntJumps() == 2);
    {
        CStuntJump& jump =
            CStuntJumpManager::mp_poolStuntJumps->m_aStorage[1];
        CHECK(jump.m_bbStart.m_vecMin.x == 3.0f);
        CHECK(jump.m_bbEnd.m_vecMax.z == 6.0f);
        CHECK(jump.m_vecCamera.y == 2.0f);
        CHECK(jump.m_iScore == 250);
        CHECK(!jump.m_bPassed && !jump.m_bFound);
        CHECK(CStuntJumpManager::mp_poolStuntJumps->m_aFlags[0] == 1);
        CHECK(CStuntJumpManager::mp_poolStuntJumps->m_aFlags[1] == 1);
        CHECK(CStuntJumpManager::mp_poolStuntJumps->m_nFreeIndex == 1);
    }

    // AddOne: no pool -> -1; full pool -> -1; freed slot is
    // reused with its generation incremented.
    Reset();
    CStuntJumpManager::Shutdown();
    CHECK(AddOriginJump() == -1);
    {
        static CStuntJump storage[2];
        static uint8 flags[2] = {0x05, 0x80}; // slot 0 occupied, gen 5
        CStuntJumpPool pool{};
        pool.m_aStorage = storage;
        pool.m_aFlags = flags;
        pool.m_nSize = 2;
        pool.m_nFreeIndex = 0;
        pool.m_bOwnsArrays = false;
        CStuntJumpManager::mp_poolStuntJumps = &pool;
        CHECK(AddOriginJump() == 1);
        CHECK(flags[1] == 1);
        CHECK(AddOriginJump() == -1); // full after wrap
        flags[0] = 0x85;              // free slot 0 again
        pool.m_nFreeIndex = 1;
        CHECK(AddOriginJump() == 0);
        CHECK(flags[0] == 6); // generation 5 -> 6
        // Null storage + index 0: flag consumed, -1, no count.
        pool.m_aStorage = nullptr;
        flags[0] = 0x80;
        flags[1] = 0x00;
        pool.m_nFreeIndex = 1;
        const int32 before = CStuntJumpManager::m_iNumJumps;
        CHECK(AddOriginJump() == -1);
        CHECK(flags[0] == 1);
        CHECK(CStuntJumpManager::m_iNumJumps == before);
        CStuntJumpManager::mp_poolStuntJumps = nullptr;
    }

    // ShutdownForRestart: slots freed, statics reset, m_bActive
    // and the pool survive. Shutdown nulls the pool only.
    Reset();
    AddOriginJump();
    CStuntJumpManager::mp_Active =
        &CStuntJumpManager::mp_poolStuntJumps->m_aStorage[0];
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 99;
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_JUMPING;
    CStuntJumpManager::m_iNumCompleted = 1;
    CStuntJumpManager::ShutdownForRestart();
    CHECK(CStuntJumpManager::mp_poolStuntJumps != nullptr);
    CHECK(CStuntJumpManager::mp_poolStuntJumps->m_aFlags[0] == 0x80);
    CHECK(CStuntJumpManager::mp_Active == nullptr);
    CHECK(!CStuntJumpManager::m_bHitReward);
    CHECK(CStuntJumpManager::m_iTimer == 0);
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_INACTIVE);
    CHECK(CStuntJumpManager::m_iNumJumps == 0);
    CHECK(CStuntJumpManager::m_iNumCompleted == 0);
    CHECK(CStuntJumpManager::m_bActive); // not reset
    CStuntJumpManager::Shutdown();
    CHECK(CStuntJumpManager::mp_poolStuntJumps == nullptr);
    CStuntJumpManager::Shutdown(); // again: no crash

    // SetActive / Render.
    Reset();
    CStuntJumpManager::SetActive(false);
    CHECK(!CStuntJumpManager::m_bActive);
    CStuntJumpManager::SetActive(true);
    CHECK(CStuntJumpManager::m_bActive);
    CStuntJumpManager::Render();

    // Update INACTIVE: happy path triggers the jump.
    Reset();
    AddOriginJump();
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_JUMPING);
    CHECK(CStuntJumpManager::mp_Active ==
          &CStuntJumpManager::mp_poolStuntJumps->m_aStorage[0]);
    CHECK(CStuntJumpManager::m_iTimer == 0);
    CHECK(!CStuntJumpManager::m_bHitReward);
    CHECK(CStuntJumpManager::mp_Active->m_bFound);
    CHECK(g_stats.size() == 1 && g_stats[0] == 144);
    CHECK(CTimer::ms_fTimeScale == 0.3f);
    CHECK(g_timeScaleAtCamSet == 0.3f);
    CHECK(g_camSetCalls == 1 && g_camSetPos.x == 9.0f);
    CHECK(g_takeControlCalls == 1);
    CHECK(g_takeControlEntity == g_vehicleBuf);
    CHECK(g_appearanceCalls == 3);

    // INACTIVE gates: each one leaves the state inactive.
    Reset();
    AddOriginJump();
    CStuntJumpManager::m_bActive = false;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_INACTIVE);

    Reset();
    AddOriginJump();
    Player(0).PlayerState = 1;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    Reset();
    AddOriginJump();
    Field<void*>(g_pedBuf, 0x708) = nullptr;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    Reset();
    AddOriginJump();
    Field<uint64>(g_pedBuf, 0x584) = 0; // ped flag bit 8 clear
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    for (int appearance : {4, 5, 3}) {
        Reset();
        AddOriginJump();
        g_appearance = appearance;
        CStuntJumpManager::Update();
        CHECK(CStuntJumpManager::mp_Active == nullptr);
    }

    Reset();
    AddOriginJump();
    Field<void*>(g_vehicleBuf, 0x5A0) = g_matrixBuf; // not driver
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);
    CHECK(g_appearanceCalls == 1); // bailed before checks 2/3

    Reset();
    AddOriginJump();
    Field<uint8>(g_vehicleBuf, 0xE9) = 1; // collision records
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    Reset();
    AddOriginJump();
    Field<CVector>(g_vehicleBuf, 0x68) = CVector(0.39f, 0, 0);
    CStuntJumpManager::Update(); // 0.39*50 = 19.5 < 20
    CHECK(CStuntJumpManager::mp_Active == nullptr);
    Field<CVector>(g_vehicleBuf, 0x68) = CVector(0.4f, 0, 0);
    CStuntJumpManager::Update(); // exactly 20 passes
    CHECK(CStuntJumpManager::mp_Active != nullptr);

    // No pool: FindPlayerPed is not even called. Invalid state
    // is ignored.
    Reset();
    CStuntJumpManager::Shutdown();
    CStuntJumpManager::Update();
    CHECK(g_findPedCalls == 0);
    Reset();
    AddOriginJump();
    CStuntJumpManager::m_jumpState =
        static_cast<CStuntJumpManager::JumpState>(7);
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    // Two matching start boxes: the last one wins, side effects
    // run for both. A NaN z position still triggers (inlined
    // test quirk). Position falls back to vehicle+0x8 without a
    // matrix.
    Reset();
    AddOriginJump();
    CStuntJumpManager::AddOne(Box(-1, 1), Box(-2, 2),
                              CVector(4, 4, 4), 600);
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active ==
          &CStuntJumpManager::mp_poolStuntJumps->m_aStorage[1]);
    CHECK(g_stats.size() == 2);
    CHECK(g_camSetCalls == 2 && g_camSetPos.x == 4.0f);

    Reset();
    AddOriginJump();
    SetVehiclePos(0, 0, nan);
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_JUMPING);

    Reset();
    AddOriginJump();
    Field<char*>(g_vehicleBuf, 0x18) = nullptr;
    Field<CVector>(g_vehicleBuf, 0x8) = CVector(0, 0, 0);
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::mp_Active != nullptr);

    // Update JUMPING: in the end box, not landed -> hit reward,
    // timer advances by the step, state stays JUMPING.
    Reset();
    AddOriginJump();
    CStuntJumpManager::Update(); // trigger
    CStuntJumpManager::Update(); // jumping, pos in end box
    CHECK(CStuntJumpManager::m_bHitReward);
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_JUMPING);
    CHECK(CStuntJumpManager::m_iTimer == 50);

    // JUMPING landed flags: PlayerState, m_info status, vehicle
    // flag bytes, ped flag bit clear. Each lands with the timer
    // restarted from 0 (+ one step).
    auto jumpingSetup = []() {
        Reset();
        AddOriginJump();
        CStuntJumpManager::Update();
        CStuntJumpManager::m_iTimer = 500;
    };
    jumpingSetup();
    Player(0).PlayerState = 2;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);
    CHECK(CStuntJumpManager::m_iTimer == 50);
    CHECK(CStuntJumpManager::m_bHitReward);

    jumpingSetup();
    Field<uint8>(g_vehicleBuf, 0x5A) = 0x28;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);

    jumpingSetup();
    Field<uint8>(g_vehicleBuf, 0x56B) = 0x40;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);

    jumpingSetup();
    Field<uint8>(g_vehicleBuf, 0x65) = 0x01;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);

    jumpingSetup();
    Field<uint64>(g_pedBuf, 0x584) = 0;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);

    // Collision records with timer > 99: lands without the
    // end-box test, so no hit reward even inside the end box.
    jumpingSetup();
    Field<uint8>(g_vehicleBuf, 0xE9) = 1;
    CStuntJumpManager::m_iTimer = 100;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);
    CHECK(!CStuntJumpManager::m_bHitReward);
    CHECK(CStuntJumpManager::m_iTimer == 50);

    // JUMPING with no active jump resets to INACTIVE.
    Reset();
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_JUMPING;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_INACTIVE);

    // Say(37) only on the timer crossing of 1000.
    jumpingSetup();
    SetVehiclePos(100, 100, 100); // outside end box, not landed
    CStuntJumpManager::m_iTimer = 990;
    CStuntJumpManager::Update(); // 990 + 50 = 1040: crosses
    CHECK(g_sayCalls == 1 && g_sayPhrase == 37);
    CHECK(g_findVehicleCalls == 2);
    CStuntJumpManager::Update(); // old timer > 1000: no repeat
    CHECK(g_sayCalls == 1);

    jumpingSetup();
    SetVehiclePos(100, 100, 100);
    CStuntJumpManager::m_iTimer = 990;
    g_vehicleForSay = nullptr;
    CStuntJumpManager::Update();
    CHECK(g_sayCalls == 0 && g_findVehicleCalls == 1);

    jumpingSetup();
    SetVehiclePos(100, 100, 100);
    CStuntJumpManager::m_iTimer = 990;
    g_passenger = nullptr;
    CStuntJumpManager::Update();
    CHECK(g_sayCalls == 0 && g_findVehicleCalls == 2);

    // Timer step conversion: negative/NaN time step -> 0.
    jumpingSetup();
    SetVehiclePos(100, 100, 100);
    CStuntJumpManager::m_iTimer = 10;
    CTimer::ms_fTimeStep = -5.0f;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_iTimer == 10);
    CTimer::ms_fTimeStep = nan;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_iTimer == 10);

    // Update LANDED: waits 300 ms, then pays m_iScore.
    Reset();
    AddOriginJump(500);
    CStuntJumpManager::AddOne(Box(50, 60), Box(50, 60),
                              CVector(0, 0, 0), 700);
    CStuntJumpManager::Update(); // trigger jump 0
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 200;
    Player(0).Score = 1000;
    CStuntJumpManager::Update(); // 250 < 300: still landed
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_LANDED);
    CHECK(g_restoreCalls == 0);
    CStuntJumpManager::Update(); // 300: pays out
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_INACTIVE);
    CHECK(CStuntJumpManager::mp_Active == nullptr);
    CHECK(CTimer::ms_fTimeScale == 1.0f);
    CHECK(g_restoreCalls == 1);
    CHECK(CStuntJumpManager::m_iNumCompleted == 1);
    CHECK(Player(0).Score == 1500);
    CHECK(g_stats.size() == 2 && g_stats[1] == 145);
    CHECK(g_audioCalls == 1 && g_audioEvent == 43);
    CHECK(g_bigQCalls == 1 && g_bigQTime == 5000);
    CHECK(g_helpCalls == 0); // not all jumps completed
    CHECK(g_bigNumCalls == 1 && g_bigNumNumber == 500);
    CHECK(g_textKeys.size() == 2 && g_textKeys[0] == "USJ" &&
          g_textKeys[1] == "REWARD");

    // LANDED without a hit, or already passed: camera restored,
    // no reward, state cleaned up.
    Reset();
    AddOriginJump();
    CStuntJumpManager::Update();
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = false;
    CStuntJumpManager::m_iTimer = 300;
    CStuntJumpManager::Update();
    CHECK(g_restoreCalls == 1);
    CHECK(CStuntJumpManager::m_iNumCompleted == 0);
    CHECK(g_bigNumCalls == 0);
    CHECK(CStuntJumpManager::mp_Active == nullptr);

    Reset();
    AddOriginJump();
    CStuntJumpManager::Update();
    CStuntJumpManager::mp_Active->m_bPassed = true;
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 300;
    CStuntJumpManager::Update();
    CHECK(CStuntJumpManager::m_iNumCompleted == 0);
    CHECK(Player(0).Score == 0);

    // Last jump completed: 10000 reward + USJ_ALL help message.
    Reset();
    AddOriginJump(500);
    CStuntJumpManager::Update();
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 300;
    CStuntJumpManager::Update();
    CHECK(Player(0).Score == 10000);
    CHECK(g_bigNumNumber == 10000);
    CHECK(g_helpCalls == 1 && g_helpKey == "USJ_ALL");
    CHECK(g_textKeys.size() == 3 && g_textKeys[1] == "USJ_ALL");

    // Missing GXT entries skip only their own message.
    Reset();
    AddOriginJump();
    CStuntJumpManager::AddOne(Box(50, 60), Box(50, 60),
                              CVector(0, 0, 0), 700);
    CStuntJumpManager::Update();
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 300;
    g_textNullUsj = true;
    CStuntJumpManager::Update();
    CHECK(g_bigQCalls == 0);
    CHECK(g_bigNumCalls == 1);

    Reset();
    AddOriginJump();
    CStuntJumpManager::AddOne(Box(50, 60), Box(50, 60),
                              CVector(0, 0, 0), 700);
    CStuntJumpManager::Update();
    CStuntJumpManager::m_jumpState = CStuntJumpManager::JUMP_LANDED;
    CStuntJumpManager::m_bHitReward = true;
    CStuntJumpManager::m_iTimer = 300;
    g_textNullReward = true;
    CStuntJumpManager::Update();
    CHECK(g_bigQCalls == 1);
    CHECK(g_bigNumCalls == 0);
    CHECK(CStuntJumpManager::m_jumpState ==
          CStuntJumpManager::JUMP_INACTIVE);

    CStuntJumpManager::Shutdown();
    if (failures == 0)
        std::printf("all stunt jump manager tests passed\n");
    return failures ? 1 : 0;
}
