#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// cHandlingDataMgr + handling data structs — original in
// Vehicles/handlingMgr.h (DWARF decl line 611, size 0xC624) /
// handlingMgr.cpp, with Initialise/LoadHandlingData in
// Core/Init_overlay.cpp per ledger source_file_dwarf. All 12
// ledger rows (11 unique addresses; C1/C2 ctor share a body)
// are reimplemented in HandlingDataMgr.cpp from the arm64
// disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...); gta-reversed PC was not used for
// layout. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating — this is the owning header):
// - Vehicles/Vehicle.h defines tHandlingData /
//   tFlyingHandlingData / tBoatHandlingData (Transmission
//   opaque there); Vehicles/Bike.h and QuadBike.h define
//   tBikeHandlingData; Vehicles/Automobile.h defines
//   tGearRatio / cTransmission and a placeholder
//   cHandlingDataMgr; Bike.h also has a placeholder
//   cHandlingDataMgr. Including any of those next to this
//   header is a redefinition until deduped.
// - mod_HandlingManager (0xCA6844, BSS 0xC624), VehicleNames
//   (0x88D090, 210 x char[14]) and HandlingFilename
//   (0x88D088, 8 bytes) are only declared here; their owning
//   TU is BELUM TERBUKTI and defining them here would add
//   non-ledger symbols to this TU.

// tGearRatio (handlingMgr.h, size 0xC, DWARF; field names
// INFERENSI, same as Automobile.h).
struct tGearRatio {
    float fMaxVelocity;   // 0x00
    float fChangeUpVel;   // 0x04
    float fChangeDownVel; // 0x08
};
VALIDATE_SIZE(tGearRatio, 0xC);

// cTransmission (handlingMgr.h, size 0x68, DWARF members
// TERAMATI). Its ctor (0x6A4BAC, 4 bytes = bare ret) and
// InitGearRatios (0x6A4BB0) belong to the cTransmission
// batch (unmapped in ledger); the ctor is called from
// HandlingDataMgr.cpp through an asm-label helper so member
// construction here stays trivial (original ctor calls it
// exactly 210 times, then memsets the whole manager).
class cTransmission {
public:
    tGearRatio m_GearRatio[6];    // 0x00
    char m_nDriveType;            // 0x48
    char m_nEngineType;           // 0x49
    uint8 m_nNumberOfGears;       // 0x4A
    // 0x4B padding
    uint32 m_nFlags;              // 0x4C
    float m_fEngineAcceleration;  // 0x50
    float m_fEngineInertia;       // 0x54
    float m_fMaxVelocity;         // 0x58
    float m_fMaxFlatVelocity;     // 0x5C
    float m_fMaxReverseVelocity;  // 0x60
    float m_fVelocity;            // 0x64

    void InitGearRatios(); // 0x6A4BB0, external
};
VALIDATE_SIZE(cTransmission, 0x68);
VALIDATE_OFFSET(cTransmission, m_nDriveType, 0x48);
VALIDATE_OFFSET(cTransmission, m_fMaxVelocity, 0x58);

// tHandlingData (handlingMgr.h, size 0xE0, DWARF layout as
// in Vehicle.h; member names TERAMATI where the loader /
// converters touch them, otherwise as Vehicle.h).
struct tHandlingData {
    int32 nVehicleID;          // 0x00
    float fMass;               // 0x04
    float fOneOverMass;        // 0x08
    float fTurnMass;           // 0x0C
    float fDragCoeff;          // 0x10
    CVector CentreOfMass;      // 0x14
    uint8 nPercentSubmerged;   // 0x20
    // 0x21..0x23 padding
    float fBuoyancyConstant;   // 0x24
    float fTractionMultiplier; // 0x28
    cTransmission Transmission; // 0x2C
    float fBrakeDeceleration;  // 0x94
    float fBrakeBias;          // 0x98
    bool bABS;                 // 0x9C
    // 0x9D..0x9F padding
    float fSteeringLock;       // 0xA0
    float fTractionLoss;       // 0xA4
    float fTractionBias;       // 0xA8
    float fSuspensionForce;    // 0xAC
    float fSuspensionDamping;  // 0xB0
    float fSuspensionHighSpdComDamp; // 0xB4
    float fSuspensionUpperLimit;     // 0xB8
    float fSuspensionLowerLimit;     // 0xBC
    float fSuspensionBias;           // 0xC0
    float fSuspensionAntiDive;       // 0xC4
    float fCollisionDamageMultiplier; // 0xC8
    uint32 mFlags;             // 0xCC
    uint32 hFlags;             // 0xD0
    float fSeatOffsetDist;     // 0xD4
    uint32 nMonetaryValue;     // 0xD8
    uint8 HeadLightType;       // 0xDC
    uint8 RearLightType;       // 0xDD
    uint8 AnimGroup;           // 0xDE
    // 0xDF padding
};
VALIDATE_SIZE(tHandlingData, 0xE0);
VALIDATE_OFFSET(tHandlingData, CentreOfMass, 0x14);
VALIDATE_OFFSET(tHandlingData, Transmission, 0x2C);
VALIDATE_OFFSET(tHandlingData, fBrakeDeceleration, 0x94);
VALIDATE_OFFSET(tHandlingData, hFlags, 0xD0);

// tBikeHandlingData (handlingMgr.h:533, size 0x40, DWARF).
struct tBikeHandlingData {
    int32 nVehicleID;        // 0x00
    float fLeanFwdCOMMult;   // 0x04
    float fLeanFwdForceMult; // 0x08
    float fLeanBakCOMMult;   // 0x0C
    float fLeanBakForceMult; // 0x10
    float fMaxBankAngle;     // 0x14
    float fFullAnimAngle;    // 0x18
    float fDesLeanReturnFrac; // 0x1C
    float fSpeedSteerFrac;   // 0x20
    float fSlippySpeedSteerMult; // 0x24
    float fNoRiderCOMz;      // 0x28
    float fWheelieBalancePoint;  // 0x2C
    float fStoppieBalancePoint;  // 0x30
    float fWheelieSteerMult;     // 0x34
    float fRearBalanceMult;      // 0x38
    float fFrontBalanceMult;     // 0x3C
};
VALIDATE_SIZE(tBikeHandlingData, 0x40);
VALIDATE_OFFSET(tBikeHandlingData, fMaxBankAngle, 0x14);
VALIDATE_OFFSET(tBikeHandlingData, fFrontBalanceMult, 0x3C);

// tFlyingHandlingData (size 0x58, DWARF).
struct tFlyingHandlingData {
    int32 nVehicleID;       // 0x00
    float fThrust;          // 0x04
    float fThrustFallOff;   // 0x08
    float fYawMult;         // 0x0C
    float fYawStabilise;    // 0x10
    float fSideSlipMult;    // 0x14
    float fRollMult;        // 0x18
    float fRollStabilise;   // 0x1C
    float fPitchMult;       // 0x20
    float fPitchStabilise;  // 0x24
    float fFormLiftMult;    // 0x28
    float fAttackLiftMult;  // 0x2C
    float fGearUpResMult;   // 0x30
    float fGearDownLiftMult; // 0x34
    float fWindMult;        // 0x38
    float fMoveRes;         // 0x3C
    CVector vecTurnRes;     // 0x40
    CVector vecSpeedRes;    // 0x4C
};
VALIDATE_SIZE(tFlyingHandlingData, 0x58);
VALIDATE_OFFSET(tFlyingHandlingData, vecTurnRes, 0x40);

// tBoatHandlingData (handlingMgr.h:607, size 0x3C, DWARF).
struct tBoatHandlingData {
    int32 nVehicleID;        // 0x00
    float fThrustOffsetY;    // 0x04
    float fThrustOffsetZ;    // 0x08
    float fThrustAppOffsetZ; // 0x0C
    float fAquaplaneForce;   // 0x10
    float fAquaplaneLimit;   // 0x14
    float fAquaplaneOffsetY; // 0x18
    float fWaveAudioMult;    // 0x1C
    float Look_L_R_CamHeight; // 0x20
    CVector vecMoveResistance; // 0x24
    CVector vecTurnResistance; // 0x30
};
VALIDATE_SIZE(tBoatHandlingData, 0x3C);
VALIDATE_OFFSET(tBoatHandlingData, vecMoveResistance, 0x24);

// CVehicleAnimGroup (size 0x94, DWARF members TERAMATI) is
// written by the '^' section of LoadHandlingData; its
// methods belong to the CVehicleAnimGroup batch (unmapped).
// m_offsets is never touched by this class.
struct CVehicleAnimGroup {
    int8 m_firstGroup;   // 0x00
    int8 m_secondGroup;  // 0x01
    // 0x02..0x03 padding
    int32 m_flags;       // 0x04
    int32 m_specialFlags; // 0x08
    float m_criticalBlendTimes[5];    // 0x0C
    float m_processDoorStartTimes[4]; // 0x20
    float m_processDoorStopTimes[4];  // 0x30
    CVector m_offsets[7];             // 0x40
};
VALIDATE_SIZE(CVehicleAnimGroup, 0x94);
VALIDATE_OFFSET(CVehicleAnimGroup, m_flags, 0x4);
VALIDATE_OFFSET(CVehicleAnimGroup, m_criticalBlendTimes, 0xC);
VALIDATE_OFFSET(CVehicleAnimGroup, m_offsets, 0x40);

class CVehicleAnimGroupData {
public:
    static CVehicleAnimGroup m_vehicleAnimGroups[]; // external
};

// VehicleNames: 210 entries of char[14], zero-padded
// (TERAMATI from .data + stride in GetHandlingId /
// FindExactWord call sites). Unmangled symbol.
extern "C" char VehicleNames[210][14];

class cHandlingDataMgr {
public:
    float m_fCoefficientOfRestitution; // 0x00
    float m_fWheelFriction;            // 0x04
    float m_aResistanceTable[3];       // 0x08
    tHandlingData m_aHandlingData[210];        // 0x14
    tBikeHandlingData m_aBikeHandlingData[13]; // 0xB7D4
    tFlyingHandlingData m_aFlyingHandlingData[24]; // 0xBB14
    tBoatHandlingData m_aBoatHandlingData[12];     // 0xC354

    // Private in the original header (DWARF: no accessibility
    // on these four, i.e. before the public: at line 639);
    // kept public here so the host test can drive them.
    int FindExactWord(char* szLine, char* szArray, int nWidth,
                      int nMaxCount); // 0x693260
    void LoadHandlingData();          // 0x55F898
    void ConvertDataToWorldUnits(tHandlingData* pHand); // 0x6933D0
    void ConvertDataToGameUnits(tHandlingData* pHand);  // 0x69343C

    cHandlingDataMgr();   // 0x69332C (C1/C2)
    void Initialise();    // 0x55D3D8

    // Inline in the original (no ledger symbol); arithmetic
    // TERAMATI from LoadHandlingData / Bike.cpp call sites.
    // GetBikePointer indexes by vehicle id: entry i holds
    // id 162+i, so the base is m_aBikeHandlingData - 162
    // (this + 0x8F54 + id*0x40).
    tHandlingData* GetPointer(uint8 id) {
        return &m_aHandlingData[id];
    }
    tBikeHandlingData* GetBikePointer(uint8 id) {
        return &m_aBikeHandlingData[id - 162];
    }

    void ConvertBikeDataToWorldUnits(tBikeHandlingData* pHand); // 0x693608
    void ConvertBikeDataToGameUnits(tBikeHandlingData* pHand);  // 0x69368C

    // Out-of-range ids return element 0 (quirk, TERAMATI):
    // flying ids 186..209, boat ids 175..186.
    tFlyingHandlingData* GetFlyingPointer(uint8 id); // 0x69370C
    tBoatHandlingData* GetBoatPointer(uint8 id);     // 0x693738

    // Inline in the original (handlingMgr.h:660/666, no
    // ledger symbol); bodies BELUM TERBUKTI, declared only.
    bool IsFrontWheelDrive(uint8 id);
    bool IsRearWheelDrive(uint8 id);

    int32 GetHandlingId(const char* name); // 0x693378
};
VALIDATE_SIZE(cHandlingDataMgr, 0xC624);
VALIDATE_OFFSET(cHandlingDataMgr, m_aHandlingData, 0x14);
VALIDATE_OFFSET(cHandlingDataMgr, m_aBikeHandlingData, 0xB7D4);
VALIDATE_OFFSET(cHandlingDataMgr, m_aFlyingHandlingData, 0xBB14);
VALIDATE_OFFSET(cHandlingDataMgr, m_aBoatHandlingData, 0xC354);

extern cHandlingDataMgr mod_HandlingManager; // 0xCA6844
