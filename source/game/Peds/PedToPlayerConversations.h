#pragma once

#include "../../core/Types.h"

// CPedToPlayerConversations — ped-initiated small talk with
// the player (Control/conversations.cpp, declared
// conversations.h:135, DWARF byte_size 0x01: every member is
// static). All 3 ledger rows (Clear 0x3C6C40, Update
// 0x3C6C88, EndConversation 0x3C7E78) are reimplemented in
// PedToPlayerConversations.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device (verified only after Farhan's real-device test).
// Claims are TERAMATI (nm/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. Quirks of the
// original are kept and noted in the .cpp.
//
// Integration conflicts (do not edit those files from here):
// - Core/Game.cpp asm-declares Clear/Update and
//   Peds/Ped.cpp asm-declares m_pPed; the real declarations
//   are these.
// - tests/collision_stubs.cpp carries weak inert stubs for
//   Clear/Update/m_pPed; they yield to these definitions.

class CPed;

class CPedToPlayerConversations {
public:
    // Static layout TERAMATI (nm addresses); types from the
    // access widths/comparisons in the disassembly. m_State
    // values: 0 idle/searching, 1 opening line spoken,
    // awaiting yes/no, 2 player answered no to a positive
    // opening, 3 closing (names INFERENSI). m_Topic is
    // 0..6, or 8/9 for ped types in mask 0x1FE80 (7, 9..16);
    // topic 7 exists in the switch but the pick can never
    // produce it (quirk).
    static int32 m_State;                      // 0x981250
    static CPed* m_pPed;                       // 0x981258
    static int32 m_Topic;                      // 0x981260
    static uint32 m_StartTime;                 // 0x981264
    static uint32 m_TimeOfLastPlayerConversation; // 0x981268
    static bool m_bPositiveOpening;            // 0x98126C
    // Never read or written by any of the 3 functions
    // (TERAMATI); kept because the symbol exists.
    static bool m_bPositiveReply;              // 0x98126D

    // 0x3C6C40. Releases the player conversation only when
    // m_State != 0, then m_pPed = nullptr and
    // m_TimeOfLastPlayerConversation = 0. Quirk: m_Topic,
    // m_StartTime and the positive flags are left stale and
    // ped speech / IK look-ats are not restored.
    static void Clear();
    // 0x3C6C88. State machine above; see .cpp for the topic
    // table. Quirk: pLastVehicle (function-local static,
    // 0x981270) is refreshed (FindPlayerVehicle called
    // twice) whenever the player is in a vehicle, even in
    // states > 3, and is never cleared on foot.
    static void Update();
    // 0x3C7E78. m_State = 0, releases the player
    // conversation, re-enables m_pPed speech and aborts the
    // player/ped IK look-ats (250 ms blend) when looking.
    // Quirk: m_pPed and the timers are not cleared.
    static void EndConversation();
};

VALIDATE_SIZE(CPedToPlayerConversations, 0x01);
