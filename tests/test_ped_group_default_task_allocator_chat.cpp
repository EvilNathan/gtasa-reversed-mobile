// Host tests for CPedGroupDefaultTaskAllocatorChat
// (reversed, NOT verified on device). Every external the
// body calls is already reversed (CTask::operator
// new/delete, CTaskComplexSequence ctor/dtor/AddTask/Clone,
// CTaskComplexGoToPointAndStandStill /
// CTaskSimpleAchieveHeading / CTaskSimpleStandStill /
// CTaskSimpleRunTimedAnim ctors and the four ms_f* statics),
// so all stubs are weak (attribute in front of the
// out-of-line definition) and only record/allocate. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs:
// rand/srand are the real libc ones, seeded to pin the
// speaker/duration formula, and the build uses -fno-rtti
// plus -Wl,--unresolved-symbols=ignore-all so the
// CTaskSimpleChat vtable reference (provided by its own TU
// at integration) resolves to null here; no vptr is
// asserted. The Sequence ctor stub installs a local
// dispatch table because the host compiler destroys the
// stack array through vtable slot 0 (the locked build
// calls D1 directly); that table is stub plumbing, not a
// vtable-symbol stub.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Peds/PedGroupDefaultTaskAllocatorChat.h"
#include "game/Task/TaskComplexGoToPointAndStandStill.h"
#include "game/Task/TaskComplexSequence.h"
#include "game/Task/TaskSimpleAchieveHeading.h"
#include "game/Task/TaskSimpleChat.h"
#include "game/Task/TaskSimpleStandStill.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

struct TaskInfo {
    void* ptr = nullptr;
    char kind = 0; // g goto, h heading, s stand, c chat
    int32 duration = 0;
    int32 moveState = 0;
    CVector pos;
    float f0 = 0, f1 = 0;
    bool b0 = false, b1 = false;
    int32 i0 = 0, i1 = 0;
    char name[16] = {};
};
TaskInfo g_tasks[256];
int g_taskCount = 0;
TaskInfo& NewInfo(void* p, char kind) {
    TaskInfo& t = g_tasks[g_taskCount++];
    t = TaskInfo{};
    t.ptr = p;
    t.kind = kind;
    return t;
}
const TaskInfo* FindInfo(const void* p) {
    for (int i = 0; i < g_taskCount; i++)
        if (g_tasks[i].ptr == p)
            return &g_tasks[i];
    return nullptr;
}

void* g_seqCtor[64];
int g_seqCtorCount = 0;
void* g_seqDtor[64];
int g_seqDtorCount = 0;
int g_addAttempts = 0;
int g_addDeleted = 0;
int g_newCalls = 0;
std::size_t g_newSizes[256] = {};

struct CloneSnap {
    void* seq = nullptr;
    int32 repeatMode = -1;
    int taskCount = 0;
    TaskInfo tasks[8];
    void* result = nullptr;
};
CloneSnap g_clones[16];
int g_cloneCount = 0;

int SeqIndex(const void* seq) {
    // Construction order is array order 0..7; the most
    // recent batch of 8 is the live one.
    for (int i = g_seqCtorCount - 1; i >= 0; i--)
        if (g_seqCtor[i] == seq)
            return i % 8;
    return -1;
}
void ResetCounts() {
    g_taskCount = 0;
    g_seqCtorCount = 0;
    g_seqDtorCount = 0;
    g_addAttempts = 0;
    g_addDeleted = 0;
    g_newCalls = 0;
    g_cloneCount = 0;
}
} // namespace

// --- strong stubs (Wave AK: --allow-multiple-definition, first wins) -------------------------
void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm"); // CTask::operator new 0x5D7414
void* StubTaskNew(std::size_t size) {
    g_newSizes[g_newCalls++] = size;
    void* p = std::malloc(size);
    std::memset(p, 0xA5, size); // poison: ctors must clear
    return p;
}
void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv"); // CTask::operator delete 0x5D7498
void StubTaskDelete(void* p) {
    std::free(p);
}

namespace {
void SeqDtorImpl(void* self) {
    g_seqDtor[g_seqDtorCount++] = self;
    auto* seq = static_cast<CTaskComplexSequence*>(self);
    for (CTask* t : seq->m_tasks)
        std::free(t); // real dtor Flush() deletes prototypes
}
void* g_seqDispatch[2] = {reinterpret_cast<void*>(&SeqDtorImpl),
                          nullptr};
} // namespace
void StubSeqCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev"); // 0x5F4D4C
void StubSeqCtor(void* self) {
    g_seqCtor[g_seqCtorCount++] = self;
    std::memset(self, 0, sizeof(CTaskComplexSequence));
    *static_cast<void**>(self) = g_seqDispatch;
    static_cast<CTaskComplexSequence*>(self)->m_iRepeatMode =
        -777; // code under test must set REPEAT_FOREVER
}
void StubSeqDtor(void* self)
    asm("_ZN20CTaskComplexSequenceD1Ev"); // 0x5F4D94
void StubSeqDtor(void* self) {
    SeqDtorImpl(self);
}
bool StubSeqAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask"); // 0x5F5058
bool StubSeqAddTask(void* self,
                                          void* task) {
    ++g_addAttempts;
    auto* seq = static_cast<CTaskComplexSequence*>(self);
    for (CTask*& slot : seq->m_tasks) {
        if (!slot) {
            slot = static_cast<CTask*>(task);
            return true;
        }
    }
    ++g_addDeleted; // real AddTask deletes when full
    std::free(task);
    return false;
}
void* StubSeqClone(const void* self)
    asm("_ZNK20CTaskComplexSequence5CloneEv"); // 0x5FC3B8
void* StubSeqClone(const void* self) {
    CloneSnap& snap = g_clones[g_cloneCount++];
    snap = CloneSnap{};
    snap.seq = const_cast<void*>(self);
    const auto* seq =
        static_cast<const CTaskComplexSequence*>(self);
    snap.repeatMode = seq->m_iRepeatMode;
    for (CTask* t : seq->m_tasks) {
        if (t && snap.taskCount < 8) {
            const TaskInfo* info = FindInfo(t);
            if (info)
                snap.tasks[snap.taskCount++] = *info;
        }
    }
    snap.result = std::malloc(8);
    return snap.result;
}
void StubGoToCtor(void* self,
                                        int32 moveState,
                                        const CVector& target,
                                        float radius, float slow,
                                        bool over, bool exact)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb"); // 0x632400
void StubGoToCtor(void* self,
                                        int32 moveState,
                                        const CVector& target,
                                        float radius, float slow,
                                        bool over, bool exact) {
    TaskInfo& t = NewInfo(self, 'g');
    t.moveState = moveState;
    t.pos = target;
    t.f0 = radius;
    t.f1 = slow;
    t.b0 = over;
    t.b1 = exact;
}
const float
    CTaskComplexGoToPointAndStandStill::ms_fTargetRadius =
        0.5f; // 0x760A1C
const float
    CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance =
        2.0f; // 0x760A20
void StubHeadingCtor(void* self,
                                           float heading,
                                           float frac, float tol)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff"); // 0x63202C
void StubHeadingCtor(void* self,
                                           float heading,
                                           float frac, float tol) {
    TaskInfo& t = NewInfo(self, 'h');
    t.f0 = heading;
    t.f1 = frac;
    t.pos.x = tol;
}
const float
    CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac =
        0.5f; // 0x760A14
const float
    CTaskSimpleAchieveHeading::ms_fHeadingTolerance =
        0.2f; // 0x760A18
void StubStandCtor(void* self,
                                         int32 duration,
                                         bool forever,
                                         bool tillStopped,
                                         float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf"); // 0x5EF660
void StubStandCtor(void* self,
                                         int32 duration,
                                         bool forever,
                                         bool tillStopped,
                                         float blend) {
    TaskInfo& t = NewInfo(self, 's');
    t.duration = duration;
    t.b0 = forever;
    t.b1 = tillStopped;
    t.f0 = blend;
}
void StubRunTimedCtor(
    void* self, int32 group, int32 anim, float blend,
    float blendOut, int32 duration, int32 taskType,
    const char* name, bool hold)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb"); // 0x5D7EC8
void StubRunTimedCtor(
    void* self, int32 group, int32 anim, float blend,
    float blendOut, int32 duration, int32 taskType,
    const char* name, bool hold) {
    TaskInfo& t = NewInfo(self, 'c');
    t.i0 = group;
    t.i1 = anim;
    t.f0 = blend;
    t.f1 = blendOut;
    t.duration = duration;
    t.moveState = taskType;
    std::strncpy(t.name, name, sizeof(t.name) - 1);
    t.b0 = hold;
}

namespace {
struct RawGroup {
    alignas(8) char b[0x4A0];
    RawGroup() { std::memset(b, 0, sizeof(b)); }
    CPedGroup* group() {
        return reinterpret_cast<CPedGroup*>(b);
    }
    CPedTaskPair& pair(int i) {
        return group()->m_intelligence.m_defaultPedTaskPairs[i];
    }
    void member(int i, CPed* p) {
        group()->m_membership.m_pMembers[i] = p;
    }
};
struct RawPed {
    alignas(8) char b[0x700];
    alignas(8) char matrix[0x40];
    RawPed() {
        std::memset(b, 0, sizeof(b));
        std::memset(matrix, 0, sizeof(matrix));
    }
    CPed* ped() { return reinterpret_cast<CPed*>(b); }
    void setPos(float x, float y, float z, bool useMatrix) {
        if (useMatrix) {
            void* m = matrix;
            std::memcpy(b + 0x18, &m, sizeof(m));
            CVector v(x, y, z);
            std::memcpy(matrix + 0x30, &v, sizeof(v));
            CVector decoy(-9, -9, -9);
            std::memcpy(b + 8, &decoy, sizeof(decoy));
        } else {
            CVector v(x, y, z);
            std::memcpy(b + 8, &v, sizeof(v));
        }
    }
    void setHeading(float h) {
        std::memcpy(b + 0x6C4, &h, sizeof(h));
    }
};
char g_sentinel[8];
CTask* Sentinel() {
    return reinterpret_cast<CTask*>(g_sentinel);
}
void FreeClones() {
    for (int i = 0; i < g_cloneCount; i++)
        std::free(g_clones[i].result);
}
// Predict one round from the libc rand stream (speaker
// rand first, duration rand second), as in the original.
void PredictRound(int count, int& speaker, int& duration) {
    const int speakerRand = std::rand();
    const int durationRand = std::rand();
    duration = static_cast<int32>(
                   static_cast<float>(durationRand & 0xFFFF) *
                   1.52587890625e-05f * 3000.0f) +
               3000;
    speaker = static_cast<int32>(
        static_cast<float>(speakerRand & 0xFFFF) *
        1.52587890625e-05f * static_cast<float>(count));
}
void CheckDtorReverse() {
    CHECK(g_seqCtorCount == 8);
    CHECK(g_seqDtorCount == 8);
    for (int i = 0; i < 8; i++)
        CHECK(g_seqDtor[i] == g_seqCtor[7 - i]);
}
} // namespace

int main() {
    CPedGroupDefaultTaskAllocatorChat alloc;
    const CPedGroupDefaultTaskAllocator& base = alloc;
    CHECK(base.GetType() == 3); // vtable slot 1

    // No members: 8 sequences built/destroyed, nothing else.
    {
        RawGroup g;
        for (int i = 0; i < 8; i++)
            g.pair(i).m_pTask = Sentinel();
        ResetCounts();
        base.AllocateDefaultTasks(g.group(), nullptr);
        CheckDtorReverse();
        CHECK(g_newCalls == 0);
        CHECK(g_addAttempts == 0);
        CHECK(g_cloneCount == 0);
        for (int i = 0; i < 8; i++)
            CHECK(g.pair(i).m_pTask == Sentinel());
    }

    // Members at 1 (no matrix) and 7 (leader, matrix);
    // ped == nullptr stores both clones even though pair 7's
    // ped is null (membership/pair mismatch quirk).
    {
        RawGroup g;
        RawPed pedA, pedB;
        pedA.setPos(1, 2, 3, false);
        pedA.setHeading(0.25f);
        pedB.setPos(4, 5, 6, true);
        pedB.setHeading(1.5f);
        g.member(1, pedA.ped());
        g.member(7, pedB.ped());
        g.pair(1).m_pPed = pedA.ped();
        g.pair(7).m_pPed = nullptr;
        for (int i = 0; i < 8; i++) {
            g.pair(i).m_pTask = Sentinel();
            g.pair(i).m_iSlot = 100 + i;
            g.pair(i).m_bUsedTask = true;
        }
        int speaker[2], duration[2];
        std::srand(12345);
        PredictRound(2, speaker[0], duration[0]);
        PredictRound(2, speaker[1], duration[1]);
        ResetCounts();
        std::srand(12345);
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CheckDtorReverse();
        CHECK(g_cloneCount == 2);
        CHECK(SeqIndex(g_clones[0].seq) == 1);
        CHECK(SeqIndex(g_clones[1].seq) == 7);
        CHECK(g.pair(1).m_pTask == g_clones[0].result);
        CHECK(g.pair(7).m_pTask == g_clones[1].result);
        for (int i : {0, 2, 3, 4, 5, 6})
            CHECK(g.pair(i).m_pTask == Sentinel());
        for (int i = 0; i < 8; i++) {
            CHECK(g.pair(i).m_iSlot == 100 + i);
            CHECK(g.pair(i).m_bUsedTask);
        }
        // Allocation sizes: goto/heading per member, then
        // one 0x28/0x40 per member per round.
        CHECK(g_newCalls == 8);
        CHECK(g_newSizes[0] == 0x38 && g_newSizes[1] == 0x20);
        CHECK(g_newSizes[2] == 0x38 && g_newSizes[3] == 0x20);
        const float expectPos[2][3] = {{1, 2, 3}, {4, 5, 6}};
        const float expectHeading[2] = {0.25f, 1.5f};
        for (int m = 0; m < 2; m++) {
            const CloneSnap& s = g_clones[m];
            CHECK(s.repeatMode == 1);
            CHECK(s.taskCount == 4);
            CHECK(s.tasks[0].kind == 'g');
            CHECK(s.tasks[0].moveState == 4);
            CHECK(s.tasks[0].pos.x == expectPos[m][0]);
            CHECK(s.tasks[0].pos.y == expectPos[m][1]);
            CHECK(s.tasks[0].pos.z == expectPos[m][2]);
            CHECK(s.tasks[0].f0 == 0.5f); // ms_fTargetRadius
            CHECK(s.tasks[0].f1 == 2.0f); // ms_fSlowDownDistance
            CHECK(!s.tasks[0].b0 && !s.tasks[0].b1);
            CHECK(s.tasks[1].kind == 'h');
            CHECK(s.tasks[1].f0 == expectHeading[m]);
            CHECK(s.tasks[1].f1 == 0.5f); // change-rate frac
            CHECK(s.tasks[1].pos.x == 0.2f); // tolerance
            for (int round = 0; round < 2; round++) {
                const TaskInfo& t = s.tasks[2 + round];
                CHECK(t.duration == duration[round]);
                CHECK(t.duration >= 3000 && t.duration < 6000);
                if (speaker[round] == m) {
                    CHECK(t.kind == 'c');
                    CHECK(t.i0 == 0 && t.i1 == 12);
                    CHECK(t.f0 == 4.0f && t.f1 == -4.0f);
                    CHECK(t.moveState == 416);
                    CHECK(std::strcmp(t.name, "Chat") == 0);
                    CHECK(!t.b0);
                } else {
                    CHECK(t.kind == 's');
                    CHECK(!t.b0 && !t.b1);
                    CHECK(t.f0 == 8.0f);
                }
            }
        }
        FreeClones();
    }

    // Ped filter: only the matching pair is stored, but
    // both sequences are built and rand rounds consumed.
    {
        RawGroup g;
        RawPed pedA, pedB;
        pedA.setPos(0, 0, 0, false);
        pedB.setPos(1, 1, 1, false);
        g.member(0, pedA.ped());
        g.member(2, pedB.ped());
        g.pair(0).m_pPed = pedA.ped();
        g.pair(2).m_pPed = pedB.ped();
        for (int i = 0; i < 8; i++)
            g.pair(i).m_pTask = Sentinel();
        int speaker, duration;
        std::srand(777);
        PredictRound(2, speaker, duration);
        PredictRound(2, speaker, duration);
        const int expectNext = std::rand();
        ResetCounts();
        std::srand(777);
        alloc.AllocateDefaultTasks(g.group(), pedA.ped());
        CHECK(std::rand() == expectNext); // 4 rands consumed
        CHECK(g_cloneCount == 1);
        CHECK(SeqIndex(g_clones[0].seq) == 0);
        CHECK(g.pair(0).m_pTask == g_clones[0].result);
        CHECK(g.pair(2).m_pTask == Sentinel());
        CHECK(g_addAttempts == 8); // both sequences filled
        FreeClones();

        // Ped matching no pair: built, nothing stored.
        for (int i = 0; i < 8; i++)
            g.pair(i).m_pTask = Sentinel();
        RawPed stranger;
        ResetCounts();
        std::srand(777);
        alloc.AllocateDefaultTasks(g.group(), stranger.ped());
        CHECK(g_cloneCount == 0);
        CHECK(g_addAttempts == 8);
        for (int i = 0; i < 8; i++)
            CHECK(g.pair(i).m_pTask == Sentinel());
    }

    // Single member: speaker is always that member.
    {
        RawGroup g;
        RawPed pedA;
        pedA.setPos(2, 3, 4, false);
        g.member(3, pedA.ped());
        g.pair(3).m_pPed = pedA.ped();
        g.pair(3).m_pTask = Sentinel();
        int speaker, duration;
        std::srand(42);
        PredictRound(1, speaker, duration);
        CHECK(speaker == 0);
        ResetCounts();
        std::srand(42);
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CHECK(g_cloneCount == 1);
        CHECK(g_clones[0].taskCount == 3);
        CHECK(g_clones[0].tasks[2].kind == 'c');
        CHECK(g_clones[0].tasks[2].duration == duration);
        FreeClones();
    }

    // Full group: each sequence is offered 2 + 8 tasks,
    // past its 8 slots; the excess is deleted by AddTask.
    {
        RawGroup g;
        RawPed peds[8];
        for (int i = 0; i < 8; i++) {
            peds[i].setPos(i, i, i, false);
            g.member(i, peds[i].ped());
            g.pair(i).m_pPed = peds[i].ped();
            g.pair(i).m_pTask = Sentinel();
        }
        ResetCounts();
        std::srand(99);
        alloc.AllocateDefaultTasks(g.group(), nullptr);
        CheckDtorReverse();
        CHECK(g_addAttempts == 80);
        CHECK(g_addDeleted == 16);
        CHECK(g_cloneCount == 8);
        for (int i = 0; i < 8; i++) {
            CHECK(SeqIndex(g_clones[i].seq) == i);
            CHECK(g_clones[i].taskCount == 8);
            CHECK(g_clones[i].repeatMode == 1);
            CHECK(g.pair(i).m_pTask == g_clones[i].result);
            // Exactly one chat among rounds 0..5 per round
            // column is checked via the speaker rule in the
            // 2-member case; here just kinds are chat/stand.
            for (int k = 2; k < 8; k++)
                CHECK(g_clones[i].tasks[k].kind == 'c' ||
                      g_clones[i].tasks[k].kind == 's');
        }
        FreeClones();
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
