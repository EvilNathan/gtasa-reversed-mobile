#include "Remote.h"

#include "../Control/MissionCleanup.h" // CMissionCleanup
#include "../ModelInfo/ModelInfo.h"    // CModelInfo
#include "../Vehicles/Vehicle.h"       // CVehicle, CEntity,
                                       // CMatrix, CCarCtrl
#include "PlayerInfo.h"                // CPlayerInfo
#include "Timer.h"                     // CTimer

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise.
//
// Vehicle flag bits touched here (TERAMATI bit numbers in
// the m_nVehicleFlags qword at +0x568): bit 3 set on taking
// control / cleared on giving it back (bIsLocked in
// Vehicle.h), bit 4 = bEngineOn, and bit 45 tested to
// decide bit 4 (engine on iff bit 45 clear). CONFLICT:
// Vehicle.h names bit 45 bImpounded and puts bEngineBroken
// at bit 41 (also used by TaskComplexCarDriveMission/
// Wander), but both functions below test bit 45
// (tst #0x20000000000), so the semantics "bEngineOn =
// !bEngineBroken" are INFERENSI and the Vehicle.h bit order
// from some point on is BELUM TERBUKTI. Raw bits are used
// so behaviour is exact regardless of naming.
//
// Entity status values written via CEntity::SetStatus
// (nType low 3 bits preserved, TERAMATI): 8 for the remote
// vehicle, 3 for the previous remote vehicle handed back,
// 9 for the player's own vehicle. Status names are BELUM
// TERBUKTI from this binary.
//
// Allocation sizes passed to CVehicle::operator new are
// TERAMATI immediates and match the VALIDATE_SIZE pins in
// Vehicles/Heli.h (CHeli 0xC60), Vehicles/Plane.h (CPlane
// 0xC68) and Vehicles/Automobile.h (CAutomobile 0xBC8);
// those headers cannot be included here (see Remote.h), so
// the ctors are called by asm label on the raw allocation,
// exactly as the original does.

// Declared in Core/Physical.h:234 (not included: it would
// pull in more than this file needs); same mangling.
CVehicle* FindPlayerVehicle(int32 player, bool a);

namespace {

extern "C" {
void ExtHeliCtor(void* self, int32 modelId, uint8 createdBy)
    asm("_ZN5CHeliC1Eih");
void ExtPlaneCtor(void* self, int32 modelId, uint8 createdBy)
    asm("_ZN6CPlaneC1Eih");
void ExtAutomobileCtor(void* self, int32 modelId,
                       uint8 createdBy, uint8 a)
    asm("_ZN11CAutomobileC1Eihh");
float ExtFindGroundZFor3DCoord(float x, float y, float z,
                               bool* found, CEntity** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
void ExtWorldAdd(CEntity* entity) asm("_ZN6CWorld3AddEP7CEntity");
void ExtCameraTakeControl(void* camera, CEntity* entity,
                          int16 mode, int16 switchType,
                          int32 unk)
    asm("_ZN7CCamera11TakeControlEP7CEntityssi");
void ExtCameraSetZoom(void* camera, int16 zoom)
    asm("_ZN7CCamera27SetZoomValueCamStringScriptEs");

extern CPlayerInfo players[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern uint8 theCamera[] asm("TheCamera");
extern void* vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern CMissionCleanup missionCleanUp
    asm("_ZN11CTheScripts14MissionCleanUpE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// The original recomputes Players[PlayerInFocus] at every
// access (PlayerInFocus is reloaded after calls), so do
// the same instead of caching the player pointer.
CPlayerInfo& Player() {
    return players[playerInFocus];
}

uint64& VehicleFlags(CVehicle* vehicle) {
    return At<uint64>(vehicle, 0x568);
}

// AutoPilot reset shared by Give/TakeControlOfCar: lanes,
// driving mode and mission cleared (one unaligned int32
// store at +0x4E7 in the original), temp action cleared,
// ActualSpeed/CruiseSpeed 9. Values TERAMATI; field names
// from Vehicle.h.
void ResetAutoPilot(CVehicle* vehicle) {
    vehicle->AutoPilot.TempAction = 0;
    vehicle->AutoPilot.ActualSpeed = 9.0f;
    vehicle->AutoPilot.CruiseSpeed = 9;
    vehicle->AutoPilot.OldLane = 0;
    vehicle->AutoPilot.NewLane = 0;
    vehicle->AutoPilot.DrivingMode = 0;
    vehicle->AutoPilot.Mission = 0;
}

// bEngineOn (bit 4) = !(bit 45); see the bit-45 naming
// conflict note at the top of this file.
void UpdateEngineFlag(CVehicle* vehicle) {
    uint64& flags = VehicleFlags(vehicle);
    if (flags & (uint64{1} << 45))
        flags &= ~(uint64{1} << 4);
    else
        flags |= uint64{1} << 4;
}

// Shared tail of Give/TakeControlOfCar (inlined in both in
// the original): mark the player's own vehicle, adopt the
// remote vehicle, point the camera at it. TakeControlOfCar
// additionally cleans up the previous remote vehicle
// between the FindPlayerVehicle calls and the adoption.
void MarkPlayerVehicle() {
    // Quirk (TERAMATI): FindPlayerVehicle is called twice;
    // only the second result is used, with no null check.
    if (FindPlayerVehicle(-1, false))
        FindPlayerVehicle(-1, false)->SetStatus(9);
}
void AdoptRemoteVehicle(CVehicle* vehicle, int16 switchType) {
    Player().pRemoteVehicle = vehicle;
    vehicle->RegisterReference(reinterpret_cast<CEntity**>(
        &Player().pRemoteVehicle));
    ExtCameraTakeControl(theCamera, vehicle, 18, switchType,
                         1);
    ExtCameraSetZoom(theCamera, 1);
}

} // namespace

void CRemote::GivePlayerRemoteControlledCar(float x, float y,
                                            float z,
                                            float heading,
                                            uint16 modelId) {
    CVehicle* vehicle;
    if (CModelInfo::IsHeliModel(modelId)) {
        vehicle = static_cast<CVehicle*>(
            CVehicle::operator new(0xC60));
        ExtHeliCtor(vehicle, modelId, 2);
    } else if (CModelInfo::IsPlaneModel(modelId)) {
        vehicle = static_cast<CVehicle*>(
            CVehicle::operator new(0xC68));
        ExtPlaneCtor(vehicle, modelId, 2);
    } else {
        vehicle = static_cast<CVehicle*>(
            CVehicle::operator new(0xBC8));
        ExtAutomobileCtor(vehicle, modelId, 2, 1);
    }

    // Quirk (TERAMATI): `found` points at a dead stack slot
    // that is never read; entity out-param is nullptr.
    bool found;
    const float groundZ = ExtFindGroundZFor3DCoord(
        x, y, z + 2.0f, &found, nullptr);
    const float posZ =
        groundZ +
        vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
    // Quirk (TERAMATI): m_pMat is dereferenced here with no
    // null check, yet the position write below guards it.
    vehicle->m_pMat->SetRotateZOnly(heading);
    if (vehicle->m_pMat) {
        vehicle->m_pMat->tx = x;
        vehicle->m_pMat->ty = y;
        vehicle->m_pMat->tz = posZ;
    } else {
        vehicle->m_transform.m_translate = CVector(x, y, posZ);
    }

    vehicle->SetStatus(8);
    VehicleFlags(vehicle) |= uint64{1} << 3;
    CCarCtrl::JoinCarWithRoadSystem(vehicle);
    ResetAutoPilot(vehicle);
    UpdateEngineFlag(vehicle);
    ExtWorldAdd(vehicle);
    MarkPlayerVehicle();
    AdoptRemoteVehicle(vehicle, 1);
}

void CRemote::TakeRemoteControlledCarFromPlayer(bool explode) {
    // No null check on pRemoteVehicle (TERAMATI): calling
    // this with no remote vehicle dereferences nullptr.
    CVehicle* vehicle = Player().pRemoteVehicle;
    if (vehicle->VehicleCreatedBy == 2) {
        vehicle->SetVehicleCreatedBy(1, false);
        // Pool handle: (index << 8) | flag byte, index from
        // the CPlane-sized pool stride 0xC68 (TERAMATI
        // division magic; Pools.h CVehiclePool =
        // CPool<CVehicle, CPlane>). No bounds check.
        uint8* pool = static_cast<uint8*>(vehiclePool);
        const int32 index = static_cast<int32>(
            (reinterpret_cast<uint8*>(vehicle) -
             At<uint8*>(pool, 0x0)) /
            0xC68);
        const int32 handle =
            (index << 8) | At<uint8*>(pool, 0x8)[index];
        missionCleanUp.RemoveEntityFromList(handle, 1);
        // Quirk (TERAMATI): the slot is re-read after the
        // cleanup call instead of reusing `vehicle`.
        vehicle = Player().pRemoteVehicle;
    }
    VehicleFlags(vehicle) &= ~(uint64{1} << 3);

    CPlayerInfo& player = Player();
    player.bCreateRemoteVehicleExplosion = explode;
    player.bAfterRemoteVehicleExplosion = true;
    player.TimeOfRemoteVehicleExplosion =
        CTimer::m_snTimeInMilliseconds;
    player.bFadeAfterRemoteVehicleExplosion = true;
}

void CRemote::TakeRemoteControlOfCar(CVehicle* vehicle) {
    int16 switchType = 1;
    if (CVehicle* old = Player().pRemoteVehicle) {
        old->SetStatus(3);
        if (old != vehicle)
            switchType = 2;
    }

    vehicle->AutoPilot.ActualSpeed = 9.0f;
    vehicle->AutoPilot.CruiseSpeed = 9;
    vehicle->SetStatus(8);
    VehicleFlags(vehicle) |= uint64{1} << 3;
    vehicle->AutoPilot.TempAction = 0;
    vehicle->AutoPilot.OldLane = 0;
    vehicle->AutoPilot.NewLane = 0;
    vehicle->AutoPilot.DrivingMode = 0;
    vehicle->AutoPilot.Mission = 0;
    UpdateEngineFlag(vehicle);

    MarkPlayerVehicle();
    // Slot re-read before cleanup (TERAMATI).
    if (CVehicle* old = Player().pRemoteVehicle)
        old->CleanUpOldReference(reinterpret_cast<CEntity**>(
            &Player().pRemoteVehicle));
    AdoptRemoteVehicle(vehicle, switchType);
}
