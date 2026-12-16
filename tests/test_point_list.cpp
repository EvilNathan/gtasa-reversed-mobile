// Host tests for CPointList (source/game/Task/PointList.cpp).
// No externals to fake: the three bodies call nothing.
// Reversed != verified.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

#include "game/Task/PointList.h"

#define CHECK(cond) assert(cond)

namespace {

bool Eq(const CVector& p, float x, float y, float z) {
    return p.x == x && p.y == y && p.z == z;
}

CPointList ListOf(std::initializer_list<CVector> points) {
    CPointList list;
    for (const CVector& p : points)
        list.AddPoint(p);
    return list;
}

void TestEmpty() {
    CPointList list = ListOf({{1, 2, 3}, {4, 5, 6}});
    for (bool& claimed : list.m_aPointHasBeenClaimed)
        claimed = true;
    list.Empty();
    CHECK(list.m_nPoints == 0);
    for (bool claimed : list.m_aPointHasBeenClaimed)
        CHECK(!claimed);
    // Points left stale (quirk TERAMATI).
    CHECK(Eq(list.m_aPoints[0], 1, 2, 3));
    CHECK(Eq(list.m_aPoints[1], 4, 5, 6));
}

void TestAddPoint() {
    CPointList list;
    list.AddPoint({1, 2, 3});
    list.AddPoint({4, 5, 6});
    CHECK(list.m_nPoints == 2);
    CHECK(Eq(list.m_aPoints[0], 1, 2, 3));
    CHECK(Eq(list.m_aPoints[1], 4, 5, 6));
    // Claimed flags untouched.
    for (bool claimed : list.m_aPointHasBeenClaimed)
        CHECK(!claimed);

    // Cap: 24 stored, the 25th silently dropped.
    CPointList full;
    for (int i = 0; i < 30; ++i)
        full.AddPoint({static_cast<float>(i), 0, 0});
    CHECK(full.m_nPoints == 24);
    CHECK(Eq(full.m_aPoints[23], 23, 0, 0));

    // Count already past the cap: no write at all.
    CPointList over = ListOf({{9, 9, 9}});
    over.m_nPoints = 100;
    over.AddPoint({7, 7, 7});
    CHECK(over.m_nPoints == 100);
    CHECK(Eq(over.m_aPoints[0], 9, 9, 9));

    // Negative count is not rejected (quirk): the slot is
    // before the object and z lands on m_nPoints, which was
    // stored first, so the count ends as z's float bits.
    alignas(16) char buf[sizeof(CPointList) + 16] = {};
    CPointList* neg = reinterpret_cast<CPointList*>(buf + 16);
    *neg = CPointList();
    neg->m_nPoints = -1;
    neg->AddPoint({1, 2, 3});
    float prefix[2];
    std::memcpy(prefix, buf + 16 - 8, sizeof(prefix));
    CHECK(prefix[0] == 1.0f && prefix[1] == 2.0f);
    std::int32_t zBits;
    const float z = 3.0f;
    std::memcpy(&zBits, &z, sizeof(zBits));
    CHECK(neg->m_nPoints == zBits);
}

void TestMergeBasic() {
    CPointList self = ListOf({{50, 50, 50}}); // `this`, unused
    CPointList a = ListOf({{0, 0, 0}});
    CPointList b = ListOf({{0.5f, 0, 0},   // double of a[0]
                           {10, 0, 0},     // kept
                           {10.5f, 0, 0},  // double of just-added
                           {20, 0, 0}});   // kept
    a.m_aPointHasBeenClaimed[0] = true;
    self.MergeListsRemovingDoubles(&a, &b);
    CHECK(a.m_nPoints == 3);
    CHECK(Eq(a.m_aPoints[1], 10, 0, 0));
    CHECK(Eq(a.m_aPoints[2], 20, 0, 0));
    // `this` and listB untouched; claimed flags untouched.
    CHECK(self.m_nPoints == 1);
    CHECK(Eq(self.m_aPoints[0], 50, 50, 50));
    CHECK(b.m_nPoints == 4);
    CHECK(a.m_aPointHasBeenClaimed[0]);
    for (bool claimed : b.m_aPointHasBeenClaimed)
        CHECK(!claimed);

    // Empty / negative listB: no-op. Empty listA takes all.
    CPointList empty;
    CPointList dst = ListOf({{1, 1, 1}});
    dst.MergeListsRemovingDoubles(&dst, &empty);
    CHECK(dst.m_nPoints == 1);
    empty.m_nPoints = -3;
    dst.MergeListsRemovingDoubles(&dst, &empty);
    CHECK(dst.m_nPoints == 1);
    CPointList fresh;
    CPointList src = ListOf({{1, 0, 0}, {5, 0, 0}});
    fresh.MergeListsRemovingDoubles(&fresh, &src);
    CHECK(fresh.m_nPoints == 2);
}

void TestMergeThreshold() {
    // Distance exactly 1.5 is kept; just under is a double.
    // 3D: (0.9, 1.2, 0) has length 1.5.
    CPointList a = ListOf({{0, 0, 0}});
    CPointList b = ListOf({{1.5f, 0, 0}, {0, 0, 1.49f}});
    a.MergeListsRemovingDoubles(&a, &b);
    CHECK(a.m_nPoints == 2);
    CHECK(Eq(a.m_aPoints[1], 1.5f, 0, 0));

    CPointList c = ListOf({{0, 0, 0}});
    CPointList d = ListOf({{0.9f, 1.2f, 0}});
    c.MergeListsRemovingDoubles(&c, &d);
    CHECK(c.m_nPoints == 2);
}

void TestMergeCapAndNaN() {
    // listA reaches 24 mid-merge: the rest of listB is
    // ignored entirely (return, not skip).
    CPointList a;
    for (int i = 0; i < 23; ++i)
        a.AddPoint({static_cast<float>(i * 10), 0, 0});
    CPointList b = ListOf({{1000, 0, 0}, {2000, 0, 0}});
    a.MergeListsRemovingDoubles(&a, &b);
    CHECK(a.m_nPoints == 24);
    CHECK(Eq(a.m_aPoints[23], 1000, 0, 0));

    // Already over the cap: nothing merged.
    CPointList over = ListOf({{0, 0, 0}});
    over.m_nPoints = 24;
    CPointList far = ListOf({{100, 0, 0}});
    over.MergeListsRemovingDoubles(&over, &far);
    CHECK(over.m_nPoints == 24);
    CHECK(Eq(over.m_aPoints[1], 0, 0, 0));

    // NaN distance is not < 1.5, so NaN points are kept and
    // a NaN in listA blocks nothing.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CPointList e = ListOf({{nan, 0, 0}});
    CPointList f = ListOf({{nan, 0, 0}, {5, 0, 0}});
    e.MergeListsRemovingDoubles(&e, &f);
    CHECK(e.m_nPoints == 3);
    CHECK(std::isnan(e.m_aPoints[1].x));
    CHECK(Eq(e.m_aPoints[2], 5, 0, 0));

    // listA == listB: every point doubles itself, no change.
    CPointList same = ListOf({{0, 0, 0}, {10, 0, 0}});
    same.MergeListsRemovingDoubles(&same, &same);
    CHECK(same.m_nPoints == 2);

    // listA == listB with a NaN point: never a double, and
    // countB is reloaded after each add, so it appends
    // copies until the > 23 check returns (quirk TERAMATI).
    CPointList nanSame = ListOf({{nan, 0, 0}});
    nanSame.MergeListsRemovingDoubles(&nanSame, &nanSame);
    CHECK(nanSame.m_nPoints == 24);
    CHECK(std::isnan(nanSame.m_aPoints[23].x));
}

void TestMergeOutOfRange() {
    // Negative listA count: inner scan skipped, point stored
    // in the slot before the object, z overwrites the count
    // (stored first), same quirk as AddPoint.
    alignas(16) char buf[sizeof(CPointList) + 16] = {};
    CPointList* a = reinterpret_cast<CPointList*>(buf + 16);
    *a = CPointList();
    a->m_nPoints = -1;
    CPointList b = ListOf({{1, 2, 3}});
    a->MergeListsRemovingDoubles(a, &b);
    float prefix[2];
    std::memcpy(prefix, buf + 16 - 8, sizeof(prefix));
    CHECK(prefix[0] == 1.0f && prefix[1] == 2.0f);
    std::int32_t zBits;
    const float z = 3.0f;
    std::memcpy(&zBits, &z, sizeof(zBits));
    CHECK(a->m_nPoints == zBits);

    // listB count past 24 reads the claimed bytes as point
    // floats (quirk): 24 doubles of a[0] are skipped, then
    // slot 24 = claimed bytes encoding (100, 0, 0) is kept.
    CPointList dst = ListOf({{0, 0, 0}});
    CPointList src;
    for (int i = 0; i < 24; ++i)
        src.AddPoint({0, 0, 0});
    src.m_nPoints = 25;
    const CVector hidden{100, 0, 0};
    std::memcpy(src.m_aPointHasBeenClaimed, &hidden,
                sizeof(hidden));
    dst.MergeListsRemovingDoubles(&dst, &src);
    CHECK(dst.m_nPoints == 2);
    CHECK(Eq(dst.m_aPoints[1], 100, 0, 0));
}

} // namespace

int main() {
    TestEmpty();
    TestAddPoint();
    TestMergeBasic();
    TestMergeThreshold();
    TestMergeCapAndNaN();
    TestMergeOutOfRange();
    std::printf("test_point_list: OK\n");
    return 0;
}
