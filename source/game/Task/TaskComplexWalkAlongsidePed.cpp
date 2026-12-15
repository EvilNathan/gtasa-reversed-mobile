#include "TaskComplexWalkAlongsidePed.h"

#include <cmath>
#include <cstddef>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (forward row at +0x10, position at +0x30), +0x20 clump,
// +0x538 intelligence ptr (task manager at +0x08, int at
// +0x414 compared against 9 — static counter, name
// INFERENSI), +0x585 flag byte bit0 (in vehicle, INFERENSI),
// +0x58C flag qword (bit48 written here, name BELUM
// TERBUKTI), +0x708 vehicle ptr. Anim association float
// +0x3C speed (INFERENSI). Go-to task fields +0x14 target
// vector, +0x20 radius, +0x24 flags byte (INFERENSI). Seek
// task fields +0x18 entity, +0x20/+0x24 ints (50000/1000),
// +0x28..+0x34 floats (0.5/5/0/2, +0x30 overwritten with 3
// by ControlSubTask), +0x38..+0x4C zeroes, embedded XY-offset
// calculator at +0x50 (offset vector +0x58, int +0x68 set
// 6 then 7, flags byte +0x6C masked with 0xF0 then OR 8 —
// the masked byte is whatever the allocation held, quirk
// kept; field names BELUM TERBUKTI).
//
// Float constants loaded from .rodata in the original and
// written as literals here (same float values): 0.0625
// (0x740AF0), -0.0125 (0x760754), 0.013 (0x760758), 0.85
// (0x73914C), 0.0125 (0x73DD84). The go-to radius is loaded
// through the GOT from CTaskSimpleGoTo::ms_fTargetRadius
// (0x760A10, 0.5).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
int32 ExtGetMoveStateFromGoToTask(const void* intelligence)
    asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv");
void* ExtFindActiveTaskByType(const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void ExtSetMoveAnimSpeed(void* ped, void* assoc)
    asm("_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation");

extern float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntity"
        "I32CEntitySeekPosCalculatorXYOffsetE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset")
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

using Self = CTaskComplexWalkAlongsidePed;

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Original fmadd order: dx*dx + dy*dy with the first product
// fused, then + 0.0 (TERAMATI).
float DistSq2D(float dx, float dy) {
    return std::fma(dx, dx, dy * dy) + 0.0f;
}

// Dot with the matrix forward row (+0x10..+0x18), original
// fmadd order: (y*fy) + x*fx fused, then + z*fz fused.
float DotForward(const CVector& v, const CVector& fwd) {
    return std::fma(v.z, fwd.z, std::fma(v.x, fwd.x, v.y * fwd.y));
}

// The d == 0.0625 path: let SetMoveAnimSpeed recompute the
// speed, then step the old speed toward it by 0.0125 unless
// it already moved less than 0.013 (TERAMATI).
void StepAnimSpeed(void* ped, void* assoc) {
    const float oldSpeed = At<float>(assoc, 0x3C);
    ExtSetMoveAnimSpeed(ped, assoc);
    const float newSpeed = At<float>(assoc, 0x3C);
    float speed = oldSpeed;
    if (!(std::fabs(oldSpeed - newSpeed) < 0.013f)) {
        speed = oldSpeed + (oldSpeed <= newSpeed ? 0.0125f : -0.0125f);
    }
    At<float>(assoc, 0x3C) = speed;
}

} // namespace

// Outside extern "C"/anonymous namespace: returns CVector.
extern CVector ExtMatrixTimesVector(const CMatrix& matrix,
                                    const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
namespace {
CVector MatrixTimesVector(const CMatrix& matrix, const CVector& vec) {
    return ExtMatrixTimesVector(matrix, vec);
}
} // namespace

Self::CTaskComplexWalkAlongsidePed(CPed* targetPed, float giveUpDist)
    : m_pTargetPed(targetPed), m_giveUpDist(giveUpDist), m_Offset() {
    // Unconditional, even when targetPed is null (quirk), and
    // m_giveUpDist is stored again afterwards (TERAMATI).
    ExtRegisterReference(m_pTargetPed,
                         reinterpret_cast<void**>(&m_pTargetPed));
    m_giveUpDist = giveUpDist;
}

Self::~CTaskComplexWalkAlongsidePed() {
    if (m_pTargetPed) {
        ExtCleanUpOldReference(
            m_pTargetPed, reinterpret_cast<void**>(&m_pTargetPed));
    }
}

CTask* Self::Clone() const {
    // The original inlines the ctor with exactly these
    // arguments (TERAMATI), so m_Offset resets to zero.
    void* mem = ExtTaskNew(0x30);
    return ::new (mem)
        CTaskComplexWalkAlongsidePed(m_pTargetPed, m_giveUpDist);
}

int32 Self::GetTaskType() const { return 1208; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // No null check on m_pSubTask (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pTargetPed) {
        return nullptr;
    }
    int32 type = 907;
    // Leave-car only when flagged in-vehicle but with no
    // vehicle pointer (quirk, TERAMATI).
    if ((At<uint8>(ped, 0x585) & 1) && !At<void*>(ped, 0x708)) {
        type = 704;
    }
    return CreateSubTask(type, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pTargetPed) {
        return nullptr;
    }
    switch (m_pSubTask->GetTaskType()) {
    case 203:
    case 704:
        return CreateSubTask(907, ped);
    case 907:
        return CreateSubTask(203, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 203: {
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 10, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                        false);
        return static_cast<CTask*>(task);
    }
    case 907: {
        // Inline CTaskComplexSeekEntity<XYOffset> ctor
        // (TERAMATI stores); seek m_pTargetPed at m_Offset.
        void* task = ExtTaskNew(0x70);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtSeekEntity + 0x10;
        At<CPed*>(task, 0x18) = m_pTargetPed;
        At<uint32>(task, 0x20) = 50000;
        At<uint32>(task, 0x24) = 1000;
        At<float>(task, 0x28) = 0.5f;
        At<float>(task, 0x2C) = 5.0f;
        At<float>(task, 0x30) = 0.0f;
        At<float>(task, 0x34) = 2.0f;
        At<uint64>(task, 0x38) = 0;
        At<uint16>(task, 0x40) = 0;
        At<uint64>(task, 0x44) = 0;
        At<uint16>(task, 0x4C) = 0;
        At<void*>(task, 0x50) = vtSeekPosCalc + 0x10;
        At<uint64>(task, 0x58) = 0;
        At<uint32>(task, 0x60) = 0;
        At<uint32>(task, 0x68) = 6;
        At<uint8>(task, 0x6C) &= 0xF0;
        if (m_pTargetPed) {
            ExtRegisterReference(m_pTargetPed,
                                 &At<void*>(task, 0x18));
        }
        At<CVector>(task, 0x58) = m_Offset;
        At<uint8>(task, 0x6C) |= 8;
        At<uint32>(task, 0x68) = 7;
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetPed) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            return nullptr;
        }
        return m_pSubTask;
    }

    void* pedAssoc = ExtGetAssociation(At<void*>(ped, 0x20), 0);
    void* targetAssoc =
        ExtGetAssociation(At<void*>(m_pTargetPed, 0x20), 0);
    const int32 targetMoveState = ExtGetMoveStateFromGoToTask(
        At<void*>(m_pTargetPed, 0x538));

    const CVector& targetPos = EntityPos(m_pTargetPed);
    const CVector& pedPos = EntityPos(ped);
    const float dx = targetPos.x - pedPos.x;
    const float dy = targetPos.y - pedPos.y;
    const float distSq = DistSq2D(dx, dy);
    // NaN distSq also gives up (b.le in the original).
    if (!(distSq <= m_giveUpDist * m_giveUpDist)) {
        return nullptr;
    }

    bool pedFlag = false;
    bool targetFlag = false;

    if (m_pSubTask->GetTaskType() == 907) {
        At<CVector>(m_pSubTask, 0x58) = m_Offset;
        At<float>(m_pSubTask, 0x30) = 3.0f;
        void* intelligence = At<void*>(ped, 0x538);
        const int32 staticCounter = At<int32>(intelligence, 0x414);
        void* taskManager =
            static_cast<uint8*>(intelligence) + 0x8;
        void* followTask = ExtFindActiveTaskByType(taskManager, 906);
        void* goToTask = ExtFindActiveTaskByType(taskManager, 900);

        if (!followTask && goToTask) {
            void* targetMatrix = At<void*>(m_pTargetPed, 0x18);
            CVector worldOffset = MatrixTimesVector(
                *reinterpret_cast<const CMatrix*>(targetMatrix),
                m_Offset);
            const CVector& pos = EntityPos(ped);
            // Move states 4, 6, 7 (bitmask 0xD0, unsigned
            // compare against 7).
            if (static_cast<uint32>(targetMoveState) <= 7 &&
                (0xD0 >> targetMoveState) & 1) {
                const CVector& fwd =
                    *reinterpret_cast<const CVector*>(
                        static_cast<const uint8*>(targetMatrix) +
                        0x10);
                if (DotForward(pos, fwd) -
                        DotForward(worldOffset, fwd) <
                    0.0f) {
                    const float d = DistSq2D(worldOffset.x - pos.x,
                                             worldOffset.y - pos.y);
                    if (pedAssoc && d < 2.0f) {
                        worldOffset.x =
                            std::fma(fwd.x, 2.0f, worldOffset.x);
                        worldOffset.y =
                            std::fma(fwd.y, 2.0f, worldOffset.y);
                        worldOffset.z =
                            std::fma(fwd.z, 2.0f, worldOffset.z);
                    }
                    if (pedAssoc && !(d >= 0.0625f)) {
                        // Too close (or NaN): follower slows,
                        // target speeds up.
                        float& speed = At<float>(pedAssoc, 0x3C);
                        speed = std::fmax(speed - 0.0125f, 0.85f);
                        pedFlag = true;
                        if (targetAssoc) {
                            float& targetSpeed =
                                At<float>(targetAssoc, 0x3C);
                            targetSpeed = std::fmin(
                                targetSpeed + 0.0125f, 1.25f);
                            targetFlag = true;
                        }
                    } else if (pedAssoc && d > 0.0625f) {
                        float& speed = At<float>(pedAssoc, 0x3C);
                        speed = std::fmin(speed + 0.0125f, 1.25f);
                        pedFlag = true;
                        if (targetAssoc) {
                            float& targetSpeed =
                                At<float>(targetAssoc, 0x3C);
                            targetSpeed = std::fmax(
                                targetSpeed - 0.0125f, 0.85f);
                            targetFlag = true;
                        }
                    } else if (pedAssoc) {
                        // d == 0.0625 exactly.
                        StepAnimSpeed(ped, pedAssoc);
                        pedFlag = true;
                        if (targetAssoc) {
                            StepAnimSpeed(m_pTargetPed, targetAssoc);
                            targetFlag = true;
                        }
                    }
                }
            }
            if (At<float>(goToTask, 0x14) != worldOffset.x ||
                At<float>(goToTask, 0x18) != worldOffset.y ||
                At<float>(goToTask, 0x1C) != worldOffset.z ||
                At<float>(goToTask, 0x20) != goToTargetRadius) {
                At<CVector>(goToTask, 0x14) = worldOffset;
                At<float>(goToTask, 0x20) = goToTargetRadius;
                At<uint8>(goToTask, 0x24) =
                    (At<uint8>(goToTask, 0x24) & 0xD0) | 0x20;
            }
        }

        if (distSq < 4.0f && staticCounter >= 9 &&
            m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            m_Offset = CVector(dx, dy, 0.0f);
            void* task = ExtTaskNew(0x28);
            ExtStandStillCtor(task, 10, false, false, 8.0f);
            return static_cast<CTask*>(task);
        }
    }

    At<uint64>(ped, 0x58C) =
        (At<uint64>(ped, 0x58C) & ~(uint64(1) << 48)) |
        (uint64(pedFlag) << 48);
    At<uint64>(m_pTargetPed, 0x58C) =
        (At<uint64>(m_pTargetPed, 0x58C) & ~(uint64(1) << 48)) |
        (uint64(targetFlag) << 48);
    return m_pSubTask;
}
