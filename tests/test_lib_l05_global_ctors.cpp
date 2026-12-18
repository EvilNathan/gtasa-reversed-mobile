// Host test L05 global ctors (reversed, NOT verified).
// Stub externals HANYA di file ini: storage global game,
// konstruktor/destruktor class (mencatat panggilan + marker),
// vtable, hook L05RegisterAtexit.
#undef NDEBUG
#include "../source/library/global_ctors/L05GlobalCtors.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace gtasa_lib_l05;

static std::map<std::string, int> g_calls;
static std::vector<std::string> g_atexit;
static void note(const char* n, void* obj) {
    g_calls[n]++;
    if (obj) static_cast<unsigned char*>(obj)[0] = 0xA5;
}
extern "C" int L05RegisterAtexit(DtorFn, void* obj, const char* name) {
    g_atexit.push_back(std::string(name) + (obj ? "" : " (null)"));
    return 0;
}
extern "C" {
alignas(8) unsigned char _ZN12CCutsceneMgr23ms_cutsceneAssociationsE[32];
alignas(8) unsigned char _ZN6CGangs4GangE[160];
alignas(8) unsigned char aStdBonePosisions[3636];
alignas(8) unsigned char vecTestTemp[12];
alignas(8) unsigned char _ZN13CPedAttractor8ms_tasksE[16];
alignas(8) unsigned char _ZN20CPedShelterAttractor16ms_displacementsE[16];
alignas(8) unsigned char _ZN10CPedGroups9ms_groupsE[9472];
alignas(8) unsigned char g_InterestingEvents[376];
alignas(8) unsigned char _ZN22CPedScriptedTaskRecord16ms_scriptedTasksE[5120];
alignas(8) unsigned char g_boneNodeMan[24600];
alignas(8) unsigned char g_ikChainMan[3888];
alignas(8) unsigned char _ZN6CCover26m_ListOfProcessedBuildingsE[8];
alignas(8) unsigned char _ZN16CTaskSimpleFight17m_sStrikeColModelE[56];
alignas(8) unsigned char _ZN16CTaskSimpleFight16m_sStrikeColDataE[88];
alignas(8) unsigned char _ZN14CTaskSequences15ms_taskSequenceE[7168];
alignas(8) unsigned char _ZN23CScriptedBrainTaskStore10ms_entriesE[1152];
alignas(8) unsigned char _ZN28CTaskComplexFollowPointRoute13ms_pointRouteE[100];
alignas(8) unsigned char _ZN10CFormation14m_DestinationsE[316];
alignas(8) unsigned char _ZN10CFormation17m_DestinationPedsE[248];
alignas(8) unsigned char _ZN10CFormation6m_PedsE[248];
alignas(8) unsigned char _ZN9CMessages14PreviousBriefsE[960];
alignas(8) unsigned char TheText[2736];
alignas(8) unsigned char GxtErrorString[50];
alignas(8) unsigned char DOZER_COL_PIVOT[12];
alignas(8) unsigned char PACKER_COL_PIVOT[12];
alignas(8) unsigned char TIGER_GUN_POS[12];
alignas(8) unsigned char vecTestResistance[12];
alignas(8) unsigned char vecBmxHandleBarPos[12];
alignas(8) unsigned char vecMtbHandleBarPos[12];
alignas(8) unsigned char vecChopperHandleBarPos[12];
alignas(8) unsigned char vecTweakHandleBarPos[12];
alignas(8) unsigned char vecTweakHandleBarPos2[12];
alignas(8) unsigned char mod_HandlingManager[50724];
alignas(8) unsigned char _ZN11CAutomobile15vecHunterGunPosE[12];
alignas(8) unsigned char vecRCBaronGunPos[12];
alignas(8) unsigned char _ZN8CVehicle18m_aSpecialColModelE[224];
alignas(8) unsigned char g_waterCreatureMan[9272];
alignas(8) unsigned char _ZN11CWaterLevel13m_WaterFogColE[4];
alignas(8) unsigned char _ZN11CWaterLevel19m_WaterFogInsideColE[4];
alignas(8) unsigned char _ZN17CPlantSurfPropMgr13m_SurfPropTabE[7068];
alignas(8) unsigned char _ZN18CScripted2dEffects12ms_userListsE[2304];
alignas(8) unsigned char _ZN18CScripted2dEffects14ms_effectPairsE[9472];
alignas(8) unsigned char _ZN11CEscalators6aArrayE[16640];
alignas(8) unsigned char _ZN5CFont6SpriteE[24];
alignas(8) unsigned char _ZN5CFont9PS2SpriteE[120];
alignas(8) unsigned char _ZN12CPostEffects20m_NightVisionMainColE[4];
alignas(8) unsigned char _ZN12CPostEffects19m_InfraredVisionColE[4];
alignas(8) unsigned char _ZN12CPostEffects23m_InfraredVisionMainColE[4];
alignas(8) unsigned char _ZN12CPostEffects9m_CCTVcolE[4];
alignas(8) unsigned char _ZN12CPostEffects10m_waterColE[4];
alignas(8) unsigned char _ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE[4];
alignas(8) unsigned char _ZN12CPostEffects29m_fNightVisionSwitchOnFXCountE[4];
alignas(8) unsigned char _ZN12CPostEffects21m_HeatHazeFXScanSizeXE[4];
alignas(8) unsigned char _ZN12CPostEffects23m_HeatHazeFXRenderSizeXE[4];
alignas(8) unsigned char _ZN12CPostEffects21m_HeatHazeFXScanSizeYE[4];
alignas(8) unsigned char _ZN12CPostEffects23m_HeatHazeFXRenderSizeYE[4];
alignas(8) unsigned char _ZN12CPostEffects28m_DarknessFilterAlphaDefaultE[4];
alignas(8) unsigned char _ZN12CPostEffects21m_DarknessFilterAlphaE[4];
alignas(8) unsigned char _ZN12CPostEffects18m_RadiosityPixelsXE[4];
alignas(8) unsigned char _ZN12CPostEffects18m_RadiosityPixelsYE[4];
alignas(8) unsigned char RsGlobal[64];
alignas(8) unsigned char g_realTimeShadowMan[368];
alignas(8) unsigned char _ZN14MobileSettings8settingsE[256];
alignas(8) unsigned char SKID_COLOR_DEFAULT[4];
alignas(8) unsigned char SKID_COLOR_SAND[4];
alignas(8) unsigned char SKID_COLOR_MUD[4];
alignas(8) unsigned char SKID_COLOR_BLOOD[4];
alignas(8) unsigned char _ZN16CTaskSimpleClimb16ms_ClimbColModelE[56];
alignas(8) unsigned char _ZN16CTaskSimpleClimb18ms_StandupColModelE[56];
alignas(8) unsigned char _ZN16CTaskSimpleClimb16ms_VaultColModelE[56];
alignas(8) unsigned char _ZN16CTaskSimpleClimb19ms_FindEdgeColModelE[56];
float _ZN5CBoat13WAKE_LIFETIMEE;
float fTimeMult;
float MAX_DISTANCE_PED_SHADOWS;
float MAX_DISTANCE_PED_SHADOWS_SQR;
alignas(8) unsigned char _ZTV43CPedGroupDefaultTaskAllocatorFollowAnyMeans[64];
alignas(8) unsigned char _ZTV42CPedGroupDefaultTaskAllocatorFollowLimited[64];
alignas(8) unsigned char _ZTV39CPedGroupDefaultTaskAllocatorStandStill[64];
alignas(8) unsigned char _ZTV33CPedGroupDefaultTaskAllocatorChat[64];
alignas(8) unsigned char _ZTV35CPedGroupDefaultTaskAllocatorRandom[64];
alignas(8) unsigned char _ZTV43CPedGroupDefaultTaskAllocatorSitInLeaderCar[64];
alignas(8) unsigned char _ZTV20CTaskComplexSequence[64];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE[8];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE[8];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE[8];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE[8];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE[8];
alignas(8) unsigned char _ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE[8];
alignas(8) unsigned char _ZN29CTaskComplexFollowPatrolRoute14ms_patrolRouteE[420];
alignas(8) unsigned char _ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE[132];
alignas(8) unsigned char _ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE[4440];
alignas(8) unsigned char _ZN12CPostEffects32m_fInfraredVisionSwitchOnFXCountE[4];
void _ZN5CRGBAC1Ehhhh(void* o, unsigned char r, unsigned char g,
                       unsigned char b, unsigned char a) {
    g_calls["CRGBA"]++;
    unsigned char* p = static_cast<unsigned char*>(o);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
}
#define STUB(name) void name(void* o) { note(#name, o); }
STUB(_ZN20CAnimBlendAssocGroupC1Ev)
STUB(_ZN20CAnimBlendAssocGroupD1Ev)
STUB(_ZN21CPedGroupIntelligenceC2Ev)
STUB(_ZN18CInterestingEventsC2Ev)
STUB(_ZN18CInterestingEventsD2Ev)
STUB(_ZN10ListItem_cC2Ev)
STUB(_ZN6List_cC1Ev)
STUB(_ZN17BoneNodeManager_cD2Ev)
STUB(_ZN16IKChainManager_cC2Ev)
STUB(_ZN16IKChainManager_cD2Ev)
STUB(_ZN18CPtrListDoubleLinkD2Ev)
STUB(_ZN9CColModelC1Ev)
STUB(_ZN9CColModelD1Ev)
STUB(_ZN14CCollisionDataC1Ev)
STUB(_ZN12CTaskComplexC2Ev)
STUB(_ZN21CPedGroupIntelligence5FlushEv)
STUB(_ZN19CPedGroupMembership5FlushEv)
STUB(_ZN20CTaskComplexSequence5FlushEv)
STUB(_ZN12CTaskComplexD2Ev)
STUB(_ZN7CMatrixD1Ev)
STUB(_ZN12CPatrolRouteD2Ev)
STUB(_ZN13cTransmissionC1Ev)
STUB(_ZN22WaterCreatureManager_cD2Ev)
STUB(_ZN9CSprite2dC1Ev)
STUB(_ZN22CRealTimeShadowManagerD2Ev)
STUB(_ZN5CTextD2Ev)
STUB(_ZN6SArrayIPK5CTaskED2Ev)
STUB(_ZN6SArrayI7CVectorED2Ev)
}  // extern "C"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %d %s\n", __LINE__, #cond); failures++; } } while (0)
static std::uint64_t get64(const unsigned char* p, std::size_t off) {
    std::uint64_t v; std::memcpy(&v, p + off, 8); return v;
}
static std::uint32_t get32(const unsigned char* p, std::size_t off) {
    std::uint32_t v; std::memcpy(&v, p + off, 4); return v;
}
static float getF(const unsigned char* p, std::size_t off) {
    float v; std::memcpy(&v, p + off, 4); return v;
}
static void poison(unsigned char* p, std::size_t n) {
    std::memset(p, 0xEE, n);
}

int main() {
    // Persiapan input eksternal.
    _ZN5CBoat13WAKE_LIFETIMEE = 2.4f;
    std::int32_t rsW = 1280, rsH = 896;
    std::memcpy(RsGlobal + 8, &rsW, 4);
    std::memcpy(RsGlobal + 0xc, &rsH, 4);
    std::int32_t setting = 2;
    std::memcpy(_ZN14MobileSettings8settingsE + 0xd8, &setting, 4);
    float fxTime = 3.5f, alphaDef = 0.75f;
    std::memcpy(_ZN12CPostEffects28m_fNightVisionSwitchOnFXTimeE,
                &fxTime, 4);
    std::memcpy(_ZN12CPostEffects28m_DarknessFilterAlphaDefaultE,
                &alphaDef, 4);
    poison(_ZN6CGangs4GangE, sizeof(_ZN6CGangs4GangE));
    poison(_ZN9CMessages14PreviousBriefsE,
           sizeof(_ZN9CMessages14PreviousBriefsE));
    poison(TheText, sizeof(TheText));
    poison(mod_HandlingManager, 64);

    // Jalankan ke-45 init.
    L05Init_CutsceneMgr_overlay();
    L05Init_Init_overlay();
    L05Init_GenericGameStorage_overlap();
    L05Init_savegame_overlay();
    L05Init_Gangs();
    L05Init_Ped();
    L05Init_PedAttractor();
    L05Init_PedFight();
    L05Init_PedGroup();
    L05Init_PedIntelligence();
    L05Init_PedTaskRecord();
    L05Init_Population();
    L05Init_BoneNode();
    L05Init_IKChain();
    L05Init_cover();
    L05Init_TaskAttack();
    L05Init_TaskBasic();
    L05Init_TaskCar();
    L05Init_TaskGoTo();
    L05Init_TaskJumpFall();
    L05Init_TaskSeekEntity();
    L05Init_formation();
    L05Init_messages();
    L05Init_text();
    L05Init_Automobile();
    L05Init_Bike();
    L05Init_boat();
    L05Init_handlingMgr();
    L05Init_Heli();
    L05Init_Planes();
    L05Init_Vehicle();
    L05Init_VehicleAnimGroupData();
    L05Init_WaterCreatures();
    L05Init_WaterLevel();
    L05Init_PlantSurfPropMgr();
    L05Init_2dEffect();
    L05Init_birds();
    L05Init_clouds();
    L05Init_Coronas();
    L05Init_fluff();
    L05Init_font();
    L05Init_PostEffects();
    L05Init_RealTimeShadow();
    L05Init_Shadows();
    L05Init_skidmarks();

    // COLMISSION* di 17 TU.
    CHECK(L05Col_Init_overlay[0] == 0xff && L05Col_Init_overlay[5] == 0xff);
    CHECK(L05Col_Shadows[11] == 100 && L05Col_Coronas[12] == 0xff);
    CHECK(g_calls["CRGBA"] == 79);
    // dupPos / bone positions.
    CHECK(L05DupPos[0] < -2080.0f && L05DupPos[68] > 35.4f);
    CHECK(getF(aStdBonePosisions, 0x2c) == 0.4f);
    CHECK(getF(aStdBonePosisions, 0x17c) == 0.5f);
    CHECK(getF(vecTestTemp, 8) == -1.0f);
    // Gangs: byte0=ff, byte1 tak disentuh (0xEE), qword+4=0.
    CHECK(_ZN6CGangs4GangE[0] == 0xff && _ZN6CGangs4GangE[1] == 0xEE);
    CHECK(get64(_ZN6CGangs4GangE, 16 + 4) == 0);
    // PedGroup.
    CHECK(get64(_ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE, 0) ==
          reinterpret_cast<std::uintptr_t>(
              _ZTV33CPedGroupDefaultTaskAllocatorChat + 0x10));
    unsigned char* grp = _ZN10CPedGroups9ms_groupsE + 7 * 0x4a0;
    CHECK(getF(grp, 0x58) == 60.0f && grp[8] == 1 && grp[0x498] == 0);
    CHECK(get64(grp, 0x10) == reinterpret_cast<std::uintptr_t>(grp));
    CHECK(get64(grp, 0x60) == reinterpret_cast<std::uintptr_t>(grp));
    CHECK(g_calls["_ZN21CPedGroupIntelligenceC2Ev"] == 8);
    // Loop ctor counts.
    CHECK(g_calls["_ZN10ListItem_cC2Ev"] == 256);
    CHECK(g_calls["_ZN6List_cC1Ev"] == 131);
    CHECK(g_calls["_ZN12CTaskComplexC2Ev"] == 64);
    CHECK(g_calls["_ZN13cTransmissionC1Ev"] == 210);
    CHECK(g_calls["_ZN9CSprite2dC1Ev"] == 18);
    CHECK(g_calls["_ZN9CColModelC1Ev"] == 10);
    CHECK(g_calls["_ZN14CCollisionDataC1Ev"] == 2);
    // handlingMgr quirk: memset sesudah ctor menimpa marker.
    CHECK(mod_HandlingManager[0x40] == 0 && mod_HandlingManager[0] == 0);
    // PedTaskRecord / messages / userLists pola -1.
    CHECK(get32(_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE, 0) ==
          0xffffffffu);
    CHECK(get32(_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE, 0x20) == 3);
    CHECK(get64(_ZN9CMessages14PreviousBriefsE, 0) ==
          0xEEEEEEEEEEEEEEEEull);
    CHECK(get64(_ZN9CMessages14PreviousBriefsE, 0x10) == ~std::uint64_t{0});
    CHECK(get64(_ZN18CScripted2dEffects12ms_userListsE, 0x24) ==
          ~std::uint64_t{0});
    CHECK(_ZN18CScripted2dEffects12ms_userListsE[0x44] == 0);
    CHECK(get32(_ZN18CScripted2dEffects14ms_effectPairsE, 0x20) ==
          0xffffffffu);
    // text.
    CHECK(TheText[0x40] == 'e' && TheText[0x41] == 0);
    CHECK(TheText[0x42] == 0xEE);  // tidak disentuh
    CHECK(GxtErrorString[0x31] == 0);
    // boat / Shadows / PostEffects.
    CHECK(fTimeMult == 1.2f / 2.4f);
    CHECK(MAX_DISTANCE_PED_SHADOWS == 15.0f);
    CHECK(MAX_DISTANCE_PED_SHADOWS_SQR == 225.0f);
    CHECK(get32(_ZN12CPostEffects21m_HeatHazeFXScanSizeXE, 0) == 48);
    CHECK(get32(_ZN12CPostEffects21m_HeatHazeFXScanSizeYE, 0) == 48);
    CHECK(get32(_ZN12CPostEffects18m_RadiosityPixelsXE, 0) == 1280);
    CHECK(getF(_ZN12CPostEffects21m_DarknessFilterAlphaE, 0) == 0.75f);
    // Vektor kendaraan.
    CHECK(getF(DOZER_COL_PIVOT, 4) == 1.0f);
    CHECK(L05S_HunterGunPos[1] == 4.41f);
    CHECK(getF(_ZN11CAutomobile15vecHunterGunPosE, 8) == -1.3f);
    CHECK(getF(vecBmxHandleBarPos, 8) == 0.525f);
    // ms_offsets & g_PedIkDiffDot.
    CHECK(getF(_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE,
               0) == -1.0f);
    CHECK(L05GPedIkDiffDot > 0.92f && L05GPedIkDiffDot < 0.93f);
    // atexit: total registrasi.
    CHECK(g_atexit.size() == 29);
    int arrayDtors = 0;
    for (auto& s : g_atexit)
        if (s.find("__cxx_global_array_dtor") != std::string::npos)
            arrayDtors++;
    CHECK(arrayDtors == 12);

    // Batch4 array dtors (disasm ab39a4ce): counts + marker
    // positions (stub note() writes 0xA5 at obj[0]).
    g_calls.clear();
    for (int i = 0; i < 8; ++i) {
        unsigned char* g = _ZN10CPedGroups9ms_groupsE + i * 0x4a0;
        g[0x10] = 0; g[0x60] = 0;
    }
    GlobalArrayDtor_PedGroup();
    CHECK(g_calls["_ZN21CPedGroupIntelligence5FlushEv"] == 8);
    CHECK(g_calls["_ZN19CPedGroupMembership5FlushEv"] == 8);
    CHECK(_ZN10CPedGroups9ms_groupsE[0x60] == 0xA5);
    CHECK(_ZN10CPedGroups9ms_groupsE[7 * 0x4a0 + 0x10] == 0xA5);
    g_calls.clear();
    GlobalArrayDtor_TaskBasic();
    CHECK(g_calls["_ZN20CTaskComplexSequence5FlushEv"] == 64);
    CHECK(g_calls["_ZN12CTaskComplexD2Ev"] == 64);
    // vptr stored before Flush/D2 markers: bytes 1..7 remain
    // CTaskComplexSequence vtable+0x10.
    {
        std::uintptr_t want = reinterpret_cast<std::uintptr_t>(
            _ZTV20CTaskComplexSequence + 0x10);
        std::uintptr_t got = get64(_ZN14CTaskSequences15ms_taskSequenceE, 0);
        CHECK((got & ~std::uintptr_t{0xFF}) ==
              (want & ~std::uintptr_t{0xFF}));
        CHECK((got & 0xFF) == 0xA5);
    }
    g_calls.clear();
    GlobalArrayDtor_Vehicle();
    CHECK(g_calls["_ZN9CColModelD1Ev"] == 4);
    CHECK(_ZN8CVehicle18m_aSpecialColModelE[3 * 0x38] == 0xA5);
    g_calls.clear();
    GlobalArrayDtor_Fluff();
    CHECK(g_calls["_ZN7CMatrixD1Ev"] == 32);
    CHECK(_ZN11CEscalators6aArrayE[0x30] == 0xA5);
    CHECK(_ZN11CEscalators6aArrayE[31 * 0x208 + 0x30] == 0xA5);
    std::printf("atexit=%zu array=%d failures=%d\n", g_atexit.size(),
                arrayDtors, failures);
    return failures ? 1 : 0;
}
