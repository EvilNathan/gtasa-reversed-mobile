// Host tests for CAcquaintance (reversed, NOT verified on
// device). The class has no external dependencies, so no
// stubs are needed at all. Out-of-range slot behaviour is
// exercised only inside a padded fixture so the unchecked
// indexing stays within owned memory.
#undef NDEBUG
#include "../source/game/Peds/Acquaintance.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

static CAcquaintance make(uint32 a, uint32 b, uint32 c, uint32 d,
                          uint32 e) {
    CAcquaintance acq;
    acq.m_nAcquaintances[0] = a;
    acq.m_nAcquaintances[1] = b;
    acq.m_nAcquaintances[2] = c;
    acq.m_nAcquaintances[3] = d;
    acq.m_nAcquaintances[4] = e;
    return acq;
}

static bool eq(const CAcquaintance& acq, uint32 a, uint32 b,
               uint32 c, uint32 d, uint32 e) {
    return acq.m_nAcquaintances[0] == a &&
           acq.m_nAcquaintances[1] == b &&
           acq.m_nAcquaintances[2] == c &&
           acq.m_nAcquaintances[3] == d &&
           acq.m_nAcquaintances[4] == e;
}

int main() {
    CHECK(sizeof(CAcquaintance) == 0x14);

    // Set/Get/Clear round trip per slot, other slots untouched.
    {
        CAcquaintance acq = make(0, 0, 0, 0, 0);
        for (int32 i = 0; i < 5; ++i)
            acq.SetAcquaintances(i, 0x10u << i);
        for (int32 i = 0; i < 5; ++i)
            CHECK(acq.GetAcquaintances(i) == (0x10u << i));
        const CAcquaintance& cref = acq;
        CHECK(cref.GetAcquaintances(4) == 0x100u);
        acq.SetAcquaintances(2, 0xFFFFFFFFu); // overwrite, not OR
        CHECK(acq.GetAcquaintances(2) == 0xFFFFFFFFu);
        acq.ClearAcquaintances(2);
        CHECK(eq(acq, 0x10, 0x20, 0, 0x80, 0x100));
        acq.ClearAcquaintances(2); // clearing zero stays zero
        CHECK(acq.GetAcquaintances(2) == 0);
    }

    // SetAsAcquaintance: sets in target, clears from all others.
    {
        CAcquaintance acq = make(0xFF, 0x0F, 0xF0, 0x00, 0xFF);
        acq.SetAsAcquaintance(3, 0x0F);
        CHECK(eq(acq, 0xF0, 0x00, 0xF0, 0x0F, 0xF0));
        // Target slot 0 and slot 4 (unroll edges).
        acq.SetAsAcquaintance(0, 0x01);
        CHECK(eq(acq, 0xF1, 0x00, 0xF0, 0x0E, 0xF0));
        acq.SetAsAcquaintance(4, 0x02);
        CHECK(eq(acq, 0xF1, 0x00, 0xF0, 0x0C, 0xF2));
    }

    // Quirk: ANY overlap with the target slot (even partial)
    // makes the whole call a no-op -- remaining bits are not
    // set and other slots keep theirs.
    {
        CAcquaintance acq = make(0x01, 0x06, 0x06, 0x06, 0x06);
        acq.SetAsAcquaintance(0, 0x03); // 0x01 overlaps, 0x02 new
        CHECK(eq(acq, 0x01, 0x06, 0x06, 0x06, 0x06));
        acq.SetAsAcquaintance(0, 0x01); // full overlap
        CHECK(eq(acq, 0x01, 0x06, 0x06, 0x06, 0x06));
        acq.SetAsAcquaintance(0, 0); // zero flag: no overlap,
        // sets nothing, clears nothing from others
        CHECK(eq(acq, 0x01, 0x06, 0x06, 0x06, 0x06));
    }

    // ClearAsAcquaintance: clears only the given bits in the
    // given slot; no overlap / zero flag change nothing.
    {
        CAcquaintance acq = make(0xFF, 0xFF, 0, 0, 0);
        acq.ClearAsAcquaintance(0, 0x0F);
        CHECK(eq(acq, 0xF0, 0xFF, 0, 0, 0));
        acq.ClearAsAcquaintance(0, 0x0F); // already clear
        CHECK(eq(acq, 0xF0, 0xFF, 0, 0, 0));
        acq.ClearAsAcquaintance(1, 0);
        CHECK(eq(acq, 0xF0, 0xFF, 0, 0, 0));
        acq.ClearAsAcquaintance(1, 0xFFFFFFFFu);
        CHECK(eq(acq, 0xF0, 0, 0, 0, 0));
    }

    // No bounds check (quirk): out-of-range slots index past
    // the object. Fixture pads both sides so this stays in
    // owned memory; slot 5 writes one past, slot -1 one before,
    // and SetAsAcquaintance with an out-of-range target clears
    // the bits from all five real slots.
    {
        struct Padded {
            uint32 before;
            CAcquaintance acq;
            uint32 after;
        };
        Padded p;
        p.before = 0xAAAA;
        p.after = 0xBBBB;
        p.acq = make(0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
        p.acq.SetAcquaintances(5, 0x1234);
        CHECK(p.after == 0x1234);
        CHECK(p.acq.GetAcquaintances(5) == 0x1234);
        p.acq.SetAcquaintances(-1, 0x5678);
        CHECK(p.before == 0x5678);
        p.acq.ClearAcquaintances(5);
        CHECK(p.after == 0);
        p.acq.SetAsAcquaintance(5, 0x0F); // target past the end
        CHECK(p.after == 0x0F);
        CHECK(eq(p.acq, 0xF0, 0xF0, 0xF0, 0xF0, 0xF0));
        p.acq.ClearAsAcquaintance(-1, 0x00FF);
        CHECK(p.before == 0x5600);
    }

    if (failures == 0)
        std::printf("test_acquaintance: all checks passed\n");
    return failures ? 1 : 0;
}
