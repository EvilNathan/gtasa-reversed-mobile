#pragma once

#include "../../core/Types.h"

// CPedStats — original decl Peds/PedType.h:260 (DWARF, size
// 0x34, no vtable), bodies in Peds/PedType.cpp plus Initialise/
// LoadPedStats in Core/Init_overlay.cpp. All 6 ledger rows for
// CPedStats are reimplemented in PedStats.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT verified on device.
// Claims TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// ePedStats (PedType.h:197 in the original, PEDSTAT_PLAYER=0 ..
// PEDSTAT_COWARD=42, PEDSTAT_NUM=43, DWARF) is only forward-
// declared here: Peds/Ped.h currently carries the full stand-in
// definition, so repeating it would redefine the enum when both
// headers are included (same choice as PedType.h). The fixed
// underlying type makes the forward declaration usable as a
// member/return type.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Ped.h carries a stand-in CPedStats (same layout, no
//   statics/methods) plus the full ePedStats; including both
//   headers redefines CPedStats until Ped.h drops its stand-in
//   and includes this header.
// - Core/Game.cpp reaches ms_apPedStats/LoadPedStats/Shutdown
//   through asm-labelled externs and inlines Initialise with a
//   42-entry loop; the real Initialise fills 43 entries
//   (0x8BC / 0x34, TERAMATI), so that inline copy is one entry
//   short of the original.
// - Core/FileLoader.cpp and Peds/Ped.cpp likewise use
//   asm-labelled externs for GetPedStatType/ms_apPedStats.
// - DWARF also declares GetPedStatInfo(int32) (PedType.h:286)
//   but it has no ledger symbol (inlined or dead in this
//   build); declared only below, body BELUM TERBUKTI
//   (INFERENSI: &ms_apPedStats[index]).

enum ePedStats : int32;

class CPedStats {
public:
    // Static (DWARF decl PedType.h:279; address TERAMATI).
    // Single pointer to the PEDSTAT_NUM (43) array allocated
    // by Initialise, not an array of pointers.
    static CPedStats* ms_apPedStats; // 0xC8DCE0

    ePedStats m_ePedStatType;    // 0x00
    char m_sPedStatName[24];     // 0x04
    float m_fFleeDistance;       // 0x1C
    float m_fMaxHeadingChange;   // 0x20
    int8 m_nFear;                // 0x24
    int8 m_nTemper;              // 0x25
    int8 m_nLawfulness;          // 0x26
    int8 m_nSexiness;            // 0x27
    float m_fAttackMult;         // 0x28
    float m_fDefendMult;         // 0x2C
    uint16 m_nStatFlags;         // 0x30
    int8 m_iDefaultDecisionMaker; // 0x32
    // 0x33 tail padding

    // Ledger symbols in address order; all static (DWARF).
    static void Initialise();                    // 0x55D410
    static void LoadPedStats();                  // 0x5605F8
    static void Shutdown();                      // 0x5C0830
    static CPedStats* GetPedStatInfo(char* name); // 0x5C0848
    static ePedStats GetPedStatType(char* name);  // 0x5C08A4
    static int32 FindIndexWithPedStat(CPedStats* stats); // 0x5C0904

    // Declared in DWARF, no symbol in this build (see note).
    static CPedStats* GetPedStatInfo(int32 index);
};

VALIDATE_SIZE(CPedStats, 0x34);
VALIDATE_OFFSET(CPedStats, m_ePedStatType, 0x00);
VALIDATE_OFFSET(CPedStats, m_sPedStatName, 0x04);
VALIDATE_OFFSET(CPedStats, m_fFleeDistance, 0x1C);
VALIDATE_OFFSET(CPedStats, m_fMaxHeadingChange, 0x20);
VALIDATE_OFFSET(CPedStats, m_nFear, 0x24);
VALIDATE_OFFSET(CPedStats, m_nSexiness, 0x27);
VALIDATE_OFFSET(CPedStats, m_fAttackMult, 0x28);
VALIDATE_OFFSET(CPedStats, m_fDefendMult, 0x2C);
VALIDATE_OFFSET(CPedStats, m_nStatFlags, 0x30);
VALIDATE_OFFSET(CPedStats, m_iDefaultDecisionMaker, 0x32);
