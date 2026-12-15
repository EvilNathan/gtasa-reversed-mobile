#pragma once

#include "../Core/Vector.h" // CVector (canonical)
#include "Sprite.h"         // CSprite, RwV3d, RwRGBA, RwTexture (canonical)

// CCoronas + CRegisteredCorona + CFlareDefinition — original in
// Renderer/Coronas.cpp (DWARF decl Renderer/Coronas.h:29/40/87,
// CCoronas size 0x01 all-static, CRegisteredCorona size 0x50,
// CFlareDefinition size 0x14). All 11 ledger CCoronas functions
// reimplemented in Coronas.cpp from the arm64 disassembly of the
// locked target at 0x6C5BE0..0x6C7844. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// CRegisteredCorona::Update (0x6C59AC) is a separate ledger class
// and is only declared here; CCoronas::Update calls it as an
// external. The same-TU free helpers FadeVectorLocation
// (0x6C68F0) and GetDayNightBalance (0x6C7844) are also separate
// ledger rows and are not defined here (the former is inlined
// into RenderSunReflection in this build, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp carries a minimal local CCoronas (only the
//   texture RegisterCorona overload + `static char aCoronas[]`);
//   its parameter names are shifted against the fields actually
//   stored (see RegisterCorona below) and its aCoronas type
//   differs from CRegisteredCorona[64] here.
// - Renderer/Clouds.cpp declares gpCoronaTexture as an asm-label
//   external and MoonSize/SunBlockedByClouds as uint8 asm-label
//   externals; Weapons/Weapon.cpp declares MoonSize as int32.
//   DWARF here: MoonSize is UInt32, SunBlockedByClouds is bool.
// - Core/TimeCycle.cpp reaches LightsMult through an asm label.
// - Core/Game.cpp reaches Init/Shutdown/Update/DoSunAndMoon
//   through EXT asm-label declarations.
// - tests/collision_stubs.cpp weak-stubs both RegisterCorona
//   overloads (one with the host `unsigned long` mangling),
//   aCoronas, gpCoronaTexture, MoonSize, Init, Shutdown,
//   Update and DoSunAndMoon; the strong definitions in
//   Coronas.cpp win where the mangling matches.
//
// Quirks preserved (TERAMATI, details in Coronas.cpp):
// - RegisterCorona's 4th uint8 after the texture is never read;
//   the float/bool parameters store into fields whose names do
//   not match the PC parameter names (normalAngle, neonFade,
//   pullTowardsCam, fadeSpeed...), and the bool before fadeSpeed
//   initialises a new slot's FadedIntensity to 0xFF or 0.
// - RegisterCorona stores the untransformed local position;
//   the entity matrix is only used for the range test. An id of
//   0 matches the first empty slot. The range test is 2D.
// - Render dereferences a null flare definition for FlareType
//   values other than 1/2 (after setting render states and
//   calling rand), and the headlight flare pass re-checks
//   HeadLightsFlareDef[0].Sprite even for sun flares.
// - RenderReflections has no train-matrix special case (Render
//   does), and with WetRoads <= 0 it only clears the
//   height-valid bits. RenderSunReflection's strip vertex
//   spacing grows by 72 per segment (byte-offset counter reused
//   as a distance, TERAMATI).

class CEntity; // Core/Entity.h (full layout there)

// CFlareDefinition (Renderer/Coronas.h:29, size 0x14). The loop
// terminator is Sprite == 0; the last table entry carries
// 255 multipliers with Sprite 0 (TERAMATI, .data).
struct CFlareDefinition {
    float Position;     // 0x00
    float Size;         // 0x04
    int16 RedMult;      // 0x08
    int16 GreenMult;    // 0x0A
    int16 BlueMult;     // 0x0C
    int16 IntensityMult;// 0x0E
    int16 Sprite;       // 0x10
    int16 pad12;        // 0x12
};
VALIDATE_SIZE(CFlareDefinition, 0x14);
VALIDATE_OFFSET(CFlareDefinition, Position, 0x0);
VALIDATE_OFFSET(CFlareDefinition, RedMult, 0x8);
VALIDATE_OFFSET(CFlareDefinition, Sprite, 0x10);

// Flare tables (Coronas.cpp:139ff, .data TERAMATI).
extern CFlareDefinition SunFlareDef[27];        // 0x88DFFC
extern CFlareDefinition HeadLightsFlareDef[27]; // 0x88E218
// Corona sprite textures (Coronas.cpp:80); index by the
// RegisterCorona type overload / FlareType sprite slot.
extern RwTexture* gpCoronaTexture[10]; // 0xCC6A18

// CRegisteredCorona (Renderer/Coronas.h:40, size 0x50).
// Bitfield order TERAMATI from tbz/tbnz masks: byte 0x40 bit0
// LOSCheck, bit1 OffScreen; byte 0x42 bit0 NeonFade, bit1
// OnlyFromBelow, bit2 bHasValidHeightAboveGround, bit3
// WhiteCore, bit4 bIsAttachedToEntity.
class CRegisteredCorona {
public:
    CVector Coordinates;        // 0x00
    uint8 pad0C[4];             // 0x0C
    unsigned long long Identifier; // 0x10 (u_native)
    RwTexture* pTex;            // 0x18
    float Size;                 // 0x20
    float NormalAngle;          // 0x24
    float Range;                // 0x28
    float PullTowardsCam;       // 0x2C
    float HeightAboveGround;    // 0x30
    float FadeSpeed;            // 0x34
    uint8 Red;                  // 0x38
    uint8 Green;                // 0x39
    uint8 Blue;                 // 0x3A
    uint8 Intensity;            // 0x3B
    uint8 FadedIntensity;       // 0x3C
    uint8 RegisteredThisFrame;  // 0x3D
    uint8 FlareType;            // 0x3E
    uint8 ReflectionType;       // 0x3F
    uint8 LOSCheck : 1;         // 0x40 bit0
    uint8 OffScreen : 1;        // 0x40 bit1
    uint8 flags40pad : 6;       // 0x40 bits2-7 (preserved)
    uint8 JustCreated;          // 0x41
    uint8 NeonFade : 1;         // 0x42 bit0
    uint8 OnlyFromBelow : 1;    // 0x42 bit1
    uint8 bHasValidHeightAboveGround : 1; // 0x42 bit2
    uint8 WhiteCore : 1;        // 0x42 bit3
    uint8 bIsAttachedToEntity : 1;        // 0x42 bit4
    uint8 flags42pad : 3;       // 0x42 bits5-7 (preserved)
    uint8 pad43[5];             // 0x43
    CEntity* pEntityAttachedTo; // 0x48

    void Update(); // 0x6C59AC, external (separate ledger class)
};
VALIDATE_SIZE(CRegisteredCorona, 0x50);
VALIDATE_OFFSET(CRegisteredCorona, Coordinates, 0x0);
VALIDATE_OFFSET(CRegisteredCorona, Identifier, 0x10);
VALIDATE_OFFSET(CRegisteredCorona, pTex, 0x18);
VALIDATE_OFFSET(CRegisteredCorona, Size, 0x20);
VALIDATE_OFFSET(CRegisteredCorona, NormalAngle, 0x24);
VALIDATE_OFFSET(CRegisteredCorona, Range, 0x28);
VALIDATE_OFFSET(CRegisteredCorona, PullTowardsCam, 0x2C);
VALIDATE_OFFSET(CRegisteredCorona, HeightAboveGround, 0x30);
VALIDATE_OFFSET(CRegisteredCorona, FadeSpeed, 0x34);
VALIDATE_OFFSET(CRegisteredCorona, Red, 0x38);
VALIDATE_OFFSET(CRegisteredCorona, Intensity, 0x3B);
VALIDATE_OFFSET(CRegisteredCorona, FadedIntensity, 0x3C);
VALIDATE_OFFSET(CRegisteredCorona, FlareType, 0x3E);
VALIDATE_OFFSET(CRegisteredCorona, ReflectionType, 0x3F);
VALIDATE_OFFSET(CRegisteredCorona, JustCreated, 0x41);
VALIDATE_OFFSET(CRegisteredCorona, pEntityAttachedTo, 0x48);

class CCoronas {
public:
    // Statics (addresses/initial values TERAMATI via nm/.data).
    static float LightsMult;   // 0x88DFF0, init 1.0f
    static float ScreenMult;   // 0x88DFF4, init 1.0f
    static float SunScreenX;   // 0xCC6A68
    static float SunScreenY;   // 0xCC6A6C
    static bool SunBlockedByClouds; // 0xCC6A70
    static int32 bChangeBrightnessImmediately; // 0xCC6A74
    static uint32 MoonSize;    // 0x88DFF8, init 3 (UInt32 DWARF)
    static int32 NumCoronas;   // 0xCC6A78
    static CRegisteredCorona aCoronas[64]; // 0xCC6A80

    // ScreenMult ramps toward 1; camera look-direction flags
    // (active cam bytes +0x17F/+0x180/+0x181, names BELUM
    // TERBUKTI) feed LastCamLook/bChangeBrightnessImmediately;
    // then every registered corona updates.
    static void Update(); // 0x6C5BE0
    static void Render(); // 0x6C5CD4
    static void RenderReflections(); // 0x6C647C
    static void RenderOutGeometryBufferForReflections(); // 0x6C6880
    static void RenderSunReflection(); // 0x6C6958
    // Loads gpCoronaTexture from the "particle" TXD (slots with
    // an empty sprite name are skipped), clears all identifiers
    // and NumCoronas.
    static void Init(); // 0x6C7004
    // Destroys and nulls all 10 gpCoronaTexture slots.
    static void Shutdown(); // 0x6C70B4

    // Type overload: texture = gpCoronaTexture[type] (no bounds
    // check, TERAMATI), then forwards to the texture overload.
    static void RegisterCorona(
        unsigned long long id, CEntity* entity, uint8 red,
        uint8 green, uint8 blue, uint8 intensity,
        const CVector& pos, float size, float range, uint8 type,
        uint8 flareType, uint8 reflectionType, uint8 losCheck,
        uint8 unused, float normalAngle, bool neonFade,
        float pullTowardsCam, bool fadedIntensityInit,
        float fadeSpeed, bool onlyFromBelow,
        bool whiteCore); // 0x6C7174
    // Parameter-to-field mapping TERAMATI (see header note):
    // flareType->FlareType, reflectionType->ReflectionType,
    // losCheck->LOSCheck bit, unused is never read,
    // normalAngle->NormalAngle, neonFade->NeonFade bit (and the
    // 35..50 distance fade of intensity), pullTowardsCam->
    // PullTowardsCam, fadedIntensityInit->new slot
    // FadedIntensity 0xFF/0, fadeSpeed->FadeSpeed,
    // onlyFromBelow->OnlyFromBelow bit, whiteCore->WhiteCore
    // bit. Original parameter names BELUM TERBUKTI.
    static void RegisterCorona(
        unsigned long long id, CEntity* entity, uint8 red,
        uint8 green, uint8 blue, uint8 intensity,
        const CVector& pos, float size, float range,
        RwTexture* texture, uint8 flareType, uint8 reflectionType,
        uint8 losCheck, uint8 unused, float normalAngle,
        bool neonFade, float pullTowardsCam,
        bool fadedIntensityInit, float fadeSpeed,
        bool onlyFromBelow, bool whiteCore); // 0x6C71D0
    // If the 2D distance from the camera is within range,
    // overwrite the matching corona's Coordinates/NormalAngle.
    static void UpdateCoronaCoors(unsigned int id,
                                  const CVector& pos, float range,
                                  float normalAngle); // 0x6C7548
    // Registers the sun (id 1) and its flare corona (id 2) and
    // updates SunScreenX/Y (1000000.0f when off-screen).
    static void DoSunAndMoon(); // 0x6C75E4
};
VALIDATE_SIZE(CCoronas, 0x1);
