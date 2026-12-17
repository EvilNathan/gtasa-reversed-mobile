// CGarages — see Garages.h. Reimplemented from the arm64
// disassembly of the locked target (0x3D3E0C..0x3DABC8,
// Save 0x57CE3C, Load 0x57D1E8). Status: reversed, NOT
// verified on device.
//
// Repeated original patterns, kept as helpers (TERAMATI):
// - Garage-type bitmask tests: (1ULL << type) & mask for
//   type <= 45, three different masks (closed-on-restart /
//   hideout / arrested-or-died-open). Types 2..5 are the
//   "open" set, type 13 is in neither restart set.
// - Point-in-garage test with a margin: BaseZ-margin <= z
//   <= CeilingZ+margin and the two Delta projections in
//   [-margin, DeltaLength+margin].
// - FindSafeHouseIndexForGarageType table (Type 17..45),
//   inlined by the original in CountCarsInHideoutGarage,
//   CloseHideOutGaragesBeforeSave and
//   StoreCarInNearestImpoundingGarage; called here instead
//   (same result, TERAMATI table at 0x740910/0x740990).
// - Save/Load go through malloc+copy+_SaveDataToWorkBuffer
//   +free for every non-bool field (quirk kept); the bools
//   are saved/loaded by address directly.

#include "Garages.h"

#include "../Core/Timer.h" // CTimer (reversed)
#include "../HUD/Font.h"   // CFont/CRGBA (reversed)

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

// ---- external functions (asm labels, original mangling) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args asm(mangled)
EXT(bool, ext_IsCoopGameGoingOn, "_ZN10CGameLogic17IsCoopGameGoingOnEv",
    ());
EXT(void, ext_DoorAudioReset, "_ZN18CAEDoorAudioEntity5ResetEv",
    (void*));
EXT(bool, ext_VehicleIsLawEnforcement,
    "_ZNK8CVehicle23IsLawEnforcementVehicleEv", (const CVehicle*));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(void*, ext_GetWeaponInfo, "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (int32, int8));
EXT(void, ext_PedGiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
    (void*, int32, uint32, bool));
EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(uint32, ext_GetEngineStatus,
    "_ZNK14CDamageManager15GetEngineStatusEv", (const void*));
EXT(void, ext_SetEngineStatus, "_ZN14CDamageManager15SetEngineStatusEj",
    (void*, uint32));
EXT(uint16*, ext_TextGet, "_ZN5CText3GetEPKc", (void*, const char*));
EXT(void, ext_InsertNumberInString,
    "_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_",
    (uint16*, int32, int32, int32, int32, int32, int32, uint16*));
// CHudColours::GetRGBA returns CRGBA by value (hidden pointer
// in the original, TERAMATI); declared with that shape.
EXT(void, ext_HudColoursGetRGBA, "_ZN11CHudColours7GetRGBAEh",
    (void*, void*, uint8));
// CFont::SetColor/SetDropColor take CRGBA by value, which
// the original passes by invisible reference (TERAMATI);
// calling through Font.h would emit a CRGBA destructor call
// that does not exist in the original/ledger.
EXT(void, ext_FontSetColor, "_ZN5CFont8SetColorE5CRGBA", (const CRGBA*));
EXT(void, ext_FontSetDropColor, "_ZN5CFont12SetDropColorE5CRGBA",
    (const CRGBA*));
EXT(void, ext_SaveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32));
EXT(void, ext_LoadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32));
#undef EXT

// ---- external variables (asm labels) ----
#define EXTV(type, name, mangled) extern type name asm(mangled)
EXTV(uint8, ext_TheCamera[0x1000], "TheCamera");
EXTV(CGarage*, ext_pOldToGarageWeAreIn, "pOldToGarageWeAreIn");
EXTV(uint8, ext_RsGlobal[0x20], "RsGlobal");
EXTV(uint8, ext_TheText[0x1000], "TheText");
EXTV(uint8, ext_HudColour[0x100], "HudColour");
EXTV(uint16*, ext_gGxtString, "gGxtString");
EXTV(void*, ext_ms_modelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE"); // array, not ptr-to-ptr (r8 garages_statics_5)
#undef EXTV

// ---- statics (DWARF garages.h:299-320) ----
CGarage CGarages::aGarages[50];
uint32 CGarages::NumGarages;
uint32 CGarages::MessageStartTime;
uint32 CGarages::MessageEndTime;
char CGarages::MessageIDString[8];
int32 CGarages::MessageNumberInString;
int32 CGarages::MessageNumberInString2;
bool CGarages::PlayerInGarage;
bool CGarages::BombsAreFree;
bool CGarages::RespraysAreFree;
bool CGarages::NoResprays;
int32 CGarages::CarsCollected;
int32 CGarages::BankVansCollected;
int32 CGarages::PoliceCarsCollected;
uint32 CGarages::CarTypesCollected[4];
int32 CGarages::CrushedCarId;
bool CGarages::bCamShouldBeOutside;
uint32 CGarages::LastTimeHelpMessage;
int32 CGarages::LastGaragePlayerWasIn;
bool CGarages::bDebugDisplayGarages;
CStoredCar CGarages::aCarsInSafeHouse[20][4];

namespace {

template <typename T>
T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// CPlaceable position (matrix translation or simple transform).
CVector entityPos(const void* entity) {
    void* matrix = field<void*>(const_cast<void*>(entity), 0x18);
    return matrix ? field<CVector>(matrix, 0x30)
                  : field<CVector>(const_cast<void*>(entity), 0x8);
}

void clearStoredCarModelIndices() {
    for (auto& row : CGarages::aCarsInSafeHouse)
        for (auto& car : row)
            car.ModelIndex = 0;
}

// Type sets (TERAMATI bitmasks, type <= 45 checked by callers
// where the original does).
bool typeInMask(uint8 type, uint64 mask) {
    return ((1ULL << type) & mask) != 0;
}
constexpr uint64 kClosedTypes = 0x3FFF'FFFF'DFC2ULL; // restart/arrested
constexpr uint64 kHideoutTypes = 0x2781'FF07'0000ULL;

// Point in garage rectangle with margin (TERAMATI; the
// original duplicates this inline per function).
bool pointInGarage(const CGarage& g, const CVector& point, float margin) {
    if (point.z < g.BaseZ - margin || point.z > g.CeilingZ + margin)
        return false;
    float dx = point.x - g.BaseX;
    float dy = point.y - g.BaseY;
    float d1 = dy * g.Delta1Y + dx * g.Delta1X;
    if (d1 < -margin || d1 > g.Delta1Length + margin)
        return false;
    float d2 = dy * g.Delta2Y + dx * g.Delta2X;
    return d2 >= -margin && d2 <= g.Delta2Length + margin;
}

} // namespace

void CGarages::Init() {
    CrushedCarId = -1;
    LastGaragePlayerWasIn = -1;
    NumGarages = 0;
    MessageEndTime = 0;
    MessageStartTime = 0;
    PlayerInGarage = false;
    BombsAreFree = false;
    CarsCollected = 0;
    BankVansCollected = 0;
    PoliceCarsCollected = 0;
    for (uint32& collected : CarTypesCollected)
        collected = 0;
    LastTimeHelpMessage = 0;
    NoResprays = false;
    // Quirk (TERAMATI): RespraysAreFree, bCamShouldBeOutside,
    // bDebugDisplayGarages, MessageIDString and the message
    // numbers are NOT reset here.
    clearStoredCarModelIndices();
}

void CGarages::Shutdown() {
    NumGarages = 0;
    for (auto& garage : aGarages)
        ext_DoorAudioReset(&garage.m_DoorAudioEntity);
}

void CGarages::Init_AfterRestart() {
    for (uint32 i = 0; i < NumGarages; ++i) {
        CGarage& garage = aGarages[i];
        uint8 originalType = garage.OriginalType;
        garage.State = 0;
        garage.TimeOfNextEvent = 0;
        field<uint8>(&garage, 0x52) =
            static_cast<uint8>((field<uint8>(&garage, 0x52) & 0x39) | 0x40);
        garage.Type = originalType;
        if (originalType <= 45) {
            if (typeInMask(originalType, kClosedTypes)) {
                garage.State = 0;
                garage.Openness = 0.0f;
            } else if (typeInMask(originalType, 0x3C)) { // types 2..5
                garage.State = 1;
                garage.Openness = 1.0f;
            }
            // Quirk: types 0 and 13 keep their old Openness.
        }
        ext_DoorAudioReset(&garage.m_DoorAudioEntity);
    }
    NoResprays = false;
    clearStoredCarModelIndices();
}

void CGarages::Update() {
    if (ext_IsCoopGameGoingOn())
        return;
    bCamShouldBeOutside = false;
    ext_pOldToGarageWeAreIn =
        field<CGarage*>(ext_TheCamera, 0x7F0);
    field<CGarage*>(ext_TheCamera, 0x7F0) = nullptr;
    field<CGarage*>(ext_TheCamera, 0x7F8) = nullptr;
    // Quirk: fixed 50 slots, not NumGarages (TERAMATI).
    for (int32 i = 0; i < 50; ++i) {
        if (aGarages[i].Type != 0)
            aGarages[i].Update(i);
    }
    if ((CTimer::m_FrameCounter & 0xF) != 0xC)
        return;
    static int32 GarageToBeTidied; // 0x9869B8
    // Cycles 1..49; garage 0 is never tidied (quirk, TERAMATI
    // csinc wrap at > 49 back to 1).
    uint32 nextTidied = static_cast<uint32>(GarageToBeTidied + 1);
    GarageToBeTidied = static_cast<int32>(nextTidied > 49 ? 1 : nextTidied);
    CGarage& garage = aGarages[GarageToBeTidied];
    if (garage.Type == 0)
        return;
    CVector cameraPos = entityPos(ext_TheCamera);
    if (std::fabs(cameraPos.x - garage.MinX) > 40.0f ||
        std::fabs(cameraPos.y - garage.MinY) > 40.0f)
        garage.TidyUpGarage();
    else
        garage.TidyUpGarageClose();
}

int16 CGarages::AddOne(float x1, float y1, float z1, float x2, float y2,
                       float x3, float y3, float ceilingZ, uint8 type,
                       uint32 /*doorType*/, char* name, uint32 flags) {
    CGarage& garage = aGarages[NumGarages];
    // Bounding rectangle over the three corners plus the
    // fourth (x2+x3-x1, y2+y3-y1) (TERAMATI fminnm/fmaxnm
    // order; NaN behaviour follows the hardware ops).
    float fourthX = x2 + x3 - x1;
    float fourthY = y2 + y3 - y1;
    garage.MinX = std::fmin(std::fmin(std::fmin(x1, x2), x3), fourthX);
    garage.MaxX = std::fmax(std::fmax(std::fmax(x1, x2), x3), fourthX);
    garage.MinY = std::fmin(std::fmin(std::fmin(y1, y2), y3), fourthY);
    garage.MaxY = std::fmax(std::fmax(std::fmax(y1, y2), y3), fourthY);
    float delta1X = x2 - x1;
    float delta1Y = y2 - y1;
    float delta2X = x3 - x1;
    float delta2Y = y3 - y1;
    garage.Delta1Length = std::sqrt(delta1X * delta1X + delta1Y * delta1Y);
    garage.Delta2Length = std::sqrt(delta2X * delta2X + delta2Y * delta2Y);
    garage.Type = type;
    garage.OriginalType = type;
    std::strncpy(garage.Name, name, 7);
    garage.BaseX = x1;
    garage.BaseY = y1;
    garage.BaseZ = z1;
    garage.Delta1X = delta1X / garage.Delta1Length;
    garage.Delta1Y = delta1Y / garage.Delta1Length;
    garage.Delta2X = delta2X / garage.Delta2Length;
    garage.Delta2Y = delta2Y / garage.Delta2Length;
    garage.CeilingZ = ceilingZ;
    int16 index = static_cast<int16>(NumGarages);
    ++NumGarages;
    // Only flag bits 3/4/5 are touched; the rest of the Flags
    // byte keeps whatever was in the slot (quirk, TERAMATI).
    uint8& flagByte = field<uint8>(&garage, 0x52);
    flagByte = static_cast<uint8>((flagByte & ~0x08) |
                                  (flags & 1 ? 0x08 : 0));
    flagByte = static_cast<uint8>((flagByte & ~0x10) |
                                  (flags & 2 ? 0x10 : 0));
    flagByte = static_cast<uint8>((flagByte & ~0x20) |
                                  (flags & 4 ? 0x20 : 0));
    return index;
}

int16 CGarages::FindGarageIndex(char* name) {
    for (uint32 i = 0; i < NumGarages; ++i) {
        if (strcasecmp(name, aGarages[i].Name) == 0)
            return static_cast<int16>(i);
    }
    return -1;
}

void CGarages::ChangeGarageType(int16 index, uint8 type, uint32 /*flags*/) {
    CGarage& garage = aGarages[index];
    garage.Type = type;
    if (type >= 2 && type <= 5) {
        if (garage.State != 0)
            return;
        garage.State = 1;
        garage.Openness = 1.0f;
    } else if (type != 43) {
        garage.State = 0;
        garage.Openness = 0.0f;
    }
    // Type 43: State/Openness untouched (TERAMATI).
}

bool CGarages::IsCarSprayable(CVehicle* vehicle) {
    if (field<float>(vehicle, 0x634) < 250.0f) // health
        return false;
    if (ext_VehicleIsLawEnforcement(vehicle))
        return false;
    if (field<int32>(vehicle, 0x738) == 10)
        return false;
    int32 modelIndex = field<int16>(vehicle, 0x32);
    uint32 offset = static_cast<uint32>(modelIndex - 407);
    if (offset > 30)
        return true;
    // Models 407/416/431/437 are not sprayable (TERAMATI mask).
    return (0x3EFF'FDFEu >> offset) & 1;
}

void CGarages::TriggerMessage(char* id, int16 number1, uint16 duration,
                              int16 number2) {
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (std::strcmp(id, MessageIDString) == 0 &&
        now >= MessageStartTime && now <= MessageEndTime) {
        if (now - MessageStartTime < 501)
            return;
        now -= 500; // retrigger: shift the window back (quirk)
    } else {
        std::strcpy(MessageIDString, id);
    }
    MessageStartTime = now;
    MessageEndTime = now + duration;
    MessageNumberInString = number1;
    MessageNumberInString2 = number2;
}

void CGarages::PrintMessages() {
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now < MessageStartTime || now >= MessageEndTime) {
        MessageIDString[0] = '\0';
        return;
    }
    // RsGlobal +0x8 width, +0xC height (int32, TERAMATI).
    float width = static_cast<float>(field<int32>(ext_RsGlobal, 0x8));
    float height = static_cast<float>(field<int32>(ext_RsGlobal, 0xC));
    CFont::SetScale(height / 448.0f * 1.4f);
    CFont::SetProportional(1);
    CFont::SetBackground(0, 0);
    CFont::SetCentreSize(width + width / -640.0f * 230.0f);
    CFont::SetOrientation(0);
    CFont::SetFontStyle(2);
    // No CRGBA default ctor/dtor calls in the original
    // (TERAMATI); raw storage + placement construction.
    alignas(CRGBA) uint8 colourStorage[sizeof(CRGBA)];
    CRGBA& colour = reinterpret_cast<CRGBA&>(colourStorage);
    ext_HudColoursGetRGBA(&colour, ext_HudColour, 3);
    ext_FontSetColor(&colour);
    CFont::SetEdge(2);
    alignas(CRGBA) uint8 dropStorage[sizeof(CRGBA)];
    ext_FontSetDropColor(new (dropStorage) CRGBA(0, 0, 0, 255));
    uint16* text;
    if (MessageNumberInString2 >= 0) {
        ext_InsertNumberInString(ext_TextGet(ext_TheText, MessageIDString),
                                 MessageNumberInString,
                                 MessageNumberInString2, -1, -1, -1, -1,
                                 ext_gGxtString);
        text = ext_gGxtString;
    } else if (MessageNumberInString >= 0) {
        ext_InsertNumberInString(ext_TextGet(ext_TheText, MessageIDString),
                                 MessageNumberInString, -1, -1, -1, -1,
                                 -1, ext_gGxtString);
        text = ext_gGxtString;
    } else {
        text = ext_TextGet(ext_TheText, MessageIDString);
    }
    CFont::PrintString(static_cast<float>(field<int32>(ext_RsGlobal, 0x8) / 2), height / 448.0f * 155.0f, text);
}

void CGarages::SetTargetCarForMissionGarage(int16 index, CAutomobile* car) {
    CGarage& garage = aGarages[index];
    garage.pCarToCollect = car;
    if (!car)
        return;
    ext_RegisterReference(
        reinterpret_cast<CEntity*>(car),
        reinterpret_cast<CEntity**>(static_cast<uint8*>(
                                        static_cast<void*>(&garage)) +
                                    0x40));
    if (garage.State == 5)
        garage.State = 0;
}

bool CGarages::HasCarBeenDroppedOffYet(int16 index) {
    return aGarages[index].State == 5;
}

void CGarages::DeActivateGarage(int16 index) {
    aGarages[index].Flags.bDeActivated = 1;
}

void CGarages::ActivateGarage(int16 index) {
    CGarage& garage = aGarages[index];
    garage.Flags.bDeActivated = 0;
    if (garage.Type == 11 && garage.State == 0)
        garage.State = 3;
}

bool CGarages::IsGarageOpen(int16 index) {
    uint8 state = aGarages[index].State;
    return state == 1 || state == 4;
}

bool CGarages::IsGarageClosed(int16 index) {
    return aGarages[index].State == 0;
}

bool CGarages::HasResprayHappened(int16 index) {
    CGarage& garage = aGarages[index];
    bool happened = garage.Flags.bResprayHappened;
    garage.Flags.bResprayHappened = 0; // read-and-clear (TERAMATI)
    return happened;
}

bool CGarages::IsThisCarWithinGarageArea(int16 index, CEntity* entity) {
    return aGarages[index].IsEntityEntirelyInside3D(entity, 0.0f);
}

bool CGarages::IsPointInAGarageCameraZone(CVector point) {
    // Every non-zero type is tested; the original's duplicated
    // type 8..10/22 branch is byte-identical logic (TERAMATI).
    for (const auto& garage : aGarages) {
        if (garage.Type != 0 && pointInGarage(garage, point, 0.5f))
            return true;
    }
    return false;
}

bool CGarages::CameraShouldBeOutside() {
    return bCamShouldBeOutside;
}

void CGarages::GivePlayerDetonator() {
    void* ped = ext_FindPlayerPed(-1);
    void* weaponInfo = ext_GetWeaponInfo(40, 1);
    int32 slot = field<int32>(weaponInfo, 0x14);
    ext_PedGiveWeapon(ped, 40, 1, true);
    field<int32>(static_cast<uint8*>(ped) + slot * 32, 0x734) = 0;
    field<uint8>(field<void*>(ped, 0x540), 0x2C) =
        static_cast<uint8>(slot);
    if (field<int32>(ped, 0x8D0) != 55)
        field<int32>(ped, 0x8D0) = 40;
}

float CGarages::FindDoorHeightForMI(uint32 modelIndex) {
    void* colModel = field<void*>(ext_ms_modelInfoPtrs[modelIndex], 0x30);
    return field<float>(colModel, 0x14) - field<float>(colModel, 0x8) -
           0.1f;
}

void CGarages::PlayerArrestedOrDied() {
    for (auto& garage : aGarages) {
        uint8 type = garage.Type;
        if (type > 45)
            continue;
        if (typeInMask(type, kClosedTypes)) {
            if (garage.State >= 1 && garage.State <= 3)
                garage.State = 2;
        } else if (typeInMask(type, 0x203C)) { // types 2..5, 13
            if (garage.State <= 3 && garage.State != 1)
                garage.State = 3;
        }
    }
    MessageEndTime = 0;
    MessageStartTime = 0;
}

int32 CGarages::FindSafeHouseIndexForGarageType(int32 type) {
    static const int8 kIndex[29] = {
        1, 2, 0, 0, 0, 0, 0, 3, 4, 5, 6, 7, 8, 9, 10,
        11, 12, 13, 14, 0, 0, 0, 15, 16, 17, 18, 0, 0, 19,
    };
    if (type < 17 || type > 45)
        return 0;
    return kIndex[type - 17];
}

int32 CGarages::CountCarsInHideoutGarage(uint8 type) {
    // Out-of-range types count row 0 (quirk, TERAMATI).
    const auto& row = aCarsInSafeHouse[FindSafeHouseIndexForGarageType(type)];
    int32 count = 0;
    for (const auto& car : row)
        count += car.ModelIndex != 0;
    return count;
}

void CGarages::CloseHideOutGaragesBeforeSave() {
    for (auto& garage : aGarages) {
        if (garage.Type > 45 || !typeInMask(garage.Type, kHideoutTypes) ||
            garage.State == 0)
            continue;
        garage.State = 0;
        garage.StoreAndRemoveCarsForThisHideOut(
            aCarsInSafeHouse[FindSafeHouseIndexForGarageType(garage.Type)],
            4);
        garage.RemoveCarsBlockingDoorNotInside();
        garage.Openness = 0.0f;
    }
}

void CGarages::StopCarFromBlowingUp(CAutomobile* car) {
    field<int32>(car, 0xB00) = 0;
    float& health = field<float>(car, 0x634);
    health = std::fmax(health, 300.0f);
    void* damageManager = static_cast<uint8*>(static_cast<void*>(car)) + 0x758;
    uint32 status = ext_GetEngineStatus(damageManager);
    // Quirk: below 275 it sets 275, otherwise it re-reads and
    // sets the same status back (TERAMATI double call).
    ext_SetEngineStatus(damageManager,
                        status < 275 ? 275 : ext_GetEngineStatus(damageManager));
}

bool CGarages::IsPointWithinHideOutGarage(CVector& point) {
    for (const auto& garage : aGarages) {
        if (garage.Type <= 45 && typeInMask(garage.Type, kHideoutTypes) &&
            pointInGarage(garage, point, 0.0f))
            return true;
    }
    return false;
}

bool CGarages::IsPointWithinAnyGarage(CVector& point) {
    for (const auto& garage : aGarages) {
        if (garage.Type != 0 && pointInGarage(garage, point, 0.0f))
            return true;
    }
    return false;
}

int32 CGarages::FindGarageForObject(CObject* object) {
    if (NumGarages == 0)
        return -1;
    CVector pos = entityPos(object);
    float bestDistance = 99999.9f;
    int32 bestIndex = -1;
    for (uint32 i = 0; i < NumGarages; ++i) {
        const CGarage& garage = aGarages[i];
        if (!pointInGarage(garage, pos, 7.0f))
            continue;
        float halfDelta1 = garage.Delta1Length * 0.5f;
        float halfDelta2 = garage.Delta2Length * 0.5f;
        CVector centre(garage.BaseX + garage.Delta1X * halfDelta1 +
                           garage.Delta2X * halfDelta2,
                       garage.BaseY + garage.Delta1Y * halfDelta1 +
                           garage.Delta2Y * halfDelta2,
                       garage.BaseZ);
        float dx = pos.x - centre.x;
        float dy = pos.y - centre.y;
        float dz = pos.z - centre.z;
        float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (distance < bestDistance)
            bestIndex = static_cast<int32>(i);
        bestDistance = std::fmin(distance, bestDistance);
    }
    return bestIndex;
}

void CGarages::StoreCarInNearestImpoundingGarage(CVehicle* vehicle) {
    float bestDistance = 99999.9f;
    int32 bestIndex = -1;
    CVector pos = entityPos(vehicle);
    for (uint32 i = 0; i < NumGarages; ++i) {
        const CGarage& garage = aGarages[i];
        if (garage.Type < 33 || garage.Type > 35)
            continue;
        float dx = pos.x - garage.BaseX;
        float dy = pos.y - garage.BaseY;
        float distance = std::sqrt(dx * dx + dy * dy);
        if (distance < bestDistance)
            bestIndex = static_cast<int32>(i);
        bestDistance = std::fmin(distance, bestDistance);
    }
    if (bestIndex < 0)
        return;
    auto& row = aCarsInSafeHouse[FindSafeHouseIndexForGarageType(
        aGarages[bestIndex].Type)];
    // Only the first three slots are counted/used (quirk).
    int32 count = (row[0].ModelIndex != 0) + (row[1].ModelIndex != 0) +
                  (row[2].ModelIndex != 0);
    if (count == 3) {
        row[0] = row[1];
        row[1] = row[2];
        count = 2;
    }
    row[count].StoreCar(vehicle);
}

bool CGarages::IsModelIndexADoor(int32 modelIndex) {
    if (modelIndex < 0)
        return false;
    void* modelInfo = ext_ms_modelInfoPtrs[modelIndex];
    if (!modelInfo)
        return false;
    // Virtual GetColModel (vtable +0x10), called twice in the
    // original: once for the null check, once for the flags.
    using GetColModel = void* (*)(void*);
    auto getColModel = reinterpret_cast<GetColModel>(
        field<void**>(modelInfo, 0)[2]);
    if (!getColModel(modelInfo))
        return false;
    void* colModel = getColModel(modelInfo);
    return (field<uint16>(colModel, 0x2C) & 0x7800) == 0x3800;
}

void CGarages::AllRespraysCloseOrOpen(bool close) {
    for (uint32 i = 0; i < NumGarages; ++i) {
        if (aGarages[i].Type == 5)
            aGarages[i].State = close ? 1 : 0;
    }
}

namespace {

// CSaveGarage record (0x50, TERAMATI from Save/Load field
// shuffling; the owning CSaveGarage class is a separate
// ledger class, so this stays file-local to avoid a
// definition conflict when it lands).
struct SaveGarageRecord {
    uint8 Type;         // 0x00
    uint8 State;        // 0x01
    uint8 Flags;        // 0x02
    uint8 m_pad;        // 0x03, never written by Save (quirk)
    float BaseX;        // 0x04
    float BaseY;        // 0x08
    float BaseZ;        // 0x0C
    float Delta1X;      // 0x10
    float Delta1Y;      // 0x14
    float Delta2X;      // 0x18
    float Delta2Y;      // 0x1C
    float CeilingZ;     // 0x20
    float Delta1Length; // 0x24
    float Delta2Length; // 0x28
    float MinX;         // 0x2C
    float MaxX;         // 0x30
    float MinY;         // 0x34
    float MaxY;         // 0x38
    float Openness;     // 0x3C
    uint32 TimeOfNextEvent; // 0x40
    char Name[8];       // 0x44
    uint8 OriginalType; // 0x4C
    // 0x4D..0x4F tail padding
};
VALIDATE_SIZE(SaveGarageRecord, 0x50);
VALIDATE_OFFSET(SaveGarageRecord, BaseX, 0x4);
VALIDATE_OFFSET(SaveGarageRecord, Openness, 0x3C);
VALIDATE_OFFSET(SaveGarageRecord, Name, 0x44);
VALIDATE_OFFSET(SaveGarageRecord, OriginalType, 0x4C);

// Original pattern: malloc, copy, save, free (TERAMATI).
void saveCopy(const void* data, int32 size) {
    void* buffer = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(buffer, data, static_cast<std::size_t>(size));
    ext_SaveData(buffer, size);
    std::free(buffer);
}
template <typename T>
void saveValue(const T& value) {
    saveCopy(&value, static_cast<int32>(sizeof(T)));
}
template <typename T>
void loadValue(T& value) {
    ext_LoadData(&value, static_cast<int32>(sizeof(T)));
}

} // namespace

bool CGarages::Save() {
    CloseHideOutGaragesBeforeSave();
    saveValue(NumGarages);
    ext_SaveData(&BombsAreFree, 1);
    ext_SaveData(&RespraysAreFree, 1);
    ext_SaveData(&NoResprays, 1);
    saveValue(CarsCollected);
    saveValue(BankVansCollected);
    saveValue(PoliceCarsCollected);
    for (uint32 collected : CarTypesCollected)
        saveValue(collected);
    saveValue(LastTimeHelpMessage);
    // Column-major over aCarsInSafeHouse[20][4] (TERAMATI).
    for (int32 column = 0; column < 4; ++column)
        for (int32 row = 0; row < 20; ++row)
            saveValue(aCarsInSafeHouse[row][column]);
    for (uint32 i = 0; i < NumGarages; ++i) {
        const CGarage& garage = aGarages[i];
        SaveGarageRecord record;
        record.Type = garage.Type;
        record.State = garage.State;
        record.Flags = field<uint8>(const_cast<CGarage*>(&garage), 0x52);
        record.BaseX = garage.BaseX;
        record.BaseY = garage.BaseY;
        record.BaseZ = garage.BaseZ;
        record.Delta1X = garage.Delta1X;
        record.Delta1Y = garage.Delta1Y;
        record.Delta2X = garage.Delta2X;
        record.Delta2Y = garage.Delta2Y;
        record.CeilingZ = garage.CeilingZ;
        record.Delta1Length = garage.Delta1Length;
        record.Delta2Length = garage.Delta2Length;
        record.MinX = garage.MinX;
        record.MaxX = garage.MaxX;
        record.MinY = garage.MinY;
        record.MaxY = garage.MaxY;
        record.Openness = garage.Openness;
        record.TimeOfNextEvent = garage.TimeOfNextEvent;
        std::strcpy(record.Name, garage.Name);
        record.OriginalType = garage.OriginalType;
        saveValue(record);
    }
    return true;
}

bool CGarages::Load() {
    CloseHideOutGaragesBeforeSave();
    loadValue(NumGarages);
    ext_LoadData(&BombsAreFree, 1);
    ext_LoadData(&RespraysAreFree, 1);
    ext_LoadData(&NoResprays, 1);
    loadValue(CarsCollected);
    loadValue(BankVansCollected);
    loadValue(PoliceCarsCollected);
    for (uint32& collected : CarTypesCollected)
        loadValue(collected);
    loadValue(LastTimeHelpMessage);
    for (int32 column = 0; column < 4; ++column)
        for (int32 row = 0; row < 20; ++row)
            loadValue(aCarsInSafeHouse[row][column]);
    for (uint32 i = 0; i < NumGarages; ++i) {
        CGarage& garage = aGarages[i];
        SaveGarageRecord record;
        loadValue(record);
        garage.Type = record.Type;
        garage.State = record.State;
        field<uint8>(&garage, 0x52) = record.Flags;
        garage.BaseX = record.BaseX;
        garage.BaseY = record.BaseY;
        garage.BaseZ = record.BaseZ;
        garage.Delta1X = record.Delta1X;
        garage.Delta1Y = record.Delta1Y;
        garage.Delta2X = record.Delta2X;
        garage.Delta2Y = record.Delta2Y;
        garage.CeilingZ = record.CeilingZ;
        garage.Delta1Length = record.Delta1Length;
        garage.Delta2Length = record.Delta2Length;
        garage.MinX = record.MinX;
        garage.MaxX = record.MaxX;
        garage.MinY = record.MinY;
        garage.MaxY = record.MaxY;
        garage.Openness = record.Openness;
        garage.TimeOfNextEvent = record.TimeOfNextEvent;
        garage.pCarToCollect = nullptr;
        std::strcpy(garage.Name, record.Name);
        garage.OriginalType = record.OriginalType;
    }
    MessageEndTime = 0;
    MessageStartTime = 0;
    bCamShouldBeOutside = false;
    return true;
}
