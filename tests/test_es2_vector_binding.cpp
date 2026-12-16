// Host tests for ES2VectorBinding::Apply (reversed, not
// device-verified). The one external it uses, the renderQueue
// TU global, is stubbed weak here so a real definition wins
// when linked. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs, no vptr asserts.

#undef NDEBUG
#include "../source/game/Renderer/ES2VectorBinding.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>

// ---- weak stub for the external ---------------------------------

__attribute__((weak)) void* renderQueue asm("renderQueue");

// ---- helpers ----------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

alignas(16) static char g_queue[0x430];
alignas(16) static char g_stream[0x100];
static const char kSentinel = (char)0xAA;

template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}
static void ResetQueue(int cursorOff = 0) {
    std::memset(g_queue, 0x5A, sizeof(g_queue));
    std::memset(g_stream, kSentinel, sizeof(g_stream));
    QField<char*>(0x418) = g_stream; // mainPointer (committed)
    QField<char*>(0x420) = g_stream + cursorOff; // mainWorkPointer
    QField<int32>(0x428) = 0x12345678; // curQueueingCommand
    renderQueue = g_queue;
}
static int CursorOff() {
    return (int)(QField<char*>(0x420) - g_stream);
}
static uint32 StreamU32(int off) {
    uint32 v;
    std::memcpy(&v, g_stream + off, 4);
    return v;
}
static float StreamF32(int off) {
    float v;
    std::memcpy(&v, g_stream + off, 4);
    return v;
}
static bool StreamSentinel(int off, int bytes) {
    for (int i = 0; i < bytes; i++)
        if (g_stream[off + i] != kSentinel)
            return false;
    return true;
}
static ES2VectorBinding MakeBinding(uint32 numVals) {
    ES2VectorBinding b;
    b.uniformID = 9;
    b.isDirty = true;
    b.value = RQVector(1.5f, -2.5f, 3.25f, -4.75f);
    b.numVals = numVals;
    return b;
}

int main() {
    // Ctor defaults (inline in ES2Shader.h) + the -2 sentinel
    // passes the uniformID gate (quirk): numVals 4 enqueues.
    {
        ResetQueue();
        ES2VectorBinding b;
        CHECK(b.uniformID == -2 && b.isDirty && b.numVals == 4);
        CHECK(b.value.arr[0] == 1.0f && b.value.arr[3] == 1.0f);
        b.Apply(5);
        CHECK(StreamU32(0) == 3); // opcode numVals-1
        CHECK(StreamU32(4) == 5); // index verbatim
        for (int i = 0; i < 4; i++)
            CHECK(StreamF32(8 + 4 * i) == 1.0f);
        CHECK(CursorOff() == 24);
        CHECK(!b.isDirty);
        // Second Apply is a no-op now that isDirty is clear.
        b.Apply(6);
        CHECK(CursorOff() == 24);
        CHECK(StreamSentinel(24, 16));
    }

    // Payload shapes per numVals, incl. the unwritten gaps
    // (arr[1] never written for numVals 2..3: quirk).
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(1);
        b.Apply(23);
        CHECK(StreamU32(0) == 0 && StreamU32(4) == 23);
        CHECK(StreamF32(8) == 1.5f);
        CHECK(StreamSentinel(12, 4));
        CHECK(CursorOff() == 16 && !b.isDirty);
    }
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(2);
        b.Apply(0xDEADBEEFu); // index verbatim, unchecked
        CHECK(StreamU32(0) == 1 && StreamU32(4) == 0xDEADBEEFu);
        CHECK(StreamF32(8) == 1.5f);
        CHECK(StreamSentinel(12, 4)); // arr[1] NOT written
        CHECK(CursorOff() == 16 && !b.isDirty);
    }
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(3);
        b.Apply(7);
        CHECK(StreamU32(0) == 2 && StreamU32(4) == 7);
        CHECK(StreamF32(8) == 1.5f);   // arr[0]
        CHECK(StreamSentinel(12, 4));   // gap, arr[1] missing
        CHECK(StreamF32(16) == 3.25f);  // arr[2] at +8
        CHECK(StreamSentinel(20, 4));   // gap
        CHECK(CursorOff() == 24 && !b.isDirty);
    }
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(4);
        b.uniformID = -7; // any value but -1 passes
        b.Apply(0);
        CHECK(StreamU32(0) == 3 && StreamU32(4) == 0);
        CHECK(StreamF32(8) == 1.5f && StreamF32(12) == -2.5f);
        CHECK(StreamF32(16) == 3.25f && StreamF32(20) == -4.75f);
        CHECK(CursorOff() == 24 && !b.isDirty);
        // Binding fields other than isDirty are untouched.
        CHECK(b.uniformID == -7 && b.numVals == 4);
        CHECK(b.value.arr[1] == -2.5f);
        // Queue commit/mirror fields are untouched.
        CHECK(QField<char*>(0x418) == g_stream);
        CHECK(QField<int32>(0x428) == 0x12345678);
    }

    // Misaligned cursor: opcode/index written unaligned, the
    // payload is aligned up to 8, padding stays sentinel.
    {
        ResetQueue(4);
        ES2VectorBinding b = MakeBinding(2);
        b.Apply(11);
        CHECK(StreamSentinel(0, 4));
        CHECK(StreamU32(4) == 1 && StreamU32(8) == 11);
        CHECK(StreamSentinel(12, 4)); // alignment padding
        CHECK(StreamF32(16) == 1.5f);
        CHECK(StreamSentinel(20, 4));
        CHECK(CursorOff() == 24 && !b.isDirty);
    }

    // !isDirty: nothing touched, whatever the other fields.
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(99);
        b.isDirty = false;
        b.uniformID = -1;
        b.Apply(3);
        CHECK(CursorOff() == 0);
        CHECK(StreamSentinel(0, 32));
        CHECK(!b.isDirty);
    }

    // uniformID == -1: nothing enqueued, isDirty stays set
    // (quirk), down to the raw byte value.
    {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(4);
        b.uniformID = -1;
        std::memset((char*)&b + 4, 0x7F, 1); // raw isDirty byte
        b.Apply(3);
        CHECK(CursorOff() == 0);
        CHECK(StreamSentinel(0, 32));
        CHECK(((const unsigned char*)&b)[4] == 0x7F);
    }

    // numVals outside 1..4: nothing enqueued, isDirty cleared
    // (quirk). Includes 0 and a huge unsigned value.
    for (uint32 bad : {0u, 5u, 0xFFFFFFFFu}) {
        ResetQueue();
        ES2VectorBinding b = MakeBinding(bad);
        b.Apply(3);
        CHECK(CursorOff() == 0);
        CHECK(StreamSentinel(0, 32));
        CHECK(!b.isDirty);
        CHECK(b.numVals == bad);
    }

    if (failures == 0)
        std::printf("test_es2_vector_binding: all checks passed\n");
    return failures ? 1 : 0;
}
