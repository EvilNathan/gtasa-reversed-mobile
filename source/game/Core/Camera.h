#pragma once

#include "../../core/Types.h"
#include "Entity.h" // CEntity, CRect, CPlaceable, CVector, CMatrix

// CCamera + CCam + CQueuedMode + CCamPathSplines — original in
// Core/Camera.cpp / Core/Camera.h (DWARF decl Camera.h:448,
// CCamera size 0xDB0; CCam Camera.h:96 size 0x228; CQueuedMode
// Camera.h:430 size 0x0C; CCamPathSplines Camera.h:69 size 0x08).
// All 131 ledger CCamera rows (129 unique symbols; C1/C2 and
// D1/D2 alias pairs) are reimplemented in Camera.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), main body 0x4B08DC..0x4C0D10 plus
// IsSphereVisible 0x3C0430, GetCamDirectlyBehind 0x49FCB8,
// LoadPathSplines/DeleteCutSceneCamDataMemory 0x54DC14/0x54DDA0
// and Init 0x55BA30. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV7CCamera @ 0x82F990 (size 0x20, TERAMATI from
// relocations): only the CPlaceable virtual destructor is
// overridden (D2 0x4B4B78, D0 0x4B4BDC). TheCamera @ 0xBBA8D0.
// Layout below is DWARF member-for-member, including the
// original's misspellings (m_bcutsceneFinished,
// m_bJustInitalised, m_vecDoingSpecialInterPolation is a bool).
// bool8 members are uint8 (same ABI, matches mangling where
// they appear in signatures).
//
// CCam's own 56 ledger symbols are a separate class/batch;
// only the CCam methods CCamera calls are declared here, with
// their original mangled names, as externals. Same for
// CPed/CVehicle/CPlayerPed/CAutomobile/CGarage fields: reached
// by raw offset in Camera.cpp, names BELUM TERBUKTI unless
// noted.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/Collision.h defines a stub CCamera (only
//   IsExtraEntityToIgnore) + TheCamera; Collision/ColAccel.h
//   and ModelInfo/BaseModelInfo.h define partial CCamera
//   (LODDistMultiplier at +0xF4) + TheCamera. Replace all
//   three with this header; LODDistMultiplier offset agrees.
// - Entity.cpp reaches TheCamera fields by offset and declares
//   IsSphereVisible via asm alias; the real class/method here
//   supersede both.
// - Animation/CutsceneMgr.cpp declares TheCamera as uint8[]
//   plus asm aliases for GetCutSceneFinishTime etc.; dedupe
//   against this header.

class CPed;
class CVehicle;
class CPlayerPed;
class CAutomobile;
class CGarage;
struct RwCamera; // RenderWare

// eCamMode (DWARF enumeration in CCam, Camera.h:101; values
// TERAMATI). Stored in int16 fields (CCam::Mode,
// CQueuedMode::Mode, m_ModeForTwoPlayers*).
enum eCamMode : int32 {
    MODE_NONE = 0,
    MODE_TOPDOWN = 1,
    MODE_GTACLASSIC = 2,
    MODE_BEHINDCAR = 3,
    MODE_FOLLOWPED = 4,
    MODE_AIMING = 5,
    MODE_DEBUG = 6,
    MODE_SNIPER = 7,
    MODE_ROCKETLAUNCHER = 8,
    MODE_MODELVIEW = 9,
    MODE_BILL = 10,
    MODE_SYPHON = 11,
    MODE_CIRCLE = 12,
    MODE_CHEESYZOOM = 13,
    MODE_WHEELCAM = 14,
    MODE_FIXED = 15,
    MODE_1STPERSON = 16,
    MODE_FLYBY = 17,
    MODE_CAM_ON_A_STRING = 18,
    MODE_REACTION = 19,
    MODE_FOLLOW_PED_WITH_BIND = 20,
    MODE_CHRIS = 21,
    MODE_BEHINDBOAT = 22,
    MODE_PLAYER_FALLEN_WATER = 23,
    MODE_CAM_ON_TRAIN_ROOF = 24,
    MODE_CAM_RUNNING_SIDE_TRAIN = 25,
    MODE_BLOOD_ON_THE_TRACKS = 26,
    MODE_IM_THE_PASSENGER_WOOWOO = 27,
    MODE_SYPHON_CRIM_IN_FRONT = 28,
    MODE_PED_DEAD_BABY = 29,
    MODE_PILLOWS_PAPS = 30,
    MODE_LOOK_AT_CARS = 31,
    MODE_ARRESTCAM_ONE = 32,
    MODE_ARRESTCAM_TWO = 33,
    MODE_M16_1STPERSON = 34,
    MODE_SPECIAL_FIXED_FOR_SYPHON = 35,
    MODE_FIGHT_CAM = 36,
    MODE_TOP_DOWN_PED = 37,
    MODE_LIGHTHOUSE = 38,
    MODE_SNIPER_RUNABOUT = 39,
    MODE_ROCKETLAUNCHER_RUNABOUT = 40,
    MODE_1STPERSON_RUNABOUT = 41,
    MODE_M16_1STPERSON_RUNABOUT = 42,
    MODE_FIGHT_CAM_RUNABOUT = 43,
    MODE_EDITOR = 44,
    MODE_HELICANNON_1STPERSON = 45,
    MODE_CAMERA = 46,
    MODE_ATTACHCAM = 47,
    MODE_TWOPLAYER = 48,
    MODE_TWOPLAYER_IN_CAR_AND_SHOOTING = 49,
    MODE_TWOPLAYER_SEPARATE_CARS = 50,
    MODE_ROCKETLAUNCHER_HS = 51,
    MODE_ROCKETLAUNCHER_RUNABOUT_HS = 52,
    MODE_AIMWEAPON = 53,
    MODE_TWOPLAYER_SEPARATE_CARS_TOPDOWN = 54,
    MODE_AIMWEAPON_FROMCAR = 55,
    MODE_DW_HELI_CHASE = 56,
    MODE_DW_CAM_MAN = 57,
    MODE_DW_BIRDY = 58,
    MODE_DW_PLANE_SPOTTER = 59,
    MODE_DW_DOG_FIGHT = 60,
    MODE_DW_FISH = 61,
    MODE_DW_PLANECAM1 = 62,
    MODE_DW_PLANECAM2 = 63,
    MODE_DW_PLANECAM3 = 64,
    MODE_AIMWEAPON_ATTACHED = 65,
};

// CCamPathSplines (size 0x08): one heap float array; ctor/dtor
// have no ledger symbol (inlined in the original, DWARF decl
// Camera.h:74-75) — the defaults below only zero the pointer,
// which is what CCamera's ctor relies on (TERAMATI there).
class CCamPathSplines {
public:
    float* m_arr_PathData = nullptr; // 0x00
};
VALIDATE_SIZE(CCamPathSplines, 0x8);
VALIDATE_OFFSET(CCamPathSplines, m_arr_PathData, 0x0);

// CQueuedMode (size 0x0C, DWARF Camera.h:430). Note Duration
// at +0x04 leaves +0x02..0x03 padding after Mode. No NSDMIs:
// CCamera's ctor (0x4B49E8) never writes m_PlayerMode or
// PlayerWeaponMode, so both stay uninitialised until Init /
// ClearPlayerWeaponMode (TERAMATI disasm + r8 camera diff
// @0x800 orig=pattern rev=00).
class CQueuedMode {
public:
    int16 Mode;       // 0x00
    float Duration;   // 0x04
    int16 MinZoom;    // 0x08
    int16 MaxZoom;    // 0x0A
};
VALIDATE_SIZE(CQueuedMode, 0xC);
VALIDATE_OFFSET(CQueuedMode, Mode, 0x0);
VALIDATE_OFFSET(CQueuedMode, Duration, 0x4);
VALIDATE_OFFSET(CQueuedMode, MinZoom, 0x8);
VALIDATE_OFFSET(CQueuedMode, MaxZoom, 0xA);

// CCam (size 0x228, DWARF Camera.h:96). Layout only plus the
// external methods CCamera calls; CCam's own bodies are a
// separate batch (56 ledger symbols, 0x49EEBC..0x4C0D10 area).
// No ctor/dtor symbol exists for CCam in the binary (inlined);
// CCamera's ctor/Init initialise the fields that matter.
class CCam {
public:
    bool bBelowMinDist; // 0x00
    bool bBehindPlayerDesired; // 0x01
    bool m_bCamLookingAtVector; // 0x02
    bool m_bCollisionChecksOn; // 0x03
    bool m_bFixingBeta; // 0x04
    bool m_bTheHeightFixerVehicleIsATrain; // 0x05
    bool LookBehindCamWasInFront; // 0x06
    bool LookingBehind; // 0x07
    bool LookingLeft; // 0x08
    bool LookingRight; // 0x09
    bool ResetStatics; // 0x0a
    bool ResetKeyboardStatics; // 0x0b
    bool Rotating; // 0x0c
    int16 Mode; // 0x0e
    uint32 m_uiFinishTime; // 0x10
    int32 m_iDoCollisionChecksOnFrameNum; // 0x14
    int32 m_iDoCollisionCheckEveryNumOfFrames; // 0x18
    int32 m_iFrameNumWereAt; // 0x1c
    int32 DirectionWasLooking; // 0x20
    float m_fSyphonModeTargetZOffSet; // 0x24
    float m_fAlphaSpeedOverOneFrame; // 0x28
    float m_fBetaSpeedOverOneFrame; // 0x2c
    float m_fCamBufferedHeight; // 0x30
    float m_fCamBufferedHeightSpeed; // 0x34
    float m_fCloseInPedHeightOffset; // 0x38
    float m_fCloseInPedHeightOffsetSpeed; // 0x3c
    float m_fCloseInCarHeightOffset; // 0x40
    float m_fCloseInCarHeightOffsetSpeed; // 0x44
    float m_fDimensionOfHighestNearCar; // 0x48
    float m_fDistanceBeforeChanges; // 0x4c
    float m_fFovSpeedOverOneFrame; // 0x50
    float m_fMinDistAwayFromCamWhenInterPolating; // 0x54
    float m_fPedBetweenCameraHeightOffset; // 0x58
    float m_fPlayerInFrontSyphonAngleOffSet; // 0x5c
    float m_fRadiusForDead; // 0x60
    float m_fRealGroundDist; // 0x64
    float m_fTimeElapsedFloat; // 0x68
    float m_fTilt; // 0x6c
    float m_fTiltSpeed; // 0x70
    float m_fTransitionBeta; // 0x74
    float m_fTrueBeta; // 0x78
    float m_fTrueAlpha; // 0x7c
    float m_fInitialPlayerOrientation; // 0x80
    float Alpha; // 0x84
    float AlphaSpeed; // 0x88
    float FOV; // 0x8c
    float FOVSpeed; // 0x90
    float Beta; // 0x94
    float BetaSpeed; // 0x98
    float Distance; // 0x9c
    float DistanceSpeed; // 0xa0
    float CA_MIN_DISTANCE; // 0xa4
    float CA_MAX_DISTANCE; // 0xa8
    float SpeedVar; // 0xac
    float m_fCameraHeightMultiplier; // 0xb0
    float m_fTargetZoomGroundOne; // 0xb4
    float m_fTargetZoomGroundTwo; // 0xb8
    float m_fTargetZoomGroundThree; // 0xbc
    float m_fTargetZoomOneZExtra; // 0xc0
    float m_fTargetZoomTwoZExtra; // 0xc4
    float m_fTargetZoomTwoInteriorZExtra; // 0xc8
    float m_fTargetZoomThreeZExtra; // 0xcc
    float m_fTargetZoomZCloseIn; // 0xd0
    float m_fMinRealGroundDist; // 0xd4
    float m_fTargetCloseInDist; // 0xd8
    float Beta_Targeting; // 0xdc
    float X_Targetting; // 0xe0
    float Y_Targetting; // 0xe4
    int32 CarWeAreFocussingOn; // 0xe8
    float CarWeAreFocussingOnI; // 0xec
    float m_fCamBumpedHorz; // 0xf0
    float m_fCamBumpedVert; // 0xf4
    int32 m_nCamBumpedTime; // 0xf8
    static int32 CAM_BUMPED_SWING_PERIOD; // static, DWARF
    static int32 CAM_BUMPED_END_TIME; // static, DWARF
    static float CAM_BUMPED_DAMP_RATE; // static, DWARF
    static float CAM_BUMPED_MOVE_MULT; // static, DWARF
    CVector m_cvecSourceSpeedOverOneFrame; // 0xfc
    CVector m_cvecTargetSpeedOverOneFrame; // 0x0108
    CVector m_cvecUpOverOneFrame; // 0x0114
    CVector m_cvecTargetCoorsForFudgeInter; // 0x0120
    CVector m_cvecCamFixedModeVector; // 0x012c
    CVector m_cvecCamFixedModeSource; // 0x0138
    CVector m_cvecCamFixedModeUpOffSet; // 0x0144
    CVector m_vecLastAboveWaterCamPosition; // 0x0150
    CVector m_vecBufferedPlayerBodyOffset; // 0x015c
    CVector Front; // 0x0168
    CVector Source; // 0x0174
    CVector SourceBeforeLookBehind; // 0x0180
    CVector Up; // 0x018c
    CVector m_arrPreviousVectors[2]; // 0x0198
    CVector m_aTargetHistoryPos[4]; // 0x01b0
    uint32 m_nTargetHistoryTime[4]; // 0x01e0
    int32 m_nCurrentHistoryPoints; // 0x01f0
    CEntity* CamTargetEntity; // 0x01f8
    float m_fCameraDistance; // 0x0200
    float m_fIdealAlpha; // 0x0204
    float m_fPlayerVelocity; // 0x0208
    CAutomobile* m_pLastCarEntered; // 0x0210
    CPed* m_pLastPedLookedAt; // 0x0218
    bool m_bFirstPersonRunAboutActive; // 0x0220

    // All 56 ledger CCam methods, defined in Cam.cpp (CCam
    // batch). Return types TERAMATI from DWARF decls
    // (Camera.h:295-412); addresses are the original entries.
    // NOTE (CCam batch): the placeholder LookRight() gained its
    // bool parameter (ledger _ZN4CCam9LookRightEb) and the
    // placeholder RemoveEntRefs() was dropped — no such symbol
    // exists in the locked binary.
    void Init();                    // 0x4B06A4
    void Process();                 // 0x49EEBC
    bool Using3rdPersonMouseCam();  // 0x49FC78
    bool GetWeaponFirstPersonOn();  // 0x4B0664
    bool GetBoatLook_L_R_HeightOffset(float& offset); // 0x4B0608
    void GetVectorsReadyForRW();    // 0x4B02B4
    bool LookBehind();              // 0x4AF3EC
    bool LookLeft();                // 0x4B13C0, tail-calls LookRight(false)
    bool LookRight(bool right);     // 0x4AFBF0
    void DoCamBump(float horz, float vert); // 0x4BF800
    void KeepTrackOfTheSpeed(const CVector& source,
                             const CVector& target, const CVector& up,
                             const float& alpha, const float& beta,
                             const float& fov); // 0x4AF034

    void Process_FollowCar_SA(const CVector& target, float alpha,
                              float beta, float dist, bool arg); // 0x49FD38
    void Process_FollowPed_SA(const CVector& target, float alpha,
                              float beta, float dist, bool arg); // 0x4A22B8
    void Process_FollowPedWithMouse(const CVector& target, float alpha,
                                    float beta, float dist); // 0x4A1894
    void Process_M16_1stPerson(const CVector& target, float alpha,
                               float beta, float dist); // 0x4A3EA8
    void Process_Rocket(const CVector& target, float alpha, float beta,
                        float dist, bool arg); // 0x4A5484
    void Process_AimWeapon(const CVector& target, float alpha,
                           float beta, float dist); // 0x4A5B04
    bool Process_WheelCam(const CVector& target, float alpha, float beta,
                          float dist); // 0x4A73E0
    void Process_Fixed(const CVector& target, float alpha, float beta,
                       float dist); // 0x4A7C58
    void Process_SpecialFixedForSyphon(const CVector& target, float alpha,
                                       float beta, float dist); // 0x4A7EDC
    void Process_1stPerson(const CVector& target, float alpha, float beta,
                           float dist); // 0x4A8118
    void Process_1rstPersonPedOnPC(const CVector& target, float alpha,
                                   float beta, float dist); // 0x4AA960
    void Process_Editor(const CVector& target, float alpha, float beta,
                        float dist); // 0x4AA410
    void Process_FlyBy(const CVector& target, float alpha, float beta,
                       float dist); // 0x54E18C
    void Process_BehindCar(const CVector& target, float alpha, float beta,
                           float dist); // 0x4C0D04, empty
    void ProcessPedsDeadBaby();    // 0x4A86E0
    void Process_AttachedCam();    // 0x4ABD34
    bool ProcessArrestCamOne();    // 0x4AB160
    bool ProcessArrestCamTwo();    // 0x4C0D10, returns true
    bool IsTargetInWater(const CVector& target); // 0x4C0CEC, returns false
    CVector DoAverageOnVector(const CVector& vec); // 0x4C0CF4, returns zero

    void Process_Cam_TwoPlayer();                    // 0x4A8B18
    void Process_Cam_TwoPlayer_InCarAndShooting();   // 0x4A9330
    void Process_Cam_TwoPlayer_Separate_Cars();      // 0x4A9DE0
    void Process_Cam_TwoPlayer_Separate_Cars_TopDown(); // 0x4AA27C
    void Process_Cam_TwoPlayer_CalcSource(float arg, CVector* source,
                                          CVector* target,
                                          CVector* up); // 0x4B4040
    bool Process_Cam_TwoPlayer_TestLOSs(CVector pos); // 0x4B4210
    CEntity* Get_TwoPlayer_AimVector(CVector& out);   // 0x4B4864
    bool RotCamIfInFrontCar(const CVector& target, float arg); // 0x4B42F8

    bool GetLookOverShoulderPos(CEntity* entity, CPed* ped, CVector& source,
                                CVector& target); // 0x4B33BC
    bool GetLookAlongGroundPos(CEntity* entity, CPed* ped, CVector& source,
                               CVector& target); // 0x4B3594
    bool GetLookFromLampPostPos(CEntity* entity, CPed* ped, CVector& source,
                                CVector& target); // 0x4B36B4

    // DW ciney cams (bool = still running / not finished).
    bool Process_DW_HeliChaseCam(bool arg);   // 0x4AC06C
    bool Process_DW_CamManCam(bool arg);      // 0x4ACC74
    bool Process_DW_BirdyCam(bool arg);       // 0x4AD3CC
    bool Process_DW_PlaneSpotterCam(bool arg); // 0x4ADD24
    bool Process_DW_DogFightCam(bool arg);    // 0x4AE2A8, stub
    bool Process_DW_FishCam(bool arg);        // 0x4AE2BC, stub
    bool Process_DW_PlaneCam1(bool arg);      // 0x4AE2D0
    bool Process_DW_PlaneCam2(bool arg);      // 0x4AE7CC
    bool Process_DW_PlaneCam3(bool arg);      // 0x4AECB4
    bool ProcessDWBustedCam1(CPed* ped, bool arg); // 0x4B3074
    void GetCoreDataForDWCineyCamMode(CEntity** entity, CVehicle** vehicle,
                                      CVector* a, CVector* b, CVector* c,
                                      CVector* d, CVector* e, CVector* f,
                                      float* g, CVector* h, float* i,
                                      class CColSphere* sphere); // 0x4C02E4
    void CacheLastSettingsDWCineyCam(); // 0x4C04CC
    void Finalise_DW_CineyCams(CVector* source, CVector* target, float a,
                               float b, float c, float d); // 0x4C06EC
    bool IsTimeToExitThisDWCineyCamMode(int32 mode, CVector* source,
                                        CVector* target, float arg,
                                        bool arg2); // 0x4C0B74
};
VALIDATE_SIZE(CCam, 0x228);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CCam, Mode, 0xE);
VALIDATE_OFFSET(CCam, Alpha, 0x84);
VALIDATE_OFFSET(CCam, FOV, 0x8C);
VALIDATE_OFFSET(CCam, Beta, 0x94);
VALIDATE_OFFSET(CCam, Front, 0x168);
VALIDATE_OFFSET(CCam, Source, 0x174);
VALIDATE_OFFSET(CCam, Up, 0x18C);
VALIDATE_OFFSET(CCam, CamTargetEntity, 0x1F8);
VALIDATE_OFFSET(CCam, m_bFirstPersonRunAboutActive, 0x220);
#pragma GCC diagnostic pop

class CCamera : public CPlaceable {
public:
    // Nested enums (DWARF, Camera.h:453-457; values TERAMATI).
    enum { FRUSTUM_LEFT = 0, FRUSTUM_RIGHT = 1, FRUSTUM_BOTTOM = 2,
           FRUSTUM_TOP = 3 };
    enum { TRANS_NONE = 0, TRANS_INTERPOLATION = 1,
           TRANS_JUMP_CUT = 2 };
    enum { FADE_OUT = 0, FADE_IN = 1 };

    // CVehicleCamTweak (DWARF Camera.h:1034, size 0x10).
    struct CVehicleCamTweak {
        int32 m_ModelId = 0;      // 0x00
        float m_LenMod = 0.0f;    // 0x04
        float m_TargetZMod = 0.0f; // 0x08
        float m_PitchMod = 0.0f;  // 0x0C
    };

    bool m_bAboveGroundTrainNodesLoaded; // 0x20
    bool m_bBelowGroundTrainNodesLoaded; // 0x21
    bool m_bCamDirectlyBehind; // 0x22
    bool m_bCamDirectlyInFront; // 0x23
    bool m_bCameraJustRestored; // 0x24
    bool m_bcutsceneFinished; // 0x25
    bool m_bCullZoneChecksOn; // 0x26
    bool m_bIdleOn; // 0x27
    bool m_bInATunnelAndABigVehicle; // 0x28
    bool m_bInitialNodeFound; // 0x29
    bool m_bInitialNoNodeStaticsSet; // 0x2a
    bool m_bIgnoreFadingStuffForMusic; // 0x2b
    bool m_bPlayerIsInGarage; // 0x2c
    bool m_bPlayerWasOnBike; // 0x2d
    bool m_bJustCameOutOfGarage; // 0x2e
    bool m_bJustInitalised; // 0x2f
    uint8 m_bJust_Switched; // 0x30
    bool m_bLookingAtPlayer; // 0x31
    bool m_bLookingAtVector; // 0x32
    bool m_bMoveCamToAvoidGeom; // 0x33
    bool m_bObbeCinematicPedCamOn; // 0x34
    bool m_bObbeCinematicCarCamOn; // 0x35
    bool m_bRestoreByJumpCut; // 0x36
    bool m_bUseNearClipScript; // 0x37
    bool m_bStartInterScript; // 0x38
    uint8 m_bStartingSpline; // 0x39
    bool m_bTargetJustBeenOnTrain; // 0x3a
    bool m_bTargetJustCameOffTrain; // 0x3b
    bool m_bUseSpecialFovTrain; // 0x3c
    bool m_bUseTransitionBeta; // 0x3d
    bool m_bUseScriptZoomValuePed; // 0x3e
    bool m_bUseScriptZoomValueCar; // 0x3f
    bool m_bWaitForInterpolToFinish; // 0x40
    bool m_bItsOkToLookJustAtThePlayer; // 0x41
    bool m_bWantsToSwitchWidescreenOff; // 0x42
    bool m_WideScreenOn; // 0x43
    bool m_1rstPersonRunCloseToAWall; // 0x44
    bool m_bHeadBob; // 0x45
    bool m_bVehicleSuspenHigh; // 0x46
    bool m_bEnable1rstPersonCamCntrlsScript; // 0x47
    bool m_bAllow1rstPersonWeaponsCamera; // 0x48
    bool m_bCooperativeCamMode; // 0x49
    bool m_bAllowShootingWith2PlayersInCar; // 0x4a
    bool m_bDisableFirstPersonInCar; // 0x4b
    int16 m_ModeForTwoPlayersSeparateCars; // 0x4c
    int16 m_ModeForTwoPlayersSameCarShootingAllowed; // 0x4e
    int16 m_ModeForTwoPlayersSameCarShootingNotAllowed; // 0x50
    int16 m_ModeForTwoPlayersNotBothInCar; // 0x52
    bool m_bGarageFixedCamPositionSet; // 0x54
    bool m_vecDoingSpecialInterPolation; // 0x55
    bool m_bScriptParametersSetForInterPol; // 0x56
    bool m_bFading; // 0x57
    bool m_bMusicFading; // 0x58
    bool m_bMusicFadedOut; // 0x59
    bool m_bFailedCullZoneTestPreviously; // 0x5a
    bool m_FadeTargetIsSplashScreen; // 0x5b
    bool WorldViewerBeingUsed; // 0x5c
    uint8 m_uiTransitionJUSTStarted; // 0x5d
    uint8 m_uiTransitionState; // 0x5e
    uint8 ActiveCam; // 0x5f
    uint32 m_uiCamShakeStart; // 0x60
    uint32 m_uiFirstPersonCamLastInputTime; // 0x64
    uint32 m_uiLongestTimeInMill; // 0x68
    uint32 m_uiNumberOfTrainCamNodes; // 0x6c
    uint32 m_uiTimeLastChange; // 0x70
    uint32 m_uiTimeWeLeftIdle_StillNoInput; // 0x74
    uint32 m_uiTimeWeEnteredIdle; // 0x78
    uint32 m_uiTimeTransitionStart; // 0x7c
    uint32 m_uiTransitionDuration; // 0x80
    uint32 m_uiTransitionDurationTargetCoors; // 0x84
    int32 m_BlurBlue; // 0x88
    int32 m_BlurGreen; // 0x8c
    int32 m_BlurRed; // 0x90
    int32 m_BlurType; // 0x94
    int32 m_iWorkOutSpeedThisNumFrames; // 0x98
    int32 m_iNumFramesSoFar; // 0x9c
    int32 m_iCurrentTrainCamNode; // 0xa0
    int32 m_motionBlur; // 0xa4
    int32 m_imotionBlurAddAlpha; // 0xa8
    int32 m_iCheckCullZoneThisNumFrames; // 0xac
    int32 m_iZoneCullFrameNumWereAt; // 0xb0
    int32 WhoIsInControlOfTheCamera; // 0xb4
    int32 m_nCarZoom; // 0xb8
    float m_fCarZoomBase; // 0xbc
    float m_fCarZoomTotal; // 0xc0
    float m_fCarZoomSmoothed; // 0xc4
    float m_fCarZoomValueScript; // 0xc8
    int32 m_nPedZoom; // 0xcc
    float m_fPedZoomBase; // 0xd0
    float m_fPedZoomTotal; // 0xd4
    float m_fPedZoomSmoothed; // 0xd8
    float m_fPedZoomValueScript; // 0xdc
    float CamFrontXNorm; // 0xe0
    float CamFrontYNorm; // 0xe4
    float DistanceToWater; // 0xe8
    float HeightOfNearestWater; // 0xec
    float FOVDuringInter; // 0xf0
    float LODDistMultiplier; // 0xf4
    float GenerationDistMultiplier; // 0xf8
    float m_fAlphaSpeedAtStartInter; // 0xfc
    float m_fAlphaWhenInterPol; // 0x0100
    float m_fAlphaDuringInterPol; // 0x0104
    float m_fBetaDuringInterPol; // 0x0108
    float m_fBetaSpeedAtStartInter; // 0x010c
    float m_fBetaWhenInterPol; // 0x0110
    float m_fFOVWhenInterPol; // 0x0114
    float m_fFOVSpeedAtStartInter; // 0x0118
    float m_fStartingBetaForInterPol; // 0x011c
    float m_fStartingAlphaForInterPol; // 0x0120
    float m_PedOrientForBehindOrInFront; // 0x0124
    float m_CameraAverageSpeed; // 0x0128
    float m_CameraSpeedSoFar; // 0x012c
    float m_fCamShakeForce; // 0x0130
    float m_fFovForTrain; // 0x0134
    float m_fFOV_Wide_Screen; // 0x0138
    float m_fNearClipScript; // 0x013c
    float m_fOldBetaDiff; // 0x0140
    float m_fPositionAlongSpline; // 0x0144
    float m_ScreenReductionPercentage; // 0x0148
    float m_ScreenReductionSpeed; // 0x014c
    float m_AlphaForPlayerAnim1rstPerson; // 0x0150
    float Orientation; // 0x0154
    float PlayerExhaustion; // 0x0158
    float SoundDistUp; // 0x015c
    float SoundDistUpAsRead; // 0x0160
    float SoundDistUpAsReadOld; // 0x0164
    float m_fAvoidTheGeometryProbsTimer; // 0x0168
    int16 m_nAvoidTheGeometryProbsDirn; // 0x016c
    float m_fWideScreenReductionAmount; // 0x0170
    float m_fStartingFOVForInterPol; // 0x0174
    static float m_fMouseAccelHorzntl;
    static float m_fMouseAccelVertical;
    static float m_f3rdPersonCHairMultX;
    static float m_f3rdPersonCHairMultY;
    CCam Cams[3]; // 0x0178
    CGarage* pToGarageWeAreIn; // 0x07f0
    CGarage* pToGarageWeAreInForHackAvoidFirstPerson; // 0x07f8
    CQueuedMode m_PlayerMode; // 0x0800
    CQueuedMode PlayerWeaponMode; // 0x080c
    CVector m_PreviousCameraPosition; // 0x0818
    CVector m_RealPreviousCameraPosition; // 0x0824
    CVector m_cvecAimingTargetCoors; // 0x0830
    CVector m_vecFixedModeVector; // 0x083c
    CVector m_vecFixedModeSource; // 0x0848
    CVector m_vecFixedModeUpOffSet; // 0x0854
    CVector m_vecCutSceneOffset; // 0x0860
    CVector m_cvecStartingSourceForInterPol; // 0x086c
    CVector m_cvecStartingTargetForInterPol; // 0x0878
    CVector m_cvecStartingUpForInterPol; // 0x0884
    CVector m_cvecSourceSpeedAtStartInter; // 0x0890
    CVector m_cvecTargetSpeedAtStartInter; // 0x089c
    CVector m_cvecUpSpeedAtStartInter; // 0x08a8
    CVector m_vecSourceWhenInterPol; // 0x08b4
    CVector m_vecTargetWhenInterPol; // 0x08c0
    CVector m_vecUpWhenInterPol; // 0x08cc
    CVector m_vecClearGeometryVec; // 0x08d8
    CVector m_vecGameCamPos; // 0x08e4
    CVector SourceDuringInter; // 0x08f0
    CVector TargetDuringInter; // 0x08fc
    CVector UpDuringInter; // 0x0908
    CVector m_vecAttachedCamOffset; // 0x0914
    CVector m_vecAttachedCamLookAt; // 0x0920
    float m_fAttachedCamAngle; // 0x092c
    RwCamera* m_pRwCamera; // 0x0930
    CEntity* pTargetEntity; // 0x0938
    CEntity* pAttachedEntity; // 0x0940
    CCamPathSplines m_arrPathArray[4]; // 0x0948
    bool m_bMirrorActive; // 0x0968
    bool m_bResetOldMatrix; // 0x0969
    float m_sphereMapRadius; // 0x096c
    CMatrix m_cameraMatrix; // 0x0970
    CMatrix m_cameraMatrixOld; // 0x09c0
    CMatrix m_viewMatrix; // 0x0a10
    CMatrix m_matInverse; // 0x0a60
    CMatrix m_matMirrorInverse; // 0x0ab0
    CMatrix m_matMirror; // 0x0b00
    CVector m_vecFrustumNormals[4]; // 0x0b50
    CVector m_vecFrustumWorldNormals[4]; // 0x0b80
    CVector m_vecFrustumWorldNormals_Mirror[4]; // 0x0bb0
    float m_fFrustumPlaneOffsets[4]; // 0x0be0
    float m_fFrustumPlaneOffsets_Mirror[4]; // 0x0bf0
    CVector m_vecOldSourceForInter; // 0x0c00
    CVector m_vecOldFrontForInter; // 0x0c0c
    CVector m_vecOldUpForInter; // 0x0c18
    float m_vecOldFOVForInter; // 0x0c24
    float m_fFloatingFade; // 0x0c28
    float m_fFloatingFadeMusic; // 0x0c2c
    float m_fTimeToFadeOut; // 0x0c30
    float m_fTimeToFadeMusic; // 0x0c34
    float m_fTimeToWaitToFadeMusic; // 0x0c38
    float m_fFractionInterToStopMoving; // 0x0c3c
    float m_fFractionInterToStopCatchUp; // 0x0c40
    float m_fFractionInterToStopMovingTarget; // 0x0c44
    float m_fFractionInterToStopCatchUpTarget; // 0x0c48
    float m_fGaitSwayBuffer; // 0x0c4c
    float m_fScriptPercentageInterToStopMoving; // 0x0c50
    float m_fScriptPercentageInterToCatchUp; // 0x0c54
    uint32 m_fScriptTimeForInterPolation; // 0x0c58
    int16 m_iFadingDirection; // 0x0c5c
    int32 m_iModeObbeCamIsInForCar; // 0x0c60
    int16 m_iModeToGoTo; // 0x0c64
    int16 m_iMusicFadingDirection; // 0x0c66
    int16 m_iTypeOfSwitch; // 0x0c68
    uint32 m_uiFadeTimeStarted; // 0x0c6c
    uint32 m_uiFadeTimeStartedMusic; // 0x0c70
    int32 m_numExtrasEntitysToIgnore; // 0x0c74
    CEntity* m_pExtrasEntitysToIgnore[2]; // 0x0c78
    float m_duckZMod; // 0x0c88
    float m_duckZMod_Aim; // 0x0c8c
    float m_vectorTrackStartTime; // 0x0c90
    float m_vectorTrackEndTime; // 0x0c94
    CVector m_vectorTrackFrom; // 0x0c98
    CVector m_vectorTrackTo; // 0x0ca4
    bool m_bVectorTrackSmoothEnds; // 0x0cb0
    CVector m_VectorTrackScript; // 0x0cb4
    bool m_bVectorTrackScript; // 0x0cc0
    float m_DegreeHandShake; // 0x0cc4
    float m_shakeStartTime; // 0x0cc8
    float m_shakeEndTime; // 0x0ccc
    bool m_bShakeScript; // 0x0cd0
    int32 m_CurShakeCam; // 0x0cd4
    float m_FOVLerpStartTime; // 0x0cd8
    float m_FOVLerpEndTime; // 0x0cdc
    float m_FOVLerpStart; // 0x0ce0
    float m_FOVLerpEnd; // 0x0ce4
    bool m_bFOVLerpSmoothEnds; // 0x0ce8
    bool m_bFOVScript; // 0x0ce9
    float m_MyFOV; // 0x0cec
    float m_vectorMoveStartTime; // 0x0cf0
    float m_vectorMoveEndTime; // 0x0cf4
    CVector m_vectorMoveFrom; // 0x0cf8
    CVector m_vectorMoveTo; // 0x0d04
    bool m_bVectorMoveSmoothEnds; // 0x0d10
    CVector m_VectorMoveScript; // 0x0d14
    bool m_bVectorMoveScript; // 0x0d20
    bool m_bPersistFOV; // 0x0d21
    bool m_bPersistCamPos; // 0x0d22
    bool m_bPersistCamLookAt; // 0x0d23
    bool m_bForceCinemaCam; // 0x0d24
    CVehicleCamTweak m_VehicleTweaks[5]; // 0x0d28
    bool m_bInitedVehicleCamTweaks; // 0x0d78
    float m_VehicleTweakLenMod; // 0x0d7c
    float m_VehicleTweakTargetZMod; // 0x0d80
    float m_VehicleTweakPitchMod; // 0x0d84
    int32 m_VehicleTweakLastModelId; // 0x0d88
    float m_TimeStartFOVLO; // 0x0d8c
    float m_TimeEndFOVLO; // 0x0d90
    float m_FOVStartFOVLO; // 0x0d94
    CVector m_StartPositionFOVLO; // 0x0d98
    float m_FOVTargetFOVLO; // 0x0da4
    bool m_bSmoothLerpFOVLO; // 0x0da8
    bool m_bInitLockOnCam; // 0x0da9

    CCamera();            // C1/C2 0x4B49E8
    ~CCamera() override;  // D1/D2 0x4B4B78, D0 0x4B4BDC

    void Init();          // 0x55BA30
    void InitialiseScriptableComponents(); // 0x4B4B34
    void InitialiseCameraForDebugMode();   // 0x4B9E5C, empty
    void Process();       // 0x4BAB78
    void CamControl();    // 0x4B4C48
    bool TryToStartNewCamMode(int32 mode); // 0x4BD64C
    bool IsItTimeForNewcam(int32 mode, int32 switchType); // 0x4B9E60
    void UpdateTargetEntity();             // 0x4BBEC0
    void ProcessScriptedCommands();        // 0x4BC360

    bool IsSphereVisible(const CVector& centre, float radius); // 0x3C0430
    bool GetCamDirectlyBehind();           // 0x49FCB8
    void SetCamDirectlyBehind(bool behind) { m_bCamDirectlyBehind = behind; } // inline in original
    float FindCamFOV();                    // 0x4B9AC4
    bool Find3rdPersonCamTargetVector(float dist, CVector pos,
                                      CVector& outPos,
                                      CVector& outTarget); // 0x4B9AD8
    float Find3rdPersonQuickAimPitch();    // 0x4B17E4
    float CalculateGroundHeight(uint32 type); // 0x4BA958
    float GetRoughDistanceToGround();      // 0x4C01DC
    int32 GetLookDirection();              // 0x4B9DC0
    bool GetLookingLRBFirstPerson();       // 0x4B9D84
    bool GetLookingForwardFirstPerson();   // 0x4B9E18
    CVector* GetGameCamPosition();         // 0x4B9D7C
    float GetPositionAlongSpline();        // 0x4B9E54
    uint8 Get_Just_Switched_Status();      // 0x4B9D50 (bool8)
    int8 ShouldPedControlsBeRelative();    // 0x4C0D08 (Int8)
    bool Using1stPersonWeaponMode();       // 0x4B811C
    bool IsTargetingActive();              // 0x4B8154
    bool IsTargetingActive(CPlayerPed* player); // 0x4BF290
    void ClearPlayerWeaponMode();          // 0x4B81DC
    void SetNewPlayerWeaponMode(int16 mode, int16 minZoom,
                                int16 maxZoom); // 0x4BF27C

    void Restore();                        // 0x4B7F40
    void RestoreWithJumpCut();             // 0x4B94B4
    void StartTransition(int16 mode);      // 0x4B8D0C
    void StartTransitionWhenNotFinishedInter(int16 mode); // 0x4B94A8
    void SetParametersForScriptInterpolation(float percentStopMoving,
                                             float percentCatchUp,
                                             uint32 time); // 0x4BF2F0
    void StoreValuesDuringInterPol(CVector& source, CVector& target,
                                   CVector& up, float& fov); // 0x4BC898
    void TakeControl(CEntity* entity, int16 mode, int16 switchType,
                     int32 unk);           // 0x4BF474
    void TakeControlNoEntity(const CVector& pos, int16 switchType,
                             int32 unk);   // 0x4BF59C
    void TakeControlAttachToEntity(CEntity* entity, CEntity* attached,
                                   CVector& offset, CVector& lookAt,
                                   float angle, int16 switchType,
                                   int32 unk); // 0x4BF5E8
    void TakeControlWithSpline(int16 switchType); // 0x4BF7C8
    void SetCamPositionForFixedMode(const CVector& source,
                                    const CVector& upOffset); // 0x4B80F0
    void SetCamCutSceneOffSet(const CVector& offset); // 0x4BF0B0
    void UpdateAimingCoors(const CVector& coors);     // 0x4BF7EC
    void SetCameraDirectlyBehindForFollowPed_CamOnAString(); // 0x4B822C
    void SetCameraDirectlyInFrontForFollowPed_CamOnAString(); // 0x4BF0C4
    void SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAString(
        CPed* ped);                        // 0x4BF104
    void SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(
        CPed* ped);                        // 0x4BF194
    void SetZoomValueFollowPedScript(int16 zoom); // 0x4BF358
    void SetZoomValueCamStringScript(int16 zoom); // 0x4BF384
    void Enable1rstPersonCamCntrlsScript();       // 0x4B9978
    void Enable1rstPersonWeaponsCamera();         // 0x4B9984
    void StartCooperativeCamMode();               // 0x4BF434
    void StopCooperativeCamMode();                // 0x4BF450
    void AllowShootingWith2PlayersInCar(bool allow); // 0x4BF468

    void SetWideScreenOn();                // 0x4BF34C
    void SetWideScreenOff();               // 0x4B80E4
    void ProcessWideScreenOn();            // 0x4BC820
    void GetScreenRect(CRect& rect);       // 0x4B97A0
    void DrawBordersForWideScreen();       // 0x4B9850
    float GetCutsceneBarHeight();          // 0x4B9948
    void SetMotionBlur(int32 red, int32 green, int32 blue,
                       int32 alpha, int32 type); // 0x4B2F40
    void SetMotionBlurAlpha(int32 alpha);  // 0x4B9940
    void RenderMotionBlur();               // 0x4BF08C

    void Fade(float duration, int16 direction); // 0x4B9990
    uint8 GetFading();                     // 0x4B2BCC (Bool8)
    int32 GetFadingDirection();            // 0x4B2BD4
    int32 GetScreenFadeStatus();           // 0x4B9D58
    void SetFadeColour(uint8 red, uint8 green, uint8 blue); // 0x4BF224
    void ProcessFade();                    // 0x4BC5C0
    void ProcessMusicFade();               // 0x4BC6C0

    void CamShake(float duration, float speed, float x, float y); // 0x4B96E0
    void AddShake(float duration, float speed, float x, float y,
                  float z);                // 0x4BF9D4
    void AddShakeSimple(float duration, int32 type, float speed); // 0x4BFA04
    void ProcessShake();                   // 0x4BC874
    void ProcessShake(float percent);      // 0x4BFDFC
    void VectorTrackLinear(CVector* from, CVector* to, float time,
                           bool smoothEnds); // 0x4BF988
    void ProcessVectorTrackLinear();       // 0x4BFA5C
    void ProcessVectorTrackLinear(float percent); // 0x4BFB64
    void VectorMoveLinear(CVector* from, CVector* to, float time,
                          bool smoothEnds); // 0x4BF93C
    void ProcessVectorMoveLinear();        // 0x4BFC2C
    void ProcessVectorMoveLinear(float percent); // 0x4BFD34
    void LerpFOV(float from, float to, float time, bool smoothEnds); // 0x4BFA2C
    void ProcessFOVLerp();                 // 0x4C00AC
    void ProcessFOVLerp(float percent);    // 0x4C0164

    void ProcessObbeCinemaCameraPed();     // 0x4BF088, empty
    void ProcessObbeCinemaCameraCar();     // 0x4B8B0C
    void ProcessObbeCinemaCameraHeli();    // 0x4B84C0
    void ProcessObbeCinemaCameraBoat();    // 0x4B8720
    void ProcessObbeCinemaCameraTrain();   // 0x4B891C
    void ProcessObbeCinemaCameraPlane();   // 0x4B8274
    void DontProcessObbeCinemaCamera();    // 0x4B8CFC
    void FinishCutscene();                 // 0x4B9A14
    void SetPercentAlongCutScene(float percent); // 0x4B9A6C
    uint32 GetCutSceneFinishTime();        // 0x4B9D08
    unsigned long long LoadPathSplines(unsigned long long file); // DWARF u_native     // 0x54DC14
    void DeleteCutSceneCamDataMemory();    // 0x54DDA0

    void SetRwCamera(RwCamera* camera);    // 0x4BF318
    void CopyCameraMatrixToRWCam(bool update); // 0x4BCA24
    void CalculateDerivedValues(bool updateInverse, bool updateView); // 0x4BC93C
    void CalculateFrustumPlanes(bool mirror); // 0x4BD420
    void CalculateMirroredMatrix(CVector pos, float angle,
                                 CMatrix* out, CMatrix* in); // 0x4BCF28
    void SetCameraUpForMirror();           // 0x4BCFD4
    void RestoreCameraAfterMirror();       // 0x4BD168
    void DealWithMirrorBeforeConstructRenderList(bool mirror,
                                                  CVector pos,
                                                  float angle,
                                                  CMatrix* matrix); // 0x4BD2E4
    void SetToSphereMap(float radius);     // 0x4BD414
    void SetNearClipScript(float nearClip); // 0x4BA948
    void UpdateSoundDistances();           // 0x4BCDC8

    // Collision / special cases (Core/Camera.cpp in original).
    void CameraGenericModeSpecialCases(CPed* ped);      // 0x4B08DC
    void CameraVehicleModeSpecialCases(CVehicle* vehicle); // 0x4B092C
    void CameraPedModeSpecialCases(CPed* ped);          // 0x4B1394
    void CameraPedAimModeSpecialCases(CPed* ped);       // 0x4B1794
    bool CameraColDetAndReact(CVector* source, CVector* target); // 0x4B09B4
    void ImproveNearClip(CVehicle* vehicle, CPed* ped,
                         CVector* source, CVector* target); // 0x4B0E78
    void HandleCameraMotionForDucking(CPed* ped, CVector* source,
                                      CVector* target, bool aim); // 0x4B1298
    void HandleCameraMotionForDuckingDuringAim(CPed* ped,
                                               CVector* source,
                                               CVector* target,
                                               bool aim); // 0x4B15A8
    void ResetDuckingSystem(CPed* ped);    // 0x4B1520
    bool ConsiderPedAsDucking(CPed* ped);  // 0x4BF8F4
    static void SetColVarsAimWeapon(int32 weapon); // 0x4B1678 (static, DWARF: no this)
    static void SetColVarsPed(int32 mode, int32 zoom); // 0x4B2BF4 (static, DWARF: no this)
    static void SetColVarsVehicle(int32 mode, int32 zoom); // 0x4B2E68 (static, DWARF: no this)
    static void SetCamCollisionVarDataSet(int32 set); // 0x4BF818 (static, DWARF: no this)
    bool ConeCastCollisionResolve(CVector* source, CVector* target,
                                  CVector* pos, float radius,
                                  float minDist, float* outDist); // 0x4B2F50
    void AvoidTheGeometry(const CVector& source,
                          const CVector& target, CVector& out,
                          float radius);   // 0x4B391C
    void SetNearClipBasedOnPedCollision(float nearClip); // 0x4BF860
    bool IsExtraEntityToIgnore(CEntity* entity); // 0x4BF8B0
    void InitCameraVehicleTweaks();        // 0x4B2C68
    void ApplyVehicleCameraTweaks(CVehicle* vehicle); // 0x4B2CF8
    bool GetArrPosForVehicleType(int32 type, int32& pos); // 0x4B2E3C

    // Inline accessors: DWARF declarations with no symbol in
    // the binary (inlined in the original). Bodies INFERENSI
    // from the declarations/field names.
    CMatrix& GetMatrix() { return m_cameraMatrix; }
    const CMatrix& GetMatrix() const { return m_cameraMatrix; }
    const CMatrix& GetInverseMatrix() const { return m_matInverse; }
    const CMatrix& GetMirrorInverseMatrix() const {
        return m_matMirrorInverse;
    }
    const CMatrix& GetViewMatrix() const { return m_viewMatrix; }
    const CMatrix& GetOldMatrix() const { return m_cameraMatrixOld; }
    const CVector& GetLeftFrustumNormal() const {
        return m_vecFrustumWorldNormals[FRUSTUM_LEFT];
    }
    const CVector& GetRightFrustumNormal() const {
        return m_vecFrustumWorldNormals[FRUSTUM_RIGHT];
    }
    const CVector& GetBottomFrustumNormal() const {
        return m_vecFrustumWorldNormals[FRUSTUM_BOTTOM];
    }
    const CVector& GetTopFrustumNormal() const {
        return m_vecFrustumWorldNormals[FRUSTUM_TOP];
    }
    const CVector* GetFrustumNormals() const {
        return m_vecFrustumNormals;
    }
    const CVector* GetFrustumWorldNormals() const {
        return m_vecFrustumWorldNormals;
    }
    const CVector* GetFrustumWorldNormals_Mirror() const {
        return m_vecFrustumWorldNormals_Mirror;
    }
    const float* GetFrustumPlaneOffsets() const {
        return m_fFrustumPlaneOffsets;
    }
    const float* GetFrustumPlaneOffsets_Mirror() const {
        return m_fFrustumPlaneOffsets_Mirror;
    }
    int32 GetBlurType() const { return m_BlurType; }
    int32 GetMotionBlur() const { return m_motionBlur; }
    float GetGaitSway() const { return m_fGaitSwayBuffer; }
    void SetGaitSway(float sway) { m_fGaitSwayBuffer = sway; }
    float GetAverageCameraSpeed() const { return m_CameraAverageSpeed; }
    void ResetCamShakeForce() { m_fCamShakeForce = 0.0f; }
    void SetIgnoreFadingForMusic(bool ignore) {
        m_bIgnoreFadingStuffForMusic = ignore;
    }
    bool IsCamTrackScriptRunning() const { return m_bVectorTrackScript; }
    bool IsCamShakeScriptRunning() const { return m_bShakeScript; }
    bool IsFOVScriptRunning() const { return m_bFOVScript; }
    bool IsCamMoveScriptRunning() const { return m_bVectorMoveScript; }
    void PersistLookAt(bool persist) { m_bPersistCamLookAt = persist; }
    void PersistPosition(bool persist) { m_bPersistCamPos = persist; }
    void PersistFOV(bool persist) { m_bPersistFOV = persist; }
    void ForceCinemaCam(bool force) { m_bForceCinemaCam = force; }
    operator RwCamera*() { return m_pRwCamera; }
};
VALIDATE_SIZE(CCamera::CVehicleCamTweak, 0x10);
VALIDATE_SIZE(CCamera, 0xDB0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CCamera, m_bAboveGroundTrainNodesLoaded, 0x20);
VALIDATE_OFFSET(CCamera, m_bJust_Switched, 0x30);
VALIDATE_OFFSET(CCamera, ActiveCam, 0x5F);
VALIDATE_OFFSET(CCamera, m_uiCamShakeStart, 0x60);
VALIDATE_OFFSET(CCamera, m_nCarZoom, 0xB8);
VALIDATE_OFFSET(CCamera, LODDistMultiplier, 0xF4);
VALIDATE_OFFSET(CCamera, Cams, 0x178);
VALIDATE_OFFSET(CCamera, pToGarageWeAreIn, 0x7F0);
VALIDATE_OFFSET(CCamera, m_PlayerMode, 0x800);
VALIDATE_OFFSET(CCamera, PlayerWeaponMode, 0x80C);
VALIDATE_OFFSET(CCamera, m_pRwCamera, 0x930);
VALIDATE_OFFSET(CCamera, pTargetEntity, 0x938);
VALIDATE_OFFSET(CCamera, m_arrPathArray, 0x948);
VALIDATE_OFFSET(CCamera, m_cameraMatrix, 0x970);
VALIDATE_OFFSET(CCamera, m_viewMatrix, 0xA10);
VALIDATE_OFFSET(CCamera, m_matInverse, 0xA60);
VALIDATE_OFFSET(CCamera, m_vecFrustumNormals, 0xB50);
VALIDATE_OFFSET(CCamera, m_fFrustumPlaneOffsets, 0xBE0);
VALIDATE_OFFSET(CCamera, m_iFadingDirection, 0xC5C);
VALIDATE_OFFSET(CCamera, m_pExtrasEntitysToIgnore, 0xC78);
VALIDATE_OFFSET(CCamera, m_VehicleTweaks, 0xD28);
VALIDATE_OFFSET(CCamera, m_bInitLockOnCam, 0xDA9);
#pragma GCC diagnostic pop

extern CCamera TheCamera; // 0xBBA8D0
