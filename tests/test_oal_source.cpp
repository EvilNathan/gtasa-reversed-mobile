// Host tests for OALSource. No device, no game process.
// None of the externals (OALBase, OALBuffer, OpenAL) are
// reversed yet, so their recording stubs below are strong;
// no libc/libm/std:: new/delete or vtable/typeinfo symbols
// of OALSource itself are stubbed.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Audio/OALSource.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// --- Stub state ---
struct Stub {
    uint32 nextSourceId = 41;
    uint32 nextBufferId = 101;
    int genSourcesCalls = 0;
    int deleteSourcesCalls = 0;
    uint32 lastDeletedSource = 0;
    std::vector<uint32> sourceiSources;
    std::vector<int> sourceiParams;
    std::vector<int> sourceiValues;
    std::vector<uint32> sourcefSources;
    std::vector<int> sourcefParams;
    std::vector<float> sourcefValues;
    int getSourceiCalls = 0;
    int processed = 0; // AL_BUFFERS_PROCESSED answer
    std::vector<uint32> unqueueIds; // handed out in order
    size_t unqueuePos = 0;
    int unqueueCalls = 0;
    std::vector<uint32> queuedIds;
    std::vector<uint32> playedSources;
    std::vector<uint32> pausedSources;
    int releaseCalls = 0;
    int bufferCtorCalls = 0;
    uint32 bufferCtorSize = 0;
    uint32 bufferCtorFreq = 0;
    uint32 bufferCtorChannels = 0;
    long bufferCtorDataSum = -1;
};
static Stub g;

static void ResetStub() {
    const uint32 nextSource = g.nextSourceId;
    const uint32 nextBuffer = g.nextBufferId;
    g = Stub();
    g.nextSourceId = nextSource;
    g.nextBufferId = nextBuffer;
}

// --- OALBase stubs (not reversed yet) ---
OSArray<OALBase*> OALBase::trashCan;
uint32 OALBase::livingCount = 0;

OALBase::~OALBase() { --livingCount; }

// Recording Release: decrement only, never deletes, so the
// tests keep ownership and can inspect refCounts.
void OALBase::Release() {
    ++g.releaseCalls;
    --refCount;
}

// --- OALBuffer stubs (not reversed yet) ---
OALBuffer::OALBuffer(void* data, uint32 size, uint32 frequency,
                     uint32 channels)
    : bufferId(g.nextBufferId++), preloopBufferId(0),
      bufferSize(size) {
    ++g.bufferCtorCalls;
    g.bufferCtorSize = size;
    g.bufferCtorFreq = frequency;
    g.bufferCtorChannels = channels;
    g.bufferCtorDataSum = 0;
    const unsigned char* bytes =
        static_cast<const unsigned char*>(data);
    for (uint32 i = 0; i < size; ++i)
        g.bufferCtorDataSum += bytes[i];
}
OALBuffer::~OALBuffer() = default;

// --- OpenAL stubs ---
extern "C" {
void alGenSources(int n, uint32* sources) {
    ++g.genSourcesCalls;
    for (int i = 0; i < n; ++i)
        sources[i] = g.nextSourceId++;
}
void alDeleteSources(int n, const uint32* sources) {
    ++g.deleteSourcesCalls;
    if (n > 0)
        g.lastDeletedSource = sources[0];
}
void alSourcei(uint32 source, int param, int value) {
    g.sourceiSources.push_back(source);
    g.sourceiParams.push_back(param);
    g.sourceiValues.push_back(value);
}
void alSourcef(uint32 source, int param, float value) {
    g.sourcefSources.push_back(source);
    g.sourcefParams.push_back(param);
    g.sourcefValues.push_back(value);
}
void alGetSourcei(uint32, int param, int* value) {
    ++g.getSourceiCalls;
    CHECK(param == 0x1016); // AL_BUFFERS_PROCESSED
    *value = g.processed;
}
void alSourceQueueBuffers(uint32, int n, const uint32* buffers) {
    for (int i = 0; i < n; ++i)
        g.queuedIds.push_back(buffers[i]);
}
void alSourceUnqueueBuffers(uint32, int n, uint32* buffers) {
    ++g.unqueueCalls;
    for (int i = 0; i < n; ++i)
        buffers[i] = g.unqueuePos < g.unqueueIds.size()
                         ? g.unqueueIds[g.unqueuePos++]
                         : 0;
}
void alSourcePlay(uint32 source) {
    g.playedSources.push_back(source);
}
void alSourcePause(uint32 source) {
    g.pausedSources.push_back(source);
}
} // extern "C"

static OALBuffer* MakeBuffer(uint32 size, uint32 preloopId = 0) {
    unsigned char data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    OALBuffer* buffer = new OALBuffer(data, size, 22050, 1);
    buffer->preloopBufferId = preloopId;
    return buffer;
}

int main() {
    // Ctor defaults + livingCount.
    ResetStub();
    {
        const uint32 living = OALBase::livingCount;
        OALSource* s = new OALSource();
        CHECK(s->refCount == 1);
        CHECK(OALBase::livingCount == living + 1);
        CHECK(s->sourceId == 0);
        CHECK(s->type == OST_Uninitialized);
        CHECK(s->oalBuffer == nullptr);
        CHECK(s->queuedBuffers.numAlloced == 0);
        CHECK(s->queuedBuffers.numEntries == 0);
        CHECK(s->queuedBuffers.dataPtr == nullptr);
        CHECK(s->posOffset == 0);
        CHECK_F(s->curVolume, 1.0f);
        CHECK(s->curState == 0);
        CHECK(!s->wasStopped);
        delete s; // no sourceId: no AL delete, no active entry
        CHECK(g.deleteSourcesCalls == 0);
        CHECK(OALBase::livingCount == living);
        CHECK(OALSource::activeSources.numEntries == 0);
    }

    // ObtainSource: generates once, registers, attaches a
    // static buffer; second call is a no-op.
    ResetStub();
    {
        OALSource* s = new OALSource();
        OALBuffer* b = MakeBuffer(64);
        s->SetBuffer(b); // no sourceId yet: no alSourcei
        CHECK(s->type == OST_Static);
        CHECK(b->refCount == 2);
        CHECK(g.sourceiParams.empty());
        s->ObtainSource();
        CHECK(s->sourceId != 0);
        CHECK(g.genSourcesCalls == 1);
        CHECK(OALSource::activeSources.numEntries == 1);
        CHECK(OALSource::activeSources.dataPtr[0] == s);
        CHECK(g.sourceiParams.size() == 1);
        CHECK(g.sourceiParams[0] == 0x1009); // AL_BUFFER
        CHECK(g.sourceiValues[0] == static_cast<int>(b->bufferId));
        s->ObtainSource();
        CHECK(g.genSourcesCalls == 1);
        CHECK(OALSource::activeSources.numEntries == 1);
        const uint32 id = s->sourceId;
        delete s; // detaches + releases buffer, deletes source
        CHECK(g.sourceiParams.size() == 2);
        CHECK(g.sourceiValues[1] == 0);
        CHECK(b->refCount == 1);
        CHECK(g.deleteSourcesCalls == 1);
        CHECK(g.lastDeletedSource == id);
        CHECK(OALSource::activeSources.numEntries == 0);
        delete b;
    }

    // SetBuffer with a preloop id -> OST_Preloop, and the
    // dtor quirk: preloop buffer is NOT released.
    ResetStub();
    {
        OALSource* s = new OALSource();
        OALBuffer* b = MakeBuffer(32, 777);
        s->SetBuffer(b);
        CHECK(s->type == OST_Preloop);
        s->ObtainSource(); // preloop: no alSourcei attach
        CHECK(g.sourceiParams.empty());
        const int releases = g.releaseCalls;
        delete s;
        CHECK(g.releaseCalls == releases); // quirk preserved
        CHECK(b->refCount == 2);
        delete b;
    }

    // SetData creates its own buffer (always OST_Static),
    // releases the old one, nets refCount 1.
    ResetStub();
    {
        OALSource* s = new OALSource();
        OALBuffer* old = MakeBuffer(16);
        s->SetBuffer(old);
        s->ObtainSource();
        unsigned char data[4] = {9, 9, 9, 9};
        const int ctors = g.bufferCtorCalls;
        s->SetData(data, 4, 44100, 2);
        CHECK(g.bufferCtorCalls == ctors + 1);
        CHECK(g.bufferCtorSize == 4);
        CHECK(g.bufferCtorFreq == 44100);
        CHECK(g.bufferCtorChannels == 2);
        CHECK(g.bufferCtorDataSum == 36);
        CHECK(s->type == OST_Static);
        CHECK(s->oalBuffer != old);
        CHECK(s->oalBuffer->refCount == 1);
        CHECK(old->refCount == 1); // released once
        CHECK(g.sourceiValues.back() ==
              static_cast<int>(s->oalBuffer->bufferId));
        OALBuffer* created = s->oalBuffer;
        delete s;
        CHECK(created->refCount == 0);
        delete created;
        delete old;
    }

    // SetZero feeds zeroed mono data through SetData.
    ResetStub();
    {
        OALSource* s = new OALSource();
        s->SetZero(128, 8000);
        CHECK(g.bufferCtorSize == 128);
        CHECK(g.bufferCtorFreq == 8000);
        CHECK(g.bufferCtorChannels == 1);
        CHECK(g.bufferCtorDataSum == 0);
        CHECK(s->type == OST_Static);
        OALBuffer* created = s->oalBuffer;
        delete s;
        delete created;
    }

    // QueueBuffer + UnqueueBuffers: matching by bufferId and
    // preloopBufferId, posOffset accumulation, removal,
    // unmatched id dropped. Also OSArray growth capacity.
    ResetStub();
    {
        OALSource* s = new OALSource();
        s->SetStream();
        CHECK(s->type == OST_Streaming);
        OALBuffer* b1 = MakeBuffer(100);
        OALBuffer* b2 = MakeBuffer(200, 555);
        OALBuffer* b3 = MakeBuffer(300);
        s->QueueBuffer(b1);
        CHECK(s->sourceId != 0); // ObtainSource inside
        CHECK(s->queuedBuffers.numEntries == 1);
        CHECK(s->queuedBuffers.numAlloced == 4); // 4*1/3+3
        CHECK(b1->refCount == 2);
        CHECK(g.queuedIds.size() == 1 &&
              g.queuedIds[0] == b1->bufferId);
        s->QueueBuffer(b2);
        s->QueueBuffer(b3);
        CHECK(s->queuedBuffers.numEntries == 3);
        g.processed = 3;
        g.unqueueIds = {b2->preloopBufferId, 999999, b1->bufferId};
        s->UnqueueBuffers();
        CHECK(g.unqueueCalls == 3);
        CHECK(s->posOffset == 300); // 200 + 100, unmatched skipped
        CHECK(s->queuedBuffers.numEntries == 1);
        CHECK(s->queuedBuffers.dataPtr[0] == b3);
        CHECK(b1->refCount == 1);
        CHECK(b2->refCount == 1);
        CHECK(b3->refCount == 2);
        // Dtor of a streaming source unqueues the rest.
        g.processed = 1;
        g.unqueueIds = {b3->bufferId};
        g.unqueuePos = 0;
        delete s;
        CHECK(b3->refCount == 1);
        CHECK(OALSource::activeSources.numEntries == 0);
        delete b1;
        delete b2;
        delete b3;
    }

    // OSArray growth: capacities 4 then 9 at the 5th entry.
    ResetStub();
    {
        OALSource* s = new OALSource();
        std::vector<OALBuffer*> buffers;
        for (int i = 0; i < 5; ++i) {
            buffers.push_back(MakeBuffer(8));
            s->QueueBuffer(buffers.back());
        }
        CHECK(s->queuedBuffers.numEntries == 5);
        CHECK(s->queuedBuffers.numAlloced == 9); // 4*5/3+3
        for (int i = 0; i < 5; ++i)
            CHECK(s->queuedBuffers.dataPtr[i] == buffers[i]);
        g.processed = 0;
        delete s; // queued refs leak by design (quirk)
        for (OALBuffer* b : buffers)
            delete b;
    }

    // Update: non-preloop only zeroes curState; preloop
    // requeues bufferId once per processed buffer.
    ResetStub();
    {
        OALSource* s = new OALSource();
        s->curState = 0x1012;
        s->Update();
        CHECK(s->curState == 0);
        CHECK(g.getSourceiCalls == 0);
        OALBuffer* b = MakeBuffer(32, 777);
        s->SetBuffer(b);
        s->ObtainSource();
        s->curState = 0x1012;
        g.processed = 2;
        g.unqueueIds = {b->bufferId, b->bufferId};
        s->Update();
        CHECK(s->curState == 0);
        CHECK(g.unqueueCalls == 2);
        CHECK(g.queuedIds.size() == 2);
        CHECK(g.queuedIds[0] == b->bufferId);
        CHECK(g.queuedIds[1] == b->bufferId);
        delete s;
        delete b;
    }

    // Play/Pause: preloop queues preloop id + 10x buffer id;
    // static queues nothing. State fields per original.
    ResetStub();
    {
        OALSource* s = new OALSource();
        OALBuffer* b = MakeBuffer(32, 777);
        s->SetBuffer(b);
        s->wasStopped = true;
        s->Play();
        CHECK(g.queuedIds.size() == 11);
        CHECK(g.queuedIds[0] == 777);
        for (size_t i = 1; i < g.queuedIds.size(); ++i)
            CHECK(g.queuedIds[i] == b->bufferId);
        CHECK(g.playedSources.size() == 1);
        CHECK(g.playedSources[0] == s->sourceId);
        CHECK(s->curState == 0x1012); // AL_PLAYING
        CHECK(!s->wasStopped);
        s->Pause();
        CHECK(g.pausedSources.size() == 1);
        CHECK(s->curState == 0x1012); // untouched by Pause
        delete s;
        delete b;

        ResetStub();
        OALSource* s2 = new OALSource();
        OALBuffer* b2 = MakeBuffer(32);
        s2->SetBuffer(b2);
        s2->Play();
        CHECK(g.queuedIds.empty());
        CHECK(g.playedSources.size() == 1);
        delete s2;
        delete b2;
    }

    // Volume: gain = min(1, 2^(v/6)), AL only on change;
    // GetVolume inverts it.
    ResetStub();
    {
        OALSource* s = new OALSource();
        s->SetVolume(0.0f); // gain 1 == curVolume: no AL call
        CHECK_F(s->curVolume, 1.0f);
        CHECK(g.sourcefValues.empty());
        CHECK(s->sourceId != 0); // ObtainSource still ran
        s->SetVolume(-6.0f);
        CHECK_F(s->curVolume, 0.5f);
        CHECK(g.sourcefValues.size() == 1);
        CHECK(g.sourcefParams[0] == 0x100A); // AL_GAIN
        CHECK_F(g.sourcefValues[0], 0.5f);
        CHECK_F(s->GetVolume(), -6.0f);
        s->SetVolume(-6.0f); // unchanged: no AL call
        CHECK(g.sourcefValues.size() == 1);
        s->SetVolume(6.0f); // clamped to 1
        CHECK_F(s->curVolume, 1.0f);
        CHECK(g.sourcefValues.size() == 2);
        CHECK_F(s->GetVolume(), 0.0f);
        delete s;
    }

    // activeSources removal from the middle.
    ResetStub();
    {
        OALSource* a = new OALSource();
        OALSource* b = new OALSource();
        OALSource* c = new OALSource();
        a->ObtainSource();
        b->ObtainSource();
        c->ObtainSource();
        CHECK(OALSource::activeSources.numEntries == 3);
        delete b;
        CHECK(OALSource::activeSources.numEntries == 2);
        CHECK(OALSource::activeSources.dataPtr[0] == a);
        CHECK(OALSource::activeSources.dataPtr[1] == c);
        delete a;
        delete c;
        CHECK(OALSource::activeSources.numEntries == 0);
    }

    assert(failures == 0);
    if (failures == 0)
        std::printf("test_oal_source: all checks passed\n");
    return failures ? 1 : 0;
}
