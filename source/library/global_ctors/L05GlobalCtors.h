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
void L05Init_CutsceneMgr_overlay() asm("_GLOBAL__sub_I_CutsceneMgr_overlay.cpp");
void L05Init_Init_overlay() asm("_GLOBAL__sub_I_Init_overlay.cpp");
void L05Init_GenericGameStorage_overlap() asm("_GLOBAL__sub_I_GenericGameStorage_overlap.cpp");
void L05Init_savegame_overlay() asm("_GLOBAL__sub_I_savegame_overlay.cpp");
void L05Init_Gangs() asm("_GLOBAL__sub_I_Gangs.cpp");
void L05Init_Ped() asm("_GLOBAL__sub_I_Ped.cpp");
void L05Init_PedAttractor() asm("_GLOBAL__sub_I_PedAttractor.cpp");
void L05Init_PedFight() asm("_GLOBAL__sub_I_PedFight.cpp");
void L05Init_PedGroup() asm("_GLOBAL__sub_I_PedGroup.cpp");
void L05Init_PedIntelligence() asm("_GLOBAL__sub_I_PedIntelligence.cpp");
void L05Init_PedTaskRecord() asm("_GLOBAL__sub_I_PedTaskRecord.cpp");
void L05Init_Population() asm("_GLOBAL__sub_I_Population.cpp");
void L05Init_BoneNode() asm("_GLOBAL__sub_I_BoneNode.cpp");
void L05Init_IKChain() asm("_GLOBAL__sub_I_IKChain.cpp");
void L05Init_cover() asm("_GLOBAL__sub_I_cover.cpp");
void L05Init_TaskAttack() asm("_GLOBAL__sub_I_TaskAttack.cpp");
void L05Init_TaskBasic() asm("_GLOBAL__sub_I_TaskBasic.cpp");
void L05Init_TaskCar() asm("_GLOBAL__sub_I_TaskCar.cpp");
void L05Init_TaskGoTo() asm("_GLOBAL__sub_I_TaskGoTo.cpp");
void L05Init_TaskJumpFall() asm("_GLOBAL__sub_I_TaskJumpFall.cpp");
void L05Init_TaskSeekEntity() asm("_GLOBAL__sub_I_TaskSeekEntity.cpp");
void L05Init_formation() asm("_GLOBAL__sub_I_formation.cpp");
void L05Init_messages() asm("_GLOBAL__sub_I_messages.cpp");
void L05Init_text() asm("_GLOBAL__sub_I_text.cpp");
void L05Init_Automobile() asm("_GLOBAL__sub_I_Automobile.cpp");
void L05Init_Bike() asm("_GLOBAL__sub_I_Bike.cpp");
void L05Init_boat() asm("_GLOBAL__sub_I_boat.cpp");
void L05Init_handlingMgr() asm("_GLOBAL__sub_I_handlingMgr.cpp");
void L05Init_Heli() asm("_GLOBAL__sub_I_Heli.cpp");
void L05Init_Planes() asm("_GLOBAL__sub_I_Planes.cpp");
void L05Init_Vehicle() asm("_GLOBAL__sub_I_Vehicle.cpp");
void L05Init_VehicleAnimGroupData() asm("_GLOBAL__sub_I_VehicleAnimGroupData.cpp");
void L05Init_WaterCreatures() asm("_GLOBAL__sub_I_WaterCreatures.cpp");
void L05Init_WaterLevel() asm("_GLOBAL__sub_I_WaterLevel.cpp");
void L05Init_PlantSurfPropMgr() asm("_GLOBAL__sub_I_PlantSurfPropMgr.cpp");
void L05Init_2dEffect() asm("_GLOBAL__sub_I_2dEffect.cpp");
void L05Init_birds() asm("_GLOBAL__sub_I_birds.cpp");
void L05Init_clouds() asm("_GLOBAL__sub_I_clouds.cpp");
void L05Init_Coronas() asm("_GLOBAL__sub_I_Coronas.cpp");
void L05Init_fluff() asm("_GLOBAL__sub_I_fluff.cpp");
void L05Init_font() asm("_GLOBAL__sub_I_font.cpp");
void L05Init_PostEffects() asm("_GLOBAL__sub_I_PostEffects.cpp");
void L05Init_RealTimeShadow() asm("_GLOBAL__sub_I_RealTimeShadow.cpp");
void L05Init_Shadows() asm("_GLOBAL__sub_I_Shadows.cpp");
void L05Init_skidmarks() asm("_GLOBAL__sub_I_skidmarks.cpp");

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

// __cxx_global_array_dtor bodies registered by the ctors above
// (batch4: implemented from disasm ab39a4ce; leaf PLT-sink
// sequences over the real mangled globals, reverse order).
// 0x236ED8 PedGroup: ms_groups[7..0] stride 0x4A0, per group
// CPedGroupIntelligence::Flush(+0x60) then
// CPedGroupMembership::Flush(+0x10).
void GlobalArrayDtor_PedGroup();
// 0x23755C TaskBasic: ms_taskSequence[63..0] stride 0x70, per
// element store CTaskComplexSequence vtable+0x10 at +0,
// Flush(elem), CTaskComplex D2(elem).
void GlobalArrayDtor_TaskBasic();
// 0x237F7C Vehicle: CColModel D1 on m_aSpecialColModel[3..0],
// stride 0x38.
void GlobalArrayDtor_Vehicle();
// 0x238EB4 fluff: CMatrix D1 on CEscalators::aArray[31..0]
// +0x30, stride 0x208.
void GlobalArrayDtor_Fluff();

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
// vecRCBaronGunPos @ 0xCB2FDC adalah objek yang sama dengan
// copy lokal Planes L05VecRCBaronGunPos_Planes (adapter wave26
// memetakan alamat itu ke simbol lokal tersebut); asm label
// mengikat deklarasi ini ke storage itu, bukan storage kedua
// yang tak terdefinisi.
extern unsigned char vecRCBaronGunPos[12]
    asm("_ZN13gtasa_lib_l0526L05VecRCBaronGunPos_PlanesE");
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
// Definisi rev-nya static di Shadows.cpp (_ZL24.../_ZL28...);
// asm label mengikat referensi chunk ke storage itu, bukan ke
// simbol tak-terdefinisi yang mengikat objek libGTASA.so asli.
extern float MAX_DISTANCE_PED_SHADOWS asm("_ZL24MAX_DISTANCE_PED_SHADOWS");
extern float MAX_DISTANCE_PED_SHADOWS_SQR
    asm("_ZL28MAX_DISTANCE_PED_SHADOWS_SQR");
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

void _ZN21CPedGroupIntelligence5FlushEv(void*);
void _ZN19CPedGroupMembership5FlushEv(void*);
void _ZN20CTaskComplexSequence5FlushEv(void*);
void _ZN12CTaskComplexD2Ev(void*);
void _ZN7CMatrixD1Ev(void*);

// Vtable (alamat+0x10 disimpan sebagai vptr, TERAMATI).
extern unsigned char _ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans[];
extern unsigned char _ZTV42CPedGroupDefaultTaskAllocatorFollowLimited[];
extern unsigned char _ZTV39CPedGroupDefaultTaskAllocatorStandStill[];
extern unsigned char _ZTV33CPedGroupDefaultTaskAllocatorChat[];
extern unsigned char _ZTV35CPedGroupDefaultTaskAllocatorRandom[];
extern unsigned char _ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar[];
extern unsigned char _ZTV20CTaskComplexSequence[];
}  // extern "C"
