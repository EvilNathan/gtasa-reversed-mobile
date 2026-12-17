// Host tests for CTaskComplexSeekEntity<Standard> and
// <RadiusAngleOffset> (source/game/Task/TaskSeekEntityStdRad
// .cpp). Recording fakes for every external: stubs for
// already-reversed symbols are weak (attribute in front of the
// out-of-line definition), the base CTask/CTaskComplex helpers
// (weak inert stubs exist in collision_stubs.cpp) and the
// unmapped FindPlayerPed are strong and live only here. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs: the
// CarDriveTimed vtable is a weak extern in the .cpp and stays
// null here, and the calculator vtables/ComputeEntitySeekPos
// come from the real reversed calculator TUs at link time.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSeekEntityStdRad.h"

namespace {
int g_failures = 0;
#define CHECK(cond)                                              \
    do {                                                         \
        if (!(cond)) {                                           \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,  \
                        #cond);                                  \
            ++g_failures;                                        \
        }                                                        \
    } while (0)
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

struct Raw {
    alignas(8) char b[0x900];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x08, x);
    Put<float>(entity, 0x0C, y);
    Put<float>(entity, 0x10, z);
}
void SetType(void* entity, int type) {
    Put<uint8>(entity, 0x5A, static_cast<uint8>(type));
}

Raw g_ped, g_entity, g_sub, g_vehicle, g_player, g_playerData;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbort = true;
int g_subAbortCalls = 0;

struct Rec {
    std::string kind;
    void* self = nullptr;
    void* p = nullptr;
    long long a = 0, b = 0, c = 0;
    float f1 = 0, f2 = 0, f3 = 0;
    CVector v;
};
std::vector<Rec> g_recs;
std::vector<std::size_t> g_allocSizes;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;
bool g_sameGroup = false, g_isPlayer = false, g_isMember = false;
bool g_findZ = false;
float g_radian = 0.0f;
int g_registerCalls = 0, g_cleanCalls = 0, g_deleteCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

int Count(const char* kind) {
    int n = 0;
    for (auto& r : g_recs)
        if (r.kind == kind)
            ++n;
    return n;
}
const Rec* Last(const char* kind) {
    for (auto it = g_recs.rbegin(); it != g_recs.rend(); ++it)
        if (it->kind == kind)
            return &*it;
    return nullptr;
}
void Clear() {
    g_recs.clear();
    g_allocSizes.clear();
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_subAbortCalls = 0;
    g_registerCalls = g_cleanCalls = g_deleteCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
}
void ResetWorld() {
    Clear();
    for (Raw* r : {&g_ped, &g_entity, &g_sub, &g_vehicle,
                   &g_player, &g_playerData})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32, const void*) {
            ++g_subAbortCalls;
            return g_subAbort;
        });
    Put<void*>(&g_sub, 0, g_subVtable);
    g_subType = 999;
    g_subAbort = true;
    g_sameGroup = g_isPlayer = g_isMember = g_findZ = false;
    g_radian = 0.0f;
    SetPos(&g_ped, 0, 0, 0);
    SetPos(&g_entity, 10, 0, 0);
    SetType(&g_entity, 3);
}
CPed* Ped() { return reinterpret_cast<CPed*>(&g_ped); }
CEntity* Entity() {
    return reinterpret_cast<CEntity*>(&g_entity);
}
using SeekStd =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>;
using SeekRad = CTaskComplexSeekEntity<
    CEntitySeekPosCalculatorRadiusAngleOffset>;
void AttachSub(CTaskComplex& task) {
    task.m_pSubTask = reinterpret_cast<CTask*>(&g_sub);
}
void FreeTask(CTask* task) { std::free(task); }

} // namespace

// --- data symbols (strong, like sibling tests) ----------------
uint8 useDataFenceStub asm("UseDataFence") = 0;
int32 timerMsStub asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
int32 frameCounterStub asm("_ZN6CTimer14m_FrameCounterE") = 0;
alignas(8) uint8 pedGroupsStub[0x4A0 * 8]
    asm("_ZN10CPedGroups9ms_groupsE");
float headingFracStub
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.5f;
float headingTolStub
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.2f;

// --- strong base stubs ----------------------------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xA5, size); // allocation garbage
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x08, nullptr); // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    g_recs.push_back({"complexCtor", self});
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void* self) {
    g_recs.push_back({"complexDtor", self});
}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return &g_player; }

// --- weak stubs (already reversed) ----------------------------
#define WEAK __attribute__((weak))
WEAK void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void StubRegister(void* e, void** ref) {
    ++g_registerCalls;
    g_recs.push_back({"register", e, *ref});
}
WEAK void StubClean(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void StubClean(void* e, void** ref) {
    ++g_cleanCalls;
    g_recs.push_back({"clean", e, *ref});
}
WEAK void StubStandCtor(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
WEAK void StubStandCtor(void* s, int32 t, bool a, bool b,
                        float r) {
    Rec rec{"stand", s};
    rec.a = t; rec.b = a; rec.c = b; rec.f1 = r;
    g_recs.push_back(rec);
}
WEAK void StubStandDtor(void*) asm("_ZN21CTaskSimpleStandStillD1Ev");
WEAK void StubStandDtor(void* s) {
    g_recs.push_back({"standDtor", s});
}
WEAK bool StubStandProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
WEAK bool StubStandProcess(void* s, void* p) {
    g_recs.push_back({"standProcess", s, p});
    return true;
}
WEAK void StubTiredCtor(void*, int32)
    asm("_ZN16CTaskSimpleTiredC1Ei");
WEAK void StubTiredCtor(void* s, int32 t) {
    Rec rec{"tired", s}; rec.a = t; g_recs.push_back(rec);
}
WEAK void StubLeaveCarCtor(void*, void*, int32, int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
WEAK void StubLeaveCarCtor(void* s, void* v, int32 a, int32 b,
                           bool c, bool d) {
    Rec rec{"leaveCar", s, v};
    rec.a = a; rec.b = b; rec.c = (c ? 2 : 0) + (d ? 1 : 0);
    g_recs.push_back(rec);
}
WEAK void StubCarDriveCtor(void*, void*, void*, bool)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicleP28CTaskUtility"
        "LineUpPedWithCarb");
WEAK void StubCarDriveCtor(void* s, void* v, void* l, bool a) {
    Rec rec{"carDrive", s, v}; rec.a = a; rec.p = l;
    g_recs.push_back(rec);
}
WEAK void StubGoToCtor(void*, int32, const CVector&, float, float,
                       bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
WEAK void StubGoToCtor(void* s, int32 m, const CVector& t,
                       float r, float sd, bool a, bool b) {
    Rec rec{"goTo", s};
    rec.a = m; rec.v = t; rec.f1 = r; rec.f2 = sd;
    rec.b = a; rec.c = b;
    g_recs.push_back(rec);
}
WEAK void StubFollowCtor(void*, int32, const CVector&, float,
                         float, float, bool, int32, bool)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
WEAK void StubFollowCtor(void* s, int32 m, const CVector& t,
                         float r, float sd, float th, bool keep,
                         int32 time, bool blend) {
    Rec rec{"follow", s};
    rec.a = m; rec.v = t; rec.f1 = r; rec.f2 = sd; rec.f3 = th;
    rec.b = time; rec.c = (keep ? 2 : 0) + (blend ? 1 : 0);
    g_recs.push_back(rec);
}
WEAK void StubFollowSetTarget(void*, const void*, const CVector&,
                              float, float, float, bool)
    asm("_ZN27CTaskComplexFollowNodeRoute9SetTargetEPK4CPedRK7"
        "CVectorfffb");
WEAK void StubFollowSetTarget(void* s, const void* p,
                              const CVector& t, float r, float sd,
                              float th, bool force) {
    Rec rec{"followSetTarget", s, const_cast<void*>(p)};
    rec.v = t; rec.f1 = r; rec.f2 = sd; rec.f3 = th;
    rec.a = force;
    g_recs.push_back(rec);
}
WEAK void StubTurnCtor(void*, void*, float, float)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
WEAK void StubTurnCtor(void* s, void* e, float f, float t) {
    Rec rec{"turn", s, e}; rec.f1 = f; rec.f2 = t;
    g_recs.push_back(rec);
}
WEAK void StubSequenceCtor(void*) asm("_ZN20CTaskComplexSequenceC1Ev");
WEAK void StubSequenceCtor(void* s) {
    g_recs.push_back({"sequence", s});
}
WEAK void StubSequenceAdd(void*, void*)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
WEAK void StubSequenceAdd(void* s, void* t) {
    g_recs.push_back({"sequenceAdd", s, t});
}
WEAK void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
WEAK void StubSetMoveState(void* p, int32 m) {
    Rec rec{"setMoveState", p}; rec.a = m; g_recs.push_back(rec);
}
WEAK bool StubSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
WEAK bool StubSameGroup(const void*, const void*) {
    return g_sameGroup;
}
WEAK void StubDettach(void*) asm("_ZN4CPed20DettachPedFromEntityEv");
WEAK void StubDettach(void* p) {
    g_recs.push_back({"dettach", p});
}
WEAK void StubAttach(void*, void*, CVector, uint16, float, int32)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf"
        "11eWeaponType");
WEAK void StubAttach(void* p, void* e, CVector v, uint16 angle,
                     float f, int32 w) {
    Rec rec{"attach", p, e};
    rec.v = v; rec.a = angle; rec.f1 = f; rec.b = w;
    g_recs.push_back(rec);
}
WEAK bool StubFindZ(CVector*) asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
WEAK bool StubFindZ(CVector* pos) {
    g_recs.push_back({"findZ", pos});
    if (g_findZ)
        pos->z = 7.0f;
    return g_findZ;
}
WEAK void StubInvert(const void*, void*) asm("_Z6InvertRK7CMatrixRS_");
WEAK void StubInvert(const void* m, void* out) {
    g_recs.push_back({"invert", out, const_cast<void*>(m)});
    std::memset(out, 0, 0x50);
}
WEAK void StubMatrixDtor(void*) asm("_ZN7CMatrixD1Ev");
WEAK void StubMatrixDtor(void* s) {
    g_recs.push_back({"matrixDtor", s});
}
WEAK void StubFromMultiply3X3(void*, const void*, const CVector&)
    asm("_ZN7CVector15FromMultiply3X3ERK7CMatrixRKS_");
WEAK void StubFromMultiply3X3(void* self, const void*,
                              const CVector& v) {
    *static_cast<CVector*>(self) = v;
}
WEAK void StubNormalise(void*) asm("_ZN7CVector9NormaliseEv");
WEAK void StubNormalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    float mag = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (mag > 0) {
        v.x /= mag; v.y /= mag; v.z /= mag;
    }
}
WEAK float StubGetRadian(float, float, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
WEAK float StubGetRadian(float, float, float, float) {
    return g_radian;
}
WEAK float StubLimitRadian(float a)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
WEAK float StubLimitRadian(float a) { return a; }
WEAK bool StubIsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool StubIsPlayer(const void*) { return g_isPlayer; }
WEAK bool StubIsMember(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
WEAK bool StubIsMember(const void* m, const void* p) {
    g_recs.push_back({"isMember", const_cast<void*>(m),
                      const_cast<void*>(p)});
    return g_isMember;
}
WEAK void StubSay(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
WEAK void StubSay(void* p, uint16 phrase, uint32 a, float f,
                  uint8 c, uint8 d, uint8 e) {
    Rec rec{"say", p};
    rec.a = phrase; rec.b = a; rec.f1 = f;
    rec.c = c + d + e;
    g_recs.push_back(rec);
}
WEAK void StubAddFence() asm("_Z12AddDataFencev");
WEAK void StubAddFence() { ++g_fenceCalls; }
WEAK void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
WEAK void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
WEAK void StubLoad(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
WEAK void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
WEAK void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
WEAK void StubSerializeError(int32 e, int32 a) {
    ++g_serializeErrors;
    g_errorExpected = e;
    g_errorActual = a;
}
WEAK int32 StubPoolPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
WEAK int32 StubPoolPedRef(void*) { return 111; }
WEAK int32 StubPoolVehicleRef(void*)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
WEAK int32 StubPoolVehicleRef(void*) { return 222; }
WEAK int32 StubPoolObjRef(void*) asm("_Z14GettPoolObjRefP7CObject");
WEAK int32 StubPoolObjRef(void*) { return 333; }
WEAK void* StubGetPed(int32) asm("_ZN6CPools6GetPedEi");
WEAK void* StubGetPed(int32 ref) {
    Rec rec{"getPed"}; rec.a = ref; g_recs.push_back(rec);
    return &g_entity;
}
WEAK void* StubGetVehicle(int32) asm("_ZN6CPools10GetVehicleEi");
WEAK void* StubGetVehicle(int32 ref) {
    Rec rec{"getVehicle"}; rec.a = ref; g_recs.push_back(rec);
    return &g_vehicle;
}
WEAK void* StubGetObject(int32) asm("_ZN6CPools9GetObjectEi");
WEAK void* StubGetObject(int32 ref) {
    Rec rec{"getObject"}; rec.a = ref; g_recs.push_back(rec);
    return &g_entity;
}
WEAK void StubComputeClearTarget(const void*, const CVector&,
                                 CVector&)
    asm("_ZN20CPedGeometryAnalyser18ComputeClearTargetERK4CPed"
        "RK7CVectorRS3_");
WEAK void StubComputeClearTarget(const void*, const CVector& in,
                                 CVector& out) {
    out = in;
    Rec rec{"clearTarget"}; rec.v = in; g_recs.push_back(rec);
}
#undef WEAK

namespace {
int32 SavedInt(std::size_t index) {
    int32 v;
    std::memcpy(&v, g_save.data() + index * 4, 4);
    return v;
}
void LoadInt(int32 v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    g_load.insert(g_load.end(), p, p + 4);
}

void TestCtorCloneDtor() {
    ResetWorld();
    SeekStd task(Entity(), 1234, 55, 3.0f, 4.0f, 5.0f, 0, 0);
    CHECK(g_registerCalls == 1);
    CHECK(task.m_iMaxSeekTime == 1234 && task.m_iPeriod == 55);
    CHECK(Near(task.m_fTargetRadius, 3.0f));
    CHECK(Near(task.m_fGoToPointDistance, 0.0f));
    CHECK(task.m_iMoveState == 6);
    CHECK(task.m_bPlayTiredAnim == 0 &&
          task.m_bFaceEntityWhenDone == 0);
    CHECK(task.GetTaskType() == 907);
    task.m_iMoveState = 9;
    task.m_bTrackingEntity = 1;
    task.m_bAchievedSeekEntity = 1;
    task.m_fGoToPointDistance = 7.5f;
    Clear();
    CTask* cloneBase = task.Clone();
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x60);
    SeekStd* clone = static_cast<SeekStd*>(cloneBase);
    CHECK(clone->m_pEntity == Entity());
    CHECK(clone->m_bPlayTiredAnim == 0);
    CHECK(clone->m_bFaceEntityWhenDone == 1); // forced quirk
    CHECK(clone->m_bAchievedSeekEntity == 0); // not copied
    CHECK(clone->m_bTrackingEntity == 1);
    CHECK(clone->m_iMoveState == 9);
    CHECK(Near(clone->m_fGoToPointDistance, 7.5f));
    CHECK(g_registerCalls == 1);
    // Flag byte high nibble keeps allocation garbage (0xA5).
    CHECK((Get<uint8>(clone, 0x5C) & 0xF0) == 0xA0);
    delete clone; // D0: cleanup + operator delete
    CHECK(g_cleanCalls == 1 && g_deleteCalls == 1);

    ResetWorld();
    SeekRad rad(Entity());
    rad.m_entitySeekPosCalculator.m_fRadius = 2.5f;
    rad.m_entitySeekPosCalculator.m_fAngle = 1.25f;
    Clear();
    SeekRad* radClone =
        static_cast<SeekRad*>(rad.Clone());
    CHECK(g_allocSizes[0] == 0x68);
    CHECK(Near(radClone->m_entitySeekPosCalculator.m_fRadius,
               2.5f));
    CHECK(Near(radClone->m_entitySeekPosCalculator.m_fAngle,
               1.25f));
    CHECK((Get<uint8>(radClone, 0x64) & 0xF0) == 0xA0);
    delete radClone;
}

void TestMakeAbortable() {
    ResetWorld();
    SeekStd task(Entity());
    AttachSub(task);
    timerMsStub = 5000;
    CHECK(task.MakeAbortable(Ped(), 0, nullptr));
    CHECK(task.m_iMaxSeekTime == -1);
    CHECK(task.m_seekTimer.m_iStartTime == 5000);
    CHECK(task.m_seekTimer.m_iDuration == -1);
    CHECK(task.m_seekTimer.m_bIsActive == 1);
    CHECK(task.m_scanTimer.m_iStartTime == 5000);
    CHECK(task.m_scanTimer.m_iDuration == 0);
    g_subAbort = false;
    task.m_scanTimer.m_iStartTime = 1;
    CHECK(!task.MakeAbortable(Ped(), 3, nullptr));
    CHECK(task.m_scanTimer.m_iStartTime == 1); // untouched
    CHECK(task.m_iMaxSeekTime == -1);          // priority != 0
}

void TestSerializeCreateTask() {
    ResetWorld();
    SeekStd task(Entity());
    task.Serialize();
    CHECK(g_save.size() == 16);
    CHECK(SavedInt(0) == 1);   // seek type Standard
    CHECK(SavedInt(1) == 907);
    CHECK(SavedInt(2) == 3);   // ped
    CHECK(SavedInt(3) == 111); // pool ref

    ResetWorld();
    SeekRad rad(Entity());
    SetType(&g_entity, 2);
    rad.Serialize();
    CHECK(SavedInt(0) == 2); // seek type RadiusAngleOffset
    CHECK(SavedInt(2) == 2 && SavedInt(3) == 222);

    ResetWorld();
    SeekStd noEntity(nullptr);
    noEntity.Serialize();
    CHECK(g_save.size() == 12 && SavedInt(2) == 0);

    ResetWorld();
    SeekStd odd(Entity());
    SetType(&g_entity, 5); // no pool ref saved (quirk)
    odd.Serialize();
    CHECK(g_save.size() == 12 && SavedInt(2) == 5);

    // CreateTask: entity type + ref, defaults rebuilt.
    ResetWorld();
    LoadInt(3);
    LoadInt(42);
    SeekStd* created =
        static_cast<SeekStd*>(SeekStd::CreateTask());
    CHECK(Count("getPed") == 1 && Last("getPed")->a == 42);
    CHECK(created->m_pEntity == Entity());
    CHECK(created->m_iMaxSeekTime == 50000);
    CHECK(created->m_iPeriod == 1000);
    CHECK(Near(created->m_fTargetRadius, 1.0f));
    CHECK(Near(created->m_fSlowDownDistance, 2.0f));
    CHECK(Near(created->m_fFollowNodeThresholdHeightChange,
               2.0f));
    CHECK(created->m_bPlayTiredAnim == 1 &&
          created->m_bFaceEntityWhenDone == 1);
    delete created;

    ResetWorld();
    LoadInt(2);
    LoadInt(-1); // ref -1: null entity, no pool lookup
    SeekRad* createdRad =
        static_cast<SeekRad*>(SeekRad::CreateTask());
    CHECK(createdRad->m_pEntity == nullptr);
    CHECK(Count("getVehicle") == 0);
    CHECK(Near(createdRad->m_entitySeekPosCalculator.m_fRadius,
               0.0f));
    delete createdRad;
}

void TestCreateFirstNext() {
    ResetWorld();
    timerMsStub = 7000;
    SeekStd task(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task);
    // Far away: follow node route (906).
    CTask* sub = task.CreateFirstSubTask(Ped());
    CHECK(Count("follow") == 1);
    CHECK(Last("follow")->a == 6);
    CHECK(Near(Last("follow")->v.x, 10.0f));
    CHECK(Last("follow")->b == -1 && Last("follow")->c == 1);
    CHECK(task.m_scanTimer.m_iStartTime == 7000);
    CHECK(task.m_scanTimer.m_iDuration == 1000);
    CHECK(task.m_seekTimer.m_iDuration == 50000);
    FreeTask(sub);

    // Inside target radius: achieved + sequence (244) with
    // turn-to-face (face flag on) then stand still 100.
    SetPos(&g_entity, 0.5f, 0, 0);
    Clear();
    sub = task.CreateFirstSubTask(Ped());
    CHECK(task.m_bAchievedSeekEntity == 1);
    CHECK(Count("setMoveState") == 1 &&
          Last("setMoveState")->a == 1);
    CHECK(Count("sequence") == 1 && Count("turn") == 1);
    CHECK(Count("stand") == 1 && Last("stand")->a == 100);
    CHECK(Count("sequenceAdd") == 2);
    FreeTask(sub);

    // No entity: tired. In vehicle: leave car.
    ResetWorld();
    SeekStd noEntity(nullptr);
    sub = noEntity.CreateFirstSubTask(Ped());
    CHECK(Count("tired") == 1 && Last("tired")->a == 1000);
    FreeTask(sub);
    SeekStd task2(Entity());
    Put<uint8>(&g_ped, 0x585, 1);
    Put<void*>(&g_ped, 0x708, &g_vehicle);
    Clear();
    sub = task2.CreateFirstSubTask(Ped());
    CHECK(Count("leaveCar") == 1);
    CHECK(Last("leaveCar")->p == &g_vehicle);
    CHECK(Last("leaveCar")->c == 2); // true, false
    FreeTask(sub);

    // CreateNext dispatch.
    ResetWorld();
    SeekStd task3(Entity());
    AttachSub(task3);
    g_subType = 203;
    Put<void*>(&g_ped, 0x150, &g_vehicle);
    sub = task3.CreateNextSubTask(Ped());
    CHECK(Count("stand") == 1 && Last("stand")->a == 2000);
    FreeTask(sub);
    g_subType = 219;
    Clear();
    CHECK(task3.CreateNextSubTask(Ped()) == nullptr);
    CHECK(Count("stand") == 1 && Last("stand")->a == -1);
    CHECK(Count("standProcess") == 1);
    CHECK(Count("standDtor") == 1);
    g_subType = 704;
    Put<uint8>(&g_ped, 0x585, 0);
    Put<void*>(&g_ped, 0x708, &g_vehicle);
    Clear();
    sub = task3.CreateNextSubTask(Ped());
    CHECK(Count("carDrive") == 1);
    CHECK(Get<int32>(sub, 0x74) == 2000);
    CHECK(Get<void*>(sub, 0x78) == nullptr);
    CHECK(Get<int16>(sub, 0x80) == 0);
    FreeTask(sub);
    Put<uint8>(&g_ped, 0x585, 1);
    CHECK(task3.CreateNextSubTask(Ped()) == nullptr);

    // 906 finished far: goTo distance decides 903 vs 906.
    ResetWorld();
    SeekStd task4(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task4);
    task4.m_fGoToPointDistance = 20.0f;
    task4.m_bTrackingEntity = 1;
    g_subType = 906;
    sub = task4.CreateNextSubTask(Ped()); // dist 10 <= 20
    CHECK(Count("goTo") == 1);
    CHECK((Get<uint8>(sub, 0x30) & 0x8) != 0); // tracking copy
    FreeTask(sub);
    task4.m_fGoToPointDistance = 5.0f;
    Clear();
    sub = task4.CreateNextSubTask(Ped()); // dist 10 > 5
    CHECK(Count("follow") == 1);
    FreeTask(sub);
    // Inside radius, face off: 1302 -> nullptr, achieved set.
    SetPos(&g_entity, 0.5f, 0, 0);
    task4.m_bFaceEntityWhenDone = 0;
    CHECK(task4.CreateNextSubTask(Ped()) == nullptr);
    CHECK(task4.m_bAchievedSeekEntity == 1);
    // Face on: 920 turn to face.
    task4.m_bFaceEntityWhenDone = 1;
    Clear();
    sub = task4.CreateNextSubTask(Ped());
    CHECK(Count("turn") == 1);
    CHECK(Near(Last("turn")->f1, 0.5f));
    CHECK(Near(Last("turn")->f2, 0.2f));
    FreeTask(sub);
    // No entity: nullptr without touching subtask type.
    SeekStd task5(nullptr);
    AttachSub(task5);
    CHECK(task5.CreateNextSubTask(Ped()) == nullptr);
}

void TestRadiusSeekPos() {
    ResetWorld();
    SeekRad rad(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(rad);
    rad.m_entitySeekPosCalculator.m_fRadius = 3.0f;
    rad.m_entitySeekPosCalculator.m_fAngle = 0.0f;
    // Real calculator: seek pos = entity + (0, radius, 0)
    // when the stubbed heading angle is 0.
    CTask* sub = rad.CreateFirstSubTask(Ped());
    CHECK(Count("clearTarget") >= 1);
    CHECK(Count("follow") == 1);
    CHECK(Near(Last("follow")->v.x, 10.0f));
    CHECK(Near(Last("follow")->v.y, 3.0f));
    FreeTask(sub);
}

void TestControlTimers() {
    ResetWorld();
    timerMsStub = 100000;
    SeekStd task(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task);
    g_subType = 906;
    task.m_fGoToPointDistance = 20.0f;
    // Scan due, dist 10 < goTo-1=19: swap to go-to subtask.
    task.m_scanTimer = {99000, 1000, 1, 0, {0, 0}};
    task.m_seekTimer = {100000, 50000, 1, 0, {0, 0}};
    CTask* result = task.ControlSubTask(Ped());
    CHECK(Count("goTo") == 1);
    CHECK(result != reinterpret_cast<CTask*>(&g_sub));
    CHECK(task.m_scanTimer.m_iStartTime == 100000);
    FreeTask(result);

    // Scan due but far: SetTarget on the follow subtask.
    ResetWorld();
    SeekStd task2(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task2);
    g_subType = 906;
    task2.m_scanTimer = {99000, 1000, 1, 0, {0, 0}};
    task2.m_seekTimer = {100000, 50000, 1, 0, {0, 0}};
    result = task2.ControlSubTask(Ped());
    CHECK(result == reinterpret_cast<CTask*>(&g_sub));
    CHECK(Count("followSetTarget") == 1);
    CHECK(Near(Last("followSetTarget")->v.x, 10.0f));

    // Scan not due: keep subtask, no retarget.
    Clear();
    task2.m_scanTimer = {100000, 1000, 1, 0, {0, 0}};
    result = task2.ControlSubTask(Ped());
    CHECK(result == reinterpret_cast<CTask*>(&g_sub));
    CHECK(Count("followSetTarget") == 0);

    // Seek timer out: tired when playTiredAnim, else nullptr.
    ResetWorld();
    SeekStd task3(Entity());
    AttachSub(task3);
    g_subType = 903;
    task3.m_seekTimer = {0, 1000, 1, 0, {0, 0}};
    result = task3.ControlSubTask(Ped());
    CHECK(Count("tired") == 1);
    FreeTask(result);
    task3.m_bPlayTiredAnim = 0;
    Clear();
    CHECK(task3.ControlSubTask(Ped()) == nullptr);
    CHECK(Count("tired") == 0);

    // 903 scan due, moved beyond goTo+1: swap to follow.
    ResetWorld();
    SeekStd task4(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task4);
    g_subType = 903;
    task4.m_fGoToPointDistance = 5.0f;
    task4.m_scanTimer = {99000, 1000, 1, 0, {0, 0}};
    task4.m_seekTimer = {100000, 50000, 1, 0, {0, 0}};
    result = task4.ControlSubTask(Ped()); // dist 10 > 6
    CHECK(Count("follow") == 1);
    FreeTask(result);

    // 903 scan due, still near: retarget fields in place.
    ResetWorld();
    SeekStd task5(Entity(), 50000, 1000, 1.0f, 2.0f, 2.0f);
    AttachSub(task5);
    g_subType = 903;
    Put<float>(&g_sub, 0x1C, 1.0f);
    Put<uint8>(&g_sub, 0x30, 0);
    task5.m_scanTimer = {99000, 1000, 1, 0, {0, 0}};
    task5.m_seekTimer = {100000, 50000, 1, 0, {0, 0}};
    result = task5.ControlSubTask(Ped());
    CHECK(result == reinterpret_cast<CTask*>(&g_sub));
    CHECK(Near(Get<float>(&g_sub, 0x1C), 10.0f));
    CHECK(Near(Get<float>(&g_sub, 0x28), 1.0f));
    CHECK(Near(Get<float>(&g_sub, 0x2C), 2.0f));
    CHECK((Get<uint8>(&g_sub, 0x30) & 0x4) != 0);
    // Unchanged second scan: flag bit4 set blocks retarget.
    Put<uint8>(&g_sub, 0x30, 0x10);
    Put<float>(&g_sub, 0x1C, 1.0f);
    task5.m_scanTimer = {99000, 1000, 1, 0, {0, 0}};
    task5.ControlSubTask(Ped());
    CHECK(Near(Get<float>(&g_sub, 0x1C), 1.0f));

    // No entity with 906 subtask: abort -> nullptr.
    ResetWorld();
    SeekStd task6(nullptr);
    AttachSub(task6);
    g_subType = 906;
    CHECK(task6.ControlSubTask(Ped()) == nullptr);
    g_subAbort = false;
    CHECK(task6.ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(&g_sub));
    // Other subtask types: kept as-is.
    g_subType = 203;
    CHECK(task6.ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(&g_sub));
}

void TestControlAttachAndSay() {
    ResetWorld();
    SeekStd task(Entity());
    AttachSub(task);
    g_subType = 906;
    g_sameGroup = true;
    SetPos(&g_vehicle, 4, 0, 0);
    SetType(&g_vehicle, 2);
    Put<int32>(&g_vehicle, 0x734, 5);
    Put<void*>(&g_entity, 0x6D8, &g_vehicle);
    Put<void*>(&g_ped, 0x6F8, &g_vehicle);
    Put<int8>(&g_ped, 0x8DC, 1);
    Put<int32>(&g_ped, 0x730 + 0x20, 38); // weapon type record
    g_radian = 1.9f;
    CTask* result = task.ControlSubTask(Ped());
    CHECK(Count("attach") == 1);
    CHECK(Last("attach")->p == &g_vehicle);
    // point = ped + normal*0.25 = (0.25,0,0); rel to vehicle
    // (-3.75,0,0); identity FromMultiply3X3 stub.
    CHECK(Near(Last("attach")->v.x, -3.75f));
    CHECK(Last("attach")->a == 1); // (uint16)(int)1.9f
    CHECK(Near(Last("attach")->f1, 0.2f));
    CHECK(Last("attach")->b == 38);
    CHECK(Count("stand") == 1 && Last("stand")->a == 2000);
    CHECK(Count("matrixDtor") == 1);
    FreeTask(result);

    // Shared vehicle but +0x734 != 5: detach when attached.
    ResetWorld();
    SeekStd task2(Entity());
    AttachSub(task2);
    g_subType = 203;
    g_sameGroup = true;
    SetType(&g_vehicle, 2);
    Put<int32>(&g_vehicle, 0x734, 4);
    Put<void*>(&g_entity, 0x6D8, &g_vehicle);
    Put<void*>(&g_ped, 0x6D8, &g_vehicle);
    Put<void*>(&g_ped, 0x150, &g_vehicle);
    task2.ControlSubTask(Ped());
    CHECK(Count("attach") == 0);
    CHECK(Count("dettach") == 1);

    // Say gate: seeking player, in group, move state 5..7,
    // frame counter aligned.
    ResetWorld();
    SeekStd task3(Entity());
    AttachSub(task3);
    g_subType = 203;
    g_isPlayer = true;
    g_isMember = true;
    Put<void*>(&g_player, 0x540, &g_playerData);
    Put<int32>(&g_playerData, 0x4C, 2);
    Put<int32>(&g_ped, 0x550, 6);
    Put<uint16>(&g_ped, 0x30, 0);
    frameCounterStub = 0x4000;
    task3.ControlSubTask(Ped());
    CHECK(Count("say") == 1);
    CHECK(Last("say")->a == 91);
    CHECK(Count("isMember") == 1);
    CHECK(Last("isMember")->self ==
          pedGroupsStub + 2 * 0x4A0 + 0x10);
    frameCounterStub = 1; // misaligned: silent
    Clear();
    task3.ControlSubTask(Ped());
    CHECK(Count("say") == 0);
    frameCounterStub = 0;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestMakeAbortable();
    TestSerializeCreateTask();
    TestCreateFirstNext();
    TestRadiusSeekPos();
    TestControlTimers();
    TestControlAttachAndSay();
    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
