#pragma once

#include "../../core/Types.h"
#include "../Maths/Matrix.h" // CCompressedMatrixNotAligned (canonical)
#include "Object.h"           // CObject (canonical)

// CObjectSaveStructure — original in SaveLoad/savegame_overlay.cpp
// (DWARF decl Objects/Object.h:361, size 0x34; DWARF carries no
// member children for this class in the locked build). Both ledger
// rows are reimplemented in ObjectSaveStructure.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...): Construct 0x576540, Extract 0x57663C. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (every offset/width below is touched at that offset by
// Construct/Extract, TERAMATI; member names are INFERENSI,
// mirroring the CObject field each one copies):
//   CCompressedMatrixNotAligned       0x00..0x13 (Compress/
//     Decompress are called on `this` itself; whether the
//     original spells it as a base class or a first member is
//     BELUM TERBUKTI — spelled as a member here because the
//     canonical header's default member initialisers would
//     let a base subobject's tail padding be reused, shifting
//     every later member by 2)
//   (0x14..0x17 never touched by either function)
//   uint8  ObjectMessage              0x18  <- CObject+0x1A1
//   (0x19 never touched)
//   uint16 ObjectMessageAmount        0x1A  <- CObject+0x1A2
//   uint32 m_nEndOfLifeTime           0x1C  <- CObject+0x1B4
//   CEntity::CFlags m_nEntityFlags    0x20  <- CObject+0x28
//     (the whole flags word pair, bdummy included; align 4,
//     which is why sizeof stays 0x34 despite the 8-byte copy)
//   uint8  field28                    0x28  (zeroed by Construct,
//     never read by Extract; meaning BELUM TERBUKTI)
//   (0x29 never touched)
//   uint32 m_nObjectFlags             0x2A  <- CObject+0x1A4
//     (only 2-byte aligned, quirk TERAMATI: packed, access the
//     member directly, never take its address)
//   uint8  ObjectCreatedBy            0x2E  <- CObject+0x1A0
//     (written by Construct but IGNORED by Extract, which
//     hard-codes ObjectCreatedBy = 2, quirk TERAMATI)
//   uint8  m_nCollisionDamageEffect        0x2F  <- CObject+0x1A8
//   uint8  m_nStoredCollisionDamageEffect  0x30  <- CObject+0x1A9
//   uint8  m_nPhysicalFlagsPacked     0x31  (selected
//     CPhysicalFlags bits packed: bit0 <- phys bit2
//     bInfiniteMass, bit1 <- bit13 bCoorsFrozenByScript,
//     bit2 <- bit18 bNotDamagedByBullets, bit3 <- bit19
//     bNotDamagedByFlames, bit4 <- bit20 bNotDamagedByCollisions,
//     bit5 <- bit21 bNotDamagedByMelee, bit6 <- bit23
//     bIgnoresExplosions; bit7 always 0 from Construct and
//     ignored by Extract, TERAMATI)
//   int16  StreamedScriptBrainToLoad  0x32  <- CObject+0x1D4
//
// Quirks kept: the untouched gap bytes (0x14..0x17, 0x19, 0x29)
// keep whatever the caller's buffer held, so saved data can
// carry stack garbage there; Extract preserves every
// CPhysicalFlags bit it does not pack.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Objects/Object.cpp and Core/Pools.cpp reach Construct/
//   Extract through asm-label externals over a raw 0x34 buffer;
//   the strong definitions here supersede them.
// - tests/test_object.cpp, tests/test_pools.cpp and
//   tests/collision_stubs.cpp stub both symbols (weak in
//   collision_stubs.cpp); the strong definitions here win when
//   this TU is linked in.

class CObjectSaveStructure {
public:
    CCompressedMatrixNotAligned m_compressedMatrix; // 0x00
    uint8 pad14[4];                    // 0x14, never touched
    uint8 ObjectMessage;               // 0x18
    uint8 pad19;                       // 0x19, never touched
    uint16 ObjectMessageAmount;        // 0x1A
    uint32 m_nEndOfLifeTime;           // 0x1C
    CEntity::CFlags m_nEntityFlags;    // 0x20
    uint8 field28;                     // 0x28, zeroed, unread
    uint8 pad29;                       // 0x29, never touched
    uint32 m_nObjectFlags __attribute__((packed)); // 0x2A
    uint8 ObjectCreatedBy;             // 0x2E, ignored on Extract
    uint8 m_nCollisionDamageEffect;        // 0x2F
    uint8 m_nStoredCollisionDamageEffect;  // 0x30
    uint8 m_nPhysicalFlagsPacked;      // 0x31
    int16 StreamedScriptBrainToLoad;   // 0x32

    void Construct(CObject* object);   // 0x576540
    void Extract(CObject* object);     // 0x57663C
};

VALIDATE_SIZE(CObjectSaveStructure, 0x34);
VALIDATE_OFFSET(CObjectSaveStructure, m_compressedMatrix, 0x0);
VALIDATE_OFFSET(CObjectSaveStructure, pad14, 0x14);
VALIDATE_OFFSET(CObjectSaveStructure, ObjectMessage, 0x18);
VALIDATE_OFFSET(CObjectSaveStructure, ObjectMessageAmount, 0x1A);
VALIDATE_OFFSET(CObjectSaveStructure, m_nEndOfLifeTime, 0x1C);
VALIDATE_OFFSET(CObjectSaveStructure, m_nEntityFlags, 0x20);
VALIDATE_OFFSET(CObjectSaveStructure, field28, 0x28);
VALIDATE_OFFSET(CObjectSaveStructure, m_nObjectFlags, 0x2A);
VALIDATE_OFFSET(CObjectSaveStructure, ObjectCreatedBy, 0x2E);
VALIDATE_OFFSET(CObjectSaveStructure, m_nCollisionDamageEffect, 0x2F);
VALIDATE_OFFSET(CObjectSaveStructure, m_nStoredCollisionDamageEffect, 0x30);
VALIDATE_OFFSET(CObjectSaveStructure, m_nPhysicalFlagsPacked, 0x31);
VALIDATE_OFFSET(CObjectSaveStructure, StreamedScriptBrainToLoad, 0x32);
