// Host tests for CDecision (reversed, NOT verified on device).
// No stubs: the only external is libc rand(), which is not
// stubbed, so random-pick cases are chosen to be deterministic
// for any rand() in [0, RAND_MAX] (single candidate, preferred
// task, or outcome-in-a-set). Exact weighted boundaries are
// BELUM TERBUKTI on host.
#include "../source/game/Peds/Decision.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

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

// One eligible row (task 42, prob column 0 = 100, bool[0] true),
// everything else default; outputs preset to junk.
static void Decide(const CDecision& d, int32 source, bool veh,
                   int32 a, int32 b, int32 c, int32 pref,
                   int16& task, int16& facial) {
    task = 777;
    facial = 888;
    d.MakeDecision(source, veh, a, b, c, pref, task, facial);
}

int main() {
    // Layout pins (also static_asserted in the header).
    CHECK(sizeof(CDecision) == 0x3C);

    // Ctor / SetDefault.
    CDecision d;
    CHECK(IsDefault(d));
    CHECK(d.HasResponse()); // -1 != 200, quirk
    d.m_tasks[0] = 5;
    d.m_probs[0][0] = 9;
    d.m_bools[0][0] = true;
    d.SetDefault();
    CHECK(IsDefault(d));

    // HasResponse: all 200 -> false, any other -> true.
    for (int i = 0; i < 6; ++i)
        d.m_tasks[i] = 200;
    CHECK(!d.HasResponse());
    d.m_tasks[5] = 201;
    CHECK(d.HasResponse());

    // Set: row sum 100 -> denominator 1, values kept (truncated);
    // four 100s -> denominator 2, halved; sum 255 -> denom 2;
    // negative prob counts 0 toward the sum and stores wrapped.
    // 4th argument is never read: pass nullptr.
    {
        int32 tasks[6] = {10, 11, 12, 13, 14, 15};
        float probs[6][4] = {
            {60.9f, 40.0f, 0.0f, 0.0f},
            {100.0f, 100.0f, 100.0f, 100.0f},
            {255.0f, 0.0f, 0.0f, 0.0f},
            {-5.0f, 10.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 0.0f, 0.0f},
            {254.0f, 0.0f, 0.0f, 0.0f},
        };
        int32 bools[6][2] = {{1, 0}, {0, -3}, {2, 2},
                             {0, 0}, {1, 1}, {0, 1}};
        CDecision s;
        s.Set(tasks, probs, bools, nullptr);
        for (int i = 0; i < 6; ++i)
            CHECK(s.m_tasks[i] == tasks[i]);
        CHECK(s.m_probs[0][0] == 60 && s.m_probs[0][1] == 40);
        CHECK(s.m_probs[1][0] == 50 && s.m_probs[1][3] == 50);
        CHECK(s.m_probs[2][0] == 127); // 255/2 truncated
        CHECK(s.m_probs[3][0] == 251); // -5 wraps
        CHECK(s.m_probs[3][1] == 10);
        CHECK(s.m_probs[5][0] == 254); // sum 254 -> denom 1
        CHECK(s.m_bools[0][0] && !s.m_bools[0][1]);
        CHECK(!s.m_bools[1][0] && s.m_bools[1][1]);
        CHECK(s.m_bools[2][0] && s.m_bools[2][1]);
    }

    // Add: first fully-empty slot; -1 task with nonzero prob is
    // skipped; byte wrap; full decision is a no-op.
    {
        CDecision a;
        float p[4] = {300.0f, -5.0f, 12.9f, 0.0f};
        int32 b[2] = {7, 0};
        a.Add(42, p, b);
        CHECK(a.m_tasks[0] == 42);
        CHECK(a.m_probs[0][0] == 44);  // 300 mod 256
        CHECK(a.m_probs[0][1] == 251);
        CHECK(a.m_probs[0][2] == 12);
        CHECK(a.m_bools[0][0] && !a.m_bools[0][1]);

        a.m_probs[1][0] = 1; // task -1 but not empty
        float p2[4] = {1.0f, 2.0f, 3.0f, 4.0f};
        int32 b2[2] = {0, 1};
        a.Add(43, p2, b2);
        CHECK(a.m_tasks[1] == -1);
        CHECK(a.m_tasks[2] == 43 && a.m_probs[2][3] == 4);
        CHECK(!a.m_bools[2][0] && a.m_bools[2][1]);

        for (int i = 0; i < 6; ++i)
            a.m_tasks[i] = 100 + i;
        a.Add(999, p2, b2); // no empty slot: silent no-op
        for (int i = 0; i < 6; ++i)
            CHECK(a.m_tasks[i] == 100 + i);
    }

    // From / operator= copy everything; operator= returns *this.
    {
        CDecision src, dst, dst2;
        for (int i = 0; i < 6; ++i) {
            src.m_tasks[i] = 1000 + i;
            for (int j = 0; j < 4; ++j)
                src.m_probs[i][j] = static_cast<uint8>(i * 4 + j);
            src.m_bools[i][0] = i % 2 == 0;
            src.m_bools[i][1] = i % 2 != 0;
        }
        dst.From(src);
        CHECK(std::memcmp(&dst, &src, sizeof(src)) == 0);
        CHECK(&(dst2 = src) == &dst2);
        CHECK(std::memcmp(&dst2, &src, sizeof(src)) == 0);
        dst2 = dst2; // self-assign
        CHECK(std::memcmp(&dst2, &src, sizeof(src)) == 0);
    }

    // MakeDecision: single candidate always picked; presets
    // overwritten, facial always -1.
    {
        CDecision m;
        m.m_tasks[2] = 42;
        m.m_probs[2][0] = 100;
        m.m_bools[2][0] = true;
        int16 task, facial;
        Decide(m, 0, false, -9, -9, -9, -1, task, facial);
        CHECK(task == 42 && facial == -1);

        // Wrong prob column / bool column -> no candidate.
        Decide(m, 1, false, -9, -9, -9, -1, task, facial);
        CHECK(task == 200 && facial == -1);
        Decide(m, 0, true, -9, -9, -9, -1, task, facial);
        CHECK(task == 200 && facial == -1);

        // Each exclude argument removes the candidate.
        Decide(m, 0, false, 42, -9, -9, -1, task, facial);
        CHECK(task == 200);
        Decide(m, 0, false, -9, 42, -9, -1, task, facial);
        CHECK(task == 200);
        Decide(m, 0, false, -9, -9, 42, -1, task, facial);
        CHECK(task == 200);

        // Preferred task present -> deterministic, even though
        // it is the only candidate; preferred absent -> random
        // still lands on the single candidate; preferred 200
        // (found in padding) falls through to random.
        Decide(m, 0, false, -9, -9, -9, 42, task, facial);
        CHECK(task == 42 && facial == -1);
        Decide(m, 0, false, -9, -9, -9, 1234, task, facial);
        CHECK(task == 42);
        Decide(m, 0, false, -9, -9, -9, 200, task, facial);
        CHECK(task == 42);
    }

    // MakeDecision: task -1 and prob 0 rows never candidates;
    // preferred beats random among several candidates; random
    // outcome is one of the candidates.
    {
        CDecision m;
        m.m_tasks[0] = -1;
        m.m_probs[0][0] = 255;
        m.m_bools[0][0] = true;
        m.m_tasks[1] = 50; // prob 0
        m.m_bools[1][0] = true;
        m.m_tasks[2] = 51;
        m.m_probs[2][0] = 10;
        m.m_bools[2][0] = true;
        m.m_tasks[3] = 52;
        m.m_probs[3][0] = 10;
        m.m_bools[3][0] = true;
        int16 task, facial;
        Decide(m, 0, false, -9, -9, -9, 52, task, facial);
        CHECK(task == 52 && facial == -1);
        Decide(m, 0, false, -9, -9, -9, -1, task, facial);
        CHECK(task == 51 || task == 52);
        CHECK(facial == -1);
        // Excluding both leaves nothing.
        Decide(m, 0, false, 51, 52, -9, 51, task, facial);
        CHECK(task == 200 && facial == -1);
    }

    // MakeDecision on a default decision: no candidate.
    {
        CDecision m;
        int16 task, facial;
        Decide(m, 0, false, -9, -9, -9, -1, task, facial);
        CHECK(task == 200 && facial == -1);
    }

    if (failures == 0)
        std::printf("all decision tests passed\n");
    return failures ? 1 : 0;
}
