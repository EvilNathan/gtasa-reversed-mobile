#include "PedSeatAttractor.h"

// CPedSeatAttractor bodies; see PedSeatAttractor.h.

const int32 CPedSeatAttractor::ms_iMaxSlots = 1;
const float CPedSeatAttractor::ms_fSpacing = 1.0f;
const float CPedSeatAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedSeatAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedSeatAttractor::ms_fArriveRange = 0.125f;
const float CPedSeatAttractor::ms_fHeadingRange = 0.1f;
const float CPedSeatAttractor::ms_fDeltaPos = 0.1f;
const float CPedSeatAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A50A4 (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020, including resetting
// the vptr to the base vtable and freeing the three SArray
// buffers -- and the pool operator delete (0xEC slot index,
// flag sign bit set, firstFree lowered) are inlined). The
// defaulted destructor plus the inherited
// CPedAttractor::operator delete reproduce that behaviour.
CPedSeatAttractor::~CPedSeatAttractor() = default;

// 0x5A5018 (weak in the original: header-inline there). Returns
// the literal 1, this ignored (quirk kept).
int32 CPedSeatAttractor::GetType() const {
    return 1;
}
