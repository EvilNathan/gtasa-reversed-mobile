// Host tests for TrainDoor.cpp (CTrainDoor, 6 ledger
// symbols). The class has no base class and calls no
// externals besides fabs, so no stubs are needed; nothing
// here stubs libc/libm/std::, global new/delete, or any
// vtable/typeinfo (CTrainDoor has neither).
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

#include "../source/game/Vehicles/TrainDoor.h"

namespace {
int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

const float kNaN = std::numeric_limits<float>::quiet_NaN();

CTrainDoor MakeDoor(float maxTrans, float minTrans, float trans) {
    CTrainDoor door;
    door.fMaxTrans = maxTrans;
    door.fMinTrans = minTrans;
    door.bPositive = true;
    door.m_nDoorState = 0;
    door.nAxes = 2;
    door.m_fTrans = trans;
    door.m_fPrevTrans = trans;
    door.m_fTransVel = 0.0f;
    return door;
}
} // namespace

int main() {
    // Layout (DWARF door.h:33, size 0x18).
    CHECK(sizeof(CTrainDoor) == 0x18);
    CHECK(offsetof(CTrainDoor, bPositive) == 0x8);
    CHECK(offsetof(CTrainDoor, m_nDoorState) == 0x9);
    CHECK(offsetof(CTrainDoor, nAxes) == 0xA);
    CHECK(offsetof(CTrainDoor, m_fTrans) == 0xC);
    CHECK(offsetof(CTrainDoor, m_fPrevTrans) == 0x10);
    CHECK(offsetof(CTrainDoor, m_fTransVel) == 0x14);

    // Open/closed selection is by magnitude, not by name:
    // larger |limit| is open, smaller is closed.
    CTrainDoor door = MakeDoor(1.25f, 0.25f, 0.25f);
    CHECK(door.RetTranslationWhenOpen() == 1.25f);
    CHECK(door.RetTranslationWhenClosed() == 0.25f);
    CHECK(door.IsClosed());
    door.m_fTrans = 0.5f;
    CHECK(!door.IsClosed());

    // Negative open limit, closed at zero.
    door = MakeDoor(-1.2566371f, 0.0f, 0.0f);
    CHECK(door.RetTranslationWhenOpen() == -1.2566371f);
    CHECK(door.RetTranslationWhenClosed() == 0.0f);
    CHECK(door.IsClosed());

    // Swapped storage: fMinTrans carries the larger magnitude
    // and is therefore the open value (quirk).
    door = MakeDoor(0.25f, -2.0f, 0.25f);
    CHECK(door.RetTranslationWhenOpen() == -2.0f);
    CHECK(door.RetTranslationWhenClosed() == 0.25f);
    CHECK(door.IsClosed());

    // Magnitude tie: open falls back to fMaxTrans, closed to
    // fMinTrans (signs preserved).
    door = MakeDoor(-1.5f, 1.5f, 1.5f);
    CHECK(door.RetTranslationWhenOpen() == -1.5f);
    CHECK(door.RetTranslationWhenClosed() == 1.5f);
    CHECK(door.IsClosed());

    // NaN limit: the |fMin| > |fMax| comparison is false, so
    // the tie branch is taken.
    door = MakeDoor(kNaN, 0.25f, 0.25f);
    CHECK(std::isnan(door.RetTranslationWhenOpen()));
    CHECK(door.RetTranslationWhenClosed() == 0.25f);
    CHECK(door.IsClosed());
    door = MakeDoor(1.25f, kNaN, 0.0f);
    CHECK(door.RetTranslationWhenOpen() == 1.25f);
    CHECK(std::isnan(door.RetTranslationWhenClosed()));
    CHECK(!door.IsClosed());

    // IsFullyOpen: (double)|open| - 0.5 <= (double)|m_fTrans|.
    door = MakeDoor(2.0f, 0.0f, 1.5f);
    CHECK(door.IsFullyOpen()); // exact boundary
    door.m_fTrans = 1.4999f;
    CHECK(!door.IsFullyOpen());
    door.m_fTrans = -2.0f;
    CHECK(door.IsFullyOpen()); // magnitude only
    door.m_fTrans = kNaN;
    CHECK(!door.IsFullyOpen());
    // Quirk: open magnitude under 0.5 reports fully open even
    // at the closed translation.
    door = MakeDoor(0.25f, 0.0f, 0.0f);
    CHECK(door.IsClosed());
    CHECK(door.IsFullyOpen());

    // IsInUse: |prev - trans| > 0.002f, and prev is always
    // overwritten with the current translation.
    door = MakeDoor(1.25f, 0.0f, 0.0f);
    door.m_fPrevTrans = 0.002f;
    CHECK(!door.IsInUse()); // exactly at threshold
    CHECK(door.m_fPrevTrans == 0.0f);
    door.m_fPrevTrans = 0.0021f;
    CHECK(door.IsInUse());
    CHECK(door.m_fPrevTrans == 0.0f);
    CHECK(!door.IsInUse()); // settled after the update
    door.m_fTrans = 0.5f;
    CHECK(door.IsInUse());
    CHECK(door.m_fPrevTrans == 0.5f);
    // NaN delta: false, but the store still happens.
    door.m_fTrans = kNaN;
    CHECK(!door.IsInUse());
    CHECK(std::isnan(door.m_fPrevTrans));

    // Open, ratio < 1: trans = open * ratio (closed value not
    // added), prev overwritten, door state untouched.
    door = MakeDoor(1.25f, 0.25f, 0.25f);
    door.m_nDoorState = 7;
    door.Open(0.5f);
    CHECK(door.m_fTrans == 0.625f);
    CHECK(door.m_fPrevTrans == 0.25f);
    CHECK(door.m_nDoorState == 7);

    // Open, ratio >= 1: snap to full open, state = 1.
    door.Open(1.0f);
    CHECK(door.m_fTrans == 1.25f);
    CHECK(door.m_fPrevTrans == 0.625f);
    CHECK(door.m_nDoorState == 1);
    door.Open(2.5f);
    CHECK(door.m_fTrans == 1.25f);
    CHECK(door.m_nDoorState == 1);

    // Quirk: closing again does not clear the state.
    door.Open(0.0f);
    CHECK(door.m_fTrans == 0.0f);
    CHECK(door.m_nDoorState == 1);

    // Quirk: negative ratio is not clamped.
    door.Open(-0.5f);
    CHECK(door.m_fTrans == -0.625f);
    CHECK(door.m_nDoorState == 1);

    // NaN ratio fails the >= 1 test and scales (to NaN);
    // prev is still overwritten, state untouched.
    door.m_nDoorState = 3;
    door.Open(kNaN);
    CHECK(std::isnan(door.m_fTrans));
    CHECK(door.m_fPrevTrans == -0.625f);
    CHECK(door.m_nDoorState == 3);

    // Open uses the magnitude-selected value, sign included.
    door = MakeDoor(0.25f, -2.0f, 0.25f);
    door.Open(0.25f);
    CHECK(door.m_fTrans == -0.5f);
    door.Open(1.0f);
    CHECK(door.m_fTrans == -2.0f);
    CHECK(door.m_nDoorState == 1);

    if (failures == 0)
        std::printf("test_train_door: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
