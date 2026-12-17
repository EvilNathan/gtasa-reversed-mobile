// CDarkel reimplementation from the arm64 disassembly of the
// locked target build (0x3C85E8..0x3C9D1C). Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks are kept and noted inline.
//
// Externals are asm-labelled declarations carrying the original
// mangled name (same practice as Weapons/Weapon.cpp), so
// placeholder classes in other repo headers cannot collide.
// CPed/CVehicle/CWidget fields are reached by raw offset
// (offsets copied from Peds/Ped.h, Vehicles/Vehicle.h,
// HUD/Widget.h, TERAMATI there).

#include "Darkel.h"

#include <cmath>
#include <cstdio>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- layout stand-ins (only fields CDarkel touches) ----

// CWeaponInfo (DWARF WeaponInfo.h:220, size 0x70; same stand-in
// as Weapons/Weapon.cpp, dedupe when CWeaponInfo is reversed).
struct CWeaponInfoLayout {
    char pad0[0xC];
    int32 m_modelId;     // 0x0C
    char pad10[0x4];
    int32 m_nWeaponSlot; // 0x14
    char pad18[0x8];
    int16 m_nAmmo;       // 0x20 (clip size)
    char pad22[0x70 - 0x22];
};
VALIDATE_SIZE(CWeaponInfoLayout, 0x70);
VALIDATE_OFFSET(CWeaponInfoLayout, m_modelId, 0xC);
VALIDATE_OFFSET(CWeaponInfoLayout, m_nWeaponSlot, 0x14);
VALIDATE_OFFSET(CWeaponInfoLayout, m_nAmmo, 0x20);

// CRGBA (size 0x4). The user-provided destructor makes it
// non-trivially-copyable, matching the original ABI: passed and
// returned indirectly (sret x8 / pointer), TERAMATI in
// DrawMessages. Ctor is the external original symbol.
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
    ~CRGBA() {}
};
VALIDATE_SIZE(CRGBA, 0x4);

// CRect (Renderer/Sprite2d.h layout, size 0x10).
struct CRect {
    float left, top, right, bottom;
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, bottom, 0xC);

namespace {

// Raw field access by byte offset.
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<std::uintptr_t>(base) + offset);
}

// CPed offsets (Peds/Ped.h).
constexpr std::size_t kPedModelIndex = 0x32;    // int16 (CEntity)
constexpr std::size_t kPedPlayerData = 0x540;   // CPlayerPedData*
constexpr std::size_t kPedFlags = 0x584;        // CPedFlags
constexpr std::size_t kPedType = 0x720;         // int32
constexpr std::size_t kPedWeapons = 0x730;      // CWeapon[13], 0x20 each
constexpr std::size_t kPedCurrentWeapon = 0x8DC; // int8 slot
// CPlayerPedData offsets.
constexpr std::size_t kChosenWeapon = 0x2C;     // int8
constexpr std::size_t kPlayerGroup = 0x4C;      // int32
// CWeapon slot fields.
constexpr std::size_t kWeaponType = 0x0;        // eWeaponType
constexpr std::size_t kWeaponState = 0x4;
constexpr std::size_t kWeaponAmmoInClip = 0x8;
constexpr std::size_t kWeaponAmmoTotal = 0xC;
// CVehicle offsets (Vehicles/Vehicle.h).
constexpr std::size_t kVehicleType = 0x738;     // int32
// CBaseModelInfo m_numRefs (ModelInfo/BaseModelInfo.h).
constexpr std::size_t kModelNumRefs = 0x22;     // int16

void* WeaponSlot(void* ped, int32 slot) {
    return reinterpret_cast<char*>(ped) + kPedWeapons +
           static_cast<std::size_t>(slot) * 0x20;
}

} // namespace

// ---- external variables ----
EXTV(uint32, ext_TimeInMilliseconds,
     "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(uint32, ext_FrameCounter, "_ZN6CTimer14m_FrameCounterE");
EXTV(uint8, ext_GameState, "_ZN10CGameLogic9GameStateE");
EXTV(uint32, ext_TimeOfLastEvent,
     "_ZN10CGameLogic15TimeOfLastEventE");
EXTV(int32, ext_AllRandomPedsThisType,
     "_ZN11CPopulation23m_AllRandomPedsThisTypeE");
EXTV(char, ext_Players[], "_ZN6CWorld7PlayersE"); // CPlayerInfo[2], 0x1D8
EXTV(uint32, ext_PedsKilledOfThisType[],
     "_ZN6CStats20PedsKilledOfThisTypeE");
EXTV(void*, ext_ModelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(char, ext_PedGroups[], "_ZN10CPedGroups9ms_groupsE"); // stride 0x4A0
EXTV(void*, ext_Widgets[], "_ZN15CTouchInterface10m_pWidgetsE");
EXTV(uint8, ext_DrawingVitalStats, "_ZN4CHud18bDrawingVitalStatsE");
EXTV(char, ext_AudioEngine[], "AudioEngine");
EXTV(char, ext_TheText[], "TheText");
EXTV(char, ext_HudColour[], "HudColour");
EXTV(char, ext_RsGlobal[], "RsGlobal"); // int32 width at +8
EXTV(char, ext_gString[], "gString");
EXTV(GxtChar, ext_gGxtString[], "gGxtString");

// ---- external functions ----
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(void*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool));
EXT(void, ext_AsciiToGxtChar, "_Z14AsciiToGxtCharPKcPt",
    (const char*, GxtChar*));
EXT(void, ext_ReportFrontendAudioEvent,
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (void*, int32, float, float));
EXT(void, ext_IncrementStat, "_ZN6CStats13IncrementStatEtf",
    (uint16, float));
EXT(void, ext_DecrementStat, "_ZN6CStats13DecrementStatEtf",
    (uint16, float));
EXT(void, ext_DisplayScriptStatUpdateMessage,
    "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf",
    (uint8, uint32, float));
EXT(void, ext_SetWantedLevel, "_ZN10CPlayerPed14SetWantedLevelEi",
    (void*, int32));
EXT(void, ext_MakeChangesForNewWeapon,
    "_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType",
    (void*, eWeaponType));
EXT(void, ext_ClearWeaponTarget,
    "_ZN10CPlayerPed17ClearWeaponTargetEv", (void*));
EXT(void, ext_GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
    (void*, eWeaponType, uint32, bool));
EXT(void, ext_SetCurrentWeaponType,
    "_ZN4CPed16SetCurrentWeaponE11eWeaponType", (void*, eWeaponType));
EXT(void, ext_SetCurrentWeaponSlot, "_ZN4CPed16SetCurrentWeaponEi",
    (void*, int32));
EXT(void, ext_RemoveWeaponAnims, "_ZN4CPed17RemoveWeaponAnimsEif",
    (void*, int32, float));
EXT(void, ext_RemoveWeaponModel, "_ZN4CPed17RemoveWeaponModelEi",
    (void*, int32));
EXT(CWeaponInfoLayout*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8));
EXT(void, ext_ModelAddRef, "_ZN14CBaseModelInfo6AddRefEv", (void*));
EXT(void, ext_ModelRemoveRef, "_ZN14CBaseModelInfo9RemoveRefEv",
    (void*));
EXT(void, ext_ClearSkip, "_ZN10CGameLogic9ClearSkipEb", (bool));
EXT(bool, ext_IsCoopGameGoingOn,
    "_ZN10CGameLogic17IsCoopGameGoingOnEv", ());
EXT(void, ext_DoWeaponStuffAtStartOf2PlayerGame,
    "_ZN10CGameLogic33DoWeaponStuffAtStartOf2PlayerGameEb", (bool));
EXT(void, ext_SetHelpMessage,
    "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
    (const char*, GxtChar*, bool, bool, bool, uint32));
EXT(void, ext_AddBigMessage, "_ZN9CMessages13AddBigMessageEPtjt",
    (GxtChar*, uint32, uint16));
EXT(GxtChar*, ext_TextGet, "_ZN5CText3GetEPKc", (void*, const char*));
EXT(CRGBA, ext_HudColoursGetRGBA, "_ZN11CHudColours7GetRGBAEh",
    (void*, uint8));
EXT(void, ext_FontSetBackground, "_ZN5CFont13SetBackgroundEhh",
    (uint8, uint8));
EXT(void, ext_FontSetProportional, "_ZN5CFont15SetProportionalEh",
    (uint8));
EXT(void, ext_FontSetFontStyle, "_ZN5CFont12SetFontStyleEh", (uint8));
EXT(void, ext_FontSetRightJustifyWrap,
    "_ZN5CFont19SetRightJustifyWrapEf", (float));
EXT(void, ext_FontSetEdge, "_ZN5CFont7SetEdgeEa", (int8));
EXT(void, ext_FontSetWrapx, "_ZN5CFont8SetWrapxEf", (float));
EXT(void, ext_FontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
    (CRGBA));
EXT(void, ext_FontSetColor, "_ZN5CFont8SetColorE5CRGBA", (CRGBA));
EXT(void, ext_FontSetScale, "_ZN5CFont8SetScaleEf", (float));
EXT(void, ext_FontSetOrientation, "_ZN5CFont14SetOrientationEh",
    (uint8));
EXT(float, ext_FontGetHeight, "_ZN5CFont9GetHeightEb", (bool));
EXT(void, ext_FontPrintString, "_ZN5CFont11PrintStringEffPt",
    (float, float, GxtChar*));
EXT(void, ext_Sprite2dDrawRect,
    "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_",
    (const CRect&, const CRGBA&, const CRGBA&, const CRGBA&,
     const CRGBA&));
EXT(bool, ext_PedGroupIsMember,
    "_ZNK19CPedGroupMembership8IsMemberEPK4CPed",
    (const void*, const void*));
EXT(void, ext_AddKillToProvocation,
    "_ZN9CGangWars20AddKillToProvocationEi", (int32));
EXT(void, ext_PlayerKilledADealer,
    "_ZN9CPopCycle19PlayerKilledADealerEv", ());
EXT(int32, ext_GetVehicleAppearance,
    "_ZNK8CVehicle20GetVehicleAppearanceEv", (const void*));
EXT(bool, ext_IsLawEnforcementVehicle,
    "_ZNK8CVehicle23IsLawEnforcementVehicleEv", (const void*));

// ---- statics (addresses in Darkel.h) ----
uint16 CDarkel::Status;
eWeaponType CDarkel::WeaponType;
int32 CDarkel::ModelToKill;
int32 CDarkel::ModelToKill2;
int32 CDarkel::ModelToKill3;
int32 CDarkel::ModelToKill4;
int32 CDarkel::KillsNeeded;
int32 CDarkel::TimeLimit;
int32 CDarkel::PreviousTime;
uint32 CDarkel::TimeOfFrenzyStart;
eWeaponType CDarkel::InterruptedWeaponTypeSelected;
eWeaponType CDarkel::InterruptedWeaponType;
int32 CDarkel::AmmoInterruptedWeapon;
GxtChar* CDarkel::pStartMessage;
int16 CDarkel::RegisteredKills[800][2];
bool CDarkel::bStandardSoundAndMessages;
bool CDarkel::bNeedHeadShot;
bool CDarkel::bProperKillFrenzy;

void CDarkel::Init() { // 0x3C85E8
    Status = 0;
}

void CDarkel::Update() { // 0x3C85F8
    if (Status != 4 && Status != 1)
        return;
    const uint32 now = ext_TimeInMilliseconds;
    const int32 remaining =
        static_cast<int32>(TimeOfFrenzyStart - now) + TimeLimit;

    // Timed out, or coop partner ped gone. A negative TimeLimit
    // never times out (quirk kept).
    void* player2Ped = At<void*>(ext_Players, 0x1D8);
    if ((TimeLimit >= 0 && remaining < 1) ||
        (Status == 4 && !player2Ped)) {
        if (Status == 4) {
            ext_GameState = 3;
            ext_TimeOfLastEvent = now;
        }
        Status = 3;
        ext_AllRandomPedsThisType = -1;
        TimeOfFrenzyStart = now;
        DealWithWeaponChangeAtEndOfFrenzy();
    } else {
        // Countdown beep once per second, only in the last
        // seconds (PreviousTime <= 11 gate, quirk kept).
        const int32 seconds = remaining / 1000;
        if (seconds != PreviousTime) {
            if (PreviousTime <= 11)
                ext_ReportFrontendAudioEvent(ext_AudioEngine, 33,
                                             0.0f, 1.0f);
            PreviousTime = seconds;
        }
    }

    if (KillsNeeded > 0)
        return;
    // Passed. Runs even right after the timeout branch above
    // when KillsNeeded <= 0, flipping Status 3 -> 2 (quirk
    // kept); GameState is only set when Status is still 4.
    if (Status == 4) {
        ext_GameState = 4;
        ext_TimeOfLastEvent = ext_TimeInMilliseconds;
    }
    Status = 2;
    ext_AllRandomPedsThisType = -1;
    if (bProperKillFrenzy)
        ext_IncrementStat(168, 1.0f);
    TimeOfFrenzyStart = ext_TimeInMilliseconds;
    ext_SetWantedLevel(ext_FindPlayerPed(-1), 0);
    DealWithWeaponChangeAtEndOfFrenzy();
}

void CDarkel::DealWithWeaponChangeAtEndOfFrenzy() { // 0x3C87C4
    // UZI drive-by (52) maps back to micro-UZI (28).
    const eWeaponType weapon = WeaponType == 52
                                   ? static_cast<eWeaponType>(28)
                                   : WeaponType;
    if (InterruptedWeaponType != 0 && weapon <= 46)
        ext_ModelRemoveRef(ext_ModelInfoPtrs[ext_GetWeaponInfo(
                                               InterruptedWeaponType, 1)
                                               ->m_modelId]);

    if (weapon <= 46) {
        // Slot read as uint8 here (quirk: full int32 below).
        const uint8 slot = static_cast<uint8>(
            ext_GetWeaponInfo(weapon, 1)->m_nWeaponSlot);
        void* ped = ext_FindPlayerPed(-1);
        void* slotWeapon = WeaponSlot(ext_FindPlayerPed(-1), slot);
        ext_RemoveWeaponModel(
            ped, ext_GetWeaponInfo(At<eWeaponType>(slotWeapon,
                                                  kWeaponType),
                                   1)
                     ->m_modelId);
        At<int32>(WeaponSlot(ext_FindPlayerPed(-1), slot),
                  kWeaponType) = 0;
        At<int32>(WeaponSlot(ext_FindPlayerPed(-1), slot),
                  kWeaponAmmoTotal) = 0;
        At<int32>(WeaponSlot(ext_FindPlayerPed(-1), slot),
                  kWeaponAmmoInClip) = 0;
        At<int32>(WeaponSlot(ext_FindPlayerPed(-1), slot),
                  kWeaponState) = 0;
        ext_RemoveWeaponAnims(ext_FindPlayerPed(-1), weapon,
                              -1000.0f);
        void* model = ext_ModelInfoPtrs[ext_GetWeaponInfo(weapon, 1)
                                            ->m_modelId];
        if (At<int16>(model, kModelNumRefs) >= 1)
            ext_ModelRemoveRef(ext_ModelInfoPtrs[ext_GetWeaponInfo(
                                                     weapon, 1)
                                                     ->m_modelId]);
        // Restore the interrupted weapon.
        const int32 chosen = ext_GetWeaponInfo(
                                 InterruptedWeaponTypeSelected, 1)
                                 ->m_nWeaponSlot;
        At<int8>(At<void*>(ext_FindPlayerPed(-1), kPedPlayerData),
                 kChosenWeapon) = static_cast<int8>(chosen);
        ext_GiveWeapon(ext_FindPlayerPed(-1), InterruptedWeaponType,
                       static_cast<uint32>(AmmoInterruptedWeapon),
                       true);
    }

    if (!ext_FindPlayerVehicle(-1, false))
        return;
    void* ped = ext_FindPlayerPed(-1);
    const int8 currentSlot =
        At<int8>(ext_FindPlayerPed(-1), kPedCurrentWeapon);
    ext_RemoveWeaponModel(
        ped,
        ext_GetWeaponInfo(
            At<eWeaponType>(WeaponSlot(ext_FindPlayerPed(-1),
                                       currentSlot),
                            kWeaponType),
            1)
            ->m_modelId);
    // Pistol slot (4) occupied -> choose it, else slot 0.
    const int32 pistolType =
        At<int32>(ext_FindPlayerPed(-1), kPedWeapons + 4 * 0x20);
    At<int8>(At<void*>(ext_FindPlayerPed(-1), kPedPlayerData),
             kChosenWeapon) = pistolType ? 4 : 0;
    ext_SetCurrentWeaponSlot(
        ext_FindPlayerPed(-1),
        At<int8>(At<void*>(ext_FindPlayerPed(-1), kPedPlayerData),
                 kChosenWeapon));
    ped = ext_FindPlayerPed(-1);
    const int8 newSlot =
        At<int8>(ext_FindPlayerPed(-1), kPedCurrentWeapon);
    ext_MakeChangesForNewWeapon(
        ped, At<eWeaponType>(WeaponSlot(ext_FindPlayerPed(-1),
                                        newSlot),
                             kWeaponType));
}

void CDarkel::DrawMessages() { // 0x3C8A24
    if (Status == 2) {
        if (!bStandardSoundAndMessages)
            return;
        const uint32 elapsed =
            ext_TimeInMilliseconds - TimeOfFrenzyStart;
        if ((elapsed >> 3) > 624)
            return;
        ext_AddBigMessage(ext_TextGet(ext_TheText, "KILLPA"), 3000,
                          0);
        return;
    }
    if (Status != 4 && Status != 1)
        return;

    const uint32 elapsed = ext_TimeInMilliseconds - TimeOfFrenzyStart;
    // Start message window (shifted compares kept as-is).
    const bool showStart =
        bStandardSoundAndMessages
            ? (elapsed >= 3000 && (elapsed >> 3) <= 1374)
            : ((elapsed >> 6) <= 124);
    if (showStart && pStartMessage)
        ext_AddBigMessage(pStartMessage, 3000, 0);

    // WIDGET_MISSION_TIMERS (176) rect drives the timer/kills box.
    void* widget = ext_Widgets[176];
    if (!widget || ext_DrawingVitalStats || TimeLimit < 1)
        return;
    const float left = At<float>(widget, 0x2C);
    const float top = At<float>(widget, 0x30);
    const float right = At<float>(widget, 0x34);
    const float bottom = At<float>(widget, 0x38);
    const float third = (std::fabs(top - bottom) - 2.0f) / 3.0f;

    ext_Sprite2dDrawRect(
        CRect{left, bottom + third, right, bottom},
        CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128),
        CRGBA(0, 0, 0, 255), CRGBA(0, 0, 0, 255));
    ext_Sprite2dDrawRect(
        CRect{left, bottom + third * 2.0f + 1.0f, right,
              bottom + third + 1.0f},
        CRGBA(0, 0, 0, 128), CRGBA(0, 0, 0, 128),
        CRGBA(0, 0, 0, 255), CRGBA(0, 0, 0, 255));

    ext_FontSetBackground(0, 0);
    ext_FontSetProportional(1);
    ext_FontSetFontStyle(2);
    ext_FontSetRightJustifyWrap(0.0f);
    ext_FontSetEdge(0);
    ext_FontSetWrapx(static_cast<float>(At<int32>(ext_RsGlobal, 8)));
    ext_FontSetDropColor(CRGBA(0, 0, 0, 255));
    ext_FontSetColor(ext_HudColoursGetRGBA(ext_HudColour, 5));
    ext_FontSetScale(third * 0.0325f);

    const float inset = std::fabs(right - left) * 0.03f;
    const float x = left + inset;
    const float xRight = right - inset;
    const float y1 = bottom + third * 0.5f;

    ext_FontSetOrientation(1);
    float y = y1 - ext_FontGetHeight(false) * 0.5f;
    ext_FontPrintString(x, y, ext_TextGet(ext_TheText, "RAC_TIM"));
    ext_FontSetOrientation(2);
    const uint32 remaining = TimeOfFrenzyStart -
                             ext_TimeInMilliseconds +
                             static_cast<uint32>(TimeLimit);
    std::sprintf(ext_gString, "%d:%02d",
                 static_cast<int32>(remaining / 60000),
                 static_cast<int32>((remaining % 60000) / 1000));
    ext_AsciiToGxtChar(ext_gString, ext_gGxtString);
    // Blink in the last 4 seconds (even frames hidden).
    if (!(remaining <= 4000 && !(ext_FrameCounter & 1))) {
        y = y1 - ext_FontGetHeight(false) * 0.5f;
        ext_FontPrintString(xRight, y, ext_gGxtString);
    }

    const float y2 = bottom + (third + 1.0f) + third * 0.5f;
    ext_FontSetOrientation(1);
    y = y2 - ext_FontGetHeight(false) * 0.5f;
    ext_FontPrintString(x, y, ext_TextGet(ext_TheText, "COOPKIL"));
    ext_FontSetOrientation(2);
    std::sprintf(ext_gString, "%d",
                 KillsNeeded > 0 ? KillsNeeded : 0);
    ext_AsciiToGxtChar(ext_gString, ext_gGxtString);
    y = y2 - ext_FontGetHeight(false) * 0.5f;
    ext_FontPrintString(xRight, y, ext_gGxtString);
}

uint16 CDarkel::ReadStatus() { // 0x3C8F18
    return Status;
}

bool CDarkel::FrenzyOnGoing() { // 0x3C8F28
    return Status == 1 || Status == 4;
}

void CDarkel::ResetOnPlayerDeath() { // 0x3C8F4C
    ext_SetHelpMessage(nullptr, nullptr, true, false, false, 0);
    if (!FrenzyOnGoing())
        return;
    Status = 3;
    ext_AllRandomPedsThisType = -1;
    TimeOfFrenzyStart = ext_TimeInMilliseconds;
    DealWithWeaponChangeAtEndOfFrenzy();
}

void CDarkel::FailKillFrenzy() { // 0x3C8FCC
    if (Status == 4) {
        ext_GameState = 3;
        ext_TimeOfLastEvent = ext_TimeInMilliseconds;
    }
    ext_SetHelpMessage(nullptr, nullptr, true, false, false, 0);
    if (!FrenzyOnGoing())
        return;
    Status = 3;
    ext_AllRandomPedsThisType = -1;
    TimeOfFrenzyStart = ext_TimeInMilliseconds;
    DealWithWeaponChangeAtEndOfFrenzy();
}

namespace {

// Player's ped group membership object (stride 0x4A0,
// membership at +0x10; INFERENSI names, offsets TERAMATI).
bool IsInPlayerGroup(const void* ped) {
    void* playerData =
        At<void*>(ext_FindPlayerPed(-1), kPedPlayerData);
    const int32 group = At<int32>(playerData, kPlayerGroup);
    const char* membership =
        ext_PedGroups + static_cast<std::size_t>(group) * 0x4A0 +
        0x10;
    return ext_PedGroupIsMember(membership, ped);
}

} // namespace

void CDarkel::RegisterKillByPlayer(const CPed* ped,
                                   eWeaponType weapon,
                                   bool headShot,
                                   int32 player) { // 0x3C908C
    const int32 pedType = At<int32>(ped, kPedType);

    // Respect/stat adjustments by ped type (masks TERAMATI;
    // type names BELUM TERBUKTI here).
    if (static_cast<uint32>(pedType) <= 17) {
        const uint32 bit = 1u << pedType;
        if (bit & 0x1FE80u) { // types 7,9-16
            ext_IncrementStat(68, 0.75f);
            ext_IncrementStat(239, 1.0f);
        } else if (bit & 0x20040u) { // types 6,17
            ext_IncrementStat(68, 1.5f);
        } else if (pedType == 8) {
            ext_DecrementStat(68, 5.0f);
            ext_IncrementStat(240, 1.0f);
            if (IsInPlayerGroup(ped)) {
                ext_IncrementStat(163, 1.0f);
                ext_DisplayScriptStatUpdateMessage(0, 336, 1.0f);
            }
        }
    }

    // Weapon must match the frenzy weapon. Equivalences
    // (TERAMATI): explosion (51) always counts; drive-by UZI
    // (52) counts as micro-UZI (28); rammed/run-over (49/50)
    // count for each other; flamethrower (37) counts as
    // molotov (18).
    const bool weaponMatches =
        CheckDamagedWeaponType(weapon, WeaponType) || weapon == 51 ||
        WeaponType == weapon || (weapon == 52 && WeaponType == 28) ||
        (weapon == 49 && WeaponType == 50) ||
        (weapon == 50 && WeaponType == 49) ||
        (weapon == 37 && WeaponType == 18);
    if (FrenzyOnGoing() && weaponMatches) {
        if (ThisPedShouldBeKilledForFrenzy(ped) &&
            (!bNeedHeadShot || headShot)) {
            KillsNeeded--;
            ext_ReportFrontendAudioEvent(ext_AudioEngine, 43, 0.0f,
                                         1.0f);
        }
        ext_IncrementStat(pedType == 6 ? 206 : 205, 1.0f);
    }

    // No bounds check on model/player (quirk kept).
    RegisteredKills[At<int16>(ped, kPedModelIndex)][player]++;
    ext_IncrementStat(121, 1.0f);
    // bChrisCriminal (flag bit 42) counts as type 20.
    const bool chrisCriminal =
        At<uint8>(ped, kPedFlags + 5) & 0x4;
    ext_PedsKilledOfThisType[chrisCriminal ? 20 : pedType]++;
    if (headShot)
        ext_IncrementStat(130, 1.0f);
    ext_IncrementStat(176, 1.0f);
    // bInVehicle (flag bit 8) of player 0's ped gates provocation.
    if (player == 0 &&
        !(At<uint8>(At<void*>(ext_Players, 0), kPedFlags + 1) &
          0x1))
        ext_AddKillToProvocation(pedType);
    if (pedType >= 17)
        ext_PlayerKilledADealer();
}

bool CDarkel::CheckDamagedWeaponType(int32 damaged,
                                     int32 weaponType) { // 0x3C93FC
    if (damaged == -1 || static_cast<uint32>(damaged) >= 59)
        return false;
    if (weaponType == 57) // ANYWEAPON: types 0-45, 51, 52
        // Mask TERAMATI disasm 0x3C93FC: 0x00183FFFFFFFFFFF
        // (bits 0-45,51,52; r8 darkel_statics_2 damaged 46/47).
        return (0x00183FFFFFFFFFFFULL >> damaged) & 1;
    if (weaponType == 56) // ANYMELEE: types 0-15 (64-bit shift;
                          // 32-bit was UB for damaged >= 32)
        return (0xFFFFULL >> damaged) & 1;
    return false;
}

bool CDarkel::ThisPedShouldBeKilledForFrenzy(
    const CPed* ped) { // 0x3C9450
    if (!FrenzyOnGoing())
        return false;
    const int16 model = At<int16>(ped, kPedModelIndex);
    if (ModelToKill != -1 && model != ModelToKill &&
        model != ModelToKill2 && model != ModelToKill3 &&
        model != ModelToKill4)
        return false;
    // Ped types 0/1 never count (unsigned compare, quirk kept).
    return static_cast<uint32>(At<int32>(ped, kPedType)) > 1;
}

void CDarkel::RegisterKillNotByPlayer(const CPed* ped,
                                      eWeaponType) { // 0x3C94E4
    if (ped != ext_FindPlayerPed(-1) && IsInPlayerGroup(ped)) {
        ext_DecrementStat(68, 2.0f);
        ext_IncrementStat(163, 1.0f);
        ext_DisplayScriptStatUpdateMessage(0, 336, 1.0f);
    }
    ext_IncrementStat(120, 1.0f);
    const int32 pedType = At<int32>(ped, kPedType);
    if (static_cast<uint32>(pedType - 9) <= 7 || pedType == 7)
        ext_IncrementStat(239, 1.0f);
    else if (pedType == 8)
        ext_IncrementStat(240, 1.0f);
}

void CDarkel::RegisterCarBlownUpByPlayer(CVehicle* vehicle,
                                         int32 player) { // 0x3C95C8
    if (ThisVehicleShouldBeKilledForFrenzy(vehicle)) {
        KillsNeeded--;
        ext_ReportFrontendAudioEvent(ext_AudioEngine, 43, 0.0f,
                                     1.0f);
    }
    RegisteredKills[At<int16>(vehicle, kPedModelIndex)][player]++;
    switch (ext_GetVehicleAppearance(vehicle)) {
    case 1:
    case 2:
        ext_IncrementStat(122, 1.0f);
        break;
    case 4:
        ext_IncrementStat(123, 1.0f);
        break;
    case 3:
    case 5:
        ext_IncrementStat(124, 1.0f);
        break;
    default:
        break;
    }
    if (!FrenzyOnGoing())
        return;
    if (At<uint16>(vehicle, kPedModelIndex) == 432)
        ext_IncrementStat(209, 1.0f);
    else if (ext_IsLawEnforcementVehicle(vehicle))
        ext_IncrementStat(208, 1.0f);
    else
        ext_IncrementStat(207, 1.0f);
}

bool CDarkel::ThisVehicleShouldBeKilledForFrenzy(
    const CVehicle* vehicle) { // 0x3C9770
    if (!FrenzyOnGoing())
        return false;
    if (ModelToKill == -2)
        return true;
    const int16 model = At<int16>(vehicle, kPedModelIndex);
    if (model == ModelToKill || model == ModelToKill2 ||
        model == ModelToKill3 || model == ModelToKill4)
        return true;
    return ModelToKill == -3 &&
           At<int32>(vehicle, kVehicleType) == 9;
}

void CDarkel::StartFrenzy(eWeaponType weapon, int32 timeLimit,
                          uint16 killsNeeded, int32 model,
                          GxtChar* startMessage, int32 model2,
                          int32 model3, int32 model4,
                          bool standardSoundAndMessages,
                          bool needHeadShot) { // 0x3C9824
    ext_ClearSkip(false);
    // UZI drive-by (52) is given as micro-UZI (28), but
    // WeaponType keeps the original value (quirk kept).
    const eWeaponType giveWeapon =
        weapon == 52 ? static_cast<eWeaponType>(28) : weapon;
    if (ext_IsCoopGameGoingOn()) {
        Status = 4;
        ext_DoWeaponStuffAtStartOf2PlayerGame(false);
    } else {
        Status = 1;
    }
    WeaponType = weapon;
    KillsNeeded = killsNeeded;
    ModelToKill = model;
    ModelToKill2 = model2;
    ModelToKill3 = model3;
    ModelToKill4 = model4;
    pStartMessage = startMessage;
    // "PAGE_00" message marks a proper kill frenzy and is not
    // shown as the start message.
    if (ext_TextGet(ext_TheText, "PAGE_00") == startMessage) {
        bProperKillFrenzy = true;
        pStartMessage = nullptr;
    } else {
        bProperKillFrenzy = false;
    }
    bStandardSoundAndMessages = standardSoundAndMessages;
    bNeedHeadShot = needHeadShot;
    TimeLimit = timeLimit;
    TimeOfFrenzyStart = ext_TimeInMilliseconds;
    PreviousTime = timeLimit / 1000;

    if (giveWeapon > 46)
        return;
    InterruptedWeaponTypeSelected = At<eWeaponType>(
        WeaponSlot(ext_FindPlayerPed(-1),
                   At<int8>(ext_FindPlayerPed(-1),
                            kPedCurrentWeapon)),
        kWeaponType);
    ext_RemoveWeaponAnims(ext_FindPlayerPed(-1),
                          InterruptedWeaponTypeSelected, -1000.0f);
    const int32 slot =
        ext_GetWeaponInfo(giveWeapon, 1)->m_nWeaponSlot;
    InterruptedWeaponType = At<eWeaponType>(
        WeaponSlot(ext_FindPlayerPed(-1), slot), kWeaponType);
    AmmoInterruptedWeapon = At<int32>(
        WeaponSlot(ext_FindPlayerPed(-1), slot), kWeaponAmmoTotal);
    if (InterruptedWeaponType != 0)
        ext_ModelAddRef(ext_ModelInfoPtrs[ext_GetWeaponInfo(
                                              InterruptedWeaponType, 1)
                                              ->m_modelId]);

    for (int32 player = 0; player < 2; player++) {
        if (!ext_FindPlayerPed(player))
            continue;
        ext_GiveWeapon(ext_FindPlayerPed(player), giveWeapon, 30000,
                       true);
        ext_SetCurrentWeaponType(ext_FindPlayerPed(player),
                                 giveWeapon);
        ext_MakeChangesForNewWeapon(ext_FindPlayerPed(player),
                                    giveWeapon);
    }

    if (!ext_FindPlayerVehicle(-1, false))
        return;
    ext_SetCurrentWeaponSlot(
        ext_FindPlayerPed(-1),
        At<int8>(At<void*>(ext_FindPlayerPed(-1), kPedPlayerData),
                 kChosenWeapon));
    // ammoInClip = min(ammoTotal, clip size), re-reading both
    // (quirk kept).
    void* current = WeaponSlot(
        ext_FindPlayerPed(-1),
        At<int8>(ext_FindPlayerPed(-1), kPedCurrentWeapon));
    const int32 ammoTotal = At<int32>(current, kWeaponAmmoTotal);
    const int16 clip = ext_GetWeaponInfo(
                           At<eWeaponType>(
                               WeaponSlot(ext_FindPlayerPed(-1),
                                          At<int8>(ext_FindPlayerPed(-1),
                                                   kPedCurrentWeapon)),
                               kWeaponType),
                           1)
                           ->m_nAmmo;
    int32 ammoInClip;
    if (ammoTotal < clip) {
        ammoInClip = At<int32>(
            WeaponSlot(ext_FindPlayerPed(-1),
                       At<int8>(ext_FindPlayerPed(-1),
                                kPedCurrentWeapon)),
            kWeaponAmmoTotal);
    } else {
        ammoInClip = ext_GetWeaponInfo(
                         At<eWeaponType>(
                             WeaponSlot(ext_FindPlayerPed(-1),
                                        At<int8>(ext_FindPlayerPed(-1),
                                                 kPedCurrentWeapon)),
                             kWeaponType),
                         1)
                         ->m_nAmmo;
    }
    At<int32>(WeaponSlot(ext_FindPlayerPed(-1),
                         At<int8>(ext_FindPlayerPed(-1),
                                  kPedCurrentWeapon)),
              kWeaponAmmoInClip) = ammoInClip;
    ext_ClearWeaponTarget(ext_FindPlayerPed(-1));
}

void CDarkel::ResetModelsKilledByPlayer(int32 player) { // 0x3C9BEC
    for (int32 model = 0; model < 800; model++)
        RegisteredKills[model][player] = 0;
}

int16 CDarkel::QueryModelsKilledByPlayer(int32 model,
                                         int32 player) { // 0x3C9C18
    return RegisteredKills[model][player];
}

int32 CDarkel::FindTotalPedsKilledByPlayer(int32 player) { // 0x3C9C2C
    // Only the first 400 models are summed (quirk kept;
    // ResetModelsKilledByPlayer clears all 800).
    int32 total = 0;
    for (int32 model = 0; model < 400; model++)
        total += RegisteredKills[model][player];
    return total;
}

uint8 CDarkel::CalcFade(uint32 time, uint32 start,
                        uint32 end) { // 0x3C9CBC
    if (time < start || time > end)
        return 0;
    if (start + 500 > time)
        return static_cast<uint8>((time - start) * 255 / 500);
    if (end - 500 >= time)
        return 255;
    return static_cast<uint8>((end - time) * 255 / 500);
}
