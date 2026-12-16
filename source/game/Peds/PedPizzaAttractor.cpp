#include "PedPizzaAttractor.h"

// CPedPizzaAttractor bodies; see PedPizzaAttractor.h.

const int32 CPedPizzaAttractor::ms_iMaxSlots = 5;
const float CPedPizzaAttractor::ms_fSpacing = 1.0f;
const float CPedPizzaAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedPizzaAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedPizzaAttractor::ms_fArriveRange = 0.2f;
const float CPedPizzaAttractor::ms_fHeadingRange = 0.1f;
const float CPedPizzaAttractor::ms_fDeltaPos = 0.1f;
const float CPedPizzaAttractor::ms_fDeltaHeading = 0.1f;
const float CPedPizzaAttractor::ms_fPizzaOrderTime = 2000.0f;

// 0x5A5254 (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020 -- and the pool
// operator delete are inlined). The defaulted destructor plus
// the inherited CPedAttractor::operator delete reproduce that
// behaviour.
CPedPizzaAttractor::~CPedPizzaAttractor() = default;

// 0x5A524C (weak in the original: header-inline there).
int32 CPedPizzaAttractor::GetType() const {
    return 3;
}

// 0x5A5324 (weak in the original: header-inline there). Loads
// the literal-pool float 2000.0 at 0x74483C, not the
// ms_fPizzaOrderTime symbol (TERAMATI); returning the constant
// is the INFERENSI source form and folds to the same value.
float CPedPizzaAttractor::GetHeadOfQueueWaitTime() {
    return ms_fPizzaOrderTime;
}
