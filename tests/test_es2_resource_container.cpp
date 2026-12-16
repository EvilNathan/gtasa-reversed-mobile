// Host tests for ES2ResourceContainer (reversed, not
// device-verified). Link with ES2ResourceContainer.cpp only:
// the class has no unreversed externals (rand/malloc/memcpy/
// free are real libc), so no stubs are needed at all. The
// pure-virtual DeleteResource is implemented by the test
// subclass below, recording every destroyed id. No vptr
// asserts.

#undef NDEBUG

#include "../source/game/Renderer/ES2ResourceContainer.h"

#include <cstdio>
#include <cstdlib>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

namespace {

struct TestPool : ES2ResourceContainer {
    std::vector<uint32> deleted;
    std::vector<uint32>* deletedSink = nullptr;

    explicit TestPool(uint32 maxUnusedSize)
        : ES2ResourceContainer(maxUnusedSize) {}

    void DeleteResource(uint32 id) override {
        deleted.push_back(id);
        if (deletedSink)
            deletedSink->push_back(id);
    }

    uint32 Count() const { return availableResources.numEntries; }
    uint32 Capacity() const {
        return availableResources.numAlloced;
    }
    int32 CurSize() const { return curSize; }
    int32 MaxUnusedSize() const { return maxUnusedSize; }
    ES2Resource Entry(uint32 i) const {
        return availableResources.dataPtr[i];
    }
};

bool Contains(const std::vector<uint32>& v, uint32 value) {
    for (uint32 x : v)
        if (x == value)
            return true;
    return false;
}

} // namespace

int main() {
    // Ctor state + empty pool.
    {
        TestPool pool(1000);
        CHECK(pool.Count() == 0);
        CHECK(pool.Capacity() == 0);
        CHECK(pool.CurSize() == 0);
        CHECK(pool.MaxUnusedSize() == 1000);
        CHECK(pool.GetResource(100) == 0);
        CHECK(pool.deleted.empty());
    }

    // Exact match wins over an earlier in-range entry, and
    // removal swap-fills from the last entry.
    {
        TestPool pool(1000); // threshold 250
        pool.PutResource(11, 100);
        pool.PutResource(12, 200);
        pool.PutResource(13, 50);
        CHECK(pool.Count() == 3);
        CHECK(pool.CurSize() == 350);
        // 100 is within (60, 90]? No: 100 > 90, 50 <= 60.
        CHECK(pool.GetResource(60) == 0);
        CHECK(pool.Count() == 3);
        // Exact 200 found past the first entry.
        CHECK(pool.GetResource(200) == 12);
        CHECK(pool.Count() == 2);
        CHECK(pool.CurSize() == 150);
        CHECK(pool.Entry(1).id == 13); // swapped from last
        CHECK(pool.Entry(1).resourceSize == 50);
        // In-range: 50 in (40, 60], curSize drops by 50.
        CHECK(pool.GetResource(40) == 13);
        CHECK(pool.CurSize() == 100);
        CHECK(pool.GetResource(100) == 11);
        CHECK(pool.CurSize() == 0);
        CHECK(pool.Count() == 0);
        CHECK(pool.deleted.empty());
    }

    // In-range boundary: entry == 3*size/2 accepted, +1 not.
    {
        TestPool pool(100000);
        pool.PutResource(21, 151);
        CHECK(pool.GetResource(100) == 0); // limit 150
        pool.PutResource(22, 150);
        CHECK(pool.GetResource(100) == 22);
        CHECK(pool.CurSize() == 151);
    }

    // Oversize PutResource deletes immediately, including
    // exactly at maxUnusedSize/4; one below is pooled.
    {
        TestPool pool(1000); // threshold 250
        pool.PutResource(31, 250);
        pool.PutResource(32, 100000);
        CHECK(pool.deleted.size() == 2);
        CHECK(pool.deleted[0] == 31);
        CHECK(pool.deleted[1] == 32);
        CHECK(pool.Count() == 0);
        CHECK(pool.CurSize() == 0);
        pool.PutResource(33, 249);
        CHECK(pool.Count() == 1);
        CHECK(pool.CurSize() == 249);
    }

    // Zero size is pooled and handed back by exact match.
    {
        TestPool pool(1000);
        pool.PutResource(41, 0);
        CHECK(pool.Count() == 1);
        CHECK(pool.GetResource(0) == 41);
        CHECK(pool.CurSize() == 0);
    }

    // maxUnusedSize stored signed: 0xFFFFFFFF -> -1, /4 == 0,
    // so even size 0 is deleted immediately.
    {
        TestPool pool(0xFFFFFFFFu);
        CHECK(pool.MaxUnusedSize() == -1);
        pool.PutResource(51, 0);
        CHECK(pool.deleted.size() == 1);
        CHECK(pool.deleted[0] == 51);
        CHECK(pool.Count() == 0);
    }

    // Random eviction: exactly one victim to get back under
    // budget, the rest (plus the new entry) stay pooled.
    {
        std::srand(12345);
        TestPool pool(400); // threshold 100
        pool.PutResource(1, 90);
        pool.PutResource(2, 90);
        pool.PutResource(3, 90);
        pool.PutResource(4, 90);
        CHECK(pool.CurSize() == 360);
        CHECK(pool.deleted.empty());
        pool.PutResource(5, 90); // 450 > 400: evict one
        CHECK(pool.deleted.size() == 1);
        CHECK(pool.deleted[0] >= 1 && pool.deleted[0] <= 4);
        CHECK(pool.Count() == 4);
        CHECK(pool.CurSize() == 360);
        std::vector<uint32> drained;
        for (int i = 0; i < 4; ++i) {
            const uint32 id = pool.GetResource(90);
            CHECK(id != 0);
            CHECK(!Contains(drained, id));
            CHECK(id != pool.deleted[0]);
            drained.push_back(id);
        }
        CHECK(Contains(drained, 5));
        CHECK(pool.GetResource(90) == 0);
        CHECK(pool.CurSize() == 0);
    }

    // Eviction loop arithmetic, including a possible second
    // victim when the first one freed less than the new
    // entry's size.
    {
        std::srand(999);
        TestPool pool(400); // threshold 100
        pool.PutResource(61, 99);
        pool.PutResource(62, 99);
        pool.PutResource(63, 99);
        pool.PutResource(64, 99); // curSize 396, count 4
        // Put 99: 396+99=495 > 400, evict one (curSize 297);
        // 297+99=396 <= 400, stop. Exactly 1 victim.
        pool.PutResource(65, 99);
        CHECK(pool.deleted.size() == 1);
        CHECK(pool.Count() == 4);
        CHECK(pool.CurSize() == 396);
        // Put another 99 with a smaller budget would need
        // more victims; instead verify a fresh pool where
        // two evictions are forced: max 300, threshold 75,
        // entries 74 x4 = 296, put 74: 370 > 300, evict
        // (222), 222+74=296 <= 300 stop -- still one. Use
        // max 200, threshold 50, entries 49 x4 = 196, put
        // 49: 245 > 200, evict (147), 147+49=196 <= 200.
        // In general one eviction of an entry >= size always
        // suffices when curSize <= maxUnusedSize held before;
        // multi-eviction needs a victim smaller than size:
        TestPool pool2(1000); // threshold 250
        pool2.PutResource(66, 240);
        pool2.PutResource(67, 240);
        pool2.PutResource(68, 240);
        pool2.PutResource(69, 240); // curSize 960
        pool2.PutResource(70, 10);  // 970 <= 1000, pooled
        // Put 249: 970+10+249 = 1229 > 1000. Victims are
        // 240/240/240/240/10; worst case first victim is
        // the 10 (curSize 970, 970+249 > 1000, evict again),
        // best case one 240 suffices (740+249=989 <= 1000).
        // So 1 or 2 victims, final curSize 989 or 979.
        pool2.PutResource(71, 249);
        CHECK(pool2.deleted.size() == 1 ||
              pool2.deleted.size() == 2);
        CHECK(pool2.CurSize() == 989 || pool2.CurSize() == 979);
        CHECK(pool2.Count() == 6 - pool2.deleted.size());
    }

    // Cleanup deletes in array order, zeroes curSize/count,
    // retains capacity, and the pool is reusable afterwards.
    {
        TestPool pool(100000);
        pool.PutResource(71, 10);
        pool.PutResource(72, 20);
        pool.PutResource(73, 30);
        const uint32 capacity = pool.Capacity();
        CHECK(capacity >= 3);
        pool.Cleanup();
        CHECK(pool.deleted.size() == 3);
        CHECK(pool.deleted[0] == 71);
        CHECK(pool.deleted[1] == 72);
        CHECK(pool.deleted[2] == 73);
        CHECK(pool.Count() == 0);
        CHECK(pool.CurSize() == 0);
        CHECK(pool.Capacity() == capacity);
        pool.PutResource(74, 10);
        CHECK(pool.GetResource(10) == 74);
        pool.Cleanup(); // empty: no-op
        CHECK(pool.deleted.size() == 3);
    }

    // OSArray growth: capacities 4, 9, 16 at counts 1, 5, 10.
    {
        TestPool pool(1000000);
        for (uint32 i = 0; i < 10; ++i) {
            pool.PutResource(100 + i, 10);
            if (i == 0)
                CHECK(pool.Capacity() == 4);
            if (i == 4)
                CHECK(pool.Capacity() == 9);
            if (i == 9)
                CHECK(pool.Capacity() == 16);
        }
        CHECK(pool.Count() == 10);
        CHECK(pool.CurSize() == 100);
    }

    // Dtor frees storage only: pooled ids are NOT deleted.
    {
        std::vector<uint32> sink;
        {
            TestPool pool(1000);
            pool.deletedSink = &sink;
            pool.PutResource(81, 10);
            pool.PutResource(82, 20);
        }
        CHECK(sink.empty());
    }

    if (failures == 0)
        std::printf("test_es2_resource_container: all passed\n");
    return failures ? 1 : 0;
}
