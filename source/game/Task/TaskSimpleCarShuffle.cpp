#include "TaskSimpleCarShuffle.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI from TaskCarUtils.cpp), ped+0x20 clump
// (INFERENSI), ped+0x585 in-vehicle flag byte bit 0 (name
// INFERENSI), anim+0x30 m_fBlendAmount / anim+0x34
// m_fBlendDelta (AnimBlendAssociation.h).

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
void ExtSetPedPositionInCar(CPed* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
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

using Self = CTaskSimpleCarShuffle;

} // namespace

Self::CTaskSimpleCarShuffle(CVehicle* vehicle, int32 door,
                            CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarShuffle() {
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

int32 Self::GetTaskType() const { return 808; }

bool Self::MakeAbortable(CPed*, int32 priority, const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;
    if (m_pAnim)
        return false;
    StartAnim(ped); // inlined in the original (TERAMATI)
    return false;
}

void Self::StartAnim(const CPed* ped) {
    // Anim 372 whatever the door; vehicle/handling unchecked
    // (TERAMATI quirks).
    const void* handling = At<const void*>(m_pTargetVehicle, 0x4A8);
    const uint8 animGroup = At<uint8>(handling, 0xDE);
    const void* group = vehicleAnimGroups + animGroup * 0x94;
    const int32 assocGroup = ExtGetGroup(group, 372);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup, 372,
        1000.0f)); // TERAMATI .rodata 0x7338EC
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCarShuffleCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Ped unchecked; finished/vehicle never checked (TERAMATI).
    if (!(At<uint8>(ped, 0x585) & 1)) {
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             m_pAnim);
    } else if (m_pAnim && At<float>(m_pAnim, 0x30) > 0.9f) {
        // 0.9f TERAMATI .rodata 0x73A944; NaN blend amount
        // fails this test and takes the branch below
        // (TERAMATI fcmp/b.le).
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             m_pAnim);
    } else {
        ExtSetPedPositionInCar(ped);
    }
    return true;
}

void Self::FinishAnimCarShuffleCB(CAnimBlendAssociation*,
                                  void* data) {
    Self* self = static_cast<Self*>(data);
    if (self->m_pAnim)
        At<float>(self->m_pAnim, 0x34) = -1000.0f;
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
