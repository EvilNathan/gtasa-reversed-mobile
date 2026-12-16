// Host tests for CPedSeatAttractor (reversed, NOT verified on
// device). Already-reversed externals are stubbed weak (declared
// weak before their out-of-line definitions) so the real
// definitions win when they are linked in. No libc/libm/std::
// global new/delete stubs, and no vtable/typeinfo stub for
// CPedSeatAttractor itself; the base CPedAttractor typeinfo is
// a weak data definition needed because PedSeatAttractor.cpp
// emits the derived typeinfo (same pattern as
// test_ped_shelter_attractor.cpp). The vptr is never asserted.
#include "../source/game/Peds/PedSeatAttractor.h"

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

// Inherited base virtuals referenced by the seat vtable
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
    CHECK(CPedSeatAttractor::ms_iMaxSlots == 1);
    CHECK_F(CPedSeatAttractor::ms_fSpacing, 1.0f);
    CHECK_F(CPedSeatAttractor::ms_fAchieveQueueTime, 30000.0f);
    CHECK_F(CPedSeatAttractor::ms_fAchieveQueueShuffleTime, 3000.0f);
    CHECK_F(CPedSeatAttractor::ms_fArriveRange, 0.125f);
    CHECK_F(CPedSeatAttractor::ms_fHeadingRange, 0.1f);
    CHECK_F(CPedSeatAttractor::ms_fDeltaPos, 0.1f);
    CHECK_F(CPedSeatAttractor::ms_fDeltaHeading, 0.1f);
    CHECK(sizeof(CPedSeatAttractor) == 0xD0);

    C2dEffect effect{};
    CPedSeatAttractor seat(&effect, nullptr, 4);
    CHECK(seat.GetType() == 1);
    const CPedAttractor& base = seat;
    CHECK(base.GetType() == 1);
    CHECK(seat.m_pEffect == &effect);
    CHECK(seat.m_pEntity == nullptr);
    CHECK(seat.m_iMoveState == 4);
    CHECK(seat.m_iMaxNoOfPeds == 1);
    CHECK_F(seat.m_fSpacing, 1.0f);
    CHECK_F(seat.m_fAchieveQueueTime, 30000.0f);
    CHECK_F(seat.m_fAchieveQueueShuffleTime, 3000.0f);
    CHECK_F(seat.m_fArriveRange, 0.125f);
    CHECK_F(seat.m_fHeadingRange, 0.1f);
    CHECK_F(seat.m_fDeltaPos, 0.1f);
    CHECK_F(seat.m_fDeltaHeading, 0.1f);

    // Destructor runs the base dtor (arrays freed there);
    // exercised on a placement object so the pool operator
    // delete is not involved.
    void* mem = std::malloc(sizeof(CPedSeatAttractor));
    CPedSeatAttractor* heap =
        ::new (mem) CPedSeatAttractor(&effect, nullptr, 4);
    heap->m_arrivedPeds.Add(nullptr);
    const int dtorBefore = stub_baseDtorCalls;
    heap->~CPedSeatAttractor();
    CHECK(stub_baseDtorCalls == dtorBefore + 1);
    std::free(mem);

    // Deleting through the base (the generated D0) runs the
    // base dtor and the inherited operator delete exactly once.
    mem = std::malloc(sizeof(CPedSeatAttractor));
    CPedAttractor* poly =
        ::new (mem) CPedSeatAttractor(&effect, nullptr, 4);
    const int deleteBefore = stub_deleteCalls;
    delete poly;
    CHECK(stub_baseDtorCalls == dtorBefore + 2);
    CHECK(stub_deleteCalls == deleteBefore + 1);

    if (failures == 0) {
        std::printf("test_ped_seat_attractor: all checks passed\n");
    }
    return failures == 0 ? 0 : 1;
}
