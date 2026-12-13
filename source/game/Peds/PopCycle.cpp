// CPopCycle -- reversed from arm64 disassembly of the locked
// libGTASA.so (SHA-256 12527bfd...), 23 ledger symbols.
// Status: reversed, NOT verified on device (no cloudphone used).
// TERAMATI = read from binary/DWARF; INFERENSI / BELUM TERBUKTI
// marked. Other classes are reached through asm-labelled externals
// with their original mangled names; layouts used here are raw
// offsets TERAMATI in this class's disassembly.
#include "PopCycle.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

// ---------- CZoneInfo raw layout (DWARF size 0x11 TERAMATI) ----------
struct ZoneInfoRaw {
    uint8 gangStrengths[10]; // 0x00
    uint8 dealerStrength;    // 0x0A
    uint8 radar[4];          // 0x0B..0x0E
    uint8 zoneTypeByte;      // 0x0F: bits0..4 type, bit7 bNoCops
    uint8 raceByte;          // 0x10: bits0..3 race mask
};
VALIDATE_SIZE(ZoneInfoRaw, 0x11);
VALIDATE_OFFSET(ZoneInfoRaw, dealerStrength, 0xA);
VALIDATE_OFFSET(ZoneInfoRaw, zoneTypeByte, 0xF);
VALIDATE_OFFSET(ZoneInfoRaw, raceByte, 0x10);

static ZoneInfoRaw* CurrZone() {
    return reinterpret_cast<ZoneInfoRaw*>(CPopCycle::m_pCurrZoneInfo);
}
static int32 ZoneType(const ZoneInfoRaw* z) { return z->zoneTypeByte & 0x1F; }

// ---------- external declarations (mangled names exact) ----------
#define EXT(ret, name, args, sym) \
    extern "C" ret name args __asm__(sym)
#define EXTV(type, name, sym) extern type name __asm__(sym)

struct Vec3 { float x, y, z; };

EXT(void, ext_SetDir, (const char*), "_ZN8CFileMgr6SetDirEPKc");
EXT(unsigned long long, ext_OpenFile, (const char*, const char*),
    "_ZN8CFileMgr8OpenFileEPKcS1_");
EXT(int32, ext_CloseFile, (unsigned long long), "_ZN8CFileMgr9CloseFileEy");
EXT(char*, ext_LoadLine, (unsigned long long), "_ZN11CFileLoader8LoadLineEy");
EXTV(uint8, ext_CurrentDay, "_ZN6CClock10CurrentDayE");
EXTV(uint8, ext_ClockHours, "_ZN6CClock18ms_nGameClockHoursE");
EXTV(uint8, ext_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
EXT(Vec3*, ext_FindPlayerCentreOfWorld, (int32),
    "_Z23FindPlayerCentreOfWorldi");
EXT(void*, ext_GetZoneInfo, (const Vec3*, CZone**),
    "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone");
EXTV(ZoneInfoRaw, ext_ZoneInfoArray[], "_ZN9CTheZones13ZoneInfoArrayE");
EXTV(uint16, ext_TotalZoneInfos, "_ZN9CTheZones22TotalNumberOfZoneInfosE");
EXTV(bool, ext_bGangWarsActive, "_ZN9CGangWars15bGangWarsActiveE");
EXT(bool, ext_GangWarFightingGoingOn, (),
    "_ZN9CGangWars22GangWarFightingGoingOnEv");
EXTV(uint32, ext_TimeMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint32, ext_PrevTimeMs, "_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
EXTV(uint8, ext_CheatsActive[], "_ZN6CCheat15m_aCheatsActiveE");
EXTV(float, ext_Rain, "_ZN8CWeather4RainE");
EXT(bool, ext_IsPlayerOnAMission, (), "_ZN11CTheScripts18IsPlayerOnAMissionEv");
EXT(void*, ext_FindPlayerPed, (int32), "_Z13FindPlayerPedi");
EXT(bool, ext_FrenzyOnGoing, (), "_ZN7CDarkel13FrenzyOnGoingEv");
EXT(bool, ext_LaRiotsActiveHere, (), "_ZN10CGameLogic17LaRiotsActiveHereEv");
EXTV(float, ext_DNBalanceParam,
     "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern float gfLaRiotsLightMult; // plain C++ symbol TERAMATI
EXTV(void*, ext_ModelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(int32, ext_PedsLoaded[], "_ZN10CStreaming13ms_pedsLoadedE");
EXTV(int32, ext_NextPedToLoad[], "_ZN10CStreaming25ms_NextPedToLoadFromGroupE");
EXTV(uint8, ext_InfoForModel[], "_ZN10CStreaming16ms_aInfoForModelE");
EXTV(uint32, ext_CurrArea, "_ZN5CGame8currAreaE");

// CPopulation statics/functions (already reversed in Population.cpp)
EXTV(int32, ext_NumGang[], "_ZN11CPopulation11ms_nNumGangE");
EXTV(int32, ext_NumDealers, "_ZN11CPopulation14ms_nNumDealersE");
EXTV(int32, ext_NumCop, "_ZN11CPopulation10ms_nNumCopE");
EXTV(int32, ext_NumCivMale, "_ZN11CPopulation14ms_nNumCivMaleE");
EXTV(int32, ext_NumCivFemale, "_ZN11CPopulation16ms_nNumCivFemaleE");
EXTV(uint8, ext_bInPoliceStation, "_ZN11CPopulation16bInPoliceStationE");
EXTV(uint8, ext_DontCreateGang,
     "_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
EXTV(uint8, ext_OnlyCreateGang,
     "_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
EXTV(uint8, ext_DontCreateCops, "_ZN11CPopulation23m_bDontCreateRandomCopsE");
EXTV(int32, ext_CurrentWorldZone, "_ZN11CPopulation16CurrentWorldZoneE");
EXTV(int32, ext_TranslationArray[], "_ZN11CPopulation18m_TranslationArrayE");
EXTV(uint16, ext_PedGroups[], "_ZN11CPopulation11m_PedGroupsE");
EXTV(int16, ext_NumPedsInGroup[], "_ZN11CPopulation17m_nNumPedsInGroupE");
EXT(int32, ext_ChoosePolicePedOccupation, (),
    "_ZN11CPopulation25ChoosePolicePedOccupationEv");
EXT(int32, ext_ChooseGangOccupation, (int32),
    "_ZN11CPopulation20ChooseGangOccupationEi");
EXT(int32, ext_ChooseCivilianOccupation,
    (bool, bool, int32, int32, int32, bool, bool, bool, char*),
    "_ZN11CPopulation24ChooseCivilianOccupationEbbiiibbbPc");

// ---------- own statics ----------
uint8 CPopCycle::m_nMaxNumPeds[12][2][20];
uint8 CPopCycle::m_nMaxNumCars[12][2][20];
uint8 CPopCycle::m_nPercDealers[12][2][20];
uint8 CPopCycle::m_nPercGang[12][2][20];
uint8 CPopCycle::m_nPercCops[12][2][20];
uint8 CPopCycle::m_nPercOther[12][2][20];
uint8 CPopCycle::m_nPercTypeGroup[12][2][20][18];
int32 CPopCycle::m_nCurrentTimeIndex;
int32 CPopCycle::m_nCurrentTimeOfWeek;
int32 CPopCycle::m_nCurrentZoneType;
CZoneInfo* CPopCycle::m_pCurrZoneInfo;
CZone* CPopCycle::m_pCurrZone;
float CPopCycle::m_fCurrentZoneDodgyness;
bool CPopCycle::m_bCurrentZoneIsGangArea;
float CPopCycle::m_fPercDealers;
float CPopCycle::m_fPercGangs;
float CPopCycle::m_fPercCops;
float CPopCycle::m_fPercOther;
float CPopCycle::m_NumDealers_Peds;
float CPopCycle::m_NumGangs_Peds;
float CPopCycle::m_NumCops_Peds;
float CPopCycle::m_NumOther_Peds;
float CPopCycle::m_NumDealers_Cars;
float CPopCycle::m_NumGangs_Cars;
float CPopCycle::m_NumCops_Cars;
float CPopCycle::m_NumOther_Cars;

// .rodata 0x75DB4C, 15 entries TERAMATI (aDealerIncreaseOdds).
static const float aDealerIncreaseOdds[15] = {
    0.05f, 0.2f, 0.3f, 0.35f, 0.4f, 0.5f, 0.55f, 0.6f,
    0.65f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f,
};

// Rain/mission/frenzy factor shared by GetCurrentPercOther_Peds
// and UpdatePercentages (inlined in both in the original).
static float OtherPedsFactor() {
    float factor = 1.0f - 0.8f * std::sqrt(ext_Rain);
    if (ext_IsPlayerOnAMission()) {
        // Player raw offsets TERAMATI: +0x585 bit0, +0x708 ptr,
        // vehicle model int16 at +0x32 (INFERENSI field names).
        const uint8* ped = static_cast<const uint8*>(ext_FindPlayerPed(-1));
        if (ped && (ped[0x585] & 1)) {
            const uint8* veh = *reinterpret_cast<const uint8* const*>(ped + 0x708);
            if (veh) {
                int16 model = *reinterpret_cast<const int16*>(veh + 0x32);
                if (model == 438 || model == 420)
                    factor = 1.0f;
            }
        }
    }
    if (ext_FrenzyOnGoing())
        factor = 1.0f;
    return factor;
}

static uint8 Curr(const uint8 table[12][2][20]) {
    return table[CPopCycle::m_nCurrentTimeIndex]
                [CPopCycle::m_nCurrentTimeOfWeek]
                [CPopCycle::m_nCurrentZoneType];
}

// Race byte at modelInfo+0x6A TERAMATI; 0 = any race.
static bool RaceOk(int32 model, const ZoneInfoRaw* zone) {
    uint8 race = static_cast<const uint8*>(ext_ModelInfoPtrs[model])[0x6A];
    if (!race)
        return true;
    return ((1u << (race - 1)) & zone->raceByte & 0xF) != 0;
}

// ---------- 0x55DD5C ----------
void CPopCycle::Initialise() {
    ext_SetDir("DATA");
    unsigned long long file = ext_OpenFile("POPCYCLE.DAT", "rb");
    ext_SetDir("");
    for (int32 zone = 0; zone < 20; zone++) {
        for (int32 week = 0; week < 2; week++) {
            for (int32 time = 0; time < 12; time++) {
                char* line;
                do {
                    line = ext_LoadLine(file);
                } while (line && (line[0] == '/' || line[0] == '\0'));
                // Quirk: a null line still reaches sscanf in the
                // original (crash on truncated file, TERAMATI).
                int32 v[24];
                std::sscanf(line,
                            "%d %d %d %d %d %d %d %d %d %d %d %d "
                            "%d %d %d %d %d %d %d %d %d %d %d %d",
                            &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                            &v[6], &v[7], &v[8], &v[9], &v[10], &v[11],
                            &v[12], &v[13], &v[14], &v[15], &v[16], &v[17],
                            &v[18], &v[19], &v[20], &v[21], &v[22], &v[23]);
                m_nMaxNumPeds[time][week][zone] = static_cast<uint8>(v[0]);
                m_nMaxNumCars[time][week][zone] = static_cast<uint8>(v[1]);
                m_nPercDealers[time][week][zone] = static_cast<uint8>(v[2]);
                m_nPercGang[time][week][zone] = static_cast<uint8>(v[3]);
                m_nPercCops[time][week][zone] = static_cast<uint8>(v[4]);
                m_nPercOther[time][week][zone] = static_cast<uint8>(v[5]);
                uint8* group = m_nPercTypeGroup[time][week][zone];
                int32 sum = 0;
                for (int32 i = 0; i < 18; i++) {
                    group[i] = static_cast<uint8>(v[6 + i]);
                    sum += group[i];
                }
                // Normalise to 100; remainder goes to the largest
                // entry (last one wins ties, TERAMATI). Sum 0 gives
                // scale=inf, entries 0, remainder 100 to entry 17.
                float scale = 100.0f / static_cast<float>(sum);
                int32 normSum = 0;
                int32 maxIdx = 0;
                int32 maxVal = -1;
                for (int32 i = 0; i < 18; i++) {
                    int32 n = sum ? static_cast<int32>(scale * group[i]) : 0;
                    group[i] = static_cast<uint8>(n);
                    normSum += n;
                    if (!(maxVal > (n & 0xFF))) {
                        maxVal = n;
                        maxIdx = i;
                    }
                }
                group[maxIdx] = static_cast<uint8>(group[maxIdx] +
                                                   (100 - normSum));
            }
        }
    }
    m_nCurrentTimeIndex = 0;
    m_nCurrentTimeOfWeek = 0;
    m_pCurrZoneInfo = nullptr;
    m_nCurrentZoneType = -1;
    // Quirk: m_pCurrZone is NOT reset (TERAMATI).
    ext_CloseFile(file);
}

// ---------- 0x5C9C1C ----------
void CPopCycle::Update() {
    // Day switch TERAMATI (jump table 0x75DB2C). Quirk: an
    // out-of-range day is reset to 0 and timeOfWeek left stale.
    switch (ext_CurrentDay) {
    case 0:
    case 7:
        m_nCurrentTimeOfWeek = 1;
        break;
    case 1:
        m_nCurrentTimeOfWeek = ext_ClockHours < 20 ? 1 : 0;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        m_nCurrentTimeOfWeek = 0;
        break;
    case 6:
        m_nCurrentTimeOfWeek = ext_ClockHours > 19 ? 1 : 0;
        break;
    default:
        ext_CurrentDay = 0;
        break;
    }
    m_nCurrentTimeIndex = ext_ClockHours >> 1;
    Vec3 pos = *ext_FindPlayerCentreOfWorld(ext_PlayerInFocus);
    // Quirk: at y >= 950 a stale zone is kept (TERAMATI).
    if (pos.y < 950.0f || !m_pCurrZoneInfo) {
        m_pCurrZoneInfo = static_cast<CZoneInfo*>(ext_GetZoneInfo(&pos, &m_pCurrZone));
        m_nCurrentZoneType = ZoneType(CurrZone());
    }
    UpdatePercentages();
    UpdateDealerStrengths();
    UpdateAreaDodgyness(); // inlined in the original
    UpdateIsGangArea();    // inlined in the original
}

// ---------- 0x5C9E60 ----------
void CPopCycle::UpdatePercentages() {
    const ZoneInfoRaw* zone = CurrZone(); // dereferenced unchecked
    float dealers = std::fmin(zone->dealerStrength / 100.0f, 0.1f);
    m_fPercDealers = dealers;
    int32 gangSum = 0;
    for (int32 i = 0; i < 10; i++)
        gangSum += zone->gangStrengths[i];
    float gangs = std::fmin(gangSum / 100.0f, 0.5f);
    m_fPercGangs = gangs;
    float cops;
    if (gangs < 0.15f)
        cops = std::fmax(gangs, 0.02f);
    else
        cops = std::fmax(0.3f - gangs, 0.03f);
    m_fPercCops = cops;
    int32 type = ZoneType(zone);
    if (type <= 17) {
        if ((1u << type) & 0x14010u) {
            // Quirk: max against the leftover 0.1 constant.
            cops = std::fmax(cops, 0.1f);
            m_fPercCops = cops;
        } else if ((1u << type) & 0x20100u) {
            cops = 0.0f;
            m_fPercCops = cops;
        } else if (type == 5) {
            cops = std::fmax(cops, 0.05f);
            m_fPercCops = cops;
        }
    }
    float other;
    float sum = dealers + gangs + cops;
    if (sum > 1.0f) {
        dealers /= sum;
        gangs /= sum;
        cops /= sum;
        m_fPercDealers = dealers;
        m_fPercGangs = gangs;
        m_fPercCops = cops;
        other = 0.0f;
    } else {
        other = 1.0f - dealers - gangs - cops;
    }
    m_fPercOther = other;

    float numDealers = dealers * Curr(m_nPercDealers) * 0.01f;
    float numGangs = gangs * Curr(m_nPercGang) * 0.01f;
    float numCops = cops * Curr(m_nPercCops) * 0.01f;
    float numOtherCars = other * Curr(m_nPercOther) * 0.01f;
    int32 otherPeds = static_cast<int32>(OtherPedsFactor() *
                                         Curr(m_nPercOther));
    float numOtherPeds = other * otherPeds * 0.01f;

    int32 maxPeds = Curr(m_nMaxNumPeds);
    if (ext_LaRiotsActiveHere() && maxPeds < 20)
        maxPeds = 20;
    if (ext_LaRiotsActiveHere() && (1.0f - ext_DNBalanceParam) > 0.5f) {
        gfLaRiotsLightMult -= 0.01f;
        if (gfLaRiotsLightMult < 0.6f)
            gfLaRiotsLightMult = 0.6f;
    } else {
        gfLaRiotsLightMult += 0.01f;
        if (gfLaRiotsLightMult > 1.0f)
            gfLaRiotsLightMult = 1.0f;
    }
    m_NumDealers_Peds = numDealers * maxPeds;
    m_NumGangs_Peds = numGangs * maxPeds;
    m_NumCops_Peds = numCops * maxPeds;
    m_NumOther_Peds = numOtherPeds * maxPeds;
    int32 maxCars = Curr(m_nMaxNumCars);
    m_NumDealers_Cars = numDealers * maxCars;
    m_NumGangs_Cars = numGangs * maxCars;
    m_NumCops_Cars = numCops * maxCars;
    m_NumOther_Cars = numOtherCars * maxCars;
    if (ext_LaRiotsActiveHere()) {
        m_NumDealers_Cars *= 0.75f;
        m_NumGangs_Cars *= 0.75f;
        m_NumCops_Cars *= 0.75f;
        m_NumOther_Cars *= 0.75f;
    }
}

// ---------- 0x5CA2F4 ----------
void CPopCycle::UpdateDealerStrengths() {
    if (!ext_bGangWarsActive)
        return;
    if (ext_TimeMs / 60000 == ext_PrevTimeMs / 60000)
        return;
    for (int32 i = 0; i < ext_TotalZoneInfos; i++) {
        ZoneInfoRaw& zone = ext_ZoneInfoArray[i];
        // Quirk: only zones weak in gangs 0/1 and strong in
        // gang 2 are skipped (TERAMATI branch structure).
        if (zone.gangStrengths[1] <= 10 && zone.gangStrengths[0] <= 10 &&
            zone.gangStrengths[2] < 11)
            continue;
        float roll = std::rand() * 0x1p-31f;
        uint8 strength = zone.dealerStrength;
        if (strength > 14)
            continue;
        if (roll < aDealerIncreaseOdds[strength])
            zone.dealerStrength = strength + 1;
    }
}

// ---------- 0x5CA40C ----------
void CPopCycle::UpdateAreaDodgyness() {
    const ZoneInfoRaw* zone = CurrZone();
    float dodgy = zone->dealerStrength * 0.07f;
    for (int32 i = 0; i < 10; i++)
        dodgy += zone->gangStrengths[i] * 0.01f;
    m_fCurrentZoneDodgyness = std::fmin(dodgy, 1.0f);
}

// ---------- 0x5CA4D8 ----------
void CPopCycle::UpdateIsGangArea() {
    const ZoneInfoRaw* zone = CurrZone();
    int32 sum = 0;
    for (int32 i = 0; i < 10; i++)
        sum += zone->gangStrengths[i];
    m_bCurrentZoneIsGangArea = sum > 20;
}

// ---------- 0x5CA524 ----------
void CPopCycle::Display() {}

// ---------- 0x5CA528 ----------
int32 CPopCycle::PickGangToCreateMembersOf() {
    if (ext_CheatsActive[0x33]) {
        float r = (std::rand() & 0xFFFF) * 0x1p-16f;
        return 7 + static_cast<int32>(r * 8.0f); // fixed-point #3
    }
    const ZoneInfoRaw* zone = CurrZone();
    float total = 0.0f;
    for (int32 i = 0; i < 10; i++)
        total += zone->gangStrengths[i];
    if (total <= 0.0f)
        return 0;
    int32 best = 7;
    float bestScore = std::fmax(zone->gangStrengths[0] / total -
                                    ext_NumGang[0] / m_NumGangs_Peds,
                                0.0f);
    for (int32 i = 1; i < 10; i++) {
        float score = zone->gangStrengths[i] / total -
                      ext_NumGang[i] / m_NumGangs_Peds;
        if (score > bestScore)
            best = 7 + i;
        bestScore = std::fmax(score, bestScore);
    }
    return best;
}

// ---------- 0x5CA75C ----------
bool CPopCycle::FindNewPedType(ePedType* type, int32* model,
                               bool noGang, bool noCop) {
    if (!m_pCurrZoneInfo)
        return false;
    if (ext_bInPoliceStation) {
        int32 r = static_cast<int32>((std::rand() & 0xFFFF) * 0x1p-16f *
                                     100.0f);
        if (r <= 69) {
            *type = static_cast<ePedType>(6);
            *model = ext_ChoosePolicePedOccupation();
            return true;
        }
    }
    float gangsNeed;
    if (ext_DontCreateGang || noGang) {
        gangsNeed = -10.0f;
    } else if (ext_OnlyCreateGang) {
        gangsNeed = 50.0f;
    } else {
        int32 gangSum = 0;
        for (int32 i = 0; i < 10; i++)
            gangSum += ext_NumGang[i];
        gangsNeed = m_NumGangs_Peds - gangSum;
    }
    float copsNeed = m_NumCops_Peds - ext_NumCop;
    if (ext_GangWarFightingGoingOn() || ext_DontCreateCops || noCop)
        copsNeed = -10.0f;
    if (CurrZone()->zoneTypeByte & 0x80) // bNoCops
        copsNeed = -10.0f;
    float otherNeed = m_NumOther_Peds - (ext_NumCivMale + ext_NumCivFemale);
    float dealersNeed = m_NumDealers_Peds - ext_NumDealers;
    // Needs below 2 are randomly scaled down, in this order.
    if (otherNeed < 2.0f)
        otherNeed *= std::rand() * 0x1p-31f;
    if (copsNeed < 2.0f)
        copsNeed *= std::rand() * 0x1p-31f;
    if (dealersNeed < 2.0f)
        dealersNeed *= std::rand() * 0x1p-31f;
    if (gangsNeed < 2.0f)
        gangsNeed *= std::rand() * 0x1p-31f;
    float dealers = ext_CurrArea == 0 ? dealersNeed : -10.0f;

    float best = std::fmax(std::fmax(std::fmax(dealers, gangsNeed),
                                     copsNeed),
                           otherNeed);
    if (best <= 0.0f)
        return false;
    float bestNoDealer = std::fmax(
        std::fmax(std::fmax(gangsNeed, 0.0f), copsNeed), otherNeed);
    for (;;) {
        if (best == dealers) {
            *type = static_cast<ePedType>(17);
            *model = -1;
            // Translation row 28 col 0 = dealer group (INFERENSI).
            int32 group = ext_TranslationArray[28 * 3];
            int32 found = -1;
            if (ext_NumPedsInGroup[group] >= 1) {
                for (int32 i = 0; i < ext_NumPedsInGroup[group]; i++) {
                    int32 mi = ext_PedGroups[group * 21 + i];
                    // Streaming info stride 20, state at +0x10.
                    if (ext_InfoForModel[mi * 20 + 0x10] == 1) {
                        *model = mi;
                        found = mi; // last loaded wins (quirk)
                    }
                }
                if (found >= 0)
                    return true;
            }
            dealers = 0.0f;
            best = bestNoDealer;
            if (best <= 0.0f)
                return false;
            continue;
        }
        if (best == gangsNeed) {
            int32 gangType = PickGangToCreateMembersOf();
            *type = static_cast<ePedType>(gangType);
            if (gangType != 0) {
                *model = ext_ChooseGangOccupation(gangType - 7);
                if (*model >= 0)
                    return true;
            } else {
                *model = -1;
            }
            gangsNeed = 0.0f;
            if (ext_OnlyCreateGang)
                return false;
            best = std::fmax(std::fmax(std::fmax(dealers, gangsNeed),
                                       copsNeed),
                             otherNeed);
            bestNoDealer = std::fmax(
                std::fmax(std::fmax(gangsNeed, 0.0f), copsNeed), otherNeed);
            if (best <= 0.0f)
                return false;
            continue;
        }
        if (best == copsNeed) {
            *type = static_cast<ePedType>(6);
            *model = ext_ChoosePolicePedOccupation();
            return true;
        }
        if (best != otherNeed)
            return true; // unreachable unless NaN (quirk)
        int32 mi = ext_ChooseCivilianOccupation(false, false, -1, -1, -1,
                                                false, true, false, nullptr);
        *model = mi;
        if (mi < 0 || mi == 7)
            return false;
        *type = static_cast<ePedType>(
            *reinterpret_cast<const int32*>(
                static_cast<const uint8*>(ext_ModelInfoPtrs[mi]) + 0x54));
        return true;
    }
}

// ---------- current-table getters ----------
int32 CPopCycle::GetCurrentPercDealers() { return Curr(m_nPercDealers); }
int32 CPopCycle::GetCurrentPercGangs() { return Curr(m_nPercGang); }
int32 CPopCycle::GetCurrentPercCops() { return Curr(m_nPercCops); }
int32 CPopCycle::GetCurrentPercOther_Cars() { return Curr(m_nPercOther); }
int32 CPopCycle::GetCurrentMaxNumPeds() { return Curr(m_nMaxNumPeds); }
int32 CPopCycle::GetCurrentMaxNumCars() { return Curr(m_nMaxNumCars); }

// ---------- 0x5CAD14 ----------
int32 CPopCycle::GetCurrentPercOther_Peds() {
    return static_cast<int32>(OtherPedsFactor() * Curr(m_nPercOther));
}

// ---------- 0x5CB2C0 ----------
int32 CPopCycle::GetCurrentPercTypeGroup(int32 group) {
    return m_nPercTypeGroup[m_nCurrentTimeIndex][m_nCurrentTimeOfWeek]
                           [m_nCurrentZoneType][group];
}

// Weighted group pick; PickPedMI uses <, PickARandom uses <=
// against the first entry (quirk TERAMATI in both).
static int32 PickGroup(bool strictLess) {
    int32 r = static_cast<int32>((std::rand() & 0xFFFF) * 0x1p-16f * 100.0f);
    const uint8* perc = CPopCycle::m_nPercTypeGroup
        [CPopCycle::m_nCurrentTimeIndex][CPopCycle::m_nCurrentTimeOfWeek]
        [reinterpret_cast<const ZoneInfoRaw*>(CPopCycle::m_pCurrZoneInfo)
             ->zoneTypeByte &
         0x1F];
    if (strictLess ? r < perc[0] : r <= perc[0])
        return 0;
    int32 i = 0;
    for (;;) {
        r -= perc[i];
        i++;
        if (strictLess ? r < perc[i] : r <= perc[i])
            return i;
    }
}

// ---------- 0x5CAE78 ----------
int32 CPopCycle::PickPedMIToStreamInForCurrentZone() {
    for (int32 attempt = 0; attempt < 10; attempt++) {
        int32 groupIdx = PickGroup(true);
        int32 group = ext_TranslationArray[groupIdx * 3 + ext_CurrentWorldZone];
        int32 count = ext_NumPedsInGroup[group];
        if (count < 1)
            continue;
        int32 loaded[8];
        for (int32 i = 0; i < 8; i++)
            loaded[i] = ext_PedsLoaded[i];
        for (int32 k = 0; k < count; k++) {
            int32 idx = (ext_NextPedToLoad[groupIdx] + 1) % count;
            ext_NextPedToLoad[groupIdx] = idx;
            int32 model = ext_PedGroups[group * 21 + idx];
            bool ok = true;
            for (int32 i = 0; i < 8; i++)
                if (loaded[i] == model)
                    ok = false;
            if (ok && RaceOk(model, CurrZone()))
                return model;
        }
    }
    return -1;
}

// ---------- 0x5CB0B4 ----------
bool CPopCycle::IsPedAppropriateForCurrentZone(int32 model) {
    if (!RaceOk(model, CurrZone()))
        return false;
    const uint8* perc = m_nPercTypeGroup[m_nCurrentTimeIndex]
                                        [m_nCurrentTimeOfWeek]
                                        [ZoneType(CurrZone())];
    for (int32 i = 0; i < 18; i++) {
        if (!perc[i])
            continue;
        int32 group = ext_TranslationArray[i * 3 + ext_CurrentWorldZone];
        for (int32 k = 0; k < ext_NumPedsInGroup[group]; k++)
            if (ext_PedGroups[group * 21 + k] == model)
                return true;
    }
    return false;
}

// ---------- 0x5CB1C8 ----------
bool CPopCycle::IsPedInGroup(int32 model, int32 groupIdx) {
    for (int32 col = 0; col < 3; col++) {
        int32 group = ext_TranslationArray[groupIdx * 3 + col];
        for (int32 k = 0; k < ext_NumPedsInGroup[group]; k++)
            if (ext_PedGroups[group * 21 + k] == model)
                return true;
    }
    return false;
}

// ---------- 0x5CB30C ----------
int32 CPopCycle::PickARandomGroupOfOtherPeds() {
    return PickGroup(false);
}

// ---------- 0x5CB3DC ----------
void CPopCycle::PlayerKilledADealer() {
    ZoneInfoRaw* zone = CurrZone();
    if (zone && zone->dealerStrength)
        zone->dealerStrength--;
}

// ---------- 0x5CB400 ----------
bool CPopCycle::PedIsAcceptableInCurrentZone(int32 model) {
    const ZoneInfoRaw* zone = CurrZone();
    if (!zone)
        return false;
    static const uint8 cheatIdx[] = {0x2F, 0x30, 0x31, 0x32,
                                     0x34, 0x35, 0x4E, 0x53};
    for (uint8 idx : cheatIdx)
        if (ext_CheatsActive[idx])
            return true;
    return RaceOk(model, zone);
}
