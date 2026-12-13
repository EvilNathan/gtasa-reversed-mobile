#pragma once

#include "../../core/Types.h"
#include "AEStreamingChannel.h"

// CAEStreamThread — original Audio/AEStreamThread.cpp
// (class decl Audio/AEStreamThread.h:19, size 0x58). All 20
// ledger symbols (18 unique addresses; C1/C2 ctor alias
// 0x486A54, D1/D2 dtor alias 0x486A58) are reimplemented in
// AEStreamThread.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x486A54..0x4870F8. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Audio/AEAudioHardware.h defines
// its own CAEStreamThread (layout agrees), CAEMP3TrackLoader
// (size 0x38, agrees) and the OS handle typedefs below; the
// layout-true definitions here supersede them.
// AEStreamingChannel.h (included) provides the layout-true
// CAEStreamingChannel / CAEStreamingDecoder / CAEDataStream.

// OSWrapper handles are 8 bytes in DWARF; pointee types are
// BELUM TERBUKTI and never dereferenced here.
using OSThreadHandle = void*;
using OSMutex = void*;
using OSSemaphore = void*;

// CAEMP3TrackLoader (size 0x38, non-virtual destructor).
// Not reversed yet; only the methods this class calls.
class CAEMP3TrackLoader {
public:
    CAEMP3TrackLoader();  // 0x3395EC
    ~CAEMP3TrackLoader(); // 0x3395F8
    bool Initialise();    // 0x339650
    CAEDataStream* GetDataStream(uint32 trackID); // 0x33990C

    uint8 m_pad[0x38];
};
VALIDATE_SIZE(CAEMP3TrackLoader, 0x38);

// CAEMP3Decoder (size 0x80, DWARF Audio/AEMP3Decoder.h:10,
// derives CAEStreamingDecoder). Not reversed yet; overrides
// declared so the class is concrete (vtable order is the
// base's, TERAMATI from the vtable offsets used here:
// Initialise +0x00, GetStreamLengthMs +0x10, SetCursor
// +0x20, destructor D1 +0x38). Members past the base are
// exact-size pad; their DWARF names/offsets are not needed
// by this class.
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
    void SetCursor(unsigned long position) override; // 0x339554
    long GetSampleRate() override;        // 0x33950C
    int GetStreamID() override;           // 0x3395C4

    uint8 m_pad[0x80 - sizeof(CAEStreamingDecoder)];
};
VALIDATE_SIZE(CAEMP3Decoder, 0x80);

class CAEStreamThread {
public:
    CAEStreamThread();  // 0x486A54 (empty)
    ~CAEStreamThread(); // 0x486A58

    bool Initialise(CAEStreamingChannel* streamingChannel); // 0x486A98
    void Start();       // 0x486C38
    void Resume();      // 0x486CA4
    void Pause();       // 0x486C9C
    void Stop();        // 0x486C4C
    void WaitForExit(); // 0x486CAC
    void PlayTrack(uint32 trackID, int nextTrackID,
                   uint32 startOffsetMs, char trackFlags,
                   bool userTrack, bool userNextTrack); // 0x486FE0
    void StopTrack();        // 0x4870EC
    long GetTrackPlayTime(); // 0x4870B0
    int GetTrackLengthMs();  // 0x4870D4
    int GetActiveTrackID();  // 0x4870DC
    int GetPlayingTrackID(); // 0x4870E4
    void Check();            // 0x486CBC
    bool IsUserTrack();      // 0x4870A8
    void Service();          // 0x486CFC

    // Static (DWARF: no this parameter); the thread argument
    // is the CAEStreamThread*. 0x486B9C
    static uint32 MainLoop(void* arg);

    OSThreadHandle m_thread;                  // 0x00
    OSMutex m_mutex;                          // 0x08
    OSSemaphore m_sem;                        // 0x10
    OSMutex m_pauseMutex;                     // 0x18
    CAEStreamingChannel* m_pStreamingChannel; // 0x20
    CAEMP3TrackLoader* m_pTrackLoader;        // 0x28
    bool m_bInitialised;                      // 0x30
    bool m_bActive;                           // 0x31
    bool m_bNeedService;                      // 0x32
    bool m_bUserTrack;                        // 0x33
    bool m_bUserNextTrack;                    // 0x34
    bool m_bInvalidTrack;                     // 0x35
    bool m_bShouldStop;                       // 0x36
    uint8 m_pad37;                            // 0x37
    uint32 m_trackID;                         // 0x38
    uint32 m_startOffsetMs;                   // 0x3C
    int m_nextTrackID;                        // 0x40
    char m_trackFlags;                        // 0x44
    uint8 m_pad45[0x3];                       // 0x45
    int m_playTime;                           // 0x48
    int m_trackLengthMs;                      // 0x4C
    int m_activeTrackID;                      // 0x50
    int m_playingTrackID;                     // 0x54
};
VALIDATE_SIZE(CAEStreamThread, 0x58);
VALIDATE_OFFSET(CAEStreamThread, m_thread, 0x00);
VALIDATE_OFFSET(CAEStreamThread, m_mutex, 0x08);
VALIDATE_OFFSET(CAEStreamThread, m_sem, 0x10);
VALIDATE_OFFSET(CAEStreamThread, m_pauseMutex, 0x18);
VALIDATE_OFFSET(CAEStreamThread, m_pStreamingChannel, 0x20);
VALIDATE_OFFSET(CAEStreamThread, m_pTrackLoader, 0x28);
VALIDATE_OFFSET(CAEStreamThread, m_bInitialised, 0x30);
VALIDATE_OFFSET(CAEStreamThread, m_bActive, 0x31);
VALIDATE_OFFSET(CAEStreamThread, m_bNeedService, 0x32);
VALIDATE_OFFSET(CAEStreamThread, m_bUserTrack, 0x33);
VALIDATE_OFFSET(CAEStreamThread, m_bUserNextTrack, 0x34);
VALIDATE_OFFSET(CAEStreamThread, m_bInvalidTrack, 0x35);
VALIDATE_OFFSET(CAEStreamThread, m_bShouldStop, 0x36);
VALIDATE_OFFSET(CAEStreamThread, m_trackID, 0x38);
VALIDATE_OFFSET(CAEStreamThread, m_startOffsetMs, 0x3C);
VALIDATE_OFFSET(CAEStreamThread, m_nextTrackID, 0x40);
VALIDATE_OFFSET(CAEStreamThread, m_trackFlags, 0x44);
VALIDATE_OFFSET(CAEStreamThread, m_playTime, 0x48);
VALIDATE_OFFSET(CAEStreamThread, m_trackLengthMs, 0x4C);
VALIDATE_OFFSET(CAEStreamThread, m_activeTrackID, 0x50);
VALIDATE_OFFSET(CAEStreamThread, m_playingTrackID, 0x54);
