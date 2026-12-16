#pragma once

#include "Ped.h" // CPed (size 0x988)

// CCopPed — original in Peds/CopPed.cpp (DWARF decl CopPed.h:54,
// size 0x9C8). All 10 ledger CCopPed rows (8 unique addresses;
// C1/C2 ctor and D1/D2 dtor share bodies, D0 deleting dtor
// 0x5943F8 is compiler-generated from ~CCopPed +
// CPed::operator delete) are reimplemented in CopPed.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV7CCopPed @ 0x831C80 (address point +0x10): CPed's
// 27 slots with only the destructor (slots 0/1) and
// ProcessControl (slot 11) overridden (relocations TERAMATI).
//
// Layout note: m_bRoadBlockCop/m_bRemoveIfNonVisible live in
// CPed's tail padding (0x984/0x985, DWARF); the Itanium layout
// reproduces this because CPed's last member ends at 0x984.
//
// Integration conflicts (do not edit those files from here):
// - eCopType below is the full DWARF enum (CopPed.h:40); any
//   other full definition must dedupe against this one.
// - CopPed.cpp reaches CWanted/CCamera/CWorld/CTimer/CStreaming
//   via asm-labelled externals instead of including their
//   headers, because those headers carry stand-in CPed/CPhysical
//   definitions that cannot coexist with Ped.h (see Ped.h
//   header note). Fields reached by raw offset are noted there.

enum eCopType : int32 {
    COPTYPE_NORMAL = 0,
    COPTYPE_MOTORCYCLE = 1,
    COPTYPE_SWAT = 2,
    COPTYPE_HELI_SWAT = 3,
    COPTYPE_FBI = 4,
    COPTYPE_ARMY = 5,
    COPTYPE_MIAMIVICE = 6,
    COPTYPE_RURAL = 7,
};

class CCopPed : public CPed {
public:
    bool m_bRoadBlockCop;      // 0x984 (CPed tail padding)
    bool m_bRemoveIfNonVisible; // 0x985
    // 0x986..0x987 padding
    eCopType m_CopType;        // 0x988
    int32 m_nStuckCounter;     // 0x98C

    CCopPed(eCopType copType); // C1/C2 0x594024
    ~CCopPed() override;       // D1/D2 0x5941E8, D0 0x5943F8

    void ProcessControl() override; // 0x594464

    // Header-inline in the original (DWARF decls CopPed.h:84-92,
    // no symbols); bodies INFERENSI from the declarations.
    void SetIAmDriver(bool isDriver) { m_bIAmDriver = isDriver; }
    bool IAmDriver() { return m_bIAmDriver; }
    void SetPartner(CCopPed* partner); // 0x5945F8
    CCopPed* GetPartner() { return m_pPartner; }
    int32 AddCriminalToKill(CPed* criminal); // 0x594648
    // The criminal argument is ignored by the original
    // (TERAMATI): only the slot index is used, unchecked.
    void RemoveCriminalToKill(CPed* criminal, int32 index); // 0x5948E8
    CPed* GetCriminalToKill(int32 index) {
        return m_aCriminalsImAfter[index];
    }
    void ClearCriminalsToKill(); // 0x59424C

    // Protected in DWARF; public here so VALIDATE_OFFSET can
    // name them (same compromise as other reversed headers).
    CCopPed* m_pPartner;          // 0x990
    CPed* m_aCriminalsImAfter[5]; // 0x998
    bool m_bIAmDriver;            // 0x9C0
    // 0x9C1..0x9C7 tail padding

};

VALIDATE_SIZE(CCopPed, 0x9C8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CCopPed, m_bRoadBlockCop, 0x984);
VALIDATE_OFFSET(CCopPed, m_bRemoveIfNonVisible, 0x985);
VALIDATE_OFFSET(CCopPed, m_CopType, 0x988);
VALIDATE_OFFSET(CCopPed, m_nStuckCounter, 0x98C);
VALIDATE_OFFSET(CCopPed, m_pPartner, 0x990);
VALIDATE_OFFSET(CCopPed, m_aCriminalsImAfter, 0x998);
VALIDATE_OFFSET(CCopPed, m_bIAmDriver, 0x9C0);
#pragma GCC diagnostic pop
