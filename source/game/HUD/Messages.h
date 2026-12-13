#pragma once

#include "../../core/Types.h"

// CMessages — Text/messages.cpp in the original (DWARF messages.h:79,
// byte_size 1, all-static). All 28 ledger CMessages symbols
// reimplemented in Messages.cpp from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only after Farhan's real-device
// A/B test).
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes/offsets are DWARF
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. Bool8/bool8
// in DWARF is uint8 here (same ABI/mangling); plain bool stays bool.
// GxtChar is uint16 in DWARF (mangles as 't', spelled uint16 to
// avoid a second GxtChar alias next to HUD/Font.h).
//
// NOTE (integration/dedupe, coordinator):
// - Other TUs (Core/World.cpp, Core/GangWars.cpp, Core/GameLogic.cpp,
//   Core/PlayerInfo.cpp) carry local minimal `class CMessages`
//   declarations and several files reach these methods through
//   asm-labelled free functions; including this header in those TUs
//   is a redefinition until the coordinator dedupes them.
// - CQueuedMessage/CPreviousMessage are new names in the repo (no
//   prior definition found); CPreviousMessage's DWARF ctor
//   (messages.h:51) has no symbol in the locked build/ledger
//   (inlined only), so it is not declared here.

// DWARF messages.h:19, size 0x48 (TERAMATI).
class CQueuedMessage {
public:
    char TextLabel[8];          // 0x00
    uint16* pMessage;           // 0x08 (GxtChar*)
    uint16 Colour;              // 0x10
    uint32 Duration;            // 0x14
    uint32 WhenStarted;         // 0x18
    int32 NumberToInsert;       // 0x1C
    int32 NumberToInsert2;      // 0x20
    int32 NumberToInsert3;      // 0x24
    int32 NumberToInsert4;       // 0x28
    int32 NumberToInsert5;       // 0x2C
    int32 NumberToInsert6;      // 0x30
    uint16* pShortMessage;      // 0x38 (GxtChar*)
    uint8 bAddToPreviousBriefs; // 0x40 (Bool8)
};
VALIDATE_SIZE(CQueuedMessage, 0x48);
VALIDATE_OFFSET(CQueuedMessage, pMessage, 0x08);
VALIDATE_OFFSET(CQueuedMessage, Colour, 0x10);
VALIDATE_OFFSET(CQueuedMessage, Duration, 0x14);
VALIDATE_OFFSET(CQueuedMessage, WhenStarted, 0x18);
VALIDATE_OFFSET(CQueuedMessage, NumberToInsert, 0x1C);
VALIDATE_OFFSET(CQueuedMessage, NumberToInsert6, 0x30);
VALIDATE_OFFSET(CQueuedMessage, pShortMessage, 0x38);
VALIDATE_OFFSET(CQueuedMessage, bAddToPreviousBriefs, 0x40);

// DWARF messages.h:38, size 0x30 (TERAMATI).
class CPreviousMessage {
public:
    char TextLabel[8];     // 0x00
    uint16* pMessage;      // 0x08 (GxtChar*)
    int32 NumberToInsert;  // 0x10
    int32 NumberToInsert2; // 0x14
    int32 NumberToInsert3; // 0x18
    int32 NumberToInsert4; // 0x1C
    int32 NumberToInsert5; // 0x20
    int32 NumberToInsert6; // 0x24
    uint16* pShortMessage; // 0x28 (GxtChar*)
};
VALIDATE_SIZE(CPreviousMessage, 0x30);
VALIDATE_OFFSET(CPreviousMessage, pMessage, 0x08);
VALIDATE_OFFSET(CPreviousMessage, NumberToInsert, 0x10);
VALIDATE_OFFSET(CPreviousMessage, NumberToInsert6, 0x24);
VALIDATE_OFFSET(CPreviousMessage, pShortMessage, 0x28);

class CMessages {
public:
    static CQueuedMessage BIGMessages[8][4];    // 0xC9F988
    static CQueuedMessage BriefMessages[8];     // 0xCA0288
    static CPreviousMessage PreviousBriefs[20]; // 0xCA04C8

    static void Init();                    // 0x66AF10
    static void ClearPreviousBriefArray(); // 0x66B09C
    static uint16 GetGxtStringLength(uint16* str); // 0x66B0D8
    static void GxtStringCopy(uint16* dst, uint16* src,
                              uint16 len); // 0x66B104
    static uint8 GxtStringCompare(uint16* a, uint16* b,
                                  uint16 len); // 0x66B1D4 (Bool8)
    static void Process();                 // 0x66B294
    static void AddToPreviousBriefArray(
        char const* textLabel, uint16* message, int32 number,
        int32 number2, int32 number3, int32 number4, int32 number5,
        int32 number6, uint16* shortMessage); // 0x66B4E4
    static void Display(uint8 flag);          // 0x66B678 (Bool8)
    static void InsertNumberInString(uint16* src, int32 number,
                                     int32 number2, int32 number3,
                                     int32 number4, int32 number5,
                                     int32 number6,
                                     uint16* dst); // 0x66B744
    static void InsertStringInString(uint16* dst,
                                     uint16* insert); // 0x66BA18
    static int16 CutString(int16 maxLength, char* str,
                           char** out); // 0x66BC88
    static void AddMessage(char const* textLabel, uint16* message,
                           uint32 duration, uint16 colour,
                           bool addToPreviousBriefs); // 0x66BD28
    static void AddMessageJumpQ(char const* textLabel,
                                uint16* message, uint32 duration,
                                uint16 colour,
                                bool addToPreviousBriefs); // 0x66BEC8
    static void ClearMessages(uint8 flag);  // 0x66BFA4 (bool8)
    static void ClearSmallMessagesOnly();   // 0x66C104
    static void AddBigMessage(uint16* message, uint32 duration,
                              uint16 style); // 0x66C150
    static void AddBigMessageQ(uint16* message, uint32 duration,
                               uint16 style); // 0x66C194
    static void ReloadPreviousBriefArray();  // 0x66C238
    static void AddMessageWithNumber(
        char const* textLabel, uint16* message, uint32 duration,
        uint16 colour, int32 number, int32 number2, int32 number3,
        int32 number4, int32 number5, int32 number6,
        bool addToPreviousBriefs); // 0x66C298
    static void AddMessageJumpQWithNumber(
        uint16* message, uint32 duration, uint16 colour,
        int32 number, int32 number2, int32 number3, int32 number4,
        int32 number5, int32 number6,
        bool addToPreviousBriefs); // 0x66C494
    static void AddBigMessageWithNumber(
        uint16* message, uint32 duration, uint16 style,
        int32 number, int32 number2, int32 number3, int32 number4,
        int32 number5, int32 number6); // 0x66C588
    static void AddBigMessageWithNumberQ(
        uint16* message, uint32 duration, uint16 style,
        int32 number, int32 number2, int32 number3, int32 number4,
        int32 number5, int32 number6); // 0x66C648
    static void AddMessageWithString(uint16* message,
                                     uint32 duration, uint16 colour,
                                     uint16* shortMessage,
                                     bool addToPreviousBriefs); // 0x66C768
    static void AddMessageJumpQWithString(
        uint16* message, uint32 duration, uint16 colour,
        uint16* shortMessage, bool addToPreviousBriefs); // 0x66C928
    static void ClearThisPrint(uint16* message);    // 0x66CA3C
    static void ClearThisBigPrint(uint16* message); // 0x66CCC8
    static void ClearThisBigPrintNow(uint32 style); // 0x66CEF8
    static void ClearAllMessagesDisplayedByGame(
        uint8 flag); // 0x66CF50 (Bool8, INFERENSI from mangling 'h')
};
VALIDATE_SIZE(CMessages, 0x1);
