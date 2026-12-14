#pragma once

#include "Automobile.h" // CAutomobile, CVehicle, CPad, CTimer, CCheat, ...

// CQuadBike — original in Vehicles/QuadBike.cpp (DWARF decl
// QuadBike.h:12, size 0xC00, base CAutomobile). All 16 ledger
// CQuadBike rows (13 unique addresses; C1/C2 ctor and D1/D2
// dtor share bodies) are reimplemented in QuadBike.cpp from
// the arm64 disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was logic/
// name reference only, every function cross-checked against
// its mobile call list, constants and member offsets. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI in QuadBike.cpp.
//
// Vtable _ZTV9CQuadBike @ 0x83CBA8, address point +0x10, 72
// slots TERAMATI from relocations: same slots as CAutomobile
// (see Automobile.h), with overrides at 11 ProcessControl,
// 18 PreRender, 25 ProcessControlInputs, 47
// ProcessDrivingAnims, 48 GetRideAnimData, 49
// SetupSuspensionLines, 51 Fix, 52 SetupDamageAfterLoad, 67
// ProcessAI, 68 ResetSuspension, 71 ProcessSuspension. No new
// virtuals.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h is included for CAutomobile and its stand-ins
//   (see its header note). Bike.h cannot be included next to
//   it (duplicate CPed/CWorld/... stand-ins), so
//   tBikeHandlingData below duplicates Bike.h's DWARF-layout
//   definition and CBike::ProcessRiderAnims is reached through
//   an asm-labelled free function in QuadBike.cpp; dedupe
//   both against Bike.h when the stand-ins merge.
// - CRideAnimData (Vehicle.h) has no ctor/dtor declared; the
//   originals (0x6A5088/0x6A5098) are called through asm-label
//   helpers in QuadBike.cpp, as in Bike.cpp.

// tBikeHandlingData (Vehicles/handlingMgr.h:533, size 0x40,
// DWARF layout TERAMATI; duplicate of Bike.h, see note above).
struct tBikeHandlingData {
    int32 nVehicleID;        // 0x00 (tVehicleType)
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
    float fWheelieSteerMult; // 0x34
    float fRearBalanceMult;  // 0x38
    float fFrontBalanceMult; // 0x3C
};
VALIDATE_SIZE(tBikeHandlingData, 0x40);
VALIDATE_OFFSET(tBikeHandlingData, fLeanFwdCOMMult, 0x4);
VALIDATE_OFFSET(tBikeHandlingData, fMaxBankAngle, 0x14);
VALIDATE_OFFSET(tBikeHandlingData, fNoRiderCOMz, 0x28);
VALIDATE_OFFSET(tBikeHandlingData, fFrontBalanceMult, 0x3C);

// Quad tuning globals (.data init values TERAMATI; owning TU
// BELUM TERBUKTI, defined in QuadBike.cpp like Trailer's).
extern CVector vecQuadResistance;    // 0x88DC50, {0.995, 0.995, 1}
extern bool bDoQuadDamping;          // 0x88DC5C, .data 1
extern float QUAD_HBSTEER_ANIM_MULT; // 0x88DC60, .data -0.4

class CQuadBike : public CAutomobile {
public:
    tBikeHandlingData* pBikeHandling; // 0xBC8
    CRideAnimData RideAnimData;       // 0xBD0
    float m_fSwingArmLength;          // 0xBEC
    float m_fForkYOffset;             // 0xBF0
    float m_fForkZOffset;             // 0xBF4
    float m_fSteerAngleTan;           // 0xBF8
    uint8 bWheelieForCamera : 1;      // 0xBFC bit 0 (ctor ands ~1)
    // 0xBFD..0xBFF tail padding

    CQuadBike(int32 modelIndex, uint8 createdBy); // C1/C2 0x69DA18
    ~CQuadBike() override; // D1/D2 0x69DABC, D0 0x69DAF4+delete

    // Virtual overrides (slots in the header note).
    void ProcessControl() override;              // 0x69DB44
    void PreRender() override;                   // 0x69E3A0
    void ProcessControlInputs(uint8 player) override; // 0x69E2C0
    void ProcessDrivingAnims(CPed* ped, uint8 blend) override; // 0x69E378
    CRideAnimData* GetRideAnimData() override;   // 0x69E69C
    void SetupSuspensionLines() override;        // 0x69DB34
    void Fix() override;                         // 0x69E584
    void SetupDamageAfterLoad() override;        // 0x69E648
    bool ProcessAI(uint32& extraHandlingFlags) override; // 0x69DDC4
    void ResetSuspension() override;             // 0x69DB40
    void ProcessSuspension() override;           // 0x69E374
};

VALIDATE_SIZE(CQuadBike, 0xC00);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CQuadBike, pBikeHandling, 0xBC8);
VALIDATE_OFFSET(CQuadBike, RideAnimData, 0xBD0);
VALIDATE_OFFSET(CQuadBike, m_fSwingArmLength, 0xBEC);
VALIDATE_OFFSET(CQuadBike, m_fForkYOffset, 0xBF0);
VALIDATE_OFFSET(CQuadBike, m_fForkZOffset, 0xBF4);
VALIDATE_OFFSET(CQuadBike, m_fSteerAngleTan, 0xBF8);
#pragma GCC diagnostic pop
