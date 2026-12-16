#include "MoveStateStrings.h"

// CMoveStateStrings::GetMoveStateString — 0x5A5808, size 112.
// TERAMATI: cmp w1,#7 / b.hi default (unsigned, so negatives
// also default); jump table 0x75D3F8 maps 0->+0x00, 1->+0x08,
// 2->+0x10, 3->+0x18, 4->+0x20, 5->+0x00, 6->+0x28, 7->+0x30;
// default loads +0x00. Case 5 (PEDMOVE_JOG) has no member and
// returns the None string — quirk preserved.
const char* CMoveStateStrings::GetMoveStateString(
    const int moveState) {
    switch (moveState) {
    case 1:
        return m_sMoveStateStill;
    case 2:
        return m_sMoveStateTurnL;
    case 3:
        return m_sMoveStateTurnR;
    case 4:
        return m_sMoveStateWalk;
    case 6:
        return m_sMoveStateRun;
    case 7:
        return m_sMoveStateSprint;
    case 0:
    default:
        return m_sMoveStateNone;
    }
}
