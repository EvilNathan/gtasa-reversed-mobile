// Host tests for CPedPotentialCollisionScanner (reversed,
// NOT verified on device). Stubs for already-reversed
// symbols are weak (front, out-of-line) so real definitions
// win when linked; the class has no base, so no strong
// weak-inert base stub is needed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr is asserted (the class has none).
#undef NDEBUG
#include "../source/game/Peds/PedPotentialCollisionScanner.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/Vector.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::string> calls;
// Per task-manager fetch sequence (the scan fetches the
// ped's task three times; tests give each fetch its own
// task). Managers not listed return nullptr.
struct FetchSeq {
    const void* manager;
    std::vector<void*> tasks;
    std::size_t next = 0;
};
static std::vector<FetchSeq> fetchSeqs;
static std::vector<std::pair<const void*, uintptr_t>> goToRaw;
static std::vector<std::pair<const void*, uintptr_t>> aliveRaw;
static uintptr_t intersectRaw = 1;
static bool intersectCompute = true;
static float sphereRadius = 0.0f;
static CVector sphereCentre, edgeStart, edgeEnd;
static uint8 sphereArgs[3] = {0, 0, 0};
static struct EventRec {
    void* other = nullptr;
    CVector target;
    int32 moveState = -99;
    int ctorCount = 0;
    int dtorCount = 0;
} lastEvent;
static void* addedGroup = nullptr;
static bool addedPriority = true;
static int addCount = 0;

static uintptr_t RawFor(
    const std::vector<std::pair<const void*, uintptr_t>>& table,
    const void* key, uintptr_t fallback) {
    for (const auto& entry : table)
        if (entry.first == key)
            return entry.second;
    return fallback;
}

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) void* stub_GetSimplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetSimplest(
    const void* manager) {
    calls.push_back("fetch");
    for (auto& seq : fetchSeqs) {
        if (seq.manager == manager && seq.next < seq.tasks.size())
            return seq.tasks[seq.next++];
    }
    return nullptr;
}
extern "C" __attribute__((weak)) uintptr_t stub_IsGoTo(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" __attribute__((weak)) uintptr_t stub_IsGoTo(
    const void* task) {
    calls.push_back("goTo");
    return RawFor(goToRaw, task, 1);
}
extern "C" __attribute__((weak)) uintptr_t stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uintptr_t stub_IsAlive(
    const void* ped) {
    calls.push_back("alive");
    return RawFor(aliveRaw, ped, 1);
}
extern "C" __attribute__((weak)) void stub_SphereSet(
    void*, float, const CVector&, uint8, uint8, uint8)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
extern "C" __attribute__((weak)) void stub_SphereSet(
    void* sphere, float radius, const CVector& centre, uint8 a,
    uint8 b, uint8 c) {
    calls.push_back("sphereSet");
    sphereRadius = radius;
    sphereCentre = centre;
    sphereArgs[0] = a;
    sphereArgs[1] = b;
    sphereArgs[2] = c;
    // Mirror the canonical CColSphere layout.
    std::memcpy(sphere, &centre, sizeof(centre));
    std::memcpy(static_cast<char*>(sphere) + 0xC, &radius,
                sizeof(radius));
}
extern "C" __attribute__((weak)) uintptr_t stub_IntersectEdge(
    const void*, const CVector&, const CVector&, CVector&, CVector&)
    asm("_ZNK10CColSphere13IntersectEdgeERK7CVectorS2_RS0_S3_");
extern "C" __attribute__((weak)) uintptr_t stub_IntersectEdge(
    const void*, const CVector& start, const CVector& end,
    CVector&, CVector&) {
    calls.push_back("intersect");
    edgeStart = start;
    edgeEnd = end;
    if (!intersectCompute)
        return intersectRaw;
    // Real segment/sphere test against the recorded sphere.
    const double ex = end.x - start.x, ey = end.y - start.y,
                 ez = end.z - start.z;
    const double cx = sphereCentre.x - start.x,
                 cy = sphereCentre.y - start.y,
                 cz = sphereCentre.z - start.z;
    const double len2 = ex * ex + ey * ey + ez * ez;
    double t = len2 > 0 ? (cx * ex + cy * ey + cz * ez) / len2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    const double dx = cx - t * ex, dy = cy - t * ey, dz = cz - t * ez;
    return (dx * dx + dy * dy + dz * dz <=
            double(sphereRadius) * sphereRadius)
               ? 1
               : 0;
}
extern "C" __attribute__((weak)) void stub_EventCtor(
    void*, void*, const CVector&, int32)
    asm("_ZN26CEventPotentialWalkIntoPedC1EP4CPedRK7CVectori");
extern "C" __attribute__((weak)) void stub_EventCtor(
    void* self, void* other, const CVector& target, int32 move) {
    calls.push_back("eventCtor");
    std::memset(self, 0, 0x30);
    lastEvent.other = other;
    lastEvent.target = target;
    lastEvent.moveState = move;
    lastEvent.ctorCount++;
}
extern "C" __attribute__((weak)) void stub_EventDtor(void*)
    asm("_ZN26CEventPotentialWalkIntoPedD1Ev");
extern "C" __attribute__((weak)) void stub_EventDtor(void*) {
    calls.push_back("eventDtor");
    lastEvent.dtorCount++;
}
extern "C" __attribute__((weak)) void stub_GroupAdd(void*, void*,
                                                     bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void stub_GroupAdd(void* group,
                                                     void*,
                                                     bool priority) {
    calls.push_back("add");
    addedGroup = group;
    addedPriority = priority;
    addCount++;
}

// ---- fake ped/intelligence/matrix/task builders ----
struct FakePed {
    alignas(8) char ped[0x600];
    alignas(8) char intelligence[0x440];
    alignas(8) char matrix[0x40];
    FakePed() { Reset(); }
    void Reset() {
        std::memset(ped, 0, sizeof(ped));
        std::memset(intelligence, 0, sizeof(intelligence));
        std::memset(matrix, 0, sizeof(matrix));
        *reinterpret_cast<void**>(ped + 0x18) = matrix;
        *reinterpret_cast<void**>(ped + 0x538) = intelligence;
        ped[0x28] = 1; // bUsesCollision
        SetForward(1.0f, 0.0f, 0.0f);
        SetPos(0.0f, 0.0f, 0.0f);
    }
    void SetPos(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(matrix + 0x30);
        p[0] = x;
        p[1] = y;
        p[2] = z;
        float* q = reinterpret_cast<float*>(ped + 0x8);
        q[0] = x;
        q[1] = y;
        q[2] = z;
    }
    void SetForward(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(matrix + 0x10);
        p[0] = x;
        p[1] = y;
        p[2] = z;
    }
    void SetVelocity(float x, float y) {
        float* p = reinterpret_cast<float*>(ped + 0x68);
        p[0] = x;
        p[1] = y;
    }
    void SetEntity(int i, FakePed* other) {
        reinterpret_cast<void**>(intelligence + 0x228)[i] =
            other ? static_cast<void*>(other->ped) : nullptr;
    }
    CPed* AsPed() { return reinterpret_cast<CPed*>(ped); }
    const void* Manager() const { return intelligence + 0x8; }
};

struct FakeTask {
    alignas(8) char task[0x40];
    FakeTask(int32 moveState, float tx, float ty, float tz) {
        std::memset(task, 0, sizeof(task));
        *reinterpret_cast<int32*>(task + 0x10) = moveState;
        float* p = reinterpret_cast<float*>(task + 0x14);
        p[0] = tx;
        p[1] = ty;
        p[2] = tz;
    }
};

static void ResetStubs() {
    calls.clear();
    fetchSeqs.clear();
    goToRaw.clear();
    aliveRaw.clear();
    intersectRaw = 1;
    intersectCompute = true;
    lastEvent = EventRec{};
    addedGroup = nullptr;
    addedPriority = true;
    addCount = 0;
}

static int CountCall(const char* name) {
    int n = 0;
    for (const auto& c : calls)
        if (c == name)
            n++;
    return n;
}

// Standard scene: ped at origin facing +x, go-to target
// (10,0,0), move state 3 on every fetch; candidate ahead.
static void SetupScene(FakePed& ped, FakePed& candidate,
                       FakeTask& task, FakeTask& otherTask) {
    ped.Reset();
    candidate.Reset();
    candidate.SetPos(2.0f, 0.0f, 0.0f);
    ped.SetEntity(0, &candidate);
    fetchSeqs.push_back(
        {ped.Manager(), {task.task, task.task, task.task}, 0});
    fetchSeqs.push_back({candidate.Manager(), {otherTask.task}, 0});
}

int main() {
    // Layout: empty class, static value (TERAMATI).
    CHECK(sizeof(CPedPotentialCollisionScanner) == 0x1);
    CHECK(CPedPotentialCollisionScanner::ms_fPedAvoidDistance ==
          2.5f);

    CPedPotentialCollisionScanner scanner;
    FakePed ped, candidate, argPed;
    FakeTask task(3, 10.0f, 0.0f, 0.0f);
    FakeTask otherTask(3, 10.0f, 0.0f, 0.0f);

    // Null second argument: immediate return, no fetches.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(), nullptr);
    CHECK(calls.empty());
    CHECK(addCount == 0);

    // bUsesCollision clear: return before any fetch.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    ped.ped[0x28] = 0;
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(calls.empty());

    // First fetch null / not go-to (low byte only: 0x100
    // rejects, as compiled).
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    fetchSeqs[0].tasks = {nullptr};
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(CountCall("fetch") == 1 && addCount == 0);
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    goToRaw.push_back({task.task, 0x100});
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(CountCall("fetch") == 1 && addCount == 0);

    // Second fetch gates: null, not go-to, move state 1.
    for (int variant = 0; variant < 3; variant++) {
        ResetStubs();
        SetupScene(ped, candidate, task, otherTask);
        FakeTask gateTask(variant == 2 ? 1 : 3, 0, 0, 0);
        fetchSeqs[0].tasks = {task.task,
                              variant == 0 ? nullptr
                                           : gateTask.task};
        if (variant == 1)
            goToRaw.push_back({gateTask.task, 0});
        scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                                   argPed.AsPed());
        CHECK(CountCall("fetch") == 2 && addCount == 0);
    }

    // Happy path: perpendicular other forward bypasses the
    // speed gate even when the other ped is faster. The
    // queued ped is the scanner candidate, not the argument
    // ped; target/move state come from fetch 1 / fetch 3.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    FakeTask queueTask(7, -5.0f, -5.0f, -5.0f);
    fetchSeqs[0].tasks = {task.task, task.task, queueTask.task};
    candidate.SetForward(0.0f, 1.0f, 0.0f);
    candidate.SetVelocity(5.0f, 0.0f);
    ped.SetVelocity(0.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1);
    CHECK(lastEvent.other == candidate.ped);
    CHECK(lastEvent.target.x == 10.0f && lastEvent.target.y == 0.0f);
    CHECK(lastEvent.moveState == 7);
    CHECK(addedGroup == ped.intelligence + 0xC8);
    CHECK(!addedPriority);
    CHECK(lastEvent.ctorCount == 1 && lastEvent.dtorCount == 1);
    CHECK(CountCall("fetch") == 4); // 3 ped + 1 other
    CHECK(sphereRadius == 0.7f);
    CHECK(sphereCentre.x == 2.0f);
    CHECK(sphereArgs[0] == 0 && sphereArgs[1] == 0 &&
          sphereArgs[2] == 0xFF);
    CHECK(edgeStart.x == 0.0f && edgeEnd.x == 10.0f);
    // Order: ctor, add, dtor at the tail.
    CHECK(calls.size() >= 3 &&
          calls[calls.size() - 3] == "eventCtor" &&
          calls[calls.size() - 2] == "add" &&
          calls[calls.size() - 1] == "eventDtor");

    // Candidate filtering: dead (bit 0 only: raw 2 rejects),
    // no collision flag, behind, sphere miss, at exactly
    // 2.5f (strict <), and empty list (argument ped is
    // never a candidate).
    struct FilterCase {
        const char* name;
        int variant;
    };
    for (auto fc : {FilterCase{"dead", 0}, {"flag", 1},
                    {"behind", 2}, {"miss", 3}, {"exact", 4},
                    {"empty", 5}}) {
        ResetStubs();
        SetupScene(ped, candidate, task, otherTask);
        switch (fc.variant) {
        case 0: aliveRaw.push_back({candidate.ped, 2}); break;
        case 1: candidate.ped[0x28] = 0; break;
        case 2: candidate.SetPos(-2.0f, 0.0f, 0.0f); break;
        case 3: candidate.SetPos(2.0f, 2.0f, 0.0f); break;
        case 4: candidate.SetPos(2.5f, 0.0f, 0.0f); break;
        case 5: ped.SetEntity(0, nullptr); break;
        }
        scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                                   argPed.AsPed());
        if (addCount != 0)
            std::printf("filter case %s queued\n", fc.name);
        CHECK(addCount == 0);
    }

    // IntersectEdge bit 0 only: raw 2 is a miss, raw 3 hits.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    intersectCompute = false;
    intersectRaw = 2;
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 0);
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    intersectCompute = false;
    intersectRaw = 3;
    candidate.SetForward(0.0f, 1.0f, 0.0f); // bypass speed gate
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1);

    // Nearest wins; an exact tie keeps the first candidate.
    FakePed nearer;
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    nearer.Reset();
    nearer.SetPos(1.5f, 0.0f, 0.0f);
    nearer.SetForward(0.0f, 1.0f, 0.0f);
    ped.SetEntity(1, &nearer);
    fetchSeqs.push_back({nearer.Manager(), {otherTask.task}, 0});
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1 && lastEvent.other == nearer.ped);
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    nearer.Reset();
    nearer.SetPos(2.0f, 0.0f, 0.0f);
    candidate.SetForward(0.0f, 1.0f, 0.0f);
    ped.SetEntity(1, &nearer);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1 && lastEvent.other == candidate.ped);

    // Candidate without a matrix uses its own position.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    *reinterpret_cast<void**>(candidate.ped + 0x18) = nullptr;
    candidate.SetForward(0.0f, 1.0f, 0.0f); // matrix only; unused
    fetchSeqs[1].tasks = {nullptr}; // other not on go-to: queue
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1 && lastEvent.other == candidate.ped);

    // Aligned forwards, distance > 1: slower other queues,
    // faster other suppresses.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    ped.SetVelocity(1.0f, 0.0f);
    candidate.SetVelocity(0.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1);
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    ped.SetVelocity(0.0f, 0.0f);
    candidate.SetVelocity(1.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 0 && lastEvent.ctorCount == 0);

    // Aligned forwards but bestDistSqr <= 1: speed gate
    // bypassed.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    candidate.SetPos(1.0f, 0.0f, 0.0f);
    ped.SetVelocity(0.0f, 0.0f);
    candidate.SetVelocity(1.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1);

    // Other ped not on a go-to task: queue regardless of
    // speed. Third fetch failing falls back to move state 1.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    fetchSeqs[0].tasks = {task.task, task.task, nullptr};
    goToRaw.push_back({otherTask.task, 0});
    candidate.SetVelocity(1.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 1 && lastEvent.moveState == 1);

    // NaN candidate position: dot NaN skips the candidate.
    ResetStubs();
    SetupScene(ped, candidate, task, otherTask);
    candidate.SetPos(std::nanf(""), 0.0f, 0.0f);
    scanner.ScanForPedPotentialCollisionEvents(*ped.AsPed(),
                                               argPed.AsPed());
    CHECK(addCount == 0);

    if (failures == 0)
        std::printf("test_ped_potential_collision_scanner: "
                    "all checks passed\n");
    return failures == 0 ? 0 : 1;
}
