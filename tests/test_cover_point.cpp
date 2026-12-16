// Host tests for CCoverPoint (source/game/Core/CoverPoint.cpp).
// Recording fakes for the two externals; both are already
// reversed (CEntity::RegisterReference/CleanUpOldReference in
// Core/Entity.cpp), so their stubs are weak, declared up front
// and defined out-of-line, and the real definitions win when
// linked into gtarev. No libc/libm/std:: or global
// new/delete/vtable/typeinfo stubs. Reversed != verified:
// these tests pin the behaviour read from the disassembly
// (0x5D676C/0x5D6800/0x5D6B48), not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "game/Core/CoverPoint.h"

#define WEAK __attribute__((weak))
static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

// Fake peds: only their addresses are ever compared.
alignas(16) char g_pedA[16];
alignas(16) char g_pedB[16];
alignas(16) char g_pedC[16];
CPed* PedA() { return reinterpret_cast<CPed*>(g_pedA); }
CPed* PedB() { return reinterpret_cast<CPed*>(g_pedB); }
CPed* PedC() { return reinterpret_cast<CPed*>(g_pedC); }

struct Call {
    void* entity;
    void** slot;
    void* slotValue; // *slot at call time (store/clear order)
};
Call g_registerCalls[8];
int g_registerCount = 0;
Call g_cleanUpCalls[8];
int g_cleanUpCount = 0;

void ResetCalls() {
    g_registerCount = 0;
    g_cleanUpCount = 0;
}

CCoverPoint Point(int8 type, CPed* slot0, CPed* slot1) {
    CCoverPoint point;
    std::memset(static_cast<void*>(&point), 0, sizeof(point));
    point.m_Type = type;
    point.m_Usage = 7;
    point.m_CoverDirection = 200;
    point.m_Coors = CVector(1.0f, 2.0f, 3.0f);
    point.m_pPedsUsingThisCover[0] = slot0;
    point.m_pPedsUsingThisCover[1] = slot1;
    return point;
}

} // namespace

// --- Weak stubs for reversed externals (real ones win) -------
WEAK void StubRegisterReference(void* entity, void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void StubRegisterReference(void* entity, void** slot) {
    if (g_registerCount < 8)
        g_registerCalls[g_registerCount] = {entity, slot, *slot};
    ++g_registerCount;
}
WEAK void StubCleanUpOldReference(void* entity, void** slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void StubCleanUpOldReference(void* entity, void** slot) {
    if (g_cleanUpCount < 8)
        g_cleanUpCalls[g_cleanUpCount] = {entity, slot, *slot};
    ++g_cleanUpCount;
}

int main() {
    CHECK(sizeof(CCoverPoint) == 0x28);
    CHECK(offsetof(CCoverPoint, m_pPedsUsingThisCover) == 0x18);

    // CanAccomodateAnotherPed: full type x slot table.
    // Type 0 never; non-2 (incl. negative) iff slot 0 empty;
    // type 2 empty slot 0 yes, occupied slot 0 inverted:
    // A/null false, A/B (full) true -- the quirk.
    const struct {
        int8 type;
        CPed* slot0;
        CPed* slot1;
        bool expect;
    } table[] = {
        {0, nullptr, nullptr, false}, {0, PedA(), nullptr, false},
        {0, nullptr, PedB(), false},  {0, PedA(), PedB(), false},
        {1, nullptr, nullptr, true},  {1, PedA(), nullptr, false},
        {1, nullptr, PedB(), true},   {1, PedA(), PedB(), false},
        {3, nullptr, nullptr, true},  {3, PedA(), PedB(), false},
        {-1, nullptr, PedB(), true},  {-1, PedA(), nullptr, false},
        {2, nullptr, nullptr, true},  {2, nullptr, PedB(), true},
        {2, PedA(), nullptr, false},  {2, PedA(), PedB(), true},
    };
    for (const auto& row : table) {
        CCoverPoint point = Point(row.type, row.slot0, row.slot1);
        CHECK(point.CanAccomodateAnotherPed() == row.expect);
        // Pure query: nothing mutated.
        CHECK(point.m_pPedsUsingThisCover[0] == row.slot0);
        CHECK(point.m_pPedsUsingThisCover[1] == row.slot1);
    }

    // Reserve into empty point: slot 0, stored before
    // RegisterReference(ped, &slot0).
    {
        CCoverPoint point = Point(1, nullptr, nullptr);
        ResetCalls();
        point.ReserveCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == nullptr);
        CHECK(g_registerCount == 1);
        CHECK(g_registerCalls[0].entity == PedA());
        CHECK(g_registerCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[0]));
        CHECK(g_registerCalls[0].slotValue == PedA());
        CHECK(g_cleanUpCount == 0);
        // Other fields untouched.
        CHECK(point.m_Usage == 7 && point.m_CoverDirection == 200);
        CHECK(point.m_Coors.x == 1.0f && point.m_Coors.z == 3.0f);
    }

    // Reserve second ped: slot 1.
    {
        CCoverPoint point = Point(2, PedA(), nullptr);
        ResetCalls();
        point.ReserveCoverPointForPed(PedB());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == PedB());
        CHECK(g_registerCount == 1);
        CHECK(g_registerCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[1]));
        CHECK(g_registerCalls[0].slotValue == PedB());
    }

    // Reserve when full of other peds: silent no-op.
    {
        CCoverPoint point = Point(2, PedA(), PedB());
        ResetCalls();
        point.ReserveCoverPointForPed(PedC());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == PedB());
        CHECK(g_registerCount == 0);
    }

    // Reserve a ped already in slot 0 (or both): no-op, no
    // second RegisterReference.
    for (CPed* slot1 : {static_cast<CPed*>(nullptr), PedB(), PedA()}) {
        CCoverPoint point = Point(1, PedA(), slot1);
        ResetCalls();
        point.ReserveCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == slot1);
        CHECK(g_registerCount == 0);
    }

    // Quirk: ped only in slot 1 with slot 0 empty is
    // duplicated into slot 0 (emptiness tested before the
    // slot-1 identity check), with a second RegisterReference.
    {
        CCoverPoint point = Point(2, nullptr, PedA());
        ResetCalls();
        point.ReserveCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == PedA());
        CHECK(g_registerCount == 1);
        CHECK(g_registerCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[0]));
    }

    // Reserve a different ped with only slot 1 taken: slot 0.
    {
        CCoverPoint point = Point(1, nullptr, PedA());
        ResetCalls();
        point.ReserveCoverPointForPed(PedB());
        CHECK(point.m_pPedsUsingThisCover[0] == PedB());
        CHECK(point.m_pPedsUsingThisCover[1] == PedA());
        CHECK(g_registerCount == 1);
    }

    // Null ped is never stored and never registered: it
    // equals the first empty slot and returns there.
    for (const auto& slots :
         {Point(1, nullptr, nullptr), Point(1, PedA(), nullptr),
          Point(1, PedA(), PedB())}) {
        CCoverPoint point = slots;
        ResetCalls();
        point.ReserveCoverPointForPed(nullptr);
        CHECK(point.m_pPedsUsingThisCover[0] ==
              slots.m_pPedsUsingThisCover[0]);
        CHECK(point.m_pPedsUsingThisCover[1] ==
              slots.m_pPedsUsingThisCover[1]);
        CHECK(g_registerCount == 0);
    }

    // Release slot 0: cleanup (slot still holds the ped)
    // before clearing; slot 1 untouched.
    {
        CCoverPoint point = Point(1, PedA(), PedB());
        ResetCalls();
        point.ReleaseCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == nullptr);
        CHECK(point.m_pPedsUsingThisCover[1] == PedB());
        CHECK(g_cleanUpCount == 1);
        CHECK(g_cleanUpCalls[0].entity == PedA());
        CHECK(g_cleanUpCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[0]));
        CHECK(g_cleanUpCalls[0].slotValue == PedA());
        CHECK(g_registerCount == 0);
    }

    // Release slot 1 only, and slot 1 with slot 0 empty.
    {
        CCoverPoint point = Point(1, PedA(), PedB());
        ResetCalls();
        point.ReleaseCoverPointForPed(PedB());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == nullptr);
        CHECK(g_cleanUpCount == 1);
        CHECK(g_cleanUpCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[1]));
    }
    {
        CCoverPoint point = Point(1, nullptr, PedA());
        ResetCalls();
        point.ReleaseCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == nullptr);
        CHECK(point.m_pPedsUsingThisCover[1] == nullptr);
        CHECK(g_cleanUpCount == 1);
    }

    // Duplicated ped: both slots cleaned up (slot 0 first)
    // and cleared -- no early exit.
    {
        CCoverPoint point = Point(2, PedA(), PedA());
        ResetCalls();
        point.ReleaseCoverPointForPed(PedA());
        CHECK(point.m_pPedsUsingThisCover[0] == nullptr);
        CHECK(point.m_pPedsUsingThisCover[1] == nullptr);
        CHECK(g_cleanUpCount == 2);
        CHECK(g_cleanUpCalls[0].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[0]));
        CHECK(g_cleanUpCalls[1].slot ==
              reinterpret_cast<void**>(
                  &point.m_pPedsUsingThisCover[1]));
        CHECK(g_cleanUpCalls[0].slotValue == PedA());
        CHECK(g_cleanUpCalls[1].slotValue == PedA());
    }

    // Release a ped that holds neither slot: no-op.
    {
        CCoverPoint point = Point(1, PedA(), PedB());
        ResetCalls();
        point.ReleaseCoverPointForPed(PedC());
        CHECK(point.m_pPedsUsingThisCover[0] == PedA());
        CHECK(point.m_pPedsUsingThisCover[1] == PedB());
        CHECK(g_cleanUpCount == 0);
    }

    // Release null: empty slots match but skip cleanup;
    // occupied slots are untouched.
    for (const auto& slots :
         {Point(1, nullptr, nullptr), Point(1, PedA(), nullptr),
          Point(1, nullptr, PedB())}) {
        CCoverPoint point = slots;
        ResetCalls();
        point.ReleaseCoverPointForPed(nullptr);
        CHECK(point.m_pPedsUsingThisCover[0] ==
              slots.m_pPedsUsingThisCover[0]);
        CHECK(point.m_pPedsUsingThisCover[1] ==
              slots.m_pPedsUsingThisCover[1]);
        CHECK(g_cleanUpCount == 0);
    }

    if (failures == 0)
        std::printf("test_cover_point: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
