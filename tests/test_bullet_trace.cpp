// Host tests for CBulletTrace::Update (reversed, not
// device-verified). The only external is
// CTimer::m_snTimeInMilliseconds, already reversed in
// Core/Timer.cpp, so its storage here is a weak stub: the
// strong definition there wins when linked together. No
// unreversed base is needed (no vtable/ctor involved).

#include "../source/game/Core/BulletTrace.h"
#include "../source/game/Core/Timer.h"

#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;

static uint8 usedByte(const CBulletTrace& t) {
    return reinterpret_cast<const uint8*>(&t.bIsUsed)[0];
}
static void setUsedByte(CBulletTrace& t, uint8 v) {
    reinterpret_cast<uint8*>(&t.bIsUsed)[0] = v;
}

static CBulletTrace makeTrace(uint32 created, uint32 life) {
    CBulletTrace t{};
    std::memset(static_cast<void*>(&t), 0xA5, sizeof(t));
    t.Start = CVector(1.0f, 2.0f, 3.0f);
    t.End = CVector(4.0f, 5.0f, 6.0f);
    t.bIsUsed = true;
    t.TimeCreated = created;
    t.LifeTime = life;
    t.Size = 0.5f;
    t.Opaqueness = 70;
    return t;
}

int main() {
    CHECK(sizeof(CBulletTrace) == 0x2C);

    // Not yet expired: elapsed < LifeTime, nothing written
    // (padding byte at +0x19 keeps the 0xA5 fill).
    CTimer::m_snTimeInMilliseconds = 1000;
    CBulletTrace t = makeTrace(900, 300);
    t.Update();
    CHECK(t.bIsUsed);
    CHECK(reinterpret_cast<uint8*>(&t)[0x19] == 0xA5);
    CHECK(t.TimeCreated == 900 && t.LifeTime == 300);
    CHECK(t.Size == 0.5f && t.Opaqueness == 70);
    CHECK(t.Start.x == 1.0f && t.End.z == 6.0f);

    // Boundary: elapsed == LifeTime already expires (>=).
    CTimer::m_snTimeInMilliseconds = 1200;
    t.Update();
    CHECK(!t.bIsUsed);
    CHECK(reinterpret_cast<uint8*>(&t)[0x19] == 0xA5);

    // Past expiry, and LifeTime == 0 expires immediately.
    t = makeTrace(900, 300);
    CTimer::m_snTimeInMilliseconds = 99999;
    t.Update();
    CHECK(!t.bIsUsed);
    t = makeTrace(5000, 0);
    CTimer::m_snTimeInMilliseconds = 5000;
    t.Update();
    CHECK(!t.bIsUsed);

    // Quirk: no bIsUsed check. A raw byte > 1 survives
    // untouched before expiry and is cleared to 0 on expiry;
    // an already-unused trace is likewise (re)cleared.
    t = makeTrace(900, 300);
    setUsedByte(t, 0x7F);
    CTimer::m_snTimeInMilliseconds = 1000;
    t.Update();
    CHECK(usedByte(t) == 0x7F);
    CTimer::m_snTimeInMilliseconds = 1200;
    t.Update();
    CHECK(usedByte(t) == 0);
    t = makeTrace(900, 300);
    t.bIsUsed = false;
    t.Update();
    CHECK(usedByte(t) == 0);

    // Unsigned wraparound: created just before 2^32, now
    // just after; elapsed is the small wrapped difference.
    t = makeTrace(0xFFFFFFF0u, 0x20u);
    CTimer::m_snTimeInMilliseconds = 0x05u; // elapsed 0x15
    t.Update();
    CHECK(t.bIsUsed);
    CTimer::m_snTimeInMilliseconds = 0x10u; // elapsed 0x20
    t.Update();
    CHECK(!t.bIsUsed);

    // TimeCreated in the future: huge unsigned elapsed
    // expires unless LifeTime is even huger.
    t = makeTrace(2000, 300);
    CTimer::m_snTimeInMilliseconds = 1000;
    t.Update();
    CHECK(!t.bIsUsed);
    t = makeTrace(2000, 0xFFFFFFFFu);
    t.Update();
    CHECK(t.bIsUsed);

    if (failures == 0)
        std::printf("test_bullet_trace: all checks passed\n");
    return failures ? 1 : 0;
}
