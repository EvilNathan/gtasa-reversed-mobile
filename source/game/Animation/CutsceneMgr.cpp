#include "CutsceneMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey
#include "../Core/Timer.h"  // CTimer

// Reimplemented from the arm64 disassembly of the locked target:
// CutsceneMgr.cpp 0x469AF4..0x46A154 and CutsceneMgr_overlay.cpp
// 0x54E688..0x550B34 (global ctor 0x23690C constructs
// ms_cutsceneAssociations, which the static definition below
// reproduces). External calls/globals, all via PLT/GOT in the
// original, none reversed in this repo yet; asm labels keep the
// mangled names matching the binary without pre-empting their
// future headers (same convention as AnimManager.cpp). Field
// accesses on unreversed classes are by DWARF/binary offset:
//   CEntity/CObject: matrix* +0x18, position +0x08 (when no
//     matrix), m_pRwObject (RpClump*) +0x20, flags u64 +0x28
//     (bit 0x80 = visible, TERAMATI Hide/Delete), model index
//     i16 +0x32; CCutsceneObject attach union +0x1F8 (bone index
//     / RwFrame*), parent CObject* +0x200, position +0x208.
//   CPed/CPlayerPed: flags u64 +0x28 (bit 0x80), wanted* chain
//     +0x540 (pointer to CWanted*), in-vehicle byte +0x585,
//     vehicle* +0x708, weapon slots +0x730, 13 x 0x20
//     (type i32 +0x00, ammo i32 +0x0C).
//   CPad: u16 +0x20/+0x50 (skip-button state), u16 +0x110
//     (bit 0x80 set during cutscene). CPlayerInfo size 0x1D8.
//   CWeaponInfo: model i32 +0x0C, second model i32 +0x10.
//   CStreaming::ms_aInfoForModel: 0x14-byte entries, state byte
//     +0x00 (1 = loaded), flags byte +0x06 (bit 1), load-state
//     byte +0x10 (1 = loaded). CBaseModelInfo: hash u32 +0x08,
//     u32 +0x0C, ref count i16 +0x22, clump* +0x40.
//   CDirectory: entry count i32 +0x0C. CCamera: matrix* +0x18,
//     embedded matrix +0x08, active cam index byte +0x5F, cam
//     entries 0x228 bytes, mode u16 +0x186.
//   CTempColModels::ms_colModelCutObj: 20 x 0x38 CColModel,
//     bounding box min +0x00/max +0x0C, sphere radius +0x24.
//   RwEngineInstance (void* @ 0x89A358): function pointer at
//     +0x230 called in place on name buffers after strcpy
//     (INFERENSI: RenderWare string uppercase; only the call
//     shape is TERAMATI, so it is reproduced as-is).

enum eWeaponType : int32;
enum OSKeyboardKey : int32;
enum RsKeyCodes : int32;

extern "C" {
// Globals.
extern uint8 AudioEngine[] asm("AudioEngine");       // 0xBB65F8
extern uint8 TheCamera[] asm("TheCamera");           // 0xBBA8D0
extern uint8 TheText[] asm("TheText");               // 0xCA0888
extern char gString[] asm("gString");                // 0xBC0CE8
extern uint8 g_fx[] asm("g_fx");                     // 0xA062A8
extern uint8 g_fxMan[] asm("g_fxMan");               // 0xA06380
extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358
extern int32 ClumpOffset asm("ClumpOffset");         // 0xBA962C
extern uint8 CStreaming_ms_aInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
extern bool CStreaming_ms_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern int32 CTimeCycle_m_ExtraColour
    asm("_ZN10CTimeCycle13m_ExtraColourE");
extern int32 CTimeCycle_m_bExtraColourOn
    asm("_ZN10CTimeCycle16m_bExtraColourOnE");
extern float CPopulation_PedDensityMultiplier
    asm("_ZN11CPopulation20PedDensityMultiplierE");
extern float CCarCtrl_CarDensityMultiplier
    asm("_ZN8CCarCtrl20CarDensityMultiplierE");
extern uint8 CWorld_Players[] asm("_ZN6CWorld7PlayersE");
extern uint8 CWorld_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern bool CWorld_bProcessCutsceneOnly
    asm("_ZN6CWorld20bProcessCutsceneOnlyE");
extern void* CTheScripts_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
extern uint8 CTheScripts_ScriptResourceManager[]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
extern uint8 CTempColModels_ms_colModelCutObj[]
    asm("_ZN14CTempColModels17ms_colModelCutObjE");
extern uint8 CHud_m_BigMessage[] asm("_ZN4CHud12m_BigMessageE");
extern void* CTouchInterface_m_pWidgets[]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
extern uint8 CPad_NewMouseControllerState[]
    asm("_ZN4CPad23NewMouseControllerStateE");
extern uint8 CPad_OldMouseControllerState[]
    asm("_ZN4CPad23OldMouseControllerStateE");

// Free functions.
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
uint32 OS_TimeMS() asm("_Z9OS_TimeMSv");
bool LIB_KeyboardPressed(OSKeyboardKey key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
OSKeyboardKey RsKeyToOSWKey(RsKeyCodes key)
    asm("_Z13RsKeyToOSWKey10RsKeyCodes");
RpAtomic* GetFirstAtomic(RpClump* clump) asm("_Z14GetFirstAtomicP7RpClump");
void* RpSkinGeometryGetSkin(void* geometry) asm("RpSkinGeometryGetSkin");
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
RwMatrixTag* RwFrameGetLTM(RwFrame* frame) asm("_Z13RwFrameGetLTMP7RwFrame");
void TestMatrix(RwMatrixTag* matrix) asm("_Z10TestMatrixP11RwMatrixTag");
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
// RpAnimBlendClumpFindFrame is declared in RpAnimBlend.h.
RpAtomic* _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic)
    asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                            const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");
uint32 RwStreamSkip(RwStream* stream, uint32 offset)
    asm("_Z12RwStreamSkipP8RwStreamj");

// CClothes / CStreaming / CDirectory.
void CClothes_RebuildPlayerIfNeeded(void* player)
    asm("_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed");
void CClothes_RebuildCutscenePlayer(void* player, int32 model)
    asm("_ZN8CClothes21RebuildCutscenePlayerEP10CPlayerPedi");
void CStreaming_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void CStreaming_LoadAllRequestedModels(bool onlyPriority)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void CStreaming_SetMissionDoesntRequireModel(int32 model)
    asm("_ZN10CStreaming28SetMissionDoesntRequireModelEi");
void CStreaming_LoadInitialPeds() asm("_ZN10CStreaming15LoadInitialPedsEv");
void CStreaming_LoadInitialWeapons()
    asm("_ZN10CStreaming18LoadInitialWeaponsEv");
void CStreaming_SetModelIsDeletable(int32 model)
    asm("_ZN10CStreaming19SetModelIsDeletableEi");
void CStreaming_SetModelTxdIsDeletable(int32 model)
    asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
void CStreaming_RemoveCurrentZonesModels()
    asm("_ZN10CStreaming24RemoveCurrentZonesModelsEv");
bool CStreaming_RemoveLoadedVehicle()
    asm("_ZN10CStreaming19RemoveLoadedVehicleEv");
void CStreaming_RemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");
void CStreaming_RequestSpecialModel(int32 model, const char* name,
                                    int32 flags)
    asm("_ZN10CStreaming19RequestSpecialModelEiPKci");
void CStreaming_MakeSpaceFor(int32 size)
    asm("_ZN10CStreaming12MakeSpaceForEi");
void CStreaming_ImGonnaUseStreamingMemory()
    asm("_ZN10CStreaming25ImGonnaUseStreamingMemoryEv");
void CStreaming_IHaveUsedStreamingMemory()
    asm("_ZN10CStreaming24IHaveUsedStreamingMemoryEv");
void CStreaming_SetLoadVehiclesInLoadScene(bool load)
    asm("_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb");
void CStreaming_LoadScene(const CVector& pos)
    asm("_ZN10CStreaming9LoadSceneERK7CVector");
void CStreaming_RemoveUnusedModelsInLoadedList()
    asm("_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv");
void CStreaming_StreamZoneModels(const CVector& pos)
    asm("_ZN10CStreaming16StreamZoneModelsERK7CVector");
void CStreaming_ForceLayerToRead(int32 layer)
    asm("_ZN10CStreaming16ForceLayerToReadEi");
void CDirectory_ctor(void* dir, int32 numEntries)
    asm("_ZN10CDirectoryC1Ei");
void CDirectory_dtor(void* dir) asm("_ZN10CDirectoryD1Ev");
void CDirectory_ReadDirFile(void* dir, const char* filename)
    asm("_ZN10CDirectory11ReadDirFileEPKc");
bool CDirectory_FindItem(void* dir, const char* name, uint32& offset,
                         uint32& size)
    asm("_ZN10CDirectory8FindItemEPKcRjS2_");
void* CModelInfo_GetModelInfo(const char* name, int32* index)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void CBaseModelInfo_SetColModel(void* modelInfo, void* colModel,
                                bool deleteOld)
    asm("_ZN14CBaseModelInfo11SetColModelEP9CColModelb");
RwFrame* CClumpModelInfo_GetFrameFromName(RpClump* clump,
                                          const char* name)
    asm("_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc");

// World / ped / player.
void* CWeaponInfo_GetWeaponInfo(eWeaponType weapon, int8 slot)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void CPed_GiveWeapon(void* ped, eWeaponType weapon, uint32 ammo,
                     bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void CPed_ClearWeapons(void* ped) asm("_ZN4CPed12ClearWeaponsEv");
void CPed_RemoveWeaponAnims(void* ped, int32 slot, float blend)
    asm("_ZN4CPed17RemoveWeaponAnimsEif");
void CPlayerPed_ResetSprintEnergy(void* player)
    asm("_ZN10CPlayerPed17ResetSprintEnergyEv");
void CWanted_ClearQdCrimes(void* wanted)
    asm("_ZN7CWanted13ClearQdCrimesEv");
void CPlayerInfo_MakePlayerSafe(void* info, bool safe, float radius)
    asm("_ZN11CPlayerInfo14MakePlayerSafeEbf");
void CWorld_ClearExcitingStuffFromArea(const CVector& pos, float radius,
                                       uint16 flag)
    asm("_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh");
void CWorld_FindObjectsOfTypeInRange(uint32 model, const CVector& pos,
                                     float radius, bool flag,
                                     int16* numFound, int16 maxFound,
                                     CEntity** entities, bool a, bool b,
                                     bool c, bool d, bool e)
    asm("_ZN6CWorld24FindObjectsOfTypeInRangeEjRK7CVectorfbPssPP7CEntitybbbbb");
void CWorld_Add(CEntity* entity) asm("_ZN6CWorld3AddEP7CEntity");
void CWorld_Remove(CEntity* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
void CColStore_RemoveAllCollision()
    asm("_ZN9CColStore18RemoveAllCollisionEv");
void CRadar_RemoveRadarSections() asm("_ZN6CRadar19RemoveRadarSectionsEv");
void CGame_DrasticTidyUpMemory(bool flag)
    asm("_ZN5CGame19DrasticTidyUpMemoryEb");
void CIplStore_AddIplsNeededAtPosn(const CVector& pos)
    asm("_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector");
void CIplStore_ClearIplsNeededAtPosn()
    asm("_ZN9CIplStore21ClearIplsNeededAtPosnEv");
void CEntity_RegisterReference(CEntity* entity, CEntity** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CEntity_CleanUpOldReference(CEntity* entity, CEntity** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void CEntity_UpdateRpHAnim(CEntity* entity)
    asm("_ZN7CEntity13UpdateRpHAnimEv");
void* CObject_operator_new(std::size_t size) asm("_ZN7CObjectnwEm");
void CCutsceneObject_ctor(void* object) asm("_ZN15CCutsceneObjectC1Ev");
void CTaskSimpleCarSetPedOut_ctor(void* task, void* vehicle, int32 door,
                                  bool flag)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void CTaskSimpleCarSetPedOut_ProcessPed(void* task, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void CTaskSimpleCarSetPedOut_dtor(void* task)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");

// Pad / touch / hud / messages / text.
void* CPad_GetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void CPad_Clear(void* pad, bool a, bool b) asm("_ZN4CPad5ClearEbb");
bool CTouchInterface_IsReleased(int32 widget, void* pos, int32 flag)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
void CHud_SetHelpMessage(const char* text, uint16* key, bool a, bool b,
                         bool c, uint32 d)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void CMessages_ClearThisBigPrintNow(uint32 slot)
    asm("_ZN9CMessages20ClearThisBigPrintNowEj");
void CMessages_ClearMessages(uint8 flag)
    asm("_ZN9CMessages13ClearMessagesEh");
void CMessages_AddMessageJumpQ(const char* key, uint16* text,
                               uint32 duration, uint16 flag, bool b)
    asm("_ZN9CMessages15AddMessageJumpQEPKcPtjtb");
uint16* CText_Get(void* text, const char* key)
    asm("_ZN5CText3GetEPKc");
void CRubbish_SetVisibility(bool visible)
    asm("_ZN8CRubbish13SetVisibilityEb");
void CPlantMgr_PreUpdateOnceForNewCameraPos(const CVector& pos)
    asm("_ZN9CPlantMgr28PreUpdateOnceForNewCameraPosERK7CVector");

// Camera / time cycle.
void CCamera_SetNearClipScript(void* camera, float clip)
    asm("_ZN7CCamera17SetNearClipScriptEf");
void CCamera_LoadPathSplines(void* camera, uint64 file)
    asm("_ZN7CCamera15LoadPathSplinesEy");
void CCamera_RestoreWithJumpCut(void* camera)
    asm("_ZN7CCamera18RestoreWithJumpCutEv");
void CCamera_SetWideScreenOff(void* camera)
    asm("_ZN7CCamera16SetWideScreenOffEv");
void CCamera_SetWideScreenOn(void* camera)
    asm("_ZN7CCamera15SetWideScreenOnEv");
void CCamera_DeleteCutSceneCamDataMemory(void* camera)
    asm("_ZN7CCamera27DeleteCutSceneCamDataMemoryEv");
int32 CCamera_GetScreenFadeStatus(void* camera)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");
void CCamera_SetCamCutSceneOffSet(void* camera, const CVector& offset)
    asm("_ZN7CCamera20SetCamCutSceneOffSetERK7CVector");
void CCamera_TakeControlWithSpline(void* camera, int16 mode)
    asm("_ZN7CCamera21TakeControlWithSplineEs");
uint32 CCamera_GetCutSceneFinishTime(void* camera)
    asm("_ZN7CCamera21GetCutSceneFinishTimeEv");
void CCamera_Fade(void* camera, float duration, int16 direction)
    asm("_ZN7CCamera4FadeEfs");
void CCamera_FinishCutscene(void* camera)
    asm("_ZN7CCamera14FinishCutsceneEv");
float CCamera_GetPositionAlongSpline(void* camera)
    asm("_ZN7CCamera22GetPositionAlongSplineEv");
void CTimeCycle_StartExtraColour(int32 colour, bool flag)
    asm("_ZN10CTimeCycle16StartExtraColourEib");
void CTimeCycle_StopExtraColour(bool flag)
    asm("_ZN10CTimeCycle15StopExtraColourEb");

// Audio / speech / fx / file.
void CAudioEngine_PreloadCutsceneTrack(void* engine, int16 track,
                                       bool flag)
    asm("_ZN12CAudioEngine20PreloadCutsceneTrackEsh");
void CAudioEngine_StopCutsceneTrack(void* engine, uint8 flag)
    asm("_ZN12CAudioEngine17StopCutsceneTrackEh");
void CAudioEngine_EnableEffectsLoading(void* engine)
    asm("_ZN12CAudioEngine20EnableEffectsLoadingEv");
void CAudioEngine_DisableEffectsLoading(void* engine)
    asm("_ZN12CAudioEngine21DisableEffectsLoadingEv");
void CAudioEngine_PlayPreloadedCutsceneTrack(void* engine)
    asm("_ZN12CAudioEngine26PlayPreloadedCutsceneTrackEv");
void CAEPedSpeechAudioEntity_EnableAllPedSpeech()
    asm("_ZN23CAEPedSpeechAudioEntity18EnableAllPedSpeechEv");
void CAEPedSpeechAudioEntity_DisableAllPedSpeech()
    asm("_ZN23CAEPedSpeechAudioEntity19DisableAllPedSpeechEv");
void Fx_c_CreateMatFromVec(void* fx, RwMatrixTag* matrix, CVector* pos,
                           CVector* dir)
    asm("_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_");
FxSystem_c* FxManager_c_CreateFxSystem(void* manager, char* name,
                                       RwMatrixTag* matrix,
                                       RwMatrixTag* parentMatrix,
                                       uint8 flag)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP11RwMatrixTagS2_h");
void FxManager_c_DestroyFxSystem(void* manager, FxSystem_c* system)
    asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
void FxSystem_c_Play(FxSystem_c* system) asm("_ZN10FxSystem_c4PlayEv");
void FxSystem_c_Stop(FxSystem_c* system) asm("_ZN10FxSystem_c4StopEv");
uint64 CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void CFileMgr_Seek(uint64 file, int32 offset, int32 origin)
    asm("_ZN8CFileMgr4SeekEyii");
bool CScriptResourceManager_HasResourceBeenRequested(void* manager,
                                                     int32 model,
                                                     uint32 type)
    asm("_ZN22CScriptResourceManager24HasResourceBeenRequestedEij");
} // extern "C"

CVector FindPlayerCoords(int32 player) asm("_Z15FindPlayerCoorsi");
// 1-arg overload @ 0x46623C (the 2-arg one is in RpAnimBlend.h).
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(RpClump* clump)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump");


namespace {
// File-local globals of the two original TUs (TERAMATI addresses
// in the header comment); defined here, not bound to the binary.
bool bEverythingRemoved = false;
int32 gNumPlayerWeapons = 0;
int32 gPlayerWeapons[13] = {};
int32 gPlayerAmmo[13] = {};
bool g_bCutSceneFinishing = false;
bool bCameraAvailable = false;

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}
template <typename T>
T& At(const void* p, int32 offset) {
    return *reinterpret_cast<T*>(const_cast<uint8*>(static_cast<const uint8*>(p)) + offset);
}

// CEntity/CObject field access by offset (see header comment).
RpClump* EntityClump(const void* entity) {
    return At<RpClump*>(entity, 0x20);
}
uint64& EntityFlags(void* entity) { return At<uint64>(entity, 0x28); }
void SetEntityPosition(void* entity, const CVector& pos) {
    if (void* matrix = At<void*>(entity, 0x18)) {
        At<CVector>(matrix, 0x30) = pos;
    } else {
        At<CVector>(entity, 0x08) = pos;
    }
}
// Player wanted pointer: *(CWanted**) at +0x540, may be null.
void ClearPlayerCrimes(void* player) {
    void* wanted = At<void*>(player, 0x540);
    CWanted_ClearQdCrimes(wanted ? *static_cast<void**>(wanted)
                                 : nullptr);
}
void* PlayerInfo() {
    return CWorld_Players + CWorld_PlayerInFocus * 0x1D8;
}
// The RwEngineInstance+0x230 in-place name transform (see above).
void RwNameTransform(char* name) {
    using Fn = void (*)(char*);
    Fn fn = At<Fn>(RwEngineInstance, 0x230);
    fn(name);
}
// fcvtzu in the original: saturating float->uint32 (NaN -> 0).
uint32 FloatToUInt32(float v) {
    if (!(v == v) || v <= 0.0f)
        return 0;
    if (v >= 4294967296.0f)
        return 0xFFFFFFFFu;
    return static_cast<uint32>(v);
}
bool IsFinale() {
    return strcasecmp(CCutsceneMgr::ms_cutsceneName, "finale") == 0;
}
// Shared tail of SkipCutscene/FinishCutscene/Update_overlay skip.
void FinishAndMakePlayerSafe() {
    if (bCameraAvailable) {
        uint32 finish = CCamera_GetCutSceneFinishTime(TheCamera);
        CCutsceneMgr::ms_cutsceneTimer =
            static_cast<float>(finish) / 1000.0f;
        CCamera_FinishCutscene(TheCamera);
    }
    void* player = FindPlayerPed(-1);
    EntityFlags(player) |= 0x80;
    CPlayerInfo_MakePlayerSafe(PlayerInfo(), false, 10000.0f);
}
} // namespace

// --- Statics (ms_useCutsceneShadows initialised true, TERAMATI) ---
bool CCutsceneMgr::IntroTextIsActiveHack = false;
char CCutsceneMgr::ms_cutsceneName[8] = {};
bool CCutsceneMgr::ms_hasFileInfo = false;
bool CCutsceneMgr::ms_animLoaded = false;
bool CCutsceneMgr::ms_running = false;
bool CCutsceneMgr::ms_cutsceneProcessing = false;
bool CCutsceneMgr::ms_useLodMultiplier = false;
bool CCutsceneMgr::ms_useCutsceneShadows = true;
bool CCutsceneMgr::ms_wasCutsceneSkipped = false;
int32 CCutsceneMgr::ms_cutscenePlayStatus = 0;
int32 CCutsceneMgr::ms_cutsceneLoadStatus = 0;
float CCutsceneMgr::ms_cutsceneTimer = 0.0f;
CAnimBlendAssocGroup CCutsceneMgr::ms_cutsceneAssociations;
bool CCutsceneMgr::ms_bRepeatObject[50] = {};
int32 CCutsceneMgr::ms_numLoadObjectNames = 0;
char CCutsceneMgr::ms_cLoadObjectName[50][32] = {};
char CCutsceneMgr::ms_cLoadAnimName[50][32] = {};
int32 CCutsceneMgr::ms_numAppendObjectNames = 0;
char CCutsceneMgr::ms_cAppendObjectName[50][32] = {};
char CCutsceneMgr::ms_cAppendAnimName[50][32] = {};
int32 CCutsceneMgr::ms_iModelIndex[50] = {};
int32 CCutsceneMgr::ms_numTextOutput = 0;
int32 CCutsceneMgr::ms_currTextOutput = 0;
char CCutsceneMgr::ms_cTextOutput[64][8] = {};
int32 CCutsceneMgr::ms_iTextStartTime[64] = {};
int32 CCutsceneMgr::ms_iTextDuration[64] = {};
CutsceneRemove CCutsceneMgr::ms_crToHideItems[50] = {};
CEntity* CCutsceneMgr::ms_pHiddenEntities[50] = {};
int32 CCutsceneMgr::ms_iNumHiddenEntities = 0;
CutscenePEffect CCutsceneMgr::ms_pParticleEffects[8] = {};
int32 CCutsceneMgr::ms_iNumParticleEffects = 0;
int32 CCutsceneMgr::ms_numCutsceneObjs = 0;
CObject* CCutsceneMgr::ms_pCutsceneObjects[50] = {};
CVector CCutsceneMgr::ms_cutsceneOffset;
CDirectory* CCutsceneMgr::ms_pCutsceneDir = nullptr;
char CCutsceneMgr::ms_aUncompressedCutsceneAnims[8][32] = {};
int32 CCutsceneMgr::ms_numUncompressedCutsceneAnims = 0;
int32 CCutsceneMgr::ms_iAttachObjectToBone[50][3] = {};
int32 CCutsceneMgr::ms_numAttachObjectToBones = 0;
int32 CCutsceneMgr::m_PrevExtraColour = 0;
bool CCutsceneMgr::m_PrevExtraColourOn = false;
float CCutsceneMgr::m_fPrevPedDensity = 0.0f;
float CCutsceneMgr::m_fPrevCarDensity = 0.0f;

// --- CutsceneMgr.cpp ---

void CCutsceneMgr::Initialise() { // 0x469AF4
    ms_cutsceneLoadStatus = 0;
    ms_running = false;
    ms_animLoaded = false;
    ms_cutsceneProcessing = false;
    ms_useLodMultiplier = false;
    ms_wasCutsceneSkipped = false;
    ms_hasFileInfo = false;
    void* dir = operator new(0x18);
    CDirectory_ctor(dir, 0x200);
    ms_pCutsceneDir = static_cast<CDirectory*>(dir);
}

void CCutsceneMgr::Shutdown() { // 0x469B80
    if (ms_pCutsceneDir) {
        CDirectory_dtor(ms_pCutsceneDir);
        operator delete(ms_pCutsceneDir);
        // Quirk TERAMATI: pointer is not nulled.
    }
}

void CCutsceneMgr::LoadAnimationUncompressed(const char* animName) {
    // 0x469BC0; no bounds check (quirk).
    std::strcpy(ms_aUncompressedCutsceneAnims
                    [ms_numUncompressedCutsceneAnims],
                animName);
    ++ms_numUncompressedCutsceneAnims;
    ms_aUncompressedCutsceneAnims[ms_numUncompressedCutsceneAnims][0] =
        '\0';
}

void CCutsceneMgr::LoadCutsceneData(const char* name) { // 0x469C10
    void* player = FindPlayerPed(-1);
    CClothes_RebuildPlayerIfNeeded(player);
    CStreaming_RequestModel(1, 28);
    CStreaming_LoadAllRequestedModels(true);
    CClothes_RebuildCutscenePlayer(player, 1);
    if (At<int32>(ms_pCutsceneDir, 0x0C) == 0)
        CDirectory_ReadDirFile(ms_pCutsceneDir, "ANIM\\CUTS.IMG");
    LoadCutsceneData_overlay(name);
}

void CCutsceneMgr::BuildCutscenePlayer() { // 0x469C80
    void* player = FindPlayerPed(-1);
    CClothes_RebuildPlayerIfNeeded(player);
    CStreaming_RequestModel(1, 28);
    CStreaming_LoadAllRequestedModels(true);
    CClothes_RebuildCutscenePlayer(player, 1);
}

void CCutsceneMgr::DeleteCutsceneData() { // 0x469CC4
    DeleteCutsceneData_overlay();
    CStreaming_SetMissionDoesntRequireModel(1);
    if (bEverythingRemoved == true)
        LoadEverythingBecauseCutsceneDeletedAllOfIt();
}

void CCutsceneMgr::RemoveCutscenePlayer() { // 0x469CF8
    CStreaming_SetMissionDoesntRequireModel(1);
}

void CCutsceneMgr::LoadEverythingBecauseCutsceneDeletedAllOfIt() {
    // 0x469D00
    bEverythingRemoved = false;
    CStreaming_LoadInitialPeds();
    CStreaming_LoadInitialWeapons();
    void* player = FindPlayerPed(-1);
    for (int32 i = 0; i < gNumPlayerWeapons; ++i) {
        eWeaponType weapon =
            static_cast<eWeaponType>(gPlayerWeapons[i]);
        void* info = CWeaponInfo_GetWeaponInfo(weapon, 1);
        int32 model = At<int32>(info, 0x0C);
        uint8 flags =
            CStreaming_ms_aInfoForModel[model * 0x14 + 0x06];
        CStreaming_RequestModel(model, 2);
        CStreaming_LoadAllRequestedModels(false);
        if (At<int32>(CWeaponInfo_GetWeaponInfo(weapon, 1), 0x10) !=
            -1) {
            int32 model2 = At<int32>(
                CWeaponInfo_GetWeaponInfo(weapon, 1), 0x10);
            CStreaming_RequestModel(model2, 0);
            CStreaming_LoadAllRequestedModels(false);
        }
        if (!(flags & 0x02))
            CStreaming_SetModelIsDeletable(model);
        CPed_GiveWeapon(player, weapon,
                        static_cast<uint32>(gPlayerAmmo[i]), true);
    }
    gNumPlayerWeapons = 0;
}

void CCutsceneMgr::
    RemoveEverythingBecauseCutsceneDoesntFitInMemory() { // 0x469E20
    if (bEverythingRemoved == true) {
        CGame_DrasticTidyUpMemory(true);
        return;
    }
    CVector coords = FindPlayerCoords(-1);
    CWorld_ClearExcitingStuffFromArea(coords, 120.0f, 1);
    CColStore_RemoveAllCollision();
    CWorld_bProcessCutsceneOnly = true;
    CStreaming_RemoveCurrentZonesModels();
    while (CStreaming_RemoveLoadedVehicle()) {
    }
    CRadar_RemoveRadarSections();
    const int32 models[] = {7, 346, 334, 345};
    for (int32 model : models) {
        CStreaming_SetModelIsDeletable(model);
        CStreaming_SetModelTxdIsDeletable(model);
    }
    void* player = FindPlayerPed(-1);
    CPed_RemoveWeaponAnims(player, 0, -1000.0f);
    gNumPlayerWeapons = 0;
    for (int32 i = 0; i < 13; ++i) {
        void* slot = static_cast<uint8*>(player) + 0x730 + i * 0x20;
        int32 type = At<int32>(slot, 0x00);
        if (type != 0) {
            gPlayerWeapons[gNumPlayerWeapons] = type;
            gPlayerAmmo[gNumPlayerWeapons] = At<int32>(slot, 0x0C);
            ++gNumPlayerWeapons;
        }
    }
    CPed_ClearWeapons(player);
    bEverythingRemoved = true;
    CGame_DrasticTidyUpMemory(true);
}

void CCutsceneMgr::Update() { // 0x469F70
    if (ms_cutsceneLoadStatus != 0)
        Update_overlay();
}

bool CCutsceneMgr::IsCutsceneSkipButtonBeingPressed() { // 0x469F88
    if (CTheScripts_pActiveScripts) {
        const char* scriptName =
            static_cast<const char*>(CTheScripts_pActiveScripts) + 0x10;
        const char* blocked[] = {"cat3", "cat4", "zero1", "la1fin1",
                                 "bcrash1"};
        for (const char* name : blocked)
            if (std::strcmp(scriptName, name) == 0)
                return true;
    }
    void* pad = CPad_GetPad(0);
    if (At<uint16>(pad, 0x20) != 0 && At<uint16>(pad, 0x50) == 0)
        return true;
    CPad_GetPad(0); // result discarded in the original (quirk)
    if (LIB_KeyboardPressed(static_cast<OSKeyboardKey>(0x35)))
        return true;
    CPad_GetPad(0); // discarded (quirk)
    OSKeyboardKey key =
        RsKeyToOSWKey(static_cast<RsKeyCodes>(0x20));
    if (key != static_cast<OSKeyboardKey>(100) &&
        LIB_KeyboardPressed(key))
        return true;
    if (CTouchInterface_m_pWidgets[0x148 / 8])
        return CTouchInterface_IsReleased(0x29, nullptr, 3);
    CPad_GetPad(0); // discarded (quirk)
    if (CPad_NewMouseControllerState[0] != 0 &&
        CPad_OldMouseControllerState[0] == 0)
        return true;
    return CTouchInterface_IsReleased(0x29, nullptr, 3);
}

void CCutsceneMgr::AppendToNextCutscene(const char* objectName,
                                        const char* animName) {
    // 0x46A0B8; no bounds check (quirk).
    std::strcpy(ms_cAppendObjectName[ms_numAppendObjectNames],
                objectName);
    RwNameTransform(ms_cAppendObjectName[ms_numAppendObjectNames]);
    std::strcpy(ms_cAppendAnimName[ms_numAppendObjectNames], animName);
    RwNameTransform(ms_cAppendAnimName[ms_numAppendObjectNames]);
    ++ms_numAppendObjectNames;
}

// --- CutsceneMgr_overlay.cpp ---

namespace {
// musicNameIdAssoc @ 0x830580, 0x980 bytes (TERAMATI contents).
struct MusicNameId { const char* name; int32 id; };
const MusicNameId musicNameIdAssoc[] = {
    {"BCESAR2", 626},
    {"BCESAR4", 627},
    {"BCESA4W", 628},
    {"BCESAR5", 629},
    {"BCESA5W", 630},
    {"BCRAS1", 631},
    {"BCRAS2", 632},
    {"BHILL1", 633},
    {"BHILL2", 634},
    {"BHILL3a", 635},
    {"BHILL3b", 636},
    {"BHILL3c", 637},
    {"BHILL5a", 638},
    {"BHILL5b", 639},
    {"CAS_1a", 640},
    {"CAS_1b", 642},
    {"CAS_2", 643},
    {"CAS_3", 644},
    {"CAS_4a", 645},
    {"CAS_4b", 646},
    {"CAS_4c", 647},
    {"CAS_5a", 648},
    {"CAS_6a", 649},
    {"CAS6b_1", 650},
    {"CAS6b_2", 651},
    {"CAS_7b", 652},
    {"CAS_9a1", 653},
    {"CAS_9a2", 654},
    {"CAS_11a", 641},
    {"CAT_1", 655},
    {"CAT_2", 656},
    {"CAT_3", 657},
    {"CAT_4", 658},
    {"CESAR1A", 659},
    {"CESAR2A", 660},
    {"CRASH1A", 661},
    {"CRASH2A", 662},
    {"CRASH3A", 663},
    {"CRASHV1", 664},
    {"CRASv2a", 665},
    {"CRASv2b", 666},
    {"D10_ALT", 667},
    {"D8_ALT", 668},
    {"DESERT1", 671},
    {"DESERT2", 672},
    {"DESERT3", 673},
    {"DESERT4", 674},
    {"DESERT6", 675},
    {"DESERT8", 676},
    {"DESERT9", 677},
    {"DES_10A", 678},
    {"DES_10B", 679},
    {"DOC_2", 680},
    {"EPILOG", 681},
    {"FARL_2A", 682},
    {"FARL_3A", 683},
    {"FARL_3B", 684},
    {"FARL_4A", 685},
    {"FARL_5A", 686},
    {"FINAL1A", 687},
    {"FINAL2A", 688},
    {"FINAL2B", 689},
    {"GARAG1B", 690},
    {"GARAG1C", 691},
    {"GARAG3A", 692},
    {"GROVE1a", 693},
    {"GROVE1b", 694},
    {"GROVE1c", 695},
    {"GROVE2", 696},
    {"HEIST1a", 697},
    {"HEIST2a", 698},
    {"HEIST4a", 699},
    {"HEIST5a", 700},
    {"HEIST6a", 701},
    {"HEIST8a", 702},
    {"INTRO1A", 703},
    {"INTRO1B", 704},
    {"INTRO2A", 705},
    {"PROLOG1", 706},
    {"PROLOG2", 707},
    {"PROLOG3", 708},
    {"RIOT_1a", 709},
    {"RIOT_1b", 710},
    {"RIOT_2", 711},
    {"RIOT_4a", 712},
    {"RIOT_4b", 713},
    {"RIOT_4c", 714},
    {"RIOT_4d", 715},
    {"RIOT4e1", 716},
    {"RIOT4e2", 717},
    {"RYDER1A", 718},
    {"RYDER2A", 719},
    {"RYDER3A", 720},
    {"SCRASH1", 721},
    {"SCRASH2", 722},
    {"SMOKE1A", 723},
    {"SMOKE1B", 724},
    {"SMOKE2A", 725},
    {"SMOKE2B", 726},
    {"SMOKE3A", 727},
    {"SMOKE4A", 728},
    {"STEAL_1", 729},
    {"STEAL_2", 730},
    {"STEAL_4", 731},
    {"STEAL_5", 732},
    {"STRAP1A", 733},
    {"STRAP2A", 734},
    {"STRAP3A", 735},
    {"STRAP4A", 736},
    {"STRP4B1", 737},
    {"STRP4B2", 738},
    {"SWEET1A", 739},
    {"SWEET1B", 740},
    {"SWEET1C", 741},
    {"SWEET2A", 742},
    {"SWEET2B", 743},
    {"SWEET3A", 744},
    {"SWEET3B", 745},
    {"SWEET4A", 746},
    {"SWEET5A", 747},
    {"SWEET6A", 748},
    {"SWEET6B", 749},
    {"SWEET7A", 750},
    {"SYND_2A", 751},
    {"SYND_2B", 752},
    {"SYND_3A", 753},
    {"SYND_4A", 754},
    {"SYND_4B", 755},
    {"SYND_7", 756},
    {"TRUTH_1", 758},
    {"TRUTH_2", 757},
    {"W2_ALT", 759},
    {"WOOZI1A", 761},
    {"WOOZI1B", 762},
    {"WOOZIE2", 760},
    {"WOOZIE4", 763},
    {"ZERO_1", 764},
    {"ZERO_2", 765},
    {"ZERO_4", 766},
    {"DATE1a", 670},
    {"DATE1b", 669},
    {"DATE2a", 670},
    {"DATE2b", 669},
    {"DATE3a", 670},
    {"DATE3b", 669},
    {"DATE4a", 670},
    {"DATE4b", 669},
    {"DATE5a", 670},
    {"DATE5b", 669},
    {"DATE6a", 670},
    {"DATE6b", 669},
    {nullptr, 0},
};
} // namespace


int32 FindCutsceneAudioTrackId(const char* name) { // 0x54E688
    for (const MusicNameId* entry = musicNameIdAssoc; entry->name;
         ++entry)
        if (strcasecmp(name, entry->name) == 0)
            return entry->id;
    return 0xFFFF;
}

const char* GetNextLine(const char* src, char* dst, uint32) {
    // 0x54E6D8; size ignored (quirk, see header).
    while (*src == '\n' || *src == '\r')
        ++src;
    if (*src == '\0')
        return nullptr;
    std::size_t len = 0;
    while (src[len] != '\0' && src[len] != '\n' && src[len] != '\r') {
        dst[len] = src[len];
        ++len;
    }
    dst[len] = '\0';
    return src + len;
}

void CCutsceneMgr::LoadCutsceneData_preload() { // 0x54E744
    if (!IsFinale()) {
        int32 trackId = FindCutsceneAudioTrackId(ms_cutsceneName);
        // Original tests (uint16)~trackId != 0, i.e. id != 0xFFFF.
        if (trackId != 0xFFFF)
            CAudioEngine_PreloadCutsceneTrack(
                AudioEngine, static_cast<int16>(trackId), true);
    }
    // Free the special-model slots 300..319 for cutscene objects.
    for (int32 model = 300; model < 320; ++model) {
        void* info = CModelInfo_ms_modelInfoPtrs[model];
        if (At<int16>(info, 0x22) <= 0) {
            if (CStreaming_ms_aInfoForModel[model * 0x14] == 1)
                CStreaming_RemoveModel(model);
            info = CModelInfo_ms_modelInfoPtrs[model];
            At<uint32>(info, 0x08) =
                CKeyGen::GetUppercaseKey("&*%");
            At<uint32>(info, 0x0C) = 0x252A26;
        }
    }
    m_PrevExtraColour = CTimeCycle_m_ExtraColour;
    m_PrevExtraColourOn = CTimeCycle_m_bExtraColourOn != 0;
    m_fPrevPedDensity = CPopulation_PedDensityMultiplier;
    m_fPrevCarDensity = CCarCtrl_CarDensityMultiplier;
    ms_currTextOutput = 0;
    ms_numUncompressedCutsceneAnims = 0;
    g_bCutSceneFinishing = false;
    ms_cutsceneOffset = CVector(0.0f, 0.0f, 0.0f);
    ms_numTextOutput = 0;
    ms_numLoadObjectNames = 0;
    ms_numAttachObjectToBones = 0;
    ms_iNumHiddenEntities = 0;
    ms_iNumParticleEffects = 0;
    for (auto& anim : ms_aUncompressedCutsceneAnims)
        anim[0] = '\0';
    std::memset(ms_iModelIndex, 0, sizeof(ms_iModelIndex));
    CCamera_SetNearClipScript(TheCamera, 0.1f);
    CRubbish_SetVisibility(false);
    void* player = FindPlayerPed(-1);
    ClearPlayerCrimes(player);
    EntityFlags(player) &= ~uint64(0x80);
    CPlayerPed_ResetSprintEnergy(player);
    void* pad = CPad_GetPad(0);
    At<uint16>(pad, 0x110) =
        static_cast<uint16>(At<uint16>(pad, 0x110) | 0x80);
    CPlayerInfo_MakePlayerSafe(PlayerInfo(), true, 10000.0f);

    std::sprintf(gString, "%s.CUT", ms_cutsceneName);
    uint32 pos = 0, size = 0;
    if (!CDirectory_FindItem(ms_pCutsceneDir, gString, pos, size)) {
        LoadCutsceneData_postload();
        return;
    }
    pos <<= 11;
    size <<= 11;
    char* buffer = new char[size];
    RwStream* stream = RwStreamOpen(
        static_cast<RwStreamType>(2),
        static_cast<RwStreamAccessType>(1), "ANIM\\CUTS.IMG");
    RwStreamSkip(stream, pos);
    RwStreamRead(stream, buffer, size);
    RwStreamClose(stream, nullptr);

    // .CUT section parser. State: 0 none, 1 info, 2 model,
    // 3 text, 4 uncompress, 5 attach, 6 remove, 7 peffect,
    // 8 extracol (TERAMATI jump table). No bounds checks on any
    // of the fixed arrays (quirk, as in the original).
    int32 state = 0;
    bool extraColourStarted = false;
    char line[0x400];
    const char* cursor = buffer;
    while ((cursor = GetNextLine(cursor, line, sizeof(line))) !=
           nullptr) {
        if (std::strcmp(line, "end") == 0) {
            state = 0;
            continue;
        }
        switch (state) {
        case 0: {
            const char* names[] = {"info",   "model",  "text",
                                   "uncompress", "attach", "remove",
                                   "peffect", "extracol"};
            state = 0;
            for (int32 i = 0; i < 8; ++i)
                if (std::strcmp(line, names[i]) == 0)
                    state = i + 1;
            break;
        }
        case 1: { // info: "offset x y z"
            if (std::strncmp(line, "offset", 6) != 0)
                break;
            float x = 0, y = 0, z = 0;
            std::sscanf(line + 7, "%f %f %f", &x, &y, &z);
            void* playerPed = FindPlayerPed(-1);
            if ((At<uint8>(playerPed, 0x585) & 1) &&
                At<void*>(playerPed, 0x708)) {
                alignas(8) uint8 task[0x28] = {};
                CTaskSimpleCarSetPedOut_ctor(
                    task, At<void*>(playerPed, 0x708), 0, true);
                task[0x1D] = 1;
                CTaskSimpleCarSetPedOut_ProcessPed(task, playerPed);
                CTaskSimpleCarSetPedOut_dtor(task);
            }
            ms_cutsceneOffset = CVector(x, y, z);
            CIplStore_AddIplsNeededAtPosn(ms_cutsceneOffset);
            CStreaming_SetLoadVehiclesInLoadScene(false);
            CStreaming_LoadScene(ms_cutsceneOffset);
            CStreaming_SetLoadVehiclesInLoadScene(true);
            break;
        }
        case 2: { // model: "id, object, anim[, anim...]"
            char* token = std::strtok(line, " ,");
            int32 unusedId = 0;
            std::sscanf(token, "%d", &unusedId); // result unused
            char objectName[32];
            std::strcpy(objectName, std::strtok(nullptr, " ,"));
            char* animToken = std::strtok(nullptr, " ,");
            RwNameTransform(objectName);
            if (!animToken)
                break;
            bool first = true;
            while (animToken) {
                char animName[32] = {};
                std::strcpy(animName, animToken);
                RwNameTransform(animName);
                std::strcpy(ms_cLoadObjectName[ms_numLoadObjectNames],
                            objectName);
                std::strcpy(ms_cLoadAnimName[ms_numLoadObjectNames],
                            animName);
                ms_bRepeatObject[ms_numLoadObjectNames] = !first;
                ms_iModelIndex[ms_numLoadObjectNames] = first ? 2 : 3;
                ++ms_numLoadObjectNames;
                first = false;
                animToken = std::strtok(nullptr, " ,");
            }
            break;
        }
        case 3: { // text: "start,duration,KEY"
            int32 start = 0, duration = 0;
            char key[32] = {};
            std::sscanf(line, "%d,%d,%s", &start, &duration, key);
            // In-place uppercase; index wraps at 256 (quirk).
            for (uint32 i = 0; i < std::strlen(key); i = (i + 1) & 0xFF)
                if (key[i] >= 'a' && key[i] <= 'z')
                    key[i] = static_cast<char>(key[i] - 0x20);
            std::strcpy(ms_cTextOutput[ms_numTextOutput], key);
            ms_iTextStartTime[ms_numTextOutput] = start;
            ms_iTextDuration[ms_numTextOutput] = duration;
            ++ms_numTextOutput;
            break;
        }
        case 4: // uncompress
            LoadAnimationUncompressed(std::strtok(line, " ,"));
            break;
        case 5: { // attach: "parent,child,bone"
            int32 a = 0, b = 0, bone = 0;
            std::sscanf(line, "%d,%d,%d", &a, &b, &bone);
            ms_iAttachObjectToBone[ms_numAttachObjectToBones][0] = a;
            ms_iAttachObjectToBone[ms_numAttachObjectToBones][1] = b;
            ms_iAttachObjectToBone[ms_numAttachObjectToBones][2] = bone;
            ++ms_numAttachObjectToBones;
            break;
        }
        case 6: { // remove: "x,y,z,name"
            CutsceneRemove& item =
                ms_crToHideItems[ms_iNumHiddenEntities];
            char name[32] = {};
            std::sscanf(line, "%f,%f,%f,%s", &item.m_fX, &item.m_fY,
                        &item.m_fZ, name);
            std::strcpy(item.m_cObjectName, name);
            ++ms_iNumHiddenEntities;
            break;
        }
        case 7: { // peffect: name,start,dur,attach,item,pos,dir
            char effectName[32] = {};
            char itemAttach[32] = {};
            std::strncpy(effectName, std::strtok(line, ","), 31);
            int32 start = std::atoi(std::strtok(nullptr, ","));
            int32 duration = std::atoi(std::strtok(nullptr, ","));
            int32 attach = std::atoi(std::strtok(nullptr, ","));
            std::strncpy(itemAttach, std::strtok(nullptr, ","), 31);
            float values[6];
            for (float& v : values)
                v = static_cast<float>(
                    std::atof(std::strtok(nullptr, ",")));
            CutscenePEffect& effect =
                ms_pParticleEffects[ms_iNumParticleEffects];
            effect.m_iStartTime = start;
            effect.m_iDuration = duration;
            effect.m_iObjectAttach = attach;
            effect.mp_fxSystem = nullptr;
            std::strcpy(effect.m_cItemAttach, itemAttach);
            effect.m_fPosX = values[0];
            effect.m_fPosY = values[1];
            effect.m_fPosZ = values[2];
            effect.m_fDirX = values[3];
            effect.m_fDirY = values[4];
            effect.m_fDirZ = values[5];
            effect.m_bPlaying = false;
            effect.m_bPlayed = false;
            std::strcpy(effect.m_cEffectName, effectName);
            ++ms_iNumParticleEffects;
            break;
        }
        case 8: { // extracol: first non-zero value wins
            if (!extraColourStarted) {
                int32 colour = 0;
                std::sscanf(line, "%d", &colour);
                if (colour != 0) {
                    CTimeCycle_StartExtraColour(colour - 1, false);
                    extraColourStarted = true;
                }
            }
            break;
        }
        default:
            break;
        }
    }
    delete[] buffer;
    if (!extraColourStarted)
        CTimeCycle_StopExtraColour(false);

    // Appended objects join the load list as type 2; their
    // ms_bRepeatObject entries are left stale (quirk TERAMATI).
    for (int32 i = 0; i < ms_numAppendObjectNames; ++i) {
        std::strcpy(ms_cLoadObjectName[ms_numLoadObjectNames],
                    ms_cAppendObjectName[i]);
        std::strcpy(ms_cLoadAnimName[ms_numLoadObjectNames],
                    ms_cAppendAnimName[i]);
        ms_iModelIndex[ms_numLoadObjectNames] = 2;
        ++ms_numLoadObjectNames;
    }
    ms_numAppendObjectNames = 0;
    if (ms_numLoadObjectNames == 0) {
        LoadCutsceneData_postload();
        return;
    }
    int32 specialCount = 0;
    for (int32 i = 0; i < ms_numLoadObjectNames; ++i) {
        if (strcasecmp(ms_cLoadObjectName[i], "csplay") == 0) {
            ms_iModelIndex[i] = 1;
        } else if (ms_iModelIndex[i] == 3) {
            ms_iModelIndex[i] = ms_iModelIndex[i - 1];
        } else if (ms_iModelIndex[i] == 2) {
            int32 modelId = 0;
            if (CModelInfo_GetModelInfo(ms_cLoadObjectName[i],
                                        &modelId)) {
                ms_iModelIndex[i] = modelId;
                CStreaming_RequestModel(modelId, 28);
            } else {
                int32 special = 300 + specialCount;
                ms_iModelIndex[i] = special;
                CStreaming_RequestSpecialModel(
                    special, ms_cLoadObjectName[i], 28);
                // Advance past loaded slots; the original probes
                // byte +0x10 of model 301+specialCount (quirk).
                do {
                    ++specialCount;
                } while (CStreaming_ms_aInfoForModel
                             [(301 + specialCount - 1) * 0x14 + 0x10] ==
                         1);
            }
        }
    }
    CStreaming_LoadAllRequestedModels(true);
    ms_cutsceneLoadStatus = 1;
}

void CCutsceneMgr::LoadCutsceneData_postload() { // 0x54F3E8
    CMessages_ClearThisBigPrintNow(0);
    CPopulation_PedDensityMultiplier = 0.0f;
    CCarCtrl_CarDensityMultiplier = 0.0f;
    CStreaming_ms_disableStreaming = false;
    RwStream* stream = RwStreamOpen(
        static_cast<RwStreamType>(2),
        static_cast<RwStreamAccessType>(1), "ANIM\\CUTS.IMG");
    std::sprintf(gString, "%s.IFP", ms_cutsceneName);
    uint32 pos = 0, size = 0;
    if (CDirectory_FindItem(ms_pCutsceneDir, gString, pos, size)) {
        // MakeSpaceFor takes size<<10, the read size<<11 (quirk).
        CStreaming_MakeSpaceFor(static_cast<int32>(size << 10));
        CStreaming_ImGonnaUseStreamingMemory();
        RwStreamSkip(stream, pos << 11);
        uint32 byteSize = size << 11;
        void* buffer = std::malloc(byteSize);
        RwStreamRead(stream, buffer, byteSize);
        struct RwMemory {
            void* start;
            uint32 length;
        } memory{buffer, byteSize};
        RwStream* memStream = RwStreamOpen(
            static_cast<RwStreamType>(3),
            static_cast<RwStreamAccessType>(1), &memory);
        CAnimManager::LoadAnimFile(memStream, true,
                                   ms_aUncompressedCutsceneAnims);
        RwStreamClose(memStream, nullptr);
        std::free(buffer);
        ms_cutsceneAssociations.CreateAssociations(
            ms_cutsceneName, ms_cLoadAnimName[0],
            ms_cLoadObjectName[0], 32);
        CStreaming_IHaveUsedStreamingMemory();
        ms_animLoaded = true;
    } else {
        ms_animLoaded = false;
    }
    RwStreamClose(stream, nullptr);

    uint64 file = CFileMgr_OpenFile("ANIM\\CUTS.IMG", "rb");
    std::sprintf(gString, "%s.DAT", ms_cutsceneName);
    if (CDirectory_FindItem(ms_pCutsceneDir, gString, pos, size)) {
        CStreaming_ImGonnaUseStreamingMemory();
        CFileMgr_Seek(file, static_cast<int32>(pos << 11), 0);
        CCamera_LoadPathSplines(TheCamera, file);
        CStreaming_IHaveUsedStreamingMemory();
        bCameraAvailable = true;
    } else {
        bCameraAvailable = false;
    }
    // Quirk TERAMATI: the CUTS.IMG file handle is never closed.
    ms_cutsceneLoadStatus = 2;
    ms_cutsceneTimer = 0.0f;
    ClearPlayerCrimes(FindPlayerPed(-1));
}

void CCutsceneMgr::HideRequestedObjects() { // 0x54F63C
    int32 numItems = ms_iNumHiddenEntities;
    ms_iNumHiddenEntities = 0; // reused as the output count
    for (int32 i = 0; i < numItems; ++i) {
        CutsceneRemove& item = ms_crToHideItems[i];
        int32 modelId = 0;
        if (!CModelInfo_GetModelInfo(item.m_cObjectName, &modelId))
            continue;
        CVector pos(item.m_fX, item.m_fY, item.m_fZ);
        int16 numFound = 0;
        CEntity* entities[32];
        CWorld_FindObjectsOfTypeInRange(
            static_cast<uint32>(modelId), pos, 1.5f, true, &numFound,
            32, entities, true, false, false, true, true);
        for (int32 j = 0; j < numFound; ++j) {
            CEntity* entity = entities[j];
            if (EntityFlags(entity) & 0x80) {
                ms_pHiddenEntities[ms_iNumHiddenEntities] = entity;
                CEntity_RegisterReference(
                    entity,
                    &ms_pHiddenEntities[ms_iNumHiddenEntities]);
                EntityFlags(
                    ms_pHiddenEntities[ms_iNumHiddenEntities]) &=
                    ~uint64(0x80);
                ++ms_iNumHiddenEntities;
            }
        }
    }
}

void CCutsceneMgr::LoadCutsceneData_loading() { // 0x54F780
    for (int32 i = 0; i < ms_numLoadObjectNames; ++i) {
        int32 model = ms_iModelIndex[i];
        if (model >= 300 && model <= 319 &&
            CStreaming_ms_aInfoForModel[model * 0x14 + 0x10] != 1)
            return; // special models still loading
    }
    LoadCutsceneData_postload();
    CObject* object = nullptr;
    for (int32 i = 0; i < ms_numLoadObjectNames; ++i) {
        if (!ms_bRepeatObject[i])
            object = CreateCutsceneObject(ms_iModelIndex[i]);
        if (ms_cLoadAnimName[i][0] != '\0')
            SetCutsceneAnim(ms_cLoadAnimName[i], object);
    }
    for (int32 i = 0; i < ms_iNumParticleEffects; ++i) {
        CutscenePEffect& effect = ms_pParticleEffects[i];
        CVector pos(effect.m_fPosX, effect.m_fPosY, effect.m_fPosZ);
        CVector dir(effect.m_fDirX, effect.m_fDirY, effect.m_fDirZ);
        RwMatrixTag matrix;
        Fx_c_CreateMatFromVec(g_fx, &matrix, &pos, &dir);
        RwMatrixTag* parentMatrix = nullptr;
        int32 attach = effect.m_iObjectAttach;
        if (attach >= 1 && attach <= ms_numCutsceneObjs) {
            RpClump* clump =
                EntityClump(ms_pCutsceneObjects[attach - 1]);
            RpAtomic* atomic = GetFirstAtomic(clump);
            if (atomic && RpSkinGeometryGetSkin(atomic->geometry)) {
                int32 boneId = std::atoi(effect.m_cItemAttach);
                RpHAnimHierarchy* hierarchy =
                    GetAnimHierarchyFromSkinClump(clump);
                int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
                parentMatrix =
                    &RpHAnimHierarchyGetMatrixArray(hierarchy)[index];
            } else {
                // No atomic: the effect name is used as the frame
                // name instead of m_cItemAttach (quirk TERAMATI).
                RwFrame* frame = CClumpModelInfo_GetFrameFromName(
                    clump, atomic ? effect.m_cItemAttach
                                  : effect.m_cEffectName);
                if (frame)
                    parentMatrix = RwFrameGetLTM(frame);
            }
            if (parentMatrix)
                TestMatrix(parentMatrix);
        }
        effect.mp_fxSystem = FxManager_c_CreateFxSystem(
            g_fxMan, effect.m_cEffectName, &matrix, parentMatrix,
            true);
    }
    for (int32 i = 0; i < ms_numAttachObjectToBones; ++i) {
        CObject* parent =
            ms_pCutsceneObjects[ms_iAttachObjectToBone[i][0]];
        CObject* child =
            ms_pCutsceneObjects[ms_iAttachObjectToBone[i][1]];
        RpHAnimHierarchy* hierarchy =
            GetAnimHierarchyFromSkinClump(EntityClump(parent));
        At<CObject*>(child, 0x200) = parent;
        At<int32>(child, 0x1F8) = RpHAnimIDGetIndex(
            hierarchy, ms_iAttachObjectToBone[i][2]);
    }
}

namespace {
// Temp col model for special models 300..319 (0x38 stride).
uint8* CutObjColModel(int32 modelId) {
    return CTempColModels_ms_colModelCutObj + (modelId - 300) * 0x38;
}
void SetColModelBox(uint8* colModel, float radius) {
    At<float>(colModel, 0x24) = radius;
    At<CVector>(colModel, 0x00) = CVector(-radius, -radius, -radius);
    At<CVector>(colModel, 0x0C) = CVector(radius, radius, radius);
}
} // namespace

CObject* CCutsceneMgr::CreateCutsceneObject(int32 modelId) {
    // 0x54FA50
    CStreaming_ImGonnaUseStreamingMemory();
    if (modelId >= 300 && modelId <= 319) {
        uint8* colModel = CutObjColModel(modelId);
        void* modelInfo = CModelInfo_ms_modelInfoPtrs[modelId];
        CBaseModelInfo_SetColModel(modelInfo, colModel, false);
        At<int32>(colModel, 0x24) = 0;
        float radius = 0.0f;
        RpClumpForAllAtomics(At<RpClump*>(modelInfo, 0x40),
                             CalculateBoundingSphereRadiusCB,
                             &radius);
        if (radius > 20.0f)
            radius = 20.0f;
        SetColModelBox(colModel, radius);
    }
    void* object = CObject_operator_new(0x220);
    CCutsceneObject_ctor(object);
    // Virtual SetModelIndex at vtable+0x30 (TERAMATI).
    using SetModelIndexFn = void (*)(void*, int32);
    SetModelIndexFn setModelIndex =
        At<SetModelIndexFn>(*static_cast<void**>(object), 0x30);
    setModelIndex(object, modelId);
    ms_pCutsceneObjects[ms_numCutsceneObjs] =
        static_cast<CObject*>(object);
    ++ms_numCutsceneObjs;
    CStreaming_IHaveUsedStreamingMemory();
    return static_cast<CObject*>(object);
}

void CCutsceneMgr::SetCutsceneAnim(const char* animName,
                                   CObject* object) { // 0x54FB68
    CAnimBlendStaticAssociation* staticAssoc =
        ms_cutsceneAssociations.GetAnimation(animName);
    if (!staticAssoc)
        return;
    CAnimBlendHierarchy* hierarchy =
        staticAssoc->m_pAnimBlendHierarchy;
    if (!hierarchy->IsUncompressed())
        hierarchy->SetRunCompressed(true);
    CStreaming_ImGonnaUseStreamingMemory();
    CAnimBlendAssociation* assoc =
        ms_cutsceneAssociations.CopyAnimation(animName);
    CStreaming_IHaveUsedStreamingMemory();
    assoc->SetCurrentTime(0.0f);
    assoc->m_bitsFlag = static_cast<uint16>(
        (assoc->m_bitsFlag & 0xFFBE) | 0x40);
    // Insert at the head of the clump association list.
    CAnimBlendClumpData* clumpData =
        At<CAnimBlendClumpData*>(EntityClump(object), ClumpOffset);
    ListLink* link = &assoc->m_list;
    link->pNext = clumpData->GetList()->pNext;
    if (link->pNext)
        link->pNext->pPrev = link;
    link->pPrev = clumpData->GetList();
    clumpData->GetList()->pNext = link;
    if (assoc->m_pAnimBlendHierarchy->IsRunningCompressed())
        clumpData->GetFrameDataArray()[0].Flags |= 0x40;
}

void CCutsceneMgr::AttachObjectToBone(CObject* object,
                                      CObject* parent,
                                      int32 boneId) { // 0x54FC34
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(EntityClump(parent));
    At<CObject*>(object, 0x200) = parent;
    At<int32>(object, 0x1F8) = RpHAnimIDGetIndex(hierarchy, boneId);
}

void CCutsceneMgr::LoadCutsceneData_overlay(const char* name) {
    // 0x54FC7C
    CTimer::Suspend();
    ms_cutsceneProcessing = true;
    ms_wasCutsceneSkipped = false;
    CStreaming_RemoveCurrentZonesModels();
    At<int32>(ms_pCutsceneDir, 0x0C) = 0;
    CDirectory_ReadDirFile(ms_pCutsceneDir, "ANIM\\CUTS.IMG");
    CStreaming_RemoveUnusedModelsInLoadedList();
    CGame_DrasticTidyUpMemory(true);
    std::strcpy(ms_cutsceneName, name);
    LoadCutsceneData_preload();
    CTimer::Resume();
}

void CCutsceneMgr::DeleteCutsceneData_overlay() { // 0x54FCF8
    if (ms_cutsceneLoadStatus == 0)
        return;
    CTimer::Suspend();
    CPopulation_PedDensityMultiplier = m_fPrevPedDensity;
    CCarCtrl_CarDensityMultiplier = m_fPrevCarDensity;
    if (m_PrevExtraColourOn)
        CTimeCycle_StartExtraColour(m_PrevExtraColour, false);
    else
        CTimeCycle_StopExtraColour(false);
    for (int32 i = 0; i < ms_iNumHiddenEntities; ++i) {
        if (ms_pHiddenEntities[i]) {
            CEntity_CleanUpOldReference(ms_pHiddenEntities[i],
                                        &ms_pHiddenEntities[i]);
            EntityFlags(ms_pHiddenEntities[i]) |= 0x80;
        }
    }
    ms_iNumHiddenEntities = 0;
    for (int32 i = 0; i < ms_iNumParticleEffects; ++i) {
        if (ms_pParticleEffects[i].mp_fxSystem)
            FxManager_c_DestroyFxSystem(
                g_fxMan, ms_pParticleEffects[i].mp_fxSystem);
        ms_pParticleEffects[i].mp_fxSystem = nullptr;
    }
    ms_iNumParticleEffects = 0;
    CMessages_ClearMessages(0);
    CRubbish_SetVisibility(true);
    ms_cutsceneProcessing = false;
    ms_useLodMultiplier = false;
    ms_useCutsceneShadows = true;
    // Reverse delete; the original leaves ms_numCutsceneObjs at
    // -1 after the loop, then stores 0 (quirk, kept literal).
    int32 numObjs = ms_numCutsceneObjs;
    ms_numCutsceneObjs = numObjs - 1;
    while (numObjs != 0) {
        CObject* object = ms_pCutsceneObjects[ms_numCutsceneObjs];
        CWorld_Remove(reinterpret_cast<CEntity*>(object));
        using VFn = void (*)(void*);
        VFn slot9 = At<VFn>(*reinterpret_cast<void**>(object), 0x48);
        slot9(object);
        if (ms_pCutsceneObjects[ms_numCutsceneObjs]) {
            VFn deletingDtor =
                At<VFn>(*reinterpret_cast<void**>(object), 0x08);
            deletingDtor(object);
        }
        numObjs = ms_numCutsceneObjs;
        ms_pCutsceneObjects[numObjs] = nullptr;
        ms_numCutsceneObjs = numObjs - 1;
    }
    ms_numCutsceneObjs = 0;
    if (ms_animLoaded)
        CAnimManager::RemoveLastAnimFile();
    ms_animLoaded = false;
    ms_cutsceneAssociations.DestroyAssociations();
    ms_aUncompressedCutsceneAnims[0][0] = '\0';
    ms_numUncompressedCutsceneAnims = 0;
    if (bCameraAvailable) {
        CCamera_RestoreWithJumpCut(TheCamera);
        CCamera_SetWideScreenOff(TheCamera);
        CCamera_DeleteCutSceneCamDataMemory(TheCamera);
    }
    CIplStore_ClearIplsNeededAtPosn();
    ms_cutsceneLoadStatus = 0;
    ms_running = false;
    void* player = FindPlayerPed(-1);
    EntityFlags(player) |= 0x80;
    void* pad = CPad_GetPad(0);
    At<uint16>(pad, 0x110) =
        static_cast<uint16>(At<uint16>(pad, 0x110) & 0xFF7F);
    CPlayerInfo_MakePlayerSafe(PlayerInfo(), false, 10000.0f);
    if (!IsFinale()) {
        CAudioEngine_StopCutsceneTrack(AudioEngine, true);
        CAudioEngine_EnableEffectsLoading(AudioEngine);
        CAEPedSpeechAudioEntity_EnableAllPedSpeech();
    }
    CStreaming_ms_disableStreaming = false;
    CWorld_bProcessCutsceneOnly = false;
    if (bCameraAvailable)
        CGame_DrasticTidyUpMemory(
            CCamera_GetScreenFadeStatus(TheCamera) == 2);
    CPad_Clear(CPad_GetPad(0), false, false);
    for (int32 i = 0; i < ms_numLoadObjectNames; ++i)
        if (!CScriptResourceManager_HasResourceBeenRequested(
                CTheScripts_ScriptResourceManager, ms_iModelIndex[i],
                2))
            CStreaming_SetMissionDoesntRequireModel(
                ms_iModelIndex[i]);
    CStreaming_SetMissionDoesntRequireModel(1);
    CVector coords = FindPlayerCoords(-1);
    CStreaming_StreamZoneModels(coords);
    CTimer::Resume();
    CStreaming_ForceLayerToRead(1);
}

RpAtomic* CalculateBoundingSphereRadiusCB(RpAtomic* atomic,
                                          void* data) { // 0x5500D8
    // Interpolated sphere: centre +0x38, radius +0x44, flags
    // +0x78 (bit 1 = needs resync). The resync test runs twice
    // (quirk TERAMATI).
    if (At<uint32>(atomic, 0x78) & 0x02)
        _rpAtomicResyncInterpolatedSphere(atomic);
    float atomicRadius = At<float>(atomic, 0x44);
    if (At<uint32>(atomic, 0x78) & 0x02)
        _rpAtomicResyncInterpolatedSphere(atomic);
    RwV3d centre = At<RwV3d>(atomic, 0x38);
    // Transform up the frame chain, excluding the root frame.
    for (RwFrame* frame = At<RwFrame*>(atomic, 0x08); At<RwFrame*>(frame, 0x08);
         frame = At<RwFrame*>(frame, 0x08))
        RwV3dTransformPoints(&centre, &centre, 1, &frame->modelling);
    float radius = atomicRadius + RwV3dLength(&centre);
    float* outRadius = static_cast<float*>(data);
    if (radius > *outRadius)
        *outRadius = radius;
    return atomic;
}

void UpdateCutsceneObjectBoundingBox(RpClump* clump,
                                     int32 modelId) { // 0x550190
    uint8* colModel = CutObjColModel(modelId); // unchecked (quirk)
    float oldRadius = At<float>(colModel, 0x24);
    float radius = oldRadius;
    RpClumpForAllAtomics(clump, CalculateBoundingSphereRadiusCB,
                         &radius);
    float cap = std::fmax(oldRadius, 20.0f);
    if (radius > cap)
        radius = cap;
    SetColModelBox(colModel, radius);
}

CObject* CCutsceneMgr::AddCutsceneHead(CObject*, int32) {
    return nullptr; // 0x55022C stub (quirk)
}

void CCutsceneMgr::SetCutsceneAnimToLoop(const char* animName) {
    // 0x550234; no null check (quirk).
    CAnimBlendStaticAssociation* assoc =
        ms_cutsceneAssociations.GetAnimation(animName);
    assoc->m_bitsFlag = static_cast<uint16>(assoc->m_bitsFlag | 0x02);
}

void CCutsceneMgr::SetHeadAnim(const char*, CObject*) {
    // 0x550264 empty stub (quirk).
}

void CCutsceneMgr::AttachObjectToFrame(CObject* object,
                                       CEntity* parent,
                                       const char* frameName) {
    // 0x550268
    AnimBlendFrameData* frameData =
        RpAnimBlendClumpFindFrame(EntityClump(parent), frameName);
    At<RwFrame*>(object, 0x1F8) = frameData->pFrame;
    At<void*>(object, 0x200) = nullptr;
}

void CCutsceneMgr::AttachObjectToParent(CObject* object,
                                        CEntity* parent) {
    // 0x55029C
    At<RwFrame*>(object, 0x1F8) = EntityClump(parent)->frame;
    At<void*>(object, 0x200) = nullptr;
}

void CCutsceneMgr::StartCutscene() { // 0x5502AC
    ms_cutscenePlayStatus = 1;
    if (!bCameraAvailable)
        return;
    CCamera_SetCamCutSceneOffSet(TheCamera, ms_cutsceneOffset);
    CCamera_TakeControlWithSpline(TheCamera, 2);
    CCamera_SetWideScreenOn(TheCamera);
    CHud_SetHelpMessage(nullptr, nullptr, true, false, false, 0);
    // Camera position: matrix+0x30, or the embedded matrix at
    // +0x08 when no matrix is set (TERAMATI offset arithmetic).
    void* matrix = At<void*>(TheCamera, 0x18);
    const CVector* pos =
        matrix ? &At<CVector>(matrix, 0x30)
               : reinterpret_cast<const CVector*>(TheCamera + 0x08);
    CPlantMgr_PreUpdateOnceForNewCameraPos(*pos);
}

void CCutsceneMgr::SetupCutsceneToStart() { // 0x550340
    ms_cutsceneOffset.z += 1.0f;
    for (int32 i = ms_numCutsceneObjs - 1; i >= 0; --i) {
        CObject* object = ms_pCutsceneObjects[i];
        CAnimBlendAssociation* assoc =
            RpAnimBlendClumpGetFirstAssociation(EntityClump(object));
        if (assoc && At<void*>(object, 0x1F8) != nullptr) {
            // Attached object: only clear the 0x40 flag.
            assoc->m_bitsFlag =
                static_cast<uint16>(assoc->m_bitsFlag & ~0x40);
        } else {
            CVector pos = ms_cutsceneOffset;
            if (assoc) {
                // Root translation of the first keyframe.
                CAnimBlendHierarchy* hierarchy =
                    assoc->m_pAnimBlendHierarchy;
                uint8* keyFrames = At<uint8*>(
                    At<CAnimBlendSequence*>(hierarchy, 0x08), 0x08);
                if (!hierarchy->IsUncompressed()) {
                    pos.x += At<int16>(keyFrames, 0x0A) *
                             0.0009765625f;
                    pos.y += At<int16>(keyFrames, 0x0C) *
                             0.0009765625f;
                    pos.z += At<int16>(keyFrames, 0x0E) *
                             0.0009765625f;
                } else {
                    pos.x += At<float>(keyFrames, 0x14);
                    pos.y += At<float>(keyFrames, 0x18);
                    pos.z += At<float>(keyFrames, 0x1C);
                }
            }
            SetEntityPosition(object, pos);
            At<CVector>(object, 0x208) = pos;
            if (assoc)
                assoc->m_bitsFlag =
                    static_cast<uint16>(assoc->m_bitsFlag | 0x01);
        }
        CWorld_Add(reinterpret_cast<CEntity*>(object));
        if (At<uint8>(EntityClump(object), 0x00) == 2)
            CEntity_UpdateRpHAnim(reinterpret_cast<CEntity*>(object));
    }
    CTimer::Update();
    CTimer::Update();
    ms_cutsceneTimer = 0.0f;
    ms_running = true;
}

void CCutsceneMgr::Update_overlay() { // 0x550520
    CIplStore_AddIplsNeededAtPosn(ms_cutsceneOffset);
    if (ms_cutsceneLoadStatus == 1) {
        CTimer::Suspend();
        OS_TimeMS(); // result discarded (quirk)
        LoadCutsceneData_loading();
        CTimer::Resume();
        return;
    }
    if (ms_cutsceneLoadStatus != 2)
        return;
    if (ms_cutscenePlayStatus == 1) {
        SetupCutsceneToStart();
        HideRequestedObjects();
        if (!IsFinale()) {
            CAudioEngine_DisableEffectsLoading(AudioEngine);
            CAEPedSpeechAudioEntity_DisableAllPedSpeech();
            CAudioEngine_PlayPreloadedCutsceneTrack(AudioEngine);
        }
        ++ms_cutscenePlayStatus;
    } else if (ms_cutscenePlayStatus == 2 ||
               ms_cutscenePlayStatus == 3) {
        ++ms_cutscenePlayStatus;
    } else if (ms_cutscenePlayStatus == 4) {
        ms_cutscenePlayStatus = 0;
    }
    if (!ms_running)
        return;
    ms_cutsceneTimer += CTimer::ms_fTimeStepNonClipped / 50.0f;
    uint32 timeMs = FloatToUInt32(ms_cutsceneTimer * 1000.0f);
    for (int32 i = 0; i < ms_iNumParticleEffects; ++i) {
        CutscenePEffect& effect = ms_pParticleEffects[i];
        bool canPlay = true;
        if (effect.m_bPlaying) {
            if (effect.m_iDuration == -1 || !effect.mp_fxSystem ||
                static_cast<uint32>(effect.m_iStartTime +
                                    effect.m_iDuration) >= timeMs) {
                canPlay = false;
            } else {
                FxSystem_c_Stop(effect.mp_fxSystem);
                effect.m_bPlaying = false;
                effect.m_bPlayed = true;
            }
        }
        if (effect.mp_fxSystem && canPlay &&
            static_cast<uint32>(effect.m_iStartTime) <= timeMs &&
            !effect.m_bPlayed) {
            FxSystem_c_Play(effect.mp_fxSystem);
            effect.m_bPlaying = true;
        }
    }
    if (ms_currTextOutput < ms_numTextOutput &&
        static_cast<uint32>(ms_iTextStartTime[ms_currTextOutput]) <
            timeMs) {
        uint16* text =
            CText_Get(TheText, ms_cTextOutput[ms_currTextOutput]);
        CMessages_AddMessageJumpQ(
            ms_cTextOutput[ms_currTextOutput], text,
            static_cast<uint32>(ms_iTextDuration[ms_currTextOutput]),
            1, true);
        ++ms_currTextOutput;
    }
    for (int32 i = 0; i < ms_numCutsceneObjs; ++i) {
        CObject* object = ms_pCutsceneObjects[i];
        int32 modelId = At<int16>(object, 0x32);
        if (modelId >= 300 && modelId <= 319)
            UpdateCutsceneObjectBoundingBox(EntityClump(object),
                                            modelId);
    }
    if (!bCameraAvailable || IsFinale())
        return;
    uint8 camIndex = At<uint8>(TheCamera, 0x5F);
    uint16 camMode =
        At<uint16>(TheCamera + camIndex * 0x228, 0x186);
    if (camMode != 0x11 || ms_cutsceneLoadStatus != 2)
        return;
    if (timeMs + 1000 >
            CCamera_GetCutSceneFinishTime(TheCamera) &&
        !g_bCutSceneFinishing) {
        g_bCutSceneFinishing = true;
        CCamera_Fade(TheCamera, 1.0f, 0);
    }
    if (IsCutsceneSkipButtonBeingPressed()) {
        At<uint16>(CHud_m_BigMessage, 0x100) = 0;
        ms_wasCutsceneSkipped = true;
        FinishAndMakePlayerSafe();
    }
}

uint32 CCutsceneMgr::GetCutsceneTimeInMilleseconds() { // 0x55098C
    return FloatToUInt32(ms_cutsceneTimer * 1000.0f);
}

void CCutsceneMgr::SkipCutscene() { // 0x5509AC
    At<uint16>(CHud_m_BigMessage, 0x100) = 0;
    ms_wasCutsceneSkipped = true;
    FinishAndMakePlayerSafe();
}

void CCutsceneMgr::FinishCutscene() { // 0x550A60
    FinishAndMakePlayerSafe();
}

bool CCutsceneMgr::HasCutsceneFinished() { // 0x550AF8
    if (!bCameraAvailable)
        return true;
    return CCamera_GetPositionAlongSpline(TheCamera) == 1.0f;
}
