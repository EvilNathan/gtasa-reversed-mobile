#include "Pad.h"
#include "Timer.h"
#include <cmath>
#include <cstring>
#include <initializer_list>

// CPad / CControllerState, reversed from libGTASA.so arm64
// 0x4DA88C..0x4E044C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device.
//
// Everything not reversed yet is declared below with its original
// mangled name via asm label (address in the comment) and reached
// through raw offsets, so no layout is invented for other classes.
// Field offsets into CPed/CVehicle/TheCamera/settings/widgets are
// TERAMATI from this file's disassembly; what they mean in the
// owning class is INFERENSI until that class is reversed.

namespace {

// ---- raw access helpers -------------------------------------------------
template <typename T> T& at(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T> T at(const void* p, int off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(p) + off);
}

} // namespace
namespace padext { // external symbols, original mangled names
// ---- touch / HID (not reversed) ----------------------------------------
bool IsTouched(int id, CVector2D* v, int a)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di"); // 0x36FC60
bool IsReleased(int id, CVector2D* v, int a)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di"); // 0x36FD1C
bool IsHeldDown(int id, int a)
    asm("_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi"); // 0x36FE..
bool IsDoubleTapped(int id, bool b, int a)
    asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi"); // 0x371120
bool IsSwipedLeft(int id, int a)
    asm("_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi");
bool IsSwipedRight(int id, int a)
    asm("_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi");
void ClearTapHistory(int id)
    asm("_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE");
int GetNumTouches() asm("_ZN15CTouchInterface13GetNumTouchesEv");
bool AnyWidgetsUsingAltBack()
    asm("_ZN15CTouchInterface22AnyWidgetsUsingAltBackEv"); // 0x371B84
extern void* g_widgets[] asm("_ZN15CTouchInterface10m_pWidgetsE"); // 0x8D2010
bool WidgetGetEnabled(void* w) asm("_ZN7CWidget10GetEnabledEv"); // 0x3725C8
void HelpConditionSatisfied(unsigned id)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj"); // 0x377E4C
bool PlayerInfoPassesDisplayConditions()
    asm("_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv");
void EnterCarSetType(void* w, int type, int flags, bool b,
                     const CVector& pos, int model)
    asm("_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori");

int HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv"); // 0x3472C8
bool HIDIsPressed(int mapping, float* v)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf"); // 0x34684C
bool HIDIsReleased(int mapping) asm("_ZN4CHID10IsReleasedE10HIDMapping"); // 0x3468A0
bool HIDImplements(int mapping) asm("_ZN4CHID10ImplementsE10HIDMapping");
bool HIDMappingIsAnalog(int mapping) asm("_ZN4CHID15MappingIsAnalogE10HIDMapping");
bool HIDIsPressedPositive(int mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
bool HIDIsPressedNegative(int mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
bool HIDUse360ClassicVitalStatsHack()
    asm("_ZN4CHID27Use360ClassicVitalStatsHackEv");
extern void* g_hidInstances[] asm("_ZN4CHID11m_pInstanceE");
extern int g_hidCurrentInstance asm("_ZN4CHID20currentInstanceIndexE");
int JoystickGetButtonID(void* joy, int button)
    asm("_ZN12CHIDJoystick11GetButtonIDE10HIDMapping"); // 0x347A30

// ---- settings / menu / globals -----------------------------------------
extern char g_settings[] asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
bool IsLockOnMode() asm("_ZN14MobileSettings12IsLockOnModeEv");
bool IsFreeAimMode() asm("_ZN14MobileSettings13IsFreeAimModeEv");
void MenuSaveSettings() asm("_Z17Menu_SaveSettingsv");
extern char g_mobileMenu[] asm("gMobileMenu");       // 0x8BE780
extern char g_rsGlobal[] asm("RsGlobal");            // width +8, height +0xC
extern char g_theCamera[] asm("TheCamera");          // 0xBBA8D0
extern char g_players[] asm("_ZN6CWorld7PlayersE");  // 0xBDC738, remote veh +0xE0
extern uint8 g_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE"); // 0xBA8925
extern uint8 g_drawingVitalStats asm("_ZN4CHud18bDrawingVitalStatsE"); // 0xC20D8E
extern uint8 g_playerControlsCrane asm("_ZN6CRopes19PlayerControlsCraneE");
extern void* g_activeScripts asm("_ZN11CTheScripts14pActiveScriptsE");
extern int g_allowMissionReplay asm("AllowMissionReplay");
extern char g_controlsManager[] asm("ControlsManager");
extern char g_handlingManager[] asm("mod_HandlingManager");
void ControlsClearSimButtonPressCheckers(void* cm)
    asm("_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv");
void ControlsAffectPadFromKeyBoard(void* cm)
    asm("_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv");
void ControlsAffectPadFromMouse(void* cm)
    asm("_ZN24CControllerConfigManager18AffectPadFromMouseEv");

// ---- camera -------------------------------------------------------------
bool CameraUsing1stPersonWeaponMode(void* cam)
    asm("_ZN7CCamera24Using1stPersonWeaponModeEv"); // 0x4B811C
bool CameraIsTargetingActive(void* cam)
    asm("_ZN7CCamera17IsTargetingActiveEv"); // 0x4B8154
bool CamUsing3rdPersonMouseCam(void* cam)
    asm("_ZN4CCam22Using3rdPersonMouseCamEv");
void CameraSetNewPlayerWeaponMode(void* cam, short mode, short a, short b)
    asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss"); // 0x4BF27C
void CameraFind3rdPersonCamTargetVector(void* cam, float range,
                                        CVector from,
                                        CVector& out1, CVector& out2)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");

// ---- ped / vehicle ------------------------------------------------------
CPed* FindPlayerPed(int id) asm("_Z13FindPlayerPedi");          // 0x4EFAE0
CVehicle* FindPlayerVehicle(int id, bool b)
    asm("_Z17FindPlayerVehicleib");                             // 0x4EFDEC
bool VehicleIsDriver(const CVehicle* v, const CPed* p)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool VehicleIsPassenger(const CVehicle* v, const CPed* p)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");                  // 0x6A8740
CVector PhysicalGetSpeed(void* phys, CVector point)
    asm("_ZN9CPhysical8GetSpeedE7CVector");                     // 0x4E1038
void* PedIntelligenceGetTaskJetPack(const void* intel)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* PedIntelligenceGetTaskSwim(const void* intel)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
bool PedIntelligenceGetUsingParachute(const void* intel)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
void* TaskManagerFindActiveTaskByType(const void* tm, int type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
int PedGetWeaponSkill(CPed* ped) asm("_ZN4CPed14GetWeaponSkillEv"); // 0x597464
void PedGetTransformedBonePosition(CPed* ped, CVector& out, unsigned bone,
                                   bool b)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb"); // 0x598670
void PedSetWeaponLockOnTarget(CPed* ped, void* target)
    asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
void PedGetHeadAndFootPositions(CPed* ped, CVector& head, CVector& foot, bool b)
    asm("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b");
void PlayerPedSetWantedLevel(CPed* ped, int level)
    asm("_ZN10CPlayerPed14SetWantedLevelEi");
void PlayerPedClearWeaponTarget(CPed* ped)
    asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void* WeaponInfoGetWeaponInfo(int type, signed char skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"); // 0x709BA8
bool WorldProcessLineOfSight(const CVector& a, const CVector& b,
                             void* colPoint, void** entity, bool c, bool d,
                             bool e, bool f, bool g, bool h, bool i, bool j)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
bool SpriteCalcScreenCoors(const CVector& pos, CVector* out, float* a,
                           float* b, bool c, bool d)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb"); // 0x6E9DF8

// ---- misc game ----------------------------------------------------------
void SaveGameForPause(int type, char* name)
    asm("_Z16SaveGameForPause10eSaveTypesPc"); // 0x70A61C
void StreamingRequestModel(int model, int flags)
    asm("_ZN10CStreaming12RequestModelEii");
void StreamingLoadAllRequestedModels(bool b)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void* CarCtrlCreateCarForScript(int model, CVector pos, unsigned char a)
    asm("_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh"); // 0x3AFA70
void MatrixSetRotateZOnly(void* mat, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
bool GangWarsGangWarGoingOn() asm("_ZN9CGangWars14GangWarGoingOnEv");
void WantedSetMaximumWantedLevel(int level)
    asm("_ZN7CWanted21SetMaximumWantedLevelEi");
const unsigned short* TextGet(void* text, const char* key)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C, returns GxtChar*
extern char g_theText[] asm("TheText");
void HudSetHelpMessage(const char* key, const unsigned short* text, bool a,
                       bool b, bool c, unsigned d)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj"); // 0x51C3E0
void MessagesAddToPreviousBriefArray(const char* key,
                                     const unsigned short* text, int a,
                                     int b, int c, int d, int e, int f,
                                     const unsigned short* g)
    asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_"); // 0x66B4E4

// ---- platform -----------------------------------------------------------
int PointerGetButton(int a, int b) asm("_Z20LIB_PointerGetButtonii");
void PointerGetCoordinates(int a, int* x, int* y, float* b)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf"); // 0x326FEC
void PointerLock(bool lock) asm("_Z14OS_PointerLockb");
void GamepadAccelerometer(float* x, float* y, float* z)
    asm("_Z23OS_GamepadAccelerometerPfS_S_");
double TimeAccurate() asm("_Z15OS_TimeAccuratev");
int KeyboardPressed(int key) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey"); // 0x327114
int KeyboardState(int key) asm("_Z17LIB_KeyboardState13OSKeyboardKey");     // 0x327104
int RsKeyToOSWKey(int key) asm("_Z13RsKeyToOSWKey10RsKeyCodes");            // 0x70B7B0
void CapturePad(unsigned pad) asm("_Z10CapturePadj"); // 0x70B2CC

} // namespace padext
using namespace padext;
namespace {

int& setting(int off) { return at<int>(g_settings, off); }

// ---- shared field access (offsets TERAMATI in this file) ----------------
int vehType(const void* v) { return at<int>(v, 0x738); }
int vehModel(const void* v) { return at<int16>(v, 0x32); }
void* remoteVehicle() { return at<void*>(g_players, 0xE0); }
int weaponType(const CPed* ped) { // current weapon slot type
    return at<int>(ped, at<int>(ped, 0x718) * 0x1C + 0x730);
}
int weaponAmmo(const CPed* ped) {
    return at<int>(ped, at<int>(ped, 0x718) * 0x1C + 0x73C);
}
void* pedIntelligence(const CPed* ped) { return at<void*>(ped, 0x538); }

// Weapon category: 1 = attack-button weapons, 2 = release weapons.
// Bit lists TERAMATI from the masks 0x6A000070000 / 0x310000000000.
int weaponAttackCategory(const CPed* ped) {
    if (!ped)
        return 0;
    int t = weaponType(ped);
    if (t <= 0x2D && ((0x6A000070000ULL >> t) & 1))
        return 1;
    if (t >= 0 && t < 64 && ((0x310000000000ULL >> t) & 1))
        return 2;
    return 0;
}
// Targeting-button weapons, mask 0x381E00000000.
bool weaponUsesTargeting(int t) {
    return t >= 0 && t < 64 && ((0x381E00000000ULL >> t) & 1);
}

// PlayerIsEnteringCar, inlined at every call site in the original.
bool playerIsEnteringCar() {
    CPed* ped = FindPlayerPed(-1);
    if (!ped)
        return false;
    void* tasks = at<void*>(pedIntelligence(ped), 8);
    return TaskManagerFindActiveTaskByType(tasks, 0x2BD) ||
           TaskManagerFindActiveTaskByType(tasks, 0x2BC);
}

// DisableHorn, inlined in GetHorn/HornJustDown.
bool disableHorn() {
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (!veh)
        return false;
    CPed* ped = FindPlayerPed(-1);
    void* pedVeh = ped ? at<void*>(ped, 0x708) : nullptr;
    if (pedVeh) {
        int t = vehType(pedVeh);
        if (t == 3 || t == 4 || t == 6 || t == 5)
            return true;
    }
    if (remoteVehicle())
        return true;
    return !VehicleIsDriver(veh, ped);
}

// Forward speed along the vehicle matrix 'at' axis, shared by
// Update/GetHandBrake. Dead zone |v| < 0.42 in double (TERAMATI).
float forwardSpeed(CVehicle* veh) {
    CVector speed = PhysicalGetSpeed(veh, CVector(0, 0, 0));
    const char* mat = at<const char*>(veh, 0x18);
    float dot = at<float>(mat, 0x10) * speed.y +
                at<float>(mat, 0x14) * speed.x +
                at<float>(mat, 0x18) * speed.z;
    float v = dot / 0.00555556f;
    if (std::fabs(static_cast<double>(v)) < 0.42)
        v = 0;
    return v;
}

bool paused() { return CTimer::m_UserPause || CTimer::m_CodePause; }

// Pinch-zoom, inlined in SniperZoomIn/Out. Function-local statics
// at 0xBC2CE4 (flag) / 0xBC2CE8 (last distance) in the original.
bool pinchZooming(bool zoomIn) {
    static uint8 pinchFlag = 0;
    static float pinchLastDist = 0;
    void* w = g_widgets[175];
    if (!w)
        return false;
    if (GetNumTouches() <= 1) {
        pinchFlag = 0;
        return true; // quirk: one finger counts as pinching
    }
    using Fn = float (*)(void*);
    float dist = reinterpret_cast<Fn>(at<void**>(w, 0)[6])(w);
    float prev = dist;
    if (pinchFlag == 1)
        prev = pinchLastDist;
    else {
        pinchFlag = 1;
        pinchLastDist = dist;
    }
    float delta = prev - dist;
    float thresh = static_cast<float>(at<int>(g_rsGlobal, 8)) * 0.005f;
    if (zoomIn ? delta < -thresh : delta > thresh) {
        pinchLastDist = dist;
        return true;
    }
    return false;
}

float targetingTime = 0; // 0xBC2CE0, shared GetEnter/ExitTargeting

void clearMouseState(CMouseControllerState& m) {
    // CMouseControllerState::Clear only zeroes 7 bytes (TERAMATI).
    std::memset(static_cast<void*>(&m), 0, 7);
}
void clearMouseStates() {
    clearMouseState(CPad::PCTempMouseControllerState);
    clearMouseState(CPad::NewMouseControllerState);
    clearMouseState(CPad::OldMouseControllerState);
}

} // namespace

// ---- statics --------------------------------------------------------------
float CPad::m_fLastCarCheatScroll;
float CPad::m_fLastMissionSkipScroll;
float CPad::m_fLastCheatScroll;
CMouseControllerState CPad::PCTempMouseControllerState;
CMouseControllerState CPad::NewMouseControllerState;
CMouseControllerState CPad::OldMouseControllerState;
CVector2D CPad::vecMouseDelta;
CVector2D CPad::vecLastMouse;
uint8 CPad::m_bMapPadOneToPadTwo;
uint8 CPad::m_bDebugCamPCOn;
uint8 CPad::bSniperAimWithRightStick;
uint8 CPad::bSniperAllowMovement;
CPad Pads[2];

// ---- CControllerState -----------------------------------------------------
void CControllerState::Clear() { std::memset(this, 0, sizeof(*this)); }

bool CControllerState::CheckForInput() {
    // Only 0x00..0x26; the four m_b* fields are ignored (TERAMATI).
    const int16* f = &LeftStickX;
    for (int i = 0; i < 20; i++)
        if (f[i])
            return true;
    return false;
}

// ---- CPad -----------------------------------------------------------------
void CPad::Initialise() {
    // Field-wise, not memset: bHasCheated, bDisableForbiddenTerr,
    // bDoorsLocked, bRegainControl, bHasJetPack, bRocketLocked,
    // bTrainPassenger and bSavedForTrain survive (TERAMATI quirk).
    for (int i = 0; i < 2; i++) {
        CPad& p = Pads[i];
        p.NewState.Clear();
        p.OldState.Clear();
        p.currentPadId = i;
        std::memset(p.SteeringLeftRightBuffer, 0,
                    sizeof(p.SteeringLeftRightBuffer));
        p.DrunkDrivingBufferUsed = 0;
        p.PCTempKeyState.Clear();
        p.PCTempJoyState.Clear();
        p.PCTempMouseState.Clear();
        p.Phase = 0;
        p.ShakeDur = 0;
        p.DisablePlayerControls = 0;
        p.ShakeFreq = 0;
        p.JustOutOfFrontEnd = 0;
        p.fCruisingSpeed = 0;
        p.bRhythm = p.bWheelie = p.bStoppie = 0;
        p.bApplyGas = p.bApplyBrake = p.bLaneCorrection = 0;
        p.bUsingDebugCamera = p.bUsingDebugPlayerFreeze = 0;
        p.bStopRhythmSprites = 0;
        p.fBikeStickY = 0;
        p.bApplyBrakes = 0;
        p.bDisablePlayerEnterCar = p.bDisablePlayerDuck = 0;
        p.bDisablePlayerFireWeapon = p.bDisablePlayerFireWeaponWithL1 = 0;
        p.bDisablePlayerCycleWeapon = p.bDisablePlayerJump = 0;
        p.bDisablePlayerDisplayVitalStats = 0;
        p.LastTimeTouched = 0;
        p.AverageWeapon = p.AverageEntries = 0;
        p.NoShakeBeforeThis = 0;
        p.NoShakeFreq = 0;
        p.bSetSteeringMode = p.bSetTouchLayout = 0;
        p.m_fAccelX = p.m_fAccelY = p.m_fAccelZ = 0;
    }
    clearMouseStates();
    m_bMapPadOneToPadTwo = 0;
    m_bDebugCamPCOn = 0;
}

// Arg2 TERAMATI (r4 pad_state_ops + disasm 0x4DA9F0): true clears
// Phase but keeps the cheated/jetpack flag block; false keeps
// Phase and clears that block. (Was inverted as keepPhase.)
void CPad::Clear(bool clearDisableFlags, bool clearPhase) {
    NewState.Clear();
    OldState.Clear();
    PCTempKeyState.Clear();
    PCTempJoyState.Clear();
    PCTempMouseState.Clear();
    clearMouseStates();
    if (clearPhase)
        Phase = 0;
    ShakeFreq = 0;
    ShakeDur = 0;
    std::memset(SteeringLeftRightBuffer, 0, sizeof(SteeringLeftRightBuffer));
    DrunkDrivingBufferUsed = 0;
    if (clearDisableFlags) {
        DisablePlayerControls = 0;
        bDisablePlayerDisplayVitalStats = 0;
        bDisablePlayerCycleWeapon = 0;
        bDisablePlayerJump = 0;
        bDisablePlayerEnterCar = 0;
        bDisablePlayerDuck = 0;
        bDisablePlayerFireWeapon = 0;
        bDisablePlayerFireWeaponWithL1 = 0;
    }
    bApplyBrakes = 0;
    bLaneCorrection = 0;
    bUsingDebugCamera = 0;
    bUsingDebugPlayerFreeze = 0;
    bStopRhythmSprites = 0;
    fBikeStickY = 0;
    bApplyGas = 0; // bApplyBrake (0x11C) NOT cleared (quirk,
                   // TERAMATI disasm 0x4DA9F0; r8 pad_state_ops_1)
    JustOutOfFrontEnd = 0;
    fCruisingSpeed = 0;
    bRhythm = 0;
    bWheelie = 0;
    bStoppie = 0;
    if (!clearPhase) {
        bHasCheated = 0;
        bDisableForbiddenTerr = 0;
        bDoorsLocked = 0;
        bRegainControl = 0;
        bHasJetPack = 0;
        bRocketLocked = 0;
        bTrainPassenger = 0;
        bSavedForTrain = 0;
    }
    bSetSteeringMode = 0;
    bSetTouchLayout = 0;
    m_fAccelX = m_fAccelY = m_fAccelZ = 0;
    NoShakeFreq = 0;
    AverageEntries = 0;
    NoShakeBeforeThis = 0;
    LastTimeTouched = 0;
    AverageWeapon = 0;
    // currentPadId is kept (TERAMATI).
}

void CPad::ClearKeyBoardHistory() {}

void CPad::ClearMouseHistory() { clearMouseStates(); }

// IsPointerDown, free function at 0x4DAD40 in the original.
static bool isPointerDown(int a, int b) {
    return (PointerGetButton(a, b) | 1) == 3;
}

void CPad::UpdateMouse() {
    clearMouseState(PCTempMouseControllerState);
    PCTempMouseControllerState.m_AmountMoved = vecMouseDelta;
    PCTempMouseControllerState.m_bLeftButton =
        isPointerDown(0, 0) || isPointerDown(1, 0);
    PCTempMouseControllerState.m_bRightButton = isPointerDown(0, 1);
    PCTempMouseControllerState.m_bMiddleButton = isPointerDown(0, 2);
    PCTempMouseControllerState.m_bMsFirstXButton = 0;
    PCTempMouseControllerState.m_bMsSecondXButton = 0;
    PCTempMouseControllerState.m_fWheelMoved = 0;
    OldMouseControllerState = NewMouseControllerState;
    NewMouseControllerState = PCTempMouseControllerState;
    const CMouseControllerState& m = NewMouseControllerState;
    if (m.m_bLeftButton || m.m_bRightButton || m.m_bMiddleButton ||
        m.m_bWheelMovedUp || m.m_bWheelMovedDown || m.m_bMsFirstXButton ||
        m.m_bMsSecondXButton || m.m_AmountMoved.x != 0 ||
        m.m_AmountMoved.y != 0)
        LastTimeTouched = CTimer::m_snTimeInMilliseconds;
}

CControllerState CPad::ReconcileTwoControllersInput(
    const CControllerState& a, const CControllerState& b) {
    // Static result at 0xBC2C90, zeroed every call (TERAMATI).
    static CControllerState reconState;
    reconState.Clear();
    const int16* fa = &a.LeftStickX;
    const int16* fb = &b.LeftStickX;
    int16* fr = &reconState.LeftStickX;
    // Buttons: either side nonzero -> 255.
    for (int i = 4; i < 24; i++)
        if (fa[i] || fb[i])
            fr[i] = 255;
    // Stick axes: opposite signs cancel, else the larger magnitude.
    for (int i = 0; i < 4; i++) {
        if ((fa[i] > 0 && fb[i] < 0) || (fa[i] < 0 && fb[i] > 0))
            fr[i] = 0;
        else if (fa[i] >= 0 && fb[i] >= 0)
            fr[i] = fa[i] > fb[i] ? fa[i] : fb[i];
        else
            fr[i] = fa[i] < fb[i] ? fa[i] : fb[i];
    }
    // DPad vs stick cancel uses only the first input (TERAMATI quirk).
    if ((a.DPadUp || a.LeftStickY < 0) && (a.LeftStickY > 0 || a.DPadDown)) {
        reconState.DPadUp = 0;
        reconState.DPadDown = 0;
        reconState.LeftStickY = 0;
    }
    if ((a.DPadLeft || a.LeftStickX < 0) &&
        (a.LeftStickX > 0 || a.DPadRight)) {
        reconState.DPadLeft = 0;
        reconState.DPadRight = 0;
        reconState.LeftStickX = 0;
    }
    return reconState;
}

void CPad::SetDrunkInputDelay(int32 delay) { DrunkDrivingBufferUsed = delay; }

void CPad::StartShake(int16 duration, uint8 freq, uint32 delay) {
    if (!setting(0x498) || g_cutsceneRunning)
        return;
    if (freq == 0) {
        ShakeDur = 0;
        ShakeFreq = 0;
        return;
    }
    uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now < NoShakeBeforeThis && NoShakeFreq >= freq)
        return;
    if (duration / 2 > ShakeDur) {
        ShakeDur = duration / 2;
        ShakeFreq = freq;
    }
    NoShakeBeforeThis = now + delay;
    NoShakeFreq = freq;
}

void CPad::StartShake_Distance(int16 duration, uint8 freq,
                               float x, float y, float z) {
    if (!setting(0x498) || g_cutsceneRunning)
        return;
    const char* mat = at<const char*>(g_theCamera, 0x18);
    const CVector& cam = mat ? at<const CVector>(mat, 0x30)
                             : at<const CVector>(g_theCamera, 8);
    float dx = cam.x - x, dy = cam.y - y, dz = cam.z - z;
    if (std::sqrt(dx * dx + dy * dy + dz * dz) >= 70.0f)
        return;
    if (freq == 0) {
        ShakeDur = 0;
        ShakeFreq = 0;
        return;
    }
    if (ShakeDur >= duration)
        return;
    ShakeDur = duration; // not halved, unlike StartShake (TERAMATI)
    ShakeFreq = freq;
}

void CPad::UpdatePads() {
    static uint8 bLastLock = 0; // 0xBC2CC0
    bool w102 = g_widgets[102] && WidgetGetEnabled(g_widgets[102]);
    bool w64 = g_widgets[64] && WidgetGetEnabled(g_widgets[64]);
    bool lock = HIDGetInputType() == 2 && !Pads[0].DisablePlayerControls &&
                !w102 && at<int>(g_mobileMenu, 0x24) == 0 && !w64 &&
                at<void*>(g_mobileMenu, 0x30) == nullptr;
    if (!lock) {
        PointerLock(false);
        bLastLock = false;
        vecMouseDelta.x = 0;
        vecMouseDelta.y = 0;
    } else {
        PointerLock(true);
        vecLastMouse.x = at<int>(g_rsGlobal, 8) / 2;
        vecLastMouse.y = at<int>(g_rsGlobal, 0xC) / 2;
        int x = 0, y = 0;
        PointerGetCoordinates(0, &x, &y, nullptr);
        if (bLastLock == 1) {
            vecMouseDelta.x = static_cast<float>(x) - vecLastMouse.x;
            vecMouseDelta.y = static_cast<float>(y) - vecLastMouse.y;
        } else {
            vecMouseDelta.x = 0;
            vecMouseDelta.y = 0;
        }
        bLastLock = true;
    }
    Pads[0].UpdateMouse();
    CapturePad(0);
    CapturePad(1);
    ControlsClearSimButtonPressCheckers(g_controlsManager);
    ControlsAffectPadFromKeyBoard(g_controlsManager);
    ControlsAffectPadFromMouse(g_controlsManager);
    Pads[0].Update(0);
    Pads[1].Update(1);
}

CPad* CPad::GetPad(int32 pad) { return &Pads[pad]; }

void CPad::Update(int16 padId) {
    static uint8 displayReleaseLog = 0;    // 0xBC2CD0
    static uint8 bStopWantedForGangWars = 0; // 0xBC2CD1
    static float fRhythmSpriteTimer = 0;   // 0xBC2CD4
    static uint8 bIsMTBikerActive = 0;     // 0xBC2CD8

    OldState = NewState;
    NewState = ReconcileTwoControllersInput(PCTempKeyState, PCTempJoyState);
    NewState = ReconcileTwoControllersInput(PCTempMouseState, NewState);
    std::memset(&PCTempKeyState, 0, 0x90); // all three PCTemp states
    if (NewState.CheckForInput())
        LastTimeTouched = CTimer::m_snTimeInMilliseconds;

    GamepadAccelerometer(&m_fAccelX, &m_fAccelY, &m_fAccelZ);
    float* accel[3] = {&m_fAccelX, &m_fAccelY, &m_fAccelZ};
    switch (setting(0x150)) {
    case 0:
        m_fAccelX = m_fAccelY = m_fAccelZ = 0;
        break;
    case 1:
    case 2: {
        float div = setting(0x150) == 1 ? 11.0f : 7.0f;
        for (float* v : accel)
            *v = std::fabs(*v) > 0.05f ? *v / div : 0;
        break;
    }
    default:
        break;
    }
    for (float* v : accel) // NaN clamps to 1 (TERAMATI quirk)
        *v = *v < 1 ? (*v <= -1 ? -1 : *v) : 1;

    if (padId == 0) {
        CVehicle* veh = FindPlayerVehicle(-1, false);
        CPed* ped = FindPlayerPed(-1);
        if (veh && (vehType(veh) == 10 || vehType(veh) == 9) &&
            setting(0x88) != 0) {
            float speed = forwardSpeed(veh);
            fBikeStickY = 0;
            ProcessWheelie(speed);
            ProcessStoppie();
        }
        // Second FindPlayerPed result is dereferenced unchecked in
        // the original when the first is non-null (TERAMATI).
        bHasJetPack = ped && PedIntelligenceGetTaskJetPack(
                                 pedIntelligence(FindPlayerPed(-1))) != nullptr;

        if (veh) {
            int model = vehModel(veh);
            if (model == 537 || model == 538 || model == 570) {
                if (!bSavedForTrain) {
                    bSavedForTrain = 1;
                    SaveGameForPause(4, at<char*>(g_activeScripts, 0x10));
                }
                if (model == 570)
                    bTrainPassenger = 1;
            } else {
                bSavedForTrain = 0;
            }
        } else {
            bTrainPassenger = 0;
            bSavedForTrain = 0;
        }

        const char* script = g_activeScripts
                                 ? at<const char*>(g_activeScripts, 0x10)
                                 : nullptr;
        auto scriptIs = [&](const char* name) {
            return script && std::strcmp(script, name) == 0;
        };
        if (scriptIs("bcour"))
            GetCarGunFired(false, false); // result discarded
        if (scriptIs("zero1") && DisablePlayerControls == 0) {
            int16 mode = at<int16>(g_theCamera, 0x80C);
            if (mode != 0 && mode != 0x2D)
                CameraSetNewPlayerWeaponMode(g_theCamera, 0x2D, 0, 0);
        }

        if (!bHasCheated && veh && VehicleIsDriver(veh, ped) &&
            at<uint8>(g_theCamera, 0x43) == 0 && bSetSteeringMode &&
            HIDGetInputType() != 2) {
            // StartUserPause runs every frame; EndUserPause only on
            // release (TERAMATI quirk).
            if (!displayReleaseLog)
                displayReleaseLog = 1;
            CTimer::StartUserPause();
            if (IsReleased(0x40, nullptr, 2)) {
                int w = at<int>(g_widgets[64], 0xA4);
                if (w != -1) {
                    setting(0x88) = w;
                    MenuSaveSettings();
                    CTimer::EndUserPause();
                    int type = HIDGetInputType();
                    const char* key = type == 0 ? "HLPMAPT"
                                      : type == 2 ? "HLPMAPK" : "HLPMAPH";
                    for (const char* k : {key, "HELP_44", "HELP22"}) {
                        const unsigned short* text = TextGet(g_theText, k);
                        HudSetHelpMessage(k, text, 0, 0, 0, 0);
                        MessagesAddToPreviousBriefArray(
                            k, text, -1, -1, -1, -1, -1, -1, nullptr);
                    }
                    bSetSteeringMode = 0;
                    displayReleaseLog = 0;
                }
            }
        }

        bDoorsLocked = 0;
        if (scriptIs("plchute") && veh && at<int>(veh, 0x684) == 4)
            bDoorsLocked = 1;

        if (ped) {
            if (GangWarsGangWarGoingOn()) {
                if (!bStopWantedForGangWars) {
                    WantedSetMaximumWantedLevel(0);
                    PlayerPedSetWantedLevel(FindPlayerPed(-1), 0);
                    bStopWantedForGangWars = 1;
                }
            } else if (bStopWantedForGangWars) {
                WantedSetMaximumWantedLevel(6);
                PlayerPedSetWantedLevel(ped, 0);
                bStopWantedForGangWars = 0;
            }
            if (bRegainControl) {
                DisablePlayerControls = 0;
                bRegainControl = 0;
            }
        }

        fRhythmSpriteTimer += CTimer::ms_fTimeStep / 50.0f;
        if (fRhythmSpriteTimer > 4.2f) {
            fRhythmSpriteTimer = 0;
            bStopRhythmSprites = 0;
        }

        if (scriptIs("mtbiker")) {
            bIsMTBikerActive = 1;
        } else if (bIsMTBikerActive == 1 && g_allowMissionReplay == 0) {
            StreamingRequestModel(0x1FE, 8);
            StreamingLoadAllRequestedModels(false);
            void* car = CarCtrlCreateCarForScript(
                0x1FE, CVector(-2309.23f, -1651.22f, 483.09f), 0);
            void* mat = at<void*>(car, 0x18);
            if (mat)
                MatrixSetRotateZOnly(mat, -2.6528976f);
            else
                at<float>(car, 0x14) = -2.6528976f;
            bIsMTBikerActive = 0;
        }
        if (scriptIs("barb") && at<int>(g_theCamera, 0xCC) != 2)
            at<int>(g_theCamera, 0xCC) = 2;
    }

    if (g_widgets[102])
        bRhythm = WidgetGetEnabled(g_widgets[102]);
    for (int i = 9; i > 0; i--)
        SteeringLeftRightBuffer[i] = SteeringLeftRightBuffer[i - 1];
    if (JustOutOfFrontEnd)
        JustOutOfFrontEnd--;
}

void CPad::ProcessPCSpecificStuff() {}

void CPad::ProcessWheelie(float speed) {
    static float fWheelieTimer = 0;   // 0xBC2CC4
    static float fNoWheelieTimer = 0; // 0xBC2CC8
    if ((speed > 15.0f && IsDoubleTapped(2, false, 1)) ||
        IsDoubleTapped(0x9E, false, 1)) {
        bWheelie = 1;
        fWheelieTimer = 0;
    } else if (!bWheelie) {
        if (fWheelieTimer > 0.2f)
            bWheelie = 0;
        return;
    }
    fWheelieTimer += static_cast<float>(static_cast<unsigned>(
                         CTimer::ms_fTimeStep / 50.0f * 1000.0f)) /
                     1000.0f;
    if (IsTouched(2, nullptr, 1) || IsTouched(0x9E, nullptr, 1)) {
        // Player ped + matrix dereferenced unchecked (TERAMATI).
        float matZ = at<float>(at<const char*>(FindPlayerPed(-1), 0x18), 0x18);
        if (matZ < 0.5f)
            fBikeStickY = 255.0f;
        matZ = at<float>(at<const char*>(FindPlayerPed(-1), 0x18), 0x18);
        if (matZ < 0.2f) {
            fNoWheelieTimer += CTimer::ms_fTimeStep / 50.0f;
            if (fNoWheelieTimer > 1.5f) {
                bWheelie = 0;
                NewState.LeftStickY = 0;
            }
        } else {
            fNoWheelieTimer = 0;
        }
    } else if (fWheelieTimer > 0.2f) {
        bWheelie = 0;
    }
}

void CPad::ProcessStoppie() {
    static float fStoppieTimer = 0; // 0xBC2CCC
    if (IsDoubleTapped(3, false, 1)) {
        bStoppie = 1;
        fStoppieTimer = 0;
    } else if (!bStoppie) {
        if (fStoppieTimer > 0.2f)
            bStoppie = 0;
        return;
    }
    fStoppieTimer += static_cast<float>(static_cast<unsigned>(
                         CTimer::ms_fTimeStep / 50.0f * 1000.0f)) /
                     1000.0f;
    if (IsTouched(3, nullptr, 1)) {
        float matZ = at<float>(at<const char*>(FindPlayerPed(-1), 0x18), 0x18);
        if (matZ > -0.5f)
            fBikeStickY = -255.0f;
    } else if (fStoppieTimer > 0.2f) {
        bStoppie = 0;
    }
}

void CPad::CheckPointSave() {
    // Batch61: orig (24 byte, 0x4DC21C) passes
    // pActiveScripts+0x10 as the name pointer without
    // dereferencing it -- diagx batch60: orig survive /
    // rev crash with pActiveScripts seeded null, karena
    // at<char*> membaca *(ptr+0x10). Pointer arithmetic.
    SaveGameForPause(4, static_cast<char*>(g_activeScripts) + 0x10);
}

int16 CPad::GetCarGunFired(bool a, bool b) {
    if (DisablePlayerControls || bRhythm)
        return 0;
    CVehicle* veh = FindPlayerVehicle(-1, false);
    CPed* ped = FindPlayerPed(-1);
    if (!b && veh && vehModel(veh) != 407 && vehModel(veh) != 601 && ped &&
        weaponAmmo(ped) >= 1 &&
        (IsHeldDown(0x10, 1) || IsHeldDown(0x11, 1)))
        return 1;
    if (a) {
        if (b && IsTouched(0x17, nullptr, 1))
            return 2;
        if ((ped && weaponAmmo(ped) > 0) || (veh && vehModel(veh) == 407)) {
            if (IsTouched(0xB, nullptr, 1)) {
                void* pedVeh = ped ? at<void*>(ped, 0x708) : nullptr;
                if (pedVeh && vehType(pedVeh) == 10 &&
                    HIDIsPressed(0x5F, nullptr))
                    return 0;
                return 1;
            }
        }
    }
    return 0;
}

void CPad::FixPadsAfterSave() { UpdatePads(); }
void CPad::StopPadsShaking() {}
void CPad::StopShaking(int16) {}

bool CPad::IsFlyingRCVehicle() {
    void* remote = remoteVehicle();
    return remote && (vehType(remote) == 3 || vehType(remote) == 4);
}

int32 CPad::GetSteeringMode() {
    if (HIDGetInputType() == 1)
        return 0;
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (setting(0x2E0) && veh && (vehType(veh) == 9 || vehType(veh) == 10))
        return 0;
    if (bHasJetPack)
        return 0;
    if (veh && (vehType(veh) == 4 || vehType(veh) == 3))
        return 0;
    if (IsFlyingRCVehicle())
        return 0;
    return setting(0x88);
}

// Analogue steering curve shared by GetSteeringLeftRight/UpDown.
// Constants TERAMATI (r4 pad_getters -128 vs +128; disasm
// 0x4DC664): touch vector is in -128..128, a = fabs(v)/128,
// settings are percents (/100), help threshold fabs(v) > 64.
static float steeringCurve(float v) {
    float a = std::fabs(v) * 0.0078125f;
    float s2 = static_cast<float>(setting(0x448)) / 100.0f;
    float s3 = static_cast<float>(setting(0x470)) / 100.0f;
    if (a < s2)
        return a * (s3 / s2);
    float ratio = (1.0f - s3) / (1.0f - s2);
    // fnmsub s1,s1,s2,s3 with s3 = ratio-1 (TERAMATI disasm
    // 0x4DC6C4/0x4DC6C8): curve = (ratio-1) - a*ratio, negative
    // for percent settings (quirk; r8 pad_getters orig -128).
    return (ratio - 1.0f) - a * ratio;
}
static int16 clampSteering(int v) {
    v = static_cast<int16>(v);
    if (v < -128)
        return -128;
    if (v > 128)
        return 128;
    return static_cast<int16>(v);
}

int16 CPad::GetSteeringLeftRight() {
    if (DisablePlayerControls || bRhythm)
        return 0;
    int acc = static_cast<int>(m_fAccelX * 128.0f);
    int result = acc;
    int mode = GetSteeringMode();
    CVector2D v;
    if (mode == 0) {
        if (IsTouched(0xAC, &v, 1)) {
            result = static_cast<int>(v.x * steeringCurve(v.x) + acc);
            if (std::fabs(v.x) > 64.0f)
                HelpConditionSatisfied(4);
        }
    } else if (mode == 2) {
        if (setting(0x88) == 2 && g_widgets[173] &&
            IsTouched(0xAD, &v, 1)) {
            if (std::fabs(v.x) > 64.0f)
                HelpConditionSatisfied(4);
            result = static_cast<int>(v.x + acc);
        }
    } else if (mode == 1) {
        IsTouched(6, nullptr, 1); // results discarded (TERAMATI)
        IsTouched(5, nullptr, 1);
        if (IsTouched(5, nullptr, 1)) {
            HelpConditionSatisfied(4);
            result = -128 + static_cast<uint16>(acc);
        }
        if (IsTouched(6, nullptr, 1)) {
            HelpConditionSatisfied(4);
            // TERAMATI disasm: (result & 0xFFFF) + 128, i.e. the
            // left-touch result feeds the right-touch one.
            result = static_cast<uint16>(result) + 128;
        }
    }
    // Tail (TERAMATI disasm 0x4DC6D8): with input type 0 a
    // non-centred LeftStickX overrides the result entirely
    // (ldrh zero-extended, csel eq keeps result when centred);
    // r11 diag mode0 accel=-2 stick=0 orig=-128 rev=0 was the
    // inverted condition here.
    if (HIDGetInputType() == 0 && NewState.LeftStickX != 0)
        result = static_cast<uint16>(NewState.LeftStickX);
    return clampSteering(result);
}

int16 CPad::GetSteeringUpDown() {
    if (DisablePlayerControls)
        return 0;
    int result;
    if (GetSteeringMode() != 0) {
        result = static_cast<int>(fBikeStickY);
    } else {
        CVector2D v;
        result = IsTouched(0xAC, &v, 1)
                     ? static_cast<int>(v.y * steeringCurve(v.y))
                     : 0;
    }
    return clampSteering(result);
}

int16 CPad::GetCarGunUpDown(bool a, CAutomobile* automobile, float f, bool b) {
    if (bRhythm) {
        if (HIDMappingIsAnalog(0x2E)) {
            if (HIDIsPressedPositive(0x2E))
                return 128;
            if (HIDIsPressedNegative(0x2E))
                return -128;
        } else {
            if (IsTouched(0x61, nullptr, 1))
                return -128;
            if (IsTouched(0x62, nullptr, 1))
                return 128;
        }
        // No rhythm input: fall through to the normal path
        // (TERAMATI disasm 0x4DC824; r8 pad_getters_1_e).
    }
    if (DisablePlayerControls)
        return 0;
    CPed* ped = FindPlayerPed(-1);
    if (a && ped && (at<uint8>(ped, 0x585) & 1)) {
        if (!automobile) {
            IsTouched(0xC, nullptr, 2); // discarded (TERAMATI)
            void* w = g_widgets[12];
            if (w && at<int>(w, 0xC4) <= 8) {
                int bit = 1 << at<int>(w, 0xC4);
                if (bit & 0x62)
                    return -128;
                if (bit & 0x184)
                    return 128;
            }
        } else {
            int model = vehModel(automobile);
            // Models {486, 517, 522, 523} via mask 0x3080000001
            // offset 0x1E6, plus 443 and 406 (TERAMATI).
            bool special = model == 443 || model == 406 ||
                           (model >= 0x1E6 && model < 0x1E6 + 64 &&
                            ((0x3080000001ULL >> (model - 0x1E6)) & 1));
            if (special) {
                void* w = g_widgets[13];
                if (w) {
                    bool skipRelease = false;
                    if (HIDGetInputType() == 1 &&
                        g_hidInstances[g_hidCurrentInstance] &&
                        JoystickGetButtonID(
                            g_hidInstances[g_hidCurrentInstance], 1) ==
                            JoystickGetButtonID(
                                g_hidInstances[g_hidCurrentInstance], 0x20) &&
                        (HIDIsPressed(0x13, nullptr) ||
                         HIDIsPressed(0x14, nullptr)) &&
                        !(HIDIsPressed(0x13, nullptr) &&
                          HIDIsPressed(0x14, nullptr)))
                        skipRelease = true;
                    using GetFn = float (*)(void*);
                    using VoidFn = void (*)(void*);
                    void** vt = at<void**>(w, 0);
                    float s8 = 0;
                    if (!skipRelease && IsReleased(0xD, nullptr, 2)) {
                        float v = reinterpret_cast<GetFn>(vt[7])(w);
                        s8 = v > 0 ? 0 : f;
                        reinterpret_cast<VoidFn>(vt[28])(w);
                    }
                    s8 *= 0; // quirk: always zeroed (TERAMATI)
                    float half = static_cast<float>(
                        at<int16>(automobile, 0xA88));
                    if (reinterpret_cast<GetFn>(vt[7])(w) + s8 < half)
                        return -128;
                    return reinterpret_cast<GetFn>(vt[7])(w) - s8 > half
                               ? 128
                               : 0;
                }
            } else if (HIDGetInputType() == 1) {
                return static_cast<int16>(
                    -static_cast<uint16>(NewState.RightStickY));
            }
        }
    }
    if (b && HIDGetInputType() != 1)
        return 0;
    return static_cast<int16>(-static_cast<uint16>(NewState.RightStickY));
}

int16 CPad::GetCarGunLeftRight(bool a, bool b) {
    if (bRhythm) {
        if (HIDMappingIsAnalog(0x30)) {
            if (HIDIsPressedPositive(0x30))
                return 128;
            if (HIDIsPressedNegative(0x30))
                return -128;
        } else {
            if (IsTouched(0x63, nullptr, 1))
                return -128;
            if (IsTouched(0x64, nullptr, 1))
                return 128;
        }
        // No rhythm input: fall through (TERAMATI disasm
        // 0x4DCAE0; r8 pad_getters_1_f).
    }
    if (DisablePlayerControls)
        return 0;
    CPed* ped = FindPlayerPed(-1);
    if (a && ped && (at<uint8>(ped, 0x585) & 1)) {
        if (HIDGetInputType() == 1)
            return NewState.RightStickX;
        IsTouched(0xC, nullptr, 2); // discarded (TERAMATI)
        void* w = g_widgets[12];
        if (w && at<int>(w, 0xC4) <= 8) {
            int bit = 1 << at<int>(w, 0xC4);
            if (bit & 0xA8)
                return -128;
            if (bit & 0x150)
                return 128;
        }
    }
    if (b)
        return 0;
    return NewState.RightStickX;
}

void CPad::GetLeftAnalogue(CVector2D* out) {
    CVector2D v;
    if (!FindPlayerVehicle(-1, false) && IsTouched(0xA7, &v, 1)) {
        *out = v;
    } else {
        out->x = NewState.LeftStickX;
        out->y = NewState.LeftStickY;
    }
}

void CPad::GetRightAnalogue(CVector2D* out) {
    CVehicle* veh = FindPlayerVehicle(-1, false);
    bool flag = veh && (at<uint8>(veh, 0x5A) & 7) == 0 &&
                (at<uint8>(veh, 0x4BA) & 2);
    out->x = GetCarGunLeftRight(flag, false);
    out->y = GetCarGunUpDown(flag, nullptr, 0.0f, false);
}

int16 CPad::GetPedWalkLeftRight() {
    if (DisablePlayerControls || bUsingDebugPlayerFreeze ||
        CameraUsing1stPersonWeaponMode(g_theCamera))
        return 0;
    CVector2D v;
    if (IsTouched(0xA7, &v, 1)) {
        if (std::fabs(v.x) > 64.0f)
            HelpConditionSatisfied(4);
        return static_cast<int16>(static_cast<int>(v.x));
    }
    return HIDGetInputType() == 0
               ? static_cast<int16>(static_cast<uint16>(NewState.LeftStickX))
               : 0;
}

int16 CPad::GetPedWalkUpDown() {
    if (DisablePlayerControls || bUsingDebugPlayerFreeze ||
        CameraUsing1stPersonWeaponMode(g_theCamera))
        return 0;
    CVector2D v;
    if (IsTouched(0xA7, &v, 1)) {
        if (std::fabs(v.y) > 64.0f)
            HelpConditionSatisfied(4);
        return static_cast<int16>(static_cast<int>(v.y));
    }
    return HIDGetInputType() == 0
               ? static_cast<int16>(static_cast<uint16>(NewState.LeftStickY))
               : 0;
}

bool CPad::GetLookLeft(bool a) {
    if (DisablePlayerControls || paused())
        return false;
    if (!bHasJetPack && a) {
        CPed* ped = FindPlayerPed(-1);
        // ped dereferenced before the null check in the original.
        void* info = WeaponInfoGetWeaponInfo(weaponType(ped), 1);
        if ((at<int>(info, 0x14) == 4 && ped && weaponAmmo(ped) > 0) ||
            HIDImplements(0x13)) {
            if (IsTouched(0x10, nullptr, 1))
                return true;
        }
    }
    return bHasJetPack && HIDGetInputType() != 2 &&
           HIDIsPressed(0x13, nullptr);
}

bool CPad::GetLookRight(bool a) {
    if (DisablePlayerControls || paused())
        return false;
    if (!bHasJetPack && a) {
        CPed* ped = FindPlayerPed(-1);
        void* info = WeaponInfoGetWeaponInfo(weaponType(ped), 1);
        if ((at<int>(info, 0x14) == 4 && ped && weaponAmmo(ped) > 0) ||
            HIDImplements(0x14)) {
            if (IsTouched(0x11, nullptr, 1))
                return true;
        }
    }
    return bHasJetPack && HIDGetInputType() != 2 &&
           HIDIsPressed(0x14, nullptr);
}

bool CPad::GetTurretLeft() {
    return !DisablePlayerControls && IsTouched(0x1A, nullptr, 1);
}
bool CPad::GetTurretRight() {
    return !DisablePlayerControls && IsTouched(0x1B, nullptr, 1);
}

bool CPad::GetJetpackHover() {
    if (DisablePlayerControls || !bHasJetPack)
        return false;
    if (HIDGetInputType() == 0 && IsHeldDown(0xAF, 1))
        return true;
    if (IsTouched(2, nullptr, 1) && IsTouched(3, nullptr, 1))
        return true;
    if (HIDIsPressed(0x56, nullptr) && HIDIsPressed(0x57, nullptr))
        return true;
    return HIDIsPressed(0x13, nullptr) && HIDIsPressed(0x14, nullptr);
}

bool CPad::GetLookBehindForCar() {
    if (DisablePlayerControls)
        return false;
    CPed* ped = FindPlayerPed(-1);
    if (ped && !(at<uint8>(ped, 0x585) & 1))
        return false;
    return IsHeldDown(0xAF, 1);
}

bool CPad::GetLookBehindForPed() {
    if (DisablePlayerControls)
        return false;
    if (bHasJetPack && HIDGetInputType() == 0)
        return false;
    return IsHeldDown(0xAF, 1);
}

bool CPad::GetHorn(bool) {
    if (DisablePlayerControls || bRhythm || disableHorn())
        return false;
    return IsTouched(7, nullptr, 2);
}

bool CPad::HornJustDown() {
    if (DisablePlayerControls || bRhythm || disableHorn())
        return false;
    return IsReleased(7, nullptr, 1); // name quirk: released, not down
}

bool CPad::GetHydraulicJump() {
    return !DisablePlayerControls && IsReleased(0xC, nullptr, 1);
}

int16 CPad::GetNitroFired() {
    if (DisablePlayerControls || bRhythm)
        return 0;
    return IsTouched(0x1E, nullptr, 1) & 1;
}

int16 CPad::CarGunJustDown() {
    if (DisablePlayerControls)
        return 0;
    return IsTouched(0xB, nullptr, 1) & 1;
}

bool CPad::FlareJustDown() {
    return !DisablePlayerControls && HIDIsPressed(0x58, nullptr);
}

int16 CPad::CraneReleaseJustDown() {
    if (DisablePlayerControls)
        return 0;
    return IsReleased(0xE, nullptr, 2) & 1;
}

bool CPad::UseBomb() {
    return !DisablePlayerControls && IsReleased(0x19, nullptr, 1);
}

bool CPad::UseRocket() {
    return !DisablePlayerControls && IsReleased(0x18, nullptr, 1);
}

int16 CPad::GetHandBrake() {
    static uint8 handbrakeStatic = 0; // 0xBC2CD9
    if (DisablePlayerControls)
        return 0;
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (!veh || bRhythm)
        return 0;
    if (at<uint8>(veh, 0x56B) & 0x40) {
        IsTouched(4, nullptr, 1); // discarded (TERAMATI)
        bApplyGas = 0;
        bApplyBrake = 0;
        handbrakeStatic = 0;
        return 0;
    }
    if (vehType(veh) == 4 || vehType(veh) == 3)
        return 0;
    if (!IsTouched(4, nullptr, 1)) {
        if (handbrakeStatic == 1) {
            bApplyGas = 0;
            bApplyBrake = 0;
            handbrakeStatic = 0;
        }
        return 0;
    }
    float speed = forwardSpeed(veh);
    bool reverseGear = true;
    if (at<uint8>(veh, 0x4B8) & 0x40) {
        const char* handling =
            g_handlingManager + at<uint8>(at<const char*>(veh, 0x4A8), 0) * 0xE0;
        reverseGear = at<uint8>(handling, 0x88) == 'R';
    }
    if (speed != 0 || !reverseGear || vehType(veh) == 10)
        return 255;
    bApplyGas = 1;
    bApplyBrake = 1;
    handbrakeStatic = 1;
    return 0;
}

int16 CPad::GetBrake() {
    if (DisablePlayerControls || bTrainPassenger || bRhythm)
        return 0;
    float v = 0;
    if (HIDIsPressed(6, &v))
        return static_cast<int16>(static_cast<int>(v * 255.0f));
    if (IsTouched(3, nullptr, 1) || bApplyBrake) {
        HelpConditionSatisfied(8);
        return 255;
    }
    if (HIDGetInputType() == 0 && NewState.ButtonSquare)
        return 255;
    return 0;
}

bool CPad::GetExitVehicle() {
    if (DisablePlayerControls || bDisablePlayerEnterCar || bRhythm ||
        bDoorsLocked)
        return false;
    if (g_widgets[14] && WidgetGetEnabled(g_widgets[14]))
        return false;
    return IsTouched(0, nullptr, 1);
}

bool CPad::ExitVehicleJustDown(bool a, CVehicle* vehicle, bool b,
                               const CVector& pos) {
    if (DisablePlayerControls || bDisablePlayerEnterCar || bRhythm ||
        bDoorsLocked)
        return false;
    if (g_widgets[14] && WidgetGetEnabled(g_widgets[14]))
        return false;
    if (!a)
        return false;
    int type = vehicle ? vehType(vehicle) : -1;
    if (remoteVehicle())
        type = vehType(remoteVehicle());
    if (g_widgets[0])
        EnterCarSetType(g_widgets[0], type,
                        vehicle ? at<int>(vehicle, 0x4B8) : 0, b, pos,
                        vehicle ? vehModel(vehicle) : -1);
    if (IsReleased(0, nullptr, 1)) {
        HelpConditionSatisfied(1);
        return true;
    }
    return false;
}

bool CPad::DropItemJustDown() {
    if (DisablePlayerControls || bDisablePlayerEnterCar)
        return false;
    return IsReleased(0xF, nullptr, 1);
}

int32 CPad::GetWeapon(CPed* ped, bool) {
    if (DisablePlayerControls || bDisablePlayerFireWeapon)
        return 0;
    if (playerIsEnteringCar() || !ped)
        return 0;
    int cat = weaponAttackCategory(ped);
    void* task = TaskManagerFindActiveTaskByType(
        at<void*>(pedIntelligence(ped), 8), 0x133);
    if (cat && !task) {
        if (cat == 2)
            return IsReleased(1, nullptr, 1) ? 255 : 0;
        return IsTouched(1, nullptr, 1) ? 255 : 0;
    }
    if (!CameraIsTargetingActive(g_theCamera))
        return 0;
    CPed* player = FindPlayerPed(-1);
    if (IsLockOnMode() || HIDGetInputType() == 1) {
        if (!at<void*>(player, 0x8E0) &&
            weaponUsesTargeting(weaponType(player)))
            return (IsReleased(0x15, nullptr, 1) ||
                    IsReleased(0x16, nullptr, 1))
                       ? 255
                       : 0;
        bool r = PedIntelligenceGetTaskJetPack(pedIntelligence(player))
                     ? IsTouched(0x16, nullptr, 1)
                     : false;
        return (r || IsTouched(1, nullptr, 1)) ? 255 : 0;
    }
    if (!IsFreeAimMode())
        return 0;
    bool mask = weaponUsesTargeting(weaponType(player));
    bool r = mask ? IsReleased(0x15, nullptr, 1)
                  : IsTouched(0x15, nullptr, 1);
    bool r2 = mask ? IsReleased(0x16, nullptr, 1)
                   : IsTouched(0x16, nullptr, 1);
    return (r || r2) ? 255 : 0;
}

int32 CPad::WeaponUsesAttackButton(CPed* ped) {
    return weaponAttackCategory(ped);
}

bool CPad::WeaponUsesTargetingButton() {
    return weaponUsesTargeting(weaponType(FindPlayerPed(-1)));
}

bool CPad::WeaponJustDown(CPed* ped, bool, bool b) {
    if (DisablePlayerControls || bDisablePlayerFireWeapon)
        return false;
    if (playerIsEnteringCar())
        return false;
    CPed* player = FindPlayerPed(-1);
    if (player &&
        PedIntelligenceGetUsingParachute(pedIntelligence(player)))
        return false;
    if (!b)
        return false;
    // ped dereferenced unchecked here in the original (TERAMATI).
    int cat = weaponAttackCategory(ped);
    void* task = TaskManagerFindActiveTaskByType(
        at<void*>(pedIntelligence(ped), 8), 0x133);
    if (cat && !task)
        return cat == 2 ? IsReleased(1, nullptr, 1)
                        : IsTouched(1, nullptr, 1);
    return CameraIsTargetingActive(g_theCamera) &&
           (IsReleased(0x15, nullptr, 1) || IsReleased(0x16, nullptr, 1));
}

int8 CPad::GetMeleeAttack() {
    if (DisablePlayerControls)
        return 0;
    return IsTouched(1, nullptr, 1) & 1;
}

int8 CPad::MeleeAttackJustDown() {
    static float meleeTimer = 0; // 0xBC2CDC
    if (DisablePlayerControls || playerIsEnteringCar())
        return 0;
    CPed* ped = FindPlayerPed(-1);
    if (ped && weaponType(ped) == 9 && !DisablePlayerControls &&
        !(bDisablePlayerCycleWeapon || paused())) {
        void* w = g_widgets[160];
        bool swipeWidget = w && at<float>(w, 0x50) < at<float>(w, 0xA0) &&
                           PlayerInfoPassesDisplayConditions();
        bool swiped = swipeWidget && (IsSwipedLeft(0xA0, 1) ||
                                      IsSwipedRight(0xA0, 1));
        if (swiped) {
            // 0.3 / 1.3 by player-info flag bit (TERAMATI table).
            int bit = at<uint16>(at<const char*>(ped, 0x540), 0x48) & 1;
            meleeTimer = bit ? 1.3f : 0.3f;
        }
    }
    if (meleeTimer > 0) {
        meleeTimer += CTimer::ms_fTimeStep / -32.0f;
        if (meleeTimer < 0)
            meleeTimer = 0;
        IsTouched(1, nullptr, 1); // discarded (TERAMATI)
        return 0;
    }
    if (IsTouched(1, nullptr, 1))
        return 1;
    int type = HIDGetInputType();
    if (type == 0 && IsDoubleTapped(1, true, 1)) {
        ClearTapHistory(1);
        return 2;
    }
    if (type == 1 && IsTouched(0x13, nullptr, 1) &&
        HIDIsPressed(0x62, nullptr)) {
        ClearTapHistory(1);
        return 2;
    }
    return 0;
}

static bool cycleWeaponSwipe(CPad& pad, bool left) {
    if (pad.DisablePlayerControls || pad.bDisablePlayerCycleWeapon ||
        paused())
        return false;
    void* w = g_widgets[160];
    if (!w || !(at<float>(w, 0x50) < at<float>(w, 0xA0)) ||
        !PlayerInfoPassesDisplayConditions())
        return false;
    return left ? IsSwipedLeft(0xA0, 1) : IsSwipedRight(0xA0, 1);
}

bool CPad::CycleWeaponLeftJustDown() { return cycleWeaponSwipe(*this, true); }
bool CPad::CycleWeaponRightJustDown() { return cycleWeaponSwipe(*this, false); }

bool CPad::GetBlock() {
    return HIDGetInputType() == 1 && IsTouched(0x13, nullptr, 1) &&
           HIDIsPressed(0x63, nullptr);
}

int16 CPad::GetAccelerate() {
    if (DisablePlayerControls || bTrainPassenger || bRhythm)
        return 0;
    float v = 0;
    if (HIDIsPressed(8, &v))
        return static_cast<int16>(static_cast<int>(v * 255.0f));
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (IsTouched(2, nullptr, 1) || IsTouched(0x9E, nullptr, 1) ||
        (veh && vehType(veh) != 4 && bApplyGas)) {
        HelpConditionSatisfied(2);
        return 255;
    }
    if (HIDGetInputType() == 0 && NewState.ButtonCross)
        return 255;
    return 0;
}

bool CPad::GetAccelerateJustDown() {
    if (DisablePlayerControls)
        return false;
    return IsReleased(2, nullptr, 1) || IsReleased(0x9E, nullptr, 1);
}

bool CPad::CycleCameraModeDownJustDown() {
    return IsReleased(0x12, nullptr, 1);
}

bool CPad::NextStationJustUp() {
    return !DisablePlayerControls && IsSwipedRight(0xA6, 1);
}

bool CPad::LastStationJustUp() {
    return !DisablePlayerControls && IsSwipedLeft(0xA6, 1);
}

bool CPad::WillBulletHitSomething(CPed* ped) {
    CVector bone(0, 0, 0), out1(0, 0, 0), out2(0, 0, 0);
    PedGetTransformedBonePosition(ped, bone, 0x18, false);
    float range = at<float>(WeaponInfoGetWeaponInfo(weaponType(ped), 1), 8);
    CameraFind3rdPersonCamTargetVector(g_theCamera, range, bone, out1, out2);
    char colPoint[0x40];
    void* entity = nullptr;
    return WorldProcessLineOfSight(out1, out2, colPoint, &entity, false,
                                   true, true, false, false, false, false,
                                   false) &
           1;
}

int32 CPad::GetEnterTargeting() {
    if (DisablePlayerControls)
        return 0;
    CPed* ped = FindPlayerPed(-1); // dereferenced unchecked (TERAMATI)
    void* task = TaskManagerFindActiveTaskByType(
        at<void*>(pedIntelligence(ped), 8), 0x133);
    int type = HIDGetInputType();
    if (IsLockOnMode() || type == 1) {
        if (task)
            return 0;
        if (weaponUsesTargeting(weaponType(ped))) {
            if (type == 1)
                return IsTouched(0x13, nullptr, 1);
            if (IsReleased(0x13, nullptr, 1)) {
                targetingTime = static_cast<float>(TimeAccurate());
                return 1;
            }
            return 0;
        }
        int t = weaponType(ped);
        if (t == 4 || t == 8)
            return 0;
        bool jetpack =
            PedIntelligenceGetTaskJetPack(pedIntelligence(ped)) != nullptr;
        bool r = jetpack ? IsTouched(0x16, nullptr, 1) : false;
        if (HIDIsPressed(0x24, nullptr) && !at<void*>(ped, 0x8E0)) {
            if (type == 1 && jetpack)
                return IsTouched(1, nullptr, 1);
            return 1;
        }
        return r || IsTouched(1, nullptr, 1);
    }
    if (!IsFreeAimMode())
        return 0;
    int t = weaponType(ped);
    // Free-aim excluded weapons, mask 0x62000000110 (TERAMATI).
    if (t >= 0 && t <= 0x2A && ((0x62000000110ULL >> t) & 1))
        return 0;
    if (task)
        return 0;
    if (type == 2 && !weaponUsesTargeting(t)) {
        if (IsTouched(1, nullptr, 1) || IsTouched(0x13, nullptr, 1))
            return 1;
        if (IsReleased(0x13, nullptr, 1)) {
            targetingTime = static_cast<float>(TimeAccurate());
            return 1;
        }
        return 0;
    }
    if (IsReleased(0x13, nullptr, 1)) {
        targetingTime = static_cast<float>(TimeAccurate());
        return 1;
    }
    return 0;
}

bool CPad::GetTarget(bool a) {
    if (DisablePlayerControls || !a)
        return false;
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (!veh || vehType(veh) != 4)
        return false;
    if (bRocketLocked) {
        if (at<void*>(veh, 0xC28))
            return true;
        bRocketLocked = 0;
        return false;
    }
    at<int>(veh, 0xC24) = 0;
    at<void*>(veh, 0xC28) = nullptr;
    bRocketLocked = 1;
    return true;
}

bool CPad::GetExitTargeting() {
    if (DisablePlayerControls)
        return false;
    CPed* ped = FindPlayerPed(-1);
    if (!ped)
        return false;
    int type = HIDGetInputType();
    bool exit = false;
    if (IsLockOnMode() || type == 1) {
        if (weaponUsesTargeting(weaponType(ped))) {
            if (type == 0)
                exit = IsReleased(0x14, nullptr, 1);
            else if (type == 2)
                exit = IsReleased(0x14, nullptr, 1) &&
                       TimeAccurate() - targetingTime > 0.25;
            else
                exit = !IsTouched(0x14, nullptr, 1);
        } else {
            exit = HIDIsReleased(0x24) && !HIDIsPressed(1, nullptr);
        }
    } else if (IsFreeAimMode()) {
        if (type == 2 && !IsTouched(1, nullptr, 1) &&
            !IsTouched(0x13, nullptr, 1) &&
            !weaponUsesTargeting(weaponType(ped))) {
            exit = true;
        } else {
            int flag = at<int>(WeaponInfoGetWeaponInfo(
                           weaponType(ped), PedGetWeaponSkill(ped)),
                       0) != 0;
            if (IsSwipedLeft(0x14, flag) || IsSwipedRight(0x14, flag))
                return false;
            if (IsReleased(0x14, nullptr, flag))
                exit = type != 2 ||
                       TimeAccurate() - targetingTime > 0.25;
        }
    }
    if (!exit)
        return false;
    PlayerPedClearWeaponTarget(ped);
    at<uint16>(at<char*>(ped, 0x540), 0x48) &= ~8;
    return true;
}

static bool shiftTarget(CPad& pad, bool left) {
    CPed* ped = FindPlayerPed(-1);
    if (!ped || pad.DisablePlayerControls)
        return false;
    if (!HIDImplements(0x62) &&
        at<int>(WeaponInfoGetWeaponInfo(weaponType(ped),
                                        PedGetWeaponSkill(ped)),
                0) == 0)
        return false;
    if (at<uint8>(at<const char*>(ped, 0x540), 0x48) & 8)
        return false;
    if (!(left ? IsSwipedLeft(0xAF, 1) : IsSwipedRight(0xAF, 1)))
        return false;
    HelpConditionSatisfied(0x800);
    return true;
}

bool CPad::ShiftTargetLeftJustDown() { return shiftTarget(*this, true); }
bool CPad::ShiftTargetRightJustDown() { return shiftTarget(*this, false); }

static bool duckCommon(CPad& pad, bool doubleTapArg) {
    if (g_widgets[32]) {
        if (IsReleased(0x20, nullptr, 1)) {
            ClearTapHistory(0x20);
            HelpConditionSatisfied(0x1000);
            return true;
        }
        return false;
    }
    if (IsDoubleTapped(0xA7, doubleTapArg, 1)) {
        ClearTapHistory(0xA7);
        HelpConditionSatisfied(0x1000);
        return true;
    }
    (void)pad;
    return false;
}

bool CPad::GetDuck() {
    if (DisablePlayerControls || bDisablePlayerDuck)
        return false;
    return duckCommon(*this, true);
}

bool CPad::DuckJustDown(CPed* ped) {
    if (DisablePlayerControls || !ped || bDisablePlayerDuck)
        return false;
    if (at<void*>(ped, 0x150))
        return false;
    return duckCommon(*this, false);
}

bool CPad::GetAutoClimb() {
    if (setting(0x588) == 0)
        return false;
    if (NewState.LeftStickY < -64)
        return true;
    CVector2D v;
    if (IsTouched(0xA7, &v, 1) && v.y < -32.0f) {
        void* w = g_widgets[167];
        if (!w)
            return false;
        float f = at<float>(w, 0xA4);
        return f > 0.4f || (f > 0 && f < 0.005f);
    }
    return false;
}

bool CPad::GetAbortClimb() {
    if (NewState.LeftStickY > 64)
        return true;
    CVector2D v;
    return IsTouched(0xA7, &v, 1) && v.y > 32.0f;
}

bool CPad::GetBunnyHop() {
    if (DisablePlayerControls || bDisablePlayerJump ||
        HIDImplements(0x5F))
        return false;
    return IsDoubleTapped(2, true, 1) || IsDoubleTapped(0x9E, true, 1);
}

bool CPad::GetBunnyHopDown() {
    if (DisablePlayerControls || bDisablePlayerJump)
        return false;
    return HIDIsPressed(0x5F, nullptr);
}

bool CPad::GetJump() {
    if (DisablePlayerControls || bDisablePlayerJump ||
        CameraIsTargetingActive(g_theCamera))
        return false;
    return IsDoubleTapped(0xA8, true, 1) || IsDoubleTapped(0x1F, true, 1);
}

bool CPad::JumpJustDown() {
    if (DisablePlayerControls || bDisablePlayerJump ||
        g_playerControlsCrane || CameraIsTargetingActive(g_theCamera))
        return false;
    return IsDoubleTapped(0xA8, true, 1) || IsDoubleTapped(0x1F, false, 1);
}

bool CPad::DiveJustDown() {
    if (g_widgets[33])
        return IsReleased(0x21, nullptr, 1);
    if (IsDoubleTapped(0xA7, true, 1)) {
        ClearTapHistory(0xA7);
        return true;
    }
    return false;
}

bool CPad::SwimJumpJustDown() {
    if (DisablePlayerControls || CameraIsTargetingActive(g_theCamera))
        return false;
    if (IsDoubleTapped(0xA8, true, 1))
        return true;
    if (HIDIsReleased(3))
        return true;
    return IsDoubleTapped(0x22, false, 1) && HIDGetInputType() == 0;
}

bool CPad::GetSprint(int32 mode) {
    if (DisablePlayerControls || g_playerControlsCrane)
        return false;
    CPed* ped = FindPlayerPed(-1);
    if (ped && (at<uint8>(ped, 0x587) & 4) &&
        std::sqrt(at<float>(ped, 0x68) * at<float>(ped, 0x68) +
                  at<float>(ped, 0x6C) * at<float>(ped, 0x6C)) == 0)
        return false;
    if (CameraIsTargetingActive(g_theCamera))
        return false;
    if (g_widgets[31]) {
        if (mode == 0)
            return IsTouched(0x1F, nullptr, 1);
        if ((mode | 1) == 3)
            return IsTouched(0x22, nullptr, 1);
        return false;
    }
    if (mode == 1)
        return false;
    return IsTouched(0xA8, nullptr, 1);
}

bool CPad::SprintJustDown() {
    if (DisablePlayerControls || FindPlayerVehicle(-1, false) ||
        g_playerControlsCrane || CameraIsTargetingActive(g_theCamera))
        return false;
    CPed* ped = FindPlayerPed(-1);
    if (ped && PedIntelligenceGetTaskSwim(pedIntelligence(ped)))
        return false;
    return IsReleased(0xA8, nullptr, 1) || IsReleased(0x1F, nullptr, 1);
}

int16 CPad::GetDisplayScreenRecord() {
    if (DisablePlayerControls || bDisablePlayerDisplayVitalStats || paused())
        return 0;
    return IsReleased(0x9F, nullptr, 1) & 1;
}

int16 CPad::GetDisplayVitalStats(CPed*) {
    if (DisablePlayerControls || bDisablePlayerDisplayVitalStats || paused())
        return 0;
    if (HIDUse360ClassicVitalStatsHack())
        return 0;
    if (IsHeldDown(0xA0, 1)) {
        HelpConditionSatisfied(0x200);
        return 1;
    }
    return 0;
}

bool CPad::CollectPickupJustDown() {
    if (DisablePlayerControls)
        return false;
    CVector2D v;
    return (IsReleased(0x1D, &v, -1) || IsReleased(0x1C, &v, -1)) & 1;
}

bool CPad::GetForceCameraBehindPlayer() {
    return !DisablePlayerControls && HIDGetInputType() == 1 &&
           HIDImplements(0x34) && HIDIsPressed(0x34, nullptr) &&
           !HIDIsPressed(0x24, nullptr);
}

bool CPad::SniperZoomIn() {
    if (DisablePlayerControls)
        return false;
    return IsTouched(0x32, nullptr, 1) || pinchZooming(true);
}

bool CPad::SniperZoomOut() {
    if (DisablePlayerControls)
        return false;
    return IsTouched(0x33, nullptr, 1) || pinchZooming(false);
}

int16 CPad::CinemaCamera() {
    return IsReleased(0x12, nullptr, 1) ? 128 : 0;
}

int16 CPad::LookAroundLeftRight() {
    if (DisablePlayerControls || paused())
        return 0;
    float v = Pads[0].NewState.RightStickX; // Pads[0], not this
    // TERAMATI disasm 0x4DF79C: jetpack+HID0 short-circuits
    // IsHeldDown; otherwise NOT held (r8 pad_getters_7_h).
    if (std::fabs(v) > 100.0f &&
        ((bHasJetPack && HIDGetInputType() == 0) ||
         !IsHeldDown(0xAF, 1))) {
        if (v >= 1)
            return static_cast<int16>(static_cast<int>(v - 100.0f + 50.0f));
        return static_cast<int16>(static_cast<int>(v + 100.0f - 50.0f));
    }
    if (std::fabs(v) <= 50.0f ||
        !CamUsing3rdPersonMouseCam(g_theCamera + 0x178))
        return 0;
    return static_cast<int16>(
        static_cast<int>((v + (v >= 1 ? -50.0f : 50.0f)) * 0.5f));
}

int16 CPad::LookAroundUpDown() {
    int v = Pads[0].NewState.RightStickY; // Pads[0], not this
    if (setting(0x268) != 0)
        v = static_cast<int16>(-static_cast<uint16>(v));
    if (std::abs(v) >= 101 &&
        (DisablePlayerControls ||
         (bHasJetPack && HIDGetInputType() == 0) || !IsHeldDown(0xAF, 1)))
        return static_cast<int16>(v >= 1 ? v - 50 : v + 50);
    if (std::abs(v) < 51 || !CamUsing3rdPersonMouseCam(g_theCamera + 0x178))
        return 0;
    return static_cast<int16>(
        static_cast<int>((v >= 1 ? v - 50 : v + 50) * 0.5f));
}

// Shared gate for AimWeaponLeftRight/UpDown: returns false when the
// player is driving a plane/heli or an RC plane/heli (TERAMATI).
static bool aimWeaponGate(CPed* ped) {
    CVehicle* veh = FindPlayerVehicle(-1, false);
    if (veh && !VehicleIsPassenger(veh, ped)) {
        if (vehType(veh) == 3 || vehType(veh) == 4)
            return false;
        void* remote = remoteVehicle();
        if (remote && (vehType(remote) == 3 || vehType(remote) == 4))
            return false;
    }
    if (HIDGetInputType() == 1) {
        CVehicle* v2 = FindPlayerVehicle(-1, false);
        if (v2 && (at<uint8>(v2, 0x4BA) & 2))
            return false;
    }
    return true;
}
static uint16 cameraMode() {
    return at<uint16>(g_theCamera + at<uint8>(g_theCamera, 0x5F) * 0x228,
                      0x186);
}

float CPad::AimWeaponLeftRight(CPed* ped, bool* flag) {
    if (DisablePlayerControls || !aimWeaponGate(ped))
        return 0;
    CVector2D vec(0, 0);
    int type = HIDGetInputType();
    if (type == 0 || type == 2) {
        if (!IsTouched(0xAF, &vec, 1))
            return 0;
        if (flag && !HIDIsPressed(0x1C, nullptr))
            *flag = true;
        return vec.x;
    }
    if (type != 1)
        return 0;
    if (HIDIsPressed(0x1C, nullptr))
        IsTouched(0xAF, &vec, 1);
    if (HIDIsPressed(0x24, nullptr) || HIDIsPressed(1, nullptr))
        vec.x += GetFreeAimAssistance(ped).x;
    uint16 mode = cameraMode();
    if ((mode == 0x41 || mode == 0x37) && HIDIsPressed(0x1E, nullptr))
        IsTouched(0xA7, &vec, 1);
    return vec.x * (static_cast<float>(setting(0x3F8)) / 100.0f + 0.3f);
}

CVector2D CPad::GetFreeAimAssistance(CPed* ped) {
    static CVector2D screenCoors; // 0xBC2CEC
    if (!ped)
        return CVector2D(0, 0);
    void* target = at<void*>(ped, 0x8E8);
    if (!target)
        return CVector2D(0, 0);
    const char* mat = at<const char*>(target, 0x18);
    CVector pos = mat ? at<const CVector>(mat, 0x30)
                      : at<const CVector>(target, 8);
    if ((at<uint8>(target, 0x5A) & 7) == 3) {
        CVector head(0, 0, 0), foot(0, 0, 0);
        PedGetHeadAndFootPositions(static_cast<CPed*>(target), head, foot,
                                   true);
        // head/foot results are discarded in the original (TERAMATI).
    }
    CVector screen(0, 0, 0);
    if (!SpriteCalcScreenCoors(pos, &screen, nullptr, nullptr, true, true)) {
        PedSetWeaponLockOnTarget(ped, nullptr);
        return CVector2D(0, 0);
    }
    screenCoors.x = screen.x;
    screenCoors.y = screen.y;
    float nx = screen.x / static_cast<float>(at<int>(g_rsGlobal, 8)) - 0.5f -
               0.025f;
    float ny = screen.y / static_cast<float>(at<int>(g_rsGlobal, 0xC)) -
               0.5f + 0.085f;
    if (std::fabs(nx) >= 0.1f) {
        PedSetWeaponLockOnTarget(ped, nullptr);
        return CVector2D(0, 0);
    }
    const char* pedMat = at<const char*>(ped, 0x18);
    const CVector& pedPos = pedMat ? at<const CVector>(pedMat, 0x30)
                                   : at<const CVector>(ped, 8);
    float dx = pos.x - pedPos.x, dy = pos.y - pedPos.y,
          dz = pos.z - pedPos.z;
    float dist2 = dx * dx + dy * dy + dz * dz;
    return CVector2D(nx * 512.0f, dist2 > 100.0f ? ny * 512.0f : 0);
}

int16 CPad::AimWeaponUpDown(CPed* ped, bool* flag) {
    if (DisablePlayerControls || !aimWeaponGate(ped))
        return 0;
    CVector2D vec(0, 0);
    int type = HIDGetInputType();
    if (type == 0 || type == 2) {
        if (!IsTouched(0xAF, &vec, 1))
            return 0;
        if (flag && !HIDIsPressed(0x1D, nullptr))
            *flag = true;
        float v = setting(0x268) != 0 ? vec.y : -vec.y;
        return static_cast<int16>(static_cast<int>(v));
    }
    if (type != 1)
        return 0;
    if (HIDIsPressed(0x1D, nullptr))
        IsTouched(0xAF, &vec, 1);
    if (HIDIsPressed(0x24, nullptr) || HIDIsPressed(1, nullptr)) {
        float assist = GetFreeAimAssistance(ped).y;
        vec.y += setting(0x268) != 0 ? -assist : assist;
    }
    uint16 mode = cameraMode();
    if ((mode == 0x41 || mode == 0x37) && HIDIsPressed(0x1F, nullptr))
        IsTouched(0xA7, &vec, 1);
    float v = setting(0x268) != 0 ? vec.y : -vec.y;
    return static_cast<int16>(static_cast<int>(
        v * (static_cast<float>(setting(0x420)) / 100.0f + 0.3f)));
}

void CPad::DebugFreeAim() {}

bool CPad::ConversationYesJustDown() {
    if (DisablePlayerControls)
        return false;
    void* w = g_widgets[157];
    if (w) {
        IsTouched(0x9D, nullptr, 1); // discarded (TERAMATI)
        if (at<uint8>(w, 0xA4))
            return true;
    }
    return IsReleased(0x6E, nullptr, 1);
}

bool CPad::ConversationNoJustDown() {
    if (DisablePlayerControls)
        return false;
    void* w = g_widgets[157];
    if (w) {
        IsTouched(0x9D, nullptr, 1);
        if (at<uint8>(w, 0xA5))
            return true;
    }
    return IsReleased(0x6F, nullptr, 1);
}

bool CPad::GetGroupControlForward(bool a, bool b) {
    if (DisablePlayerControls || g_drawingVitalStats || !a)
        return false;
    if (b)
        return IsTouched(0x6C, nullptr, 1);
    if (!IsTouched(0x6A, nullptr, 1))
        return false;
    HelpConditionSatisfied(0x10);
    if (FindPlayerPed(-1))
        PlayerPedClearWeaponTarget(FindPlayerPed(-1));
    return true;
}

bool CPad::GetGroupControlBack(bool a, bool b) {
    if (DisablePlayerControls || g_drawingVitalStats || !a)
        return false;
    return IsTouched(b ? 0x6D : 0x6B, nullptr, 1);
}

bool CPad::GroupControlForwardJustDown(bool a) {
    if (DisablePlayerControls || g_drawingVitalStats || !a)
        return false;
    return IsReleased(0x6C, nullptr, 1);
}

bool CPad::GroupControlBackJustDown(bool a) {
    if (DisablePlayerControls || g_drawingVitalStats || !a)
        return false;
    return IsReleased(0x6D, nullptr, 1);
}

char* CPad::EditString(char*, int32) { return nullptr; }

int32* CPad::EditCodesForControls(int32* codes, int32) {
    *codes = 0x420;
    for (int i = 0; i < 0xFF; i++) {
        int key = RsKeyToOSWKey(i);
        if (key != 100 && KeyboardPressed(key))
            *codes = i;
    }
    for (int j = 1; j <= 12; j++)
        if (KeyboardPressed(j))
            *codes = 0x3E8 + j;
    return codes;
}

bool CPad::UpdatePadsTillStable() { return true; }

bool CPad::GetEscapeJustDown() {
    if (at<int>(g_mobileMenu, 0x24) == 0 && !paused() &&
        at<void*>(g_mobileMenu, 0x30) == nullptr &&
        IsReleased(0xA1, nullptr, 1))
        return true;
    void* w = g_widgets[161];
    if (AnyWidgetsUsingAltBack()) {
        if (!w)
            return true;
        if (!WidgetGetEnabled(w))
            return false;
    }
    if (HIDIsReleased(0x11))
        return true;
    return KeyboardState(0) == 0;
}
