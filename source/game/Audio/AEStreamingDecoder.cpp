// CAEStreamingDecoder — see AEStreamingDecoder.h.
// Reimplemented from the arm64 disassembly of the locked
// target build (0x4869E8..0x486A54, GetHeader 0x3395D0).
// Status: reversed, NOT verified on device. Quirks of the
// original are preserved and marked as such; deviations
// are noted where they occur.

#include "AEStreamingDecoder.h"

// 0x4869E8. Quirk: constructing the decoder initialises
// the stream (tail-call to CAEDataStream::Initialise at
// 0x470264, result discarded); a null stream is accepted
// and simply stored.
CAEStreamingDecoder::CAEStreamingDecoder(CAEDataStream* stream)
    : m_pStream(stream) {
    if (m_pStream)
        m_pStream->Initialise();
}

// 0x486A08 (D1/D2 alias). The decoder owns the stream:
// it is destroyed and freed here, then m_pStream is
// nulled (only on the non-null path, TERAMATI).
// Deviation: the deleting destructor (D0, 0x486A50) in
// the locked build is a bare brk #1 trap (abstract class,
// never deleted through the base); ours is a real
// deleting destructor, as in AEAudioChannel.
CAEStreamingDecoder::~CAEStreamingDecoder() {
    if (m_pStream) {
        delete m_pStream;
        m_pStream = nullptr;
    }
}

// 0x3395D0. Weak in the locked build (INFERENSI: inline
// in the original header); marked weak here to match.
// Returns the stream's track header, or null when there
// is no stream. The return type is void* per DWARF, not
// tTrackHeader*.
__attribute__((weak)) void* CAEStreamingDecoder::GetHeader() {
    return m_pStream ? static_cast<void*>(m_pStream->m_pHeader)
                     : nullptr;
}
