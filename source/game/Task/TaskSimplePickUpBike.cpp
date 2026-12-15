#include "TaskSimplePickUpBike.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x18 matrix pointer (float at +0x08, INFERENSI
// up-vector z), vehicle+0x4A8 handling pointer (anim-group
// byte at +0xDE, names INFERENSI), vehicle+0x800 flag byte
// (bit 3; name BELUM TERBUKTI), ped+0x20 clump (INFERENSI),
// anim+0x34 float (INFERENSI m_fBlendDelta), anim+0x38 float
// time, anim+0x44 int16 anim id (names INFERENSI), vehicle
// anim group stride 0x94.

namespace {

extern "C" {
void ExtRegisterReference(void* vehicle, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* vehicle, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtSetFinishCallback(void* anim, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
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

using Self = CTaskSimplePickUpBike;

} // namespace

Self::CTaskSimplePickUpBike(CVehicle* vehicle, int32 door,
                            CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    // m_pad11/m_pad2C stay untouched (quirk, TERAMATI).
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimplePickUpBike() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    // m_pAnim is not nulled here (quirk, TERAMATI).
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 804; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f;
    // Vehicle dereferenced unchecked (quirk, TERAMATI);
    // m_pAnim/callback left as they are.
    At<uint8>(m_pTargetVehicle, 0x800) &=
        static_cast<uint8>(~0x08);
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true; // m_bIsFinished stays false (TERAMATI)
    if (!m_pAnim)
        StartAnim(ped); // inlined in the original
    uint8& vehicleFlags = At<uint8>(m_pTargetVehicle, 0x800);
    if (vehicleFlags & 0x08)
        return false;
    if (!m_pAnim)
        return false;
    const int32 animId = At<int16>(m_pAnim, 0x44);
    // Original tests 351/352 and 353/354 in two unsigned range
    // checks against the same 0.4667f threshold (TERAMATI);
    // NaN anim time sets nothing either way.
    if (animId >= 351 && animId <= 354 &&
        At<float>(m_pAnim, 0x38) > 0.4667f)
        vehicleFlags |= 0x08;
    return false;
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (quirk, TERAMATI).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::StartAnim(const CPed* ped) {
    // Vehicle/handling/ped unchecked (TERAMATI).
    const void* matrix = At<const void*>(m_pTargetVehicle, 0x18);
    const float up = At<float>(matrix, 0x08);
    const void* handling =
        At<const void*>(m_pTargetVehicle, 0x4A8);
    const int32 animId =
        (m_iTargetDoor & ~1) == 10 ? (up > 0.0f ? 351 : 353)
                                   : (up < 0.0f ? 352 : 354);
    const char* group =
        vehicleAnimGroups + At<uint8>(handling, 0xDE) * 0x94;
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(ped, 0x20),
                          ExtGetGroup(group, animId), animId,
                          8.0f));
    // No null check on the blend result (quirk, TERAMATI).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimPickUpBikeCB),
        this);
}

void Self::FinishAnimPickUpBikeCB(CAnimBlendAssociation* /*anim*/,
                                  void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
