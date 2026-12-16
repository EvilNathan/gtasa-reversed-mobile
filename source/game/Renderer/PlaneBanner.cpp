// CPlaneBanner — reimplemented from the arm64 disassembly
// of the locked target (0x6CA8BC..0x6CA8CC). Reversed, NOT
// verified. Every body in the original is a single `ret`
// (TERAMATI): no member is read or written, no external is
// called, and `this` is never dereferenced.

#include "PlaneBanner.h"

// 0x6CA8BC — empty; aPoints are NOT cleared.
void CPlaneBanner::Init() {}

// 0x6CA8C0 — empty.
void CPlaneBanner::Render() {}

// 0x6CA8C4 — empty.
void CPlaneBanner::Update() {}

// 0x6CA8C8 — empty; the point is discarded.
void CPlaneBanner::RegisterPoint(CVector) {}
