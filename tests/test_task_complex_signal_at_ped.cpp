// Host tests for CTaskComplexSignalAtPed
// (source/game/Task/TaskComplexSignalAtPed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the unreversed base/subtask symbols are
// strong so the linker does not pick the weak inert stubs in
// tests/collision_stubs.cpp. CTask::operator new/delete and
// the stand-still ctor are strong like the gang join-respond
// test, so the recording fakes win over the real pool
// allocator in the full suite. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs for this class; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexSignalAtPed.h"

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

Raw g_ped, g_pedMatrix, g_target, g_targetMatrix, g_focusPed,
    g_vehicle, g_sub;
void* g_subVtable[16];
int g_subType = 999;
int g_subTypeCalls = 0;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanUpEntity = nullptr;
void** g_cleanUpRef = nullptr;
int g_simpleCtorCalls = 0;
int g_standStillCalls = 0, g_runAnimCalls = 0, g_turnCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int g_stopSignalCalls = 0;
void* g_stopSignalPed = nullptr;
int g_lookAtCalls = 0;
void* g_lookAtSelf = nullptr;
std::string g_lookAtName;
void* g_lookAtPed = nullptr;
void* g_lookAtEntity = nullptr;
int32 g_lookAtA = -1, g_lookAtB = -1, g_lookAtE = -1,
      g_lookAtF = -1;
void* g_lookAtPos = nullptr;
int g_lookAtC = -1, g_lookAtG = -1;
float g_lookAtD = 0;
int g_blockIndexCalls = 0, g_addRefCalls = 0, g_removeRefCalls = 0;
std::string g_blockName;
int32 g_blockIndex = 2, g_addRefBlock = -1, g_removeRefBlock = -1;
bool g_busy = false;
int g_busyCalls = 0, g_requestCalls = 0;
int32 g_requestModel = -1, g_requestFlags = -1;
float g_radianArgs[4] = {};
float g_limitIn = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registerEntity = g_cleanUpEntity = nullptr;
    g_registerRef = g_cleanUpRef = nullptr;
    g_simpleCtorCalls = 0;
    g_standStillCalls = g_runAnimCalls = g_turnCalls = 0;
    g_stopSignalCalls = 0;
    g_lookAtCalls = 0;
    g_blockIndexCalls = g_addRefCalls = g_removeRefCalls = 0;
    g_blockName.clear();
    g_blockIndex = 2;
    g_busy = false;
    g_busyCalls = g_requestCalls = 0;
    g_requestModel = g_requestFlags = -1;
    g_subType = 999;
    g_subTypeCalls = 0;
    for (Raw* r : {&g_ped, &g_pedMatrix, &g_target,
                   &g_targetMatrix, &g_focusPed, &g_vehicle,
                   &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // ped via matrix at (1,2,3); target without matrix (4,6,99)
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 2, 3));
    Put<CVector>(g_target.b, 0x8, CVector(4, 6, 99));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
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
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanUp(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void* entity, void** ref) {
    ++g_cleanUpCalls;
    g_cleanUpEntity = entity;
    g_cleanUpRef = ref;
}
__attribute__((weak)) void StubStopSignal(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
__attribute__((weak)) void StubStopSignal(void* ped) {
    ++g_stopSignalCalls;
    g_stopSignalPed = ped;
}
__attribute__((weak)) void StubLookAt(void* self, const char* name,
                                      void* ped, void* entity,
                                      int32 a, int32 b, void* pos,
                                      uint8 c, float d, int32 e,
                                      int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void* self, const char* name,
                                      void* ped, void* entity,
                                      int32 a, int32 b, void* pos,
                                      uint8 c, float d, int32 e,
                                      int32 f, uint8 g) {
    ++g_lookAtCalls;
    g_lookAtSelf = self;
    g_lookAtName = name;
    g_lookAtPed = ped;
    g_lookAtEntity = entity;
    g_lookAtA = a;
    g_lookAtB = b;
    g_lookAtPos = pos;
    g_lookAtC = c;
    g_lookAtD = d;
    g_lookAtE = e;
    g_lookAtF = f;
    g_lookAtG = g;
}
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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (not reversed yet / recording alloc) ----------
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius) {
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
} // extern "C"

int main() {
    // ctor quirks / dtor / clone / type
    ResetFakes();
    {
        alignas(8) char buf[sizeof(CTaskComplexSignalAtPed)];
        std::memset(buf, 0xAB, sizeof(buf));
        auto* task =
            ::new (buf) CTaskComplexSignalAtPed(Target(), -1, 7);
        CHECK(task->m_pPed == Target());
        CHECK(task->m_initialPause == 0); // int arg ignored
        CHECK(task->m_playAnimAtEnd == 7);
        CHECK(task->m_animsReferenced == 0);
        CHECK(task->m_pad26[0] == 0xAB && task->m_pad26[1] == 0xAB);
        CHECK(task->GetTaskType() == 1210); // 0x4BA, TERAMATI 0x6312CC
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_target.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task->m_pPed));
        task->~CTaskComplexSignalAtPed();
        CHECK(g_removeRefCalls == 0);
        CHECK(g_cleanUpCalls == 1);
        CHECK(g_cleanUpEntity == g_target.b);
        CHECK(g_cleanUpRef ==
              reinterpret_cast<void**>(&task->m_pPed));
    }
    // null ped: no register / clean-up
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(nullptr, 500, 1);
        CHECK(task.m_initialPause == 0);
        CHECK(g_registerCalls == 0);
    }
    CHECK(g_cleanUpCalls == 0);
    // clone re-registers, pause reset, playAnimAtEnd copied
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(Target(), 0, 3);
        task.m_initialPause = 1234;
        task.m_animsReferenced = 1;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.back() == 0x28);
        auto* c = static_cast<CTaskComplexSignalAtPed*>(clone);
        CHECK(c->m_pPed == Target() && c->m_initialPause == 0);
        CHECK(c->m_playAnimAtEnd == 3 && c->m_animsReferenced == 0);
        CHECK(g_registerCalls == 2);
        delete c;
        CHECK(g_deleteCalls == 1 && g_removeRefCalls == 0);
        CHECK(g_cleanUpCalls == 1);
        task.m_animsReferenced = 0;
    }
    CHECK(g_cleanUpCalls == 2 && g_removeRefCalls == 0);
    // dtor releases the gangs block when referenced
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(nullptr, 0, 0);
        task.m_animsReferenced = 1;
    }
    CHECK(g_removeRefCalls == 1 && g_blockName == "gangs");
    CHECK(g_removeRefBlock == 2);

    // CreateNextSubTask after 920: stand-still with the pause
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.m_pSubTask = Sub();
        task.m_initialPause = 750;
        g_subType = 920;
        CTask* next = task.CreateNextSubTask(nullptr);
        CHECK(next != nullptr && g_allocSizes.back() == 0x28);
        CHECK(g_subTypeCalls == 1);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 750);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK(g_standStillRadius == 8.0f);
        std::free(next);
        // -1: random pause, member not updated
        task.m_initialPause = -1;
        std::srand(12345);
        const int32 expected = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 2000.0f);
        std::srand(12345);
        next = task.CreateNextSubTask(Ped());
        CHECK(next != nullptr && g_standStillTime == expected);
        CHECK(task.m_initialPause == -1);
        std::free(next);
    }
    // after 203: inline DoHandSignal, byte 0x10 cleared
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.m_pSubTask = Sub();
        g_subType = 203;
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(next != nullptr && g_allocSizes.back() == 0x18);
        CHECK(g_subTypeCalls == 2); // re-queried per branch
        CHECK(g_simpleCtorCalls == 1);
        CHECK(Get<uint8>(next, 0x10) == 0);
        std::free(next);
    }
    // after 1214: run anim only when referenced + playAnimAtEnd
    for (int referenced : {0, 1}) {
        for (int play : {0, 1, 7}) {
            ResetFakes();
            CTaskComplexSignalAtPed task(
                Target(), 0, static_cast<uint8>(play));
            task.m_pSubTask = Sub();
            task.m_animsReferenced =
                static_cast<uint8>(referenced);
            g_subType = 1214;
            std::srand(999);
            const int32 expectedAnim =
                279 + static_cast<int32>(
                          static_cast<float>(std::rand() & 0xFFFF) *
                          1.52587890625e-05f * 8.0f);
            std::srand(999);
            CTask* next = task.CreateNextSubTask(Ped());
            CHECK(g_subTypeCalls == 3);
            if (referenced && play) {
                CHECK(next != nullptr &&
                      g_allocSizes.back() == 0x30);
                CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 52);
                CHECK(g_runAnimAnim == expectedAnim);
                CHECK(g_runAnimAnim >= 279 && g_runAnimAnim <= 286);
                CHECK(g_runAnimBlend == 4.0f && !g_runAnimFlag);
                std::free(next);
            } else {
                CHECK(next == nullptr && g_runAnimCalls == 0);
                CHECK(g_allocSizes.empty());
            }
            task.m_animsReferenced = 0; // keep dtor quiet
        }
    }
    // any other subtask type ends the task
    ResetFakes();
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.m_pSubTask = Sub();
        task.m_animsReferenced = 1;
        g_subType = 400;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_subTypeCalls == 3 && g_allocSizes.empty());
        task.m_animsReferenced = 0;
    }

    // CreateFirstSubTask: null target ends before the gate
    ResetFakes();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    {
        CTaskComplexSignalAtPed task(nullptr, 0, 1);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_busyCalls == 0 && g_lookAtCalls == 0);
    }
    // happy path: stop signal, LookAt, turn to face target
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr && g_allocSizes.back() == 0x38);
        CHECK(g_busyCalls == 1);
        CHECK(g_stopSignalCalls == 1 &&
              g_stopSignalPed == g_ped.b);
        CHECK(g_lookAtCalls == 1 && g_lookAtSelf == ikChainMan);
        CHECK(g_lookAtName == "TaskSignalAtPed");
        CHECK(g_lookAtPed == g_ped.b);
        CHECK(g_lookAtEntity == g_target.b);
        CHECK(g_lookAtA == 5000 && g_lookAtB == 5);
        CHECK(g_lookAtPos == nullptr && g_lookAtC == 1);
        CHECK(g_lookAtD == 0.15f);
        CHECK(g_lookAtE == 500 && g_lookAtF == 3);
        CHECK(g_lookAtG == 0);
        CHECK(g_turnCalls == 1 && g_turnEntity == g_target.b);
        CHECK(g_turnA == 0.25f && g_turnB == 0.5f);
        std::free(first);
    }
    // streaming busy / fast vehicle: no subtask
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    g_busy = true;
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_busyCalls == 1 && g_lookAtCalls == 0);
    }
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    Put<void*>(g_focusPed.b, 0x708, g_vehicle.b);
    Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
    Put<float>(g_vehicle.b, 0x68, 1.0f); // speedSq 1 > 0.04
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_busyCalls == 0 && g_lookAtCalls == 0);
    }
    // NaN velocity falls through to the streaming check
    ResetFakes();
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    Put<void*>(g_focusPed.b, 0x708, g_vehicle.b);
    Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
    Put<float>(g_vehicle.b, 0x68, NAN);
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr && g_busyCalls == 1);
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
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        // raw XY difference (3,4), no normalise
        CHECK(g_radianArgs[0] == 3.0f && g_radianArgs[1] == 4.0f);
        CHECK(g_radianArgs[2] == 0.0f && g_radianArgs[3] == 0.0f);
        CHECK(Get<float>(g_ped.b, 0x6C8) == 134.0f);
        CHECK(g_busyCalls == 1 && g_addRefCalls == 1);
        CHECK(g_addRefBlock == 2 && task.m_animsReferenced == 1);
        // referenced + gate open: nothing changes
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(g_addRefCalls == 1 && g_removeRefCalls == 0);
        // referenced + busy: released, heading still written
        g_busy = true;
        Put<float>(g_ped.b, 0x6C8, -1.0f);
        task.ControlSubTask(Ped());
        CHECK(g_removeRefCalls == 1 && task.m_animsReferenced == 0);
        CHECK(Get<float>(g_ped.b, 0x6C8) == 134.0f);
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
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.ControlSubTask(Ped());
        CHECK(g_requestCalls == 1);
        CHECK(g_requestModel == 2 + 25575 && g_requestFlags == 8);
        CHECK(g_addRefCalls == 0 && task.m_animsReferenced == 0);
    }
    // fast vehicle gate: streaming not consulted, ref released
    for (int referenced : {0, 1}) {
        ResetFakes();
        std::memset(animBlocks, 0, 0x20 * 8);
        animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
        Put<void*>(worldPlayers, 0, g_focusPed.b);
        playerInFocus = 0;
        Put<void*>(g_focusPed.b, 0x708, g_vehicle.b);
        Put<uint64>(g_focusPed.b, 0x584, uint64(0x100));
        Put<float>(g_vehicle.b, 0x68, 1.0f);
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.m_animsReferenced = static_cast<uint8>(referenced);
        task.ControlSubTask(Ped());
        CHECK(g_busyCalls == 0);
        CHECK(g_addRefCalls == 0 && g_requestCalls == 0);
        CHECK(g_removeRefCalls == referenced);
        CHECK(task.m_animsReferenced == 0);
        CHECK(Get<float>(g_ped.b, 0x6C8) == 134.0f);
    }
    // null target: no heading write, subtask still returned;
    // playerInFocus selects the second Players slot
    ResetFakes();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, 0x20 * 8);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    Put<void*>(worldPlayers, 0x1D8, g_focusPed.b);
    playerInFocus = 1;
    Put<float>(g_ped.b, 0x6C8, -7.0f);
    {
        CTaskComplexSignalAtPed task(nullptr, 0, 1);
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_ped.b, 0x6C8) == -7.0f);
        CHECK(g_addRefCalls == 1 && task.m_animsReferenced == 1);
        task.m_animsReferenced = 0;
    }
    // target via matrix, ped without matrix
    ResetFakes();
    std::memset(animBlocks, 0, 0x20 * 8);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    Put<void*>(worldPlayers, 0, g_focusPed.b);
    playerInFocus = 0;
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
    Put<CVector>(g_targetMatrix.b, 0x30, CVector(0, 5, 7));
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
    {
        CTaskComplexSignalAtPed task(Target(), 0, 1);
        task.ControlSubTask(Ped());
        CHECK(g_radianArgs[0] == 0.0f && g_radianArgs[1] == 5.0f);
        task.m_animsReferenced = 0;
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
