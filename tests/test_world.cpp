// Host tests for CWorld (reversed, not verified). External
// functions are stubbed here only, with their original mangled
// names via asm labels.
#include "../source/game/Core/World.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// --- configurable stub state ---
static bool g_colHit = false;
static float g_colDist = 0.5f;
static int g_addMoving = 0, g_removeMoving = 0;
static int g_removePed = 0, g_startFire = 0, g_extinguishCar = 0;
static int g_objectDamage = 0, g_tryExplode = 0, g_inflict = 0;
static float g_lastObjectDamage = 0.0f;
static void* g_playerPed = nullptr;
static void* g_playerVehicle = nullptr;
static bool g_isTag = false;
static uint8 g_tagAlpha = 0;
static CColModel g_stubColModel;

// --- variables (original symbols) ---
uint16 MI_FENCE = 9001, MI_FENCE2 = 9002, MI_ATM = 9003;
uint16 MI_FIRE_HYDRANT = 9004, MI_BUOY = 9005;
uint16 MI_PARKINGMETER = 9101, MI_PHONEBOOTH1 = 9102, MI_WASTEBIN = 9103;
uint16 MI_BIN = 9104, MI_POSTBOX1 = 9105, MI_NEWSSTAND = 9106;
uint16 MI_TRAFFICCONE = 9107, MI_DUMP1 = 9108;
uint16 MI_ROADWORKBARRIER1 = 9109, MI_ROADBLOCKFUCKEDCAR1 = 9110;
uint16 MI_ROADBLOCKFUCKEDCAR2 = 9111, MI_BUSSIGN1 = 9112;
uint16 MI_NOPARKINGSIGN1 = 9113, MI_PHONESIGN = 9114;
uint16 MI_BOLLARDLIGHT = 9115, MI_PARKTABLE = 9116;
uint16 MI_PARKINGMETER2 = 9117, MI_TELPOLE02 = 9118, MI_PARKBENCH = 9119;
uint16 MI_BARRIER1 = 9120, MI_SINGLESTREETLIGHTS1 = 9121;
uint16 MI_SINGLESTREETLIGHTS2 = 9122, MI_SINGLESTREETLIGHTS3 = 9123;
uint16 MI_TRAFFICLIGHTS_MIAMI = 9124, MI_TRAFFICLIGHTS_VEGAS = 9125;
uint16 MI_TRAFFICLIGHTS_TWOVERTICAL = 9126, MI_TRAFFICLIGHTS_3 = 9127;
uint16 MI_TRAFFICLIGHTS_4 = 9128, MI_TRAFFICLIGHTS_5 = 9129;
uint16 MI_MLAMPPOST = 9130, MI_STREETLAMP1 = 9131, MI_STREETLAMP2 = 9132;
int32 MIs[256];
float WORLD_PLAYER_SHIFT_DAMPING = 0.9f;
int32 FilledColPointIndex;
char gString[256];
char gCurCamColVars[64];
char gFireManager[64];
char g_fx[64];
char g_ikChainMan[64];
char g_LoadMonitor[64];
char ThePaths[0x2000];
char gaTempSphereColPoints[32 * 0x2C];

void* g_modelInfoPtrs[20000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};
extern "C" {
int32 stub_colCrossings asm("_ZN10CCollision27ms_iProcessLineNumCrossingsE") = 0;
uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1000;
float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE") = 0;
uint8 stub_skipFrame asm("_ZN6CTimer21bSkipProcessThisFrameE") = 0;
int32 stub_chid asm("_ZN4CHID20currentInstanceIndexE") = 0;
int32 stub_cutsceneStatus asm("_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE") = 0;
uint8 stub_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE") = 0;
char stub_cutsceneObjects[50 * 8] asm("_ZN12CCutsceneMgr19ms_pCutsceneObjectsE");
char stub_activeGroups[8] asm("_ZN10CPedGroups15ms_activeGroupsE");
char stub_groups[8 * 0x4A0] asm("_ZN10CPedGroups9ms_groupsE");
}

// Pools: layout matches CPoolStub in World.cpp.
struct TestPool {
    char* m_pObjects;
    uint8* m_pFlags;
    int32 m_nSize;
    int32 m_nFirstFree;
    uint32 m_bOwnsArrays;
    uint32 m_bLocked;
};
static TestPool g_pedPool{nullptr, nullptr, 0, 0, 0, 0};
static TestPool g_vehiclePool{nullptr, nullptr, 0, 0, 0, 0};
static TestPool g_objectPool{nullptr, nullptr, 0, 0, 0, 0};
static TestPool g_dummyPool{nullptr, nullptr, 0, 0, 0, 0};
extern "C" {
TestPool* stub_pedPool asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
TestPool* stub_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE") = &g_vehiclePool;
TestPool* stub_objectPool asm("_ZN6CPools14ms_pObjectPoolE") = &g_objectPool;
TestPool* stub_dummyPool asm("_ZN6CPools13ms_pDummyPoolE") = &g_dummyPool;
}

// --- functional stubs ---
#define STUB(ret, name, mangled, ...)                                   \
    ret name(__VA_ARGS__) asm(mangled);                                 \
    ret name(__VA_ARGS__)

STUB(void, stub_placeable_ctor, "_ZN10CPlaceableC1Ev", void* self) {
    std::memset(static_cast<char*>(self) + 8, 0, 0x18);
}
STUB(void, stub_placeable_dtor, "_ZN10CPlaceableD1Ev", void*) {}
STUB(void, stub_entity_ctor, "_ZN7CEntityC1Ev", void* self) {
    std::memset(static_cast<char*>(self) + 0x20, 0, 0x40);
}
STUB(void, stub_entity_dtor, "_ZN7CEntityD1Ev", void*) {}
STUB(void, stub_allocate_matrix, "_ZN10CPlaceable14AllocateMatrixEv",
     void* self) {
    auto** mat = reinterpret_cast<void**>(static_cast<char*>(self) + 0x18);
    *mat = std::calloc(1, 0x50);
    float* f = static_cast<float*>(*mat);
    f[0] = f[5] = f[10] = 1.0f;
}
STUB(void, stub_update_matrix, "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
     const void*, void*) {}
STUB(void, stub_update_rw_matrix_t,
     "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
     const void*, void*) {}
STUB(void, stub_update_rw_matrix_m, "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
     const void*, void*) {}
STUB(void, stub_matrix_set_translate, "_ZN7CMatrix12SetTranslateEfff",
     void* self, float x, float y, float z) {
    float* f = static_cast<float*>(self);
    f[0] = f[5] = f[10] = 1.0f;
    f[12] = x; f[13] = y; f[14] = z;
}
STUB(void, stub_matrix_dtor, "_ZN7CMatrixD1Ev", void*) {}
STUB(CVector, stub_multiply_mat_vec, "_Z11Multiply3x3RK7CMatrixRK7CVector",
     const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
STUB(CVector, stub_multiply_vec_mat, "_Z11Multiply3x3RK7CVectorRK7CMatrix",
     const CVector& v, const CMatrix& m) {
    return CVector(v.x * m.xx + v.y * m.yx + v.z * m.zx,
                   v.x * m.xy + v.y * m.yy + v.z * m.zy,
                   v.x * m.xz + v.y * m.yz + v.z * m.zz);
}
STUB(CVector, stub_matrix_mul_vec, "_ZmlRK7CMatrixRK7CVector",
     const CMatrix& m, const CVector& v) {
    CVector r = stub_multiply_mat_vec(m, v);
    return CVector(r.x + m.tx, r.y + m.ty, r.z + m.tz);
}
STUB(void, stub_colmodel_ctor, "_ZN9CColModelC1Ev", void* self) {
    std::memset(self, 0, 0x38);
}
STUB(void, stub_colmodel_dtor, "_ZN9CColModelD1Ev", void*) {}
STUB(void, stub_coldata_ctor, "_ZN14CCollisionDataC1Ev", void* self) {
    std::memset(self, 0, 0x58);
}
STUB(void, stub_colline_ctor, "_ZN8CColLineC1ERK7CVectorS2_",
     void* self, const CVector& a, const CVector& b) {
    float* f = static_cast<float*>(self);
    f[0] = a.x; f[1] = a.y; f[2] = a.z;
    f[4] = b.x; f[5] = b.y; f[6] = b.z;
}
STUB(void, stub_colsphere_set, "_ZN10CColSphere3SetEfRK7CVectorhhh",
     void* self, float r, const CVector& c, uint8, uint8, uint8) {
    float* f = static_cast<float*>(self);
    f[0] = c.x; f[1] = c.y; f[2] = c.z; f[3] = r;
}
STUB(void, stub_colbox_set, "_ZN7CColBox3SetERK7CVectorS2_hhh",
     void* self, const CVector& mn, const CVector& mx, uint8, uint8,
     uint8) {
    float* f = static_cast<float*>(self);
    f[0] = mn.x; f[1] = mn.y; f[2] = mn.z;
    f[3] = mx.x; f[4] = mx.y; f[5] = mx.z;
}
STUB(void*, stub_colpoint_assign, "_ZN9CColPointaSERKS_",
     void* self, const void* other) {
    std::memcpy(self, other, 0x2C);
    return self;
}
STUB(CVector, stub_bound_centre, "_ZNK7CEntity14GetBoundCentreEv",
     const void* self) {
    const auto* e = static_cast<const CEntity*>(self);
    return e->GetPosition();
}
STUB(CColModel*, stub_get_colmodel, "_ZN7CEntity11GetColModelEv", void*) {
    return &g_stubColModel;
}
STUB(bool, stub_test_sphere_box, "_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox",
     const void*, const void*) { return g_colHit; }
STUB(bool, stub_test_los,
     "_ZN10CCollision15TestLineOfSightERK8CColLineRK7CMatrixR9CColModelbb",
     const void*, const void*, const void*, bool, bool) {
    return g_colHit;
}
STUB(bool, stub_process_los,
     "_ZN10CCollision18ProcessLineOfSightERK8CColLineRK7CMatrixR9CColModelR9CColPointRfbb",
     const void*, const void*, const void*, void* colPoint, float* dist,
     bool, bool) {
    if (!g_colHit || g_colDist >= *dist)
        return false;
    *dist = g_colDist;
    float* f = static_cast<float*>(colPoint);
    f[0] = 1.0f; f[1] = 2.0f; f[2] = 3.0f;
    f[4] = -1.0f; f[5] = 0.0f; f[6] = 0.0f;
    return true;
}
STUB(bool, stub_process_vertical,
     "_ZN10CCollision19ProcessVerticalLineERK8CColLineRK7CMatrixR9CColModelR9CColPointRfbbP15CStoredCollPoly",
     const void*, const void*, const void*, void* colPoint, float* dist,
     bool, bool, void*) {
    if (!g_colHit)
        return false;
    *dist = g_colDist;
    float* f = static_cast<float*>(colPoint);
    f[0] = 0.0f; f[1] = 0.0f; f[2] = 7.0f;
    return true;
}
STUB(bool, stub_process_colmodels,
     "_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb",
     const void*, const void*, const void*, const void*, void*, void*,
     void*, bool) { return g_colHit; }
STUB(bool, stub_process_sphere_box,
     "_ZN10CCollision16ProcessSphereBoxERK10CColSphereRK7CColBoxR9CColPointRf",
     const void*, const void*, void*, float*) { return g_colHit; }
STUB(void, stub_flush_single, "_ZN18CPtrListSingleLink5FlushEv",
     void* self) {
    auto* list = static_cast<CPtrList*>(self);
    CPtrNode* node = list->m_pHead;
    while (node) {
        CPtrNode* next = node->m_pNext;
        delete static_cast<CPtrNodeSingleLink*>(node);
        node = next;
    }
    list->m_pHead = nullptr;
}
STUB(void, stub_flush_double, "_ZN18CPtrListDoubleLink5FlushEv",
     void* self) {
    auto* list = static_cast<CPtrList*>(self);
    CPtrNode* node = list->m_pHead;
    while (node) {
        CPtrNode* next = node->m_pNext;
        delete static_cast<CPtrNodeDoubleLink*>(node);
        node = next;
    }
    list->m_pHead = nullptr;
}
STUB(void, stub_add_moving, "_ZN9CPhysical15AddToMovingListEv", void*) {
    ++g_addMoving;
}
STUB(void, stub_remove_moving, "_ZN9CPhysical20RemoveFromMovingListEv",
     void*) { ++g_removeMoving; }
STUB(bool, stub_is_tag, "_ZN11CTagManager5IsTagEPK7CEntity", const void*) {
    return g_isTag;
}
STUB(int32, stub_get_alpha, "_ZN11CTagManager8GetAlphaEP7CEntity", void*) {
    return g_tagAlpha;
}
STUB(void, stub_set_alpha, "_ZN11CTagManager8SetAlphaEP7CEntityh",
     void*, uint8 alpha) { g_tagAlpha = alpha; }
STUB(void*, stub_find_player_ped, "_Z13FindPlayerPedi", int32) {
    return g_playerPed;
}
STUB(void*, stub_find_player_vehicle, "_Z17FindPlayerVehicleib",
     int32, bool) { return g_playerVehicle; }
STUB(void*, stub_find_player_wanted, "_Z16FindPlayerWantedi", int32) {
    static char wanted[64];
    return wanted;
}
STUB(void, stub_update_anim, "_ZN7CEntity10UpdateAnimEv", void*) {}
STUB(void, stub_update_rw_frame, "_ZN7CEntity13UpdateRwFrameEv", void*) {}
STUB(void, stub_register_ref, "_ZN7CEntity17RegisterReferenceEPPS_",
     void*, void*) {}
STUB(void, stub_cleanup_ref, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
     void*, void*) {}
STUB(bool, stub_ped_is_player, "_ZNK4CPed8IsPlayerEv", const void* self) {
    return self == g_playerPed;
}
STUB(bool, stub_ped_is_alive, "_ZNK4CPed7IsAliveEv", const void*) {
    return true;
}
STUB(bool, stub_ped_can_delete, "_ZN4CPed12CanBeDeletedEv", void*) {
    return true;
}
STUB(bool, stub_vehicle_can_delete, "_ZNK8CVehicle12CanBeDeletedEv",
     const void*) { return true; }
STUB(int32, stub_local_dir, "_ZN4CPed17GetLocalDirectionERK9CVector2D",
     void*, const void*) { return 0; }
STUB(void, stub_apply_move_force, "_ZN9CPhysical14ApplyMoveForceE7CVector",
     void*, CVector) {}
STUB(void, stub_apply_turn_force,
     "_ZN9CPhysical14ApplyTurnForceE7CVectorS0_", void*, CVector,
     CVector) {}
STUB(void, stub_apply_force, "_ZN9CPhysical10ApplyForceE7CVectorS0_b",
     void*, CVector, CVector, bool) {}
STUB(CVector, stub_get_speed, "_ZN9CPhysical8GetSpeedE7CVector",
     void*, CVector) { return CVector(0, 0, 0); }
STUB(void, stub_remove_refs, "_ZN9CPhysical18RemoveRefsToEntityEP7CEntity",
     void*, void*) {}
STUB(void, stub_position_attached,
     "_ZN9CPhysical22PositionAttachedEntityEv", void*) {}
STUB(bool, stub_try_explode, "_ZN7CObject12TryToExplodeEv", void*) {
    ++g_tryExplode;
    return false;
}
STUB(void, stub_object_damage,
     "_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType",
     void*, float damage, void*, void*, void*, int32) {
    ++g_objectDamage;
    g_lastObjectDamage = damage;
}
STUB(void, stub_inflict, "_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
     void*, void*, int32, float, CVector) { ++g_inflict; }
STUB(void, stub_extinguish_car, "_ZN8CVehicle17ExtinguishCarFireEv",
     void*) { ++g_extinguishCar; }
STUB(void, stub_remove_passenger, "_ZN8CVehicle15RemovePassengerEP4CPed",
     void*, void*) {}
STUB(void, stub_remove_ped, "_ZN11CPopulation9RemovePedEP4CPed", void*) {
    ++g_removePed;
}
STUB(void, stub_start_fire_entity,
     "_ZN12CFireManager9StartFireEP7CEntityS1_fhja",
     void*, void*, void*, float, uint8, uint32, uint8) { ++g_startFire; }
STUB(void, stub_start_fire_pos,
     "_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah",
     void*, CVector, float, uint8, void*, uint32, uint8, uint8) {
    ++g_startFire;
}
STUB(int32, stub_num_fires, "_ZN12CFireManager18GetNumFiresInRangeEP7CVectorf",
     void*, void*, float) { return 0; }
STUB(void, stub_extinguish_point, "_ZN12CFireManager15ExtinguishPointE7CVectorf",
     void*, CVector, float) {}
STUB(void*, stub_task_new, "_ZN5CTasknwEm", std::size_t size) {
    return std::calloc(1, size);
}
STUB(void, stub_task_delete, "_ZN5CTaskdlEPv", void* p) { std::free(p); }
STUB(void, stub_event_group_add, "_ZN11CEventGroup3AddER6CEventb",
     void*, void*, bool) {}
STUB(void, stub_event_group_flush, "_ZN11CEventGroup5FlushEb",
     void*, bool) {}
STUB(void, stub_event_damage_ctor,
     "_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
     void*, void*, uint32, int32, int32, uint8, bool, bool) {}
STUB(void, stub_event_damage_dtor, "_ZN12CEventDamageD1Ev", void*) {}
STUB(void, stub_knock_ctor,
     "_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
     void*, void*, const CVector&, const CVector&, float, float, int32,
     int8, int32, void*, bool, bool) {}
STUB(void, stub_knock_dtor, "_ZN18CEventKnockOffBikeD1Ev", void*) {}
STUB(void, stub_script_ctor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
     void*, int32, void*, bool) {}
STUB(void, stub_script_dtor, "_ZN19CEventScriptCommandD1Ev", void*) {}
STUB(void, stub_standstill_ctor, "_ZN21CTaskSimpleStandStillC1Eibbf",
     void*, int32, bool, bool, float) {}
STUB(void, stub_calc_ctor,
     "_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
     void*, const void*, float, int32, int32, bool) {}
STUB(void, stub_calc_dtor, "_ZN28CPedDamageResponseCalculatorD1Ev",
     void*) {}
STUB(void, stub_calc_compute,
     "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
     void*, void*, void*, bool) {}
STUB(bool, stub_affects_ped, "_ZNK12CEventDamage10AffectsPedEP4CPed",
     const void*, void*) { return false; }
STUB(void*, stub_get_peds_group, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
     const void*) { return nullptr; }
STUB(bool, stub_is_follower, "_ZNK19CPedGroupMembership10IsFollowerEPK4CPed",
     const void*, const void*) { return false; }
STUB(void*, stub_get_leader, "_ZNK19CPedGroupMembership9GetLeaderEv",
     const void*) { return nullptr; }
STUB(void*, stub_get_active_task, "_ZNK12CTaskManager13GetActiveTaskEv",
     const void*) { return nullptr; }
STUB(void*, stub_find_task, "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
     const void*, int32) { return nullptr; }
STUB(void*, stub_event_global, "_Z19GetEventGlobalGroupv") {
    static char group[64];
    return group;
}
STUB(int32, stub_find_node, "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
     void*, CVector, uint8, float, bool, bool, bool, bool, bool) {
    return 0;
}
void stub_33984152(...) asm("_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf");
void stub_33984152(...) {  }
void stub_59215004(...) asm("_ZN10CPedGroups7ProcessEv");
void stub_59215004(...) {  }
void stub_31097500(...) asm("_ZN11CPlayerInfo7ProcessEi");
void stub_31097500(...) {  }
void stub_9821682(...) asm("_ZN11CPopulation31ConvertAllObjectsToDummyObjectsEv");
void stub_9821682(...) {  }
void stub_86476441(...) asm("_ZN11CReferences25PruneAllReferencesInWorldEv");
void stub_86476441(...) {  }
void stub_68026900(...) asm("_ZN12CCutsceneMgr18DeleteCutsceneDataEv");
void stub_68026900(...) {  }
void stub_22146298(...) asm("_ZN12CLoadMonitor10StartTimerE9ELoadType");
void stub_22146298(...) {  }
void stub_46119377(...) asm("_ZN12CLoadMonitor8EndTimerE9ELoadType");
void stub_46119377(...) {  }
void* stub_95533176(...) asm("_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump");
void* stub_95533176(...) { return nullptr; }
void stub_59296007(...) asm("_ZN14CPlayerPedData14DeAllocateDataEv");
void stub_59296007(...) {  }
void stub_40063654(...) asm("_ZN15CProjectileInfo20RemoveAllProjectilesEv");
void stub_40063654(...) {  }
void stub_52036903(...) asm("_ZN15CProjectileInfo26RemoveDetonatorProjectilesEv");
void stub_52036903(...) {  }
void stub_67201665(...) asm("_ZN16CPedIntelligence19ProcessAfterProcColEv");
void stub_67201665(...) {  }
void stub_66736246(...) asm("_ZN16CPedIntelligence21ProcessAfterPreRenderEv");
void stub_66736246(...) {  }
void stub_98665032(...) asm("_ZN16IKChainManager_c6UpdateEf");
void stub_98665032(...) {  }
void stub_40378921(...) asm("_ZN17CEventGlobalGroup14AddEventsToPedEP4CPed");
void stub_40378921(...) {  }
void stub_89093074(...) asm("_ZN17CEventGlobalGroup16AddEventsToGroupEP9CPedGroup");
void stub_89093074(...) {  }
void stub_52740096(...) asm("_ZN17CVehicleRecording30SaveOrRetrieveDataForThisFrameEv");
void stub_52740096(...) {  }
void stub_51762705(...) asm("_ZN22CInformGroupEventQueue7ProcessEv");
void stub_51762705(...) {  }
void stub_12668231(...) asm("_ZN22CPedScriptedTaskRecord7ProcessEv");
void stub_12668231(...) {  }
void stub_58526167(...) asm("_ZN24CInformFriendsEventQueue7ProcessEv");
void stub_58526167(...) {  }
void stub_31069257(...) asm("_ZN4CPed19PositionAttachedPedEv");
void stub_31069257(...) {  }
void stub_53828463(...) asm("_ZN4Fx_c19TriggerWaterHydrantER7CVector");
void stub_53828463(...) {  }
void stub_57755087(...) asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void stub_57755087(...) {  }
void stub_47949918(...) asm("_ZN6CGlass25WindowRespondsToExplosionEP7CEntity7CVector");
void stub_47949918(...) {  }
void stub_24203265(...) asm("_ZN6CPools15CheckPoolsEmptyEv");
void stub_24203265(...) {  }
void stub_50094065(...) {  }
void stub_79742012(...) {  }
void stub_66935948(...) {  }
void stub_51564039(...) asm("_ZN7CObject19ProcessControlLogicEv");
void stub_51564039(...) {  }
void stub_85322568(...) asm("_ZN7CObject20DeleteAllTempObjectsEv");
void stub_85322568(...) {  }
void stub_77637192(...) asm("_ZN7CObject23DeleteAllMissionObjectsEv");
void stub_77637192(...) {  }
void stub_29965872(...) asm("_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf");
void stub_29965872(...) {  }
void stub_88738414(...) asm("_ZN7CWanted16RemovePursuitCopEP7CCopPed");
void stub_88738414(...) {  }
void stub_77039442(...) asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
void stub_77039442(...) {  }
bool stub_3238332(...) asm("_ZN8CCarCtrl24IsThisVehicleInterestingEP8CVehicle");
bool stub_3238332(...) { return false; }
void stub_4607536(...) asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
void stub_4607536(...) {  }
void stub_36588440(...) asm("_ZN8CCarCtrl32RemoveFromInterestingVehicleListEP8CVehicle");
void stub_36588440(...) {  }
bool stub_58976813(...) asm("_ZN8CGarages17IsModelIndexADoorEi");
bool stub_58976813(...) { return false; }
bool stub_16140077(...) asm("_ZN8CGarages26IsPointWithinHideOutGarageER7CVector");
bool stub_16140077(...) { return false; }
void stub_64632306(...) asm("_ZN8CGarages33StoreCarInNearestImpoundingGarageEP8CVehicle");
void stub_64632306(...) {  }
void stub_98648436(...) asm("_ZN8CPickups24RemoveUnnecessaryPickupsERK7CVectorf");
void stub_98648436(...) {  }
void stub_57110970(...) asm("_ZN8CPickups6ReInitEv");
void stub_57110970(...) {  }
void stub_95054007(...) asm("_ZN8CShadows13TidyUpShadowsEv");
void stub_95054007(...) {  }
void stub_10149873(...) asm("_ZN9CIplStore10InitialiseEv");
void stub_10149873(...) {  }
void stub_56200942(...) asm("_ZN9CIplStore8ShutdownEv");
void stub_56200942(...) {  }
void stub_23732328(...) asm("_ZN9CMessages7ProcessEv");
void stub_23732328(...) {  }
void stub_69946985(...) asm("_ZN9CPhysical14ApplyMoveSpeedEv");
void stub_69946985(...) {  }
void stub_30347230(...) asm("_ZN9CPhysical14ApplyTurnSpeedEv");
void stub_30347230(...) {  }


// CEntity virtuals / C2/D2 needed by the fake entity vtable.
STUB(void, stub_entity_c2, "_ZN7CEntityC2Ev", void* self) {
    stub_entity_ctor(self);
}
STUB(void, stub_entity_d2, "_ZN7CEntityD2Ev", void*) {}
STUB(void, stub_entity_add_rect, "_ZN7CEntity3AddERK5CRect", void*,
     const void*) {}
STUB(void, stub_entity_set_model, "_ZN7CEntity13SetModelIndexEj", void*,
     uint32) {}
STUB(void, stub_entity_set_model_nc,
     "_ZN7CEntity21SetModelIndexNoCreateEj", void*, uint32) {}
STUB(void, stub_entity_create_rw, "_ZN7CEntity14CreateRwObjectEv",
     void*) {}
STUB(void, stub_entity_delete_rw, "_ZN7CEntity14DeleteRwObjectEv",
     void*) {}
STUB(void, stub_entity_bound_rect, "_ZNK7CEntity12GetBoundRectEv",
     void* ret, const void*) { std::memset(ret, 0, 16); }
STUB(void, stub_entity_process_collision,
     "_ZN7CEntity16ProcessCollisionEv", void*) {}
STUB(void, stub_entity_process_shift, "_ZN7CEntity12ProcessShiftEv",
     void*) {}
STUB(bool, stub_entity_test_collision, "_ZN7CEntity13TestCollisionEb",
     void*, bool) { return false; }
STUB(void, stub_entity_teleport, "_ZN7CEntity8TeleportE7CVectorh",
     void*, CVector, uint8) {}
STUB(void, stub_entity_special_pre,
     "_ZN7CEntity30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_",
     void*, void*, bool, bool*, bool*, bool*, bool*) {}
STUB(uint8, stub_entity_special_steps,
     "_ZN7CEntity31SpecialEntityCalcCollisionStepsERbS0_",
     void*, bool*, bool*) { return 0; }
STUB(void, stub_entity_pre_render, "_ZN7CEntity9PreRenderEv", void*) {}
STUB(void, stub_entity_render, "_ZN7CEntity6RenderEv", void*) {}
STUB(void, stub_entity_setup_lighting, "_ZN7CEntity13SetupLightingEv",
     void*) {}
STUB(void, stub_entity_remove_lighting, "_ZN7CEntity14RemoveLightingEb",
     void*, bool) {}
STUB(void, stub_entity_flag_destroy,
     "_ZN7CEntity30FlagToDestroyWhenNextProcessedEv", void*) {}

char stub_entity_typeinfo[32] asm("_ZTI7CEntity") = {0};

// --- fake entity ---
class FakeEntity : public CEntity {
public:
    int addCount = 0, removeCount = 0, controlCount = 0;
    CMatrix mat{};
    char pad[0x1C0] = {}; // room for fields up to +0x1C4

    FakeEntity(uint8 type, float x, float y, float z) {
        m_info.nType = type;
        m_nFlags.bUsesCollision = 1;
        std::memset(static_cast<void*>(&mat), 0, sizeof(mat));
        mat.xx = mat.yy = mat.zz = 1.0f;
        mat.tx = x; mat.ty = y; mat.tz = z;
        m_pMat = &mat;
        m_transform.m_translate = CVector(x, y, z);
    }
    void Add() override { ++addCount; }
    void Remove() override { ++removeCount; }
    void SetIsStatic(bool isStatic) override {
        m_nFlags.bIsStatic = isStatic ? 1 : 0;
    }
    void ProcessControl() override { ++controlCount; }
};

static void Insert(CPtrList& list, CEntity* e, bool doubleLink = false) {
    CPtrNode* node = doubleLink
        ? static_cast<CPtrNode*>(new CPtrNodeDoubleLink)
        : static_cast<CPtrNode*>(new CPtrNodeSingleLink);
    node->m_pVoid = e;
    node->m_pNext = list.m_pHead;
    list.m_pHead = node;
}

static void SetupModelInfo(int16 model, float boundRadius) {
    static char info[0x40];
    std::memset(info, 0, sizeof(info));
    g_stubColModel.m_sphereBound.m_fRadius = boundRadius;
    g_stubColModel.m_boxBound.m_vecMin = CVector(-1, -1, -1);
    g_stubColModel.m_boxBound.m_vecMax = CVector(1, 1, 1);
    static CCollisionData colData;
    g_stubColModel.m_pColData = &colData;
    *reinterpret_cast<CColModel**>(info + 0x30) = &g_stubColModel;
    g_modelInfoPtrs[model] = info;
}

int main() {
    // ResetLineTestOptions / Initialise
    CWorld::bIncludeDeadPeds = true;
    CWorld::fWeaponSpreadRate = 2.0f;
    CWorld::ResetLineTestOptions();
    CHECK(!CWorld::bIncludeDeadPeds && !CWorld::bIncludeCarTyres &&
          !CWorld::bIncludeBikers);
    CHECK_NEAR(CWorld::fWeaponSpreadRate, 0.0f);
    CWorld::Initialise();
    CHECK(CWorld::ms_nCurrentScanCode == 0);
    CHECK(CWorld::pIgnoreEntity == nullptr);

    // Add predicate: building (type 1) does not join moving list,
    // vehicle (type 2) does, static object does not.
    g_addMoving = 0;
    FakeEntity building(1, 0, 0, 0);
    CWorld::Add(&building);
    CHECK(building.addCount == 1 && g_addMoving == 0);
    FakeEntity vehicle(2, 10, 0, 0);
    CWorld::Add(&vehicle);
    CHECK(g_addMoving == 1);
    FakeEntity staticObject(4, 20, 0, 0);
    staticObject.m_nFlags.bIsStatic = 1;
    CWorld::Add(&staticObject);
    CHECK(g_addMoving == 1);

    // CameraToIgnoreThisObject: model info byte +0x1E bit 0x40.
    SetupModelInfo(100, 2.0f);
    FakeEntity camObj(4, 0, 0, 0);
    camObj.m_nModelIndex = 100;
    char* info = static_cast<char*>(g_modelInfoPtrs[100]);
    *reinterpret_cast<void**>(reinterpret_cast<char*>(&camObj) + 0x1C4) =
        info;
    info[0x1E] = 2; // never ignore
    CHECK(!CWorld::CameraToIgnoreThisObject(&camObj));
    info[0x1E] = 0; // always ignore
    CHECK(CWorld::CameraToIgnoreThisObject(&camObj));

    // Sector lists at origin: sector (60,60).
    CSector& sector = CWorld::ms_aSectors[60 * 120 + 60];
    CRepeatSector& repeat = CWorld::ms_aRepeatSectors[12 | (12 << 4)];
    FakeEntity nearBuilding(1, 5, 5, 0);
    nearBuilding.m_nModelIndex = 100;
    Insert(sector.m_buildingPtrListArray, &nearBuilding);
    FakeEntity farBuilding(1, 500, 500, 0);
    farBuilding.m_nModelIndex = 100;
    Insert(CWorld::ms_aSectors[70 * 120 + 70].m_buildingPtrListArray,
           &farBuilding);
    FakeEntity nearVehicle(2, 3, 0, 0);
    nearVehicle.m_nModelIndex = 101;
    SetupModelInfo(101, 2.0f);
    Insert(repeat.m_ptrListArray[0], &nearVehicle, true);

    // FindObjectsInRange / OfType / KindaColliding / Cube / Nearest
    int16 count = 0;
    CEntity* found[8];
    CWorld::FindObjectsInRange(CVector(0, 0, 0), 20.0f, false, &count, 8,
                               found, true, true, false, false, false);
    CHECK(count == 2);
    CWorld::FindObjectsOfTypeInRange(100, CVector(0, 0, 0), 20.0f, false,
                                     &count, 8, found, true, true, false,
                                     false, false);
    CHECK(count == 1 && found[0] == &nearBuilding);
    CWorld::FindObjectsKindaColliding(CVector(0, 0, 0), 20.0f, false,
                                      &count, 8, found, true, false,
                                      false, false, false);
    CHECK(count == 1);
    CWorld::FindObjectsIntersectingCube(CVector(-10, -10, -10),
                                        CVector(10, 10, 10), &count, 8,
                                        found, true, true, false, false,
                                        false);
    CHECK(count == 2);
    CEntity* nearest = CWorld::FindNearestObjectOfType(
        -1, CVector(0, 0, 0), 20.0f, false, true, true, false, false,
        false);
    CHECK(nearest == &nearVehicle);
    CWorld::FindLodOfTypeInRange(100, CVector(0, 0, 0), 20.0f, false,
                                 &count, 8, found);
    CHECK(count == 0);

    // LOS: stub collision hit blocks, miss clears.
    g_colHit = false;
    CHECK(CWorld::GetIsLineOfSightClear(CVector(-10, 0, 0),
                                        CVector(10, 0, 0), true, false,
                                        false, false, false, false,
                                        false));
    g_colHit = true;
    CHECK(!CWorld::GetIsLineOfSightClear(CVector(-10, 0, 0),
                                         CVector(10, 0, 0), true, false,
                                         false, false, false, false,
                                         false));
    // ProcessLineOfSight reports entity + point on hit.
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    CHECK(CWorld::ProcessLineOfSight(CVector(-10, 0, 0), CVector(10, 0, 0),
                                     colPoint, hitEntity, true, false,
                                     false, false, false, false, false,
                                     false));
    CHECK(hitEntity == &nearBuilding);
    CHECK_NEAR(colPoint.m_vecPosition.x, 1.0f);
    g_colHit = false;
    CHECK(!CWorld::ProcessLineOfSight(CVector(-10, 0, 0),
                                      CVector(10, 0, 0), colPoint,
                                      hitEntity, true, false, false,
                                      false, false, false, false, false));
    CHECK(hitEntity == nullptr);

    // Vertical / ground / roof / lowest.
    g_colHit = true;
    g_colDist = 0.25f;
    bool foundGround = false;
    float groundZ = CWorld::FindGroundZFor3DCoord(0, 0, 100, &foundGround,
                                                  &hitEntity);
    CHECK(foundGround && hitEntity == &nearBuilding);
    CHECK_NEAR(groundZ, 7.0f);
    g_colHit = false;
    CHECK_NEAR(CWorld::FindGroundZForCoord(0, 0), 20.0f);
    CHECK_NEAR(CWorld::FindRoofZFor3DCoord(0, 0, 0, &foundGround), 20.0f);
    CHECK(!foundGround);
    CHECK_NEAR(CWorld::FindLowestZForCoord(0, 0), 20.0f);

    // TestSphereAgainstWorld
    g_colHit = true;
    CHECK(CWorld::TestSphereAgainstWorld(CVector(5, 5, 0), 5.0f, nullptr,
                                         true, false, false, false, false,
                                         false) == &nearBuilding);
    g_colHit = false;
    CHECK(CWorld::TestSphereAgainstWorld(CVector(5, 5, 0), 5.0f, nullptr,
                                         true, false, false, false, false,
                                         false) == nullptr);

    // SprayPaintWorld alpha quirk.
    g_isTag = true;
    g_tagAlpha = 100;
    CVector sprayPos(5, 5, 0), sprayUp;
    CHECK(CWorld::SprayPaintWorld(sprayPos, sprayUp, 10.0f, true) == 1);
    CHECK(g_tagAlpha == 108);
    g_tagAlpha = 250;
    CHECK(CWorld::SprayPaintWorld(sprayPos, sprayUp, 10.0f, true) == 2);
    CHECK(g_tagAlpha == 255);
    g_isTag = false;

    // CastShadow marks nothing without collision; runs clean.
    CWorld::CastShadow(-5.0f, -5.0f, 5.0f, 5.0f);

    // FillGlobe with no hit fills nothing.
    g_colHit = false;
    FilledColPointIndex = 0;
    CEntity* globeEntity = nullptr;
    CWorld::ProcessVerticalLine_FillGlobeColPoints(
        CVector(0, 0, 0), -100.0f, globeEntity, true, false, false,
        false, false, false, nullptr);
    CHECK(FilledColPointIndex == 0);

    // Player slots, including the return-0 quirk.
    FakeEntity playerPed(3, 0, 0, 0);
    CWorld::Players[0].pPed =
        reinterpret_cast<CPed*>(&playerPed);
    CHECK(CWorld::FindPlayerSlotWithPedPointer(&playerPed) == 0);
    CHECK(CWorld::FindPlayerSlotWithPedPointer(&vehicle) == -1);
    FakeEntity remote(2, 0, 0, 0);
    CWorld::Players[1].pRemoteVehicle =
        reinterpret_cast<CVehicle*>(&remote);
    CHECK(CWorld::FindPlayerSlotWithRemoteVehiclePointer(&remote) == 1);
    CHECK(CWorld::FindPlayerSlotWithVehiclePointer(&remote) == 0);

    // Bare-return functions.
    CWorld::CheckBlockListIntegrity();
    CWorld::TestForBuildingsOnTopOfEachOther();
    CWorld::TestForBuildingsOnTopOfEachOther(
        sector.m_buildingPtrListArray);
    CWorld::TestForUnusedModels();
    CWorld::HandleCollisionZoneChange(static_cast<eLevelName>(0),
                                      static_cast<eLevelName>(0));
    CWorld::DoZoneTestForChaser(nullptr);

    // ClearScanCodes resets sector entities.
    nearBuilding.m_nScanCode = 42;
    CWorld::ClearScanCodes();
    CHECK(nearBuilding.m_nScanCode == 0);

    // TriggerExplosion damages a nearby object.
    FakeEntity crate(4, 2, 0, 0);
    crate.m_nModelIndex = 100;
    Insert(repeat.m_ptrListArray[2], &crate, true);
    g_objectDamage = 0;
    CWorld::TriggerExplosion(CVector(0, 0, 0), 10.0f, 1.0f, nullptr,
                             nullptr, false, 1.0f);
    CHECK(g_objectDamage >= 1);
    CHECK(g_lastObjectDamage > 0.0f);

    // SetWorldOnFire: hit + no fires -> starts one.
    g_colHit = true;
    g_startFire = 0;
    CWorld::SetWorldOnFire(5, 5, 0, 5.0f, nullptr);
    CHECK(g_startFire == 1);
    g_colHit = false;

    // ShutDown deletes sector entities and flushes lists.
    static int destroyed = 0;
    struct TrackedEntity : FakeEntity {
        TrackedEntity() : FakeEntity(1, 0, 0, 0) {}
        ~TrackedEntity() override { ++destroyed; }
    };
    // Drop stack entities from the lists; ShutDown deletes
    // whatever remains.
    sector.m_buildingPtrListArray.Flush();
    repeat.m_ptrListArray[0].Flush();
    repeat.m_ptrListArray[2].Flush();
    CWorld::ms_aSectors[70 * 120 + 70].m_buildingPtrListArray.Flush();
    Insert(sector.m_buildingPtrListArray, new TrackedEntity);
    CWorld::ShutDown();
    CHECK(destroyed == 1);
    CHECK(sector.m_buildingPtrListArray.m_pHead == nullptr);

    if (g_failures == 0)
        std::printf("test_world: all checks passed\n");
    return g_failures ? 1 : 0;
}
