// Host tests for CPedPizzaAttractor (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak (declared
// weak before their out-of-line definitions) so the real
// definitions win when they are linked in. No libc/libm/std::
// global new/delete stubs, and no vtable/typeinfo stub for
// CPedPizzaAttractor itself; the base CPedAttractor typeinfo is
// a weak data definition needed because PedPizzaAttractor.cpp
// emits the derived typeinfo (same pattern as
// test_ped_shelter_attractor.cpp). The vptr is never asserted.
#include "../source/game/Peds/PedPizzaAttractor.h"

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

// Inert base ctor: stores the arguments and zeroes the arrays,
// like the real one (which additionally derives
// m_vPos/m_vQueueDir/m_vUseDir from the effect/entity).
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

static int stub_baseDtorCalls = 0;
extern "C" WEAK void stub_CPedAttractorDtor(CPedAttractor*)
    asm("_ZN13CPedAttractorD2Ev");
extern "C" WEAK void stub_CPedAttractorDtor(CPedAttractor* self) {
    stub_baseDtorCalls++;
    std::free(self->m_pedTaskPairs.dataPtr);
    std::free(self->m_arrivedPeds.dataPtr);
    std::free(self->m_attractPeds.dataPtr);
}

// Inherited pool operator delete, referenced by the generated
// D0; the tests free through it instead of the pool.
static int stub_deleteCalls = 0;
extern "C" WEAK void stub_CPedAttractorDelete(void*)
    asm("_ZN13CPedAttractordlEPv");
extern "C" WEAK void stub_CPedAttractorDelete(void* ptr) {
    stub_deleteCalls++;
    std::free(ptr);
}

// Inherited base virtuals referenced by the pizza vtable
// (reversed in PedAttractor.cpp; weak inert stubs here, never
// called by these tests).
extern "C" WEAK bool stub_IsAtHeadOfQueue(const CPedAttractor*, CPed*)
    asm("_ZNK13CPedAttractor15IsAtHeadOfQueueEP4CPed");
extern "C" WEAK bool stub_IsAtHeadOfQueue(const CPedAttractor*, CPed*) {
    return false;
}
extern "C" WEAK void stub_ComputeAttractPos(const CPedAttractor*, int32,
                                            CVector&)
    asm("_ZNK13CPedAttractor17ComputeAttractPosEiR7CVector");
extern "C" WEAK void stub_ComputeAttractPos(const CPedAttractor*, int32,
                                            CVector&) {}
extern "C" WEAK void stub_ComputeAttractHeading(const CPedAttractor*,
                                                int32, float&)
    asm("_ZNK13CPedAttractor21ComputeAttractHeadingEiRf");
extern "C" WEAK void stub_ComputeAttractHeading(const CPedAttractor*,
                                                int32, float&) {}
extern "C" WEAK bool stub_BroadcastDeparture(CPedAttractor*, CPed*)
    asm("_ZN13CPedAttractor18BroadcastDepartureEP4CPed");
extern "C" WEAK bool stub_BroadcastDeparture(CPedAttractor*, CPed*) {
    return false;
}

int main() {
    // Static parameters (TERAMATI .rodata values).
    CHECK(CPedPizzaAttractor::ms_iMaxSlots == 5);
    CHECK_F(CPedPizzaAttractor::ms_fSpacing, 1.0f);
    CHECK_F(CPedPizzaAttractor::ms_fAchieveQueueTime, 30000.0f);
    CHECK_F(CPedPizzaAttractor::ms_fAchieveQueueShuffleTime, 3000.0f);
    CHECK_F(CPedPizzaAttractor::ms_fArriveRange, 0.2f);
    CHECK_F(CPedPizzaAttractor::ms_fHeadingRange, 0.1f);
    CHECK_F(CPedPizzaAttractor::ms_fDeltaPos, 0.1f);
    CHECK_F(CPedPizzaAttractor::ms_fDeltaHeading, 0.1f);
    CHECK_F(CPedPizzaAttractor::ms_fPizzaOrderTime, 2000.0f);
    CHECK(sizeof(CPedPizzaAttractor) == 0xD0);

    C2dEffect effect{};
    CPedPizzaAttractor pizza(&effect, nullptr, 4);
    CHECK(pizza.GetType() == 3);
    const CPedAttractor& base = pizza;
    CHECK(base.GetType() == 3);
    CHECK(pizza.m_pEffect == &effect);
    CHECK(pizza.m_pEntity == nullptr);
    CHECK(pizza.m_iMoveState == 4);
    CHECK(pizza.m_iMaxNoOfPeds == 5);
    CHECK_F(pizza.m_fSpacing, 1.0f);
    CHECK_F(pizza.m_fAchieveQueueTime, 30000.0f);
    CHECK_F(pizza.m_fAchieveQueueShuffleTime, 3000.0f);
    CHECK_F(pizza.m_fArriveRange, 0.2f);
    CHECK_F(pizza.m_fHeadingRange, 0.1f);
    CHECK_F(pizza.m_fDeltaPos, 0.1f);
    CHECK_F(pizza.m_fDeltaHeading, 0.1f);

    // Head-of-queue wait: always the 2000 ms order time,
    // independent of queue state (this is ignored in the
    // original).
    CHECK_F(pizza.GetHeadOfQueueWaitTime(), 2000.0f);
    pizza.m_arrivedPeds.Add(nullptr);
    pizza.m_attractPeds.Add(nullptr);
    CHECK_F(pizza.GetHeadOfQueueWaitTime(), 2000.0f);
    pizza.m_arrivedPeds.numEntries = 0;
    pizza.m_attractPeds.numEntries = 0;

    // Destructor runs the base dtor (arrays freed there);
    // exercised on a placement object so the pool operator
    // delete is not involved.
    void* mem = std::malloc(sizeof(CPedPizzaAttractor));
    CPedPizzaAttractor* heap =
        ::new (mem) CPedPizzaAttractor(&effect, nullptr, 4);
    heap->m_arrivedPeds.Add(nullptr);
    const int dtorBefore = stub_baseDtorCalls;
    heap->~CPedPizzaAttractor();
    CHECK(stub_baseDtorCalls == dtorBefore + 1);
    std::free(mem);

    // Deleting through the base (the generated D0) runs the
    // base dtor and the inherited operator delete exactly once.
    mem = std::malloc(sizeof(CPedPizzaAttractor));
    CPedAttractor* poly =
        ::new (mem) CPedPizzaAttractor(&effect, nullptr, 4);
    const int deleteBefore = stub_deleteCalls;
    delete poly;
    CHECK(stub_baseDtorCalls == dtorBefore + 2);
    CHECK(stub_deleteCalls == deleteBefore + 1);

    if (failures == 0) {
        std::printf("test_ped_pizza_attractor: all checks passed\n");
    }
    return failures == 0 ? 0 : 1;
}
