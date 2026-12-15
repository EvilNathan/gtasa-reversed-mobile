#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CExplosion — original in Weapons/Explosion.cpp (DWARF decl
// Weapons/Explosion.h:56, size 0x88). All 12 ledger CExplosion
// rows (0x6FCE14..0x6FE410) are reimplemented in Explosion.cpp
// from the arm64 disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// All methods are static; the 16 slots live in the file-local
// gaExplosion[16] (0xD28C78, size 0x880, TERAMATI nm). No
// vtable, no ctor/dtor symbol. m_ExplosionAudioEntity is the
// one static data member (0xD28BE0, size 0x98); its type is
// only forward-declared here (layout-true declaration in
// Audio/AEScriptAudioEntity.h, reused by Explosion.cpp).
//
// Quirks kept (TERAMATI, detail in Explosion.cpp):
// - Initialise and ClearAllExplosions are byte-identical and
//   do NOT reset m_nTriggerExplosionSfx or m_ActivationTime;
//   the fuel arrays are only zeroed on the diagonal
//   gaExplosion[j].m_fuel*[j] (j = 0..2), inside the slot loop.
// - AddExplosion stores arg1 in m_pExplodingEntity and arg2 in
//   m_pEntExplosionOwner; the audio event position pointer is
//   &m_fuelSpeed[0], not the explosion position.
// - GetExplosionActiveCounter reads m_nTriggerExplosionSfx,
//   which AddExplosion only ever sets to 1.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h and Vehicles/Bike.h carry placeholder
//   `enum eExplosionType : int32; class CExplosion { AddExplosion }`
//   declarations; the enum forward declaration is compatible
//   with the definition below, the placeholder class is not.
//   This header is the owning definition.
// - Objects/Object.cpp reaches AddExplosion through an asm
//   alias; superseded by this header.

class CEntity;
class CAEExplosionAudioEntity;

// Weapons/Explosion.h:32 (DWARF), values TERAMATI.
enum eExplosionType : int32 {
    EXP_TYPE_GRENADE = 0,
    EXP_TYPE_MOLOTOV = 1,
    EXP_TYPE_ROCKET = 2,
    EXP_TYPE_ROCKET_WEAK = 3,
    EXP_TYPE_CAR = 4,
    EXP_TYPE_CAR_QUICK = 5,
    EXP_TYPE_BOAT = 6,
    EXP_TYPE_HELI = 7,
    EXP_TYPE_MINE = 8,
    EXP_TYPE_OBJECT = 9,
    EXP_TYPE_TANK_GRENADE = 10,
    EXP_TYPE_SMALL = 11,
    EXP_TYPE_TINY = 12,
    EXP_LAST_EXPLOSIONTYPE = 13,
};

using bool8 = uint8; // DWARF bool8/Bool8, typedef of unsigned char

class CExplosion {
public:
    eExplosionType m_eExplosionType;   // 0x00
    CVector m_vecExplosionPosition;    // 0x04
    float m_fExplosionRadius;          // 0x10
    float m_fExplosionPropagationRate; // 0x14
    CEntity* m_pEntExplosionOwner;     // 0x18
    CEntity* m_pExplodingEntity;       // 0x20
    float m_TimeExpires;               // 0x28 (float ms, TERAMATI)
    float m_DamagePercentage;          // 0x2C
    uint8 m_cExplosionActive;          // 0x30 (counter, not bool)
    uint8 m_nTriggerExplosionSfx;      // 0x31
    bool8 m_bMakeSound;                // 0x32
    uint8 m_pad33;                     // 0x33
    float m_ParticleTimer;             // 0x34
    uint32 m_ActivationTime;           // 0x38
    float m_fExplosionForce;           // 0x3C
    float m_fGroundZ;                  // 0x40
    uint32 m_fuelTime;                 // 0x44
    CVector m_fuelDir[3];              // 0x48
    float m_fuelOffsetDist[3];         // 0x6C
    float m_fuelSpeed[3];              // 0x78
    // 0x84..0x87 tail padding

    static CAEExplosionAudioEntity m_ExplosionAudioEntity;

    static void Initialise();         // 0x6FCE14
    static void ClearAllExplosions(); // 0x6FCE98, identical body
    static void Shutdown();           // 0x6FCF1C, empty

    // Parameter names INFERENSI from storage/use: explodingEntity
    // is stored in m_pExplodingEntity, owner in
    // m_pEntExplosionOwner; time is a delay in ms (0 = immediate,
    // activation = timer + time otherwise); makeSound is stored
    // in m_bMakeSound; camShakeForce -1.0f selects the default
    // shake; damageActive == 0 zeroes radius and force for every
    // type (TERAMATI). Returns false when no slot is free, and
    // for a molotov that lands in water (slot deactivated).
    static bool AddExplosion(CEntity* explodingEntity,
                             CEntity* owner, eExplosionType type,
                             CVector pos, uint32 time,
                             bool8 makeSound, float camShakeForce,
                             bool8 damageActive); // 0x6FCFAC
    static void Update();                         // 0x6FDC88

    // No bounds check on the index (TERAMATI).
    static uint8 GetExplosionActiveCounter(uint8 index);   // 0x6FCF20
    static void ResetExplosionActiveCounter(uint8 index);  // 0x6FCF3C
    static bool8 DoesExplosionMakeSound(uint8 index);      // 0x6FCF58
    static eExplosionType GetExplosionType(uint8 index);   // 0x6FCF74
    static CVector& GetExplosionPosition(uint8 index);     // 0x6FCF90

    // type -1 matches any type; box bounds inclusive (TERAMATI).
    static bool TestForExplosionInArea(int32 type, float x1,
                                       float x2, float y1,
                                       float y2, float z1,
                                       float z2); // 0x6FE334
    // Strictly inside radius (squared compare, TERAMATI).
    static void RemoveAllExplosionsInArea(CVector pos,
                                          float radius); // 0x6FE3B8
};

VALIDATE_SIZE(CExplosion, 0x88);
VALIDATE_OFFSET(CExplosion, m_eExplosionType, 0x00);
VALIDATE_OFFSET(CExplosion, m_vecExplosionPosition, 0x04);
VALIDATE_OFFSET(CExplosion, m_fExplosionRadius, 0x10);
VALIDATE_OFFSET(CExplosion, m_fExplosionPropagationRate, 0x14);
VALIDATE_OFFSET(CExplosion, m_pEntExplosionOwner, 0x18);
VALIDATE_OFFSET(CExplosion, m_pExplodingEntity, 0x20);
VALIDATE_OFFSET(CExplosion, m_TimeExpires, 0x28);
VALIDATE_OFFSET(CExplosion, m_DamagePercentage, 0x2C);
VALIDATE_OFFSET(CExplosion, m_cExplosionActive, 0x30);
VALIDATE_OFFSET(CExplosion, m_nTriggerExplosionSfx, 0x31);
VALIDATE_OFFSET(CExplosion, m_bMakeSound, 0x32);
VALIDATE_OFFSET(CExplosion, m_ParticleTimer, 0x34);
VALIDATE_OFFSET(CExplosion, m_ActivationTime, 0x38);
VALIDATE_OFFSET(CExplosion, m_fExplosionForce, 0x3C);
VALIDATE_OFFSET(CExplosion, m_fGroundZ, 0x40);
VALIDATE_OFFSET(CExplosion, m_fuelTime, 0x44);
VALIDATE_OFFSET(CExplosion, m_fuelDir, 0x48);
VALIDATE_OFFSET(CExplosion, m_fuelOffsetDist, 0x6C);
VALIDATE_OFFSET(CExplosion, m_fuelSpeed, 0x78);
