#include "TaskSimpleCarCloseDoorFromOutside.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI), vehicle+0x68..0x7C six floats (INFERENSI
// m_vecMoveSpeed/m_vecTurnSpeed), vehicle+0xE8 byte
// (INFERENSI m_nNoOfStaticFrames), vehicle+0x5F8 pointer
// (INFERENSI m_pFire), vehicle+0x684 int32 (INFERENSI
// m_eDoorLockState), vehicle+0x734 int32 (INFERENSI
// m_baseVehicleType), vehicle+0x758 damage manager
// (INFERENSI CAutomobile::Damage), ped+0x08 placement vector
// / ped+0x18 matrix pointer (position at matrix+0x30) /
// ped+0x20 clump / ped+0x720 ped type int32 (names
// INFERENSI), pad+0x00..0x16 int16s and pad+0x110 uint16
// (INFERENSI controller state / DisablePlayerControls),
// anim+0x34 float (INFERENSI m_fBlendDelta), anim+0x38
// float time (name INFERENSI), vehicle anim group stride
// 0x94 with byte +0x08 (name BELUM TERBUKTI). Vehicle
// virtuals by vtable slot: 29 ProcessOpenDoor (slot name
// INFERENSI from Vehicles/Vehicle.h).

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
void* ExtAddAnimation(void* clump, int32 assocGroup, int32 animId)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId"
        "11AnimationId");
void ExtUtilityProcessPed(void* utility, CPed* ped,
                          CVehicle* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void ExtFindZCoorForPed(void* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
int32 ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
int32 ExtGetTarget(void* pad, bool arg)
    asm("_ZN4CPad9GetTargetEb");
uint32 ExtGetEngineStatus(const void* damage)
    asm("_ZNK14CDamageManager15GetEngineStatusEv");
uint32 ExtGetDoorStatus(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damage, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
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

using Self = CTaskSimpleCarCloseDoorFromOutside;

// .rodata table at 0x75FC68 (TERAMATI): doors 8/9/10.
inline int32 AnimIdForDoor(int32 door) {
    static const int32 table[3] = {381, 383, 380};
    const uint32 index = static_cast<uint32>(door - 8);
    return index <= 2 ? table[index] : 382;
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

struct Vec3 {
    float x, y, z;
};

// Ped position via matrix+0x30, or the placement vector at
// ped+0x08 when there is no matrix (TERAMATI select).
inline Vec3 PedPosition(const CPed* ped) {
    const void* matrix = At<const void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : reinterpret_cast<const uint8*>(ped) + 0x08);
    return *reinterpret_cast<const Vec3*>(base);
}

} // namespace

Self::CTaskSimpleCarCloseDoorFromOutside(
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

Self::~CTaskSimpleCarCloseDoorFromOutside() {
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

int32 Self::GetTaskType() const { return 806; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    if (priority != 2)
        return false;
    if (m_pAnim)
        At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
    if (m_pTargetVehicle) {
        const int32 animId = AnimIdForDoor(m_iTargetDoor);
        VehicleProcessOpenDoor(
            m_pTargetVehicle, ped, m_iTargetDoor,
            AssocGroup(m_pTargetVehicle, animId), animId, 1.0f);
    }
    return true;
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) {
    // .rodata table at 0x75FCE8 (TERAMATI): doors 8..12.
    static const int32 table[5] = {381, 383, 380, 382, 109};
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
    if (At<uint8>(group, 0x08) & 0x01)
        // Finishes silently: no ProcessOpenDoor, flag
        // untouched (TERAMATI quirk).
        return true;
    if (!m_pAnim) {
        StartAnim(ped); // a real call in the original
        if (!m_pAnim)
            return true;
    }
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    const int32 assocGroup = ExtGetGroup(
        VehicleAnimGroup(m_pTargetVehicle), animId);
    // Vehicle/anim re-read after GetGroup (TERAMATI order).
    VehicleProcessOpenDoor(m_pTargetVehicle, ped, m_iTargetDoor,
                           assocGroup, animId,
                           At<float>(m_pAnim, 0x38));
    return false;
}

void Self::StartAnim(const CPed* ped) {
    Vec3 pos = PedPosition(ped);
    ExtFindZCoorForPed(&pos);
    // Ped z re-read after the call; NaN ground z also
    // finishes (TERAMATI b.ge).
    if (!(pos.z >= PedPosition(ped).z - 1.0f)) {
        m_bIsFinished = true;
        return;
    }
    // Vehicle unchecked from here on (TERAMATI quirk).
    At<uint8>(m_pTargetVehicle, 0xE8) = 0;
    for (std::size_t off = 0x68; off <= 0x7C; off += 4)
        At<float>(m_pTargetVehicle, off) += 0.001f; // 0x71A1E0

    if (ExtIsPlayer(ped) & 1) {
        const int32 pedType = At<int32>(ped, 0x720);
        void* pad = pedType == 1   ? ExtGetPad(1)
                    : pedType == 0 ? ExtGetPad(0)
                                   : nullptr;
        // Engine status read only for vehicle type 0
        // (TERAMATI); pad dereferenced unchecked below even
        // when null (TERAMATI quirk).
        const bool engineBad =
            At<int32>(m_pTargetVehicle, 0x734) == 0 &&
            ExtGetEngineStatus(
                reinterpret_cast<const uint8*>(m_pTargetVehicle) +
                0x758) > 0xE0u;
        if (At<uint16>(pad, 0x110) == 0 &&
            At<int32>(m_pTargetVehicle, 0x684) != 6) {
            // Straight to the door-status path on target /
            // stick / DPad input, skipping the engine/fire
            // test (TERAMATI).
            if ((ExtGetTarget(pad, false) & 1) ||
                At<uint16>(pad, 0x00) || At<uint16>(pad, 0x02) ||
                At<uint16>(pad, 0x10) || At<uint16>(pad, 0x12) ||
                At<uint16>(pad, 0x14) || At<uint16>(pad, 0x16))
                goto doorStatus;
        }
        if (!engineBad && !At<void*>(m_pTargetVehicle, 0x5F8))
            goto startAnim;
    doorStatus:
        // Every sub-case finishes without an anim (TERAMATI).
        if (At<int32>(m_pTargetVehicle, 0x734) == 0) {
            uint8* damage =
                reinterpret_cast<uint8*>(m_pTargetVehicle) + 0x758;
            const uint32 status =
                ExtGetDoorStatus(damage, m_iTargetDoor);
            if (status == 0 ||
                ExtGetDoorStatus(damage, m_iTargetDoor) == 2)
                ExtSetDoorStatus(
                    damage, m_iTargetDoor,
                    ExtGetDoorStatus(damage, m_iTargetDoor) + 1);
        }
        m_bIsFinished = true;
        return;
    }

startAnim:
    const int32 animId = AnimIdForDoor(m_iTargetDoor);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtAddAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20),
        AssocGroup(m_pTargetVehicle, animId), animId));
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(
            &Self::FinishAnimCarCloseDoorFromOutsideCB),
        this);
}

bool Self::SetPedPosition(CPed* ped) {
    // Utility pointer unchecked (TERAMATI quirk).
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarCloseDoorFromOutsideCB(
    CAnimBlendAssociation*, void* data) {
    Self* self = static_cast<Self*>(data);
    // Only these two stores: no vehicle call, no blend kill
    // (TERAMATI, unlike both siblings).
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
