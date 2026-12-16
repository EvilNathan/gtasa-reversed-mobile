#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"   // CVector
#include "../Maths/Matrix.h"  // CMatrix

class CPhysical;
class CVehicle;

// cBuoyancy — original in Vehicles/Floater.cpp (DWARF decl
// Floater.h:21, size 0xE0). All 10 ledger cBuoyancy rows are
// reimplemented in Buoyancy.cpp from the arm64 disassembly +
// DWARF of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified); gta-reversed PC was logic/name
// reference only, every function cross-checked against its
// mobile call list, constants and member offsets. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI in Buoyancy.cpp.
//
// No vtable (DWARF: no virtual members). The ctor (Floater.h:68)
// has no out-of-line symbol (inlined; the Floater.cpp global
// initialiser at 0x237E50 only zeroes mat.m_pRwMat/m_owner over
// the BSS-zeroed mod_Buoyancy, TERAMATI), so it is defaulted
// here; Pos/mat still zero via their own default ctors, the
// scalar members are left uninitialised as in the original
// (BELUM TERBUKTI what the inlined ctor did to them). The dtor
// exists only as weak D2 at 0x693258 (tail-call to
// CMatrix::~CMatrix on mat, no D1 symbol, TERAMATI); it is
// declared here and defined as D2 only in Buoyancy.cpp
// (InteriorManager_c pattern), so destroying a cBuoyancy by
// scope in another TU would reference the missing D1 exactly
// as in the original.
//
// Declared in DWARF but with no symbol in the locked build, so
// declared only and never defined (inlined in the original;
// bodies BELUM TERBUKTI): UnderWaterLevel, GetWaterLevel,
// GenerateWaves, IsSkipping. Nothing in the 10 ledger bodies
// writes pObject, SeaVector, CalcSubsample or bSkipping, and
// fWaveOffset is only read (PreCalcSetup); whatever sets them
// lives in those inlined functions or other TUs.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h and Vehicles/Bike.h each define a
//   stub `class cBuoyancy` (ProcessBuoyancy only, size 1) plus
//   `extern cBuoyancy mod_Buoyancy`; Train.h/Boat.h/Plane.h/
//   Heli.h pull it in through Automobile.h. This header cannot
//   be included next to any of them; replace the stubs with
//   this header at integration. The ProcessBuoyancy signature
//   matches, so call sites need no change.
// - Objects/Object.cpp, Peds/Ped.cpp and
//   HUD/WidgetRegionSprint.cpp reach mod_Buoyancy /
//   ProcessBuoyancy through asm aliases; the real declarations
//   below supersede them (same mangled names).
// - Buoyancy.cpp includes Core/Physical.h for the canonical
//   CPhysical; CVehicle/CPed fields are reached by raw offset
//   there because Vehicles/Vehicle.h (CAEVehicleAudioEntity,
//   RwRGBA) and Peds/Ped.h cannot be included next to the
//   Fx/Audio declarations Buoyancy.cpp needs. See Buoyancy.cpp.

// tWaterLevel — Floater.h:13 (DWARF enumeration, byte_size 4).
enum tWaterLevel : int32 {
    HIGH_N_DRY = 0,
    IN_WATER = 1,
    SUBMERGED = 2,
};

class cBuoyancy {
public:
    // Private in the original except VolumeUnderWater /
    // CentreOfBuoyancy / ctor / ProcessBuoyancy[Boat] /
    // GetWaterLevel / GenerateWaves / IsSkipping (DWARF
    // accessibility); public here for VALIDATE_OFFSET and tests.
    CVector Pos;               // 0x00
    CMatrix mat;               // 0x10
    CPhysical* pObject;        // 0x60, never written by the 10 bodies
    CVector ShipPos;           // 0x68
    float fWaterLevel;         // 0x74
    float fWaveOffset;         // 0x78
    float BuoyancyConstant;    // 0x7C
    CVector MaxLimits;         // 0x80
    CVector MinLimits;         // 0x8C
    float count;               // 0x98
    CVector SeaVector;         // 0x9C, never touched by the 10 bodies
    bool bBuoyancyCalcValid;   // 0xA8
    // 0xA9..0xAB padding
    float xstep;               // 0xAC
    float ystep;               // 0xB0
    float zstep;               // 0xB4
    float xsc;                 // 0xB8
    float ysc;                 // 0xBC
    float zsc;                 // 0xC0
    float CalcSubsample;       // 0xC4, never written by the 10 bodies
    bool bUpsideDown;          // 0xC8
    bool bSkipping;            // 0xC9
    bool bIsBoat;              // 0xCA
    // 0xCB padding
    float VolumeUnderWater;    // 0xCC
    CVector CentreOfBuoyancy;  // 0xD0
    // 0xDC..0xDF tail padding

    cBuoyancy() = default;  // inlined in original, see header note
    ~cBuoyancy();           // D2 only, 0x693258, see header note

    void PreCalcSetup(CPhysical* physical, float buoyancyConstant);
    // 0x691F04
    bool CalcBuoyancyForce(CPhysical* physical, CVector* pos,
                           CVector* force);  // 0x692B14
    void FindWaterLevel(const CVector& in, CVector* out,
                        tWaterLevel* level);  // 0x692BBC
    void FindWaterLevelNorm(const CVector& in, CVector* out,
                            tWaterLevel* level,
                            CVector* normal);  // 0x692C78
    void SimpleCalcBuoyancy(CPhysical* physical);  // 0x692734
    float SimpleSumBuoyancyData(CVector& pos,
                                tWaterLevel level);  // 0x692D38,
                                // level unused in the original
    // DWARF last parameter is bool8; uint8 has the same ABI and
    // matches the mangled name (h).
    void AddSplashParticles(CPhysical* physical, CVector a,
                            CVector b, CVector dir,
                            uint8 halveSizeLife);  // 0x6922AC
    bool ProcessBuoyancy(CPhysical* physical,
                         float buoyancyConstant, CVector* pos,
                         CVector* force);  // 0x691C98
    bool ProcessBuoyancyBoat(CVehicle* vehicle,
                             float buoyancyConstant, CVector* pos,
                             CVector* force, bool noTurnForce);
    // 0x692EA0; last parameter name INFERENSI from use

    // Declared in DWARF, no symbol in the locked build (inlined
    // in the original); declared only, never defined.
    void UnderWaterLevel(const CVector& in, CVector out,
                         tWaterLevel* level);  // Floater.h:52
    float GetWaterLevel();                      // Floater.h:75
    void GenerateWaves();                       // Floater.h:76
    bool IsSkipping();                          // Floater.h:78
};

VALIDATE_SIZE(cBuoyancy, 0xE0);
VALIDATE_OFFSET(cBuoyancy, Pos, 0x00);
VALIDATE_OFFSET(cBuoyancy, mat, 0x10);
VALIDATE_OFFSET(cBuoyancy, pObject, 0x60);
VALIDATE_OFFSET(cBuoyancy, ShipPos, 0x68);
VALIDATE_OFFSET(cBuoyancy, fWaterLevel, 0x74);
VALIDATE_OFFSET(cBuoyancy, fWaveOffset, 0x78);
VALIDATE_OFFSET(cBuoyancy, BuoyancyConstant, 0x7C);
VALIDATE_OFFSET(cBuoyancy, MaxLimits, 0x80);
VALIDATE_OFFSET(cBuoyancy, MinLimits, 0x8C);
VALIDATE_OFFSET(cBuoyancy, count, 0x98);
VALIDATE_OFFSET(cBuoyancy, SeaVector, 0x9C);
VALIDATE_OFFSET(cBuoyancy, bBuoyancyCalcValid, 0xA8);
VALIDATE_OFFSET(cBuoyancy, xstep, 0xAC);
VALIDATE_OFFSET(cBuoyancy, ystep, 0xB0);
VALIDATE_OFFSET(cBuoyancy, zstep, 0xB4);
VALIDATE_OFFSET(cBuoyancy, xsc, 0xB8);
VALIDATE_OFFSET(cBuoyancy, ysc, 0xBC);
VALIDATE_OFFSET(cBuoyancy, zsc, 0xC0);
VALIDATE_OFFSET(cBuoyancy, CalcSubsample, 0xC4);
VALIDATE_OFFSET(cBuoyancy, bUpsideDown, 0xC8);
VALIDATE_OFFSET(cBuoyancy, bSkipping, 0xC9);
VALIDATE_OFFSET(cBuoyancy, bIsBoat, 0xCA);
VALIDATE_OFFSET(cBuoyancy, VolumeUnderWater, 0xCC);
VALIDATE_OFFSET(cBuoyancy, CentreOfBuoyancy, 0xD0);

// Floater.cpp globals (TERAMATI via nm/GOT + .data contents).
extern cBuoyancy mod_Buoyancy;  // 0xCA6760, defined in Buoyancy.cpp
extern float fVolMultiplier;    // 0x88CFC8, .data init 1.0f
extern float fBoatVolumeDistribution[9];       // 0x88CFCC
extern float fBoatVolumeDistributionCat[9];    // 0x88CFF0, unused
                                               // by the 10 bodies
extern float fBoatVolumeDistributionSail[9];   // 0x88D014
extern float fBoatVolumeDistributionDinghy[9]; // 0x88D038
extern float fBoatVolumeDistributionSpeed[9];  // 0x88D05C
extern float BOAT_BUOYANCY_DAMPING;  // 0x88D080, .data 3.5f, unused
                                     // by the 10 bodies
