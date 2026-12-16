#pragma once

#include "../../core/Types.h"

// cTransmission — original in Vehicles/Transmission.h (DWARF
// decl line 39, size 0x68) / Transmission.cpp. All 6 ledger
// cTransmission rows (5 unique addresses; C1/C2 ctor share a
// body) are reimplemented in Transmission.cpp from the arm64
// disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating — this is the owning header, per
// DWARF decl file Vehicles/Transmission.h):
// - Vehicles/Automobile.h and Vehicles/HandlingDataMgr.h each
//   carry their own tGearRatio / cTransmission definition
//   (same layout; Automobile.h's has Calculate* but no
//   ctor/InitGearRatios/DisplayGearRatios, HandlingDataMgr.h's
//   has InitGearRatios only, both make m_GearRatio public).
//   Including either next to this header is a redefinition
//   until deduped.
// - Vehicles/Vehicle.h keeps tHandlingData::Transmission as
//   opaque bytes; Vehicles/Bike.cpp calls
//   CalculateDriveAcceleration through an asm label
//   _ZN13cTransmission29CalculateDriveAccelerationERKfRhRfS2_PfS3_hhb
//   (name length 29 and a trailing bool) which does not exist
//   in the original binary — the real symbol is the 26-char
//   ...hh form declared below. Fix at integration.
// - The TRANSMISSION_* globals below are defined in
//   Transmission.cpp (DWARF decl file Transmission.cpp,
//   .data 0x88DCC0..0x88DCD4); they are data symbols, not
//   ledger function rows.

extern float TRANSMISSION_FREE_ACCELERATION;   // 0x88DCC0, 0.1f
extern float TRANSMISSION_SMOOTHER_FRAC;       // 0x88DCC4, 0.85f
extern float TRANSMISSION_AI_CHEAT_MULT;       // 0x88DCC8, 1.2f
extern float TRANSMISSION_NITROS_MULT;         // 0x88DCCC, 2.0f
extern float TRANSMISSION_AI_CHEAT_INERTIA_MULT; // 0x88DCD0, 0.75f
extern float TRANSMISSION_NITROS_INERTIA_MULT;   // 0x88DCD4, 0.5f

// tGearRatio (Transmission.h:36, size 0xC, DWARF typedef of an
// anonymous struct; field names INFERENSI, same spelling as
// Automobile.h / HandlingDataMgr.h).
struct tGearRatio {
    float fMaxVelocity;   // 0x00
    float fChangeUpVel;   // 0x04
    float fChangeDownVel; // 0x08
};
VALIDATE_SIZE(tGearRatio, 0xC);
VALIDATE_OFFSET(tGearRatio, fChangeUpVel, 0x4);
VALIDATE_OFFSET(tGearRatio, fChangeDownVel, 0x8);

// Layout TERAMATI (DWARF members + disassembly offsets).
// m_GearRatio carries no DWARF accessibility attribute while
// every other member is explicitly public, so it is private
// here (the duplicate definitions make it public).
class cTransmission {
    tGearRatio m_GearRatio[6]; // 0x00

public:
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

    // 0x6A4BAC, bare ret: members are left uninitialised.
    cTransmission();
    // 0x6A4BB0
    void InitGearRatios();
    // 0x6A4CB0. Parameter names INFERENSI from the
    // Automobile.cpp call site; gearChangeCount is never read
    // by the original body (TERAMATI, x3 unused). The two
    // uint8 parameters are h in the mangling, not bool (b).
    float CalculateDriveAcceleration(const float& gasPedal,
        uint8& currentGear, float& gearChangeCount,
        const float& speed, float* pEngineRevs,
        float* pEngineForce, uint8 driveWheelsOnGround,
        uint8 cheatType);
    // 0x6A5030
    void CalculateGearForSimpleCar(float speed, uint8& gear);

    // Declared in DWARF (Transmission.h:67-69) with no
    // out-of-line symbol in the original binary, so they were
    // inline in the original header (INFERENSI); bodies follow
    // the member names / offsets used by the functions above.
    float GetGearMaxVel(uint8 gear) {
        return m_GearRatio[gear].fMaxVelocity;
    }
    float GetGearChangeUpVel(uint8 gear) {
        return m_GearRatio[gear].fChangeUpVel;
    }
    float GetGearChangeDownVel(uint8 gear) {
        return m_GearRatio[gear].fChangeDownVel;
    }

    // 0x6A5084, bare ret.
    void DisplayGearRatios();
};
VALIDATE_SIZE(cTransmission, 0x68);
VALIDATE_OFFSET(cTransmission, m_nDriveType, 0x48);
VALIDATE_OFFSET(cTransmission, m_nEngineType, 0x49);
VALIDATE_OFFSET(cTransmission, m_nNumberOfGears, 0x4A);
VALIDATE_OFFSET(cTransmission, m_nFlags, 0x4C);
VALIDATE_OFFSET(cTransmission, m_fEngineAcceleration, 0x50);
VALIDATE_OFFSET(cTransmission, m_fEngineInertia, 0x54);
VALIDATE_OFFSET(cTransmission, m_fMaxVelocity, 0x58);
VALIDATE_OFFSET(cTransmission, m_fMaxFlatVelocity, 0x5C);
VALIDATE_OFFSET(cTransmission, m_fMaxReverseVelocity, 0x60);
VALIDATE_OFFSET(cTransmission, m_fVelocity, 0x64);
