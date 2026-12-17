// CMessages — see Messages.h. Reimplemented from the arm64
// disassembly (0x66AF10-0x66CFAC) of the locked libGTASA.so.
// Status: reversed, NOT device-verified.
//
// Quirks retained (TERAMATI):
// - AddToPreviousBriefArray dedupes on message pointer + numbers +
//   short pointer (TextLabel is NOT compared); when all 20 slots
//   are full it shifts only entries 0..17, so entry 19 is never
//   evicted and entry 18 is overwritten by old 17.
// - The *WithNumber/*WithString variants run InsertNumberInString /
//   InsertStringInString into a stack buffer that is then thrown
//   away; the queued pMessage is the original pointer and Display
//   redoes the substitution from the stored numbers/short pointer.
// - AddMessageJumpQ* overwrite BriefMessages[0] without shifting
//   the rest of the queue; their AddToPreviousBriefArray call (and
//   AddMessageWithString's) passes the stale BriefMessages[0]
//   TextLabel, which those functions never set.
// - ClearMessages(flag != 0) preserves BIGMessages styles 1 and 4.
// - InsertNumberInString: the 7th and later ~1~ tokens reuse the
//   6th number's formatting.
// - InsertStringInString loops until j reaches
//   (uint16)(dstLen + insertLen), i.e. past the embedded terminator
//   (the original copies stack garbage there; here reads past the
//   terminator yield 0 — same visible string, deviation noted),
//   copies that many GxtChars back and zeroes the rest of the
//   400-GxtChar destination. Copies are capped at 400 here; the
//   original overflows both buffers for longer inputs.
// - ClearThisPrint/ClearThisBigPrint rescan after every removal
//   (TERAMATI csinc flag: exact match sets it to 1, a slot with
//   the target as proper prefix increments it), so ALL exact
//   matches are removed; with a prefix slot but no exact match
//   that loop never terminates in the original (and here).
//   ClearThisPrint's scan also stops at the first empty Brief
//   slot, ClearThisBigPrint's does not.
// - CutString scans backwards for a space with no lower bound in
//   the original (reads before the buffer when a word exceeds
//   maxLength); here that case hard-cuts at maxLength instead
//   (deviation, BELUM TERBUKTI what the original reads).
// - Style indices (AddBigMessage*, ClearThisBigPrintNow) are not
//   bounds-checked, as in the original.

#include "Messages.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace ext { // external symbols, original mangled names
extern uint32 CTimer_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern uint8 CTheScripts_bDrawSubtitlesBeforeFade
    asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE"); // 0x9FF3C3
extern uint16 CHud_m_BigMessage[] asm("_ZN4CHud12m_BigMessageE");
void CHud_SetMessage(uint16* message) asm("_ZN4CHud10SetMessageEPt");
void CHud_SetBigMessage(uint16* message, uint16 style)
    asm("_ZN4CHud13SetBigMessageEPtt");
void CHud_GetRidOfAllHudMessages(uint8 flag)
    asm("_ZN4CHud22GetRidOfAllHudMessagesEh");
uint16* CText_Get(void* theText, char const* key)
    asm("_ZN5CText3GetEPKc");
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
} // namespace ext

extern "C" {
extern char TheText[] asm("TheText");               // 0xCA0888 (CText object)
extern float BigMessageInUse[] asm("BigMessageInUse"); // 0xC20E00, float[8]
// 0xC9B316; byte load in Init/ClearPreviousBriefArray (TERAMATI),
// exact declared type BELUM TERBUKTI. Defined here (messages TU).
uint8 SkipBriefsClear;
} // namespace

CQueuedMessage CMessages::BIGMessages[8][4];
CQueuedMessage CMessages::BriefMessages[8];
CPreviousMessage CMessages::PreviousBriefs[20];

namespace {

void SetLabel(CQueuedMessage& msg, char const* label) {
    if (label)
        std::strncpy(msg.TextLabel, label, 8);
    else
        msg.TextLabel[0] = 0;
    msg.TextLabel[7] = 0;
}

void Fill(CQueuedMessage& msg, uint16* message, uint32 duration,
          uint16 colour, int32 const numbers[6], uint16* shortMessage,
          uint8 addToPreviousBriefs) {
    msg.pMessage = message;
    msg.Colour = colour;
    msg.Duration = duration;
    msg.WhenStarted = ext::CTimer_m_snTimeInMilliseconds;
    msg.NumberToInsert = numbers[0];
    msg.NumberToInsert2 = numbers[1];
    msg.NumberToInsert3 = numbers[2];
    msg.NumberToInsert4 = numbers[3];
    msg.NumberToInsert5 = numbers[4];
    msg.NumberToInsert6 = numbers[5];
    msg.pShortMessage = shortMessage;
    msg.bAddToPreviousBriefs = addToPreviousBriefs;
}

const int32 kNoNumbers[6] = {-1, -1, -1, -1, -1, -1};

// Remove queue[index], shifting later entries left while the next
// entry is occupied; the vacated tail entry's pMessage is nulled.
void RemoveAt(CQueuedMessage* queue, int count, int index) {
    queue[index].pMessage = nullptr;
    int j = index;
    while (j < count - 1 && queue[j + 1].pMessage) {
        queue[j] = queue[j + 1];
        j++;
    }
    queue[j].pMessage = nullptr;
}

void AddBriefFrontToPrevious() {
    CQueuedMessage& msg = CMessages::BriefMessages[0];
    CMessages::AddToPreviousBriefArray(
        msg.TextLabel, msg.pMessage, msg.NumberToInsert,
        msg.NumberToInsert2, msg.NumberToInsert3, msg.NumberToInsert4,
        msg.NumberToInsert5, msg.NumberToInsert6, msg.pShortMessage);
}

int FindEmpty(CQueuedMessage* queue, int count) {
    for (int i = 0; i < count; i++)
        if (!queue[i].pMessage)
            return i;
    return -1;
}

// 1 = exact match, 2 = target is a proper prefix of slot, 0 = other.
int CompareForClear(uint16* target, uint16* slot) {
    int i = 0;
    while (target[i]) {
        if (slot[i] != target[i])
            return 0;
        i++;
    }
    return slot[i] ? 2 : 1;
}

} // namespace

void CMessages::Init() {
    for (auto& style : BIGMessages)
        for (auto& msg : style)
            msg.pMessage = msg.pShortMessage = nullptr;
    for (auto& msg : BriefMessages)
        msg.pMessage = msg.pShortMessage = nullptr;
    ClearPreviousBriefArray();
}

void CMessages::ClearPreviousBriefArray() {
    uint8 skip = SkipBriefsClear;
    for (auto& msg : PreviousBriefs) {
        if (!skip)
            msg.TextLabel[0] = 0;
        msg.pMessage = nullptr;
        msg.pShortMessage = nullptr;
    }
}

uint16 CMessages::GetGxtStringLength(uint16* str) {
    uint32 len = 0;
    while (str[len])
        len++;
    return static_cast<uint16>(len);
}

void CMessages::GxtStringCopy(uint16* dst, uint16* src, uint16 len) {
    uint16 i = 0;
    if (src) {
        while (i + 1 < len && src[i]) {
            dst[i] = src[i];
            i++;
        }
    } else {
        while (i + 1 < len) {
            dst[i] = 0;
            i++;
        }
    }
    dst[i] = 0; // also for len == 0 (quirk)
}

uint8 CMessages::GxtStringCompare(uint16* a, uint16* b, uint16 len) {
    uint16 lenA = GetGxtStringLength(a);
    uint16 lenB = GetGxtStringLength(b);
    if (lenA != lenB && (lenA < len || lenB < len))
        return 0;
    for (uint16 i = 0; i < len && a[i]; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}

void CMessages::Process() {
    uint32 now = ext::CTimer_m_snTimeInMilliseconds;
    for (auto& style : BIGMessages) {
        CQueuedMessage& front = style[0];
        if (front.pMessage &&
            now > front.Duration + front.WhenStarted) {
            RemoveAt(style, 4, 0);
            front.WhenStarted = now;
        }
    }
    CQueuedMessage& front = BriefMessages[0];
    if (front.pMessage && now > front.Duration + front.WhenStarted) {
        RemoveAt(BriefMessages, 8, 0);
        front.WhenStarted = now;
        if (front.pMessage && front.bAddToPreviousBriefs)
            AddBriefFrontToPrevious();
    }
}

void CMessages::AddToPreviousBriefArray(char const* textLabel,
                                        uint16* message, int32 number,
                                        int32 number2, int32 number3,
                                        int32 number4, int32 number5,
                                        int32 number6,
                                        uint16* shortMessage) {
    int insertAt = 19; // full array: shift dest up to 19 (TERAMATI
    // 0x66B5D4 w9=18 is last source; device A/B r8 @928 orig=05)
    for (int i = 0; i < 20; i++) {
        CPreviousMessage& prev = PreviousBriefs[i];
        if (!prev.pMessage) {
            insertAt = i;
            break;
        }
        if (prev.NumberToInsert == number &&
            prev.NumberToInsert2 == number2 &&
            prev.NumberToInsert3 == number3 &&
            prev.NumberToInsert4 == number4 &&
            prev.NumberToInsert5 == number5 &&
            prev.pMessage == message &&
            prev.NumberToInsert6 == number6 &&
            prev.pShortMessage == shortMessage)
            return; // duplicate
        if (i == 19)
            insertAt = 19;
    }
    for (int i = insertAt; i > 0; i--)
        PreviousBriefs[i] = PreviousBriefs[i - 1];
    CPreviousMessage& prev = PreviousBriefs[0];
    if (textLabel)
        std::strncpy(prev.TextLabel, textLabel, 8);
    else
        prev.TextLabel[0] = 0;
    prev.TextLabel[7] = 0;
    prev.pMessage = message;
    prev.NumberToInsert = number;
    prev.NumberToInsert2 = number2;
    prev.NumberToInsert3 = number3;
    prev.NumberToInsert4 = number4;
    prev.NumberToInsert5 = number5;
    prev.NumberToInsert6 = number6;
    prev.pShortMessage = shortMessage;
}

void CMessages::Display(uint8 flag) {
    uint16 buf[400];
    if (flag) {
        for (uint16 style = 0; style < 8; style++) {
            CQueuedMessage& msg = BIGMessages[style][0];
            InsertNumberInString(msg.pMessage, msg.NumberToInsert,
                                 msg.NumberToInsert2,
                                 msg.NumberToInsert3,
                                 msg.NumberToInsert4,
                                 msg.NumberToInsert5,
                                 msg.NumberToInsert6, buf);
            InsertStringInString(buf, msg.pShortMessage);
            ext::CHud_SetBigMessage(buf, style);
        }
    }
    if (ext::CTheScripts_bDrawSubtitlesBeforeFade == flag) {
        CQueuedMessage& msg = BriefMessages[0];
        InsertNumberInString(msg.pMessage, msg.NumberToInsert,
                             msg.NumberToInsert2, msg.NumberToInsert3,
                             msg.NumberToInsert4, msg.NumberToInsert5,
                             msg.NumberToInsert6, buf);
        InsertStringInString(buf, msg.pShortMessage);
        ext::CHud_SetMessage(buf);
    }
}

void CMessages::InsertNumberInString(uint16* src, int32 number,
                                     int32 number2, int32 number3,
                                     int32 number4, int32 number5,
                                     int32 number6, uint16* dst) {
    if (!src) {
        dst[0] = 0;
        return;
    }
    int32 numbers[6] = {number, number2, number3,
                        number4, number5, number6};
    char ascii[12];
    uint16 formatted[10];
    int next = 0;
    auto formatNext = [&]() {
        if (next < 6) {
            std::sprintf(ascii, "%d", numbers[next]);
            next++;
        }
        ext::AsciiToGxtChar(ascii, formatted);
    };
    formatNext();
    if (!src[0]) {
        dst[0] = 0;
        return;
    }
    uint32 len = GetGxtStringLength(src);
    uint32 i = 0, j = 0;
    while (i < len) {
        if (src[i] == '~' && src[i + 1] == '1' && src[i + 2] == '~') {
            uint32 n = GetGxtStringLength(formatted);
            for (uint32 k = 0; k < n; k++)
                dst[j++] = formatted[k];
            i += 3;
            formatNext();
        } else {
            dst[j++] = src[i++];
        }
    }
    dst[j] = 0;
}

void CMessages::InsertStringInString(uint16* dst, uint16* insert) {
    if (!dst)
        return;
    if (!insert || insert == reinterpret_cast<uint16*>(-1))
        return;
    uint16 dstLen = GetGxtStringLength(dst);
    uint16 insertLen = GetGxtStringLength(insert);
    uint16 total = static_cast<uint16>(dstLen + insertLen);
    if (total == 0) {
        std::memset(dst, 0, 400 * sizeof(uint16));
        return;
    }
    std::vector<uint16> temp(total + insertLen + 4, 0);
    uint32 i = 0, j = 0;
    for (;;) {
        auto at = [&](uint32 idx) -> uint16 {
            return idx <= dstLen ? dst[idx] : 0;
        };
        if (at(i) == '~' && at(i + 1) == 'a' && at(i + 2) == '~') {
            for (uint16 k = 0; k < insertLen; k++)
                temp[j++] = insert[k];
            i += 3;
        } else {
            temp[j++] = at(i++);
        }
        if (!(total > static_cast<uint16>(j)))
            break;
    }
    temp[j] = 0;
    uint32 copy = total < 400 ? total : 400;
    std::memcpy(dst, temp.data(), copy * sizeof(uint16));
    if (total <= 399)
        std::memset(dst + total, 0, (400 - total) * sizeof(uint16));
}

int16 CMessages::CutString(int16 maxLength, char* str, char** out) {
    int16 len = static_cast<int16>(std::strlen(str));
    if (len < 1)
        return 0;
    int count = 0;
    int pos = 0;
    for (;;) {
        out[count++] = str + pos;
        int end = pos + maxLength;
        if (end >= len)
            return static_cast<int16>(count);
        while (end > pos && str[end] != ' ')
            end--;
        if (str[end] == ' ') {
            str[end] = 0;
            pos = end + 1;
        } else if (maxLength > 0) {
            pos = pos + maxLength; // deviation: see header comment
        } else {
            return static_cast<int16>(count);
        }
        if (pos >= len || count >= 8)
            return static_cast<int16>(count);
    }
}

void CMessages::AddMessage(char const* textLabel, uint16* message,
                           uint32 duration, uint16 colour,
                           bool addToPreviousBriefs) {
    int i = FindEmpty(BriefMessages, 8);
    if (i < 0)
        return;
    SetLabel(BriefMessages[i], textLabel);
    Fill(BriefMessages[i], message, duration, colour, kNoNumbers,
         nullptr, addToPreviousBriefs ? 1 : 0);
    if (i == 0 && addToPreviousBriefs)
        AddBriefFrontToPrevious();
}

void CMessages::AddMessageJumpQ(char const* textLabel, uint16* message,
                                uint32 duration, uint16 colour,
                                bool addToPreviousBriefs) {
    SetLabel(BriefMessages[0], textLabel);
    Fill(BriefMessages[0], message, duration, colour, kNoNumbers,
         nullptr, addToPreviousBriefs ? 1 : 0);
    if (addToPreviousBriefs)
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, message,
                                -1, -1, -1, -1, -1, -1, nullptr);
}

void CMessages::ClearMessages(uint8 flag) {
    for (int style = 0; style < 8; style++) {
        if (flag && (style == 1 || style == 4))
            continue;
        for (auto& msg : BIGMessages[style])
            msg.pMessage = msg.pShortMessage = nullptr;
    }
    ClearSmallMessagesOnly();
}

void CMessages::ClearSmallMessagesOnly() {
    for (auto& msg : BriefMessages)
        msg.pMessage = msg.pShortMessage = nullptr;
}

void CMessages::AddBigMessage(uint16* message, uint32 duration,
                              uint16 style) {
    Fill(BIGMessages[style][0], message, duration, 0, kNoNumbers,
         nullptr, BIGMessages[style][0].bAddToPreviousBriefs);
}

void CMessages::AddBigMessageQ(uint16* message, uint32 duration,
                               uint16 style) {
    int i = FindEmpty(BIGMessages[style], 4);
    if (i < 0)
        return;
    Fill(BIGMessages[style][i], message, duration, 0, kNoNumbers,
         nullptr, BIGMessages[style][i].bAddToPreviousBriefs);
}

void CMessages::ReloadPreviousBriefArray() {
    for (auto& prev : PreviousBriefs) {
        if (prev.TextLabel[0]) {
            prev.pMessage = ext::CText_Get(TheText, prev.TextLabel);
            prev.pShortMessage = nullptr;
        }
    }
}

void CMessages::AddMessageWithNumber(char const* textLabel,
                                     uint16* message, uint32 duration,
                                     uint16 colour, int32 number,
                                     int32 number2, int32 number3,
                                     int32 number4, int32 number5,
                                     int32 number6,
                                     bool addToPreviousBriefs) {
    uint16 buf[400];
    InsertNumberInString(message, number, number2, number3, number4,
                         number5, number6, buf); // discarded (quirk)
    int i = FindEmpty(BriefMessages, 8);
    if (i < 0)
        return;
    int32 numbers[6] = {number, number2, number3,
                        number4, number5, number6};
    SetLabel(BriefMessages[i], textLabel);
    Fill(BriefMessages[i], message, duration, colour, numbers, nullptr,
         addToPreviousBriefs ? 1 : 0);
    if (i == 0 && addToPreviousBriefs)
        AddBriefFrontToPrevious();
}

void CMessages::AddMessageJumpQWithNumber(
    uint16* message, uint32 duration, uint16 colour, int32 number,
    int32 number2, int32 number3, int32 number4, int32 number5,
    int32 number6, bool addToPreviousBriefs) {
    uint16 buf[400];
    InsertNumberInString(message, number, number2, number3, number4,
                         number5, number6, buf); // discarded (quirk)
    int32 numbers[6] = {number, number2, number3,
                        number4, number5, number6};
    Fill(BriefMessages[0], message, duration, colour, numbers, nullptr,
         addToPreviousBriefs ? 1 : 0);
    if (addToPreviousBriefs)
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, message,
                                number, number2, number3, number4,
                                number5, number6, nullptr);
}

void CMessages::AddBigMessageWithNumber(uint16* message,
                                        uint32 duration, uint16 style,
                                        int32 number, int32 number2,
                                        int32 number3, int32 number4,
                                        int32 number5, int32 number6) {
    uint16 buf[400];
    InsertNumberInString(message, number, number2, number3, number4,
                         number5, number6, buf); // discarded (quirk)
    int32 numbers[6] = {number, number2, number3,
                        number4, number5, number6};
    Fill(BIGMessages[style][0], message, duration, 0, numbers, nullptr,
         BIGMessages[style][0].bAddToPreviousBriefs);
}

void CMessages::AddBigMessageWithNumberQ(uint16* message,
                                         uint32 duration, uint16 style,
                                         int32 number, int32 number2,
                                         int32 number3, int32 number4,
                                         int32 number5, int32 number6) {
    uint16 buf[400];
    InsertNumberInString(message, number, number2, number3, number4,
                         number5, number6, buf); // discarded (quirk)
    int i = FindEmpty(BIGMessages[style], 4);
    if (i < 0)
        return;
    int32 numbers[6] = {number, number2, number3,
                        number4, number5, number6};
    Fill(BIGMessages[style][i], message, duration, 0, numbers, nullptr,
         BIGMessages[style][i].bAddToPreviousBriefs);
}

namespace {
// Copy text (max 399 GxtChars) into buf and run the discarded
// InsertStringInString, as the original does.
void DiscardedInsertString(uint16* message, uint16* shortMessage) {
    uint16 buf[400];
    if (message) {
        uint16 i = 0;
        while (i < 399 && message[i]) {
            buf[i] = message[i];
            i++;
        }
        buf[i] = 0;
    } else {
        std::memset(buf, 0, sizeof(buf));
    }
    CMessages::InsertStringInString(buf, shortMessage);
}
} // namespace

void CMessages::AddMessageWithString(uint16* message, uint32 duration,
                                     uint16 colour,
                                     uint16* shortMessage,
                                     bool addToPreviousBriefs) {
    DiscardedInsertString(message, shortMessage);
    int i = FindEmpty(BriefMessages, 8);
    if (i < 0)
        return;
    Fill(BriefMessages[i], message, duration, colour, kNoNumbers,
         shortMessage, addToPreviousBriefs ? 1 : 0);
    if (i == 0 && addToPreviousBriefs)
        AddBriefFrontToPrevious();
}

void CMessages::AddMessageJumpQWithString(uint16* message,
                                          uint32 duration,
                                          uint16 colour,
                                          uint16* shortMessage,
                                          bool addToPreviousBriefs) {
    DiscardedInsertString(message, shortMessage);
    Fill(BriefMessages[0], message, duration, colour, kNoNumbers,
         shortMessage, addToPreviousBriefs ? 1 : 0);
    if (addToPreviousBriefs)
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, message,
                                -1, -1, -1, -1, -1, -1, shortMessage);
}

void CMessages::ClearThisPrint(uint16* message) {
    int prefixCount;
    do {
        prefixCount = 0;
        int i = 0;
        bool matched = false;
        while (i < 8 && BriefMessages[i].pMessage) {
            int cmp = CompareForClear(message, BriefMessages[i].pMessage);
            if (cmp == 2)
                prefixCount++;
            if (cmp == 1) {
                matched = true;
                break;
            }
            i++;
        }
        if (!matched) {
            if (prefixCount == 0)
                break;
            continue; // prefix but no exact: loops forever (quirk)
        }
        RemoveAt(BriefMessages, 8, i);
        if (i == 0) {
            BriefMessages[0].WhenStarted =
                ext::CTimer_m_snTimeInMilliseconds;
            if (BriefMessages[0].pMessage &&
                BriefMessages[0].bAddToPreviousBriefs)
                AddBriefFrontToPrevious();
        }
    } while (true); // rescan after each removal (TERAMATI)
}

void CMessages::ClearThisBigPrint(uint16* message) {
    int prefixCount;
    do {
        prefixCount = 0;
        int foundStyle = -1, foundIndex = -1;
        for (int style = 0; style < 8 && foundStyle < 0; style++) {
            for (int i = 0; i < 4; i++) {
                uint16* slot = BIGMessages[style][i].pMessage;
                if (!slot)
                    continue;
                int cmp = CompareForClear(message, slot);
                if (cmp == 2)
                    prefixCount++;
                if (cmp == 1) {
                    foundStyle = style;
                    foundIndex = i;
                    break;
                }
            }
        }
        if (foundStyle < 0) {
            if (prefixCount == 0)
                break;
            continue; // prefix but no exact: loops forever (quirk)
        }
        RemoveAt(BIGMessages[foundStyle], 4, foundIndex);
        if (foundIndex == 0)
            BIGMessages[foundStyle][0].WhenStarted =
                ext::CTimer_m_snTimeInMilliseconds;
    } while (true); // rescan after each removal (TERAMATI)
}

void CMessages::ClearThisBigPrintNow(uint32 style) {
    if (BIGMessages[style][0].pMessage)
        ClearThisBigPrint(BIGMessages[style][0].pMessage);
    ext::CHud_m_BigMessage[style * 128] = 0;
    BigMessageInUse[style] = 0.0f;
}

void CMessages::ClearAllMessagesDisplayedByGame(uint8 flag) {
    ClearMessages(flag);
    ClearPreviousBriefArray();
    ext::CHud_GetRidOfAllHudMessages(flag);
}
