#pragma once

#include "ES2Shader.h" // canonical RQMatrix layout (reused)

// EmuMatrices — original RWMBR/SDK/gl2toes2/EmuMatrices.cpp.
// All 19 ledger game symbols of that TU (0x24D86C..0x24E184)
// are reimplemented in EmuMatrices.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). The TU's _GLOBAL__sub_I_EmuMatrices
// .cpp (0x231CBC, library scope) is not a ledger game symbol;
// its initial values are replicated by the global
// initialisers in EmuMatrices.cpp. Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQMatrix is reused from ES2Shader.h; RQMatrix::operator*=
//   (0x24E184, already reversed in RQMatrixOp.cpp) and
//   RQMatrix::Identity (0x85249C, external) are declared in
//   RQMatrixOp.h, included by the .cpp only.
// - EmulatedMatrixStack was defined in EmuMatrices.cpp:17
//   (DWARF), not in a header; it is exposed here so the stack
//   globals can be declared. Its methods were inline in the
//   .cpp (no symbols); always_inline keeps it that way.
// - EmuLighting.cpp / EmuShader.cpp declare
//   GetCurrentObjectMatrix locally (same mangling/ABI, return
//   RQMatrix*); they can include this header at integration.
//   CustomBuildingDNPipeline.cpp does the same for
//   emu_glPushMatrix / emu_glMatrixMode (uint32 mode).
// - tests/collision_stubs.cpp has weak inert stubs for some
//   of these symbols; the strong definitions here win.
//
// Quirks preserved (TERAMATI, see EmuMatrices.cpp): no depth
// bounds check anywhere (push past 8 / pop below 0 walks out
// of the stack); emu_glMatrixMode accepts the nonstandard
// 0x1703 for the view stack and silently ignores any other
// mode; emu_glPushAndLoadMatrix forces arr[3]/[7]/[11] = 0
// and arr[15] = 1; emu_glScale* scales rows 0..2 in place and
// leaves the w row untouched (not a full multiply);
// emu_glRotate* converts degrees as (angle * pi) / 180 in
// float and does not guard a zero axis; emu_glFrustum
// computes 1/(far-near) in double but everything else in
// float. Every mutator sets the current matrix dirty = true.

// EmuMatrices.cpp:17, size 0x224, no vtable (DWARF).
struct EmulatedMatrixStack {
    RQMatrix mat[8]; // 0x000 (EmuMatrices.cpp:18)
    int32 curDepth;  // 0x220 (EmuMatrices.cpp:19)

    // :21 ctor, inlined into _GLOBAL__sub_I (TERAMATI): every
    // mat[i] identity with dirty = true (RQMatrix default),
    // curDepth = 0. The implicit ctor + NSDMI replicate it.
    EmulatedMatrixStack() : curDepth(0) {}

    // :24 (TERAMATI inlined at every call site).
    __attribute__((always_inline)) RQMatrix* GetCurMatrix() {
        return &mat[curDepth];
    }
    // :28. Copies only the 16 floats (pad untouched), then
    // dirty = true. No bounds check.
    __attribute__((always_inline)) void PushMatrix() {
        curDepth++;
        for (int i = 0; i < 16; i++)
            mat[curDepth].arr[i] = mat[curDepth - 1].arr[i];
        mat[curDepth].dirty = true;
    }
    // :37. No bounds check.
    __attribute__((always_inline)) void PopMatrix() {
        curDepth--;
        mat[curDepth].dirty = true;
    }
    // :44. Forces the w row to (0,0,0,1) after the copy.
    __attribute__((always_inline)) void PushAndLoadMatrix(
        float* m) {
        curDepth++;
        for (int i = 0; i < 16; i++)
            mat[curDepth].arr[i] = m[i];
        mat[curDepth].arr[3] = 0.0f;
        mat[curDepth].arr[7] = 0.0f;
        mat[curDepth].arr[11] = 0.0f;
        mat[curDepth].arr[15] = 1.0f;
        mat[curDepth].dirty = true;
    }
};
VALIDATE_SIZE(EmulatedMatrixStack, 0x224);
VALIDATE_OFFSET(EmulatedMatrixStack, mat, 0x000);
VALIDATE_OFFSET(EmulatedMatrixStack, curDepth, 0x220);

// TU globals (names/addresses TERAMATI via nm/relocations;
// decl order INFERENSI from address order + DWARF lines
// 58..61). curStack (EmuMatrices.cpp:79) starts at
// &ModelViewStack (.data relocation TERAMATI).
extern EmulatedMatrixStack ModelViewStack;  // 0x89077C
extern EmulatedMatrixStack ViewStack;       // 0x8909A0
extern EmulatedMatrixStack ProjectionStack; // 0x890BC4
extern EmulatedMatrixStack TextureStack;    // 0x890DE8
extern EmulatedMatrixStack* curStack;       // 0x852148

RQMatrix* GetCurrentObjectMatrix();     // 0x24D86C
RQMatrix* GetCurrentViewMatrix();       // 0x24D888
RQMatrix* GetCurrentProjectionMatrix(); // 0x24D8A4
RQMatrix* GetCurrentTextureMatrix();    // 0x24D8C0
void emu_glMatrixMode(uint32 mode);     // 0x24D8DC
void emu_glPushMatrix();                // 0x24D908
void emu_glPushAndLoadMatrix(float* m); // 0x24D960
void emu_glPopMatrix();                 // 0x24DA00
void emu_glLoadIdentity();              // 0x24DA30
void emu_glMultMatrixd(const double* m); // 0x24DA80
void emu_glMultMatrixf(const float* m);  // 0x24DAF8
void emu_glRotated(double angle, double x, double y,
                   double z); // 0x24DB60
void emu_glRotatef(float angle, float x, float y,
                   float z); // 0x24DCA0
void emu_glScaled(double x, double y, double z); // 0x24DDD0
void emu_glScalef(float x, float y, float z);    // 0x24DE74
void emu_glTranslated(double x, double y,
                      double z); // 0x24DF0C
void emu_glTranslatef(float x, float y, float z); // 0x24DFA8
void emu_glFrustum(double left, double right, double bottom,
                   double top, double near,
                   double far); // 0x24DFEC
void emu_glOrtho(double left, double right, double bottom,
                 double top, double near,
                 double far); // 0x24E0BC
