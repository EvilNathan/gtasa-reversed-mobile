// CAEMP3Decoder — see AEMP3Decoder.h. Reimplemented from
// the arm64 disassembly of the locked build,
// 0x338F98..0x3395CC. Original quirks are preserved and
// marked; deviations are noted where they occur.

#include "AEMP3Decoder.h"

#include <cstdlib>
#include <cstring>

// Not-yet-reversed externals, bound to their original
// mangled names. mpg123 1.13.3 is library scope in the
// ledger; signatures follow its public header (INFERENSI
// where the disassembly does not pin a type).
extern "C" {
mpg123_handle* mpg123_new(const char* decoder, int* error);
int mpg123_param(mpg123_handle* mh, int type, long value,
                 double fvalue);
int mpg123_format_all(mpg123_handle* mh);
int mpg123_open_feed(mpg123_handle* mh);
int mpg123_feed(mpg123_handle* mh, const uint8* in,
                unsigned long size);
int mpg123_getformat(mpg123_handle* mh, long* rate,
                     int* channels, int* encoding);
int mpg123_read(mpg123_handle* mh, uint8* out,
                unsigned long outmemsize, unsigned long* done);
int mpg123_info(mpg123_handle* mh, mpg123_frameinfo* mi);
int mpg123_set_filesize(mpg123_handle* mh, long size);
long mpg123_length(mpg123_handle* mh);
long mpg123_outblock(mpg123_handle* mh);
long mpg123_feedseek(mpg123_handle* mh, long sampleoff,
                     int whence, long* input_offset);
void mpg123_delete(mpg123_handle* mh);
}

// CAEDataStream methods are not declared on the class in
// AEStreamingChannel.h, so they are bound as free
// functions with the original mangled names.
long CAEDataStream_FillBuffer(CAEDataStream* stream, void* buffer,
                              unsigned long size)
    asm("_ZN13CAEDataStream10FillBufferEPvm"); // 0x47014C
long CAEDataStream_Seek(CAEDataStream* stream, long offset,
                        int whence)
    asm("_ZN13CAEDataStream4SeekEli"); // 0x4701F0
long OS_TimeMS() asm("_Z9OS_TimeMSv"); // 0x321F68

namespace {
// mpg123_param type / value and read result used by the
// original (TERAMATI immediates). 2 = MPG123_ADD_FLAGS,
// 32 = MPG123_QUIET, -10 = MPG123_NEED_MORE (INFERENSI
// names from mpg123.h).
constexpr int kParamAddFlags = 2;
constexpr long kFlagQuiet = 32;
constexpr int kNeedMore = -10;
constexpr uint32 kDataBufferSize = 0x4000;
} // namespace

// 0x338F98. Deviation: the original calls the base ctor
// CAEStreamingDecoder(stream) (0x4869E8), which
// AEStreamingChannel.h does not declare; setting the base
// m_pStream here has the same observable effect (the
// vtable ends up as this class's either way). Quirk:
// length/streamedTime/mi are left uninitialised.
CAEMP3Decoder::CAEMP3Decoder(CAEDataStream* stream,
                             bool enforceMinLength) {
    CAEStreamingDecoder::m_pStream = stream;
    m_bInitialised = false;
    m_bEnforceMinLength = enforceMinLength;
    m_pStream = stream;
    rate = 0;
    channels = 0;
    encoding = 0;
    frameSize = 0;
    mh = nullptr;
    dataBuffer = static_cast<uint8*>(std::malloc(kDataBufferSize));
}

// 0x338FFC (D1/D2; D0 adds operator delete). Quirk: also
// deletes the stream's header and nulls it in the stream.
CAEMP3Decoder::~CAEMP3Decoder() {
    if (mh) {
        mpg123_delete(mh);
        mh = nullptr;
    }
    if (dataBuffer) {
        std::free(dataBuffer);
        dataBuffer = nullptr;
    }
    if (m_pStream && m_pStream->m_pHeader) {
        // Plain operator delete, no header destructor
        // (TERAMATI: direct _ZdlPv call).
        ::operator delete(m_pStream->m_pHeader);
        m_pStream->m_pHeader = nullptr;
    }
}

// 0x3390DC. Quirks: on mpg123_open_feed failure the
// handle is leaked (never deleted); the decoded buffer
// grows x6 initially, then x1.5; lengthMs is
// decoded*500/sampleRate in 32-bit unsigned arithmetic.
uint8* CAEMP3Decoder::DecodeEntireFile(uint8* data, uint32 size,
                                       uint32* decodedSize,
                                       uint32* channels,
                                       uint32* sampleRate,
                                       uint32* lengthMs) {
    mpg123_handle* mh = mpg123_new(nullptr, nullptr);
    mpg123_param(mh, kParamAddFlags, kFlagQuiet, 0.0);
    mpg123_format_all(mh);
    if (mpg123_open_feed(mh) != 0)
        return nullptr;

    mpg123_feed(mh, data, size);
    long rate = 0;
    int32 chan = 0;
    int32 encoding = 0;
    // The original passes the uint32 out-params straight
    // to mpg123_getformat's long*/int* (TERAMATI); on
    // arm64 that writes 8 bytes through sampleRate.
    // Deviation: locals + narrowing stores, same values
    // without the 8-byte overwrite.
    if (mpg123_getformat(mh, &rate, &chan, &encoding) != 0) {
        mpg123_delete(mh);
        return nullptr;
    }
    *channels = static_cast<uint32>(chan);
    *sampleRate = static_cast<uint32>(rate);

    uint32 capacity = size * 6;
    uint8* buffer = static_cast<uint8*>(std::malloc(capacity));
    uint32 decoded = 0;
    uint8 chunk[kDataBufferSize];
    for (;;) {
        unsigned long done = 0;
        mpg123_read(mh, chunk, kDataBufferSize, &done);
        if (done == 0)
            break;
        uint32 total = decoded + static_cast<uint32>(done);
        if (total > capacity) {
            capacity = total * 3 / 2;
            uint8* grown =
                static_cast<uint8*>(std::malloc(capacity));
            std::memcpy(grown, buffer, decoded);
            std::free(buffer);
            buffer = grown;
        }
        std::memcpy(buffer + decoded, chunk, done);
        decoded = total;
    }
    mpg123_delete(mh);
    *decodedSize = decoded;
    *lengthMs = decoded * 500 / *sampleRate;
    return buffer;
}

// 0x33928C. Quirks: OS_TimeMS() is called and discarded;
// each mpg123_read asks for at most frameSize bytes
// (signed compare); NEED_MORE feeds 0x4000 more bytes and
// retries, EOF (done == 0 or a dry feed) sets *flag = 1.
// streamedTime advances by (filled/2)*1000/(mi.rate *
// channels) even on a short/EOF fill.
long CAEMP3Decoder::FillBuffer(void* buffer, unsigned long size,
                               int* flag) {
    OS_TimeMS();
    uint8* out = static_cast<uint8*>(buffer);
    unsigned long filled = 0;
    *flag = 0;
    while (filled < size) {
        // 32-bit remaining, signed min (TERAMATI).
        int32 want = frameSize;
        int32 remaining = static_cast<int32>(size - filled);
        if (remaining < want)
            want = remaining;
        unsigned long done = 0;
        int result = mpg123_read(mh, out, static_cast<long>(want),
                                 &done);
        if (result == kNeedMore) {
            if (Feed(kDataBufferSize) == 0) {
                *flag = 1;
                break;
            }
            continue;
        }
        if (done == 0) {
            *flag = 1;
            break;
        }
        filled += done;
        out += done;
    }
    streamedTime += static_cast<int32>(
        (filled / 2) * 1000 /
        (static_cast<unsigned long>(mi.rate) *
         static_cast<unsigned long>(channels)));
    return static_cast<long>(filled);
}

// 0x339390
uint32 CAEMP3Decoder::Feed(uint32 size) {
    long read = CAEDataStream_FillBuffer(m_pStream, dataBuffer, size);
    if (read != 0)
        mpg123_feed(mh, dataBuffer, static_cast<unsigned long>(read));
    return static_cast<uint32>(read);
}

// 0x3393DC. Quirks: m_bEnforceMinLength is never read —
// the 200 ms floor applies unconditionally; a 44100 Hz /
// 32 kbit/s stream is rejected, but only when
// mpg123_info succeeds; failure paths keep mh allocated.
// length = max(mpg123_length/mi.rate*1000 - 500, 200).
bool CAEMP3Decoder::Initialise() {
    if (!m_pStream)
        return false;
    mh = mpg123_new(nullptr, nullptr);
    mpg123_param(mh, kParamAddFlags, kFlagQuiet, 0.0);
    mpg123_format_all(mh);
    if (mpg123_open_feed(mh) != 0)
        return false;
    Feed(0x1400);
    if (mpg123_getformat(mh, &rate, &channels, &encoding) != 0)
        return false;
    if (mpg123_info(mh, &mi) == 0 && mi.rate == 44100 &&
        mi.bitrate == 32)
        return false;
    mpg123_set_filesize(mh, m_pStream->m_size);
    double ms = static_cast<double>(mpg123_length(mh)) /
                    static_cast<double>(mi.rate) * 1000.0 -
                500.0;
    if (ms < 200.0)
        ms = 200.0;
    length = static_cast<int32>(ms);
    frameSize = static_cast<int32>(mpg123_outblock(mh));
    m_bInitialised = true;
    return true;
}

// 0x33950C
long CAEMP3Decoder::GetSampleRate() {
    return m_bInitialised ? rate : -1;
}

// 0x339524
long CAEMP3Decoder::GetStreamLengthMs() {
    return m_bInitialised ? length : -1;
}

// 0x33953C
long CAEMP3Decoder::GetStreamPlayTimeMs() {
    return m_bInitialised ? streamedTime : -1;
}

// 0x339554. Quirk: streamedTime is not updated.
void CAEMP3Decoder::SetCursor(unsigned long positionMs) {
    if (!m_bInitialised)
        return;
    long inputOffset = 0;
    long result = mpg123_feedseek(
        mh,
        static_cast<long>(static_cast<unsigned long>(mi.rate) *
                          positionMs / 1000),
        0, &inputOffset);
    if (result < 0)
        return;
    CAEDataStream_Seek(m_pStream, inputOffset, 0);
}

// 0x3395C4. No null check on m_pStream (TERAMATI).
int CAEMP3Decoder::GetStreamID() {
    return m_pStream->m_ID;
}
