// Host tests for CMoveStateStrings (reversed, NOT verified on
// device). No externals: GetMoveStateString only loads a member
// pointer, so no stubs are needed (and no libc/std::/new/delete/
// vtable/typeinfo stubs; the class has no vptr to assert).
// Members are filled with distinct sentinel pointers so pointer
// identity proves which member each state returns.
#include "../source/game/Peds/MoveStateStrings.h"

#include <cstddef>
#include <cstdio>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

int main() {
    CHECK(sizeof(CMoveStateStrings) == 0x38);

    static const char* const kStrings[7] = {
        "none", "still", "turnl", "turnr",
        "walk", "run",   "sprint",
    };
    CMoveStateStrings stringsObj;
    stringsObj.m_sMoveStateNone = kStrings[0];
    stringsObj.m_sMoveStateStill = kStrings[1];
    stringsObj.m_sMoveStateTurnL = kStrings[2];
    stringsObj.m_sMoveStateTurnR = kStrings[3];
    stringsObj.m_sMoveStateWalk = kStrings[4];
    stringsObj.m_sMoveStateRun = kStrings[5];
    stringsObj.m_sMoveStateSprint = kStrings[6];
    auto* strings = &stringsObj;
    CHECK(offsetof(CMoveStateStrings, m_sMoveStateSprint) == 0x30);

    // In-range states map to their member (pointer identity).
    CHECK(strings->GetMoveStateString(0) == kStrings[0]);
    CHECK(strings->GetMoveStateString(1) == kStrings[1]);
    CHECK(strings->GetMoveStateString(2) == kStrings[2]);
    CHECK(strings->GetMoveStateString(3) == kStrings[3]);
    CHECK(strings->GetMoveStateString(4) == kStrings[4]);
    CHECK(strings->GetMoveStateString(6) == kStrings[5]);
    CHECK(strings->GetMoveStateString(7) == kStrings[6]);

    // Quirk: 5 (PEDMOVE_JOG) has no member and returns None.
    CHECK(strings->GetMoveStateString(5) == kStrings[0]);

    // Default: > 7 and negatives (unsigned compare) return None.
    CHECK(strings->GetMoveStateString(8) == kStrings[0]);
    CHECK(strings->GetMoveStateString(100) == kStrings[0]);
    CHECK(strings->GetMoveStateString(-1) == kStrings[0]);
    CHECK(strings->GetMoveStateString(-2147483647 - 1) ==
          kStrings[0]);

    // A null member is returned as-is, not substituted.
    stringsObj.m_sMoveStateSprint = nullptr;
    CHECK(strings->GetMoveStateString(7) == nullptr);
    CHECK(strings->GetMoveStateString(6) == kStrings[5]);

    if (failures == 0)
        std::printf("test_move_state_strings: all checks passed\n");
    return failures ? 1 : 0;
}
