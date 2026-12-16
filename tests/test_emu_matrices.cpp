// Host tests for EmuMatrices (reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_matrices.cpp
//            source/game/Renderer/EmuMatrices.cpp
// RQMatrix::operator*= is already reversed (RQMatrixOp.cpp);
// the weak out-of-line definition below stands in for it when
// that TU is not linked, and yields to it when it is.
// RQMatrix::Identity is unreversed (weak inert stub in
// collision_stubs.cpp), so it gets a strong fake here.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/EmuMatrices.h"
#include "../source/game/Renderer/RQMatrixOp.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stand-in for the reversed operator*= --------------
__attribute__((weak)) RQMatrix& RQMatrixOpMulAssign(
    RQMatrix* self, const RQMatrix& other) {
    float out[16];
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (int k = 0; k < 4; k++)
                sum += self->arr[k * 4 + row] *
                       other.arr[col * 4 + k];
            out[col * 4 + row] = sum;
        }
    for (int i = 0; i < 16; i++)
        self->arr[i] = out[i];
    self->dirty = true;
    return *self;
}

// ---- strong fake for the unreversed Identity ----------------
RQMatrix RQMatrix_Identity asm("_ZN8RQMatrix8IdentityE");

static bool ArrEq(const RQMatrix& m, const float (&want)[16],
                  float eps = 0.0f) {
    for (int i = 0; i < 16; i++)
        if (std::fabs(m.arr[i] - want[i]) > eps)
            return false;
    return true;
}

static const float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                    0, 0, 1, 0, 0, 0, 0, 1};

static void ResetState() {
    EmulatedMatrixStack* stacks[4] = {&ModelViewStack,
                                      &ViewStack,
                                      &ProjectionStack,
                                      &TextureStack};
    for (auto* s : stacks) {
        s->curDepth = 0;
        for (auto& m : s->mat) {
            std::memcpy(m.arr, kIdentity, sizeof(kIdentity));
            m.dirty = true;
        }
    }
    curStack = &ModelViewStack;
}

int main() {
    // Global initial values (from _GLOBAL__sub_I / .data),
    // checked before any reset.
    CHECK(curStack == &ModelViewStack);
    EmulatedMatrixStack* stacks[4] = {&ModelViewStack,
                                      &ViewStack,
                                      &ProjectionStack,
                                      &TextureStack};
    for (auto* s : stacks) {
        CHECK(s->curDepth == 0);
        for (auto& m : s->mat)
            CHECK(ArrEq(m, kIdentity) && m.dirty);
    }
    CHECK(GetCurrentObjectMatrix() == &ModelViewStack.mat[0]);
    CHECK(GetCurrentViewMatrix() == &ViewStack.mat[0]);
    CHECK(GetCurrentProjectionMatrix() ==
          &ProjectionStack.mat[0]);
    CHECK(GetCurrentTextureMatrix() == &TextureStack.mat[0]);

    // MatrixMode: 0x1700..0x1703 map MV/Proj/Tex/View,
    // anything else is ignored.
    emu_glMatrixMode(0x1701);
    CHECK(curStack == &ProjectionStack);
    emu_glMatrixMode(0x1702);
    CHECK(curStack == &TextureStack);
    emu_glMatrixMode(0x1703); // nonstandard view mode
    CHECK(curStack == &ViewStack);
    emu_glMatrixMode(0x1700);
    CHECK(curStack == &ModelViewStack);
    emu_glMatrixMode(0x1704);
    CHECK(curStack == &ModelViewStack);
    emu_glMatrixMode(0);
    CHECK(curStack == &ModelViewStack);

    // Push copies the top, pop returns to it; dirty is set.
    ResetState();
    emu_glTranslatef(1.0f, 2.0f, 3.0f);
    GetCurrentObjectMatrix()->dirty = false;
    emu_glPushMatrix();
    CHECK(ModelViewStack.curDepth == 1);
    CHECK(GetCurrentObjectMatrix() == &ModelViewStack.mat[1]);
    CHECK(GetCurrentObjectMatrix()->arr[12] == 1.0f);
    CHECK(GetCurrentObjectMatrix()->dirty);
    emu_glLoadIdentity();
    CHECK(ArrEq(*GetCurrentObjectMatrix(), kIdentity));
    emu_glPopMatrix();
    CHECK(ModelViewStack.curDepth == 0);
    CHECK(GetCurrentObjectMatrix()->arr[13] == 2.0f);
    CHECK(GetCurrentObjectMatrix()->dirty);

    // PushAndLoadMatrix forces the w row to (0,0,0,1).
    ResetState();
    float raw[16];
    for (int i = 0; i < 16; i++)
        raw[i] = (float)(i + 1);
    emu_glPushAndLoadMatrix(raw);
    CHECK(ModelViewStack.curDepth == 1);
    const RQMatrix& loaded = *GetCurrentObjectMatrix();
    CHECK(loaded.arr[0] == 1.0f && loaded.arr[14] == 15.0f);
    CHECK(loaded.arr[3] == 0.0f && loaded.arr[7] == 0.0f);
    CHECK(loaded.arr[11] == 0.0f && loaded.arr[15] == 1.0f);
    CHECK(loaded.dirty);

    // LoadIdentity overwrites floats and sets dirty.
    emu_glLoadIdentity();
    CHECK(ArrEq(loaded, kIdentity) && loaded.dirty);

    // MultMatrixf/d: cur = cur * m (translation survives a
    // following scale; order matters).
    ResetState();
    emu_glTranslatef(1.0f, 0.0f, 0.0f);
    float diag[16] = {2, 0, 0, 0, 0, 3, 0, 0,
                      0, 0, 4, 0, 0, 0, 0, 1};
    emu_glMultMatrixf(diag);
    const float wantMult[16] = {2, 0, 0, 0, 0, 3, 0, 0,
                                0, 0, 4, 0, 1, 0, 0, 1};
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantMult));
    ResetState();
    double diagD[16] = {2, 0, 0, 0, 0, 3, 0, 0,
                        0, 0, 4, 0, 5, 6, 7, 1};
    emu_glMultMatrixd(diagD);
    const float wantMultD[16] = {2, 0, 0, 0, 0, 3, 0, 0,
                                 0, 0, 4, 0, 5, 6, 7, 1};
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantMultD));

    // Rotate 90 degrees about +z (axis need not be unit).
    ResetState();
    emu_glRotatef(90.0f, 0.0f, 0.0f, 5.0f);
    const float wantRot[16] = {0, 1, 0, 0, -1, 0, 0, 0,
                               0, 0, 1, 0, 0,  0, 0, 1};
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantRot, 1e-6f));
    ResetState();
    emu_glRotated(90.0, 0.0, 0.0, 1.0);
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantRot, 1e-6f));
    // 180 about x flips y/z signs.
    ResetState();
    emu_glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    const float wantRotX[16] = {1, 0,  0,  0, 0, -1, 0, 0,
                                0, 0,  -1, 0, 0, 0,  0, 1};
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantRotX, 1e-6f));

    // Scale: rows 0..2 scaled in place, w row untouched.
    ResetState();
    RQMatrix& cur = *GetCurrentObjectMatrix();
    cur.arr[3] = 5.0f;
    cur.arr[7] = 6.0f;
    cur.arr[11] = 7.0f;
    cur.arr[15] = 8.0f;
    cur.dirty = false;
    emu_glScalef(2.0f, 3.0f, 4.0f);
    const float wantScale[16] = {2, 0, 0, 5, 0, 3, 0, 6,
                                 0, 0, 4, 7, 0, 0, 0, 8};
    CHECK(ArrEq(cur, wantScale) && cur.dirty);
    ResetState();
    emu_glScaled(2.0, 3.0, 4.0);
    const float wantScaleD[16] = {2, 0, 0, 0, 0, 3, 0, 0,
                                  0, 0, 4, 0, 0, 0, 0, 1};
    CHECK(ArrEq(*GetCurrentObjectMatrix(), wantScaleD));

    // Translate accumulates through the basis columns.
    ResetState();
    emu_glScalef(2.0f, 1.0f, 1.0f);
    emu_glTranslatef(1.0f, 2.0f, 3.0f);
    CHECK(GetCurrentObjectMatrix()->arr[12] == 2.0f);
    CHECK(GetCurrentObjectMatrix()->arr[13] == 2.0f);
    CHECK(GetCurrentObjectMatrix()->arr[14] == 3.0f);
    ResetState();
    emu_glTranslated(1.0, 2.0, 3.0);
    CHECK(GetCurrentObjectMatrix()->arr[12] == 1.0f);
    CHECK(GetCurrentObjectMatrix()->arr[14] == 3.0f);

    // Frustum / Ortho from identity (cur = temp).
    ResetState();
    emu_glMatrixMode(0x1701);
    emu_glFrustum(-1.0, 1.0, -1.0, 1.0, 1.0, 10.0);
    const float wantFrustum[16] = {
        1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -11.0f / 9.0f, -1,
        0, 0, -20.0f / 9.0f, 0};
    CHECK(ArrEq(*GetCurrentProjectionMatrix(), wantFrustum,
                1e-6f));
    ResetState();
    emu_glMatrixMode(0x1701);
    emu_glOrtho(0.0, 2.0, 0.0, 2.0, -1.0, 1.0);
    const float wantOrtho[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                 0, 0, -1, 0, -1, -1, 0, 1};
    CHECK(ArrEq(*GetCurrentProjectionMatrix(), wantOrtho,
                1e-6f));

    // Stacks are independent: texture push does not move
    // modelview depth.
    ResetState();
    emu_glMatrixMode(0x1702);
    emu_glPushMatrix();
    CHECK(TextureStack.curDepth == 1);
    CHECK(ModelViewStack.curDepth == 0);
    CHECK(GetCurrentTextureMatrix() == &TextureStack.mat[1]);

    if (failures == 0)
        std::printf("test_emu_matrices: all checks passed\n");
    return failures ? 1 : 0;
}
