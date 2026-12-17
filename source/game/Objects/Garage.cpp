// CGarage — see Garage.h. Reimplemented from the arm64
// disassembly of the locked target (0x3D40C0..0x3DA4C8).
// Status: reversed, NOT verified on device.
//
// Repeated original patterns, kept as helpers (TERAMATI):
// - Entity position: matrix translation (entity+0x18 matrix,
//   +0x30) when allocated, else simple transform (entity+0x8).
// - Pool scans run from the last slot downwards; a negative
//   byteMap entry means free. Vehicle scans in TidyUpGarage /
//   TidyUpGarageClose stop at slot 1, the others include
//   slot 0 (quirk kept per function).
// - Collision spheres: GetColModel()->m_pColData (+0x30),
//   m_nNoOfSpheres int16 at +0, m_pSphereArray at +8, sphere
//   stride 0x14, centre at +0, radius at +0xC. Several
//   functions dereference m_pColData unchecked (quirk kept).
// - FindPlayerVehicle(-1, false) / FindPlayerPed(-1) /
//   FindPlayerCoors(-1) are called repeatedly in the original
//   instead of caching; the helpers below do the same where
//   the original does, so observable call order is preserved.

#include "Garage.h"

#include "../Core/Stats.h" // CStats
#include "../Core/Timer.h" // CTimer
#include "../Maths/Maths.h" // CrossProduct

#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <cstring>


// ---- external functions (asm labels, original mangling) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args asm(mangled)
EXT(CVehicle*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib", (int32, bool));
EXT(CPed*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(CVector, ext_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32));
EXT(void*, ext_FindPlayerWanted, "_Z16FindPlayerWantedi", (int32));
EXT(void, ext_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (CEntity*));
EXT(void, ext_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity", (CEntity*));
EXT(void, ext_FindObjectsIntersectingCube,
    "_ZN6CWorld27FindObjectsIntersectingCubeERK7CVectorS2_PssPP7CEntitybbbbb",
    (const CVector&, const CVector&, int16*, int16, CEntity**,
     bool, bool, bool, bool, bool));
EXT(void, ext_CallOffChaseForArea, "_ZN6CWorld19CallOffChaseForAreaEffff",
    (float, float, float, float));
EXT(void*, ext_GetColModel, "_ZN7CEntity11GetColModelEv", (CEntity*));
EXT(void, ext_AllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv", (CEntity*));
EXT(void, ext_UpdateMatrix, "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
    (const void*, void*));
EXT(CVector, ext_MatrixTimesVector, "_ZmlRK7CMatrixRK7CVector",
    (const void*, const CVector&));
EXT(void, ext_DoorAudioEvent,
    "_ZN18CAEDoorAudioEntity13AddAudioEventEiR7CVectorff",
    (CAEDoorAudioEntity*, int32, CVector&, float, float));
EXT(void*, ext_PadGetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(uint16*, ext_TextGet, "_ZN5CText3GetEPKc", (void*, const char*));
EXT(void, ext_HudSetHelpMessage,
    "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
    (const char*, uint16*, bool, bool, bool, uint32));
EXT(void, ext_StreamingRequestModel, "_ZN10CStreaming12RequestModelEii",
    (int32, int32));
EXT(bool, ext_VehicleCanBeDeleted, "_ZNK8CVehicle12CanBeDeletedEv",
    (const CVehicle*));
EXT(int32, ext_VehicleAppearance, "_ZNK8CVehicle20GetVehicleAppearanceEv",
    (const CVehicle*));
EXT(bool, ext_VehicleIsLawEnforcement,
    "_ZNK8CVehicle23IsLawEnforcementVehicleEv", (const CVehicle*));
EXT(int32, ext_VehicleGetRemapIndex, "_ZN8CVehicle13GetRemapIndexEv",
    (CVehicle*));
EXT(void, ext_VehicleSetRemap, "_ZN8CVehicle8SetRemapEi", (CVehicle*, int32));
EXT(void, ext_AutomobilePlaceOnRoad, "_ZN11CAutomobile19PlaceOnRoadProperlyEv",
    (CVehicle*));
EXT(void, ext_BikePlaceOnRoad, "_ZN5CBike19PlaceOnRoadProperlyEv",
    (CVehicle*));
EXT(void*, ext_FindActiveTaskByType,
    "_ZNK12CTaskManager20FindActiveTaskByTypeEi", (const void*, int32));
EXT(void, ext_CancelPlayerEnteringCars,
    "_ZN11CPlayerInfo24CancelPlayerEnteringCarsEP8CVehicle",
    (void*, CVehicle*));
EXT(void, ext_ClearWantedLevel,
    "_ZN7CWanted29ClearWantedLevelAndGoOnParoleEv", (void*));
EXT(void*, ext_GetWeaponInfo, "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (int32, int8));
EXT(void, ext_PedGiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
    (CPed*, int32, uint32, bool));
EXT(void, ext_ChooseVehicleColour,
    "_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i",
    (void*, uint8&, uint8&, uint8&, uint8&, int32));
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
    (void*, float, float, float, float, float, float, float));
EXT(void, ext_FxAddParticle,
    "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (void*, CVector*, CVector*, float, void*, float, float, float, uint8));
EXT(void, ext_DestroyVehicleAndDriverAndPassengers,
    "_Z36DestroyVehicleAndDriverAndPassengersP8CVehicle", (CVehicle*));
EXT(int32, ext_CountCarsInHideoutGarage,
    "_ZN8CGarages24CountCarsInHideoutGarageEh", (uint8));
#undef EXT

// ---- external variables (asm labels) ----
#define EXTV(type, name, mangled) extern type name asm(mangled)
EXTV(void*, ext_ms_pVehiclePool, "_ZN6CPools15ms_pVehiclePoolE");
EXTV(void*, ext_ms_pPedPool, "_ZN6CPools11ms_pPedPoolE");
EXTV(void*, ext_ms_pObjectPool, "_ZN6CPools14ms_pObjectPoolE");
EXTV(void**, ext_ms_modelInfoPtrs, "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(uint8*, ext_mod_HandlingManager, "mod_HandlingManager");
EXTV(CGarage*, ext_aGarages, "_ZN8CGarages8aGaragesE");
EXTV(CStoredCar*, ext_aCarsInSafeHouse, "_ZN8CGarages16aCarsInSafeHouseE");
EXTV(char*, ext_MessageIDString, "_ZN8CGarages15MessageIDStringE");
EXTV(uint32, ext_MessageStartTime, "_ZN8CGarages16MessageStartTimeE");
EXTV(uint32, ext_MessageEndTime, "_ZN8CGarages14MessageEndTimeE");
EXTV(int32, ext_MessageNumberInString, "_ZN8CGarages21MessageNumberInStringE");
EXTV(int32, ext_MessageNumberInString2, "_ZN8CGarages22MessageNumberInString2E");
EXTV(uint32, ext_LastTimeHelpMessage, "_ZN8CGarages19LastTimeHelpMessageE");
EXTV(int32, ext_LastGaragePlayerWasIn, "_ZN8CGarages21LastGaragePlayerWasInE");
EXTV(bool, ext_bCamShouldBeOutside, "_ZN8CGarages19bCamShouldBeOutsideE");
EXTV(bool, ext_RespraysAreFree, "_ZN8CGarages15RespraysAreFreeE");
EXTV(bool, ext_NoResprays, "_ZN8CGarages10NoRespraysE");
EXTV(bool, ext_BombsAreFree, "_ZN8CGarages12BombsAreFreeE");
EXTV(uint8*, ext_Players, "_ZN6CWorld7PlayersE");
EXTV(uint8, ext_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
EXTV(uint8*, ext_ms_aInfoForModel, "_ZN10CStreaming16ms_aInfoForModelE");
EXTV(uint8*, ext_ms_vehicleColourTable,
     "_ZN17CVehicleModelInfo21ms_vehicleColourTableE");
EXTV(void*, ext_g_fx, "g_fx");
EXTV(uint8, ext_AudioEngine, "AudioEngine");
EXTV(uint8, ext_TheCamera[0x1000], "TheCamera");
EXTV(uint8, ext_TheText[0x1000], "TheText");
#undef EXTV

namespace {

// Field access on not-yet-reversed structs, by DWARF/disasm
// offset (TERAMATI; see header notes for the owning classes).
template <typename T>
T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        const_cast<uint8*>(static_cast<const uint8*>(base)) + offset);
}

// CPlaceable position (matrix translation or simple transform).
CVector& entityPos(CEntity* entity) {
    void* matrix = field<void*>(entity, 0x18);
    return matrix ? field<CVector>(matrix, 0x30)
                  : field<CVector>(entity, 0x8);
}

// GetMatrix(): allocate + update when missing (inlined in the
// original at every use).
void* entityMatrix(CEntity* entity) {
    void* matrix = field<void*>(entity, 0x18);
    if (!matrix) {
        ext_AllocateMatrix(entity);
        ext_UpdateMatrix(&field<uint8>(entity, 0x8),
                         field<void*>(entity, 0x18));
        matrix = field<void*>(entity, 0x18);
    }
    return matrix;
}

// Collision spheres of an entity (unchecked m_pColData, as in
// the original).
struct Spheres {
    void* data; // CCollisionData*
    int16 count() const { return field<int16>(data, 0x0); }
    uint8* array() const { return field<uint8*>(data, 0x8); }
};
Spheres entitySpheres(CEntity* entity) {
    void* colModel = ext_GetColModel(entity);
    return {field<void*>(colModel, 0x30)};
}

// Pool layout: m_pObjects +0, m_byteMap +8, m_nSize +0x10.
struct Pool {
    uint8* objects;
    int8* byteMap;
    int32 size;
    explicit Pool(void* pool)
        : objects(field<uint8*>(pool, 0x0)),
          byteMap(field<int8*>(pool, 0x8)),
          size(field<int32>(pool, 0x10)) {}
    // Slot i, or nullptr when free. The original also compares
    // the slot pointer itself against null (kept).
    uint8* slot(int32 i, int32 stride) const {
        if (byteMap[i] < 0)
            return nullptr;
        uint8* obj = objects + i * stride;
        return obj ? obj : nullptr;
    }
};

constexpr int32 kVehicleStride = 0xC68;
constexpr int32 kPedStride = 0x9C8;
constexpr int32 kObjectStride = 0x220;

// delete through vtable slot 1 (deleting destructor), as the
// original does after CWorld::Remove.
void deleteEntity(CEntity* entity) {
    using Dtor = void (*)(CEntity*);
    void** vtable = field<void**>(entity, 0x0);
    reinterpret_cast<Dtor>(vtable[1])(entity);
}

CVehicle* playerVehicle() { return ext_FindPlayerVehicle(-1, false); }
CPed* playerPed() { return ext_FindPlayerPed(-1); }
CEntity* playerEntity() {
    // Original calls FindPlayerVehicle twice on this path.
    return playerVehicle() ? reinterpret_cast<CEntity*>(playerVehicle())
                           : reinterpret_cast<CEntity*>(playerPed());
}

float distRectSquared(const CGarage& g, float x, float y) {
    float dx = 0.0f;
    if (g.MinX > x)
        dx = x - g.MinX;
    else if (g.MaxX < x)
        dx = x - g.MaxX;
    float dy = 0.0f;
    if (g.MinY > y)
        dy = y - g.MinY;
    else if (g.MaxY < y)
        dy = y - g.MaxY;
    return dx * dx + dy * dy;
}

// Squared 2D distance from the rectangle centre; the original
// computes it as (pos-centre) dotted with itself via two
// FindPlayerCoors calls, hence the repeated call shape at the
// call sites that use playerCoorsCentreDistSq().
float centreDistSq(const CGarage& g, float x, float y) {
    float dx = x - (g.MinX + g.MaxX) * 0.5f;
    float dy = y - (g.MinY + g.MaxY) * 0.5f;
    return dx * dx + dy * dy;
}

// Safehouse slot index per garage Type (table at 0x740990 in
// the original, int64 entries for Type 17..45; 0 outside).
int32 safeHouseIndex(uint8 type) {
    static const int8 kIndex[29] = {
        1, 2, 0, 0, 0, 0, 0, 3, 4, 5, 6, 7, 8, 9, 10,
        11, 12, 13, 14, 0, 0, 0, 15, 16, 17, 18, 0, 0, 19,
    };
    if (type < 17 || type > 45)
        return 0;
    return kIndex[type - 17];
}

// CGarages message banner (inlined TriggerMessage shape,
// TERAMATI): if the same message is already showing and not
// expired, only the start time is shifted back by 500ms once
// it is older than 500ms; otherwise the message is (re)set
// with a 4000ms window. Returns nothing; callers set State /
// play sounds themselves where the original does.
void triggerMessage(const char* id) {
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (std::strcmp(id, ext_MessageIDString) == 0) {
        uint32 age = now - ext_MessageStartTime;
        if (age < 0x80000000u && now <= ext_MessageEndTime) {
            if (age < 501)
                return;
            now -= 500;
        }
    }
    std::strcpy(ext_MessageIDString, id);
    ext_MessageStartTime = now;
    ext_MessageEndTime = now + 4000;
    ext_MessageNumberInString = -1;
    ext_MessageNumberInString2 = -1;
}

void reportFrontend(int32 event) {
    reinterpret_cast<CAudioEngine*>(&ext_AudioEngine)
        ->ReportFrontendAudioEvent(event, 0.0f, 1.0f);
}

// Disable player controls (pad flag bit 2 set, wanted flag
// bit 1 set) — repeated shape in Update.
void disableControls() {
    void* pad = ext_PadGetPad(0);
    field<uint16>(pad, 0x110) |= 0x4;
    field<uint8>(ext_FindPlayerWanted(-1), 0x1E) |= 0x2;
}
void enableControls() {
    void* pad = ext_PadGetPad(0);
    field<uint16>(pad, 0x110) &= static_cast<uint16>(~0x4);
}

} // namespace

// 0x3D40C0
void CGarage::InitDoorsAtStart() {
    State = 0;
    TimeOfNextEvent = 0;
    // Keep bClosingEmpty/bRotatyDoor/bInvertRotation/
    // bLeaveCameraAlone, clear the rest, set collision on.
    uint8 flags = static_cast<uint8>(
        (field<uint8>(this, 0x52) & 0x39) | 0x40);
    field<uint8>(this, 0x52) = flags;
    if (Type > 45)
        return;
    // Type sets TERAMATI from the bit masks in the disassembly.
    static const uint64 kClosedTypes = 0x00003FFFFFFFDFC2ull;
    if ((kClosedTypes >> Type) & 1) {
        State = 0;
        Openness = 0.0f;
    } else if ((0x3Cull >> Type) & 1) { // Types 2,3,4,5
        State = 1;
        Openness = 1.0f;
    }
}

// 0x3D9884: State 0/2/5 -> 3 (opening).
void CGarage::OpenThisGarage() {
    if (State <= 5 && ((0x25u >> State) & 1))
        State = 3;
}

// 0x3D98B0: State 1/3 -> 2 (closing).
void CGarage::CloseThisGarage() {
    if ((State | 2) == 3)
        State = 2;
}

// 0x3D8280
int32 CGarage::FindMaxNumStoredCarsForGarage() {
    return Type == 16 ? 2 : 4;
}

// 0x3D7A94
float CGarage::CalcDistToGarageRectangleSquared(float x, float y) {
    return distRectSquared(*this, x, y);
}

// 0x3D929C
bool CGarage::IsPointInsideGarage(CVector point) {
    return IsPointInsideGarage(point, 0.0f);
}

// 0x3D8F00. The margin expands the box on every side.
bool CGarage::IsPointInsideGarage(CVector point, float margin) {
    if (point.z < BaseZ - margin || point.z > CeilingZ + margin)
        return false;
    float dx = point.x - BaseX;
    float dy = point.y - BaseY;
    float along1 = dx * Delta1X + dy * Delta1Y;
    if (along1 < -margin || along1 > Delta1Length + margin)
        return false;
    float along2 = dx * Delta2X + dy * Delta2Y;
    return along2 >= -margin && along2 <= Delta2Length + margin;
}

// 0x3D7438. Margin expands the rectangle test but shrinks
// each sphere test by the sphere radius (r' = margin - r).
bool CGarage::IsEntityEntirelyInside3D(CEntity* entity, float margin) {
    CVector pos = entityPos(entity);
    if (pos.x < MinX - margin || pos.x > MaxX + margin ||
        pos.y < MinY - margin || pos.y > MaxY + margin ||
        pos.z < BaseZ - margin || pos.z > CeilingZ + margin)
        return false;
    Spheres spheres = entitySpheres(entity);
    if (!spheres.data || spheres.count() < 1)
        return true;
    for (int16 i = 0; i < spheres.count(); i++) {
        uint8* sphere = spheres.array() + i * 0x14;
        CVector centre = ext_MatrixTimesVector(
            entityMatrix(entity), field<CVector>(sphere, 0x0));
        float r = margin - field<float>(sphere, 0xC);
        if (!IsPointInsideGarage(centre, r))
            return false;
    }
    return true;
}

// 0x3D7600. No z test on the centre; sphere margin is
// radius + margin.
bool CGarage::IsEntityEntirelyOutside(CEntity* entity, float margin) {
    CVector pos = entityPos(entity);
    if (pos.x > MinX - margin && pos.x < MaxX + margin &&
        pos.y > MinY - margin && pos.y < MaxY + margin)
        return false;
    Spheres spheres = entitySpheres(entity);
    if (!spheres.data || spheres.count() < 1)
        return true;
    for (int16 i = 0; i < spheres.count(); i++) {
        uint8* sphere = spheres.array() + i * 0x14;
        CVector centre = ext_MatrixTimesVector(
            entityMatrix(entity), field<CVector>(sphere, 0x0));
        float r = field<float>(sphere, 0xC) + margin;
        if (IsPointInsideGarage(centre, r))
            return false;
    }
    return true;
}

// 0x3D7D90. Bound-sphere radius from the model info col model
// (+0x30 col model, +0x24 radius).
bool CGarage::IsEntityTouching3D(CEntity* entity) {
    void* modelInfo =
        ext_ms_modelInfoPtrs[field<int16>(entity, 0x32)];
    float radius = field<float>(field<void*>(modelInfo, 0x30), 0x24);
    CVector pos = entityPos(entity);
    if (pos.x < MinX - radius || pos.x > MaxX + radius ||
        pos.y < MinY - radius || pos.y > MaxY + radius ||
        pos.z < BaseZ - radius || pos.z > CeilingZ + radius)
        return false;
    Spheres spheres = entitySpheres(entity);
    if (spheres.count() < 1)
        return false;
    for (int16 i = 0; i < spheres.count(); i++) {
        uint8* sphere = spheres.array() + i * 0x14;
        CVector centre = ext_MatrixTimesVector(
            entityMatrix(entity), field<CVector>(sphere, 0x0));
        if (IsPointInsideGarage(centre, field<float>(sphere, 0xC)))
            return true;
    }
    return false;
}

// 0x3D8FF4
bool CGarage::EntityHasASphereWayOutsideGarage(CEntity* entity,
                                               float margin) {
    Spheres spheres = entitySpheres(entity);
    if (spheres.count() < 1)
        return false;
    for (int16 i = 0; i < spheres.count(); i++) {
        uint8* sphere = spheres.array() + i * 0x14;
        CVector centre = ext_MatrixTimesVector(
            entityMatrix(entity), field<CVector>(sphere, 0x0));
        float r = field<float>(sphere, 0xC) + margin;
        if (!IsPointInsideGarage(centre, r))
            return true;
    }
    return false;
}

// 0x3D7A38
bool CGarage::IsPlayerOutsideGarage(float margin) {
    return IsEntityEntirelyOutside(playerEntity(), margin);
}

// 0x3D8FA4
bool CGarage::IsPlayerEntirelyInsideGarage() {
    return IsEntityEntirelyInside3D(playerEntity(), 0.0f);
}

// 0x3D779C
bool CGarage::IsStaticPlayerCarEntirelyInside() {
    if (!playerVehicle())
        return false;
    int32 baseType = field<int32>(playerVehicle(), 0x734);
    if (baseType != 0 && baseType != 9)
        return false;
    // Player ped task 704 (in vehicle) must not be active.
    void* intelligence = field<void*>(playerPed(), 0x538);
    if (ext_FindActiveTaskByType(
            static_cast<uint8*>(intelligence) + 0x8, 704))
        return false;
    CVehicle* vehicle = playerVehicle();
    CVector pos = entityPos(reinterpret_cast<CEntity*>(vehicle));
    if (pos.x < MinX || pos.x > MaxX || pos.y < MinY || pos.y > MaxY)
        return false;
    CVector speed = field<CVector>(vehicle, 0x68);
    if (std::fabs(speed.x) > 0.01f || std::fabs(speed.y) > 0.01f ||
        std::fabs(speed.z) > 0.01f)
        return false;
    float speedSq = speed.x * speed.x + speed.y * speed.y +
                    speed.z * speed.z;
    if (speedSq > 0.0001f)
        return false;
    return IsEntityEntirelyInside3D(
        reinterpret_cast<CEntity*>(vehicle), 0.0f);
}

// 0x3D70D4. Two nearest door objects (m_Garage == this
// garage's index in aGarages, signed byte) to the garage
// centre, 2D distance. Quirk: an empty door2 slot is filled
// even when the object is farther than the recorded best2.
void CGarage::FindDoorsWithGarage(CObject** door1, CObject** door2) {
    *door1 = nullptr;
    *door2 = nullptr;
    Pool pool(ext_ms_pObjectPool);
    if (pool.size == 0)
        return;
    float centreX = BaseX + Delta1X * (Delta1Length * 0.5f) +
                    Delta2X * (Delta2Length * 0.5f);
    float centreY = BaseY + Delta1Y * (Delta1Length * 0.5f) +
                    Delta2Y * (Delta2Length * 0.5f);
    int8 garageIndex = static_cast<int8>(this - ext_aGarages);
    float best1 = 99999.9f;
    float best2 = 99999.9f;
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kObjectStride);
        if (!obj || field<int8>(obj, 0x1AB) != garageIndex)
            continue;
        CVector pos = entityPos(reinterpret_cast<CEntity*>(obj));
        float dx = centreX - pos.x;
        float dy = centreY - pos.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        CObject* object = reinterpret_cast<CObject*>(obj);
        if (!*door1) {
            *door1 = object;
            best1 = dist;
        } else if (dist < best1) {
            *door2 = *door1;
            best2 = best1;
            *door1 = object;
            best1 = dist;
        } else if (dist < best2 || !*door2) {
            *door2 = object;
            best2 = dist;
        }
    }
}

namespace {
// Door slide audio at door1's position (events 159..162).
void doorAudio(CGarage* garage, int32 event) {
    CObject* door1 = nullptr;
    CObject* door2 = nullptr;
    garage->FindDoorsWithGarage(&door1, &door2);
    if (door1) {
        CVector& pos = entityPos(reinterpret_cast<CEntity*>(door1));
        ext_DoorAudioEvent(reinterpret_cast<CAEDoorAudioEntity*>(
                               &garage->m_DoorAudioEntity),
                           event, pos,
                           0.0f, 1.0f);
    }
}
} // namespace

// 0x3D6FA8. Rates: Type 44 slow, Type 45 slower table entry.
bool CGarage::SlideDoorOpen() {
    float rate;
    if (Type == 44)
        rate = CTimer::ms_fTimeStep * 0.0011f;
    else if (Type == 45)
        rate = 0.0011f * CTimer::ms_fTimeStep; // table 0x740A7C
    else
        rate = 0.011f * CTimer::ms_fTimeStep;
    Openness += rate;
    if (Openness < 1.0f) {
        doorAudio(this, 159);
        return false;
    }
    Openness = 1.0f;
    doorAudio(this, 160);
    return true;
}

// 0x3D7228
bool CGarage::SlideDoorClosed() {
    float rate;
    if (Type == 44)
        rate = CTimer::ms_fTimeStep * 0.0013f;
    else if (Type == 45)
        rate = 0.0013f * CTimer::ms_fTimeStep; // table 0x740A84
    else
        rate = 0.013f * CTimer::ms_fTimeStep;
    Openness -= rate;
    if (Openness > 0.0f) {
        doorAudio(this, 161);
        return false;
    }
    Openness = 0.0f;
    doorAudio(this, 162);
    return true;
}

// 0x3D6B60. Removes/deletes cars (base type 0 or 9) whose
// centre is inside, when wrecked (status 5) or upright-ish
// (matrix zz < 0.5; matrix dereferenced unchecked then).
// Pool slots count-1 .. 1 (slot 0 skipped, quirk).
void CGarage::TidyUpGarage() {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 1; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj)
            continue;
        int32 baseType = field<int32>(obj, 0x734);
        if (baseType != 0 && baseType != 9)
            continue;
        CEntity* vehicle = reinterpret_cast<CEntity*>(obj);
        if (!IsPointInsideGarage(entityPos(vehicle)))
            continue;
        bool wrecked = (field<uint8>(obj, 0x5A) & 0xF8) == 0x28;
        if (!wrecked &&
            field<float>(field<void*>(obj, 0x18), 0x28) >= 0.5f)
            continue;
        ext_WorldRemove(vehicle);
        deleteEntity(vehicle);
    }
}

// 0x3D6CB4. Wrecked cars touching the garage are removed
// when the garage is closed (State 0) or any sphere is
// outside. Slots count-1 .. 1.
void CGarage::TidyUpGarageClose() {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 1; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj)
            continue;
        int32 baseType = field<int32>(obj, 0x734);
        if (baseType != 0 && baseType != 9)
            continue;
        if ((field<uint8>(obj, 0x5A) & 0xF8) != 0x28)
            continue;
        CEntity* vehicle = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(vehicle))
            continue;
        bool remove = State == 0;
        if (!remove) {
            Spheres spheres = entitySpheres(vehicle);
            for (int16 s = 0; s < spheres.count(); s++) {
                uint8* sphere = spheres.array() + s * 0x14;
                CVector centre = ext_MatrixTimesVector(
                    field<void*>(obj, 0x18),
                    field<CVector>(sphere, 0x0));
                if (!IsPointInsideGarage(
                        centre, field<float>(sphere, 0xC))) {
                    remove = true;
                    break;
                }
            }
        }
        if (remove) {
            ext_WorldRemove(vehicle);
            deleteEntity(vehicle);
        }
    }
}

// 0x3D7AF0. Pushes other touching cars away from the
// rectangle centre; at most one push per car (the sphere
// loop exits after the first outside sphere, quirk).
void CGarage::ThrowCarsNearDoorOutOfGarage(CVehicle* vehicle) {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj || obj == reinterpret_cast<uint8*>(vehicle))
            continue;
        CEntity* car = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(car))
            continue;
        Spheres spheres = entitySpheres(car);
        if (spheres.count() < 1)
            continue;
        for (int16 s = 0; s < spheres.count(); s++) {
            uint8* sphere = spheres.array() + s * 0x14;
            CVector centre = ext_MatrixTimesVector(
                field<void*>(obj, 0x18), field<CVector>(sphere, 0x0));
            if (IsPointInsideGarage(centre, 0.0f))
                continue;
            CVector pos = entityPos(car);
            CVector dir(pos.x - (MinX + MaxX) * 0.5f,
                        pos.y - (MinY + MaxY) * 0.5f, 0.0f);
            dir.Normalise();
            CVector& speed = field<CVector>(obj, 0x68);
            speed.x += dir.x * 0.02f * CTimer::ms_fTimeStep;
            speed.y += dir.y * 0.02f * CTimer::ms_fTimeStep;
            speed.z += dir.z * 0.02f * CTimer::ms_fTimeStep;
            break; // quirk: see header comment
        }
    }
}

// 0x3D7F54
bool CGarage::IsGarageEmpty() {
    CVector min(MinX, MinY, BaseZ);
    CVector max(MaxX, MaxY, CeilingZ);
    int16 num = 0;
    CEntity* entities[16];
    ext_FindObjectsIntersectingCube(min, max, &num, 16, entities,
                                    false, true, true, false, false);
    for (int16 i = 0; i < num; i++) {
        if (IsEntityTouching3D(entities[i]))
            return false;
    }
    return true;
}

// 0x3D8024. Any touching car with a sphere outside.
bool CGarage::IsAnyCarBlockingDoor() {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj)
            continue;
        CEntity* car = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(car))
            continue;
        Spheres spheres = entitySpheres(car);
        if (spheres.count() < 1)
            continue;
        for (int16 s = 0; s < spheres.count(); s++) {
            uint8* sphere = spheres.array() + s * 0x14;
            CVector centre = ext_MatrixTimesVector(
                field<void*>(obj, 0x18), field<CVector>(sphere, 0x0));
            if (!IsPointInsideGarage(centre,
                                     field<float>(sphere, 0xC)))
                return true;
        }
    }
    return false;
}

// 0x3D8184
int32 CGarage::CountCarsWithCenterPointWithinGarage(CEntity* entity) {
    Pool pool(ext_ms_pVehiclePool);
    int32 count = 0;
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj || obj == reinterpret_cast<uint8*>(entity))
            continue;
        if (IsPointInsideGarage(
                entityPos(reinterpret_cast<CEntity*>(obj))))
            count++;
    }
    return count;
}

// 0x3D8298. Removes only the first blocking car found.
void CGarage::RemoveCarsBlockingDoorNotInside() {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj)
            continue;
        CEntity* car = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(car))
            continue;
        if (IsPointInsideGarage(entityPos(car)))
            continue;
        if (field<uint8>(obj, 0x568) & 0x8) // bIsLocked
            continue;
        if (!ext_VehicleCanBeDeleted(
                reinterpret_cast<CVehicle*>(obj)))
            continue;
        ext_WorldRemove(car);
        deleteEntity(car);
        return;
    }
}

// 0x3D8D78. Other non-wrecked car with a sphere inside.
bool CGarage::IsAnyOtherCarTouchingGarage(CVehicle* vehicle) {
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj || obj == reinterpret_cast<uint8*>(vehicle))
            continue;
        if ((field<uint8>(obj, 0x5A) & 0xF8) == 0x28)
            continue;
        CEntity* car = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(car))
            continue;
        Spheres spheres = entitySpheres(car);
        if (spheres.count() < 1)
            continue;
        for (int16 s = 0; s < spheres.count(); s++) {
            uint8* sphere = spheres.array() + s * 0x14;
            CVector centre = ext_MatrixTimesVector(
                field<void*>(obj, 0x18), field<CVector>(sphere, 0x0));
            if (IsPointInsideGarage(centre,
                                    field<float>(sphere, 0xC)))
                return true;
        }
    }
    return false;
}

// 0x3D9128
bool CGarage::IsAnyOtherPedTouchingGarage(CPed* ped) {
    Pool pool(ext_ms_pPedPool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kPedStride);
        if (!obj || obj == reinterpret_cast<uint8*>(ped))
            continue;
        CEntity* entity = reinterpret_cast<CEntity*>(obj);
        if (!IsEntityTouching3D(entity))
            continue;
        Spheres spheres = entitySpheres(entity);
        if (spheres.count() < 1)
            continue;
        for (int16 s = 0; s < spheres.count(); s++) {
            uint8* sphere = spheres.array() + s * 0x14;
            CVector centre = ext_MatrixTimesVector(
                field<void*>(obj, 0x18), field<CVector>(sphere, 0x0));
            if (IsPointInsideGarage(centre,
                                    field<float>(sphere, 0xC)))
                return true;
        }
    }
    return false;
}

// 0x3D8CD8. Handling flags byte at handling+0xE7, handling
// stride 0xE0, handling id at modelInfo+0x7A.
bool CGarage::RightModTypeForThisGarage(CVehicle* vehicle) {
    if (!vehicle)
        return false;
    void* modelInfo =
        ext_ms_modelInfoPtrs[field<int16>(vehicle, 0x32)];
    uint8 handlingId = field<uint8>(modelInfo, 0x7A);
    uint8 flags = ext_mod_HandlingManager[handlingId * 0xE0 + 0xE7];
    if (Type == 38)
        return (flags & 0x6) == 0;
    if (Type == 37)
        return (flags & 0x4) != 0;
    if (Type == 36)
        return (flags & 0x2) != 0;
    return false;
}

namespace {
// Shared body of StoreAndRemoveCarsForThisHideOut /
// ...ImpoundingGarage: the two originals are byte-identical
// apart from their addresses (TERAMATI).
void storeAndRemoveCars(CGarage* garage, CStoredCar* cars,
                        int32 maxCars) {
    for (int32 i = 0; i < 4; i++)
        cars[i].ModelIndex = 0;
    int32 limit = maxCars < 4 ? maxCars : 4;
    int32 stored = 0;
    Pool pool(ext_ms_pVehiclePool);
    for (int32 i = pool.size - 1; i >= 0; i--) {
        uint8* obj = pool.slot(i, kVehicleStride);
        if (!obj)
            continue;
        CEntity* car = reinterpret_cast<CEntity*>(obj);
        if (!garage->IsPointInsideGarage(entityPos(car)))
            continue;
        if (field<uint8>(obj, 0x610) == 2) // VehicleCreatedBy
            continue;
        if (stored < limit &&
            !garage->EntityHasASphereWayOutsideGarage(car, 1.0f)) {
            cars[stored].StoreCar(reinterpret_cast<CVehicle*>(obj));
            stored++;
        }
        void* playerInfo =
            ext_Players + ext_PlayerInFocus * 0x1D8;
        ext_CancelPlayerEnteringCars(
            playerInfo, reinterpret_cast<CVehicle*>(obj));
        ext_WorldRemove(car);
        deleteEntity(car);
    }
    for (int32 i = stored; i < 4; i++)
        cars[i].ModelIndex = 0;
}
} // namespace

// 0x3D83F4
void CGarage::StoreAndRemoveCarsForThisHideOut(CStoredCar* cars,
                                               int32 maxCars) {
    storeAndRemoveCars(this, cars, maxCars);
}

// 0x3D87FC
void CGarage::StoreAndRemoveCarsForThisImpoundingGarage(
    CStoredCar* cars, int32 maxCars) {
    storeAndRemoveCars(this, cars, maxCars);
}

// 0x3D8714. Four slots; returns true when all are empty
// afterwards. Clears vehicle flag bit 45 on restore.
bool CGarage::RestoreCarsForThisHideOut(CStoredCar* cars) {
    for (int32 i = 0; i < 4; i++) {
        if (!cars[i].ModelIndex)
            continue;
        CVehicle* vehicle = cars[i].RestoreCar();
        if (!vehicle)
            continue;
        field<uint64>(vehicle, 0x568) &= ~0x200000000000ull;
        ext_WorldAdd(reinterpret_cast<CEntity*>(vehicle));
        cars[i].ModelIndex = 0;
    }
    return !cars[0].ModelIndex && !cars[1].ModelIndex &&
           !cars[2].ModelIndex && !cars[3].ModelIndex;
}

// 0x3D8B9C. Only three slots; sets flag bit 45 and places
// the car on the road (automobile type 0 / bike type 9 at
// vehicle+0x738).
bool CGarage::RestoreCarsForThisImpoundingGarage(CStoredCar* cars) {
    for (int32 i = 0; i < 3; i++) {
        if (!cars[i].ModelIndex)
            continue;
        CVehicle* vehicle = cars[i].RestoreCar();
        if (!vehicle)
            continue;
        field<uint64>(vehicle, 0x568) |= 0x200000000000ull;
        ext_WorldAdd(reinterpret_cast<CEntity*>(vehicle));
        int32 vehicleType = field<int32>(vehicle, 0x738);
        if (vehicleType == 0)
            ext_AutomobilePlaceOnRoad(vehicle);
        else if (vehicleType == 9)
            ext_BikePlaceOnRoad(vehicle);
        cars[i].ModelIndex = 0;
    }
    return !cars[0].ModelIndex && !cars[1].ModelIndex &&
           !cars[2].ModelIndex;
}

// 0x3D8A58. Lines stored cars up along Delta1 from
// centre-Delta1dir*4, 4 units apart; at most 3 cars (the
// fourth slot is never lined up, quirk).
void CGarage::NeatlyLineUpStoredCars(CStoredCar* cars) {
    CVector dir(Delta1X, Delta1Y, 0.0f);
    dir.Normalise();
    CVector step(dir.x * 4.0f, dir.y * 4.0f, dir.z * 4.0f);
    if (!cars[0].ModelIndex)
        return;
    float centreX = BaseX + Delta1X * Delta1Length * 0.5f +
                    Delta2X * Delta2Length * 0.5f;
    float centreY = BaseY + Delta1Y * Delta1Length * 0.5f +
                    Delta2Y * Delta2Length * 0.5f;
    float centreZ = BaseZ + 0.5f;
    CVector start(centreX - step.x, centreY - step.y,
                  centreZ - step.z);
    for (int32 i = 0;; i++) {
        cars[i].CoorX = start.x + step.x * static_cast<float>(i);
        cars[i].CoorY = start.y + step.y * static_cast<float>(i);
        cars[i].CoorZ = start.z + step.z * static_cast<float>(i);
        cars[i].iFrontX = static_cast<int8>(dir.y * 100.0f);
        cars[i].iFrontY = static_cast<int8>(dir.x * -100.0f);
        cars[i].iFrontZ = 0;
        if (i > 1 || !cars[i + 1].ModelIndex)
            break;
    }
}

// 0x3D955C (static). Rotates the door entity's up vector by
// openness * -pi/2 around the matrix up axis.
void CGarage::BuildRotatedDoorMatrix(CEntity* entity, float openness) {
    float angle = openness * -1.5707964f;
    float s = std::sin(angle);
    float c = std::cos(angle);
    void* matrix = entityMatrix(entity);
    // Matrix columns: right +0x00, up +0x10, at +0x20.
    CVector up = field<CVector>(matrix, 0x10);
    CVector at(-s * up.y, s * up.x, c);
    CVector right = CrossProduct(up, at);
    matrix = entityMatrix(entity);
    field<CVector>(matrix, 0x0) = right;
    field<CVector>(matrix, 0x20) = at;
}

// 0x3DA314
void CGarage::PlayerArrestedOrDied() {
    if (Type > 45)
        return;
    static const uint64 kClosedTypes = 0x00003FFFFFDFC2ull;
    if ((kClosedTypes >> Type) & 1) {
        if (State >= 1 && State <= 3)
            State = 2;
    } else if ((0x203Cull >> Type) & 1) { // Types 2,3,4,5,13
        if (State <= 3 && State != 1)
            State = 3;
    }
}

// 0x3DA388. Nudges the car towards the rectangle centre by
// up to 0.4; restores the old position if it would leave
// the garage (margin 0.3). Matrix dereferenced unchecked
// when writing the new position (quirk).
void CGarage::CenterCarInGarage(CVehicle* vehicle) {
    if (IsAnyOtherCarTouchingGarage(playerVehicle()))
        return;
    if (IsAnyOtherPedTouchingGarage(playerPed()))
        return;
    CEntity* car = reinterpret_cast<CEntity*>(vehicle);
    CVector oldPos = entityPos(car);
    float centreX = (MinX + MaxX) * 0.5f;
    float centreY = (MinY + MaxY) * 0.5f;
    float dx = centreX - oldPos.x;
    float dy = centreY - oldPos.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    void* matrix = field<void*>(vehicle, 0x18);
    if (dist < 0.4f) {
        field<float>(matrix, 0x30) = centreX;
        field<float>(matrix, 0x34) = centreY;
    } else {
        float scale = 0.4f / dist;
        field<float>(matrix, 0x30) += dx * scale;
        field<float>(matrix, 0x34) += dy * scale;
    }
    if (!IsEntityEntirelyInside3D(car, 0.3f)) {
        if (matrix) {
            field<CVector>(matrix, 0x30) = oldPos;
        } else {
            field<CVector>(vehicle, 0x8) = oldPos;
        }
    }
}

// 0x3D4288. State machine per garage Type. State meanings
// TERAMATI from transitions: 0 closed, 1 open, 2 closing,
// 3 opening, 4 waiting (respray/bomb message shown),
// 5 impounded/collect cooldown.
void CGarage::Update(int32 garageIndex) {
    // Camera prologue (skipped for Type 13).
    if (Type != 13 && State <= 5 && playerPed() &&
        !Flags.bLeaveCameraAlone) {
        CVehicle* vehicle = playerVehicle();
        CEntity* entity = reinterpret_cast<CEntity*>(playerPed());
        if (field<uint8>(playerPed(), 0x585) & 0x1) {
            CVehicle* pedVehicle =
                field<CVehicle*>(playerPed(), 0x708);
            if (pedVehicle &&
                field<int16>(pedVehicle, 0x32) == 571)
                entity = reinterpret_cast<CEntity*>(pedVehicle);
        }
        if (IsEntityEntirelyInside3D(entity, 0.25f)) {
            ext_bCamShouldBeOutside = true;
            field<CGarage*>(ext_TheCamera, 0x7F0) = this;
        }
        if (vehicle) {
            if (!IsEntityEntirelyOutside(
                    reinterpret_cast<CEntity*>(vehicle), 0.0f))
                field<CGarage*>(ext_TheCamera, 0x7F8) = this;
            if (field<int16>(vehicle, 0x32) == 423) {
                CVector pos = entityPos(
                    reinterpret_cast<CEntity*>(vehicle));
                if (pos.x > MinX - 0.5f && pos.x < MaxX + 0.5f &&
                    pos.y > MinY - 0.5f && pos.y < MaxY + 0.5f) {
                    ext_bCamShouldBeOutside = true;
                    field<CGarage*>(ext_TheCamera, 0x7F0) = this;
                }
            }
        }
    }

    if (Flags.bDeActivated && State == 0)
        return;
    if (Flags.bRotatyDoor) {
        // Door collision off while open / mostly open.
        bool noCollision =
            State == 1 || (State == 3 && Openness > 0.4f);
        Flags.bShouldDoorsHaveCollision = !noCollision;
    }

    auto slideOpenToOpen = [&]() {
        if (SlideDoorOpen())
            State = 1;
    };
    auto enableAllControls = [&]() {
        if (Openness > 0.5f) {
            enableControls();
            field<uint8>(ext_FindPlayerWanted(-1), 0x1E) &=
                static_cast<uint8>(~0x2);
        }
    };
    // Collect-garage State 0: player in the car to collect,
    // near the rectangle -> start opening.
    auto collectCheck = [&]() {
        if (!pCarToCollect || playerVehicle() !=
                reinterpret_cast<CVehicle*>(pCarToCollect))
            return;
        CVector pos = entityPos(
            reinterpret_cast<CEntity*>(playerVehicle()));
        if (distRectSquared(*this, pos.x, pos.y) < 64.0f)
            State = 3;
    };
    // Collect-garage State 1: player far away and car outside
    // -> close empty.
    auto collectFarCheck = [&]() {
        CVector coors = ext_FindPlayerCoors(-1);
        if (centreDistSq(*this, coors.x, coors.y) <= 900.0f)
            return;
        if (!pCarToCollect)
            return;
        if (IsEntityEntirelyOutside(
                reinterpret_cast<CEntity*>(pCarToCollect), 0.0f)) {
            State = 2;
            Flags.bClosingEmpty = true;
        }
    };
    // Shared closing: throw cars, slide shut, State = 0.
    auto closeShared = [&](CVehicle* throwVehicle) {
        if (throwVehicle)
            ThrowCarsNearDoorOutOfGarage(throwVehicle);
        if (SlideDoorClosed())
            State = 0;
    };
    auto storeHideOut = [&]() {
        StoreAndRemoveCarsForThisHideOut(
            ext_aCarsInSafeHouse + safeHouseIndex(Type) * 4, 4);
    };
    auto restoreHideOut = [&]() {
        if (RestoreCarsForThisHideOut(
                ext_aCarsInSafeHouse + safeHouseIndex(Type) * 4))
            State = 3;
    };

    switch (Type) {
    case 1: // collect car
        switch (State) {
        case 0: collectCheck(); break;
        case 1: collectFarCheck(); break;
        case 2: closeShared(
                    reinterpret_cast<CVehicle*>(pCarToCollect));
                break;
        case 3: slideOpenToOpen(); break;
        default: break;
        }
        return;

    case 20: // collect car, same shape as Type 1
        switch (State) {
        case 0: collectCheck(); break;
        case 1: collectFarCheck(); break;
        case 2: closeShared(
                    reinterpret_cast<CVehicle*>(pCarToCollect));
                break;
        case 3: slideOpenToOpen(); break;
        default: break;
        }
        return;

    case 2:
    case 3:
    case 4: { // bomb shop
        switch (State) {
        case 0: {
            if (CTimer::m_snTimeInMilliseconds <= TimeOfNextEvent)
                return;
            if (Type == 2)
                reportFrontend(0x12);
            else if (Type == 3)
                reportFrontend(0x13);
            else if (ext_ms_aInfoForModel[0x1C80] != 1) {
                ext_StreamingRequestModel(364, 2);
                return;
            } else {
                reportFrontend(0x14);
            }
            State = 3;
            if (!ext_BombsAreFree) {
                int32& money = field<int32>(
                    ext_Players + ext_PlayerInFocus * 0x1D8, 0xF0);
                if (money >= 1)
                    money = money - 500 < 0 ? 0 : money - 500;
            }
            CVehicle* vehicle = playerVehicle();
            if (vehicle) {
                int32 baseType = field<int32>(vehicle, 0x734);
                if (baseType == 0 || baseType == 9) {
                    uint8& bomb = field<uint8>(vehicle, 0x61A);
                    bomb = static_cast<uint8>(
                        (bomb & ~0x7) | ((Type + 7) & 0x7));
                    field<CPed*>(vehicle, 0x650) = playerPed();
                    if (Type == 4) {
                        CPed* ped = playerPed();
                        void* info = ext_GetWeaponInfo(40, 1);
                        int32 slot = field<int32>(info, 0x14);
                        ext_PedGiveWeapon(ped, 40, 1, true);
                        field<int32>(ped, slot * 0x20 + 0x734) = 0;
                        field<uint8>(field<void*>(ped, 0x540),
                                     0x2C) =
                            static_cast<uint8>(slot);
                        if (field<int32>(ped, 0x8D0) != 55)
                            field<int32>(ped, 0x8D0) = 40;
                    }
                    CStats::IncrementStat(127, 10.0f);
                }
            }
            const char* id = Type == 2 ? "GA_6"
                             : Type == 3 ? "GA_7" : "GA_8";
            ext_HudSetHelpMessage(id, ext_TextGet(ext_TheText, id),
                                  false, false, true, 0);
            return;
        }
        case 1: {
            if (!IsStaticPlayerCarEntirelyInside())
                return;
            CVehicle* vehicle = playerVehicle();
            if (!vehicle)
                return;
            int32 vehicleType = field<int32>(vehicle, 0x738);
            if (vehicleType == 9 || vehicleType == 10)
                return;
            if ((field<uint8>(vehicle, 0x61A) & 0x7) != 0) {
                triggerMessage("GA_5");
                State = 4;
                reportFrontend(0x11);
                return;
            }
            if (!ext_BombsAreFree &&
                field<int32>(ext_Players +
                                 ext_PlayerInFocus * 0x1D8,
                             0xF0) < 500) {
                triggerMessage("GA_4");
                State = 4;
                reportFrontend(0xE);
                return;
            }
            State = 2;
            disableControls();
            return;
        }
        case 2:
            ThrowCarsNearDoorOutOfGarage(playerVehicle());
            if (SlideDoorClosed()) {
                State = 0;
                TimeOfNextEvent =
                    CTimer::m_snTimeInMilliseconds + 2000;
            }
            if (Type == 4)
                ext_StreamingRequestModel(364, 2);
            return;
        case 3:
            if (SlideDoorOpen())
                State = 4;
            enableAllControls();
            return;
        case 4:
            if (IsEntityEntirelyOutside(playerEntity(), 0.0f))
                State = 1;
            return;
        default:
            return;
        }
    }

    case 5: { // respray
        if (ext_FindPlayerCoors(-1).z >= 950.0f)
            return;
        switch (State) {
        case 0: {
            if (ext_NoResprays)
                return;
            if (CTimer::m_snTimeInMilliseconds <= TimeOfNextEvent) {
                ext_CallOffChaseForArea(MinX - 10.0f, MinY - 10.0f,
                                        MaxX + 10.0f, MaxY + 10.0f);
                return;
            }
            State = 3;
            int32 wantedLevel =
                field<int32>(ext_FindPlayerWanted(-1), 0x2C);
            bool clearedWanted = false;
            if (wantedLevel != 0) {
                ext_ClearWantedLevel(ext_FindPlayerWanted(-1));
                clearedWanted = true;
            }
            bool wasDamaged = false;
            CVehicle* vehicle = playerVehicle();
            if (vehicle) {
                int32 baseType = field<int32>(vehicle, 0x734);
                if (baseType == 0 || baseType == 9) {
                    float& health = field<float>(vehicle, 0x634);
                    wasDamaged = health < 970.0f;
                    if (health < 1000.0f)
                        health = 1000.0f;
                    if (baseType == 0)
                        field<int32>(vehicle, 0xB00) = 0;
                    else
                        field<int32>(vehicle, 0x9AC) = 0;
                    // vtable slot 0x198/8 (Fix, INFERENSI name)
                    using Fix = void (*)(CVehicle*);
                    reinterpret_cast<Fix>(
                        field<void**>(vehicle, 0x0)[0x198 / 8])(
                        vehicle);
                    CStats::IncrementStat(138, 1.0f);
                    void* matrix = field<void*>(vehicle, 0x18);
                    if (field<float>(matrix, 0x28) < 0.0f) {
                        // Flip right and at columns.
                        for (int32 off : {0x0, 0x4, 0x8, 0x20,
                                          0x24, 0x28})
                            field<float>(matrix, off) =
                                -field<float>(matrix, off);
                    }
                    bool colourChanged = false;
                    if (!(field<uint8>(vehicle, 0xA84) & 0x2) &&
                        ext_VehicleGetRemapIndex(vehicle) < 0) {
                        uint8 colours[4];
                        ext_ChooseVehicleColour(
                            ext_ms_modelInfoPtrs[field<int16>(
                                vehicle, 0x32)],
                            colours[0], colours[1], colours[2],
                            colours[3], 1);
                        for (int32 i = 0; i < 4; i++) {
                            if (field<uint8>(vehicle, 0x574 + i) !=
                                colours[i])
                                colourChanged = true;
                            field<uint8>(vehicle, 0x574 + i) =
                                colours[i];
                        }
                        ext_VehicleSetRemap(vehicle, -1);
                        if (colourChanged) {
                            alignas(8) uint8 mult[0x20];
                            ext_FxPrtMultCtor(mult, 1.0f, 0.0f,
                                              0.0f, 0.6f, 0.7f,
                                              1.0f, 0.4f);
                            uint8* rgb = ext_ms_vehicleColourTable +
                                field<uint8>(vehicle, 0x574) * 4;
                            field<float>(mult, 0x0) = rgb[0] / 255.0f;
                            field<float>(mult, 0x4) = rgb[1] / 255.0f;
                            field<float>(mult, 0x8) = rgb[2] / 255.0f;
                            for (int32 i = 0; i < 10; i++) {
                                CVector pos = entityPos(
                                    reinterpret_cast<CEntity*>(
                                        vehicle));
                                pos.x += std::rand() *
                                             4.6566129e-10f * 6.0f -
                                         3.0f;
                                pos.y += std::rand() *
                                             4.6566129e-10f * 6.0f -
                                         3.0f;
                                CVector vel(
                                    0.0f, 0.0f,
                                    std::rand() * 4.6566129e-10f *
                                        0.05f);
                                ext_FxAddParticle(
                                    field<void*>(ext_g_fx, 0x40),
                                    &pos, &vel, 0.0f, mult, -1.0f,
                                    1.2f, 0.6f, 0);
                            }
                        }
                    }
                    field<float>(vehicle, 0x624) = 0.0f;
                    field<uint64>(vehicle, 0x568) &=
                        ~0x80000000000000ull;
                }
            }
            if (Flags.bFreeResprays) {
                triggerMessage("GA_22");
            } else if ((clearedWanted || wasDamaged) &&
                       !ext_RespraysAreFree) {
                int32& money = field<int32>(
                    ext_Players + ext_PlayerInFocus * 0x1D8, 0xF0);
                if (money >= 1)
                    money = money - 100 < 0 ? 0 : money - 100;
                CStats::IncrementStat(16, 100.0f);
                triggerMessage(wantedLevel ? "GA_2" : "GA_XX");
            } else if (Flags.bClosingEmpty) {
                triggerMessage(std::rand() & 1 ? "GA_15" : "GA_16");
            }
            Flags.bResprayHappened = true;
            if (playerVehicle())
                field<uint64>(playerVehicle(), 0x568) |=
                    0x100000000000000ull;
            ext_CallOffChaseForArea(MinX - 10.0f, MinY - 10.0f,
                                    MaxX + 10.0f, MaxY + 10.0f);
            return;
        }
        case 1: {
            if (ext_NoResprays)
                return;
            bool staticInside = IsStaticPlayerCarEntirelyInside();
            CVehicle* vehicle = playerVehicle();
            if (!staticInside) {
                if (IsEntityEntirelyOutside(playerEntity(), 0.0f)) {
                    if (ext_LastGaragePlayerWasIn == garageIndex)
                        field<uint8>(ext_FindPlayerWanted(-1),
                                     0x1E) &=
                            static_cast<uint8>(~0x2);
                    // Fall through to the centre check below.
                    if (vehicle) {
                        CVector pos = entityPos(
                            reinterpret_cast<CEntity*>(vehicle));
                        if (distRectSquared(*this, pos.x, pos.y) <
                            64.0f)
                            ext_CallOffChaseForArea(
                                MinX - 10.0f, MinY - 10.0f,
                                MaxX + 10.0f, MaxY + 10.0f);
                    }
                }
                return;
            }
            float health = field<float>(vehicle, 0x634);
            int32 model = field<int16>(vehicle, 0x32);
            bool specialModel = model == 407 || model == 416 ||
                                model == 433;
            if (health >= 250.0f &&
                !ext_VehicleIsLawEnforcement(vehicle) &&
                field<int32>(vehicle, 0x738) != 10 &&
                specialModel) {
                int32 money = field<int32>(
                    ext_Players + ext_PlayerInFocus * 0x1D8, 0xF0);
                if (money > 99 || ext_RespraysAreFree) {
                    State = 2;
                    field<uint16>(ext_PadGetPad(0), 0x110) |= 0x4;
                    field<float>(playerVehicle(), 0x624) = 0.0f;
                } else {
                    triggerMessage("GA_3");
                    State = 4;
                    reportFrontend(0xE);
                }
            } else if (field<int32>(vehicle, 0x738) == 10) {
                triggerMessage("GA_1B");
                State = 4;
                reportFrontend(0xF);
            } else {
                triggerMessage("GA_1");
                State = 4;
                reportFrontend(0xF);
            }
            field<uint8>(ext_FindPlayerWanted(-1), 0x1E) |= 0x2;
            ext_LastGaragePlayerWasIn = garageIndex;
            if (playerVehicle()) {
                CVector pos = entityPos(reinterpret_cast<CEntity*>(
                    playerVehicle()));
                if (distRectSquared(*this, pos.x, pos.y) < 64.0f)
                    ext_CallOffChaseForArea(MinX - 10.0f,
                                            MinY - 10.0f,
                                            MaxX + 10.0f,
                                            MaxY + 10.0f);
            }
            return;
        }
        case 2: {
            ThrowCarsNearDoorOutOfGarage(playerVehicle());
            if (SlideDoorClosed()) {
                State = 0;
                reportFrontend(0x10);
                TimeOfNextEvent =
                    CTimer::m_snTimeInMilliseconds + 2000;
                float stat = CStats::GetStatValue(176);
                CStats::IncrementStat(177, stat);
                CStats::SetStatValue(176, 0.0f);
            }
            if (playerVehicle()) {
                field<int32>(playerVehicle(), 0xB00) = 0;
                field<uint64>(playerVehicle(), 0x568) |=
                    0x80000000000000ull;
            }
            ext_CallOffChaseForArea(MinX - 10.0f, MinY - 10.0f,
                                    MaxX + 10.0f, MaxY + 10.0f);
            return;
        }
        case 3:
            if (SlideDoorOpen())
                State = 4;
            enableAllControls();
            return;
        case 4:
            if (IsEntityEntirelyOutside(playerEntity(), 0.0f))
                State = 1;
            return;
        default:
            return;
        }
    }

    case 11: { // crusher-ish: cube occupancy drives the door
        auto cubeTouching = [&]() {
            CVector min(MinX, MinY, BaseZ);
            CVector max(MaxX, MaxY, CeilingZ);
            int16 num = 0;
            CEntity* entities[16];
            ext_FindObjectsIntersectingCube(
                min, max, &num, 16, entities, false, true, true,
                false, false);
            for (int16 i = 0; i < num; i++) {
                if (IsEntityTouching3D(entities[i]))
                    return true;
            }
            return false;
        };
        if (State == 3)
            slideOpenToOpen();
        else if (State == 2) {
            if (SlideDoorClosed())
                State = 0;
            if (cubeTouching())
                State = 3;
        } else if (State == 1) {
            if (!cubeTouching())
                State = 2;
        }
        return;
    }

    case 14:
    case 21: { // impounding / collect with cooldown
        switch (State) {
        case 0: {
            if (!pCarToCollect ||
                playerVehicle() !=
                    reinterpret_cast<CVehicle*>(pCarToCollect))
                return;
            CVector pos = entityPos(
                reinterpret_cast<CEntity*>(playerVehicle()));
            float distSq = distRectSquared(*this, pos.x, pos.y);
            bool checkCount = distSq <= 16.0f;
            if (distSq > 225.0f) {
                if (!IsAnyCarBlockingDoor()) {
                    State = 2;
                    return;
                }
                checkCount = true;
            } else if (distSq > 16.0f) {
                CVehicle* vehicle = playerVehicle();
                if (!vehicle ||
                    field<int32>(vehicle, 0x738) == 10) {
                    if (!IsAnyCarBlockingDoor()) {
                        State = 2;
                        return;
                    }
                }
                checkCount = true;
            }
            if (checkCount && playerVehicle()) {
                int32 count = CountCarsWithCenterPointWithinGarage(
                    reinterpret_cast<CEntity*>(playerVehicle()));
                if (count >= FindMaxNumStoredCarsForGarage()) {
                    if (IsEntityEntirelyOutside(playerEntity(),
                                                0.25f)) {
                        State = 2;
                        return;
                    }
                }
            }
            if (distSq > 4900.0f) {
                State = 2;
                RemoveCarsBlockingDoorNotInside();
            }
            return;
        }
        case 1: {
            CVector coors = ext_FindPlayerCoors(-1);
            if (centreDistSq(*this, coors.x, coors.y) > 900.0f ||
                !pCarToCollect) {
                State = 2;
                Flags.bClosingEmpty = true;
                return;
            }
            if (playerVehicle() !=
                reinterpret_cast<CVehicle*>(pCarToCollect))
                return;
            if (!IsStaticPlayerCarEntirelyInside() ||
                IsAnyCarBlockingDoor())
                return;
            disableControls();
            State = 2;
            Flags.bClosingEmpty = false;
            return;
        }
        case 2:
            ThrowCarsNearDoorOutOfGarage(
                reinterpret_cast<CVehicle*>(pCarToCollect));
            if (SlideDoorClosed()) {
                if (Flags.bClosingEmpty) {
                    State = 0;
                } else if (pCarToCollect) {
                    State = 5;
                    pCarToCollect = nullptr;
                    TimeOfNextEvent =
                        CTimer::m_snTimeInMilliseconds + 2000;
                    enableAllControls();
                } else {
                    State = 0;
                    enableAllControls();
                }
            }
            return;
        case 3:
            slideOpenToOpen();
            return;
        case 5:
            if (Type == 14 &&
                CTimer::m_snTimeInMilliseconds > TimeOfNextEvent)
                State = 3;
            return;
        default:
            return;
        }
    }

    case 15:
        if (State == 3)
            slideOpenToOpen();
        return;

    case 19:
        if (State == 3)
            slideOpenToOpen();
        else if (State == 2)
            closeShared(nullptr);
        return;

    case 23:
        if (State == 3) {
            slideOpenToOpen();
        } else if (State == 2) {
            if (SlideDoorClosed()) {
                State = 0;
                enableControls();
            }
        } else if (State == 1) {
            if (!pCarToCollect)
                return;
            if (!IsEntityEntirelyInside3D(
                    reinterpret_cast<CEntity*>(pCarToCollect),
                    0.0f) ||
                IsAnyCarBlockingDoor())
                return;
            if (!IsEntityEntirelyOutside(playerEntity(), 0.0f))
                return;
            field<uint16>(ext_PadGetPad(0), 0x110) |= 0x4;
            State = 2;
            Flags.bClosingEmpty = false;
        }
        return;

    case 33:
    case 34:
    case 35: { // hideout doors driven by player height
        CVector coors = ext_FindPlayerCoors(-1);
        float distSq = distRectSquared(*this, coors.x, coors.y);
        if (State >= 1 && State <= 3) {
            if (coors.z < CeilingZ - 2.0f) {
                if (distSq > 4225.0f || coors.z <= BaseZ) {
                    // close + store below
                } else if (State != 2) {
                    return;
                }
            }
            State = 0;
            storeHideOut();
        } else if (State == 0) {
            if (coors.z >= CeilingZ - 2.0f || distSq >= 3600.0f ||
                coors.z <= BaseZ)
                return;
            restoreHideOut();
        }
        return;
    }

    case 36:
    case 37:
    case 38: { // mod garages
        switch (State) {
        case 0:
            if (RightModTypeForThisGarage(playerVehicle()))
                collectCheck();
            return;
        case 1: {
            CVector coors = ext_FindPlayerCoors(-1);
            if (centreDistSq(*this, coors.x, coors.y) <= 900.0f)
                return;
            if ((CTimer::m_FrameCounter & 0x1F) != 0)
                return;
            CVehicle* vehicle = playerVehicle();
            if (vehicle && RightModTypeForThisGarage(vehicle)) {
                if (IsEntityTouching3D(
                        reinterpret_cast<CEntity*>(vehicle)))
                    return;
            } else if (IsAnyOtherCarTouchingGarage(nullptr)) {
                return;
            }
            State = 2;
            Flags.bClosingEmpty = true;
            return;
        }
        case 2:
            ThrowCarsNearDoorOutOfGarage(
                reinterpret_cast<CVehicle*>(pCarToCollect));
            if (SlideDoorClosed()) {
                if (Flags.bClosingEmpty) {
                    State = 0;
                } else if (pCarToCollect) {
                    State = 5;
                    ext_DestroyVehicleAndDriverAndPassengers(
                        reinterpret_cast<CVehicle*>(pCarToCollect));
                    pCarToCollect = nullptr;
                    enableAllControls();
                } else {
                    State = 0;
                    enableAllControls();
                }
            }
            return;
        case 3:
            slideOpenToOpen();
            return;
        default:
            return;
        }
    }

    case 43:
        if (State == 3) {
            slideOpenToOpen();
        } else if (State == 2) {
            closeShared(playerVehicle());
        } else if (State == 1) {
            CVector coors = ext_FindPlayerCoors(-1);
            if (centreDistSq(*this, coors.x, coors.y) > 900.0f &&
                !IsAnyOtherCarTouchingGarage(nullptr))
                State = 2;
        }
        return;

    case 16:
    case 17:
    case 18:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 39:
    case 40:
    case 41:
    case 42:
    case 44:
    case 45: { // hideout garages
        switch (State) {
        case 0: {
            CVector coors = ext_FindPlayerCoors(-1);
            if (coors.z >= 950.0f)
                return;
            float distSq = distRectSquared(*this, coors.x, coors.y);
            if (distSq >= 12.25f) {
                if (distSq >= 100.0f)
                    return;
                CVehicle* vehicle = playerVehicle();
                if (!vehicle ||
                    field<int32>(vehicle, 0x738) == 10)
                    return;
            }
            CVehicle* vehicle = playerVehicle();
            if (vehicle) {
                if (Type == 44) {
                    State = 3;
                    return;
                }
                if (ext_CountCarsInHideoutGarage(Type) >=
                    FindMaxNumStoredCarsForGarage()) {
                    // Door-proximity help message, throttled.
                    CObject* doors[2];
                    FindDoorsWithGarage(&doors[0], &doors[1]);
                    for (int32 i = 0; i < 2; i++) {
                        if (!doors[i])
                            continue;
                        CVector doorPos = entityPos(
                            reinterpret_cast<CEntity*>(doors[i]));
                        CVector vehPos = entityPos(
                            reinterpret_cast<CEntity*>(
                                playerVehicle()));
                        float dx = doorPos.x - vehPos.x;
                        float dy = doorPos.y - vehPos.y;
                        if (dx * dx + dy * dy >= 25.0f)
                            continue;
                        if (CTimer::m_snTimeInMilliseconds -
                                ext_LastTimeHelpMessage <
                            18001)
                            return;
                        int32 appearance = ext_VehicleAppearance(
                            playerVehicle());
                        if (appearance == 3 || appearance == 5)
                            return;
                        ext_HudSetHelpMessage(
                            "GA_21",
                            ext_TextGet(ext_TheText, "GA_21"),
                            false, false, true, 0);
                        ext_LastTimeHelpMessage =
                            CTimer::m_snTimeInMilliseconds;
                        return;
                    }
                    return;
                }
            }
            restoreHideOut();
            return;
        }
        case 1: {
            // Same far/blocking/count logic as Type 14/21
            // State 0, driven by player coordinates.
            CVector coors = ext_FindPlayerCoors(-1);
            float distSq = distRectSquared(*this, coors.x, coors.y);
            bool checkCount = distSq <= 16.0f;
            if (distSq > 225.0f) {
                if (!IsAnyCarBlockingDoor()) {
                    State = 2;
                    return;
                }
                checkCount = true;
            } else if (distSq > 16.0f) {
                CVehicle* vehicle = playerVehicle();
                if (!vehicle ||
                    field<int32>(vehicle, 0x738) == 10) {
                    if (!IsAnyCarBlockingDoor()) {
                        State = 2;
                        return;
                    }
                }
                checkCount = true;
            }
            if (checkCount && playerVehicle()) {
                int32 count = CountCarsWithCenterPointWithinGarage(
                    reinterpret_cast<CEntity*>(playerVehicle()));
                if (count >= FindMaxNumStoredCarsForGarage()) {
                    if (IsEntityEntirelyOutside(playerEntity(),
                                                0.25f)) {
                        State = 2;
                        return;
                    }
                }
            }
            if (distSq > 4900.0f) {
                State = 2;
                RemoveCarsBlockingDoorNotInside();
            }
            return;
        }
        case 2: {
            if (SlideDoorClosed()) {
                // fall through to the outside test
            }
            if (!IsEntityEntirelyOutside(playerEntity(), 0.0f)) {
                State = 3;
                return;
            }
            if (Openness == 0.0f) {
                State = 0;
                storeHideOut();
            }
            return;
        }
        case 3:
            slideOpenToOpen();
            return;
        default:
            return;
        }
    }

    default:
        return;
    }
}
