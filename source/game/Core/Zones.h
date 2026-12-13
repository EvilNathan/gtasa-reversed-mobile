#pragma once

#include "../../core/Types.h"
#include "Vector.h"  // CVector

// CTheZones / CZone / CZoneInfo — Core/zones.cpp (+ Save/Load in
// SaveLoad/savegame_overlay.cpp) in the original. All 24 ledger
// symbols reimplemented in Zones.cpp from the arm64 disassembly at
// 0x512068..0x5132BC and 0x57C930..0x57CCD8 of the locked target
// build (SHA-256 12527bfd...). Layout/enums from DWARF (Core/zones.h,
// Core/Game.h). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// NOTE (integration/dedupe, coordinator): GangWars.h already defines
// CZone/CZoneInfo with the same layout, GangWars.cpp declares
// CTheZones with pointer (not array) statics, World.h forward-
// declares eLevelName, Collision.h defines its own eLevelName, and
// FileLoader.cpp uses an asm-labelled CreateZone alias. Including
// this header next to those will need dedupe.

// DWARF zones.h:31 (TERAMATI values).
enum eZoneType : int32 {
    ZONE_NAVIGATION = 0,
    ZONE_LOCAL_NAVIGATION = 1,
    ZONE_INFORMATION = 2,
    ZONE_MAP = 3,
};

// DWARF Game.h:12 (TERAMATI values).
enum eLevelName : int32 {
    LEVEL_GENERIC = 0,
    LEVEL_LOSANGELES = 1,
    LEVEL_SANFRANCISCO = 2,
    LEVEL_LASVEGAS = 3,
    MAX_LEVELS = 4,
};

// CZoneInfo — DWARF zones.h:75, byte_size 0x11 (TERAMATI).
class CZoneInfo {
public:
    uint8 aGangStrengths[10];      // 0x00
    uint8 DealerStrength;          // 0x0A
    uint8 RadarRed;                // 0x0B
    uint8 RadarGreen;              // 0x0C
    uint8 RadarBlue;               // 0x0D
    uint8 RadarAlpha;              // 0x0E
    uint8 ZonePopulationType : 5;  // 0x0F bits 0..4
    uint8 RadarMode : 2;           // 0x0F bits 5..6
    uint8 bNoCops : 1;             // 0x0F bit 7
    uint8 ZonePopulationRace : 4;  // 0x10 bits 0..3
    uint8 m_pad10 : 4;             // 0x10 bits 4..7 (unnamed in DWARF)
};
VALIDATE_SIZE(CZoneInfo, 0x11);
VALIDATE_OFFSET(CZoneInfo, aGangStrengths, 0x0);
VALIDATE_OFFSET(CZoneInfo, DealerStrength, 0xA);
VALIDATE_OFFSET(CZoneInfo, RadarRed, 0xB);
VALIDATE_OFFSET(CZoneInfo, RadarAlpha, 0xE);

// CZone — DWARF zones.h:103, byte_size 0x20 (TERAMATI). Labels are
// 8-byte NUL-padded strings compared as uint64.
class CZone {
public:
    uint64 InfoLabel;     // 0x00
    uint64 TextLabel;     // 0x08
    int16 x1;             // 0x10
    int16 y1;             // 0x12
    int16 z1;             // 0x14
    int16 x2;             // 0x16
    int16 y2;             // 0x18
    int16 z2;             // 0x1A
    uint16 ZoneInfoIndex; // 0x1C
    uint8 ZoneType;       // 0x1E (eZoneType, stored as byte)
    uint8 Level;          // 0x1F (eLevelName, stored as byte)
};
VALIDATE_SIZE(CZone, 0x20);
VALIDATE_OFFSET(CZone, InfoLabel, 0x0);
VALIDATE_OFFSET(CZone, TextLabel, 0x8);
VALIDATE_OFFSET(CZone, x1, 0x10);
VALIDATE_OFFSET(CZone, x2, 0x16);
VALIDATE_OFFSET(CZone, ZoneInfoIndex, 0x1C);
VALIDATE_OFFSET(CZone, ZoneType, 0x1E);
VALIDATE_OFFSET(CZone, Level, 0x1F);

// CTheZones — DWARF zones.h:140, byte_size 1, all-static (TERAMATI).
// Bool8/bool8 in DWARF is uint8 here (same ABI/mangling).
class CTheZones {
public:
    static eLevelName m_CurrLevel;                    // 0xC1DE24
    static CZone NavigationZoneArray[380];            // 0xC19010
    static CZoneInfo ZoneInfoArray[380];              // 0xC1BFFC
    static uint16 TotalNumberOfNavigationZones;       // 0xC1BF90
    static uint16 TotalNumberOfZoneInfos;             // 0xC1D938
    static CZone MapZoneArray[39];                    // 0xC1D940
    static uint16 TotalNumberOfMapZones;              // 0xC1DE20
    static uint8 ZonesVisited[10][10];                // 0xC1BF92, bool8
    static uint32 ZonesRevealed;                      // 0xC1BFF8

    static void Init();                               // 0x512068
    static void InitZonesPopulationSettings();        // 0x5121EC
    static void Update();                             // 0x512228
    static void SetCurrentZoneAsUnlocked();           // 0x5122CC
    static void ResetZonesRevealed();                 // 0x512468
    static eLevelName GetLevelFromPosition(const CVector* pos); // 0x512498
    static uint8 GetCurrentZoneLockedOrUnlocked(float x, float y); // 0x512564
    static void CreateZone(char* name, eZoneType type, float x1, float y1,
                           float z1, float x2, float y2, float z2,
                           eLevelName level, char* text); // 0x5125D4
    static void AssignZoneInfoForThisZone(uint16 index);  // 0x512B50
    static void CheckZonesForOverlap();               // 0x512BF4, bare ret
    static uint8 ZoneIsEntirelyContainedWithinOtherZone(CZone* zone,
                                                        CZone* other); // 0x512BF8
    static void PostZoneCreation();                   // 0x512C68, bare ret
    static uint8 PointLiesWithinZone(const CVector* pos, CZone* zone); // 0x512C6C
    // Label is unsigned long long (DWARF UInt64 mangles as 'y').
    static uint8 DoesPointLieWithinZoneWithGivenName(const CVector* pos,
                                                     unsigned long long label,
                                                     eZoneType type); // 0x512D00
    static CZone* GetNavigationZone(uint16 index);    // 0x512EA8
    static int16 FindZoneByLabelAndReturnIndex(char* label,
                                               eZoneType type); // 0x512EBC
    static CZone* FindSmallestZoneForPosition(const CVector* pos,
                                              uint8 checkType); // 0x512F40
    static CZoneInfo* GetZoneInfo(const CVector* pos, CZone** zone); // 0x513034
    static void SetZoneRadarColours(int32 index, uint8 mode, uint8 red,
                                    uint8 green, uint8 blue); // 0x513094
    static void FillZonesWithGangColours(bool onlyIfActive); // 0x5130D4
    static CZone* GetMapZone(uint16 index);           // 0x513248
    static float Calc2DDistanceBetween2Zones(CZone* a, CZone* b); // 0x51325C
    static bool Save();                               // 0x57C930
    static bool Load();                               // 0x57CB58
};
VALIDATE_SIZE(CTheZones, 0x1);
