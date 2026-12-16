// EmuMatrices, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
// arr[] is column-major: arr[col*4+row]. Parameter names are
// the conventional GL ones (INFERENSI; DWARF names were not
// needed to pin the behaviour).

#include "EmuMatrices.h"

#include "RQMatrixOp.h" // operator*= (reversed), Identity

#include <cmath>

// Decl order INFERENSI (see header); curStack = &ModelView-
// Stack is TERAMATI (.data relocation at 0x852148).
EmulatedMatrixStack ModelViewStack;
EmulatedMatrixStack ViewStack;
EmulatedMatrixStack ProjectionStack;
EmulatedMatrixStack TextureStack;
EmulatedMatrixStack* curStack = &ModelViewStack;

namespace {

// cur *= m through the reversed RQMatrix::operator*=
// (0x24E184, weak in the original; called via PLT here).
void MultCur(const RQMatrix& m) {
    RQMatrixOpMulAssign(curStack->GetCurMatrix(), m);
}

RQMatrix TempMatrix(const float* arr) {
    RQMatrix m; // identity, dirty = true (as in the binary)
    for (int i = 0; i < 16; i++)
        m.arr[i] = arr[i];
    m.dirty = true;
    return m;
}

// Shared by emu_glRotated / emu_glRotatef (the binary
// duplicates the body; the double version only converts its
// arguments to float first, TERAMATI).
void Rotate(float angle, float x, float y, float z) {
    // (angle * pi) / 180, all float; pi is the float literal
    // at 0x70C190 (TERAMATI).
    float rad = angle * 3.1415927410125732f / 180.0f;
    float invLen =
        1.0f / std::sqrt(y * y + x * x + z * z);
    x *= invLen;
    y *= invLen;
    z *= invLen;
    float c = std::cos(rad);
    float s = std::sin(rad);
    float t = 1.0f - c;
    // Rodrigues rotation, column-major (TERAMATI entries).
    float arr[16] = {
        x * x * t + c,       y * x * t + z * s,
        x * z * t - y * s,   0.0f,
        y * x * t - z * s,   y * y * t + c,
        y * z * t + x * s,   0.0f,
        x * z * t + y * s,   y * z * t - x * s,
        z * z * t + c,       0.0f,
        0.0f,                0.0f,
        0.0f,                1.0f,
    };
    MultCur(TempMatrix(arr));
}

// In place, rows 0..2 only; the w row (arr[3/7/11/15]) is
// left untouched (TERAMATI quirk, not a full multiply).
void Scale(float x, float y, float z) {
    RQMatrix* m = curStack->GetCurMatrix();
    for (int col = 0; col < 4; col++) {
        m->arr[col * 4 + 0] *= x;
        m->arr[col * 4 + 1] *= y;
        m->arr[col * 4 + 2] *= z;
    }
    m->dirty = true;
}

// col3 += x*col0 + y*col1 + z*col2, summed in the binary's
// order (y term first, then x, then z, then the old col3).
void Translate(float x, float y, float z) {
    RQMatrix* m = curStack->GetCurMatrix();
    for (int row = 0; row < 4; row++) {
        float t = m->arr[4 + row] * y;
        t += m->arr[row] * x;
        t += m->arr[8 + row] * z;
        m->arr[12 + row] = m->arr[12 + row] + t;
    }
    m->dirty = true;
}

} // namespace

RQMatrix* GetCurrentObjectMatrix() {
    return ModelViewStack.GetCurMatrix();
}

RQMatrix* GetCurrentViewMatrix() {
    return ViewStack.GetCurMatrix();
}

RQMatrix* GetCurrentProjectionMatrix() {
    return ProjectionStack.GetCurMatrix();
}

RQMatrix* GetCurrentTextureMatrix() {
    return TextureStack.GetCurMatrix();
}

void emu_glMatrixMode(uint32 mode) {
    // Table at 0x8220D0 (TERAMATI relocations): 0x1700
    // modelview, 0x1701 projection, 0x1702 texture, 0x1703
    // view (nonstandard). Anything else is ignored.
    static EmulatedMatrixStack* const stacks[4] = {
        &ModelViewStack, &ProjectionStack, &TextureStack,
        &ViewStack,
    };
    if (mode - 0x1700u <= 3u)
        curStack = stacks[mode - 0x1700u];
}

void emu_glPushMatrix() { curStack->PushMatrix(); }

void emu_glPushAndLoadMatrix(float* m) {
    curStack->PushAndLoadMatrix(m);
}

void emu_glPopMatrix() { curStack->PopMatrix(); }

void emu_glLoadIdentity() {
    RQMatrix* m = curStack->GetCurMatrix();
    for (int i = 0; i < 16; i++)
        m->arr[i] = RQMatrix_Identity.arr[i];
    m->dirty = true;
}

void emu_glMultMatrixd(const double* m) {
    float arr[16];
    for (int i = 0; i < 16; i++)
        arr[i] = (float)m[i];
    MultCur(TempMatrix(arr));
}

void emu_glMultMatrixf(const float* m) {
    MultCur(TempMatrix(m));
}

void emu_glRotated(double angle, double x, double y,
                   double z) {
    Rotate((float)angle, (float)x, (float)y, (float)z);
}

void emu_glRotatef(float angle, float x, float y, float z) {
    Rotate(angle, x, y, z);
}

void emu_glScaled(double x, double y, double z) {
    Scale((float)x, (float)y, (float)z);
}

void emu_glScalef(float x, float y, float z) {
    Scale(x, y, z);
}

void emu_glTranslated(double x, double y, double z) {
    Translate((float)x, (float)y, (float)z);
}

void emu_glTranslatef(float x, float y, float z) {
    Translate(x, y, z);
}

void emu_glFrustum(double left, double right, double bottom,
                   double top, double near, double far) {
    float l = (float)left, r = (float)right;
    float b = (float)bottom, t = (float)top;
    float n = (float)near, f = (float)far;
    // Quirk (TERAMATI): this one reciprocal is computed in
    // double from the unconverted arguments.
    float invDepth = (float)(1.0 / (far - near));
    float arr[16] = {
        (n + n) / (r - l), 0.0f, 0.0f, 0.0f,
        0.0f, (n + n) / (t - b), 0.0f, 0.0f,
        (l + r) / (r - l), (b + t) / (t - b),
        -(n + f) * invDepth, -1.0f,
        0.0f, 0.0f, -(f + f) * n * invDepth, 0.0f,
    };
    MultCur(TempMatrix(arr));
}

void emu_glOrtho(double left, double right, double bottom,
                 double top, double near, double far) {
    float l = (float)left, r = (float)right;
    float b = (float)bottom, t = (float)top;
    float n = (float)near, f = (float)far;
    float arr[16] = {
        2.0f / (r - l), 0.0f, 0.0f, 0.0f,
        0.0f, 2.0f / (t - b), 0.0f, 0.0f,
        0.0f, 0.0f, -2.0f / (f - n), 0.0f,
        -(l + r) / (r - l), -(b + t) / (t - b),
        -(n + f) / (f - n), 1.0f,
    };
    MultCur(TempMatrix(arr));
}
