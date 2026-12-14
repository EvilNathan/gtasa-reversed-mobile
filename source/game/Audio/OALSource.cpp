// OALSource -- see OALSource.h. Reimplemented from the
// arm64 disassembly of the locked target build
// (0x339D6C, 0x33A0F0..0x33A90C). Status: reversed, NOT
// yet verified on device. Quirks of the original are
// preserved and marked as such.

#include "OALSource.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// --- Externals (original names; not reversed yet) ---
// OpenAL entry points are defined in the original binary
// itself; OALBase::Release / ~OALBase / OALBuffer ctor+dtor
// and the OALBase statics belong to the not-yet-reversed
// OALBase/OALBuffer classes (declared in OALSource.h).
extern "C" {
void alGenSources(int n, uint32* sources);       // 0x308B94
void alDeleteSources(int n, const uint32* sources); // 0x308FB0
void alSourcei(uint32 source, int param, int value); // 0x30A544
void alSourcef(uint32 source, int param, float value); // 0x3093AC
void alGetSourcei(uint32 source, int param, int* value); // 0x30C7B8
void alSourceQueueBuffers(uint32 source, int n,
                          const uint32* buffers); // 0x30DFAC
void alSourceUnqueueBuffers(uint32 source, int n,
                            uint32* buffers);     // 0x30FF84
void alSourcePlay(uint32 source);  // 0x30D6E0
void alSourcePause(uint32 source); // 0x30DAA4
}

namespace {
constexpr int AL_BUFFER = 0x1009;
constexpr int AL_GAIN = 0x100A;
constexpr int AL_PLAYING = 0x1012;
constexpr int AL_BUFFERS_PROCESSED = 0x1016;
} // namespace

OSArray<OALSource*> OALSource::activeSources; // 0x8BE398

// 0x33A0F0. Base ctor (inlined) sets refCount = 1 and
// increments OALBase::livingCount.
OALSource::OALSource()
    : sourceId(0), type(OST_Uninitialized), oalBuffer(nullptr),
      queuedBuffers(), posOffset(0), curVolume(1.0f),
      curState(0), wasStopped(false) {}

// 0x33A13C (deleting dtor 0x33A354). Quirks: a preloop
// (type 2) oalBuffer is neither detached nor released;
// queuedBuffers elements are not released (only the array
// storage is freed by ~OSArray); if sourceId is 0 the
// source is not removed from activeSources and queued
// buffers are not unqueued. Member/base destruction
// (queuedBuffers, then ~OALBase decrementing livingCount)
// is compiler-generated, as in the original.
OALSource::~OALSource() {
    if (oalBuffer && type != OST_Preloop) {
        if (sourceId)
            alSourcei(sourceId, AL_BUFFER, 0);
        if (oalBuffer)
            oalBuffer->Release();
        oalBuffer = nullptr;
    }
    if (sourceId) {
        if ((static_cast<int32>(type) & ~1) == 2)
            UnqueueBuffers();
        activeSources.Remove(activeSources.Find(this));
        alDeleteSources(1, &sourceId);
        sourceId = 0;
    }
}

// 0x339D6C. Quirk: curState is zeroed unconditionally (not
// read back from OpenAL); only preloop sources requeue
// their (single) bufferId once per processed buffer, with
// no null check on oalBuffer.
void OALSource::Update() {
    curState = 0;
    if (type != OST_Preloop)
        return;
    int32 processed = 0;
    alGetSourcei(sourceId, AL_BUFFERS_PROCESSED, &processed);
    while (processed-- != 0) {
        uint32 bufferId = 0;
        alSourceUnqueueBuffers(sourceId, 1, &bufferId);
        alSourceQueueBuffers(sourceId, 1, &oalBuffer->bufferId);
    }
}

// 0x33A274. Each processed buffer is matched against both
// bufferId and preloopBufferId of the queued buffers;
// posOffset accumulates the matched bufferSize. Unmatched
// ids are silently dropped.
void OALSource::UnqueueBuffers() {
    int32 processed = 0;
    alGetSourcei(sourceId, AL_BUFFERS_PROCESSED, &processed);
    while (processed-- != 0) {
        uint32 bufferId = 0;
        alSourceUnqueueBuffers(sourceId, 1, &bufferId);
        for (uint32 i = 0; i < queuedBuffers.numEntries; ++i) {
            OALBuffer* buffer = queuedBuffers.dataPtr[i];
            if (buffer->bufferId == bufferId ||
                buffer->preloopBufferId == bufferId) {
                posOffset += buffer->bufferSize;
                queuedBuffers.Remove(i);
                if (buffer)
                    buffer->Release();
                break;
            }
        }
    }
}

// 0x33A378. Quirk: even if alGenSources leaves sourceId 0,
// the source is added to activeSources and alSourcei is
// still called with it.
void OALSource::ObtainSource() {
    if (sourceId)
        return;
    alGenSources(1, &sourceId);
    activeSources.Add(this);
    if (oalBuffer && type != OST_Preloop)
        alSourcei(sourceId, AL_BUFFER, oalBuffer->bufferId);
}

// 0x33A47C. The OALBuffer ctor is inlined in the original;
// calling it here is identical (verified against 0x339DE8).
// Quirk: type is derived from the new buffer's
// preloopBufferId, which that ctor always zeroes, so this
// always yields OST_Static. The AddRef/Release pair nets
// the ctor's initial reference into oalBuffer's ownership.
void OALSource::SetData(void* data, uint32 size,
                        uint32 frequency, uint32 channels) {
    OALBuffer* buffer =
        new OALBuffer(data, size, frequency, channels);
    if (oalBuffer)
        oalBuffer->Release();
    oalBuffer = nullptr;
    type = buffer->preloopBufferId ? OST_Preloop : OST_Static;
    if (sourceId)
        alSourcei(sourceId, AL_BUFFER, buffer->bufferId);
    oalBuffer = buffer;
    buffer->AddRef();
    buffer->Release();
}

// 0x33A57C. No null check on buffer (the old buffer is
// released before buffer is dereferenced).
void OALSource::SetBuffer(OALBuffer* buffer) {
    if (oalBuffer)
        oalBuffer->Release();
    oalBuffer = nullptr;
    type = buffer->preloopBufferId ? OST_Preloop : OST_Static;
    if (sourceId)
        alSourcei(sourceId, AL_BUFFER, buffer->bufferId);
    oalBuffer = buffer;
    buffer->AddRef();
}

// 0x33A5E4
void OALSource::SetZero(uint32 size, uint32 frequency) {
    void* data = std::malloc(size);
    std::memset(data, 0, size);
    SetData(data, size, frequency, 1);
    std::free(data);
}

// 0x33A650
void OALSource::SetStream() { type = OST_Streaming; }

// 0x33A65C. Does not set type; callers use SetStream.
void OALSource::QueueBuffer(OALBuffer* buffer) {
    ObtainSource();
    UnqueueBuffers();
    alSourceQueueBuffers(sourceId, 1, &buffer->bufferId);
    queuedBuffers.Add(buffer);
    buffer->AddRef();
}

// 0x33A72C. curState/wasStopped are left untouched.
void OALSource::Pause() {
    ObtainSource();
    alSourcePause(sourceId);
}

// 0x33A750. Preloop sources queue preloopBufferId once and
// bufferId ten times (unrolled in the original), with no
// null check on oalBuffer.
void OALSource::Play() {
    ObtainSource();
    if (type == OST_Preloop) {
        UnqueueBuffers();
        alSourceQueueBuffers(sourceId, 1,
                             &oalBuffer->preloopBufferId);
        for (int i = 0; i < 10; ++i)
            alSourceQueueBuffers(sourceId, 1,
                                 &oalBuffer->bufferId);
    }
    alSourcePlay(sourceId);
    curState = AL_PLAYING;
    wasStopped = false;
}

// 0x33A874. Inverse of SetVolume: -8.65617f is the exact
// constant at 0x739064 in the locked build.
float OALSource::GetVolume() {
    return std::log(1.0f / curVolume) * -8.65617f;
}

// 0x33A8A0. curVolume = min(1, 2^(volume/6)); OpenAL is
// only touched when the value actually changes.
void OALSource::SetVolume(float volume) {
    ObtainSource();
    float gain = 1.0f / std::exp2(volume / -6.0f);
    gain = std::fmin(gain, 1.0f);
    if (curVolume != gain) {
        curVolume = gain;
        alSourcef(sourceId, AL_GAIN, gain);
    }
}
