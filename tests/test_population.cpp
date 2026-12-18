// Host tests for CPopulation (reversed, not verified on device).
// Strong stubs only in this test; already-reversed symbols weak.
#include "../source/game/Peds/Population.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %d %s\n", __LINE__, #cond); failures++; } } while (0)
static const char* pedLines[] = {"alpha, beta\n", "# comment\n", "unknown\n"};
static const char* carLines[] = {"car1\n", "unknown\n"};
static const int pedLineCount = 3, carLineCount = 2;
static int fakeLineIndex = 0;
static bool fakeIsCar = false;
static int requestedModel = -2, deletableModel = -2, txdModel = -2;
static bool fewerPeds = false;
extern void* modelInfoPtrs[] __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern int pedsLoaded[] __asm__("_ZN10CStreaming13ms_pedsLoadedE");
extern char infoForModel[] __asm__("_ZN10CStreaming16ms_aInfoForModelE");
extern unsigned int currAreaRef __asm__("_ZN5CGame8currAreaE");
extern float rainRef __asm__("_ZN8CWeather4RainE");
extern unsigned char clockHoursRef __asm__("_ZN6CClock18ms_nGameClockHoursE");
extern unsigned short miSamsiteRef __asm__("MI_SAMSITE");
extern "C" {

char stub_g0[65536] __asm__("MI_BEACHBALL");
char stub_g1[65536] __asm__("MI_BEACHTOWEL01");
char stub_g2[65536] __asm__("MI_BEACHTOWEL04");
char stub_g3[65536] __asm__("MI_BUOY");
char stub_g4[65536] __asm__("MI_ROADBLOCKFUCKEDCAR1");
char stub_g5[65536] __asm__("MI_ROADBLOCKFUCKEDCAR2");
char stub_g6[65536] __asm__("MI_ROADWORKBARRIER1");
char stub_g7[65536] __asm__("MI_SAMSITE");
char stub_g8[65536] __asm__("MI_SAMSITE2");
char stub_g9[65536] __asm__("MI_TELLY");
char stub_g10[65536] __asm__("TheCamera");
char stub_g11[65536] __asm__("ThePaths");
long stub_f12(...) __asm__("_Z12CrossProductRK7CVectorS1_");
long stub_f12(...) { return 0; }
long stub_f13(...) __asm__("_Z13FindPlayerPedi");
long stub_f13(...) { return 0; }
long stub_f14(...) __asm__("_Z15FindPlayerCoorsi");
long stub_f14(...) { return 0; }
long stub_f15(...) __asm__("_Z16FindPlayerWantedi");
long stub_f15(...) { return 0; }
long stub_f16(...) __asm__("_Z17FindPlayerVehicleib");
long stub_f16(...) { return 0; }
long stub_f17(...) __asm__("_Z22GetPedAttractorManagerv");
long stub_f17(...) { return 0; }
long stub_f18(...) __asm__("_Z23FindPlayerCentreOfWorldi");
long stub_f18(...) { return 0; }
long stub_f19(...) __asm__("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
long stub_f19(...) { return 0; }
bool stub_FewerPeds() __asm__("_ZN10CCullZones9FewerPedsEv");
bool stub_FewerPeds() { return fewerPeds; }
long stub_f21(...) __asm__("_ZN10CGameLogic17LaRiotsActiveHereEv");
long stub_f21(...) { return 0; }
void* stub_GetModelInfo(const char* name, int* index) __asm__("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* stub_GetModelInfo(const char* name, int* index) { if (std::strcmp(name, "alpha") == 0) { *index = 10; return (void*)1; } if (std::strcmp(name, "beta") == 0) { *index = 11; return (void*)1; } if (std::strcmp(name, "car1") == 0) { *index = 400; return (void*)1; } return nullptr; }
char stub_g23[65536] __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
long stub_f24(...) __asm__("_ZN10CPlaceable14AllocateMatrixEv") __attribute__((weak));
long stub_f24(...) { return 0; }
void stub_RequestModel(int model, int) __asm__("_ZN10CStreaming12RequestModelEii") __attribute__((weak));
void stub_RequestModel(int model, int) { requestedModel = model; }
char stub_g26[65536] __asm__("_ZN10CStreaming13ms_pedsLoadedE") __attribute__((weak));
char stub_g27[65536] __asm__("_ZN10CStreaming16ms_aInfoForModelE") __attribute__((weak));
long stub_f28(...) __asm__("_ZN10CStreaming18GetDefaultCopModelEv") __attribute__((weak));
long stub_f28(...) { return 0; }
void stub_SetDeletable(int model) __asm__("_ZN10CStreaming19SetModelIsDeletableEi") __attribute__((weak));
void stub_SetDeletable(int model) { deletableModel = model; }
long stub_f30(...) __asm__("_ZN10CStreaming20GetDefaultMedicModelEv") __attribute__((weak));
long stub_f30(...) { return 0; }
int stub_CopCar(unsigned int) __asm__("_ZN10CStreaming21GetDefaultCopCarModelEj") __attribute__((weak));
int stub_CopCar(unsigned int) { return 596; }
long stub_f32(...) __asm__("_ZN10CStreaming22GetDefaultFiremanModelEv") __attribute__((weak));
long stub_f32(...) { return 0; }
long stub_f33(...) __asm__("_ZN10CStreaming22LoadAllRequestedModelsEb") __attribute__((weak));
long stub_f33(...) { return 0; }
void stub_SetTxd(int model) __asm__("_ZN10CStreaming22SetModelTxdIsDeletableEi") __attribute__((weak));
void stub_SetTxd(int model) { txdModel = model; }
int stub_CabDriver() __asm__("_ZN10CStreaming24GetDefaultCabDriverModelEv") __attribute__((weak));
int stub_CabDriver() { return 261; }
long stub_f36(...) __asm__("_ZN11CAutomobile19PlaceOnRoadProperlyEv");
long stub_f36(...) { return 0; }
long stub_f37(...) __asm__("_ZN11CAutomobileC1Eihh");
long stub_f37(...) { return 0; }
long stub_f38(...) __asm__("_ZN11CEventGroup3AddER6CEventb");
long stub_f38(...) { return 0; }
char stub_g39[65536] __asm__("_ZN11CTheScripts16ScriptsForBrainsE");
long stub_f40(...) __asm__("_ZN11CWaterLevel14CreateBeachToyERK7CVector9eBeachToy");
long stub_f40(...) { return 0; }
long stub_f41(...) __asm__("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
long stub_f41(...) { return 0; }
long stub_f42(...) __asm__("_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
long stub_f42(...) { return 0; }
char stub_g43[65536] __asm__("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
long stub_f44(...) __asm__("_ZN12CCivilianPedC1E8ePedTypej");
long stub_f44(...) { return 0; }
char stub_g45[65536] __asm__("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
long stub_f46(...) __asm__("_ZN12CDummyObject12CreateObjectEv");
long stub_f46(...) { return 0; }
long stub_f47(...) __asm__("_ZN12CDummyObject16UpdateFromObjectEP7CObject");
long stub_f47(...) { return 0; }
long stub_f48(...) __asm__("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
long stub_f48(...) { return 0; }
long stub_f49(...) __asm__("_ZN12CTaskManager7SetTaskEP5CTaskib");
long stub_f49(...) { return 0; }
long stub_f50(...) __asm__("_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib");
long stub_f50(...) { return 0; }
long stub_f51(...) __asm__("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
long stub_f51(...) { return 0; }
long stub_f52(...) __asm__("_ZN13CEmergencyPedC1Ejj");
long stub_f52(...) { return 0; }
long stub_f53(...) __asm__("_ZN13CEventSexyPedC1EP4CPed");
long stub_f53(...) { return 0; }
long stub_f54(...) __asm__("_ZN13CEventSexyPedD1Ev");
long stub_f54(...) { return 0; }
long stub_f55(...) __asm__("_ZN13CPedPlacement21IsPositionClearForPedERK7CVectorfiPP7CEntityhhh");
long stub_f55(...) { return 0; }
char stub_g56[65536] __asm__("_ZN14MobileSettings8settingsE");
long stub_f57(...) __asm__("_ZN14SurfaceInfos_c11IsSkateableEj");
long stub_f57(...) { return 0; }
long stub_f58(...) __asm__("_ZN14SurfaceInfos_c7IsBeachEj");
long stub_f58(...) { return 0; }
long stub_f59(...) __asm__("_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh");
long stub_f59(...) { return 0; }
long stub_f60(...) __asm__("_ZN15CEventAttractorD1Ev");
long stub_f60(...) { return 0; }
int stub_PickRandomCar(void* self, bool, bool) __asm__("_ZN15CLoadedCarGroup13PickRandomCarEbb") __attribute__((weak));
int stub_PickRandomCar(void* self, bool, bool) { return *(short*)self; }
char stub_g62[65536] __asm__("_ZN15CPedGroupPlacer14ms_maxGangSizeE");
char stub_g63[65536] __asm__("_ZN15CPedGroupPlacer14ms_minGangSizeE");
long stub_f64(...) __asm__("_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib");
long stub_f64(...) { return 0; }
long stub_f65(...) __asm__("_ZN16CPedIntelligence19ProcessEventHandlerEv");
long stub_f65(...) { return 0; }
long stub_f66(...) __asm__("_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi");
long stub_f66(...) { return 0; }
long stub_f67(...) __asm__("_ZN16CPedIntelligence7ProcessEv");
long stub_f67(...) { return 0; }
char stub_g68[65536] __asm__("_ZN17CScriptsForBrains27CheckIfNewEntityNeedsScriptEP7CEntityaP13CPedGenerator");
char stub_g69[65536] __asm__("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
long stub_f70(...) __asm__("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
long stub_f70(...) { return 0; }
long stub_f71(...) __asm__("_ZN18CTaskComplexWanderC2Eihbf");
long stub_f71(...) { return 0; }
long stub_f72(...) __asm__("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
long stub_f72(...) { return 0; }
long stub_f73(...) __asm__("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
long stub_f73(...) { return 0; }
long stub_f74(...) __asm__("_ZN19CEventScriptCommandC1EiP5CTaskb");
long stub_f74(...) { return 0; }
long stub_f75(...) __asm__("_ZN19CEventScriptCommandD1Ev");
long stub_f75(...) { return 0; }
long stub_f76(...) __asm__("_ZN20CPedAttractorManager25HasQueueTailArrivedAtSlotEPK9C2dEffectPK7CEntity");
long stub_f76(...) { return 0; }
long stub_f77(...) __asm__("_ZN20CTaskComplexSunbathe11CanSunbatheEv");
long stub_f77(...) { return 0; }
long stub_f78(...) __asm__("_ZN20CTaskComplexSunbatheC1EP7CObjectb");
long stub_f78(...) { return 0; }
long stub_f79(...) __asm__("_ZN21CEventAcquaintancePedC2EP4CPed");
long stub_f79(...) { return 0; }
long stub_f80(...) __asm__("_ZN21CEventAcquaintancePedD2Ev");
long stub_f80(...) { return 0; }
long stub_f81(...) __asm__("_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb");
long stub_f81(...) { return 0; }
long stub_f82(...) __asm__("_ZN21CTaskSimpleStandStillC1Eibbf");
long stub_f82(...) { return 0; }
long stub_f83(...) __asm__("_ZN22CPedAttractorPedPlacer16PlacePedAtEffectERK9C2dEffectP7CEntityP4CPedf");
long stub_f83(...) { return 0; }
long stub_f84(...) __asm__("_ZN22CTaskComplexBeInCoupleC1EP4CPedhhhf");
long stub_f84(...) { return 0; }
long stub_f85(...) __asm__("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
long stub_f85(...) { return 0; }
char stub_g86[65536] __asm__("_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE");
long stub_f87(...) __asm__("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
long stub_f87(...) { return 0; }
long stub_f88(...) __asm__("_ZN4CPed12CanBeDeletedEv");
long stub_f88(...) { return 0; }
long stub_f89(...) __asm__("_ZN4CPed16GetWalkAnimSpeedEv");
long stub_f89(...) { return 0; }
long stub_f90(...) __asm__("_ZN4CPed16SetCharCreatedByEh");
long stub_f90(...) { return 0; }
long stub_f91(...) __asm__("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
long stub_f91(...) { return 0; }
long stub_f92(...) __asm__("_ZN4CPed16SetCurrentWeaponEi");
long stub_f92(...) { return 0; }
long stub_f93(...) __asm__("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
long stub_f93(...) { return 0; }
void stub_del94(void* p, unsigned long) __asm__("_ZN4CPeddlEPvm");
void stub_del94(void* p, unsigned long) { std::free(p); }
void* stub_new95(unsigned long size) __asm__("_ZN4CPednwEm");
void* stub_new95(unsigned long size) { return std::malloc(size); }
char stub_g96[65536] __asm__("_ZN5CGame8currAreaE");
void stub_del97(void* p, unsigned long) __asm__("_ZN5CTaskdlEPvm");
void stub_del97(void* p, unsigned long) { std::free(p); }
void* stub_new98(unsigned long size) __asm__("_ZN5CTasknwEm");
void* stub_new98(unsigned long size) { return std::malloc(size); }
char stub_g99[65536] __asm__("_ZN6CCheat15m_aCheatsActiveE");
char stub_g100[65536] __asm__("_ZN6CClock18ms_nGameClockHoursE");
int stub_GangModel(short gang) __asm__("_ZN6CGangs18ChooseGangPedModelEs");
int stub_GangModel(short gang) { return gang + 100; }
char stub_g102[65536] __asm__("_ZN6CGangs4GangE");
char stub_g103[65536] __asm__("_ZN6CPools11ms_pPedPoolE");
char stub_g104[65536] __asm__("_ZN6CPools13ms_pDummyPoolE");
char stub_g105[65536] __asm__("_ZN6CPools14ms_pObjectPoolE");
char stub_g106[65536] __asm__("_ZN6CTimer14m_FrameCounterE");
char stub_g107[65536] __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
char stub_g108[65536] __asm__("_ZN6CWorld13PlayerInFocusE");
char stub_g109[65536] __asm__("_ZN6CWorld17ms_aRepeatSectorsE");
long stub_f110(...) __asm__("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
long stub_f110(...) { return 0; }
long stub_f111(...) __asm__("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
long stub_f111(...) { return 0; }
char stub_g112[65536] __asm__("_ZN6CWorld19ms_nCurrentScanCodeE");
long stub_f113(...) __asm__("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
long stub_f113(...) { return 0; }
long stub_f114(...) __asm__("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
long stub_f114(...) { return 0; }
long stub_f115(...) __asm__("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb");
long stub_f115(...) { return 0; }
long stub_f116(...) __asm__("_ZN6CWorld3AddEP7CEntity");
long stub_f116(...) { return 0; }
long stub_f117(...) __asm__("_ZN6CWorld6RemoveEP7CEntity");
long stub_f117(...) { return 0; }
char stub_g118[65536] __asm__("_ZN6CWorld7PlayersE");
long stub_f119(...) __asm__("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
long stub_f119(...) { return 0; }
long stub_f120(...) __asm__("_ZN7CCopPedC1E8eCopType");
long stub_f120(...) { return 0; }
long stub_f121(...) __asm__("_ZN7CDarkel13FrenzyOnGoingEv");
long stub_f121(...) { return 0; }
long stub_f122(...) __asm__("_ZN7CEntity11GetColModelEv") __attribute__((weak));
long stub_f122(...) { return 0; }
long stub_f123(...) __asm__("_ZN7CEntity13GetIsOnScreenEv") __attribute__((weak));
long stub_f123(...) { return 0; }
long stub_f124(...) __asm__("_ZN7CEntity13UpdateRwFrameEv") __attribute__((weak));
long stub_f124(...) { return 0; }
long stub_f125(...) __asm__("_ZN7CEntity17GetRandom2dEffectEih") __attribute__((weak));
long stub_f125(...) { return 0; }
long stub_f126(...) __asm__("_ZN7CEntity17RegisterReferenceEPPS_") __attribute__((weak));
long stub_f126(...) { return 0; }
long stub_f127(...) __asm__("_ZN7CEntity17ResolveReferencesEv") __attribute__((weak));
long stub_f127(...) { return 0; }
long stub_f128(...) __asm__("_ZN7CEntity9IsVisibleEv") __attribute__((weak));
long stub_f128(...) { return 0; }
long stub_f129(...) __asm__("_ZN7CMatrix14SetRotateZOnlyEf") __attribute__((weak));
long stub_f129(...) { return 0; }
long stub_f130(...) __asm__("_ZN7CMatrix9SetRotateEfff") __attribute__((weak));
long stub_f130(...) { return 0; }
long stub_f131(...) __asm__("_ZN7CObject12CanBeDeletedEv");
long stub_f131(...) { return 0; }
long stub_f132(...) __asm__("_ZN7CObject15SetRelatedDummyEP12CDummyObject");
long stub_f132(...) { return 0; }
long stub_f133(...) __asm__("_ZN7CObjectC1Eib");
long stub_f133(...) { return 0; }
void stub_del134(void* p, unsigned long) __asm__("_ZN7CObjectdlEPvm");
void stub_del134(void* p, unsigned long) { std::free(p); }
void* stub_new135(unsigned long size) __asm__("_ZN7CObjectnwEm");
void* stub_new135(unsigned long size) { return std::malloc(size); }
long stub_f136(...) __asm__("_ZN7CVector9NormaliseEv") __attribute__((weak));
long stub_f136(...) { return 0; }
char stub_g137[65536] __asm__("_ZN8CCarCtrl13NumParkedCarsE");
char stub_g138[65536] __asm__("_ZN8CCarCtrl13NumRandomCarsE");
char stub_g139[65536] __asm__("_ZN8CCarCtrl14NumMissionCarsE");
char stub_g140[65536] __asm__("_ZN8CCarCtrl18NumLawEnforcerCarsE");
char stub_g141[65536] __asm__("_ZN8CCarCtrl19NumAmbulancesOnDutyE");
char stub_g142[65536] __asm__("_ZN8CCarCtrl19NumFireTrucksOnDutyE");
char stub_g143[65536] __asm__("_ZN8CCarCtrl20CarDensityMultiplierE");
char stub_g144[65536] __asm__("_ZN8CCarCtrl20MaxNumberOfCarsInUseE");
long stub_f145(...) __asm__("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
long stub_f145(...) { return 0; }
unsigned long long stub_OpenFile(const char* name, const char*) __asm__("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long long stub_OpenFile(const char* name, const char*) { fakeLineIndex = 0; fakeIsCar = std::strstr(name, "CAR") != nullptr; return 1; }
bool stub_ReadLine(unsigned long long, char* buf, int) __asm__("_ZN8CFileMgr8ReadLineEyPci");
bool stub_ReadLine(unsigned long long, char* buf, int) { const char* const* lines = fakeIsCar ? carLines : pedLines; int count = fakeIsCar ? carLineCount : pedLineCount; if (fakeLineIndex >= count) return false; std::strcpy(buf, lines[fakeLineIndex++]); return true; }
long stub_f148(...) __asm__("_ZN8CFileMgr9ChangeDirEPKc");
long stub_f148(...) { return 0; }
long stub_f149(...) __asm__("_ZN8CFileMgr9CloseFileEy");
long stub_f149(...) { return 0; }
void stub_del150(void* p, unsigned long) __asm__("_ZN8CVehicledlEPvm");
void stub_del150(void* p, unsigned long) { std::free(p); }
void* stub_new151(unsigned long size) __asm__("_ZN8CVehiclenwEm");
void* stub_new151(unsigned long size) { return std::malloc(size); }
char stub_g152[65536] __asm__("_ZN8CWeather13WeatherRegionE");
char stub_g153[65536] __asm__("_ZN8CWeather4RainE");
long stub_f154(...) __asm__("_ZN9CColStore13LoadCollisionE7CVectorb");
long stub_f154(...) { return 0; }
long stub_f155(...) __asm__("_ZN9CGangWars19DontCreateCiviliansEv");
long stub_f155(...) { return 0; }
long stub_f156(...) __asm__("_ZN9CGangWars22GangWarFightingGoingOnEv");
long stub_f156(...) { return 0; }
long stub_f157(...) __asm__("_ZN9CPathFind24GeneratePedCreationCoorsEffffffP7CVectorP12CNodeAddressS3_PfbP7CMatrix");
long stub_f157(...) { return 0; }
long stub_f158(...) __asm__("_ZN9CPathFind25FindNthNodeClosestToCoorsE7CVectorhfbbibbP12CNodeAddress");
long stub_f158(...) { return 0; }
long stub_f159(...) __asm__("_ZN9CPathFind28TakeWidthIntoAccountForCoorsE12CNodeAddressS0_tPfS1_");
long stub_f159(...) { return 0; }
long stub_f160(...) __asm__("_ZN9CPathFind33GeneratePedCreationCoors_InteriorEffP7CVectorP12CNodeAddressS3_Pf");
long stub_f160(...) { return 0; }
long stub_f161(...) __asm__("_ZN9CPhysical15AddToMovingListEv");
long stub_f161(...) { return 0; }
long stub_f162(...) __asm__("_ZN9CPopCycle14FindNewPedTypeEP8ePedTypePibb");
long stub_f162(...) { return 0; }
char stub_g163[65536] __asm__("_ZN9CPopCycle14m_NumCops_PedsE");
char stub_g164[65536] __asm__("_ZN9CPopCycle15m_NumGangs_PedsE");
char stub_g165[65536] __asm__("_ZN9CPopCycle15m_NumOther_PedsE");
char stub_g166[65536] __asm__("_ZN9CPopCycle17m_NumDealers_PedsE");
bool stub_Acceptable(int) __asm__("_ZN9CPopCycle28PedIsAcceptableInCurrentZoneEi");
bool stub_Acceptable(int) { return true; }
long stub_f168(...) __asm__("_ZNK15CPedGroupPlacer10PlaceGroupE8ePedTypeiRK7CVectori");
long stub_f168(...) { return 0; }
long stub_f169(...) __asm__("_ZNK16CPedIntelligence11GetTaskHoldEb");
long stub_f169(...) { return 0; }
long stub_f170(...) __asm__("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag") __attribute__((weak));
long stub_f170(...) { return 0; }
long stub_f171(...) __asm__("_ZNK4CPed8IsPlayerEv");
long stub_f171(...) { return 0; }
long stub_f172(...) __asm__("_ZNK7CEntity13GetIsTouchingERK7CVectorf") __attribute__((weak));
long stub_f172(...) { return 0; }
long stub_f173(...) __asm__("_ZNK7CEntity14GetBoundCentreER7CVector") __attribute__((weak));
long stub_f173(...) { return 0; }
long stub_f174(...) __asm__("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag") __attribute__((weak));
long stub_f174(...) { return 0; }
long stub_f175(...) __asm__("_ZNK8CVehicle9UsesSirenEv");
long stub_f175(...) { return 0; }
char stub_g176[65536] __asm__("_ZTV21CTaskComplexWanderCop");
char stub_g177[65536] __asm__("_ZTV26CTaskComplexWanderCriminal");
char stub_g178[65536] __asm__("_ZTV25CEventAcquaintancePedHate");
long stub_f179(...) __asm__("_ZmlRK7CMatrixRK7CVector");
long stub_f179(...) { return 0; }
char stub_g181[65536] __asm__("g_surfaceInfos");
} // extern "C"

static char infos[600][0x80];
static void SetInfo(int model, int type, int stat, short refCount = 0) {
    modelInfoPtrs[model] = infos[model];
    std::memset(infos[model], 0, 0x80);
    *(int*)(infos[model] + 0x54) = type;
    *(int*)(infos[model] + 0x58) = stat;
    *(short*)(infos[model] + 0x22) = refCount;
    *(unsigned short*)(infos[model] + 0x5C) = 0x1000;
    *(void**)(infos[model] + 0x40) = (void*)1;
    infoForModel[model * 0x14 + 0x10] = 1;
}
int main() {
    std::srand(12345);
    char b[] = "black", w[] = "white", o[] = "oriental", h[] = "hispanic";
    char x[] = "xray", bb[] = "xb";
    CHECK((int)CPopulation::FindPedRaceFromName(b) == 1);
    CHECK((int)CPopulation::FindPedRaceFromName(w) == 2);
    CHECK((int)CPopulation::FindPedRaceFromName(o) == 3);
    CHECK((int)CPopulation::FindPedRaceFromName(h) == 4);
    CHECK((int)CPopulation::FindPedRaceFromName(x) == 0);
    CHECK((int)CPopulation::FindPedRaceFromName(bb) == 1); // 2nd char
    CHECK(CPopulation::m_TranslationArray[5][1] == 12);
    CHECK(CPopulation::m_TranslationArray[32][2] == 56);

    CPopulation::ms_nNumDealers = 9;
    CPopulation::Initialise();
    CHECK(CPopulation::m_CountDownToPedsAtStart == 5);
    CHECK(CPopulation::PedDensityMultiplier == 1.0f);
    CHECK(CPopulation::ms_nNumDealers == 9); // not reset: quirk
    CHECK(CPopulation::m_nNumPedsInGroup[0] == 2);
    CHECK(CPopulation::m_PedGroups[0][0] == 10);
    CHECK(CPopulation::m_PedGroups[0][1] == 11);
    CHECK(CPopulation::m_PedGroups[0][2] == 2000);
    CHECK(CPopulation::m_nNumPedsInGroup[1] == 0); // unknown-only group
    CHECK(CPopulation::m_nNumCarsInGroup[0] == 1);
    CHECK(CPopulation::m_CarGroups[0][0] == 400);
    CHECK(CPopulation::m_CarGroups[0][1] == 2000);

    // UpdatePedCount
    alignas(8) static char ped[0x988];
    std::memset(ped, 0, sizeof(ped));
    *(int*)(ped + 0x720) = 4;
    CPopulation::UpdatePedCount((CPed*)ped, 0);
    CHECK(CPopulation::ms_nNumCivMale == 1);
    CPopulation::UpdatePedCount((CPed*)ped, 0);
    CHECK(CPopulation::ms_nNumCivMale == 1); // already counted
    CPopulation::UpdatePedCount((CPed*)ped, 1);
    CHECK(CPopulation::ms_nNumCivMale == 0);
    *(int*)(ped + 0x720) = 9;
    CPopulation::UpdatePedCount((CPed*)ped, 0);
    CHECK(CPopulation::ms_nNumGang[2] == 1);
    CPopulation::UpdatePedCount((CPed*)ped, 1);
    CHECK(CPopulation::ms_nNumGang[2] == 0);

    CHECK(!CPopulation::ArePedStatsCompatible(18, 20));
    CHECK(CPopulation::ArePedStatsCompatible(18, 24));
    CHECK(CPopulation::ArePedStatsCompatible(20, 21));
    CHECK(!CPopulation::ArePedStatsCompatible(3, 20));
    CHECK(!CPopulation::ArePedStatsCompatible(30, 20));

    fewerPeds = true;
    CHECK(CPopulation::FindPedDensityMultiplierCullZone() == 0.6f);
    fewerPeds = false;
    CHECK(CPopulation::FindPedDensityMultiplierCullZone() == 1.0f);
    CHECK(CPopulation::FindPedMultiplierMotorway() == 1.0f);
    CPopulation::m_bMoreCarsAndFewerPeds = 1;
    CHECK(CPopulation::FindCarMultiplierMotorway() == 1.7f);
    CPopulation::m_bMoreCarsAndFewerPeds = 0;
    CHECK(CPopulation::PedCreationDistMultiplier() == 1.0f);
    miSamsiteRef = 1234;
    CHECK(CPopulation::FindDummyDistForModel(1234) == 750.0f);
    CHECK(CPopulation::FindDummyDistForModel(7) == 80.0f);

    SetInfo(50, 4, 38);
    SetInfo(51, 5, 20);
    SetInfo(52, 6, 20);
    CHECK(CPopulation::IsMale(50));
    CHECK(CPopulation::IsFemale(51));
    CHECK(CPopulation::IsSunbather(50));
    CHECK(CPopulation::CanJeerAtStripper(50));
    CHECK(!CPopulation::CanSolicitPlayerInCar(50));
    CHECK(CPopulation::PedMICanBeCreatedAtAttractor(50));
    CHECK(!CPopulation::PedMICanBeCreatedInInterior(52));
    char cop[] = "COPSIT", dancer[] = "DANCER", barguy[] = "BARGUY";
    char stripw[] = "STRIPW", stripm[] = "STRIPM";
    CHECK(CPopulation::PedMICanBeCreatedAtThisAttractor(52, cop));
    CHECK(!CPopulation::PedMICanBeCreatedAtThisAttractor(50, cop));
    CHECK(!CPopulation::PedMICanBeCreatedAtThisAttractor(50, dancer));
    SetInfo(12, 4, 20);
    CHECK(CPopulation::PedMICanBeCreatedAtThisAttractor(12, dancer));
    CHECK(CPopulation::PedMICanBeCreatedAtThisAttractor(51, barguy)); // 50 is excluded
    SetInfo(27, 4, 20);
    CHECK(!CPopulation::PedMICanBeCreatedAtThisAttractor(27, barguy));
    SetInfo(87, 5, 20);
    CHECK(CPopulation::PedMICanBeCreatedAtThisAttractor(87, stripw));
    CHECK(!CPopulation::PedMICanBeCreatedAtThisAttractor(87, stripm));
    CHECK(CPopulation::PedMICanBeCreatedAtThisAttractor(50, nullptr));

    // ChooseCivilianOccupation: refCount outer, slot inner
    currAreaRef = 0; rainRef = 0.0f;
    for (int i = 0; i < 8; i++) pedsLoaded[i] = -1;
    SetInfo(60, 4, 20, 1);
    SetInfo(61, 4, 20, 0);
    pedsLoaded[0] = 60; pedsLoaded[1] = 61;
    CHECK(CPopulation::ChooseCivilianOccupation(true, false, -1, -1, -1,
          true, true, false, nullptr) == 61); // refCount 0 wins
    CHECK(CPopulation::ChooseCivilianOccupation(false, true, -1, -1, -1,
          true, true, false, nullptr) == -1);
    CHECK(CPopulation::ChooseCivilianOccupation(false, true, -1, -1, -1,
          true, false, false, nullptr) == 7);

    CHECK(CPopulation::ChooseGangOccupation(3) == 103);
    CHECK(CPopulation::ChoosePolicePedOccupation() == 0);
    CHECK(!CPopulation::IsSecurityGuard((ePedType)6));
    CHECK(!CPopulation::CanSolicitPlayerOnFoot(50));

    CHECK(CPopulation::FindSpecificDriverModelForCar_ToUse(409) == 255);
    CHECK(CPopulation::FindSpecificDriverModelForCar_ToUse(420) == 261);
    CHECK(CPopulation::FindSpecificDriverModelForCar_ToUse(481) == 23);
    CHECK(CPopulation::FindSpecificDriverModelForCar_ToUse(400) == -1);
    int m463 = CPopulation::FindSpecificDriverModelForCar_ToUse(463);
    CHECK(m463 == 247 || m463 == 248 || m463 == -1);
    CPopulation::LoadSpecificDriverModelsForCar(409);
    CHECK(requestedModel == 255);
    CPopulation::RemoveSpecificDriverModelsForCar(409);
    CHECK(deletableModel == 255 && txdModel == 255);

    CPopulation::m_LoadedGangCars[2].aMembers[0] = 777;
    CHECK(CPopulation::PickGangCar(2) == 777);

    alignas(8) static char effect[0x40];
    std::memset(effect, 0, sizeof(effect));
    effect[0x34] = 0; // time-restricted type
    clockHoursRef = 12;
    CHECK(CPopulation::IsCorrectTimeOfDayForEffect((C2dEffect*)effect));
    clockHoursRef = 3;
    CHECK(!CPopulation::IsCorrectTimeOfDayForEffect((C2dEffect*)effect));
    effect[0x34] = 5;
    CHECK(CPopulation::IsCorrectTimeOfDayForEffect((C2dEffect*)effect));

    CPopulation::Shutdown();
    CPopulation::MoveCarsAndPedsOutOfAbandonedZones();
    CHECK(CPopulation::AddExistingPedInCar((CPed*)ped, nullptr) == (CPed*)ped);
    if (failures == 0)
        std::printf("test_population: all checks passed\n");
    return failures ? 1 : 0;
}

