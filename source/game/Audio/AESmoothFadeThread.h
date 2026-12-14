#pragma once

#include "../../core/Types.h"
#include "OALSource.h"

// CAESmoothFadeThread — original Audio/AESmoothFadeThread.cpp
// (class decl Audio/AESmoothFadeThread.h:49, size 0xA20).
// All 14 ledger symbols (12 unique addresses; C1/C2 ctor
// alias 0x482C74, D1/D2 dtor alias 0x482C8C) are
// reimplemented in AESmoothFadeThread.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x482C74..0x4831F8. Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical owner of CAESmoothFadeThread
// / FadeRequest / AE_FADE_STATE and the AESmoothFadeThread
// global. Integration conflicts (do not edit those files
// from here; dedupe when integrating):
// Audio/AEAudioHardware.h, Audio/AEStreamingChannel.h and
// Audio/AEAudioChannel.h each define their own stand-in
// CAESmoothFadeThread (size 0xA20 agrees) and declare the
// AESmoothFadeThread global — do not include this header
// together with any of them. Audio/AEStreamThread.h also
// defines the OSThreadHandle alias below (same type).
// OALSource.h (included) is the layout-true OALSource.

// OSWrapper handle is 8 bytes in DWARF (void* typedef,
// OSThread.h:12); pointee type is never dereferenced here.
using OSThreadHandle = void*;

// AE_FADE_STATE (AESmoothFadeThread.h:26, DWARF).
enum AE_FADE_STATE : int32 {
    AE_FADE_STATE_IDLE = 0,
    AE_FADE_STATE_ACTIVE = 1,
    AE_FADE_STATE_CANCELLED = 2,
};

// FadeRequest (AESmoothFadeThread.h:33, size 0x28, DWARF).
struct FadeRequest {
    OALSource* oalSource;   // 0x00
    float startVol;         // 0x08
    float finishVol;        // 0x0C
    float volDiff;          // 0x10
    float currentVol;       // 0x14
    bool shouldStop;        // 0x18
    uint8 m_pad19;          // 0x19
    uint16 duration;        // 0x1A
    AE_FADE_STATE state;    // 0x1C
    uint32 timeRequested;   // 0x20
    // 0x24..0x27 tail padding
};
VALIDATE_SIZE(FadeRequest, 0x28);
VALIDATE_OFFSET(FadeRequest, oalSource, 0x00);
VALIDATE_OFFSET(FadeRequest, startVol, 0x08);
VALIDATE_OFFSET(FadeRequest, finishVol, 0x0C);
VALIDATE_OFFSET(FadeRequest, volDiff, 0x10);
VALIDATE_OFFSET(FadeRequest, currentVol, 0x14);
VALIDATE_OFFSET(FadeRequest, shouldStop, 0x18);
VALIDATE_OFFSET(FadeRequest, duration, 0x1A);
VALIDATE_OFFSET(FadeRequest, state, 0x1C);
VALIDATE_OFFSET(FadeRequest, timeRequested, 0x20);

class CAESmoothFadeThread {
public:
    CAESmoothFadeThread();  // 0x482C74
    ~CAESmoothFadeThread(); // 0x482C8C (empty)

    bool Initialise();   // 0x482CB0
    void WaitForExit();  // 0x482CF8
    void Start();        // 0x482CE4
    void Stop();         // 0x482CF0
    bool RequestFade(OALSource* source, float finishVol,
                     int16 time, bool stop); // 0x482D08
    void CancelFade(OALSource* source);      // 0x482F2C
    void SetBufferVolume(OALSource* source,
                         float volume);      // 0x482F6C

    // Declared in DWARF (header lines 72/77/82/88) but with
    // no out-of-line symbol in the locked build, so they
    // were inline in the original. Bodies are INFERENSI
    // from the member names and the checks in the reversed
    // functions; BELUM TERBUKTI against an inlined call site.
    void Enable() { m_bSmoothFadesDisabled = false; }
    void Disable() { m_bSmoothFadesDisabled = true; }
    void SetSmoothFadeLimit(int limit) {
        m_nSmoothFades = limit;
    }
    // Declaration only: its inline body (presumably
    // CAEAudioUtility::GetCurrentTimeInMilliseconds) is
    // BELUM TERBUKTI, so no definition is provided.
    uint64 GetTimeInMilliseconds();

    void InitialiseRequestSlots(); // 0x482C90

    // Static (DWARF: no this parameter); the thread
    // argument is the CAESmoothFadeThread*. 0x482FEC
    static uint32 SmoothFadeProc(void* arg);
    void Service(); // 0x48302C

    OSThreadHandle m_Thread;        // 0x0000
    FadeRequest m_fadeRequests[64]; // 0x0008
    bool m_bInitialised;            // 0x0A08
    bool m_bActive;                 // 0x0A09
    uint16 m_numRequests;           // 0x0A0A
    uint16 m_lastRequest;           // 0x0A0C
    uint16 m_oldestRequest;         // 0x0A0E
    uint32 m_currentTime;           // 0x0A10
    bool m_bSmoothFadesDisabled;    // 0x0A14
    uint8 m_padA15[0x3];            // 0x0A15
    int m_nSmoothFades;             // 0x0A18
    // 0x0A1C..0x0A1F tail padding
};
VALIDATE_SIZE(CAESmoothFadeThread, 0xA20);
VALIDATE_OFFSET(CAESmoothFadeThread, m_Thread, 0x0000);
VALIDATE_OFFSET(CAESmoothFadeThread, m_fadeRequests, 0x0008);
VALIDATE_OFFSET(CAESmoothFadeThread, m_bInitialised, 0x0A08);
VALIDATE_OFFSET(CAESmoothFadeThread, m_bActive, 0x0A09);
VALIDATE_OFFSET(CAESmoothFadeThread, m_numRequests, 0x0A0A);
VALIDATE_OFFSET(CAESmoothFadeThread, m_lastRequest, 0x0A0C);
VALIDATE_OFFSET(CAESmoothFadeThread, m_oldestRequest, 0x0A0E);
VALIDATE_OFFSET(CAESmoothFadeThread, m_currentTime, 0x0A10);
VALIDATE_OFFSET(CAESmoothFadeThread, m_bSmoothFadesDisabled,
                0x0A14);
VALIDATE_OFFSET(CAESmoothFadeThread, m_nSmoothFades, 0x0A18);

extern CAESmoothFadeThread AESmoothFadeThread; // 0xBAA3D8
