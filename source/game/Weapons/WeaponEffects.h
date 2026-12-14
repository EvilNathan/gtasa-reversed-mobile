#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CWeaponEffects — original in Weapons/WeaponEffects.cpp (DWARF
// decl Weapons/WeaponEffects.h:28, size 0x2c). All 13 ledger
// CWeaponEffects rows (11 unique symbols; C1/C2 ctor share one
// body at 0x708BD8, D1/D2 dtor share 0x708BDC) are reimplemented
// in WeaponEffects.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device (verified only after
// Farhan's real-device test). Claims are TERAMATI (DWARF /
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class is all-static in use: two instances live in the
// gCrossHair[2] global (0xD2B070) and every method operates on
// gCrossHair[playerIndex] (TERAMATI). Member names/types/offsets
// are DWARF-exact, including m_bLockedOn being a float (the
// lock-on progress 0..1, despite the b prefix) and IsLockedOn
// returning bool8 (DWARF typedef of unsigned char; spelled
// uint8 here, same mangling) of (int32)m_bLockedOn.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/GameLogic.cpp carries a placeholder
//   `class CWeaponEffects { static void ClearCrossHairs(); };`
//   and Core/Cam.cpp, Core/Game.cpp, Peds/PlayerPed.cpp,
//   Task/TaskSimplePlayerOnFoot.cpp and Weapons/Weapon.cpp
//   reach methods through asm aliases; this header supersedes
//   them all.
// - Core/PlayerInfo.h declares CPlayerCrossHair (size 0xC) but
//   not its Render(int); WeaponEffects.cpp reaches it through
//   an asm-labelled alias until that class is reversed.

struct RwTexture;

// One crosshair / lock-on marker slot (DWARF WeaponEffects.h:31-39).
class CWeaponEffects {
public:
    bool m_bRender;          // 0x00
    uint32 clearTargetTimer; // 0x04
    CVector m_vecTargetPos;  // 0x08
    uint8 m_red;             // 0x14
    uint8 m_green;           // 0x15
    uint8 m_blue;            // 0x16
    uint8 m_alpha;           // 0x17
    float m_fScale;          // 0x18
    float m_fRotate;         // 0x1C
    float m_fRadius;         // 0x20
    float m_bLockedOn;       // 0x24 (float, DWARF)
    uint8 m_type;            // 0x28
    // 0x29..0x2B padding

    CWeaponEffects();  // C1/C2 0x708BD8 (empty body, TERAMATI)
    ~CWeaponEffects(); // D1/D2 0x708BDC (empty body, TERAMATI)

    static void Init();     // 0x708BE0
    static void Shutdown(); // 0x708CB0
    // (uint8)(int32)gCrossHair[i].m_bLockedOn (fcvtzs, TERAMATI).
    static uint8 IsLockedOn(int32 playerIndex); // 0x708CFC
    static void MarkTarget(int32 playerIndex, CVector pos, uint8 r,
                           uint8 g, uint8 b, uint8 a, float scale,
                           uint8 type); // 0x708D18
    static void ClearCrossHair(int32 playerIndex); // 0x708D5C
    static void ClearCrossHairs();                 // 0x708D84
    static void ClearCrossHairImmediately(int32 playerIndex); // 0x708D98
    static void ClearAllCrosshairs();                         // 0x708DC4
    static void Render();                                     // 0x708DF0
};

VALIDATE_SIZE(CWeaponEffects, 0x2C);
VALIDATE_OFFSET(CWeaponEffects, m_bRender, 0x00);
VALIDATE_OFFSET(CWeaponEffects, clearTargetTimer, 0x04);
VALIDATE_OFFSET(CWeaponEffects, m_vecTargetPos, 0x08);
VALIDATE_OFFSET(CWeaponEffects, m_red, 0x14);
VALIDATE_OFFSET(CWeaponEffects, m_green, 0x15);
VALIDATE_OFFSET(CWeaponEffects, m_blue, 0x16);
VALIDATE_OFFSET(CWeaponEffects, m_alpha, 0x17);
VALIDATE_OFFSET(CWeaponEffects, m_fScale, 0x18);
VALIDATE_OFFSET(CWeaponEffects, m_fRotate, 0x1C);
VALIDATE_OFFSET(CWeaponEffects, m_fRadius, 0x20);
VALIDATE_OFFSET(CWeaponEffects, m_bLockedOn, 0x24);
VALIDATE_OFFSET(CWeaponEffects, m_type, 0x28);

// File-scope globals of the original TU (nm, TERAMATI):
// gCrossHair 0xD2B070 (size 0x58), gpCrossHairTex 0xD2B0C8,
// gpCrossHairTexFlight 0xD2B0D0 (size 0x10).
extern CWeaponEffects gCrossHair[2];
extern RwTexture* gpCrossHairTex;
extern RwTexture* gpCrossHairTexFlight[2];
