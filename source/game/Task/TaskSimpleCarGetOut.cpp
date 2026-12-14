#include "TaskSimpleCarGetOut.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x18 matrix pointer (float at +0x08, INFERENSI up
// vector z), vehicle+0x64 flag uint32, vehicle+0x4A8 handling
// pointer (anim-group byte at +0xDE, names INFERENSI),
// vehicle+0x568 flag qword, vehicle+0x734 int32 (INFERENSI
// m_baseVehicleType), ped+0x20 clump (INFERENSI), ped+0x584
// flag qword (name BELUM TERBUKTI), anim+0x30 float (name
// BELUM TERBUKTI), anim+0x34 float (INFERENSI m_fBlendDelta),
// anim+0x38 float time, anim+0x44 int16 anim id (names
// INFERENSI), vehicle anim group stride 0x94. Vehicle
// virtuals by vtable slot: 29 (INFERENSI ProcessOpenDoor,
// cf. Vehicles/Vehicle.h).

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
bool ExtIsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtReplaceWeaponWhenExitingVehicle(CPed* ped)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
void ExtSetPedPositionInCar(CPed* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
bool ExtCarHasDoorToOpen(const CVehicle* vehicle, int32 door)
    asm("_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei");
void ExtRemoveCarSitAnim(const CPed* ped)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
bool ExtIsCarUpsideDown(void* check, const CVehicle* vehicle)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern uint8 cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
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

using Self = CTaskSimpleCarGetOut;

// .rodata table at 0x75FC74 (TERAMATI): doors 8/9/10, else 375.
inline int32 NormalAnimId(int32 door) {
    static const int32 table[3] = {374, 376, 373};
    const uint32 index = static_cast<uint32>(door - 8);
    return index <= 2 ? table[index] : 375;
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

// Recompute m_bIsUpsideDown only when vehicle+0x734 is 0; the
// check object is an uninitialised stack temporary and no ctor
// runs (TERAMATI — the original passes sp). 48 bytes is the
// stack space the original frames leave for it.
inline void RefreshUpsideDown(Self* self) {
    if (At<int32>(self->m_pTargetVehicle, 0x734) != 0)
        return;
    alignas(8) unsigned char check[48];
    self->m_bIsUpsideDown =
        ExtIsCarUpsideDown(check, self->m_pTargetVehicle);
}

// Validate a true m_bIsUpsideDown against the matrix float at
// +0x08; on failure clears the flag and returns false
// (TERAMATI comparisons, incl. NaN behaviour).
inline bool UpsideDownStillValid(Self* self) {
    const void* matrix =
        At<const void*>(self->m_pTargetVehicle, 0x18);
    const float up = At<float>(matrix, 0x08);
    if ((self->m_iTargetDoor & ~1) == 10) {
        if (!(up < -0.5f))
            return true;
    } else if (up <= 0.5f) {
        return true;
    }
    self->m_bIsUpsideDown = false;
    return false;
}

} // namespace

Self::CTaskSimpleCarGetOut(CVehicle* vehicle, int32 door,
                           CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_bHasDoorToOpen(false),
      m_pAnim(nullptr), m_bIsUpsideDown(false),
      m_pTargetVehicle(vehicle), m_iTargetDoor(door),
      m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarGetOut() {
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
    // Flags/m_pAnim are not copied (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 813; }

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
        if (!cheatsActive[0x3C])
            return true;
        if (!ExtIsPlayer(ped))
            return true;
        if (!m_pTargetVehicle) // reloaded in the original
            return true;
        At<uint32>(m_pTargetVehicle, 0x64) &= ~uint32{0x800000};
        At<uint32>(m_pTargetVehicle, 0x64) &= ~uint32{0x40000};
        At<uint64>(m_pTargetVehicle, 0x568) |= uint64{0x200000};
        return true;
    }
    if (!m_pAnim) {
        StartAnim(ped);
        ExtReplaceWeaponWhenExitingVehicle(ped);
        ExtSetPedPositionInCar(ped);
        m_bHasDoorToOpen =
            ExtCarHasDoorToOpen(m_pTargetVehicle, m_iTargetDoor);
        return false;
    }
    if (At<float>(m_pAnim, 0x30) == 1.0f)
        At<uint64>(ped, 0x584) |= uint64{0x2000};
    if (!m_bHasDoorToOpen)
        return false;
    // Cached flag checked before any recompute (TERAMATI).
    if (m_bIsUpsideDown)
        return false;
    int32 assocGroup;
    if (At<int32>(m_pTargetVehicle, 0x734) == 0) {
        RefreshUpsideDown(this);
        assocGroup = (m_bIsUpsideDown && UpsideDownStillValid(this))
                         ? 0
                         : AssocGroup(m_pTargetVehicle,
                                      NormalAnimId(m_iTargetDoor));
    } else {
        assocGroup =
            AssocGroup(m_pTargetVehicle, NormalAnimId(m_iTargetDoor));
    }
    // Vehicle vtable slot 29 (INFERENSI ProcessOpenDoor).
    using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                        float);
    void* const* vtable = At<void* const*>(m_pTargetVehicle, 0);
    reinterpret_cast<Fn>(vtable[29])(
        m_pTargetVehicle, ped, m_iTargetDoor, assocGroup,
        At<int16>(m_pAnim, 0x44), At<float>(m_pAnim, 0x38));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    ExtRemoveCarSitAnim(ped);
    RefreshUpsideDown(this);
    int32 animId;
    int32 assocGroup;
    if (m_bIsUpsideDown && UpsideDownStillValid(this)) {
        animId = ((m_iTargetDoor & ~1) == 10) ? 108 : 109;
        assocGroup = 0;
    } else {
        animId = NormalAnimId(m_iTargetDoor);
        assocGroup = AssocGroup(m_pTargetVehicle, animId);
    }
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup,
        animId, 1000.0f)); // TERAMATI immediate
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCarGetOutCB),
        this);
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) {
    RefreshUpsideDown(this);
    if (m_bIsUpsideDown && UpsideDownStillValid(this)) {
        // .rodata table at 0x75FCF8 (TERAMATI): doors 8..11.
        // Any other door leaves animId untouched (quirk).
        static const int32 table[4] = {109, 109, 108, 108};
        const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
        if (index <= 3)
            animId = table[index];
        assocGroup = 0;
        return;
    }
    // .rodata table at 0x75FD08 (TERAMATI): doors 8..11. Any
    // other door leaves animId untouched and feeds its
    // incoming value to GetGroup (quirk).
    static const int32 table[4] = {374, 376, 373, 375};
    const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
    if (index <= 3)
        animId = table[index];
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::SetPedPosition(CPed* ped) {
    if (!m_pAnim || At<float>(m_pAnim, 0x30) == 0.0f) {
        ExtSetPedPositionInCar(ped);
    } else {
        // Utility pointer unchecked (TERAMATI quirk).
        ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                             m_pAnim);
    }
    return true;
}

void Self::FinishAnimCarGetOutCB(CAnimBlendAssociation*,
                                 void* data) {
    Self* self = static_cast<Self*>(data);
    // No blend kill, unlike the get-in sibling (TERAMATI).
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
