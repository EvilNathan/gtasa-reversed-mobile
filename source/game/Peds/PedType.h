#pragma once

#include "../../core/Types.h"

// CPedType / CAcquaintance / ePedType — original decl
// Peds/PedType.h:22 (ePedType), :107 (CAcquaintance, size
// 0x14), :156 (CPedType, size 0x14); bodies in Peds/PedType.cpp
// plus Save/Load in SaveLoad/savegame_overlay.cpp. All 13 ledger
// rows for CPedType are reimplemented in PedType.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CAcquaintance is defined here only because CPedType holds it
// by value and this is its original header; its own 5 ledger
// rows are still unmapped, so only declarations are given and
// the bodies stay external (SetAcquaintances 0x5C0788,
// GetAcquaintances 0x5C0940, SetAsAcquaintance 0x5C0948,
// ClearAsAcquaintance 0x5C09F0, ClearAcquaintances 0x5C0A0C).
// Its inline ctor/copy-ctor/dtor/operator=/Initialise/From
// (PedType.h:111-146, DWARF) have no out-of-line symbol and are
// not declared; bodies BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Ped.h carries a stand-in CAcquaintance (member only)
//   and a full ePedStats (PedType.h:197 in the original);
//   including both headers redefines CAcquaintance until Ped.h
//   drops its stand-in. ePedStats is deliberately not repeated
//   here for the same reason; CPedType does not use it.
// - Core/Cheat.cpp, Core/GangWars.cpp and Core/GameLogic.cpp
//   carry local stand-in CPedType/CAcquaintance declarations.
// - Several headers forward-declare `enum ePedType : int32;`
//   (Population.h, PopCycle.h, Heli.h, PedWeaponTimeModelInfo.h);
//   those are compatible with the full definition below.
// - DWARF also declares FindPedFlag/IsFemaleType/IsGangType
//   (PedType.h:172-184) but none has a ledger symbol (inlined
//   or dead in this build); declared only below, bodies
//   BELUM TERBUKTI. FindPedFlag's logic is what LoadPedData
//   inlines per token (TERAMATI), see PedType.cpp.

enum ePedType : int32 {
    PEDTYPE_PLAYER1 = 0,
    PEDTYPE_PLAYER2 = 1,
    PEDTYPE_PLAYER_NETWORK = 2,
    PEDTYPE_PLAYER_UNUSED = 3,
    PEDTYPE_CIVMALE = 4,
    PEDTYPE_CIVFEMALE = 5,
    PEDTYPE_COP = 6,
    PEDTYPE_GANG1 = 7,
    PEDTYPE_GANG2 = 8,
    PEDTYPE_GANG3 = 9,
    PEDTYPE_GANG4 = 10,
    PEDTYPE_GANG5 = 11,
    PEDTYPE_GANG6 = 12,
    PEDTYPE_GANG7 = 13,
    PEDTYPE_GANG8 = 14,
    PEDTYPE_GANG9 = 15,
    PEDTYPE_GANG10 = 16,
    PEDTYPE_DEALER = 17,
    PEDTYPE_MEDIC = 18,
    PEDTYPE_FIRE = 19,
    PEDTYPE_CRIMINAL = 20,
    PEDTYPE_BUM = 21,
    PEDTYPE_PROSTITUTE = 22,
    PEDTYPE_SPECIAL = 23,
    PEDTYPE_MISSION1 = 24,
    PEDTYPE_MISSION2 = 25,
    PEDTYPE_MISSION3 = 26,
    PEDTYPE_MISSION4 = 27,
    PEDTYPE_MISSION5 = 28,
    PEDTYPE_MISSION6 = 29,
    PEDTYPE_MISSION7 = 30,
    PEDTYPE_MISSION8 = 31,
    PEDTYPE_LAST_PEDTYPE = 32,
};

// Acquaintance slots in m_nAcquaintances[5]. Only the four
// LoadPedData parses are TERAMATI from its string compares and
// store offsets (Respect +0x00, Like +0x04, Dislike +0x0C,
// Hate +0x10); slot 2 is never written by LoadPedData and its
// name is BELUM TERBUKTI (INFERENSI: the fear slot other code
// uses), so no enumerator is invented for it.

class CAcquaintance {
public:
    uint32 m_nAcquaintances[5]; // 0x00

    // User-declared (inline, empty) dtor: TERAMATI from
    // CPedType::Initialise/Shutdown -- operator new[] of
    // 0x288 (8-byte cookie holding 32 + 32 * 0x14) and
    // Shutdown freeing ptr-8 (disasm 0x5C0294/0x5C077C)
    // only happen when the element type is nontrivially
    // destructible. Without this, rev allocated 0x280
    // with no cookie and Shutdown freed ptr (batch49
    // ped_wave13 q232 sig6 against the cookie fixture).
    ~CAcquaintance() {}

    // External, unmapped (see header note).
    void SetAcquaintances(int32, uint32);        // 0x5C0788
    uint32 GetAcquaintances(int32) const;        // 0x5C0940
    void SetAsAcquaintance(int32, uint32);       // 0x5C0948
    void ClearAsAcquaintance(int32, uint32);     // 0x5C09F0
    void ClearAcquaintances(int32);              // 0x5C0A0C
};

VALIDATE_SIZE(CAcquaintance, 0x14);
VALIDATE_OFFSET(CAcquaintance, m_nAcquaintances, 0x0);

class CPedType {
public:
    // Static (DWARF decl PedType.h:164; address TERAMATI).
    // Single pointer to the PEDTYPE_LAST_PEDTYPE array
    // allocated by Initialise, not an array of pointers.
    static CPedType* ms_apPedTypes; // 0xC8DCD8

    CAcquaintance m_acquaintances; // 0x00

    // Ledger symbols in address order. In the two-argument
    // acquaintance accessors the FIRST argument is the
    // acquaintance slot and the second the ped type (TERAMATI
    // from the indexing: slot<<2 off ms_apPedTypes[type]).
    static bool Save();  // 0x5809E0
    static bool Load();  // 0x580B20
    static void Initialise();   // 0x5C0294
    static void LoadPedData();  // 0x5C02CC
    static void Shutdown();     // 0x5C076C
    static ePedType FindPedType(char* name); // 0x5C0790
    static uint32 GetPedFlag(int32 type);    // 0x5C081C
    static const CAcquaintance&
    GetPedTypeAcquaintances(int32 type);     // 0x5C0A14
    static uint32 GetPedTypeAcquaintances(int32 acquaintance,
                                          int32 type); // 0x5C0A30
    static void SetPedTypeAsAcquaintance(int32 acquaintance,
                                         int32 type,
                                         uint32 flag); // 0x5C0A50
    static void ClearPedTypeAsAcquaintance(int32 acquaintance,
                                           int32 type,
                                           uint32 flag); // 0x5C0B3C
    static void ClearPedTypeAcquaintances(int32 acquaintance,
                                          int32 type); // 0x5C0B70
    static bool
    PoliceDontCareAboutCrimesAgainstPedType(int32 type); // 0x5C0B90

    // Declared in DWARF, no symbol in this build (see note).
    static uint32 FindPedFlag(char* name);
    static bool IsFemaleType(int32 type);
    static bool IsGangType(int32 type);
};

VALIDATE_SIZE(CPedType, 0x14);
VALIDATE_OFFSET(CPedType, m_acquaintances, 0x0);

// PedType.cpp:24 (DWARF), 0x88C2B8. Non-const char* in the
// original; contents TERAMATI from the locked build's
// relocations (note FIREMAN for PEDTYPE_FIRE).
extern char* aPedTypeNames[PEDTYPE_LAST_PEDTYPE];
