#include "PedAtmAttractor.h"

// CPedAtmAttractor bodies; see PedAtmAttractor.h.

const int32 CPedAtmAttractor::ms_iMaxSlots = 5;
const float CPedAtmAttractor::ms_fSpacing = 1.0f;
const float CPedAtmAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedAtmAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedAtmAttractor::ms_fArriveRange = 0.2f;
const float CPedAtmAttractor::ms_fHeadingRange = 0.15f;
const float CPedAtmAttractor::ms_fDeltaPos = 0.1f;
const float CPedAtmAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A4F48 (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020 -- and the pool
// operator delete are inlined). The defaulted destructor plus
// the inherited CPedAttractor::operator delete reproduce that
// behaviour.
CPedAtmAttractor::~CPedAtmAttractor() = default;

// 0x5A4F40 (weak in the original: header-inline there). Returns
// the atm subtype 0 unconditionally; this is not read (quirk
// kept, TERAMATI: mov w0, wzr; ret).
int32 CPedAtmAttractor::GetType() const {
    return 0;
}
