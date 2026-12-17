#include "Zones.h"

#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>

// CTheZones — reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...), 0x512068..0x5132BC plus
// Save/Load at 0x57C930..0x57CCD8. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks are kept as-is and noted.
//
// External symbols are declared with their original mangled names;
// including this TU next to the real headers for those classes will
// need dedupe by the coordinator.

extern CVector ext_FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi"); // 0x4EFEA8
extern uint32 ext_CTimer_ms asm("_ZN6CTimer22m_snTimeInMillisecondsE");       // 0xBDC558
extern int32 ext_CGame_currArea asm("_ZN5CGame8currAreaE");                   // 0xBC2418
extern uint8 ext_bPlayerIsOffTheMap asm("_ZN11CTheScripts18bPlayerIsOffTheMapE"); // 0x9FF3A4
extern uint8 ext_CanPlayerStartAGangWarHere(CZoneInfo* info)
    asm("_ZN9CGangWars26CanPlayerStartAGangWarHereEP9CZoneInfo");             // 0x3D01E8
extern void ext_SaveDataToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");               // 0x575490
extern void ext_LoadDataFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");             // 0x575588
extern uint8 gaGangColoursR[10]; // 0x88BDD0, filled at runtime elsewhere
extern uint8 gaGangColoursG[10]; // 0x88BDDA
extern uint8 gaGangColoursB[10]; // 0x88BDE4

eLevelName CTheZones::m_CurrLevel;
CZone CTheZones::NavigationZoneArray[380];
CZoneInfo CTheZones::ZoneInfoArray[380];
uint16 CTheZones::TotalNumberOfNavigationZones;
uint16 CTheZones::TotalNumberOfZoneInfos;
CZone CTheZones::MapZoneArray[39];
uint16 CTheZones::TotalNumberOfMapZones;
uint8 CTheZones::ZonesVisited[10][10];
uint32 CTheZones::ZonesRevealed;

namespace {

// fcvtzs semantics: truncation toward zero, NaN -> 0, saturates.
int32 Fcvtzs(float v) {
    if (!(v < 2147483648.0f))
        return v != v ? 0 : INT_MAX;
    if (v < -2147483648.0f)
        return INT_MIN;
    return static_cast<int32>(v);
}

// Inclusive on every side (TERAMATI: b.lt/b.gt skip, b.le accept).
// NaN coordinates never lie within.
bool Within(const CVector* pos, const CZone* zone) {
    return pos->x >= zone->x1 && pos->x <= zone->x2 &&
           pos->y >= zone->y1 && pos->y <= zone->y2 &&
           pos->z >= zone->z1 && pos->z <= zone->z2;
}

// First map zone (from index 1) containing pos, else MapZoneArray[0].
// pos is not dereferenced when TotalNumberOfMapZones < 2.
CZone* MapZoneForPosition(const CVector* pos) {
    if (CTheZones::TotalNumberOfMapZones >= 2) {
        for (uint32 i = 1; i < CTheZones::TotalNumberOfMapZones; i++) {
            if (Within(pos, &CTheZones::MapZoneArray[i]))
                return &CTheZones::MapZoneArray[i];
        }
    }
    return &CTheZones::MapZoneArray[0];
}

// Clamp to [-2999, 2999], shift by 3000, divide by 600: grid 0..9.
// fminnm/fmaxnm and std::fmin/fmax both return the non-NaN operand.
int32 GridIndex(float v) {
    v = std::fmax(std::fmin(v, 2999.0f), -2999.0f);
    return Fcvtzs((v + 3000.0f) / 600.0f);
}

// In-place uppercase, length truncated to uint16 (TERAMATI quirk:
// a string of exactly 65536 chars is left untouched).
void UppercaseInPlace(char* s) {
    const uint32 len = static_cast<uint16>(std::strlen(s));
    for (uint32 i = 0; i < len; i++) {
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] = static_cast<char>(s[i] - 'a' + 'A');
    }
}

void FillZone(CZone* zone, const char* infoLabel, const char* textLabel,
              float x1, float y1, float z1, float x2, float y2, float z2,
              eLevelName level) {
    std::strcpy(reinterpret_cast<char*>(&zone->InfoLabel), infoLabel);
    std::strcpy(reinterpret_cast<char*>(&zone->TextLabel), textLabel);
    // Corners are normalised per axis; fminnm/fmaxnm drop NaN.
    zone->x1 = static_cast<int16>(Fcvtzs(std::fmin(x1, x2)));
    zone->y1 = static_cast<int16>(Fcvtzs(std::fmin(y1, y2)));
    zone->z1 = static_cast<int16>(Fcvtzs(std::fmin(z1, z2)));
    zone->x2 = static_cast<int16>(Fcvtzs(std::fmax(x1, x2)));
    zone->y2 = static_cast<int16>(Fcvtzs(std::fmax(y1, y2)));
    zone->z2 = static_cast<int16>(Fcvtzs(std::fmax(z1, z2)));
    zone->Level = static_cast<uint8>(level);
}

} // namespace

void CTheZones::InitZonesPopulationSettings() { // 0x5121EC
    for (int32 i = 0; i < 380; i++) {
        CZoneInfo& info = ZoneInfoArray[i];
        std::memset(info.aGangStrengths, 0, sizeof(info.aGangStrengths));
        info.DealerStrength = 0;
        // RadarRed/Green/Blue/Alpha are NOT reset (TERAMATI quirk).
        info.ZonePopulationType = 5;
        info.RadarMode = 0;
        info.bNoCops = 0;
        info.ZonePopulationRace = 15; // m_pad10 nibble preserved
    }
}

void CTheZones::Init() { // 0x512068
    // TERAMATI (r4 the_zones Init @63 orig=01 rev=00; disasm
    // 0x512084): the clear loops write bytes 0x00..0x1E only, so
    // each zone's Level byte (0x1F) survives Init (nav[0]/map[0]
    // Level is set explicitly below).
    uint8 navLevels[380];
    for (int32 i = 0; i < 380; i++)
        navLevels[i] = NavigationZoneArray[i].Level;
    std::memset(NavigationZoneArray, 0, sizeof(NavigationZoneArray));
    for (int32 i = 0; i < 380; i++)
        NavigationZoneArray[i].Level = navLevels[i];
    InitZonesPopulationSettings(); // inlined in the original
    TotalNumberOfNavigationZones = 1;
    TotalNumberOfZoneInfos = 1;
    ZonesRevealed = 0;
    std::memset(ZonesVisited, 0, sizeof(ZonesVisited));

    CZone& nav = NavigationZoneArray[0];
    std::strcpy(reinterpret_cast<char*>(&nav.InfoLabel), "SAN_AND");
    std::strcpy(reinterpret_cast<char*>(&nav.TextLabel), "SAN_AND");
    nav.x1 = -3000; nav.y1 = -3000; nav.z1 = -2000;
    nav.x2 = 3000;  nav.y2 = 3000;  nav.z2 = 2000;
    nav.ZoneInfoIndex = 0;
    nav.ZoneType = ZONE_NAVIGATION;
    nav.Level = LEVEL_GENERIC;

    m_CurrLevel = LEVEL_GENERIC;

    for (int32 i = 0; i < 39; i++) {
        uint8 level = MapZoneArray[i].Level; // survives, see above
        std::memset(&MapZoneArray[i], 0, sizeof(CZone));
        MapZoneArray[i].ZoneType = ZONE_MAP;
        MapZoneArray[i].Level = level;
    }
    TotalNumberOfMapZones = 1;

    CZone& map = MapZoneArray[0];
    std::strcpy(reinterpret_cast<char*>(&map.InfoLabel), "THEMAP");
    std::strcpy(reinterpret_cast<char*>(&map.TextLabel), "THEMAP");
    map.x1 = -3000; map.y1 = -3000; map.z1 = -2000;
    map.x2 = 3000;  map.y2 = 3000;  map.z2 = 2000;
    map.Level = LEVEL_GENERIC; // ZoneType stays ZONE_MAP, index 0
}

void CTheZones::Update() { // 0x512228
    // Guard-variable static, initialised on first call (TERAMATI).
    static int32 CountSeconds =
        static_cast<int32>(ext_CTimer_ms - 5000);
    if (ext_CGame_currArea != 0) {
        CountSeconds = static_cast<int32>(ext_CTimer_ms);
        return;
    }
    if (ext_CTimer_ms - static_cast<uint32>(CountSeconds) >= 5001) {
        SetCurrentZoneAsUnlocked();
        CountSeconds = static_cast<int32>(ext_CTimer_ms);
    }
}

void CTheZones::SetCurrentZoneAsUnlocked() { // 0x5122CC
    const CVector pos = ext_FindPlayerCoors(-1);
    m_CurrLevel = static_cast<eLevelName>(MapZoneForPosition(&pos)->Level);
    if (ext_bPlayerIsOffTheMap != 0 || ext_CGame_currArea != 0)
        return;
    const int32 ix = GridIndex(pos.x);
    const int32 iy = GridIndex(pos.y);
    if (ZonesVisited[ix][9 - iy] != 0)
        return;
    // Store index is masked to a byte in the original (TERAMATI);
    // unreachable difference after clamping, kept anyway.
    ZonesVisited[ix][(9 - iy) & 0xFF] = 1;
    ZonesRevealed++;
}

void CTheZones::ResetZonesRevealed() { // 0x512468
    ZonesRevealed = 0;
    std::memset(ZonesVisited, 0, sizeof(ZonesVisited));
}

eLevelName CTheZones::GetLevelFromPosition(const CVector* pos) { // 0x512498
    return static_cast<eLevelName>(MapZoneForPosition(pos)->Level);
}

uint8 CTheZones::GetCurrentZoneLockedOrUnlocked(float x, float y) { // 0x512564
    return ZonesVisited[GridIndex(x)][9 - GridIndex(y)] != 0;
}

void CTheZones::CreateZone(char* name, eZoneType type, float x1, float y1,
                           float z1, float x2, float y2, float z2,
                           eLevelName level, char* text) { // 0x5125D4
    // Both caller strings are uppercased in place (TERAMATI quirk),
    // info label copied before text is touched (aliasing order).
    char infoLabel[8];
    char textLabel[8];
    UppercaseInPlace(name);
    std::strncpy(infoLabel, name, 7);
    infoLabel[7] = '\0';
    UppercaseInPlace(text);
    std::strncpy(textLabel, text, 7);
    textLabel[7] = '\0';

    if (static_cast<uint32>(type) < 2) { // ZONE_NAVIGATION / LOCAL
        CZone* zone = &NavigationZoneArray[TotalNumberOfNavigationZones];
        FillZone(zone, infoLabel, textLabel, x1, y1, z1, x2, y2, z2, level);
        zone->ZoneType = static_cast<uint8>(type);
        AssignZoneInfoForThisZone(TotalNumberOfNavigationZones);
        TotalNumberOfNavigationZones++;
    } else if (type == ZONE_MAP) {
        CZone* zone = &MapZoneArray[TotalNumberOfMapZones];
        FillZone(zone, infoLabel, textLabel, x1, y1, z1, x2, y2, z2, level);
        zone->ZoneType = ZONE_MAP;
        // ZoneInfoIndex is NOT set here (TERAMATI quirk).
        TotalNumberOfMapZones++;
    }
    // ZONE_INFORMATION and out-of-range types create nothing, but the
    // strings above were still uppercased.
}

void CTheZones::AssignZoneInfoForThisZone(uint16 index) { // 0x512B50
    // Literal loop structure of the original: reaching i == index
    // without an earlier label match never advances i (TERAMATI
    // quirk). CreateZone passes index == TotalNumberOfNavigationZones,
    // so i exits by count first; direct calls must match earlier.
    uint32 i = 0;
    bool found = false;
    for (;;) {
        if (found)
            break;
        if (static_cast<uint16>(i) >= TotalNumberOfNavigationZones)
            break;
        if (static_cast<uint16>(i) == index)
            continue; // hangs in the original too, see above
        found = NavigationZoneArray[static_cast<uint16>(i)].InfoLabel ==
                NavigationZoneArray[index].InfoLabel;
        if (!found)
            i++;
    }
    if (found) {
        NavigationZoneArray[index].ZoneInfoIndex =
            NavigationZoneArray[static_cast<uint16>(i)].ZoneInfoIndex;
    } else {
        NavigationZoneArray[index].ZoneInfoIndex = TotalNumberOfZoneInfos;
        TotalNumberOfZoneInfos++;
    }
}

void CTheZones::CheckZonesForOverlap() {} // 0x512BF4, bare ret

uint8 CTheZones::ZoneIsEntirelyContainedWithinOtherZone(CZone* zone,
                                                        CZone* other) { // 0x512BF8
    return zone->x1 >= other->x1 && zone->x2 <= other->x2 &&
           zone->y1 >= other->y1 && zone->y2 <= other->y2 &&
           zone->z1 >= other->z1 && zone->z2 <= other->z2;
}

void CTheZones::PostZoneCreation() {} // 0x512C68, bare ret

uint8 CTheZones::PointLiesWithinZone(const CVector* pos, CZone* zone) { // 0x512C6C
    return Within(pos, zone);
}

uint8 CTheZones::DoesPointLieWithinZoneWithGivenName(const CVector* pos,
                                                     unsigned long long label,
                                                     eZoneType type) { // 0x512D00
    // The zone's own ZoneType field is never checked (TERAMATI):
    // type selects which label to compare, nothing else.
    if (type != ZONE_NAVIGATION && type != ZONE_INFORMATION)
        return 0;
    for (uint32 i = 0; i < TotalNumberOfNavigationZones; i++) {
        CZone* zone = &NavigationZoneArray[i];
        const uint64 zoneLabel =
            type == ZONE_INFORMATION ? zone->InfoLabel : zone->TextLabel;
        if (zoneLabel == label && Within(pos, zone))
            return 1;
    }
    return 0;
}

CZone* CTheZones::GetNavigationZone(uint16 index) { // 0x512EA8
    return &NavigationZoneArray[index];
}

int16 CTheZones::FindZoneByLabelAndReturnIndex(char* label,
                                               eZoneType type) { // 0x512EBC
    // strcpy into an 8-byte buffer: labels over 7 chars overflow it
    // in the original (TERAMATI quirk, kept).
    char buf[8] = {};
    std::strcpy(buf, label);
    if (type != ZONE_INFORMATION)
        return -1;
    uint64 wanted;
    std::memcpy(&wanted, buf, sizeof(wanted));
    for (uint32 i = 0; i < TotalNumberOfNavigationZones; i++) {
        if (NavigationZoneArray[i].InfoLabel == wanted)
            return static_cast<int16>(i);
    }
    return -1;
}

CZone* CTheZones::FindSmallestZoneForPosition(const CVector* pos,
                                              uint8 checkType) { // 0x512F40
    CZone* best = &NavigationZoneArray[0];
    if (TotalNumberOfNavigationZones < 2)
        return best;
    // "Size" is (x2-x1)+(y2-y1), compared unsigned (TERAMATI).
    uint32 bestSize = static_cast<uint32>((best->x2 - best->x1) +
                                          (best->y2 - best->y1));
    for (uint32 i = 1; i < TotalNumberOfNavigationZones; i++) {
        CZone* zone = &NavigationZoneArray[i];
        if (checkType != 0 && zone->ZoneType != ZONE_NAVIGATION)
            continue;
        if (!Within(pos, zone))
            continue;
        const uint32 size = static_cast<uint32>((zone->x2 - zone->x1) +
                                                (zone->y2 - zone->y1));
        if (size < bestSize) {
            bestSize = size;
            best = zone;
        }
    }
    return best; // NavigationZoneArray[0] even if pos is outside it
}

CZoneInfo* CTheZones::GetZoneInfo(const CVector* pos, CZone** zone) { // 0x513034
    CZone* found = FindSmallestZoneForPosition(pos, 0);
    if (found != nullptr) {
        if (zone != nullptr)
            *zone = found;
        return &ZoneInfoArray[found->ZoneInfoIndex];
    }
    // Unreachable while NavigationZoneArray is a real array, but the
    // branch exists in the original (TERAMATI).
    if (zone != nullptr)
        *zone = &NavigationZoneArray[0];
    return &ZoneInfoArray[0];
}

void CTheZones::SetZoneRadarColours(int32 index, uint8 mode, uint8 red,
                                    uint8 green, uint8 blue) { // 0x513094
    CZoneInfo& info = ZoneInfoArray[NavigationZoneArray[
        static_cast<uint16>(index)].ZoneInfoIndex];
    info.RadarRed = red;
    info.RadarGreen = green;
    info.RadarBlue = blue; // RadarAlpha untouched
    info.RadarMode = mode; // bitfield keeps 2 bits
}

void CTheZones::FillZonesWithGangColours(bool onlyIfActive) { // 0x5130D4
    // Parameter name is INFERENSI: true skips the gang-war check and
    // forces RadarMode 0. Only gangs 0..2 contribute (TERAMATI).
    for (int32 i = 0; i < TotalNumberOfZoneInfos; i++) {
        CZoneInfo& info = ZoneInfoArray[i];
        const uint32 s0 = info.aGangStrengths[0];
        const uint32 s1 = info.aGangStrengths[1];
        const uint32 s2 = info.aGangStrengths[2];
        const uint32 total = s0 + s1 + s2;
        const uint32 red = gaGangColoursR[0] * s0 + gaGangColoursR[1] * s1 +
                           gaGangColoursR[2] * s2;
        const uint32 green = gaGangColoursG[0] * s0 + gaGangColoursG[1] * s1 +
                             gaGangColoursG[2] * s2;
        const uint32 blue = gaGangColoursB[0] * s0 + gaGangColoursB[1] * s1 +
                            gaGangColoursB[2] * s2;

        info.RadarMode =
            (total != 0 && !onlyIfActive &&
             ext_CanPlayerStartAGangWarHere(&info) != 0)
                ? 1
                : 0;

        uint32 alpha = total * 3;
        if (alpha >= 120)
            alpha = 120;
        if (total != 0 && alpha <= 55)
            alpha = 55;
        info.RadarAlpha = static_cast<uint8>(alpha);

        const uint32 divisor = total > 1 ? total : 1;
        info.RadarRed = static_cast<uint8>(red / divisor);
        info.RadarGreen = static_cast<uint8>(green / divisor);
        info.RadarBlue = static_cast<uint8>(blue / divisor);
    }
}

CZone* CTheZones::GetMapZone(uint16 index) { // 0x513248
    return &MapZoneArray[index];
}

float CTheZones::Calc2DDistanceBetween2Zones(CZone* a, CZone* b) { // 0x51325C
    // Gap between the rectangles per axis, 0 when they overlap.
    float dx = 0.0f;
    if (a->x1 > b->x2)
        dx = static_cast<float>(a->x1 - b->x2);
    else if (b->x1 > a->x2)
        dx = static_cast<float>(b->x1 - a->x2);
    float dy = 0.0f;
    if (a->y1 > b->y2)
        dy = static_cast<float>(a->y1 - b->y2);
    else if (b->y1 > a->y2)
        dy = static_cast<float>(b->y1 - a->y2);
    return std::sqrt(std::fma(dx, dx, dy * dy));
}

namespace {

// Save copies each block through malloc/free (TERAMATI), except
// ZonesVisited which is written directly.
void SaveBlock(const void* data, int32 size) {
    void* buf = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(buf, data, static_cast<std::size_t>(size));
    ext_SaveDataToWorkBuffer(buf, size);
    std::free(buf);
}

} // namespace

bool CTheZones::Save() { // 0x57C930
    SaveBlock(&m_CurrLevel, 4);
    SaveBlock(&TotalNumberOfNavigationZones, 2);
    SaveBlock(&TotalNumberOfZoneInfos, 2);
    SaveBlock(&TotalNumberOfMapZones, 2);
    for (uint32 i = 0; i < TotalNumberOfNavigationZones; i++)
        SaveBlock(&NavigationZoneArray[i], sizeof(CZone));
    for (uint32 i = 0; i < TotalNumberOfZoneInfos; i++)
        SaveBlock(&ZoneInfoArray[i], sizeof(CZoneInfo));
    for (uint32 i = 0; i < TotalNumberOfMapZones; i++)
        SaveBlock(&MapZoneArray[i], sizeof(CZone));
    ext_SaveDataToWorkBuffer(ZonesVisited, sizeof(ZonesVisited));
    SaveBlock(&ZonesRevealed, 4);
    return true;
}

bool CTheZones::Load() { // 0x57CB58
    Init();
    ext_LoadDataFromWorkBuffer(&m_CurrLevel, 4);
    ext_LoadDataFromWorkBuffer(&TotalNumberOfNavigationZones, 2);
    ext_LoadDataFromWorkBuffer(&TotalNumberOfZoneInfos, 2);
    ext_LoadDataFromWorkBuffer(&TotalNumberOfMapZones, 2);
    for (uint32 i = 0; i < TotalNumberOfNavigationZones; i++)
        ext_LoadDataFromWorkBuffer(&NavigationZoneArray[i], sizeof(CZone));
    for (uint32 i = 0; i < TotalNumberOfZoneInfos; i++)
        ext_LoadDataFromWorkBuffer(&ZoneInfoArray[i], sizeof(CZoneInfo));
    for (uint32 i = 0; i < TotalNumberOfMapZones; i++)
        ext_LoadDataFromWorkBuffer(&MapZoneArray[i], sizeof(CZone));
    ext_LoadDataFromWorkBuffer(ZonesVisited, sizeof(ZonesVisited));
    ext_LoadDataFromWorkBuffer(&ZonesRevealed, 4);
    return true;
}
