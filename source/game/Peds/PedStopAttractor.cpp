#include "PedStopAttractor.h"

// CPedStopAttractor bodies; see PedStopAttractor.h.

const int32 CPedStopAttractor::ms_iMaxSlots = 5;
const float CPedStopAttractor::ms_fSpacing = 1.0f;
const float CPedStopAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedStopAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedStopAttractor::ms_fArriveRange = 0.2f;
const float CPedStopAttractor::ms_fHeadingRange = 0.1f;
const float CPedStopAttractor::ms_fDeltaPos = 0.1f;
const float CPedStopAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A517C (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020 -- and the pool
// operator delete are inlined). The defaulted destructor plus
// the inherited CPedAttractor::operator delete reproduce that
// behaviour.
CPedStopAttractor::~CPedStopAttractor() = default;

// 0x5A5174 (weak in the original: header-inline there).
int32 CPedStopAttractor::GetType() const {
    return 2;
}
