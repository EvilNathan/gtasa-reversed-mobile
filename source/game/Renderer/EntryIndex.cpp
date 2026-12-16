// EntryIndex — reimplemented from the arm64 disassembly of
// the locked target (sort 0x287D14, 16 bytes: ldr w8,[x0,#4];
// ldr w9,[x1,#4]; sub w0,w8,w9; ret). Reversed, NOT verified
// on device.

#include "EntryIndex.h"

// 0x287D14. Plain wrapping subtraction, not a three-way
// compare (quirk): extreme hash pairs wrap instead of
// ordering correctly, e.g. INT32_MAX - (-1) comes out
// negative. Done in uint32 so the wrap is defined here; the
// emitted sub is the original's. index is never read and
// neither pointer is null-checked (TERAMATI).
int32 EntryIndex::sort(const void* a, const void* b) {
    const EntryIndex* ea = static_cast<const EntryIndex*>(a);
    const EntryIndex* eb = static_cast<const EntryIndex*>(b);
    return static_cast<int32>(static_cast<uint32>(ea->hash) -
                              static_cast<uint32>(eb->hash));
}
