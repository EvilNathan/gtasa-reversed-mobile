#include "RQES2DebugFree.h"

// RQES2Debug free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted in the header.

namespace ext { // external symbols, original mangled names
void OS_DebugBreak() asm("_Z13OS_DebugBreakv"); // 0x31B438
} // namespace ext

// GLES entry point (external, declared only; PLT import).
extern "C" uint32 glGetError();

// 0x2610C8. The original is a jump table on (error - 0x500)
// for 0x500..0x505 with 0x503/0x504 routed to the default,
// plus an explicit error == 0 case; the switch below is
// exactly equivalent.
const char* GetGLErrorString(uint32 error) {
    switch (error) {
    case 0:
        return "GL_NO_ERROR";
    case 0x500:
        return "GL_INVALID_ENUM";
    case 0x501:
        return "GL_INVALID_VALUE";
    case 0x502:
        return "GL_INVALID_OPERATION";
    case 0x505:
        return "GL_OUT_OF_MEMORY";
    default:
        return "UNKNOWN";
    }
}

// 0x261134. Arguments unused, nothing logged (quirks kept).
void RQ_CheckError(const char* /*file*/,
                   const char* /*function*/, int32 /*line*/) {
    if (glGetError() != 0) {
        ext::OS_DebugBreak();
        __builtin_trap(); // brk #1, if OS_DebugBreak returns
    }
}
