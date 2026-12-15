// CTaskComplexStuckInAir — see TaskComplexStuckInAir.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x64C3D4..0x64CAD0 and 0x64DE54..0x64DF40 of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed: +0x08 position vector (no-matrix fallback), +0x18
//     matrix* (basis vectors at +0x00/+0x10, translation at
//     +0x30), +0x20 clump* (RpAnimBlendClumpGetAssociation
//     arg), +0x538 intelligence* (stuck checker at +0x404:
//     m_nStuckCounter uint16 at +0x410, m_nStuck uint16 at
//     +0x412 — DWARF CPedStuckChecker), +0x540 player-data*
//     (null check only), +0x584 ped flag word (uint64; bit
//     0 set here, bit 9 cleared on the 203 control path),
//     +0x6C8 desired heading float.
//   CAnimBlendAssociation: +0x30 blend amount, +0x34 blend
//     delta (names INFERENSI).
//   TheCamera: +0x154 float subtracted from the pad angle
//     (camera heading, INFERENSI).
//   Fall subtask (207): byte at +0x10 tested on the 208
//     control path (name BELUM TERBUKTI).

#include "TaskComplexStuckInAir.h"

#include <cstdlib> // rand, malloc, free (libc, as original)

#include "TaskComplexFallAndGetUp.h" // 208, reversed
#include "TaskComplexFleePoint.h"    // 908, reversed
#include "TaskComplexJump.h"         // 211, reversed

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int16 ExtGetPedWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int16 ExtGetPedWalkUpDown(void* pad)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
bool ExtJumpJustDown(void* pad) asm("_ZN4CPad12JumpJustDownEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* ExtGetAnimAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern char theCamera[] asm("TheCamera");
} // extern "C"

using Self = CTaskComplexStuckInAir;

// CPedIntelligence::m_stuckChecker.m_nStuck (TERAMATI offset).
uint16 StuckCount(const CPed* ped) {
    return At<uint16>(At<const void*>(ped, 0x538), 0x412);
}
// Clears m_nStuckCounter and m_nStuck with one int32 store
// (TERAMATI).
void ClearStuck(CPed* ped) {
    At<int32>(At<void*>(ped, 0x538), 0x410) = 0;
}
void SetPedFlagBit0(CPed* ped) {
    At<uint64>(ped, 0x584) |= uint64(1);
}

// Inline-sized CTaskSimpleStandStill(5000, false, false,
// 8.0f): no reversed header yet, extern ctor (TERAMATI).
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 5000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexStuckInAir() = default;

Self::~CTaskComplexStuckInAir() = default;

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 515; }

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 203: // StandStill
        SetPedFlagBit0(ped);
        return MakeStandStill();
    case 208: // FallAndGetUp(anim 26, group 0, down 1000);
              // ctor inlined in the original, byte-equal
              // field writes TERAMATI. No ped flag here.
        ClearStuck(ped);
        return new CTaskComplexFallAndGetUp(
            static_cast<AnimationId>(26),
            static_cast<AssocGroupId>(0), 1000);
    case 211: // Jump(-1); ctor inlined in the original,
              // byte-equal field writes TERAMATI.
        SetPedFlagBit0(ped);
        ClearStuck(ped);
        return new CTaskComplexJump(-1);
    case 908: { // FleePoint away from the ped matrix
        SetPedFlagBit0(ped);
        const void* matrix = At<const void*>(ped, 0x18);
        // Basis vector at matrix+0x10 is dereferenced
        // before the null check (quirk, TERAMATI); only
        // the position falls back to ped+0x08.
        const float ax = At<float>(matrix, 0x10);
        const float ay = At<float>(matrix, 0x14);
        const float az = At<float>(matrix, 0x18);
        const float* pos = matrix ? &At<float>(matrix, 0x30)
                                  : &At<float>(ped, 0x08);
        CVector flee(pos[0] - ax * 0.5f, pos[1] - ay * 0.5f,
                     pos[2] - az * 0.5f);
        // Side picked by rand() & 1, basis vector at
        // matrix+0x00 read after the rand() call (TERAMATI
        // order, matrix dereferenced unchecked again).
        if (std::rand() & 1) {
            flee.x += At<float>(matrix, 0x00) * 0.5f;
            flee.y += At<float>(matrix, 0x04) * 0.5f;
            flee.z += At<float>(matrix, 0x08) * 0.5f;
        } else {
            flee.x -= At<float>(matrix, 0x00) * 0.5f;
            flee.y -= At<float>(matrix, 0x04) * 0.5f;
            flee.z -= At<float>(matrix, 0x08) * 0.5f;
        }
        return new CTaskComplexFleePoint(flee, false, 5.0f,
                                         10000);
    }
    default: // includes terminal 1302
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    return CreateSubTask(StuckCount(ped) == 2 ? 208 : 203, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203:
        if (StuckCount(ped) == 0)
            return CreateSubTask(1302, ped);
        return CreateSubTask(At<void*>(ped, 0x540) ? 203 : 211,
                             ped);
    case 208:
    case 908:
        return CreateSubTask(StuckCount(ped) == 0 ? 1302 : 203,
                             ped);
    case 211:
        if (StuckCount(ped) != 0)
            return CreateSubTask(203, ped);
        return CreateSubTask(At<void*>(ped, 0x540) ? 1302 : 908,
                             ped);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    CTask* result = m_pSubTask;
    switch (result->GetTaskType()) {
    case 208:
        // GetSubTask() is re-issued for every check instead
        // of caching (quirk, TERAMATI).
        if (m_pSubTask->GetSubTask() &&
            m_pSubTask->GetSubTask()->GetTaskType() == 207 &&
            At<uint8>(m_pSubTask->GetSubTask(), 0x10) != 0 &&
            StuckCount(ped) != 0)
            SetPedFlagBit0(ped);
        break;
    case 908:
        if (StuckCount(ped) != 0) {
            SetPedFlagBit0(ped);
            result = MakeStandStill();
        }
        break;
    case 211:
        if (StuckCount(ped) == 0)
            break;
        if (!m_pSubTask->GetSubTask())
            break;
        if (m_pSubTask->GetSubTask()->GetTaskType() == 241 ||
            (m_pSubTask->GetSubTask()->GetSubTask() &&
             m_pSubTask->GetSubTask()
                     ->GetSubTask()
                     ->GetTaskType() == 241)) {
            SetPedFlagBit0(ped);
            result = MakeStandStill();
        }
        break;
    case 203:
        if (StuckCount(ped) == 0) {
            result = nullptr;
            break;
        }
        if (At<void*>(ped, 0x540)) {
            // Player ped: steer + jump out. The pad is
            // used with no null check (quirk, TERAMATI).
            void* pad = ExtGetPadFromPlayer(ped);
            const int16 walkLR = ExtGetPedWalkLeftRight(pad);
            const int16 walkUD = ExtGetPedWalkUpDown(pad);
            if (((walkLR | walkUD) & 0xFFFF) != 0) {
                const float angle =
                    ExtGetRadianAngleBetweenPoints(
                        0.0f, 0.0f,
                        -static_cast<float>(walkLR),
                        static_cast<float>(walkUD));
                At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
                    angle - At<float>(theCamera, 0x154));
            }
            if (ExtJumpJustDown(pad)) {
                SetPedFlagBit0(ped);
                ClearStuck(ped);
                result = new CTaskComplexJump(-1);
            }
        }
        // Clear flag bit 9, set bit 0, then fade out anims
        // 116..121 that are blending in (TERAMATI).
        At<uint64>(ped, 0x584) =
            (At<uint64>(ped, 0x584) & ~uint64(0x201)) | 1;
        for (uint32 animId = 0x74; animId <= 0x79; ++animId) {
            void* assoc = ExtGetAnimAssociation(
                At<void*>(ped, 0x20), animId);
            if (assoc && At<float>(assoc, 0x30) > 0.0f &&
                At<float>(assoc, 0x34) >= 0.0f)
                At<float>(assoc, 0x34) = -8.0f;
        }
        break;
    default:
        break;
    }
    if (result != m_pSubTask)
        m_pSubTask->MakeAbortable(ped, 1, nullptr);
    return result;
}

void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 515)
        ExtClassSerializeError(515, GetTaskType());
}
