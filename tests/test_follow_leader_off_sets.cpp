// Host tests for CFollowLeaderOffSets
// (source/game/Task/FollowLeaderOffSets.cpp). The ctor has
// no externals at all (pure constant table fill, TERAMATI),
// so this test needs no stubs of any kind. No vptr asserts
// (the class has none). Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>

#include "game/Task/FollowLeaderOffSets.h"

#define CHECK(x) assert(x)

namespace {

// Expected tables, bit-exact (all zeroes are +0.0f).
const float kOffsets[8][2] = {
    {-1.0f, 1.0f},  {1.0f, 1.0f},  {0.0f, 1.0f},  {-1.0f, 0.0f},
    {1.0f, 0.0f},   {-1.0f, -1.0f}, {0.0f, -1.0f}, {1.0f, -1.0f},
};
const float kMoving[8][2] = {
    {-1.0f, 0.0f},  {1.0f, 0.0f},   {0.0f, -1.25f},
    {-1.25f, -1.25f}, {1.25f, -1.25f}, {0.0f, -2.5f},
    {-1.0f, -2.5f}, {1.0f, -2.5f},
};

void CheckTable(const CFollowLeaderOffSets& o) {
    CHECK(std::memcmp(o.m_offsets, kOffsets, sizeof(kOffsets)) == 0);
    CHECK(std::memcmp(o.m_movingOffsets, kMoving,
                      sizeof(kMoving)) == 0);
    const float scale = 1.0f;
    CHECK(std::memcmp(&o.m_fScale, &scale, sizeof(scale)) == 0);
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_* in the header).
    CHECK(sizeof(CFollowLeaderOffSets) == 0x84);
    CHECK(offsetof(CFollowLeaderOffSets, m_offsets) == 0x0);
    CHECK(offsetof(CFollowLeaderOffSets, m_movingOffsets) == 0x40);
    CHECK(offsetof(CFollowLeaderOffSets, m_fScale) == 0x80);
    CHECK(CFollowLeaderOffSets::LEFT_FRONT == 0);
    CHECK(CFollowLeaderOffSets::CENTRE_FRONT == 1);
    CHECK(CFollowLeaderOffSets::RIGHT_FRONT == 2);
    CHECK(CFollowLeaderOffSets::LEFT_CENTRE == 3);
    CHECK(CFollowLeaderOffSets::RIGHT_CENTRE == 4);
    CHECK(CFollowLeaderOffSets::LEFT_REAR == 5);
    CHECK(CFollowLeaderOffSets::CENTRE_REAR == 6);
    CHECK(CFollowLeaderOffSets::RIGHT_REAR == 7);
    CHECK(CFollowLeaderOffSets::MAX_NUM_OFFSETS == 8);

    // Poisoned storage: the ctor writes every byte, so no
    // 0xFF survives anywhere in the object.
    alignas(CFollowLeaderOffSets)
        unsigned char buf[sizeof(CFollowLeaderOffSets)];
    std::memset(buf, 0xFF, sizeof(buf));
    auto* o = new (buf) CFollowLeaderOffSets();
    CheckTable(*o);
    for (std::size_t i = 0; i < sizeof(buf); i++)
        CHECK(buf[i] != 0xFF);
    o->~CFollowLeaderOffSets();

    // Quirk, explicitly: CENTRE_FRONT/RIGHT_FRONT standing
    // offsets are swapped relative to their names.
    CFollowLeaderOffSets a;
    CheckTable(a);
    CHECK(a.m_offsets[CFollowLeaderOffSets::CENTRE_FRONT].x == 1.0f);
    CHECK(a.m_offsets[CFollowLeaderOffSets::CENTRE_FRONT].y == 1.0f);
    CHECK(a.m_offsets[CFollowLeaderOffSets::RIGHT_FRONT].x == 0.0f);
    CHECK(a.m_offsets[CFollowLeaderOffSets::RIGHT_FRONT].y == 1.0f);
    CHECK(a.m_movingOffsets[CFollowLeaderOffSets::RIGHT_FRONT].x ==
          0.0f);
    CHECK(a.m_movingOffsets[CFollowLeaderOffSets::RIGHT_FRONT].y ==
          -1.25f);
    CHECK(a.m_fScale == 1.0f);

    // No state: mutating then reconstructing in place
    // restores the exact table; a second object is identical.
    a.m_offsets[0].x = 123.0f;
    a.m_movingOffsets[7].y = -456.0f;
    a.m_fScale = 7.0f;
    a.~CFollowLeaderOffSets();
    new (&a) CFollowLeaderOffSets();
    CheckTable(a);
    CFollowLeaderOffSets b;
    CHECK(std::memcmp(&a, &b, sizeof(a)) == 0);

    std::printf("test_follow_leader_off_sets: OK\n");
    return 0;
}
