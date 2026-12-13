// Host tests for CCutsceneMgr (Animation/CutsceneMgr.cpp +
// CutsceneMgr_overlay.cpp). Standalone main; build with
// CutsceneMgr.cpp only -- every external dependency is stubbed
// below with its original mangled name, and the stubs the tests
// drive are controllable. Pure logic (GetNextLine, audio track
// table, name lists, timer/peffect/text state machine, skip
// button, bounding sphere) is checked against the disassembly
// behaviour; streaming/camera/audio paths are only stubbed.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Animation/CutsceneMgr.h"
#include "../source/game/Core/KeyGen.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- Controllable stub state ---
static uint8 playerBuf[0x800] = {};
static uint8 padBuf[0x200] = {};
static bool keyboardPressed = false;
static bool touchReleased = false;
static int fxPlayCount = 0, fxStopCount = 0;
static int messageCount = 0;
static uint32 cameraFinishTime = 60000;
static float cameraSplinePos = 0.5f;
static CAnimBlendStaticAssociation* stubStaticAssoc = nullptr;
static CAnimBlendAssociation* stubAssoc = nullptr;
static float assocCurrentTime = -1.0f;

// --- Globals with original mangled names ---
extern "C" {
uint8 AudioEngine[64] asm("AudioEngine");
uint8 TheCamera[0x2000] asm("TheCamera");
uint8 TheText[64] asm("TheText");
char gString[256] asm("gString");
uint8 g_fx[64] asm("g_fx");
uint8 g_fxMan[64] asm("g_fxMan");
void* RwEngineInstance asm("RwEngineInstance");
int32 ClumpOffset asm("ClumpOffset");
uint8 CStreaming_ms_aInfoForModel[400 * 0x14]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
bool CStreaming_ms_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
int32 CTimeCycle_m_ExtraColour asm("_ZN10CTimeCycle13m_ExtraColourE");
int32 CTimeCycle_m_bExtraColourOn
    asm("_ZN10CTimeCycle16m_bExtraColourOnE");
float CPopulation_PedDensityMultiplier
    asm("_ZN11CPopulation20PedDensityMultiplierE");
float CCarCtrl_CarDensityMultiplier
    asm("_ZN8CCarCtrl20CarDensityMultiplierE");
uint8 CWorld_Players[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
uint8 CWorld_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
bool CWorld_bProcessCutsceneOnly asm("_ZN6CWorld20bProcessCutsceneOnlyE");
void* CTheScripts_pActiveScripts asm("_ZN11CTheScripts14pActiveScriptsE");
uint8 CTheScripts_ScriptResourceManager[64]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
uint8 CTempColModels_ms_colModelCutObj[20 * 0x38]
    asm("_ZN14CTempColModels17ms_colModelCutObjE");
uint8 CHud_m_BigMessage[0x200] asm("_ZN4CHud12m_BigMessageE");
void* CTouchInterface_m_pWidgets[64]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
uint8 CPad_NewMouseControllerState[16]
    asm("_ZN4CPad23NewMouseControllerStateE");
uint8 CPad_OldMouseControllerState[16]
    asm("_ZN4CPad23OldMouseControllerStateE");

void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPed(int32) { return playerBuf; }
void* CPad_GetPad(int32) asm("_ZN4CPad6GetPadEi");
void* CPad_GetPad(int32) { return padBuf; }
bool LIB_KeyboardPressed(int32) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
bool LIB_KeyboardPressed(int32) { return keyboardPressed; }
int32 RsKeyToOSWKey(int32) asm("_Z13RsKeyToOSWKey10RsKeyCodes");
int32 RsKeyToOSWKey(int32) { return 100; } // skip second key check
bool CTouchInterface_IsReleased(int32, void*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
bool CTouchInterface_IsReleased(int32, void*, int32) {
    return touchReleased;
}
void FxSystem_c_Play(void*) asm("_ZN10FxSystem_c4PlayEv");
void FxSystem_c_Play(void*) { ++fxPlayCount; }
void FxSystem_c_Stop(void*) asm("_ZN10FxSystem_c4StopEv");
void FxSystem_c_Stop(void*) { ++fxStopCount; }
uint16* CText_Get(void*, const char*) asm("_ZN5CText3GetEPKc");
uint16* CText_Get(void*, const char*) {
    static uint16 text[4] = {};
    return text;
}
void CMessages_AddMessageJumpQ(const char*, uint16*, uint32, uint16,
                               bool)
    asm("_ZN9CMessages15AddMessageJumpQEPKcPtjtb");
void CMessages_AddMessageJumpQ(const char*, uint16*, uint32, uint16,
                               bool) {
    ++messageCount;
}
uint32 CCamera_GetCutSceneFinishTime(void*)
    asm("_ZN7CCamera21GetCutSceneFinishTimeEv");
uint32 CCamera_GetCutSceneFinishTime(void*) {
    return cameraFinishTime;
}
void CCamera_FinishCutscene(void*) asm("_ZN7CCamera14FinishCutsceneEv");
void CCamera_FinishCutscene(void*) {}
float CCamera_GetPositionAlongSpline(void*)
    asm("_ZN7CCamera22GetPositionAlongSplineEv");
float CCamera_GetPositionAlongSpline(void*) { return cameraSplinePos; }
void CPlayerInfo_MakePlayerSafe(void*, bool, float)
    asm("_ZN11CPlayerInfo14MakePlayerSafeEbf");
void CPlayerInfo_MakePlayerSafe(void*, bool, float) {}
void CDirectory_ctor(void*, int32) asm("_ZN10CDirectoryC1Ei");
void CDirectory_ctor(void*, int32) {}
void CDirectory_dtor(void*) asm("_ZN10CDirectoryD1Ev");
void CDirectory_dtor(void*) {}
void* CModelInfo_GetModelInfo(const char*, int32*)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* CModelInfo_GetModelInfo(const char*, int32* index) {
    *index = 42;
    return reinterpret_cast<void*>(1);
}
void CWorld_FindObjectsOfTypeInRange(uint32, const CVector&, float,
                                     bool, int16*, int16, CEntity**,
                                     bool, bool, bool, bool, bool)
    asm("_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb");
static CEntity* foundEntities[2] = {};
void CWorld_FindObjectsOfTypeInRange(uint32, const CVector&, float,
                                     bool, int16* numFound, int16,
                                     CEntity** entities, bool, bool,
                                     bool, bool, bool) {
    *numFound = 2;
    entities[0] = foundEntities[0];
    entities[1] = foundEntities[1];
}
void CEntity_RegisterReference(CEntity*, CEntity**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CEntity_RegisterReference(CEntity*, CEntity**) {}
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
static RpAtomic* stubAtomic = nullptr;
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data) {
    if (stubAtomic)
        callback(stubAtomic, data);
    return clump;
}
float RwV3dLength(const RwV3d* v) asm("_Z11RwV3dLengthPK5RwV3d");
float RwV3dLength(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32,
                            const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32,
                            const RwMatrixTag* matrix) {
    out->x = in->x + matrix->pos.x;
    out->y = in->y + matrix->pos.y;
    out->z = in->z + matrix->pos.z;
    return out;
}
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic)
    asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic) {
    return atomic;
}
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(RpClump*)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump");
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(RpClump*) {
    return stubAssoc;
}
} // extern "C"

AnimBlendFrameData* RpAnimBlendClumpFindFrame(RpClump*, const char*) {
    static uint8 frameData[0x20] = {};
    return reinterpret_cast<AnimBlendFrameData*>(frameData);
}
CVector FindPlayerCoords(int32) asm("_Z15FindPlayerCoorsi");
CVector FindPlayerCoords(int32) { return CVector(1, 2, 3); }

// Reused-class stubs (methods CutsceneMgr calls).
CAnimBlendAssocGroup::CAnimBlendAssocGroup()
    : m_pAnimBlock(nullptr), m_aAssociationArray(nullptr),
      m_numAssociations(0), m_idOffset(0), m_grpId(-1), pad0(0) {}
CAnimBlendAssocGroup::~CAnimBlendAssocGroup() {}
CAnimBlendStaticAssociation*
CAnimBlendAssocGroup::GetAnimation(const char*) {
    return stubStaticAssoc;
}
CAnimBlendAssociation*
CAnimBlendAssocGroup::CopyAnimation(const char*) {
    return stubAssoc;
}
void CAnimBlendAssocGroup::CreateAssociations(const char*, const char*,
                                              const char*, int32) {}
void CAnimBlendAssocGroup::DestroyAssociations() {}
void CAnimBlendAssociation::SetCurrentTime(float time) {
    assocCurrentTime = time;
}
void CAnimManager::LoadAnimFile(RwStream*, bool, const char (*)[32]) {}
void CAnimManager::RemoveLastAnimFile() {}
uint32 CKeyGen::GetUppercaseKey(const char*) { return 0; }
RwStream* RwStreamOpen(RwStreamType, RwStreamAccessType, const void*) {
    return reinterpret_cast<RwStream*>(1);
}
bool RwStreamClose(RwStream*, void*) { return true; }
uint32 RwStreamRead(RwStream*, void*, uint32) { return 0; }
float CTimer::ms_fTimeStepNonClipped = 0.0f;
void CTimer::Suspend() {}
void CTimer::Resume() {}
void CTimer::Update() {}
extern "C" void stub2() asm("RpSkinGeometryGetSkin"); extern "C" void stub2() {}
extern "C" void stub7() asm("_Z10TestMatrixP11RwMatrixTag"); extern "C" void stub7() {}
extern "C" void stub11() asm("_Z12RwStreamSkipP8RwStreamj"); extern "C" void stub11() {}
extern "C" void stub14() asm("_Z13RwFrameGetLTMP7RwFrame"); extern "C" void stub14() {}
extern "C" void stub16() asm("_Z14GetFirstAtomicP7RpClump"); extern "C" void stub16() {}
extern "C" void stub18() asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi"); extern "C" void stub18() {}
extern "C" void stub23() asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump"); extern "C" void stub23() {}
extern "C" void stub24() asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy"); extern "C" void stub24() {}
extern "C" void stub27() asm("_Z9OS_TimeMSv"); extern "C" void stub27() {}
extern "C" void stub28() asm("_ZN10CDirectory11ReadDirFileEPKc"); extern "C" void stub28() {}
extern "C" void stub29() asm("_ZN10CDirectory8FindItemEPKcRjS2_"); extern "C" void stub29() {}
extern "C" void stub34() asm("_ZN10CPlayerPed17ResetSprintEnergyEv"); extern "C" void stub34() {}
extern "C" void stub35() asm("_ZN10CStreaming11RemoveModelEi"); extern "C" void stub35() {}
extern "C" void stub36() asm("_ZN10CStreaming12MakeSpaceForEi"); extern "C" void stub36() {}
extern "C" void stub37() asm("_ZN10CStreaming12RequestModelEii"); extern "C" void stub37() {}
extern "C" void stub38() asm("_ZN10CStreaming15LoadInitialPedsEv"); extern "C" void stub38() {}
extern "C" void stub39() asm("_ZN10CStreaming16ForceLayerToReadEi"); extern "C" void stub39() {}
extern "C" void stub40() asm("_ZN10CStreaming16StreamZoneModelsERK7CVector"); extern "C" void stub40() {}
extern "C" void stub42() asm("_ZN10CStreaming18LoadInitialWeaponsEv"); extern "C" void stub42() {}
extern "C" void stub43() asm("_ZN10CStreaming19RemoveLoadedVehicleEv"); extern "C" void stub43() {}
extern "C" void stub44() asm("_ZN10CStreaming19RequestSpecialModelEiPKci"); extern "C" void stub44() {}
extern "C" void stub45() asm("_ZN10CStreaming19SetModelIsDeletableEi"); extern "C" void stub45() {}
extern "C" void stub47() asm("_ZN10CStreaming22LoadAllRequestedModelsEb"); extern "C" void stub47() {}
extern "C" void stub48() asm("_ZN10CStreaming22SetModelTxdIsDeletableEi"); extern "C" void stub48() {}
extern "C" void stub49() asm("_ZN10CStreaming24IHaveUsedStreamingMemoryEv"); extern "C" void stub49() {}
extern "C" void stub50() asm("_ZN10CStreaming24RemoveCurrentZonesModelsEv"); extern "C" void stub50() {}
extern "C" void stub51() asm("_ZN10CStreaming25ImGonnaUseStreamingMemoryEv"); extern "C" void stub51() {}
extern "C" void stub52() asm("_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb"); extern "C" void stub52() {}
extern "C" void stub53() asm("_ZN10CStreaming28SetMissionDoesntRequireModelEi"); extern "C" void stub53() {}
extern "C" void stub54() asm("_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv"); extern "C" void stub54() {}
extern "C" void stub55() asm("_ZN10CStreaming9LoadSceneERK7CVector"); extern "C" void stub55() {}
extern "C" void stub57() asm("_ZN10CTimeCycle15StopExtraColourEb"); extern "C" void stub57() {}
extern "C" void stub58() asm("_ZN10CTimeCycle16StartExtraColourEib"); extern "C" void stub58() {}
extern "C" void stub66() asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"); extern "C" void stub66() {}
extern "C" void stub67() asm("_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h"); extern "C" void stub67() {}
extern "C" void stub68() asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c"); extern "C" void stub68() {}
extern "C" void stub71() asm("_ZN12CAudioEngine17StopCutsceneTrackEh"); extern "C" void stub71() {}
extern "C" void stub72() asm("_ZN12CAudioEngine20EnableEffectsLoadingEv"); extern "C" void stub72() {}
extern "C" void stub73() asm("_ZN12CAudioEngine20PreloadCutsceneTrackEsh"); extern "C" void stub73() {}
extern "C" void stub74() asm("_ZN12CAudioEngine21DisableEffectsLoadingEv"); extern "C" void stub74() {}
extern "C" void stub75() asm("_ZN12CAudioEngine26PlayPreloadedCutsceneTrackEv"); extern "C" void stub75() {}
extern "C" void stub76() asm("_ZN14CBaseModelInfo11SetColModelEP9CColModelb"); extern "C" void stub76() {}
extern "C" void stub78() asm("_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc"); extern "C" void stub78() {}
extern "C" void stub79() asm("_ZN15CCutsceneObjectC1Ev"); extern "C" void stub79() {}
extern "C" void stub89() asm("_ZN22CScriptResourceManager24HasResourceBeenRequestedEij"); extern "C" void stub89() {}
extern "C" void stub90() asm("_ZN23CAEPedSpeechAudioEntity18EnableAllPedSpeechEv"); extern "C" void stub90() {}
extern "C" void stub91() asm("_ZN23CAEPedSpeechAudioEntity19DisableAllPedSpeechEv"); extern "C" void stub91() {}
extern "C" void stub92() asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed"); extern "C" void stub92() {}
extern "C" void stub93() asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib"); extern "C" void stub93() {}
extern "C" void stub94() asm("_ZN23CTaskSimpleCarSetPedOutD1Ev"); extern "C" void stub94() {}
extern "C" void stub96() asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj"); extern "C" void stub96() {}
extern "C" void stub99() asm("_ZN4CPad5ClearEbb"); extern "C" void stub99() {}
extern "C" void stub101() asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb"); extern "C" void stub101() {}
extern "C" void stub102() asm("_ZN4CPed12ClearWeaponsEv"); extern "C" void stub102() {}
extern "C" void stub103() asm("_ZN4CPed17RemoveWeaponAnimsEif"); extern "C" void stub103() {}
extern "C" void stub104() asm("_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_"); extern "C" void stub104() {}
extern "C" void stub105() asm("_ZN5CGame19DrasticTidyUpMemoryEb"); extern "C" void stub105() {}
extern "C" void stub107() asm("_ZN6CRadar19RemoveRadarSectionsEv"); extern "C" void stub107() {}
extern "C" void stub115() asm("_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh"); extern "C" void stub115() {}
extern "C" void stub116() asm("_ZN6CWorld3AddEP7CEntity"); extern "C" void stub116() {}
extern "C" void stub117() asm("_ZN6CWorld6RemoveEP7CEntity"); extern "C" void stub117() {}
extern "C" void stub120() asm("_ZN7CCamera15LoadPathSplinesEy"); extern "C" void stub120() {}
extern "C" void stub121() asm("_ZN7CCamera15SetWideScreenOnEv"); extern "C" void stub121() {}
extern "C" void stub122() asm("_ZN7CCamera16SetWideScreenOffEv"); extern "C" void stub122() {}
extern "C" void stub123() asm("_ZN7CCamera17SetNearClipScriptEf"); extern "C" void stub123() {}
extern "C" void stub124() asm("_ZN7CCamera18RestoreWithJumpCutEv"); extern "C" void stub124() {}
extern "C" void stub125() asm("_ZN7CCamera19GetScreenFadeStatusEv"); extern "C" void stub125() {}
extern "C" void stub126() asm("_ZN7CCamera20SetCamCutSceneOffSetERK7CVector"); extern "C" void stub126() {}
extern "C" void stub128() asm("_ZN7CCamera21TakeControlWithSplineEs"); extern "C" void stub128() {}
extern "C" void stub130() asm("_ZN7CCamera27DeleteCutSceneCamDataMemoryEv"); extern "C" void stub130() {}
extern "C" void stub131() asm("_ZN7CCamera4FadeEfs"); extern "C" void stub131() {}
extern "C" void stub132() asm("_ZN7CEntity13UpdateRpHAnimEv"); extern "C" void stub132() {}
extern "C" void stub134() asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); extern "C" void stub134() {}
extern "C" void stub136() asm("_ZN7CObjectnwEm"); extern "C" void stub136() {}
extern "C" void stub137() asm("_ZN7CWanted13ClearQdCrimesEv"); extern "C" void stub137() {}
extern "C" void stub139() asm("_ZN8CClothes21RebuildCutscenePlayerEP10CPlayerPedi"); extern "C" void stub139() {}
extern "C" void stub140() asm("_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed"); extern "C" void stub140() {}
extern "C" void stub141() asm("_ZN8CFileMgr4SeekEyii"); extern "C" void stub141() {}
extern "C" void stub142() asm("_ZN8CFileMgr8OpenFileEPKcS1_"); extern "C" void stub142() {}
extern "C" void stub143() asm("_ZN8CRubbish13SetVisibilityEb"); extern "C" void stub143() {}
extern "C" void stub144() asm("_ZN9CColStore18RemoveAllCollisionEv"); extern "C" void stub144() {}
extern "C" void stub145() asm("_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector"); extern "C" void stub145() {}
extern "C" void stub146() asm("_ZN9CIplStore21ClearIplsNeededAtPosnEv"); extern "C" void stub146() {}
extern "C" void stub147() asm("_ZN9CMessages13ClearMessagesEh"); extern "C" void stub147() {}
extern "C" void stub149() asm("_ZN9CMessages20ClearThisBigPrintNowEj"); extern "C" void stub149() {}
extern "C" void stub150() asm("_ZN9CPlantMgr28PreUpdateOnceForNewCameraPosERK7CVector"); extern "C" void stub150() {}

static void Uppercase(char* s) {
    for (; *s; ++s)
        if (*s >= 'a' && *s <= 'z')
            *s = static_cast<char>(*s - 0x20);
}

int main() {
    // GetNextLine: skips CR/LF, stops at terminator, null at end.
    {
        char dst[64];
        const char* src = "\r\nfirst\nsecond\rthird";
        const char* p = GetNextLine(src, dst, sizeof(dst));
        CHECK(std::strcmp(dst, "first") == 0 && *p == '\n');
        p = GetNextLine(p, dst, sizeof(dst));
        CHECK(std::strcmp(dst, "second") == 0 && *p == '\r');
        p = GetNextLine(p, dst, sizeof(dst));
        CHECK(std::strcmp(dst, "third") == 0 && *p == '\0');
        CHECK(GetNextLine(p, dst, sizeof(dst)) == nullptr);
        CHECK(GetNextLine("", dst, 0) == nullptr);
    }
    // Audio track table: exact, case-insensitive, absent, quirks
    // (duplicate DATE ids, out-of-order TRUTH/WOOZIE ids).
    CHECK(FindCutsceneAudioTrackId("BCESAR2") == 626);
    CHECK(FindCutsceneAudioTrackId("bcesar2") == 626);
    CHECK(FindCutsceneAudioTrackId("DATE6b") == 669);
    CHECK(FindCutsceneAudioTrackId("TRUTH_1") == 758);
    CHECK(FindCutsceneAudioTrackId("WOOZIE2") == 760);
    CHECK(FindCutsceneAudioTrackId("finale") == 0xFFFF);
    CHECK(FindCutsceneAudioTrackId("") == 0xFFFF);

    // Initialise/Shutdown + uncompressed list terminator quirk.
    CCutsceneMgr::ms_running = true;
    CCutsceneMgr::Initialise();
    CHECK(!CCutsceneMgr::ms_running &&
          CCutsceneMgr::ms_cutsceneLoadStatus == 0 &&
          CCutsceneMgr::ms_pCutsceneDir != nullptr);
    CCutsceneMgr::Shutdown();
    CCutsceneMgr::ms_numUncompressedCutsceneAnims = 0;
    CCutsceneMgr::LoadAnimationUncompressed("anim1");
    CCutsceneMgr::LoadAnimationUncompressed("anim2");
    CHECK(CCutsceneMgr::ms_numUncompressedCutsceneAnims == 2);
    CHECK(std::strcmp(CCutsceneMgr::ms_aUncompressedCutsceneAnims[0],
                      "anim1") == 0);
    CHECK(CCutsceneMgr::ms_aUncompressedCutsceneAnims[2][0] == '\0');

    // AppendToNextCutscene applies the RwEngineInstance transform.
    {
        static uint8 engine[0x238] = {};
        *reinterpret_cast<void (**)(char*)>(engine + 0x230) =
            &Uppercase;
        RwEngineInstance = engine;
        CCutsceneMgr::ms_numAppendObjectNames = 0;
        CCutsceneMgr::AppendToNextCutscene("obj", "anim");
        CHECK(CCutsceneMgr::ms_numAppendObjectNames == 1);
        CHECK(std::strcmp(CCutsceneMgr::ms_cAppendObjectName[0],
                          "OBJ") == 0);
        CHECK(std::strcmp(CCutsceneMgr::ms_cAppendAnimName[0],
                          "ANIM") == 0);
    }

    // Stubs / head anims.
    CHECK(CCutsceneMgr::AddCutsceneHead(nullptr, 1) == nullptr);
    CCutsceneMgr::SetHeadAnim("x", nullptr); // no-op, must not crash
    // bCameraAvailable is false in the stubbed state.
    CHECK(CCutsceneMgr::HasCutsceneFinished());

    // Timer conversion (fcvtzu saturation).
    CCutsceneMgr::ms_cutsceneTimer = 1.5f;
    CHECK(CCutsceneMgr::GetCutsceneTimeInMilleseconds() == 1500);
    CCutsceneMgr::ms_cutsceneTimer = -1.0f;
    CHECK(CCutsceneMgr::GetCutsceneTimeInMilleseconds() == 0);

    // Skip button: blocked script, pad state, keyboard, touch.
    {
        static char script[0x20] = {};
        std::strcpy(script + 0x10, "cat3");
        CTheScripts_pActiveScripts = script;
        CHECK(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        std::strcpy(script + 0x10, "other");
        std::memset(padBuf, 0, sizeof(padBuf));
        keyboardPressed = false;
        touchReleased = false;
        CTouchInterface_m_pWidgets[0x148 / 8] = nullptr;
        CPad_NewMouseControllerState[0] = 0;
        CHECK(!CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        *reinterpret_cast<uint16*>(padBuf + 0x20) = 1;
        CHECK(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        *reinterpret_cast<uint16*>(padBuf + 0x50) = 1;
        CHECK(!CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        keyboardPressed = true;
        CHECK(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        keyboardPressed = false;
        CTouchInterface_m_pWidgets[0x148 / 8] =
            reinterpret_cast<void*>(1);
        touchReleased = true;
        CHECK(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        CTouchInterface_m_pWidgets[0x148 / 8] = nullptr;
        touchReleased = false;
        CPad_NewMouseControllerState[0] = 1;
        CPad_OldMouseControllerState[0] = 0;
        CHECK(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        CTheScripts_pActiveScripts = nullptr;
    }

    // HideRequestedObjects: only visible entities are hidden.
    {
        static uint8 entityA[0x40] = {}, entityB[0x40] = {};
        *reinterpret_cast<uint64*>(entityA + 0x28) = 0x80;
        *reinterpret_cast<uint64*>(entityB + 0x28) = 0;
        foundEntities[0] =
            reinterpret_cast<CEntity*>(entityA);
        foundEntities[1] =
            reinterpret_cast<CEntity*>(entityB);
        CCutsceneMgr::ms_iNumHiddenEntities = 1;
        std::strcpy(CCutsceneMgr::ms_crToHideItems[0].m_cObjectName,
                    "thing");
        CCutsceneMgr::HideRequestedObjects();
        CHECK(CCutsceneMgr::ms_iNumHiddenEntities == 1);
        CHECK(CCutsceneMgr::ms_pHiddenEntities[0] ==
              reinterpret_cast<CEntity*>(entityA));
        CHECK((*reinterpret_cast<uint64*>(entityA + 0x28) & 0x80) ==
              0);
    }

    // Bounding sphere callback + box cap (max(old, 20)).
    {
        static uint8 atomicBuf[0xA8] = {};
        static uint8 frameBuf[0xC8] = {};
        *reinterpret_cast<RwFrame**>(atomicBuf + 0x08) =
            reinterpret_cast<RwFrame*>(frameBuf);
        *reinterpret_cast<RwV3d*>(atomicBuf + 0x38) = {3, 4, 0};
        *reinterpret_cast<float*>(atomicBuf + 0x44) = 2.0f;
        float radius = 1.0f;
        RpAtomic* atomic = reinterpret_cast<RpAtomic*>(atomicBuf);
        CHECK(CalculateBoundingSphereRadiusCB(atomic, &radius) ==
              atomic);
        CHECK(std::fabs(radius - 7.0f) < 1e-5f); // 2 + |(3,4,0)|
        stubAtomic = atomic;
        uint8* col = CTempColModels_ms_colModelCutObj;
        *reinterpret_cast<float*>(col + 0x24) = 5.0f;
        UpdateCutsceneObjectBoundingBox(nullptr, 300);
        CHECK(std::fabs(*reinterpret_cast<float*>(col + 0x24) -
                        7.0f) < 1e-5f);
        CHECK(std::fabs(*reinterpret_cast<float*>(col + 0x00) +
                        7.0f) < 1e-5f);
        *reinterpret_cast<float*>(atomicBuf + 0x44) = 100.0f;
        UpdateCutsceneObjectBoundingBox(nullptr, 300);
        // Cap is max(old radius 7, 20) = 20.
        CHECK(std::fabs(*reinterpret_cast<float*>(col + 0x24) -
                        20.0f) < 1e-5f);
        stubAtomic = nullptr;
    }

    // Attach helpers write the 0x1F8/0x200 union.
    {
        static uint8 objectBuf[0x220] = {}, parentBuf[0x40] = {};
        static uint8 clumpBuf[0x60] = {};
        *reinterpret_cast<void**>(parentBuf + 0x20) = clumpBuf;
        *reinterpret_cast<void**>(clumpBuf + 0x08) =
            reinterpret_cast<void*>(0x1234);
        CCutsceneMgr::AttachObjectToParent(
            reinterpret_cast<CObject*>(objectBuf),
            reinterpret_cast<CEntity*>(parentBuf));
        CHECK(*reinterpret_cast<void**>(objectBuf + 0x1F8) ==
              reinterpret_cast<void*>(0x1234));
        CHECK(*reinterpret_cast<void**>(objectBuf + 0x200) ==
              nullptr);
    }

    // Update_overlay state machine: play status, timer, peffect
    // play/stop, one text message per frame.
    {
        std::strcpy(CCutsceneMgr::ms_cutsceneName, "test");
        CCutsceneMgr::ms_cutsceneLoadStatus = 2;
        CCutsceneMgr::ms_cutscenePlayStatus = 2;
        CCutsceneMgr::ms_running = true;
        CCutsceneMgr::ms_cutsceneTimer = 0.0f;
        CCutsceneMgr::ms_numCutsceneObjs = 0;
        CTimer::ms_fTimeStepNonClipped = 50.0f; // +1s per update
        CCutsceneMgr::ms_iNumParticleEffects = 1;
        CutscenePEffect& effect =
            CCutsceneMgr::ms_pParticleEffects[0];
        effect = {};
        effect.mp_fxSystem =
            reinterpret_cast<FxSystem_c*>(1);
        effect.m_iStartTime = 500;
        effect.m_iDuration = 1000;
        CCutsceneMgr::ms_numTextOutput = 1;
        CCutsceneMgr::ms_currTextOutput = 0;
        std::strcpy(CCutsceneMgr::ms_cTextOutput[0], "KEY");
        CCutsceneMgr::ms_iTextStartTime[0] = 100;
        CCutsceneMgr::ms_iTextDuration[0] = 2000;
        fxPlayCount = fxStopCount = messageCount = 0;
        CCutsceneMgr::Update_overlay(); // t=1000ms
        CHECK(CCutsceneMgr::ms_cutscenePlayStatus == 3);
        CHECK(fxPlayCount == 1 && effect.m_bPlaying);
        CHECK(messageCount == 1 &&
              CCutsceneMgr::ms_currTextOutput == 1);
        CCutsceneMgr::Update_overlay(); // t=2000ms, past 500+1000
        CHECK(CCutsceneMgr::ms_cutscenePlayStatus == 4);
        CHECK(fxStopCount == 1 && !effect.m_bPlaying &&
              effect.m_bPlayed);
        CCutsceneMgr::Update_overlay();
        CHECK(CCutsceneMgr::ms_cutscenePlayStatus == 0);
        CHECK(fxPlayCount == 1); // played effects do not replay
        CCutsceneMgr::ms_iNumParticleEffects = 0;
        CCutsceneMgr::ms_numTextOutput = 0;
    }

    // SkipCutscene marks skipped and clears the big message.
    {
        CCutsceneMgr::ms_wasCutsceneSkipped = false;
        *reinterpret_cast<uint16*>(CHud_m_BigMessage + 0x100) = 7;
        CCutsceneMgr::SkipCutscene();
        CHECK(CCutsceneMgr::ms_wasCutsceneSkipped);
        CHECK(*reinterpret_cast<uint16*>(CHud_m_BigMessage + 0x100) ==
              0);
    }

    if (failures == 0)
        std::printf("test_cutscene_mgr: all checks passed\n");
    return failures ? 1 : 0;
}
