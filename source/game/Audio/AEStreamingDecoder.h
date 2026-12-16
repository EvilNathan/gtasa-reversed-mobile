#pragma once

#include "../../core/Types.h"
#include "AEDataStream.h"

// CAEStreamingDecoder — original Audio/AEStreamingDecoder.cpp
// (class decl Audio/AEStreamingDecoder.h:14, size 0x10,
// abstract, no base). All 5 ledger symbols (4 unique
// addresses; D1/D2 dtor alias 0x486A08) are reimplemented
// in AEStreamingDecoder.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x4869E8..0x486A54 plus GetHeader at
// 0x3395D0. Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Virtual order TERAMATI from DWARF vtable slots and
// _ZTV19CAEStreamingDecoder @ 0x82F7D0: six pure virtuals
// (Initialise..GetSampleRate), destructor (D2/D0 slots
// 6/7), GetStreamID (pure, slot 8), GetHeader (slot 9,
// weak in the locked build — INFERENSI: defined inline in
// the original header at AEStreamingDecoder.h:32).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - AEStreamingChannel.h and AEAudioHardware.h each define
//   their own layout-true CAEStreamingDecoder placeholder
//   (no ctor declared, m_pStream public); this definition
//   supersedes both. Never include either header together
//   with this one in one TU.
// - AEMP3Decoder / AEWaveDecoder include
//   AEStreamingChannel.h and set the base m_pStream
//   themselves instead of calling the base ctor; that
//   drops the base ctor's stream->Initialise() call (see
//   AEStreamingDecoder.cpp), so on dedupe their ctors
//   should call CAEStreamingDecoder(stream) to restore
//   the original observable effect.
// - DWARF also declares GetDataSize()
//   (AEStreamingDecoder.h:47, non-virtual, returns
//   uint32) but no such symbol exists in the
//   binary/ledger (presumably inline in the original
//   header); it is not declared here. BELUM TERBUKTI.

class CAEStreamingDecoder {
public:
    virtual bool Initialise() = 0;              // slot 0
    virtual long FillBuffer(void* buffer,
                            unsigned long size,
                            int* flag) = 0;     // slot 1
    virtual long GetStreamLengthMs() = 0;       // slot 2
    virtual long GetStreamPlayTimeMs() = 0;     // slot 3
    virtual void SetCursor(unsigned long position) = 0; // slot 4
    virtual long GetSampleRate() = 0;           // slot 5
    virtual ~CAEStreamingDecoder();             // 0x486A08, slots 6/7
    virtual int GetStreamID() = 0;              // slot 8
    virtual void* GetHeader();                  // 0x3395D0, slot 9

protected:
    // 0x4869E8 (only C2 in the locked build; protected
    // per DWARF AEStreamingDecoder.h:50).
    CAEStreamingDecoder(CAEDataStream* stream);

public:
    // 0x08. Protected in the original (DWARF :51); public
    // here like the placeholders it supersedes, so
    // VALIDATE_OFFSET and existing callers keep working.
    CAEDataStream* m_pStream;
};
VALIDATE_SIZE(CAEStreamingDecoder, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEStreamingDecoder, m_pStream, 0x8);
#pragma GCC diagnostic pop
