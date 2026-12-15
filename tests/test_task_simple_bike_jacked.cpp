// Host tests for CTaskSimpleBikeJacked
// (source/game/Task/TaskSimpleBikeJacked.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line definitions), the rest
// are strong and live only here (base CTaskSimple/CTask stubs
// must beat the weak inert ones in tests/collision_stubs.cpp).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs (rand is
// the real libc one, seeded to pin both speech branches); the
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "game/Task/TaskSimpleBikeJacked.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_vehicle, g_ped, g_dragging, g_anim, g_assoc, g_clump,
    g_dragClump, g_intel, g_rideData, g_pedVehicle;
void* g_vtable[64] = {};
int g_rideCalls = 0;
void* RideFn(void* vehicle) {
    ++g_rideCalls;
    assert(vehicle == g_vehicle.b);
    return g_rideData.b;
}

std::size_t g_allocSize = 0;
int g_allocCalls = 0, g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity[4] = {};
void** g_registerRef[4] = {};
bool g_registerNullsDragging = false;
void* g_cleanupEntity[4] = {};
int g_setFinishCalls = 0;
void* g_finishAnim = nullptr;
void* g_finishCallback = nullptr;
void* g_finishData = nullptr;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -99, g_blendAnimId = -99;
float g_blendDelta = 0.0f;
void* g_blendResult = nullptr;
int g_utilityCtorCalls = 0, g_utilityDtorCalls = 0;
void* g_utilitySelf = nullptr;
float g_utilityVec[3] = {};
int32 g_utilityArgs[3] = {};
void* g_utilityDtorSelf = nullptr;
int g_eventCtorCalls = 0, g_eventDtorCalls = 0;
void* g_eventSelf = nullptr;
void* g_eventVehicle = nullptr;
const void* g_eventVec1 = nullptr;
const void* g_eventVec2 = nullptr;
float g_eventFloats[2] = {};
int32 g_eventWeapon = -99, g_eventDownTime = -99;
int32 g_eventDirn = -99;
void* g_eventDragging = nullptr;
bool g_eventWasDriver = false, g_eventForce = false;
int g_eventAddCalls = 0;
void* g_eventGroup = nullptr;
void* g_eventAdded = nullptr;
bool g_eventAddFlag = false;
uint8 g_eventByte41AtAdd = 0;
std::vector<uint32> g_isPlayerQueue;
int g_isPlayerCalls = 0;
uint32 g_isDriverResult = 0;
int g_isDriverCalls = 0;
int g_radioCalls = 0;
int g_aboutCalls = 0;
void* g_aboutAudio = nullptr;
std::vector<void*> g_assocQueue;
std::vector<uint32> g_assocIds;
std::vector<void*> g_assocClumps;
std::vector<int16> g_vehTypeQueue;
int g_vehTypeCalls = 0;
void* g_vehTypeAudio = nullptr;
uint32 g_femaleResult = 0;
int g_femaleCalls = 0;
void* g_femaleAudio = nullptr;
struct SayRecord {
    void* ped;
    uint16 id;
    uint32 arg;
    float volume;
    uint8 a, b, c;
};
std::vector<SayRecord> g_says;
std::vector<int16> g_sayQueue;
int g_audioCalls = 0;
void* g_audioSelf = nullptr;
int32 g_audioEvent = -99;
float g_audioFloats[2] = {};
void* g_audioPhysical = nullptr;
int g_setPosCalls = 0;
int g_seq = 0;
int g_blendSeq = 0, g_eventCtorSeq = 0, g_eventAddSeq = 0,
    g_eventDtorSeq = 0;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_dragging, &g_anim,
                   &g_assoc, &g_clump, &g_dragClump, &g_intel,
                   &g_rideData, &g_pedVehicle})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[0x180 / 8] = reinterpret_cast<void*>(&RideFn);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<int32>(g_rideData.b, 0, 42); // assoc group
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<uint8>(g_ped.b, 0x585, 1); // in vehicle
    Put<void*>(g_dragging.b, 0x20, g_dragClump.b);
    g_rideCalls = 0;
    g_allocSize = 0;
    g_allocCalls = g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    std::memset(g_registerEntity, 0, sizeof(g_registerEntity));
    std::memset(g_registerRef, 0, sizeof(g_registerRef));
    g_registerNullsDragging = false;
    std::memset(g_cleanupEntity, 0, sizeof(g_cleanupEntity));
    g_setFinishCalls = 0;
    g_finishAnim = g_finishCallback = g_finishData = nullptr;
    g_blendCalls = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendAnimId = -99;
    g_blendDelta = 0.0f;
    g_blendResult = g_anim.b;
    g_utilityCtorCalls = g_utilityDtorCalls = 0;
    g_utilitySelf = g_utilityDtorSelf = nullptr;
    g_eventCtorCalls = g_eventDtorCalls = g_eventAddCalls = 0;
    g_eventSelf = g_eventVehicle = g_eventDragging = nullptr;
    g_eventVec1 = g_eventVec2 = nullptr;
    g_isPlayerQueue.clear();
    g_isPlayerCalls = 0;
    g_isDriverResult = 0;
    g_isDriverCalls = 0;
    g_radioCalls = g_aboutCalls = 0;
    g_aboutAudio = nullptr;
    g_assocQueue.clear();
    g_assocIds.clear();
    g_assocClumps.clear();
    g_vehTypeQueue.clear();
    g_vehTypeCalls = 0;
    g_vehTypeAudio = nullptr;
    g_femaleResult = 0;
    g_femaleCalls = 0;
    g_femaleAudio = nullptr;
    g_says.clear();
    g_sayQueue.clear();
    g_audioCalls = 0;
    g_audioSelf = nullptr;
    g_audioEvent = -99;
    g_audioPhysical = nullptr;
    g_setPosCalls = 0;
    g_seq = 0;
    g_blendSeq = g_eventCtorSeq = g_eventAddSeq = g_eventDtorSeq = 0;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Dragging() {
    return reinterpret_cast<CPed*>(g_dragging.b);
}
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
using Self = CTaskSimpleBikeJacked;

// Seed libc rand so the next rand() in ProcessPed lands on the
// wanted side of (rand() & 0x3FF) < 513.
void SeedRand(bool low) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        if (((std::rand() & 0x3FF) < 513) == low) {
            std::srand(seed);
            return;
        }
    }
}
} // namespace

extern "C" {
// Strong: base not reversed yet, weak inert stubs exist in
// tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    ++g_allocCalls;
    g_allocSize = size;
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
// Strong: not reversed yet.
void FakeDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void FakeDefaultAnimCB(void*, void*) {}
void FakeUtilityCtor(void* self, const float* vec, int32 a,
                     int32 b, int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void FakeUtilityCtor(void* self, const float* vec, int32 a,
                     int32 b, int32 door) {
    ++g_utilityCtorCalls;
    g_utilitySelf = self;
    g_utilityVec[0] = vec[0];
    g_utilityVec[1] = vec[1];
    g_utilityVec[2] = vec[2];
    g_utilityArgs[0] = a;
    g_utilityArgs[1] = b;
    g_utilityArgs[2] = door;
}
void FakeUtilityDtor(void* self)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void FakeUtilityDtor(void* self) {
    ++g_utilityDtorCalls;
    g_utilityDtorSelf = self;
}

// Weak: already reversed.
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref) {
    if (g_registerCalls < 4) {
        g_registerEntity[g_registerCalls] = entity;
        g_registerRef[g_registerCalls] = ref;
    }
    ++g_registerCalls;
    if (g_registerNullsDragging && entity == g_vehicle.b)
        ref[2] = nullptr; // m_pDraggingPed slot (0x38-0x28)
}
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void**) {
    if (g_cleanupCalls < 4)
        g_cleanupEntity[g_cleanupCalls] = entity;
    ++g_cleanupCalls;
}
__attribute__((weak)) void FakeSetFinishCallback(void* anim,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void FakeSetFinishCallback(void* anim,
                                                 void* callback,
                                                 void* data) {
    ++g_setFinishCalls;
    g_finishAnim = anim;
    g_finishCallback = callback;
    g_finishData = data;
}
__attribute__((weak)) void* FakeBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* FakeBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blendDelta) {
    ++g_blendCalls;
    g_blendSeq = ++g_seq;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnimId = animId;
    g_blendDelta = blendDelta;
    return g_blendResult;
}
__attribute__((weak)) void FakeEventCtor(
    void* self, void* vehicle, const void* vec1, const void* vec2,
    float impulse, float damage, int32 weapon, int8 dirn,
    int32 downTime, void* dragging, bool wasDriver, bool force)
    asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff"
        "11eWeaponTypeaiP4CPedbb");
__attribute__((weak)) void FakeEventCtor(
    void* self, void* vehicle, const void* vec1, const void* vec2,
    float impulse, float damage, int32 weapon, int8 dirn,
    int32 downTime, void* dragging, bool wasDriver, bool force) {
    ++g_eventCtorCalls;
    g_eventCtorSeq = ++g_seq;
    g_eventSelf = self;
    g_eventVehicle = vehicle;
    g_eventVec1 = vec1;
    g_eventVec2 = vec2;
    g_eventFloats[0] = impulse;
    g_eventFloats[1] = damage;
    g_eventWeapon = weapon;
    g_eventDirn = dirn;
    g_eventDownTime = downTime;
    g_eventDragging = dragging;
    g_eventWasDriver = wasDriver;
    g_eventForce = force;
    // Simulate a ctor that stores only the wasDriver bit, so
    // the caller's force-bit OR is observable at Add time.
    Put<uint8>(self, 0x41, wasDriver ? 1 : 0);
}
__attribute__((weak)) void FakeEventDtor(void* self)
    asm("_ZN18CEventKnockOffBikeD1Ev");
__attribute__((weak)) void FakeEventDtor(void* self) {
    ++g_eventDtorCalls;
    g_eventDtorSeq = ++g_seq;
    assert(self == g_eventSelf);
}
__attribute__((weak)) void FakeEventGroupAdd(void* group,
                                             void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void FakeEventGroupAdd(void* group,
                                             void* event,
                                             bool flag) {
    ++g_eventAddCalls;
    g_eventAddSeq = ++g_seq;
    g_eventGroup = group;
    g_eventAdded = event;
    g_eventAddFlag = flag;
    g_eventByte41AtAdd = Get<uint8>(event, 0x41);
}
__attribute__((weak)) uint32 FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint32 FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    if (g_isPlayerQueue.empty())
        return 0;
    uint32 r = g_isPlayerQueue.front();
    g_isPlayerQueue.erase(g_isPlayerQueue.begin());
    return r;
}
__attribute__((weak)) uint32 FakeIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) uint32 FakeIsDriver(const void*,
                                          const void*) {
    ++g_isDriverCalls;
    return g_isDriverResult;
}
__attribute__((weak)) void FakeSetRadioStation(void*)
    asm("_ZN4CPed15SetRadioStationEv");
__attribute__((weak)) void FakeSetRadioStation(void*) {
    ++g_radioCalls;
}
__attribute__((weak)) void FakeAboutToExit(void* audio)
    asm("_ZN21CAEVehicleAudioEntity32"
        "PlayerAboutToExitVehicleAsDriverEv");
__attribute__((weak)) void FakeAboutToExit(void* audio) {
    ++g_aboutCalls;
    g_aboutAudio = audio;
}
__attribute__((weak)) void* FakeGetAssociation(void* clump,
                                               uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* FakeGetAssociation(void* clump,
                                               uint32 id) {
    g_assocClumps.push_back(clump);
    g_assocIds.push_back(id);
    if (g_assocQueue.empty())
        return nullptr;
    void* r = g_assocQueue.front();
    g_assocQueue.erase(g_assocQueue.begin());
    return r;
}
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* self)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* self) {
    ++g_vehTypeCalls;
    g_vehTypeAudio = self;
    if (g_vehTypeQueue.empty())
        return 0;
    int16 r = g_vehTypeQueue.front();
    g_vehTypeQueue.erase(g_vehTypeQueue.begin());
    return r;
}
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* self)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* self) {
    ++g_femaleCalls;
    g_femaleAudio = self;
    return static_cast<uint8>(g_femaleResult);
}
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c) {
    g_says.push_back({ped, id, arg, volume, a, b, c});
    if (g_sayQueue.empty())
        return 0;
    int16 r = g_sayQueue.front();
    g_sayQueue.erase(g_sayQueue.begin());
    return r;
}
__attribute__((weak)) void FakeAddAudioEvent(void* self,
                                             int32 event, float a,
                                             float b, void* physical,
                                             uint8, int32, uint32)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
__attribute__((weak)) void FakeAddAudioEvent(void* self,
                                             int32 event, float a,
                                             float b, void* physical,
                                             uint8, int32, uint32) {
    ++g_audioCalls;
    g_audioSelf = self;
    g_audioEvent = event;
    g_audioFloats[0] = a;
    g_audioFloats[1] = b;
    g_audioPhysical = physical;
}
__attribute__((weak)) void FakeSetPedPositionInCar(void*)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void FakeSetPedPositionInCar(void*) {
    ++g_setPosCalls;
}
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 10, 700, Dragging(), true);
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(static_cast<int32>(task.m_nFinishAnim) == 191);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 10);
        assert(task.m_iDownTime == 700);
        assert(task.m_pDraggingPed == Dragging());
        assert(task.m_bWasDriver);
        assert(task.m_pUtility == nullptr);
        assert(g_registerCalls == 2);
        assert(g_registerEntity[0] == g_vehicle.b);
        assert(g_registerRef[0] ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(g_registerEntity[1] == g_dragging.b);
        assert(g_registerRef[1] ==
               reinterpret_cast<void**>(&task.m_pDraggingPed));
        assert(task.GetTaskType() == 826);

        task.m_bIsFinished = true;
        reinterpret_cast<uint8&>(task.m_bWasDriver) = 3;
        task.m_nFinishAnim = static_cast<AnimationId>(105);
        CTask* clone = task.Clone();
        assert(g_allocCalls == 1 && g_allocSize == 0x50);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(static_cast<int32>(c->m_nFinishAnim) == 191);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 10);
        assert(c->m_iDownTime == 700);
        assert(c->m_pDraggingPed == Dragging());
        // Raw byte copy: poked wasDriver > 1 survives (quirk).
        assert(reinterpret_cast<uint8&>(c->m_bWasDriver) == 3);
        assert(c->m_pUtility == nullptr);
        assert(g_registerCalls == 4);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 2);
        assert(g_cleanupEntity[0] == g_vehicle.b);
        assert(g_cleanupEntity[1] == g_dragging.b);
    }
    assert(g_cleanupCalls == 4);
    assert(g_baseDtorCalls >= 1);

    // Dtor with anim + owned utility: utility destroyed and
    // freed, default callback armed.
    ResetFakes();
    void* utilityMem = std::malloc(0x1C);
    {
        Self task(Vehicle(), 11, 0, nullptr, false);
        assert(g_registerCalls == 1); // no dragging ped
        task.m_pAnim = Anim();
        task.m_pUtility =
            static_cast<CTaskUtilityLineUpPedWithCar*>(utilityMem);
    }
    assert(g_cleanupCalls == 1);
    assert(g_utilityDtorCalls == 1);
    assert(g_utilityDtorSelf == utilityMem);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);

    // Null vehicle: dragging ped still registered; ProcessPed
    // true. Both null: nothing registered/cleaned.
    ResetFakes();
    {
        Self task(nullptr, 10, 5, Dragging(), false);
        assert(g_registerCalls == 1);
        assert(g_registerEntity[0] == g_dragging.b);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
        assert(g_blendCalls == 0 && g_isPlayerCalls == 0);
    }
    assert(g_cleanupCalls == 1);
    ResetFakes();
    {
        Self task(nullptr, 10, 5, nullptr, false);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // RegisterReference side effect: the dragging ped is
    // reloaded after the vehicle call, so nulling it there
    // skips its registration (quirk).
    ResetFakes();
    g_registerNullsDragging = true;
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(g_registerCalls == 1);
        assert(task.m_pDraggingPed == nullptr);
    }

    // MakeAbortable: only priority 2 acts; kills the anim,
    // leaves m_pAnim and its callback alone.
    ResetFakes();
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        for (int32 p : {0, 1, 3, -1})
            assert(!task.MakeAbortable(Ped(), p, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 0);
        task.m_pAnim = nullptr;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
    }

    // FinishAnimBikeHitCB door table: 8/10 -> 105, else 106.
    ResetFakes();
    for (auto c : {std::pair<int32, int32>{8, 105}, {10, 105},
                   {9, 106}, {11, 106}, {0, 106}, {18, 106},
                   {-6, 106}}) {
        Self task(Vehicle(), c.first, 5, nullptr, false);
        task.m_pAnim = Anim();
        Self::FinishAnimBikeHitCB(nullptr, &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(static_cast<int32>(task.m_nFinishAnim) == c.second);
    }

    // SetPedPosition: only when ped vehicle set and in-vehicle
    // bit set; always true; own fields ignored.
    ResetFakes();
    {
        Self task(nullptr, 10, 5, nullptr, false);
        Put<void*>(g_ped.b, 0x708, nullptr);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosCalls == 0);
        Put<void*>(g_ped.b, 0x708, g_pedVehicle.b);
        Put<uint8>(g_ped.b, 0x585, 0);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosCalls == 0);
        Put<uint8>(g_ped.b, 0x585, 3);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosCalls == 1);
    }

    // ProcessPed early-outs: not in vehicle + no anim -> true
    // (even when finished with a pending finish anim).
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 0);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(task.ProcessPed(Ped()));
        task.m_bIsFinished = true;
        reinterpret_cast<uint8&>(task.m_bWasDriver) = 3;
        task.m_nFinishAnim = static_cast<AnimationId>(105);
        assert(task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_eventCtorCalls == 0);
        assert(g_isPlayerCalls == 0);
    }

    // Finished with finish anim 191 -> true, nothing else.
    ResetFakes();
    {
        Self task(Vehicle(), 10, 5, Dragging(), true);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        assert(g_blendCalls == 0 && g_eventCtorCalls == 0);
        assert(g_utilityCtorCalls == 0);
    }

    // Finished with finish anim 105: blend discarded, knock-off
    // event posted (force bit OR-ed), finish anim reset, false;
    // next call true.
    ResetFakes();
    {
        Self task(Vehicle(), 10, 700, Dragging(), true);
        task.m_bIsFinished = true;
        reinterpret_cast<uint8&>(task.m_bWasDriver) = 3;
        task.m_nFinishAnim = static_cast<AnimationId>(105);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 0);
        assert(g_blendAnimId == 105);
        assert(g_blendDelta == 100.0f);
        assert(task.m_pAnim == nullptr); // result discarded
        assert(g_eventCtorCalls == 1);
        assert(g_eventVehicle == g_vehicle.b);
        assert(g_eventVec1 == g_vehicle.b + 0x68);
        assert(g_eventVec2 == g_vehicle.b + 0x130);
        assert(g_eventFloats[0] == 0.0f &&
               g_eventFloats[1] == 0.0f);
        assert(g_eventWeapon == 55);
        assert(g_eventDirn == 0);
        assert(g_eventDownTime == 700);
        assert(g_eventDragging == g_dragging.b);
        assert(g_eventWasDriver && g_eventForce);
        assert(g_eventAddCalls == 1);
        assert(g_eventGroup == g_intel.b + 0xC8);
        assert(g_eventAdded == g_eventSelf);
        assert(g_eventAddFlag);
        assert(g_eventByte41AtAdd == 0x03); // wasDriver | force
        assert(g_eventDtorCalls == 1);
        assert(g_blendSeq < g_eventCtorSeq &&
               g_eventCtorSeq < g_eventAddSeq &&
               g_eventAddSeq < g_eventDtorSeq);
        assert(static_cast<int32>(task.m_nFinishAnim) == 191);
        assert(g_isPlayerCalls == 0);
        assert(task.ProcessPed(Ped())); // now finished for real
        assert(g_blendCalls == 1);
    }

    // Unfinished player/driver matrix; IsPlayer called twice,
    // only bit 0 tested. Anim running skips speech/start but
    // still creates the utility once.
    struct MatrixCase {
        uint32 first, second;
        uint32 driver;
        bool pedVehicle;
        int radio, about, driverCalls;
    };
    for (auto c : {MatrixCase{0, 0, 1, false, 1, 0, 1},
                   MatrixCase{0, 2, 0, true, 0, 0, 1},
                   MatrixCase{1, 1, 1, true, 0, 1, 0},
                   MatrixCase{1, 0, 1, true, 0, 0, 0},
                   MatrixCase{0, 1, 3, true, 1, 1, 1},
                   MatrixCase{3, 3, 0, false, 0, 0, 0}}) {
        ResetFakes();
        g_isPlayerQueue = {c.first, c.second};
        g_isDriverResult = c.driver;
        Put<void*>(g_ped.b, 0x708,
                   c.pedVehicle ? g_pedVehicle.b : nullptr);
        Self task(Vehicle(), 10, 5, Dragging(), false);
        task.m_pAnim = Anim();
        assert(!task.ProcessPed(Ped()));
        assert(g_isPlayerCalls == 2);
        assert(g_isDriverCalls == c.driverCalls);
        assert(g_radioCalls == c.radio);
        assert(g_aboutCalls == c.about);
        if (c.about)
            assert(g_aboutAudio == g_pedVehicle.b + 0x198);
        assert(g_blendCalls == 0 && g_says.empty());
        assert(g_utilityCtorCalls == 1);
        assert(g_utilityVec[0] == 0.0f &&
               g_utilityVec[1] == 0.0f &&
               g_utilityVec[2] == 0.0f);
        assert(g_utilityArgs[0] == 0 && g_utilityArgs[1] == 0 &&
               g_utilityArgs[2] == 10);
        assert(task.m_pUtility != nullptr);
        // Second call: utility not recreated.
        g_isPlayerQueue = {0, 0};
        assert(!task.ProcessPed(Ped()));
        assert(g_utilityCtorCalls == 1);
        task.m_pAnim = nullptr;
    }

    // No dragging ped: hit anim starts unchecked, ride-data
    // group, finish callback armed, audio event 72, utility.
    ResetFakes();
    {
        Self task(Vehicle(), 9, 5, nullptr, false);
        assert(!task.ProcessPed(Ped()));
        assert(g_rideCalls == 1);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 42);
        assert(g_blendAnimId == 201);
        assert(g_blendDelta == 8.0f);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 1);
        assert(g_finishCallback ==
               reinterpret_cast<void*>(
                   &Self::FinishAnimBikeHitCB));
        assert(g_finishData == &task);
        assert(g_audioCalls == 1);
        assert(g_audioSelf == g_ped.b + 0x198);
        assert(g_audioEvent == 72);
        assert(g_audioFloats[0] == 0.0f &&
               g_audioFloats[1] == 1.0f);
        assert(g_audioPhysical == nullptr);
        assert(g_utilityCtorCalls == 1);
        assert(g_utilityArgs[2] == 9);
        assert(g_says.empty() && g_assocIds.empty());
        task.m_pAnim = nullptr;
    }

    // BlendAnimation returning null: callback still armed with
    // null, audio still added, false.
    ResetFakes();
    g_blendResult = nullptr;
    {
        Self task(Vehicle(), 9, 5, nullptr, false);
        assert(!task.ProcessPed(Ped()));
        assert(task.m_pAnim == nullptr);
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == nullptr);
        assert(g_audioCalls == 1);
    }

    // Dragging assoc still early (time <= 0.3, NaN included):
    // lookup order 365/364/363, no speech, no hit anim, but
    // utility still created and false returned.
    for (float time : {0.0f, 0.3f, std::nanf("")}) {
        ResetFakes();
        Put<float>(g_assoc.b, 0x38, time);
        g_assocQueue = {nullptr, nullptr, g_assoc.b};
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_assocIds ==
               std::vector<uint32>({365, 364, 363}));
        for (void* clump : g_assocClumps)
            assert(clump == g_dragClump.b);
        assert(g_says.empty() && g_blendCalls == 0);
        assert(g_utilityCtorCalls == 1);
    }
    // First assoc found: only one lookup.
    ResetFakes();
    Put<float>(g_assoc.b, 0x38, 0.1f);
    g_assocQueue = {g_assoc.b};
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_assocIds == std::vector<uint32>({365}));
        assert(g_blendCalls == 0);
    }

    // Speech, rand low: ped speaks first. Type 0 -> 118,
    // success -> dragging ped stays silent; hit anim starts.
    ResetFakes();
    g_vehTypeQueue = {0};
    g_sayQueue = {0};
    SeedRand(true);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_assocIds ==
               std::vector<uint32>({365, 364, 363}));
        assert(g_vehTypeCalls == 1);
        assert(g_vehTypeAudio == g_vehicle.b + 0x198);
        assert(g_says.size() == 1);
        assert(g_says[0].ped == g_ped.b && g_says[0].id == 118);
        assert(g_says[0].arg == 0 && g_says[0].volume == 1.0f);
        assert(g_says[0].a == 0 && g_says[0].b == 0 &&
               g_says[0].c == 0);
        assert(g_blendCalls == 1 && g_blendAnimId == 201);
        task.m_pAnim = nullptr;
    }

    // Speech, rand low, ped Say fails (-1): dragging ped
    // speaks, audio type re-queried (2 then 1 -> 121).
    ResetFakes();
    g_vehTypeQueue = {2, 1};
    g_sayQueue = {-1, 0};
    SeedRand(true);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_vehTypeCalls == 2);
        assert(g_says.size() == 2);
        assert(g_says[0].ped == g_ped.b && g_says[0].id == 119);
        assert(g_says[1].ped == g_dragging.b &&
               g_says[1].id == 121);
        task.m_pAnim = nullptr;
    }

    // Speech, rand low, dragging id by second type query /
    // female check on the jacked ped (low byte only).
    for (auto c : {std::pair<int16, uint16>{2, 124},
                   {0, 122}, {0, 123}}) {
        ResetFakes();
        g_vehTypeQueue = {0, 2, c.first};
        g_femaleResult = (c.second == 122) ? 1 : 0x100;
        g_sayQueue = {-1, 0};
        SeedRand(true);
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_vehTypeCalls == 3);
        assert(g_says.size() == 2);
        assert(g_says[1].ped == g_dragging.b &&
               g_says[1].id == c.second);
        if (c.second == 124) {
            assert(g_femaleCalls == 0);
        } else {
            assert(g_femaleCalls == 1);
            assert(g_femaleAudio == g_ped.b + 0x340);
        }
        task.m_pAnim = nullptr;
    }

    // Speech, rand high: dragging ped first (type 1 -> 121),
    // success -> ped stays silent. Assoc past 0.3 also takes
    // the speech path.
    ResetFakes();
    Put<float>(g_assoc.b, 0x38, 0.31f);
    g_assocQueue = {g_assoc.b};
    g_vehTypeQueue = {1};
    g_sayQueue = {0};
    SeedRand(false);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_says.size() == 1);
        assert(g_says[0].ped == g_dragging.b &&
               g_says[0].id == 121);
        assert(g_blendCalls == 1);
        task.m_pAnim = nullptr;
    }

    // Speech, rand high, dragging Say fails: ped speaks with a
    // fresh audio-type query.
    ResetFakes();
    g_vehTypeQueue = {2, 2, 0};
    g_sayQueue = {-1, 0};
    SeedRand(false);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_vehTypeCalls == 3);
        assert(g_says.size() == 2);
        assert(g_says[0].ped == g_dragging.b &&
               g_says[0].id == 124);
        assert(g_says[1].ped == g_ped.b && g_says[1].id == 118);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    g_vehTypeQueue = {0, 0, 5};
    g_femaleResult = 0;
    g_sayQueue = {-1, 0};
    SeedRand(false);
    {
        Self task(Vehicle(), 10, 5, Dragging(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_says.size() == 2);
        assert(g_says[0].id == 123);
        assert(g_says[1].ped == g_ped.b && g_says[1].id == 119);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_simple_bike_jacked: ok\n");
    return 0;
}
