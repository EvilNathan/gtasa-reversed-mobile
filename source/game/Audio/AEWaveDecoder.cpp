// CAEWaveDecoder — see AEWaveDecoder.h. Reimplemented
// from the arm64 disassembly of the locked build,
// 0x497338..0x497534. Original quirks are preserved and
// marked; deviations are noted where they occur.

#include "AEWaveDecoder.h"

#include <cmath>

// CAEDataStream methods are not declared on the class in
// AEStreamingChannel.h, so they are bound as free
// functions with the original mangled names. None of
// CAEDataStream / CAEStreamingDecoder is reversed yet.
long CAEDataStream_FillBuffer(CAEDataStream* stream, void* buffer,
                              unsigned long size)
    asm("_ZN13CAEDataStream10FillBufferEPvm"); // 0x47014C
long CAEDataStream_GetCurrentPosition(CAEDataStream* stream)
    asm("_ZN13CAEDataStream18GetCurrentPositionEv"); // 0x4701C4
long CAEDataStream_Seek(CAEDataStream* stream, long offset,
                        int whence)
    asm("_ZN13CAEDataStream4SeekEli"); // 0x4701F0

// 0x497338. Deviation: the original calls the base ctor
// CAEStreamingDecoder(stream) (0x4869E8), which
// AEStreamingChannel.h does not declare; setting the
// base m_pStream here has the same observable effect
// (the vtable ends up as this class's either way).
// Quirk: m_header is left uninitialised.
CAEWaveDecoder::CAEWaveDecoder(CAEDataStream* stream) {
    CAEStreamingDecoder::m_pStream = stream;
    m_bInitialised = false;
    m_pStream = stream;
}

// 0x497374 (D1/D2 tail-call the base D2 0x486A08; D0
// adds operator delete). Nothing of its own to release.
CAEWaveDecoder::~CAEWaveDecoder() = default;

// 0x49739C. Quirk: plain tail-call into the stream;
// *flag is never written.
long CAEWaveDecoder::FillBuffer(void* buffer, unsigned long size,
                                int* /*flag*/) {
    return CAEDataStream_FillBuffer(m_pStream, buffer, size);
}

// 0x4973A4. Quirks: no null-stream check and no
// RIFF/WAVE/fmt/DATA magic or wCompression check — only
// a full 44-byte header read, 16 bits/sample, 2 channels,
// and a stream length over 7007 ms (virtual
// GetStreamLengthMs, signed compare) are required.
// m_bInitialised is set before the length check and
// cleared again when it fails.
bool CAEWaveDecoder::Initialise() {
    m_bInitialised = false;
    if (static_cast<int32>(CAEDataStream_FillBuffer(
            m_pStream, &m_header, sizeof(m_header))) !=
        static_cast<int32>(sizeof(m_header)))
        return m_bInitialised;
    if (m_header.BitsPerSample != 16)
        return m_bInitialised;
    if (m_header.wChnls != 2)
        return m_bInitialised;
    m_bInitialised = true;
    if (GetStreamLengthMs() <= 7007)
        m_bInitialised = false;
    return m_bInitialised;
}

// 0x497420
long CAEWaveDecoder::GetSampleRate() {
    return m_bInitialised ? static_cast<long>(m_header.dwSRate)
                          : -1;
}

// 0x497438. Single-precision throughout, truncating
// conversion; the byte rate is hardcoded as dwSRate*4
// (32-bit shift, wraps) instead of BytesPerSec, and
// wChnls/BitsPerSample are ignored here.
long CAEWaveDecoder::GetStreamLengthMs() {
    if (!m_bInitialised)
        return -1;
    return static_cast<long>(static_cast<float>(m_header.dwDataSize) /
                             static_cast<float>(m_header.dwSRate << 2) *
                             1000.0f);
}

// 0x497474. Quirk: position-44 is converted as unsigned
// 64-bit, so a position inside the header wraps huge.
long CAEWaveDecoder::GetStreamPlayTimeMs() {
    if (!m_bInitialised)
        return -1;
    uint64 position = static_cast<uint64>(
        CAEDataStream_GetCurrentPosition(m_pStream) - 44);
    return static_cast<long>(static_cast<float>(position) /
                             static_cast<float>(m_header.dwSRate << 2) *
                             1000.0f);
}

// 0x4974D0. Fused multiply-add (TERAMATI fmadd):
// offset = ms/1000 * (dwSRate*4) + 44, truncated, then
// rounded to even away from zero (offset += offset % 2;
// only 2-byte alignment despite 4-byte frames), and
// seeked absolute. No clamp against the stream length.
void CAEWaveDecoder::SetCursor(unsigned long positionMs) {
    if (!m_bInitialised)
        return;
    long offset = static_cast<long>(std::fma(
        static_cast<float>(positionMs) / 1000.0f,
        static_cast<float>(m_header.dwSRate << 2), 44.0f));
    offset += offset % 2;
    CAEDataStream_Seek(m_pStream, offset, 0);
}

// 0x497528. No null check on m_pStream (TERAMATI).
int CAEWaveDecoder::GetStreamID() {
    return m_pStream->m_ID;
}
