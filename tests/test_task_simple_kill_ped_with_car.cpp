// Host tests for CTaskSimpleKillPedWithCar
// (source/game/Task/TaskSimpleKillPedWithCar.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here (including the
// not-yet-reversed CTask/CTaskSimple base, which has weak
// inert stubs in tests/collision_stubs.cpp). No
// libc/libm/std::/global new/delete stubs; the base class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleKillPedWithCar.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_vehicle, g_matrix, g_modelInfo, g_colModel,
    g_intelligence, g_bonnet, g_pad, g_globalGroup;
void* g_modelPtrs[20000];

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_playerVehicle = nullptr;
int g_getPadCalls = 0, g_shakeCalls = 0;
int32 g_shakeDuration = -1, g_shakeFreq = -1;
uint32 g_shakeDelay = 99;
void* g_shakePad = nullptr;
int g_removeBonnetCalls = 0;
void* g_bonnetResult = nullptr;
int g_turnForceCalls = 0;
void* g_turnForceSelf = nullptr;
CVector g_turnForce, g_turnPoint;
int g_moveForceCalls = 0;
void* g_moveForceSelf = nullptr;
CVector g_moveForce;
int32 g_hitSide = 2;
int g_hitSideCalls = 0;
bool g_knockDown = false;
int g_audioCalls = 0;
void* g_audioSelf = nullptr;
int32 g_audioEvent = -1;
float g_audioValue = -1;
int g_hitRunCtor = 0, g_hitRunDtor = 0;
void* g_hitRunArgs[2] = {};
struct GroupAdd {
    void* group;
    bool persistent;
    uint8 eventBytes[0x50];
};
std::vector<GroupAdd> g_groupAdds;
int g_calcCtor = 0, g_calcDtor = 0, g_computeCalls = 0;
void* g_calcEntity = nullptr;
float g_calcDamage = -1;
int32 g_calcWeapon = -1, g_calcPiece = -1;
bool g_calcFlag = true;
void* g_computePed = nullptr;
void* g_computeResponse = nullptr;
bool g_computeFlag = false;
int g_eventCtor = 0, g_eventDtor = 0;
void* g_eventEntity = nullptr;
uint32 g_eventTime = 0;
int32 g_eventWeapon = -1, g_eventPiece = -1;
uint8 g_eventHitDir = 99;
bool g_eventJumped = true, g_eventWitnessed = false;
bool g_affectsPed = true;
int32 g_vehicleRef = 77;
int g_getVehicleCalls = 0;
int32 g_getVehicleArg = -999;
int g_fenceCalls = 0;
int g_errorCalls = 0;
int32 g_errorArgs[2] = {};
std::vector<uint8> g_saved;
std::vector<uint8> g_loadStream;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_playerVehicle = nullptr;
    g_getPadCalls = g_shakeCalls = 0;
    g_shakeDuration = g_shakeFreq = -1;
    g_shakeDelay = 99;
    g_shakePad = nullptr;
    g_removeBonnetCalls = 0;
    g_bonnetResult = g_bonnet.b;
    g_turnForceCalls = g_moveForceCalls = 0;
    g_turnForceSelf = g_moveForceSelf = nullptr;
    g_hitSide = 2;
    g_hitSideCalls = 0;
    g_knockDown = false;
    g_audioCalls = 0;
    g_audioSelf = nullptr;
    g_audioEvent = -1;
    g_audioValue = -1;
    g_hitRunCtor = g_hitRunDtor = 0;
    g_hitRunArgs[0] = g_hitRunArgs[1] = nullptr;
    g_groupAdds.clear();
    g_calcCtor = g_calcDtor = g_computeCalls = 0;
    g_calcEntity = nullptr;
    g_calcDamage = -1;
    g_calcWeapon = g_calcPiece = -1;
    g_calcFlag = true;
    g_computePed = g_computeResponse = nullptr;
    g_computeFlag = false;
    g_eventCtor = g_eventDtor = 0;
    g_eventEntity = nullptr;
    g_eventTime = 0;
    g_eventWeapon = g_eventPiece = -1;
    g_eventHitDir = 99;
    g_eventJumped = true;
    g_eventWitnessed = false;
    g_affectsPed = true;
    g_vehicleRef = 77;
    g_getVehicleCalls = 0;
    g_getVehicleArg = -999;
    g_fenceCalls = 0;
    g_errorCalls = 0;
    g_saved.clear();
    g_loadStream.clear();
    g_loadPos = 0;
    for (Raw* r : {&g_ped, &g_vehicle, &g_matrix, &g_modelInfo,
                   &g_colModel, &g_intelligence, &g_bonnet})
        std::memset(r->b, 0, sizeof(r->b));
    // Vehicle: identity matrix at origin, model 7, type 0.
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x00, CVector(1, 0, 0)); // right
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 1, 0)); // forward
    Put<CVector>(g_matrix.b, 0x20, CVector(0, 0, 1)); // up
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0)); // pos
    Put<int16>(g_vehicle.b, 0x32, 7);
    Put<float>(g_vehicle.b, 0xB0, 700.0f); // mass
    g_modelPtrs[7] = g_modelInfo.b;
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<CVector>(g_colModel.b, 0x00, CVector(-1, -2, -1)); // min
    Put<CVector>(g_colModel.b, 0x0C, CVector(1, 2, 1));    // max
    // Ped: no matrix (pos at +0x08), intelligence set.
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
using Task = CTaskSimpleKillPedWithCar;
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadStream.insert(g_loadStream.end(), p, p + sizeof(T));
}
template <typename T>
T SavedAt(std::size_t off) {
    T value;
    std::memcpy(&value, g_saved.data() + off, sizeof(T));
    return value;
}
void SetPedPos(float x, float y, float z) {
    Put<CVector>(g_ped.b, 0x08, CVector(x, y, z));
}
void SetVehicleVel(float x, float y, float z) {
    Put<CVector>(g_vehicle.b, 0x68, CVector(x, y, z));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFence asm("UseDataFence") = 0;
void* modelInfoPtrsData[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// Weak: CTimer is already reversed, its strong definition
// wins in the full suite; this copy serves standalone runs.
__attribute__((weak)) uint32 timeData
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void* StubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
__attribute__((weak)) void* StubFindPlayerVehicle(int32, bool) {
    return g_playerVehicle;
}
__attribute__((weak)) void* StubGetPad(int32)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* StubGetPad(int32) {
    ++g_getPadCalls;
    return g_pad.b;
}
__attribute__((weak)) void StubStartShake(void* pad, int16 duration,
                                          uint8 freq, uint32 delay)
    asm("_ZN4CPad10StartShakeEshj");
__attribute__((weak)) void StubStartShake(void* pad, int16 duration,
                                          uint8 freq,
                                          uint32 delay) {
    ++g_shakeCalls;
    g_shakePad = pad;
    g_shakeDuration = duration;
    g_shakeFreq = freq;
    g_shakeDelay = delay;
}
__attribute__((weak)) void* StubRemoveBonnet(void*)
    asm("_ZN11CAutomobile26RemoveBonnetInPedCollisionEv");
__attribute__((weak)) void* StubRemoveBonnet(void*) {
    ++g_removeBonnetCalls;
    return g_bonnetResult;
}
__attribute__((weak)) void StubTurnForce(void* self, CVector force,
                                         CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
__attribute__((weak)) void StubTurnForce(void* self, CVector force,
                                         CVector point) {
    ++g_turnForceCalls;
    g_turnForceSelf = self;
    g_turnForce = force;
    g_turnPoint = point;
}
__attribute__((weak)) void StubMoveForce(void* self, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void StubMoveForce(void* self,
                                         CVector force) {
    ++g_moveForceCalls;
    g_moveForceSelf = self;
    g_moveForce = force;
}
__attribute__((weak)) int32 StubHitSide(const void*, const void*)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
__attribute__((weak)) int32 StubHitSide(const void*, const void*) {
    ++g_hitSideCalls;
    return g_hitSide;
}
__attribute__((weak)) bool StubKnockDown()
    asm("_ZN13CLocalisation13KnockDownPedsEv");
__attribute__((weak)) bool StubKnockDown() { return g_knockDown; }
__attribute__((weak)) void StubAudio(void* self, int32 event,
                                     float value)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
__attribute__((weak)) void StubAudio(void* self, int32 event,
                                     float value) {
    ++g_audioCalls;
    g_audioSelf = self;
    g_audioEvent = event;
    g_audioValue = value;
}
__attribute__((weak)) void StubNormalise(CVector* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(CVector* self) {
    // Real semantics incl. zero-length quirk (Vector.cpp).
    const float magSq =
        self->y * self->y + self->x * self->x + self->z * self->z;
    if (magSq <= 0.0f) {
        self->x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    self->x *= inv;
    self->y *= inv;
    self->z *= inv;
}
__attribute__((weak)) void StubHitRunCtor(void*, void* ped,
                                          void* vehicle)
    asm("_ZN22CEventVehicleHitAndRunC1EP4CPedP8CVehicle");
__attribute__((weak)) void StubHitRunCtor(void*, void* ped,
                                          void* vehicle) {
    ++g_hitRunCtor;
    g_hitRunArgs[0] = ped;
    g_hitRunArgs[1] = vehicle;
}
__attribute__((weak)) void StubHitRunDtor(void*)
    asm("_ZN22CEventVehicleHitAndRunD1Ev");
__attribute__((weak)) void StubHitRunDtor(void*) { ++g_hitRunDtor; }
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubGroupAdd(void* group, void* event,
                                        bool persistent) {
    GroupAdd add;
    add.group = group;
    add.persistent = persistent;
    std::memcpy(add.eventBytes, event, sizeof(add.eventBytes));
    g_groupAdds.push_back(add);
}
__attribute__((weak)) void StubEventCtor(void* self, void* entity,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventCtor(void* self, void* entity,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped,
                                         bool witnessed) {
    ++g_eventCtor;
    g_eventEntity = entity;
    g_eventTime = time;
    g_eventWeapon = weapon;
    g_eventPiece = piece;
    g_eventHitDir = hitDir;
    g_eventJumped = jumped;
    g_eventWitnessed = witnessed;
    std::memset(self, 0xAB, 0x50); // poison: patches visible
}
__attribute__((weak)) void StubEventDtor(void*)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDtor(void*) { ++g_eventDtor; }
__attribute__((weak)) bool StubAffectsPed(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
__attribute__((weak)) bool StubAffectsPed(const void*, void*) {
    return g_affectsPed;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadStream.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*) asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*) asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGlobalGroup() { return g_globalGroup.b; }
void StubCalcCtor(void*, const void* entity, float damage,
                  int32 weapon, int32 piece, bool flag)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
void StubCalcCtor(void*, const void* entity, float damage,
                  int32 weapon, int32 piece, bool flag) {
    ++g_calcCtor;
    g_calcEntity = const_cast<void*>(entity);
    g_calcDamage = damage;
    g_calcWeapon = weapon;
    g_calcPiece = piece;
    g_calcFlag = flag;
}
void StubCalcDtor(void*) asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void StubCalcDtor(void*) { ++g_calcDtor; }
void StubCompute(void*, void* ped, void* response, bool flag)
    asm("_ZN28CPedDamageResponseCalculator"
        "21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void StubCompute(void*, void* ped, void* response, bool flag) {
    ++g_computeCalls;
    g_computePed = ped;
    g_computeResponse = response;
    g_computeFlag = flag;
}
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_vehicleRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorArgs[0] = expected;
    g_errorArgs[1] = actual;
}
} // extern "C"

namespace {
struct WrongTask : Task {
    WrongTask() : Task(nullptr, 1.0f) {}
    int32 GetTaskType() const override { return 999; }
};
// The cpp reads the model table through its asm symbol; point
// the test's own array at the same storage.
void SyncModelPtrs() {
    std::memcpy(modelInfoPtrsData, g_modelPtrs,
                sizeof(g_modelPtrs));
}
} // namespace

int main() {
    assert(Task::ms_fDamage == 1000.0f);

    // Ctor / dtor / Clone / GetTaskType / MakeAbortable.
    ResetFakes();
    Task* task = new Task(Vehicle(), 7.5f);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
    assert(task->m_pVehicle == Vehicle());
    assert(task->m_fImpulseMagnitude == 7.5f);
    assert(Get<uint8>(task, 0x1C) == 0xAB); // tail untouched
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pVehicle));
    assert(task->GetTaskType() == 506);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pVehicle == Vehicle());
    assert(clone->m_fImpulseMagnitude == 7.5f);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;
    assert(g_cleanupCalls == 2);

    ResetFakes();
    Task* noVehicle = new Task(nullptr, 1.0f);
    assert(g_registerCalls == 0);
    delete noVehicle;
    assert(g_cleanupCalls == 0);

    // SetPlayerPadJolt.
    ResetFakes();
    Task jolt(Vehicle(), 1.0f);
    SetVehicleVel(3, 4, 0); // speed 5
    g_playerVehicle = nullptr; // not the player's vehicle
    jolt.SetPlayerPadJolt();
    assert(g_shakeCalls == 0 && g_getPadCalls == 0);
    g_playerVehicle = g_vehicle.b;
    Put<float>(g_vehicle.b, 0xB0, 1000.0f);
    jolt.SetPlayerPadJolt(); // 5*100*2000/1000+80 = 1080 -> 250
    assert(g_shakeCalls == 1 && g_shakePad == g_pad.b);
    assert(g_shakeFreq == 250 && g_shakeDuration == 160);
    assert(g_shakeDelay == 0);
    Put<float>(g_vehicle.b, 0xB0, 10000.0f);
    jolt.SetPlayerPadJolt(); // 100+80 = 180, 40000/180 = 222
    assert(g_shakeFreq == 180 && g_shakeDuration == 222);
    SetVehicleVel(0, 0, 0);
    jolt.SetPlayerPadJolt(); // freq 80, duration 500
    assert(g_shakeFreq == 80 && g_shakeDuration == 500);
    Put<float>(g_vehicle.b, 0xB0, -1000.0f);
    SetVehicleVel(3, 4, 0);
    jolt.SetPlayerPadJolt(); // -1000+80 = -920: unsigned div -> 0
    assert(g_shakeFreq == static_cast<uint8>(-920));
    assert(g_shakeDuration == 0);

    // DamageCarBonnet.
    ResetFakes();
    Task bonnetTask(Vehicle(), 1.0f);
    Put<int32>(g_vehicle.b, 0x738, 1); // not an automobile
    bonnetTask.DamageCarBonnet(Ped());
    assert(g_removeBonnetCalls == 0);
    Put<int32>(g_vehicle.b, 0x738, 0);
    g_bonnetResult = nullptr;
    bonnetTask.DamageCarBonnet(Ped());
    assert(g_removeBonnetCalls == 1 && g_turnForceCalls == 0);
    g_bonnetResult = g_bonnet.b;
    Put<CVector>(g_ped.b, 0x68, CVector(1, 2, 3)); // ped vel
    std::srand(1); // first rand() > 2^30 on glibc: +0.1 sign
    assert(std::rand() > (1 << 30));
    std::srand(1);
    bonnetTask.DamageCarBonnet(Ped());
    assert(VecNear(Get<CVector>(g_bonnet.b, 0x68), 1.1f, 2.0f,
                   3.5f));
    assert(g_turnForceCalls == 1 && g_turnForceSelf == g_bonnet.b);
    assert(VecNear(g_turnForce, 0, 0, 10)); // up*10
    assert(VecNear(g_turnPoint, 0, 1, 0));  // forward
    // Find a seed whose first rand() is below half range.
    unsigned seed = 2;
    for (;; ++seed) {
        std::srand(seed);
        if (std::rand() < (1 << 30))
            break;
    }
    std::srand(seed);
    bonnetTask.DamageCarBonnet(Ped());
    assert(VecNear(Get<CVector>(g_bonnet.b, 0x68), 0.9f, 2.0f,
                   3.5f));

    // ProcessPed: run over sideways (lateral branch).
    ResetFakes();
    SyncModelPtrs();
    Task proc(Vehicle(), 999.0f); // impulse never read
    SetPedPos(2, 0, 0);
    SetVehicleVel(1, 2, 3);
    Put<CVector>(g_ped.b, 0x68, CVector(9, 9, 9));
    Put<uint64>(g_ped.b, 0x584,
                (uint64(1) << 4) | (uint64(1) << 8) |
                    (uint64(1) << 48));
    g_hitSide = 1;
    g_knockDown = true;
    assert(proc.ProcessPed(Ped()));
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 0.9f, 1.8f, 0));
    assert(g_audioCalls == 1 && g_audioEvent == 119);
    assert(g_audioSelf == g_vehicle.b + 0x198);
    assert(g_audioValue == 0.0f);
    assert(g_hitRunCtor == 1 && g_hitRunArgs[0] == g_ped.b &&
           g_hitRunArgs[1] == g_vehicle.b);
    assert(g_groupAdds.size() == 2);
    assert(g_groupAdds[0].group == g_globalGroup.b);
    assert(!g_groupAdds[0].persistent);
    assert(g_groupAdds[1].group == g_intelligence.b + 0xC8);
    assert(g_calcCtor == 1 && g_calcEntity == g_vehicle.b);
    assert(g_calcDamage == 1000.0f && g_calcWeapon == 50);
    assert(g_calcPiece == 9 && !g_calcFlag); // placeholder kept
    assert(g_eventWeapon == 50 && g_eventPiece == 9);
    assert(g_eventHitDir == 0); // hitSide 1 -> 0 in run-over
    assert(!g_eventJumped && g_eventWitnessed); // ped flag bit8
    assert(g_eventTime == 123456);
    // Hit zone patched to 4 in the event copy.
    assert(Get<int32>(g_groupAdds[1].eventBytes, 0x28) == 4);
    assert(g_computeCalls == 1 && g_computePed == g_ped.b);
    assert(g_computeFlag);
    assert(Get<uint8>(g_groupAdds[1].eventBytes, 0x4A) == 0xAB);
    // Flags: bits 4/48 cleared, bit8 kept, bit36 set (zone 4).
    assert(Get<uint64>(g_ped.b, 0x584) ==
           ((uint64(1) << 8) | (uint64(1) << 36)));
    // Move force: diff (2,0,0) normalised, mass 700 -> -50.
    assert(g_moveForceCalls == 1 &&
           g_moveForceSelf == g_vehicle.b);
    assert(VecNear(g_moveForce, -50, 0, 0));
    assert(g_eventDtor == 1 && g_calcDtor == 1 &&
           g_hitRunDtor == 1);
    assert(g_removeBonnetCalls == 0);

    // ProcessPed: rammed sideways (dotForward too large).
    ResetFakes();
    SyncModelPtrs();
    Task rammed(Vehicle(), 1.0f);
    SetPedPos(-2, 10, 0);
    SetVehicleVel(0, -1, 0); // forwardSpeed < 0: boundY = minY
    Put<CVector>(g_ped.b, 0x68, CVector(9, 9, 9));
    Put<uint64>(g_ped.b, 0x584, uint64(1) << 36);
    g_hitSide = 3;
    g_knockDown = true;
    assert(rammed.ProcessPed(Ped()));
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 9, 9, 9));
    assert(g_audioCalls == 0);
    assert(g_calcWeapon == 49 && g_eventWeapon == 49);
    assert(g_eventHitDir == 3); // unchanged outside run-over
    assert(Get<int32>(g_groupAdds[1].eventBytes, 0x28) == 6);
    assert(Get<uint64>(g_ped.b, 0x584) == 0); // bit36 cleared
    assert(!g_eventWitnessed);

    // ProcessPed: dotUp <= 0.1 run-over (zone 9), boundary.
    ResetFakes();
    SyncModelPtrs();
    Task under(Vehicle(), 1.0f);
    SetPedPos(0, 0, 0.1f); // dotUp == 0.1f exactly
    SetVehicleVel(2, 0, 0);
    g_hitSide = 3;
    g_affectsPed = false;
    assert(under.ProcessPed(Ped()));
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 1.8f, 0, 0));
    assert(g_eventWeapon == 50 && g_eventHitDir == 0);
    assert(Get<int32>(g_groupAdds[1].eventBytes, 0x28) == 9);
    assert(g_computeCalls == 0); // AffectsPed false
    assert(Get<uint8>(g_groupAdds[1].eventBytes, 0x4A) == 1);
    // Mass clamp: 2800/1400 > 1 -> -100 along diff (0,0,1).
    ResetFakes();
    SyncModelPtrs();
    Put<float>(g_vehicle.b, 0xB0, 2800.0f);
    Task heavy(Vehicle(), 1.0f);
    SetPedPos(0, 0, 0);
    SetVehicleVel(0, 1, 0);
    assert(heavy.ProcessPed(Ped()));
    // diff is zero: Normalise quirk sets x = 1.
    assert(VecNear(g_moveForce, -100, 0, 0));

    // ProcessPed: bonnet branch, forward.z in [-0.2, 0.1].
    ResetFakes();
    SyncModelPtrs();
    Task over(Vehicle(), 1.0f);
    SetPedPos(0, 0, 1);
    SetVehicleVel(0, 2, 0);
    assert(over.ProcessPed(Ped()));
    // a = 0, b = maxY = 2, speed 2, scale -1.
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 0, -1, 0));
    assert(g_removeBonnetCalls == 1);
    assert(g_eventWeapon == 49);
    assert(Get<int32>(g_groupAdds[1].eventBytes, 0x28) == 4);
    assert(Get<uint64>(g_ped.b, 0x584) == (uint64(1) << 36));

    // Bonnet branch, forward.z < -0.2.
    ResetFakes();
    SyncModelPtrs();
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 0.6f, -0.8f));
    Put<CVector>(g_matrix.b, 0x20, CVector(0, 0.8f, 0.6f));
    Task steep(Vehicle(), 1.0f);
    SetPedPos(0, 0, 1);
    SetVehicleVel(0, 1, 0); // forwardSpeed 0.6 > 0
    assert(steep.ProcessPed(Ped()));
    // a = minY*forward.z = 1.6, b = maxY-minY = 4, scale 0.15.
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 0, 0.15f, 0));

    // Bonnet branch, forward.z > 0.1, forwardSpeed <= 0.
    ResetFakes();
    SyncModelPtrs();
    Put<CVector>(g_matrix.b, 0x10, CVector(0, 0.6f, 0.8f));
    Put<CVector>(g_matrix.b, 0x20, CVector(0, -0.8f, 0.6f));
    Task noseUp(Vehicle(), 1.0f);
    SetPedPos(0, 0, 1);
    SetVehicleVel(0, -1, 0); // forwardSpeed -0.6
    assert(noseUp.ProcessPed(Ped()));
    // a = maxY*forward.z = 1.6, b = maxY-minY = 4, scale 0.15,
    // normalised vel (0,-1,0).
    assert(VecNear(Get<CVector>(g_ped.b, 0x68), 0, -0.15f, 0));

    // Lateral boundary: |lateral| == maxX*0.99 is not >.
    ResetFakes();
    SyncModelPtrs();
    Task edge(Vehicle(), 1.0f);
    SetPedPos(0.99f, 0, 0);
    SetVehicleVel(0, 1, 0);
    assert(edge.ProcessPed(Ped()));
    assert(g_eventWeapon == 50); // fell into dotUp run-over
    assert(Get<int32>(g_groupAdds[1].eventBytes, 0x28) == 9);

    // Serialize / CreateTask round trip shapes.
    ResetFakes();
    useDataFence = 0;
    Task ser(Vehicle(), 9.25f);
    ser.Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 506);
    assert(SavedAt<int32>(4) == 77);
    assert(SavedAt<float>(8) == 9.25f);
    assert(g_fenceCalls == 0);
    Task serNull(nullptr, 2.0f);
    g_saved.clear();
    serNull.Serialize();
    assert(SavedAt<int32>(4) == -1);
    useDataFence = 1;
    g_saved.clear();
    ser.Serialize();
    assert(g_fenceCalls == 3);
    useDataFence = 0;

    WrongTask wrong;
    g_saved.clear();
    wrong.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedAt<int32>(0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorArgs[0] == 506 && g_errorArgs[1] == 999);

    ResetFakes();
    PushLoad<int32>(55);
    PushLoad<float>(3.5f);
    Task* made = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1 && g_getVehicleArg == 55);
    assert(made->m_pVehicle == Vehicle());
    assert(made->m_fImpulseMagnitude == 3.5f);
    assert(g_registerCalls == 1);
    delete made;

    ResetFakes();
    PushLoad<int32>(-1);
    PushLoad<float>(1.5f);
    made = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(made->m_pVehicle == nullptr);
    assert(g_registerCalls == 0);
    delete made;

    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0x1234);
    PushLoad<int32>(-1);
    PushLoad<uint16>(0x5678);
    PushLoad<float>(6.5f);
    made = static_cast<Task*>(Task::CreateTask());
    assert(made->m_fImpulseMagnitude == 6.5f);
    assert(useDataFence == 1); // restored by LoadValue
    useDataFence = 0;
    delete made;

    std::printf("test_task_simple_kill_ped_with_car: OK\n");
    return 0;
}
