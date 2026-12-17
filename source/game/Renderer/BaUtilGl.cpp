#include "BaUtilGl.h"

#include "EmuMatrices.h" // emu_glMultMatrixf (canonical)

// bautilgl.cpp — see BaUtilGl.h. All constants, call order
// and offsets TERAMATI from the disassembly/DWARF.

// :35, 0x242D7C. The 1-byte static (0x8901C0) is only ever
// test-and-set; the returned 2048 is a literal.
int32 _rwOpenGLGetMaxSupportedTextureSize() {
    static bool maxTextureSize; // 0x8901C0
    if (!maxTextureSize)
        maxTextureSize = true;
    return 2048;
}

// :59, 0x242D98. Same shape; literal 8, static 0x8901C4.
int32 _rwOpenGLGetMaxSupportedHardwareLights() {
    static bool maxLights; // 0x8901C4
    if (!maxLights)
        maxLights = true;
    return 8;
}

// :84, 0x242DB4. flags/pads are not read; w column forced.
void _rwOpenGLApplyRwMatrix(RwMatrixTag* matrix) {
    float m[16] = {matrix->right.x, matrix->right.y,
                   matrix->right.z, 0.0f,
                   matrix->up.x,    matrix->up.y,
                   matrix->up.z,    0.0f,
                   matrix->at.x,    matrix->at.y,
                   matrix->at.z,    0.0f,
                   matrix->pos.x,   matrix->pos.y,
                   matrix->pos.z,   1.0f};
    emu_glMultMatrixf(m);
}

// :117, 0x242E38. RwMatrixCreate (0x27F260) is called before
// the input is read; its result is not null-checked. The
// input w column (floats 3/7/11/15) is dropped and
// flags/pad1/pad2/pad3 are zeroed, not copied.
RwMatrixTag* _rwOpenGLMatrixToRwMatrix(void* glMatrix) {
    RwMatrixTag* matrix = RwMatrixCreate();
    const float* m = (const float*)glMatrix;
    matrix->right = {m[0], m[1], m[2]};
    matrix->flags = 0;
    matrix->up = {m[4], m[5], m[6]};
    matrix->pad1 = 0;
    matrix->at = {m[8], m[9], m[10]};
    matrix->pad2 = 0;
    matrix->pos = {m[12], m[13], m[14]};
    matrix->pad3 = 0;
    return matrix;
}

// :158, 0x242EB8. asr masks the shift count to 5 bits on
// arm64; level & 31 replicates that instead of C++ UB.
// Null out pointers: return 1, write nothing (checked in
// outWidth, outHeight, outStride order, after the level
// existence check). A shifted dimension of exactly 0
// becomes 1; negatives pass through (csinc ne).
RwBool _rwOpenGLDescribeMipLevel(int32 level, int32 width,
                                 int32 height,
                                 int32 bytesPerPixel,
                                 int32* outWidth,
                                 int32* outHeight,
                                 int32* outStride) {
    if (((width | height) >> (level & 31)) == 0)
        return 0;
    if (!outWidth || !outHeight || !outStride)
        return 1;
    int32 w = width >> (level & 31);
    int32 h = height >> (level & 31);
    *outWidth = w ? w : 1;
    *outHeight = h ? h : 1;
    *outStride = *outWidth * bytesPerPixel;
    return 1;
}

// :188, 0x242F14. DWARF shows DescribeMipLevel inlined at
// :198 with null outs; the loop below is that call unfolded.
// Returns the first level whose shifted size is 0 (so 1x1
// gives 1, 256x1 gives 9, 0x0 gives 0). A negative
// width|height sign-extends forever and never exits, as in
// the original.
int32 _rwOpenGLDetermineMaxMipLevel(int32 width, int32 height) {
    int32 level = 0;
    while (_rwOpenGLDescribeMipLevel(level, width, height, 0,
                                     nullptr, nullptr,
                                     nullptr))
        ++level;
    return level;
}
