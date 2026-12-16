#include "ES2RQShaderBinding.h"

// ES2RQShaderBinding::Setup (0x26151C, 44 bytes), reversed
// from the arm64 disassembly of the locked target (SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// TERAMATI: the whole body forwards (program, name) to
// glGetUniformLocation (PLT, GOT 0x8403B0) and stores the
// int32 result at uniformID (+0x00). isDirty and the pad
// bytes are untouched; -1 is stored verbatim (quirk kept).

// GLES entry point (external, declared only; same declaration
// shape as ES2Shader.cpp).
extern "C" int32 glGetUniformLocation(uint32 program,
                                      const char* name);

void ES2RQShaderBinding::Setup(uint32 program,
                               const char* name) {
    uniformID = glGetUniformLocation(program, name);
}
