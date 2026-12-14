#pragma once

#include "Automobile.h" // CAutomobile, CVehicle, CTimer, ...

// CMonsterTruck — original in Vehicles/MonsterTruck.cpp
// (DWARF decl MonsterTruck.h:16, size 0xBE0, base
// CAutomobile). All 15 ledger CMonsterTruck rows (13 unique
// addresses; C1/C2 ctor and D1/D2 dtor share bodies) are
// reimplemented in MonsterTruck.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was
// logic/name reference only, every function cross-checked
// against its mobile call list, constants and member
// offsets. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI in
// MonsterTruck.cpp.
//
// Vtable _ZTV13CMonsterTruck @ 0x83C708, address point
// +0x10, 72 slots TERAMATI from relocations: same slots as
// CAutomobile (see Automobile.h), with overrides at 11
// ProcessControl, 18 PreRender, 23 ProcessEntityCollision,
// 24 ProcessControlCollisionCheck, 44 SetUpWheelColModel,
// 45 BurstTyre, 49 SetupSuspensionLines, 68
// ResetSuspension, 71 ProcessSuspension. No new virtuals.
// ExtendSuspension is non-virtual (DWARF); the identical
// wheel-extension loop is inlined into ProcessControl and
// ProcessControlCollisionCheck in the original.
// ProcessEntityCollision is protected in DWARF (public in
// the bases); access does not affect the mangled name.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.cpp reads DUMPER_COL_ANGLEMULT through an
//   asm label spelled _ZN13CMonsterTruck19DUMPER... (19);
//   the real symbol is ...20DUMPER_COL_ANGLEMULTE (nm
//   0x88DC14), defined in MonsterTruck.cpp. Fix the label
//   in Automobile.cpp when integrating.
// - Cheat.cpp / CarCtrl.cpp carry local CMonsterTruck
//   forward declarations deriving from CVehicle; dedupe
//   against this header when integrating.
// - fWheelExtensionRate (0x88DC18, .data 0.1) is defined
//   in MonsterTruck.cpp like QuadBike's tuning globals;
//   its owning TU is BELUM TERBUKTI.

extern float fWheelExtensionRate; // 0x88DC18, .data 0.1

class CMonsterTruck : public CAutomobile {
public:
    float m_aBigTyreCompression[4]; // 0xBC8
    float m_fWheelRadius;           // 0xBD8
    // 0xBDC..0xBDF tail padding

    static float DUMPER_COL_ANGLEMULT; // 0x88DC14, .data 0.0002

    CMonsterTruck(int32 modelIndex, uint8 createdBy); // C1/C2 0x697D68
    ~CMonsterTruck() override; // D1/D2 0x697DC4, D0 0x697DC8+delete

    // Virtual overrides (slots in the header note).
    void SetupSuspensionLines() override;    // 0x697DEC
    void ResetSuspension() override;         // 0x698054
    void ProcessControl() override;          // 0x698090
    void ProcessControlCollisionCheck(bool a) override; // 0x6983D0
    void ProcessSuspension() override;       // 0x69859C
    void PreRender() override;               // 0x698B2C
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x698F48, false
    bool BurstTyre(uint8 tyre, bool a) override;            // 0x698F50, false

    // Non-virtual (DWARF MonsterTruck.h:44).
    void ExtendSuspension(); // 0x6982E8

protected:
    int32 ProcessEntityCollision(CEntity* entity,
                                 CColPoint* colPoints) override; // 0x698C6C
};

VALIDATE_SIZE(CMonsterTruck, 0xBE0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CMonsterTruck, m_aBigTyreCompression, 0xBC8);
VALIDATE_OFFSET(CMonsterTruck, m_fWheelRadius, 0xBD8);
#pragma GCC diagnostic pop
