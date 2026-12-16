#include "TaskComplexGoToPointShooting.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Entity: +0x5A
// type byte (low 3 bits; 2 vehicle, 3 ped, 4 object —
// names INFERENSI from the pool getters used).

namespace {

extern "C" {
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGettPoolObjRef(void* object)
    asm("_Z14GettPoolObjRefP7CObject");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexGoToPointShooting;

// Same save/load helpers as the Aiming class (TERAMATI:
// fence first when UseDataFence, value copied through a
// malloc'd buffer on save; fence consumed with
// UseDataFence temporarily cleared on load).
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

// The original inlines the Aiming ctor here (TERAMATI);
// delegating is the same stores.
Self::CTaskComplexGoToPointShooting(int32 moveState,
                                    const CVector& movePos,
                                    CEntity* aimEntity,
                                    CVector aimPos,
                                    float moveTargetRadius,
                                    float slowDownDistance)
    : CTaskComplexGoToPointAiming(moveState, movePos,
                                  aimEntity, aimPos,
                                  moveTargetRadius,
                                  slowDownDistance) {}

// Defaulted: the original D0 inlines the Aiming dtor body
// (CleanUpOldReference) then CTaskComplex::~CTaskComplex
// and CTask::operator delete; its D1 slot points at the
// Aiming D2 (ICF, TERAMATI vtable).
Self::~CTaskComplexGoToPointShooting() = default;

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vecMovePos, m_pAimEntity,
                    m_vecAimPos, m_fMoveTargetRadius,
                    m_fSlowDownDistance);
}

int32 Self::GetTaskType() const { return 901; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 901) {
        ExtClassSerializeError(901, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    // Move position before the aim entity/position, and
    // radius/slow-down saved at the end — both unlike
    // Aiming (TERAMATI).
    SaveValue<CVector>(m_vecMovePos);
    if (m_pAimEntity) {
        SaveValue<int32>(At<uint8>(m_pAimEntity, 0x5A) & 7);
        // The type byte is re-read for this branch, not
        // reused from the saved value (TERAMATI). Types
        // other than 2/3/4 save no pool reference (quirk).
        const int32 type = At<uint8>(m_pAimEntity, 0x5A) & 7;
        if (type == 2)
            SaveValue<int32>(
                ExtGettPoolVehicleRef(m_pAimEntity));
        else if (type == 4)
            SaveValue<int32>(ExtGettPoolObjRef(m_pAimEntity));
        else if (type == 3)
            SaveValue<int32>(ExtGettPoolPedRef(m_pAimEntity));
    } else {
        SaveValue<int32>(0);
    }
    SaveValue<CVector>(m_vecAimPos);
    SaveValue<float>(m_fMoveTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector movePos = LoadValue<CVector>();
    const int32 entityType = LoadValue<int32>();
    CEntity* aimEntity = nullptr;
    if (entityType == 2 || entityType == 4 ||
        entityType == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            void* entity = entityType == 2
                               ? ExtGetVehicle(ref)
                           : entityType == 4
                               ? ExtGetObject(ref)
                               : ExtGetPed(ref);
            aimEntity = static_cast<CEntity*>(entity);
        }
    }
    const CVector aimPos = LoadValue<CVector>();
    // Radius/slow-down come from the stream, not the
    // Aiming class statics (TERAMATI).
    const float moveTargetRadius = LoadValue<float>();
    const float slowDownDistance = LoadValue<float>();
    return new Self(moveState, movePos, aimEntity, aimPos,
                    moveTargetRadius, slowDownDistance);
}
