#pragma once

#include "../../core/Types.h"
#include "PedGroupIntelligence.h"
#include "PedGroupMembership.h"

// CPedGroup — original in Peds/PedGroup.cpp, decl
// Peds/PedGroup.h:422 (DWARF, size 0x4A0). All 14 ledger
// rows (12 unique bodies; C1/C2 ctor and D1/D2 dtor share
// bodies) reimplemented in PedGroup.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflict: PedGroups.h also defines CPedGroup
// (layout only, because ms_groups is CPedGroup[8] by value)
// — the two headers must not be included together until
// that definition is replaced by an include of this one.
// Placeholder CPedGroup definitions in other repo files
// (GangWars.cpp, ...) must likewise merge with this one.
// Inline accessors the original header presumably had
// (GetMembership/GetIntelligence/...) have no ledger
// symbol; not declared here, bodies BELUM TERBUKTI.

class CPed;
class CVehicle;
class CVector;

class CPedGroup {
public:
    CPed* m_lastPedRespondedTo;            // 0x000
    bool m_followLeader;                   // 0x008 (bool8)
    CPedGroupMembership m_membership;       // 0x010
    CPedGroupIntelligence m_intelligence;  // 0x060
    int8 m_iGroupCreatedBy;                // 0x498

    // Ledger symbols in address order.
    CPedGroup();                                    // 0x5B1C24 C1/C2
    ~CPedGroup();                                   // 0x5B1C7C D1/D2
    void Process();                                 // 0x5B1CA4
    void Flush();                                   // 0x5B1CCC
    void RemoveAllFollowers();                      // 0x5B1CFC
    void Teleport(const CVector&);                  // 0x5B1D08
    void PlayerGaveCommand_Attack(CPed*, CPed*);    // 0x5B1ED4
    void PlayerGaveCommand_Gather(CPed*);           // 0x5B1F9C
    CPed* GetClosestGroupPed(CPed*, float*);        // 0x5B20C8
    bool IsAnyoneUsingCar(const CVehicle&) const;   // 0x5B2164
    float FindDistanceToFurthestMember();           // 0x5B2208
    float FindDistanceToNearestMember(CPed**);      // 0x5B2294
};

VALIDATE_SIZE(CPedGroup, 0x4A0);
VALIDATE_OFFSET(CPedGroup, m_lastPedRespondedTo, 0x0);
VALIDATE_OFFSET(CPedGroup, m_followLeader, 0x8);
VALIDATE_OFFSET(CPedGroup, m_membership, 0x10);
VALIDATE_OFFSET(CPedGroup, m_intelligence, 0x60);
VALIDATE_OFFSET(CPedGroup, m_iGroupCreatedBy, 0x498);
