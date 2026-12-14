// Host tests for CAEMP3Decoder. No device, no game
// process. All stubbed externals are not yet reversed
// (mpg123 library, CAEDataStream, OS_TimeMS,
// CAEStreamingDecoder base), so the stubs are strong.
// No libc/std:: new/delete/vtable/typeinfo symbols of
// this class are stubbed.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Audio/AEMP3Decoder.h"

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
    int newCalls = 0, deleteCalls = 0, openFeedResult = 0;
    int getformatResult = 0, infoResult = 0;
    long rate = 22050;
    int channels = 2, encoding = 208;
    long miRate = 22050;
    int miBitrate = 128;
    long lengthSamples = 220500; // 10 s at 22050
    long outblock = 4608;
    long filesizeArg = -1;
    // mpg123_read script: per call, done bytes of 0xAB.
    int readResults[16] = {};
    unsigned long readDone[16] = {};
    int readCalls = 0;
    unsigned long readWant[16] = {};
    long feedseekResult = 0, feedseekSample = -1, feedseekOffset = 777;
    long streamFillResult = 0;
    unsigned long streamFillSize = 0;
    long seekOffset = -1;
    int seekCalls = 0, timeCalls = 0;
    unsigned long fedBytes = 0;
} S;

static mpg123_handle* const kHandle =
    reinterpret_cast<mpg123_handle*>(static_cast<uintptr_t>(0x1234));

extern "C" {
mpg123_handle* mpg123_new(const char*, int*) {
    ++S.newCalls;
    return kHandle;
}
int mpg123_param(mpg123_handle*, int, long, double) { return 0; }
int mpg123_format_all(mpg123_handle*) { return 0; }
int mpg123_open_feed(mpg123_handle*) { return S.openFeedResult; }
int mpg123_feed(mpg123_handle*, const uint8*, unsigned long size) {
    S.fedBytes += size;
    return 0;
}
int mpg123_getformat(mpg123_handle*, long* rate, int* channels,
                     int* encoding) {
    *rate = S.rate;
    *channels = S.channels;
    *encoding = S.encoding;
    return S.getformatResult;
}
int mpg123_read(mpg123_handle*, uint8* out, unsigned long want,
                unsigned long* done) {
    int i = S.readCalls++;
    S.readWant[i] = want;
    *done = S.readDone[i];
    if (*done > want)
        *done = want;
    std::memset(out, 0xAB, *done);
    return S.readResults[i];
}
int mpg123_info(mpg123_handle*, mpg123_frameinfo* mi) {
    mi->rate = S.miRate;
    mi->bitrate = S.miBitrate;
    return S.infoResult;
}
int mpg123_set_filesize(mpg123_handle*, long size) {
    S.filesizeArg = size;
    return 0;
}
long mpg123_length(mpg123_handle*) { return S.lengthSamples; }
long mpg123_outblock(mpg123_handle*) { return S.outblock; }
long mpg123_feedseek(mpg123_handle*, long sample, int,
                     long* inputOffset) {
    S.feedseekSample = sample;
    *inputOffset = S.feedseekOffset;
    return S.feedseekResult;
}
void mpg123_delete(mpg123_handle*) { ++S.deleteCalls; }
} // extern "C"

long CAEDataStream_FillBuffer(CAEDataStream*, void*,
                              unsigned long size)
    asm("_ZN13CAEDataStream10FillBufferEPvm");
long CAEDataStream_FillBuffer(CAEDataStream*, void*,
                              unsigned long size) {
    S.streamFillSize = size;
    return S.streamFillResult;
}
long CAEDataStream_Seek(CAEDataStream*, long offset, int)
    asm("_ZN13CAEDataStream4SeekEli");
long CAEDataStream_Seek(CAEDataStream*, long offset, int) {
    ++S.seekCalls;
    S.seekOffset = offset;
    return 0;
}
long OS_TimeMS() asm("_Z9OS_TimeMSv");
long OS_TimeMS() {
    ++S.timeCalls;
    return 0;
}

// Base class (not yet reversed).
CAEStreamingDecoder::~CAEStreamingDecoder() = default;
void* CAEStreamingDecoder::GetHeader() { return nullptr; }

static CAEDataStream makeStream() {
    CAEDataStream s{};
    s.m_size = 9999;
    s.m_ID = 42;
    return s;
}

int main() {
    // Ctor: fields, both stream pointers, buffer alloc.
    // length/streamedTime/mi are uninitialised in the
    // original, so the fixture zeroes them by hand.
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, true);
        CHECK(!d.m_bInitialised && d.m_bEnforceMinLength);
        CHECK(d.m_pStream == &stream);
        CHECK(d.CAEStreamingDecoder::m_pStream == &stream);
        CHECK(d.rate == 0 && d.channels == 0 && d.encoding == 0);
        CHECK(d.frameSize == 0 && d.mh == nullptr);
        CHECK(d.dataBuffer != nullptr);
        CHECK(d.GetSampleRate() == -1);
        CHECK(d.GetStreamLengthMs() == -1);
        CHECK(d.GetStreamPlayTimeMs() == -1);
        CHECK(d.GetStreamID() == 42);
        d.SetCursor(1000); // not initialised: no seek
        CHECK(S.seekCalls == 0);
    }

    // Initialise success: length = 220500/22050*1000-500.
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, false);
        d.length = d.streamedTime = 0;
        S.streamFillResult = 5120;
        CHECK(d.Initialise());
        CHECK(d.m_bInitialised && d.mh == kHandle);
        CHECK(d.rate == 22050 && d.channels == 2);
        CHECK(d.length == 9500);
        CHECK(d.frameSize == 4608);
        CHECK(S.filesizeArg == 9999);
        CHECK(S.streamFillSize == 0x1400);
        CHECK(d.GetSampleRate() == 22050);
        CHECK(d.GetStreamLengthMs() == 9500);
        CHECK(d.GetStreamPlayTimeMs() == 0);

        // SetCursor: sample = mi.rate*ms/1000, then Seek.
        S.feedseekResult = 0;
        d.SetCursor(2000);
        CHECK(S.feedseekSample == 44100);
        CHECK(S.seekCalls == 1 && S.seekOffset == 777);
        S.feedseekResult = -1; // failure: no Seek
        d.SetCursor(2000);
        CHECK(S.seekCalls == 1);
    }

    // Initialise failures.
    {
        CAEMP3Decoder d(nullptr, false);
        CHECK(!d.Initialise());
    }
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, false);
        S.openFeedResult = -1;
        CHECK(!d.Initialise() && !d.m_bInitialised);
        S.openFeedResult = 0;
        S.getformatResult = -1;
        CHECK(!d.Initialise());
        S.getformatResult = 0;
        // 44100/32 rejected only when mpg123_info succeeds.
        S.miRate = 44100;
        S.miBitrate = 32;
        CHECK(!d.Initialise());
        S.infoResult = -1;
        d.mi.rate = 22050; // stale mi from failed info
        CHECK(d.Initialise());
        S.infoResult = 0;
        S.miRate = 22050;
        S.miBitrate = 128;
    }
    // 200 ms floor applies even without enforce flag.
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, false);
        S.lengthSamples = 100;
        CHECK(d.Initialise());
        CHECK(d.length == 200);
        S.lengthSamples = 220500;
    }

    // FillBuffer: NEED_MORE feeds, then reads; EOF flag.
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, false);
        d.length = d.streamedTime = 0;
        CHECK(d.Initialise());
        uint8 buf[8192];
        int flag = -1;
        S.readCalls = 0;
        S.readResults[0] = -10; // NEED_MORE
        S.readDone[0] = 0;
        S.readResults[1] = 0;
        S.readDone[1] = 4608;
        S.readResults[2] = 0;
        S.readDone[2] = 0; // EOF
        S.streamFillResult = 100;
        long filled = d.FillBuffer(buf, sizeof(buf), &flag);
        CHECK(filled == 4608 && flag == 1);
        CHECK(S.readWant[0] == 4608); // capped by frameSize
        CHECK(S.timeCalls >= 1);
        // streamedTime += (4608/2)*1000/(22050*2) = 52
        CHECK(d.streamedTime == 52);
        // Dry feed on NEED_MORE: flag set, nothing filled.
        S.readCalls = 0;
        S.readResults[0] = -10;
        S.readDone[0] = 0;
        S.streamFillResult = 0;
        flag = -1;
        CHECK(d.FillBuffer(buf, sizeof(buf), &flag) == 0);
        CHECK(flag == 1);
        // Exact fill: no flag.
        S.readCalls = 0;
        S.readResults[0] = 0;
        S.readDone[0] = 100;
        flag = -1;
        CHECK(d.FillBuffer(buf, 100, &flag) == 100);
        CHECK(flag == 0);
    }

    // Feed passes the stream read through to mpg123_feed.
    {
        CAEDataStream stream = makeStream();
        CAEMP3Decoder d(&stream, false);
        S.streamFillResult = 55;
        S.fedBytes = 0;
        CHECK(d.Feed(123) == 55);
        CHECK(S.streamFillSize == 123 && S.fedBytes == 55);
        S.streamFillResult = 0;
        CHECK(d.Feed(123) == 0 && S.fedBytes == 55);
    }

    // DecodeEntireFile: growth past size*6, out params.
    {
        uint8 data[10] = {};
        uint32 decoded = 0, channels = 0, rate = 0, lengthMs = 0;
        S.readCalls = 0;
        S.readResults[0] = 0;
        S.readDone[0] = 100; // > 10*6 capacity: grows
        S.readResults[1] = 0;
        S.readDone[1] = 50;
        S.readResults[2] = 0;
        S.readDone[2] = 0;
        int deletesBefore = S.deleteCalls;
        uint8* out = CAEMP3Decoder::DecodeEntireFile(
            data, sizeof(data), &decoded, &channels, &rate,
            &lengthMs);
        CHECK(out != nullptr);
        CHECK(decoded == 150 && channels == 2 && rate == 22050);
        CHECK(lengthMs == 150 * 500 / 22050);
        CHECK(out[0] == 0xAB && out[149] == 0xAB);
        CHECK(S.deleteCalls == deletesBefore + 1);
        std::free(out);
        // open_feed failure: nullptr, handle leaked.
        S.openFeedResult = -1;
        deletesBefore = S.deleteCalls;
        CHECK(CAEMP3Decoder::DecodeEntireFile(
                  data, sizeof(data), &decoded, &channels, &rate,
                  &lengthMs) == nullptr);
        CHECK(S.deleteCalls == deletesBefore);
        S.openFeedResult = 0;
        // getformat failure: nullptr, handle deleted.
        S.getformatResult = -1;
        deletesBefore = S.deleteCalls;
        CHECK(CAEMP3Decoder::DecodeEntireFile(
                  data, sizeof(data), &decoded, &channels, &rate,
                  &lengthMs) == nullptr);
        CHECK(S.deleteCalls == deletesBefore + 1);
        S.getformatResult = 0;
    }

    // Dtor deletes mh, frees buffer, deletes stream header.
    {
        CAEDataStream stream = makeStream();
        stream.m_pHeader = static_cast<tTrackHeader*>(
            ::operator new(sizeof(void*)));
        int deletesBefore = S.deleteCalls;
        {
            CAEMP3Decoder d(&stream, false);
            CHECK(d.Initialise());
        }
        CHECK(S.deleteCalls == deletesBefore + 1);
        CHECK(stream.m_pHeader == nullptr);
    }

    if (failures == 0)
        std::printf("all CAEMP3Decoder tests passed\n");
    return failures ? 1 : 0;
}
