#include "EmuCustomShader.h"

#include "EmuMatrices.h" // GetCurrentTextureMatrix (0x24D8C0)
#include "RQMatrixOp.h"  // RQMatrix_Identity (0x85249C)

#include <new>

// EmuCustomShader, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// All three flag setters touch single bits of the shared
// curShaderStateFlags word (TERAMATI): water = bit 19
// (0x00080000), second vertex colour = bit 20 (0x00100000),
// texture matrix = bit 25 (0x02000000). Bit names beyond
// the setter that owns them are BELUM TERBUKTI.

namespace ext { // external globals, original symbol names
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern float waterVars[] asm("waterVars");
extern float colorInterp asm("colorInterp");
} // namespace ext

// 0x248000. operator new(0x20) + EmuShader C1(pixel, vertex)
// via PLT (TERAMATI). The new shader is NOT made current:
// curCustomShader is never stored here (quirk kept).
void* emu_CustomShaderCreate(const char* pixelSource,
                             const char* vertexSource) {
    return new EmuShader(pixelSource, vertexSource);
}

// 0x248044. Null is a no-op (cbz, TERAMATI); otherwise
// ~EmuShader (D1 via PLT) then a tail call to operator
// delete(void*) — spelled out so no sized delete is used.
void emu_CustomShaderDelete(void* shader) {
    if (!shader)
        return;
    EmuShader* s = static_cast<EmuShader*>(shader);
    s->~EmuShader();
    ::operator delete(s);
}

// 0x2480AC. Plain load of EmuShader::curCustomShader
// (0x8901C8 via GOT, TERAMATI).
void* emu_GetCustomShader() {
    return EmuShader::curCustomShader;
}

// 0x2480D8. Sets/clears bit 19 from the low byte of `on`
// (tst #0xff + csel, TERAMATI); all other bits preserved.
void emu_SetWater(uint8 on) {
    if (on)
        ext::curShaderStateFlags |= 0x00080000u;
    else
        ext::curShaderStateFlags &= ~0x00080000u;
}

// 0x2480FC. waterVars[0] = time, then one 8-byte store at
// +4 writes waterVars[1] = 0.011111111f (bits 0x3C360B61)
// and waterVars[2] = 0.65f (bits 0x3F266666) (TERAMATI).
// waterVars[3] is left untouched (quirk kept).
void emu_SetWaterTime(float time) {
    ext::waterVars[0] = time;
    ext::waterVars[1] = 0.011111111f;
    ext::waterVars[2] = 0.65f;
}

// 0x248120. Enabled: bit 20 set (stored first), then
// colorInterp = balance. Disabled: bit 20 cleared and
// colorInterp keeps the old balance (quirk kept, TERAMATI).
void emu_SetSecondVertexColor(uint8 enable, float balance) {
    if (enable) {
        ext::curShaderStateFlags |= 0x00100000u;
        ext::colorInterp = balance;
    } else {
        ext::curShaderStateFlags &= ~0x00100000u;
    }
}

// 0x248158. Disabled: bit 25 cleared, `matrix` never read
// (callers pass nullptr). Enabled: bit 25 set and stored
// BEFORE GetCurrentTextureMatrix() is called; the current
// texture matrix's 16 floats are overwritten with
// RQMatrix::Identity's (the pad at +0x41..0x43 is not
// copied), dirty = true, then six floats are replaced from
// the caller's matrix (TERAMATI offsets): arr[0]/[1] <-
// matrix[0]/[1], arr[4]/[5] <- matrix[4]/[5], arr[8]/[9]
// <- matrix[12]/[13] (the 2D affine part of an RwMatrix:
// right.xy, up.xy, pos.xy — INFERENSI naming). The reads
// happen after the identity copy, so passing the current
// matrix's own arr as `matrix` reads identity values
// (quirk kept). Enabled with a null matrix dereferences it
// (quirk kept).
void emu_SetTextureMatrixEnabled(float* matrix,
                                 uint8 enabled) {
    if (!enabled) {
        ext::curShaderStateFlags &= ~0x02000000u;
        return;
    }
    ext::curShaderStateFlags |= 0x02000000u;
    RQMatrix* cur = GetCurrentTextureMatrix();
    for (int i = 0; i < 16; i++)
        cur->arr[i] = RQMatrix_Identity.arr[i];
    cur->dirty = true;
    cur->arr[0] = matrix[0];
    cur->arr[1] = matrix[1];
    cur->arr[4] = matrix[4];
    cur->arr[5] = matrix[5];
    cur->arr[8] = matrix[12];
    cur->arr[9] = matrix[13];
}
