// Host tests for _rpGeometryStreamBuilder::WriteStreamInfo
// (reversed, not device-verified). The one external,
// RwStreamWriteInt32, is stubbed weak below so a real
// definition wins if linked later. No libc/libm/std::/
// new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RpGeometryStreamBuilder.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

// Weak stub recording every call; returns the stream like
// the original (0x27CBE4), or nullptr on call failAt
// (1-based, 0 = never).
static RwStream* stubStream[8];
static const int32* stubPtr[8];
static int32 stubValue[8];
static uint32 stubNumBytes[8];
static int stubCalls;
static int stubFailAt;

__attribute__((weak)) RwStream* RwStreamWriteInt32(
    RwStream* stream, const int32* ints, uint32 numBytes) {
    if (stubCalls < 8) {
        stubStream[stubCalls] = stream;
        stubPtr[stubCalls] = ints;
        stubValue[stubCalls] = *ints;
        stubNumBytes[stubCalls] = numBytes;
    }
    stubCalls++;
    if (stubCalls == stubFailAt)
        return nullptr;
    return stream;
}

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static void ResetStub(int failAt) {
    stubCalls = 0;
    stubFailAt = failAt;
}

int main() {
    RwStream* stream =
        reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1234));

    _rpGeometryStreamBuilder b;
    b.type = VAT_Color2;          // 6
    b.desc.enabled = true;        // not written
    b.desc.normalized = true;     // 1
    b.desc.count = 3;
    b.desc.stride = 32;
    b.desc.offset = 16;
    b.desc.format = VAF_UShort;   // 4
    b.buffer = &b;                // not written
    b.ownsBuffer = true;          // not written

    // Success: 6 writes, order type/format/normalized/
    // count/stride/offset, each numBytes=4 to the same
    // stream, each through a copy (not the field address).
    ResetStub(0);
    CHECK(b.WriteStreamInfo(stream));
    CHECK(stubCalls == 6);
    const int32 want[] = {6, 4, 1, 3, 32, 16};
    for (int i = 0; i < 6; i++) {
        CHECK(stubValue[i] == want[i]);
        CHECK(stubNumBytes[i] == 4);
        CHECK(stubStream[i] == stream);
    }
    CHECK(static_cast<const void*>(stubPtr[0]) !=
          static_cast<const void*>(&b.type));
    CHECK(static_cast<const void*>(stubPtr[3]) !=
          static_cast<const void*>(&b.desc.count));

    // enabled/buffer/ownsBuffer never reach the stream:
    // flipping them changes nothing.
    b.desc.enabled = false;
    b.buffer = nullptr;
    b.ownsBuffer = false;
    ResetStub(0);
    CHECK(b.WriteStreamInfo(stream));
    CHECK(stubCalls == 6);
    for (int i = 0; i < 6; i++)
        CHECK(stubValue[i] == want[i]);

    // normalized=false writes 0; a raw non-0/1 byte is
    // written zero-extended as-is (ldrb quirk).
    b.desc.normalized = false;
    ResetStub(0);
    CHECK(b.WriteStreamInfo(stream));
    CHECK(stubValue[2] == 0);
    const uint8 raw = 0x7F;
    std::memcpy(&b.desc.normalized, &raw, 1);
    ResetStub(0);
    CHECK(b.WriteStreamInfo(stream));
    CHECK(stubValue[2] == 0x7F);
    b.desc.normalized = true;

    // uint32 fields are bit-copied into the int32.
    b.desc.count = 0xFFFFFFFFu;
    b.desc.stride = 0x80000000u;
    b.desc.offset = 0xFFFFFFFEu;
    ResetStub(0);
    CHECK(b.WriteStreamInfo(stream));
    CHECK(stubValue[3] == -1);
    CHECK(stubValue[4] == INT32_MIN);
    CHECK(stubValue[5] == -2);
    b.desc.count = 3;
    b.desc.stride = 32;
    b.desc.offset = 16;

    // First null return stops the sequence: false after
    // exactly that many calls, for every position.
    for (int failAt = 1; failAt <= 6; failAt++) {
        ResetStub(failAt);
        CHECK(!b.WriteStreamInfo(stream));
        CHECK(stubCalls == failAt);
    }

    // Null stream: the original callee returns it unchanged,
    // so the first check trips (stub mimics that here).
    ResetStub(0);
    CHECK(!b.WriteStreamInfo(nullptr));
    CHECK(stubCalls == 1);
    CHECK(stubValue[0] == 6);

    if (failures == 0)
        std::printf(
            "test_rp_geometry_stream_builder: all checks "
            "passed\n");
    return failures ? 1 : 0;
}
