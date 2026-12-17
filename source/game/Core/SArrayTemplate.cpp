#include "SArrayTemplate.h"

// Explicit instantiation of just the two destructors,
// matching the single weak D2 ledger symbol for each
// instantiation in the target (see the header). Reversed,
// NOT verified on device.

// 0x5A4DFC (52 B, weak D2 only).
template SArray<CTask const*>::~SArray();

// 0x5A4E30 (52 B, weak D2 only).
template SArray<CVector>::~SArray();
