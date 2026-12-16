#pragma once

#include "DecisionMakerTypes.h"

// CDecisionMakerTypesFileLoader — original decl
// Peds/PedIntelligence.h:1268 (DWARF, byte_size 0x01: empty
// class, every member static), bodies in
// Peds/PedIntelligence.cpp plus LoadDefaultDecisionMaker in
// Core/Init_overlay.cpp. All 7 ledger rows for this class are
// reimplemented in DecisionMakerTypesFileLoader.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CDecisionMaker/CDecisionMakerTypes come from
// DecisionMakerTypes.h. CONFLICT for coordinator dedupe:
// Decision.h is the canonical CDecision home, but
// DecisionMakerTypes.h still defines CDecision itself, so the
// two headers cannot be included in one TU yet. Until that is
// deduped, the .cpp reaches the reversed CDecision::
// SetDefault/Set/From bodies through asm-labelled declarations
// instead of including Decision.h; do not redefine CDecision
// here.
//
// DWARF also declares a constructor (PedIntelligence.h:1272)
// but it has no ledger symbol (inlined or dead in this build);
// not declared here, body BELUM TERBUKTI.

class CDecisionMakerTypesFileLoader {
public:
    // Statics (DWARF decl lines 1275-1276; addresses TERAMATI
    // from nm/DWARF of the locked build). char*[] in DWARF,
    // pointing at string literals.
    static char* ms_ped_DM_Names[5]; // 0x88C268
    static char* ms_grp_DM_Names[1]; // 0x88C290

    // Ledger symbols in declaration order. Bool8 parameters in
    // DWARF are uint8 here (same mangling/ABI, h not b); the
    // second LoadDecisionMaker really returns bool (DWARF).
    static void LoadDefaultDecisionMaker(); // 0x560780
    static int32 LoadDecisionMaker(const char* name, uint8 type,
                                   uint8 flag,
                                   int32 slot); // 0x5BA704
    static bool LoadDecisionMaker(const char* name,
                                  CDecisionMaker& maker); // 0x5BA844
    static void UnloadDecisionMaker(int32 slot); // 0x5BA6B4
    static void ReStart();                       // 0x5BA508
    static void GetPedDMName(int32 index, char* buf); // 0x5BA4D8
    static void GetGrpDMName(int32 index, char* buf); // 0x5BA4F0
};

VALIDATE_SIZE(CDecisionMakerTypesFileLoader, 0x1);
