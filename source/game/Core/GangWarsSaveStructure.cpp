#include "GangWarsSaveStructure.h"

// Both bodies are straight copies between this structure and the
// CGangWars statics in the order TERAMATI in the disassembly; no
// external calls. Bool/float fields are raw byte/word copies in the
// original (ldrb/strb, ldr/str w), so plain assignments here
// preserve the stored bytes, including padding left untouched by
// Construct. The CVector fields are copied z first, then x/y as one
// 64-bit word (TERAMATI store order in both bodies).

// CTheZones is declared minimally here (Zones.h cannot be included
// next to GangWars.h: both define CZone/CZoneInfo). The arrays are
// arrays, not pointers: Construct subtracts the GOT-loaded symbol
// address itself and Extract adds index*stride to it (TERAMATI);
// Zones.h agrees ([380] each, 0xC19010 / 0xC1BFFC).
class CTheZones {
public:
    static CZone NavigationZoneArray[380];       // 0xC19010
    static CZoneInfo ZoneInfoArray[380];         // 0xC1BFFC
    static uint16 TotalNumberOfNavigationZones;  // 0xC1BF90
    static uint16 TotalNumberOfZoneInfos;        // 0xC1D938
};

namespace {
// Original: byte-difference countdown (diff -= stride per step,
// found when it hits 0), which only matches an exact element
// address; equivalent to this pointer comparison for every input.
template <typename T>
int32 IndexOf(const T* array, const T* element, uint16 count) {
    if (!element)
        return -1;
    for (int32 i = 0; i < count; i++) {
        if (&array[i] == element)
            return i;
    }
    return -1;
}
} // namespace

// 0x576E68. (One load, of TerritoryUnderControlPercentage, sits in
// an out-of-line fragment at 0x5837F0 that branches back here;
// TERAMATI, no semantic difference.)
void CGangWarsSaveStructure::Construct() {
    m_bGangWarsActive = CGangWars::bGangWarsActive;
    m_State = CGangWars::State;
    m_TimeStarted = CGangWars::TimeStarted;
    m_ZoneInfoToFightOver = IndexOf(CTheZones::ZoneInfoArray,
                                    CGangWars::pZoneInfoToFightOver,
                                    CTheZones::TotalNumberOfZoneInfos);
    m_ZoneToFightOver = IndexOf(CTheZones::NavigationZoneArray,
                                CGangWars::pZoneToFightOver,
                                CTheZones::TotalNumberOfNavigationZones);
    m_CoorsOfPlayerAtStartOfWar.z = CGangWars::CoorsOfPlayerAtStartOfWar.z;
    m_CoorsOfPlayerAtStartOfWar.x = CGangWars::CoorsOfPlayerAtStartOfWar.x;
    m_CoorsOfPlayerAtStartOfWar.y = CGangWars::CoorsOfPlayerAtStartOfWar.y;
    m_Gang1 = CGangWars::Gang1;
    m_Gang2 = CGangWars::Gang2;
    m_WarFerocity = CGangWars::WarFerocity;
    m_LastTimeInArea = CGangWars::LastTimeInArea;
    m_State2 = CGangWars::State2;
    m_TimeTillNextAttack = CGangWars::TimeTillNextAttack;
    m_PointOfAttack.z = CGangWars::PointOfAttack.z;
    m_PointOfAttack.x = CGangWars::PointOfAttack.x;
    m_PointOfAttack.y = CGangWars::PointOfAttack.y;
    m_FightTimer = CGangWars::FightTimer;
    m_RadarBlip = CGangWars::RadarBlip;
    m_bPlayerIsCloseby = CGangWars::bPlayerIsCloseby;
    m_TerritoryUnderControlPercentage =
        CGangWars::TerritoryUnderControlPercentage;
    m_Difficulty = CGangWars::Difficulty;
    m_CanTriggerGangWarWhenOnAMission =
        CGangWars::bCanTriggerGangWarWhenOnAMission;
    m_bTrainingMission = CGangWars::bTrainingMission;
    m_ZoneInfoForTraining = CGangWars::ZoneInfoForTraining;
}

// 0x577054.
void CGangWarsSaveStructure::Extract() {
    CGangWars::bGangWarsActive = m_bGangWarsActive;
    CGangWars::State = m_State;
    CGangWars::TimeStarted = m_TimeStarted;
    // Quirk TERAMATI: -1 is the only special case (cmn/csel); any
    // other index, negative or past the end, is used unchecked.
    CGangWars::pZoneInfoToFightOver =
        m_ZoneInfoToFightOver == -1
            ? nullptr
            : CTheZones::ZoneInfoArray + m_ZoneInfoToFightOver;
    CGangWars::pZoneToFightOver =
        m_ZoneToFightOver == -1
            ? nullptr
            : CTheZones::NavigationZoneArray + m_ZoneToFightOver;
    CGangWars::CoorsOfPlayerAtStartOfWar.z = m_CoorsOfPlayerAtStartOfWar.z;
    CGangWars::CoorsOfPlayerAtStartOfWar.x = m_CoorsOfPlayerAtStartOfWar.x;
    CGangWars::CoorsOfPlayerAtStartOfWar.y = m_CoorsOfPlayerAtStartOfWar.y;
    CGangWars::Gang1 = m_Gang1;
    CGangWars::Gang2 = m_Gang2;
    CGangWars::WarFerocity = m_WarFerocity;
    CGangWars::LastTimeInArea = m_LastTimeInArea;
    CGangWars::State2 = m_State2;
    CGangWars::TimeTillNextAttack = m_TimeTillNextAttack;
    CGangWars::PointOfAttack.z = m_PointOfAttack.z;
    CGangWars::PointOfAttack.x = m_PointOfAttack.x;
    CGangWars::PointOfAttack.y = m_PointOfAttack.y;
    CGangWars::FightTimer = m_FightTimer;
    CGangWars::RadarBlip = m_RadarBlip;
    CGangWars::bPlayerIsCloseby = m_bPlayerIsCloseby;
    CGangWars::TerritoryUnderControlPercentage =
        m_TerritoryUnderControlPercentage;
    CGangWars::Difficulty = m_Difficulty;
    CGangWars::bCanTriggerGangWarWhenOnAMission =
        m_CanTriggerGangWarWhenOnAMission;
    CGangWars::bTrainingMission = m_bTrainingMission;
    CGangWars::ZoneInfoForTraining = m_ZoneInfoForTraining;
}
