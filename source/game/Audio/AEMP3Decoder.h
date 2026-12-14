#pragma once

#include "../../core/Types.h"
#include "AEStreamingChannel.h"

// CAEMP3Decoder — original Audio/AEMP3Decoder.cpp (class
// decl Audio/AEMP3Decoder.h:10, size 0x80, derives
// CAEStreamingDecoder). All 14 ledger symbols (12 unique
// addresses; C1/C2 ctor alias 0x338F98, D1/D2 dtor alias
// 0x338FFC) are reimplemented in AEMP3Decoder.cpp from the
// arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x338F98..0x3395CC.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - AEStreamThread.h defines its own pad-only CAEMP3Decoder
//   (size 0x80, layout agrees); this definition supersedes
//   it. Never include both headers in one TU.
// - AEStreamingChannel.h (included) provides the
//   layout-true CAEStreamingDecoder / CAEDataStream, but
//   declares no CAEStreamingDecoder(CAEDataStream*) ctor,
//   so the ctor below cannot call the original base ctor
//   (0x4869E8); it sets the base m_pStream itself instead
//   (same observable effect, see AEMP3Decoder.cpp).
// - DWARF also declares IsAvailable (AEMP3Decoder.h) but
//   no such symbol exists in the binary/ledger (inlined
//   or dead); it is not defined here. BELUM TERBUKTI.

struct mpg123_handle;

// mpg123_frameinfo (size 0x30, DWARF). Only rate/bitrate
// are read by this class; the rest is layout.
struct mpg123_frameinfo {
    int32 version;   // 0x00
    int32 layer;     // 0x04
    long rate;       // 0x08
    int32 mode;      // 0x10
    int32 mode_ext;  // 0x14
    int32 framesize; // 0x18
    int32 flags;     // 0x1C
    int32 emphasis;  // 0x20
    int32 bitrate;   // 0x24
    int32 abr_rate;  // 0x28
    int32 vbr;       // 0x2C
};
VALIDATE_SIZE(mpg123_frameinfo, 0x30);
VALIDATE_OFFSET(mpg123_frameinfo, rate, 0x08);
VALIDATE_OFFSET(mpg123_frameinfo, bitrate, 0x24);

class CAEMP3Decoder : public CAEStreamingDecoder {
public:
    CAEMP3Decoder(CAEDataStream* stream,
                  bool enforceMinLength); // 0x338F98
    ~CAEMP3Decoder() override;            // 0x338FFC

    bool Initialise() override;           // 0x3393DC
    long FillBuffer(void* buffer, unsigned long size,
                    int* flag) override;  // 0x33928C
    long GetStreamLengthMs() override;    // 0x339524
    long GetStreamPlayTimeMs() override;  // 0x33953C
    void SetCursor(unsigned long positionMs) override; // 0x339554
    long GetSampleRate() override;        // 0x33950C
    int GetStreamID() override;           // 0x3395C4

    // Non-virtual. Return/param names INFERENSI from the
    // mpg123 calls; DecodeEntireFile is static (no this in
    // the mangling/disassembly). Its out params are, in
    // order: decoded byte count, channels, sample rate,
    // length ms (TERAMATI from mpg123_getformat arg order
    // and the final *500/rate store).
    static uint8* DecodeEntireFile(uint8* data, uint32 size,
                                   uint32* decodedSize,
                                   uint32* channels,
                                   uint32* sampleRate,
                                   uint32* lengthMs); // 0x3390DC
    uint32 Feed(uint32 size);                          // 0x339390

    bool m_bInitialised;      // 0x10
    bool m_bEnforceMinLength; // 0x11
    uint8 m_pad12[0x6];       // 0x12
    // Hides CAEStreamingDecoder::m_pStream (0x08); the
    // original stores the stream in both (TERAMATI).
    CAEDataStream* m_pStream; // 0x18
    long rate;                // 0x20
    int32 channels;           // 0x28
    int32 encoding;           // 0x2C
    int32 length;             // 0x30 (ms)
    int32 streamedTime;       // 0x34 (ms)
    int32 frameSize;          // 0x38
    uint8 m_pad3C[0x4];       // 0x3C
    mpg123_handle* mh;        // 0x40
    mpg123_frameinfo mi;      // 0x48
    uint8* dataBuffer;        // 0x78 (0x4000 bytes)
};
VALIDATE_SIZE(CAEMP3Decoder, 0x80);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEMP3Decoder, m_bInitialised, 0x10);
VALIDATE_OFFSET(CAEMP3Decoder, m_bEnforceMinLength, 0x11);
VALIDATE_OFFSET(CAEMP3Decoder, m_pStream, 0x18);
VALIDATE_OFFSET(CAEMP3Decoder, rate, 0x20);
VALIDATE_OFFSET(CAEMP3Decoder, channels, 0x28);
VALIDATE_OFFSET(CAEMP3Decoder, encoding, 0x2C);
VALIDATE_OFFSET(CAEMP3Decoder, length, 0x30);
VALIDATE_OFFSET(CAEMP3Decoder, streamedTime, 0x34);
VALIDATE_OFFSET(CAEMP3Decoder, frameSize, 0x38);
VALIDATE_OFFSET(CAEMP3Decoder, mh, 0x40);
VALIDATE_OFFSET(CAEMP3Decoder, mi, 0x48);
VALIDATE_OFFSET(CAEMP3Decoder, dataBuffer, 0x78);
#pragma GCC diagnostic pop
