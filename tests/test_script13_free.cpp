// Host tests for Script13Free (Control/script13.cpp, 2
// functions: the 2500 and 2600 opcode handlers, the latter
// also implementing 2700..2704; reversed, NOT
// device-verified). Stub practice follows
// tests/test_script12_free.cpp: weak out-of-line stubs for
// external symbols, strong typed stubs where the test drives
// behaviour, data symbols defined here with their original
// mangled names. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs: sprintf/strcasecmp/strncpy/operator new
// are the real ones. The generated section (data storage +
// weak inert stubs for the remaining externals) is inlined
// below so the file is self-contained.

#undef NDEBUG
#include "../source/game/Core/Script13Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
static int LogCount(const char* sub) {
    int n = 0;
    for (auto& s : log_)
        if (s.find(sub) != std::string::npos)
            n++;
    return n;
}
static long ctlGeneric;

// ---- controllable stub state ----
static std::vector<int32> ctlParams;
static std::size_t ctlParamCursor;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static std::vector<int32> stored;
static int32 compareResult;
static int32 ctlInputType;
static float ctlWidgetValue;
static float ctlStringWidth;
static float ctlFontHeight;
static bool ctlWidgetPosOk;
static float ctlWidgetPos[4];
static void* ctlPlayerPed;
static void* ctlPlayerVehicle;
alignas(16) static char ctlPadBuf[1024];
static uint16 ctlTextBuf[512];
static bool ctlReleased;
static int32 ctlActual;
static int32 ctlGenerator;
static int32 ctlMarker;
static void* ctlSwim;
static int ctlSwimCalls;
static int32 ctlSay;
static std::vector<void*> ctlTaskQueue;
static std::size_t ctlTaskCursor;
static void* ctlGroup;
static int32 ctlCount;
static int32 ctlColour;
static int32 ctlStation;
static char ctlPlate[64];
static int ctlHelpCalls;
static int32 ctlHelpArgs[4];
static float ctlShopPos[4];
static char ctlTexture[160];
static int32 ctlSaveType;
static char ctlSaveName[64];
static float ctlLight[4];
static float ctlStatValue;
static int32 ctlStatId;
static int32 ctlFollowTime;
static int32 ctlFollowA;
static bool ctlPedDead;

// ---- generated data-symbol storage ----
alignas(16) char g_data0[131072] asm("AudioEngine");
alignas(16) char g_data1[131072] asm("DoMissionSkip");
alignas(16) char g_data2[131072] asm("FrontEndMenuManager");
alignas(16) char g_data3[131072] asm("IsOddJob");
alignas(16) char g_data4[131072] asm("MousePointerStateHelper");
alignas(16) char g_data5[131072] asm("RsGlobal");
int32 g_scriptParams[64] asm("ScriptParams");
alignas(16) char g_data7[131072] asm("SkipIntroCutscene");
alignas(16) char g_data8[131072] asm("SkipToMissionNumber");
alignas(16) char g_data9[131072] asm("SkipToMissionPage");
alignas(16) char g_data10[131072] asm("TheCamera");
alignas(16) char g_data11[131072] asm("TheText");
alignas(16) char g_data12[131072] asm("_ZN10CCullZones22bMilitaryZonesDisabledE");
alignas(16) char g_data13[131072] asm("_ZN10CGameLogic22bScriptCoopGameGoingOnE");
void* g_modelInfoPtrs[4096] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char g_data15[131072] asm("_ZN10CPedGroups9ms_groupsE");
alignas(16) char g_data16[131072] asm("_ZN11CTheScripts14IntroTextLinesE");
alignas(16) char g_data17[131072] asm("_ZN11CTheScripts14bDrawCrossHairE");
alignas(16) char g_data18[131072] asm("_ZN11CTheScripts15UsedObjectArrayE");
alignas(16) char g_data19[131072] asm("_ZN11CTheScripts16ScriptsForBrainsE");
alignas(16) char g_data20[131072] asm("_ZN11CTheScripts19bMiniGameInProgressE");
alignas(16) char g_data21[131072] asm("_ZN11CTheScripts22ScriptSearchLightArrayE");
alignas(16) char g_data22[131072] asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
alignas(16) char g_data23[131072] asm("_ZN11CTheScripts26bDrawOddJobTitleBeforeFadeE");
alignas(16) char g_data24[131072] asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
alignas(16) char g_data25[131072] asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
alignas(16) char g_data26[131072] asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
alignas(16) char g_data27[131072] asm("_ZN12CPostEffects22m_bSavePhotoFromScriptE");
alignas(16) char g_data28[131072] asm("_ZN14MobileSettings8settingsE");
void* g_widgets[512] asm("_ZN15CTouchInterface10m_pWidgetsE");
alignas(16) char g_data30[131072] asm("_ZN17CTheCarGenerators17CarGeneratorArrayE");
alignas(16) char g_data31[131072] asm("_ZN17CTheCarGenerators21m_SpecialPlateHandlerE");
alignas(16) char g_data32[131072] asm("_ZN19CDecisionMakerTypes11m_bIsActiveE");
void* g_data33 asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
alignas(16) char g_data34[131072] asm("_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE");
alignas(16) char g_data35[131072] asm("_ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE");
alignas(16) char g_data36[131072] asm("_ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE");
alignas(16) char g_data37[131072] asm("_ZN4CHud31bScriptForceDisplayWithCountersE");
alignas(16) char g_data38[131072] asm("_ZN4CPad23NewMouseControllerStateE");
alignas(16) char g_data39[131072] asm("_ZN6CCheat15m_aCheatsActiveE");
void* g_cheatFunctions[512] asm("_ZN6CCheat17m_aCheatFunctionsE");
void* g_data41 asm("_ZN6CPools11ms_pPedPoolE");
void* g_data42 asm("_ZN6CPools14ms_pObjectPoolE");
void* g_data43 asm("_ZN6CPools15ms_pVehiclePoolE");
alignas(16) char g_data44[131072] asm("_ZN6CWorld13PlayerInFocusE");
alignas(16) char g_data45[131072] asm("_ZN6CWorld7PlayersE");
alignas(16) char g_data46[131072] asm("_ZN7CObject31bAircraftCarrierSamSiteDisabledE");
alignas(16) char g_data47[131072] asm("_ZN7CWeapon13ms_bTakePhotoE");
alignas(16) char g_data48[131072] asm("_ZN7CWeapon18m_nTakePhotoFramesE");
alignas(16) char g_data49[131072] asm("_ZN8CGarages10NoRespraysE");
alignas(16) char g_data50[131072] asm("_ZN8CPickups8aPickUpsE");
alignas(16) char g_data51[131072] asm("_ZN8CVehicle23ms_fRailTrackResistanceE");
alignas(16) char g_data52[131072] asm("_ZN8CVehicle24ms_forceVehicleLightsOffE");
alignas(16) char g_data53[131072] asm("_ZN8CVehicle30ms_fRailTrackResistanceDefaultE");
alignas(16) char g_data54[131072] asm("currentMissionPage");
alignas(16) char g_data55[131072] asm("currentSkipToMissionNumber");
alignas(16) char g_data56[131072] asm("gAllowScriptedFixedCameraCollision");
alignas(16) char g_data57[131072] asm("g_LoadMonitor");
alignas(16) char g_data58[131072] asm("missionLabel");
alignas(16) char g_data59[131072] asm("missionReplaySetting");
alignas(16) char g_data60[131072] asm("mod_HandlingManager");
alignas(16) char g_data61[131072] asm("numMissions");

// ---- generated weak inert stubs (log + ctlGeneric) ----
__attribute__((weak)) long stubGen0(...) asm("_Z13CorrectAspectRfS_S_S_");
__attribute__((weak)) long stubGen0(...) { Log("CorrectAspect(float&, float&, float&, float&)"); return ctlGeneric; }
__attribute__((weak)) long stubGen1(...) asm("_Z14IsGameResumingb");
__attribute__((weak)) long stubGen1(...) { Log("IsGameResuming(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen2(...) asm("_Z16FindPlayerWantedi");
__attribute__((weak)) long stubGen2(...) { Log("FindPlayerWanted(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen4(...) asm("_Z22GetPedAttractorManagerv");
__attribute__((weak)) long stubGen4(...) { Log("GetPedAttractorManager()"); return ctlGeneric; }
__attribute__((weak)) long stubGen5(...) asm("_ZN10C3dMarkers18User3dMarkerDeleteEi");
__attribute__((weak)) long stubGen5(...) { Log("C3dMarkers::User3dMarkerDelete(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen6(...) asm("_ZN10CGameLogic30IsSkipWaitingForScriptToFadeInEv");
__attribute__((weak)) long stubGen6(...) { Log("CGameLogic::IsSkipWaitingForScriptToFadeIn()"); return ctlGeneric; }
__attribute__((weak)) long stubGen7(...) asm("_ZN10CGameLogic33DoWeaponStuffAtStartOf2PlayerGameEb");
__attribute__((weak)) long stubGen7(...) { Log("CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen8(...) asm("_ZN10CGameLogic9SetUpSkipE7CVectorfbP8CVehicleb");
__attribute__((weak)) long stubGen8(...) { Log("CGameLogic::SetUpSkip(CVector, float, bool, CVehicle*, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen9(...) asm("_ZN10CModelInfo10IsCarModelEi");
__attribute__((weak)) long stubGen9(...) { Log("CModelInfo::IsCarModel(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen10(...) asm("_ZN10CPlayerPed23ForceGroupToNeverFollowEb");
__attribute__((weak)) long stubGen10(...) { Log("CPlayerPed::ForceGroupToNeverFollow(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen11(...) asm("_ZN10CPlayerPed24ForceGroupToAlwaysFollowEb");
__attribute__((weak)) long stubGen11(...) { Log("CPlayerPed::ForceGroupToAlwaysFollow(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen12(...) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
__attribute__((weak)) long stubGen12(...) { Log("CStreaming::LoadAllRequestedModels(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen13(...) asm("_ZN10CStreaming9LoadSceneERK7CVector");
__attribute__((weak)) long stubGen13(...) { Log("CStreaming::LoadScene(CVector const&)"); return ctlGeneric; }
__attribute__((weak)) long stubGen14(...) asm("_ZN11CAutomobile14NitrousControlEa");
__attribute__((weak)) long stubGen14(...) { Log("CAutomobile::NitrousControl(signed char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen15(...) asm("_ZN11CMenuSystem14SetColumnWidthEhht");
__attribute__((weak)) long stubGen15(...) { Log("CMenuSystem::SetColumnWidth(unsigned char, unsigned char, unsigned short)"); return ctlGeneric; }
__attribute__((weak)) long stubGen16(...) asm("_ZN11CMenuSystem16HighlightOneItemEhhh");
__attribute__((weak)) long stubGen16(...) { Log("CMenuSystem::HighlightOneItem(unsigned char, unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen17(...) asm("_ZN11CMenuSystem17IsCarColourInGridEhh");
__attribute__((weak)) long stubGen17(...) { Log("CMenuSystem::IsCarColourInGrid(unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen18(...) asm("_ZN11CMenuSystem17SetActiveMenuItemEha");
__attribute__((weak)) long stubGen18(...) { Log("CMenuSystem::SetActiveMenuItem(unsigned char, signed char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen19(...) asm("_ZN11CMenuSystem21FindCarColourFromGridEhh");
__attribute__((weak)) long stubGen19(...) { Log("CMenuSystem::FindCarColourFromGrid(unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen20(...) asm("_ZN11CPopulation19ManageAllPopulationEv");
__attribute__((weak)) long stubGen20(...) { Log("CPopulation::ManageAllPopulation()"); return ctlGeneric; }
__attribute__((weak)) long stubGen21(...) asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
__attribute__((weak)) long stubGen21(...) { Log("CTheScripts::IsPlayerOnAMission()"); return ctlGeneric; }
__attribute__((weak)) long stubGen22(...) asm("_ZN12CAudioEngine11RetuneRadioEa");
__attribute__((weak)) long stubGen22(...) { Log("CAudioEngine::RetuneRadio(signed char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen23(...) asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP4CPed");
__attribute__((weak)) long stubGen23(...) { Log("CAudioEngine::ReportMissionAudioEvent(unsigned short, CPed*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen24(...) asm("_ZN12CAudioEngine23ReportMissionAudioEventEtP8CVehicle");
__attribute__((weak)) long stubGen24(...) { Log("CAudioEngine::ReportMissionAudioEvent(unsigned short, CVehicle*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen25(...) asm("_ZN12CAudioEngine28AttachMissionAudioToPhysicalEhP9CPhysical");
__attribute__((weak)) long stubGen25(...) { Log("CAudioEngine::AttachMissionAudioToPhysical(unsigned char, CPhysical*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen26(...) asm("_ZN12CMenuManager18HasLanguageChangedEv");
__attribute__((weak)) long stubGen26(...) { Log("CMenuManager::HasLanguageChanged()"); return ctlGeneric; }
__attribute__((weak)) long stubGen28(...) asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) long stubGen28(...) { Log("CTaskManager::SetTask(CTask*, int, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen29(...) asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) long stubGen29(...) { Log("CCarEnterExit::ComputeTargetDoorToExit(CVehicle const&, CPed const&)"); return ctlGeneric; }
__attribute__((weak)) long stubGen30(...) asm("_ZN14CConversations21SetUpConversationNodeEPcS0_S0_iii");
__attribute__((weak)) long stubGen30(...) { Log("CConversations::SetUpConversationNode(char*, char*, char*, int, int, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen31(...) asm("_ZN14CConversations25DoneSettingUpConversationEb");
__attribute__((weak)) long stubGen31(...) { Log("CConversations::DoneSettingUpConversation(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen32(...) asm("_ZN14CWeaponEffects18ClearAllCrosshairsEv");
__attribute__((weak)) long stubGen32(...) { Log("CWeaponEffects::ClearAllCrosshairs()"); return ctlGeneric; }
__attribute__((weak)) long stubGen33(...) asm("_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE");
__attribute__((weak)) long stubGen33(...) { Log("CTouchInterface::DeleteWidget(CTouchInterface::WidgetIDs)"); return ctlGeneric; }
__attribute__((weak)) long stubGen34(...) asm("_ZN15CTouchInterface12IsSwipedLeftENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen34(...) { Log("CTouchInterface::IsSwipedLeft(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen35(...) asm("_ZN15CTouchInterface13AddButtonFlagENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen35(...) { Log("CTouchInterface::AddButtonFlag(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen36(...) asm("_ZN15CTouchInterface13AddWidgetFlagENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen36(...) { Log("CTouchInterface::AddWidgetFlag(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen37(...) asm("_ZN15CTouchInterface13IsSwipedRightENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen37(...) { Log("CTouchInterface::IsSwipedRight(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen38(...) asm("_ZN15CTouchInterface13SetWidgetInfoENS_9WidgetIDsEPcfbbbbi");
__attribute__((weak)) long stubGen38(...) { Log("CTouchInterface::SetWidgetInfo(CTouchInterface::WidgetIDs, char*, float, bool, bool, bool, bool, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen39(...) asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi");
__attribute__((weak)) long stubGen39(...) { Log("CTouchInterface::IsDoubleTapped(CTouchInterface::WidgetIDs, bool, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen40(...) asm("_ZN15CTouchInterface14SetSliderRangeENS_9WidgetIDsEff");
__attribute__((weak)) long stubGen40(...) { Log("CTouchInterface::SetSliderRange(CTouchInterface::WidgetIDs, float, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen41(...) asm("_ZN15CTouchInterface14SetWidgetInfo2ENS_9WidgetIDsEiiiiPcS1_");
__attribute__((weak)) long stubGen41(...) { Log("CTouchInterface::SetWidgetInfo2(CTouchInterface::WidgetIDs, int, int, int, int, char*, char*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen42(...) asm("_ZN15CTouchInterface14SetWidgetValueENS_9WidgetIDsEf");
__attribute__((weak)) long stubGen42(...) { Log("CTouchInterface::SetWidgetValue(CTouchInterface::WidgetIDs, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen43(...) asm("_ZN15CTouchInterface15GetWidgetValue2ENS_9WidgetIDsEPfS1_");
__attribute__((weak)) long stubGen43(...) { Log("CTouchInterface::GetWidgetValue2(CTouchInterface::WidgetIDs, float*, float*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen44(...) asm("_ZN15CTouchInterface15SetEquippedItemENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen44(...) { Log("CTouchInterface::SetEquippedItem(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen45(...) asm("_ZN15CTouchInterface15SetWidgetValue2ENS_9WidgetIDsEff");
__attribute__((weak)) long stubGen45(...) { Log("CTouchInterface::SetWidgetValue2(CTouchInterface::WidgetIDs, float, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen46(...) asm("_ZN15CTouchInterface15SetWidgetValue3ENS_9WidgetIDsEfff");
__attribute__((weak)) long stubGen46(...) { Log("CTouchInterface::SetWidgetValue3(CTouchInterface::WidgetIDs, float, float, float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen48(...) asm("_ZN15CTouchInterface16RemoveButtonFlagENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen48(...) { Log("CTouchInterface::RemoveButtonFlag(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen49(...) asm("_ZN15CTouchInterface16RemoveWidgetFlagENS_9WidgetIDsEi");
__attribute__((weak)) long stubGen49(...) { Log("CTouchInterface::RemoveWidgetFlag(CTouchInterface::WidgetIDs, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen51(...) asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
__attribute__((weak)) long stubGen51(...) { Log("CTouchInterface::IsTouched(CTouchInterface::WidgetIDs, CVector2D*, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen52(...) asm("_ZN15CWidgetHelpText14IsStringQueuedEPt");
__attribute__((weak)) long stubGen52(...) { Log("CWidgetHelpText::IsStringQueued(unsigned short*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen53(...) asm("_ZN17CEntryExitManager20EnableBurglaryHousesEb");
__attribute__((weak)) long stubGen53(...) { Log("CEntryExitManager::EnableBurglaryHouses(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen54(...) asm("_ZN17CScriptsForBrains31SwitchAllObjectBrainsWithThisIDEab");
__attribute__((weak)) long stubGen54(...) { Log("CScriptsForBrains::SwitchAllObjectBrainsWithThisID(signed char, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen55(...) asm("_ZN19CDecisionMakerTypesC2Ev");
__attribute__((weak)) long stubGen55(...) { Log("CDecisionMakerTypes::CDecisionMakerTypes()"); return ctlGeneric; }
__attribute__((weak)) long stubGen56(...) asm("_ZN19CPedGroupMembership16RemoveNFollowersEi");
__attribute__((weak)) long stubGen56(...) { Log("CPedGroupMembership::RemoveNFollowers(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen58(...) asm("_ZN21CAEVehicleAudioEntity16EnableHelicoptorEv");
__attribute__((weak)) long stubGen58(...) { Log("CAEVehicleAudioEntity::EnableHelicoptor()"); return ctlGeneric; }
__attribute__((weak)) long stubGen59(...) asm("_ZN21CAEVehicleAudioEntity17DisableHelicoptorEv");
__attribute__((weak)) long stubGen59(...) { Log("CAEVehicleAudioEntity::DisableHelicoptor()"); return ctlGeneric; }
__attribute__((weak)) long stubGen60(...) asm("_ZN22CTaskComplexUseGogglesC1Ev");
__attribute__((weak)) long stubGen60(...) { Log("CTaskComplexUseGoggles::CTaskComplexUseGoggles()"); return ctlGeneric; }
__attribute__((weak)) long stubGen61(...) asm("_ZN23CAEPedSpeechAudioEntity18EnableAllPedSpeechEv");
__attribute__((weak)) long stubGen61(...) { Log("CAEPedSpeechAudioEntity::EnableAllPedSpeech()"); return ctlGeneric; }
__attribute__((weak)) long stubGen62(...) asm("_ZN23CAEPedSpeechAudioEntity19DisableAllPedSpeechEv");
__attribute__((weak)) long stubGen62(...) { Log("CAEPedSpeechAudioEntity::DisableAllPedSpeech()"); return ctlGeneric; }
__attribute__((weak)) long stubGen63(...) asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih");
__attribute__((weak)) long stubGen63(...) { Log("CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(CPed*, int, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen64(...) asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
__attribute__((weak)) long stubGen64(...) { Log("CTaskSimpleCarSetPedOut::ProcessPed(CPed*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen65(...) asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
__attribute__((weak)) long stubGen65(...) { Log("CTaskSimpleCarSetPedOut::CTaskSimpleCarSetPedOut(CVehicle*, int, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen66(...) asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
__attribute__((weak)) long stubGen66(...) { Log("CTaskSimpleCarSetPedOut::~CTaskSimpleCarSetPedOut()"); return ctlGeneric; }
__attribute__((weak)) long stubGen68(...) asm("_ZN29CTaskComplexProstituteSolicit24GetRidOfPlayerProstituteEv");
__attribute__((weak)) long stubGen68(...) { Log("CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute()"); return ctlGeneric; }
__attribute__((weak)) long stubGen69(...) asm("_ZN4CCam20Process_FollowCar_SAERK7CVectorfffb");
__attribute__((weak)) long stubGen69(...) { Log("CCam::Process_FollowCar_SA(CVector const&, float, float, float, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen70(...) asm("_ZN4CCam20Process_FollowPed_SAERK7CVectorfffb");
__attribute__((weak)) long stubGen70(...) { Log("CCam::Process_FollowPed_SA(CVector const&, float, float, float, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen71(...) asm("_ZN4CHID10ImplementsE10HIDMapping");
__attribute__((weak)) long stubGen71(...) { Log("CHID::Implements(HIDMapping)"); return ctlGeneric; }
__attribute__((weak)) long stubGen72(...) asm("_ZN4CHID10IsReleasedE10HIDMapping");
__attribute__((weak)) long stubGen72(...) { Log("CHID::IsReleased(HIDMapping)"); return ctlGeneric; }
__attribute__((weak)) long stubGen73(...) asm("_ZN4CHID9IsPressedE10HIDMappingPf");
__attribute__((weak)) long stubGen73(...) { Log("CHID::IsPressed(HIDMapping, float*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen74(...) asm("_ZN4CHud11SetZoneNameEPth");
__attribute__((weak)) long stubGen74(...) { Log("CHud::SetZoneName(unsigned short*, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen76(...) asm("_ZN4CPed14TakeOffGogglesEv");
__attribute__((weak)) long stubGen76(...) { Log("CPed::TakeOffGoggles()"); return ctlGeneric; }
__attribute__((weak)) long stubGen77(...) asm("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
__attribute__((weak)) long stubGen77(...) { Log("CPed::SetWeaponLockOnTarget(CEntity*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen78(...) asm("_ZN4CPed22OurPedCanSeeThisEntityEP7CEntityb");
__attribute__((weak)) long stubGen78(...) { Log("CPed::OurPedCanSeeThisEntity(CEntity*, bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen79(...) asm("_ZN4CPed30EnablePedSpeechForScriptSpeechEv");
__attribute__((weak)) long stubGen79(...) { Log("CPed::EnablePedSpeechForScriptSpeech()"); return ctlGeneric; }
__attribute__((weak)) long stubGen80(...) asm("_ZN4CPed31DisablePedSpeechForScriptSpeechEs");
__attribute__((weak)) long stubGen80(...) { Log("CPed::DisablePedSpeechForScriptSpeech(short)"); return ctlGeneric; }
__attribute__((weak)) long stubGen81(...) asm("_ZN4CPed9SayScriptEihhh");
__attribute__((weak)) long stubGen81(...) { Log("CPed::SayScript(int, unsigned char, unsigned char, unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen82(...) asm("_ZN5CFont12SetFontStyleEh");
__attribute__((weak)) long stubGen82(...) { Log("CFont::SetFontStyle(unsigned char)"); return ctlGeneric; }
__attribute__((weak)) long stubGen83(...) asm("_ZN5CFont8SetScaleEf");
__attribute__((weak)) long stubGen83(...) { Log("CFont::SetScale(float)"); return ctlGeneric; }
__attribute__((weak)) long stubGen85(...) asm("_ZN6CTimer4StopEv");
__attribute__((weak)) long stubGen85(...) { Log("CTimer::Stop()"); return ctlGeneric; }
__attribute__((weak)) long stubGen86(...) asm("_ZN6CTimer6UpdateEv");
__attribute__((weak)) long stubGen86(...) { Log("CTimer::Update()"); return ctlGeneric; }
__attribute__((weak)) long stubGen87(...) asm("_ZN6CTrain20IsNextStationAllowedEPS_");
__attribute__((weak)) long stubGen87(...) { Log("CTrain::IsNextStationAllowed(CTrain*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen88(...) asm("_ZN6CTrain24SkipToNextAllowedStationEPS_");
__attribute__((weak)) long stubGen88(...) { Log("CTrain::SkipToNextAllowedStation(CTrain*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen89(...) asm("_ZN6CWorld12UseDetonatorEP7CEntity");
__attribute__((weak)) long stubGen89(...) { Log("CWorld::UseDetonator(CEntity*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen90(...) asm("_ZN7CWanted29ClearWantedLevelAndGoOnParoleEv");
__attribute__((weak)) long stubGen90(...) { Log("CWanted::ClearWantedLevelAndGoOnParole()"); return ctlGeneric; }
__attribute__((weak)) long stubGen91(...) asm("_ZN8CGarages22AllRespraysCloseOrOpenEb");
__attribute__((weak)) long stubGen91(...) { Log("CGarages::AllRespraysCloseOrOpen(bool)"); return ctlGeneric; }
__attribute__((weak)) long stubGen92(...) asm("_ZN8CPickups20GetActualPickupIndexEi");
__attribute__((weak)) long stubGen92(...) { Log("CPickups::GetActualPickupIndex(int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen93(...) asm("_ZN8CRestart35SetRespawnPointForDurationOfMissionE7CVector");
__attribute__((weak)) long stubGen93(...) { Log("CRestart::SetRespawnPointForDurationOfMission(CVector)"); return ctlGeneric; }
__attribute__((weak)) long stubGen94(...) asm("_ZN9CGangWars22GangWarFightingGoingOnEv");
__attribute__((weak)) long stubGen94(...) { Log("CGangWars::GangWarFightingGoingOn()"); return ctlGeneric; }
__attribute__((weak)) long stubGen95(...) asm("_ZN9CMessages13GxtStringCopyEPtS0_t");
__attribute__((weak)) long stubGen95(...) { Log("CMessages::GxtStringCopy(unsigned short*, unsigned short*, unsigned short)"); return ctlGeneric; }
__attribute__((weak)) long stubGen96(...) asm("_ZN9CMessages20ClearThisBigPrintNowEj");
__attribute__((weak)) long stubGen96(...) { Log("CMessages::ClearThisBigPrintNow(unsigned int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen97(...) asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
__attribute__((weak)) long stubGen97(...) { Log("CMessages::InsertNumberInString(unsigned short*, int, int, int, int, int, int, unsigned short*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen98(...) asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_");
__attribute__((weak)) long stubGen98(...) { Log("CMessages::AddToPreviousBriefArray(char const*, unsigned short*, int, int, int, int, int, int, unsigned short*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen99(...) asm("_ZN9CPhysical18GetHasCollidedWithEP7CEntity");
__attribute__((weak)) long stubGen99(...) { Log("CPhysical::GetHasCollidedWith(CEntity*)"); return ctlGeneric; }
__attribute__((weak)) long stubGen100(...) asm("_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi");
__attribute__((weak)) long stubGen100(...) { Log("CRenderer::RequestObjectsInDirection(CVector const&, float, int)"); return ctlGeneric; }
__attribute__((weak)) long stubGen101(...) asm("_ZNK16CPedIntelligence12GetTaskClimbEv");
__attribute__((weak)) long stubGen101(...) { Log("CPedIntelligence::GetTaskClimb() const"); return ctlGeneric; }
__attribute__((weak)) long stubGen102(...) asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
__attribute__((weak)) long stubGen102(...) { Log("CPedIntelligence::GetTaskJetPack() const"); return ctlGeneric; }
__attribute__((weak)) long stubGen103(...) asm("_ZNK20CPedAttractorManager25IsPedRegisteredWithEffectEP4CPed");
__attribute__((weak)) long stubGen103(...) { Log("CPedAttractorManager::IsPedRegisteredWithEffect(CPed*) const"); return ctlGeneric; }

// ---- data aliases for test access (same symbols as above) ----
extern char t_TheCamera[] asm("TheCamera");
extern char t_FrontEnd[] asm("FrontEndMenuManager");
extern char t_RsGlobal[] asm("RsGlobal");
extern char t_settings[] asm("_ZN14MobileSettings8settingsE");
extern char t_introLines[] asm("_ZN11CTheScripts14IntroTextLinesE");
extern char t_introCount[]
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern char t_bDisplay[]
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
extern char t_bBriefs[]
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
extern char t_bMiniGame[]
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern char t_missionLabel[] asm("missionLabel");
extern char t_numMissions[] asm("numMissions");
extern char t_DoMissionSkip[] asm("DoMissionSkip");
extern char t_SkipNumber[] asm("SkipToMissionNumber");
extern char t_SkipPage[] asm("SkipToMissionPage");
extern char t_curPage[] asm("currentMissionPage");
extern char t_curNumber[] asm("currentSkipToMissionNumber");
extern char t_aPickUps[] asm("_ZN8CPickups8aPickUpsE");
extern char t_players[] asm("_ZN6CWorld7PlayersE");
extern char t_m_bIsActive[]
    asm("_ZN19CDecisionMakerTypes11m_bIsActiveE");
extern void* t_decisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
extern char t_cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern char t_railResistance[]
    asm("_ZN8CVehicle23ms_fRailTrackResistanceE");
extern char t_railDefault[]
    asm("_ZN8CVehicle30ms_fRailTrackResistanceDefaultE");
extern char t_mouseState[] asm("_ZN4CPad23NewMouseControllerStateE");
extern char t_ms_iDefaultTime[]
    asm("_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE");
extern void* t_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern void* t_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern void* t_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

// ---- strong typed stubs ----
void stubCollect(void*, short count)
    asm("_ZN14CRunningScript17CollectParametersEs");
void stubCollect(void*, short count) {
    Log("CollectParameters");
    for (int i = 0; i < count; i++)
        g_scriptParams[i] =
            ctlParamCursor < ctlParams.size()
                ? ctlParams[ctlParamCursor++]
                : 0;
}
void stubStore(void*, short count)
    asm("_ZN14CRunningScript15StoreParametersEs");
void stubStore(void*, short count) {
    Log("StoreParameters");
    stored.assign(g_scriptParams, g_scriptParams + count);
}
void stubCompare(void*, unsigned char result)
    asm("_ZN14CRunningScript17UpdateCompareFlagEh");
void stubCompare(void*, unsigned char result) {
    Log("UpdateCompareFlag");
    compareResult = result;
}
void stubLabel(void*, char* out, unsigned char)
    asm("_ZN14CRunningScript23ReadTextLabelFromScriptEPch");
void stubLabel(void*, char* out, unsigned char) {
    Log("ReadTextLabelFromScript");
    std::string s = ctlLabelCursor < ctlLabels.size()
                        ? ctlLabels[ctlLabelCursor++]
                        : "";
    std::memset(out, 0, 16);
    std::memcpy(out, s.c_str(), s.size() < 15 ? s.size() : 15);
}
bool stubIsPedDead(void*, void*)
    asm("_ZN14CRunningScript9IsPedDeadEP4CPed");
bool stubIsPedDead(void*, void*) {
    Log("IsPedDead");
    return ctlPedDead;
}
void stubGiveTask(void*, int, void*, int)
    asm("_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski");
void stubGiveTask(void*, int, void*, int) {
    Log("GivePedScriptedTask");
}
void stubPlayAnim(void*, int)
    asm("_ZN14CRunningScript21PlayAnimScriptCommandEi");
void stubPlayAnim(void*, int) { Log("PlayAnimScriptCommand"); }
int stubInputType() asm("_ZN4CHID12GetInputTypeEv");
int stubInputType() {
    Log("GetInputType");
    return ctlInputType;
}
float stubWidgetValue(int)
    asm("_ZN15CTouchInterface14GetWidgetValueENS_9WidgetIDsE");
float stubWidgetValue(int) {
    Log("GetWidgetValue");
    return ctlWidgetValue;
}
float stubStringWidth(unsigned short*, unsigned char, unsigned char)
    asm("_ZN5CFont14GetStringWidthEPthh");
float stubStringWidth(unsigned short*, unsigned char,
                      unsigned char) {
    Log("GetStringWidth");
    return ctlStringWidth;
}
float stubFontHeight(bool) asm("_ZN5CFont9GetHeightEb");
float stubFontHeight(bool) {
    Log("GetHeight");
    return ctlFontHeight;
}
bool stubWidgetPos(int, float& a, float& b, float& c, float& d)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_9WidgetIDsERfS1_S1_S1_");
bool stubWidgetPos(int, float& a, float& b, float& c, float& d) {
    Log("GetWidgetPosition");
    a = ctlWidgetPos[0];
    b = ctlWidgetPos[1];
    c = ctlWidgetPos[2];
    d = ctlWidgetPos[3];
    return ctlWidgetPosOk;
}
void* stubFindPlayerPed(int) asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int) {
    Log("FindPlayerPed");
    return ctlPlayerPed;
}
void* stubFindPlayerVehicle(int, bool)
    asm("_Z17FindPlayerVehicleib");
void* stubFindPlayerVehicle(int, bool) {
    Log("FindPlayerVehicle");
    return ctlPlayerVehicle;
}
void* stubGetPad(int) asm("_ZN4CPad6GetPadEi");
void* stubGetPad(int) {
    Log("GetPad");
    return ctlPadBuf;
}
unsigned short* stubTextGet(void*, const char*)
    asm("_ZN5CText3GetEPKc");
unsigned short* stubTextGet(void*, const char*) {
    Log("CText::Get");
    return ctlTextBuf;
}
void* stubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* stubTaskNew(std::size_t size) {
    Log("CTask::operator new");
    return std::malloc(size);
}
bool stubTouchReleased(int, void*, int)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
bool stubTouchReleased(int, void*, int) {
    Log("IsReleased");
    return ctlReleased;
}
int stubActual(int, unsigned char)
    asm("_ZN11CTheScripts25GetActualScriptThingIndexEih");
int stubActual(int, unsigned char) {
    Log("GetActualScriptThingIndex");
    return ctlActual;
}
int stubCreateGen(float, float, float, float, int, short, short,
                  unsigned char, unsigned char, unsigned char,
                  unsigned short, unsigned short, unsigned char,
                  unsigned char)
    asm("_ZN17CTheCarGenerators18CreateCarGeneratorEffffisshhhtthh");
int stubCreateGen(float, float, float, float, int, short, short,
                  unsigned char, unsigned char, unsigned char,
                  unsigned short, unsigned short, unsigned char,
                  unsigned char) {
    Log("CreateCarGenerator");
    return ctlGenerator;
}
int stubMarkerSet(float, float, float, int)
    asm("_ZN10C3dMarkers15User3dMarkerSetEfffi");
int stubMarkerSet(float, float, float, int) {
    Log("User3dMarkerSet");
    return ctlMarker;
}
void* stubSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* stubSwim(const void*) {
    Log("GetTaskSwim");
    ctlSwimCalls++;
    return ctlSwim;
}
int stubSay(void*, unsigned short, unsigned int, float,
            unsigned char, unsigned char, unsigned char)
    asm("_ZN4CPed3SayEtjfhhh");
int stubSay(void*, unsigned short, unsigned int, float,
            unsigned char, unsigned char, unsigned char) {
    Log("Say");
    return ctlSay;
}
void* stubFindTask(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void* stubFindTask(const void*, int) {
    Log("FindActiveTaskByType");
    return ctlTaskCursor < ctlTaskQueue.size()
               ? ctlTaskQueue[ctlTaskCursor++]
               : nullptr;
}
void* stubPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* stubPedsGroup(const void*) {
    Log("GetPedsGroup");
    return ctlGroup;
}
int stubCountMembers(const void*)
    asm("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
int stubCountMembers(const void*) {
    Log("CountMembersExcludingLeader");
    return ctlCount;
}
unsigned char stubColour(unsigned char, unsigned char)
    asm("_ZN11CMenuSystem20GetCarColourFromGridEhh");
unsigned char stubColour(unsigned char, unsigned char) {
    Log("GetCarColourFromGrid");
    return static_cast<unsigned char>(ctlColour);
}
signed char stubStation() asm("_ZN6CStats28FindMostFavoriteRadioStationEv");
signed char stubStation() {
    Log("FindMostFavoriteRadioStation");
    return static_cast<signed char>(ctlStation);
}
// Strong overrides of weak stubs for argument capture.
void stubPlateAdd(void*, int, char* plate)
    asm("_ZN20CSpecialPlateHandler3AddEiPc");
void stubPlateAdd(void*, int, char* plate) {
    Log("SpecialPlateHandler::Add");
    std::strncpy(ctlPlate, plate, sizeof(ctlPlate) - 1);
}
void stubHelp(const char*, unsigned short*, bool a, bool b, bool c,
              unsigned int d)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void stubHelp(const char*, unsigned short*, bool a, bool b, bool c,
              unsigned int d) {
    Log("SetHelpMessage");
    ctlHelpCalls++;
    ctlHelpArgs[0] = a;
    ctlHelpArgs[1] = b;
    ctlHelpArgs[2] = c;
    ctlHelpArgs[3] = static_cast<int32>(d);
}
struct ShopPos {
    float x, y, w, h;
};
void stubShop(const char*, const char**, int, ShopPos& pos, bool)
    asm("_ZN15CTouchInterface16CreateShopWidgetEPKcPS1_iR14WidgetPositionb");
void stubShop(const char*, const char**, int, ShopPos& pos, bool) {
    Log("CreateShopWidget");
    ctlShopPos[0] = pos.x;
    ctlShopPos[1] = pos.y;
    ctlShopPos[2] = pos.w;
    ctlShopPos[3] = pos.h;
}
void stubTexture(int, char* texture)
    asm("_ZN15CTouchInterface16SetWidgetTextureENS_9WidgetIDsEPc");
void stubTexture(int, char* texture) {
    Log("SetWidgetTexture");
    std::memcpy(ctlTexture, texture, 128);
    ctlTexture[128] = '\0';
}
void stubSave(int type, char* name)
    asm("_Z16SaveGameForPause10eSaveTypesPc");
void stubSave(int type, char* name) {
    Log("SaveGameForPause");
    ctlSaveType = type;
    if (name)
        std::strncpy(ctlSaveName, name, sizeof(ctlSaveName) - 1);
    else
        ctlSaveName[0] = '\0';
}
struct Vec3 {
    float x, y, z;
};
void stubAddLight(unsigned char, Vec3, Vec3, float radius, float r,
                  float g, float b, unsigned char, bool, void*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
void stubAddLight(unsigned char, Vec3, Vec3, float radius, float r,
                  float g, float b, unsigned char, bool, void*) {
    Log("AddLight");
    ctlLight[0] = radius;
    ctlLight[1] = r;
    ctlLight[2] = g;
    ctlLight[3] = b;
}
void stubIncrementStat(unsigned short stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");
void stubIncrementStat(unsigned short stat, float value) {
    Log("IncrementStat");
    ctlStatId = stat;
    ctlStatValue = value;
}
void stubFollowCtor(void*, int a, const Vec3&, float, float, float,
                    bool, int time, bool)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
void stubFollowCtor(void*, int a, const Vec3&, float, float, float,
                    bool, int time, bool) {
    Log("CTaskComplexFollowNodeRoute");
    ctlFollowA = a;
    ctlFollowTime = time;
}

// ---- harness ----
struct PoolViewT {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
alignas(16) static char pedObjects[4 * 0x9C8];
alignas(16) static char vehicleObjects[4 * 0xC68];
alignas(16) static char objectObjects[4 * 0x220];
static uint8 pedFlags[64], vehicleFlags[64], objectFlags[64];
static PoolViewT pedPool, vehiclePool, objectPool;
alignas(16) static char playerPedBuf[0x1000];
alignas(16) static char playerInfoBuf[0x200];
alignas(16) static char swimBuf[0x100];
static CRunningScript script;
static uint8 pcBuf[512];

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static int32 FI(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static void Reset() {
    log_.clear();
    ctlParams.clear();
    ctlParamCursor = 0;
    ctlLabels.clear();
    ctlLabelCursor = 0;
    stored.clear();
    compareResult = -1;
    ctlGeneric = 0;
    ctlPedDead = false;
    ctlGroup = nullptr;
    ctlTaskQueue.clear();
    ctlTaskCursor = 0;
    ctlSwimCalls = 0;
    ctlHelpCalls = 0;
    std::memset(g_scriptParams, 0, sizeof(g_scriptParams));
    std::memset(&script, 0, sizeof(script));
    std::memset(pcBuf, 0, sizeof(pcBuf));
    script.PCPointer = pcBuf;
    std::memcpy(script.ScriptName, "testscr", 8);
}
static void Params(std::vector<int32> p) { ctlParams = p; }
static int8 Run2500(int32 id) {
    return script.ProcessCommands2500To2599(id);
}
static int8 Run2600(int32 id) {
    return script.ProcessCommands2600To2699(id);
}

extern "C" int wave_br_script13free_anchor;
int main() {
    if (wave_br_script13free_anchor != 1) return 99;
    pedPool = {reinterpret_cast<uint8*>(pedObjects), pedFlags, 4, 0};
    vehiclePool = {reinterpret_cast<uint8*>(vehicleObjects),
                   vehicleFlags, 4, 0};
    objectPool = {reinterpret_cast<uint8*>(objectObjects),
                  objectFlags, 4, 0};
    t_pedPool = &pedPool;
    t_vehiclePool = &vehiclePool;
    t_objectPool = &objectPool;
    for (int i = 0; i < 64; i++)
        pedFlags[i] = vehicleFlags[i] = objectFlags[i] =
            static_cast<uint8>(i + 1);
    ctlPlayerPed = playerPedBuf;
    ctlPlayerVehicle = vehicleObjects;
    At<int32>(t_RsGlobal, 8) = 640;
    At<int32>(t_RsGlobal, 0xC) = 448;

    // Range / default / -1 cases.
    Reset();
    CHECK(Run2500(2499) == -1);
    CHECK(Run2500(2600) == -1);
    CHECK(Run2600(2599) == -1);
    CHECK(Run2600(2705) == -1);
    for (int id : {2502, 2515, 2524, 2538, 2547, 2553, 2560, 2564,
                   2565, 2573}) {
        Reset();
        CHECK(Run2500(id) == 0);
        CHECK(log_.empty());
    }
    for (int id : {2612, 2616, 2626}) {
        Reset();
        CHECK(Run2600(id) == 0);
        CHECK(log_.empty());
    }
    for (int id : {2509, 2510, 2527}) {
        Reset();
        CHECK(Run2500(id) == -1);
    }

    // 2500: unchecked vehicle bit 54.
    Reset();
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    Params({(1 << 8) | 99, 1});
    CHECK(Run2500(2500) == 0);
    CHECK(At<uint64>(vehicleObjects + 0xC68, 0x568) ==
          (uint64(1) << 54));
    Reset();
    Params({(1 << 8) | 99, 2}); // & 1 == 0 clears
    Run2500(2500);
    CHECK(At<uint64>(vehicleObjects + 0xC68, 0x568) == 0);

    // 2506: object bits 18,19,23,20,21.
    Reset();
    std::memset(objectObjects, 0, sizeof(objectObjects));
    At<uint32>(objectObjects, 0x64) = 0xFFFFFFFFu;
    Params({0, 0, 1, 0, 1, 0});
    Run2500(2506);
    CHECK(At<uint32>(objectObjects, 0x64) ==
          ((0xFFFFFFFFu & ~0xBC0000u) | (1u << 19) | (1u << 20)));

    // 2511 + 2531: vehicle uint16 bit 9.
    Reset();
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    Params({0, 5});
    Run2500(2511);
    CHECK(At<uint16>(vehicleObjects, 0x770) == (1 << 9));
    Reset();
    Params({0});
    Run2500(2531);
    CHECK(compareResult == 0); // bit 6, not bit 9
    At<uint16>(vehicleObjects, 0x770) |= (1 << 6);
    Reset();
    Params({0});
    Run2500(2531);
    CHECK(compareResult == 1);

    // 2512: checked vehicle branches (handle gen must match).
    Reset();
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    At<uint8>(vehicleObjects, 0xB94) = 4;
    Params({1}); // index 0, generation 1
    Run2500(2512);
    CHECK(compareResult == 1);
    At<int32>(vehicleObjects, 0x734) = 3;
    Reset();
    Params({1});
    Run2500(2512);
    CHECK(compareResult == 0);
    At<int32>(vehicleObjects, 0x734) = 9;
    At<uint8>(vehicleObjects, 0xA08) = 4;
    Reset();
    Params({1});
    Run2500(2512);
    CHECK(compareResult == 1);

    // 2522: pickup scan.
    Reset();
    std::memset(t_aPickUps, 0, 620 * 0x24);
    char* pickup = t_aPickUps + 3 * 0x24;
    At<uint8>(pickup, 0x20) = 8;
    At<int16>(pickup, 0x14) = 8;  // x = 1.0
    At<int16>(pickup, 0x16) = 16; // y = 2.0
    At<int16>(pickup, 0x18) = 24; // z = 3.0
    Params({FI(1), FI(2), FI(3)});
    Run2500(2522);
    CHECK(compareResult == 1);
    Reset();
    Params({FI(100), FI(2), FI(3)});
    Run2500(2522);
    CHECK(compareResult == 0);
    At<uint8>(pickup, 0x20) = 7;
    Reset();
    Params({FI(1), FI(2), FI(3)});
    Run2500(2522);
    CHECK(compareResult == 0);

    // 2525: remove excess followers.
    Reset();
    std::memset(playerPedBuf, 0, sizeof(playerPedBuf));
    std::memset(playerInfoBuf, 0, sizeof(playerInfoBuf));
    At<void*>(playerPedBuf, 0x540) = playerInfoBuf;
    At<int32>(playerInfoBuf, 0x4C) = 0;
    At<uint8>(playerInfoBuf, 0x57) = 2;
    ctlCount = 10;
    Params({3});
    Run2500(2525);
    CHECK(LogHas("RemoveNFollowers"));
    Reset();
    ctlCount = 4;
    Params({3}); // 4 - 2 - 3 < 1
    Run2500(2525);
    CHECK(!LogHas("RemoveNFollowers"));

    // 2526: task-type checks.
    Reset();
    std::memset(pedObjects, 0, sizeof(pedObjects));
    At<void*>(pedObjects, 0x538) = playerInfoBuf;
    ctlTaskQueue = {playerInfoBuf, nullptr};
    Params({1});
    Run2500(2526);
    CHECK(compareResult == 1);
    Reset();
    ctlTaskQueue = {nullptr, nullptr};
    Params({1});
    Run2500(2526);
    CHECK(compareResult == 0);

    // 2530: car generator + plate sanitising.
    Reset();
    ctlGenerator = 42;
    ctlLabels = {"AB_CD"};
    Params({FI(0), FI(0), FI(-200), FI(0), 400, 0, 0, 0, 0, 0, 0,
            0});
    Run2500(2530);
    CHECK(std::strcmp(ctlPlate, "AB CD   ") == 0);
    CHECK(stored.size() == 1 && stored[0] == 42);

    // 2533: point light colour scaling (int params / 255).
    Reset();
    Params({FI(1), FI(2), FI(3), 255, 0, 51, FI(9)});
    Run2500(2533);
    CHECK_F(ctlLight[0], 9.0f);
    CHECK_F(ctlLight[1], 1.0f);
    CHECK_F(ctlLight[2], 0.0f);
    CHECK_F(ctlLight[3], 0.2f);

    // 2539: goggles on/off.
    Reset();
    At<void*>(t_players, 0) = playerPedBuf;
    std::memset(playerPedBuf, 0, sizeof(playerPedBuf));
    Params({0, 0});
    Run2500(2539);
    CHECK(LogHas("TakeOffGoggles"));
    Reset();
    At<void*>(playerPedBuf, 0x660) = playerInfoBuf;
    At<void*>(playerPedBuf, 0x538) = playerInfoBuf;
    At<void*>(playerInfoBuf, 0x20) = nullptr;
    At<void*>(playerPedBuf, 0x540) = playerInfoBuf;
    At<uint8>(playerInfoBuf, 0xA1) = 0;
    Params({0, 1});
    Run2500(2539);
    CHECK(LogHas("SetTask"));
    CHECK(At<uint8>(playerInfoBuf, 0xA1) == 1);

    // 2546: decision-maker active flag + lazy allocation.
    Reset();
    ctlActual = 20;
    Params({7});
    Run2500(2546);
    CHECK(compareResult == 0);
    Reset();
    ctlActual = 3;
    t_decisionTypes = nullptr;
    At<uint8>(t_m_bIsActive, 3) = 1;
    Params({7});
    Run2500(2546);
    CHECK(compareResult == 1);
    CHECK(t_decisionTypes != nullptr);

    // 2555 / 2557 / 2568: stored values.
    Reset();
    At<int8>(t_FrontEnd, 0x48) = 9;
    Run2500(2555);
    CHECK(stored.size() == 1 && stored[0] == 0);
    At<int8>(t_FrontEnd, 0x48) = 3;
    Reset();
    Run2500(2555);
    CHECK(stored[0] == 3);
    Reset();
    ctlLabels = {"LBL"};
    ctlStringWidth = 123.9f;
    Run2500(2557);
    CHECK(stored[0] == 123);
    Reset();
    ctlLabels = {"LBL"};
    At<uint16>(t_introCount, 0) = 0;
    std::memset(t_introLines, 0, 0x44);
    Params({5});
    Run2500(2568);
    CHECK(stored[0] == 123);
    CHECK(LogHas("InsertNumberInString"));

    // 2581: consume bit 56 once.
    Reset();
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    At<uint64>(vehicleObjects, 0x568) = uint64(1) << 56;
    Params({1});
    Run2500(2581);
    CHECK(compareResult == 1);
    CHECK(At<uint64>(vehicleObjects, 0x568) == 0);
    Reset();
    Params({1});
    Run2500(2581);
    CHECK(compareResult == 0);

    // 2587: collision, both in vehicles / neither.
    Reset();
    std::memset(pedObjects, 0, sizeof(pedObjects));
    At<uint8>(pedObjects, 0x585) = 1;
    At<void*>(pedObjects, 0x708) = vehicleObjects;
    At<uint8>(pedObjects + 0x9C8, 0x585) = 1;
    At<void*>(pedObjects + 0x9C8, 0x708) =
        vehicleObjects + 0xC68;
    ctlGeneric = 1;
    Params({1, (1 << 8) | 2});
    Run2500(2587);
    CHECK(compareResult == 1);
    CHECK(LogCount("GetHasCollidedWith") == 1);
    Reset();
    At<uint8>(pedObjects, 0x585) = 0;
    At<uint8>(pedObjects + 0x9C8, 0x585) = 0;
    ctlGeneric = 0;
    Params({1, (1 << 8) | 2});
    Run2500(2587);
    CHECK(compareResult == 0);
    CHECK(LogCount("GetHasCollidedWith") == 1);

    // 2597: camera follow modes.
    Reset();
    std::memset(t_TheCamera, 0, 0x2000);
    At<uint8>(t_TheCamera, 0x5F) = 0;
    At<uint16>(t_TheCamera, 0x186) = 4;
    Params({FI(1), FI(2)});
    Run2500(2597);
    CHECK(LogHas("Process_FollowPed_SA"));
    Reset();
    At<uint16>(t_TheCamera, 0x186) = 3; // bit 3 of 0x440008
    Params({FI(1), FI(2)});
    Run2500(2597);
    CHECK(LogHas("Process_FollowCar_SA"));
    Reset();
    At<uint16>(t_TheCamera, 0x186) = 5;
    Params({FI(1), FI(2)});
    Run2500(2597);
    CHECK(!LogHas("Process_Follow"));

    // 2600: swim task, double GetTaskSwim call.
    Reset();
    std::memset(pedObjects, 0, sizeof(pedObjects));
    At<void*>(pedObjects, 0x538) = playerInfoBuf;
    ctlSwim = swimBuf;
    Params({1, 77});
    Run2600(2600);
    CHECK(ctlSwimCalls == 2);
    CHECK(At<int32>(swimBuf, 0x18) == 77);
    Reset();
    Params({-1, 77}); // invalid handle -> nullptr ped
    CHECK(Run2600(2600) == 0);
    CHECK(ctlSwimCalls == 0);

    // 2606: follow-node-route time mapping.
    Reset();
    At<int32>(t_ms_iDefaultTime, 0) = 555;
    Params({10, FI(1), FI(2), FI(3), 7, -2, FI(4)});
    Run2600(2606);
    CHECK(ctlFollowA == 7 && ctlFollowTime == -1);
    Reset();
    Params({10, FI(1), FI(2), FI(3), 7, -1, FI(4)});
    Run2600(2606);
    CHECK(ctlFollowTime == 555);
    Reset();
    Params({10, FI(1), FI(2), FI(3), 7, 30, FI(4)});
    Run2600(2606);
    CHECK(ctlFollowTime == 30);

    // 2611: vehicle handle from ped entity / -1.
    Reset();
    std::memset(pedObjects, 0, sizeof(pedObjects));
    At<void*>(pedObjects, 0x150) = vehicleObjects + 0xC68;
    At<uint8>(vehicleObjects + 0xC68, 0x5A) = 2;
    Params({1});
    Run2600(2611);
    CHECK(stored[0] == ((1 << 8) | 2));
    At<uint8>(vehicleObjects + 0xC68, 0x5A) = 1;
    Reset();
    Params({1});
    Run2600(2611);
    CHECK(stored[0] == -1);

    // 2621: cheat function / toggle / clear.
    Reset();
    static int cheatCalls;
    cheatCalls = 0;
    g_cheatFunctions[0x62] =
        reinterpret_cast<void*>(+[]() { cheatCalls++; });
    Params({1});
    Run2600(2621);
    CHECK(cheatCalls == 1);
    g_cheatFunctions[0x62] = nullptr;
    At<uint8>(t_cheatsActive, 0x62) = 0;
    Reset();
    Params({1});
    Run2600(2621);
    CHECK(At<uint8>(t_cheatsActive, 0x62) == 1);
    Reset();
    Params({0});
    Run2600(2621);
    CHECK(At<uint8>(t_cheatsActive, 0x62) == 0);

    // 2622: reverse ped-pool scan in box.
    Reset();
    std::memset(pedObjects, 0, sizeof(pedObjects));
    for (int i = 0; i < 2; i++) {
        char* ped = pedObjects + i * 0x9C8;
        At<uint8>(ped, 0x548) = 1;
        At<float>(ped, 8) = 10.0f;
        At<float>(ped, 0xC) = 20.0f;
        At<float>(ped, 0x10) = 30.0f;
    }
    pedPool.size = 2;
    Params({FI(10), FI(20), FI(30), FI(1), FI(1), FI(1)});
    Run2600(2622);
    CHECK(stored[0] == ((1 << 8) | 2)); // highest index first
    At<uint8>(pedObjects + 0x9C8, 0x548) = 2; // filtered out
    Reset();
    Params({FI(10), FI(20), FI(30), FI(1), FI(1), FI(1)});
    Run2600(2622);
    CHECK(stored[0] == 1);
    Reset();
    Params({FI(100), FI(20), FI(30), FI(1), FI(1), FI(1)});
    Run2600(2622);
    CHECK(stored[0] == -1);
    pedPool.size = 4;

    // 2629 / 2634.
    Reset();
    At<float>(t_railDefault, 0) = 2.0f;
    Params({FI(3)});
    Run2600(2629);
    CHECK_F(At<float>(t_railResistance, 0), 6.0f);
    Reset();
    Params({FI(0)});
    Run2600(2629);
    CHECK_F(At<float>(t_railResistance, 0), 2.0f);
    Reset();
    At<int32>(t_mouseState, 0xC) = 11;
    At<int32>(t_mouseState, 0x10) = 22;
    Run2600(2634);
    CHECK(stored.size() == 2 && stored[0] == 11 &&
          stored[1] == 22);
    CHECK(LogCount("GetPad") == 2);

    // 2642: released widget side effects.
    Reset();
    ctlReleased = true;
    At<uint8>(ctlPadBuf, 0x122) = 0;
    Params({102});
    Run2600(2642);
    CHECK(compareResult == 1);
    CHECK(At<uint8>(ctlPadBuf, 0x122) == 1);
    Reset();
    Params({105});
    Run2600(2642);
    CHECK(compareResult == 0);

    // 2647..2649: mission skip store + compare.
    Reset();
    At<uint8>(t_DoMissionSkip, 0) = 1;
    At<int32>(t_curPage, 0) = 3;
    At<int32>(t_curNumber, 0) = 4;
    Run2600(2647);
    CHECK(stored.size() == 2 && stored[0] == 3 && stored[1] == 4);
    CHECK(compareResult == 1);
    CHECK(At<uint8>(t_DoMissionSkip, 0) == 0);
    Reset();
    Run2600(2647);
    CHECK(stored[0] == 0 && stored[1] == 0 && compareResult == 0);
    Reset();
    At<int32>(t_SkipNumber, 0) = 9;
    Run2600(2648);
    CHECK(stored[0] == 9 && compareResult == 1);
    CHECK(At<int32>(t_SkipNumber, 0) == -1);
    CHECK(At<uint8>(t_DoMissionSkip, 0) == 1);
    Reset();
    Run2600(2648);
    CHECK(stored[0] == -1 && compareResult == 0);
    Reset();
    At<int32>(t_SkipPage, 0) = 5;
    Run2600(2649);
    CHECK(stored[0] == 5 && compareResult == 1);
    CHECK(At<int32>(t_SkipPage, 0) == 0);
    At<int32>(t_SkipPage, 0) = -2;
    Reset();
    Run2600(2649);
    CHECK(stored[0] == -2 && compareResult == 1);
    CHECK(At<int32>(t_SkipPage, 0) == -2);
    At<int32>(t_SkipPage, 0) = 0;
    Reset();
    Run2600(2649);
    CHECK(stored[0] == 0 && compareResult == 0);

    // 2650 / 2651 / 2653: widget values.
    Reset();
    ctlWidgetValue = 2.5f;
    Params({3});
    Run2600(2650);
    CHECK(compareResult == 1);
    CHECK(stored[0] == FI(2.5f));
    Reset();
    ctlWidgetValue = -1.0f;
    Params({3});
    Run2600(2650);
    CHECK(compareResult == 0);
    Reset();
    Params({3});
    Run2600(2651);
    CHECK(compareResult == 0);
    CHECK(stored.size() == 2);
    Reset();
    ctlWidgetPosOk = true;
    ctlWidgetPos[0] = 1;
    ctlWidgetPos[1] = 2;
    ctlWidgetPos[2] = 3;
    ctlWidgetPos[3] = 4;
    Params({3});
    Run2600(2653);
    CHECK(compareResult == 1);
    CHECK(stored.size() == 4 && stored[3] == FI(4));
    Reset();
    ctlWidgetPosOk = false;
    Params({3});
    Run2600(2653);
    CHECK(compareResult == 0);
    CHECK(stored.empty());

    // 2652: mission slot / label append.
    Reset();
    ctlLabels = {"LBL"};
    Params({FI(0), FI(3)});
    Run2600(2652);
    CHECK(At<int32>(t_numMissions, 2 * 4) == 0);
    Reset();
    ctlLabels = {"LBL"};
    Params({FI(1), FI(0)});
    Run2600(2652);
    CHECK(std::strncmp(t_missionLabel + 2 * 0x1000, "LBL", 3) ==
          0);
    CHECK(At<int32>(t_numMissions, 2 * 4) == 1);

    // 2662..2664 / 2670: PC advance.
    Reset();
    Run2600(2662);
    CHECK(script.PCPointer == pcBuf + 128);
    Reset();
    Params({1, 2, 3});
    Run2600(2663);
    CHECK(script.PCPointer == pcBuf + 128);
    Reset();
    for (int i = 0; i < 128; i++)
        pcBuf[i] = static_cast<uint8>('A' + (i % 26));
    Params({9});
    Run2600(2670);
    CHECK(script.PCPointer == pcBuf + 128);
    CHECK(ctlTexture[0] == 'A' && ctlTexture[127] == 'X');

    // 2665: shop widget position.
    Reset();
    ctlLabels = {"IE09"};
    Run2600(2665);
    CHECK_F(ctlShopPos[1], 244.0f);
    Reset();
    ctlLabels = {"OTHER"};
    Run2600(2665);
    CHECK_F(ctlShopPos[1], 250.0f);

    // 2669..2688 / 2689..2696: help-message gating.
    At<uint8>(t_bDisplay, 0) = 1;
    At<uint8>(t_bMiniGame, 0) = 0;
    auto helpCase = [&](int id, int input, int s178, int s88) {
        Reset();
        At<uint8>(t_bBriefs, 0) = 0;
        At<int32>(t_settings, 0x178) = s178;
        At<int32>(t_settings, 0x88) = s88;
        ctlInputType = input;
        ctlLabels = {"HELP"};
        Params({7});
        Run2600(id);
        return ctlHelpCalls;
    };
    CHECK(helpCase(2669, 9, 9, 9) == 1);
    CHECK(ctlHelpArgs[1] == 1 && ctlHelpArgs[3] == 7);
    CHECK(helpCase(2680, 0, 0, 0) == 1);
    CHECK(helpCase(2680, 1, 0, 0) == 0);
    CHECK(helpCase(2681, 1, 0, 0) == 1);
    CHECK(helpCase(2681, 2, 0, 0) == 1);
    CHECK(helpCase(2681, 0, 0, 0) == 0);
    CHECK(helpCase(2682, 0, 0, 0) == 1);
    CHECK(helpCase(2682, 0, 1, 0) == 0);
    CHECK(helpCase(2683, 0, 1, 0) == 1);
    CHECK(helpCase(2683, 0, 2, 0) == 0);
    CHECK(helpCase(2684, 1, 0, 0) == 1);
    CHECK(helpCase(2685, 2, 0, 0) == 1);
    CHECK(helpCase(2686, 0, 0, 0) == 1);
    CHECK(helpCase(2687, 0, 0, 1) == 1);
    CHECK(helpCase(2688, 0, 0, 2) == 1);
    CHECK(helpCase(2688, 0, 0, 1) == 0);
    CHECK(helpCase(2696, 9, 9, 9) == 1);
    CHECK(ctlHelpArgs[1] == 0 && ctlHelpArgs[3] == 0);
    CHECK(helpCase(2689, 0, 0, 0) == 1);
    CHECK(helpCase(2690, 2, 0, 0) == 1);
    CHECK(helpCase(2695, 0, 0, 1) == 0);
    // Mini-game gate: display off, not a mini-game script,
    // mini-game in progress -> suppressed but briefs flag set.
    Reset();
    At<uint8>(t_bDisplay, 0) = 0;
    At<uint8>(t_bMiniGame, 0) = 1;
    At<uint8>(t_bBriefs, 0) = 0;
    ctlLabels = {"HELP"};
    Params({7});
    Run2600(2669);
    CHECK(ctlHelpCalls == 0);
    CHECK(At<uint8>(t_bBriefs, 0) == 1);
    At<uint8>(t_bDisplay, 0) = 1;
    At<uint8>(t_bMiniGame, 0) = 0;

    // 2671 / 2674 / 2679: save-for-pause.
    Reset();
    Params({99});
    Run2600(2671);
    CHECK(!LogHas("SaveGameForPause"));
    Reset();
    Params({1});
    Run2600(2671);
    CHECK(ctlSaveType == 0);
    CHECK(std::strncmp(ctlSaveName, "testscr", 7) == 0);
    Reset();
    Run2600(2674);
    CHECK(ctlSaveType == 1 && ctlSaveName[0] == '\0');
    Reset();
    ctlGeneric = 0; // IsPlayerOnAMission
    Params({1});
    Run2600(2679);
    CHECK(ctlSaveType == 4);

    // 2672: intro text line.
    Reset();
    At<uint16>(t_introCount, 0) = 0;
    std::memset(t_introLines, 0, 0x44);
    At<float>(t_introLines, 0) = 2.0f;
    At<float>(t_introLines, 4) = 4.0f;
    ctlLabels = {"INTRO"};
    ctlStringWidth = 2000.0f;
    ctlFontHeight = 10.0f;
    Params({FI(320), FI(224), FI(1000)});
    Run2600(2672);
    CHECK(At<uint16>(t_introCount, 0) == 1);
    CHECK_F(At<float>(t_introLines, 0x2C), 320.0f);
    CHECK_F(At<float>(t_introLines, 0x30), 224.0f);
    CHECK_F(At<float>(t_introLines, 0), 1.0f); // scaled 0.5
    CHECK_F(At<float>(t_introLines, 4), 2.0f);
    CHECK(At<int32>(t_introLines, 0x3C) == -1);
    CHECK(std::strncmp(t_introLines + 0x34, "INTRO", 5) == 0);
    // Count cap: no parameter collection.
    Reset();
    At<uint16>(t_introCount, 0) = 96;
    Run2600(2672);
    CHECK(log_.empty());

    // 2673: intro line with number.
    Reset();
    At<uint16>(t_introCount, 0) = 0;
    std::memset(t_introLines, 0, 0x44);
    At<float>(t_introLines, 4) = 1.0f;
    ctlLabels = {"INTRO"};
    ctlStringWidth = 10.0f;
    Params({FI(64), FI(44), 12, FI(1000)});
    Run2600(2673);
    CHECK(At<uint16>(t_introCount, 0) == 1);
    CHECK(At<int32>(t_introLines, 0x3C) == 12);
    CHECK(At<int32>(t_introLines, 0x40) == -1);

    // 2700..2704 beyond the named range.
    Reset();
    Run2600(2700);
    CHECK(LogHas("LoadAllRequestedModels"));
    Reset();
    ctlGeneric = 1;
    Params({5});
    Run2600(2701);
    CHECK(compareResult == 1);
    Reset();
    Params({5});
    CHECK(Run2600(2702) == 0);
    CHECK(LogCount("CollectParameters") == 1);
    Reset();
    At<void*>(t_players, 0) = playerPedBuf;
    Run2600(2703);
    CHECK(LogHas("ClearAllCrosshairs"));
    CHECK(LogHas("SetWeaponLockOnTarget"));
    Reset();
    ctlGeneric = 1;
    Params({5});
    Run2600(2704);
    CHECK(compareResult == 1);

    if (failures == 0)
        std::printf("test_script13_free: all checks passed\n");
    return failures ? 1 : 0;
}
