#include "TaskSimpleCarSlowBeDraggedOut.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI), ped+0x20 clump (INFERENSI), ped+0x585
// flag byte (bit 0 tested, name BELUM TERBUKTI), anim+0x30
// float (name BELUM TERBUKTI), anim+0x34 float (INFERENSI
// m_fBlendDelta), anim+0x38 float time (INFERENSI), anim+
// 0x46 flags halfword (bit 11 -> m_bFrontAnim, INFERENSI),
// utility+0x14 int32 (name BELUM TERBUKTI), vehicle anim
// group stride 0x94. Vehicle virtuals by vtable slot: 29
// (INFERENSI ProcessOpenDoor, cf. Vehicles/Vehicle.h).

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
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtRemoveCarSitAnim(const CPed* ped)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
void ExtSetPedPositionInCar(CPed* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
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

using Self = CTaskSimpleCarSlowBeDraggedOut;

// Doors 10/11 -> 378, every other door -> 379 (TERAMATI in
// MakeAbortable/ProcessPed/StartAnim/SetPedPosition).
inline int32 AnimIdForDoor(int32 door) {
    return (door & ~1) == 10 ? 378 : 379;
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

// Vehicle vtable slot 29 (INFERENSI ProcessOpenDoor) with the
// door anim; time is read from the anim after GetGroup when
// anim is set (TERAMATI load order), else 1.0f.
inline void ProcessOpenDoor(Self* self, CPed* ped,
                            const void* anim) {
    const int32 animId = AnimIdForDoor(self->m_iTargetDoor);
    const int32 assocGroup =
        AssocGroup(self->m_pTargetVehicle, animId);
    const float time = anim ? At<float>(anim, 0x38) : 1.0f;
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    void* const* vtable = At<void* const*>(self->m_pTargetVehicle, 0);
    reinterpret_cast<Fn>(vtable[29])(
        self->m_pTargetVehicle, ped, self->m_iTargetDoor,
        assocGroup, animId, time);
}

// StartAnim body, inlined into ProcessPed in the original
// (TERAMATI, not a call there). No null checks anywhere.
inline void StartAnimBody(Self* self, const CPed* ped) {
    ExtRemoveCarSitAnim(ped);
    const int32 animId = AnimIdForDoor(self->m_iTargetDoor);
    const int32 assocGroup =
        AssocGroup(self->m_pTargetVehicle, animId);
    self->m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(At<void*>(const_cast<CPed*>(ped), 0x20),
                          assocGroup, animId, 1000.0f));
    ExtSetFinishCallback(
        self->m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimCarSlowBeDraggedOutCB),
        self);
    self->m_bFrontAnim =
        (At<uint16>(self->m_pAnim, 0x46) >> 11) & 1;
}

} // namespace

Self::CTaskSimpleCarSlowBeDraggedOut(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* utility, bool draggedBySelf)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_bDraggedBySelf(draggedBySelf), m_bFrontAnim(false),
      m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarSlowBeDraggedOut() {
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
    // Inline ctor in the original stores a zero halfword at
    // 0x2C: m_bDraggedBySelf and m_bFrontAnim are NOT copied
    // (quirk, TERAMATI); m_bIsFinished/m_pAnim reset too.
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility,
                    false);
}

int32 Self::GetTaskType() const { return 821; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    if (m_pTargetVehicle)
        ProcessOpenDoor(this, ped, nullptr);
    return true;
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) const {
    // .rodata table at 0x75FD28 (TERAMATI): only doors
    // 8..12 write animId (door 12 writes 0, quirk); any
    // other door leaves it untouched and feeds its incoming
    // value to GetGroup (quirk).
    static const int32 table[5] = {379, 379, 378, 378, 0};
    const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
    if (index < 5)
        animId = table[index];
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::ProcessPed(CPed* ped) {
    // Vehicle checked before m_bIsFinished (TERAMATI).
    if (!m_pTargetVehicle)
        return true;
    if (m_bIsFinished) {
        // Clump reloaded for every call (TERAMATI).
        if (ExtGetAssociation(At<void*>(ped, 0x20), 39))
            return true;
        if (ExtGetAssociation(At<void*>(ped, 0x20), 36))
            return true;
        // Result discarded, m_pAnim untouched (TERAMATI).
        ExtBlendAnimation(At<void*>(ped, 0x20), 0,
                          m_bFrontAnim ? 39 : 36, 1000.0f);
        return false;
    }
    if (!m_pAnim) {
        StartAnimBody(this, ped);
        return false;
    }
    if (!(At<uint8>(ped, 0x585) & 1))
        return true;
    if (At<float>(m_pAnim, 0x38) > 1.7f)
        At<int32>(m_pUtility, 0x14) = 2; // utility unchecked
    if (m_bDraggedBySelf)
        ProcessOpenDoor(this, ped, m_pAnim);
    return false;
}

void Self::StartAnim(const CPed* ped) { StartAnimBody(this, ped); }

bool Self::SetPedPosition(CPed* ped) {
    if (!m_pTargetVehicle)
        return true;
    if (m_bIsFinished && !m_pAnim) {
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        const int32 assocGroup =
            AssocGroup(m_pTargetVehicle, animId);
        (void)assocGroup; // computed, then unused (TERAMATI)
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtGetAssociation(At<void*>(ped, 0x20),
                              static_cast<uint32>(animId)));
        if (m_pAnim)
            ExtUtilityProcessPed(m_pUtility, ped,
                                 m_pTargetVehicle, m_pAnim);
        m_pAnim = nullptr; // cleared unconditionally
        return true;
    }
    if (m_pAnim && (m_bIsFinished ||
                    At<float>(m_pAnim, 0x30) != 0.0f)) {
        // Utility pointer unchecked (TERAMATI quirk).
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             m_pAnim);
    } else {
        ExtSetPedPositionInCar(ped);
    }
    return true;
}

void Self::FinishAnimCarSlowBeDraggedOutCB(CAnimBlendAssociation*,
                                           void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_bIsFinished = true;
    self->m_pAnim = nullptr;
}
