// Host tests for CTaskSimpleDead
// (source/game/Task/TaskSimpleDead.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), the rest
// are strong and live only here. No libc/libm/std::/global
// new/delete/vtable stubs; the base class typeinfo is provided
// like the other task tests. CTask::operator new/delete are
// strong here (as in test_task_simple_die.cpp) because the
// reversed pool allocator cannot run on the host and
// collision_stubs.cpp only carries weak inert versions.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <string>

#include "game/Task/TaskSimpleDead.h"

namespace {
std::string g_log;
std::string g_findPlayerCalls;
int32 g_door = 0;
int g_doorCalls = 0;
void* g_lastDoorVehicle = nullptr;
int g_blendCalls = 0;
void* g_lastBlendClump = nullptr;
int32 g_lastBlendGroup = -1;
int32 g_lastBlendId = -1;
float g_lastBlendDelta = 0.0f;
int32 g_lastPedState = -1;
bool g_isPlayer = false;
int32 g_lastRemoveModel = -1;
int32 g_lastRemoveAnimsGroup = -1;
float g_lastRemoveAnimsDelta = 0.0f;
int g_pickups = 0;
int g_money = 0;
int g_tyres = 0;
int g_eventCtor = 0;
void* g_lastEventPed = nullptr;
bool g_lastEventDrowned = false;
int32 g_lastEventTime = 0;
int g_eventDtor = 0;
int g_eventAdd = 0;
void* g_lastEventGroup = nullptr;
bool g_lastEventAddFlag = true;
int g_accident = 0;
void* g_lastAccidentManager = nullptr;
void* g_lastAccidentPed = nullptr;
bool g_blood = true;
int g_bloodCalls = 0;
bool g_waterResult = false;
float g_waterZ = 0.0f;
int g_waterCalls = 0;
float g_lastWaterPos[3] = {};
int g_fenceCalls = 0;
int32 g_serializeErrorExpected = 0;
int32 g_serializeErrorActual = 0;
int g_serializeErrorCalls = 0;
int32 g_lastWeaponType = -1;
int32 g_lastWeaponSkill = -1;

struct ShadowCall {
    int calls = 0;
    uint64 id = 0;
    uint8 type = 0;
    void* tex = nullptr;
    float pos[3] = {};
    float forwardX = 0, forwardY = 0, sideX = 0, sideY = 0;
    int32 brightness = 0;
    int32 red = 0, green = 0, blue = 0;
    float depth = 0, scale = 0, drawDist = 0, upDist = 0;
    bool fromTree = true;
    uint32 duration = 0;
};
ShadowCall g_staticShadow;
ShadowCall g_permanentShadow;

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

Raw g_ped;
Raw g_matrix;
Raw g_intelligence;
Raw g_clump;
Raw g_vehicle;
Raw g_ground;
Raw g_player0;
Raw g_player1;
Raw g_weaponInfo;
Raw g_anim;
Raw g_eventGroup;
Raw g_accidentManager;
Raw g_others[16];
Raw g_otherMatrices[16];
void* g_players[2] = {nullptr, nullptr};

void SetPos(Raw& entity, Raw& matrix, float x, float y, float z) {
    Put<void*>(entity.b, 0x18, matrix.b);
    Put<float>(matrix.b, 0x30, x);
    Put<float>(matrix.b, 0x34, y);
    Put<float>(matrix.b, 0x38, z);
}

void MakePed() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    std::memset(g_player0.b, 0, sizeof(g_player0.b));
    std::memset(g_player1.b, 0, sizeof(g_player1.b));
    std::memset(g_weaponInfo.b, 0, sizeof(g_weaponInfo.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    for (int i = 0; i < 16; ++i) {
        std::memset(g_others[i].b, 0, sizeof(g_others[i].b));
        std::memset(g_otherMatrices[i].b, 0,
                    sizeof(g_otherMatrices[i].b));
    }
    // Identity matrix rows + position at the origin.
    Put<float>(g_matrix.b, 0x00, 1.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    SetPos(g_ped, g_matrix, 0.0f, 0.0f, 0.0f);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<uint64>(g_ped.b, 0x28, 1); // bUsesCollision
    Put<float>(g_ped.b, 0x68, 1.0f);
    Put<float>(g_ped.b, 0x6C, 2.0f);
    Put<float>(g_ped.b, 0x70, 3.0f);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<float>(g_ped.b, 0x688, 9.0f); // slope pitch sentinel
    Put<float>(g_ped.b, 0x690, 8.0f); // slope roll sentinel
    Put<float>(g_ped.b, 0x6AC, 100.0f);
    Put<float>(g_ped.b, 0x6F4, 1.0f); // ground normal (0,0,1)
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<int32>(g_ped.b, 0x730 + 2 * 0x20, 42); // weapon type
    Put<int8>(g_ped.b, 0x8DC, 2);
    Put<int32>(g_weaponInfo.b, 0x0C, 777);
    Put<uint16>(g_anim.b, 0x46, 0xFFFF);
    g_players[0] = g_player0.b;
    g_players[1] = g_player1.b;
}

void ResetCounts() {
    g_log.clear();
    g_findPlayerCalls.clear();
    g_door = 0;
    g_doorCalls = g_blendCalls = 0;
    g_lastDoorVehicle = nullptr;
    g_lastBlendClump = nullptr;
    g_lastBlendGroup = g_lastBlendId = -1;
    g_lastBlendDelta = 0.0f;
    g_lastPedState = -1;
    g_isPlayer = false;
    g_lastRemoveModel = -1;
    g_lastRemoveAnimsGroup = -1;
    g_lastRemoveAnimsDelta = 0.0f;
    g_pickups = g_money = g_tyres = 0;
    g_eventCtor = g_eventDtor = g_eventAdd = g_accident = 0;
    g_lastEventPed = g_lastEventGroup = nullptr;
    g_lastAccidentManager = g_lastAccidentPed = nullptr;
    g_blood = true;
    g_bloodCalls = 0;
    g_waterResult = false;
    g_waterZ = 0.0f;
    g_waterCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
    g_lastWeaponType = g_lastWeaponSkill = -1;
    g_staticShadow = ShadowCall();
    g_permanentShadow = ShadowCall();
}

// Save/load work-buffer fakes.
uint8 g_saveBuf[256];
std::size_t g_saveLen = 0;
std::string g_saveSizes;
uint8 g_loadBuf[256];
std::size_t g_loadLen = 0;
std::size_t g_loadPos = 0;
void ResetSave() {
    g_saveLen = 0;
    g_saveSizes.clear();
}
void SetLoad(const uint8* data, std::size_t len) {
    std::memcpy(g_loadBuf, data, len);
    g_loadLen = len;
    g_loadPos = 0;
}

uint8 FlagsByte(const CTaskSimpleDead& task) {
    return Get<uint8>(&task, 0x14);
}
void SetFlagsByte(CTaskSimpleDead& task, uint8 value) {
    Put<uint8>(&task, 0x14, value);
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
void* bloodPoolTex asm("gpBloodPoolTex") = nullptr;
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
uint32 timerPrevMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet / base) ---------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void* StubFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 index) {
    g_findPlayerCalls += static_cast<char>('0' + index);
    return g_players[index];
}
void* StubGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* StubGetWeaponInfo(int32 type, int8 skill) {
    g_lastWeaponType = type;
    g_lastWeaponSkill = skill;
    g_log += 'W';
    return g_weaponInfo.b;
}
void* StubGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGetEventGlobalGroup() {
    g_log += 'G';
    return g_eventGroup.b;
}
void* StubGetAccidentManager() asm("_Z18GetAccidentManagerv");
void* StubGetAccidentManager() {
    g_log += 'A';
    return g_accidentManager.b;
}
void StubReportAccident(void* manager, void* ped)
    asm("_ZN16CAccidentManager14ReportAccidentEP4CPed");
void StubReportAccident(void* manager, void* ped) {
    ++g_accident;
    g_lastAccidentManager = manager;
    g_lastAccidentPed = ped;
    g_log += 'R';
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) int32 StubComputeDoor(const void* vehicle,
                                            const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubComputeDoor(const void* vehicle,
                                            const void*) {
    ++g_doorCalls;
    g_lastDoorVehicle = const_cast<void*>(vehicle);
    g_log += 'D';
    return g_door;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 id,
                                               float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 id,
                                               float delta) {
    ++g_blendCalls;
    g_lastBlendClump = clump;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    g_log += 'B';
    return g_anim.b;
}
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    g_lastPedState = state;
    g_log += 'P';
}
__attribute__((weak)) void StubRemoveWeaponModel(void*,
                                                 int32 model)
    asm("_ZN4CPed17RemoveWeaponModelEi");
__attribute__((weak)) void StubRemoveWeaponModel(void*,
                                                 int32 model) {
    g_lastRemoveModel = model;
    g_log += 'M';
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    g_log += 'I';
    return g_isPlayer;
}
__attribute__((weak)) void StubRemoveWeaponAnims(void*,
                                                 int32 group,
                                                 float delta)
    asm("_ZN4CPed17RemoveWeaponAnimsEif");
__attribute__((weak)) void StubRemoveWeaponAnims(void*,
                                                 int32 group,
                                                 float delta) {
    g_lastRemoveAnimsGroup = group;
    g_lastRemoveAnimsDelta = delta;
    g_log += 'a';
}
__attribute__((weak)) void StubCreatePickups(void*)
    asm("_ZN4CPed26CreateDeadPedWeaponPickupsEv");
__attribute__((weak)) void StubCreatePickups(void*) {
    ++g_pickups;
    g_log += 'k';
}
__attribute__((weak)) void StubCreateMoney(void*)
    asm("_ZN4CPed18CreateDeadPedMoneyEv");
__attribute__((weak)) void StubCreateMoney(void*) {
    ++g_money;
    g_log += 'm';
}
__attribute__((weak)) void StubEventDeadPedCtor(void*,
                                                void* ped,
                                                bool drowned,
                                                int32 timeOfDeath)
    asm("_ZN13CEventDeadPedC1EP4CPedbi");
__attribute__((weak)) void StubEventDeadPedCtor(void*,
                                                void* ped,
                                                bool drowned,
                                                int32 timeOfDeath) {
    ++g_eventCtor;
    g_lastEventPed = ped;
    g_lastEventDrowned = drowned;
    g_lastEventTime = timeOfDeath;
    g_log += 'E';
}
__attribute__((weak)) void StubEventDeadPedDtor(void*)
    asm("_ZN13CEventDeadPedD1Ev");
__attribute__((weak)) void StubEventDeadPedDtor(void*) {
    ++g_eventDtor;
    g_log += 'e';
}
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag) {
    ++g_eventAdd;
    g_lastEventGroup = group;
    g_lastEventAddFlag = flag;
    g_log += 'g';
}
__attribute__((weak)) void StubTyresBloody(void*)
    asm("_ZN4CPed23DeadPedMakesTyresBloodyEv");
__attribute__((weak)) void StubTyresBloody(void*) {
    ++g_tyres;
    g_log += 'T';
}
__attribute__((weak)) bool StubBlood()
    asm("_ZN13CLocalisation5BloodEv");
__attribute__((weak)) bool StubBlood() {
    ++g_bloodCalls;
    return g_blood;
}
__attribute__((weak)) bool StubGetWaterLevel(float x, float y,
                                             float z, float* waterZ,
                                             float*, float*)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
__attribute__((weak)) bool StubGetWaterLevel(float x, float y,
                                             float z, float* waterZ,
                                             float*, float*) {
    ++g_waterCalls;
    g_lastWaterPos[0] = x;
    g_lastWaterPos[1] = y;
    g_lastWaterPos[2] = z;
    *waterZ = g_waterZ;
    return g_waterResult;
}
__attribute__((weak)) bool StubStoreStaticShadow(
    uint64 id, uint8 type, void* tex, float* pos, float forwardX,
    float forwardY, float sideX, float sideY, int16 brightness,
    uint8 red, uint8 green, uint8 blue, float depth, float scale,
    float drawDist, bool fromTree, float upDist)
    asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf");
__attribute__((weak)) bool StubStoreStaticShadow(
    uint64 id, uint8 type, void* tex, float* pos, float forwardX,
    float forwardY, float sideX, float sideY, int16 brightness,
    uint8 red, uint8 green, uint8 blue, float depth, float scale,
    float drawDist, bool fromTree, float upDist) {
    ShadowCall& s = g_staticShadow;
    ++s.calls;
    s.id = id;
    s.type = type;
    s.tex = tex;
    s.pos[0] = pos[0];
    s.pos[1] = pos[1];
    s.pos[2] = pos[2];
    s.forwardX = forwardX;
    s.forwardY = forwardY;
    s.sideX = sideX;
    s.sideY = sideY;
    s.brightness = brightness;
    s.red = red;
    s.green = green;
    s.blue = blue;
    s.depth = depth;
    s.scale = scale;
    s.drawDist = drawDist;
    s.fromTree = fromTree;
    s.upDist = upDist;
    return true;
}
__attribute__((weak)) void StubAddPermanentShadow(
    uint8 type, void* tex, float* pos, float forwardX,
    float forwardY, float sideX, float sideY, int16 brightness,
    uint8 red, uint8 green, uint8 blue, float depth,
    uint32 duration, float scale)
    asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf");
__attribute__((weak)) void StubAddPermanentShadow(
    uint8 type, void* tex, float* pos, float forwardX,
    float forwardY, float sideX, float sideY, int16 brightness,
    uint8 red, uint8 green, uint8 blue, float depth,
    uint32 duration, float scale) {
    ShadowCall& s = g_permanentShadow;
    ++s.calls;
    s.type = type;
    s.tex = tex;
    s.pos[0] = pos[0];
    s.pos[1] = pos[1];
    s.pos[2] = pos[2];
    s.forwardX = forwardX;
    s.forwardY = forwardY;
    s.sideX = sideX;
    s.sideY = sideY;
    s.brightness = brightness;
    s.red = red;
    s.green = green;
    s.blue = blue;
    s.depth = depth;
    s.duration = duration;
    s.scale = scale;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
    g_saveSizes += static_cast<char>('0' + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    assert(g_loadPos + size <= g_loadLen);
    std::memcpy(data, g_loadBuf + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

namespace {
struct WrongTypeTask : CTaskSimpleDead {
    WrongTypeTask() : CTaskSimpleDead(5, false) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    bloodPoolTex = g_clump.b; // sentinel texture pointer
    timerMs = 100000;
    timerPrevMs = 99984;

    // Ctor / Clone / GetTaskType / MakeAbortable.
    {
        CTaskSimpleDead dead(12345, true);
        assert(dead.m_iTimeOfDeath == 12345);
        assert(dead.m_bFirstTime && dead.m_bHasDrowned);
        assert(!dead.m_bBloodPuddleCreated);
        assert(dead.GetTaskType() == 218);
        assert(dead.MakeAbortable(nullptr, 0, nullptr));
        assert(dead.MakeAbortable(ped, 2, nullptr));
        CTask* clone = dead.Clone();
        auto* cloneDead = static_cast<CTaskSimpleDead*>(clone);
        assert(cloneDead->m_iTimeOfDeath == 12345);
        assert(cloneDead->m_bFirstTime && cloneDead->m_bHasDrowned);
        assert(!cloneDead->m_bBloodPuddleCreated);
        delete clone;
    }
    // Ctor preserves the upper bits of the 0x14 byte (quirk).
    {
        alignas(8) char buf[sizeof(CTaskSimpleDead)];
        std::memset(buf, 0xFF, sizeof(buf));
        auto* placed = ::new (buf) CTaskSimpleDead(7, true);
        assert(FlagsByte(*placed) == 0xFB);
        placed->~CTaskSimpleDead();
        std::memset(buf, 0xFF, sizeof(buf));
        placed = ::new (buf) CTaskSimpleDead(7, false);
        assert(FlagsByte(*placed) == 0xF9);
        placed->~CTaskSimpleDead();
    }

    // Serialize: type, time of death, drowned byte.
    {
        CTaskSimpleDead dead(0x11223344, true);
        ResetCounts();
        ResetSave();
        useDataFence = 0;
        dead.Serialize();
        assert(g_saveSizes == "441");
        assert(Get<int32>(g_saveBuf, 0) == 218);
        assert(Get<int32>(g_saveBuf, 4) == 0x11223344);
        assert(g_saveBuf[8] == 1);
        assert(g_fenceCalls == 0);
        ResetSave();
        useDataFence = 1;
        dead.Serialize();
        assert(g_fenceCalls == 3); // one per saved value
        assert(g_saveLen == 9);
        useDataFence = 0;
    }
    // Serialize with a wrong (overridden) task type errors out
    // after saving the type (virtual dispatch quirk).
    {
        WrongTypeTask wrong;
        ResetCounts();
        ResetSave();
        wrong.Serialize();
        assert(g_saveSizes == "4");
        assert(Get<int32>(g_saveBuf, 0) == 999);
        assert(g_serializeErrorCalls == 1);
        assert(g_serializeErrorExpected == 218);
        assert(g_serializeErrorActual == 999);
    }
    // CreateTask reads time of death then the drowned byte.
    {
        uint8 data[5];
        Put<int32>(data, 0, -99);
        data[4] = 2; // any nonzero byte is true
        SetLoad(data, sizeof(data));
        useDataFence = 0;
        CTask* task = CTaskSimpleDead::CreateTask();
        auto* dead = static_cast<CTaskSimpleDead*>(task);
        assert(dead->m_iTimeOfDeath == -99);
        assert(dead->m_bFirstTime && dead->m_bHasDrowned);
        delete task;
        // With the fence on, a 2-byte fence precedes each value.
        uint8 fenced[9] = {};
        Put<int32>(fenced, 2, 4242);
        fenced[8] = 0;
        SetLoad(fenced, sizeof(fenced));
        useDataFence = 1;
        task = CTaskSimpleDead::CreateTask();
        dead = static_cast<CTaskSimpleDead*>(task);
        assert(dead->m_iTimeOfDeath == 4242);
        assert(!dead->m_bHasDrowned);
        assert(useDataFence == 1); // restored after each load
        delete task;
        useDataFence = 0;
    }

    // First time, in vehicle, door 10: (10|1)==11 -> anim 0xBB.
    {
        MakePed();
        ResetCounts();
        g_door = 10;
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 8); // bInVehicle
        CTaskSimpleDead dead(100000, false);
        assert(!dead.ProcessPed(ped));
        assert(g_doorCalls == 1);
        assert(g_lastDoorVehicle == g_vehicle.b);
        assert(g_blendCalls == 1);
        assert(g_lastBlendClump == g_clump.b);
        assert(g_lastBlendGroup == 0 && g_lastBlendId == 0xBB);
        assert(g_lastBlendDelta == 4.0f);
        assert(g_lastPedState == 55);
        assert(!dead.m_bFirstTime);
        // Not drowned / not a player target / no ground
        // physical: collision dropped.
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 0);
        assert(Get<float>(g_ped.b, 0x6AC) == 0.0f);
        assert(g_lastWeaponType == 42 && g_lastWeaponSkill == 1);
        assert(g_lastRemoveModel == 777);
        assert(Get<uint8>(g_ped.b, 0x8DC) == 0);
        assert(g_lastRemoveAnimsGroup == 0);
        assert(g_lastRemoveAnimsDelta == -1000.0f);
        assert(g_pickups == 1 && g_money == 1);
        assert(g_eventCtor == 1 && g_lastEventPed == g_ped.b);
        assert(!g_lastEventDrowned && g_lastEventTime == 100000);
        assert(g_eventAdd == 1);
        assert(g_lastEventGroup == g_eventGroup.b);
        assert(!g_lastEventAddFlag);
        assert(g_accident == 1);
        assert(g_lastAccidentManager == g_accidentManager.b);
        assert(g_lastAccidentPed == g_ped.b);
        assert(g_eventDtor == 1);
        assert(g_log == "DBPWMIakmEGgAReT");
        assert(g_findPlayerCalls == "011");
        // Non-drowned exit: IK flag bit 3, move speed zeroed.
        assert(Get<int32>(g_ped.b, 0x698) == 8);
        assert(Get<float>(g_ped.b, 0x68) == 0.0f);
        assert(Get<float>(g_ped.b, 0x6C) == 0.0f);
        assert(Get<float>(g_ped.b, 0x70) == 0.0f);
        // Elapsed 0: no shadow, blood loop radius 0.
        assert(g_staticShadow.calls == 0);
        assert(g_permanentShadow.calls == 0);
    }
    // Door 8: (8|1)==9 != 11 -> anim 0xBC. Player ped: no
    // weapon anims/pickups/money.
    {
        MakePed();
        ResetCounts();
        g_door = 8;
        g_isPlayer = true;
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 8);
        CTaskSimpleDead dead(100000, false);
        assert(!dead.ProcessPed(ped));
        assert(g_lastBlendId == 0xBC);
        assert(g_pickups == 0 && g_money == 0);
        assert(g_log.find('a') == std::string::npos);
    }
    // First time, player 0 lock-on target, was standing:
    // collision kept, slope updated, one FindPlayerPed call.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x03); // standing+was
        Put<void*>(g_player0.b, 0x8E0, g_ped.b);
        Put<float>(g_ped.b, 0x6EC, 1.0f); // ground normal (1,0,1)
        CTaskSimpleDead dead(100000, false);
        assert(!dead.ProcessPed(ped));
        assert(g_findPlayerCalls == "0");
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
        // roll = asin(clamp(n.right=1)), pitch = asin(n.fwd=0)
        assert(Near(Get<float>(g_ped.b, 0x690),
                    1.57079632679f));
        assert(Near(Get<float>(g_ped.b, 0x688), 0.0f));
    }
    // First time drowned, not standing: collision kept in the
    // first block, standing bits cleared on exit, no IK flag.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x02); // was standing only
        CTaskSimpleDead dead(100000, true);
        assert(!dead.ProcessPed(ped));
        assert(g_lastEventDrowned);
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
        assert(Get<int32>(g_ped.b, 0x698) == 0);
        assert(Get<float>(g_ped.b, 0x68) == 1.0f); // not zeroed
        assert(g_bloodCalls == 1); // gated by m_bHasDrowned
        assert(g_staticShadow.calls == 0);
    }
    // Drowned but standing (not first time): drowned cleared,
    // anim 0x27 blended, its flag bit 3 cleared, slope run.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x01); // standing
        CTaskSimpleDead dead(100000, true);
        SetFlagsByte(dead, 0x02); // not first time, drowned
        assert(!dead.ProcessPed(ped));
        assert(!dead.m_bHasDrowned);
        assert(g_blendCalls == 1 && g_lastBlendId == 0x27);
        assert(g_lastBlendDelta == 8.0f);
        assert(Get<uint16>(g_anim.b, 0x46) == 0xFFF7);
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 0);
        assert(Near(Get<float>(g_ped.b, 0x690), 0.0f));
        assert(Get<int32>(g_ped.b, 0x698) == 8); // non-drowned exit
    }
    // Not first time, standing, collision, no ground, not a
    // target: collision dropped and slope updated.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x01);
        CTaskSimpleDead dead(100000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_findPlayerCalls == "011");
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 0);
        assert(Near(Get<float>(g_ped.b, 0x690), 0.0f));
        assert(g_eventCtor == 0 && g_lastPedState == -1);
    }
    // Same but player 1's target: collision and slope kept.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x01);
        Put<void*>(g_player1.b, 0x8E0, g_ped.b);
        CTaskSimpleDead dead(100000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_findPlayerCalls == "011");
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
        assert(Get<float>(g_ped.b, 0x690) == 8.0f); // sentinel
    }
    // Ground physical present: collision kept.
    {
        MakePed();
        ResetCounts();
        Put<uint64>(g_ped.b, 0x584, 0x01);
        Put<void*>(g_ped.b, 0x6D8, g_ground.b);
        CTaskSimpleDead dead(100000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
        assert(g_findPlayerCalls.empty());
    }

    // Blood radius at elapsed 4000: radius 0.3, scanned ped at
    // 0.2 marked, ped at 1.0 not; static shadow repeats and
    // does not set m_bBloodPuddleCreated.
    {
        MakePed();
        ResetCounts();
        Put<void*>(g_intelligence.b, 0x228, g_others[0].b);
        Put<void*>(g_intelligence.b, 0x230, g_others[1].b);
        SetPos(g_others[0], g_otherMatrices[0], 0.2f, 0, 0);
        SetPos(g_others[1], g_otherMatrices[1], 1.0f, 0, 0);
        CTaskSimpleDead dead(96000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(Get<int32>(g_others[0].b, 0x92C) == 200);
        assert(Get<uint64>(g_others[0].b, 0x584) ==
               (uint64(1) << 28));
        assert(Get<int32>(g_others[1].b, 0x92C) == 0);
        assert(g_waterCalls == 0); // frame delta too small
        assert(g_staticShadow.calls == 1);
        assert(g_staticShadow.id ==
               static_cast<uint64>(
                   reinterpret_cast<uintptr_t>(&dead) + 0x11));
        assert(g_staticShadow.type == 1);
        assert(g_staticShadow.tex == bloodPoolTex);
        assert(Near(g_staticShadow.forwardX, 0.3f));
        assert(Near(g_staticShadow.sideY, -0.3f));
        assert(g_staticShadow.forwardY == 0.0f);
        assert(g_staticShadow.sideX == 0.0f);
        assert(g_staticShadow.brightness == 255);
        assert(g_staticShadow.red == 200);
        assert(g_staticShadow.green == 0);
        assert(g_staticShadow.blue == 0);
        assert(g_staticShadow.depth == 4.0f);
        assert(g_staticShadow.scale == 1.0f);
        assert(g_staticShadow.drawDist == 40.0f);
        assert(!g_staticShadow.fromTree);
        assert(g_staticShadow.upDist == 0.0f);
        assert(!dead.m_bBloodPuddleCreated);
        assert(!dead.ProcessPed(ped));
        assert(g_staticShadow.calls == 2); // repeats (quirk)
    }
    // Crossing 2000 ms in water: puddle marked, no shadow.
    {
        MakePed();
        ResetCounts();
        timerPrevMs = 99000; // frame delta 1000 >= since2000 500
        g_waterResult = true;
        g_waterZ = 1.0f; // pos z 0 <= water
        CTaskSimpleDead dead(97500, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_waterCalls == 1);
        assert(dead.m_bBloodPuddleCreated);
        assert(g_staticShadow.calls == 0);
        timerPrevMs = 99984;
    }
    // Crossing above water: static shadow instead.
    {
        MakePed();
        ResetCounts();
        timerPrevMs = 99000;
        g_waterResult = true;
        g_waterZ = -1.0f;
        CTaskSimpleDead dead(97500, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_waterCalls == 1);
        assert(!dead.m_bBloodPuddleCreated);
        assert(g_staticShadow.calls == 1);
        assert(Near(g_staticShadow.forwardX, 0.075f));
        timerPrevMs = 99984;
    }
    // Elapsed 8000: permanent shadow at the radius cap, puddle
    // marked; radius cap also bounds the scanned-ped loop.
    {
        MakePed();
        ResetCounts();
        Put<void*>(g_intelligence.b, 0x228, g_others[0].b);
        SetPos(g_others[0], g_otherMatrices[0], 0.74f, 0, 0);
        CTaskSimpleDead dead(92000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(Get<int32>(g_others[0].b, 0x92C) == 200);
        assert(g_permanentShadow.calls == 1);
        assert(g_permanentShadow.type == 1);
        assert(g_permanentShadow.tex == bloodPoolTex);
        assert(g_permanentShadow.forwardX == 0.75000006f);
        assert(g_permanentShadow.sideY == -0.75000006f);
        assert(g_permanentShadow.brightness == 255);
        assert(g_permanentShadow.red == 200);
        assert(g_permanentShadow.depth == 4.0f);
        assert(g_permanentShadow.duration == 40000);
        assert(g_permanentShadow.scale == 1.0f);
        assert(dead.m_bBloodPuddleCreated);
        assert(!dead.ProcessPed(ped));
        assert(g_permanentShadow.calls == 1); // no repeat
    }
    // Permanent/static boundary: since2000 4999 static, 5000
    // permanent.
    {
        MakePed();
        ResetCounts();
        CTaskSimpleDead dead(93001, false); // elapsed 6999
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_staticShadow.calls == 1);
        assert(g_permanentShadow.calls == 0);
        MakePed();
        ResetCounts();
        CTaskSimpleDead dead2(93000, false); // elapsed 7000
        SetFlagsByte(dead2, 0x00);
        assert(!dead2.ProcessPed(ped));
        assert(g_permanentShadow.calls == 1);
        assert(g_staticShadow.calls == 0);
    }
    // Blood localisation off: no loop, no shadow, tyres still.
    {
        MakePed();
        ResetCounts();
        g_blood = false;
        Put<void*>(g_intelligence.b, 0x228, g_others[0].b);
        SetPos(g_others[0], g_otherMatrices[0], 0.1f, 0, 0);
        CTaskSimpleDead dead(92000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_tyres == 1);
        assert(Get<int32>(g_others[0].b, 0x92C) == 0);
        assert(g_staticShadow.calls == 0);
        assert(g_permanentShadow.calls == 0);
    }
    // NaN scanned position still writes (fcmp b.ge quirk),
    // even with radius 0 before 2000 ms.
    {
        MakePed();
        ResetCounts();
        Put<void*>(g_intelligence.b, 0x228, g_others[0].b);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        SetPos(g_others[0], g_otherMatrices[0], nan, 0, 0);
        CTaskSimpleDead dead(99000, false); // elapsed 1000
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(Get<int32>(g_others[0].b, 0x92C) == 200);
        assert(g_staticShadow.calls == 0);
    }
    // No-matrix entity position fallback (+0x08) for the
    // shadow position.
    {
        MakePed();
        ResetCounts();
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x08, 3.0f);
        Put<float>(g_ped.b, 0x0C, 4.0f);
        Put<float>(g_ped.b, 0x10, 5.0f);
        CTaskSimpleDead dead(96000, false);
        SetFlagsByte(dead, 0x00);
        assert(!dead.ProcessPed(ped));
        assert(g_staticShadow.calls == 1);
        assert(g_staticShadow.pos[0] == 3.0f);
        assert(g_staticShadow.pos[1] == 4.0f);
        assert(g_staticShadow.pos[2] == 5.0f);
    }

    std::printf("test_task_simple_dead: all passed\n");
    return 0;
}
