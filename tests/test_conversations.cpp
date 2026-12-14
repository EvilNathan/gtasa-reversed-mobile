// Host tests for CConversations (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed in other repo files are weak (attribute in front of
// the out-of-line definition), the rest are strong test doubles.
#include "../source/game/Control/Conversations.h"

#include <cctype>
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

// ---- recording state ----
static int preloadCount, preloadSlot, preloadSpeech;
static int attachCount, attachSlot;
static void* attachPed;
static uint8 loadingStatus, sampleFinished;
static int playCount;
static int registerCount;
static void* registerEntity;
static void* registerRef;
static int convUpdateCount;
static void* convUpdateLast;
static int isPlayerPosCount;
static void* isPlayerPosSelf;
static bool isPlayerPosFlag;
static int clearRecCount;
static void* clearRecLast;

// ---- external variables (weak = already reversed elsewhere) ----
WEAK uint8 ext_AudioEngine[16] __asm__("AudioEngine");
WEAK uint32 ext_TimeInMilliseconds
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- external functions ----
#define STUB(weak, ret, name, mangled, args)                           \
    extern "C" weak ret name args __asm__(mangled);                    \
    extern "C" weak ret name args

STUB(WEAK, void, stub_PreloadMissionAudio,
     "_ZN12CAudioEngine19PreloadMissionAudioEhi",
     (void*, uint8 slot, int32 speech)) {
    preloadCount++;
    preloadSlot = slot;
    preloadSpeech = speech;
}
STUB(WEAK, void, stub_AttachMissionAudioToPed,
     "_ZN12CAudioEngine23AttachMissionAudioToPedEhP4CPed",
     (void*, uint8 slot, CPed* ped)) {
    attachCount++;
    attachSlot = slot;
    attachPed = ped;
}
STUB(WEAK, uint8, stub_GetMissionAudioLoadingStatus,
     "_ZN12CAudioEngine28GetMissionAudioLoadingStatusEh", (void*, uint8)) {
    return loadingStatus;
}
STUB(WEAK, void, stub_PlayLoadedMissionAudio,
     "_ZN12CAudioEngine22PlayLoadedMissionAudioEh", (void*, uint8)) {
    playCount++;
}
STUB(WEAK, uint8, stub_IsMissionAudioSampleFinished,
     "_ZN12CAudioEngine28IsMissionAudioSampleFinishedEh", (void*, uint8)) {
    return sampleFinished;
}
STUB(WEAK, void, stub_RegisterReference,
     "_ZN7CEntity17RegisterReferenceEPPS_", (CPed* entity, CPed** ref)) {
    registerCount++;
    registerEntity = entity;
    registerRef = ref;
}
// Not yet reversed anywhere: strong.
STUB(, void, stub_MakeUpperCase, "_Z13MakeUpperCasePc", (char* str)) {
    for (; *str; str++)
        *str = static_cast<char>(std::toupper(static_cast<uint8>(*str)));
}
STUB(, void, stub_ConversationForPedUpdate,
     "_ZN19CConversationForPed6UpdateEv", (CConversationForPed* self)) {
    convUpdateCount++;
    convUpdateLast = self;
}
STUB(, bool, stub_ConversationForPedIsPlayerInPosition,
     "_ZN19CConversationForPed33IsPlayerInPositionForConversationEb",
     (CConversationForPed* self, bool flag)) {
    isPlayerPosCount++;
    isPlayerPosSelf = self;
    isPlayerPosFlag = flag;
    return self != nullptr && flag;
}
STUB(, void, stub_ConversationNodeClearRecursively,
     "_ZN17CConversationNode16ClearRecursivelyEv",
     (CConversationNode* self)) {
    clearRecCount++;
    clearRecLast = self;
}

static CPed* FakePed(int n) {
    return reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x10000 + n * 0x100));
}

static void Reset() {
    std::memset(CConversations::m_aNodes, 0, sizeof(CConversations::m_aNodes));
    std::memset(CConversations::m_aTempNodes, 0,
                sizeof(CConversations::m_aTempNodes));
    std::memset(CConversations::m_aConversations, 0,
                sizeof(CConversations::m_aConversations));
    CConversations::m_bSettingUpConversation = false;
    CConversations::m_pSettingUpConversationPed = nullptr;
    CConversations::m_SettingUpConversationNumNodes = 0;
    CConversations::m_AwkwardSayStatus = 0;
    preloadCount = attachCount = playCount = registerCount = 0;
    convUpdateCount = isPlayerPosCount = clearRecCount = 0;
    loadingStatus = sampleFinished = 0;
    ext_TimeInMilliseconds = 0;
}

int main() {
    // ---- Clear: fields reset, quirks preserved ----
    Reset();
    CConversations::m_aConversations[3].m_FirstNode = 7;
    CConversations::m_aConversations[3].m_CurrentNode = 8;
    CConversations::m_aConversations[3].m_pPed = FakePed(1);
    CConversations::m_aConversations[3].m_LastChange = 99;
    CConversations::m_aConversations[3].m_LastTimeWeWereCloseEnough = 88;
    CConversations::m_aConversations[3].m_Status = 2;
    CConversations::m_aConversations[3].m_bEnabled = true;
    CConversations::m_aConversations[3].m_bSuppressSubtitles = true;
    std::strcpy(CConversations::m_aNodes[5].m_Name, "HELLO");
    CConversations::m_aNodes[5].m_NodeYes = 1;
    CConversations::m_aNodes[5].m_Speech = 42;
    CConversations::m_bSettingUpConversation = true;
    CConversations::m_AwkwardSayStatus = 2;
    CConversations::m_SettingUpConversationNumNodes = 4;
    CConversations::m_pSettingUpConversationPed = FakePed(2);
    CConversations::Clear();
    CHECK(CConversations::m_aConversations[3].m_FirstNode == -1);
    CHECK(CConversations::m_aConversations[3].m_CurrentNode == -1);
    CHECK(CConversations::m_aConversations[3].m_pPed == nullptr);
    CHECK(CConversations::m_aConversations[3].m_LastChange == 0);
    CHECK(CConversations::m_aConversations[3].m_LastTimeWeWereCloseEnough == 0);
    CHECK(CConversations::m_aConversations[3].m_Status == 2); // quirk
    CHECK(CConversations::m_aConversations[3].m_bEnabled);     // quirk
    CHECK(CConversations::m_aConversations[3].m_bSuppressSubtitles);
    CHECK(CConversations::m_aNodes[5].m_Name[0] == '\0');
    CHECK(CConversations::m_aNodes[5].m_Name[1] == 'E'); // quirk
    CHECK(CConversations::m_aNodes[5].m_NodeYes == -1);
    CHECK(CConversations::m_aNodes[5].m_NodeNo == -1);
    CHECK(CConversations::m_aNodes[5].m_Speech == 0);
    CHECK(!CConversations::m_bSettingUpConversation);
    CHECK(CConversations::m_AwkwardSayStatus == 0);
    CHECK(CConversations::m_SettingUpConversationNumNodes == 4); // quirk
    CHECK(CConversations::m_pSettingUpConversationPed == FakePed(2));

    // ---- AwkwardSay + Update state machine ----
    Reset();
    CConversations::AwkwardSay(1234, FakePed(1));
    CHECK(preloadCount == 1 && preloadSlot == 0 && preloadSpeech == 1234);
    CHECK(attachCount == 1 && attachSlot == 0 && attachPed == FakePed(1));
    CHECK(CConversations::m_AwkwardSayStatus == 1);
    loadingStatus = 0;
    CConversations::Update(); // still loading: no conv updates
    CHECK(convUpdateCount == 0 && playCount == 0);
    CHECK(CConversations::m_AwkwardSayStatus == 1);
    loadingStatus = 1;
    CConversations::Update(); // starts playing, still no conv updates
    CHECK(playCount == 1 && convUpdateCount == 0);
    CHECK(CConversations::m_AwkwardSayStatus == 2);
    sampleFinished = 0;
    CConversations::Update(); // playing: no conv updates
    CHECK(convUpdateCount == 0);
    CHECK(CConversations::m_AwkwardSayStatus == 2);
    sampleFinished = 1;
    CConversations::Update(); // finished: status 0 + convs update
    CHECK(CConversations::m_AwkwardSayStatus == 0);
    CHECK(convUpdateCount == 14);
    CHECK(convUpdateLast == &CConversations::m_aConversations[13]);
    CConversations::Update(); // inactive: convs update
    CHECK(convUpdateCount == 28);

    // ---- FindFreeNodeSlot: marks X, full returns 0 ----
    Reset();
    std::strcpy(CConversations::m_aNodes[0].m_Name, "USED");
    CHECK(CConversations::FindFreeNodeSlot() == 1);
    CHECK(std::strcmp(CConversations::m_aNodes[1].m_Name, "X") == 0);
    for (auto& node : CConversations::m_aNodes)
        node.m_Name[0] = 'A';
    CHECK(CConversations::FindFreeNodeSlot() == 0); // quirk

    // ---- FindFreeConversationSlot ----
    Reset();
    CHECK(CConversations::FindFreeConversationSlot() ==
          &CConversations::m_aConversations[0]);
    for (auto& conv : CConversations::m_aConversations)
        conv.m_pPed = FakePed(1);
    CHECK(CConversations::FindFreeConversationSlot() == nullptr);
    CConversations::m_aConversations[9].m_pPed = nullptr;
    CHECK(CConversations::FindFreeConversationSlot() ==
          &CConversations::m_aConversations[9]);

    // ---- Start/SetUp/Done flow, incl. uppercase asymmetry ----
    Reset();
    ext_TimeInMilliseconds = 777;
    CConversations::StartSettingUpConversation(FakePed(3));
    CHECK(CConversations::m_pSettingUpConversationPed == FakePed(3));
    CHECK(registerCount == 1 && registerEntity == FakePed(3));
    CHECK(registerRef == &CConversations::m_pSettingUpConversationPed);
    CHECK(CConversations::m_SettingUpConversationNumNodes == 0);
    CHECK(CConversations::m_bSettingUpConversation);
    char n1[] = "start", y1[] = "yesnd", o1[] = "nond";
    char n2[] = "yesnd", n3[] = "nond";
    CConversations::SetUpConversationNode(n1, y1, o1, 10, 11, 12);
    CConversations::SetUpConversationNode(n2, nullptr, nullptr, 20, 0, 0);
    CConversations::SetUpConversationNode(n3, nullptr, nullptr, 30, 0, 0);
    CHECK(CConversations::m_SettingUpConversationNumNodes == 3);
    CHECK(std::strcmp(CConversations::m_aTempNodes[0].m_Name, "START") == 0);
    // quirk: yes-name kept as-is, no-name uppercased
    CHECK(std::strcmp(CConversations::m_aTempNodes[0].m_NameNodeYes,
                      "yesnd") == 0);
    CHECK(std::strcmp(CConversations::m_aTempNodes[0].m_NameNodeNo,
                      "NOND") == 0);
    CHECK(CConversations::m_aTempNodes[1].m_NameNodeYes[0] == '\0');
    CConversations::DoneSettingUpConversation(true);
    CHECK(CConversations::m_SettingUpConversationNumNodes == 0);
    CHECK(!CConversations::m_bSettingUpConversation);
    CHECK(CConversations::m_pSettingUpConversationPed == FakePed(3)); // quirk
    auto& conv0 = CConversations::m_aConversations[0];
    CHECK(conv0.m_pPed == FakePed(3));
    CHECK(registerCount == 2 && registerRef == &conv0.m_pPed);
    CHECK(conv0.m_FirstNode == 0 && conv0.m_CurrentNode == 0);
    CHECK(conv0.m_Status == 0 && conv0.m_bEnabled);
    CHECK(conv0.m_bSuppressSubtitles);
    CHECK(conv0.m_LastChange == 777);
    CHECK(conv0.m_LastTimeWeWereCloseEnough == 0);
    CHECK(std::strcmp(CConversations::m_aNodes[0].m_Name, "START") == 0);
    CHECK(std::strcmp(CConversations::m_aNodes[1].m_Name, "YESND") == 0);
    CHECK(std::strcmp(CConversations::m_aNodes[2].m_Name, "NOND") == 0);
    // lowercase yes-name never matched "YESND" (quirk), no-link did
    CHECK(CConversations::m_aNodes[0].m_NodeYes == -1);
    CHECK(CConversations::m_aNodes[0].m_NodeNo == 2);
    CHECK(CConversations::m_aNodes[0].m_Speech == 10);
    CHECK(CConversations::m_aNodes[0].m_SpeechY == 11);
    CHECK(CConversations::m_aNodes[0].m_SpeechN == 12);
    CHECK(CConversations::m_aNodes[1].m_NodeYes == -1);
    CHECK(CConversations::m_aNodes[1].m_Speech == 20);

    // ---- Find / IsConversationAtNode ----
    CHECK(CConversations::FindConversationForPed(FakePed(3)) == &conv0);
    CHECK(CConversations::FindConversationForPed(FakePed(9)) == nullptr);
    CHECK(CConversations::FindConversationForPed(nullptr) ==
          &CConversations::m_aConversations[1]); // first free slot
    char ask[] = "start";
    CHECK(CConversations::IsConversationAtNode(ask, FakePed(3)));
    CHECK(std::strcmp(ask, "START") == 0); // buffer mutated
    char ask2[] = "yesnd";
    CHECK(!CConversations::IsConversationAtNode(ask2, FakePed(3)));
    conv0.m_Status = 1; // player speaking
    char ask3[] = "start";
    CHECK(!CConversations::IsConversationAtNode(ask3, FakePed(3)));
    conv0.m_Status = 0;
    conv0.m_CurrentNode = -1;
    char ask4[] = "start";
    CHECK(!CConversations::IsConversationAtNode(ask4, FakePed(3)));
    conv0.m_CurrentNode = 0;

    // ---- Enable / GetStatus, incl. slot-13 quirk ----
    CConversations::EnableConversation(FakePed(3), false);
    CHECK(!conv0.m_bEnabled);
    CConversations::m_aConversations[13].m_bEnabled = false;
    CConversations::EnableConversation(FakePed(9), true); // unknown ped
    CHECK(CConversations::m_aConversations[13].m_bEnabled);
    conv0.m_Status = 3;
    CHECK(CConversations::GetConversationStatus(FakePed(3)) == 3);
    CConversations::m_aConversations[13].m_Status = 2;
    CHECK(CConversations::GetConversationStatus(FakePed(9)) == 2);
    CHECK(CConversations::IsConversationGoingOn());
    conv0.m_Status = 0;
    CConversations::m_aConversations[13].m_Status = 0;
    CHECK(!CConversations::IsConversationGoingOn());

    // ---- IsPlayerInPosition forwards, null this for unknown ----
    CHECK(CConversations::IsPlayerInPositionForConversation(FakePed(3), true));
    CHECK(isPlayerPosSelf == &conv0 && isPlayerPosFlag);
    CHECK(!CConversations::IsPlayerInPositionForConversation(FakePed(9), true));
    CHECK(isPlayerPosSelf == nullptr);

    // ---- RemoveConversationForPed ----
    conv0.m_Status = 2;
    conv0.m_LastChange = 55;
    CConversations::RemoveConversationForPed(FakePed(3));
    CHECK(clearRecCount == 1);
    CHECK(clearRecLast == &CConversations::m_aNodes[0]);
    CHECK(conv0.m_pPed == nullptr);
    CHECK(conv0.m_FirstNode == -1 && conv0.m_CurrentNode == -1);
    CHECK(conv0.m_LastChange == 0);
    CHECK(conv0.m_Status == 2); // quirk: survives

    if (failures == 0)
        std::printf("all conversations tests passed\n");
    return failures ? 1 : 0;
}
