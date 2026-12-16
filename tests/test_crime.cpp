// Host tests for CCrime (source/game/Core/Crime.cpp).
// Recording fakes for the externals: already-reversed ones are
// stubbed weak, declared up front and defined out-of-line, so
// the real definitions win when linked into gtarev;
// not-yet-reversed ones (FindPlayerPed, IsPedPointerValid,
// which only have weak inert stubs in collision_stubs.cpp) are
// stubbed strong here and must be removed when those land. No
// libc/libm/std:: or global new/delete/vtable/typeinfo stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly (0x4C9E00/0x4CA068), not device
// behaviour.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

#include "game/Core/Crime.h"

#define WEAK __attribute__((weak))
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

struct State {
    char order[64];
    int orderLen;
    bool dontCareResult;
    int dontCareCalls;
    int32 dontCareType;
    bool validResult;
    int validCalls;
    void* validPed;
    int findPlayerCalls;
    int32 findPlayerArg;
    int32 presenceResult;
    int presenceCalls;
    void* presenceThis;
    CVector presencePos;
    float presenceRadius;
    uint8 germanResult;
    int germanCalls;
    int registerCalls;
    int immediateCalls;
    void* registerThis;
    eCrimeType registerType;
    CVector registerPos;
    unsigned long long registerId;
    bool registerDontCare;
    int wantedNoDropCalls;
    void* wantedNoDropThis;
    int32 wantedNoDropLevel;
    int playerNoDropCalls;
    void* playerNoDropThis;
    int32 playerNoDropLevel;
    int messageCalls;
    uint16* messageText;
    uint32 messageTime;
    uint16 messageStyle;
    const char* getKey;
    void* getThis;
} S;

void Log(char c) {
    if (S.orderLen < 63) {
        S.order[S.orderLen++] = c;
        S.order[S.orderLen] = '\0';
    }
}

// Fake objects: raw buffers with fields poked at the canonical
// offsets (Ped.h/Entity.h/PlayerInfo.h), never constructed.
alignas(16) uint8 g_committer[0x988];
alignas(16) uint8 g_victimPed[0x988];
alignas(16) uint8 g_victimEntity[0x60];
alignas(16) uint8 g_playerData[0xD8];
alignas(16) uint8 g_matrix[0x40];
CWanted g_wanted;
uint16 g_messageText[4];

template <typename T> T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

CPed* Committer() { return reinterpret_cast<CPed*>(g_committer); }
CPed* VictimPed() { return reinterpret_cast<CPed*>(g_victimPed); }
CEntity* VictimEntity() {
    return reinterpret_cast<CEntity*>(g_victimEntity);
}

void Reset() {
    std::memset(static_cast<void*>(&S), 0, sizeof(S));
    std::memset(g_committer, 0, sizeof(g_committer));
    std::memset(g_victimPed, 0, sizeof(g_victimPed));
    std::memset(g_victimEntity, 0, sizeof(g_victimEntity));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    std::memset(static_cast<void*>(&g_wanted), 0, sizeof(g_wanted));
    S.validResult = true;
    // Committer: player ped (type 0) at (1,2,3) via transform.
    Field<void*>(g_committer, 0x540) = g_playerData;
    Field<void*>(g_playerData, 0x0) = &g_wanted;
    Field<float>(g_committer, 0x8) = 1.0f;
    Field<float>(g_committer, 0xC) = 2.0f;
    Field<float>(g_committer, 0x10) = 3.0f;
    g_wanted.m_fMultiplier = 1.0f;
    g_wanted.m_WantedLevel = WANTED_CLEAN;
    // Victim ped (type byte 3 at +0x5A, ped type 4) and a
    // vehicle victim (type byte 2).
    Field<uint8>(g_victimPed, 0x5A) = 3;
    Field<int32>(g_victimPed, 0x720) = 4;
    Field<uint8>(g_victimEntity, 0x5A) = 2;
}

int32& Score(int index); // defined with the Players stub below

} // namespace

// --- Weak stubs for reversed externals (real ones win) -------
WEAK bool StubDontCare(int32 type)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi");
WEAK bool StubDontCare(int32 type) {
    Log('D');
    ++S.dontCareCalls;
    S.dontCareType = type;
    return S.dontCareResult;
}
WEAK int32 StubPresence(void* self, CVector pos, float radius)
    asm("_ZN7CWanted21WorkOutPolicePresenceE7CVectorf");
WEAK int32 StubPresence(void* self, CVector pos, float radius) {
    Log('P');
    ++S.presenceCalls;
    S.presenceThis = self;
    S.presencePos = pos;
    S.presenceRadius = radius;
    return S.presenceResult;
}
WEAK void StubRegister(void* self, eCrimeType type,
                       const CVector& pos, unsigned long long id,
                       bool dontCare)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");
WEAK void StubRegister(void* self, eCrimeType type,
                       const CVector& pos, unsigned long long id,
                       bool dontCare) {
    Log('R');
    ++S.registerCalls;
    S.registerThis = self;
    S.registerType = type;
    S.registerPos = pos;
    S.registerId = id;
    S.registerDontCare = dontCare;
}
WEAK void StubImmediate(void* self, eCrimeType type,
                        const CVector& pos, unsigned long long id,
                        bool dontCare)
    asm("_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7CVectoryb");
WEAK void StubImmediate(void* self, eCrimeType type,
                        const CVector& pos, unsigned long long id,
                        bool dontCare) {
    Log('I');
    ++S.immediateCalls;
    S.registerThis = self;
    S.registerType = type;
    S.registerPos = pos;
    S.registerId = id;
    S.registerDontCare = dontCare;
}
WEAK void StubWantedNoDrop(void* self, int32 level)
    asm("_ZN7CWanted20SetWantedLevelNoDropEi");
WEAK void StubWantedNoDrop(void* self, int32 level) {
    Log('W');
    ++S.wantedNoDropCalls;
    S.wantedNoDropThis = self;
    S.wantedNoDropLevel = level;
}
WEAK void StubPlayerNoDrop(void* self, int32 level)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
WEAK void StubPlayerNoDrop(void* self, int32 level) {
    Log('N');
    ++S.playerNoDropCalls;
    S.playerNoDropThis = self;
    S.playerNoDropLevel = level;
}
WEAK uint8 StubGerman() asm("_ZN13CLocalisation10GermanGameEv");
WEAK uint8 StubGerman() {
    Log('G');
    ++S.germanCalls;
    return S.germanResult;
}
WEAK uint16* StubTextGet(void* self, const char* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* StubTextGet(void* self, const char* key) {
    S.getThis = self;
    S.getKey = key;
    return g_messageText;
}
WEAK void StubBigMessage(uint16* text, uint32 time, uint16 style)
    asm("_ZN9CMessages13AddBigMessageEPtjt");
WEAK void StubBigMessage(uint16* text, uint32 time, uint16 style) {
    Log('M');
    ++S.messageCalls;
    S.messageText = text;
    S.messageTime = time;
    S.messageStyle = style;
}
WEAK alignas(16) uint8 StubTheText[0xAB0] asm("TheText");
WEAK alignas(16) uint8 StubPlayers[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
WEAK uint8 StubPlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");

namespace {
int32& Score(int index) {
    return Field<int32>(StubPlayers, index * 0x1D8 + 0xF0);
}
} // namespace

// --- Strong stubs: not yet reversed --------------------------
void* StubFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 player) {
    Log('F');
    ++S.findPlayerCalls;
    S.findPlayerArg = player;
    return g_committer;
}
bool StubIsPedValid(void* ped) asm("_Z17IsPedPointerValidP4CPed");
bool StubIsPedValid(void* ped) {
    Log('V');
    ++S.validCalls;
    S.validPed = ped;
    return S.validResult;
}

int main() {
    // FindImmediateDetectionRange: table + default.
    const float expected[24] = {14, 14, 14, 14, 14, 14, 14, 14,
                                14, 14, 14, 14, 60, 14, 14, 14,
                                60, 60, 14, 14, 30, 14, 14, 14};
    for (int i = 0; i < 24; ++i)
        CHECK(CCrime::FindImmediateDetectionRange(
                  static_cast<eCrimeType>(i)) == expected[i]);
    CHECK(CCrime::FindImmediateDetectionRange(
              static_cast<eCrimeType>(-1)) == 14.0f);
    CHECK(CCrime::FindImmediateDetectionRange(
              static_cast<eCrimeType>(100)) == 14.0f);

    // Null committer / non-player committer: nothing happens.
    Reset();
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), nullptr);
    CHECK(S.orderLen == 0);
    Field<int32>(g_committer, 0x720) = 2;
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.orderLen == 0);
    Field<int32>(g_committer, 0x720) = -1;
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.orderLen == 0);
    Field<int32>(g_committer, 0x720) = 1; // second player: allowed
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.registerCalls == 1);

    // CRIME_NONE with ped victim still consults PoliceDontCare.
    Reset();
    CCrime::ReportCrime(CRIME_NONE,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.dontCareCalls == 1 && S.dontCareType == 4);
    CHECK(S.registerCalls == 0 && S.findPlayerCalls == 0);

    // Queued path, vehicle victim: id is the victim pointer,
    // presence `this` is the player ped (quirk), radius 14.
    Reset();
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.dontCareCalls == 0);
    CHECK(S.presenceCalls == 1 && S.presenceThis == g_committer);
    CHECK(S.presenceRadius == 14.0f);
    CHECK(S.presencePos.x == 1.0f && S.presencePos.z == 3.0f);
    CHECK(S.registerCalls == 1 && S.immediateCalls == 0);
    CHECK(S.registerThis == &g_wanted);
    CHECK(S.registerType == CRIME_STEAL_CAR);
    CHECK(S.registerPos.x == 1.0f && S.registerPos.y == 2.0f);
    CHECK(S.registerId == reinterpret_cast<unsigned long long>(
                              VictimEntity()));
    CHECK(!S.registerDontCare);
    CHECK(S.findPlayerCalls == 2 && S.findPlayerArg == -1);
    CHECK(S.wantedNoDropCalls == 0 && S.playerNoDropCalls == 0);

    // Ped victim: dontCare propagated.
    Reset();
    S.dontCareResult = true;
    CCrime::ReportCrime(CRIME_SHOOT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.registerCalls == 1 && S.registerDontCare);
    CHECK(S.registerId ==
          reinterpret_cast<unsigned long long>(VictimPed()));

    // Null victim: id 0, no dontCare consult.
    Reset();
    CCrime::ReportCrime(CRIME_CAUSE_EXPLOSION, nullptr, Committer());
    CHECK(S.dontCareCalls == 0 && S.registerCalls == 1);
    CHECK(S.registerId == 0);
    CHECK(S.presenceRadius == 60.0f);

    // Matrix position wins over transform position.
    Reset();
    Field<void*>(g_committer, 0x18) = g_matrix;
    Field<float>(g_matrix, 0x30) = 7.0f;
    Field<float>(g_matrix, 0x34) = 8.0f;
    Field<float>(g_matrix, 0x38) = 9.0f;
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.registerPos.x == 7.0f && S.registerPos.y == 8.0f &&
          S.registerPos.z == 9.0f);

    // Immediate path: presence > 0, CWanted bump, no player
    // bump for a non-serious type.
    Reset();
    S.presenceResult = 2;
    CCrime::ReportCrime(CRIME_DESTROY_HELI, VictimEntity(),
                        Committer());
    CHECK(S.presenceRadius == 60.0f);
    CHECK(S.immediateCalls == 1 && S.registerCalls == 0);
    CHECK(S.wantedNoDropCalls == 1 &&
          S.wantedNoDropThis == &g_wanted &&
          S.wantedNoDropLevel == 1);
    CHECK(S.playerNoDropCalls == 0);
    CHECK(S.findPlayerCalls == 3);
    CHECK(std::strcmp(S.order, "FPFIFW") == 0);

    // German version: mask types go immediate, others queued
    // without even asking GermanGame.
    Reset();
    S.germanResult = 1;
    CCrime::ReportCrime(CRIME_SHOOT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.germanCalls == 1 && S.immediateCalls == 1);
    Reset();
    S.germanResult = 0;
    CCrime::ReportCrime(CRIME_COP_SET_ON_FIRE,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.germanCalls == 1 && S.registerCalls == 1);
    Reset();
    S.germanResult = 1;
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.germanCalls == 0 && S.registerCalls == 1);
    Reset();
    S.germanResult = 1;
    CCrime::ReportCrime(CRIME_DESTROY_VEHICLE, VictimEntity(),
                        Committer());
    CHECK(S.germanCalls == 0 && S.registerCalls == 1);
    CHECK(S.presenceRadius == 30.0f);

    // Negative multiplier suppresses registration, not the
    // serious-crime bump; NaN suppresses nothing.
    Reset();
    g_wanted.m_fMultiplier = -1.0f;
    CCrime::ReportCrime(CRIME_HIT_COP,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.presenceCalls == 0 && S.registerCalls == 0 &&
          S.immediateCalls == 0);
    CHECK(S.playerNoDropCalls == 1 && S.playerNoDropLevel == 1 &&
          S.playerNoDropThis == g_committer);
    Reset();
    g_wanted.m_fMultiplier = -0.5f;
    CCrime::ReportCrime(CRIME_SHOOT_COP,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.playerNoDropCalls == 1 && S.playerNoDropLevel == 2);
    Reset();
    g_wanted.m_fMultiplier = -1.0f;
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.registerCalls == 0 && S.playerNoDropCalls == 0);
    Reset();
    g_wanted.m_fMultiplier =
        std::numeric_limits<float>::quiet_NaN();
    CCrime::ReportCrime(CRIME_STEAL_CAR, VictimEntity(), Committer());
    CHECK(S.registerCalls == 1);

    // Serious crimes queued: player bump after registration.
    Reset();
    CCrime::ReportCrime(CRIME_STAB_COP,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.registerCalls == 1 && S.playerNoDropCalls == 1 &&
          S.playerNoDropLevel == 2);
    CHECK(std::strcmp(S.order, "DFPFRFN") == 0);
    // Serious + immediate: CWanted bump then player bump.
    Reset();
    S.presenceResult = 1;
    CCrime::ReportCrime(CRIME_SHOOT_COP,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.immediateCalls == 1 && S.wantedNoDropCalls == 1 &&
          S.playerNoDropCalls == 1 && S.playerNoDropLevel == 2);
    CHECK(std::strcmp(S.order, "DFPFIFWFN") == 0);

    // GOODBOY: hitting a chased ped at wanted level 0.
    Reset();
    StubPlayerInFocus = 1;
    Score(0) = 100;
    Score(1) = 200;
    Field<uint8>(g_victimPed, 0x586) = 0x80; // bBeingChasedByPolice
    Field<int32>(g_victimPed, 0x54C) = 1;    // PED_IDLE
    CCrime::ReportCrime(CRIME_HIT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.validCalls == 1 && S.validPed == g_victimPed);
    CHECK(S.messageCalls == 1 && S.messageText == g_messageText);
    CHECK(S.messageTime == 5000 && S.messageStyle == 0);
    CHECK(S.getKey && std::strcmp(S.getKey, "GOODBOY") == 0);
    CHECK(S.getThis == StubTheText);
    CHECK(Score(0) == 100 && Score(1) == 250);
    CHECK(S.registerCalls == 0 && S.findPlayerCalls == 0);
    StubPlayerInFocus = 0;
    Score(0) = Score(1) = 0;

    // Dying/dead chased victim: no bonus, still no crime.
    for (int32 state : {54, 55}) {
        Reset();
        Field<uint8>(g_victimPed, 0x586) = 0x80;
        Field<int32>(g_victimPed, 0x54C) = state;
        CCrime::ReportCrime(CRIME_HIT_PED,
                            reinterpret_cast<CEntity*>(VictimPed()),
                            Committer());
        CHECK(S.messageCalls == 0 && S.registerCalls == 0 &&
              S.findPlayerCalls == 0);
    }
    // State 56 (die by stealth) is not covered: bonus paid.
    Reset();
    Field<uint8>(g_victimPed, 0x586) = 0x80;
    Field<int32>(g_victimPed, 0x54C) = 56;
    CCrime::ReportCrime(CRIME_HIT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.messageCalls == 1);
    Score(0) = 0;

    // Wanted level nonzero / not chased / invalid pointer:
    // falls through to normal registration.
    Reset();
    g_wanted.m_WantedLevel = WANTED_LEVEL1;
    Field<uint8>(g_victimPed, 0x586) = 0x80;
    CCrime::ReportCrime(CRIME_HIT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.messageCalls == 0 && S.registerCalls == 1);
    Reset();
    CCrime::ReportCrime(CRIME_HIT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.validCalls == 1 && S.registerCalls == 1);
    Reset();
    S.validResult = false;
    Field<uint8>(g_victimPed, 0x586) = 0x80;
    CCrime::ReportCrime(CRIME_HIT_PED,
                        reinterpret_cast<CEntity*>(VictimPed()),
                        Committer());
    CHECK(S.messageCalls == 0 && S.registerCalls == 1);

    // HIT_PED on a non-ped victim: no validity check.
    Reset();
    CCrime::ReportCrime(CRIME_HIT_PED, VictimEntity(), Committer());
    CHECK(S.validCalls == 0 && S.registerCalls == 1);

    if (failures == 0)
        std::printf("test_crime: all checks passed\n");
    return failures ? 1 : 0;
}
