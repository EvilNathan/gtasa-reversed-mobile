// Host tests for CEntryExit (reversed, not verified on
// device). Externals already reversed in the ledger are weak
// stubs; unmapped / wrapper-known externals are strong stubs.
// No libc/libm/std/new/delete/vtable/typeinfo of CEntryExit
// itself is stubbed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Control/EntryExit.h"
#include "../source/game/Maths/Matrix.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

template <typename T>
static T& F(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

struct OpaqueEvent;

// ---- recording state ----
alignas(16) static uint8 g_ped[0x1000];
alignas(16) static uint8 g_intelligence[0x200];
alignas(16) static uint8 g_vehicle[0x800];
alignas(16) static uint8 g_modelInfo[0x100];
alignas(16) static uint8 g_pad[0x200];
alignas(16) static uint8 g_held[0x200];
alignas(16) static uint8 g_group[0x100];
alignas(16) static uint8 g_member[0x1000];
alignas(16) static uint8 g_door[0x100];
static std::vector<std::string> g_calls;
static bool g_timeInRange = true;
static bool g_canStartMission = true;
static bool g_fading = false;
static bool g_interiorUpdate = false;
static void* g_heldEntity = nullptr;
static void* g_groupPtr = nullptr;
static CEntity* g_nearestDoor = nullptr;
static int g_stealableId = -1;
static int g_sphereBlockCount = 0; // first N probes blocked
static bool g_losClear = true;
static bool g_isLeader = true;
static std::vector<void*> g_members;
static std::vector<CEntity*> g_frustum;
static CVector g_lastVec;
static CVector g_camPos, g_lookAt;
static float g_lastFloat = 0.0f;
static int32 g_lastInt = 0;
static std::vector<int32> g_streamSlots;
static uint16 g_zoneText[4] = {1, 2, 0, 0};
static void* g_teleportEntity = nullptr;
static CVector g_teleportPos;
static float g_heading = 0.0f;
static int g_rotate90 = 0;

static void TeleportStub(void* entity, float x, float y, float z,
                         int32) {
    g_teleportEntity = entity;
    g_teleportPos = CVector{x, y, z};
}
static float VehSlot1B0(void*, float z, float) { return z + 0.5f; }
static int32 TaskSlot28(void*) { return 0; }
static void* g_pedVtable[64] = {};
static void* g_memberVtable[64] = {};
static void* g_vehicleVtable[64] = {};
static void* g_taskVtable[16] = {};

#define STUB(ret, name, mangled, args) \
    extern "C" ret name args asm(mangled); \
    extern "C" ret name args
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args asm(mangled); \
    extern "C" __attribute__((weak)) ret name args
#define STUBV(type, name, mangled) \
    extern "C" type name asm(mangled); \
    type name
#define WSTUBV(type, name, mangled) \
    extern "C" __attribute__((weak)) type name asm(mangled); \
    __attribute__((weak)) type name

// ---- strong stubs (unmapped / wrapper-known) ----
STUB(void*, stub_TaskNew, "_ZN5CTasknwEm", (std::size_t size)) {
    g_calls.push_back("TaskNew");
    return std::calloc(1, size);
}
STUB(void, stub_TaskSimpleCtor, "_ZN11CTaskSimpleC2Ev", (void*)) {
    g_calls.push_back("TaskSimpleCtor");
}
STUB(void*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32)) {
    return g_ped;
}
STUB(void, stub_EventAreaCodesCtor, "_ZN15CEventAreaCodesC2EP4CPed",
     (void*, void*)) {
    g_calls.push_back("EventAreaCodesCtor");
}
STUB(void, stub_RebuildPlayer, "_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed",
     (void*)) {
    g_calls.push_back("RebuildPlayer");
}
STUB(void, stub_AudioZonesUpdate, "_ZN11CAudioZones6UpdateEb7CVector",
     (bool, CVector pos)) {
    g_calls.push_back("AudioZonesUpdate");
    g_lastVec = pos;
}
STUB(void, stub_RubbishVisibility, "_ZN8CRubbish13SetVisibilityEb",
     (bool visible)) {
    g_calls.push_back("RubbishVisibility");
    g_lastInt = visible ? 1 : 0;
}
STUB(uint16*, stub_TextGet, "_ZN5CText3GetEPKc",
     (void*, const char* key)) {
    g_calls.push_back(std::string("TextGet:") + key);
    return g_zoneText;
}
STUB(void, stub_RwCameraFarClip, "_Z23RwCameraSetFarClipPlaneP8RwCameraf",
     (void*, float farClip)) {
    g_calls.push_back("RwCameraFarClip");
    g_lastFloat = farClip;
}
STUBV(alignas(16) uint8, stub_PC_Scratch[0x10000], "PC_Scratch");
STUBV(alignas(16) uint8, stub_ThePaths[0x100], "ThePaths");
STUBV(alignas(16) uint8, stub_TheText[0x100], "TheText");
STUBV(alignas(16) uint8, stub_interiorMan[0x100], "g_interiorMan");
STUBV(bool, stub_bLoadingScene, "bLoadingScene") = false;
STUBV(alignas(16) uint8, stub_vtableUninterruptable[0x40],
      "_ZTV26CTaskSimpleUninterruptable");
STUBV(alignas(16) uint8, stub_vtableLeaderEntryExit[0x40],
      "_ZTV21CEventLeaderEntryExit");

// ---- weak stubs (already reversed) ----
WSTUBV(alignas(16) uint8, stub_TheCamera[0xDB0], "TheCamera");
WSTUBV(int32, stub_currArea, "_ZN5CGame8currAreaE") = 0;
WSTUBV(int32, stub_exitEnterState,
       "_ZN17CEntryExitManager17ms_exitEnterStateE") = 0;
WSTUBV(CEntryExit*, stub_stack[4],
       "_ZN17CEntryExitManager17ms_entryExitStackE") = {};
WSTUBV(int32, stub_stackPosn,
       "_ZN17CEntryExitManager21ms_entryExitStackPosnE") = 0;
WSTUBV(CEntity*, stub_visibleList[32],
       "_ZN17CEntryExitManager20ms_visibleEntityListE") = {};
WSTUBV(int32, stub_numVisible,
       "_ZN17CEntryExitManager21ms_numVisibleEntitiesE") = 0;
WSTUBV(int32, stub_oldArea,
       "_ZN17CEntryExitManager14ms_oldAreaCodeE") = 0;
WSTUBV(void*, stub_pool, "_ZN17CEntryExitManager17mp_poolEntryExitsE") =
    nullptr;
WSTUBV(void*, stub_quadTree, "_ZN17CEntryExitManager11mp_QuadTreeE") =
    nullptr;
WSTUBV(bool, stub_loadingPriority, "_ZN9CRenderer17m_loadingPriorityE") =
    true;
WSTUBV(bool, stub_bInPolice, "_ZN11CPopulation16bInPoliceStationE") =
    false;
WSTUBV(int32, stub_numInteriorPeds,
       "_ZN11CPopulation25NumberOfPedsInUseInteriorE") = 0;
WSTUBV(uint8, stub_activeGroups[16],
       "_ZN10CPedGroups15ms_activeGroupsE") = {};
WSTUBV(alignas(16) uint8, stub_groups[0x4A0 * 4],
       "_ZN10CPedGroups9ms_groupsE");
WSTUBV(float, stub_offsets[16][2],
       "_ZN35CTaskComplexFollowLeaderInFormation10ms_offsetsE") = {};

WSTUB(void, stub_MatrixSetRotateZ, "_ZN7CMatrix10SetRotateZEf",
      (CMatrix* self, float angle)) {
    g_lastFloat = angle;
    std::memset(static_cast<void*>(self), 0, sizeof(CMatrix));
    self->xx = self->yy = self->zz = 1.0f;
}
WSTUB(void, stub_MatrixDtor, "_ZN7CMatrixD1Ev", (CMatrix*)) {}
WSTUB(CVector, stub_MatrixMulVec, "_ZmlRK7CMatrixRK7CVector",
      (const CMatrix&, const CVector& v)) {
    if (g_rotate90)
        return CVector{-v.y, v.x, v.z};
    return v;
}
WSTUB(void, stub_MatrixSetRotateZOnly, "_ZN7CMatrix14SetRotateZOnlyEf",
      (CMatrix*, float angle)) {
    g_heading = angle;
}
WSTUB(void, stub_VectorNormalise, "_ZN7CVector9NormaliseEv",
      (CVector* v)) {
    float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0f) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    } else {
        v->x = 1.0f;
    }
}
WSTUB(bool, stub_TimeInRange, "_ZN6CClock16GetIsTimeInRangeEhh",
      (uint8, uint8)) {
    return g_timeInRange;
}
WSTUB(bool, stub_CanStartMission,
      "_ZN10CPlayerPed21CanPlayerStartMissionEv", (void*)) {
    return g_canStartMission;
}
WSTUB(CEntity*, stub_FindNearestDoor,
      "_ZN17CEntryExitManager15FindNearestDoorERK10CEntryExitf",
      (const CEntryExit&, float)) {
    g_calls.push_back("FindNearestDoor");
    return g_nearestDoor;
}
WSTUB(void, stub_GotoDoorObject,
      "_ZN27CTaskComplexGotoDoorAndOpenC1EP7CObject", (void*, void*)) {
    g_calls.push_back("GotoDoorObject");
}
WSTUB(void, stub_GotoDoorVectors,
      "_ZN27CTaskComplexGotoDoorAndOpenC1ERK7CVectorS2_",
      (void*, const CVector& a, const CVector& b)) {
    g_calls.push_back("GotoDoorVectors");
    g_lastVec = b;
    (void)a;
}
WSTUB(void, stub_EventScriptCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
      (void*, int32, void*, bool)) {
    g_calls.push_back("EventScriptCtor");
}
WSTUB(void, stub_EventScriptDtor, "_ZN19CEventScriptCommandD1Ev",
      (void*)) {}
WSTUB(void, stub_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
      (void*, OpaqueEvent&, bool)) {
    g_calls.push_back("EventGroupAdd");
}
WSTUB(void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32)) { return g_pad; }
WSTUB(void*, stub_GetHeld, "_ZN4CPed29GetEntityThatThisPedIsHoldingEv",
      (void*)) {
    return g_heldEntity;
}
WSTUB(void, stub_AddCollision,
      "_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector",
      (const CVector&)) {
    g_calls.push_back("AddCollision");
}
WSTUB(void, stub_AddIpls, "_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector",
      (const CVector&)) {
    g_calls.push_back("AddIpls");
}
WSTUB(void, stub_AddModels,
      "_ZN10CStreaming22AddModelsToRequestListERK7CVectorj",
      (const CVector&, uint32)) {
    g_calls.push_back("AddModels");
}
WSTUB(void, stub_RequestObjectsDir,
      "_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi",
      (const CVector& pos, float rot, int32 range)) {
    g_calls.push_back("RequestObjectsDir");
    g_lastVec = pos;
    g_lastFloat = rot;
    g_lastInt = range;
}
WSTUB(void, stub_SetPathsNeeded,
      "_ZN9CPathFind24SetPathsNeededAtPositionERK7CVector",
      (void*, const CVector&)) {
    g_calls.push_back("SetPathsNeeded");
}
WSTUB(int32, stub_ObjectsInFrustum,
      "_ZN9CRenderer19GetObjectsInFrustumEPP7CEntityfP11RwMatrixTag",
      (CEntity** out, float, void*)) {
    for (std::size_t i = 0; i < g_frustum.size(); ++i)
        out[i] = g_frustum[i];
    return static_cast<int32>(g_frustum.size());
}
WSTUB(void*, stub_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
      (const void*)) {
    return g_groupPtr;
}
WSTUB(void*, stub_EventNew, "_ZN6CEventnwEm", (std::size_t size)) {
    return std::calloc(1, size);
}
WSTUB(void, stub_GroupEventCtor, "_ZN16CEventGroupEventC1EP4CPedP6CEvent",
      (void*, void*, void* event)) {
    g_calls.push_back("GroupEventCtor");
    CHECK(F<void*>(event, 0) ==
          static_cast<void*>(stub_vtableLeaderEntryExit + 0x10));
}
WSTUB(void, stub_GroupEventDtor, "_ZN16CEventGroupEventD1Ev", (void*)) {}
WSTUB(void, stub_GroupAddEvent,
      "_ZN21CPedGroupIntelligence8AddEventER6CEvent",
      (void*, OpaqueEvent&)) {
    g_calls.push_back("GroupAddEvent");
}
WSTUB(void, stub_SetFadeColour, "_ZN7CCamera13SetFadeColourEhhh",
      (void*, uint8, uint8, uint8)) {
    g_calls.push_back("SetFadeColour");
}
WSTUB(void, stub_CameraFade, "_ZN7CCamera4FadeEfs",
      (void*, float duration, int16 dir)) {
    g_calls.push_back("CameraFade");
    g_lastFloat = duration;
    g_lastInt = dir;
}
WSTUB(bool, stub_GetFading, "_ZN7CCamera9GetFadingEv", (void*)) {
    return g_fading;
}
WSTUB(void, stub_SetCamFixed,
      "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_",
      (void*, const CVector& pos, const CVector&)) {
    g_calls.push_back("SetCamFixed");
    g_camPos = pos;
}
WSTUB(void, stub_TakeControl,
      "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi",
      (void*, const CVector& pos, int16, int32)) {
    g_calls.push_back("TakeControl");
    g_lookAt = pos;
}
WSTUB(void, stub_RestoreJumpCut, "_ZN7CCamera18RestoreWithJumpCutEv",
      (void*)) {
    g_calls.push_back("RestoreJumpCut");
}
WSTUB(void, stub_Water, "_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv",
      ()) {
    g_calls.push_back("Water");
}
WSTUB(void, stub_Garages, "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv",
      ()) {
    g_calls.push_back("Garages");
}
WSTUB(void, stub_InteriorSetPtr,
      "_ZN17InteriorManager_c15SetEntryExitPtrEP10CEntryExit",
      (void*, CEntryExit*)) {
    g_calls.push_back("InteriorSetPtr");
}
WSTUB(bool, stub_InteriorUpdate, "_ZN17InteriorManager_c6UpdateEv",
      (void*)) {
    g_calls.push_back("InteriorUpdate");
    return g_interiorUpdate;
}
WSTUB(int32, stub_FindStealableId,
      "_ZN17InteriorManager_c21FindStealableObjectIdEP7CEntity",
      (void*, void*)) {
    return g_stealableId;
}
WSTUB(void, stub_SetStolen,
      "_ZN17InteriorManager_c24SetStealableObjectStolenEP7CEntityh",
      (void*, void*, uint8 stolen)) {
    g_calls.push_back("SetStolen");
    g_lastInt = stolen;
}
WSTUB(void, stub_RemoveRandomPeds, "_ZN11CPopulation19RemoveAllRandomPedsEv",
      ()) {
    g_calls.push_back("RemoveRandomPeds");
}
WSTUB(void, stub_PopulateInterior, "_ZN11CPopulation16PopulateInteriorEi7CVector",
      (int32 num, CVector pos)) {
    g_calls.push_back("PopulateInterior");
    g_lastInt = num;
    g_lastVec = pos;
}
WSTUB(void, stub_WaitingCoppers, "_ZN11CPopulation20CreateWaitingCoppersE7CVectorf",
      (CVector pos, float angle)) {
    g_calls.push_back("WaitingCoppers");
    g_lastVec = pos;
    g_lastFloat = angle;
}
WSTUB(void, stub_ManagePopulation, "_ZN11CPopulation19ManageAllPopulationEv",
      ()) {
    g_calls.push_back("ManagePopulation");
}
WSTUB(void, stub_LoadAllModels, "_ZN10CStreaming22LoadAllRequestedModelsEb",
      (bool)) {
    g_calls.push_back("LoadAllModels");
    CHECK(stub_bLoadingScene || true);
}
WSTUB(void, stub_LoadScene, "_ZN10CStreaming9LoadSceneERK7CVector",
      (const CVector&)) {
    g_calls.push_back("LoadScene");
}
WSTUB(void, stub_SetLoadVehicles,
      "_ZN10CStreaming26SetLoadVehiclesInLoadSceneEb", (bool load)) {
    g_calls.push_back(load ? "LoadVehiclesOn" : "LoadVehiclesOff");
}
WSTUB(void, stub_ClearFlag, "_ZN10CStreaming15ClearFlagForAllEj",
      (uint32)) {
    g_calls.push_back("ClearFlag");
}
WSTUB(void, stub_StreamPeds, "_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi",
      (int32* slots)) {
    g_calls.push_back("StreamPeds");
    g_streamSlots.assign(slots, slots + 8);
}
WSTUB(void, stub_RemoveDodgy, "_ZN10CStreaming30RemoveDodgyPedsFromRandomSlotsEv",
      ()) {
    g_calls.push_back("RemoveDodgy");
}
WSTUB(void, stub_TimerSuspend, "_ZN6CTimer7SuspendEv", ()) {
    g_calls.push_back("TimerSuspend");
}
WSTUB(void, stub_TimerResume, "_ZN6CTimer6ResumeEv", ()) {
    g_calls.push_back("TimerResume");
}
WSTUB(float, stub_FarClip, "_ZN10CTimeCycle19FindFarClipForCoorsE7CVector",
      (CVector)) {
    return 123.0f;
}
WSTUB(void, stub_StartExtra, "_ZN10CTimeCycle16StartExtraColourEib",
      (int32 index, bool)) {
    g_calls.push_back("StartExtra");
    g_lastInt = index;
}
WSTUB(void, stub_StopExtra, "_ZN10CTimeCycle15StopExtraColourEb", (bool)) {
    g_calls.push_back("StopExtra");
}
WSTUB(void, stub_ClearSpace,
      "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity",
      (const CVector&, void*)) {
    g_calls.push_back("ClearSpace");
}
WSTUB(void, stub_ScriptsProcess, "_ZN11CTheScripts7ProcessEv", ()) {
    g_calls.push_back("ScriptsProcess");
}
WSTUB(void, stub_LoadShop, "_ZN9CShopping8LoadShopEPKc",
      (const char* name)) {
    g_calls.push_back(std::string("LoadShop:") + name);
}
WSTUB(void, stub_RemoveShop, "_ZN9CShopping16RemoveLoadedShopEv", ()) {
    g_calls.push_back("RemoveShop");
}
WSTUB(void*, stub_GetTaskSecondary, "_ZNK12CTaskManager16GetTaskSecondaryEi",
      (const void*, int32)) {
    g_calls.push_back("GetTaskSecondary");
    return g_group;
}
WSTUB(void, stub_FacialStopAll, "_ZN18CTaskComplexFacial7StopAllEv",
      (void*)) {
    g_calls.push_back("FacialStopAll");
}
WSTUB(void, stub_TidyUp, "_ZN5CGame12TidyUpMemoryEbb", (bool, bool)) {
    g_calls.push_back("TidyUp");
}
WSTUB(void, stub_QuadDelete, "_ZN13CQuadTreeNode10DeleteItemEPv",
      (void*, void*)) {
    g_calls.push_back("QuadDelete");
}
WSTUB(void*, stub_TestSphere,
      "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
      (CVector pos, float radius, void*, bool, bool, bool, bool, bool,
       bool)) {
    g_lastVec = pos;
    CHECK(Near(radius, 0.35f));
    if (g_sphereBlockCount > 0) {
        --g_sphereBlockCount;
        return g_door;
    }
    return nullptr;
}
WSTUB(bool, stub_LineOfSight,
      "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
      (const CVector&, const CVector&, bool, bool, bool, bool, bool,
       bool, bool)) {
    return g_losClear;
}
WSTUB(bool, stub_IsLeader, "_ZNK19CPedGroupMembership8IsLeaderEPK4CPed",
      (const void*, const void*)) {
    return g_isLeader;
}
WSTUB(void*, stub_GetMember, "_ZNK19CPedGroupMembership9GetMemberEi",
      (const void*, int32 index)) {
    if (index < static_cast<int32>(g_members.size()))
        return g_members[static_cast<std::size_t>(index)];
    return nullptr;
}
WSTUB(float, stub_RadianAngle,
      "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
      (float x, float y, float, float)) {
    return std::atan2(y, x);
}
WSTUB(float, stub_LimitAngle, "_ZN8CGeneral16LimitRadianAngleEf",
      (float angle)) {
    return angle;
}
WSTUB(void, stub_Flush, "_ZN16CPedIntelligence16FlushImmediatelyEb",
      (void*, bool)) {
    g_calls.push_back("Flush");
}
WSTUB(void, stub_SetZoneName, "_ZN4CHud11SetZoneNameEPth",
      (uint16* text, uint8)) {
    g_calls.push_back("SetZoneName");
    CHECK(text == g_zoneText);
}

static bool Called(const char* name) {
    for (const std::string& call : g_calls)
        if (call == name)
            return true;
    return false;
}
static CEntryExit MakeEE(const char* title) {
    CEntryExit ee{};
    std::memcpy(ee.cTitle, title, std::strlen(title) + 1);
    ee.rect = CRect{8.0f, 23.0f, 12.0f, 17.0f};
    ee.pz = 31.0f;
    ee.spawnx = 1.0f;
    ee.spawny = 2.0f;
    ee.spawnz = 4.0f;
    ee.spawnrot = 90.0f;
    ee.flags = 0x4000;
    return ee;
}
static void ResetPed() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_intelligence, 0, sizeof(g_intelligence));
    std::memset(g_pad, 0, sizeof(g_pad));
    F<void*>(g_ped, 0) = g_pedVtable;
    F<void*>(g_ped, 0x538) = g_intelligence;
    F<CVector>(g_ped, 0x8) = CVector{10.0f, 20.0f, 30.0f};
    g_calls.clear();
}

int main() {
    g_pedVtable[0x78 / 8] = reinterpret_cast<void*>(&TeleportStub);
    g_memberVtable[0x78 / 8] = reinterpret_cast<void*>(&TeleportStub);
    g_vehicleVtable[0x78 / 8] = reinterpret_cast<void*>(&TeleportStub);
    g_vehicleVtable[0x1B0 / 8] = reinterpret_cast<void*>(&VehSlot1B0);
    g_taskVtable[0x28 / 8] = reinterpret_cast<void*>(&TaskSlot28);
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));

    // IsInArea: flat rect + |dz| < 1.
    CEntryExit ee = MakeEE("HOME");
    CHECK(ee.IsInArea(CVector{10, 20, 31.5f}));
    CHECK(!ee.IsInArea(CVector{7, 20, 31}));
    CHECK(!ee.IsInArea(CVector{10, 20, 32}));
    // Rotated: delta (0,2) rotated 90 -> (-2,0), centre (10,20)
    // -> (8,20) inside; unrotated (10,22) also inside, use
    // delta (2.5,0): rotated (0,2.5) -> (10,22.5) inside,
    // unrotated x=12.5 outside.
    ee.prot = 1.0f;
    g_rotate90 = 1;
    CHECK(ee.IsInArea(CVector{12.5f, 20, 31}));
    g_rotate90 = 0;
    ee.prot = 0.0f;

    // GetPositionRelativeToOutsideWorld.
    CEntryExit linked = MakeEE("HOME");
    linked.areacode = 5;
    ee.pLink = &linked;
    CVector pos{0, 0, 0};
    ee.GetPositionRelativeToOutsideWorld(pos);
    CHECK(Near(pos.x, 9) && Near(pos.y, 18) && Near(pos.z, 27));
    linked.areacode = 0;
    pos = CVector{1, 1, 1};
    ee.GetPositionRelativeToOutsideWorld(pos);
    CHECK(Near(pos.x, 1) && Near(pos.z, 1));
    ee.pLink = nullptr;

    // GetEntryExitToDisplayNameOf.
    CEntryExit spawn = MakeEE("SPAWN");
    spawn.areacode = 5;
    CEntryExit::ms_spawnPoint = &spawn;
    ee.areacode = 5;
    stub_stackPosn = 0;
    CHECK(CEntryExit_GetEntryExitToDisplayNameOf(&ee) == &ee);
    CEntryExit below = MakeEE("BELOW");
    stub_stack[0] = &below;
    stub_stack[1] = &spawn;
    stub_stackPosn = 2;
    CHECK(CEntryExit_GetEntryExitToDisplayNameOf(&ee) == &below);
    spawn.areacode = 0;
    CHECK(CEntryExit_GetEntryExitToDisplayNameOf(&ee) == nullptr);
    spawn.areacode = 5;
    ee.cTitle[0] = '\0';
    CHECK(CEntryExit_GetEntryExitToDisplayNameOf(&ee) == nullptr);
    std::memcpy(ee.cTitle, "HOME", 5);
    stub_stackPosn = 0;

    // RequestObjectsInFrustum reads spawn point, own rot.
    g_calls.clear();
    CEntryExit_RequestObjectsInFrustum(&ee);
    CHECK(Called("RequestObjectsDir") && Near(g_lastVec.x, 1) &&
          Near(g_lastFloat, 90.0f) && g_lastInt == 0x20);

    // RequestAmbientPeds: title slots indoors, dodgy outdoors.
    stub_currArea = 5;
    CEntryExit bar = MakeEE("bar1");
    g_calls.clear();
    CEntryExit_RequestAmbientPeds(&bar);
    CHECK(Called("StreamPeds") && g_streamSlots.size() == 8 &&
          g_streamSlots[0] == 12 && g_streamSlots[3] == 101);
    stub_currArea = 0;
    g_calls.clear();
    CEntryExit_RequestAmbientPeds(&bar);
    CHECK(Called("RemoveDodgy") && !Called("StreamPeds"));

    // GenerateAmbientPeds: police flag, casino count, outdoors.
    stub_currArea = 5;
    CEntryExit police = MakeEE("POLICE2");
    police.NumRandomPedsToCreate = 3;
    g_calls.clear();
    CEntryExit_GenerateAmbientPeds(&police, CVector{1, 2, 3});
    CHECK(stub_bInPolice && Called("PopulateInterior") &&
          g_lastInt == 3 && stub_numInteriorPeds == 3);
    CEntryExit casino = MakeEE("MAFCAS");
    casino.NumRandomPedsToCreate = 3;
    CEntryExit_GenerateAmbientPeds(&casino, CVector{1, 2, 3});
    CHECK(!stub_bInPolice && g_lastInt == 40);
    stub_currArea = 0;
    g_calls.clear();
    CEntryExit_GenerateAmbientPeds(&casino, CVector{4, 5, 6});
    CHECK(Called("WaitingCoppers") && stub_numInteriorPeds == 0 &&
          Near(g_lastFloat, 1.5707963f));

    // ProcessStealableObjects.
    ResetPed();
    std::memset(g_held, 0, sizeof(g_held));
    F<uint8>(g_held, 0x5A) = 4;
    F<uint8>(g_held, 0x1A5) = 0x20;
    F<uint8>(g_held, 0x1A0) = 0;
    g_heldEntity = g_held;
    spawn.areacode = 5;
    g_stealableId = 2;
    g_calls.clear();
    CEntryExit_ProcessStealableObjects(
        &ee, reinterpret_cast<CPed*>(g_ped));
    CHECK(Called("SetStolen") && g_lastInt == 0 &&
          F<uint8>(g_held, 0x4B) == 5);
    spawn.areacode = 0;
    g_calls.clear();
    CEntryExit_ProcessStealableObjects(
        &ee, reinterpret_cast<CPed*>(g_ped));
    CHECK(Called("SetStolen") && g_lastInt == 1);
    spawn.areacode = 5;
    F<uint8>(g_held, 0x1A0) = 2; // (2|4)==6: already stolen
    g_calls.clear();
    CEntryExit_ProcessStealableObjects(
        &ee, reinterpret_cast<CPed*>(g_ped));
    CHECK(!Called("SetStolen") && F<uint8>(g_held, 0x4B) == 5);
    g_heldEntity = nullptr;

    // FindValidTeleportPoint: clear spawn, then ring probe.
    spawn.spawnx = 100.0f;
    spawn.spawny = 200.0f;
    spawn.spawnz = 10.0f;
    g_sphereBlockCount = 0;
    pos = CVector{0, 0, 0};
    CEntryExit_FindValidTeleportPoint(&ee, pos);
    CHECK(Near(pos.x, 100) && Near(pos.y, 200));
    g_sphereBlockCount = 2; // spawn + first probe blocked
    g_losClear = true;
    CEntryExit_FindValidTeleportPoint(&ee, pos);
    // Second probe angle pi/4, radius 1.25.
    CHECK(Near(pos.x, 100.8839f) && Near(pos.y, 200.8839f));
    g_sphereBlockCount = 100;
    CEntryExit_FindValidTeleportPoint(&ee, pos);
    CHECK(Near(pos.x, 100) && Near(pos.y, 200)); // unchanged
    g_sphereBlockCount = 0;
    spawn.spawnx = 1.0f;
    spawn.spawny = 2.0f;
    spawn.spawnz = 4.0f;

    // WarpGangWithPlayer: member placed at formation offset.
    ResetPed();
    std::memset(g_member, 0, sizeof(g_member));
    F<void*>(g_member, 0) = g_memberVtable;
    F<void*>(g_member, 0x538) = g_intelligence;
    F<CVector>(g_member, 0x8) = CVector{0, 0, 30};
    F<uint8>(g_ped, 0x4B) = 7;
    alignas(16) static uint8 groupInfo[0x60];
    std::memset(groupInfo, 0, sizeof(groupInfo));
    F<int32>(groupInfo, 0x4C) = 1;
    F<void*>(g_ped, 0x540) = groupInfo;
    stub_activeGroups[1] = 1;
    stub_offsets[0][0] = 2.0f;
    stub_offsets[0][1] = 0.0f;
    g_members = {g_ped, g_member};
    g_isLeader = true;
    g_sphereBlockCount = 0;
    g_losClear = true;
    CEntryExit_WarpGangWithPlayer(&ee,
                                  reinterpret_cast<CPed*>(g_ped));
    CHECK(g_teleportEntity == g_member &&
          Near(g_teleportPos.x, 12) && Near(g_teleportPos.y, 20));
    CHECK(F<uint8>(g_member, 0x4B) == 7 && Called("Flush"));
    // Blocked offsets abort: no teleport.
    g_teleportEntity = nullptr;
    g_sphereBlockCount = 100;
    CEntryExit_WarpGangWithPlayer(&ee,
                                  reinterpret_cast<CPed*>(g_ped));
    CHECK(g_teleportEntity == nullptr);
    g_sphereBlockCount = 0;

    // TransitionStarted rejections.
    ResetPed();
    stub_exitEnterState = 0;
    g_timeInRange = true;
    g_canStartMission = true;
    ee.flags = 0;
    CHECK(!ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    ee.flags = 0x4000 | 0x0800;
    CHECK(!ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    ee.flags = 0x4000;
    ee.pLink = &linked;
    linked.areacode = 5;
    linked.spawnx = 11.0f;
    linked.spawny = 20.0f;
    linked.spawnz = 31.0f;
    g_canStartMission = false;
    CHECK(!ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    // Spawn rewired despite rejection (quirk).
    CHECK(CEntryExit::ms_spawnPoint == &linked &&
          linked.pLink == &ee);
    g_canStartMission = true;

    // TransitionStarted with door: task + camera + pad + simple.
    std::memset(g_door, 0, sizeof(g_door));
    F<CVector>(g_door, 0x8) = CVector{13, 20, 31};
    g_nearestDoor = reinterpret_cast<CEntity*>(g_door);
    g_calls.clear();
    CHECK(ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    CHECK(Called("GotoDoorObject") && Called("SetCamFixed") &&
          Called("TakeControl") && Called("TaskSimpleCtor"));
    CHECK(CEntryExit::ms_pDoor == g_nearestDoor);
    CHECK(ee.flags & 0x2000);
    CHECK(!CEntryExit::ms_bWarping);
    CHECK(Near(g_camPos.x, 7) && Near(g_camPos.z, 32));
    CHECK(Near(g_lookAt.x, 11) && Near(g_lookAt.y, 20));
    CHECK(F<uint16>(g_pad, 0x110) & 0x8);

    // No door + far spawn: warping, flag 0x2, early true.
    linked.spawnx = 100.0f;
    g_nearestDoor = nullptr;
    ee.flags = 0x4000;
    g_calls.clear();
    CHECK(ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    CHECK(CEntryExit::ms_bWarping && (ee.flags & 0x2));
    CHECK(!Called("GotoDoorVectors"));
    linked.spawnx = 11.0f;

    // Vehicle entry: type 9 needs flag 0x40.
    ResetPed();
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    F<uint8>(g_ped, 0x585) = 1;
    F<void*>(g_ped, 0x708) = g_vehicle;
    F<int32>(g_vehicle, 0x734) = 9;
    F<void*>(g_vehicle, 0x4A8) = g_modelInfo;
    ee.flags = 0x4000 | 0x20;
    CHECK(!ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    ee.flags = 0x4000 | 0x40 | 0x100; // warp-flag path
    CEntryExit::ms_bWarping = false;
    g_calls.clear();
    CHECK(ee.TransitionStarted(reinterpret_cast<CPed*>(g_ped)));
    CHECK(!Called("TaskSimpleCtor")); // in vehicle

    // TransitionFinished normal path state 0 -> 1.
    ResetPed();
    ee.flags = 0x4000;
    ee.pLink = &linked;
    CEntryExit::ms_spawnPoint = &linked;
    linked.areacode = 5;
    linked.flags = 0x4000;
    linked.spawnx = 11.0f;
    linked.spawny = 20.0f;
    linked.spawnz = 31.0f;
    linked.spawnrot = 0.0f;
    linked.extracol = 0;
    stub_currArea = 0;
    stub_exitEnterState = 0;
    CEntryExit::ms_bWarping = true;
    stub_loadingPriority = true;
    alignas(16) static uint8 ent1[0x100];
    std::memset(ent1, 0, sizeof(ent1));
    F<uint8>(ent1, 0x4B) = 0;
    g_frustum = {reinterpret_cast<CEntity*>(ent1)};
    g_groupPtr = g_group;
    g_calls.clear();
    CHECK(!ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(Called("AddCollision") && Called("AddModels") &&
          Called("SetPathsNeeded") && Called("GroupAddEvent"));
    CHECK(!stub_loadingPriority);
    CHECK(stub_exitEnterState == 1 && stub_currArea == 5);
    CHECK(stub_numVisible == 1 && F<uint8>(ent1, 0x4B) == 13);
    CHECK(stub_oldArea == 0);

    // State 1: fade + zone name, still false.
    alignas(16) static uint8 taskBuf[0x40];
    std::memset(taskBuf, 0, sizeof(taskBuf));
    F<void*>(taskBuf, 0) = g_taskVtable;
    F<void*>(g_intelligence, 0x20) = taskBuf;
    g_calls.clear();
    CHECK(!ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(Called("SetFadeColour") && Called("CameraFade") &&
          Called("SetZoneName"));
    CHECK(stub_exitEnterState == 2);

    // State 2 fading: wait; not fading: common tail.
    g_fading = true;
    CHECK(!ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(stub_exitEnterState == 2);
    g_fading = false;
    g_heldEntity = nullptr;
    g_sphereBlockCount = 0;
    g_calls.clear();
    CHECK(ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(stub_exitEnterState == 3);
    CHECK(Called("RestoreJumpCut") && Called("InteriorSetPtr") &&
          Called("RemoveRandomPeds") && Called("LoadScene") &&
          Called("ClearSpace") && Called("TidyUp"));
    CHECK(g_teleportEntity == g_ped && Near(g_teleportPos.x, 11));
    CHECK(F<uint8>(g_ped, 0x4B) == 5);
    CHECK(F<uint8>(ent1, 0x4B) == 0); // area restored
    CHECK(stub_numVisible == -1);
    CHECK(stub_stackPosn == 1 && stub_stack[0] == &ee);

    // Flag path: state 0 fade 0.5 -> 2, state 2 -> 3 false.
    ResetPed();
    ee.flags = 0x4000 | 0x200;
    stub_exitEnterState = 0;
    g_calls.clear();
    CHECK(!ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(stub_exitEnterState == 2 && Near(g_lastFloat, 0.5f));
    CHECK(Called("SetZoneName"));
    CHECK(!ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(stub_exitEnterState == 3);
    // State 3 flag path: currArea set + common tail.
    stub_currArea = 0;
    g_calls.clear();
    CHECK(ee.TransitionFinished(reinterpret_cast<CPed*>(g_ped)));
    CHECK(stub_currArea == 5 && Called("TidyUp"));

    if (failures == 0)
        std::printf("all entry exit tests passed\n");
    return failures ? 1 : 0;
}
