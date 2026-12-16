// Host tests for CPedToPlayerConversations (reversed, NOT
// verified on device). Recording fakes for every external:
// already-reversed symbols are stubbed weak (attribute in
// front of the out-of-line definition); not-yet-reversed
// ones with weak inert stubs in tests/collision_stubs.cpp
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs; rand/sinf/cosf are the real ones, seeded per test.
// Fake peds are raw buffers with the TERAMATI field offsets;
// no vptr is asserted.
#undef NDEBUG
#include "../source/game/Peds/PedToPlayerConversations.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Control/Conversations.h"
#include "../source/game/Core/Vector.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

struct Raw {
    alignas(16) char bytes[0x1000];
    Raw() { std::memset(bytes, 0, sizeof(bytes)); }
    void* p() { return bytes; }
};
static Raw playerBuf, pedBuf, vehicleBuf, playerDataBuf, wantedBuf,
    clothesBuf, intelligenceBuf, modelInfoBuf;
alignas(16) static char poolStorage[0x9C8];
static uint8 poolFlags[4];
static struct {
    void* storage;
    uint8* flags;
    int32 size;
    int32 freeIndex;
    bool owns;
    bool deal;
} poolObj;

// ---- fixture state ----
static int cntFindPed, cntFindVehicle, cntRelease, cntRequest,
    cntEnable, cntDisable, cntWillChat, cntGetPad;
static void* g_vehicle;
static bool g_readyPlayer, g_readyPed, g_onScreen, g_willChat,
    g_request, g_talking, g_hair, g_tattoo, g_yes, g_no;
static bool g_lookingPlayer, g_lookingPed;
static int g_willChatMax;
static float g_stats[128];
struct SayRec { void* ped; int code; int flag; };
static std::vector<SayRec> says;
static std::vector<void*> aborts;
static std::vector<std::string> lookAts;
static std::vector<std::string> taskLog;
static void* lastRefEntity;
static void** lastRefSlot;

using Conv = CPedToPlayerConversations;

// ---- strong stubs: not-yet-reversed externals ----
void* stubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int32) {
    cntFindPed++;
    return playerBuf.p();
}
void* stubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
void* stubFindPlayerVehicle(int32, bool) {
    cntFindVehicle++;
    return g_vehicle;
}
CVector stubFindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stubFindPlayerCoors(int32) {
    return at<CVector>(playerBuf.p(), 0x08);
}
uint32 stubTimer asm("_ZN6CTimer22m_snTimeInMillisecondsE");
bool stubGangWars asm("_ZN9CGangWars15bGangWarsActiveE");
float stubWind asm("_ZN8CWeather4WindE");
uint8 stubHours asm("_ZN6CClock18ms_nGameClockHoursE");
void* stubPedPool asm("_ZN6CPools11ms_pPedPoolE");
void* stubModelInfos[64] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char stubIkMan[0x100] asm("g_ikChainMan");

// ---- weak stubs: already-reversed externals ----
__attribute__((weak)) CConversationForPed stubConversations[14]
    asm("_ZN14CConversations16m_aConversationsE");

#define WEAK(ret, name, mangled, args) \
    __attribute__((weak)) ret name args asm(mangled); \
    __attribute__((weak)) ret name args

WEAK(void, stubRegisterReference,
     "_ZN7CEntity17RegisterReferenceEPPS_",
     (void* entity, void** ref)) {
    lastRefEntity = entity;
    lastRefSlot = ref;
}
WEAK(bool, stubGetIsOnScreen, "_ZN7CEntity13GetIsOnScreenEv",
     (void*)) {
    return g_onScreen;
}
WEAK(bool, stubPedReady, "_ZN4CPed25PedIsReadyForConversationEb",
     (void* ped, bool)) {
    return ped == playerBuf.p() ? g_readyPlayer : g_readyPed;
}
WEAK(int16, stubSay, "_ZN4CPed3SayEtjfhhh",
     (void* ped, uint16 code, uint32, float, uint8 flag, uint8,
      uint8)) {
    says.push_back({ped, code, flag});
    return 0;
}
WEAK(uint8, stubGetPedTalking, "_ZN4CPed13GetPedTalkingEv",
     (void*)) {
    return g_talking ? 1 : 0;
}
WEAK(void, stubEnableSpeech, "_ZN4CPed15EnablePedSpeechEv",
     (void*)) {
    cntEnable++;
}
WEAK(void, stubDisableSpeech, "_ZN4CPed16DisablePedSpeechEs",
     (void*, int16)) {
    cntDisable++;
}
WEAK(uint8, stubRequest,
     "_ZN23CAEPedSpeechAudioEntity25RequestPlayerConversationEP4CPed",
     (void*)) {
    cntRequest++;
    return g_request ? 1 : 0;
}
WEAK(void, stubRelease,
     "_ZN23CAEPedSpeechAudioEntity25ReleasePlayerConversationEv",
     ()) {
    cntRelease++;
}
WEAK(uint8, stubWillChat,
     "_ZN23CAEPedSpeechAudioEntity21WillPedChatAboutTopicEs",
     (void* self, int16)) {
    cntWillChat++;
    CHECK(self == poolStorage + 0x340);
    return (g_willChat && cntWillChat <= g_willChatMax) ? 1 : 0;
}
WEAK(bool, stubHair, "_ZN15CPedClothesDesc20HasVisibleNewHairCutEi",
     (void*, int32)) {
    return g_hair;
}
WEAK(bool, stubTattoo, "_ZN15CPedClothesDesc16HasVisibleTattooEv",
     (void*)) {
    return g_tattoo;
}
WEAK(float, stubGetStat, "_ZN6CStats12GetStatValueEt",
     (uint16 stat)) {
    return g_stats[stat];
}
WEAK(void*, stubGetPad, "_ZN4CPad6GetPadEi", (int32)) {
    cntGetPad++;
    return nullptr;
}
WEAK(bool, stubYes, "_ZN4CPad23ConversationYesJustDownEv",
     (void*)) {
    return g_yes;
}
WEAK(bool, stubNo, "_ZN4CPad22ConversationNoJustDownEv", (void*)) {
    return g_no;
}
WEAK(bool, stubIsLooking, "_ZN16IKChainManager_c9IsLookingEP4CPed",
     (void*, void* ped)) {
    return ped == playerBuf.p() ? g_lookingPlayer : g_lookingPed;
}
WEAK(void, stubAbortLookAt,
     "_ZN16IKChainManager_c11AbortLookAtEP4CPedi",
     (void*, void* ped, int32 blend)) {
    CHECK(blend == 250);
    aborts.push_back(ped);
}
WEAK(void, stubLookAt,
     "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     (void*, char* name, void* ped, void* entity, int32 duration,
      int32 bone, void* offset, uint8 keep, float speed,
      int32 blend, int32 priority, uint8 force)) {
    CHECK(duration == 100000 && bone == 5 && !offset && !keep &&
          speed == 0.25f && blend == 500 && priority == 8 && !force);
    lookAts.push_back(std::string(name) +
                      (ped == poolStorage ? ":ped" : ":player") +
                      (entity == poolStorage ? ">ped" : ">player"));
}
WEAK(void*, stubTaskNew, "_ZN5CTasknwEm", (std::size_t size)) {
    taskLog.push_back("new" + std::to_string(size));
    return std::malloc(size);
}
WEAK(void, stubSeqCtor, "_ZN20CTaskComplexSequenceC1Ev", (void*)) {
    taskLog.push_back("seq");
}
WEAK(void, stubSeqAdd, "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
     (void*, void*)) {
    taskLog.push_back("add");
}
WEAK(void, stubStandStill, "_ZN21CTaskSimpleStandStillC1Eibbf",
     (void*, int32 duration, bool, bool, float speed)) {
    CHECK(duration == 2000 && speed == 8.0f);
    taskLog.push_back("stand");
}
WEAK(void, stubKill, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji",
     (void*, void* target, int32 a, uint32, uint32, uint32,
      int32)) {
    CHECK(target == playerBuf.p() && a == -1);
    taskLog.push_back("kill");
}
WEAK(void, stubEventCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
     (void*, int32 command, void*, bool)) {
    CHECK(command == 3);
    taskLog.push_back("event");
}
WEAK(void, stubEventDtor, "_ZN19CEventScriptCommandD1Ev", (void*)) {
    taskLog.push_back("~event");
}
WEAK(void, stubEventAdd, "_ZN11CEventGroup3AddER6CEventb",
     (void* group, void*, bool)) {
    CHECK(group == static_cast<char*>(intelligenceBuf.p()) + 0xC8);
    taskLog.push_back("groupadd");
}

static void reset() {
    cntFindPed = cntFindVehicle = cntRelease = cntRequest =
        cntEnable = cntDisable = cntWillChat = cntGetPad = 0;
    g_vehicle = nullptr;
    g_readyPlayer = g_readyPed = g_onScreen = g_willChat =
        g_request = true;
    g_talking = g_hair = g_tattoo = g_yes = g_no = false;
    g_willChatMax = 1000000;
    g_lookingPlayer = g_lookingPed = false;
    std::memset(g_stats, 0, sizeof(g_stats));
    says.clear();
    aborts.clear();
    lookAts.clear();
    taskLog.clear();
    lastRefEntity = nullptr;
    lastRefSlot = nullptr;
    stubTimer = 100000;
    stubGangWars = false;
    stubWind = 0.3f;
    stubHours = 12;
    Conv::m_State = 0;
    Conv::m_pPed = nullptr;
    Conv::m_Topic = -1;
    Conv::m_StartTime = 0;
    Conv::m_TimeOfLastPlayerConversation = 0;
    Conv::m_bPositiveOpening = false;
    Conv::m_bPositiveReply = false;
    for (auto& c : stubConversations)
        c.m_Status = 0;
    // Player at origin facing +y; ped 3 m ahead facing -y.
    std::memset(playerBuf.bytes, 0, sizeof(playerBuf.bytes));
    std::memset(pedBuf.bytes, 0, sizeof(pedBuf.bytes));
    std::memset(vehicleBuf.bytes, 0, sizeof(vehicleBuf.bytes));
    std::memset(poolStorage, 0, sizeof(poolStorage));
    std::memset(poolFlags, 0, sizeof(poolFlags));
    poolObj = {poolStorage, poolFlags, 1, 0, false, false};
    stubPedPool = &poolObj;
    at<void*>(playerBuf.p(), 0x540) = playerDataBuf.p();
    at<void*>(playerDataBuf.p(), 0x00) = wantedBuf.p();
    at<int32>(wantedBuf.p(), 0x2C) = 0;
    at<void*>(playerDataBuf.p(), 0x08) = clothesBuf.p();
    void* ped = poolStorage;
    at<CVector>(ped, 0x08) = CVector(0.0f, 3.0f, 0.0f);
    at<float>(ped, 0x14) = 3.14159265f;
    at<uint8>(ped, 0x548) = 1;
    at<int32>(ped, 0x720) = 0;
    at<void*>(ped, 0x538) = intelligenceBuf.p();
    stubModelInfos[0] = modelInfoBuf.p();
    at<int8>(modelInfoBuf.p(), 0x7D) = 0;
    at<float>(vehicleBuf.p(), 0x634) = 0.0f;
}
static void* ped() { return poolStorage; }

// Predict the topic rand pick for a seed, then reseed so
// Update sees the same first rand().
static int topicForSeed(unsigned seed, bool special) {
    std::srand(seed);
    float unit = static_cast<float>(std::rand() & 0xFFFF) / 65536.0f;
    return 8 * (special ? 1 : 0) +
           static_cast<int>(unit * (special ? 2.0f : 7.0f)) -
           (special ? 0 : 0);
}
static unsigned seedForTopic(int topic, bool special) {
    for (unsigned s = 1; s < 100000; s++)
        if (topicForSeed(s, special) == topic)
            return s;
    return 0;
}

int main() {
    // Clear: idle only clears ped/timer; active also releases.
    reset();
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_TimeOfLastPlayerConversation = 5;
    Conv::m_Topic = 4;
    Conv::Clear();
    CHECK(cntRelease == 0 && !Conv::m_pPed &&
          Conv::m_TimeOfLastPlayerConversation == 0 &&
          Conv::m_Topic == 4);
    Conv::m_State = 2;
    Conv::Clear();
    CHECK(cntRelease == 1 && Conv::m_State == 0);

    // EndConversation: state/release/speech/aborts; m_pPed kept.
    reset();
    Conv::m_State = 3;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    g_lookingPlayer = g_lookingPed = true;
    Conv::EndConversation();
    CHECK(Conv::m_State == 0 && cntRelease == 1 && cntEnable == 1 &&
          aborts.size() == 2 && Conv::m_pPed);

    // State 0 gates: cooldown, vehicle, wanted, busy slot,
    // player not ready, gang war.
    reset();
    stubTimer = 30000;
    Conv::Update();
    CHECK(says.empty() && cntWillChat == 0);
    reset();
    g_vehicle = vehicleBuf.p();
    Conv::Update();
    CHECK(cntWillChat == 0 && lastRefEntity == vehicleBuf.p());
    reset();
    at<int32>(wantedBuf.p(), 0x2C) = 1;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    stubConversations[13].m_Status = 1;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    g_readyPlayer = false;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    stubGangWars = true;
    Conv::Update();
    CHECK(cntWillChat == 0);

    // Candidate filters: created-by, script brain, offscreen,
    // facing away, too far.
    reset();
    at<uint8>(ped(), 0x548) = 2;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    at<uint8>(ped(), 0x58E) = 0x80;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    g_onScreen = false;
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    at<float>(ped(), 0x14) = 0.0f; // faces +y, away from player
    Conv::Update();
    CHECK(cntWillChat == 0);
    reset();
    at<CVector>(ped(), 0x08) = CVector(0.0f, 7.0f, 0.0f);
    Conv::Update();
    CHECK(cntWillChat == 0);

    // Topic 1 positive opening: full start sequence.
    reset();
    g_stats[66] = 1000.0f;
    std::srand(seedForTopic(1, false));
    Conv::Update();
    CHECK(Conv::m_State == 1 && Conv::m_Topic == 1 &&
          Conv::m_bPositiveOpening &&
          Conv::m_pPed == reinterpret_cast<CPed*>(ped()) &&
          Conv::m_StartTime == stubTimer &&
          Conv::m_TimeOfLastPlayerConversation == stubTimer &&
          cntDisable == 1 && says.size() == 1 &&
          says[0].code == 0x3A && says[0].flag == 1 &&
          lookAts.size() == 2 &&
          lookAts[0] == "Ped2Pl_Conversation:ped>player" &&
          lookAts[1] == "Ped2Pl_ConversationP:player>ped" &&
          lastRefSlot ==
              reinterpret_cast<void**>(&Conv::m_pPed));

    // Topic 1 negative / middle (no start) / request refused.
    reset();
    g_stats[66] = 0.0f;
    std::srand(seedForTopic(1, false));
    Conv::Update();
    CHECK(Conv::m_State == 1 && !Conv::m_bPositiveOpening &&
          says.size() == 1 && says[0].code == 0x31);
    reset();
    g_stats[66] = 500.0f; // v = 244, middle band
    g_willChatMax = 1; // later retries hit the same ped (pool 1)
    std::srand(seedForTopic(1, false));
    Conv::Update();
    CHECK(Conv::m_State == 0 && says.empty());
    reset();
    g_stats[66] = 1000.0f;
    g_request = false;
    g_willChatMax = 1;
    std::srand(seedForTopic(1, false));
    Conv::Update();
    CHECK(Conv::m_State == 0 && cntRequest >= 1 && says.empty());

    // WillPedChatAboutTopic refusal skips before request.
    reset();
    g_willChat = false;
    Conv::Update();
    CHECK(cntWillChat >= 1 && cntRequest == 0 && Conv::m_State == 0);

    // Topic 0: pLastVehicle remembered from an earlier frame
    // in a vehicle; class mask 0x72 -> negative 0x30, mask
    // 0x20C with field +0x634 > 800 -> positive 0x39.
    reset();
    g_vehicle = vehicleBuf.p();
    Conv::Update(); // in vehicle: only remembers it
    g_vehicle = nullptr;
    at<int8>(modelInfoBuf.p(), 0x7D) = 1;
    std::srand(seedForTopic(0, false));
    Conv::Update();
    CHECK(Conv::m_State == 1 && Conv::m_Topic == 0 &&
          says.size() == 1 && says[0].code == 0x30 &&
          !Conv::m_bPositiveOpening);
    reset();
    g_vehicle = vehicleBuf.p();
    Conv::Update();
    g_vehicle = nullptr;
    at<int8>(modelInfoBuf.p(), 0x7D) = 2;
    at<float>(vehicleBuf.p(), 0x634) = 900.0f;
    std::srand(seedForTopic(0, false));
    Conv::Update();
    CHECK(Conv::m_State == 1 && says.size() == 1 &&
          says[0].code == 0x39 && Conv::m_bPositiveOpening);

    // Topic 8 (special ped type): opening 0xFB positive.
    reset();
    at<int32>(ped(), 0x720) = 9; // mask 0x1FE80: types 7,9..16
    std::srand(seedForTopic(8, true));
    Conv::Update();
    CHECK(Conv::m_State == 1 && Conv::m_Topic == 8 &&
          says.size() == 1 && says[0].code == 0xFB);

    // Topic 7 (weather) is unreachable from the pick:
    // (rand & 0xFFFF) / 65536 * 7 truncates to 0..6, and
    // special types give 8/9 (quirk kept in the .cpp).

    // Topic 3: seed byte is fp16-bits ~0, so stats decide.
    reset();
    g_stats[23] = 600.0f;
    g_stats[21] = 300.0f;
    at<uint16>(ped(), 0x30) = 0xFFFF;
    std::srand(seedForTopic(3, false));
    Conv::Update();
    CHECK(Conv::m_State == 1 && says[0].code == 0x3C);

    // State 1 yes (positive, topic 1) -> state 3, player line.
    reset();
    Conv::m_State = 1;
    Conv::m_Topic = 1;
    Conv::m_bPositiveOpening = true;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer;
    g_yes = true;
    Conv::Update();
    CHECK(Conv::m_State == 3 && says.size() == 1 &&
          says[0].ped == playerBuf.p() && says[0].code == 0x82 &&
          Conv::m_StartTime == stubTimer);

    // State 1 yes topic 8: attack or not, always ends.
    for (unsigned s = 1; s < 200; s++) {
        reset();
        Conv::m_State = 1;
        Conv::m_Topic = 8;
        Conv::m_bPositiveOpening = true;
        Conv::m_pPed = reinterpret_cast<CPed*>(ped());
        Conv::m_StartTime = stubTimer;
        g_yes = true;
        std::srand(s);
        int pct = static_cast<int>(
            static_cast<float>(std::rand() & 0xFFFF) / 65536.0f *
            100.0f);
        std::srand(s);
        Conv::Update();
        CHECK(Conv::m_State == 0 && says.size() == 1 &&
              says[0].code == 0xEC);
        CHECK((pct <= 74) == !taskLog.empty());
        if (pct <= 74)
            CHECK(taskLog.size() == 11 &&
                  taskLog[0] == "new112" && taskLog[10] == "~event");
    }

    // State 1 no (positive, topic 1) -> state 2; then state 2
    // ped line after 3000 ms when not talking -> state 3.
    reset();
    Conv::m_State = 1;
    Conv::m_Topic = 1;
    Conv::m_bPositiveOpening = true;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer;
    g_no = true;
    Conv::Update();
    CHECK(Conv::m_State == 2 && says.size() == 1 &&
          says[0].code == 0x84);
    says.clear();
    stubTimer += 3000;
    Conv::Update();
    CHECK(Conv::m_State == 2 && says.empty());
    stubTimer += 1;
    g_talking = true;
    Conv::Update();
    CHECK(Conv::m_State == 2 && says.empty());
    g_talking = false;
    Conv::Update();
    CHECK(Conv::m_State == 3 && says.size() == 1 &&
          says[0].code == 0x85 && says[0].ped == ped());

    // State 1 no (negative, ped type 8): no attack roll.
    reset();
    at<int32>(ped(), 0x720) = 8;
    Conv::m_State = 1;
    Conv::m_Topic = 1;
    Conv::m_bPositiveOpening = false;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer;
    g_no = true;
    Conv::Update();
    CHECK(Conv::m_State == 3 && says[0].code == 0x88 &&
          taskLog.empty());

    // State 1 timeout: parting line only if ped still looking.
    reset();
    Conv::m_State = 1;
    Conv::m_bPositiveOpening = true;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer - 4001;
    g_lookingPed = true;
    Conv::Update();
    CHECK(Conv::m_State == 0 && cntRelease == 1 &&
          cntEnable == 1 && says.size() == 1 &&
          says[0].code == 0x38 && says[0].flag == 0);
    reset();
    Conv::m_State = 1;
    Conv::m_bPositiveOpening = true;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer - 4001;
    Conv::Update();
    CHECK(Conv::m_State == 0 && says.empty());

    // State 1/2 with null ped: cleanup without EnablePedSpeech.
    reset();
    Conv::m_State = 1;
    g_lookingPlayer = true;
    Conv::Update();
    CHECK(Conv::m_State == 0 && cntRelease == 1 &&
          cntEnable == 0 && aborts.size() == 1);

    // State 3: waits 2500 ms with a ped, ends after / without.
    reset();
    Conv::m_State = 3;
    Conv::m_pPed = reinterpret_cast<CPed*>(ped());
    Conv::m_StartTime = stubTimer;
    Conv::Update();
    CHECK(Conv::m_State == 3 && cntRelease == 0);
    stubTimer += 2501;
    Conv::Update();
    CHECK(Conv::m_State == 0 && cntRelease == 1);
    reset();
    Conv::m_State = 3;
    Conv::m_StartTime = stubTimer;
    Conv::Update();
    CHECK(Conv::m_State == 0 && cntRelease == 1);

    // State > 3: only the pLastVehicle refresh runs.
    reset();
    Conv::m_State = 9;
    g_vehicle = vehicleBuf.p();
    Conv::Update();
    CHECK(Conv::m_State == 9 && cntFindVehicle == 2 &&
          lastRefEntity == vehicleBuf.p() && says.empty());

    if (failures == 0)
        std::printf("test_ped_to_player_conversations OK\n");
    return failures ? 1 : 0;
}
