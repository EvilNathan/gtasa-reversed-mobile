// Host tests for Script12Free (Control/script12.cpp, 5
// functions: the 2200/2300/2400 opcode handlers plus
// IsVecIn{2,3}dAngledArea; reversed, NOT device-verified).
// Stub practice follows tests/test_script_free.cpp: weak
// out-of-line stubs for external symbols, strong typed stubs
// where the test drives behaviour, data symbols defined here
// with their original mangled names. No libc/libm/std::/new/
// delete/vtable/typeinfo stubs: sinf/cosf/sqrtf/strcpy etc.
// are the real ones. The generated section (data storage +
// weak inert stubs for the remaining externals) is inlined
// below so the file is self-contained.

#undef NDEBUG
#include "../source/game/Core/Script12Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static std::vector<std::string> log_;
static void Log(const std::string& name) { log_.push_back(name); }
static bool LogHas(const char* sub) {
    for (auto& s : log_)
        if (s.find(sub) != std::string::npos)
            return true;
    return false;
}
static long ctlGeneric;

// ---- controllable stub state ----
static std::vector<int32> ctlParams;
static std::size_t ctlParamCursor;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static std::vector<int32> stored;
static int32 compareResult;
static char varSlots[4][64];
static int varIdx;
static std::vector<int32> ctlVarArgs;
static int32 ctlPeek;
static float ctlAngle;
static float ctlDrawArgs[8];
static void* ctlOutEffect;
static void* ctlOutEntity;
static void* ctlEffectInUse;
static void* ctlEventSeen;
static int32 ctlGiveHandle, ctlGiveType;
static void* ctlGiveTask;
static bool ctlPedDead;
static void* ctlGroup;
static bool ctlIsPlayer;
static int32 ctlSay;
static int32 ctlTalking;
static char ctlMenuTitle[64];
static float ctlMenuFloats[3];
static int32 ctlMenuType;
static int32 ctlEntryIndex;
static int32 ctlExtraColour;
static int32 ctlActual;
static std::vector<int32> ctlActualQueue;
static int32 ctlNewRef;
static int32 ctlCopy;
static int32 ctlStat;
static float ctlStatValue;
static int32 ctlPickupModel, ctlPickupType;
static float ctlPickupZ;
static float ctlGroundZ;
static int16 ctlFindCount;
static void* ctlFindEntities[16];
static int32 ctlFindModel;
static bool ctlWaterFound;
static float ctlWater;
static float ctlFxMult[7];
static float ctlParticleFloats[4];
alignas(16) static char ctlPadBuf[1024];
static int32 ctlUpgrade[32];
static int32 ctlRepl[32];
static bool ctlLaw;
static int32 ctlAppearance;
static bool ctlCanDelete;
static void* ctlPassenger;
static int32 ctlRemap;
static float ctlOffset;
static int32 ctlCarModel;
static void* ctlTaskSecondary;
static int32 ctlFacialArgs[4];
static void* ctlDropPed;
static bool ctlDropFlag;
static void* ctlPlayerPed;
static CVector ctlCentre;
static void* ctlPedUsing;
static int32 ctlProper;
static bool ctlProperIdentity;
static void* ctlStartedScript;
static bool ctlBought;
static int32 ctlBeat;
static bool ctlDamaged;
static int32 ctlDep;
static int32 ctlGarage;
static int32 ctlZone;
static char ctlZoneName[32];
static int32 ctlAnimBlock;
static bool ctlSkip;
static bool ctlConv;
static int32 ctlNode;
static int32 ctlDoorStatus;
static int32 ctlDoorStatusDoor;
static float ctlDoorOpen;
static float ctlBloodAmount;
static float ctlSparksMag;
static CVector ctlAttachOff, ctlAttachRot;
static bool ctlSkipBool;
static int32 ctlCount;
static void* ctlMember;
static int32 ctlRemoveN;
static void* ctlSwim;
static int32 ctlQueued;
static bool ctlBrain;
static int32 ctlMaxGroup;
static int32 ctlKey;
static CVector ctlSetCharPos;
static bool ctlSetCharA, ctlSetCharB;
static int32 ctlPickUpId;
static int32 ctlAngledId;

// ---- generated data-symbol storage ----
alignas(16) char g_audioEngine[4096] asm("AudioEngine");
alignas(16) char g_hudColour[256] asm("HudColour");
uint16 g_miHorseshoe asm("MI_HORSESHOE");
uint16 g_miOyster asm("MI_OYSTER");
uint16 g_miCamera asm("MI_PICKUP_CAMERA");
alignas(16) char g_rsGlobal[256] asm("RsGlobal");
int32 g_scriptParams[64] asm("ScriptParams");
alignas(16) char g_theCamera[8192] asm("TheCamera");
alignas(16) char g_thePaths[4096] asm("ThePaths");
alignas(16) char g_data9[131072] asm("_ZN10CGameLogic24bPenaltyForDeathAppliesE");
alignas(16) char g_data10[131072] asm("_ZN10CGameLogic25bPenaltyForArrestAppliesE");
void* g_modelInfoPtrs[4096] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char g_pedGroups[65536] asm("_ZN10CPedGroups9ms_groupsE");
alignas(16) char g_infoForModel[131072] asm("_ZN10CStreaming16ms_aInfoForModelE");
int32 g_totalMissionPeds asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
alignas(16) char g_loadedCars[4096] asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
uint8 g_dontCops asm("_ZN11CPopulation23m_bDontCreateRandomCopsE");
alignas(16) char g_data17[131072] asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
uint8 g_onlyGang asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
alignas(16) char g_data19[131072] asm("_ZN11CTagManager12ms_numTaggedE");
uint16 g_msgWidth asm("_ZN11CTheScripts12MessageWidthE");
void* g_pIdleScripts asm("_ZN11CTheScripts12pIdleScriptsE");
uint16 g_msgCentre asm("_ZN11CTheScripts13MessageCentreE");
alignas(16) char g_missionCleanUp[4096] asm("_ZN11CTheScripts13MissionCleanUpE");
int32 g_bDrawCrossHair asm("_ZN11CTheScripts14bDrawCrossHairE");
void* g_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
alignas(16) char g_introRectangles[65536] asm("_ZN11CTheScripts15IntroRectanglesE");
alignas(16) char g_streamedScripts[65536] asm("_ZN11CTheScripts15StreamedScriptsE");
alignas(16) char g_usedObjects[65536] asm("_ZN11CTheScripts15UsedObjectArrayE");
alignas(16) char g_scriptsForBrains[4096] asm("_ZN11CTheScripts16ScriptsForBrainsE");
uint8 g_craneLower asm("_ZN11CTheScripts17bEnableCraneLowerE");
uint8 g_craneRaise asm("_ZN11CTheScripts17bEnableCraneRaiseE");
int32 g_forceCarModel asm("_ZN11CTheScripts19ForceRandomCarModelE");
uint8 g_craneRelease asm("_ZN11CTheScripts19bEnableCraneReleaseE");
uint8 g_miniGame asm("_ZN11CTheScripts19bMiniGameInProgressE");
alignas(16) char g_checkpointArray[65536] asm("_ZN11CTheScripts21ScriptCheckpointArrayE");
alignas(16) char g_resourceManager[4096] asm("_ZN11CTheScripts21ScriptResourceManagerE");
uint8 g_msgFormatting asm("_ZN11CTheScripts21bUseMessageFormattingE");
alignas(16) char g_searchLightArray[65536] asm("_ZN11CTheScripts22ScriptSearchLightArrayE");
uint8 g_hideBlips asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
alignas(16) char g_effectArray[65536] asm("_ZN11CTheScripts23ScriptEffectSystemArrayE");
uint8 g_radarBlip asm("_ZN11CTheScripts24RadarShowBlipOnAllLevelsE");
uint8 g_addNextBrief asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
uint8 g_displayHelp asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
uint16 g_numIntroRectangles asm("_ZN11CTheScripts34NumberOfIntroRectanglesThisFrameE");
uint8 g_dbgFlag asm("_ZN11CTheScripts7DbgFlagE");
alignas(16) char g_data46[131072] asm("_ZN12CCutsceneMgr16ms_cutsceneOffsetE");
uint8 g_nightVision asm("_ZN12CPostEffects14m_bNightVisionE");
float g_gunShotRange asm("_ZN13CEventGunShot29ms_fGunShotSenseRangeForRiot2E");
void* g_widgets[256] asm("_ZN15CTouchInterface10m_pWidgetsE");
alignas(16) char g_data50[131072] asm("_ZN17CEntryExitManager12ms_bDisabledE");
void* g_entryExitPoolPtr asm("_ZN17CEntryExitManager17mp_poolEntryExitsE");
alignas(16) char g_data52[131072] asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");
void* g_pPedDecisionTypes asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
uint8 g_dontDisplayArea asm("_ZN4CHud26bScriptDontDisplayAreaNameE");
uint8 g_dontDisplayVehicle asm("_ZN4CHud29bScriptDontDisplayVehicleNameE");
void* g_pedPoolPtr asm("_ZN6CPools12ms_pPedPoolE");
void* g_objectPoolPtr asm("_ZN6CPools15ms_pObjectPoolE");
void* g_vehiclePoolPtr asm("_ZN6CPools16ms_pVehiclePoolE");
alignas(16) char g_data59[131072] asm("_ZN6CStats16bShowUpdateStatsE");
uint32 g_timerMs asm("_ZN6CTimer25m_snTimeInMillisecondsE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
alignas(16) char g_players[8192] asm("_ZN6CWorld7PlayersE");
alignas(16) char g_garages[131072] asm("_ZN8CGarages8aGaragesE");
alignas(16) char g_data64[131072] asm("_ZN8CRestart24ExtraHospitalRestartCoorsE");
alignas(16) char g_data65[131072] asm("_ZN8CRestart25ExtraHospitalRestartRadiusE");
alignas(16) char g_data66[131072] asm("_ZN8CRestart26ExtraHospitalRestartHeadingE");
alignas(16) char g_data67[131072] asm("_ZN8CRestart29ExtraPoliceStationRestartCoorsE");
alignas(16) char g_data68[131072] asm("_ZN8CRestart30ExtraPoliceStationRestartRadiusE");
alignas(16) char g_data69[131072] asm("_ZN8CRestart31ExtraPoliceStationRestartHeadingE");
alignas(16) char g_data70[131072] asm("_ZN9CGangWars16bTrainingMissionE");
alignas(16) char g_data71[131072] asm("_ZN9CGangWars19ZoneInfoForTrainingE");
alignas(16) char g_data72[131072] asm("_ZN9CGangWars30TerritoryUnderControlPercentageE");
uint8 g_canTriggerGangWar asm("_ZN9CGangWars33bCanTriggerGangWarWhenOnAMissionE");
alignas(16) char g_data74[131072] asm("_ZN9CPopCycle17m_nCurrentZoneTypeE");
alignas(16) char g_zoneInfos[65536] asm("_ZN9CTheZones13ZoneInfoArrayE");
alignas(16) char g_navZones[65536] asm("_ZN9CTheZones19NavigationZoneArrayE");
alignas(16) char g_data77[131072] asm("gFireManager");
alignas(16) char g_fxObj[4096] asm("g_fx");
alignas(16) char g_data79[131072] asm("g_fxMan");
alignas(16) char g_handling[131072] asm("mod_HandlingManager");

// ---- generated weak inert stubs (log + ctlGeneric) ----
__attribute__((weak)) long stubGen0(...) asm("_ZN10C3dMarkers11ForceRenderEh");
__attribute__((weak)) long stubGen0(...) { Log("C3dMarkers::ForceRender(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen1(...) asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
__attribute__((weak)) long stubGen1(...) { Log("CExplosion::AddExplosion(CEntity*, CEntity*, eExplosionType, CVector, unsigned int, unsigned char, float, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen2(...) asm("_ZN10CGameLogic17ForceDeathRestartEv");
__attribute__((weak)) long stubGen2(...) { Log("CGameLogic::ForceDeathRestart()"); return ctlGeneric; }
__attribute__((weak)) long stubGen3(...) asm("_ZN10CGameLogic26ResetStuffUponResurrectionEv");
__attribute__((weak)) long stubGen3(...) { Log("CGameLogic::ResetStuffUponResurrection()"); return ctlGeneric; }
__attribute__((weak)) long stubGen4(...) asm("_ZN10CGameLogic9ClearSkipEb");
__attribute__((weak)) long stubGen4(...) { Log("CGameLogic::ClearSkip(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen5(...) asm("_ZN10CStreaming11RemoveModelEi");
__attribute__((weak)) long stubGen5(...) { Log("CStreaming::RemoveModel(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen6(...) asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) long stubGen6(...) { Log("CStreaming::RequestModel(int, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen7(...) asm("_ZN10CStreaming28SetMissionDoesntRequireModelEi");
__attribute__((weak)) long stubGen7(...) { Log("CStreaming::SetMissionDoesntRequireModel(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen8(...) asm("_ZN11CAudioZones15SwitchAudioZoneEPcb");
__attribute__((weak)) long stubGen8(...) { Log("CAudioZones::SwitchAudioZone(char*, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen9(...) asm("_ZN11CAutomobile13SetDoorDamageE6eDoorsb");
__attribute__((weak)) long stubGen9(...) { Log("CAutomobile::SetDoorDamage(eDoors, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen10(...) asm("_ZN11CAutomobile21UpdateMovingCollisionEf");
__attribute__((weak)) long stubGen10(...) { Log("CAutomobile::UpdateMovingCollision(float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen11(...) asm("_ZN11CMenuSystem10InsertMenuEhhPcS0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_S0_");
__attribute__((weak)) long stubGen11(...) { Log("CMenuSystem::InsertMenu(unsigned char, unsigned char, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*, char*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen12(...) asm("_ZN11CMenuSystem13SwitchOffMenuEh");
__attribute__((weak)) long stubGen12(...) { Log("CMenuSystem::SwitchOffMenu(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen13(...) asm("_ZN11CMenuSystem14CheckForAcceptEh");
__attribute__((weak)) long stubGen13(...) { Log("CMenuSystem::CheckForAccept(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen14(...) asm("_ZN11CMenuSystem15ActivateOneItemEhhh");
__attribute__((weak)) long stubGen14(...) { Log("CMenuSystem::ActivateOneItem(unsigned char, unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen15(...) asm("_ZN11CMenuSystem16CheckForSelectedEh");
__attribute__((weak)) long stubGen15(...) { Log("CMenuSystem::CheckForSelected(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen16(...) asm("_ZN11CMenuSystem17SetActiveMenuItemEha");
__attribute__((weak)) long stubGen16(...) { Log("CMenuSystem::SetActiveMenuItem(unsigned char, signed char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen17(...) asm("_ZN11CMenuSystem20SetColumnOrientationEhhh");
__attribute__((weak)) long stubGen17(...) { Log("CMenuSystem::SetColumnOrientation(unsigned char, unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen18(...) asm("_ZN11CMenuSystem27InsertOneMenuItemWithNumberEhhhPcii");
__attribute__((weak)) long stubGen18(...) { Log("CMenuSystem::InsertOneMenuItemWithNumber(unsigned char, unsigned char, unsigned char, char*, int, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen19(...) asm("_ZN11CWaterLevel9SyncWaterEv");
__attribute__((weak)) long stubGen19(...) { Log("CWaterLevel::SyncWater()"); return ctlGeneric; }
__attribute__((weak)) long stubGen20(...) asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
__attribute__((weak)) long stubGen20(...) { Log("FxManager_c::DestroyFxSystem(FxSystem_c*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen21(...) asm("_ZN12CAudioEngine13StopBeatTrackEv");
__attribute__((weak)) long stubGen21(...) { Log("CAudioEngine::StopBeatTrack()"); return ctlGeneric; }
__attribute__((weak)) long stubGen22(...) asm("_ZN12CAudioEngine14PauseBeatTrackEh");
__attribute__((weak)) long stubGen22(...) { Log("CAudioEngine::PauseBeatTrack(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen23(...) asm("_ZN12CAudioEngine16PreloadBeatTrackEs");
__attribute__((weak)) long stubGen23(...) { Log("CAudioEngine::PreloadBeatTrack(short)"); return ctlGeneric; }
__attribute__((weak)) long stubGen24(...) asm("_ZN12CAudioEngine22PlayPreloadedBeatTrackEh");
__attribute__((weak)) long stubGen24(...) { Log("CAudioEngine::PlayPreloadedBeatTrack(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen25(...) asm("_ZN12CAudioEngine23AttachMissionAudioToPedEhP4CPed");
__attribute__((weak)) long stubGen25(...) { Log("CAudioEngine::AttachMissionAudioToPed(unsigned char, CPed*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen26(...) asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP7CObject");
__attribute__((weak)) long stubGen26(...) { Log("CAudioEngine::ReportMissionAudioEvent(unsigned short, CObject*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen27(...) asm("_ZN12CAudioEngine23ReportMissionAudioEventEtR7CVector");
__attribute__((weak)) long stubGen27(...) { Log("CAudioEngine::ReportMissionAudioEvent(unsigned short, CVector&)"); return ctlGeneric; }
__attribute__((weak)) long stubGen28(...) asm("_ZN12CAudioEngine26AttachMissionAudioToObjectEhP7CObject");
__attribute__((weak)) long stubGen28(...) { Log("CAudioEngine::AttachMissionAudioToObject(unsigned char, CObject*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen29(...) asm("_ZN12CCheckpoints10SetHeadingEjf");
__attribute__((weak)) long stubGen29(...) { Log("CCheckpoints::SetHeading(unsigned int, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen30(...) asm("_ZN12CCutsceneMgr20AppendToNextCutsceneEPKcS1_");
__attribute__((weak)) long stubGen30(...) { Log("CCutsceneMgr::AppendToNextCutscene(char const*, char const*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen31(...) asm("_ZN12CFireManager15ExtinguishPointE7CVectorf");
__attribute__((weak)) long stubGen31(...) { Log("CFireManager::ExtinguishPoint(CVector, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen32(...) asm("_ZN12CFireManager23ClearAllScriptFireFlagsEv");
__attribute__((weak)) long stubGen32(...) { Log("CFireManager::ClearAllScriptFireFlags()"); return ctlGeneric; }
__attribute__((weak)) long stubGen33(...) asm("_ZN12CPostEffects22ScriptHeatHazeFXSwitchEb");
__attribute__((weak)) long stubGen33(...) { Log("CPostEffects::ScriptHeatHazeFXSwitch(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen34(...) asm("_ZN12CPostEffects23ScriptNightVisionSwitchEb");
__attribute__((weak)) long stubGen34(...) { Log("CPostEffects::ScriptNightVisionSwitch(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen35(...) asm("_ZN12CPostEffects26ScriptDarknessFilterSwitchEbi");
__attribute__((weak)) long stubGen35(...) { Log("CPostEffects::ScriptDarknessFilterSwitch(bool, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen36(...) asm("_ZN12CPostEffects26ScriptInfraredVisionSwitchEb");
__attribute__((weak)) long stubGen36(...) { Log("CPostEffects::ScriptInfraredVisionSwitch(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen37(...) asm("_ZN14CConversations18EnableConversationEP4CPedb");
__attribute__((weak)) long stubGen37(...) { Log("CConversations::EnableConversation(CPed*, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen38(...) asm("_ZN14CConversations21SetUpConversationNodeEPcS0_S0_iii");
__attribute__((weak)) long stubGen38(...) { Log("CConversations::SetUpConversationNode(char*, char*, char*, int, int, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen39(...) asm("_ZN14CConversations24RemoveConversationForPedEP4CPed");
__attribute__((weak)) long stubGen39(...) { Log("CConversations::RemoveConversationForPed(CPed*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen40(...) asm("_ZN17CEntryExitManager16SetEntryExitFlagEPKcjb");
__attribute__((weak)) long stubGen40(...) { Log("CEntryExitManager::SetEntryExitFlag(char const*, unsigned int, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen41(...) asm("_ZN17CEntryExitManager25SetEntryExitFlagWithIndexEijb");
__attribute__((weak)) long stubGen41(...) { Log("CEntryExitManager::SetEntryExitFlagWithIndex(int, unsigned int, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen42(...) asm("_ZN17CScriptsForBrains17AddNewScriptBrainEsstaaf");
__attribute__((weak)) long stubGen42(...) { Log("CScriptsForBrains::AddNewScriptBrain(short, short, unsigned short, signed char, signed char, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen43(...) asm("_ZN17CVehicleRecording24ChangeCarPlaybackToUseAIEP8CVehicle");
__attribute__((weak)) long stubGen43(...) { Log("CVehicleRecording::ChangeCarPlaybackToUseAI(CVehicle*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen44(...) asm("_ZN5CHeli17SwitchPoliceHelisEb");
__attribute__((weak)) long stubGen44(...) { Log("CHeli::SwitchPoliceHelis(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen45(...) asm("_ZN6CPlane11SetGearDownEv");
__attribute__((weak)) long stubGen45(...) { Log("CPlane::SetGearDown()"); return ctlGeneric; }
__attribute__((weak)) long stubGen46(...) asm("_ZN6CPlane19SwitchAmbientPlanesEb");
__attribute__((weak)) long stubGen46(...) { Log("CPlane::SwitchAmbientPlanes(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen47(...) asm("_ZN6CPlane9SetGearUpEv");
__attribute__((weak)) long stubGen47(...) { Log("CPlane::SetGearUp()"); return ctlGeneric; }
__attribute__((weak)) long stubGen48(...) asm("_ZN6CRadar16SetBlipEntryExitEiP10CEntryExit");
__attribute__((weak)) long stubGen48(...) { Log("CRadar::SetBlipEntryExit(int, CEntryExit*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen49(...) asm("_ZN6CRadar22SetCoordBlipAppearanceEih");
__attribute__((weak)) long stubGen49(...) { Log("CRadar::SetCoordBlipAppearance(int, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen50(...) asm("_ZN7CCamera14AddShakeSimpleEfif");
__attribute__((weak)) long stubGen50(...) { Log("CCamera::AddShakeSimple(float, int, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen51(...) asm("_ZN7CCamera16VectorMoveLinearEP7CVectorS1_fb");
__attribute__((weak)) long stubGen51(...) { Log("CCamera::VectorMoveLinear(CVector*, CVector*, float, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen52(...) asm("_ZN7CCamera17VectorTrackLinearEP7CVectorS1_fb");
__attribute__((weak)) long stubGen52(...) { Log("CCamera::VectorTrackLinear(CVector*, CVector*, float, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen53(...) asm("_ZN7CCamera30InitialiseScriptableComponentsEv");
__attribute__((weak)) long stubGen53(...) { Log("CCamera::InitialiseScriptableComponents()"); return ctlGeneric; }
__attribute__((weak)) long stubGen54(...) asm("_ZN7CCamera57SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAStringEP4CPed");
__attribute__((weak)) long stubGen54(...) { Log("CCamera::SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(CPed*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen55(...) asm("_ZN7CCamera7LerpFOVEfffb");
__attribute__((weak)) long stubGen55(...) { Log("CCamera::LerpFOV(float, float, float, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen56(...) asm("_ZN7CDarkel14FailKillFrenzyEv");
__attribute__((weak)) long stubGen56(...) { Log("CDarkel::FailKillFrenzy()"); return ctlGeneric; }
__attribute__((weak)) long stubGen57(...) asm("_ZN8CPickups17UpdateMoneyPerDayEit");
__attribute__((weak)) long stubGen57(...) { Log("CPickups::UpdateMoneyPerDay(int, unsigned short)"); return ctlGeneric; }
__attribute__((weak)) long stubGen58(...) asm("_ZN8CWeather30SetWeatherToAppropriateTypeNowEv");
__attribute__((weak)) long stubGen58(...) { Log("CWeather::SetWeatherToAppropriateTypeNow()"); return ctlGeneric; }
__attribute__((weak)) long stubGen59(...) asm("_ZN9CGangWars31SetSpecificZoneToTriggerGangWarEi");
__attribute__((weak)) long stubGen59(...) { Log("CGangWars::SetSpecificZoneToTriggerGangWar(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen60(...) asm("_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv");
__attribute__((weak)) long stubGen60(...) { Log("CGangWars::ClearSpecificZonesToTriggerGangWar()"); return ctlGeneric; }
__attribute__((weak)) long stubGen61(...) asm("_ZN9CPathFind20SwitchRoadsOffInAreaEffffffbbb");
__attribute__((weak)) long stubGen61(...) { Log("CPathFind::SwitchRoadsOffInArea(float, float, float, float, float, float, bool, bool, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen62(...) asm("_ZN9CPathFind23SwitchPedRoadsOffInAreaEffffffbb");
__attribute__((weak)) long stubGen62(...) { Log("CPathFind::SwitchPedRoadsOffInArea(float, float, float, float, float, float, bool, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen63(...) asm("_ZN9CPathFind24MarkRoadNodeAsDontWanderEfff");
__attribute__((weak)) long stubGen63(...) { Log("CPathFind::MarkRoadNodeAsDontWander(float, float, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen64(...) asm("_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv");
__attribute__((weak)) long stubGen64(...) { Log("CPathFind::UnMarkAllRoadNodesAsDontWander()"); return ctlGeneric; }
__attribute__((weak)) long stubGen65(...) asm("_ZN9CShopping16AddPriceModifierEji");
__attribute__((weak)) long stubGen65(...) { Log("CShopping::AddPriceModifier(unsigned int, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen66(...) asm("_ZN9CShopping16StoreVehicleModsEv");
__attribute__((weak)) long stubGen66(...) { Log("CShopping::StoreVehicleMods()"); return ctlGeneric; }
__attribute__((weak)) long stubGen67(...) asm("_ZN9CShopping18RestoreVehicleModsEv");
__attribute__((weak)) long stubGen67(...) { Log("CShopping::RestoreVehicleMods()"); return ctlGeneric; }
__attribute__((weak)) long stubGen68(...) asm("_ZN9CShopping19RemovePriceModifierEj");
__attribute__((weak)) long stubGen68(...) { Log("CShopping::RemovePriceModifier(unsigned int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen69(...) asm("_ZN9CTheZones27InitZonesPopulationSettingsEv");
__attribute__((weak)) long stubGen69(...) { Log("CTheZones::InitZonesPopulationSettings()"); return ctlGeneric; }
__attribute__((weak)) long stubGen70(...) asm("_ZTV39CTaskSimpleSetCharIgnoreWeaponRangeFlag");
__attribute__((weak)) long stubGen70(...) { Log("vtable for CTaskSimpleSetCharIgnoreWeaponRangeFlag"); return ctlGeneric; }


// ---- typed strong stubs ----
float stubGetRadian(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float stubGetRadian(float, float, float, float) {
    Log("GetRadian");
    return ctlAngle;
}
void stubDrawDebug(float a, float b, float c, float d, float e,
                   float f, float g, float h)
    asm("_ZN11CTheScripts21DrawDebugAngledSquareEffffffff");
void stubDrawDebug(float a, float b, float c, float d, float e,
                   float f, float g, float h) {
    Log("DrawDebug");
    ctlDrawArgs[0] = a; ctlDrawArgs[1] = b; ctlDrawArgs[2] = c;
    ctlDrawArgs[3] = d; ctlDrawArgs[4] = e; ctlDrawArgs[5] = f;
    ctlDrawArgs[6] = g; ctlDrawArgs[7] = h;
}
int32 stubGetActual(int32 ref, uint8)
    asm("_ZN11CTheScripts25GetActualScriptThingIndexEih");
int32 stubGetActual(int32 ref, uint8) {
    Log("GetActual");
    if (!ctlActualQueue.empty()) {
        int32 v = ctlActualQueue[0];
        ctlActualQueue.erase(ctlActualQueue.begin());
        return v;
    }
    (void)ref;
    return ctlActual;
}
uint32 stubGetNewRef(int32, uint8)
    asm("_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih");
uint32 stubGetNewRef(int32, uint8) {
    Log("GetNewRef");
    return static_cast<uint32>(ctlNewRef);
}
void stubGetClosest(const CVector&, float, int32, int32,
                    const char*, bool, const void*, void*& outE,
                    void*& outEnt)
    asm("_ZN17CAttractorScanner25GetClosestAttractorOfTypeERK7CVectorfiiPKcbPK9C2dEffectRPS5_RP7CEntity");
void stubGetClosest(const CVector&, float, int32, int32,
                    const char*, bool, const void*, void*& outE,
                    void*& outEnt) {
    Log("GetClosestAttractor");
    outE = ctlOutEffect;
    outEnt = ctlOutEntity;
}
void* stubGetEffectInUse(void*)
    asm("_ZNK16CPedIntelligence14GetEffectInUseEv");
void* stubGetEffectInUse(void*) { return ctlEffectInUse; }
void stubSetEffectInUse(void*, void* e)
    asm("_ZN16CPedIntelligence14SetEffectInUseEP9C2dEffect");
void stubSetEffectInUse(void*, void* e) {
    Log("SetEffectInUse");
    ctlEffectInUse = e;
}
void* stubEventGroupAdd(void*, char& event, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* stubEventGroupAdd(void*, char& event, bool) {
    Log("EventGroupAdd");
    ctlEventSeen = &event;
    return nullptr;
}
void stubEventAttractorCtor(void* self, void*, void*, uint8)
    asm("_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh");
void stubEventAttractorCtor(void* self, void*, void*, uint8) {
    Log("EventAttractorCtor");
    *reinterpret_cast<int16*>(static_cast<char*>(self) + 0x0E) =
        0x1234;
}
void stubEventAttractorDtor(void*)
    asm("_ZN15CEventAttractorD1Ev");
void stubEventAttractorDtor(void*) { Log("EventAttractorDtor"); }
void stubTaskUseEffectCtor(void*, void*, void*)
    asm("_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity");
void stubTaskUseEffectCtor(void*, void*, void*) {
    Log("TaskUseEffectCtor");
}
void* stubTaskNew(unsigned long size)
    asm("_ZN5CTasknwEm");
void* stubTaskNew(unsigned long size) {
    Log("TaskNew");
    return std::malloc(size);
}
void stubTaskSimpleCtor(void*)
    asm("_ZN11CTaskSimpleC1Ev");
void stubTaskSimpleCtor(void* self) {
    Log("TaskSimpleCtor");
    std::memset(self, 0, 0x18);
}
void stubCleanupAdd(void*, int32 handle, uint8 type)
    asm("_ZN15CMissionCleanup15AddEntityToListEih");
void stubCleanupAdd(void*, int32 handle, uint8 type) {
    Log("CleanupAdd");
    ctlGiveHandle = handle;
    ctlGiveType = type;
}
void stubCleanupRemove(void*, int32 handle, uint8 type)
    asm("_ZN15CMissionCleanup20RemoveEntityFromListEih");
void stubCleanupRemove(void*, int32 handle, uint8 type) {
    Log("CleanupRemove");
    ctlGiveHandle = handle;
    ctlGiveType = type;
}
void stubSetCharCreatedBy(void*, uint8)
    asm("_ZN4CPed16SetCharCreatedByEh");
void stubSetCharCreatedBy(void*, uint8) { Log("SetCharCreatedBy"); }
bool stubIsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv");
bool stubIsPlayer(void*) { return ctlIsPlayer; }
int32 stubSay(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
int32 stubSay(void*, uint16, uint32, float, uint8, uint8, uint8) {
    Log("Say");
    return ctlSay;
}
uint32 stubGetPedTalking(void*) asm("_ZN4CPed13GetPedTalkingEv");
uint32 stubGetPedTalking(void*) { return ctlTalking; }
void stubDisableSpeech(void*, int16)
    asm("_ZN4CPed16DisablePedSpeechEs");
void stubDisableSpeech(void*, int16) { Log("DisablePedSpeech"); }
void stubEnableSpeech(void*) asm("_ZN4CPed15EnablePedSpeechEv");
void stubEnableSpeech(void*) { Log("EnablePedSpeech"); }
void* stubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* stubGetPedsGroup(const void*) { return ctlGroup; }
uint8 stubCreateMenu(uint8 type, char* title, float x, float y,
                     float w, uint8, uint8, uint8, uint8)
    asm("_ZN11CMenuSystem13CreateNewMenuEhPcfffhhhh");
uint8 stubCreateMenu(uint8 type, char* title, float x, float y,
                     float w, uint8, uint8, uint8, uint8) {
    Log("CreateNewMenu");
    ctlMenuType = type;
    std::strncpy(ctlMenuTitle, title, sizeof(ctlMenuTitle) - 1);
    ctlMenuFloats[0] = x; ctlMenuFloats[1] = y;
    ctlMenuFloats[2] = w;
    return 7;
}
int32 stubFindNearestEntryExit(const void*, float, int32)
    asm("_ZN17CEntryExitManager20FindNearestEntryExitERK9CVector2Dfi");
int32 stubFindNearestEntryExit(const void*, float, int32) {
    Log("FindNearestEntryExit");
    return ctlEntryIndex;
}
void stubAddEntryExitToStack(void*)
    asm("_ZN17CEntryExitManager19AddEntryExitToStackEP10CEntryExit");
void stubAddEntryExitToStack(void*) { Log("AddEntryExitToStack"); }
void stubStartExtraColour(int32 colour, bool)
    asm("_ZN10CTimeCycle16StartExtraColourEib");
void stubStartExtraColour(int32 colour, bool) {
    Log("StartExtraColour");
    ctlExtraColour = colour;
}
void stubStopExtraColour(bool) asm("_ZN10CTimeCycle15StopExtraColourEb");
void stubStopExtraColour(bool) { Log("StopExtraColour"); }
void stubIncrementStat(uint16 stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");
void stubIncrementStat(uint16 stat, float value) {
    Log("IncrementStat");
    ctlStat = stat;
    ctlStatValue = value;
}
void stubSetStatValue(uint16 stat, float value)
    asm("_ZN6CStats12SetStatValueEtf");
void stubSetStatValue(uint16 stat, float value) {
    Log("SetStatValue");
    ctlStat = stat;
    ctlStatValue = value;
}
int32 stubFindMaxGroup() asm("_ZN6CStats27FindMaxNumberOfGroupMembersEv");
int32 stubFindMaxGroup() { return ctlMaxGroup; }
int32 stubGeneratePickup(CVector pos, uint32 model, uint8 type,
                         uint32, uint32, bool, char*)
    asm("_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc");
int32 stubGeneratePickup(CVector pos, uint32 model, uint8 type,
                         uint32, uint32, bool, char*) {
    Log("GenerateNewOne");
    ctlPickupModel = static_cast<int32>(model);
    ctlPickupType = type;
    ctlPickupZ = pos.z;
    return 4242;
}
float stubFindGroundZ(float, float)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
float stubFindGroundZ(float, float) {
    Log("FindGroundZ");
    return ctlGroundZ;
}
int32 stubFindObjects(uint32 model, const CVector&, float, bool,
                      int16* outCount, int16, void** out, bool,
                      bool, bool, bool, bool)
    asm("_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb");
int32 stubFindObjects(uint32 model, const CVector&, float, bool,
                      int16* outCount, int16, void** out, bool,
                      bool, bool, bool, bool) {
    Log("FindObjectsOfTypeInRange");
    ctlFindModel = static_cast<int32>(model);
    *outCount = ctlFindCount;
    for (int i = 0; i < ctlFindCount; i++)
        out[i] = ctlFindEntities[i];
    return ctlFindCount;
}
bool stubGetWaterLevel(float, float, float, float* out, bool,
                       CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
bool stubGetWaterLevel(float, float, float, float* out, bool,
                       CVector*) {
    Log("GetWaterLevel");
    *out = ctlWater;
    return ctlWaterFound;
}
bool stubGetWaterNoWaves(float, float, float, float* out, float*,
                         float*)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
bool stubGetWaterNoWaves(float, float, float, float* out, float*,
                         float*) {
    Log("GetWaterLevelNoWaves");
    *out = ctlWater;
    return ctlWaterFound;
}
struct RGBA4 { uint8 r, g, b, a; };
RGBA4 stubGetRGBA(void*, uint8) asm("_ZN11CHudColours7GetRGBAEh");
RGBA4 stubGetRGBA(void*, uint8) {
    Log("GetRGBA");
    return RGBA4{10, 20, 30, 40};
}
void stubRGBACtor(void* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
void stubRGBACtor(void* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    uint8* p = static_cast<uint8*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
}
void stubFxMultCtor(void*, float a, float b, float c, float d,
                    float e, float f, float g)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void stubFxMultCtor(void*, float a, float b, float c, float d,
                    float e, float f, float g) {
    Log("FxPrtMultCtor");
    ctlFxMult[0] = a; ctlFxMult[1] = b; ctlFxMult[2] = c;
    ctlFxMult[3] = d; ctlFxMult[4] = e; ctlFxMult[5] = f;
    ctlFxMult[6] = g;
}
void stubAddParticle(void*, void*, void*, float, void*, float a,
                     float b, float c, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
void stubAddParticle(void*, void*, void*, float, void*, float a,
                     float b, float c, uint8) {
    Log("AddParticle");
    ctlParticleFloats[0] = a; ctlParticleFloats[1] = b;
    ctlParticleFloats[2] = c;
}
void* stubGetPad(int32) asm("_ZN4CPad6GetPadEi");
void* stubGetPad(int32) { return ctlPadBuf; }
int32 stubGetUpgrade(void*, int32 slot)
    asm("_ZN8CVehicle10GetUpgradeEi");
int32 stubGetUpgrade(void*, int32 slot) {
    Log("GetUpgrade");
    return ctlUpgrade[slot & 31];
}
int32 stubGetRepl(void*, int32 slot)
    asm("_ZN8CVehicle21GetReplacementUpgradeEi");
int32 stubGetRepl(void*, int32 slot) {
    Log("GetReplacementUpgrade");
    return ctlRepl[slot & 31];
}
bool stubIsLaw(void*) asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
bool stubIsLaw(void*) { return ctlLaw; }
int32 stubAppearance(void*)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
int32 stubAppearance(void*) { return ctlAppearance; }
bool stubCanBeDeleted(void*) asm("_ZNK8CVehicle12CanBeDeletedEv");
bool stubCanBeDeleted(void*) { return ctlCanDelete; }
void* stubPickPassenger(void*)
    asm("_ZN8CVehicle19PickRandomPassengerEv");
void* stubPickPassenger(void*) { return ctlPassenger; }
int32 stubGetRemap(void*) asm("_ZN8CVehicle13GetRemapIndexEv");
int32 stubGetRemap(void*) { return ctlRemap; }
float stubMovingOffset(void*)
    asm("_ZN11CAutomobile24GetMovingCollisionOffsetEv");
float stubMovingOffset(void*) { return ctlOffset; }
int32 stubPickRandomCar(void*, bool, bool)
    asm("_ZN15CLoadedCarGroup13PickRandomCarEbb");
int32 stubPickRandomCar(void*, bool, bool) {
    Log("PickRandomCar");
    return ctlCarModel;
}
uint32 stubUppercaseKey(const char*)
    asm("_ZN7CKeyGen15GetUppercaseKeyEPKc");
uint32 stubUppercaseKey(const char*) {
    Log("GetUppercaseKey");
    return static_cast<uint32>(ctlKey);
}
void stubDecisionCtor(void*)
    asm("_ZN19CDecisionMakerTypesC1Ev");
void stubDecisionCtor(void*) { Log("DecisionMakerCtor"); }
int32 stubCopyDecision(void*, int32, int32, uint8)
    asm("_ZN19CDecisionMakerTypes17CopyDecisionMakerEiih");
int32 stubCopyDecision(void*, int32, int32, uint8) {
    Log("CopyDecisionMaker");
    return ctlCopy;
}
void stubAddToResource(void*, int32, uint32, void*)
    asm("_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript");
void stubAddToResource(void*, int32, uint32, void*) {
    Log("AddToResourceManager");
}
void* stubGetTaskSecondary(void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* stubGetTaskSecondary(void*, int32) {
    return ctlTaskSecondary;
}
void stubFacialSetRequest(void*, int32 a, int32 b, int32 c,
                          int32 d)
    asm("_ZN18CTaskComplexFacial10SetRequestEiiii");
void stubFacialSetRequest(void*, int32 a, int32 b, int32 c,
                          int32 d) {
    Log("FacialSetRequest");
    ctlFacialArgs[0] = a; ctlFacialArgs[1] = b;
    ctlFacialArgs[2] = c; ctlFacialArgs[3] = d;
}
void stubFacialStopAll(void*)
    asm("_ZN18CTaskComplexFacial7StopAllEv");
void stubFacialStopAll(void*) { Log("FacialStopAll"); }
void stubDropEntity(void*, void* ped, bool flag)
    asm("_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb");
void stubDropEntity(void*, void* ped, bool flag) {
    Log("DropEntity");
    ctlDropPed = ped;
    ctlDropFlag = flag;
}
void* stubRpClumpForAll(void* clump, void*, void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void* stubRpClumpForAll(void* clump, void*, void*) {
    Log("RpClumpForAllAtomics");
    return clump;
}
void* stubSetAtomicCB(void* atomic, void*)
    asm("_ZN15CClumpModelInfo20SetAtomicRendererCBEP8RpAtomicPv");
void* stubSetAtomicCB(void* atomic, void*) { return atomic; }
void* stubRenderFadingCB(void* atomic)
    asm("_ZN18CVisibilityPlugins19RenderFadingClumpCBEP8RpAtomic");
void* stubRenderFadingCB(void* atomic) { return atomic; }
void* stubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int32) { return ctlPlayerPed; }
const CVector& stubCentre(int32)
    asm("_Z23FindPlayerCentreOfWorldi");
const CVector& stubCentre(int32) { return ctlCentre; }
alignas(16) static char ctlMgrBuf[256];
void* stubGetAttractorMgr() asm("_Z22GetPedAttractorManagerv");
void* stubGetAttractorMgr() { return ctlMgrBuf; }
void* stubGetPedUsing(void*, const void*, const void*)
    asm("_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity");
void* stubGetPedUsing(void*, const void*, const void*) {
    return ctlPedUsing;
}
int16 stubProperIndex(void*, int16 index)
    asm("_ZN16CStreamedScripts35GetProperIndexFromIndexUsedByScriptEs");
int16 stubProperIndex(void*, int16 index) {
    return ctlProperIdentity ? index
                             : static_cast<int16>(ctlProper);
}
void* stubStartStreamed(void*, int32)
    asm("_ZN16CStreamedScripts22StartNewStreamedScriptEi");
void* stubStartStreamed(void*, int32) {
    Log("StartNewStreamedScript");
    return ctlStartedScript;
}
bool stubHasBought(uint32) asm("_ZN9CShopping15HasPlayerBoughtEj");
bool stubHasBought(uint32) { return ctlBought; }
int8 stubBeatStatus(void*)
    asm("_ZN12CAudioEngine18GetBeatTrackStatusEv");
int8 stubBeatStatus(void*) {
    return static_cast<int8>(ctlBeat);
}
bool stubDamagedWeapon(int32, int32)
    asm("_ZN7CDarkel22CheckDamagedWeaponTypeEii");
bool stubDamagedWeapon(int32, int32) { return ctlDamaged; }
int32 stubTextureDep(int32) asm("_ZN8CClothes20GetTextureDependencyEi");
int32 stubTextureDep(int32) { return ctlDep; }
int16 stubGarageIndex(char*) asm("_ZN8CGarages15FindGarageIndexEPc");
int16 stubGarageIndex(char*) {
    return static_cast<int16>(ctlGarage);
}
int32 stubZoneIndex(char*, int32)
    asm("_ZN9CTheZones29FindZoneByLabelAndReturnIndexEPc9eZoneType");
int32 stubZoneIndex(char*, int32) { return ctlZone; }
char* stubSmallestZone(const CVector*, uint8)
    asm("_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh");
char* stubSmallestZone(const CVector*, uint8) {
    return ctlZoneName;
}
int32 stubAnimBlock(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
int32 stubAnimBlock(const char*) { return ctlAnimBlock; }
bool stubSkipButton() asm("_ZN12CCutsceneMgr32IsCutsceneSkipButtonBeingPressedEv");
bool stubSkipButton() { return ctlSkip; }
bool stubConvPosition(void*, bool)
    asm("_ZN14CConversations33IsPlayerInPositionForConversationEP4CPedb");
bool stubConvPosition(void*, bool) { return ctlConv; }
int32 stubCarNode(int32) asm("_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors");
int32 stubCarNode(int32) { return ctlNode; }
uint32 stubDoorStatus(void*, int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusE6eDoors");
uint32 stubDoorStatus(void*, int32 door) {
    ctlDoorStatusDoor = door;
    return static_cast<uint32>(ctlDoorStatus);
}
void stubSetDoorStatus(void*, int32 door, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusE6eDoorsj");
void stubSetDoorStatus(void*, int32 door, uint32 status) {
    Log("SetDoorStatus");
    ctlDoorStatusDoor = door;
    ctlDoorStatus = static_cast<int32>(status);
}
void stubDoorOpen(void*, float ratio) asm("_ZN5CDoor4OpenEf");
void stubDoorOpen(void*, float ratio) {
    Log("DoorOpen");
    ctlDoorOpen = ratio;
}
void stubLockDoor(void*) asm("_ZN7CObject8LockDoorEv");
void stubLockDoor(void*) { Log("LockDoor"); }
float stubNormalise(void* self) asm("_ZN7CVector15NormaliseAndMagEv");
float stubNormalise(void* self) {
    float* v = static_cast<float*>(self);
    float mag = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (mag > 0) {
        v[0] /= mag; v[1] /= mag; v[2] /= mag;
    }
    return mag;
}
void stubAddBlood(void*, CVector&, CVector&, int32, float amount)
    asm("_ZN4Fx_c8AddBloodER7CVectorS1_if");
void stubAddBlood(void*, CVector&, CVector&, int32, float amount) {
    Log("AddBlood");
    ctlBloodAmount = amount;
}
void stubAddSparks(void*, CVector&, CVector&, float mag, int32,
                   CVector, uint8, float, float)
    asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff");
void stubAddSparks(void*, CVector&, CVector&, float mag, int32,
                   CVector, uint8, float, float) {
    Log("AddSparks");
    ctlSparksMag = mag;
}
void stubAttach(void*, void*, CVector off, CVector rot)
    asm("_ZN9CPhysical20AttachEntityToEntityEP7CEntity7CVectorS2_");
void stubAttach(void*, void*, CVector off, CVector rot) {
    Log("AttachEntityToEntity");
    ctlAttachOff = off;
    ctlAttachRot = rot;
}
void stubSetUpSkip(CVector, float, bool a, void*, bool)
    asm("_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb");
void stubSetUpSkip(CVector, float, bool a, void*, bool) {
    Log("SetUpSkip");
    ctlSkipBool = a;
}
int32 stubCountMembers(void*)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
int32 stubCountMembers(void*) { return ctlCount; }
void* stubGetMember(void*, int32)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
void* stubGetMember(void*, int32) { return ctlMember; }
void stubRemoveNFollowers(void*, int32 n)
    asm("_ZN19CPedGroupMembership16RemoveNFollowersEi");
void stubRemoveNFollowers(void*, int32 n) {
    Log("RemoveNFollowers");
    ctlRemoveN = n;
}
void* stubGetTaskSwim(void*) asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* stubGetTaskSwim(void*) { return ctlSwim; }
void stubGroupDisappear(void*)
    asm("_ZN10CPlayerPed24MakePlayerGroupDisappearEv");
void stubGroupDisappear(void*) { Log("MakePlayerGroupDisappear"); }
void stubGroupReappear(void*)
    asm("_ZN10CPlayerPed23MakePlayerGroupReappearEv");
void stubGroupReappear(void*) { Log("MakePlayerGroupReappear"); }
int32 stubQueued(void*) asm("_ZN15CWidgetHelpText20GetNumQueuedMessagesEv");
int32 stubQueued(void*) { return ctlQueued; }
bool stubBrainRange(void*, void*, const CVector&)
    asm("_ZN17CScriptsForBrains34IsObjectWithinBrainActivationRangeEP7CObjectRK7CVector");
bool stubBrainRange(void*, void*, const CVector&) {
    return ctlBrain;
}
void stubCleanUpObject(void*) asm("_ZN11CTheScripts17CleanUpThisObjectEP7CObject");
void stubCleanUpObject(void*) { Log("CleanUpThisObject"); }
void stubRemoveEffect(int32)
    asm("_ZN11CTheScripts24RemoveScriptEffectSystemEi");
void stubRemoveEffect(int32) { Log("RemoveScriptEffectSystem"); }
void stubAddAnimGroup(int32, char*)
    asm("_ZN11CTheScripts48AddToListOfSpecialAnimGroupsAttachedToCharModelsEiPc");
void stubAddAnimGroup(int32, char*) { Log("AddAnimGroup"); }

// ---- CRunningScript external methods (typed stubs) ----
void CRunningScript::CollectParameters(int16 count) {
    Log("Collect");
    for (int i = 0; i < count; i++)
        g_scriptParams[i] =
            ctlParamCursor < ctlParams.size()
                ? ctlParams[ctlParamCursor++]
                : 0;
}
void CRunningScript::StoreParameters(int16 count) {
    Log("Store");
    stored.assign(g_scriptParams, g_scriptParams + count);
}
int32* CRunningScript::GetPointerToScriptVariable(uint8 unused) {
    Log("GetPointer");
    ctlVarArgs.push_back(unused);
    return reinterpret_cast<int32*>(varSlots[varIdx++ & 3]);
}
void CRunningScript::ReadTextLabelFromScript(char* out,
                                             uint8 length) {
    Log("ReadLabel");
    std::string s = ctlLabelCursor < ctlLabels.size()
                        ? ctlLabels[ctlLabelCursor++]
                        : "";
    std::strncpy(out, s.c_str(), length);
    out[length] = '\0';
}
void CRunningScript::UpdateCompareFlag(uint8 result) {
    Log("Compare");
    compareResult = result;
}
int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {
    Log("Peek");
    return ctlPeek;
}
bool CRunningScript::IsPedDead(CPed*) { return ctlPedDead; }
void CRunningScript::GivePedScriptedTask(int32 pedHandle,
                                         CTask* task, int32 type) {
    Log("GivePedScriptedTask");
    ctlGiveHandle = pedHandle;
    ctlGiveTask = task;
    ctlGiveType = type;
}
void CRunningScript::RemoveScriptFromList(CRunningScript** list) {
    Log(list == reinterpret_cast<CRunningScript**>(
                    &g_pActiveScripts)
            ? "RemoveFromActive"
            : "RemoveScriptFromList");
}
void CRunningScript::AddScriptToList(CRunningScript** list) {
    Log(list == reinterpret_cast<CRunningScript**>(
                    &g_pIdleScripts)
            ? "AddToIdle"
            : "AddScriptToList");
}
void CRunningScript::ShutdownThisScript() { Log("Shutdown"); }
void CRunningScript::SetCharCoordinates(CPed*, float x, float y,
                                        float z, bool a, bool b) {
    Log("SetCharCoordinates");
    ctlSetCharPos = CVector(x, y, z);
    ctlSetCharA = a;
    ctlSetCharB = b;
}
void CRunningScript::ScriptTaskPickUpObject(int32 commandId) {
    Log("ScriptTaskPickUpObject");
    ctlPickUpId = commandId;
}
void CRunningScript::ObjectInAngledAreaCheckCommand(
    int32 commandId) {
    Log("ObjectInAngledAreaCheckCommand");
    ctlAngledId = commandId;
}
void CRunningScript::ReadParametersForNewlyStartedScript(
    CRunningScript*) {
    Log("ReadParametersForNewlyStartedScript");
}

// ---- test world ----
struct PoolViewT {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
alignas(16) static uint8 pedBuf[4 * 0x9C8];
alignas(16) static uint8 vehicleBuf[4 * 0xC68];
alignas(16) static uint8 objectBuf[4 * 0x220];
alignas(16) static uint8 entryBuf[4 * 0x40];
static uint8 pedFlags[4], vehicleFlags[4], objectFlags[4],
    entryFlags[4];
static PoolViewT pedPool, vehiclePool, objectPool, entryPool;
alignas(16) static char scriptBuf[0x130];
alignas(16) static char intelBuf[1024];
alignas(16) static char modelInfoBuf[8192];
alignas(16) static char widgetBuf[256];
alignas(16) static char effectBuf[4096];
alignas(16) static char entityBuf[256];
alignas(16) static char swimBuf[256];
alignas(16) static char taskBuf[1024];
alignas(16) static char vtableBuf[1024];

static CRunningScript* Script() {
    return reinterpret_cast<CRunningScript*>(scriptBuf);
}
template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
static void* Ped(int i) { return pedBuf + i * 0x9C8; }
static void* Vehicle(int i) { return vehicleBuf + i * 0xC68; }
static void* Object(int i) { return objectBuf + i * 0x220; }
static void* Entry(int i) { return entryBuf + i * 0x40; }
static int32 PedHandle(int i) { return pedFlags[i] | (i << 8); }
static int32 VehicleHandle(int i) {
    return vehicleFlags[i] | (i << 8);
}
static int32 ObjectHandle(int i) {
    return objectFlags[i] | (i << 8);
}
static int32 FB(float f) {
    int32 v;
    std::memcpy(&v, &f, 4);
    return v;
}
static float StoredF(int i) {
    float f;
    int32 v = stored[i];
    std::memcpy(&f, &v, 4);
    return f;
}
static void SetPos(void* e, float x, float y, float z) {
    At<void*>(e, 0x18) = nullptr;
    At<float>(e, 0x08) = x;
    At<float>(e, 0x0C) = y;
    At<float>(e, 0x10) = z;
}

static void ResetWorld() {
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    std::memset(objectBuf, 0, sizeof(objectBuf));
    std::memset(entryBuf, 0, sizeof(entryBuf));
    std::memset(scriptBuf, 0, sizeof(scriptBuf));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(modelInfoBuf, 0, sizeof(modelInfoBuf));
    std::memset(varSlots, 0, sizeof(varSlots));
    for (int i = 0; i < 4; i++) {
        pedFlags[i] = vehicleFlags[i] = objectFlags[i] =
            static_cast<uint8>(i + 1);
        entryFlags[i] = 0;
        At<uint8>(Ped(i), 0x548) = 1;
        At<void*>(Ped(i), 0x538) = intelBuf;
        At<void*>(Ped(i), 0x540) = intelBuf;
        At<int16>(Ped(i), 0x32) = 10;
        At<int16>(Vehicle(i), 0x32) = 10;
        At<int16>(Object(i), 0x32) = 10;
        SetPos(Ped(i), 1000, 1000, 0);
        SetPos(Vehicle(i), 1000, 1000, 0);
        SetPos(Object(i), 1000, 1000, 0);
    }
    pedPool = {pedBuf, pedFlags, 4, 0};
    vehiclePool = {vehicleBuf, vehicleFlags, 4, 0};
    objectPool = {objectBuf, objectFlags, 4, 0};
    entryPool = {entryBuf, entryFlags, 4, 0};
    g_pedPoolPtr = &pedPool;
    g_vehiclePoolPtr = &vehiclePool;
    g_objectPoolPtr = &objectPool;
    g_entryExitPoolPtr = &entryPool;
    Script()->IsThisAMissionScript = 1;
    Script()->ScriptBrainType = -1;
    for (int i = 0; i < 1024; i++)
        g_modelInfoPtrs[i] = modelInfoBuf;
    At<int32>(g_rsGlobal, 8) = 1280;
    At<int32>(g_rsGlobal, 0xC) = 896;
    g_miCamera = 111;
    g_miHorseshoe = 222;
    g_miOyster = 333;
    g_widgets[162] = widgetBuf;
    g_playerInFocus = 0;
    std::memset(g_players, 0, 8192);
    At<void*>(g_players, 0) = Ped(0);
    ctlPlayerPed = Ped(0);
    ctlCentre = CVector(0, 0, 0);
    ctlOutEffect = effectBuf;
    ctlOutEntity = entityBuf;
    ctlEffectInUse = nullptr;
    ctlPedDead = false;
    ctlGroup = nullptr;
    ctlIsPlayer = true;
    ctlProperIdentity = true;
    ctlActualQueue.clear();
    ctlActual = 0;
    ctlAngle = 0;
    g_dbgFlag = 0;
    g_numIntroRectangles = 0;
    std::memset(g_introRectangles, 0, 4096);
    g_totalMissionPeds = 0;
    ctlGeneric = 0;
    ctlWaterFound = true;
    ctlGroundZ = 10.0f;
    ctlLaw = false;
    ctlAppearance = 1;
    ctlCanDelete = true;
    ctlKey = 0x1234;
    std::memset(ctlUpgrade, 0xFF, sizeof(ctlUpgrade));
    std::memset(ctlRepl, 0xFF, sizeof(ctlRepl));
    std::memset(ctlPadBuf, 0, sizeof(ctlPadBuf));
    std::memset(g_theCamera, 0, 8192);
    At<void*>(g_fxObj, 0x40) = taskBuf;
}

static int Run(int cmd, std::vector<int32> params = {},
               std::vector<std::string> labels = {}) {
    log_.clear();
    ctlParams = params;
    ctlParamCursor = 0;
    ctlLabels = labels;
    ctlLabelCursor = 0;
    stored.clear();
    compareResult = -1;
    varIdx = 0;
    ctlVarArgs.clear();
    if (cmd < 2300)
        return Script()->ProcessCommands2200To2299(cmd);
    if (cmd < 2400)
        return Script()->ProcessCommands2300To2399(cmd);
    return Script()->ProcessCommands2400To2499(cmd);
}

int main() {
    ResetWorld();

    // Handler contract: out-of-range -1, defaults 0 untouched,
    // 2441 returns -1 in range.
    CHECK(Script()->ProcessCommands2200To2299(2199) == -1);
    CHECK(Script()->ProcessCommands2200To2299(2300) == -1);
    CHECK(Script()->ProcessCommands2300To2399(2299) == -1);
    CHECK(Script()->ProcessCommands2400To2499(2500) == -1);
    CHECK(Run(2201) == 0 && log_.empty());
    CHECK(Run(2300) == 0 && log_.empty());
    CHECK(Run(2314) == 0 && log_.empty());
    CHECK(Run(2402) == 0 && log_.empty());
    CHECK(Run(2481) == 0 && log_.empty());
    CHECK(Run(2441) == -1 && log_.empty());

    // 2200 crane flags.
    Run(2200, {1, 0, 1});
    CHECK(g_craneRaise == 1 && g_craneLower == 0 &&
          g_craneRelease == 1);
    // 2228 bit test, 2234 set bit, 2240 clear bit.
    Run(2228, {0b1010, 1});
    CHECK(compareResult == 1);
    Run(2228, {0b1010, 2});
    CHECK(compareResult == 0);
    *reinterpret_cast<int32*>(varSlots[0]) = 0;
    Run(2234, {3});
    CHECK(*reinterpret_cast<int32*>(varSlots[0]) == 8);
    CHECK(ctlVarArgs.size() == 1 && ctlVarArgs[0] == 2);
    *reinterpret_cast<int32*>(varSlots[0]) = 0xFF;
    Run(2240, {3});
    CHECK(*reinterpret_cast<int32*>(varSlots[0]) == 0xF7);

    // 2206 nearest ped (model-info byte variant).
    ResetWorld();
    SetPos(Ped(0), 50, 0, 0);
    SetPos(Ped(1), 1, 0, 0);
    SetPos(Ped(2), 5, 0, 0);
    At<uint8>(modelInfoBuf, 0x5E) = 1;
    Run(2206, {FB(0), FB(0), FB(0), FB(10)});
    CHECK(stored.size() == 1 && stored[0] == PedHandle(1));
    CHECK(g_totalMissionPeds == 1);
    CHECK(LogHas("SetCharCreatedBy"));
    CHECK(LogHas("CleanupAdd"));
    // 2277 byte variant skips ped 1.
    At<uint8>(Ped(1), 0x58E) = 0x80;
    Run(2277, {FB(0), FB(0), FB(0), FB(10)});
    CHECK(stored[0] == PedHandle(2));
    // Nobody in radius stores -1 but returns 0.
    CHECK(Run(2206, {FB(100), FB(0), FB(0), FB(1)}) == 0);
    CHECK(stored[0] == -1);

    // 2208 attractor: task path, event path, no-effect path.
    ResetWorld();
    Script()->ScriptBrainType = -1;
    CHECK(Run(2208, {-1, FB(5), 0, FB(1), FB(2), FB(3)},
              {"TEST"}) == 0);
    CHECK(compareResult == 1);
    CHECK(LogHas("GivePedScriptedTask"));
    CHECK(ctlGiveType == 0x8A0);
    ResetWorld();
    Script()->ScriptBrainType = 0;
    SetPos(Ped(0), 1, 2, 3);
    CHECK(Run(2208, {PedHandle(0), FB(5), 0, FB(0), FB(0),
                     FB(0)},
              {"TEST"}) == 1);
    CHECK(LogHas("RemoveFromActive"));
    CHECK(LogHas("AddToIdle"));
    CHECK(LogHas("Shutdown"));
    CHECK(LogHas("EventGroupAdd"));
    CHECK(LogHas("SetEffectInUse"));
    CHECK(ctlEventSeen &&
          *reinterpret_cast<int16*>(
              static_cast<char*>(ctlEventSeen) + 0x0E) == 0xE9);
    ResetWorld();
    ctlOutEffect = nullptr;
    Run(2208, {-1, FB(5), 0, FB(0), FB(0), FB(0)}, {"TEST"});
    CHECK(compareResult == 0);

    // 2221 entry-exit link + extra colour.
    ResetWorld();
    ctlEntryIndex = 1;
    At<void*>(Entry(1), 0x38) = Entry(2);
    At<uint8>(Entry(2), 0x32) = 3;
    At<uint8>(Entry(2), 0x33) = 2;
    Run(2221, {PedHandle(0), FB(0), FB(0), FB(10)});
    CHECK(At<uint8>(Ped(0), 0x4B) == 3);
    CHECK(At<void*>(Ped(0), 0x970) == Entry(1));
    CHECK(At<void*>(Entry(2), 0x38) == Entry(1));
    CHECK(LogHas("AddEntryExitToStack"));
    CHECK(ctlExtraColour == 1);

    // 2260 / 2404 menus (2404 scales width by scaleY: quirk).
    ResetWorld();
    Run(2260, {FB(320), FB(224), FB(160), 1, 2, 3, 4},
        {"DUMMY"});
    CHECK(ctlMenuType == 0);
    CHECK(std::string(ctlMenuTitle).empty());
    CHECK_F(ctlMenuFloats[0], 640);
    CHECK_F(ctlMenuFloats[2], 320);
    CHECK(stored[0] == 7);
    At<int32>(g_rsGlobal, 0xC) = 448;
    Run(2404, {FB(320), FB(224), FB(160), 1, 2, 3, 4},
        {"TITLE"});
    CHECK(ctlMenuType == 1);
    CHECK_F(ctlMenuFloats[2], 160);

    // 2267 insert menu consumes 13 labels.
    {
        std::vector<std::string> labels(13, "ITEM");
        Run(2267, {1, 0}, labels);
        CHECK(LogHas("InsertMenu"));
    }
    // 2283 sparks magnitude.
    Run(2283, {FB(0), FB(0), FB(0), FB(3), FB(4), FB(0), 5});
    CHECK_F(ctlSparksMag, 5);
    // 2292 player group followers.
    ResetWorld();
    ctlCount = 5;
    Run(2292, {2});
    CHECK(ctlRemoveN == 3);
    CHECK(At<uint8>(intelBuf, 0x57) == 2);

    // 2280 anim group vtable calls.
    ResetWorld();
    std::memset(vtableBuf, 0, sizeof(vtableBuf));
    At<void*>(modelInfoBuf, 0) = vtableBuf;
    static auto animIndexFn = [](void*) -> int32 { return 3; };
    static auto setAnimFn = [](void*, char*) { Log("SetAnim"); };
    static auto refreshFn = [](void*) { Log("RefreshAnim"); };
    At<void*>(vtableBuf, 0x78) =
        reinterpret_cast<void*>(+animIndexFn);
    At<void*>(vtableBuf, 0x68) =
        reinterpret_cast<void*>(+setAnimFn);
    At<void*>(vtableBuf, 0x70) =
        reinterpret_cast<void*>(+refreshFn);
    ctlAnimBlock = 9;
    Run(2280, {10}, {"ANIM"});
    CHECK(LogHas("SetAnim") && LogHas("RefreshAnim"));
    CHECK(LogHas("AddAnimGroup"));
    ctlAnimBlock = 3;
    Run(2280, {10}, {"ANIM"});
    CHECK(!LogHas("SetAnim"));

    // 2302 help widget, 2303 weapon, 2308 hud colour.
    ResetWorld();
    ctlQueued = 2;
    Run(2302);
    CHECK(compareResult == 1);
    g_widgets[162] = nullptr;
    Run(2302);
    CHECK(compareResult == 0);
    ResetWorld();
    At<uint8>(Object(1), 0x1AC) = 38;
    Run(2303, {ObjectHandle(1), 38});
    CHECK(compareResult == 1);
    ctlDamaged = true;
    Run(2303, {ObjectHandle(1), 57});
    CHECK(compareResult == 1);
    Run(2308, {5});
    CHECK(stored.size() == 4 && stored[0] == 10 &&
          stored[3] == 40);
    // 2309 lock / reset object.
    Run(2309, {ObjectHandle(1), 1});
    CHECK(LogHas("LockDoor"));
    At<int32>(Object(1), 0x74) = 9;
    At<uint32>(Object(1), 0x64) = 0xF;
    std::memset(vtableBuf, 0, sizeof(vtableBuf));
    At<void*>(Object(1), 0) = vtableBuf;
    static auto objFn = [](void*, bool) { Log("ObjectVCall28"); };
    At<void*>(vtableBuf, 0x28) = reinterpret_cast<void*>(+objFn);
    Run(2309, {ObjectHandle(1), 0});
    CHECK(At<int32>(Object(1), 0x74) == 0);
    CHECK(At<uint32>(Object(1), 0x64) == 0x3);
    CHECK(LogHas("ObjectVCall28"));

    // 2319/2320 streamed model, 2322 message formatting.
    ResetWorld();
    Run(2319, {5});
    CHECK(LogHas("SetMissionDoesntRequireModel"));
    Run(2320, {5});
    CHECK(LogHas("RemoveModel"));
    Run(2322, {1, 300, 400});
    CHECK(g_msgFormatting == 1 && g_msgCentre == 300 &&
          g_msgWidth == 400);
    // 2328 vehicle bit41 forces bit4 clear.
    At<uint64>(Vehicle(1), 0x568) = (1ull << 41) | (1ull << 4);
    Run(2328, {VehicleHandle(1), 1});
    CHECK(!(At<uint64>(Vehicle(1), 0x568) & (1ull << 4)));
    // 2332 ped using attractor.
    ctlPedUsing = Ped(2);
    Run(2332, {FB(0), FB(0), FB(0), FB(5), 0}, {"TEST"});
    CHECK(stored[0] == PedHandle(2));
    // 2333/2336 generic callees reached.
    Run(2333, {FB(0), FB(0), FB(0), FB(1), FB(1), FB(1)});
    CHECK(LogHas("SwitchRoadsOffInArea"));
    Run(2336, {FB(0), FB(0), FB(0), FB(1), FB(1), FB(1), 100, 1});
    CHECK(LogHas("VectorTrackLinear"));
    // 2344/2345 script brains.
    Run(2344, {3, 10, 20});
    CHECK(LogHas("AddNewScriptBrain"));
    Run(2345, {3, 0, 20, FB(5), 1});
    CHECK(LogHas("AddNewScriptBrain"));

    // 2350 water level fallback, 2355 camera time.
    ResetWorld();
    ctlWaterFound = false;
    Run(2350, {FB(0), FB(0), 0});
    CHECK_F(StoredF(0), -1000.0f);
    ctlWaterFound = true;
    ctlWater = 3.5f;
    Run(2350, {FB(0), FB(0), 1});
    CHECK_F(StoredF(0), 3.5f);
    At<float>(g_theCamera, 0xCF4) = 2000.0f;
    g_timerMs = 1000;
    Run(2355);
    CHECK(compareResult == 1);
    At<float>(g_theCamera, 0xCF4) =
        std::numeric_limits<float>::quiet_NaN();
    Run(2355);
    CHECK(compareResult == 0);

    // 2359 intro rectangle.
    ResetWorld();
    Run(2359, {FB(320), FB(224), FB(640), FB(448), 77},
        {"DUMMY"});
    CHECK(g_numIntroRectangles == 1);
    CHECK(At<int32>(g_introRectangles, 0) == 2);
    CHECK(At<int16>(g_introRectangles, 6) == -1);
    CHECK_F(At<float>(g_introRectangles, 8), 640);
    CHECK_F(At<float>(g_introRectangles, 0x10), 1280);
    CHECK(At<uint8>(g_introRectangles, 0x1F) == 0xBE);
    CHECK(At<int32>(g_introRectangles, 0x38) == 77);
    // 2361 attach rotation conversion.
    Run(2361, {VehicleHandle(1), ObjectHandle(1), FB(1), FB(2),
               FB(3), FB(90), FB(0), FB(180)});
    CHECK(LogHas("AttachEntityToEntity"));
    CHECK_F(ctlAttachRot.x, 1.5707964f);
    CHECK_F(ctlAttachRot.z, 3.1415927f);
    // 2362 garage flag, 2368 group byte, 2369 searchlight.
    ctlGarage = 2;
    Run(2362, {1}, {"GARAGE"});
    CHECK(At<uint8>(g_garages + 2 * 0xF4, 0x52) & 0x80);
    ctlActual = 3;
    Run(2368, {0, 1});
    CHECK(At<uint8>(g_pedGroups + 3 * 0x4A0, 8) == 1);
    ctlActual = 2;
    Run(2369, {0, 1});
    CHECK(At<uint8>(g_searchLightArray + 2 * 0x98, 1) == 1);

    // 2375 say, 2379 entry-exit name, 2380 coords.
    ResetWorld();
    ctlSay = 42;
    Run(2375, {PedHandle(0), 100});
    CHECK(stored[0] == 42);
    static char entryName[] = "GARAGE1";
    At<void*>(Ped(0), 0x970) = entryName;
    Run(2379, {PedHandle(0)});
    CHECK(std::string(varSlots[0]) == "GARAGE1");
    At<void*>(Ped(0), 0x970) = nullptr;
    Run(2379, {PedHandle(0)});
    CHECK(varSlots[0][0] == '\0');
    At<void*>(Ped(1), 0x970) = Entry(1);
    At<float>(Entry(1), 0x08) = 0;
    At<float>(Entry(1), 0x10) = 10;
    At<float>(Entry(1), 0x0C) = 20;
    At<float>(Entry(1), 0x14) = 40;
    At<int32>(Entry(1), 0x18) = 5;
    Run(2380, {PedHandle(1)});
    CHECK(stored.size() == 4);
    CHECK_F(StoredF(0), 5);
    CHECK_F(StoredF(1), 30);
    CHECK(stored[2] == 5 && stored[3] == 1);
    At<void*>(Entry(1), 0x38) = Entry(2);
    At<int32>(Entry(1), 0x20) = FB(1);
    At<int32>(Entry(1), 0x24) = FB(2);
    At<int32>(Entry(1), 0x28) = FB(3);
    At<float>(Entry(1), 0x2C) = 90;
    Run(2380, {PedHandle(1)});
    CHECK_F(StoredF(3), 1.5707964f);

    // 2384/2479 skip bool, 2390 max group.
    Run(2384, {FB(0), FB(0), FB(0), FB(0)});
    CHECK(ctlSkipBool == false);
    Run(2479, {FB(0), FB(0), FB(0), FB(0)});
    CHECK(ctlSkipBool == true);
    ctlMaxGroup = 7;
    Run(2390);
    CHECK(stored[0] == 7);

    // 2392-2394 pickups.
    ResetWorld();
    Run(2392, {FB(0), FB(0), FB(-200)});
    CHECK(ctlStat == 232 && ctlPickupModel == 111 &&
          ctlPickupType == 20);
    CHECK_F(ctlPickupZ, 10.5f);
    CHECK(stored[0] == 4242);
    Run(2393, {FB(0), FB(0), FB(5)});
    CHECK(ctlStat == 242 && ctlPickupModel == 222 &&
          ctlPickupType == 3);
    Run(2394, {FB(0), FB(0), FB(5)});
    CHECK(ctlStat == 244 && ctlPickupModel == 333);

    // 2395/2397 bit checks, 2396 particle order.
    At<uint64>(Object(1), 0x28) = 0;
    Run(2395, {ObjectHandle(1)});
    CHECK(compareResult == 1);
    At<uint64>(Ped(1), 0x58C) = 1ull << 35;
    Run(2397, {PedHandle(1)});
    CHECK(compareResult == 1);
    Run(2396, {FB(0), FB(0), FB(0), FB(0), FB(0), FB(1), FB(6),
               FB(7), FB(8), FB(9), FB(10), FB(11)});
    CHECK(LogHas("AddParticle"));
    CHECK_F(ctlFxMult[0], 6);
    CHECK_F(ctlFxMult[5], 1);
    CHECK_F(ctlFxMult[6], 11);
    CHECK_F(ctlParticleFloats[0], -1);
    CHECK_F(ctlParticleFloats[1], 1.2f);

    // 2398/2399 doors.
    ResetWorld();
    Run(2398, {VehicleHandle(1), 9, 3, 50});
    CHECK_F(ctlDoorOpen, 50);
    CHECK(At<uint8>(Vehicle(1), 0x928 + 0x0B) == 3);
    Run(2398, {VehicleHandle(1), 2, 1, -1});
    CHECK(LogHas("SetDoorStatus"));
    CHECK(ctlDoorStatusDoor == 2 && ctlDoorStatus == 1);
    CHECK(LogHas("SetDoorDamage"));
    At<int32>(Vehicle(1), 2 * 0x18 + 0x770 + 0x0C) = 99;
    Run(2399, {VehicleHandle(1), 2});
    CHECK(stored[0] == 99);
    At<int32>(Vehicle(1), 0x928 + 0x0C) = 77;
    Run(2399, {VehicleHandle(1), 9});
    CHECK(stored[0] == 77);

    // 2400/2450 pad bytes, 2401/2434 ped bits.
    ResetWorld();
    Run(2400, {0, 0});
    CHECK(At<uint8>(ctlPadBuf, 0x133) == 1);
    Run(2450, {0, 5});
    CHECK(At<uint8>(ctlPadBuf, 0x131) == 0);
    Run(2401, {PedHandle(1), 1});
    CHECK(At<uint64>(Ped(1), 0x58C) & (1ull << 36));
    Run(2434, {PedHandle(1), 2});
    CHECK(!(At<uint64>(Ped(1), 0x58C) & (1ull << 39)));
    Run(2434, {PedHandle(1), 3});
    CHECK(At<uint64>(Ped(1), 0x58C) & (1ull << 39));
    Run(2485, {PedHandle(1), 1});
    CHECK(At<uint64>(Ped(1), 0x58C) & (1ull << 44));
    Run(2480, {VehicleHandle(1), 1});
    CHECK(At<uint64>(Vehicle(1), 0x568) & (1ull << 53));

    // 2405/2406 swim, 2407/2408 facial, 2409 vehicle bit.
    ResetWorld();
    ctlSwim = swimBuf;
    Run(2405, {PedHandle(1)});
    CHECK(compareResult == 1);
    At<int16>(swimBuf, 0x12) = 4;
    Run(2406, {PedHandle(1)});
    CHECK(stored[0] == 4);
    ctlTaskSecondary = taskBuf;
    Run(2407, {PedHandle(1), 55});
    CHECK(ctlFacialArgs[0] == 7 && ctlFacialArgs[1] == 55 &&
          ctlFacialArgs[2] == -1);
    Run(2408, {PedHandle(1)});
    CHECK(LogHas("FacialStopAll"));
    At<uint32>(Vehicle(1), 0x568) = 1u << 10;
    Run(2409, {VehicleHandle(1)});
    CHECK(compareResult == 1);
    Run(2410, {1});
    CHECK(LogHas("SwitchPoliceHelis"));
    Run(2411);
    CHECK(LogHas("StoreVehicleMods"));
    Run(2412);
    CHECK(LogHas("RestoreVehicleMods"));

    // 2413 upgrade slots.
    ResetWorld();
    ctlUpgrade[1] = -1;
    ctlUpgrade[2] = 55;
    Run(2413, {VehicleHandle(1), 1});
    CHECK(stored[0] == 55);
    Run(2413, {VehicleHandle(1), 11});
    CHECK(stored[0] == -1);
    CHECK(!LogHas("GetUpgrade"));
    ctlRepl[20] = 66;
    Run(2413, {VehicleHandle(1), 16});
    CHECK(stored[0] == 66);
    Run(2413, {VehicleHandle(1), 99});
    CHECK(stored[0] == -1);
    // 2414 handling bit.
    At<uint8>(modelInfoBuf, 0x7A) = 2;
    At<uint32>(g_handling + 2 * 0xE0, 0xE4) = 1u << 25;
    Run(2414, {VehicleHandle(1)});
    CHECK(compareResult == 1);
    Run(2415, {VehicleHandle(1)});
    CHECK(compareResult == 0);
    // 2418 vs 2492 set-char bools.
    Run(2418, {PedHandle(1), FB(1), FB(2), FB(3)});
    CHECK(ctlSetCharA && !ctlSetCharB);
    Run(2492, {PedHandle(1), FB(1), FB(2), FB(3)});
    CHECK(!ctlSetCharA && !ctlSetCharB);
    // 2419 index range, 2421 law/model.
    ctlActual = 59;
    Run(2419, {0});
    CHECK(compareResult == 1);
    ctlActual = 60;
    Run(2419, {0});
    CHECK(compareResult == 0);
    ctlLaw = false;
    At<int16>(Vehicle(1), 0x32) = 0x197;
    Run(2421, {VehicleHandle(1)});
    CHECK(compareResult == 1);
    At<int16>(Vehicle(1), 0x32) = 10;
    Run(2421, {VehicleHandle(1)});
    CHECK(compareResult == 0);
    ctlLaw = true;
    Run(2421, {VehicleHandle(1)});
    CHECK(compareResult == 1);

    // 2422 effect destroy, 2423 brain range.
    ResetWorld();
    ctlActual = 3;
    At<void*>(g_effectArray + 3 * 0x10, 0x8) = effectBuf;
    Run(2422, {123});
    CHECK(LogHas("DestroyFxSystem"));
    CHECK(LogHas("RemoveScriptEffectSystem"));
    CHECK(LogHas("CleanupRemove") && ctlGiveType == 4);
    ctlBrain = true;
    Run(2423, {ObjectHandle(1)});
    CHECK(compareResult == 1);
    At<void*>(g_players, 0) = nullptr;
    Run(2423, {ObjectHandle(1)});
    CHECK(compareResult == 0);

    // 2424 decision maker copy / existing peek.
    ResetWorld();
    ctlActualQueue = {2, -1};
    ctlPeek = 777;
    ctlCopy = 8;
    ctlNewRef = 99;
    g_pPedDecisionTypes = nullptr;
    Run(2424, {5});
    CHECK(stored[0] == 99);
    CHECK(LogHas("CopyDecisionMaker"));
    CHECK(LogHas("AddToResourceManager"));
    CHECK(g_pPedDecisionTypes != nullptr);
    ctlActualQueue = {2, 5};
    ctlPeek = 123;
    Run(2424, {5});
    CHECK(stored[0] == 123);
    CHECK(!LogHas("CopyDecisionMaker"));

    // 2426-2429 audio/model byte, 2432 fire, 2435/2462 flags.
    ResetWorld();
    Run(2426, {FB(0), FB(0), FB(0), 9});
    CHECK(LogHas("ReportMissionAudioEvent"));
    Run(2427, {ObjectHandle(1), 9});
    CHECK(LogHas("ReportMissionAudioEvent"));
    Run(2428, {1, ObjectHandle(1)});
    CHECK(LogHas("AttachMissionAudioToObject"));
    At<uint8>(modelInfoBuf, 0x658) = 0xAB;
    Run(2429, {VehicleHandle(1)});
    CHECK(stored[0] == 0xAB);
    Run(2432, {FB(0), FB(0), FB(0), FB(5)});
    CHECK(LogHas("ExtinguishPoint"));
    Run(2438);
    CHECK(LogHas("ClearAllScriptFireFlags"));
    Run(2435, {0});
    CHECK(g_onlyGang == 1);
    Run(2462, {1});
    CHECK(g_dontCops == 0);

    // 2437 nearest object into ped field.
    ResetWorld();
    SetPos(Object(0), 3, 0, 0);
    SetPos(Object(1), 1, 0, 0);
    ctlFindCount = 2;
    ctlFindEntities[0] = Object(0);
    ctlFindEntities[1] = Object(1);
    At<int32>(g_usedObjects + 5 * 0x1C, 0x18) = 321;
    Run(2437, {FB(0), FB(0), FB(0), FB(10), -5, 0,
               PedHandle(0)});
    CHECK(ctlFindModel == 321);
    CHECK(At<void*>(Ped(0), 0x180) == Object(1));
    Run(2437, {FB(0), FB(0), FB(0), FB(10), -5, 1,
               PedHandle(0)});
    CHECK(At<void*>(Ped(0), 0x180) == nullptr);

    // 2439 linked vehicle handle, 2440 remap, 2442 gunshot.
    ResetWorld();
    At<void*>(Vehicle(1), 0x558) = Vehicle(2);
    At<uint8>(Vehicle(2), 0x5A) = 2;
    Run(2439, {VehicleHandle(1)});
    CHECK(stored[0] == VehicleHandle(2));
    At<uint8>(Vehicle(2), 0x5A) = 1;
    Run(2439, {VehicleHandle(1)});
    CHECK(stored[0] == -1);
    ctlRemap = 12;
    Run(2440, {VehicleHandle(1)});
    CHECK(stored[0] == 12);
    Run(2442, {FB(42.5f)});
    CHECK_F(g_gunShotRange, 42.5f);

    // 2443/2444 variable concatenation limits.
    ResetWorld();
    std::strcpy(varSlots[0], "abc");
    std::strcpy(varSlots[1], "def");
    std::strcpy(varSlots[2], "X");
    Run(2443);
    CHECK(std::string(varSlots[2]) == "abcdef");
    std::strcpy(varSlots[0], "abcd");
    std::strcpy(varSlots[1], "efgh");
    std::strcpy(varSlots[2], "X");
    Run(2444);
    CHECK(std::string(varSlots[2]) == "X");
    std::strcpy(varSlots[1], "efg");
    Run(2444);
    CHECK(std::string(varSlots[2]) == "abcdefg");

    // 2445 offset, 2446 entry flag, 2449 pause, 2452/2453.
    ResetWorld();
    ctlOffset = 2.5f;
    Run(2445, {VehicleHandle(1)});
    CHECK_F(StoredF(0), 2.5f);
    Run(2446, {4, 1}, {"DOOR"});
    CHECK(LogHas("SetEntryExitFlag"));
    Run(2449, {1});
    CHECK(LogHas("PauseBeatTrack"));
    Run(2452, {FB(0), FB(0), FB(0)});
    CHECK(LogHas("MarkRoadNodeAsDontWander"));
    Run(2453);
    CHECK(LogHas("UnMarkAllRoadNodesAsDontWander"));
    // 2454 checkpoint, 2455/2456 stats from int params.
    ctlActual = 1;
    At<void*>(g_checkpointArray + 0x10, 0x8) = effectBuf;
    At<uint32>(effectBuf, 4) = 777;
    Run(2454, {0, FB(90)});
    CHECK(LogHas("SetHeading"));
    Run(2455, {42});
    CHECK(ctlStat == 228);
    CHECK_F(ctlStatValue, 42);
    Run(2456, {3});
    CHECK(ctlStat == 224);
    CHECK_F(ctlStatValue, 3);
    // 2458 vehicle bits, 2459 playback, 2460 shake, 2461.
    Run(2458, {VehicleHandle(1), 1});
    CHECK(At<uint64>(Vehicle(1), 0x28) & 1);
    CHECK(At<uint32>(Vehicle(1), 0x64) & 2);
    Run(2459, {VehicleHandle(1)});
    CHECK(LogHas("ChangeCarPlaybackToUseAI"));
    Run(2460, {1, FB(0.5f), FB(2)});
    CHECK(LogHas("AddShakeSimple"));
    g_nightVision = 1;
    Run(2461);
    CHECK(compareResult == 1);

    // 2463 ignore-weapon task / ped bit41, 2464 pick up.
    ResetWorld();
    Run(2463, {-1, 1});
    CHECK(LogHas("GivePedScriptedTask"));
    CHECK(ctlGiveHandle == -1 && ctlGiveType == 0x99F);
    CHECK(ctlGiveTask &&
          At<uint8>(ctlGiveTask, 0x10) == 1);
    Run(2463, {PedHandle(1), 1});
    CHECK(At<uint64>(Ped(1), 0x58C) & (1ull << 41));
    Run(2464);
    CHECK(ctlPickUpId == 0x9A0);
    // 2465 drop held entity (vtable type 0x133).
    std::memset(vtableBuf, 0, sizeof(vtableBuf));
    std::memset(taskBuf, 0, sizeof(taskBuf));
    At<void*>(taskBuf, 0) = vtableBuf;
    static auto typeFn = [](void*) -> int32 { return 0x133; };
    static auto abortFn = [](void*, void*, int32, void*) {
        Log("TaskVCall38");
    };
    At<void*>(vtableBuf, 0x28) = reinterpret_cast<void*>(+typeFn);
    At<void*>(vtableBuf, 0x38) =
        reinterpret_cast<void*>(+abortFn);
    ctlTaskSecondary = taskBuf;
    Run(2465, {PedHandle(1), 1});
    CHECK(LogHas("DropEntity"));
    CHECK(ctlDropPed == Ped(1) && ctlDropFlag);
    CHECK(LogHas("TaskVCall38"));
    // 2466 clean up object.
    At<void*>(Object(1), 0x20) = effectBuf;
    Run(2466, {ObjectHandle(1)});
    CHECK(LogHas("CleanUpThisObject"));
    CHECK(LogHas("RpClumpForAllAtomics"));
    CHECK(At<uint32>(Object(1), 0x1A4) & 0x400000);
    CHECK(LogHas("CleanupRemove") && ctlGiveType == 3);

    // 2467-2478 misc.
    ResetWorld();
    Run(2467, {1});
    CHECK(g_bDrawCrossHair == 1);
    Run(2468, {1, 2, 3}, {"A", "B", "C"});
    CHECK(LogHas("SetUpConversationNode"));
    Run(2470, {1});
    CHECK(g_radarBlip == 1);
    At<uint8>(Ped(1), 0x585) = 0x80;
    At<uint8>(Ped(1), 0x930) = 2;
    Run(2472, {PedHandle(1)});
    CHECK(compareResult == 1);
    Run(2473, {}, {"LABEL"});
    CHECK(stored[0] == 0x1234);
    Run(2474, {5}, {"A"});
    CHECK(LogHas("SetUpConversationNode"));
    ctlPassenger = Ped(2);
    Run(2475, {VehicleHandle(1), 100});
    CHECK(LogHas("Say"));
    Run(2476, {1});
    CHECK(g_hideBlips == 1);
    At<int32>(g_theCamera, 0xB8) = 9;
    Run(2477, {4});
    CHECK(At<int32>(g_theCamera, 0xB8) == 9);
    Run(2477, {6});
    CHECK(At<int32>(g_theCamera, 0xB8) == 6);
    At<uint8>(Ped(1), 0x585) = 1;
    At<void*>(Ped(1), 0x708) = effectBuf;
    At<int32>(effectBuf, 0x734) = 6;
    Run(2478, {PedHandle(1)});
    CHECK(compareResult == 1);

    // 2482 random car, 2483 int field, 2484 entry flag,
    // 2487 zone flag, 2488 blood.
    ResetWorld();
    ctlCarModel = 10;
    At<int8>(modelInfoBuf, 0x7D) = -3;
    Run(2482, {1});
    CHECK(stored.size() == 2 && stored[0] == 10 &&
          stored[1] == -3);
    ctlCarModel = -1;
    Run(2482, {0});
    CHECK(stored[0] == -1 && stored[1] == -1);
    At<int32>(Vehicle(1), 0x684) = 12345;
    Run(2483, {VehicleHandle(1)});
    CHECK(stored[0] == 12345);
    ctlEntryIndex = 2;
    Run(2484, {FB(0), FB(0), FB(5), 4, 1});
    CHECK(LogHas("SetEntryExitFlagWithIndex"));
    ctlZone = 1;
    At<uint16>(g_navZones + 0x20, 0x1C) = 2;
    Run(2487, {1}, {"ZONE"});
    {
        uint16 flags;
        std::memcpy(&flags, g_zoneInfos + 2 * 0x11 + 0xF, 2);
        CHECK(flags & 0x80);
    }
    At<float>(Ped(1), 0x188) = 0.75f;
    Run(2488, {FB(0), FB(0), FB(0), FB(0), FB(0), FB(1), 3,
               PedHandle(1)});
    CHECK(LogHas("AddBlood"));
    CHECK_F(ctlBloodAmount, 0.75f);

    // 2489-2498 misc globals/checks.
    ResetWorld();
    Run(2489, {0});
    CHECK(g_dontDisplayVehicle == 1);
    Run(2490, {1});
    CHECK(g_dontDisplayArea == 0);
    ctlDoorStatus = 1;
    Run(2491, {VehicleHandle(1), 2});
    CHECK(compareResult == 1 && ctlDoorStatusDoor == 2);
    Run(2493, {1});
    CHECK(At<uint8>(scriptBuf, 0x118) == 1);
    CHECK(g_miniGame == 1 && g_displayHelp == 0);
    Run(2494);
    CHECK(compareResult == 1);
    Run(2495, {411});
    CHECK(g_forceCarModel == 411);
    Run(2497, {0x1FF});
    CHECK(g_addNextBrief == 0xFF);
    Run(2498);
    CHECK(LogHas("FailKillFrenzy"));

    // 2496 vehicle in angled area.
    ResetWorld();
    ctlAngle = 0;
    SetPos(Vehicle(1), 5, 0, 0);
    SetPos(Vehicle(2), 6, 0, 0);
    ctlAppearance = 1;
    Run(2496, {FB(0), FB(-10), FB(10), FB(-10), FB(20), 10});
    CHECK(stored[0] == VehicleHandle(2));
    Run(2496, {FB(0), FB(-10), FB(10), FB(-10), FB(20), 999});
    CHECK(stored[0] == -1);
    // 2499 law vehicle in box.
    ResetWorld();
    ctlLaw = true;
    SetPos(Vehicle(1), 0, 0, 0);
    Run(2499, {FB(-10), FB(-10), FB(-10), FB(10), FB(10),
               FB(10)});
    CHECK(compareResult == 1);
    At<uint16>(Vehicle(1), 0x32) = 0x1AE;
    Run(2499, {FB(-10), FB(-10), FB(-10), FB(10), FB(10),
               FB(10)});
    CHECK(compareResult == 0);
    At<uint16>(Vehicle(1), 0x32) = 10;
    SetPos(Vehicle(1), 0, 0,
           std::numeric_limits<float>::quiet_NaN());
    Run(2499, {FB(-10), FB(-10), FB(-10), FB(10), FB(10),
               FB(10)});
    CHECK(compareResult == 0);

    // IsVecIn2d/3dAngledArea incl. quirks.
    ResetWorld();
    ctlAngle = -1.5707964f; // +pi/2 -> 0, extrusion (0,-depth)
    {
        CVector v(5, -2, 0);
        CHECK(IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        v = CVector(5, 2, 0);
        CHECK(!IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        v = CVector(0, 0, 0);
        CHECK(IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        v = CVector(10, -5, 0);
        CHECK(IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        // Degenerate segment: dx forced to 1, dy kept (0).
        v = CVector(0, -2, 0);
        CHECK(IsVecIn2dAngledArea(v, 0, 0, 0, 0, 5));
        v = CVector(1, -2, 0);
        CHECK(!IsVecIn2dAngledArea(v, 0, 0, 0, 0, 5));
        // NaN projection enters second test, still outside.
        v = CVector(std::numeric_limits<float>::quiet_NaN(), -2,
                    0);
        CHECK(!IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        // Debug draw always when DbgFlag set.
        g_dbgFlag = 1;
        log_.clear();
        v = CVector(5, 2, 0);
        CHECK(!IsVecIn2dAngledArea(v, 0, 0, 10, 0, 5));
        CHECK(LogHas("DrawDebug"));
        CHECK_F(ctlDrawArgs[4], 10);
        CHECK_F(ctlDrawArgs[5], -5);
        g_dbgFlag = 0;
        // 3d z range, order-free, NaN z passes.
        v = CVector(5, -2, 3);
        CHECK(IsVecIn3dAngledArea(v, 0, 0, 5, 10, 0, 1, 5));
        v = CVector(5, -2, 6);
        CHECK(!IsVecIn3dAngledArea(v, 0, 0, 1, 10, 0, 5, 5));
        v = CVector(5, -2,
                    std::numeric_limits<float>::quiet_NaN());
        CHECK(IsVecIn3dAngledArea(v, 0, 0, 1, 10, 0, 5, 5));
    }

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all script12 free tests passed\n");
    return 0;
}
