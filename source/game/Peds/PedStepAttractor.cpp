#include "PedStepAttractor.h"

// CPedStepAttractor bodies; see PedStepAttractor.h.

const int32 CPedStepAttractor::ms_iMaxSlots = 1;
const float CPedStepAttractor::ms_fSpacing = 1.0f;
const float CPedStepAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedStepAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedStepAttractor::ms_fArriveRange = 0.125f;
const float CPedStepAttractor::ms_fHeadingRange = 0.1f;
const float CPedStepAttractor::ms_fDeltaPos = 0.1f;
const float CPedStepAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A5698 (D0, 208 bytes; weak in the original): resets the
// vptr to the base vtable, then the inlined base-dtor body
// (CleanUpOldReference if m_pEntity, free() of the three SArray
// buffers in pairs/arrived/attract order, counts and pointers
// zeroed; tasks in the pairs are NOT destroyed, quirk kept),
// then the inlined pool operator delete (slot stride 0xEC, flag
// |= 0x80, firstFree pulled back). The defaulted destructor
// plus the inherited CPedAttractor::operator delete reproduce
// that behaviour.
CPedStepAttractor::~CPedStepAttractor() = default;

// 0x5A5690 (weak in the original: header-inline there).
// mov w0, #9; ret -- this is ignored (quirk kept).
int32 CPedStepAttractor::GetType() const {
    return 9;
}
