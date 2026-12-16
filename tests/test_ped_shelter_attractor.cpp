// Host tests for CPedShelterAttractor (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak (declared
// weak before their out-of-line definitions) so the real
// definitions win when they are linked in. No libc/libm/std::
// global new/delete stubs, and no vtable/typeinfo stub for
// CPedShelterAttractor itself; the base CPedAttractor typeinfo is
// a weak data definition needed because PedShelterAttractor.cpp
// emits the derived typeinfo (same pattern as test_cop_ped.cpp).
// The vptr is never asserted.
#include "../source/game/Peds/PedShelterAttractor.h"

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

#define WEAK __attribute__((weak))

// ---- base CPedAttractor (reversed; weak stubs) ----
extern "C" WEAK alignas(16) unsigned char stubTypeInfoCPedAttractor[64]
    asm("_ZTI13CPedAttractor");
WEAK alignas(16) unsigned char stubTypeInfoCPedAttractor[64] = {};

// Inert base ctor: stores the arguments the shelter code reads
// and zeroes the arrays, like the real one (which additionally
// derives m_vPos/m_vQueueDir/m_vUseDir from the effect/entity;
// the tests set m_vPos by hand).
extern "C" WEAK void stub_CPedAttractorCtor(
    CPedAttractor*, C2dEffect*, CEntity*, int32, int32, float, float,
    float, float, float, float, float)
    asm("_ZN13CPedAttractorC2EP9C2dEffectP7CEntityiifffffff");
extern "C" WEAK void stub_CPedAttractorCtor(
    CPedAttractor* self, C2dEffect* effect, CEntity* entity,
    int32 moveState, int32 maxNoOfPeds, float spacing,
    float achieveQueueTime, float achieveQueueShuffleTime,
    float arriveRange, float headingRange, float deltaPos,
    float deltaHeading) {
    std::memset(static_cast<void*>(self), 0, sizeof(CPedAttractor));
    self->m_pEffect = effect;
    self->m_pEntity = entity;
    self->m_iMaxNoOfPeds = maxNoOfPeds;
    self->m_fSpacing = spacing;
    self->m_fAchieveQueueTime = achieveQueueTime;
    self->m_fAchieveQueueShuffleTime = achieveQueueShuffleTime;
    self->m_fArriveRange = arriveRange;
    self->m_fHeadingRange = headingRange;
    self->m_fDeltaPos = deltaPos;
    self->m_fDeltaHeading = deltaHeading;
    self->m_iMoveState = moveState;
}

extern "C" WEAK void stub_CPedAttractorDtor(CPedAttractor*)
    asm("_ZN13CPedAttractorD2Ev");
extern "C" WEAK void stub_CPedAttractorDtor(CPedAttractor* self) {
    std::free(self->m_pedTaskPairs.dataPtr);
    std::free(self->m_arrivedPeds.dataPtr);
    std::free(self->m_attractPeds.dataPtr);
}

// Inherited pool operator delete, referenced by the generated
// D0; the tests never delete through it (the object is not a
// pool object), so this only satisfies the linker standalone.
extern "C" WEAK void stub_CPedAttractorDelete(void*)
    asm("_ZN13CPedAttractordlEPv");
extern "C" WEAK void stub_CPedAttractorDelete(void* ptr) {
    std::free(ptr);
}

// ---- recording stubs for the task hand-off ----
struct GoToRec {
    CPedAttractor* attractor;
    CVector pos;
    float heading;
    float time;
    int32 slot;
    int32 moveState;
};
static GoToRec stub_goTo[16];
static int stub_goToCount = 0;
static CPed* stub_setTaskPed[16];
static CTask* stub_setTaskTask[16];
static int stub_setTaskCount = 0;

extern "C" WEAK void* stub_TaskNew(std::size_t) asm("_ZN5CTasknwEm");
extern "C" WEAK void* stub_TaskNew(std::size_t size) {
    return std::malloc(size);
}

extern "C" WEAK CTask* stub_GoToCtor(void*, CPedAttractor*,
                                      const CVector&, float, float,
                                      int32, int32)
    asm("_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii");
extern "C" WEAK CTask* stub_GoToCtor(void* self, CPedAttractor* attractor,
                                      const CVector& pos, float heading,
                                      float time, int32 slot,
                                      int32 moveState) {
    GoToRec& rec = stub_goTo[stub_goToCount++];
    rec.attractor = attractor;
    rec.pos = pos;
    rec.heading = heading;
    rec.time = time;
    rec.slot = slot;
    rec.moveState = moveState;
    return reinterpret_cast<CTask*>(self);
}

extern "C" WEAK void stub_SetTaskForPed(CPedAttractor*, CPed*, CTask*)
    asm("_ZN13CPedAttractor13SetTaskForPedEP4CPedP5CTask");
extern "C" WEAK void stub_SetTaskForPed(CPedAttractor*, CPed* ped,
                                        CTask* task) {
    stub_setTaskPed[stub_setTaskCount] = ped;
    stub_setTaskTask[stub_setTaskCount] = task;
    stub_setTaskCount++;
}

// Fake peds: never dereferenced by the shelter code.
static char pedBuf[8][16];
static CPed* FakePed(int i) {
    return reinterpret_cast<CPed*>(pedBuf[i]);
}

int main() {
    // Static parameters (TERAMATI .rodata values).
    CHECK(CPedShelterAttractor::ms_iMaxSlots == 5);
    CHECK_F(CPedShelterAttractor::ms_fSpacing, 1.0f);
    CHECK_F(CPedShelterAttractor::ms_fAchieveQueueTime, 30000.0f);
    CHECK_F(CPedShelterAttractor::ms_fAchieveQueueShuffleTime, 3000.0f);
    CHECK_F(CPedShelterAttractor::ms_fArriveRange, 0.5f);
    CHECK_F(CPedShelterAttractor::ms_fHeadingRange, 6.28f);
    CHECK_F(CPedShelterAttractor::ms_fDeltaPos, 0.1f);
    CHECK_F(CPedShelterAttractor::ms_fDeltaHeading, 0.1f);
    CHECK(sizeof(CPedShelterAttractor) == 0xD0);

    C2dEffect effect{};
    CPedShelterAttractor shelter(&effect, nullptr, 4);
    CHECK(shelter.GetType() == 4);
    CHECK(shelter.m_iMaxNoOfPeds == 5);
    CHECK_F(shelter.m_fAchieveQueueTime, 30000.0f);
    CHECK(shelter.IsAtHeadOfQueue(nullptr));
    CHECK(shelter.IsAtHeadOfQueue(FakePed(0)));

    // GetDisplacement: lazy generation, exact rand sequence
    // replayed independently (angle, radius, conflict redraw).
    CHECK(CPedShelterAttractor::ms_displacements.numEntries == 0);
    std::srand(12345);
    CVector* first = CPedShelterAttractor::GetDisplacement(0);
    CHECK(CPedShelterAttractor::ms_displacements.numEntries == 5);
    CHECK(first == &CPedShelterAttractor::ms_displacements.dataPtr[0]);

    CVector expected[5];
    std::srand(12345);
    for (int n = 0; n < 5;) {
        const float angle = static_cast<float>(std::rand()) *
                            4.656612873077393e-10f * 6.2831855f;
        float x = std::cos(angle);
        float y = std::sin(angle);
        const float radius = static_cast<float>(std::rand()) *
                             4.656612873077393e-10f * 2.0f;
        x *= radius;
        y *= radius;
        bool conflict = false;
        for (int i = 0; i < n; i++) {
            const float dx = expected[i].x - x;
            const float dy = expected[i].y - y;
            if (dx * dx + dy * dy + expected[i].z * expected[i].z <
                1.0f) {
                conflict = true;
                break;
            }
        }
        if (!conflict) {
            expected[n++] = CVector(x, y, 0.0f);
        }
    }
    for (int i = 0; i < 5; i++) {
        const CVector* d = CPedShelterAttractor::GetDisplacement(i);
        CHECK(d == &CPedShelterAttractor::ms_displacements.dataPtr[i]);
        CHECK(d->x == expected[i].x && d->y == expected[i].y &&
              d->z == 0.0f);
        CHECK(d->x * d->x + d->y * d->y <= 4.0f + 1e-5f);
        for (int j = i + 1; j < 5; j++) {
            const CVector& e =
                CPedShelterAttractor::ms_displacements.dataPtr[j];
            const float dx = d->x - e.x;
            const float dy = d->y - e.y;
            CHECK(dx * dx + dy * dy >= 1.0f - 1e-6f);
        }
    }
    // Second generation attempt is a no-op (table non-empty).
    std::srand(999);
    CHECK(CPedShelterAttractor::GetDisplacement(3)->x == expected[3].x);
    CHECK(CPedShelterAttractor::ms_displacements.numEntries == 5);

    // ComputeAttractPos: m_vPos + displacement, or untouched
    // when there is no effect.
    shelter.m_vPos = CVector(10.0f, 20.0f, 30.0f);
    CVector pos(-1.0f, -2.0f, -3.0f);
    shelter.ComputeAttractPos(2, pos);
    CHECK_F(pos.x, 10.0f + expected[2].x);
    CHECK_F(pos.y, 20.0f + expected[2].y);
    CHECK_F(pos.z, 30.0f);
    shelter.m_pEffect = nullptr;
    pos = CVector(-1.0f, -2.0f, -3.0f);
    shelter.ComputeAttractPos(2, pos);
    CHECK(pos.x == -1.0f && pos.y == -2.0f && pos.z == -3.0f);
    shelter.m_pEffect = &effect;

    // ComputeAttractHeading: random in [0, 2pi), slot ignored.
    float heading0 = -1.0f;
    float heading99 = -1.0f;
    std::srand(777);
    shelter.ComputeAttractHeading(0, heading0);
    std::srand(777);
    const float expectedHeading = static_cast<float>(std::rand()) *
                                  4.656612873077393e-10f * 6.2831855f;
    std::srand(777);
    shelter.ComputeAttractHeading(99, heading99);
    CHECK(heading0 == expectedHeading);
    CHECK(heading99 == expectedHeading);
    CHECK(heading0 >= 0.0f && heading0 < 6.2831855f);

    // BroadcastDeparture: nobody queued -> false.
    CHECK(!shelter.BroadcastDeparture(FakePed(0)));
    // A ped still walking cannot depart (quirk).
    shelter.m_attractPeds.Add(FakePed(3));
    shelter.m_attractPeds.Add(FakePed(4));
    CHECK(!shelter.BroadcastDeparture(FakePed(3)));
    CHECK(shelter.m_attractPeds.numEntries == 2);

    // Normal departure of the middle queued ped: arrived list
    // closes up, its task pair is dropped, both walking peds
    // get a GoTo to slot 2 (arrived count after removal).
    shelter.m_arrivedPeds.Add(FakePed(0));
    shelter.m_arrivedPeds.Add(FakePed(1));
    shelter.m_arrivedPeds.Add(FakePed(2));
    CPedTaskPair pairB{};
    pairB.m_pPed = FakePed(1);
    pairB.m_pTask = reinterpret_cast<CTask*>(pedBuf[6]);
    shelter.m_pedTaskPairs.Add(pairB);
    CPedTaskPair pairD{};
    pairD.m_pPed = FakePed(3);
    shelter.m_pedTaskPairs.Add(pairD);

    stub_goToCount = 0;
    stub_setTaskCount = 0;
    CHECK(shelter.BroadcastDeparture(FakePed(1)));
    CHECK(shelter.m_arrivedPeds.numEntries == 2);
    CHECK(shelter.m_arrivedPeds.dataPtr[0] == FakePed(0));
    CHECK(shelter.m_arrivedPeds.dataPtr[1] == FakePed(2));
    CHECK(shelter.m_pedTaskPairs.numEntries == 1);
    CHECK(shelter.m_pedTaskPairs.dataPtr[0].m_pPed == FakePed(3));
    CHECK(stub_goToCount == 2);
    CHECK(stub_setTaskCount == 2);
    CHECK(stub_setTaskPed[0] == FakePed(3));
    CHECK(stub_setTaskPed[1] == FakePed(4));
    for (int i = 0; i < 2; i++) {
        CHECK(stub_goTo[i].attractor == &shelter);
        CHECK(stub_goTo[i].slot == 2);
        CHECK(stub_goTo[i].moveState == 4);
        CHECK_F(stub_goTo[i].time, 30000.0f);
        CHECK_F(stub_goTo[i].pos.x, 10.0f + expected[2].x);
        CHECK_F(stub_goTo[i].pos.y, 20.0f + expected[2].y);
        CHECK_F(stub_goTo[i].pos.z, 30.0f);
        CHECK(stub_goTo[i].heading >= 0.0f &&
              stub_goTo[i].heading < 6.2831855f);
        std::free(stub_setTaskTask[i]);
    }

    // Departure with nobody walking: no tasks handed out.
    shelter.m_attractPeds.numEntries = 0;
    stub_goToCount = 0;
    stub_setTaskCount = 0;
    CHECK(shelter.BroadcastDeparture(FakePed(0)));
    CHECK(shelter.m_arrivedPeds.numEntries == 1);
    CHECK(shelter.m_arrivedPeds.dataPtr[0] == FakePed(2));
    CHECK(stub_goToCount == 0 && stub_setTaskCount == 0);

    // Duplicate queued ped: only the first entry is removed.
    shelter.m_arrivedPeds.Add(FakePed(2));
    CHECK(shelter.BroadcastDeparture(FakePed(2)));
    CHECK(shelter.m_arrivedPeds.numEntries == 1);
    CHECK(shelter.m_arrivedPeds.dataPtr[0] == FakePed(2));

    // Destructor runs (base dtor frees the arrays); exercised on
    // a placement object so the pool operator delete is not
    // involved.
    void* mem = std::malloc(sizeof(CPedShelterAttractor));
    CPedShelterAttractor* heap =
        ::new (mem) CPedShelterAttractor(&effect, nullptr, 4);
    heap->m_arrivedPeds.Add(FakePed(5));
    heap->~CPedShelterAttractor();
    std::free(mem);

    if (failures == 0) {
        std::printf("test_ped_shelter_attractor: all checks passed\n");
    }
    return failures == 0 ? 0 : 1;
}
