// Host tests for CGangWarsSaveStructure (reversed, NOT verified
// on device). Construct/Extract call nothing external; they only
// touch CGangWars/CTheZones statics, which are already reversed
// (GangWars.cpp/Zones.cpp), so their definitions here are weak
// out-of-line stubs that yield to the real ones when linked.

#undef NDEBUG
#include "../source/game/Core/GangWarsSaveStructure.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

// Same minimal declaration as GangWarsSaveStructure.cpp (Zones.h
// cannot be included next to GangWars.h).
class CTheZones {
public:
    static CZone NavigationZoneArray[380];
    static CZoneInfo ZoneInfoArray[380];
    static uint16 TotalNumberOfNavigationZones;
    static uint16 TotalNumberOfZoneInfos;
};

// ---- weak stubs: already reversed elsewhere ----------------------
__attribute__((weak)) bool CGangWars::bGangWarsActive;
__attribute__((weak)) bool CGangWars::bTrainingMission;
__attribute__((weak)) int32 CGangWars::ZoneInfoForTraining;
__attribute__((weak)) int32 CGangWars::State;
__attribute__((weak)) uint32 CGangWars::TimeStarted;
__attribute__((weak)) float CGangWars::Provocation; // untouched check
__attribute__((weak)) CZoneInfo* CGangWars::pZoneInfoToFightOver;
__attribute__((weak)) CZone* CGangWars::pZoneToFightOver;
__attribute__((weak)) CVector CGangWars::CoorsOfPlayerAtStartOfWar;
__attribute__((weak)) int32 CGangWars::Gang1;
__attribute__((weak)) int32 CGangWars::Gang2;
__attribute__((weak)) int32 CGangWars::WarFerocity;
__attribute__((weak)) uint32 CGangWars::LastTimeInArea;
__attribute__((weak)) int32 CGangWars::State2;
__attribute__((weak)) float CGangWars::TimeTillNextAttack;
__attribute__((weak)) CVector CGangWars::PointOfAttack;
__attribute__((weak)) int32 CGangWars::FightTimer;
__attribute__((weak)) int32 CGangWars::RadarBlip;
__attribute__((weak)) bool CGangWars::bPlayerIsCloseby;
__attribute__((weak)) float CGangWars::TerritoryUnderControlPercentage;
__attribute__((weak)) float CGangWars::Difficulty;
__attribute__((weak)) bool CGangWars::bCanTriggerGangWarWhenOnAMission;
__attribute__((weak)) CZone CTheZones::NavigationZoneArray[380];
__attribute__((weak)) CZoneInfo CTheZones::ZoneInfoArray[380];
__attribute__((weak)) uint16 CTheZones::TotalNumberOfNavigationZones;
__attribute__((weak)) uint16 CTheZones::TotalNumberOfZoneInfos;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static uint8& byteAt(void* base, std::size_t off) {
    return at<uint8>(base, off);
}
static std::uintptr_t addr(const void* p) {
    return reinterpret_cast<std::uintptr_t>(p);
}

static void fillGlobals() {
    CGangWars::bGangWarsActive = true;
    CGangWars::State = 3;
    CGangWars::TimeStarted = 0xDEADBEEFu;
    CTheZones::TotalNumberOfZoneInfos = 10;
    CTheZones::TotalNumberOfNavigationZones = 12;
    CGangWars::pZoneInfoToFightOver = &CTheZones::ZoneInfoArray[3];
    CGangWars::pZoneToFightOver = &CTheZones::NavigationZoneArray[5];
    CGangWars::CoorsOfPlayerAtStartOfWar = CVector(1.5f, -2.5f, 3.5f);
    CGangWars::Gang1 = 7;
    CGangWars::Gang2 = 9;
    CGangWars::WarFerocity = 4;
    CGangWars::LastTimeInArea = 123456u;
    CGangWars::State2 = 2;
    CGangWars::TimeTillNextAttack = 42.25f;
    CGangWars::PointOfAttack = CVector(-10.0f, 20.0f, 30.0f);
    CGangWars::FightTimer = 987;
    CGangWars::RadarBlip = 55;
    CGangWars::bPlayerIsCloseby = false;
    CGangWars::TerritoryUnderControlPercentage = 66.5f;
    CGangWars::Difficulty = 1.75f;
    CGangWars::bCanTriggerGangWarWhenOnAMission = true;
    CGangWars::bTrainingMission = false;
    CGangWars::ZoneInfoForTraining = 8;
    CGangWars::Provocation = 9.5f;
}

int main() {
    CHECK(sizeof(CGangWarsSaveStructure) == 0x60);

    // ---- Construct: all 21 fields, padding untouched ----
    fillGlobals();
    CGangWarsSaveStructure save;
    std::memset(static_cast<void*>(&save), 0xEE, sizeof(save));
    save.Construct();
    CHECK(save.m_bGangWarsActive == true);
    CHECK(save.m_State == 3);
    CHECK(save.m_TimeStarted == 0xDEADBEEFu);
    CHECK(save.m_ZoneInfoToFightOver == 3);
    CHECK(save.m_ZoneToFightOver == 5);
    CHECK(save.m_CoorsOfPlayerAtStartOfWar.x == 1.5f);
    CHECK(save.m_CoorsOfPlayerAtStartOfWar.y == -2.5f);
    CHECK(save.m_CoorsOfPlayerAtStartOfWar.z == 3.5f);
    CHECK(save.m_Gang1 == 7);
    CHECK(save.m_Gang2 == 9);
    CHECK(save.m_WarFerocity == 4);
    CHECK(save.m_LastTimeInArea == 123456u);
    CHECK(save.m_State2 == 2);
    CHECK(save.m_TimeTillNextAttack == 42.25f);
    CHECK(save.m_PointOfAttack.x == -10.0f);
    CHECK(save.m_PointOfAttack.y == 20.0f);
    CHECK(save.m_PointOfAttack.z == 30.0f);
    CHECK(save.m_FightTimer == 987);
    CHECK(save.m_RadarBlip == 55);
    CHECK(save.m_bPlayerIsCloseby == false);
    CHECK(save.m_TerritoryUnderControlPercentage == 66.5f);
    CHECK(save.m_Difficulty == 1.75f);
    CHECK(save.m_CanTriggerGangWarWhenOnAMission == true);
    CHECK(save.m_bTrainingMission == false);
    CHECK(save.m_ZoneInfoForTraining == 8);
    // Padding 0x01..0x03, 0x4D..0x4F, 0x5A..0x5B keeps sentinel.
    for (std::size_t off : {0x01u, 0x02u, 0x03u, 0x4Du, 0x4Eu, 0x4Fu,
                            0x5Au, 0x5Bu})
        CHECK(byteAt(&save, off) == 0xEE);

    // Index search edges: last in-range, null, at/past the total,
    // zero total, and a misaligned (non-element) pointer all give
    // -1 except the in-range hit.
    CGangWars::pZoneInfoToFightOver = &CTheZones::ZoneInfoArray[9];
    CGangWars::pZoneToFightOver = &CTheZones::NavigationZoneArray[11];
    save.Construct();
    CHECK(save.m_ZoneInfoToFightOver == 9);
    CHECK(save.m_ZoneToFightOver == 11);
    CGangWars::pZoneInfoToFightOver = nullptr;
    CGangWars::pZoneToFightOver = nullptr;
    save.Construct();
    CHECK(save.m_ZoneInfoToFightOver == -1);
    CHECK(save.m_ZoneToFightOver == -1);
    CGangWars::pZoneInfoToFightOver = &CTheZones::ZoneInfoArray[10];
    CGangWars::pZoneToFightOver = &CTheZones::NavigationZoneArray[12];
    save.Construct();
    CHECK(save.m_ZoneInfoToFightOver == -1);
    CHECK(save.m_ZoneToFightOver == -1);
    CTheZones::TotalNumberOfZoneInfos = 0;
    CTheZones::TotalNumberOfNavigationZones = 0;
    CGangWars::pZoneInfoToFightOver = &CTheZones::ZoneInfoArray[0];
    CGangWars::pZoneToFightOver = &CTheZones::NavigationZoneArray[0];
    save.Construct();
    CHECK(save.m_ZoneInfoToFightOver == -1);
    CHECK(save.m_ZoneToFightOver == -1);
    fillGlobals();
    CGangWars::pZoneInfoToFightOver = reinterpret_cast<CZoneInfo*>(
        reinterpret_cast<uint8*>(&CTheZones::ZoneInfoArray[2]) + 1);
    CGangWars::pZoneToFightOver = reinterpret_cast<CZone*>(
        reinterpret_cast<uint8*>(&CTheZones::NavigationZoneArray[2]) + 8);
    save.Construct();
    CHECK(save.m_ZoneInfoToFightOver == -1);
    CHECK(save.m_ZoneToFightOver == -1);

    // Raw byte/word copies: an out-of-range bool byte and a NaN
    // payload survive Construct bit-for-bit (ldrb/strb, ldr/str).
    fillGlobals();
    byteAt(&CGangWars::bGangWarsActive, 0) = 0xA5;
    at<uint32>(&CGangWars::TerritoryUnderControlPercentage, 0) =
        0x7FC00001u;
    save.Construct();
    CHECK(byteAt(&save, 0x00) == 0xA5);
    CHECK(at<uint32>(&save, 0x50) == 0x7FC00001u);

    // ---- Extract: all 21 fields back, Provocation untouched ----
    fillGlobals();
    save.Construct();
    save.m_State = 6;
    save.m_ZoneInfoToFightOver = 2;
    save.m_ZoneToFightOver = 7;
    save.m_Gang1 = 1;
    save.m_ZoneInfoForTraining = -4;
    CGangWars::bGangWarsActive = false;
    CGangWars::State = 0;
    CGangWars::TimeStarted = 0;
    CGangWars::pZoneInfoToFightOver = nullptr;
    CGangWars::pZoneToFightOver = nullptr;
    CGangWars::CoorsOfPlayerAtStartOfWar = CVector(0, 0, 0);
    CGangWars::Gang1 = 0;
    CGangWars::Gang2 = 0;
    CGangWars::WarFerocity = 0;
    CGangWars::LastTimeInArea = 0;
    CGangWars::State2 = 0;
    CGangWars::TimeTillNextAttack = 0;
    CGangWars::PointOfAttack = CVector(0, 0, 0);
    CGangWars::FightTimer = 0;
    CGangWars::RadarBlip = 0;
    CGangWars::bPlayerIsCloseby = true;
    CGangWars::TerritoryUnderControlPercentage = 0;
    CGangWars::Difficulty = 0;
    CGangWars::bCanTriggerGangWarWhenOnAMission = false;
    CGangWars::bTrainingMission = true;
    CGangWars::ZoneInfoForTraining = 0;
    save.Extract();
    CHECK(CGangWars::bGangWarsActive == true);
    CHECK(CGangWars::State == 6);
    CHECK(CGangWars::TimeStarted == 0xDEADBEEFu);
    CHECK(CGangWars::pZoneInfoToFightOver ==
          &CTheZones::ZoneInfoArray[2]);
    CHECK(CGangWars::pZoneToFightOver ==
          &CTheZones::NavigationZoneArray[7]);
    CHECK(CGangWars::CoorsOfPlayerAtStartOfWar.x == 1.5f);
    CHECK(CGangWars::CoorsOfPlayerAtStartOfWar.z == 3.5f);
    CHECK(CGangWars::Gang1 == 1);
    CHECK(CGangWars::Gang2 == 9);
    CHECK(CGangWars::WarFerocity == 4);
    CHECK(CGangWars::LastTimeInArea == 123456u);
    CHECK(CGangWars::State2 == 2);
    CHECK(CGangWars::TimeTillNextAttack == 42.25f);
    CHECK(CGangWars::PointOfAttack.y == 20.0f);
    CHECK(CGangWars::FightTimer == 987);
    CHECK(CGangWars::RadarBlip == 55);
    CHECK(CGangWars::bPlayerIsCloseby == false);
    CHECK(CGangWars::TerritoryUnderControlPercentage == 66.5f);
    CHECK(CGangWars::Difficulty == 1.75f);
    CHECK(CGangWars::bCanTriggerGangWarWhenOnAMission == true);
    CHECK(CGangWars::bTrainingMission == false);
    CHECK(CGangWars::ZoneInfoForTraining == -4);
    CHECK(CGangWars::Provocation == 9.5f);

    // -1 -> nullptr; every other index is unchecked (quirk):
    // negative and past-the-end indices become raw &array[index]
    // (compared as addresses only, never dereferenced).
    save.m_ZoneInfoToFightOver = -1;
    save.m_ZoneToFightOver = -1;
    save.Extract();
    CHECK(CGangWars::pZoneInfoToFightOver == nullptr);
    CHECK(CGangWars::pZoneToFightOver == nullptr);
    save.m_ZoneInfoToFightOver = -2;
    save.m_ZoneToFightOver = -3;
    save.Extract();
    CHECK(addr(CGangWars::pZoneInfoToFightOver) ==
          addr(&CTheZones::ZoneInfoArray[0]) - 2 * 0x11);
    CHECK(addr(CGangWars::pZoneToFightOver) ==
          addr(&CTheZones::NavigationZoneArray[0]) - 3 * 0x20);
    save.m_ZoneInfoToFightOver = 400;
    save.m_ZoneToFightOver = 999;
    save.Extract();
    CHECK(addr(CGangWars::pZoneInfoToFightOver) ==
          addr(&CTheZones::ZoneInfoArray[0]) + 400 * 0x11);
    CHECK(addr(CGangWars::pZoneToFightOver) ==
          addr(&CTheZones::NavigationZoneArray[0]) + 999 * 0x20);

    // Raw copies the other way too.
    byteAt(&save, 0x59) = 0xA5; // m_bTrainingMission storage
    at<uint32>(&save, 0x34) = 0xFFC00002u; // negative NaN payload
    save.Extract();
    CHECK(byteAt(&CGangWars::bTrainingMission, 0) == 0xA5);
    CHECK(at<uint32>(&CGangWars::TimeTillNextAttack, 0) == 0xFFC00002u);

    // Round trip Construct -> Extract preserves the globals.
    fillGlobals();
    save.Construct();
    CGangWars::State = 0;
    CGangWars::pZoneInfoToFightOver = nullptr;
    CGangWars::pZoneToFightOver = nullptr;
    CGangWars::ZoneInfoForTraining = 0;
    save.Extract();
    CHECK(CGangWars::State == 3);
    CHECK(CGangWars::pZoneInfoToFightOver ==
          &CTheZones::ZoneInfoArray[3]);
    CHECK(CGangWars::pZoneToFightOver ==
          &CTheZones::NavigationZoneArray[5]);
    CHECK(CGangWars::ZoneInfoForTraining == 8);

    if (failures == 0)
        std::printf("test_gang_wars_save_structure: OK\n");
    return failures ? 1 : 0;
}
