// Host tests for CDefaultAnimCallback
// (source/game/Task/DefaultAnimCallback.cpp). The original body
// is a bare `ret` (0x466664, TERAMATI), so the tests pin exactly
// that: callable with nullptrs, touches neither argument, and
// matches the CAnimBlendAssociation callback signature. No
// external stubs are needed (the .cpp references nothing).
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "game/Task/DefaultAnimCallback.h"

namespace {
// Same shape as CAnimBlendAssocationCallback in
// Animation/AnimBlendAssociation.h (kept local so this test
// does not pull in the whole association layout).
using Callback = void (*)(CAnimBlendAssociation*, void*);
} // namespace

int main() {
    // Empty class, DWARF byte_size 1 (TERAMATI).
    static_assert(sizeof(CDefaultAnimCallback) == 0x1,
                  "CDefaultAnimCallback size");

    // Usable directly as an animation callback function pointer.
    Callback cb = &CDefaultAnimCallback::DefaultAnimCB;
    assert(cb != nullptr);

    // Nullptrs are safe: nothing is dereferenced.
    cb(nullptr, nullptr);
    CDefaultAnimCallback::DefaultAnimCB(nullptr, nullptr);

    // Neither argument's pointee is read or written: sentinel
    // buffers come back byte-identical.
    alignas(16) unsigned char association[0x100];
    alignas(16) unsigned char data[0x100];
    unsigned char associationCopy[sizeof(association)];
    unsigned char dataCopy[sizeof(data)];
    std::memset(association, 0xA5, sizeof(association));
    std::memset(data, 0x5A, sizeof(data));
    std::memcpy(associationCopy, association, sizeof(association));
    std::memcpy(dataCopy, data, sizeof(data));

    cb(reinterpret_cast<CAnimBlendAssociation*>(association), data);
    CDefaultAnimCallback::DefaultAnimCB(
        reinterpret_cast<CAnimBlendAssociation*>(association), data);

    assert(std::memcmp(association, associationCopy,
                       sizeof(association)) == 0);
    assert(std::memcmp(data, dataCopy, sizeof(data)) == 0);

    std::printf("test_default_anim_callback: OK\n");
    return 0;
}
