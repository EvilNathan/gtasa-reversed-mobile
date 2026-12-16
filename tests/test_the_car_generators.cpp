// Host tests for CTheCarGenerators (reversed, NOT verified on
// device). Only TheCarGenerators.cpp is linked. Stubs for
// externals already reversed in other repo files
// (CCarGenerator::Process, CGenericGameStorage work buffer,
// CTimer::m_snTimeInMilliseconds, CCutsceneMgr::
// ms_cutsceneProcessing) are weak, attribute in front of the
// out-of-line definition; the stub for the unreversed
// FindPlayerTrain is strong so it overrides any weak inert
// stub in collision_stubs.cpp.
#include "../source/game/Vehicles/TheCarGenerators.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#undef NDEBUG
#include <cassert>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define WEAK __attribute__((weak))

using TCG = CTheCarGenerators;

// ---- stubs ----
static std::vector<int32> g_processed;
WEAK void CCarGenerator::Process() {
    g_processed.push_back(
        static_cast<int32>(this - TCG::CarGeneratorArray));
}

static std::vector<uint8> g_stream;
static std::size_t g_readPos = 0;
WEAK bool CGenericGameStorage::_SaveDataToWorkBuffer(void* data,
                                                     int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_stream.insert(g_stream.end(), p, p + size);
    return true;
}
WEAK bool CGenericGameStorage::_LoadDataFromWorkBuffer(void* data,
                                                       int32 size) {
    std::memcpy(data, g_stream.data() + g_readPos,
                static_cast<std::size_t>(size));
    g_readPos += static_cast<std::size_t>(size);
    return true;
}

WEAK uint32 CTimer::m_snTimeInMilliseconds = 0;
extern bool stub_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
WEAK bool stub_cutsceneProcessing = false;

static void* g_playerTrain = nullptr;
static int32 g_findTrainArg = 0;
extern void* stub_FindPlayerTrain(int32 player)
    asm("_Z15FindPlayerTraini");
void* stub_FindPlayerTrain(int32 player) {
    g_findTrainArg = player;
    return g_playerTrain;
}

static int32 Create(float heading = 0.0f, int32 model = 400,
                    uint8 level = 0) {
    return TCG::CreateCarGenerator(1.5f, -2.25f, 3.0f, heading,
                                   model, 3, -1, 1, 10, 20, 100,
                                   200, level, 1);
}

int main() {
    // Init: counters zeroed, handler reset, only m_used cleared.
    std::memset(TCG::CarGeneratorArray, 0xA5,
                sizeof(TCG::CarGeneratorArray));
    std::memset(&TCG::m_SpecialPlateHandler, 0xA5,
                sizeof(TCG::m_SpecialPlateHandler));
    TCG::NumOfCarGenerators = 77;
    TCG::ProcessCounter = 9;
    TCG::GenerateEvenIfPlayerIsCloseCounter = 9;
    TCG::Init();
    CHECK(TCG::NumOfCarGenerators == 0);
    CHECK(TCG::ProcessCounter == 0);
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 0);
    CHECK(TCG::m_SpecialPlateHandler.m_nSpecialPlates == 0);
    for (int i = 0; i < 15; i++) {
        CHECK(TCG::m_SpecialPlateHandler.m_aSpecialPlates[i]
                  .generatorIndex == -1);
        CHECK(TCG::m_SpecialPlateHandler.m_aSpecialPlates[i]
                  .plateText[0] == 0);
        CHECK(static_cast<uint8>(TCG::m_SpecialPlateHandler
                                     .m_aSpecialPlates[i]
                                     .plateText[1]) == 0xA5);
    }
    for (int i = 0; i < 500; i++) {
        CHECK(TCG::CarGeneratorArray[i].m_used == 0);
        CHECK(TCG::CarGeneratorArray[i].m_level == 0xA5);
    }

    // CreateCarGenerator: model gate.
    CTimer::m_snTimeInMilliseconds = 1000;
    CHECK(Create(0.0f, 399) == -1);
    CHECK(Create(0.0f, 631) == -1);
    CHECK(Create(0.0f, -2) == -1);
    CHECK(TCG::NumOfCarGenerators == 0);
    // Preset flag byte: bActive + bits 5..7 survive, wait/owned
    // cleared, highPriority/ignore set from args.
    reinterpret_cast<uint8*>(&TCG::CarGeneratorArray[0])[0x0D] =
        0xFF;
    int32 idx = Create(90.0f, 400);
    CHECK(idx == 0);
    CHECK(TCG::NumOfCarGenerators == 1);
    const CCarGenerator& g0 = TCG::CarGeneratorArray[0];
    CHECK(g0.VisibleModel == 400);
    CHECK(g0.car_remap1 == 3);
    CHECK(g0.car_remap2 == 0xFF);
    CHECK(g0.nX == 12);   // 1.5 * 8
    CHECK(g0.nY == -18);  // -2.25 * 8
    CHECK(g0.nZ == 24);
    CHECK(g0.rot == 64);  // 90deg -> pi/2 * 40.743664 = 64.0
    CHECK(g0.ChanceOfCarAlarm == 10);
    CHECK(g0.ChanceOfCarLocked == 20);
    CHECK(reinterpret_cast<const uint8*>(&g0)[0x0D] ==
          (0xE4 | 0x02 | 0x10));
    CHECK(g0.MinDelay == 100);
    CHECK(g0.MaxDelay == 200);
    CHECK(g0.NextGen == 1001);
    CHECK(g0.LatestCarID == -1);
    CHECK(g0.GenerateCount == 0);
    CHECK(g0.m_level == 0);
    CHECK(g0.m_used == 1);

    // Heading wrap + random model + level, next free slot.
    CHECK(Create(-90.0f, -1, 5) == 1);
    CHECK(TCG::CarGeneratorArray[1].rot == 192);
    CHECK(TCG::CarGeneratorArray[1].VisibleModel == -1);
    CHECK(TCG::CarGeneratorArray[1].m_level == 5);
    CHECK(Create(720.0f + 180.0f, 630) == 2);
    CHECK(TCG::CarGeneratorArray[2].rot == 128);
    CHECK(Create(std::nanf(""), 400) == 3);
    CHECK(TCG::CarGeneratorArray[3].rot == 0);
    CHECK(TCG::NumOfCarGenerators == 4);

    // Full array -> -1, count unchanged.
    for (int i = 4; i < 500; i++)
        TCG::CarGeneratorArray[i].m_used = 1;
    CHECK(Create() == -1);
    CHECK(TCG::NumOfCarGenerators == 4);
    // Last slot free -> 499.
    TCG::CarGeneratorArray[499].m_used = 0;
    CHECK(Create() == 499);
    CHECK(TCG::NumOfCarGenerators == 5);

    // RemoveCarGenerators: level match clears level+used and
    // decrements even for unused slots.
    std::memset(TCG::CarGeneratorArray, 0,
                sizeof(TCG::CarGeneratorArray));
    TCG::Init();
    CHECK(Create(0.0f, 400, 5) == 0);
    CHECK(Create(0.0f, 400, 5) == 1);
    CHECK(Create(0.0f, 400, 6) == 2);
    TCG::RemoveCarGenerators(5);
    CHECK(TCG::NumOfCarGenerators == 1);
    CHECK(TCG::CarGeneratorArray[0].m_used == 0);
    CHECK(TCG::CarGeneratorArray[0].m_level == 0);
    CHECK(TCG::CarGeneratorArray[2].m_used == 1);
    // Removing level 0 hits every cleared/unused slot: 499 of
    // them (all but slot 2), count goes very negative.
    TCG::RemoveCarGenerators(0);
    CHECK(TCG::NumOfCarGenerators == 1 - 499);
    CHECK(TCG::CarGeneratorArray[2].m_used == 1);

    // Process: gates, counter quirk, stride, counter decrement.
    TCG::Init();
    for (int i = 0; i < 500; i++)
        TCG::CarGeneratorArray[i].m_used = 1;
    TCG::GenerateEvenIfPlayerIsCloseCounter = 2;
    g_playerTrain = reinterpret_cast<void*>(0x1);
    g_processed.clear();
    TCG::Process();
    CHECK(g_findTrainArg == -1);
    CHECK(g_processed.empty());
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 2);
    g_playerTrain = nullptr;
    stub_cutsceneProcessing = true;
    TCG::Process();
    CHECK(g_processed.empty());
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 2);
    stub_cutsceneProcessing = false;
    // Counter stays 0: slots 0,4,...,496 (125 slots).
    TCG::Process();
    CHECK(TCG::ProcessCounter == 0);
    CHECK(g_processed.size() == 125);
    CHECK(g_processed.front() == 0);
    CHECK(g_processed.back() == 496);
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 1);
    g_processed.clear();
    TCG::Process();
    CHECK(g_processed.size() == 125);
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 0);
    // Counter 3 -> 1, then sticks at 1: slots 1,5,...,497.
    TCG::ProcessCounter = 3;
    g_processed.clear();
    TCG::Process();
    CHECK(TCG::ProcessCounter == 1);
    CHECK(g_processed.size() == 125);
    CHECK(g_processed.front() == 1);
    CHECK(g_processed.back() == 497);
    g_processed.clear();
    TCG::Process();
    CHECK(TCG::ProcessCounter == 1);
    CHECK(g_processed.front() == 1);
    // Unused slots skipped; counter 2 -> slots 2,...,498.
    TCG::ProcessCounter = 2;
    TCG::CarGeneratorArray[2].m_used = 0;
    g_processed.clear();
    TCG::Process();
    CHECK(g_processed.size() == 124);
    CHECK(g_processed.front() == 6);
    CHECK(g_processed.back() == 498);

    // Save/Load round trip: only level-0 used slots written.
    TCG::Init();
    CHECK(Create(45.0f, 411, 0) == 0);
    CHECK(Create(0.0f, 412, 7) == 1); // IPL: not saved
    TCG::CarGeneratorArray[0].m_used = 0;
    CHECK(Create(0.0f, 413, 0) == 0);
    TCG::ProcessCounter = 3;
    TCG::GenerateEvenIfPlayerIsCloseCounter = 6;
    TCG::m_SpecialPlateHandler.m_nSpecialPlates = 1;
    TCG::m_SpecialPlateHandler.m_aSpecialPlates[0]
        .generatorIndex = 0;
    std::strcpy(TCG::m_SpecialPlateHandler.m_aSpecialPlates[0]
                    .plateText,
                "ABC123");
    CCarGenerator savedSlot = TCG::CarGeneratorArray[0];
    g_stream.clear();
    CHECK(TCG::Save());
    // 4 + 1 + 1 + (2 + 0x20) * 1 + 4 + 15 * 0x10
    CHECK(g_stream.size() == 4 + 1 + 1 + 34 + 4 + 240);
    int32 savedCount;
    std::memcpy(&savedCount, g_stream.data(), 4);
    CHECK(savedCount == 1);
    CHECK(g_stream[4] == 3);
    CHECK(g_stream[5] == 6);
    uint16 savedIndex;
    std::memcpy(&savedIndex, g_stream.data() + 6, 2);
    CHECK(savedIndex == 0);

    // Scramble, then Load restores; Num kept as read (3, the
    // in-memory count at save time is NOT what is stored: the
    // stored count is the level-0 used count, 1).
    TCG::Init();
    TCG::CarGeneratorArray[1].m_used = 1;
    g_readPos = 0;
    CHECK(TCG::Load());
    CHECK(g_readPos == g_stream.size());
    CHECK(TCG::NumOfCarGenerators == 1);
    CHECK(TCG::ProcessCounter == 3);
    CHECK(TCG::GenerateEvenIfPlayerIsCloseCounter == 6);
    CHECK(std::memcmp(&TCG::CarGeneratorArray[0], &savedSlot,
                      0x20) == 0);
    CHECK(TCG::CarGeneratorArray[1].m_used == 0); // Init ran
    CHECK(TCG::m_SpecialPlateHandler.m_nSpecialPlates == 1);
    CHECK(std::strcmp(TCG::m_SpecialPlateHandler
                          .m_aSpecialPlates[0]
                          .plateText,
                      "ABC123") == 0);

    // Load quirk: out-of-range index leaves its 32 bytes in the
    // stream, desyncing everything after it.
    g_stream.clear();
    auto put = [](const void* p, std::size_t n) {
        const uint8* b = static_cast<const uint8*>(p);
        g_stream.insert(g_stream.end(), b, b + n);
    };
    int32 one = 1;
    uint8 zero8 = 0;
    uint16 badIndex = 500;
    uint8 filler[0x20];
    std::memset(filler, 0x5A, sizeof(filler));
    put(&one, 4);
    put(&zero8, 1);
    put(&zero8, 1);
    put(&badIndex, 2);
    put(filler, 0x20); // not consumed by Load
    int32 plates = 0;
    put(&plates, 4);
    uint8 plateBytes[15 * 0x10] = {};
    put(plateBytes, sizeof(plateBytes));
    g_readPos = 0;
    CHECK(TCG::Load());
    // Handler count read from the filler instead of `plates`.
    CHECK(TCG::m_SpecialPlateHandler.m_nSpecialPlates ==
          0x5A5A5A5A);
    CHECK(g_readPos == g_stream.size() - 0x20);

    if (failures == 0)
        std::printf("test_the_car_generators: all checks passed\n");
    return failures ? 1 : 0;
}
