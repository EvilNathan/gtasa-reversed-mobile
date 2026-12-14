#pragma once

#include "../../core/Types.h"

// CDecisionMakerTypes — original decl Peds/PedIntelligence.h:1101
// (DWARF, size 0xF1C0), bodies in Peds/PedIntelligence.cpp plus
// Init/LoadEventIndices in Core/Init_overlay.cpp and Save/Load in
// SaveLoad/savegame_overlay.cpp. All 13 ledger rows for this
// class are reimplemented in DecisionMakerTypes.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CDecision (PedIntelligence.h:886, 0x3C) and CDecisionMaker
// (PedIntelligence.h:1002, 0x99C) are defined here only because
// CDecisionMakerTypes holds them by value; no canonical header
// defines them yet. Their own ledger rows are still unmapped:
// only the declarations this class calls are given, bodies stay
// external (CDecisionMaker ctor 0x3F8684, CDecision::operator=
// 0x5BF870, CDecision::Add 0x5B9508, CDecision::MakeDecision
// 0x5B9850). Move both classes to the PedIntelligence header
// when that owner lands; do not duplicate them elsewhere.
//
// Integration conflicts (do not edit those files from here):
// - Scripts/TheScripts.cpp carries a stand-in CDecisionMakerTypes
//   with ScriptReferenceIndex[16]/m_bIsActive[16]; DWARF says
//   [20] for both (and m_bIsActive is a static, not a member).
// - Events/EventEditableResponse.cpp declares MakeDecision(CPed)
//   as returning int16; DWARF says void (decision goes through
//   the two int16 references), which is what is declared here.
// - DWARF also declares GetDecisionMakerTypes/Init/Flush/
//   SetDefault*DecisionMaker/GetEventIndex/~CDecisionMakerTypes
//   (PedIntelligence.h:1141-1216) but none has a ledger symbol
//   (inlined or dead in this build); not declared here, bodies
//   BELUM TERBUKTI. The lazy-singleton pattern at the call sites
//   (allocate 0xF1C0, construct, publish in m_pPedDecisionTypes)
//   is what GetDecisionMakerTypes inlines to (TERAMATI in
//   EventEditableResponse.cpp).

class CPed;
class CPedGroup;

class CDecision {
public:
    int32 m_tasks[6];     // 0x00 eTaskType[6] in DWARF
    uint8 m_probs[6][4];  // 0x18
    bool m_bools[6][2];   // 0x30

    // External, unmapped (see header note).
    CDecision& operator=(const CDecision&); // 0x5BF870
    void Add(int32, float*, int32*);        // 0x5B9508
    void MakeDecision(int32, bool, int32, int32, int32, int32,
                      int16&, int16&) const; // 0x5B9850
};

VALIDATE_SIZE(CDecision, 0x3C);
VALIDATE_OFFSET(CDecision, m_tasks, 0x0);
VALIDATE_OFFSET(CDecision, m_probs, 0x18);
VALIDATE_OFFSET(CDecision, m_bools, 0x30);

class CDecisionMaker {
public:
    CDecision m_decisions[41]; // 0x00

    CDecisionMaker(); // external, unmapped, 0x3F8684
};

VALIDATE_SIZE(CDecisionMaker, 0x99C);
VALIDATE_OFFSET(CDecisionMaker, m_decisions, 0x0);

class CDecisionMakerTypes {
public:
    // Anonymous enum, PedIntelligence.h:1135 (DWARF).
    enum {
        DEFAULT_DECISION_MAKER = -1,
        PLAYER_DECISION_MAKER = -2,
    };

    // Statics (DWARF decl lines 1221-1223, 1253; addresses
    // TERAMATI from nm of the locked build).
    static bool m_bIsActive[20];            // 0xC8C2F8
    static uint16 ScriptReferenceIndex[20]; // 0xC8C30C, UInt16[20]
    static uint8 m_types[20];               // 0xC8C334
    static CDecisionMakerTypes* m_pPedDecisionTypes; // 0xC8C170

    int32 m_iNoOfDecisionMakers;                 // 0x0000
    CDecisionMaker m_decisionMakers[20];         // 0x0004
    int32 m_eventIndices[96];                    // 0xC034
    CDecisionMaker m_defaultRandomPedDecisionMaker;       // 0xC1B4
    CDecisionMaker m_defaultMissionPedDecisionMaker;      // 0xCB50
    CDecisionMaker m_defaultPlayerPedDecisionMaker;       // 0xD4EC
    CDecisionMaker m_defaultRandomPedGroupDecisionMaker;  // 0xDE88
    CDecisionMaker m_defaultMissionPedGroupDecisionMaker; // 0xE824

    // Ledger symbols in address order. Bool8 parameters in
    // DWARF are uint8 here (same mangling/ABI).
    CDecisionMakerTypes(); // 0x3F850C C1/C2
    void LoadEventIndices(int32*, const char*); // 0x560BA4
    void Save();                                // 0x57B45C
    void Load();                                // 0x57C3AC
    bool HasResponse(const CPed&, const int32*, int32) const; // 0x5B8524
    void LoadEventIndices();                    // 0x5B9E74
    void MakeDecision(const CPed&, int32, int32, bool, int32,
                      int32, int32, int32, bool, int16&,
                      int16&) const;            // 0x5B9E88
    int32 MakeDecision(const CPedGroup&, int32, int32, bool,
                       int32, int32, int32, int32) const; // 0x5B9F54
    int32 AddDecisionMaker(const CDecisionMaker&, uint8, uint8,
                           int32);              // 0x5BA00C
    void RemoveDecisionMaker(int32);            // 0x5BA100
    int32 CopyDecisionMaker(int32, int32, uint8); // 0x5BA374
    void FlushDecisionMakerEventResponse(int32, int32); // 0x5BA460
    void AddEventResponse(int32, int32, int32, float*,
                          int32*);              // 0x5BA4A8
};

VALIDATE_SIZE(CDecisionMakerTypes, 0xF1C0);
VALIDATE_OFFSET(CDecisionMakerTypes, m_iNoOfDecisionMakers, 0x0);
VALIDATE_OFFSET(CDecisionMakerTypes, m_decisionMakers, 0x4);
VALIDATE_OFFSET(CDecisionMakerTypes, m_eventIndices, 0xC034);
VALIDATE_OFFSET(CDecisionMakerTypes,
                m_defaultRandomPedDecisionMaker, 0xC1B4);
VALIDATE_OFFSET(CDecisionMakerTypes,
                m_defaultMissionPedDecisionMaker, 0xCB50);
VALIDATE_OFFSET(CDecisionMakerTypes,
                m_defaultPlayerPedDecisionMaker, 0xD4EC);
VALIDATE_OFFSET(CDecisionMakerTypes,
                m_defaultRandomPedGroupDecisionMaker, 0xDE88);
VALIDATE_OFFSET(CDecisionMakerTypes,
                m_defaultMissionPedGroupDecisionMaker, 0xE824);
