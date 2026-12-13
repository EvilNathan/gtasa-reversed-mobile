// Host tests for CTheZones (reversed, NOT verified on device).
// External stubs are at the front; stubs for symbols already
// reversed in this repo (CTimer, CGangWars) are weak.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Core/Zones.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external stubs --------------------------------------------------
static CVector g_playerCoors(0.0f, 0.0f, 0.0f);
static uint8 g_canStartGangWar = 0;
static std::vector<char> g_saveBuf;
static std::size_t g_loadPos = 0;

extern CVector stub_FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stub_FindPlayerCoors(int32) { return g_playerCoors; }

extern uint32 stub_CTimer_ms asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_CTimer_ms = 0; // CTimer reversed

extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
int32 stub_currArea = 0;

extern uint8 stub_bPlayerIsOffTheMap
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
uint8 stub_bPlayerIsOffTheMap = 0;

extern uint8 stub_CanPlayerStartAGangWarHere(CZoneInfo*)
    asm("_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo");
__attribute__((weak)) uint8 stub_CanPlayerStartAGangWarHere(CZoneInfo*) {
    return g_canStartGangWar; // CGangWars reversed
}

extern void stub_SaveData(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void stub_SaveData(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_saveBuf.insert(g_saveBuf.end(), p, p + size);
}

extern void stub_LoadData(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void stub_LoadData(void* data, int32 size) {
    std::memcpy(data, g_saveBuf.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}

uint8 gaGangColoursR[10] = {100, 0, 0};
uint8 gaGangColoursG[10] = {0, 100, 0};
uint8 gaGangColoursB[10] = {0, 0, 100};

// ---- helpers ---------------------------------------------------------
static uint64 Label(const char* s) {
    char buf[8] = {};
    for (int i = 0; i < 7 && s[i] != '\0'; i++)
        buf[i] = s[i];
    uint64 v;
    std::memcpy(&v, buf, 8);
    return v;
}

int main() {
    // Init: SAN_AND nav + THEMAP map, population defaults, radar
    // colours preserved (quirk).
    CTheZones::ZoneInfoArray[0].RadarRed = 77;
    CTheZones::Init();
    CHECK(CTheZones::TotalNumberOfNavigationZones == 1);
    CHECK(CTheZones::TotalNumberOfZoneInfos == 1);
    CHECK(CTheZones::TotalNumberOfMapZones == 1);
    CHECK(CTheZones::NavigationZoneArray[0].InfoLabel == Label("SAN_AND"));
    CHECK(CTheZones::NavigationZoneArray[0].x1 == -3000);
    CHECK(CTheZones::NavigationZoneArray[0].z2 == 2000);
    CHECK(CTheZones::MapZoneArray[0].InfoLabel == Label("THEMAP"));
    CHECK(CTheZones::MapZoneArray[0].ZoneType == ZONE_MAP);
    CHECK(CTheZones::ZoneInfoArray[0].ZonePopulationType == 5);
    CHECK(CTheZones::ZoneInfoArray[0].ZonePopulationRace == 15);
    CHECK(CTheZones::ZoneInfoArray[0].RadarRed == 77);
    CHECK(CTheZones::ZonesRevealed == 0);

    // CreateZone: uppercase in place, corners normalised, label
    // truncated to 7 chars, new ZoneInfo assigned.
    char name[] = "grove12x";
    char text[] = "grove";
    CTheZones::CreateZone(name, ZONE_INFORMATION, 100.9f, 50.0f, -10.0f,
                          -100.9f, -50.0f, 10.0f, LEVEL_LOSANGELES, text);
    // ZONE_INFORMATION creates nothing but uppercases (quirk).
    CHECK(std::strcmp(name, "GROVE12X") == 0);
    CHECK(CTheZones::TotalNumberOfNavigationZones == 1);

    CTheZones::CreateZone(name, ZONE_NAVIGATION, 100.9f, 50.0f, -10.0f,
                          -100.9f, -50.0f, 10.0f, LEVEL_LOSANGELES, text);
    CHECK(CTheZones::TotalNumberOfNavigationZones == 2);
    CHECK(CTheZones::TotalNumberOfZoneInfos == 2);
    const CZone& grove = CTheZones::NavigationZoneArray[1];
    CHECK(grove.InfoLabel == Label("GROVE12"));
    CHECK(grove.TextLabel == Label("GROVE"));
    CHECK(grove.x1 == -100 && grove.x2 == 100); // trunc toward zero
    CHECK(grove.y1 == -50 && grove.z1 == -10 && grove.z2 == 10);
    CHECK(grove.Level == LEVEL_LOSANGELES);
    CHECK(grove.ZoneInfoIndex == 1);

    // Same InfoLabel reuses the ZoneInfoIndex.
    char name2[] = "grove12";
    char text2[] = "other";
    CTheZones::CreateZone(name2, ZONE_LOCAL_NAVIGATION, 0, 0, 0, 10, 10, 10,
                          LEVEL_GENERIC, text2);
    CHECK(CTheZones::TotalNumberOfNavigationZones == 3);
    CHECK(CTheZones::TotalNumberOfZoneInfos == 2);
    CHECK(CTheZones::NavigationZoneArray[2].ZoneInfoIndex == 1);
    CHECK(CTheZones::NavigationZoneArray[2].ZoneType ==
          ZONE_LOCAL_NAVIGATION);

    // Map zone: ZoneInfoIndex untouched.
    CTheZones::MapZoneArray[1].ZoneInfoIndex = 42;
    char mapName[] = "los santos";
    char mapText[] = "los santos";
    CTheZones::CreateZone(mapName, ZONE_MAP, -3000, -3000, -2000, 0, 0, 2000,
                          LEVEL_LOSANGELES, mapText);
    CHECK(CTheZones::TotalNumberOfMapZones == 2);
    CHECK(CTheZones::MapZoneArray[1].ZoneInfoIndex == 42);
    CHECK(CTheZones::MapZoneArray[1].Level == LEVEL_LOSANGELES);

    // Level / point queries (inclusive bounds).
    CVector inLS(-100.0f, -100.0f, 0.0f);
    CVector inSF(100.0f, 100.0f, 0.0f);
    CHECK(CTheZones::GetLevelFromPosition(&inLS) == LEVEL_LOSANGELES);
    CHECK(CTheZones::GetLevelFromPosition(&inSF) == LEVEL_GENERIC);
    CVector edge(100.0f, 50.0f, 10.0f);
    CHECK(CTheZones::PointLiesWithinZone(
              &edge, &CTheZones::NavigationZoneArray[1]) == 1);
    CVector outside(100.1f, 0.0f, 0.0f);
    CHECK(CTheZones::PointLiesWithinZone(
              &outside, &CTheZones::NavigationZoneArray[1]) == 0);
    CVector inGrove(0.0f, 0.0f, 0.0f);
    CHECK(CTheZones::DoesPointLieWithinZoneWithGivenName(
              &inGrove, Label("GROVE12"), ZONE_INFORMATION) == 1);
    CHECK(CTheZones::DoesPointLieWithinZoneWithGivenName(
              &inGrove, Label("GROVE"), ZONE_NAVIGATION) == 1);
    CHECK(CTheZones::DoesPointLieWithinZoneWithGivenName(
              &inGrove, Label("GROVE"), ZONE_MAP) == 0);
    CHECK(CTheZones::ZoneIsEntirelyContainedWithinOtherZone(
              &CTheZones::NavigationZoneArray[2],
              &CTheZones::NavigationZoneArray[1]) == 1);
    CHECK(CTheZones::ZoneIsEntirelyContainedWithinOtherZone(
              &CTheZones::NavigationZoneArray[1],
              &CTheZones::NavigationZoneArray[2]) == 0);
    CTheZones::CheckZonesForOverlap();
    CTheZones::PostZoneCreation();

    // FindZoneByLabel: only ZONE_INFORMATION searches.
    char find[] = "GROVE12";
    CHECK(CTheZones::FindZoneByLabelAndReturnIndex(find,
                                                   ZONE_INFORMATION) == 1);
    CHECK(CTheZones::FindZoneByLabelAndReturnIndex(find,
                                                   ZONE_NAVIGATION) == -1);
    char missing[] = "NOPE";
    CHECK(CTheZones::FindZoneByLabelAndReturnIndex(missing,
                                                   ZONE_INFORMATION) == -1);
    CHECK(CTheZones::GetNavigationZone(1) ==
          &CTheZones::NavigationZoneArray[1]);
    CHECK(CTheZones::GetMapZone(1) == &CTheZones::MapZoneArray[1]);

    // FindSmallest: grove (200+100) vs local (10+10) at origin;
    // checkType skips the local zone. Outside everything: [0].
    CVector origin(0, 0, 0);
    CHECK(CTheZones::FindSmallestZoneForPosition(&origin, 0) ==
          &CTheZones::NavigationZoneArray[2]);
    CHECK(CTheZones::FindSmallestZoneForPosition(&origin, 1) ==
          &CTheZones::NavigationZoneArray[1]);
    CVector far(2500.0f, 2500.0f, 0.0f);
    CHECK(CTheZones::FindSmallestZoneForPosition(&far, 0) ==
          &CTheZones::NavigationZoneArray[0]);
    CZone* found = nullptr;
    CHECK(CTheZones::GetZoneInfo(&origin, &found) ==
          &CTheZones::ZoneInfoArray[1]);
    CHECK(found == &CTheZones::NavigationZoneArray[2]);
    CHECK(CTheZones::GetZoneInfo(&origin, nullptr) ==
          &CTheZones::ZoneInfoArray[1]);

    // SetZoneRadarColours: mode 2 bits, alpha untouched.
    CTheZones::ZoneInfoArray[1].RadarAlpha = 99;
    CTheZones::SetZoneRadarColours(1, 0xFF, 10, 20, 30);
    CHECK(CTheZones::ZoneInfoArray[1].RadarRed == 10);
    CHECK(CTheZones::ZoneInfoArray[1].RadarGreen == 20);
    CHECK(CTheZones::ZoneInfoArray[1].RadarBlue == 30);
    CHECK(CTheZones::ZoneInfoArray[1].RadarAlpha == 99);
    CHECK(CTheZones::ZoneInfoArray[1].RadarMode == 3);

    // Calc2DDistance: 3-4-5 gap, overlap = 0.
    CZone a{}, b{};
    a.x1 = 0; a.x2 = 10; a.y1 = 0; a.y2 = 10;
    b.x1 = 13; b.x2 = 20; b.y1 = 14; b.y2 = 20;
    CHECK(std::fabs(CTheZones::Calc2DDistanceBetween2Zones(&a, &b) - 5.0f) <
          0.001f);
    b.x1 = 5; b.y1 = 5;
    CHECK(CTheZones::Calc2DDistanceBetween2Zones(&a, &b) == 0.0f);

    // Update/SetCurrentZoneAsUnlocked timing and visited grid.
    g_playerCoors = CVector(-100.0f, -100.0f, 0.0f); // LS map zone
    stub_CTimer_ms = 10000;
    CTheZones::Update(); // first call: CountSeconds = 5000, diff 5000
    CHECK(CTheZones::ZonesRevealed == 0);
    stub_CTimer_ms = 10001; // diff 5001: unlock
    CTheZones::Update();
    CHECK(CTheZones::ZonesRevealed == 1);
    CHECK(CTheZones::m_CurrLevel == LEVEL_LOSANGELES);
    CHECK(CTheZones::GetCurrentZoneLockedOrUnlocked(-100.0f, -100.0f) == 1);
    CHECK(CTheZones::GetCurrentZoneLockedOrUnlocked(2500.0f, 2500.0f) == 0);
    // Same cell again: no double count.
    CTheZones::SetCurrentZoneAsUnlocked();
    CHECK(CTheZones::ZonesRevealed == 1);
    // Off the map / in an interior: level set, cell not revealed.
    g_playerCoors = CVector(2500.0f, 2500.0f, 0.0f);
    stub_bPlayerIsOffTheMap = 1;
    CTheZones::SetCurrentZoneAsUnlocked();
    CHECK(CTheZones::ZonesRevealed == 1);
    CHECK(CTheZones::m_CurrLevel == LEVEL_GENERIC);
    stub_bPlayerIsOffTheMap = 0;
    stub_currArea = 1;
    CTheZones::SetCurrentZoneAsUnlocked();
    CHECK(CTheZones::ZonesRevealed == 1);
    stub_currArea = 0;
    CTheZones::SetCurrentZoneAsUnlocked();
    CHECK(CTheZones::ZonesRevealed == 2);
    // Clamping: far outside maps to the corner cell.
    CHECK(CTheZones::GetCurrentZoneLockedOrUnlocked(99999.0f, 99999.0f) ==
          1);
    CTheZones::ResetZonesRevealed();
    CHECK(CTheZones::ZonesRevealed == 0);
    CHECK(CTheZones::GetCurrentZoneLockedOrUnlocked(2500.0f, 2500.0f) == 0);

    // FillZonesWithGangColours.
    CTheZones::TotalNumberOfZoneInfos = 3;
    std::memset(CTheZones::ZoneInfoArray[0].aGangStrengths, 0, 10);
    CTheZones::ZoneInfoArray[1].aGangStrengths[0] = 10;
    CTheZones::ZoneInfoArray[1].aGangStrengths[1] = 10;
    CTheZones::ZoneInfoArray[1].aGangStrengths[2] = 0;
    CTheZones::ZoneInfoArray[2].aGangStrengths[0] = 100;
    CTheZones::ZoneInfoArray[2].aGangStrengths[1] = 0;
    CTheZones::ZoneInfoArray[2].aGangStrengths[2] = 0;
    g_canStartGangWar = 1;
    CTheZones::FillZonesWithGangColours(false);
    CHECK(CTheZones::ZoneInfoArray[0].RadarAlpha == 0);
    CHECK(CTheZones::ZoneInfoArray[0].RadarMode == 0);
    CHECK(CTheZones::ZoneInfoArray[1].RadarRed == 50);
    CHECK(CTheZones::ZoneInfoArray[1].RadarGreen == 50);
    CHECK(CTheZones::ZoneInfoArray[1].RadarBlue == 0);
    CHECK(CTheZones::ZoneInfoArray[1].RadarAlpha == 60);
    CHECK(CTheZones::ZoneInfoArray[1].RadarMode == 1);
    CHECK(CTheZones::ZoneInfoArray[2].RadarAlpha == 120);
    CHECK(CTheZones::ZoneInfoArray[2].RadarRed == 100);
    CTheZones::FillZonesWithGangColours(true); // forces RadarMode 0
    CHECK(CTheZones::ZoneInfoArray[1].RadarMode == 0);
    CTheZones::ZoneInfoArray[2].aGangStrengths[0] = 1; // alpha floor 55
    CTheZones::FillZonesWithGangColours(true);
    CHECK(CTheZones::ZoneInfoArray[2].RadarAlpha == 55);
    CHECK(CTheZones::ZoneInfoArray[2].RadarRed == 100);

    // Save/Load round-trip (Load re-Inits first).
    CTheZones::ZonesVisited[3][4] = 1;
    CTheZones::ZonesRevealed = 7;
    CTheZones::m_CurrLevel = LEVEL_LASVEGAS;
    g_saveBuf.clear();
    CHECK(CTheZones::Save() == true);
    const std::size_t expected = 4 + 2 + 2 + 2 +
        CTheZones::TotalNumberOfNavigationZones * sizeof(CZone) +
        CTheZones::TotalNumberOfZoneInfos * sizeof(CZoneInfo) +
        CTheZones::TotalNumberOfMapZones * sizeof(CZone) + 100 + 4;
    CHECK(g_saveBuf.size() == expected);
    g_loadPos = 0;
    CHECK(CTheZones::Load() == true);
    CHECK(g_loadPos == g_saveBuf.size());
    CHECK(CTheZones::m_CurrLevel == LEVEL_LASVEGAS);
    CHECK(CTheZones::TotalNumberOfNavigationZones == 3);
    CHECK(CTheZones::NavigationZoneArray[1].InfoLabel == Label("GROVE12"));
    CHECK(CTheZones::ZonesVisited[3][4] == 1);
    CHECK(CTheZones::ZonesRevealed == 7);

    if (failures == 0)
        std::printf("test_zones: all checks passed\n");
    return failures != 0;
}
