#include "TaskComplexFleeAnyMeans.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x32 int16 model index (vehicle),
// +0x5A type byte (low 3 bits; 2 vehicle, 3 ped, 4 object);
// ped +0x18 matrix (forward at matrix+0x10, dereferenced
// unchecked in ControlSubTask — quirk), +0x538 intelligence
// (vehicle scanner at +0x180, event group at +0xC8), +0x585
// flag byte (bit 0 = in vehicle, INFERENSI), +0x708 vehicle;
// vehicle +0x5A0 driver, +0x5A8 passengers, +0x5EC passenger
// count byte; model info +0x30 collision model, sphere radius
// at +0x24 (INFERENSI from the 901 construction); 928 subtask
// (CTaskComplexFleeShooting layout): base SmartFleeEntity
// fields, shoot time +0x50, shoot recover time +0x54, entity
// ptr +0x58, int16 +0x60.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtCarDriveMissionCtor(void* self, void* vehicle,
                            void* entity, int32 a, int32 b,
                            float c)
    asm("_ZN27CTaskComplexCarDriveMissionC1EP8CVehicleP7CEntityiif");
void ExtGoToPointShootingCtor(void* self, int32 moveState,
                              const CVector& target, void* entity,
                              CVector offset, float a, float b)
    asm("_ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff");
void ExtWanderCtor(void* self, int32 type, uint8 time, bool a,
                   float targetRadius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
void ExtStealCarCtor(void* self, void* vehicle)
    asm("_ZN20CTaskComplexStealCarC1EP8CVehicle");
void* ExtGetClosestVehicle(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
void ExtVectorNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
bool ExtIsVehicleStealable(const void* vehicle, const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicleRK4CPed");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtEventVehicleDamageCtor(void* self, void* vehicle,
                               void* entity, int32 weapon)
    asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
void ExtEventVehicleDamageDtor(void* self)
    asm("_ZN19CEventVehicleDamageD2Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetObjectRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern const float aimingSlowDownDistance
    asm("_ZN27CTaskComplexGoToPointAiming20ms_fSlowDownDistanceE");
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtFleeShooting[] asm("_ZTV24CTaskComplexFleeShooting")
    __attribute__((weak));
extern char vtWanderFlee[] asm("_ZTV22CTaskComplexWanderFlee")
    __attribute__((weak));
extern char vtEventVehicleDamageWeapon[]
    asm("_ZTV25CEventVehicleDamageWeapon") __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexFleeAnyMeans;

CTask* MakeCarDriveMission(CPed* ped) {
    void* task = ExtTaskNew(0x48);
    ExtCarDriveMissionCtor(task, At<void*>(ped, 0x708), nullptr, 1,
                           3, 40.0f);
    return static_cast<CTask*>(task);
}

CTask* MakeStealCar(void* vehicle) {
    void* task = ExtTaskNew(0x38);
    ExtStealCarCtor(task, vehicle);
    return static_cast<CTask*>(task);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

const int32 Self::ms_iShootTime = 4000;
const int32 Self::ms_iShootRecoverTime = 4000;
const float Self::ms_fStealCarDist = 20.0f;

Self::CTaskComplexFleeAnyMeans(CEntity* fleeEntity,
                               bool attackWhileFleeing,
                               float safeDistance, int32 fleeTime,
                               int32 shootTime,
                               int32 shootRecoverTime,
                               float stealCarDist,
                               int32 entityPosCheckPeriod,
                               float entityPosChangeThreshold)
    : CTaskComplexSmartFleeEntity(fleeEntity, false, safeDistance,
                                  fleeTime, entityPosCheckPeriod,
                                  entityPosChangeThreshold),
      m_bAttackWhileFleeing(attackWhileFleeing),
      m_iShootTime(shootTime),
      m_iShootRecoverTime(shootRecoverTime),
      m_fStealCarDist(stealCarDist),
      m_pStealVehicle(nullptr) {
    // Second registration (the base ctor already registered
    // once); the entity pointer is re-read, as in the original.
    if (m_pFleeEntity)
        ExtRegisterReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

Self::~CTaskComplexFleeAnyMeans() {
    // m_pStealVehicle is deliberately not cleaned up (quirk,
    // TERAMATI); the base dtor cleans m_pFleeEntity a second
    // time.
    if (m_pFleeEntity)
        ExtCleanUpOldReference(
            m_pFleeEntity,
            reinterpret_cast<void**>(&m_pFleeEntity));
}

CTask* Self::Clone() const {
    return new Self(m_pFleeEntity, m_bAttackWhileFleeing,
                    m_fSafeDistance, m_iFleeTime, m_iShootTime,
                    m_iShootRecoverTime, m_fStealCarDist,
                    m_iEntityPosCheckPeriod,
                    m_fEntityPosChangeThreshold);
}

int32 Self::GetTaskType() const { return 927; }

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 702: // steal car; m_pStealVehicle unchecked (quirk)
        return MakeStealCar(m_pStealVehicle);
    case 724: // car drive mission in the ped's vehicle
        return MakeCarDriveMission(ped);
    case 901: { // go to point shooting at the steal vehicle
        void* vehicle = m_pStealVehicle;
        const int16 modelIndex = At<int16>(vehicle, 0x32);
        void* colModel =
            At<void*>(modelInfoPtrs[modelIndex], 0x30);
        const float radius = At<float>(colModel, 0x24);
        void* task = ExtTaskNew(0x50);
        ExtGoToPointShootingCtor(task, 6, EntityPos(vehicle),
                                 vehicle, CVector(0.0f, 0.0f, 0.0f),
                                 radius + 0.35f,
                                 aimingSlowDownDistance);
        return static_cast<CTask*>(task);
    }
    case 912: { // wander flee, random time 0..7 (TERAMATI:
                // (rand() & 0xFFFF) * 2^-16 * 8 truncated)
        void* task = ExtTaskNew(0x38);
        const uint8 time = static_cast<uint8>(static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 8.0f));
        ExtWanderCtor(task, 7, time, false, wanderTargetRadius);
        At<void*>(task, 0) = vtWanderFlee + 0x10;
        return static_cast<CTask*>(task);
    }
    case 928: { // flee shooting, built inline (its ctor inlined
                // here in the original): flee pos +0x20 and the
                // tail padding are left untouched, move state
                // reset to 7, entity registered twice.
        void* task = ExtTaskNew(0x68);
        ExtComplexCtor(task);
        At<void*>(task, 0) = vtFleeShooting + 0x10;
        At<void*>(task, 0x18) = m_pFleeEntity;
        At<int32>(task, 0x2C) = m_iFleeTime;
        At<float>(task, 0x30) = m_fSafeDistance;
        At<bool>(task, 0x34) = m_bScream;
        At<int32>(task, 0x38) = m_iEntityPosCheckPeriod;
        At<float>(task, 0x3C) = m_fEntityPosChangeThreshold;
        At<int32>(task, 0x40) = 7;
        At<uint64>(task, 0x44) = 0; // timer start/duration
        At<uint16>(task, 0x4C) = 0; // timer flags
        At<int32>(task, 0x50) = m_iShootTime;
        At<int32>(task, 0x54) = m_iShootRecoverTime;
        At<void*>(task, 0x58) = nullptr;
        At<int16>(task, 0x60) = 0;
        if (m_pFleeEntity) {
            void** ref =
                reinterpret_cast<void**>(static_cast<uint8*>(task) +
                                         0x18);
            ExtRegisterReference(m_pFleeEntity, ref);
            if (*ref)
                ExtRegisterReference(*ref, ref);
        }
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI). The
    // m_pStealVehicle clearing differs per path (TERAMATI).
    const int32 type = m_pSubTask->GetTaskType();
    auto inOwnVehicle = [&] {
        return (At<uint8>(ped, 0x585) & 1) != 0 &&
               At<void*>(ped, 0x708) != nullptr;
    };
    switch (type) {
    case 901:
        if (!m_pStealVehicle) {
            m_pStealVehicle = nullptr;
            return CreateFirstSubTask(ped);
        }
        return MakeStealCar(m_pStealVehicle); // ptr kept
    case 724:
        if (inOwnVehicle()) {
            CTask* task = MakeCarDriveMission(ped);
            m_pStealVehicle = nullptr;
            return task;
        }
        return CreateFirstSubTask(ped); // ptr kept
    case 702:
        if (inOwnVehicle()) {
            CTask* task = MakeCarDriveMission(ped);
            m_pStealVehicle = nullptr;
            return task;
        } else {
            CTask* task = CreateFirstSubTask(ped);
            m_pStealVehicle = nullptr;
            return task;
        }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (At<void*>(ped, 0x708) && (At<uint8>(ped, 0x585) & 1))
        return CreateSubTask(724, ped);
    return CreateSubTask(m_bAttackWhileFleeing ? 928 : 912, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pFleeEntity)
        return m_pSubTask->MakeAbortable(ped, 0, nullptr)
                   ? nullptr
                   : m_pSubTask;
    void* intelligence = At<void*>(ped, 0x538);
    void* vehicle = ExtGetClosestVehicle(
        static_cast<uint8*>(intelligence) + 0x180);
    if (!vehicle)
        return m_pSubTask;
    const int32 type = m_pSubTask->GetTaskType();
    if (type != 928 && m_pSubTask->GetTaskType() != 912)
        return m_pSubTask;
    const CVector& pedPos = EntityPos(ped);
    const CVector& fleePos = EntityPos(m_pFleeEntity);
    const float dx = pedPos.x - fleePos.x;
    const float dy = pedPos.y - fleePos.y;
    const float dz = pedPos.z - fleePos.z;
    // Original accumulates dy, then dx, then dz (TERAMATI).
    const float distSqr = dz * dz + (dx * dx + dy * dy);
    if (distSqr <= m_fStealCarDist * m_fStealCarDist)
        return m_pSubTask;
    const CVector& vehiclePos = EntityPos(vehicle);
    CVector toVehicle(vehiclePos.x - pedPos.x,
                      vehiclePos.y - pedPos.y,
                      vehiclePos.z - pedPos.z);
    ExtVectorNormalise(&toVehicle);
    // Ped matrix dereferenced unchecked (quirk, TERAMATI).
    const void* matrix = At<void*>(ped, 0x18);
    const float dot = toVehicle.x * At<float>(matrix, 0x10) +
                      toVehicle.y * At<float>(matrix, 0x14) +
                      toVehicle.z * At<float>(matrix, 0x18);
    if (dot <= 0.0f)
        return m_pSubTask;
    if (!ExtIsVehicleStealable(vehicle, ped))
        return m_pSubTask;
    if (m_pStealVehicle)
        ExtCleanUpOldReference(
            m_pStealVehicle,
            reinterpret_cast<void**>(&m_pStealVehicle));
    m_pStealVehicle = static_cast<CVehicle*>(vehicle);
    ExtRegisterReference(
        vehicle, reinterpret_cast<void**>(&m_pStealVehicle));

    int32 nextType;
    if (m_bAttackWhileFleeing) {
        // Notify every non-player occupant with a vehicle
        // damage (weapon) event, weapon type 22, event type
        // 706 (TERAMATI).
        auto notify = [&](void* occupant) {
            if (!occupant || ExtIsPlayer(occupant))
                return;
            alignas(8) char event[0x30];
            ExtEventVehicleDamageCtor(event, vehicle, ped, 22);
            At<int16>(event, 0xE) = 706;
            At<void*>(event, 0) = vtEventVehicleDamageWeapon + 0x10;
            void* occupantIntelligence = At<void*>(occupant, 0x538);
            ExtEventGroupAdd(
                static_cast<uint8*>(occupantIntelligence) + 0xC8,
                event, false);
            ExtEventVehicleDamageDtor(event);
        };
        notify(At<void*>(vehicle, 0x5A0));
        const int32 passengers = At<uint8>(vehicle, 0x5EC);
        for (int32 i = 0; i < passengers; ++i)
            notify(At<void*>(vehicle, 0x5A8 + i * 8));
        nextType = 901;
    } else {
        // Vehicle vtable slot 58 (+0x1D0) with arg 0; name
        // BELUM TERBUKTI.
        using VehicleCheck = bool (*)(void*, int32);
        void** vtable = At<void**>(vehicle, 0);
        if (!reinterpret_cast<VehicleCheck>(vtable[58])(vehicle,
                                                         0))
            return m_pSubTask;
        nextType = 702;
    }
    if (!m_pSubTask->MakeAbortable(ped, 0, nullptr))
        return m_pSubTask;
    return CreateSubTask(nextType, ped);
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 927) {
        ExtClassSerializeError(927, GetTaskType());
        return;
    }
    if (!m_pFleeEntity) {
        SaveValue<int32>(0); // not -1, and no early return
    } else {
        const int32 entityType = At<uint8>(m_pFleeEntity, 0x5A) & 7;
        SaveValue<int32>(entityType);
        switch (entityType) {
        case 2:
            SaveValue<int32>(ExtGetVehicleRef(m_pFleeEntity));
            break;
        case 3:
            SaveValue<int32>(ExtGetPedRef(m_pFleeEntity));
            break;
        case 4:
            SaveValue<int32>(ExtGetObjectRef(m_pFleeEntity));
            break;
        default:
            break; // type only, no ref (TERAMATI)
        }
    }
    // The bool is saved in place, without the malloc copy the
    // other values get (TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bAttackWhileFleeing, 1);
    SaveValue<float>(m_fSafeDistance);
    SaveValue<int32>(m_iFleeTime);
    SaveValue<int32>(m_iShootTime);
    SaveValue<int32>(m_iShootRecoverTime);
    SaveValue<float>(m_fStealCarDist);
    SaveValue<int32>(m_iEntityPosCheckPeriod);
    SaveValue<float>(m_fEntityPosChangeThreshold);
}

CTask* Self::CreateTask() {
    const int32 entityType = LoadValue<int32>();
    void* entity = nullptr;
    switch (entityType) {
    case 2: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetVehicle(ref);
        break;
    }
    case 3: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetPed(ref);
        break;
    }
    case 4: {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = ExtGetObject(ref);
        break;
    }
    default:
        break; // no ref load (TERAMATI)
    }
    // Loaded but overwritten unused; every ctor argument below
    // is shifted one slot against Serialize (quirk, TERAMATI —
    // see header).
    (void)LoadValue<bool>();
    const float safeDistance = LoadValue<float>();
    const int32 fleeTime = LoadValue<int32>();
    const int32 shootTime = LoadValue<int32>();
    const int32 shootRecoverTime = LoadValue<int32>();
    const float stealCarDist = LoadValue<float>();
    const int32 entityPosCheckPeriod = LoadValue<int32>();
    const float entityPosChangeThreshold = LoadValue<float>();
    return new Self(static_cast<CEntity*>(entity),
                    safeDistance != 0.0f,
                    static_cast<float>(fleeTime), shootTime,
                    shootRecoverTime,
                    static_cast<int32>(stealCarDist),
                    static_cast<float>(entityPosCheckPeriod),
                    static_cast<int32>(entityPosChangeThreshold),
                    ms_fEntityPosChangeThreshold);
}
