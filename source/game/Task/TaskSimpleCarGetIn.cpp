#include "TaskSimpleCarGetIn.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x18 matrix pointer (floats +0x10..0x18),
// vehicle+0x64 flag uint32, vehicle+0xB0 float (name BELUM
// TERBUKTI), vehicle+0x4A8 handling pointer (anim-group byte
// at +0xDE, names INFERENSI), vehicle+0x568 flag qword,
// vehicle+0x738 int32 (INFERENSI m_vehicleType), ped+0x20
// clump (INFERENSI), anim+0x28 pointer (float at its +0x18),
// anim+0x34 float (INFERENSI m_fBlendDelta), anim+0x38 float
// time, anim+0x44 int16 anim id, anim+0x46 flag byte (names
// INFERENSI), vehicle anim group stride 0x94. Vehicle
// virtuals by vtable slot: 38/39 door queries (slot names
// INFERENSI IsDoorClosed/IsDoorMissing(uint32) from
// Vehicles/Vehicle.h).

namespace {

extern "C" {
void ExtRegisterReference(void* vehicle, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* vehicle, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
int32 ExtGetGroup(const void* group, int32 animId)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
void* ExtBlendAnimation(void* clump, int32 assocGroup,
                        int32 animId, float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtUtilityProcessPed(void* utility, CPed* ped,
                          CVehicle* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void ExtRemoveWeaponWhenEnteringVehicle(CPed* ped, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
bool ExtIsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtApplyMoveForce(void* vehicle, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern uint8 cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern float bmxPushoffForceMult asm("BMX_PUSHOFF_FORCE_MULT");
extern float bmxPushoffStartFrame asm("BMX_PUSHOFF_START_FRAME");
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

using Self = CTaskSimpleCarGetIn;

// Jump table at 0x75FBB0 (TERAMATI): doors 8/9/11/18 are
// special, every other door falls through to 359.
inline int32 AnimIdForDoor(int32 door) {
    switch (door) {
    case 8: return 360;
    case 9: return 362;
    case 11: return 361;
    case 18: return 363;
    default: return 359;
    }
}

// Vehicle anim group for the vehicle's handling byte; the
// vehicle and handling pointers are dereferenced unchecked
// (TERAMATI).
inline char* VehicleAnimGroup(const CVehicle* vehicle) {
    const void* handling = At<const void*>(vehicle, 0x4A8);
    return vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94;
}

// Vtable slot call (slot index TERAMATI).
inline bool VehicleDoorQuery(CVehicle* vehicle, int32 slot,
                             int32 door) {
    using Fn = bool (*)(CVehicle*, int32);
    void* const* vtable = At<void* const*>(vehicle, 0);
    return reinterpret_cast<Fn>(vtable[slot])(vehicle, door);
}

} // namespace

Self::CTaskSimpleCarGetIn(CVehicle* vehicle, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    // m_cb/m_pCallbackTask deliberately left uninitialised
    // (TERAMATI quirk).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarGetIn() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
}

CTask* Self::Clone() const {
    // m_bIsFinished/m_pAnim/m_cb/m_pCallbackTask are not
    // copied (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 807; }

bool Self::MakeAbortable(CPed*, int32 priority, const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    if (m_bIsFinished) {
        ExtRemoveWeaponWhenEnteringVehicle(ped, 0);
        if (!cheatsActive[0x3C])
            return true;
        if (!ExtIsPlayer(ped))
            return true;
        if (!m_pTargetVehicle) // reloaded in the original
            return true;
        At<uint32>(m_pTargetVehicle, 0x64) |= 0x800000;
        At<uint32>(m_pTargetVehicle, 0x64) |= 0x40000;
        At<uint64>(m_pTargetVehicle, 0x568) &= ~uint64{0x200000};
        return true;
    }
    if (!m_pAnim)
        StartAnim(ped);
    // BMX push-off (INFERENSI; gates TERAMATI).
    if (At<int32>(m_pTargetVehicle, 0x738) != 10)
        return false;
    if (!m_pAnim)
        return false;
    if (!(At<uint8>(m_pAnim, 0x46) & 0x01))
        return false;
    if (static_cast<uint32>(At<int16>(m_pAnim, 0x44) - 359) > 3)
        return false;
    if (At<float>(m_pAnim, 0x38) <= bmxPushoffStartFrame / 30.0f)
        return false;
    const float scale = bmxPushoffForceMult *
                        At<float>(m_pTargetVehicle, 0xB0) *
                        timeStep;
    const void* matrix = At<const void*>(m_pTargetVehicle, 0x18);
    ExtApplyMoveForce(m_pTargetVehicle,
                      CVector(scale * At<float>(matrix, 0x10),
                              scale * At<float>(matrix, 0x14),
                              scale * At<float>(matrix, 0x18)));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    int32 assocGroup = ExtGetGroup(
        VehicleAnimGroup(m_pTargetVehicle), animId);
    if (assocGroup == 107 && m_iTargetDoor == 10) {
        // Slot 39 first; slot 38 only when 39 is false
        // (TERAMATI order/short-circuit).
        if (VehicleDoorQuery(m_pTargetVehicle, 39, 10) ||
            !VehicleDoorQuery(m_pTargetVehicle, 38,
                              m_iTargetDoor))
            assocGroup = 88;
    }
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup,
        animId, 4.0f)); // TERAMATI immediate
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCarGetInCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (TERAMATI quirk).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarGetInCB(CAnimBlendAssociation*,
                                void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_bIsFinished = true;
    if (self->m_pAnim)
        At<float>(self->m_pAnim, 0x34) = -1000.0f;
    self->m_pAnim = nullptr;
}

float Self::GetPositionInAnim() {
    if (m_bIsFinished)
        return 1.0f;
    if (!m_pAnim)
        return 0.0f;
    const void* hierarchy = At<const void*>(m_pAnim, 0x28);
    return At<float>(m_pAnim, 0x38) / At<float>(hierarchy, 0x18);
}
