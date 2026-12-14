#include "TaskSimpleCarAlign.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x18 matrix pointer (right vector at matrix+0x00),
// vehicle+0x4A8 handling pointer (anim-group byte at +0xDE,
// names INFERENSI from TaskCarUtils.cpp), vehicle+0x734 int32
// (name BELUM TERBUKTI), ped+0x08 placement position, ped+0x14
// heading angle (INFERENSI), ped+0x18 matrix pointer (forward
// at matrix+0x10, position at matrix+0x30), ped+0x20 clump
// (INFERENSI), ped+0x6C4/+0x6C8 headings (INFERENSI current /
// desired), anim+0x34 float (INFERENSI m_fBlendDelta).

// Outside extern "C" / anonymous namespace: returns CVector
// by value.
extern CVector ExtGetPositionToOpenCarDoor(const CVehicle& vehicle,
                                           int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");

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
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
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

using Self = CTaskSimpleCarAlign;

// Ped forward vector, recomputed at each use in the original
// (TERAMATI three times in FixHeading): matrix row at +0x10,
// or (-sin(heading), cos(heading), 0) without a matrix.
CVector PedForward(const CPed* ped) {
    const float* matrix = At<const float*>(ped, 0x18);
    if (matrix)
        return CVector(matrix[4], matrix[5], matrix[6]);
    const float heading = At<float>(ped, 0x14);
    return CVector(-std::sin(heading), std::cos(heading), 0.0f);
}

float Dot(const CVector& a, const CVector& b) {
    // fmadd order in the original (TERAMATI).
    return a.z * b.z + (a.y * b.y + a.x * b.x);
}

} // namespace

Self::CTaskSimpleCarAlign(CVehicle* vehicle,
                          const CVector& targetDoorPos, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility)
    : m_bIsFinished(false), m_pAnim(nullptr),
      m_pTargetVehicle(vehicle), m_vTargetDoorPos(targetDoorPos),
      m_iTargetDoor(door), m_pUtility(utility) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskSimpleCarAlign() {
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
    return new Self(m_pTargetVehicle, m_vTargetDoorPos,
                    m_iTargetDoor, m_pUtility);
}

int32 Self::GetTaskType() const { return 801; }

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
    FixHeading(ped);
    StartAnim(ped); // inlined in the original (TERAMATI)
    return false;
}

void Self::StartAnim(const CPed* ped) {
    const CVector doorPos =
        ExtGetPositionToOpenCarDoor(*m_pTargetVehicle,
                                    m_iTargetDoor);
    const float* matrix = At<const float*>(ped, 0x18);
    const float pedZ = matrix ? matrix[14] : At<float>(ped, 0x10);
    const float height = std::fmax(doorPos.z - pedZ, 0.0f);
    const bool high = height > ms_fMinHeightForJump;
    const int32 animId = (m_iTargetDoor & ~1) == 10
                             ? (high ? 353 : 351)
                             : (high ? 354 : 352);
    const void* handling = At<const void*>(m_pTargetVehicle, 0x4A8);
    const uint8 animGroup = At<uint8>(handling, 0xDE);
    const void* group = vehicleAnimGroups + animGroup * 0x94;
    const int32 assocGroup = ExtGetGroup(group, animId);
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(const_cast<CPed*>(ped), 0x20), assocGroup, animId,
        4.0f));
    // No null check on m_pAnim (TERAMATI quirk).
    ExtSetFinishCallback(
        m_pAnim,
        reinterpret_cast<void*>(&Self::FinishAnimCarAlignCB), this);
}

void Self::FixHeading(CPed* ped) {
    if (!m_pTargetVehicle)
        return;
    if (At<int32>(m_pTargetVehicle, 0x734) != 0)
        return;
    // Matrix pointer dereferenced unchecked (TERAMATI quirk).
    const float* matrix = At<const float*>(m_pTargetVehicle, 0x18);
    CVector right(matrix[0], matrix[1], matrix[2]);
    if ((m_iTargetDoor & ~1) == 10) {
        right.x = -right.x;
        right.y = -right.y;
        right.z = -right.z;
    }
    float dot = Dot(right, PedForward(ped));
    if (!(dot > 0.0f)) // NaN also returns (TERAMATI b.le)
        return;
    if (dot >= 0.1f) // TERAMATI .rodata constant at 0x713514
        return;
    dot = Dot(right, PedForward(ped));
    right.x *= dot;
    right.y *= dot; // right.z is not scaled (TERAMATI quirk)
    const CVector forward = PedForward(ped);
    const float x = (forward.x - right.x) - right.x;
    const float y = (forward.y - right.y) - right.y;
    const float heading = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f));
    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
}

bool Self::SetPedPosition(CPed* ped) {
    // Result discarded in the original (TERAMATI quirk).
    ExtGetPositionToOpenCarDoor(*m_pTargetVehicle, m_iTargetDoor);
    ExtUtilityProcessPed(m_pUtility, ped, m_pTargetVehicle,
                         m_pAnim);
    return true;
}

void Self::FinishAnimCarAlignCB(CAnimBlendAssociation*, void* data) {
    Self* self = static_cast<Self*>(data);
    self->m_pAnim = nullptr;
    self->m_bIsFinished = true;
}
