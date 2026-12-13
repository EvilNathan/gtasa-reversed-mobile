#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CFire + CFireManager — original in Core/Fire.cpp, declared in
// Core/Fire.h (CFire:40, CFireManager:83, DWARF). All 24 ledger
// rows for CFireManager (0x4D302C..0x4D58B8, incl. C1/C2 and
// D1/D2 aliases) are reimplemented in FireManager.cpp from the
// arm64 disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// No vtable on either class. CFire's own methods (ctor/dtor,
// Initialise, ProcessFire, Extinguish, CreateFxSysForStrength)
// are a separate ledger class and are NOT implemented here;
// only its layout is defined, because CFireManager embeds
// CFire[60]. ProcessFire is called through an asm-label
// external in the .cpp.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - World.cpp, PlayerInfo.cpp, CarCtrl.cpp, Automobile.h and
//   GameLogic.cpp carry their own placeholder CFire/CFireManager
//   declarations; they cannot be included next to this header.
//   This header is the owning definition. Object.h/Vehicle.h/
//   Ped.h only forward-declare CFire and are compatible.
// - gFireManager (0xBC12D8) is declared extern in the .cpp via
//   asm label, not defined here: several StartFire paths read
//   m_nMaxGenerationsAllowed from the GLOBAL even when called
//   on another instance (TERAMATI, quirk kept).

class CEntity;
class FxSystem_c;

using bool8 = uint8; // DWARF bool8/Bool8, typedef of unsigned char

// CFire — Core/Fire.h:40, size 0x38 (DWARF). The five flag
// bitfields share byte 0, LSB first (TERAMATI: active is bit 0,
// created-by-script bit 1, makes-noise bit 2, being-extinguished
// bit 3, first-generation bit 4; DWARF bit_offsets 7..3 are
// MSB-relative). The union exposes the raw byte because the
// original masks/ors it wholesale (e.g. & 0xE4 | 0x10).
class CFire {
public:
    union {
        struct {
            uint8 m_bActive : 1;            // bit 0
            uint8 m_bCreatedByScript : 1;   // bit 1
            uint8 m_bMakesNoise : 1;        // bit 2
            uint8 m_bBeingExtinguished : 1; // bit 3
            uint8 m_bFirstGeneration : 1;   // bit 4
            uint8 m_nFlagPad : 3;           // bits 5..7, preserved
        };
        uint8 m_nFlags; // 0x00
    };
    uint8 m_nPad01;               // 0x01
    uint16 ScriptReferenceIndex;  // 0x02
    CVector m_vLocation;          // 0x04
    CEntity* m_pEntityOnFire;     // 0x10
    CEntity* m_pEntityStartedFire; // 0x18
    uint32 m_nTimeToBurn;         // 0x20
    float m_Strength;             // 0x24
    int8 m_nNumGenerationsAllowed; // 0x28
    uint8 m_RemovalDist;          // 0x29
    uint8 m_nPad2A[0x6];          // 0x2A..0x2F
    FxSystem_c* m_fxSysPtr;       // 0x30
};

VALIDATE_SIZE(CFire, 0x38);
VALIDATE_OFFSET(CFire, ScriptReferenceIndex, 0x02);
VALIDATE_OFFSET(CFire, m_vLocation, 0x04);
VALIDATE_OFFSET(CFire, m_pEntityOnFire, 0x10);
VALIDATE_OFFSET(CFire, m_pEntityStartedFire, 0x18);
VALIDATE_OFFSET(CFire, m_nTimeToBurn, 0x20);
VALIDATE_OFFSET(CFire, m_Strength, 0x24);
VALIDATE_OFFSET(CFire, m_nNumGenerationsAllowed, 0x28);
VALIDATE_OFFSET(CFire, m_RemovalDist, 0x29);
VALIDATE_OFFSET(CFire, m_fxSysPtr, 0x30);

// CFireManager — Core/Fire.h:83, size 0xD28 (DWARF).
class CFireManager {
public:
    CFire m_Fires[60];              // 0x0000
    int32 m_nMaxGenerationsAllowed; // 0x0D20
    // 0x0D24..0x0D27 tail padding

    CFireManager();  // 0x4D302C (C1/C2)
    ~CFireManager(); // 0x4D313C (D1/D2), empty

    void Init();     // 0x4D30DC
    void Shutdown(); // 0x4D3140

    // First fire with neither active nor script flag; if none
    // and steal is set, takes the first fire that is not both
    // script-created and first-generation, extinguishing it
    // (TERAMATI 0x4D3288).
    CFire* GetNextFreeFire(bool8 steal);
    // Count of (flags & 3) == 1: active, not script (0x4D3380).
    uint16 GetNumOfNonScriptFires();
    // Skips script fires if ignoreScript, being-extinguished
    // fires if ignoreExtinguishing, and fires on a ped entity;
    // distance is XY only, z ignored (TERAMATI 0x4D47A4).
    // Parameter names INFERENSI.
    CFire* FindNearestFire(const CVector& pos,
                           bool ignoreExtinguishing,
                           bool ignoreScript);

    // strength / makesNoise / last flag are never read in the
    // locked build; m_Strength is always set to 1.0f and noise
    // always on (TERAMATI 0x4D45B0, quirk kept). Parameter
    // names INFERENSI from DWARF types/order.
    CFire* StartFire(CVector pos, float strength, bool8 makesNoise,
                     CEntity* entityStartedFire, uint32 timeToBurn,
                     int8 numGenerations, bool8 firstGeneration);
    // Same unused strength/makesNoise (TERAMATI 0x4D48E0).
    CFire* StartFire(CEntity* entityOnFire,
                     CEntity* entityStartedFire, float strength,
                     bool8 makesNoise, uint32 timeToBurn,
                     int8 numGenerations);
    // strength/makesNoise unused; m_Strength = (float)strengthInt
    // (TERAMATI 0x4D5268). Returns script thing index or -1.
    int32 StartScriptFire(const CVector& pos, CEntity* entity,
                          float strength, bool8 makesNoise,
                          int8 numGenerations, int32 strengthInt);

    void Update(); // 0x4D361C

    void ExtinguishPoint(CVector pos, float radius); // 0x4D4D8C
    // Returns true if any fire was extinguished or had its fx
    // recreated at a new integer strength (0x4D4E80).
    bool ExtinguishPointWithWater(CVector pos, float radius,
                                  float strengthLoss);

    bool8 IsScriptFireExtinguished(int16 index); // 0x4D55E8
    void RemoveScriptFire(int16 index);          // 0x4D5604
    void RemoveAllScriptFires();                 // 0x4D56C4
    void ClearAllScriptFireFlags();              // 0x4D5784
    void SetScriptFireAudio(int16 index, bool audio); // 0x4D57A8
    CVector& GetScriptFireCoords(int16 index);        // 0x4D57D4

    // Non-script active fires; XY distance only, <= radius
    // (TERAMATI 0x4D57E8).
    int32 GetNumFiresInRange(CVector* pos, float radius);
    // Non-script active fires inside the inclusive box
    // (x1,y1,z1)..(x2,y2,z2) (TERAMATI 0x4D583C).
    int32 GetNumFiresInArea(float x1, float y1, float z1, float x2,
                            float y2, float z2);
    // True only from the 6th inactive fire on (TERAMATI
    // 0x4D4C30: the > 4 test runs before the increment).
    bool PlentyFiresAvailable();
};

VALIDATE_SIZE(CFireManager, 0xD28);
VALIDATE_OFFSET(CFireManager, m_Fires, 0x0);
VALIDATE_OFFSET(CFireManager, m_nMaxGenerationsAllowed, 0xD20);
