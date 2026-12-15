// Host tests for CTaskComplexGangJoinRespond
// (source/game/Task/TaskComplexGangJoinRespond.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class; the base class typeinfo is provided
// like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexGangJoinRespond.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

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

Raw g_ped, g_pedMatrix, g_player, g_playerMatrix, g_focusPed,
    g_vehicle, g_sub;
void* g_subVtable[16];
int g_subType = 999;
int32 FakeSubType(const void*) { return g_subType; }

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_standStillCalls = 0, g_runAnimCalls = 0, g_turnCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int g_findPlayerCalls = 0;
int32 g_findPlayerIndex = -99;
void* g_findPlayerResult = nullptr;
int g_blockIndexCalls = 0, g_addRefCalls = 0, g_removeRefCalls = 0;
std::string g_blockName;
int32 g_blockIndex = 2, g_addRefBlock = -1, g_removeRefBlock = -1;
bool g_busy = false;
int g_busyCalls = 0, g_requestCalls = 0;
int32 g_requestModel = -1, g_requestFlags = -1;
int g_normaliseCalls = 0;
CVector g_normaliseIn;
float g_radianArgs[4] = {};
float g_limitIn = 0;
int g_fenceCalls = 0;
std::vector<std::vector<uint8>> g_saved;
int g_serializeErrorCalls = 0;
int32 g_serializeErrorExpected = -1, g_serializeErrorActual = -1;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_standStillCalls = g_runAnimCalls = g_turnCalls = 0;
    g_findPlayerCalls = 0;
    g_findPlayerIndex = -99;
    g_findPlayerResult = g_player.b;
    g_blockIndexCalls = g_addRefCalls = g_removeRefCalls = 0;
    g_blockName.clear();
    g_blockIndex = 2;
    g_busy = false;
    g_busyCalls = g_requestCalls = 0;
    g_requestModel = g_requestFlags = -1;
    g_normaliseCalls = 0;
    g_fenceCalls = 0;
    g_saved.clear();
    g_serializeErrorCalls = 0;
    g_subType = 999;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_player, &g_playerMatrix,
                   &g_focusPed, &g_vehicle, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // ped via matrix at (1,2,3); player without matrix (4,6,99)
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 2, 3));
    Put<CVector>(g_player.b, 0x8, CVector(4, 6, 99));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }

struct WrongType : CTaskComplexGangJoinRespond {
    mutable int typeCalls = 0;
    explicit WrongType(uint8 r) : CTaskComplexGangJoinRespond(r) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
struct CountingType : CTaskComplexGangJoinRespond {
    mutable int typeCalls = 0;
    explicit CountingType(uint8 r)
        : CTaskComplexGangJoinRespond(r) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return CTaskComplexGangJoinRespond::GetTaskType();
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char worldPlayers[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubTurnToFace(void*, void* entity,
                                          float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurnToFace(void*, void* entity,
                                          float a, float b) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
}
__attribute__((weak)) int32 StubBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubBlockIndex(const char* name) {
    ++g_blockIndexCalls;
    g_blockName = name;
    return g_blockIndex;
}
__attribute__((weak)) void StubAddRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 block) {
    ++g_addRefCalls;
    g_addRefBlock = block;
}
__attribute__((weak)) void StubRemoveRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 block) {
    ++g_removeRefCalls;
    g_removeRefBlock = block;
}
__attribute__((weak)) bool StubIsVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) bool StubIsVeryBusy() {
    ++g_busyCalls;
    return g_busy;
}
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
    ++g_requestCalls;
    g_requestModel = model;
    g_requestFlags = flags;
}
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    ++g_normaliseCalls;
    CVector& v = *static_cast<CVector*>(self);
    g_normaliseIn = v;
    float magSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f; // original zero quirk
        return;
    }
    float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) float StubGetRadian(float x1, float y1,
                                          float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubGetRadian(float x1, float y1,
                                          float x2, float y2) {
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return x1 * 10.0f + y1;
}
__attribute__((weak)) float StubLimitRadian(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimitRadian(float angle) {
    g_limitIn = angle;
    return angle + 100.0f;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.emplace_back(p, p + size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnim(void*, int32 group, int32 anim, float blend,
                 bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimFlag = flag;
}
void* StubFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 index) {
    ++g_findPlayerCalls;
    g_findPlayerIndex = index;
    return g_findPlayerResult;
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

int main() {
    // ctor quirks / dtor / clone / type
    ResetFakes();
    {
        alignas(8) char buf[sizeof(CTaskComplexGangJoinRespond)];
        std::memset(buf, 0xAB, sizeof(buf));
        auto* task = ::new (buf) CTaskComplexGangJoinRespond(7);
        CHECK(task->m_response == 7);
        CHECK(task->m_animsReferenced == 0);
        CHECK(task->m_attempts ==
              static_cast<int32>(0xABABABABu)); // untouched
        CHECK(task->m_pad1A[0] == 0xAB && task->m_pad1A[1] == 0xAB);
        CHECK(task->GetTaskType() == 1219);
        task->~CTaskComplexGangJoinRespond();
        CHECK(g_removeRefCalls == 0);
    }
    ResetFakes();
    {
        CTaskComplexGangJoinRespond task(1);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.back() == 0x20);
        auto* c = static_cast<CTaskComplexGangJoinRespond*>(clone);
        CHECK(c->m_response == 1 && c->m_animsReferenced == 0);
        CHECK(c->m_attempts == static_cast<int32>(0xABABABABu));
        delete c;
        CHECK(g_deleteCalls == 1 && g_removeRefCalls == 0);
        task.m_animsReferenced = 1;
    }
    CHECK(g_removeRefCalls == 1 && g_blockName == "gangs");
    CHECK(g_removeRefBlock == 2);

    // MakeAbortable: always true, touches nothing
    ResetFakes();
    {
        CTaskComplexGangJoinRespond task(0);
        CHECK(task.MakeAbortable(nullptr, 0, nullptr));
        task.m_pSubTask = Sub();
        g_subType = 400;
        CHECK(task.MakeAbortable(Ped(), 9, nullptr));
    }

    // CreateNextSubTask: type 400 ends, attempts untouched
    ResetFakes();
    {
        CTaskComplexGangJoinRespond task(1);
        task.m_pSubTask = Sub();
        task.m_attempts = 3;
        task.m_animsReferenced = 1;
        g_subType = 400;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.m_attempts == 3 && g_runAnimCalls == 0);
        CHECK(g_allocSizes.empty());
    }
    // anims referenced: run anim, exactly-1 selects 306
    for (int response : {1, 0, 2, 255}) {
        ResetFakes();
        CTaskComplexGangJoinRespond task(
            static_cast<uint8>(response));
        task.m_pSubTask = Sub();
        task.m_attempts = 5;
        task.m_animsReferenced = 1;
        CTask* next = task.CreateNextSubTask(nullptr);
        CHECK(next != nullptr && g_allocSizes.back() == 0x30);
        CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 52);
        CHECK(g_runAnimAnim == (response == 1 ? 306 : 307));
        CHECK(g_runAnimBlend == 4.0f && !g_runAnimFlag);
        CHECK(task.m_attempts == 5);
        std::free(next);
    }
    // no anims: stand-still attempts, signed > 9 gives up
    ResetFakes();
    {
        CTaskComplexGangJoinRespond task(1);
        task.m_pSubTask = Sub();
        task.m_attempts = 9;
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(next != nullptr && g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 250);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK(g_standStillRadius == 8.0f);
        CHECK(task.m_attempts == 10);
        std::free(next);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.m_attempts == 11); // increment kept
        CHECK(g_standStillCalls == 1);
        task.m_attempts = -5;
        next = task.CreateNextSubTask(Ped());
        CHECK(next != nullptr && task.m_attempts == -4);
        std::free(next);
    }

    // CreateFirstSubTask: resets attempts, faces player 0
    ResetFakes();
    {
        CTaskComplexGangJoinRespond task(0);
        task.m_attempts = 77;
        CTask* first = task.CreateFirstSubTask(nullptr);
        CHECK(task.m_attempts == 0);
        CHECK(first != nullptr && g_allocSizes.back() == 0x38);
        CHECK(g_findPlayerCalls == 1 && g_findPlayerIndex == 0);
        CHECK(g_turnCalls == 1 && g_turnEntity == g_player.b);
        CHECK(g_turnA == 0.25f && g_turnB == 0.5f);
        std::free(first);
    }

    // ControlSubTask heading + anim load (block loaded)
    ResetFakes();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, 0x20 * 8);
    playerInFocus = 0;
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    {
        CTaskComplexGangJoinRespond task(1);
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_findPlayerIndex == -1);
        CHECK(g_normaliseCalls == 1);
        CHECK(g_normaliseIn.x == 3.0f && g_normaliseIn.y == 4.0f);
        CHECK(g_normaliseIn.z == 0.0f);
        CHECK(std::fabs(g_radianArgs[0] - 0.6f) < 1e-6f);
        CHECK(std::fabs(g_radianArgs[1] - 0.8f) < 1e-6f);
        CHECK(g_radianArgs[2] == 0.0f && g_radianArgs[3] == 0.0f);
        CHECK(std::fabs(Get<float>(g_ped.b, 0x6C8) - 106.8f) <
              1e-4f);
        CHECK(g_busyCalls == 1 && g_addRefCalls == 1);
        CHECK(g_addRefBlock == 2 && task.m_animsReferenced == 1);
        // referenced + not busy: nothing changes
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_addRefCalls == 1 && g_removeRefCalls == 0);
        // referenced + busy: released
        g_busy = true;
        task.ControlSubTask(Ped());
        CHECK(g_removeRefCalls == 1 && task.m_animsReferenced == 0);
        // not referenced + busy: stays unreferenced
        task.ControlSubTask(Ped());
        CHECK(g_addRefCalls == 1 && g_requestCalls == 0);
    }

    // block not loaded (byte != 1): request model instead
    ResetFakes();
    std::memset(animBlocks, 0, 0x20 * 8);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 2;
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    {
        CTaskComplexGangJoinRespond task(1);
        task.ControlSubTask(Ped());
        CHECK(g_requestCalls == 1);
        CHECK(g_requestModel == 2 + 25575 && g_requestFlags == 8);
        CHECK(g_addRefCalls == 0 && task.m_animsReferenced == 0);
    }

    // fast vehicle gate: streaming not consulted
    for (int referenced : {0, 1}) {
        ResetFakes();
        std::memset(animBlocks, 0, 0x20 * 8);
        animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
        Put<void*>(worldPlayers, 0, g_focusPed.b);
        playerInFocus = 0;
        Put<void*>(g_focusPed.b, 0x708, g_vehicle.b);
        Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
        Put<float>(g_vehicle.b, 0x68, 1.0f); // speedSq 1 > 0.04
        CTaskComplexGangJoinRespond task(1);
        task.m_animsReferenced = static_cast<uint8>(referenced);
        task.ControlSubTask(Ped());
        CHECK(g_busyCalls == 0);
        CHECK(g_addRefCalls == 0 && g_requestCalls == 0);
        CHECK(g_removeRefCalls == referenced);
        CHECK(task.m_animsReferenced == 0);
    }
    // slow vehicle / flag clear / NaN: streaming consulted
    for (int mode = 0; mode < 3; ++mode) {
        ResetFakes();
        std::memset(animBlocks, 0, 0x20 * 8);
        animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
        Put<void*>(worldPlayers, 0, g_focusPed.b);
        playerInFocus = 0;
        Put<void*>(g_focusPed.b, 0x708, g_vehicle.b);
        if (mode == 0) { // slow
            Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
            Put<float>(g_vehicle.b, 0x68, 0.1f);
        } else if (mode == 1) { // fast, flag clear
            Put<float>(g_vehicle.b, 0x68, 5.0f);
        } else { // NaN velocity
            Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
            Put<float>(g_vehicle.b, 0x68, NAN);
        }
        CTaskComplexGangJoinRespond task(1);
        task.ControlSubTask(Ped());
        CHECK(g_busyCalls == 1 && g_addRefCalls == 1);
        CHECK(task.m_animsReferenced == 1);
        task.m_animsReferenced = 0; // keep dtor quiet
    }
    // playerInFocus selects the second Players slot; ped
    // without matrix, player with matrix
    ResetFakes();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, 0x20 * 8);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    Put<void*>(worldPlayers, 0x1D8, g_focusPed.b);
    playerInFocus = 1;
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
    Put<void*>(g_player.b, 0x18, g_playerMatrix.b);
    Put<CVector>(g_playerMatrix.b, 0x30, CVector(0, 5, 7));
    {
        CTaskComplexGangJoinRespond task(1);
        task.ControlSubTask(Ped());
        CHECK(g_normaliseIn.x == 0.0f && g_normaliseIn.y == 5.0f);
        CHECK(g_addRefCalls == 1);
        task.m_animsReferenced = 0;
    }
    playerInFocus = 0;

    // Serialize: type int32 then response byte; fence x2
    ResetFakes();
    useDataFence = 0;
    {
        CountingType task(1);
        task.Serialize();
        CHECK(task.typeCalls == 2);
        CHECK(g_fenceCalls == 0 && g_saved.size() == 2);
        CHECK(g_saved[0].size() == 4 && g_saved[1].size() == 1);
        int32 savedType;
        std::memcpy(&savedType, g_saved[0].data(), 4);
        CHECK(savedType == 1219 && g_saved[1][0] == 1);
    }
    ResetFakes();
    useDataFence = 1;
    {
        CTaskComplexGangJoinRespond task(0);
        task.Serialize();
        CHECK(g_fenceCalls == 2 && g_saved.size() == 2);
        CHECK(g_saved[1][0] == 0);
    }
    useDataFence = 0;
    // Serialize mismatch: error, no response byte, 3 calls
    ResetFakes();
    {
        WrongType task(1);
        task.Serialize();
        CHECK(task.typeCalls == 3);
        CHECK(g_saved.size() == 1);
        CHECK(g_serializeErrorCalls == 1);
        CHECK(g_serializeErrorExpected == 1219);
        CHECK(g_serializeErrorActual == 999);
    }

    // deleting heap task: D0 releases anims + operator delete
    ResetFakes();
    {
        auto* task = new CTaskComplexGangJoinRespond(1);
        CHECK(g_allocSizes.back() == 0x20);
        task->m_animsReferenced = 1;
        delete task;
        CHECK(g_removeRefCalls == 1 && g_deleteCalls == 1);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
