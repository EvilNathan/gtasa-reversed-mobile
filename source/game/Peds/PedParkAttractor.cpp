#include "PedParkAttractor.h"

// CPedParkAttractor bodies; see PedParkAttractor.h.

const int32 CPedParkAttractor::ms_iMaxSlots = 1;
const float CPedParkAttractor::ms_fSpacing = 1.0f;
const float CPedParkAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedParkAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedParkAttractor::ms_fArriveRange = 0.125f;
const float CPedParkAttractor::ms_fHeadingRange = 0.1f;
const float CPedParkAttractor::ms_fDeltaPos = 0.1f;
const float CPedParkAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A55C0 (D0; weak in the original, where the base-dtor body
// and the pool operator delete are inlined: vptr reset to the
// base vtable, CEntity::CleanUpOldReference(&m_pEntity) when
// m_pEntity is non-null, free of the three SArray dataPtrs
// with their counts zeroed, then the pool slot flag |= 0x80
// and firstFree pulled back to it). The defaulted destructor
// plus the inherited CPedAttractor::operator delete reproduce
// that behaviour; the only deviation is free(nullptr) where
// the original skips the call for a null dataPtr.
CPedParkAttractor::~CPedParkAttractor() = default;

// 0x5A55B8 (weak in the original: header-inline there). `this`
// is ignored (quirk kept).
int32 CPedParkAttractor::GetType() const {
    return 8;
}
