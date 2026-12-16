#include "PedPotentialCollisionScanner.h"

#include "../Collision/ColPrimitives.h" // CColSphere (canonical)
#include "../Core/Vector.h"             // CVector (canonical)

#include <cstddef>
#include <cstdint>

// CPedPotentialCollisionScanner body; see
// PedPotentialCollisionScanner.h. External dependencies are
// declared with their original mangled names (TERAMATI via
// PLT/GOT relocations of the locked build). CPed /
// CPedIntelligence / task fields are reached by raw offset
// because Ped.h carries a stand-in CPedIntelligence and
// cannot be included here (offsets TERAMATI, names INFERENSI
// from the canonical headers):
//   ped +0x08 m_vecPos, +0x18 m_pMatrix (forward at +0x10,
//   position at +0x30), +0x28 m_nFlags (bit0 bUsesCollision),
//   +0x68 m_vecMoveSpeed (x/y only), +0x538 m_pPedIntelligence.
//   intelligence +0x08 CTaskManager, +0xC8 CEventGroup,
//   +0x228 ped-scanner entity array (16 entries).
//   task +0x10 m_iMoveState, +0x14 go-to target vector.
// Bool returns are read as uintptr_t: the original tests
// only bit 0 of IsAlive/IntersectEdge and the low byte of
// IsGoToTask (TERAMATI).

void* GetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uintptr_t IsGoToTask(const void* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
uintptr_t PedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void ColSphereSet(void* sphere, float radius,
                  const CVector& centre, uint8 surfaceType,
                  uint8 pieceType, uint8 lighting)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
uintptr_t ColSphereIntersectEdge(const void* sphere,
                                 const CVector& start,
                                 const CVector& end, CVector& outNear,
                                 CVector& outFar)
    asm("_ZNK10CColSphere13IntersectEdgeERK7CVectorS2_RS0_S3_");
void EventPotentialWalkIntoPedCtor(void* self, CPed* otherPed,
                                   const CVector& target,
                                   int32 moveState)
    asm("_ZN26CEventPotentialWalkIntoPedC1EP4CPedRK7CVectori");
void EventPotentialWalkIntoPedDtor(void* self)
    asm("_ZN26CEventPotentialWalkIntoPedD1Ev");
void EventGroupAdd(void* group, void* event, bool priority)
    asm("_ZN11CEventGroup3AddER6CEventb");

namespace {

template <typename T>
const T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// The original reloads m_pPedIntelligence for every task
// fetch (TERAMATI); keep that instead of caching it.
void* FetchSimplestTask(const CPed& ped) {
    const char* intelligence = FieldAt<const char*>(&ped, 0x538);
    return GetSimplestActiveTask(intelligence + 0x8);
}

bool IsGoTo(const void* task) {
    return (IsGoToTask(task) & 0xFF) != 0;
}

// Matrix position when a matrix exists, else the entity's
// own position vector (TERAMATI). Note the caller below
// still dereferences the ped's matrix for its forward
// vector without a null check, so the ped fallback is
// unreachable in practice (quirk TERAMATI).
const CVector& PositionOf(const void* entity) {
    const char* matrix = FieldAt<const char*>(entity, 0x18);
    return *reinterpret_cast<const CVector*>(
        matrix ? matrix + 0x30
               : static_cast<const char*>(entity) + 0x8);
}

} // namespace

const float CPedPotentialCollisionScanner::ms_fPedAvoidDistance =
    2.5f; // 0x75D750

// 0x5B74C4
void CPedPotentialCollisionScanner::
    ScanForPedPotentialCollisionEvents(const CPed& ped,
                                       CPed* closestPed) const {
    // `this` is never read (TERAMATI). The second argument
    // is only a null gate; it is never used as a candidate
    // or queued (quirk TERAMATI).
    if (!closestPed)
        return;
    if (!(FieldAt<uint8>(&ped, 0x28) & 0x1)) // bUsesCollision
        return;

    // Quirk TERAMATI: the simplest active task is fetched
    // twice up front (and a third time when queueing). The
    // first fetch supplies the go-to target, the second the
    // move-state gate; they need not be the same task.
    void* task = FetchSimplestTask(ped);
    if (!task || !IsGoTo(task))
        return;
    const CVector& target = FieldAt<CVector>(task, 0x14);

    void* gateTask = FetchSimplestTask(ped);
    if (!gateTask || !IsGoTo(gateTask))
        return;
    if (FieldAt<int32>(gateTask, 0x10) == 1)
        return;

    const char* intelligence = FieldAt<const char*>(&ped, 0x538);
    void* const* entities =
        reinterpret_cast<void* const*>(intelligence + 0x228);
    const CVector& pedPos = PositionOf(&ped);
    // Forward vector, matrix dereferenced unchecked.
    const CVector& pedForward = FieldAt<CVector>(
        FieldAt<const char*>(&ped, 0x18), 0x10);

    // 6.25f is ms_fPedAvoidDistance squared, folded in as a
    // literal (TERAMATI); strict < below, so a ped at
    // exactly 2.5f never qualifies.
    float bestDistSqr = 6.25f;
    CPed* closest = nullptr;
    for (int i = 0; i < 16; i++) {
        CPed* candidate = static_cast<CPed*>(entities[i]);
        if (!candidate)
            continue;
        if (!(PedIsAlive(candidate) & 0x1))
            continue;
        if (!(FieldAt<uint8>(candidate, 0x28) & 0x1))
            continue;
        const CVector& candidatePos = PositionOf(candidate);
        const float dx = candidatePos.x - pedPos.x;
        const float dy = candidatePos.y - pedPos.y;
        const float dz = candidatePos.z - pedPos.z;
        // Ahead test; negated form preserves the original
        // b.le, which also skips a NaN dot (TERAMATI).
        const float dot = dx * pedForward.x + dy * pedForward.y +
                          dz * pedForward.z;
        if (!(dot > 0.0f))
            continue;
        CColSphere sphere;
        ColSphereSet(&sphere, 0.7f, candidatePos, 0, 0, 0xFF);
        CVector outNear, outFar; // discarded by the original
        if (!(ColSphereIntersectEdge(&sphere, pedPos, target,
                                     outNear, outFar) &
              0x1))
            continue;
        // Original accumulation order: dy, dx, then dz.
        const float distSqr = dy * dy + dx * dx + dz * dz;
        if (distSqr < bestDistSqr) {
            bestDistSqr = distSqr;
            closest = candidate;
        }
    }
    if (!closest)
        return;

    // Facing/speed suppression, only when the other ped is
    // itself on a go-to task. Every bypass queues the event.
    void* otherTask = FetchSimplestTask(*closest);
    if (otherTask && IsGoTo(otherTask)) {
        const CVector& otherForward = FieldAt<CVector>(
            FieldAt<const char*>(closest, 0x18), 0x10);
        const float forwardDot =
            pedForward.x * otherForward.x +
            pedForward.y * otherForward.y +
            pedForward.z * otherForward.z;
        // 0.923f literal at 0x75D6C8 (TERAMATI). Negated
        // form preserves b.lt: a NaN dot queues.
        if (forwardDot >= 0.923f && bestDistSqr > 1.0f) {
            // Scaled planar speeds. The +0.0f / +0.25f and
            // the < 0.01f test are as compiled (TERAMATI);
            // the latter can only fire via the negated
            // comparison on NaN, since the sum is >= 0.25f
            // otherwise (quirk).
            const float otherVx = FieldAt<float>(closest, 0x68);
            const float otherVy = FieldAt<float>(closest, 0x6C);
            const float scaledOtherVx = otherVx * 50.0f;
            const float scaledOtherVy = otherVy * 50.0f;
            const float otherSpeed =
                scaledOtherVx * scaledOtherVx +
                scaledOtherVy * scaledOtherVy + 0.0f + 0.25f;
            if (otherSpeed >= 0.01f) {
                const float pedVx = FieldAt<float>(&ped, 0x68);
                const float pedVy = FieldAt<float>(&ped, 0x6C);
                const float scaledPedVx = pedVx * 50.0f;
                const float scaledPedVy = pedVy * 50.0f;
                const float pedSpeed =
                    scaledPedVx * scaledPedVx +
                    scaledPedVy * scaledPedVy + 0.0f;
                if (otherSpeed > pedSpeed)
                    return;
            }
        }
    }

    // Third fetch for the event's move state; the fallback
    // 1 is reachable only if the task changed since the
    // gate fetch (quirk TERAMATI). The target still comes
    // from the first fetch.
    void* queueTask = FetchSimplestTask(ped);
    int32 moveState = 1;
    if (queueTask && IsGoTo(queueTask))
        moveState = FieldAt<int32>(queueTask, 0x10);

    // Stack event (0x30, canonical size in
    // Events/EventPotentialWalkIntoPed.h); built through
    // the original ctor/dtor pair, exactly as compiled.
    alignas(8) char event[0x30];
    EventPotentialWalkIntoPedCtor(event, closest, target, moveState);
    const char* queueIntelligence =
        FieldAt<const char*>(&ped, 0x538);
    EventGroupAdd(const_cast<char*>(queueIntelligence) + 0xC8, event,
                  false);
    EventPotentialWalkIntoPedDtor(event);
}
