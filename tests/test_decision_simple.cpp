// Host tests for CDecisionSimple (reversed, NOT verified on
// device). No stubs: the only external is libc rand(), which
// is not stubbed. Random-pick cases are deterministic for any
// rand() in [0, RAND_MAX]; rand() consumption is checked by
// reseeding with srand() and comparing the sequence, which
// needs no assumption about the values themselves. Exact
// weighted boundaries are BELUM TERBUKTI on host.
#undef NDEBUG
#include "../source/game/Peds/DecisionSimple.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// Outputs preset to junk; MakeDecision must overwrite both.
static void Decide(const CDecisionSimple& d, int32 preferred,
                   int16& task, int32& index) {
    task = 777;
    index = 888;
    d.MakeDecision(preferred, task, index);
}

int main() {
    CHECK(sizeof(CDecisionSimple) == 0x34);

    // Set: cumulative normalised probs, exact binary fractions.
    CDecisionSimple d;
    {
        int32 tasks[3] = {10, 11, 12};
        uint8 probs[3] = {2, 1, 1};
        d.Set(tasks, probs, 3);
        CHECK(d.m_iSize == 3);
        CHECK(d.m_tasks[0] == 10 && d.m_tasks[2] == 12);
        CHECK(d.m_probs[0] == 0.5f);
        CHECK(d.m_probs[1] == 0.75f);
        CHECK(d.m_probs[2] == 1.0f);
    }

    // Set size < 1: only m_iSize stored, arrays untouched,
    // null pointers safe (quirk).
    d.Set(nullptr, nullptr, 0);
    CHECK(d.m_iSize == 0);
    CHECK(d.m_tasks[0] == 10 && d.m_probs[0] == 0.5f);
    d.Set(nullptr, nullptr, -5);
    CHECK(d.m_iSize == -5);
    CHECK(d.m_tasks[0] == 10 && d.m_probs[2] == 1.0f);

    // Set all-zero weights: total 0 -> NaN cumulative probs.
    {
        int32 tasks[2] = {42, 43};
        uint8 probs[2] = {0, 0};
        d.Set(tasks, probs, 2);
        CHECK(std::isnan(d.m_probs[0]));
        CHECK(std::isnan(d.m_probs[1]));
        // NaN prob picks under ARM fcmp/b.le semantics (quirk):
        // first slot wins deterministically.
        int16 task;
        int32 index;
        Decide(d, -1, task, index);
        CHECK(task == 42 && index == 0);
    }

    // SetDefault: six 200s, cumulative probs all 1, size 6.
    d.SetDefault();
    CHECK(d.m_iSize == 6);
    for (int i = 0; i < 6; ++i) {
        CHECK(d.m_tasks[i] == 200);
        CHECK(d.m_probs[i] == 1.0f);
    }
    {
        int16 task;
        int32 index;
        Decide(d, -1, task, index); // r <= 1 at slot 0
        CHECK(task == 200 && index == 0);
    }

    // Preferred task: first match, deterministic, and rand()
    // is NOT consumed.
    {
        int32 tasks[3] = {10, 11, 11};
        uint8 probs[3] = {1, 1, 1};
        d.Set(tasks, probs, 3);
        std::srand(12345);
        const int expected = std::rand();
        std::srand(12345);
        int16 task;
        int32 index;
        Decide(d, 11, task, index);
        CHECK(task == 11 && index == 1);
        CHECK(std::rand() == expected);
    }

    // Preferred -1 never matches, even a -1 task; rand() IS
    // consumed and the random pick lands on slot 0 (cum 1).
    {
        int32 tasks[2] = {-1, 42};
        uint8 probs[2] = {1, 0};
        d.Set(tasks, probs, 2);
        std::srand(999);
        const int first = std::rand();
        const int second = std::rand();
        std::srand(999);
        int16 task;
        int32 index;
        Decide(d, -1, task, index);
        CHECK(task == -1 && index == 0);
        CHECK(std::rand() == second);
        (void)first;
    }

    // Preferred with low 16 bits == 200 falls through to the
    // random pick (quirk), consuming rand().
    {
        int32 tasks[2] = {65736, 42}; // 65736 & 0xFFFF == 200
        uint8 probs[2] = {1, 0};
        d.Set(tasks, probs, 2);
        std::srand(7);
        const int first = std::rand();
        const int second = std::rand();
        std::srand(7);
        int16 task;
        int32 index;
        Decide(d, 65736, task, index);
        CHECK(task == 200 && index == 0); // random pick, trunc.
        CHECK(std::rand() == second);
        (void)first;
    }

    // Preferred 200 found but random pick misses every slot:
    // task stays 200 and the found index is kept (quirk).
    {
        d.m_tasks[0] = 200;
        d.m_tasks[1] = 42;
        d.m_probs[0] = -1.0f; // r >= 0 never <= -1
        d.m_probs[1] = -1.0f;
        d.m_iSize = 2;
        int16 task;
        int32 index;
        Decide(d, 200, task, index);
        CHECK(task == 200 && index == 0);
        // Same table, preferred not found: 200 / -1.
        Decide(d, 1234, task, index);
        CHECK(task == 200 && index == -1);
    }

    // m_iSize < 1: outputs 200/-1 but rand() still consumed
    // (quirk).
    {
        d.m_iSize = 0;
        std::srand(31337);
        const int first = std::rand();
        const int second = std::rand();
        std::srand(31337);
        int16 task;
        int32 index;
        Decide(d, 42, task, index);
        CHECK(task == 200 && index == -1);
        CHECK(std::rand() == second);
        (void)first;
    }

    // Random pick truncates the task to int16.
    {
        int32 tasks[1] = {70000};
        uint8 probs[1] = {5};
        d.Set(tasks, probs, 1);
        CHECK(d.m_probs[0] == 1.0f);
        int16 task;
        int32 index;
        Decide(d, -1, task, index);
        CHECK(task == 4464 && index == 0); // 70000 & 0xFFFF
    }

    if (failures == 0)
        std::printf("test_decision_simple: all checks passed\n");
    return failures ? 1 : 0;
}
