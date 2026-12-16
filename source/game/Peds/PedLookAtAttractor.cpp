#include "PedLookAtAttractor.h"

// CPedLookAtAttractor bodies; see PedLookAtAttractor.h.

const int32 CPedLookAtAttractor::ms_iMaxSlots = 1;
const float CPedLookAtAttractor::ms_fSpacing = 1.0f;
const float CPedLookAtAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedLookAtAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedLookAtAttractor::ms_fArriveRange = 0.125f;
const float CPedLookAtAttractor::ms_fHeadingRange = 0.1f;
const float CPedLookAtAttractor::ms_fDeltaPos = 0.1f;
const float CPedLookAtAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A5410 (D0; weak in the original, where the base-dtor body
// -- vptr reset to the base vtable, CleanUpOldReference on
// m_pEntity when set, the three SArray dataPtrs freed and
// zeroed, tasks in the pairs NOT destroyed (quirk kept) -- and
// the pool operator delete (slot 0xEC, flag |= 0x80, firstFree
// pulled back) are inlined). The defaulted destructor plus the
// inherited CPedAttractor::operator delete reproduce that
// behaviour.
CPedLookAtAttractor::~CPedLookAtAttractor() = default;

// 0x5A5408 (weak in the original: header-inline there). Returns
// 6 unconditionally, this ignored (quirk kept).
int32 CPedLookAtAttractor::GetType() const {
    return 6;
}
