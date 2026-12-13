#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (by value below)

class CVehicle;
class CMatrix;
struct RwStream;

// CVehicleRecording — original in Control/record.cpp (DWARF decl
// record.h:90, byte_size 1, all-static). All 29 ledger symbols
// reimplemented in Record.cpp from the arm64 disassembly at
// 0x3EA880..0x3EC8B4 of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h and Vehicles/Bike.h carry a minimal
//   CVehicleRecording declaring only `static uint8 bUseCarAI;`
//   (scalar, wrong type: DWARF says bool[16]; same mangled
//   symbol). Including either next to this header redefines the
//   class; dedupe = delete those stand-ins, include this header.
// - Vehicles/Train.h / Bike.h cannot be included in Record.cpp
//   for the same reason, so CTrain and the CBike flag byte at
//   +0x800 are reached through a minimal declaration / raw
//   offset there (see Record.cpp).
//
// Static storage below is owned by this repo for now; each
// comment gives the original address (libGTASA+offset) so it can
// later be bound to the real global. Types and array sizes are
// DWARF (record.h:105..120): 16 playback slots, 475 streaming
// entries (0x1DB, TERAMATI loop bound in ShutDown etc.).

// One recorded frame (DWARF record.h:38, size 0x20). Speeds are
// int16 scaled by 16383.5, matrix basis int8 scaled by 127,
// steer int8 scaled by 20, gas/brake int8 scaled by 100 (all
// TERAMATI in RestoreInfoForCar). DWARF also declares inline
// GetSpeedX/Y/Z + SetSpeedX/Y/Z (record.h:48..54) but they have
// no symbol in the locked build and are not defined here;
// their exact rounding is BELUM TERBUKTI.
class CVehicleStateEachFrame {
public:
    uint32 TimeInRecording; // 0x00
    int16 SpeedX;           // 0x04
    int16 SpeedY;           // 0x06
    int16 SpeedZ;           // 0x08
    int8 Matrix_xx;         // 0x0A
    int8 Matrix_yx;         // 0x0B
    int8 Matrix_zx;         // 0x0C
    int8 Matrix_xy;         // 0x0D
    int8 Matrix_yy;         // 0x0E
    int8 Matrix_zy;         // 0x0F
    int8 SteerAngle;        // 0x10
    int8 Gas;               // 0x11
    int8 Brake;             // 0x12
    int8 HandBrake;         // 0x13
    float CoorsX;           // 0x14
    float CoorsY;           // 0x18
    float CoorsZ;           // 0x1C
};

VALIDATE_SIZE(CVehicleStateEachFrame, 0x20);
VALIDATE_OFFSET(CVehicleStateEachFrame, TimeInRecording, 0x00);
VALIDATE_OFFSET(CVehicleStateEachFrame, SpeedX, 0x04);
VALIDATE_OFFSET(CVehicleStateEachFrame, Matrix_xx, 0x0A);
VALIDATE_OFFSET(CVehicleStateEachFrame, SteerAngle, 0x10);
VALIDATE_OFFSET(CVehicleStateEachFrame, CoorsX, 0x14);
VALIDATE_OFFSET(CVehicleStateEachFrame, CoorsZ, 0x1C);

// One registered recording file (DWARF record.h, size 0x18).
// Its streaming model id is index + 0x649B (25755, TERAMATI at
// every RequestModel/RemoveModel call site).
class CVehicleRecordingStreaming {
public:
    int32 FileNameNumber;   // 0x00, the %d in "carrec%d"
    // 0x04..0x07 padding
    uint8* pRecordingData;  // 0x08, CVehicleStateEachFrame array
    int32 RecordingDataSize;// 0x10, bytes
    uint8 NumTimesUsed;     // 0x14, refcount (wraps, TERAMATI)
    // 0x15..0x17 padding
};

VALIDATE_SIZE(CVehicleRecordingStreaming, 0x18);
VALIDATE_OFFSET(CVehicleRecordingStreaming, FileNameNumber, 0x00);
VALIDATE_OFFSET(CVehicleRecordingStreaming, pRecordingData, 0x08);
VALIDATE_OFFSET(CVehicleRecordingStreaming, RecordingDataSize, 0x10);
VALIDATE_OFFSET(CVehicleRecordingStreaming, NumTimesUsed, 0x14);

class CVehicleRecording {
public:
    static CVehicle* pVehicleForPlayback[16];      // 0x9974E0
    static uint8* pPlaybackBuffer[16];             // 0x997560
    static int32 PlaybackIndex[16];                // 0x9975E0, byte offset
    static int32 PlaybackBufferSize[16];           // 0x997620, bytes
    static float PlaybackRunningTime[16];          // 0x997660
    static float PlaybackSpeed[16];                // 0x9976A0
    static bool bPlaybackGoingOn[16];              // 0x9976E0
    static bool bPlaybackLooped[16];               // 0x9976F0
    static bool bPlaybackPaused[16];               // 0x997700
    static bool bUseCarAI[16];                     // 0x997710
    static uint8 DisplayMode[16];                  // 0x997720, unused here
    static int32 PlayBackStreamingIndex[16];       // 0x997730
    static CVehicleRecordingStreaming StreamingArray[475]; // 0x997770
    static int32 NumPlayBackFiles;                 // 0x99A3F8

    static void InitAtStartOfGame();               // 0x3EA880
    static void Init();                            // 0x3EA914
    static void ShutDown();                        // 0x3EA984
    // useAI (arg3): true = car drives the recording itself
    // (AutoPilot.Mission := 0x22, seek closest frame); false =
    // infinite-mass playback. looped is arg4. (TERAMATI)
    static void StartPlaybackRecordedCar(CVehicle* vehicle,
                                         uint32 fileNumber,
                                         bool useAI, bool looped); // 0x3EA9E0
    // Returns 0 when not found (quirk, TERAMATI), so callers
    // silently fall back to StreamingArray[0].
    static int32 FindIndexWithFileNameNumber(int32 fileNumber); // 0x3EAD64
    static void RequestRecordingFile(int32 fileNumber);         // 0x3EADAC
    static void SetRecordingToPointClosestToCoors(int32 index,
                                                  CVector coors); // 0x3EADFC
    static void StopPlaybackRecordedCar(CVehicle* vehicle);     // 0x3EAE7C
    static void StopPlaybackWithIndex(int32 index);             // 0x3EB1F0
    static bool IsPlaybackGoingOnForCar(CVehicle* vehicle);     // 0x3EB2C0
    // Always returns false in this build (stub, TERAMATI).
    static bool IsPlaybackPausedForCar(CVehicle* vehicle);      // 0x3EB424
    static void SetPlaybackSpeed(CVehicle* vehicle, float speed); // 0x3EB42C
    static void PausePlaybackRecordedCar(CVehicle* vehicle);    // 0x3EB608
    static void UnpausePlaybackRecordedCar(CVehicle* vehicle);  // 0x3EB65C
    static void ChangeCarPlaybackToUseAI(CVehicle* vehicle);    // 0x3EB6AC
    static void SkipToEndAndStopPlaybackRecordedCar(CVehicle* vehicle); // 0x3EB7E8
    static void RestoreInfoForCar(CVehicle* vehicle,
                                  CVehicleStateEachFrame* frame,
                                  bool stop);                   // 0x3EBB78
    static void SaveOrRetrieveDataForThisFrame();               // 0x3EBD14
    static void InterpolateInfoForCar(CVehicle* vehicle,
                                      CVehicleStateEachFrame* frame,
                                      float ratio);             // 0x3EC078
    static void RestoreInfoForMatrix(CMatrix& matrix,
                                     CVehicleStateEachFrame* frame); // 0x3EC2F4
    static void SkipForwardInRecording(CVehicle* vehicle,
                                       float distance);         // 0x3EC3A4
    static void RenderLineSegment(int32& numVertices);          // 0x3EC508
    static void Render();                                       // 0x3EC598, empty
    static int32 RegisterRecordingFile(const char* name);       // 0x3EC59C
    static bool HasRecordingFileBeenLoaded(int32 fileNumber);   // 0x3EC61C
    static void RemoveRecordingFile(int32 fileNumber);          // 0x3EC67C
    static void Load(RwStream* stream, int32 index, int32 size); // 0x3EC6EC
    static void SmoothRecording(int32 index);                   // 0x3EC7E8
    static void RemoveAllRecordingsThatArentUsed();             // 0x3EC850

    // Declared in DWARF (record.h:130..189) but with NO symbol
    // in the locked build (inlined / dead in the original);
    // declared only, never defined here.
    static void StoreInfoForMatrix(CMatrix* matrix,
                                   CVehicleStateEachFrame* frame);
    static void StoreInfoForCar(CVehicle* vehicle,
                                CVehicleStateEachFrame* frame);
    static int32 GetRecordingNumber(int32 index);
};

VALIDATE_SIZE(CVehicleRecording, 0x1);
