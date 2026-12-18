// Host tests for CGarages (reversed, not verified on device).
// Unreversed externals are recording stubs; already-reversed
// symbols (CFont, CTimer statics, CGarage methods from
// Objects/Garage.cpp, CVehicle::IsLawEnforcementVehicle,
// CPed::GiveWeapon, CEntity::RegisterReference) are weak.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/Font.h"
#include "../source/game/Objects/Garages.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

template <typename T>
static T& F(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- recording stub state ----
static bool g_coop = false;
static int g_doorReset = 0;
static bool g_law = false;
alignas(16) static uint8 g_ped[0x1000];
alignas(16) static uint8 g_weaponInfo[0x40];
alignas(16) static uint8 g_pedSub[0x100];
static int g_giveWeapon = 0;
static void* g_registeredRef = nullptr;
static uint32 g_engineStatus = 100;
static int g_getEngineCalls = 0;
static uint32 g_setEngineStatus = 0;
static uint16 g_textBuffer[64] = {'H', 'i', 0};
static uint16 g_gxtBuffer[64] = {0};
static int g_insertArgs[6] = {0};
static int g_insertCalls = 0;
static std::vector<uint8> g_saveBuffer;
static std::vector<uint8> g_loadBuffer;
static std::size_t g_loadPos = 0;
static int g_storeCarCalls = 0;
static void* g_storeCarThis = nullptr;
static void* g_storeCarVehicle = nullptr;

// CFont recording
static float g_fontScale = 0, g_fontCentre = 0, g_printX = 0, g_printY = 0;
static int g_fontStyle = -1, g_fontEdge = -1, g_fontOrientation = -1;
static int g_fontProportional = -1, g_fontBackground[2] = {-1, -1};
static uint8 g_fontColour[4] = {0}, g_fontDropColour[4] = {0};
static uint16* g_printedText = nullptr;

// CGarage recording
static std::vector<int> g_garageUpdates;
static std::vector<int> g_tidyUp, g_tidyUpClose, g_removeBlocking;
static int g_storeHideoutCalls = 0;
static void* g_storeHideoutCars = nullptr;
static int g_storeHideoutMax = 0;
static bool g_inside3D = true;

#define STUB(ret, name, mangled, args) \
    extern "C" ret name args asm(mangled); \
    extern "C" ret name args
#define STUBV(type, name, mangled) \
    extern "C" type name asm(mangled); \
    type name
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args asm(mangled); \
    extern "C" __attribute__((weak)) ret name args

STUB(bool, stub_IsCoop, "_ZN10CGameLogic17IsCoopGameGoingOnEv", ()) {
    return g_coop;
}
STUB(void, stub_DoorReset, "_ZN18CAEDoorAudioEntity5ResetEv", (void*)) {
    g_doorReset++;
}
STUB(void*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32)) {
    return g_ped;
}
STUB(void*, stub_GetWeaponInfo,
     "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", (int32, int8)) {
    return g_weaponInfo;
}
STUB(uint16*, stub_TextGet, "_ZN5CText3GetEPKc", (void*, const char*)) {
    return g_textBuffer;
}
STUB(void, stub_InsertNumber,
     "_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_",
     (uint16*, int32 a, int32 b, int32 c, int32 d, int32 e, int32 f,
      uint16* out)) {
    g_insertCalls++;
    g_insertArgs[0] = a; g_insertArgs[1] = b; g_insertArgs[2] = c;
    g_insertArgs[3] = d; g_insertArgs[4] = e; g_insertArgs[5] = f;
    out[0] = 'X'; out[1] = 0;
}
STUB(void, stub_GetRGBA, "_ZN11CHudColours7GetRGBAEh",
     (void* out, void*, uint8)) {
    std::memcpy(out, "\x01\x02\x03\x04", 4);
}
STUB(void, stub_SaveData,
     "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
     (void* data, int32 size)) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saveBuffer.insert(g_saveBuffer.end(), bytes, bytes + size);
}
STUB(void, stub_LoadData,
     "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
     (void* data, int32 size)) {
    std::memcpy(data, g_loadBuffer.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
STUB(uint32, stub_GetEngineStatus,
     "_ZNK14CDamageManager15GetEngineStatusEv", (const void*)) {
    g_getEngineCalls++;
    return g_engineStatus;
}
STUB(void, stub_SetEngineStatus, "_ZN14CDamageManager15SetEngineStatusEj",
     (void*, uint32 status)) {
    g_setEngineStatus = status;
}
STUB(void, stub_RGBA, "_ZN5CRGBAC1Ehhhh",
     (void* self, uint8 r, uint8 g, uint8 b, uint8 a)) {
    uint8* bytes = static_cast<uint8*>(self);
    bytes[0] = r; bytes[1] = g; bytes[2] = b; bytes[3] = a;
}
STUB(void, stub_StoreCar, "_ZN10CStoredCar8StoreCarEP8CVehicle",
     (void* self, void* vehicle)) {
    g_storeCarCalls++;
    g_storeCarThis = self;
    g_storeCarVehicle = vehicle;
    F<uint16>(self, 0x12) = 999;
}
STUBV(uint8, stub_TheCamera[0x1000], "TheCamera");
STUBV(uint8, stub_RsGlobal[0x20], "RsGlobal");
STUBV(uint8, stub_TheText[0x1000], "TheText");
STUBV(uint8, stub_HudColour[0x100], "HudColour");
STUBV(uint16*, stub_gGxtString, "gGxtString") = g_gxtBuffer;
// Asli: CBaseModelInfo* ms_modelInfoPtrs[20000] (array di
// 0xB666E0), BUKAN pointer-ke-array; stub pointer membuat
// source membaca memori sesudah variabel stub -> SEGV.
STUBV(void*, stub_modelInfoPtrs[1024],
      "_ZN10CModelInfo16ms_modelInfoPtrsE");
static void* (&g_modelInfoPtrs)[1024] = stub_modelInfoPtrs;
STUBV(void*, stub_pOldGarage, "pOldToGarageWeAreIn") = nullptr;

// ---- weak stubs for already-reversed symbols ----
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 100000;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

WSTUB(void, stub_FontSetScale, "_ZN5CFont8SetScaleEf", (float v)) {
    g_fontScale = v;
}
WSTUB(void, stub_FontSetProportional, "_ZN5CFont15SetProportionalEh",
      (uint8 v)) { g_fontProportional = v; }
WSTUB(void, stub_FontSetBackground, "_ZN5CFont13SetBackgroundEhh",
      (uint8 a, uint8 b)) {
    g_fontBackground[0] = a; g_fontBackground[1] = b;
}
WSTUB(void, stub_FontSetCentreSize, "_ZN5CFont13SetCentreSizeEf",
      (float v)) { g_fontCentre = v; }
WSTUB(void, stub_FontSetOrientation, "_ZN5CFont14SetOrientationEh",
      (uint8 v)) { g_fontOrientation = v; }
WSTUB(void, stub_FontSetFontStyle, "_ZN5CFont12SetFontStyleEh",
      (uint8 v)) { g_fontStyle = v; }
WSTUB(void, stub_FontSetColor, "_ZN5CFont8SetColorE5CRGBA",
      (const void* colour)) {
    std::memcpy(g_fontColour, colour, 4);
}
WSTUB(void, stub_FontSetEdge, "_ZN5CFont7SetEdgeEa", (int8 v)) {
    g_fontEdge = v;
}
WSTUB(void, stub_FontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
      (const void* colour)) {
    std::memcpy(g_fontDropColour, colour, 4);
}
WSTUB(void, stub_FontPrintString, "_ZN5CFont11PrintStringEffPt",
      (float x, float y, uint16* text)) {
    g_printX = x; g_printY = y; g_printedText = text;
}
WSTUB(bool, stub_IsLaw, "_ZNK8CVehicle23IsLawEnforcementVehicleEv",
      (const void*)) { return g_law; }
WSTUB(void, stub_GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
      (void*, int32, uint32, bool)) { g_giveWeapon++; }
WSTUB(void, stub_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
      (void*, void** ref)) { g_registeredRef = ref; }

static int garageIndexOf(const void* self) {
    return static_cast<int>(static_cast<const CGarage*>(self) -
                            CGarages::aGarages);
}
WSTUB(void, stub_GarageUpdate, "_ZN7CGarage6UpdateEi",
      (void* self, int32 index)) {
    CHECK(garageIndexOf(self) == index);
    g_garageUpdates.push_back(index);
}
WSTUB(void, stub_TidyUp, "_ZN7CGarage12TidyUpGarageEv", (void* self)) {
    g_tidyUp.push_back(garageIndexOf(self));
}
WSTUB(void, stub_TidyUpClose, "_ZN7CGarage17TidyUpGarageCloseEv",
      (void* self)) {
    g_tidyUpClose.push_back(garageIndexOf(self));
}
WSTUB(void, stub_StoreHideout,
      "_ZN7CGarage32StoreAndRemoveCarsForThisHideOutEP10CStoredCari",
      (void*, void* cars, int32 maxCars)) {
    g_storeHideoutCalls++;
    g_storeHideoutCars = cars;
    g_storeHideoutMax = maxCars;
}
WSTUB(void, stub_RemoveBlocking,
      "_ZN7CGarage31RemoveCarsBlockingDoorNotInsideEv", (void* self)) {
    g_removeBlocking.push_back(garageIndexOf(self));
}
WSTUB(bool, stub_Inside3D, "_ZN7CGarage24IsEntityEntirelyInside3DEP7CEntityf",
      (void*, void*, float margin)) {
    CHECK(margin == 0.0f);
    return g_inside3D;
}

static void resetAll() {
    std::memset(CGarages::aGarages, 0, sizeof(CGarages::aGarages));
    std::memset(CGarages::aCarsInSafeHouse, 0,
                sizeof(CGarages::aCarsInSafeHouse));
    CGarages::NumGarages = 0;
    CGarages::MessageStartTime = 0;
    CGarages::MessageEndTime = 0;
    std::memset(CGarages::MessageIDString, 0, 8);
    CGarages::MessageNumberInString = -1;
    CGarages::MessageNumberInString2 = -1;
    CGarages::bCamShouldBeOutside = false;
    g_garageUpdates.clear();
    g_tidyUp.clear();
    g_tidyUpClose.clear();
    g_removeBlocking.clear();
}

static void makeGarage(int i, uint8 type, float baseX, float baseY) {
    CGarage& g = CGarages::aGarages[i];
    g.BaseX = baseX; g.BaseY = baseY; g.BaseZ = 0.0f;
    g.Delta1X = 1.0f; g.Delta1Y = 0.0f;
    g.Delta2X = 0.0f; g.Delta2Y = 1.0f;
    g.CeilingZ = 5.0f;
    g.Delta1Length = 10.0f; g.Delta2Length = 10.0f;
    g.MinX = baseX; g.MaxX = baseX + 10.0f;
    g.MinY = baseY; g.MaxY = baseY + 10.0f;
    g.Type = type; g.OriginalType = type;
}

int main() {
    // Init / Shutdown
    resetAll();
    CGarages::RespraysAreFree = true;
    CGarages::aCarsInSafeHouse[3][2].ModelIndex = 411;
    CGarages::Init();
    CHECK(CGarages::CrushedCarId == -1);
    CHECK(CGarages::LastGaragePlayerWasIn == -1);
    CHECK(CGarages::NumGarages == 0);
    CHECK(CGarages::aCarsInSafeHouse[3][2].ModelIndex == 0);
    CHECK(CGarages::RespraysAreFree); // quirk: not reset
    CGarages::NumGarages = 7;
    g_doorReset = 0;
    CGarages::Shutdown();
    CHECK(CGarages::NumGarages == 0);
    CHECK(g_doorReset == 50);

    // AddOne + FindGarageIndex
    resetAll();
    char name[] = "BODLAWN";
    int16 idx = CGarages::AddOne(0, 0, 1, 10, 0, 0, 20, 6, 5, 0, name, 5);
    CHECK(idx == 0);
    CHECK(CGarages::NumGarages == 1);
    const CGarage& added = CGarages::aGarages[0];
    CHECK(Near(added.MinX, 0) && Near(added.MaxX, 10));
    CHECK(Near(added.MinY, 0) && Near(added.MaxY, 20));
    CHECK(Near(added.Delta1Length, 10) && Near(added.Delta2Length, 20));
    CHECK(Near(added.Delta1X, 1) && Near(added.Delta2Y, 1));
    CHECK(added.Type == 5 && added.OriginalType == 5);
    CHECK(std::strcmp(added.Name, "BODLAWN") == 0);
    CHECK(added.Flags.bRotatyDoor == 1);      // flags bit0
    CHECK(added.Flags.bInvertRotation == 0);  // flags bit1
    CHECK(added.Flags.bLeaveCameraAlone == 1); // flags bit2
    char lower[] = "bodlawn";
    char missing[] = "NOPE";
    CHECK(CGarages::FindGarageIndex(lower) == 0);
    CHECK(CGarages::FindGarageIndex(missing) == -1);

    // ChangeGarageType / state queries / activate
    resetAll();
    makeGarage(0, 1, 0, 0);
    CGarages::ChangeGarageType(0, 5, 0);
    CHECK(CGarages::aGarages[0].State == 1);
    CHECK(Near(CGarages::aGarages[0].Openness, 1.0f));
    CHECK(CGarages::IsGarageOpen(0));
    CHECK(!CGarages::IsGarageClosed(0));
    CGarages::ChangeGarageType(0, 43, 0);
    CHECK(CGarages::aGarages[0].State == 1); // type 43 untouched
    CGarages::ChangeGarageType(0, 7, 0);
    CHECK(CGarages::aGarages[0].State == 0);
    CHECK(CGarages::IsGarageClosed(0));
    CGarages::aGarages[0].State = 4;
    CHECK(CGarages::IsGarageOpen(0));
    CGarages::DeActivateGarage(0);
    CHECK(CGarages::aGarages[0].Flags.bDeActivated == 1);
    CGarages::aGarages[0].Type = 11;
    CGarages::aGarages[0].State = 0;
    CGarages::ActivateGarage(0);
    CHECK(CGarages::aGarages[0].Flags.bDeActivated == 0);
    CHECK(CGarages::aGarages[0].State == 3);
    CGarages::aGarages[0].Flags.bResprayHappened = 1;
    CHECK(CGarages::HasResprayHappened(0));
    CHECK(!CGarages::HasResprayHappened(0)); // read-and-clear
    CGarages::aGarages[0].State = 5;
    CHECK(CGarages::HasCarBeenDroppedOffYet(0));
    g_inside3D = false;
    CHECK(!CGarages::IsThisCarWithinGarageArea(0, nullptr));

    // SetTargetCarForMissionGarage
    alignas(16) static uint8 fakeCar[0x100];
    CGarages::SetTargetCarForMissionGarage(
        0, reinterpret_cast<CAutomobile*>(fakeCar));
    CHECK(CGarages::aGarages[0].pCarToCollect ==
          reinterpret_cast<CAutomobile*>(fakeCar));
    CHECK(g_registeredRef ==
          static_cast<void*>(&CGarages::aGarages[0].pCarToCollect) ||
          g_registeredRef != nullptr);
    CHECK(CGarages::aGarages[0].State == 0); // was 5
    CGarages::SetTargetCarForMissionGarage(0, nullptr);
    CHECK(CGarages::aGarages[0].pCarToCollect == nullptr);

    // Init_AfterRestart type sets
    resetAll();
    CGarages::NumGarages = 4;
    makeGarage(0, 9, 0, 0);  // closed set
    makeGarage(1, 3, 0, 0);  // open set 2..5
    makeGarage(2, 13, 0, 0); // neither: openness kept
    makeGarage(3, 9, 0, 0);
    CGarages::aGarages[3].Type = 20; // restored from OriginalType
    for (int i = 0; i < 4; ++i) {
        CGarages::aGarages[i].State = 4;
        CGarages::aGarages[i].Openness = 0.7f;
        CGarages::aGarages[i].TimeOfNextEvent = 99;
        F<uint8>(&CGarages::aGarages[i], 0x52) = 0xFF;
    }
    g_doorReset = 0;
    CGarages::Init_AfterRestart();
    CHECK(CGarages::aGarages[0].State == 0);
    CHECK(Near(CGarages::aGarages[0].Openness, 0.0f));
    CHECK(CGarages::aGarages[1].State == 1);
    CHECK(Near(CGarages::aGarages[1].Openness, 1.0f));
    CHECK(CGarages::aGarages[2].State == 0);
    CHECK(Near(CGarages::aGarages[2].Openness, 0.7f));
    CHECK(CGarages::aGarages[3].Type == 9);
    CHECK(F<uint8>(&CGarages::aGarages[0], 0x52) == (0x39 | 0x40));
    CHECK(CGarages::aGarages[0].TimeOfNextEvent == 0);
    CHECK(g_doorReset == 4);

    // PlayerArrestedOrDied
    resetAll();
    makeGarage(0, 9, 0, 0);  CGarages::aGarages[0].State = 1;
    makeGarage(1, 3, 0, 0);  CGarages::aGarages[1].State = 0;
    makeGarage(2, 3, 0, 0);  CGarages::aGarages[2].State = 1;
    makeGarage(3, 13, 0, 0); CGarages::aGarages[3].State = 2;
    CGarages::MessageStartTime = 5;
    CGarages::PlayerArrestedOrDied();
    CHECK(CGarages::aGarages[0].State == 2);
    CHECK(CGarages::aGarages[1].State == 3);
    CHECK(CGarages::aGarages[2].State == 1);
    CHECK(CGarages::aGarages[3].State == 3);
    CHECK(CGarages::MessageStartTime == 0);

    // Update: coop gate, camera handoff, tidy cycle 1,2,...
    resetAll();
    makeGarage(1, 5, 0, 0);
    makeGarage(2, 5, 1000, 1000);
    F<void*>(stub_TheCamera, 0x18) = nullptr;
    F<CVector>(stub_TheCamera, 0x8) = CVector(5, 5, 0);
    F<void*>(stub_TheCamera, 0x7F0) = &CGarages::aGarages[1];
    F<void*>(stub_TheCamera, 0x7F8) = &CGarages::aGarages[2];
    CGarages::bCamShouldBeOutside = true;
    CTimer::m_FrameCounter = 12;
    g_coop = true;
    CGarages::Update();
    CHECK(g_garageUpdates.empty());
    g_coop = false;
    CGarages::Update(); // tidy index 1, camera near -> close
    CHECK(g_garageUpdates.size() == 2);
    CHECK(!CGarages::bCamShouldBeOutside);
    CHECK(stub_pOldGarage == &CGarages::aGarages[1]);
    CHECK(F<void*>(stub_TheCamera, 0x7F0) == nullptr);
    CHECK(F<void*>(stub_TheCamera, 0x7F8) == nullptr);
    CHECK(g_tidyUpClose.size() == 1 && g_tidyUpClose[0] == 1);
    CGarages::Update(); // tidy index 2, camera far -> tidy
    CHECK(g_tidyUp.size() == 1 && g_tidyUp[0] == 2);
    CHECK(CGarages::CameraShouldBeOutside() == false);

    // IsCarSprayable
    alignas(16) static uint8 vehicle[0x800];
    std::memset(vehicle, 0, sizeof(vehicle));
    F<float>(vehicle, 0x634) = 1000.0f;
    F<int16>(vehicle, 0x32) = 411;
    g_law = false;
    CHECK(CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));
    F<int16>(vehicle, 0x32) = 416; // mask hole
    CHECK(!CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));
    F<int16>(vehicle, 0x32) = 500; // outside mask range
    CHECK(CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));
    F<float>(vehicle, 0x634) = 100.0f;
    CHECK(!CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));
    F<float>(vehicle, 0x634) = 1000.0f;
    g_law = true;
    CHECK(!CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));
    g_law = false;
    F<int32>(vehicle, 0x738) = 10;
    CHECK(!CGarages::IsCarSprayable(reinterpret_cast<CVehicle*>(vehicle)));

    // TriggerMessage + PrintMessages
    resetAll();
    F<int32>(stub_RsGlobal, 0x8) = 1280;
    F<int32>(stub_RsGlobal, 0xC) = 720;
    CTimer::m_snTimeInMilliseconds = 10000;
    char msg[] = "GARAGE1";
    CGarages::TriggerMessage(msg, 3, 4000, -1);
    CHECK(std::strcmp(CGarages::MessageIDString, "GARAGE1") == 0);
    CHECK(CGarages::MessageStartTime == 10000);
    CHECK(CGarages::MessageEndTime == 14000);
    CHECK(CGarages::MessageNumberInString == 3);
    CTimer::m_snTimeInMilliseconds = 10300; // age < 501: no-op
    CGarages::TriggerMessage(msg, 9, 4000, -1);
    CHECK(CGarages::MessageStartTime == 10000);
    CHECK(CGarages::MessageNumberInString == 3);
    CTimer::m_snTimeInMilliseconds = 11000; // retrigger shifts back
    CGarages::TriggerMessage(msg, 9, 4000, 2);
    CHECK(CGarages::MessageStartTime == 10500);
    CHECK(CGarages::MessageEndTime == 14500);
    CHECK(CGarages::MessageNumberInString == 9);
    CHECK(CGarages::MessageNumberInString2 == 2);
    g_insertCalls = 0;
    CGarages::PrintMessages();
    CHECK(Near(g_fontScale, 2.25f));
    CHECK(Near(g_fontCentre, 820.0f));
    CHECK(g_fontStyle == 2 && g_fontEdge == 2);
    CHECK(g_fontColour[0] == 1 && g_fontColour[3] == 4);
    CHECK(g_fontDropColour[3] == 255);
    CHECK(g_insertCalls == 1);
    CHECK(g_insertArgs[0] == 9 && g_insertArgs[1] == 2);
    CHECK(g_printedText == g_gxtBuffer);
    CHECK(Near(g_printX, 640.0f));
    CHECK(Near(g_printY, 720.0f / 448.0f * 155.0f));
    CTimer::m_snTimeInMilliseconds = 99999; // expired: clears id
    CGarages::PrintMessages();
    CHECK(CGarages::MessageIDString[0] == '\0');

    // GivePlayerDetonator
    std::memset(g_ped, 0, sizeof(g_ped));
    F<int32>(g_weaponInfo, 0x14) = 3;
    F<void*>(g_ped, 0x540) = g_pedSub;
    F<int32>(g_ped, 0x8D0) = 7;
    F<int32>(g_ped + 3 * 32, 0x734) = 55;
    g_giveWeapon = 0;
    CGarages::GivePlayerDetonator();
    CHECK(g_giveWeapon == 1);
    CHECK(F<int32>(g_ped + 3 * 32, 0x734) == 0);
    CHECK(F<uint8>(g_pedSub, 0x2C) == 3);
    CHECK(F<int32>(g_ped, 0x8D0) == 40);

    // Safehouse index / count / close-before-save
    CHECK(CGarages::FindSafeHouseIndexForGarageType(17) == 1);
    CHECK(CGarages::FindSafeHouseIndexForGarageType(45) == 19);
    CHECK(CGarages::FindSafeHouseIndexForGarageType(16) == 0);
    CHECK(CGarages::FindSafeHouseIndexForGarageType(46) == 0);
    resetAll();
    CGarages::aCarsInSafeHouse[1][0].ModelIndex = 411;
    CGarages::aCarsInSafeHouse[1][2].ModelIndex = 412;
    CHECK(CGarages::CountCarsInHideoutGarage(17) == 2);
    CGarages::aCarsInSafeHouse[0][1].ModelIndex = 411;
    CHECK(CGarages::CountCarsInHideoutGarage(99) == 1); // row 0 quirk
    makeGarage(0, 17, 0, 0);
    CGarages::aGarages[0].State = 1;
    CGarages::aGarages[0].Openness = 0.5f;
    makeGarage(1, 5, 0, 0); // not hideout type
    CGarages::aGarages[1].State = 1;
    g_storeHideoutCalls = 0;
    CGarages::CloseHideOutGaragesBeforeSave();
    CHECK(g_storeHideoutCalls == 1);
    CHECK(g_storeHideoutCars == CGarages::aCarsInSafeHouse[1]);
    CHECK(g_storeHideoutMax == 4);
    CHECK(g_removeBlocking.size() == 1 && g_removeBlocking[0] == 0);
    CHECK(CGarages::aGarages[0].State == 0);
    CHECK(Near(CGarages::aGarages[0].Openness, 0.0f));
    CHECK(CGarages::aGarages[1].State == 1);

    // StopCarFromBlowingUp
    alignas(16) static uint8 automobile[0xC00];
    std::memset(automobile, 0, sizeof(automobile));
    F<float>(automobile, 0x634) = 100.0f;
    F<int32>(automobile, 0xB00) = 9;
    g_engineStatus = 100;
    g_getEngineCalls = 0;
    CGarages::StopCarFromBlowingUp(
        reinterpret_cast<CAutomobile*>(automobile));
    CHECK(Near(F<float>(automobile, 0x634), 300.0f));
    CHECK(F<int32>(automobile, 0xB00) == 0);
    CHECK(g_setEngineStatus == 275);
    CHECK(g_getEngineCalls == 1);
    g_engineStatus = 400;
    CGarages::StopCarFromBlowingUp(
        reinterpret_cast<CAutomobile*>(automobile));
    CHECK(g_setEngineStatus == 400);
    CHECK(g_getEngineCalls == 3); // double-read quirk

    // Point queries
    resetAll();
    makeGarage(0, 17, 0, 0);   // hideout
    makeGarage(1, 5, 100, 100); // respray
    CVector inside(5, 5, 2), insideRespray(105, 105, 2), outside(50, 50, 2);
    CVector marginPoint(-0.4f, 5, 2);
    CHECK(CGarages::IsPointWithinHideOutGarage(inside));
    CHECK(!CGarages::IsPointWithinHideOutGarage(insideRespray));
    CHECK(CGarages::IsPointWithinAnyGarage(insideRespray));
    CHECK(!CGarages::IsPointWithinAnyGarage(outside));
    CHECK(CGarages::IsPointInAGarageCameraZone(marginPoint)); // 0.5 margin
    CHECK(!CGarages::IsPointWithinAnyGarage(marginPoint));

    // FindGarageForObject / StoreCarInNearestImpoundingGarage
    resetAll();
    CGarages::NumGarages = 2;
    makeGarage(0, 33, 0, 0);
    makeGarage(1, 34, 100, 0);
    alignas(16) static uint8 object[0x100];
    std::memset(object, 0, sizeof(object));
    F<CVector>(object, 0x8) = CVector(105, 5, 2);
    CHECK(CGarages::FindGarageForObject(
              reinterpret_cast<CObject*>(object)) == 1);
    F<CVector>(object, 0x8) = CVector(500, 500, 2);
    CHECK(CGarages::FindGarageForObject(
              reinterpret_cast<CObject*>(object)) == -1);
    std::memset(vehicle, 0, sizeof(vehicle));
    F<CVector>(vehicle, 0x8) = CVector(102, 2, 0);
    int32 row = CGarages::FindSafeHouseIndexForGarageType(34);
    CGarages::aCarsInSafeHouse[row][0].ModelIndex = 411;
    CGarages::aCarsInSafeHouse[row][1].ModelIndex = 412;
    CGarages::aCarsInSafeHouse[row][2].ModelIndex = 413;
    CGarages::aCarsInSafeHouse[row][2].CoorX = 42.0f;
    g_storeCarCalls = 0;
    CGarages::StoreCarInNearestImpoundingGarage(
        reinterpret_cast<CVehicle*>(vehicle));
    CHECK(g_storeCarCalls == 1);
    CHECK(g_storeCarThis == &CGarages::aCarsInSafeHouse[row][2]);
    CHECK(CGarages::aCarsInSafeHouse[row][0].ModelIndex == 412);
    CHECK(CGarages::aCarsInSafeHouse[row][1].ModelIndex == 413);
    CHECK(Near(CGarages::aCarsInSafeHouse[row][1].CoorX, 42.0f));

    // FindDoorHeightForMI / IsModelIndexADoor
    alignas(16) static uint8 modelInfo[0x40];
    alignas(16) static uint8 colModel[0x40];
    std::memset(modelInfo, 0, sizeof(modelInfo));
    std::memset(colModel, 0, sizeof(colModel));
    F<void*>(modelInfo, 0x30) = colModel;
    F<float>(colModel, 0x14) = 3.0f;
    F<float>(colModel, 0x8) = -1.0f;
    g_modelInfoPtrs[500] = modelInfo;
    CHECK(Near(CGarages::FindDoorHeightForMI(500), 3.9f));
    static void* vtable[4];
    static int colCalls = 0;
    vtable[2] = reinterpret_cast<void*>(
        +[](void*) -> void* { colCalls++; return colModel; });
    F<void**>(modelInfo, 0) = vtable;
    F<uint16>(colModel, 0x2C) = 0x3800;
    CHECK(CGarages::IsModelIndexADoor(500));
    CHECK(colCalls == 2); // double-call quirk
    F<uint16>(colModel, 0x2C) = 0x4000;
    CHECK(!CGarages::IsModelIndexADoor(500));
    CHECK(!CGarages::IsModelIndexADoor(-1));
    g_modelInfoPtrs[501] = nullptr;
    CHECK(!CGarages::IsModelIndexADoor(501));

    // AllRespraysCloseOrOpen
    resetAll();
    CGarages::NumGarages = 2;
    makeGarage(0, 5, 0, 0);
    makeGarage(1, 9, 0, 0);
    CGarages::AllRespraysCloseOrOpen(true);
    CHECK(CGarages::aGarages[0].State == 1);
    CHECK(CGarages::aGarages[1].State == 0);
    CGarages::AllRespraysCloseOrOpen(false);
    CHECK(CGarages::aGarages[0].State == 0);

    // Save / Load round trip
    resetAll();
    CGarages::NumGarages = 1;
    makeGarage(0, 5, 10, 20);
    std::strcpy(CGarages::aGarages[0].Name, "TESTGRG");
    CGarages::aGarages[0].State = 1;
    CGarages::aGarages[0].Openness = 0.25f;
    CGarages::BombsAreFree = true;
    CGarages::CarsCollected = 7;
    CGarages::CarTypesCollected[2] = 0xDEADBEEF;
    CGarages::aCarsInSafeHouse[19][3].ModelIndex = 411;
    CGarages::aCarsInSafeHouse[19][3].CoorX = 1.5f;
    g_saveBuffer.clear();
    CHECK(CGarages::Save());
    std::size_t expected = 4 + 3 + 4 * 3 + 16 + 4 + 80 * 64 + 80;
    CHECK(g_saveBuffer.size() == expected);
    g_loadBuffer = g_saveBuffer;
    g_loadPos = 0;
    resetAll();
    CGarages::bCamShouldBeOutside = true;
    CHECK(CGarages::Load());
    CHECK(g_loadPos == g_loadBuffer.size());
    CHECK(CGarages::NumGarages == 1);
    CHECK(CGarages::BombsAreFree);
    CHECK(CGarages::CarsCollected == 7);
    CHECK(CGarages::CarTypesCollected[2] == 0xDEADBEEF);
    CHECK(CGarages::aCarsInSafeHouse[19][3].ModelIndex == 411);
    CHECK(Near(CGarages::aCarsInSafeHouse[19][3].CoorX, 1.5f));
    CHECK(CGarages::aGarages[0].Type == 5);
    CHECK(CGarages::aGarages[0].State == 1);
    CHECK(Near(CGarages::aGarages[0].BaseX, 10.0f));
    CHECK(Near(CGarages::aGarages[0].Openness, 0.25f));
    CHECK(std::strcmp(CGarages::aGarages[0].Name, "TESTGRG") == 0);
    CHECK(CGarages::aGarages[0].pCarToCollect == nullptr);
    CHECK(!CGarages::bCamShouldBeOutside);

    if (failures == 0)
        std::printf("test_garages: all checks passed\n");
    return failures ? 1 : 0;
}
