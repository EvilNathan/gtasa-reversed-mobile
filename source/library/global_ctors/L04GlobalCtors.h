#pragma once

// L04 global constructors — reimplementation of the 45
// _GLOBAL__sub_I_* functions of chunk L04_global_ctors from the
// arm64 disassembly of libGTASA.so (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355,
// the build named in the assignment; note docs/TARGET.md locks a
// different build, 12527bfd... — addresses/sizes below are from
// the ab39a4ce build only).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (disassembly/symbol table/relocations of that build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Each GlobalSubI_* function mirrors one TU's static-initialisation
// function in the exact store/call order of the original, including
// every __cxa_atexit registration (function, argument object;
// __dso_handle is always the third argument) and the
// __cxx_global_array_dtor helpers it registers (reimplemented as
// GlobalArrayDtor_*; they are not part of the 45, but the original
// registrations point at them, so they are reproduced faithfully).
//
// shortcut: objects/ctors already reversed in source/game are
// declared extern here as opaque byte storage with the exact sizes
// and field offsets the disassembly touches, instead of including
// the game headers (several define conflicting placeholders for the
// same class); upgrade when integrating, by including the canonical
// headers and deleting these declarations.
// shortcut: file-local (_ZL*) objects are defined in
// L04GlobalCtors.cpp with TU-suffixed names where the original
// local names collide across TUs (the COLMISSION* colours), and
// plain names elsewhere, instead of binding the original local
// symbols (not linkable); upgrade when integrating into the game
// image, by pointing these at the original storage.

#include <cstddef>
#include <cstdint>

namespace gtasa_lib_l04 {

// Opaque storage of an exact size; field access is by byte offset
// in the .cpp, mirroring the disassembly stores.
template <std::size_t N>
struct Storage {
    alignas(8) char bytes[N];
};

struct CRGBA {
    std::uint8_t r, g, b, a;
};
static_assert(sizeof(CRGBA) == 0x4, "CRGBA size");
void CRGBA_ctor(void* self, std::uint8_t r, std::uint8_t g,
                std::uint8_t b, std::uint8_t a)
    asm("_ZN5CRGBAC1Ehhhh");

// The four file-local mission colours exist once per TU that
// includes the header defining them (internal linkage, same names,
// different addresses — TERAMATI via symbol table). Values are
// identical everywhere (TERAMATI ctor arguments):
//   MARKER (255,0,0,255)  ARROW (255,255,0,255)
//   TUBE   (255,0,0,100)  TORUS (255,0,0,255)
// Addresses (MARKER; +4/+8/+0xC for the rest):
//   trafficlights 0xA06238  Entity    0xBC0FAC  Game    0xBC2400
//   Main          0xBC2764  player    0xBC3AD8  Renderer 0xBCF8C0
//   Timer         0xBDC548  Radar     0xC21080  NetMessages 0xC31CCC
//   network       0xC31CDC  HandObject 0xC326F4 Object  0xC32704
#define L04_COLOURS(tu)                                                  \
    extern CRGBA COLMISSIONMARKER_##tu, COLMISSIONARROW_##tu,            \
        COLMISSIONTUBE_##tu, COLMISSIONTORUS_##tu
L04_COLOURS(trafficlights);
L04_COLOURS(Entity);
L04_COLOURS(Game);
L04_COLOURS(Main);
L04_COLOURS(player);
L04_COLOURS(Renderer);
L04_COLOURS(Timer);
L04_COLOURS(Radar);
L04_COLOURS(NetMessages);
L04_COLOURS(network);
L04_COLOURS(HandObject);
L04_COLOURS(Object);
#undef L04_COLOURS

// ---- extern constructors / methods / destructors -------------------
// Only declared, never defined here: their bodies are the already
// reversed game classes (or library classes of other chunks).
void List_c_ctor(void*) asm("_ZN6List_cC1Ev");
void List_c_dtor(void*) asm("_ZN6List_cD1Ev");
void ListItem_c_ctor(void*) asm("_ZN10ListItem_cC2Ev");
void ListItem_c_dtor(void*) asm("_ZN10ListItem_cD2Ev");
void FxSphere_c_ctor(void*) asm("_ZN10FxSphere_cC1Ev");
void FxMemoryPool_c_ctor(void*) asm("_ZN14FxMemoryPool_cC1Ev");
void Fx_c_dtor(void*) asm("_ZN4Fx_cD2Ev");
void FxManager_c_dtor(void*) asm("_ZN11FxManager_cD2Ev");
void CBaseModelInfo_ctor(void*) asm("_ZN14CBaseModelInfoC2Ev");
void CVehicleModelInfo_ctor(void*) asm("_ZN17CVehicleModelInfoC1Ev");
void CAnimBlendHierarchy_ctor(void*) asm("_ZN19CAnimBlendHierarchyC1Ev");
void CAnimBlendHierarchy_dtor(void*) asm("_ZN19CAnimBlendHierarchyD1Ev");
void CAEStreamThread_ctor(void*) asm("_ZN15CAEStreamThreadC1Ev");
void CAESmoothFadeThread_ctor(void*) asm("_ZN19CAESmoothFadeThreadC1Ev");
void CAESmoothFadeThread_dtor(void*) asm("_ZN19CAESmoothFadeThreadD1Ev");
void CAEAudioHardware_dtor(void*) asm("_ZN16CAEAudioHardwareD2Ev");
void CAEStreamTransformer_Initialise(void*)
    asm("_ZN20CAEStreamTransformer10InitialiseEv");
void CAESoundManager_dtor(void*) asm("_ZN15CAESoundManagerD2Ev");
void CAETwinLoopSoundEntity_dtor(void*)
    asm("_ZN22CAETwinLoopSoundEntityD1Ev");
void CAEPedlessSpeechAudioEntity_ctor(void*)
    asm("_ZN27CAEPedlessSpeechAudioEntityC1Ev");
void CAudioEngine_dtor(void*) asm("_ZN12CAudioEngineD2Ev");
void CCamera_ctor(void*) asm("_ZN7CCameraC2Ev");
void CCamera_dtor(void*) asm("_ZN7CCameraD2Ev");
void* CPad_GetPad(int) asm("_ZN4CPad6GetPadEi");
void CMatrix_SetScale(void*, float) asm("_ZN7CMatrix8SetScaleEf");
void CMatrix_dtor(void*) asm("_ZN7CMatrixD1Ev");
void CMatrixLinkList_dtor(void*) asm("_ZN15CMatrixLinkListD2Ev");
void CControllerConfigManager_MakeControllerActionsBlank(void*)
    asm("_ZN24CControllerConfigManager26MakeControllerActionsBlankEv");
void CControllerConfigManager_InitDefaultControlConfiguration(void*)
    asm("_ZN24CControllerConfigManager31InitDefaultControlConfigurationEv");
void CControllerConfigManager_InitialiseControllerActionNameArray(void*)
    asm("_ZN24CControllerConfigManager35InitialiseControllerActionNameArrayEv");
void CFireManager_dtor(void*) asm("_ZN12CFireManagerD2Ev");
void CPlayerInfo_ctor(void*) asm("_ZN11CPlayerInfoC1Ev");
void CPlayerPedData_dtor(void*) asm("_ZN14CPlayerPedDataD1Ev");
void CEntity_CleanUpOldReference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void CPtrListDoubleLink_Flush(void*) asm("_ZN18CPtrListDoubleLink5FlushEv");
void CPtrListSingleLink_Flush(void*) asm("_ZN18CPtrListSingleLink5FlushEv");
void CPtrListDoubleLink_dtor(void*) asm("_ZN18CPtrListDoubleLinkD2Ev");
void CMenuManager_ctor(void*) asm("_ZN12CMenuManagerC2Ev");
void CMenuManager_dtor(void*) asm("_ZN12CMenuManagerD2Ev");
void CSprite2d_ctor(void*) asm("_ZN9CSprite2dC1Ev");
void CSprite2d_dtor(void*) asm("_ZN9CSprite2dD1Ev");
void CHudColours_dtor(void*) asm("_ZN11CHudColoursD2Ev");
void FurnitureManager_c_ctor(void*) asm("_ZN18FurnitureManager_cC2Ev");
void FurnitureManager_c_dtor(void*) asm("_ZN18FurnitureManager_cD2Ev");
void InteriorManager_c_ctor(void*) asm("_ZN17InteriorManager_cC2Ev");
void InteriorManager_c_dtor(void*) asm("_ZN17InteriorManager_cD2Ev");
void BreakManager_c_dtor(void*) asm("_ZN14BreakManager_cD2Ev");
void ProcObjectMan_c_dtor(void*) asm("_ZN15ProcObjectMan_cD2Ev");
void COctTreeBase_ctor(void*) asm("_ZN12COctTreeBaseC1Ev");
void COctTree_dtor(void*) asm("_ZN8COctTreeD2Ev");
void CDirectory_ctor(void*) asm("_ZN10CDirectoryC1Ev");
void CDirectory_dtor(void*) asm("_ZN10CDirectoryD1Ev");
void CPool_COctTree_dtor(void*) asm("_ZN5CPoolI8COctTreeS0_ED2Ev");
// CStore<T,N> destructors registered by ModelInfo.cpp.
void CStore_CAtomicModelInfo_dtor(void*)
    asm("_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev");
void CStore_CDamageAtomicModelInfo_dtor(void*)
    asm("_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev");
void CStore_CLodAtomicModelInfo_dtor(void*)
    asm("_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev");
void CStore_CTimeModelInfo_dtor(void*)
    asm("_ZN6CStoreI14CTimeModelInfoLi169EED2Ev");
void CStore_CLodTimeModelInfo_dtor(void*)
    asm("_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev");
void CStore_CWeaponModelInfo_dtor(void*)
    asm("_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev");
void CStore_CClumpModelInfo_dtor(void*)
    asm("_ZN6CStoreI15CClumpModelInfoLi92EED2Ev");
void CStore_CVehicleModelInfo_dtor(void*)
    asm("_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev");
void CStore_CPedModelInfo_dtor(void*)
    asm("_ZN6CStoreI13CPedModelInfoLi278EED2Ev");

// ---- vtables (stored value is always vtable + 0x10) ----------------
extern const char vtable_CAtomicModelInfo[] asm("_ZTV16CAtomicModelInfo");
extern const char vtable_CDamageAtomicModelInfo[]
    asm("_ZTV22CDamageAtomicModelInfo");
extern const char vtable_CLodAtomicModelInfo[]
    asm("_ZTV19CLodAtomicModelInfo");
extern const char vtable_CTimeModelInfo[] asm("_ZTV14CTimeModelInfo");
extern const char vtable_CLodTimeModelInfo[] asm("_ZTV17CLodTimeModelInfo");
extern const char vtable_CWeaponModelInfo[] asm("_ZTV16CWeaponModelInfo");
extern const char vtable_CClumpModelInfo[] asm("_ZTV15CClumpModelInfo");
extern const char vtable_CPedModelInfo[] asm("_ZTV13CPedModelInfo");
extern const char vtable_CAEFrontendAudioEntity[]
    asm("_ZTV22CAEFrontendAudioEntity");
extern const char vtable_CAETwinLoopSoundEntity[]
    asm("_ZTV22CAETwinLoopSoundEntity");
extern const char vtable_CAEScriptAudioEntity[]
    asm("_ZTV20CAEScriptAudioEntity");
extern const char vtable_CAEDoorAudioEntity[] asm("_ZTV18CAEDoorAudioEntity");
extern const char vtable_CAEExplosionAudioEntity[]
    asm("_ZTV23CAEExplosionAudioEntity");
extern const char vtable_CAECollisionAudioEntity[]
    asm("_ZTV23CAECollisionAudioEntity");

// ---- extern global objects (address, size: TERAMATI) ---------------
extern Storage<168> g_fx asm("g_fx");                    // 0xA062A8
extern Storage<280> g_fxMan asm("g_fxMan");              // 0xA06380
extern Storage<192> ms_informFriendsEvents
    asm("_ZN24CInformFriendsEventQueue22ms_informFriendsEventsE"); // 0xA064A0
extern Storage<256> ms_informGroupEvents
    asm("_ZN22CInformGroupEventQueue20ms_informGroupEventsE");     // 0xA06560
extern Storage<32> gModelInfoAccelerator
    asm("gModelInfoAccelerator");                        // 0xB8D7E8
extern Storage<124> ms_linkedUpgrades
    asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");   // 0xB8DAB8
extern Storage<100000> ms_aAnimations
    asm("_ZN12CAnimManager14ms_aAnimationsE");           // 0xB8EB80
extern Storage<5760> ms_aAnimBlocks
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");           // 0xBA7220
extern Storage<104> ms_animCache
    asm("_ZN12CAnimManager12ms_animCacheE");             // 0xBA88B0
extern Storage<3480> AEAudioHardware asm("AEAudioHardware");   // 0xBA9640
extern Storage<2592> AESmoothFadeThread
    asm("AESmoothFadeThread");                           // 0xBAA3D8
extern Storage<16> AEStreamTransformer
    asm("AEStreamTransformer");                          // 0xBAAF88
extern Storage<39648> AESoundManager asm("AESoundManager");    // 0xBAC900
extern Storage<200> m_sRainSoundL
    asm("_ZN21CAEWeatherAudioEntity13m_sRainSoundLE");   // 0xBB6448
extern Storage<200> m_sRainSoundR
    asm("_ZN21CAEWeatherAudioEntity13m_sRainSoundRE");   // 0xBB6510
extern Storage<12112> AudioEngine asm("AudioEngine");    // 0xBB65F8
extern Storage<960> gHandShaker asm("gHandShaker");      // 0xBBA4F8
extern Storage<8> currentPad asm("currentPad");          // 0xBBA8C8
extern Storage<3504> TheCamera asm("TheCamera");         // 0xBBA8D0
extern Storage<168> gIdleCam asm("gIdleCam");            // 0xBBB698
extern Storage<12> vecWheelCamBoatOffset
    asm("vecWheelCamBoatOffset");                        // 0xBBB88C
extern Storage<12> vecWheelCamBoatOffsetAlt
    asm("vecWheelCamBoatOffsetAlt");                     // 0xBBB898
extern Storage<12> LookatOffset asm("LookatOffset");     // 0xBBB808
extern Storage<80> StoreMatrixForMirror
    asm("StoreMatrixForMirror");                         // 0xBBB9B8
extern Storage<8> gpCamColVars asm("gpCamColVars");      // 0xBBBA20
extern Storage<156> gHCM asm("gHCM");                    // 0xBBBA98
extern Storage<20452> ControlsManager asm("ControlsManager"); // 0xBBBC28
extern Storage<3368> gFireManager asm("gFireManager");   // 0xBC12D8
extern Storage<688> g_LoadMonitor asm("g_LoadMonitor");  // 0xBC24B0
extern Storage<8> vecMouseDelta asm("_ZN4CPad13vecMouseDeltaE"); // 0xBC2994
extern Storage<8> vecLastMouse asm("_ZN4CPad12vecLastMouseE");   // 0xBC299C
extern Storage<20> PCTempMouseControllerState
    asm("_ZN4CPad26PCTempMouseControllerStateE");        // 0xBC29A4
extern Storage<20> NewMouseControllerState
    asm("_ZN4CPad23NewMouseControllerStateE");           // 0xBC29B8
extern Storage<20> OldMouseControllerState
    asm("_ZN4CPad23OldMouseControllerStateE");           // 0xBC29CC
extern Storage<688> Pads asm("Pads");                    // 0xBC29E0
extern Storage<80> gDummyMatrix asm("gDummyMatrix");     // 0xBC3808
extern Storage<632> gMatrixList asm("gMatrixList");      // 0xBC3858
extern Storage<220> m_CurrentColours
    asm("_ZN10CTimeCycle16m_CurrentColoursE");           // 0xBD75C8
extern Storage<2944> m_vRedGrade
    asm("_ZN10CTimeCycle11m_vRedGradeE");                // 0xBDA050
extern Storage<2944> m_vGreenGrade
    asm("_ZN10CTimeCycle13m_vGreenGradeE");              // 0xBDABD0
extern Storage<2944> m_vBlueGrade
    asm("_ZN10CTimeCycle12m_vBlueGradeE");               // 0xBDB750
extern Storage<4> m_BelowHorizonGrey
    asm("_ZN10CTimeCycle18m_BelowHorizonGreyE");         // 0xBDC528
extern Storage<4> m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");          // 0xBDC558
extern Storage<944> Players asm("_ZN6CWorld7PlayersE");  // 0xBDC738
extern Storage<12> SnookerTableMax
    asm("_ZN6CWorld15SnookerTableMaxE");                 // 0xBDCB08
extern Storage<12> SnookerTableMin
    asm("_ZN6CWorld15SnookerTableMinE");                 // 0xBDCB14
extern Storage<230400> ms_aSectors
    asm("_ZN6CWorld11ms_aSectorsE");                     // 0xBDCB20
extern Storage<6144> ms_aRepeatSectors
    asm("_ZN6CWorld17ms_aRepeatSectorsE");               // 0xC14F20
extern Storage<7200> ms_aLodPtrLists
    asm("_ZN6CWorld15ms_aLodPtrListsE");                 // 0xC16720
extern Storage<8> ms_listMovingEntityPtrs
    asm("_ZN6CWorld23ms_listMovingEntityPtrsE");         // 0xC18340
extern Storage<8> ms_listObjectsWithControlCode
    asm("_ZN6CWorld29ms_listObjectsWithControlCodeE");   // 0xC18348
extern Storage<4> CloudColor asm("CloudColor");          // 0xC1DE38
extern Storage<7008> FrontEndMenuManager
    asm("FrontEndMenuManager");                          // 0xC1DE40
extern Storage<48> HudSprites asm("_ZN4CHud7SpritesE");  // 0xC1FA18
extern Storage<64> HudColour asm("HudColour");           // 0xC20E91 (unaligned)
extern Storage<16> m_aSplashes
    asm("_ZN14CLoadingScreen11m_aSplashesE");            // 0xC20EE0
extern Storage<8> circleTex asm("circleTex");            // 0xC21510
extern Storage<16> m_radarRect asm("_ZN6CRadar11m_radarRectE"); // 0xC24614
extern Storage<512> RadarBlipSprites
    asm("_ZN6CRadar16RadarBlipSpritesE");                // 0xC24630
extern Storage<16624> g_furnitureMan asm("g_furnitureMan"); // 0xC24888
extern Storage<7168> g_subGroupStore asm("g_subGroupStore"); // 0xC28980
extern Storage<8192> g_furnitureStore asm("g_furnitureStore"); // 0xC2A588
extern Storage<21312> g_interiorMan asm("g_interiorMan");   // 0xC2C588
extern Storage<2560> g_breakMan asm("g_breakMan");       // 0xC31CF0
extern Storage<31776> g_procObjMan asm("g_procObjMan");  // 0xC36618
// gCamColVars @ 0x885994 (672 B, .data) and gCurCamColVars @
// 0x8858BC (1 B): only the byte is read, to compute gpCamColVars.
extern Storage<672> gCamColVars asm("gCamColVars");
extern Storage<1> gCurCamColVars asm("gCurCamColVars");

// ---- file-local objects defined in the .cpp ------------------------
// ModelInfo.cpp CStore<T,N> storage: int32 count at +0, then N
// elements of the given stride starting at +8 (TERAMATI).
extern Storage<1008008> ms_atomicModelStore;       // 0xA06668, 14000 x 0x48
extern Storage<5608> ms_damageAtomicModelStore;    // 0xAFC7F0, 70 x 0x50
extern Storage<88> ms_lodModelStore;               // 0xAFDDD8, 1 x 0x50
extern Storage<13528> ms_timeModelStore;           // 0xAFDE30, 169 x 0x50
extern Storage<88> ms_lodTimeModelStore;           // 0xB01308, 1 x 0x50
extern Storage<4496> ms_weaponModelStore;          // 0xB01360, 51 x 0x58
extern Storage<7368> ms_clumpModelStore;           // 0xB024F0, 92 x 0x50
extern Storage<362952> ms_vehicleModelStore;       // 0xB041B8, 212 x 0x6B0
extern Storage<33368> ms_pedModelStore;            // 0xB5CB80, 278 x 0x78
extern Storage<6408> ms_2dEffectStore;             // 0xB64DD8
extern Storage<12> vecPedPosEst;                   // 0xBBB740
extern Storage<12> vecPedPosTrend;                 // 0xBBB74C
extern Storage<12> vecHeadCamOffset;               // 0xBBB85C
extern Storage<8> vecDebug;                        // 0xBC2CEC
extern Storage<12> NullVec;                        // 0xBC3B00
extern Storage<8> writeBuf;                        // 0xBB63E0 (AEStreamingChannel)
extern Storage<120> gOldClothesState;              // 0xC3EBA0
extern Storage<56> gOctTree;                       // 0xC3EC18
extern Storage<24> gPlayerImageDir;                 // 0xC3EC50
extern Storage<32> gOctTreePool;                   // 0xC43638

// ---- __cxx_global_array_dtor helpers (registered, arg = nullptr) ---
void GlobalArrayDtor_Events_friends();   // 0x233CD4
void GlobalArrayDtor_Events_group();     // 0x233E94
void GlobalArrayDtor_AnimManager();      // 0x23445C
void GlobalArrayDtor_AEPedSpeech();      // 0x234678, bare ret
void GlobalArrayDtor_Camera_handShaker(); // 0x234884
void GlobalArrayDtor_Camera_camColVars(); // 0x2348D0, bare ret
void GlobalArrayDtor_Pad();              // 0x234F80, bare ret
void GlobalArrayDtor_World_players();    // 0x235AA8
void GlobalArrayDtor_World_sectors();    // 0x235AD4
void GlobalArrayDtor_World_repeatSectors(); // 0x235B24
void GlobalArrayDtor_World_lodPtrLists();   // 0x235B74
void GlobalArrayDtor_hud();              // 0x235D58
void GlobalArrayDtor_loadingscreen();    // 0x235EC4
void GlobalArrayDtor_Radar_trivial();    // 0x235F34, bare ret
void GlobalArrayDtor_Radar_blips();      // 0x235F38
void GlobalArrayDtor_Furniture_subGroup(); // 0x236448
void GlobalArrayDtor_Furniture_store();    // 0x236490

// ---- the 45 global constructors ------------------------------------
void GlobalSubI_trafficlights_cpp() asm("_GLOBAL__sub_I_trafficlights.cpp");   // _GLOBAL__sub_I_trafficlights.cpp 0x233BBC
void GlobalSubI_fx_cpp() asm("_GLOBAL__sub_I_fx.cpp");              // _GLOBAL__sub_I_fx.cpp 0x233C38
void GlobalSubI_fxManager_cpp() asm("_GLOBAL__sub_I_fxManager.cpp");       // _GLOBAL__sub_I_fxManager.cpp 0x233C74
void GlobalSubI_Events_cpp() asm("_GLOBAL__sub_I_Events.cpp");          // _GLOBAL__sub_I_Events.cpp 0x234054
void GlobalSubI_ModelInfo_cpp() asm("_GLOBAL__sub_I_ModelInfo.cpp");       // _GLOBAL__sub_I_ModelInfo.cpp 0x23414C
void GlobalSubI_ModelInfoAccel_cpp() asm("_GLOBAL__sub_I_ModelInfoAccel.cpp");  // _GLOBAL__sub_I_ModelInfoAccel.cpp 0x234430
void GlobalSubI_VehicleModelInfo_cpp() asm("_GLOBAL__sub_I_VehicleModelInfo.cpp"); // _GLOBAL__sub_I_VehicleModelInfo.cpp 0x23444C
void GlobalSubI_AnimManager_cpp() asm("_GLOBAL__sub_I_AnimManager.cpp");     // _GLOBAL__sub_I_AnimManager.cpp 0x2344A4
void GlobalSubI_AEAudioHardwarePC_cpp() asm("_GLOBAL__sub_I_AEAudioHardwarePC.cpp"); // _GLOBAL__sub_I_AEAudioHardwarePC.cpp 0x234528
void GlobalSubI_AEDataStream_cpp() asm("_GLOBAL__sub_I_AEDataStream.cpp");    // _GLOBAL__sub_I_AEDataStream.cpp 0x23466C
void GlobalSubI_AEPedSpeechAudioEntity_cpp() asm("_GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp"); // _GLOBAL__sub_I_AEPedSpeechAudioEntity.cpp 0x23467C
void GlobalSubI_AESoundManager_cpp() asm("_GLOBAL__sub_I_AESoundManager.cpp");  // _GLOBAL__sub_I_AESoundManager.cpp 0x234694
void GlobalSubI_AEStreamingChannel_cpp() asm("_GLOBAL__sub_I_AEStreamingChannel.cpp"); // _GLOBAL__sub_I_AEStreamingChannel.cpp 0x2346D4
void GlobalSubI_AEWeatherAudioEntity_cpp() asm("_GLOBAL__sub_I_AEWeatherAudioEntity.cpp"); // _GLOBAL__sub_I_AEWeatherAudioEntity.cpp 0x2346F4
void GlobalSubI_AudioEngine_cpp() asm("_GLOBAL__sub_I_AudioEngine.cpp");     // _GLOBAL__sub_I_AudioEngine.cpp 0x234774
void GlobalSubI_Camera_cpp() asm("_GLOBAL__sub_I_Camera.cpp");          // _GLOBAL__sub_I_Camera.cpp 0x2348D4
void GlobalSubI_ControllerConfig_cpp() asm("_GLOBAL__sub_I_ControllerConfig.cpp"); // _GLOBAL__sub_I_ControllerConfig.cpp 0x234C80
void GlobalSubI_Entity_cpp() asm("_GLOBAL__sub_I_Entity.cpp");          // _GLOBAL__sub_I_Entity.cpp 0x234CD4
void GlobalSubI_Fire_cpp() asm("_GLOBAL__sub_I_Fire.cpp");            // _GLOBAL__sub_I_Fire.cpp 0x234D50
void GlobalSubI_Game_cpp() asm("_GLOBAL__sub_I_Game.cpp");            // _GLOBAL__sub_I_Game.cpp 0x234E18
void GlobalSubI_LoadMonitor_cpp() asm("_GLOBAL__sub_I_LoadMonitor.cpp");     // _GLOBAL__sub_I_LoadMonitor.cpp 0x234E94
void GlobalSubI_Main_cpp() asm("_GLOBAL__sub_I_Main.cpp");            // _GLOBAL__sub_I_Main.cpp 0x234F04
void GlobalSubI_Pad_cpp() asm("_GLOBAL__sub_I_Pad.cpp");             // _GLOBAL__sub_I_Pad.cpp 0x234F84
void GlobalSubI_Placeable_cpp() asm("_GLOBAL__sub_I_Placeable.cpp");       // _GLOBAL__sub_I_Placeable.cpp 0x235118
void GlobalSubI_player_cpp() asm("_GLOBAL__sub_I_player.cpp");          // _GLOBAL__sub_I_player.cpp 0x2351B0
void GlobalSubI_Renderer_cpp() asm("_GLOBAL__sub_I_Renderer.cpp");        // _GLOBAL__sub_I_Renderer.cpp 0x235240
void GlobalSubI_TimeCycle_cpp() asm("_GLOBAL__sub_I_TimeCycle.cpp");       // _GLOBAL__sub_I_TimeCycle.cpp 0x2352BC
void GlobalSubI_Timer_cpp() asm("_GLOBAL__sub_I_Timer.cpp");           // _GLOBAL__sub_I_Timer.cpp 0x235A2C
void GlobalSubI_World_cpp() asm("_GLOBAL__sub_I_World.cpp");           // _GLOBAL__sub_I_World.cpp 0x235BB4
void GlobalSubI_Frontend_cpp() asm("_GLOBAL__sub_I_Frontend.cpp");        // _GLOBAL__sub_I_Frontend.cpp 0x235D00
void GlobalSubI_hud_cpp() asm("_GLOBAL__sub_I_hud.cpp");             // _GLOBAL__sub_I_hud.cpp 0x235DA4
void GlobalSubI_hud_colour_cpp() asm("_GLOBAL__sub_I_hud_colour.cpp");      // _GLOBAL__sub_I_hud_colour.cpp 0x235E08
void GlobalSubI_loadingscreen_cpp() asm("_GLOBAL__sub_I_loadingscreen.cpp");   // _GLOBAL__sub_I_loadingscreen.cpp 0x235EF0
void GlobalSubI_Radar_cpp() asm("_GLOBAL__sub_I_Radar.cpp");           // _GLOBAL__sub_I_Radar.cpp 0x236154
void GlobalSubI_FurnitureManager_cpp() asm("_GLOBAL__sub_I_FurnitureManager.cpp"); // _GLOBAL__sub_I_FurnitureManager.cpp 0x2364C8
void GlobalSubI_InteriorManager_cpp() asm("_GLOBAL__sub_I_InteriorManager.cpp"); // _GLOBAL__sub_I_InteriorManager.cpp 0x236580
void GlobalSubI_NetMessages_cpp() asm("_GLOBAL__sub_I_NetMessages.cpp");     // _GLOBAL__sub_I_NetMessages.cpp 0x2365BC
void GlobalSubI_network_cpp() asm("_GLOBAL__sub_I_network.cpp");         // _GLOBAL__sub_I_network.cpp 0x236638
void GlobalSubI_BreakObject_cpp() asm("_GLOBAL__sub_I_BreakObject.cpp");     // _GLOBAL__sub_I_BreakObject.cpp 0x2366B4
void GlobalSubI_HandObject_cpp() asm("_GLOBAL__sub_I_HandObject.cpp");      // _GLOBAL__sub_I_HandObject.cpp 0x2366F4
void GlobalSubI_Object_cpp() asm("_GLOBAL__sub_I_Object.cpp");          // _GLOBAL__sub_I_Object.cpp 0x236770
void GlobalSubI_ProcObjects_cpp() asm("_GLOBAL__sub_I_ProcObjects.cpp");     // _GLOBAL__sub_I_ProcObjects.cpp 0x2367EC
void GlobalSubI_clothes_cpp() asm("_GLOBAL__sub_I_clothes.cpp");         // _GLOBAL__sub_I_clothes.cpp 0x236870
void GlobalSubI_ClothesBuilder_cpp() asm("_GLOBAL__sub_I_ClothesBuilder.cpp");  // _GLOBAL__sub_I_ClothesBuilder.cpp 0x236884
void GlobalSubI_OctTree_cpp() asm("_GLOBAL__sub_I_OctTree.cpp");         // _GLOBAL__sub_I_OctTree.cpp 0x2368E8

} // namespace gtasa_lib_l04
