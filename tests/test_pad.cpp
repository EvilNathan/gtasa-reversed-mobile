// Host tests for CPad / CControllerState (source/game/Core/Pad.cpp).
// External game systems are stubbed below with controllable state;
// only Pad logic is exercised. Build:
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_pad.cpp
//       source/game/Core/Pad.cpp -o /tmp/test_pad
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Timer.h"
#include <cmath>
#include <cstdio>
#include <cstring>

__attribute__((used)) static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- stub state -----------------------------------------------------------
__attribute__((used)) static bool stub_touched[512];
__attribute__((used)) static bool stub_released[512];
__attribute__((used)) static bool stub_held[512];
__attribute__((used)) static bool stub_double[512];
__attribute__((used)) static CVector2D stub_touchVec;
__attribute__((used)) static int stub_inputType = 2;
__attribute__((used)) static bool stub_hidPressed[256];
__attribute__((used)) static float stub_hidValue = 0;
__attribute__((used)) static void* stub_ped = nullptr;
__attribute__((used)) static void* stub_veh = nullptr;
__attribute__((used)) static bool stub_lockOn = false, stub_freeAim = false;
__attribute__((used)) static bool stub_targeting = false, stub_firstPerson = false;
__attribute__((used)) static int stub_pointerButton = 0;
__attribute__((used)) static float stub_accel[3] = {0, 0, 0};
__attribute__((used)) static int stub_keyboard[512];
__attribute__((used)) static int stub_keyboardState = 1;
__attribute__((used)) static double stub_time = 0;

// Globals (asm-labelled storage).
alignas(16) __attribute__((used)) char g1[0x600] asm("_ZN14MobileSettings8settingsE");
alignas(16) __attribute__((used)) void* g2[256] asm("_ZN15CTouchInterface10m_pWidgetsE");
alignas(16) __attribute__((used)) char g3[0x1000] asm("TheCamera");
alignas(16) __attribute__((used)) char g4[0x40] asm("gMobileMenu");
alignas(16) __attribute__((used)) char g5[0x20] asm("RsGlobal");
alignas(16) __attribute__((used)) void* g6[0x40] asm("_ZN6CWorld7PlayersE");
__attribute__((used)) unsigned char g7 asm("_ZN12CCutsceneMgr10ms_runningE");
__attribute__((used)) unsigned char g8 asm("_ZN4CHud18bDrawingVitalStatsE");
__attribute__((used)) unsigned char g9 asm("_ZN6CRopes19PlayerControlsCraneE");
__attribute__((used)) void* g10 asm("_ZN11CTheScripts14pActiveScriptsE");
__attribute__((used)) int g11 asm("AllowMissionReplay");
alignas(16) __attribute__((used)) char g12[0x10] asm("ControlsManager");
alignas(16) __attribute__((used)) char g13[0x1000] asm("mod_HandlingManager");
alignas(16) __attribute__((used)) char g14[0x10] asm("TheText");
__attribute__((used)) void* g16[4] asm("_ZN4CHID11m_pInstanceE");
__attribute__((used)) int g17 asm("_ZN4CHID20currentInstanceIndexE");

// CTimer statics used by Pad.cpp.
uint32 CTimer::m_snTimeInMilliseconds;
float CTimer::ms_fTimeStep;
bool CTimer::m_UserPause;
bool CTimer::m_CodePause;
void CTimer::StartUserPause() {}
void CTimer::EndUserPause() {}

// Function stubs. Signatures mirror Pad.cpp's asm-labelled decls.
bool s_IsTouched(int id, CVector2D* v, int)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
bool s_IsTouched(int id, CVector2D* v, int) {
    if (v)
        *v = stub_touchVec;
    return id >= 0 && id < 512 && stub_touched[id];
}
bool s_IsReleased(int id, CVector2D* v, int)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
bool s_IsReleased(int id, CVector2D* v, int) {
    if (v)
        *v = stub_touchVec;
    return id >= 0 && id < 512 && stub_released[id];
}
bool s_IsHeldDown(int id, int)
    asm("_ZN15CTouchInterface10IsHeldDownENS_9WidgetIDsEi");
bool s_IsHeldDown(int id, int) { return stub_held[id & 511]; }
bool s_IsDoubleTapped(int id, bool, int)
    asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi");
bool s_IsDoubleTapped(int id, bool, int) { return stub_double[id & 511]; }
bool s_IsSwipedLeft(int, int)
    asm("_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi");
bool s_IsSwipedLeft(int, int) { return false; }
bool s_IsSwipedRight(int, int)
    asm("_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi");
bool s_IsSwipedRight(int, int) { return false; }
void s_ClearTapHistory(int)
    asm("_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE");
void s_ClearTapHistory(int) {}
int s_GetNumTouches() asm("_ZN15CTouchInterface13GetNumTouchesEv");
int s_GetNumTouches() { return 0; }
bool s_AnyAltBack() asm("_ZN15CTouchInterface22AnyWidgetsUsingAltBackEv");
bool s_AnyAltBack() { return false; }
bool s_WidgetEnabled(void* w) asm("_ZN7CWidget10GetEnabledEv");
bool s_WidgetEnabled(void* w) { return *static_cast<char*>(w) != 0; }
void s_Help(unsigned) asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");
void s_Help(unsigned) {}
bool s_Passes() asm("_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv");
bool s_Passes() { return false; }
void s_EnterCar(void*, int, int, bool, const CVector&, int)
    asm("_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori");
void s_EnterCar(void*, int, int, bool, const CVector&, int) {}

int s_InputType() asm("_ZN4CHID12GetInputTypeEv");
int s_InputType() { return stub_inputType; }
bool s_HIDPressed(int m, float* v) asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool s_HIDPressed(int m, float* v) {
    if (v)
        *v = stub_hidValue;
    return stub_hidPressed[m & 255];
}
bool s_HIDReleased(int m) asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool s_HIDReleased(int m) { return stub_hidPressed[m & 255]; }
bool s_Implements(int) asm("_ZN4CHID10ImplementsE10HIDMapping");
bool s_Implements(int) { return false; }
bool s_Analog(int) asm("_ZN4CHID15MappingIsAnalogE10HIDMapping");
bool s_Analog(int) { return false; }
bool s_Pos(int) asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
bool s_Pos(int) { return false; }
bool s_Neg(int) asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
bool s_Neg(int) { return false; }
bool s_Hack() asm("_ZN4CHID27Use360ClassicVitalStatsHackEv");
bool s_Hack() { return false; }
int s_ButtonID(void*, int) asm("_ZN12CHIDJoystick11GetButtonIDE10HIDMapping");
int s_ButtonID(void*, int b) { return b; }

bool s_LockOn() asm("_ZN14MobileSettings12IsLockOnModeEv");
bool s_LockOn() { return stub_lockOn; }
bool s_FreeAim() asm("_ZN14MobileSettings13IsFreeAimModeEv");
bool s_FreeAim() { return stub_freeAim; }
void s_SaveSettings() asm("_Z17Menu_SaveSettingsv");
void s_SaveSettings() {}
void s_ClearSim(void*)
    asm("_ZN24CControllerConfigManager27ClearSimButtonPressCheckersEv");
void s_ClearSim(void*) {}
void s_AffectKey(void*)
    asm("_ZN24CControllerConfigManager21AffectPadFromKeyBoardEv");
void s_AffectKey(void*) {}
void s_AffectMouse(void*)
    asm("_ZN24CControllerConfigManager18AffectPadFromMouseEv");
void s_AffectMouse(void*) {}

bool s_FirstPerson(void*) asm("_ZN7CCamera24Using1stPersonWeaponModeEv");
bool s_FirstPerson(void*) { return stub_firstPerson; }
bool s_Targeting(void*) asm("_ZN7CCamera17IsTargetingActiveEv");
bool s_Targeting(void*) { return stub_targeting; }
bool s_MouseCam(void*) asm("_ZN4CCam22Using3rdPersonMouseCamEv");
bool s_MouseCam(void*) { return true; }
void s_SetWeaponMode(void*, short, short, short)
    asm("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
void s_SetWeaponMode(void*, short, short, short) {}
void s_FindTarget(void*, float, CVector, CVector& a, CVector& b)
    asm("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
void s_FindTarget(void*, float, CVector, CVector& a, CVector& b) {
    a = CVector(0, 0, 0);
    b = CVector(1, 0, 0);
}

void* s_FindPed(int) asm("_Z13FindPlayerPedi");
void* s_FindPed(int) { return stub_ped; }
void* s_FindVeh(int, bool) asm("_Z17FindPlayerVehicleib");
void* s_FindVeh(int, bool) { return stub_veh; }
bool s_IsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool s_IsDriver(const void*, const void*) { return true; }
bool s_IsPassenger(const void*, const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
bool s_IsPassenger(const void*, const void*) { return false; }
CVector s_GetSpeed(void*, CVector) asm("_ZN9CPhysical8GetSpeedE7CVector");
CVector s_GetSpeed(void*, CVector) { return CVector(0, 0, 0); }
void* s_TaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* s_TaskJetPack(const void*) { return nullptr; }
void* s_TaskSwim(const void*) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* s_TaskSwim(const void*) { return nullptr; }
bool s_Parachute(const void*)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
bool s_Parachute(const void*) { return false; }
void* s_FindTask(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* s_FindTask(const void*, int) { return nullptr; }
int s_WeaponSkill(void*) asm("_ZN4CPed14GetWeaponSkillEv");
int s_WeaponSkill(void*) { return 0; }
void s_BonePos(void*, CVector& out, unsigned, bool)
    asm("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
void s_BonePos(void*, CVector& out, unsigned, bool) { out = CVector(0, 0, 0); }
void s_LockOnTarget(void*, void*) asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
void s_LockOnTarget(void*, void*) {}
void s_HeadFoot(void*, CVector&, CVector&, bool)
    asm("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b");
void s_HeadFoot(void*, CVector&, CVector&, bool) {}
void s_SetWanted(void*, int) asm("_ZN10CPlayerPed14SetWantedLevelEi");
void s_SetWanted(void*, int) {}
void s_ClearTarget(void*) asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void s_ClearTarget(void*) {}
__attribute__((used)) static char stub_weaponInfo[0x20];
void* s_WeaponInfo(int, signed char)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* s_WeaponInfo(int, signed char) { return stub_weaponInfo; }
bool s_LineOfSight(const CVector&, const CVector&, void*, void**, bool, bool,
                   bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
bool s_LineOfSight(const CVector&, const CVector&, void*, void**, bool, bool,
                   bool, bool, bool, bool, bool, bool) {
    return false;
}
bool s_ScreenCoors(const CVector&, CVector* out, float*, float*, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
bool s_ScreenCoors(const CVector&, CVector* out, float*, float*, bool, bool) {
    *out = CVector(400, 300, 0);
    return true;
}

void s_SaveGame(int, char*) asm("_Z16SaveGameForPause10eSaveTypesPc");
void s_SaveGame(int, char*) {}
void s_RequestModel(int, int) asm("_ZN10CStreaming12RequestModelEii");
void s_RequestModel(int, int) {}
void s_LoadModels(bool) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void s_LoadModels(bool) {}
__attribute__((used)) static char stub_car[0x20];
void* s_CreateCar(int, CVector, unsigned char)
    asm("_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh");
void* s_CreateCar(int, CVector, unsigned char) { return stub_car; }
void s_RotateZ(void*, float) asm("_ZN7CMatrix14SetRotateZOnlyEf");
void s_RotateZ(void*, float) {}
bool s_GangWar() asm("_ZN9CGangWars14GangWarGoingOnEv");
bool s_GangWar() { return false; }
void s_MaxWanted(int) asm("_ZN7CWanted21SetMaximumWantedLevelEi");
void s_MaxWanted(int) {}
__attribute__((used)) static unsigned short stub_gxt[2] = {0, 0};
const unsigned short* s_TextGet(void*, const char*)
    asm("_ZN5CText3GetEPKc");
const unsigned short* s_TextGet(void*, const char*) { return stub_gxt; }
void s_HelpMsg(const char*, const unsigned short*, bool, bool, bool, unsigned)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void s_HelpMsg(const char*, const unsigned short*, bool, bool, bool,
               unsigned) {}
void s_Brief(const char*, const unsigned short*, int, int, int, int, int, int,
             const unsigned short*)
    asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_");
void s_Brief(const char*, const unsigned short*, int, int, int, int, int, int,
             const unsigned short*) {}

int s_PointerButton(int, int) asm("_Z20LIB_PointerGetButtonii");
int s_PointerButton(int, int) { return stub_pointerButton; }
void s_PointerCoords(int, int* x, int* y, float*)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void s_PointerCoords(int, int* x, int* y, float*) { *x = *y = 0; }
void s_PointerLock(bool) asm("_Z14OS_PointerLockb");
void s_PointerLock(bool) {}
void s_Accel(float* x, float* y, float* z)
    asm("_Z23OS_GamepadAccelerometerPfS_S_");
void s_Accel(float* x, float* y, float* z) {
    *x = stub_accel[0];
    *y = stub_accel[1];
    *z = stub_accel[2];
}
double s_Time() asm("_Z15OS_TimeAccuratev");
double s_Time() { return stub_time; }
int s_KeyboardPressed(int k) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
int s_KeyboardPressed(int k) { return k >= 0 && k < 512 && stub_keyboard[k]; }
int s_KeyboardState(int) asm("_Z17LIB_KeyboardState13OSKeyboardKey");
int s_KeyboardState(int) { return stub_keyboardState; }
int s_RsKey(int k) asm("_Z13RsKeyToOSWKey10RsKeyCodes");
int s_RsKey(int k) { return k; }
void s_CapturePad(unsigned) asm("_Z10CapturePadj");
void s_CapturePad(unsigned) {}

__attribute__((used)) static void resetStubs() {
    std::memset(stub_touched, 0, sizeof(stub_touched));
    std::memset(stub_released, 0, sizeof(stub_released));
    std::memset(stub_held, 0, sizeof(stub_held));
    std::memset(stub_double, 0, sizeof(stub_double));
    std::memset(stub_hidPressed, 0, sizeof(stub_hidPressed));
    std::memset(stub_keyboard, 0, sizeof(stub_keyboard));
    std::memset(g1, 0, sizeof(g1));
    std::memset(g2, 0, sizeof(g2));
    std::memset(g3, 0, sizeof(g3));
    std::memset(g4, 0, sizeof(g4));
    std::memset(g6, 0, sizeof(g6));
    g7 = g8 = g9 = 0;
    g10 = nullptr;
    g11 = 0;
    stub_inputType = 2;
    stub_ped = stub_veh = nullptr;
    stub_lockOn = stub_freeAim = stub_targeting = stub_firstPerson = false;
    stub_pointerButton = 0;
    stub_accel[0] = stub_accel[1] = stub_accel[2] = 0;
    stub_keyboardState = 1;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::ms_fTimeStep = 1.0f;
    CTimer::m_UserPause = CTimer::m_CodePause = false;
    *reinterpret_cast<int*>(g5 + 8) = 800;
    *reinterpret_cast<int*>(g5 + 0xC) = 600;
    CPad::Initialise();
}

int main() {
    // Layout is enforced by VALIDATE_* in the header.
    CHECK(sizeof(CPad) == 0x158);
    CHECK(sizeof(CControllerState) == 0x30);

    resetStubs();
    CHECK(Pads[0].currentPadId == 0);
    CHECK(Pads[1].currentPadId == 1);
    CHECK(CPad::GetPad(1) == &Pads[1]);

    // Initialise keeps the quirk fields.
    Pads[0].bHasCheated = 1;
    Pads[0].bTrainPassenger = 1;
    Pads[0].DisablePlayerControls = 5;
    CPad::Initialise();
    CHECK(Pads[0].bHasCheated == 1);
    CHECK(Pads[0].bTrainPassenger == 1);
    CHECK(Pads[0].DisablePlayerControls == 0);

    // CControllerState::CheckForInput ignores m_b* fields.
    CControllerState cs;
    cs.Clear();
    CHECK(!cs.CheckForInput());
    cs.m_bPedWalk = 255;
    CHECK(!cs.CheckForInput());
    cs.ButtonCross = 1;
    CHECK(cs.CheckForInput());

    // Reconcile: buttons OR to 255, stick sign cancel / max magnitude,
    // DPad-vs-stick cancel from first input only.
    CControllerState a, b;
    a.Clear();
    b.Clear();
    a.ButtonCross = 10;
    a.LeftStickX = 100;
    b.LeftStickX = -50;
    a.LeftStickY = -30;
    b.LeftStickY = -80;
    a.DPadUp = 255;
    a.LeftStickY = 40; // DPadUp + stick down in a -> cancel Y + DPad
    CControllerState r = Pads[0].ReconcileTwoControllersInput(a, b);
    CHECK(r.ButtonCross == 255);
    CHECK(r.LeftStickX == 0);
    CHECK(r.LeftStickY == 0);
    CHECK(r.DPadUp == 0);

    // Clear: clearPhase clears Phase, keeps cheated block.
    resetStubs();
    Pads[0].Phase = 3;
    Pads[0].bHasCheated = 1;
    Pads[0].DisablePlayerControls = 2;
    Pads[0].Clear(true, true);
    CHECK(Pads[0].Phase == 0);
    CHECK(Pads[0].bHasCheated == 1);
    CHECK(Pads[0].DisablePlayerControls == 0);
    Pads[0].Clear(false, false);
    CHECK(Pads[0].Phase == 0);
    CHECK(Pads[0].bHasCheated == 0);

    // StartShake: vibration setting gate, halving, freq 0 clears.
    resetStubs();
    Pads[0].StartShake(100, 5, 0);
    CHECK(Pads[0].ShakeDur == 0);
    *reinterpret_cast<int*>(g1 + 0x498) = 1;
    Pads[0].StartShake(100, 5, 500);
    CHECK(Pads[0].ShakeDur == 50);
    CHECK(Pads[0].ShakeFreq == 5);
    CHECK(Pads[0].NoShakeBeforeThis == 1500);
    Pads[0].StartShake(200, 3, 0); // blocked: freq lower, still in delay
    CHECK(Pads[0].ShakeDur == 50);
    Pads[0].StartShake(0, 0, 0);
    CHECK(Pads[0].ShakeDur == 0 && Pads[0].ShakeFreq == 0);

    // Steering: mode 1 buttons, clamp, gamepad-centred quirk.
    resetStubs();
    *reinterpret_cast<int*>(g1 + 0x88) = 1;
    stub_touched[6] = true;
    CHECK(Pads[0].GetSteeringLeftRight() == 128);
    stub_touched[6] = false;
    stub_touched[5] = true;
    CHECK(Pads[0].GetSteeringLeftRight() == -128);
    stub_inputType = 0;
    // Centred stick keeps the touch result; non-centred
    // LeftStickX (zero-extended) overrides it.
    CHECK(Pads[0].GetSteeringLeftRight() == -128);
    Pads[0].NewState.LeftStickX = 10;
    CHECK(Pads[0].GetSteeringLeftRight() == 10);
    Pads[0].DisablePlayerControls = 1;
    CHECK(Pads[0].GetSteeringLeftRight() == 0);

    // Simple getters through touch stubs.
    resetStubs();
    stub_touched[1] = true;
    CHECK(Pads[0].GetMeleeAttack() == 1);
    stub_released[0x19] = true;
    CHECK(Pads[0].UseBomb());
    CHECK(!Pads[0].UseRocket());
    stub_released[0x12] = true;
    CHECK(Pads[0].CinemaCamera() == 128);
    Pads[0].bRhythm = 1;
    CHECK(Pads[0].GetNitroFired() == 0);

    // Weapon categories (attack-button weapon types).
    static char ped[0x1000];
    std::memset(ped, 0, sizeof(ped));
    *reinterpret_cast<int*>(ped + 0x718) = 0;
    *reinterpret_cast<int*>(ped + 0x730) = 16; // category 1
    CHECK(CPad::WeaponUsesAttackButton(reinterpret_cast<CPed*>(ped)) == 1);
    *reinterpret_cast<int*>(ped + 0x730) = 40; // category 2
    CHECK(CPad::WeaponUsesAttackButton(reinterpret_cast<CPed*>(ped)) == 2);
    *reinterpret_cast<int*>(ped + 0x730) = 0;
    CHECK(CPad::WeaponUsesAttackButton(reinterpret_cast<CPed*>(ped)) == 0);
    CHECK(CPad::WeaponUsesAttackButton(nullptr) == 0);

    // EditCodesForControls / EditString / UpdatePadsTillStable.
    int32 codes = 0;
    CHECK(CPad::EditCodesForControls(&codes, 1) == &codes);
    CHECK(codes == 0x420);
    stub_keyboard[65] = 1;
    CPad::EditCodesForControls(&codes, 1);
    CHECK(codes == 65);
    stub_keyboard[3] = 1;
    CPad::EditCodesForControls(&codes, 1);
    CHECK(codes == 0x3EB);
    CHECK(CPad::EditString(nullptr, 0) == nullptr);
    CHECK(CPad::UpdatePadsTillStable());

    // UpdateMouse: pointer button + delta -> LastTimeTouched.
    resetStubs();
    stub_pointerButton = 2; // (2|1)==3
    CPad::vecMouseDelta = CVector2D(3, 4);
    Pads[0].LastTimeTouched = 0;
    Pads[0].UpdateMouse();
    CHECK(CPad::NewMouseControllerState.m_bLeftButton == 1);
    CHECK(CPad::NewMouseControllerState.m_AmountMoved.x == 3);
    CHECK(Pads[0].LastTimeTouched == 1000);

    // LookAround uses Pads[0] even when called on Pads[1].
    resetStubs();
    Pads[0].NewState.RightStickX = 120;
    CHECK(Pads[1].LookAroundLeftRight() == 70); // not held: 120-100+50
    stub_held[0xAF] = true;
    CHECK(Pads[1].LookAroundLeftRight() == 35); // held: (120-50)/2

    if (failures == 0)
        std::printf("test_pad: all checks passed\n");
    return failures ? 1 : 0;
}
