// Host tests for CConversationForPed (reversed, NOT verified
// on device). Externals stubbed here; stubs for symbols
// already reversed in other repo files are weak (attribute
// in front of the out-of-line definition), the rest
// (CConversationNode::ClearRecursively, FindPlayerPed,
// FindPlayerCoors, and the not-yet-defined AudioEngine /
// gString globals, which only have weak inert collision
// stubs) are strong test doubles.
#undef NDEBUG
#include "../source/game/Peds/ConversationForPed.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                \
        }                                                              \
    } while (0)

#define WEAK __attribute__((weak))

// ---- fake peds / matrices (raw offsets, canonical Ped.h) ----
alignas(16) static uint8 pedBuf[0x988];
alignas(16) static uint8 playerBuf[0x988];
alignas(16) static uint8 otherBuf[0x988];
alignas(16) static float pedMat[16];
alignas(16) static float playerMat[16];
alignas(16) static uint8 playerData[0x80];
static CPed* Ped() { return reinterpret_cast<CPed*>(pedBuf); }
static CPed* Player() { return reinterpret_cast<CPed*>(playerBuf); }

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// ---- recording state ----
static int clearRecCount;
static void* clearRecLast;
static int getPadCount, yesPolls, noPolls;
static bool yesDown, noDown;
static int clearSmallCount;
static int addMsgCount, addJumpQCount;
static char addMsgKey[64], addJumpQKey[64];
static uint32 addMsgTime, addJumpQTime;
static int addMsgStyle, addJumpQStyle;
static bool addMsgFlag, addJumpQFlag;
static int textGetCount;
static char textGetKey[64];
static uint16 textBuf[4] = {1, 2, 3, 0};
static int sayCount;
static void* sayPed;
static int saySpeech;
static uint32 sayUnk;
static float sayVolume;
static int preloadCount, preloadSlot, preloadSpeech;
static int attachCount, attachSlot;
static void* attachPed;
static int findPedCount, findCoorsCount;
static float coorsX, coorsY, coorsZ;
static int readyCount;
static void* readyLast;
static bool readyFlag, playerReady, pedReady;
static int countMembersCount;
static const void* countMembersSelf;
static int countMembersResult;

// ---- external variables ----
WEAK uint32 ext_TimeInMilliseconds
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint8 ext_TheText[16] __asm__("TheText");
WEAK uint8 ext_PedGroups[8 * 0x4A0]
    __asm__("_ZN10CPedGroups9ms_groupsE");
WEAK CConversationNode CConversations::m_aNodes[50];
WEAK int32 CConversations::m_AwkwardSayStatus;
// Not yet defined anywhere in the repo: strong.
uint8 ext_AudioEngine[16] __asm__("AudioEngine");
char ext_gString[256] __asm__("gString");

// ---- external functions ----
#define STUB(weak, ret, name, mangled, args)                           \
    extern "C" weak ret name args __asm__(mangled);                    \
    extern "C" weak ret name args

// Not yet reversed anywhere: strong.
STUB(, void, stub_NodeClearRecursively,
     "_ZN17CConversationNode16ClearRecursivelyEv",
     (CConversationNode* self)) {
    clearRecCount++;
    clearRecLast = self;
}
STUB(, CPed*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32 player)) {
    findPedCount++;
    CHECK(player == -1);
    return Player();
}
struct Vec3 {
    float x, y, z;
};
STUB(, Vec3, stub_FindPlayerCoors, "_Z15FindPlayerCoorsi",
     (int32 player)) {
    findCoorsCount++;
    CHECK(player == -1);
    return {coorsX, coorsY, coorsZ};
}

// Already reversed elsewhere: weak.
STUB(WEAK, void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32 pad)) {
    getPadCount++;
    CHECK(pad == 0);
    return otherBuf;
}
STUB(WEAK, bool, stub_Yes, "_ZN4CPad23ConversationYesJustDownEv",
     (void*)) {
    yesPolls++;
    return yesDown;
}
STUB(WEAK, bool, stub_No, "_ZN4CPad22ConversationNoJustDownEv",
     (void*)) {
    noPolls++;
    return noDown;
}
STUB(WEAK, void, stub_ClearSmall,
     "_ZN9CMessages22ClearSmallMessagesOnlyEv", ()) {
    clearSmallCount++;
}
STUB(WEAK, void, stub_AddMessage, "_ZN9CMessages10AddMessageEPKcPtjtb",
     (const char* key, uint16* text, uint32 time, uint16 style,
      bool flag)) {
    addMsgCount++;
    std::strcpy(addMsgKey, key);
    CHECK(text == textBuf);
    addMsgTime = time;
    addMsgStyle = style;
    addMsgFlag = flag;
}
STUB(WEAK, void, stub_AddJumpQ,
     "_ZN9CMessages15AddMessageJumpQEPKcPtjtb",
     (const char* key, uint16* text, uint32 time, uint16 style,
      bool flag)) {
    addJumpQCount++;
    std::strcpy(addJumpQKey, key);
    CHECK(text == textBuf);
    addJumpQTime = time;
    addJumpQStyle = style;
    addJumpQFlag = flag;
}
STUB(WEAK, uint16*, stub_TextGet, "_ZN5CText3GetEPKc",
     (void* self, const char* key)) {
    textGetCount++;
    CHECK(self == ext_TheText);
    std::strcpy(textGetKey, key);
    return textBuf;
}
STUB(WEAK, void, stub_Say, "_ZN4CPed3SayEtjfhhh",
     (CPed* self, uint16 speech, uint32 unk, float volume, uint8 a,
      uint8 b, uint8 c)) {
    sayCount++;
    sayPed = self;
    saySpeech = speech;
    sayUnk = unk;
    sayVolume = volume;
    CHECK(a == 0 && b == 0 && c == 0);
}
STUB(WEAK, void, stub_Preload,
     "_ZN12CAudioEngine19PreloadMissionAudioEhi",
     (void* self, uint8 slot, int32 speech)) {
    preloadCount++;
    CHECK(self == ext_AudioEngine);
    preloadSlot = slot;
    preloadSpeech = speech;
}
STUB(WEAK, void, stub_Attach,
     "_ZN12CAudioEngine23AttachMissionAudioToPedEhP4CPed",
     (void* self, uint8 slot, CPed* ped)) {
    attachCount++;
    CHECK(self == ext_AudioEngine);
    attachSlot = slot;
    attachPed = ped;
}
STUB(WEAK, bool, stub_Ready, "_ZN4CPed25PedIsReadyForConversationEb",
     (CPed* self, bool flag)) {
    readyCount++;
    readyLast = self;
    readyFlag = flag;
    return self == Player() ? playerReady : pedReady;
}
STUB(WEAK, int32, stub_CountMembers,
     "_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv",
     (const void* self)) {
    countMembersCount++;
    countMembersSelf = self;
    return countMembersResult;
}

static CConversationForPed conv;

static void SetNode(int i, const char* name, int yes, int no, int speech,
                    int speechY, int speechN) {
    CConversationNode& n = CConversations::m_aNodes[i];
    std::memset(n.m_Name, 0, sizeof(n.m_Name));
    std::strcpy(n.m_Name, name);
    n.m_NodeYes = static_cast<int16>(yes);
    n.m_NodeNo = static_cast<int16>(no);
    n.m_Speech = speech;
    n.m_SpeechY = speechY;
    n.m_SpeechN = speechN;
}

static void Reset() {
    std::memset(CConversations::m_aNodes, 0,
                sizeof(CConversations::m_aNodes));
    SetNode(0, "NODE0", 1, 2, 10, 20, 30);
    SetNode(1, "YES1", -1, -1, 11, 0, 0);
    SetNode(2, "NO2", -1, -1, 12, 0, 0);
    CConversations::m_AwkwardSayStatus = 0;
    ext_TimeInMilliseconds = 0;
    std::memset(ext_gString, 0, sizeof(ext_gString));

    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(playerBuf, 0, sizeof(playerBuf));
    std::memset(pedMat, 0, sizeof(pedMat));
    std::memset(playerMat, 0, sizeof(playerMat));
    std::memset(playerData, 0, sizeof(playerData));
    At<void*>(pedBuf, 0x18) = pedMat;
    At<void*>(playerBuf, 0x18) = playerMat;
    pedMat[12] = 1.0f; // matrix position +0x30: ped at x=1
    pedMat[4] = -1.0f; // forward +0x10: facing -x
    playerMat[4] = 1.0f;
    At<void*>(playerBuf, 0x540) = playerData;
    At<int32>(playerData, 0x4C) = 3; // m_PlayerGroup

    conv.m_FirstNode = 0;
    conv.m_CurrentNode = 0;
    conv.m_pPed = Ped();
    conv.m_LastChange = 0;
    conv.m_LastTimeWeWereCloseEnough = 0;
    conv.m_Status = 0;
    conv.m_bEnabled = true;
    conv.m_bSuppressSubtitles = false;

    clearRecCount = getPadCount = yesPolls = noPolls = 0;
    yesDown = noDown = false;
    clearSmallCount = addMsgCount = addJumpQCount = textGetCount = 0;
    sayCount = preloadCount = attachCount = 0;
    findPedCount = findCoorsCount = readyCount = countMembersCount = 0;
    coorsX = coorsY = coorsZ = 0.0f;
    playerReady = pedReady = true;
    countMembersResult = 0;
}

int main() {
    // ---- Clear ----
    Reset();
    conv.m_FirstNode = 3;
    conv.m_CurrentNode = 4;
    conv.m_LastChange = 55;
    conv.m_LastTimeWeWereCloseEnough = 66;
    conv.m_Status = 2;
    conv.m_bSuppressSubtitles = true;
    ConversationForPed_Clear(&conv, false);
    CHECK(clearRecCount == 1);
    CHECK(clearRecLast == &CConversations::m_aNodes[3]);
    CHECK(conv.m_pPed == nullptr);
    CHECK(conv.m_FirstNode == -1 && conv.m_CurrentNode == -1);
    CHECK(conv.m_LastChange == 0 &&
          conv.m_LastTimeWeWereCloseEnough == 0);
    CHECK(conv.m_Status == 2 && conv.m_bEnabled &&
          conv.m_bSuppressSubtitles); // quirk: survive
    Reset();
    ConversationForPed_Clear(&conv, true);
    CHECK(clearRecCount == 0);
    CHECK(conv.m_pPed == nullptr && conv.m_FirstNode == -1);

    // ---- IsPlayerInPositionForConversation ----
    Reset();
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));
    CHECK(findCoorsCount == 1);
    CHECK(countMembersCount == 0); // flag=false: no group check
    CHECK(readyCount == 2 && readyLast == Ped() && !readyFlag);

    Reset();
    pedMat[12] = 4.0f; // exactly 4.0 away: passes
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));
    pedMat[12] = 4.1f;
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));

    Reset();
    At<void*>(pedBuf, 0x18) = nullptr; // position falls back to ped+0x08
    At<float>(pedBuf, 0x08) = 1.0f;
    // ...but the facing test still dereferences m_pMat in the
    // original, so only check the fallback via a matrix that
    // is present but whose position must be ignored:
    At<void*>(pedBuf, 0x18) = pedMat;
    pedMat[12] = 100.0f;
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));

    Reset();
    pedMat[4] = 1.0f; // same facing as player: dot > 0
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));
    pedMat[4] = 0.0f; // perpendicular: dot == 0 passes
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));

    Reset();
    At<float>(playerBuf, 0x68) = 0.01f; // speed == 0.01 passes
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));
    At<float>(playerBuf, 0x6C) = 0.01f; // sqrt(2)*0.01 fails
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));

    Reset();
    ext_TimeInMilliseconds = 10000;
    At<void*>(pedBuf, 0x940) = Player();
    At<uint32>(pedBuf, 0x948) = 4001; // damaged 5999 ms ago
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));
    At<uint32>(pedBuf, 0x948) = 4000; // exactly 6000 ms ago
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));
    At<void*>(pedBuf, 0x940) = otherBuf;
    At<uint32>(pedBuf, 0x948) = 9999;
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                false));

    Reset();
    countMembersResult = 1;
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 true));
    CHECK(countMembersCount == 1);
    CHECK(countMembersSelf == ext_PedGroups + 3 * 0x4A0 + 0x10);
    countMembersResult = 0;
    CHECK(ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                true));
    CHECK(readyFlag);

    Reset();
    playerReady = false;
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));
    CHECK(readyCount == 1); // ped not asked
    Reset();
    pedReady = false;
    CHECK(!ConversationForPed_IsPlayerInPositionForConversation(&conv,
                                                                 false));
    CHECK(readyCount == 2);

    // ---- Update gates ----
    Reset();
    conv.m_pPed = nullptr;
    conv.m_Status = 3;
    conv.m_LastTimeWeWereCloseEnough = 77;
    ConversationForPed_Update(&conv);
    CHECK(conv.m_Status == 0);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 77); // untouched
    Reset();
    conv.m_bEnabled = false;
    conv.m_Status = 2;
    ConversationForPed_Update(&conv);
    CHECK(conv.m_Status == 0);
    Reset();
    coorsX = 100.0f; // player out of position
    conv.m_Status = 3;
    ConversationForPed_Update(&conv);
    CHECK(conv.m_Status == 0);

    // ---- Update: >10000 ms close -> ped speaks ----
    Reset();
    ext_TimeInMilliseconds = 20000;
    ConversationForPed_Update(&conv);
    CHECK(clearSmallCount == 1);
    CHECK(addJumpQCount == 1 && std::strcmp(addJumpQKey, "NODE0") == 0);
    CHECK(addJumpQTime == 4000 && addJumpQStyle == 1 && addJumpQFlag);
    CHECK(textGetCount == 1 && std::strcmp(textGetKey, "NODE0") == 0);
    CHECK(sayCount == 1 && sayPed == Ped() && saySpeech == 10);
    CHECK(sayUnk == 0 && sayVolume == 1.0f);
    CHECK(conv.m_Status == 2);
    CHECK(conv.m_LastChange == 20000 &&
          conv.m_LastTimeWeWereCloseEnough == 20000);
    CHECK(yesPolls == 0 && noPolls == 0);

    // Suppress subtitles + negative speech -> mission audio.
    Reset();
    ext_TimeInMilliseconds = 20000;
    conv.m_bSuppressSubtitles = true;
    CConversations::m_aNodes[0].m_Speech = -7;
    ConversationForPed_Update(&conv);
    CHECK(clearSmallCount == 0 && addJumpQCount == 0);
    CHECK(sayCount == 0);
    CHECK(preloadCount == 1 && preloadSlot == 0 && preloadSpeech == 7);
    CHECK(attachCount == 1 && attachSlot == 0 && attachPed == Ped());
    CHECK(CConversations::m_AwkwardSayStatus == 1);
    CHECK(conv.m_Status == 2);

    // Speech 0 is silent.
    Reset();
    ext_TimeInMilliseconds = 20000;
    CConversations::m_aNodes[0].m_Speech = 0;
    ConversationForPed_Update(&conv);
    CHECK(sayCount == 0 && preloadCount == 0);
    CHECK(conv.m_Status == 2);

    // ---- Update: STATUS_PLAYER_SPEAKING ----
    Reset(); // 4000 ms elapsed -> ped speaks, no pad poll
    ext_TimeInMilliseconds = 5000;
    conv.m_Status = 1;
    conv.m_LastTimeWeWereCloseEnough = 5000;
    ConversationForPed_Update(&conv);
    CHECK(conv.m_Status == 2 && sayCount == 1);
    CHECK(yesPolls == 0 && noPolls == 0);

    Reset(); // No press while player speaking -> ped speaks
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 1;
    conv.m_LastTimeWeWereCloseEnough = 1000;
    noDown = true;
    ConversationForPed_Update(&conv);
    CHECK(noPolls == 1 && yesPolls == 0);
    CHECK(conv.m_Status == 2 && conv.m_CurrentNode == 0);

    Reset(); // no press -> wait, refresh close timestamp
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 1;
    conv.m_LastTimeWeWereCloseEnough = 900;
    ConversationForPed_Update(&conv);
    CHECK(conv.m_Status == 1);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 1000);
    CHECK(sayCount == 0);

    // ---- Update: answers ----
    Reset(); // No answer
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 3;
    conv.m_LastTimeWeWereCloseEnough = 1000;
    noDown = true;
    yesDown = true; // tie: No wins, Yes never polled
    ConversationForPed_Update(&conv);
    CHECK(noPolls == 1 && yesPolls == 0);
    CHECK(std::strcmp(ext_gString, "NODE0N") == 0);
    CHECK(addJumpQCount == 1 &&
          std::strcmp(addJumpQKey, "NODE0N") == 0);
    CHECK(addJumpQStyle == 3 && addJumpQTime == 4000);
    CHECK(sayCount == 1 && sayPed == Player() && saySpeech == 30);
    CHECK(conv.m_CurrentNode == 2);
    CHECK(addMsgCount == 1 && std::strcmp(addMsgKey, "NO2") == 0);
    CHECK(addMsgStyle == 1 && addMsgTime == 4000 && addMsgFlag);
    CHECK(conv.m_Status == 1);
    CHECK(conv.m_LastChange == 1000 &&
          conv.m_LastTimeWeWereCloseEnough == 1000);

    Reset(); // Yes answer, negative SpeechY -> mission audio
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 3;
    conv.m_LastTimeWeWereCloseEnough = 1000;
    CConversations::m_aNodes[0].m_SpeechY = -9;
    yesDown = true;
    ConversationForPed_Update(&conv);
    CHECK(noPolls == 1 && yesPolls == 1);
    CHECK(std::strcmp(ext_gString, "NODE0Y") == 0);
    CHECK(sayCount == 0);
    CHECK(preloadCount == 1 && preloadSpeech == 9);
    CHECK(attachCount == 1 && attachPed == Player());
    CHECK(CConversations::m_AwkwardSayStatus == 1);
    CHECK(conv.m_CurrentNode == 1 && conv.m_Status == 1);
    CHECK(addMsgCount == 1 && std::strcmp(addMsgKey, "YES1") == 0);

    Reset(); // suppressed answer: no messages, still advances
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 0;
    conv.m_LastTimeWeWereCloseEnough = 1000;
    conv.m_bSuppressSubtitles = true;
    yesDown = true;
    ConversationForPed_Update(&conv);
    CHECK(clearSmallCount == 0 && addJumpQCount == 0 &&
          addMsgCount == 0);
    CHECK(ext_gString[0] == '\0');
    CHECK(sayCount == 1 && saySpeech == 20);
    CHECK(conv.m_CurrentNode == 1 && conv.m_Status == 1);

    // 400 ms gate: no polling at exactly +400.
    Reset();
    ext_TimeInMilliseconds = 400;
    conv.m_Status = 3;
    conv.m_LastTimeWeWereCloseEnough = 400;
    yesDown = true;
    ConversationForPed_Update(&conv);
    CHECK(yesPolls == 0 && noPolls == 0);
    CHECK(conv.m_Status == 3 && conv.m_CurrentNode == 0);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 400);

    // No Yes/No node: Yes is not polled at all.
    Reset();
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 3;
    conv.m_LastTimeWeWereCloseEnough = 900;
    CConversations::m_aNodes[0].m_NodeYes = -1;
    CConversations::m_aNodes[0].m_NodeNo = -1;
    yesDown = noDown = true;
    ConversationForPed_Update(&conv);
    CHECK(yesPolls == 0 && noPolls == 0);
    CHECK(conv.m_Status == 3);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 1000);

    // Ped speaking >4000 ms -> waiting for input (answers
    // are polled first in status 2, quirk).
    Reset();
    ext_TimeInMilliseconds = 5000;
    conv.m_Status = 2;
    conv.m_LastTimeWeWereCloseEnough = 5000;
    ConversationForPed_Update(&conv);
    CHECK(noPolls == 1 && yesPolls == 1);
    CHECK(conv.m_Status == 3);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 5000);

    // Unknown status >3: only the timestamp refreshes.
    Reset();
    ext_TimeInMilliseconds = 1000;
    conv.m_Status = 7;
    conv.m_LastTimeWeWereCloseEnough = 900;
    yesDown = noDown = true;
    ConversationForPed_Update(&conv);
    CHECK(yesPolls == 0 && noPolls == 0);
    CHECK(conv.m_Status == 7);
    CHECK(conv.m_LastTimeWeWereCloseEnough == 1000);

    if (failures == 0)
        std::printf("all conversation_for_ped tests passed\n");
    return failures ? 1 : 0;
}
