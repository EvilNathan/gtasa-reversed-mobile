#include "RQVectorTemplate.h"

// SetGlobalColor (0x248260, 88 bytes) and
// emu_SetAltRTContrast (0x24FC04, 164 bytes), reversed from
// the arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Both bodies inline RQVector::Set (RQVector.h:59); see the
// header for the full notes and quirks (NaN counts as
// changed, -0.0f == +0.0f counts as unchanged,
// usingGrading is cleared even on a no-change call, and a
// no-change SetGlobalColor leaves GlobalColorDirty as-is).

namespace {

// RQVector::Set(p0, p1, p2, p3) -> bool, folded locally
// because the canonical RQVector in ES2Shader.h has no Set
// member. TERAMATI: short-circuit fcmp chain; all four
// equal -> no stores, return false; otherwise store all
// four, return true.
bool SetVector(RQVector& v, float p0, float p1, float p2,
               float p3) {
    if (v.arr[0] == p0 && v.arr[1] == p1 && v.arr[2] == p2 &&
        v.arr[3] == p3)
        return false;
    v.arr[0] = p0;
    v.arr[1] = p1;
    v.arr[2] = p2;
    v.arr[3] = p3;
    return true;
}

} // namespace

void SetGlobalColor(float r, float g, float b, float a) {
    if (SetVector(GlobalColor, r, g, b, a))
        GlobalColorDirty = true;
}

void emu_SetAltRTContrast(float multR, float multG,
                          float multB, float addR,
                          float addG, float addB) {
    usingGrading = false;
    SetVector(contrastMult, multR, multG, multB, 1.0f);
    SetVector(contrastAdd, addR, addG, addB, 0.0f);
}
