#include "TaskSimpleCarFallOut.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI), vehicle+0x734 int32 (INFERENSI
// m_baseVehicleType), vehicle+0x758 damage manager
// (INFERENSI, cf. Vehicles/Automobile.h), ped+0x20 clump
// (INFERENSI), ped+0x585 flag byte (bit 0, name BELUM
// TERBUKTI), anim+0x30 float (name BELUM TERBUKTI), anim+0x34
// float (INFERENSI m_fBlendDelta), anim+0x38 float time
// (INFERENSI), vehicle anim group stride 0x94. Vehicle
// virtuals by vtable slot: 29 (INFERENSI ProcessOpenDoor, cf.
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
void ExtRemoveCarSitAnim(const CPed* ped)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
void ExtSetPedPositionInCar(CPed* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
uint32 ExtGetDoorStatus(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damage, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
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

using Self = CTaskSimpleCarFallOut;

// Doors 10/11 fall out with 387, every other door with 388
// (TERAMATI; no range check).
inline int32 FallOutAnimId(int32 door) {
    return ((door & ~1) == 10) ? 387 : 388;
}

// Vehicle anim group for the vehicle's handling byte; the
// vehicle and handling pointers are dereferenced unchecked
// (TERAMATI).
inline int32 AssocGroup(const CVehicle* vehicle, int32 animId) {
    const void* handling = At<const void*>(vehicle, 0x4A8);
    return ExtGetGroup(
        vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94,
        animId);
}

// Vehicle vtable slot 29 (INFERENSI ProcessOpenDoor).
inline void ProcessOpenDoor(CVehicle* vehicle, CPed* ped,
                            int32 door, int32 assocGroup,
                            int32 animId, float time) {
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    void* const* vtable = At<void* const*>(vehicle, 0);
    reinterpret_cast<Fn>(vtable[29])(vehicle, ped, door,
                                     assocGroup, animId, time);
}

} // namespace

Self::CTaskSimpleCarFallOut(CVehicle* vehicle, int32 door,
                            CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarFallOut() {
    // No anim finish-callback reset (TERAMATI quirk).
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    // m_bIsFinished/m_pAnim are not copied (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 834; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
        m_pAnim = nullptr;
    }
    if (m_pTargetVehicle) {
        const int32 animId = FallOutAnimId(m_iTargetDoor);
        const int32 assocGroup =
            AssocGroup(m_pTargetVehicle, animId);
        ProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                        assocGroup, animId, 1.0f);
    }
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    if (m_bIsFinished)
        return true;
    if (!m_pAnim) {
        StartAnim(ped); // inlined in the original (TERAMATI)
        return false;
    }
    if (!(At<uint8>(ped, 0x585) & 0x1)) // ped unchecked
        return true;
    const int32 animId = FallOutAnimId(m_iTargetDoor);
    const int32 assocGroup = AssocGroup(m_pTargetVehicle, animId);
    ProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                    assocGroup, animId, At<float>(m_pAnim, 0x38));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    ExtRemoveCarSitAnim(ped);
    const int32 animId = FallOutAnimId(m_iTargetDoor);
    const int32 assocGroup = AssocGroup(m_pTargetVehicle, animId);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup,
        animId, 1000.0f)); // TERAMATI .rodata float
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimFallOutCB),
        this);
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) const {
    // animId always overwritten (TERAMATI).
    animId = FallOutAnimId(m_iTargetDoor);
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::SetPedPosition(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    // NaN at anim+0x30 also takes the utility path (TERAMATI
    // fcmp/b.ne). Utility pointer unchecked (TERAMATI).
    if (m_bIsFinished ||
        (m_pAnim && At<float>(m_pAnim, 0x30) != 0.0f)) {
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             m_pAnim);
    } else {
        ExtSetPedPositionInCar(ped);
    }
    return true;
}

void Self::FinishAnimFallOutCB(CAnimBlendAssociation*,
                               void* data) {
    Self* self = static_cast<Self*>(data);
    CVehicle* vehicle = self->m_pTargetVehicle;
    // No blend kill (TERAMATI).
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
    if (!vehicle)
        return;
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    void* damage =
        static_cast<uint8*>(static_cast<void*>(vehicle)) + 0x758;
    // GetDoorStatus called up to three times (TERAMATI).
    const uint32 status =
        ExtGetDoorStatus(damage, self->m_iTargetDoor);
    if (status == 0 ||
        ExtGetDoorStatus(damage, self->m_iTargetDoor) == 2) {
        ExtSetDoorStatus(
            damage, self->m_iTargetDoor,
            ExtGetDoorStatus(damage, self->m_iTargetDoor) + 1);
    }
}
