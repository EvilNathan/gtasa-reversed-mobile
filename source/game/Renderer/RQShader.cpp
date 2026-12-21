#include "RQShader.h"
#include "RQES2ShaderBuilderFree.h"

// RQShader::BuildSource (0x264C4C), reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted in RQShader.h.
//
// Batch61 merge (the dedupe RQES2ShaderBuilderFree.h asked
// for): pixelSrc/vertexSrc are the SAME ShaderCreator
// objects the builders append to, declared in
// RQES2ShaderBuilderFree.h with their original asm labels
// (_ZL8pixelSrc 0x896198, _ZL9vertexSrc 0x89819c) and
// defined in RQES2ShaderBuilderFree.cpp. This TU previously
// defined its own static copies, so BuildSource reset and
// handed out empty buffers while the builders appended to
// theirs, accumulating across calls until strcat overflowed
// the 8193-byte buffer (batch60 diag: both string checks
// failed for every flag set incl. flags=0, bool always
// matched; dense-combo stage aborted signal 6).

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
