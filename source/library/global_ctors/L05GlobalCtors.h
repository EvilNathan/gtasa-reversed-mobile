// L05GlobalCtors.h -- chunk L05_global_ctors (45 fungsi
// _GLOBAL__sub_I_* dari berbagai TU game), fase library/CRT
// gtasa-reversed-mobile. Status: reversed, BELUM verified
// (belum diuji di perangkat).
//
// Sumber kebenaran: disassembly/DWARF libGTASA.so arm64
// (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Label: TERAMATI = langsung dari disassembly/simbol;
// INFERENSI = tafsiran struktur; BELUM TERBUKTI = belum diuji.
//
// Model: tiap fungsi L05Init_* adalah padanan jujur satu
// _GLOBAL__sub_I_* (alamat+ukuran di komentar .cpp). Storage
// global game dinyatakan extern dengan nama mangled persis
// (definisinya milik TU game / stub tes). Konstruktor class
// yang sudah reversed di source/game TIDAK dikarang di sini:
// dinyatakan extern dengan nama mangled persis dan dipanggil.
// shortcut: registrasi destruktor lewat hook L05RegisterAtexit
// (bukan __cxa_atexit langsung) agar bisa diamati tes host;
// upgrade saat integrasi: ganti hook dengan
// __cxa_atexit(dtor, obj, &__dso_handle).
// shortcut: storage TU-local (COLMISSION*, dupPos, vec* statis)
// didefinisikan di .cpp ini dengan nama L05*; upgrade saat
// integrasi per-TU: pindahkan ke TU asalnya sebagai static.
#pragma once

#include <cstddef>
#include <cstdint>

namespace gtasa_lib_l05 {

// Hook registrasi destruktor (padanan __cxa_atexit).
// dtorName = nama mangled destruktor, atau
// "__cxx_global_array_dtor@0xADDR" untuk array dtor lokal TU.
using DtorFn = void (*)(void*);
extern "C" int L05RegisterAtexit(DtorFn dtor, void* obj,
                                 const char* dtorName);

// 45 fungsi inisialisasi, urutan sesuai assignment L05.
void L05Init_CutsceneMgr_overlay();
void L05Init_Init_overlay();
void L05Init_GenericGameStorage_overlap();
void L05Init_savegame_overlay();
void L05Init_Gangs();
void L05Init_Ped();
void L05Init_PedAttractor();
void L05Init_PedFight();
void L05Init_PedGroup();
void L05Init_PedIntelligence();
void L05Init_PedTaskRecord();
void L05Init_Population();
void L05Init_BoneNode();
void L05Init_IKChain();
void L05Init_cover();
void L05Init_TaskAttack();
void L05Init_TaskBasic();
void L05Init_TaskCar();
void L05Init_TaskGoTo();
void L05Init_TaskJumpFall();
void L05Init_TaskSeekEntity();
void L05Init_formation();
void L05Init_messages();
void L05Init_text();
void L05Init_Automobile();
void L05Init_Bike();
void L05Init_boat();
void L05Init_handlingMgr();
void L05Init_Heli();
void L05Init_Planes();
void L05Init_Vehicle();
void L05Init_VehicleAnimGroupData();
void L05Init_WaterCreatures();
void L05Init_WaterLevel();
void L05Init_PlantSurfPropMgr();
void L05Init_2dEffect();
void L05Init_birds();
void L05Init_clouds();
void L05Init_Coronas();
void L05Init_fluff();
void L05Init_font();
void L05Init_PostEffects();
void L05Init_RealTimeShadow();
void L05Init_Shadows();
void L05Init_skidmarks();

// Storage TU-local yang didefinisikan di .cpp (TERAMATI: simbol
// LOCAL di .bss). Tiap array COL = 4 CRGBA berurutan:
// COLMISSIONMARKER, COLMISSIONARROW, COLMISSIONTUBE,
// COLMISSIONTORUS (masing-masing 4 byte).
extern unsigned char L05Col_Init_overlay[16];
extern unsigned char L05Col_GenericGameStorage_overlap[16];
extern unsigned char L05Col_savegame_overlay[16];
extern unsigned char L05Col_Ped[16];
extern unsigned char L05Col_PedFight[16];
extern unsigned char L05Col_Population[16];
extern unsigned char L05Col_TaskAttack[16];
extern unsigned char L05Col_TaskCar[16];
extern unsigned char L05Col_Automobile[16];
extern unsigned char L05Col_Bike[16];
extern unsigned char L05Col_Planes[16];
extern unsigned char L05Col_Vehicle[16];
extern unsigned char L05Col_birds[16];
extern unsigned char L05Col_clouds[16];
extern unsigned char L05Col_Coronas[16];
extern unsigned char L05Col_PostEffects[16];
extern unsigned char L05Col_Shadows[16];
// _ZL6dupPos (276 byte = 23 CVector), _ZL23vecVehicleSeatPosOffset.
extern float L05DupPos[69];
extern float L05VecVehicleSeatPosOffset[3];
// Automobile/Bike/Planes statis (CVector, 12 byte).
extern float L05VecTurretCentre[3];
extern float L05VecBarrelEnd[3];
extern float L05VecTurbar[3];
extern float L05VecRCBaronGunPos_Planes[3];
// Vehicle.cpp statis s_*GunPos/OrdnancePos (CVector).
extern float L05S_HunterGunPos[3];
extern float L05S_MaverickGunPos[3];
extern float L05S_PoliceMaverickGunPos[3];
extern float L05S_SeaSparrowGunPos[3];
extern float L05S_CargoBobGunPos[3];
extern float L05S_MustangGunPos1[3];
extern float L05S_MustangGunOffset[3];
extern float L05S_HarrierGunPos[3];
extern float L05S_TornadoGunPos[3];
extern float L05S_RCBaronGunPos[3];
extern float L05S_HunterOrdnancePos[3];
extern float L05S_SeaSparrowOrdnancePos[3];
extern float L05S_MustangOrdnancePos[3];
extern float L05S_HarrierOrdnancePos1[3];
extern float L05S_HarrierOrdnancePos2[3];
extern float L05S_TornadoOrdnancePos[3];
extern float L05S_RCBaronOrdnancePos[3];
// _ZL12TestBladeCol (CColModel 56B), _ZL16TestBladeColData (88B).
extern unsigned char L05TestBladeCol[56];
extern unsigned char L05TestBladeColData[88];
// _ZL14g_PedIkDiffDot (float, bit 0x3f6c835e).
extern float L05GPedIkDiffDot;

}  // namespace gtasa_lib_l05

// ---- Storage global game (extern, nama mangled persis) ----
// Ukuran dari tabel simbol libGTASA.so (TERAMATI).
extern "C" {
extern unsigned char _ZN12CCutsceneMgr23ms_cutsceneAssociationsE[32];
extern unsigned char _ZN6CGangs4GangE[160];              // 10 x 16
extern unsigned char aStdBonePosisions[3636];
extern unsigned char vecTestTemp[12];
extern unsigned char _ZN13CPedAttractor8ms_tasksE[16];
extern unsigned char _ZN20CPedShelterAttractor16ms_displacementsE[16];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE[8];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE[8];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE[8];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE[8];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE[8];
extern unsigned char
    _ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE[8];
extern unsigned char _ZN10CPedGroups9ms_groupsE[9472];   // 8 x 0x4a0
extern unsigned char g_InterestingEvents[376];
extern unsigned char _ZN22CPedScriptedTaskRecord16ms_scriptedTasksE[5120];
extern unsigned char g_boneNodeMan[24600];               // 128x0xc0+24
extern unsigned char g_ikChainMan[3888];
extern unsigned char _ZN6CCover26m_ListOfProcessedBuildingsE[8];
extern unsigned char _ZN16CTaskSimpleFight17m_sStrikeColModelE[56];
extern unsigned char _ZN16CTaskSimpleFight16m_sStrikeColDataE[88];
extern unsigned char _ZN14CTaskSequences15ms_taskSequenceE[7168];
extern unsigned char _ZN23CScriptedBrainTaskStore10ms_entriesE[1152];
extern unsigned char _ZN28CTaskComplexFollowPointRoute13ms_pointRouteE[100];
extern unsigned char
    _ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE[420];
extern unsigned char
    _ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE[132];
extern unsigned char _ZN10CFormation14m_DestinationsE[316];
extern unsigned char _ZN10CFormation17m_DestinationPedsE[248];
extern unsigned char _ZN10CFormation6m_PedsE[248];
extern unsigned char _ZN9CMessages14PreviousBriefsE[960];  // 20 x 48
extern unsigned char TheText[2736];
extern unsigned char GxtErrorString[50];
extern unsigned char DOZER_COL_PIVOT[12];
extern unsigned char PACKER_COL_PIVOT[12];
extern unsigned char TIGER_GUN_POS[12];
extern unsigned char vecTestResistance[12];
extern unsigned char vecBmxHandleBarPos[12];
extern unsigned char vecMtbHandleBarPos[12];
extern unsigned char vecChopperHandleBarPos[12];
extern unsigned char vecTweakHandleBarPos[12];
extern unsigned char vecTweakHandleBarPos2[12];
extern float _ZN5CBoat13WAKE_LIFETIMEE;
extern float fTimeMult;
extern unsigned char mod_HandlingManager[50724];         // 0xc624
extern unsigned char _ZN11CAutomobile15vecHunterGunPosE[12];
extern unsigned char vecRCBaronGunPos[12];
extern unsigned char _ZN8CVehicle18m_aSpecialColModelE[224];  // 4 x 56
extern unsigned char
    _ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE[4440];   // 30x148
extern unsigned char g_waterCreatureMan[9272];           // 128x72+48
extern unsigned char _ZN11CWaterLevel13m_WaterFogColE[4];
extern unsigned char _ZN11CWaterLevel19m_WaterFogInsideColE[4];
extern unsigned char _ZN17CPlantSurfPropMgr13m_SurfPropTabE[7068];
extern unsigned char _ZN18CScripted2dEffects12ms_userListsE[2304];
extern unsigned char _ZN18CScripted2dEffects14ms_effectPairsE[9472];
extern unsigned char _ZN11CEscalators6aArrayE[16640];   // 32 x 0x208
extern unsigned char _ZN5CFont6SpriteE[24];              // 3 x 8
extern unsigned char _ZN5CFont9PS2SpriteE[120];          // 15 x 8
extern unsigned char _ZN12CPostEffects20m_NightVisionMainColE[4];
extern unsigned char _ZN12CPostEffects19m_InfraredVisionColE[4];
extern unsigned char _ZN12CPostEffects23m_InfraredVisionMainColE[4];
extern unsigned char _ZN12CPostEffects9m_CCTVcolE[4];
extern unsigned char _ZN12CPostEffects10m_waterColE[4];
extern unsigned char _ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE[4];
extern unsigned char _ZN12CPostEffects29m_fNightVisionSwitchOnFXCountE[4];
extern unsigned char
    _ZN12CPostEffects32m_fInfraredVisionSwitchOnFXCountE[4];
extern unsigned char _ZN12CPostEffects21m_HeatHazeFXScanSizeXE[4];
extern unsigned char _ZN12CPostEffects23m_HeatHazeFXRenderSizeXE[4];
extern unsigned char _ZN12CPostEffects21m_HeatHazeFXScanSizeYE[4];
extern unsigned char _ZN12CPostEffects23m_HeatHazeFXRenderSizeYE[4];
extern unsigned char _ZN12CPostEffects28m_DarknessFilterAlphaDefaultE[4];
extern unsigned char _ZN12CPostEffects21m_DarknessFilterAlphaE[4];
extern unsigned char _ZN12CPostEffects18m_RadiosityPixelsXE[4];
extern unsigned char _ZN12CPostEffects18m_RadiosityPixelsYE[4];
extern unsigned char RsGlobal[64];  // int di +8/+0xc dibaca (TERAMATI)
extern unsigned char g_realTimeShadowMan[368];
extern unsigned char _ZN14MobileSettings8settingsE[256];  // int di +0xd8
extern float MAX_DISTANCE_PED_SHADOWS;
extern float MAX_DISTANCE_PED_SHADOWS_SQR;
extern unsigned char SKID_COLOR_DEFAULT[4];
extern unsigned char SKID_COLOR_SAND[4];
extern unsigned char SKID_COLOR_MUD[4];
extern unsigned char SKID_COLOR_BLOOD[4];
extern unsigned char _ZN16CTaskSimpleClimb16ms_ClimbColModelE[56];
extern unsigned char _ZN16CTaskSimpleClimb18ms_StandupColModelE[56];
extern unsigned char _ZN16CTaskSimpleClimb16ms_VaultColModelE[56];
extern unsigned char _ZN16CTaskSimpleClimb19ms_FindEdgeColModelE[56];

// ---- Konstruktor/destruktor class (extern, sudah reversed
// di source/game; isi tidak dikarang di sini) ----
void _ZN5CRGBAC1Ehhhh(void*, unsigned char, unsigned char,
                       unsigned char, unsigned char);
void _ZN20CAnimBlendAssocGroupC1Ev(void*);
void _ZN20CAnimBlendAssocGroupD1Ev(void*);
void _ZN21CPedGroupIntelligenceC2Ev(void*);
void _ZN18CInterestingEventsC2Ev(void*);
void _ZN18CInterestingEventsD2Ev(void*);
void _ZN10ListItem_cC2Ev(void*);
void _ZN6List_cC1Ev(void*);
void _ZN17BoneNodeManager_cD2Ev(void*);
void _ZN16IKChainManager_cC2Ev(void*);
void _ZN16IKChainManager_cD2Ev(void*);
void _ZN18CPtrListDoubleLinkD2Ev(void*);
void _ZN9CColModelC1Ev(void*);
void _ZN9CColModelD1Ev(void*);
void _ZN14CCollisionDataC1Ev(void*);
void _ZN12CTaskComplexC2Ev(void*);
void _ZN12CPatrolRouteD2Ev(void*);
void _ZN13cTransmissionC1Ev(void*);
void _ZN22WaterCreatureManager_cD2Ev(void*);
void _ZN9CSprite2dC1Ev(void*);
void _ZN22CRealTimeShadowManagerD2Ev(void*);
void _ZN5CTextD2Ev(void*);
void _ZN6SArrayIPK5CTaskED2Ev(void*);
void _ZN6SArrayI7CVectorED2Ev(void*);

// Vtable (alamat+0x10 disimpan sebagai vptr, TERAMATI).
extern unsigned char _ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans[];
extern unsigned char _ZTV42CPedGroupDefaultTaskAllocatorFollowLimited[];
extern unsigned char _ZTV39CPedGroupDefaultTaskAllocatorStandStill[];
extern unsigned char _ZTV33CPedGroupDefaultTaskAllocatorChat[];
extern unsigned char _ZTV35CPedGroupDefaultTaskAllocatorRandom[];
extern unsigned char _ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar[];
extern unsigned char _ZTV20CTaskComplexSequence[];
}  // extern "C"
