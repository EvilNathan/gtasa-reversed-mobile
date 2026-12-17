// Host tests for IsRemovedTrack / ReplaceTrack
// (AERadioTrackManagerFree2). No device, no externals: both
// functions are pure. Expected ranges/deltas below are the
// disassembly values, checked at every boundary and over a
// full sweep so an off-by-one anywhere fails.
#undef NDEBUG
#include <cstdio>

#include "../source/game/Audio/AERadioTrackManagerFree2.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

struct Range {
    int first, last, delta;
};
constexpr Range kRanges[] = {
    {294, 300, -62},   {513, 519, 57},   {527, 533, 50},
    {848, 854, 29},    {883, 889, 35},   {932, 938, -98},
    {1118, 1124, 28},  {1152, 1157, 43}, {1301, 1314, 42},
    {1556, 1569, 49},  {1706, 1712, 28}, {1741, 1747, 27},
    {1754, 1767, 33},  {1782, 1786, 32}, {1809, 1813, -89},
};

bool ExpectedRemoved(int id) {
    for (const Range& r : kRanges)
        if (id >= r.first && id <= r.last)
            return true;
    return false;
}

} // namespace

int main() {
    // Full sweep, including negatives and past the last range.
    for (int id = -100; id <= 3000; ++id) {
        CHECK(IsRemovedTrack(id) == ExpectedRemoved(id));
        int out = -777;
        const bool replaced = ReplaceTrack(id, &out);
        if (ExpectedRemoved(id)) {
            CHECK(replaced);
            for (const Range& r : kRanges)
                if (id >= r.first && id <= r.last)
                    CHECK(out == id + r.delta);
        } else if (id == 177 || id == 669) {
            // Quirk: replaceable but not "removed".
            CHECK(replaced);
            CHECK(out == id + 1);
            CHECK(!IsRemovedTrack(id));
        } else {
            CHECK(!replaced);
            CHECK(out == -777); // untouched on failure
        }
    }

    // Boundary spot checks (first-1/first/last/last+1).
    for (const Range& r : kRanges) {
        CHECK(!IsRemovedTrack(r.first - 1) ||
              ExpectedRemoved(r.first - 1));
        CHECK(IsRemovedTrack(r.first));
        CHECK(IsRemovedTrack(r.last));
        CHECK(!IsRemovedTrack(r.last + 1) ||
              ExpectedRemoved(r.last + 1));
        int out = 0;
        CHECK(ReplaceTrack(r.first, &out) &&
              out == r.first + r.delta);
        CHECK(ReplaceTrack(r.last, &out) &&
              out == r.last + r.delta);
    }

    // Quirks: replacements landing back in a removed range.
    int out = 0;
    CHECK(ReplaceTrack(854, &out) && out == 883);
    CHECK(IsRemovedTrack(out));
    CHECK(ReplaceTrack(1124, &out) && out == 1152);
    CHECK(IsRemovedTrack(out));

    // Extreme IDs match nothing, out untouched.
    out = 42;
    CHECK(!IsRemovedTrack(-2147483647 - 1));
    CHECK(!ReplaceTrack(-2147483647 - 1, &out) && out == 42);
    CHECK(!IsRemovedTrack(2147483647));
    CHECK(!ReplaceTrack(2147483647, &out) && out == 42);

    if (failures == 0)
        std::printf("test_ae_radio_track_manager_free2: OK\n");
    return failures ? 1 : 0;
}
