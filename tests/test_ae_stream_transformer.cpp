// Host tests for CAEStreamTransformer. No device, no game
// process. The class has no external calls, so nothing is
// stubbed (no libc/std:: new/delete/vtable/typeinfo
// symbols either).
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Audio/AEStreamTransformer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static const uint8 kKey[16] = {
    0xEA, 0x3A, 0xC4, 0xA1, 0x9A, 0xA8, 0x14, 0xF3,
    0x48, 0xB0, 0xD7, 0x23, 0x9D, 0xE8, 0xFF, 0xF1,
};

int main() {
    CHECK(sizeof(CAEStreamTransformer) == 0x10);

    // Global starts zeroed (.bss): identity before
    // Initialise (quirk). Must run before any Initialise
    // on the global.
    {
        uint8 buf[4] = {1, 2, 3, 4};
        AEStreamTransformer.TransformBuffer(buf, sizeof(buf), 0);
        CHECK(buf[0] == 1 && buf[1] == 2 && buf[2] == 3 &&
              buf[3] == 4);
    }

    // Initialise: exact key bytes, overwrites poison,
    // idempotent.
    CAEStreamTransformer t;
    std::memset(t.key, 0xAA, sizeof(t.key));
    t.Initialise();
    CHECK(std::memcmp(t.key, kKey, sizeof(kKey)) == 0);
    t.key[0] ^= 0xFF;
    t.Initialise();
    CHECK(std::memcmp(t.key, kKey, sizeof(kKey)) == 0);

    // TransformBuffer on zeros at position 0 reveals the
    // key repeated every 16 bytes.
    {
        uint8 buf[32] = {};
        t.TransformBuffer(buf, sizeof(buf), 0);
        for (int i = 0; i < 32; ++i)
            CHECK(buf[i] == kKey[i & 0xF]);
        // Involution: same call again restores zeros.
        t.TransformBuffer(buf, sizeof(buf), 0);
        for (int i = 0; i < 32; ++i)
            CHECK(buf[i] == 0);
    }

    // Key index follows absolute position, not buffer
    // offset: position 5 starts at key[5] and wraps.
    {
        uint8 buf[16] = {};
        t.TransformBuffer(buf, sizeof(buf), 5);
        for (int i = 0; i < 16; ++i)
            CHECK(buf[i] == kKey[(5 + i) & 0xF]);
    }

    // Chunked calls with continuing position match one
    // whole call; restarting the position does not.
    {
        uint8 whole[40], chunked[40], restarted[40];
        for (int i = 0; i < 40; ++i)
            whole[i] = chunked[i] = restarted[i] =
                static_cast<uint8>(i * 7 + 1);
        t.TransformBuffer(whole, sizeof(whole), 100);
        t.TransformBuffer(chunked, 13, 100);
        t.TransformBuffer(chunked + 13, 27, 113);
        CHECK(std::memcmp(whole, chunked, sizeof(whole)) == 0);
        t.TransformBuffer(restarted, 13, 100);
        t.TransformBuffer(restarted + 13, 27, 100);
        CHECK(std::memcmp(whole, restarted, sizeof(whole)) != 0);
    }

    // Size 0 dereferences nothing: null buffer is safe.
    t.TransformBuffer(nullptr, 0, 12345);

    // Position wraps at 2^64; the key index cycles
    // 13,14,15,0,1,2 across the wrap.
    {
        uint8 buf[6] = {};
        const unsigned long pos =
            std::numeric_limits<unsigned long>::max() - 2;
        t.TransformBuffer(buf, sizeof(buf), pos);
        const int idx[6] = {13, 14, 15, 0, 1, 2};
        for (int i = 0; i < 6; ++i)
            CHECK(buf[i] == kKey[idx[i]]);
    }

    // Global after Initialise transforms like a local.
    {
        AEStreamTransformer.Initialise();
        CHECK(std::memcmp(AEStreamTransformer.key, kKey,
                          sizeof(kKey)) == 0);
        uint8 buf[16] = {};
        AEStreamTransformer.TransformBuffer(buf, sizeof(buf), 0);
        CHECK(std::memcmp(buf, kKey, sizeof(kKey)) == 0);
    }

    if (failures == 0)
        std::printf("all CAEStreamTransformer tests passed\n");
    return failures ? 1 : 0;
}
