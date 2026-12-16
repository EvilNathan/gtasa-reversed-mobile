// Host tests for OALBuffer. No device, no game process.
// No already-reversed external is used, so there are no weak
// stubs; the not-yet-reversed base OALBase (weak-inert stubs
// in collision_stubs.cpp) and the OpenAL entry points get
// strong recording stubs below. No libc/libm/std:: new/delete
// or vtable/typeinfo symbols are stubbed (the OALBase vtable
// comes from defining its virtual dtor). The vptr is never
// asserted. Reversed, NOT verified.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Audio/OALBuffer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- Stub state ---
struct BufferDataCall {
    uint32 buffer;
    int format;
    const void* data;
    uint32 size;
    uint32 frequency;
    std::vector<unsigned char> bytes; // copy, data may be freed
};
struct Stub {
    uint32 nextBufferId = 101;
    std::vector<int> genCounts;
    std::vector<BufferDataCall> dataCalls;
    std::vector<uint32> deletedIds;
};
static Stub g;

static void ResetStub() {
    const uint32 next = g.nextBufferId;
    g = Stub();
    g.nextBufferId = next;
}

// --- OALBase stubs (not reversed yet; strong, overriding the
// weak-inert collision_stubs entries). The dtor body mirrors
// the inlined original: --livingCount only. ---
OSArray<OALBase*> OALBase::trashCan;
uint32 OALBase::livingCount = 0;

OALBase::~OALBase() { --livingCount; }

// --- OpenAL stubs ---
extern "C" {
void alGenBuffers(int n, uint32* buffers) {
    g.genCounts.push_back(n);
    for (int i = 0; i < n; ++i)
        buffers[i] = g.nextBufferId++;
}
void alDeleteBuffers(int n, const uint32* buffers) {
    for (int i = 0; i < n; ++i)
        g.deletedIds.push_back(buffers[i]);
}
void alBufferData(uint32 buffer, int format, const void* data,
                  uint32 size, uint32 frequency) {
    BufferDataCall call{buffer, format, data, size, frequency, {}};
    if (data && size <= 8192) {
        const unsigned char* bytes =
            static_cast<const unsigned char*>(data);
        call.bytes.assign(bytes, bytes + size);
    }
    g.dataCalls.push_back(call);
}
} // extern "C"

int main() {
    // Plain ctor, mono: one gen, data into bufferId,
    // preloopBufferId 0, bufferSize = size, refCount 1.
    ResetStub();
    {
        const uint32 living = OALBase::livingCount;
        unsigned char data[4] = {1, 2, 3, 4};
        OALBuffer* b = new OALBuffer(data, 4, 22050, 1);
        CHECK(b->refCount == 1);
        CHECK(OALBase::livingCount == living + 1);
        CHECK(g.genCounts.size() == 1 && g.genCounts[0] == 1);
        CHECK(b->bufferId != 0);
        CHECK(b->preloopBufferId == 0);
        CHECK(b->bufferSize == 4);
        CHECK(g.dataCalls.size() == 1);
        CHECK(g.dataCalls[0].buffer == b->bufferId);
        CHECK(g.dataCalls[0].format == 0x1101); // MONO16
        CHECK(g.dataCalls[0].data == data);
        CHECK(g.dataCalls[0].size == 4);
        CHECK(g.dataCalls[0].frequency == 22050);
        const uint32 id = b->bufferId;
        delete b; // deletes bufferId only (preloop is 0)
        CHECK(g.deletedIds.size() == 1 && g.deletedIds[0] == id);
        CHECK(OALBase::livingCount == living);
    }

    // Channel quirk: anything != 1 is stereo, even 0 and 3.
    ResetStub();
    {
        unsigned char data[2] = {5, 6};
        OALBuffer* b2 = new OALBuffer(data, 2, 44100, 2);
        OALBuffer* b0 = new OALBuffer(data, 2, 44100, 0);
        OALBuffer* b3 = new OALBuffer(data, 2, 44100, 3);
        CHECK(g.dataCalls.size() == 3);
        CHECK(g.dataCalls[0].format == 0x1103); // STEREO16
        CHECK(g.dataCalls[1].format == 0x1103);
        CHECK(g.dataCalls[2].format == 0x1103);
        delete b2;
        delete b0;
        delete b3;
        CHECK(g.deletedIds.size() == 3);
    }

    // Preloop ctor, small preloop (<= 399): main data goes to
    // preloopBufferId, preloop data tiled 4x into bufferId.
    ResetStub();
    {
        unsigned char data[3] = {10, 20, 30};
        unsigned char preloop[2] = {7, 8};
        OALBuffer* b = new OALBuffer(data, 3, preloop, 2, 8000, 1);
        CHECK(g.genCounts.size() == 1 && g.genCounts[0] == 2);
        CHECK(b->bufferId != 0 && b->preloopBufferId != 0);
        CHECK(b->preloopBufferId == b->bufferId + 1);
        CHECK(b->bufferSize == 5); // preloopSize + size, not tiled
        CHECK(g.dataCalls.size() == 2);
        CHECK(g.dataCalls[0].buffer == b->preloopBufferId);
        CHECK(g.dataCalls[0].data == data);
        CHECK(g.dataCalls[0].size == 3);
        CHECK(g.dataCalls[0].format == 0x1101);
        CHECK(g.dataCalls[0].frequency == 8000);
        CHECK(g.dataCalls[1].buffer == b->bufferId);
        CHECK(g.dataCalls[1].data != preloop); // tiled copy
        CHECK(g.dataCalls[1].size == 8);       // 4 * 2
        const unsigned char tiled[8] = {7, 8, 7, 8, 7, 8, 7, 8};
        CHECK(g.dataCalls[1].bytes.size() == 8 &&
              std::memcmp(g.dataCalls[1].bytes.data(), tiled, 8) == 0);
        const uint32 id = b->bufferId;
        const uint32 preId = b->preloopBufferId;
        delete b; // both deleted, bufferId first
        CHECK(g.deletedIds.size() == 2);
        CHECK(g.deletedIds[0] == id);
        CHECK(g.deletedIds[1] == preId);
    }

    // Threshold boundary: 399 tiles (1596), 400 uploads as-is.
    ResetStub();
    {
        static unsigned char data[4] = {1, 1, 1, 1};
        static unsigned char preloop[400];
        for (int i = 0; i < 400; ++i)
            preloop[i] = static_cast<unsigned char>(i);
        OALBuffer* b399 =
            new OALBuffer(data, 4, preloop, 399, 11025, 2);
        CHECK(g.dataCalls.size() == 2);
        CHECK(g.dataCalls[1].size == 1596);
        CHECK(g.dataCalls[1].data != preloop);
        CHECK(g.dataCalls[1].bytes.size() == 1596);
        CHECK(std::memcmp(g.dataCalls[1].bytes.data(), preloop,
                          399) == 0);
        CHECK(std::memcmp(g.dataCalls[1].bytes.data() + 399,
                          preloop, 399) == 0);
        CHECK(std::memcmp(g.dataCalls[1].bytes.data() + 3 * 399,
                          preloop, 399) == 0);
        CHECK(b399->bufferSize == 403);
        delete b399;

        ResetStub();
        OALBuffer* b400 =
            new OALBuffer(data, 4, preloop, 400, 11025, 2);
        CHECK(g.dataCalls.size() == 2);
        CHECK(g.dataCalls[0].buffer == b400->preloopBufferId);
        CHECK(g.dataCalls[0].size == 4);
        CHECK(g.dataCalls[1].buffer == b400->bufferId);
        CHECK(g.dataCalls[1].data == preloop); // as-is, no copy
        CHECK(g.dataCalls[1].size == 400);
        CHECK(g.dataCalls[1].format == 0x1103);
        CHECK(b400->bufferSize == 404);
        delete b400;
    }

    // Dtor quirks: bufferId 0 is still deleted; a nonzero
    // preloopBufferId is deleted after it. (Fields poked
    // directly; the ids are then zeroed by the dtor, which
    // stack storage lets us observe.)
    ResetStub();
    {
        unsigned char data[1] = {9};
        alignas(OALBuffer) unsigned char storage[sizeof(OALBuffer)];
        OALBuffer* b = new (storage) OALBuffer(data, 1, 8000, 1);
        b->bufferId = 0;
        b->preloopBufferId = 555;
        b->~OALBuffer();
        CHECK(g.deletedIds.size() == 2);
        CHECK(g.deletedIds[0] == 0); // unconditional
        CHECK(g.deletedIds[1] == 555);
        CHECK(b->bufferId == 0);
        CHECK(b->preloopBufferId == 0);
        CHECK(b->bufferSize == 1); // untouched
    }

    assert(failures == 0);
    if (failures == 0)
        std::printf("test_oal_buffer: all checks passed\n");
    return failures ? 1 : 0;
}
