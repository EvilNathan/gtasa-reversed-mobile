#pragma once

#include "../../core/Types.h"

// CPedGroupMembership — original in Peds/PedGroup.cpp, decl
// Peds/PedGroup.h:19 (DWARF, size 0x50). All 25 ledger rows
// (22 unique bodies; C1/C2 ctor, copy-ctor and D1/D2 dtor
// share bodies) reimplemented in PedGroupMembership.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout quirk (TERAMATI): the leader lives in m_pMembers[7];
// followers are m_pMembers[0..6]. The default ctor does NOT
// initialise m_pPedGroup.
//
// Integration conflicts (dedupe when integrating; do not edit
// those files from here):
// - CPed/CPedGroup are forward-declared only; ped/group fields
//   are reached by raw offset in the .cpp (CPed
//   m_pPedIntelligence +0x538, m_pPlayerData +0x540,
//   CharCreatedBy +0x548, m_nPedFlags +0x584, weapon slots
//   +0x730/m_nCurrentWeapon +0x8DC, m_areaCode +0x4B,
//   matrix +0x18/pos +0x8; CPedGroup flag byte +0x498, name
//   BELUM TERBUKTI). Placeholder definitions of CPedGroup-
//   Membership in other repo files must merge with this one.
// - operator=/SetPedGroup/SetMaxSeparation have DWARF decls
//   (PedGroup.h:42/44/50) but no ledger symbol (inlined in
//   the original); the inline bodies below are INFERENSI.

class CPed;
class CPedGroup;

class CPedGroupMembership {
public:
    static const float ms_fMaxSeparation;             // = 60.0f
    static const float ms_fPlayerGroupMaxSeparation;  // = 80.0f

    CPedGroup* m_pPedGroup;   // 0x00 (ctor leaves uninitialised)
    CPed* m_pMembers[8];      // 0x08, [7] is the leader
    float m_fMaxSeparation;   // 0x48

    // Ledger symbols in address order.
    CPedGroupMembership();                            // 0x5AAD04 C1/C2
    CPedGroupMembership(const CPedGroupMembership&);  // 0x5AAD24 C1/C2
    void From(const CPedGroupMembership&);            // 0x5AAD28
    ~CPedGroupMembership();                           // 0x5AAEE4 D1/D2
    void Flush();                                     // 0x5AAEE8
    void RemoveMember(int32);                         // 0x5AAFAC
    void RemoveAllFollowers(bool);                    // 0x5AB084
    void RemoveNFollowers(int32);                     // 0x5AB1A8
    void AddMember(CPed*, int32);                     // 0x5AB2FC
    int32 GetObjectForPedToHold();                    // 0x5AB34C
    void SetLeader(CPed*);                            // 0x5AB3B8
    bool IsFollower(const CPed*) const;               // 0x5AB598
    void RemoveMember(CPed*);                         // 0x5AB604
    void AddFollower(CPed*);                          // 0x5AB6A8
    CPed* GetLeader() const;                          // 0x5AB860
    bool IsMember(const CPed*) const;                 // 0x5AB868
    CPed* GetMember(int32) const;                     // 0x5AB910
    bool IsLeader(const CPed*) const;                 // 0x5AB91C
    int32 CountMembers() const;                       // 0x5AB938
    int32 CountMembersExcludingLeader() const;        // 0x5AB990
    void Process();                                   // 0x5AB9E4
    void AppointNewLeader();                          // 0x5ABBA4

    // No ledger symbol; INFERENSI inline bodies (see above).
    CPedGroupMembership& operator=(const CPedGroupMembership& other) {
        From(other);
        return *this;
    }
    void SetPedGroup(CPedGroup* group) { m_pPedGroup = group; }
    void SetMaxSeparation(float separation) {
        m_fMaxSeparation = separation;
    }
};

VALIDATE_SIZE(CPedGroupMembership, 0x50);
VALIDATE_OFFSET(CPedGroupMembership, m_pPedGroup, 0x0);
VALIDATE_OFFSET(CPedGroupMembership, m_pMembers, 0x8);
VALIDATE_OFFSET(CPedGroupMembership, m_fMaxSeparation, 0x48);
