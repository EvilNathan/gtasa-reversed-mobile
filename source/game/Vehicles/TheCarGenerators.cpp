// CTheCarGenerators — all 6 ledger symbols reimplemented from
// the arm64 disassembly of the locked target build (SHA-256
// 12527bfd...c6af11): Save 0x580004, Load 0x58016C (both
// SaveLoad/savegame_overlay.cpp), Process 0x690560,
// CreateCarGenerator 0x6905FC, RemoveCarGenerators 0x690764,
// Init 0x6907A8 (Vehicles/cargen.cpp).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked otherwise.
//
// Integration conflicts (do not edit those files from here):
// - CarCtrl.cpp carries a placeholder `class CTheCarGenerators`
//   with only GenerateEvenIfPlayerIsCloseCounter; including
//   TheCarGenerators.h next to it is a redefinition until the
//   coordinator removes the placeholder.
// - Control/CarGenerator.cpp, Core/FileLoader.cpp and
//   Buildings/IplStore.cpp reach the statics /
//   CreateCarGenerator / RemoveCarGenerators by asm label;
//   they bind to the definitions below unchanged.
// - Core/GenericGameStorage.cpp and Core/Game.cpp declare
//   Save/Load/Init/Process as void via asm label; the real
//   Save/Load return bool (DWARF), always true. Mangling is
//   unaffected.
//
// Quirks kept (TERAMATI):
// - Process: ProcessCounter never increments. The update is
//   `counter = (counter + 1 == 4) ? 1 : counter` (csinc), so
//   after Init it stays 0 forever and only slots 0,4,...,496
//   are ever processed (stride 4, last index 496 + counter%4:
//   the bound test runs after the body, on the index just
//   processed, against 496). A
//   counter loaded from a save file >= 4 also sticks, starting
//   the stride at that value. GenerateEvenIfPlayerIsCloseCounter
//   decrements only on the non-early-return path.
// - CreateCarGenerator: model must be -1 or 400..630, else -1
//   with no slot touched. First m_used == 0 slot wins; a full
//   array returns -1. The slot fill is CCarGenerator::Setup
//   inlined (same flag masking: bActive and bits 5..7 preserved,
//   bWait/bOwned cleared) plus NumOfCarGenerators++ and
//   GenerateCount = 0 (so a fresh generator does nothing until
//   SwitchOn). Heading wraps in degrees to [0,360), then
//   radians only from below; NaN heading yields rot 0.
// - RemoveCarGenerators: every slot whose m_level matches is
//   cleared (m_level and m_used zeroed by one 16-bit store) and
//   NumOfCarGenerators decremented — even slots already unused,
//   so removing level 0 (or repeating a removal) drives the
//   count negative / further down.
// - Init: only m_used is cleared in the array; all other slot
//   bytes survive. The special-plate handler is reset inline
//   (15 entries index -1 / plate[0] 0, count 0), not via
//   CSpecialPlateHandler::Init.
// - Save: only level-0, used generators are written (IPL
//   generators are not saved). Format: int32 count, uint8
//   ProcessCounter, uint8 GenerateEvenIfPlayerIsCloseCounter,
//   then per generator uint16 index + raw 0x20 slot, then
//   int32 m_nSpecialPlates + 15 raw 0x10 plates. Each chunk
//   except the two counters goes through a malloc'd copy that
//   is freed after _SaveDataToWorkBuffer; malloc results are
//   dereferenced unchecked. Always returns true.
// - Load: calls Init first, then reads NumOfCarGenerators /
//   counters straight into the statics. Per entry it reads a
//   uint16 index and, only if index <= 499, the raw 0x20 slot;
//   an out-of-range index leaves its 32 bytes in the stream
//   (desync kept). The loop compares the file count against
//   the iteration counter truncated to uint16. NumOfCarGenerators
//   is kept as read, never recomputed. Always returns true.

#include "TheCarGenerators.h"

#include "../Core/GenericGameStorage.h"
#include "../Core/Timer.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CCutsceneMgr::ms_cutsceneProcessing (Animation/CutsceneMgr.h;
// bool, libGTASA+0xBA8926). Reached by asm label to avoid the
// heavy AnimManager/RpAnimBlend include chain.
extern bool CutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
// FindPlayerTrain(int) at 0x4EFE54 (Core/player.cpp, unmapped).
// Only the null test is TERAMATI here; the pointee type
// (CVehicle*) is INFERENSI.
void* FindPlayerTrain(int32 player) asm("_Z15FindPlayerTraini");

CCarGenerator CTheCarGenerators::CarGeneratorArray[500];
int32 CTheCarGenerators::NumOfCarGenerators = 0;
uint8 CTheCarGenerators::ProcessCounter = 0;
uint8 CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter = 0;
CSpecialPlateHandler CTheCarGenerators::m_SpecialPlateHandler;

namespace {

// fcvtzs with fixed-point shift 3, then strh: saturating
// trunc(coord * 8) kept to the low 16 bits (same as
// CCarGenerator::Setup in Control/CarGenerator.cpp).
int16 Fixed8(float coord) {
    float v = coord * 8.0f;
    if (std::isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return static_cast<int16>(0xFFFF);
    if (v < -2147483648.0f)
        return 0;
    return static_cast<int16>(static_cast<int32>(v));
}

// fcvtzs then strb: saturating trunc kept to the low 8 bits.
uint8 TruncByte(float v) {
    if (std::isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return 0xFF;
    if (v < -2147483648.0f)
        return 0;
    return static_cast<uint8>(static_cast<int32>(v));
}

// Save chunk via a malloc'd copy, freed afterwards; the malloc
// result is dereferenced unchecked (TERAMATI).
void SaveChunk(const void* data, int32 size) {
    void* buf = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(buf, data, static_cast<std::size_t>(size));
    CGenericGameStorage::_SaveDataToWorkBuffer(buf, size);
    std::free(buf);
}

} // namespace

// 0x6907A8.
void CTheCarGenerators::Init() {
    NumOfCarGenerators = 0;
    ProcessCounter = 0;
    GenerateEvenIfPlayerIsCloseCounter = 0;
    for (int32 i = 0; i < 15; i++) {
        m_SpecialPlateHandler.m_aSpecialPlates[i].generatorIndex =
            -1;
        m_SpecialPlateHandler.m_aSpecialPlates[i].plateText[0] = 0;
    }
    m_SpecialPlateHandler.m_nSpecialPlates = 0;
    for (int32 i = 0; i < 500; i++)
        CarGeneratorArray[i].m_used = 0;
}

// 0x6905FC.
int32 CTheCarGenerators::CreateCarGenerator(
    const float x, const float y, const float z,
    const float heading, const int32 model, const int16 remap1,
    const int16 remap2, const uint8 highPriority,
    const uint8 chanceOfAlarm, const uint8 chanceOfLocked,
    const uint16 minDelay, const uint16 maxDelay,
    const uint8 level, const uint8 ignorePopulationLimit) {
    if (model != -1 &&
        static_cast<uint32>(model - 400) > 230)
        return -1;
    int32 index = -1;
    for (;;) {
        if (!CarGeneratorArray[index + 1].m_used)
            break;
        index++;
        if (index >= 499)
            return -1;
    }
    index++;
    CCarGenerator& gen = CarGeneratorArray[index];
    gen.nX = Fixed8(x);
    gen.nY = Fixed8(y);
    gen.nZ = Fixed8(z);
    float degrees = heading;
    while (degrees < 0.0f)
        degrees += 360.0f;
    while (degrees >= 360.0f)
        degrees -= 360.0f;
    float radians = degrees * 0.0174532924f;
    while (radians < 0.0f)
        radians += 6.2831855f;
    gen.VisibleModel = static_cast<int16>(model);
    gen.car_remap1 = static_cast<uint8>(remap1);
    gen.car_remap2 = static_cast<uint8>(remap2);
    gen.ChanceOfCarAlarm = chanceOfAlarm;
    gen.ChanceOfCarLocked = chanceOfLocked;
    gen.MinDelay = minDelay;
    gen.MaxDelay = maxDelay;
    gen.LatestCarID = -1;
    gen.bWaitUntilFarFromPlayer = 0;
    gen.bHighPriority = highPriority & 1;
    gen.bPlayerHasAlreadyOwnedCar = 0;
    gen.bIgnorePopulationLimit = ignorePopulationLimit & 1;
    gen.m_level = level;
    gen.GenerateCount = 0;
    gen.NextGen = CTimer::m_snTimeInMilliseconds + 1;
    gen.m_used = 1;
    NumOfCarGenerators++;
    gen.rot = TruncByte(radians * 40.743664f);
    return index;
}

// 0x690764.
void CTheCarGenerators::RemoveCarGenerators(uint8 level) {
    for (int32 i = 0; i < 500; i++) {
        if (CarGeneratorArray[i].m_level == level) {
            // One 16-bit store zeroes m_level and m_used.
            CarGeneratorArray[i].m_level = 0;
            CarGeneratorArray[i].m_used = 0;
            NumOfCarGenerators--;
        }
    }
}

// 0x690560.
void CTheCarGenerators::Process() {
    if (FindPlayerTrain(-1))
        return;
    if (CutsceneProcessing)
        return;
    // csinc quirk: only 3 -> 1 ever changes the counter.
    if (ProcessCounter + 1 == 4)
        ProcessCounter = 1;
    for (int32 i = ProcessCounter;; i += 4) {
        if (CarGeneratorArray[i].m_used)
            CarGeneratorArray[i].Process();
        if (i >= 496)
            break;
    }
    if (GenerateEvenIfPlayerIsCloseCounter)
        GenerateEvenIfPlayerIsCloseCounter--;
}

// 0x580004.
bool CTheCarGenerators::Save() {
    int32 count = 0;
    for (int32 i = 0; i < 500; i++) {
        if (!CarGeneratorArray[i].m_level &&
            CarGeneratorArray[i].m_used)
            count++;
    }
    SaveChunk(&count, 4);
    CGenericGameStorage::_SaveDataToWorkBuffer(&ProcessCounter, 1);
    CGenericGameStorage::_SaveDataToWorkBuffer(
        &GenerateEvenIfPlayerIsCloseCounter, 1);
    for (int32 i = 0; i < 500; i++) {
        if (!CarGeneratorArray[i].m_level &&
            CarGeneratorArray[i].m_used) {
            uint16 index = static_cast<uint16>(i);
            SaveChunk(&index, 2);
            SaveChunk(&CarGeneratorArray[i], 0x20);
        }
    }
    SaveChunk(&m_SpecialPlateHandler.m_nSpecialPlates, 4);
    for (int32 i = 0; i < 15; i++)
        SaveChunk(&m_SpecialPlateHandler.m_aSpecialPlates[i], 0x10);
    return true;
}

// 0x58016C.
bool CTheCarGenerators::Load() {
    Init();
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &NumOfCarGenerators, 4);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&ProcessCounter,
                                                 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &GenerateEvenIfPlayerIsCloseCounter, 1);
    if (NumOfCarGenerators >= 1) {
        int32 i = 0;
        for (;;) {
            uint16 index;
            CGenericGameStorage::_LoadDataFromWorkBuffer(&index, 2);
            if (index <= 499)
                CGenericGameStorage::_LoadDataFromWorkBuffer(
                    &CarGeneratorArray[index], 0x20);
            i++;
            if (!(NumOfCarGenerators >
                  static_cast<uint16>(i)))
                break;
        }
    }
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &m_SpecialPlateHandler.m_nSpecialPlates, 4);
    for (int32 i = 0; i < 15; i++)
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &m_SpecialPlateHandler.m_aSpecialPlates[i], 0x10);
    return true;
}
