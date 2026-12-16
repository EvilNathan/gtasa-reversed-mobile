// Host tests for CAEStreamingDecoder. No device, no game
// process. The only stubbed externals are
// CAEDataStream::Initialise / ~CAEDataStream, which are
// already reversed (AEDataStream.cpp), so the recording
// stubs here are weak and out-of-line ahead of their use:
// the real definitions win when this test is linked
// against the full library. No libc/std:: new/delete/
// vtable/typeinfo symbols are stubbed; the stream is
// allocated with ::operator new so the base destructor's
// delete (stub dtor + real operator delete) is valid.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEStreamingDecoder.h"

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
    int initialiseCalls = 0;
    CAEDataStream* initialiseThis = nullptr;
    bool initialiseResult = true;
    int dtorCalls = 0;
    CAEDataStream* dtorThis = nullptr;
} S;

// Weak out-of-line stubs for the already-reversed
// CAEDataStream methods this class calls.
__attribute__((weak)) bool CAEDataStream::Initialise() {
    ++S.initialiseCalls;
    S.initialiseThis = this;
    return S.initialiseResult;
}

__attribute__((weak)) CAEDataStream::~CAEDataStream() {
    ++S.dtorCalls;
    S.dtorThis = this;
}

// Concrete decoder exposing the protected base ctor and
// m_pStream for the checks below.
class TestDecoder : public CAEStreamingDecoder {
public:
    explicit TestDecoder(CAEDataStream* stream)
        : CAEStreamingDecoder(stream) {}

    bool Initialise() override { return true; }
    long FillBuffer(void*, unsigned long, int*) override {
        return 0;
    }
    long GetStreamLengthMs() override { return 0; }
    long GetStreamPlayTimeMs() override { return 0; }
    void SetCursor(unsigned long) override {}
    long GetSampleRate() override { return 0; }
    int GetStreamID() override { return 0; }

    using CAEStreamingDecoder::m_pStream;
};

static CAEDataStream* makeStream(tTrackHeader* header) {
    void* mem = ::operator new(sizeof(CAEDataStream));
    std::memset(mem, 0, sizeof(CAEDataStream));
    auto* stream = static_cast<CAEDataStream*>(mem);
    stream->m_pHeader = header;
    return stream;
}

int main() {
    // Layout (also pinned by VALIDATE_* in the header).
    CHECK(sizeof(CAEStreamingDecoder) == 0x10);

    // Null stream: accepted, stored, never initialised,
    // GetHeader is null, destruction touches nothing.
    {
        TestDecoder d(nullptr);
        CHECK(d.m_pStream == nullptr);
        CHECK(S.initialiseCalls == 0);
        CHECK(d.GetHeader() == nullptr);
    }
    CHECK(S.dtorCalls == 0);

    // Non-null stream: ctor stores it and initialises it
    // exactly once (result discarded, even on failure);
    // GetHeader forwards the stream's track header.
    tTrackHeader* header =
        reinterpret_cast<tTrackHeader*>(static_cast<uintptr_t>(0x1234));
    CAEDataStream* stream = makeStream(header);
    S.initialiseResult = false;
    {
        TestDecoder d(stream);
        CHECK(d.m_pStream == stream);
        CHECK(S.initialiseCalls == 1);
        CHECK(S.initialiseThis == stream);
        CHECK(d.GetHeader() == static_cast<void*>(header));

        // Header follows the stream's current m_pHeader.
        stream->m_pHeader = nullptr;
        CHECK(d.GetHeader() == nullptr);
    }
    // Base destructor owned the stream: destroyed once
    // (and freed via the real operator delete).
    CHECK(S.dtorCalls == 1);
    CHECK(S.dtorThis == stream);

    if (failures == 0)
        std::printf("all CAEStreamingDecoder tests passed\n");
    return failures ? 1 : 0;
}
