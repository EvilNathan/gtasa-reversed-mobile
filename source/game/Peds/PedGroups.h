#pragma once

#include "../../core/Types.h"
#include "PedGroupIntelligence.h"
#include "PedGroupMembership.h"

// CPedGroups — original in Peds/PedGroup.cpp (Save/Load in
// SaveLoad/savegame_overlay.cpp), decl Peds/PedGroup.h:475
// (DWARF, size 0x01: all-static class). All 14 ledger rows
// reimplemented in PedGroups.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CPedGroup (PedGroup.h:422, DWARF size 0x4A0) is defined
// here only because ms_groups is CPedGroup[8] by value; its
// own 14 ledger rows are NOT reversed yet, so only the
// layout plus ctor/dtor/Process declarations (external,
// unmapped) live here. Integration conflict: move this
// definition to a PedGroup.h when CPedGroup is reversed and
// merge the placeholder CPedGroup/CPedGroups definitions in
// other repo files (World.cpp, GangWars.cpp, Train.h,
// TheScripts.cpp, Ped.cpp, PlayerPed.cpp, ...) with this
// one; note some placeholders declare ms_activeGroups as
// uint8[8] where DWARF says bool[8].
//
// CountTasks(SArray<CTask*>&)/CountEvents (PedGroup.h:
// 491-492) have DWARF declarations but no ledger symbol
// (inlined or dead in the original); not declared here,
// bodies BELUM TERBUKTI.

class CPedGroup {
public:
    CPed* m_lastPedRespondedTo;            // 0x000
    bool m_followLeader;                   // 0x008 (bool8)
    CPedGroupMembership m_membership;       // 0x010
    CPedGroupIntelligence m_intelligence;  // 0x060
    int8 m_iGroupCreatedBy;                // 0x498

    CPedGroup();   // external, 0x5B1C24, not yet reversed
    ~CPedGroup();  // external, 0x5B1C7C, not yet reversed
    void Process(); // external, 0x5B1CA4, not yet reversed
};

VALIDATE_SIZE(CPedGroup, 0x4A0);
VALIDATE_OFFSET(CPedGroup, m_lastPedRespondedTo, 0x0);
VALIDATE_OFFSET(CPedGroup, m_followLeader, 0x8);
VALIDATE_OFFSET(CPedGroup, m_membership, 0x10);
VALIDATE_OFFSET(CPedGroup, m_intelligence, 0x60);
VALIDATE_OFFSET(CPedGroup, m_iGroupCreatedBy, 0x498);

class CPedGroups {
public:
    static bool ms_activeGroups[8];        // 0xC8C150
    static uint16 ScriptReferenceIndex[8]; // 0xC8C158
    static CPedGroup ms_groups[8];         // 0xC89C20
    static bool ms_bIsPlayerOnAMission;    // 0xC8C168
    static int32 ms_iNoOfPlayerKills;      // 0xC8C16C

    // Ledger symbols in address order.
    static void Save();                             // 0x57B104
    static void Load();                             // 0x57C0F0
    static CPedGroup* GetPedsGroup(const CPed*);    // 0x5AE408
    static int32 GetGroupId(CPedGroup*);            // 0x5B17D8
    static int32 AddGroup();                        // 0x5B232C
    static void RemoveGroup(int32);                 // 0x5B2454
    static void RemoveAllFollowersFromGroup(int32); // 0x5B24A8
    static void Init();                             // 0x5B24DC
    static void Process();                          // 0x5B26B0
    static void RegisterKillByPlayer();             // 0x5B2940
    static void CleanUpForShutDown();               // 0x5B2968
    static bool IsGroupLeader(CPed*);               // 0x5B2A5C
    static bool IsInPlayersGroup(const CPed*);      // 0x5B2B48
    static bool AreInSameGroup(const CPed*,
                               const CPed*);        // 0x5B2BD4
};

VALIDATE_SIZE(CPedGroups, 0x1);
