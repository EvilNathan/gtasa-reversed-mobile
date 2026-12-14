#pragma once

#include "../../core/Types.h"

// CConversations — ped conversation node graph (Control/
// conversations.cpp, declared conversations.h:84, DWARF
// byte_size 0x01: every member is static). All 15 ledger
// CConversations rows (0x3C55A8..0x3C6C40) are reimplemented
// in Conversations.cpp from the arm64 disassembly/DWARF of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. Quirks of the
// original are kept and noted in Conversations.cpp.
//
// The three node structs below are declared here because
// CConversations owns arrays of them; their own methods
// (CConversationNode::Clear/ClearRecursively,
// CConversationForPed::Clear/Update/
// IsPlayerInPositionForConversation, CTempConversationNode::
// Clear) are separate ledger classes, still unmapped, and are
// reached from Conversations.cpp through asm-labelled
// declarations. Integration conflict to dedupe later:
// Core/Game.cpp asm-declares CConversations::Clear/Update and
// Peds/Ped.cpp asm-declares RemoveConversationForPed; the
// real declarations are these.

class CPed;

// conversations.h:28, DWARF size 0x18.
class CConversationNode {
public:
    char m_Name[8];   // 0x00
    int16 m_NodeYes;  // 0x08, index into m_aNodes or -1
    int16 m_NodeNo;   // 0x0A, index into m_aNodes or -1
    int32 m_Speech;   // 0x0C
    int32 m_SpeechY;  // 0x10
    int32 m_SpeechN;  // 0x14
};

VALIDATE_SIZE(CConversationNode, 0x18);
VALIDATE_OFFSET(CConversationNode, m_Name, 0x00);
VALIDATE_OFFSET(CConversationNode, m_NodeYes, 0x08);
VALIDATE_OFFSET(CConversationNode, m_NodeNo, 0x0A);
VALIDATE_OFFSET(CConversationNode, m_Speech, 0x0C);
VALIDATE_OFFSET(CConversationNode, m_SpeechY, 0x10);
VALIDATE_OFFSET(CConversationNode, m_SpeechN, 0x14);

// conversations.h:43, DWARF size 0x2C. Staging area filled by
// SetUpConversationNode, resolved by DoneSettingUpConversation.
class CTempConversationNode {
public:
    char m_Name[8];        // 0x00
    char m_NameNodeYes[8]; // 0x08
    char m_NameNodeNo[8];  // 0x10
    int32 m_FinalSlot;     // 0x18, index into m_aNodes
    int16 m_NodeYes;       // 0x1C, index into m_aTempNodes or -1
    int16 m_NodeNo;        // 0x1E, index into m_aTempNodes or -1
    int32 m_Speech;        // 0x20
    int32 m_SpeechY;       // 0x24
    int32 m_SpeechN;       // 0x28
};

VALIDATE_SIZE(CTempConversationNode, 0x2C);
VALIDATE_OFFSET(CTempConversationNode, m_Name, 0x00);
VALIDATE_OFFSET(CTempConversationNode, m_NameNodeYes, 0x08);
VALIDATE_OFFSET(CTempConversationNode, m_NameNodeNo, 0x10);
VALIDATE_OFFSET(CTempConversationNode, m_FinalSlot, 0x18);
VALIDATE_OFFSET(CTempConversationNode, m_NodeYes, 0x1C);
VALIDATE_OFFSET(CTempConversationNode, m_NodeNo, 0x1E);
VALIDATE_OFFSET(CTempConversationNode, m_Speech, 0x20);
VALIDATE_OFFSET(CTempConversationNode, m_SpeechY, 0x24);
VALIDATE_OFFSET(CTempConversationNode, m_SpeechN, 0x28);

// conversations.h:60, DWARF size 0x20.
class CConversationForPed {
public:
    // Unnamed enum in DWARF (conversations.h:63); enumerator
    // names and values TERAMATI, the enum type name INFERENSI.
    enum eStatus : int32 {
        STATUS_INACTIVE = 0,
        STATUS_PLAYER_SPEAKING = 1,
        STATUS_PED_SPEAKING = 2,
        STATUS_WAITINGFORINPUT = 3,
    };

    int32 m_FirstNode;   // 0x00, index into m_aNodes or -1
    int32 m_CurrentNode; // 0x04, index into m_aNodes or -1
    CPed* m_pPed;        // 0x08, nullptr = free slot
    uint32 m_LastChange; // 0x10
    uint32 m_LastTimeWeWereCloseEnough; // 0x14
    int32 m_Status;          // 0x18, eStatus
    bool m_bEnabled;         // 0x1C
    bool m_bSuppressSubtitles; // 0x1D
    uint8 _pad1E[2];         // 0x1E..0x1F
};

VALIDATE_SIZE(CConversationForPed, 0x20);
VALIDATE_OFFSET(CConversationForPed, m_FirstNode, 0x00);
VALIDATE_OFFSET(CConversationForPed, m_CurrentNode, 0x04);
VALIDATE_OFFSET(CConversationForPed, m_pPed, 0x08);
VALIDATE_OFFSET(CConversationForPed, m_LastChange, 0x10);
VALIDATE_OFFSET(CConversationForPed, m_LastTimeWeWereCloseEnough, 0x14);
VALIDATE_OFFSET(CConversationForPed, m_Status, 0x18);
VALIDATE_OFFSET(CConversationForPed, m_bEnabled, 0x1C);
VALIDATE_OFFSET(CConversationForPed, m_bSuppressSubtitles, 0x1D);

class CConversations {
public:
    // Unnamed enum in DWARF (conversations.h:96); enumerator
    // names and values TERAMATI, the enum type name INFERENSI.
    enum eAwkwardSayStatus : int32 {
        AWKWARDSAY_INACTIVE = 0,
        AWKWARDSAY_LOADING = 1,
        AWKWARDSAY_PLAYING = 2,
    };

    static CConversationNode m_aNodes[50];          // 0x9809B8
    static CTempConversationNode m_aTempNodes[12];  // 0x980E68
    static CConversationForPed m_aConversations[14]; // 0x981078
    static bool m_bSettingUpConversation;           // 0x981238
    static CPed* m_pSettingUpConversationPed;       // 0x981240
    static int32 m_SettingUpConversationNumNodes;   // 0x981248
    static int32 m_AwkwardSayStatus;                // 0x98124C

    static void Clear();  // 0x3C55A8
    static void Update(); // 0x3C5668
    static void AwkwardSay(int32 speech, CPed* ped); // 0x3C5DD4
    static void StartSettingUpConversation(CPed* ped); // 0x3C5ECC
    static void DoneSettingUpConversation(bool suppressSubtitles); // 0x3C5F08
    static CConversationForPed* FindFreeConversationSlot(); // 0x3C6230
    static int32 FindFreeNodeSlot(); // 0x3C634C
    static void SetUpConversationNode(char* name, char* nameNodeYes,
                                      char* nameNodeNo, int32 speech,
                                      int32 speechY, int32 speechN); // 0x3C6384
    static bool IsConversationAtNode(char* name, CPed* ped); // 0x3C6480
    static CConversationForPed* FindConversationForPed(CPed* ped); // 0x3C6614
    static void RemoveConversationForPed(CPed* ped); // 0x3C6774
    static bool IsPlayerInPositionForConversation(CPed* ped,
                                                  bool flag); // 0x3C67F8
    static void EnableConversation(CPed* ped, bool enable); // 0x3C6994
    static int32 GetConversationStatus(CPed* ped); // 0x3C6AAC
    static bool IsConversationGoingOn(); // 0x3C6BC0
};

VALIDATE_SIZE(CConversations, 0x01);
