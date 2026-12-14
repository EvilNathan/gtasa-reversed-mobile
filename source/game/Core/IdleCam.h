#pragma once

#include "Camera.h" // CCam, CCamera/TheCamera, CEntity, CVector

// CIdleCam — original class defined inside Core/Camera.cpp
// (DWARF decl Camera.cpp:387, size 0xA8, no vtable: first member
// at offset 0). All 16 ledger CIdleCam symbols
// (0x49FC2C, 0x4B0850, 0x4B1878..0x4B2B6C) are reimplemented in
// IdleCam.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...c6af11). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Ctor/dtor have no out-of-line symbol in the binary (inlined,
// DWARF Camera.cpp:447-448). The inlined ctor at the gIdleCam
// global-init site (0x234A34) writes exactly the Init() values,
// so the inline ctor below just calls Init(); like Init(), it
// leaves lastFrameProcessed and pCam untouched (TERAMATI).
// gIdleCam @ 0xBBB698 (BSS).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Cam.cpp defines `uint8 gIdleCam[0xA8] asm("gIdleCam")` and
//   CCam::Init writes its fields by raw offset (the inlined
//   Reset(true)). Remove that definition (IdleCam.cpp owns the
//   typed one) and rewrite those writes via this header.
// - Camera.cpp does not declare CIdleCam at all yet; callers of
//   gIdleCam there (if added) should include this header.
class CIdleCam {
public:
    CEntity* pTarget;                          // 0x00
    CVector positionToSlerpFrom;               // 0x08
    float timeSlerpStarted;                    // 0x14
    float slerpDuration;                       // 0x18
    CVector lastIdlePos;                       // 0x1C
    float slerpTime;                           // 0x28
    float timeControlsIdleForIdleToKickIn;     // 0x2C
    float timeIdleCamStarted;                  // 0x30
    int32 lastFrameProcessed;                  // 0x34
    float timeLastTargetSelected;              // 0x38
    float timeMinimumToLookAtSomething;        // 0x3C
    float timeTargetEntityWasLastVisible;      // 0x40
    float timeToConsiderNonVisibleEntityAsOccluded; // 0x44
    float distTooClose;                        // 0x48
    float distStartFOVZoom;                    // 0x4C
    float distTooFar;                          // 0x50
    int32 targetLOSFramestoReject;             // 0x54
    int32 targetLOSCounter;                    // 0x58
    int32 zoomState;                           // 0x5C
    float zoomFrom;                            // 0x60
    float zoomTo;                              // 0x64
    float timeZoomStarted;                     // 0x68
    float zoomNearest;                         // 0x6C
    float zoomFarthest;                        // 0x70
    float curFOV;                              // 0x74
    float durationFOVZoom;                     // 0x78
    bool bForceAZoomOut;                       // 0x7C
    bool bHasZoomedIn;                         // 0x7D
    // 0x7E..0x7F padding
    float timeBeforeNewZoomIn;                 // 0x80
    float timeLastZoomIn;                      // 0x84
    float increaseMinimumTimeFactorforZoomedIn; // 0x88
    float degreeShakeIdleCam;                  // 0x8C
    float shakeBuildUpTime;                    // 0x90
    int32 lastTimePadTouched;                  // 0x94
    int32 idleTickerFrames;                    // 0x98
    // 0x9C..0x9F padding
    CCam* pCam;                                // 0xA0

    CIdleCam() { Init(); } // inlined in the original, no symbol
    ~CIdleCam() = default; // inlined in the original, no symbol

    void Init();                    // 0x4B1880
    void Reset(bool resetPadTime);  // 0x4B0850 (arg name INFERENSI)
    void IdleCamGeneralProcess();   // 0x49FC2C
    bool Process();                 // 0x4B1930
    void Run();                     // 0x4B1A94
    void ProcessTargetSelection();  // 0x4B1CE0
    float ProcessSlerp(float* rotX, float* rotZ); // 0x4B1FC8
    void ProcessFOVZoom(float slerpTimeArg);      // 0x4B21E0
    bool IsItTimeForIdleCam();      // 0x4B1878
    void GetLookAtPositionOnTarget(CEntity* target, CVector* out);
                                    // 0x4B1C80
    bool IsTargetValid(CEntity* target);          // 0x4B1B1C
    void SetTarget(CEntity* target);              // 0x4B1EFC
    void SetTargetPlayer();                       // 0x4B1A5C
    void FinaliseIdleCamera(float rotX, float rotZ, float shake);
                                    // 0x4B25D0
    void VectorToAnglesRotXRotZ(CVector* vec, float* rotX,
                                float* rotZ);     // 0x4B2B6C
    void ProcessIdleCamTicker();    // 0x4B19C8
};

VALIDATE_SIZE(CIdleCam, 0xA8);
VALIDATE_OFFSET(CIdleCam, pTarget, 0x00);
VALIDATE_OFFSET(CIdleCam, positionToSlerpFrom, 0x08);
VALIDATE_OFFSET(CIdleCam, timeSlerpStarted, 0x14);
VALIDATE_OFFSET(CIdleCam, slerpDuration, 0x18);
VALIDATE_OFFSET(CIdleCam, lastIdlePos, 0x1C);
VALIDATE_OFFSET(CIdleCam, slerpTime, 0x28);
VALIDATE_OFFSET(CIdleCam, timeControlsIdleForIdleToKickIn, 0x2C);
VALIDATE_OFFSET(CIdleCam, timeIdleCamStarted, 0x30);
VALIDATE_OFFSET(CIdleCam, lastFrameProcessed, 0x34);
VALIDATE_OFFSET(CIdleCam, timeLastTargetSelected, 0x38);
VALIDATE_OFFSET(CIdleCam, timeMinimumToLookAtSomething, 0x3C);
VALIDATE_OFFSET(CIdleCam, timeTargetEntityWasLastVisible, 0x40);
VALIDATE_OFFSET(CIdleCam, timeToConsiderNonVisibleEntityAsOccluded,
                0x44);
VALIDATE_OFFSET(CIdleCam, distTooClose, 0x48);
VALIDATE_OFFSET(CIdleCam, distStartFOVZoom, 0x4C);
VALIDATE_OFFSET(CIdleCam, distTooFar, 0x50);
VALIDATE_OFFSET(CIdleCam, targetLOSFramestoReject, 0x54);
VALIDATE_OFFSET(CIdleCam, targetLOSCounter, 0x58);
VALIDATE_OFFSET(CIdleCam, zoomState, 0x5C);
VALIDATE_OFFSET(CIdleCam, zoomFrom, 0x60);
VALIDATE_OFFSET(CIdleCam, zoomTo, 0x64);
VALIDATE_OFFSET(CIdleCam, timeZoomStarted, 0x68);
VALIDATE_OFFSET(CIdleCam, zoomNearest, 0x6C);
VALIDATE_OFFSET(CIdleCam, zoomFarthest, 0x70);
VALIDATE_OFFSET(CIdleCam, curFOV, 0x74);
VALIDATE_OFFSET(CIdleCam, durationFOVZoom, 0x78);
VALIDATE_OFFSET(CIdleCam, bForceAZoomOut, 0x7C);
VALIDATE_OFFSET(CIdleCam, bHasZoomedIn, 0x7D);
VALIDATE_OFFSET(CIdleCam, timeBeforeNewZoomIn, 0x80);
VALIDATE_OFFSET(CIdleCam, timeLastZoomIn, 0x84);
VALIDATE_OFFSET(CIdleCam, increaseMinimumTimeFactorforZoomedIn,
                0x88);
VALIDATE_OFFSET(CIdleCam, degreeShakeIdleCam, 0x8C);
VALIDATE_OFFSET(CIdleCam, shakeBuildUpTime, 0x90);
VALIDATE_OFFSET(CIdleCam, lastTimePadTouched, 0x94);
VALIDATE_OFFSET(CIdleCam, idleTickerFrames, 0x98);
VALIDATE_OFFSET(CIdleCam, pCam, 0xA0);

extern CIdleCam gIdleCam asm("gIdleCam"); // 0xBBB698
