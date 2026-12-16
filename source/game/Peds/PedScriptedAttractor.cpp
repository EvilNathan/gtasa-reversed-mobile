#include "PedScriptedAttractor.h"

// CPedScriptedAttractor bodies; see PedScriptedAttractor.h.

const int32 CPedScriptedAttractor::ms_iMaxSlots = 1;
const float CPedScriptedAttractor::ms_fSpacing = 1.0f;
const float CPedScriptedAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedScriptedAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedScriptedAttractor::ms_fArriveRange = 0.125f;
const float CPedScriptedAttractor::ms_fHeadingRange = 0.1f;
const float CPedScriptedAttractor::ms_fDeltaPos = 0.1f;
const float CPedScriptedAttractor::ms_fDeltaHeading = 0.1f;

// 0x5A54E8 (D0; weak in the original, where the base-dtor body
// -- identical to CPedAttractor D2 0x5A5020, including resetting
// the vptr to the base vtable, CleanUpOldReference on m_pEntity
// when non-null, and freeing the three SArray
// buffers -- and the pool operator delete (0xEC slot index,
// flag sign bit set, firstFree lowered) are inlined). The
// defaulted destructor plus the inherited
// CPedAttractor::operator delete reproduce that behaviour.
CPedScriptedAttractor::~CPedScriptedAttractor() = default;

// 0x5A54E0 (weak in the original: header-inline there). Returns
// the literal 7, this ignored (quirk kept).
int32 CPedScriptedAttractor::GetType() const {
    return 7;
}
