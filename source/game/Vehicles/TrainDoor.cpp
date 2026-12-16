// CTrainDoor — see TrainDoor.h for scope/status. Bodies from
// the arm64 disassembly of the locked target build; addresses
// in the header. Status: reversed, NOT verified on device.
//
// Shared selection (TERAMATI in every ledger body): the open
// translation is whichever of fMaxTrans/fMinTrans has the
// larger magnitude, the closed translation the smaller one.
// The original compares |fMinTrans| > |fMaxTrans| and selects
// accordingly, so on an exact magnitude tie the open value is
// fMaxTrans and the closed value is fMinTrans, and with a NaN
// limit the comparison is false and the same tie branch is
// taken (open = fMaxTrans, closed = fMinTrans). The helper
// expressions below keep that operand order so tie/NaN
// behaviour matches bit for bit.

#include "TrainDoor.h"

#include <cmath>

namespace {

// Larger-magnitude limit (tie/NaN: fMaxTrans).
float OpenTranslation(const CTrainDoor& door) {
    return std::fabs(door.fMinTrans) > std::fabs(door.fMaxTrans)
               ? door.fMinTrans
               : door.fMaxTrans;
}

// Smaller-magnitude limit (tie/NaN: fMinTrans).
float ClosedTranslation(const CTrainDoor& door) {
    return std::fabs(door.fMinTrans) > std::fabs(door.fMaxTrans)
               ? door.fMaxTrans
               : door.fMinTrans;
}

} // namespace

// 0x691818. Exact float equality against the closed value;
// no epsilon (quirk TERAMATI).
bool CTrainDoor::IsClosed() const {
    return m_fTrans == ClosedTranslation(*this);
}

// 0x69183C.
float CTrainDoor::RetTranslationWhenClosed() const {
    return ClosedTranslation(*this);
}

// 0x691854. Quirk TERAMATI: "fully open" is an absolute
// 0.5-unit window under the open magnitude, computed in
// double precision: (double)|open| - 0.5 <= (double)|m_fTrans|.
// A door whose open magnitude is under 0.5 therefore reports
// fully open even at the closed translation, and a NaN
// m_fTrans (or NaN open value) reports false.
bool CTrainDoor::IsFullyOpen() const {
    return static_cast<double>(std::fabs(OpenTranslation(*this))) -
               0.5 <=
           static_cast<double>(std::fabs(m_fTrans));
}

// 0x691890.
float CTrainDoor::RetTranslationWhenOpen() const {
    return OpenTranslation(*this);
}

// 0x6918A8. Non-const (TERAMATI): reports whether the
// translation moved by more than 0.002f (constant at
// 0x739178, .rodata) since the previous call, and always
// records the current translation into m_fPrevTrans, even
// when the delta is NaN (comparison false, store still
// happens). The delta is m_fPrevTrans - m_fTrans; the fabs
// makes the sign irrelevant except for NaN payloads.
bool CTrainDoor::IsInUse() {
    bool inUse = std::fabs(m_fPrevTrans - m_fTrans) > 0.002f;
    m_fPrevTrans = m_fTrans;
    return inUse;
}

// 0x6918D0. Quirks TERAMATI, kept:
// - m_fPrevTrans is overwritten with the old m_fTrans on
//   every call, before the ratio branch.
// - ratio >= 1.0f snaps to the full open translation and
//   sets m_nDoorState = 1; any smaller ratio (including
//   negative ratios and NaN, which fail the >= test) scales
//   the open translation by ratio with no clamping and
//   leaves m_nDoorState untouched, so a state of 1 set by an
//   earlier full open survives a later Open(0).
// - The interpolation is open * ratio only; the closed
//   translation is never added in.
void CTrainDoor::Open(float ratio) {
    float open = OpenTranslation(*this);
    m_fPrevTrans = m_fTrans;
    if (ratio >= 1.0f) {
        m_fTrans = open;
        m_nDoorState = 1;
    } else {
        m_fTrans = open * ratio;
    }
}
