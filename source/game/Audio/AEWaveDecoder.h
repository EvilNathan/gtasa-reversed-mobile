#pragma once

#include "../../core/Types.h"
#include "AEStreamingChannel.h"

// CAEWaveDecoder — original Audio/AEWaveDecoder.cpp (class
// decl Audio/AEWaveDecoder.h:25, size 0x50, derives
// CAEStreamingDecoder). All 12 ledger symbols (10 unique
// addresses; C1/C2 ctor alias 0x497338, D1/D2 dtor alias
// 0x497374) are reimplemented in AEWaveDecoder.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x497338..0x497534.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - AEStreamingChannel.h (included) provides the
//   layout-true CAEStreamingDecoder / CAEDataStream, but
//   declares no CAEStreamingDecoder(CAEDataStream*) ctor,
//   so the ctor below cannot call the original base ctor
//   (0x4869E8); it sets the base m_pStream itself instead
//   (same observable effect, see AEWaveDecoder.cpp).
// - DWARF also declares IsAvailable (AEWaveDecoder.h:39)
//   but no such symbol exists in the binary/ledger
//   (inlined or dead); it is not defined here.
//   BELUM TERBUKTI.

// WaveHeader (size 0x2C, DWARF AEWaveDecoder.h:7-22;
// original BYTE/WORD/DWORD spelled uint8/uint16/uint32).
struct WaveHeader {
    uint8 RIFF[4];        // 0x00
    uint32 dwRiffSize;    // 0x04
    uint8 WAVE[4];        // 0x08
    uint8 fmt_[4];        // 0x0C
    uint32 dwFmtSize;     // 0x10
    uint16 wCompression;  // 0x14
    uint16 wChnls;        // 0x16
    uint32 dwSRate;       // 0x18
    uint32 BytesPerSec;   // 0x1C
    uint16 wBlkAlign;     // 0x20
    uint16 BitsPerSample; // 0x22
    uint8 DATA[4];        // 0x24
    uint32 dwDataSize;    // 0x28
};
VALIDATE_SIZE(WaveHeader, 0x2C);
VALIDATE_OFFSET(WaveHeader, dwRiffSize, 0x04);
VALIDATE_OFFSET(WaveHeader, dwFmtSize, 0x10);
VALIDATE_OFFSET(WaveHeader, wCompression, 0x14);
VALIDATE_OFFSET(WaveHeader, wChnls, 0x16);
VALIDATE_OFFSET(WaveHeader, dwSRate, 0x18);
VALIDATE_OFFSET(WaveHeader, BytesPerSec, 0x1C);
VALIDATE_OFFSET(WaveHeader, wBlkAlign, 0x20);
VALIDATE_OFFSET(WaveHeader, BitsPerSample, 0x22);
VALIDATE_OFFSET(WaveHeader, dwDataSize, 0x28);

class CAEWaveDecoder : public CAEStreamingDecoder {
public:
    CAEWaveDecoder(CAEDataStream* stream); // 0x497338
    ~CAEWaveDecoder() override;            // 0x497374

    bool Initialise() override;            // 0x4973A4
    long FillBuffer(void* buffer, unsigned long size,
                    int* flag) override;   // 0x49739C
    long GetStreamLengthMs() override;     // 0x497438
    long GetStreamPlayTimeMs() override;   // 0x497474
    void SetCursor(unsigned long positionMs) override; // 0x4974D0
    long GetSampleRate() override;         // 0x497420
    int GetStreamID() override;            // 0x497528

    bool m_bInitialised; // 0x10
    uint8 m_pad11[0x7];  // 0x11
    // Hides CAEStreamingDecoder::m_pStream (0x08); the
    // original stores the stream in both (TERAMATI).
    CAEDataStream* m_pStream; // 0x18
    WaveHeader m_header;      // 0x20
    // 0x4C..0x4F tail padding.
};
VALIDATE_SIZE(CAEWaveDecoder, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEWaveDecoder, m_bInitialised, 0x10);
VALIDATE_OFFSET(CAEWaveDecoder, m_pStream, 0x18);
VALIDATE_OFFSET(CAEWaveDecoder, m_header, 0x20);
#pragma GCC diagnostic pop
