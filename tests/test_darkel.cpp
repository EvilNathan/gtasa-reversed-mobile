// Host tests for CDarkel (reversed, NOT verified on device).
// Externals stubbed here; stubs for symbols already reversed in
// other repo files are weak (attribute in front of the
// out-of-line definition), the rest are strong test doubles.
#include "../source/game/Control/Darkel.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

#define WEAK __attribute__((weak))

// ---- recording state ----
static int statIncCount[512];
static float statIncValue[512];
static int statDecCount[512];
static float statDecValue[512];
static int displayStatCount;
static int audioEventCount, audioEventLast;
static int wantedLevelCount, wantedLevelLast;
static int giveWeaponCount, giveWeaponLastType;
static uint32 giveWeaponLastAmmo;
static int setCurrentTypeCount, setCurrentTypeLast;
static int setCurrentSlotCount, setCurrentSlotLast;
static int makeChangesCount, makeChangesLast;
static int clearTargetCount;
static int removeAnimsCount, removeAnimsLast;
static float removeAnimsLastFloat;
static int removeModelCount, removeModelLast;
static int addRefCount, removeRefCount;
static int clearSkipCount, doWeaponStuffCount;
static bool coopGoingOn;
static int helpMessageCount;
static int bigMessageCount;
static GxtChar* bigMessageLast;
static uint32 bigMessageLastDuration;
static int fontPrintCount;
static float fontPrintLastX, fontPrintLastY;
static GxtChar* fontPrintLastText;
static int fontOrientationLast, fontStyleLast;
static float fontScaleLast, fontWrapxLast;
static int drawRectCount;
static float drawRectLast[4];
static uint8 drawRectLastAlpha[4];
static bool groupMember;
static int provocationCount, provocationLast;
static int dealerCount;
static int vehicleAppearance;
static bool lawEnforcement;
static void* playerPeds[2];
static void* playerVehicle;
static GxtChar page00Text[4] = {1, 2, 3, 0};
static GxtChar otherText[4] = {4, 5, 6, 0};

// ---- fake objects ----
alignas(16) static char pedBuf[0x1000];
alignas(16) static char playerPedBuf[2][0x1000];
alignas(16) static char playerDataBuf[0x100];
alignas(16) static char vehicleBuf[0x1000];
alignas(16) static char widgetBuf[0x100];

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(base) + off);
}

struct WeaponInfoFake {
    char pad0[0xC];
    int32 modelId;
    char pad10[0x4];
    int32 slot;
    char pad18[0x8];
    int16 ammo;
    char pad22[0x70 - 0x22];
};
static WeaponInfoFake weaponInfos[64];
struct ModelFake {
    char pad[0x22];
    int16 numRefs;
    char pad2[16];
};
static ModelFake models[1024];

// CRGBA stand-in matching Darkel.cpp's ABI (indirect pass/return).
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
    ~CRGBA() {}
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
struct CRectFake {
    float left, top, right, bottom;
};

// ---- external variables (weak = already reversed elsewhere) ----
WEAK uint32 ext_TimeInMilliseconds
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint32 ext_FrameCounter __asm__("_ZN6CTimer14m_FrameCounterE");
WEAK uint8 ext_GameState __asm__("_ZN10CGameLogic9GameStateE");
WEAK uint32 ext_TimeOfLastEvent
    __asm__("_ZN10CGameLogic15TimeOfLastEventE");
WEAK int32 ext_AllRandomPedsThisType
    __asm__("_ZN11CPopulation23m_AllRandomPedsThisTypeE");
WEAK char ext_Players[2 * 0x1D8] __asm__("_ZN6CWorld7PlayersE");
WEAK uint32 ext_PedsKilledOfThisType[32]
    __asm__("_ZN6CStats20PedsKilledOfThisTypeE");
WEAK void* ext_ModelInfoPtrs[1024]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
char ext_PedGroups[4 * 0x4A0] __asm__("_ZN10CPedGroups9ms_groupsE");
WEAK void* ext_Widgets[190]
    __asm__("_ZN15CTouchInterface10m_pWidgetsE");
WEAK uint8 ext_DrawingVitalStats
    __asm__("_ZN4CHud18bDrawingVitalStatsE");
char ext_AudioEngine[64] __asm__("AudioEngine");
char ext_TheText[64] __asm__("TheText");
char ext_HudColour[64] __asm__("HudColour");
char ext_RsGlobal[16] __asm__("RsGlobal");
char ext_gString[256] __asm__("gString");
GxtChar ext_gGxtString[256] __asm__("gGxtString");

// ---- external functions ----
#define STUB(weak, ret, name, mangled, args)                            \
    extern "C" weak ret name args __asm__(mangled);                     \
    extern "C" weak ret name args

STUB(WEAK, void*, stub_FindPlayerPed, "_Z13FindPlayerPedi",
     (int32 player)) {
    return playerPeds[player < 0 ? 0 : player];
}
STUB(WEAK, void*, stub_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
     (int32, bool)) {
    return playerVehicle;
}
STUB(WEAK, void, stub_AsciiToGxtChar, "_Z14AsciiToGxtCharPKcPt",
     (const char* src, GxtChar* dst)) {
    while (*src)
        *dst++ = static_cast<GxtChar>(*src++);
    *dst = 0;
}
STUB(WEAK, void, stub_ReportFrontendAudioEvent,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float, float)) {
    audioEventCount++;
    audioEventLast = event;
}
STUB(WEAK, void, stub_IncrementStat, "_ZN6CStats13IncrementStatEtf",
     (uint16 stat, float value)) {
    statIncCount[stat]++;
    statIncValue[stat] += value;
}
STUB(WEAK, void, stub_DecrementStat, "_ZN6CStats13DecrementStatEtf",
     (uint16 stat, float value)) {
    statDecCount[stat]++;
    statDecValue[stat] += value;
}
STUB(WEAK, void, stub_DisplayScriptStatUpdateMessage,
     "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf",
     (uint8, uint32, float)) {
    displayStatCount++;
}
STUB(WEAK, void, stub_SetWantedLevel,
     "_ZN10CPlayerPed14SetWantedLevelEi", (void*, int32 level)) {
    wantedLevelCount++;
    wantedLevelLast = level;
}
STUB(WEAK, void, stub_MakeChangesForNewWeapon,
     "_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType",
     (void*, int32 weapon)) {
    makeChangesCount++;
    makeChangesLast = weapon;
}
STUB(WEAK, void, stub_ClearWeaponTarget,
     "_ZN10CPlayerPed17ClearWeaponTargetEv", (void*)) {
    clearTargetCount++;
}
STUB(WEAK, void, stub_GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
     (void*, int32 weapon, uint32 ammo, bool)) {
    giveWeaponCount++;
    giveWeaponLastType = weapon;
    giveWeaponLastAmmo = ammo;
}
STUB(WEAK, void, stub_SetCurrentWeaponType,
     "_ZN4CPed16SetCurrentWeaponE11eWeaponType",
     (void*, int32 weapon)) {
    setCurrentTypeCount++;
    setCurrentTypeLast = weapon;
}
STUB(WEAK, void, stub_SetCurrentWeaponSlot,
     "_ZN4CPed16SetCurrentWeaponEi", (void*, int32 slot)) {
    setCurrentSlotCount++;
    setCurrentSlotLast = slot;
}
STUB(WEAK, void, stub_RemoveWeaponAnims,
     "_ZN4CPed17RemoveWeaponAnimsEif",
     (void*, int32 weapon, float value)) {
    removeAnimsCount++;
    removeAnimsLast = weapon;
    removeAnimsLastFloat = value;
}
STUB(WEAK, void, stub_RemoveWeaponModel,
     "_ZN4CPed17RemoveWeaponModelEi", (void*, int32 model)) {
    removeModelCount++;
    removeModelLast = model;
}
STUB(, WeaponInfoFake*, stub_GetWeaponInfo,
     "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
     (int32 weapon, int8)) {
    return &weaponInfos[weapon & 63];
}
STUB(WEAK, void, stub_ModelAddRef, "_ZN14CBaseModelInfo6AddRefEv",
     (void*)) {
    addRefCount++;
}
STUB(WEAK, void, stub_ModelRemoveRef,
     "_ZN14CBaseModelInfo9RemoveRefEv", (void*)) {
    removeRefCount++;
}
STUB(WEAK, void, stub_ClearSkip, "_ZN10CGameLogic9ClearSkipEb",
     (bool)) {
    clearSkipCount++;
}
STUB(WEAK, bool, stub_IsCoopGameGoingOn,
     "_ZN10CGameLogic17IsCoopGameGoingOnEv", ()) {
    return coopGoingOn;
}
STUB(WEAK, void, stub_DoWeaponStuff,
     "_ZN10CGameLogic33DoWeaponStuffAtStartOf2PlayerGameEb",
     (bool)) {
    doWeaponStuffCount++;
}
STUB(WEAK, void, stub_SetHelpMessage,
     "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
     (const char*, GxtChar*, bool, bool, bool, uint32)) {
    helpMessageCount++;
}
STUB(WEAK, void, stub_AddBigMessage,
     "_ZN9CMessages13AddBigMessageEPtjt",
     (GxtChar* msg, uint32 duration, uint16)) {
    bigMessageCount++;
    bigMessageLast = msg;
    bigMessageLastDuration = duration;
}
STUB(, GxtChar*, stub_TextGet, "_ZN5CText3GetEPKc",
     (void*, const char* key)) {
    return std::strcmp(key, "PAGE_00") == 0 ? page00Text : otherText;
}
STUB(, CRGBA, stub_HudColoursGetRGBA, "_ZN11CHudColours7GetRGBAEh",
     (void*, uint8)) {
    return CRGBA(10, 20, 30, 255);
}
STUB(WEAK, void, stub_FontSetBackground,
     "_ZN5CFont13SetBackgroundEhh", (uint8, uint8)) {}
STUB(WEAK, void, stub_FontSetProportional,
     "_ZN5CFont15SetProportionalEh", (uint8)) {}
STUB(WEAK, void, stub_FontSetFontStyle, "_ZN5CFont12SetFontStyleEh",
     (uint8 style)) {
    fontStyleLast = style;
}
STUB(WEAK, void, stub_FontSetRightJustifyWrap,
     "_ZN5CFont19SetRightJustifyWrapEf", (float)) {}
STUB(WEAK, void, stub_FontSetEdge, "_ZN5CFont7SetEdgeEa", (int8)) {}
STUB(WEAK, void, stub_FontSetWrapx, "_ZN5CFont8SetWrapxEf",
     (float wrap)) {
    fontWrapxLast = wrap;
}
STUB(WEAK, void, stub_FontSetDropColor,
     "_ZN5CFont12SetDropColorE5CRGBA", (CRGBA)) {}
STUB(WEAK, void, stub_FontSetColor, "_ZN5CFont8SetColorE5CRGBA",
     (CRGBA colour)) {
    CHECK(colour.r == 10 && colour.a == 255);
}
STUB(WEAK, void, stub_FontSetScale, "_ZN5CFont8SetScaleEf",
     (float scale)) {
    fontScaleLast = scale;
}
STUB(WEAK, void, stub_FontSetOrientation,
     "_ZN5CFont14SetOrientationEh", (uint8 orientation)) {
    fontOrientationLast = orientation;
}
STUB(WEAK, float, stub_FontGetHeight, "_ZN5CFont9GetHeightEb",
     (bool)) {
    return 10.0f;
}
STUB(WEAK, void, stub_FontPrintString,
     "_ZN5CFont11PrintStringEffPt", (float x, float y, GxtChar* str)) {
    fontPrintCount++;
    fontPrintLastX = x;
    fontPrintLastY = y;
    fontPrintLastText = str;
}
STUB(WEAK, void, stub_Sprite2dDrawRect,
     "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_",
     (const CRectFake& rect, const CRGBA& c1, const CRGBA& c2,
      const CRGBA& c3, const CRGBA& c4)) {
    drawRectCount++;
    drawRectLast[0] = rect.left;
    drawRectLast[1] = rect.top;
    drawRectLast[2] = rect.right;
    drawRectLast[3] = rect.bottom;
    drawRectLastAlpha[0] = c1.a;
    drawRectLastAlpha[1] = c2.a;
    drawRectLastAlpha[2] = c3.a;
    drawRectLastAlpha[3] = c4.a;
}
STUB(WEAK, bool, stub_PedGroupIsMember,
     "_ZNK19CPedGroupMembership8IsMemberEPK4CPed",
     (const void*, const void*)) {
    return groupMember;
}
STUB(WEAK, void, stub_AddKillToProvocation,
     "_ZN9CGangWars20AddKillToProvocationEi", (int32 pedType)) {
    provocationCount++;
    provocationLast = pedType;
}
STUB(WEAK, void, stub_PlayerKilledADealer,
     "_ZN9CPopCycle19PlayerKilledADealerEv", ()) {
    dealerCount++;
}
STUB(WEAK, int32, stub_GetVehicleAppearance,
     "_ZNK8CVehicle20GetVehicleAppearanceEv", (const void*)) {
    return vehicleAppearance;
}
STUB(WEAK, bool, stub_IsLawEnforcementVehicle,
     "_ZNK8CVehicle23IsLawEnforcementVehicleEv", (const void*)) {
    return lawEnforcement;
}

static void ResetAll() {
    std::memset(statIncCount, 0, sizeof(statIncCount));
    std::memset(statIncValue, 0, sizeof(statIncValue));
    std::memset(statDecCount, 0, sizeof(statDecCount));
    std::memset(statDecValue, 0, sizeof(statDecValue));
    displayStatCount = audioEventCount = wantedLevelCount = 0;
    giveWeaponCount = setCurrentTypeCount = setCurrentSlotCount = 0;
    makeChangesCount = clearTargetCount = removeAnimsCount = 0;
    removeModelCount = addRefCount = removeRefCount = 0;
    clearSkipCount = doWeaponStuffCount = helpMessageCount = 0;
    bigMessageCount = fontPrintCount = drawRectCount = 0;
    provocationCount = dealerCount = 0;
    coopGoingOn = groupMember = lawEnforcement = false;
    vehicleAppearance = 0;
    playerVehicle = nullptr;
    ext_TimeInMilliseconds = 100000;
    ext_FrameCounter = 0;
    ext_GameState = 0;
    ext_TimeOfLastEvent = 0;
    ext_AllRandomPedsThisType = 7;
    ext_DrawingVitalStats = 0;
    std::memset(ext_PedsKilledOfThisType, 0,
                sizeof(ext_PedsKilledOfThisType));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(playerPedBuf, 0, sizeof(playerPedBuf));
    std::memset(playerDataBuf, 0, sizeof(playerDataBuf));
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    std::memset(widgetBuf, 0, sizeof(widgetBuf));
    std::memset(ext_Players, 0, sizeof(ext_Players));
    playerPeds[0] = playerPedBuf[0];
    playerPeds[1] = playerPedBuf[1];
    At<void*>(playerPedBuf[0], 0x540) = playerDataBuf;
    At<void*>(ext_Players, 0) = playerPedBuf[0];
    At<void*>(ext_Players, 0x1D8) = playerPedBuf[1];
    At<int32>(ext_RsGlobal, 8) = 640;
    for (int i = 0; i < 190; i++)
        ext_Widgets[i] = nullptr;
    ext_Widgets[176] = widgetBuf;
    At<float>(widgetBuf, 0x2C) = 100.0f; // left
    At<float>(widgetBuf, 0x30) = 50.0f;  // top
    At<float>(widgetBuf, 0x34) = 200.0f; // right
    At<float>(widgetBuf, 0x38) = 80.0f;  // bottom
    for (int i = 0; i < 64; i++) {
        weaponInfos[i].modelId = 300 + i;
        weaponInfos[i].slot = i % 13;
        weaponInfos[i].ammo = 12;
    }
    for (int i = 0; i < 1024; i++) {
        models[i].numRefs = 2;
        ext_ModelInfoPtrs[i] = &models[i];
    }
    CDarkel::Status = 0;
    CDarkel::WeaponType = static_cast<eWeaponType>(0);
    CDarkel::ModelToKill = CDarkel::ModelToKill2 = -1;
    CDarkel::ModelToKill3 = CDarkel::ModelToKill4 = -1;
    CDarkel::KillsNeeded = 0;
    CDarkel::TimeLimit = 0;
    CDarkel::PreviousTime = 0;
    CDarkel::TimeOfFrenzyStart = 0;
    CDarkel::InterruptedWeaponTypeSelected =
        static_cast<eWeaponType>(0);
    CDarkel::InterruptedWeaponType = static_cast<eWeaponType>(0);
    CDarkel::AmmoInterruptedWeapon = 0;
    CDarkel::pStartMessage = nullptr;
    CDarkel::bStandardSoundAndMessages = false;
    CDarkel::bNeedHeadShot = false;
    CDarkel::bProperKillFrenzy = false;
    CDarkel::ResetModelsKilledByPlayer(0);
    CDarkel::ResetModelsKilledByPlayer(1);
}

static void SetPed(int32 model, int32 pedType) {
    At<int16>(pedBuf, 0x32) = static_cast<int16>(model);
    At<int32>(pedBuf, 0x720) = pedType;
}
static void SetWeaponSlot(void* ped, int32 slot, int32 type,
                          int32 ammoInClip, int32 ammoTotal) {
    char* w = static_cast<char*>(ped) + 0x730 + slot * 0x20;
    At<int32>(w, 0) = type;
    At<int32>(w, 8) = ammoInClip;
    At<int32>(w, 0xC) = ammoTotal;
}

int main() {
    // Init / status helpers
    ResetAll();
    CDarkel::Status = 4;
    CHECK(CDarkel::FrenzyOnGoing());
    CHECK(CDarkel::ReadStatus() == 4);
    CDarkel::Init();
    CHECK(CDarkel::Status == 0 && !CDarkel::FrenzyOnGoing());
    CDarkel::Status = 1;
    CHECK(CDarkel::FrenzyOnGoing());
    CDarkel::Status = 2;
    CHECK(!CDarkel::FrenzyOnGoing());

    // CalcFade
    CHECK(CDarkel::CalcFade(999, 1000, 3000) == 0);
    CHECK(CDarkel::CalcFade(3001, 1000, 3000) == 0);
    CHECK(CDarkel::CalcFade(1000, 1000, 3000) == 0);
    CHECK(CDarkel::CalcFade(1250, 1000, 3000) == 127); // 250*255/500
    CHECK(CDarkel::CalcFade(1500, 1000, 3000) == 255);
    CHECK(CDarkel::CalcFade(2500, 1000, 3000) == 255);
    CHECK(CDarkel::CalcFade(2750, 1000, 3000) == 127);
    CHECK(CDarkel::CalcFade(3000, 1000, 3000) == 0);

    // CheckDamagedWeaponType
    CHECK(!CDarkel::CheckDamagedWeaponType(-1, 57));
    CHECK(CDarkel::CheckDamagedWeaponType(0, 57));
    CHECK(CDarkel::CheckDamagedWeaponType(45, 57));
    CHECK(!CDarkel::CheckDamagedWeaponType(46, 57));
    CHECK(CDarkel::CheckDamagedWeaponType(51, 57));
    CHECK(CDarkel::CheckDamagedWeaponType(52, 57));
    CHECK(!CDarkel::CheckDamagedWeaponType(53, 57));
    CHECK(!CDarkel::CheckDamagedWeaponType(59, 57));
    CHECK(CDarkel::CheckDamagedWeaponType(15, 56));
    CHECK(!CDarkel::CheckDamagedWeaponType(16, 56));
    CHECK(!CDarkel::CheckDamagedWeaponType(22, 22));

    // RegisteredKills bookkeeping (400-model quirk)
    ResetAll();
    CDarkel::RegisteredKills[10][0] = 3;
    CDarkel::RegisteredKills[399][0] = 2;
    CDarkel::RegisteredKills[500][0] = 7;
    CDarkel::RegisteredKills[10][1] = 5;
    CHECK(CDarkel::QueryModelsKilledByPlayer(10, 0) == 3);
    CHECK(CDarkel::FindTotalPedsKilledByPlayer(0) == 5);
    CDarkel::ResetModelsKilledByPlayer(0);
    CHECK(CDarkel::QueryModelsKilledByPlayer(500, 0) == 0);
    CHECK(CDarkel::QueryModelsKilledByPlayer(10, 1) == 5);

    // ThisPed / ThisVehicle
    ResetAll();
    SetPed(100, 5);
    CHECK(!CDarkel::ThisPedShouldBeKilledForFrenzy(
        reinterpret_cast<const CPed*>(pedBuf)));
    CDarkel::Status = 1;
    CHECK(CDarkel::ThisPedShouldBeKilledForFrenzy(
        reinterpret_cast<const CPed*>(pedBuf)));
    CDarkel::ModelToKill = 200;
    CDarkel::ModelToKill3 = 100;
    CHECK(CDarkel::ThisPedShouldBeKilledForFrenzy(
        reinterpret_cast<const CPed*>(pedBuf)));
    CDarkel::ModelToKill3 = 300;
    CHECK(!CDarkel::ThisPedShouldBeKilledForFrenzy(
        reinterpret_cast<const CPed*>(pedBuf)));
    CDarkel::ModelToKill = -1;
    SetPed(100, 1); // pedType 0/1 never count
    CHECK(!CDarkel::ThisPedShouldBeKilledForFrenzy(
        reinterpret_cast<const CPed*>(pedBuf)));
    At<int16>(vehicleBuf, 0x32) = 400;
    At<int32>(vehicleBuf, 0x738) = 9;
    CDarkel::ModelToKill = -2;
    CHECK(CDarkel::ThisVehicleShouldBeKilledForFrenzy(
        reinterpret_cast<const CVehicle*>(vehicleBuf)));
    CDarkel::ModelToKill = -3;
    CHECK(CDarkel::ThisVehicleShouldBeKilledForFrenzy(
        reinterpret_cast<const CVehicle*>(vehicleBuf)));
    At<int32>(vehicleBuf, 0x738) = 1;
    CHECK(!CDarkel::ThisVehicleShouldBeKilledForFrenzy(
        reinterpret_cast<const CVehicle*>(vehicleBuf)));
    CDarkel::ModelToKill2 = 400;
    CHECK(CDarkel::ThisVehicleShouldBeKilledForFrenzy(
        reinterpret_cast<const CVehicle*>(vehicleBuf)));

    // Update: countdown beep + pass
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::TimeLimit = 60000;
    CDarkel::TimeOfFrenzyStart = 90000; // remaining 50000
    CDarkel::PreviousTime = 60;
    CDarkel::KillsNeeded = 3;
    CDarkel::Update();
    CHECK(CDarkel::Status == 1);
    CHECK(CDarkel::PreviousTime == 50);
    CHECK(audioEventCount == 0); // PreviousTime was > 11
    CDarkel::TimeOfFrenzyStart = 45000; // remaining 5000
    CDarkel::PreviousTime = 6;
    CDarkel::Update();
    CHECK(audioEventCount == 1 && audioEventLast == 33);
    CHECK(CDarkel::PreviousTime == 5);
    CDarkel::KillsNeeded = 0;
    CDarkel::bProperKillFrenzy = true;
    CDarkel::Update();
    CHECK(CDarkel::Status == 2);
    CHECK(statIncCount[168] == 1);
    CHECK(wantedLevelCount == 1 && wantedLevelLast == 0);
    CHECK(ext_AllRandomPedsThisType == -1);
    CHECK(CDarkel::TimeOfFrenzyStart == 100000);

    // Update: timeout, then pass-flip quirk
    ResetAll();
    CDarkel::Status = 4;
    CDarkel::TimeLimit = 1000;
    CDarkel::TimeOfFrenzyStart = 98000; // remaining -1000
    CDarkel::KillsNeeded = 2;
    CDarkel::Update();
    CHECK(CDarkel::Status == 3);
    CHECK(ext_GameState == 3 && ext_TimeOfLastEvent == 100000);
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::TimeLimit = 1000;
    CDarkel::TimeOfFrenzyStart = 98000;
    CDarkel::KillsNeeded = 0; // timeout then immediately passed
    CDarkel::Update();
    CHECK(CDarkel::Status == 2);
    CHECK(ext_GameState == 0); // not coop, no GameState write

    // Update: coop partner gone / negative TimeLimit
    ResetAll();
    CDarkel::Status = 4;
    CDarkel::TimeLimit = 60000;
    CDarkel::TimeOfFrenzyStart = 100000;
    CDarkel::KillsNeeded = 2;
    At<void*>(ext_Players, 0x1D8) = nullptr;
    CDarkel::Update();
    CHECK(CDarkel::Status == 3 && ext_GameState == 3);
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::TimeLimit = -1; // never times out
    CDarkel::TimeOfFrenzyStart = 0;
    CDarkel::KillsNeeded = 2;
    CDarkel::PreviousTime = 999;
    CDarkel::Update();
    CHECK(CDarkel::Status == 1);

    // RegisterKillByPlayer: frenzy kill + stats
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::WeaponType = static_cast<eWeaponType>(22);
    CDarkel::KillsNeeded = 2;
    SetPed(100, 9); // mask type: +0.75 respect, stat 239
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22), true, 0);
    CHECK(CDarkel::KillsNeeded == 1);
    CHECK(audioEventLast == 43);
    CHECK_F(statIncValue[68], 0.75f);
    CHECK(statIncCount[239] == 1);
    CHECK(statIncCount[205] == 1);
    CHECK(statIncCount[121] == 1 && statIncCount[130] == 1);
    CHECK(statIncCount[176] == 1);
    CHECK(CDarkel::RegisteredKills[100][0] == 1);
    CHECK(ext_PedsKilledOfThisType[9] == 1);
    CHECK(provocationCount == 1 && provocationLast == 9);
    // Wrong weapon: no frenzy progress, no 205
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(25), false, 0);
    CHECK(CDarkel::KillsNeeded == 1);
    CHECK(statIncCount[205] == 1);
    CHECK(CDarkel::RegisteredKills[100][0] == 2);
    // Explosion always counts; headshot gate
    CDarkel::bNeedHeadShot = true;
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(51), false, 0);
    CHECK(CDarkel::KillsNeeded == 1);
    CHECK(statIncCount[205] == 2);
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(51), true, 1);
    CHECK(CDarkel::KillsNeeded == 0);
    CHECK(CDarkel::RegisteredKills[100][1] == 1);
    CHECK(provocationCount == 3); // player 1 kill: no provocation

    // RegisterKillByPlayer: ped-type stat branches
    ResetAll();
    SetPed(100, 6); // +1.5 respect; stat 206 when frenzy matches
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22), false, 0);
    CHECK_F(statIncValue[68], 1.5f);
    ResetAll();
    SetPed(100, 8); // group member branch
    groupMember = true;
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22), false, 0);
    CHECK_F(statDecValue[68], 5.0f);
    CHECK(statIncCount[240] == 1 && statIncCount[163] == 1);
    CHECK(displayStatCount == 1);
    ResetAll();
    SetPed(100, 17); // dealer
    At<uint8>(pedBuf, 0x589) = 0x4; // bChrisCriminal -> type 20
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22), false, 0);
    CHECK(dealerCount == 1);
    CHECK(ext_PedsKilledOfThisType[20] == 1);
    // In vehicle: no provocation
    ResetAll();
    SetPed(100, 9);
    At<uint8>(playerPedBuf[0], 0x585) = 0x1; // bInVehicle
    CDarkel::RegisterKillByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22), false, 0);
    CHECK(provocationCount == 0);

    // RegisterKillNotByPlayer
    ResetAll();
    SetPed(100, 9);
    groupMember = true;
    CDarkel::RegisterKillNotByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22));
    CHECK_F(statDecValue[68], 2.0f);
    CHECK(statIncCount[163] == 1 && displayStatCount == 1);
    CHECK(statIncCount[120] == 1 && statIncCount[239] == 1);
    ResetAll();
    SetPed(100, 8);
    CDarkel::RegisterKillNotByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22));
    CHECK(statIncCount[240] == 1);
    ResetAll();
    SetPed(100, 3);
    CDarkel::RegisterKillNotByPlayer(
        reinterpret_cast<const CPed*>(pedBuf),
        static_cast<eWeaponType>(22));
    CHECK(statIncCount[120] == 1 && statIncCount[239] == 0);

    // RegisterCarBlownUpByPlayer
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::ModelToKill = -2;
    CDarkel::KillsNeeded = 1;
    At<int16>(vehicleBuf, 0x32) = 400;
    vehicleAppearance = 4;
    CDarkel::RegisterCarBlownUpByPlayer(
        reinterpret_cast<CVehicle*>(vehicleBuf), 0);
    CHECK(CDarkel::KillsNeeded == 0);
    CHECK(CDarkel::RegisteredKills[400][0] == 1);
    CHECK(statIncCount[123] == 1 && statIncCount[207] == 1);
    ResetAll();
    CDarkel::Status = 1;
    At<int16>(vehicleBuf, 0x32) = 432;
    vehicleAppearance = 1;
    lawEnforcement = true;
    CDarkel::RegisterCarBlownUpByPlayer(
        reinterpret_cast<CVehicle*>(vehicleBuf), 0);
    CHECK(statIncCount[122] == 1 && statIncCount[209] == 1);
    ResetAll();
    CDarkel::Status = 1;
    At<int16>(vehicleBuf, 0x32) = 401;
    vehicleAppearance = 5;
    lawEnforcement = true;
    CDarkel::RegisterCarBlownUpByPlayer(
        reinterpret_cast<CVehicle*>(vehicleBuf), 0);
    CHECK(statIncCount[124] == 1 && statIncCount[208] == 1);

    // StartFrenzy: proper frenzy, interrupted weapon capture
    ResetAll();
    weaponInfos[22].slot = 4;
    SetWeaponSlot(playerPedBuf[0], 4, 22, 5, 40);
    At<int8>(playerPedBuf[0], 0x8DC) = 4;
    CDarkel::StartFrenzy(static_cast<eWeaponType>(52), 60000, 10,
                         -1, page00Text, -1, -1, -1, true, false);
    CHECK(clearSkipCount == 1);
    CHECK(CDarkel::Status == 1);
    CHECK(CDarkel::WeaponType == 52); // original kept
    CHECK(CDarkel::KillsNeeded == 10);
    CHECK(CDarkel::bProperKillFrenzy);
    CHECK(CDarkel::pStartMessage == nullptr);
    CHECK(CDarkel::bStandardSoundAndMessages);
    CHECK(CDarkel::TimeLimit == 60000);
    CHECK(CDarkel::PreviousTime == 60);
    CHECK(CDarkel::InterruptedWeaponTypeSelected == 22);
    // giveWeapon 28 -> slot 28%13=2, empty
    CHECK(CDarkel::InterruptedWeaponType == 0);
    CHECK(giveWeaponCount == 2); // both players
    CHECK(giveWeaponLastType == 28 && giveWeaponLastAmmo == 30000);
    CHECK(setCurrentTypeLast == 28 && makeChangesLast == 28);
    CHECK(removeAnimsLast == 22);
    CHECK_F(removeAnimsLastFloat, -1000.0f);

    // StartFrenzy: coop + interrupted weapon with ammo + vehicle
    ResetAll();
    coopGoingOn = true;
    weaponInfos[28].slot = 4;
    SetWeaponSlot(playerPedBuf[0], 4, 22, 5, 40);
    At<int8>(playerPedBuf[0], 0x8DC) = 4;
    playerVehicle = vehicleBuf;
    At<int8>(playerDataBuf, 0x2C) = 4;
    CDarkel::StartFrenzy(static_cast<eWeaponType>(28), 30000, 5,
                         100, otherText, 101, 102, 103, false, true);
    CHECK(CDarkel::Status == 4 && doWeaponStuffCount == 1);
    CHECK(!CDarkel::bProperKillFrenzy);
    CHECK(CDarkel::pStartMessage == otherText);
    CHECK(CDarkel::bNeedHeadShot);
    CHECK(CDarkel::InterruptedWeaponType == 22);
    CHECK(CDarkel::AmmoInterruptedWeapon == 40);
    CHECK(addRefCount == 1);
    CHECK(setCurrentSlotLast == 4);
    // ammoInClip = min(ammoTotal 40, clip 12)
    CHECK(At<int32>(playerPedBuf[0], 0x730 + 4 * 0x20 + 8) == 12);
    CHECK(clearTargetCount == 1);

    // DealWithWeaponChangeAtEndOfFrenzy
    ResetAll();
    CDarkel::WeaponType = static_cast<eWeaponType>(28);
    weaponInfos[28].slot = 4;
    weaponInfos[22].slot = 4;
    CDarkel::InterruptedWeaponType = static_cast<eWeaponType>(22);
    CDarkel::InterruptedWeaponTypeSelected =
        static_cast<eWeaponType>(22);
    CDarkel::AmmoInterruptedWeapon = 40;
    SetWeaponSlot(playerPedBuf[0], 4, 28, 3, 9);
    CDarkel::DealWithWeaponChangeAtEndOfFrenzy();
    CHECK(removeRefCount == 2); // interrupted + frenzy model
    CHECK(removeModelLast == 328);
    CHECK(At<int32>(playerPedBuf[0], 0x730 + 4 * 0x20) == 0);
    CHECK(At<int32>(playerPedBuf[0], 0x730 + 4 * 0x20 + 0xC) == 0);
    CHECK(At<int8>(playerDataBuf, 0x2C) == 4);
    CHECK(giveWeaponLastType == 22 && giveWeaponLastAmmo == 40);
    // In vehicle: pistol slot empty -> chosen 0
    ResetAll();
    CDarkel::WeaponType = static_cast<eWeaponType>(57);
    playerVehicle = vehicleBuf;
    At<int8>(playerPedBuf[0], 0x8DC) = 0;
    SetWeaponSlot(playerPedBuf[0], 0, 0, 0, 0);
    CDarkel::DealWithWeaponChangeAtEndOfFrenzy();
    CHECK(At<int8>(playerDataBuf, 0x2C) == 0);
    CHECK(setCurrentSlotLast == 0);
    CHECK(makeChangesLast == 0);

    // ResetOnPlayerDeath / FailKillFrenzy
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::ResetOnPlayerDeath();
    CHECK(helpMessageCount == 1);
    CHECK(CDarkel::Status == 3);
    CHECK(CDarkel::TimeOfFrenzyStart == 100000);
    ResetAll();
    CDarkel::Status = 4;
    CDarkel::FailKillFrenzy();
    CHECK(ext_GameState == 3 && CDarkel::Status == 3);
    ResetAll();
    CDarkel::Status = 0;
    CDarkel::FailKillFrenzy();
    CHECK(helpMessageCount == 1 && CDarkel::Status == 0);

    // DrawMessages: passed message window
    ResetAll();
    CDarkel::Status = 2;
    CDarkel::bStandardSoundAndMessages = true;
    CDarkel::TimeOfFrenzyStart = 99000; // elapsed 1000
    CDarkel::DrawMessages();
    CHECK(bigMessageCount == 1 && bigMessageLast == otherText);
    CHECK(bigMessageLastDuration == 3000);
    CDarkel::TimeOfFrenzyStart = 90000; // elapsed 10000 > window
    CDarkel::DrawMessages();
    CHECK(bigMessageCount == 1);

    // DrawMessages: running box + start message + blink
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::bStandardSoundAndMessages = true;
    CDarkel::pStartMessage = otherText;
    CDarkel::TimeLimit = 60000;
    CDarkel::KillsNeeded = 7;
    CDarkel::TimeOfFrenzyStart = 95000; // elapsed 5000, remaining 55000
    CDarkel::DrawMessages();
    CHECK(bigMessageCount == 1);
    CHECK(drawRectCount == 2);
    CHECK(drawRectLastAlpha[0] == 128 && drawRectLastAlpha[3] == 255);
    // third = (|50-80|-2)/3 = 9.333; rect2 top = 80+2*third+1
    CHECK_F(drawRectLast[1], 80.0f + 2.0f * 28.0f / 3.0f + 1.0f);
    CHECK_F(drawRectLast[3], 80.0f + 28.0f / 3.0f + 1.0f);
    CHECK(fontStyleLast == 2);
    CHECK_F(fontWrapxLast, 640.0f);
    CHECK_F(fontScaleLast, 28.0f / 3.0f * 0.0325f);
    CHECK(fontPrintCount == 4);
    CHECK(std::strcmp(ext_gString, "7") == 0);
    // Blink: remaining <= 4000, even frame hides time text
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::TimeLimit = 60000;
    CDarkel::KillsNeeded = 7;
    CDarkel::TimeOfFrenzyStart = 43000; // remaining 3000
    ext_FrameCounter = 2;
    CDarkel::DrawMessages();
    CHECK(fontPrintCount == 3);
    ext_FrameCounter = 3;
    CDarkel::DrawMessages();
    CHECK(fontPrintCount == 7);
    // No widget / vital stats / no time limit: no box
    ResetAll();
    CDarkel::Status = 1;
    CDarkel::TimeLimit = 60000;
    ext_Widgets[176] = nullptr;
    CDarkel::DrawMessages();
    CHECK(drawRectCount == 0 && fontPrintCount == 0);

    if (failures == 0)
        std::printf("test_darkel: all checks passed\n");
    return failures ? 1 : 0;
}
