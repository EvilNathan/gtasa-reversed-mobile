#include "TaskComplexWander.h"

#include <cstdlib>
#include <cstring>

#include "../Core/General.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position at
// matrix+0x30), +0x30 uint16 passed to
// TakeWidthIntoAccountForWandering and mixed into UpdateDir's
// seed (name BELUM TERBUKTI), +0x32 int16 model index (entity),
// +0x538 intelligence ptr (vehicle scanner +0x180, ped scanner
// +0x218, stuck counter int +0x414), +0x585 bit0 in vehicle,
// +0x630 int anim group, +0x708 vehicle ptr, +0x720 int ped
// type. Model info: ms_modelInfoPtrs[model] -> ptr at +0x30 ->
// float at +0x24 (radius, name BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void ExtRunAnimCtorShort(void* self, int32 group, int32 anim,
                         float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtCarDriveCtor(void* self, void* vehicle, void* utility,
                     bool flag)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
void ExtObserveTrafficCtor(void* self, int32 time, float heading)
    asm("_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC1Eif");
void ExtCrossRoadCtor(void* self, int32 time, float heading)
    asm("_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC1Eif");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtClosestPed(const void* scanner)
    asm("_ZNK11CPedScanner20GetClosestPedInRangeEv");
void* ExtClosestVehicle(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");

extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern int32 frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtWanderStandard[]
    asm("_ZTV26CTaskComplexWanderStandard") __attribute__((weak));
extern char vtWanderCop[] asm("_ZTV21CTaskComplexWanderCop")
    __attribute__((weak));
extern char vtWanderMedic[] asm("_ZTV23CTaskComplexWanderMedic")
    __attribute__((weak));
extern char vtWanderCriminal[]
    asm("_ZTV26CTaskComplexWanderCriminal") __attribute__((weak));
extern char vtWanderProstitute[]
    asm("_ZTV28CTaskComplexWanderProstitute")
    __attribute__((weak));
extern char vtScratchHead[] asm("_ZTV22CTaskSimpleScratchHead")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
    __attribute__((weak));
extern char vtCarDriveTimed[]
    asm("_ZTV24CTaskSimpleCarDriveTimed") __attribute__((weak));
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
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}
uint16 PedU16(const CPed* ped) { return At<uint16>(ped, 0x30); }
bool InVehicle(const CPed* ped) {
    return At<uint8>(ped, 0x585) & 1;
}
void* Intelligence(const CPed* ped) {
    return At<void*>(ped, 0x538);
}

int32 SubTaskType(const CTask* task) {
    return task->GetTaskType(); // no null check (TERAMATI)
}

// Inline CTaskSimpleScratchHead: RunAnim(group 0, anim 135,
// blend 4, task type 421, "ScratchHead", false), vtable swapped.
CTask* MakeScratchHead() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, 135, 4.0f, 421, "ScratchHead", false);
    At<void*>(task, 0) = vtScratchHead + 0x10;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleGoToPoint towards the wander target of
// self->m_NextNode; move state/radius are read after the
// allocation, as in the original (TERAMATI).
CTask* MakeGoToPoint(const CTaskComplexWander* self,
                     const CPed* ped) {
    CVector target = ThePaths.TakeWidthIntoAccountForWandering(
        self->m_NextNode, PedU16(ped));
    target.z += 1.0f;
    void* task = ExtTaskNew(0x38);
    const int32 moveState = self->m_iMoveState;
    const float radius = self->m_targetRadius;
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = moveState;
    At<CVector>(task, 0x14) = target;
    At<float>(task, 0x20) = radius;
    // Flag bytes keep their high bits from the allocation.
    At<uint8>(task, 0x24) &= 0xC0;
    At<uint8>(task, 0x25) &= 0xE0;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleCarDriveTimed: CarDrive(vehicle, nullptr,
// false) plus duration 2000 at +0x74, +0x78 zeroed, uint16 at
// +0x80 zeroed (bytes +0x82..+0x87 untouched, quirk).
CTask* MakeCarDriveTimed(const CPed* ped) {
    void* task = ExtTaskNew(0x88);
    ExtCarDriveCtor(task, At<void*>(ped, 0x708), nullptr, false);
    At<uint16>(task, 0x80) = 0;
    At<int32>(task, 0x74) = 2000;
    At<void*>(task, 0) = vtCarDriveTimed + 0x10;
    At<void*>(task, 0x78) = nullptr;
    return static_cast<CTask*>(task);
}

// One inlined wander-subclass construction from
// GetWanderTaskByPedType. extra: 0 none (medic), 1 standard/
// criminal field pattern, 2 prostitute, 3 cop. The zeroed
// ranges are exact; the gaps keep allocation contents (quirk).
CTaskComplexWander* MakeWanderSubclass(std::size_t size,
                                       char* vtable, int extra) {
    void* task = ExtTaskNew(size);
    // (rand() & 0xFFFF) * 2^-16, truncated after scaling by 8.
    const int32 dir = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 8.0f);
    ExtTaskComplexCtor(task);
    At<int32>(task, 0x18) = 4;
    At<uint8>(task, 0x1C) = static_cast<uint8>(dir);
    At<float>(task, 0x20) = 0.5f;
    At<uint16>(task, 0x24) = 0xFFFF;
    At<uint16>(task, 0x28) = 0xFFFF;
    At<int32>(task, 0x2C) = 0;
    At<void*>(task, 0) = vtable + 0x10;
    At<uint8>(task, 0x30) =
        static_cast<uint8>((At<uint8>(task, 0x30) & 0xF0) | 1);
    uint8* bytes = static_cast<uint8*>(task);
    if (extra == 1 || extra == 2) {
        std::memset(bytes + 0x34, 0, 0xA); // 0x34..0x3D
        if (extra == 1)
            std::memset(bytes + 0x40, 0, 4);
        else
            std::memset(bytes + 0x40, 0, 8);
    } else if (extra == 3) {
        std::memset(bytes + 0x38, 0, 0x10); // 0x38..0x47
        At<uint16>(task, 0x48) = 0;
        std::memset(bytes + 0x4C, 0, 8);  // 0x4C..0x53
        std::memset(bytes + 0x58, 0, 0x10); // 0x58..0x67
        At<uint16>(task, 0x68) = 0;
    }
    return static_cast<CTaskComplexWander*>(task);
}

// 2D blocked test shared by both ScanForBlockedNode overloads:
// strictly inside (modelRadius + 1)^2 of the entity (TERAMATI).
bool BlockedByEntity(const CVector& target, const void* entity) {
    const int16 model = At<int16>(entity, 0x32);
    void* colModel = At<void*>(modelInfoPtrs[model], 0x30);
    const float radius = At<float>(colModel, 0x24);
    const CVector& pos = EntityPos(entity);
    const float dx = target.x - pos.x;
    const float dy = target.y - pos.y;
    const float distSq = dx * dx + dy * dy + 0.0f;
    const float range = radius + 1.0f;
    return distSq < range * range;
}

} // namespace

const float CTaskComplexWander::ms_fTargetRadius = 0.5f;
const int32 CTaskComplexWander::ms_iTrafficLightWaitTime = 2000;
const int32 CTaskComplexWander::ms_iCrossRoadLookTime = 2000;
const float CTaskComplexWander::ms_fBlockedNodeDistance = 3.0f;

CTaskComplexWander*
CTaskComplexWander::GetWanderTaskByPedType(const CPed& ped) {
    return GetWanderTaskByPedType(At<int32>(&ped, 0x720));
}

CTaskComplexWander*
CTaskComplexWander::GetWanderTaskByPedType(int32 pedType) {
    switch (pedType) {
    case 6:
        return MakeWanderSubclass(0x70, vtWanderCop, 3);
    case 18:
        return MakeWanderSubclass(0x38, vtWanderMedic, 0);
    case 20:
        return MakeWanderSubclass(0x48, vtWanderCriminal, 1);
    case 22:
        return MakeWanderSubclass(0x48, vtWanderProstitute, 2);
    default:
        return MakeWanderSubclass(0x48, vtWanderStandard, 1);
    }
}

CTaskComplexWander::CTaskComplexWander(int32 moveState, uint8 dir,
                                       bool sensibly,
                                       float targetRadius)
    : m_iMoveState(moveState), m_iDir(dir),
      m_targetRadius(targetRadius), m_lastUpdateDirFrameCount(0) {
    m_LastNode.Region = 0xFFFF;
    m_NextNode.Region = 0xFFFF;
    m_bWanderSensibly = sensibly ? 1 : 0;
    m_bNewDir = 0;
    m_bNewNodes = 0;
    m_bAllNodesBlocked = 0;
}

CTaskComplexWander::~CTaskComplexWander() = default;

int32 CTaskComplexWander::GetTaskType() const { return 912; }

void CTaskComplexWander::SetDir(int32 dir) {
    if (m_iDir != dir) {
        m_iDir = static_cast<uint8>(dir);
        m_bNewDir = 1;
    }
}

void CTaskComplexWander::ContinueFrom(
    const CTaskComplexWander& other) {
    if (m_LastNode != other.m_LastNode ||
        m_NextNode != other.m_NextNode) {
        m_LastNode = other.m_LastNode;
        m_NextNode = other.m_NextNode;
        m_bNewNodes = 1;
        m_iDir = other.m_iDir;
    }
}

CTask* CTaskComplexWander::CreateFirstSubTask(CPed* ped) {
    if (InVehicle(ped))
        return CreateSubTask(ped, 704);
    UpdateDir(ped);
    UpdatePathNodes(ped, m_iDir, m_LastNode, m_NextNode, m_iDir);
    return CreateSubTask(ped, 900);
}

CTask* CTaskComplexWander::CreateSubTask(const CPed* ped,
                                         int32 type) {
    switch (type) {
    case 225: {
        void* task = ExtTaskNew(0x20);
        ExtObserveTrafficCtor(task, ms_iTrafficLightWaitTime,
                              ComputeTargetHeading(ped));
        return static_cast<CTask*>(task);
    }
    case 227: {
        void* task = ExtTaskNew(0x20);
        ExtCrossRoadCtor(task, ms_iCrossRoadLookTime,
                         ComputeTargetHeading(ped));
        return static_cast<CTask*>(task);
    }
    case 421:
        return MakeScratchHead();
    case 704: {
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), 0, 0, true,
                        false);
        return static_cast<CTask*>(task);
    }
    case 719:
        return MakeCarDriveTimed(ped);
    case 900:
        return MakeGoToPoint(this, ped);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexWander::CreateNextSubTask(CPed* ped) {
    const int32 type = SubTaskType(m_pSubTask);
    switch (type) {
    case 225:
    case 227:
        return MakeGoToPoint(this, ped);
    case 244:
    case 900: {
        if (m_bAllNodesBlocked) {
            m_bAllNodesBlocked = 0;
            return MakeScratchHead();
        }
        UpdateDir(ped);
        UpdatePathNodes(ped, m_iDir, m_LastNode, m_NextNode,
                        m_iDir);
        if (m_LastNode == m_NextNode) {
            // Sequence: stand still, run anim, scratch head,
            // then go to the (unchanged) next node.
            void* sequence = ExtTaskNew(0x70);
            ExtSequenceCtor(sequence);
            void* standStill = ExtTaskNew(0x28);
            ExtStandStillCtor(standStill, 500, false, false, 8.0f);
            ExtSequenceAddTask(sequence, standStill);
            void* runAnim = ExtTaskNew(0x30);
            ExtRunAnimCtorShort(runAnim, At<int32>(ped, 0x630), 4,
                                4.0f, false);
            ExtSequenceAddTask(sequence, runAnim);
            ExtSequenceAddTask(sequence, MakeScratchHead());
            ExtSequenceAddTask(sequence, MakeGoToPoint(this, ped));
            return static_cast<CTask*>(sequence);
        }
        if (!ValidNodes())
            return CreateSubTask(ped, 421);
        if (m_bWanderSensibly &&
            ThePaths.TestForPedTrafficLight(m_LastNode, m_NextNode))
            return CreateSubTask(ped, 225);
        if (m_bWanderSensibly &&
            ThePaths.TestCrossesRoad(m_LastNode, m_NextNode))
            return CreateSubTask(ped, 227);
        return CreateSubTask(ped, 900);
    }
    case 421:
        // Dir advances without setting m_bNewDir (TERAMATI).
        m_iDir = static_cast<uint8>(m_iDir + 1);
        UpdatePathNodes(ped, m_iDir, m_LastNode, m_NextNode,
                        m_iDir);
        if (!ValidNodes())
            return MakeScratchHead();
        return MakeGoToPoint(this, ped);
    case 704:
        if (InVehicle(ped))
            return MakeCarDriveTimed(ped);
        return CreateFirstSubTask(ped);
    case 719:
        return CreateFirstSubTask(ped);
    default:
        return nullptr;
    }
}

void CTaskComplexWander::ComputeTargetPos(
    const CPed* ped, CVector& target,
    const CNodeAddress& node) const {
    target = ThePaths.TakeWidthIntoAccountForWandering(
        node, PedU16(ped));
    target.z += 1.0f;
}

bool CTaskComplexWander::ValidNodes() const {
    return m_NextNode.Region != 0xFFFF &&
           m_LastNode.Region != 0xFFFF &&
           m_LastNode != m_NextNode;
}

float CTaskComplexWander::ComputeTargetHeading(
    const CPed* ped) const {
    const CVector target =
        ThePaths.TakeWidthIntoAccountForWandering(m_NextNode,
                                                  PedU16(ped));
    const CVector& pos = EntityPos(ped);
    return CGeneral::LimitRadianAngle(
        CGeneral::GetRadianAngleBetweenPoints(target.x - pos.x,
                                              target.y - pos.y,
                                              0.0f, 0.0f));
}

CTask* CTaskComplexWander::ControlSubTask(CPed* ped) {
    // GetTaskType is called twice on this path (quirk, TERAMATI).
    if (SubTaskType(m_pSubTask) == 704 ||
        SubTaskType(m_pSubTask) == 719)
        return m_pSubTask;
    if (m_bNewDir && SubTaskType(m_pSubTask) == 900) {
        m_bNewDir = 0;
        m_NextNode.Region = 0xFFFF;
        m_LastNode.Region = 0xFFFF;
        return CreateFirstSubTask(ped);
    }
    if (m_bNewNodes && SubTaskType(m_pSubTask) == 900) {
        m_bNewNodes = 0;
        CVector target;
        ComputeTargetPos(ped, target, m_NextNode);
        CTask* sub = m_pSubTask;
        // Exact compares; the radius written is 0.5, not
        // m_targetRadius (quirk, TERAMATI).
        if (At<CVector>(sub, 0x14).x != target.x ||
            At<CVector>(sub, 0x14).y != target.y ||
            At<CVector>(sub, 0x14).z != target.z ||
            At<float>(sub, 0x20) != 0.5f) {
            At<float>(sub, 0x20) = 0.5f;
            At<uint8>(sub, 0x24) = static_cast<uint8>(
                (At<uint8>(sub, 0x24) & 0xD0) | 0x20);
            At<CVector>(sub, 0x14) = target;
        }
    } else {
        ScanForBlockedNodes(ped);
        ScanForStuff(ped);
    }
    if (SubTaskType(m_pSubTask) == 900) {
        At<int32>(m_pSubTask, 0x10) = m_iMoveState;
        if (m_iMoveState <= 4)
            ExtPedSay(ped, 45, 0, 0.1f, 0, 0, 0);
    }
    if (At<int32>(Intelligence(ped), 0x414) <= stuckCounter)
        return m_pSubTask;
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return m_pSubTask;
    return MakeScratchHead();
}

void CTaskComplexWander::ScanForBlockedNodes(CPed* ped) {
    if (SubTaskType(m_pSubTask) != 900)
        return;
    if (static_cast<int16>(m_NextNode.Region) == -1)
        return;
    if (!ScanForBlockedNode(ped, m_NextNode))
        return;
    m_pSubTask->MakeAbortable(ped, 0, nullptr);
    // The probe runs on locals; members and the updated dir are
    // discarded (TERAMATI).
    CNodeAddress lastNode = m_LastNode;
    CNodeAddress nextNode = m_NextNode;
    uint8 dir = m_iDir;
    UpdatePathNodes(ped, dir, lastNode, nextNode, dir);
    if (ScanForBlockedNode(ped, nextNode) ||
        nextNode == m_LastNode)
        m_bAllNodesBlocked = 1;
}

bool CTaskComplexWander::ScanForBlockedNode(
    CPed* ped, const CNodeAddress& node) const {
    const CVector target =
        ThePaths.TakeWidthIntoAccountForWandering(node,
                                                  PedU16(ped));
    const CVector& pos = EntityPos(ped);
    const float dx = target.x - pos.x;
    const float dy = target.y - pos.y;
    // ms_fBlockedNodeDistance (3) squared, inlined as 9.
    if (dx * dx + dy * dy + 0.0f > 9.0f)
        return false;
    void* closestPed =
        ExtClosestPed(static_cast<uint8*>(Intelligence(ped)) +
                      0x218);
    if (closestPed && BlockedByEntity(target, closestPed))
        return true;
    void* closestVehicle =
        ExtClosestVehicle(static_cast<uint8*>(Intelligence(ped)) +
                          0x180);
    return closestVehicle &&
           BlockedByEntity(target, closestVehicle);
}

bool CTaskComplexWander::ScanForBlockedNode(
    const CVector& target, const CEntity* entity) const {
    return entity && BlockedByEntity(target, entity);
}

void CTaskComplexWander::UpdateDir(const CPed* ped) {
    if (static_cast<int16>(m_NextNode.Region) == -1)
        return;
    const uint8* nodes = reinterpret_cast<const uint8*>(
        ThePaths.pNodes[m_NextNode.Region]);
    if (!nodes)
        return;
    // Link count in the low nibble of the uint16 at node+0x20
    // (name BELUM TERBUKTI); stride 0x28.
    const uint16 links =
        At<uint16>(nodes + m_NextNode.Index * 0x28, 0x20) & 0xF;
    if (links < 3)
        return;
    const int32 frame = frameCounter;
    if (frame == m_lastUpdateDirFrameCount)
        return;
    if (!m_bWanderSensibly)
        return;
    m_lastUpdateDirFrameCount = frame;
    const uint32 seed =
        static_cast<uint32>(frame) * 3 + PedU16(ped);
    const uint32 roll = seed % 100;
    int32 delta;
    if (roll > 90)
        delta = 6;
    else if (roll < 81)
        return;
    else
        delta = 2;
    const uint8 newDir =
        static_cast<uint8>((m_iDir + delta) & 7);
    if (newDir == m_iDir)
        return;
    CNodeAddress lastNode = m_LastNode;
    CNodeAddress nextNode = m_NextNode;
    uint8 dirOut; // uninitialised in the original (quirk)
    UpdatePathNodes(ped, newDir, lastNode, nextNode, dirOut);
    // Accept when |dirOut - m_iDir| mod 8 is 0..3 (the original
    // masks the remainder with 0xFC and compares > 3, TERAMATI).
    int32 diff = static_cast<int32>(dirOut) - m_iDir;
    if (diff < 0)
        diff = -diff;
    if ((diff % 8) > 3)
        return;
    m_iDir = newDir; // m_bNewDir is not set (TERAMATI)
}

void CTaskComplexWander::UpdatePathNodes(const CPed* ped, uint8 dir,
                                         CNodeAddress& lastNode,
                                         CNodeAddress& nextNode,
                                         uint8& dirOut) {
    lastNode = nextNode;
    nextNode.Region = 0xFFFF; // index untouched (quirk)
    ThePaths.FindNextNodeWandering(1, EntityPos(ped), &lastNode,
                                   &nextNode, dir, &dirOut);
}
