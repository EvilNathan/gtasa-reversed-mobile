// CAcquaintance bodies -- reversed from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT verified on
// device. All behaviour below is TERAMATI unless noted.
// No external calls in any of the 5 functions.

#include "Acquaintance.h"

// 0x5C0788. Single unchecked store: str w2, [x0, w1, sxtw #2].
// No bounds check (quirk preserved).
void CAcquaintance::SetAcquaintances(int32 acquaintance,
                                     uint32 flag) {
    m_nAcquaintances[acquaintance] = flag;
}

// 0x5C0940. Single unchecked load: ldr w0, [x0, w1, sxtw #2].
uint32 CAcquaintance::GetAcquaintances(int32 acquaintance) const {
    return m_nAcquaintances[acquaintance];
}

// 0x5C0948. If ANY bit of flag already overlaps the target
// slot the whole call returns without changing anything
// (partial overlap included -- quirk preserved). Otherwise
// the bits are set in the target slot and cleared from every
// other slot 0..4 (the original unrolls the five slots and
// skips the target; an out-of-range target therefore clears
// the bits from all five slots after writing out of bounds).
// Each other slot is only stored when its overlap is
// non-zero (conditional store, as in the original).
void CAcquaintance::SetAsAcquaintance(int32 acquaintance,
                                      uint32 flag) {
    if (m_nAcquaintances[acquaintance] & flag)
        return;
    m_nAcquaintances[acquaintance] |= flag;
    for (int32 i = 0; i < 5; ++i) {
        if (i != acquaintance && (m_nAcquaintances[i] & flag))
            m_nAcquaintances[i] &= ~flag;
    }
}

// 0x5C09F0. Conditional clear: stores only when the overlap
// is non-zero. No bounds check.
void CAcquaintance::ClearAsAcquaintance(int32 acquaintance,
                                        uint32 flag) {
    if (m_nAcquaintances[acquaintance] & flag)
        m_nAcquaintances[acquaintance] &= ~flag;
}

// 0x5C0A0C. Single unchecked zero store:
// str wzr, [x0, w1, sxtw #2].
void CAcquaintance::ClearAcquaintances(int32 acquaintance) {
    m_nAcquaintances[acquaintance] = 0;
}
