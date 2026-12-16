#include "RQShader.h"

// RQShader::BuildSource (0x264C4C), reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted in RQShader.h.

// ShaderCreator (RQES2ShaderBuilder.cpp:17, DWARF): file-local
// source accumulator. Only Reset is observable from
// BuildSource; AppendLine (:28) belongs to the still-external
// BuildPixelSource/BuildVertexSource and is not reproduced.
struct ShaderCreator {
    char shaderSrc[8193]; // 0x0000 (:18)
    // :24, body :25, inlined at both call sites (TERAMATI):
    // only the first byte is cleared, stale bytes remain.
    void Reset() { shaderSrc[0] = 0; }
};
VALIDATE_SIZE(ShaderCreator, 0x2001);
VALIDATE_OFFSET(ShaderCreator, shaderSrc, 0x00);

// :37/:38, internal linkage as in the original
// (_ZL8pixelSrc 0x896198, _ZL9vertexSrc 0x89819c, .bss).
static ShaderCreator pixelSrc;
static ShaderCreator vertexSrc;

// 0x264C4C (:593). Reset both buffers, build pixel then
// vertex source for `flags`, hand out the two buffers, and
// always return true. The out pointers are written after the
// builders run and are not null-checked (quirks kept).
bool RQShaderBuildSource(uint32 flags, const char** pixelSource,
                         const char** vertexSource) {
    pixelSrc.Reset();
    vertexSrc.Reset();
    BuildPixelSource(flags);
    BuildVertexSource(flags);
    *pixelSource = pixelSrc.shaderSrc;
    *vertexSource = vertexSrc.shaderSrc;
    return true;
}
