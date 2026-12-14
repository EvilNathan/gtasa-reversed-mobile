#include "TaskSimpleCarCloseDoorFromInside.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI), ped+0x20 clump (INFERENSI), ped+0x54C
// ped state int32 (INFERENSI m_nPedState, 63 = PED_ARRESTED
// cf. Peds/Ped.h), anim+0x34 float (INFERENSI m_fBlendDelta),
// anim+0x38 float time and anim+0x44 int16 anim id (names
// INFERENSI), vehicle anim group stride 0x94 with byte +0x08
// (name BELUM TERBUKTI). Vehicle virtuals by vtable slot:
// 29 ProcessOpenDoor (slot name INFERENSI from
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
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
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

using Self = CTaskSimpleCarCloseDoorFromInside;

// .rodata table at 0x75FC5C (TERAMATI): doors 8/9/10.
inline int32 AnimIdForDoor(int32 door) {
    static const int32 table[3] = {368, 370, 367};
    const uint32 index = static_cast<uint32>(door - 8);
    return index <= 2 ? table[index] : 369;
}

// Vehicle anim group for the vehicle's handling byte; the
// handling pointer is dereferenced unchecked (TERAMATI).
inline char* VehicleAnimGroup(const CVehicle* vehicle) {
    const void* handling = At<const void*>(vehicle, 0x4A8);
    return vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94;
}

inline int32 AssocGroup(const CVehicle* vehicle, int32 animId) {
    return ExtGetGroup(VehicleAnimGroup(vehicle), animId);
}

// Vtable slot call (slot index TERAMATI).
inline void VehicleProcessOpenDoor(CVehicle* vehicle, CPed* ped,
                                   int32 door, int32 assocGroup,
                                   int32 animId, float time) {
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    void* const* vtable = At<void* const*>(vehicle, 0);
    reinterpret_cast<Fn>(vtable[29])(vehicle, ped, door,
                                     assocGroup, animId, time);
}

} // namespace

Self::CTaskSimpleCarCloseDoorFromInside(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarCloseDoorFromInside() {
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
    // m_bIsFinished/m_pAnim are not copied (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 805; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority == 2) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
        if (m_pTargetVehicle) {
            const int32 animId = AnimIdForDoor(m_iTargetDoor);
            VehicleProcessOpenDoor(
                m_pTargetVehicle, ped, m_iTargetDoor,
                AssocGroup(m_pTargetVehicle, animId), animId,
                1.0f);
        }
    }
    // Always false, even after acting at priority 2
    // (TERAMATI quirk).
    return false;
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) const {
    // .rodata table at 0x75FCD8 (TERAMATI): doors 8..12.
    static const int32 table[5] = {368, 370, 367, 369, 381};
    const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
    if (index < 5)
        animId = table[index];
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    const char* group = VehicleAnimGroup(m_pTargetVehicle);
    if (At<uint8>(group, 0x08) & 0x02) {
        // Finishes without setting m_bIsFinished (TERAMATI).
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        VehicleProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                               ExtGetGroup(group, animId), animId,
                               1.0f);
        return true;
    }
    if (!m_pAnim) {
        // Ped state 63: no anim start, not finished
        // (TERAMATI; state name INFERENSI).
        if (At<int32>(ped, 0x54C) == 63)
            return true;
        StartAnim(ped); // inlined in the original (TERAMATI)
    }
    // Anim id/time re-read after GetGroup (TERAMATI order).
    const int32 assocGroup = ExtGetGroup(
        VehicleAnimGroup(m_pTargetVehicle),
        At<int16>(m_pAnim, 0x44));
    VehicleProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                           assocGroup, At<int16>(m_pAnim, 0x44),
                           At<float>(m_pAnim, 0x38));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20),
        AssocGroup(m_pTargetVehicle, animId), animId,
        1000.0f)); // TERAMATI float at 0x7338EC
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimCarCloseDoorFromInsideCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (TERAMATI quirk).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarCloseDoorFromInsideCB(
    CAnimBlendAssociation*, void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_bIsFinished = true;
    if (self->m_pTargetVehicle) {
        const int32 animId = AnimIdForDoor(self->m_iTargetDoor);
        // Null ped, time 1.0 (TERAMATI).
        VehicleProcessOpenDoor(
            self->m_pTargetVehicle, nullptr, self->m_iTargetDoor,
            AssocGroup(self->m_pTargetVehicle, animId), animId,
            1.0f);
    }
    // Anim killed and cleared only after the vehicle call
    // (TERAMATI order).
    if (self->m_pAnim)
        At<float>(self->m_pAnim, 0x34) = -1000.0f;
    self->m_pAnim = nullptr;
}
