// CpuExt — RWMBR/SDK/driver/common/cpuext.cpp, see CpuExt.h
// for provenance and quirks. Status: reversed, NOT verified
// on device. Each body below is the whole original function:
// 8 bytes / 2 instructions in the locked arm64 build.
#include "CpuExt.h"

void _rwCPUGetCPUName(char* cpuName) { // 0x239F98: strb wzr, [x0]; ret
    cpuName[0] = '\0';
}

RwBool _rwCPUHaveMMX() { // 0x239FA0: mov w0, wzr; ret
    return 0;
}

RwBool _rwCPUHaveSSE() { // 0x239FA8: mov w0, wzr; ret
    return 0;
}

RwBool _rwCPUHaveSSE2() { // 0x239FB0: mov w0, wzr; ret
    return 0;
}

RwBool _rwCPUHave3DNow() { // 0x239FB8: mov w0, wzr; ret
    return 0;
}
