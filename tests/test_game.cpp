// Host tests for CGame (reversed, NOT verified on device).
// All external symbols Game.cpp needs are stubbed here only.
// Stubs for symbols already reversed in this repo are weak and
// come first in the generated block below.
#include <cmath>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/Game.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- stub state ------------------------------------------------------
static const int kMaxStubs = 512;
static int g_log[16384];
static int g_logCount = 0;
static void* g_stubRet[kMaxStubs];
static void* g_lastArgs[kMaxStubs][4];
static float g_lastFloat[kMaxStubs];
static float g_lastFloat2[kMaxStubs];
static uint32 g_cycleSeq[64];
static int g_cycleCount = 0;
static int g_cycleIdx = 0;
static uint32 g_cyclesPerMs = 1;
static bool g_genericLoadOut = false;
static bool g_reenterDrastic = false;
static float g_bbox[6];

static const char* const* StubNames();

static void* StubHit(int id, void* a, void* b, void* c, void* d) {
    if (g_logCount < 16384)
        g_log[g_logCount++] = id;
    g_lastArgs[id][0] = a;
    g_lastArgs[id][1] = b;
    g_lastArgs[id][2] = c;
    g_lastArgs[id][3] = d;
    const char* name = StubNames()[id];
    if (std::strcmp(name, "CTimer::GetCurrentTimeInCycles()") == 0) {
        uint32 v = g_cycleIdx < g_cycleCount ? g_cycleSeq[g_cycleIdx++] : 0;
        return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
    }
    if (std::strcmp(name, "CTimer::GetCyclesPerMillisecond()") == 0)
        return reinterpret_cast<void*>(
            static_cast<uintptr_t>(g_cyclesPerMs));
    if (std::strcmp(name, "CGenericGameStorage::GenericLoad(bool&)") == 0)
        *static_cast<bool*>(a) = g_genericLoadOut;
    if (std::strcmp(name, "RpWorldCreate(RwBBox*)") == 0 && a != nullptr)
        std::memcpy(g_bbox, a, sizeof(g_bbox));
    if (g_reenterDrastic &&
        std::strcmp(name, "CStreaming::LoadAllRequestedModels(bool)") == 0) {
        g_reenterDrastic = false;
        CGame::DrasticTidyUpMemory(true);  // must be a no-op (bInside)
    }
    return g_stubRet[id];
}
// ---- generated stubs: weak = already reversed in ledger ----
static const char* kStubNames[] = {
    "CCollision::SortOutCollisionAfterLoad()",
    "CCollision::Init()",
    "CCollision::Update()",
    "CCollision::Shutdown()",
    "CGameLogic::InitAtStartOfGame()",
    "CGameLogic::Update()",
    "CGameLogic::ClearSkip(bool)",
    "CMemoryMgr::Init()",
    "CModelInfo::Initialise()",
    "CModelInfo::ShutDown()",
    "CPlaceable::InitMatrixArray()",
    "CStreaming::ReadIniFile()",
    "CStreaming::InitImageList()",
    "CStreaming::DisableCopBikes(bool)",
    "CStreaming::LoadInitialPeds()",
    "CStreaming::LoadInitialWeapons()",
    "CStreaming::RemoveBigBuildings()",
    "CStreaming::LoadInitialVehicles()",
    "CStreaming::LoadAllRequestedModels(bool)",
    "CStreaming::RemoveInappropriatePedModels()",
    "CStreaming::ReInit()",
    "CStreaming::Update()",
    "CStreaming::Shutdown()",
    "MobileMenu::LoadFailed()",
    "MobileMenu::Update()",
    "CFileLoader::LoadLevel(char const*)",
    "CMenuSystem::Initialise()",
    "CPlayerInfo::LoadPlayerSkin()",
    "CPlayerInfo::DeletePlayerSkin()",
    "CPlayerInfo::Clear()",
    "CPopulation::Initialise()",
    "CPopulation::Update(bool)",
    "CTheScripts::StartTestScript()",
    "CTheScripts::UndoBuildingSwaps()",
    "CTheScripts::IsPlayerOnAMission()",
    "CTheScripts::RemoveScriptTextureDictionary()",
    "CTheScripts::UndoEntityInvisibilitySettings()",
    "CTheScripts::Init()",
    "CTheScripts::Process()",
    "CWaterLevel::PreRenderWater()",
    "CWaterLevel::WaterLevelInitialise()",
    "CWaterLevel::Shutdown()",
    "CAnimManager::Initialise()",
    "CAnimManager::LoadAnimFiles()",
    "CAnimManager::Shutdown()",
    "CAudioEngine::Initialise()",
    "CAudioEngine::ResetStatistics()",
    "CAudioEngine::ResetSoundEffects()",
    "CAudioEngine::Restart()",
    "CCutsceneMgr::Initialise()",
    "CCutsceneMgr::Update()",
    "CCutsceneMgr::Shutdown()",
    "CFireManager::Init()",
    "CFireManager::Update()",
    "CFireManager::Shutdown()",
    "CMenuManager::MessageScreen(char*, bool, bool)",
    "CMenuManager::UnloadTextures()",
    "CPostEffects::Initialise()",
    "CPostEffects::ScriptResetForEffects()",
    "CPostEffects::Close()",
    "CPostEffects::Update()",
    "BreakManager_c::Exit()",
    "BreakManager_c::Init()",
    "BreakManager_c::Update(float)",
    "BreakManager_c::ResetAll()",
    "CTempColModels::Initialise()",
    "CTempColModels::Shutdown()",
    "SurfaceInfos_c::Init()",
    "CTouchInterface::LoadTouchControls()",
    "CTouchInterface::Clear()",
    "CTouchInterface::DeleteAll()",
    "ProcObjectMan_c::Exit()",
    "ProcObjectMan_c::Init()",
    "ProcObjectMan_c::Update()",
    "CTaskSimpleFight::LoadMeleeData()",
    "CEntryExitManager::ShutdownForRestart()",
    "CEntryExitManager::PostEntryExitsCreation()",
    "CEntryExitManager::Init()",
    "CEntryExitManager::Update()",
    "CEntryExitManager::Shutdown()",
    "CVehicleModelInfo::ShutdownLightTexture()",
    "CVehicleModelInfo::ShutdownEnvironmentMaps()",
    "CVehicleModelInfo::DeleteVehicleColourTextures()",
    "CVehicleRecording::InitAtStartOfGame()",
    "CVehicleRecording::Init()",
    "CVehicleRecording::ShutDown()",
    "InteriorManager_c::Exit()",
    "InteriorManager_c::Init()",
    "InteriorManager_c::Update()",
    "CVisibilityPlugins::Initialise()",
    "CVisibilityPlugins::Shutdown()",
    "CAnimBlendHierarchy::MoveMemory()",
    "CGenericGameStorage::GenericLoad(bool&)",
    "CGenericGameStorage::RestoreForStartLoad()",
    "CGenericGameStorage::InitRadioStationPositionList()",
    "TextureDatabaseRuntime::Load(char const*, bool, TextureDatabaseFormat)",
    "TextureDatabaseRuntime::Unload()",
    "CHID::Update()",
    "CHud::Initialise()",
    "CHud::ReInitialise()",
    "CHud::Shutdown()",
    "CPad::Initialise()",
    "CPad::UpdatePads()",
    "CPad::Clear(bool, bool)",
    "CPad::GetPad(int)",
    "CPed::Initialise()",
    "Fx_c::Exit()",
    "Fx_c::Init()",
    "Fx_c::Reset()",
    "Fx_c::Update(RwCamera*, float)",
    "CFont::Initialise()",
    "CFont::InitPerFrame()",
    "CFont::Shutdown()",
    "CHeli::UpdateHelis()",
    "CHeli::InitHelis()",
    "CCheat::ResetCheats()",
    "CCheat::ProcessAllCheats()",
    "CCheat::DoCheats()",
    "CClock::Initialise(unsigned int)",
    "CClock::Update()",
    "CMaths::InitMathsTables()",
    "CPlane::InitPlaneGenerationAndRemoval()",
    "CRadar::Initialise()",
    "CRadar::LoadTextures()",
    "CRadar::RemoveRadarSections()",
    "CRadar::Shutdown()",
    "CStats::Init()",
    "CTimer::Initialise()",
    "CTimer::GetCurrentTimeInCycles()",
    "CTimer::GetCyclesPerMillisecond()",
    "CTimer::Stop()",
    "CTimer::Resume()",
    "CTimer::Update()",
    "CTimer::Suspend()",
    "CTimer::Shutdown()",
    "CTrain::InitTrains()",
    "CTrain::UpdateTrains()",
    "CTrain::Shutdown()",
    "CWorld::Initialise()",
    "CWorld::ClearForRestart()",
    "CWorld::Remove(CEntity*)",
    "CWorld::Process()",
    "CWorld::ShutDown()",
    "CCamera::SetRwCamera(RwCamera*)",
    "CCamera::SetFadeColour(unsigned char, unsigned char, unsigned char)",
    "CCamera::Init()",
    "CCamera::Process()",
    "CWanted::UpdateEachFrame()",
    "CWanted::InitialiseStaticVariables()",
    "CWeapon::UpdateWeapons()",
    "CWeapon::ShutdownWeapons()",
    "CWeapon::InitialiseWeapons()",
    "CCarCtrl::RemoveDistantCars()",
    "CCarCtrl::GenerateRandomCars()",
    "CCarCtrl::PruneVehiclesOfInterest()",
    "CCarCtrl::RemoveCarsIfThePoolGetsFull()",
    "CCarCtrl::Init()",
    "CCarCtrl::ReInit()",
    "CFileMgr::Initialise()",
    "CGarages::Init_AfterRestart()",
    "CGarages::Init()",
    "CGarages::Update()",
    "CGarages::Shutdown()",
    "CPickups::Init()",
    "CPickups::Update()",
    "CShadows::UpdatePermanentShadows()",
    "CShadows::Init()",
    "CShadows::Shutdown()",
    "CVehicle::Shutdown()",
    "CColAccel::startCache()",
    "CColAccel::endCache()",
    "CGangWars::InitAtStartOfGame()",
    "CGangWars::Update()",
    "CMessages::ClearAllMessagesDisplayedByGame(unsigned char)",
    "CMessages::Init()",
    "CPathFind::PreparePathData()",
    "CPathFind::UpdateStreaming(bool)",
    "CPathFind::AllocatePathFindInfoMem()",
    "CPathFind::Init()",
    "CPathFind::ReInit()",
    "CPathFind::Shutdown()",
    "CPlantMgr::Initialise()",
    "CPlantMgr::Update(CVector const&)",
    "CPlantMgr::Shutdown()",
    "CPopCycle::Initialise()",
    "CPopCycle::Update()",
    "CRenderer::Init()",
    "CRenderer::Shutdown()",
    "CShopping::ShutdownForRestart()",
    "CShopping::Init()",
    "CSprite2d::InitPerFrame()",
    "CSprite2d::SetRecipNearClip()",
    "CTheZones::PostZoneCreation()",
    "CTheZones::ResetZonesRevealed()",
    "CTheZones::Init()",
    "CTheZones::Update()",
    "CTxdStore::AddTxdSlot(char const*, char const*, bool)",
    "CTxdStore::Initialise()",
    "CTxdStore::FindTxdSlot(char const*)",
    "CTxdStore::GameShutdown()",
    "CTxdStore::RemoveTxdSlot(int)",
    "CTxdStore::SetCurrentTxd(int, char const*)",
    "CTxdStore::AddRef(int)",
    "CTxdStore::Create(int)",
    "CTxdStore::LoadTxd(int, char const*)",
    "CTxdStore::Shutdown()",
    "CameraSize(RwCamera*, RwRect*, float, float)",
    "CameraCreate(int, int, int)",
    "CdStreamInit(int)",
    "LightsCreate(RpWorld*)",
    "CameraDestroy(RwCamera*)",
    "LightsDestroy(RpWorld*)",
    "LoadingScreen(char const*, char const*, char const*)",
    "RpWorldCreate(RwBBox*)",
    "RpWorldDestroy(RpWorld*)",
    "RwMatrixCreate()",
    "CreateDebugFont()",
    "RwMatrixDestroy(RwMatrixTag*)",
    "ValidateVersion()",
    "CdStreamShutdown()",
    "DestroyDebugFont()",
    "InitModelIndices()",
    "Pump_SwapBuffers()",
    "RpWorldAddCamera(RpWorld*, RwCamera*)",
    "TestModelIndices()",
    "TidyUpModelInfo2(CEntity*, bool)",
    "UseHiDetailPlayer()",
    "NeedsAmazonDownload()",
    "RpWorldRemoveCamera(RpWorld*, RwCamera*)",
    "CdStreamRemoveImages()",
    "Menu_ApplyAudioSettings()",
    "RwCameraSetFarClipPlane(RwCamera*, float)",
    "RwCameraSetNearClipPlane(RwCamera*, float)",
    "CCullZones::Init()",
    "CCullZones::Update()",
    "COcclusion::Init()",
    "CPedGroups::CleanUpForShutDown()",
    "CPedGroups::Init()",
    "CSetPieces::Init()",
    "CSetPieces::Update()",
    "CSkidmarks::Init()",
    "CSkidmarks::Clear()",
    "CSkidmarks::Update()",
    "CSkidmarks::Shutdown()",
    "CSpecialFX::Init()",
    "CSpecialFX::Update()",
    "CSpecialFX::Shutdown()",
    "CTimeCycle::Initialise(bool)",
    "CTimeCycle::InitForRestart()",
    "CTimeCycle::Update()",
    "CTimeCycle::Shutdown()",
    "CAudioZones::Init()",
    "CAudioZones::Update(bool, CVector)",
    "CPlayerSkin::Initialise()",
    "CPlayerSkin::Shutdown()",
    "CReferences::Init()",
    "CRoadBlocks::GenerateRoadBlocks()",
    "CRoadBlocks::Init()",
    "CTagManager::ShutdownForRestart()",
    "CTagManager::Init()",
    "CLoadMonitor::BeginFrame()",
    "CLoadMonitor::EndFrame()",
    "CUserDisplay::Init()",
    "CUserDisplay::Process()",
    "CCreepingFire::Update()",
    "CLocalisation::Initialise()",
    "CMovingThings::Init()",
    "CMovingThings::Update()",
    "CMovingThings::Shutdown()",
    "CQuadTreeNode::InitPool()",
    "CWaterCannons::Init()",
    "CWaterCannons::Update()",
    "CCarFXRenderer::Initialise()",
    "CCarFXRenderer::Shutdown()",
    "CConversations::Clear()",
    "CConversations::Update()",
    "CGrassRenderer::Initialise()",
    "CGrassRenderer::Shutdown()",
    "CLoadingScreen::DisplayPCScreen()",
    "CLoadingScreen::Shutdown(bool)",
    "CTaskSequences::CleanUpForShutdown()",
    "CWeaponEffects::Init()",
    "CWeaponEffects::Shutdown()",
    "MobileSettings::Initialize()",
    "CWidgetListShop::LoadFromFile()",
    "CTaskSimpleClimb::Shutdown()",
    "IKChainManager_c::Exit()",
    "IKChainManager_c::Init()",
    "IKChainManager_c::Reset()",
    "cHandlingDataMgr::LoadHandlingData()",
    "BoneNodeManager_c::Exit()",
    "BoneNodeManager_c::Init()",
    "BoneNodeManager_c::Reset()",
    "CStuntJumpManager::ShutdownForRestart()",
    "CStuntJumpManager::Init()",
    "CStuntJumpManager::Update()",
    "CStuntJumpManager::Shutdown()",
    "CTheCarGenerators::Init()",
    "CTheCarGenerators::Process()",
    "CCustomCarPlateMgr::Initialise()",
    "CCustomCarPlateMgr::Shutdown()",
    "CCustomRoadsignMgr::Initialise()",
    "CCustomRoadsignMgr::Shutdown()",
    "CInterestingEvents::ScanForNearbyEntities()",
    "CPtrListDoubleLink::Flush()",
    "CInformGroupEventQueue::Init()",
    "CInformGroupEventQueue::Flush()",
    "CRealTimeShadowManager::Exit()",
    "CRealTimeShadowManager::Init()",
    "WaterCreatureManager_c::Exit()",
    "WaterCreatureManager_c::Init()",
    "WaterCreatureManager_c::Update(float)",
    "CCustomBuildingRenderer::Initialise()",
    "CCustomBuildingRenderer::Update()",
    "CCustomBuildingRenderer::Shutdown()",
    "CInformFriendsEventQueue::Init()",
    "CInformFriendsEventQueue::Flush()",
    "CPedToPlayerConversations::Clear()",
    "CPedToPlayerConversations::Update()",
    "CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker()",
    "CDecisionMakerTypesFileLoader::ReStart()",
    "CDraw::SetFOV(float, bool)",
    "CRGBA::CRGBA(unsigned char, unsigned char, unsigned char, unsigned char)",
    "CText::Load(unsigned char)",
    "CText::Unload(unsigned char)",
    "CBirds::Init()",
    "CBirds::Update()",
    "CBirds::Shutdown()",
    "CCover::Init()",
    "CCover::Update()",
    "CDebug::DebugInitTextBuffer()",
    "CGangs::Initialise()",
    "CGlass::Init()",
    "CGlass::Update()",
    "CMBlur::MotionBlurClose()",
    "CPools::Initialise()",
    "CPools::ShutDown()",
    "CRopes::Init()",
    "CRopes::Update()",
    "CRopes::Shutdown()",
    "CBridge::Init()",
    "CBridge::Update()",
    "CClouds::Init()",
    "CClouds::Update()",
    "CClouds::Shutdown()",
    "CCranes::InitCranes()",
    "CCranes::UpdateCranes()",
    "CDarkel::Init()",
    "CDarkel::Update()",
    "CClothes::Init()",
    "CCoronas::DoSunAndMoon()",
    "CCoronas::Init()",
    "CCoronas::Update()",
    "CCoronas::Shutdown()",
    "CGridRef::Init()",
    "CIniFile::LoadIniFile()",
    "CPedType::Shutdown()",
    "CRestart::Initialise()",
    "CWeather::Init()",
    "CWeather::Update()",
    "CPedStats::LoadPedStats()",
    "CPedStats::Shutdown()",
    "operator new[](unsigned long)",
};
static const int kStubCount = 363;
extern "C" __attribute__((weak)) void* stub_0(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCollision25SortOutCollisionAfterLoadEv");
extern "C" __attribute__((weak)) void* stub_0(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(0, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_1(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCollision4InitEv");
extern "C" __attribute__((weak)) void* stub_1(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(1, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_2(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCollision6UpdateEv");
extern "C" __attribute__((weak)) void* stub_2(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(2, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_3(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCollision8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_3(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(3, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_4(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CGameLogic17InitAtStartOfGameEv");
extern "C" __attribute__((weak)) void* stub_4(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(4, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_5(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CGameLogic6UpdateEv");
extern "C" __attribute__((weak)) void* stub_5(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(5, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_6(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CGameLogic9ClearSkipEb");
extern "C" __attribute__((weak)) void* stub_6(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(6, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_7(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CMemoryMgr4InitEv");
extern "C" __attribute__((weak)) void* stub_7(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(7, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_8(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CModelInfo10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_8(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(8, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_9(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CModelInfo8ShutDownEv");
extern "C" __attribute__((weak)) void* stub_9(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(9, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_10(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CPlaceable15InitMatrixArrayEv");
extern "C" __attribute__((weak)) void* stub_10(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(10, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_11(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming11ReadIniFileEv");
extern "C" __attribute__((weak)) void* stub_11(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(11, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_12(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming13InitImageListEv");
extern "C" __attribute__((weak)) void* stub_12(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(12, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_13(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming15DisableCopBikesEb");
extern "C" __attribute__((weak)) void* stub_13(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(13, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_14(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming15LoadInitialPedsEv");
extern "C" __attribute__((weak)) void* stub_14(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(14, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_15(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming18LoadInitialWeaponsEv");
extern "C" __attribute__((weak)) void* stub_15(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(15, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_16(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming18RemoveBigBuildingsEv");
extern "C" __attribute__((weak)) void* stub_16(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(16, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_17(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming19LoadInitialVehiclesEv");
extern "C" __attribute__((weak)) void* stub_17(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(17, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_18(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
extern "C" __attribute__((weak)) void* stub_18(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(18, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_19(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming28RemoveInappropriatePedModelsEv");
extern "C" __attribute__((weak)) void* stub_19(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(19, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_20(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming6ReInitEv");
extern "C" __attribute__((weak)) void* stub_20(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(20, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_21(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming6UpdateEv");
extern "C" __attribute__((weak)) void* stub_21(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(21, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_22(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CStreaming8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_22(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(22, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_23(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10MobileMenu10LoadFailedEv");
extern "C" __attribute__((weak)) void* stub_23(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(23, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_24(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10MobileMenu6UpdateEv");
extern "C" __attribute__((weak)) void* stub_24(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(24, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_25(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CFileLoader9LoadLevelEPKc");
extern "C" __attribute__((weak)) void* stub_25(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(25, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_26(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CMenuSystem10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_26(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(26, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_27(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPlayerInfo14LoadPlayerSkinEv");
extern "C" __attribute__((weak)) void* stub_27(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(27, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_28(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPlayerInfo16DeletePlayerSkinEv");
extern "C" __attribute__((weak)) void* stub_28(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(28, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_29(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPlayerInfo5ClearEv");
extern "C" __attribute__((weak)) void* stub_29(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(29, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_30(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPopulation10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_30(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(30, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_31(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPopulation6UpdateEb");
extern "C" __attribute__((weak)) void* stub_31(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(31, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_32(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts15StartTestScriptEv");
extern "C" __attribute__((weak)) void* stub_32(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(32, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_33(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts17UndoBuildingSwapsEv");
extern "C" __attribute__((weak)) void* stub_33(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(33, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_34(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
extern "C" __attribute__((weak)) void* stub_34(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(34, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_35(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts29RemoveScriptTextureDictionaryEv");
extern "C" __attribute__((weak)) void* stub_35(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(35, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_36(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv");
extern "C" __attribute__((weak)) void* stub_36(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(36, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_37(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts4InitEv");
extern "C" __attribute__((weak)) void* stub_37(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(37, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_38(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTheScripts7ProcessEv");
extern "C" __attribute__((weak)) void* stub_38(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(38, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_39(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CWaterLevel14PreRenderWaterEv");
extern "C" __attribute__((weak)) void* stub_39(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(39, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_40(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CWaterLevel20WaterLevelInitialiseEv");
extern "C" __attribute__((weak)) void* stub_40(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(40, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_41(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CWaterLevel8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_41(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(41, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_42(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAnimManager10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_42(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(42, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_43(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAnimManager13LoadAnimFilesEv");
extern "C" __attribute__((weak)) void* stub_43(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(43, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_44(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAnimManager8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_44(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(44, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_45(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAudioEngine10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_45(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(45, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_46(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAudioEngine15ResetStatisticsEv");
extern "C" __attribute__((weak)) void* stub_46(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(46, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_47(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAudioEngine17ResetSoundEffectsEv");
extern "C" __attribute__((weak)) void* stub_47(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(47, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_48(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CAudioEngine7RestartEv");
extern "C" __attribute__((weak)) void* stub_48(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(48, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_49(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CCutsceneMgr10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_49(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(49, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_50(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CCutsceneMgr6UpdateEv");
extern "C" __attribute__((weak)) void* stub_50(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(50, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_51(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CCutsceneMgr8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_51(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(51, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_52(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CFireManager4InitEv");
extern "C" __attribute__((weak)) void* stub_52(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(52, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_53(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CFireManager6UpdateEv");
extern "C" __attribute__((weak)) void* stub_53(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(53, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_54(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CFireManager8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_54(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(54, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_55(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CMenuManager13MessageScreenEPcbb");
extern "C" __attribute__((weak)) void* stub_55(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(55, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_56(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CMenuManager14UnloadTexturesEv");
extern "C" __attribute__((weak)) void* stub_56(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(56, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_57(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CPostEffects10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_57(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(57, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_58(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CPostEffects21ScriptResetForEffectsEv");
extern "C" __attribute__((weak)) void* stub_58(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(58, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_59(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CPostEffects5CloseEv");
extern "C" __attribute__((weak)) void* stub_59(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(59, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_60(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CPostEffects6UpdateEv");
extern "C" __attribute__((weak)) void* stub_60(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(60, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_61(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14BreakManager_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_61(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(61, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_62(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14BreakManager_c4InitEv");
extern "C" __attribute__((weak)) void* stub_62(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(62, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_63(void* a, float f) asm("_ZN14BreakManager_c6UpdateEf");
extern "C" __attribute__((weak)) void* stub_63(void* a, float f) { const int id = 63; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" __attribute__((weak)) void* stub_64(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14BreakManager_c8ResetAllEv");
extern "C" __attribute__((weak)) void* stub_64(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(64, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_65(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CTempColModels10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_65(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(65, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_66(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CTempColModels8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_66(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(66, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_67(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14SurfaceInfos_c4InitEv");
extern "C" __attribute__((weak)) void* stub_67(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(67, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_68(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15CTouchInterface17LoadTouchControlsEv");
extern "C" __attribute__((weak)) void* stub_68(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(68, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_69(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15CTouchInterface5ClearEv");
extern "C" __attribute__((weak)) void* stub_69(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(69, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_70(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15CTouchInterface9DeleteAllEv");
extern "C" __attribute__((weak)) void* stub_70(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(70, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_71(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15ProcObjectMan_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_71(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(71, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_72(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15ProcObjectMan_c4InitEv");
extern "C" __attribute__((weak)) void* stub_72(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(72, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_73(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15ProcObjectMan_c6UpdateEv");
extern "C" __attribute__((weak)) void* stub_73(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(73, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_74(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16CTaskSimpleFight13LoadMeleeDataEv");
extern "C" __attribute__((weak)) void* stub_74(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(74, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_75(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CEntryExitManager18ShutdownForRestartEv");
extern "C" __attribute__((weak)) void* stub_75(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(75, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_76(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CEntryExitManager22PostEntryExitsCreationEv");
extern "C" __attribute__((weak)) void* stub_76(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(76, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_77(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CEntryExitManager4InitEv");
extern "C" __attribute__((weak)) void* stub_77(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(77, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_78(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CEntryExitManager6UpdateEv");
extern "C" __attribute__((weak)) void* stub_78(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(78, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_79(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CEntryExitManager8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_79(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(79, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_80(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleModelInfo20ShutdownLightTextureEv");
extern "C" __attribute__((weak)) void* stub_80(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(80, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_81(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleModelInfo23ShutdownEnvironmentMapsEv");
extern "C" __attribute__((weak)) void* stub_81(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(81, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_82(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleModelInfo27DeleteVehicleColourTexturesEv");
extern "C" __attribute__((weak)) void* stub_82(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(82, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_83(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleRecording17InitAtStartOfGameEv");
extern "C" __attribute__((weak)) void* stub_83(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(83, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_84(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleRecording4InitEv");
extern "C" __attribute__((weak)) void* stub_84(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(84, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_85(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CVehicleRecording8ShutDownEv");
extern "C" __attribute__((weak)) void* stub_85(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(85, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_86(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17InteriorManager_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_86(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(86, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_87(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17InteriorManager_c4InitEv");
extern "C" __attribute__((weak)) void* stub_87(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(87, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_88(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17InteriorManager_c6UpdateEv");
extern "C" __attribute__((weak)) void* stub_88(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(88, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_89(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CVisibilityPlugins10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_89(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(89, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_90(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CVisibilityPlugins8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_90(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(90, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_91(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN19CAnimBlendHierarchy10MoveMemoryEv");
extern "C" __attribute__((weak)) void* stub_91(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(91, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_92(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN19CGenericGameStorage11GenericLoadERb");
extern "C" __attribute__((weak)) void* stub_92(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(92, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_93(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN19CGenericGameStorage19RestoreForStartLoadEv");
extern "C" __attribute__((weak)) void* stub_93(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(93, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_94(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN19CGenericGameStorage28InitRadioStationPositionListEv");
extern "C" __attribute__((weak)) void* stub_94(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(94, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_95(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat");
extern "C" __attribute__((weak)) void* stub_95(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(95, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_96(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22TextureDatabaseRuntime6UnloadEv");
extern "C" __attribute__((weak)) void* stub_96(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(96, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_97(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CHID6UpdateEv");
extern "C" __attribute__((weak)) void* stub_97(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(97, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_98(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CHud10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_98(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(98, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_99(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CHud12ReInitialiseEv");
extern "C" __attribute__((weak)) void* stub_99(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(99, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_100(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CHud8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_100(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(100, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_101(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CPad10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_101(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(101, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_102(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CPad10UpdatePadsEv");
extern "C" __attribute__((weak)) void* stub_102(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(102, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_103(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CPad5ClearEbb");
extern "C" __attribute__((weak)) void* stub_103(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(103, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_104(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CPad6GetPadEi");
extern "C" __attribute__((weak)) void* stub_104(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(104, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_105(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4CPed10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_105(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(105, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_106(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4Fx_c4ExitEv");
extern "C" __attribute__((weak)) void* stub_106(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(106, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_107(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4Fx_c4InitEv");
extern "C" __attribute__((weak)) void* stub_107(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(107, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_108(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN4Fx_c5ResetEv");
extern "C" __attribute__((weak)) void* stub_108(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(108, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_109(void* a, void* b, float f) asm("_ZN4Fx_c6UpdateEP8RwCameraf");
extern "C" __attribute__((weak)) void* stub_109(void* a, void*, float f) { const int id = 109; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" __attribute__((weak)) void* stub_110(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CFont10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_110(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(110, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_111(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CFont12InitPerFrameEv");
extern "C" __attribute__((weak)) void* stub_111(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(111, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_112(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CFont8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_112(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(112, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_113(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CHeli11UpdateHelisEv");
extern "C" __attribute__((weak)) void* stub_113(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(113, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_114(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CHeli9InitHelisEv");
extern "C" __attribute__((weak)) void* stub_114(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(114, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_115(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CCheat11ResetCheatsEv");
extern "C" __attribute__((weak)) void* stub_115(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(115, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_116(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CCheat16ProcessAllCheatsEv");
extern "C" __attribute__((weak)) void* stub_116(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(116, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_117(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CCheat8DoCheatsEv");
extern "C" __attribute__((weak)) void* stub_117(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(117, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_118(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CClock10InitialiseEj");
extern "C" __attribute__((weak)) void* stub_118(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(118, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_119(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CClock6UpdateEv");
extern "C" __attribute__((weak)) void* stub_119(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(119, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_120(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CMaths15InitMathsTablesEv");
extern "C" __attribute__((weak)) void* stub_120(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(120, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_121(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CPlane29InitPlaneGenerationAndRemovalEv");
extern "C" __attribute__((weak)) void* stub_121(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(121, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_122(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRadar10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_122(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(122, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_123(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRadar12LoadTexturesEv");
extern "C" __attribute__((weak)) void* stub_123(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(123, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_124(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRadar19RemoveRadarSectionsEv");
extern "C" __attribute__((weak)) void* stub_124(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(124, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_125(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRadar8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_125(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(125, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_126(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CStats4InitEv");
extern "C" __attribute__((weak)) void* stub_126(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(126, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_127(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_127(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(127, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_128(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer22GetCurrentTimeInCyclesEv");
extern "C" __attribute__((weak)) void* stub_128(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(128, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_129(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer23GetCyclesPerMillisecondEv");
extern "C" __attribute__((weak)) void* stub_129(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(129, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_130(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer4StopEv");
extern "C" __attribute__((weak)) void* stub_130(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(130, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_131(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer6ResumeEv");
extern "C" __attribute__((weak)) void* stub_131(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(131, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_132(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer6UpdateEv");
extern "C" __attribute__((weak)) void* stub_132(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(132, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_133(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer7SuspendEv");
extern "C" __attribute__((weak)) void* stub_133(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(133, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_134(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTimer8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_134(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(134, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_135(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTrain10InitTrainsEv");
extern "C" __attribute__((weak)) void* stub_135(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(135, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_136(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTrain12UpdateTrainsEv");
extern "C" __attribute__((weak)) void* stub_136(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(136, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_137(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CTrain8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_137(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(137, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_138(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CWorld10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_138(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(138, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_139(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CWorld15ClearForRestartEv");
extern "C" __attribute__((weak)) void* stub_139(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(139, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_140(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CWorld6RemoveEP7CEntity");
extern "C" __attribute__((weak)) void* stub_140(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(140, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_141(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CWorld7ProcessEv");
extern "C" __attribute__((weak)) void* stub_141(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(141, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_142(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CWorld8ShutDownEv");
extern "C" __attribute__((weak)) void* stub_142(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(142, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_143(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCamera11SetRwCameraEP8RwCamera");
extern "C" __attribute__((weak)) void* stub_143(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(143, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_144(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCamera13SetFadeColourEhhh");
extern "C" __attribute__((weak)) void* stub_144(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(144, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_145(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCamera4InitEv");
extern "C" __attribute__((weak)) void* stub_145(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(145, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_146(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCamera7ProcessEv");
extern "C" __attribute__((weak)) void* stub_146(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(146, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_147(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CWanted15UpdateEachFrameEv");
extern "C" __attribute__((weak)) void* stub_147(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(147, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_148(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CWanted25InitialiseStaticVariablesEv");
extern "C" __attribute__((weak)) void* stub_148(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(148, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_149(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CWeapon13UpdateWeaponsEv");
extern "C" __attribute__((weak)) void* stub_149(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(149, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_150(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CWeapon15ShutdownWeaponsEv");
extern "C" __attribute__((weak)) void* stub_150(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(150, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_151(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CWeapon17InitialiseWeaponsEv");
extern "C" __attribute__((weak)) void* stub_151(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(151, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_152(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl17RemoveDistantCarsEv");
extern "C" __attribute__((weak)) void* stub_152(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(152, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_153(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl18GenerateRandomCarsEv");
extern "C" __attribute__((weak)) void* stub_153(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(153, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_154(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl23PruneVehiclesOfInterestEv");
extern "C" __attribute__((weak)) void* stub_154(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(154, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_155(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl27RemoveCarsIfThePoolGetsFullEv");
extern "C" __attribute__((weak)) void* stub_155(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(155, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_156(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl4InitEv");
extern "C" __attribute__((weak)) void* stub_156(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(156, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_157(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCarCtrl6ReInitEv");
extern "C" __attribute__((weak)) void* stub_157(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(157, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_158(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CFileMgr10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_158(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(158, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_159(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CGarages17Init_AfterRestartEv");
extern "C" __attribute__((weak)) void* stub_159(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(159, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_160(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CGarages4InitEv");
extern "C" __attribute__((weak)) void* stub_160(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(160, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_161(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CGarages6UpdateEv");
extern "C" __attribute__((weak)) void* stub_161(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(161, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_162(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CGarages8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_162(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(162, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_163(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CPickups4InitEv");
extern "C" __attribute__((weak)) void* stub_163(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(163, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_164(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CPickups6UpdateEv");
extern "C" __attribute__((weak)) void* stub_164(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(164, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_165(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CShadows22UpdatePermanentShadowsEv");
extern "C" __attribute__((weak)) void* stub_165(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(165, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_166(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CShadows4InitEv");
extern "C" __attribute__((weak)) void* stub_166(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(166, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_167(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CShadows8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_167(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(167, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_168(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CVehicle8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_168(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(168, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_169(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CColAccel10startCacheEv");
extern "C" __attribute__((weak)) void* stub_169(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(169, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_170(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CColAccel8endCacheEv");
extern "C" __attribute__((weak)) void* stub_170(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(170, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_171(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CGangWars17InitAtStartOfGameEv");
extern "C" __attribute__((weak)) void* stub_171(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(171, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_172(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CGangWars6UpdateEv");
extern "C" __attribute__((weak)) void* stub_172(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(172, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_173(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CMessages31ClearAllMessagesDisplayedByGameEh");
extern "C" __attribute__((weak)) void* stub_173(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(173, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_174(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CMessages4InitEv");
extern "C" __attribute__((weak)) void* stub_174(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(174, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_175(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind15PreparePathDataEv");
extern "C" __attribute__((weak)) void* stub_175(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(175, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_176(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind15UpdateStreamingEb");
extern "C" __attribute__((weak)) void* stub_176(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(176, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_177(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind23AllocatePathFindInfoMemEv");
extern "C" __attribute__((weak)) void* stub_177(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(177, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_178(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind4InitEv");
extern "C" __attribute__((weak)) void* stub_178(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(178, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_179(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind6ReInitEv");
extern "C" __attribute__((weak)) void* stub_179(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(179, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_180(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPathFind8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_180(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(180, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_181(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPlantMgr10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_181(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(181, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_182(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPlantMgr6UpdateERK7CVector");
extern "C" __attribute__((weak)) void* stub_182(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(182, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_183(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPlantMgr8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_183(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(183, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_184(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPopCycle10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_184(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(184, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_185(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPopCycle6UpdateEv");
extern "C" __attribute__((weak)) void* stub_185(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(185, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_186(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CRenderer4InitEv");
extern "C" __attribute__((weak)) void* stub_186(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(186, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_187(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CRenderer8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_187(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(187, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_188(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CShopping18ShutdownForRestartEv");
extern "C" __attribute__((weak)) void* stub_188(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(188, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_189(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CShopping4InitEv");
extern "C" __attribute__((weak)) void* stub_189(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(189, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_190(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CSprite2d12InitPerFrameEv");
extern "C" __attribute__((weak)) void* stub_190(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(190, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_191(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CSprite2d16SetRecipNearClipEv");
extern "C" __attribute__((weak)) void* stub_191(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(191, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_192(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTheZones16PostZoneCreationEv");
extern "C" __attribute__((weak)) void* stub_192(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(192, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_193(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTheZones18ResetZonesRevealedEv");
extern "C" __attribute__((weak)) void* stub_193(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(193, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_194(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTheZones4InitEv");
extern "C" __attribute__((weak)) void* stub_194(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(194, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_195(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTheZones6UpdateEv");
extern "C" __attribute__((weak)) void* stub_195(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(195, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_196(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
extern "C" __attribute__((weak)) void* stub_196(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(196, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_197(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore10InitialiseEv");
extern "C" __attribute__((weak)) void* stub_197(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(197, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_198(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
extern "C" __attribute__((weak)) void* stub_198(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(198, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_199(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore12GameShutdownEv");
extern "C" __attribute__((weak)) void* stub_199(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(199, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_200(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
extern "C" __attribute__((weak)) void* stub_200(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(200, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_201(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
extern "C" __attribute__((weak)) void* stub_201(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(201, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_202(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore6AddRefEi");
extern "C" __attribute__((weak)) void* stub_202(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(202, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_203(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore6CreateEi");
extern "C" __attribute__((weak)) void* stub_203(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(203, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_204(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore7LoadTxdEiPKc");
extern "C" __attribute__((weak)) void* stub_204(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(204, a, b, c, d); }
extern "C" __attribute__((weak)) void* stub_205(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CTxdStore8ShutdownEv");
extern "C" __attribute__((weak)) void* stub_205(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(205, a, b, c, d); }
extern "C" void* stub_206(void* a, void*, float f, float g) asm("_Z10CameraSizeP8RwCameraP6RwRectff");
extern "C" void* stub_206(void* a, void*, float f, float g) { const int id = 206; g_lastFloat[id] = f; g_lastFloat2[id] = g; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" void* stub_207(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z12CameraCreateiii");
extern "C" void* stub_207(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(207, a, b, c, d); }
extern "C" void* stub_208(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z12CdStreamIniti");
extern "C" void* stub_208(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(208, a, b, c, d); }
extern "C" void* stub_209(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z12LightsCreateP7RpWorld");
extern "C" void* stub_209(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(209, a, b, c, d); }
extern "C" void* stub_210(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z13CameraDestroyP8RwCamera");
extern "C" void* stub_210(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(210, a, b, c, d); }
extern "C" void* stub_211(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z13LightsDestroyP7RpWorld");
extern "C" void* stub_211(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(211, a, b, c, d); }
extern "C" void* stub_212(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z13LoadingScreenPKcS0_S0_");
extern "C" void* stub_212(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(212, a, b, c, d); }
extern "C" void* stub_213(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z13RpWorldCreateP6RwBBox");
extern "C" void* stub_213(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(213, a, b, c, d); }
extern "C" void* stub_214(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z14RpWorldDestroyP7RpWorld");
extern "C" void* stub_214(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(214, a, b, c, d); }
extern "C" void* stub_215(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z14RwMatrixCreatev");
extern "C" void* stub_215(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(215, a, b, c, d); }
extern "C" void* stub_216(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z15CreateDebugFontv");
extern "C" void* stub_216(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(216, a, b, c, d); }
extern "C" void* stub_217(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z15RwMatrixDestroyP11RwMatrixTag");
extern "C" void* stub_217(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(217, a, b, c, d); }
extern "C" void* stub_218(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z15ValidateVersionv");
extern "C" void* stub_218(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(218, a, b, c, d); }
extern "C" void* stub_219(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16CdStreamShutdownv");
extern "C" void* stub_219(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(219, a, b, c, d); }
extern "C" void* stub_220(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16DestroyDebugFontv");
extern "C" void* stub_220(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(220, a, b, c, d); }
extern "C" void* stub_221(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16InitModelIndicesv");
extern "C" void* stub_221(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(221, a, b, c, d); }
extern "C" void* stub_222(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16Pump_SwapBuffersv");
extern "C" void* stub_222(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(222, a, b, c, d); }
extern "C" void* stub_223(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16RpWorldAddCameraP7RpWorldP8RwCamera");
extern "C" void* stub_223(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(223, a, b, c, d); }
extern "C" void* stub_224(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16TestModelIndicesv");
extern "C" void* stub_224(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(224, a, b, c, d); }
extern "C" void* stub_225(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z16TidyUpModelInfo2P7CEntityb");
extern "C" void* stub_225(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(225, a, b, c, d); }
extern "C" void* stub_226(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z17UseHiDetailPlayerv");
extern "C" void* stub_226(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(226, a, b, c, d); }
extern "C" void* stub_227(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z19NeedsAmazonDownloadv");
extern "C" void* stub_227(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(227, a, b, c, d); }
extern "C" void* stub_228(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera");
extern "C" void* stub_228(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(228, a, b, c, d); }
extern "C" void* stub_229(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z20CdStreamRemoveImagesv");
extern "C" void* stub_229(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(229, a, b, c, d); }
extern "C" void* stub_230(void* a, void* b, void* c, void* d, void* e, void* f) asm("_Z23Menu_ApplyAudioSettingsv");
extern "C" void* stub_230(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(230, a, b, c, d); }
extern "C" void* stub_231(void* a, float f) asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf");
extern "C" void* stub_231(void* a, float f) { const int id = 231; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" void* stub_232(void* a, float f) asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
extern "C" void* stub_232(void* a, float f) { const int id = 232; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" void* stub_233(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCullZones4InitEv");
extern "C" void* stub_233(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(233, a, b, c, d); }
extern "C" void* stub_234(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CCullZones6UpdateEv");
extern "C" void* stub_234(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(234, a, b, c, d); }
extern "C" void* stub_235(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10COcclusion4InitEv");
extern "C" void* stub_235(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(235, a, b, c, d); }
extern "C" void* stub_236(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CPedGroups18CleanUpForShutDownEv");
extern "C" void* stub_236(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(236, a, b, c, d); }
extern "C" void* stub_237(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CPedGroups4InitEv");
extern "C" void* stub_237(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(237, a, b, c, d); }
extern "C" void* stub_238(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSetPieces4InitEv");
extern "C" void* stub_238(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(238, a, b, c, d); }
extern "C" void* stub_239(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSetPieces6UpdateEv");
extern "C" void* stub_239(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(239, a, b, c, d); }
extern "C" void* stub_240(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSkidmarks4InitEv");
extern "C" void* stub_240(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(240, a, b, c, d); }
extern "C" void* stub_241(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSkidmarks5ClearEv");
extern "C" void* stub_241(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(241, a, b, c, d); }
extern "C" void* stub_242(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSkidmarks6UpdateEv");
extern "C" void* stub_242(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(242, a, b, c, d); }
extern "C" void* stub_243(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSkidmarks8ShutdownEv");
extern "C" void* stub_243(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(243, a, b, c, d); }
extern "C" void* stub_244(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSpecialFX4InitEv");
extern "C" void* stub_244(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(244, a, b, c, d); }
extern "C" void* stub_245(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSpecialFX6UpdateEv");
extern "C" void* stub_245(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(245, a, b, c, d); }
extern "C" void* stub_246(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CSpecialFX8ShutdownEv");
extern "C" void* stub_246(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(246, a, b, c, d); }
extern "C" void* stub_247(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CTimeCycle10InitialiseEb");
extern "C" void* stub_247(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(247, a, b, c, d); }
extern "C" void* stub_248(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CTimeCycle14InitForRestartEv");
extern "C" void* stub_248(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(248, a, b, c, d); }
extern "C" void* stub_249(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CTimeCycle6UpdateEv");
extern "C" void* stub_249(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(249, a, b, c, d); }
extern "C" void* stub_250(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN10CTimeCycle8ShutdownEv");
extern "C" void* stub_250(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(250, a, b, c, d); }
extern "C" void* stub_251(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CAudioZones4InitEv");
extern "C" void* stub_251(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(251, a, b, c, d); }
extern "C" void* stub_252(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CAudioZones6UpdateEb7CVector");
extern "C" void* stub_252(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(252, a, b, c, d); }
extern "C" void* stub_253(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPlayerSkin10InitialiseEv");
extern "C" void* stub_253(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(253, a, b, c, d); }
extern "C" void* stub_254(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CPlayerSkin8ShutdownEv");
extern "C" void* stub_254(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(254, a, b, c, d); }
extern "C" void* stub_255(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CReferences4InitEv");
extern "C" void* stub_255(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(255, a, b, c, d); }
extern "C" void* stub_256(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CRoadBlocks18GenerateRoadBlocksEv");
extern "C" void* stub_256(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(256, a, b, c, d); }
extern "C" void* stub_257(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CRoadBlocks4InitEv");
extern "C" void* stub_257(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(257, a, b, c, d); }
extern "C" void* stub_258(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTagManager18ShutdownForRestartEv");
extern "C" void* stub_258(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(258, a, b, c, d); }
extern "C" void* stub_259(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN11CTagManager4InitEv");
extern "C" void* stub_259(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(259, a, b, c, d); }
extern "C" void* stub_260(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CLoadMonitor10BeginFrameEv");
extern "C" void* stub_260(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(260, a, b, c, d); }
extern "C" void* stub_261(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CLoadMonitor8EndFrameEv");
extern "C" void* stub_261(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(261, a, b, c, d); }
extern "C" void* stub_262(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CUserDisplay4InitEv");
extern "C" void* stub_262(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(262, a, b, c, d); }
extern "C" void* stub_263(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN12CUserDisplay7ProcessEv");
extern "C" void* stub_263(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(263, a, b, c, d); }
extern "C" void* stub_264(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CCreepingFire6UpdateEv");
extern "C" void* stub_264(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(264, a, b, c, d); }
extern "C" void* stub_265(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CLocalisation10InitialiseEv");
extern "C" void* stub_265(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(265, a, b, c, d); }
extern "C" void* stub_266(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CMovingThings4InitEv");
extern "C" void* stub_266(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(266, a, b, c, d); }
extern "C" void* stub_267(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CMovingThings6UpdateEv");
extern "C" void* stub_267(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(267, a, b, c, d); }
extern "C" void* stub_268(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CMovingThings8ShutdownEv");
extern "C" void* stub_268(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(268, a, b, c, d); }
extern "C" void* stub_269(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CQuadTreeNode8InitPoolEv");
extern "C" void* stub_269(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(269, a, b, c, d); }
extern "C" void* stub_270(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CWaterCannons4InitEv");
extern "C" void* stub_270(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(270, a, b, c, d); }
extern "C" void* stub_271(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN13CWaterCannons6UpdateEv");
extern "C" void* stub_271(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(271, a, b, c, d); }
extern "C" void* stub_272(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CCarFXRenderer10InitialiseEv");
extern "C" void* stub_272(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(272, a, b, c, d); }
extern "C" void* stub_273(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CCarFXRenderer8ShutdownEv");
extern "C" void* stub_273(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(273, a, b, c, d); }
extern "C" void* stub_274(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CConversations5ClearEv");
extern "C" void* stub_274(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(274, a, b, c, d); }
extern "C" void* stub_275(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CConversations6UpdateEv");
extern "C" void* stub_275(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(275, a, b, c, d); }
extern "C" void* stub_276(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CGrassRenderer10InitialiseEv");
extern "C" void* stub_276(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(276, a, b, c, d); }
extern "C" void* stub_277(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CGrassRenderer8ShutdownEv");
extern "C" void* stub_277(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(277, a, b, c, d); }
extern "C" void* stub_278(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CLoadingScreen15DisplayPCScreenEv");
extern "C" void* stub_278(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(278, a, b, c, d); }
extern "C" void* stub_279(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CLoadingScreen8ShutdownEb");
extern "C" void* stub_279(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(279, a, b, c, d); }
extern "C" void* stub_280(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CTaskSequences18CleanUpForShutdownEv");
extern "C" void* stub_280(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(280, a, b, c, d); }
extern "C" void* stub_281(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CWeaponEffects4InitEv");
extern "C" void* stub_281(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(281, a, b, c, d); }
extern "C" void* stub_282(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14CWeaponEffects8ShutdownEv");
extern "C" void* stub_282(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(282, a, b, c, d); }
extern "C" void* stub_283(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN14MobileSettings10InitializeEv");
extern "C" void* stub_283(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(283, a, b, c, d); }
extern "C" void* stub_284(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN15CWidgetListShop12LoadFromFileEv");
extern "C" void* stub_284(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(284, a, b, c, d); }
extern "C" void* stub_285(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16CTaskSimpleClimb8ShutdownEv");
extern "C" void* stub_285(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(285, a, b, c, d); }
extern "C" void* stub_286(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16IKChainManager_c4ExitEv");
extern "C" void* stub_286(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(286, a, b, c, d); }
extern "C" void* stub_287(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16IKChainManager_c4InitEv");
extern "C" void* stub_287(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(287, a, b, c, d); }
extern "C" void* stub_288(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16IKChainManager_c5ResetEv");
extern "C" void* stub_288(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(288, a, b, c, d); }
extern "C" void* stub_289(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN16cHandlingDataMgr16LoadHandlingDataEv");
extern "C" void* stub_289(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(289, a, b, c, d); }
extern "C" void* stub_290(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17BoneNodeManager_c4ExitEv");
extern "C" void* stub_290(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(290, a, b, c, d); }
extern "C" void* stub_291(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17BoneNodeManager_c4InitEv");
extern "C" void* stub_291(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(291, a, b, c, d); }
extern "C" void* stub_292(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17BoneNodeManager_c5ResetEv");
extern "C" void* stub_292(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(292, a, b, c, d); }
extern "C" void* stub_293(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CStuntJumpManager18ShutdownForRestartEv");
extern "C" void* stub_293(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(293, a, b, c, d); }
extern "C" void* stub_294(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CStuntJumpManager4InitEv");
extern "C" void* stub_294(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(294, a, b, c, d); }
extern "C" void* stub_295(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CStuntJumpManager6UpdateEv");
extern "C" void* stub_295(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(295, a, b, c, d); }
extern "C" void* stub_296(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CStuntJumpManager8ShutdownEv");
extern "C" void* stub_296(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(296, a, b, c, d); }
extern "C" void* stub_297(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CTheCarGenerators4InitEv");
extern "C" void* stub_297(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(297, a, b, c, d); }
extern "C" void* stub_298(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN17CTheCarGenerators7ProcessEv");
extern "C" void* stub_298(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(298, a, b, c, d); }
extern "C" void* stub_299(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CCustomCarPlateMgr10InitialiseEv");
extern "C" void* stub_299(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(299, a, b, c, d); }
extern "C" void* stub_300(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CCustomCarPlateMgr8ShutdownEv");
extern "C" void* stub_300(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(300, a, b, c, d); }
extern "C" void* stub_301(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CCustomRoadsignMgr10InitialiseEv");
extern "C" void* stub_301(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(301, a, b, c, d); }
extern "C" void* stub_302(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CCustomRoadsignMgr8ShutdownEv");
extern "C" void* stub_302(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(302, a, b, c, d); }
extern "C" void* stub_303(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CInterestingEvents21ScanForNearbyEntitiesEv");
extern "C" void* stub_303(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(303, a, b, c, d); }
extern "C" void* stub_304(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN18CPtrListDoubleLink5FlushEv");
extern "C" void* stub_304(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(304, a, b, c, d); }
extern "C" void* stub_305(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22CInformGroupEventQueue4InitEv");
extern "C" void* stub_305(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(305, a, b, c, d); }
extern "C" void* stub_306(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22CInformGroupEventQueue5FlushEv");
extern "C" void* stub_306(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(306, a, b, c, d); }
extern "C" void* stub_307(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22CRealTimeShadowManager4ExitEv");
extern "C" void* stub_307(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(307, a, b, c, d); }
extern "C" void* stub_308(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22CRealTimeShadowManager4InitEv");
extern "C" void* stub_308(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(308, a, b, c, d); }
extern "C" void* stub_309(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22WaterCreatureManager_c4ExitEv");
extern "C" void* stub_309(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(309, a, b, c, d); }
extern "C" void* stub_310(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN22WaterCreatureManager_c4InitEv");
extern "C" void* stub_310(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(310, a, b, c, d); }
extern "C" void* stub_311(void* a, float f) asm("_ZN22WaterCreatureManager_c6UpdateEf");
extern "C" void* stub_311(void* a, float f) { const int id = 311; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" void* stub_312(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN23CCustomBuildingRenderer10InitialiseEv");
extern "C" void* stub_312(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(312, a, b, c, d); }
extern "C" void* stub_313(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN23CCustomBuildingRenderer6UpdateEv");
extern "C" void* stub_313(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(313, a, b, c, d); }
extern "C" void* stub_314(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN23CCustomBuildingRenderer8ShutdownEv");
extern "C" void* stub_314(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(314, a, b, c, d); }
extern "C" void* stub_315(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN24CInformFriendsEventQueue4InitEv");
extern "C" void* stub_315(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(315, a, b, c, d); }
extern "C" void* stub_316(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN24CInformFriendsEventQueue5FlushEv");
extern "C" void* stub_316(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(316, a, b, c, d); }
extern "C" void* stub_317(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN25CPedToPlayerConversations5ClearEv");
extern "C" void* stub_317(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(317, a, b, c, d); }
extern "C" void* stub_318(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN25CPedToPlayerConversations6UpdateEv");
extern "C" void* stub_318(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(318, a, b, c, d); }
extern "C" void* stub_319(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv");
extern "C" void* stub_319(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(319, a, b, c, d); }
extern "C" void* stub_320(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN29CDecisionMakerTypesFileLoader7ReStartEv");
extern "C" void* stub_320(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(320, a, b, c, d); }
extern "C" void* stub_321(void* a, float f, void* b) asm("_ZN5CDraw6SetFOVEfb");
extern "C" void* stub_321(void* a, float f, void*) { const int id = 321; g_lastFloat[id] = f; return StubHit(id, a, nullptr, nullptr, nullptr); }
extern "C" void* stub_322(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CRGBAC1Ehhhh");
extern "C" void* stub_322(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(322, a, b, c, d); }
extern "C" void* stub_323(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CText4LoadEh");
extern "C" void* stub_323(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(323, a, b, c, d); }
extern "C" void* stub_324(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN5CText6UnloadEh");
extern "C" void* stub_324(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(324, a, b, c, d); }
extern "C" void* stub_325(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CBirds4InitEv");
extern "C" void* stub_325(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(325, a, b, c, d); }
extern "C" void* stub_326(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CBirds6UpdateEv");
extern "C" void* stub_326(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(326, a, b, c, d); }
extern "C" void* stub_327(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CBirds8ShutdownEv");
extern "C" void* stub_327(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(327, a, b, c, d); }
extern "C" void* stub_328(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CCover4InitEv");
extern "C" void* stub_328(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(328, a, b, c, d); }
extern "C" void* stub_329(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CCover6UpdateEv");
extern "C" void* stub_329(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(329, a, b, c, d); }
extern "C" void* stub_330(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CDebug19DebugInitTextBufferEv");
extern "C" void* stub_330(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(330, a, b, c, d); }
extern "C" void* stub_331(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CGangs10InitialiseEv");
extern "C" void* stub_331(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(331, a, b, c, d); }
extern "C" void* stub_332(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CGlass4InitEv");
extern "C" void* stub_332(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(332, a, b, c, d); }
extern "C" void* stub_333(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CGlass6UpdateEv");
extern "C" void* stub_333(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(333, a, b, c, d); }
extern "C" void* stub_334(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CMBlur15MotionBlurCloseEv");
extern "C" void* stub_334(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(334, a, b, c, d); }
extern "C" void* stub_335(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CPools10InitialiseEv");
extern "C" void* stub_335(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(335, a, b, c, d); }
extern "C" void* stub_336(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CPools8ShutDownEv");
extern "C" void* stub_336(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(336, a, b, c, d); }
extern "C" void* stub_337(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRopes4InitEv");
extern "C" void* stub_337(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(337, a, b, c, d); }
extern "C" void* stub_338(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRopes6UpdateEv");
extern "C" void* stub_338(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(338, a, b, c, d); }
extern "C" void* stub_339(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN6CRopes8ShutdownEv");
extern "C" void* stub_339(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(339, a, b, c, d); }
extern "C" void* stub_340(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CBridge4InitEv");
extern "C" void* stub_340(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(340, a, b, c, d); }
extern "C" void* stub_341(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CBridge6UpdateEv");
extern "C" void* stub_341(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(341, a, b, c, d); }
extern "C" void* stub_342(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CClouds4InitEv");
extern "C" void* stub_342(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(342, a, b, c, d); }
extern "C" void* stub_343(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CClouds6UpdateEv");
extern "C" void* stub_343(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(343, a, b, c, d); }
extern "C" void* stub_344(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CClouds8ShutdownEv");
extern "C" void* stub_344(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(344, a, b, c, d); }
extern "C" void* stub_345(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCranes10InitCranesEv");
extern "C" void* stub_345(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(345, a, b, c, d); }
extern "C" void* stub_346(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CCranes12UpdateCranesEv");
extern "C" void* stub_346(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(346, a, b, c, d); }
extern "C" void* stub_347(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CDarkel4InitEv");
extern "C" void* stub_347(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(347, a, b, c, d); }
extern "C" void* stub_348(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN7CDarkel6UpdateEv");
extern "C" void* stub_348(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(348, a, b, c, d); }
extern "C" void* stub_349(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CClothes4InitEv");
extern "C" void* stub_349(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(349, a, b, c, d); }
extern "C" void* stub_350(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCoronas12DoSunAndMoonEv");
extern "C" void* stub_350(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(350, a, b, c, d); }
extern "C" void* stub_351(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCoronas4InitEv");
extern "C" void* stub_351(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(351, a, b, c, d); }
extern "C" void* stub_352(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCoronas6UpdateEv");
extern "C" void* stub_352(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(352, a, b, c, d); }
extern "C" void* stub_353(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CCoronas8ShutdownEv");
extern "C" void* stub_353(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(353, a, b, c, d); }
extern "C" void* stub_354(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CGridRef4InitEv");
extern "C" void* stub_354(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(354, a, b, c, d); }
extern "C" void* stub_355(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CIniFile11LoadIniFileEv");
extern "C" void* stub_355(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(355, a, b, c, d); }
extern "C" void* stub_356(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CPedType8ShutdownEv");
extern "C" void* stub_356(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(356, a, b, c, d); }
extern "C" void* stub_357(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CRestart10InitialiseEv");
extern "C" void* stub_357(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(357, a, b, c, d); }
extern "C" void* stub_358(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CWeather4InitEv");
extern "C" void* stub_358(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(358, a, b, c, d); }
extern "C" void* stub_359(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN8CWeather6UpdateEv");
extern "C" void* stub_359(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(359, a, b, c, d); }
extern "C" void* stub_360(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPedStats12LoadPedStatsEv");
extern "C" void* stub_360(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(360, a, b, c, d); }
extern "C" void* stub_361(void* a, void* b, void* c, void* d, void* e, void* f) asm("_ZN9CPedStats8ShutdownEv");
extern "C" void* stub_361(void* a, void* b, void* c, void* d, void* e, void* f) { (void)e; (void)f; return StubHit(361, a, b, c, d); }
// ---- generated data stubs ----
extern "C" __attribute__((weak)) alignas(16) char stub_data_0[4096] asm("AudioEngine");
__attribute__((weak)) alignas(16) char stub_data_0[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_1[4096] asm("FrontEndMenuManager");
__attribute__((weak)) alignas(16) char stub_data_1[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_2[4096] asm("TheCamera");
__attribute__((weak)) alignas(16) char stub_data_2[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_3[4096] asm("ThePaths");
__attribute__((weak)) alignas(16) char stub_data_3[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_4[4096] asm("_ZN11CTheScripts14pActiveScriptsE");
__attribute__((weak)) alignas(16) char stub_data_4[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_5[104000] asm("_ZN12CAnimManager14ms_aAnimationsE");
__attribute__((weak)) alignas(16) char stub_data_5[104000];
extern "C" __attribute__((weak)) alignas(16) char stub_data_6[4096] asm("_ZN12CCutsceneMgr10ms_runningE");
__attribute__((weak)) alignas(16) char stub_data_6[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_7[4096] asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
__attribute__((weak)) alignas(16) char stub_data_7[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_8[4096] asm("_ZN13CPedAttractor8ms_tasksE");
__attribute__((weak)) alignas(16) char stub_data_8[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_9[4096] asm("_ZN16CTaskSimpleFight16m_sStrikeColDataE");
__attribute__((weak)) alignas(16) char stub_data_9[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_10[4096] asm("_ZN16CTaskSimpleFight17m_sStrikeColModelE");
__attribute__((weak)) alignas(16) char stub_data_10[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_11[4096] asm("_ZN19CGenericGameStorage10ms_bFailedE");
__attribute__((weak)) alignas(16) char stub_data_11[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_12[4096] asm("_ZN22TextureDatabaseRuntime6loadedE");
__attribute__((weak)) alignas(16) char stub_data_12[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_13[4096] asm("_ZN6CTimer11m_CodePauseE");
__attribute__((weak)) alignas(16) char stub_data_13[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_14[4096] asm("_ZN6CTimer11m_UserPauseE");
__attribute__((weak)) alignas(16) char stub_data_14[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_15[4096] asm("_ZN6CTimer12ms_fTimeStepE");
__attribute__((weak)) alignas(16) char stub_data_15[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_16[4096] asm("_ZN6CTimer21bSkipProcessThisFrameE");
__attribute__((weak)) alignas(16) char stub_data_16[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_17[4096] asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) alignas(16) char stub_data_17[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_18[4096] asm("_ZN6CWorld19bDoingCarCollisionsE");
__attribute__((weak)) alignas(16) char stub_data_18[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_19[1024] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) alignas(16) char stub_data_19[1024];
extern "C" __attribute__((weak)) alignas(16) char stub_data_20[4096] asm("_ZN8CCarCtrl20CarDensityMultiplierE");
__attribute__((weak)) alignas(16) char stub_data_20[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_21[4096] asm("_ZN8CVehicle24ms_forceVehicleLightsOffE");
__attribute__((weak)) alignas(16) char stub_data_21[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_22[128] asm("_ZN9CTheZones12ZonesVisitedE");
__attribute__((weak)) alignas(16) char stub_data_22[128];
extern "C" __attribute__((weak)) alignas(16) char stub_data_23[4096] asm("gFireManager");
__attribute__((weak)) alignas(16) char stub_data_23[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_24[4096] asm("gMobileMenu");
__attribute__((weak)) alignas(16) char stub_data_24[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_25[4096] asm("g_breakMan");
__attribute__((weak)) alignas(16) char stub_data_25[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_26[4096] asm("g_fx");
__attribute__((weak)) alignas(16) char stub_data_26[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_27[4096] asm("g_interiorMan");
__attribute__((weak)) alignas(16) char stub_data_27[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_28[4096] asm("g_procObjMan");
__attribute__((weak)) alignas(16) char stub_data_28[4096];
extern "C" __attribute__((weak)) alignas(16) char stub_data_29[4096] asm("g_surfaceInfos");
__attribute__((weak)) alignas(16) char stub_data_29[4096];
extern "C" alignas(16) char stub_data_30[4096] asm("RsGlobal");
alignas(16) char stub_data_30[4096];
extern "C" alignas(16) char stub_data_31[4096] asm("Scene");
alignas(16) char stub_data_31[4096];
extern "C" alignas(16) char stub_data_32[4096] asm("TheText");
alignas(16) char stub_data_32[4096];
extern "C" alignas(16) char stub_data_33[4096] asm("_ZN13CEventScanner22m_sDeadPedWalkingTimerE");
alignas(16) char stub_data_33[4096];
extern "C" alignas(16) char stub_data_34[4096] asm("_ZN14CLoadingScreen9m_bActiveE");
alignas(16) char stub_data_34[4096];
extern "C" alignas(16) char stub_data_35[4096] asm("_ZN14CWindModifiers6NumberE");
alignas(16) char stub_data_35[4096];
extern "C" alignas(16) char stub_data_36[512] asm("_ZN14MobileSettings8settingsE");
alignas(16) char stub_data_36[512];
extern "C" alignas(16) char stub_data_37[4096] asm("_ZN5CDraw15ms_fLODDistanceE");
alignas(16) char stub_data_37[4096];
extern "C" alignas(16) char stub_data_38[4096] asm("_ZN6CCover26m_ListOfProcessedBuildingsE");
alignas(16) char stub_data_38[4096];
extern "C" alignas(16) char stub_data_39[4096] asm("_ZN6CPools13ms_pDummyPoolE");
alignas(16) char stub_data_39[4096];
extern "C" alignas(16) char stub_data_40[4096] asm("_ZN6CPools16ms_pBuildingPoolE");
alignas(16) char stub_data_40[4096];
extern "C" alignas(16) char stub_data_41[4096] asm("_ZN8CCredits13bCreditsGoingE");
alignas(16) char stub_data_41[4096];
extern "C" alignas(16) char stub_data_42[4096] asm("_ZN9CPedStats13ms_apPedStatsE");
alignas(16) char stub_data_42[4096];
extern "C" alignas(16) char stub_data_43[4096] asm("bLoadingScene");
alignas(16) char stub_data_43[4096];
extern "C" alignas(16) char stub_data_44[4096] asm("g_InterestingEvents");
alignas(16) char stub_data_44[4096];
extern "C" alignas(16) char stub_data_45[4096] asm("g_LoadMonitor");
alignas(16) char stub_data_45[4096];
extern "C" alignas(16) char stub_data_46[4096] asm("g_boneNodeMan");
alignas(16) char stub_data_46[4096];
extern "C" alignas(16) char stub_data_47[4096] asm("g_ikChainMan");
alignas(16) char stub_data_47[4096];
extern "C" alignas(16) char stub_data_48[4096] asm("g_realTimeShadowMan");
alignas(16) char stub_data_48[4096];
extern "C" alignas(16) char stub_data_49[4096] asm("g_waterCreatureMan");
alignas(16) char stub_data_49[4096];
extern "C" alignas(16) char stub_data_50[4096] asm("gameTxdSlot");
alignas(16) char stub_data_50[4096];
extern "C" alignas(16) char stub_data_51[4096] asm("gbLARiots");
alignas(16) char stub_data_51[4096];
extern "C" alignas(16) char stub_data_52[4096] asm("gbLARiots_NoPoliceCars");
alignas(16) char stub_data_52[4096];
extern "C" alignas(16) char stub_data_53[4096] asm("mod_HandlingManager");
alignas(16) char stub_data_53[4096];
extern "C" alignas(16) char stub_data_54[4096] asm("skipFirstMissionSave");
alignas(16) char stub_data_54[4096];
static const char* const* StubNames() { return kStubNames; }

static int IdOf(const char* demangled) {
    for (int i = 0; i < kStubCount; ++i)
        if (std::strcmp(kStubNames[i], demangled) == 0)
            return i;
    std::printf("FAIL unknown stub %s\n", demangled);
    ++failures;
    return 0;
}
static int CountCalls(const char* demangled) {
    int id = IdOf(demangled), n = 0;
    for (int i = 0; i < g_logCount; ++i)
        if (g_log[i] == id)
            ++n;
    return n;
}
// Log index of the n-th (0-based) call, or -1.
static int CallIndex(const char* demangled, int n = 0) {
    int id = IdOf(demangled);
    for (int i = 0; i < g_logCount; ++i)
        if (g_log[i] == id && n-- == 0)
            return i;
    return -1;
}
static void SetRet(const char* demangled, void* v) {
    g_stubRet[IdOf(demangled)] = v;
}
static void SetRetInt(const char* demangled, intptr_t v) {
    SetRet(demangled, reinterpret_cast<void*>(v));
}
static void* LastArg(const char* demangled, int n) {
    return g_lastArgs[IdOf(demangled)][n];
}
static const char* LastStr(const char* demangled, int n) {
    return static_cast<const char*>(LastArg(demangled, n));
}
static bool StrEq(const char* a, const char* b) {
    return a != nullptr && std::strcmp(a, b) == 0;
}

// ---- external data (stub storage above) ------------------------------
extern char t_TheCamera[] asm("TheCamera");
extern char t_Scene[] asm("Scene");
extern char t_Players[] asm("_ZN6CWorld7PlayersE");
extern char t_gMobileMenu[] asm("gMobileMenu");
extern char t_RsGlobal[] asm("RsGlobal");
extern char t_FrontEndMenuManager[] asm("FrontEndMenuManager");
extern char t_modHandlingManager[] asm("mod_HandlingManager");
extern char t_texDbLoaded[] asm("_ZN22TextureDatabaseRuntime6loadedE");
extern int32 t_settings[] asm("_ZN14MobileSettings8settingsE");
extern uint8 t_ZonesVisited[] asm("_ZN9CTheZones12ZonesVisitedE");
extern char t_msAAnimations[] asm("_ZN12CAnimManager14ms_aAnimationsE");
extern char t_strikeColData[] asm("_ZN16CTaskSimpleFight16m_sStrikeColDataE");
extern char t_strikeColModel[] asm("_ZN16CTaskSimpleFight17m_sStrikeColModelE");
extern char t_pedAttractorTasks[] asm("_ZN13CPedAttractor8ms_tasksE");
extern char t_gInterestingEvents[] asm("g_InterestingEvents");
extern int32 t_gameTxdSlot asm("gameTxdSlot");
extern int32 t_skipFirstMissionSave asm("skipFirstMissionSave");
extern uint8 t_gbLARiots asm("gbLARiots");
extern uint8 t_gbLARiotsNoPolice asm("gbLARiots_NoPoliceCars");
extern uint8 t_bLoadingScene asm("bLoadingScene");
extern uint8 t_loadingActive asm("_ZN14CLoadingScreen9m_bActiveE");
extern uint8 t_msBFailed asm("_ZN19CGenericGameStorage10ms_bFailedE");
extern uint8 t_bCreditsGoing asm("_ZN8CCredits13bCreditsGoingE");
extern uint8 t_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern uint8 t_bDoingCarCollisions asm("_ZN6CWorld19bDoingCarCollisionsE");
extern uint8 t_CodePause asm("_ZN6CTimer11m_CodePauseE");
extern uint8 t_UserPause asm("_ZN6CTimer11m_UserPauseE");
extern uint8 t_bSkipProcess asm("_ZN6CTimer21bSkipProcessThisFrameE");
extern uint8 t_cutsceneProcessing asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern uint8 t_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
extern uint8 t_forceLightsOff asm("_ZN8CVehicle24ms_forceVehicleLightsOffE");
extern float t_msFTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern float t_msFLODDistance asm("_ZN5CDraw15ms_fLODDistanceE");
extern float t_CarDensity asm("_ZN8CCarCtrl20CarDensityMultiplierE");
extern int32 t_windNumber asm("_ZN14CWindModifiers6NumberE");
extern int32 t_deadPedTimer asm("_ZN13CEventScanner22m_sDeadPedWalkingTimerE");
extern void* t_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
extern void* t_buildingPool asm("_ZN6CPools16ms_pBuildingPoolE");
extern void* t_dummyPool asm("_ZN6CPools13ms_pDummyPoolE");
extern void* t_msApPedStats asm("_ZN9CPedStats13ms_apPedStatsE");

static void ResetState() {
    g_logCount = 0;
    g_cycleCount = 0;
    g_cycleIdx = 0;
    g_cyclesPerMs = 1;
    g_genericLoadOut = false;
    g_reenterDrastic = false;
    for (int i = 0; i < kMaxStubs; ++i) {
        g_stubRet[i] = reinterpret_cast<void*>(static_cast<intptr_t>(1));
        g_lastFloat[i] = 0.0f;
        g_lastFloat2[i] = 0.0f;
        for (int j = 0; j < 4; ++j)
            g_lastArgs[i][j] = nullptr;
    }
    std::memset(t_TheCamera, 0, 0x1000);
    std::memset(t_Scene, 0, 64);
    std::memset(t_Players, 0, 0x400);
    std::memset(t_gMobileMenu, 0, 0x100);
    std::memset(t_RsGlobal, 0, 64);
    std::memset(t_texDbLoaded, 0, 64);
    std::memset(t_settings, 0, 512);
    std::memset(t_ZonesVisited, 0xAA, 128);
    std::memset(t_strikeColData, 0, 64);
    std::memset(t_strikeColModel, 0, 64);
    std::memset(t_pedAttractorTasks, 0, 64);
    std::memset(t_gInterestingEvents, 0, 0x200);
    std::memset(t_modHandlingManager, 0, 64);
    t_gameTxdSlot = 0;
    t_skipFirstMissionSave = 0;
    t_gbLARiots = 1;
    t_gbLARiotsNoPolice = 1;
    t_bLoadingScene = 0;
    t_loadingActive = 0;
    t_msBFailed = 0;
    t_bCreditsGoing = 1;
    t_PlayerInFocus = 1;
    t_bDoingCarCollisions = 1;
    t_CodePause = 0;
    t_UserPause = 0;
    t_bSkipProcess = 0;
    t_cutsceneProcessing = 0;
    t_cutsceneRunning = 0;
    t_forceLightsOff = 1;
    t_msFTimeStep = 50.0f;
    t_msFLODDistance = 0.0f;
    t_CarDensity = 0.0f;
    t_windNumber = 7;
    t_deadPedTimer = 9;
    t_pActiveScripts = nullptr;
    t_buildingPool = nullptr;
    t_dummyPool = nullptr;
    t_msApPedStats = nullptr;
    CGame::bMissionPackGame = 1;
    CGame::currLevel = LEVEL_LASVEGAS;
    CGame::currArea = AREA_MALL;
    std::memset(CGame::aDatFile, 0, sizeof(CGame::aDatFile));
    CGame::m_pWorkingMatrix1 = nullptr;
    CGame::m_pWorkingMatrix2 = nullptr;
}

static void TestCanSeeAndBareRet() {
    ResetState();
    CGame::currArea = AREA_MAIN_MAP;
    CHECK(CGame::CanSeeOutSideFromCurrArea());
    CHECK(CGame::CanSeeWaterFromCurrArea());
    CGame::currArea = AREA_STRIP_CLUB;
    CHECK(!CGame::CanSeeOutSideFromCurrArea());
    CHECK(CGame::CanSeeWaterFromCurrArea());
    CGame::currArea = AREA_HOTEL;
    CHECK(!CGame::CanSeeOutSideFromCurrArea());
    CHECK(!CGame::CanSeeWaterFromCurrArea());
    CGame::ReloadIPLs();
    CGame::GenerateTempPedAtStartOfNetworkGame();
    CHECK(g_logCount == 0);
}

static void TestInitialiseOnceBeforeRW() {
    ResetState();
    CHECK(CGame::InitialiseOnceBeforeRW());
    CHECK(CallIndex("CMemoryMgr::Init()") == 0);
    CHECK(CallIndex("MobileSettings::Initialize()") == 1);
    CHECK(CallIndex("CLocalisation::Initialise()") == 2);
    CHECK(CallIndex("CFileMgr::Initialise()") == 3);
    CHECK(CallIndex("CdStreamInit(int)") == 4);
    CHECK(reinterpret_cast<intptr_t>(LastArg("CdStreamInit(int)", 0)) == 5);
    CHECK(CallIndex("CPad::Initialise()") == 5);
    CHECK(g_logCount == 6);
}

static void TestShutdownRenderWare() {
    ResetState();
    static char world[16], camera[16], db0[16], db1[16], db2[16];
    static void* databases[3] = {db0, db1, db2};
    At<void*>(t_Scene, 0) = world;
    At<void*>(t_Scene, 8) = camera;
    CGame::m_pWorkingMatrix1 = reinterpret_cast<RwMatrixTag*>(db0);
    CGame::m_pWorkingMatrix2 = reinterpret_cast<RwMatrixTag*>(db1);
    At<int32>(t_texDbLoaded, 4) = 3;
    At<void**>(t_texDbLoaded, 8) = databases;
    // Record unload order through last-args history: use log ids
    // plus a small side channel in the stub return is not enough,
    // so check final state and call count/order of neighbours.
    CGame::ShutdownRenderWare();
    CHECK(CountCalls("RwMatrixDestroy(RwMatrixTag*)") == 2);
    CHECK(CountCalls("TextureDatabaseRuntime::Unload()") == 3);
    CHECK(At<int32>(t_texDbLoaded, 4) == 0);
    CHECK(At<void*>(t_Scene, 0) == nullptr);
    CHECK(At<void*>(t_Scene, 8) == nullptr);
    CHECK(CallIndex("CLoadingScreen::Shutdown(bool)") <
          CallIndex("CHud::Shutdown()"));
    CHECK(CallIndex("LightsDestroy(RpWorld*)") <
          CallIndex("CVisibilityPlugins::Shutdown()"));
    CHECK(CallIndex("CVisibilityPlugins::Shutdown()") <
          CallIndex("RpWorldRemoveCamera(RpWorld*, RwCamera*)"));
    CHECK(CallIndex("RpWorldRemoveCamera(RpWorld*, RwCamera*)") <
          CallIndex("RpWorldDestroy(RpWorld*)"));
    CHECK(CallIndex("RpWorldDestroy(RpWorld*)") <
          CallIndex("CameraDestroy(RwCamera*)"));
    CHECK(CallIndex("CameraDestroy(RwCamera*)") <
          CallIndex("TextureDatabaseRuntime::Unload()"));
    CHECK(g_log[g_logCount - 1] == IdOf("CPostEffects::Close()"));
    CHECK(LastArg("LightsDestroy(RpWorld*)", 0) == world);
    CHECK(LastArg("CameraDestroy(RwCamera*)", 0) == camera);
    CHECK(LastArg("CPlayerInfo::DeletePlayerSkin()", 0) ==
          t_Players + 0x1D8);
}

static void TestFinalShutdown() {
    ResetState();
    CGame::FinalShutdown();
    CHECK(CallIndex("CPathFind::Shutdown()") == 0);
    CHECK(CallIndex("CTempColModels::Shutdown()") == 1);
    CHECK(CallIndex("CTxdStore::Shutdown()") == 2);
    CHECK(CallIndex("CPedStats::Shutdown()") == 3);
    CHECK(CallIndex("CText::Unload(unsigned char)") == 4);
    CHECK(CallIndex("CdStreamShutdown()") == 5);
}

static int g_pedDeleted = 0;
static void FakePedDeletingDtor(void*) { ++g_pedDeleted; }

static void TestShutdown() {
    ResetState();
    static void* vtable[2] = {nullptr,
                               reinterpret_cast<void*>(&FakePedDeletingDtor)};
    static char ped[64];
    At<void**>(ped, 0) = vtable;
    At<void*>(t_Players, 0) = ped;
    At<void*>(t_strikeColData, 8) = ped;
    At<void*>(t_strikeColModel, 0x30) = ped;
    At<int32>(t_pedAttractorTasks, 4) = 5;
    t_gameTxdSlot = 11;
    SetRetInt("CTxdStore::FindTxdSlot(char const*)", 13);
    g_pedDeleted = 0;
    CHECK(CGame::Shutdown());
    CHECK(g_pedDeleted == 1);
    CHECK(At<void*>(t_Players, 0) == nullptr);
    CHECK(CountCalls("CWorld::Remove(CEntity*)") == 1);
    CHECK(CountCalls("CPlayerInfo::Clear()") == 2);
    CHECK(CountCalls("CCarFXRenderer::Shutdown()") == 2);  // quirk
    CHECK(At<void*>(t_strikeColData, 8) == nullptr);
    CHECK(At<void*>(t_strikeColModel, 0x30) == nullptr);
    CHECK(At<int32>(t_pedAttractorTasks, 4) == 0);
    CHECK(CountCalls("CTxdStore::RemoveTxdSlot(int)") == 2);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CTxdStore::RemoveTxdSlot(int)", 0)) == 13);
    CHECK(StrEq(LastStr("CTxdStore::FindTxdSlot(char const*)", 0),
                "particle"));
    CHECK(g_log[g_logCount - 1] == IdOf("CdStreamRemoveImages()"));
}

static void TestReInit() {
    ResetState();
    At<uint8>(t_gMobileMenu, 0x6D) = 0;
    CGame::ReInitGameObjectVariables();
    CHECK(CountCalls("CCamera::Init()") == 2);  // quirk
    CHECK(CountCalls("CTheScripts::StartTestScript()") == 1);
    CHECK(CountCalls("CTrain::InitTrains()") == 1);
    CHECK_F(g_lastFloat[IdOf("CDraw::SetFOV(float, bool)")], 120.0f);
    CHECK_F(t_msFLODDistance, 500.0f);
    CHECK(CGame::currArea == AREA_MAIN_MAP);
    CHECK(t_PlayerInFocus == 0);
    CHECK(t_gbLARiots == 0 && t_gbLARiotsNoPolice == 0);
    CHECK(t_bDoingCarCollisions == 0);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CClock::Initialise(unsigned int)", 0)) == 1000);
    CHECK(CountCalls("CPad::GetPad(int)") == 2);
    CHECK(CountCalls("CPad::Clear(bool, bool)") == 2);

    ResetState();
    At<uint8>(t_gMobileMenu, 0x6D) = 1;  // load in progress: skip
    CGame::ReInitGameObjectVariables();
    CHECK(CountCalls("CTheScripts::StartTestScript()") == 0);
    CHECK(CountCalls("CTrain::InitTrains()") == 0);
    CHECK(CountCalls("CCranes::InitCranes()") == 0);
}

// Fake pool: header + objects + flags.
struct FakePool {
    void* objects;
    int8* flags;
    int32 count;
    int32 pad;
    char objectStorage[24 * 0x60];
    int8 flagStorage[24];
    void Setup(int32 n) {
        objects = objectStorage;
        flags = flagStorage;
        count = n;
        std::memset(objectStorage, 0, sizeof(objectStorage));
        std::memset(flagStorage, 0, sizeof(flagStorage));
    }
    char* Entity(int32 i) { return objectStorage + i * 0x60; }
};

static void TestTidyUpMemoryAndRestart() {
    ResetState();
    static FakePool building, dummy;
    building.Setup(4);
    dummy.Setup(2);
    static char marker;
    At<void*>(building.Entity(0), 0x20) = &marker;
    At<void*>(building.Entity(1), 0x20) = &marker;
    building.flags[1] = -1;  // free: skipped
    // Entity(2) has null +0x20: skipped.
    At<void*>(building.Entity(3), 0x20) = &marker;
    At<void*>(dummy.Entity(0), 0x20) = &marker;
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    CGame::TidyUpMemory(true, true);  // args ignored
    CHECK(CountCalls("CTimer::Suspend()") == 1);
    CHECK(CountCalls("CTimer::Resume()") == 1);
    CHECK(CountCalls("TidyUpModelInfo2(CEntity*, bool)") == 3);
    // Reverse order within the building pool, then dummy: last
    // call is the dummy entity.
    CHECK(LastArg("TidyUpModelInfo2(CEntity*, bool)", 0) ==
          dummy.Entity(0));

    ResetState();
    building.Setup(0);
    dummy.Setup(0);
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    CGame::ShutDownForRestart();
    for (int i = 0; i < 100; ++i)
        CHECK(t_ZonesVisited[i] == 0);
    CHECK(t_ZonesVisited[100] == 0xAA);  // only 100 bytes
    CHECK(t_forceLightsOff == 0);
    CHECK(CountCalls("CPlayerInfo::Clear()") == 2);
    CHECK(CallIndex("CWorld::ClearForRestart()") <
          CallIndex("CGameLogic::ClearSkip(bool)"));
    CHECK(CallIndex("CTimer::Suspend()") > 0);  // via TidyUpMemory
}

static void TestInitialiseWhenRestarting() {
    // No load in progress.
    ResetState();
    At<uint8>(t_gMobileMenu, 0x6D) = 0;
    CGame::InitialiseWhenRestarting();
    CHECK(t_deadPedTimer == 0);
    CHECK(CountCalls("CGenericGameStorage::GenericLoad(bool&)") == 0);
    CHECK(CountCalls("CRGBA::CRGBA(unsigned char, unsigned char, "
                     "unsigned char, unsigned char)") == 1);
    CHECK(CountCalls("CAudioEngine::Restart()") == 1);
    CHECK(g_log[g_logCount - 1] == IdOf("Menu_ApplyAudioSettings()"));

    // Load in progress, loading screen active, load succeeds.
    ResetState();
    At<uint8>(t_gMobileMenu, 0x6D) = 1;
    t_loadingActive = 1;
    SetRetInt("CGenericGameStorage::GenericLoad(bool&)", 1);
    CGame::InitialiseWhenRestarting();
    CHECK(CountCalls("CLoadingScreen::DisplayPCScreen()") == 2);
    CHECK(CountCalls("Pump_SwapBuffers()") == 0);
    CHECK(CountCalls("CGenericGameStorage::RestoreForStartLoad()") == 1);
    CHECK(CountCalls("CStreaming::RemoveBigBuildings()") == 1);
    CHECK(At<uint8>(t_gMobileMenu, 0x6D) == 0);
    CHECK(CountCalls("CTrain::InitTrains()") == 1);
    CHECK(CountCalls("CMenuManager::MessageScreen(char*, bool, bool)") ==
          0);

    // Load fails (file missing): 50x FES_LOC, restart path,
    // ms_bFailed -> MobileMenu::LoadFailed.
    ResetState();
    static FakePool building, dummy;
    building.Setup(0);
    dummy.Setup(0);
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    At<uint8>(t_gMobileMenu, 0x6D) = 1;
    t_bLoadingScene = 1;  // loading screen inactive -> swap buffers
    SetRetInt("CGenericGameStorage::GenericLoad(bool&)", 0);
    g_genericLoadOut = true;
    t_msBFailed = 1;
    CGame::InitialiseWhenRestarting();
    CHECK(CountCalls("Pump_SwapBuffers()") == 2);
    CHECK(CountCalls("CMenuManager::MessageScreen(char*, bool, bool)") ==
          50);
    CHECK(StrEq(LastStr("CMenuManager::MessageScreen(char*, bool, bool)",
                        1),
                "FES_LOC"));
    CHECK(CountCalls("CCamera::SetFadeColour(unsigned char, unsigned "
                     "char, unsigned char)") == 1);
    CHECK(CGame::currLevel == LEVEL_GENERIC);
    CHECK(CGame::bMissionPackGame == 0);
    CHECK(t_msBFailed == 0);
    CHECK(CountCalls("MobileMenu::LoadFailed()") == 1);
}

static void SetCycles(std::initializer_list<uint32> seq) {
    g_cycleCount = 0;
    g_cycleIdx = 0;
    for (uint32 v : seq)
        g_cycleSeq[g_cycleCount++] = v;
}

static void TestProcess() {
    // Paused: head + tail only. eOldMode starts at -1.
    ResetState();
    t_CodePause = 1;
    SetCycles({0, 0});
    CGame::Process();
    CHECK(CountCalls("CStreaming::Update()") == 1);
    CHECK(CountCalls("MobileMenu::Update()") == 0);
    CHECK(CountCalls("CWorld::Process()") == 0);
    CHECK(t_windNumber == 0);
    CHECK(CountCalls("CCamera::Process()") == 1);  // paused tail
    CHECK(CountCalls("CHeli::UpdateHelis()") == 1);
    CHECK(g_log[g_logCount - 1] ==
          IdOf("CWaterLevel::PreRenderWater()"));

    // Unpaused, fast streaming (2ms), settings[4]>=2: population
    // update twice with true; density mode 0 with eOldMode -1
    // forces 1.0.
    ResetState();
    t_settings[4] = 2;
    t_settings[44] = 0;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 0);
    SetCycles({0, 2, 10, 12});
    CGame::Process();
    CHECK(CountCalls("CPopulation::Update(bool)") == 2);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CPopulation::Update(bool)", 0)) == 1);
    CHECK(CountCalls("CCarCtrl::GenerateRandomCars()") == 1);
    CHECK_F(t_CarDensity, 1.0f);
    CHECK(CountCalls("MobileMenu::Update()") == 1);
    CHECK(CountCalls("CWorld::Process()") == 1);
    CHECK_F(g_lastFloat[IdOf("Fx_c::Update(RwCamera*, float)")], 1.0f);
    CHECK_F(g_lastFloat[IdOf("BreakManager_c::Update(float)")], 50.0f);

    // Slow streaming (100ms): population update once with false,
    // no random cars. Density mode 1 -> 0.5.
    ResetState();
    t_settings[44] = 1;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 0);
    SetCycles({0, 100});
    CGame::Process();
    CHECK(CountCalls("CPopulation::Update(bool)") == 1);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CPopulation::Update(bool)", 0)) == 0);
    CHECK(CountCalls("CCarCtrl::GenerateRandomCars()") == 0);
    CHECK_F(t_CarDensity, 0.5f);

    // cprace active -> 0.75, and the flag survives another
    // mission; leaving missions clears it.
    static char script[64];
    std::memset(script, 0, sizeof(script));
    t_pActiveScripts = script;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 1);
    std::strcpy(script + 0x10, "cprace");
    ResetState();
    t_pActiveScripts = script;
    t_settings[44] = 1;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 1);
    SetCycles({0, 100});
    CGame::Process();
    CHECK_F(t_CarDensity, 0.75f);

    std::strcpy(script + 0x10, "other");
    ResetState();
    t_pActiveScripts = script;
    t_settings[44] = 1;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 1);
    SetCycles({0, 100});
    CGame::Process();
    CHECK_F(t_CarDensity, 0.75f);  // quirk: not cleared

    ResetState();
    t_settings[44] = 1;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 0);
    SetCycles({0, 100});
    CGame::Process();
    CHECK_F(t_CarDensity, 0.5f);  // cleared

    // heist4 -> 1.0 even in density mode 1.
    std::strcpy(script + 0x10, "heist4");
    ResetState();
    t_pActiveScripts = script;
    t_settings[44] = 1;
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 1);
    SetCycles({0, 100});
    CGame::Process();
    CHECK_F(t_CarDensity, 1.0f);
    // Leave the mission so later tests see cleared flags.
    ResetState();
    SetRetInt("CTheScripts::IsPlayerOnAMission()", 0);
    SetCycles({0, 100});
    CGame::Process();
}

static void TestProcessTidyUpMemory() {
    ResetState();
    static FakePool building, dummy;
    static char marker;
    building.Setup(5);
    dummy.Setup(3);
    At<void*>(building.Entity(1), 0x20) = &marker;
    At<void*>(building.Entity(3), 0x20) = &marker;
    At<void*>(dummy.Entity(2), 0x20) = &marker;
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    CGame::ProcessTidyUpMemory();
    // Small pools wrap: each round finds a live entity again, so
    // both pools hit the 10-call cap (TERAMATI semantics).
    CHECK(CountCalls("TidyUpModelInfo2(CEntity*, bool)") == 20);
    CHECK(CountCalls("CAnimBlendHierarchy::MoveMemory()") == 1);
    CHECK(LastArg("CAnimBlendHierarchy::MoveMemory()", 0) ==
          t_msAAnimations);
    CHECK(g_log[g_logCount - 1] ==
          IdOf("CAnimBlendHierarchy::MoveMemory()"));

    // Second call: animIndex advanced by one stride.
    ResetState();
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    CGame::ProcessTidyUpMemory();
    CHECK(LastArg("CAnimBlendHierarchy::MoveMemory()", 0) ==
          t_msAAnimations + 0x28);

    // Cap: 20 live building entities -> only 10 calls.
    ResetState();
    building.Setup(20);
    for (int i = 0; i < 20; ++i)
        At<void*>(building.Entity(i), 0x20) = &marker;
    dummy.Setup(0);
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    CGame::ProcessTidyUpMemory();
    CHECK(CountCalls("TidyUpModelInfo2(CEntity*, bool)") == 10);
}

static void TestDrasticTidyUpMemory() {
    ResetState();
    static FakePool building, dummy;
    building.Setup(0);
    dummy.Setup(0);
    t_buildingPool = &building;
    t_dummyPool = &dummy;
    g_reenterDrastic = true;  // inner call must do nothing
    CGame::DrasticTidyUpMemory(true);  // arg ignored
    // Suspend/Resume twice: Drastic itself + TidyUpMemory inside.
    CHECK(CountCalls("CTimer::Suspend()") == 2);
    CHECK(CountCalls("CStreaming::LoadAllRequestedModels(bool)") == 1);
    CHECK(reinterpret_cast<intptr_t>(LastArg(
              "CStreaming::LoadAllRequestedModels(bool)", 0)) == 0);
    CHECK(CountCalls("CTimer::Resume()") == 2);
    // Guard cleared afterwards: a fresh call works again.
    CGame::DrasticTidyUpMemory(false);
    CHECK(CountCalls("CTimer::Suspend()") == 4);
}

static void TestInitialiseRenderWare() {
    ResetState();
    static char camera[16], world[16], matrix[16];
    At<int32>(t_RsGlobal, 8) = 1920;
    At<int32>(t_RsGlobal, 0xC) = 1080;
    SetRet("CameraCreate(int, int, int)", camera);
    SetRet("RpWorldCreate(RwBBox*)", world);
    SetRet("RwMatrixCreate()", matrix);
    SetRetInt("UseHiDetailPlayer()", 1);
    CHECK(CGame::InitialiseRenderWare());
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CameraCreate(int, int, int)", 0)) == 1920);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CameraCreate(int, int, int)", 1)) == 1080);
    CHECK(reinterpret_cast<intptr_t>(
              LastArg("CameraCreate(int, int, int)", 2)) == 1);
    CHECK(At<void*>(t_Scene, 8) == camera);
    CHECK(At<void*>(t_Scene, 0) == world);
    CHECK(CGame::m_pWorkingMatrix1 ==
          reinterpret_cast<RwMatrixTag*>(matrix));
    CHECK(CGame::m_pWorkingMatrix2 ==
          reinterpret_cast<RwMatrixTag*>(matrix));
    CHECK(CountCalls("TextureDatabaseRuntime::Load(char const*, bool, "
                     "TextureDatabaseFormat)") == 7);
    CHECK(StrEq(LastStr("TextureDatabaseRuntime::Load(char const*, "
                        "bool, TextureDatabaseFormat)",
                        0),
                "menu"));
    CHECK_F(g_lastFloat[IdOf("RwCameraSetFarClipPlane(RwCamera*, "
                              "float)")],
            2000.0f);
    CHECK_F(g_lastFloat[IdOf("RwCameraSetNearClipPlane(RwCamera*, "
                              "float)")],
            0.9f);
    CHECK_F(g_lastFloat[IdOf("CameraSize(RwCamera*, RwRect*, float, "
                              "float)")],
            0.7f);
    CHECK_F(g_bbox[0], 10000.0f);
    CHECK_F(g_bbox[3], -10000.0f);
    CHECK_F(g_bbox[5], -10000.0f);

    // Camera creation fails.
    ResetState();
    SetRet("CameraCreate(int, int, int)", nullptr);
    CHECK(!CGame::InitialiseRenderWare());
    CHECK(CountCalls("CCamera::Init()") == 0);

    // World creation fails: camera destroyed and cleared.
    ResetState();
    SetRet("CameraCreate(int, int, int)", camera);
    SetRet("RpWorldCreate(RwBBox*)", nullptr);
    CHECK(!CGame::InitialiseRenderWare());
    CHECK(CountCalls("CameraDestroy(RwCamera*)") == 1);
    CHECK(At<void*>(t_Scene, 8) == nullptr);
}

static void TestEssentialsAndCoreData() {
    ResetState();
    CHECK(CGame::InitialiseEssentialsAfterRW());
    CHECK(CountCalls("CWidgetListShop::LoadFromFile()") == 1);

    ResetState();
    SetRetInt("CCarFXRenderer::Initialise()", 0);
    CHECK(!CGame::InitialiseEssentialsAfterRW());
    CHECK(CountCalls("CGrassRenderer::Initialise()") == 0);

    ResetState();
    SetRetInt("CGrassRenderer::Initialise()", 0);
    CHECK(!CGame::InitialiseEssentialsAfterRW());
    CHECK(CountCalls("CCustomBuildingRenderer::Initialise()") == 0);

    ResetState();
    SetRetInt("CCustomBuildingRenderer::Initialise()", 0);
    CHECK(!CGame::InitialiseEssentialsAfterRW());
    CHECK(CountCalls("CTimer::Initialise()") == 0);

    // CoreData success path returns !IKChainManager_c::Init.
    ResetState();
    SetRetInt("NeedsAmazonDownload()", 0);
    SetRetInt("IKChainManager_c::Init()", 1);
    CHECK(!CGame::InitialiseCoreDataAfterRW());  // quirk: inverted
    CHECK_F(At<float>(t_modHandlingManager, 0x00), 0.1f);
    CHECK_F(At<float>(t_modHandlingManager, 0x04), 0.9f);
    CHECK_F(At<float>(t_modHandlingManager, 0x08), 1.0f);
    CHECK_F(At<float>(t_modHandlingManager, 0x0C), 0.8f);
    CHECK_F(At<float>(t_modHandlingManager, 0x10), 0.98f);
    CHECK(t_msApPedStats != nullptr);
    char* stats = static_cast<char*>(t_msApPedStats);
    for (int i : {0, 41}) {
        char* entry = stats + i * 0x34;
        CHECK(At<int32>(entry, 0) == 0);
        CHECK(std::strcmp(entry + 4, "PLAYER") == 0);
        CHECK_F(At<float>(entry, 0x1C), 20.0f);
        CHECK_F(At<float>(entry, 0x20), 15.0f);
        CHECK(std::memcmp(entry + 0x24, "2222", 4) == 0);
        CHECK_F(At<float>(entry, 0x28), 1.0f);
        CHECK_F(At<float>(entry, 0x2C), 1.0f);
        CHECK(At<uint16>(entry, 0x30) == 0);
        CHECK(At<uint8>(entry, 0x32) == 0);
    }

    ResetState();
    SetRetInt("NeedsAmazonDownload()", 1);  // audio skipped
    SetRetInt("IKChainManager_c::Init()", 0);
    CHECK(CGame::InitialiseCoreDataAfterRW());
    CHECK(CountCalls("CAudioEngine::Initialise()") == 0);

    ResetState();
    SetRetInt("NeedsAmazonDownload()", 0);
    SetRetInt("CAudioEngine::Initialise()", 0);
    CHECK(!CGame::InitialiseCoreDataAfterRW());
    CHECK(CountCalls("BreakManager_c::Init()") == 0);

    ResetState();
    SetRetInt("NeedsAmazonDownload()", 1);
    SetRetInt("BreakManager_c::Init()", 0);
    CHECK(!CGame::InitialiseCoreDataAfterRW());
    CHECK(CountCalls("BoneNodeManager_c::Init()") == 0);
}

static void TestInit123AndInitialise() {
    ResetState();
    SetRetInt("CTxdStore::AddTxdSlot(char const*, char const*, bool)", 7);
    CHECK(CGame::Init1("DATA\\GTA.DAT"));
    CHECK(std::strcmp(CGame::aDatFile, "DATA\\GTA.DAT") == 0);
    CHECK(CGame::currLevel == LEVEL_GENERIC);
    CHECK(CGame::currArea == AREA_MAIN_MAP);
    CHECK(t_gameTxdSlot == 7);
    CHECK(StrEq(LastStr("CTxdStore::LoadTxd(int, char const*)", 1),
                "MODELS\\PARTICLE.TXD"));
    CHECK(CountCalls("CAnimManager::Initialise()") == 1);
    CHECK(CountCalls("Fx_c::Init()") == 1);

    ResetState();
    SetRetInt("CPlantMgr::Initialise()", 0);
    CHECK(!CGame::Init1("x"));
    CHECK(CountCalls("CReferences::Init()") == 0);

    ResetState();
    SetRetInt("CCustomRoadsignMgr::Initialise()", 0);
    CHECK(!CGame::Init1("x"));
    CHECK(CountCalls("CReferences::Init()") == 0);

    ResetState();
    CHECK(CGame::Init2("ignored"));
    CHECK(t_bCreditsGoing == 0);
    CHECK(t_PlayerInFocus == 0);
    CHECK_F(t_msFLODDistance, 500.0f);
    CHECK(CountCalls("LoadingScreen(char const*, char const*, char "
                     "const*)") >= 10);

    ResetState();
    SetRetInt("CCustomCarPlateMgr::Initialise()", 0);
    CHECK(!CGame::Init2("ignored"));
    CHECK(CountCalls("CStreaming::LoadInitialVehicles()") == 0);

    ResetState();
    CHECK(CGame::Init3("ignored"));
    CHECK(CountCalls("CPad::Clear(bool, bool)") == 2);
    CHECK(g_log[g_logCount - 1] ==
          IdOf("CRealTimeShadowManager::Init()"));

    // Full Initialise runs Init1/2/3 for real against the stubs.
    ResetState();
    SetRetInt("CTxdStore::AddTxdSlot(char const*, char const*, bool)", 3);
    CHECK(CGame::Initialise("DATA\\GTA.DAT"));
    CHECK(CountCalls("CColAccel::startCache()") == 1);
    CHECK(CountCalls("CFileLoader::LoadLevel(char const*)") == 2);
    CHECK(StrEq(LastStr("CFileLoader::LoadLevel(char const*)", 0),
                "DATA\\GTA.DAT"));
    CHECK(t_skipFirstMissionSave == 0);
    CHECK(CountCalls("CTheScripts::StartTestScript()") == 1);
    CHECK(CountCalls("CCamera::Process()") == 1);
}

int main() {
    TestCanSeeAndBareRet();
    TestInitialiseOnceBeforeRW();
    TestShutdownRenderWare();
    TestFinalShutdown();
    TestShutdown();
    TestReInit();
    TestTidyUpMemoryAndRestart();
    TestInitialiseWhenRestarting();
    TestProcess();
    TestProcessTidyUpMemory();
    TestDrasticTidyUpMemory();
    TestInitialiseRenderWare();
    TestEssentialsAndCoreData();
    TestInit123AndInitialise();
    if (failures == 0)
        std::printf("test_game: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
