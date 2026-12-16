// Host tests for CDecisionMaker (reversed, NOT verified on
// device). The only externals are the already-reversed
// CDecision constructor (C1, as called by the original) and
// CDecision::SetDefault; both are stubbed weak here so the
// real Decision.cpp bodies would win if linked, and so the
// call sequence can be recorded. The constructor stub writes
// a sentinel pattern and the SetDefault stub writes the real
// default (tasks -1, probs/bools zero, mirroring the reversed
// body), so the final state also proves SetDefault ran after
// construction. No libc/std::/new/delete/vtable/typeinfo
// stubs; no vptr is asserted (the class has none).
#include "../source/game/Peds/DecisionMaker.h"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// ---- recorded call sequence: 'C' = CDecision ctor,
// 'D' = CDecision::SetDefault, with the element pointer ----
static char callKind[164];
static const void* callThis[164];
static int callCount = 0;

static void Record(char kind, const void* self) {
    if (callCount < 164) {
        callKind[callCount] = kind;
        callThis[callCount] = self;
    }
    ++callCount;
}

__attribute__((weak)) void DecisionCtorStub(void* self)
    asm("_ZN9CDecisionC1Ev");
__attribute__((weak)) void DecisionCtorStub(void* self) {
    Record('C', self);
    std::memset(self, 0x11, sizeof(CDecision));
}

__attribute__((weak)) void DecisionSetDefaultStub(void* self)
    asm("_ZN9CDecision10SetDefaultEv");
__attribute__((weak)) void DecisionSetDefaultStub(void* self) {
    Record('D', self);
    auto* decision = static_cast<CDecision*>(self);
    for (int i = 0; i < 6; ++i)
        decision->m_tasks[i] = -1;
    std::memset(decision->m_probs, 0,
                sizeof(decision->m_probs) +
                    sizeof(decision->m_bools));
}

static bool IsDefault(const CDecision& d) {
    for (int i = 0; i < 6; ++i) {
        if (d.m_tasks[i] != -1)
            return false;
        for (int j = 0; j < 4; ++j)
            if (d.m_probs[i][j] != 0)
                return false;
        if (d.m_bools[i][0] || d.m_bools[i][1])
            return false;
    }
    return true;
}

int main() {
    // Layout pins (also static_asserted in the headers).
    CHECK(sizeof(CDecisionMaker) == 0x99C);
    CHECK(sizeof(CDecision) == 0x3C);
    CHECK(offsetof(CDecisionMaker, m_decisions) == 0x0);
    CHECK(sizeof(CDecisionMaker::m_decisions) /
              sizeof(CDecision) ==
          41);

    // Construct over junk: 41 constructor calls in element
    // order, then 41 SetDefault calls in element order (the
    // original's redundant second pass), nothing else.
    alignas(CDecisionMaker) static unsigned char raw[0x99C];
    std::memset(raw, 0xA5, sizeof(raw));
    callCount = 0;
    auto* maker = new (raw) CDecisionMaker;

    CHECK(callCount == 82);
    for (int i = 0; i < 41; ++i) {
        const void* element = &maker->m_decisions[i];
        CHECK(callKind[i] == 'C');
        CHECK(callThis[i] == element);
        CHECK(callKind[41 + i] == 'D');
        CHECK(callThis[41 + i] == element);
        // Stride/offset of each element (last at 0x960).
        CHECK(static_cast<const unsigned char*>(element) -
                  raw ==
              i * 0x3C);
        CHECK(IsDefault(maker->m_decisions[i]));
    }

    // A second, ordinary construction repeats the same
    // sequence and defaults every element.
    callCount = 0;
    CDecisionMaker second;
    CHECK(callCount == 82);
    CHECK(callKind[0] == 'C' && callKind[40] == 'C');
    CHECK(callKind[41] == 'D' && callKind[81] == 'D');
    CHECK(callThis[0] == &second.m_decisions[0]);
    CHECK(callThis[81] == &second.m_decisions[40]);
    for (int i = 0; i < 41; ++i)
        CHECK(IsDefault(second.m_decisions[i]));

    if (failures == 0)
        std::printf("test_decision_maker: all checks passed\n");
    return failures ? 1 : 0;
}
