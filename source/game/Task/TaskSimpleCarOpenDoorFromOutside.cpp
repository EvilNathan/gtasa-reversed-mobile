#include "TaskSimpleCarOpenDoorFromOutside.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI), vehicle+0x5A0 driver pointer (INFERENSI),
// vehicle+0x734 int32 (name BELUM TERBUKTI), ped+0x20 clump
// (INFERENSI), ped+0x720 ped type (INFERENSI, cf.
// CPed::IsPlayer), driver/player+0x584/+0x58C flag qwords,
// anim+0x34 float (INFERENSI m_fBlendDelta), anim+0x38 float
// time and anim+0x44 int16 anim id (names INFERENSI), vehicle
// anim group stride 0x94 with byte +0x08 and float +0x20
// (names BELUM TERBUKTI). Vehicle virtuals by vtable slot:
// 28 OpenDoor, 29 ProcessOpenDoor, 35
// GetDooorAngleOpenRatio(uint32) (slot names INFERENSI from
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
void* ExtFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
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

using Self = CTaskSimpleCarOpenDoorFromOutside;

// .rodata table at 0x75FC50 (TERAMATI): doors 8/9/10.
inline int32 AnimIdForDoor(int32 door) {
    static const int32 table[3] = {356, 358, 355};
    const uint32 index = static_cast<uint32>(door - 8);
    return index <= 2 ? table[index] : 357;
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
template <typename Fn>
Fn VehicleSlot(const CVehicle* vehicle, int slot) {
    void* const* vtable = At<void* const*>(vehicle, 0);
    return reinterpret_cast<Fn>(vtable[slot]);
}

inline void VehicleProcessOpenDoor(CVehicle* vehicle, CPed* ped,
                                   int32 door, int32 assocGroup,
                                   int32 animId, float time) {
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    VehicleSlot<Fn>(vehicle, 29)(vehicle, ped, door, assocGroup,
                                 animId, time);
}

// Restores the can-player-exit bit on FindPlayerPed(-1)
// (TERAMATI; see header). Member cleared before the call.
inline void RestoreCanPlayerExitFlag(Self& self) {
    if (!self.m_bHasSetCanPlayerExitCarFlag)
        return;
    self.m_bHasSetCanPlayerExitCarFlag = false;
    void* player = ExtFindPlayerPed(-1);
    At<uint64>(player, 0x58C) |= 0x4000000ULL;
}

} // namespace

Self::CTaskSimpleCarOpenDoorFromOutside(
    CVehicle* vehicle, int32 door,
    CTaskUtilityLineUpPedWithCar* utility,
    bool quitAfterOpeningDoor)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_bQuitAfterOpeningDoor(quitAfterOpeningDoor),
      m_bHasSetCanPlayerExitCarFlag(false), m_pUtility(utility),
      m_fDoorStartRatio(0.0f) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarOpenDoorFromOutside() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_pAnim)
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
    RestoreCanPlayerExitFlag(*this);
}

CTask* Self::Clone() const {
    // m_bIsFinished/m_pAnim/m_bHasSetCanPlayerExitCarFlag/
    // m_fDoorStartRatio are not copied (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility,
                    m_bQuitAfterOpeningDoor);
}

int32 Self::GetTaskType() const { return 802; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    if (m_pTargetVehicle) {
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        VehicleProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                               AssocGroup(m_pTargetVehicle, animId),
                               animId, 1.0f);
    }
    RestoreCanPlayerExitFlag(*this);
    return true;
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) const {
    // .rodata table at 0x75FCB8 (TERAMATI): doors 8..12.
    static const int32 table[5] = {356, 358, 355, 357, 3};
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
    if (At<uint8>(group, 0x08) & 0x40) {
        // Finishes without setting m_bIsFinished (TERAMATI).
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        VehicleProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                               ExtGetGroup(group, animId), animId,
                               1.0f);
        return true;
    }
    if (!m_pAnim) {
        using RatioFn = float (*)(CVehicle*, uint32);
        m_fDoorStartRatio = VehicleSlot<RatioFn>(m_pTargetVehicle,
                                                 35)(
            m_pTargetVehicle, static_cast<uint32>(m_iTargetDoor));
        StartAnim(ped); // inlined in the original (TERAMATI)
        if (m_pTargetVehicle) {
            void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
            if (driver && ExtIsPlayer(driver) &&
                m_bQuitAfterOpeningDoor &&
                At<int32>(ped, 0x720) == 6) {
                // +0x584 rewritten with itself (TERAMATI).
                At<uint64>(driver, 0x584) =
                    At<uint64>(driver, 0x584);
                At<uint64>(driver, 0x58C) &= ~0x4000000ULL;
                m_bHasSetCanPlayerExitCarFlag = true;
            }
        }
    }
    group = VehicleAnimGroup(m_pTargetVehicle);
    const float animTime = At<float>(m_pAnim, 0x38);
    // !(>=) so a NaN animTime takes this path (TERAMATI).
    if (!(animTime >= At<float>(group, 0x20)) &&
        At<int32>(m_pTargetVehicle, 0x734) == 0) {
        // .rodata table at 0x75FCC8 (TERAMATI): doors 8..11.
        static const int32 doorTable[4] = {3, 5, 2, 4};
        const uint32 index =
            static_cast<uint32>(m_iTargetDoor - 8);
        const int32 door = index <= 3 ? doorTable[index] : 2;
        const float ratio =
            m_fDoorStartRatio -
            (animTime / At<float>(group, 0x20)) * m_fDoorStartRatio;
        using OpenFn = void (*)(CVehicle*, CPed*, int32, int32,
                                float, bool);
        VehicleSlot<OpenFn>(m_pTargetVehicle, 28)(
            m_pTargetVehicle, ped, m_iTargetDoor, door, ratio,
            false);
        return false;
    }
    VehicleProcessOpenDoor(
        m_pTargetVehicle, ped, m_iTargetDoor,
        ExtGetGroup(group, At<int16>(m_pAnim, 0x44)),
        At<int16>(m_pAnim, 0x44), At<float>(m_pAnim, 0x38));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20),
        AssocGroup(m_pTargetVehicle, animId), animId, 4.0f));
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimCarOpenDoorFromOutsideCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (TERAMATI quirk).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarOpenDoorFromOutsideCB(
    CAnimBlendAssociation*, void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
    const int32 animId = AnimIdForDoor(self->m_iTargetDoor);
    // Vehicle unchecked; null ped, time 1.0 (TERAMATI).
    VehicleProcessOpenDoor(
        self->m_pTargetVehicle, nullptr, self->m_iTargetDoor,
        AssocGroup(self->m_pTargetVehicle, animId), animId, 1.0f);
}
