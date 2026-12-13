#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CCullZones / CAttributeZone / CMirrorAttributeZone / CZoneDef —
// Renderer/zonecull.cpp in the original. All 21 CCullZones ledger
// symbols reimplemented in CullZones.cpp from the arm64 disassembly
// at 0x6F3B70..0x6F45A4 of the locked target build
// (SHA-256 12527bfd...). Layout/statics from DWARF (Renderer/zonecull.h).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// NOTE (integration/dedupe, coordinator): several TUs already declare
// partial CCullZones classes or asm-labelled aliases for these symbols
// (Core/Physical.h, Core/PlayerInfo.cpp, Vehicles/Automobile.h, ...).
// Including this header next to those will need dedupe. The 3 CZoneDef
// ledger symbols (FindCenter/FindBoundingBox/IsPointWithin) are a
// separate class and are NOT defined here; IsPointWithin is inlined
// in the original CCullZones functions and replicated internally.

// CZoneDef — DWARF zonecull.h:42, byte_size 0x10 (TERAMATI).
// A parallelogram: Corner + Vec1/Vec2 edges, z in (MinZ, MaxZ) strict.
class CZoneDef {
public:
    int16 CornerX; // 0x00
    int16 CornerY; // 0x02
    int16 Vec1X;   // 0x04
    int16 Vec1Y;   // 0x06
    int16 Vec2X;   // 0x08
    int16 Vec2Y;   // 0x0A
    int16 MinZ;    // 0x0C
    int16 MaxZ;    // 0x0E

    // Declared from DWARF only; not defined in this TU (see above).
    bool IsPointWithin(CVector pos);                  // 0x6F3E68
    CVector FindCenter();                             // 0x6F3D40
    void FindBoundingBox(CVector* min, CVector* max); // 0x6F3DB4
};
VALIDATE_SIZE(CZoneDef, 0x10);
VALIDATE_OFFSET(CZoneDef, CornerX, 0x0);
VALIDATE_OFFSET(CZoneDef, Vec1X, 0x4);
VALIDATE_OFFSET(CZoneDef, Vec2X, 0x8);
VALIDATE_OFFSET(CZoneDef, MinZ, 0xC);
VALIDATE_OFFSET(CZoneDef, MaxZ, 0xE);

// CAttributeZone — DWARF zonecull.h:63, byte_size 0x12 (TERAMATI).
// Flags is signed: FindAttributes sign-extends it into the result.
class CAttributeZone {
public:
    CZoneDef ZoneDef; // 0x00
    int16 Flags;      // 0x10
};
VALIDATE_SIZE(CAttributeZone, 0x12);
VALIDATE_OFFSET(CAttributeZone, ZoneDef, 0x0);
VALIDATE_OFFSET(CAttributeZone, Flags, 0x10);

// CMirrorAttributeZone — DWARF zonecull.h:87, byte_size 0x18 (TERAMATI).
class CMirrorAttributeZone {
public:
    CZoneDef ZoneDef;   // 0x00
    float MirrorV;      // 0x10
    int8 MirrorNormalX; // 0x14, normal * 100 truncated
    int8 MirrorNormalY; // 0x15
    int8 MirrorNormalZ; // 0x16
    int8 Flags;         // 0x17
};
VALIDATE_SIZE(CMirrorAttributeZone, 0x18);
VALIDATE_OFFSET(CMirrorAttributeZone, ZoneDef, 0x0);
VALIDATE_OFFSET(CMirrorAttributeZone, MirrorV, 0x10);
VALIDATE_OFFSET(CMirrorAttributeZone, MirrorNormalX, 0x14);
VALIDATE_OFFSET(CMirrorAttributeZone, Flags, 0x17);

// CCullZones — DWARF zonecull.h:102, byte_size 1, all-static (TERAMATI).
class CCullZones {
public:
    static int32 NumAttributeZones;       // 0xD21960
    static int32 NumMirrorAttributeZones; // 0xD21964
    static int32 NumTunnelAttributeZones; // 0xD21968
    static int32 CurrentFlags_Camera;     // 0xD2196C
    static int32 CurrentFlags_Player;     // 0xD21970
    static bool bRenderCullzones;         // 0xD21974
    static bool bMilitaryZonesDisabled;   // 0xD21975
    static CAttributeZone aAttributeZones[1300];          // 0xD21976
    static CAttributeZone aTunnelAttributeZones[40];      // 0xD274DE
    static CMirrorAttributeZone aMirrorAttributeZones[72]; // 0xD277B0

    static void Init();   // 0x6F3B70
    static void Update(); // 0x6F3B98
    static int32 FindAttributesForCoors(CVector pos);       // 0x6F3C44
    static int32 FindTunnelAttributesForCoors(CVector pos); // 0x6F3F28
    static CMirrorAttributeZone* FindMirrorAttributesForCoors(CVector pos); // 0x6F4024
    static CAttributeZone* FindZoneWithStairsAttributeForPlayer();          // 0x6F410C
    // Float order (TERAMATI from stores): half-Vec1 x/y, MinZ,
    // half-Vec2 x/y, MaxZ. Corner = pos - halfVec1 - halfVec2.
    // AddCullZone's trailing int16 is never read (quirk, name
    // BELUM TERBUKTI). No bounds check on any count (quirk).
    static void AddCullZone(const CVector& pos, float halfVec1X,
                            float halfVec1Y, float minZ, float halfVec2X,
                            float halfVec2Y, float maxZ, uint16 flags,
                            int16 unused); // 0x6F4210
    static void AddTunnelAttributeZone(const CVector& pos, float halfVec1X,
                                       float halfVec1Y, float minZ,
                                       float halfVec2X, float halfVec2Y,
                                       float maxZ, uint16 flags); // 0x6F4354
    static void AddMirrorAttributeZone(const CVector& pos, float halfVec1X,
                                       float halfVec1Y, float minZ,
                                       float halfVec2X, float halfVec2Y,
                                       float maxZ, uint16 flags,
                                       float mirrorV, float normalX,
                                       float normalY, float normalZ); // 0x6F43E8
    static bool CamCloseInForPlayer();          // 0x6F44B4, Player bit 0
    static bool CamStairsForPlayer();           // 0x6F44C8, Player bit 1
    static bool Cam1stPersonForPlayer();        // 0x6F44DC, Player bit 2
    static bool NoPolice();                     // 0x6F44F0, Player bit 4
    static bool PoliceAbandonCars();            // 0x6F4504, Player bit 8
    static bool InRoomForAudio();               // 0x6F4518, Camera bit 9
    static bool FewerCars();                    // 0x6F452C, Player bit 15
    static bool FewerPeds();                    // 0x6F4540, Player bit 10
    static bool DoINeedToLoadCollision();       // 0x6F4554, Player bit 6
    static bool CamNoRain();                    // 0x6F4568, Camera bit 3
    static bool PlayerNoRain();                 // 0x6F457C, Player bit 3
    static bool DoExtraAirResistanceForPlayer(); // 0x6F4590, Player bit 14
};
VALIDATE_SIZE(CCullZones, 0x1);
