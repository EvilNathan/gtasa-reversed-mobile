#include "TaskGoToVehicleAndLean.h"

#include <cmath>

#include "TaskComplexGoToPointAndStandStill.h" // subtask 903
#include "TaskSimpleAchieveHeading.h"          // subtask 902

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly of the locked build unless marked otherwise.
// Entity position: +0x08, or matrix (+0x18) + 0x30 when a
// matrix is present; heading float +0x14; model index int16
// +0x32. Vehicle: +0x568 flag qword (bit 48 = bHasGangLeaningOn,
// INFERENSI), +0x5A0 driver, +0x68 move speed. Ped: +0x538
// intelligence ptr (-> +0x414 stuck counter int32, INFERENSI),
// +0x584 flag qword (bit 8 tested on the player ped, name
// BELUM TERBUKTI), +0x708 my vehicle. CPlayerInfo stride 0x1D8,
// first qword is the player ped. CAnimBlock stride 0x20,
// m_loaded byte +0x10 (INFERENSI from AnimBlendAssocGroup.h).
// Model info: ms_modelInfoPtrs[modelIndex] + 0x30 is the
// collision model ptr; floats at +0x00/+0x0C are the bounding
// box min.x/max.x (INFERENSI).

// Outside extern "C": CVector return type.
CVector ExtGetSpeed(void* physical, CVector point)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
CVector ExtMatrixMul(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtGetAnimationBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
bool ExtIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");

extern const float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE"); // 0x760A14, 0.5
extern const float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE"); // 0x760A18, 0.2
extern int32 staticCounterStuckCount
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
extern uint8 players[] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
extern uint8 playerInFocus
    asm("_ZN6CWorld13PlayerInFocusE"); // 0xBDCAE8
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 animBlocks[]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE"); // stride 0x20

// Weak vtable reference for the inline-constructed
// CTaskLeanOnVehicle, so host tests link with this null
// instead of stubbing the vtable (pattern from the other
// task classes).
extern char vtLeanOnVehicle[] asm("_ZTV18CTaskLeanOnVehicle")
    __attribute__((weak));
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

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}

constexpr uint64 kVehicleClaimBit = uint64{1} << 48;

void ClearVehicleClaim(void* vehicle) {
    if (vehicle)
        At<uint64>(vehicle, 0x568) &= ~kVehicleClaimBit;
}

// Abort the subtask at priority 2 when present; the result is
// discarded everywhere this is used (TERAMATI).
void AbortSubTask(CTask* subTask, CPed* ped) {
    if (subTask)
        subTask->MakeAbortable(ped, 2, nullptr);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

} // namespace

CTaskGoToVehicleAndLean::CTaskGoToVehicleAndLean(
    CVehicle* vehicle, int32 time)
    : m_pVehicle(vehicle), m_time(time),
      m_animsReferenced(false) {
    // m_onRHS and the pad bytes are left uninitialised
    // (quirk, TERAMATI).
    if (m_pVehicle)
        ExtRegisterReference(m_pVehicle,
                             reinterpret_cast<void**>(&m_pVehicle));
}

CTaskGoToVehicleAndLean::~CTaskGoToVehicleAndLean() {
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(
            ExtGetAnimationBlockIndex("gangs"));
        m_animsReferenced = false;
    }
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTask* CTaskGoToVehicleAndLean::Clone() const {
    // Only vehicle and time carry over (quirk, TERAMATI).
    return new CTaskGoToVehicleAndLean(m_pVehicle, m_time);
}

int32 CTaskGoToVehicleAndLean::GetTaskType() const {
    return 1216;
}

bool CTaskGoToVehicleAndLean::MakeAbortable(
    CPed* ped, int32 priority, const CEvent* event) {
    // No null check on the subtask (quirk, TERAMATI).
    const bool result =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (priority == 2 || result) {
        ClearVehicleClaim(m_pVehicle);
        AbortSubTask(m_pSubTask, ped);
        return true;
    }
    return false;
}

void CTaskGoToVehicleAndLean::DoTidyUp(CPed* ped) {
    ClearVehicleClaim(m_pVehicle);
    AbortSubTask(m_pSubTask, ped);
}

CTask* CTaskGoToVehicleAndLean::CreateNextSubTask(CPed* ped) {
    if (!m_pVehicle) {
        AbortSubTask(m_pSubTask, ped);
        return nullptr;
    }
    // Null subtask dereferenced here (quirk, TERAMATI);
    // GetTaskType is queried again for each comparison.
    if (m_pSubTask->GetTaskType() == 903) {
        // Face along the vehicle: right vector from the
        // matrix (no null check), negated on the left side.
        const CVector& right =
            At<CVector>(At<void*>(m_pVehicle, 0x18), 0);
        const float x = m_onRHS ? right.x : -right.x;
        const float y = m_onRHS ? right.y : -right.y;
        const float heading = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f));
        return new CTaskSimpleAchieveHeading(
            heading, headingChangeRateFrac, headingTolerance);
    }
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 902 || m_pSubTask->GetTaskType() == 203) {
        if (!m_animsReferenced) {
            void* task = ExtTaskNew(0x28);
            ExtStandStillCtor(task, 500, false, false, 8.0f);
            return static_cast<CTask*>(task);
        }
        // Inline CTaskLeanOnVehicle ctor (0x62E878): only the
        // fields below are written, pad bytes survive.
        void* task = ExtTaskNew(0x40);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtLeanOnVehicle + 0x10;
        At<void*>(task, 0x10) = m_pVehicle;
        At<int32>(task, 0x18) = m_time;
        At<uint8>(task, 0x1C) = 0;
        At<void*>(task, 0x20) = nullptr;
        At<int32>(task, 0x28) = -1;
        At<uint64>(task, 0x2C) = 0;
        At<uint16>(task, 0x34) = 0;
        At<uint16>(task, 0x38) = 0;
        At<uint8>(task, 0x3A) = 0;
        if (m_pVehicle)
            ExtRegisterReference(
                m_pVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x10));
        return static_cast<CTask*>(task);
    }
    ClearVehicleClaim(m_pVehicle);
    AbortSubTask(m_pSubTask, ped);
    return nullptr;
}

CTask* CTaskGoToVehicleAndLean::CreateFirstSubTask(CPed* ped) {
    if (m_pVehicle) {
        uint64& flags = At<uint64>(m_pVehicle, 0x568);
        if (flags & kVehicleClaimBit) {
            // Already claimed: release and give up.
            flags &= ~kVehicleClaimBit;
        } else {
            flags |= kVehicleClaimBit;
            m_targetPos = CalcTargetPos(ped);
            if (DistSq(EntityPos(ped), m_targetPos) < 1.0f)
                return nullptr; // claim flag stays set (quirk)
            return new CTaskComplexGoToPointAndStandStill(
                4, m_targetPos, 0.05f, 2.0f, false, true);
        }
    }
    AbortSubTask(m_pSubTask, ped);
    return nullptr;
}

CVector CTaskGoToVehicleAndLean::CalcTargetPos(CPed* ped) {
    void* vehicle = m_pVehicle; // no null check (TERAMATI)
    const int16 modelIndex = At<int16>(vehicle, 0x32);
    const void* colModel =
        At<void*>(modelInfoPtrs[modelIndex], 0x30);
    const float minX = At<float>(colModel, 0x0);
    const float maxX = At<float>(colModel, 0xC);

    const CVector& pedPos = EntityPos(ped);
    const CVector& vehPos = EntityPos(vehicle);
    const CVector diff{pedPos.x - vehPos.x, pedPos.y - vehPos.y,
                       pedPos.z - vehPos.z};
    void* matrix = At<void*>(vehicle, 0x18);
    float side;
    if (matrix) {
        const CVector& right = At<CVector>(matrix, 0);
        side = diff.x * right.x + diff.y * right.y +
               diff.z * right.z;
    } else {
        const float heading = At<float>(vehicle, 0x14);
        side = diff.x * std::cos(heading) +
               diff.y * std::sin(heading);
    }
    m_onRHS = side > 0.0f;
    const CVector local{m_onRHS ? maxX + 0.5f : minX - 0.5f,
                        0.0f, 0.0f};
    // Matrix dereferenced even on the heading path (quirk).
    return ExtMatrixMul(matrix, local);
}

CTask* CTaskGoToVehicleAndLean::ControlSubTask(CPed* ped) {
    // Shared give-up tail: clear the claim, abort the subtask
    // at priority 2, return nullptr (TERAMATI).
    auto giveUp = [this, ped]() -> CTask* {
        ClearVehicleClaim(m_pVehicle);
        AbortSubTask(m_pSubTask, ped);
        return nullptr;
    };
    if (!m_pVehicle)
        return giveUp();
    void* intelligence = At<void*>(ped, 0x538);
    if (At<int32>(intelligence, 0x414) >
        staticCounterStuckCount)
        return giveUp();

    const CVector& pedPos = EntityPos(ped);
    const CVector& vehPos = EntityPos(m_pVehicle);
    const CVector diff{pedPos.x - vehPos.x, pedPos.y - vehPos.y,
                       pedPos.z - vehPos.z};
    const CVector speed = ExtGetSpeed(m_pVehicle, diff);
    // Driver present, or the vehicle is moving at the ped's
    // offset: try to abort; success gives up, refusal falls
    // through (subtask null-dereferenced, quirk TERAMATI).
    if (At<void*>(m_pVehicle, 0x5A0) ||
        std::sqrt(speed.x * speed.x + speed.y * speed.y +
                  speed.z * speed.z) > 0.01f) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return giveUp();
    }
    // m_targetPos is compared but never updated (quirk).
    if (DistSq(CalcTargetPos(ped), m_targetPos) > 0.01f) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return giveUp();
    }

    // Stream the "gangs" anim block in/out. Skipped (busy)
    // while the player's vehicle is moving fast (TERAMATI;
    // field names INFERENSI as noted at the top).
    void* playerPed =
        At<void*>(players + playerInFocus * 0x1D8, 0);
    void* playerVehicle = At<void*>(playerPed, 0x708);
    bool busy;
    if (playerVehicle &&
        (At<uint64>(playerPed, 0x584) & 0x100)) {
        const CVector& moveSpeed =
            At<CVector>(playerVehicle, 0x68);
        busy = moveSpeed.x * moveSpeed.x +
                   moveSpeed.y * moveSpeed.y +
                   moveSpeed.z * moveSpeed.z >
               0.04f;
        if (!busy)
            busy = ExtIsVeryBusy();
    } else {
        busy = ExtIsVeryBusy();
    }
    if (m_animsReferenced) {
        if (!busy) {
            ExtRemoveAnimBlockRef(
                ExtGetAnimationBlockIndex("gangs"));
            m_animsReferenced = false;
        }
    } else if (!busy) {
        const int32 index = ExtGetAnimationBlockIndex("gangs");
        if (animBlocks[index * 0x20 + 0x10] == 1) {
            ExtAddAnimBlockRef(index);
            m_animsReferenced = true;
        } else {
            ExtRequestModel(index + 0x63E7, 8);
        }
    }
    return m_pSubTask;
}
