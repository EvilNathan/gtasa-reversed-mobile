// Host tests for CAEWaveDecoder. No device, no game
// process. All stubbed externals are not yet reversed
// (CAEDataStream, CAEStreamingDecoder base; both have
// weak-inert stubs in collision_stubs.cpp), so the stubs
// here are strong. No libc/std:: new/delete/vtable/
// typeinfo symbols of this class are stubbed.
#include <cstdio>
#include <cstring>

#include "../source/game/Audio/AEWaveDecoder.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- stub state -------------------------------------------------
static struct {
    long fillResult = 44;
    WaveHeader header{};
    bool writeHeader = true;
    void* fillBuffer = nullptr;
    unsigned long fillSize = 0;
    int fillCalls = 0;
    long position = 44;
    long seekOffset = -1;
    int seekWhence = -1;
    int seekCalls = 0;
} S;

long CAEDataStream_FillBuffer(CAEDataStream*, void*,
                              unsigned long)
    asm("_ZN13CAEDataStream10FillBufferEPvm");
long CAEDataStream_FillBuffer(CAEDataStream*, void* buffer,
                              unsigned long size) {
    ++S.fillCalls;
    S.fillBuffer = buffer;
    S.fillSize = size;
    if (S.writeHeader && size == sizeof(WaveHeader))
        std::memcpy(buffer, &S.header, sizeof(WaveHeader));
    return S.fillResult;
}
long CAEDataStream_GetCurrentPosition(CAEDataStream*)
    asm("_ZN13CAEDataStream18GetCurrentPositionEv");
long CAEDataStream_GetCurrentPosition(CAEDataStream*) {
    return S.position;
}
long CAEDataStream_Seek(CAEDataStream*, long, int)
    asm("_ZN13CAEDataStream4SeekEli");
long CAEDataStream_Seek(CAEDataStream*, long offset, int whence) {
    ++S.seekCalls;
    S.seekOffset = offset;
    S.seekWhence = whence;
    return 0;
}

// Base class (not yet reversed).
CAEStreamingDecoder::~CAEStreamingDecoder() = default;
void* CAEStreamingDecoder::GetHeader() { return nullptr; }

static void scriptHeader(uint32 rate, uint32 dataSize) {
    S.header = WaveHeader{}; // magic left zero on purpose
    S.header.wChnls = 2;
    S.header.dwSRate = rate;
    S.header.BitsPerSample = 16;
    S.header.dwDataSize = dataSize;
    S.fillResult = 44;
    S.writeHeader = true;
}

int main() {
    CAEDataStream stream{};
    stream.m_ID = 42;

    // Ctor: both stream pointers, not initialised.
    {
        CAEWaveDecoder d(&stream);
        CHECK(!d.m_bInitialised);
        CHECK(d.m_pStream == &stream);
        CHECK(d.CAEStreamingDecoder::m_pStream == &stream);
        CHECK(d.GetSampleRate() == -1);
        CHECK(d.GetStreamLengthMs() == -1);
        CHECK(d.GetStreamPlayTimeMs() == -1);
        CHECK(d.GetStreamID() == 42);
        d.SetCursor(1000); // not initialised: no seek
        CHECK(S.seekCalls == 0);
    }

    // Initialise success (zero magic accepted: no RIFF
    // check). 1411200 bytes at 44100*4 B/s = 8000 ms.
    {
        CAEWaveDecoder d(&stream);
        scriptHeader(44100, 1411200);
        CHECK(d.Initialise());
        CHECK(d.m_bInitialised);
        CHECK(S.fillSize == 44);
        CHECK(S.fillBuffer == &d.m_header);
        CHECK(d.m_header.dwSRate == 44100);
        CHECK(d.GetSampleRate() == 44100);
        CHECK(d.GetStreamLengthMs() == 8000);

        // Play time: (88244-44) bytes at 22050 Hz = 1000 ms
        // after re-scripting the rate in place.
        d.m_header.dwSRate = 22050;
        S.position = 44;
        CHECK(d.GetStreamPlayTimeMs() == 0);
        S.position = 88244;
        CHECK(d.GetStreamPlayTimeMs() == 1000);

        // SetCursor: 1000 ms -> 88200+44; 5 ms -> 485,
        // rounded up to even 486. Absolute seek.
        d.SetCursor(1000);
        CHECK(S.seekOffset == 88244 && S.seekWhence == 0);
        d.SetCursor(5);
        CHECK(S.seekOffset == 486);

        // FillBuffer passes through, *flag untouched.
        uint8 buf[16];
        int flag = 7;
        S.writeHeader = false;
        S.fillResult = 13;
        CHECK(d.FillBuffer(buf, sizeof(buf), &flag) == 13);
        CHECK(flag == 7);
        CHECK(S.fillBuffer == buf && S.fillSize == sizeof(buf));

        // Failed re-Initialise clears m_bInitialised.
        S.fillResult = 43;
        CHECK(!d.Initialise());
        CHECK(!d.m_bInitialised);
        CHECK(d.GetSampleRate() == -1);
    }

    // Initialise rejections: short read, bits, channels.
    {
        CAEWaveDecoder d(&stream);
        scriptHeader(44100, 1411200);
        S.fillResult = 43;
        CHECK(!d.Initialise() && !d.m_bInitialised);
        scriptHeader(44100, 1411200);
        S.header.BitsPerSample = 8;
        CHECK(!d.Initialise() && !d.m_bInitialised);
        scriptHeader(44100, 1411200);
        S.header.wChnls = 1;
        CHECK(!d.Initialise() && !d.m_bInitialised);
    }

    // Length gate: > 7007 ms required. At 25000 Hz the
    // byte rate is 100000 B/s, so 700700 B = 7007 ms
    // (rejected) and 700800 B = 7008 ms (accepted).
    {
        CAEWaveDecoder d(&stream);
        scriptHeader(25000, 700700);
        CHECK(!d.Initialise() && !d.m_bInitialised);
        scriptHeader(25000, 700800);
        CHECK(d.Initialise() && d.m_bInitialised);
        CHECK(d.GetStreamLengthMs() == 7008);
    }

    if (failures == 0)
        std::printf("all CAEWaveDecoder tests passed\n");
    return failures ? 1 : 0;
}
