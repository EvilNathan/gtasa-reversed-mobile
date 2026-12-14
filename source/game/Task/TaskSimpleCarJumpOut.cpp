#include "TaskSimpleCarJumpOut.h"

#include <cmath>
#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x14 float (heading fallback, name BELUM TERBUKTI),
// vehicle+0x18 matrix pointer (floats at +0x10/+0x14/+0x28,
// names BELUM TERBUKTI), vehicle+0x68 velocity vector
// (INFERENSI), vehicle+0x4A8 handling pointer (anim-group byte
// at +0xDE, names INFERENSI), vehicle+0x734 int32 (INFERENSI
// m_baseVehicleType), vehicle+0x738 int32 (INFERENSI
// m_vehicleSubType), vehicle+0x758 damage manager (INFERENSI,
// cf. Vehicles/Automobile.h), ped+0x14 float, ped+0x18 matrix
// pointer (position at +0x30, z-lerp base at +0x38), ped+0x20
// clump (INFERENSI), ped+0x68 velocity vector, ped+0x180
// vehicle pointer (INFERENSI), ped+0x584 flag qword (bit 8 =
// byte ped+0x585 bit 0, bit 63; names BELUM TERBUKTI),
// ped+0x58C flag uint32, ped+0x638 float (name BELUM
// TERBUKTI), ped+0x698 flag uint32, ped+0x6C4/+0x6C8 heading
// floats (INFERENSI), anim+0x34 float (INFERENSI
// m_fBlendDelta), anim+0x38 float time, anim+0x44 int16 anim
// id (names INFERENSI), vehicle anim group stride 0x94.
// Virtuals by vtable slot: vehicle 29 (INFERENSI
// ProcessOpenDoor, cf. Vehicles/Vehicle.h), event 2
// (INFERENSI GetEventType).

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
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtSetRotateZOnly(void* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
uint32 ExtGetDoorStatus(const void* damage, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
void ExtSetDoorStatus(void* damage, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
void ExtFindZCoorForPed(float* position)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
// CTaskSimpleCarSetPedOut is not reversed yet; the original
// inlines its ctor/dtor here (TERAMATI), the out-of-line
// symbols are called instead (same observable behaviour,
// INFERENSI from the inlined bodies).
void ExtSetPedOutCtor(void* self, void* vehicle, int32 door,
                      bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void ExtSetPedOutDtor(void* self)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
bool ExtSetPedOutProcessPed(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
extern char vehicleAnimGroups[]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
extern float timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern void* ignoreEntity asm("_ZN6CWorld13pIgnoreEntityE");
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

using Self = CTaskSimpleCarJumpOut;

// Doors 10/11 jump with 384, every other door with 385
// (TERAMATI; no range check).
inline int32 JumpAnimId(int32 door) {
    return ((door & ~1) == 10) ? 384 : 385;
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

} // namespace

Self::CTaskSimpleCarJumpOut(CVehicle* vehicle, int32 door,
                            CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_fStartCarSpeed(0.0f),
      m_iTargetDoor(door), m_nDoorFlagsToClear(0),
      m_nNumGettingInToClear(0), m_pUtility(utility) {
    if (m_pTargetVehicle) {
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
        // Speed magnitude from the reloaded vehicle pointer
        // (TERAMATI component order y, x, z in the fmadd chain).
        const float x = At<float>(m_pTargetVehicle, 0x68);
        const float y = At<float>(m_pTargetVehicle, 0x6C);
        const float z = At<float>(m_pTargetVehicle, 0x70);
        m_fStartCarSpeed = std::sqrt(y * y + x * x + z * z);
    }
}

Self::~CTaskSimpleCarJumpOut() {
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
    // Flags/clear-bytes/m_pAnim are not copied; the speed is
    // recomputed by the ctor (TERAMATI).
    return new Self(m_pTargetVehicle, m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 814; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2) {
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -1000.0f; // TERAMATI bits
        return true;
    }
    if (priority != 1 || !event)
        return false;
    // Event vtable slot 2 (INFERENSI GetEventType); called
    // twice when the first result is not 33 (TERAMATI quirk).
    using Fn = int32 (*)(const CEvent*);
    void* const* vtable = At<void* const*>(event, 0);
    const Fn getType = reinterpret_cast<Fn>(vtable[2]);
    if (getType(event) != 33 && getType(event) != 66)
        return false;
    if (!m_pAnim)
        return false;
    if (At<uint8>(ped, 0x585) & 0x1) // ped unchecked (TERAMATI)
        return false;
    At<float>(m_pAnim, 0x34) = -2.0f; // TERAMATI bits
    m_bIsFinished = true;
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (!m_pTargetVehicle)
        return true;

    // Speed decay (TERAMATI thresholds/comparisons, incl. NaN
    // anim time; rodata floats 0.73333335f/0.45f/0.96f).
    bool decay = false;
    if (!m_pAnim) {
        decay = true;
    } else {
        const float animTime = At<float>(m_pAnim, 0x38);
        if (!(animTime >= 0.73333335f) &&
            (At<int32>(m_pTargetVehicle, 0x734) == 9 ||
             At<int32>(m_pTargetVehicle, 0x738) == 2)) {
            decay = true;
        } else if (!(animTime >= 0.45f) &&
                   At<int32>(m_pTargetVehicle, 0x734) == 0) {
            decay = true;
        }
    }
    if (decay) {
        const float ts = timeStep;
        m_fStartCarSpeed *= std::pow(0.96f, ts);
        At<float>(ped, 0x638) =
            ts * m_fStartCarSpeed + At<float>(ped, 0x638);
    }

    if (!(At<uint64>(ped, 0x584) & uint64{0x100})) {
        if (m_pTargetVehicle &&
            At<int32>(m_pTargetVehicle, 0x734) == 0) {
            At<uint32>(ped, 0x698) |= uint32{0x8};
            At<uint32>(ped, 0x58C) |= uint32{0x100000};
        }
        return m_pAnim == nullptr;
    }

    if (!m_pAnim) {
        StartAnim(ped); // inlined in the original (TERAMATI)
        return false;
    }

    const int32 vehicleType = At<int32>(m_pTargetVehicle, 0x734);
    float threshold;
    if (vehicleType == 9 ||
        At<int32>(m_pTargetVehicle, 0x738) == 2) {
        threshold = 0.35f;
    } else {
        threshold =
            At<int32>(m_pTargetVehicle, 0x738) == 4 ? 0.15f : 0.07f;
    }
    if (At<float>(m_pAnim, 0x38) <= threshold) {
        if (vehicleType != 0)
            return false;
        const int32 animId = JumpAnimId(m_iTargetDoor);
        const int32 assocGroup =
            AssocGroup(m_pTargetVehicle, animId);
        // Vehicle vtable slot 29 (INFERENSI ProcessOpenDoor).
        using Fn = void (*)(CVehicle*, CPed*, int32, int32, int32,
                            float);
        void* const* vtable = At<void* const*>(m_pTargetVehicle, 0);
        reinterpret_cast<Fn>(vtable[29])(
            m_pTargetVehicle, ped, m_iTargetDoor, assocGroup,
            animId, At<float>(m_pAnim, 0x38));
        return false;
    }

    // Past the threshold: put the ped out of the car. The
    // stack task's clear-bytes are overwritten after
    // construction (TERAMATI).
    alignas(8) char setPedOut[0x28];
    ExtSetPedOutCtor(setPedOut, m_pTargetVehicle, m_iTargetDoor,
                     true);
    setPedOut[0x20] = static_cast<char>(m_nDoorFlagsToClear);
    setPedOut[0x21] = static_cast<char>(m_nNumGettingInToClear);
    ExtSetPedOutProcessPed(setPedOut, ped);
    ExtRemoveCarSitAnim(ped);

    CVehicle* vehicle = m_pTargetVehicle; // reloaded (TERAMATI)
    void* matrix = At<void*>(vehicle, 0x18);
    // Loaded before the matrix null check (TERAMATI quirk).
    const float matrix28 = At<float>(matrix, 0x28);
    float heading;
    if (matrix) {
        heading = std::atan2(-At<float>(matrix, 0x10),
                             At<float>(matrix, 0x14));
    } else {
        heading = At<float>(vehicle, 0x14);
    }
    if (!(matrix28 >= 0.0f))
        heading = ExtLimitRadianAngle(heading + 3.14159274f);
    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
    void* pedMatrix = At<void*>(ped, 0x18);
    if (pedMatrix)
        ExtSetRotateZOnly(pedMatrix, heading);
    else
        At<float>(ped, 0x14) = heading;

    At<uint32>(ped, 0x70) = At<uint32>(m_pTargetVehicle, 0x70);
    At<uint64>(ped, 0x68) = At<uint64>(m_pTargetVehicle, 0x68);
    At<CVehicle*>(ped, 0x180) = m_pTargetVehicle;
    At<uint64>(ped, 0x584) |= uint64{0x8000000000000000};

    if (At<int32>(m_pTargetVehicle, 0x734) == 0) {
        void* damage = static_cast<uint8*>(
                           static_cast<void*>(m_pTargetVehicle)) +
                       0x758;
        // GetDoorStatus called up to three times (TERAMATI).
        const uint32 status = ExtGetDoorStatus(damage, m_iTargetDoor);
        if (status == 0 ||
            ExtGetDoorStatus(damage, m_iTargetDoor) == 2) {
            ExtSetDoorStatus(
                damage, m_iTargetDoor,
                ExtGetDoorStatus(damage, m_iTargetDoor) + 1);
        }
    }

    ExtSetPedOutDtor(setPedOut); // inlined in the original
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const int32 animId = JumpAnimId(m_iTargetDoor);
    const int32 assocGroup = AssocGroup(m_pTargetVehicle, animId);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup,
        animId, 8.0f)); // TERAMATI immediate
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCarJumpOutCB),
        this);
}

void Self::ComputeAnimID(int32& assocGroup, int32& animId) {
    // .rodata table at 0x75FD18 (TERAMATI): doors 8..11. Any
    // other door leaves animId untouched and feeds its
    // incoming value to GetGroup (quirk).
    static const int32 table[4] = {385, 385, 384, 384};
    const uint32 index = static_cast<uint32>(m_iTargetDoor - 8);
    if (index <= 3)
        animId = table[index];
    assocGroup = AssocGroup(m_pTargetVehicle, animId);
}

bool Self::SetPedPosition(CPed* ped) {
    if (!(At<uint8>(ped, 0x585) & 0x1)) // ped unchecked
        return false;
    ExtSetPedPositionInCar(ped);
    if (!m_pAnim)
        return true;

    void* matrix = At<void*>(ped, 0x18);
    const void* position = matrix
                               ? static_cast<const uint8*>(matrix) +
                                     0x30
                               : static_cast<const uint8*>(
                                     static_cast<const void*>(ped)) +
                                     0x08;
    float vec[3];
    std::memcpy(vec, position, sizeof(vec));
    ignoreEntity = m_pTargetVehicle;
    ExtFindZCoorForPed(vec); // result ignored (TERAMATI)
    ignoreEntity = nullptr;

    const float divisor =
        (At<int32>(m_pTargetVehicle, 0x734) == 9 ||
         At<int32>(m_pTargetVehicle, 0x738) == 2)
            ? 0.27f
            : 0.07f;
    if (!m_pAnim) // reloaded in the original (TERAMATI)
        return true;
    if ((At<int16>(m_pAnim, 0x44) & ~1) != 384)
        return true;

    void* matrix2 = At<void*>(ped, 0x18); // reloaded (TERAMATI)
    const void* position2 =
        matrix2 ? static_cast<const uint8*>(matrix2) + 0x30
                : static_cast<const uint8*>(
                      static_cast<const void*>(ped)) +
                      0x08;
    if (vec[2] <= At<float>(position2, 0x08))
        return true;
    // Matrix dereferenced unchecked here (TERAMATI quirk).
    const float base = At<float>(matrix2, 0x38);
    At<float>(matrix2, 0x38) =
        base + (vec[2] - base) * (At<float>(m_pAnim, 0x38) / divisor);
    return true;
}

void Self::FinishAnimCarJumpOutCB(CAnimBlendAssociation*,
                                  void* data) {
    Self* self = static_cast<Self*>(data);
    // No blend kill (TERAMATI).
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
