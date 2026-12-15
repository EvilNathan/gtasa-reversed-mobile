#pragma once

#include "../../core/Types.h"
#include "EventDamage.h" // CPedDamageResponse, eWeaponType/ePedPieceTypes fwd

// CPedDamageResponseCalculator — Event/Events.cpp in the original
// (DWARF Event/Events.h:630, byte_size 0x18). All 11 ledger rows
// (9 unique symbols; C1/C2 and D1/D2 share bodies) are
// reimplemented in PedDamageResponseCalculator.cpp from the arm64
// disassembly at 0x443B58..0x444628 (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
//
// Layout/member names/accessibility are DWARF (TERAMATI; the
// private section is INFERENSI from DWARF omitting
// DW_AT_accessibility for the helpers at Events.h:643-648 while
// the public ones at 633-641 carry it). CPed/CEntity stay opaque
// (forward-declared in EventDamage.h); fields are reached by
// DWARF offset in the .cpp.

class CPedDamageResponseCalculator {
public:
    static float ms_fStealthKillDamage; // 0x85F948, = 5555.55f

    // 0x443B58. Param order/names INFERENSI from the members set.
    CPedDamageResponseCalculator(const CEntity* inflictor, float rawDamage,
                                 eWeaponType weaponUsed,
                                 ePedPieceTypes hitZone,
                                 bool jumpedOutOfMovingCar);
    ~CPedDamageResponseCalculator(); // 0x443B70, empty

    void AdjustPedDamage(CPed* ped); // 0x444370
    void ComputeDamageResponse(CPed* ped, CPedDamageResponse& response,
                               bool speak); // 0x443B74

private:
    void AccountForPedDamageStats(CPed* ped,
                                  CPedDamageResponse& response); // 0x443EFC
    void AccountForPedArmour(CPed* ped,
                             CPedDamageResponse& response); // 0x444044
    void ComputeWillKillPed(CPed* ped, CPedDamageResponse& response,
                            bool speak); // 0x44410C
    bool ComputeWillForceDeath(CPed* ped,
                               CPedDamageResponse& response); // 0x44441C
    bool IsBleedingWeapon(CPed* ped);                          // 0x444320

    const CEntity* m_pInflictor;   // 0x00
    float m_fRawDamage;            // 0x08
    ePedPieceTypes m_eHitZone;     // 0x0C
    eWeaponType m_eWeaponUsed;     // 0x10
    bool m_bJumpedOutOfMovingCar;  // 0x14

    // Layout checks in complete-class context (members private).
    static void LayoutCheck() {
        VALIDATE_SIZE(CPedDamageResponseCalculator, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
        VALIDATE_OFFSET(CPedDamageResponseCalculator, m_pInflictor, 0x0);
        VALIDATE_OFFSET(CPedDamageResponseCalculator, m_fRawDamage, 0x8);
        VALIDATE_OFFSET(CPedDamageResponseCalculator, m_eHitZone, 0xC);
        VALIDATE_OFFSET(CPedDamageResponseCalculator, m_eWeaponUsed, 0x10);
        VALIDATE_OFFSET(CPedDamageResponseCalculator,
                        m_bJumpedOutOfMovingCar, 0x14);
#pragma GCC diagnostic pop
    }
};
