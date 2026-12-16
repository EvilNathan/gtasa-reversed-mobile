#include "CollisionEventScanner.h"

#include <cmath>
#include <cstddef>
#include <cstring>

#include "../Core/Vector.h" // CVector

// CCollisionEventScanner::ScanForCollisionEvents body; see
// CollisionEventScanner.h. External dependencies are declared
// with their original mangled names (TERAMATI via PLT/GOT
// relocations of the locked build). CPed/CEntity/CVehicle fields
// are reached by raw offset because Ped.h carries a stand-in
// CPedIntelligence and cannot be included here; offsets/names
// are from the canonical headers (Ped.h / Entity.h /
// Vehicle.h / Placeable.h / Matrix.h) unless noted:
//   entity +0x08 transform (pos, heading +0x14), +0x18 m_pMat,
//   +0x28 m_nFlags (uint64), +0x5A m_info (low 3 bits type:
//   1 building, 2 vehicle, 3 ped, 4 object), +0x64 physical
//   flags, +0x68 m_vecMoveSpeed, +0x7C turn speed z (name
//   INFERENSI), +0x150 m_pAttachToEntity, +0x180
//   m_pNOCollisionVehicle.
//   ped +0xB0 m_fMass, +0x124 m_fDamageImpulseMagnitude,
//   +0x128 m_pDamageEntity, +0x130 m_vecDamageNormal, +0x13C
//   m_vecDamagePos, +0x148 m_nDamagedPieceType, +0x538
//   m_pPedIntelligence, +0x540 m_pPlayerData (+0x08 clothes
//   desc), +0x584 m_nPedFlags (bit0 standing, bit8 in vehicle),
//   +0x63C m_acquaintances, +0x6BC m_vecCurrentVelocity,
//   +0x6D8 m_pGroundPhysical, +0x6F8 m_pEntityStandingOn,
//   +0x720 m_nPedType.
//   vehicle +0x738 m_vehicleType (6 = trailer, INFERENSI).
//   intelligence +0x08 CTaskManager, +0xC8 CEventGroup, +0x2B0
//   CMentalState fields (count byte +0x00, start +0x04,
//   duration +0x08, active +0x0C, flag +0x0D; exact member
//   names BELUM TERBUKTI), task +0x10 move state (name
//   INFERENSI). Matrix fields xx/yx/zx at +0x00/+0x04/+0x08,
//   xy/yy at +0x10/+0x14, translation at +0x30. ColModel
//   bounding box min +0x00, max +0x0C.

// Weak references only: these vtables are never defined/stubbed
// here (address point is +0x10, TERAMATI). The original builds
// the derived events by constructing the base collision event
// (C2) and overwriting the vptr, exactly as reproduced below.
extern char kVTablePlayerCollisionWithPed[]
    asm("_ZTV28CEventPlayerCollisionWithPed")
    __attribute__((weak));
extern char kVTablePedCollisionWithPlayer[]
    asm("_ZTV28CEventPedCollisionWithPlayer")
    __attribute__((weak));
extern char kVTableAcquaintancePedHate[]
    asm("_ZTV25CEventAcquaintancePedHate") __attribute__((weak));
extern char kVTableSoundQuiet[] asm("_ZTV16CEventSoundQuiet")
    __attribute__((weak));

extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- external functions (original mangled names) ----
void* TaskManagerGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
bool TaskIsGoToTask(const void* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
bool EventGroupAdd(void* group, void* event, bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* GetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
bool PedIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void PedKillPedWithCar(void* ped, void* vehicle, float impulse,
                       bool b)
    asm("_ZN4CPed14KillPedWithCarEP8CVehiclefb");
void PedSay(void* ped, uint16 sound, uint32 delay, float volume,
            uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
int32 PedGetLocalDirection(void* ped, const void* dir2d)
    asm("_ZN4CPed17GetLocalDirectionERK9CVector2D");
bool WeaponGenerateDamageEvent(void* ped, void* entity,
                               int32 weaponType, int32 damage,
                               int32 pieceType, int32 dir)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity"
        "11eWeaponTypei14ePedPieceTypesi");
int32 ComputePedHitSide(const void* ped, const void* vehicle)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
uint32 AcquaintanceGetAcquaintances(const void* acquaintance,
                                    int32 type)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
uint32 PedTypeGetPedFlag(int32 pedType)
    asm("_ZN8CPedType10GetPedFlagEi");
void* EntityGetColModel(void* entity)
    asm("_ZN7CEntity11GetColModelEv");
void EntityRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void EntityCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
CVector MatrixMulVector(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
float GeneralLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void VectorNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
bool ClothesGetIsWearingBalaclava(void* clothes)
    asm("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv");

// Stack-event ctor/dtor pairs, exactly as called originally
// (C1/D1, or C2/D2 where a derived vptr is overwritten after).
void EventBuildingCollisionCtor(void* self, uint16 piece,
                                float impulse, const void* entity,
                                const CVector& normal,
                                const CVector& pos, int32 moveState)
    asm("_ZN23CEventBuildingCollisionC1EtfPK9CBuildingRK7CVector"
        "S5_i");
void EventBuildingCollisionDtor(void* self)
    asm("_ZN23CEventBuildingCollisionD1Ev");
void EventObjectCollisionCtor(void* self, uint16 piece,
                              float impulse, const void* entity,
                              const CVector& normal,
                              const CVector& pos, int32 moveState)
    asm("_ZN21CEventObjectCollisionC1EtfPK7CObjectRK7CVectorS5_i");
void EventObjectCollisionDtor(void* self)
    asm("_ZN21CEventObjectCollisionD1Ev");
void EventVehicleCollisionCtor(void* self, uint16 piece,
                               float impulse, const void* entity,
                               const CVector& normal,
                               const CVector& pos, int32 moveState,
                               uint16 arg)
    asm("_ZN22CEventVehicleCollisionC1EtfPK8CVehicleRK7CVector"
        "S5_it");
void EventVehicleCollisionDtor(void* self)
    asm("_ZN22CEventVehicleCollisionD1Ev");
void EventPedCollisionCtorC1(void* self, uint16 piece,
                             float impulse, const void* other,
                             const CVector& normal,
                             const CVector& pos, int32 moveState,
                             int32 otherMoveState)
    asm("_ZN25CEventPedCollisionWithPedC1EtfPK4CPedRK7CVector"
        "S5_ii");
void EventPedCollisionCtorC2(void* self, uint16 piece,
                             float impulse, const void* other,
                             const CVector& normal,
                             const CVector& pos, int32 moveState,
                             int32 otherMoveState)
    asm("_ZN25CEventPedCollisionWithPedC2EtfPK4CPedRK7CVector"
        "S5_ii");
void EventPedCollisionDtorD1(void* self)
    asm("_ZN25CEventPedCollisionWithPedD1Ev");
void EventPedCollisionDtorD2(void* self)
    asm("_ZN25CEventPedCollisionWithPedD2Ev");
void EventAcquaintancePedCtor(void* self, void* ped)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
void EventAcquaintancePedDtor(void* self)
    asm("_ZN21CEventAcquaintancePedD2Ev");
void EventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void EventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD2Ev");
void EventDamageCtor(void* self, void* inflictor, uint32 time,
                     int32 weaponType, int32 pieceType,
                     uint8 pedHitDir, bool a, bool b)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
void EventDamageDtor(void* self) asm("_ZN12CEventDamageD1Ev");
bool EventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void DamageCalcCtor(void* self, const void* inflictor,
                    float impulse, int32 weaponType,
                    int32 pieceType, bool b)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
void DamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void DamageCalcCompute(void* self, void* ped, void* response,
                       bool b)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponse"
        "EP4CPedR18CPedDamageResponseb");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

uint32 EntityType(const void* entity) {
    return FieldAt<uint8>(entity, 0x5A) & 7;
}

// Move state of the ped's simplest active task when it is a
// go-to task, else 1 (TERAMATI; repeated for both peds).
int32 MoveStateOf(const void* ped) {
    void* intelligence = FieldAt<void*>(ped, 0x538);
    void* task = TaskManagerGetSimplestActiveTask(
        static_cast<char*>(intelligence) + 0x8);
    if (task && TaskIsGoToTask(task))
        return FieldAt<int32>(task, 0x10);
    return 1;
}

// Position pointer: matrix translation when allocated, else
// the simple transform (TERAMATI).
const CVector& PositionOf(const void* entity) {
    void* matrix = FieldAt<void*>(entity, 0x18);
    if (matrix)
        return FieldAt<CVector>(matrix, 0x30);
    return FieldAt<CVector>(entity, 0x8);
}

// Mental-state say timer update (TERAMATI; member names BELUM
// TERBUKTI, see header note in this file).
void UpdateMentalTimer(void* intelligence) {
    char* mental = static_cast<char*>(intelligence) + 0x2B0;
    if (!FieldAt<uint8>(mental, 0xC))
        return;
    uint32 start;
    uint32 now;
    if (FieldAt<uint8>(mental, 0xD)) {
        FieldAt<uint8>(mental, 0xD) = 0;
        now = ext_timeMs;
        start = now;
        FieldAt<uint32>(mental, 0x4) = now;
    } else {
        start = FieldAt<uint32>(mental, 0x4);
        now = ext_timeMs;
    }
    if (FieldAt<uint32>(mental, 0x8) + start > now)
        return;
    FieldAt<uint32>(mental, 0x4) = now;
    FieldAt<uint32>(mental, 0x8) = 3000;
    FieldAt<uint8>(mental, 0xC) = 1;
    FieldAt<uint8>(mental, 0x0) =
        static_cast<uint8>(FieldAt<uint8>(mental, 0x0) + 1);
}

// Acquaintance-hate event when the other ped's type flag is in
// the ped's acquaintances of type 4 (TERAMATI).
void MaybeAddHateEvent(void* ped, void* other, void* group) {
    uint32 acquaintances = AcquaintanceGetAcquaintances(
        static_cast<char*>(ped) + 0x63C, 4);
    if (!(PedTypeGetPedFlag(FieldAt<int32>(other, 0x720)) &
          acquaintances))
        return;
    alignas(16) char event[0x20];
    EventAcquaintancePedCtor(event, other);
    FieldAt<void*>(event, 0) = kVTableAcquaintancePedHate + 0x10;
    EventGroupAdd(group, event, false);
    EventAcquaintancePedDtor(event);
}

} // namespace

// 0x5BB1F4
void CCollisionEventScanner::ScanForCollisionEvents(
    CPed& pedRef, CEventGroup* eventGroup) {
    // Function-local statics in .bss (0xC8C348 / 0xC8C34C,
    // zero-initialised, TERAMATI).
    static uint32 nLastBumpSoundEvent = 0;
    static uint32 nLastDoorSoundEvent = 0;

    void* ped = &pedRef;
    void* group = eventGroup;
    void* entity = FieldAt<void*>(ped, 0x128);
    if (!entity)
        goto exit;
    if (FieldAt<float>(ped, 0x124) == 0.0f)
        goto exit;
    {
        const int32 pedMoveState = MoveStateOf(ped);
        entity = FieldAt<void*>(ped, 0x128);
        switch (EntityType(entity)) {
        case 1: { // building
            alignas(16) char event[0x38];
            EventBuildingCollisionCtor(
                event, FieldAt<uint16>(ped, 0x148),
                FieldAt<float>(ped, 0x124), entity,
                FieldAt<CVector>(ped, 0x130),
                FieldAt<CVector>(ped, 0x13C), pedMoveState);
            EventGroupAdd(group, event, false);
            EventBuildingCollisionDtor(event);
            goto balaclava;
        }
        case 2: { // vehicle
            if (m_bAlreadyHitByCar)
                goto balaclava;
            const CVector& moveSpeed =
                FieldAt<CVector>(entity, 0x68);
            const float velSqr =
                moveSpeed.z * moveSpeed.z +
                (moveSpeed.x * moveSpeed.x +
                 moveSpeed.y * moveSpeed.y);
            // Trailer fast path: kill outright at 15.0.
            if (FieldAt<int32>(entity, 0x738) == 6 &&
                (FieldAt<uint8>(entity, 0x64) & 0x4) &&
                (FieldAt<uint8>(ped, 0x28) & 0x10) &&
                (FieldAt<uint8>(ped, 0x584) & 0x1) &&
                velSqr > 0.0001f &&
                !FieldAt<void*>(ped, 0x6D8))
                PedKillPedWithCar(ped, entity, 15.0f, false);
            if (velSqr <= 0.0025f /* ms_fMinVelToDamagePedSqr */) {
                // Slow: damage event if attached to a vehicle,
                // else a vehicle-collision event (non-player).
                void* attach = FieldAt<void*>(ped, 0x150);
                if (attach && EntityType(attach) == 2)
                    goto vehicleDamage;
                if (PedIsPlayer(ped))
                    goto balaclava;
                {
                    alignas(16) char event[0x40];
                    EventVehicleCollisionCtor(
                        event, FieldAt<uint16>(ped, 0x148),
                        FieldAt<float>(ped, 0x124), entity,
                        FieldAt<CVector>(ped, 0x130),
                        FieldAt<CVector>(ped, 0x13C),
                        MoveStateOf(ped), 0);
                    EventGroupAdd(group, event, false);
                    EventVehicleCollisionDtor(event);
                }
                goto balaclava;
            }
            {
                // Fast: impulse reduced by head-on velocity.
                float impulse = FieldAt<float>(ped, 0x124);
                if (FieldAt<uint8>(ped, 0x584) & 0x1) {
                    const CVector& normal =
                        FieldAt<CVector>(ped, 0x130);
                    const float dot =
                        normal.x *
                            FieldAt<float>(ped, 0x6BC) +
                        normal.y *
                            FieldAt<float>(ped, 0x6C0);
                    if (dot < 0.0f)
                        impulse = std::fmax(
                            impulse +
                                dot * FieldAt<float>(ped, 0xB0),
                            0.0f);
                }
                if (!PedIsPlayer(ped)) {
                    void* attach = FieldAt<void*>(ped, 0x150);
                    if (attach && EntityType(attach) == 2)
                        goto vehicleDamage;
                    // Quirk TERAMATI: raw impulse, not the
                    // adjusted one.
                    PedKillPedWithCar(
                        ped, entity,
                        FieldAt<float>(ped, 0x124), false);
                    goto balaclava;
                }
                // Player: kill only when the vehicle is
                // heading into the ped (angle + dot checks).
                void* matrix = FieldAt<void*>(entity, 0x18);
                float heading;
                if (matrix)
                    heading = std::atan2(
                        -FieldAt<float>(matrix, 0x10),
                        FieldAt<float>(matrix, 0x14));
                else
                    heading = FieldAt<float>(entity, 0x14);
                // Quirk TERAMATI: GetColModel is called twice.
                void* colModel = EntityGetColModel(entity);
                const CVector boundMin =
                    FieldAt<CVector>(colModel, 0x0);
                colModel = EntityGetColModel(entity);
                const CVector boundMax =
                    FieldAt<CVector>(colModel, 0xC);
                CVector centre(
                    (boundMin.x + boundMax.x) * 0.5f,
                    (boundMin.y + boundMax.y) * 0.5f,
                    (boundMin.z + boundMax.z) * 0.5f);
                // Quirk TERAMATI: m_pMat is dereferenced with
                // no null check here (crashes if the heading
                // came from the simple transform).
                centre = MatrixMulVector(matrix, centre);
                const CVector& pedPos = PositionOf(ped);
                const float angleDiff = GeneralLimitRadianAngle(
                    heading -
                    std::atan2(-(centre.x - pedPos.x),
                               centre.y - pedPos.y));
                const float boundAngle =
                    std::atan2(boundMax.y - boundMin.y,
                               boundMax.x - boundMin.x);
                const CVector& vehPos = PositionOf(entity);
                CVector dir(pedPos.x - vehPos.x,
                            pedPos.y - vehPos.y,
                            pedPos.z - vehPos.z);
                VectorNormalise(&dir);
                float dot;
                const float absAngle = std::fabs(angleDiff);
                if (absAngle < boundAngle ||
                    absAngle > 3.1415927f - boundAngle) {
                    // Quirk TERAMATI: the y term is subtracted
                    // when angleDiff > 0, added otherwise.
                    if (angleDiff > 0.0f)
                        dot = FieldAt<float>(matrix, 0x8) *
                                  moveSpeed.z -
                              (FieldAt<float>(matrix, 0x4) *
                                   moveSpeed.y -
                               FieldAt<float>(matrix, 0x0) *
                                   moveSpeed.x);
                    else
                        dot = FieldAt<float>(matrix, 0x8) *
                                  moveSpeed.z +
                              (FieldAt<float>(matrix, 0x0) *
                                   moveSpeed.x +
                               FieldAt<float>(matrix, 0x4) *
                                   moveSpeed.y);
                } else {
                    dot = dir.x * moveSpeed.x +
                          dir.y * moveSpeed.y +
                          dir.z * moveSpeed.z;
                }
                if (dot <= 0.1f)
                    goto balaclava;
                PedKillPedWithCar(ped, entity,
                                  std::fmin(impulse, 20.0f),
                                  false);
                goto balaclava;
            }
        vehicleDamage: {
            const int32 hitSide =
                ComputePedHitSide(ped, entity);
            alignas(16) char calc[0x18];
            DamageCalcCtor(calc, entity,
                           FieldAt<float>(ped, 0x124), 49, 3,
                           false);
            alignas(16) char event[0x50];
            EventDamageCtor(
                event, entity, ext_timeMs, 49, 3,
                static_cast<uint8>(hitSide), false,
                (FieldAt<uint64>(ped, 0x584) >> 8) & 1);
            if (EventDamageAffectsPed(event, ped))
                DamageCalcCompute(calc, ped, event + 0x40,
                                  true);
            EventDamageDtor(event);
            DamageCalcDtor(calc);
            goto balaclava;
        }
        }
        case 3: { // ped
            void* other = entity;
            const int32 otherMoveState = MoveStateOf(other);
            alignas(16) char event[0x40];
            if (PedIsPlayer(ped)) {
                EventPedCollisionCtorC2(
                    event, FieldAt<uint16>(ped, 0x148),
                    FieldAt<float>(ped, 0x124), other,
                    FieldAt<CVector>(ped, 0x130),
                    FieldAt<CVector>(ped, 0x13C), pedMoveState,
                    otherMoveState);
                FieldAt<void*>(event, 0) =
                    kVTablePlayerCollisionWithPed + 0x10;
                EventGroupAdd(group, event, false);
                PedSay(other, 28, 0, 1.0f, 0, 0, 0);
                EventPedCollisionDtorD2(event);
            } else if (PedIsPlayer(other)) {
                EventPedCollisionCtorC2(
                    event, FieldAt<uint16>(ped, 0x148),
                    FieldAt<float>(ped, 0x124), other,
                    FieldAt<CVector>(ped, 0x130),
                    FieldAt<CVector>(ped, 0x13C), pedMoveState,
                    otherMoveState);
                FieldAt<void*>(event, 0) =
                    kVTablePedCollisionWithPlayer + 0x10;
                EventGroupAdd(group, event, false);
                UpdateMentalTimer(FieldAt<void*>(ped, 0x538));
                PedSay(ped, 28, 0, 1.0f, 0, 0, 0);
                MaybeAddHateEvent(ped, other, group);
                EventPedCollisionDtorD2(event);
            } else {
                EventPedCollisionCtorC1(
                    event, FieldAt<uint16>(ped, 0x148),
                    FieldAt<float>(ped, 0x124), other,
                    FieldAt<CVector>(ped, 0x130),
                    FieldAt<CVector>(ped, 0x13C), pedMoveState,
                    otherMoveState);
                EventGroupAdd(group, event, false);
                EventPedCollisionDtorD1(event);
            }
            if (FieldAt<void*>(other, 0x128))
                goto balaclava;
            // Reciprocal event for the other ped. Quirk
            // TERAMATI: move states are not swapped.
            {
                const CVector& normal =
                    FieldAt<CVector>(ped, 0x130);
                const CVector negNormal(-normal.x, -normal.y,
                                        -normal.z);
                void* otherGroup =
                    static_cast<char*>(
                        FieldAt<void*>(other, 0x538)) +
                    0xC8;
                alignas(16) char recip[0x40];
                if (PedIsPlayer(other)) {
                    EventPedCollisionCtorC2(
                        recip, FieldAt<uint16>(ped, 0x148),
                        FieldAt<float>(ped, 0x124), ped,
                        negNormal,
                        FieldAt<CVector>(ped, 0x13C),
                        pedMoveState, otherMoveState);
                    FieldAt<void*>(recip, 0) =
                        kVTablePlayerCollisionWithPed + 0x10;
                    EventGroupAdd(otherGroup, recip, false);
                    EventPedCollisionDtorD2(recip);
                } else if (PedIsPlayer(ped)) {
                    EventPedCollisionCtorC2(
                        recip, FieldAt<uint16>(ped, 0x148),
                        FieldAt<float>(ped, 0x124), ped,
                        negNormal,
                        FieldAt<CVector>(ped, 0x13C),
                        pedMoveState, otherMoveState);
                    FieldAt<void*>(recip, 0) =
                        kVTablePedCollisionWithPlayer + 0x10;
                    EventGroupAdd(otherGroup, recip, false);
                    UpdateMentalTimer(
                        FieldAt<void*>(other, 0x538));
                    MaybeAddHateEvent(other, ped, otherGroup);
                    EventPedCollisionDtorD2(recip);
                } else {
                    EventPedCollisionCtorC1(
                        recip, FieldAt<uint16>(ped, 0x148),
                        FieldAt<float>(ped, 0x124), ped,
                        negNormal,
                        FieldAt<CVector>(ped, 0x13C),
                        pedMoveState, otherMoveState);
                    EventGroupAdd(otherGroup, recip, false);
                    EventPedCollisionDtorD1(recip);
                }
            }
            goto balaclava;
        }
        case 4: { // object
            const float impulse = FieldAt<float>(ped, 0x124);
            float adjusted = impulse;
            const bool standing =
                FieldAt<uint8>(ped, 0x584) & 0x1;
            const bool noDamageFlags =
                FieldAt<uint64>(entity, 0x28) & 0x40004;
            if (standing && !noDamageFlags) {
                const CVector& normal =
                    FieldAt<CVector>(ped, 0x130);
                const float dot =
                    normal.x * FieldAt<float>(ped, 0x6BC) +
                    normal.y * FieldAt<float>(ped, 0x6C0);
                if (dot < 0.0f)
                    adjusted = std::fmax(
                        impulse +
                            dot * FieldAt<float>(ped, 0xB0),
                        0.0f);
            }
            const float threshold =
                FieldAt<void*>(ped, 0x540) ? 2.0f : 1.0f;
            if (adjusted > threshold && !noDamageFlags &&
                standing &&
                entity != FieldAt<void*>(ped, 0x6F8) &&
                FieldAt<void*>(entity, 0x150) != entity) {
                const CVector& normal =
                    FieldAt<CVector>(ped, 0x130);
                const float dir2d[2] = {-normal.x, -normal.y};
                const int32 dir =
                    PedGetLocalDirection(ped, dir2d);
                WeaponGenerateDamageEvent(
                    ped, entity, 54,
                    static_cast<int32>(adjusted *
                                       (10.0f / threshold)),
                    3, dir);
                FieldAt<void*>(ped, 0x180) =
                    FieldAt<void*>(ped, 0x128);
                goto balaclava;
            }
            alignas(16) char event[0x38];
            EventObjectCollisionCtor(
                event, FieldAt<uint16>(ped, 0x148), impulse,
                entity, FieldAt<CVector>(ped, 0x130),
                FieldAt<CVector>(ped, 0x13C), pedMoveState);
            EventGroupAdd(group, event, false);
            EventObjectCollisionDtor(event);
            goto balaclava;
        }
        default:
            goto balaclava;
        }
    }
balaclava: {
    // Player-only bump/door sound (balaclava) check.
    void* playerData = FieldAt<void*>(ped, 0x540);
    if (!playerData)
        goto exit;
    entity = FieldAt<void*>(ped, 0x128);
    const uint32 type = EntityType(entity);
    if (type != 4 && type != 1)
        goto exit;
    if (!ClothesGetIsWearingBalaclava(
            FieldAt<void*>(playerData, 0x8)))
        goto exit;
    entity = FieldAt<void*>(ped, 0x128);
    float volume;
    if (static_cast<uint8>(EntityType(entity) - 2) <= 2 &&
        (FieldAt<uint8>(entity, 0x64) & 0x20)) {
        // Door swing.
        if (std::fabs(FieldAt<float>(entity, 0x7C)) <= 0.04f)
            goto exit;
        if (ext_timeMs <= nLastDoorSoundEvent + 2000)
            goto exit;
        volume = 40.0f;
        nLastDoorSoundEvent = ext_timeMs;
    } else {
        const float impulse = FieldAt<float>(ped, 0x124);
        if (impulse <= 1.0f)
            goto exit;
        if (ext_timeMs <= nLastBumpSoundEvent + 1000)
            goto exit;
        volume = impulse > 3.0f ? 40.0f : 30.0f;
        nLastBumpSoundEvent = ext_timeMs;
    }
    // CEventSoundQuiet built inline (base C2 + vptr + fields).
    alignas(16) char event[0x38];
    EventEditableResponseCtor(event);
    FieldAt<void*>(event, 0) = kVTableSoundQuiet + 0x10;
    FieldAt<void*>(event, 0x18) = ped;
    FieldAt<float>(event, 0x20) = volume;
    // Exact original stores: -1 as a qword at +0x24, zero
    // qword at +0x2C (unaligned).
    const uint64 minusOne = ~uint64(0);
    const uint64 zero = 0;
    std::memcpy(event + 0x24, &minusOne, 8);
    std::memcpy(event + 0x2C, &zero, 8);
    EntityRegisterReference(
        ped, reinterpret_cast<void**>(event + 0x18));
    if (FieldAt<int32>(event, 0x24) == -1) {
        FieldAt<int32>(event, 0x24) =
            static_cast<int32>(ext_timeMs);
        FieldAt<CVector>(event, 0x28) = PositionOf(ped);
    }
    EventGroupAdd(GetEventGlobalGroup(), event, false);
    if (FieldAt<void*>(event, 0x18))
        EntityCleanUpOldReference(
            FieldAt<void*>(event, 0x18),
            reinterpret_cast<void**>(event + 0x18));
    FieldAt<void*>(event, 0) = kVTableSoundQuiet + 0x10;
    EventEditableResponseDtor(event);
}
exit:
    m_bAlreadyHitByCar = false;
}
