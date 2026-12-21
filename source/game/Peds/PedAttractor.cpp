#include "PedAttractor.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Core/General.h" // CGeneral (reversed)
#include "../Maths/Maths.h"  // Multiply3x3 (reversed)

// CPedAttractor bodies; see PedAttractor.h. External dependencies
// not yet reversed are declared with their original mangled names
// (TERAMATI via PLT/GOT) for dedupe when their classes land.

SArray<CTask*> CPedAttractor::ms_tasks;

// CTask pool allocation (PLT 0x22C460).
void* TaskOperatorNew(std::size_t size) asm("_ZN5CTasknwEm");
// CTaskComplexGoToAttractor ctor (PLT 0x22B4B0), size 0x40.
CTask* TaskGoToAttractorCtor(void* self, CPedAttractor* attractor,
                             const CVector& pos, float heading,
                             float time, int32 slot, int32 moveState)
    asm("_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii");
// CTaskComplexUseAttractor ctor (PLT 0x22FF10), size 0x20.
CTask* TaskUseAttractorCtor(void* self, CPedAttractor* attractor)
    asm("_ZN24CTaskComplexUseAttractorC1EP13CPedAttractor");
// CTaskComplexUsePairedAttractor ctor (PLT 0x22CC70), size 0x40.
CTask* TaskUsePairedAttractorCtor(void* self, CPedAttractor* attractor)
    asm("_ZN30CTaskComplexUsePairedAttractorC1EP13CPedAttractor");
// CTaskComplexWaitAtAttractor ctor (PLT 0x21B980), size 0x28.
CTask* TaskWaitAtAttractorCtor(void* self, CPedAttractor* attractor,
                               int32 slot)
    asm("_ZN27CTaskComplexWaitAtAttractorC1EP13CPedAttractori");
// CTaskComplexSequence ctor (PLT 0x22ED90), size 0x70, and
// AddTask (PLT 0x219F60).
CTask* TaskSequenceCtor(void* self) asm("_ZN20CTaskComplexSequenceC1Ev");
void TaskSequenceAddTask(CTask* sequence, CTask* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
// CTaskSimpleStandStill ctor (PLT 0x222130), size 0x28.
CTask* TaskStandStillCtor(void* self, int32 time, bool a, bool b,
                          float c)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");

// CPools::ms_pPedAttractorPool (GOT, .bss 0xBC3C20). Pool layout
// TERAMATI from operator new/delete: objects +0x00, flags +0x08
// (sign bit = free, low 7 bits = generation), size +0x10,
// firstFree +0x14, slot size 0xEC. Member names BELUM TERBUKTI.
struct PedAttractorPool {
    CPedAttractor* objects;
    int8* flags;
    int32 size;
    int32 firstFree;
};
extern PedAttractorPool* g_pedAttractorPool
    asm("_ZN6CPools20ms_pPedAttractorPoolE");

namespace {

// SArray remove-first, inlined throughout the original
// (TERAMATI): memmove shift + numEntries--, no element cleanup.
template <typename T>
bool RemoveFirst(SArray<T>& array, const T& value) {
    for (uint32 i = 0; i < array.numEntries; i++) {
        if (array.dataPtr[i] == value) {
            std::memmove(&array.dataPtr[i], &array.dataPtr[i + 1],
                         static_cast<std::size_t>(array.numEntries - 1 - i) *
                             sizeof(T));
            array.numEntries--;
            return true;
        }
    }
    return false;
}

// Task destruction goes through vtable slot 1 (deleting dtor),
// TERAMATI at every call site.
void DeleteTask(CTask* task) {
    void** vtable = *reinterpret_cast<void***>(task);
    reinterpret_cast<void (*)(CTask*)>(vtable[1])(task);
}

// 2*delta * rand() * 2^-31 - delta (constant at 0x70C0E0,
// TERAMATI fnmsub at 0x5A0080: FNMSUB Sd,Sn,Sm,Sa = Sn*Sm-Sa),
// i.e. uniform in [-delta, delta). Wave-2 A/B: sign was flipped.
float ComputeDelta(float delta) {
    float u = static_cast<float>(std::rand()) *
              4.656612873077393e-10f;
    return std::fma(delta + delta, u, -delta);
}

CTask* MakeGoToTask(CPedAttractor* attractor, const CVector& pos,
                    float heading, float time, int32 slot,
                    int32 moveState) {
    return TaskGoToAttractorCtor(TaskOperatorNew(0x40), attractor, pos,
                                 heading, time, slot, moveState);
}

} // namespace

// 0x59F878: registers a reference on the entity, then derives
// m_vPos/m_vQueueDir/m_vUseDir from the entity matrix (identity
// scale when there is no entity). The effect is dereferenced
// unchecked. m_scriptName is filled with sprintf(dst, src) --
// the name itself is the format string (quirk kept).
CPedAttractor::CPedAttractor(C2dEffect* effect, CEntity* entity,
                             int32 moveState, int32 maxNoOfPeds,
                             float spacing, float achieveQueueTime,
                             float achieveQueueShuffleTime,
                             float arriveRange, float headingRange,
                             float deltaPos, float deltaHeading)
    : m_pEffect(effect),
      m_pEntity(entity),
      m_iMaxNoOfPeds(maxNoOfPeds),
      m_fSpacing(spacing),
      m_fAchieveQueueTime(achieveQueueTime),
      m_fAchieveQueueShuffleTime(achieveQueueShuffleTime),
      m_fArriveRange(arriveRange),
      m_fHeadingRange(headingRange),
      m_fDeltaPos(deltaPos),
      m_fDeltaHeading(deltaHeading),
      m_iMoveState(moveState) {
    if (m_pEntity) {
        m_pEntity->RegisterReference(&m_pEntity);
    }
    CMatrix matrix;
    if (m_pEntity) {
        if (!m_pEntity->m_pMat) {
            m_pEntity->AllocateMatrix();
            m_pEntity->m_transform.UpdateMatrix(m_pEntity->m_pMat);
        }
        matrix = *m_pEntity->m_pMat;
    } else {
        matrix.SetScale(1.0f);
    }
    m_vPos.FromMultiply(matrix, effect->m_posn);
    m_vQueueDir = Multiply3x3(matrix, effect->attr.q.m_queueDir);
    m_vUseDir = Multiply3x3(matrix, effect->attr.q.m_useDir);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#pragma GCC diagnostic ignored "-Wformat-security"
    std::sprintf(m_scriptName, effect->attr.q.m_scriptName);
#pragma GCC diagnostic pop
}

// 0x5A5020: drops the entity reference and frees the three
// arrays. Tasks in the pairs are NOT destroyed (quirk kept).
CPedAttractor::~CPedAttractor() {
    if (m_pEntity) {
        m_pEntity->CleanUpOldReference(&m_pEntity);
    }
    std::free(m_pedTaskPairs.dataPtr);
    m_pedTaskPairs.dataPtr = nullptr;
    m_pedTaskPairs.numEntries = 0;
    m_pedTaskPairs.numAlloced = 0;
    std::free(m_arrivedPeds.dataPtr);
    m_arrivedPeds.dataPtr = nullptr;
    m_arrivedPeds.numEntries = 0;
    m_arrivedPeds.numAlloced = 0;
    std::free(m_attractPeds.dataPtr);
    m_attractPeds.dataPtr = nullptr;
    m_attractPeds.numEntries = 0;
    m_attractPeds.numAlloced = 0;
}

// 0x59FA64: the slot a newly arriving ped will take.
int32 CPedAttractor::ComputeFreeSlot() const {
    return static_cast<int32>(m_arrivedPeds.numEntries);
}

// 0x59FA6C
int32 CPedAttractor::GetNoOfRegisteredPeds() const {
    return static_cast<int32>(m_attractPeds.numEntries +
                              m_arrivedPeds.numEntries);
}

// 0x59FA7C: first use of the task also untracks it from
// ms_tasks and marks the pair used (const method, mutates).
CTask* CPedAttractor::GetTaskForPed(CPed* ped) const {
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        CPedTaskPair& pair =
            const_cast<CPedTaskPair&>(m_pedTaskPairs.dataPtr[i]);
        if (pair.m_pPed != ped) {
            continue;
        }
        CTask* task = pair.m_pTask;
        if (!pair.m_bUsedTask) {
            RemoveFirst(ms_tasks, task);
            pair.m_bUsedTask = true;
        }
        return task;
    }
    return nullptr;
}

// 0x59FB4C: a replaced task is untracked and destroyed only if
// it was never used; a used one is simply dropped (quirk kept).
// The new task is always tracked in ms_tasks, even if null.
// New pairs start with slot -1 / matchID 0 (TERAMATI disasm
// 0x59FC18: mov w9,-1; str x9,[pair+0x10] stores the packed
// qword 0x00000000FFFFFFFF; batch47 A/B BroadcastDeparture/
// manager BroadcastArrival/RegisterPed failed aux pair+0x14
// orig=00 rev=ff with matchID -1 here); the original also
// copies 7 uninitialised stack bytes into the pair padding,
// which is not reproduced (BELUM TERBUKTI what they held).
void CPedAttractor::SetTaskForPed(CPed* ped, CTask* task) {
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        CPedTaskPair& pair = m_pedTaskPairs.dataPtr[i];
        if (pair.m_pPed != ped) {
            continue;
        }
        if (!pair.m_bUsedTask && pair.m_pTask) {
            RemoveFirst(ms_tasks, pair.m_pTask);
            DeleteTask(pair.m_pTask);
        }
        pair.m_pTask = task;
        pair.m_bUsedTask = false;
        ms_tasks.Add(task);
        return;
    }
    CPedTaskPair pair;
    pair.m_pPed = ped;
    pair.m_pTask = task;
    pair.m_iSlot = -1;
    pair.m_matchID = 0;
    pair.m_bUsedTask = false;
    m_pedTaskPairs.Add(pair);
    ms_tasks.Add(task);
}

// 0x59FD74
bool CPedAttractor::IsRegisteredWithPed(const CPed* ped) const {
    for (uint32 i = 0; i < m_attractPeds.numEntries; i++) {
        if (m_attractPeds.dataPtr[i] == ped) {
            return true;
        }
    }
    for (uint32 i = 0; i < m_arrivedPeds.numEntries; i++) {
        if (m_arrivedPeds.dataPtr[i] == ped) {
            return true;
        }
    }
    return false;
}

// 0x59FDE4: registering a ped that is already walking here
// removes it and fails (quirk kept). The GoTo slot is the
// current arrived count; move state is m_iMoveState here, but
// hardcoded 4 in the broadcasts (TERAMATI).
bool CPedAttractor::RegisterPed(CPed* ped) {
    if (RemoveFirst(m_attractPeds, ped)) {
        return false;
    }
    if (GetNoOfRegisteredPeds() >= m_iMaxNoOfPeds) {
        return false;
    }
    m_attractPeds.Add(ped);
    const int32 slot = static_cast<int32>(m_arrivedPeds.numEntries);
    CVector pos;
    float heading;
    ComputeAttractPos(slot, pos);
    ComputeAttractHeading(slot, heading);
    SetTaskForPed(ped, MakeGoToTask(this, pos, heading,
                                    m_fAchieveQueueTime, slot,
                                    m_iMoveState));
    return true;
}

// 0x59FF80
void CPedAttractor::ComputeAttractTime(int32 /*slot*/, bool shuffle,
                                       float& time) const {
    time = shuffle ? m_fAchieveQueueShuffleTime : m_fAchieveQueueTime;
}

// 0x59FF9C: queue slots step back along m_vQueueDir by
// m_fSpacing; slots past the head get a random x/y jitter. With
// no effect the output is left untouched (quirk kept).
void CPedAttractor::ComputeAttractPos(int32 slot, CVector& pos) const {
    if (!m_pEffect) {
        return;
    }
    pos.x = m_vPos.x - m_vQueueDir.x * static_cast<float>(slot) * m_fSpacing;
    pos.y = m_vPos.y - m_vQueueDir.y * static_cast<float>(slot) * m_fSpacing;
    pos.z = m_vPos.z - m_vQueueDir.z * static_cast<float>(slot) * m_fSpacing;
    if (slot != 0) {
        pos.x += ComputeDelta(m_fDeltaPos);
        pos.y += ComputeDelta(m_fDeltaPos);
    }
}

// 0x5A0054
float CPedAttractor::ComputeDeltaPos() const {
    return ComputeDelta(m_fDeltaPos);
}

// 0x5A008C: head faces m_vUseDir, queued slots face
// m_vQueueDir with a random heading jitter. With no effect the
// output is left untouched (quirk kept).
void CPedAttractor::ComputeAttractHeading(int32 slot,
                                          float& heading) const {
    if (!m_pEffect) {
        return;
    }
    if (slot == 0) {
        heading = CGeneral::GetRadianAngleBetweenPoints(
            m_vUseDir.x, m_vUseDir.y, 0.0f, 0.0f);
        return;
    }
    heading = CGeneral::GetRadianAngleBetweenPoints(
                  m_vQueueDir.x, m_vQueueDir.y, 0.0f, 0.0f) +
              ComputeDelta(m_fDeltaHeading);
}

// 0x5A0114
float CPedAttractor::ComputeDeltaHeading() const {
    return ComputeDelta(m_fDeltaHeading);
}

// 0x5A014C: moves the ped to the arrived queue (a ped already
// there is not added twice, but the rest still runs), re-tasks
// every walking ped to the new free slot, then gives the ped a
// Use task at the head (Paired for type 7) or a Wait task.
// Always returns true.
bool CPedAttractor::BroadcastArrival(CPed* ped) {
    bool alreadyArrived = false;
    for (uint32 i = 0; i < m_arrivedPeds.numEntries; i++) {
        if (m_arrivedPeds.dataPtr[i] == ped) {
            alreadyArrived = true;
            break;
        }
    }
    if (!alreadyArrived) {
        m_arrivedPeds.Add(ped);
        RemoveFirst(m_attractPeds, ped);
        for (uint32 i = 0; i < m_attractPeds.numEntries; i++) {
            const int32 slot =
                static_cast<int32>(m_arrivedPeds.numEntries);
            CVector pos;
            float heading;
            ComputeAttractPos(slot, pos);
            ComputeAttractHeading(slot, heading);
            SetTaskForPed(m_attractPeds.dataPtr[i],
                          MakeGoToTask(this, pos, heading,
                                       m_fAchieveQueueTime, slot, 4));
        }
    }
    CTask* task;
    if (IsAtHeadOfQueue(ped)) {
        task = GetType() == 7
                   ? TaskUsePairedAttractorCtor(TaskOperatorNew(0x40),
                                                this)
                   : TaskUseAttractorCtor(TaskOperatorNew(0x20), this);
    } else {
        task = TaskWaitAtAttractorCtor(TaskOperatorNew(0x28), this,
                                       GetQueueSlot(ped));
    }
    SetTaskForPed(ped, task);
    return true;
}

// 0x5A03EC
int32 CPedAttractor::GetQueueSlot(const CPed* ped) const {
    for (uint32 i = 0; i < m_arrivedPeds.numEntries; i++) {
        if (m_arrivedPeds.dataPtr[i] == ped) {
            return static_cast<int32>(i);
        }
    }
    return -1;
}

// 0x5A0430: no empty-queue check; dereferences dataPtr[0]
// unconditionally (quirk kept).
bool CPedAttractor::IsAtHeadOfQueue(CPed* ped) const {
    return m_arrivedPeds.dataPtr[0] == ped;
}

// 0x5A0444
CPed* CPedAttractor::GetHeadOfQueue() const {
    return m_arrivedPeds.numEntries ? m_arrivedPeds.dataPtr[0] : nullptr;
}

// 0x5A0460
CPed* CPedAttractor::GetTailOfQueue() const {
    return m_arrivedPeds.numEntries
               ? m_arrivedPeds.dataPtr[m_arrivedPeds.numEntries - 1]
               : nullptr;
}

// 0x5A0480: everyone behind the departing ped shuffles one slot
// forward after a stand-still delay of 2000ms per slot from the
// head; walking peds are re-tasked to the new free slot. The
// departing ped's task pair is dropped without destroying the
// task (quirk kept). Returns false if the ped is not queued.
bool CPedAttractor::BroadcastDeparture(CPed* ped) {
    const int32 slot = GetQueueSlot(ped);
    if (slot < 0) {
        return false;
    }
    int32 waitTime = 2000 * (slot + 1);
    for (int32 i = slot;
         i + 1 < static_cast<int32>(m_arrivedPeds.numEntries); i++) {
        CPed* next = m_arrivedPeds.dataPtr[i + 1];
        CVector pos;
        float heading;
        ComputeAttractPos(i, pos);
        ComputeAttractHeading(i, heading);
        CTask* sequence = TaskSequenceCtor(TaskOperatorNew(0x70));
        TaskSequenceAddTask(
            sequence,
            TaskStandStillCtor(TaskOperatorNew(0x28), waitTime, false,
                               false, 8.0f));
        TaskSequenceAddTask(
            sequence,
            MakeGoToTask(this, pos, heading,
                         m_fAchieveQueueShuffleTime, i, 4));
        SetTaskForPed(next, sequence);
        waitTime += 2000;
    }
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        if (m_pedTaskPairs.dataPtr[i].m_pPed == ped) {
            std::memmove(&m_pedTaskPairs.dataPtr[i],
                         &m_pedTaskPairs.dataPtr[i + 1],
                         static_cast<std::size_t>(
                             m_pedTaskPairs.numEntries - 1 - i) *
                             sizeof(CPedTaskPair));
            m_pedTaskPairs.numEntries--;
            break;
        }
    }
    RemoveFirst(m_arrivedPeds, ped);
    const uint32 attractCount = m_attractPeds.numEntries;
    for (uint32 i = 0; i < attractCount; i++) {
        const int32 freeSlot =
            static_cast<int32>(m_arrivedPeds.numEntries);
        CVector pos;
        float heading;
        ComputeAttractPos(freeSlot, pos);
        ComputeAttractHeading(freeSlot, heading);
        SetTaskForPed(m_attractPeds.dataPtr[i],
                      MakeGoToTask(this, pos, heading,
                                   m_fAchieveQueueTime, freeSlot, 4));
    }
    return true;
}

// 0x5A0728: drops the task pair (task not destroyed, quirk),
// then removes a walking ped directly or broadcasts the
// departure of a queued one.
bool CPedAttractor::DeRegisterPed(CPed* ped) {
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        if (m_pedTaskPairs.dataPtr[i].m_pPed == ped) {
            std::memmove(&m_pedTaskPairs.dataPtr[i],
                         &m_pedTaskPairs.dataPtr[i + 1],
                         static_cast<std::size_t>(
                             m_pedTaskPairs.numEntries - 1 - i) *
                             sizeof(CPedTaskPair));
            m_pedTaskPairs.numEntries--;
            break;
        }
    }
    if (RemoveFirst(m_attractPeds, ped)) {
        return true;
    }
    return BroadcastDeparture(ped);
}

// 0x5A0810: Flush inlined for every pair; matchID and
// m_bUsedTask are left untouched (TERAMATI).
void CPedAttractor::AbortPedTasks() {
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        CPedTaskPair& pair = m_pedTaskPairs.dataPtr[i];
        CTask* task = pair.m_pTask;
        pair.m_pPed = nullptr;
        if (task) {
            DeleteTask(task);
        }
        pair.m_pTask = nullptr;
        pair.m_iSlot = -1;
    }
}

// 0x5A0884: pool scan from firstFree, wrapping once; the size
// argument is ignored. A full pool returns nullptr.
void* CPedAttractor::operator new(std::size_t /*size*/) noexcept {
    PedAttractorPool* pool = g_pedAttractorPool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->firstFree + 1;
        if (index == pool->size) {
            pool->firstFree = 0;
            if (wrapped) {
                return nullptr;
            }
            index = 0;
            wrapped = true;
        } else {
            pool->firstFree = index;
        }
        if (pool->flags[index] < 0) {
            pool->flags[index] &= 0x7F;
            int8& flag = pool->flags[pool->firstFree];
            flag = static_cast<int8>((flag & 0x80) |
                                     ((flag + 1) & 0x7F));
            return reinterpret_cast<char*>(pool->objects) +
                   pool->firstFree * 0xEC;
        }
    }
}

// 0x5A0908: marks the slot free and pulls firstFree back to it.
// The pointer is not checked (quirk kept).
void CPedAttractor::operator delete(void* ptr) {
    PedAttractorPool* pool = g_pedAttractorPool;
    const int32 index = static_cast<int32>(
        (reinterpret_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->objects)) /
        0xEC);
    pool->flags[index] =
        static_cast<int8>(pool->flags[index] | 0x80);
    if (pool->firstFree > index) {
        pool->firstFree = index;
    }
}
