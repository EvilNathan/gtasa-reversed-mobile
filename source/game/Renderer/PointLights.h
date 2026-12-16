#pragma once

#include "../Core/Vector.h" // CVector (canonical)
#include "Sprite.h"         // CSprite, RwV3d, RwTexture (canonical)
#include "Weather.h"        // CWeather::Foggyness (canonical)

// CPointLights + CRegisteredPointLight — original in
// Renderer/PointLights.cpp (DWARF decl Renderer/PointLights.h:23
// CRegisteredPointLight size 0x38, :36 CPointLights size 0x01
// all-static). All 7 ledger CPointLights functions reimplemented
// in PointLights.cpp from the arm64 disassembly of the locked
// target at 0x6D5B80..0x6D68C0. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// DWARF also declares InitForFrame (PointLights.h:51) and
// RenderSmogEffect (:60), but neither symbol exists in the
// locked binary (nm, TERAMATI) and neither is a ledger row;
// they are declared only, not defined here. Their bodies /
// inlining in this build are BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Minimal local CPointLights copies live in Core/Entity.cpp,
//   Buildings/Building.cpp, Vehicles/Automobile.h,
//   Vehicles/Vehicle.cpp, Vehicles/Bike.h and
//   Control/TrafficLights.cpp (AddLight /
//   GenerateLightsAffectingObject / RemoveLightsAffectingObject
//   subsets, same mangling).
// - Renderer/Shadows.cpp reaches NumLights/aLights through
//   asm-label externals and reads entry +0x1C as a direction
//   vector and +0x32 as uint8; DWARF here says +0x1C..0x27 is
//   Red/Green/Blue and +0x32 is bool
//   bCastsShadowFromPlayerCarAndPed (TERAMATI). Its "dir"
//   zero-test is therefore a colour zero-test.
// - Core/Renderer.cpp, Objects/Object.cpp, Peds/Ped.cpp,
//   Core/Fire.cpp, Weapons/Weapon.cpp and
//   Weapons/Explosion.cpp reach the functions through asm
//   labels.
// - tests/collision_stubs.cpp weak-stubs AddLight,
//   GenerateLightsAffectingObject,
//   RemoveLightsAffectingObject, aLights and NumLights; the
//   strong definitions in PointLights.cpp win where the
//   mangling matches.
//
// Quirks preserved (TERAMATI, details in PointLights.cpp):
// - Init only clears the vertical-line cache; it does NOT
//   reset NumLights.
// - AddLight culls on x/y before the NumLights > 31 test and
//   on the full distance after it; colours fade only in the
//   outer quarter of (Range + 15).
// - GenerateLightsAffectingObject / GetLightMultiplier skip
//   types 3/4, treat type 2 as a pure multiplier, add
//   falloff*colour/3 per channel, and index with a sign-
//   extended int16 counter. The directional (type 1) factor
//   is max(-1 - 2*dot(dirNorm, Dir), 0).
// - RenderFogEffect returns early only for a running
//   cutscene; otherwise it always sets render states, inits
//   and flushes the sprite buffer, even with no lights. Its
//   grid bounds use trunc-then-mask arithmetic (not floor),
//   and the point/directional grids are checkerboarded.
// - ProcessVerticalLineUsingCache matches cache entries by
//   exact float equality and advances NextCachedValue with
//   the original mask arithmetic.

class CEntity; // Core/Entity.h (full layout there)

// CRegisteredPointLight (Renderer/PointLights.h:23, size 0x38).
struct CRegisteredPointLight {
    CVector Coors;        // 0x00
    CVector Dir;          // 0x0C
    float Range;          // 0x18
    float Red;            // 0x1C
    float Green;          // 0x20
    float Blue;           // 0x24
    CEntity* pCastingEntity; // 0x28
    uint8 Type;           // 0x30 (PLTYPE_*)
    uint8 FogEffect;      // 0x31 (FOGEFF_*)
    bool bCastsShadowFromPlayerCarAndPed; // 0x32
    uint8 pad33[5];       // 0x33 (never written, TERAMATI)
};
VALIDATE_SIZE(CRegisteredPointLight, 0x38);
VALIDATE_OFFSET(CRegisteredPointLight, Coors, 0x0);
VALIDATE_OFFSET(CRegisteredPointLight, Dir, 0xC);
VALIDATE_OFFSET(CRegisteredPointLight, Range, 0x18);
VALIDATE_OFFSET(CRegisteredPointLight, Red, 0x1C);
VALIDATE_OFFSET(CRegisteredPointLight, Green, 0x20);
VALIDATE_OFFSET(CRegisteredPointLight, Blue, 0x24);
VALIDATE_OFFSET(CRegisteredPointLight, pCastingEntity, 0x28);
VALIDATE_OFFSET(CRegisteredPointLight, Type, 0x30);
VALIDATE_OFFSET(CRegisteredPointLight, FogEffect, 0x31);
VALIDATE_OFFSET(CRegisteredPointLight, bCastsShadowFromPlayerCarAndPed,
                0x32);

class CPointLights {
public:
    // DWARF PointLights.h:40-41 (unnamed enums, values TERAMATI).
    enum {
        PLTYPE_POINTLIGHT = 0,
        PLTYPE_DIRECTIONAL = 1,
        PLTYPE_ANTILIGHT = 2,
        PLTYPE_ONLYFOGEFFECT_ALWAYS = 3,
        PLTYPE_ONLYFOGEFFECT = 4,
        PLTYPE_SMOG = 5,
    };
    enum {
        FOGEFF_OFF = 0,
        FOGEFF_ON = 1,
        FOGEFF_ALWAYS = 2,
    };

    // Statics (addresses TERAMATI via nm).
    static CRegisteredPointLight aLights[32]; // 0xCE9C20
    static int32 NumLights;                   // 0xCE9C18
    static CVector aCachedMapReads[32];       // 0xCEA320
    static float aCachedMapReadResults[32];   // 0xCEA4A0
    static int32 NextCachedValue;             // 0xCEA520

    // Clears the vertical-line cache and NextCachedValue only.
    static void Init(); // 0x6D5B80
    static void InitForFrame(); // DWARF only, no symbol (above)
    // Registers a light if within Range + 15 of the camera and
    // fewer than 32 are registered. Parameter names INFERENSI
    // from the stored fields (DWARF has no parameter names).
    static void AddLight(uint8 type, CVector pos, CVector dir,
                         float range, float red, float green,
                         float blue, uint8 fogEffect,
                         bool castsShadow, CEntity* entity);
    // 0x6D5BC4
    // Adds an extra directional light per affecting light,
    // accumulates *brightness (when non-null) and returns the
    // antilight multiplier.
    static float GenerateLightsAffectingObject(const CVector* pos,
                                               float* brightness,
                                               CEntity* entity);
    // 0x6D5CF8
    static void RemoveLightsAffectingObject(); // 0x6D6058
    // 1 + sum of falloff*colour/3, times the antilight ratio.
    static float GetLightMultiplier(const CVector* pos); // 0x6D5F28
    static void RenderFogEffect(); // 0x6D6068
    static void RenderSmogEffect(); // DWARF only, no symbol
    // Cached CWorld::ProcessVerticalLine ground height
    // (colPoint position z) 20 units below pos.
    static bool ProcessVerticalLineUsingCache(CVector pos,
                                              float* result);
    // 0x6D67A0
};
VALIDATE_SIZE(CPointLights, 0x1);
