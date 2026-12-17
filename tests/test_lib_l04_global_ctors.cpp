// Host tests for L04 global constructors. All game/library
// externals are recording stubs defined in this file only;
// libc memset/malloc/rand are real. __cxa_atexit is interposed
// by a recording stub so registrations can be checked without
// running destructors at exit.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/library/global_ctors/L04GlobalCtors.h"

using namespace gtasa_lib_l04;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording log -------------------------------------------------
struct LogEntry {
    const char* name;
    void* arg;
    long extra;
};
static LogEntry g_log[262144];
static int g_logN = 0;
static void Log(const char* name, void* arg, long extra = 0) {
    if (g_logN < 262144) g_log[g_logN++] = {name, arg, extra};
}
static int Count(const char* name) {
    int n = 0;
    for (int i = 0; i < g_logN; ++i)
        if (std::strcmp(g_log[i].name, name) == 0) ++n;
    return n;
}
static LogEntry* Find(const char* name, int nth = 0) {
    for (int i = 0; i < g_logN; ++i)
        if (std::strcmp(g_log[i].name, name) == 0 && nth-- == 0)
            return &g_log[i];
    return nullptr;
}

// ---- __cxa_atexit / __dso_handle stubs -----------------------------
struct AtexitEntry {
    void (*fn)(void*);
    void* arg;
    void* dso;
};
static AtexitEntry g_atexit[4096];
static int g_atexitN = 0;
extern "C" void* __dso_handle; // provided by the CRT
extern "C" int __cxa_atexit(void (*fn)(void*), void* arg, void* dso) {
    if (g_atexitN < 4096) g_atexit[g_atexitN++] = {fn, arg, dso};
    return 0;
}
static int CountAtexit(void (*fn)(void*), void* arg) {
    int n = 0;
    for (int i = 0; i < g_atexitN; ++i)
        if (g_atexit[i].fn == fn && g_atexit[i].arg == arg) ++n;
    return n;
}

// ---- storage stubs (exact sizes from the header) -------------------

alignas(8) char stub_g_fx[168] asm("g_fx");
alignas(8) char stub_g_fxMan[280] asm("g_fxMan");
alignas(8) char stub_ms_informFriendsEvents[192] asm("_ZN24CInformFriendsEventQueue22ms_informFriendsEventsE");
alignas(8) char stub_ms_informGroupEvents[256] asm("_ZN22CInformGroupEventQueue20ms_informGroupEventsE");
alignas(8) char stub_gModelInfoAccelerator[32] asm("gModelInfoAccelerator");
alignas(8) char stub_ms_linkedUpgrades[124] asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");
alignas(8) char stub_ms_aAnimations[100000] asm("_ZN12CAnimManager14ms_aAnimationsE");
alignas(8) char stub_ms_aAnimBlocks[5760] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
alignas(8) char stub_ms_animCache[104] asm("_ZN12CAnimManager12ms_animCacheE");
alignas(8) char stub_AEAudioHardware[3480] asm("AEAudioHardware");
alignas(8) char stub_AESmoothFadeThread[2592] asm("AESmoothFadeThread");
alignas(8) char stub_AEStreamTransformer[16] asm("AEStreamTransformer");
alignas(8) char stub_AESoundManager[39648] asm("AESoundManager");
alignas(8) char stub_m_sRainSoundL[200] asm("_ZN21CAEWeatherAudioEntity13m_sRainSoundLE");
alignas(8) char stub_m_sRainSoundR[200] asm("_ZN21CAEWeatherAudioEntity13m_sRainSoundRE");
alignas(8) char stub_AudioEngine[12112] asm("AudioEngine");
alignas(8) char stub_gHandShaker[960] asm("gHandShaker");
alignas(8) char stub_currentPad[8] asm("currentPad");
alignas(8) char stub_TheCamera[3504] asm("TheCamera");
alignas(8) char stub_gIdleCam[168] asm("gIdleCam");
alignas(8) char stub_vecWheelCamBoatOffset[12] asm("vecWheelCamBoatOffset");
alignas(8) char stub_vecWheelCamBoatOffsetAlt[12] asm("vecWheelCamBoatOffsetAlt");
alignas(8) char stub_LookatOffset[12] asm("LookatOffset");
alignas(8) char stub_StoreMatrixForMirror[80] asm("StoreMatrixForMirror");
alignas(8) char stub_gpCamColVars[8] asm("gpCamColVars");
alignas(8) char stub_gHCM[156] asm("gHCM");
alignas(8) char stub_ControlsManager[20452] asm("ControlsManager");
alignas(8) char stub_gFireManager[3368] asm("gFireManager");
alignas(8) char stub_g_LoadMonitor[688] asm("g_LoadMonitor");
alignas(8) char stub_vecMouseDelta[8] asm("_ZN4CPad13vecMouseDeltaE");
alignas(8) char stub_vecLastMouse[8] asm("_ZN4CPad12vecLastMouseE");
alignas(8) char stub_PCTempMouseControllerState[20] asm("_ZN4CPad26PCTempMouseControllerStateE");
alignas(8) char stub_NewMouseControllerState[20] asm("_ZN4CPad23NewMouseControllerStateE");
alignas(8) char stub_OldMouseControllerState[20] asm("_ZN4CPad23OldMouseControllerStateE");
alignas(8) char stub_Pads[688] asm("Pads");
alignas(8) char stub_gDummyMatrix[80] asm("gDummyMatrix");
alignas(8) char stub_gMatrixList[632] asm("gMatrixList");
alignas(8) char stub_m_CurrentColours[220] asm("_ZN10CTimeCycle16m_CurrentColoursE");
alignas(8) char stub_m_vRedGrade[2944] asm("_ZN10CTimeCycle11m_vRedGradeE");
alignas(8) char stub_m_vGreenGrade[2944] asm("_ZN10CTimeCycle13m_vGreenGradeE");
alignas(8) char stub_m_vBlueGrade[2944] asm("_ZN10CTimeCycle12m_vBlueGradeE");
alignas(8) char stub_m_BelowHorizonGrey[4] asm("_ZN10CTimeCycle18m_BelowHorizonGreyE");
alignas(8) char stub_m_snTimeInMilliseconds[4] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
alignas(8) char stub_Players[944] asm("_ZN6CWorld7PlayersE");
alignas(8) char stub_SnookerTableMax[12] asm("_ZN6CWorld15SnookerTableMaxE");
alignas(8) char stub_SnookerTableMin[12] asm("_ZN6CWorld15SnookerTableMinE");
alignas(8) char stub_ms_aSectors[230400] asm("_ZN6CWorld11ms_aSectorsE");
alignas(8) char stub_ms_aRepeatSectors[6144] asm("_ZN6CWorld17ms_aRepeatSectorsE");
alignas(8) char stub_ms_aLodPtrLists[7200] asm("_ZN6CWorld15ms_aLodPtrListsE");
alignas(8) char stub_ms_listMovingEntityPtrs[8] asm("_ZN6CWorld23ms_listMovingEntityPtrsE");
alignas(8) char stub_ms_listObjectsWithControlCode[8] asm("_ZN6CWorld29ms_listObjectsWithControlCodeE");
alignas(8) char stub_CloudColor[4] asm("CloudColor");
alignas(8) char stub_FrontEndMenuManager[7008] asm("FrontEndMenuManager");
alignas(8) char stub_HudSprites[48] asm("_ZN4CHud7SpritesE");
alignas(8) char stub_HudColour[64] asm("HudColour");
alignas(8) char stub_m_aSplashes[16] asm("_ZN14CLoadingScreen11m_aSplashesE");
alignas(8) char stub_circleTex[8] asm("circleTex");
alignas(8) char stub_m_radarRect[16] asm("_ZN6CRadar11m_radarRectE");
alignas(8) char stub_RadarBlipSprites[512] asm("_ZN6CRadar16RadarBlipSpritesE");
alignas(8) char stub_g_furnitureMan[16624] asm("g_furnitureMan");
alignas(8) char stub_g_subGroupStore[7168] asm("g_subGroupStore");
alignas(8) char stub_g_furnitureStore[8192] asm("g_furnitureStore");
alignas(8) char stub_g_interiorMan[21312] asm("g_interiorMan");
alignas(8) char stub_g_breakMan[2560] asm("g_breakMan");
alignas(8) char stub_g_procObjMan[31776] asm("g_procObjMan");
alignas(8) char stub_gCamColVars[672] asm("gCamColVars");
alignas(8) char stub_gCurCamColVars[1] asm("gCurCamColVars");

// ---- vtable stubs --------------------------------------------------
alignas(8) extern const char stub_vtable_CAtomicModelInfo[0x20] asm("_ZTV16CAtomicModelInfo") = {};
alignas(8) extern const char stub_vtable_CDamageAtomicModelInfo[0x20] asm("_ZTV22CDamageAtomicModelInfo") = {};
alignas(8) extern const char stub_vtable_CLodAtomicModelInfo[0x20] asm("_ZTV19CLodAtomicModelInfo") = {};
alignas(8) extern const char stub_vtable_CTimeModelInfo[0x20] asm("_ZTV14CTimeModelInfo") = {};
alignas(8) extern const char stub_vtable_CLodTimeModelInfo[0x20] asm("_ZTV17CLodTimeModelInfo") = {};
alignas(8) extern const char stub_vtable_CWeaponModelInfo[0x20] asm("_ZTV16CWeaponModelInfo") = {};
alignas(8) extern const char stub_vtable_CClumpModelInfo[0x20] asm("_ZTV15CClumpModelInfo") = {};
alignas(8) extern const char stub_vtable_CPedModelInfo[0x20] asm("_ZTV13CPedModelInfo") = {};
alignas(8) extern const char stub_vtable_CAEFrontendAudioEntity[0x20] asm("_ZTV22CAEFrontendAudioEntity") = {};
alignas(8) extern const char stub_vtable_CAETwinLoopSoundEntity[0x20] asm("_ZTV22CAETwinLoopSoundEntity") = {};
alignas(8) extern const char stub_vtable_CAEScriptAudioEntity[0x20] asm("_ZTV20CAEScriptAudioEntity") = {};
alignas(8) extern const char stub_vtable_CAEDoorAudioEntity[0x20] asm("_ZTV18CAEDoorAudioEntity") = {};
alignas(8) extern const char stub_vtable_CAEExplosionAudioEntity[0x20] asm("_ZTV23CAEExplosionAudioEntity") = {};
alignas(8) extern const char stub_vtable_CAECollisionAudioEntity[0x20] asm("_ZTV23CAECollisionAudioEntity") = {};

// ---- function stubs ------------------------------------------------
void stub_CRGBA_ctor(void* self, std::uint8_t r, std::uint8_t g,
                         std::uint8_t b, std::uint8_t a) asm("_ZN5CRGBAC1Ehhhh");
void stub_CRGBA_ctor(void* self, std::uint8_t r, std::uint8_t g,
                         std::uint8_t b, std::uint8_t a) {
    Log("CRGBA_ctor", self, (r << 24) | (g << 16) | (b << 8) | a);
    auto* p = static_cast<std::uint8_t*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
}
void stub_List_c_ctor(void* self) asm("_ZN6List_cC1Ev");
void stub_List_c_ctor(void* self) { Log("List_c_ctor", self); }
void stub_List_c_dtor(void* self) asm("_ZN6List_cD1Ev");
void stub_List_c_dtor(void* self) { Log("List_c_dtor", self); }
void stub_ListItem_c_ctor(void* self) asm("_ZN10ListItem_cC2Ev");
void stub_ListItem_c_ctor(void* self) { Log("ListItem_c_ctor", self); }
void stub_ListItem_c_dtor(void* self) asm("_ZN10ListItem_cD2Ev");
void stub_ListItem_c_dtor(void* self) { Log("ListItem_c_dtor", self); }
void stub_FxSphere_c_ctor(void* self) asm("_ZN10FxSphere_cC1Ev");
void stub_FxSphere_c_ctor(void* self) { Log("FxSphere_c_ctor", self); }
void stub_FxMemoryPool_c_ctor(void* self) asm("_ZN14FxMemoryPool_cC1Ev");
void stub_FxMemoryPool_c_ctor(void* self) { Log("FxMemoryPool_c_ctor", self); }
void stub_Fx_c_dtor(void* self) asm("_ZN4Fx_cD2Ev");
void stub_Fx_c_dtor(void* self) { Log("Fx_c_dtor", self); }
void stub_FxManager_c_dtor(void* self) asm("_ZN11FxManager_cD2Ev");
void stub_FxManager_c_dtor(void* self) { Log("FxManager_c_dtor", self); }
void stub_CBaseModelInfo_ctor(void* self) asm("_ZN14CBaseModelInfoC2Ev");
void stub_CBaseModelInfo_ctor(void* self) { Log("CBaseModelInfo_ctor", self); }
void stub_CVehicleModelInfo_ctor(void* self) asm("_ZN17CVehicleModelInfoC1Ev");
void stub_CVehicleModelInfo_ctor(void* self) { Log("CVehicleModelInfo_ctor", self); }
void stub_CAnimBlendHierarchy_ctor(void* self) asm("_ZN19CAnimBlendHierarchyC1Ev");
void stub_CAnimBlendHierarchy_ctor(void* self) { Log("CAnimBlendHierarchy_ctor", self); }
void stub_CAnimBlendHierarchy_dtor(void* self) asm("_ZN19CAnimBlendHierarchyD1Ev");
void stub_CAnimBlendHierarchy_dtor(void* self) { Log("CAnimBlendHierarchy_dtor", self); }
void stub_CAEStreamThread_ctor(void* self) asm("_ZN15CAEStreamThreadC1Ev");
void stub_CAEStreamThread_ctor(void* self) { Log("CAEStreamThread_ctor", self); }
void stub_CAESmoothFadeThread_ctor(void* self) asm("_ZN19CAESmoothFadeThreadC1Ev");
void stub_CAESmoothFadeThread_ctor(void* self) { Log("CAESmoothFadeThread_ctor", self); }
void stub_CAESmoothFadeThread_dtor(void* self) asm("_ZN19CAESmoothFadeThreadD1Ev");
void stub_CAESmoothFadeThread_dtor(void* self) { Log("CAESmoothFadeThread_dtor", self); }
void stub_CAEAudioHardware_dtor(void* self) asm("_ZN16CAEAudioHardwareD2Ev");
void stub_CAEAudioHardware_dtor(void* self) { Log("CAEAudioHardware_dtor", self); }
void stub_CAEStreamTransformer_Initialise(void* self) asm("_ZN20CAEStreamTransformer10InitialiseEv");
void stub_CAEStreamTransformer_Initialise(void* self) { Log("CAEStreamTransformer_Initialise", self); }
void stub_CAESoundManager_dtor(void* self) asm("_ZN15CAESoundManagerD2Ev");
void stub_CAESoundManager_dtor(void* self) { Log("CAESoundManager_dtor", self); }
void stub_CAETwinLoopSoundEntity_dtor(void* self) asm("_ZN22CAETwinLoopSoundEntityD1Ev");
void stub_CAETwinLoopSoundEntity_dtor(void* self) { Log("CAETwinLoopSoundEntity_dtor", self); }
void stub_CAEPedlessSpeechAudioEntity_ctor(void* self) asm("_ZN27CAEPedlessSpeechAudioEntityC1Ev");
void stub_CAEPedlessSpeechAudioEntity_ctor(void* self) { Log("CAEPedlessSpeechAudioEntity_ctor", self); }
void stub_CAudioEngine_dtor(void* self) asm("_ZN12CAudioEngineD2Ev");
void stub_CAudioEngine_dtor(void* self) { Log("CAudioEngine_dtor", self); }
void stub_CCamera_ctor(void* self) asm("_ZN7CCameraC2Ev");
void stub_CCamera_ctor(void* self) { Log("CCamera_ctor", self); }
void stub_CCamera_dtor(void* self) asm("_ZN7CCameraD2Ev");
void stub_CCamera_dtor(void* self) { Log("CCamera_dtor", self); }
void stub_CMatrix_SetScale(void* self, float s) asm("_ZN7CMatrix8SetScaleEf");
void stub_CMatrix_SetScale(void* self, float s) {
    std::uint32_t bits; std::memcpy(&bits, &s, 4);
    Log("CMatrix_SetScale", self, static_cast<long>(bits));
}
void stub_CMatrix_dtor(void* self) asm("_ZN7CMatrixD1Ev");
void stub_CMatrix_dtor(void* self) { Log("CMatrix_dtor", self); }
void stub_CMatrixLinkList_dtor(void* self) asm("_ZN15CMatrixLinkListD2Ev");
void stub_CMatrixLinkList_dtor(void* self) { Log("CMatrixLinkList_dtor", self); }
void stub_CControllerConfigManager_MakeControllerActionsBlank(void* self) asm("_ZN24CControllerConfigManager26MakeControllerActionsBlankEv");
void stub_CControllerConfigManager_MakeControllerActionsBlank(void* self) { Log("CControllerConfigManager_MakeControllerActionsBlank", self); }
void stub_CControllerConfigManager_InitDefaultControlConfiguration(void* self) asm("_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv");
void stub_CControllerConfigManager_InitDefaultControlConfiguration(void* self) { Log("CControllerConfigManager_InitDefaultControlConfiguration", self); }
void stub_CControllerConfigManager_InitialiseControllerActionNameArray(void* self) asm("_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv");
void stub_CControllerConfigManager_InitialiseControllerActionNameArray(void* self) { Log("CControllerConfigManager_InitialiseControllerActionNameArray", self); }
void stub_CFireManager_dtor(void* self) asm("_ZN12CFireManagerD2Ev");
void stub_CFireManager_dtor(void* self) { Log("CFireManager_dtor", self); }
void stub_CPlayerInfo_ctor(void* self) asm("_ZN11CPlayerInfoC1Ev");
void stub_CPlayerInfo_ctor(void* self) { Log("CPlayerInfo_ctor", self); }
void stub_CPlayerPedData_dtor(void* self) asm("_ZN14CPlayerPedDataD1Ev");
void stub_CPlayerPedData_dtor(void* self) { Log("CPlayerPedData_dtor", self); }
void stub_CEntity_CleanUpOldReference(void* self, void** ref) asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void stub_CEntity_CleanUpOldReference(void* self, void** ref) {
    Log("CEntity_CleanUpOldReference", self, static_cast<long>(reinterpret_cast<char*>(ref) -
                                          static_cast<char*>(self)));
}
void stub_CPtrListDoubleLink_Flush(void* self) asm("_ZN18CPtrListDoubleLink5FlushEv");
void stub_CPtrListDoubleLink_Flush(void* self) { Log("CPtrListDoubleLink_Flush", self); }
void stub_CPtrListSingleLink_Flush(void* self) asm("_ZN18CPtrListSingleLink5FlushEv");
void stub_CPtrListSingleLink_Flush(void* self) { Log("CPtrListSingleLink_Flush", self); }
void stub_CPtrListDoubleLink_dtor(void* self) asm("_ZN18CPtrListDoubleLinkD2Ev");
void stub_CPtrListDoubleLink_dtor(void* self) { Log("CPtrListDoubleLink_dtor", self); }
void stub_CMenuManager_ctor(void* self) asm("_ZN12CMenuManagerC2Ev");
void stub_CMenuManager_ctor(void* self) { Log("CMenuManager_ctor", self); }
void stub_CMenuManager_dtor(void* self) asm("_ZN12CMenuManagerD2Ev");
void stub_CMenuManager_dtor(void* self) { Log("CMenuManager_dtor", self); }
void stub_CSprite2d_ctor(void* self) asm("_ZN9CSprite2dC1Ev");
void stub_CSprite2d_ctor(void* self) { Log("CSprite2d_ctor", self); }
void stub_CSprite2d_dtor(void* self) asm("_ZN9CSprite2dD1Ev");
void stub_CSprite2d_dtor(void* self) { Log("CSprite2d_dtor", self); }
void stub_CHudColours_dtor(void* self) asm("_ZN11CHudColoursD2Ev");
void stub_CHudColours_dtor(void* self) { Log("CHudColours_dtor", self); }
void stub_FurnitureManager_c_ctor(void* self) asm("_ZN18FurnitureManager_cC2Ev");
void stub_FurnitureManager_c_ctor(void* self) { Log("FurnitureManager_c_ctor", self); }
void stub_FurnitureManager_c_dtor(void* self) asm("_ZN18FurnitureManager_cD2Ev");
void stub_FurnitureManager_c_dtor(void* self) { Log("FurnitureManager_c_dtor", self); }
void stub_InteriorManager_c_ctor(void* self) asm("_ZN17InteriorManager_cC2Ev");
void stub_InteriorManager_c_ctor(void* self) { Log("InteriorManager_c_ctor", self); }
void stub_InteriorManager_c_dtor(void* self) asm("_ZN17InteriorManager_cD2Ev");
void stub_InteriorManager_c_dtor(void* self) { Log("InteriorManager_c_dtor", self); }
void stub_BreakManager_c_dtor(void* self) asm("_ZN14BreakManager_cD2Ev");
void stub_BreakManager_c_dtor(void* self) { Log("BreakManager_c_dtor", self); }
void stub_ProcObjectMan_c_dtor(void* self) asm("_ZN15ProcObjectMan_cD2Ev");
void stub_ProcObjectMan_c_dtor(void* self) { Log("ProcObjectMan_c_dtor", self); }
void stub_COctTreeBase_ctor(void* self) asm("_ZN12COctTreeBaseC1Ev");
void stub_COctTreeBase_ctor(void* self) { Log("COctTreeBase_ctor", self); }
void stub_COctTree_dtor(void* self) asm("_ZN8COctTreeD2Ev");
void stub_COctTree_dtor(void* self) { Log("COctTree_dtor", self); }
void stub_CDirectory_ctor(void* self) asm("_ZN10CDirectoryC1Ev");
void stub_CDirectory_ctor(void* self) { Log("CDirectory_ctor", self); }
void stub_CDirectory_dtor(void* self) asm("_ZN10CDirectoryD1Ev");
void stub_CDirectory_dtor(void* self) { Log("CDirectory_dtor", self); }
void stub_CPool_COctTree_dtor(void* self) asm("_ZN5CPoolI8COctTreeS0_ED2Ev");
void stub_CPool_COctTree_dtor(void* self) { Log("CPool_COctTree_dtor", self); }
void stub_CStore_CAtomicModelInfo_dtor(void* self) asm("_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev");
void stub_CStore_CAtomicModelInfo_dtor(void* self) { Log("CStore_CAtomicModelInfo_dtor", self); }
void stub_CStore_CDamageAtomicModelInfo_dtor(void* self) asm("_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev");
void stub_CStore_CDamageAtomicModelInfo_dtor(void* self) { Log("CStore_CDamageAtomicModelInfo_dtor", self); }
void stub_CStore_CLodAtomicModelInfo_dtor(void* self) asm("_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev");
void stub_CStore_CLodAtomicModelInfo_dtor(void* self) { Log("CStore_CLodAtomicModelInfo_dtor", self); }
void stub_CStore_CTimeModelInfo_dtor(void* self) asm("_ZN6CStoreI14CTimeModelInfoLi169EED2Ev");
void stub_CStore_CTimeModelInfo_dtor(void* self) { Log("CStore_CTimeModelInfo_dtor", self); }
void stub_CStore_CLodTimeModelInfo_dtor(void* self) asm("_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev");
void stub_CStore_CLodTimeModelInfo_dtor(void* self) { Log("CStore_CLodTimeModelInfo_dtor", self); }
void stub_CStore_CWeaponModelInfo_dtor(void* self) asm("_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev");
void stub_CStore_CWeaponModelInfo_dtor(void* self) { Log("CStore_CWeaponModelInfo_dtor", self); }
void stub_CStore_CClumpModelInfo_dtor(void* self) asm("_ZN6CStoreI15CClumpModelInfoLi92EED2Ev");
void stub_CStore_CClumpModelInfo_dtor(void* self) { Log("CStore_CClumpModelInfo_dtor", self); }
void stub_CStore_CVehicleModelInfo_dtor(void* self) asm("_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev");
void stub_CStore_CVehicleModelInfo_dtor(void* self) { Log("CStore_CVehicleModelInfo_dtor", self); }
void stub_CStore_CPedModelInfo_dtor(void* self) asm("_ZN6CStoreI13CPedModelInfoLi278EED2Ev");
void stub_CStore_CPedModelInfo_dtor(void* self) { Log("CStore_CPedModelInfo_dtor", self); }
static char g_fakePad[8];
void* stub_CPad_GetPad(int i) asm("_ZN4CPad6GetPadEi");
void* stub_CPad_GetPad(int i) { Log("CPad_GetPad", nullptr, i); return g_fakePad; }

// ---- helpers --------------------------------------------------------
static std::uint8_t U8(const void* p, std::size_t off) {
    return static_cast<const std::uint8_t*>(p)[off];
}
static std::uint16_t U16(const void* p, std::size_t off) {
    std::uint16_t v;
    std::memcpy(&v, static_cast<const char*>(p) + off, 2);
    return v;
}
static std::uint32_t U32(const void* p, std::size_t off) {
    std::uint32_t v;
    std::memcpy(&v, static_cast<const char*>(p) + off, 4);
    return v;
}
static std::uint64_t U64(const void* p, std::size_t off) {
    std::uint64_t v;
    std::memcpy(&v, static_cast<const char*>(p) + off, 8);
    return v;
}
static void* Ptr(const void* p, std::size_t off) {
    void* v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof(v));
    return v;
}
static float F32(const void* p, std::size_t off) {
    float v;
    std::memcpy(&v, static_cast<const char*>(p) + off, 4);
    return v;
}
template <std::size_t N>
static void Fill(Storage<N>& s, int byte) {
    std::memset(s.bytes, byte, N);
}
static bool AllBytes(const void* p, std::size_t off, std::size_t n,
                     int byte) {
    const auto* c = static_cast<const std::uint8_t*>(p) + off;
    for (std::size_t i = 0; i < n; ++i)
        if (c[i] != byte) return false;
    return true;
}

int main() {
    // Poison storage so zeroing (and untouched bytes) are visible.
    Fill(g_fx, 0xAA); Fill(g_fxMan, 0xAA);
    Fill(ms_informFriendsEvents, 0xAA); Fill(ms_informGroupEvents, 0xAA);
    Fill(gModelInfoAccelerator, 0xAA); Fill(ms_linkedUpgrades, 0xAA);
    Fill(ms_aAnimBlocks, 0xAA); Fill(ms_animCache, 0xAA);
    Fill(AEAudioHardware, 0xAA); Fill(AESoundManager, 0xAA);
    Fill(m_sRainSoundL, 0xAA); Fill(m_sRainSoundR, 0xAA);
    Fill(AudioEngine, 0xAA); Fill(gHandShaker, 0xAA);
    Fill(gIdleCam, 0xAA); Fill(gHCM, 0xAA);
    Fill(ControlsManager, 0xAA); Fill(gFireManager, 0xAA);
    Fill(g_LoadMonitor, 0xAA); Fill(Pads, 0xAA);
    Fill(gDummyMatrix, 0xAA); Fill(gMatrixList, 0xAA);
    Fill(m_CurrentColours, 0xAA); Fill(m_vRedGrade, 0xAA);
    Fill(m_vGreenGrade, 0xAA); Fill(m_vBlueGrade, 0xAA);
    Fill(SnookerTableMax, 0xAA); Fill(SnookerTableMin, 0xAA);
    Fill(ms_aSectors, 0xAA); Fill(ms_aRepeatSectors, 0xAA);
    Fill(ms_aLodPtrLists, 0xAA); Fill(HudColour, 0xAA);
    Fill(m_radarRect, 0xAA); Fill(g_breakMan, 0xAA);
    Fill(ms_atomicModelStore, 0xAA); Fill(ms_timeModelStore, 0xAA);
    Fill(ms_pedModelStore, 0xAA); Fill(ms_2dEffectStore, 0xAA);
    Fill(gOldClothesState, 0xAA); Fill(gOctTreePool, 0xAA);
    Fill(gCamColVars, 0xBB);
    gCurCamColVars.bytes[0] = 2;
    std::uint32_t fakeNow = 123456789u;
    std::memcpy(m_snTimeInMilliseconds.bytes, &fakeNow, 4);
    std::srand(42);

    // All 45, in assignment order.
    GlobalSubI_trafficlights_cpp();
    GlobalSubI_fx_cpp();
    GlobalSubI_fxManager_cpp();
    GlobalSubI_Events_cpp();
    GlobalSubI_ModelInfo_cpp();
    GlobalSubI_ModelInfoAccel_cpp();
    GlobalSubI_VehicleModelInfo_cpp();
    GlobalSubI_AnimManager_cpp();
    GlobalSubI_AEAudioHardwarePC_cpp();
    GlobalSubI_AEDataStream_cpp();
    GlobalSubI_AEPedSpeechAudioEntity_cpp();
    GlobalSubI_AESoundManager_cpp();
    GlobalSubI_AEStreamingChannel_cpp();
    GlobalSubI_AEWeatherAudioEntity_cpp();
    GlobalSubI_AudioEngine_cpp();
    GlobalSubI_Camera_cpp();
    GlobalSubI_ControllerConfig_cpp();
    GlobalSubI_Entity_cpp();
    GlobalSubI_Fire_cpp();
    GlobalSubI_Game_cpp();
    GlobalSubI_LoadMonitor_cpp();
    GlobalSubI_Main_cpp();
    GlobalSubI_Pad_cpp();
    GlobalSubI_Placeable_cpp();
    GlobalSubI_player_cpp();
    GlobalSubI_Renderer_cpp();
    GlobalSubI_TimeCycle_cpp();
    GlobalSubI_Timer_cpp();
    GlobalSubI_World_cpp();
    GlobalSubI_Frontend_cpp();
    GlobalSubI_hud_cpp();
    GlobalSubI_hud_colour_cpp();
    GlobalSubI_loadingscreen_cpp();
    GlobalSubI_Radar_cpp();
    GlobalSubI_FurnitureManager_cpp();
    GlobalSubI_InteriorManager_cpp();
    GlobalSubI_NetMessages_cpp();
    GlobalSubI_network_cpp();
    GlobalSubI_BreakObject_cpp();
    GlobalSubI_HandObject_cpp();
    GlobalSubI_Object_cpp();
    GlobalSubI_ProcObjects_cpp();
    GlobalSubI_clothes_cpp();
    GlobalSubI_ClothesBuilder_cpp();
    GlobalSubI_OctTree_cpp();

    // Call counts (TERAMATI loop bounds).
    CHECK(Count("CRGBA_ctor") == 50); // 12 colour sets + grey + cloud
    CHECK(Count("List_c_ctor") == 213);
    CHECK(Count("ListItem_c_ctor") == 1184);
    CHECK(Count("CBaseModelInfo_ctor") == 14662);
    CHECK(Count("CVehicleModelInfo_ctor") == 212);
    CHECK(Count("CAnimBlendHierarchy_ctor") == 2500);
    CHECK(Count("CSprite2d_ctor") == 73);
    CHECK(Count("CPlayerInfo_ctor") == 2);
    CHECK(Count("CAEStreamTransformer_Initialise") == 1);
    CHECK(Find("CAEStreamTransformer_Initialise")->arg ==
          static_cast<void*>(AEStreamTransformer.bytes));
    CHECK(g_atexitN == 51);
    for (int i = 0; i < g_atexitN; ++i)
        CHECK(g_atexit[i].dso == __dso_handle);

    // Mission colours (one set checked in full, others by value).
    CHECK(COLMISSIONMARKER_trafficlights.r == 255 &&
          COLMISSIONMARKER_trafficlights.g == 0 &&
          COLMISSIONMARKER_trafficlights.a == 255);
    CHECK(COLMISSIONARROW_Radar.g == 255);
    CHECK(COLMISSIONTUBE_Object.a == 100);
    CHECK(COLMISSIONTORUS_network.r == 255);

    // fx / fxManager.
    CHECK(Find("List_c_ctor", 0)->arg == g_fx.bytes + 0x88);
    CHECK(CountAtexit(&Fx_c_dtor, g_fx.bytes) == 1);
    CHECK(U64(g_fxMan.bytes, 0x30) == 0);
    CHECK(CountAtexit(&FxManager_c_dtor, g_fxMan.bytes) == 1);

    // Events.
    for (int i = 0; i < 8; ++i) {
        CHECK(U64(ms_informFriendsEvents.bytes, i * 0x18) == 0);
        CHECK(U32(ms_informFriendsEvents.bytes, i * 0x18 + 0x10) ==
              0xFFFFFFFFu);
        CHECK(U64(ms_informGroupEvents.bytes, i * 0x20) == 0);
        CHECK(U32(ms_informGroupEvents.bytes, i * 0x20 + 0x18) ==
              0xFFFFFFFFu);
        // Group second pointer field is never written (quirk).
        CHECK(U64(ms_informGroupEvents.bytes, i * 0x20 + 0x10) ==
              0xAAAAAAAAAAAAAAAAull);
    }

    // ModelInfo stores.
    CHECK(U32(ms_atomicModelStore.bytes, 0) == 0);
    CHECK(Ptr(ms_atomicModelStore.bytes, 8) ==
          const_cast<char*>(vtable_CAtomicModelInfo) + 0x10);
    CHECK(Ptr(ms_atomicModelStore.bytes, 8 + 13999 * 0x48) ==
          const_cast<char*>(vtable_CAtomicModelInfo) + 0x10);
    CHECK(U16(ms_timeModelStore.bytes, 8 + 0x4A) == 0xFFFF);
    CHECK(U16(ms_lodTimeModelStore.bytes, 0x56) == 0xFFFF);
    CHECK(U64(ms_pedModelStore.bytes, 8 + 0x60) == 0);
    CHECK(U32(ms_2dEffectStore.bytes, 0) == 0);
    CHECK(U8(ms_2dEffectStore.bytes, 4) == 0xAA); // untouched
    CHECK(CountAtexit(&CStore_CAtomicModelInfo_dtor,
                      ms_atomicModelStore.bytes) == 1);
    CHECK(U16(gModelInfoAccelerator.bytes, 8) == 0);
    CHECK(U8(gModelInfoAccelerator.bytes, 0xA) == 0);
    CHECK(U8(gModelInfoAccelerator.bytes, 0xB) == 0xAA);
    CHECK(U64(ms_linkedUpgrades.bytes, 0x78) == 0);
    CHECK(U8(ms_linkedUpgrades.bytes, 0x77) == 0xAA);

    // AnimManager.
    CHECK(U8(ms_aAnimBlocks.bytes, 179 * 0x20) == 0);
    CHECK(U16(ms_aAnimBlocks.bytes, 179 * 0x20 + 0x12) == 0);
    CHECK(U64(ms_animCache.bytes, 0x60) == 0);

    // AEAudioHardware / sound manager / streaming / weather.
    CHECK(F32(AEAudioHardware.bytes, 0x88) == -1000.0f);
    CHECK(F32(AEAudioHardware.bytes, 0x178) == 1.0f);
    CHECK(U32(AEAudioHardware.bytes, 0x44) == 0xFFFFD8F0u);
    CHECK(U8(AEAudioHardware.bytes, 5) == 0xFF);
    CHECK(AllBytes(AEAudioHardware.bytes, 0x210, 0x4B0, 0xFF));
    CHECK(U64(AESoundManager.bytes, 0x18) == 0);
    CHECK(U64(AESoundManager.bytes, 0x98 + 149 * 0x100) == 0);
    CHECK(U8(AESoundManager.bytes, 0x20) == 0xAA); // untouched
    CHECK(Ptr(writeBuf.bytes, 0) != nullptr);
    CHECK(Ptr(m_sRainSoundL.bytes, 0) ==
          const_cast<char*>(vtable_CAETwinLoopSoundEntity) + 0x10);
    CHECK(Ptr(m_sRainSoundR.bytes, 0) ==
          const_cast<char*>(vtable_CAETwinLoopSoundEntity) + 0x10);
    CHECK(U8(m_sRainSoundL.bytes, 0x28) == 0xAA); // untouched

    // AudioEngine.
    CHECK(Ptr(AudioEngine.bytes, 0xB8) ==
          const_cast<char*>(vtable_CAEFrontendAudioEntity) + 0x10);
    CHECK(Ptr(AudioEngine.bytes, 0x470) ==
          const_cast<char*>(vtable_CAEDoorAudioEntity) + 0x10);
    CHECK(Ptr(AudioEngine.bytes, 0x2EB0) ==
          const_cast<char*>(vtable_CAEDoorAudioEntity) + 0x10);
    CHECK(U32(AudioEngine.bytes, 0x39C) == 0x3F800000u);
    CHECK(Find("CAEPedlessSpeechAudioEntity_ctor")->arg ==
          AudioEngine.bytes + 0x2D50);

    // Camera.
    for (int i = 0; i < 6; ++i) {
        const char* e = gHandShaker.bytes + i * 0xA0;
        CHECK(U32(e, 0x98) == 20);
        CHECK(F32(e, 0x90) == 0.3f);
        float r = F32(e, 0x24);
        CHECK(r >= 0.0f && r <= 0.00021f);
    }
    CHECK(Ptr(currentPad.bytes, 0) == static_cast<void*>(g_fakePad));
    CHECK(Count("CCamera_ctor") == 1);
    CHECK(F32(vecWheelCamBoatOffset.bytes, 0) == -0.5f);
    CHECK(F32(vecWheelCamBoatOffsetAlt.bytes, 8) == -0.3f);
    CHECK(F32(gIdleCam.bytes, 0x14) == -1.0f);
    CHECK(F32(gIdleCam.bytes, 0x44) == 3000.0f);
    CHECK(F32(gHCM.bytes, 0x18) == 50.0f);
    CHECK(U32(gHCM.bytes, 0x98) == 4000);
    CHECK(Ptr(gpCamColVars.bytes, 0) == gCamColVars.bytes + 2 * 0x18);

    // ControllerConfig / Fire / LoadMonitor.
    CHECK(AllBytes(ControlsManager.bytes, 0x3910, 0x16C0, 0));
    CHECK(U8(ControlsManager.bytes, 0) == 0);
    CHECK(U8(ControlsManager.bytes, 0x4FE0) == 0);
    CHECK(U8(gFireManager.bytes, 0) == ((0xAA & 0xE0) | 20));
    CHECK(U16(gFireManager.bytes, 2) == 1);
    CHECK(U16(gFireManager.bytes, 0x28) == 0x3C64);
    CHECK(U32(gFireManager.bytes, 0xD20) == 999999);
    CHECK(U64(g_LoadMonitor.bytes, 0) == 0x100000000ull);
    CHECK(U32(g_LoadMonitor.bytes, 0x20) == fakeNow);
    CHECK(F32(g_LoadMonitor.bytes, 0x6C) == 15.0f);
    CHECK(F32(g_LoadMonitor.bytes, 0x78) == 50.0f);
    CHECK(AllBytes(g_LoadMonitor.bytes, 0x8C, 0x90, 0));

    // Pad / Placeable / player.
    CHECK(AllBytes(Pads.bytes, 0, 0x60, 0));
    CHECK(AllBytes(Pads.bytes, 0x1D4, 0x90, 0));
    CHECK(U64(vecDebug.bytes, 0) == 0);
    CHECK(Find("CMatrix_SetScale")->extra == 0x3F800000L);
    CHECK(U64(gMatrixList.bytes, 0x270) == 0);
    CHECK(U64(NullVec.bytes, 0) == 0 && U32(NullVec.bytes, 8) == 0);

    // TimeCycle / World / Frontend / hud colour / Radar.
    CHECK(AllBytes(m_vRedGrade.bytes, 0, 2944, 0));
    CHECK(AllBytes(m_vGreenGrade.bytes, 0, 2944, 0));
    CHECK(AllBytes(m_vBlueGrade.bytes, 0, 2944, 0));
    CHECK(AllBytes(m_CurrentColours.bytes, 0xAC, 48, 0));
    CHECK(U8(m_CurrentColours.bytes, 0xAB) == 0xAA); // untouched
    CHECK(U32(m_BelowHorizonGrey.bytes, 0) == 0xFF464646u);
    CHECK(U32(SnookerTableMax.bytes, 0) == 0x451C1CAEu);
    CHECK(U32(SnookerTableMin.bytes, 8) == 0x414E6666u);
    CHECK(AllBytes(ms_aSectors.bytes, 0, 0x38400, 0));
    CHECK(AllBytes(ms_aRepeatSectors.bytes, 0, 0x1800, 0));
    CHECK(AllBytes(ms_aLodPtrLists.bytes, 0, 0x1C20, 0));
    CHECK(U32(CloudColor.bytes, 0) == 0xFFE8C44Cu);
    static const std::uint8_t hudExpected[64] = {
        0xB4, 0x19, 0x1D, 0xFF, 0x36, 0x68, 0x2C, 0xFF,
        0x32, 0x3C, 0x7F, 0xFF, 0xAC, 0xCB, 0xF1, 0xFF,
        0x64, 0x9C, 0xCC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0x00, 0x00, 0x00, 0xFF, 0x90, 0x62, 0x10, 0xFF,
        0xA8, 0x6E, 0xFC, 0xFF, 0x96, 0x96, 0x96, 0xFF,
        0x68, 0x0F, 0x11, 0xFF, 0x26, 0x47, 0x1F, 0xFF,
        0xE2, 0xC0, 0x63, 0xFF, 0x4A, 0x5A, 0x6B, 0xFF,
        0x14, 0x19, 0xC8, 0xFF, 0xFF, 0xFF, 0x00, 0xFF};
    CHECK(std::memcmp(HudColour.bytes, hudExpected, 64) == 0);
    CHECK(F32(m_radarRect.bytes, 0) == 1000000.0f);
    CHECK(F32(m_radarRect.bytes, 4) == -1000000.0f);

    // BreakObject / clothes / OctTree.
    CHECK(U16(g_breakMan.bytes, 63 * 0x28) == 0);
    CHECK(U64(g_breakMan.bytes, 63 * 0x28 + 8) == 0);
    CHECK(U8(g_breakMan.bytes, 0x10) == 0xAA); // untouched
    CHECK(AllBytes(gOldClothesState.bytes, 0, 120, 0));
    CHECK(U64(gOctTreePool.bytes, 0) == 0);
    CHECK(U64(gOctTreePool.bytes, 0x10) == 0);
    CHECK(U8(gOctTreePool.bytes, 0x18) == 0xAA); // untouched

    // ---- array destructors, called directly -------------------------
    g_logN = 0;
    GlobalArrayDtor_hud();
    CHECK(Count("CSprite2d_dtor") == 6);
    CHECK(g_log[0].arg == HudSprites.bytes + 5 * 8); // reverse
    CHECK(g_log[5].arg == HudSprites.bytes);

    g_logN = 0;
    GlobalArrayDtor_AnimManager();
    CHECK(Count("CAnimBlendHierarchy_dtor") == 2500);
    CHECK(g_log[0].arg == ms_aAnimations.bytes + 2499 * 0x28);

    g_logN = 0;
    GlobalArrayDtor_World_sectors();
    CHECK(Count("CPtrListDoubleLink_Flush") == 2112);
    CHECK(Count("CPtrListSingleLink_Flush") == 2112);
    CHECK(g_log[0].arg == ms_aSectors.bytes + 2111 * 0x10 + 8);

    g_logN = 0;
    GlobalArrayDtor_Furniture_subGroup();
    CHECK(Count("List_c_dtor") == 128);
    CHECK(Count("ListItem_c_dtor") == 128);
    CHECK(g_log[0].arg == g_subGroupStore.bytes + 127 * 0x38 + 0x18);

    // Events dtor with live pointers + a fake vtable slot.
    static void* fakeVtable[2];
    static int virtualCalls = 0;
    fakeVtable[1] = reinterpret_cast<void*>(
        +[](void*) { ++virtualCalls; });
    static char fakeEntity[16];
    static char fakeSecond[16];
    void* vt = fakeVtable;
    std::memcpy(fakeSecond, &vt, sizeof(void*));
    char* elem7 = ms_informFriendsEvents.bytes + 7 * 0x18;
    void* p1 = fakeEntity;
    void* p2 = fakeSecond;
    std::memcpy(elem7, &p1, sizeof(void*));
    std::memcpy(elem7 + 8, &p2, sizeof(void*));
    g_logN = 0;
    GlobalArrayDtor_Events_friends();
    CHECK(Count("CEntity_CleanUpOldReference") == 1);
    CHECK(virtualCalls == 1);
    CHECK(U64(elem7, 0) == 0 && U64(elem7, 8) == 0);
    CHECK(U32(elem7, 0x10) == 0xFFFFFFFFu);

    if (failures == 0)
        std::printf("test_lib_l04_global_ctors: all checks passed\n");
    return failures ? 1 : 0;
}
