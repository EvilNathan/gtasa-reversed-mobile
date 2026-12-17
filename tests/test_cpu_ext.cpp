// Host tests for CpuExt (cpuext.cpp). No device, no game
// process, no stubs: the TU needs nothing external (the
// original five functions call nothing and touch no globals).
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/CpuExt.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // _rwCPUGetCPUName: empty string, and ONLY byte 0 is
    // written — the rest of the buffer is left untouched
    // (quirk of the original single strb).
    char name[16];
    std::memset(name, 'X', sizeof(name));
    _rwCPUGetCPUName(name);
    CHECK(name[0] == '\0');
    CHECK(std::strlen(name) == 0);
    for (size_t i = 1; i < sizeof(name); ++i)
        CHECK(name[i] == 'X');

    // A one-byte buffer is enough, and re-calling on an
    // already-empty buffer stays empty.
    char tiny[1] = {'Y'};
    _rwCPUGetCPUName(tiny);
    CHECK(tiny[0] == '\0');
    _rwCPUGetCPUName(name);
    CHECK(name[0] == '\0' && name[1] == 'X');

    // All four x86-extension probes answer absent (0),
    // repeatably.
    for (int i = 0; i < 3; ++i) {
        CHECK(_rwCPUHaveMMX() == 0);
        CHECK(_rwCPUHaveSSE() == 0);
        CHECK(_rwCPUHaveSSE2() == 0);
        CHECK(_rwCPUHave3DNow() == 0);
    }

    if (failures == 0)
        std::printf("test_cpu_ext: all checks passed\n");
    return failures ? 1 : 0;
}
