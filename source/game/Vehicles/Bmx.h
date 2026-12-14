#pragma once

#include "Bike.h" // CBike, CPed/CPlayerPed stand-ins, externals

// CBmx — original in Vehicles/Bmx.cpp (DWARF decl Bmx.h:7,
// size 0xA40). All 16 ledger CBmx rows (13 unique addresses;
// C1/C2 ctor and D1/D2 dtor share bodies, D0 adds operator
// delete) are reimplemented in Bmx.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was not
// needed, every function cross-checked against its mobile
// call list, constants and member offsets. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI in Bmx.cpp.
//
// Vtable _ZTV4CBmx @ 0x83C060, address point +0x10. DWARF
// vtable_elem_location (TERAMATI): ProcessControl slot 11,
// PreRender 18, BlowUpCar 42, SetUpWheelColModel 44,
// BurstTyre 45, ProcessDrivingAnims 47, FindWheelWidth 64,
// ProcessAI 67 (the CBike slot, overridden). No new virtuals
// beyond CBike. LaunchBunnyHopCB is static (DWARF: no this
// parameter); ProcessBunnyHop and GetFrameOffset are
// non-virtual.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Everything noted in Bike.h (CPed/CPlayerPed stand-ins,
//   Automobile.h placeholder CBike, ...) applies unchanged.
// - CPlayerPed methods used here (GetPadFromPlayer,
//   ControlButtonSprint, GetButtonSprintResults,
//   HandleSprintEnergy) are not declared on the Bike.h
//   stand-in, so Bmx.cpp declares them with asm labels
//   (original mangled names TERAMATI via PLT). Same for
//   CPed::SetMoveState and CWidgetHelpText::ConditionSatisfied.
// - The BMX_*/MTB_* lean globals below are .data floats in
//   the original (values TERAMATI, defined in Bmx.cpp);
//   BMX_PEDAL_LEANSTART is .bss (0.0f at load, TERAMATI).
//   Their owning header in the original is BELUM TERBUKTI.
// - CShadows::StoreShadowForVehicle is called through the
//   Bike.h declaration (eVehShdType); the original mangled
//   name takes VEH_SHD_TYPE, so that symbol will not match
//   until Bike.h dedupes the enum name.
// - DWARF Bool8/bool8 parameter types are spelled uint8 here
//   (same ABI, matches the mangled 'h').

// Lean-animation globals (.data, values TERAMATI).
extern float BMX_SPRINT_LEANSTART; // 0x88CF5C, pi/2
extern float BMX_SPRINT_LEANMULT;  // 0x88CF60, 0.3f
extern float BMX_PEDAL_LEANMULT;   // 0x88CF64, 0.07f
extern float MTB_SPRINT_LEANMULT;  // 0x88CF68, 0.087f
extern float MTB_PEDAL_LEANMULT;   // 0x88CF6C, 0.02f
extern float BMX_PEDAL_LEANSTART;  // 0xCA26D4, .bss

class CBmx : public CBike {
public:
    float m_fControlJump;    // 0xA18
    float m_fControlPedaling; // 0xA1C
    float m_fSprintLeanAngle; // 0xA20
    float m_fCrankAngle;     // 0xA24
    float m_fPedalAngleL;    // 0xA28
    float m_fPedalAngleR;    // 0xA2C
    float m_fMidWheelDistY;  // 0xA30
    float m_fMidWheelFracY;  // 0xA34
    bool m_bIsFreewheeling;  // 0xA38
    // 0xA39..0xA3F padding

    CBmx(int32 modelIndex, uint8 createdBy); // C1/C2 0x68A7D8
    ~CBmx() override; // D1/D2 0x68A934, D0 0x68A96C+delete

    // Virtual overrides (CEntity/CVehicle/CBike slots).
    void ProcessControl() override;              // 0x68A9AC
    void PreRender() override;                   // 0x68C254
    void BlowUpCar(CEntity* entity,
                   uint8 hideExplosion) override; // 0x68CBE8, empty
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x68CBEC, false
    bool BurstTyre(uint8 tyre,
                   bool physicalEffect) override; // 0x68CBF4, false
    void ProcessDrivingAnims(CPed* ped,
                             uint8 blend) override; // 0x68B948
    float FindWheelWidth(bool rear) override;       // 0x68CBFC, 0.07f
    bool ProcessAI(uint32& extraHandlingFlags) override; // 0x68AB64

    // Non-virtual methods (ledger addresses).
    void ProcessBunnyHop(); // 0x68B684
    void GetFrameOffset(float& offset, float& angle); // 0x68C200
    static void LaunchBunnyHopCB(CAnimBlendAssociation* assoc,
                                 void* data); // 0x68C0DC
};

VALIDATE_SIZE(CBmx, 0xA40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBmx, m_fControlJump, 0xA18);
VALIDATE_OFFSET(CBmx, m_fControlPedaling, 0xA1C);
VALIDATE_OFFSET(CBmx, m_fSprintLeanAngle, 0xA20);
VALIDATE_OFFSET(CBmx, m_fCrankAngle, 0xA24);
VALIDATE_OFFSET(CBmx, m_fPedalAngleL, 0xA28);
VALIDATE_OFFSET(CBmx, m_fPedalAngleR, 0xA2C);
VALIDATE_OFFSET(CBmx, m_fMidWheelDistY, 0xA30);
VALIDATE_OFFSET(CBmx, m_fMidWheelFracY, 0xA34);
VALIDATE_OFFSET(CBmx, m_bIsFreewheeling, 0xA38);
#pragma GCC diagnostic pop
