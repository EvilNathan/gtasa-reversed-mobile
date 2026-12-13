// Host tests for CPedAttractor (reversed, NOT verified on
// device). Stubs for already-reversed symbols are weak and come
// first so real definitions win when linked; externals not yet
// reversed (task classes, ped attractor pool) get strong test
// doubles in this file only. No libc/std::/global new/delete/
// typeinfo stubs.
#include "../source/game/Peds/PedAttractor.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    *out = CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
extern "C" __attribute__((weak)) CMatrix* stub_MatrixAssign(
    CMatrix* self, const CMatrix& other) asm("_ZN7CMatrixaSERKS_");
extern "C" __attribute__((weak)) CMatrix* stub_MatrixAssign(
    CMatrix* self, const CMatrix& other) {
    std::memcpy(static_cast<void*>(self), &other, sizeof(CMatrix));
    return self;
}
extern "C" __attribute__((weak)) void stub_MatrixSetScale(CMatrix* self,
                                                           float s)
    asm("_ZN7CMatrix8SetScaleEf");
extern "C" __attribute__((weak)) void stub_MatrixSetScale(CMatrix* self,
                                                           float s) {
    std::memset(static_cast<void*>(self), 0, sizeof(CMatrix));
    self->xx = self->yy = self->zz = s;
}
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*)
    asm("_ZN7CMatrixD1Ev");
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*) {}
extern "C" __attribute__((weak)) float stub_RadianAngle(float x1, float y1,
                                                         float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float stub_RadianAngle(float x1, float y1,
                                                         float x2, float y2) {
    return std::atan2(y1 - y2, x1 - x2);
}

static int stub_registerRefCalls = 0;
static int stub_cleanupRefCalls = 0;
static CMatrix* stub_allocMatrix = nullptr;
static int stub_allocateCalls = 0;
static int stub_updateMatrixCalls = 0;

extern "C" __attribute__((weak)) void stub_RegisterReference(
    CEntity*, CEntity**) asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_RegisterReference(CEntity*,
                                                               CEntity**) {
    stub_registerRefCalls++;
}
extern "C" __attribute__((weak)) void stub_CleanUpOldReference(
    CEntity*, CEntity**) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_CleanUpOldReference(CEntity*,
                                                                 CEntity**) {
    stub_cleanupRefCalls++;
}
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CEntity* self)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CEntity* self) {
    stub_allocateCalls++;
    self->m_pMat = stub_allocMatrix;
}
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* self, CMatrix* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* self, CMatrix* matrix) {
    stub_updateMatrixCalls++;
    matrix->tx = self->m_translate.x;
    matrix->ty = self->m_translate.y;
    matrix->tz = self->m_translate.z;
}

// ---- task test doubles ----
enum TaskKind {
    kGoTo,
    kUse,
    kUsePaired,
    kWait,
    kSequence,
    kStandStill,
};
struct TaskRec {
    int32 kind;
    CPedAttractor* attractor;
    int32 slot;      // GoTo/Wait slot, StandStill time
    int32 moveState; // GoTo only
    float heading;   // GoTo only
    float time;      // GoTo only
    CVector pos;     // GoTo only
};
// The allocated task object itself only carries vtable + record
// index, so it fits the smallest real allocation (0x20).
struct FakeTask {
    void** vtbl;
    int32 rec;
};
static TaskRec stub_recs[256];
static int stub_recCount = 0;
static int stub_taskDeletes = 0;
static std::vector<TaskRec*> stub_created;
static std::vector<TaskRec*> stub_sequenceAdds;

static void FakeTaskDelete(FakeTask* task) {
    stub_taskDeletes++;
    std::free(task);
}
static void* g_fakeTaskVTable[2] = {
    nullptr, reinterpret_cast<void*>(&FakeTaskDelete)};

static TaskRec* InitFakeTask(void* self, int32 kind,
                             CPedAttractor* attractor) {
    FakeTask* task = static_cast<FakeTask*>(self);
    task->vtbl = g_fakeTaskVTable;
    task->rec = stub_recCount++;
    TaskRec* rec = &stub_recs[task->rec];
    *rec = TaskRec{};
    rec->kind = kind;
    rec->attractor = attractor;
    stub_created.push_back(rec);
    return rec;
}

extern "C" void* stub_TaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" void* stub_TaskNew(std::size_t size) {
    return std::malloc(size);
}
extern "C" CTask* stub_GoToCtor(void* self, CPedAttractor* attractor,
                                const CVector& pos, float heading,
                                float time, int32 slot, int32 moveState)
    asm("_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii");
extern "C" CTask* stub_GoToCtor(void* self, CPedAttractor* attractor,
                                const CVector& pos, float heading,
                                float time, int32 slot, int32 moveState) {
    TaskRec* task = InitFakeTask(self, kGoTo, attractor);
    task->pos = pos;
    task->heading = heading;
    task->time = time;
    task->slot = slot;
    task->moveState = moveState;
    return reinterpret_cast<CTask*>(self);
}
extern "C" CTask* stub_UseCtor(void* self, CPedAttractor* attractor)
    asm("_ZN24CTaskComplexUseAttractorC1EP13CPedAttractor");
extern "C" CTask* stub_UseCtor(void* self, CPedAttractor* attractor) {
    InitFakeTask(self, kUse, attractor);
    return reinterpret_cast<CTask*>(self);
}
extern "C" CTask* stub_UsePairedCtor(void* self, CPedAttractor* attractor)
    asm("_ZN30CTaskComplexUsePairedAttractorC1EP13CPedAttractor");
extern "C" CTask* stub_UsePairedCtor(void* self,
                                     CPedAttractor* attractor) {
    InitFakeTask(self, kUsePaired, attractor);
    return reinterpret_cast<CTask*>(self);
}
extern "C" CTask* stub_WaitCtor(void* self, CPedAttractor* attractor,
                                int32 slot)
    asm("_ZN27CTaskComplexWaitAtAttractorC1EP13CPedAttractori");
extern "C" CTask* stub_WaitCtor(void* self, CPedAttractor* attractor,
                                int32 slot) {
    TaskRec* task = InitFakeTask(self, kWait, attractor);
    task->slot = slot;
    return reinterpret_cast<CTask*>(self);
}
extern "C" CTask* stub_SequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
extern "C" CTask* stub_SequenceCtor(void* self) {
    InitFakeTask(self, kSequence, nullptr);
    return reinterpret_cast<CTask*>(self);
}
extern "C" void stub_SequenceAddTask(CTask*, CTask* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
extern "C" void stub_SequenceAddTask(CTask*, CTask* task) {
    stub_sequenceAdds.push_back(&stub_recs[reinterpret_cast<FakeTask*>(task)->rec]);
}
extern "C" CTask* stub_StandStillCtor(void* self, int32 time, bool, bool,
                                      float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
extern "C" CTask* stub_StandStillCtor(void* self, int32 time, bool, bool,
                                      float) {
    TaskRec* task = InitFakeTask(self, kStandStill, nullptr);
    task->slot = time;
    return reinterpret_cast<CTask*>(self);
}

// ---- pool test double ----
struct PoolFixture {
    CPedAttractor* objects;
    int8* flags;
    int32 size;
    int32 firstFree;
};
static PoolFixture g_pool;
extern PoolFixture* g_poolPtr asm("_ZN6CPools20ms_pPedAttractorPoolE");
PoolFixture* g_poolPtr = &g_pool;

// ---- fixtures ----
class TestAttractor : public CPedAttractor {
public:
    using CPedAttractor::CPedAttractor;
    int32 type = 0;
    int32 GetType() const override { return type; }
};

static CPed* FakePed(int32 n) {
    return reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x10000 + n * 0x10));
}

static C2dEffect MakeEffect() {
    C2dEffect effect{};
    effect.m_posn = CVector(10.0f, 20.0f, 30.0f);
    effect.m_type = 3;
    effect.attr.q.m_queueDir = CVector(1.0f, 0.0f, 0.0f);
    effect.attr.q.m_useDir = CVector(0.0f, 1.0f, 0.0f);
    effect.attr.q.m_type = 0;
    std::strcpy(effect.attr.q.m_scriptName, "TEST");
    return effect;
}

static void ResetMsTasks() {
    std::free(CPedAttractor::ms_tasks.dataPtr);
    CPedAttractor::ms_tasks = SArray<CTask*>();
    stub_created.clear();
    stub_sequenceAdds.clear();
    stub_recCount = 0;
    stub_taskDeletes = 0;
}

static TaskRec* PairTask(TestAttractor& a, CPed* ped) {
    CTask* task = a.GetTaskForPed(ped);
    return task ? &stub_recs[reinterpret_cast<FakeTask*>(task)->rec]
                : nullptr;
}

int main() {
    std::srand(12345);

    // Ctor without entity: identity scale, dirs/pos from effect.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        TestAttractor a(&effect, nullptr, 7, 5, 2.0f, 30000.0f, 3000.0f,
                        0.2f, 0.15f, 0.1f, 0.1f);
        CHECK(a.m_pEffect == &effect);
        CHECK(a.m_pEntity == nullptr);
        CHECK(a.m_iMoveState == 7);
        CHECK(a.m_iMaxNoOfPeds == 5);
        CHECK_F(a.m_fSpacing, 2.0f);
        CHECK_F(a.m_vPos.x, 10.0f);
        CHECK_F(a.m_vPos.y, 20.0f);
        CHECK_F(a.m_vQueueDir.x, 1.0f);
        CHECK_F(a.m_vUseDir.y, 1.0f);
        CHECK(std::strcmp(a.m_scriptName, "TEST") == 0);
        CHECK(a.ComputeFreeSlot() == 0);
        CHECK(a.GetNoOfRegisteredPeds() == 0);
        CHECK(a.GetHeadOfQueue() == nullptr);
        CHECK(a.GetTailOfQueue() == nullptr);
        CHECK(a.GetQueueSlot(FakePed(1)) == -1);
        CHECK(!a.IsRegisteredWithPed(FakePed(1)));

        // ComputeAttractTime / Pos / Heading.
        float time = 0.0f;
        a.ComputeAttractTime(3, false, time);
        CHECK_F(time, 30000.0f);
        a.ComputeAttractTime(3, true, time);
        CHECK_F(time, 3000.0f);
        CVector pos(-1.0f, -1.0f, -1.0f);
        a.ComputeAttractPos(0, pos);
        CHECK_F(pos.x, 10.0f);
        CHECK_F(pos.y, 20.0f);
        CHECK_F(pos.z, 30.0f);
        a.ComputeAttractPos(2, pos); // 10 - 1*2*2 + jitter(0.1)
        CHECK(std::fabs(pos.x - 6.0f) <= 0.1f);
        CHECK(std::fabs(pos.y - 20.0f) <= 0.1f);
        CHECK_F(pos.z, 30.0f);
        float heading = 0.0f;
        a.ComputeAttractHeading(0, heading); // useDir +Y
        CHECK_F(heading, 1.5707963f);
        a.ComputeAttractHeading(1, heading); // queueDir +X + jitter
        CHECK(std::fabs(heading) <= 0.1f);
        CHECK(std::fabs(a.ComputeDeltaPos()) <= 0.1f);
        CHECK(std::fabs(a.ComputeDeltaHeading()) <= 0.1f);
    }

    // Ctor with entity lacking a matrix: AllocateMatrix +
    // UpdateMatrix, reference registered and cleaned up.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        alignas(16) char entityBuf[0x60] = {};
        CEntity* entity = reinterpret_cast<CEntity*>(entityBuf);
        entity->m_transform.m_translate = CVector(1.0f, 2.0f, 3.0f);
        CMatrix matrix;
        matrix.xx = matrix.yy = matrix.zz = 1.0f;
        stub_allocMatrix = &matrix;
        stub_registerRefCalls = stub_cleanupRefCalls = 0;
        stub_allocateCalls = stub_updateMatrixCalls = 0;
        {
            TestAttractor a(&effect, entity, 4, 1, 1.0f, 30000.0f,
                            3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
            CHECK(stub_registerRefCalls == 1);
            CHECK(stub_allocateCalls == 1);
            CHECK(stub_updateMatrixCalls == 1);
            CHECK_F(a.m_vPos.x, 11.0f);
            CHECK_F(a.m_vPos.y, 22.0f);
            CHECK_F(a.m_vPos.z, 33.0f);
        }
        CHECK(stub_cleanupRefCalls == 1);
    }

    // Register / duplicate-removes / capacity / task tracking.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        TestAttractor a(&effect, nullptr, 7, 2, 1.0f, 30000.0f, 3000.0f,
                        0.2f, 0.1f, 0.1f, 0.1f);
        CPed* p1 = FakePed(1);
        CPed* p2 = FakePed(2);
        CPed* p3 = FakePed(3);
        CHECK(a.RegisterPed(p1));
        CHECK(a.m_attractPeds.numEntries == 1);
        CHECK(a.IsRegisteredWithPed(p1));
        CHECK(stub_created.size() == 1);
        CHECK(stub_created[0]->kind == kGoTo);
        CHECK(stub_created[0]->slot == 0);
        CHECK(stub_created[0]->moveState == 7);
        CHECK_F(stub_created[0]->time, 30000.0f);
        CHECK(CPedAttractor::ms_tasks.numEntries == 1);

        // Duplicate registration removes the ped and fails.
        CHECK(!a.RegisterPed(p1));
        CHECK(a.m_attractPeds.numEntries == 0);
        CHECK(!a.IsRegisteredWithPed(p1));

        CHECK(a.RegisterPed(p1));
        CHECK(a.RegisterPed(p2));
        CHECK(!a.RegisterPed(p3)); // capacity 2
        CHECK(a.GetNoOfRegisteredPeds() == 2);

        // GetTaskForPed untracks once and marks used.
        const uint32 tracked = CPedAttractor::ms_tasks.numEntries;
        CTask* t1raw = a.GetTaskForPed(p1);
        TaskRec* t1 = PairTask(a, p1);
        CHECK(t1 != nullptr);
        CHECK(CPedAttractor::ms_tasks.numEntries == tracked - 1);
        CHECK(PairTask(a, p1) == t1);
        CHECK(CPedAttractor::ms_tasks.numEntries == tracked - 1);
        CHECK(a.GetTaskForPed(p3) == nullptr);

        // SetTaskForPed on a used pair drops without deleting;
        // on an unused pair it untracks and deletes.
        void* replacementMem = std::malloc(0x40);
        InitFakeTask(replacementMem, kGoTo, &a);
        CTask* replacement = static_cast<CTask*>(replacementMem);
        const int deletesBefore = stub_taskDeletes;
        a.SetTaskForPed(p1, replacement);
        CHECK(stub_taskDeletes == deletesBefore);
        std::free(t1raw); // dropped by the quirk; free by hand
        void* replacement2Mem = std::malloc(0x40);
        InitFakeTask(replacement2Mem, kGoTo, &a);
        CTask* replacement2 = static_cast<CTask*>(replacement2Mem);
        a.SetTaskForPed(p1, replacement2); // replacement unused
        CHECK(stub_taskDeletes == deletesBefore + 1);
        CHECK(PairTask(a, p1) ==
              &stub_recs[reinterpret_cast<FakeTask*>(replacement2)->rec]);
    }

    // BroadcastArrival: head gets Use, others Wait; walking peds
    // are re-tasked; type 7 head gets Paired.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        TestAttractor a(&effect, nullptr, 4, 5, 1.0f, 30000.0f, 3000.0f,
                        0.2f, 0.1f, 0.1f, 0.1f);
        CPed* p1 = FakePed(1);
        CPed* p2 = FakePed(2);
        CPed* p3 = FakePed(3);
        a.RegisterPed(p1);
        a.RegisterPed(p2);
        a.RegisterPed(p3);
        stub_created.clear();
        CHECK(a.BroadcastArrival(p1));
        CHECK(a.m_arrivedPeds.numEntries == 1);
        CHECK(a.m_attractPeds.numEntries == 2);
        CHECK(a.GetHeadOfQueue() == p1);
        CHECK(a.GetTailOfQueue() == p1);
        CHECK(a.IsAtHeadOfQueue(p1));
        CHECK(a.ComputeFreeSlot() == 1);
        // Two shuffle GoTo (slot 1, moveState 4) + one Use.
        CHECK(stub_created.size() == 3);
        CHECK(stub_created[0]->kind == kGoTo);
        CHECK(stub_created[0]->slot == 1);
        CHECK(stub_created[0]->moveState == 4);
        CHECK(stub_created[2]->kind == kUse);
        CHECK(PairTask(a, p1)->kind == kUse);

        stub_created.clear();
        CHECK(a.BroadcastArrival(p2));
        CHECK(a.GetQueueSlot(p2) == 1);
        CHECK(PairTask(a, p2)->kind == kWait);
        CHECK(PairTask(a, p2)->slot == 1);

        // Re-arrival does not duplicate the queue entry.
        CHECK(a.BroadcastArrival(p2));
        CHECK(a.m_arrivedPeds.numEntries == 2);

        a.type = 7;
        TestAttractor b(&effect, nullptr, 4, 5, 1.0f, 30000.0f, 3000.0f,
                        0.2f, 0.1f, 0.1f, 0.1f);
        b.type = 7;
        b.RegisterPed(p1);
        CHECK(b.BroadcastArrival(p1));
        CHECK(PairTask(b, p1)->kind == kUsePaired);
    }

    // BroadcastDeparture: sequence shuffle with stand-still
    // delays, walking re-task, unknown ped fails.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        TestAttractor a(&effect, nullptr, 4, 5, 1.0f, 30000.0f, 3000.0f,
                        0.2f, 0.1f, 0.1f, 0.1f);
        CPed* p1 = FakePed(1);
        CPed* p2 = FakePed(2);
        CPed* p3 = FakePed(3);
        CPed* p4 = FakePed(4);
        a.RegisterPed(p1);
        a.RegisterPed(p2);
        a.RegisterPed(p3);
        a.RegisterPed(p4);
        a.BroadcastArrival(p1);
        a.BroadcastArrival(p2);
        a.BroadcastArrival(p3);
        // p4 still walking.
        stub_created.clear();
        stub_sequenceAdds.clear();
        CHECK(!a.BroadcastDeparture(FakePed(9)));
        CHECK(a.BroadcastDeparture(p1));
        CHECK(a.m_arrivedPeds.numEntries == 2);
        CHECK(a.GetHeadOfQueue() == p2);
        CHECK(a.GetQueueSlot(p3) == 1);
        // p2 sequence (stand 2000 + goto slot 0), p3 sequence
        // (stand 4000 + goto slot 1), p4 goto slot 2.
        CHECK(stub_sequenceAdds.size() == 4);
        CHECK(stub_sequenceAdds[0]->kind == kStandStill);
        CHECK(stub_sequenceAdds[0]->slot == 2000);
        CHECK(stub_sequenceAdds[1]->kind == kGoTo);
        CHECK(stub_sequenceAdds[1]->slot == 0);
        CHECK_F(stub_sequenceAdds[1]->time, 3000.0f);
        CHECK(stub_sequenceAdds[2]->slot == 4000);
        CHECK(stub_sequenceAdds[3]->slot == 1);
        CHECK(PairTask(a, p2)->kind == kSequence);
        CHECK(PairTask(a, p4)->kind == kGoTo);
        CHECK(PairTask(a, p4)->slot == 2);
        CHECK(a.GetTaskForPed(p1) == nullptr); // pair dropped
    }

    // DeRegisterPed + AbortPedTasks.
    {
        ResetMsTasks();
        C2dEffect effect = MakeEffect();
        TestAttractor a(&effect, nullptr, 4, 5, 1.0f, 30000.0f, 3000.0f,
                        0.2f, 0.1f, 0.1f, 0.1f);
        CPed* p1 = FakePed(1);
        CPed* p2 = FakePed(2);
        a.RegisterPed(p1);
        a.RegisterPed(p2);
        CHECK(a.DeRegisterPed(p1)); // walking: direct removal
        CHECK(a.m_attractPeds.numEntries == 1);
        CHECK(a.GetTaskForPed(p1) == nullptr);
        a.BroadcastArrival(p2);
        CHECK(a.DeRegisterPed(p2)); // queued: via departure
        CHECK(a.m_arrivedPeds.numEntries == 0);
        CHECK(!a.DeRegisterPed(p2));

        a.RegisterPed(p1);
        a.RegisterPed(p2);
        const int deletesBefore = stub_taskDeletes;
        a.AbortPedTasks();
        CHECK(stub_taskDeletes == deletesBefore + 2);
        for (uint32 i = 0; i < a.m_pedTaskPairs.numEntries; i++) {
            CHECK(a.m_pedTaskPairs.dataPtr[i].m_pPed == nullptr);
            CHECK(a.m_pedTaskPairs.dataPtr[i].m_pTask == nullptr);
            CHECK(a.m_pedTaskPairs.dataPtr[i].m_iSlot == -1);
        }
    }

    // Pool operator new/delete: scan, wrap, full, generation.
    {
        alignas(16) static char objects[3 * 0xEC];
        int8 flags[3] = {-128, -128, -128}; // all free
        g_pool.objects = reinterpret_cast<CPedAttractor*>(objects);
        g_pool.flags = flags;
        g_pool.size = 3;
        g_pool.firstFree = 0;
        void* s1 = CPedAttractor::operator new(0xD0);
        CHECK(s1 == objects + 1 * 0xEC); // scan starts past firstFree
        CHECK(flags[1] == 1);            // generation bumped
        void* s2 = CPedAttractor::operator new(0xD0);
        CHECK(s2 == objects + 2 * 0xEC);
        void* s3 = CPedAttractor::operator new(0xD0);
        CHECK(s3 == objects + 0 * 0xEC); // wrapped
        CHECK(CPedAttractor::operator new(0xD0) == nullptr); // full
        CPedAttractor::operator delete(s2);
        CHECK(flags[2] < 0);
        CHECK(g_pool.firstFree == 0); // full scan resets it (quirk)
        void* s4 = CPedAttractor::operator new(0xD0);
        CHECK(s4 == s2);
        CHECK(flags[2] == 2); // generation kept across reuse
    }

    if (failures == 0) {
        std::printf("all ped attractor tests passed\n");
        return 0;
    }
    std::printf("%d failures\n", failures);
    return 1;
}
