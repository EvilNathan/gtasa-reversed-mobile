#include "Wanted.h"

#include <cmath>
#include <cstddef>
#include <cstring>

// CWanted — reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...), 0x504D58..0x506E28. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI. Quirks are kept as-is.
//
// External classes are declared minimally below with their original
// mangled names (asm labels); raw offsets are TERAMATI from the
// disassembly. Dedupe against the real headers when integrating.

// ---- externals (mangled name = asm label) ----
extern uint32 ext_TimeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// 0xBDC558, reversed in Timer.cpp
extern uint8 ext_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
// 0x9768E0, reversed in Cheat.cpp; index 0x49 gates wanted changes
extern uint16 ext_DarkelStatus asm("_ZN7CDarkel6StatusE");  // 0x981280
extern uint16 ext_WeatherRegion
    asm("_ZN8CWeather13WeatherRegionE");  // 0xD216F6, ldrh TERAMATI
// (Streaming.cpp declares it int32; width here follows the ldrh.)
extern int32 ext_CurrArea asm("_ZN5CGame8currAreaE");  // 0xBC2418
extern void* ext_PedPool asm("_ZN6CPools11ms_pPedPoolE");  // 0xBC3BB8
extern void* ext_VehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");  // 0xBC3BC0

void ext_SetNewRecordStat(uint16 stat, float value)
    asm("_ZN6CStats16SetNewRecordStatEtf");  // 0x4FB4F0, Stats.cpp
void ext_SetStatValue(uint16 stat, float value)
    asm("_ZN6CStats12SetStatValueEtf");  // 0x4FAA40, Stats.cpp
void ext_IncrementStat(uint16 stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");  // 0x4FAED0, Stats.cpp
bool ext_GangWarFightingGoingOn()
    asm("_ZN9CGangWars22GangWarFightingGoingOnEv");  // GangWars.cpp
void ext_SetWantedForForbiddenTerritories(bool a)
    asm("_ZN10CGameLogic43SetPlayerWantedLevelForForbiddenTerritoriesEb");
// 0x3CE724
CPed* ext_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
CVector ext_FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");
void* ext_FindPlayerVehicle(int32 player, bool a)
    asm("_Z17FindPlayerVehicleib");
CWanted* ext_FindPlayerWanted(int32 player)
    asm("_Z16FindPlayerWantedi");
bool ext_PedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
// 0x59AFC8, reversed in Ped.cpp
bool ext_IsLawEnforcementVehicle(const void* vehicle)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");  // Vehicle.cpp

template <typename T>
static T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// Position the way the original inlines GetPosition(): matrix
// translation at +0x30 when m_pMat (+0x18) is set, else the
// transform translation at +0x08 (TERAMATI at every use below).
static CVector posOf(const void* entity) {
    const void* mat = field<void*>(
        const_cast<void*>(entity), 0x18);
    const uint8* p = mat ? static_cast<const uint8*>(mat) + 0x30
                         : static_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(p);
}

// Squared distance with the original fmadd order:
// dy*dy, then fma(dx,dx,dy2), then fma(dz,dz,that) (TERAMATI).
static float distSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::fma(dz, dz, std::fma(dx, dx, dy * dy));
}

// Level tables (TERAMATI .rodata 0x7528E0 / 0x752900). Note the
// maximum table tops out at 6900 while InitialiseStaticVariables
// sets nMaximumWantedLevel to 9200 (quirk kept).
static const int32 kMaxWantedTable[7] = {0, 115, 365, 875, 1800, 3500, 6900};
static const int32 kSetWantedTable[7] = {0, 70, 200, 570, 1220, 2420, 4620};

eWantedLevel CWanted::MaximumWantedLevel = WANTED_LEVEL6;  // 0x88699C
int32 CWanted::nMaximumWantedLevel = 9200;                 // 0x8869A0
bool CWanted::bUseNewsHeliInAdditionToPolice = false;      // 0xBDC730

// 0x504D58. Keeps m_PoliceBackOff/m_PoliceBackOffGarage (flags
// byte &= 0xC0) and does not touch current_chase_time(_counter)
// or the scanner entity (TERAMATI).
void CWanted::Initialise() {
    m_nWantedLevel = 0;
    m_nWantedLevelBeforeParole = 0;
    m_LastTimeWantedDecreased = 0;
    m_LastTimeWantedLevelChanged = 0;
    m_TimeOfParole = 0;
    m_fMultiplier = 1.0f;
    m_nCopsInPursuit = 0;
    m_nMaxCopsInPursuit = 0;
    m_nMaxCopCarsInPursuit = 0;
    m_nCopsBeatingSuspect = 0;
    m_nChanceOnRoadBlock = 0;
    m_EverybodyBackOff = 0;
    m_swatRequired = 0;
    m_fbiRequired = 0;
    m_armyRequired = 0;
    m_bTimeCounting = 0;
    m_WantedLevel = WANTED_CLEAN;
    m_WantedLevelBeforeParole = WANTED_CLEAN;
    std::memset(m_pCopsInPursuit, 0, sizeof(m_pCopsInPursuit));
    ClearQdCrimes();
    m_bStoredPoliceBackOff = false;
}

// 0x504DF0. Only CrimeType is cleared; the rest of each slot
// keeps its old values (TERAMATI).
void CWanted::ClearQdCrimes() {
    for (auto& crime : CrimesBeingQd)
        crime.CrimeType = CRIME_NONE;
}

// 0x504E34.
void CWanted::InitialiseStaticVariables() {
    MaximumWantedLevel = WANTED_LEVEL6;
    nMaximumWantedLevel = 9200;
    bUseNewsHeliInAdditionToPolice = false;
}

// 0x504E64. Byte-identical body to Initialise (TERAMATI).
void CWanted::Reset() { Initialise(); }

// 0x504EFC. Empty in the target (TERAMATI).
void CWanted::ResetPolicePursuit() {}

// 0x505720; the same loop is inlined in Update.
void CWanted::UpdateCrimesQ() {
    for (auto& crime : CrimesBeingQd) {
        if (crime.CrimeType == CRIME_NONE)
            continue;
        if (ext_TimeMs > crime.TimeOfQing + 500u &&
            !crime.bAlreadyReported) {
            ReportCrimeNow(crime.CrimeType, crime.Coors,
                           crime.bPoliceDontReallyCare);
            crime.bAlreadyReported = true;
        }
        if (ext_TimeMs > crime.TimeOfQing + 10000u)
            crime.CrimeType = CRIME_NONE;
    }
}

// 0x504F00.
void CWanted::Update() {
    if (m_WantedLevel >= WANTED_LEVEL5) {
        if (!m_bTimeCounting) {
            current_chase_time = 0;
            m_bTimeCounting = 1;
            current_chase_time_counter = ext_TimeMs;
        }
        if (ext_TimeMs - current_chase_time_counter >= 1001u) {
            ++current_chase_time;
            current_chase_time_counter = ext_TimeMs;
        }
    } else if (m_bTimeCounting) {
        const float chase =
            static_cast<float>(current_chase_time);
        ext_SetNewRecordStat(51, chase);
        ext_SetStatValue(52, chase);
        m_bTimeCounting = 0;
    }

    if (ext_TimeMs > m_TimeOfParole + 20000u) {
        m_nWantedLevelBeforeParole = 0;
        m_WantedLevelBeforeParole = WANTED_CLEAN;
    }

    // The crime queue and pursuit list are only processed on
    // frames where the decrease timer has elapsed (TERAMATI).
    if (ext_TimeMs - m_LastTimeWantedDecreased >= 1001u) {
        const uint16 region = ext_WeatherRegion;
        bool noDecrease = false;
        if (m_WantedLevel >= WANTED_LEVEL2) {
            if ((region | 4) != 4 || ext_CurrArea != 0)
                noDecrease = true;
        }
        if (!noDecrease && ext_FindPlayerVehicle(-1, false)) {
            // FindPlayerVehicle is re-called for every check in
            // the original (TERAMATI); vehicle +0x738 values 3
            // and 4 also block the decrease (meaning BELUM
            // TERBUKTI).
            if (ext_IsLawEnforcementVehicle(
                    ext_FindPlayerVehicle(-1, false)) ||
                field<int32>(ext_FindPlayerVehicle(-1, false),
                             0x738) == 4 ||
                field<int32>(ext_FindPlayerVehicle(-1, false),
                             0x738) == 3)
                noDecrease = true;
        }
        if (noDecrease) {
            m_LastTimeWantedDecreased = ext_TimeMs;
        } else if (WorkOutPolicePresence(ext_FindPlayerCoors(-1),
                                         18.0f) == 0) {
            const int32 drop = (region | 4) == 4 ? 2 : 1;
            int32 level = m_nWantedLevel - drop;
            if (level < 0)
                level = 0;
            m_LastTimeWantedDecreased = ext_TimeMs;
            m_nWantedLevel = level;
            UpdateWantedLevel();
            ext_SetWantedForForbiddenTerritories(true);
        }
        // Police nearby: m_LastTimeWantedDecreased is left
        // untouched, so the check retries next frame (TERAMATI).

        UpdateCrimesQ();

        int32 count = 0;
        for (CCopPed* cop : m_pCopsInPursuit)
            if (cop)
                ++count;
        if (count != m_nCopsInPursuit)
            m_nCopsInPursuit = static_cast<uint8>(count);
        // Compact gaps out of the pursuit list (stable).
        int32 out = 0;
        for (int32 i = 0; i < 10; ++i)
            if (m_pCopsInPursuit[i])
                m_pCopsInPursuit[out++] = m_pCopsInPursuit[i];
        for (; out < 10; ++out)
            m_pCopsInPursuit[out] = nullptr;
    }

    const bool backOff = PoliceBackOff();
    if (m_bStoredPoliceBackOff != backOff) {
        UpdateWantedLevel();
        m_bStoredPoliceBackOff = PoliceBackOff();
    }
}

// 0x50535C. `this` is unused in the original (TERAMATI).
int32 CWanted::WorkOutPolicePresence(CVector pos, float radius) {
    int32 count = 0;
    // Ped pool: objects +0x00, flag bytes +0x08 (sign bit = free
    // slot), size +0x10, stride 0x9C8 (TERAMATI).
    void* pool = ext_PedPool;
    uint8* objects = field<uint8*>(pool, 0x0);
    const int8* flags = field<const int8*>(pool, 0x8);
    for (int32 i = field<int32>(pool, 0x10) - 1; i >= 0; --i) {
        if (flags[i] < 0)
            continue;
        uint8* ped = objects + i * 0x9C8;
        // Ped type at +0x720 must be 6 (cop, INFERENSI name).
        if (field<int32>(ped, 0x720) != 6)
            continue;
        if (!ext_PedIsAlive(ped))
            continue;
        if (std::sqrt(distSq(pos, posOf(ped))) < radius)
            ++count;
    }
    // Vehicle pool: same head layout, stride 0xC68.
    pool = ext_VehiclePool;
    objects = field<uint8*>(pool, 0x0);
    flags = field<const int8*>(pool, 0x8);
    for (int32 i = field<int32>(pool, 0x10) - 1; i >= 0; --i) {
        if (flags[i] < 0)
            continue;
        uint8* vehicle = objects + i * 0xC68;
        // Law-enforcement flag byte +0x568 bit 0, or model index
        // +0x32 == 497 (TERAMATI; model meaning BELUM TERBUKTI).
        if (!(field<uint8>(vehicle, 0x568) & 1) &&
            field<uint16>(vehicle, 0x32) != 497)
            continue;
        if (vehicle == ext_FindPlayerVehicle(-1, false))
            continue;
        if ((field<uint8>(vehicle, 0x5A) & 0xF0) == 0x20)
            continue;
        if (std::sqrt(distSq(pos, posOf(vehicle))) < radius)
            ++count;
    }
    return count;
}

// 0x50556C.
void CWanted::UpdateWantedLevel() {
    if (m_nWantedLevel > nMaximumWantedLevel)
        m_nWantedLevel = nMaximumWantedLevel;
    const eWantedLevel oldLevel = m_WantedLevel;
    eWantedLevel level;
    uint16 chance;
    uint8 maxCops;
    uint8 maxCars;
    // Thresholds/maxima TERAMATI; stat 131 is incremented by the
    // signed level delta (even when zero or negative) for every
    // non-clean level, stat 132 by 1 when dropping from level 1
    // to clean (TERAMATI).
    if (m_nWantedLevel >= 4600) {
        level = WANTED_LEVEL6; chance = 30; maxCops = 10; maxCars = 3;
    } else if (m_nWantedLevel >= 2400) {
        level = WANTED_LEVEL5; chance = 24; maxCops = 8; maxCars = 3;
    } else if (m_nWantedLevel >= 1200) {
        level = WANTED_LEVEL4; chance = 18; maxCops = 6; maxCars = 2;
    } else if (m_nWantedLevel >= 550) {
        level = WANTED_LEVEL3; chance = 12; maxCops = 4; maxCars = 2;
    } else if (m_nWantedLevel >= 180) {
        level = WANTED_LEVEL2; chance = 0; maxCops = 3; maxCars = 2;
    } else if (m_nWantedLevel >= 50) {
        level = WANTED_LEVEL1; chance = 0; maxCops = 1; maxCars = 1;
    } else {
        level = WANTED_CLEAN; chance = 0; maxCops = 0; maxCars = 0;
        if (oldLevel == WANTED_LEVEL1)
            ext_IncrementStat(132, 1.0f);
    }
    if (level != WANTED_CLEAN)
        ext_IncrementStat(131, static_cast<float>(level - oldLevel));
    m_WantedLevel = level;
    m_nMaxCopCarsInPursuit = maxCars;
    m_nMaxCopsInPursuit = maxCops;
    m_nChanceOnRoadBlock = chance;
    if (oldLevel != level)
        m_LastTimeWantedLevelChanged = ext_TimeMs;
    if (PoliceBackOff()) {
        m_nMaxCopsInPursuit = 0;
        m_nMaxCopCarsInPursuit = 0;
        m_nChanceOnRoadBlock = 0;
    }
}

// 0x5057CC.
void CWanted::RegisterCrime(eCrimeType type, const CVector& pos,
                            unsigned long long crimeId,
                            bool policeDontReallyCare) {
    AddCrimeToQ(type, crimeId, pos, false, policeDontReallyCare);
}

// 0x5057E4. Returns true only when the same crime is already
// queued AND already reported (TERAMATI).
bool CWanted::AddCrimeToQ(eCrimeType type, unsigned long long crimeId,
                          const CVector& pos, bool alreadyReported,
                          bool policeDontReallyCare) {
    for (auto& crime : CrimesBeingQd) {
        if (crime.CrimeType == type && crime.CrimeID == crimeId) {
            if (crime.bAlreadyReported)
                return true;
            if (alreadyReported)
                crime.bAlreadyReported = true;
            return false;
        }
    }
    for (auto& crime : CrimesBeingQd) {
        if (crime.CrimeType == CRIME_NONE) {
            crime.CrimeType = type;
            crime.CrimeID = crimeId;
            crime.Coors = pos;
            crime.TimeOfQing = ext_TimeMs;
            crime.bAlreadyReported = alreadyReported;
            crime.bPoliceDontReallyCare = policeDontReallyCare;
            return false;
        }
    }
    return false;  // queue full: crime dropped (TERAMATI)
}

// 0x505B90.
void CWanted::RegisterCrime_Immediately(eCrimeType type,
                                        const CVector& pos,
                                        unsigned long long crimeId,
                                        bool policeDontReallyCare) {
    if (!AddCrimeToQ(type, crimeId, pos, true, policeDontReallyCare))
        ReportCrimeNow(type, pos, policeDontReallyCare);
}

// 0x505BF8.
void CWanted::ReportCrimeNow(eCrimeType type, const CVector& pos,
                             bool policeDontReallyCare) {
    if (ext_CheatsActive[0x49])
        return;
    const eWantedLevel oldLevel = m_WantedLevel;
    float multiplier = m_fMultiplier;
    if (ext_DarkelStatus == 1)
        multiplier *= 0.3f;
    // GangWarFightingGoingOn is called twice in the original
    // (TERAMATI); a negative multiplier also zeroes the gain.
    if (ext_GangWarFightingGoingOn() || multiplier < 0.0f)
        multiplier = 0.0f;
    const bool gangWar = ext_GangWarFightingGoingOn();
    if (type >= CRIME_HIT_PED && type <= CRIME_TARGET_COP) {
        // Crime values .rodata 0x752880, indexed by type - 2.
        static const float kCrimeValues[21] = {
            5.0f, 45.0f, 30.0f, 80.0f, 15.0f, 10.0f, 5.0f,
            5.0f, 18.0f, 80.0f, 400.0f, 20.0f, 80.0f, 20.0f,
            400.0f, 25.0f, 35.0f, 100.0f, 70.0f, 2.0f, 2.0f,
        };
        float factor =
            policeDontReallyCare ? multiplier * 0.333f : multiplier;
        if (gangWar)
            factor = 0.0f;
        m_nWantedLevel = static_cast<int32>(std::fma(
            factor, kCrimeValues[type - 2],
            static_cast<float>(m_nWantedLevel)));
    }
    if (m_nWantedLevel < m_nWantedLevelBeforeParole)
        m_nWantedLevel = m_nWantedLevelBeforeParole;
    UpdateWantedLevel();
    if (m_WantedLevel > oldLevel)
        m_PoliceScannerAudioEntity.AddAudioEvent(164, type, pos);
}

// 0x505D2C. A negative level clears the queue and updates, but
// stores nothing (unsigned range check, TERAMATI quirk).
void CWanted::SetWantedLevel(int32 level) {
    if (ext_CheatsActive[0x49])
        return;
    ClearQdCrimes();
    const int32 capped =
        MaximumWantedLevel < level ? MaximumWantedLevel : level;
    if (static_cast<uint32>(capped) <= 6)
        m_nWantedLevel = kSetWantedTable[capped];
    UpdateWantedLevel();
}

// 0x505DB0. Raises the maximum first when needed; with the
// never-wanted cheat active it only updates (TERAMATI).
void CWanted::CheatWantedLevel(int32 level) {
    if (MaximumWantedLevel < level &&
        static_cast<uint32>(level) <= 6) {
        MaximumWantedLevel = static_cast<eWantedLevel>(level);
        nMaximumWantedLevel = kMaxWantedTable[level];
    }
    if (ext_CheatsActive[0x49])
        UpdateWantedLevel();
    else
        SetWantedLevel(level);
}

// 0x505E84 (static; no `this` in the original).
void CWanted::SetMaximumWantedLevel(int32 level) {
    if (static_cast<uint32>(level) <= 6) {
        MaximumWantedLevel = static_cast<eWantedLevel>(level);
        nMaximumWantedLevel = kMaxWantedTable[level];
    }
}

// 0x505EB4.
void CWanted::SetWantedLevelNoDrop(int32 level) {
    if (m_WantedLevel < m_WantedLevelBeforeParole &&
        !ext_CheatsActive[0x49])
        SetWantedLevel(m_WantedLevelBeforeParole);
    if (m_WantedLevel < level && !ext_CheatsActive[0x49])
        SetWantedLevel(level);
}

// 0x506000. The parole values are read from FindPlayerWanted(-1),
// not from `this` (TERAMATI quirk), and UpdateWantedLevel is not
// called.
void CWanted::ClearWantedLevelAndGoOnParole() {
    ext_IncrementStat(132,
                      static_cast<float>(
                          static_cast<uint32>(m_WantedLevel)));
    m_nWantedLevelBeforeParole =
        ext_FindPlayerWanted(-1)->m_nWantedLevel;
    m_WantedLevelBeforeParole =
        ext_FindPlayerWanted(-1)->m_WantedLevel;
    m_WantedLevel = WANTED_CLEAN;
    m_nWantedLevel = 0;
    m_TimeOfParole = ext_TimeMs;
}

// 0x506060..0x5060D0. The required checks test exact level
// equality, not >= (TERAMATI quirk).
bool CWanted::AreMiamiViceRequired() {
    return m_WantedLevel > WANTED_LEVEL2;
}
bool CWanted::AreSwatRequired() {
    return m_WantedLevel == WANTED_LEVEL4 || m_swatRequired;
}
bool CWanted::AreFbiRequired() {
    return m_WantedLevel == WANTED_LEVEL5 || m_fbiRequired;
}
bool CWanted::AreArmyRequired() {
    return m_WantedLevel == WANTED_LEVEL6 || m_armyRequired;
}

// 0x5060D0. Table .rodata 0x75291C for levels 3..6.
int32 CWanted::NumOfHelisRequired() {
    static const int32 kHelis[4] = {1, 2, 2, 2};
    if (PoliceBackOff())
        return 0;
    const int32 index = m_WantedLevel - WANTED_LEVEL3;
    if (static_cast<uint32>(index) > 3)
        return 0;
    return kHelis[index];
}

// 0x506104 (const). Works on a copy of the pursuit list.
bool CWanted::CanCopJoinPursuit(CCopPed* cop) const {
    if (PoliceBackOff())
        return false;
    if (m_nMaxCopsInPursuit == 0)
        return false;
    CCopPed* cops[10];
    std::memcpy(cops, m_pCopsInPursuit, sizeof(cops));
    uint8 numCops = m_nCopsInPursuit;
    return CanCopJoinPursuit(cop, m_nMaxCopsInPursuit, cops, numCops);
}

// 0x5062A0 (static; no `this` in the original). Displaces cops
// from the given list until there is room; mutates the list and
// count (TERAMATI).
bool CWanted::CanCopJoinPursuit(CCopPed* cop, const uint8 maxCops,
                                CCopPed** cops, uint8& numCops) {
    if (maxCops == 0)
        return false;
    while (numCops >= maxCops) {
        CCopPed* displaced = ComputePursuitCopToDisplace(cop, cops);
        if (!displaced)
            return false;
        RemovePursuitCop(displaced, cops, numCops);
    }
    return true;
}

// 0x506418 (static). Returns the first dead cop in the list, else
// the alive cop farthest from the player whose squared distance
// beats both 1.0 and the joining cop's, else nullptr (TERAMATI).
CCopPed* CWanted::ComputePursuitCopToDisplace(CCopPed* cop,
                                              CCopPed** cops) {
    float best = 1.0f;
    if (cop) {
        const float dist =
            distSq(posOf(ext_FindPlayerPed(-1)), posOf(cop));
        best = std::fmax(dist, best);
    }
    CCopPed* result = nullptr;
    for (int32 i = 0; i < 10; ++i) {
        CCopPed* candidate = cops[i];
        if (!candidate)
            continue;
        if (!ext_PedIsAlive(candidate))
            return candidate;
        const float dist = distSq(posOf(ext_FindPlayerPed(-1)),
                                  posOf(candidate));
        if (dist > best) {
            best = dist;
            result = candidate;
        }
    }
    return result;
}

// 0x50654C (static). First match only; count wraps as uint8.
void CWanted::RemovePursuitCop(CCopPed* cop, CCopPed** cops,
                               uint8& numCops) {
    for (int32 i = 0; i < 10; ++i) {
        if (cops[i] == cop) {
            cops[i] = nullptr;
            --numCops;
            return;
        }
    }
}

// 0x506600 (const). True when `ped` is among the `num` pursuit
// cops closest to the player. num > 10 overflows the original's
// stack arrays too (TERAMATI); callers keep num <= 10.
bool CWanted::IsClosestCop(CPed* ped, const int32 num) const {
    CCopPed* cops[10];
    int32 count = 0;
    for (CCopPed* cop : m_pCopsInPursuit)
        if (cop)
            cops[count++] = cop;
    const CVector playerPos = posOf(ext_FindPlayerPed(-1));
    float dist[10];
    for (int32 i = 0; i < 10; ++i)
        dist[i] = 3.4028234663852886e38f;  // bits 0x7F7FFFFF
    for (int32 i = 0; i < count; ++i)
        dist[i] = distSq(playerPos, posOf(cops[i]));
    CCopPed* closest[10] = {};
    for (int32 k = 0; k < num; ++k) {
        float best = 3.4028234663852886e38f;
        int32 bestIndex = -1;
        for (int32 i = 0; i < count; ++i) {
            if (dist[i] < best) {
                best = dist[i];
                bestIndex = i;
            }
            best = std::fmin(dist[i], best);
        }
        if (bestIndex >= 0) {
            closest[k] = cops[bestIndex];
            cops[bestIndex] = nullptr;
            dist[bestIndex] = 3.4028234663852886e38f;
        }
    }
    for (int32 k = 0; k < num; ++k)
        if (closest[k] == reinterpret_cast<CCopPed*>(ped))
            return true;
    return false;
}

// 0x506868. Returns true even when no slot was free and the cop
// was not added (TERAMATI quirk); duplicates are not checked.
bool CWanted::SetPursuitCop(CCopPed* cop) {
    if (!CanCopJoinPursuit(cop))
        return false;
    while (m_nCopsInPursuit >= m_nMaxCopsInPursuit)
        RemovePursuitCop(
            ComputePursuitCopToDisplace(cop, m_pCopsInPursuit));
    for (CCopPed*& slot : m_pCopsInPursuit) {
        if (!slot) {
            slot = cop;
            ++m_nCopsInPursuit;
            break;
        }
    }
    return true;
}

// 0x506A80.
void CWanted::RemovePursuitCop(CCopPed* cop) {
    RemovePursuitCop(cop, m_pCopsInPursuit, m_nCopsInPursuit);
}

// 0x506B58. A null cop matches a null slot (TERAMATI quirk).
bool CWanted::IsInPursuit(CCopPed* cop) {
    for (CCopPed* slot : m_pCopsInPursuit)
        if (slot == cop)
            return true;
    return false;
}

// 0x506BDC.
void CWanted::RemoveExcessPursuitCops() {
    while (m_nCopsInPursuit > m_nMaxCopsInPursuit)
        RemovePursuitCop(
            ComputePursuitCopToDisplace(nullptr, m_pCopsInPursuit));
}

// 0x506DE4 (static). Only ever sets the flag, never clears it
// (TERAMATI quirk); reads the player's wanted, not `this`.
void CWanted::UpdateEachFrame() {
    CWanted* wanted = ext_FindPlayerWanted(-1);
    if (!wanted->PoliceBackOff() &&
        static_cast<uint32>(wanted->m_WantedLevel - WANTED_LEVEL3) <
            4)
        return;
    bUseNewsHeliInAdditionToPolice = true;
}
