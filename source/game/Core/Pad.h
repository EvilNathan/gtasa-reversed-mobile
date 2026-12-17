#pragma once

#include "../../core/Types.h"
#include "Range.h"  // CVector2D
#include "Vector.h" // CVector

// CPad / CControllerState — Core/Pad.cpp in the original (DWARF
// Pad.h:218 CPad byte_size 0x158, Pad.h CControllerState 0x30).
// All 106 CPad + 2 CControllerState ledger symbols reimplemented in
// Pad.cpp from the arm64 disassembly at 0x4DA88C..0x4E044C.
// Status: reversed, NOT yet verified on device.
//
// No vtable (first member at offset 0, TERAMATI DWARF). Classes that
// are not reversed yet (CPed/CVehicle/CAutomobile) are only forward
// declared; Pad.cpp reaches them through asm-labelled declarations
// carrying the original mangled names + raw offsets, so including
// this header next to e.g. Physical.h does not collide.

class CPed;
class CVehicle;
class CAutomobile;

class CControllerState {
public:
    int16 LeftStickX;       // 0x00
    int16 LeftStickY;       // 0x02
    int16 RightStickX;      // 0x04
    int16 RightStickY;      // 0x06
    int16 LeftShoulder1;    // 0x08
    int16 LeftShoulder2;    // 0x0A
    int16 RightShoulder1;   // 0x0C
    int16 RightShoulder2;   // 0x0E
    int16 DPadUp;           // 0x10
    int16 DPadDown;         // 0x12
    int16 DPadLeft;         // 0x14
    int16 DPadRight;        // 0x16
    int16 Start;            // 0x18
    int16 Select;           // 0x1A
    int16 ButtonSquare;     // 0x1C
    int16 ButtonTriangle;   // 0x1E
    int16 ButtonCross;      // 0x20
    int16 ButtonCircle;     // 0x22
    int16 ShockButtonL;     // 0x24
    int16 ShockButtonR;     // 0x26
    int16 m_bChatIndicated; // 0x28
    int16 m_bPedWalk;       // 0x2A
    int16 m_bVehicleMouseLook; // 0x2C
    int16 m_bRadioTrackSkip;   // 0x2E

    void Clear();          // 0x4DAB10
    bool CheckForInput();  // 0x4DAB20 (ignores the four m_b* fields)
};

VALIDATE_SIZE(CControllerState, 0x30);
VALIDATE_OFFSET(CControllerState, LeftStickX, 0x00);
VALIDATE_OFFSET(CControllerState, DPadUp, 0x10);
VALIDATE_OFFSET(CControllerState, ButtonCross, 0x20);
VALIDATE_OFFSET(CControllerState, m_bRadioTrackSkip, 0x2E);

// Layout only (DWARF Pad.h); its Clear() at 0x4DABD0 belongs to a
// different ledger class and is not reimplemented here.
class CKeyboardState {
public:
    int16 kFunc[12];   // 0x000
    int16 kAscii[256]; // 0x018
    int16 kESC, kINS, kDEL, kHOME, kEND, kPGUP, kPGDN;       // 0x218..
    int16 kUP, kDOWN, kLEFT, kRIGHT;                         // 0x226..
    int16 kSCROLL_LOCK, kPAUSE_BREAK;                        // 0x22E..
    int16 kNUMPAD_NUMLOCK, kNUMPAD_DIVIDE, kNUMPAD_TIMES;    // 0x232..
    int16 kNUMPAD_MINUS, kNUMPAD_PLUS, kNUMPAD_ENTER;        // 0x238..
    int16 kNUMPAD_DOT, kNUMPAD_ONE, kNUMPAD_TWO;             // 0x23E..
    int16 kNUMPAD_THREE, kNUMPAD_FOUR, kNUMPAD_FIVE;         // 0x244..
    int16 kNUMPAD_SIX, kNUMPAD_SEVEN, kNUMPAD_EIGHT;         // 0x24A..
    int16 kNUMPAD_NINE, kNUMPAD_ZERO;                        // 0x250..
    int16 kBACKSP, kTAB, kCAPSLK, kENTER;                    // 0x254..
    int16 kLSHIFT, kRSHIFT, k98_SHIFT, kLCTRL, kRCTRL;       // 0x25C..
    int16 kLALT, kRALT, kLEFT_WINDOW_KEY, kRIGHT_WINDOW_KEY; // 0x266..
    int16 kWINDOW_RIGHT_CLICK_KEY;                           // 0x26E
};

VALIDATE_SIZE(CKeyboardState, 0x270);
VALIDATE_OFFSET(CKeyboardState, kAscii, 0x018);
VALIDATE_OFFSET(CKeyboardState, kESC, 0x218);
VALIDATE_OFFSET(CKeyboardState, kWINDOW_RIGHT_CLICK_KEY, 0x26E);

// Layout only (DWARF Pad.h, byte_size 0x14); ctor/Clear/
// CheckForInput at 0x4DAC7C/0x4DAC2C/0x4DAC94 are a different
// ledger class. Note Clear() in the original only zeroes the first
// 7 bytes, not m_fWheelMoved/m_AmountMoved (TERAMATI 0x4DAC2C).
class CMouseControllerState {
public:
    uint8 m_bLeftButton;     // 0x00
    uint8 m_bRightButton;    // 0x01
    uint8 m_bMiddleButton;   // 0x02
    uint8 m_bWheelMovedUp;   // 0x03
    uint8 m_bWheelMovedDown; // 0x04
    uint8 m_bMsFirstXButton; // 0x05
    uint8 m_bMsSecondXButton;// 0x06
    // 0x07 padding
    float m_fWheelMoved;     // 0x08
    CVector2D m_AmountMoved; // 0x0C (RwV2d in the original)
};

VALIDATE_SIZE(CMouseControllerState, 0x14);
VALIDATE_OFFSET(CMouseControllerState, m_fWheelMoved, 0x08);
VALIDATE_OFFSET(CMouseControllerState, m_AmountMoved, 0x0C);

class CPad {
public:
    // Statics; addresses are libGTASA+offset in the locked build.
    static float m_fLastCarCheatScroll;     // 0x9809AC
    static float m_fLastMissionSkipScroll;  // 0x9809B0
    static float m_fLastCheatScroll;        // 0x9809B4
    // Declared in DWARF but no storage in the locked build (unused,
    // optimised out); declared only, not defined in Pad.cpp.
    static CKeyboardState NewKeyState;
    static CKeyboardState OldKeyState;
    static CKeyboardState TempKeyState;
    static CMouseControllerState PCTempMouseControllerState; // 0xBC29A4
    static CMouseControllerState NewMouseControllerState;    // 0xBC29B8
    static CMouseControllerState OldMouseControllerState;    // 0xBC29CC
    static CVector2D vecMouseDelta; // 0xBC2994
    static CVector2D vecLastMouse;  // 0xBC299C
    static uint8 m_bMapPadOneToPadTwo;    // 0xBC2990 (bool8)
    static uint8 m_bDebugCamPCOn;         // 0xBC2991 (bool8)
    static uint8 bSniperAimWithRightStick;// 0x88631A (bool8, .data)
    static uint8 bSniperAllowMovement;    // 0xBC2992 (bool8)

    CControllerState NewState;          // 0x000
    CControllerState OldState;          // 0x030
    int32 currentPadId;                 // 0x060
    int16 SteeringLeftRightBuffer[10];  // 0x064
    int32 DrunkDrivingBufferUsed;       // 0x078
    CControllerState PCTempKeyState;    // 0x07C
    CControllerState PCTempJoyState;    // 0x0AC
    CControllerState PCTempMouseState;  // 0x0DC
    uint8 Phase;                        // 0x10C
    // 0x10D padding
    int16 ShakeDur;                     // 0x10E
    uint16 DisablePlayerControls;       // 0x110
    uint8 ShakeFreq;                    // 0x112
    uint8 JustOutOfFrontEnd;            // 0x113
    float fCruisingSpeed;               // 0x114
    uint8 bRhythm;                      // 0x118
    uint8 bWheelie;                     // 0x119
    uint8 bStoppie;                     // 0x11A
    uint8 bApplyGas;                    // 0x11B
    uint8 bApplyBrake;                  // 0x11C
    uint8 bLaneCorrection;              // 0x11D
    uint8 bUsingDebugCamera;            // 0x11E
    uint8 bUsingDebugPlayerFreeze;      // 0x11F
    uint8 bHasCheated;                  // 0x120
    uint8 bDisableForbiddenTerr;        // 0x121
    uint8 bStopRhythmSprites;           // 0x122
    uint8 bDoorsLocked;                 // 0x123
    uint8 bRegainControl;               // 0x124
    // 0x125..0x127 padding
    float fBikeStickY;                  // 0x128
    uint8 bApplyBrakes;                 // 0x12C
    uint8 bDisablePlayerEnterCar;       // 0x12D
    uint8 bDisablePlayerDuck;           // 0x12E
    uint8 bDisablePlayerFireWeapon;     // 0x12F
    uint8 bDisablePlayerFireWeaponWithL1; // 0x130
    uint8 bDisablePlayerCycleWeapon;    // 0x131
    uint8 bDisablePlayerJump;           // 0x132
    uint8 bDisablePlayerDisplayVitalStats; // 0x133
    uint32 LastTimeTouched;             // 0x134
    int32 AverageWeapon;                // 0x138
    int32 AverageEntries;               // 0x13C
    uint32 NoShakeBeforeThis;           // 0x140
    uint8 NoShakeFreq;                  // 0x144
    uint8 bHasJetPack;                  // 0x145
    uint8 bRocketLocked;                // 0x146
    uint8 bTrainPassenger;              // 0x147
    uint8 bSavedForTrain;               // 0x148
    uint8 bSetSteeringMode;             // 0x149
    uint8 bSetTouchLayout;              // 0x14A
    // 0x14B padding
    float m_fAccelX;                    // 0x14C
    float m_fAccelY;                    // 0x150
    float m_fAccelZ;                    // 0x154

    static void Initialise();                    // 0x4DA88C
    void Clear(bool clearDisableFlags, bool clearPhase); // 0x4DA9F0
    void ClearKeyBoardHistory();                 // 0x4DAC28 (empty)
    void ClearMouseHistory();                    // 0x4DAC3C
    void UpdateMouse();                          // 0x4DAD60
    CControllerState ReconcileTwoControllersInput(
        const CControllerState& a, const CControllerState& b); // 0x4DAEB0
    void SetDrunkInputDelay(int32 delay);        // 0x4DB338
    void StartShake(int16 duration, uint8 freq, uint32 delay); // 0x4DB340
    void StartShake_Distance(int16 duration, uint8 freq,
                             float x, float y, float z);       // 0x4DB3C8
    static void UpdatePads();                    // 0x4DB464
    static CPad* GetPad(int32 pad);              // 0x4DB628
    void Update(int16 padId);                    // 0x4DB63C
    void ProcessPCSpecificStuff();               // 0x4DBFB0 (empty)
    void ProcessWheelie(float speed);            // 0x4DBFB4
    void ProcessStoppie();                       // 0x4DC138
    void CheckPointSave();                       // 0x4DC21C
    int16 GetCarGunFired(bool a, bool b);        // 0x4DC234
    static void FixPadsAfterSave();              // 0x4DC3B8 (= UpdatePads)
    static void StopPadsShaking();               // 0x4DC3BC (empty)
    void StopShaking(int16 pad);                 // 0x4DC3C0 (empty)
    bool IsFlyingRCVehicle();                    // 0x4DC3C4
    int32 GetSteeringMode();                     // 0x4DC3F4
    int16 GetSteeringLeftRight();                // 0x4DC4F0
    int16 GetSteeringUpDown();                   // 0x4DC70C
    int16 GetCarGunUpDown(bool a, CAutomobile* automobile,
                          float f, bool b);      // 0x4DC824
    int16 GetCarGunLeftRight(bool a, bool b);    // 0x4DCAE0
    void GetLeftAnalogue(CVector2D* out);        // 0x4DCC08
    void GetRightAnalogue(CVector2D* out);       // 0x4DCC8C
    int16 GetPedWalkLeftRight();                 // 0x4DCD40
    int16 GetPedWalkUpDown();                    // 0x4DCDD4
    bool GetLookLeft(bool a);                    // 0x4DCE68
    bool GetLookRight(bool a);                   // 0x4DCF74
    bool GetTurretLeft();                        // 0x4DD080
    bool GetTurretRight();                       // 0x4DD0A0
    bool GetJetpackHover();                      // 0x4DD0C0
    bool GetLookBehindForCar();                  // 0x4DD184
    bool GetLookBehindForPed();                  // 0x4DD1CC
    bool GetHorn(bool a);                        // 0x4DD29C
    bool HornJustDown();                         // 0x4DD354
    bool GetHydraulicJump();                     // 0x4DD40C
    int16 GetNitroFired();                       // 0x4DD42C
    int16 CarGunJustDown();                      // 0x4DD470
    bool FlareJustDown();                        // 0x4DD4A4
    int16 CraneReleaseJustDown();                // 0x4DD4C0
    bool UseBomb();                              // 0x4DD4F4
    bool UseRocket();                            // 0x4DD514
    int16 GetHandBrake();                        // 0x4DD534
    int16 GetBrake();                            // 0x4DD740
    bool GetExitVehicle();                       // 0x4DD7E8
    bool ExitVehicleJustDown(bool a, CVehicle* vehicle, bool b,
                             const CVector& pos); // 0x4DD844
    bool DropItemJustDown();                     // 0x4DD944
    int32 GetWeapon(CPed* ped, bool a);          // 0x4DD9D0
    static int32 WeaponUsesAttackButton(CPed* ped); // 0x4DDCFC
    static bool WeaponUsesTargetingButton();     // 0x4DDD54
    bool WeaponJustDown(CPed* ped, bool a, bool b); // 0x4DDDAC
    int8 GetMeleeAttack();                       // 0x4DDF50
    int8 MeleeAttackJustDown();                  // 0x4DDF84
    bool CycleWeaponLeftJustDown();              // 0x4DE1E0
    bool CycleWeaponRightJustDown();             // 0x4DE274
    bool GetBlock();                             // 0x4DE308
    int16 GetAccelerate();                       // 0x4DE358
    bool GetAccelerateJustDown();                // 0x4DE43C
    bool CycleCameraModeDownJustDown();          // 0x4DE498
    bool NextStationJustUp();                    // 0x4DE4A8
    bool LastStationJustUp();                    // 0x4DE4C4
    static bool WillBulletHitSomething(CPed* ped); // 0x4DE4E0
    int32 GetEnterTargeting();                   // 0x4DE59C
    bool GetTarget(bool a);                      // 0x4DE804
    bool GetExitTargeting();                     // 0x4DE8A8
    bool ShiftTargetLeftJustDown();              // 0x4DEAD8
    bool ShiftTargetRightJustDown();             // 0x4DEB74
    bool GetDuck();                              // 0x4DEC10
    bool DuckJustDown(CPed* ped);                // 0x4DECB4
    bool GetAutoClimb();                         // 0x4DED68
    bool GetAbortClimb();                        // 0x4DEE2C
    bool GetBunnyHop();                          // 0x4DEE84
    bool GetBunnyHopDown();                      // 0x4DEEF0
    bool GetJump();                              // 0x4DEF14
    bool JumpJustDown();                         // 0x4DEF84
    bool DiveJustDown();                         // 0x4DF00C
    bool SwimJumpJustDown();                     // 0x4DF07C
    bool GetSprint(int32 mode);                  // 0x4DF100
    bool SprintJustDown();                       // 0x4DF1DC
    int16 GetDisplayScreenRecord();              // 0x4DF2A8
    int16 GetDisplayVitalStats(CPed* ped);       // 0x4DF310
    bool CollectPickupJustDown();                // 0x4DF3A8
    bool GetForceCameraBehindPlayer();           // 0x4DF408
    bool SniperZoomIn();                         // 0x4DF55C
    bool SniperZoomOut();                        // 0x4DF668
    int16 CinemaCamera();                        // 0x4DF770
    int16 LookAroundLeftRight();                 // 0x4DF79C
    int16 LookAroundUpDown();                    // 0x4DF8C8
    float AimWeaponLeftRight(CPed* ped, bool* flag); // 0x4DF9A0
    CVector2D GetFreeAimAssistance(CPed* ped);   // 0x4DFB9C
    int16 AimWeaponUpDown(CPed* ped, bool* flag);    // 0x4DFD78
    void DebugFreeAim();                         // 0x4DFF9C (empty)
    bool ConversationYesJustDown();              // 0x4DFFA0
    bool ConversationNoJustDown();               // 0x4E000C
    bool GetGroupControlForward(bool a, bool b); // 0x4E0078
    bool GetGroupControlBack(bool a, bool b);    // 0x4E0110
    bool GroupControlForwardJustDown(bool a);    // 0x4E0174
    bool GroupControlBackJustDown(bool a);       // 0x4E01CC
    static char* EditString(char* str, int32 size); // 0x4E0238 (returns null)
    static int32* EditCodesForControls(int32* codes, int32 size); // 0x4E0240
    static bool UpdatePadsTillStable();          // 0x4E0384 (returns true)
    bool GetEscapeJustDown();                    // 0x4E038C
};

VALIDATE_SIZE(CPad, 0x158);
VALIDATE_OFFSET(CPad, NewState, 0x000);
VALIDATE_OFFSET(CPad, OldState, 0x030);
VALIDATE_OFFSET(CPad, currentPadId, 0x060);
VALIDATE_OFFSET(CPad, SteeringLeftRightBuffer, 0x064);
VALIDATE_OFFSET(CPad, PCTempKeyState, 0x07C);
VALIDATE_OFFSET(CPad, PCTempMouseState, 0x0DC);
VALIDATE_OFFSET(CPad, Phase, 0x10C);
VALIDATE_OFFSET(CPad, ShakeDur, 0x10E);
VALIDATE_OFFSET(CPad, DisablePlayerControls, 0x110);
VALIDATE_OFFSET(CPad, fCruisingSpeed, 0x114);
VALIDATE_OFFSET(CPad, bRhythm, 0x118);
VALIDATE_OFFSET(CPad, fBikeStickY, 0x128);
VALIDATE_OFFSET(CPad, LastTimeTouched, 0x134);
VALIDATE_OFFSET(CPad, NoShakeBeforeThis, 0x140);
VALIDATE_OFFSET(CPad, bHasJetPack, 0x145);
VALIDATE_OFFSET(CPad, m_fAccelX, 0x14C);
VALIDATE_OFFSET(CPad, m_fAccelZ, 0x154);

// The two pads, libGTASA+0xBC29E0 (size 0x2B0 = 2 * sizeof(CPad)).
extern CPad Pads[2];
