#include "PedTriggerScriptAttractor.h"

// CPedTriggerScriptAttractor bodies; see
// PedTriggerScriptAttractor.h.

const int32 CPedTriggerScriptAttractor::ms_iMaxSlots = 1;
const float CPedTriggerScriptAttractor::ms_fSpacing = 1.0f;
const float CPedTriggerScriptAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedTriggerScriptAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedTriggerScriptAttractor::ms_fArriveRange = 0.125f;
const float CPedTriggerScriptAttractor::ms_fHeadingRange = 0.1f;
const float CPedTriggerScriptAttractor::ms_fDeltaPos = 0.1f;
const float CPedTriggerScriptAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A5338 (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020: base vptr store,
// m_pEntity->CleanUpOldReference(&m_pEntity) when non-null, then
// free of the three SArray dataPtrs with counts zeroed -- and
// the pool operator delete are inlined). The defaulted
// destructor plus the inherited CPedAttractor::operator delete
// reproduce that behaviour.
CPedTriggerScriptAttractor::~CPedTriggerScriptAttractor() = default;

// 0x5A5330 (weak in the original: header-inline there). Returns
// the trigger-script subtype 5 unconditionally; this is not read
// (quirk kept, TERAMATI: mov w0, #5; ret).
int32 CPedTriggerScriptAttractor::GetType() const {
    return 5;
}
