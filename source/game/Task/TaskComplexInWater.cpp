// CTaskComplexInWater — see TaskComplexInWater.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x5F8C7C..0x5F8F10 and 0x5FD048..0x5FD134 of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI from
// Peds/Ped.h, Task/TaskSimpleSwim.h and
// Task/TaskSimpleClimb.h):
//   CPed: +0x08 simple position (z at +0x10), +0x18 matrix*
//     (position at matrix+0x30), +0x32 model index (int16),
//     +0x538 ped intelligence*, +0x540 player data*,
//     +0x548 CharCreatedBy byte, +0x584 ped flags qword
//     (bit9 set on climb-out; byte +0x58A bit4 =
//     bDrownsInWater).
//   CTaskSimpleSwim subtask: +0x48 m_pClimbEnt, +0x50
//     m_vecEdge, +0x5C m_fEdgeHeading, +0x60
//     m_nEdgeSurfaceType byte.
//   CPedGroup: membership at +0x10. Type-900 task: target
//     vector at +0x14 (name BELUM TERBUKTI).
// Inline subtask layout (ctor inlined here, TERAMATI):
//   CTaskComplexDie 0x38: +0x18=53, +0x1C=0, +0x20=140,
//     +0x24=4.0f, +0x28=0, byte +0x2C &= 0xF8, +0x30=0
//     (bytes +0x34..+0x37 untouched).

#include "TaskComplexInWater.h"

#include <cstdlib>
#include <cstring>

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSwimCtor(void* self, const void* targetPos, void* targetPed)
    asm("_ZN15CTaskSimpleSwimC1EPK7CVectorP4CPed");
void ExtClimbCtor(void* self, void* climbEnt, const void* handholdPos,
                  float handholdHeading, uint8 surfaceType,
                  int8 heightForAnim, bool forceClimb)
    asm("_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsSunbather(int32 model) asm("_ZN11CPopulation11IsSunbatherEi");
void* ExtGetPedsGroup(const void* ped)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern float minForStretchGrab
    asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE");
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtDie[] asm("_ZTV15CTaskComplexDie")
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

using Self = CTaskComplexInWater;

CTask* CreateSwimSubTask(const void* targetPos, void* targetPed) {
    void* task = ExtTaskNew(0x80); // sizeof CTaskSimpleSwim
    ExtSwimCtor(task, targetPos, targetPed);
    return static_cast<CTask*>(task);
}

// The drowning subtask: CTaskComplexDie ctor inlined in the
// original (TERAMATI), including the 0x2C byte keeping its
// upper 5 bits from the fresh allocation.
CTask* CreateDieSubTask() {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtDie + 0x10;
    At<int32>(task, 0x18) = 53;   // m_eMeansOfDeath
    At<int32>(task, 0x1C) = 0;    // m_animGroup
    At<int32>(task, 0x20) = 140;  // m_animID
    At<float>(task, 0x24) = 4.0f; // m_fBlendDelta
    At<float>(task, 0x28) = 0.0f; // m_fAnimSpeed
    At<uint8>(task, 0x2C) &= 0xF8;
    At<int32>(task, 0x30) = 0; // m_iFallToDeathDir
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexInWater() {}

Self::~CTaskComplexInWater() {}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 268; }

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No subtask null check (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() != 1304) // CTaskSimpleSwim
        return nullptr;
    void* swim = m_pSubTask;
    if (!At<void*>(swim, 0x48)) // m_pClimbEnt
        return nullptr;
    At<uint64>(ped, 0x584) |= 0x200; // ped flags bit9
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* pos = matrix
                           ? static_cast<const uint8*>(matrix) + 0x30
                           : static_cast<const uint8*>(
                                 static_cast<const void*>(ped)) +
                                 0x8;
    const float heightDiff =
        At<float>(swim, 0x58) - // m_vecEdge.z
        *reinterpret_cast<const float*>(pos + 0x8);
    // fcmp + lt in the original: NaN also picks 3 (quirk).
    const int8 heightForAnim =
        heightDiff >= minForStretchGrab ? 1 : 3;
    void* task = ExtTaskNew(0x48); // sizeof CTaskSimpleClimb
    ExtClimbCtor(task, At<void*>(swim, 0x48),
                 static_cast<uint8*>(swim) + 0x50, // m_vecEdge
                 At<float>(swim, 0x5C),            // m_fEdgeHeading
                 At<uint8>(swim, 0x60), // m_nEdgeSurfaceType
                 heightForAnim, false);
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (ExtIsPlayer(ped) ||
        ExtIsSunbather(At<int16>(ped, 0x32))) // model index
        return CreateSwimSubTask(nullptr, nullptr);
    if (At<uint8>(ped, 0x58A) & 0x10) // bDrownsInWater
        return CreateDieSubTask();
    if (void* group = ExtGetPedsGroup(ped)) {
        void* membership = static_cast<uint8*>(group) + 0x10;
        // GetLeader() is called again for the player-data
        // check and a third time for the ctor, the second
        // result dereferenced unchecked (quirk, TERAMATI).
        if (ExtGetLeader(membership) &&
            At<void*>(ExtGetLeader(membership), 0x540)) {
            void* task = ExtTaskNew(0x80);
            ExtSwimCtor(task, nullptr, ExtGetLeader(membership));
            return static_cast<CTask*>(task);
        }
    }
    if (At<uint8>(ped, 0x548) == 2) { // CharCreatedBy
        void* intelligence = At<void*>(ped, 0x538);
        if (ExtFindTaskByType(intelligence, 900)) {
            // Second lookup dereferenced unchecked (quirk).
            void* goTo = ExtFindTaskByType(intelligence, 900);
            alignas(4) char target[0xC];
            std::memcpy(target, static_cast<uint8*>(goTo) + 0x14,
                        sizeof(target));
            return CreateSwimSubTask(target, nullptr);
        }
    }
    void* task = ExtTaskNew(0x30); // sizeof CTaskSimpleRunAnim
    ExtRunAnimCtor(task, 0, 14, 8.0f, false);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(4);
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, 4);
    std::free(buf);
    if (GetTaskType() != 268)
        ExtClassSerializeError(268, GetTaskType());
}
