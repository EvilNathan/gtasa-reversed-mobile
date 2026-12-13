// Host tests for CCarEnterExit (reversed, NOT verified on
// device). Externals not yet reversed are stubbed here (strong
// only in this test); stubs for already-reversed symbols are
// weak so the real definitions win when linked. No
// libc/std::/global new/delete/vtable/typeinfo stubs
// (CTask::operator new is a game symbol, stubbed strong).
#include "../source/game/Task/TaskCarUtils.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Maths/Maths.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uintptr_t>(base) +
                                 offset);
}

// ---- controllable stub state ----
static bool stub_canOpenLocks = true;
static int stub_canOpenLocksCalls = 0;
static bool stub_losClear = true;
static bool stub_verticalHit = true;
static float stub_colZ = 0.0f;
static void* stub_sphereHit = nullptr;
static bool stub_lineHit = false;
static void* stub_lineHitEntity = nullptr;
static bool stub_canBeDriven = true;
static uint8 stub_lawEnforcement = 0;
static uint8 stub_upsideDown = 0;
static uint8 stub_onItsSide = 0;
static uint8 stub_checkUpsideDown = 0;
static bool stub_isPlayer = false;
static bool stub_friendly = false;
static bool stub_sameGroup = false;
static void* stub_pedsGroup = nullptr;
static bool stub_anyoneUsingCar = false;
static CVector stub_animOffset(0.0f, 0.0f, 0.0f);
static int stub_lastAnimOffsetIndex = -1;
static int stub_blendGroup = -1, stub_blendAnim = -1;
static int stub_clearFlags = -1;
static int stub_eventDoor = -999;
static int stub_eventAdds = 0;
static uint8 stub_melee = 0;
static int16 stub_walkLR = 0, stub_walkUD = 0;
static int stub_taskType = 0;
static void* stub_assocChain[4] = {};
static int stub_assocIndex = 0;
static bool stub_sphereTestResult = false;
static int stub_setTaskSlot = -1;
static int stub_processPedCalls = 0;

// ---- globals ----
extern "C" __attribute__((weak)) void* stub_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) void* stub_modelInfoPtrs[20000] = {};
extern "C" __attribute__((weak)) char stub_theCamera[0x200]
    asm("TheCamera");
__attribute__((weak)) char stub_theCamera[0x200] = {};
extern "C" __attribute__((weak)) uint32 stub_timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timerMs = 0;
extern "C" char stub_vehicleAnimGroups[0x94 * 128]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
char stub_vehicleAnimGroups[0x94 * 128] = {};

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_Multiply3x3(
    const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
extern "C" __attribute__((weak)) CVector stub_MatrixMul(
    const CMatrix& m, const CVector& v) asm("_ZmlRK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_MatrixMul(
    const CMatrix& m, const CVector& v) {
    CVector r = stub_Multiply3x3(m, v);
    r.x += m.tx;
    r.y += m.ty;
    r.z += m.tz;
    return r;
}
extern "C" __attribute__((weak)) CMatrix& stub_Invert(const CMatrix& m,
                                                      CMatrix& out)
    asm("_Z6InvertRK7CMatrixRS_");
extern "C" __attribute__((weak)) CMatrix& stub_Invert(const CMatrix& m,
                                                      CMatrix& out) {
    out = m; // identity in tests
    out.tx = -m.tx;
    out.ty = -m.ty;
    out.tz = -m.tz;
    return out;
}
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*)
    asm("_ZN7CMatrixD1Ev");
extern "C" __attribute__((weak)) void stub_MatrixDtor(CMatrix*) {}
extern "C" __attribute__((weak)) CMatrix& stub_MatrixAssign(CMatrix*,
                                                            const CMatrix&)
    asm("_ZN7CMatrixaSERKS_");
extern "C" __attribute__((weak)) CMatrix& stub_MatrixAssign(
    CMatrix* self, const CMatrix& other) {
    std::memcpy(static_cast<void*>(self), &other, sizeof(CMatrix));
    return *self;
}
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    *out = stub_MatrixMul(m, v);
}
#define WEAK_BOOL(name, sym, expr)                                      \
    extern "C" __attribute__((weak)) bool name(const void*) asm(sym);   \
    extern "C" __attribute__((weak)) bool name(const void*) {           \
        return (expr);                                                  \
    }
WEAK_BOOL(stub_CanBeDriven, "_ZNK8CVehicle11CanBeDrivenEv",
          stub_canBeDriven)
WEAK_BOOL(stub_IsPlayer, "_ZNK4CPed8IsPlayerEv", stub_isPlayer)
#undef WEAK_BOOL
#define WEAK_U8(name, sym, expr)                                        \
    extern "C" __attribute__((weak)) uint8 name(const void*) asm(sym);  \
    extern "C" __attribute__((weak)) uint8 name(const void*) {          \
        return (expr);                                                  \
    }
WEAK_U8(stub_LawEnforcement, "_ZNK8CVehicle23IsLawEnforcementVehicleEv",
        stub_lawEnforcement)
WEAK_U8(stub_UpsideDown, "_ZNK8CVehicle12IsUpsideDownEv", stub_upsideDown)
WEAK_U8(stub_OnItsSide, "_ZNK8CVehicle11IsOnItsSideEv", stub_onItsSide)
#undef WEAK_U8
extern "C" __attribute__((weak)) bool stub_CanPedOpenLocks(const void*,
                                                           const void*)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
extern "C" __attribute__((weak)) bool stub_CanPedOpenLocks(const void*,
                                                           const void*) {
    stub_canOpenLocksCalls++;
    return stub_canOpenLocks;
}
extern "C" __attribute__((weak)) void stub_ClearGettingInFlags(void*,
                                                               uint8)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
extern "C" __attribute__((weak)) void stub_ClearGettingInFlags(void*,
                                                               uint8 f) {
    stub_clearFlags = f;
}
extern "C" __attribute__((weak)) bool stub_IsFriendlyWith(const void*,
                                                          const char&)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed");
extern "C" __attribute__((weak)) bool stub_IsFriendlyWith(const void*,
                                                          const char&) {
    return stub_friendly;
}
extern "C" __attribute__((weak)) bool stub_ProcessLineOfSight(
    const CVector&, const CVector&, void*, void*&, bool, bool, bool,
    bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
extern "C" __attribute__((weak)) bool stub_ProcessLineOfSight(
    const CVector&, const CVector&, void*, void*& hit, bool, bool, bool,
    bool, bool, bool, bool, bool) {
    hit = stub_lineHitEntity;
    return stub_lineHit;
}
extern "C" __attribute__((weak)) bool stub_GetIsLineOfSightClear(
    const CVector&, const CVector&, bool, bool, bool, bool, bool, bool,
    bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" __attribute__((weak)) bool stub_GetIsLineOfSightClear(
    const CVector&, const CVector&, bool, bool, bool, bool, bool, bool,
    bool) {
    return stub_losClear;
}
extern "C" __attribute__((weak)) void* stub_TestSphereAgainstWorld(
    CVector, float, const void*, bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
extern "C" __attribute__((weak)) void* stub_TestSphereAgainstWorld(
    CVector, float, const void*, bool, bool, bool, bool, bool, bool) {
    return stub_sphereHit;
}
extern "C" __attribute__((weak)) bool stub_ProcessVerticalLine(
    const CVector&, float, void*, void*&, bool, bool, bool, bool, bool,
    bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
extern "C" __attribute__((weak)) bool stub_ProcessVerticalLine(
    const CVector&, float, void* colPoint, void*&, bool, bool, bool,
    bool, bool, bool, void*) {
    At<float>(colPoint, 0x8) = stub_colZ;
    return stub_verticalHit;
}
static void* stub_colModelPtr = nullptr;
extern "C" __attribute__((weak)) void* stub_GetColModel(const void*)
    asm("_ZN7CEntity11GetColModelEv");
extern "C" __attribute__((weak)) void* stub_GetColModel(const void*) {
    return stub_colModelPtr;
}
extern "C" __attribute__((weak)) bool stub_TestLineSphere(const void*,
                                                          const void*)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
extern "C" __attribute__((weak)) bool stub_TestLineSphere(const void*,
                                                          const void*) {
    return stub_sphereTestResult;
}
extern "C" __attribute__((weak)) void stub_BikeDoorPos(const void*,
                                                       CVector& out,
                                                       CVector offset,
                                                       CVector seat)
    asm("_ZN5CBike29GetCorrectedWorldDoorPositionER7CVectorS0_S0_");
extern "C" __attribute__((weak)) void stub_BikeDoorPos(const void*,
                                                       CVector& out,
                                                       CVector offset,
                                                       CVector seat) {
    out = CVector(seat.x + offset.x, seat.y + offset.y, seat.z + offset.z);
}
alignas(8) static char stub_pad[0x200] = {};
extern "C" __attribute__((weak)) void* stub_GetPadFromPlayer(const void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
extern "C" __attribute__((weak)) void* stub_GetPadFromPlayer(const void*) {
    return stub_pad;
}
extern "C" __attribute__((weak)) uint8 stub_MeleeAttackJustDown(void*)
    asm("_ZN4CPad19MeleeAttackJustDownEv");
extern "C" __attribute__((weak)) uint8 stub_MeleeAttackJustDown(void*) {
    return stub_melee;
}
extern "C" __attribute__((weak)) int16 stub_GetPedWalkLeftRight(void*)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
extern "C" __attribute__((weak)) int16 stub_GetPedWalkLeftRight(void*) {
    return stub_walkLR;
}
extern "C" __attribute__((weak)) int16 stub_GetPedWalkUpDown(void*)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
extern "C" __attribute__((weak)) int16 stub_GetPedWalkUpDown(void*) {
    return stub_walkUD;
}
extern "C" __attribute__((weak)) float stub_GetRadianAngle(float, float,
                                                           float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float stub_GetRadianAngle(float a,
                                                           float b, float c,
                                                           float d) {
    return std::atan2(c - a, d - b);
}
extern "C" __attribute__((weak)) void stub_RestartNonPartialAnims(void*)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
extern "C" __attribute__((weak)) void stub_RestartNonPartialAnims(void*) {}
extern "C" __attribute__((weak)) void stub_StopNonPartialAnims(void*)
    asm("_ZN4CPed19StopNonPartialAnimsEv");
extern "C" __attribute__((weak)) void stub_StopNonPartialAnims(void*) {}
extern "C" __attribute__((weak)) void* stub_GetFirstAssoc(void*, uint32)
    asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
extern "C" __attribute__((weak)) void* stub_GetFirstAssoc(void*, uint32) {
    stub_assocIndex = 0;
    return stub_assocChain[0];
}
extern "C" __attribute__((weak)) void* stub_GetNextAssoc(void*, uint32)
    asm("_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj");
extern "C" __attribute__((weak)) void* stub_GetNextAssoc(void*, uint32) {
    return stub_assocChain[++stub_assocIndex];
}
extern "C" __attribute__((weak)) void* stub_GetAssoc(void*, uint32)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
extern "C" __attribute__((weak)) void* stub_GetAssoc(void*, uint32) {
    return stub_assocChain[0];
}
extern "C" __attribute__((weak)) void* stub_BlendAnimation(void*, int32,
                                                            int32, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
extern "C" __attribute__((weak)) void* stub_BlendAnimation(void*, int32 g,
                                                            int32 a, float) {
    stub_blendGroup = g;
    stub_blendAnim = a;
    return nullptr;
}
extern "C" __attribute__((weak)) int32 stub_GetAnimBlockIndex(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
extern "C" __attribute__((weak)) int32 stub_GetAnimBlockIndex(
    const char* name) {
    return std::strcmp(name, "int_house") == 0 ? 3 : 5;
}
extern "C" __attribute__((weak)) void stub_AddAnimBlockRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
extern "C" __attribute__((weak)) void stub_AddAnimBlockRef(int32) {}
extern "C" __attribute__((weak)) void stub_RemoveAnimBlockRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
extern "C" __attribute__((weak)) void stub_RemoveAnimBlockRef(int32) {}
alignas(8) static char stub_assoc[0x40] = {};
alignas(8) static char stub_hierarchy[0x40] = {};
alignas(8) static char stub_sequence[0x40] = {};
alignas(8) static char stub_keyFrames[0x100] = {};
extern "C" __attribute__((weak)) void* stub_GetAnimAssociation(int32,
                                                               int32)
    asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
extern "C" __attribute__((weak)) void* stub_GetAnimAssociation(int32,
                                                               int32) {
    At<void*>(stub_assoc, 0x18) = stub_hierarchy;
    At<void*>(stub_hierarchy, 0x8) = stub_sequence;
    At<uint16>(stub_sequence, 0x4) = 0;    // stride 0x14
    At<int16>(stub_sequence, 0x6) = 3;     // 3 keyframes
    At<void*>(stub_sequence, 0x8) = stub_keyFrames;
    // keyframe translations at +0x14, stride 0x14
    At<CVector>(stub_keyFrames, 0x14) = CVector(1.0f, 2.0f, 3.0f);
    At<CVector>(stub_keyFrames + 0x28, 0x14) = CVector(4.0f, 6.0f, 3.0f);
    return stub_assoc;
}
extern "C" __attribute__((weak)) void stub_UncompressAnimation(void*)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
extern "C" __attribute__((weak)) void stub_UncompressAnimation(void*) {}
extern "C" __attribute__((weak)) void stub_RequestModel(int32, int32)
    asm("_ZN10CStreaming12RequestModelEii");
extern "C" __attribute__((weak)) void stub_RequestModel(int32, int32) {}
extern "C" __attribute__((weak)) void stub_LoadAllRequestedModels(bool)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
extern "C" __attribute__((weak)) void stub_LoadAllRequestedModels(bool) {}

// ---- strong stubs for not-yet-reversed symbols ----
extern "C" bool stub_AreInSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" bool stub_AreInSameGroup(const void*, const void*) {
    return stub_sameGroup;
}
extern "C" void* stub_GetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" void* stub_GetPedsGroup(const void*) { return stub_pedsGroup; }
extern "C" bool stub_IsAnyoneUsingCar(const void*, const char&)
    asm("_ZNK9CPedGroup16IsAnyoneUsingCarERK8CVehicle");
extern "C" bool stub_IsAnyoneUsingCar(const void*, const char&) {
    return stub_anyoneUsingCar;
}
extern "C" uint8 stub_IsCarUpsideDown(void*, const void*)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
extern "C" uint8 stub_IsCarUpsideDown(void*, const void*) {
    return stub_checkUpsideDown;
}
__attribute__((weak)) CVector stub_ComputeAnimDoorOffsets(const void*,
                                                          int32)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
__attribute__((weak)) CVector stub_ComputeAnimDoorOffsets(const void*,
                                                          int32 index) {
    stub_lastAnimOffsetIndex = index;
    return stub_animOffset;
}
extern "C" void* stub_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
static int32 stub_TaskType(void*) { return stub_taskType; }
static void* stub_taskVtable[8] = {};
alignas(8) static char stub_task[0x40] = {};
extern "C" void* stub_GetActiveTask(const void*) {
    stub_taskVtable[5] = reinterpret_cast<void*>(&stub_TaskType);
    At<void*>(stub_task, 0) = stub_taskVtable;
    return stub_task;
}
extern "C" void stub_SetTask(void*, void*, int32, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
extern "C" void stub_SetTask(void*, void*, int32 slot, bool) {
    stub_setTaskSlot = slot;
}
extern "C" void* stub_TaskNew(std::size_t) asm("_ZN5CTasknwEm");
extern "C" void* stub_TaskNew(std::size_t size) {
    return std::calloc(1, size);
}
extern "C" void stub_EventEnteredCtor(void*, const void*, const void*,
                                      int32)
    asm("_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei");
extern "C" void stub_EventEnteredCtor(void*, const void*, const void*,
                                      int32 door) {
    stub_eventDoor = door;
}
extern "C" void stub_EventEnteredDtor(void*)
    asm("_ZN25CEventPedEnteredMyVehicleD1Ev");
extern "C" void stub_EventEnteredDtor(void*) {}
extern "C" void stub_EventDraggedCtor(void*, const void*, const void*,
                                      bool)
    asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb");
extern "C" void stub_EventDraggedCtor(void*, const void*, const void*,
                                      bool) {}
extern "C" void stub_EventDraggedDtor(void*)
    asm("_ZN19CEventDraggedOutCarD1Ev");
extern "C" void stub_EventDraggedDtor(void*) {}
extern "C" void stub_EventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" void stub_EventGroupAdd(void*, void*, bool) {
    stub_eventAdds++;
}
#define STRONG_VOID(name, sym)                                          \
    extern "C" void name(void*, void*) asm(sym);                        \
    extern "C" void name(void*, void*) {}
STRONG_VOID(stub_DriverTaskCtor,
            "_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar")
STRONG_VOID(stub_PassengerTaskProcess,
            "_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed")
#undef STRONG_VOID
extern "C" void stub_DriverTaskProcess(void*, void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
extern "C" void stub_DriverTaskProcess(void*, void*) {
    stub_processPedCalls++;
}
extern "C" void stub_DriverTaskDtor(void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
extern "C" void stub_DriverTaskDtor(void*) {}
extern "C" void stub_PassengerTaskCtor(void*, void*, int32, void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar");
extern "C" void stub_PassengerTaskCtor(void*, void*, int32, void*) {}
extern "C" void stub_PassengerTaskDtor(void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev");
extern "C" void stub_PassengerTaskDtor(void*) {}
extern "C" void stub_DriveCtor(void*, void*)
    asm("_ZN20CTaskComplexCarDriveC1EP8CVehicle");
extern "C" void stub_DriveCtor(void*, void*) {}
extern "C" void stub_DriveWanderCtor(void*, void*, int32, float)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");
extern "C" void stub_DriveWanderCtor(void*, void*, int32, float) {}
extern "C" uint32 stub_GetPedFlag(int32) asm("_ZN8CPedType10GetPedFlagEi");
extern "C" uint32 stub_GetPedFlag(int32 type) {
    return 1u << type;
}
extern "C" void stub_SetAsAcquaintance(void*, int32, uint32)
    asm("_ZN13CAcquaintance17SetAsAcquaintanceEij");
extern "C" void stub_SetAsAcquaintance(void*, int32, uint32) {}

// ---- fake objects ----
alignas(16) static char vehicleBuf[0x900];
alignas(16) static char pedBuf[0xA00];
alignas(16) static char ped2Buf[0xA00];
alignas(16) static char handlingBuf[0x100];
alignas(16) static char modelInfoBuf[0x100];
alignas(16) static char structureBuf[0x100];
alignas(16) static char colModelBuf[0x100];
alignas(16) static char colDataBuf[0x100];
alignas(16) static char intelligenceBuf[0x100];
static CMatrix vehicleMat;
static CMatrix pedMat;
static void* vehicleVtable[0x40] = {};
static bool stub_doorReady = false, stub_doorFullyOpen = false;
static bool stub_doorClosed = true, stub_doorMissing = false;
static void* stub_rideData = nullptr;
static bool stub_DoorReady(const void*, int32) { return stub_doorReady; }
static bool stub_DoorFullyOpen(const void*, int32) {
    return stub_doorFullyOpen;
}
static bool stub_DoorClosed(const void*, int32) { return stub_doorClosed; }
static bool stub_DoorMissing(const void*, int32) {
    return stub_doorMissing;
}
static void* stub_GetRideAnimData(const void*) { return stub_rideData; }
static float stub_GetHeightAboveRoad(const void*) { return 0.25f; }

static CVehicle& Vehicle() {
    return *reinterpret_cast<CVehicle*>(vehicleBuf);
}
static CPed& Ped() { return *reinterpret_cast<CPed*>(pedBuf); }
static CPed& Ped2() { return *reinterpret_cast<CPed*>(ped2Buf); }

static void Reset() {
    std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
    std::memset(pedBuf, 0, sizeof(pedBuf));
    std::memset(ped2Buf, 0, sizeof(ped2Buf));
    std::memset(handlingBuf, 0, sizeof(handlingBuf));
    std::memset(modelInfoBuf, 0, sizeof(modelInfoBuf));
    std::memset(structureBuf, 0, sizeof(structureBuf));
    std::memset(colModelBuf, 0, sizeof(colModelBuf));
    std::memset(colDataBuf, 0, sizeof(colDataBuf));
    std::memset(intelligenceBuf, 0, sizeof(intelligenceBuf));
    vehicleMat = CMatrix();
    vehicleMat.xx = vehicleMat.yy = vehicleMat.zz = 1.0f;
    pedMat = vehicleMat;
    At<void*>(vehicleBuf, 0) = vehicleVtable;
    vehicleVtable[0x120 / 8] =
        reinterpret_cast<void*>(&stub_DoorReady);
    vehicleVtable[0x128 / 8] =
        reinterpret_cast<void*>(&stub_DoorFullyOpen);
    vehicleVtable[0x130 / 8] =
        reinterpret_cast<void*>(&stub_DoorClosed);
    vehicleVtable[0x138 / 8] =
        reinterpret_cast<void*>(&stub_DoorMissing);
    vehicleVtable[0x180 / 8] =
        reinterpret_cast<void*>(&stub_GetRideAnimData);
    vehicleVtable[0x1B0 / 8] =
        reinterpret_cast<void*>(&stub_GetHeightAboveRoad);
    At<CMatrix*>(vehicleBuf, 0x18) = &vehicleMat;
    At<CMatrix*>(pedBuf, 0x18) = &pedMat;
    At<void*>(vehicleBuf, 0x4A8) = handlingBuf;
    At<int16>(vehicleBuf, 0x32) = 400;
    stub_modelInfoPtrs[400] = modelInfoBuf;
    At<void*>(modelInfoBuf, 0x90) = structureBuf;
    At<void*>(modelInfoBuf, 0x30) = colModelBuf;
    At<int8>(modelInfoBuf, 0x7C) = 4;
    // seat locals: front (1,0,0), rear (1,-2,0)
    At<CVector>(structureBuf, 0x30) = CVector(1.0f, 0.0f, 0.0f);
    At<CVector>(structureBuf, 0x3C) = CVector(1.0f, -2.0f, 0.0f);
    At<float>(colModelBuf, 0x4) = -2.0f;
    At<float>(colModelBuf, 0x10) = 2.0f;
    stub_colModelPtr = colModelBuf;
    At<void*>(colModelBuf, 0x30) = colDataBuf;
    At<void*>(pedBuf, 0x538) = intelligenceBuf;
    At<float>(vehicleBuf, 0x634) = 1000.0f;
    stub_doorReady = stub_doorFullyOpen = stub_doorMissing = false;
    stub_doorClosed = true;
    stub_rideData = nullptr;
    stub_losClear = true;
    stub_verticalHit = true;
    stub_colZ = 0.0f;
    stub_sphereHit = nullptr;
    stub_lineHit = false;
    stub_lineHitEntity = nullptr;
    stub_animOffset = CVector(0.0f, 0.0f, 0.0f);
}

int main() {
    Reset();
    // door flags
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 8, false) == 4);
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 10, false) == 1);
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 18, false) == 1);
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 7, false) == 0);
    At<int32>(vehicleBuf, 0x734) = 9;
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 8, true) == 5);
    CHECK(CCarEnterExit::ComputeDoorFlag(Vehicle(), 8, false) == 4);
    CHECK(CCarEnterExit::ComputeOppositeDoorFlag(Vehicle(), 8, false) == 1);
    CHECK(CCarEnterExit::ComputeOppositeDoorFlag(Vehicle(), 11, true) == 10);
    CHECK(CCarEnterExit::IsDriverDoorFlag(Vehicle(), 5, true));
    CHECK(!CCarEnterExit::IsDriverDoorFlag(Vehicle(), 1, true));
    At<int32>(vehicleBuf, 0x734) = 0;
    CHECK(CCarEnterExit::IsDriverDoorFlag(Vehicle(), 1, true));

    // door in use / queries / health
    At<uint8>(vehicleBuf, 0x5EA) = 0x4;
    At<uint8>(vehicleBuf, 0x5EB) = 0x2;
    CHECK(CCarEnterExit::IsCarDoorInUse(Vehicle(), 8, 9));
    CHECK(CCarEnterExit::IsCarDoorInUse(Vehicle(), 9, 11));
    CHECK(!CCarEnterExit::IsCarDoorInUse(Vehicle(), 9, 10));
    stub_doorReady = true;
    CHECK(CCarEnterExit::IsCarDoorReady(Vehicle(), 8));
    stub_doorReady = false;
    stub_doorFullyOpen = true;
    CHECK(CCarEnterExit::IsCarDoorReady(Vehicle(), 8));
    CHECK(!CCarEnterExit::CarHasDoorToOpen(Vehicle(), 8));
    CHECK(!CCarEnterExit::CarHasPartiallyOpenDoor(Vehicle(), 8));
    stub_doorFullyOpen = false;
    stub_doorClosed = false;
    CHECK(CCarEnterExit::CarHasDoorToOpen(Vehicle(), 8));
    CHECK(CCarEnterExit::CarHasPartiallyOpenDoor(Vehicle(), 8));
    CHECK(CCarEnterExit::CarHasDoorToClose(Vehicle(), 8));
    stub_doorMissing = true;
    CHECK(!CCarEnterExit::CarHasDoorToOpen(Vehicle(), 8));
    stub_doorMissing = false;
    stub_canOpenLocks = true;
    CHECK(CCarEnterExit::CarHasOpenableDoor(Vehicle(), 99, Ped()));
    At<uint8>(vehicleBuf, 0x5A) = 0x22; // status 4, type 2
    CHECK(CCarEnterExit::IsVehicleHealthy(Vehicle()));
    At<uint8>(vehicleBuf, 0x5A) = 0x2A; // status 5
    CHECK(!CCarEnterExit::IsVehicleHealthy(Vehicle()));
    At<float>(pedBuf, 0x6AC) = 1.0f;
    CHECK(CCarEnterExit::IsPedHealthy(Ped()));

    // jacking
    stub_doorClosed = true;
    stub_canOpenLocksCalls = 0;
    CHECK(!CCarEnterExit::IsCarQuickJackPossible(Vehicle(), 10, Ped()));
    CHECK(stub_canOpenLocksCalls == 1); // called, result discarded
    At<CPed*>(vehicleBuf, 0x5A0) = &Ped2();
    At<CPed*>(vehicleBuf, 0x5A8) = &Ped();
    CHECK(CCarEnterExit::IsCarSlowJackRequired(Vehicle(), 10, Ped()));
    CHECK(CCarEnterExit::IsCarSlowJackRequired(Vehicle(), 8, Ped()));
    CHECK(!CCarEnterExit::IsCarSlowJackRequired(Vehicle(), 11, Ped()));
    CHECK(CCarEnterExit::ComputeQuickJackedPed(Vehicle(), 10) == &Ped2());
    CHECK(CCarEnterExit::ComputeSlowJackedPed(Vehicle(), 8) == &Ped());
    CHECK(CCarEnterExit::ComputeSlowJackedPed(Vehicle(), 9) == nullptr);

    // target doors
    CHECK(CCarEnterExit::ComputeTargetDoorToExit(Vehicle(), Ped2()) == 10);
    CHECK(CCarEnterExit::ComputeTargetDoorToExit(Vehicle(), Ped()) == 8);
    CHECK(CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(Vehicle(),
                                                             0) == 8);
    CHECK(CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(Vehicle(),
                                                             2) == 9);
    CHECK(CCarEnterExit::ComputePassengerIndexFromCarDoor(Vehicle(),
                                                          11) == 1);
    CHECK(CCarEnterExit::ComputePassengerIndexFromCarDoor(Vehicle(),
                                                          10) == -1);

    // position to open door (identity matrix at origin)
    Reset();
    CVector pos = CCarEnterExit::GetPositionToOpenCarDoor(Vehicle(), 8);
    CHECK_F(pos.x, 1.0f);
    CHECK_F(pos.y, 0.0f);
    pos = CCarEnterExit::GetPositionToOpenCarDoor(Vehicle(), 10);
    CHECK_F(pos.x, -1.0f);
    pos = CCarEnterExit::GetPositionToOpenCarDoor(Vehicle(), 11);
    CHECK_F(pos.x, 1.0f);
    CHECK_F(pos.y, -2.0f);
    CHECK(stub_lastAnimOffsetIndex == 1);
    pos = CCarEnterExit::GetPositionToOpenCarDoor(Vehicle(), 18);
    CHECK(stub_lastAnimOffsetIndex == 2);

    // room to leave
    CHECK(CCarEnterExit::IsRoomForPedToLeaveCar(Vehicle(), 8, nullptr));
    stub_losClear = false;
    CHECK(!CCarEnterExit::IsRoomForPedToLeaveCar(Vehicle(), 8, nullptr));
    stub_losClear = true;
    CHECK(!CCarEnterExit::IsRoomForPedToLeaveCar(Vehicle(), 7, nullptr));

    // path blocked
    At<int16>(colDataBuf, 0x0) = 2;
    alignas(8) static char spheres[0x28] = {};
    At<void*>(colDataBuf, 0x8) = spheres;
    stub_sphereTestResult = false;
    CHECK(!CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(
        Ped(), Vehicle(), CVector(1.0f, 0.0f, 0.0f)));
    stub_sphereTestResult = true;
    CHECK(CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(
        Ped(), Vehicle(), CVector(1.0f, 0.0f, 0.0f)));

    // stealable / clear to drive away
    Reset();
    At<uint8>(vehicleBuf, 0x610) = 1;
    CHECK(CCarEnterExit::IsVehicleStealable(Vehicle(), Ped()));
    stub_lineHit = true;
    stub_lineHitEntity = ped2Buf;
    CHECK(!CCarEnterExit::IsVehicleStealable(Vehicle(), Ped()));
    CHECK(!CCarEnterExit::IsClearToDriveAway(Vehicle()));
    stub_lineHitEntity = vehicleBuf;
    CHECK(CCarEnterExit::IsClearToDriveAway(Vehicle()));
    stub_lineHit = false;
    At<float>(vehicleBuf, 0x634) = 600.0f;
    CHECK(!CCarEnterExit::IsVehicleStealable(Vehicle(), Ped()));

    // nearest passenger door: ped at rear-right door position
    Reset();
    pedMat.tx = 1.0f;
    pedMat.ty = -2.0f;
    CVector outPos;
    int32 outDoor = -1;
    CHECK(CCarEnterExit::GetNearestCarPassengerDoor(Ped(), Vehicle(),
                                                   outPos, outDoor, true,
                                                   true, true));
    CHECK(outDoor == 11);
    // nearest car door: ped at driver door position
    Reset();
    pedMat.tx = -1.0f;
    outDoor = 0;
    CHECK(CCarEnterExit::GetNearestCarDoor(Ped(), Vehicle(), outPos,
                                          outDoor));
    CHECK(outDoor == 10);
    CHECK_F(outPos.x, -1.0f);

    // player quit: stick pushed sideways after min time
    Reset();
    stub_timerMs = 10000;
    stub_walkLR = 128;
    stub_walkUD = 0;
    At<float>(pedBuf, 0x6C4) = 0.0f;
    At<float>(stub_theCamera, 0x154) = 0.0f;
    CHECK(CCarEnterExit::IsPlayerToQuitCarEnter(Ped(), Vehicle(), 0,
                                                nullptr));
    stub_walkLR = 0;
    CHECK(!CCarEnterExit::IsPlayerToQuitCarEnter(Ped(), Vehicle(), 0,
                                                 nullptr));
    stub_timerMs = 100; // before min quit time
    stub_walkLR = 128;
    CHECK(!CCarEnterExit::IsPlayerToQuitCarEnter(Ped(), Vehicle(), 0,
                                                 nullptr));

    // undragged passengers
    Reset();
    At<uint8>(vehicleBuf, 0x5EC) = 1;
    At<CPed*>(vehicleBuf, 0x5A8) = &Ped2();
    At<void*>(ped2Buf, 0x538) = intelligenceBuf;
    stub_eventAdds = 0;
    CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(Vehicle(), nullptr,
                                                      &Ped());
    CHECK(stub_eventAdds == 1);
    CHECK(stub_eventDoor == 8);
    At<CPed*>(vehicleBuf, 0x5A0) = &Ped2();
    CCarEnterExit::MakeUndraggedDriverPedLeaveCar(Vehicle(), Ped());
    CHECK(stub_eventAdds == 2);

    // anim removal / add
    alignas(8) static char assoc1[0x60] = {};
    alignas(8) static char assoc2[0x60] = {};
    stub_assocChain[0] = assoc1;
    stub_assocChain[1] = assoc2;
    stub_assocChain[2] = nullptr;
    CCarEnterExit::RemoveGetInAnims(Ped());
    CHECK_F(At<float>(assoc1, 0x34), -1000.0f);
    CHECK((At<uint16>(assoc2, 0x46) & 0x4) != 0);
    CCarEnterExit::AddInCarAnim(Vehicle(), &Ped(), false);
    CHECK(stub_blendAnim == 0x40);
    CCarEnterExit::AddInCarAnim(Vehicle(), &Ped(), true);
    CHECK(stub_blendAnim == 0x3C);

    // anim offsets
    CCarEnterExit::ms_bPedOffsetsCalculated = false;
    CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle();
    CHECK(CCarEnterExit::ms_bPedOffsetsCalculated);
    CHECK_F(CCarEnterExit::ms_vecPedGetUpAnimOffset.x, 1.0f);
    CHECK_F(CCarEnterExit::ms_vecPedBedLAnimOffset.x, 3.0f);
    CHECK_F(CCarEnterExit::ms_vecPedBedLAnimOffset.y, 4.0f);
    CHECK_F(CCarEnterExit::ms_vecPedQuickDraggedOutCarAnimOffset.x,
            -1.841797f);

    // quit entering
    Reset();
    stub_assocChain[0] = nullptr;
    At<uint8>(vehicleBuf, 0x5E9) = 2;
    At<uint8>(vehicleBuf, 0x5EC) = 3;
    stub_clearFlags = -1;
    CCarEnterExit::QuitEnteringCar(&Ped(), &Vehicle(), 10, false);
    CHECK(At<uint8>(vehicleBuf, 0x5E9) == 1);
    CHECK(stub_clearFlags == 1);
    CHECK((At<uint64>(pedBuf, 0x28) & 0x1) != 0);

    // set ped in car direct
    Reset();
    stub_processPedCalls = 0;
    stub_setTaskSlot = -1;
    CHECK(CCarEnterExit::SetPedInCarDirect(&Ped(), &Vehicle(), 10, true));
    CHECK(stub_processPedCalls == 1);
    CHECK(stub_setTaskSlot == 3);
    CHECK(CCarEnterExit::SetPedInCarDirect(&Ped(), &Vehicle(), 8, false));

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
