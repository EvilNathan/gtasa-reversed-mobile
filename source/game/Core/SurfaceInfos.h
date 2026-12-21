#pragma once

#include "../../core/Types.h"
#include "../Collision/ColPrimitives.h" // CColPoint

// Surface table — original Core/SurfaceTable.cpp/.h (DWARF decl
// SurfaceTable.h:346). All 54 ledger symbols of SurfaceInfos_c
// reimplemented in SurfaceInfos.cpp from the arm64 disassembly at
// 0x4FFD70..0x501E6C of the locked target build. Status: reversed,
// NOT yet verified on device.
//
// ProcSurfaceInfo_c is a different original file
// (Objects/ProcObjects.cpp), so it is not part of this batch.

// bool8 (Core/dma.h:154, DWARF typedef of unsigned char). No repo
// header defines it yet; move to Types.h when another class needs it.
using bool8 = uint8;

// eSkidmarkType (Renderer/Skidmarks.h:28, DWARF). The loader
// stores these values directly (MUDDY=1 TERAMATI A/B batch63
// init; klaim lama swapped SANDY=1/MUDDY=2 keliru, batch64).
enum eSkidmarkType {
    SKIDMARKTYPE_DEFAULT = 0,
    SKIDMARKTYPE_MUDDY = 1,
    SKIDMARKTYPE_SANDY = 2,
    SKIDMARKTYPE_BLOODY = 3,
};

// SurfaceInfo_t (SurfaceTable.h:274, size 0xC). Bitfield order/widths
// from DWARF; positions cross-checked against every getter's ubfx
// (e.g. adhesionGroup = bits 0..2 of the word at +2, IsWater = bit
// 15, IsAudioTile = bit 50 of the qword at +2).
struct SurfaceInfo_t {
    int8 tyreGrip; // 0x00, grip * 10
    int8 wetMult;  // 0x01, wet multiplier * 100
    uint32 adhesionGroup : 3;
    uint32 skidmarkType : 2;
    uint32 frictionEffect : 3;
    uint32 bulletFx : 3;
    uint32 isSoftLanding : 1;
    uint32 isSeeThrough : 1;
    uint32 isShootThrough : 1;
    uint32 isSand : 1;
    uint32 isWater : 1;
    uint32 isShallowWater : 1;
    uint32 isBeach : 1;
    uint32 isSteepSlope : 1;
    uint32 isGlass : 1;
    uint32 isStairs : 1;
    uint32 isSkateable : 1;
    uint32 isPavement : 1;
    uint32 roughness : 2;
    uint32 flammability : 2;
    uint32 createsSparks : 1;
    uint32 cantSprintOn : 1;
    uint32 leavesFootsteps : 1;
    uint32 producesFootDust : 1;
    uint32 makesCarDirty : 1;
    uint32 makesCarClean : 1;
    uint32 createsWheelGrass : 1;
    uint32 createsWheelGravel : 1;
    uint32 createsWheelMud : 1;
    uint32 createsWheelDust : 1;
    uint32 createsWheelSand : 1;
    uint32 createsWheelSpray : 1;
    uint32 createsPlants : 1;
    uint32 createsObjects : 1;
    uint32 canClimb : 1;
    uint32 isAudioConcrete : 1;
    uint32 isAudioGrass : 1;
    uint32 isAudioSand : 1;
    uint32 isAudioGravel : 1;
    uint32 isAudioWood : 1;
    uint32 isAudioWater : 1;
    uint32 isAudioMetal : 1;
    uint32 isAudioLongGrass : 1;
    uint32 isAudioTile : 1;
};

VALIDATE_SIZE(SurfaceInfo_t, 0xC);
VALIDATE_OFFSET(SurfaceInfo_t, tyreGrip, 0x0);
VALIDATE_OFFSET(SurfaceInfo_t, wetMult, 0x1);

class SurfaceInfos_c {
public:
    // Private in the original (DWARF); public here like the other
    // reversed classes so VALIDATE_OFFSET can name them.
    float m_adhesiveLimitTable[36];       // 0x000, 6x6 adhesion groups
    SurfaceInfo_t m_surfaceInfos[209];    // 0x090

    SurfaceInfos_c();  // empty (0x4FFD70: single ret)
    ~SurfaceInfos_c(); // empty (0x4FFD74: single ret)

    // memset m_surfaceInfos only (the adhesive table is NOT cleared),
    // then the three loaders in order (0x4FFD78).
    void Init();
    // 179 names, ids 0..178 in table order; unknown name returns 0,
    // same as "DEFAULT" (0x5006F4).
    uint32 GetSurfaceIdFromName(char* name);

    int32 GetAdhesionGroup(uint32 surfaceId);
    float GetTyreGrip(uint32 surfaceId);
    // 1.0f + CWeather::WetRoads * (wetMult / 100.0f) (0x501ACC).
    float GetWetMultiplier(uint32 surfaceId);
    eSkidmarkType GetSkidmarkType(uint32 surfaceId);
    int32 GetFrictionEffect(uint32 surfaceId);
    int32 GetBulletFx(uint32 surfaceId);
    bool8 IsSoftLanding(uint32 surfaceId);
    bool8 IsSeeThrough(uint32 surfaceId);
    bool8 IsShootThrough(uint32 surfaceId);
    bool8 IsSand(uint32 surfaceId);
    bool8 IsWater(uint32 surfaceId);
    bool8 IsShallowWater(uint32 surfaceId);
    bool8 IsBeach(uint32 surfaceId);
    bool8 IsSteepSlope(uint32 surfaceId);
    bool8 IsGlass(uint32 surfaceId);
    bool8 IsStairs(uint32 surfaceId);
    bool8 IsSkateable(uint32 surfaceId);
    bool8 IsPavement(uint32 surfaceId);
    int32 GetRoughness(uint32 surfaceId);
    int32 GetFlammability(uint32 surfaceId);
    bool8 CreatesSparks(uint32 surfaceId);
    bool8 CantSprintOn(uint32 surfaceId);
    bool8 LeavesFootsteps(uint32 surfaceId);
    bool8 ProducesFootDust(uint32 surfaceId);
    bool8 MakesCarDirty(uint32 surfaceId);
    bool8 MakesCarClean(uint32 surfaceId);
    bool8 CreatesWheelGrass(uint32 surfaceId);
    bool8 CreatesWheelGravel(uint32 surfaceId);
    bool8 CreatesWheelMud(uint32 surfaceId);
    bool8 CreatesWheelDust(uint32 surfaceId);
    bool8 CreatesWheelSand(uint32 surfaceId);
    bool8 CreatesWheelSpray(uint32 surfaceId);
    bool8 CreatesPlants(uint32 surfaceId);
    bool8 CreatesObjects(uint32 surfaceId);
    bool8 CanClimb(uint32 surfaceId);
    bool8 IsAudioConcrete(uint32 surfaceId);
    bool8 IsAudioGrass(uint32 surfaceId);
    bool8 IsAudioSand(uint32 surfaceId);
    bool8 IsAudioGravel(uint32 surfaceId);
    bool8 IsAudioWood(uint32 surfaceId);
    bool8 IsAudioWater(uint32 surfaceId);
    bool8 IsAudioMetal(uint32 surfaceId);
    bool8 IsAudioLongGrass(uint32 surfaceId);
    bool8 IsAudioTile(uint32 surfaceId);

    // m_adhesiveLimitTable[groupB * 6 + groupA] where groupA/B are the
    // adhesion groups of colPoint.m_dataA/B surface types (0x501E34).
    float GetAdhesiveLimit(CColPoint& colPoint);

    // Private in the original (DWARF decl lines 424-426); public here
    // for the host tests, like the members above.
    void LoadAdhesiveLimits();    // data\surface.dat
    void LoadSurfaceInfos();      // data\surfinfo.dat
    void LoadSurfaceAudioInfos(); // data\surfaud.dat
};

VALIDATE_SIZE(SurfaceInfos_c, 0xA5C);
VALIDATE_OFFSET(SurfaceInfos_c, m_adhesiveLimitTable, 0x0);
VALIDATE_OFFSET(SurfaceInfos_c, m_surfaceInfos, 0x90);

// The one global instance (SurfaceTable.cpp:25, libGTASA+0xBD6B6C).
// Declared, not defined here: its definition belongs to the original
// TU's static init, which this batch does not reproduce.
extern SurfaceInfos_c g_surfaceInfos;
